#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vif_datatype.h"
#include "mi_common_internal.h"
#include "mi_print.h"
#include "mi_sensor_internal.h"
#include "mi_sys_internal.h"
#include "mi_sys_internal_rel.h"
#include "mhal_cmdq.h"
#include "drv_vif_utils.h"
#include "mi_vif_check.h"
#include "mi_vif_debug.h"
#include "mi_vif_drvcfg.h"
#include "mi_vif_impl.h"
#include "mi_vif_impl_datatype.h"
#include "mi_vif_trans.h"
#include "vif_macros.h"

#define MI_VIF_PASS_REWIND_MAX  200
#define MI_VIF_PASS_ALLOC_RETRY 50
#define MI_VIF_PASS_ALLOC_MS    20
#define MI_VIF_DUAL_MASTER_DEV  0
#define MI_VIF_DUAL_SLAVE_DEV   4
#define MI_VIF_DUAL_BIND_CNT    2
#define MI_VIF_META_SIZE_NUM    6
#define MI_VIF_REALTIME_CH_NONE -1
#define MI_VIF_SNR_STATUS_IDLE  2
#define MI_VIF_COMPRESS_UNSET   0xff

#define MI_VIF_SIDEBAND_REALTIME   0x7
#define MI_VIF_SIDEBAND_SHIFT      60
#define MI_VIF_SIDEBAND_LAST_FRAME (1ULL << 32)
#define MI_VIF_SIDEBAND_FROM_VIF   (1ULL << 59)
#define MI_VIF_SIDEBAND_FRAME      (1ULL << 63)
#define MI_VIF_SIDEBAND_META_MASK  0x00FFFFFFFFFFFFFFULL

#define MI_VIF_IR_VALID_MASK 0xf0
#define MI_VIF_IR_DROP       3
#define MI_VIF_IR_INVALID    2

extern MI_VIF_IMPL_ModRes_t *gp_stVifModRes;

void MI_VIF_PASS_FifoFullForceDrop(MI_VIF_DEV u32DevId, MI_VIF_PORT u32PortId)
{
    MI_VIF_IMPL_DevRes_t  *pstDevRes     = MI_VIF_DEV_RES(u32DevId);
    MI_VIF_IMPL_PortRes_t *pstDevPortRes = &pstDevRes->stPortRes[u32PortId];

    if (!CAM_OS_LIST_EMPTY(&pstDevPortRes->stBufferListHead))
    {
        struct CamOsListHead_t *pos = NULL;
        struct CamOsListHead_t *n   = NULL;

        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstDevPortRes->stBufferListHead)
        {
            MI_VIF_IMPL_BufferInfo_t *pstVifBufferInfo = CAM_OS_LIST_ENTRY(pos, MI_VIF_IMPL_BufferInfo_t, stBufferListNode);

            if (pstVifBufferInfo)
            {
                pstVifBufferInfo->bNeedDrop = TRUE;
            }
        }
    }
}

static MI_BOOL _MI_VIF_PASS_NeedAllocBuf(mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig, MI_VIF_IMPL_DevRes_t *pstDevRes)
{
    MI_VIF_IMPL_DrvChnRes_t *pstDrvChnRes       = &gp_stVifModRes->stDrvRes.stDrvChnRes[pstDevRes->u32MainChnId];
    MI_U32                   u32PortId          = 0;
    MI_BOOL                  bNeedAllocBuf      = FALSE;
    MI_VIF_IMPL_ModRes_t    *pstModuleRes       = gp_stVifModRes;
    MI_S32                   s32RealtimeTaskCnt = 0;

    for (u32PortId = 0; u32PortId < MI_VIF_PORT_NUM_MAX; u32PortId++)
    {
        MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[u32PortId];

        if (pstPortRes->bEnable == TRUE)
        {
            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 69,
                           "Dev %u Port %u u32RealtimeBindCnt %u u32RealtimeTaskCnt %d bindmoe %u bFristEnable %u s32NewRealtimeCh %d!!\n",
                           pstDevRes->u8DevId, u32PortId, CamOsAtomicRead(&pstModuleRes->u32RealtimeBindCnt),
                           CamOsAtomicRead(&pstModuleRes->u32RealtimeTaskCnt), pstPortRes->stBindSetting.u16BindMode, pstPortRes->bFristEnable,
                           pstModuleRes->s32NewRealtimeCh);

            if (pstPortRes->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
            {
                s32RealtimeTaskCnt = CamOsAtomicRead(&pstModuleRes->u32RealtimeTaskCnt);
                if (pstPortRes->bFristEnable && pstModuleRes->s32NewRealtimeCh == MI_VIF_REALTIME_CH_NONE)
                {
                    pstModuleRes->s32NewRealtimeCh = pstDevRes->u8DevId;
                    pstPortRes->bFristEnable       = FALSE;
                }

                if (pstModuleRes->s32NewRealtimeCh != MI_VIF_REALTIME_CH_NONE && pstDevRes->u8DevId != pstModuleRes->s32NewRealtimeCh)
                {
                    pstOutBufConfig->bNeedAllocOutputBuf[u32PortId] = FALSE;
                    continue;
                }

                if (pstDevRes->u8DevId == pstModuleRes->s32NewRealtimeCh && s32RealtimeTaskCnt != 0)
                {
                    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 105, "Dev %u Port %u wait RealtimeTaskCnt to 0!!\n", pstDevRes->u8DevId, u32PortId);
                    pstOutBufConfig->bNeedAllocOutputBuf[u32PortId] = FALSE;
                    continue;
                }
            }

            if (CamOsAtomicRead(&pstPortRes->stAtomTask) > pstPortRes->u16InitAtom)
            {
                MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 115, "dev %d port%d bindmode %d, atom %d, initatom %d \n", pstDevRes->u8DevId, u32PortId,
                               pstPortRes->stBindSetting.u16BindMode, CamOsAtomicRead(&pstPortRes->stAtomTask), pstPortRes->u16InitAtom);
                pstOutBufConfig->bNeedAllocOutputBuf[u32PortId] = FALSE;
                continue;
            }

            if (pstDrvChnRes->u32NeedNewTaskNum == pstDevRes->u32AsyncLastIsrNum)
            {
                pstOutBufConfig->bNeedAllocOutputBuf[u32PortId] = FALSE;
                MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 126, "dev %d port%d NeedNewTaskNum %d, AsyncLastIsrNum %d\n", pstDevRes->u8DevId, u32PortId,
                               pstDrvChnRes->u32NeedNewTaskNum, pstDevRes->u32AsyncLastIsrNum);
                continue;
            }

            pstOutBufConfig->bNeedAllocOutputBuf[u32PortId] = TRUE;
            bNeedAllocBuf                                   = TRUE;
        }
    }

    return bNeedAllocBuf;
}

static MI_S32 _MI_VIF_PASS_CopySaveUserConfig(MI_VIF_IMPL_DevRes_t *pstDevRes)
{
    MI_U32     u32PortId = 0;
    MI_VIF_DEV devId     = pstDevRes->u8DevId;

    for (u32PortId = 0; u32PortId < MI_VIF_PORT_NUM_MAX; u32PortId++)
    {
        MI_VIF_IMPL_PortRes_t     *pstPortRes = &MI_VIF_DEV_RES(devId)->stPortRes[u32PortId];
        MI_VIF_IMPL_PortCtlAttr_t *pstPortCtlAttr =
            &gp_stVifModRes->pstModuleCtlAttr->stGroupCtlAttr[MI_VIF_GROUP_OF(devId)].stDevCtlAttr[MI_VIF_DEV_OF(devId)].stPortCtlAttr[u32PortId];
        MI_VIF_PortWorkMode_e eVifWorkMode;

        if (!pstPortRes->bEnable)
        {
            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 153, "Dev%d, port%d, porten %d", pstDevRes->u8DevId, u32PortId, pstPortRes->bEnable);
            continue;
        }

        eVifWorkMode = pstPortRes->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME ? E_MI_VIF_PORT_WORK_MODE_REALTIME : E_MI_VIF_PORT_WORK_MODE_FRAMEMODE;
        CamOsMemcpy(&pstPortRes->stOutputPortAttr, &pstPortRes->stOrgOutputPortAttr, sizeof(MI_VIF_OutputPortAttr_t));

        if (eVifWorkMode == E_MI_VIF_PORT_WORK_MODE_FRAMEMODE)
        {
            if (pstPortCtlAttr->u8CompressMode != MI_VIF_COMPRESS_UNSET)
            {
                pstPortRes->stOutputPortAttr.eCompressMode = pstPortCtlAttr->u8CompressMode;
            }
        }
        else
        {
            pstPortRes->stOutputPortAttr.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_PASS_OutputBufferConfig(mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig, MI_VIF_IMPL_DevRes_t *pstDevRes)
{
    MI_U32                  u32PortId      = 0;
    MI_U8                   u8FrameCnt     = 0;
    MI_U8                   u8loop         = 0;
    MI_VIF_GROUP            u32GroupId     = MI_VIF_GROUP_OF(pstDevRes->u8DevId);
    MI_VIF_IMPL_GroupRes_t *pstGroupRes    = &gp_stVifModRes->stGroupRes[u32GroupId];
    MI_U32                  u32ChnPerInput = pstGroupRes->stGroupAttr.eHDRFusionTpye + 1;
    MI_U32                  u32MetaDataSize[MI_VIF_META_SIZE_NUM];

    for (u32PortId = 0; u32PortId < MI_VIF_PORT_NUM_MAX; u32PortId++)
    {
        MI_VIF_IMPL_PortRes_t *pstPortRes   = &pstDevRes->stPortRes[u32PortId];
        MI_VIF_PortWorkMode_e  eVifWorkMode = pstPortRes->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME ? E_MI_VIF_PORT_WORK_MODE_REALTIME : E_MI_VIF_PORT_WORK_MODE_FRAMEMODE;
        MI_VIF_IMPL_PortCtlAttr_t *pstPortCtlAttr =
            &gp_stVifModRes->pstModuleCtlAttr->stGroupCtlAttr[u32GroupId].stDevCtlAttr[MI_VIF_DEV_OF(pstDevRes->u8DevId)].stPortCtlAttr[u32PortId];
        MI_SYS_BufConf_t *pstSysBufInfo = &pstOutBufConfig->astOutputPortPerfBufConfig[u32PortId];

        if (!pstPortRes->bEnable)
        {
            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 204, "Dev%d, port%d, porten %d\n", pstDevRes->u8DevId, u32PortId, pstPortRes->bEnable);
            continue;
        }

        pstSysBufInfo->eBufType = pstGroupRes->u32GroupMapCnt == 1 ? E_MI_SYS_BUFDATA_FRAME : E_MI_SYS_BUFDATA_MULTIPLANE;
        pstSysBufInfo->u32Flags = 0;

        if (pstSysBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            pstSysBufInfo->stFrameCfg.eFormat        = pstPortRes->stOutputPortAttr.ePixFormat;
            pstSysBufInfo->stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
            pstSysBufInfo->stFrameCfg.u16Width       = pstPortRes->stOutputPortAttr.stDestSize.u16Width;
            pstSysBufInfo->stFrameCfg.eCompressMode  = pstPortRes->stOutputPortAttr.eCompressMode;
            pstSysBufInfo->bCrcCheck                 = eVifWorkMode == E_MI_VIF_PORT_WORK_MODE_REALTIME ? FALSE : pstPortCtlAttr->bCrcEnable;

            if (MI_VIF_CHECK_PortNeedCfa(pstDevRes, pstPortRes))
            {
                pstSysBufInfo->stFrameCfg.eFormat = pstDevRes->eIspExpectFormat;
            }

            pstSysBufInfo->stFrameCfg.u16Height =
                eVifWorkMode == E_MI_VIF_PORT_WORK_MODE_REALTIME ? (pstPortRes->stOutputPortAttr.stDestSize.u16Height + pstPortRes->u32OutputExtHeight)
                                                                 : (pstPortRes->stOutputPortAttr.stDestSize.u16Height + pstPortRes->u32OutputExtHeight) * pstDevRes->u32ChnNum;

            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 239, "vif fill pixel format %u eIspExpectFormat %u ori %u", pstSysBufInfo->stFrameCfg.eFormat,
                           pstDevRes->eIspExpectFormat, pstPortRes->stOutputPortAttr.ePixFormat);

            if (pstGroupRes->stGroupAttr.stMetaDataAttr.u32MetaDataTypeMask)
            {
                pstSysBufInfo->stFrameCfg.u32MetaDataTypeMask = pstGroupRes->stGroupAttr.stMetaDataAttr.u32MetaDataTypeMask;
                CamOsMemset(u32MetaDataSize, 0, sizeof(u32MetaDataSize));
                MI_VIF_DRVCFG_GetMetaDataSize(pstDevRes->u8DevId, u32MetaDataSize);
                for (u8loop = 0; u8loop < MI_VIF_META_SIZE_NUM; u8loop++)
                {
                    pstSysBufInfo->stFrameCfg.u32MetaDataSize[u8loop] = u32MetaDataSize[u8loop];
                }
            }
        }
        else if (pstSysBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
        {
            pstSysBufInfo->stMultiPlaneCfg.u8SubPlaneNum = pstGroupRes->u32GroupMapCnt;
            for (u8FrameCnt = 0; u8FrameCnt < pstGroupRes->u32GroupMapCnt; u8FrameCnt++)
            {
                pstSysBufInfo->stMultiPlaneCfg.stFrameCfgs[u8FrameCnt].eFormat        = pstPortRes->stOutputPortAttr.ePixFormat;
                pstSysBufInfo->stMultiPlaneCfg.stFrameCfgs[u8FrameCnt].eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
                pstSysBufInfo->stMultiPlaneCfg.stFrameCfgs[u8FrameCnt].u16Width       = pstPortRes->stOutputPortAttr.stDestSize.u16Width;
                pstSysBufInfo->stMultiPlaneCfg.stFrameCfgs[u8FrameCnt].eCompressMode  = pstPortRes->stOutputPortAttr.eCompressMode;
                pstSysBufInfo->bCrcCheck = eVifWorkMode == E_MI_VIF_PORT_WORK_MODE_REALTIME ? FALSE : pstPortCtlAttr->bCrcEnable;

                if (MI_VIF_CHECK_PortNeedCfa(pstDevRes, pstPortRes))
                {
                    pstSysBufInfo->stMultiPlaneCfg.stFrameCfgs[u8FrameCnt].eFormat = pstDevRes->eIspExpectFormat;
                }

                pstSysBufInfo->stMultiPlaneCfg.stFrameCfgs[u8FrameCnt].u16Height =
                    pstPortRes->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE
                        ? (pstPortRes->stOutputPortAttr.stDestSize.u16Height + pstPortRes->u32OutputExtHeight) * u32ChnPerInput
                        : (pstPortRes->stOutputPortAttr.stDestSize.u16Height + pstPortRes->u32OutputExtHeight);

                if (pstGroupRes->stGroupAttr.stMetaDataAttr.u32MetaDataTypeMask)
                {
                    pstSysBufInfo->stMultiPlaneCfg.stFrameCfgs[u8FrameCnt].u32MetaDataTypeMask = pstGroupRes->stGroupAttr.stMetaDataAttr.u32MetaDataTypeMask;
                    CamOsMemset(u32MetaDataSize, 0, sizeof(u32MetaDataSize));
                    MI_VIF_DRVCFG_GetMetaDataSize(pstDevRes->u8DevId, u32MetaDataSize);
                    for (u8loop = 0; u8loop < MI_VIF_META_SIZE_NUM; u8loop++)
                    {
                        pstSysBufInfo->stMultiPlaneCfg.stFrameCfgs[u8FrameCnt].u32MetaDataSize[u8loop] = u32MetaDataSize[u8loop];
                    }
                }
            }
        }
        else
        {
            DBG_WRN(306, "buf type:%d", pstSysBufInfo->eBufType);
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_PASS_AdjustFuncRewindStatus(MI_U32 *pu32RewindCnt, MI_BOOL *pbOverCnt)
{
    (*pu32RewindCnt)++;
    if (*pu32RewindCnt > MI_VIF_PASS_REWIND_MAX)
    {
        *pbOverCnt     = TRUE;
        *pu32RewindCnt = 0;
        DBG_WRN(319, "rewind over cnt %d\n", MI_VIF_PASS_REWIND_MAX);
    }
    else
    {
        *pbOverCnt = FALSE;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_PASS_HaveOutputBuffer(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_BOOL *pbAllFrameRateCtl)
{
    MI_U32  u32PortIndex = 0;
    MI_BOOL bHasBuff     = FALSE;

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_PORT_NUM_MAX; u32PortIndex++)
    {
        MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[u32PortIndex];

        if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex])
        {
            bHasBuff = TRUE;
        }
        else if (pstPortRes->bEnable == TRUE)
        {
            pstPortRes->stPortDbgInfo.u32GetFailCount++;
            *pbAllFrameRateCtl &= pstOutputTask->bOutputPortMaskedByFrmrateCtrl[u32PortIndex];
        }

        if (pstPortRes->stBindSetting.u16BindMode && !pstPortRes->bFrc)
        {
            pstPortRes->bFrc = pstOutputTask->bOutputPortMaskedByFrmrateCtrl[u32PortIndex];
        }
    }

    return bHasBuff;
}

static MI_S32 _MI_VIF_PASS_QueueFrameList(MI_VIF_DEV devId, MI_VIF_PORT portId, MI_VIF_IMPL_BuffInfo_t *stFbInfo)
{
    MI_S32                    s32Ret           = MI_SUCCESS;
    MI_VIF_IMPL_DevRes_t     *pstDevRes        = MI_VIF_DEV_RES(devId);
    MI_VIF_IMPL_PortRes_t    *pstDevPortRes    = &pstDevRes->stPortRes[portId];
    MI_VIF_IMPL_BufferInfo_t *pstVifBufferInfo = NULL;
    MI_VIF_IMPL_OutputNode_t *pstOutputNode    = NULL;
    MI_U32                    u32RetryCnt;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstOutputNode, &pstDevPortRes->stDrvOutputListHead, stOutputListNode)
    {
        u32RetryCnt = MI_VIF_PASS_ALLOC_RETRY;
        while (--u32RetryCnt)
        {
            pstVifBufferInfo = CamOsMemCacheAlloc(&pstDevRes->stDevCachePool);
            if (pstVifBufferInfo)
            {
                break;
            }
            CamOsMsSleep(MI_VIF_PASS_ALLOC_MS);
        }

        if (!pstVifBufferInfo)
        {
            DBG_ERR(381, "dev %d, port %d, mem alloc failed !!!\n", devId, portId);
            return MI_ERR_VIF_INVALID_PARA;
        }

        CamOsMemset(pstVifBufferInfo, 0, sizeof(MI_VIF_IMPL_BufferInfo_t));
        if (stFbInfo->u8SkipFrame == TRUE)
        {
            pstVifBufferInfo->bSkipFrame = TRUE;
            pstDevPortRes->u32FenceID++;
            pstVifBufferInfo->phyAddr = (pstDevPortRes->u32FenceID << 4) & 0xff;
        }
        else
        {
            pstVifBufferInfo->phyAddr    = pstOutputNode->stDrvOutputRes->stOutputBufferInfo.phyAddr[0];
            pstVifBufferInfo->bSkipFrame = FALSE;
        }

        pstVifBufferInfo->u32TaskId   = pstOutputNode->stDrvOutputRes->stOutputBufferInfo.u32TaskId;
        pstVifBufferInfo->u32OutputId = pstOutputNode->stDrvOutputRes->u32OutputId;
        pstVifBufferInfo->eBuffPixel  = pstOutputNode->stDrvOutputRes->stOutputBufferInfo.eBuffPixel;
        CamOsSpinLockIrqSave(&pstDevPortRes->stBufferSpinlock);
        CAM_OS_LIST_ADD_TAIL(&pstVifBufferInfo->stBufferListNode, &pstDevPortRes->stBufferListHead);
        CamOsSpinUnlockIrqRestore(&pstDevPortRes->stBufferSpinlock);
    }

    return s32Ret;
}

static MI_S32 _MI_VIF_PASS_QueueFrameBuffer(MI_VIF_DEV devId, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_VIF_PORT portId)
{
    MI_S32                         s32Ret              = MI_SUCCESS;
    MI_VIF_IMPL_DevRes_t          *pstDevRes           = MI_VIF_DEV_RES(devId);
    MI_VIF_IMPL_PortRes_t         *pstDevPortRes       = &pstDevRes->stPortRes[portId];
    MI_VIF_IMPL_CommonBuffInfo_t  *pstOutputBufferInfo = NULL;
    MI_VIF_IMPL_OutputNode_t      *pstOutputNode       = NULL;
    MI_VIF_PortWorkMode_e          eVifWorkMode;
    MI_VIF_IMPL_BuffInfo_t         stFbInfo;

    if (CAM_OS_LIST_EMPTY(&pstDevPortRes->stDrvOutputListHead) || !pstOutputTask->pastOutputPortBufInfo[portId])
    {
        return MI_ERR_VIF_INVALID_PARA;
    }

    MI_VIF_TRANS_SysOutputTaskToCommonBufferInfo(pstOutputTask, pstDevRes);
    pstOutputNode       = CAM_OS_LIST_FIRST_ENTRY(&pstDevPortRes->stDrvOutputListHead, MI_VIF_IMPL_OutputNode_t, stOutputListNode);
    pstOutputBufferInfo = &pstOutputNode->stDrvOutputRes->stOutputBufferInfo;
    CamOsMemset(&stFbInfo, 0, sizeof(stFbInfo));

    eVifWorkMode = pstDevPortRes->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME ? E_MI_VIF_PORT_WORK_MODE_REALTIME : E_MI_VIF_PORT_WORK_MODE_FRAMEMODE;
    if (eVifWorkMode == E_MI_VIF_PORT_WORK_MODE_FRAMEMODE && pstDevPortRes->bEnable == TRUE)
    {
        if (pstOutputBufferInfo->phyAddr[0]
            || (pstDevPortRes->stBindModeInfo.eModId < E_MI_MODULE_ID_MAX && pstOutputTask->bOutputPortMaskedByFrmrateCtrl[portId] == TRUE))
        {
            stFbInfo.u64PhyAddr[0] = pstOutputBufferInfo->phyAddr[0];
            if (pstOutputTask->bOutputPortMaskedByFrmrateCtrl[portId])
            {
                stFbInfo.u64PhyAddr[0] = 0;
            }
            stFbInfo.u64PhyAddr[1] = pstOutputBufferInfo->phyAddr[1];
            stFbInfo.u32Stride[0]  = pstOutputBufferInfo->u16BuffStride[0];
            stFbInfo.u32Stride[1]  = pstOutputBufferInfo->u16BuffStride[1];
            stFbInfo.nCropX        = pstDevPortRes->stOutputPortAttr.stCapRect.u16X;
            stFbInfo.nCropY        = pstDevPortRes->stOutputPortAttr.stCapRect.u16Y;
            stFbInfo.nCropW        = pstDevPortRes->stOutputPortAttr.stCapRect.u16Width;
            stFbInfo.nCropH        = pstDevPortRes->stOutputPortAttr.stCapRect.u16Height;
            stFbInfo.eFieldType    = pstDevRes->stDevAttr.eField;
            stFbInfo.eCrcMode      = pstOutputBufferInfo->eCrcMode;
            stFbInfo.u8SkipFrame   = stFbInfo.u64PhyAddr[0] ? FALSE : TRUE;

            if (MI_VIF_CHECK_BufferListAvailable(devId, portId, stFbInfo.u64PhyAddr))
            {
                return MI_ERR_VIF_BUF_FULL;
            }

            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_BUFFER, 475,
                           "MI_VIF_DRVCFG_QueueFrameBuffer:devId%d, port%d, crop(%d,%d,%d,%d), eFieldType %d, fbaddr 0x%llx, bFrc %d, bEraseBuffer %d, CRCMode %d, bSkip %d, TaskId %u\n",
                           devId, portId, stFbInfo.nCropX, stFbInfo.nCropY, stFbInfo.nCropW, stFbInfo.nCropH, stFbInfo.eFieldType, stFbInfo.u64PhyAddr[0],
                           pstOutputTask->bOutputPortMaskedByFrmrateCtrl[portId], pstDevPortRes->stPortDbgInfo.bEraseBuffer, stFbInfo.eCrcMode, stFbInfo.u8SkipFrame,
                           pstOutputBufferInfo->u32TaskId);

            s32Ret = MI_VIF_DRVCFG_QueueFrameBuffer(devId, portId, &stFbInfo);
            if (s32Ret != MI_SUCCESS)
            {
                return MI_ERR_VIF_INVALID_PARA;
            }

            s32Ret = _MI_VIF_PASS_QueueFrameList(devId, portId, &stFbInfo);
            if (s32Ret != MI_SUCCESS)
            {
                return MI_ERR_VIF_INVALID_PARA;
            }
        }
    }

    return MI_SUCCESS;
}

static void _MI_VIF_PASS_CheckFrameModeBuff(MI_VIF_DEV devId, MI_VIF_PORT portId)
{
    MI_VIF_IMPL_DevRes_t     *pstDevRes     = MI_VIF_DEV_RES(devId);
    MI_VIF_IMPL_PortRes_t    *pstDevPortRes = &pstDevRes->stPortRes[portId];
    MI_VIF_IMPL_OutputNode_t *pstOutputNode = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstOutputNode, &pstDevPortRes->stDrvOutputListHead, stOutputListNode)
    {
        MI_VIF_IMPL_BuffDoneCheck(devId, portId, pstOutputNode->stDrvOutputRes->u32OutputId);
    }
}

static MI_U32 _MI_VIF_PASS_GetFrameDoneCnt(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32                    u32PortIndex     = 0;
    MI_U32                    u32FrameDoneCnt  = 0;
    MI_U32                    u32SysTaskId     = 0;
    MI_VIF_IMPL_PortRes_t    *pstDevPortRes    = NULL;
    MI_VIF_IMPL_BufferInfo_t *pstVifBufferInfo = NULL;
    MI_SYS_BufInfo_t         *pstSysBufInfo    = NULL;

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_PORT_NUM_MAX; u32PortIndex++)
    {
        pstSysBufInfo = pstOutputTask->pastOutputPortBufInfo[u32PortIndex];
        pstDevPortRes = &pstDevRes->stPortRes[u32PortIndex];

        _MI_VIF_PASS_CheckFrameModeBuff(pstDevRes->u8DevId, u32PortIndex);

        if (!pstSysBufInfo || pstOutputTask->bRewindOutputPortBuf[u32PortIndex])
        {
            continue;
        }

        u32SysTaskId = pstSysBufInfo->u32SequenceNumber;
        CAM_OS_LIST_FOR_EACH_ENTRY(pstVifBufferInfo, &pstDevPortRes->stBufferListHead, stBufferListNode)
        {
            if (!pstVifBufferInfo->bFramedone && (!pstDevPortRes->bEnable || !pstDevPortRes->u8RefCnt))
            {
                pstVifBufferInfo->bFramedone = TRUE;
                pstVifBufferInfo->bNeedDrop  = TRUE;
            }

            if (pstVifBufferInfo->u32TaskId == u32SysTaskId && (pstVifBufferInfo->bFramedone || !pstDevPortRes->bEnable))
            {
                u32FrameDoneCnt++;
            }
            else if (pstVifBufferInfo->bSkipFrame)
            {
                u32FrameDoneCnt++;
            }
        }
    }

    return u32FrameDoneCnt;
}

static MI_S32 _MI_VIF_PASS_GetWaitFrameDoneCnt(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32                    u32PortIndex               = 0;
    MI_U32                    u32WaitFrameDoneCntPerTask = 0;
    MI_SYS_BufInfo_t         *pstSysBufInfo              = NULL;
    MI_U32                    u32SysTaskId               = 0;
    MI_VIF_IMPL_PortRes_t    *pstDevPortRes              = NULL;
    MI_VIF_IMPL_BufferInfo_t *pstVifBufferInfo           = NULL;

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_PORT_NUM_MAX; u32PortIndex++)
    {
        pstSysBufInfo = pstOutputTask->pastOutputPortBufInfo[u32PortIndex];
        pstDevPortRes = &pstDevRes->stPortRes[u32PortIndex];

        if (!pstSysBufInfo || pstOutputTask->bRewindOutputPortBuf[u32PortIndex])
        {
            continue;
        }

        u32SysTaskId = pstSysBufInfo->u32SequenceNumber;
        CAM_OS_LIST_FOR_EACH_ENTRY(pstVifBufferInfo, &pstDevPortRes->stBufferListHead, stBufferListNode)
        {
            if (pstVifBufferInfo->u32TaskId == u32SysTaskId)
            {
                u32WaitFrameDoneCntPerTask++;
            }
        }
    }

    return u32WaitFrameDoneCntPerTask;
}

static void _MI_VIF_PASS_FindDoneBuff(MI_VIF_IMPL_PortRes_t *pstDevPortRes, MI_U32 OutputId, MI_U32 TaskId, MI_VIF_IMPL_BufferInfo_t **pstVifBufferInfo)
{
    MI_VIF_IMPL_BufferInfo_t *pos = NULL;
    MI_VIF_IMPL_BufferInfo_t *n   = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, n, &pstDevPortRes->stBufferListHead, stBufferListNode)
    {
        if (pos->bFramedone && pos->u32TaskId == TaskId && pos->u32OutputId == OutputId)
        {
            *pstVifBufferInfo = pos;
            break;
        }
    }
}

static MI_BOOL _MI_VIF_PASS_CheckVifBuffNeedDrop(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32  u32PortIndex = 0;
    MI_BOOL bNeedDrop    = FALSE;

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_PORT_NUM_MAX; u32PortIndex++)
    {
        MI_VIF_IMPL_PortRes_t    *pstDevPortRes    = &pstDevRes->stPortRes[u32PortIndex];
        MI_VIF_IMPL_BufferInfo_t *pstVifBufferInfo = NULL;
        MI_VIF_IMPL_BufferInfo_t *n                = NULL;

        if (!pstOutputTask->pastOutputPortBufInfo[u32PortIndex])
        {
            continue;
        }

        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstVifBufferInfo, n, &pstDevPortRes->stBufferListHead, stBufferListNode)
        {
            if (pstVifBufferInfo->bFramedone == TRUE && pstVifBufferInfo->u32TaskId == pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u32SequenceNumber)
            {
                if (!pstDevPortRes->bEnable || pstVifBufferInfo->bNeedDrop == TRUE)
                {
                    bNeedDrop = TRUE;
                }
                MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_BUFFER, 632, "devId%d, port%d, phyaddr:0x%llx, bSkipFrame:%d, Fifofulldrop:%d, bNeeddrop:%d\n",
                               pstDevRes->u8DevId, u32PortIndex, pstVifBufferInfo->phyAddr, pstVifBufferInfo->bSkipFrame, pstVifBufferInfo->bNeedDrop);
            }
        }
    }

    return bNeedDrop;
}

static void _MI_VIF_PASS_DequeVifFramebuffer(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32 u32PortIndex = 0;
    MI_U32 u32SysTaskId = 0;

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_PORT_NUM_MAX; u32PortIndex++)
    {
        MI_VIF_IMPL_PortRes_t    *pstDevPortRes    = &pstDevRes->stPortRes[u32PortIndex];
        MI_VIF_IMPL_BufferInfo_t *pstVifBufferInfo = NULL;
        MI_VIF_IMPL_BufferInfo_t *n                = NULL;

        if (!pstOutputTask->pastOutputPortBufInfo[u32PortIndex])
        {
            continue;
        }

        u32SysTaskId = pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u32SequenceNumber;
        CamOsSpinLockIrqSave(&pstDevPortRes->stBufferSpinlock);
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstVifBufferInfo, n, &pstDevPortRes->stBufferListHead, stBufferListNode)
        {
            if (u32SysTaskId == pstVifBufferInfo->u32TaskId)
            {
                MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_BUFFER, 665, "Dev:%d port:%d Addr:0x%llx TaskId:%d Meta:0x%llx\n", pstDevRes->u8DevId, u32PortIndex,
                               pstVifBufferInfo->phyAddr, pstVifBufferInfo->u32TaskId, pstDevPortRes->u64MetaInfo);
                CAM_OS_LIST_DEL(&pstVifBufferInfo->stBufferListNode);
                CamOsMemCacheFree(&pstDevRes->stDevCachePool, pstVifBufferInfo);
            }
        }
        CamOsSpinUnlockIrqRestore(&pstDevPortRes->stBufferSpinlock);
    }
}

static MI_BOOL _MI_VIF_PASS_IsRealtimeModeDone(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, mi_sys_TaskStatus_e *peStatus)
{
    MI_VIF_IMPL_DrvChnRes_t *pstDrvChnRes      = &gp_stVifModRes->stDrvRes.stDrvChnRes[pstDevRes->u32MainChnId];
    MI_BOOL                  bRealtimeModeDone = FALSE;

    if (!pstDevRes->stPortRes[0].bEnable)
    {
        *peStatus         = E_MI_SYS_TASK_DROP;
        bRealtimeModeDone = TRUE;
    }
    else if ((MI_U32)pstOutputTask->pOutputTaskDrvPrivData == pstDrvChnRes->u32NeedDeqTaskNum)
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 692, "privdata %d,  DeqTaskNum %d \n", (MI_U32)pstOutputTask->pOutputTaskDrvPrivData,
                       pstDrvChnRes->u32NeedDeqTaskNum);
        *peStatus = E_MI_SYS_TASK_RUNING;
    }
    else
    {
        *peStatus         = E_MI_SYS_TASK_DONE;
        bRealtimeModeDone = TRUE;
    }

    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_BUFFER | MI_VIF_DBG_AOV, 704, "check realtime dev %d,chn %d , ret %d, privdata/u32NeedDeqTaskNum(%d,%d)\n",
                   pstDevRes->u8DevId, pstDrvChnRes->u32ChnId, *peStatus, (MI_U32)pstOutputTask->pOutputTaskDrvPrivData, pstDrvChnRes->u32NeedDeqTaskNum);

    return bRealtimeModeDone;
}

static MI_BOOL _MI_VIF_PASS_IsFrameModeDone(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, mi_sys_TaskStatus_e *peStatus)
{
    MI_U32  u32WaitFrameDoneCntPerTask = 0, u32FrameDoneCnt = 0;
    MI_BOOL bNeedDrop      = FALSE;
    MI_BOOL bFrameModeDone = FALSE;

    u32WaitFrameDoneCntPerTask = _MI_VIF_PASS_GetWaitFrameDoneCnt(pstDevRes, pstOutputTask);
    u32FrameDoneCnt            = _MI_VIF_PASS_GetFrameDoneCnt(pstDevRes, pstOutputTask);

    if (u32FrameDoneCnt >= u32WaitFrameDoneCntPerTask)
    {
        bNeedDrop = _MI_VIF_PASS_CheckVifBuffNeedDrop(pstDevRes, pstOutputTask);
        if (!pstDevRes->bEnable || bNeedDrop == TRUE)
        {
            *peStatus = E_MI_SYS_TASK_DROP;
        }
        else
        {
            *peStatus      = E_MI_SYS_TASK_DONE;
            bFrameModeDone = TRUE;
        }
    }
    else
    {
        *peStatus = E_MI_SYS_TASK_RUNING;
    }

    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_BUFFER, 744, "check framemode dev %d, ret %d, wait/framedone cnt(%d,%d)\n", pstDevRes->u8DevId, *peStatus,
                   u32WaitFrameDoneCntPerTask, u32FrameDoneCnt);

    return bFrameModeDone;
}

static MI_S32 _MI_VIF_PASS_SetMultiPlaneFrameId(MI_VIF_IMPL_DevRes_t *pstDevRes, MI_VIF_IMPL_PortRes_t *pstPortRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_VIF_DEV                devId            = pstDevRes->u8DevId;
    MI_VIF_GROUP              groupId          = MI_VIF_GROUP_OF(devId);
    MI_VIF_IMPL_GroupRes_t   *pstGroupRes      = &gp_stVifModRes->stGroupRes[groupId];
    MI_SYS_BufInfo_t         *pstSysBufInfo    = pstOutputTask->pastOutputPortBufInfo[pstPortRes->u8PortId];
    MI_U32                    chnPerInput      = pstGroupRes->stGroupAttr.eHDRFusionTpye + 1;
    MI_U32                    outputCnt        = 0;
    MI_U8                     u8BufferID       = 0;
    MI_VIF_IMPL_OutputNode_t *pstOutputNode    = NULL;
    MI_U32                    u32SysTaskId     = pstSysBufInfo->u32SequenceNumber;
    MI_VIF_IMPL_BufferInfo_t *pstVifBufferInfo = NULL;
    MI_VIF_IMPL_DrvOutputRes_t *pstOuputRes    = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstOutputNode, &pstPortRes->stDrvOutputListHead, stOutputListNode)
    {
        pstVifBufferInfo = NULL;
        if (outputCnt % chnPerInput == 0)
        {
            _MI_VIF_PASS_FindDoneBuff(pstPortRes, pstOutputNode->stDrvOutputRes->u32OutputId, u32SysTaskId, &pstVifBufferInfo);
            if (!pstVifBufferInfo)
            {
                continue;
            }
            pstOuputRes = &gp_stVifModRes->stDrvRes.stDrvOutputRes[pstOutputNode->stDrvOutputRes->u32OutputId];
            pstSysBufInfo->stFrameDataMultiPlane.stSubPlanes[u8BufferID].u64FrameId = pstVifBufferInfo->u64MetaData + pstOuputRes->u64EventCnt[0];
            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 783, "Dev %d Multi Plane buff id %d meta 0x%llx \n", pstDevRes->u8DevId, u8BufferID,
                           pstSysBufInfo->stFrameDataMultiPlane.stSubPlanes[u8BufferID].u64FrameId);
            u8BufferID++;
        }
        outputCnt++;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_PASS_SetOutPutPortTaskInfo(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32 u32PortIndex = 0;

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_PORT_NUM_MAX; u32PortIndex++)
    {
        MI_VIF_IMPL_PortRes_t    *pstPortRes       = &pstDevRes->stPortRes[u32PortIndex];
        MI_SYS_BufInfo_t         *pstSysBufInfo    = pstOutputTask->pastOutputPortBufInfo[u32PortIndex];
        MI_U32                    u32SysTaskId     = 0;
        MI_VIF_IMPL_OutputNode_t *pstOutputNode    = NULL;
        MI_VIF_IMPL_BufferInfo_t *pstVifBufferInfo = NULL;
        MI_VIF_IMPL_ChnNode_t    *pstChnNode       = NULL;

        if (!pstSysBufInfo)
        {
            continue;
        }

        if (pstSysBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
        {
            _MI_VIF_PASS_SetMultiPlaneFrameId(pstDevRes, pstPortRes, pstOutputTask);
            continue;
        }

        u32SysTaskId  = pstSysBufInfo->u32SequenceNumber;
        pstOutputNode = CAM_OS_LIST_LAST_ENTRY(&pstPortRes->stDrvOutputListHead, MI_VIF_IMPL_OutputNode_t, stOutputListNode);
        pstChnNode    = CAM_OS_LIST_LAST_ENTRY(&pstDevRes->stDrvChnListHead, MI_VIF_IMPL_ChnNode_t, stChnListNode);
        _MI_VIF_PASS_FindDoneBuff(pstPortRes, pstOutputNode->stDrvOutputRes->u32OutputId, u32SysTaskId, &pstVifBufferInfo);
        if (!pstVifBufferInfo)
        {
            continue;
        }

        pstSysBufInfo->u64Pts   = pstVifBufferInfo->u64Pts;
        pstPortRes->u64MetaInfo = ((MI_U64)pstChnNode->stDrvChnRes->u32ChnId << 48) + pstOutputNode->stDrvOutputRes->u64EventCnt[0];
        if (pstSysBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            pstSysBufInfo->stFrameData.eFieldType = pstDevRes->stDevAttr.eField;
        }
        pstSysBufInfo->u64SidebandMsg = (pstPortRes->u64MetaInfo & MI_VIF_SIDEBAND_META_MASK) | MI_VIF_SIDEBAND_FRAME | MI_VIF_SIDEBAND_FROM_VIF
                                        | (MI_U64)(pstOutputTask->u16TaskFence & 1) << 57;
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 846, "u64SidebandMsg:%llx, meta:%llx\n", pstSysBufInfo->u64SidebandMsg, pstPortRes->u64MetaInfo);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_PASS_SetRealTimeSideBandMsg(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_BOOL bAovLastFrame)
{
    MI_VIF_DEV   devId        = pstDevRes->u8DevId;
    MI_VIF_GROUP groupId      = MI_VIF_GROUP_OF(devId);
    MI_U32       u32PortIndex = 0;
    MI_U32       u32SensorList;

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_PORT_NUM_MAX; u32PortIndex++)
    {
        MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[u32PortIndex];

        if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex] && pstPortRes->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            MI_U8 snrId, planeId;

            if (g_mi_sensor_internal_apis.DRV_SENSOR_IF_Dev2SnrPadId(groupId, devId, &snrId, &planeId))
            {
                DBG_ERR(872, "[%s] groupId%d dev%d Get SNR pad id err!\n", __FUNCTION__, groupId, devId);
            }
            u32SensorList = snrId;
            pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u64SidebandMsg =
                (MI_U64)MI_VIF_SIDEBAND_REALTIME << MI_VIF_SIDEBAND_SHIFT | (MI_U64)bAovLastFrame << 32 | u32SensorList;
            pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u64SidebandMsg |= MI_VIF_SIDEBAND_FROM_VIF;
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_PASS_SetModparamInfo(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    mi_sys_ModParaInfoArray_t stModParaInfo = {0};
    MI_U32                    u32PortIndex  = 0;
    MI_S32                    s32Ret        = MI_SUCCESS;

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_PORT_NUM_MAX; u32PortIndex++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex])
        {
            pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u64Pts = pstDevRes->stFrameInfo.u64FrameStartPts;
            s32Ret = g_miSysInternalApis.mi_sys_GetModParaInfoArray(pstOutputTask->pastOutputPortBufInfo[u32PortIndex], &stModParaInfo);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(901, "get ModPara ERR! ret: %d\n", s32Ret);
            }

            stModParaInfo.u32FrameId       = pstDevRes->u32AsyncLastIsrNum;
            stModParaInfo.u64FrameStartPts = pstDevRes->stFrameInfo.u64FrameStartPts;
            MI_VIF_PRINT("vif dev%d,set frameid:%u FrameStartPts:%llu stBufInfo.u64Pts %llu\n", pstDevRes->u8DevId, stModParaInfo.u32FrameId,
                         stModParaInfo.u64FrameStartPts, pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u64Pts);

            s32Ret = g_miSysInternalApis.mi_sys_PutModParaInfoArray(pstOutputTask->pastOutputPortBufInfo[u32PortIndex], &stModParaInfo);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(912, "put ModPara ERR! ret: %d\n", s32Ret);
            }
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_PASS_SetOutputTaskDropFlag(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32 u32PortIndex = 0;

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_PORT_NUM_MAX; u32PortIndex++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex] && pstDevRes->stForceFrameParam.u32DropCnt)
        {
            MI_VIF_PRINT("vif stForceFrameParam  control drop, cnt:%d\n", pstDevRes->stForceFrameParam.u32DropCnt);
            pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->bDrop = TRUE;
            pstDevRes->stForceFrameParam.u32DropCnt--;
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_PASS_Lock(MI_VIF_IMPL_DevRes_t *pstDevInfo)
{
    CamOsRwsemDownRead(&pstDevInfo->stDevMutex);
    pstDevInfo->stDevMutexInfo[0].s8DownFunction = pstDevInfo->stDevMutexInfo[1].s8DownFunction;
    pstDevInfo->stDevMutexInfo[0].u32DownLine    = pstDevInfo->stDevMutexInfo[1].u32DownLine;
    pstDevInfo->stDevMutexInfo[0].u64DownTime    = pstDevInfo->stDevMutexInfo[1].u64DownTime;
    pstDevInfo->stDevMutexInfo[1].s8DownFunction = (const MI_U8 *)__FUNCTION__;
    pstDevInfo->stDevMutexInfo[1].u32DownLine    = 946;
    MI_VIF_NOW_US(pstDevInfo->stDevMutexInfo[1].u64DownTime);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_PASS_UnLock(MI_VIF_IMPL_DevRes_t *pstDevInfo)
{
    pstDevInfo->stDevMutexInfo[0].s8UpFunction = pstDevInfo->stDevMutexInfo[1].s8UpFunction;
    pstDevInfo->stDevMutexInfo[0].u32UpLine    = pstDevInfo->stDevMutexInfo[1].u32UpLine;
    pstDevInfo->stDevMutexInfo[0].u64UpTime    = pstDevInfo->stDevMutexInfo[1].u64UpTime;
    pstDevInfo->stDevMutexInfo[1].s8UpFunction = (const MI_U8 *)__FUNCTION__;
    pstDevInfo->stDevMutexInfo[1].u32UpLine    = 959;
    MI_VIF_NOW_US(pstDevInfo->stDevMutexInfo[1].u64UpTime);
    CamOsRwsemUpRead(&pstDevInfo->stDevMutex);

    return MI_SUCCESS;
}

MI_S32 MI_VIF_PASS_OnPollingAsyncOutputTaskConfigDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig, MI_U32 u32TimeoutMs, void *pUsrData)
{
    MI_S32                     ePollingAsyncOutputTaskkStatus = MI_SUCCESS;
    MI_VIF_IMPL_DevRes_t      *pstDevRes                      = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    MI_BOOL                    bNeedAllocBuf                  = FALSE;
    MI_VIF_IMPL_DevCtlAttr_t  *pstDevCtlAttr                  = NULL;

    MI_VIF_CHECK_POINTER(975, pUsrData);
    MI_VIF_CHECK_POINTER(976, pstOutBufConfig);

    pstDevCtlAttr = &gp_stVifModRes->pstModuleCtlAttr->stGroupCtlAttr[MI_VIF_GROUP_OF(pstDevRes->u8DevId)].stDevCtlAttr[MI_VIF_DEV_OF(pstDevRes->u8DevId)];
    pstDevRes->u32AsyncOutPutTaskCnt++;
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 985, "flow dev %d, pollingcnt %d\n", pstDevRes->u8DevId, pstDevRes->u32AsyncOutPutTaskCnt);

    MI_VIF_PASS_Lock(pstDevRes);

    if (!pstDevRes->bEnable || pstOutBufConfig->u16ChnId)
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 990, "dev %d, dev enable %d, chnid %d\n", pstDevRes->u8DevId, pstDevRes->bEnable, pstOutBufConfig->u16ChnId);
        ePollingAsyncOutputTaskkStatus = E_MI_ERR_CHN_NO_CONTENT;
        goto EXIT;
    }

    if (pstDevRes->bSleepModeParamUpdate)
    {
        if (pstDevRes->stSleepModeParams.bSleepEnable != pstDevRes->stSleepModeParamsBackup.bSleepEnable)
        {
            CamOsMemcpy(&pstDevRes->stSleepModeParams, &pstDevRes->stSleepModeParamsBackup, sizeof(MI_VIF_SleepModeParams_t));
            CamOsMemset(&pstDevRes->stFrameEndInfo, 0, sizeof(MI_VIF_FrameEndInfo_t));
            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_AOV, 1007, "dev %d update sleepmode enable:%d cnt:%d\n", pstDevRes->u8DevId,
                           pstDevRes->stSleepModeParamsBackup.bSleepEnable, pstDevRes->stSleepModeParamsBackup.u32FrameCntBeforeSleep);
        }
        pstDevRes->bSleepModeParamUpdate = FALSE;
    }

    if (pstDevRes->stSleepModeParams.bSleepEnable == TRUE && pstDevRes->stSleepModeParams.u32FrameCntBeforeSleep == 0)
    {
        ePollingAsyncOutputTaskkStatus = E_MI_ERR_CHN_NO_CONTENT;
        goto EXIT;
    }

    bNeedAllocBuf = _MI_VIF_PASS_NeedAllocBuf(pstOutBufConfig, pstDevRes);

    if (_MI_VIF_PASS_CopySaveUserConfig(pstDevRes) != MI_SUCCESS)
    {
        ePollingAsyncOutputTaskkStatus = E_MI_ERR_CHN_NO_CONTENT;
        goto EXIT;
    }

    if (_MI_VIF_PASS_OutputBufferConfig(pstOutBufConfig, pstDevRes) != MI_SUCCESS)
    {
        ePollingAsyncOutputTaskkStatus = E_MI_ERR_CHN_NO_CONTENT;
        goto EXIT;
    }

    ePollingAsyncOutputTaskkStatus = bNeedAllocBuf == TRUE ? MI_SUCCESS : E_MI_ERR_CHN_NO_CONTENT;
    if (pstDevCtlAttr->bDevEnableFrameStartPts == TRUE)
    {
        pstOutBufConfig->bAllocModParaInfo = TRUE;
    }

EXIT:
    if (ePollingAsyncOutputTaskkStatus == MI_SUCCESS)
    {
        MI_BOOL bOverCnt = FALSE;

        _MI_VIF_PASS_AdjustFuncRewindStatus(&pstDevRes->u32RewindCnt, &bOverCnt);
        if (bOverCnt == TRUE)
        {
            DBG_WRN(1057, "Dev %d, force sleep \n", pstDevRes->u8DevId);
            ePollingAsyncOutputTaskkStatus = E_MI_ERR_CHN_NO_CONTENT;
        }
    }
    else
    {
        pstDevRes->u32RewindCnt = 0;
    }

    if (pstDevRes->stPortRes[0].stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME && pstOutBufConfig->bNeedAllocOutputBuf[0]
        && ePollingAsyncOutputTaskkStatus == MI_SUCCESS)
    {
        MI_VIF_IMPL_ModRes_t *pstModuleRes = gp_stVifModRes;

        CamOsAtomicIncReturn(&pstModuleRes->u32RealtimeTaskCnt);
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1071, "Dev %d,u32RealtimeTaskCnt:%d \n", pstDevRes->u8DevId,
                       CamOsAtomicRead(&pstModuleRes->u32RealtimeTaskCnt));
    }

    MI_VIF_PASS_UnLock(pstDevRes);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW | MI_VIF_DBG_AOV, 1078, "flow dev %d, ret %d, bNeedAlloc(%d,%d)\n", pstDevRes->u8DevId,
                   ePollingAsyncOutputTaskkStatus, pstOutBufConfig->bNeedAllocOutputBuf[0], pstOutBufConfig->bNeedAllocOutputBuf[1]);

    return ePollingAsyncOutputTaskkStatus;
}

MI_S32 MI_VIF_PASS_OnOutputPortBufReleaseDev(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurryPort, MI_SYS_BufInfo_t *pstBufInfo)
{
    MI_VIF_DEV             devId      = pstChnCurryPort->u8DevId;
    MI_U8                  portId     = pstChnCurryPort->u8PortId;
    MI_VIF_IMPL_DevRes_t  *pstDevRes  = MI_VIF_DEV_RES(devId);
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[portId];
    MI_VIF_PortWorkMode_e  eVifWorkMode;
    MI_VIF_GROUP           groupId       = MI_VIF_GROUP_OF(devId);
    MI_U32                 u32SnrPadList = 0;
    MI_BOOL                bAovLastFrame = FALSE;

    MI_VIF_CHECK_POINTER(1098, pstChnCurryPort);
    MI_VIF_CHECK_POINTER(1099, pstBufInfo);

    pstDevRes->u32BufReleaseCnt++;
    pstDevRes->u32SleepModeDeqCnt++;
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1104, "flow dev %d\n", pstDevRes->u8DevId);

    if (!pstPortRes->bEnable)
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 1108, "Dev%d, port%d, porten %d", pstDevRes->u8DevId, portId, pstPortRes->bEnable);
        return MI_ERR_VIF_INVALID_DEVID;
    }

    MI_VIF_PASS_Lock(pstDevRes);
    eVifWorkMode = pstPortRes->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME ? E_MI_VIF_PORT_WORK_MODE_REALTIME : E_MI_VIF_PORT_WORK_MODE_FRAMEMODE;

    if (eVifWorkMode == E_MI_VIF_PORT_WORK_MODE_REALTIME && pstDevRes->stSleepModeParams.bSleepEnable == TRUE
        && pstDevRes->stSleepModeParams.u32FrameCntBeforeSleep == 0)
    {
        if (pstBufInfo->u64SidebandMsg >> MI_VIF_SIDEBAND_SHIFT == MI_VIF_SIDEBAND_REALTIME)
        {
            u32SnrPadList = pstBufInfo->u64SidebandMsg;
            bAovLastFrame = (pstBufInfo->u64SidebandMsg >> 32) & 1;
            if (bAovLastFrame && pstDevRes->u32SleepModeEnqCnt == pstDevRes->u32SleepModeDeqCnt)
            {
                if (MI_VIF_DRVCFG_SensorSTR(E_MI_SNR_PM_SUSPEND, groupId, pstDevRes->u8DevId) != MI_SUCCESS)
                {
                    DBG_ERR(1134, "MI_VIF_DRVCFG_SensorSTR group %d dev %d failed\n", groupId, pstDevRes->u8DevId);
                }
                pstDevRes->bSensorSuspend                    = TRUE;
                pstDevRes->stForceFrameParam.u32ForceFrameCnt = 0;
            }
        }
    }

    MI_VIF_PASS_UnLock(pstDevRes);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW | MI_VIF_DBG_AOV, 1146,
                   "flow dev %d, eVifWorkMode: %d, bSleepEnable %d, u32FrameCntBeforeSleep %d, sidebandmsg %llx bAovLastFrame:%du32BufReleaseCnt:%d u32SleepModeEnqCnt:%d u32SleepModeDeqCnt:%d\n",
                   pstDevRes->u8DevId, eVifWorkMode, pstDevRes->stSleepModeParams.bSleepEnable, pstDevRes->stSleepModeParams.u32FrameCntBeforeSleep,
                   pstBufInfo->u64SidebandMsg, bAovLastFrame, pstDevRes->u32BufReleaseCnt, pstDevRes->u32SleepModeEnqCnt, pstDevRes->u32SleepModeDeqCnt);

    return MI_SUCCESS;
}

mi_sys_TaskPrepareRes_e MI_VIF_PASS_OnPrepareAsyncOutputTaskMetaInfo(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    mi_sys_TaskPrepareRes_e  ePrepareOutputTaskMetaInfoStatus = E_MI_SYS_TASK_PREPARE_SUCCESS;
    MI_VIF_IMPL_DevRes_t    *pstDevRes                        = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    MI_VIF_IMPL_DrvChnRes_t *pstDrvChnRes                     = NULL;
    MI_BOOL                  bAovLastFrame                    = FALSE;

    MI_VIF_CHECK_POINTER(1167, pUsrData);
    MI_VIF_CHECK_POINTER(1168, pstOutputTask);

    pstDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[pstDevRes->u32MainChnId];
    pstDevRes->u32MetaInfoCnt++;
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1175, "flow dev %d, OutputTaskMetaInfocnt %d \n", pstDevRes->u8DevId, pstDevRes->u32MetaInfoCnt);

    MI_VIF_PASS_Lock(pstDevRes);

    if (pstDevRes->stSleepModeParams.bSleepEnable == TRUE)
    {
        MI_VIF_IMPL_ModRes_t *pstModRes = gp_stVifModRes;

        if (pstDevRes->stSleepModeParams.u32FrameCntBeforeSleep)
        {
            pstDevRes->stSleepModeParams.u32FrameCntBeforeSleep--;
            if (pstDevRes->stSleepModeParams.u32FrameCntBeforeSleep == 0)
            {
                bAovLastFrame = TRUE;
                CamOsPrintf("dev %d, OutputTaskMetaInfocnt check is AovLastFrame>>\n", pstDevRes->u8DevId);
            }

            if (CamOsAtomicRead(&pstModRes->u32RealtimeBindCnt) == MI_VIF_DUAL_BIND_CNT && pstDevRes->u8DevId == MI_VIF_DUAL_MASTER_DEV)
            {
                MI_VIF_IMPL_DevRes_t    *pstSlaveDevRes = MI_VIF_DEV_RES(MI_VIF_DUAL_SLAVE_DEV);
                MI_VIF_IMPL_DrvChnRes_t *pstSlaveChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[MI_VIF_DUAL_SLAVE_DEV];

                pstSlaveChnRes->u32NeedNewTaskNum++;
                g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstSlaveDevRes->hMiDev, 0, 0, FALSE);
            }
        }
        else
        {
            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 1207, "Dev%d, NewTask%d", pstDevRes->u8DevId, pstDrvChnRes->u32NeedNewTaskNum);
            ePrepareOutputTaskMetaInfoStatus = E_MI_SYS_TASK_PREPARE_DROP;
            goto EXIT;
        }
    }

    pstDevRes->u32SleepModeEnqCnt++;
    pstOutputTask->u16TaskFence = bAovLastFrame;
    _MI_VIF_PASS_SetRealTimeSideBandMsg(pstDevRes, pstOutputTask, bAovLastFrame);
    _MI_VIF_PASS_SetOutputTaskDropFlag(pstDevRes, pstOutputTask);

EXIT:
    MI_VIF_DEBUG_PrepareOutTaskMetaInfo(pstDevRes, ePrepareOutputTaskMetaInfoStatus);
    MI_VIF_PASS_UnLock(pstDevRes);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW | MI_VIF_DBG_AOV, 1232,
                   "flow dev %d, ret %d bAovLastFrame:%d bSleepEnable:%d u32FrameCntBeforeSleep:%d prepareCnt:%d\n", pstDevRes->u8DevId,
                   ePrepareOutputTaskMetaInfoStatus, bAovLastFrame, pstDevRes->stSleepModeParams.bSleepEnable,
                   pstDevRes->stSleepModeParams.u32FrameCntBeforeSleep, pstDevRes->u32MetaInfoCnt);

    return ePrepareOutputTaskMetaInfoStatus;
}

mi_sys_TaskStatus_e MI_VIF_PASS_EnqueueOutputTaskDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    mi_sys_TaskStatus_e      eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RUNING;
    MI_VIF_IMPL_DevRes_t    *pstDevRes                = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    MI_VIF_IMPL_DrvChnRes_t *pstDrvChnRes             = NULL;
    MI_U32                   u32PortIndex             = 0;
    MI_BOOL                  bHasBuff                 = FALSE;
    MI_BOOL                  bAllFrameRateCtl         = FALSE;
    MI_S32                   s32Ret                   = MI_SUCCESS;

    MI_VIF_CHECK_POINTER(1252, pUsrData);

    pstDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[pstDevRes->u32MainChnId];
    pstDevRes->u32EnqueCnt++;
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1259, "flow dev %d, enquecnt %d \n", pstDevRes->u8DevId, pstDevRes->u32EnqueCnt);

    if (!pstOutputTask)
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 1264, "dev %d, output task null \n", pstDevRes->u8DevId);
        return E_MI_SYS_TASK_RETRY_LATER;
    }

    MI_VIF_PASS_Lock(pstDevRes);

    if (MI_VIF_CHECK_EnqueueInfo(pstDevRes) != MI_SUCCESS)
    {
        eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
        goto EXIT;
    }

    bHasBuff = _MI_VIF_PASS_HaveOutputBuffer(pstDevRes, pstOutputTask, &bAllFrameRateCtl);
    if (!bHasBuff)
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 1280, "dev %d , getbuff allbuffer fail NewTaskNum:%d LastIsrNum:%d \n", pstDevRes->u8DevId,
                       pstDrvChnRes->u32NeedNewTaskNum, pstDevRes->u32AsyncLastIsrNum);
        eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
        goto EXIT;
    }

    if (!MI_VIF_CHECK_CanUnmask(pstDevRes, pstOutputTask))
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 1292, "dev %d isp has not enqueue\n", pstDevRes->u8DevId);
        eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
        goto EXIT;
    }

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_PORT_NUM_MAX; u32PortIndex++)
    {
        s32Ret = MI_VIF_IMPL_PortCfg(pstDevRes->u8DevId, u32PortIndex);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1308, "Dev %d, Port %d, PortCfg fail, retry later \n", pstDevRes->u8DevId, u32PortIndex);
            eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
            goto EXIT;
        }

        s32Ret = MI_VIF_DRVCFG_PortEnable(pstDevRes->u8DevId, u32PortIndex);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1324, "Dev %d, Port %d, port enable fail, retry later \n", pstDevRes->u8DevId, u32PortIndex);
            eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
            goto EXIT;
        }

        s32Ret = _MI_VIF_PASS_QueueFrameBuffer(pstDevRes->u8DevId, pstOutputTask, u32PortIndex);
        if (s32Ret != MI_SUCCESS)
        {
            if (s32Ret != MI_ERR_VIF_BUF_FULL)
            {
                DBG_ERR(1344, "Dev %d, Port %d, QueueFrmaeBuffer fail, retry later \n", pstDevRes->u8DevId, u32PortIndex);
            }
            eEnqueueOutputTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
            goto EXIT;
        }

        if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex])
        {
            CamOsAtomicIncReturn(&pstDevRes->stPortRes[u32PortIndex].stAtomTask);
        }
    }

    pstDevRes->u32AsyncLastIsrNum = pstDrvChnRes->u32NeedNewTaskNum;
    MI_VIF_IMPL_StreamOnOff(pstDevRes->u8DevId, TRUE);

EXIT:
    if (eEnqueueOutputTaskStatus == E_MI_SYS_TASK_RETRY_LATER && pstDevRes->stPortRes[0].stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        MI_VIF_IMPL_ModRes_t *pstModuleRes = gp_stVifModRes;

        if (CamOsAtomicRead(&pstModuleRes->u32RealtimeTaskCnt) > 0)
        {
            CamOsAtomicDecReturn(&pstModuleRes->u32RealtimeTaskCnt);
            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1398, "Dev %d,u32RealtimeTaskCnt:%d \n", pstDevRes->u8DevId,
                           CamOsAtomicRead(&pstModuleRes->u32RealtimeTaskCnt));
        }
        pstModuleRes->s32NewRealtimeCh = MI_VIF_REALTIME_CH_NONE;
    }

    if (bAllFrameRateCtl == TRUE)
    {
        MI_BOOL bOverCnt = FALSE;

        _MI_VIF_PASS_AdjustFuncRewindStatus(&pstDevRes->u32RewindCnt, &bOverCnt);
        if (bOverCnt == TRUE)
        {
            eEnqueueOutputTaskStatus = E_MI_SYS_TASK_DROP;
        }
    }
    else
    {
        pstDevRes->u32RewindCnt = 0;
    }

    if (eEnqueueOutputTaskStatus == E_MI_SYS_TASK_RUNING)
    {
        pstDevRes->u32EnqRunCnt++;
        pstOutputTask->pOutputTaskDrvPrivData = (void *)pstDrvChnRes->u32NeedDeqTaskNum;
    }

    MI_VIF_PASS_UnLock(pstDevRes);

    if (pstDevRes->bSensorSuspend && eEnqueueOutputTaskStatus == E_MI_SYS_TASK_RUNING)
    {
        MI_U64 u64EnterTime, u64ExitTime;

        MI_VIF_NOW_US(u64EnterTime);
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_STR, 1432, "flow dev %d EnterTime %llu\n", pstDevRes->u8DevId, u64EnterTime);
        MI_VIF_IMPL_LockDev(pstDevRes);
        s32Ret = MI_VIF_DRVCFG_ExitPreSuspend(pstDevRes->u8DevId);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1438, "Dev %d,ExitPreSuspend fail\n", pstDevRes->u8DevId);
        }
        MI_VIF_IMPL_UnLockDev(pstDevRes);
        pstDevRes->bSensorSuspend = FALSE;
        MI_VIF_NOW_US(u64ExitTime);
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_STR, 1444, "flow dev %d ExitTime %llu, CostTime %llu, ret %d\n", pstDevRes->u8DevId, u64ExitTime,
                       u64ExitTime > u64EnterTime ? u64ExitTime - u64EnterTime : u64EnterTime - u64ExitTime, s32Ret);
    }

    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1448, "flow dev %d, ret %d \n", pstDevRes->u8DevId, eEnqueueOutputTaskStatus);

    return eEnqueueOutputTaskStatus;
}

MI_S32 MI_VIF_PASS_BarrierOutputTaskDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    MI_S32                s32Ret    = MI_SUCCESS;

    MI_VIF_CHECK_POINTER(1463, pUsrData);

    pstDevRes->u32BarrierCnt++;
    MI_VIF_PASS_Lock(pstDevRes);
    if (!pstDevRes->bEnable)
    {
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
        goto EXIT;
    }

EXIT:
    MI_VIF_PASS_UnLock(pstDevRes);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1478, "flow dev %d, barrierCnt %d ret %d \n", pstDevRes->u8DevId, pstDevRes->u32BarrierCnt, s32Ret);

    return s32Ret;
}

static MI_S32 _MI_VIF_PASS_SetOutPutPortSideBandMsg(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_VIF_GROUP            groupId       = 0;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes   = NULL;
    MI_U32                  u32PortIndex  = 0;
    MI_U64                  frameStartCnt = 0;

    DRV_VIF_Dev2GroupId(pstDevRes->u8DevId, &groupId);
    pstGroupRes = &gp_stVifModRes->stGroupRes[groupId];

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_PORT_NUM_MAX; u32PortIndex++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex])
        {
            MI_VIF_DRVCFG_GetFrameCnt(groupId, &frameStartCnt);
            if (frameStartCnt >= pstGroupRes->stIRStatusInfo.u64FrameCnt)
            {
                pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u32IrFlag = pstGroupRes->stIRStatusInfo.u8CurrentIRStatus;
            }
            else
            {
                pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u32IrFlag = pstGroupRes->stIRStatusInfo.u8LastIRStatus;
            }
            MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1511, "dev:%u, CurFrmCnt:%llu, DoneFrmCnt:%llu, IrFlag:%u\n", pstDevRes->u8DevId,
                           pstGroupRes->stIRStatusInfo.u64FrameCnt, frameStartCnt, pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u32IrFlag);
        }
    }

    return MI_SUCCESS;
}

mi_sys_TaskStatus_e MI_VIF_PASS_CheckOutputTaskStatusDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U64 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes          = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    mi_sys_TaskStatus_e   eStatus            = E_MI_SYS_TASK_RUNING;
    MI_BOOL               bPortHaveFrameMode = FALSE;
    MI_VIF_IMPL_DevCtlAttr_t *pstDevCtlAttr =
        &gp_stVifModRes->pstModuleCtlAttr->stGroupCtlAttr[MI_VIF_GROUP_OF(pstDevRes->u8DevId)].stDevCtlAttr[MI_VIF_DEV_OF(pstDevRes->u8DevId)];

    pstDevRes->u32CheckCnt++;
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1533, "flow dev %d, checkcnt %d \n", pstDevRes->u8DevId, pstDevRes->u32CheckCnt);

    MI_VIF_PASS_Lock(pstDevRes);
    bPortHaveFrameMode = MI_VIF_CHECK_IsFrameMode(pstOutputTask);

    if (!bPortHaveFrameMode)
    {
        _MI_VIF_PASS_IsRealtimeModeDone(pstDevRes, pstOutputTask, &eStatus);
    }
    else
    {
        _MI_VIF_PASS_IsFrameModeDone(pstDevRes, pstOutputTask, &eStatus);
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW | MI_VIF_DBG_AOV, 1546,
                       "flow dev %d, eStatus %d, bSleepEnable %d, u32FrameCntBeforeSleep:%d, u16TaskFence:%d u32SleepEnqCnt:%d\n", pstDevRes->u8DevId, eStatus,
                       pstDevRes->stSleepModeParams.bSleepEnable, pstDevRes->stSleepModeParams.u32FrameCntBeforeSleep, pstOutputTask->u16TaskFence,
                       pstDevRes->u32SleepModeEnqCnt);
        if (eStatus == E_MI_SYS_TASK_DONE)
        {
            pstDevRes->u32SleepModeDeqCnt++;
            _MI_VIF_PASS_SetOutPutPortTaskInfo(pstDevRes, pstOutputTask);
            if (pstOutputTask->u16TaskFence == TRUE && pstDevRes->stSleepModeParams.bSleepEnable == TRUE
                && pstDevRes->stSleepModeParams.u32FrameCntBeforeSleep == 0 && pstDevRes->u32SleepModeEnqCnt == pstDevRes->u32SleepModeDeqCnt)
            {
                MI_VIF_GROUP groupId = MI_VIF_GROUP_OF(pstDevRes->u8DevId);

                if (MI_VIF_DRVCFG_SensorSTR(E_MI_SNR_PM_SUSPEND, groupId, pstDevRes->u8DevId) != MI_SUCCESS)
                {
                    DBG_ERR(1564, "MI_VIF_DRVCFG_SensorSTR group %d dev %d failed\n", groupId, pstDevRes->u8DevId);
                }
                pstDevRes->stForceFrameParam.u32ForceFrameCnt = 0;
            }
        }
    }

    if (eStatus == E_MI_SYS_TASK_DONE)
    {
        u64 u64Time;

        g_miSysInternalApis.mi_sys_GetCurPts(&u64Time);
        pstDevRes->stFrameInfo.u64OutputTaskDonePts = u64Time - pstDevRes->stFrameInfo.u64FrameStartPts;
        _MI_VIF_PASS_SetOutPutPortSideBandMsg(pstDevRes, pstOutputTask);
    }

    if (pstDevCtlAttr->bDevEnableFrameStartPts == TRUE && eStatus == E_MI_SYS_TASK_DONE)
    {
        _MI_VIF_PASS_SetModparamInfo(pstDevRes, pstOutputTask);
    }

    MI_VIF_DEBUG_CheckOutputTaskStatusDev(pstDevRes, pstOutputTask, bPortHaveFrameMode, eStatus);
    MI_VIF_PASS_UnLock(pstDevRes);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1590, "flow dev %d, ret %d \n", pstDevRes->u8DevId, eStatus);

    return eStatus;
}

mi_sys_TaskStatus_e MI_VIF_PASS_DequeueOutputTaskDev(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_VIF_IMPL_DevRes_t  *pstDevRes                = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    MI_U32                 u32PortIndex             = 0;
    MI_VIF_IMPL_PortRes_t *pPortCtx                 = NULL;
    mi_sys_TaskStatus_e    eDequeueOutputTaskStatus = E_MI_SYS_TASK_DONE;
    MI_U64                 u64VifEndTime            = 0;

    pstDevRes->u32DequeCnt++;
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1606, "flow dev %d, dequecnt %d \n", pstDevRes->u8DevId, pstDevRes->u32DequeCnt);

    MI_VIF_PASS_Lock(pstDevRes);
    _MI_VIF_PASS_DequeVifFramebuffer(pstDevRes, pstOutputTask);

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_PORT_NUM_MAX; u32PortIndex++)
    {
        pPortCtx = &pstDevRes->stPortRes[u32PortIndex];
        if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex])
        {
            if (CamOsAtomicRead(&pPortCtx->stAtomTask) <= 0)
            {
                DBG_WRN(1619, "dev%d port%d atom<=0 \n", pstDevRes->u8DevId, u32PortIndex);
                eDequeueOutputTaskStatus = E_MI_SYS_TASK_DROP;
                goto EXIT;
            }
            CamOsAtomicDecReturn(&pPortCtx->stAtomTask);

            if (pPortCtx->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
            {
                MI_VIF_IMPL_ModRes_t *pstModuleRes = gp_stVifModRes;

                CamOsAtomicDecReturn(&pstModuleRes->u32RealtimeTaskCnt);
                MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1630, "Dev %d,u32RealtimeTaskCnt:%d \n", pstDevRes->u8DevId,
                               CamOsAtomicRead(&pstModuleRes->u32RealtimeTaskCnt));
                if (pstModuleRes->s32NewRealtimeCh == pstDevRes->u8DevId)
                {
                    pstModuleRes->s32NewRealtimeCh = MI_VIF_REALTIME_CH_NONE;
                }
            }

            if (pstDevRes->u8IrInfo & MI_VIF_IR_VALID_MASK)
            {
                if (pstDevRes->u8IrInfo >> 4 == MI_VIF_IR_DROP)
                {
                    pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u32IrFlag = 0;
                    eDequeueOutputTaskStatus                                      = E_MI_SYS_TASK_DROP;
                    goto EXIT;
                }
                CamOsSpinLockIrqSave(&pstDevRes->stSpinlock);
                pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u32IrFlag = MI_VIF_IR_INVALID | (pstDevRes->u8IrInfo >> 5);
                CamOsSpinUnlockIrqRestore(&pstDevRes->stSpinlock);
                MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW, 1650, " dev %d PWM irflag:%d! task:%p @:%llu \n", pstDevRes->u8DevId,
                               pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->u32IrFlag, pstOutputTask, CamOsGetTimeInMs());
            }
        }
    }

    MI_VIF_NOW_US(u64VifEndTime);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_LATENCY, 1658, "vif dev%d, dequeue time %llu, phyaddr %llu\n", pstDevRes->u8DevId, u64VifEndTime,
                   pstOutputTask->pastOutputPortBufInfo[0] ? pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.phyAddr[0] : 0);

EXIT:
    MI_VIF_PASS_UnLock(pstDevRes);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_FLOW | MI_VIF_DBG_AOV, 1664, "flow dev %d, ret %d \n", pstDevRes->u8DevId, eDequeueOutputTaskStatus);

    return eDequeueOutputTaskStatus;
}

MI_S32 MI_VIF_PASS_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_BUG_ON(1677, !pstPortBindCaps);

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
    MI_U8                  devId      = pstChnCurOutputPort->u8DevId;
    MI_U8                  portId     = pstChnCurOutputPort->u8PortId;
    MI_VIF_IMPL_DevRes_t  *pstDevRes  = MI_VIF_DEV_RES(devId);
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[portId];
    MI_U16                 u16InitAtom;

    DBG_ENTER(1720, "output(%d,%d,%d,%d,%d), input(%d,%d,%d,%d, %d), bindtype %d \n", pstChnCurOutputPort->eModId, pstChnCurOutputPort->u8DevId,
              pstChnCurOutputPort->u16ChnId, pstChnCurOutputPort->u8PassId, pstChnCurOutputPort->u8PortId, pstChnPeerInputPort->eModId,
              pstChnPeerInputPort->u8DevId, pstChnPeerInputPort->u16ChnId, pstChnPeerInputPort->u8PassId, pstChnPeerInputPort->u8PortId,
              pstBindSetting->u16BindMode);

    MI_VIF_IMPL_LockDev(pstDevRes);
    if (pstChnCurOutputPort->u8PortId == 0 && pstBindSetting->u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        u16InitAtom             = pstPortRes->u16InitAtom;
        pstPortRes->u16InitAtom = 0;
        if (MI_VIF_CHECK_RealtimeBindCheck(pstDevRes, pstChnPeerInputPort->eModId) != MI_SUCCESS)
        {
            pstPortRes->u16InitAtom = u16InitAtom;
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
    MI_VIF_DEV             devId        = pstChnCurOutputPort->u8DevId;
    MI_VIF_PORT            portId       = pstChnCurOutputPort->u8PortId;
    MI_VIF_IMPL_DevRes_t  *pstDevRes    = MI_VIF_DEV_RES(devId);
    MI_VIF_IMPL_PortRes_t *pstPortRes   = &pstDevRes->stPortRes[portId];
    MI_VIF_IMPL_ModRes_t  *pstModuleRes = gp_stVifModRes;

    DBG_ENTER(1760, "output(%d,%d,%d,%d,%d), input(%d,%d,%d,%d, %d), unbind\n", pstChnCurOutputPort->eModId, pstChnCurOutputPort->u8DevId,
              pstChnCurOutputPort->u16ChnId, pstChnCurOutputPort->u8PassId, pstChnCurOutputPort->u8PortId, pstChnPeerInputPort->eModId,
              pstChnPeerInputPort->u8DevId, pstChnPeerInputPort->u16ChnId, pstChnPeerInputPort->u8PassId, pstChnPeerInputPort->u8PortId);

    MI_VIF_IMPL_LockDev(pstDevRes);
    if (pstPortRes->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME && pstPortRes->stBindModeInfo.eModId == E_MI_MODULE_ID_ISP)
    {
        if (pstPortRes->bEnable && MI_VIF_DRVCFG_StreamOnOff(devId, FALSE, TRUE) != MI_SUCCESS)
        {
            DBG_INFO(1772, "VIF %u Realtime ISP Mask Fail!", devId);
        }
        if (CamOsAtomicRead(&pstModuleRes->u32RealtimeBindCnt) > 0)
        {
            CamOsAtomicDecReturn(&pstModuleRes->u32RealtimeBindCnt);
            if (CamOsAtomicRead(&pstModuleRes->u32RealtimeBindCnt) == 0)
            {
                CamOsAtomicSet(&pstModuleRes->u32RealtimeTaskCnt, 0);
            }
        }
        pstModuleRes->u32DevMultiMask &= ~(1 << devId);
    }

    if (pstPortRes->bEnable && pstPortRes->stBindSetting.u16BindMode == E_MI_SYS_BIND_TYPE_REALTIME && pstPortRes->stBindModeInfo.eModId == E_MI_MODULE_ID_SCL)
    {
        DBG_INFO(1789, "MI_VIF_PASS_OnUnBindOutputPort\n");
        if (MI_VIF_DRVCFG_StreamOnOff(devId, FALSE, TRUE) != MI_SUCCESS)
        {
            DBG_ERR(1792, "VIF %u Realtime ISP Mask Fail!", devId);
        }
    }

    CamOsMemset(&pstPortRes->stBindModeInfo, 0, sizeof(mi_sys_BindChnPort_t));
    CamOsMemset(&pstPortRes->stBindSetting, 0, sizeof(mi_sys_BindSetting_t));
    pstPortRes->bFrc                      = FALSE;
    pstPortRes->stBindModeInfo.eModId     = E_MI_MODULE_ID_MAX;
    pstPortRes->stBindSetting.u16BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    MI_VIF_IMPL_UnLockDev(pstDevRes);

    return MI_SUCCESS;
}

MI_U32 MI_VIF_PASS_OnPmSuspendNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    MI_VIF_IMPL_DevRes_t    *pstDevRes    = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    MI_VIF_IMPL_DrvChnRes_t *pstDrvChnRes = NULL;
    MI_U32                   u32Ret       = MI_SUCCESS;
    MI_U64                   u64EnterTime, u64ExitTime;
    MI_VIF_PORT              portId = 0;

    MI_VIF_CHECK_POINTER(1815, pUsrData);

    pstDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[pstDevRes->u32MainChnId];
    MI_VIF_NOW_US(u64EnterTime);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_STR, 1822, "flow dev %d EnterTime %llu\n", pstDevRes->u8DevId, u64EnterTime);

    for (portId = 0; portId < MI_VIF_PORT_NUM_MAX; portId++)
    {
        MI_VIF_IMPL_PortRes_t *pstPortRes = &MI_VIF_DEV_RES(pstDevRes->u8DevId)->stPortRes[portId];

        if (pstPortRes->bEnable && CamOsAtomicRead(&pstPortRes->stAtomTask))
        {
            g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstDevRes->hMiDev, 0, 0, FALSE);
        }
    }

    MI_VIF_IMPL_LockDev(pstDevRes);
    u32Ret = MI_VIF_DRVCFG_PreSuspend(pstDevRes->u8DevId);
    if (u32Ret != MI_SUCCESS)
    {
        DBG_ERR(1840, "Dev %d,PreSuspend fail\n", pstDevRes->u8DevId);
        goto EXIT;
    }

    if (pstDevRes->pstHwTimer)
    {
        MI_VIF_IMPL_HwTimerHandler(pstDevRes);
        MI_VIF_IMPL_DisableHwTimer(pstDevRes->u8DevId);
    }

EXIT:
    MI_VIF_IMPL_UnLockDev(pstDevRes);
    MI_VIF_NOW_US(u64ExitTime);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_STR, 1855, "flow dev %d ExitTime %llu, CostTime %llu, ret %d\n", pstDevRes->u8DevId, u64ExitTime,
                   u64ExitTime > u64EnterTime ? u64ExitTime - u64EnterTime : u64EnterTime - u64ExitTime, u32Ret);

    return u32Ret;
}

MI_S32 MI_VIF_PASS_OnSuspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    MI_VIF_IMPL_DevRes_t    *pstDevRes = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    MI_S32                   s32Ret    = MI_SUCCESS;
    MI_U32                   u32PortId = 0;
    MI_U64                   u64EnterTime, u64ExitTime;
    MI_VIF_IMPL_DrvChnRes_t *pstDrvChnRes = NULL;

    MI_VIF_CHECK_POINTER(1869, pUsrData);

    pstDrvChnRes = &gp_stVifModRes->stDrvRes.stDrvChnRes[pstDevRes->u32MainChnId];
    MI_VIF_NOW_US(u64EnterTime);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_STR, 1878, "flow dev %d EnterTime %llu\n", pstDevRes->u8DevId, u64EnterTime);

    MI_VIF_IMPL_LockDev(pstDevRes);
    for (u32PortId = 0; u32PortId < MI_VIF_PORT_NUM_MAX; u32PortId++)
    {
        MI_VIF_IMPL_PortRes_t *pstPortRes = &MI_VIF_DEV_RES(pstDevRes->u8DevId)->stPortRes[u32PortId];

        if (pstPortRes->bEnable == TRUE)
        {
            if (CamOsAtomicRead(&pstPortRes->stAtomTask))
            {
                DBG_WRN(1890, "Dev %d port %d atom %d\n", pstDevRes->u8DevId, u32PortId, CamOsAtomicRead(&pstPortRes->stAtomTask));
            }
            pstDevRes->u32DualSnrStatus = MI_VIF_SNR_STATUS_IDLE;
        }
        pstPortRes->bFrc = FALSE;
    }

    s32Ret = MI_VIF_DRVCFG_Suspend(pstDevRes->u8DevId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1901, "Dev %d,Suspend fail\n", pstDevRes->u8DevId);
        goto EXIT;
    }

    pstDrvChnRes->u32NeedNewTaskNum = pstDrvChnRes->u32FramestartNum;
    pstDrvChnRes->u32NeedDeqTaskNum = pstDrvChnRes->u32FramestartNum;
    pstDevRes->u32AsyncLastIsrNum   = pstDrvChnRes->u32FramestartNum;

EXIT:
    MI_VIF_IMPL_UnLockDev(pstDevRes);
    MI_VIF_NOW_US(u64ExitTime);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_STR, 1914, "flow dev %d ExitTime %llu, CostTime %llu, ret %d, new %d\n", pstDevRes->u8DevId, u64ExitTime,
                   u64ExitTime > u64EnterTime ? u64ExitTime - u64EnterTime : u64EnterTime - u64ExitTime, s32Ret, pstDrvChnRes->u32NeedNewTaskNum);

    return s32Ret;
}

MI_U32 MI_VIF_PASS_OnPmResumeNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 MI_VIF_PASS_OnResume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    MI_VIF_IMPL_DevRes_t    *pstDevRes    = (MI_VIF_IMPL_DevRes_t *)pUsrData;
    MI_VIF_IMPL_DrvChnRes_t *pstDrvChnRes = NULL;
    MI_S32                   s32Ret       = MI_SUCCESS;
    MI_U64                   u64EnterTime, u64ExitTime;
    MI_VIF_IMPL_ModRes_t    *pstModuleRes = gp_stVifModRes;

    MI_VIF_CHECK_POINTER(1938, pUsrData);

    pstDrvChnRes = &pstModuleRes->stDrvRes.stDrvChnRes[pstDevRes->u32MainChnId];
    MI_VIF_NOW_US(u64EnterTime);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_STR, 1948, "flow dev %d EnterTime %llu\n", pstDevRes->u8DevId, u64EnterTime);

    MI_VIF_IMPL_LockDev(pstDevRes);
    s32Ret = MI_VIF_DRVCFG_Resume(pstDevRes->u8DevId);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1955, "Dev %d,Resume fail\n", pstDevRes->u8DevId);
        goto EXIT;
    }

    MI_VIF_IMPL_SleepModeParamUpdate(pstDevRes);
    if (pstDevRes->bEnable == TRUE)
    {
        pstDrvChnRes->u32NeedNewTaskNum++;
        pstDevRes->u32SleepModeEnqCnt = 0;
        pstDevRes->u32SleepModeDeqCnt = 0;
        if (CamOsAtomicRead(&pstModuleRes->u32RealtimeBindCnt) == MI_VIF_DUAL_BIND_CNT && pstDevRes->u8DevId == MI_VIF_DUAL_SLAVE_DEV)
        {
            pstDrvChnRes->u32NeedNewTaskNum--;
        }
        pstDevRes->u32DualSnrStatus = MI_VIF_SNR_STATUS_IDLE;
        g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstDevRes->hMiDev, 0, 0, FALSE);
    }

EXIT:
    MI_VIF_IMPL_UnLockDev(pstDevRes);
    MI_VIF_NOW_US(u64ExitTime);
    MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_STR, 1982, "flow dev %d ExitTime %llu, CostTime %llu, ret %d, new %d\n", pstDevRes->u8DevId, u64ExitTime,
                   u64ExitTime > u64EnterTime ? u64ExitTime - u64EnterTime : u64EnterTime - u64ExitTime, s32Ret, pstDrvChnRes->u32NeedNewTaskNum);

    return s32Ret;
}
