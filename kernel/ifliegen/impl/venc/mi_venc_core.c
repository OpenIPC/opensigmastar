#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mhal_cmdq.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_print.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_internal.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_venc_internal.h"
#include "mi_venc_datatype.h"
#include "mi_venc_impl.h"
#include "mi_venc_core.h"
#include "mi_venc_debug.h"
#include "hal_math.h"
#include "mi_venc_drvcfg.h"
#include "mi_venc_rgn.h"
#include "mi_venc_modparam.h"
#include "venc_macros.h"

mi_sys_TaskPrepareRes_e MI_VENC_PASS_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                           mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData);
mi_sys_TaskPrepareRes_e MI_VENC_PASS_OnPrepareOutputTaskMetaInfo(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                                                 mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                                 mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
mi_sys_TaskStatus_e MI_VENC_PASS_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                  mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
MI_S32 MI_VENC_PASS_BarrierInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                     mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData);
mi_sys_TaskStatus_e MI_VENC_PASS_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                      MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData);
mi_sys_TaskStatus_e MI_VENC_PASS_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                  void *pUsrData);
mi_sys_TaskStatus_e MI_VENC_PASS_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                       MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData);
mi_sys_TaskStatus_e MI_VENC_PASS_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                   void *pUsrData);
MI_BOOL MI_VENC_PASS_NeedIndividualWorkThread(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 *pu32DummySyncRegAddr, void *pUsrData);
MI_S32 MI_VENC_PASS_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                                 mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                                 void *pUsrData);
MI_S32 MI_VENC_PASS_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                                  mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                                  void *pUsrData);
MI_S32 MI_VENC_PASS_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                    mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
MI_S32 MI_VENC_PASS_OnBindInputPortPost(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                        mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
MI_S32 MI_VENC_PASS_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                      mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData);
MI_S32 MI_VENC_PASS_OnUnBindInputPortPost(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                          mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData);
MI_S32 MI_VENC_PASS_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                     mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData);
MI_S32 MI_VENC_PASS_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                       mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData);
MI_U32 MI_VENC_PASS_OnInputPortFrcChanged(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                          mi_sys_FrameRate_t *pstFRC);
MI_U32 MI_VENC_PASS_OnCusFrcChanged(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                    mi_sys_FrameRate_t *pstSrcFrmrate, mi_sys_FrameRate_t *pstDstFrmrate, void *pUsrData);
MI_U32 MI_VENC_PASS_OnPmSuspendNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData);
MI_U32 MI_VENC_PASS_OnPmResumeNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData);
MI_S32 MI_VENC_PASS_OnSuspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode,
                              void *pUsrData);
MI_S32 MI_VENC_PASS_OnResume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode,
                             void *pUsrData);
MI_BOOL MI_VENC_PASS_RejectCmdq(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, MI_U32 *pu32CmdqSize, void *pUsrData);
MI_U32 MI_VENC_PASS_ResetDevPass(MI_SYS_DRV_HANDLE hDrvHandle, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, void *pUsrData);

#define MI_VENC_ALIGN_UP(val, align) ((((val) + (align)-1) / (align)) * (align))

#define MI_VENC_MAX(a, b) ((a) > (b) ? (a) : (b))
#define MI_VENC_MIN(a, b) ((a) < (b) ? (a) : (b))

#define MI_VENC_MAX_DEV_NUM            10
#define MI_VENC_MAX_CHN_NUM            64
#define MI_VENC_MAX_FPS                240
#define MI_VENC_STAT_TIME_1S_IN_US     997000
#define MI_VENC_STAT_TIME_10S_IN_US    9995000
#define MI_VENC_JPE_MIN_RING_LINES     48
#define MI_VENC_MIN_ES_BUF_SIZE        0x4000
#define MI_VENC_ES_BUF_ALIGN           0x1000
#define MI_VENC_ES_MIN_ALLOC_SIZE      0x2000
#define MI_VENC_JPE_MIN_STREAM_CNT     6
#define MI_VENC_MAX_CUSTMAP_NUM        4
#define MI_VENC_MAX_SLICE_NUM          16
#define MI_VENC_PARAM_KEEP_FRAMES      8
#define MI_VENC_DEFAULT_GRADIENT       0x40000
#define MI_VENC_MAPINFO_BUF_NUM        4
#define MI_VENC_MAPINFO_ALIGN          MI_VENC_MAX(CamOsGetCacheLineSize(), 16)

MI_VENC_UserRcCallback_t g_stVencUserCb;

MI_VENC_CORE_ModRes_t g_stModRes;

typedef struct _MI_VENC_CORE_JpegReset_s
{
    CamOsWorkQueue  stWorkQueue;
    MI_BOOL         bRequested;
    CamOsTimespec_t stRequestTime;
} _MI_VENC_CORE_JpegReset_t;

static _MI_VENC_CORE_JpegReset_t g_astJpegReset[E_MI_VENC_DEV_ID_MAX];

static const MI_U8 g_u8QpMapping[8][2] = {{1, 1}, {4, 5}, {3, 5}, {2, 5}, {1, 5}, {1, 15}, {1, 60}, {1, 120}};

int MI_VENC_CORE_CompareData(unsigned int u32Base, unsigned int u32Ref, unsigned int u32Bit)
{
    unsigned int  u32ShiftBit = u32Bit - 1;
    unsigned char u8BaseMsb;
    unsigned char u8RefMsb;
    unsigned char u8SecMsb;

    if (u32Base == u32Ref)
    {
        return 0;
    }
    u8BaseMsb = (u32Base >> u32ShiftBit) & 1;
    u8RefMsb  = (u32Ref >> u32ShiftBit) & 1;
    if (u32Base < u32Ref)
    {
        u8SecMsb = (u32Ref >> (u32Bit - 2)) & 1;
        if (!u8BaseMsb && u8RefMsb && u8SecMsb)
        {
            return 1;
        }
        return -1;
    }
    u8SecMsb = (u32Base >> (u32Bit - 2)) & 1;
    if (u8BaseMsb && u8SecMsb && !u8RefMsb)
    {
        return -1;
    }
    return 1;
}

static inline MI_U32 _MI_VENC_CORE_CalPreloadBufsize(MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_U32 u32Bufsize   = 0;
    MI_U32 u32Iframecnt = 0;
    MI_U32 u32Pframecnt = 0;
    MI_U16 u16Iindex    = 0;
    MI_U16 u16Pindex    = 0;

    switch (pstChnRes->stChnAttr.stRcAttr.eRcMode)
    {
        case E_MI_VENC_RC_MODE_H264FIXQP:
        case E_MI_VENC_RC_MODE_H265FIXQP:
        case E_MI_VENC_RC_MODE_FIXQP:
            u32Bufsize   = pstChnRes->stUserDynamicParam.u32SourceW * pstChnRes->stUserDynamicParam.u32SourceH / 4;
            u32Iframecnt = pstChnRes->u32MaxStrmCnt / pstChnRes->stChnAttr.stRcAttr.stAttrFixQp.u32Gop;
            u32Pframecnt = pstChnRes->u32MaxStrmCnt - u32Iframecnt;
            u16Iindex    = (pstChnRes->stChnAttr.stRcAttr.stAttrFixQp.u32IQp - 10) / 5;
            u16Pindex    = (pstChnRes->stChnAttr.stRcAttr.stAttrFixQp.u32PQp - 10) / 5;
            u32Bufsize   = u32Bufsize * u32Iframecnt * g_u8QpMapping[u16Iindex][0] / g_u8QpMapping[u16Iindex][1]
                         + u32Bufsize * u32Pframecnt * g_u8QpMapping[u16Pindex][0] / g_u8QpMapping[u16Pindex][1];
            break;
        case E_MI_VENC_RC_MODE_H264CBR:
        case E_MI_VENC_RC_MODE_H264VBR:
        case E_MI_VENC_RC_MODE_H264AVBR:
        case E_MI_VENC_RC_MODE_H264UBR:
        case E_MI_VENC_RC_MODE_H265CBR:
        case E_MI_VENC_RC_MODE_H265VBR:
        case E_MI_VENC_RC_MODE_H265AVBR:
        case E_MI_VENC_RC_MODE_H265UBR:
        case E_MI_VENC_RC_MODE_CBR:
        case E_MI_VENC_RC_MODE_VBR:
        case E_MI_VENC_RC_MODE_AVBR:
        case E_MI_VENC_RC_MODE_UBR:
        case E_MI_VENC_RC_MODE_CVBR:
            u32Bufsize = (MI_U64)(pstChnRes->stChnAttr.stRcAttr.stAttrCbr.u32BitRate / 8) * pstChnRes->stChnAttr.stRcAttr.stAttrCbr.u32SrcFrmRateDen
                         / pstChnRes->stChnAttr.stRcAttr.stAttrCbr.u32SrcFrmRateNum * pstChnRes->u32MaxStrmCnt * 3 / 2;
            break;
        case E_MI_VENC_RC_MODE_MJPEGCBR:
        case E_MI_VENC_RC_MODE_MJPEGVBR:
            u32Bufsize = (MI_U64)(pstChnRes->stChnAttr.stRcAttr.stAttrMjpegCbr.u32BitRate / 8)
                         * pstChnRes->stChnAttr.stRcAttr.stAttrMjpegCbr.u32SrcFrmRateDen
                         / pstChnRes->stChnAttr.stRcAttr.stAttrMjpegCbr.u32SrcFrmRateNum * pstChnRes->u32MaxStrmCnt * 3 / 2;
            break;
        case E_MI_VENC_RC_MODE_MJPEGFIXQP:
            u32Bufsize = pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32PicWidth * pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32PicHeight / 5;
            u32Bufsize += u32Bufsize * pstChnRes->u32MaxStrmCnt;
            break;
        default:
            DBG_WRN(211, "dev %u chn%u unknow type 0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                    pstChnRes->stChnAttr.stRcAttr.eRcMode);
            u32Bufsize = pstChnRes->u32BufSize / 12 * pstChnRes->u32MaxStrmCnt;
            u32Bufsize = MI_VENC_MAX(u32Bufsize, 0x100000);
            break;
    }
    return u32Bufsize;
}

static MI_U32 _MI_VENC_CORE_GetMaxChnNum(void)
{
    if (g_stMiVencModParam.max_chn_num < 1 || g_stMiVencModParam.max_chn_num > MI_VENC_MAX_CHN_NUM)
    {
        return MI_VENC_MAX_CHN_NUM;
    }
    return g_stMiVencModParam.max_chn_num;
}

MI_VENC_CORE_DevRes_t *MI_VENC_CORE_GetDevResHandle(MI_VENC_DEV VeDev)
{
    if (!mi_venc_impl_IsH26xDevice(VeDev) && !MI_VENC_CORE_IsJpegDevice(VeDev))
    {
        DBG_ERR(232, "Invalid device id:%d\n", VeDev);
        CamOsCallStack();
        return NULL;
    }
    return g_stModRes.pastDevRes[VeDev];
}

MI_VENC_CORE_DevRes_t *MI_VENC_CORE_GetDevResByHalDev(MHAL_VENC_DEV_HANDLE hHalDev)
{
    int i;

    if (!hHalDev)
    {
        DBG_ERR(245, "hHalDev null\n");
        return NULL;
    }
    for (i = 0; i < MI_VENC_MAX_DEV_NUM; i++)
    {
        if (g_stModRes.pastDevRes[i] && g_stModRes.pastDevRes[i]->hHalDev == hHalDev)
        {
            return g_stModRes.pastDevRes[i];
        }
    }
    return NULL;
}

MI_VENC_CORE_ChnRes_t *MI_VENC_CORE_GetChnResHandle(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    if (!mi_venc_impl_IsH26xDevice(VeDev) && !MI_VENC_CORE_IsJpegDevice(VeDev))
    {
        DBG_ERR(267, "Invalid device id:%d\n", VeDev);
        CamOsCallStack();
        return NULL;
    }
    if ((MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM)
    {
        DBG_ERR(274, "Invalid channel id:%d\n", VeChn);
        CamOsCallStack();
        return NULL;
    }
    if (!g_stModRes.pastDevRes[VeDev])
    {
        DBG_ERR(281, "dev%u is not created.\n", VeDev);
        return NULL;
    }
    return g_stModRes.pastDevRes[VeDev]->pastChnRes[VeChn];
}

MI_BOOL MI_VENC_CORE_IsFrameLost(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_EncResult_t *pstEncResult)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes  = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_BOOL                bDropFrame = FALSE;

    MI_VENC_INFO(295, "ms[%lld] dev%u chn%u u32OutputBufUsed:%u bIframe:%u\n", MI_VENC_BOOT_TIME_MS(), pstChnRes->pstDevRes->u32DevId,
                 pstChnRes->u32ChnId, pstEncResult->u32OutputBufUsed,
                 pstEncResult->stFrameInfo.eRefType == E_MI_VENC_IMPL_REF_TYPE_BASE_IDR);
    if (!pstChnRes->stFrameLost.bFrmLostOpen || !mi_venc_impl_IsH26xDevice(pstChnRes->pstDevRes->u32DevId))
    {
        return FALSE;
    }
    if (pstChnRes->stFLCtx.s16DropGap < 0)
    {
        if (pstEncResult->stFrameInfo.eRefType != E_MI_VENC_IMPL_REF_TYPE_BASE_IDR)
        {
        MI_U32 u32CurFrameBytes = (pstChnRes->stFLCtx.u32WindowBytes + pstEncResult->u32OutputBufUsed
                                   - pstChnRes->stFLCtx.u32FrmBytes[pstChnRes->stFLCtx.u16Idx])
                                  / pstChnRes->stFLCtx.u8FrmLostWin;

        MI_VENC_INFO(309, "ms[%lld] dev%u chn%u u32CurFrameBytes:%d u32FrmThr:%d\n", MI_VENC_BOOT_TIME_MS(), pstChnRes->pstDevRes->u32DevId,
                     pstChnRes->u32ChnId, u32CurFrameBytes, pstChnRes->stFLCtx.u32PFrmThr);
        if (u32CurFrameBytes > pstChnRes->stFLCtx.u32PFrmThr)
        {
            pstChnRes->stFLCtx.s16DropGap = pstChnRes->stFrameLost.u32EncFrmGaps - 1;
            bDropFrame                    = TRUE;
            MI_VENC_INFO(315, "ms[%lld] dev%u chn%u Frame Lost\n", MI_VENC_BOOT_TIME_MS(), pstChnRes->pstDevRes->u32DevId,
                         pstChnRes->u32ChnId);
        }
        }
    }
    else
    {
        pstChnRes->stFLCtx.s16DropGap--;
    }
    if (pstEncResult->stFrameInfo.eRefType == E_MI_VENC_IMPL_REF_TYPE_BASE_IDR)
    {
        MI_U32 u32ByteRatePerSecond = 0;

        if (pstChnRes->stFLCtx.u32GopPBytes)
        {
            if (!pstChnRes->stFLCtx.u32LastGopPBytes)
            {
                pstChnRes->stFLCtx.u32LastGopPBytes = pstChnRes->stFLCtx.u32GopPBytes;
            }
            else
            {
                pstChnRes->stFLCtx.u32LastGopPBytes =
                    (pstChnRes->stFLCtx.u32LastGopPBytes * 3 + pstChnRes->stFLCtx.u32GopPBytes) / 4;
            }
        }
        if (pstChnRes->stFLCtx.u32GopFrmCnt)
        {
            u32ByteRatePerSecond = (MI_U64)(pstChnRes->stFLCtx.u32LastGopPBytes / pstChnRes->stFLCtx.u32GopFrmCnt) * pstChnRes->stCtx.u32SrcFrmRateNum
                                   / pstChnRes->stCtx.u32SrcFrmRateDen;
        }
        if (pstChnRes->stFLCtx.u32LastGopPBytes && pstChnRes->stFLCtx.u32GopFrmCnt)
        {
            pstChnRes->stFLCtx.u32PFrmThr = (MI_U64)(pstChnRes->stFrameLost.u32FrmLostBpsThr / 8) * pstChnRes->stCtx.u32SrcFrmRateDen
                                            / pstChnRes->stCtx.u32SrcFrmRateNum;
        }
        MI_VENC_INFO(351, "ms[%lld] GopBytes:%d Last:%d cnt:%d New P.thr:%d\n", MI_VENC_BOOT_TIME_MS(), pstChnRes->stFLCtx.u32GopPBytes,
                     pstChnRes->stFLCtx.u32LastGopPBytes, pstChnRes->stFLCtx.u32GopFrmCnt, pstChnRes->stFLCtx.u32PFrmThr);
        MI_VENC_INFO(354, "ms[%lld] Realbps:%d bpsThr:%d\n", MI_VENC_BOOT_TIME_MS(), u32ByteRatePerSecond * 8,
                     pstChnRes->stFrameLost.u32FrmLostBpsThr);
        pstChnRes->stFLCtx.u32GopFrmCnt = 0;
        pstChnRes->stFLCtx.u32GopPBytes = 0;
    }
    else
    {
        pstChnRes->stFLCtx.u32WindowBytes -= pstChnRes->stFLCtx.u32FrmBytes[pstChnRes->stFLCtx.u16Idx];
        if (bDropFrame == TRUE)
        {
            pstChnRes->stFLCtx.u32FrmBytes[pstChnRes->stFLCtx.u16Idx] = 0;
        }
        else
        {
            pstChnRes->stFLCtx.u32FrmBytes[pstChnRes->stFLCtx.u16Idx] = pstEncResult->u32OutputBufUsed;
            pstChnRes->stFLCtx.u32WindowBytes += pstEncResult->u32OutputBufUsed;
            pstChnRes->stFLCtx.u32GopPBytes += pstEncResult->u32OutputBufUsed;
        }
        pstChnRes->stFLCtx.u16Idx++;
        if (pstChnRes->stFLCtx.u16Idx >= pstChnRes->stFLCtx.u8FrmLostWin)
        {
            pstChnRes->stFLCtx.u16Idx = 0;
        }
        pstChnRes->stFLCtx.u32GopFrmCnt++;
    }
    return bDropFrame;
}

MI_BOOL MI_VENC_CORE_IsSuperFrame(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_EncResult_t *pstEncResult)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes   = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_BOOL                bSuperFrame = FALSE;
    MI_U32                 u32FrmBitsThr;

    if (pstChnRes->stSuperFrame.eSuperFrmMode == E_MI_VENC_SUPERFRM_NONE || mi_venc_impl_IsH26xDevice(pstChnRes->pstDevRes->u32DevId))
    {
        goto OUT;
    }
    if (MI_VENC_CORE_IsJpegDevice(pstChnRes->pstDevRes->u32DevId)
        || pstEncResult->stFrameInfo.eRefType == E_MI_VENC_IMPL_REF_TYPE_BASE_IDR)
    {
        u32FrmBitsThr = pstChnRes->stSuperFrame.u32SuperIFrmBitsThr;
    }
    else
    {
        u32FrmBitsThr = pstChnRes->stSuperFrame.u32SuperPFrmBitsThr;
    }
    if (pstChnRes->eRcPriority == E_MI_VENC_RC_PRIORITY_BITRATE_FIRST
        && pstChnRes->stStat1s.u32Kbps * 1000 < pstChnRes->stCtx.u32TargetBitrate)
    {
        goto OUT;
    }
    MI_VENC_INFO(419, "ms[%lld] dev%u chn%u I_bit:%d\n", MI_VENC_BOOT_TIME_MS(), pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                 pstEncResult->u32OutputBufUsed * 8);
    if (pstEncResult->u32OutputBufUsed * 8 >= u32FrmBitsThr && u32FrmBitsThr)
    {
        MI_VENC_INFO(423, "ms[%lld] Super I Frame: dev%u chn%u bits:%d, thr:%d, times:%d\n", MI_VENC_BOOT_TIME_MS(),
                     pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstEncResult->u32OutputBufUsed * 8, u32FrmBitsThr,
                     pstChnRes->stFLCtx.u8AbortCnt);
        bSuperFrame = TRUE;
    }

OUT:
    return bSuperFrame;
}

void MI_VENC_CORE_ReportChnFps(MI_VENC_UTIL_Info_t *pstUtil, void *pUser)
{
    MI_VENC_CORE_ChnRes_t *  pstChnRes = (MI_VENC_CORE_ChnRes_t *)pUser;
    MI_U64                   u64Divisor;
    MI_VENC_CORE_UtilStat_t *pstStat;

    if (pstUtil->cfg.u32ReportTime == MI_VENC_STAT_TIME_10S_IN_US)
    {
        pstStat = &pstChnRes->stStat10s;
    }
    else if (pstUtil->cfg.u32ReportTime == MI_VENC_STAT_TIME_1S_IN_US)
    {
        pstStat = &pstChnRes->stStat1s;
    }
    else
    {
        pstStat = &pstChnRes->stStatGop;
    }
    u64Divisor = pstUtil->d.u64TimeSum;
    if (u64Divisor)
    {
        pstStat->u16Fps     = (MI_U64)pstUtil->d.u32Cnt * 1000000 / u64Divisor;
        pstStat->u16FpsFrac = (MI_U32)((MI_U64)pstUtil->d.u32Cnt * 100000000 / u64Divisor) % 100;
        pstStat->u32Kbps    = pstUtil->d.u64ValueSum * 8000 / u64Divisor;
    }
}

MI_S32 MI_VENC_CORE_CheckChnAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8  u8IsJpegRcMode;

    u8IsJpegRcMode = pstAttr->stRcAttr.eRcMode >= E_MI_VENC_RC_MODE_MJPEGCBR && pstAttr->stRcAttr.eRcMode <= E_MI_VENC_RC_MODE_MJPEGFIXQP;
    if (pstAttr->stVeAttr.eType == E_MI_VENC_MODTYPE_JPEGE)
    {
        if (!u8IsJpegRcMode || !MI_VENC_CORE_IsJpegDevice(VeDev))
        {
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        }
    }
    else if (u8IsJpegRcMode || MI_VENC_CORE_IsJpegDevice(VeDev))
    {
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
    }
    return s32Ret;
}

MI_S32 MI_VENC_CORE_ValidateResolution(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32                 s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
    MI_U32                 u32W, u32H;
    MI_U32                 u32MaxW, u32MaxH;
    MI_U32                 u32WAligned, u32HAligned;
    MI_VENC_IMPL_Dev_e     eDevType;
    MI_VENC_CORE_DevRes_t *pstDevRes;
    MI_VENC_CORE_ChnRes_t *pstPrevChnRes;
    MI_VENC_CORE_ChnRes_t *pstNextChnRes;
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (!pstAttr)
    {
        DBG_ERR(518, "%s null ptr\n", "pstAttr");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!pstChnRes)
    {
        DBG_ERR(519, "%s null ptr\n", "pstChnRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    switch (pstAttr->stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_JPEGE:
            u32W     = pstAttr->stVeAttr.stAttrJpeg.u32PicWidth;
            u32H     = pstAttr->stVeAttr.stAttrJpeg.u32PicHeight;
            u32MaxW  = pstAttr->stVeAttr.stAttrJpeg.u32MaxPicWidth;
            u32MaxH  = pstAttr->stVeAttr.stAttrJpeg.u32MaxPicHeight;
            eDevType = pstChnRes->eDevType;
            break;
        case E_MI_VENC_MODTYPE_H264E:
            u32W     = pstAttr->stVeAttr.stAttrH264e.u32PicWidth;
            u32H     = pstAttr->stVeAttr.stAttrH264e.u32PicHeight;
            u32MaxW  = pstAttr->stVeAttr.stAttrH264e.u32MaxPicWidth;
            u32MaxH  = pstAttr->stVeAttr.stAttrH264e.u32MaxPicHeight;
            eDevType = pstChnRes->eDevType;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            u32W     = pstAttr->stVeAttr.stAttrH265e.u32PicWidth;
            u32H     = pstAttr->stVeAttr.stAttrH265e.u32PicHeight;
            u32MaxW  = pstAttr->stVeAttr.stAttrH265e.u32MaxPicWidth;
            u32MaxH  = pstAttr->stVeAttr.stAttrH265e.u32MaxPicHeight;
            eDevType = pstChnRes->eDevType;
            break;
        default:
            return s32Ret;
    }
    if (u32W > u32MaxW)
    {
        DBG_ERR(552, "Channel width:%d exceeds max channel width:%d\n", u32W, u32MaxW);
        return s32Ret;
    }
    if (u32H > u32MaxH
        && (MI_U64)MI_VENC_ALIGN_UP(u32W, 32) * MI_VENC_ALIGN_UP((MI_U64)u32H, 32)
               > (MI_U64)MI_VENC_ALIGN_UP(u32MaxW, 32) * MI_VENC_ALIGN_UP((MI_U64)u32MaxH, 32))
    {
        DBG_ERR(552, "Channel resolution:%dx%d exceeds max channel resolution:%dx%d\n", u32W, u32H, u32MaxW, u32MaxH);
        return s32Ret;
    }
    pstDevRes = pstChnRes->pstDevRes;
    if ((MI_U64)u32MaxW * u32MaxH > (MI_U64)pstDevRes->u32DevMaxWidth * pstDevRes->u32DevMaxHeight)
    {
        DBG_ERR(558, "Channel max resolution(%dx%d) exceeds device max resolution(%dx%d)\n", u32MaxW, u32MaxH, pstDevRes->u32DevMaxWidth,
                pstDevRes->u32DevMaxHeight);
        if (pstDevRes->u32DevMaxWidth * pstDevRes->u32DevMaxHeight < pstDevRes->astSpec[eDevType].u32MaxPixel)
        {
            DBG_WRN(563, "Please use MI_VENC_CreateDev to set device%d max width&height, max pixel(%d=%dx%d)\n", pstDevRes->u32DevId,
                    pstDevRes->astSpec[eDevType].u32MaxPixel, pstDevRes->astSpec[eDevType].u32MaxWidth,
                    pstDevRes->astSpec[eDevType].u32MaxPixel / pstDevRes->astSpec[eDevType].u32MaxWidth);
        }
        return s32Ret;
    }
    if (u32W >= 128 || MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId))
    {
        u32WAligned = u32W & (pstDevRes->stAlign.u32AlignW - 1);
    }
    else
    {
        u32WAligned = u32W & (2 - 1);
    }
    u32HAligned = u32H & (pstDevRes->stAlign.u32AlignH - 1);
    if (u32WAligned || u32HAligned)
    {
        DBG_ERR(584, "Invalid Resolution %dx%d, which should align with %dx%d\n", u32W, u32H, pstDevRes->stAlign.u32AlignW,
                pstDevRes->stAlign.u32AlignH);
        return s32Ret;
    }
    if (u32W < pstDevRes->astSpec[eDevType].u32MinWidth || u32H < pstDevRes->astSpec[eDevType].u32MinHeight)
    {
        DBG_ERR(591, "Invalid Resolution %dx%d, MinWidth is %d and MinHeight is %d\n", u32W, u32H, pstDevRes->astSpec[eDevType].u32MinWidth,
                pstDevRes->astSpec[eDevType].u32MinHeight);
        return s32Ret;
    }
    if (u32W > pstDevRes->astSpec[eDevType].u32MaxWidth || (MI_U64)u32W * u32H > pstDevRes->astSpec[eDevType].u32MaxPixel)
    {
        DBG_ERR(598, "Invalid Resolution %dx%d, MaxWidth is %d and MaxPixel is %d\n", u32W, u32H, pstDevRes->astSpec[eDevType].u32MaxWidth,
                pstDevRes->astSpec[eDevType].u32MaxPixel);
        return s32Ret;
    }
    if (pstChnRes->bOutPortEn && (pstChnRes->stOutPortParam.u32Width > u32W || pstChnRes->stOutPortParam.u32Height > u32H))
    {
        DBG_ERR(606, "%dx%d scdn to %dx%d err\n", u32W, u32H, pstChnRes->stOutPortParam.u32Width, pstChnRes->stOutPortParam.u32Height);
        return s32Ret;
    }
    pstPrevChnRes = pstChnRes->pstPrevChnRes;
    if (pstPrevChnRes && pstChnRes->eBindType != E_MI_SYS_BIND_TYPE_REALTIME
        && (u32W > pstPrevChnRes->stUserDynamicParam.u32SourceW || u32H > pstPrevChnRes->stUserDynamicParam.u32SourceH))
    {
        DBG_ERR(616, "cur chn %ux%u is bigger than prev chn %ux%u\n", u32W, u32H, pstPrevChnRes->stUserDynamicParam.u32SourceW,
                pstPrevChnRes->stUserDynamicParam.u32SourceH);
        return s32Ret;
    }
    pstNextChnRes = pstChnRes->pstNextChnRes;
    if (pstNextChnRes && pstNextChnRes->eBindType != E_MI_SYS_BIND_TYPE_REALTIME
        && (u32W < pstNextChnRes->stUserDynamicParam.u32SourceW || u32H < pstNextChnRes->stUserDynamicParam.u32SourceH))
    {
        DBG_ERR(635, "cur chn %ux%u is smaller than next chn %ux%u\n", u32W, u32H, pstNextChnRes->stUserDynamicParam.u32SourceW,
                pstNextChnRes->stUserDynamicParam.u32SourceH);
        return s32Ret;
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_ValidBufferSize(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_InOutBuf_t *pstInOutBuf)
{
    MI_U32                        u32InputYUVBuf1Size;
    MI_U32                        u32PicYStride;
    MI_U32                        u32BufHeight;
    MI_U32                        u32AlignTemp;
    MI_U32                        u32Udma, u32RealTime;
    MI_U32                        u32YuvStride;
    MI_U32                        u32YuvBufferSizeNeeded;
    MI_VENC_CORE_CommonBufInfo_t *pstInputBufInfo;
    MI_BOOL                       bRingMain;
    MI_VENC_CORE_ChnRes_t *       pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    pstInputBufInfo = &pstChnRes->stInputBufInfo;
    if (pstInputBufInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || pstInputBufInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU)
    {
        u32PicYStride = MI_VENC_ALIGN_UP(pstInputBufInfo->u16Width * 2, pstChnRes->u8AlignBufW);
    }
    else
    {
        u32PicYStride = MI_VENC_ALIGN_UP(pstInputBufInfo->u16Width, pstChnRes->u8AlignBufW);
    }
    u32YuvStride = pstInputBufInfo->u32Stride[0];
    if (u32YuvStride < u32PicYStride)
    {
        DBG_WRN(673, "dev%d chn%d buff stride %d is smaller than pic stride %d\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                pstInputBufInfo->u32Stride[0], u32PicYStride);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_JPEGE)
    {
        input_mode_e eTempInBufMode;

        if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            u32InputYUVBuf1Size = pstInputBufInfo->u32YBufSize;
            u32BufHeight        = pstInputBufInfo->u16RingBufRealTotalHeight;
        }
        else
        {
            u32InputYUVBuf1Size = pstInputBufInfo->u32YBufSize;
            if (pstInputBufInfo->stContentCropWindow.u16Width && pstInputBufInfo->stContentCropWindow.u16Height)
            {
                u32BufHeight = pstInputBufInfo->stContentCropWindow.u16Height;
            }
            else
            {
                u32BufHeight = pstInputBufInfo->u16Height;
            }
        }
        if (u32InputYUVBuf1Size < u32PicYStride * MI_VENC_ALIGN_UP(u32BufHeight, pstChnRes->u8AlignBufH))
        {
            DBG_WRN(706, "dev%d chn%d InputYUVBufSize %d is smaller than %dx%d\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                    u32InputYUVBuf1Size, u32PicYStride, MI_VENC_ALIGN_UP(u32BufHeight, pstChnRes->u8AlignBufH));
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (pstInOutBuf->eInputMode == E_MI_VENC_IMPL_INPUT_IMI)
        {
            eTempInBufMode = E_VENC_INPUT_IMI;
            DBG_ERR(729, "input mode %x not support!\n", eTempInBufMode);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (!pstInOutBuf->phyInputYUVBuf1)
        {
            DBG_ERR(735, "JPE Input buffer is not assigned\n");
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (pstInOutBuf->eInputMode == E_MI_VENC_IMPL_INPUT_RING || pstInOutBuf->eInputMode == E_MI_VENC_IMPL_INPUT_IMI)
        {
            if (!pstInOutBuf->pCmdQ)
            {
                DBG_ERR(746, "**********IMI/EMI mode need with CMDQ!**********\n");
            }
            if (pstInputBufInfo->u16Width != pstInputBufInfo->stContentCropWindow.u16Width
                || pstInputBufInfo->u16Height != pstInputBufInfo->stContentCropWindow.u16Height)
            {
                DBG_ERR(756, "JPE input mod[%d] not support crop\n", pstInOutBuf->eInputMode);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
            if (pstInOutBuf->eInputMode == E_MI_VENC_IMPL_INPUT_RING)
            {
                u16 u16BufHeightAlign;

                if (pstInputBufInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV
                    || pstInputBufInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU)
                {
                    u16BufHeightAlign = 8;
                }
                else
                {
                    u16BufHeightAlign = 16;
                }
                if (pstInOutBuf->u16RingBufHeight & (u16BufHeightAlign - 1))
                {
                    DBG_ERR(773, "JPE ringbuf line not %d aligned! %d\n", u16BufHeightAlign, pstInOutBuf->u16RingBufHeight);
                    return MI_ERR_VENC_ILLEGAL_PARAM;
                }
                if (pstInOutBuf->u16RingBufHeight < MI_VENC_JPE_MIN_RING_LINES)
                {
                    DBG_WRN(779, "JPE ringbuf line<%d\n", MI_VENC_JPE_MIN_RING_LINES);
                    return MI_ERR_VENC_ILLEGAL_PARAM;
                }
            }
            else if (pstInputBufInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
                     || pstInputBufInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21)
            {
                if (pstInOutBuf->u32InputYUVBuf1Size < ((pstInputBufInfo->u16Width + 7) >> 3) * 128
                    || pstInOutBuf->u32InputYUVBuf2Size < ((pstInputBufInfo->u16Width + 7) >> 3) * 64)
                {
                    DBG_ERR(801, "%s:%d sram size is not enough, u32SramSize=%d, %d, u32MaxJpegSramSize=%d.\n", __FUNCTION__, 801,
                            pstInOutBuf->u32InputYUVBuf1Size, pstInOutBuf->u32InputYUVBuf2Size,
                            ((pstInputBufInfo->u16Width + 7) >> 3) * 192);
                    return MI_ERR_VENC_ILLEGAL_PARAM;
                }
            }
            else if (pstInputBufInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV
                     || pstInputBufInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU)
            {
                if (pstInOutBuf->u32InputYUVBuf1Size < ((pstInputBufInfo->u16Width + 7) >> 3) * 256)
                {
                    DBG_ERR(814, "%s:%d sram size is not enough, u32SramSize=%d u32MaxJpegSramSize=%d.\n", __FUNCTION__, 814,
                            pstInOutBuf->u32InputYUVBuf1Size, ((pstInputBufInfo->u16Width + 7) >> 3) * 8);
                    return MI_ERR_VENC_ILLEGAL_PARAM;
                }
            }
            else
            {
                DBG_ERR(822, "%s:%d unknown format=%d \n", __FUNCTION__, 822, pstInputBufInfo->ePixelFormat);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
        if (!pstInOutBuf->phyOutputBuf || !pstInOutBuf->u32OutputBufSize || (pstInOutBuf->phyOutputBuf & 0xF)
            || (pstInOutBuf->u32OutputBufSize & 0xF))
        {
            DBG_ERR(830, "invalid output buffer, Addr:%llx Size:%d\n", pstInOutBuf->phyOutputBuf, pstInOutBuf->u32OutputBufSize);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        return MI_SUCCESS;
    }

    bRingMain   = (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME || pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
                && (!pstChnRes->pstPrevChnRes || pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME);
    u32RealTime = bRingMain && pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME;
    u32Udma     = u32RealTime && pstChnRes->pstPrevChnRes ? 2 : 32;
    if (pstChnRes->eInputCompressMode == E_MI_SYS_COMPRESS_MODE_IFC)
    {
        u32AlignTemp = pstChnRes->stCtx.u32YuvContentH * pstChnRes->stCtx.u32YuvContentW;
        if (bRingMain)
        {
            u32YuvBufferSizeNeeded = (u32AlignTemp + 15) / 16 * 4;
        }
        else
        {
            u32YuvBufferSizeNeeded = (u32AlignTemp + 15) / 16 * 16;
        }
    }
    else
    {
        u32AlignTemp = MI_VENC_ALIGN_UP(pstChnRes->stCtx.u32YuvContentW, u32Udma);
        if (u32YuvStride % u32Udma || u32YuvStride < u32AlignTemp)
        {
            DBG_ERR(865, "YUVBuf1Stride %u not aligned %u/%u\n", pstInputBufInfo->u32Stride[0], u32Udma, u32AlignTemp);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (bRingMain)
        {
            if (u32RealTime)
            {
                u32YuvBufferSizeNeeded = u32YuvStride * 144;
            }
            else
            {
                u32YuvBufferSizeNeeded = u32YuvStride * ((pstInputBufInfo->u16Height + 1) >> 1) * 2 / 4;
            }
        }
        else
        {
            u32YuvBufferSizeNeeded = u32YuvStride * ((pstChnRes->stCtx.u32YuvContentH + 31) & ~31);
        }
    }
    if (pstInputBufInfo->u32YBufSize < u32YuvBufferSizeNeeded)
    {
        DBG_WRN(912, "dev%d chn%d InputYUVBufSize %d is smaller than %d\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                pstInputBufInfo->u32YBufSize, u32YuvBufferSizeNeeded);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_VerifyFps(MI_VENC_ChnAttr_t *pstAttr, MI_U32 *pu32FrmRateNum, MI_U32 *pu32FrmRateDen)
{
    MI_U32 *pu32SrcFrmRateNum, *pu32SrcFrmRateDen;

    switch (pstAttr->stRcAttr.eRcMode)
    {
        case E_MI_VENC_RC_MODE_H264FIXQP:
        case E_MI_VENC_RC_MODE_H265FIXQP:
        case E_MI_VENC_RC_MODE_FIXQP:
            pu32SrcFrmRateNum = &pstAttr->stRcAttr.stAttrFixQp.u32SrcFrmRateNum;
            pu32SrcFrmRateDen = &pstAttr->stRcAttr.stAttrFixQp.u32SrcFrmRateDen;
            break;
        case E_MI_VENC_RC_MODE_H264CBR:
        case E_MI_VENC_RC_MODE_H264VBR:
        case E_MI_VENC_RC_MODE_H264AVBR:
        case E_MI_VENC_RC_MODE_H264UBR:
        case E_MI_VENC_RC_MODE_H265CBR:
        case E_MI_VENC_RC_MODE_H265VBR:
        case E_MI_VENC_RC_MODE_H265AVBR:
        case E_MI_VENC_RC_MODE_H265UBR:
        case E_MI_VENC_RC_MODE_CBR:
        case E_MI_VENC_RC_MODE_VBR:
        case E_MI_VENC_RC_MODE_AVBR:
        case E_MI_VENC_RC_MODE_UBR:
        case E_MI_VENC_RC_MODE_CVBR:
            pu32SrcFrmRateNum = &pstAttr->stRcAttr.stAttrCbr.u32SrcFrmRateNum;
            pu32SrcFrmRateDen = &pstAttr->stRcAttr.stAttrCbr.u32SrcFrmRateDen;
            break;
        case E_MI_VENC_RC_MODE_MJPEGCBR:
            pu32SrcFrmRateNum = &pstAttr->stRcAttr.stAttrMjpegCbr.u32SrcFrmRateNum;
            pu32SrcFrmRateDen = &pstAttr->stRcAttr.stAttrMjpegCbr.u32SrcFrmRateDen;
            break;
        case E_MI_VENC_RC_MODE_MJPEGVBR:
            pu32SrcFrmRateNum = &pstAttr->stRcAttr.stAttrMjpegVbr.u32SrcFrmRateNum;
            pu32SrcFrmRateDen = &pstAttr->stRcAttr.stAttrMjpegVbr.u32SrcFrmRateDen;
            break;
        case E_MI_VENC_RC_MODE_MJPEGFIXQP:
            pu32SrcFrmRateNum = &pstAttr->stRcAttr.stAttrMjpegFixQp.u32SrcFrmRateNum;
            pu32SrcFrmRateDen = &pstAttr->stRcAttr.stAttrMjpegFixQp.u32SrcFrmRateDen;
            break;
        default:
            DBG_ERR(982, "Rc mode:%u unsupport\n", pstAttr->stRcAttr.eRcMode);
            return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (*pu32SrcFrmRateDen == 0)
    {
        DBG_ERR(988, "Invalid SrcFrmRateDen:%d. Set to 1\n", *pu32SrcFrmRateDen);
        *pu32SrcFrmRateDen = 1;
    }
    if (*pu32SrcFrmRateNum == 0)
    {
        DBG_ERR(994, "Invalid SrcFrmRateNum:%d. Set to 30\n", *pu32SrcFrmRateNum);
        *pu32SrcFrmRateNum = 30;
    }
    if (*pu32SrcFrmRateNum / *pu32SrcFrmRateDen > MI_VENC_MAX_FPS)
    {
        DBG_ERR(1000, "Invalid FPS:%d/%d is over %d, set 30/1 by default\n", *pu32SrcFrmRateNum, *pu32SrcFrmRateDen, MI_VENC_MAX_FPS);
        *pu32SrcFrmRateNum = 30;
        *pu32SrcFrmRateDen = 1;
    }
    if (pu32FrmRateNum && pu32FrmRateDen)
    {
        *pu32FrmRateNum = *pu32SrcFrmRateNum;
        *pu32FrmRateDen = *pu32SrcFrmRateDen;
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_SetResolution(MI_VENC_ChnAttr_t *pstAttr, MI_U32 u32PicWidth, MI_U32 u32PicHeight)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (!pstAttr)
    {
        DBG_ERR(1018, "%s null ptr\n", "pstAttr");
        return MI_ERR_VENC_NULL_PTR;
    }
    switch (pstAttr->stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            pstAttr->stVeAttr.stAttrH264e.u32PicWidth  = u32PicWidth;
            pstAttr->stVeAttr.stAttrH264e.u32PicHeight = u32PicHeight;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            pstAttr->stVeAttr.stAttrH265e.u32PicWidth  = u32PicWidth;
            pstAttr->stVeAttr.stAttrH265e.u32PicHeight = u32PicHeight;
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            pstAttr->stVeAttr.stAttrJpeg.u32PicWidth  = u32PicWidth;
            pstAttr->stVeAttr.stAttrJpeg.u32PicHeight = u32PicHeight;
            break;
        default:
            DBG_ERR(1039, "Unsupport eType:%u\n", pstAttr->stVeAttr.eType);
            s32Ret = MI_ERR_VENC_NOT_SUPPORT;
            break;
    }
    return s32Ret;
}

MI_S32 MI_VENC_CORE_CheckYuvOutputBufSize(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_SYS_BufInfo_t *pstBufInfo)
{
    MI_S32                       s32Ret = MI_SUCCESS;
    MI_U32                       u32YuvStride;
    MI_U32                       u32YuvHeight;
    MI_U32                       u32YuvBufSize;
    MI_SYS_FrameBufExtraConfig_t stVencAlignment;
    MI_VENC_CORE_DevRes_t *      pstDevRes;
    MI_VENC_CORE_ChnRes_t *      pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (!pstBufInfo)
    {
        return s32Ret;
    }
    pstDevRes                         = pstChnRes->pstDevRes;
    stVencAlignment.u16BufHAlignment  = pstDevRes->stAlign.stInputFrame420.u32AlignBufW;
    stVencAlignment.u16BufVAlignment  = pstDevRes->stAlign.stInputFrame420.u32AlignBufH;
    if (pstChnRes->pstNextChnRes)
    {
        u32YuvHeight = MI_VENC_ALIGN_UP(pstBufInfo->stFrameData.u16Height, stVencAlignment.u16BufVAlignment);
        u32YuvStride = MI_VENC_ALIGN_UP(pstBufInfo->stFrameData.u16Width, stVencAlignment.u16BufHAlignment);
    }
    else
    {
        u32YuvStride = pstBufInfo->stFrameData.u16Width;
        u32YuvHeight = pstBufInfo->stFrameData.u16Height;
    }
    u32YuvBufSize = u32YuvStride * u32YuvHeight * 3 / 2;
    if (pstBufInfo->stFrameData.u32BufSize < u32YuvBufSize)
    {
        DBG_ERR(1078, "dev%u chn%u yuv output size: %ux%u over than private pool size: %u, please refine private pool!\n",
                pstDevRes->u32DevId, pstChnRes->u32ChnId, pstBufInfo->stFrameData.u16Width, pstBufInfo->stFrameData.u16Height,
                pstBufInfo->stFrameData.u32BufSize);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (pstChnRes->pstNextChnRes && pstChnRes->pstNextChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
    {
        if (!pstChnRes->pstPrevChnRes)
        {
            pstDevRes->u16SubChannelMaxStride = pstBufInfo->stFrameData.u32Stride[0];
        }
        if (pstBufInfo->stFrameData.u32Stride[0] != pstDevRes->u16SubChannelMaxStride
            || pstBufInfo->stFrameData.u32Stride[0] != pstBufInfo->stFrameData.u32Stride[1])
        {
            DBG_WRN(1094, "output yuv stride[%u,%u] not equal to %u\n", pstBufInfo->stFrameData.u32Stride[0],
                    pstBufInfo->stFrameData.u32Stride[1], pstDevRes->u16SubChannelMaxStride);
        }
    }
    return s32Ret;
}

void MI_VENC_CORE_ReleaseFd(mi_sys_PollFile_t *c)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes;

    if (c)
    {
        pstChnRes = (MI_VENC_CORE_ChnRes_t *)c->private;
        if (pstChnRes && pstChnRes->pstPollFile)
        {
            pstChnRes->pstPollFile = NULL;
        }
    }
}

mi_sys_PollFlag_e MI_VENC_CORE_PollFdState(mi_sys_PollFile_t *c)
{
    mi_sys_PollFlag_e      ePollFlag = E_MI_COMMON_POLL_NOT_READY;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_U32                 u32RingBufUnreadCount = 0;

    if (!c)
    {
        DBG_ERR(1129, "PollFile_t is NULL\n");
        return E_MI_COMMON_POLL_NOT_READY;
    }
    pstChnRes = (MI_VENC_CORE_ChnRes_t *)c->private;
    if (!pstChnRes || !pstChnRes->pstPollFile)
    {
        return E_MI_COMMON_POLL_NOT_READY;
    }
    if (pstChnRes->b2PoolExistandSwitchedto2nd && pstChnRes->htmpRingPoolHandle)
    {
        g_miSysInternalApis.mi_sys_RingpoolGetRecordUnreadNum(pstChnRes->htmpRingPoolHandle, pstChnRes->u32ChnId, FALSE, &u32RingBufUnreadCount);
        if (u32RingBufUnreadCount)
        {
            ePollFlag = E_MI_COMMON_FRAME_READY_FOR_READ;
            goto EXIT;
        }
    }
    if (pstChnRes->hRingPoolHandle)
    {
        g_miSysInternalApis.mi_sys_RingpoolGetRecordUnreadNum(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, FALSE, &u32RingBufUnreadCount);
        if (u32RingBufUnreadCount)
        {
            ePollFlag = E_MI_COMMON_FRAME_READY_FOR_READ;
        }
    }

EXIT:
    if (ePollFlag == E_MI_COMMON_FRAME_READY_FOR_READ)
    {
        pstChnRes->u32PollReadyCnt++;
    }
    else
    {
        pstChnRes->u32PollFailCnt++;
    }
    return ePollFlag;
}

void MI_VENC_CORE_SetPollState(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (pstChnRes && pstChnRes->pstPollFile)
    {
        MI_COMMON_WakeUpClient(&pstChnRes->pstPollFile);
    }
}

static MI_S32 _MI_VENC_CORE_CalChnStdBufsize(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_U32 *pu32BufSize)
{
    MI_S32 s32Ret       = MI_SUCCESS;
    MI_U32 u32Ratio     = 2;
    MI_U32 u32PicWidth  = *pstChnRes->stCtx.pu32MaxW;
    MI_U32 u32PicHeight = *pstChnRes->stCtx.pu32MaxH;

    *pu32BufSize = u32PicWidth * u32PicHeight * 2 / 4;
    if (*pu32BufSize <= 640 * 480 / 2)
    {
        *pu32BufSize = *pu32BufSize * u32Ratio;
    }
    return s32Ret;
}

static MI_S32 _MI_VENC_CORE_CalChnBufsize(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                 s32Ret    = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (!pstChnRes->u32BufSize)
    {
        s32Ret = _MI_VENC_CORE_CalChnStdBufsize(pstChnRes, &pstChnRes->u32BufSize);
    }
    pstChnRes->u32BufSize = MI_VENC_MAX(pstChnRes->u32BufSize, MI_VENC_MIN_ES_BUF_SIZE);
    pstChnRes->u32BufSize = (pstChnRes->u32BufSize + MI_VENC_ES_BUF_ALIGN - 1) & ~(MI_VENC_ES_BUF_ALIGN - 1);
    MI_VENC_INFO(1230, "ms[%lld] dev%u chn%u u32BufSize:0x%x s32Ret:0x%x\n", MI_VENC_BOOT_TIME_MS(), pstChnRes->pstDevRes->u32DevId,
                 pstChnRes->u32ChnId, pstChnRes->u32BufSize, s32Ret);
    return s32Ret;
}

static MI_S32 _MI_VENC_CORE_SetBspRingBuffer(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_SYS_RINGPOOL_HANDLE hRingPoolHandle,
                                             MI_VENC_IMPL_Buffer_t *pstOutputEsRingBuf)
{
    mi_sys_RingPoolRecord_t stTotalSpace;
    MI_S32                  s32Ret;

    CamOsMemset(&stTotalSpace, 0, sizeof(stTotalSpace));
    s32Ret = g_miSysInternalApis.mi_sys_RingPoolGetRingPoolTotalSpace(hRingPoolHandle, &stTotalSpace);
    if (s32Ret == MI_SUCCESS)
    {
        pstOutputEsRingBuf->u64phyAddress   = stTotalSpace.PA;
        pstOutputEsRingBuf->pVirtualAddress = stTotalSpace.VA_In_Kernel;
        pstOutputEsRingBuf->u32Size         = stTotalSpace.u32Length;
        MI_VENC_KMSG(1248, "ms[%lld] dev%u chn%u bsp ring info: 0x%llx 0x%px 0x%x\n", MI_VENC_BOOT_TIME_MS(),
                     pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstOutputEsRingBuf->u64phyAddress,
                     pstOutputEsRingBuf->pVirtualAddress, pstOutputEsRingBuf->u32Size);
    }
    else
    {
        pstChnRes->pstDevRes->bBspRingEnable = FALSE;
        DBG_ERR(1255, "dev%u chn%u bsp ring alloc failed\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
    }
    return s32Ret;
}

static MI_S32 _MI_VENC_CORE_CalculateMinAllocSize(MI_VENC_CORE_ChnRes_t *pstChnRes, mi_sys_RingPoolConfig_t *pstRingPoolConfig)
{
    pstRingPoolConfig->u32MinAllocSize = MI_VENC_ES_MIN_ALLOC_SIZE;
    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_JPEGE && !pstChnRes->pstDevRes->bBspRingEnable)
    {
        pstRingPoolConfig->u32MinAllocSize =
            pstRingPoolConfig->u32SizeOfPool / MI_VENC_MAX(pstChnRes->u32MaxStrmCnt, MI_VENC_JPE_MIN_STREAM_CNT);
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_CreateRingPool(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                  s32Ret = MI_SUCCESS;
    mi_sys_RingPoolConfig_t stRingPoolConfig;
    char                    szBufName[32]     = {0};
    MI_VENC_CORE_ChnRes_t * pstChnRes         = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_U32                  u32PreloadBufSize = 0;

    if (VeChn == 0)
    {
        u32PreloadBufSize = pstChnRes->pstDevRes->u32Chn0PreloadBufSize;
    }
    else if (VeChn == 1)
    {
        u32PreloadBufSize = pstChnRes->pstDevRes->u32Chn1PreloadBufSize;
    }
    else if (VeChn == 2)
    {
        u32PreloadBufSize = pstChnRes->pstDevRes->u32Chn2PreloadBufSize;
    }
    _MI_VENC_CORE_CalChnBufsize(VeDev, VeChn);
    stRingPoolConfig.u32Alignment         = pstChnRes->pstDevRes->bBspRingEnable ? 16 : CamOsGetCacheLineSize();
    stRingPoolConfig.OnContentAvailable   = NULL;
    stRingPoolConfig.OnFreeSpaceAvailable = NULL;
    stRingPoolConfig.pDrvPrivateData      = NULL;
    stRingPoolConfig.u32RingPoolNum       = pstChnRes->pstDevRes->bBspRingEnable ? 1 : pstChnRes->u8MaxTaskCnt;
    stRingPoolConfig.bByFrame             = pstChnRes->stCtx.bByFrame;
    stRingPoolConfig.bNonIsrUsageOnly     = FALSE;
    if (!pstChnRes->hRingPoolHandle)
    {
        CamOsSnprintf(szBufName, sizeof(szBufName), "%s_%d_%d", "ven_es_out", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
        stRingPoolConfig.u32SizeOfPool = pstChnRes->u32BufSize;
        if ((pstChnRes->pstDevRes->s32PreloadChnFlag >> pstChnRes->u32ChnId) & 1)
        {
            if (!u32PreloadBufSize)
            {
                stRingPoolConfig.u32SizeOfPool = _MI_VENC_CORE_CalPreloadBufsize(pstChnRes);
                stRingPoolConfig.u32SizeOfPool =
                    MI_VENC_MAX(stRingPoolConfig.u32SizeOfPool, *pstChnRes->stCtx.pu32MaxW * *pstChnRes->stCtx.pu32MaxH / 6);
            }
            else
            {
                stRingPoolConfig.u32SizeOfPool = u32PreloadBufSize;
            }
            stRingPoolConfig.u32SizeOfPool = MI_VENC_MAX(stRingPoolConfig.u32SizeOfPool, MI_VENC_MIN_ES_BUF_SIZE);
            stRingPoolConfig.u32SizeOfPool = (stRingPoolConfig.u32SizeOfPool + MI_VENC_ES_BUF_ALIGN - 1) & ~(MI_VENC_ES_BUF_ALIGN - 1);
            CamOsSnprintf(szBufName, sizeof(szBufName), "%s_%d_%d", "ven_es_pre", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
            pstChnRes->u32MaxStrmCntPreload = pstChnRes->u32MaxStrmCnt;
        }
        stRingPoolConfig.u32SizeOfPool = MI_VENC_MAX(stRingPoolConfig.u32SizeOfPool, pstChnRes->u32BufSize);
        _MI_VENC_CORE_CalculateMinAllocSize(pstChnRes, &stRingPoolConfig);
        pstChnRes->u32MinAllocSize = stRingPoolConfig.u32MinAllocSize;
        s32Ret = g_miSysInternalApis.mi_sys_RingPoolCreate(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId, NULL, (MI_U8 *)szBufName,
                                                           &stRingPoolConfig, &pstChnRes->hRingPoolHandle);
        if (s32Ret)
        {
            return s32Ret;
        }
        if (pstChnRes->pstDevRes->bBspRingEnable && pstChnRes->hRingPoolHandle)
        {
            _MI_VENC_CORE_SetBspRingBuffer(pstChnRes, pstChnRes->hRingPoolHandle, &pstChnRes->stVencInternalBuf.stOutputEsRringBuf);
            pstChnRes->u64LastBspRingEndPhyAddr = pstChnRes->stVencInternalBuf.stOutputEsRringBuf.u64phyAddress;
        }
    }
    if (!pstChnRes->htmpRingPoolHandle && ((pstChnRes->pstDevRes->s32PreloadChnFlag >> pstChnRes->u32ChnId) & 1))
    {
        stRingPoolConfig.u32SizeOfPool = pstChnRes->u32BufSize;
        _MI_VENC_CORE_CalculateMinAllocSize(pstChnRes, &stRingPoolConfig);
        CamOsSnprintf(szBufName, sizeof(szBufName), "%s_%d_%d", "ven_es_out", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
        s32Ret = g_miSysInternalApis.mi_sys_RingPoolCreate(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId, NULL, (MI_U8 *)szBufName,
                                                           &stRingPoolConfig, &pstChnRes->htmpRingPoolHandle);
        if (s32Ret)
        {
            return s32Ret;
        }
        pstChnRes->pstDevRes->s32PreloadChnFlag -= 1 << pstChnRes->u32ChnId;
        if (pstChnRes->pstDevRes->bBspRingEnable && pstChnRes->htmpRingPoolHandle)
        {
            _MI_VENC_CORE_SetBspRingBuffer(pstChnRes, pstChnRes->htmpRingPoolHandle, &pstChnRes->stVencInternalBuf.stTmpOutputEsRringBuf);
        }
    }
    return MI_SUCCESS;
}

static MS_S32 _MI_VENC_CORE_MhalReleaseFrame(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_CORE_DevRes_t *pstDevRes,
                                             MI_VENC_IMPL_Buffer_t *pstBuffer)
{
    MI_S32                     s32Ret      = MI_SUCCESS;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb = pstDevRes->pstHalDevCb;

    if (pstHalDevCb->ReleaseFrame)
    {
        s32Ret = pstHalDevCb->ReleaseFrame(pstChnRes->hInst, pstBuffer);
        if (s32Ret)
        {
            DBG_ERR(1431, "dev%u chn%u ReleaseFrame 0x%llx 0x%x err:0x%x\n", pstDevRes->u32DevId, pstChnRes->u32ChnId,
                    pstBuffer->u64phyAddress, pstBuffer->u32Size, s32Ret);
            s32Ret = MI_ERR_VENC_UNDEFINED;
        }
    }
    return s32Ret;
}

MI_VENC_IMPL_Buffer_t *MI_VENC_CORE_GetBspRingBuffer(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, mi_sys_RingPoolRecord_t *pstRingPoolRecord)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_VENC_IMPL_Buffer_t *pstCurOutputEsRringBuf;

    if (pstRingPoolRecord->PA >= pstChnRes->stVencInternalBuf.stOutputEsRringBuf.u64phyAddress
        && pstRingPoolRecord->PA <= pstChnRes->stVencInternalBuf.stOutputEsRringBuf.u64phyAddress
                                        + pstChnRes->stVencInternalBuf.stOutputEsRringBuf.u32Size)
    {
        pstCurOutputEsRringBuf = &pstChnRes->stVencInternalBuf.stOutputEsRringBuf;
    }
    else
    {
        pstCurOutputEsRringBuf = &pstChnRes->stVencInternalBuf.stTmpOutputEsRringBuf;
    }
    return pstCurOutputEsRringBuf;
}

void MI_VENC_CORE_ReleaseBspRingBuffer(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, mi_sys_RingPoolRecord_t *pstRingPoolRecord)
{
    MI_VENC_IMPL_Buffer_t  stFrameBuf;
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    MI_VENC_CORE_GetBspRingBuffer(VeDev, VeChn, pstRingPoolRecord);
    CamOsMemset(&stFrameBuf, 0, sizeof(stFrameBuf));
    if (!pstChnRes->pstDevRes->bBspRingEnable)
    {
        return;
    }
    stFrameBuf.u64phyAddress = pstRingPoolRecord->PA;
    stFrameBuf.u32Size       = pstRingPoolRecord->u32Length;
    MI_VENC_INFO(1474, "ms[%lld] dev%u chn%u phyAddr[0x%llx] BufSize[0x%x] FrmNum: %u\n", MI_VENC_BOOT_TIME_MS(), VeDev, VeChn,
                 stFrameBuf.u64phyAddress, stFrameBuf.u32Size, pstChnRes->u32OutFrameCnt);
    if (_MI_VENC_CORE_MhalReleaseFrame(pstChnRes, pstChnRes->pstDevRes, &stFrameBuf) == MI_SUCCESS)
    {
        pstChnRes->bLastTaskBspRingOverflow = FALSE;
        pstChnRes->u32LastBufFullCnt        = pstChnRes->u32BufFullIsrCnt;
    }
}

void MI_VENC_CORE_ModifyAllUnreadRecordDrop(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_S32                 i;
    MI_SYS_RINGPOOL_HANDLE pstCurRingPoolHandle;

    for (i = 0; i < 2; i++)
    {
        if (i == 0)
        {
            pstCurRingPoolHandle = pstChnRes->b2PoolExistandSwitchedto2nd ? pstChnRes->htmpRingPoolHandle : pstChnRes->hRingPoolHandle;
        }
        else
        {
            if (!pstChnRes->b2PoolExistandSwitchedto2nd)
            {
                break;
            }
            pstCurRingPoolHandle = pstChnRes->hRingPoolHandle;
        }
        if (!pstCurRingPoolHandle)
        {
            continue;
        }
        g_miSysInternalApis.mi_sys_RingPoolModifyAllUnreadRecordStatus(pstCurRingPoolHandle, E_MI_SYS_RECORDSTATUS_DROP, FALSE);
    }
}

static MI_S32 _MI_VENC_CORE_DestroyRingPool(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_SYS_RINGPOOL_HANDLE *phRingPoolHandle)
{
    MI_S32                 s32Ret;
    MI_SYS_RINGPOOL_HANDLE hRingPoolHandle = *phRingPoolHandle;

    *phRingPoolHandle = NULL;
    MI_COMMON_WakeUpClient(&pstChnRes->pstPollFile);
    s32Ret = g_miSysInternalApis.mi_sys_RingPoolDestroy(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId, hRingPoolHandle);
    if (s32Ret)
    {
        DBG_ERR(1739, "mi_sys_RingPool_Destroy error %x\n", s32Ret);
    }
    return s32Ret;
}

void MI_VENC_CORE_ClearRingPoolRecords(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U8 u8OnlyDropFlag)
{
    MI_S32                  s32Ret;
    mi_sys_RingPoolRecord_t stRingPoolRecord;
    MI_VENC_CORE_ChnRes_t * pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_S32                  i;
    MI_SYS_RINGPOOL_HANDLE  pstCurRingPoolHandle;

    for (i = 0; i < 2; i++)
    {
        if (i == 0)
        {
            pstCurRingPoolHandle = pstChnRes->b2PoolExistandSwitchedto2nd ? pstChnRes->htmpRingPoolHandle : pstChnRes->hRingPoolHandle;
        }
        else
        {
            if (!pstChnRes->b2PoolExistandSwitchedto2nd)
            {
                continue;
            }
            pstCurRingPoolHandle = pstChnRes->hRingPoolHandle;
        }
        if (!pstCurRingPoolHandle)
        {
            continue;
        }
        while (1)
        {
            s32Ret = g_miSysInternalApis.mi_sys_RingPoolGetHeadRecordUnrelease(pstCurRingPoolHandle, VeChn, &stRingPoolRecord, FALSE, 0);
            if (s32Ret)
            {
                break;
            }
            if (u8OnlyDropFlag && stRingPoolRecord.eRecordStatus != E_MI_SYS_RECORDSTATUS_DROP)
            {
                break;
            }
            if (stRingPoolRecord.u64ExtFlags & 1)
            {
                pstChnRes->u32InternalRlsCnt++;
            }
            MI_VENC_CORE_ReleaseBspRingBuffer(VeDev, VeChn, &stRingPoolRecord);
            g_miSysInternalApis.mi_sys_RingPoolReleaseHeadRecord(pstCurRingPoolHandle, pstChnRes->u32ChnId, FALSE);
            pstChnRes->u32LeftStreamBytes -= MI_VENC_MIN(stRingPoolRecord.u32Length, pstChnRes->u32LeftStreamBytes);
        }
    }
    MI_VENC_CORE_PeekFreeTempRingPool(pstChnRes);
}

MI_S32 MI_VENC_CORE_PeekFreeTempRingPool(MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstChnRes->htmpRingPoolHandle && pstChnRes->b2PoolExistandSwitchedto2nd && pstChnRes->bPreLoadPoolIdle)
    {
        MI_U32 u32RingBufTotalCount = 0;

        g_miSysInternalApis.mi_sys_RingpoolGetRecordTotalNum(pstChnRes->htmpRingPoolHandle, pstChnRes->u32ChnId, FALSE, &u32RingBufTotalCount);
        if (!u32RingBufTotalCount)
        {
            s32Ret = _MI_VENC_CORE_DestroyRingPool(pstChnRes, &pstChnRes->htmpRingPoolHandle);
            pstChnRes->b2PoolExistandSwitchedto2nd = FALSE;
        }
    }
    return s32Ret;
}

MI_S32 MI_VENC_CORE_AllocCustMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_U8 u8AllocCustomerMap)
{
    MI_S32                         s32Ret        = MI_SUCCESS;
    MI_PHY                         phyAddr       = 0;
    char                           szBufName[32] = {0};
    MI_U8                          u8CustMapIdx;
    MI_VENC_IMPL_CustMap_t *       pstCustMap;
    MI_VENC_CORE_CustomerMapInfo_t stCustomerMapInfo;
    MI_VENC_CORE_VencRoiAres_t *   pstVencRoiAres = &pstChnRes->stUserDynamicParam.stUserRoi.stVencRoiAres;

    stCustomerMapInfo.u32PicWidth  = *pstChnRes->stCtx.pu32MaxW;
    stCustomerMapInfo.u32PicHeight = *pstChnRes->stCtx.pu32MaxH;
    MI_VENC_CORE_GetCustomMapSize(pstChnRes, &stCustomerMapInfo);
    if (stCustomerMapInfo.u32CustmapSize)
    {
        MI_U8 u8CustomerMapNumNeeded;

        if (u8AllocCustomerMap || pstVencRoiAres->u8CustomerQpMapEn || pstVencRoiAres->u8CustomerModeMapEn)
        {
            u8CustomerMapNumNeeded = 3;
        }
        else if (!pstVencRoiAres->u8SmartVcEn)
        {
            u8CustomerMapNumNeeded = 2;
        }
        else
        {
            u8CustomerMapNumNeeded = 4;
        }
        for (u8CustMapIdx = 0; u8CustMapIdx < u8CustomerMapNumNeeded; u8CustMapIdx++)
        {
            pstCustMap = &pstChnRes->stCustMap[u8CustMapIdx];
            if (!pstCustMap->phyAddr)
            {
                CamOsSnprintf(szBufName, sizeof(szBufName), "venc-map-%d-%d", pstChnRes->u32ChnId, u8CustMapIdx);
                s32Ret = g_miSysInternalApis.mi_sys_PrivateDevChnHeapAlloc(pstChnRes->pstDevRes->hMiDev, VeChn, NULL, (MI_U8 *)szBufName,
                                                                           stCustomerMapInfo.u32CustmapSize, &phyAddr, FALSE);
                if (s32Ret == MI_SUCCESS)
                {
                    pstCustMap->pVirAddr = g_miSysInternalApis.mi_sys_Vmap(phyAddr, stCustomerMapInfo.u32CustmapSize, FALSE);
                    if (!pstCustMap->pVirAddr)
                    {
                        g_miSysInternalApis.mi_sys_PrivateDevChnHeapFree(pstChnRes->pstDevRes->hMiDev, VeChn, phyAddr);
                        return MI_ERR_VENC_NOMEM;
                    }
                    pstCustMap->phyAddr  = phyAddr;
                    pstCustMap->u32Size  = stCustomerMapInfo.u32CustmapSize;
                    pstCustMap->eState   = E_MI_VENC_CUSTOM_MAP_BUFSTATE_IDLE;
                    CamOsMemset(pstCustMap->pVirAddr, 0x20, stCustomerMapInfo.u32CustmapSize);
                }
                else
                {
                    DBG_ERR(1672, "dev%u chn%u AllocChnHeap err:0x%x\n", VeDev, VeChn, s32Ret);
                    return s32Ret;
                }
            }
            MI_VENC_INFO(1676, "ms[%lld] idx[%u]: stAddr0x%px phyAddr0x%llx virAddr0x%px size0x%x\n", MI_VENC_BOOT_TIME_MS(), u8CustMapIdx,
                         pstCustMap, pstCustMap->phyAddr, pstCustMap->pVirAddr, pstCustMap->u32Size);
        }
    }
    else
    {
        DBG_ERR(1682, "dev%u chn%u type[%d] Get cust map size:%d\n", VeDev, VeChn, pstChnRes->eDevType, stCustomerMapInfo.u32CustmapSize);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
    }
    return s32Ret;
}

MI_S32 MI_VENC_CORE_FreeCustMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                 s32Ret = MI_SUCCESS;
    MI_U32                 u32CustMapIndex;
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    for (u32CustMapIndex = 0; u32CustMapIndex < MI_VENC_MAX_CUSTMAP_NUM; u32CustMapIndex++)
    {
        if (pstChnRes->stCustMap[u32CustMapIndex].pVirAddr)
        {
            g_miSysInternalApis.mi_sys_UnVmap(pstChnRes->stCustMap[u32CustMapIndex].pVirAddr);
            pstChnRes->stCustMap[u32CustMapIndex].pVirAddr = NULL;
        }
        if (pstChnRes->stCustMap[u32CustMapIndex].phyAddr)
        {
            s32Ret = g_miSysInternalApis.mi_sys_PrivateDevChnHeapFree(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId,
                                                                      pstChnRes->stCustMap[u32CustMapIndex].phyAddr);
            if (s32Ret)
            {
                DBG_ERR(1710, "dev%u chn%u FreeChnHeap err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                return s32Ret;
            }
        }
        pstChnRes->stCustMap[u32CustMapIndex].phyAddr = 0;
        pstChnRes->stCustMap[u32CustMapIndex].u32Size = 0;
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_FreeRingPool(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                 s32Ret    = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (!pstChnRes)
    {
        return s32Ret;
    }
    if (pstChnRes->hRingPoolHandle)
    {
        s32Ret = _MI_VENC_CORE_DestroyRingPool(pstChnRes, &pstChnRes->hRingPoolHandle);
    }
    if (pstChnRes->htmpRingPoolHandle)
    {
        s32Ret = _MI_VENC_CORE_DestroyRingPool(pstChnRes, &pstChnRes->htmpRingPoolHandle);
        pstChnRes->b2PoolExistandSwitchedto2nd = FALSE;
    }
    pstChnRes->u32MaxStrmCntPreload = -1;
    return s32Ret;
}

MI_S32 MI_VENC_CORE_AllocChnMemory(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (MI_VENC_CORE_IsJpegDevice(pstChnRes->pstDevRes->u32DevId))
    {
        char szBufName[32] = {0};

        pstChnRes->pstDevRes->pstHalDevCb->QueryBufSize(pstChnRes->hInst, &pstChnRes->stVencInternalBuf);
        if (pstChnRes->stVencInternalBuf.stChannelBuf.u32Size && !pstChnRes->stVencInternalBuf.stChannelBuf.u64phyAddress
            && !pstChnRes->stVencInternalBuf.stChannelBuf.pVirtualAddress)
        {
            CamOsSnprintf(szBufName, sizeof(szBufName), "jpe-alg%d", pstChnRes->u32ChnId);
            s32Ret = g_miSysInternalApis.mi_sys_PrivateDevChnHeapAlloc(
                pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId, NULL, (MI_U8 *)szBufName, pstChnRes->stVencInternalBuf.stChannelBuf.u32Size,
                &pstChnRes->stVencInternalBuf.stChannelBuf.u64phyAddress, FALSE);
            if (s32Ret)
            {
                DBG_ERR(1792, "dev%u chn%u AllocChnHeap %s err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, szBufName,
                        s32Ret);
                return s32Ret;
            }
            pstChnRes->stVencInternalBuf.stChannelBuf.pVirtualAddress = g_miSysInternalApis.mi_sys_Vmap(
                pstChnRes->stVencInternalBuf.stChannelBuf.u64phyAddress, pstChnRes->stVencInternalBuf.stChannelBuf.u32Size, TRUE);
            if (!pstChnRes->stVencInternalBuf.stChannelBuf.pVirtualAddress)
            {
                g_miSysInternalApis.mi_sys_PrivateDevChnHeapFree(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId,
                                                                 pstChnRes->stVencInternalBuf.stChannelBuf.u64phyAddress);
                pstChnRes->stVencInternalBuf.stChannelBuf.u64phyAddress = 0;
                DBG_ERR(1806, "dev%u chn%u null InternalBuf.pVirAddr\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
                return MI_ERR_VENC_NOTREADY;
            }
            MI_VENC_INFO(1811, "ms[%lld] dev%u chn%u InternalBuf:phyAddr[0x%llx] pVirAddr[%px] size[0x%x]\n", MI_VENC_BOOT_TIME_MS(),
                         pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->stVencInternalBuf.stChannelBuf.u64phyAddress,
                         pstChnRes->stVencInternalBuf.stChannelBuf.pVirtualAddress, pstChnRes->stVencInternalBuf.stChannelBuf.u32Size);
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_FreeChnMemory(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                 s32Ret    = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (!pstChnRes)
    {
        DBG_ERR(1830, "%s null ptr\n", "pstChnRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (MI_VENC_CORE_IsJpegDevice(pstChnRes->pstDevRes->u32DevId))
    {
        if (pstChnRes->stVencInternalBuf.stChannelBuf.pVirtualAddress)
        {
            MI_VENC_DRVCFG_MiSysVFlushInvCache(pstChnRes->stVencInternalBuf.stChannelBuf.pVirtualAddress,
                                               pstChnRes->stVencInternalBuf.stChannelBuf.u32Size);
            g_miSysInternalApis.mi_sys_UnVmap(pstChnRes->stVencInternalBuf.stChannelBuf.pVirtualAddress);
            pstChnRes->stVencInternalBuf.stChannelBuf.pVirtualAddress = NULL;
        }
        if (pstChnRes->stVencInternalBuf.stChannelBuf.u64phyAddress)
        {
            g_miSysInternalApis.mi_sys_PrivateDevChnHeapFree(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId,
                                                             pstChnRes->stVencInternalBuf.stChannelBuf.u64phyAddress);
            pstChnRes->stVencInternalBuf.stChannelBuf.u64phyAddress = 0;
        }
    }
    return s32Ret;
}

MI_S32 MI_VENC_CORE_GetResolution(MI_VENC_ChnAttr_t *pstAttr, MI_U32 *pu32PicWidth, MI_U32 *pu32PicHeight)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (!pstAttr || !pu32PicWidth || !pu32PicHeight)
    {
        return MI_ERR_VENC_NULL_PTR;
    }
    switch (pstAttr->stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            *pu32PicWidth  = pstAttr->stVeAttr.stAttrH264e.u32PicWidth;
            *pu32PicHeight = pstAttr->stVeAttr.stAttrH264e.u32PicHeight;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            *pu32PicWidth  = pstAttr->stVeAttr.stAttrH265e.u32PicWidth;
            *pu32PicHeight = pstAttr->stVeAttr.stAttrH265e.u32PicHeight;
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            *pu32PicWidth  = pstAttr->stVeAttr.stAttrJpeg.u32PicWidth;
            *pu32PicHeight = pstAttr->stVeAttr.stAttrJpeg.u32PicHeight;
            break;
        default:
            DBG_ERR(1878, "Unsupport eType:%u\n", pstAttr->stVeAttr.eType);
            s32Ret = MI_ERR_VENC_NOT_SUPPORT;
            break;
    }
    return s32Ret;
}

MI_S32 MI_VENC_CORE_ClearAttrIfResChange(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_BOOL bInternal)
{
    MI_S32                          s32Ret    = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t *         pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    int                             i;
    MI_VENC_IMPL_ParamSplit_t *     pstSplit;
    HAL_VENC_COMMON_IntraRefresh_t *pstFrameIntraFresh;
    MI_VENC_CropCfg_t *             pstCrop;
    MI_VENC_CORE_RoiAres_t *        pstRoiAresCfg;

    if (bInternal == TRUE)
    {
        pstSplit           = &pstChnRes->stSplit;
        pstFrameIntraFresh = &pstChnRes->stCoreFrameIntraFresh;
        pstCrop            = &pstChnRes->stCrop;
        pstRoiAresCfg      = &pstChnRes->stRoiAresCfg;
    }
    else
    {
        pstSplit           = &pstChnRes->stUserDynamicParam.stUserSplit;
        pstFrameIntraFresh = &pstChnRes->stUserDynamicParam.stUserFrameIntraFresh;
        pstCrop            = &pstChnRes->stUserDynamicParam.stUserCrop;
        pstRoiAresCfg      = &pstChnRes->stUserDynamicParam.stUserRoi;
    }
    if (MI_VENC_CORE_IsJpegDevice(pstChnRes->pstDevRes->u32DevId))
    {
        if (pstChnRes->stJpeUserParams.stJpeRstMarkerParams.u32RestartIntervalRowCount)
        {
            pstChnRes->u32SetParam |= MI_VENC_PARAM_RESTART_INTERVAL;
        }
        for (i = 0; i < 16; i++)
        {
            CamOsMemset(&pstRoiAresCfg->stJpeRoiAres.astRoiCfg[i], 0, sizeof(pstRoiAresCfg->stJpeRoiAres.astRoiCfg[i]));
            pstRoiAresCfg->stJpeRoiAres.astRoiCfg[i].u32Index = i;
            pstRoiAresCfg->stJpeRoiAres.u32RoiIndexNumberTobeSetFlag |= 1 << i;
        }
        pstRoiAresCfg->stJpeRoiAres.u32RoiIndexNumberEnableFlag = 0;
    }
    else
    {
        CamOsMemset(pstRoiAresCfg, 0, sizeof(MI_VENC_CORE_RoiAres_t));
        pstSplit->bSplitEnable     = FALSE;
        pstSplit->eSliceMode       = E_MI_ONE_SLICE;
        pstSplit->u32SliceRowCount = 0;
        pstSplit->bSliceIrqEnable  = FALSE;
        pstSplit->u8SliceNum       = 1;
        CamOsMemset(pstFrameIntraFresh, 0, sizeof(HAL_VENC_COMMON_IntraRefresh_t));
    }
    CamOsMemset(pstCrop, 0, sizeof(MI_VENC_CropCfg_t));
    return s32Ret;
}

MI_S32 MI_VENC_CORE_CheckResolution(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U16 u16Width, MI_U16 u16Height)
{
    MI_S32                 s32Ret = MI_SUCCESS;
    MI_VENC_ChnAttr_t *    pstAttr;
    MI_VENC_ChnAttr_t      stChnAttr;
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    pstAttr = &pstChnRes->stChnAttr;
    CamOsMemcpy(&stChnAttr, pstAttr, sizeof(MI_VENC_ChnAttr_t));
    s32Ret = MI_VENC_CORE_SetResolution(&stChnAttr, u16Width, u16Height);
    if (s32Ret)
    {
        DBG_ERR(1965, "dev%u chn%u unable to set resolution\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    s32Ret = MI_VENC_CORE_ValidateResolution(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, &stChnAttr);
    if (s32Ret)
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    return s32Ret;
}

static void _MI_VENC_CORE_UpdateBspRingInfo(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_IMPL_Buffer_t *pstOutputEsRringBuf,
                                            MI_VENC_CORE_TaskInfo_t *pstTaskInfo, MI_U64 phyCurrOutBuf, MI_U32 u32CurrOutBufSize,
                                            MI_BOOL bFromISR, MI_BOOL bSliceClose, MI_BOOL bDrop, MI_U8 u8PicQp, MI_BOOL bContentClosed)
{
    MI_U64 u64CurrentPtsUs = 0;
    MI_S32 s32Ret          = MI_SUCCESS;

    if (!u32CurrOutBufSize || phyCurrOutBuf < pstOutputEsRringBuf->u64phyAddress
        || phyCurrOutBuf >= pstOutputEsRringBuf->u64phyAddress + pstOutputEsRringBuf->u32Size)
    {
        DBG_ERR(1991, "dev%u chn%u CurrOutBuf: 0x%llx u64phyAddress:0x%llx CurrOutBufSize: 0x%x PoolSize: 0x%x\n",
                pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, phyCurrOutBuf, pstOutputEsRringBuf->u64phyAddress, u32CurrOutBufSize,
                pstOutputEsRringBuf->u32Size);
        MI_SYS_PROC_BugOn(1995);
        return;
    }
    if (bFromISR && pstTaskInfo->stNextFreeSpace.u64Pts == (MI_U64)-1)
    {
        g_miSysInternalApis.mi_sys_GetCurPts(&u64CurrentPtsUs);
        pstTaskInfo->stNextFreeSpace.u64Pts = u64CurrentPtsUs;
    }
    pstTaskInfo->stNextFreeSpace.eRecordStatus = bDrop ? E_MI_SYS_RECORDSTATUS_DROP : E_MI_SYS_RECORDSTATUS_NORMAL;
    if (phyCurrOutBuf + u32CurrOutBufSize > pstOutputEsRringBuf->u64phyAddress + pstOutputEsRringBuf->u32Size)
    {
        mi_sys_RingPoolRecord_t stTailSpace;

        CamOsMemcpy(&stTailSpace, &pstTaskInfo->stNextFreeSpace, sizeof(mi_sys_RingPoolRecord_t));
        stTailSpace.PA           = phyCurrOutBuf;
        stTailSpace.VA_In_Kernel = (char *)pstOutputEsRringBuf->pVirtualAddress + (phyCurrOutBuf - pstOutputEsRringBuf->u64phyAddress);
        stTailSpace.u32Length    = pstOutputEsRringBuf->u64phyAddress + pstOutputEsRringBuf->u32Size - phyCurrOutBuf;
        if (bFromISR)
        {
            stTailSpace.u8PicQP = u8PicQp;
            g_miSysInternalApis.mi_sys_GetCurPts(&u64CurrentPtsUs);
            stTailSpace.u64Pts = stTailSpace.u64Pts == (MI_U64)-1 ? u64CurrentPtsUs : stTailSpace.u64Pts;
        }
        else
        {
            stTailSpace.u64ExtFlags &= ~0x81ULL;
        }
        s32Ret = g_miSysInternalApis.mi_sys_RingPoolAppendTailContentTailRecord(pstTaskInfo->handle, pstChnRes->u32ChnId, bFromISR, FALSE,
                                                                                FALSE, &stTailSpace);
        if (s32Ret)
        {
            DBG_ERR(2040, "AppendTailContentTailRecord error %x\n", s32Ret);
        }
        pstTaskInfo->stNextFreeSpace.PA           = pstOutputEsRringBuf->u64phyAddress;
        pstTaskInfo->stNextFreeSpace.VA_In_Kernel = pstOutputEsRringBuf->pVirtualAddress;
        pstTaskInfo->stNextFreeSpace.u32Length    = u32CurrOutBufSize - stTailSpace.u32Length;
    }
    else
    {
        pstTaskInfo->stNextFreeSpace.PA = phyCurrOutBuf;
        pstTaskInfo->stNextFreeSpace.VA_In_Kernel =
            (char *)pstOutputEsRringBuf->pVirtualAddress + (phyCurrOutBuf - pstOutputEsRringBuf->u64phyAddress);
        pstTaskInfo->stNextFreeSpace.u32Length = u32CurrOutBufSize;
    }
    s32Ret = g_miSysInternalApis.mi_sys_RingPoolAppendTailContentTailRecord(pstTaskInfo->handle, pstChnRes->u32ChnId, bFromISR,
                                                                            bContentClosed, bSliceClose, &pstTaskInfo->stNextFreeSpace);
    if (s32Ret)
    {
        DBG_ERR(2059, "AppendTailContentTailRecord error %x\n", s32Ret);
    }
    pstChnRes->u64LastBspRingEndPhyAddr = pstTaskInfo->stNextFreeSpace.PA + pstTaskInfo->stNextFreeSpace.u32Length;
    MI_VENC_INFO(2063,
                 "ms[%lld] dev%u chn%u TaskInfo 0x%px CurrOutBuf 0x%llx CurrOutBufSize 0x%x FrameNum %u "
                 "pstChnRes->u64LastBspRingEndPhyAddr %llx\n",
                 MI_VENC_BOOT_TIME_MS(), pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo, phyCurrOutBuf, u32CurrOutBufSize,
                 pstChnRes->u32OutFrameCnt, pstChnRes->u64LastBspRingEndPhyAddr);
}

void MI_VENC_CORE_RecordBspRingInfo(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_CORE_TaskInfo_t *pstTaskInfo,
                                    MI_VENC_IMPL_EncResult_t *pstEncResult, MI_VENC_IMPL_Status_t *pstStatus, MI_BOOL bFromISR,
                                    MI_BOOL bSliceClose, MI_BOOL bDrop)
{
    MI_U64                 phyCurrOutBuf;
    MI_U32                 u32CurrOutBufSize;
    MI_U8                  u8PicQp;
    MI_VENC_IMPL_Buffer_t *pstOutputEsRringBuf = &pstTaskInfo->stOutputEsRringBuf;

    if ((bFromISR && !pstStatus) || (!bFromISR && !pstEncResult))
    {
        DBG_ERR(2081, "status null pointer\n");
        CamOsCallStack();
        return;
    }
    if (bFromISR)
    {
        phyCurrOutBuf     = pstStatus->phyCurrOutBuf;
        u32CurrOutBufSize = pstStatus->u32CurrOutBufSize;
        u8PicQp           = pstStatus->u8PicQp;
    }
    else
    {
        phyCurrOutBuf     = pstEncResult->phyOutputBuf;
        u32CurrOutBufSize = pstEncResult->u32OutputBufUsed - pstTaskInfo->u32HasEncodeSize;
        u8PicQp           = pstEncResult->stFrameInfo.u8PicQp;
    }
    pstOutputEsRringBuf = &pstTaskInfo->stOutputEsRringBuf;
    _MI_VENC_CORE_UpdateBspRingInfo(pstChnRes, pstOutputEsRringBuf, pstTaskInfo, phyCurrOutBuf, u32CurrOutBufSize, bFromISR, bSliceClose,
                                    bDrop, u8PicQp, !bFromISR);
}

void MI_VENC_CORE_DropBspRingRecord(MI_VENC_CORE_DevRes_t *pstDevRes, MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_CORE_TaskInfo_t *pstTaskInfo,
                                    MI_VENC_IMPL_EncResult_t *pstEncResult)
{
    MI_U32 u32RingBufTotalCount = 0;

    if (!pstDevRes->bBspRingEnable)
    {
        return;
    }
    g_miSysInternalApis.mi_sys_RingpoolGetRecordTotalNum(pstTaskInfo->handle, pstChnRes->u32ChnId, FALSE, &u32RingBufTotalCount);
    if (!u32RingBufTotalCount)
    {
        MI_VENC_IMPL_Buffer_t stFrameBuffer;

        CamOsMemset(&stFrameBuffer, 0, sizeof(stFrameBuffer));
        stFrameBuffer.u64phyAddress   = pstEncResult->phyOutputBuf;
        stFrameBuffer.pVirtualAddress = (char *)pstTaskInfo->stOutputEsRringBuf.pVirtualAddress
                                        + (stFrameBuffer.u64phyAddress - pstTaskInfo->stOutputEsRringBuf.u64phyAddress);
        stFrameBuffer.u32Size = pstEncResult->u32OutputBufUsed - pstTaskInfo->u32HasEncodeSize;
        _MI_VENC_CORE_MhalReleaseFrame(pstChnRes, pstDevRes, &stFrameBuffer);
    }
    else
    {
        MI_VENC_CORE_RecordBspRingInfo(pstChnRes, pstTaskInfo, pstEncResult, NULL, FALSE, FALSE, TRUE);
    }
}

void MI_VENC_CORE_ProcessTaskDone(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                  MI_VENC_IMPL_EncResult_t *pstEncResult)
{
    MI_S32                   s32Ret = MI_SUCCESS, s32Idx;
    MI_VENC_CORE_DevRes_t *  pstDevRes;
    MI_U32                   u32CurEncodeSize;
    MI_VENC_CORE_TaskInfo_t *pstTaskInfo;
    MI_VENC_CORE_ChnRes_t *  pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    pstTaskInfo      = CAM_OS_LIST_FIRST_ENTRY(&pstChnRes->list_head_task_info, MI_VENC_CORE_TaskInfo_t, list_entry_task_info);
    u32CurEncodeSize = pstEncResult->u32OutputBufUsed - pstTaskInfo->u32HasEncodeSize;
    if (pstEncResult->u32OutputBufUsed <= pstTaskInfo->u32HasEncodeSize
        || (!pstChnRes->pstDevRes->bBspRingEnable && pstTaskInfo->stNextFreeSpace.u32Length < u32CurEncodeSize))
    {
        DBG_ERR(2149,
                "dev%u chn%u SeqNum[%llu] eRefType[%u] OutputBufUsed[0x%x] HasEncodeSize[0x%x] CurEncodeSize[0x%x] BufSize[0x%x]\n",
                pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->u64SeqNum, pstEncResult->stFrameInfo.eRefType,
                pstEncResult->u32OutputBufUsed, pstTaskInfo->u32HasEncodeSize, u32CurEncodeSize, pstTaskInfo->stNextFreeSpace.u32Length);
        return;
    }
    pstDevRes = pstChnRes->pstDevRes;
    MI_VENC_INFO(2158,
                 "ms[%lld] dev%u chn%u u64SeqNum[%llu] eRefType[%u] u32OutputBufUsed[0x%x] u32HasEncodeSize[0x%x] "
                 "u32CurEncodeSize[0x%x] u32BufSize[0x%x]\n",
                 MI_VENC_BOOT_TIME_MS(), pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->u64SeqNum,
                 pstEncResult->stFrameInfo.eRefType, pstEncResult->u32OutputBufUsed, pstTaskInfo->u32HasEncodeSize, u32CurEncodeSize,
                 pstTaskInfo->stNextFreeSpace.u32Length);
    pstTaskInfo->stNextFreeSpace.u64ExtFlags |= pstEncResult->stFrameInfo.eRefType << 4;
    pstTaskInfo->stNextFreeSpace.u32Length = u32CurEncodeSize;
    pstTaskInfo->stNextFreeSpace.u64ExtFlags &= ~0x81ULL;
    pstTaskInfo->stNextFreeSpace.u64ExtFlags |= 1;
    pstTaskInfo->stNextFreeSpace.u64Pts = pstTaskInfo->u64Pts == (MI_U64)-1 ? pstDevRes->last_wakeup_event_US : pstTaskInfo->u64Pts;
    if (pstTaskInfo->u64Pts == (MI_U64)-1 && pstChnRes->u64LastFramePts == pstTaskInfo->stNextFreeSpace.u64Pts)
    {
        g_miSysInternalApis.mi_sys_GetCurPts(&pstTaskInfo->stNextFreeSpace.u64Pts);
    }
    if (pstChnRes->stCtx.bByFrame == TRUE)
    {
        mi_sys_ModParaInfoArray_t stModParaInfoArray = {0};

        if (pstInputTask->pastInputPortBufInfo[0]
            && g_miSysInternalApis.mi_sys_GetModParaInfoArray(pstInputTask->pastInputPortBufInfo[0], &stModParaInfoArray) == MI_SUCCESS)
        {
            pstTaskInfo->stNextFreeSpace.u64Pts = stModParaInfoArray.u64FrameStartPts == (MI_U64)-1 ? pstTaskInfo->stNextFreeSpace.u64Pts
                                                                                                   : stModParaInfoArray.u64FrameStartPts;
        }
    }
    pstTaskInfo->stNextFreeSpace.u8PicQP   = pstEncResult->stFrameInfo.u8PicQp;
    pstTaskInfo->stNextFreeSpace.s32PocNum = pstEncResult->stFrameInfo.s32Poc;
    if (pstEncResult->stFrameInfo.u32Gradient != MI_VENC_DEFAULT_GRADIENT)
    {
        pstTaskInfo->stNextFreeSpace.u32Gradient = pstEncResult->stFrameInfo.u32Gradient;
    }
    else if (pstTaskInfo->stNextFreeSpace.u32Gradient != MI_VENC_DEFAULT_GRADIENT)
    {
        pstTaskInfo->stNextFreeSpace.u32Gradient = pstTaskInfo->stNextFreeSpace.u32Gradient >> 6;
    }
    pstTaskInfo->stNextFreeSpace.u8MdInfoSadRangeNum = MI_VENC_MIN(pstEncResult->stFrameInfo.u8MdInfoSadRangeNum, 16);
    pstTaskInfo->stNextFreeSpace.u32SkipCount        = pstEncResult->stFrameInfo.u32SkipCount;
    pstTaskInfo->stNextFreeSpace.u32Mse              = pstEncResult->stFrameInfo.u32MseMul16;
    for (s32Idx = 0; s32Idx < pstTaskInfo->stNextFreeSpace.u8MdInfoSadRangeNum; s32Idx++)
    {
        pstTaskInfo->stNextFreeSpace.u16SadRangeRatio[s32Idx] = pstEncResult->stFrameInfo.u16SadResult[s32Idx];
    }
    MI_VENC_INFO(2212, "ms[%lld] dev%u chn%u u32Gradient:%d u8MdInfoSadRangeNum:%d, u32SkipCount:%d u32MseMul16:%d\n", MI_VENC_BOOT_TIME_MS(),
                 VeDev, VeChn, pstEncResult->stFrameInfo.u32Gradient, pstEncResult->stFrameInfo.u8MdInfoSadRangeNum,
                 pstEncResult->stFrameInfo.u32SkipCount, pstEncResult->stFrameInfo.u32MseMul16);
    pstChnRes->u64LastFramePts = pstTaskInfo->stNextFreeSpace.u64Pts;
    pstChnRes->u8LastQp        = pstEncResult->stFrameInfo.u8PicQp;
    if (pstEncResult->stFrameInfo.eRefType == E_MI_VENC_IMPL_REF_TYPE_BASE_IDR)
    {
        MI_VENC_DEBUG_SetStartDumpOut(pstDevRes->u32DevId, pstChnRes->u32ChnId);
    }
    MI_VENC_DEBUG_DumpOutputBuf(pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo, pstEncResult, pstDevRes->bBspRingEnable);
    if (pstTaskInfo->bOutputEs)
    {
        if (pstDevRes->bBspRingEnable)
        {
            MI_VENC_CORE_RecordBspRingInfo(pstChnRes, pstTaskInfo, pstEncResult, NULL, FALSE, TRUE, FALSE);
        }
        else
        {
            s32Ret = g_miSysInternalApis.mi_sys_RingPoolAppendTailContentTailRecord(pstTaskInfo->handle, pstChnRes->u32ChnId, FALSE, TRUE,
                                                                                    TRUE, &pstTaskInfo->stNextFreeSpace);
            if (s32Ret)
            {
                DBG_ERR(2240, "AppendTailContentTailRecord error %x\n", s32Ret);
            }
        }
    }
    MI_VENC_CORE_SetPollState(pstDevRes->u32DevId, pstChnRes->u32ChnId);
    pstTaskInfo->u32HasEncodeSize = 0;
    pstChnRes->u64SeqNum++;
    pstChnRes->u32LeftStreamBytes += pstEncResult->u32OutputBufUsed;
}

void MI_VENC_CORE_ResetChnRes(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    pstChnRes->bCreate = FALSE;
}

void MI_VENC_CORE_WorkerThreadTimeoutMonitor(void *data)
{
    MI_VENC_CORE_DevRes_t *pstDevRes = (MI_VENC_CORE_DevRes_t *)data;

    g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstDevRes->hMiDev, 0, -1, FALSE);
}

MI_VENC_CORE_TaskInfo_t *MI_VENC_CORE_GetFreeTaskInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_U32                   u32TaskIndex;
    MI_VENC_CORE_TaskInfo_t *pstTaskInfo = NULL;
    MI_VENC_CORE_ChnRes_t *  pstChnRes   = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    for (u32TaskIndex = 0; u32TaskIndex < pstChnRes->u8MaxTaskCnt; u32TaskIndex++)
    {
        pstTaskInfo = &pstChnRes->pstTaskInfoPool[u32TaskIndex];
        if (!pstTaskInfo->bUsed)
        {
            CamOsMemset(pstTaskInfo, 0, sizeof(MI_VENC_CORE_TaskInfo_t));
            CAM_OS_INIT_LIST_HEAD(&pstTaskInfo->list_entry_task_info);
            CAM_OS_INIT_LIST_HEAD(&pstTaskInfo->list_entry_task_info_of_device);
            pstTaskInfo->bUsed            = TRUE;
            pstTaskInfo->u8EntryIdx       = u32TaskIndex;
            pstTaskInfo->pstRgnRegInitBuf = &pstChnRes->stVencInternalBuf.stRgnRegInitBuf[u32TaskIndex];
            break;
        }
    }
    if (u32TaskIndex == pstChnRes->u8MaxTaskCnt)
    {
        MI_SYS_PROC_BugOn(2308);
    }
    return pstTaskInfo;
}

void MI_VENC_CORE_PutTaskInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_TaskInfo_t *pstTaskInfo)
{
    MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (pstTaskInfo)
    {
        CAM_OS_LIST_DEL(&pstTaskInfo->list_entry_task_info);
        CAM_OS_LIST_DEL(&pstTaskInfo->list_entry_task_info_of_device);
        pstTaskInfo->bUsed = FALSE;
    }
}

void MI_VENC_CORE_AddTaskInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_TaskInfo_t *pstTaskInfo)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    CAM_OS_LIST_ADD_TAIL(&pstTaskInfo->list_entry_task_info, &pstChnRes->list_head_task_info);
    CAM_OS_LIST_ADD_TAIL(&pstTaskInfo->list_entry_task_info_of_device, &pstChnRes->pstDevRes->list_head_task_info_of_device);
}

MI_S32 MI_VENC_CORE_SetInputPortSideBindMsg(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_SYS_BindType_e eBindType)
{
    MI_S32                 s32Ret = MI_SUCCESS;
    MI_U8                  u8Align422W, u8Align422H;
    MI_U8                  u8AlignW, u8AlignH;
    MI_VENC_CORE_DevRes_t *pstDevRes;
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (!pstChnRes || !pstChnRes->pstDevRes)
    {
        DBG_ERR(2345, "null pointer error, pstChnRes:%px\n", pstChnRes);
        return MI_ERR_VENC_NULL_PTR;
    }
    pstDevRes = pstChnRes->pstDevRes;
    u8AlignW    = pstDevRes->stAlign.u32AlignW;
    u8AlignH    = pstDevRes->stAlign.u32AlignH;
    u8Align422W = pstDevRes->stAlign.u32AlignW;
    u8Align422H = pstDevRes->stAlign.u32AlignH;
    if (MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId))
    {
        u8AlignH    = pstDevRes->stAlign.u32AlighRingH420;
        u8Align422H = pstDevRes->stAlign.u32AlighRingH422;
    }
    pstChnRes->u64BuffAlign = (3ULL << 60) | ((MI_U64)pstChnRes->u8AlignBufW << 40) | ((MI_U64)pstChnRes->u8AlignBufH << 32)
                              | ((MI_U64)u8Align422W << 24) | ((MI_U64)u8Align422H << 16) | ((MI_U64)u8AlignW << 8) | u8AlignH;
    g_miSysInternalApis.mi_sys_SetInputPortSidebandMsg(pstDevRes->hMiDev, VeChn, 0, 0, pstChnRes->u64BuffAlign);
    MI_VENC_INFO(2368, "ms[%lld] dev%u chn%u u8AlignBuffW:%u u8AlignBuffH:%u u8AlignBuff422W:%u u8AlignBuff422H:%u u64Msg:0x%llx\n",
                 MI_VENC_BOOT_TIME_MS(), pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, u8AlignW, u8AlignH, u8Align422W, u8Align422H,
                 pstChnRes->u64BuffAlign);
    return s32Ret;
}

MI_S32 MI_VENC_CORE_SetInputPortBufExtConf(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_SYS_BindType_e eBindType)
{
    MI_S32                       s32Ret = MI_SUCCESS;
    MI_VENC_CORE_DevRes_t *      pstDevRes;
    MI_SYS_FrameBufExtraConfig_t stVencInputAlignment;
    MI_VENC_CORE_ChnRes_t *      pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (!pstChnRes || !pstChnRes->pstDevRes)
    {
        DBG_ERR(2384, "null pointer error, pstChnRes:%px\n", pstChnRes);
        return MI_ERR_VENC_NULL_PTR;
    }
    pstDevRes = pstChnRes->pstDevRes;
    CamOsMemset(&stVencInputAlignment, 0, sizeof(stVencInputAlignment));
    if (MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId))
    {
        if (eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            stVencInputAlignment.u16BufHAlignment =
                MI_VENC_MAX(pstDevRes->stAlign.stInputRing422.u32AlignBufW * 2, pstDevRes->stAlign.stInputRing420.u32AlignBufW);
            stVencInputAlignment.u16BufVAlignment =
                MI_VENC_MAX(pstDevRes->stAlign.stInputRing420.u32AlignBufH, pstDevRes->stAlign.stInputRing422.u32AlignBufH);
            stVencInputAlignment.u16BufCompressAlignment = stVencInputAlignment.u16BufHAlignment;
        }
        else
        {
            stVencInputAlignment.u16BufHAlignment =
                MI_VENC_MAX(pstDevRes->stAlign.stInputFrame422.u32AlignBufW * 2, pstDevRes->stAlign.stInputFrame420.u32AlignBufW);
            stVencInputAlignment.u16BufVAlignment =
                MI_VENC_MAX(pstDevRes->stAlign.stInputFrame420.u32AlignBufH, pstDevRes->stAlign.stInputFrame422.u32AlignBufH);
            stVencInputAlignment.u16BufCompressAlignment = stVencInputAlignment.u16BufHAlignment;
        }
    }
    else if ((eBindType == E_MI_SYS_BIND_TYPE_REALTIME || eBindType == E_MI_SYS_BIND_TYPE_HW_RING) && !pstChnRes->pstPrevChnRes)
    {
        stVencInputAlignment.u16BufHAlignment = pstDevRes->stAlign.stInputRing420.u32AlignBufW;
        stVencInputAlignment.u16BufVAlignment = pstDevRes->stAlign.stInputRing420.u32AlignBufH;
        stVencInputAlignment.u16BufCompressAlignment = stVencInputAlignment.u16BufHAlignment;
    }
    else
    {
        stVencInputAlignment.u16BufHAlignment = pstDevRes->stAlign.stInputFrame420.u32AlignBufW;
        stVencInputAlignment.u16BufVAlignment = pstDevRes->stAlign.stInputFrame420.u32AlignBufH;
        stVencInputAlignment.u16BufCompressAlignment = stVencInputAlignment.u16BufHAlignment;
    }
    if (pstDevRes->stExtraCaps.bNeedPadding)
    {
        stVencInputAlignment.bClearPadding = TRUE;
    }
    stVencInputAlignment.u16BufChromaAlignment   = 1;
    s32Ret = g_miSysInternalApis.mi_sys_SetInputPortBufExtConf(pstDevRes->hMiDev, pstChnRes->u32ChnId, 0, 0, &stVencInputAlignment);
    if (s32Ret)
    {
        DBG_ERR(2462, "dev%u chn%u set BufExtConf err:0x%x\n", pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
    }
    pstChnRes->u8AlignBufW = stVencInputAlignment.u16BufHAlignment;
    pstChnRes->u8AlignBufH = stVencInputAlignment.u16BufVAlignment;
    MI_VENC_INFO(2469,
                 "ms[%lld] dev%u chn%u u16BufHAlignment:%u u16BufVAlignment:%u bClearPadding:%u u16BufChromaAlignment:%u "
                 "u64BuffAlign:0x%llx\n",
                 MI_VENC_BOOT_TIME_MS(), VeDev, VeChn, stVencInputAlignment.u16BufHAlignment, stVencInputAlignment.u16BufVAlignment,
                 stVencInputAlignment.bClearPadding, stVencInputAlignment.u16BufChromaAlignment, pstChnRes->u64BuffAlign);
    return s32Ret;
}

MI_S32 MI_VENC_CORE_SetRestartInterval(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32                     s32Ret    = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t *    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb;

    if (pstAttr->stVeAttr.eType == E_MI_VENC_MODTYPE_JPEGE)
    {
        MI_U32 u32CropWidth  = pstChnRes->stCtx.u32EncW;
        MI_U32 u32CropHeight = pstChnRes->stCtx.u32EncH;

        pstHalDevCb = pstChnRes->pstDevRes->pstHalDevCb;
        if (pstAttr->stVeAttr.stAttrJpeg.u32RestartMakerPerRowCnt
            && pstAttr->stVeAttr.stAttrJpeg.u32RestartMakerPerRowCnt < (u32CropHeight + 15) / 16)
        {
            pstChnRes->stJpeUserParams.stJpeRstMarkerParams.u32RestartIntervalRowCount =
                pstAttr->stVeAttr.stAttrJpeg.u32RestartMakerPerRowCnt;
            pstChnRes->stJpeUserParams.stJpeRstMarkerParams.u8RstIrqEnable = pstChnRes->stCtx.bByFrame ? FALSE : TRUE;
            pstChnRes->stJpeUserParams.stJpeRstMarkerParams.u32RestartInterval =
                pstChnRes->stJpeUserParams.stJpeRstMarkerParams.u32RestartIntervalRowCount * ((u32CropWidth + 15) / 16);
        }
        else
        {
            DBG_WRN(2504, "Restart Interval Invalid Force disbale rowCount %d %dx%d\n",
                    pstAttr->stVeAttr.stAttrJpeg.u32RestartMakerPerRowCnt, u32CropWidth, u32CropHeight);
            CamOsMemset(&pstChnRes->stJpeUserParams.stJpeRstMarkerParams, 0, sizeof(HAL_JPE_DEFS_RstMarkerParams_t));
        }
        if (pstHalDevCb->SetRestartInterval)
        {
            s32Ret = pstHalDevCb->SetRestartInterval(pstChnRes->hInst, &pstChnRes->stJpeUserParams);
            if (s32Ret)
            {
                DBG_ERR(2515, "dev%u chn%u set jpeg restart interval err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
        pstChnRes->u32SliceRowCnt = pstChnRes->stJpeUserParams.stJpeRstMarkerParams.u32RestartIntervalRowCount;
        pstChnRes->bSetSlice      = TRUE;
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_ConfigVeAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32                 s32Ret    = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (!pstChnRes)
    {
        DBG_ERR(2537, "%s null ptr\n", "pstChnRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstChnRes->u32SetParam |= MI_VENC_PARAM_STREAM;
    pstChnRes->u32SetParam |= MI_VENC_PARAM_RESOLUTION;
    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
    {
        pstChnRes->u32SetParam |= MI_VENC_PARAM_H264_PROFILE;
    }
    if (pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32RestartMakerPerRowCnt)
    {
        pstChnRes->u32SetParam |= MI_VENC_PARAM_RESTART_INTERVAL;
    }
    return s32Ret;
}

static MI_S32 _MI_VENC_CORE_ConfigRcAttr(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32                     s32Ret;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb;

    if (!pstChnRes)
    {
        DBG_ERR(2558, "%s null ptr\n", "pstChnRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!pstAttr)
    {
        DBG_ERR(2559, "%s null ptr\n", "pstAttr");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstHalDevCb = pstChnRes->pstDevRes->pstHalDevCb;
    if (pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_JPEGE)
    {
        if (pstHalDevCb->SetVencParamRc)
        {
            s32Ret = pstHalDevCb->SetVencParamRc(pstChnRes->hInst, &pstChnRes->stVencRcParam);
            if (s32Ret)
            {
                DBG_ERR(2570, "dev%u chn%u set RC err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
    }
    else
    {
        if (pstHalDevCb->SetJpeParamRc)
        {
            s32Ret = pstHalDevCb->SetJpeParamRc(pstChnRes->hInst, &pstChnRes->stJpeUserParams);
            if (s32Ret)
            {
                DBG_ERR(2582, "dev%u chn%u set RC err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_ConfigInstance(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32                 s32Ret    = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (!pstChnRes)
    {
        DBG_ERR(2596, "%s null ptr\n", "pstChnRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!pstAttr)
    {
        DBG_ERR(2597, "%s null ptr\n", "pstAttr");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstChnRes->u32SetParam |= MI_VENC_PARAM_STREAM;
    pstChnRes->u32SetParam |= MI_VENC_PARAM_RESOLUTION;
    pstChnRes->u32SetParam |= MI_VENC_PARAM_RC_ATTR;
    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
    {
        pstChnRes->u32SetParam |= MI_VENC_PARAM_H264_PROFILE;
    }
    if (pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32RestartMakerPerRowCnt)
    {
        pstChnRes->u32SetParam |= MI_VENC_PARAM_RESTART_INTERVAL;
    }
    if (pstChnRes->u8JpeIfbcEnable)
    {
        pstChnRes->u32SetParam |= MI_VENC_PARAM_IFBC;
    }
    return s32Ret;
}

MI_S32 MI_VENC_CORE_SetJpeRoiCfg(MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_S32                      s32Ret;
    MI_VENC_DRVCFG_HalDevCb_t * pstHalDevCb   = pstChnRes->pstDevRes->pstHalDevCb;
    MI_VENC_CORE_JpeRoiAres_t * pstJpeRoiAres = &pstChnRes->stRoiAresCfg.stJpeRoiAres;
    MI_U32                      u32Index;

    for (u32Index = 0; u32Index < 16; u32Index++)
    {
        if (pstJpeRoiAres->u32RoiIndexNumberTobeSetFlag & (1 << u32Index))
        {
            MI_VENC_JpegRoiCfg_t *pstMiRoi = &pstJpeRoiAres->astRoiCfg[u32Index];

            if (pstHalDevCb->SetRoiCfg)
            {
                s32Ret = pstHalDevCb->SetRoiCfg(pstChnRes->hInst, E_MI_VENC_IMPL_ROI_MODE_ROIAREA, pstMiRoi);
                if (s32Ret)
                {
                    CamOsMemset(pstMiRoi, 0, sizeof(MI_VENC_JpegRoiCfg_t));
                    DBG_ERR(2640, "dev%u chn%u set param err 0x%x.\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                    return MI_ERR_VENC_UNDEFINED;
                }
            }
            pstJpeRoiAres->u32RoiIndexNumberTobeSetFlag &= ~(1 << u32Index);
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_CORE_SetRcParam(MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_S32                     s32Ret;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb = pstChnRes->pstDevRes->pstHalDevCb;

    if (pstChnRes->stChnAttr.stVeAttr.eType != E_MI_VENC_MODTYPE_JPEGE)
    {
        if (pstHalDevCb->SetParamRcAdvance)
        {
            s32Ret = pstHalDevCb->SetParamRcAdvance(pstChnRes->hInst, &pstChnRes->stVencRcParam);
            if (s32Ret)
            {
                DBG_ERR(2667, "dev%u chn%u set param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                return MI_ERR_VENC_UNDEFINED;
            }
        }
    }
    else
    {
        if (pstHalDevCb->SetJpeParamRc)
        {
            s32Ret = pstHalDevCb->SetJpeParamRc(pstChnRes->hInst, &pstChnRes->stJpeUserParams);
            if (s32Ret)
            {
                DBG_ERR(2680, "dev%u chn%u set RC err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_CORE_SetJpegParam(MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_S32                     s32Ret;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb = pstChnRes->pstDevRes->pstHalDevCb;

    if (pstHalDevCb->SetJpeParamRc)
    {
        s32Ret = pstHalDevCb->SetJpeParamRc(pstChnRes->hInst, &pstChnRes->stJpeUserParams);
        if (s32Ret)
        {
            DBG_ERR(2703, "dev%u chn%u set param err:0x%x.\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
            return MI_ERR_VENC_UNDEFINED;
        }
    }
    return MI_SUCCESS;
}

void MI_VENC_CORE_UpdateSmartVCBitrate(MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_VENC_CORE_VencRoiAres_t *pstVencRoiAres = &pstChnRes->stUserDynamicParam.stUserRoi.stVencRoiAres;

    if (pstVencRoiAres->u8SmartVcEn)
    {
        if (pstChnRes->stVencRcParam.u32BitRate != pstChnRes->u32OriginBitRate * 50 / 100
            || pstChnRes->stVencRcParam.u32LongTermMaxBitRate != pstChnRes->u32OriginLongTermMaxBitRate * 50 / 100
            || pstChnRes->stVencRcParam.u32LongTermMinBitRate != pstChnRes->u32OriginLongTermMinBitRate * 50 / 100)
        {
            pstChnRes->u32OriginBitRate                    = pstChnRes->stVencRcParam.u32BitRate;
            pstChnRes->u32OriginLongTermMaxBitRate         = pstChnRes->stVencRcParam.u32LongTermMaxBitRate;
            pstChnRes->u32OriginLongTermMinBitRate         = pstChnRes->stVencRcParam.u32LongTermMinBitRate;
            pstChnRes->stVencRcParam.u32BitRate            = pstChnRes->stVencRcParam.u32BitRate * 50 / 100;
            pstChnRes->stVencRcParam.u32LongTermMaxBitRate = pstChnRes->stVencRcParam.u32LongTermMaxBitRate * 50 / 100;
            pstChnRes->stVencRcParam.u32LongTermMinBitRate = pstChnRes->stVencRcParam.u32LongTermMinBitRate * 50 / 100;
        }
    }
    else if (pstChnRes->u32OriginBitRate)
    {
        pstChnRes->stVencRcParam.u32BitRate            = pstChnRes->u32OriginBitRate;
        pstChnRes->stVencRcParam.u32LongTermMaxBitRate = pstChnRes->u32OriginLongTermMaxBitRate;
        pstChnRes->stVencRcParam.u32LongTermMinBitRate = pstChnRes->u32OriginLongTermMinBitRate;
        pstChnRes->u32OriginBitRate                    = 0;
        pstChnRes->u32OriginLongTermMaxBitRate         = 0;
        pstChnRes->u32OriginLongTermMinBitRate         = 0;
    }
    pstChnRes->u32SetParam |= MI_VENC_PARAM_RC_ATTR;
}

static int32 _MI_VENC_CORE_CheckAddrReasonable(int32 s32Addr, int32 s32Size)
{
    if (s32Addr < s32Size)
    {
        return 1;
    }
    HAL_VCODEC_COMMON_VenLogW("addr(%d) out of (%d)\n", s32Addr, s32Size);
    return 0;
}

static void _MI_VENC_CORE_HevcFileOneRow(ST_HAL_ENC_CUSTOMER_MAP *pstCustomMapBuf, int32 s32SubCtuStartX, int32 s32SubCtuStartY,
                                         uint8 u8RoiQp, int32 s32MbWidth, int32 s32SubRoiWidth, int32 s32LastOffset)
{
    int32 s32Idx;
    int   i;

    s32Idx = ((s32SubCtuStartY >> 1) * s32MbWidth + (s32SubCtuStartX >> 1) * 2) * 2;
    s32Idx += ((s32SubCtuStartY & 1) << 1) | (s32SubCtuStartX & 1);
    if (s32SubCtuStartX & 1)
    {
        pstCustomMapBuf[s32Idx].field.u8Qp        = u8RoiQp;
        pstCustomMapBuf[s32Idx].field.u8ForceMode = 0;
        s32SubRoiWidth--;
        s32Idx += 3;
        s32SubCtuStartX++;
    }
    if ((s32SubCtuStartX + s32SubRoiWidth) & 1)
    {
        int32 s32TmpIdx;

        s32SubRoiWidth--;
        s32TmpIdx                                    = s32Idx + ((s32SubRoiWidth << 1) + s32LastOffset * (s32SubCtuStartY & 1));
        pstCustomMapBuf[s32TmpIdx].field.u8Qp        = u8RoiQp;
        pstCustomMapBuf[s32TmpIdx].field.u8ForceMode = 0;
    }
    for (i = 0; i < s32SubRoiWidth / 2; i++)
    {
        pstCustomMapBuf[s32Idx].field.u8Qp            = u8RoiQp;
        pstCustomMapBuf[s32Idx].field.u8ForceMode     = 0;
        pstCustomMapBuf[s32Idx + 1].field.u8Qp        = u8RoiQp;
        pstCustomMapBuf[s32Idx + 1].field.u8ForceMode = 0;
        s32Idx += 4;
    }
}

static void _MI_VENC_CORE_SetDefaultMapData(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_CORE_VencRoiAres_t *pstVencRoiAres,
                                            MI_VENC_IMPL_CustMap_t *pstCustMap, int32 s32CurBufSize)
{
    if (pstVencRoiAres->u8SmartVcEn)
    {
        u8 u8Strength;

        u8Strength = pstVencRoiAres->stSmartVC[0].u8StrengthI;
        CamOsMemset(pstCustMap[0].pVirAddr, u8Strength > 15 ? 0x3f : u8Strength, s32CurBufSize);
        u8Strength = pstVencRoiAres->stSmartVC[0].u8StrengthP;
        CamOsMemset(pstCustMap[1].pVirAddr, u8Strength > 15 ? 0x40 : u8Strength, s32CurBufSize);
    }
    else if (pstVencRoiAres->u8BgSkip)
    {
        if (pstVencRoiAres->u8AbsRoi)
        {
            CamOsMemset(pstCustMap->pVirAddr, 0x40, s32CurBufSize);
        }
        else
        {
            CamOsMemset(pstCustMap->pVirAddr, 0x60, s32CurBufSize);
        }
    }
    else if (pstVencRoiAres->u32RoiEnBitFlag)
    {
        if (pstVencRoiAres->u8AbsRoi)
        {
            CamOsMemset(pstCustMap->pVirAddr, 0, s32CurBufSize);
        }
        else
        {
            CamOsMemset(pstCustMap->pVirAddr, 0x20, s32CurBufSize);
        }
    }
}

static void _MI_VENC_CORE_AvcSetMapData(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_CORE_VencRoiAres_t *pstVencRoiAres,
                                        MI_VENC_IMPL_CustMap_t *pstCustMap)
{
    int32 s32CurBufSize = 0, s32MbWidth = 0, s32MbHeight = 0, s32MbCnt = 0;
    u8    u8BufIdx      = 0;
    u8    u8QpMapBufCnt = pstVencRoiAres->u8SmartVcEn ? 2 : 1;

    s32MbWidth    = (pstChnRes->stCtx.u32EncW + 31) >> 5;
    s32MbHeight   = (pstChnRes->stCtx.u32EncH + 31) >> 5;
    s32MbCnt      = s32MbWidth * s32MbHeight;
    s32CurBufSize = s32MbCnt;
    _MI_VENC_CORE_SetDefaultMapData(pstChnRes, pstVencRoiAres, pstCustMap, s32CurBufSize);
    for (u8BufIdx = 0; u8BufIdx < u8QpMapBufCnt; u8BufIdx++)
    {
        s8                          s8LoopIdx       = 0;
        u8                          u8LoopCnt       = pstVencRoiAres->u8SmartVcEn ? 3 : 1;
        MI_VENC_RoiCfg_t *          pstRoiCfg       = NULL;
        MI_VENC_SmartVideoCoding_t *pstSmartVC      = pstVencRoiAres->stSmartVC;
        ST_HAL_ENC_CUSTOMER_MAP *   pstCustomMapBuf = (ST_HAL_ENC_CUSTOMER_MAP *)pstCustMap[u8BufIdx].pVirAddr;

        for (s8LoopIdx = u8LoopCnt - 1; s8LoopIdx >= 0; s8LoopIdx--)
        {
            int32 s32Idx, s32Y, s32StartX, s32StartY, s32Width, s32Height, s32MbAddr;
            int32 s32WidthAln16  = (pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32PicWidth + 15) >> 4;
            int32 s32HeightAln16 = (pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32PicHeight + 15) >> 4;
            u8    u8RoiVal;

            for (s32Idx = 0; s32Idx < 16; s32Idx++)
            {
                if (pstVencRoiAres->u8SmartVcEn)
                {
                    s32StartX  = HAL_MATH_IntClip3(0, s32WidthAln16, pstSmartVC[s8LoopIdx].stRect[s32Idx].u32Left >> 4);
                    s32StartY  = HAL_MATH_IntClip3(0, s32HeightAln16, pstSmartVC[s8LoopIdx].stRect[s32Idx].u32Top >> 4);
                    s32Width   = HAL_MATH_IntClip3(0, s32WidthAln16, pstSmartVC[s8LoopIdx].stRect[s32Idx].u32Width >> 4);
                    s32Height  = HAL_MATH_IntClip3(0, s32HeightAln16, pstSmartVC[s8LoopIdx].stRect[s32Idx].u32Height >> 4);
                    u8RoiVal   = 0;
                }
                else
                {
                    pstRoiCfg = &pstVencRoiAres->astRoiCfg[s32Idx];
                    if (!pstRoiCfg->bEnable)
                    {
                        continue;
                    }
                    s32StartX = HAL_MATH_IntClip3(0, s32WidthAln16, pstRoiCfg->stRect.u32Left >> 4);
                    s32StartY = HAL_MATH_IntClip3(0, s32HeightAln16, pstRoiCfg->stRect.u32Top >> 4);
                    s32Width  = HAL_MATH_IntClip3(0, s32WidthAln16, pstRoiCfg->stRect.u32Width >> 4);
                    s32Height = HAL_MATH_IntClip3(0, s32HeightAln16, pstRoiCfg->stRect.u32Height >> 4);
                    u8RoiVal  = (pstRoiCfg->bAbsQp ? pstRoiCfg->s32Qp : pstRoiCfg->s32Qp + 32) & 0x3f;
                }
                if (!s32Width)
                {
                    continue;
                }
                if (s32StartX & 1)
                {
                    s32Width++;
                    s32StartX--;
                }
                if (s32StartY & 1)
                {
                    s32Height++;
                    s32StartY--;
                }
                if ((s32StartX + s32Width) & 1)
                {
                    s32Width++;
                }
                if ((s32StartY + s32Height) & 1)
                {
                    s32Height++;
                }
                s32StartX >>= 1;
                s32StartY >>= 1;
                s32Width >>= 1;
                s32Height >>= 1;
                s32MbAddr = s32StartY * s32MbWidth + s32StartX;
                for (s32Y = s32StartY; s32Y < s32StartY + s32Height; s32Y++)
                {
                    if (_MI_VENC_CORE_CheckAddrReasonable(s32MbAddr + s32Width - 1, s32MbCnt))
                    {
                        CamOsMemset(&pstCustomMapBuf[s32MbAddr], u8RoiVal, s32Width);
                    }
                    s32MbAddr += s32MbWidth;
                }
            }
        }
        MI_VENC_INFO(2962, "ms[%lld] idx[%u]: stAddr0x%px phyAddr0x%llx virAddr0x%px size0x%x/0x%x\n", MI_VENC_BOOT_TIME_MS(), u8BufIdx,
                 &pstCustMap[u8BufIdx], pstCustMap[u8BufIdx].phyAddr, pstCustMap[u8BufIdx].pVirAddr, pstCustMap[u8BufIdx].u32Size,
                 s32CurBufSize);
        MI_VENC_DRVCFG_MiSysVFlushInvCache(pstCustMap[u8BufIdx].pVirAddr, s32CurBufSize);
    }
}

static void _MI_VENC_CORE_HevcSetMapData(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_CORE_VencRoiAres_t *pstVencRoiAres,
                                         MI_VENC_IMPL_CustMap_t *pstCustMap)
{
    int32 s32CurBufSize = 0, s32MbWidth = 0, s32MbHeight = 0, s32MbCnt = 0;
    u8    u8BufIdx      = 0;
    u8    u8QpMapBufCnt = pstVencRoiAres->u8SmartVcEn ? 2 : 1;

    s32MbWidth    = (pstChnRes->stCtx.u32EncW + 31) >> 5;
    s32MbHeight   = (pstChnRes->stCtx.u32EncH + 31) >> 5;
    s32MbCnt      = s32MbWidth * s32MbHeight;
    s32CurBufSize = s32MbCnt;
    _MI_VENC_CORE_SetDefaultMapData(pstChnRes, pstVencRoiAres, pstCustMap, s32CurBufSize);
    for (u8BufIdx = 0; u8BufIdx < u8QpMapBufCnt; u8BufIdx++)
    {
        s8                          s8LoopIdx       = 0;
        u8                          u8LoopCnt       = pstVencRoiAres->u8SmartVcEn ? 3 : 1;
        MI_VENC_RoiCfg_t *          pstRoiCfg       = NULL;
        MI_VENC_SmartVideoCoding_t *pstSmartVC      = pstVencRoiAres->stSmartVC;
        ST_HAL_ENC_CUSTOMER_MAP *   pstCustomMapBuf = (ST_HAL_ENC_CUSTOMER_MAP *)pstCustMap[u8BufIdx].pVirAddr;

        for (s8LoopIdx = u8LoopCnt - 1; s8LoopIdx >= 0; s8LoopIdx--)
        {
            int32 s32Idx, s32SubCtuStartX, s32SubCtuStartY, s32SubCtuWidth, s32SubCtuHeight;
            int32 s32LastOffset = 0;
            uint8 u8RoiQp, i;
            int   s32MapIdx;
            int32 s32SubRoiWidth;
            int32 s32SubRoiHeight;

            for (s32Idx = 0; s32Idx < 16; s32Idx++)
            {
                if (pstVencRoiAres->u8SmartVcEn)
                {
                    s32SubCtuStartX = HAL_MATH_IntClip3(0, s32MbWidth, pstSmartVC[s8LoopIdx].stRect[s32Idx].u32Left >> 5);
                    s32SubCtuStartY = HAL_MATH_IntClip3(0, s32MbHeight, pstSmartVC[s8LoopIdx].stRect[s32Idx].u32Top >> 5);
                    s32SubCtuWidth  = HAL_MATH_IntClip3(0, s32MbWidth, pstSmartVC[s8LoopIdx].stRect[s32Idx].u32Width >> 5);
                    s32SubCtuHeight = HAL_MATH_IntClip3(0, s32MbHeight, pstSmartVC[s8LoopIdx].stRect[s32Idx].u32Height >> 5);
                    u8RoiQp         = 0;
                }
                else
                {
                    pstRoiCfg = &pstVencRoiAres->astRoiCfg[s32Idx];
                    if (!pstRoiCfg->bEnable)
                    {
                        continue;
                    }
                    s32SubCtuStartX = HAL_MATH_IntClip3(0, s32MbWidth, pstRoiCfg->stRect.u32Left >> 5);
                    s32SubCtuStartY = HAL_MATH_IntClip3(0, s32MbHeight, pstRoiCfg->stRect.u32Top >> 5);
                    s32SubCtuWidth  = HAL_MATH_IntClip3(0, s32MbWidth, pstRoiCfg->stRect.u32Width >> 5);
                    s32SubCtuHeight = HAL_MATH_IntClip3(0, s32MbHeight, pstRoiCfg->stRect.u32Height >> 5);
                    u8RoiQp         = (pstRoiCfg->bAbsQp ? pstRoiCfg->s32Qp : pstRoiCfg->s32Qp + 32) & 0x3f;
                }
                if (!s32SubCtuWidth)
                {
                    continue;
                }
                s32SubRoiWidth  = s32SubCtuWidth;
                s32SubRoiHeight = s32SubCtuHeight;
                if ((s32MbWidth & 1) && s32SubCtuStartX + s32SubRoiWidth == s32MbWidth)
                {
                    s32LastOffset = -1;
                }
                if (s32SubRoiHeight == 1)
                {
                    _MI_VENC_CORE_HevcFileOneRow(pstCustomMapBuf, s32SubCtuStartX, s32SubCtuStartY, u8RoiQp, s32MbWidth,
                                                 s32SubRoiWidth, s32LastOffset);
                }
                else
                {
                    int32 xoffset = 0;
                    int32 yoffset = 0;

                    if (s32SubCtuStartY & 1)
                    {
                        _MI_VENC_CORE_HevcFileOneRow(pstCustomMapBuf, s32SubCtuStartX, s32SubCtuStartY, u8RoiQp, s32MbWidth,
                                                     s32SubRoiWidth, s32LastOffset);
                        s32SubCtuStartY++;
                        s32SubRoiHeight--;
                    }
                    if ((s32SubCtuStartY + s32SubRoiHeight) & 1)
                    {
                        _MI_VENC_CORE_HevcFileOneRow(pstCustomMapBuf, s32SubCtuStartX, s32SubCtuStartY + s32SubRoiHeight - 1, u8RoiQp,
                                                     s32MbWidth, s32SubRoiWidth, s32LastOffset);
                        s32SubRoiHeight--;
                    }
                    if (s32SubCtuStartX & 1)
                    {
                        s32SubCtuStartX++;
                        s32SubRoiWidth--;
                        xoffset = -3;
                    }
                    if ((s32SubCtuStartX + s32SubRoiWidth) & 1)
                    {
                        s32SubRoiWidth--;
                        yoffset = 1;
                    }
                    s32MapIdx = ((s32SubCtuStartY >> 1) * s32MbWidth + ((s32SubCtuStartX >> 1) << 1)) * 2
                                + (((s32SubCtuStartY & 1) << 1) | (s32SubCtuStartX & 1));
                    for (i = 0; i < s32SubRoiHeight / 2; i++)
                    {
                        int32 s32RoiIdx = s32MapIdx + xoffset;

                        if (s32RoiIdx < 0 || s32RoiIdx >= pstCustMap[u8BufIdx].u32Size)
                        {
                            HAL_VCODEC_COMMON_VenLogE("invalid s32RoiIdx:%d stQpMapBuf.u32Size:%d\n", s32RoiIdx,
                                                      pstCustMap[u8BufIdx].u32Size);
                            return;
                        }
                        pstCustomMapBuf[s32RoiIdx].field.u8Qp            = u8RoiQp;
                        pstCustomMapBuf[s32RoiIdx].field.u8ForceMode     = 0;
                        pstCustomMapBuf[s32RoiIdx + 2].field.u8Qp        = u8RoiQp;
                        pstCustomMapBuf[s32RoiIdx + 2].field.u8ForceMode = 0;
                        if (s32MapIdx < 0 || s32MapIdx >= pstCustMap[u8BufIdx].u32Size)
                        {
                            HAL_VCODEC_COMMON_VenLogE("invalid s32MapIdx:%d stQpMapBuf.u32Size:%d\n", s32MapIdx,
                                                      pstCustMap[u8BufIdx].u32Size);
                            return;
                        }
                        if (s32SubRoiWidth < 0 || s32MapIdx + s32SubRoiWidth * 2 > pstCustMap[u8BufIdx].u32Size)
                        {
                            HAL_VCODEC_COMMON_VenLogE("invalid s32SubRoiWidth:%d s32MapIdx:%d stQpMapBuf.u32Size:%d\n", s32SubRoiWidth,
                                                      s32MapIdx, pstCustMap[u8BufIdx].u32Size);
                            return;
                        }
                        CamOsMemset(&pstCustomMapBuf[s32MapIdx], u8RoiQp, (s32SubRoiWidth << 1));
                        s32RoiIdx = s32MapIdx + (s32SubRoiWidth << 1) - (1 - yoffset);
                        pstCustomMapBuf[s32RoiIdx].field.u8Qp        = u8RoiQp;
                        pstCustomMapBuf[s32RoiIdx].field.u8ForceMode = 0;
                        s32RoiIdx = s32MapIdx + (s32SubRoiWidth << 1) - (1 - yoffset * 3) + s32LastOffset;
                        pstCustomMapBuf[s32RoiIdx].field.u8Qp        = u8RoiQp;
                        pstCustomMapBuf[s32RoiIdx].field.u8ForceMode = 0;
                        s32MapIdx += s32MbWidth * 2;
                    }
                }
            }
        }
        MI_VENC_INFO(3136, "ms[%lld] idx[%u]: stAddr0x%px phyAddr0x%llx virAddr0x%px size0x%x/0x%x\n", MI_VENC_BOOT_TIME_MS(), u8BufIdx,
                 &pstCustMap[u8BufIdx], pstCustMap[u8BufIdx].phyAddr, pstCustMap[u8BufIdx].pVirAddr, pstCustMap[u8BufIdx].u32Size,
                 s32CurBufSize);
        MI_VENC_DRVCFG_MiSysVFlushInvCache(pstCustMap[u8BufIdx].pVirAddr, s32CurBufSize);
    }
}

static void _MI_VENC_CORE_CheckBackGroundSkip(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_CORE_VencRoiAres_t *pstVencRoiAres)
{
    int32 s32BgSkip;

    if (pstVencRoiAres->stRoiBgFrmRate.s32SrcFrmRate > 0 && pstVencRoiAres->stRoiBgFrmRate.s32DstFrmRate >= 0
        && pstVencRoiAres->stRoiBgFrmRate.s32DstFrmRate < pstVencRoiAres->stRoiBgFrmRate.s32SrcFrmRate)
    {
        int32 srcframerate;
        int32 dstframerate;
        int32 data1, data0;

        if (pstChnRes->u32InFrameCnt == 0)
        {
            return;
        }
        srcframerate = pstVencRoiAres->stRoiBgFrmRate.s32SrcFrmRate * 2;
        dstframerate = pstVencRoiAres->stRoiBgFrmRate.s32DstFrmRate * 2;
        if (srcframerate != dstframerate)
        {
            if (dstframerate == 0)
            {
                s32BgSkip = 1;
            }
            else
            {
                data0     = (pstChnRes->u32InFrameCnt - 1) % srcframerate * dstframerate / srcframerate;
                data1     = pstChnRes->u32InFrameCnt % srcframerate * dstframerate / srcframerate;
                s32BgSkip = data0 == data1;
            }
            if (pstVencRoiAres->u8BgSkip != s32BgSkip)
            {
                pstVencRoiAres->u8BgSkip = s32BgSkip;
                pstChnRes->u8BufReset    = 1;
            }
        }
    }
    else
    {
        pstVencRoiAres->u8BgSkip = 0;
    }
}

MI_S32 MI_VENC_CORE_SetCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                      s32Ret = MI_SUCCESS;
    MI_U8                       u8Index = 0, u8MapNum = 0, u8MapStep = 0;
    MI_VENC_IMPL_CustMap_t *    pstCustMapWaitToSet = NULL;
    MI_VENC_CORE_ChnRes_t *     pstChnRes           = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_VENC_CORE_VencRoiAres_t *pstVencRoiAres      = &pstChnRes->stRoiAresCfg.stVencRoiAres;
    MI_VENC_IMPL_InOutBuf_t *   pstEncBufs          = &pstChnRes->stEncBuf;

    _MI_VENC_CORE_CheckBackGroundSkip(pstChnRes, pstVencRoiAres);
    if (pstChnRes->u8BufReset)
    {
        pstChnRes->pstLastCustMapHwUse[0] = NULL;
        pstChnRes->pstLastCustMapHwUse[1] = NULL;
        if (pstVencRoiAres->u32RoiEnBitFlag || pstVencRoiAres->u8SmartVcEn)
        {
            if (pstVencRoiAres->u32RoiEnBitFlag)
            {
                u8MapNum  = 2;
                u8MapStep = 1;
            }
            else
            {
                u8MapNum  = 4;
                u8MapStep = 2;
            }
            for (u8Index = 0; u8Index < u8MapNum; u8Index += u8MapStep)
            {
                if (!pstChnRes->stCustMap[u8Index].u8HwUseCnt)
                {
                    pstCustMapWaitToSet = &pstChnRes->stCustMap[u8Index];
                }
            }
            if (pstCustMapWaitToSet)
            {
                if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
                {
                    _MI_VENC_CORE_AvcSetMapData(pstChnRes, pstVencRoiAres, pstCustMapWaitToSet);
                }
                if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
                {
                    _MI_VENC_CORE_HevcSetMapData(pstChnRes, pstVencRoiAres, pstCustMapWaitToSet);
                }
                pstChnRes->pstLastCustMapHwUse[0] = pstCustMapWaitToSet;
                if (pstVencRoiAres->u8SmartVcEn)
                {
                    pstChnRes->pstLastCustMapHwUse[1] = pstCustMapWaitToSet + 1;
                }
            }
        }
        else if (pstVencRoiAres->u8CustomerQpMapEn || pstVencRoiAres->u8CustomerModeMapEn)
        {
            for (u8Index = 0; u8Index < 3; u8Index++)
            {
                if (pstChnRes->stCustMap[u8Index].eState == E_MI_VENC_CUSTOM_MAP_BUFSTATE_WAIT_TO_SET)
                {
                    if (pstCustMapWaitToSet)
                    {
                        pstCustMapWaitToSet->eState = E_MI_VENC_CUSTOM_MAP_BUFSTATE_IDLE;
                    }
                    pstCustMapWaitToSet = &pstChnRes->stCustMap[u8Index];
                }
                if (pstChnRes->stCustMap[u8Index].eState == E_MI_VENC_CUSTOM_MAP_BUFSTATE_HW_USE
                    && !pstChnRes->stCustMap[u8Index].u8HwUseCnt
                    && pstChnRes->pstLastCustMapHwUse[0] != &pstChnRes->stCustMap[u8Index])
                {
                    pstChnRes->stCustMap[u8Index].eState = E_MI_VENC_CUSTOM_MAP_BUFSTATE_IDLE;
                }
            }
            if (pstCustMapWaitToSet)
            {
                pstCustMapWaitToSet->eState = E_MI_VENC_CUSTOM_MAP_BUFSTATE_HW_USE;
                if (pstChnRes->pstLastCustMapHwUse[0] && !pstChnRes->pstLastCustMapHwUse[0]->u8HwUseCnt)
                {
                    pstChnRes->pstLastCustMapHwUse[0]->eState = E_MI_VENC_CUSTOM_MAP_BUFSTATE_IDLE;
                }
                pstChnRes->pstLastCustMapHwUse[0] = pstCustMapWaitToSet;
            }
        }
        pstChnRes->u8BufReset = 0;
    }
    MI_VENC_DEBUG_DumpCustMap(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
    pstEncBufs->stCustomerMap.u8QpmapEn    = pstVencRoiAres->u8QpMapEn;
    pstEncBufs->stCustomerMap.u8ModeMapEn  = pstVencRoiAres->u8ModeMapEn;
    pstEncBufs->stCustomerMap.u8SmatrtVcEn = pstVencRoiAres->u8SmartVcEn;
    if (pstVencRoiAres->u32RoiEnBitFlag)
    {
        pstEncBufs->stCustomerMap.u8AbsRoi = pstVencRoiAres->u8AbsRoi;
    }
    else if (pstVencRoiAres->u8SmartVcEn)
    {
        pstEncBufs->stCustomerMap.u8AbsRoi = 0;
    }
    else
    {
        pstEncBufs->stCustomerMap.u8AbsRoi = pstVencRoiAres->stAdvCustRcAttr.bAbsQP;
    }
    pstEncBufs->stCustomerMap.u64PhyAddr[0] = pstChnRes->pstLastCustMapHwUse[0] ? pstChnRes->pstLastCustMapHwUse[0]->phyAddr : 0;
    pstEncBufs->stCustomerMap.u64PhyAddr[1] = pstChnRes->pstLastCustMapHwUse[1] ? pstChnRes->pstLastCustMapHwUse[1]->phyAddr : 0;
    return s32Ret;
}

MI_S32 MI_VENC_CORE_CalculateVuiTimingInfo(MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    uint32 u32FrameRateNum = pstChnRes->stCtx.u32SrcFrmRateNum;
    uint32 u32FrameRateDen = pstChnRes->stCtx.u32SrcFrmRateDen;

    if (!u32FrameRateDen)
    {
        return -1;
    }
    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
    {
        MI_VENC_ParamH264Vui_t *pstVui = &pstChnRes->stH264Vui;

        if (!pstVui->stVuiTimeInfo.u8TimingInfoPresentFlag
            || (pstVui->stVuiTimeInfo.u32TimeScale
                && pstVui->stVuiTimeInfo.u32TimeScale
                       == (MI_U64)u32FrameRateNum * pstVui->stVuiTimeInfo.u32NumUnitsInTick * 2 / u32FrameRateDen))
        {
            return -1;
        }
        pstVui->stVuiTimeInfo.u32NumUnitsInTick = 1001;
        pstVui->stVuiTimeInfo.u32TimeScale      = (MI_U64)u32FrameRateNum * 1001 * 2 / u32FrameRateDen;
    }
    else if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
    {
        MI_VENC_ParamH265Vui_t *pstVui = &pstChnRes->stH265Vui;

        if (!pstVui->stVuiTimeInfo.u8TimingInfoPresentFlag
            || (pstVui->stVuiTimeInfo.u32TimeScale
                && pstVui->stVuiTimeInfo.u32TimeScale
                       == (MI_U64)u32FrameRateNum * pstVui->stVuiTimeInfo.u32NumUnitsInTick / u32FrameRateDen))
        {
            return -1;
        }
        pstVui->stVuiTimeInfo.u32NumUnitsInTick = 1001;
        pstVui->stVuiTimeInfo.u32TimeScale      = (MI_U64)u32FrameRateNum * 1001 / u32FrameRateDen;
    }
    else
    {
        return -1;
    }
    pstChnRes->u32SetParam |= MI_VENC_PARAM_VUI;
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_CORE_CheckSplitIrqInfo(MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_S32                 s32Ret    = MI_SUCCESS;
    MI_VENC_CORE_DevRes_t *pstDevRes = pstChnRes->pstDevRes;

    if (mi_venc_impl_IsH26xDevice(pstDevRes->u32DevId) && pstChnRes->stUserDynamicParam.stUserSplit.eSliceMode != E_MI_ONE_SLICE
        && !pstChnRes->stCtx.bByFrame
        && (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING || pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME))
    {
        MI_U32 u32YBufSizeTotalNeed = 0;
        MI_U32 u32YBufSizeCurr      = 0;
        MI_S32 s32Idx;

        for (s32Idx = 0; s32Idx < 64; s32Idx++)
        {
            if (!(pstDevRes->u64SclRingChnBitmap & (1ULL << s32Idx)))
            {
                break;
            }
            if (!pstDevRes->pastChnRes[s32Idx])
            {
                continue;
            }
            u32YBufSizeTotalNeed += ((*pstDevRes->pastChnRes[s32Idx]->stCtx.pu32MaxW + 7) & ~7)
                                    * ((*pstDevRes->pastChnRes[s32Idx]->stCtx.pu32MaxH + 1) & ~1);
            if (u32YBufSizeCurr < pstDevRes->pastChnRes[s32Idx]->stInputBufInfo.u32YBufSize)
            {
                u32YBufSizeCurr = pstDevRes->pastChnRes[s32Idx]->stInputBufInfo.u32YBufSize;
            }
        }
        if (u32YBufSizeCurr && u32YBufSizeCurr < u32YBufSizeTotalNeed)
        {
            pstChnRes->stUserDynamicParam.stUserSplit.eSliceMode = E_MI_ONE_SLICE;
            pstChnRes->u32SetParam |= MI_VENC_PARAM_SPLIT;
            DBG_WRN(3572, "chn%u bindtype:%u, Split disable(byframe false) u64SclRingChnBit:0x%llx BuffSize:0x%x\n",
                    pstChnRes->u32ChnId, pstChnRes->eBindType, pstDevRes->u64SclRingChnBitmap, u32YBufSizeCurr);
        }
    }
    return s32Ret;
}

static MI_S32 _MI_VENC_CORE_SetSplitInfo(MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret             = MI_SUCCESS;
    MI_U16 u16EncHeightInBlock = 0;
    MI_U32 u32SliceRowInBlock = 0;
    MI_U8  u8SliceNum         = 0;
    MI_U8  u8BlockSize        = 0;

    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
    {
        MI_VENC_IMPL_ParamSplit_t *pstSliceSplit = &pstChnRes->stSplit;

        u8BlockSize        = 64;
        u32SliceRowInBlock = pstSliceSplit->u32SliceRowCount / 2 + (pstSliceSplit->u32SliceRowCount & 1);
    }
    else if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
    {
        MI_VENC_IMPL_ParamSplit_t *pstSliceSplit = &pstChnRes->stSplit;

        u8BlockSize        = 32;
        u32SliceRowInBlock = pstSliceSplit->u32SliceRowCount / 2 + (pstSliceSplit->u32SliceRowCount & 1);
    }
    if (u8BlockSize)
    {
        u16EncHeightInBlock = MI_VENC_ALIGN_UP(pstChnRes->stCtx.u32EncH, u8BlockSize) / u8BlockSize;
    }
    if (pstChnRes->stSplit.eSliceMode == E_MI_ONE_SLICE || !u16EncHeightInBlock)
    {
        goto DISABLE_SPLIT;
    }
    if (u32SliceRowInBlock > u16EncHeightInBlock)
    {
        DBG_ERR(3622, "chn%d muti slice row:0x%x, height in mb 0x%x\n", pstChnRes->u32ChnId, pstChnRes->stSplit.u32SliceRowCount,
                u16EncHeightInBlock);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto DISABLE_SPLIT;
    }
    if (pstChnRes->stSplit.u32SliceRowCount & 1)
    {
        DBG_WRN(3634, "chn%d codec %d multislice unit is %d, set rows[%d]->[%d].\n", pstChnRes->u32ChnId,
                pstChnRes->stChnAttr.stVeAttr.eType, u8BlockSize, pstChnRes->stSplit.u32SliceRowCount, u32SliceRowInBlock * 2);
        pstChnRes->stSplit.u32SliceRowCount = u32SliceRowInBlock * 2;
    }
    u8SliceNum = MI_VENC_ALIGN_UP(u16EncHeightInBlock, u32SliceRowInBlock) / u32SliceRowInBlock;
    if (u8SliceNum > MI_VENC_MAX_SLICE_NUM)
    {
        DBG_ERR(3643, "chn%d multi slice %d>%d(max). height=%d, row=%d\n", pstChnRes->u32ChnId, u8SliceNum, MI_VENC_MAX_SLICE_NUM,
                pstChnRes->stCtx.u32EncH, u32SliceRowInBlock);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto DISABLE_SPLIT;
    }
    pstChnRes->stSplit.u8SliceNum = u8SliceNum;
    return s32Ret;

DISABLE_SPLIT:
    pstChnRes->stSplit.eSliceMode       = E_MI_ONE_SLICE;
    pstChnRes->stSplit.u32SliceRowCount = 0;
    pstChnRes->stSplit.bSliceIrqEnable  = FALSE;
    pstChnRes->stSplit.u8SliceNum       = 1;
    pstChnRes->stSplit.bSplitEnable     = FALSE;
    pstChnRes->u32SetParam |= MI_VENC_PARAM_SPLIT;
    return s32Ret;
}

static MI_S32 _MI_VENC_CORE_SetIntraRefreshInfo(MI_VENC_CHN VeChn, HAL_VENC_COMMON_IntraRefresh_t *pstIntraRefresh,
                                                MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MHAL_COMMON_ErrCode_e      eErrCode      = MI_SUCCESS;
    MI_VENC_IMPL_ParamSplit_t *pstMulitSlice = &pstChnRes->stSplit;

    if (pstIntraRefresh->u8IntraRefreshSeqEn && pstChnRes->stCtx.u32EncH)
    {
        uint16 u16LineHeight;
        uint8  u8IntraRefreshFrameSliceNum;
        uint8  u8IntraRefreshPictureYPosEnd;

        u8IntraRefreshPictureYPosEnd =
            MI_VENC_ALIGN_UP(pstChnRes->stCtx.u32EncH, pstIntraRefresh->u8IntraRefreshMb) / pstIntraRefresh->u8IntraRefreshMb;
        if (!pstIntraRefresh->u8IntraRefreshLineNum || u8IntraRefreshPictureYPosEnd < pstIntraRefresh->u8IntraRefreshLineNum)
        {
            DBG_ERR(3683, "chn%d Disable IntraRefresh, RefreshLineNum %d invalid. max %d\n", VeChn,
                    pstIntraRefresh->u8IntraRefreshLineNum, u8IntraRefreshPictureYPosEnd);
            goto DISABLE_ALL;
        }
        if (pstChnRes->stRefParam.u32Enhance)
        {
            DBG_WRN(3691, "chn%d Disable IntraRefresh, because mutiple layer ref or long term layer ref on\n", VeChn);
            goto DISABLE_ALL;
        }
        u16LineHeight               = pstIntraRefresh->u8IntraRefreshMb * pstIntraRefresh->u8IntraRefreshLineNum;
        u8IntraRefreshFrameSliceNum = MI_VENC_ALIGN_UP(pstChnRes->stCtx.u32EncH, u16LineHeight) / u16LineHeight;
        if (u8IntraRefreshFrameSliceNum > MI_VENC_MAX_SLICE_NUM)
        {
            DBG_ERR(3698, "chn%d %d>max, height=%d, line=%d\n", VeChn, u8IntraRefreshFrameSliceNum, pstChnRes->stCtx.u32EncH,
                    pstIntraRefresh->u8IntraRefreshLineNum);
            goto DISABLE_ALL;
        }
        if (pstChnRes->stCtx.u32Gop < u8IntraRefreshFrameSliceNum)
        {
            DBG_WRN(3707, "chn%d Disable IntraRefresh, GDR frame :%d>GOP size:%d\n", VeChn, u8IntraRefreshFrameSliceNum,
                    pstChnRes->stCtx.u32Gop);
            goto DISABLE_ALL;
        }
        pstMulitSlice->eSliceMode                     = E_MI_ONE_SLICE;
        pstChnRes->bRequestIdr                        = TRUE;
        pstMulitSlice->u8SliceNum                     = 1;
        pstMulitSlice->u32SliceRowCount               = 0;
        pstIntraRefresh->u8IntraRefreshFrameSliceNum  = u8IntraRefreshFrameSliceNum;
        pstIntraRefresh->u8IntraRefreshPictureYPosEnd = u8IntraRefreshPictureYPosEnd;
        return eErrCode;
    }
    goto DISABLE_REFRESH;

DISABLE_ALL:
    pstChnRes->bRequestIdr          = FALSE;
    pstMulitSlice->bSplitEnable     = FALSE;
    pstMulitSlice->eSliceMode       = E_MI_ONE_SLICE;
    pstMulitSlice->u32SliceRowCount = 0;
    pstMulitSlice->bSliceIrqEnable  = FALSE;
    pstMulitSlice->u8SliceNum       = 1;
    pstChnRes->u32SetParam |= MI_VENC_PARAM_SPLIT;

DISABLE_REFRESH:
    CamOsMemset(pstIntraRefresh, 0, sizeof(HAL_VENC_COMMON_IntraRefresh_t));
    pstChnRes->u32SetParam |= MI_VENC_PARAM_INTRA_REFRESH;
    return eErrCode;
}

MI_S32 MI_VENC_CORE_SetDynamicAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_BOOL bOutputEs)
{
    MI_S32                     s32Ret = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t *    pstChnRes   = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_VENC_CORE_DevRes_t *    pstDevRes   = pstChnRes->pstDevRes;
    MI_VENC_ChnAttr_t *        pstAttr     = &pstChnRes->stChnAttr;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb = pstDevRes->pstHalDevCb;

    if (!pstHalDevCb)
    {
        DBG_ERR(3755, "%s null ptr\n", "pstHalDevCb");
        return MI_ERR_VENC_NULL_PTR;
    }
    _MI_VENC_CORE_CheckSplitIrqInfo(pstChnRes);
    if (!pstChnRes->u32SetParam)
    {
        return MI_SUCCESS;
    }
    if (pstChnRes->u32SetParam & MI_VENC_PARAM_CROP)
    {
        pstChnRes->stCrop = pstChnRes->stUserDynamicParam.stUserCrop;
        if (pstChnRes->stCrop.bEnable)
        {
            pstChnRes->stCtx.u32EncW = pstChnRes->stCrop.stRect.u32Width;
            pstChnRes->stCtx.u32EncH = pstChnRes->stCrop.stRect.u32Height;
        }
        else
        {
            pstChnRes->stCtx.u32EncW = *pstChnRes->stCtx.pu32W;
            pstChnRes->stCtx.u32EncH = *pstChnRes->stCtx.pu32H;
        }
    }
    if (pstChnRes->u32SetParam & MI_VENC_PARAM_SPLIT)
    {
        pstChnRes->stSplit = pstChnRes->stUserDynamicParam.stUserSplit;
    }
    if (pstChnRes->u32SetParam & MI_VENC_PARAM_INTRA_REFRESH)
    {
        pstChnRes->stCoreFrameIntraFresh = pstChnRes->stUserDynamicParam.stUserFrameIntraFresh;
    }
    if (pstChnRes->u32SetParam & MI_VENC_PARAM_ROI)
    {
        pstChnRes->stRoiAresCfg = pstChnRes->stUserDynamicParam.stUserRoi;
    }
    if (pstChnRes->u32SetParam & MI_VENC_PARAM_RESOLUTION)
    {
        pstChnRes->stUserDynamicParam.stUserCrop            = pstChnRes->stCrop;
        pstChnRes->stUserDynamicParam.stUserSplit           = pstChnRes->stSplit;
        pstChnRes->stUserDynamicParam.stUserFrameIntraFresh = pstChnRes->stCoreFrameIntraFresh;
        pstChnRes->stUserDynamicParam.stUserRoi             = pstChnRes->stRoiAresCfg;
    }
    if ((pstChnRes->u32SetParam
         & (MI_VENC_PARAM_SPLIT | MI_VENC_PARAM_INTRA_REFRESH | MI_VENC_PARAM_CROP | MI_VENC_PARAM_RESOLUTION))
        && mi_venc_impl_IsH26xDevice(pstChnRes->pstDevRes->u32DevId))
    {
        _MI_VENC_CORE_SetSplitInfo(pstChnRes);
        _MI_VENC_CORE_SetIntraRefreshInfo(VeChn, &pstChnRes->stCoreFrameIntraFresh, pstChnRes);
    }

    if ((pstChnRes->u32SetParam & MI_VENC_PARAM_RESOLUTION) && !mi_venc_impl_IsH26xDevice(pstChnRes->pstDevRes->u32DevId))
    {
        pstChnRes->u32SetParam |= MI_VENC_PARAM_ROI;
    }

    if ((pstChnRes->u32SetParam & MI_VENC_PARAM_STREAM) && pstChnRes->bStart && pstChnRes->bStreamOn)
    {
        if (!CAM_OS_LIST_EMPTY(&pstChnRes->list_head_task_info))
        {
            MI_VENC_INFO(3837, "ms[%lld] dev%u chn%u is busy\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, VeChn);
            return MI_ERR_VENC_BUSY;
        }
        if (pstHalDevCb->StreamOff)
        {
            s32Ret = pstHalDevCb->StreamOff(pstChnRes->hInst);
            if (s32Ret)
            {
                DBG_ERR(3847, "dev%u chn%u STREAM OFF err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                return MI_ERR_VENC_UNDEFINED;
            }
        }
        pstChnRes->bStreamOn = FALSE;
    }

    if (pstChnRes->u32SetParam & MI_VENC_PARAM_RESOLUTION)
    {
        if (MI_VENC_CORE_IsJpegDevice(pstChnRes->pstDevRes->u32DevId))
        {
            HAL_JPE_DEFS_ResolutionParams_t *pstResolutionParams = &pstChnRes->stJpeUserParams.stJpeResolutionParams;

            pstResolutionParams->u32CropW       = pstChnRes->stCtx.u32YuvContentW;
            pstResolutionParams->u32CropH       = pstChnRes->stCtx.u32YuvContentH;
            pstResolutionParams->u32CropOffsetX = 0;
            pstResolutionParams->u32CropOffsetY = 0;
            pstResolutionParams->u32Width       = pstChnRes->stCtx.u32YuvContentW;
            pstResolutionParams->u32Height      = pstChnRes->stCtx.u32YuvContentH;
            switch (pstChnRes->eInputFormat)
            {
                case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
                    pstResolutionParams->eRawFormat = E_JPE_RAW_YUYV;
                    break;
                case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
                    pstResolutionParams->eRawFormat = E_JPE_RAW_N_V12;
                    break;
                case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
                    pstResolutionParams->eRawFormat = E_JPE_RAW_YVYU;
                    break;
                case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
                    pstResolutionParams->eRawFormat = E_JPE_RAW_N_V21;
                    break;
                default:
                    DBG_ERR(3884, "dev%u chn%u error format\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                            pstChnRes->eInputFormat);
                    break;
            }
        }
        if (pstHalDevCb->SetResolution)
        {
            s32Ret = pstHalDevCb->SetResolution(pstChnRes->hInst, pstChnRes->stCtx.u32YuvContentW, pstChnRes->stCtx.u32YuvContentH,
                                                pstChnRes->eInputFormat);
            if (s32Ret)
            {
                DBG_ERR(3896, "dev%u chn%u set resolution err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
        if (!pstChnRes->stUserDynamicParam.bSetRes)
        {
            if (MI_VENC_CORE_IsJpegDevice(pstChnRes->pstDevRes->u32DevId))
            {
                MI_U32 u32AlignW = pstDevRes->stAlign.u32AlignW;
                MI_U32 u32AlignH = pstDevRes->stAlign.u32AlignH;

                if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME || pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
                {
                    if (pstChnRes->eInputFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
                        || pstChnRes->eInputFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21)
                    {
                        u32AlignH = pstDevRes->stAlign.u32AlighRingH420;
                    }
                    else
                    {
                        u32AlignH = pstDevRes->stAlign.u32AlighRingH422;
                    }
                }
                if (MI_VENC_ALIGN_UP(pstChnRes->stUserDynamicParam.u32SourceH, u32AlignH) != pstChnRes->stCtx.u32YuvContentH)
                {
                    pstChnRes->stUserDynamicParam.u32SourceH = pstChnRes->stCtx.u32YuvContentH;
                }
                if (MI_VENC_ALIGN_UP(pstChnRes->stUserDynamicParam.u32SourceW, u32AlignW) != pstChnRes->stCtx.u32YuvContentW)
                {
                    pstChnRes->stUserDynamicParam.u32SourceW = pstChnRes->stCtx.u32YuvContentW;
                }
            }
            else
            {
                pstChnRes->stUserDynamicParam.u32SourceW = pstChnRes->stCtx.u32YuvContentW;
                pstChnRes->stUserDynamicParam.u32SourceH = pstChnRes->stCtx.u32YuvContentH;
            }
        }
        else if (pstChnRes->stUserDynamicParam.u32SourceW == pstChnRes->stCtx.u32YuvContentW
                 && pstChnRes->stCtx.u32YuvContentH == pstChnRes->stUserDynamicParam.u32SourceH)
        {
            pstChnRes->stUserDynamicParam.bSetRes = FALSE;
        }
        else
        {
            MI_VENC_KMSG(3943, "ms[%lld] yuv new resolution(%dx%d) not equal to user set (%dx%d)\n", MI_VENC_BOOT_TIME_MS(),
                         pstChnRes->stCtx.u32YuvContentW, pstChnRes->stCtx.u32YuvContentH, pstChnRes->stUserDynamicParam.u32SourceW,
                         pstChnRes->stUserDynamicParam.u32SourceH);
        }
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_RESOLUTION;
    }

    if (pstChnRes->u32SetParam & MI_VENC_PARAM_CROP)
    {
        MI_VENC_Rect_t stCropRect = pstChnRes->stCrop.stRect;

        if (!pstChnRes->stCrop.bEnable)
        {
            stCropRect.u32Left   = 0;
            stCropRect.u32Top    = 0;
            stCropRect.u32Width  = *pstChnRes->stCtx.pu32W;
            stCropRect.u32Height = *pstChnRes->stCtx.pu32H;
        }
        if (pstHalDevCb->SetCrop)
        {
            s32Ret = pstHalDevCb->SetCrop(pstChnRes->hInst, &stCropRect);
            if (s32Ret)
            {
                DBG_ERR(3965, "dev%u chn%u set param err:0x%x. en:%d (%d,%d %dx%d)\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                        s32Ret, pstChnRes->stCrop.bEnable, stCropRect.u32Left, stCropRect.u32Top, stCropRect.u32Width, stCropRect.u32Height);
                CamOsMemset(&pstChnRes->stCrop, 0, sizeof(MI_VENC_CropCfg_t));
                pstChnRes->stUserDynamicParam.stUserCrop = pstChnRes->stCrop;
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_CROP;
    }

    if (pstChnRes->u32SetParam & MI_VENC_PARAM_REF_PARAM)
    {
        if (pstHalDevCb->SetParamRef)
        {
            s32Ret = pstHalDevCb->SetParamRef(pstChnRes->hInst, &pstChnRes->stRefParam);
        }
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_REF_PARAM;
    }
    if (pstChnRes->u32SetParam & MI_VENC_PARAM_H264_PROFILE)
    {
        if (pstHalDevCb->SetProfile && pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
        {
            s32Ret = pstHalDevCb->SetProfile(pstChnRes->hInst, pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32Profile);
        }
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_H264_PROFILE;
    }
    if (pstChnRes->u32SetParam & MI_VENC_PARAM_IFBC)
    {
        if (pstHalDevCb->SetIfbc)
        {
            mi_sys_RingPoolRecord_t stTotalSpace;

            CamOsMemset(&stTotalSpace, 0, sizeof(mi_sys_RingPoolRecord_t));
            g_miSysInternalApis.mi_sys_RingPoolGetRingPoolTotalSpace(pstChnRes->hRingPoolHandle, &stTotalSpace);
            s32Ret = pstHalDevCb->SetIfbc(pstChnRes->hInst, pstChnRes->u8JpeIfbcEnable,
                                          stTotalSpace.u32Length / (pstChnRes->u32MaxStrmCnt == 6 ? 3 : pstChnRes->u32MaxStrmCnt));
        }
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_IFBC;
    }
    if (pstChnRes->u32SetParam & MI_VENC_PARAM_SPLIT)
    {
        if (pstHalDevCb->SetSplitCtl)
        {
            s32Ret = pstHalDevCb->SetSplitCtl(pstChnRes->hInst, &pstChnRes->stSplit);
        }
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_SPLIT;
    }
    if (pstChnRes->u32SetParam & MI_VENC_PARAM_RESTART_INTERVAL)
    {
        s32Ret = MI_VENC_CORE_SetRestartInterval(VeDev, VeChn, pstAttr);
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_RESTART_INTERVAL;
    }
    if (pstChnRes->u32SetParam & MI_VENC_PARAM_INTRA_REFRESH)
    {
        if (pstHalDevCb->SetIntraRefresh)
        {
            s32Ret = pstHalDevCb->SetIntraRefresh(pstChnRes->hInst, &pstChnRes->stCoreFrameIntraFresh);
        }
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_INTRA_REFRESH;
    }
    if (pstChnRes->u32SetParam & MI_VENC_PARAM_ROI)
    {
        s32Ret = MI_VENC_CORE_SetJpeRoiCfg(pstChnRes);
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_ROI;
    }
    if (pstChnRes->u32SetParam & MI_VENC_PARAM_RC_ATTR)
    {
        s32Ret = _MI_VENC_CORE_ConfigRcAttr(pstChnRes, pstAttr);
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_RC_ATTR;
    }
    if (pstChnRes->u32SetParam & MI_VENC_PARAM_RC_PARAM)
    {
        s32Ret = _MI_VENC_CORE_SetRcParam(pstChnRes);
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_RC_PARAM;
    }
    if (pstChnRes->u32SetParam & MI_VENC_PARAM_JPEG_PARAM)
    {
        s32Ret = _MI_VENC_CORE_SetJpegParam(pstChnRes);
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_JPEG_PARAM;
    }
    if (pstChnRes->u32SetParam & MI_VENC_PARAM_H264_TRANS)
    {
        if (pstHalDevCb->SetTrans)
        {
            s32Ret = pstHalDevCb->SetTrans(pstChnRes->hInst, pstChnRes->stH264Trans.s32ChromaQpIndexOffset,
                                           pstChnRes->stH264Trans.s32ChromaQpIndexOffset);
        }
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_H264_TRANS;
    }
    if (pstChnRes->u32SetParam & MI_VENC_PARAM_H265_TRANS)
    {
        if (pstHalDevCb->SetTrans)
        {
            s32Ret = pstHalDevCb->SetTrans(pstChnRes->hInst, pstChnRes->stH265Trans.s32ChromaQpIndexOffset,
                                           pstChnRes->stH265Trans.s32ChromaQpIndexOffset);
        }
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_H265_TRANS;
    }
    if (pstChnRes->u32SetParam & MI_VENC_PARAM_DBLK)
    {
        if (pstHalDevCb->SetDblk)
        {
            if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
            {
                s32Ret = pstHalDevCb->SetDblk(pstChnRes->hInst, &pstChnRes->stH264Dblk);
            }
            else if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
            {
                s32Ret = pstHalDevCb->SetDblk(pstChnRes->hInst, &pstChnRes->stH265Dblk);
            }
        }
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_DBLK;
    }
    if (pstChnRes->u32SetParam & MI_VENC_PARAM_DEFLICKER)
    {
        if (pstHalDevCb->SetParamDeflicker)
        {
            s32Ret = pstHalDevCb->SetParamDeflicker(pstChnRes->hInst, &pstChnRes->stVencDeflicker);
        }
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_DEFLICKER;
    }
    if (bOutputEs && (pstChnRes->u32SetParam & MI_VENC_PARAM_USER_DATA))
    {
        if (pstHalDevCb->SetUserData)
        {
            s32Ret = pstHalDevCb->SetUserData(pstChnRes->hInst, &pstChnRes->stUserData);
        }
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_USER_DATA;
    }
    if (pstChnRes->u32SetParam & MI_VENC_PARAM_VUI)
    {
        if (pstHalDevCb->SetVui)
        {
            if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
            {
                s32Ret = pstHalDevCb->SetVui(pstChnRes->hInst, &pstChnRes->stH264Vui);
            }
            else if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
            {
                s32Ret = pstHalDevCb->SetVui(pstChnRes->hInst, &pstChnRes->stH265Vui);
            }
            if (s32Ret)
            {
                DBG_ERR(4183, "dev%u chn%u SetVui err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
            }
        }
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_VUI;
    }
    if (pstChnRes->u32SetParam & MI_VENC_PARAM_INPUT_COMPRESS)
    {
        if (pstHalDevCb->SetInputCompressMode)
        {
            s32Ret = pstHalDevCb->SetInputCompressMode(pstChnRes->hInst, pstChnRes->eInputCompressMode);
            if (pstChnRes->eInputCompressMode == E_MI_SYS_COMPRESS_MODE_IFC && pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING
                && !pstChnRes->pstPrevChnRes)
            {
                pstDevRes->u64VencIfcRingChnBitmap |= 1 << pstChnRes->u32ChnId;
            }
            else
            {
                pstDevRes->u64VencIfcRingChnBitmap &= ~(1 << pstChnRes->u32ChnId);
            }
        }
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_INPUT_COMPRESS;
    }

    if ((pstChnRes->u32SetParam & MI_VENC_PARAM_STREAM) && pstChnRes->bStart && !pstChnRes->bStreamOn)
    {
        if (pstChnRes->u32SetParam & MI_VENC_PARAM_COMP_RATIO)
        {
            pstChnRes->u32SetParam &= ~MI_VENC_PARAM_COMP_RATIO;
        }
        else if (pstHalDevCb->SetCompRatio)
        {
            s32Ret = pstHalDevCb->SetCompRatio(pstChnRes->hInst, g_stMiVencModParam.u32YBuffRatio, g_stMiVencModParam.u32UvBuffRatio);
        }
        if (pstHalDevCb->StreamOn)
        {
            s32Ret = pstHalDevCb->StreamOn(pstChnRes->hInst, &pstChnRes->stVencInternalBuf);
        }
        if (s32Ret)
        {
            DBG_ERR(4231, "dev%u chn%u STREAM_ON err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
            return MI_ERR_VENC_UNDEFINED;
        }
        pstChnRes->bStreamOn = TRUE;
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_STREAM;
    }

    if (pstChnRes->stUserDynamicParam.bSetRes)
    {
        pstChnRes->u8ParamKeepCnt++;
        if (pstChnRes->u8ParamKeepCnt > MI_VENC_PARAM_KEEP_FRAMES)
        {
            DBG_WRN(4245, "dev%u chn%u resolution 0x%x keep more than %d frames\n", pstDevRes->u32DevId, VeChn, pstChnRes->u32SetParam,
                    MI_VENC_PARAM_KEEP_FRAMES);
            pstChnRes->stUserDynamicParam.bSetRes               = FALSE;
            pstChnRes->stUserDynamicParam.u32SourceW            = pstChnRes->stCtx.u32YuvContentW;
            pstChnRes->stUserDynamicParam.u32SourceH            = pstChnRes->stCtx.u32YuvContentH;
            pstChnRes->stUserDynamicParam.stUserCrop            = pstChnRes->stCrop;
            pstChnRes->stUserDynamicParam.stUserSplit           = pstChnRes->stSplit;
            pstChnRes->stUserDynamicParam.stUserFrameIntraFresh = pstChnRes->stCoreFrameIntraFresh;
            pstChnRes->stUserDynamicParam.stUserRoi             = pstChnRes->stRoiAresCfg;
            pstChnRes->u8ParamKeepCnt                           = 0;
        }
    }
    else
    {
        pstChnRes->u8ParamKeepCnt = 0;
    }
    if (s32Ret)
    {
        DBG_ERR(4264, "dev%u chn%u SetParam err:0x%x\n", pstDevRes->u32DevId, VeChn, s32Ret);
        return MI_ERR_VENC_UNDEFINED;
    }
    return MI_SUCCESS;
}

void MI_VENC_CORE_StreamOnAllChannel(MI_VENC_CORE_DevRes_t *pstDevRes, MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_U32                     u32ChnNum = 0;
    MI_VENC_CORE_ChnRes_t *    pstTmpChnRes;
    MI_S32                     s32Ret      = MI_SUCCESS;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb = pstDevRes->pstHalDevCb;

    if (!pstHalDevCb)
    {
        DBG_ERR(4282, "dev%d pstHalDevCb null ptr\n", pstDevRes->u32DevId);
        return;
    }
    for (u32ChnNum = 0; u32ChnNum < MI_VENC_MAX_CHN_NUM; u32ChnNum++)
    {
        pstTmpChnRes = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId, u32ChnNum);
        if (!pstTmpChnRes || !pstTmpChnRes->bCreate || pstTmpChnRes->pstDevRes != pstDevRes)
        {
            continue;
        }
        if (pstTmpChnRes != pstChnRes)
        {
            CamOsMutexLock(&pstTmpChnRes->stMutexLock);
        }
        if (pstTmpChnRes->bStart)
        {
            if (pstHalDevCb->StreamOn)
            {
                s32Ret = pstHalDevCb->StreamOn(pstTmpChnRes->hInst, &pstTmpChnRes->stVencInternalBuf);
            }
            if (s32Ret)
            {
                DBG_ERR(4306, "dev%u chn%u temp STREAM on err:0x%x\n", pstDevRes->u32DevId, pstTmpChnRes->u32ChnId, s32Ret);
                s32Ret = MI_ERR_VENC_UNDEFINED;
                if (pstTmpChnRes != pstChnRes)
                {
                    CamOsMutexUnlock(&pstTmpChnRes->stMutexLock);
                }
                continue;
            }
            pstTmpChnRes->bStreamOn = TRUE;
        }
        if (pstTmpChnRes != pstChnRes)
        {
            CamOsMutexUnlock(&pstTmpChnRes->stMutexLock);
        }
    }
}

void MI_VENC_CORE_DisableChannel(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                 s32Ret;
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    pstChnRes->bPortsOff = TRUE;
    s32Ret = g_miSysInternalApis.mi_sys_DisableInputPort(pstChnRes->pstDevRes->hMiDev, VeChn, 0, 0, 1500);
    if (s32Ret)
    {
        DBG_WRN(4340, "Unable disable dev%u chn%u input port err:0x%x\n", VeDev, VeChn, s32Ret);
    }
    if (mi_venc_impl_IsH26xDevice(VeDev))
    {
        s32Ret = g_miSysInternalApis.mi_sys_DisableOutputPort(pstChnRes->pstDevRes->hMiDev, VeChn, 0, 0, -1);
        if (s32Ret)
        {
            DBG_WRN(4348, "Unable disable dev%u chn%u output port err:0x%x\n", VeDev, VeChn, s32Ret);
        }
        s32Ret = g_miSysInternalApis.mi_sys_DisableOutputPort(pstChnRes->pstDevRes->hMiDev, VeChn, 0, 1, -1);
        if (s32Ret)
        {
            DBG_WRN(4355, "Unable disable dev%u chn%u output port err:0x%x\n", VeDev, VeChn, s32Ret);
        }
    }
    s32Ret = g_miSysInternalApis.mi_sys_DisableChannel(pstChnRes->pstDevRes->hMiDev, VeChn);
    if (s32Ret)
    {
        DBG_WRN(4362, "Unable disable dev%u chn%u err:0x%x\n", VeDev, VeChn, s32Ret);
    }
}

MI_S32 MI_VENC_CORE_EnableChannel(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                 s32Ret;
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    pstChnRes->bPortsOff = TRUE;
    s32Ret = g_miSysInternalApis.mi_sys_EnableInputPort(pstChnRes->pstDevRes->hMiDev, VeChn, 0, 0);
    if (s32Ret)
    {
        DBG_WRN(4376, "dev%u chn%u unable enable input port err:0x%x\n", VeDev, VeChn, s32Ret);
        return s32Ret;
    }
    s32Ret = g_miSysInternalApis.mi_sys_EnableOutputPort(pstChnRes->pstDevRes->hMiDev, VeChn, 0, 0);
    if (s32Ret)
    {
        DBG_WRN(4386, "dev%u chn%u unable enable output port err:0x%x", VeDev, VeChn, s32Ret);
        return s32Ret;
    }
    s32Ret = g_miSysInternalApis.mi_sys_EnableOutputPort(pstChnRes->pstDevRes->hMiDev, VeChn, 0, 1);
    if (s32Ret)
    {
        DBG_WRN(4393, "dev%u chn%u unable enable output port err:0x%x", VeDev, VeChn, s32Ret);
        return s32Ret;
    }
    s32Ret = g_miSysInternalApis.mi_sys_EnableChannel(pstChnRes->pstDevRes->hMiDev, VeChn);
    if (s32Ret)
    {
        DBG_WRN(4401, "dev%u chn%u unable enable output err:0x%x", VeDev, VeChn, s32Ret);
        return s32Ret;
    }
    pstChnRes->bPortsOff = FALSE;
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_EnableSliceIrq(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                     s32Ret;
    MI_VENC_IMPL_ParamSplit_t  stSplit;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb;
    MI_VENC_CORE_ChnRes_t *    pstChnRes;

    CamOsMemset(&stSplit, 0, sizeof(stSplit));
    pstChnRes   = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    pstHalDevCb = pstChnRes->pstDevRes->pstHalDevCb;
    if (!pstHalDevCb)
    {
        DBG_ERR(4418, "%s null ptr\n", "pstHalDevCb");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
    {
        stSplit.u32SliceRowCount = (pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32PicHeight + 15) / 32;
    }
    else if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
    {
        stSplit.u32SliceRowCount = (pstChnRes->stChnAttr.stVeAttr.stAttrH265e.u32PicHeight + 31) / 64;
    }
    else
    {
        DBG_ERR(4432, "dev%u chn%u not support eType:%u\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                pstChnRes->stChnAttr.stVeAttr.eType);
        return MI_ERR_VENC_NOT_SUPPORT;
    }
    if (pstChnRes->stCtx.bByFrame == TRUE)
    {
        DBG_ERR(4439, "dev%u chn%u bByFrame is true!!!\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
        return MI_ERR_VENC_NOT_PERM;
    }
    stSplit.bSliceIrqEnable = TRUE;
    stSplit.bSplitEnable    = TRUE;
    if (pstHalDevCb->SetSplitCtl)
    {
        s32Ret = pstHalDevCb->SetSplitCtl(pstChnRes->hInst, &stSplit);
        if (s32Ret)
        {
            DBG_ERR(4451, "dev%u chn%u set param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
            return MI_ERR_VENC_UNDEFINED;
        }
    }
    pstChnRes->stUserDynamicParam.stUserSplit = stSplit;
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_UpdateUserAttr(MI_VENC_ChnAttr_t *pstChnAttr, MI_VENC_UserRcChnAttr_t *pstUserAttr)
{
    if (pstChnAttr->stVeAttr.eType == E_MI_VENC_MODTYPE_H264E || pstChnAttr->stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
    {
        pstUserAttr->u32Gop           = pstChnAttr->stRcAttr.stAttrH264Ubr.u32Gop;
        pstUserAttr->u32PicWidth      = pstChnAttr->stVeAttr.stAttrH264e.u32PicWidth;
        pstUserAttr->u32PicHeight     = pstChnAttr->stVeAttr.stAttrH264e.u32PicHeight;
        pstUserAttr->u32SrcFrmRateNum = pstChnAttr->stRcAttr.stAttrH264Ubr.u32SrcFrmRateNum;
        pstUserAttr->u32SrcFrmRateDen = pstChnAttr->stRcAttr.stAttrH264Ubr.u32SrcFrmRateDen;
        pstUserAttr->u32Bitrate       = pstChnAttr->stRcAttr.stAttrH264Ubr.u32MaxBitRate;
        pstUserAttr->u32MaxQp         = pstChnAttr->stRcAttr.stAttrH264Ubr.u32MaxQp;
        pstUserAttr->u32MinQp         = pstChnAttr->stRcAttr.stAttrH264Ubr.u32MinQp;
        pstUserAttr->eUbrMode         = pstChnAttr->stRcAttr.stAttrH264Ubr.eUbrMode;
    }
    else
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_UpdateUbrParam(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_InOutBuf_t *pstEncBufs)
{
    MI_S32                       s32Ret;
    MI_VENC_IMPL_NextFrameAttr_t stMhalFrameAttr;
    MI_VENC_UserRcEncParam_t     stUserEncParam;
    MI_VENC_UserRcFrameAttr_t    stFrameAttr;
    MI_VENC_DRVCFG_HalDevCb_t *  pstHalDevCb;
    MI_VENC_CORE_ChnRes_t *      pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (!pstChnRes)
    {
        DBG_ERR(4505, "%s null ptr\n", "pstChnRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!pstEncBufs)
    {
        DBG_ERR(4506, "%s null ptr\n", "pstEncBufs");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstHalDevCb = pstChnRes->pstDevRes->pstHalDevCb;
    if (!pstHalDevCb)
    {
        DBG_ERR(4508, "%s null ptr\n", "pstHalDevCb");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!g_stVencUserCb.OnVencUserRcCalc)
    {
        DBG_ERR(4512, "dev%u chn%u Ubr CallBack is null", VeDev, VeChn);
        return MI_ERR_VENC_NOT_SUPPORT;
    }
    CamOsMemset(&stMhalFrameAttr, 0, sizeof(stMhalFrameAttr));
    if (pstHalDevCb->GetNextFrameAttr)
    {
        pstHalDevCb->GetNextFrameAttr(pstChnRes->hInst, &stMhalFrameAttr);
    }
    stFrameAttr.bLtrFrame       = stMhalFrameAttr.bLTRFrame;
    stFrameAttr.eRefType        = stMhalFrameAttr.eFrameType;
    if (pstEncBufs->bRequestI)
    {
        stFrameAttr.eRefType = E_MI_VENC_BASE_IDR;
    }
    stFrameAttr.u32FrameIdx     = stMhalFrameAttr.u32FrameIdx;
    stFrameAttr.u32PreFrameBits = pstChnRes->u32PrevSize * 8;
    CamOsMemset(&stUserEncParam, 0, sizeof(stUserEncParam));
    s32Ret = g_stVencUserCb.OnVencUserRcCalc(VeDev, VeChn, &stFrameAttr, &stUserEncParam);
    if (s32Ret)
    {
        DBG_ERR(4537, "dev%u chn%u ubr callback return failed, %d\n", VeDev, VeChn, s32Ret);
        return MI_ERR_VENC_UNDEFINED;
    }
    if (stUserEncParam.u8FrameQp > pstChnRes->stUserChnAttr.u32MaxQp || stUserEncParam.u8FrameQp < pstChnRes->stUserChnAttr.u32MinQp)
    {
        DBG_ERR(4544, "dev%u chn%u ubr return Qp[%u] out of range[%u~%u]\n", VeDev, VeChn, stUserEncParam.u8FrameQp,
                pstChnRes->stUserChnAttr.u32MinQp, pstChnRes->stUserChnAttr.u32MaxQp);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnRes->stUserEncParam.u8FrameQp         = stUserEncParam.u8FrameQp;
    pstChnRes->stUserEncParam.u32PicTargetBits  = stUserEncParam.u32PicTargetBits;
    pstChnRes->stUserEncParam.bDropCurrentFrame = stUserEncParam.bDropCurrentFrame;
    pstChnRes->stUserEncParam.bForceSkip        = stUserEncParam.bForceSkip;
    pstEncBufs->stUserRcFrame.u8FrameQP         = stUserEncParam.u8FrameQp;
    pstEncBufs->stUserRcFrame.u32PicTargetBits  = stUserEncParam.u32PicTargetBits;
    pstEncBufs->bForceSkip                      = stUserEncParam.bForceSkip;
    MI_VENC_INFO(4560,
             "ms[%lld] dev%u chn%u bLtrFrame:%d eFrameType:%d u32FrameIdx:%u u32PreFrameBits:%u, u8FrameQp:%u u32PicTargetBits:%u "
             "bDropCurrentFrame:%u bForceSkip:%u\n",
             MI_VENC_BOOT_TIME_MS(), pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, stFrameAttr.bLtrFrame, stFrameAttr.eRefType,
             stFrameAttr.u32FrameIdx, stFrameAttr.u32PreFrameBits, stUserEncParam.u8FrameQp, stUserEncParam.u32PicTargetBits,
             stUserEncParam.bDropCurrentFrame, stUserEncParam.bForceSkip);
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_ExecUserRcFunc(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (!g_stVencUserCb.OnVencUserRcInit || !g_stVencUserCb.OnVencUserRcDeinit || !g_stVencUserCb.OnVencUserRcCalc
        || !g_stVencUserCb.OnVencUserRcAttrChange)
    {
        DBG_ERR(4577, "dev%u chn%u Ubr CallBack is null", VeDev, VeChn);
        return MI_ERR_VENC_NOT_SUPPORT;
    }
    if (pstChnRes->u32UbrFlag & 4)
    {
        switch (pstChnRes->u32UbrFlag & 3)
        {
            case 2:
                s32Ret = g_stVencUserCb.OnVencUserRcInit(VeDev, VeChn, &pstChnRes->stUserChnAttr);
                break;
            case 3:
                s32Ret = g_stVencUserCb.OnVencUserRcAttrChange(VeDev, VeChn, &pstChnRes->stUserChnAttr);
                break;
            case 1:
                s32Ret = g_stVencUserCb.OnVencUserRcDeinit(VeDev, VeChn);
                CamOsMemset(&pstChnRes->stUserChnAttr, 0, sizeof(MI_VENC_UserRcChnAttr_t));
                break;
            default:
                break;
        }
        pstChnRes->u32UbrFlag &= 3;
    }
    return s32Ret;
}

MI_S32 MI_VENC_CORE_ConfigFrcPort(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 u32UserFrcNum, MI_U32 u32UserFrcDen, MI_BOOL bInit)
{
    MI_S32                  s32Ret = MI_SUCCESS;
    MI_SYS_ChnPort_t        stUserPort;
    MI_SYS_ChnPortFrcAttr_t stFrcAttr;
    MI_VENC_CORE_ChnRes_t * pstChnRes;
    MI_U32                  u32SrcFrameRate;
    MI_U32                  u32DstFrameRate = (u32UserFrcNum & 0xFFFF) | (u32UserFrcDen << 16);

    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (g_stMiVencModParam.use_bind_frc && pstChnRes->u32BindFrcDen && pstChnRes->u32BindFrcNum)
    {
        u32SrcFrameRate = (pstChnRes->u32BindFrcNum & 0xFFFF) | (pstChnRes->u32BindFrcDen << 16);
    }
    else
    {
        u32SrcFrameRate = ((u32UserFrcNum - 1) & 0xFFFF) | (u32UserFrcDen << 16);
    }
    if (MI_VENC_CORE_IsJpegDevice(VeDev))
    {
        u32SrcFrameRate = 1;
        u32DstFrameRate = 1;
    }
    CamOsMemset(&stUserPort, 0, sizeof(stUserPort));
    stUserPort.eModId    = E_MI_MODULE_ID_VENC;
    stUserPort.u32DevId  = pstChnRes->pstDevRes->u32DevId;
    stUserPort.u32ChnId  = pstChnRes->u32ChnId;
    stUserPort.u32PortId = 1;
    CamOsMemset(&stFrcAttr, 0, sizeof(stFrcAttr));
    stFrcAttr.eType           = E_MI_SYS_FRC_TYPE_PIPELINE;
    stFrcAttr.eStrategy       = E_MI_SYS_FRC_STRATEGY_BY_PERIOD;
    stFrcAttr.u32SrcFrameRate = u32SrcFrameRate;
    stFrcAttr.u32DstFrameRate = u32DstFrameRate;
    s32Ret                    = g_miSysInternalApis.mi_sys_SetChnOutputPortUserFrc(&stUserPort, &stFrcAttr);
    if (s32Ret)
    {
        DBG_ERR(4644, "dev%u chn%u SetUserFrc err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return s32Ret;
    }
    if (bInit == TRUE)
    {
        s32Ret = g_miSysInternalApis.mi_sys_SetChnOutputPortDepth(&stUserPort, 2, 4);
        if (s32Ret)
        {
            DBG_WRN(4653, "dev%u chn%u SetPortDepth err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
            return s32Ret;
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_TransSysInputTaskToCommonBufferInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                        MI_VENC_CORE_CommonBufInfo_t *pstInputBufInfo)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_VENC_CORE_DevRes_t *pstDevRes;
    MI_SYS_BufInfo_t *     pstInBuf  = pstInputTask->pastInputPortBufInfo[0];

    if (!pstInBuf)
    {
        DBG_ERR(4672, "%s null ptr\n", "pstInBuf");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstDevRes = pstChnRes->pstDevRes;
    if (pstChnRes->pstPrevChnRes && pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        MI_SYS_FrameData_t *pstInputTaskFrameData = &pstInBuf->stFrameData;

        pstInputBufInfo->eBufType       = E_MI_SYS_BUFDATA_FRAME;
        pstInputBufInfo->ePixelFormat   = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
        pstInputBufInfo->eCompressMode  = E_MI_SYS_COMPRESS_MODE_NONE;
        pstInputBufInfo->ePhylayoutType = REALTIME_FRAME_DATA;
        pstInputBufInfo->u16Width       = pstChnRes->stUserDynamicParam.u32SourceW;
        pstInputBufInfo->u16Height      = pstChnRes->stUserDynamicParam.u32SourceH;
        pstInputBufInfo->pVirAddr[0]    = pstChnRes->stRealtimeOutputYuvBuf[0].pVirtualAddress;
        pstInputBufInfo->phyAddr[0]     = pstChnRes->stRealtimeOutputYuvBuf[0].u64phyAddress;
        pstInputBufInfo->u32Stride[0]   = pstChnRes->stRealtimeOutputYuvBuf[0].u32Srtide;
        pstInputBufInfo->pVirAddr[1]    = pstChnRes->stRealtimeOutputYuvBuf[1].pVirtualAddress;
        pstInputBufInfo->phyAddr[1]     = pstChnRes->stRealtimeOutputYuvBuf[1].u64phyAddress;
        pstInputBufInfo->u32Stride[1]   = pstChnRes->stRealtimeOutputYuvBuf[1].u32Srtide;
        pstInputBufInfo->u32YBufSize    = pstChnRes->stRealtimeOutputYuvBuf[0].u32Size;
        pstInputBufInfo->u32BufSize     = pstChnRes->stRealtimeOutputYuvBuf[0].u32Size + pstChnRes->stRealtimeOutputYuvBuf[1].u32Size;
        CamOsMemcpy(&pstInputBufInfo->stFrameIspInfo, &pstInputTaskFrameData->stFrameIspInfo, sizeof(MI_SYS_FrameIspInfo_t));
        CamOsMemset(&pstInputBufInfo->stContentCropWindow, 0, sizeof(MI_SYS_WindowRect_t));
    }
    else if (pstInBuf->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        MI_SYS_FrameData_t *pstInputTaskFrameData = &pstInBuf->stFrameData;

        pstInputBufInfo->eBufType       = E_MI_SYS_BUFDATA_FRAME;
        pstInputBufInfo->ePixelFormat   = pstInputTaskFrameData->ePixelFormat;
        pstInputBufInfo->eCompressMode  = pstInputTaskFrameData->eCompressMode;
        pstInputBufInfo->ePhylayoutType = pstInputTaskFrameData->ePhylayoutType;
        pstInputBufInfo->u16Width       = pstInputTaskFrameData->u16Width;
        pstInputBufInfo->u16Height      = pstInputTaskFrameData->u16Height;
        CamOsMemcpy(pstInputBufInfo->pVirAddr, pstInputTaskFrameData->pVirAddr, sizeof(pstInputBufInfo->pVirAddr));
        CamOsMemcpy(pstInputBufInfo->phyAddr, pstInputTaskFrameData->phyAddr, sizeof(pstInputBufInfo->phyAddr));
        CamOsMemcpy(pstInputBufInfo->u32Stride, pstInputTaskFrameData->u32Stride, sizeof(pstInputBufInfo->u32Stride));
        pstInputBufInfo->u32BufSize = pstInputTaskFrameData->u32BufSize;
        if (pstInputBufInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV
            || pstInputBufInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU)
        {
            pstInputBufInfo->u32YBufSize = pstInputBufInfo->u32BufSize;
        }
        else
        {
            pstInputBufInfo->u32YBufSize = pstInputBufInfo->phyAddr[1] - pstInputBufInfo->phyAddr[0];
        }
        pstInputBufInfo->u16RingBufRealTotalHeight = pstInputTaskFrameData->u16RingBufRealTotalHeight;
        CamOsMemcpy(&pstInputBufInfo->stFrameIspInfo, &pstInputTaskFrameData->stFrameIspInfo, sizeof(MI_SYS_FrameIspInfo_t));
        CamOsMemcpy(&pstInputBufInfo->stContentCropWindow, &pstInputTaskFrameData->stContentCropWindow, sizeof(MI_SYS_WindowRect_t));
        MI_VENC_INFO(4738,
                 "ms[%lld] dev%u chn%u eBufType:%u ePixelFormat:%u eCompressMode:%u ePhylayoutType:%u u16Width:%u u16Height:%u\n",
                 MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, pstChnRes->u32ChnId, pstInputBufInfo->eBufType, pstInputBufInfo->ePixelFormat,
                 pstInputBufInfo->eCompressMode, pstInputBufInfo->ePhylayoutType, pstInputBufInfo->u16Width, pstInputBufInfo->u16Height);
        MI_VENC_INFO(4743,
                 "ms[%lld] pVirAddr(0x%px 0x%px 0x%px) phyAddr(0x%llx 0x%llx 0x%llx) Stride(%u %u %u) BufSize:0x%x YBufSize:0x%x\n",
                 MI_VENC_BOOT_TIME_MS(), pstInputBufInfo->pVirAddr[0], pstInputBufInfo->pVirAddr[1], pstInputBufInfo->pVirAddr[2],
                 pstInputBufInfo->phyAddr[0], pstInputBufInfo->phyAddr[1], pstInputBufInfo->phyAddr[2], pstInputBufInfo->u32Stride[0],
                 pstInputBufInfo->u32Stride[1], pstInputBufInfo->u32Stride[2], pstInputBufInfo->u32BufSize, pstInputBufInfo->u32YBufSize);
        MI_VENC_INFO(4750, "ms[%lld] RingBufRealTotalHeight:%u ContentCropWindow(%u %u %u %u)\n", MI_VENC_BOOT_TIME_MS(),
                 pstInputBufInfo->u16RingBufRealTotalHeight, pstInputBufInfo->stContentCropWindow.u16X,
                 pstInputBufInfo->stContentCropWindow.u16Y, pstInputBufInfo->stContentCropWindow.u16Width,
                 pstInputBufInfo->stContentCropWindow.u16Height);
    }
    else
    {
        DBG_ERR(4810, "dev%u chn%u unsupport buf type:%d\n", pstDevRes->u32DevId, pstChnRes->u32ChnId, pstInBuf->eBufType);
        return MI_ERR_VENC_NOT_SUPPORT;
    }
    pstInputBufInfo->bDrop             = pstInBuf->bDrop;
    pstInputBufInfo->u64Pts            = pstInBuf->u64Pts;
    pstInputBufInfo->u32SequenceNumber = pstInBuf->u32SequenceNumber;
    pstInputBufInfo->u32GlobalSequenceNum = pstInBuf->u32GlobalSequenceNumber;
    MI_VENC_INFO(4818, "ms[%lld] dev%u chn%u bDrop:%u u64Pts:%llu u32SequenceNumber:%u\n", MI_VENC_BOOT_TIME_MS(),
             pstDevRes->u32DevId, pstChnRes->u32ChnId, pstInputBufInfo->bDrop, pstInputBufInfo->u64Pts,
             pstInputBufInfo->u32SequenceNumber);
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_PreResetCodec(MI_VENC_CORE_DevRes_t *pstDevRes, MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    if (mi_venc_impl_IsH26xDevice(pstDevRes->u32DevId))
    {
        MI_S32                        s32Ret          = MI_SUCCESS;
        MI_VENC_IMPL_PreResetResult_e ePreResetResult = E_MI_VENC_IMPL_PRE_RESET_FAIL;
        MI_VENC_DRVCFG_HalDevCb_t *   pstHalDevCb     = pstDevRes->pstHalDevCb;

        if ((g_stMiVencModParam.mi_timeout_reset || pstChnRes->bOwnerExit) && pstDevRes->bBigReset != TRUE)
        {
            pstDevRes->bBigReset = TRUE;
            if (pstHalDevCb->DevPreReset)
            {
                s32Ret = pstHalDevCb->DevPreReset(pstDevRes->hHalDev, &ePreResetResult);
                if (s32Ret)
                {
                    DBG_ERR(4840, "unable to pre reset hal s32Ret:%d\n", s32Ret);
                }
                g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstDevRes->hMiDev, 0, -1, FALSE);
            }
            DBG_WRN(4846, "ePreResetResult:%u\n", ePreResetResult);
            pstDevRes->u32BigResetCount++;
            CamOsGetMonotonicTime(&pstDevRes->stResetTimeStart);
            return MI_SUCCESS;
        }
    }
    else
    {
        MI_VENC_DRVCFG_MhalVencEncodeCancel(pstDevRes->u32DevId, pstChnRes->u32ChnId);
        pstDevRes->u32BigResetCount++;
        CamOsGetMonotonicTime(&pstDevRes->stResetTimeStart);
    }
    return -1;
}

static void _MI_VENC_CORE_JpegResetWork(void *pData)
{
    MI_VENC_CORE_DevRes_t *pstDevRes = pData;
    MI_S32                 s32Ret    = g_miSysInternalApis.mi_sys_SetDevPassDoCmdqReset(pstDevRes->hMiDev, 0);

    if (s32Ret)
    {
        DBG_ERR(4858, "dev%u unable to reset cmdq s32Ret:0x%x\n", pstDevRes->u32DevId, s32Ret);
    }
}

void MI_VENC_CORE_RequestJpegReset(MI_VENC_CORE_DevRes_t *pstDevRes, MI_U32 u32IntervalMs)
{
    _MI_VENC_CORE_JpegReset_t *pstReset = &g_astJpegReset[pstDevRes->u32DevId];
    CamOsTimespec_t            stNow;

    CamOsGetMonotonicTime(&stNow);
    if (!pstReset->stWorkQueue
        || (pstReset->bRequested && CamOsTimeDiff(&pstReset->stRequestTime, &stNow, CAM_OS_TIME_DIFF_MS) < u32IntervalMs))
    {
        return;
    }
    DBG_WRN(4862, "dev%u reset cmdq\n", pstDevRes->u32DevId);
    if (CamOsWorkQueueAdd(pstReset->stWorkQueue, _MI_VENC_CORE_JpegResetWork, pstDevRes, 0) == CAM_OS_OK)
    {
        pstReset->bRequested    = TRUE;
        pstReset->stRequestTime = stNow;
    }
}

void MI_VENC_CORE_StreamOffAllChannel(MI_VENC_CORE_DevRes_t *pstDevRes, MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_U32                     u32ChnNum = 0;
    MI_VENC_CORE_ChnRes_t *    pstTmpChnRes;
    MI_S32                     s32Ret      = MI_SUCCESS;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb = pstDevRes->pstHalDevCb;

    if (!pstHalDevCb)
    {
        DBG_ERR(4876, "dev%d pstHalDevCb null ptr\n", pstDevRes->u32DevId);
        return;
    }
    for (u32ChnNum = 0; u32ChnNum < MI_VENC_MAX_CHN_NUM; u32ChnNum++)
    {
        pstTmpChnRes = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId, u32ChnNum);
        if (!pstTmpChnRes || !pstTmpChnRes->bCreate || pstTmpChnRes->pstDevRes != pstDevRes)
        {
            continue;
        }
        if (pstTmpChnRes != pstChnRes)
        {
            CamOsMutexLock(&pstTmpChnRes->stMutexLock);
        }
        if (pstTmpChnRes->bStart)
        {
            if (pstHalDevCb->StreamOff)
            {
                s32Ret = pstHalDevCb->StreamOff(pstTmpChnRes->hInst);
            }
            if (s32Ret)
            {
                DBG_ERR(4899, "dev%u chn%u temp STREAM off err:0x%x\n", pstDevRes->u32DevId, pstTmpChnRes->u32ChnId, s32Ret);
            }
            else
            {
                pstTmpChnRes->bStreamOn = FALSE;
            }
            if (pstHalDevCb->ResumeBspWritePtr && pstTmpChnRes->u64LastBspRingEndPhyAddr)
            {
                pstHalDevCb->ResumeBspWritePtr(pstTmpChnRes->hInst, pstTmpChnRes->u64LastBspRingEndPhyAddr);
            }
        }
        if (pstTmpChnRes != pstChnRes)
        {
            CamOsMutexUnlock(&pstTmpChnRes->stMutexLock);
        }
    }
}

void MI_VENC_CORE_InitModRes(void)
{
    CamOsMemset(&g_stModRes, 0, sizeof(g_stModRes));
    CamOsTsemInit(&g_stModRes.semLock, 1);
}

static MI_S32 _MI_VENC_CORE_StopMiDevice(MI_U32 u32DevId)
{
    MI_S32                 s32Ret    = MI_SUCCESS;
    MI_VENC_CORE_DevRes_t *pstDevRes = MI_VENC_CORE_GetDevResHandle(u32DevId);

    if (!pstDevRes)
    {
        DBG_ERR(4936, "dev%u is not created.\n", u32DevId);
        return MI_ERR_VENC_UNEXIST;
    }
    if (pstDevRes->bStart)
    {
        int     i;
        int     retry = 5;
        MI_BOOL bAllClear;

        while (--retry)
        {
            bAllClear = TRUE;
            for (i = 0; i < pstDevRes->u32MaxChnNum; i++)
            {
                MI_VENC_CORE_ChnRes_t *pstChnRes = pstDevRes->pastChnRes[i];
                MI_U32                 u32ChnId;

                if (!pstChnRes)
                {
                    continue;
                }
                u32ChnId = pstChnRes->u32ChnId;
                if (g_stModRes.bQuit)
                {
                    pstChnRes->bOwnerExit = TRUE;
                }
                MI_VENC_INFO(4960, "ms[%lld] dev%u pstChnRes:0x%px i:%u chn:%u\n", MI_VENC_BOOT_TIME_MS(), u32DevId, pstChnRes, i, u32ChnId);
                if (pstChnRes->bStart)
                {
                    DBG_WRN(4964, "dev%u chn%u is still running!\n", u32DevId, u32ChnId);
                    s32Ret = MI_VENC_IMPL_StopRecvPic(u32DevId, u32ChnId, NULL);
                    if (s32Ret)
                    {
                        DBG_ERR(4968, "Unable to stop dev%u chn%u\n", u32DevId, u32ChnId);
                        bAllClear = FALSE;
                    }
                }
                if (pstChnRes->bCreate)
                {
                    DBG_WRN(4975, "dev%u chn%u is still created!\n", u32DevId, u32ChnId);
                    do
                    {
                        s32Ret = MI_VENC_IMPL_DestroyChn(u32DevId, u32ChnId);
                    } while (s32Ret == MI_ERR_VENC_EXIST && g_stModRes.bQuit);
                    if (s32Ret)
                    {
                        DBG_ERR(4979, "Unable to destroy dev%u chu%u\n", u32DevId, u32ChnId);
                        bAllClear = FALSE;
                    }
                }
            }
            if (!bAllClear)
            {
                DBG_ERR(4991, "Sleep 1000\n");
                CamOsMsSleep(1000);
                continue;
            }
            pstDevRes->bStart = FALSE;
            break;
        }
        if (!retry)
        {
            DBG_WRN(4997, "dev%d is busy\n", u32DevId);
            return MI_ERR_VENC_BUSY;
        }
    }
    return s32Ret;
}

static MI_S32 _MI_VENC_CORE_DestroyMhalDevice(MI_U32 u32DevId)
{
    MI_S32                      s32Ret    = MI_SUCCESS;
    MI_VENC_CORE_DevRes_t *     pstDevRes = MI_VENC_CORE_GetDevResHandle(u32DevId);
    MI_VENC_DRVCFG_HalDevCb_t * pstHalDevCb;

    if (!pstDevRes)
    {
        DBG_ERR(5019, "dev%u is not created.\n", u32DevId);
        return MI_ERR_VENC_UNEXIST;
    }
    pstHalDevCb = pstDevRes->pstHalDevCb;
    if (pstDevRes->hHalDev)
    {
        s32Ret = pstHalDevCb->DestroyDevice(pstDevRes->hHalDev);
        if (s32Ret)
        {
            DBG_ERR(5030, "Unable to destroy dev%u s32Ret:0x%x\n", u32DevId, s32Ret);
            return MI_ERR_VENC_UNDEFINED;
        }
        pstDevRes->u8UserCnt--;
        if (!pstDevRes->u8UserCnt)
        {
            if (pstDevRes->stSramCfgInfo.bNeedSramInModule)
            {
                s32Ret = g_miSysInternalApis.mi_sys_MmaFree(pstDevRes->stSramCfgInfo.u64phyAddress);
                pstDevRes->stSramCfgInfo.u32SramSize = 0;
                if (s32Ret)
                {
                    DBG_ERR(5042, "dev%u\tfree ven_internal_buf 0x%llx 0x%x err:0x%x\n", u32DevId, pstDevRes->stSramCfgInfo.u64phyAddress,
                            pstDevRes->stSramCfgInfo.u32SramSize, s32Ret);
                }
                pstDevRes->stSramCfgInfo.u32SramSize   = 0;
                pstDevRes->stSramCfgInfo.u64phyAddress = 0;
            }
            pstDevRes->hHalDev   = NULL;
            pstDevRes->bInitMhal = FALSE;
        }
    }
    return s32Ret;
}

void MI_VENC_CORE_DeInitChnOsRes(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_DevRes_t *pstDevRes;

    if ((MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM)
    {
        DBG_ERR(5063, "Invalid channel id:%d\n", VeChn);
        return;
    }
    pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);
    if (!pstDevRes || !pstDevRes->pastChnRes[VeChn])
    {
        DBG_ERR(5070, "dev%d chn%d null pointer\n", VeDev, VeChn);
        return;
    }
    CamOsMutexDestroy(&pstDevRes->pastChnRes[VeChn]->stMutexLock);
}

MI_S32 MI_VENC_CORE_FreeChnResHandle(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                 s32Ret = MI_SUCCESS;
    MI_VENC_CORE_DevRes_t *pstDevRes;

    if ((MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM)
    {
        DBG_ERR(5083, "Invalid channel id:%d\n", VeChn);
        CamOsCallStack();
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);
    if (!pstDevRes)
    {
        DBG_ERR(5091, "dev%u is not created.\n", VeDev);
        return MI_ERR_VENC_UNEXIST;
    }
    MI_VENC_DEV_LOCK(pstDevRes);
    if (pstDevRes->pastChnRes[VeChn])
    {
        if (pstDevRes->pastChnRes[VeChn]->pstPollFile)
        {
            MI_U32 u32Dummy = 0;

            s32Ret = MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_BASE_POOL_DATA, &u32Dummy);
        }
        MI_VENC_CORE_DeInitChnOsRes(VeDev, VeChn);
        CamOsMemRelease(pstDevRes->pastChnRes[VeChn]);
        pstDevRes->pastChnRes[VeChn] = NULL;
    }
    MI_VENC_DEV_UNLOCK(pstDevRes);
    return s32Ret;
}

static MI_S32 _MI_VENC_CORE_DestroyMiDevice(MI_U32 u32DevId)
{
    MI_S32                 s32Ret;
    MI_VENC_CORE_DevRes_t *pstDevRes = MI_VENC_CORE_GetDevResHandle(u32DevId);

    if (!pstDevRes)
    {
        return MI_SUCCESS;
    }
    if (!pstDevRes->bInit)
    {
        MI_VENC_CORE_FreeDevResHandle(u32DevId);
        return MI_SUCCESS;
    }
    if (g_astJpegReset[u32DevId].stWorkQueue)
    {
        CamOsWorkQueueDestroy(g_astJpegReset[u32DevId].stWorkQueue);
        CamOsMemset(&g_astJpegReset[u32DevId], 0, sizeof(g_astJpegReset[u32DevId]));
    }
    s32Ret = g_miSysInternalApis.mi_sys_UnRegisterDev(pstDevRes->hMiDev);
    if (s32Ret)
    {
        DBG_ERR(5127, "dev%u mi_sys_UnRegisterDev, s32Ret:0x%x\n", u32DevId, s32Ret);
        return MI_ERR_VENC_INVALID_DEVID;
    }
    CamOsMutexDestroy(&pstDevRes->stMutexLock);
    pstDevRes->pstHalDevCb  = NULL;
    pstDevRes->bInit        = FALSE;
    pstDevRes->bInitRcParam = FALSE;
    MI_VENC_CORE_FreeDevResHandle(u32DevId);
    MI_VENC_DEBUG_FreeDevDbgFsInfoHandle(u32DevId);
    MI_VENC_DEBUG_DeInitProcfsParam();
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_DestroyDevice(MI_VENC_DEV VeDev)
{
    MI_S32                 s32Ret;
    MI_VENC_CORE_DevRes_t *pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);

    if (!pstDevRes)
    {
        DBG_ERR(5147, "%s null ptr\n", "pstDevRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    CamOsPrintf("stop mi dev%u\n", VeDev);
    s32Ret = _MI_VENC_CORE_StopMiDevice(VeDev);
    if (s32Ret)
    {
        DBG_ERR(5153, "Unable to stop mi dev%u\n", VeDev);
        return s32Ret;
    }
    if (MI_VENC_CORE_GopSupport(VeDev))
    {
        MI_VENC_RGN_CloseGwin(pstDevRes);
    }
    CamOsPrintf("destroy mhal dev%u\n", VeDev);
    s32Ret = _MI_VENC_CORE_DestroyMhalDevice(VeDev);
    if (s32Ret)
    {
        DBG_ERR(5166, "Unable to destroy mhal dev%u\n", VeDev);
        return MI_ERR_VENC_NOT_CONFIG;
    }
    CamOsPrintf("destroy mi dev%u\n", VeDev);
    s32Ret = _MI_VENC_CORE_DestroyMiDevice(VeDev);
    if (s32Ret)
    {
        DBG_ERR(5175, "Unable to destroy mi dev%u\n", VeDev);
        return MI_ERR_VENC_NOT_CONFIG;
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_DeInitDev(MI_VENC_DEV VeDev)
{
    MI_S32                 s32Ret;
    MI_S32                 s32ChnIdx;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_VENC_CORE_DevRes_t *pstDevRes;

    if (!mi_venc_impl_IsH26xDevice(VeDev) && !MI_VENC_CORE_IsJpegDevice(VeDev))
    {
        DBG_WRN(5193, "Invalid device id:%d\n", VeDev);
        return MI_ERR_VENC_INVALID_DEVID;
    }
    if (!g_stModRes.u8InitDev[VeDev])
    {
        return MI_ERR_VENC_NOT_PERM;
    }
    pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);
    if (!pstDevRes)
    {
        DBG_ERR(5206, "Dev%u pstDevRes is NULL\n", VeDev);
        return MI_ERR_VENC_NULL_PTR;
    }
    if (g_stModRes.u8InitDev[VeDev] == 1 && !g_stModRes.bQuit)
    {
        for (s32ChnIdx = 0; s32ChnIdx < MI_VENC_MAX_CHN_NUM; s32ChnIdx++)
        {
            pstChnRes = pstDevRes->pastChnRes[s32ChnIdx];
            if (pstChnRes && pstChnRes->u8ChnInitCnt)
            {
                DBG_ERR(5225, "Dev%u Chn%u not destroyed. Deinit dev fail.\n", VeDev, s32ChnIdx);
                return MI_ERR_VENC_BUSY;
            }
        }
    }
    g_stModRes.u8InitDev[VeDev]--;
    if (g_stModRes.u8InitDev[VeDev])
    {
        return MI_ERR_VENC_EXIST;
    }
    s32Ret = MI_VENC_CORE_DestroyDevice(VeDev);
    if (s32Ret)
    {
        g_stModRes.u8InitDev[VeDev]++;
    }
    return s32Ret;
}

MI_S32 MI_VENC_CORE_DeinitDevInChannel(MI_VENC_DEV u32DevId)
{
    MI_S32                 s32Ret = MI_SUCCESS;
    MI_VENC_CORE_DevRes_t *pstDevRes;
    MI_U32                 i;

    if (!mi_venc_impl_IsH26xDevice(u32DevId) && !MI_VENC_CORE_IsJpegDevice(u32DevId))
    {
        DBG_ERR(5258, "Invalid device id:%d\n", u32DevId);
        return MI_ERR_VENC_INVALID_DEVID;
    }
    if (g_stModRes.bCreateDevInChannel[u32DevId] && g_stModRes.u8InitDev[u32DevId])
    {
        pstDevRes = MI_VENC_CORE_GetDevResHandle(u32DevId);
        if (!pstDevRes)
        {
            DBG_ERR(5270, "Dev%u pstDevRes is null\n", u32DevId);
            return MI_ERR_VENC_UNDEFINED;
        }
        for (i = 0; i < pstDevRes->u32MaxChnNum; i++)
        {
            if (pstDevRes->pastChnRes[i])
            {
                return MI_SUCCESS;
            }
        }
        s32Ret = MI_VENC_CORE_DeInitDev(u32DevId);
        if (s32Ret && s32Ret != MI_ERR_VENC_EXIST)
        {
            DBG_ERR(5287, "Deinit dev%u err:0x%x\n", u32DevId, s32Ret);
        }
        else
        {
            g_stModRes.bCreateDevInChannel[u32DevId] = FALSE;
        }
    }
    return s32Ret;
}

void *MI_VENC_CORE_GetModuleRes(void)
{
    return &g_stModRes;
}

static void _MI_VENC_CORE_InitChnOsRes(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_DevRes_t *pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);

    if (!pstDevRes || !pstDevRes->pastChnRes[VeChn])
    {
        DBG_ERR(5314, "dev%d chn%d null pointer\n", VeDev, VeChn);
        return;
    }
    CamOsMutexInit(&pstDevRes->pastChnRes[VeChn]->stMutexLock);
}

MI_S32 MI_VENC_CORE_AllocChnResHandle(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_DevRes_t *pstDevRes;
    mi_sys_PollFile_t *    pstPollFile = NULL;

    if ((MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM)
    {
        DBG_ERR(5327, "Invalid channel id:%d\n", VeChn);
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);
    if (!pstDevRes)
    {
        DBG_ERR(5332, "%s null ptr\n", "pstDevRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!pstDevRes->pastChnRes[VeChn])
    {
        pstDevRes->pastChnRes[VeChn] = CamOsMemAlloc(sizeof(MI_VENC_CORE_ChnRes_t));
        if (!pstDevRes->pastChnRes[VeChn])
        {
            DBG_WRN(5341, "dev%u chn%u CamOsMemAlloc failed.\n", VeDev, VeChn);
            return MI_ERR_VENC_NOMEM;
        }
    }
    else
    {
        if (pstDevRes->pastChnRes[VeChn]->bCreate)
        {
            DBG_WRN(5349, "dev%u chn%u is already created.\n", VeDev, VeChn);
            return MI_ERR_VENC_EXIST;
        }
        MI_VENC_CORE_DeInitChnOsRes(VeDev, VeChn);
        pstPollFile = pstDevRes->pastChnRes[VeChn]->pstPollFile;
    }
    CamOsMemset(pstDevRes->pastChnRes[VeChn], 0, sizeof(MI_VENC_CORE_ChnRes_t));
    _MI_VENC_CORE_InitChnOsRes(VeDev, VeChn);
    pstDevRes->pastChnRes[VeChn]->pstPollFile = pstPollFile;
    pstDevRes->pastChnRes[VeChn]->u32ChnId    = VeChn;
    pstDevRes->pastChnRes[VeChn]->pstDevRes   = pstDevRes;
    return MI_SUCCESS;
}

MI_VENC_CORE_DevRes_t *MI_VENC_CORE_AllocDevResHandle(MI_VENC_DEV VeDev)
{
    if (!mi_venc_impl_IsH26xDevice(VeDev) && !MI_VENC_CORE_IsJpegDevice(VeDev))
    {
        DBG_ERR(5370, "Invalid device id:%d\n", VeDev);
        return NULL;
    }
    if (!g_stModRes.pastDevRes[VeDev])
    {
        g_stModRes.pastDevRes[VeDev] = CamOsMemAlloc(sizeof(MI_VENC_CORE_DevRes_t));
        if (!g_stModRes.pastDevRes[VeDev])
        {
            DBG_WRN(5379, "dev%u CamOsMemAlloc failed\n", VeDev);
            return NULL;
        }
    }
    return g_stModRes.pastDevRes[VeDev];
}

MI_S32 MI_VENC_CORE_FreeDevResHandle(MI_VENC_DEV VeDev)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (!mi_venc_impl_IsH26xDevice(VeDev) && !MI_VENC_CORE_IsJpegDevice(VeDev))
    {
        DBG_ERR(5393, "Invalid device id:%d\n", VeDev);
        return MI_ERR_VENC_INVALID_DEVID;
    }
    if (g_stModRes.pastDevRes[VeDev])
    {
        CamOsMemRelease(g_stModRes.pastDevRes[VeDev]);
        g_stModRes.pastDevRes[VeDev] = NULL;
    }
    return s32Ret;
}

MI_S32 MI_VENC_CORE_GetCustomMapSize(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_CORE_CustomerMapInfo_t *pstCustMapInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;

    pstCustMapInfo->u32CustmapSize = ((pstCustMapInfo->u32PicWidth + 31) / 32) * ((pstCustMapInfo->u32PicHeight + 31) / 32);
    return s32Ret;
}

void MI_VENC_CORE_PmTryWake(MI_VENC_DEV VeDev)
{
    MI_VENC_CORE_DevRes_t *pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);

    if (!pstDevRes)
    {
        DBG_ERR(5437, "dev%u is not created.\n", VeDev);
        return;
    }
    if (pstDevRes->hMiDev)
    {
        g_miSysInternalApis.mi_sys_PmTryWake(pstDevRes->hMiDev, 0);
    }
}

void MI_VENC_CORE_PmTrySleep(MI_VENC_DEV VeDev)
{
    MI_VENC_CORE_DevRes_t *pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);

    if (!pstDevRes)
    {
        DBG_WRN(5454, "dev%u is not created.\n", VeDev);
        return;
    }
    if (pstDevRes->hMiDev)
    {
        g_miSysInternalApis.mi_sys_PmTrySleep(pstDevRes->hMiDev, 0);
    }
}

void MI_VENC_CORE_ReleaseBindCount(MI_VENC_CORE_DevRes_t *pstDevRes, MI_SYS_BindType_e eBindType, MI_BOOL bSclPeer, MI_U8 u8SclChnId)
{
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb = pstDevRes->pstHalDevCb;

    if (eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        CamOsAtomicDecReturn(&pstDevRes->stAtomNumRealtimeBind);
    }
    if (!bSclPeer || !mi_venc_impl_IsH26xDevice(pstDevRes->u32DevId)
        || (eBindType != E_MI_SYS_BIND_TYPE_REALTIME && eBindType != E_MI_SYS_BIND_TYPE_HW_RING))
    {
        return;
    }
    CamOsAtomicDecReturn(eBindType == E_MI_SYS_BIND_TYPE_HW_RING ? &pstDevRes->stAtomNumExtraHwRingBind : &pstDevRes->stAtomNumExtraRealtimeBind);
    CamOsAtomicDecReturn(&pstDevRes->stAtomRingMode);
    pstDevRes->u64SclRingChnBitmap &= ~(1ULL << u8SclChnId);
    if (!pstDevRes->u64SclRingChnBitmap)
    {
        CamOsMemset(&pstDevRes->stChnPeerOutputPort, 0, sizeof(pstDevRes->stChnPeerOutputPort));
        if (pstHalDevCb && pstHalDevCb->SetHskMode)
        {
            pstHalDevCb->SetHskMode(pstDevRes->u32DevId, 0);
        }
    }
}

static MI_S32 _MI_VENC_CORE_CreateMiDevice(MI_U32 u32DevId)
{
    MI_S32                     s32Ret = MI_SUCCESS;
    mi_sys_ModuleDevInfo_t *   pstModInfo;
    MI_VENC_CORE_DevRes_t *    pstDevRes = MI_VENC_CORE_GetDevResHandle(u32DevId);
    MI_VENC_CORE_DevPassRes_t *pstDevPassRes;
    MI_U32                     u32MaxTask;

    if (!pstDevRes)
    {
        DBG_ERR(5479, "dev%u is not created.\n", u32DevId);
        return MI_ERR_VENC_UNEXIST;
    }
    if (pstDevRes->bInit)
    {
        MI_VENC_INFO(5485, "ms[%lld] dev%u has been inited\n", MI_VENC_BOOT_TIME_MS(), u32DevId);
        return MI_SUCCESS;
    }
    pstDevRes->u32DevId                                           = u32DevId;
    pstDevRes->pstHalDevCb                                        = MI_VENC_DRVCFG_GetHalDevCb(u32DevId);
    pstDevPassRes                                                 = &pstDevRes->stDevPassRes;
    pstDevPassRes->pstDevRes                                      = pstDevRes;
    pstDevPassRes->u8PassId                                       = 0;
    pstDevPassRes->stDevPassOpsInfo.OnPreProcessInputTask         = MI_VENC_PASS_OnPreProcessInputTask;
    pstDevPassRes->stDevPassOpsInfo.OnPrepareOutputTaskMetaInfo   = MI_VENC_PASS_OnPrepareOutputTaskMetaInfo;
    pstDevPassRes->stDevPassOpsInfo.EnqueueInputTask              = MI_VENC_PASS_EnqueueInputTask;
    pstDevPassRes->stDevPassOpsInfo.BarrierInputTask              = MI_VENC_PASS_BarrierInputTask;
    pstDevPassRes->stDevPassOpsInfo.CheckInputTaskStatus          = MI_VENC_PASS_CheckInputTaskStatus;
    pstDevPassRes->stDevPassOpsInfo.DequeueInputTask              = MI_VENC_PASS_DequeueInputTask;
    pstDevPassRes->stDevPassOpsInfo.CheckOutputTaskStatus         = MI_VENC_PASS_CheckOutputTaskStatus;
    pstDevPassRes->stDevPassOpsInfo.DequeueOutputTask             = MI_VENC_PASS_DequeueOutputTask;
    pstDevPassRes->stDevPassOpsInfo.OnGetInputPortBindCapability  = MI_VENC_PASS_OnGetInputPortBindCapability;
    pstDevPassRes->stDevPassOpsInfo.OnGetOutputPortBindCapability = MI_VENC_PASS_OnGetOutputPortBindCapability;
    pstDevPassRes->stDevPassOpsInfo.NeedIndividualWorkThread      = MI_VENC_PASS_NeedIndividualWorkThread;
    pstDevPassRes->stDevPassOpsInfo.OnBindInputPort               = MI_VENC_PASS_OnBindInputPort;
    pstDevPassRes->stDevPassOpsInfo.OnBindInputPortPost           = MI_VENC_PASS_OnBindInputPortPost;
    pstDevPassRes->stDevPassOpsInfo.OnUnBindInputPort             = MI_VENC_PASS_OnUnBindInputPort;
    pstDevPassRes->stDevPassOpsInfo.OnUnBindInputPortPost         = MI_VENC_PASS_OnUnBindInputPortPost;
    pstDevPassRes->stDevPassOpsInfo.OnBindOutputPort              = MI_VENC_PASS_OnBindOutputPort;
    pstDevPassRes->stDevPassOpsInfo.OnUnBindOutputPort            = MI_VENC_PASS_OnUnBindOutputPort;
    pstDevPassRes->stDevPassOpsInfo.OnCusFrcChanged               = MI_VENC_PASS_OnCusFrcChanged;
    pstDevPassRes->stDevPassOpsInfo.OnInputPortFrcChanged         = MI_VENC_PASS_OnInputPortFrcChanged;
    pstDevPassRes->stDevPassOpsInfo.RejectCmdq                    = MI_VENC_PASS_RejectCmdq;
    pstDevPassRes->stDevPassOpsInfo.OnResetDevPass                = MI_VENC_PASS_ResetDevPass;
    pstDevPassRes->stDevPassOpsInfo.OnPmSuspendNotify             = MI_VENC_PASS_OnPmSuspendNotify;
    pstDevPassRes->stDevPassOpsInfo.OnPmResumeNotify              = MI_VENC_PASS_OnPmResumeNotify;
    pstDevPassRes->stDevPassOpsInfo.OnSuspend                     = MI_VENC_PASS_OnSuspend;
    pstDevPassRes->stDevPassOpsInfo.OnResume                      = MI_VENC_PASS_OnResume;
    CamOsSnprintf(pstDevPassRes->stDevPassOpsInfo.as8DevPassName, sizeof(pstDevPassRes->stDevPassOpsInfo.as8DevPassName) - 1, "VENC-DEV%d", u32DevId);
    pstDevPassRes->stDevPassOpsInfo.u64PmTimeoutLatencyNS = 1000000000;

    if (mi_venc_impl_IsH26xDevice(u32DevId))
    {
        u32MaxTask                                           = 6;
        pstDevRes->stExtraCaps.bInputRingSupport             = TRUE;
        pstDevRes->stExtraCaps.bInputRealtimeSupport         = TRUE;
        pstDevRes->stExtraCaps.u8MaxCountPerChn              = 2;
        pstDevRes->stExtraCaps.u8MaxCountPerDev              = 6;
        pstDevRes->stExtraCaps.bParallelChannelInqueue       = TRUE;
        pstDevRes->stExtraCaps.bGopSupport                   = TRUE;
        pstDevRes->stExtraCaps.bBspRingSupport               = TRUE;
        pstDevRes->stExtraCaps.bBlockSclSupport              = TRUE;
        pstDevRes->stExtraCaps.bNeedPadding                  = FALSE;
        pstDevPassRes->stDevPassOpsInfo.u16InputTaskTimeoutMS = 2100;
    }
    else
    {
        u32MaxTask = g_stMiVencModParam.max_jpe_task;
        if (u32MaxTask > 2)
        {
            DBG_WRN(5551, "dev%u module param max_jpe_task:(%d) should be [1,%d], set to 1 as default\n", u32DevId, u32MaxTask, 2);
            u32MaxTask = 1;
        }
        pstDevRes->stExtraCaps.bInputRingSupport             = FALSE;
        pstDevRes->stExtraCaps.bInputRealtimeSupport         = TRUE;
        pstDevRes->stExtraCaps.u8MaxCountPerChn              = 2;
        pstDevRes->stExtraCaps.u8MaxCountPerDev              = 2;
        pstDevRes->stExtraCaps.bParallelChannelInqueue       = TRUE;
        pstDevRes->stExtraCaps.bGopSupport                   = TRUE;
        pstDevRes->stExtraCaps.bBspRingSupport               = TRUE;
        pstDevRes->stExtraCaps.bBlockSclSupport              = TRUE;
        pstDevRes->stExtraCaps.bNeedPadding                  = FALSE;
        pstDevPassRes->stDevPassOpsInfo.u16InputTaskTimeoutMS = 800;
    }
    u32MaxTask = MI_VENC_MIN(u32MaxTask, MI_VENC_MIN((MI_U32)pstDevRes->stExtraCaps.u8MaxCountPerDev, pstDevRes->stExtraCaps.u8MaxCountPerChn * _MI_VENC_CORE_GetMaxChnNum()));
    pstDevPassRes->stDevPassOpsInfo.force_accept_multi_inputtsk_count = u32MaxTask;
    if (!pstDevPassRes->stDevPassOpsInfo.force_accept_multi_inputtsk_count)
    {
        DBG_ERR(5583, "dev%u force_accept_multi_inputtsk_count is 0, need check!!!\n", u32DevId);
        pstDevPassRes->stDevPassOpsInfo.force_accept_multi_inputtsk_count = 1;
    }

    pstModInfo = CamOsMemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
    if (!pstModInfo)
    {
        DBG_ERR(5595, "dev%u CamOsMemAlloc pstModInfo Faild\n", u32DevId);
        return MI_ERR_VENC_NOMEM;
    }
    CamOsMemset(pstModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    pstModInfo->eModuleId         = E_MI_MODULE_ID_VENC;
    pstModInfo->u8DevId           = u32DevId;
    pstModInfo->u8DevInputPortNum = 1;
    pstModInfo->u16DevChnNum      = _MI_VENC_CORE_GetMaxChnNum();
    pstModInfo->u8DevPassNum      = 1;
    if (mi_venc_impl_IsH26xDevice(u32DevId))
    {
        pstModInfo->u8ThreadPriority           = g_stMiVencModParam.h26x_thread_priority;
        pstModInfo->bDisableQueueTaskWhenRetry = (pstDevRes->stExtraCaps.bInputRingSupport && g_stMiVencModParam.h26x_strict_task_seq) ? TRUE : FALSE;
        pstModInfo->u8DevOutputPortNum         = 2;
        pstModInfo->bEnableSchedFifo           = FALSE;
        pstModInfo->bUseRingHeapStride         = TRUE;
    }
    else
    {
        pstModInfo->u8ThreadPriority           = g_stMiVencModParam.jpe_thread_priority;
        pstModInfo->u8DevOutputPortNum         = 2;
        pstModInfo->bDisableQueueTaskWhenRetry = FALSE;
    }
    pstModInfo->u64DevAddrRange = 0x100000000ULL;
    CamOsMemcpy(&pstModInfo->astDevPassOps[0], &pstDevPassRes->stDevPassOpsInfo, sizeof(mi_sys_DevPassOpsInfo_t));
    pstDevRes->hMiDev = g_miSysInternalApis.mi_sys_RegisterDev(pstModInfo, pstDevRes, MI_VENC_DEBUG_InitProcfsParam(), MI_DEVICE_GetSelfDir_venc());
    CamOsMemRelease(pstModInfo);
    if (!pstDevRes->hMiDev)
    {
        DBG_ERR(5646, "dev%u fail to register device\n", u32DevId);
        MI_VENC_DEBUG_DeInitProcfsParam();
        return MI_ERR_VENC_NOT_CONFIG;
    }
    MI_VENC_DEBUG_AllocDevDbgFsInfoHandle(u32DevId);
    pstDevRes->u32MaxChnNum = _MI_VENC_CORE_GetMaxChnNum();
    pstDevRes->u8MaxTaskCnt = pstDevPassRes->stDevPassOpsInfo.force_accept_multi_inputtsk_count;
    CamOsAtomicSet(&pstDevRes->stAtomTaskCnt, 0);
    CamOsAtomicSet(&pstDevRes->stAtomNumRealtimeBind, 0);
    CamOsAtomicSet(&pstDevRes->stAtomNumExtraRealtimeBind, 0);
    CamOsAtomicSet(&pstDevRes->stAtomNumExtraHwRingBind, 0);
    CamOsAtomicSet(&pstDevRes->stAtomNumInternalRealtimeBind, 0);
    CamOsAtomicSet(&pstDevRes->stAtomNumInternalHwRingBind, 0);
    CamOsAtomicSet(&pstDevRes->stAtomRingMode, 0);
    CamOsAtomicSet(&pstDevRes->stAtomNumFrameBaseMode, 0);
    CamOsAtomicSet(&pstDevRes->stAtomDevPreTaskCnt, 0);
    CamOsMutexInit(&pstDevRes->stMutexLock);
    CAM_OS_INIT_LIST_HEAD(&pstDevRes->list_head_task_info_of_device);
    if (MI_VENC_CORE_IsJpegDevice(u32DevId) && CamOsWorkQueueCreate(&g_astJpegReset[u32DevId].stWorkQueue, "venc_jpe_reset", 2) != CAM_OS_OK)
    {
        DBG_ERR(5662, "dev%u fail to create reset queue\n", u32DevId);
        g_astJpegReset[u32DevId].stWorkQueue = NULL;
    }
    pstDevRes->bInit          = TRUE;
    pstDevRes->bStart         = TRUE;
    pstDevRes->u32PreEncChnId = MI_VENC_MAX_CHN_NUM;
    return s32Ret;
}

static MI_S32 _MI_VENC_CORE_CreateMhalDevice(MI_U32 u32DevId)
{
    MI_S32                          s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_Dev_e              eDevType;
    MI_VENC_CORE_DevRes_t *         pstDevRes;
    MHAL_VENC_DEV_HANDLE            hHalDev = NULL;
    MI_VENC_DRVCFG_HalDevCb_t *     pstHalDevCb;
    MI_VENC_DRVCFG_DevConfig_t *    pstConfig = MI_VENC_DRVCFG_GetMiDeviceConfigHandle(u32DevId);
    MI_VENC_IMPL_ResolutionAlign_t *pstResAlign;
    MI_VENC_IMPL_ResolutionSpec_t * pstResSpec;
    MI_VENC_IMPL_DEV_SW_SPEC_t *    pstSwSpec;
    MI_VENC_MODPARAM_Param_t *      pstModParam;
    MI_U32                          u32DevMaxWidth, u32DevMaxHeight;

    pstDevRes = MI_VENC_CORE_GetDevResHandle(u32DevId);
    if (!pstDevRes)
    {
        DBG_ERR(5711, "%s null ptr\n", "pstDevRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!pstDevRes->bInit)
    {
        DBG_ERR(5715, "dev%u has not been inited\n", u32DevId);
        return MI_ERR_VENC_NOT_CONFIG;
    }
    pstModParam = MI_VENC_MODPARAM_GetHandle();
    pstHalDevCb = pstDevRes->pstHalDevCb;
    pstResAlign = &pstDevRes->stAlign;
    if (mi_venc_impl_IsH26xDevice(u32DevId))
    {
        pstResAlign->u32AlignW                    = 8;
        pstResAlign->u32AlignH                    = 2;
        pstResAlign->u32AlignCropX                = 16;
        pstResAlign->u32AlignCropY                = 16;
        pstResAlign->stInputFrame420.u32AlignBufW = 32;
        pstResAlign->stInputFrame420.u32AlignBufH = 32;
        pstResAlign->stInputRing420.u32AlignBufW  = 32;
        pstResAlign->stInputRing420.u32AlignBufH  = 2;
        for (eDevType = E_MI_VENC_IMPL_DEV_H264; eDevType < E_MI_VENC_IMPL_DEV_MAX; eDevType++)
        {
            if (eDevType == E_MI_VENC_IMPL_DEV_JPEG)
            {
                continue;
            }
            pstResSpec = &pstDevRes->astSpec[eDevType];
            pstSwSpec  = &pstDevRes->astSWSpec[eDevType];
            if (eDevType != E_MI_VENC_IMPL_DEV_AV1)
            {
                pstResSpec->u32MaxWidth = 3840;
                pstResSpec->u32MaxPixel = 3840 * 3840;
            }
            else
            {
                pstResSpec->u32MaxWidth = 0;
                pstResSpec->u32MaxPixel = 0;
            }
            pstResSpec->u32MinWidth     = 114;
            pstResSpec->u32MinHeight    = 114;
            pstSwSpec->u32MaxQp         = 51;
            pstSwSpec->u32MinQp         = 12;
            pstSwSpec->s32RelativeQpMax = 31;
            pstSwSpec->s32RelativeQpMin = -32;
            u32DevMaxWidth              = pstResSpec->u32MaxWidth;
            u32DevMaxHeight             = 0;
            if (u32DevMaxWidth)
            {
                u32DevMaxHeight = pstResSpec->u32MaxPixel / u32DevMaxWidth;
                u32DevMaxHeight = MI_VENC_MIN(pstDevRes->u32DevMaxHeight, u32DevMaxHeight);
            }
            if (pstHalDevCb->SetDevMaxRes)
            {
                u32DevMaxWidth = MI_VENC_MIN(pstDevRes->u32DevMaxWidth, u32DevMaxWidth);
                s32Ret         = pstHalDevCb->SetDevMaxRes(pstConfig->u32MhalDevId, eDevType, u32DevMaxWidth, u32DevMaxHeight);
                if (s32Ret)
                {
                    DBG_ERR(5779, "dev%u dev_type%u set max resolution, s32Ret:0x%x\n", u32DevId, eDevType, s32Ret);
                    return MI_ERR_VENC_NOT_CONFIG;
                }
            }
        }
    }
    else
    {
        pstResSpec                                 = &pstDevRes->astSpec[E_MI_VENC_IMPL_DEV_JPEG];
        pstResAlign->u32AlignW                     = 8;
        pstResAlign->u32AlignH                     = 2;
        pstResAlign->u32AlignCropX                 = 16;
        pstResAlign->u32AlignCropY                 = 2;
        pstResAlign->u32AlighRingH420              = 2;
        pstResAlign->u32AlighRingH422              = 2;
        pstResAlign->stInputFrame420.u32AlignBufW  = 16;
        pstResAlign->stInputFrame420.u32AlignBufH  = 16;
        pstResAlign->stInputFrame422.u32AlignBufW  = 16;
        pstResAlign->stInputFrame422.u32AlignBufH  = 8;
        pstResAlign->stInputRing420.u32AlignBufW   = 16;
        pstResAlign->stInputRing420.u32AlignBufH   = 16;
        pstResAlign->stInputRing422.u32AlignBufW   = 16;
        pstResAlign->stInputRing422.u32AlignBufH   = 8;
        pstResSpec->u32MinWidth                    = 16;
        pstResSpec->u32MinHeight                   = 16;
        pstDevRes->stSramCfgInfo.bNeedSramInModule = FALSE;
        pstDevRes->stSramCfgInfo.u32SramSize       = 0;
        pstResSpec->u32MaxWidth                    = 3840;
        pstResSpec->u32MaxPixel                    = 3840 * 3840;
    }
    if (mi_venc_impl_IsH26xDevice(u32DevId))
    {
        if (!pstHalDevCb->GetDevMaxSramSize)
        {
            pstDevRes->stSramCfgInfo.bNeedSramInModule = FALSE;
            pstDevRes->stSramCfgInfo.u32SramSize       = 0;
        }
        else
        {
            MI_U32 u32SramSize = 0;

            pstDevRes->stSramCfgInfo.bNeedSramInModule = TRUE;
            pstHalDevCb->GetDevMaxSramSize(pstConfig->u32MhalDevId, &u32SramSize);
            if (pstDevRes->stSramCfgInfo.u32SramSize != u32SramSize)
            {
                if (pstDevRes->stSramCfgInfo.u64phyAddress)
                {
                    s32Ret = g_miSysInternalApis.mi_sys_MmaFree(pstDevRes->stSramCfgInfo.u64phyAddress);
                    if (s32Ret)
                    {
                        DBG_ERR(5833, "dev%u\tfree ven_internal_buf 0x%llx 0x%x err:0x%x\n", u32DevId, pstDevRes->stSramCfgInfo.u64phyAddress, u32SramSize, s32Ret);
                        return MI_ERR_VENC_NOT_CONFIG;
                    }
                    pstDevRes->stSramCfgInfo.u64phyAddress = 0;
                    pstDevRes->stSramCfgInfo.u32SramSize = 0;
                }
            }
            if (!pstDevRes->stSramCfgInfo.u64phyAddress)
            {
                s32Ret = g_miSysInternalApis.mi_sys_MmaAlloc("imi_mma_heap", "ven_sram_buf", u32SramSize, &pstDevRes->stSramCfgInfo.u64phyAddress);
                if (s32Ret)
                {
                    DBG_ERR(5846, "dev%u  Alloc ven_internal_buf 0x%llx 0x%x err:0x%x\n", u32DevId, pstDevRes->stSramCfgInfo.u64phyAddress, u32SramSize, s32Ret);
                    return MI_ERR_VENC_NOT_CONFIG;
                }
                pstDevRes->stSramCfgInfo.u32SramSize = u32SramSize;
            }
        }
    }

    pstConfig->pMmaHandle = pstDevRes->hMiDev;
    g_miSysInternalApis.mi_sys_GetDeviceBaseAddr(pstDevRes->hMiDev, &pstConfig->u64BaseAddr);
    s32Ret = pstHalDevCb->SetDevMmaCb(pstConfig->u32MhalDevId, pstConfig);
    if (s32Ret)
    {
        DBG_ERR(5859, "dev%u config memory callback, s32Ret:0x%x\n", u32DevId, s32Ret);
        return MI_ERR_VENC_NOT_CONFIG;
    }
    if (mi_venc_impl_IsH26xDevice(u32DevId) && pstHalDevCb->SetRgnSize)
    {
        pstHalDevCb->SetRgnSize(pstConfig->u32MhalDevId, MI_VENC_RGN_GetCmdSize());
    }
    if (mi_venc_impl_IsH26xDevice(u32DevId) && pstHalDevCb->SetDevClk)
    {
        if (pstModParam->u32VenClk)
        {
            pstHalDevCb->SetDevClk(pstConfig->u32MhalDevId, pstModParam->u32VenClk, 0);
        }
        if (pstModParam->u32VenRiscClk)
        {
            pstHalDevCb->SetDevClk(pstConfig->u32MhalDevId, pstModParam->u32VenRiscClk, 1);
        }
    }
    if (MI_VENC_CORE_IsJpegDevice(u32DevId) && pstHalDevCb->SetDevClk)
    {
        if (pstModParam->u32JpeClk)
        {
            pstHalDevCb->SetDevClk(pstConfig->u32MhalDevId, pstModParam->u32JpeClk, 0);
        }
    }
    s32Ret = pstHalDevCb->CreateDevice(pstConfig->u32MhalDevId, &hHalDev);
    if (s32Ret)
    {
        DBG_ERR(5893, "dev%u create device s32Ret:0x%x\n", u32DevId, s32Ret);
        return MI_ERR_VENC_INVALID_DEVID;
    }
    pstDevRes->u8UserCnt++;
    pstDevRes->hHalDev = hHalDev;
    s32Ret             = pstHalDevCb->SetDevIsrCb(hHalDev, pstConfig->IsrCB);
    if (s32Ret)
    {
        DBG_ERR(5902, "Unable to set isr callback.\n");
        goto RETURN_DESTROY_MHAL_DEVICE;
    }
    if (mi_venc_impl_IsH26xDevice(u32DevId))
    {
        pstDevRes->u32MaxSramSize = 0;
    }
    pstDevRes->bInitMhal = TRUE;
    return MI_SUCCESS;

RETURN_DESTROY_MHAL_DEVICE:
    if (pstDevRes->hHalDev)
    {
        s32Ret = pstHalDevCb->DestroyDevice(pstDevRes->hHalDev);
        if (s32Ret)
        {
            DBG_ERR(5922, "dev%u destroy device, s32Ret:0x%x\n", u32DevId, s32Ret);
        }
        pstDevRes->hHalDev = NULL;
        pstDevRes->u8UserCnt--;
    }
    return MI_ERR_VENC_NOT_CONFIG;
}

MI_S32 MI_VENC_CORE_CreateDevice(MI_VENC_DEV VeDev)
{
    MI_S32 s32Ret;

    CamOsPrintf("Create mi dev%u\n", VeDev);
    s32Ret = _MI_VENC_CORE_CreateMiDevice(VeDev);
    if (s32Ret)
    {
        DBG_ERR(5941, "Unable to Create mi dev%u\n", VeDev);
        return MI_ERR_VENC_NOT_CONFIG;
    }
    s32Ret = _MI_VENC_CORE_CreateMhalDevice(VeDev);
    if (s32Ret)
    {
        DBG_ERR(5949, "Unable to Create mhal dev%u\n", VeDev);
        return MI_ERR_VENC_NOT_CONFIG;
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_GopSupport(MI_VENC_DEV VeDev)
{
    if (mi_venc_impl_IsH26xDevice(VeDev) || MI_VENC_CORE_IsJpegDevice(VeDev))
    {
        return TRUE;
    }
    return FALSE;
}

static MI_U32 _MI_VENC_CORE_CalcMapInfoBufSize(MI_VENC_IMPL_Dev_e eDevType, MI_VENC_FrameMapInfoType_e eMapInfoType, MI_U32 u32Width, MI_U32 u32Height)
{
    MI_U32 u32Size;
    MI_U8  u8BlockSize;
    MI_U8  u8BytePerUnit;

    switch (eMapInfoType)
    {
        case E_MI_VENC_FRAME_MAPINFO_QP:
            if (eDevType != E_MI_VENC_IMPL_DEV_H264 && eDevType != E_MI_VENC_IMPL_DEV_H265)
            {
                return 0;
            }
            u8BlockSize   = 32;
            u8BytePerUnit = 4;
            break;
        case E_MI_VENC_FRAME_MAPINFO_GRAD:
        default:
            if (eDevType != E_MI_VENC_IMPL_DEV_H264 && eDevType != E_MI_VENC_IMPL_DEV_H265)
            {
                return 0;
            }
            u8BlockSize   = eDevType == E_MI_VENC_IMPL_DEV_H264 ? 32 : 64;
            u8BytePerUnit = 2;
            break;
        case E_MI_VENC_FRAME_MAPINFO_TYPE:
            if (eDevType != E_MI_VENC_IMPL_DEV_H264 && eDevType != E_MI_VENC_IMPL_DEV_H265)
            {
                return 0;
            }
            u8BlockSize   = 32;
            u8BytePerUnit = eDevType == E_MI_VENC_IMPL_DEV_H264 ? 4 : 16;
            break;
    }
    u32Size = (MI_VENC_ALIGN_UP(u32Width, u8BlockSize) / u8BlockSize) * (MI_VENC_ALIGN_UP(u32Height, u8BlockSize) / u8BlockSize) * u8BytePerUnit;
    return u32Size;
}

MI_U32 MI_VENC_CORE_AllocAndSplitMapInfoBuf(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_PHY *pPhyAddr)
{
    MI_S32 s32Ret;
    MI_U8  i;
    MI_U32 u32TotalSize  = 0;
    MI_U32 u32Size[E_MI_VENC_FRAME_MAPINFO_MAX] = {0};
    char   szBufName[32] = {0};

    CamOsSnprintf(szBufName, sizeof(szBufName), "venBlock-%d-%d", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
    for (i = 0; i < E_MI_VENC_FRAME_MAPINFO_MAX; i++)
    {
        u32Size[i] = _MI_VENC_CORE_CalcMapInfoBufSize(pstChnRes->eDevType, i, *pstChnRes->stCtx.pu32MaxW, *pstChnRes->stCtx.pu32MaxH);
        u32Size[i] = MI_VENC_ALIGN_UP(u32Size[i], MI_VENC_MAPINFO_ALIGN);
        u32TotalSize += u32Size[i] * MI_VENC_MAPINFO_BUF_NUM;
    }
    s32Ret = g_miSysInternalApis.mi_sys_PrivateDevChnHeapAlloc(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId, 0, szBufName, u32TotalSize, pPhyAddr, FALSE);
    if (!s32Ret)
    {
        MI_U8  u8BufIdx;
        MI_U32 u32Offset = 0;

        for (i = 0; i < E_MI_VENC_FRAME_MAPINFO_MAX; i++)
        {
            for (u8BufIdx = 0; u8BufIdx < MI_VENC_MAPINFO_BUF_NUM; u8BufIdx++)
            {
                pstChnRes->stMapInfo.stBufArr[u8BufIdx].phyAddr[i] = *pPhyAddr + u32Offset;
                u32Offset += u32Size[i];
            }
        }
        pstChnRes->stMapInfo.PhyAddrBase    = *pPhyAddr;
        pstChnRes->stMapInfo.u32PhyAddrSize = u32TotalSize;
    }
    else
    {
        DBG_ERR(6058, "dev%u chn%u alloc size:%u failed err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, u32TotalSize, s32Ret);
        s32Ret = MI_ERR_VENC_NOMEM;
    }
    return s32Ret;
}

MI_S32 MI_VENC_CORE_EncodeSetMapInfo(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_CORE_TaskInfo_t *pstTaskInfo, MI_VENC_IMPL_MapInfoBuf_t *pstMapInfoBuf)
{
    MI_VENC_CORE_MapInfo_t *pstMapInfo   = &pstChnRes->stMapInfo;
    MI_S32                  s32Ret       = MI_SUCCESS;
    MI_S8                   s8NextBufIdx = -1;
    MI_S8                   s8TempIdx;
    MI_U8                   i;

    if (!pstMapInfo->bEnableBitMap)
    {
        return MI_SUCCESS;
    }
    s8TempIdx = pstMapInfo->s8LastEnqedBufIdx < 0 ? 0 : pstMapInfo->s8LastEnqedBufIdx;
    for (i = 1; i < MI_VENC_MAPINFO_BUF_NUM; i++)
    {
        s8TempIdx = (s8TempIdx + i) % MI_VENC_MAPINFO_BUF_NUM;
        if (s8TempIdx != pstMapInfo->s8LockBufIdxByUsr && s8TempIdx != pstMapInfo->s8LastEnqedBufIdx)
        {
            s8NextBufIdx = s8TempIdx;
            break;
        }
    }
    if (s8NextBufIdx == -1)
    {
        DBG_WRN(6115, "dev%u chn%u s8NextBufIdx:%d MaxBufNum:%d LockIdx=%d LastEnqIdx=%d\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s8NextBufIdx,
                MI_VENC_MAPINFO_BUF_NUM, pstMapInfo->s8LockBufIdxByUsr, pstMapInfo->s8LastEnqedBufIdx);
        return MI_ERR_VENC_BUSY;
    }
    pstMapInfo->s8LastEnqedBufIdx   = s8NextBufIdx;
    pstTaskInfo->s8CurMapInfoBufIdx = s8NextBufIdx;
    for (i = 0; i < E_MI_VENC_FRAME_MAPINFO_MAX; i++)
    {
        if (pstMapInfo->stMapInfoAttr.abEnableMap[i])
        {
            pstMapInfo->stBufArr[s8NextBufIdx].u32Size[i] = _MI_VENC_CORE_CalcMapInfoBufSize(pstChnRes->eDevType, i, pstChnRes->stCtx.u32EncW, pstChnRes->stCtx.u32EncH);
        }
        else
        {
            pstMapInfo->stBufArr[s8NextBufIdx].u32Size[i] = 0;
        }
    }
    *pstMapInfoBuf = pstMapInfo->stBufArr[s8NextBufIdx];
    return s32Ret;
}
