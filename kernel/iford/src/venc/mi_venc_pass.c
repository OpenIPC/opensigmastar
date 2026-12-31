#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "sys/mi_sys_proc_fs_internal.h"
#include "mi_rgn_datatype.h"
#include "rgn/mi_rgn_datatype_internal.h"
#include "rgn/mi_rgn_internal.h"
#include "venc/mi_venc_internal.h"
#include "mi_venc_datatype.h"
#include "mi_venc_impl.h"
#include "mi_venc_core.h"
#include "mi_venc_debug.h"
#include "mi_venc_drvcfg.h"
#include "mi_venc_pass.h"
#include "mi_venc_rgn.h"
#include "inc/mi_venc_modparam.h"
#include "inc/venc_util.h"
#include "mi_venc_log.h"

#define MI_VENC_BOOT_TIME_MS() (mi_sys_get_boot_time_in_ns() / 1000000)
#define MI_VENC_ALIGN_UP(value, align) (((value) + (align) - 1) / (align) * (align))

#define MI_VENC_MAX(a, b) ((a) > (b) ? (a) : (b))

#define MI_VENC_MAX_CHN_NUM         64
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

mi_sys_TaskPrepareRes_e MI_VENC_PASS_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    u8 bVar1;
    u8 bVar2;
    short sVar3;
    MI_BOOL MVar4;
    u32 uVar5;
    MI_VENC_CORE_ChnRes_t *pMVar7;
    u32 uVar8;
    MI_S32 MVar9;
    MI_U8 MVar10;
    MI_U16 MVar11;
    MI_VENC_DRVCFG_HalDevCb_t *pMVar12;
    u32 uVar13;
    MI_VENC_CORE_DevRes_t *pstDevRes = pUsrData;
    MS_S32 (*p_Var14)(MS_U32,  uint8);
    mi_venc_DevId_e mVar15;
    MI_U32 MVar16;
    u32 uVar18;
    u32 uVar19;
    u32 uVar20;
    u32 uVar21;
    MI_SYS_PixelFormat_e MVar22;
    MI_SYS_BufDataType_e MVar23;
    u32 uVar24;
    mi_sys_TaskPrepareRes_e mVar25;
    MI_BOOL bVar26;
    MI_BOOL bVar27;
    MI_U32 u32NextChnWidth;
    MI_U32 u32NextChnHeight;

    uVar5 = _MI_VENC_PASS_CheckInputTaskParam(pstMHALCMDQ,pstInputTask,pstBufConfig,pstDevRes);
    if (uVar5 != 0)
    {
        mVar25 = E_MI_SYS_TASK_PREPARE_DROP;
        DBG_ERR(122, "Invalid InputParam 0x%x\n", uVar5);
        goto LAB_6000ef16;
    }
    uVar5 = (u32)pstInputTask->u16ChnId;
    pMVar7 = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId,uVar5);
    pMVar12 = pMVar7->pstDevRes->pstHalDevCb;
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId,uVar5,E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_IN);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId,uVar5,E_MI_VENC_FLOW_ID_DEQUEUE_TO_PREPARE);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId,uVar5,E_MI_VENC_FLOW_ID_PREPARE_TO_DEQUEUE);
    MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(pstDevRes->u32DevId,uVar5,E_MI_VENC_FLOW_ID_PREPARE_TO_PREPARE);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId,uVar5,E_MI_VENC_FLOW_ID_PREPARE);
    if (pstDevRes != NULL)
        CamOsTsemDown(&pstDevRes->semLock);
    CamOsTsemDown(&pMVar7->semLock);
    if ((pMVar7->bStart == 1) && (pMVar7->bBind == 1))
    {
        if (((pMVar7->eBindType == E_MI_SYS_BIND_TYPE_HW_RING) && (pMVar7->pstPrevChnRes == NULL)) && (pMVar7->u32MhalDropCnt != 0))
        {
            uVar13 = (u32)(u8)pstInputTask->pastInputPortBufInfo[0]->u32SequenceNumber;
            MVar16 = pMVar7->u32MhalDropCnt;
            uVar8 = uVar5;
            MI_VENC_INFO(150, "ms[%lld] dev%u chn%u drop_cnt: %u, drop_frame_idx : %u\n", mi_sys_get_boot_time_in_ns() / 1000000, pstDevRes->u32DevId, uVar5, pMVar7->u32MhalDropCnt, uVar13);
            pMVar7->u32DropForOflow = pMVar7->u32DropForOflow + 1;
            pMVar7->u32MhalDropCnt = pMVar7->u32MhalDropCnt - 1;
            MVar10 = 2;
            goto LAB_6000efc6;
        }
        pstDevRes->pstCmdq = pstMHALCMDQ;
        if ((pMVar7->u32ReceiveFrameCnt == 0) && (pMVar7->bUseReceiveFrameCnt != 0))
        {
            pMVar7->u32DropForUserFlow = pMVar7->u32DropForUserFlow + 1;
            MVar10 = 3;
            goto LAB_6000efc6;
        }
        uVar8 = MI_VENC_CORE_TransSysInputTaskToCommonBufferInfo(pstDevRes->u32DevId,uVar5,pstInputTask,&pMVar7->stInputBufInfo);
        if (uVar8 != 0)
        {
            DBG_ERR(173, "dev%u chn%u trans bufinfo err:0x%x\n", pstDevRes->u32DevId, uVar5, uVar8);
            pMVar7->u32DropForTaskInfo = pMVar7->u32DropForTaskInfo + 1;
            MVar10 = 4;
            goto LAB_6000efc6;
        }
        if ((pMVar7->stInputBufInfo.ePhylayoutType != RINGBUF_FRAME_DATA) && (pMVar7->pstPrevChnRes != NULL))
        {
            MVar16 = pMVar7->u32ChnId;
            MI_VENC_INFO(181, "ms[%lld] dev%u chn%u layout%u drop frame\n", mi_sys_get_boot_time_in_ns() / 1000000, pstDevRes->u32DevId, pMVar7->u32ChnId, pMVar7->stInputBufInfo.ePhylayoutType);
            pMVar7->u32DropForTaskInfo = pMVar7->u32DropForTaskInfo + 1;
            MVar10 = 26;
            goto LAB_6000efc6;
        }
        MVar4 = MI_VENC_DEBUG_IsDropInputTask(pstDevRes->u32DevId,pMVar7->u32ChnId);
        if ((MVar4 != 0) || (pMVar7->stInputBufInfo.bDrop != 0))
        {
            MVar16 = pstDevRes->u32DevId;
            uVar8 = uVar5;
            MI_VENC_INFO(189, "ms[%lld] dev%u chn%u drop\n", mi_sys_get_boot_time_in_ns() / 1000000, pstDevRes->u32DevId, uVar5);
            pMVar7->u32DropForDebug = pMVar7->u32DropForDebug + 1;
            MVar10 = 5;
            goto LAB_6000efc6;
        }
        uVar8 = CamOsAtomicRead(&pstDevRes->stAtomTaskCnt);
        uVar13 = CamOsAtomicRead(&pMVar7->stAtomTaskCnt);
        if ((((int)uVar8 < 0) || ((int)uVar13 < 0)) || ((int)uVar8 < (int)uVar13))
        {
            pMVar7->u32ExceptionFlag = pMVar7->u32ExceptionFlag | 1;
            goto LAB_6000f1c2;
        }
        if ((pstDevRes->u8MaxTaskCnt == uVar8) || (pMVar7->u8MaxTaskCnt == uVar13))
        {
        LAB_6000f248:
            MVar16 = pstDevRes->u32DevId;
            uVar18 = uVar5;
            MI_VENC_INFO(206, "ms[%lld] dev%u chn%u s32ChnTaskCnt:%u s32DevTaskCnt:%u\n", mi_sys_get_boot_time_in_ns() / 1000000, pstDevRes->u32DevId, uVar5, uVar13, uVar8);
            if (pMVar7->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
            {
                pMVar7->u32DropForTaskInfo = pMVar7->u32DropForTaskInfo + 1;
                MVar10 = 6;
                goto LAB_6000efc6;
            }
            MVar10 = 1;
        LAB_6000f29c:
            pMVar7->u8ProcRewindPos = MVar10;
            mVar25 = E_MI_SYS_TASK_PREPARE_BUSY;
            pMVar7->u32InBlockCnt = pMVar7->u32InBlockCnt + 1;
        }
        else
        {
            mVar15 = pstDevRes->u32DevId;
            MVar4 = MI_VENC_CORE_IsJpegDevice(mVar15);
            if ((MVar4 != 0) && ((pstDevRes->pstCmdq == NULL && (uVar8 != 0))))
                goto LAB_6000f248;
            MVar4 = MI_VENC_CORE_IsHwTimeout(mVar15);
            if (((MVar4 != 0) || (MVar4 = MI_VENC_CORE_IsMiTimeout(pstDevRes->u32DevId), MVar4 != 0)) || (MVar4 = MI_VENC_CORE_IsJpegTimeout(pstDevRes->u32DevId), MVar4 != 0))
            {
                uVar13 = (u32)pstDevRes->bWaitCmdqReset;
                uVar18 = (u32)pstDevRes->bWaitVCodecPreReset;
                uVar19 = (u32)pstDevRes->bDevHangHandshakeWithVdec;
                uVar20 = (u32)pstDevRes->bWaitSmallReset;
                uVar21 = (u32)pstDevRes->bWaitBigReset;
                MVar16 = pstDevRes->u32DevId;
                uVar8 = uVar5;
                MI_VENC_INFO(223, "ms[%lld] dev%u chn% bProcessTimeout:%u bWaitBigReset:%u bWaitSmallReset:%u %u %u bWaitCmdqReset:%u\n", mi_sys_get_boot_time_in_ns() / 1000000, pstDevRes->u32DevId, uVar5, (u32)pstDevRes->bProcessTimeout, (u32)pstDevRes->bWaitBigReset, (u32)pstDevRes->bWaitSmallReset, (u32)pstDevRes->bDevHangHandshakeWithVdec, (u32)pstDevRes->bWaitVCodecPreReset, (u32)pstDevRes->bWaitCmdqReset);
                pMVar7->u32DropForDrvFlow = pMVar7->u32DropForDrvFlow + 1;
                MVar10 = '\a';
                goto LAB_6000efc6;
            }
            *(u8 *)((char *)&sVar3 + 0) = pstDevRes->bRingOverflowForSubStream;
            *(u8 *)((char *)&sVar3 + 1) = pstDevRes->bSmallResetForSubStream;
            if ((sVar3 != 0) || (pstDevRes->bBigResetForSubStream != 0))
            {
                if (pMVar7->pstPrevChnRes != NULL)
                {
                    uVar13 = (u32)pstDevRes->bBigResetForSubStream;
                    uVar18 = (u32)pstDevRes->bSmallResetForSubStream;
                    uVar19 = (u32)pstDevRes->bRingOverflowForSubStream;
                    MVar16 = pstDevRes->u32DevId;
                    uVar8 = uVar5;
                    MI_VENC_INFO(239, "ms[%lld] dev%u chn%u drop ring%d srst%d brst%d\n", mi_sys_get_boot_time_in_ns() / 1000000, MVar16, uVar8, uVar19, uVar18, uVar13) ;
                    pMVar7->u32DropForDrvFlow = pMVar7->u32DropForDrvFlow + 1;
                    MVar10 = '\b';
                    goto LAB_6000efc6;
                }
                pstDevRes->bRingOverflowForSubStream = 0;
                pstDevRes->bSmallResetForSubStream = 0;
                pstDevRes->bBigResetForSubStream = 0;
                MVar16 = pstDevRes->u32DevId;
                uVar8 = uVar5;
                MI_VENC_INFO(251, "ms[%lld] dev%u chn%u\n", mi_sys_get_boot_time_in_ns() / 1000000, pstDevRes->u32DevId, uVar5);
            }
            if ((pstDevRes->bBspRingEnable != 0) && (pMVar7->u32LastBufFullCnt != pMVar7->u32BufFullIsrCnt))
            {
                g_mi_sys_internal_apis.mi_sys_Ringpool_GetRecordUnreadNum (pMVar7->hRingPoolHandle,(MI_S16)pMVar7->u32ChnId,0, &pMVar7->u32RingBufUnreadCount);
                g_mi_sys_internal_apis.mi_sys_Ringpool_GetRecordTotalNum (pMVar7->hRingPoolHandle,(MI_S16)pMVar7->u32ChnId,0, &pMVar7->u32RingBufTotalCount);
                if (pMVar7->u32RingBufUnreadCount != 0)
                {
                    MI_VENC_CORE_SetPollState(pstDevRes->u32DevId,pMVar7->u32ChnId);
                LAB_6000f4ce:
                    pMVar7->u32DropForUserFlow = pMVar7->u32DropForUserFlow + 1;
                    MVar10 = '\t';
                    goto LAB_6000efc6;
                }
                if (pMVar7->u32RingBufTotalCount != 0)
                    goto LAB_6000f4ce;
                pMVar7->u32LastBufFullCnt = pMVar7->u32BufFullIsrCnt;
                DBG_WRN(276, "ring buffer is too small, please adjust size or qfactor!\n");
                if (pMVar7->stInputBufInfo.ePhylayoutType < NORMAL_FRAME_DATA)
                {
                    pMVar7->u32DropForUserFlow = pMVar7->u32DropForUserFlow + 1;
                    MVar10 = '\n';
                    goto LAB_6000efc6;
                }
                MVar10 = 2;
                goto LAB_6000f29c;
            }
            MVar22 = pMVar7->stInputBufInfo.ePixelFormat;
            if ((1 < MVar22 - E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420) && (MVar22 != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV))
            {
                DBG_ERR(298, "dev%u chn%u don\'t support pix type %d, please check!!!\n", pstDevRes->u32DevId, uVar5, pMVar7->stInputBufInfo.ePixelFormat);
                pMVar7->u32DropForTaskInfo = pMVar7->u32DropForTaskInfo + 1;
                MVar10 = '\v';
                goto LAB_6000efc6;
            }
            mVar15 = pstDevRes->u32DevId;
            MVar4 = MI_VENC_CORE_IsH26xDevice(mVar15);
            if ((MVar4 != 0) && (MVar22 != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420))
            {
                DBG_ERR(308, "dev%u chn%u don\'t support pix type %d, please check!!!\n", pstDevRes->u32DevId, uVar5, pMVar7->stInputBufInfo.ePixelFormat);
                pMVar7->u32DropForTaskInfo = pMVar7->u32DropForTaskInfo + 1;
                MVar10 = '\f';
                goto LAB_6000efc6;
            }
            uVar8 = (u32)pMVar7->stInputBufInfo.stContentCropWindow.u16Width;
            if ((uVar8 == 0) || (uVar13 = (u32)pMVar7->stInputBufInfo.stContentCropWindow.u16Height, uVar13 == 0))
            {
                uVar8 = (u32)pMVar7->stInputBufInfo.u16Width;
                uVar13 = (u32)pMVar7->stInputBufInfo.u16Height;
            }
            if ((pMVar7->stInputBufInfo.ePhylayoutType == RINGBUF_FRAME_DATA) && (MVar4 = MI_VENC_CORE_IsJpegDevice(mVar15), MVar4 != 0))
                uVar13 = (u32)pMVar7->stInputBufInfo.u16RingBufRealTotalHeight;
            if ((pMVar7->stCtx.u32YuvContentW != uVar8) || (pMVar7->stCtx.u32YuvContentH != uVar13))
            {
                if (pMVar7->pstNextChnRes != NULL)
                {
                    u32NextChnWidth = 0;
                    u32NextChnHeight = 0;
                    uVar18 = MI_VENC_CORE_GetResolution(&pMVar7->pstNextChnRes->stChnAttr,&u32NextChnWidth,&u32NextChnHeight);
                    if (uVar18 == 0)
                    {
                        if ((u32NextChnWidth <= uVar8) && (u32NextChnHeight <= uVar13))
                            goto LAB_6000f6a0;
                        DBG_WRN(354, "ring bind main stream chn%u %ux%u is smaller than next chn%u %ux%u\n", pMVar7->u32ChnId, uVar8, uVar13, pMVar7->pstNextChnRes->u32ChnId, u32NextChnWidth, u32NextChnHeight);
                        pMVar7->u32DropForUserFlow = pMVar7->u32DropForUserFlow + 1;
                        MVar10 = 14;
                    }
                    else
                    {
                        DBG_ERR(345, "dev%u chn%u get resolution err:0x%x\n", pstDevRes->u32DevId, pMVar7->pstNextChnRes->u32ChnId, uVar18);
                        pMVar7->u32DropForDrvFlow = pMVar7->u32DropForDrvFlow + 1;
                        MVar10 = '\r';
                    }
                    goto LAB_6000efc6;
                }
            LAB_6000f6a0:
                if (pMVar7->stInputBufInfo.ePhylayoutType == RINGBUF_FRAME_DATA)
                {
                    uVar18 = pMVar7->stInputBufInfo.u32Stride[0];
                    uVar19 = pMVar7->stInputBufInfo.u32YBufSize;
                    MVar23 = pMVar7->stInputBufInfo.eBufType;
                    if (MVar23 == E_MI_SYS_BUFDATA_FBC)
                    {
                        uVar20 = (uVar8 + 0x7f) & 0xffffff80;
                        uVar21 = (uVar13 + 7) & 0xfffffff8;
                    LAB_6000f6cc:
                        if (uVar8 <= uVar18)
                        {
                            bVar27 = uVar19 <= uVar20 * uVar21;
                            bVar26 = uVar20 * uVar21 - uVar19 == 0;
                            goto LAB_6000f6d8;
                        }
                    }
                    else
                    {
                        if (MVar23 == E_MI_SYS_BUFDATA_FRAME)
                        {
                            bVar1 = pMVar7->u8AlignBufW;
                            bVar2 = pMVar7->u8AlignBufH;
                            uVar21 = ((u32)((bVar1 - 1) + uVar8) / (u32)((u32)bVar1));
                            uVar21 = (int)(short)(u16)bVar1 * (int)(short)(u16)bVar2 * uVar21;
                            uVar20 = ((u32)((bVar2 - 1) + uVar13) / (u32)((u32)bVar2));
                            goto LAB_6000f6cc;
                        }
                        bVar27 = uVar18 <= uVar8;
                        bVar26 = uVar8 == uVar18;
                    LAB_6000f6d8:
                        if ((!bVar27 || bVar26) && (uVar13 <= pstDevRes->u32DevMaxHeight))
                            goto LAB_6000f752;
                    }
                    DBG_ERR(383, "dev%u chn%u input %ux%u over than ring buff size\n", pstDevRes->u32DevId, pMVar7->u32ChnId, uVar8, uVar13);
                    pMVar7->u32DropForUserFlow = pMVar7->u32DropForUserFlow + 1;
                    MVar10 = 15;
                }
                else
                {
                LAB_6000f752:
                    MVar9 = MI_VENC_CORE_CheckResolution(pstDevRes->u32DevId,pMVar7->u32ChnId,(MI_U16)uVar8,(MI_U16)uVar13);
                    if (MVar9 == 0)
                    {
                        MI_VENC_CORE_ClearInterAttrIfResChange(pstDevRes->u32DevId,pMVar7->u32ChnId);
                        DBG_WRN(400, "dev%u chn%u auto change resolution from [%dx%d] to [%dx%d]. source[%dx%d]\n", pMVar7->pstDevRes->u32DevId, pMVar7->u32ChnId, pMVar7->stCtx.u32YuvContentW, pMVar7->stCtx.u32YuvContentH, uVar8, uVar13, pMVar7->stUserDynamicParam.u32SourceW, pMVar7->stUserDynamicParam.u32SourceH);
                        pMVar7->stCtx.u32YuvContentW = uVar8;
                        pMVar7->stCtx.u32YuvContentH = uVar13;
                        *pMVar7->stCtx.pu32W = uVar8;
                        *pMVar7->stCtx.pu32H = uVar13;
                        uVar18 = pMVar7->u32SetParam;
                        pMVar7->stCtx.u32EncW = uVar8;
                        pMVar7->u32SetParam = uVar18 | 3;
                        MVar4 = pMVar7->stUserDynamicParam.bSetRes;
                        pMVar7->stCtx.u32EncH = uVar13;
                        if ((((MVar4 == 1) && (pMVar7->stUserDynamicParam.u32SourceW == uVar8)) && (pMVar7->stUserDynamicParam.u32SourceH == uVar13)) && (pMVar7->u32SetParam = uVar18 | 0x480a3, pMVar7->stUserDynamicParam.stUserCrop.bEnable != 0))
                        {
                            pMVar7->stCtx.u32EncW = pMVar7->stUserDynamicParam.stUserCrop.stRect.u32Width;
                            pMVar7->stCtx.u32EncH = pMVar7->stUserDynamicParam.stUserCrop.stRect.u32Height;
                        }
                        goto LAB_6000f83c;
                    }
                    pMVar7->u32DropForDrvFlow = pMVar7->u32DropForDrvFlow + 1;
                    MVar10 = 16;
                }
                goto LAB_6000efc6;
            }
        LAB_6000f83c:
            pstInputTask->u16MaxValidInputPortNum = 1;
            if ((pMVar7->pstNextChnRes == NULL) || (pMVar7->pstNextChnRes->bStart == 0))
            {
                if (pMVar7->bOutPortEn != 0)
                {
                    pstBufConfig->bNeedAllocOutputBuf[0] = 1;
                    pstBufConfig->astOutputPortPerfBufConfig[0].eBufType = E_MI_SYS_BUFDATA_FRAME;
                    uVar24 = *(u32 *)((int)&pMVar7->stInputBufInfo.u64Pts + 4);
                    *(int *)&pstBufConfig->astOutputPortPerfBufConfig[0].u64TargetPts = (int)pMVar7->stInputBufInfo.u64Pts;
                    *(u32 *)((int)&pstBufConfig->astOutputPortPerfBufConfig[0].u64TargetPts + 4) = uVar24;
                    pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
                    pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFormat = pMVar7->stInputBufInfo.ePixelFormat;
                    pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Width = (MI_U16)pMVar7->stOutPortParam.u32Width;
                    MVar11 = (MI_U16)pMVar7->stOutPortParam.u32Height;
                    goto LAB_6000f878;
                }
                pstBufConfig->bNeedAllocOutputBuf[0] = 0;
            }
            else
            {
                pstBufConfig->bNeedAllocOutputBuf[0] = 1;
                pstBufConfig->astOutputPortPerfBufConfig[0].eBufType = E_MI_SYS_BUFDATA_FRAME;
                uVar24 = *(u32 *)((int)&pMVar7->stInputBufInfo.u64Pts + 4);
                *(int *)&pstBufConfig->astOutputPortPerfBufConfig[0].u64TargetPts = (int)pMVar7->stInputBufInfo.u64Pts;
                *(u32 *)((int)&pstBufConfig->astOutputPortPerfBufConfig[0].u64TargetPts + 4) = uVar24 ;
                pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
                pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFormat = pMVar7->stInputBufInfo.ePixelFormat;
                pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Width = (MI_U16)pMVar7->pstNextChnRes->stUserDynamicParam.u32SourceW;
                MVar11 = (MI_U16)pMVar7->pstNextChnRes->stUserDynamicParam.u32SourceH;
            LAB_6000f878:
                pstBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Height = MVar11;
            }
            MVar4 = MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId);
            if ((MVar4 != 0) && (((pMVar7->stInputBufInfo.ePhylayoutType == RINGBUF_FRAME_DATA || (pMVar7->pstNextChnRes != NULL)) || (pMVar7->bOutPortEn != 0)) ))
            {
                pstBufConfig->bNeedAllocOutputBuf[1] = 1;
                pstBufConfig->astOutputPortPerfBufConfig[1].eBufType = E_MI_SYS_BUFDATA_RAW;
                pstBufConfig->astOutputPortPerfBufConfig[1].stFbcCfg.eTileMode = E_MI_SYS_FRAME_TILE_MODE_32x32;
            }
            mVar25 = E_MI_SYS_TASK_PREPARE_SUCCESS;
        }
    }
    else
    {
        DBG_WRN(141, "dev%u chn%u stop\n", pstDevRes->u32DevId, uVar5);
        pMVar7->u32DropForUserFlow = pMVar7->u32DropForUserFlow + 1;
        MVar10 = 1;
    LAB_6000efc6:
        pMVar7->u8ProcDropInputPos = MVar10;
    LAB_6000f1c2:
        pMVar7->u32InDropCnt = pMVar7->u32InDropCnt + 1;
        pMVar7->u32BindFrameCnt = pMVar7->u32BindFrameCnt + 1;
        p_Var14 = pMVar12->SetHskMode;
        if ((p_Var14 != NULL) && (*(int *)((int)&pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg + 4) == 0x50000000 && (int)pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg == 1))
            (*p_Var14)(pstDevRes->u32DevId,0);
        mVar25 = E_MI_SYS_TASK_PREPARE_DROP;
        mi_venc_RecSw(&pMVar7->stFps1s,1,0);
        mi_venc_RecSw(&pMVar7->stFps10s,1,0);
        mi_venc_RecSw(&pMVar7->stFpsGop,1,0);
    }
    CamOsTsemUp(&pMVar7->semLock);
    if (pstDevRes != NULL)
        CamOsTsemUp(&pstDevRes->semLock);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId,uVar5,E_MI_VENC_FLOW_ID_PREPARE);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId,uVar5,E_MI_VENC_FLOW_ID_PREPARE_TO_ENQUEUE);
    MVar16 = pMVar7->u32ChnId;
    MI_VENC_INFO(492, "ms[%lld] dev%u chn%u eTaskStatus:%u\n", mi_sys_get_boot_time_in_ns() / 1000000, pstDevRes->u32DevId, pMVar7->u32ChnId, mVar25);
LAB_6000ef16:
    return mVar25;
}

mi_sys_TaskStatus_e MI_VENC_PASS_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    u16 uVar1;
    s8 cVar2;
    MI_BOOL MVar3;
    u32 uVar4;
    char *pcVar5;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    u32 uVar6;
    MI_S32 MVar7;
    int iVar8;
    int iVar9;
    u32 uVar10;
    MI_VENC_CORE_DevRes_t *pstDevRes = pUsrData;

    MI_U32 aVar11;
    int iVar12;
    int iVar13;
    void *pvVar14;
    MI_U8 MVar15;
    MI_U16 MVar16;
    MI_VENC_DRVCFG_HalDevCb_t *pMVar17;
    u32 uVar18;
    u32 uVar19;
    MI_U32 MVar20;
    mi_venc_DevId_e mVar21;
    MS_S32 (*p_Var22)(MS_U32,  uint8);
    u32 uVar23;
    u32 v6;
    u32 v5;
    MI_VENC_IMPL_InOutBuf_t *pstEncBufs;
    int iVar24;
    u32 uVar25;
    u32 uVar26;
    struct MI_VENC_CORE_ChnRes_s *pMVar27;
    MI_VENC_RcMode_e MVar28;
    MI_U32 MVar29;
    MI_VENC_IMPL_InputMode_e v10;
    MI_U32 MVar30;
    MI_U32 MVar31;
    MI_U32 MVar32;
    u32 uVar33;
    u32 uVar34;
    u32 uVar35;
    u32 uVar36;
    MI_U32 MVar37;
    u32 uVar38;
    u32 uVar39;
    void *v8;
    u32 uVar40;
    MI_U32 v6_00;
    MI_U32 v5_00;
    void *v4;
    u32 uVar41;
    MI_VENC_CORE_TaskInfo_t *pstTaskInfo;
    mi_sys_TaskStatus_e mVar42;
    MI_SYS_PixelFormat_e MVar43;
    MI_SYS_FrameData_PhySignalType MVar44;
    MI_SYS_BufInfo_t *pMVar45;
    MI_SYS_ModParaInfoArray_t *pMVar46;
    MHAL_CMDQ_CmdqInterface_t *pMVar47;
    MHAL_CMDQ_CmdqInterface_t *pstCmdq;
    MI_SYS_BufInfo_t *pstBufInfo;
    int iVar48;
    MI_BOOL bVar49;
    s64 lVar51;
    u64 uVar52;
    char *p4;
    int iVar53;
    mi_sys_TaskStatus_e v5_01;
    u32 uVar54;
    u32 local_144;
    int local_13c;
    MI_SYS_ModParaInfoArray_t stModParaInfo;
    uVar4 = _MI_VENC_PASS_CheckInputTaskParam(pstMHALCMDQ,pstInputTask,pstDevRes,pstDevRes);
    if (uVar4 != 0)
    {
        DBG_ERR(542, "Invalid InputParam 0x%x\n", uVar4);
        return E_MI_SYS_TASK_DROP;
    }
    uVar4 = (u32)pstInputTask->u16ChnId;
    pstChnRes = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId,uVar4);
    pMVar17 = pstChnRes->pstDevRes->pstHalDevCb;
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId,uVar4,E_MI_VENC_FLOW_ID_PREPARE_TO_ENQUEUE);
    MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(pstDevRes->u32DevId,uVar4,E_MI_VENC_FLOW_ID_ENQUEUE_TO_ENQUEUE);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId,uVar4,E_MI_VENC_FLOW_ID_ENQUEUE);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId,uVar4,E_MI_VENC_FLOW_ID_ENQUEUE_TO_DEQUEUE);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId,0,E_MI_VENC_FLOW_ID_ENQUEUE_TO_ISR);
    if (pstDevRes != NULL)
        CamOsTsemDown(&pstDevRes->semLock);
    CamOsTsemDown(&pstChnRes->semLock);
    local_13c = 0;
    if ((pstChnRes->bStart == 1) && (pstChnRes->bBind == 1))
    {
        if (pstDevRes->bStopEnqueue != 0)
        {
            DBG_WRN(573, "dev%u chn%u Enqueue drop for suspend\n", pstDevRes->u32DevId, uVar4);
            MVar15 = 31;
            goto LAB_6000fa0e;
        }
        MVar3 = MI_VENC_CORE_IsHwTimeout(pstDevRes->u32DevId);
        if (((MVar3 != 0) || (MVar3 = MI_VENC_CORE_IsMiTimeout(pstDevRes->u32DevId), MVar3 != 0)) || (MVar3 = MI_VENC_CORE_IsJpegTimeout(pstDevRes->u32DevId), MVar3 != 0))
        {
            uVar18 = (u32)pstDevRes->bWaitCmdqReset;
            uVar19 = (u32)pstDevRes->bWaitVCodecPreReset;
            uVar23 = (u32)pstDevRes->bDevHangHandshakeWithVdec;
            v6 = (u32)pstDevRes->bWaitSmallReset;
            v5 = (u32)pstDevRes->bWaitBigReset;
            MVar20 = pstDevRes->u32DevId;
            uVar6 = uVar4;
            MI_VENC_INFO(586, "ms[%lld] dev%u chn%u bWaitBigReset:%u bWaitSmallReset:%u %u %u bWaitCmdqReset:%u\n", mi_sys_get_boot_time_in_ns() / 1000000, MVar20, uVar4, v5, v6, uVar23, uVar19, uVar18);
            pstChnRes->u32DropForDrvFlow = pstChnRes->u32DropForDrvFlow + 1;
            MVar15 = 21;
            goto LAB_6000fa0e;
        }
        MVar3 = MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId);
        uVar6 = pstChnRes->stInputBufInfo.u32SequenceNumber;
        if (((MVar3 == 0) || (pstChnRes->eBindType != E_MI_SYS_BIND_TYPE_HW_RING)) || (pstChnRes->pstPrevChnRes != NULL))
        {
            uVar52 = (((u64)((u32)(uVar6) % (u32)(3)) << 32) | ((u32)(uVar6) / (u32)(3)));
            MVar16 = (MI_U16)(1 << ((u32)(uVar52 >> 0x20) & 0xff));
        }
        else
            MVar16 = ((u16)uVar6 & 0xff) | (u16)pstChnRes->u8SclChnId << 8;
        MVar20 = pstChnRes->u32ChnId;
        pstChnRes->stInputBufInfo.u16FrameIdx = MVar16;
        pstTaskInfo = MI_VENC_CORE_GetFreeTaskInfo(pstDevRes->u32DevId,MVar20);
        pstTaskInfo->pstChnRes = pstChnRes;
        pstTaskInfo->handle = pstChnRes->hRingPoolHandle;
        uVar10 = *(u32 *) ((int)&pstChnRes->stVencInternalBuf.stOutputEsRringBuf.u64phyAddress + 4);
        pvVar14 = pstChnRes->stVencInternalBuf.stOutputEsRringBuf.pVirtualAddress;
        MVar20 = pstChnRes->stVencInternalBuf.stOutputEsRringBuf.u32Size;
        *(int *)&pstTaskInfo->stOutputEsRringBuf.u64phyAddress = (int)pstChnRes->stVencInternalBuf.stOutputEsRringBuf.u64phyAddress;
        *(u32 *)((int)&pstTaskInfo->stOutputEsRringBuf.u64phyAddress + 4) = uVar10;
        pstTaskInfo->stOutputEsRringBuf.pVirtualAddress = pvVar14;
        pstTaskInfo->stOutputEsRringBuf.u32Size = MVar20;
        uVar10 = *(u32 *)((u8 *)&pstChnRes->stVencInternalBuf.stOutputEsRringBuf + 0x14);
        pstTaskInfo->stOutputEsRringBuf.u32Srtide = pstChnRes->stVencInternalBuf.stOutputEsRringBuf.u32Srtide;
        *(u32 *)((u8 *)&(pstTaskInfo->stOutputEsRringBuf) + 0x14) = uVar10;
        pstTaskInfo->bOutputEs = 1;
        pstTaskInfo->bOutputYuv = 0;
        if (pstOutputTask == NULL)
        {
            MVar3 = MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId);
            if (MVar3 == 0)
            {
                pstBufInfo = NULL;
            }
            else if ((pstChnRes->stInputBufInfo.ePhylayoutType == RINGBUF_FRAME_DATA) || (pstBufInfo = NULL, pstChnRes->pstNextChnRes != NULL))
            {
                MVar20 = pstChnRes->u32ChnId;
                MVar29 = pstDevRes->u32DevId;
                MI_VENC_KMSG(648, "ms[%lld] dev%u chn%u pstOutputTask is null\n", mi_sys_get_boot_time_in_ns() / 1000000, MVar29, MVar20);
                pstChnRes->u32DropForTaskInfo = pstChnRes->u32DropForTaskInfo + 1;
                MVar15 = 23;
                goto LAB_6000fc7a;
            }
        LAB_6000fcfe:
            MVar7 = MI_VENC_CORE_CheckYuvOutputBufSize(pstDevRes->u32DevId,pstChnRes->u32ChnId,pstBufInfo);
            if (MVar7 != 0)
            {
                pstChnRes->u32DropForTaskInfo = pstChnRes->u32DropForTaskInfo + 1;
                MVar15 = 24;
                goto LAB_6000fc7a;
            }
            g_mi_sys_internal_apis.mi_sys_Ringpool_GetRecordUnreadNum (pstChnRes->hRingPoolHandle,(MI_S16)pstChnRes->u32ChnId,0, &pstChnRes->u32RingBufUnreadCount);
            if (pstChnRes->u32RingBufUnreadCount != 0)
                MI_VENC_CORE_SetPollState(pstDevRes->u32DevId,pstChnRes->u32ChnId);
            g_mi_sys_internal_apis.mi_sys_Ringpool_GetRecordTotalNum (pstChnRes->hRingPoolHandle,(MI_S16)pstChnRes->u32ChnId,0, &pstChnRes->u32RingBufTotalCount);
            if (pstChnRes->u32MaxStrmCnt <= pstChnRes->u32RingBufTotalCount)
            {
                MVar20 = pstChnRes->u32RingBufTotalCount;
                MVar29 = pstDevRes->u32DevId;
                uVar6 = uVar4;
                MI_VENC_INFO(673, "ms[%lld] dev%u chn%u ring buffer frame count %u has exceed %d\n", mi_sys_get_boot_time_in_ns() / 1000000, MVar29, uVar4, MVar20, pstChnRes->u32MaxStrmCnt);
                pstChnRes->u32DropForBufFull = pstChnRes->u32DropForBufFull + 1;
                pstTaskInfo->bOutputEs = 0;
            }
            if (pstDevRes->bBspRingEnable == 0)
            {
            LAB_600100d2:
                if (pstTaskInfo->bOutputEs == 0)
                    goto LAB_6000fe4e;
                if (pstDevRes->bBspRingEnable == 0)
                {
                    uVar6 = g_mi_sys_internal_apis.mi_sys_RingPool_EnsureTailSpaceTimeout (pstTaskInfo->handle,0,&pstTaskInfo->stNextFreeSpace, NULL,1);
                    if (uVar6 != 0)
                    {
                        MVar20 = pstDevRes->u32DevId;
                        uVar18 = uVar4;
                        MI_VENC_INFO(692, "ms[%lld] dev%u chn%u mi_sys_RingPool_EnsureTailSpaceTimeout s32Ret:0x%x\n", mi_sys_get_boot_time_in_ns() / 1000000, MVar20, uVar18, uVar6);
                        MI_VENC_DEBUG_ShowOutInfo(pstChnRes->pstDevRes->u32DevId,pstChnRes->u32ChnId);
                        pstChnRes->u32DropForBufFull = pstChnRes->u32DropForBufFull + 1;
                        pstTaskInfo->bOutputEs = 0;
                        goto LAB_6000fe4e;
                    }
                    if ((pstBufInfo == NULL) && (pstTaskInfo->bOutputEs == 0))
                        goto LAB_6001016a;
                    goto LAB_6000fe56;
                }
            LAB_6000fe5c:
                uVar10 = *(u32 *)((int)&pstTaskInfo->stOutputEsRringBuf.u64phyAddress + 4);
                *(int *)&pstTaskInfo->stNextFreeSpace.PA = (int)pstTaskInfo->stOutputEsRringBuf.u64phyAddress;
                *(u32 *)((int)&pstTaskInfo->stNextFreeSpace.PA + 4) = uVar10;
                pstTaskInfo->stNextFreeSpace.VA_In_Kernel = pstTaskInfo->stOutputEsRringBuf.pVirtualAddress;
                pstTaskInfo->stNextFreeSpace.u32Length = pstTaskInfo->stOutputEsRringBuf.u32Size;
            LAB_6000fe70:
                if ((pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE) || (pstChnRes->pstPrevChnRes != NULL))
                {
                    local_144 = (u32)(u8)pstChnRes->pstDevRes->stAlign.stInputFrame420.u32AlignBufH;
                    uVar6 = (u32)(u8)pstChnRes->pstDevRes->stAlign.stInputFrame422.u32AlignBufH;
                }
                else if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
                {
                    local_144 = (u32)(u8)pstChnRes->pstDevRes->stAlign.stInputRing420.u32AlignBufH;
                    uVar6 = (u32)(u8)pstChnRes->pstDevRes->stAlign.stInputRing422.u32AlignBufH;
                }
                else
                {
                    local_144 = 0;
                    uVar6 = 0;
                }
                MVar43 = pstChnRes->stInputBufInfo.ePixelFormat;
                iVar8 = pstChnRes->stInputBufInfo.u16Height - 1;
                if (MVar43 == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
                {
                    iVar8 = ((int)(iVar8 + uVar6) / (int)(uVar6));
                    iVar8 = uVar6 * iVar8;
                }
                else
                {
                    iVar8 = ((int)(iVar8 + local_144) / (int)(local_144));
                    iVar8 = iVar8 * local_144;
                }
                uVar18 = pstChnRes->stInputBufInfo.u32Stride[0] * iVar8;
                uVar6 = uVar18;
                if (MVar43 != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
                    uVar6 = uVar18 >> 1;
                pstEncBufs = &pstChnRes->stEncBuf;
                CamOsMemset(pstEncBufs,0,0x100);
                iVar53 = (int)pstChnRes->stInputBufInfo.phyAddr[0];
                iVar9 = *(int *)((int)pstChnRes->stInputBufInfo.phyAddr + 4);
                pstChnRes->stEncBuf.pstTaskInfo = pstTaskInfo;
                *(int *)&pstChnRes->stEncBuf.phyInputYUVBuf1 = iVar53;
                *(int *)((int)&pstChnRes->stEncBuf.phyInputYUVBuf1 + 4) = iVar9;
                iVar24 = (int)pstChnRes->stInputBufInfo.phyAddr[1];
                iVar48 = *(int *)((int)pstChnRes->stInputBufInfo.phyAddr + 0xc);
                *(int *)&pstChnRes->stEncBuf.phyInputYUVBuf2 = iVar24;
                *(int *)((int)&pstChnRes->stEncBuf.phyInputYUVBuf2 + 4) = iVar48;
                MVar20 = pstChnRes->stInputBufInfo.u32Stride[1];
                MVar29 = pstChnRes->stInputBufInfo.u32Stride[0];
                pstChnRes->stEncBuf.u32InputYUVBuf1Size = uVar18;
                pstChnRes->stEncBuf.u32InputYUVBuf2Stride = MVar20;
                pstChnRes->stEncBuf.u32InputYUVBuf2Size = uVar6;
                pstChnRes->stEncBuf.u32InputYUVBuf1Stride = MVar29;
                uVar10 = *(u32 *)((int)&pstTaskInfo->stNextFreeSpace.PA + 4);
                *(int *)&pstChnRes->stEncBuf.phyOutputBuf = (int)pstTaskInfo->stNextFreeSpace.PA;
                *(u32 *)((int)&pstChnRes->stEncBuf.phyOutputBuf + 4) = uVar10;
                pstChnRes->stEncBuf.pVirtOutputBuf = pstTaskInfo->stNextFreeSpace.VA_In_Kernel;
                pstChnRes->stEncBuf.u32OutputBufSize = pstTaskInfo->stNextFreeSpace.u32Length;
                pstChnRes->stEncBuf.u16FrameIdx = MVar16;
                if (pstChnRes->stInputBufInfo.stFrameIspInfo.eType == E_MI_SYS_FRAME_ISP_INFO_TYPE_GLOBAL_GRADIENT)
                {
                    aVar11 = pstChnRes->stInputBufInfo.stFrameIspInfo.uIspInfo.u32GlobalGradient;
                }
                else
                    aVar11 = 0x40000;
                pstChnRes->stEncBuf.u32Gradient = aVar11;
                pstChnRes->stEncBuf.stImiBuffer.u64phyAddress = 0;
                MVar44 = pstChnRes->stInputBufInfo.ePhylayoutType;
                pstChnRes->stEncBuf.stImiBuffer.u32Size = pstDevRes->u32MaxSramSize;
                if (MVar44 == RINGBUF_FRAME_DATA)
                {
                    if (pstChnRes->pstPrevChnRes == NULL)
                    {
                        pstChnRes->stEncBuf.eInputMode = E_MI_VENC_IMPL_INPUT_RING;
                        uVar1 = pstChnRes->stInputBufInfo.u16Height;
                        pstChnRes->stEncBuf.u16RingBufStartline = 0;
                        pstChnRes->stEncBuf.u16RingBufHeight = uVar1;
                        uVar19 = iVar53 - 1;
                        uVar23 = MVar29 * uVar1;
                        iVar9 = iVar9 + -1 + (u32)(iVar53 != 0);
                        iVar12 = iVar9 + (u32)((u32)(uVar19) + (u32)(uVar23) < (u32)(uVar19));
                        if (pstChnRes->stInputBufInfo.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
                        {
                            pstChnRes->stEncBuf.u32InputYUVBuf2Size = 0;
                            *(u32 *)&pstChnRes->stEncBuf.u64phyInputYUVBuf1End = uVar19 + uVar23;
                            *(int *)((int)&pstChnRes->stEncBuf.u64phyInputYUVBuf1End + 4) = iVar12;
                            iVar12 = 0;
                            iVar13 = 0;
                        }
                        else
                        {
                            pstChnRes->stEncBuf.u32InputYUVBuf2Size = uVar18 >> 1;
                            *(u32 *)&pstChnRes->stEncBuf.u64phyInputYUVBuf1End = uVar19 + uVar23;
                            *(int *)((int)&pstChnRes->stEncBuf.u64phyInputYUVBuf1End + 4) = iVar12;
                            iVar12 = (iVar24 - 1U) + (uVar23 >> 1);
                            iVar13 = iVar48 + -1 + (u32)(iVar24 != 0) + (u32)((u32)(iVar24 - 1U) + (u32)(uVar23 >> 1) < (u32)(iVar24 - 1U));
                        }
                        *(int *)&pstChnRes->stEncBuf.u64phyInputYUVBuf2End = iVar12;
                        *(int *)((int)&pstChnRes->stEncBuf.u64phyInputYUVBuf2End + 4) = iVar13;
                        if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
                        {
                            *(int *)&pstChnRes->stEncBuf.u64phyInputYUVBuf1End = iVar24 + -1;
                            uVar23 = pstChnRes->stInputBufInfo.u32BufSize;
                            *(u32 *)((int)&pstChnRes->stEncBuf.u64phyInputYUVBuf1End + 4) = iVar48 + -1 + (u32)(iVar24 != 0);
                            pstChnRes->stEncBuf.u32InputYUVBuf1Size = iVar24 - iVar53;
                            *(u32 *)&pstChnRes->stEncBuf.u64phyInputYUVBuf2End = uVar19 + uVar23;
                            *(u32 *)((int)&pstChnRes->stEncBuf.u64phyInputYUVBuf2End + 4) = iVar9 + (u32)((u32)(uVar19) + (u32)(uVar23) < (u32)(uVar19));
                            pstChnRes->stEncBuf.u32InputYUVBuf2Size = (iVar53 + uVar23) - iVar24;
                            uVar10 = (u32)pstChnRes->stEncBuf.u64phyInputYUVBuf2End;
                            uVar25 = *(u32 *)((int)&pstChnRes->stEncBuf.u64phyInputYUVBuf2End + 4);
                            uVar54 = (u32)pstChnRes->stEncBuf.u64phyInputYUVBuf1End;
                            uVar26 = *(u32 *)((int)&pstChnRes->stEncBuf.u64phyInputYUVBuf1End + 4);
                            MVar20 = pstChnRes->stInputBufInfo.u32BufSize;
                            MI_VENC_INFO(800, "ms[%lld] u32BufSize:0x%x u32YBufSize:0x%x u32UVBufferSize:0x%x u64phyInputYUVBuf1End:0x%llx u64phyInputYUVBuf2End:0x%llx\n", mi_sys_get_boot_time_in_ns() / 1000000, MVar20, uVar18, uVar6, (((u64)(u32)(uVar26) << 32) | (u32)(uVar54)), (((u64)(u32)(uVar25) << 32) | (u32)((u32)pstChnRes->stEncBuf.u64phyInputYUVBuf2End)));
                        }
                    }
                LAB_60010042:
                    pstChnRes->stEncBuf.u8HskModeWithIfc = 0;
                    MVar3 = MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId);
                    if (MVar3 != 0)
                    {
                        iVar9 = 0;
                        if ((*(int *)((int)&pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg + 4) == 0x50000000 && (int)pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg == 1) && (iVar9 = g_stMiVencModParam.s32JpeHandShakeBlockEn, g_stMiVencModParam.s32JpeHandShakeBlockEn == -1))
                            iVar9 = 1;
                        pstChnRes->stEncBuf.u8HskMode = (MI_U8)iVar9;
                    }
                    pMVar45 = pstInputTask->pastInputPortBufInfo[0];
                    CamOsMemset(&stModParaInfo,0,0xe4);
                    MVar7 = g_mi_sys_internal_apis.mi_sys_GetModParaInfoArray(pMVar45,&stModParaInfo);
                    if (MVar7 == 0)
                    {
                        MVar20 = 0;
                        if ((stModParaInfo.u8SnrNum == 0) || (MVar20 = stModParaInfo.stParaInfos[0].u32IsoGain, (int)(stModParaInfo.bNIRProcessed << 0x1f) < 0))
                            goto LAB_600100cc;
                        iVar9 = 0;
                        uVar6 = 0;
                        pMVar46 = &stModParaInfo;
                        while ( 1 )
                        {
                            if ((int)(u32)stModParaInfo.u8SnrNum <= iVar9)
                                break;
                            uVar6 = uVar6 + pMVar46->stParaInfos[0].u32IsoGain;
                            MVar20 = pMVar46->stParaInfos[0].u32IsoGain;
                            MVar29 = pMVar46->stParaInfos[0].u32SensorId;
                            iVar53 = iVar9;
                            iVar9 = iVar9 + 1;
                            MI_VENC_INFO(886, "ms[%lld]  GetModParaInfoArray,num=%d,sensor=%d,iso=%d\n", mi_sys_get_boot_time_in_ns() / 1000000, iVar53, MVar29, MVar20);
                            pMVar46 = (MI_SYS_ModParaInfoArray_t *)(pMVar46->stParaInfos + 1);
                        }
                        uVar6 = ((u32)(uVar6) / (u32)((u32)stModParaInfo.u8SnrNum));
                        pstChnRes->stInputBufInfo.u32IspIsoLevel = uVar6;
                    }
                    else
                    {
                        MVar20 = 0;
                    LAB_600100cc:
                        pstChnRes->stInputBufInfo.u32IspIsoLevel = MVar20;
                    }
                    pstChnRes->stEncBuf.u32IsoLevel = pstChnRes->stInputBufInfo.u32IspIsoLevel;
                    uVar10 = *(u32 *)((int)pstChnRes->stInputBufInfo.phyFbcTableAddr + 4);
                    *(int *)&pstChnRes->stEncBuf.stInputCompressHeaderBuf[0].u64phyAddress = (int)pstChnRes->stInputBufInfo.phyFbcTableAddr[0];
                    *(u32 *)((int)&pstChnRes->stEncBuf.stInputCompressHeaderBuf[0].u64phyAddress + 4) = uVar10;
                    pstChnRes->stEncBuf.stInputCompressHeaderBuf[0].u32Size = pstChnRes->stInputBufInfo.u32FbcTableSize[0];
                    uVar10 = *(u32 *)((int)pstChnRes->stInputBufInfo.phyFbcTableAddr + 0xc);
                    *(int *)&pstChnRes->stEncBuf.stInputCompressHeaderBuf[1].u64phyAddress = (int)pstChnRes->stInputBufInfo.phyFbcTableAddr[1];
                    *(u32 *)((int)&pstChnRes->stEncBuf.stInputCompressHeaderBuf[1].u64phyAddress + 4) = uVar10;
                    pstChnRes->stEncBuf.stInputCompressHeaderBuf[1].u32Size = pstChnRes->stInputBufInfo.u32FbcTableSize[1];
                    if ((pstChnRes->stInputBufInfo.ePhylayoutType == RINGBUF_FRAME_DATA) && (pstChnRes->pstPrevChnRes != NULL))
                    {
                        uVar1 = pstDevRes->u16SubChannelMaxStride;
                        pstChnRes->stEncBuf.u32InputYUVBuf1Stride = (u32)uVar1;
                        pstChnRes->stEncBuf.u32InputYUVBuf2Stride = (u32)pstDevRes->u16SubChannelMaxStride;
                        uVar6 = (u32)uVar1 * iVar8;
                        pstChnRes->stEncBuf.u32InputYUVBuf1Size = uVar6;
                        pstChnRes->stEncBuf.u32InputYUVBuf2Size = uVar6 >> 1;
                    }
                    if (pstBufInfo != NULL)
                    {
                        if ((pstChnRes->pstNextChnRes == NULL) || (pstChnRes->pstNextChnRes->eBindType != E_MI_SYS_BIND_TYPE_HW_RING))
                        {
                            pstChnRes->stEncBuf.stOutputYuvBuf[0].u32Srtide = pstBufInfo->stFrameData.u32Stride[0];
                            MVar20 = pstBufInfo->stFrameData.u32Stride[1];
                        }
                        else
                        {
                            if (pstChnRes->pstPrevChnRes == NULL)
                                pstDevRes->u16SubChannelMaxStride = (MI_U16)pstBufInfo->stFrameData.u32Stride[0];
                            pstChnRes->stEncBuf.stOutputYuvBuf[0].u32Srtide = (u32)pstDevRes->u16SubChannelMaxStride;
                            MVar20 = (MI_U32)pstDevRes->u16SubChannelMaxStride;
                        }
                        pstChnRes->stEncBuf.stOutputYuvBuf[1].u32Srtide = MVar20;
                        uVar10 = *(u32 *) ((int)pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].phyAddr + 0xc);
                        *(int *)&pstChnRes->stEncBuf.stOutputYuvBuf[0].u64phyAddress = (int)pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].phyAddr[1];
                        *(u32 *)((int)&pstChnRes->stEncBuf.stOutputYuvBuf[0].u64phyAddress + 4) = uVar10;
                        pstChnRes->stEncBuf.stOutputYuvBuf[0].pVirtualAddress = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].pVirAddr[0];
                        iVar9 = *(int *)pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Stride;
                        iVar8 = (int)pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].phyAddr[1];
                        pstChnRes->stEncBuf.stOutputYuvBuf[0].u32Size = iVar9 - iVar8;
                        MVar20 = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u32BufSize;
                        *(u32 *)&pstChnRes->stEncBuf.stOutputYuvBuf[1].u64phyAddress = *(u32 *) pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Stride;
                        *(MI_U32 *)((int)&pstChnRes->stEncBuf.stOutputYuvBuf[1].u64phyAddress + 4) = MVar20;
                        pstChnRes->stEncBuf.stOutputYuvBuf[1].pVirtualAddress = pstBufInfo->stFrameDataMultiPlane.stSubPlanes[0].pVirAddr[1];
                        pstChnRes->stEncBuf.stOutputYuvBuf[1].u32Size = (pstBufInfo->stFrameData.u32BufSize + iVar8) - iVar9;
                        pMVar27 = pstChnRes->pstNextChnRes;
                        if (pMVar27 == NULL)
                        {
                            if (pstChnRes->bOutPortEn == 0)
                                goto LAB_6001040c;
                            pstChnRes->stEncBuf.stOutputYuvResolution.u32Width = pstChnRes->stOutPortParam.u32Width;
                            MVar20 = pstChnRes->stOutPortParam.u32Height;
                        }
                        else
                        {
                            pstChnRes->stEncBuf.stOutputYuvResolution.u32Width = pMVar27->stUserDynamicParam.u32SourceW;
                            MVar20 = pMVar27->stUserDynamicParam.u32SourceH;
                        }
                        pstChnRes->stEncBuf.stOutputYuvResolution.u32Height = MVar20;
                    }
                LAB_6001040c:
                    if (pstTaskInfo->bOutputEs != 0)
                    {
                        MVar3 = pstChnRes->bForceSkip;
                        pstChnRes->stEncBuf.bRequestI = pstChnRes->bRequestIdr;
                        pstChnRes->stEncBuf.bForceSkip = MVar3;
                        pstChnRes->bRequestIdr = 0;
                        pstChnRes->bRequestIdrInstant = 0;
                        pstChnRes->bForceSkip = 0;
                        MVar3 = MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId);
                        cVar2 = (s8)g_stMiVencModParam.discard_dqf;
                        if (MVar3 != 0)
                            cVar2 = (s8)g_stMiVencModParam.discard_dqp;
                        pstChnRes->stEncBuf.s8QpOffset = pstChnRes->stFLCtx.u8AbortCnt * cVar2;
                    }
                    MVar43 = pstChnRes->stInputBufInfo.ePixelFormat;
                    if (pstChnRes->eInputFormat == MVar43)
                    {
                    LAB_60010488:
                        MI_VENC_DEBUG_DumpInputBuf(pstDevRes->u32DevId,uVar4);
                        uVar6 = MI_VENC_CORE_SetDynamicAttr(pstDevRes->u32DevId,uVar4);
                        local_13c = 0;
                        if (uVar6 == MI_ERR_VENC_BUSY)
                        {
                            MVar20 = pstDevRes->u32DevId;
                            uVar18 = uVar4;
                            MI_VENC_INFO(1008, "ms[%lld] dev%u chn%u MI_VENC_CORE_SetDynamicAttr busy s32Ret:0x%x\n", mi_sys_get_boot_time_in_ns() / 1000000, MVar20, uVar18, uVar6);
                            MVar15 = 3;
                        LAB_600104de:
                            pstChnRes->u8ProcRewindPos = MVar15;
                            if (((pstTaskInfo->bOutputEs != 0) && (pstDevRes->bBspRingEnable == 0)) && (MVar7 = g_mi_sys_internal_apis.mi_sys_RingPool_CancelUnFinishedTailRecord (pstTaskInfo->handle,&pstTaskInfo->stNextFreeSpace,0,0), MVar7 != 0))
                                DBG_ERR(1314, "dev%u chn%u CannelTailRecord ret=%d\n", pstDevRes->u32DevId, uVar4, MVar7);
                            MI_VENC_CORE_PutTaskInfo(pstDevRes->u32DevId,pstChnRes->u32ChnId,pstTaskInfo);
                            if ((local_13c == 0) && (pstDevRes->stExtraCaps.bGopSupport != 0))
                                MI_VENC_RGN_NotifyFrameDone(pstDevRes->u32DevId,uVar4,0,pstInputTask);
                            mVar21 = pstDevRes->u32DevId;
                            MVar3 = MI_VENC_CORE_IsH26xDevice(mVar21);
                            if (MVar3 != 0)
                                MI_VENC_RGN_FreeMemCmdq(mVar21,(u32)pstInputTask->u16ChnId);
                            mVar42 = E_MI_SYS_TASK_RETRY_LATER;
                            pstChnRes->u32InBlockCnt = pstChnRes->u32InBlockCnt + 1;
                            goto LAB_60010896;
                        }
                        if ((pstTaskInfo->bOutputEs != 0) && (((MVar28 = pstChnRes->stChnAttr.stRcAttr.eRcMode, (MVar28 & ~E_MI_VENC_RC_MODE_MJPEGFIXQP) == E_MI_VENC_RC_MODE_H264UBR || (MVar28 == E_MI_VENC_RC_MODE_UBR)) && (MI_VENC_CORE_UpdateUbrParam(pstDevRes->u32DevId,uVar4,pstEncBufs), pstChnRes->stUserEncParam.bDropCurrentFrame != 0))))
                        {
                            pstChnRes->u32DropForUserFlow = pstChnRes->u32DropForUserFlow + 1;
                            MVar15 = 28;
                            goto LAB_600101aa;
                        }
                        pstChnRes->u32CustMapEnCnt = pstChnRes->u32CustMapEnCnt + 1;
                        mVar21 = pstDevRes->u32DevId;
                        MVar3 = MI_VENC_CORE_IsH26xDevice(mVar21);
                        if (MVar3 != 0)
                            MI_VENC_RGN_AllocMemCmdq(mVar21,pstChnRes->u32ChnId);
                        pMVar47 = pstChnRes->pstRgnMemCmdq;
                        pstChnRes->bRgnAttached = 0;
                        if ((pMVar47 == NULL) || (MVar3 = MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId), MVar3 == 0))
                        {
                            if (pstMHALCMDQ != NULL)
                            {
                                pMVar47 = NULL;
                                goto LAB_6001094a;
                            }
                        LAB_6001095c:
                            pstCmdq = NULL;
                        }
                        else
                        {
                            (*pMVar47->MHAL_CMDQ_MemCmdqAbortBuf)(pMVar47);
                            pstCmdq = pMVar47;
                            if (pstMHALCMDQ != NULL)
                            {
                            LAB_6001094a:
                                MVar3 = MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId);
                                pstCmdq = pstMHALCMDQ;
                                if ((MVar3 == 0) && (pstCmdq = pMVar47, pMVar47 == NULL))
                                    goto LAB_6001095c;
                            }
                            if (pstDevRes->stExtraCaps.bGopSupport != 0)
                                local_13c = MI_VENC_RGN_Process(pstDevRes->u32DevId,uVar4,pstCmdq,pstInputTask, pstTaskInfo->bOutputEs);
                        }
                        MVar3 = pstChnRes->bRgnAttached;
                        pstChnRes->stEncBuf.pCmdQ = pstCmdq;
                        iVar8 = 1;
                        pstChnRes->stEncBuf.u8RgnAttached = MVar3 == 1;
                        pstTaskInfo->u32HasEncodeSize = 0;
                        uVar10 = *(u32 *)((int)&pstChnRes->stInputBufInfo.u64Pts + 4);
                        *(int *)&pstTaskInfo->stNextFreeSpace.u64Pts = (int)pstChnRes->stInputBufInfo.u64Pts ;
                        *(u32 *)((int)&pstTaskInfo->stNextFreeSpace.u64Pts + 4) = uVar10;
                        uVar10 = *(u32 *)((int)&pstChnRes->u64SeqNum + 4);
                        *(int *)&pstTaskInfo->stNextFreeSpace.u64SeqNum = (int)pstChnRes->u64SeqNum;
                        *(u32 *)((int)&pstTaskInfo->stNextFreeSpace.u64SeqNum + 4) = uVar10;
                        pstTaskInfo->stNextFreeSpace.u64ExtFlags = 0;
                        *(MI_VENC_ModType_e *)&pstTaskInfo->stNextFreeSpace.u64ExtFlags = pstChnRes->stChnAttr.stVeAttr.eType << 1;
                        *(u32 *)((int)&pstTaskInfo->stNextFreeSpace.u64ExtFlags + 4) = 0;
                        *(u32 *)&pstTaskInfo->stNextFreeSpace.bEndOfStream = (u32)pstChnRes->stInputBufInfo.bEndOfStream;
                        *(u32 *)((int)&pstTaskInfo->stNextFreeSpace.bEndOfStream + 4) = 0;
                        pstTaskInfo->stNextFreeSpace.u32Gradient = pstChnRes->stEncBuf.u32Gradient;
                        pstTaskInfo->stNextFreeSpace.u16ChnId = (MI_U16)pstChnRes->u32ChnId;
                        uVar10 = *(u32 *)((int)&pstChnRes->stEncBuf.phyInputYUVBuf1 + 4);
                        *(int *)&pstTaskInfo->phyInputYUVBuf1 = (int)pstChnRes->stEncBuf.phyInputYUVBuf1;
                        *(u32 *)((int)&pstTaskInfo->phyInputYUVBuf1 + 4) = uVar10;
                        MVar20 = pstChnRes->stInputBufInfo.u32BufSize;
                        pstTaskInfo->eBufState = E_MI_VENC_BUFSTATE_ENCODE;
                        pstTaskInfo->u32InputYUVSize = MVar20;
                        MI_VENC_CORE_AddTaskInfo(pstDevRes->u32DevId,pstChnRes->u32ChnId,pstTaskInfo);
                        MVar20 = pstChnRes->stEncBuf.stImiBuffer.u32Srtide;
                        MVar29 = pstChnRes->stEncBuf.stImiBuffer.u32Size;
                        uVar10 = (u32)pstChnRes->stEncBuf.stImiBuffer.u64phyAddress;
                        uVar25 = *(u32 *)((int)&pstChnRes->stEncBuf.stImiBuffer.u64phyAddress + 4);
                        v10 = pstChnRes->stEncBuf.eInputMode;
                        uVar6 = (u32)pstChnRes->stEncBuf.u16RingBufHeight;
                        uVar18 = (u32)pstChnRes->stEncBuf.u16RingBufStartline;
                        uVar19 = (u32)pstChnRes->stEncBuf.u16FrameIdx;
                        MVar30 = pstChnRes->stInputBufInfo.u32SequenceNumber;
                        uVar54 = (u32)pstChnRes->u64SeqNum;
                        uVar26 = *(u32 *)((int)&pstChnRes->u64SeqNum + 4);
                        MVar31 = pstChnRes->u32ChnId;
                        MVar32 = pstDevRes->u32DevId;
                        MI_VENC_INFO(1107, "ms[%lld] dev%u chn%u seq%llu frmIdx:sys(%u)->mhal(%u) ring:startLine%u height%u mode%u imi:(0x%llx 0x%x %u)\n", mi_sys_get_boot_time_in_ns() / 1000000, MVar32, MVar31, (((u64)(u32)(uVar26) << 32) | (u32)(uVar54)), MVar30, uVar19, uVar18, (u32)pstChnRes->stEncBuf.u16RingBufHeight, v10, (((u64)(u32)(uVar25) << 32) | (u32)((u32)pstChnRes->stEncBuf.stImiBuffer.u64phyAddress)), MVar29, MVar20);
                        pvVar14 = pstChnRes->stEncBuf.pCmdQ;
                        MVar20 = pstChnRes->stEncBuf.stInputCompressHeaderBuf[1].u32Size;
                        uVar10 = (u32)pstChnRes->stEncBuf.stInputCompressHeaderBuf[1].u64phyAddress;
                        uVar33 = *(u32 *) ((int)&pstChnRes->stEncBuf.stInputCompressHeaderBuf[1].u64phyAddress + 4);
                        MVar29 = pstChnRes->stEncBuf.stInputCompressHeaderBuf[0].u32Size;
                        uVar54 = (u32)pstChnRes->stEncBuf.stInputCompressHeaderBuf[0].u64phyAddress;
                        uVar34 = *(u32 *) ((int)&pstChnRes->stEncBuf.stInputCompressHeaderBuf[0].u64phyAddress + 4);
                        MVar30 = pstChnRes->stEncBuf.u32InputYUVBuf2Size;
                        MVar31 = pstChnRes->stEncBuf.u32InputYUVBuf2Stride;
                        uVar25 = (u32)pstChnRes->stEncBuf.u64phyInputYUVBuf2End;
                        uVar35 = *(u32 *)((int)&pstChnRes->stEncBuf.u64phyInputYUVBuf2End + 4);
                        uVar26 = (u32)pstChnRes->stEncBuf.phyInputYUVBuf2;
                        uVar36 = *(u32 *)((int)&pstChnRes->stEncBuf.phyInputYUVBuf2 + 4);
                        MVar32 = pstChnRes->stEncBuf.u32InputYUVBuf1Size;
                        MVar37 = pstChnRes->stEncBuf.u32InputYUVBuf1Stride;
                        uVar40 = (u32)pstChnRes->stEncBuf.u64phyInputYUVBuf1End;
                        uVar38 = *(u32 *)((int)&pstChnRes->stEncBuf.u64phyInputYUVBuf1End + 4);
                        uVar41 = (u32)pstChnRes->stEncBuf.phyInputYUVBuf1;
                        uVar39 = *(u32 *)((int)&pstChnRes->stEncBuf.phyInputYUVBuf1 + 4);
                        MI_VENC_INFO(1113, "ms[%lld] YBuf(0x%llx 0x%llx %u 0x%x) UVBuf(0x%llx 0x%llx %u 0x%x) YHeadBuf(0x%llx 0x%x) UVHeaderBuf(0x%llx 0x%x) pCmdQ:0x%px\n", mi_sys_get_boot_time_in_ns() / 1000000, (((u64)(u32)(uVar39) << 32) | (u32)(uVar41)), (((u64)(u32)(uVar38) << 32) | (u32)(uVar40)), MVar37, MVar32, (((u64)(u32)(uVar36) << 32) | (u32)(uVar26)), (((u64)(u32)(uVar35) << 32) | (u32)(uVar25)), MVar31, MVar30, (((u64)(u32)(uVar34) << 32) | (u32)(uVar54)), MVar29, (((u64)(u32)(uVar33) << 32) | (u32)((u32)pstChnRes->stEncBuf.stInputCompressHeaderBuf[1].u64phyAddress)), MVar20, pvVar14);
                        MVar20 = pstChnRes->stEncBuf.stOutputYuvBuf[1].u32Srtide;
                        MVar29 = pstChnRes->stEncBuf.stOutputYuvBuf[1].u32Size;
                        pvVar14 = pstChnRes->stEncBuf.stOutputYuvBuf[1].pVirtualAddress;
                        uVar10 = (u32)pstChnRes->stEncBuf.stOutputYuvBuf[1].u64phyAddress;
                        uVar26 = *(u32 *) ((int)&pstChnRes->stEncBuf.stOutputYuvBuf[1].u64phyAddress + 4);
                        MVar31 = pstChnRes->stEncBuf.stOutputYuvBuf[0].u32Srtide;
                        MVar37 = pstChnRes->stEncBuf.stOutputYuvBuf[0].u32Size;
                        v8 = pstChnRes->stEncBuf.stOutputYuvBuf[0].pVirtualAddress;
                        uVar54 = (u32)pstChnRes->stEncBuf.stOutputYuvBuf[0].u64phyAddress;
                        uVar40 = *(u32 *) ((int)&pstChnRes->stEncBuf.stOutputYuvBuf[0].u64phyAddress + 4);
                        v6_00 = pstChnRes->stEncBuf.u32Gradient;
                        v5_00 = pstChnRes->stEncBuf.u32OutputBufSize;
                        v4 = pstChnRes->stEncBuf.pVirtOutputBuf;
                        uVar25 = (u32)pstChnRes->stEncBuf.phyOutputBuf;
                        uVar41 = *(u32 *)((int)&pstChnRes->stEncBuf.phyOutputBuf + 4);
                        MI_VENC_INFO(1122, "ms[%lld] Output(p0x%llx v0x%px s0x%x) gradient:%u OutputYuv(Y:0x%llx 0x%px 0x%x %u UV:0x%llx 0x%px 0x%x %u)\n", mi_sys_get_boot_time_in_ns() / 1000000, (((u64)(u32)(uVar41) << 32) | (u32)(uVar25)), v4, v5_00, v6_00, (((u64)(u32)(uVar40) << 32) | (u32)(uVar54)), v8, MVar37, MVar31, (((u64)(u32)(uVar26) << 32) | (u32)((u32)pstChnRes->stEncBuf.stOutputYuvBuf[1].u64phyAddress)), pvVar14, MVar29, MVar20);
                        MVar7 = MI_VENC_CORE_ValidBufferSize(pstDevRes->u32DevId,uVar4,pstEncBufs);
                        if (MVar7 != 0)
                        {
                            if (pstChnRes->u32BindFrameCnt < 4)
                            {
                                MVar20 = pstChnRes->u32ChnId;
                                iVar8 = 2;
                                uVar10 = 0x46f;
                                p4 = "[AT_IGNORE]dev%d chn%d valid bufsize err:0x%x\n";
                                pcVar5 = "\x1b[1;33m";
                                DBG_WRN(1135, p4, pstDevRes->u32DevId, MVar20, MVar7);
                            }
                            else
                            {
                                pvVar14 = MI_SYS_Proc_FuncName();
                                MVar20 = pstChnRes->u32ChnId;
                                uVar10 = 0x473;
                                p4 = "dev%d chn%d valid bufsize err:0x%x\n";
                                pcVar5 = "\x1b[1;31m";
                                MI_SYS_Proc_Print(iVar8, iVar8, "", "\x1b[1;31m", p4, IS_PRINT_MATCH_venc, __FILE__, pvVar14, 0x473, pstDevRes->u32DevId, MVar20, MVar7);
                            }
                            pstChnRes->u32DropForTaskInfo = pstChnRes->u32DropForTaskInfo + 1;
                            pstChnRes->u8ProcDropInputPos = 20;
                            goto LAB_6000fa14;
                        }
                        CamOsTimerModify(&pstChnRes->monitor_timer,0x3c);
                        if (pstChnRes->bStreamOn == 0)
                        {
                            pstChnRes->u32DropForUserFlow = pstChnRes->u32DropForUserFlow + 1;
                            MVar15 = 30;
                        }
                        else
                        {
                            uVar6 = (*pstDevRes->pstHalDevCb->EncodeOneFrame)(pstChnRes->hInst,pstEncBufs);
                            if (uVar6 == 0)
                            {
                                MI_VENC_CORE_EncodeTimeRecordStart(pstChnRes);
                                if (pstDevRes->bHasReset != 0)
                                {
                                    CamOsGetMonotonicTime(&pstDevRes->stResetTimeEnd);
                                    lVar51 = CamOsTimeDiff(&pstDevRes->stResetTimeStart,&pstDevRes->stResetTimeEnd,1);
                                    pstDevRes->bHasReset = 0;
                                    pstDevRes->u32LastResetTime = (MI_U32)lVar51;
                                }
                                CamOsGetMonotonicTime(&pstTaskInfo->stEnqueTime);
                                CamOsAtomicIncReturn(&pstChnRes->stAtomTaskCnt);
                                CamOsAtomicIncReturn(&pstDevRes->stAtomTaskCnt);
                                if ((pstChnRes->b2PoolExistandSwitchedto2nd == 0) && (pstChnRes->htmpRingPoolHandle != (MI_SYS_RINGPOOL_HANDLE)0x0))
                                    pstChnRes->ref_cnt = pstChnRes->ref_cnt + 1;
                                if (pstTaskInfo->bOutputEs == 1)
                                {
                                    if (pstChnRes->u32ReceiveFrameCnt != 0)
                                        pstChnRes->u32ReceiveFrameCnt = pstChnRes->u32ReceiveFrameCnt - 1;
                                    pstChnRes->u32InFrameCnt = pstChnRes->u32InFrameCnt + 1;
                                }
                                MVar3 = pstTaskInfo->bOutputYuv;
                                mVar42 = E_MI_SYS_TASK_RUNING;
                                pstChnRes->eInstanceStatus = E_MI_VENC_IMPL_TASK_IDLE;
                                if (MVar3 == 1)
                                    pstChnRes->u32InYuvCnt = pstChnRes->u32InYuvCnt + 1;
                                pstChnRes->u32InTotalCnt = pstChnRes->u32InTotalCnt + 1;
                                goto LAB_60010896;
                            }
                            DBG_ERR(1175, "dev%u chn%u EncodeOneFrame s32Ret:0x%x\n", pstDevRes->u32DevId, uVar4, uVar6);
                            if (uVar6 == 0x12)
                            {
                                MVar15 = 4;
                                goto LAB_600104de;
                            }
                            pstChnRes->u32DropForDrvFlow = pstChnRes->u32DropForDrvFlow + 1;
                            MVar15 = 29;
                        }
                        pstChnRes->u8ProcDropInputPos = MVar15;
                    }
                    else
                    {
                        MVar3 = MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId);
                        if (MVar3 == 0)
                        {
                            pstChnRes->eInputFormat = MVar43;
                            MI_VENC_CORE_SetInputPortBufExtConf(pstDevRes->u32DevId,pstChnRes->u32ChnId,pstChnRes->eBindType);
                            uVar6 = pstChnRes->u32SetParam;
                            pstChnRes->u32SetParam = uVar6 | 3;
                            if (pstChnRes->stUserDynamicParam.stUserCrop.bEnable != 0)
                                pstChnRes->u32SetParam = uVar6 | 0x23;
                            goto LAB_60010488;
                        }
                        local_13c = 0;
                        DBG_ERR(976, "dev%u chn%u yuv format(%d) not support\n", pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->stInputBufInfo.ePixelFormat);
                        pstChnRes->u32DropForTaskInfo = pstChnRes->u32DropForTaskInfo + 1;
                        pstChnRes->u8ProcDropInputPos = 27;
                    }
                    if (((pstTaskInfo->bOutputEs != 0) && (pstDevRes->bBspRingEnable == 0)) && (MVar7 = g_mi_sys_internal_apis.mi_sys_RingPool_CancelUnFinishedTailRecord (pstTaskInfo->handle,&pstTaskInfo->stNextFreeSpace,0,0), MVar7 != 0))
                    {
                        DBG_ERR(1268, "dev%u chn%u CannelTailRecord ret=%d\n", pstDevRes->u32DevId, uVar4, MVar7);
                    }
                }
                else
                {
                    if (MVar44 != REALTIME_FRAME_DATA)
                        goto LAB_60010042;
                    if (pstInputTask->eRam == E_MI_SYS_DRAM)
                    {
                        MVar43 = pstChnRes->stInputBufInfo.ePixelFormat;
                        MVar20 = pstInputTask->u32RamSize;
                        uVar6 = MVar20;
                        if (MVar43 != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
                            uVar6 = (MVar20 << 1) / 3;
                        pstChnRes->stEncBuf.eInputMode = E_MI_VENC_IMPL_INPUT_RING;
                        uVar18 = MVar20 - uVar6;
                        pstChnRes->stEncBuf.u16RingBufHeight = pstChnRes->stInputBufInfo.u16RingBufRealTotalHeight;
                        pstChnRes->stEncBuf.u16RingBufStartline = 0;
                        uVar19 = (u32)pstInputTask->phyRamAddr;
                        iVar9 = *(int *)((int)&pstInputTask->phyRamAddr + 4);
                        *(u32 *)&pstChnRes->stEncBuf.phyInputYUVBuf1 = uVar19;
                        *(int *)((int)&pstChnRes->stEncBuf.phyInputYUVBuf1 + 4) = iVar9;
                        uVar23 = uVar19 + uVar6;
                        iVar9 = iVar9 + (u32)((u32)(uVar19) + (u32)(uVar6) < (u32)(uVar19));
                        *(u32 *)&pstChnRes->stEncBuf.phyInputYUVBuf2 = uVar23;
                        *(int *)((int)&pstChnRes->stEncBuf.phyInputYUVBuf2 + 4) = iVar9;
                        pstChnRes->stEncBuf.u32InputYUVBuf1Size = uVar6;
                        pstChnRes->stEncBuf.u32InputYUVBuf2Size = uVar18;
                        if (MVar43 == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
                        {
                            *(u32 *)&pstChnRes->stEncBuf.u64phyInputYUVBuf1End = uVar23 - 1;
                            *(u32 *)((int)&pstChnRes->stEncBuf.u64phyInputYUVBuf1End + 4) = iVar9 + -1 + (u32)(uVar23 != 0);
                            pstChnRes->stEncBuf.u64phyInputYUVBuf2End = 0;
                        }
                        else
                        {
                            *(u32 *)&pstChnRes->stEncBuf.u64phyInputYUVBuf1End = uVar23 - 1;
                            *(u32 *)((int)&pstChnRes->stEncBuf.u64phyInputYUVBuf1End + 4) = iVar9 + -1 + (u32)(uVar23 != 0);
                            *(u32 *)&pstChnRes->stEncBuf.u64phyInputYUVBuf2End = uVar23 + uVar18 + -1;
                            *(u32 *)((int)&pstChnRes->stEncBuf.u64phyInputYUVBuf2End + 4) = iVar9 + (u32)((u32)(uVar23) + (u32)(uVar18) < (u32)(uVar23)) + -1 + (u32)(uVar23 + uVar18 != 0);
                        }
                        goto LAB_60010042;
                    }
                    DBG_ERR(840, "real-time mode only support dram\n");
                    local_13c = 0;
                }
            }
            else
            {
                MVar20 = MI_VENC_CORE_GetJpeDropRecordCnt(pstChnRes);
                if (pstChnRes->u32MaxStrmCnt < 6)
                {
                    uVar6 = 1;
                }
                else
                    uVar6 = pstChnRes->u32MaxStrmCnt / 3;
                if (MVar20 <= uVar6)
                    goto LAB_600100d2;
                pcVar5 = MI_SYS_Proc_FuncName();
                if (pstChnRes->u32MaxStrmCnt < 6)
                {
                    uVar6 = 1;
                    MI_SYS_Proc_Print(5, 5, "\0017", "", "ms[%lld] dev%u chn%u ring buffer reencode over %d times\n", IS_PRINT_MATCH_venc, __FILE__, pcVar5, 0x2a9, mi_sys_get_boot_time_in_ns() / 1000000, pstDevRes->u32DevId, uVar4, 1);
                }
                else
                {
                    uVar6 = pstChnRes->u32MaxStrmCnt / 3;
                    MI_SYS_Proc_Print(5, 5, "\0017", "", "ms[%lld] dev%u chn%u ring buffer reencode over %d times\n", IS_PRINT_MATCH_venc, __FILE__, pcVar5, 0x2a9, mi_sys_get_boot_time_in_ns() / 1000000, pstDevRes->u32DevId, uVar4, uVar6);
                }
                pstChnRes->u32DropForBufFull = pstChnRes->u32DropForBufFull + 1;
                pstTaskInfo->bOutputEs = 0;
            LAB_6000fe4e:
                if (pstBufInfo != NULL)
                {
                LAB_6000fe56:
                    if (pstDevRes->bBspRingEnable != 0)
                        goto LAB_6000fe5c;
                    goto LAB_6000fe70;
                }
            LAB_6001016a:
                MVar20 = pstChnRes->u32ChnId;
                MVar29 = pstDevRes->u32DevId;
                MI_VENC_INFO(702, "ms[%lld] dev%u chn%u  drop frame\n", mi_sys_get_boot_time_in_ns() / 1000000, MVar29, MVar20);
                MVar15 = 25;
            LAB_600101aa:
                local_13c = 0;
                pstChnRes->u8ProcDropInputPos = MVar15;
            }
        }
        else
        {
            pstBufInfo = pstOutputTask->pastOutputPortBufInfo[0];
            if (pstBufInfo == NULL)
            {
                pstChnRes->u32DropForNoYuv = pstChnRes->u32DropForNoYuv + 1;
            }
            else
                pstTaskInfo->bOutputYuv = 1;
            if ((((pstChnRes->pstNextChnRes == NULL) && (pstChnRes->pstPrevChnRes == NULL)) && (pstChnRes->bOutPortEn == 0)) || ((bVar49 = pstOutputTask->pastOutputPortBufInfo[1] != NULL, pstTaskInfo->bOutputEs = bVar49, bVar49 || (pstChnRes->u32DropForNoEs = pstChnRes->u32DropForNoEs + 1, pstBufInfo != NULL))))
                goto LAB_6000fcfe;
            pstChnRes->u32DropForFrc = pstChnRes->u32DropForFrc + 1;
            MVar15 = 22;
        LAB_6000fc7a:
            pstChnRes->u8ProcDropInputPos = MVar15;
        }
    }
    else
    {
        uVar18 = (u32)pstChnRes->bBind;
        uVar19 = (u32)pstChnRes->bStart;
        MVar20 = pstDevRes->u32DevId;
        uVar6 = uVar4;
        MI_VENC_INFO(563, "ms[%lld] dev%u chn%u bStart[%u] bBind[%u]\n", mi_sys_get_boot_time_in_ns() / 1000000, MVar20, uVar4, uVar19, uVar18);
        pstChnRes->u32DropForUserFlow = pstChnRes->u32DropForUserFlow + 1;
        MVar15 = 18;
    LAB_6000fa0e:
        pstTaskInfo = NULL;
        pstChnRes->u8ProcDropInputPos = MVar15;
    }
LAB_6000fa14:
    uVar6 = MI_VENC_CORE_SetCustomMap(pstDevRes->u32DevId,uVar4);
    if (uVar6 != 0)
    {
        DBG_ERR(1276, "dev%u chn%u SetCustomMap err:0x%x\n", pstDevRes->u32DevId, uVar4, uVar6);
    }
    MI_VENC_CORE_PutTaskInfo(pstDevRes->u32DevId,pstChnRes->u32ChnId,pstTaskInfo);
    if ((local_13c == 0) && (pstDevRes->stExtraCaps.bGopSupport != 0))
        MI_VENC_RGN_NotifyFrameDone(pstDevRes->u32DevId,uVar4,0,pstInputTask);
    mVar21 = pstDevRes->u32DevId;
    MVar3 = MI_VENC_CORE_IsH26xDevice(mVar21);
    if (MVar3 != 0)
        MI_VENC_RGN_FreeMemCmdq(mVar21,(u32)pstInputTask->u16ChnId);
    pstChnRes->u32InDropCnt = pstChnRes->u32InDropCnt + 1;
    p_Var22 = pMVar17->SetHskMode;
    if ((p_Var22 != NULL) && (*(int *)((int)&pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg + 4) == 0x50000000 && (int)pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg == 1))
        (*p_Var22)(pstDevRes->u32DevId,0);
    mVar42 = E_MI_SYS_TASK_DROP;
    mi_venc_RecSw(&pstChnRes->stFps1s,1,0);
    mi_venc_RecSw(&pstChnRes->stFps10s,1,0);
    mi_venc_RecSw(&pstChnRes->stFpsGop,1,0);
LAB_60010896:
    MVar3 = MI_VENC_DEBUG_IsDropOutputTask(pstDevRes->u32DevId,pstChnRes->u32ChnId);
    if (MVar3 == 1)
        MI_VENC_CORE_ReleaseRingPoolRecords(pstDevRes->u32DevId,uVar4);
    if (mVar42 != E_MI_SYS_TASK_RETRY_LATER)
        pstChnRes->u32BindFrameCnt = pstChnRes->u32BindFrameCnt + 1;
    CamOsTsemUp(&pstChnRes->semLock);
    if (pstDevRes != NULL)
        CamOsTsemUp(&pstDevRes->semLock);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId,uVar4,E_MI_VENC_FLOW_ID_ENQUEUE);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId,uVar4,E_MI_VENC_FLOW_ID_ENQUEUE_TO_BARRIER);
    MVar20 = pstChnRes->u32ChnId;
    MVar29 = pstDevRes->u32DevId;
    v5_01 = mVar42;
    MI_VENC_INFO(1255, "ms[%lld] dev%u chn%u eTaskStatus:%u\n", mi_sys_get_boot_time_in_ns() / 1000000, MVar29, MVar20, v5_01);
    return mVar42;
}

MI_S32 MI_VENC_PASS_BarrierInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    u32 v2;
    MI_VENC_CORE_ChnRes_t *pMVar2;
    u32 v4;
    MI_VENC_CORE_DevRes_t *pstDevRes = pUsrData;
    MS_S32 (*p_Var3)(void *);
    u32 uVar4;

    uVar4 = (u32)pstInputTask->u16ChnId;
    v2 = _MI_VENC_PASS_CheckInputTaskParam(pstMHALCMDQ,pstInputTask,pstDevRes,pstDevRes);
    if (v2 == 0)
    {
        pMVar2 = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId,uVar4);
        MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId,uVar4,E_MI_VENC_FLOW_ID_ENQUEUE_TO_BARRIER);
        MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(pstDevRes->u32DevId,uVar4,E_MI_VENC_FLOW_ID_BARRIER_TO_BARRIER);
        MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId,uVar4,E_MI_VENC_FLOW_ID_BARRIER);
        if (pstDevRes != NULL)
            CamOsTsemDown(&pstDevRes->semLock);
        CamOsTsemDown(&pMVar2->semLock);
        if (pMVar2->bStart == 1)
        {
            v4 = CamOsAtomicRead(&pMVar2->stAtomTaskCnt);
            if ((v4 == 0) || ((int)(u32)pMVar2->u8MaxTaskCnt < (int)v4))
            {
                v2 = 0x1f;
                DBG_ERR(1376, "dev%u chn%u s32ChnTaskCnt[%u] is wrong, please check\n", pstDevRes->u32DevId, uVar4, v4);
            }
            else if ((pstDevRes->pstHalDevCb != NULL) && (p_Var3 = pstDevRes->pstHalDevCb->BarrierOneFrame, p_Var3 != NULL))
                (*p_Var3)(pMVar2->hInst);
        }
        else
        {
            v2 = 0x13;
            DBG_ERR(1367, "dev%u chn%u stop\n", pstDevRes->u32DevId, pMVar2->u32ChnId);
        }
        CamOsTsemUp(&pMVar2->semLock);
        if (pstDevRes != NULL)
            CamOsTsemUp(&pstDevRes->semLock);
        MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId,uVar4,E_MI_VENC_FLOW_ID_BARRIER);
        MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId,uVar4,E_MI_VENC_FLOW_ID_BARRIER_TO_CHECK);
        MI_VENC_INFO(1393, "ms[%lld] dev%u chn%u s32Ret:0x%x\n", mi_sys_get_boot_time_in_ns() / 1000000, pstDevRes->u32DevId, pMVar2->u32ChnId, v2);
    }
    else
        DBG_ERR(1350, "Invalid InputParam 0x%x\n", v2);
    return v2;
}

mi_sys_TaskStatus_e MI_VENC_PASS_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_BOOL MVar1;
    u32 uVar2;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_VENC_IMPL_InstanceStatus_e MVar4;
    u32 uVar5;
    MI_S32 MVar6;
    MI_SYS_FrameData_PhySignalType v4;
    struct CamOsListHead_t *pCVar8;
    u32 uVar9;
    MI_U32 MVar10;
    u32 uVar11;
    mi_venc_DevId_e mVar12;
    struct CamOsListHead_t *pCVar13;
    mi_sys_TaskStatus_e mVar14;
    CamOsTsem_t *p0;
    u32 uVar15;
    MI_BOOL bVar16;
    u64 uVar17;
    u64 local_58;
    u32 local_50;
    u32 uStack_4c;
    CamOsTimespec_t stCheckTime;

    uVar2 = _MI_VENC_PASS_CheckInputTaskParam(pstMHALCMDQ,pstInputTask,pUsrData,pUsrData);
    if (uVar2 != 0)
    {
        DBG_ERR(1417, "Invalid InputParam 0x%x\n", uVar2);
        return E_MI_SYS_TASK_DROP;
    }
    uVar2 = (u32)pstInputTask->u16ChnId;
    if (pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        v4 = pstInputTask->pastInputPortBufInfo[0]->stFrameData.ePhylayoutType;
    }
    else
        v4 = NORMAL_FRAME_DATA;
    pstChnRes = MI_VENC_CORE_GetChnResHandle(*(MI_VENC_DEV *)((int)pUsrData + 4),uVar2);
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(*(MI_VENC_DEV *)((int)pUsrData + 4),uVar2,E_MI_VENC_FLOW_ID_BARRIER_TO_CHECK);
    MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(*(MI_VENC_DEV *)((int)pUsrData + 4),uVar2,E_MI_VENC_FLOW_ID_CHECK_TO_CHECK);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(*(MI_VENC_DEV *)((int)pUsrData + 4),uVar2,E_MI_VENC_FLOW_ID_CHECK);
    if (pUsrData != NULL)
        CamOsTsemDown((void *)((int)pUsrData + 0x3ac));
    p0 = &pstChnRes->semLock;
    CamOsTsemDown(p0);
    pCVar13 = pstChnRes->list_head_task_info.pNext;
    if (pstChnRes->bStart != 1)
    {
    LAB_60010e46:
        pCVar8 = (struct CamOsListHead_t *)0x3;
    LAB_60010e48:
        pCVar13[2].pPrev = pCVar8;
        goto LAB_600113b0;
    }
    if (*(s8 *)((int)pUsrData + 0x399) != 0)
    {
        DBG_WRN(1454, "pre reset\n");
        CamOsTsemUp(p0);
        if (pUsrData != NULL)
            CamOsTsemUp((void *)((int)pUsrData + 0x3ac));
        MI_VENC_CORE_PreResetCodec(*(MI_VENC_DEV *)((int)pUsrData + 4));
        if (pUsrData != NULL)
            CamOsTsemDown((void *)((int)pUsrData + 0x3ac));
        CamOsTsemDown(p0);
    }
    if (*(s8 *)((int)pUsrData + 0x39a) != 0)
    {
        MVar10 = pstChnRes->u32ChnId;
        uVar9 = *(u32 *)((int)pUsrData + 4);
        MI_VENC_INFO(1465, "ms[%lld] dev%u chn%u running\n", mi_sys_get_boot_time_in_ns() / 1000000, uVar9, pstChnRes->u32ChnId);
        goto LAB_60010ed8;
    }
    MVar1 = MI_VENC_CORE_IsMiTimeout(*(MI_VENC_DEV *)((int)pUsrData + 4));
    if ((MVar1 != 0) || (MVar1 = MI_VENC_CORE_IsJpegTimeout(*(MI_VENC_DEV *)((int)pUsrData + 4)), MVar1 != 0))
    {
        DBG_WRN(1471, "dev%u chn%u drop frame\n", *(u32 *)((int)pUsrData + 4), uVar2);
        goto LAB_60010e46;
    }
    MVar1 = MI_VENC_CORE_IsH26xDevice(*(mi_venc_DevId_e *)((int)pUsrData + 4));
    if (MVar1 == 0)
    {
        uVar9 = 200;
    }
    else
        uVar9 = 1000;
    MVar10 = MI_VENC_CORE_GetSmoothEncodeTime(pstChnRes);
    uVar11 = uVar9;
    if (MVar10 != 0)
    {
        MVar10 = MI_VENC_CORE_GetSmoothEncodeTime(pstChnRes);
        uVar11 = MVar10 << 1;
    }
    CamOsGetMonotonicTime(&stCheckTime);
    uVar17 = CamOsTimeDiff((CamOsTimespec_t *)(pCVar13 + 0x15),&stCheckTime,1);
    local_50 = (u32)u64MillsecAfterTaskEnqueued;
    uStack_4c = (u32)(u64MillsecAfterTaskEnqueued >> 0x20);
    *(u32 *)&local_58 = (u32)uVar17;
    *(u32 *)((char *)&local_58 + 4) = (u32)(uVar17 >> 0x20);
    bVar16 = *(u32 *)((char *)&local_58 + 4) <= uStack_4c;
    if (uStack_4c == *(u32 *)((char *)&local_58 + 4))
        bVar16 = (u32)local_58 <= local_50;
    local_58 = uVar17;
    if (!bVar16)
        local_58 = u64MillsecAfterTaskEnqueued;
    CamOsMemset(&pstChnRes->eInstanceStatus,0,4);
    MVar4 = ((MI_VENC_CORE_DevRes_t *)pUsrData)->pstHalDevCb->CheckInstanceStatus(pstChnRes->hInst,&pstChnRes->eInstanceStatus);
    if (MVar4 != E_MI_VENC_IMPL_TASK_IDLE)
    {
        DBG_ERR(1696, "dev%u chn%u CheckInstanceStatus err:0x%x\n", (*(u32 *)((int)pUsrData + 4)), uVar2, MVar4);
        goto LAB_60010e46;
    }
    switch (pstChnRes->eInstanceStatus)
    {
        case E_MI_VENC_IMPL_TASK_IDLE:
            goto LAB_60010ed8;
        case E_MI_VENC_IMPL_TASK_BUSY:
            if (*(s8 *)((int)pUsrData + 0x3de) != 0)
            {
                mVar12 = *(mi_venc_DevId_e *)((int)pUsrData + 4);
                MVar1 = MI_VENC_CORE_IsJpegDevice(mVar12);
                if ((MVar1 != 0) && (pCVar13[2].pPrev == (struct CamOsListHead_t *)0x6))
                {
                    MVar6 = MI_VENC_DRVCFG_MhalVencEncodeCancel(mVar12,pstChnRes->u32ChnId);
                    if (MVar6 == 0)
                        goto LAB_60010e46;
                    goto LAB_60010ed8;
                }
            }
            uVar15 = uVar9;
            if (uVar9 < uVar11)
                uVar15 = uVar11;
            if ((*(u32 *)((char *)&local_58 + 4) == 0 && (u32)local_58 < uVar15) || (v4 != NORMAL_FRAME_DATA))
            {
                uVar5 = ((u32)(pstChnRes->stFrcStat.stFrmRate.u32Den * 8000) / (u32)(pstChnRes->stFrcStat.stFrmRate.u32Num));
                if (uVar5 < uVar15)
                    uVar5 = uVar15;
                if ((*(u32 *)((char *)&local_58 + 4) == 0 && (u32)local_58 < uVar5) && (MVar1 = MI_VENC_DEBUG_NeedForceReset (*(MI_VENC_DEV *)((int)pUsrData + 4),pstChnRes->u32ChnId), MVar1 == 0 ))
                {
                    MVar4 = pstChnRes->eInstanceStatus;
                    uVar11 = *(u32 *)((int)pUsrData + 4);
                    uVar9 = uVar2;
                    MI_VENC_INFO(1631, "ms[%lld] dev%u chn%u wait process done MillsecAfterTaskEnqueued[%llu, %llu] status:%u\n", mi_sys_get_boot_time_in_ns() / 1000000, uVar11, uVar9, local_58, u64MillsecAfterTaskEnqueued, MVar4) ;
                    goto LAB_60010ed8;
                }
            }
            DBG_WRN(1574, "dev%u chn%u process data[%u] exceed timeout MillsecAfterTaskEnqueued[%llu, %llu, %u, %u] status:%u\n", (*(u32 *)((int)pUsrData + 4)), uVar2, v4, local_58, u64MillsecAfterTaskEnqueued, uVar9, uVar11, pstChnRes->eInstanceStatus);
            MI_VENC_DEBUG_UpdateForceResetFrameCount(*(MI_VENC_DEV *)((int)pUsrData + 4),pstChnRes->u32ChnId);
            *(u8 *)((int)pUsrData + 0x3aa) = 1;
            mVar12 = *(mi_venc_DevId_e *)((int)pUsrData + 4);
            MVar1 = MI_VENC_CORE_IsH26xDevice(mVar12);
            if (MVar1 == 0)
            {
            LAB_600111aa:
                if (g_stMiVencModParam.jpeg_timeout_reset != 0)
                {
                    MI_VENC_DRVCFG_MhalVencEncodeCancel(mVar12,pstChnRes->u32ChnId);
                    *(int *)((int)pUsrData + 0x3a4) = *(int *)((int)pUsrData + 0x3a4) + 1;
                    CamOsGetMonotonicTime((void *)((int)pUsrData + 0x370));
                }
            }
            else if ((g_stMiVencModParam.mi_timeout_reset != 0) && (MVar1 = MI_VENC_CORE_IsMiTimeout(mVar12), MVar1 == 0))
            {
                CamOsTsemUp(p0);
                if (pUsrData != NULL)
                    CamOsTsemUp((void *)((int)pUsrData + 0x3ac));
                MI_VENC_CORE_PreResetCodec(*(MI_VENC_DEV *)((int)pUsrData + 4));
                if (pUsrData != NULL)
                    CamOsTsemDown((void *)((int)pUsrData + 0x3ac));
                CamOsTsemDown(p0);
                *(u8 *)((int)pUsrData + 0x3a0) = 1;
                *(int *)((int)pUsrData + 0x3a4) = *(int *)((int)pUsrData + 0x3a4) + 1;
                CamOsGetMonotonicTime((void *)((int)pUsrData + 0x370));
                if (*(s8 *)((int)pUsrData + 0x39a) == 0)
                    goto LAB_600112b4;
            }
            goto LAB_60010ed8;
        case E_MI_VENC_IMPL_TASK_DONE:
            if (pCVar13[2].pPrev != (struct CamOsListHead_t *)0x4)
            {
                MI_VENC_DEBUG_UpdateForceResetFrameCount(*(MI_VENC_DEV *)((int)pUsrData + 4),pstChnRes->u32ChnId);
                MVar1 = MI_VENC_DEBUG_NeedForceReset(*(MI_VENC_DEV *)((int)pUsrData + 4),pstChnRes->u32ChnId);
                if (MVar1 == 0)
                {
                LAB_60011090:
                    pCVar13[2].pPrev = (struct CamOsListHead_t *)0x2;
                    mVar14 = E_MI_SYS_TASK_DONE;
                    goto LAB_60011096;
                }
                mVar12 = *(mi_venc_DevId_e *)((int)pUsrData + 4);
                MVar1 = MI_VENC_CORE_IsH26xDevice(mVar12);
                if (MVar1 != 0)
                {
                    if ((g_stMiVencModParam.mi_timeout_reset != 0) && (MVar1 = MI_VENC_CORE_IsMiTimeout(mVar12), MVar1 == 0))
                    {
                        CamOsTsemUp(p0);
                        if (pUsrData != NULL)
                            CamOsTsemUp((void *)((int)pUsrData + 0x3ac));
                        MI_VENC_CORE_PreResetCodec(*(MI_VENC_DEV *)((int)pUsrData + 4));
                        if (pUsrData != NULL)
                            CamOsTsemDown((void *)((int)pUsrData + 0x3ac));
                        CamOsTsemDown(p0);
                        *(u8 *)((int)pUsrData + 0x3a0) = 1;
                        *(int *)((int)pUsrData + 0x3a4) = *(int *)((int)pUsrData + 0x3a4) + 1;
                        CamOsGetMonotonicTime((void *)((int)pUsrData + 0x370));
                        if (*(s8 *)((int)pUsrData + 0x39a) == 0)
                            goto LAB_60011090;
                    }
                    goto LAB_60010ed8;
                }
                goto LAB_600111aa;
            }
            break;
        case E_MI_VENC_IMPL_TASK_HW_TIMEOUT:
            DBG_WRN(1641, "dev%u chn%u process data[%u] exceed timeout MillsecAfterTaskEnqueued[%llu, %llu, %u, %u]\n", (*(u32 *)((int)pUsrData + 4)), uVar2, v4, local_58, u64MillsecAfterTaskEnqueued, uVar9, uVar11);
            mVar12 = *(mi_venc_DevId_e *)((int)pUsrData + 4);
            MVar1 = MI_VENC_CORE_IsH26xDevice(mVar12);
            if (MVar1 == 0)
            {
                if (g_stMiVencModParam.jpeg_timeout_reset != 0)
                    MI_VENC_DRVCFG_MhalVencEncodeCancel(mVar12,pstChnRes->u32ChnId);
                goto LAB_60010ed8;
            }
            MI_VENC_DRVCFG_MhalHwTimeout(*(MHAL_VENC_DEV_HANDLE *)((int)pUsrData + 0x200),pstChnRes->hInst);
        LAB_600112b4:
            MVar1 = MI_VENC_DEBUG_IsProcfsEnableRecover(*(mi_venc_DevId_e *)((int)pUsrData + 4));
            if (MVar1 == 0)
            {
                DBG_WRN(1704, "dev%u chn%u wait process done MillsecAfterTaskEnqueued[%llu, %u]\n", (*(u32 *)((int)pUsrData + 4)), uVar2, local_58, local_50);
                goto LAB_60010ed8;
            }
            MI_VENC_DEBUG_DumpMhalRegWhenHang(*(mi_venc_DevId_e *)((int)pUsrData + 4));
            pCVar8 = (struct CamOsListHead_t *)0x5;
            goto LAB_60010e48;
        case E_MI_VENC_IMPL_TASK_DROP:
            MVar6 = MI_VENC_DRVCFG_MhalVencEncodeCancel(*(MI_VENC_DEV *)((int)pUsrData + 4),pstChnRes->u32ChnId);
            if (MVar6 != 0)
                goto LAB_60010ed8;
            pCVar13[2].pPrev = (struct CamOsListHead_t *)0x3;
            pstChnRes->bTaskTimeout = 1;
            break;
        default:
            MVar4 = pstChnRes->eInstanceStatus;
            DBG_ERR(1686, "dev%u chn%u CheckInstanceStatus[%u]\n", (*(u32 *)((int)pUsrData + 4)), uVar2, pstChnRes->eInstanceStatus);
            goto LAB_60010e46;
    }
LAB_600113b0:
    if (((*(s8 *)&pCVar13[0x17].pNext != 0) && (*(s8 *)((int)pUsrData + 0x3de) == 0)) && (MVar6 = g_mi_sys_internal_apis.mi_sys_RingPool_CancelUnFinishedTailRecord (pCVar13[0xe].pNext,(MI_SYS_RingPool_Record_t *)(pCVar13 + 3),0,0), MVar6 != 0))
    {
        DBG_ERR(1721, "dev%u chn%u CannelTailRecord ret=%d\n", (*(u32 *)((int)pUsrData + 4)), uVar2, MVar6);
    }
    MI_VENC_DEBUG_DelBufferFullRecord(*(MI_VENC_DEV *)((int)pUsrData + 4),uVar2);
    mVar14 = E_MI_SYS_TASK_DROP;
LAB_60011096:
    pstChnRes->eLastCheckInTaskStatus = mVar14;
    CamOsTsemUp(p0);
    if (pUsrData != NULL)
        CamOsTsemUp((void *)((int)pUsrData + 0x3ac));
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(*(MI_VENC_DEV *)((int)pUsrData + 4),uVar2,E_MI_VENC_FLOW_ID_CHECK);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(*(MI_VENC_DEV *)((int)pUsrData + 4),uVar2,E_MI_VENC_FLOW_ID_CHECK_TO_DEQUEUE);
    MVar10 = pstChnRes->u32ChnId;
    uVar2 = *(u32 *)((int)pUsrData + 4);
    MI_VENC_INFO(1737, "ms[%lld] dev%u chn%u eTaskStatus:%u\n", mi_sys_get_boot_time_in_ns() / 1000000, uVar2, pstChnRes->u32ChnId, mVar14);
    return mVar14;
LAB_60010ed8:
    mVar14 = E_MI_SYS_TASK_RUNING;
    mi_venc_RecSw(&pstChnRes->stFps1s,1,0);
    mi_venc_RecSw(&pstChnRes->stFps10s,1,0);
    mi_venc_RecSw(&pstChnRes->stFpsGop,1,0);
    goto LAB_60011096;
}

static MI_S32 _MI_VENC_PASS_AbortFrame(MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_S32  s32Ret   = MI_SUCCESS;
    MI_BOOL u8IsH26x = MI_VENC_CORE_IsH26xDevice(pstChnRes->pstDevRes->u32DevId);

    DBG_WRN(0x6e2, "dev%u chn%u discard, generate next GOP.SuperFrmMode:%u IFrmBitsThr:%u PFrmBitsThr:%u\n", pstChnRes->pstDevRes->u32DevId,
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
    s8 cVar1;
    MI_BOOL bVar2;
    struct CamOsListHead_t *pCVar3;
    struct CamOsListHead_t *pCVar4;
    MI_BOOL MVar5;
    u32 uVar6;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    u32 uVar8;
    int iVar9;
    struct CamOsListHead_t *pCVar10;
    MI_S32 MVar11;
    u32 uVar12;
    void *pvVar13;
    MI_U8 MVar14;
    MI_VENC_DRVCFG_HalDevCb_t *pMVar15;
    MI_U32 MVar16;
    u32 uVar18;
    MI_VENC_FrameLostMode_e MVar22;
    mi_venc_DevId_e mVar23;
    MI_SYS_RINGPOOL_HANDLE pvVar24;
    MI_VENC_CORE_DevRes_t *pstDevRes = pUsrData;
    MS_S32 (*p_Var26)(void *, MI_VENC_IMPL_ResetResult_e *);
    MI_VENC_CORE_TaskInfo_t *pstTaskInfo;
    mi_sys_TaskStatus_e mVar27;
    CamOsTsem_t *p0;
    MI_U32 *pMVar28;
    MI_U32 *pMVar29;
    MI_VENC_IMPL_Buffer_t stFrameBuffer;
    MI_VENC_IMPL_EncResult_t stEncResult;

    uVar6 = _MI_VENC_PASS_CheckInputTaskParam(pstMHALCMDQ,pstInputTask,pstDevRes,pstDevRes);
    if (uVar6 != 0)
    {
        DBG_ERR(1792, "Invalid InputParam 0x%x\n", uVar6);
        return E_MI_SYS_TASK_DROP;
    }
    uVar6 = (u32)pstInputTask->u16ChnId;
    pstChnRes = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId,uVar6);
    pMVar15 = pstDevRes->pstHalDevCb;
    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId,uVar6,E_MI_VENC_FLOW_ID_CHECK_TO_DEQUEUE);
    MI_VENC_DEBUG_AutoUpdateStatTimeIntvl(pstDevRes->u32DevId,uVar6,E_MI_VENC_FLOW_ID_DEQUEUE_TO_DEQUEUE);
    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId,uVar6,E_MI_VENC_FLOW_ID_DEQUEUE);
    if (pstDevRes != NULL)
        CamOsTsemDown(&pstDevRes->semLock);
    p0 = &pstChnRes->semLock;
    CamOsTsemDown(p0);
    uVar8 = 0;
    if (pstChnRes->bStart != 1)
    {
        MVar16 = pstDevRes->u32DevId;
        pstTaskInfo = NULL;
        MI_VENC_INFO(1810, "ms[%lld] dev%u chn%u stop\n", mi_sys_get_boot_time_in_ns() / 1000000, pstDevRes->u32DevId, uVar6);
        pstChnRes->u8ProcDropOutputPos = 1;
        goto LAB_60011594;
    }
    pstTaskInfo = (MI_VENC_CORE_TaskInfo_t *)pstChnRes->list_head_task_info.pNext;
    if ((((pstTaskInfo->eBufState == E_MI_VENC_BUFSTATE_RECOVER) || (MVar5 = MI_VENC_CORE_IsHwTimeout(pstDevRes->u32DevId), MVar5 != 0)) || (MVar5 = MI_VENC_CORE_IsMiTimeout(pstDevRes->u32DevId), MVar5 != 0)) || (MVar5 = MI_VENC_CORE_IsJpegTimeout(pstDevRes->u32DevId), MVar5 != 0))
    {
        uVar18 = (u32)pstDevRes->bDevHangHandshakeWithVdec;
        MVar16 = pstChnRes->u32ChnId;
        MI_VENC_INFO(1821, "ms[%lld] dev%u chn%u eBufState:%u bProcessTimeout:%u bWaitBigReset:%u bTaskTimeout:%u %u bWaitCmdqReset:%u\n", mi_sys_get_boot_time_in_ns() / 1000000, pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo->eBufState, (u32)pstDevRes->bProcessTimeout, (u32)pstDevRes->bWaitBigReset, (u32)pstChnRes->bTaskTimeout, (u32)pstDevRes->bDevHangHandshakeWithVdec, (u32)pstDevRes->bWaitCmdqReset);
        MI_VENC_DEBUG_PrintIsrInfo(pstDevRes->u32DevId,pstChnRes->u32ChnId);
        mVar23 = pstDevRes->u32DevId;
        MVar5 = MI_VENC_CORE_IsH26xDevice(mVar23);
        if (MVar5 == 0)
        {
            MVar5 = MI_VENC_CORE_IsJpegTimeout(mVar23);
            if (MVar5 == 0)
                goto LAB_6001174a;
            MVar14 = 4;
            if (pstTaskInfo == (MI_VENC_CORE_TaskInfo_t *)(pstDevRes->list_head_task_info_of_device.pPrev + -1))
                pstDevRes->bWaitCmdqReset = 0;
        }
        else
        {
            MVar5 = MI_VENC_CORE_IsMiTimeout(mVar23);
            if (MVar5 == 0)
                goto LAB_6001174a;
            MVar14 = 3;
        }
    }
    else
    {
    LAB_6001174a:
        pCVar10 = pstDevRes->list_head_task_info_of_device.pNext;
        bVar2 = 0;
        pCVar4 = pCVar10->pNext;
        while ( 1 )
        {
            pCVar3 = pCVar4;
            if (pCVar10 == &pstDevRes->list_head_task_info_of_device)
                break;
            if ((MI_VENC_CORE_TaskInfo_t *)(pCVar10 + -1) == pstTaskInfo)
            {
                bVar2 = 1;
            }
            else if (bVar2)
                CamOsGetMonotonicTime((CamOsTimespec_t *)(pCVar10 + 0x14));
            pCVar4 = pCVar3->pNext;
            pCVar10 = pCVar3;
        }
        CamOsMemset(&stEncResult,0,0xb0);
        uVar8 = MI_VENC_DRVCFG_MhalVencEncDone(pstDevRes->u32DevId,pstChnRes->u32ChnId,&stEncResult);
        pstChnRes->u32PicNumIntra = stEncResult.stFrameInfo.u32IntraCount;
        pstChnRes->u32PicNumMerge = stEncResult.stFrameInfo.u32MergeCount;
        pstChnRes->u32PicNumSkip = stEncResult.stFrameInfo.u32SkipCount;
        if (((pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING) && (pstChnRes->pstPrevChnRes == NULL)) && (stEncResult.stFrameInfo.u32DropCnt != 0))
        {
            pstChnRes->u32MhalDropCnt = stEncResult.stFrameInfo.u32DropCnt;
            pstChnRes->u8SclFrmIdx = stEncResult.stFrameInfo.u8SclFrmIdx;
            uVar18 = (u32)pstChnRes->u8SclFrmIdx;
            MVar16 = pstChnRes->u32MhalDropCnt;
            MI_VENC_INFO(1886, "ms[%lld] dev%u chn%u mhal return dropcnt: %u, scl working frmidx: %u\n", mi_sys_get_boot_time_in_ns() / 1000000, pstDevRes->u32DevId, uVar6, pstChnRes->u32MhalDropCnt, (u32)pstChnRes->u8SclFrmIdx);
        }
        MVar5 = MI_VENC_CORE_IsSuperFrame(pstDevRes->u32DevId,pstChnRes->u32ChnId,&stEncResult);
        if (MVar5 == 0)
        {
            MVar11 = MI_VENC_CORE_IsFrameLost(pstDevRes->u32DevId,pstChnRes->u32ChnId,&stEncResult);
            if (MVar11 == 0)
            {
                pstChnRes->stFLCtx.u8AbortCnt = 0;
            }
            else
            {
                MVar22 = pstChnRes->stFrameLost.eFrmLostMode;
                if (MVar22 == E_MI_VENC_FRMLOST_NORMAL)
                {
                    pstChnRes->bRequestIdr = 1;
                    MVar14 = '\t';
                    goto LAB_60011902;
                }
                if (MVar22 == E_MI_VENC_FRMLOST_PSKIP)
                    pstChnRes->bForceSkip = 1;
            }
            if (((uVar8 == 0) && (2 < pstTaskInfo->eBufState - E_MI_VENC_BUFSTATE_DROP)) && ((stEncResult.eStatus != E_MI_VENC_IMPL_Result_INPUT_RING_OVERFLOW && ((stEncResult.eStatus != E_MI_VENC_IMPL_Result_Requset_I && (MVar5 = MI_VENC_CORE_IsHwTimeout(pstDevRes->u32DevId), MVar5 == 0))))))
            {
                if (pstTaskInfo->bOutputYuv != 0)
                    pstChnRes->u32OutYuvCnt = pstChnRes->u32OutYuvCnt + 1;
                if (pstTaskInfo->bOutputEs == 0)
                {
                LAB_60011b2a:
                    mVar27 = E_MI_SYS_TASK_DONE;
                LAB_60011b2e:
                    pstChnRes->u32OutTotalCnt = pstChnRes->u32OutTotalCnt + 1;
                    if (((pstMHALCMDQ != NULL) || (MVar5 = MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId), MVar5 != 0)) && (pstDevRes->stExtraCaps.bGopSupport != 0))
                    {
                        MI_VENC_RGN_NotifyFrameDone(pstDevRes->u32DevId,uVar6,pstChnRes->bRgnNeedReset,pstInputTask);
                        pstChnRes->bRgnNeedReset = 0;
                    }
                    mVar23 = pstDevRes->u32DevId;
                    MVar5 = MI_VENC_CORE_IsH26xDevice(mVar23);
                    if (MVar5 != 0)
                        MI_VENC_RGN_FreeMemCmdq(mVar23,(u32)pstInputTask->u16ChnId);
                    if (((pstChnRes->htmpRingPoolHandle != (MI_SYS_RINGPOOL_HANDLE)0x0) && ((pstChnRes->hRingPoolHandle != pstTaskInfo->handle || (pstChnRes->b2PoolExistandSwitchedto2nd == 0)))) && (cVar1 = pstChnRes->ref_cnt + -1, pstChnRes->ref_cnt = cVar1, cVar1 < 0))
                    {
                        DBG_ERR(2081, "ref_cnt < 0\n");
                        pstChnRes->u32ExceptionFlag = pstChnRes->u32ExceptionFlag | 2;
                    }
                    if (((pstChnRes->u32MaxStrmCnt <= pstChnRes->u32OutFrameCnt + pstChnRes->u32OutDropCnt) && (pstChnRes->hRingPoolHandle != (MI_SYS_RINGPOOL_HANDLE)0x0)) && ((pstChnRes->htmpRingPoolHandle != (MI_SYS_RINGPOOL_HANDLE)0x0 && (pstChnRes->b2PoolExistandSwitchedto2nd == 0))))
                    {
                        CamOsTsemDown(&pstChnRes->stPollSemlock);
                        pvVar24 = pstChnRes->hRingPoolHandle;
                        pstChnRes->hRingPoolHandle = pstChnRes->htmpRingPoolHandle;
                        pstChnRes->htmpRingPoolHandle = pvVar24;
                        pstChnRes->b2PoolExistandSwitchedto2nd = 1;
                        pstChnRes->b2PoolSwitchto2nd = 1;
                        pstChnRes->u32MaxStrmCnt = pstChnRes->u32NextPoolMaxStrmCnt;
                        *(u32 *)&stFrameBuffer.u64phyAddress = (int)pstChnRes->stVencInternalBuf.stOutputEsRringBuf.u64phyAddress;
                        *(u32 *)((char *)&stFrameBuffer.u64phyAddress + 4) = *(u32 *) ((int)&pstChnRes->stVencInternalBuf.stOutputEsRringBuf.u64phyAddress + 4);
                        stFrameBuffer.pVirtualAddress = pstChnRes->stVencInternalBuf.stOutputEsRringBuf.pVirtualAddress;
                        stFrameBuffer.u32Size = pstChnRes->stVencInternalBuf.stOutputEsRringBuf.u32Size;
                        pMVar28 = &pstChnRes->stVencInternalBuf.stOutputEsRringBuf.u32Srtide;
                        stFrameBuffer.u32Srtide = *pMVar28;
                        *(u32 *)((char *)&stFrameBuffer + 20) = *(u32 *)((u8 *)&pstChnRes->stVencInternalBuf.stOutputEsRringBuf + 0x14);
                        uVar12 = *(u32 *) ((int)&pstChnRes->stVencInternalBuf.stTmpOutputEsRringBuf.u64phyAddress + 4) ;
                        pvVar13 = pstChnRes->stVencInternalBuf.stTmpOutputEsRringBuf.pVirtualAddress;
                        MVar16 = pstChnRes->stVencInternalBuf.stTmpOutputEsRringBuf.u32Size;
                        pMVar29 = &pstChnRes->stVencInternalBuf.stTmpOutputEsRringBuf.u32Srtide;
                        *(int *)&pstChnRes->stVencInternalBuf.stOutputEsRringBuf.u64phyAddress = (int)pstChnRes->stVencInternalBuf.stTmpOutputEsRringBuf.u64phyAddress;
                        *(u32 *) ((int)&pstChnRes->stVencInternalBuf.stOutputEsRringBuf.u64phyAddress + 4) = uVar12;
                        pstChnRes->stVencInternalBuf.stOutputEsRringBuf.pVirtualAddress = pvVar13;
                        pstChnRes->stVencInternalBuf.stOutputEsRringBuf.u32Size = MVar16;
                        uVar12 = *(u32 *)((u8 *)&pstChnRes->stVencInternalBuf.stTmpOutputEsRringBuf + 0x14) ;
                        *pMVar28 = *pMVar29;
                        *(u32 *)((u8 *)&pstChnRes->stVencInternalBuf.stOutputEsRringBuf + 0x14) = uVar12;
                        *(int *)&pstChnRes->stVencInternalBuf.stTmpOutputEsRringBuf.u64phyAddress = (int)stFrameBuffer.u64phyAddress;
                        *(u32 *) ((int)&pstChnRes->stVencInternalBuf.stTmpOutputEsRringBuf.u64phyAddress + 4) = *(u32 *)((char *)&stFrameBuffer.u64phyAddress + 4);
                        pstChnRes->stVencInternalBuf.stTmpOutputEsRringBuf.pVirtualAddress = stFrameBuffer.pVirtualAddress;
                        pstChnRes->stVencInternalBuf.stTmpOutputEsRringBuf.u32Size = stFrameBuffer.u32Size;
                        *pMVar29 = stFrameBuffer.u32Srtide;
                        *(u32 *)((u8 *)&pstChnRes->stVencInternalBuf.stTmpOutputEsRringBuf + 0x14) = *(u32 *)((char *)&stFrameBuffer + 20);
                        CamOsTsemUp(&pstChnRes->stPollSemlock);
                    }
                    CamOsAtomicDecReturn(&pstChnRes->stAtomTaskCnt);
                    CamOsAtomicDecReturn(&pstDevRes->stAtomTaskCnt);
                    CamOsTimerModify(&pstChnRes->monitor_timer,0x3c);
                    MI_VENC_CORE_EncodeTimeRecordEnd(pstChnRes);
                    MI_VENC_CORE_PutTaskInfo(pstDevRes->u32DevId,pstChnRes->u32ChnId,pstTaskInfo);
                    uVar8 = MI_VENC_CORE_SetCustomMap(pstDevRes->u32DevId,pstChnRes->u32ChnId);
                    if (uVar8 != 0)
                        DBG_ERR(2124, "dev%u chn%u SetCustomMap err:0x%x\n", pstDevRes->u32DevId, uVar6, uVar8);
                    pstChnRes->eLastDequeInTaskStatus = mVar27;
                    CamOsTsemUp(p0);
                    if (pstDevRes != NULL)
                        CamOsTsemUp(&pstDevRes->semLock);
                    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId,uVar6,E_MI_VENC_FLOW_ID_DEQUEUE);
                    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId,uVar6,E_MI_VENC_FLOW_ID_START_TO_FIRST_FRAME_OUT);
                    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId,uVar6,E_MI_VENC_FLOW_ID_PREPARE_TO_DEQUEUE);
                    MI_VENC_DEBUG_StartRecordStatTimeIntvl(pstDevRes->u32DevId,uVar6,E_MI_VENC_FLOW_ID_DEQUEUE_TO_PREPARE);
                    MI_VENC_DEBUG_EndRecordStatTimeIntvl(pstDevRes->u32DevId,uVar6,E_MI_VENC_FLOW_ID_ENQUEUE_TO_DEQUEUE);
                    MVar16 = pstChnRes->u32ChnId;
                    MI_VENC_INFO(2138, "ms[%lld] dev%u chn%u eTaskStatus:%u\n", mi_sys_get_boot_time_in_ns() / 1000000, pstDevRes->u32DevId, pstChnRes->u32ChnId, mVar27);
                    return mVar27;
                }
                if (pstChnRes->bRequestIdrInstant == 1)
                {
                    pstChnRes->bRequestIdrInstant = 0;
                    if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE)
                    {
                        pstChnRes->u8ProcRewindPos = 5;
                        goto LAB_60011a5e;
                    }
                    MVar14 = 6;
                }
                else
                {
                    MI_VENC_CORE_ProcessTaskDone(pstDevRes->u32DevId,uVar6,pstInputTask,&stEncResult);
                    MVar5 = MI_VENC_DEBUG_IsDropOutputTask(pstDevRes->u32DevId,pstChnRes->u32ChnId);
                    if (MVar5 != 1)
                    {
                        if (pstTaskInfo->bOutputEs != 0)
                            pstChnRes->u32OutFrameCnt = pstChnRes->u32OutFrameCnt + 1;
                        if (pstChnRes->u32OutFrameCnt == 1)
                            g_mi_sys_internal_apis.mi_sys_RecodeTimeStamp(0x802,"VENC_FirstFrameDone");
                        pstChnRes->u32CustMapDeCnt = pstChnRes->u32CustMapDeCnt + 1;
                        MI_VENC_DEBUG_DumpInputBufIfOutputRaised(pstDevRes->u32DevId,uVar6,&stEncResult);
                        pstChnRes->u32PrevSize = stEncResult.u32OutputBufUsed;
                        goto LAB_60011b2a;
                    }
                    MI_VENC_CORE_ReleaseRingPoolRecords(pstDevRes->u32DevId,uVar6);
                    MVar14 = '\n';
                }
            }
            else
            {
                MVar16 = pstDevRes->u32DevId;
                uVar18 = uVar8;
                MI_VENC_KMSG(1965, "ms[%lld] dev%u chn%u eBufState:%u eStatus:%d bProcessTimeout:%u bTaskTimeout:%u s32Ret:0x%x\n", mi_sys_get_boot_time_in_ns() / 1000000, pstDevRes->u32DevId, uVar6, pstTaskInfo->eBufState, stEncResult.eStatus, (u32)pstDevRes->bProcessTimeout, (u32)pstChnRes->bTaskTimeout, uVar8);
                MVar5 = MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId);
                if (MVar5 != 0)
                    pstChnRes->bRequestIdr = 1;
                if (stEncResult.eStatus == E_MI_VENC_IMPL_Result_INPUT_RING_OVERFLOW)
                    pstDevRes->bRingOverflowForSubStream = 1;
                MVar14 = 5;
            }
        }
        else
        {
            uVar8 = _MI_VENC_PASS_AbortFrame(pstChnRes);
            MVar5 = MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId);
            if ((MVar5 != 0) && (pstDevRes->bBspRingEnable != 0))
            {
                CamOsSpinLockIrqSave(&pstChnRes->spinlock_of_bsp_ring_list);
                uVar18 = CAM_OS_LIST_EMPTY(&pstTaskInfo->list_entry_record_of_bsp_ring);
                CamOsSpinUnlockIrqRestore(&pstChnRes->spinlock_of_bsp_ring_list);
                g_mi_sys_internal_apis.mi_sys_Ringpool_GetRecordTotalNum (pstTaskInfo->handle,(MI_S16)pstChnRes->u32ChnId,0, &pstChnRes->u32RingBufTotalCount);
                if ((pstChnRes->u32RingBufTotalCount == 0) && ((uVar18 & 0xff) != 0))
                {
                    CamOsMemset(&stFrameBuffer,0,0x18);
                    stFrameBuffer.u64phyAddress = stEncResult.phyOutputBuf;
                    stFrameBuffer.pVirtualAddress = (void *)(((int)stEncResult.phyOutputBuf - (int)pstTaskInfo->stOutputEsRringBuf.u64phyAddress) + (int)pstTaskInfo->stOutputEsRringBuf.pVirtualAddress);
                    stFrameBuffer.u32Size = stEncResult.u32OutputBufUsed - pstTaskInfo->u32HasEncodeSize;
                    uVar18 = MI_VENC_CORE_MhalReleaseFrame(pstDevRes->u32DevId,pstChnRes->u32ChnId,&stFrameBuffer);
                    uVar8 = 0;
                    if (uVar18 != 0)
                    {
                        uVar8 = MI_ERR_VENC_UNDEFINED;
                        DBG_ERR(1915, "dev%u chn%u ReleaseFrame 0x%llx 0x%x err:0x%x\n", pstDevRes->u32DevId, pstChnRes->u32ChnId, stFrameBuffer.u64phyAddress, stFrameBuffer.u32Size, uVar18);
                    }
                }
                else
                    MI_VENC_CORE_JpeRecordBspRingInfo(pstChnRes,pstTaskInfo,&stEncResult,NULL,0,1);
            }
            MVar5 = MI_VENC_CORE_IsJpegDevice(pstChnRes->pstDevRes->u32DevId);
            if ((((MVar5 != 0) && (pstChnRes->stSuperFrame.eSuperFrmMode == E_MI_VENC_SUPERFRM_REENCODE)) && ((int)(u32)pstChnRes->stFLCtx.u8AbortCnt < g_stMiVencModParam.discard_max_cnt)) && (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE))
            {
            LAB_60011a5e:
                if (((pstTaskInfo->bOutputEs != 0) && (pstDevRes->bBspRingEnable == 0)) && (uVar8 = g_mi_sys_internal_apis.mi_sys_RingPool_CancelUnFinishedTailRecord (pstTaskInfo->handle,&pstTaskInfo->stNextFreeSpace,0,0), uVar8 != 0))
                    DBG_ERR(2265, "dev%u chn%u CannelTailRecord err:0x%x\n", pstDevRes->u32DevId, uVar6, uVar8);
                mVar27 = E_MI_SYS_TASK_RETRY_LATER;
                pstChnRes->u32ReEncCnt = pstChnRes->u32ReEncCnt + 1;
                goto LAB_60011b2e;
            }
            MVar14 = '\b';
        }
    }
LAB_60011902:
    pstChnRes->u8ProcDropOutputPos = MVar14;
LAB_60011594:
    do
    {
        if (pstTaskInfo->bOutputEs == 0)
        {
            if (pstDevRes->bBspRingEnable != 0)
                goto LAB_60011d72;
        }
        else if (pstDevRes->bBspRingEnable == 0)
        {
            uVar8 = g_mi_sys_internal_apis.mi_sys_RingPool_CancelUnFinishedTailRecord (pstTaskInfo->handle,&pstTaskInfo->stNextFreeSpace,0,0);
            if (uVar8 != 0)
                DBG_ERR(2149, "dev%u chn%u CannelTailRecord err:0x%x\n", pstDevRes->u32DevId, uVar6, uVar8);
        }
        else
        {
        LAB_60011d72:
            MI_VENC_CORE_AppendContentTailRecord(pstDevRes->u32DevId,uVar6,pstTaskInfo,1);
            MI_VENC_CORE_SetPollState(pstDevRes->u32DevId,pstChnRes->u32ChnId);
            pstTaskInfo->u32HasEncodeSize = 0;
        }
        iVar9 = CamOsAtomicRead(&pstDevRes->stAtomTaskCnt);
        if (iVar9 == 1)
        {
            MVar5 = MI_VENC_CORE_IsHwTimeout(pstDevRes->u32DevId);
            if ((MVar5 == 0) && (MVar5 = MI_VENC_CORE_IsMiTimeout(pstDevRes->u32DevId), MVar5 == 0))
                goto LAB_60011d9a;
        }
        else
        {
            if (iVar9 < 1)
                goto LAB_60011da4;
        LAB_60011d9a:
            if (pstChnRes->bTaskTimeout != 1)
                goto LAB_60011da4;
        }
        MVar5 = MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId);
        if (MVar5 == 0)
            goto LAB_6001160a;
        *(u32 *)&stFrameBuffer.u64phyAddress = 0;
        if (pstDevRes->bDevHangHandshakeWithVdec != 0)
        {
            DBG_WRN(2180, "pre reset\n");
            CamOsTsemUp(p0);
            if (pstDevRes != NULL)
                CamOsTsemUp(&pstDevRes->semLock);
            uVar8 = MI_VENC_CORE_PreResetCodec(pstDevRes->u32DevId);
            if (pstDevRes->bWaitVCodecPreReset == 1)
                DBG_ERR(2187, "still need wait pre-reset\n");
            if (pstDevRes != NULL)
                CamOsTsemDown(&pstDevRes->semLock);
            CamOsTsemDown(p0);
        }
        if ((pstChnRes->bTaskTimeout == 0) && (MVar5 = MI_VENC_CORE_IsMiTimeout(pstDevRes->u32DevId), MVar5 != 0))
        {
            CamOsTsemUp(p0);
            MI_VENC_CORE_StreamOffAllChannel(pstDevRes->u32DevId);
            DBG_WRN(2198, "stream off channel done\n");
            CamOsTsemDown(p0);
        }
        if (pstDevRes->stExtraCaps.bGopSupport != 0)
            pstChnRes->bRgnNeedReset = 1;
        CamOsTsemUp(p0);
        if (pstDevRes != NULL)
            CamOsTsemUp(&pstDevRes->semLock);
        p_Var26 = pMVar15->DevReset;
        if (p_Var26 != NULL)
            uVar8 = (*p_Var26)(pstDevRes->hHalDev,(MI_VENC_IMPL_ResetResult_e *)&stFrameBuffer);
        if (pstDevRes != NULL)
            CamOsTsemDown(&pstDevRes->semLock);
        CamOsTsemDown(p0);
        if (uVar8 == 0)
            break;
        DBG_ERR(2217, "unable to reset HW, error code:0x%x, try again\n", uVar8);
        CamOsMsSleepInterruptible(500);
        pstChnRes->u8ProcDropOutputPos = '\v';
    } while ( 1 );
    if ((pstChnRes->bTaskTimeout == 0) && (MVar5 = MI_VENC_CORE_IsMiTimeout(pstDevRes->u32DevId), MVar5 != 0))
    {
        if ((int)stFrameBuffer.u64phyAddress == 1)
        {
            CamOsTsemUp(p0);
            MI_VENC_CORE_StreamOnAllChannel(pstDevRes->u32DevId);
            pstDevRes->bWaitBigReset = 0;
            CamOsConditionWakeUpAll(&pstDevRes->MiTimeoutWaitqueue);
            DBG_WRN(2231, "stream on channel done\n");
            CamOsTsemDown(p0);
        }
        else if ((int)stFrameBuffer.u64phyAddress == 2)
        {
            iVar9 = 2;
            DBG_WRN(2236, "reset wait cb\n");
        }
        else
        {
            iVar9 = 1;
            DBG_ERR(2240, "vcodec reset failed!!!\n");
        }
    }
    else
        CamOsConditionWakeUpAll(&pstDevRes->MiTimeoutWaitqueue);
LAB_6001160a:
    pstDevRes->bProcessTimeout = 0;
    pstChnRes->bTaskTimeout = 0;
    MVar16 = pstDevRes->u32DevId;
    uVar8 = uVar6;
    MI_VENC_KMSG(2250, "ms[%lld] dev%u chn%u reset done\n", mi_sys_get_boot_time_in_ns() / 1000000, pstDevRes->u32DevId, uVar6);
    pstDevRes->bHasReset = 1;
LAB_60011da4:
    mVar27 = E_MI_SYS_TASK_DROP;
    pstChnRes->u32OutDropCnt = pstChnRes->u32OutDropCnt + 1;
    goto LAB_60011b2e;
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
        DBG_ERR(2286, "Invalid InputParam 0x%x\n", s32Ret);
        return E_MI_SYS_TASK_DROP;
    }
    u32ChnId  = pstOutputTask->u16ChnId;
    pstChnRes = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId, u32ChnId);
    MI_VENC_INFO(2294, "ms[%lld] dev%u chn%u eTaskStatus:%u bWaitVCodecPreReset:%u\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, pstChnRes->u32ChnId,
                 pstChnRes->eLastCheckInTaskStatus, pstDevRes->bWaitVCodecPreReset);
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
        DBG_ERR(2312, "Invalid InputParam 0x%x\n", s32Ret);
        return E_MI_SYS_TASK_DROP;
    }
    u32ChnId  = pstOutputTask->u16ChnId;
    pstChnRes = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId, u32ChnId);
    MI_VENC_INFO(2319, "ms[%lld] dev%u chn%u eTaskStatus:%u bWaitVCodecPreReset:%u\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, pstChnRes->u32ChnId,
                 pstChnRes->eLastDequeInTaskStatus, pstDevRes->bWaitVCodecPreReset);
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
        DBG_ERR(2373, "chn%u invalid\n", pstChnCurInputPort->u16ChnId);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstChnRes = MI_VENC_CORE_GetChnResHandle(pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId);
    if (!pstChnRes || !pstChnRes->bCreate)
    {
        DBG_WRN(2378, "dev%u chn%u is not created\n", pstChnCurInputPort->u8DevId, pstChnCurInputPort->u16ChnId);
        return MI_ERR_VENC_UNEXIST;
    }
    CamOsTsemDown(&pstChnRes->semLock);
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
    CamOsTsemUp(&pstChnRes->semLock);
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

MI_S32 MI_VENC_PASS_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    short sVar1;
    short sVar2;
    u8 bVar4;
    short sVar5;
    MI_U8 MVar6;
    u8 uVar7;
    MI_U16 MVar8;
    MI_U8 MVar9;
    MI_U8 MVar10;
    u16 uVar11;
    MI_BOOL MVar12;
    MI_VENC_CORE_ChnRes_t *pMVar14;
    int iVar15;
    MS_S32 MVar16;
    MI_VENC_CORE_ChnRes_t *pMVar17;
    mi_venc_DevId_e eDevId;
    u32 uVar19;
    struct MI_VENC_CORE_DevRes_s *pMVar21;
    MI_SYS_BindType_e eBindType;
    CamOsTsem_t *p0;
    MI_VENC_DRVCFG_HalDevCb_t *pMVar22;
    u32 uVar23;
    MI_VENC_IMPL_FrameCfg_t stFrameCfg;

    if (0x3f < pstChnCurInputPort->u16ChnId)
    {
        DBG_ERR(2470, "chn%u invalid\n", (u32)pstChnCurInputPort->u16ChnId);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pMVar14 = MI_VENC_CORE_GetChnResHandle((u32)pstChnCurInputPort->u8DevId,(u32)pstChnCurInputPort->u16ChnId);
    if ((pMVar14 == NULL) || (pMVar14->bCreate == 0))
    {
        DBG_WRN(2475, "dev%u chn%u is not created\n", (u32)pstChnCurInputPort->u8DevId, (u32)pstChnCurInputPort->u16ChnId);
        return MI_ERR_VENC_UNEXIST;
    }
    pMVar21 = pMVar14->pstDevRes;
    pMVar22 = pMVar21->pstHalDevCb;
    if (pMVar22 == NULL)
    {
        DBG_ERR(2480, "%s null ptr\n", "pstHalDevCb");
        return MI_ERR_VENC_NULL_PTR;
    }
    p0 = &pMVar14->semLock;
    CamOsTsemDown(p0);
    eBindType = (MI_SYS_BindType_e)pstBindSetting->u16BindMode;
    iVar15 = CamOsAtomicRead(&pMVar14->pstDevRes->stAtomNumRealtimeBind);
    if (iVar15 == 0)
    {
        if (eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            pMVar14->pstDevRes->u32RealtimeBindDevId = (u32)pstChnPeerOutputPort->u8DevId;
            pMVar14->pstDevRes->u32RealtimeBindPortId = (u32)pstChnPeerOutputPort->u8PortId;
        LAB_600123aa:
            CamOsAtomicIncReturn(&pMVar14->pstDevRes->stAtomNumRealtimeBind);
        }
    }
    else if ((0 < iVar15) && (eBindType == E_MI_SYS_BIND_TYPE_REALTIME))
        goto LAB_600123aa;
    if (pMVar14->stSuperFrame.eSuperFrmMode == E_MI_VENC_SUPERFRM_REENCODE)
    {
        if (eBindType != E_MI_SYS_BIND_TYPE_FRAME_BASE)
        {
            CamOsMemset(&stFrameCfg,0,8);
            MVar16 = 0;
            if (pMVar22->SetFrameConfig != NULL)
                MVar16 = (*pMVar22->SetFrameConfig)(pMVar14->hInst,&stFrameCfg);
            CamOsMemset(&pMVar14->stSuperFrame,0,0x10);
            DBG_WRN(2529, "don\'t support super frame re-encode in hw ring mdoe\n");
            goto LAB_60012418;
        }
        MVar16 = 0;
    LAB_6001274c:
        if (pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_VENC)
        {
            pMVar17 = MI_VENC_CORE_GetChnResHandle((u32)pstChnPeerOutputPort->u8DevId,(u32)pstChnPeerOutputPort->u16ChnId) ;
            if ((pMVar17 == NULL) || (pMVar17->bCreate == 0))
            {
                bVar4 = pstChnPeerOutputPort->u8DevId;
                DBG_ERR(2642, "dev%u chn%u has not created\n", (u32)pstChnPeerOutputPort->u8DevId, (u32)pstChnPeerOutputPort->u16ChnId);
                goto LAB_6001245a;
            }
            CamOsTsemUp(p0);
            CamOsTsemDown(&pMVar17->semLock);
            CamOsTsemDown(p0);
            pMVar14->pstPrevChnRes = pMVar17;
            pMVar17->pstNextChnRes = pMVar14;
            if (pMVar22->SetBindNextInst != NULL)
                (*pMVar22->SetBindNextInst)(pMVar17->hInst,1,pMVar14->hInst);
            CamOsTsemUp(&pMVar17->semLock);
        }
        MVar12 = MI_VENC_CORE_IsJpegDevice(pMVar21->u32DevId);
        if ((((MVar12 != 0) && (eBindType != E_MI_SYS_BIND_TYPE_FRAME_BASE)) && (pMVar14->stChnAttr.stVeAttr.stAttrJpeg.bByFrame == 0)) && (pMVar14->stChnAttr.stVeAttr.stAttrH264e.u32BFrameNum != 0))
        {
            pMVar14->stChnAttr.stVeAttr.stAttrJpeg.bByFrame = 1;
            pMVar14->stCtx.bByFrame = 1;
            if (pMVar14->bStart != 0)
                pMVar14->u32SetParam = pMVar14->u32SetParam | 9;
            DBG_WRN(2674, "dev%u chn%u not support multi slice in realtime/ring mode\n", pMVar21->u32DevId, pMVar14->u32ChnId);
        }
        MI_VENC_CORE_SetInputPortBufExtConf(pMVar14->pstDevRes->u32DevId,pMVar14->u32ChnId,eBindType);
        if (((eBindType == E_MI_SYS_BIND_TYPE_REALTIME) || (eBindType == E_MI_SYS_BIND_TYPE_HW_RING)) && (pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_SCL))
            MI_VENC_CORE_SetInputPortSideBindMsg(pMVar14->pstDevRes->u32DevId,pMVar14->u32ChnId,eBindType) ;
        pMVar14->bBind = 1;
        pMVar14->eBindType = eBindType;
        pMVar14->u32BindFrameCnt = 0;
        CamOsTsemUp(p0);
    }
    else
    {
        MVar16 = 0;
    LAB_60012418:
        if (eBindType != E_MI_SYS_BIND_TYPE_HW_RING)
            goto LAB_6001274c;
        eDevId = (mi_venc_DevId_e)pstChnPeerOutputPort->u8DevId;
        MVar12 = MI_VENC_CORE_IsJpegDevice(eDevId);
        if (MVar12 == 0)
        {
            bVar4 = pstChnCurInputPort->u8DevId;
            MVar12 = MI_VENC_CORE_IsJpegDevice((u32)bVar4);
            if (MVar12 != 0)
                goto LAB_60012436;
            if (pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_SCL)
            {
                iVar15 = CamOsAtomicRead(&pMVar14->pstDevRes->stAtomRingMode);
                if ((iVar15 < 1) || ((((pstChnPeerOutputPort->eModId == pMVar21->stChnPeerOutputPort.eModId && (pstChnPeerOutputPort->u8DevId == pMVar21->stChnPeerOutputPort.u8DevId)) && (*(u8 *)((char *)&sVar1 + 0) = pstChnPeerOutputPort->u8PassId, *(u8 *)((char *)&sVar1 + 1) = pstChnPeerOutputPort->u8PortId, *(u8 *)((char *)&sVar5 + 0) = pMVar21->stChnPeerOutputPort.u8PassId, *(u8 *)((char *)&sVar5 + 1) = pMVar21->stChnPeerOutputPort.u8PortId, sVar1 == sVar5)) && (uVar23 = 1 << (pstChnPeerOutputPort->u16ChnId & 0xff), ((int)uVar23 >> 0x1f & *(u32 *)((int)&pMVar21->u64SclRingChnBitmap + 4)) == 0 && (uVar23 & (u32)pMVar21->u64SclRingChnBitmap) == 0))))
                {
                    if (pMVar22->SetInputMode != NULL)
                        (*pMVar22->SetInputMode)(pMVar14->hInst,E_MI_VENC_IMPL_INPUT_RING);
                    pMVar14->u8SclChnId = (MI_U8)pstChnPeerOutputPort->u16ChnId;
                    MVar6 = pstChnPeerOutputPort->u8DevId;
                    uVar7 = *((u8 *)pstChnPeerOutputPort + 0x5);
                    MVar8 = pstChnPeerOutputPort->u16ChnId;
                    MVar9 = pstChnPeerOutputPort->u8PassId;
                    MVar10 = pstChnPeerOutputPort->u8PortId;
                    uVar11 = *(u16 *)((u8 *)pstChnPeerOutputPort + 0xa);
                    pMVar21->stChnPeerOutputPort.eModId = pstChnPeerOutputPort->eModId;
                    pMVar21->stChnPeerOutputPort.u8DevId = MVar6;
                    *((u8 *)&(pMVar21->stChnPeerOutputPort) + 0x5) = uVar7;
                    pMVar21->stChnPeerOutputPort.u16ChnId = MVar8;
                    pMVar21->stChnPeerOutputPort.u8PassId = MVar9;
                    pMVar21->stChnPeerOutputPort.u8PortId = MVar10;
                    *(u16 *)((u8 *)&(pMVar21->stChnPeerOutputPort) + 0xa) = uVar11;
                    CamOsAtomicIncReturn(&pMVar14->pstDevRes->stAtomRingMode);
                    uVar19 = 1 << (pstChnPeerOutputPort->u16ChnId & 0xff);
                    uVar23 = *(u32 *)((int)&pMVar21->u64SclRingChnBitmap + 4);
                    *(u32 *)&pMVar21->u64SclRingChnBitmap = uVar19 | (u32)pMVar21->u64SclRingChnBitmap;
                    *(u32 *)((int)&pMVar21->u64SclRingChnBitmap + 4) = uVar23 | (int)uVar19 >> 0x1f;
                LAB_600125a6:
                    if ((-1 < (int)(pMVar14->u32SetParam << 0x1a)) && (pMVar14->stCrop.bEnable == 0))
                        goto LAB_6001274c;
                    DBG_ERR(2630, "dev%u chn%u don\'t support crop in bindtype:%u\n", (u32)pstChnCurInputPort->u8DevId, (u32)pstChnCurInputPort->u16ChnId, 0x10);
                }
                else
                    DBG_ERR(2557, "need to hw ring with same device, cur:mod%u dev%u chn%u pass%u port%u prev:mod%u dev%u chn%u pass%u port%u  SclRingChnBitmap:%llx\n", pstChnPeerOutputPort->eModId, (u32)pstChnPeerOutputPort->u8DevId, (u32)pstChnPeerOutputPort->u16ChnId, (u32)pstChnPeerOutputPort->u8PassId, (u32)pstChnPeerOutputPort->u8PortId, pMVar21->stChnPeerOutputPort.eModId, (u32)pMVar21->stChnPeerOutputPort.u8DevId, (u32)pMVar21->stChnPeerOutputPort.u16ChnId, (u32)pMVar21->stChnPeerOutputPort.u8PassId, (u32)pMVar21->stChnPeerOutputPort.u8PortId, pMVar21->u64SclRingChnBitmap);
                goto LAB_6001245a;
            }
            if (pstChnPeerOutputPort->eModId != E_MI_MODULE_ID_VENC)
            {
                DBG_ERR(2623, "don\'t support hw ring with mod%u\n", pstChnPeerOutputPort->eModId);
                goto LAB_6001245a;
            }
            if (((eDevId != bVar4) || ((u32)pstChnCurInputPort->u16ChnId == (u32)pstChnPeerOutputPort->u16ChnId)) || (*(u8 *)((char *)&sVar2 + 0) = pstChnPeerOutputPort->u8PassId, *(u8 *)((char *)&sVar2 + 1) = pstChnPeerOutputPort->u8PortId , sVar2 != 0))
            {
                DBG_ERR(2587, "multiple venc chn bind with hw ring wrong, pstChnPeerOutputPort:dev%u chn%u pass%u port%u InputPort:dev%u chn%u\n", (u32)pstChnPeerOutputPort->u8DevId, (u32)pstChnPeerOutputPort->u16ChnId, (u32)pstChnPeerOutputPort->u8PassId, (u32)pstChnPeerOutputPort->u8PortId, (u32)pstChnCurInputPort->u8DevId, (u32)pstChnCurInputPort->u16ChnId);
                goto LAB_6001245a;
            }
            pMVar17 = MI_VENC_CORE_GetChnResHandle(eDevId,(u32)pstChnPeerOutputPort->u16ChnId);
            if ((pMVar17 == NULL) || (pMVar17->bCreate == 0))
            {
                bVar4 = pstChnPeerOutputPort->u8DevId;
                DBG_ERR(2600, "dev%u chn%u has not created\n", (u32)pstChnPeerOutputPort->u8DevId, (u32)pstChnPeerOutputPort->u16ChnId);
                goto LAB_6001245a;
            }
            if (pMVar17->bOutPortEn == 0)
            {
                if ((*pMVar14->stCtx.pu32W <= *pMVar17->stCtx.pu32W) && (*pMVar14->stCtx.pu32H <= *pMVar17->stCtx.pu32H))
                    goto LAB_600125a6;
                DBG_ERR(2615, "dev%u prev chn%u %ux%u is lower than next chn%u %ux%u\n", pMVar21->u32DevId, pMVar17->u32ChnId, *pMVar17->stCtx.pu32W, *pMVar17->stCtx.pu32H, pMVar14->u32ChnId, *pMVar14->stCtx.pu32W, *pMVar14->stCtx.pu32H);
                goto LAB_6001245a;
            }
            bVar4 = pstChnPeerOutputPort->u8DevId;
            DBG_ERR(2607, "dev%u chn%u already set user output\n", (u32)pstChnPeerOutputPort->u8DevId, (u32)pstChnPeerOutputPort->u16ChnId);
            goto LAB_6001245a;
        }
    LAB_60012436:
        DBG_ERR(2543, "jpeg device don\'t support ring bind\n");
    LAB_6001245a:
        MVar16 = 0x1f;
        CamOsTsemUp(p0);
    }
    return MVar16;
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

MI_S32 MI_VENC_PASS_OnUnBindInputPortPost(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    MI_VENC_CORE_ChnRes_t *pMVar2;
    MI_VENC_CORE_ChnRes_t *pMVar3;
    u32 uVar4;
    CamOsTsem_t *p0;
    struct MI_VENC_CORE_DevRes_s *pMVar5;
    MI_VENC_DRVCFG_HalDevCb_t *pMVar6;
    u32 uVar7;

    if (0x3f < pstChnCurInputPort->u16ChnId)
    {
        DBG_ERR(2741, "chn%u invalid\n", (u32)pstChnCurInputPort->u16ChnId);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pMVar2 = MI_VENC_CORE_GetChnResHandle((u32)pstChnCurInputPort->u8DevId,(u32)pstChnCurInputPort->u16ChnId);
    if ((pMVar2 == NULL) || (pMVar2->bCreate == 0))
    {
        DBG_WRN(2746, "dev%u chn%u is not created\n", (u32)pstChnCurInputPort->u8DevId, (u32)pstChnCurInputPort->u16ChnId);
        return 0;
    }
    pMVar5 = pMVar2->pstDevRes;
    pMVar6 = pMVar5->pstHalDevCb;
    if (pMVar6 == NULL)
    {
        DBG_ERR(2751, "%s null ptr\n", "pstHalDevCb");
        return MI_ERR_VENC_NULL_PTR;
    }
    p0 = &pMVar2->semLock;
    CamOsTsemDown(p0);
    if (pMVar2->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        CamOsAtomicDecReturn(&pMVar2->pstDevRes->stAtomNumRealtimeBind);
    }
    else if ((pMVar2->eBindType == E_MI_SYS_BIND_TYPE_HW_RING) && (pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_SCL))
    {
        if (pMVar6->SetInputMode != NULL)
            (*pMVar6->SetInputMode)(pMVar2->hInst,E_MI_VENC_IMPL_INPUT_NORMAL);
        CamOsAtomicDecReturn(&pMVar5->stAtomRingMode);
        uVar7 = ~(1 << (pstChnPeerOutputPort->u16ChnId & 0xff));
        uVar4 = uVar7 & (u32)pMVar5->u64SclRingChnBitmap;
        uVar7 = (int)uVar7 >> 0x1f & *(u32 *)((int)&pMVar5->u64SclRingChnBitmap + 4);
        *(u32 *)&pMVar5->u64SclRingChnBitmap = uVar4;
        *(u32 *)((int)&pMVar5->u64SclRingChnBitmap + 4) = uVar7;
        if (uVar7 == 0 && uVar4 == 0)
        {
            CamOsMemset(&pMVar5->stChnPeerOutputPort,0,0xc);
            if (pMVar6->SetHskMode != NULL)
                (*pMVar6->SetHskMode)((MS_U32)pstChnCurInputPort->u8DevId,0);
        }
    }
    if (pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_VENC)
    {
        pMVar3 = MI_VENC_CORE_GetChnResHandle((u32)pstChnPeerOutputPort->u8DevId,(u32)pstChnPeerOutputPort->u16ChnId);
        if ((pMVar3 == NULL) || (pMVar3->bCreate == 0))
        {
            DBG_ERR(2789, "dev%u chn%u has not created\n", (u32)pstChnPeerOutputPort->u8DevId, (u32)pstChnPeerOutputPort->u16ChnId);
            goto LAB_600129ac;
        }
        CamOsTsemUp(p0);
        CamOsTsemDown(&pMVar3->semLock);
        CamOsTsemDown(p0);
        pMVar2->pstPrevChnRes = NULL;
        pMVar3->pstNextChnRes = NULL;
        if (pMVar6->SetBindNextInst != NULL)
            (*pMVar6->SetBindNextInst)(pMVar3->hInst,0,pMVar2->hInst);
        CamOsTsemUp(&pMVar3->semLock);
    }
    pMVar2->bBind = 0;
    pMVar2->eBindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
LAB_600129ac:
    CamOsTsemUp(p0);
    return 0;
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
    MI_BOOL MVar1;
    MI_VENC_CORE_ChnRes_t *pMVar2;
    u32 uVar4;
    u32 uVar5;
    MI_VENC_DRVCFG_HalDevCb_t *pMVar6;
    u32 uVar7;
    u32 uVar8;
    MS_S32 (*p_Var9)(void *, MI_U32);

    if (0x3f < pstChnCurInputPort->u16ChnId)
        return 0x1f;
    pMVar2 = MI_VENC_CORE_GetChnResHandle((u32)pstChnCurInputPort->u8DevId,(u32)pstChnCurInputPort->u16ChnId);
    if ((pMVar2 == NULL) || (pMVar2->bCreate == 0))
    {
        DBG_WRN(2894, "dev%u chn%u is not created\n", (u32)pstChnCurInputPort->u8DevId, (u32)pstChnCurInputPort->u16ChnId);
        return 0;
    }
    pMVar6 = pMVar2->pstDevRes->pstHalDevCb;
    if (pMVar6 == NULL)
    {
        DBG_ERR(2898, "%s null ptr\n", "pstHalDevCb");
        return MI_ERR_VENC_NULL_PTR;
    }
    CamOsTsemDown(&pMVar2->semLock);
    uVar7 = pstFRC->u32Num;
    uVar5 = pstFRC->u32Den;
    uVar4 = ((u32)(uVar7) / (u32)(uVar5));
    uVar8 = (u32)pstChnCurInputPort->u8PortId;
    MI_VENC_INFO(2901, "ms[%lld] InputPort(%d %d %d %d %d) frc:(num:%d den:%d div:%d)\n", mi_sys_get_boot_time_in_ns() / 1000000, pstChnCurInputPort->eModId, (u32)pstChnCurInputPort->u8DevId, (u32)pstChnCurInputPort->u16ChnId, (u32)pstChnCurInputPort->u8PassId, (u32)pstChnCurInputPort->u8PortId, pstFRC->u32Num, pstFRC->u32Den, uVar4);
    MVar1 = MI_VENC_DEBUG_IsFrcChangedDumpMode((u32)pstChnCurInputPort->u8DevId,(u32)pstChnCurInputPort->u16ChnId);
    if (MVar1 == 0)
    {
        uVar4 = pstFRC->u32Den;
        if ((uVar4 != 0) && (uVar5 = pstFRC->u32Num, uVar5 != 0))
        {
            uVar7 = ((u32)(uVar5 + (uVar4 >> 1)) / (u32)(uVar4));
            uVar8 = pMVar2->stCtx.u32SrcFrmRateDen;
            uVar8 = ((u32)(pMVar2->stCtx.u32SrcFrmRateNum + (uVar8 >> 1)) / (u32)(uVar8));
            if ((1 < uVar7) || (1 < uVar8))
            {
                uVar4 = ((u32)(uVar5) / (u32)(uVar4));
                uVar5 = ((u32)(pMVar2->stFrcStat.stFrmRate.u32Num) / (u32)(pMVar2->stFrcStat.stFrmRate.u32Den));
                if (uVar4 == uVar5)
                {
                    uVar4 = pMVar2->stFrcStat.u32ContinuousCnt + 1;
                }
                else
                    uVar4 = 0;
                pMVar2->stFrcStat.u32ContinuousCnt = uVar4;
                pMVar2->stFrcStat.stFrmRate.u32Num = pstFRC->u32Num;
                pMVar2->stFrcStat.stFrmRate.u32Den = pstFRC->u32Den;
                if (((uVar7 << 1 <= uVar8) || (uVar8 << 1 <= uVar7)) || ((uVar7 != uVar8 && (4 < uVar4))))
                {
                    MI_VENC_INFO(2938, "ms[%lld] dev%u chn%u auto change fps from (%d/%d) to (%d/%d)\n", mi_sys_get_boot_time_in_ns() / 1000000, pMVar2->pstDevRes->u32DevId, pMVar2->u32ChnId, pMVar2->stCtx.u32SrcFrmRateNum, pMVar2->stCtx.u32SrcFrmRateDen, pstFRC->u32Num, pstFRC->u32Den);
                    MVar1 = MI_VENC_CORE_IsH26xDevice(pMVar2->pstDevRes->u32DevId);
                    if ((MVar1 != 0) && (p_Var9 = pMVar6->SetRealTimeFps, p_Var9 != NULL))
                        (*p_Var9)(pMVar2->hInst,uVar7);
                }
                goto LAB_60012bb0;
            }
        }
        pMVar2->stFrcStat.u32ContinuousCnt = 0;
    }
LAB_60012bb0:
    CamOsTsemUp(&pMVar2->semLock);
    return 0;
}

MI_U32 MI_VENC_PASS_OnPmSuspendNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    MI_U32 MVar2;
    int iVar3;
    u32 v3;
    short sVar4;
    MI_VENC_CORE_DevRes_t *pstDevRes_0 = pUsrData;

    if (pstDevRes_0 == NULL)
    {
        DBG_ERR(2963, "%s null ptr\n", "pstDevRes");
        MVar2 = MI_ERR_VENC_NULL_PTR;
    }
    else
    {
        sVar4 = 0x65;
        while (iVar3 = CamOsAtomicRead(&pstDevRes_0->stAtomTaskCnt), 0 < iVar3)
        {
            sVar4 = sVar4 + -1;
            if (sVar4 == 0)
            {
                v3 = CamOsAtomicRead(&pstDevRes_0->stAtomTaskCnt);
                DBG_ERR(2973, "dev%u suspend notify timeout with %u task\n", pstDevRes_0->u32DevId, v3);
                return 9;
            }
            CamOsMsSleep(10);
        }
        MVar2 = 0;
    }
    return MVar2;
}

MI_U32 MI_VENC_PASS_OnPmResumeNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 MI_VENC_PASS_OnSuspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    MI_BOOL MVar1;
    int iVar3;
    MS_S32 MVar4;
    MI_VENC_CORE_ChnRes_t *pMVar6;
    u32 v3;
    u32 uVar7;
    void *p0;

    if (pUsrData == NULL)
    {
        DBG_ERR(3004, "%s null ptr\n", "pstDevRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (*(s8 *)((int)pUsrData + 2) == 0)
    {
        DBG_WRN(3007, "dev%u is destroyed\n", *(u32 *)((int)pUsrData + 4));
        return 0;
    }
    iVar3 = CamOsAtomicRead((void *)((int)pUsrData + 0x364));
    if (0 < iVar3)
    {
        DBG_ERR(3014, "dev%u suspend with %d task\n", *(u32 *)((int)pUsrData + 4), iVar3);
        return 9;
    }
    p0 = (void *)((int)pUsrData + 0x3ac);
    CamOsTsemDown(p0);
    if (*(s8 *)((int)pUsrData + 0x3df) != 0)
    {
        v3 = *(u32 *)((int)pUsrData + 4);
        MI_VENC_INFO(3022, "ms[%lld] dev:%u already suspend\n", mi_sys_get_boot_time_in_ns() / 1000000, v3);
        CamOsTsemUp(p0);
        return 0;
    }
    MVar4 = ((MI_VENC_CORE_DevRes_t *)pUsrData)->pstHalDevCb->Suspend(((MI_VENC_CORE_DevRes_t *)pUsrData)->hHalDev) ;
    if (MVar4 == 0)
    {
        MVar4 = MI_VENC_RGN_OnSuspend(*(MI_VENC_DEV *)((int)pUsrData + 4));
        if (MVar4 == 0)
        {
            MVar1 = MI_VENC_CORE_IsH26xDevice(*(mi_venc_DevId_e *)((int)pUsrData + 4));
            if (MVar1 != 0)
            {
                iVar3 = 0;
                do
                {
                    pMVar6 = MI_VENC_CORE_GetChnResHandle(*(MI_VENC_DEV *)((int)pUsrData + 4),iVar3);
                    if ((pMVar6 != NULL) && (pMVar6->bCreate != 0))
                    {
                        CamOsTsemDown(&pMVar6->semLock);
                        pMVar6->u32MhalDropCnt = 0;
                        CamOsTsemUp(&pMVar6->semLock);
                    }
                    iVar3 = iVar3 + 1;
                } while (iVar3 != 0x40);
            }
            *(u8 *)((int)pUsrData + 0x3df) = 1;
            goto LAB_60012eba;
        }
        uVar7 = *(u32 *)((int)pUsrData + 4);
        DBG_ERR(3038, "dev:%u rgn suspend failed, return 0x%x\n", uVar7, MVar4);
    }
    else
    {
        uVar7 = *(u32 *)((int)pUsrData + 4);
        DBG_ERR(3030, "dev:%u suspend failed, return 0x%x\n", uVar7, MVar4);
    }
LAB_60012eba:
    CamOsTsemUp(p0);
    return MVar4;
}

MI_S32 MI_VENC_PASS_OnResume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    MI_S32 MVar2;
    u32 v3;
    u32 uVar4;

    if (pUsrData == NULL)
    {
        DBG_ERR(3077, "%s null ptr\n", "pstDevRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    CamOsTsemDown((void *)((int)pUsrData + 0x3ac));
    if (*(s8 *)((int)pUsrData + 0x3df) == 0)
    {
        v3 = *(u32 *)((int)pUsrData + 4);
        MI_VENC_INFO(3082, "ms[%lld] dev:%u no need resume\n", mi_sys_get_boot_time_in_ns() / 1000000, v3);
        MVar2 = 0;
    }
    else
    {
        MVar2 = ((MI_VENC_CORE_DevRes_t *)pUsrData)->pstHalDevCb->Resume(((MI_VENC_CORE_DevRes_t *)pUsrData)->hHalDev);
        if (MVar2 == 0)
        {
            MVar2 = MI_VENC_RGN_OnResume(*(MI_VENC_DEV *)((int)pUsrData + 4));
            if (MVar2 == 0)
            {
                *(u8 *)((int)pUsrData + 0x3df) = 0;
                goto LAB_60012fea;
            }
            uVar4 = *(u32 *)((int)pUsrData + 4);
            DBG_ERR(3098, "dev:%u rgn resume failed, return 0x%x\n", uVar4, MVar2);
        }
        else
        {
            uVar4 = *(u32 *)((int)pUsrData + 4);
            DBG_ERR(3090, "dev:%u resume failed, return 0x%x\n", uVar4, MVar2);
        }
    }
LAB_60012fea:
    CamOsTsemUp((void *)((int)pUsrData + 0x3ac));
    return MVar2;
}

MI_BOOL MI_VENC_PASS_RejectCmdq(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MI_U32 *pu32CmdqSize, void *pUsrData)
{
    MI_BOOL MVar1;
    u32 v2;
    mi_rgn_InternalApis_t *pmVar2;
    MI_U32 MVar3;
    MI_VENC_CORE_DevRes_t *pstDevRes = pUsrData;

    MVar1 = MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId);
    if (MVar1 == 0)
    {
        CamOsAtomicRead(&pstDevRes->stAtomRingMode);
        MVar1 = MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId);
        if ((MVar1 != 0) || (pstDevRes->pstHalDevCb != NULL))
        {
            v2 = (*pstDevRes->pstHalDevCb->GetDevCmdqBufLen)(&pstDevRes->u32CmdqBufSize);
            if (v2 != 0)
            {
                DBG_ERR(3160, "Unable to get cmdq buffer size err:0x%x\n", v2);
                return 1;
            }
            MVar1 = MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId);
            if ((MVar1 != 0) && (pstDevRes->stExtraCaps.bGopSupport != 0))
            {
                pmVar2 = mi_rgn_GetInternalApis();
                MVar3 = (*pmVar2->fpGetCmdqSize)(E_MI_RGN_SRC_TYPE_JPE);
                pstDevRes->u32CmdqBufSize = MVar3 * pstDevRes->u8MaxTaskCnt + pstDevRes->u32CmdqBufSize;
            }
            *pu32CmdqSize = pstDevRes->u32CmdqBufSize;
            MVar1 = 0;
            goto LAB_60013122;
        }
    }
    MVar1 = 1;
LAB_60013122:
    pstDevRes->stDevPassRes.bRejectCmdq = MVar1;
    return MVar1;
}

MI_U32 MI_VENC_PASS_ResetDevPass(MI_SYS_DRV_HANDLE hDrvHandle, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, void *pUsrData)
{
    u32 v2;
    MI_VENC_CORE_ChnRes_t *pMVar1;
    MI_VENC_CORE_DevRes_t *pstDevRes = pUsrData;
    MS_S32 (*p_Var2)(void *, MI_VENC_IMPL_ResetResult_e *);
    struct CamOsListHead_t *pCVar3;
    MI_VENC_DRVCFG_HalDevCb_t *pMVar4;
    MI_VENC_IMPL_ResetResult_e eResetResult;

    pCVar3 = pstDevRes->list_head_task_info_of_device.pNext;
    v2 = _MI_VENC_PASS_CheckTaskInfoParam(pstMHALCMDQ,(MI_VENC_CORE_TaskInfo_t *)(pCVar3 + -1),pstDevRes,pstDevRes);
    if (v2 == 0)
    {
        pMVar1 = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId,(u32)*(u16 *)&pCVar3[9].pPrev);
        if (pMVar1->eDevType == E_MI_VENC_IMPL_DEV_JPEG)
        {
            pMVar4 = pstDevRes->pstHalDevCb;
            if (pstDevRes != NULL)
                CamOsTsemDown(&pstDevRes->semLock);
            CamOsTsemDown(&pMVar1->semLock);
            pstDevRes->bWaitCmdqReset = 1;
            p_Var2 = pMVar4->DevReset;
            if (p_Var2 != NULL)
                v2 = (*p_Var2)(pstDevRes->hHalDev,&eResetResult);
            pstDevRes->u32CmdqResetCount = pstDevRes->u32CmdqResetCount + 1;
            CamOsTsemUp(&pMVar1->semLock);
            if (pstDevRes != NULL)
                CamOsTsemUp(&pstDevRes->semLock);
        }
    }
    else
        DBG_ERR(3194, "Invalid InputParam 0x%x\n", v2);
    return v2;
}
