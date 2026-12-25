#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vif_datatype.h"
#include "../../../interface/include/internal/kernel/mi_common_internal.h"
#include "../../../interface/include/internal/kernel/mi_print.h"
#include "../../../interface/include/sensor/mi_sensor_internal.h"
#include "../../../interface/include/sys/mi_sys_internal.h"
#include "../../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../sys/hal_common/mhal_cmdq.h"
#include "mi_vif_impl.h"
#include "mi_vif_impl_datatype.h"
#include "mi_vif_local.h"

#define MI_VIF_PASS_REWIND_MAX    100
#define MI_VIF_PASS_SUSPEND_RETRY 50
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

static void _MI_VIF_PASS_FindBufferByTaskId(MI_VIF_IMPL_PortRes_t *pstPortRes, MI_U32 u32OutputId, MI_U32 u32TaskId, MI_VIF_IMPL_BufferInfo_t **ppstBufferInfo)
{
    MI_VIF_IMPL_BufferInfo_t *pstNode;
    MI_VIF_IMPL_BufferInfo_t *pstNext;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstNode, pstNext, &pstPortRes->stBufferListHead, stBufferListNode)
    {
        if (pstNode->bFramedone && pstNode->u32TaskId == u32TaskId && pstNode->u32OutputId == u32OutputId)
        {
            *ppstBufferInfo = pstNode;
            break;
        }
    }
}

static MI_S32 _MI_VIF_PASS_SetRealTimeSideBandMsg(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U32 u32LastFrame)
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
            DBG_ERR(777, "[%s] groupId%d dev%d Get SNR pad id err!\n", __FUNCTION__, GroupId, DevId);
        }
        pstOutputTask->pastOutputPortBufInfo[0]->u64SidebandMsg = (MI_U64)(u32LastFrame | 0x70000000) << 32 | u8SnrPad;
        pstOutputTask->pastOutputPortBufInfo[0]->u64SidebandMsg |= 0x800000000000000ULL;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_PASS_SetOutputTaskDropFlag(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    if (pstOutputTask->pastOutputPortBufInfo[0] && pstDevRes->stForceFrameParams.u32ForceFrameCnt && pstDevRes->stForceFrameParams.u32DropCnt)
    {
        MI_SYS_Proc_Print(4, 0, "\001" "c" "\001" "7", "\x1b[1;37m", "[%s]:[%d] vif stForceFrameParam  control drop, cnt:%d\n",
                          IS_PRINT_MATCH_vif, "", "", "", __FUNCTION__, 802, pstDevRes->stForceFrameParams.u32DropCnt);
        pstOutputTask->pastOutputPortBufInfo[0]->bDrop = TRUE;
        pstDevRes->stForceFrameParams.u32DropCnt--;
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
    MI_BOOL bRealtime = pstPortRes->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME;
    MI_U8 u8HdrNum = pstGroupRes->stGroupAttr.eHDRFusionTpye + 1;
    MI_U8 i;

    if (!pstPortRes->bEnable)
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 165, "Dev%d, port%d, porten %d", pstDevRes->u8DevId, PortId, pstPortRes->bEnable);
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
        pstBufConf->bCrcCheck = bRealtime ? FALSE : pstModuleCtlAttr->stGroupCtlAttr[GroupId].stDevCtlAttr[MI_VIF_DEV_OF(DevId)].stPortCtlAttr[PortId].bCrcEnable;
        pstBufConf->stFrameCfg.u16Height = pstPortRes->stOutputPortAttr.stDestSize.u16Height + pstPortRes->u32OutputExtHeight;
        if (!bRealtime)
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
            pstBufConf->bCrcCheck = bRealtime ? FALSE : pstModuleCtlAttr->stGroupCtlAttr[GroupId].stDevCtlAttr[MI_VIF_DEV_OF(DevId)].stPortCtlAttr[PortId].bCrcEnable;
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
    MI_BOOL bDone;

    if (!pstDevRes->stPortRes[0].bEnable)
    {
        *peStatus = E_MI_SYS_TASK_DROP;
        bDone = TRUE;
    }
    else if (pstDrvChnRes->u32NeedDeqTaskNum >= (MI_U32)pstOutputTask->pOutputTaskDrvPrivData)
    {
        *peStatus = E_MI_SYS_TASK_DONE;
        bDone = TRUE;
    }
    else
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 605, "privdata %d,  DeqTaskNum %d \n",
                       (MI_U32)pstOutputTask->pOutputTaskDrvPrivData, pstDrvChnRes->u32NeedDeqTaskNum);
        *peStatus = E_MI_SYS_TASK_RUNING;
        bDone = FALSE;
    }

    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_BUFFER, 616, "check realtime dev %d,chn %d , ret %d, privdata/DeqTaskNum(%d,%d)\n",
                   pstDevRes->u8DevId, pstDrvChnRes->u32ChnId, *peStatus, (MI_U32)pstOutputTask->pOutputTaskDrvPrivData, pstDrvChnRes->u32NeedDeqTaskNum);

    return bDone;
}

static MI_BOOL _MI_VIF_PASS_CheckVifBuffNeedDrop(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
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
            if (pstOutputTask->pastOutputPortBufInfo[PortId]->u32SequenceNumber != pstNode->u32TaskId || pstNode->bFramedone != TRUE)
            {
                continue;
            }
            if (!pstPortRes->bEnable || pstNode->bNeedDrop == TRUE)
            {
                bNeedDrop = TRUE;
            }
            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_BUFFER, 548, "DevId%d, port%d, phyaddr:0x%llx, bSkipFrame:%d, bNeeddrop:%d\n",
                           pstDevRes->u8DevId, PortId, pstNode->phyAddr, pstNode->bSkipFrame, pstNode->bNeedDrop);
        }
    }

    return bNeedDrop;
}

static MI_S32 _MI_VIF_PASS_SetMultiPlaneFrameId(MI_VIF_IMPL_DevRes_t *pstDevRes, MI_VIF_IMPL_PortRes_t *pstPortRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SYS_BufInfo_t *pstBufInfo = pstOutputTask->pastOutputPortBufInfo[pstPortRes->u8PortId];
    MI_U32 u32HdrNum = gp_stVifModRes->stGroupRes[MI_VIF_GROUP_OF(pstDevRes->u8DevId)].stGroupAttr.eHDRFusionTpye + 1;
    MI_U32 u32TaskId = pstBufInfo->u32SequenceNumber;
    MI_VIF_IMPL_OutputNode_t *pstOutputNode;
    MI_VIF_IMPL_BufferInfo_t *pstBuffer;
    MI_U8 u8PlaneId = 0;
    MI_U32 i = 0;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstOutputNode, &pstPortRes->stDrvOutputListHead, stOutputListNode)
    {
        pstBuffer = NULL;
        if (i % u32HdrNum == 0)
        {
            _MI_VIF_PASS_FindBufferByTaskId(pstPortRes, pstOutputNode->stDrvOutputRes->u32OutputId, u32TaskId, &pstBuffer);
            if (pstBuffer && u8PlaneId < MI_SYS_MAX_SUB_PLANE_CNT)
            {
                pstBufInfo->stFrameDataMultiPlane.stSubPlanes[u8PlaneId].u64FrameId = pstBuffer->u64MetaData + pstPortRes->u32EventCnt[0];
                MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 697, "Dev %d Multi Plane buff id %d meta 0x%llx \n", pstDevRes->u8DevId,
                               u8PlaneId, pstBufInfo->stFrameDataMultiPlane.stSubPlanes[u8PlaneId].u64FrameId);
            }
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
    MI_VIF_IMPL_OutputNode_t *pstOutputNode;
    MI_VIF_IMPL_BufferInfo_t *pstBuffer = NULL;
    MI_U32 u32TaskId;

    if (!pstBufInfo)
    {
        return MI_SUCCESS;
    }

    if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        _MI_VIF_PASS_SetMultiPlaneFrameId(pstDevRes, pstPortRes, pstOutputTask);
        return MI_SUCCESS;
    }

    u32TaskId = pstBufInfo->u32SequenceNumber;
    pstOutputNode = CAM_OS_LIST_LAST_ENTRY(&pstPortRes->stDrvOutputListHead, MI_VIF_IMPL_OutputNode_t, stOutputListNode);
    _MI_VIF_PASS_FindBufferByTaskId(pstPortRes, pstOutputNode->stDrvOutputRes->u32OutputId, u32TaskId, &pstBuffer);
    if (pstBuffer)
    {
        pstPortRes->u64SysPtsOffset = pstBuffer->u64MetaData + u32TaskId;
        pstOutputTask->pastOutputPortBufInfo[0]->u64Pts = pstBuffer->u64Pts;
        if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            pstBufInfo->stFrameData.eFieldType = pstDevRes->stDevAttr.eField;
        }
        pstBufInfo->u64SidebandMsg = (pstPortRes->u64SysPtsOffset & 0xffffffffffffffULL) | 0x8800000000000000ULL;
    }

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
            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 71, "dev %d port%d bindmode %d, atom %d, initatom %d \n", pstDevRes->u8DevId, PortId,
                           pstPortRes->stBindSetting.u16BindMode, CamOsAtomicRead(&pstPortRes->stAtomTask), pstPortRes->u16InitAtom);
            pstOutBufConfig->bNeedAllocOutputBuf[PortId] = FALSE;
        }
        else if (pstDrvChnRes->u32NeedNewTaskNum == pstDevRes->u32AsyncLastIsrNum && pstPortRes->bFrc)
        {
            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 91, "dev %d port%d NeedNewTaskNum %d, AsyncLastIsrNum %d Frc:%d\n", pstDevRes->u8DevId,
                           PortId, pstDrvChnRes->u32NeedNewTaskNum, pstDevRes->u32AsyncLastIsrNum, pstPortRes->bFrc);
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
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 116, "Dev%d, port%d, porten %d", pstDevRes->u8DevId, PortId, pstPortRes->bEnable);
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

static void _MI_VIF_PASS_DequeVifFramebuffer(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_VIF_PORT PortId = 0;
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[PortId];
    MI_VIF_IMPL_BufferInfo_t *pstNode;
    MI_VIF_IMPL_BufferInfo_t *pstNext;
    MI_U32 u32TaskId;

    if (pstOutputTask->pastOutputPortBufInfo[PortId])
    {
        u32TaskId = pstOutputTask->pastOutputPortBufInfo[PortId]->u32SequenceNumber;
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstNode, pstNext, &pstPortRes->stBufferListHead, stBufferListNode)
        {
            if (pstNode->u32TaskId == u32TaskId)
            {
                MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_BUFFER, 579, "Dev:%d port:%d Addr:0x%llx TaskId:%d Meta:0x%llx\n", pstDevRes->u8DevId,
                               PortId, pstNode->phyAddr, pstNode->u32TaskId, pstPortRes->u64SysPtsOffset);
                CAM_OS_LIST_DEL(&pstNode->stBufferListNode);
                CamOsMemCacheFree(&pstDevRes->stDevCachePool, pstNode);
            }
        }
    }
}

void _MI_VIF_PASS_CheckFrameModeBuff(MI_VIF_DEV DevId)
{
    MI_VIF_IMPL_PortRes_t *pstPortRes = &MI_VIF_DEV_RES(DevId)->stPortRes[0];
    MI_VIF_IMPL_OutputNode_t *pstOutputNode;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstOutputNode, &pstPortRes->stDrvOutputListHead, stOutputListNode)
    {
        MI_VIF_IMPL_BuffDoneCheck(DevId, 0, pstOutputNode->stDrvOutputRes->u32OutputId);
    }
}

static MI_U32 _MI_VIF_PASS_GetFrameDoneCnt(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[0];
    MI_SYS_BufInfo_t *pstBufInfo = pstOutputTask->pastOutputPortBufInfo[0];
    MI_U32 u32TaskId = pstBufInfo ? pstBufInfo->u32SequenceNumber : 0;
    MI_VIF_IMPL_BufferInfo_t *pstNode;
    MI_U32 u32Cnt = 0;

    _MI_VIF_PASS_CheckFrameModeBuff(pstDevRes->u8DevId);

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
        bNeedDrop = _MI_VIF_PASS_CheckVifBuffNeedDrop(pstDevRes, pstOutputTask);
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

    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_BUFFER, 659, "check framemode dev %d, ret %d, wait/framedone cnt(%d,%d)\n", pstDevRes->u8DevId,
                   *peStatus, u32WaitCnt, u32DoneCnt);

    return bDone;
}

static MI_S32 _MI_VIF_PASS_QueueFrameList(MI_VIF_DEV DevId, MI_VIF_BuffInfo_t *pstBuffInfo)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = MI_VIF_DEV_RES(DevId);
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[0];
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
            DBG_ERR(298, "dev %d, port %d, mem alloc failed !!!\n", DevId, 0);
            return MI_ERR_VIF_INVALID_PARA;
        }

        CamOsMemset(pstNode, 0, sizeof(MI_VIF_IMPL_BufferInfo_t));
        if (pstBuffInfo->u8SkipFrame == TRUE)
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
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[0];
    MI_VIF_IMPL_OutputNode_t *pstOutputNode;
    MI_VIF_DrvOutputRes_t *pstDrvOutputRes;
    MI_VIF_BuffInfo_t stBuffInfo;

    if (CAM_OS_LIST_EMPTY(&pstPortRes->stDrvOutputListHead) || !&pstOutputTask->pastOutputPortBufInfo[0])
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
        && (pstPortRes->stBindModeInfo.eModId >= E_MI_MODULE_ID_MAX || pstOutputTask->bOutputPortMaskedByFrmrateCtrl[0] != TRUE))
    {
        return MI_SUCCESS;
    }
    if (pstOutputTask->bOutputPortMaskedByFrmrateCtrl[0])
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

    if (MI_VIF_CHECK_BufferListAvailable(DevId, 0, stBuffInfo.u64PhyAddr))
    {
        return MI_ERR_VIF_BUF_FULL;
    }

    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_BUFFER, 392,
                   "MI_VIF_DRVCFG_QueueFrameBuffer:DevId%d, port%d, crop(%d,%d,%d,%d), eFieldType %d, fbaddr 0x%llx, bFrc %d, bEraseBuffer %d, CRCMode %d, bSkip %d, TaskId %u\n",
                   DevId, 0, stBuffInfo.nCropX, stBuffInfo.nCropY, stBuffInfo.nCropW, stBuffInfo.nCropH, stBuffInfo.eFieldType, stBuffInfo.u64PhyAddr[0],
                   pstOutputTask->bOutputPortMaskedByFrmrateCtrl[0], pstPortRes->stPortDbgInfo.bEraseBuffer, stBuffInfo.eCrcMode, stBuffInfo.u8SkipFrame,
                   pstDrvOutputRes->stOutputBufferInfo.u32TaskId);

    if (MI_VIF_DRVCFG_QueueFrameBuffer(DevId, 0, &stBuffInfo) || _MI_VIF_PASS_QueueFrameList(DevId, &stBuffInfo))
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
        DBG_WRN(236, "rewind over cnt %d\n", MI_VIF_PASS_REWIND_MAX);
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
    pstDevInfo->stDevMutexInfo[1].u32DownLine = 818;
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
    pstDevInfo->stDevMutexInfo[1].u32UpLine = 831;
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
        DBG_ERR(846, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }
    if (!pstOutBufConfig)
    {
        DBG_ERR(847, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    pstDevRes->u32AsyncOutPutTaskCnt++;
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 855, "flow dev %d, pollingcnt %d \n", pstDevRes->u8DevId, pstDevRes->u32AsyncOutPutTaskCnt);

    if (!pstDevRes->bEnable || pstOutBufConfig->u16ChnId)
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 860, "dev %d, dev enable %d, chnid %d\n", pstDevRes->u8DevId, pstDevRes->bEnable, pstOutBufConfig->u16ChnId);
        return E_MI_ERR_CHN_NO_CONTENT;
    }

    MI_VIF_PASS_Lock(pstDevRes);
    if (pstDevRes->stSleepModeParams.bSleepEnable == TRUE && !pstDevRes->stSleepModeParams.u32FrameCntBeforeSleep)
    {
        s32Ret = E_MI_ERR_CHN_NO_CONTENT;
        pstDevRes->u32RewindCnt = 0;
        goto EXIT;
    }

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
        DBG_WRN(905, "Dev %d, force sleep \n", pstDevRes->u8DevId);
        s32Ret = E_MI_ERR_CHN_NO_CONTENT;
    }

EXIT:
    MI_VIF_PASS_UnLock(pstDevRes);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 915, "flow dev %d, ret %d, bNeedAlloc(%d,%d)\n", pstDevRes->u8DevId, s32Ret,
                   pstOutBufConfig->bNeedAllocOutputBuf[0], pstOutBufConfig->bNeedAllocOutputBuf[1]);

    return s32Ret;
}

MI_S32 MI_VIF_PASS_OnOutputPortBufReleaseDev(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstCurPort, MI_SYS_BufInfo_t *pstBufInfo)
{
    MI_VIF_DEV DevId;
    MI_VIF_PORT PortId;
    MI_VIF_GROUP GroupId;
    MI_VIF_IMPL_DevRes_t *pstDevRes;
    MI_VIF_IMPL_PortRes_t *pstPortRes;
    MI_BOOL bRealtime;
    MI_U8 u8SnrPad = 0;
    MI_U8 u8PlaneId = 0;
    MI_U32 u32PmStatus = 2;

    if (!pstCurPort)
    {
        DBG_ERR(937, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }
    if (!pstBufInfo)
    {
        DBG_ERR(938, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    DevId = pstCurPort->u8DevId;
    PortId = pstCurPort->u8PortId;
    GroupId = MI_VIF_GROUP_OF(DevId);
    pstDevRes = &gp_stVifModRes->stGroupRes[GroupId].stDevRes[MI_VIF_DEV_OF(DevId)];
    pstPortRes = &pstDevRes->stPortRes[PortId];
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 941, "flow dev %d\n", pstDevRes->u8DevId);
    g_mi_sensor_internal_apis.DRV_SENSOR_IF_Dev2SnrPadId(GroupId, DevId, &u8SnrPad, &u8PlaneId);
    if (!pstPortRes->bEnable)
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 947, "Dev%d, port%d, porten %d", pstDevRes->u8DevId, PortId, pstPortRes->bEnable);
        return MI_ERR_VIF_INVALID_DEVID;
    }

    MI_VIF_PASS_Lock(pstDevRes);
    bRealtime = pstPortRes->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME;
    if (bRealtime && pstDevRes->stSleepModeParams.bSleepEnable == TRUE && pstDevRes->stSleepModeParams.u32FrameCntBeforeSleep == 0
        && pstBufInfo->u64SidebandMsg >> 60 == 7 && ((pstBufInfo->u64SidebandMsg >> 32) & 1))
    {
        g_mi_sensor_internal_apis.mi_sensor_GetSnrPmStatus(u8SnrPad, &u32PmStatus);
        if (!u32PmStatus)
        {
            g_mi_sensor_internal_apis.mi_sensor_PreSuspend(u8SnrPad);
            CamOsPrintf("[pad:%d]sensor suspend>>>\n", u8SnrPad);
        }
    }
    MI_VIF_PASS_UnLock(pstDevRes);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 980, "flow dev %d, eVifWorkMode: %d, bSleepEnable %d, u32FrameCntBeforeSleep %d, sidebandmsg %lld\n",
                   pstDevRes->u8DevId, bRealtime ? E_MI_VIF_PORT_WORK_MODE_REALTIME : E_MI_VIF_PORT_WORK_MODE_FRAMEMODE,
                   pstDevRes->stSleepModeParams.bSleepEnable, pstDevRes->stSleepModeParams.u32FrameCntBeforeSleep, pstBufInfo->u64SidebandMsg);

    return MI_SUCCESS;
}

mi_sys_TaskPrepareRes_e MI_VIF_PASS_OnPrepareAsyncOutputTaskMetaInfo(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    MI_VIF_DrvChnRes_t *pstDrvChnRes;
    mi_sys_TaskPrepareRes_e eRes = E_MI_SYS_TASK_PREPARE_SUCCESS;
    MI_U32 u32LastFrame = FALSE;

    if (!pUsrData)
    {
        DBG_ERR(997, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }
    if (!pstOutputTask)
    {
        DBG_ERR(998, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    pstDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[pstDevRes->u32MainChnId];
    pstDevRes->u32MetaInfoCnt++;
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1005, "flow dev %d, OutputTaskMetaInfocnt %d \n", pstDevRes->u8DevId, pstDevRes->u32MetaInfoCnt);

    MI_VIF_PASS_Lock(pstDevRes);
    if (pstDevRes->stSleepModeParams.bSleepEnable == TRUE)
    {
        if (pstDevRes->stSleepModeParams.u32FrameCntBeforeSleep)
        {
            pstDevRes->stSleepModeParams.u32FrameCntBeforeSleep--;
            if (!pstDevRes->stSleepModeParams.u32FrameCntBeforeSleep)
            {
                u32LastFrame = TRUE;
                CamOsPrintf("[%s]:[%d] dev %d, OutputTaskMetaInfocnt check is AovLastFrame>>\n", __FUNCTION__, 1017, pstDevRes->u8DevId);
            }
        }
        else
        {
            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 1024, "Dev%d, NewTask%d, DeqTask%d", pstDevRes->u8DevId, pstDrvChnRes->u32NeedNewTaskNum,
                           pstDrvChnRes->u32NeedDeqTaskNum);
            eRes = E_MI_SYS_TASK_PREPARE_DROP;
            goto EXIT;
        }
    }

    pstOutputTask->u16TaskFence = u32LastFrame;
    if (pstOutputTask->pastOutputPortBufInfo[0] && pstDrvChnRes->u32NeedNewTaskNum != pstDevRes->u32AsyncLastIsrNum)
    {
        pstDevRes->u32AsyncLastIsrNum++;
    }
    if (_MI_VIF_PASS_SetRealTimeSideBandMsg(pstDevRes, pstOutputTask, u32LastFrame))
    {
        eRes = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }
    _MI_VIF_PASS_SetOutputTaskDropFlag(pstDevRes, pstOutputTask);

EXIT:
    MI_VIF_DEBUG_PrepareOutTaskMetaInfo(pstDevRes, eRes);
    MI_VIF_PASS_UnLock(pstDevRes);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1061, "flow dev %d, ret %d\n", pstDevRes->u8DevId, eRes);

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
        DBG_ERR(1078, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    pstDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[pstDevRes->u32MainChnId];
    pstDevRes->u32EnqueCnt++;
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1085, "flow dev %d, enquecnt %d \n", pstDevRes->u8DevId, pstDevRes->u32EnqueCnt);

    if (!pstOutputTask)
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 1090, "dev %d, output task null \n", pstDevRes->u8DevId);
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
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 1107, "dev %d , getbuff allbuffer fail NewTaskNum:%d LastIsrNum:%d \n", pstDevRes->u8DevId,
                       pstDrvChnRes->u32NeedNewTaskNum, pstDevRes->u32AsyncLastIsrNum);
        pstDevRes->u32RewindCnt = 0;
        eStatus = E_MI_SYS_TASK_RETRY_LATER;
        goto EXIT;
    }

    if (!MI_VIF_CHECK_CanUnmask(pstDevRes, pstOutputTask))
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 1120, "dev %d isp has not enqueue\n", pstDevRes->u8DevId);
        pstDevRes->u32RewindCnt = 0;
        eStatus = E_MI_SYS_TASK_RETRY_LATER;
        goto EXIT;
    }

    if (_MI_VIF_IMPL_PortCfg(pstDevRes->u8DevId, PortId))
    {
        DBG_ERR(1136, "Dev %d, Port %d, PortCfg fail, retry later \n", pstDevRes->u8DevId, PortId);
        pstDevRes->u32RewindCnt = 0;
        eStatus = E_MI_SYS_TASK_RETRY_LATER;
        goto EXIT;
    }

    if (MI_VIF_DRVCFG_PortEnable(pstDevRes->u8DevId, PortId))
    {
        DBG_ERR(1152, "Dev %d, Port %d, port enable fail, retry later \n", pstDevRes->u8DevId, PortId);
        pstDevRes->u32RewindCnt = 0;
        eStatus = E_MI_SYS_TASK_RETRY_LATER;
        goto EXIT;
    }

    s32Ret = _MI_VIF_PASS_QueueFrameBuffer(pstDevRes->u8DevId, pstOutputTask, PortId);
    if (s32Ret)
    {
        if (s32Ret != MI_ERR_VIF_BUF_FULL)
        {
            DBG_ERR(1172, "Dev %d, Port %d, QueueFrmaeBuffer fail, retry later \n", pstDevRes->u8DevId, PortId);
        }
        pstDevRes->u32RewindCnt = 0;
        eStatus = E_MI_SYS_TASK_RETRY_LATER;
        goto EXIT;
    }

    if (pstOutputTask->pastOutputPortBufInfo[PortId])
    {
        CamOsAtomicIncReturn(&pstDevRes->stPortRes[PortId].stAtomTask);
    }
    pstDevRes->u32AsyncLastIsrNum = pstDrvChnRes->u32NeedNewTaskNum;
    MI_VIF_IMPL_StreamOnOff(pstDevRes->u8DevId, pstDevRes->bAovLastFrame == TRUE ? FALSE : TRUE);
    pstDevRes->u32RewindCnt = 0;
    pstDevRes->u32EnqRunCnt++;
    pstOutputTask->pOutputTaskDrvPrivData = (void *)pstDevRes->u32AsyncLastIsrNum;
    eStatus = E_MI_SYS_TASK_RUNING;

EXIT:
    MI_VIF_PASS_UnLock(pstDevRes);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1256, "flow dev %d, ret %d \n", pstDevRes->u8DevId, eStatus);

    return eStatus;
}

MI_S32 MI_VIF_PASS_BarrierOutputTaskDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    MI_S32 s32Ret = MI_SUCCESS;

    if (!pUsrData)
    {
        DBG_ERR(1271, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    pstDevRes->u32BarrierCnt++;
    MI_VIF_PASS_Lock(pstDevRes);
    if (!pstDevRes->bEnable)
    {
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
    }
    MI_VIF_PASS_UnLock(pstDevRes);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1286, "flow dev %d, barrierCnt %d ret %d \n", pstDevRes->u8DevId, pstDevRes->u32BarrierCnt, s32Ret);

    return s32Ret;
}

mi_sys_TaskStatus_e MI_VIF_PASS_CheckOutputTaskStatusDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U64 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;
    MI_BOOL bFrameMode;

    pstDevRes->u32CheckCnt++;
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1305, "flow dev %d, checkcnt %d \n", pstDevRes->u8DevId, pstDevRes->u32CheckCnt);

    MI_VIF_PASS_Lock(pstDevRes);
    bFrameMode = MI_VIF_CHECK_IsFrameMode(pstOutputTask);
    if (bFrameMode)
    {
        _MI_VIF_PASS_IsFrameModeDone(pstDevRes, pstOutputTask, &eStatus);
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1318, "flow dev %d, eStatus %d, bSleepEnable %d, u32FrameCntBeforeSleep:%d, u16TaskFence:%d\n",
                       pstDevRes->u8DevId, eStatus, pstDevRes->stSleepModeParams.bSleepEnable, pstDevRes->stSleepModeParams.u32FrameCntBeforeSleep,
                       pstOutputTask->u16TaskFence);
        if (eStatus == E_MI_SYS_TASK_DONE)
        {
            _MI_VIF_PASS_SetOutPutPortTaskInfo(pstDevRes, pstOutputTask);
            if (pstOutputTask->u16TaskFence == TRUE && pstDevRes->stSleepModeParams.bSleepEnable == TRUE
                && !pstDevRes->stSleepModeParams.u32FrameCntBeforeSleep)
            {
                MI_U8 u8SnrPad = 0;
                MI_U8 u8PlaneId = 0;
                MI_U32 u32PmStatus = 0;

                g_mi_sensor_internal_apis.DRV_SENSOR_IF_Dev2SnrPadId(MI_VIF_GROUP_OF(pstDevRes->u8DevId), pstDevRes->u8DevId, &u8SnrPad, &u8PlaneId);
                g_mi_sensor_internal_apis.mi_sensor_GetSnrPmStatus(u8SnrPad, &u32PmStatus);
                if (!u32PmStatus)
                {
                    g_mi_sensor_internal_apis.mi_sensor_PreSuspend(u8SnrPad);
                    CamOsPrintf("[%s]:[pad:%d]sensor suspend>>>\n", __FUNCTION__, u8SnrPad);
                }
            }
        }
    }
    else
    {
        _MI_VIF_PASS_IsRealtimeModeDone(pstDevRes, pstOutputTask, &eStatus);
    }

    MI_VIF_DEBUG_CheckOutputTaskStatusDev(pstDevRes, pstOutputTask, bFrameMode, eStatus);
    MI_VIF_PASS_UnLock(pstDevRes);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1348, "flow dev %d, ret %d \n", pstDevRes->u8DevId, eStatus);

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
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1365, "flow dev %d, dequecnt %d \n", pstDevRes->u8DevId, pstDevRes->u32DequeCnt);

    MI_VIF_PASS_Lock(pstDevRes);
    _MI_VIF_PASS_DequeVifFramebuffer(pstDevRes, pstOutputTask);
    if (pstOutputTask->pastOutputPortBufInfo[PortId])
    {
        if (CamOsAtomicRead(&pstDevRes->stPortRes[PortId].stAtomTask) <= 0)
        {
            DBG_WRN(1378, "dev%d port%d atom<=0 \n", pstDevRes->u8DevId, PortId);
            eStatus = E_MI_SYS_TASK_DROP;
            goto EXIT;
        }
        CamOsAtomicDecReturn(&pstDevRes->stPortRes[PortId].stAtomTask);
    }

    CamOsGetMonotonicTime(&stTime);
    u64Time = MI_VIF_TIME_US(stTime);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_LATENCY, 1391, "vif dev%d, dequeue time %llu, phyaddr 0x%llx\n", pstDevRes->u8DevId, u64Time,
                   pstOutputTask->pastOutputPortBufInfo[PortId] ? pstOutputTask->pastOutputPortBufInfo[PortId]->stFrameData.phyAddr[0] : 0);

EXIT:
    MI_VIF_PASS_UnLock(pstDevRes);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1397, "flow dev %d, ret %d \n", pstDevRes->u8DevId, eStatus);

    return eStatus;
}

MI_S32 MI_VIF_PASS_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_BUG_ON(1409, !pstPortBindCaps);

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

    DBG_ENTER(1452, "output(%d,%d,%d,%d,%d), input(%d,%d,%d,%d, %d), bindtype %d \n", pstChnCurOutputPort->eModId, pstChnCurOutputPort->u8DevId,
              pstChnCurOutputPort->u16ChnId, pstChnCurOutputPort->u8PassId, pstChnCurOutputPort->u8PortId, pstChnPeerInputPort->eModId,
              pstChnPeerInputPort->u8DevId, pstChnPeerInputPort->u16ChnId, pstChnPeerInputPort->u8PassId, pstChnPeerInputPort->u8PortId,
              pstBindSetting->u16BindMode);

    MI_VIF_IMPL_LockDev(pstDevRes);
    if (pstChnCurOutputPort->u8PortId == 0 && pstBindSetting->u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        pstPortRes->u16InitAtom = 0;
        if (MI_VIF_CHECK_RealtimeBindCheck(pstDevRes, pstChnPeerInputPort->eModId))
        {
            MI_VIF_IMPL_UnLockDev(pstDevRes);
            return MI_VIF_FAIL;
        }
    }
    CamOsMemcpy(&pstPortRes->stBindModeInfo, pstChnPeerInputPort, sizeof(mi_sys_BindChnPort_t));
    CamOsMemcpy(&pstPortRes->stBindSetting, pstBindSetting, sizeof(mi_sys_BindSetting_t));
    MI_VIF_IMPL_UnLockDev(pstDevRes);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_PASS_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    MI_VIF_DEV DevId = pstChnCurOutputPort->u8DevId;
    MI_U8 u8PortId = pstChnCurOutputPort->u8PortId;
    MI_VIF_IMPL_DevRes_t *pstDevRes = MI_VIF_DEV_RES(DevId);
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[u8PortId];

    DBG_ENTER(1492, "output(%d,%d,%d,%d,%d), input(%d,%d,%d,%d, %d), unbind\n", pstChnCurOutputPort->eModId, pstChnCurOutputPort->u8DevId,
              pstChnCurOutputPort->u16ChnId, pstChnCurOutputPort->u8PassId, pstChnCurOutputPort->u8PortId, pstChnPeerInputPort->eModId,
              pstChnPeerInputPort->u8DevId, pstChnPeerInputPort->u16ChnId, pstChnPeerInputPort->u8PassId, pstChnPeerInputPort->u8PortId);

    MI_VIF_IMPL_LockDev(pstDevRes);
    if (pstPortRes->bEnable && pstPortRes->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME && pstPortRes->stBindModeInfo.eModId == E_MI_MODULE_ID_ISP)
    {
        if (CamOsAtomicRead(&gp_stVifModRes->u32RealtimeBindCnt) <= 1)
        {
            MI_VIF_DRVCFG_StreamOnOff(DevId, FALSE, TRUE);
            DBG_INFO(1505, "VIF %u Realtime ISP Mask May not need!", DevId);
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
    MI_VIF_IMPL_PortRes_t *pstPortRes;
    MI_VIF_DrvChnRes_t *pstDrvChnRes;
    CamOsTimespec_t stTime;
    MI_U64 u64EnterTime;
    MI_U64 u64ExitTime;
    MI_U8 u8Retry = MI_VIF_PASS_SUSPEND_RETRY;
    MI_U32 u32Ret;

    if (!pUsrData)
    {
        DBG_ERR(1535, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    pstDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[pstDevRes->u32MainChnId];
    CamOsGetMonotonicTime(&stTime);
    u64EnterTime = MI_VIF_TIME_US(stTime);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1542, "flow dev %d EnterTime %llu\n", pstDevRes->u8DevId, u64EnterTime);

    pstPortRes = &MI_VIF_DEV_RES(pstDevRes->u8DevId)->stPortRes[0];
    if (pstPortRes->bEnable)
    {
        while (CamOsAtomicRead(&pstPortRes->stAtomTask))
        {
            pstDrvChnRes->u32NeedDeqTaskNum++;
            g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0, 0, 0);
            if (!u8Retry--)
            {
                DBG_WRN(1563, "Dev %d port %d try 50 not return %d buffer\n", pstDevRes->u8DevId, 0, CamOsAtomicRead(&pstPortRes->stAtomTask));
                return 31;
            }
            CamOsMsSleep(10);
        }
    }

    MI_VIF_IMPL_LockDev(pstDevRes);
    u32Ret = MI_VIF_DRVCFG_PreSuspend(pstDevRes->u8DevId);
    if (u32Ret)
    {
        DBG_ERR(1575, "Dev %d,PreSuspend fail\n", pstDevRes->u8DevId);
    }
    MI_VIF_IMPL_UnLockDev(pstDevRes);

    CamOsGetMonotonicTime(&stTime);
    u64ExitTime = MI_VIF_TIME_US(stTime);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1583, "flow dev %d ExitTime %llu, CostTime %llu, ret %d\n", pstDevRes->u8DevId, u64ExitTime,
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
        DBG_ERR(1597, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    pstDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[pstDevRes->u32MainChnId];
    CamOsGetMonotonicTime(&stTime);
    u64EnterTime = MI_VIF_TIME_US(stTime);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1606, "flow dev %d EnterTime %llu\n", pstDevRes->u8DevId, u64EnterTime);

    MI_VIF_IMPL_LockDev(pstDevRes);
    pstPortRes = &MI_VIF_DEV_RES(pstDevRes->u8DevId)->stPortRes[0];
    if (pstPortRes->bEnable == TRUE && CamOsAtomicRead(&pstPortRes->stAtomTask))
    {
        DBG_WRN(1618, "Dev %d port %d atom %d\n", pstDevRes->u8DevId, 0, CamOsAtomicRead(&pstPortRes->stAtomTask));
    }
    pstPortRes->bFrc = FALSE;

    s32Ret = MI_VIF_DRVCFG_Suspend(pstDevRes->u8DevId);
    if (s32Ret)
    {
        DBG_ERR(1628, "Dev %d,Suspend fail\n", pstDevRes->u8DevId);
    }
    else
    {
        pstDrvChnRes->u32NeedNewTaskNum = pstDrvChnRes->u32FramestartNum;
        pstDrvChnRes->u32NeedDeqTaskNum = pstDrvChnRes->u32FramestartNum;
        pstDevRes->u32AsyncLastIsrNum = pstDrvChnRes->u32FramestartNum;
    }
    MI_VIF_IMPL_UnLockDev(pstDevRes);

    CamOsGetMonotonicTime(&stTime);
    u64ExitTime = MI_VIF_TIME_US(stTime);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1641, "flow dev %d ExitTime %llu, CostTime %llu, ret %d, new %d, deq %d\n", pstDevRes->u8DevId,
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
        DBG_ERR(1653, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    CamOsGetMonotonicTime(&stTime);
    u64EnterTime = MI_VIF_TIME_US(stTime);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1659, "flow dev %d EnterTime %llu\n", pstDevRes->u8DevId, u64EnterTime);

    MI_VIF_IMPL_LockDev(pstDevRes);
    u32Ret = MI_VIF_DRVCFG_ExitPreSuspend(pstDevRes->u8DevId);
    if (u32Ret)
    {
        DBG_ERR(1666, "Dev %d,ExitPreSuspend fail\n", pstDevRes->u8DevId);
    }
    MI_VIF_IMPL_UnLockDev(pstDevRes);

    CamOsGetMonotonicTime(&stTime);
    u64ExitTime = MI_VIF_TIME_US(stTime);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1674, "flow dev %d ExitTime %llu, CostTime %llu, ret %d\n", pstDevRes->u8DevId, u64ExitTime,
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
        DBG_ERR(1688, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    pstDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[pstDevRes->u32MainChnId];
    CamOsGetMonotonicTime(&stTime);
    u64EnterTime = MI_VIF_TIME_US(stTime);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1698, "flow dev %d EnterTime %llu\n", pstDevRes->u8DevId, u64EnterTime);

    MI_VIF_IMPL_LockDev(pstDevRes);
    s32Ret = MI_VIF_DRVCFG_Resume(pstDevRes->u8DevId);
    if (s32Ret)
    {
        DBG_ERR(1705, "Dev %d,Resume fail\n", pstDevRes->u8DevId);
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
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1721, "flow dev %d ExitTime %llu, CostTime %llu, ret %d, new %d deq %d\n", pstDevRes->u8DevId,
                   u64ExitTime, u64ExitTime > u64EnterTime ? u64ExitTime - u64EnterTime : u64EnterTime - u64ExitTime, s32Ret,
                   pstDrvChnRes->u32NeedNewTaskNum, pstDrvChnRes->u32NeedDeqTaskNum);

    return s32Ret;
}
