#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "../../interface/include/internal/kernel/mi_common_internal.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
#include "mi_rgn_datatype.h"
#include "../../interface/include/rgn/mi_rgn_datatype_internal.h"
#include "../../interface/include/rgn/mi_rgn_internal.h"
#include "../../interface/include/venc/mi_venc_internal.h"
#include "mi_venc_datatype.h"
#include "mi_venc_impl.h"
#include "mi_venc_core.h"
#include "mi_venc_debug.h"
#include "mi_venc_drvcfg.h"
#include "mi_venc_pass.h"
#include "mi_venc_rgn.h"
#include "inc/mi_venc_modparam.h"
#include "inc/venc_util.h"

#define MI_PRINT_MATCH IS_PRINT_MATCH_venc
MI_BOOL IS_PRINT_MATCH_venc(int level, const char *file, const char *func);

#define MI_VENC_BOOT_TIME_MS() (mi_sys_get_boot_time_in_ns() / 1000000)
#define MI_VENC_ALIGN_UP(value, align) (((value) + (align) - 1) / (align) * (align))

#define MI_VENC_MAX(a, b) ((a) > (b) ? (a) : (b))

#define MI_VENC_MAX_CHN_NUM         8
#define MI_VENC_RESET_TRY_CNT       10
#define MI_VENC_H26X_TIMEOUT_MS     1000
#define MI_VENC_JPEG_TIMEOUT_MS     800
#define MI_VENC_DEFAULT_GRADIENT    0x40000
#define MI_VENC_MONITOR_TIMEOUT     60
#define MI_VENC_SIDEBAND_HANDSHAKE  0x5000000000000001ULL
#define MI_VENC_RESET_RETRY_WAIT_MS 500

#define MI_VENC_EXCEPTION_TASK_CNT 1
#define MI_VENC_EXCEPTION_REF_CNT  2

#define MI_VENC_DEV_LOCK(pstDevRes)               \
    do                                            \
    {                                             \
        if (pstDevRes)                            \
        {                                         \
            CamOsMutexLock(&pstDevRes->semLock);  \
        }                                         \
    } while (0)

#define MI_VENC_DEV_UNLOCK(pstDevRes)              \
    do                                             \
    {                                              \
        if (pstDevRes)                             \
        {                                          \
            CamOsMutexUnlock(&pstDevRes->semLock); \
        }                                          \
    } while (0)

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
    MI_S32                  s32Ret;
    MI_U32                  u32ChnId;
    MI_U32                  u32PicWidth;
    MI_U32                  u32PicHeight;
    MI_S32                  s32DevTaskCnt;
    MI_S32                  s32ChnTaskCnt;
    MI_BOOL                 bNeedHandshake = TRUE;
    MI_VENC_CORE_ChnRes_t * pstChnRes;
    MI_VENC_CORE_DevRes_t * pstDevRes = (MI_VENC_CORE_DevRes_t *)pUsrData;

    s32Ret = _MI_VENC_PASS_CheckInputTaskParam(pstMHALCMDQ, pstInputTask, pstBufConfig, pstDevRes);
    if (s32Ret)
    {
        DBG_ERR(122, "Invalid InputParam 0x%x\n", s32Ret);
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
    CamOsMutexLock(&pstChnRes->semLock);
    if (pstChnRes->bStart != TRUE || pstChnRes->bBind != TRUE)
    {
        DBG_WRN(140, "dev%u chn%u stop\n", pstDevRes->u32DevId, u32ChnId);
        pstChnRes->u32DropForUserFlow++;
        pstChnRes->u8ProcDropOutputPos = 1;
        bNeedHandshake                 = FALSE;
        goto DROP;
    }
    s32DevTaskCnt = CamOsAtomicRead(&pstDevRes->stAtomTaskCnt);
    s32ChnTaskCnt = CamOsAtomicRead(&pstChnRes->stAtomTaskCnt);
    if (s32DevTaskCnt < 0 || s32ChnTaskCnt < 0 || s32DevTaskCnt < s32ChnTaskCnt)
    {
        pstChnRes->u32ExceptionFlag |= MI_VENC_EXCEPTION_TASK_CNT;
        goto DROP;
    }
    if (pstDevRes->u8MaxTaskCnt == s32DevTaskCnt || pstChnRes->u8MaxTaskCnt == s32ChnTaskCnt
        || (MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId) && !pstDevRes->pstCmdq && s32DevTaskCnt))
    {
        MI_VENC_INFO(158, "ms[%lld] dev%u chn%u s32ChnTaskCnt:%u s32DevTaskCnt:%u\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId,
                     u32ChnId, s32ChnTaskCnt, s32DevTaskCnt);
        if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            pstChnRes->u32DropForTaskInfo++;
            pstChnRes->u8ProcDropOutputPos = 6;
            goto DROP;
        }
        pstChnRes->u8ProcBlockPos = 1;
        pstChnRes->u32InBlockCnt++;
        eTaskPrepareRes = E_MI_SYS_TASK_PREPARE_BUSY;
        goto EXIT;
    }
    if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING && !pstChnRes->pstPrevChnRes && pstChnRes->u32MhalDropCnt)
    {
        MI_VENC_INFO(175, "ms[%lld] dev%u chn%u drop_cnt:%u, drop_frame_idx: %x\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, u32ChnId,
                     pstChnRes->u32MhalDropCnt, (MI_U8)pstInputTask->pastInputPortBufInfo[0]->u32SequenceNumber);
        pstChnRes->u32DropForOflow++;
        pstChnRes->u32MhalDropCnt--;
        pstChnRes->u8ProcDropOutputPos = 2;
        bNeedHandshake                 = FALSE;
        goto DROP;
    }
    pstDevRes->pstCmdq = pstMHALCMDQ;
    if (!pstChnRes->u32ReceiveFrameCnt && pstChnRes->bUseReceiveFrameCnt)
    {
        pstChnRes->u32DropForUserFlow++;
        pstChnRes->u8ProcDropOutputPos = 3;
        goto DROP;
    }
    s32Ret = MI_VENC_CORE_TransSysInputTaskToCommonBufferInfo(pstDevRes->u32DevId, u32ChnId, pstInputTask, &pstChnRes->stInputBufInfo);
    if (s32Ret)
    {
        DBG_ERR(199, "dev%u chn%u trans bufinfo err:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
        pstChnRes->u32DropForTaskInfo++;
        pstChnRes->u8ProcDropOutputPos = 4;
        goto DROP;
    }
    if ((pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING && pstChnRes->stInputBufInfo.ePhylayoutType != RINGBUF_FRAME_DATA)
        || (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME && pstChnRes->stInputBufInfo.ePhylayoutType != REALTIME_FRAME_DATA)
        || (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE && pstChnRes->stInputBufInfo.ePhylayoutType != NORMAL_FRAME_DATA)
        || (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC && pstChnRes->stInputBufInfo.ePhylayoutType != AUTOSYNC_FRAME_DATA))
    {
        DBG_WRN(210, "dev%u chn%u bind type: %u and taskinfo type: %u not match, drop frame.\n", pstDevRes->u32DevId, u32ChnId,
                pstChnRes->eBindType, pstChnRes->stInputBufInfo.ePhylayoutType);
        pstChnRes->u32DropForTaskInfo++;
        pstChnRes->u8ProcDropOutputPos = 32;
        goto DROP;
    }
    if (pstChnRes->stInputBufInfo.ePhylayoutType != RINGBUF_FRAME_DATA && pstChnRes->pstPrevChnRes)
    {
        MI_VENC_INFO(219, "ms[%lld] dev%u chn%u layout%u drop frame\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, pstChnRes->u32ChnId,
                     pstChnRes->stInputBufInfo.ePhylayoutType);
        pstChnRes->u32DropForTaskInfo++;
        pstChnRes->u8ProcDropOutputPos = 26;
        goto DROP;
    }
    if (MI_VENC_DEBUG_IsDropInputTask(pstDevRes->u32DevId, pstChnRes->u32ChnId) || pstChnRes->stInputBufInfo.bDrop)
    {
        MI_VENC_INFO(227, "ms[%lld] dev%u chn%u drop\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, u32ChnId);
        pstChnRes->u32DropForDebug++;
        pstChnRes->u8ProcDropOutputPos = 5;
        goto DROP;
    }
    if (pstDevRes->bWaitSmallReset == TRUE || pstDevRes->bProcessTimeout == TRUE || pstDevRes->bWaitBigReset == TRUE)
    {
        pstChnRes->u32DropForDrvFlow++;
        pstChnRes->u8ProcDropOutputPos = 7;
        goto DROP;
    }
    if (pstDevRes->bRingOverflowForSubStream || pstDevRes->bSmallResetForSubStream || pstDevRes->bBigResetForSubStream)
    {
        if (pstChnRes->pstPrevChnRes)
        {
            MI_VENC_INFO(245, "ms[%lld] dev%u chn%u drop ring%d srst%d brst%d\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, u32ChnId,
                         pstDevRes->bRingOverflowForSubStream, pstDevRes->bSmallResetForSubStream, pstDevRes->bBigResetForSubStream);
            pstChnRes->u32DropForDrvFlow++;
            pstChnRes->u8ProcDropOutputPos = 8;
            goto DROP;
        }
        pstDevRes->bRingOverflowForSubStream = FALSE;
        pstDevRes->bSmallResetForSubStream   = FALSE;
        pstDevRes->bBigResetForSubStream     = FALSE;
        MI_VENC_INFO(257, "ms[%lld] dev%u chn%u\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, u32ChnId);
    }
    if (pstChnRes->stInputBufInfo.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
        && pstChnRes->stInputBufInfo.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21
        && pstChnRes->stInputBufInfo.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
    {
        DBG_ERR(265, "dev%u chn%u don't support pix type %d, please check!!!\n", pstDevRes->u32DevId, u32ChnId,
                pstChnRes->stInputBufInfo.ePixelFormat);
        pstChnRes->u32DropForTaskInfo++;
        pstChnRes->u8ProcDropOutputPos = 11;
        goto DROP;
    }
    if (MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId)
        && pstChnRes->stInputBufInfo.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        DBG_ERR(275, "dev%u chn%u don't support pix type %d, please check!!!\n", pstDevRes->u32DevId, u32ChnId,
                pstChnRes->stInputBufInfo.ePixelFormat);
        pstChnRes->u32DropForTaskInfo++;
        pstChnRes->u8ProcDropOutputPos = 12;
        goto DROP;
    }

    u32PicWidth  = pstChnRes->stInputBufInfo.stContentCropWindow.u16Width;
    u32PicHeight = pstChnRes->stInputBufInfo.stContentCropWindow.u16Height;
    if (!u32PicWidth || !u32PicHeight)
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
        if (pstChnRes->pstNextChnRes)
        {
            MI_U32 u32NextChnWidth  = 0;
            MI_U32 u32NextChnHeight = 0;

            s32Ret = MI_VENC_CORE_GetResolution(&pstChnRes->pstNextChnRes->stChnAttr, &u32NextChnWidth, &u32NextChnHeight);
            if (s32Ret)
            {
                DBG_ERR(312, "dev%u chn%u get resolution err:0x%x\n", pstDevRes->u32DevId, pstChnRes->pstNextChnRes->u32ChnId, s32Ret);
                pstChnRes->u32DropForDrvFlow++;
                pstChnRes->u8ProcDropOutputPos = 13;
                goto DROP;
            }
            if (u32PicWidth < u32NextChnWidth || u32PicHeight < u32NextChnHeight)
            {
                DBG_WRN(321, "ring bind main stream chn%u %ux%u is smaller than next chn%u %ux%u\n", pstChnRes->u32ChnId, u32PicWidth,
                        u32PicHeight, pstChnRes->pstNextChnRes->u32ChnId, u32NextChnWidth, u32NextChnHeight);
                pstChnRes->u32DropForUserFlow++;
                pstChnRes->u8ProcDropOutputPos = 14;
                goto DROP;
            }
        }
        if (pstChnRes->stInputBufInfo.ePhylayoutType == RINGBUF_FRAME_DATA)
        {
            MI_U32 u32RingStride = pstChnRes->stInputBufInfo.u32Stride[0];
            MI_U32 u32RingYSize  = pstChnRes->stInputBufInfo.u32YBufSize;
            MI_U32 u32PicYSize   = 0;

            if (pstChnRes->stInputBufInfo.eBufType == E_MI_SYS_BUFDATA_FBC)
            {
                u32PicYSize = ((u32PicWidth + 127) & ~127) * ((u32PicHeight + 7) & ~7) / 4;
            }
            else if (pstChnRes->stInputBufInfo.eBufType == E_MI_SYS_BUFDATA_FRAME)
            {
                u32PicYSize = MI_VENC_ALIGN_UP(u32PicWidth, pstChnRes->u8AlignBufW) * MI_VENC_ALIGN_UP(u32PicHeight, pstChnRes->u8AlignBufH) / 4;
            }
            if (u32RingStride < u32PicWidth || u32RingYSize < u32PicYSize || pstDevRes->u32DevMaxHeight < u32PicHeight)
            {
                DBG_ERR(350, "dev%u chn%u input %ux%u over than ring buff size\n", pstDevRes->u32DevId, pstChnRes->u32ChnId, u32PicWidth,
                        u32PicHeight);
                pstChnRes->u32DropForUserFlow++;
                pstChnRes->u8ProcDropOutputPos = 15;
                goto DROP;
            }
        }
        s32Ret = MI_VENC_CORE_CheckResolution(pstDevRes->u32DevId, pstChnRes->u32ChnId, u32PicWidth, u32PicHeight);
        if (s32Ret)
        {
            pstChnRes->u32DropForDrvFlow++;
            pstChnRes->u8ProcDropOutputPos = 16;
            goto DROP;
        }
        MI_VENC_CORE_ClearInterAttrIfResChange(pstDevRes->u32DevId, pstChnRes->u32ChnId);
        DBG_WRN(367, "dev%u chn%u auto change resolution from [%dx%d] to [%dx%d]. source[%dx%d]\n", pstChnRes->pstDevRes->u32DevId,
                pstChnRes->u32ChnId, pstChnRes->stCtx.u32YuvContentW, pstChnRes->stCtx.u32YuvContentH, u32PicWidth, u32PicHeight,
                pstChnRes->stUserDynamicParam.u32SourceW, pstChnRes->stUserDynamicParam.u32SourceH);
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
            pstChnRes->u32SetParam |=
                MI_VENC_PARAM_CROP | MI_VENC_PARAM_ROI_AREA | MI_VENC_PARAM_INTRA_REFRESH | MI_VENC_PARAM_SPLIT;
            if (pstChnRes->stUserDynamicParam.stUserCrop.bEnable)
            {
                pstChnRes->stCtx.u32EncW = pstChnRes->stUserDynamicParam.stUserCrop.stRect.u32Width;
                pstChnRes->stCtx.u32EncH = pstChnRes->stUserDynamicParam.stUserCrop.stRect.u32Height;
            }
        }
    }

    pstInputTask->u16MaxValidInputPortNum = 1;
    if (pstChnRes->pstNextChnRes && pstChnRes->pstNextChnRes->bStart)
    {
        pstBufConfig->bNeedAllocOutputBuf[0]                                 = TRUE;
        pstBufConfig->astOutputPortPerfBufConfig[0].eBufType                 = E_MI_SYS_BUFDATA_FRAME;
        pstBufConfig->astOutputPortPerfBufConfig[0].u64TargetPts             = pstChnRes->stInputBufInfo.u64Pts;
        pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
        pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFormat       = pstChnRes->stInputBufInfo.ePixelFormat;
        pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Width      = pstChnRes->pstNextChnRes->stUserDynamicParam.u32SourceW;
        pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Height     = pstChnRes->pstNextChnRes->stUserDynamicParam.u32SourceH;
    }
    else if (pstChnRes->bOutPortEn)
    {
        pstBufConfig->bNeedAllocOutputBuf[0]                                 = TRUE;
        pstBufConfig->astOutputPortPerfBufConfig[0].eBufType                 = E_MI_SYS_BUFDATA_FRAME;
        pstBufConfig->astOutputPortPerfBufConfig[0].u64TargetPts             = pstChnRes->stInputBufInfo.u64Pts;
        pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
        pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFormat       = pstChnRes->stInputBufInfo.ePixelFormat;
        pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Width      = pstChnRes->stOutPortParam.u32Width;
        pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Height     = pstChnRes->stOutPortParam.u32Height;
    }
    else
    {
        pstBufConfig->bNeedAllocOutputBuf[0] = FALSE;
    }
    if (MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId)
        && (pstChnRes->stInputBufInfo.ePhylayoutType == RINGBUF_FRAME_DATA || pstChnRes->pstNextChnRes || pstChnRes->bOutPortEn))
    {
        pstBufConfig->bNeedAllocOutputBuf[1]                    = TRUE;
        pstBufConfig->astOutputPortPerfBufConfig[1].eBufType    = E_MI_SYS_BUFDATA_META;
        pstBufConfig->astOutputPortPerfBufConfig[1].stMetaCfg.u32Size = 4;
    }
    eTaskPrepareRes = E_MI_SYS_TASK_PREPARE_SUCCESS;
    goto EXIT;

DROP:
    pstChnRes->u32InDropCnt++;
    pstChnRes->u32BindFrameCnt++;
    if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING && !pstChnRes->pstPrevChnRes && bNeedHandshake == TRUE
        && pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg == MI_VENC_SIDEBAND_HANDSHAKE)
    {
        pstChnRes->u8ProcDropInputPos        = 1;
        pstBufConfig->bNeedAllocOutputBuf[0] = FALSE;
        pstChnRes->u32InDropCnt--;
        eTaskPrepareRes = E_MI_SYS_TASK_PREPARE_SUCCESS;
    }
    mi_venc_RecSw(&pstChnRes->stFps1s, 1, 0);
    mi_venc_RecSw(&pstChnRes->stFps10s, 1, 0);
    mi_venc_RecSw(&pstChnRes->stFpsGop, 1, 0);
EXIT:
    CamOsMutexUnlock(&pstChnRes->semLock);
    MI_VENC_DEV_UNLOCK(pstDevRes);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_PREPARE);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_PREPARE_TO_ENQUEUE);
    MI_VENC_INFO(458, "ms[%lld] dev%u chn%u eTaskStatus:%u\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, pstChnRes->u32ChnId,
                 eTaskPrepareRes);
    return eTaskPrepareRes;
}

mi_sys_TaskStatus_e MI_VENC_PASS_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                  mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    mi_sys_TaskStatus_e      eTaskStatus = E_MI_SYS_TASK_DROP;
    MI_S32                   s32Ret;
    MI_U32                   u32ChnId;
    MI_VENC_CORE_ChnRes_t *  pstChnRes;
    MI_VENC_IMPL_InOutBuf_t *pstEncBufs;
    MI_SYS_BufInfo_t *       pstOutBufForYuv = NULL;
    MI_SYS_BufInfo_t *       pstOutBufForEs;
    MI_U16                   u16FrmIdx;
    MI_VENC_CORE_TaskInfo_t *pstTaskInfo       = NULL;
    MI_BOOL                  bNeedCancelRecord = FALSE;
    MI_U8                    u8AlignBuffH      = 0;
    MI_U8                    u8AlignBuff422H   = 0;
    MI_U32                   u32YuvBufHeight;
    MI_U32                   u32YBufferSize;
    MI_U32                   u32UVBufferSize;
    MI_S32                   bCallRgnProcess = E_MI_ERR_FAILED;
    MI_SYS_ModParaInfoArray_t stModParaInfo;
    MI_SYS_BufInfo_t *        pstModParaInfo;
    MHAL_CMDQ_CmdqInterface_t *pstCmdq;
    MI_VENC_CORE_DevRes_t *  pstDevRes = (MI_VENC_CORE_DevRes_t *)pUsrData;

    s32Ret = _MI_VENC_PASS_CheckInputTaskParam(pstMHALCMDQ, pstInputTask, pstDevRes, pstDevRes);
    if (s32Ret)
    {
        DBG_ERR(513, "Invalid InputParam 0x%x\n", s32Ret);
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
    CamOsMutexLock(&pstChnRes->semLock);
    if (pstChnRes->u8ProcDropInputPos)
    {
        goto DROP;
    }
    if (pstChnRes->bStart != TRUE || pstChnRes->bBind != TRUE)
    {
        MI_VENC_INFO(538, "ms[%lld] dev%u chn%u bStart[%u] bBind[%u]\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, u32ChnId,
                     pstChnRes->bStart, pstChnRes->bBind);
        pstChnRes->u32DropForUserFlow++;
        pstChnRes->u8ProcDropOutputPos = 18;
        goto DROP;
    }
    if (pstDevRes->bStopEnqueue)
    {
        DBG_WRN(548, "dev%u chn%u Enqueue drop for suspend\n", pstDevRes->u32DevId, u32ChnId);
        pstChnRes->u8ProcDropOutputPos = 31;
        goto DROP;
    }
    if (pstDevRes->bWaitSmallReset == TRUE || pstDevRes->bProcessTimeout == TRUE || pstDevRes->bWaitBigReset == TRUE)
    {
        pstChnRes->u32DropForDrvFlow++;
        pstChnRes->u8ProcDropOutputPos = 21;
        goto DROP;
    }
    if (MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId) && pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING && !pstChnRes->pstPrevChnRes)
    {
        u16FrmIdx = (pstChnRes->stInputBufInfo.u32SequenceNumber & 0xFF) | (pstChnRes->u8SclChnId << 8);
    }
    else
    {
        u16FrmIdx = 1 << (pstChnRes->stInputBufInfo.u32SequenceNumber % 3);
    }
    pstChnRes->stInputBufInfo.u16FrameIdx = u16FrmIdx;

    pstTaskInfo                     = MI_VENC_CORE_GetFreeTaskInfo(pstDevRes->u32DevId, pstChnRes->u32ChnId);
    pstTaskInfo->pstChnRes          = pstChnRes;
    pstTaskInfo->handle             = pstChnRes->hRingPoolHandle;
    pstTaskInfo->stOutputEsRringBuf = pstChnRes->stVencInternalBuf.stOutputEsRringBuf;
    pstTaskInfo->bOutputEs          = TRUE;
    pstTaskInfo->bOutputYuv         = FALSE;
    if (pstOutputTask)
    {
        pstOutBufForYuv = pstOutputTask->pastOutputPortBufInfo[0];
        if (pstOutBufForYuv)
        {
            pstTaskInfo->bOutputYuv = TRUE;
        }
        else
        {
            pstChnRes->u32DropForNoYuv++;
        }
        if (pstChnRes->pstNextChnRes || pstChnRes->pstPrevChnRes || pstChnRes->bOutPortEn)
        {
            pstOutBufForEs         = pstOutputTask->pastOutputPortBufInfo[1];
            pstTaskInfo->bOutputEs = pstOutBufForEs ? TRUE : FALSE;
            if (!pstTaskInfo->bOutputEs)
            {
                pstChnRes->u32DropForNoEs++;
                if (!pstOutBufForYuv)
                {
                    pstChnRes->u32DropForFrc++;
                    pstChnRes->u8ProcDropOutputPos = 22;
                    goto DROP;
                }
            }
        }
    }
    else if (MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId))
    {
        if (pstChnRes->stInputBufInfo.ePhylayoutType == RINGBUF_FRAME_DATA || pstChnRes->pstNextChnRes)
        {
            MI_VENC_KMSG(619, "ms[%lld] dev%u chn%u pstOutputTask is null\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, pstChnRes->u32ChnId);
            pstChnRes->u32DropForTaskInfo++;
            pstChnRes->u8ProcDropOutputPos = 23;
            goto DROP;
        }
    }
    s32Ret = MI_VENC_CORE_CheckYuvOutputBufSize(pstDevRes->u32DevId, pstChnRes->u32ChnId, pstOutBufForYuv);
    if (s32Ret)
    {
        pstChnRes->u32DropForTaskInfo++;
        pstChnRes->u8ProcDropOutputPos = 24;
        goto DROP;
    }

    g_mi_sys_internal_apis.mi_sys_Ringpool_GetRecordUnreadNum(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, FALSE,
                                                              &pstChnRes->u32RingBufUnreadCount);
    if (pstChnRes->u32RingBufUnreadCount)
    {
        MI_VENC_CORE_SetPollState(pstDevRes->u32DevId, pstChnRes->u32ChnId);
    }
    g_mi_sys_internal_apis.mi_sys_Ringpool_GetRecordTotalNum(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, FALSE,
                                                             &pstChnRes->u32RingBufTotalCount);
    if (pstChnRes->u32RingBufTotalCount >= pstChnRes->u32MaxStrmCnt)
    {
        MI_VENC_INFO(644, "ms[%lld] dev%u chn%u ring buffer frame count %u has exceed %d\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId,
                     u32ChnId, pstChnRes->u32RingBufTotalCount, pstChnRes->u32MaxStrmCnt);
        pstChnRes->u32DropForBufFull++;
        pstTaskInfo->bOutputEs = FALSE;
    }
    if (pstDevRes->bBspRingEnable
        && MI_VENC_CORE_GetJpeDropRecordCnt(pstChnRes) > (pstChnRes->u32MaxStrmCnt > 5 ? pstChnRes->u32MaxStrmCnt / 3 : 1))
    {
        MI_VENC_INFO(652, "ms[%lld] dev%u chn%u ring buffer reencode over %d times\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId,
                     u32ChnId, pstChnRes->u32MaxStrmCnt > 5 ? pstChnRes->u32MaxStrmCnt / 3 : 1);
        pstChnRes->u32DropForBufFull++;
        pstTaskInfo->bOutputEs = FALSE;
    }
    if (pstDevRes->bBspRingEnable && pstChnRes->u32LastBufFullCnt != pstChnRes->u32BufFullIsrCnt)
    {
        if (pstChnRes->u32RingBufUnreadCount || pstChnRes->u32RingBufTotalCount)
        {
            pstChnRes->u32DropForUserFlow++;
            pstChnRes->u8ProcDropOutputPos = 9;
            goto DROP;
        }
        pstChnRes->u32LastBufFullCnt = pstChnRes->u32BufFullIsrCnt;
        DBG_WRN(669, "dev%u chn%u output buff is too small, please adjust size or qfactor!\n", pstDevRes->u32DevId, pstChnRes->u32ChnId);
        if (pstChnRes->stInputBufInfo.ePhylayoutType != REALTIME_FRAME_DATA && pstChnRes->stInputBufInfo.ePhylayoutType != RINGBUF_FRAME_DATA)
        {
            pstChnRes->u8ProcBlockPos = 2;
            goto RETRY;
        }
        pstChnRes->u32DropForUserFlow++;
        pstChnRes->u8ProcDropOutputPos = 10;
        goto DROP;
    }
    if (pstTaskInfo->bOutputEs && !pstDevRes->bBspRingEnable)
    {
        s32Ret = g_mi_sys_internal_apis.mi_sys_RingPool_EnsureTailSpaceTimeout(pstTaskInfo->handle, 0, &pstTaskInfo->stNextFreeSpace, NULL, TRUE);
        if (s32Ret)
        {
            MI_VENC_INFO(691, "ms[%lld] dev%u chn%u mi_sys_RingPool_EnsureTailSpaceTimeout s32Ret:0x%x\n", MI_VENC_BOOT_TIME_MS(),
                         pstDevRes->u32DevId, u32ChnId, s32Ret);
            MI_VENC_DEBUG_ShowOutInfo(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
            pstChnRes->u32DropForBufFull++;
            pstTaskInfo->bOutputEs = FALSE;
        }
        else
        {
            bNeedCancelRecord = TRUE;
        }
    }
    if (!pstOutBufForYuv && !pstTaskInfo->bOutputEs)
    {
        MI_VENC_INFO(706, "ms[%lld] dev%u chn%u  drop frame\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, pstChnRes->u32ChnId);
        pstChnRes->u8ProcDropOutputPos = 25;
        goto CANCEL_RECORD;
    }
    if (pstDevRes->bBspRingEnable)
    {
        pstTaskInfo->stNextFreeSpace.PA           = pstTaskInfo->stOutputEsRringBuf.u64phyAddress;
        pstTaskInfo->stNextFreeSpace.VA_In_Kernel = pstTaskInfo->stOutputEsRringBuf.pVirtualAddress;
        pstTaskInfo->stNextFreeSpace.u32Length    = pstTaskInfo->stOutputEsRringBuf.u32Size;
    }

    if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE || pstChnRes->pstPrevChnRes)
    {
        u8AlignBuffH    = pstChnRes->pstDevRes->stAlign.stInputFrame420.u32AlignBufH;
        u8AlignBuff422H = pstChnRes->pstDevRes->stAlign.stInputFrame422.u32AlignBufH;
    }
    else if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
    {
        u8AlignBuffH    = pstChnRes->pstDevRes->stAlign.stInputRing420.u32AlignBufH;
        u8AlignBuff422H = pstChnRes->pstDevRes->stAlign.stInputRing422.u32AlignBufH;
    }
    if (pstChnRes->stInputBufInfo.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
    {
        u32YuvBufHeight = MI_VENC_ALIGN_UP(pstChnRes->stInputBufInfo.u16Height, u8AlignBuff422H);
    }
    else
    {
        u32YuvBufHeight = MI_VENC_ALIGN_UP(pstChnRes->stInputBufInfo.u16Height, u8AlignBuffH);
    }
    u32YBufferSize  = pstChnRes->stInputBufInfo.u32Stride[0] * u32YuvBufHeight;
    u32UVBufferSize = pstChnRes->stInputBufInfo.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV ? u32YBufferSize : u32YBufferSize / 2;

    pstEncBufs = &pstDevRes->stInOutBuf;
    CamOsMemset(pstEncBufs, 0, sizeof(MI_VENC_IMPL_InOutBuf_t));
    pstEncBufs->pstTaskInfo             = pstTaskInfo;
    pstEncBufs->phyInputYUVBuf1         = pstChnRes->stInputBufInfo.phyAddr[0];
    pstEncBufs->phyInputYUVBuf2         = pstChnRes->stInputBufInfo.phyAddr[1];
    pstEncBufs->u32InputYUVBuf1Size     = u32YBufferSize;
    pstEncBufs->u32InputYUVBuf2Size     = u32UVBufferSize;
    pstEncBufs->u32InputYUVBuf1Stride   = pstChnRes->stInputBufInfo.u32Stride[0];
    pstEncBufs->u32InputYUVBuf2Stride   = pstChnRes->stInputBufInfo.u32Stride[1];
    pstEncBufs->phyOutputBuf            = pstTaskInfo->stNextFreeSpace.PA;
    pstEncBufs->pVirtOutputBuf          = pstTaskInfo->stNextFreeSpace.VA_In_Kernel;
    pstEncBufs->u32OutputBufSize        = pstTaskInfo->stNextFreeSpace.u32Length;
    pstEncBufs->u16FrameIdx             = u16FrmIdx;
    pstEncBufs->u32Gradient             = pstChnRes->stInputBufInfo.stFrameIspInfo.eType == E_MI_SYS_FRAME_ISP_INFO_TYPE_GLOBAL_GRADIENT
                                              ? pstChnRes->stInputBufInfo.stFrameIspInfo.uIspInfo.u32GlobalGradient
                                              : MI_VENC_DEFAULT_GRADIENT;
    pstEncBufs->stImiBuffer.u64phyAddress = 0;
    pstEncBufs->stImiBuffer.u32Size       = pstDevRes->u32MaxSramSize;
    if (pstChnRes->stInputBufInfo.ePhylayoutType == RINGBUF_FRAME_DATA)
    {
        if (!pstChnRes->pstPrevChnRes)
        {
            pstEncBufs->eInputMode          = E_MI_VENC_IMPL_INPUT_RING;
            pstEncBufs->u16RingBufHeight    = pstChnRes->stInputBufInfo.u16Height;
            pstEncBufs->u32InputYUVBuf2Size = pstChnRes->stInputBufInfo.ePixelFormat ? u32YBufferSize / 2 : 0;
            if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING && !pstChnRes->pstPrevChnRes)
            {
                pstEncBufs->u32InputYUVBuf1Size = pstEncBufs->phyInputYUVBuf2 - pstEncBufs->phyInputYUVBuf1;
                pstEncBufs->u32InputYUVBuf2Size =
                    pstChnRes->stInputBufInfo.u32BufSize + pstEncBufs->phyInputYUVBuf1 - pstEncBufs->phyInputYUVBuf2;
                MI_VENC_INFO(779, "ms[%lld] u32BufSize:0x%x u32YBufSize:0x%x u32UVBufferSize:0x%x\n", MI_VENC_BOOT_TIME_MS(),
                             pstChnRes->stInputBufInfo.u32BufSize, u32YBufferSize, u32UVBufferSize);
            }
        }
    }
    else if (pstChnRes->stInputBufInfo.ePhylayoutType == REALTIME_FRAME_DATA)
    {
        if (pstInputTask->eRam != E_MI_SYS_DRAM)
        {
            DBG_ERR(805, "real-time mode only support dram\n");
            goto CANCEL_RECORD;
        }
        u32YBufferSize = pstInputTask->u32RamSize;
        if (pstChnRes->stInputBufInfo.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
        {
            u32YBufferSize = pstInputTask->u32RamSize * 2 / 3;
        }
        u32UVBufferSize                   = pstInputTask->u32RamSize - u32YBufferSize;
        pstEncBufs->eInputMode            = E_MI_VENC_IMPL_INPUT_RING;
        pstEncBufs->u16RingBufHeight      = pstChnRes->stInputBufInfo.u16RingBufRealTotalHeight;
        pstEncBufs->phyInputYUVBuf1       = pstInputTask->phyRamAddr;
        pstEncBufs->phyInputYUVBuf2       = pstInputTask->phyRamAddr + u32YBufferSize;
        pstEncBufs->u32InputYUVBuf1Stride = pstChnRes->stInputBufInfo.u32Stride[0];
        pstEncBufs->u32InputYUVBuf2Stride = pstChnRes->stInputBufInfo.u32Stride[1];
        pstEncBufs->u32InputYUVBuf1Size   = u32YBufferSize;
        pstEncBufs->u32InputYUVBuf2Size   = u32UVBufferSize;
    }

    pstEncBufs->u8HskModeWithIfc = 0;
    if (pstDevRes->stExtraCaps.bHwHandShakeSupport && pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg == MI_VENC_SIDEBAND_HANDSHAKE)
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

    pstModParaInfo = pstInputTask->pastInputPortBufInfo[0];
    CamOsMemset(&stModParaInfo, 0, sizeof(stModParaInfo));
    s32Ret = g_mi_sys_internal_apis.mi_sys_GetModParaInfoArray(pstModParaInfo, &stModParaInfo);
    if (s32Ret)
    {
        pstChnRes->stInputBufInfo.u32IspIsoLevel = 0;
    }
    else if (!stModParaInfo.u8SnrNum)
    {
        pstChnRes->stInputBufInfo.u32IspIsoLevel = 0;
    }
    else if (stModParaInfo.bNIRProcessed)
    {
        pstChnRes->stInputBufInfo.u32IspIsoLevel = stModParaInfo.stParaInfos[0].u32IsoGain;
    }
    else
    {
        int    num;
        MI_U32 u32Sum = 0;

        for (num = 0; num < stModParaInfo.u8SnrNum; num++)
        {
            u32Sum += stModParaInfo.stParaInfos[num].u32IsoGain;
            MI_VENC_INFO(871, "ms[%lld]  GetModParaInfoArray,num=%d,sensor=%d,iso=%d\n", MI_VENC_BOOT_TIME_MS(), num,
                         stModParaInfo.stParaInfos[num].u32SensorId, stModParaInfo.stParaInfos[num].u32IsoGain);
        }
        pstChnRes->stInputBufInfo.u32IspIsoLevel = u32Sum / stModParaInfo.u8SnrNum;
    }
    pstEncBufs->u32IsoLevel                              = pstChnRes->stInputBufInfo.u32IspIsoLevel;
    pstEncBufs->stInputCompressHeaderBuf[0].u64phyAddress = pstChnRes->stInputBufInfo.phyFbcTableAddr[0];
    pstEncBufs->stInputCompressHeaderBuf[0].u32Size       = pstChnRes->stInputBufInfo.u32FbcTableSize[0];
    pstEncBufs->stInputCompressHeaderBuf[1].u64phyAddress = pstChnRes->stInputBufInfo.phyFbcTableAddr[1];
    pstEncBufs->stInputCompressHeaderBuf[1].u32Size       = pstChnRes->stInputBufInfo.u32FbcTableSize[1];
    if (pstChnRes->stInputBufInfo.ePhylayoutType == RINGBUF_FRAME_DATA && pstChnRes->pstPrevChnRes
        && (pstEncBufs->u32InputYUVBuf1Stride != pstDevRes->u16SubChannelMaxStride
            || pstEncBufs->u32InputYUVBuf1Stride != pstEncBufs->u32InputYUVBuf2Stride))
    {
        DBG_WRN(898, "input stride[%u,%u] not equal to buff stride %u\n", pstEncBufs->u32InputYUVBuf1Stride, pstEncBufs->u32InputYUVBuf2Stride,
                pstDevRes->u16SubChannelMaxStride);
    }
    if (pstOutBufForYuv)
    {
        pstEncBufs->stOutputYuvBuf[0].u32Srtide       = pstOutBufForYuv->stFrameData.u32Stride[0];
        pstEncBufs->stOutputYuvBuf[1].u32Srtide       = pstOutBufForYuv->stFrameData.u32Stride[1];
        pstEncBufs->stOutputYuvBuf[0].u64phyAddress   = pstOutBufForYuv->stFrameData.phyAddr[0];
        pstEncBufs->stOutputYuvBuf[0].pVirtualAddress = pstOutBufForYuv->stFrameData.pVirAddr[0];
        pstEncBufs->stOutputYuvBuf[0].u32Size         = pstOutBufForYuv->stFrameData.phyAddr[1] - pstOutBufForYuv->stFrameData.phyAddr[0];
        pstEncBufs->stOutputYuvBuf[1].u64phyAddress   = pstOutBufForYuv->stFrameData.phyAddr[1];
        pstEncBufs->stOutputYuvBuf[1].pVirtualAddress = pstOutBufForYuv->stFrameData.pVirAddr[1];
        pstEncBufs->stOutputYuvBuf[1].u32Size =
            pstOutBufForYuv->stFrameData.u32BufSize + pstOutBufForYuv->stFrameData.phyAddr[0] - pstOutBufForYuv->stFrameData.phyAddr[1];
        if (pstChnRes->pstNextChnRes)
        {
            pstEncBufs->stOutputYuvResolution.u32Width  = pstChnRes->pstNextChnRes->stUserDynamicParam.u32SourceW;
            pstEncBufs->stOutputYuvResolution.u32Height = pstChnRes->pstNextChnRes->stUserDynamicParam.u32SourceH;
        }
        else if (pstChnRes->bOutPortEn)
        {
            pstEncBufs->stOutputYuvResolution.u32Width  = pstChnRes->stOutPortParam.u32Width;
            pstEncBufs->stOutputYuvResolution.u32Height = pstChnRes->stOutPortParam.u32Height;
        }
    }
    if (pstTaskInfo->bOutputEs)
    {
        pstEncBufs->bRequestI         = pstChnRes->bRequestIdr;
        pstChnRes->bRequestIdr        = FALSE;
        pstChnRes->bRequestIdrInstant = FALSE;
        pstEncBufs->bForceSkip        = pstChnRes->bForceSkip;
        pstChnRes->bForceSkip         = FALSE;
        pstEncBufs->s8QpOffset        = pstChnRes->stFLCtx.u8AbortCnt
                                 * (MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId) ? (MI_S8)g_stMiVencModParam.discard_dqp
                                                                                   : (MI_S8)g_stMiVencModParam.discard_dqf);
    }
    if (pstChnRes->eInputFormat != pstChnRes->stInputBufInfo.ePixelFormat)
    {
        if (MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId))
        {
            DBG_ERR(950, "dev%u chn%u yuv format(%d) not support\n", pstDevRes->u32DevId, pstChnRes->u32ChnId,
                    pstChnRes->stInputBufInfo.ePixelFormat);
            pstChnRes->u32DropForTaskInfo++;
            pstChnRes->u8ProcDropOutputPos = 27;
            goto CANCEL_RECORD;
        }
        pstChnRes->eInputFormat = pstChnRes->stInputBufInfo.ePixelFormat;
        MI_VENC_CORE_SetInputPortBufExtConf(pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->eBindType);
        pstChnRes->u32SetParam |= MI_VENC_PARAM_STREAM | MI_VENC_PARAM_RESOLUTION;
        if (pstChnRes->stUserDynamicParam.stUserCrop.bEnable)
        {
            pstChnRes->u32SetParam |= MI_VENC_PARAM_CROP;
        }
    }
    MI_VENC_DEBUG_DumpInputBuf(pstDevRes->u32DevId, u32ChnId);
    s32Ret = MI_VENC_CORE_SetDynamicAttr(pstDevRes->u32DevId, u32ChnId);
    if (s32Ret == MI_ERR_VENC_BUSY)
    {
        MI_VENC_INFO(981, "ms[%lld] dev%u chn%u MI_VENC_CORE_SetDynamicAttr busy s32Ret:0x%x\n", MI_VENC_BOOT_TIME_MS(),
                     pstDevRes->u32DevId, u32ChnId, s32Ret);
        if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            pstChnRes->u8ProcDropOutputPos = 9;
            goto CANCEL_RECORD;
        }
        pstChnRes->u8ProcBlockPos = 3;
        goto RETRY_CANCEL_RECORD;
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
            pstChnRes->u8ProcDropOutputPos = 28;
            goto CANCEL_RECORD;
        }
    }
    pstChnRes->u32CustMapEnCnt++;

    if (MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId))
    {
        MI_VENC_RGN_AllocMemCmdq(pstDevRes->u32DevId, pstChnRes->u32ChnId);
    }
    pstCmdq = pstChnRes->pstRgnMemCmdq;
    if (pstCmdq && MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId))
    {
        pstCmdq->MHAL_CMDQ_MemCmdqAbortBuf(pstCmdq);
    }
    else
    {
        pstCmdq = NULL;
    }
    if (pstMHALCMDQ && MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId))
    {
        pstCmdq = pstMHALCMDQ;
    }
    if (pstCmdq && pstDevRes->stExtraCaps.bGopSupport)
    {
        bCallRgnProcess = MI_VENC_RGN_Process(pstDevRes->u32DevId, u32ChnId, pstCmdq, pstInputTask, pstTaskInfo->bOutputEs);
    }
    pstEncBufs->pCmdQ                          = pstCmdq;
    pstTaskInfo->u32HasEncodeSize              = 0;
    pstTaskInfo->stNextFreeSpace.u64Pts        = pstChnRes->stInputBufInfo.u64Pts;
    pstTaskInfo->stNextFreeSpace.u64SeqNum     = pstChnRes->u64SeqNum;
    pstTaskInfo->stNextFreeSpace.u64ExtFlags   = 0;
    pstTaskInfo->stNextFreeSpace.u64ExtFlags   = pstChnRes->stChnAttr.stVeAttr.eType << 1;
    pstTaskInfo->stNextFreeSpace.bEndOfStream  = pstChnRes->stInputBufInfo.bEndOfStream;
    pstTaskInfo->stNextFreeSpace.u32Gradient   = pstEncBufs->u32Gradient;
    pstTaskInfo->stNextFreeSpace.u16ChnId      = pstChnRes->u32ChnId;
    pstTaskInfo->phyInputYUVBuf1               = pstEncBufs->phyInputYUVBuf1;
    pstTaskInfo->u32InputYUVSize               = pstChnRes->stInputBufInfo.u32BufSize;
    pstTaskInfo->eBufState                     = E_MI_VENC_BUFSTATE_ENCODE;
    MI_VENC_CORE_AddTaskInfo(pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo);
    MI_VENC_INFO(1085, "ms[%lld] dev%u chn%u seq%llu frmIdx:sys(%u)->mhal(%u) ring:height%u mode%u imi:(0x%llx 0x%x %u)\n",
                 MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->u64SeqNum,
                 pstChnRes->stInputBufInfo.u32SequenceNumber, pstEncBufs->u16FrameIdx, pstEncBufs->u16RingBufHeight, pstEncBufs->eInputMode,
                 pstEncBufs->stImiBuffer.u64phyAddress, pstEncBufs->stImiBuffer.u32Size, pstEncBufs->stImiBuffer.u32Srtide);
    MI_VENC_INFO(1091,
                 "ms[%lld] YBuf(0x%llx %u 0x%x) UVBuf(0x%llx %u 0x%x) YHeadBuf(0x%llx 0x%x) UVHeaderBuf(0x%llx 0x%x) pCmdQ:0x%px\n",
                 MI_VENC_BOOT_TIME_MS(), pstEncBufs->phyInputYUVBuf1, pstEncBufs->u32InputYUVBuf1Stride, pstEncBufs->u32InputYUVBuf1Size,
                 pstEncBufs->phyInputYUVBuf2, pstEncBufs->u32InputYUVBuf2Stride, pstEncBufs->u32InputYUVBuf2Size,
                 pstEncBufs->stInputCompressHeaderBuf[0].u64phyAddress, pstEncBufs->stInputCompressHeaderBuf[0].u32Size,
                 pstEncBufs->stInputCompressHeaderBuf[1].u64phyAddress, pstEncBufs->stInputCompressHeaderBuf[1].u32Size, pstEncBufs->pCmdQ);
    MI_VENC_INFO(1099, "ms[%lld] Output(p0x%llx v0x%px s0x%x) gradient:%u OutputYuv(Y:0x%llx 0x%px 0x%x %u UV:0x%llx 0x%px 0x%x %u)\n",
                 MI_VENC_BOOT_TIME_MS(), pstEncBufs->phyOutputBuf, pstEncBufs->pVirtOutputBuf, pstEncBufs->u32OutputBufSize,
                 pstEncBufs->u32Gradient, pstEncBufs->stOutputYuvBuf[0].u64phyAddress, pstEncBufs->stOutputYuvBuf[0].pVirtualAddress,
                 pstEncBufs->stOutputYuvBuf[0].u32Size, pstEncBufs->stOutputYuvBuf[0].u32Srtide, pstEncBufs->stOutputYuvBuf[1].u64phyAddress,
                 pstEncBufs->stOutputYuvBuf[1].pVirtualAddress, pstEncBufs->stOutputYuvBuf[1].u32Size,
                 pstEncBufs->stOutputYuvBuf[1].u32Srtide);
    s32Ret = MI_VENC_CORE_ValidBufferSize(pstDevRes->u32DevId, u32ChnId, pstEncBufs);
    if (s32Ret)
    {
        if (pstChnRes->u32BindFrameCnt < 4)
        {
            DBG_WRN(1112, "[AT_IGNORE]dev%d chn%d valid bufsize err:0x%x\n", pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        }
        else
        {
            DBG_ERR(1116, "dev%d chn%d valid bufsize err:0x%x\n", pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        }
        pstChnRes->u32DropForTaskInfo++;
        pstChnRes->u8ProcDropOutputPos = 20;
        goto CANCEL_RECORD;
    }
    CamOsTimerModify(&pstChnRes->monitor_timer, MI_VENC_MONITOR_TIMEOUT);
    if (!pstChnRes->bStreamOn)
    {
        pstChnRes->u32DropForUserFlow++;
        pstChnRes->u8ProcDropOutputPos = 30;
        goto CANCEL_RECORD;
    }
    s32Ret = pstDevRes->pstHalDevCb->EncodeOneFrame(pstChnRes->hInst, pstEncBufs);
    if (s32Ret)
    {
        DBG_ERR(1150, "dev%u chn%u EncodeOneFrame s32Ret:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
        if (s32Ret == E_MI_ERR_BUSY)
        {
            pstChnRes->u8ProcBlockPos = 4;
            goto RETRY_CANCEL_RECORD;
        }
        pstChnRes->u32DropForDrvFlow++;
        pstChnRes->u8ProcDropOutputPos = 29;
        goto CANCEL_RECORD;
    }
    MI_VENC_CORE_EncodeTimeRecordStart(pstChnRes);
    if (pstDevRes->bHasReset)
    {
        CamOsGetMonotonicTime(&pstDevRes->stResetTimeEnd);
        pstDevRes->u32LastResetTime = CamOsTimeDiff(&pstDevRes->stResetTimeStart, &pstDevRes->stResetTimeEnd, CAM_OS_TIME_DIFF_MS);
        pstDevRes->bHasReset        = FALSE;
    }
    CamOsGetMonotonicTime(&pstTaskInfo->stEnqueTime);
    CamOsAtomicIncReturn(&pstChnRes->stAtomTaskCnt);
    CamOsAtomicIncReturn(&pstDevRes->stAtomTaskCnt);
    if (pstDevRes->u32LastEnqChnId == u32ChnId)
    {
        pstDevRes->u32ContinuousEnqCnt++;
    }
    else
    {
        pstDevRes->u32LastEnqChnId = u32ChnId;
    }
    if (!pstChnRes->b2PoolExistandSwitchedto2nd && pstChnRes->htmpRingPoolHandle)
    {
        pstChnRes->ref_cnt++;
    }
    if (pstTaskInfo->bOutputEs == TRUE)
    {
        if (pstChnRes->u32ReceiveFrameCnt)
        {
            pstChnRes->u32ReceiveFrameCnt--;
        }
        pstChnRes->u32InFrameCnt++;
    }
    pstChnRes->eInstanceStatus = E_MI_VENC_IMPL_TASK_IDLE;
    if (pstTaskInfo->bOutputYuv == TRUE)
    {
        pstChnRes->u32InYuvCnt++;
    }
    pstChnRes->u32InTotalCnt++;
    eTaskStatus = E_MI_SYS_TASK_RUNING;
    goto EXIT;

CANCEL_RECORD:
    bCallRgnProcess = E_MI_ERR_FAILED;
    if (bNeedCancelRecord == TRUE && pstTaskInfo->bOutputEs && !pstDevRes->bBspRingEnable)
    {
        s32Ret = g_mi_sys_internal_apis.mi_sys_RingPool_CancelUnFinishedTailRecord(pstTaskInfo->handle, &pstTaskInfo->stNextFreeSpace, 0, 0);
        if (s32Ret)
        {
            DBG_ERR(1250, "dev%u chn%u CannelTailRecord ret=%d\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
        }
    }
DROP:
    s32Ret = MI_VENC_CORE_SetCustomMap(pstDevRes->u32DevId, u32ChnId);
    if (s32Ret)
    {
        DBG_ERR(1258, "dev%u chn%u SetCustomMap err:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
    }
    MI_VENC_CORE_PutTaskInfo(pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo);
    if (!bCallRgnProcess && pstDevRes->stExtraCaps.bGopSupport)
    {
        MI_VENC_RGN_NotifyFrameDone(pstDevRes->u32DevId, u32ChnId, FALSE, pstInputTask);
    }
    if (MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId))
    {
        MI_VENC_RGN_FreeMemCmdq(pstDevRes->u32DevId, pstInputTask->u16ChnId);
    }
    pstChnRes->u32InDropCnt++;
    if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING && !pstChnRes->pstPrevChnRes && pstChnRes->bStart == TRUE
        && pstChnRes->bBind == TRUE && pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg == MI_VENC_SIDEBAND_HANDSHAKE)
    {
        pstEncBufs                    = &pstDevRes->stInOutBuf;
        pstChnRes->u8ProcDropInputPos = 1;
        CamOsMemset(pstEncBufs, 0, sizeof(MI_VENC_IMPL_InOutBuf_t));
        pstEncBufs->bDropFrame  = TRUE;
        pstEncBufs->u16FrameIdx = (pstInputTask->pastInputPortBufInfo[0]->u32SequenceNumber & 0xFF) | (pstChnRes->u8SclChnId << 8);
        MI_VENC_CORE_InitDropTaskInfo(pstChnRes);
        pstDevRes->pstHalDevCb->EncodeOneFrame(pstChnRes->hInst, pstEncBufs);
        CamOsAtomicIncReturn(&pstChnRes->stAtomTaskCnt);
        CamOsAtomicIncReturn(&pstDevRes->stAtomTaskCnt);
        pstChnRes->eInstanceStatus = E_MI_VENC_IMPL_TASK_IDLE;
        eTaskStatus                = E_MI_SYS_TASK_RUNING;
    }
    mi_venc_RecSw(&pstChnRes->stFps1s, 1, 0);
    mi_venc_RecSw(&pstChnRes->stFps10s, 1, 0);
    mi_venc_RecSw(&pstChnRes->stFpsGop, 1, 0);
    goto EXIT;

RETRY_CANCEL_RECORD:
    if (bNeedCancelRecord == TRUE && pstTaskInfo->bOutputEs && !pstDevRes->bBspRingEnable)
    {
        s32Ret = g_mi_sys_internal_apis.mi_sys_RingPool_CancelUnFinishedTailRecord(pstTaskInfo->handle, &pstTaskInfo->stNextFreeSpace, 0, 0);
        if (s32Ret)
        {
            DBG_ERR(1307, "dev%u chn%u CannelTailRecord ret=%d\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
        }
    }
RETRY:
    MI_VENC_CORE_PutTaskInfo(pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo);
    if (!bCallRgnProcess && pstDevRes->stExtraCaps.bGopSupport)
    {
        MI_VENC_RGN_NotifyFrameDone(pstDevRes->u32DevId, u32ChnId, FALSE, pstInputTask);
    }
    if (MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId))
    {
        MI_VENC_RGN_FreeMemCmdq(pstDevRes->u32DevId, pstInputTask->u16ChnId);
    }
    pstChnRes->u32InBlockCnt++;
    eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
EXIT:
    if (MI_VENC_DEBUG_IsDropOutputTask(pstDevRes->u32DevId, pstChnRes->u32ChnId) == TRUE)
    {
        MI_VENC_CORE_ReleaseRingPoolRecords(pstDevRes->u32DevId, u32ChnId);
    }
    if (eTaskStatus != E_MI_SYS_TASK_RETRY_LATER)
    {
        pstChnRes->u32BindFrameCnt++;
    }
    CamOsMutexUnlock(&pstChnRes->semLock);
    MI_VENC_DEV_UNLOCK(pstDevRes);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_ENQUEUE);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_ENQUEUE_TO_BARRIER);
    MI_VENC_INFO(1236, "ms[%lld] dev%u chn%u eTaskStatus:%u\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, pstChnRes->u32ChnId, eTaskStatus);
    return eTaskStatus;
}

MI_S32 MI_VENC_PASS_BarrierInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                     mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_S32                 s32Ret;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_VENC_CORE_DevRes_t *pstDevRes = (MI_VENC_CORE_DevRes_t *)pUsrData;
    MI_S32                 s32ChnTaskCnt;
    MI_U32                 u32ChnId;

    s32Ret = _MI_VENC_PASS_CheckInputTaskParam(pstMHALCMDQ, pstInputTask, pstDevRes, pstDevRes);
    if (s32Ret)
    {
        DBG_ERR(1343, "Invalid InputParam 0x%x\n", s32Ret);
        return s32Ret;
    }
    u32ChnId  = pstInputTask->u16ChnId;
    pstChnRes = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId, u32ChnId);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_ENQUEUE_TO_BARRIER);
    MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_BARRIER_TO_BARRIER);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_BARRIER);
    MI_VENC_DEV_LOCK(pstDevRes);
    CamOsMutexLock(&pstChnRes->semLock);
    if (pstChnRes->bStart != TRUE)
    {
        DBG_ERR(1360, "dev%u chn%u stop\n", pstDevRes->u32DevId, pstChnRes->u32ChnId);
        s32Ret = E_MI_ERR_CHN_NOT_STARTED;
        goto EXIT;
    }
    s32ChnTaskCnt = CamOsAtomicRead(&pstChnRes->stAtomTaskCnt);
    if (!s32ChnTaskCnt || s32ChnTaskCnt > pstChnRes->u8MaxTaskCnt)
    {
        DBG_ERR(1369, "dev%u chn%u s32ChnTaskCnt[%u] is wrong, please check\n", pstDevRes->u32DevId, u32ChnId, s32ChnTaskCnt);
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
    if (pstDevRes->pstHalDevCb && pstDevRes->pstHalDevCb->BarrierOneFrame)
    {
        pstDevRes->pstHalDevCb->BarrierOneFrame(pstChnRes->hInst);
    }
EXIT:
    CamOsMutexUnlock(&pstChnRes->semLock);
    MI_VENC_DEV_UNLOCK(pstDevRes);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_BARRIER);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_BARRIER_TO_CHECK);
    MI_VENC_INFO(1386, "ms[%lld] dev%u chn%u s32Ret:0x%x\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
    return s32Ret;
}

mi_sys_TaskStatus_e MI_VENC_PASS_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                      MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData)
{
    mi_sys_TaskStatus_e            eTaskStatus = E_MI_SYS_TASK_RUNING;
    MI_S32                         s32Ret;
    MI_U32                         u32ChnId;
    MI_VENC_CORE_ChnRes_t *        pstChnRes;
    MI_VENC_CORE_DevRes_t *        pstDevRes = (MI_VENC_CORE_DevRes_t *)pUsrData;
    MI_U32                         u32InputTaskTimeOutMS;
    MI_VENC_CORE_TaskInfo_t *      pstTaskInfo;
    CamOsTimespec_t                stCheckTime;
    MI_U64                         u64RunningMillsec;
    MI_U32                         u32SmoothTimeoutMS;
    MI_U32                         u32FrameTimeoutMS;
    MI_SYS_FrameData_PhySignalType ePhylayoutType;

    s32Ret = _MI_VENC_PASS_CheckInputTaskParam(pstMHALCMDQ, pstInputTask, pstDevRes, pstDevRes);
    if (s32Ret)
    {
        DBG_ERR(1410, "Invalid InputParam 0x%x\n", s32Ret);
        return E_MI_SYS_TASK_DROP;
    }
    u32ChnId       = pstInputTask->u16ChnId;
    ePhylayoutType = NORMAL_FRAME_DATA;
    if (pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        ePhylayoutType = pstInputTask->pastInputPortBufInfo[0]->stFrameData.ePhylayoutType;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId, u32ChnId);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_BARRIER_TO_CHECK);
    MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_CHECK_TO_CHECK);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_CHECK);
    MI_VENC_DEV_LOCK(pstDevRes);
    CamOsMutexLock(&pstChnRes->semLock);
    pstTaskInfo = MI_VENC_CORE_GetFirstTaskInfo(pstChnRes);
    if (pstChnRes->bStart != TRUE)
    {
        goto DROP;
    }
    if (pstDevRes->bProcessTimeout == TRUE || pstDevRes->bWaitBigReset == TRUE)
    {
        DBG_WRN(1447, "dev%u chn%u drop frame\n", pstDevRes->u32DevId, u32ChnId);
        goto DROP;
    }
    u32InputTaskTimeOutMS = MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId) ? MI_VENC_H26X_TIMEOUT_MS : MI_VENC_JPEG_TIMEOUT_MS;
    u32FrameTimeoutMS     = pstChnRes->stFrcStat.stFrmRate.u32Num
                                ? pstChnRes->stFrcStat.stFrmRate.u32Den * 8000 / pstChnRes->stFrcStat.stFrmRate.u32Num
                                : 0;
    u32SmoothTimeoutMS    = MI_VENC_CORE_GetSmoothEncodeTime(pstChnRes) ? MI_VENC_CORE_GetSmoothEncodeTime(pstChnRes) * 2 : u32InputTaskTimeOutMS;
    CamOsGetMonotonicTime(&stCheckTime);
    u64RunningMillsec = CamOsTimeDiff(&pstTaskInfo->stEnqueTime, &stCheckTime, CAM_OS_TIME_DIFF_MS);
    u64RunningMillsec = u64RunningMillsec > u64MillsecAfterTaskEnqueued ? u64MillsecAfterTaskEnqueued : u64RunningMillsec;
    CamOsMemset(&pstChnRes->eInstanceStatus, 0, sizeof(pstChnRes->eInstanceStatus));
    s32Ret = pstDevRes->pstHalDevCb->CheckInstanceStatus(pstChnRes->hInst, &pstChnRes->eInstanceStatus);
    if (s32Ret)
    {
        DBG_ERR(1601, "dev%u chn%u CheckInstanceStatus err:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
        goto DROP;
    }
    switch (pstChnRes->eInstanceStatus)
    {
        case E_MI_VENC_IMPL_TASK_IDLE:
            goto RUNNING;
        case E_MI_VENC_IMPL_TASK_DONE:
            if (pstTaskInfo->eBufState == E_MI_VENC_BUFSTATE_BUF_OVERRIDE)
            {
                goto CANCEL_RECORD;
            }
            MI_VENC_DEBUG_UpdateForceResetFrameCount(pstDevRes->u32DevId, pstChnRes->u32ChnId);
            if (MI_VENC_DEBUG_NeedForceReset(pstDevRes->u32DevId, pstChnRes->u32ChnId))
            {
                s32Ret = MI_VENC_CORE_PreResetCodec(pstDevRes, pstChnRes);
                if (s32Ret == -1)
                {
                    goto RUNNING;
                }
            }
            pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_DONE;
            eTaskStatus            = E_MI_SYS_TASK_DONE;
            goto EXIT;
        case E_MI_VENC_IMPL_TASK_BUSY:
            if (pstDevRes->bBspRingEnable && MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId)
                && pstTaskInfo->eBufState == E_MI_VENC_BUFSTATE_BUF_FULL)
            {
                s32Ret = MI_VENC_DRVCFG_MhalVencEncodeCancel(pstDevRes->u32DevId, pstChnRes->u32ChnId);
                if (s32Ret)
                {
                    goto RUNNING;
                }
                goto DROP;
            }
            MI_VENC_DEBUG_UpdateForceResetFrameCount(pstDevRes->u32DevId, pstChnRes->u32ChnId);

            if ((u64RunningMillsec >= MI_VENC_MAX(u32InputTaskTimeOutMS, u32SmoothTimeoutMS) && ePhylayoutType == NORMAL_FRAME_DATA)
                || u64RunningMillsec >= MI_VENC_MAX(u32FrameTimeoutMS, MI_VENC_MAX(u32InputTaskTimeOutMS, u32SmoothTimeoutMS))
                || MI_VENC_DEBUG_NeedForceReset(pstDevRes->u32DevId, pstChnRes->u32ChnId))
            {
                DBG_WRN(1520,
                        "dev%u chn%u process data[%u] exceed AfterEnque[%llu, %llu, %u, %u]ms status:%u realfps:%u/%u\n",
                        pstDevRes->u32DevId, u32ChnId, ePhylayoutType, u64RunningMillsec, u64MillsecAfterTaskEnqueued, u32InputTaskTimeOutMS,
                        u32SmoothTimeoutMS, pstChnRes->eInstanceStatus, pstChnRes->stFrcStat.stFrmRate.u32Num,
                        pstChnRes->stFrcStat.stFrmRate.u32Den);
                pstDevRes->bBigResetForSubStream = TRUE;
                s32Ret                           = MI_VENC_CORE_PreResetCodec(pstDevRes, pstChnRes);
                if (s32Ret == -1)
                {
                    goto RUNNING;
                }
                break;
            }
            MI_VENC_INFO(1541, "ms[%lld] dev%u chn%u wait process done AfterEnque[%llu, %llu]ms status:%u\n", MI_VENC_BOOT_TIME_MS(),
                         pstDevRes->u32DevId, u32ChnId, u64RunningMillsec, u64MillsecAfterTaskEnqueued, pstChnRes->eInstanceStatus);
            goto RUNNING;
        case E_MI_VENC_IMPL_TASK_HW_TIMEOUT:
            pstDevRes->bWaitSmallReset = TRUE;
            DBG_WRN(1553, "dev%u chn%u data[%u] small\n", pstDevRes->u32DevId, u32ChnId, ePhylayoutType);
            if (!MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId))
            {
                MI_VENC_DRVCFG_MhalVencEncodeCancel(pstDevRes->u32DevId, pstChnRes->u32ChnId);
                goto RUNNING;
            }
            CamOsGetMonotonicTime(&pstDevRes->stResetTimeStart);
            pstDevRes->bSmallResetForSubStream = TRUE;
            g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0, -1, FALSE);
            break;
        case E_MI_VENC_IMPL_TASK_DROP:
            s32Ret = MI_VENC_DRVCFG_MhalVencEncodeCancel(pstDevRes->u32DevId, pstChnRes->u32ChnId);
            if (s32Ret)
            {
                DBG_WRN(1583, "dev%u chn%u cancel fail\n", pstDevRes->u32DevId, u32ChnId);
            }
            goto DROP;
        default:
            DBG_ERR(1591, "dev%u chn%u CheckInstanceStatus[%u]\n", pstDevRes->u32DevId, u32ChnId, pstChnRes->eInstanceStatus);
            goto DROP;
    }

    if (MI_VENC_DEBUG_IsProcfsEnableRecover(pstDevRes->u32DevId))
    {
        MI_VENC_DEBUG_DumpMhalRegWhenHang(pstDevRes->u32DevId);
        pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_RECOVER;
        goto CANCEL_RECORD;
    }
    DBG_WRN(1609, "dev%u chn%u wait process done MillsecAfterTaskEnqueued[%llu, %llu]\n", pstDevRes->u32DevId, u32ChnId, u64RunningMillsec,
            u64MillsecAfterTaskEnqueued);
RUNNING:
    eTaskStatus = E_MI_SYS_TASK_RUNING;
    mi_venc_RecSw(&pstChnRes->stFps1s, 1, 0);
    mi_venc_RecSw(&pstChnRes->stFps10s, 1, 0);
    mi_venc_RecSw(&pstChnRes->stFpsGop, 1, 0);
    goto EXIT;

DROP:
    pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_DROP;
CANCEL_RECORD:
    if (pstTaskInfo->bOutputEs && !pstDevRes->bBspRingEnable)
    {
        s32Ret = g_mi_sys_internal_apis.mi_sys_RingPool_CancelUnFinishedTailRecord(pstTaskInfo->handle, &pstTaskInfo->stNextFreeSpace, 0, 0);
        if (s32Ret)
        {
            DBG_ERR(1626, "dev%u chn%u CannelTailRecord ret=%d\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
        }
    }
    MI_VENC_DEBUG_DelBufferFullRecord(pstDevRes->u32DevId, u32ChnId);
    eTaskStatus = E_MI_SYS_TASK_DROP;
EXIT:
    pstChnRes->eLastCheckInTaskStatus = eTaskStatus;
    CamOsMutexUnlock(&pstChnRes->semLock);
    MI_VENC_DEV_UNLOCK(pstDevRes);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_CHECK);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_CHECK_TO_DEQUEUE);
    MI_VENC_INFO(1642, "ms[%lld] dev%u chn%u eTaskStatus:%u\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, pstChnRes->u32ChnId, eTaskStatus);
    return eTaskStatus;
}

static MI_S32 _MI_VENC_PASS_AbortFrame(MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_S32  s32Ret   = MI_SUCCESS;
    MI_BOOL u8IsH26x = MI_VENC_CORE_IsH26xDevice(pstChnRes->pstDevRes->u32DevId);

    DBG_WRN(1667, "dev%u chn%u discard, generate next GOP.SuperFrmMode:%u IFrmBitsThr:%u PFrmBitsThr:%u\n", pstChnRes->pstDevRes->u32DevId,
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
    mi_sys_TaskStatus_e           eTaskStatus = E_MI_SYS_TASK_DROP;
    MI_S32                        s32Ret;
    MI_U32                        u32ChnId;
    MI_VENC_CORE_ChnRes_t *       pstChnRes;
    MI_VENC_CORE_DevRes_t *       pstDevRes = (MI_VENC_CORE_DevRes_t *)pUsrData;
    MI_VENC_IMPL_EncResult_t      stEncResult;
    MI_VENC_CORE_TaskInfo_t *     pstTaskInfo = NULL;
    MI_VENC_CORE_TaskInfo_t *     pos;
    MI_VENC_CORE_TaskInfo_t *     n;
    MI_BOOL                       bAfterCurrentTask = FALSE;
    MI_S32                        s32DevTaskCnt;
    MI_U32                        u32ResetTry;
    MI_VENC_DRVCFG_HalDevCb_t *   pstHalDevCb;
    MI_VENC_IMPL_InstanceStatus_e eInstanceStatus = E_MI_VENC_IMPL_TASK_IDLE;

    s32Ret = _MI_VENC_PASS_CheckInputTaskParam(pstMHALCMDQ, pstInputTask, pstDevRes, pstDevRes);
    if (s32Ret)
    {
        DBG_ERR(1698, "Invalid InputParam 0x%x\n", s32Ret);
        return E_MI_SYS_TASK_DROP;
    }
    u32ChnId    = pstInputTask->u16ChnId;
    pstChnRes   = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId, u32ChnId);
    pstHalDevCb = pstDevRes->pstHalDevCb;
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_CHECK_TO_DEQUEUE);
    MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_DEQUEUE_TO_DEQUEUE);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_DEQUEUE);
    MI_VENC_DEV_LOCK(pstDevRes);
    CamOsMutexLock(&pstChnRes->semLock);
    pstTaskInfo = MI_VENC_CORE_GetFirstTaskInfo(pstChnRes);
    if (pstChnRes->bStart != TRUE)
    {
        MI_VENC_INFO(1716, "ms[%lld] dev%u chn%u stop\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, u32ChnId);
        pstChnRes->u8ProcRewindPos = 1;
        goto DROP;
    }
    if (pstChnRes->u8ProcDropInputPos == 1 && (pstDevRes->bProcessTimeout == TRUE || pstDevRes->bWaitSmallReset == TRUE))
    {
        pstChnRes->u8ProcDropInputPos = 0;
    }
    if (pstChnRes->u8ProcDropInputPos == 1)
    {
        CamOsMemset(&stEncResult, 0, sizeof(stEncResult));
        MI_VENC_DRVCFG_MhalVencEncDone(pstDevRes->u32DevId, pstChnRes->u32ChnId, &stEncResult);
        pstChnRes->u8ProcDropInputPos = 0;
        CamOsAtomicDecReturn(&pstChnRes->stAtomTaskCnt);
        CamOsAtomicDecReturn(&pstDevRes->stAtomTaskCnt);
        CamOsMutexUnlock(&pstChnRes->semLock);
        MI_VENC_DEV_UNLOCK(pstDevRes);
        return E_MI_SYS_TASK_DROP;
    }
    if (pstTaskInfo->eBufState == E_MI_VENC_BUFSTATE_RECOVER || pstDevRes->bWaitSmallReset == TRUE || pstDevRes->bProcessTimeout == TRUE
        || pstDevRes->bWaitBigReset == TRUE)
    {
        DBG_WRN(1739,
                "dev%u chn%u eBufState:%u InCnt:%u OutCnt:%u IsrCnt:[Done%u bufFull%u sliceDone%u ringFull%u reenc%u timeout%u other%u "
                "total%u]\n",
                pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo->eBufState, pstChnRes->u32InFrameCnt, pstChnRes->u32OutFrameCnt,
                pstDevRes->u32FrmDoneIsrCnt, pstDevRes->u32BufFullIsrCnt, pstDevRes->u32SliceDoneIsrCnt, pstDevRes->u32RingFullIsrCnt,
                pstDevRes->u32ReEncIsrCnt, pstDevRes->u32HwTimeoutIsrCnt, pstDevRes->u32OtherIsrCnt, pstDevRes->u32IsrCnt);
        if (MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId))
        {
            if (pstDevRes->bProcessTimeout == TRUE)
            {
                pstChnRes->u8ProcRewindPos = 3;
                goto DROP;
            }
        }
        else if (pstDevRes->bWaitBigReset == TRUE)
        {
            MI_VENC_CORE_TaskInfo_t *pstTaskInfoTmp =
                CAM_OS_LIST_ENTRY(pstDevRes->list_head_task_info_of_device.pPrev, MI_VENC_CORE_TaskInfo_t, list_entry_task_info_of_device);

            if (pstTaskInfo == pstTaskInfoTmp)
            {
                pstDevRes->bWaitBigReset = FALSE;
                DBG_WRN(1768, "dev%u chn%u cmdq recover sucess\n", pstDevRes->u32DevId, u32ChnId);
            }
            pstChnRes->u8ProcRewindPos = 4;
            goto DROP;
        }
    }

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
    if (MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId))
    {
        pstDevRes->pstHalDevCb->CheckInstanceStatus(pstChnRes->hInst, &eInstanceStatus);
    }
    CamOsMemset(&stEncResult, 0, sizeof(stEncResult));
    s32Ret                   = MI_VENC_DRVCFG_MhalVencEncDone(pstDevRes->u32DevId, pstChnRes->u32ChnId, &stEncResult);
    pstChnRes->u32PicNumIntra = stEncResult.stFrameInfo.u32IntraCount;
    pstChnRes->u32PicNumMerge = stEncResult.stFrameInfo.u32MergeCount;
    pstChnRes->u32PicNumSkip  = stEncResult.stFrameInfo.u32SkipCount;
    if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING && !pstChnRes->pstPrevChnRes && stEncResult.stFrameInfo.u32DropCnt)
    {
        pstChnRes->u32MhalDropCnt = stEncResult.stFrameInfo.u32DropCnt;
        pstChnRes->u8SclFrmIdx    = stEncResult.stFrameInfo.u8SclFrmIdx;
        MI_VENC_INFO(1812, "ms[%lld] dev%u chn%u mhal return dropcnt: %u, scl working frmidx: %u\n", MI_VENC_BOOT_TIME_MS(),
                     pstDevRes->u32DevId, u32ChnId, pstChnRes->u32MhalDropCnt, pstChnRes->u8SclFrmIdx);
    }
    if (pstTaskInfo->bOutputEs)
    {
        if (MI_VENC_CORE_IsSuperFrame(pstDevRes->u32DevId, pstChnRes->u32ChnId, &stEncResult))
        {
            s32Ret = _MI_VENC_PASS_AbortFrame(pstChnRes);
            if (MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId) && pstDevRes->bBspRingEnable)
            {
                MI_BOOL u8IsListEmpty;

                CamOsSpinLockIrqSave(&pstChnRes->spinlock_of_bsp_ring_list);
                u8IsListEmpty = CAM_OS_LIST_EMPTY(&pstTaskInfo->list_entry_record_of_bsp_ring);
                CamOsSpinUnlockIrqRestore(&pstChnRes->spinlock_of_bsp_ring_list);
                g_mi_sys_internal_apis.mi_sys_Ringpool_GetRecordTotalNum(pstTaskInfo->handle, pstChnRes->u32ChnId, FALSE,
                                                                         &pstChnRes->u32RingBufTotalCount);
                if (!pstChnRes->u32RingBufTotalCount && u8IsListEmpty)
                {
                    MI_VENC_IMPL_Buffer_t stFrameBuffer;

                    CamOsMemset(&stFrameBuffer, 0, sizeof(stFrameBuffer));
                    stFrameBuffer.u64phyAddress   = stEncResult.phyOutputBuf;
                    stFrameBuffer.pVirtualAddress = (void *)((unsigned long)(stEncResult.phyOutputBuf - pstTaskInfo->stOutputEsRringBuf.u64phyAddress)
                                                             + (unsigned long)pstTaskInfo->stOutputEsRringBuf.pVirtualAddress);
                    stFrameBuffer.u32Size = stEncResult.u32OutputBufUsed - pstTaskInfo->u32HasEncodeSize;
                    s32Ret                = MI_VENC_CORE_MhalReleaseFrame(pstDevRes->u32DevId, pstChnRes->u32ChnId, &stFrameBuffer);
                    if (s32Ret)
                    {
                        DBG_ERR(1842, "dev%u chn%u ReleaseFrame 0x%llx 0x%x err:0x%x\n", pstDevRes->u32DevId, pstChnRes->u32ChnId,
                                stFrameBuffer.u64phyAddress, stFrameBuffer.u32Size, s32Ret);
                        s32Ret = MI_ERR_VENC_UNDEFINED;
                    }
                }
                else
                {
                    MI_VENC_CORE_JpeRecordBspRingInfo(pstChnRes, pstTaskInfo, &stEncResult, NULL, FALSE, TRUE);
                }
            }
            if (MI_VENC_CORE_IsJpegDevice(pstChnRes->pstDevRes->u32DevId) && pstChnRes->stSuperFrame.eSuperFrmMode == E_MI_VENC_SUPERFRM_REENCODE
                && pstChnRes->stFLCtx.u8AbortCnt < g_stMiVencModParam.discard_max_cnt && pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE)
            {
                goto RETRY;
            }
            pstChnRes->u8ProcRewindPos = 8;
            goto DROP;
        }
        if (MI_VENC_CORE_IsFrameLost(pstDevRes->u32DevId, pstChnRes->u32ChnId, &stEncResult))
        {
            if (pstChnRes->stFrameLost.eFrmLostMode == E_MI_VENC_FRMLOST_NORMAL)
            {
                pstChnRes->bRequestIdr     = TRUE;
                pstChnRes->u8ProcRewindPos = 9;
                goto DROP;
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
        || pstTaskInfo->eBufState == E_MI_VENC_BUFSTATE_RECOVER || stEncResult.eStatus == E_MI_VENC_IMPL_Result_INPUT_RING_OVERFLOW
        || stEncResult.eStatus == E_MI_VENC_IMPL_Result_Requset_I
        || (pstDevRes->bWaitSmallReset == TRUE && eInstanceStatus != E_MI_VENC_IMPL_TASK_DONE))
    {
        MI_VENC_KMSG(1896, "ms[%lld] drop task  dev%u chn%u eBufState:%u eStatus:%d bSmallReset:%u s32Ret:0x%x\n", MI_VENC_BOOT_TIME_MS(),
                     pstDevRes->u32DevId, u32ChnId, pstTaskInfo->eBufState, stEncResult.eStatus, pstDevRes->bWaitSmallReset, s32Ret);
        if (MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId))
        {
            pstChnRes->bRequestIdr = TRUE;
        }
        if (stEncResult.eStatus == E_MI_VENC_IMPL_Result_INPUT_RING_OVERFLOW)
        {
            pstDevRes->bRingOverflowForSubStream = TRUE;
        }
        pstChnRes->u8ProcRewindPos = 5;
        goto DROP;
    }
    if (pstTaskInfo->bOutputYuv)
    {
        pstChnRes->u32OutYuvCnt++;
    }
    if (pstTaskInfo->bOutputEs)
    {
        if (pstChnRes->bRequestIdrInstant == TRUE)
        {
            pstChnRes->bRequestIdrInstant = FALSE;
            if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE)
            {
                pstChnRes->u8ProcBlockPos = 5;
                goto RETRY;
            }
            pstChnRes->u8ProcRewindPos = 6;
            goto DROP;
        }
        MI_VENC_CORE_ProcessTaskDone(pstDevRes->u32DevId, u32ChnId, pstInputTask, &stEncResult);
        if (MI_VENC_DEBUG_IsDropOutputTask(pstDevRes->u32DevId, pstChnRes->u32ChnId) == TRUE)
        {
            MI_VENC_CORE_ReleaseRingPoolRecords(pstDevRes->u32DevId, u32ChnId);
            pstChnRes->u8ProcRewindPos = 10;
            goto DROP;
        }
        if (pstTaskInfo->bOutputEs)
        {
            pstChnRes->u32OutFrameCnt++;
        }
        if (pstChnRes->u32OutFrameCnt == 1)
        {
            g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(1981, "VENC_FirstFrameDone");
        }
        pstChnRes->u32CustMapDeCnt++;
        MI_VENC_DEBUG_DumpInputBufIfOutputRaised(pstDevRes->u32DevId, u32ChnId, &stEncResult);
        pstChnRes->u32PrevSize = stEncResult.u32OutputBufUsed;
    }
    eTaskStatus = E_MI_SYS_TASK_DONE;

EXIT:
    pstChnRes->u32OutTotalCnt++;
    if ((pstMHALCMDQ || MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId)) && pstDevRes->stExtraCaps.bGopSupport)
    {
        MI_VENC_RGN_NotifyFrameDone(pstDevRes->u32DevId, u32ChnId, pstChnRes->bRgnNeedReset, pstInputTask);
        pstChnRes->bRgnNeedReset = FALSE;
    }
    if (MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId))
    {
        MI_VENC_RGN_FreeMemCmdq(pstDevRes->u32DevId, pstInputTask->u16ChnId);
    }
    if (pstChnRes->htmpRingPoolHandle && (pstChnRes->hRingPoolHandle != pstTaskInfo->handle || !pstChnRes->b2PoolExistandSwitchedto2nd))
    {
        pstChnRes->ref_cnt--;
        if (pstChnRes->ref_cnt < 0)
        {
            DBG_ERR(2012, "ref_cnt < 0\n");
            pstChnRes->u32ExceptionFlag |= MI_VENC_EXCEPTION_REF_CNT;
        }
    }
    if (pstChnRes->u32OutFrameCnt + pstChnRes->u32OutDropCnt >= pstChnRes->u32MaxStrmCnt && pstChnRes->hRingPoolHandle
        && pstChnRes->htmpRingPoolHandle && !pstChnRes->b2PoolExistandSwitchedto2nd)
    {
        MI_SYS_RINGPOOL_HANDLE hRingPoolHandle;
        MI_VENC_IMPL_Buffer_t  stOutputEsRringBuf;

        CamOsTsemDown(&pstChnRes->stPollSemlock);
        hRingPoolHandle                                    = pstChnRes->hRingPoolHandle;
        pstChnRes->hRingPoolHandle                         = pstChnRes->htmpRingPoolHandle;
        pstChnRes->htmpRingPoolHandle                      = hRingPoolHandle;
        pstChnRes->b2PoolExistandSwitchedto2nd             = TRUE;
        pstChnRes->b2PoolSwitchto2nd                       = TRUE;
        pstChnRes->u32MaxStrmCnt                           = pstChnRes->u32NextPoolMaxStrmCnt;
        stOutputEsRringBuf                                 = pstChnRes->stVencInternalBuf.stOutputEsRringBuf;
        pstChnRes->stVencInternalBuf.stOutputEsRringBuf    = pstChnRes->stVencInternalBuf.stTmpOutputEsRringBuf;
        pstChnRes->stVencInternalBuf.stTmpOutputEsRringBuf = stOutputEsRringBuf;
        CamOsTsemUp(&pstChnRes->stPollSemlock);
    }
    CamOsAtomicDecReturn(&pstChnRes->stAtomTaskCnt);
    CamOsAtomicDecReturn(&pstDevRes->stAtomTaskCnt);
    CamOsTimerModify(&pstChnRes->monitor_timer, MI_VENC_MONITOR_TIMEOUT);
    if (pstTaskInfo->eBufState == E_MI_VENC_BUFSTATE_DONE)
    {
        MI_VENC_CORE_EncodeTimeRecordEnd(pstChnRes);
    }
    MI_VENC_CORE_PutTaskInfo(pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo);
    s32Ret = MI_VENC_CORE_SetCustomMap(pstDevRes->u32DevId, pstChnRes->u32ChnId);
    if (s32Ret)
    {
        DBG_ERR(2055, "dev%u chn%u SetCustomMap err:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
    }
    pstChnRes->eLastDequeInTaskStatus = eTaskStatus;
    CamOsMutexUnlock(&pstChnRes->semLock);
    MI_VENC_DEV_UNLOCK(pstDevRes);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_DEQUEUE);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_OUT);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_PREPARE_TO_DEQUEUE);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_DEQUEUE_TO_PREPARE);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId, u32ChnId, E_MI_VENC_FLOW_ID_ENQUEUE_TO_DEQUEUE);
    MI_VENC_INFO(2069, "ms[%lld] dev%u chn%u eTaskStatus:%u\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, pstChnRes->u32ChnId, eTaskStatus);
    return eTaskStatus;

DROP:
    if (pstTaskInfo->bOutputEs && !pstDevRes->bBspRingEnable)
    {
        s32Ret = g_mi_sys_internal_apis.mi_sys_RingPool_CancelUnFinishedTailRecord(pstTaskInfo->handle, &pstTaskInfo->stNextFreeSpace, 0, 0);
        if (s32Ret)
        {
            DBG_ERR(2080, "dev%u chn%u CannelTailRecord err:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
        }
    }
    else if (pstDevRes->bBspRingEnable)
    {
        MI_VENC_CORE_AppendContentTailRecord(pstDevRes->u32DevId, u32ChnId, pstTaskInfo, TRUE);
        MI_VENC_CORE_SetPollState(pstDevRes->u32DevId, pstChnRes->u32ChnId);
        pstTaskInfo->u32HasEncodeSize = 0;
    }
    s32DevTaskCnt = CamOsAtomicRead(&pstDevRes->stAtomTaskCnt);
    if (s32DevTaskCnt > 0 && (pstDevRes->bWaitSmallReset == TRUE || pstDevRes->bProcessTimeout == TRUE))
    {
        MI_VENC_IMPL_ResetResult_e eResetResult = 0;

        if (pstDevRes->stExtraCaps.bGopSupport)
        {
            pstChnRes->bRgnNeedReset = TRUE;
        }
        if (pstDevRes->bWaitSmallReset == TRUE || (s32DevTaskCnt == 1 && pstDevRes->bProcessTimeout == TRUE))
        {
            if (MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId))
            {
                if (s32DevTaskCnt == 1 && pstDevRes->bProcessTimeout == TRUE)
                {
                    MI_VENC_CORE_StreamOffAllChannel(pstDevRes, pstChnRes);
                }
                for (u32ResetTry = 0; pstHalDevCb->DevReset && u32ResetTry < MI_VENC_RESET_TRY_CNT; u32ResetTry++)
                {
                    s32Ret = pstHalDevCb->DevReset(pstDevRes->hHalDev, &eResetResult);
                    if (!s32Ret)
                    {
                        break;
                    }
                    DBG_ERR(2126, "unable to reset HW, error code:0x%x, try again\n", s32Ret);
                    CamOsMsSleepInterruptible(MI_VENC_RESET_RETRY_WAIT_MS);
                    pstChnRes->u8ProcRewindPos = 11;
                }
                if (s32DevTaskCnt == 1 && pstDevRes->bProcessTimeout == TRUE)
                {
                    MI_VENC_CORE_StreamOnAllChannel(pstDevRes, pstChnRes);
                    pstDevRes->bProcessTimeout = FALSE;
                }
                DBG_WRN(2142, "dev%u 26x recover sucess Result:%d\n", pstDevRes->u32DevId, eResetResult);
            }
            if (pstDevRes->bWaitSmallReset == TRUE)
            {
                MI_VENC_KMSG(2148, "ms[%lld] dev%u chn%u small recover sucess\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, u32ChnId);
                pstDevRes->bWaitSmallReset = FALSE;
            }
        }
        pstDevRes->bHasReset = TRUE;
    }
    eTaskStatus = E_MI_SYS_TASK_DROP;
    pstChnRes->u32OutDropCnt++;
    goto EXIT;

RETRY:
    if (pstTaskInfo->bOutputEs && !pstDevRes->bBspRingEnable)
    {
        s32Ret = g_mi_sys_internal_apis.mi_sys_RingPool_CancelUnFinishedTailRecord(pstTaskInfo->handle, &pstTaskInfo->stNextFreeSpace, 0, 0);
        if (s32Ret)
        {
            DBG_ERR(2165, "dev%u chn%u CannelTailRecord err:0x%x\n", pstDevRes->u32DevId, u32ChnId, s32Ret);
        }
    }
    eTaskStatus = E_MI_SYS_TASK_RETRY_LATER;
    pstChnRes->u32ReEncCnt++;
    goto EXIT;
}

mi_sys_TaskStatus_e MI_VENC_PASS_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                       MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_S32                 s32Ret;
    MI_U32                 u32ChnId;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_VENC_CORE_DevRes_t *pstDevRes = (MI_VENC_CORE_DevRes_t *)pUsrData;

    s32Ret = _MI_VENC_PASS_CheckOutputTaskParam(pstMHALCMDQ, pstOutputTask, pstDevRes, pstDevRes);
    if (s32Ret)
    {
        DBG_ERR(2186, "Invalid InputParam 0x%x\n", s32Ret);
        return E_MI_SYS_TASK_DROP;
    }
    u32ChnId  = pstOutputTask->u16ChnId;
    pstChnRes = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId, u32ChnId);
    MI_VENC_INFO(2194, "ms[%lld] dev%u chn%u eTaskStatus:%u\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, pstChnRes->u32ChnId,
                 pstChnRes->eLastCheckInTaskStatus);
    return pstChnRes->eLastCheckInTaskStatus;
}

mi_sys_TaskStatus_e MI_VENC_PASS_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                   void *pUsrData)
{
    MI_S32                 s32Ret;
    MI_U32                 u32ChnId;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_VENC_CORE_DevRes_t *pstDevRes = (MI_VENC_CORE_DevRes_t *)pUsrData;

    s32Ret = _MI_VENC_PASS_CheckOutputTaskParam(pstMHALCMDQ, pstOutputTask, pstDevRes, pstDevRes);
    if (s32Ret)
    {
        DBG_ERR(2212, "Invalid InputParam 0x%x\n", s32Ret);
        return E_MI_SYS_TASK_DROP;
    }
    u32ChnId  = pstOutputTask->u16ChnId;
    pstChnRes = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId, u32ChnId);
    MI_VENC_INFO(2219, "ms[%lld] dev%u chn%u eTaskStatus:%u\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, pstChnRes->u32ChnId,
                 pstChnRes->eLastDequeInTaskStatus);
    return pstChnRes->eLastDequeInTaskStatus;
}

MI_BOOL MI_VENC_PASS_NeedIndividualWorkThread(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 *pu32DummySyncRegAddr, void *pUsrData)
{
    MI_VENC_CORE_DevRes_t *pstDevRes = (MI_VENC_CORE_DevRes_t *)pUsrData;

    if (MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId))
    {
        return TRUE;
    }
    if (CamOsAtomicRead(&pstDevRes->stAtomNumRealtimeBind) || CamOsAtomicRead(&pstDevRes->stAtomRingMode))
    {
        return FALSE;
    }
    return TRUE;
}

MI_S32 MI_VENC_PASS_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                                 mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                                 void *pUsrData)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes;

    if (!pstPortBindCaps)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    pstPortBindCaps->u16ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    if (pstChnCurInputPort->u16ChnId >= MI_VENC_MAX_CHN_NUM)
    {
        DBG_ERR(2273, "chn%u invalid\n", pstChnCurInputPort->u16ChnId);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(2278, "dev%u chn%u is not created\n", pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId);
        return MI_ERR_VENC_UNEXIST;
    }
    CamOsMutexLock(&pstChnRes->semLock);
    if (pstChnRes->pstDevRes->stExtraCaps.bInputRingSupport
        && (pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_SCL || pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_VENC))
    {
        pstPortBindCaps->u16ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_HW_RING;
    }
    if (pstChnRes->pstDevRes->stExtraCaps.bInputRealtimeSupport && pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_SCL)
    {
        MI_S32 s32NumRealtimeBind = CamOsAtomicRead(&pstChnRes->pstDevRes->stAtomNumRealtimeBind);

        if (!s32NumRealtimeBind
            || (s32NumRealtimeBind > 0 && pstChnPeerOutputPort->u8DevId == pstChnRes->pstDevRes->u32RealtimeBindDevId
                && pstChnPeerOutputPort->u8PortId == pstChnRes->pstDevRes->u32RealtimeBindPortId))
        {
            pstPortBindCaps->u16ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_REALTIME;
        }
    }
    CamOsMutexUnlock(&pstChnRes->semLock);
    return MI_SUCCESS;
}

MI_S32 MI_VENC_PASS_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                                  mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                                  void *pUsrData)
{
    if (!pstPortBindCaps)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    pstPortBindCaps->u16ExtSupportedBindMode         = E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_HW_RING;
    pstPortBindCaps->u16ExtSupportedParallelBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_HW_RING;
    return MI_SUCCESS;
}

MI_S32 MI_VENC_PASS_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                    mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_S32                     s32Ret = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t *    pstChnRes;
    MI_VENC_CORE_ChnRes_t *    pstPrevChnRes;
    MI_VENC_CORE_DevRes_t *    pstDevRes;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb;
    MI_SYS_BindType_e          eBindType;
    MI_S32                     s32NumRealtimeBind;
    MI_S32                     s32NumFrameBaseBind;
    MI_BOOL                    bRingCounted = FALSE;

    if (pstChnCurInputPort->u16ChnId >= MI_VENC_MAX_CHN_NUM)
    {
        DBG_ERR(2370, "chn%u invalid\n", pstChnCurInputPort->u16ChnId);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(2375, "dev%u chn%u is not created\n", pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId);
        return MI_ERR_VENC_UNEXIST;
    }
    pstDevRes   = pstChnRes->pstDevRes;
    pstHalDevCb = pstDevRes->pstHalDevCb;
    if (!pstHalDevCb)
    {
        DBG_ERR(2380, "%s null ptr\n", "pstHalDevCb");
        return MI_ERR_VENC_NULL_PTR;
    }
    CamOsMutexLock(&pstChnRes->semLock);
    eBindType          = pstBindSetting->u16BindMode;
    s32NumRealtimeBind = CamOsAtomicRead(&pstChnRes->pstDevRes->stAtomNumRealtimeBind);
    if (MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId))
    {
        s32NumFrameBaseBind = CamOsAtomicRead(&pstChnRes->pstDevRes->stAtomNumFrameBaseMode);
        if (!s32NumRealtimeBind && !s32NumFrameBaseBind)
        {
            if (eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
            {
                pstDevRes->stDevPassRes.stDevPassOpsInfo.force_accept_multi_inputtsk_count = 2;
                pstDevRes->u8MaxTaskCnt                                                   = 2;
                pstChnRes->u8MaxTaskCnt = pstDevRes->stExtraCaps.u8MaxCountPerChn < 2 ? pstDevRes->stExtraCaps.u8MaxCountPerChn : 2;
            }
        }
        else if ((eBindType != E_MI_SYS_BIND_TYPE_FRAME_BASE && s32NumFrameBaseBind)
                 || (eBindType != E_MI_SYS_BIND_TYPE_REALTIME && s32NumRealtimeBind))
        {
            DBG_ERR(2403, "dev%u mix bind error(frame%d, realtime%d),bindtype%d\n", pstChnCurInputPort->u8DevId, s32NumFrameBaseBind,
                    s32NumRealtimeBind, eBindType);
            goto EXIT_ERR;
        }
    }
    if (eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        if (!s32NumRealtimeBind)
        {
            pstChnRes->pstDevRes->u32RealtimeBindDevId  = pstChnPeerOutputPort->u8DevId;
            pstChnRes->pstDevRes->u32RealtimeBindPortId = pstChnPeerOutputPort->u8PortId;
            CamOsAtomicIncReturn(&pstChnRes->pstDevRes->stAtomNumRealtimeBind);
        }
        else if (s32NumRealtimeBind > 0)
        {
            CamOsAtomicIncReturn(&pstChnRes->pstDevRes->stAtomNumRealtimeBind);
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
        DBG_WRN(2429, "don't support super frame re-encode in hw ring mdoe\n");
    }
    if (eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
    {
        if (MI_VENC_CORE_IsJpegDevice(pstChnPeerOutputPort->u8DevId) || MI_VENC_CORE_IsJpegDevice(pstChnCurInputPort->u8DevId))
        {
            DBG_ERR(2443, "jpeg device don't support ring bind\n");
            goto EXIT_ERR;
        }
        if ((pstChnRes->u32SetParam & MI_VENC_PARAM_CROP) || pstChnRes->stCrop.bEnable)
        {
            DBG_ERR(2536, "dev%u chn%u don't support crop in bindtype:%u\n", pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId,
                    eBindType);
            goto EXIT_ERR;
        }
        if (pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_SCL)
        {
            MI_VENC_DEV_LOCK(pstDevRes);
            if (CamOsAtomicRead(&pstDevRes->stAtomRingMode) > 0
                && (pstChnPeerOutputPort->eModId != pstDevRes->stChnPeerOutputPort.eModId
                    || pstChnPeerOutputPort->u8DevId != pstDevRes->stChnPeerOutputPort.u8DevId
                    || pstChnPeerOutputPort->u8PassId != pstDevRes->stChnPeerOutputPort.u8PassId
                    || pstChnPeerOutputPort->u8PortId != pstDevRes->stChnPeerOutputPort.u8PortId
                    || (pstDevRes->u64SclRingChnBitmap & (1ULL << pstChnPeerOutputPort->u16ChnId))))
            {
                DBG_ERR(2458,
                        "need to hw ring with same device, cur:mod%u dev%u chn%u pass%u port%u prev:mod%u dev%u chn%u pass%u port%u  "
                        "SclRingChnBitmap:%llx\n",
                        pstChnPeerOutputPort->eModId, pstChnPeerOutputPort->u8DevId, pstChnPeerOutputPort->u16ChnId,
                        pstChnPeerOutputPort->u8PassId, pstChnPeerOutputPort->u8PortId, pstDevRes->stChnPeerOutputPort.eModId,
                        pstDevRes->stChnPeerOutputPort.u8DevId, pstDevRes->stChnPeerOutputPort.u16ChnId,
                        pstDevRes->stChnPeerOutputPort.u8PassId, pstDevRes->stChnPeerOutputPort.u8PortId, pstDevRes->u64SclRingChnBitmap);
                MI_VENC_DEV_UNLOCK(pstDevRes);
                goto EXIT_ERR;
            }
            if (pstHalDevCb->SetInputMode)
            {
                pstHalDevCb->SetInputMode(pstChnRes->hInst, E_MI_VENC_IMPL_INPUT_RING);
            }
            pstChnRes->u8SclChnId          = pstChnPeerOutputPort->u16ChnId;
            pstDevRes->stChnPeerOutputPort = *pstChnPeerOutputPort;
            CamOsAtomicIncReturn(&pstDevRes->stAtomRingMode);
            bRingCounted = TRUE;
            if (pstChnRes->bStart)
            {
                pstDevRes->u64SclRingChnBitmap |= 1ULL << pstChnPeerOutputPort->u16ChnId;
            }
            MI_VENC_DEV_UNLOCK(pstDevRes);
        }
        else if (pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_VENC)
        {
            if (pstChnPeerOutputPort->u8DevId != pstChnCurInputPort->u8DevId || pstChnCurInputPort->u16ChnId == pstChnPeerOutputPort->u16ChnId
                || pstChnPeerOutputPort->u8PassId || pstChnPeerOutputPort->u8PortId)
            {
                DBG_ERR(2493,
                        "multiple venc chn bind with hw ring wrong, pstChnPeerOutputPort:dev%u chn%u pass%u port%u InputPort:dev%u chn%u\n",
                        pstChnPeerOutputPort->u8DevId, pstChnPeerOutputPort->u16ChnId, pstChnPeerOutputPort->u8PassId,
                        pstChnPeerOutputPort->u8PortId, pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId);
                goto EXIT_ERR;
            }
            pstPrevChnRes = MI_VENC_CORE_GetChnResHandle(pstChnPeerOutputPort->u8DevId, pstChnPeerOutputPort->u16ChnId);
            if (!pstPrevChnRes || !pstPrevChnRes->bCreate)
            {
                DBG_ERR(2506, "dev%u chn%u has not created\n", pstChnPeerOutputPort->u8DevId, pstChnPeerOutputPort->u16ChnId);
                goto EXIT_ERR;
            }
            if (pstPrevChnRes->bOutPortEn)
            {
                DBG_ERR(2513, "dev%u chn%u already set user output\n", pstChnPeerOutputPort->u8DevId, pstChnPeerOutputPort->u16ChnId);
                goto EXIT_ERR;
            }
            if (*pstPrevChnRes->stCtx.pu32W < *pstChnRes->stCtx.pu32W || *pstPrevChnRes->stCtx.pu32H < *pstChnRes->stCtx.pu32H)
            {
                DBG_ERR(2521, "dev%u prev chn%u %ux%u is lower than next chn%u %ux%u\n", pstDevRes->u32DevId, pstPrevChnRes->u32ChnId,
                        *pstPrevChnRes->stCtx.pu32W, *pstPrevChnRes->stCtx.pu32H, pstChnRes->u32ChnId, *pstChnRes->stCtx.pu32W,
                        *pstChnRes->stCtx.pu32H);
                goto EXIT_ERR;
            }
        }
        else
        {
            DBG_ERR(2529, "don't support hw ring with mod%u\n", pstChnPeerOutputPort->eModId);
            goto EXIT_ERR;
        }
    }
    if ((pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_SCL || pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_VENC)
        && MI_VENC_CORE_IsH26xDevice(pstChnCurInputPort->u8DevId))
    {
        s32Ret = MI_VENC_CORE_ConfigFrcPort(pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId, pstChnRes->u32LastFrcNum,
                                            pstChnRes->u32LastFrcDen);
        if (s32Ret)
        {
            DBG_ERR(2547, "dev%u chn%u ConfigFrcPort failed\n", pstDevRes->u32DevId, pstChnRes->u32ChnId);
            goto EXIT_ERR;
        }
        if (pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_VENC)
        {
            pstPrevChnRes = MI_VENC_CORE_GetChnResHandle(pstChnPeerOutputPort->u8DevId, pstChnPeerOutputPort->u16ChnId);
            if (!pstPrevChnRes || !pstPrevChnRes->bCreate)
            {
                DBG_ERR(2557, "dev%u chn%u has not created\n", pstChnPeerOutputPort->u8DevId, pstChnPeerOutputPort->u16ChnId);
                goto EXIT_ERR;
            }
            CamOsMutexUnlock(&pstChnRes->semLock);
            CamOsMutexLock(&pstPrevChnRes->semLock);
            CamOsMutexLock(&pstChnRes->semLock);
            pstChnRes->pstPrevChnRes     = pstPrevChnRes;
            pstPrevChnRes->pstNextChnRes = pstChnRes;
            if (pstHalDevCb->SetBindNextInst)
            {
                pstHalDevCb->SetBindNextInst(pstPrevChnRes->hInst, TRUE, pstChnRes->hInst);
            }
            CamOsMutexUnlock(&pstPrevChnRes->semLock);
        }
    }
    if (MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId) && eBindType != E_MI_SYS_BIND_TYPE_FRAME_BASE
        && !pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.bByFrame && pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32RestartMakerPerRowCnt)
    {
        pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.bByFrame = TRUE;
        pstChnRes->stCtx.bByFrame                         = TRUE;
        if (pstChnRes->bStart)
        {
            pstChnRes->u32SetParam |= MI_VENC_PARAM_STREAM | MI_VENC_PARAM_RESTART_INTERVAL;
        }
        DBG_WRN(2591, "dev%u chn%u not support multi slice in realtime/ring mode\n", pstDevRes->u32DevId, pstChnRes->u32ChnId);
    }
    MI_VENC_CORE_SetInputPortBufExtConf(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, eBindType);
    if ((eBindType == E_MI_SYS_BIND_TYPE_REALTIME || eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
        && pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_SCL)
    {
        MI_VENC_CORE_SetInputPortSideBindMsg(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, eBindType);
    }
    pstChnRes->bBind           = TRUE;
    pstChnRes->eBindType       = eBindType;
    pstChnRes->u32BindFrameCnt = 0;
    CamOsMutexUnlock(&pstChnRes->semLock);
    return s32Ret;

EXIT_ERR:
    if (bRingCounted)
    {
        MI_VENC_DEV_LOCK(pstDevRes);
        CamOsAtomicDecReturn(&pstDevRes->stAtomRingMode);
        pstDevRes->u64SclRingChnBitmap &= ~(1ULL << pstChnPeerOutputPort->u16ChnId);
        if (pstHalDevCb->SetInputMode)
        {
            pstHalDevCb->SetInputMode(pstChnRes->hInst, E_MI_VENC_IMPL_INPUT_NORMAL);
        }
        MI_VENC_DEV_UNLOCK(pstDevRes);
    }
    CamOsMutexUnlock(&pstChnRes->semLock);
    return E_MI_ERR_FAILED;
}

MI_S32 MI_VENC_PASS_OnBindInputPortPost(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                        mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 MI_VENC_PASS_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                      mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 MI_VENC_PASS_OnUnBindInputPortPost(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                          mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    MI_VENC_CORE_ChnRes_t *    pstChnRes;
    MI_VENC_CORE_ChnRes_t *    pstPrevChnRes;
    MI_VENC_CORE_DevRes_t *    pstDevRes;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb;

    if (pstChnCurInputPort->u16ChnId >= MI_VENC_MAX_CHN_NUM)
    {
        DBG_ERR(2658, "chn%u invalid\n", pstChnCurInputPort->u16ChnId);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(2663, "dev%u chn%u is not created\n", pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId);
        return MI_SUCCESS;
    }
    pstDevRes   = pstChnRes->pstDevRes;
    pstHalDevCb = pstDevRes->pstHalDevCb;
    if (!pstHalDevCb)
    {
        DBG_ERR(2668, "%s null ptr\n", "pstHalDevCb");
        return MI_ERR_VENC_NULL_PTR;
    }
    CamOsMutexLock(&pstChnRes->semLock);
    if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        CamOsAtomicDecReturn(&pstChnRes->pstDevRes->stAtomNumRealtimeBind);
    }
    else if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING && pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_SCL)
    {
        if (pstHalDevCb->SetInputMode)
        {
            pstHalDevCb->SetInputMode(pstChnRes->hInst, E_MI_VENC_IMPL_INPUT_NORMAL);
        }
        MI_VENC_DEV_LOCK(pstDevRes);
        CamOsAtomicDecReturn(&pstDevRes->stAtomRingMode);
        pstDevRes->u64SclRingChnBitmap &= ~(1ULL << pstChnPeerOutputPort->u16ChnId);
        if (!pstDevRes->u64SclRingChnBitmap)
        {
            CamOsMemset(&pstDevRes->stChnPeerOutputPort, 0, sizeof(pstDevRes->stChnPeerOutputPort));
            if (pstHalDevCb->SetHskMode)
            {
                pstHalDevCb->SetHskMode(pstChnCurInputPort->u8DevId, 0);
            }
        }
        MI_VENC_DEV_UNLOCK(pstDevRes);
    }
    if (pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_VENC)
    {
        pstPrevChnRes = MI_VENC_CORE_GetChnResHandle(pstChnPeerOutputPort->u8DevId, pstChnPeerOutputPort->u16ChnId);
        if (!pstPrevChnRes || !pstPrevChnRes->bCreate)
        {
            DBG_ERR(2708, "dev%u chn%u has not created\n", pstChnPeerOutputPort->u8DevId, pstChnPeerOutputPort->u16ChnId);
            pstChnRes->pstPrevChnRes = NULL;
        }
        else
        {
            CamOsMutexUnlock(&pstChnRes->semLock);
            CamOsMutexLock(&pstPrevChnRes->semLock);
            CamOsMutexLock(&pstChnRes->semLock);
            pstChnRes->pstPrevChnRes     = NULL;
            pstPrevChnRes->pstNextChnRes = NULL;
            if (pstHalDevCb->SetBindNextInst)
            {
                pstHalDevCb->SetBindNextInst(pstPrevChnRes->hInst, FALSE, pstChnRes->hInst);
            }
            CamOsMutexUnlock(&pstPrevChnRes->semLock);
        }
    }
    if (MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId) && !CamOsAtomicRead(&pstChnRes->pstDevRes->stAtomNumRealtimeBind))
    {
        pstDevRes->stDevPassRes.stDevPassOpsInfo.force_accept_multi_inputtsk_count = 1;
        pstDevRes->u8MaxTaskCnt                                                   = 1;
        pstChnRes->u8MaxTaskCnt = pstDevRes->stExtraCaps.u8MaxCountPerChn < 1 ? pstDevRes->stExtraCaps.u8MaxCountPerChn : 1;
    }
    pstChnRes->bBind     = FALSE;
    pstChnRes->eBindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    CamOsMutexUnlock(&pstChnRes->semLock);
    return MI_SUCCESS;
}

MI_S32 MI_VENC_PASS_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                     mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 MI_VENC_PASS_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                       mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_U32 MI_VENC_PASS_OnInputPortFrcChanged(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_FrameRate_t *pstFRC)
{
    MI_VENC_CORE_ChnRes_t *    pstChnRes;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb;

    if (pstChnCurInputPort->u16ChnId >= MI_VENC_MAX_CHN_NUM)
    {
        return E_MI_ERR_FAILED;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(2813, "dev%u chn%u is not created\n", pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId);
        return MI_SUCCESS;
    }
    pstHalDevCb = pstChnRes->pstDevRes->pstHalDevCb;
    if (!pstHalDevCb)
    {
        DBG_ERR(2817, "%s null ptr\n", "pstHalDevCb");
        return MI_ERR_VENC_NULL_PTR;
    }
    CamOsMutexLock(&pstChnRes->semLock);
    MI_VENC_INFO(2820, "ms[%lld] InputPort(%d %d %d %d %d) frc:(num:%d den:%d div:%d)\n", MI_VENC_BOOT_TIME_MS(), pstChnCurInputPort->eModId,
                 pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId, pstChnCurInputPort->u8PassId, pstChnCurInputPort->u8PortId,
                 pstFRC->u32Num, pstFRC->u32Den, pstFRC->u32Den ? pstFRC->u32Num / pstFRC->u32Den : 0);
    if (!MI_VENC_DEBUG_IsFrcChangedDumpMode(pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId) && pstFRC->u32Den && pstFRC->u32Num)
    {
        MI_U32 u32InputFps;
        MI_U32 u32LastFps;

        if (!pstChnRes->stFrcStat.stFrmRate.u32Num || !pstChnRes->stFrcStat.stFrmRate.u32Den)
        {
            pstChnRes->stFrcStat.stFrmRate.u32Num = 0;
            pstChnRes->stFrcStat.stFrmRate.u32Den = pstFRC->u32Den;
        }
        u32InputFps = (pstFRC->u32Num + pstFRC->u32Den / 2) / pstFRC->u32Den;
        u32LastFps  = (pstChnRes->stFrcStat.stFrmRate.u32Num + pstChnRes->stFrcStat.stFrmRate.u32Den / 2) / pstChnRes->stFrcStat.stFrmRate.u32Den;
        if (u32InputFps != u32LastFps || !u32LastFps)
        {
            MI_VENC_INFO(2846, "ms[%lld] dev%u chn%u input fps from (%d/%d) to (%d/%d)\n", MI_VENC_BOOT_TIME_MS(), pstChnRes->pstDevRes->u32DevId,
                         pstChnRes->u32ChnId, pstChnRes->stFrcStat.stFrmRate.u32Num, pstChnRes->stFrcStat.stFrmRate.u32Den, pstFRC->u32Num,
                         pstFRC->u32Den);
            if (MI_VENC_CORE_IsH26xDevice(pstChnRes->pstDevRes->u32DevId) && pstHalDevCb->SetRealTimeFps)
            {
                pstHalDevCb->SetRealTimeFps(pstChnRes->hInst, u32InputFps);
            }
            pstChnRes->stFrcStat.stFrmRate.u32Num = pstFRC->u32Num;
            pstChnRes->stFrcStat.stFrmRate.u32Den = pstFRC->u32Den;
        }
    }
    CamOsMutexUnlock(&pstChnRes->semLock);
    return MI_SUCCESS;
}

MI_U32 MI_VENC_PASS_OnCusFrcChanged(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_FrameRate_t *pstDstFrc,
                                    mi_sys_FrameRate_t *pstSrcFrc, void *pUsrData)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes;

    if (pstChnCurOutputPort->u16ChnId >= MI_VENC_MAX_CHN_NUM)
    {
        return E_MI_ERR_FAILED;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(pstChnCurOutputPort->u8DevId, pstChnCurOutputPort->u16ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(2882, "dev%u chn%u is not created\n", pstChnCurOutputPort->u8DevId, pstChnCurOutputPort->u16ChnId);
        return MI_SUCCESS;
    }
    CamOsMutexLock(&pstChnRes->semLock);
    if (pstSrcFrc->u32Num && pstSrcFrc->u32Den)
    {
        pstChnRes->u32UserFrcNum = pstSrcFrc->u32Num;
        pstChnRes->u32UserFrcDen = pstSrcFrc->u32Den;
    }
    CamOsMutexUnlock(&pstChnRes->semLock);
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
    MI_S32                 s32Ret = MI_SUCCESS;
    MI_S32                 s32DevTaskCnt;
    MI_U32                 u32ChnId;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_VENC_CORE_DevRes_t *pstDevRes = (MI_VENC_CORE_DevRes_t *)pUsrData;

    if (!pstDevRes)
    {
        DBG_ERR(2928, "%s null ptr\n", "pstDevRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!pstDevRes->bStart)
    {
        DBG_WRN(2931, "dev%u is destroyed\n", pstDevRes->u32DevId);
        return MI_SUCCESS;
    }
    s32DevTaskCnt = CamOsAtomicRead(&pstDevRes->stAtomTaskCnt);
    if (s32DevTaskCnt > 0)
    {
        DBG_ERR(2938, "dev%u suspend with %d task\n", pstDevRes->u32DevId, s32DevTaskCnt);
        return E_MI_ERR_NOT_PERM;
    }
    CamOsMutexLock(&pstDevRes->semLock);
    if (pstDevRes->bStopEnqueue)
    {
        MI_VENC_INFO(2946, "ms[%lld] dev:%u already suspend\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId);
        CamOsMutexUnlock(&pstDevRes->semLock);
        return MI_SUCCESS;
    }
    s32Ret = pstDevRes->pstHalDevCb->Suspend(pstDevRes->hHalDev);
    if (s32Ret)
    {
        DBG_ERR(2955, "dev:%u suspend failed, return 0x%x\n", pstDevRes->u32DevId, s32Ret);
        goto EXIT;
    }
    if (MI_VENC_CORE_GopSupport(pstDevRes->u32DevId))
    {
        s32Ret = MI_VENC_RGN_OnSuspend(pstDevRes->u32DevId);
        if (s32Ret)
        {
            DBG_ERR(2965, "dev:%u rgn suspend failed, return 0x%x\n", pstDevRes->u32DevId, s32Ret);
            pstDevRes->pstHalDevCb->Resume(pstDevRes->hHalDev);
            goto EXIT;
        }
    }
    if (MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId))
    {
        for (u32ChnId = 0; u32ChnId < MI_VENC_MAX_CHN_NUM; u32ChnId++)
        {
            pstChnRes = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId, u32ChnId);
            if (pstChnRes && pstChnRes->bCreate)
            {
                CamOsMutexLock(&pstChnRes->semLock);
                pstChnRes->u32MhalDropCnt = 0;
                CamOsMutexUnlock(&pstChnRes->semLock);
            }
        }
    }
    pstDevRes->bStopEnqueue = TRUE;
EXIT:
    CamOsMutexUnlock(&pstDevRes->semLock);
    return s32Ret;
}

MI_S32 MI_VENC_PASS_OnResume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode,
                             void *pUsrData)
{
    MI_S32                 s32Ret    = MI_SUCCESS;
    MI_VENC_CORE_DevRes_t *pstDevRes = (MI_VENC_CORE_DevRes_t *)pUsrData;

    if (!pstDevRes)
    {
        DBG_ERR(3005, "%s null ptr\n", "pstDevRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    CamOsMutexLock(&pstDevRes->semLock);
    if (!pstDevRes->bStopEnqueue)
    {
        MI_VENC_INFO(3010, "ms[%lld] dev:%u no need resume\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId);
        goto EXIT;
    }
    s32Ret = pstDevRes->pstHalDevCb->Resume(pstDevRes->hHalDev);
    if (s32Ret)
    {
        DBG_ERR(3018, "dev:%u resume failed, return 0x%x\n", pstDevRes->u32DevId, s32Ret);
        goto EXIT;
    }
    if (MI_VENC_CORE_GopSupport(pstDevRes->u32DevId))
    {
        s32Ret = MI_VENC_RGN_OnResume(pstDevRes->u32DevId);
        if (s32Ret)
        {
            DBG_ERR(3028, "dev:%u rgn resume failed, return 0x%x\n", pstDevRes->u32DevId, s32Ret);
            goto EXIT;
        }
    }
    pstDevRes->bStopEnqueue = FALSE;
EXIT:
    CamOsMutexUnlock(&pstDevRes->semLock);
    return s32Ret;
}

MI_BOOL MI_VENC_PASS_RejectCmdq(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MI_U32 *pu32CmdqSize, void *pUsrData)
{
    MI_S32                 s32Ret;
    MI_VENC_CORE_DevRes_t *pstDevRes     = (MI_VENC_CORE_DevRes_t *)pUsrData;
    MI_BOOL                bIsH26xDevice = MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId);

    if (!bIsH26xDevice)
    {
        CamOsAtomicRead(&pstDevRes->stAtomRingMode);
    }
    if ((!MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId) && !pstDevRes->pstHalDevCb)
        || (MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId) && !CamOsAtomicRead(&pstDevRes->stAtomNumRealtimeBind)) || bIsH26xDevice)
    {
        pstDevRes->stDevPassRes.bRejectCmdq = TRUE;
        return TRUE;
    }
    s32Ret = pstDevRes->pstHalDevCb->GetDevCmdqBufLen(&pstDevRes->u32CmdqBufSize);
    if (s32Ret)
    {
        DBG_ERR(3091, "Unable to get cmdq buffer size err:0x%x\n", s32Ret);
        return TRUE;
    }
    if (MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId) && pstDevRes->stExtraCaps.bGopSupport)
    {
        pstDevRes->u32CmdqBufSize += ((mi_rgn_InternalApis_t *)mi_rgn_GetInternalApis())->fpGetCmdqSize(E_MI_RGN_SRC_TYPE_JPE) * pstDevRes->u8MaxTaskCnt;
    }
    *pu32CmdqSize                       = pstDevRes->u32CmdqBufSize;
    pstDevRes->stDevPassRes.bRejectCmdq = FALSE;
    return FALSE;
}

MI_U32 MI_VENC_PASS_ResetDevPass(MI_SYS_DRV_HANDLE hDrvHandle, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, void *pUsrData)
{
    MI_S32                     s32Ret;
    MI_U32                     u32ChnId;
    MI_VENC_CORE_ChnRes_t *    pstChnRes;
    MI_VENC_CORE_DevRes_t *    pstDevRes = (MI_VENC_CORE_DevRes_t *)pUsrData;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb;
    MI_VENC_IMPL_ResetResult_e eResetResult;
    MI_VENC_CORE_TaskInfo_t *  pstTaskInfo;

    if (CAM_OS_LIST_EMPTY(&pstDevRes->list_head_task_info_of_device))
    {
        return MI_SUCCESS;
    }
    pstTaskInfo = CAM_OS_LIST_ENTRY(pstDevRes->list_head_task_info_of_device.pNext, MI_VENC_CORE_TaskInfo_t, list_entry_task_info_of_device);
    s32Ret = _MI_VENC_PASS_CheckTaskInfoParam(pstMHALCMDQ, pstTaskInfo, pstDevRes, pstDevRes);
    if (s32Ret)
    {
        DBG_ERR(3125, "Invalid InputParam 0x%x\n", s32Ret);
        return s32Ret;
    }
    u32ChnId    = pstTaskInfo->stNextFreeSpace.u16ChnId;
    pstChnRes   = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId, u32ChnId);
    pstHalDevCb = pstDevRes->pstHalDevCb;
    DBG_WRN(3133, "dev%u chn%u\n", pstDevRes->u32DevId, u32ChnId);
    if (pstChnRes->eDevType == E_MI_VENC_IMPL_DEV_JPEG)
    {
        MI_VENC_DEV_LOCK(pstDevRes);
        CamOsMutexLock(&pstChnRes->semLock);
        pstDevRes->bWaitBigReset = TRUE;
        if (pstHalDevCb->DevReset)
        {
            s32Ret = pstHalDevCb->DevReset(pstDevRes->hHalDev, &eResetResult);
        }
        pstDevRes->u32BigResetCount++;
        pstChnRes->bRgnNeedReset = TRUE;
        CamOsMutexUnlock(&pstChnRes->semLock);
        MI_VENC_DEV_UNLOCK(pstDevRes);
    }
    else if (pstHalDevCb->SetHskMode)
    {
        s32Ret = pstHalDevCb->SetHskMode(pstDevRes->u32DevId, 0);
    }
    return s32Ret;
}
