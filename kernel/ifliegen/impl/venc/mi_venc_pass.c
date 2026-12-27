#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_print.h"
#include "mhal_cmdq.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_internal.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_datatype_internal.h"
#include "mi_rgn_internal.h"
#include "mi_venc_internal.h"
#include "mi_venc_datatype.h"
#include "mi_venc_impl.h"
#include "mi_venc_core.h"
#include "mi_venc_debug.h"
#include "mi_venc_drvcfg.h"
#include "mi_venc_rgn.h"
#include "mi_venc_modparam.h"
#include "venc_macros.h"

#define MI_VENC_ALIGN_UP(value, align) (((value) + (align) - 1) / (align) * (align))

#define MI_VENC_MAX(a, b) ((a) > (b) ? (a) : (b))

#define MI_VENC_RESET_TRY_CNT       10
#define MI_VENC_MAX_CHN_NUM         64
#define MI_VENC_H26X_TIMEOUT_MS     2100
#define MI_VENC_JPEG_TIMEOUT_MS     800
#define MI_VENC_JPEG_RESET_DELAY_MS 5000
#define MI_VENC_DEFAULT_GRADIENT    0x40000
#define MI_VENC_MONITOR_TIMEOUT     60
#define MI_VENC_SIDEBAND_HANDSHAKE  0x5000000000000001ULL
#define MI_VENC_RESET_RETRY_WAIT_MS 500

#define MI_VENC_EXCEPTION_TASK_CNT 1

static MI_S32 _MI_VENC_PASS_CheckParam(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_U32 u32ChnId, void *pstCheckNull,
                                       MI_VENC_CORE_DevRes_t *pstDevRes)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes;

    if (!pstDevRes || !pstCheckNull)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    if (u32ChnId >= MI_VENC_MAX_CHN_NUM)
    {
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId, u32ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        return MI_ERR_VENC_CHN_NOT_STARTED;
    }
    if (pstChnRes->pstDevRes != pstDevRes)
    {
        return MI_ERR_VENC_UNDEFINED;
    }
    if (!pstChnRes->pstDevRes->pstHalDevCb)
    {
        return MI_ERR_VENC_NOTREADY;
    }
    if ((pstChnRes->pstDevRes->stDevPassRes.bRejectCmdq != 0) != (pstMHALCMDQ == NULL))
    {
        return MI_ERR_VENC_NOT_PERM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_PASS_CheckInputTaskParam(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                void *pstCheckNull, MI_VENC_CORE_DevRes_t *pstDevRes)
{
    if (!pstInputTask)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    return _MI_VENC_PASS_CheckParam(pstMHALCMDQ, pstInputTask->u16ChnId, pstCheckNull, pstDevRes);
}

static MI_S32 _MI_VENC_PASS_CheckOutputTaskParam(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                 void *pstCheckNull, MI_VENC_CORE_DevRes_t *pstDevRes)
{
    if (!pstOutputTask)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    return _MI_VENC_PASS_CheckParam(pstMHALCMDQ, pstOutputTask->u16ChnId, pstCheckNull, pstDevRes);
}

static MI_S32 _MI_VENC_PASS_CheckTaskInfoParam(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_VENC_CORE_TaskInfo_t *pstTaskInfo,
                                               void *pstCheckNull, MI_VENC_CORE_DevRes_t *pstDevRes)
{
    if (!pstTaskInfo)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    return _MI_VENC_PASS_CheckParam(pstMHALCMDQ, pstTaskInfo->stNextFreeSpace.u16ChnId, pstCheckNull, pstDevRes);
}

mi_sys_TaskPrepareRes_e MI_VENC_PASS_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                           mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    mi_sys_TaskPrepareRes_e eTaskPrepareRes = E_MI_SYS_TASK_PREPARE_DROP;
    MI_U32                  u32ChnId;
    MI_VENC_CORE_DevRes_t * pstDevRes = (MI_VENC_CORE_DevRes_t *)pUsrData;
    MI_VENC_CORE_ChnRes_t * pstChnRes;
    MI_U32                  u32PicWidth;
    MI_U32                  u32PicHeight;
    MI_S32                  s32DevTaskCnt;
    MI_S32                  s32ChnTaskCnt;
    MI_BOOL                 bNeedFlush = TRUE;
    MI_S32                  s32Ret;

    s32Ret = _MI_VENC_PASS_CheckInputTaskParam(pstMHALCMDQ, pstInputTask, pstBufConfig, pstDevRes);
    if (s32Ret)
    {
        DBG_ERR(125, "Invalid InputParam 0x%x\n", s32Ret);
        return E_MI_SYS_TASK_PREPARE_DROP;
    }
    u32ChnId  = pstInputTask->u16ChnId;
    pstChnRes = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId, u32ChnId);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_IN);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_DEQUEUE_TO_PREPARE);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_PREPARE_TO_DEQUEUE);
    MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_PREPARE_TO_PREPARE);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_PREPARE);

    MI_VENC_DEV_LOCK(pstDevRes);
    CamOsMutexLock(&pstChnRes->stMutexLock);
    if (pstChnRes->bStart != TRUE || pstChnRes->bBind != TRUE)
    {
        DBG_WRN(143, "dev%u chn%u stop\n", pstDevRes->u32DevId, u32ChnId);
        pstChnRes->u32DropForUserFlow++;
        pstChnRes->u8ProcDropInputPos = 1;
        bNeedFlush                    = FALSE;
        goto RETURN_DROP_TASK;
    }
    if ((pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING || pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        && !pstChnRes->pstPrevChnRes)
    {
        u8 u8GlobalMhalDrop = FALSE;

        if (mi_venc_impl_IsH26xDevice(pstDevRes->u32DevId) && pstChnRes->bSeqIdxDropEnable)
        {
            u32 u32GlobalSeqNumber = pstInputTask->pastInputPortBufInfo[0]->u32GlobalSequenceNumber;

            if ((u32GlobalSeqNumber || pstChnRes->u16MhalRingLastEncEntryGlobalSeqIdxFromScl > 0x3F00)
                && MI_VENC_CORE_CompareData(u32GlobalSeqNumber & 0x3FFF, pstChnRes->u16MhalRingLastEncEntryGlobalSeqIdxFromScl, 14) <= 0)
            {
                u8GlobalMhalDrop             = TRUE;
                pstChnRes->bSeqIdxDropEnable = FALSE;
            }
        }
        MI_VENC_INFO(180, "ms[%lld] dev%u chn%u drop_cnt:%u, drop_frame_idx: %x\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, u32ChnId,
                     pstChnRes->u32MhalDropCnt, pstChnRes->u16MhalRingLastEncEntryGlobalSeqIdxFromScl);
        if (pstChnRes->u32MhalDropCnt || u8GlobalMhalDrop)
        {
            pstChnRes->u32DropForOflow++;
            if (pstChnRes->u32MhalDropCnt)
            {
                pstChnRes->u32MhalDropCnt--;
            }
            pstChnRes->u8ProcDropInputPos = 2;
            bNeedFlush                    = FALSE;
            goto RETURN_DROP_TASK;
        }
    }
    s32DevTaskCnt = CamOsAtomicRead(&pstDevRes->stAtomTaskCnt);
    s32ChnTaskCnt = CamOsAtomicRead(&pstChnRes->stAtomTaskCnt);
    if (s32DevTaskCnt < 0 || s32ChnTaskCnt < 0 || s32DevTaskCnt < s32ChnTaskCnt)
    {
        pstChnRes->u32ExceptionFlag |= MI_VENC_EXCEPTION_TASK_CNT;
        goto RETURN_DROP_TASK;
    }
    if (pstDevRes->u8MaxTaskCnt == s32DevTaskCnt || pstChnRes->u8MaxTaskCnt == s32ChnTaskCnt
        || pstDevRes->u8MaxTaskCnt < s32DevTaskCnt + pstChnRes->u8BindChnCnt
        || (MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId) && !pstDevRes->pstCmdq && s32DevTaskCnt))
    {
        MI_VENC_INFO(211, "ms[%lld] dev%u chn%u s32ChnTaskCnt:%u s32DevTaskCnt:%u\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId,
                     u32ChnId, s32ChnTaskCnt, s32DevTaskCnt);
        if ((pstChnRes->pstPrevChnRes || MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId))
            && pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            pstChnRes->u32DropForTaskInfo++;
            pstChnRes->u8ProcDropInputPos = 6;
            goto RETURN_DROP_TASK;
        }
        pstChnRes->u8ProcRewindPos = 1;
        goto RETURN_RETRY_TASK;
    }
    pstDevRes->pstCmdq = pstMHALCMDQ;
    if (!pstChnRes->u32ReceiveFrameCnt && pstChnRes->bUseReceiveFrameCnt)
    {
        pstChnRes->u32DropForUserFlow++;
        pstChnRes->u8ProcDropInputPos = 3;
        goto RETURN_DROP_TASK;
    }
    s32Ret = MI_VENC_CORE_TransSysInputTaskToCommonBufferInfo(pstDevRes->u32DevId, u32ChnId, pstInputTask, &pstChnRes->stInputBufInfo);
    if (s32Ret)
    {
        DBG_ERR(244, "dev%u chn%u trans bufinfo err:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
        pstChnRes->u32DropForTaskInfo++;
        pstChnRes->u8ProcDropInputPos = 4;
        goto RETURN_DROP_TASK;
    }
    if ((pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING && pstChnRes->stInputBufInfo.ePhylayoutType != RINGBUF_FRAME_DATA)
        || (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME && pstChnRes->stInputBufInfo.ePhylayoutType != REALTIME_FRAME_DATA)
        || (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE && pstChnRes->stInputBufInfo.ePhylayoutType != NORMAL_FRAME_DATA)
        || (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC && pstChnRes->stInputBufInfo.ePhylayoutType != AUTOSYNC_FRAME_DATA))
    {
        DBG_WRN(259, "dev%u chn%u bind type: %u and taskinfo type: %u not match, drop frame.\n", pstDevRes->u32DevId, u32ChnId,
                pstChnRes->eBindType, pstChnRes->stInputBufInfo.ePhylayoutType);
        pstChnRes->u32DropForTaskInfo++;
        pstChnRes->u8ProcDropInputPos = 32;
        goto RETURN_DROP_TASK;
    }
    if (pstChnRes->stInputBufInfo.ePhylayoutType != RINGBUF_FRAME_DATA && pstChnRes->stInputBufInfo.ePhylayoutType != REALTIME_FRAME_DATA
        && pstChnRes->pstPrevChnRes)
    {
        MI_VENC_INFO(269, "ms[%lld] dev%u chn%u layout%u drop frame\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, pstChnRes->u32ChnId,
                     pstChnRes->stInputBufInfo.ePhylayoutType);
        pstChnRes->u32DropForTaskInfo++;
        pstChnRes->u8ProcDropInputPos = 26;
        goto RETURN_DROP_TASK;
    }
    if (pstChnRes->eInputFormat != pstChnRes->stInputBufInfo.ePixelFormat)
    {
        if (!mi_venc_impl_IsH26xDevice(pstDevRes->u32DevId))
        {
            pstChnRes->eInputFormat = pstChnRes->stInputBufInfo.ePixelFormat;
            MI_VENC_CORE_SetInputPortBufExtConf(pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->eBindType);
            pstChnRes->u32SetParam |= MI_VENC_PARAM_STREAM | MI_VENC_PARAM_RESOLUTION;
            if (pstChnRes->stUserDynamicParam.stUserCrop.bEnable)
            {
                pstChnRes->u32SetParam |= MI_VENC_PARAM_CROP;
            }
        }
        else
        {
            DBG_ERR(291, "dev%u chn%u yuv format(%d) not support\n", pstDevRes->u32DevId, pstChnRes->u32ChnId,
                    pstChnRes->stInputBufInfo.ePixelFormat);
            pstChnRes->u32DropForTaskInfo++;
            pstChnRes->u8ProcDropInputPos = 27;
            goto RETURN_DROP_TASK;
        }
    }
    if (MI_VENC_DEBUG_IsDropInputTask(pstDevRes->u32DevId, pstChnRes->u32ChnId) || pstChnRes->stInputBufInfo.bDrop)
    {
        MI_VENC_INFO(316, "ms[%lld] dev%u chn%u drop\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, u32ChnId);
        pstChnRes->u32DropForDebug++;
        pstChnRes->u8ProcDropInputPos = 5;
        goto RETURN_DROP_TASK;
    }
    if (pstDevRes->bSmallReset == TRUE || pstDevRes->bBigReset == TRUE || pstDevRes->bCmdqReset == TRUE)
    {
        pstChnRes->u32DropForDrvFlow++;
        pstChnRes->u8ProcDropInputPos = 7;
        goto RETURN_DROP_TASK;
    }
    if (pstDevRes->bRingOverflowForSubStream || pstDevRes->bSmallResetForSubStream || pstDevRes->bBigResetForSubStream)
    {
        if (pstChnRes->pstPrevChnRes)
        {
            MI_VENC_INFO(333, "ms[%lld] dev%u chn%u drop ring%d srst%d brst%d\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, u32ChnId,
                         pstDevRes->bRingOverflowForSubStream, pstDevRes->bSmallResetForSubStream, pstDevRes->bBigResetForSubStream);
            pstChnRes->u32DropForDrvFlow++;
            pstChnRes->u8ProcDropInputPos = 8;
            goto RETURN_DROP_TASK;
        }
        pstDevRes->bRingOverflowForSubStream = FALSE;
        pstDevRes->bSmallResetForSubStream   = FALSE;
        pstDevRes->bBigResetForSubStream     = FALSE;
        MI_VENC_INFO(346, "ms[%lld] dev%u chn%u\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, u32ChnId);
    }
    if (pstChnRes->stInputBufInfo.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
        && pstChnRes->stInputBufInfo.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21
        && pstChnRes->stInputBufInfo.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
    {
        DBG_ERR(355, "dev%u chn%u don't support pix type %d, please check!!!\n", pstDevRes->u32DevId, u32ChnId,
                pstChnRes->stInputBufInfo.ePixelFormat);
        pstChnRes->u32DropForTaskInfo++;
        pstChnRes->u8ProcDropInputPos = 11;
        goto RETURN_DROP_TASK;
    }
    if (mi_venc_impl_IsH26xDevice(pstDevRes->u32DevId) && pstChnRes->stInputBufInfo.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        DBG_ERR(365, "dev%u chn%u don't support pix type %d, please check!!!\n", pstDevRes->u32DevId, u32ChnId,
                pstChnRes->stInputBufInfo.ePixelFormat);
        pstChnRes->u32DropForTaskInfo++;
        pstChnRes->u8ProcDropInputPos = 12;
        goto RETURN_DROP_TASK;
    }

    if (pstChnRes->stInputBufInfo.stContentCropWindow.u16Width && pstChnRes->stInputBufInfo.stContentCropWindow.u16Height)
    {
        u32PicWidth  = pstChnRes->stInputBufInfo.stContentCropWindow.u16Width;
        u32PicHeight = pstChnRes->stInputBufInfo.stContentCropWindow.u16Height;
    }
    else
    {
        u32PicWidth  = pstChnRes->stInputBufInfo.u16Width;
        u32PicHeight = pstChnRes->stInputBufInfo.u16Height;
    }
    if (pstChnRes->stInputBufInfo.ePhylayoutType == RINGBUF_FRAME_DATA && MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId))
    {
        u32PicHeight = pstChnRes->stInputBufInfo.u16RingBufRealTotalHeight;
    }
    if (pstChnRes->stCtx.u32YuvContentW != u32PicWidth || pstChnRes->stCtx.u32YuvContentH != u32PicHeight)
    {
        if (pstChnRes->pstNextChnRes && pstChnRes->pstNextChnRes->eBindType != E_MI_SYS_BIND_TYPE_REALTIME)
        {
            MI_U32 u32NextChnWidth = pstChnRes->pstNextChnRes->stUserDynamicParam.u32SourceW, u32NextChnHeight = pstChnRes->pstNextChnRes->stUserDynamicParam.u32SourceH;

            if (u32PicWidth < u32NextChnWidth || u32PicHeight < u32NextChnHeight)
            {
                DBG_WRN(406, "ring bind main stream chn%u %ux%u is smaller than next chn%u %ux%u\n", pstChnRes->u32ChnId, u32PicWidth,
                        u32PicHeight, pstChnRes->pstNextChnRes->u32ChnId, u32NextChnWidth, u32NextChnHeight);
                pstChnRes->u32DropForUserFlow++;
                pstChnRes->u8ProcDropInputPos = 14;
                goto RETURN_DROP_TASK;
            }
        }
        if (pstChnRes->stInputBufInfo.ePhylayoutType == RINGBUF_FRAME_DATA)
        {
            MI_U32 u32RingStride = pstChnRes->stInputBufInfo.u32Stride[0], u32RingYSize = pstChnRes->stInputBufInfo.u32YBufSize, u32PicYSize = 0;

            if (pstChnRes->stInputBufInfo.eBufType == E_MI_SYS_BUFDATA_FBC)
            {
                u32PicYSize = ((u32PicWidth + 127) & ~127) * ((u32PicHeight + 7) & ~7);
            }
            else if (pstChnRes->stInputBufInfo.eBufType == E_MI_SYS_BUFDATA_FRAME)
            {
                u32PicYSize = MI_VENC_ALIGN_UP(u32PicWidth, pstChnRes->u8AlignBufW) * MI_VENC_ALIGN_UP(u32PicHeight, pstChnRes->u8AlignBufH);
            }
            u32PicYSize /= 4;
            if (u32RingStride < u32PicWidth || u32RingYSize < u32PicYSize)
            {
                DBG_ERR(436, "dev%u chn%u input %ux%u over than ring buff size\n", pstDevRes->u32DevId, pstChnRes->u32ChnId, u32PicWidth,
                        u32PicHeight);
                pstChnRes->u32DropForUserFlow++;
                pstChnRes->u8ProcDropInputPos = 15;
                goto RETURN_DROP_TASK;
            }
        }
        s32Ret = MI_VENC_CORE_CheckResolution(pstDevRes->u32DevId, pstChnRes->u32ChnId, u32PicWidth, u32PicHeight);
        if (s32Ret)
        {
            pstChnRes->u32DropForDrvFlow++;
            pstChnRes->u8ProcDropInputPos = 16;
            goto RETURN_DROP_TASK;
        }
        MI_VENC_CORE_ClearAttrIfResChange(pstDevRes->u32DevId, pstChnRes->u32ChnId, TRUE);
        MI_VENC_KMSG(453, "ms[%lld] dev%u chn%u auto change resolution from [%dx%d] to [%dx%d]. source[%dx%d]\n", MI_VENC_BOOT_TIME_MS(),
                     pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->stCtx.u32YuvContentW, pstChnRes->stCtx.u32YuvContentH,
                     u32PicWidth, u32PicHeight, pstChnRes->stUserDynamicParam.u32SourceW, pstChnRes->stUserDynamicParam.u32SourceH);
        pstChnRes->stCtx.u32YuvContentW = u32PicWidth;
        pstChnRes->stCtx.u32YuvContentH = u32PicHeight;
        *pstChnRes->stCtx.pu32W         = u32PicWidth;
        *pstChnRes->stCtx.pu32H         = u32PicHeight;
        pstChnRes->stCtx.u32EncW        = u32PicWidth;
        pstChnRes->stCtx.u32EncH        = u32PicHeight;
        pstChnRes->u32SetParam |= MI_VENC_PARAM_STREAM | MI_VENC_PARAM_RESOLUTION;
        if (pstChnRes->stUserDynamicParam.bSetRes == TRUE && pstChnRes->stUserDynamicParam.u32SourceW == u32PicWidth
            && pstChnRes->stUserDynamicParam.u32SourceH == u32PicHeight)
        {
            pstChnRes->u32SetParam |= MI_VENC_PARAM_CROP | MI_VENC_PARAM_INTRA_REFRESH | MI_VENC_PARAM_SPLIT;
            CamOsMemcpy(&pstChnRes->stRoiAresCfg, &pstChnRes->stUserDynamicParam.stUserRoi, sizeof(pstChnRes->stRoiAresCfg));
            pstChnRes->u8BufReset = TRUE;
            if (pstChnRes->stUserDynamicParam.stUserCrop.bEnable)
            {
                pstChnRes->stCtx.u32EncW = pstChnRes->stUserDynamicParam.stUserCrop.stRect.u32Width;
                pstChnRes->stCtx.u32EncH = pstChnRes->stUserDynamicParam.stUserCrop.stRect.u32Height;
            }
        }
    }

    pstInputTask->u16MaxValidInputPortNum = 1;
    if ((pstChnRes->pstNextChnRes && pstChnRes->pstNextChnRes->bStart) || pstChnRes->bOutPortEn)
    {
        MI_U16 u16Width;
        MI_U16 u16Height;

        pstBufConfig->bNeedAllocOutputBuf[0]                                  = TRUE;
        pstBufConfig->astOutputPortPerfBufConfig[0].eBufType                  = E_MI_SYS_BUFDATA_FRAME;
        pstBufConfig->astOutputPortPerfBufConfig[0].u64TargetPts              = pstChnRes->stInputBufInfo.u64Pts;
        pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
        pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFormat        = pstChnRes->stInputBufInfo.ePixelFormat;
        if (pstChnRes->pstNextChnRes && pstChnRes->pstNextChnRes->bStart)
        {
            u16Width  = pstChnRes->pstNextChnRes->stUserDynamicParam.u32SourceW;
            u16Height = pstChnRes->pstNextChnRes->stUserDynamicParam.u32SourceH;
        }
        else
        {
            u16Width  = pstChnRes->stOutPortParam.u32Width;
            u16Height = pstChnRes->stOutPortParam.u32Height;
        }
        pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Width  = u16Width;
        pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Height = u16Height;
    }
    else
    {
        pstBufConfig->bNeedAllocOutputBuf[0] = FALSE;
    }
    pstBufConfig->bNeedAllocOutputBuf[1] = FALSE;
    eTaskPrepareRes                      = E_MI_SYS_TASK_PREPARE_SUCCESS;

RETURN_NORMAL:
    CamOsMutexUnlock(&pstChnRes->stMutexLock);
    MI_VENC_DEV_UNLOCK(pstDevRes);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_PREPARE);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_PREPARE_TO_ENQUEUE);
    MI_VENC_INFO(537, "ms[%lld] dev%u chn%u eTaskStatus:%u\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, pstChnRes->u32ChnId,
                 eTaskPrepareRes);
    return eTaskPrepareRes;

RETURN_DROP_TASK:
    pstChnRes->u32BindFrameCnt++;
    if (mi_venc_impl_IsH26xDevice(pstDevRes->u32DevId)
        && (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING || pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        && !pstChnRes->pstPrevChnRes && bNeedFlush == TRUE && pstDevRes->stExtraCaps.bBlockSclSupport
        && (pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg == MI_VENC_SIDEBAND_HANDSHAKE || pstChnRes->u8LastFrameHskMode)
        && !pstChnRes->bFlushCmd)
    {
        pstChnRes->bFlushCmd                 = TRUE;
        pstBufConfig->bNeedAllocOutputBuf[0] = FALSE;
        eTaskPrepareRes                      = E_MI_SYS_TASK_PREPARE_SUCCESS;
    }
    else
    {
        pstChnRes->u32InDropCnt++;
        eTaskPrepareRes = E_MI_SYS_TASK_PREPARE_DROP;
    }
    MI_VENC_UTIL_RecSw(&pstChnRes->stFps1s, 1, 0);
    MI_VENC_UTIL_RecSw(&pstChnRes->stFps10s, 1, 0);
    MI_VENC_UTIL_RecSw(&pstChnRes->stFpsGop, 1, 0);
    goto RETURN_NORMAL;

RETURN_RETRY_TASK:
    pstChnRes->u32InBlockCnt++;
    eTaskPrepareRes = E_MI_SYS_TASK_PREPARE_BUSY;
    goto RETURN_NORMAL;
}

mi_sys_TaskPrepareRes_e MI_VENC_PASS_OnPrepareOutputTaskMetaInfo(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                                 mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    mi_sys_TaskPrepareRes_e  eTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
    MI_S32                   s32Ret;
    MI_U32                   u32ChnId;
    MI_VENC_CORE_DevRes_t *  pstDevRes = (MI_VENC_CORE_DevRes_t *)pUsrData;
    MI_VENC_CORE_ChnRes_t *  pstChnRes;
    MI_VENC_IMPL_InOutBuf_t *pstEncBufs      = NULL;
    MI_SYS_BufInfo_t *       pstOutBufForYuv = NULL;
    MI_U16                   u16FrmIdx;
    MI_VENC_CORE_TaskInfo_t *pstTaskInfo = NULL;
    MI_U32                   u32YBufferSize;
    MI_U32                   u32UVBufferSize;
    MI_U32                   u32RingBufUnreadCount = 0;
    MI_U32                   u32RingBufTotalCount  = 0;

    s32Ret = _MI_VENC_PASS_CheckInputTaskParam(pstMHALCMDQ, pstInputTask, pstDevRes, pstDevRes);
    if (s32Ret)
    {
        DBG_ERR(597, "Invalid InputParam 0x%x\n", s32Ret);
        return E_MI_SYS_TASK_DROP;
    }
    u32ChnId  = pstInputTask->u16ChnId;
    pstChnRes = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId, u32ChnId);
    MI_VENC_DEV_LOCK(pstDevRes);
    CamOsMutexLock(&pstChnRes->stMutexLock);
    if (pstChnRes->bStart != TRUE || pstChnRes->bBind != TRUE)
    {
        MI_VENC_INFO(611, "ms[%lld] dev%u chn%u bStart[%u] bBind[%u]\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, u32ChnId,
                     pstChnRes->bStart, pstChnRes->bBind);
        pstChnRes->u32DropForUserFlow++;
        pstChnRes->u8ProcDropInputPos = 18;
        goto RETURN_DROP_TASK;
    }
    if (pstDevRes->bStopEnqueue)
    {
        DBG_WRN(621, "dev%u chn%u Enqueue drop for suspend\n", pstDevRes->u32DevId, u32ChnId);
        pstChnRes->u8ProcDropInputPos = 31;
        goto RETURN_DROP_TASK;
    }
    if (pstDevRes->bSmallReset == TRUE || pstDevRes->bBigReset == TRUE || pstDevRes->bCmdqReset == TRUE)
    {
        pstChnRes->u32DropForDrvFlow++;
        pstChnRes->u8ProcDropInputPos = 21;
        goto RETURN_DROP_TASK;
    }
    pstTaskInfo                     = MI_VENC_CORE_GetFreeTaskInfo(pstDevRes->u32DevId, pstChnRes->u32ChnId);
    pstTaskInfo->pstChnRes          = pstChnRes;
    pstTaskInfo->handle             = pstChnRes->hRingPoolHandle;
    pstTaskInfo->stOutputEsRringBuf = pstChnRes->stVencInternalBuf.stOutputEsRringBuf;
    pstTaskInfo->bOutputEs          = TRUE;
    if (pstOutputTask)
    {
        pstOutBufForYuv = pstOutputTask->pastOutputPortBufInfo[0];
        if (pstOutBufForYuv)
        {
            pstTaskInfo->bOutputYuv                = TRUE;
            pstTaskInfo->u32OutputYuvSequenceNumber = pstOutputTask->pastOutputPortBufInfo[0]->u32SequenceNumber;
            pstOutBufForYuv                        = pstOutputTask->pastOutputPortBufInfo[0];
        }
        if (pstChnRes->pstNextChnRes || pstChnRes->pstPrevChnRes || pstChnRes->bOutPortEn)
        {
            pstTaskInfo->bOutputEs = pstOutputTask->bOutputPortMaskedByFrmrateCtrl[1] ? FALSE : TRUE;
            if (!pstTaskInfo->bOutputEs)
            {
                pstChnRes->u32DropForNoEs++;
            }
        }
    }
    else
    {
        pstTaskInfo->bOutputYuv = FALSE;
        pstChnRes->u32DropForNoYuv++;
        pstTaskInfo->u32OutputYuvSequenceNumber = -1;
    }
    if (pstChnRes->bFlushCmd)
    {
        goto RETURN_DROP_TASK;
    }
    pstEncBufs = &pstChnRes->stEncBuf;
    CamOsMemset(pstEncBufs, 0, sizeof(MI_VENC_IMPL_InOutBuf_t));
    pstEncBufs->pstTaskInfo = pstTaskInfo;
    if (pstTaskInfo->bOutputYuv && pstChnRes->pstNextChnRes && pstChnRes->pstNextChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
    {
        s32Ret = MI_VENC_CORE_CheckYuvOutputBufSize(pstDevRes->u32DevId, pstChnRes->u32ChnId, pstOutBufForYuv);
        if (s32Ret)
        {
            pstChnRes->u32DropForTaskInfo++;
            pstChnRes->u8ProcDropInputPos = 24;
            goto RETURN_DROP_TASK;
        }
    }
    if (pstChnRes->b2PoolExistandSwitchedto2nd && pstChnRes->htmpRingPoolHandle)
    {
        g_miSysInternalApis.mi_sys_RingpoolGetRecordUnreadNum(pstChnRes->htmpRingPoolHandle, pstChnRes->u32ChnId, FALSE,
                                                              &u32RingBufUnreadCount);
    }
    if (!u32RingBufUnreadCount && pstChnRes->hRingPoolHandle)
    {
        g_miSysInternalApis.mi_sys_RingpoolGetRecordUnreadNum(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, FALSE,
                                                              &u32RingBufUnreadCount);
    }
    if (u32RingBufUnreadCount)
    {
        MI_VENC_CORE_SetPollState(pstDevRes->u32DevId, pstChnRes->u32ChnId);
    }
    g_miSysInternalApis.mi_sys_RingpoolGetRecordTotalNum(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, FALSE, &u32RingBufTotalCount);
    if (u32RingBufTotalCount >= pstChnRes->u32MaxStrmCnt)
    {
        MI_VENC_INFO(715, "ms[%lld] dev%u chn%u ring buffer frame count %u has exceed %d\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId,
                     u32ChnId, u32RingBufTotalCount, pstChnRes->u32MaxStrmCnt);
        pstChnRes->u32DropForBufFull++;
        pstTaskInfo->bOutputEs = FALSE;
    }
    if ((pstDevRes->bBspRingEnable && pstChnRes->u32LastBufFullCnt != pstChnRes->u32BufFullIsrCnt)
        || pstChnRes->bLastTaskBspRingOverflow == TRUE)
    {
        g_miSysInternalApis.mi_sys_RingpoolGetRecordUnreadNum(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, FALSE,
                                                              &u32RingBufUnreadCount);
        if (u32RingBufUnreadCount || u32RingBufTotalCount)
        {
            pstChnRes->u32DropForUserFlow++;
            pstChnRes->u8ProcDropInputPos = 9;
            if (!mi_venc_impl_IsH26xDevice(pstDevRes->u32DevId))
            {
                goto RETURN_DROP_TASK;
            }
            pstTaskInfo->bOutputEs = FALSE;
        }
        else
        {
            pstChnRes->u32LastBufFullCnt        = pstChnRes->u32BufFullIsrCnt;
            pstChnRes->bLastTaskBspRingOverflow = FALSE;
            pstChnRes->stFLCtx.u8AbortCnt++;
            DBG_WRN(750, "dev%u chn%u output buff is too small, please adjust size or rc param!\n", pstDevRes->u32DevId, pstChnRes->u32ChnId);
        }
    }
    if (pstTaskInfo->bOutputEs
        && (pstChnRes->stChnAttr.stRcAttr.eRcMode == E_MI_VENC_RC_MODE_H264UBR
            || pstChnRes->stChnAttr.stRcAttr.eRcMode == E_MI_VENC_RC_MODE_H265UBR
            || pstChnRes->stChnAttr.stRcAttr.eRcMode == E_MI_VENC_RC_MODE_UBR))
    {
        MI_VENC_CORE_UpdateUbrParam(pstDevRes->u32DevId, u32ChnId, pstEncBufs);
        if (pstChnRes->stUserEncParam.bDropCurrentFrame)
        {
            pstChnRes->u32DropForUserFlow++;
            pstChnRes->u8ProcDropInputPos = 28;
            goto RETURN_DROP_TASK;
        }
    }
    if (pstTaskInfo->bOutputEs && !pstDevRes->bBspRingEnable)
    {
        s32Ret = g_miSysInternalApis.mi_sys_RingPoolEnsureTailSpaceTimeout(pstTaskInfo->handle, 0, &pstTaskInfo->stNextFreeSpace, NULL, TRUE);
        if (s32Ret)
        {
            MI_VENC_INFO(774, "ms[%lld] dev%u chn%u mi_sys_RingPool_EnsureTailSpaceTimeout s32Ret:0x%x\n", MI_VENC_BOOT_TIME_MS(),
                         pstDevRes->u32DevId, u32ChnId, s32Ret);
            MI_VENC_DEBUG_ShowOutInfo(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
            pstChnRes->u32DropForBufFull++;
            pstTaskInfo->bOutputEs = FALSE;
        }
        else
        {
            pstChnRes->bRingPoolLocked = TRUE;
        }
    }
    if (!pstTaskInfo->bOutputEs && !pstTaskInfo->bOutputYuv)
    {
        MI_VENC_INFO(789, "ms[%lld] dev%u chn%u  drop frame\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, pstChnRes->u32ChnId);
        pstChnRes->u32DropForFrc++;
        pstChnRes->u8ProcDropInputPos = 25;
        goto RETURN_DROP_TASK;
    }
    if (pstDevRes->bBspRingEnable)
    {
        if (!pstTaskInfo->bOutputEs)
        {
            CamOsMemset(&pstTaskInfo->stNextFreeSpace, 0, sizeof(pstTaskInfo->stNextFreeSpace));
        }
        else
        {
            pstTaskInfo->stNextFreeSpace.PA           = pstTaskInfo->stOutputEsRringBuf.u64phyAddress;
            pstTaskInfo->stNextFreeSpace.VA_In_Kernel = pstTaskInfo->stOutputEsRringBuf.pVirtualAddress;
            pstTaskInfo->stNextFreeSpace.u32Length    = pstTaskInfo->stOutputEsRringBuf.u32Size;
        }
    }

    u32YBufferSize                    = pstChnRes->stInputBufInfo.u32YBufSize;
    u32UVBufferSize                   = pstChnRes->stInputBufInfo.u32BufSize - u32YBufferSize;
    pstEncBufs->pstTaskInfo           = pstTaskInfo;
    pstEncBufs->phyInputYUVBuf1       = pstChnRes->stInputBufInfo.phyAddr[0];
    pstEncBufs->phyInputYUVBuf2       = pstChnRes->stInputBufInfo.phyAddr[1];
    pstEncBufs->u32InputYUVBuf1Size   = u32YBufferSize;
    pstEncBufs->u32InputYUVBuf2Size   = u32UVBufferSize;
    pstEncBufs->u32InputYUVBuf1Stride = pstChnRes->stInputBufInfo.u32Stride[0];
    pstEncBufs->u32InputYUVBuf2Stride = pstChnRes->stInputBufInfo.u32Stride[1];
    pstEncBufs->phyOutputBuf          = pstTaskInfo->stNextFreeSpace.PA;
    pstEncBufs->pVirtOutputBuf        = pstTaskInfo->stNextFreeSpace.VA_In_Kernel;
    pstEncBufs->u32OutputBufSize      = pstTaskInfo->stNextFreeSpace.u32Length;
    if (mi_venc_impl_IsH26xDevice(pstDevRes->u32DevId)
        && (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING || pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        && !pstChnRes->pstPrevChnRes)
    {
        u16FrmIdx = (pstChnRes->stInputBufInfo.u32SequenceNumber & 0xFF) | (pstChnRes->u8SclChnId << 8);
    }
    else
    {
        u16FrmIdx = 1 << (pstChnRes->stInputBufInfo.u32SequenceNumber % 3);
    }
    pstChnRes->stInputBufInfo.u16FrameIdx = u16FrmIdx;
    pstEncBufs->u16FrameIdx               = u16FrmIdx;
    pstEncBufs->u32GlobalSequenceNum      = pstChnRes->stInputBufInfo.u32GlobalSequenceNum;
    pstTaskInfo->u32InoutPortGlobalSeqNum = pstChnRes->stInputBufInfo.u32GlobalSequenceNum;
    pstEncBufs->u32Gradient               = pstChnRes->stInputBufInfo.stFrameIspInfo.eType == E_MI_SYS_FRAME_ISP_INFO_TYPE_GLOBAL_GRADIENT
                                                ? pstChnRes->stInputBufInfo.stFrameIspInfo.uIspInfo.u32GlobalGradient
                                                : MI_VENC_DEFAULT_GRADIENT;
    if (pstDevRes->stSramCfgInfo.bNeedSramInModule)
    {
        pstEncBufs->stImiBuffer.u64phyAddress = pstDevRes->stSramCfgInfo.u64phyAddress;
        pstEncBufs->stImiBuffer.u32Size       = pstDevRes->stSramCfgInfo.u32SramSize;
    }
    else
    {
        pstEncBufs->stImiBuffer.u64phyAddress = 0;
        pstEncBufs->stImiBuffer.u32Size       = pstDevRes->u32MaxSramSize;
    }
    if (pstChnRes->stInputBufInfo.ePhylayoutType == RINGBUF_FRAME_DATA || pstChnRes->stInputBufInfo.ePhylayoutType == REALTIME_FRAME_DATA)
    {
        pstEncBufs->eInputMode       = E_MI_VENC_IMPL_INPUT_RING;
        pstEncBufs->u16RingBufHeight = pstChnRes->stInputBufInfo.u16RingBufRealTotalHeight;
    }

    pstEncBufs->u8HskModeWithIfc = 0;
    if (pstDevRes->stExtraCaps.bBlockSclSupport && pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg == MI_VENC_SIDEBAND_HANDSHAKE)
    {
        if (MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId))
        {
            pstEncBufs->u8HskMode = g_stMiVencModParam.s32JpeHandShakeBlockEn == -1 ? 1 : g_stMiVencModParam.s32JpeHandShakeBlockEn;
        }
        else
        {
            pstEncBufs->u8HskMode = g_stMiVencModParam.s32VenHandShakeBlockEn == -1 ? (pstChnRes->pstDevRes->u64SclRingChnBitmap ? 1 : 0)
                                                                                    : g_stMiVencModParam.s32VenHandShakeBlockEn;
            pstEncBufs->u8HskModeWithIfc = pstDevRes->u64VencIfcRingChnBitmap ? 1 : 0;
        }
    }
    else
    {
        pstEncBufs->u8HskMode = 0;
    }
    if (pstOutBufForYuv)
    {
        pstOutBufForYuv->u64SidebandMsg = pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg;
    }
    {
        mi_sys_ModParaInfoArray_t stModParaInfo;
        int                       num;
        MI_U32                    u32Sum;
        MI_SYS_BufInfo_t *        pstModParaInfo = pstInputTask->pastInputPortBufInfo[0];

        CamOsMemset(&stModParaInfo, 0, sizeof(stModParaInfo));
        s32Ret = g_miSysInternalApis.mi_sys_GetModParaInfoArray(pstModParaInfo, &stModParaInfo);
        if (s32Ret == MI_SUCCESS)
        {
            if (stModParaInfo.u8SnrNum == 0)
            {
                pstChnRes->stInputBufInfo.u32IspIsoLevel = 0;
                pstEncBufs->u32ValidSensorCnt            = 0;
            }
            else
            {
                if (stModParaInfo.bNIRProcessed)
                {
                    pstChnRes->stInputBufInfo.u32IspIsoLevel = stModParaInfo.stParaInfos[0].u32IsoGain;
                }
                else
                {
                    u32Sum = 0;
                    for (num = 0; num < stModParaInfo.u8SnrNum; num++)
                    {
                        u32Sum += stModParaInfo.stParaInfos[num].u32IsoGain;
                        MI_VENC_INFO(950, "ms[%lld]  GetModParaInfoArray,num=%d,sensor=%d,iso=%d\n", MI_VENC_BOOT_TIME_MS(), num,
                                     stModParaInfo.stParaInfos[num].u32SensorId, stModParaInfo.stParaInfos[num].u32IsoGain);
                    }
                    pstChnRes->stInputBufInfo.u32IspIsoLevel = u32Sum / stModParaInfo.u8SnrNum;
                }
                pstEncBufs->u32ValidSensorCnt = 0;
                for (num = 0; num < stModParaInfo.u8SnrNum; num++)
                {
                    if (pstEncBufs->u32ValidSensorCnt >= 4)
                    {
                        DBG_WRN(962, "the valid sensor num %u exceed the max sensor cnt %u\n", stModParaInfo.u8SnrNum, 4);
                        break;
                    }
                    pstEncBufs->u32HistDelayIndex[num] = stModParaInfo.stParaInfos[num].u32HistDelayIndex;
                    pstEncBufs->u32ValidSensorCnt++;
                }
            }
        }
        else
        {
            pstChnRes->stInputBufInfo.u32IspIsoLevel = 0;
            pstEncBufs->u32ValidSensorCnt            = 0;
        }
    }
    pstEncBufs->u32IsoLevel                               = pstChnRes->stInputBufInfo.u32IspIsoLevel;
    pstEncBufs->stInputCompressHeaderBuf[0].u64phyAddress = pstChnRes->stInputBufInfo.phyFbcTableAddr[0];
    pstEncBufs->stInputCompressHeaderBuf[0].u32Size       = pstChnRes->stInputBufInfo.u32FbcTableSize[0];
    pstEncBufs->stInputCompressHeaderBuf[1].u64phyAddress = pstChnRes->stInputBufInfo.phyFbcTableAddr[1];
    pstEncBufs->stInputCompressHeaderBuf[1].u32Size       = pstChnRes->stInputBufInfo.u32FbcTableSize[1];
    if (pstChnRes->stInputBufInfo.ePhylayoutType == RINGBUF_FRAME_DATA && pstChnRes->pstPrevChnRes
        && (pstEncBufs->u32InputYUVBuf1Stride != pstDevRes->u16SubChannelMaxStride
            || pstEncBufs->u32InputYUVBuf1Stride != pstEncBufs->u32InputYUVBuf2Stride))
    {
        DBG_WRN(991, "input stride[%u,%u] not equal to buff stride %u\n", pstEncBufs->u32InputYUVBuf1Stride, pstEncBufs->u32InputYUVBuf2Stride,
                pstDevRes->u16SubChannelMaxStride);
    }
    if (pstTaskInfo->bOutputYuv)
    {
        if (pstChnRes->pstNextChnRes && pstChnRes->pstNextChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            pstEncBufs->stOutputYuvBuf[0] = pstChnRes->pstNextChnRes->stRealtimeOutputYuvBuf[0];
            pstEncBufs->stOutputYuvBuf[1] = pstChnRes->pstNextChnRes->stRealtimeOutputYuvBuf[1];
        }
        else
        {
            pstEncBufs->stOutputYuvBuf[0].u32Srtide       = pstOutBufForYuv->stFrameData.u32Stride[0];
            pstEncBufs->stOutputYuvBuf[1].u32Srtide       = pstOutBufForYuv->stFrameData.u32Stride[1];
            pstEncBufs->stOutputYuvBuf[0].u64phyAddress   = pstOutBufForYuv->stFrameData.phyAddr[0];
            pstEncBufs->stOutputYuvBuf[0].pVirtualAddress = pstOutBufForYuv->stFrameData.pVirAddr[0];
            u32YBufferSize                                = pstOutBufForYuv->stFrameData.phyAddr[1] - pstOutBufForYuv->stFrameData.phyAddr[0];
            pstEncBufs->stOutputYuvBuf[0].u32Size         = u32YBufferSize;
            pstEncBufs->stOutputYuvBuf[1].u64phyAddress   = pstOutBufForYuv->stFrameData.phyAddr[1];
            pstEncBufs->stOutputYuvBuf[1].pVirtualAddress = pstOutBufForYuv->stFrameData.pVirAddr[1];
            pstEncBufs->stOutputYuvBuf[1].u32Size         = pstOutBufForYuv->stFrameData.u32BufSize - u32YBufferSize;
        }
        if (pstChnRes->pstNextChnRes)
        {
            pstEncBufs->stOutputYuvResolution.u32Width  = pstChnRes->pstNextChnRes->stUserDynamicParam.u32SourceW;
            pstEncBufs->stOutputYuvResolution.u32Height = pstChnRes->pstNextChnRes->stUserDynamicParam.u32SourceH;
        }
        else
        {
            pstEncBufs->stOutputYuvResolution.u32Width  = pstChnRes->stOutPortParam.u32Width;
            pstEncBufs->stOutputYuvResolution.u32Height = pstChnRes->stOutPortParam.u32Height;
        }
    }
    if (pstMHALCMDQ && MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId))
    {
        pstEncBufs->pCmdQ = pstMHALCMDQ;
    }
    s32Ret = MI_VENC_CORE_ValidBufferSize(pstDevRes->u32DevId, u32ChnId, pstEncBufs);
    if (s32Ret)
    {
        if (pstChnRes->u32BindFrameCnt < 4)
        {
            DBG_WRN(1046, "[AT_IGNORE]dev%d chn%d valid bufsize err:0x%x\n", pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        }
        else
        {
            DBG_ERR(1051, "dev%u chn%u yuv format(%d) not support\n", pstDevRes->u32DevId, pstChnRes->u32ChnId,
                    pstChnRes->stInputBufInfo.ePixelFormat);
            pstChnRes->u32DropForTaskInfo++;
            pstChnRes->u8ProcDropInputPos = 27;
            goto RETURN_DROP_TASK;
        }
    }
    s32Ret = MI_VENC_CORE_SetDynamicAttr(pstDevRes->u32DevId, u32ChnId, pstTaskInfo->bOutputEs);
    if (s32Ret == MI_ERR_VENC_BUSY)
    {
        MI_VENC_INFO(1082, "ms[%lld] dev%u chn%u MI_VENC_CORE_SetDynamicAttr busy s32Ret:0x%x\n", MI_VENC_BOOT_TIME_MS(),
                     pstDevRes->u32DevId, u32ChnId, s32Ret);
        pstChnRes->u8ProcRewindPos = 3;
        if (pstChnRes->pstPrevChnRes)
        {
            pstChnRes->u8ProcDropInputPos = 34;
            goto RETURN_DROP_TASK;
        }
        pstChnRes->u8ProcRewindPos = 7;
        goto RETURN_RETRY_TASK;
    }
    else if (s32Ret)
    {
        DBG_WRN(1099, "dev%u chn%u MI_VENC_CORE_SetDynamicAttr s32Ret:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
        pstChnRes->u8ProcDropInputPos = 10;
        goto RETURN_DROP_TASK;
    }
    eTaskStatus = E_MI_SYS_TASK_PREPARE_SUCCESS;

RETURN_NORMAL:
    if (MI_VENC_DEBUG_IsDropOutputTask(pstDevRes->u32DevId, pstChnRes->u32ChnId) == TRUE)
    {
        MI_VENC_CORE_ClearRingPoolRecords(pstDevRes->u32DevId, u32ChnId, FALSE);
    }
    if (eTaskStatus != E_MI_SYS_TASK_PREPARE_BUSY)
    {
        pstChnRes->u32BindFrameCnt++;
    }
    if (eTaskStatus == E_MI_SYS_TASK_PREPARE_SUCCESS)
    {
        CamOsAtomicIncReturn(&pstChnRes->stAtomPreTaskCnt);
        CamOsAtomicIncReturn(&pstDevRes->stAtomDevPreTaskCnt);
    }
    CamOsMutexUnlock(&pstChnRes->stMutexLock);
    MI_VENC_DEV_UNLOCK(pstDevRes);
    MI_VENC_INFO(1126, "ms[%lld] dev%u chn%u eTaskStatus:%u\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, pstChnRes->u32ChnId, eTaskStatus);
    return eTaskStatus;

RETURN_DROP_TASK:
    if (pstChnRes->bRingPoolLocked == TRUE && pstTaskInfo && pstTaskInfo->bOutputEs && !pstDevRes->bBspRingEnable)
    {
        s32Ret = g_miSysInternalApis.mi_sys_RingPoolCancelUnFinishedTailRecord(pstTaskInfo->handle, &pstTaskInfo->stNextFreeSpace, 0, 0);
        if (s32Ret)
        {
            DBG_ERR(1139, "dev%u chn%u CannelTailRecord ret=%d\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
        }
    }
    if (mi_venc_impl_IsH26xDevice(pstDevRes->u32DevId)
        && (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING || pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        && !pstChnRes->pstPrevChnRes && pstChnRes->bStart == TRUE && pstChnRes->bBind == TRUE && pstDevRes->stExtraCaps.bBlockSclSupport
        && (pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg == MI_VENC_SIDEBAND_HANDSHAKE || pstChnRes->u8LastFrameHskMode))
    {
        pstChnRes->bFlushCmd = TRUE;
        pstEncBufs           = &pstChnRes->stEncBuf;
        CamOsMemset(pstEncBufs, 0, sizeof(MI_VENC_IMPL_InOutBuf_t));
        pstEncBufs->bFlushCmd   = TRUE;
        pstEncBufs->u16FrameIdx = (pstInputTask->pastInputPortBufInfo[0]->u32SequenceNumber & 0xFF) | (pstChnRes->u8SclChnId << 8);
        pstEncBufs->pstTaskInfo = pstTaskInfo;
        eTaskStatus             = E_MI_SYS_TASK_PREPARE_SUCCESS;
    }
    else
    {
        if (pstTaskInfo)
        {
            MI_VENC_CORE_PutTaskInfo(pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo);
            if (pstEncBufs)
            {
                pstEncBufs->pstTaskInfo = NULL;
            }
        }
        pstChnRes->u32InDropCnt++;
        eTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
    }
    goto RETURN_NORMAL;

RETURN_RETRY_TASK:
    if (pstChnRes->bRingPoolLocked == TRUE && pstTaskInfo->bOutputEs && !pstDevRes->bBspRingEnable)
    {
        s32Ret = g_miSysInternalApis.mi_sys_RingPoolCancelUnFinishedTailRecord(pstTaskInfo->handle, &pstTaskInfo->stNextFreeSpace, 0, 0);
        if (s32Ret)
        {
            DBG_ERR(1186, "dev%u chn%u CannelTailRecord ret=%d\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
        }
    }
    if (pstTaskInfo)
    {
        MI_VENC_CORE_PutTaskInfo(pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo);
        pstEncBufs->pstTaskInfo = NULL;
    }
    pstChnRes->u32InBlockCnt++;
    eTaskStatus = E_MI_SYS_TASK_PREPARE_BUSY;
    goto RETURN_NORMAL;
}

mi_sys_TaskStatus_e MI_VENC_PASS_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                  mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    mi_sys_TaskStatus_e        eTaskStatus = E_MI_SYS_TASK_DROP;
    MI_S32                     s32Ret;
    MI_U32                     u32ChnId;
    MI_VENC_CORE_DevRes_t *    pstDevRes = (MI_VENC_CORE_DevRes_t *)pUsrData;
    MI_VENC_CORE_ChnRes_t *    pstChnRes;
    MI_VENC_IMPL_InOutBuf_t *  pstEncBufs;
    MI_VENC_CORE_TaskInfo_t *  pstTaskInfo;
    MI_S32                     bCallRgnProcess = E_MI_ERR_FAILED;
    MHAL_CMDQ_CmdqInterface_t *pstCmdq         = NULL;

    s32Ret = _MI_VENC_PASS_CheckInputTaskParam(pstMHALCMDQ, pstInputTask, pstDevRes, pstDevRes);
    if (s32Ret)
    {
        DBG_ERR(1220, "Invalid InputParam 0x%x\n", s32Ret);
        return E_MI_SYS_TASK_DROP;
    }
    u32ChnId  = pstInputTask->u16ChnId;
    pstChnRes = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId, u32ChnId);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_PREPARE_TO_ENQUEUE);
    MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_ENQUEUE_TO_ENQUEUE);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_ENQUEUE);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_ENQUEUE_TO_DEQUEUE);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId, 0, E_MI_VENC_FLOW_ID_ENQUEUE_TO_ISR);

    MI_VENC_DEV_LOCK(pstDevRes);
    CamOsMutexLock(&pstChnRes->stMutexLock);
    pstEncBufs  = &pstChnRes->stEncBuf;
    pstTaskInfo = pstEncBufs->pstTaskInfo;
    if (!pstTaskInfo)
    {
        DBG_WRN(1243, "dev%u chn%u pstTaskInfo is NULL, plz check call MI_VENC_PASS_OnPrepareOutputTaskMetaInfo 1st.\n", pstDevRes->u32DevId,
                u32ChnId);
        goto RETURN_DROP_TASK;
    }
    if (pstDevRes->pstHalDevCb->GetEncTask)
    {
        s32Ret = pstDevRes->pstHalDevCb->GetEncTask(pstChnRes->hInst, pstTaskInfo);
        if (s32Ret)
        {
            DBG_ERR(1253, "dev%u chn%u get encode task fail s32Ret:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
            goto RETURN_DROP_TASK;
        }
    }
    if (pstChnRes->bFlushCmd)
    {
        goto RETURN_DROP_TASK;
    }
    if (pstTaskInfo->bOutputEs)
    {
        pstEncBufs->bRequestI  = pstChnRes->bRequestIdr;
        pstChnRes->bRequestIdr = FALSE;
        pstEncBufs->bForceSkip = pstChnRes->bForceSkip;
        pstChnRes->bForceSkip  = FALSE;
        pstEncBufs->s8QpOffset =
            (mi_venc_impl_IsH26xDevice(pstDevRes->u32DevId) ? (MI_S8)g_stMiVencModParam.discard_dqp : (MI_S8)g_stMiVencModParam.discard_dqf)
            * pstChnRes->stFLCtx.u8AbortCnt;
        MI_VENC_CORE_EncodeSetMapInfo(pstChnRes, pstTaskInfo, &pstEncBufs->stMapInfoBuf);
    }
    MI_VENC_DEBUG_DumpInputBuf(pstDevRes->u32DevId, u32ChnId);
    {
        MI_BOOL               bRgnEnable;
        MI_VENC_IMPL_Buffer_t stRgnRegInitBuf;

        CamOsMemset(&stRgnRegInitBuf, 0, sizeof(stRgnRegInitBuf));
        pstChnRes->bRgnAttached = FALSE;
        bRgnEnable              = pstDevRes->stExtraCaps.bGopSupport;
        if (bRgnEnable)
        {
            if (mi_venc_impl_IsH26xDevice(pstDevRes->u32DevId))
            {
                if (pstDevRes->pstHalDevCb->GetRgnBufAddr)
                {
                    pstDevRes->pstHalDevCb->GetRgnBufAddr(pstChnRes->hInst, &stRgnRegInitBuf);
                }
                else if (pstTaskInfo->pstRgnRegInitBuf->pVirtualAddress)
                {
                    stRgnRegInitBuf = *pstTaskInfo->pstRgnRegInitBuf;
                }
                else
                {
                    DBG_WRN(1308, "dev%u chn%u no rgn reg init buf\n", pstDevRes->u32DevId, pstChnRes->u32ChnId);
                    bRgnEnable = FALSE;
                }
            }
            else if (pstMHALCMDQ)
            {
                pstCmdq = pstMHALCMDQ;
            }
            else
            {
                bRgnEnable = FALSE;
            }
            if (bRgnEnable)
            {
                bCallRgnProcess = MI_VENC_RGN_Process(pstDevRes, pstChnRes, pstCmdq, pstInputTask, pstTaskInfo->bOutputEs, &stRgnRegInitBuf);
            }
        }
    }
    pstEncBufs->pCmdQ             = pstCmdq;
    pstEncBufs->u8RgnAttached     = pstChnRes->bRgnAttached == TRUE;
    pstEncBufs->u32RgnBufUsedSize = pstChnRes->u32RgnBufUsedSize;
    MI_VENC_CORE_SetCustomMap(pstDevRes->u32DevId, u32ChnId);
    pstTaskInfo->u32HasEncodeSize            = 0;
    pstTaskInfo->stNextFreeSpace.u64Pts      = 0;
    pstTaskInfo->stNextFreeSpace.u64SeqNum   = pstChnRes->u64SeqNum;
    pstTaskInfo->stNextFreeSpace.u64ExtFlags = 0;
    pstTaskInfo->stNextFreeSpace.u64ExtFlags = pstChnRes->stChnAttr.stVeAttr.eType << 1;
    pstTaskInfo->stNextFreeSpace.u32Gradient = pstEncBufs->u32Gradient;
    pstTaskInfo->stNextFreeSpace.u16ChnId    = pstChnRes->u32ChnId;
    pstTaskInfo->phyInputYUVBuf1             = pstEncBufs->phyInputYUVBuf1;
    pstTaskInfo->u32InputYUVSize             = pstChnRes->stInputBufInfo.u32BufSize;
    pstTaskInfo->eBufState                   = E_MI_VENC_BUFSTATE_ENCODE;
    pstTaskInfo->u64Pts                      = pstChnRes->stInputBufInfo.u64Pts;
    pstTaskInfo->pstLastCustMapHwUse         = pstChnRes->pstLastCustMapHwUse[0];
    MI_VENC_CORE_AddTaskInfo(pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo);
    MI_VENC_INFO(1375, "ms[%lld] dev%u chn%u seq%llu frmIdx:sys(%u)->mhal(%u) ring:height%u mode%u imi:(0x%llx 0x%x %u)\n",
                 MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->u64SeqNum,
                 pstChnRes->stInputBufInfo.u32SequenceNumber, pstEncBufs->u16FrameIdx, pstEncBufs->u16RingBufHeight, pstEncBufs->eInputMode,
                 pstEncBufs->stImiBuffer.u64phyAddress, pstEncBufs->stImiBuffer.u32Size, pstEncBufs->stImiBuffer.u32Srtide);
    MI_VENC_INFO(1381,
                 "ms[%lld] YBuf(0x%llx %u 0x%x) UVBuf(0x%llx %u 0x%x) YHeadBuf(0x%llx 0x%x) UVHeaderBuf(0x%llx 0x%x) pCmdQ:0x%px\n",
                 MI_VENC_BOOT_TIME_MS(), pstEncBufs->phyInputYUVBuf1, pstEncBufs->u32InputYUVBuf1Stride, pstEncBufs->u32InputYUVBuf1Size,
                 pstEncBufs->phyInputYUVBuf2, pstEncBufs->u32InputYUVBuf2Stride, pstEncBufs->u32InputYUVBuf2Size,
                 pstEncBufs->stInputCompressHeaderBuf[0].u64phyAddress, pstEncBufs->stInputCompressHeaderBuf[0].u32Size,
                 pstEncBufs->stInputCompressHeaderBuf[1].u64phyAddress, pstEncBufs->stInputCompressHeaderBuf[1].u32Size, pstEncBufs->pCmdQ);
    MI_VENC_INFO(1389, "ms[%lld] Output(p0x%llx v0x%px s0x%x) gradient:%u OutputYuv(Y:0x%llx 0x%px 0x%x %u UV:0x%llx 0x%px 0x%x %u)\n",
                 MI_VENC_BOOT_TIME_MS(), pstEncBufs->phyOutputBuf, pstEncBufs->pVirtOutputBuf, pstEncBufs->u32OutputBufSize,
                 pstEncBufs->u32Gradient, pstEncBufs->stOutputYuvBuf[0].u64phyAddress, pstEncBufs->stOutputYuvBuf[0].pVirtualAddress,
                 pstEncBufs->stOutputYuvBuf[0].u32Size, pstEncBufs->stOutputYuvBuf[0].u32Srtide, pstEncBufs->stOutputYuvBuf[1].u64phyAddress,
                 pstEncBufs->stOutputYuvBuf[1].pVirtualAddress, pstEncBufs->stOutputYuvBuf[1].u32Size,
                 pstEncBufs->stOutputYuvBuf[1].u32Srtide);
    CamOsTimerModify(&pstChnRes->monitor_timer, MI_VENC_MONITOR_TIMEOUT);
    if (pstChnRes->bStreamOn)
    {
        s32Ret = pstDevRes->pstHalDevCb->EncodeOneFrame(pstChnRes->hInst, pstEncBufs);
        if (s32Ret)
        {
            DBG_ERR(1407, "dev%u chn%u EncodeOneFrame s32Ret:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
            if (s32Ret == E_MI_ERR_BUSY)
            {
                pstChnRes->u8ProcRewindPos = 4;
                goto RETURN_RETRY_TASK;
            }
            pstChnRes->u32DropForDrvFlow++;
            pstChnRes->u8ProcDropInputPos = 29;
            goto RETURN_DROP_TASK;
        }
    }
    else
    {
        pstChnRes->u32DropForUserFlow++;
        pstChnRes->u8ProcDropInputPos = 30;
        goto RETURN_DROP_TASK;
    }
    if (pstChnRes->pstLastCustMapHwUse[0])
    {
        pstChnRes->pstLastCustMapHwUse[0]->u8HwUseCnt++;
    }
    if (pstDevRes->bHasReset)
    {
        CamOsGetMonotonicTime(&pstDevRes->stResetTimeEnd);
        pstDevRes->u32LastResetTime = CamOsTimeDiff(&pstDevRes->stResetTimeStart, &pstDevRes->stResetTimeEnd, CAM_OS_TIME_DIFF_MS);
        pstDevRes->bHasReset        = FALSE;
    }
    CamOsGetMonotonicTime(&pstTaskInfo->stEnqueTime);
    CamOsAtomicIncReturn(&pstChnRes->stAtomTaskCnt);
    CamOsAtomicIncReturn(&pstDevRes->stAtomTaskCnt);
    if (pstDevRes->u32PreEncChnId == u32ChnId)
    {
        pstDevRes->u32NonParallelEnqCnt++;
    }
    else
    {
        pstDevRes->u32PreEncChnId = u32ChnId;
    }
    if (pstTaskInfo->bOutputEs == TRUE)
    {
        if (pstChnRes->u32ReceiveFrameCnt)
        {
            pstChnRes->u32ReceiveFrameCnt--;
        }
        pstChnRes->u32InFrameCnt++;
    }
    if (pstTaskInfo->bOutputYuv == TRUE)
    {
        pstChnRes->u32InYuvCnt++;
    }
    pstChnRes->u32InTotalCnt++;
    eTaskStatus = E_MI_SYS_TASK_RUNING;

RETURN_NORMAL:
    if (pstTaskInfo)
    {
        pstTaskInfo->pstInputTask = pstInputTask;
    }
    pstChnRes->u8LastFrameHskMode = pstEncBufs->u8HskMode;
    pstChnRes->bRingPoolLocked    = FALSE;
    CamOsAtomicDecReturn(&pstChnRes->stAtomPreTaskCnt);
    CamOsAtomicDecReturn(&pstDevRes->stAtomDevPreTaskCnt);
    CamOsMutexUnlock(&pstChnRes->stMutexLock);
    MI_VENC_DEV_UNLOCK(pstDevRes);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_ENQUEUE);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_ENQUEUE_TO_BARRIER);
    MI_VENC_INFO(1488, "ms[%lld] dev%u chn%u eTaskStatus:%u\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, pstChnRes->u32ChnId, eTaskStatus);
    return eTaskStatus;

RETURN_DROP_TASK:
    if (pstChnRes->bRingPoolLocked == TRUE && pstTaskInfo && pstTaskInfo->bOutputEs && !pstDevRes->bBspRingEnable)
    {
        s32Ret = g_miSysInternalApis.mi_sys_RingPoolCancelUnFinishedTailRecord(pstTaskInfo->handle, &pstTaskInfo->stNextFreeSpace, 0, 0);
        if (s32Ret)
        {
            DBG_ERR(1502, "dev%u chn%u CannelTailRecord ret=%d\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
        }
    }
    if (pstDevRes->stExtraCaps.bGopSupport && !bCallRgnProcess)
    {
        MI_VENC_RGN_NotifyFrameDone(pstChnRes, FALSE, pstInputTask);
    }
    if (mi_venc_impl_IsH26xDevice(pstDevRes->u32DevId) && pstTaskInfo
        && (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING || pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        && !pstChnRes->pstPrevChnRes && pstChnRes->bStart == TRUE && pstChnRes->bBind == TRUE && pstDevRes->stExtraCaps.bBlockSclSupport
        && (pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg == MI_VENC_SIDEBAND_HANDSHAKE || pstChnRes->u8LastFrameHskMode))
    {
        pstChnRes->bFlushCmd   = TRUE;
        pstTaskInfo->bFlushCmd = TRUE;
        MI_VENC_CORE_AddTaskInfo(pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo);
        pstDevRes->pstHalDevCb->EncodeOneFrame(pstChnRes->hInst, pstEncBufs);
        CamOsAtomicIncReturn(&pstChnRes->stAtomTaskCnt);
        CamOsAtomicIncReturn(&pstDevRes->stAtomTaskCnt);
        eTaskStatus = E_MI_SYS_TASK_RUNING;
    }
    else
    {
        if (pstTaskInfo)
        {
            MI_VENC_CORE_PutTaskInfo(pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo);
            pstTaskInfo = NULL;
        }
        eTaskStatus = E_MI_SYS_TASK_DROP;
    }
    pstChnRes->u32InDropCnt++;
    MI_VENC_UTIL_RecSw(&pstChnRes->stFps1s, 1, 0);
    MI_VENC_UTIL_RecSw(&pstChnRes->stFps10s, 1, 0);
    MI_VENC_UTIL_RecSw(&pstChnRes->stFpsGop, 1, 0);
    goto RETURN_NORMAL;

RETURN_RETRY_TASK:
    if (pstChnRes->bRingPoolLocked == TRUE && pstTaskInfo && pstTaskInfo->bOutputEs && !pstDevRes->bBspRingEnable)
    {
        s32Ret = g_miSysInternalApis.mi_sys_RingPoolCancelUnFinishedTailRecord(pstTaskInfo->handle, &pstTaskInfo->stNextFreeSpace, 0, 0);
        if (s32Ret)
        {
            DBG_ERR(1565, "dev%u chn%u CannelTailRecord ret=%d\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
        }
    }
    if (pstTaskInfo)
    {
        MI_VENC_CORE_PutTaskInfo(pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo);
        pstTaskInfo = NULL;
    }
    if (pstDevRes->stExtraCaps.bGopSupport && !bCallRgnProcess)
    {
        MI_VENC_RGN_NotifyFrameDone(pstChnRes, FALSE, pstInputTask);
    }
    pstChnRes->u32InBlockCnt++;
    eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
    goto RETURN_NORMAL;
}

MI_S32 MI_VENC_PASS_BarrierInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                     mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_S32                 s32Ret;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_VENC_CORE_DevRes_t *pstDevRes = (MI_VENC_CORE_DevRes_t *)pUsrData;
    MI_U32                 u32ChnId  = pstInputTask->u16ChnId;

    s32Ret = _MI_VENC_PASS_CheckInputTaskParam(pstMHALCMDQ, pstInputTask, pstDevRes, pstDevRes);
    if (s32Ret)
    {
        DBG_ERR(1606, "Invalid InputParam 0x%x\n", s32Ret);
        return s32Ret;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId, u32ChnId);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_ENQUEUE_TO_BARRIER);
    MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_BARRIER_TO_BARRIER);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_BARRIER);
    MI_VENC_DEV_LOCK(pstDevRes);
    CamOsMutexLock(&pstChnRes->stMutexLock);
    if (pstChnRes->bStart != TRUE)
    {
        DBG_ERR(1623, "dev%u chn%u stop\n", pstDevRes->u32DevId, pstChnRes->u32ChnId);
        s32Ret = E_MI_ERR_CHN_NOT_STARTED;
        goto RETURN_UNLOCK;
    }
    if (pstDevRes->pstHalDevCb && pstDevRes->pstHalDevCb->BarrierOneFrame)
    {
        s32Ret = pstDevRes->pstHalDevCb->BarrierOneFrame(pstChnRes->hInst);
        if (s32Ret)
        {
            DBG_ERR(1630, "dev%u chn%u BarrierOneFrame s32Ret:0x%x\n", pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        }
    }
RETURN_UNLOCK:
    CamOsMutexUnlock(&pstChnRes->stMutexLock);
    MI_VENC_DEV_UNLOCK(pstDevRes);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_BARRIER);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_BARRIER_TO_CHECK);
    MI_VENC_INFO(1640, "ms[%lld] dev%u chn%u s32Ret:0x%x\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
    return s32Ret;
}

static MI_VENC_CORE_TaskInfo_t *_MI_VENC_PASS_GetFirstTaskInfo(MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    if (CAM_OS_LIST_EMPTY(&pstChnRes->list_head_task_info))
    {
        return NULL;
    }
    return CAM_OS_LIST_ENTRY(pstChnRes->list_head_task_info.pNext, MI_VENC_CORE_TaskInfo_t, list_entry_task_info);
}

mi_sys_TaskStatus_e MI_VENC_PASS_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                      MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData)
{
    mi_sys_TaskStatus_e            eTaskStatus = E_MI_SYS_TASK_RUNING;
    MI_S32                         s32Ret;
    MI_U32                         u32ChnId;
    MI_VENC_CORE_ChnRes_t *        pstChnRes, *pstChnResToCheck;
    MI_VENC_CORE_DevRes_t *        pstDevRes = (MI_VENC_CORE_DevRes_t *)pUsrData;
    MI_U32                         u32InputTaskTimeOutMS, u32InputTaskTimeOutMsNonFrameMode;
    MI_VENC_CORE_TaskInfo_t *      pstTaskInfo, *pstTaskInfoToCheck;
    CamOsTimespec_t                stCheckTime;
    MI_U64                         u64RunningMillsec;
    MI_SYS_FrameData_PhySignalType ePhylayoutType = NORMAL_FRAME_DATA;
    MI_VENC_IMPL_CheckStatus_t     stCheckStatus;

    s32Ret = _MI_VENC_PASS_CheckInputTaskParam(pstMHALCMDQ, pstInputTask, pstDevRes, pstDevRes);
    if (s32Ret)
    {
        DBG_ERR(1663, "Invalid InputParam 0x%x\n", s32Ret);
        return E_MI_SYS_TASK_DROP;
    }
    u32ChnId = pstInputTask->u16ChnId;
    if (pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        ePhylayoutType = pstInputTask->pastInputPortBufInfo[0]->stFrameData.ePhylayoutType;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId, u32ChnId);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_BARRIER_TO_CHECK);
    MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_CHECK_TO_CHECK);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_CHECK);
    MI_VENC_DEV_LOCK(pstDevRes);
    CamOsMutexLock(&pstChnRes->stMutexLock);
    pstTaskInfo = _MI_VENC_PASS_GetFirstTaskInfo(pstChnRes);
    if (!pstTaskInfo)
    {
        CamOsMutexUnlock(&pstChnRes->stMutexLock);
        MI_VENC_DEV_UNLOCK(pstDevRes);
        DBG_ERR(1690, "dev%u chn%u pstTaskInfo NULL\n", pstDevRes->u32DevId, u32ChnId);
        return E_MI_SYS_TASK_DROP;
    }
    if (pstTaskInfo->pstInputTask != pstInputTask)
    {
        goto RETURN_NORMAL;
    }
    if (pstChnRes->bStart != TRUE)
    {
        pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_DROP;
        goto RETURN_DROP_TASK;
    }
    if (pstDevRes->bBigReset == TRUE || pstDevRes->bCmdqReset == TRUE)
    {
        DBG_WRN(1710, "dev%u chn%u drop frame\n", pstDevRes->u32DevId, u32ChnId);
        pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_DROP;
        goto RETURN_DROP_TASK;
    }
    u32InputTaskTimeOutMS = mi_venc_impl_IsH26xDevice(pstDevRes->u32DevId) ? MI_VENC_H26X_TIMEOUT_MS : MI_VENC_JPEG_TIMEOUT_MS;
    u32InputTaskTimeOutMsNonFrameMode = u32InputTaskTimeOutMS;
    if (pstChnRes->stFrcStat.stFrmRate.u32Num)
    {
        u32InputTaskTimeOutMsNonFrameMode =
            MI_VENC_MAX(pstChnRes->stFrcStat.stFrmRate.u32Den * 8000 / pstChnRes->stFrcStat.stFrmRate.u32Num, u32InputTaskTimeOutMS);
    }
    CamOsGetMonotonicTime(&stCheckTime);
    u64RunningMillsec = CamOsTimeDiff(&pstTaskInfo->stEnqueTime, &stCheckTime, CAM_OS_TIME_DIFF_MS);
    u64RunningMillsec = u64RunningMillsec > u64MillsecAfterTaskEnqueued ? u64MillsecAfterTaskEnqueued : u64RunningMillsec;
    pstChnResToCheck  = pstChnRes;
    while (pstChnResToCheck->eBindType == E_MI_SYS_BIND_TYPE_REALTIME && pstChnResToCheck->pstPrevChnRes)
    {
        if (CAM_OS_LIST_EMPTY(&pstChnResToCheck->pstPrevChnRes->list_head_task_info))
        {
            break;
        }
        pstTaskInfoToCheck = CAM_OS_LIST_ENTRY(pstChnResToCheck->pstPrevChnRes->list_head_task_info.pNext, MI_VENC_CORE_TaskInfo_t, list_entry_task_info);
        if (pstTaskInfoToCheck->u32InoutPortGlobalSeqNum != pstInputTask->pastInputPortBufInfo[0]->u32GlobalSequenceNumber)
        {
            break;
        }
        pstChnResToCheck = pstChnResToCheck->pstPrevChnRes;
    }
    CamOsMemset(&stCheckStatus, 0, sizeof(stCheckStatus));
    pstTaskInfoToCheck = CAM_OS_LIST_ENTRY(pstChnResToCheck->list_head_task_info.pNext, MI_VENC_CORE_TaskInfo_t, list_entry_task_info);
    stCheckStatus.pstTaskInfo = pstTaskInfoToCheck;
    s32Ret                    = pstDevRes->pstHalDevCb->CheckInstanceStatus(pstChnResToCheck->hInst, &stCheckStatus);
    if (s32Ret == MI_SUCCESS)
    {
        switch (stCheckStatus.eInstanceStatus)
        {
            case E_MI_VENC_IMPL_TASK_IDLE:
                goto RETURN_RUNNING_TASK;
            case E_MI_VENC_IMPL_TASK_DONE:
                if (pstTaskInfo->eBufState == E_MI_VENC_BUFSTATE_BUF_OVERRIDE)
                {
                    goto RETURN_DROP_TASK;
                }
                MI_VENC_DEBUG_UpdateForceResetFrameCount(pstDevRes->u32DevId, pstChnRes->u32ChnId);
                if (MI_VENC_DEBUG_NeedForceReset(pstDevRes->u32DevId, pstChnRes->u32ChnId))
                {
                    s32Ret = MI_VENC_CORE_PreResetCodec(pstDevRes, pstChnRes);
                    if (s32Ret == -1)
                    {
                        goto RETURN_RUNNING_TASK;
                    }
                }
                goto RETURN_DONE_TASK;
            case E_MI_VENC_IMPL_TASK_BUSY:
                if (pstDevRes->bBspRingEnable && MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId)
                    && (pstTaskInfo->eBufState == E_MI_VENC_BUFSTATE_BUF_FULL || pstTaskInfo->eBufState == E_MI_VENC_BUFSTATE_BSP_OVERFLOW))
                {
                    s32Ret = MI_VENC_DRVCFG_MhalVencEncodeCancel(pstDevRes->u32DevId, pstChnRes->u32ChnId);
                    if (s32Ret)
                    {
                        goto RETURN_RUNNING_TASK;
                    }
                    pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_DROP;
                    goto RETURN_DROP_TASK;
                }
                MI_VENC_DEBUG_UpdateForceResetFrameCount(pstDevRes->u32DevId, pstChnRes->u32ChnId);
                if ((u64RunningMillsec >= u32InputTaskTimeOutMS && ePhylayoutType == NORMAL_FRAME_DATA)
                    || u64RunningMillsec >= u32InputTaskTimeOutMsNonFrameMode
                    || MI_VENC_DEBUG_NeedForceReset(pstDevRes->u32DevId, pstChnRes->u32ChnId))
                {
                    DBG_WRN(1807, "dev%u chn%u process data[%u] exceed AfterEnque[%llu, %llu, %u %u]ms status:%u realfps:%u/%u\n",
                            pstDevRes->u32DevId, u32ChnId, ePhylayoutType, u64RunningMillsec, u64MillsecAfterTaskEnqueued, u32InputTaskTimeOutMS,
                            u32InputTaskTimeOutMsNonFrameMode, stCheckStatus.eInstanceStatus, pstChnRes->stFrcStat.stFrmRate.u32Num,
                            pstChnRes->stFrcStat.stFrmRate.u32Den);
                    if (MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId) && MI_VENC_DEBUG_IsProcfsEnableRecover(pstDevRes->u32DevId)
                        && u64RunningMillsec >= (ePhylayoutType == NORMAL_FRAME_DATA ? u32InputTaskTimeOutMS : u32InputTaskTimeOutMsNonFrameMode)
                                                    + MI_VENC_JPEG_RESET_DELAY_MS)
                    {
                        if (MI_VENC_DRVCFG_MhalVencEncodeCancel(pstDevRes->u32DevId, pstChnRes->u32ChnId))
                        {
                            MI_VENC_CORE_RequestJpegReset(pstDevRes, MI_VENC_JPEG_RESET_DELAY_MS);
                        }
                        goto RETURN_RUNNING_TASK;
                    }
                    pstDevRes->bBigResetForSubStream = TRUE;
                    s32Ret                           = MI_VENC_CORE_PreResetCodec(pstDevRes, pstChnRes);
                    if (s32Ret == -1)
                    {
                        goto RETURN_RUNNING_TASK;
                    }
                    goto RECOVER_TASK;
                }
                MI_VENC_INFO(1828, "ms[%lld] dev%u chn%u wait process done AfterEnque[%llu, %llu]ms status:%u\n", MI_VENC_BOOT_TIME_MS(),
                             pstDevRes->u32DevId, u32ChnId, u64RunningMillsec, u64MillsecAfterTaskEnqueued, stCheckStatus.eInstanceStatus);
                goto RETURN_RUNNING_TASK;
            case E_MI_VENC_IMPL_TASK_HW_TIMEOUT:
                pstDevRes->bSmallReset = TRUE;
                DBG_WRN(1841, "dev%u chn%u data[%u] small\n", pstDevRes->u32DevId, u32ChnId, ePhylayoutType);
                if (mi_venc_impl_IsH26xDevice(pstDevRes->u32DevId))
                {
                    CamOsGetMonotonicTime(&pstDevRes->stResetTimeStart);
                    pstDevRes->bSmallResetForSubStream = TRUE;
                    g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstDevRes->hMiDev, 0, -1, FALSE);
                    goto RECOVER_TASK;
                }
                MI_VENC_DRVCFG_MhalVencEncodeCancel(pstDevRes->u32DevId, pstChnRes->u32ChnId);
                goto RETURN_RUNNING_TASK;
            case E_MI_VENC_IMPL_TASK_DROP:
                s32Ret = MI_VENC_DRVCFG_MhalVencEncodeCancel(pstDevRes->u32DevId, pstChnRes->u32ChnId);
                if (s32Ret)
                {
                    DBG_WRN(1872, "dev%u chn%u cancel fail\n", pstDevRes->u32DevId, u32ChnId);
                }
                pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_DROP;
                goto RETURN_DROP_TASK;
            default:
                DBG_ERR(1880, "dev%u chn%u CheckInstanceStatus[%u]\n", pstDevRes->u32DevId, u32ChnId, stCheckStatus.eInstanceStatus);
                pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_DROP;
                goto RETURN_DROP_TASK;
        }
    }
    else
    {
        DBG_ERR(1890, "dev%u chn%u CheckInstanceStatus err:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
        pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_DROP;
        goto RETURN_DROP_TASK;
    }

RECOVER_TASK:
    if (!MI_VENC_DEBUG_IsProcfsEnableRecover(pstDevRes->u32DevId))
    {
        DBG_WRN(1898, "dev%u chn%u wait process done MillsecAfterTaskEnqueued[%llu, %llu]\n", pstDevRes->u32DevId, u32ChnId, u64RunningMillsec,
                u64MillsecAfterTaskEnqueued);
        goto RETURN_RUNNING_TASK;
    }
    MI_VENC_DEBUG_DumpMhalRegWhenHang(pstDevRes->u32DevId);
    pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_RECOVER;

RETURN_DROP_TASK:
    if (pstTaskInfo->bOutputEs && !pstDevRes->bBspRingEnable)
    {
        s32Ret = g_miSysInternalApis.mi_sys_RingPoolCancelUnFinishedTailRecord(pstTaskInfo->handle, &pstTaskInfo->stNextFreeSpace, 0, 0);
        if (s32Ret)
        {
            DBG_ERR(1915, "dev%u chn%u CannelTailRecord ret=%d\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
        }
    }
    MI_VENC_DEBUG_DelBufferFullRecord(pstDevRes->u32DevId, u32ChnId);
    eTaskStatus = E_MI_SYS_TASK_DROP;

RETURN_NORMAL:
    pstChnRes->eLastCheckInTaskStatus[pstTaskInfo->u8EntryIdx]            = eTaskStatus;
    pstChnRes->u32LastCheckInTaskStatusSeqNumber[pstTaskInfo->u8EntryIdx] = pstTaskInfo->u32OutputYuvSequenceNumber;
    CamOsMutexUnlock(&pstChnRes->stMutexLock);
    MI_VENC_DEV_UNLOCK(pstDevRes);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_CHECK);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_CHECK_TO_DEQUEUE);
    MI_VENC_INFO(1932, "ms[%lld] dev%u chn%u eTaskStatus:%u\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, pstChnRes->u32ChnId, eTaskStatus);
    return eTaskStatus;

RETURN_RUNNING_TASK:
    MI_VENC_UTIL_RecSw(&pstChnRes->stFps1s, 1, 0);
    MI_VENC_UTIL_RecSw(&pstChnRes->stFps10s, 1, 0);
    MI_VENC_UTIL_RecSw(&pstChnRes->stFpsGop, 1, 0);
    eTaskStatus = E_MI_SYS_TASK_RUNING;
    goto RETURN_NORMAL;

RETURN_DONE_TASK:
    pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_DONE;
    eTaskStatus            = E_MI_SYS_TASK_DONE;
    goto RETURN_NORMAL;
}

static MI_S32 _MI_VENC_PASS_AbortFrame(MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_S32  s32Ret   = MI_SUCCESS;
    MI_BOOL u8IsH26x = mi_venc_impl_IsH26xDevice(pstChnRes->pstDevRes->u32DevId);

    DBG_WRN(1956, "dev%u chn%u discard, generate next GOP.SuperFrmMode:%u IFrmBitsThr:%u PFrmBitsThr:%u\n", pstChnRes->pstDevRes->u32DevId,
            pstChnRes->u32ChnId, pstChnRes->stSuperFrame.eSuperFrmMode, pstChnRes->stSuperFrame.u32SuperIFrmBitsThr,
            pstChnRes->stSuperFrame.u32SuperPFrmBitsThr);
    if (u8IsH26x)
    {
        pstChnRes->bRequestIdr = TRUE;
    }
    if (pstChnRes->stFLCtx.u8AbortCnt < g_stMiVencModParam.discard_max_cnt)
    {
        pstChnRes->stFLCtx.u8AbortCnt++;
    }
    return s32Ret;
}

mi_sys_TaskStatus_e MI_VENC_PASS_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    mi_sys_TaskStatus_e        eTaskStatus = E_MI_SYS_TASK_DROP;
    MI_S32                     s32Ret;
    MI_U32                     u32ChnId;
    MI_VENC_CORE_ChnRes_t *    pstChnRes;
    MI_VENC_CORE_DevRes_t *    pstDevRes = (MI_VENC_CORE_DevRes_t *)pUsrData;
    MI_VENC_IMPL_EncResult_t   stEncResult;
    MI_VENC_CORE_TaskInfo_t *  pstTaskInfo = NULL;
    MI_S32                     s32DevTaskCnt;
    MI_U32                     u32ResetTry;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb;
    MI_VENC_IMPL_CheckStatus_t stCheckStatus;

    s32Ret = _MI_VENC_PASS_CheckInputTaskParam(pstMHALCMDQ, pstInputTask, pstDevRes, pstDevRes);
    if (s32Ret)
    {
        DBG_ERR(1987, "Invalid InputParam 0x%x\n", s32Ret);
        return E_MI_SYS_TASK_DROP;
    }
    u32ChnId    = pstInputTask->u16ChnId;
    pstChnRes   = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId, u32ChnId);
    pstHalDevCb = pstDevRes->pstHalDevCb;
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_CHECK_TO_DEQUEUE);
    MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_DEQUEUE_TO_DEQUEUE);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_DEQUEUE);
    MI_VENC_DEV_LOCK(pstDevRes);
    CamOsMutexLock(&pstChnRes->stMutexLock);
    pstTaskInfo = _MI_VENC_PASS_GetFirstTaskInfo(pstChnRes);
    if (!pstTaskInfo)
    {
        CamOsMutexUnlock(&pstChnRes->stMutexLock);
        MI_VENC_DEV_UNLOCK(pstDevRes);
        DBG_ERR(2014, "dev%u chn%u pstTaskInfo NULL\n", pstDevRes->u32DevId, u32ChnId);
        return E_MI_SYS_TASK_DROP;
    }
    if (pstChnRes->bStart != TRUE)
    {
        MI_VENC_INFO(2005, "ms[%lld] dev%u chn%u stop\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, u32ChnId);
        pstChnRes->u8ProcDropOutputPos = 1;
        goto RETURN_DROP_TASK;
    }
    if (pstTaskInfo->bFlushCmd == TRUE)
    {
        CamOsMemset(&stEncResult, 0, sizeof(stEncResult));
        stEncResult.pstTaskInfo = pstTaskInfo;
        MI_VENC_DRVCFG_MhalVencEncDone(pstDevRes->u32DevId, pstChnRes->u32ChnId, &stEncResult);
        pstTaskInfo->bFlushCmd = FALSE;
        pstChnRes->bFlushCmd   = FALSE;
        CamOsAtomicDecReturn(&pstChnRes->stAtomTaskCnt);
        CamOsAtomicDecReturn(&pstDevRes->stAtomTaskCnt);
        MI_VENC_CORE_PutTaskInfo(pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo);
        CamOsMutexUnlock(&pstChnRes->stMutexLock);
        MI_VENC_DEV_UNLOCK(pstDevRes);
        return E_MI_SYS_TASK_DROP;
    }
    if (pstTaskInfo->eBufState == E_MI_VENC_BUFSTATE_RECOVER || pstDevRes->bSmallReset == TRUE || pstDevRes->bBigReset == TRUE
        || pstDevRes->bCmdqReset == TRUE)
    {
        DBG_WRN(2036,
                "dev%u chn%u eBufState:%u InCnt:%u OutCnt:%u IsrCnt:[Done%u bufFull%u sliceDone%u ringFull%u reenc%u timeout%u other%u "
                "total%u]\n",
                pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo->eBufState, pstChnRes->u32InFrameCnt, pstChnRes->u32OutFrameCnt,
                pstDevRes->u32FrmDoneIsrCnt, pstDevRes->u32BufFullIsrCnt, pstDevRes->u32SliceDoneIsrCnt, pstDevRes->u32RingFullIsrCnt,
                pstDevRes->u32ReEncIsrCnt, pstDevRes->u32HwTimeoutIsrCnt, pstDevRes->u32OtherIsrCnt, pstDevRes->u32IsrCnt);
        if (mi_venc_impl_IsH26xDevice(pstDevRes->u32DevId))
        {
            if (pstDevRes->bBigReset == TRUE)
            {
                pstChnRes->u8ProcDropOutputPos = 3;
                goto RETURN_DROP_TASK;
            }
        }
        else if (pstDevRes->bCmdqReset == TRUE)
        {
            MI_VENC_CORE_TaskInfo_t *pstTaskInfoTmp =
                CAM_OS_LIST_ENTRY(pstDevRes->list_head_task_info_of_device.pPrev, MI_VENC_CORE_TaskInfo_t, list_entry_task_info_of_device);

            if (pstTaskInfo == pstTaskInfoTmp)
            {
                pstDevRes->bCmdqReset = FALSE;
                DBG_WRN(2065, "dev%u chn%u cmdq recover sucess\n", pstDevRes->u32DevId, u32ChnId);
            }
            pstChnRes->u8ProcDropOutputPos = 4;
            goto RETURN_DROP_TASK;
        }
    }
    {
        MI_VENC_CORE_TaskInfo_t *pos, *n;
        MI_BOOL                  bAfterCurrentTask = FALSE;

        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pos, n, &pstDevRes->list_head_task_info_of_device, list_entry_task_info_of_device)
        {
            if (pos == pstTaskInfo)
            {
                bAfterCurrentTask = TRUE;
            }
            else if (bAfterCurrentTask)
            {
                CamOsGetMonotonicTime(&pos->stEnqueTime);
            }
        }
    }
    CamOsMemset(&stCheckStatus, 0, sizeof(stCheckStatus));
    if (MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId))
    {
        stCheckStatus.pstTaskInfo = pstTaskInfo;
        pstDevRes->pstHalDevCb->CheckInstanceStatus(pstChnRes->hInst, &stCheckStatus);
    }
    CamOsMemset(&stEncResult, 0, sizeof(stEncResult));
    stEncResult.pstTaskInfo   = pstTaskInfo;
    s32Ret                    = MI_VENC_DRVCFG_MhalVencEncDone(pstDevRes->u32DevId, pstChnRes->u32ChnId, &stEncResult);
    pstChnRes->u32PicNumIntra = stEncResult.stFrameInfo.u32IntraCount;
    pstChnRes->u32PicNumMerge = stEncResult.stFrameInfo.u32MergeCount;
    pstChnRes->u32PicNumSkip  = stEncResult.stFrameInfo.u32SkipCount;
    if ((pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING || pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        && !pstChnRes->pstPrevChnRes)
    {
        if (stEncResult.stFrameInfo.u32DropCnt)
        {
            pstChnRes->u8SclFrmIdx    = stEncResult.stFrameInfo.u8SclFrmIdx;
            pstChnRes->u32MhalDropCnt = stEncResult.stFrameInfo.u32DropCnt;
        }
        pstChnRes->u16MhalRingLastEncEntryGlobalSeqIdxFromScl = stEncResult.stFrameInfo.u16RingLastEncEntryGlobalSeqIdxFromScl;
        MI_VENC_INFO(2118, "ms[%lld] dev%u chn%u mhal return dropcnt: %u, scl working frmidx: %u/%u\n", MI_VENC_BOOT_TIME_MS(),
                     pstDevRes->u32DevId, u32ChnId, pstChnRes->u32MhalDropCnt, pstChnRes->u8SclFrmIdx,
                     pstChnRes->u16MhalRingLastEncEntryGlobalSeqIdxFromScl);
        pstChnRes->bSeqIdxDropEnable = TRUE;
    }
    if (pstTaskInfo->bOutputEs && mi_venc_impl_IsH26xDevice(pstDevRes->u32DevId) && !stEncResult.u8MhalOutputEs)
    {
        pstTaskInfo->bOutputEs              = FALSE;
        pstChnRes->bLastTaskBspRingOverflow = TRUE;
    }
    if (pstTaskInfo->bOutputEs)
    {
        if (MI_VENC_CORE_IsSuperFrame(pstDevRes->u32DevId, pstChnRes->u32ChnId, &stEncResult))
        {
            _MI_VENC_PASS_AbortFrame(pstChnRes);
            if (pstDevRes->bBspRingEnable)
            {
                MI_VENC_CORE_DropBspRingRecord(pstDevRes, pstChnRes, pstTaskInfo, &stEncResult);
            }
            if (MI_VENC_CORE_IsJpegDevice(pstChnRes->pstDevRes->u32DevId) && pstChnRes->stSuperFrame.eSuperFrmMode == E_MI_VENC_SUPERFRM_REENCODE
                && pstChnRes->stFLCtx.u8AbortCnt < g_stMiVencModParam.discard_max_cnt && pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE)
            {
                goto RETURN_REWIND_TASK;
            }
            pstChnRes->u8ProcDropOutputPos = 8;
            goto RETURN_DROP_TASK;
        }
        if (MI_VENC_CORE_IsFrameLost(pstDevRes->u32DevId, pstChnRes->u32ChnId, &stEncResult))
        {
            if (pstChnRes->stFrameLost.eFrmLostMode == E_MI_VENC_FRMLOST_NORMAL)
            {
                pstChnRes->bRequestIdr         = TRUE;
                pstChnRes->u8ProcDropOutputPos = 9;
                goto RETURN_DROP_TASK;
            }
            else if (pstChnRes->stFrameLost.eFrmLostMode == E_MI_VENC_FRMLOST_PSKIP)
            {
                pstChnRes->bForceSkip = TRUE;
            }
        }
        else
        {
            pstChnRes->stFLCtx.u8AbortCnt = 0;
        }
    }
    if (s32Ret || pstTaskInfo->eBufState == E_MI_VENC_BUFSTATE_DROP || pstTaskInfo->eBufState == E_MI_VENC_BUFSTATE_BUF_OVERRIDE
        || pstTaskInfo->eBufState == E_MI_VENC_BUFSTATE_RECOVER || stEncResult.eStatus == E_MI_VENC_IMPL_RESULT_INPUT_RING_OVERFLOW
        || stEncResult.eStatus == E_MI_VENC_IMPL_RESULT_REQUSET_I || stEncResult.eStatus == E_MI_VENC_IMPL_RESULT_DROP
        || stEncResult.eStatus == E_MI_VENC_IMPL_RESULT_DROP_BSP_OVERFLOW
        || (pstDevRes->bSmallReset == TRUE && stCheckStatus.eInstanceStatus != E_MI_VENC_IMPL_TASK_DONE))
    {
        MI_VENC_KMSG(2199, "ms[%lld] drop task  dev%u chn%u eBufState:%u eStatus:%d bSmallReset:%u status %d s32Ret:0x%x\n",
                     MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, u32ChnId, pstTaskInfo->eBufState, stEncResult.eStatus,
                     pstDevRes->bSmallReset, stCheckStatus.eInstanceStatus, s32Ret);
        if (mi_venc_impl_IsH26xDevice(pstDevRes->u32DevId) && stEncResult.eStatus != E_MI_VENC_IMPL_RESULT_INPUT_RING_OVERFLOW
            && stEncResult.eStatus != E_MI_VENC_IMPL_RESULT_DROP)
        {
            pstChnRes->bRequestIdr = TRUE;
        }
        if (stEncResult.eStatus == E_MI_VENC_IMPL_RESULT_DROP_BSP_OVERFLOW)
        {
            pstChnRes->bLastTaskBspRingOverflow = TRUE;
        }
        if (stEncResult.eStatus == E_MI_VENC_IMPL_RESULT_INPUT_RING_OVERFLOW)
        {
            pstDevRes->bRingOverflowForSubStream = TRUE;
        }
        pstChnRes->u8ProcDropOutputPos = 5;
        goto RETURN_DROP_TASK;
    }
    if (pstTaskInfo->bOutputYuv)
    {
        pstChnRes->u32OutYuvCnt++;
    }
    if (pstTaskInfo->bOutputEs)
    {
        if (pstChnRes->bRequestIdrInstant == TRUE)
        {
            if (stEncResult.stFrameInfo.eRefType == E_MI_VENC_IMPL_REF_TYPE_BASE_IDR)
            {
                pstChnRes->bRequestIdrInstant = FALSE;
            }
            else
            {
                if (pstDevRes->bBspRingEnable)
                {
                    MI_VENC_CORE_DropBspRingRecord(pstDevRes, pstChnRes, pstTaskInfo, &stEncResult);
                }
                if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE && !pstChnRes->pstPrevChnRes
                    && CamOsAtomicRead(&pstChnRes->stAtomTaskCnt) == 1)
                {
                    pstChnRes->u8ProcRewindPos = 5;
                    goto RETURN_REWIND_TASK;
                }
                pstChnRes->u8ProcDropOutputPos = 6;
                goto RETURN_DROP_TASK;
            }
        }
        MI_VENC_CORE_ProcessTaskDone(pstDevRes->u32DevId, u32ChnId, pstInputTask, &stEncResult);
        if (MI_VENC_DEBUG_IsDropOutputTask(pstDevRes->u32DevId, pstChnRes->u32ChnId) == TRUE)
        {
            MI_VENC_CORE_ClearRingPoolRecords(pstDevRes->u32DevId, u32ChnId, FALSE);
            pstChnRes->u8ProcDropOutputPos = 10;
            goto RETURN_DROP_TASK;
        }
        if (pstTaskInfo->bOutputEs)
        {
            pstChnRes->u32OutFrameCnt++;
            pstChnRes->stMapInfo.s8BufIdxForUsr = pstTaskInfo->s8CurMapInfoBufIdx;
        }
        if (pstChnRes->u32OutFrameCnt == 1)
        {
            g_miSysInternalApis.mi_sys_RecodeTimeStamp(2309, "VENC_FirstFrameDone");
        }
        MI_VENC_DEBUG_DumpInputBufIfOutputRaised(pstDevRes->u32DevId, u32ChnId, &stEncResult);
        pstChnRes->u32PrevSize = stEncResult.u32OutputBufUsed;
    }
    eTaskStatus = E_MI_SYS_TASK_DONE;

RETURN_NORMAL:
    pstChnRes->u32OutTotalCnt++;
    if (pstTaskInfo->pstLastCustMapHwUse)
    {
        pstTaskInfo->pstLastCustMapHwUse->u8HwUseCnt--;
    }
    {
        MI_BOOL bRgnEnable = pstDevRes->stExtraCaps.bGopSupport;

        if (bRgnEnable && (mi_venc_impl_IsH26xDevice(pstDevRes->u32DevId) || pstMHALCMDQ))
        {
            MI_VENC_RGN_NotifyFrameDone(pstChnRes, pstChnRes->bRgnNeedReset, pstInputTask);
            pstChnRes->bRgnNeedReset = FALSE;
        }
    }
    if (pstChnRes->u32OutFrameCnt + pstChnRes->u32OutDropCnt >= pstChnRes->u32MaxStrmCnt && pstChnRes->hRingPoolHandle
        && pstChnRes->htmpRingPoolHandle && !pstChnRes->b2PoolExistandSwitchedto2nd)
    {
        MI_SYS_RINGPOOL_HANDLE hRingPoolHandle;
        MI_VENC_IMPL_Buffer_t  stOutputEsRringBuf;

        hRingPoolHandle                                    = pstChnRes->hRingPoolHandle;
        pstChnRes->hRingPoolHandle                         = pstChnRes->htmpRingPoolHandle;
        pstChnRes->htmpRingPoolHandle                      = hRingPoolHandle;
        pstChnRes->b2PoolExistandSwitchedto2nd             = TRUE;
        pstChnRes->u32MaxStrmCnt                           = pstChnRes->u32NextPoolMaxStrmCnt;
        stOutputEsRringBuf                                 = pstChnRes->stVencInternalBuf.stOutputEsRringBuf;
        pstChnRes->stVencInternalBuf.stOutputEsRringBuf    = pstChnRes->stVencInternalBuf.stTmpOutputEsRringBuf;
        pstChnRes->stVencInternalBuf.stTmpOutputEsRringBuf = stOutputEsRringBuf;
        if (pstChnRes->u8JpeIfbcEnable)
        {
            pstChnRes->u32SetParam |= MI_VENC_PARAM_IFBC;
        }
        if (!pstChnRes->u32OutFrameCnt)
        {
            DBG_WRN(2386, "dev%u chn%u Preload enabel but with 0 frames u32OutDropCnt:%d\n", pstDevRes->u32DevId, u32ChnId,
                     pstChnRes->u32OutDropCnt);
            pstChnRes->bPreLoadPoolIdle = TRUE;
        }
    }
    MI_VENC_CORE_PeekFreeTempRingPool(pstChnRes);
    CamOsAtomicDecReturn(&pstChnRes->stAtomTaskCnt);
    CamOsAtomicDecReturn(&pstDevRes->stAtomTaskCnt);
    CamOsTimerModify(&pstChnRes->monitor_timer, MI_VENC_MONITOR_TIMEOUT);
    pstChnRes->eLastDequeInTaskStatus[pstTaskInfo->u8EntryIdx]            = eTaskStatus;
    pstChnRes->u32LastDequeInTaskStatusSeqNumber[pstTaskInfo->u8EntryIdx] = pstTaskInfo->u32OutputYuvSequenceNumber;
    MI_VENC_CORE_PutTaskInfo(pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo);
    CamOsMutexUnlock(&pstChnRes->stMutexLock);
    MI_VENC_DEV_UNLOCK(pstDevRes);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_DEQUEUE);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_OUT);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_PREPARE_TO_DEQUEUE);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_DEQUEUE_TO_PREPARE);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_ENQUEUE_TO_DEQUEUE);
    MI_VENC_INFO(2417, "ms[%lld] dev%u chn%u eTaskStatus:%u\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, pstChnRes->u32ChnId, eTaskStatus);
    return eTaskStatus;

RETURN_DROP_TASK:
    if (pstTaskInfo->bOutputEs && !pstDevRes->bBspRingEnable)
    {
        s32Ret = g_miSysInternalApis.mi_sys_RingPoolCancelUnFinishedTailRecord(pstTaskInfo->handle, &pstTaskInfo->stNextFreeSpace, 0, 0);
        if (s32Ret)
        {
            DBG_ERR(2428, "dev%u chn%u CannelTailRecord err:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
        }
    }
    s32DevTaskCnt = CamOsAtomicRead(&pstDevRes->stAtomTaskCnt);
    if (s32DevTaskCnt > 0 && (pstDevRes->bSmallReset == TRUE || pstDevRes->bBigReset == TRUE))
    {
        MI_VENC_IMPL_Reset_t stReset = {.u8ForceTimeout = FALSE, .eResetResult = 0};

        pstChnRes->bRgnNeedReset = TRUE;
        if (pstDevRes->bSmallReset == TRUE || (s32DevTaskCnt == 1 && pstDevRes->bBigReset == TRUE))
        {
            if (mi_venc_impl_IsH26xDevice(pstDevRes->u32DevId))
            {
                if (s32DevTaskCnt == 1 && pstDevRes->bBigReset == TRUE)
                {
                    MI_VENC_CORE_StreamOffAllChannel(pstDevRes, pstChnRes);
                }
                for (u32ResetTry = 0; pstHalDevCb->DevReset && u32ResetTry < MI_VENC_RESET_TRY_CNT; u32ResetTry++)
                {
                    s32Ret = pstHalDevCb->DevReset(pstDevRes->hHalDev, &stReset);
                    if (!s32Ret)
                    {
                        break;
                    }
                    DBG_ERR(2471, "unable to reset HW, error code:0x%x, try again\n", s32Ret);
                    CamOsMsSleep(MI_VENC_RESET_RETRY_WAIT_MS);
                    pstChnRes->u8ProcDropOutputPos = 11;
                }
                if (s32DevTaskCnt == 1 && pstDevRes->bBigReset == TRUE)
                {
                    MI_VENC_CORE_StreamOnAllChannel(pstDevRes, pstChnRes);
                    pstDevRes->bBigReset = FALSE;
                }
                DBG_WRN(2487, "dev%u 26x recover sucess Result:%d\n", pstDevRes->u32DevId, stReset.eResetResult);
            }
            if (pstDevRes->bSmallReset == TRUE)
            {
                MI_VENC_KMSG(2497, "ms[%lld] dev%u chn%u small recover sucess\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, u32ChnId);
                pstDevRes->bSmallReset = FALSE;
            }
        }
        pstDevRes->bHasReset = TRUE;
    }
    pstChnRes->u32OutDropCnt++;
    eTaskStatus = E_MI_SYS_TASK_DROP;
    goto RETURN_NORMAL;

RETURN_REWIND_TASK:
    if (pstTaskInfo->bOutputEs && !pstDevRes->bBspRingEnable)
    {
        s32Ret = g_miSysInternalApis.mi_sys_RingPoolCancelUnFinishedTailRecord(pstTaskInfo->handle, &pstTaskInfo->stNextFreeSpace, 0, 0);
        if (s32Ret)
        {
            DBG_ERR(2514, "dev%u chn%u CannelTailRecord err:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
        }
    }
    pstChnRes->u32ReEncCnt++;
    eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
    goto RETURN_NORMAL;
}

mi_sys_TaskStatus_e MI_VENC_PASS_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                       MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_U32                 u32ChnId;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_VENC_CORE_DevRes_t *pstDevRes = (MI_VENC_CORE_DevRes_t *)pUsrData;
    MI_S32                 s32Ret;
    MI_U32                 u32TaskIndex;
    mi_sys_TaskStatus_e    eLastCheckInTaskStatus = E_MI_SYS_TASK_DONE;

    s32Ret = _MI_VENC_PASS_CheckOutputTaskParam(pstMHALCMDQ, pstOutputTask, pstDevRes, pstDevRes);
    if (s32Ret)
    {
        DBG_ERR(2537, "Invalid InputParam 0x%x\n", s32Ret);
        return E_MI_SYS_TASK_DROP;
    }
    u32ChnId  = pstOutputTask->u16ChnId;
    pstChnRes = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId, u32ChnId);
    if (pstOutputTask->pastOutputPortBufInfo[0])
    {
        for (u32TaskIndex = 0; u32TaskIndex < pstChnRes->u8MaxTaskCnt; u32TaskIndex++)
        {
            if (pstOutputTask->pastOutputPortBufInfo[0]->u32SequenceNumber == pstChnRes->u32LastCheckInTaskStatusSeqNumber[u32TaskIndex])
            {
                eLastCheckInTaskStatus = pstChnRes->eLastCheckInTaskStatus[u32TaskIndex];
            }
        }
    }
    MI_VENC_INFO(2559, "ms[%lld] dev%u chn%u eTaskStatus:%u\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, pstChnRes->u32ChnId,
                 eLastCheckInTaskStatus);
    return eLastCheckInTaskStatus;
}

mi_sys_TaskStatus_e MI_VENC_PASS_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                   void *pUsrData)
{
    MI_U32                 u32ChnId;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_VENC_CORE_DevRes_t *pstDevRes = (MI_VENC_CORE_DevRes_t *)pUsrData;
    MI_S32                 s32Ret;
    MI_U32                 u32TaskIndex;
    mi_sys_TaskStatus_e    eLastCheckInTaskStatus = E_MI_SYS_TASK_DONE;

    s32Ret = _MI_VENC_PASS_CheckOutputTaskParam(pstMHALCMDQ, pstOutputTask, pstDevRes, pstDevRes);
    if (s32Ret)
    {
        DBG_ERR(2579, "Invalid InputParam 0x%x\n", s32Ret);
        return E_MI_SYS_TASK_DROP;
    }
    u32ChnId  = pstOutputTask->u16ChnId;
    pstChnRes = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId, u32ChnId);
    if (pstOutputTask->pastOutputPortBufInfo[0])
    {
        for (u32TaskIndex = 0; u32TaskIndex < pstChnRes->u8MaxTaskCnt; u32TaskIndex++)
        {
            if (pstOutputTask->pastOutputPortBufInfo[0]->u32SequenceNumber == pstChnRes->u32LastDequeInTaskStatusSeqNumber[u32TaskIndex])
            {
                eLastCheckInTaskStatus = pstChnRes->eLastDequeInTaskStatus[u32TaskIndex];
            }
        }
    }
    MI_VENC_INFO(2600, "ms[%lld] dev%u chn%u eTaskStatus:%u\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, pstChnRes->u32ChnId,
                 eLastCheckInTaskStatus);
    return eLastCheckInTaskStatus;
}

MI_BOOL MI_VENC_PASS_NeedIndividualWorkThread(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 *pu32DummySyncRegAddr, void *pUsrData)
{
    MI_BOOL                bRet      = FALSE;
    MI_VENC_CORE_DevRes_t *pstDevRes = (MI_VENC_CORE_DevRes_t *)pUsrData;

    if (mi_venc_impl_IsH26xDevice(pstDevRes->u32DevId))
    {
        bRet = TRUE;
        goto OUT;
    }
    if (CamOsAtomicRead(&pstDevRes->stAtomNumRealtimeBind))
    {
        goto OUT;
    }
    bRet = !CamOsAtomicRead(&pstDevRes->stAtomRingMode);

OUT:
    return bRet;
}

static MI_VENC_CORE_ChnRes_t *_MI_VENC_PASS_LockBindChn(mi_sys_BindChnPort_t *pstChnPort)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(pstChnPort->u8DevId, pstChnPort->u16ChnId);

    if (!pstChnRes)
    {
        return NULL;
    }
    CamOsMutexLock(&pstChnRes->stMutexLock);
    if (!pstChnRes->bCreate)
    {
        CamOsMutexUnlock(&pstChnRes->stMutexLock);
        return NULL;
    }
    return pstChnRes;
}

MI_S32 MI_VENC_PASS_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                                 mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                                 void *pUsrData)
{
    MI_S32                 s32Ret = MI_SUCCESS;
    MI_VENC_CORE_DevRes_t *pstDevRes;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_S32                 s32NumRealtimeBind;

    if (!pstPortBindCaps)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    pstPortBindCaps->u16ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    if (pstChnCurInputPort->u16ChnId >= MI_VENC_MAX_CHN_NUM)
    {
        DBG_ERR(2653, "chn%u invalid\n", pstChnCurInputPort->u16ChnId);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstDevRes = MI_VENC_CORE_GetDevResHandle(pstChnCurInputPort->u8DevId);
    MI_VENC_DEV_LOCK(pstDevRes);
    pstChnRes = _MI_VENC_PASS_LockBindChn(pstChnCurInputPort);
    if (!pstChnRes)
    {
        MI_VENC_DEV_UNLOCK(pstDevRes);
        DBG_WRN(2658, "dev%u chn%u is not created\n", pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId);
        return MI_ERR_VENC_UNEXIST;
    }
    if (pstChnRes->pstDevRes->stExtraCaps.bInputRingSupport)
    {
        if (pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_SCL || pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_VENC)
        {
            pstPortBindCaps->u16ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_HW_RING;
        }
    }
    if (pstChnRes->pstDevRes->stExtraCaps.bInputRealtimeSupport)
    {
        if (pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_SCL || pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_VENC)
        {
            if (MI_VENC_CORE_IsJpegDevice(pstChnRes->pstDevRes->u32DevId))
            {
                s32NumRealtimeBind = CamOsAtomicRead(&pstChnRes->pstDevRes->stAtomNumRealtimeBind);
                if (s32NumRealtimeBind == 0
                    || (s32NumRealtimeBind > 0 && pstChnPeerOutputPort->u8DevId == pstChnRes->pstDevRes->u32RealtimeBindDevId
                        && pstChnPeerOutputPort->u8PortId == pstChnRes->pstDevRes->u32RealtimeBindPortId))
                {
                    pstPortBindCaps->u16ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_REALTIME;
                }
            }
            else
            {
                pstPortBindCaps->u16ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_REALTIME;
            }
        }
    }
    CamOsMutexUnlock(&pstChnRes->stMutexLock);
    MI_VENC_DEV_UNLOCK(pstDevRes);
    return s32Ret;
}

MI_S32 MI_VENC_PASS_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                                  mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                                  void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (!pstPortBindCaps)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    pstPortBindCaps->u16ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_REALTIME | E_MI_SYS_BIND_TYPE_HW_RING;
    pstPortBindCaps->u16ExtSupportedParallelBindMode =
        E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_REALTIME | E_MI_SYS_BIND_TYPE_HW_RING;
    return s32Ret;
}

MI_S32 MI_VENC_PASS_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                    mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_S32                     s32Ret = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t *    pstChnRes;
    MI_S32                     s32NumRealtimeBind;
    MI_SYS_BindType_e          eBindType;
    MI_VENC_CORE_DevRes_t *    pstDevRes;
    MI_VENC_CORE_ChnRes_t *    pstPrevChnRes;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb;
    MI_BOOL                    bRealtimeCounted = FALSE;
    MI_BOOL                    bRingCounted     = FALSE;

    if (pstChnCurInputPort->u16ChnId >= MI_VENC_MAX_CHN_NUM)
    {
        DBG_ERR(2762, "chn%u invalid\n", pstChnCurInputPort->u16ChnId);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstDevRes = MI_VENC_CORE_GetDevResHandle(pstChnCurInputPort->u8DevId);
    MI_VENC_DEV_LOCK(pstDevRes);
    pstChnRes = _MI_VENC_PASS_LockBindChn(pstChnCurInputPort);
    if (!pstChnRes)
    {
        MI_VENC_DEV_UNLOCK(pstDevRes);
        DBG_WRN(2767, "dev%u chn%u is not created\n", pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId);
        return MI_ERR_VENC_UNEXIST;
    }
    pstHalDevCb = pstDevRes->pstHalDevCb;
    if (!pstHalDevCb)
    {
        DBG_ERR(2772, "%s null ptr\n", "pstHalDevCb");
        CamOsMutexUnlock(&pstChnRes->stMutexLock);
        MI_VENC_DEV_UNLOCK(pstDevRes);
        return MI_ERR_VENC_NULL_PTR;
    }
    eBindType          = pstBindSetting->u16BindMode;
    s32NumRealtimeBind = CamOsAtomicRead(&pstChnRes->pstDevRes->stAtomNumRealtimeBind);
    if (s32NumRealtimeBind == 0)
    {
        if (eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            pstChnRes->pstDevRes->u32RealtimeBindDevId  = pstChnPeerOutputPort->u8DevId;
            pstChnRes->pstDevRes->u32RealtimeBindPortId = pstChnPeerOutputPort->u8PortId;
            CamOsAtomicIncReturn(&pstChnRes->pstDevRes->stAtomNumRealtimeBind);
            bRealtimeCounted = TRUE;
        }
    }
    else if (s32NumRealtimeBind > 0)
    {
        if (eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            CamOsAtomicIncReturn(&pstChnRes->pstDevRes->stAtomNumRealtimeBind);
            bRealtimeCounted = TRUE;
        }
    }
    if (pstChnRes->stSuperFrame.eSuperFrmMode == E_MI_VENC_SUPERFRM_REENCODE && eBindType != E_MI_SYS_BIND_TYPE_FRAME_BASE)
    {
        MI_VENC_IMPL_FrameCfg_t stFrameCfg;

        CamOsMemset(&stFrameCfg, 0, sizeof(stFrameCfg));
        if (pstHalDevCb->SetFrameConfig)
        {
            s32Ret = pstHalDevCb->SetFrameConfig(pstChnRes->hInst, &stFrameCfg);
        }
        CamOsMemset(&pstChnRes->stSuperFrame, 0, sizeof(pstChnRes->stSuperFrame));
        DBG_WRN(2826, "don't support super frame re-encode in hw ring mdoe\n");
    }
    if (eBindType == E_MI_SYS_BIND_TYPE_HW_RING
        && (MI_VENC_CORE_IsJpegDevice(pstChnPeerOutputPort->u8DevId) || MI_VENC_CORE_IsJpegDevice(pstChnCurInputPort->u8DevId)))
    {
        DBG_ERR(2839, "jpeg device don't support ring bind\n");
        goto RETURN_FAILED;
    }
    if (mi_venc_impl_IsH26xDevice(pstChnCurInputPort->u8DevId)
        && (eBindType == E_MI_SYS_BIND_TYPE_HW_RING || eBindType == E_MI_SYS_BIND_TYPE_REALTIME))
    {
        if ((pstChnRes->u32SetParam & MI_VENC_PARAM_CROP) || pstChnRes->stCrop.bEnable)
        {
            DBG_ERR(2971, "dev%u chn%u don't support crop in bindtype:%u\n", pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId,
                    eBindType);
            goto RETURN_FAILED;
        }
        if (pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_SCL)
        {
            MI_VENC_IMPL_InputMode_e eInputMode = E_MI_VENC_IMPL_INPUT_NORMAL;

            if (((CamOsAtomicRead(&pstDevRes->stAtomNumExtraRealtimeBind) || CamOsAtomicRead(&pstDevRes->stAtomNumInternalRealtimeBind))
                 && eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
                || ((CamOsAtomicRead(&pstDevRes->stAtomNumExtraHwRingBind) || CamOsAtomicRead(&pstDevRes->stAtomNumInternalHwRingBind))
                    && eBindType == E_MI_SYS_BIND_TYPE_REALTIME))
            {
                DBG_ERR(2862, "dev%u chn%u allready bind without type 0x%x\n", pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId,
                        eBindType);
                goto RETURN_FAILED;
            }
            if (CamOsAtomicRead(&pstDevRes->stAtomRingMode) > 0
                && (pstChnPeerOutputPort->eModId != pstDevRes->stChnPeerOutputPort.eModId
                    || pstChnPeerOutputPort->u8DevId != pstDevRes->stChnPeerOutputPort.u8DevId
                    || pstChnPeerOutputPort->u8PassId != pstDevRes->stChnPeerOutputPort.u8PassId
                    || pstChnPeerOutputPort->u8PortId != pstDevRes->stChnPeerOutputPort.u8PortId
                    || (pstDevRes->u64SclRingChnBitmap & (1ULL << pstChnPeerOutputPort->u16ChnId))))
            {
                DBG_ERR(2875,
                        "need to hw ring with same device, cur:mod%u dev%u chn%u pass%u port%u prev:mod%u dev%u chn%u pass%u port%u  "
                        "SclRingChnBitmap:%llx\n",
                        pstChnPeerOutputPort->eModId, pstChnPeerOutputPort->u8DevId, pstChnPeerOutputPort->u16ChnId,
                        pstChnPeerOutputPort->u8PassId, pstChnPeerOutputPort->u8PortId, pstDevRes->stChnPeerOutputPort.eModId,
                        pstDevRes->stChnPeerOutputPort.u8DevId, pstDevRes->stChnPeerOutputPort.u16ChnId,
                        pstDevRes->stChnPeerOutputPort.u8PassId, pstDevRes->stChnPeerOutputPort.u8PortId, pstDevRes->u64SclRingChnBitmap);
                goto RETURN_FAILED;
            }
            if (eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
            {
                CamOsAtomicIncReturn(&pstChnRes->pstDevRes->stAtomNumExtraHwRingBind);
                eInputMode = E_MI_VENC_IMPL_INPUT_RING;
            }
            else if (eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
            {
                CamOsAtomicIncReturn(&pstChnRes->pstDevRes->stAtomNumExtraRealtimeBind);
                eInputMode = E_MI_VENC_IMPL_INPUT_RELTIME;
            }
            if (pstHalDevCb->SetInputMode)
            {
                pstHalDevCb->SetInputMode(pstChnRes->hInst, eInputMode);
            }
            pstChnRes->u8SclChnId          = pstChnPeerOutputPort->u16ChnId;
            pstDevRes->stChnPeerOutputPort = *pstChnPeerOutputPort;
            CamOsAtomicIncReturn(&pstDevRes->stAtomRingMode);
            pstDevRes->u64SclRingChnBitmap |= 1ULL << pstChnPeerOutputPort->u16ChnId;
            bRingCounted = TRUE;
        }
        else if (pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_VENC)
        {
            if (!mi_venc_impl_IsH26xDevice(pstChnPeerOutputPort->u8DevId) || pstChnCurInputPort->u16ChnId == pstChnPeerOutputPort->u16ChnId
                || pstChnPeerOutputPort->u8PassId || pstChnPeerOutputPort->u8PortId)
            {
                DBG_ERR(2916,
                        "multiple venc chn bind with hw ring wrong, pstChnPeerOutputPort:dev%u chn%u pass%u port%u InputPort:dev%u chn%u\n",
                        pstChnPeerOutputPort->u8DevId, pstChnPeerOutputPort->u16ChnId, pstChnPeerOutputPort->u8PassId,
                        pstChnPeerOutputPort->u8PortId, pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId);
                goto RETURN_FAILED;
            }
            pstPrevChnRes = MI_VENC_CORE_GetChnResHandle(pstChnPeerOutputPort->u8DevId, pstChnPeerOutputPort->u16ChnId);
            if (!pstPrevChnRes || !pstPrevChnRes->bCreate)
            {
                DBG_ERR(2928, "dev%u chn%u has not created\n", pstChnPeerOutputPort->u8DevId, pstChnPeerOutputPort->u16ChnId);
                goto RETURN_FAILED;
            }
            if (pstPrevChnRes->bOutPortEn)
            {
                DBG_ERR(2935, "dev%u chn%u already set user output\n", pstChnPeerOutputPort->u8DevId, pstChnPeerOutputPort->u16ChnId);
                goto RETURN_FAILED;
            }
            if (pstPrevChnRes->stUserDynamicParam.u32SourceW < pstChnRes->stUserDynamicParam.u32SourceW
                || pstPrevChnRes->stUserDynamicParam.u32SourceH < pstChnRes->stUserDynamicParam.u32SourceH)
            {
                DBG_ERR(2943, "dev%u prev chn%u %ux%u is lower than next chn%u %ux%u\n", pstDevRes->u32DevId, pstPrevChnRes->u32ChnId,
                        pstPrevChnRes->stUserDynamicParam.u32SourceW, pstPrevChnRes->stUserDynamicParam.u32SourceH,
                        pstChnRes->stUserDynamicParam.u32SourceW, pstChnRes->stUserDynamicParam.u32SourceH);
                goto RETURN_FAILED;
            }
            if (((CamOsAtomicRead(&pstDevRes->stAtomNumInternalRealtimeBind) || CamOsAtomicRead(&pstDevRes->stAtomNumExtraRealtimeBind))
                 && eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
                || ((CamOsAtomicRead(&pstDevRes->stAtomNumInternalHwRingBind) || CamOsAtomicRead(&pstDevRes->stAtomNumExtraHwRingBind))
                    && eBindType == E_MI_SYS_BIND_TYPE_REALTIME))
            {
                DBG_ERR(2957, "dev%u chn%u allready bind without type 0x%x\n", pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId,
                        eBindType);
                goto RETURN_FAILED;
            }
        }
        else
        {
            DBG_ERR(2964, "don't support hw ring with mod%u\n", pstChnPeerOutputPort->eModId);
            goto RETURN_FAILED;
        }
    }
    if ((pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_SCL || pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_VENC)
        && mi_venc_impl_IsH26xDevice(pstChnCurInputPort->u8DevId))
    {
        s32Ret = MI_VENC_CORE_ConfigFrcPort(pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId, pstChnRes->u32LastFrcNum,
                                            pstChnRes->u32LastFrcDen, FALSE);
        if (s32Ret)
        {
            DBG_WRN(2984, "dev%u chn%u ConfigFrcPort failed\n", pstDevRes->u32DevId, pstChnRes->u32ChnId);
        }
        if (pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_VENC)
        {
            pstPrevChnRes = MI_VENC_CORE_GetChnResHandle(pstChnPeerOutputPort->u8DevId, pstChnPeerOutputPort->u16ChnId);
            if (!pstPrevChnRes || !pstPrevChnRes->bCreate)
            {
                DBG_ERR(2992, "dev%u chn%u has not created\n", pstChnPeerOutputPort->u8DevId, pstChnPeerOutputPort->u16ChnId);
                goto RETURN_FAILED;
            }
            if (eBindType == E_MI_SYS_BIND_TYPE_REALTIME
                && (pstChnRes->bStart || pstPrevChnRes->bStart || (pstChnRes->pstNextChnRes && pstChnRes->pstNextChnRes->bStart)))
            {
                DBG_WRN(3000, "venc dev%u chn%u realtime bind chn%u fail, plz stop all binded chn 1st\n", pstChnPeerOutputPort->u8DevId,
                        pstChnPeerOutputPort->u16ChnId, pstChnRes->u32ChnId);
                goto RETURN_FAILED;
            }
            if (eBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE && mi_venc_impl_IsH26xDevice(pstChnPeerOutputPort->u8DevId))
            {
                DBG_WRN(3007, "venc don't support frame mode bind between h26x channels\n");
                goto RETURN_FAILED;
            }
            CamOsMutexLock(&pstPrevChnRes->stMutexLock);
            if (!pstPrevChnRes->bCreate)
            {
                CamOsMutexUnlock(&pstPrevChnRes->stMutexLock);
                DBG_ERR(2992, "dev%u chn%u has not created\n", pstChnPeerOutputPort->u8DevId, pstChnPeerOutputPort->u16ChnId);
                goto RETURN_FAILED;
            }
            pstChnRes->pstPrevChnRes     = pstPrevChnRes;
            pstPrevChnRes->pstNextChnRes = pstChnRes;
            if (pstHalDevCb->SetBindNextInst2)
            {
                MI_VENC_DRVCFG_SetBindNextInst_t stSetBindNextInst = {.phNextInst = pstChnRes->hInst};

                if (eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
                {
                    stSetBindNextInst.eMiVencImplInputMod = E_MI_VENC_IMPL_INPUT_RING;
                    CamOsAtomicIncReturn(&pstChnRes->pstDevRes->stAtomNumInternalHwRingBind);
                }
                else if (eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
                {
                    char   szBufName[32] = {0};
                    MI_PHY phyTmpAddr;
                    u32    u32MaxWidthAlign = MI_VENC_ALIGN_UP(*pstChnRes->stCtx.pu32MaxW, pstChnRes->pstDevRes->stAlign.stInputFrame420.u32AlignBufW);
                    u32    u32MaxHeightAlign = MI_VENC_ALIGN_UP(*pstChnRes->stCtx.pu32MaxH, pstChnRes->pstDevRes->stAlign.stInputFrame420.u32AlignBufH);
                    u32    u32YBufferSize;
                    u32    u32UVBufferSize;

                    u32MaxHeightAlign = u32MaxWidthAlign < 256 ? u32MaxHeightAlign : 144;
                    u32YBufferSize    = u32MaxWidthAlign * u32MaxHeightAlign;
                    u32UVBufferSize   = u32YBufferSize / 2;
                    CamOsPrintf("[%s %d]w %u, h %u, size 0x%x\n", __FUNCTION__, 3047, u32MaxWidthAlign, u32MaxHeightAlign,
                                u32YBufferSize + u32UVBufferSize);
                    CamOsSnprintf(szBufName, sizeof(szBufName), "venc-realtime-%dto%d", pstPrevChnRes->u32ChnId, pstChnRes->u32ChnId);
                    s32Ret = g_miSysInternalApis.mi_sys_PrivateDevChnHeapAlloc(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId, NULL,
                                                                               (MI_U8 *)szBufName, u32YBufferSize + u32UVBufferSize,
                                                                               &phyTmpAddr, FALSE);
                    if (s32Ret == MI_SUCCESS)
                    {
                        pstChnRes->stRealtimeOutputYuvBuf[0].u64phyAddress = phyTmpAddr;
                        pstChnRes->stRealtimeOutputYuvBuf[0].u32Srtide     = u32MaxWidthAlign;
                        pstChnRes->stRealtimeOutputYuvBuf[0].u32Size       = u32YBufferSize;
                        phyTmpAddr += u32YBufferSize;
                        pstChnRes->stRealtimeOutputYuvBuf[1].u64phyAddress = phyTmpAddr;
                        pstChnRes->stRealtimeOutputYuvBuf[1].u32Srtide     = u32MaxWidthAlign;
                        pstChnRes->stRealtimeOutputYuvBuf[1].u32Size       = u32UVBufferSize;
                        stSetBindNextInst.eMiVencImplInputMod              = E_MI_VENC_IMPL_INPUT_RELTIME;
                        CamOsAtomicIncReturn(&pstChnRes->pstDevRes->stAtomNumInternalRealtimeBind);
                    }
                    else
                    {
                        DBG_ERR(3069, "%s %d dev%u chn%u AllocChnHeap err:0x%x\n", __func__, 3069, pstChnRes->pstDevRes->hMiDev,
                                pstChnRes->u32ChnId, s32Ret);
                        pstChnRes->pstPrevChnRes     = NULL;
                        pstPrevChnRes->pstNextChnRes = NULL;
                        CamOsMutexUnlock(&pstPrevChnRes->stMutexLock);
                        goto RETURN_FAILED;
                    }
                }
                pstHalDevCb->SetBindNextInst2(pstPrevChnRes->hInst, TRUE, &stSetBindNextInst);
            }
            CamOsMutexUnlock(&pstPrevChnRes->stMutexLock);
        }
        else if (eBindType == E_MI_SYS_BIND_TYPE_REALTIME && pstChnRes->bStart)
        {
            DBG_WRN(3092, "scl dev%u chn%u realtime bind chn%u fail, plz stop chn 1st\n", pstChnPeerOutputPort->u8DevId,
                    pstChnPeerOutputPort->u16ChnId, pstChnRes->u32ChnId);
            goto RETURN_FAILED;
        }
    }
    if (MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId))
    {
        s32Ret = MI_VENC_CORE_ConfigFrcPort(pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId, pstChnRes->u32LastFrcNum,
                                            pstChnRes->u32LastFrcDen, FALSE);
        if (s32Ret)
        {
            DBG_WRN(3105, "dev%u chn%u ConfigFrcPort failed\n", pstDevRes->u32DevId, pstChnRes->u32ChnId);
        }
        if (eBindType != E_MI_SYS_BIND_TYPE_FRAME_BASE && !pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.bByFrame
            && pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32RestartMakerPerRowCnt)
        {
            pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.bByFrame = TRUE;
            pstChnRes->stCtx.bByFrame                         = TRUE;
            if (pstChnRes->bStart)
            {
                pstChnRes->u32SetParam |= MI_VENC_PARAM_STREAM | MI_VENC_PARAM_RESTART_INTERVAL;
            }
            DBG_WRN(3120, "dev%u chn%u not support multi slice in realtime/ring mode\n", pstDevRes->u32DevId, pstChnRes->u32ChnId);
        }
    }
    MI_VENC_CORE_SetInputPortBufExtConf(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, eBindType);
    if ((eBindType == E_MI_SYS_BIND_TYPE_REALTIME || eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
        && pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_SCL)
    {
        MI_VENC_CORE_SetInputPortSideBindMsg(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, eBindType);
    }
    pstChnRes->bBind             = TRUE;
    pstChnRes->eBindType         = eBindType;
    pstChnRes->u32BindFrameCnt   = 0;
    pstChnRes->bSeqIdxDropEnable = FALSE;
    CamOsMutexUnlock(&pstChnRes->stMutexLock);
    MI_VENC_DEV_UNLOCK(pstDevRes);
    return s32Ret;

RETURN_FAILED:
    if (bRingCounted)
    {
        CamOsAtomicDecReturn(eBindType == E_MI_SYS_BIND_TYPE_HW_RING ? &pstDevRes->stAtomNumExtraHwRingBind : &pstDevRes->stAtomNumExtraRealtimeBind);
        CamOsAtomicDecReturn(&pstDevRes->stAtomRingMode);
        pstDevRes->u64SclRingChnBitmap &= ~(1ULL << pstChnPeerOutputPort->u16ChnId);
        if (pstHalDevCb->SetInputMode)
        {
            pstHalDevCb->SetInputMode(pstChnRes->hInst, E_MI_VENC_IMPL_INPUT_NORMAL);
        }
    }
    if (bRealtimeCounted)
    {
        CamOsAtomicDecReturn(&pstDevRes->stAtomNumRealtimeBind);
    }
    CamOsMutexUnlock(&pstChnRes->stMutexLock);
    MI_VENC_DEV_UNLOCK(pstDevRes);
    return E_MI_ERR_FAILED;
}

MI_S32 MI_VENC_PASS_OnBindInputPortPost(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                        mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    return s32Ret;
}

MI_S32 MI_VENC_PASS_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                      mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    MI_S32                 s32Ret = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_VENC_CORE_ChnRes_t *pstPrevChnRes;
    MI_VENC_CORE_DevRes_t *pstDevRes = MI_VENC_CORE_GetDevResHandle(pstChnCurInputPort->u8DevId);

    MI_VENC_DEV_LOCK(pstDevRes);
    pstChnRes = MI_VENC_CORE_GetChnResHandle(pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(3177, "dev%u chn%u is not created\n", pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId);
        goto RETURN_UNLOCK;
    }
    if (pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_VENC)
    {
        pstPrevChnRes = MI_VENC_CORE_GetChnResHandle(pstChnPeerOutputPort->u8DevId, pstChnPeerOutputPort->u16ChnId);
        if (!pstPrevChnRes || !pstPrevChnRes->bCreate)
        {
            DBG_ERR(3186, "dev%u chn%u has not created\n", pstChnPeerOutputPort->u8DevId, pstChnPeerOutputPort->u16ChnId);
            goto RETURN_UNLOCK;
        }
        if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME && pstChnRes->bStart && pstPrevChnRes->bStart)
        {
            DBG_WRN(3192, "venc dev%u chn%u is realtime unbind next chn， plz stop 1st.\n", pstChnPeerOutputPort->u8DevId, pstChnPeerOutputPort->u16ChnId);
            s32Ret = 0x14;
        }
    }

RETURN_UNLOCK:
    MI_VENC_DEV_UNLOCK(pstDevRes);
    return s32Ret;
}

MI_S32 MI_VENC_PASS_OnUnBindInputPortPost(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                          mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    MI_S32                     s32Ret = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t *    pstChnRes;
    MI_VENC_CORE_DevRes_t *    pstDevRes;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb;
    MI_BOOL                    bSclPeer = pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_SCL;

    if (pstChnCurInputPort->u16ChnId >= MI_VENC_MAX_CHN_NUM)
    {
        DBG_ERR(3222, "chn%u invalid\n", pstChnCurInputPort->u16ChnId);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstDevRes = MI_VENC_CORE_GetDevResHandle(pstChnCurInputPort->u8DevId);
    MI_VENC_DEV_LOCK(pstDevRes);
    pstChnRes = _MI_VENC_PASS_LockBindChn(pstChnCurInputPort);
    if (!pstChnRes)
    {
        MI_VENC_DEV_UNLOCK(pstDevRes);
        DBG_WRN(3227, "dev%u chn%u is not created\n", pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId);
        return MI_SUCCESS;
    }
    pstHalDevCb = pstDevRes->pstHalDevCb;
    if (!pstHalDevCb)
    {
        DBG_ERR(3232, "%s null ptr\n", "pstHalDevCb");
        CamOsMutexUnlock(&pstChnRes->stMutexLock);
        MI_VENC_DEV_UNLOCK(pstDevRes);
        return MI_ERR_VENC_NULL_PTR;
    }
    if (mi_venc_impl_IsH26xDevice(pstDevRes->u32DevId))
    {
        if (bSclPeer)
        {
            if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME && pstChnRes->bStart)
            {
                DBG_WRN(3256, "scl dev%u chn%u realtime unbind from started chn%u\n", pstChnPeerOutputPort->u8DevId,
                        pstChnPeerOutputPort->u16ChnId, pstChnRes->u32ChnId);
            }
            if (pstHalDevCb->SetInputMode)
            {
                pstHalDevCb->SetInputMode(pstChnRes->hInst, E_MI_VENC_IMPL_INPUT_NORMAL);
            }
        }
        else if (pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_VENC && pstChnRes->pstPrevChnRes)
        {
            MI_VENC_CORE_ChnRes_t *pstPrevChnRes;

            pstPrevChnRes = MI_VENC_CORE_GetChnResHandle(pstChnPeerOutputPort->u8DevId, pstChnPeerOutputPort->u16ChnId);
            if (!pstPrevChnRes || !pstPrevChnRes->bCreate)
            {
                DBG_ERR(3292, "dev%u chn%u has not created\n", pstChnPeerOutputPort->u8DevId, pstChnPeerOutputPort->u16ChnId);
                goto RETURN_FAILED;
            }
            CamOsMutexLock(&pstPrevChnRes->stMutexLock);
            pstChnRes->pstPrevChnRes     = NULL;
            pstPrevChnRes->pstNextChnRes = NULL;
            if (pstHalDevCb->SetBindNextInst2)
            {
                MI_VENC_DRVCFG_SetBindNextInst_t stSetBindNextInst;

                stSetBindNextInst.phNextInst = pstChnRes->hInst;
                if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
                {
                    stSetBindNextInst.eMiVencImplInputMod = E_MI_VENC_IMPL_INPUT_RING;
                    CamOsAtomicDecReturn(&pstChnRes->pstDevRes->stAtomNumInternalHwRingBind);
                }
                if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
                {
                    g_miSysInternalApis.mi_sys_PrivateDevChnHeapFree(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId,
                                                                     pstChnRes->stRealtimeOutputYuvBuf[0].u64phyAddress);
                    CamOsMemset(pstChnRes->stRealtimeOutputYuvBuf, 0, sizeof(pstChnRes->stRealtimeOutputYuvBuf));
                    stSetBindNextInst.eMiVencImplInputMod = E_MI_VENC_IMPL_INPUT_RELTIME;
                    CamOsAtomicDecReturn(&pstChnRes->pstDevRes->stAtomNumInternalRealtimeBind);
                }
                pstHalDevCb->SetBindNextInst2(pstPrevChnRes->hInst, FALSE, &stSetBindNextInst);
            }
            CamOsMutexUnlock(&pstPrevChnRes->stMutexLock);
        }
    }
    MI_VENC_CORE_ReleaseBindCount(pstDevRes, pstChnRes->eBindType, bSclPeer, pstChnRes->u8SclChnId);
    pstChnRes->bBind     = FALSE;
    pstChnRes->eBindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;

RETURN_FAILED:
    CamOsMutexUnlock(&pstChnRes->stMutexLock);
    MI_VENC_DEV_UNLOCK(pstDevRes);
    return s32Ret;
}

MI_S32 MI_VENC_PASS_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                     mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    return s32Ret;
}

MI_S32 MI_VENC_PASS_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                       mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    return s32Ret;
}

MI_U32 MI_VENC_PASS_OnInputPortFrcChanged(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_FrameRate_t *pstFRC)
{
    MI_VENC_CORE_ChnRes_t *    pstChnRes;
    MI_U32                     u32RoundFrcFps;
    MI_U32                     u32RoundLastFps;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb;

    if (pstChnCurInputPort->u16ChnId >= MI_VENC_MAX_CHN_NUM)
    {
        return E_MI_ERR_FAILED;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(3403, "dev%u chn%u is not created\n", pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId);
        return MI_SUCCESS;
    }
    pstHalDevCb = pstChnRes->pstDevRes->pstHalDevCb;
    if (!pstHalDevCb)
    {
        DBG_ERR(3407, "%s null ptr\n", "pstHalDevCb");
        return MI_ERR_VENC_NULL_PTR;
    }
    CamOsMutexLock(&pstChnRes->stMutexLock);
    MI_VENC_INFO(3410, "ms[%lld] InputPort(%d %d %d %d %d) frc:(num:%d den:%d div:%d)\n", MI_VENC_BOOT_TIME_MS(), pstChnCurInputPort->eModId,
                 pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId, pstChnCurInputPort->u8PassId, pstChnCurInputPort->u8PortId,
                 pstFRC->u32Num, pstFRC->u32Den, pstFRC->u32Den ? pstFRC->u32Num / pstFRC->u32Den : 0);
    if (MI_VENC_DEBUG_IsFrcChangedDumpMode(pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId) || !pstFRC->u32Den || !pstFRC->u32Num)
    {
        goto RETURN_UNLOCK;
    }
    if (!pstChnRes->stFrcStat.stFrmRate.u32Num || !pstChnRes->stFrcStat.stFrmRate.u32Den)
    {
        pstChnRes->stFrcStat.stFrmRate.u32Num = 0;
        pstChnRes->stFrcStat.stFrmRate.u32Den = pstFRC->u32Den;
    }
    u32RoundFrcFps  = (pstFRC->u32Num + pstFRC->u32Den / 2) / pstFRC->u32Den;
    u32RoundLastFps = (pstChnRes->stFrcStat.stFrmRate.u32Num + pstChnRes->stFrcStat.stFrmRate.u32Den / 2) / pstChnRes->stFrcStat.stFrmRate.u32Den;
    if (u32RoundFrcFps != u32RoundLastFps || !u32RoundLastFps)
    {
        MI_VENC_INFO(3435, "ms[%lld] dev%u chn%u input fps from (%d/%d) to (%d/%d)\n", MI_VENC_BOOT_TIME_MS(), pstChnRes->pstDevRes->u32DevId,
                     pstChnRes->u32ChnId, pstChnRes->stFrcStat.stFrmRate.u32Num, pstChnRes->stFrcStat.stFrmRate.u32Den, pstFRC->u32Num,
                     pstFRC->u32Den);
        if (mi_venc_impl_IsH26xDevice(pstChnRes->pstDevRes->u32DevId) && pstHalDevCb->SetRealTimeFps)
        {
            pstHalDevCb->SetRealTimeFps(pstChnRes->hInst, g_stMiVencModParam.fixed_realtime_fps ? 3 : u32RoundFrcFps);
        }
        pstChnRes->stFrcStat.stFrmRate.u32Num = pstFRC->u32Num;
        pstChnRes->stFrcStat.stFrmRate.u32Den = pstFRC->u32Den;
    }

RETURN_UNLOCK:
    CamOsMutexUnlock(&pstChnRes->stMutexLock);
    return MI_SUCCESS;
}

MI_U32 MI_VENC_PASS_OnCusFrcChanged(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_FrameRate_t *pstSrcFrmrate,
                                    mi_sys_FrameRate_t *pstDstFrmrate, void *pUsrData)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes;

    if (pstChnCurInputPort->u16ChnId >= MI_VENC_MAX_CHN_NUM)
    {
        return E_MI_ERR_FAILED;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(3472, "dev%u chn%u is not created\n", pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId);
        return MI_SUCCESS;
    }
    CamOsMutexLock(&pstChnRes->stMutexLock);
    if (pstDstFrmrate->u32Num && pstDstFrmrate->u32Den)
    {
        pstChnRes->u32BindFrcNum = pstDstFrmrate->u32Num;
        pstChnRes->u32BindFrcDen = pstDstFrmrate->u32Den;
    }
    if (g_stMiVencModParam.use_bind_frc && mi_venc_impl_IsH26xDevice(pstChnRes->pstDevRes->u32DevId))
    {
        if (MI_VENC_CORE_ConfigFrcPort(pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId, pstChnRes->u32LastFrcNum,
                                       pstChnRes->u32LastFrcDen, FALSE))
        {
            DBG_WRN(3493, "dev%u chn%u ConfigFrcPort failed\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
        }
    }
    CamOsMutexUnlock(&pstChnRes->stMutexLock);
    return MI_SUCCESS;
}

MI_U32 MI_VENC_PASS_OnPmSuspendNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_U32 MI_VENC_PASS_OnPmResumeNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 MI_VENC_PASS_OnSuspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode,
                              void *pUsrData)
{
    MI_VENC_CORE_DevRes_t *pstDevRes = (MI_VENC_CORE_DevRes_t *)pUsrData;
    MI_VENC_CORE_ChnRes_t *pstChnRes = NULL;
    MI_S32                 s32Ret    = MI_SUCCESS;
    MI_U32                 u32ChnNum = 0;
    MI_S32                 s32DevTaskCnt;

    if (!pstDevRes)
    {
        DBG_ERR(3532, "%s null ptr\n", "pstDevRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!pstDevRes->bStart)
    {
        DBG_WRN(3535, "dev%u is destroyed\n", pstDevRes->u32DevId);
        return MI_SUCCESS;
    }
    s32DevTaskCnt = CamOsAtomicRead(&pstDevRes->stAtomTaskCnt);
    if (s32DevTaskCnt > 0)
    {
        DBG_ERR(3542, "dev%u suspend with %d task\n", pstDevRes->u32DevId, s32DevTaskCnt);
        return 9;
    }
    CamOsMutexLock(&pstDevRes->stMutexLock);
    if (pstDevRes->bStopEnqueue)
    {
        MI_VENC_INFO(3550, "ms[%lld] dev:%u already suspend\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId);
        CamOsMutexUnlock(&pstDevRes->stMutexLock);
        return MI_SUCCESS;
    }
    s32Ret = pstDevRes->pstHalDevCb->Suspend(pstDevRes->hHalDev);
    if (s32Ret)
    {
        DBG_ERR(3558, "dev:%u suspend failed, return 0x%x\n", pstDevRes->u32DevId, s32Ret);
        CamOsMutexUnlock(&pstDevRes->stMutexLock);
        return s32Ret;
    }
    if (MI_VENC_CORE_GopSupport(pstDevRes->u32DevId))
    {
        s32Ret = MI_VENC_RGN_OnSuspend(pstDevRes);
        if (s32Ret)
        {
            DBG_ERR(3568, "dev:%u rgn suspend failed, return 0x%x\n", pstDevRes->u32DevId, s32Ret);
            pstDevRes->pstHalDevCb->Resume(pstDevRes->hHalDev);
            CamOsMutexUnlock(&pstDevRes->stMutexLock);
            return s32Ret;
        }
    }
    if (mi_venc_impl_IsH26xDevice(pstDevRes->u32DevId))
    {
        for (u32ChnNum = 0; u32ChnNum < MI_VENC_MAX_CHN_NUM; u32ChnNum++)
        {
            pstChnRes = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId, u32ChnNum);
            if (pstChnRes && pstChnRes->bCreate)
            {
                CamOsMutexLock(&pstChnRes->stMutexLock);
                pstChnRes->u32MhalDropCnt    = 0;
                pstChnRes->bSeqIdxDropEnable = FALSE;
                CamOsMutexUnlock(&pstChnRes->stMutexLock);
            }
        }
    }
    pstDevRes->bStopEnqueue = TRUE;
    CamOsMutexUnlock(&pstDevRes->stMutexLock);
    return s32Ret;
}

MI_S32 MI_VENC_PASS_OnResume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode,
                             void *pUsrData)
{
    MI_VENC_CORE_DevRes_t *pstDevRes = (MI_VENC_CORE_DevRes_t *)pUsrData;
    MI_S32                 s32Ret    = MI_SUCCESS;

    if (!pstDevRes)
    {
        DBG_ERR(3609, "%s null ptr\n", "pstDevRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    CamOsMutexLock(&pstDevRes->stMutexLock);
    if (!pstDevRes->bStopEnqueue)
    {
        MI_VENC_INFO(3614, "ms[%lld] dev:%u no need resume\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId);
        CamOsMutexUnlock(&pstDevRes->stMutexLock);
        return MI_SUCCESS;
    }
    s32Ret = pstDevRes->pstHalDevCb->Resume(pstDevRes->hHalDev);
    if (s32Ret)
    {
        DBG_ERR(3622, "dev:%u resume failed, return 0x%x\n", pstDevRes->u32DevId, s32Ret);
        CamOsMutexUnlock(&pstDevRes->stMutexLock);
        return s32Ret;
    }
    if (MI_VENC_CORE_GopSupport(pstDevRes->u32DevId))
    {
        s32Ret = MI_VENC_RGN_OnResume(pstDevRes);
        if (s32Ret)
        {
            DBG_ERR(3632, "dev:%u rgn resume failed, return 0x%x\n", pstDevRes->u32DevId, s32Ret);
            CamOsMutexUnlock(&pstDevRes->stMutexLock);
            return s32Ret;
        }
    }
    pstDevRes->bStopEnqueue = FALSE;
    CamOsMutexUnlock(&pstDevRes->stMutexLock);
    return s32Ret;
}

MI_BOOL MI_VENC_PASS_RejectCmdq(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MI_U32 *pu32CmdqSize, void *pUsrData)
{
    MI_S32                 s32Ret;
    MI_BOOL                bRejectCmdq = TRUE;
    MI_VENC_CORE_DevRes_t *pstDevRes   = (MI_VENC_CORE_DevRes_t *)pUsrData;

    if (mi_venc_impl_IsH26xDevice(pstDevRes->u32DevId))
    {
        bRejectCmdq = TRUE;
    }
    else
    {
        CamOsAtomicRead(&pstDevRes->stAtomRingMode);
        bRejectCmdq = (!mi_venc_impl_IsH26xDevice(pstDevRes->u32DevId) && !pstDevRes->pstHalDevCb);
    }
    if (!bRejectCmdq)
    {
        s32Ret = pstDevRes->pstHalDevCb->GetDevCmdqBufLen(&pstDevRes->u32CmdqBufSize);
        if (s32Ret)
        {
            DBG_ERR(3694, "Unable to get cmdq buffer size err:0x%x\n", s32Ret);
            return TRUE;
        }
        pstDevRes->u32CmdqBufSize = pstDevRes->u32CmdqBufSize * pstDevRes->u8MaxTaskCnt;
        if (MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId) && pstDevRes->stExtraCaps.bGopSupport)
        {
            pstDevRes->u32CmdqBufSize +=
                ((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())->fpGetCmdqSize(E_MI_RGN_SRC_TYPE_JPE) * pstDevRes->u8MaxTaskCnt;
        }
        *pu32CmdqSize = pstDevRes->u32CmdqBufSize;
    }
    pstDevRes->stDevPassRes.bRejectCmdq = bRejectCmdq;
    return bRejectCmdq;
}

MI_U32 MI_VENC_PASS_ResetDevPass(MI_SYS_DRV_HANDLE hDrvHandle, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, void *pUsrData)
{
    MI_VENC_CORE_DevRes_t *    pstDevRes = (MI_VENC_CORE_DevRes_t *)pUsrData;
    MI_VENC_CORE_ChnRes_t *    pstChnRes;
    MI_VENC_CORE_TaskInfo_t *  pstTaskInfo;
    MI_U32                     u32ChnId;
    MI_S32                     s32Ret;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb;

    if (CAM_OS_LIST_EMPTY(&pstDevRes->list_head_task_info_of_device))
    {
        return MI_SUCCESS;
    }
    pstTaskInfo = CAM_OS_LIST_ENTRY(pstDevRes->list_head_task_info_of_device.pNext, MI_VENC_CORE_TaskInfo_t, list_entry_task_info_of_device);
    s32Ret      = _MI_VENC_PASS_CheckTaskInfoParam(pstMHALCMDQ, pstTaskInfo, pstDevRes, pstDevRes);
    if (s32Ret)
    {
        DBG_ERR(3734, "Invalid InputParam 0x%x\n", s32Ret);
        return s32Ret;
    }
    u32ChnId    = pstTaskInfo->stNextFreeSpace.u16ChnId;
    pstChnRes   = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId, u32ChnId);
    pstHalDevCb = pstDevRes->pstHalDevCb;
    DBG_WRN(3742, "dev%u chn%u\n", pstDevRes->u32DevId, u32ChnId);
    if (pstChnRes->eDevType == E_MI_VENC_IMPL_DEV_JPEG)
    {
        MI_VENC_DEV_LOCK(pstDevRes);
        CamOsMutexLock(&pstChnRes->stMutexLock);
        pstDevRes->bCmdqReset = TRUE;
        if (pstHalDevCb->DevReset)
        {
            MI_VENC_IMPL_Reset_t stReset = {.u8ForceTimeout = FALSE, .eResetResult = 0};

            s32Ret = pstHalDevCb->DevReset(pstDevRes->hHalDev, &stReset);
        }
        pstDevRes->u32CmdqResetCount++;
        pstChnRes->bRgnNeedReset = TRUE;
        CamOsMutexUnlock(&pstChnRes->stMutexLock);
        MI_VENC_DEV_UNLOCK(pstDevRes);
    }
    else
    {
        if (pstHalDevCb->SetHskMode)
        {
            s32Ret = pstHalDevCb->SetHskMode(pstDevRes->u32DevId, 0);
        }
        MI_VENC_DEV_LOCK(pstDevRes);
        if ((CamOsAtomicRead(&pstDevRes->stAtomNumExtraHwRingBind) || CamOsAtomicRead(&pstDevRes->stAtomNumExtraRealtimeBind))
            && pstHalDevCb->DevReset)
        {
            MI_VENC_IMPL_Reset_t stReset = {.u8ForceTimeout = TRUE, .eResetResult = 0};

            s32Ret = pstHalDevCb->DevReset(pstDevRes->hHalDev, &stReset);
            if (!s32Ret && stReset.eResetResult == E_MI_VENC_IMPL_RESET_FAIL)
            {
                CamOsMutexLock(&pstChnRes->stMutexLock);
                MI_VENC_CORE_PreResetCodec(pstDevRes, pstChnRes);
                CamOsMutexUnlock(&pstChnRes->stMutexLock);
            }
        }
        MI_VENC_DEV_UNLOCK(pstDevRes);
    }
    return s32Ret;
}
