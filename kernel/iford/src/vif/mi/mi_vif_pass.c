#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vif_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_print.h"
#include "sensor/mi_sensor_internal.h"
#include "sys/mi_sys_internal.h"
#include "sys/mi_sys_internal_rel.h"
#include "mhal_cmdq.h"
#include "mi_vif_impl.h"
#include "mi_vif_impl_datatype.h"
#include "mi_vif_local.h"

#define MI_VIF_PASS_REWIND_MAX    200
#define MI_VIF_PASS_ALLOC_RETRY   50

#define MI_VIF_GROUP_OF(dev) ((dev) / MI_VIF_DEV_NUM_PER_GROUP)
#define MI_VIF_DEV_OF(dev)   ((dev) % MI_VIF_DEV_NUM_PER_GROUP)

#define MI_VIF_DEV_RES(dev) (&gp_stVifModRes->stGroupRes[MI_VIF_GROUP_OF(dev)].stDevRes[MI_VIF_DEV_OF(dev)])

static MI_S32 _MI_VIF_PASS_HaveOutputBuffer(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_BOOL *pbAllFrameRateCtl)
{
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[0];
    MI_S32 s32HaveBuffer = FALSE;

    if (pstOutputTask->pastOutputPortBufInfo[0])
    {
        s32HaveBuffer = TRUE;
    }
    else if (pstPortRes->bEnable == TRUE)
    {
        pstPortRes->stPortDbgInfo.u32GetFailCount++;
        *pbAllFrameRateCtl &= pstOutputTask->bOutputPortMaskedByFrmrateCtrl[0];
    }

    if (pstPortRes->stBindSetting.u16BindMode && !pstPortRes->bFrc)
    {
        pstPortRes->bFrc = pstOutputTask->bOutputPortMaskedByFrmrateCtrl[0];
    }

    return s32HaveBuffer;
}

static MI_S32 _MI_VIF_PASS_GetWaitFrameDoneCnt(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[0];
    MI_SYS_BufInfo_t *pstBufInfo = pstOutputTask->pastOutputPortBufInfo[0];
    MI_VIF_IMPL_BufferInfo_t *pstNode;
    MI_S32 s32Cnt = 0;

    if (pstBufInfo && !pstOutputTask->bRewindOutputPortBuf[0])
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstNode, &pstPortRes->stBufferListHead, stBufferListNode)
        {
            if (pstNode->u32TaskId == pstBufInfo->u32SequenceNumber)
            {
                s32Cnt++;
            }
        }
    }

    return s32Cnt;
}

static MI_S32 _MI_VIF_PASS_SetRealTimeSideBandMsg(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U8 u8SnrPad;
    MI_U8 u8PlaneId;
    MI_VIF_DEV DevId;
    MI_VIF_GROUP GroupId;

    if (pstOutputTask->pastOutputPortBufInfo[0] && pstDevRes->stPortRes[0].stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        DevId = pstDevRes->u8DevId;
        GroupId = MI_VIF_GROUP_OF(DevId);
        if (g_mi_sensor_internal_apis.DRV_SENSOR_IF_Dev2SnrPadId(GroupId, DevId, &u8SnrPad, &u8PlaneId))
        {
            DBG_ERR(724, "[%s] groupId%d dev%d Get SNR pad id err!\n", __FUNCTION__, GroupId, DevId);
        }
        pstOutputTask->pastOutputPortBufInfo[0]->u64SidebandMsg = 0x7000000000000000ULL | u8SnrPad;
        pstOutputTask->pastOutputPortBufInfo[0]->u64SidebandMsg |= 0x800000000000000ULL;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_PASS_OutputBufferConfig(mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig, MI_VIF_IMPL_DevRes_t *pstDevRes)
{
    MI_VIF_PORT PortId = 0;
    MI_VIF_DEV DevId = pstDevRes->u8DevId;
    MI_VIF_GROUP GroupId = MI_VIF_GROUP_OF(DevId);
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &gp_stVifModRes->stGroupRes[GroupId];
    MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr = gp_stVifModRes->pstModuleCtlAttr;
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[PortId];
    MI_SYS_BufConf_t *pstBufConf = &pstOutBufConfig->astOutputPortPerfBufConfig[PortId];
    MI_U8 u8HdrNum = pstGroupRes->stGroupAttr.eHDRFusionTpye + 1;
    MI_U8 i;

    if (!pstPortRes->bEnable)
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 161, "Dev%d, port%d, porten %d", pstDevRes->u8DevId, PortId, pstPortRes->bEnable);
        return MI_SUCCESS;
    }

    pstBufConf->u32Flags = 0;
    pstBufConf->eBufType = pstGroupRes->u32GroupMapCnt == 1 ? E_MI_SYS_BUFDATA_FRAME : E_MI_SYS_BUFDATA_MULTIPLANE;
    if (pstBufConf->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        pstBufConf->stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
        pstBufConf->stFrameCfg.eFormat = pstPortRes->stOutputPortAttr.ePixFormat;
        pstBufConf->stFrameCfg.u16Width = pstPortRes->stOutputPortAttr.stDestSize.u16Width;
        pstBufConf->stFrameCfg.eCompressMode = pstPortRes->stOutputPortAttr.eCompressMode;
        pstBufConf->bCrcCheck = pstPortRes->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME ? FALSE : pstModuleCtlAttr->stGroupCtlAttr[GroupId].stDevCtlAttr[MI_VIF_DEV_OF(DevId)].stPortCtlAttr[PortId].bCrcEnable;
        pstBufConf->stFrameCfg.u16Height = pstPortRes->stOutputPortAttr.stDestSize.u16Height + pstPortRes->u32OutputExtHeight;
        if (pstPortRes->stBindSetting.u16BindMode != E_MI_SYS_BIND_TYPE_REALTIME)
        {
            pstBufConf->stFrameCfg.u16Height *= pstDevRes->u32ChnNum;
        }
    }
    else
    {
        pstBufConf->stMultiPlaneCfg.u8SubPlaneNum = pstGroupRes->u32GroupMapCnt;
        for (i = 0; i < pstGroupRes->u32GroupMapCnt; i++)
        {
            pstBufConf->stMultiPlaneCfg.stFrameCfgs[i].eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
            pstBufConf->stMultiPlaneCfg.stFrameCfgs[i].eFormat = pstPortRes->stOutputPortAttr.ePixFormat;
            pstBufConf->stMultiPlaneCfg.stFrameCfgs[i].u16Width = pstPortRes->stOutputPortAttr.stDestSize.u16Width;
            pstBufConf->stMultiPlaneCfg.stFrameCfgs[i].eCompressMode = pstPortRes->stOutputPortAttr.eCompressMode;
            pstBufConf->bCrcCheck = pstPortRes->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME ? FALSE : pstModuleCtlAttr->stGroupCtlAttr[GroupId].stDevCtlAttr[MI_VIF_DEV_OF(DevId)].stPortCtlAttr[PortId].bCrcEnable;
            pstBufConf->stMultiPlaneCfg.stFrameCfgs[i].u16Height =
                (pstPortRes->stOutputPortAttr.stDestSize.u16Height + pstPortRes->u32OutputExtHeight)
                * (pstPortRes->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE ? u8HdrNum : 1);
        }
    }

    return MI_SUCCESS;
}

static MI_BOOL _MI_VIF_PASS_IsRealtimeModeDone(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, mi_sys_TaskStatus_e *peStatus)
{
    MI_VIF_DrvChnRes_t *pstDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[pstDevRes->u32MainChnId];
    MI_BOOL bDone = FALSE;

    if (pstDrvChnRes->u32NeedDeqTaskNum >= (MI_U32)pstOutputTask->pOutputTaskDrvPrivData)
    {
        *peStatus = E_MI_SYS_TASK_DONE;
        bDone = TRUE;
    }
    else
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 550, "privdata %d,  DeqTaskNum %d \n",
                       (MI_U32)pstOutputTask->pOutputTaskDrvPrivData, pstDrvChnRes->u32NeedDeqTaskNum);
        *peStatus = E_MI_SYS_TASK_RUNING;
    }

    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_BUFFER, 560, "check realtime dev %d,chn %d , ret %d, privdata/DeqTaskNum(%d,%d)\n",
                   pstDevRes->u8DevId, pstDrvChnRes->u32ChnId, *peStatus, (MI_U32)pstOutputTask->pOutputTaskDrvPrivData, pstDrvChnRes->u32NeedDeqTaskNum);

    return bDone;
}

static MI_S32 _MI_VIF_PASS_SetMultiPlaneFraemId(MI_VIF_IMPL_DevRes_t *pstDevRes, MI_VIF_IMPL_PortRes_t *pstPortRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SYS_BufInfo_t *pstBufInfo = pstOutputTask->pastOutputPortBufInfo[pstPortRes->u8PortId];
    MI_U32 u32HdrNum = gp_stVifModRes->stGroupRes[MI_VIF_GROUP_OF(pstDevRes->u8DevId)].stGroupAttr.eHDRFusionTpye + 1;
    MI_VIF_IMPL_OutputNode_t *pstOutputNode;
    struct CamOsListHead_t *pos;
    MI_U8 u8PlaneId = 0;
    MI_U32 i = 0;

    CAM_OS_LIST_FOR_EACH(pos, &pstPortRes->stDrvOutputListHead)
    {
        pstOutputNode = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_OutputNode_t, stOutputListNode);
        if (i % u32HdrNum == 0)
        {
            pstBufInfo->stFrameDataMultiPlane.stSubPlanes[pstPortRes->u8PortId].u64FrameId =
                gp_stVifModRes->stDrvRes.stDrvOutputRes[pstOutputNode->stDrvOutputRes->u32OutputId].u64MataInfo + pstPortRes->u32EventCnt[0];
            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 635, "Dev %d Multi Plane buff id %d meta 0x%llx \n", pstDevRes->u8DevId,
                           u8PlaneId, pstBufInfo->stFrameDataMultiPlane.stSubPlanes[pstPortRes->u8PortId].u64FrameId);
            u8PlaneId++;
        }
        i++;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_PASS_SetOutPutPortTaskInfo(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[0];
    MI_SYS_BufInfo_t *pstBufInfo = pstOutputTask->pastOutputPortBufInfo[0];
    MI_VIF_DrvOutputRes_t *pstDrvOutputRes;
    MI_U64 u64Pts;

    if (!pstBufInfo)
    {
        return MI_SUCCESS;
    }

    pstDrvOutputRes = CAM_OS_LIST_LAST_ENTRY(&pstPortRes->stDrvOutputListHead, MI_VIF_IMPL_OutputNode_t, stOutputListNode)->stDrvOutputRes;
    pstPortRes->u64MetaInfo = gp_stVifModRes->stDrvRes.stDrvOutputRes[pstDrvOutputRes->u32OutputId].u64MataInfo + pstPortRes->u32EventCnt[0];
    u64Pts = pstDrvOutputRes->stDrvFrameInfoSave.u64Pts / 1000 + pstPortRes->u64SysPtsOffset;
    if (pstPortRes->u8FindBufInListDepth > 1)
    {
        u64Pts = (u64Pts - pstPortRes->stPortDbgInfo.u64LastPts) / pstPortRes->u8FindBufInListDepth + pstPortRes->stPortDbgInfo.u64LastPts;
    }
    pstOutputTask->pastOutputPortBufInfo[0]->u64Pts = u64Pts;
    if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        pstBufInfo->stFrameData.eFieldType = pstDevRes->stDevAttr.eField;
    }
    else if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        _MI_VIF_PASS_SetMultiPlaneFraemId(pstDevRes, pstPortRes, pstOutputTask);
        return MI_SUCCESS;
    }
    pstBufInfo->u64SidebandMsg = (pstPortRes->u64MetaInfo & 0xffffffffffffffULL) | 0x8800000000000000ULL;

    return MI_SUCCESS;
}

static MI_BOOL _MI_VIF_PASS_NeedAllocBuf(mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig, MI_VIF_IMPL_DevRes_t *pstDevRes)
{
    MI_VIF_PORT PortId = 0;
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[PortId];
    MI_VIF_DrvChnRes_t *pstDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[pstDevRes->u32MainChnId];
    MI_BOOL bNeedAlloc = FALSE;

    if (pstPortRes->bEnable == TRUE)
    {
        if (CamOsAtomicRead(&pstPortRes->stAtomTask) > pstPortRes->u16InitAtom)
        {
            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 67, "dev %d port%d bindmode %d, atom %d, initatom %d \n", pstDevRes->u8DevId, PortId,
                           pstPortRes->stBindSetting.u16BindMode, CamOsAtomicRead(&pstPortRes->stAtomTask), pstPortRes->u16InitAtom);
            pstOutBufConfig->bNeedAllocOutputBuf[PortId] = FALSE;
        }
        else if (pstDrvChnRes->u32NeedNewTaskNum == pstDevRes->u32AsyncLastIsrNum && (pstPortRes->bFrc || pstPortRes->bAllocBufferReferIsr))
        {
            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 87, "dev %d port%d NeedNewTaskNum %d, AsyncLastIsrNum %d frc:%d A:%d\n", pstDevRes->u8DevId,
                           PortId, pstDrvChnRes->u32NeedNewTaskNum, pstDevRes->u32AsyncLastIsrNum, pstPortRes->bFrc,
                           pstPortRes->bAllocBufferReferIsr);
            pstOutBufConfig->bNeedAllocOutputBuf[PortId] = FALSE;
        }
        else
        {
            pstOutBufConfig->bNeedAllocOutputBuf[PortId] = TRUE;
            bNeedAlloc = TRUE;
        }
    }

    return bNeedAlloc;
}

static MI_S32 _MI_VIF_PASS_CopySaveUserConfig(MI_VIF_IMPL_DevRes_t *pstDevRes)
{
    MI_VIF_PORT PortId = 0;
    MI_VIF_GROUP GroupId = MI_VIF_GROUP_OF(pstDevRes->u8DevId);
    MI_VIF_DEV DevId = MI_VIF_DEV_OF(pstDevRes->u8DevId);
    MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr = gp_stVifModRes->pstModuleCtlAttr;
    MI_VIF_IMPL_PortRes_t *pstPortRes = &gp_stVifModRes->stGroupRes[GroupId].stDevRes[DevId].stPortRes[PortId];
    MI_U16 u16BindMode;

    if (!pstPortRes->bEnable)
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 112, "Dev%d, port%d, porten %d", pstDevRes->u8DevId, PortId, pstPortRes->bEnable);
        return MI_SUCCESS;
    }

    u16BindMode = pstPortRes->stBindSetting.u16BindMode;
    CamOsMemcpy(&pstPortRes->stOutputPortAttr, &pstPortRes->stOrgOutputPortAttr, sizeof(MI_VIF_OutputPortAttr_t));
    if (u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        pstPortRes->stOutputPortAttr.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
    }
    else if (pstModuleCtlAttr->stGroupCtlAttr[GroupId].stDevCtlAttr[DevId].stPortCtlAttr[PortId].u8CompressMode != 0xff)
    {
        pstPortRes->stOutputPortAttr.eCompressMode = pstModuleCtlAttr->stGroupCtlAttr[GroupId].stDevCtlAttr[DevId].stPortCtlAttr[PortId].u8CompressMode;
    }

    return MI_SUCCESS;
}

static MI_BOOL _MI_VIF_PASS_DequeVifFramebuffer(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_VIF_PORT PortId = 0;
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[PortId];
    MI_VIF_IMPL_BufferInfo_t *pstNode;
    MI_VIF_IMPL_BufferInfo_t *pstNext;
    MI_BOOL bNeedDrop = FALSE;

    if (pstOutputTask->pastOutputPortBufInfo[PortId])
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstNode, pstNext, &pstPortRes->stBufferListHead, stBufferListNode)
        {
            if (pstNode->bFramedone == TRUE && pstNode->u32TaskId == pstOutputTask->pastOutputPortBufInfo[PortId]->u32SequenceNumber)
            {
                if (!pstPortRes->bEnable || pstNode->bNeedDrop == TRUE)
                {
                    bNeedDrop = TRUE;
                }
                MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_BUFFER, 529,
                               "DevId%d, port%d, phyaddr:0x%llx, bSkipFrame:%d, Fifofulldrop:%d, bNeeddrop:%d\n", pstDevRes->u8DevId, PortId,
                               pstNode->phyAddr, pstNode->bSkipFrame, pstNode->bNeedDrop, bNeedDrop);
                CAM_OS_LIST_DEL(&pstNode->stBufferListNode);
                CamOsMemCacheFree(&pstDevRes->stDevCachePool, pstNode);
            }
        }
    }

    return bNeedDrop;
}

static void _MI_VIF_PASS_CheckFrameModeBuff(MI_VIF_DEV DevId, MI_VIF_PORT PortId)
{
    MI_VIF_IMPL_PortRes_t *pstPortRes = &MI_VIF_DEV_RES(DevId)->stPortRes[PortId];
    MI_VIF_IMPL_OutputNode_t *pstOutputNode;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstOutputNode, &pstPortRes->stDrvOutputListHead, stOutputListNode)
    {
        MI_VIF_IMPL_BuffDoneCheck(DevId, PortId, pstOutputNode->stDrvOutputRes->u32OutputId);
    }
}

static MI_U32 _MI_VIF_PASS_GetFrameDoneCnt(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[0];
    MI_SYS_BufInfo_t *pstBufInfo = pstOutputTask->pastOutputPortBufInfo[0];
    MI_U32 u32TaskId = pstBufInfo->u32SequenceNumber;
    MI_VIF_IMPL_BufferInfo_t *pstNode;
    MI_U32 u32Cnt = 0;

    _MI_VIF_PASS_CheckFrameModeBuff(pstDevRes->u8DevId, 0);

    if (pstBufInfo && !pstOutputTask->bRewindOutputPortBuf[0])
    {
        CAM_OS_LIST_FOR_EACH_ENTRY(pstNode, &pstPortRes->stBufferListHead, stBufferListNode)
        {
            if (!pstNode->bFramedone && (!pstPortRes->bEnable || !pstPortRes->u8RefCnt))
            {
                pstNode->bFramedone = TRUE;
                pstNode->bNeedDrop = TRUE;
            }
            if ((pstNode->u32TaskId == u32TaskId && (pstNode->bFramedone || !pstPortRes->bEnable)) || pstNode->bSkipFrame)
            {
                u32Cnt++;
            }
        }
    }

    return u32Cnt;
}

static MI_BOOL _MI_VIF_PASS_IsFrameModeDone(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, mi_sys_TaskStatus_e *peStatus)
{
    MI_U32 u32WaitCnt = _MI_VIF_PASS_GetWaitFrameDoneCnt(pstDevRes, pstOutputTask);
    MI_U32 u32DoneCnt = _MI_VIF_PASS_GetFrameDoneCnt(pstDevRes, pstOutputTask);
    MI_BOOL bDone = FALSE;
    MI_BOOL bNeedDrop;

    if (u32WaitCnt > u32DoneCnt)
    {
        *peStatus = E_MI_SYS_TASK_RUNING;
    }
    else
    {
        bNeedDrop = _MI_VIF_PASS_DequeVifFramebuffer(pstDevRes, pstOutputTask);
        if (!pstDevRes->bEnable || bNeedDrop == TRUE)
        {
            *peStatus = E_MI_SYS_TASK_DROP;
        }
        else
        {
            *peStatus = E_MI_SYS_TASK_DONE;
            bDone = TRUE;
        }
        if (!u32WaitCnt)
        {
            *peStatus = E_MI_SYS_TASK_DROP;
        }
    }

    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_BUFFER, 608, "check framemode dev %d, ret %d, wait/framedone cnt(%d,%d)\n", pstDevRes->u8DevId,
                   *peStatus, u32WaitCnt, u32DoneCnt);

    return bDone;
}

static MI_S32 _MI_VIF_PASS_QueueFrameList(MI_VIF_DEV DevId, MI_VIF_PORT PortId, MI_VIF_BuffInfo_t *stFbInfo)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = MI_VIF_DEV_RES(DevId);
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[PortId];
    MI_VIF_IMPL_OutputNode_t *pstOutputNode;
    MI_VIF_IMPL_BufferInfo_t *pstNode = NULL;
    MI_S32 s32Retry;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstOutputNode, &pstPortRes->stDrvOutputListHead, stOutputListNode)
    {
        s32Retry = MI_VIF_PASS_ALLOC_RETRY;
        while (--s32Retry)
        {
            pstNode = CamOsMemCacheAlloc(&pstDevRes->stDevCachePool);
            if (pstNode)
            {
                break;
            }
            CamOsMsSleep(20);
        }
        if (!pstNode)
        {
            DBG_ERR(294, "dev %d, port %d, mem alloc failed !!!\n", DevId, PortId);
            return MI_ERR_VIF_INVALID_PARA;
        }

        CamOsMemset(pstNode, 0, sizeof(MI_VIF_IMPL_BufferInfo_t));
        if (stFbInfo->u8SkipFrame == TRUE)
        {
            pstNode->bSkipFrame = TRUE;
            pstPortRes->u32FenceID++;
            pstNode->phyAddr = (pstPortRes->u32FenceID << 4) & 0xff;
        }
        else
        {
            pstNode->bSkipFrame = FALSE;
            pstNode->phyAddr = pstOutputNode->stDrvOutputRes->stOutputBufferInfo.phyAddr[0];
        }
        pstNode->u32TaskId = pstOutputNode->stDrvOutputRes->stOutputBufferInfo.u32TaskId;
        pstNode->u32OutputId = pstOutputNode->stDrvOutputRes->u32OutputId;
        CAM_OS_LIST_ADD_TAIL(&pstNode->stBufferListNode, &pstPortRes->stBufferListHead);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_PASS_QueueFrameBuffer(MI_VIF_DEV DevId, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_VIF_PORT PortId)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = MI_VIF_DEV_RES(DevId);
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[PortId];
    MI_VIF_IMPL_OutputNode_t *pstOutputNode;
    MI_VIF_DrvOutputRes_t *pstDrvOutputRes;
    MI_VIF_BuffInfo_t stBuffInfo;

    if (CAM_OS_LIST_EMPTY(&pstPortRes->stDrvOutputListHead) || !&pstOutputTask->pastOutputPortBufInfo[PortId])
    {
        return MI_ERR_VIF_INVALID_PARA;
    }

    MI_VIF_TRANS_SysOutputTaskToCommonBufferInfo(pstOutputTask, pstDevRes);
    pstOutputNode = CAM_OS_LIST_FIRST_ENTRY(&pstPortRes->stDrvOutputListHead, MI_VIF_IMPL_OutputNode_t, stOutputListNode);
    pstDrvOutputRes = pstOutputNode->stDrvOutputRes;
    CamOsMemset(&stBuffInfo, 0, sizeof(stBuffInfo));

    if (pstPortRes->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME || pstPortRes->bEnable != TRUE)
    {
        return MI_SUCCESS;
    }

    stBuffInfo.u64PhyAddr[0] = pstDrvOutputRes->stOutputBufferInfo.phyAddr[0];
    if (!stBuffInfo.u64PhyAddr[0]
        && (pstPortRes->stBindModeInfo.eModId >= E_MI_MODULE_ID_MAX || pstOutputTask->bOutputPortMaskedByFrmrateCtrl[PortId] != TRUE))
    {
        return MI_SUCCESS;
    }
    if (pstOutputTask->bOutputPortMaskedByFrmrateCtrl[PortId])
    {
        stBuffInfo.u64PhyAddr[0] = 0;
    }
    stBuffInfo.u64PhyAddr[1] = pstDrvOutputRes->stOutputBufferInfo.phyAddr[1];
    stBuffInfo.u32Stride[0] = pstDrvOutputRes->stOutputBufferInfo.u16BuffStride[0];
    stBuffInfo.u32Stride[1] = pstDrvOutputRes->stOutputBufferInfo.u16BuffStride[1];
    stBuffInfo.nCropX = pstPortRes->stOutputPortAttr.stCapRect.u16X;
    stBuffInfo.nCropY = pstPortRes->stOutputPortAttr.stCapRect.u16Y;
    stBuffInfo.nCropW = pstPortRes->stOutputPortAttr.stCapRect.u16Width;
    stBuffInfo.nCropH = pstPortRes->stOutputPortAttr.stCapRect.u16Height;
    stBuffInfo.eFieldType = pstDevRes->stDevAttr.eField;
    stBuffInfo.eCrcMode = pstDrvOutputRes->stOutputBufferInfo.eCrcMode;
    stBuffInfo.u8SkipFrame = stBuffInfo.u64PhyAddr[0] ? FALSE : TRUE;

    if (MI_VIF_CHECK_BufferListAvailable(DevId, PortId, stBuffInfo.u64PhyAddr))
    {
        return MI_ERR_VIF_BUF_FULL;
    }

    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_BUFFER, 388,
                   "MI_VIF_DRVCFG_QueueFrameBuffer:DevId%d, port%d, crop(%d,%d,%d,%d), eFieldType %d, fbaddr 0x%llx, bFrc %d, bEraseBuffer %d, CRCMode %d, bSkip %d, TaskId %u\n",
                   DevId, PortId, stBuffInfo.nCropX, stBuffInfo.nCropY, stBuffInfo.nCropW, stBuffInfo.nCropH, stBuffInfo.eFieldType, stBuffInfo.u64PhyAddr[0],
                   pstOutputTask->bOutputPortMaskedByFrmrateCtrl[PortId], pstPortRes->stPortDbgInfo.bEraseBuffer, stBuffInfo.eCrcMode, stBuffInfo.u8SkipFrame,
                   pstDrvOutputRes->stOutputBufferInfo.u32TaskId);

    if (MI_VIF_DRVCFG_QueueFrameBuffer(DevId, PortId, &stBuffInfo) || _MI_VIF_PASS_QueueFrameList(DevId, PortId, &stBuffInfo))
    {
        return MI_ERR_VIF_INVALID_PARA;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_PASS_AdjustFuncRewindStatus(MI_U32 *pu32RewindCnt, MI_BOOL *pbOverCnt)
{
    (*pu32RewindCnt)++;
    if (*pu32RewindCnt > MI_VIF_PASS_REWIND_MAX)
    {
        *pbOverCnt = TRUE;
        *pu32RewindCnt = 0;
        DBG_WRN(232, "rewind over cnt %d\n", MI_VIF_PASS_REWIND_MAX);
    }
    else
    {
        *pbOverCnt = FALSE;
    }

    return MI_SUCCESS;
}

void MI_VIF_PASS_FifoFullForceDrop(MI_VIF_DEV u32DevId, MI_VIF_PORT u32PortId)
{
    MI_VIF_IMPL_PortRes_t *pstPortRes = &MI_VIF_DEV_RES(u32DevId)->stPortRes[u32PortId];
    MI_VIF_IMPL_BufferInfo_t *pstNode;
    MI_VIF_IMPL_BufferInfo_t *pstNext;

    if (!CAM_OS_LIST_EMPTY(&pstPortRes->stBufferListHead))
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstNode, pstNext, &pstPortRes->stBufferListHead, stBufferListNode)
        {
            if (pstNode)
            {
                pstNode->bNeedDrop = TRUE;
            }
        }
    }
}

MI_S32 MI_VIF_PASS_Lock(MI_VIF_IMPL_DevRes_t *pstDevInfo)
{
    CamOsTimespec_t stTime;

    pstDevInfo->stDevMutexInfo[0].s8DownFunction = pstDevInfo->stDevMutexInfo[1].s8DownFunction;
    pstDevInfo->stDevMutexInfo[0].u32DownLine = pstDevInfo->stDevMutexInfo[1].u32DownLine;
    pstDevInfo->stDevMutexInfo[0].u64DownTime = pstDevInfo->stDevMutexInfo[1].u64DownTime;
    pstDevInfo->stDevMutexInfo[1].s8DownFunction = (const MI_U8 *)__FUNCTION__;
    pstDevInfo->stDevMutexInfo[1].u32DownLine = 745;
    CamOsGetMonotonicTime(&stTime);
    pstDevInfo->stDevMutexInfo[1].u64DownTime = MI_VIF_TIME_US(stTime);
    CamOsRwsemDownRead(&pstDevInfo->stDevMutex);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_PASS_UnLock(MI_VIF_IMPL_DevRes_t *pstDevInfo)
{
    CamOsTimespec_t stTime;

    pstDevInfo->stDevMutexInfo[0].s8UpFunction = pstDevInfo->stDevMutexInfo[1].s8UpFunction;
    pstDevInfo->stDevMutexInfo[0].u32UpLine = pstDevInfo->stDevMutexInfo[1].u32UpLine;
    pstDevInfo->stDevMutexInfo[0].u64UpTime = pstDevInfo->stDevMutexInfo[1].u64UpTime;
    pstDevInfo->stDevMutexInfo[1].s8UpFunction = (const MI_U8 *)__FUNCTION__;
    pstDevInfo->stDevMutexInfo[1].u32UpLine = 758;
    CamOsGetMonotonicTime(&stTime);
    pstDevInfo->stDevMutexInfo[1].u64UpTime = MI_VIF_TIME_US(stTime);
    CamOsRwsemUpRead(&pstDevInfo->stDevMutex);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_PASS_OnPollingAsyncOutputTaskConfigDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig, MI_U32 u32TimeoutMs, void *pUsrData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_BOOL bNeedAlloc;
    MI_BOOL bOverCnt;

    if (!pUsrData)
    {
        DBG_ERR(773, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }
    if (!pstOutBufConfig)
    {
        DBG_ERR(774, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    pstDevRes->u32AsyncOutPutTaskCnt++;
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 783, "flow dev %d, pollingcnt %d\n", pstDevRes->u8DevId, pstDevRes->u32AsyncOutPutTaskCnt);

    if (!pstDevRes->bEnable || pstOutBufConfig->u16ChnId)
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 788, "dev %d, dev enable %d, chnid %d\n", pstDevRes->u8DevId, pstDevRes->bEnable, pstOutBufConfig->u16ChnId);
        return E_MI_ERR_CHN_NO_CONTENT;
    }

    MI_VIF_PASS_Lock(pstDevRes);
    bNeedAlloc = _MI_VIF_PASS_NeedAllocBuf(pstOutBufConfig, pstDevRes);
    if (_MI_VIF_PASS_CopySaveUserConfig(pstDevRes) || _MI_VIF_PASS_OutputBufferConfig(pstOutBufConfig, pstDevRes) || bNeedAlloc != TRUE)
    {
        s32Ret = E_MI_ERR_CHN_NO_CONTENT;
        pstDevRes->u32RewindCnt = 0;
        goto EXIT;
    }

    bOverCnt = FALSE;
    _MI_VIF_PASS_AdjustFuncRewindStatus(&pstDevRes->u32RewindCnt, &bOverCnt);
    if (bOverCnt == TRUE)
    {
        DBG_WRN(827, "Dev %d, force sleep \n", pstDevRes->u8DevId);
        s32Ret = E_MI_ERR_CHN_NO_CONTENT;
    }

EXIT:
    MI_VIF_PASS_UnLock(pstDevRes);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 837, "flow dev %d, ret %d, bNeedAlloc(%d,%d)\n", pstDevRes->u8DevId, s32Ret,
                   pstOutBufConfig->bNeedAllocOutputBuf[0], pstOutBufConfig->bNeedAllocOutputBuf[1]);

    return s32Ret;
}

mi_sys_TaskPrepareRes_e MI_VIF_PASS_OnPrepareAsyncOutputTaskMetaInfo(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    MI_VIF_DrvChnRes_t *pstDrvChnRes;
    mi_sys_TaskPrepareRes_e eRes = E_MI_SYS_TASK_PREPARE_SUCCESS;

    if (!pUsrData)
    {
        DBG_ERR(853, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }
    if (!pstOutputTask)
    {
        DBG_ERR(854, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    pstDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[pstDevRes->u32MainChnId];
    pstDevRes->u32MetaInfoCnt++;
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 861, "flow dev %d, OutputTaskMetaInfocnt %d \n", pstDevRes->u8DevId, pstDevRes->u32MetaInfoCnt);

    MI_VIF_PASS_Lock(pstDevRes);
    if (pstOutputTask->pastOutputPortBufInfo[0] && pstDrvChnRes->u32NeedNewTaskNum != pstDevRes->u32AsyncLastIsrNum)
    {
        pstDevRes->u32AsyncLastIsrNum++;
    }
    if (_MI_VIF_PASS_SetRealTimeSideBandMsg(pstDevRes, pstOutputTask))
    {
        eRes = E_MI_SYS_TASK_PREPARE_DROP;
    }

    MI_VIF_DEBUG_PrepareOutTaskMetaInfo(pstDevRes, eRes);
    MI_VIF_PASS_UnLock(pstDevRes);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 885, "flow dev %d, ret %d\n", pstDevRes->u8DevId, eRes);

    return eRes;
}

mi_sys_TaskStatus_e MI_VIF_PASS_EnqueueOutputTaskDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    MI_VIF_DrvChnRes_t *pstDrvChnRes;
    mi_sys_TaskStatus_e eStatus;
    MI_BOOL bAllFrameRateCtl = TRUE;
    MI_VIF_PORT PortId = 0;
    MI_S32 s32Ret;

    if (!pUsrData)
    {
        DBG_ERR(902, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    pstDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[pstDevRes->u32MainChnId];
    pstDevRes->u32EnqueCnt++;
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 909, "flow dev %d, enquecnt %d \n", pstDevRes->u8DevId, pstDevRes->u32EnqueCnt);

    if (!pstOutputTask)
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 914, "dev %d, output task null \n", pstDevRes->u8DevId);
        return E_MI_SYS_TASK_RETRY_LATER;
    }

    MI_VIF_PASS_Lock(pstDevRes);
    if (MI_VIF_CHECK_EnqueueInfo(pstDevRes))
    {
        pstDevRes->u32RewindCnt = 0;
        eStatus = E_MI_SYS_TASK_RETRY_LATER;
        goto EXIT;
    }

    if (!(MI_BOOL)_MI_VIF_PASS_HaveOutputBuffer(pstDevRes, pstOutputTask, &bAllFrameRateCtl))
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 931, "dev %d , getbuff allbuffer fail NewTaskNum:%d LastIsrNum:%d \n", pstDevRes->u8DevId,
                       pstDrvChnRes->u32NeedNewTaskNum, pstDevRes->u32AsyncLastIsrNum);
        pstDevRes->u32RewindCnt = 0;
        eStatus = E_MI_SYS_TASK_RETRY_LATER;
        goto EXIT;
    }

    pstDevRes->u32AsyncLastIsrNum = pstDrvChnRes->u32NeedNewTaskNum;
    if (_MI_VIF_IMPL_PortCfg(pstDevRes->u8DevId, PortId))
    {
        DBG_ERR(940, "Dev %d, Port %d, PortCfg fail, retry later \n", pstDevRes->u8DevId, PortId);
        pstDevRes->u32RewindCnt = 0;
        eStatus = E_MI_SYS_TASK_RETRY_LATER;
        goto EXIT;
    }

    if (MI_VIF_DRVCFG_PortEnable(pstDevRes->u8DevId, PortId))
    {
        DBG_ERR(956, "Dev %d, Port %d, port enable fail, retry later \n", pstDevRes->u8DevId, PortId);
        pstDevRes->u32RewindCnt = 0;
        eStatus = E_MI_SYS_TASK_RETRY_LATER;
        goto EXIT;
    }

    if (!MI_VIF_CHECK_CanUnmask(pstDevRes, pstOutputTask))
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 975, "dev %d isp has not enqueue\n", pstDevRes->u8DevId);
        pstDevRes->u32RewindCnt = 0;
        eStatus = E_MI_SYS_TASK_RETRY_LATER;
        goto EXIT;
    }

    s32Ret = _MI_VIF_PASS_QueueFrameBuffer(pstDevRes->u8DevId, pstOutputTask, PortId);
    if (s32Ret)
    {
        if (s32Ret != MI_ERR_VIF_BUF_FULL)
        {
            DBG_ERR(995, "Dev %d, Port %d, QueueFrmaeBuffer fail, retry later \n", pstDevRes->u8DevId, PortId);
        }
        pstDevRes->u32RewindCnt = 0;
        eStatus = E_MI_SYS_TASK_RETRY_LATER;
        goto EXIT;
    }

    if (pstOutputTask->pastOutputPortBufInfo[PortId])
    {
        CamOsAtomicIncReturn(&pstDevRes->stPortRes[PortId].stAtomTask);
    }
    MI_VIF_IMPL_StreamOnOff(pstDevRes->u8DevId, TRUE);
    pstDevRes->u32RewindCnt = 0;
    pstDevRes->u32EnqRunCnt++;
    pstOutputTask->pOutputTaskDrvPrivData = (void *)pstDevRes->u32AsyncLastIsrNum;
    eStatus = E_MI_SYS_TASK_RUNING;

EXIT:
    MI_VIF_PASS_UnLock(pstDevRes);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1063, "flow dev %d, ret %d \n", pstDevRes->u8DevId, eStatus);

    return eStatus;
}

MI_S32 MI_VIF_PASS_BarrierOutputTaskDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    MI_S32 s32Ret = MI_SUCCESS;

    if (!pUsrData)
    {
        DBG_ERR(1078, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    pstDevRes->u32BarrierCnt++;
    MI_VIF_PASS_Lock(pstDevRes);
    if (!pstDevRes->bEnable)
    {
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
    }
    MI_VIF_PASS_UnLock(pstDevRes);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1093, "flow dev %d, barrierCnt %d ret %d \n", pstDevRes->u8DevId, pstDevRes->u32BarrierCnt, s32Ret);

    return s32Ret;
}

mi_sys_TaskStatus_e MI_VIF_PASS_CheckOutputTaskStatusDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U64 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;
    MI_BOOL bFrameMode;

    pstDevRes->u32CheckCnt++;
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1112, "flow dev %d, checkcnt %d \n", pstDevRes->u8DevId, pstDevRes->u32CheckCnt);

    MI_VIF_PASS_Lock(pstDevRes);
    bFrameMode = MI_VIF_CHECK_IsFrameMode(pstOutputTask);
    if (bFrameMode)
    {
        _MI_VIF_PASS_IsFrameModeDone(pstDevRes, pstOutputTask, &eStatus);
        if (eStatus == E_MI_SYS_TASK_DONE)
        {
            _MI_VIF_PASS_SetOutPutPortTaskInfo(pstDevRes, pstOutputTask);
        }
    }
    else
    {
        _MI_VIF_PASS_IsRealtimeModeDone(pstDevRes, pstOutputTask, &eStatus);
    }

    MI_VIF_DEBUG_CheckOutputTaskStatusDev(pstDevRes, pstOutputTask, bFrameMode, eStatus);
    MI_VIF_PASS_UnLock(pstDevRes);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1135, "flow dev %d, ret %d \n", pstDevRes->u8DevId, eStatus);

    return eStatus;
}

mi_sys_TaskStatus_e MI_VIF_PASS_DequeueOutputTaskDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_DONE;
    MI_VIF_PORT PortId = 0;
    CamOsTimespec_t stTime;
    MI_U64 u64Time;

    pstDevRes->u32DequeCnt++;
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1151, "flow dev %d, dequecnt %d \n", pstDevRes->u8DevId, pstDevRes->u32DequeCnt);

    MI_VIF_PASS_Lock(pstDevRes);
    if (pstOutputTask->pastOutputPortBufInfo[PortId])
    {
        if (CamOsAtomicRead(&pstDevRes->stPortRes[PortId].stAtomTask) <= 0)
        {
            DBG_WRN(1162, "dev%d port%d atom<=0 \n", pstDevRes->u8DevId, PortId);
            eStatus = E_MI_SYS_TASK_DROP;
            goto EXIT;
        }
        CamOsAtomicDecReturn(&pstDevRes->stPortRes[PortId].stAtomTask);
        if (pstDevRes->u8IrInfo & 0xf0)
        {
            if (pstDevRes->u8IrInfo >> 4 == 3)
            {
                pstOutputTask->pastOutputPortBufInfo[PortId]->u32IrFlag = 0;
                eStatus = E_MI_SYS_TASK_DROP;
                goto EXIT;
            }
            CamOsSpinLockIrqSave(&pstDevRes->stSpinlock);
            pstOutputTask->pastOutputPortBufInfo[PortId]->u32IrFlag = (pstDevRes->u8IrInfo >> 5) | 2;
            CamOsSpinUnlockIrqRestore(&pstDevRes->stSpinlock);
            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1182, " dev %d PWM irflag:%d! task:%p @:%llu \n", pstDevRes->u8DevId,
                           pstOutputTask->pastOutputPortBufInfo[PortId]->u32IrFlag, pstOutputTask, CamOsGetTimeInMs());
        }
    }

    CamOsGetMonotonicTime(&stTime);
    u64Time = MI_VIF_TIME_US(stTime);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_LATENCY, 1189, "vif dev%d, dequeue time %llu, phyaddr %llu\n", pstDevRes->u8DevId, u64Time,
                   pstOutputTask->pastOutputPortBufInfo[PortId]->stFrameData.phyAddr[0]);

EXIT:
    MI_VIF_PASS_UnLock(pstDevRes);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1195, "flow dev %d, ret %d \n", pstDevRes->u8DevId, eStatus);

    return eStatus;
}

MI_S32 MI_VIF_PASS_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_BUG_ON(1207, !pstPortBindCaps);

    pstPortBindCaps->u16ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    if (pstChnCurOutputPort->u8PortId == 0 && (pstChnPeerInputPort->eModId == E_MI_MODULE_ID_ISP || pstChnPeerInputPort->eModId == E_MI_MODULE_ID_SCL))
    {
        pstPortBindCaps->u16ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_REALTIME;
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_PASS_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 MI_VIF_PASS_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 MI_VIF_PASS_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_U8 u8GroupId = MI_VIF_GROUP_OF(pstChnCurOutputPort->u8DevId);
    MI_U8 u8DevId = MI_VIF_DEV_OF(pstChnCurOutputPort->u8DevId);
    MI_U8 u8PortId = pstChnCurOutputPort->u8PortId;
    MI_VIF_IMPL_DevRes_t *pstDevRes = &gp_stVifModRes->stGroupRes[u8GroupId].stDevRes[u8DevId];
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[u8PortId];

    DBG_ENTER(1250, "output(%d,%d,%d,%d,%d), input(%d,%d,%d,%d, %d), bindtype %d \n", pstChnCurOutputPort->eModId, pstChnCurOutputPort->u8DevId,
              pstChnCurOutputPort->u16ChnId, pstChnCurOutputPort->u8PassId, pstChnCurOutputPort->u8PortId, pstChnPeerInputPort->eModId,
              pstChnPeerInputPort->u8DevId, pstChnPeerInputPort->u16ChnId, pstChnPeerInputPort->u8PassId, pstChnPeerInputPort->u8PortId,
              pstBindSetting->u16BindMode);

    MI_VIF_IMPL_LockDev(pstDevRes);
    if (pstChnCurOutputPort->u8PortId == 0 && pstBindSetting->u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        pstPortRes->u16InitAtom = 0;
        if (MI_VIF_CHECK_RealtimeBindCheck(pstDevRes, pstChnPeerInputPort->eModId))
        {
            return MI_VIF_FAIL;
        }
    }
    CamOsMemcpy(&pstPortRes->stBindModeInfo, pstChnPeerInputPort, sizeof(mi_sys_BindChnPort_t));
    CamOsMemcpy(&pstPortRes->stBindSetting, pstBindSetting, sizeof(mi_sys_BindSetting_t));
    CamOsMemcpy(&pstDevRes->stChnInputPort, pstChnPeerInputPort, sizeof(mi_sys_BindChnPort_t));
    MI_VIF_IMPL_UnLockDev(pstDevRes);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_PASS_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    MI_VIF_DEV DevId = pstChnCurOutputPort->u8DevId;
    MI_U8 u8PortId = pstChnCurOutputPort->u8PortId;
    MI_VIF_IMPL_DevRes_t *pstDevRes = MI_VIF_DEV_RES(DevId);
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[u8PortId];

    DBG_ENTER(1291, "output(%d,%d,%d,%d,%d), input(%d,%d,%d,%d, %d), unbind\n", pstChnCurOutputPort->eModId, pstChnCurOutputPort->u8DevId,
              pstChnCurOutputPort->u16ChnId, pstChnCurOutputPort->u8PassId, pstChnCurOutputPort->u8PortId, pstChnPeerInputPort->eModId,
              pstChnPeerInputPort->u8DevId, pstChnPeerInputPort->u16ChnId, pstChnPeerInputPort->u8PassId, pstChnPeerInputPort->u8PortId);

    MI_VIF_IMPL_LockDev(pstDevRes);
    if (pstPortRes->bEnable && pstPortRes->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME && pstPortRes->stBindModeInfo.eModId == E_MI_MODULE_ID_ISP)
    {
        if (MI_VIF_DRVCFG_StreamOnOff(DevId, FALSE, TRUE))
        {
            DBG_INFO(1303, "VIF %u Realtime ISP Mask Fail!", DevId);
        }
        if (CamOsAtomicRead(&gp_stVifModRes->u32RealtimeBindCnt) > 0)
        {
            CamOsAtomicDecReturn(&gp_stVifModRes->u32RealtimeBindCnt);
        }
        gp_stVifModRes->u32DevMultiMask &= ~(1 << DevId);
    }
    CamOsMemset(&pstPortRes->stBindModeInfo, 0, sizeof(mi_sys_BindChnPort_t));
    CamOsMemset(&pstPortRes->stBindSetting, 0, sizeof(mi_sys_BindSetting_t));
    pstPortRes->bFrc = FALSE;
    pstPortRes->stBindModeInfo.eModId = E_MI_MODULE_ID_MAX;
    pstPortRes->stBindSetting.u16BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    MI_VIF_IMPL_UnLockDev(pstDevRes);

    return MI_SUCCESS;
}

MI_U32 MI_VIF_PASS_OnPmSuspendNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    CamOsTimespec_t stTime;
    MI_U64 u64EnterTime;
    MI_U64 u64ExitTime;
    MI_U32 u32Ret;

    if (!pUsrData)
    {
        DBG_ERR(1329, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    CamOsGetMonotonicTime(&stTime);
    u64EnterTime = MI_VIF_TIME_US(stTime);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1335, "flow dev %d EnterTime %llu\n", pstDevRes->u8DevId, u64EnterTime);

    MI_VIF_IMPL_LockDev(pstDevRes);
    u32Ret = MI_VIF_DRVCFG_PreSuspend(pstDevRes->u8DevId);
    if (u32Ret)
    {
        DBG_ERR(1342, "Dev %d,PreSuspend fail\n", pstDevRes->u8DevId);
    }
    else if (pstDevRes->pstHwTimer)
    {
        MI_VIF_IMPL_HwTimerHandler(pstDevRes);
        MI_VIF_IMPL_DisableHwTimer(pstDevRes->u8DevId);
    }
    MI_VIF_IMPL_UnLockDev(pstDevRes);

    CamOsGetMonotonicTime(&stTime);
    u64ExitTime = MI_VIF_TIME_US(stTime);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1357, "flow dev %d ExitTime %llu, CostTime %llu, ret %d\n", pstDevRes->u8DevId, u64ExitTime,
                   u64ExitTime > u64EnterTime ? u64ExitTime - u64EnterTime : u64EnterTime - u64ExitTime, u32Ret);

    return u32Ret;
}

MI_S32 MI_VIF_PASS_OnSuspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    MI_VIF_IMPL_PortRes_t *pstPortRes;
    MI_VIF_DrvChnRes_t *pstDrvChnRes;
    CamOsTimespec_t stTime;
    MI_U64 u64EnterTime;
    MI_U64 u64ExitTime;
    MI_S32 s32Ret;

    if (!pUsrData)
    {
        DBG_ERR(1371, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    pstDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[pstDevRes->u32MainChnId];
    CamOsGetMonotonicTime(&stTime);
    u64EnterTime = MI_VIF_TIME_US(stTime);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1380, "flow dev %d EnterTime %llu\n", pstDevRes->u8DevId, u64EnterTime);

    MI_VIF_IMPL_LockDev(pstDevRes);
    pstPortRes = &MI_VIF_DEV_RES(pstDevRes->u8DevId)->stPortRes[0];
    if (pstPortRes->bEnable == TRUE && CamOsAtomicRead(&pstPortRes->stAtomTask))
    {
        DBG_WRN(1392, "Dev %d port %d atom %d\n", pstDevRes->u8DevId, 0, CamOsAtomicRead(&pstPortRes->stAtomTask));
    }
    pstPortRes->bFrc = FALSE;

    s32Ret = MI_VIF_DRVCFG_Suspend(pstDevRes->u8DevId);
    if (s32Ret)
    {
        DBG_ERR(1402, "Dev %d,Suspend fail\n", pstDevRes->u8DevId);
    }
    else
    {
        pstDrvChnRes->u32NeedNewTaskNum = pstDrvChnRes->u32FramestartNum;
        pstDrvChnRes->u32NeedDeqTaskNum = pstDrvChnRes->u32FramestartNum;
    }
    MI_VIF_IMPL_UnLockDev(pstDevRes);

    CamOsGetMonotonicTime(&stTime);
    u64ExitTime = MI_VIF_TIME_US(stTime);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1414, "flow dev %d ExitTime %llu, CostTime %llu, ret %d, new %d, deq %d\n", pstDevRes->u8DevId,
                   u64ExitTime, u64ExitTime > u64EnterTime ? u64ExitTime - u64EnterTime : u64EnterTime - u64ExitTime, s32Ret,
                   pstDrvChnRes->u32NeedNewTaskNum, pstDrvChnRes->u32NeedDeqTaskNum);

    return s32Ret;
}

MI_U32 MI_VIF_PASS_OnPmResumeNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    CamOsTimespec_t stTime;
    MI_U64 u64EnterTime;
    MI_U64 u64ExitTime;
    MI_U32 u32Ret;

    if (!pUsrData)
    {
        DBG_ERR(1426, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    CamOsGetMonotonicTime(&stTime);
    u64EnterTime = MI_VIF_TIME_US(stTime);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1432, "flow dev %d EnterTime %llu\n", pstDevRes->u8DevId, u64EnterTime);

    MI_VIF_IMPL_LockDev(pstDevRes);
    u32Ret = MI_VIF_DRVCFG_ExitPreSuspend(pstDevRes->u8DevId);
    if (u32Ret)
    {
        DBG_ERR(1439, "Dev %d,ExitPreSuspend fail\n", pstDevRes->u8DevId);
    }
    MI_VIF_IMPL_UnLockDev(pstDevRes);

    CamOsGetMonotonicTime(&stTime);
    u64ExitTime = MI_VIF_TIME_US(stTime);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1447, "flow dev %d ExitTime %llu, CostTime %llu, ret %d\n", pstDevRes->u8DevId, u64ExitTime,
                   u64ExitTime > u64EnterTime ? u64ExitTime - u64EnterTime : u64EnterTime - u64ExitTime, u32Ret);

    return u32Ret;
}

MI_S32 MI_VIF_PASS_OnResume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    MI_VIF_DrvChnRes_t *pstDrvChnRes;
    CamOsTimespec_t stTime;
    MI_U64 u64EnterTime;
    MI_U64 u64ExitTime;
    MI_S32 s32Ret;

    if (!pUsrData)
    {
        DBG_ERR(1461, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    pstDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[pstDevRes->u32MainChnId];
    CamOsGetMonotonicTime(&stTime);
    u64EnterTime = MI_VIF_TIME_US(stTime);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1471, "flow dev %d EnterTime %llu\n", pstDevRes->u8DevId, u64EnterTime);

    MI_VIF_IMPL_LockDev(pstDevRes);
    s32Ret = MI_VIF_DRVCFG_Resume(pstDevRes->u8DevId);
    if (s32Ret)
    {
        DBG_ERR(1478, "Dev %d,Resume fail\n", pstDevRes->u8DevId);
    }
    else
    {
        MI_VIF_IMPL_SleepModeParamUpdate(pstDevRes);
        if (pstDevRes->bEnable == TRUE)
        {
            pstDrvChnRes->u32NeedNewTaskNum++;
            g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0, 0, 0);
        }
    }
    MI_VIF_IMPL_UnLockDev(pstDevRes);

    CamOsGetMonotonicTime(&stTime);
    u64ExitTime = MI_VIF_TIME_US(stTime);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1494, "flow dev %d ExitTime %llu, CostTime %llu, ret %d, new %d deq %d\n", pstDevRes->u8DevId,
                   u64ExitTime, u64ExitTime > u64EnterTime ? u64ExitTime - u64EnterTime : u64EnterTime - u64ExitTime, s32Ret,
                   pstDrvChnRes->u32NeedNewTaskNum, pstDrvChnRes->u32NeedDeqTaskNum);

    return s32Ret;
}
