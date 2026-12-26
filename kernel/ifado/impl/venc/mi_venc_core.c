#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "../../interface/include/internal/kernel/mi_common_internal.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/sys/mi_sys_proc_fs_internal.h"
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

MI_BOOL IS_PRINT_MATCH_venc(int level, const char *file, const char *func);

#define MI_PRINT_MATCH IS_PRINT_MATCH_venc

#define MI_VENC_BOOT_TIME_MS() (mi_sys_get_boot_time_in_ns() / 1000000)

#define MI_VENC_ALIGN_UP(val, align) ((((val) + (align)-1) / (align)) * (align))

#define MI_VENC_MAX_DEV_NUM            10
#define MI_VENC_MAX_CHN_NUM            8
#define MI_VENC_MAX_ROI_NUM            16
#define MI_VENC_MAX_CUSTMAP_NUM        3
#define MI_VENC_MAX_SLICE_NUM          16
#define MI_VENC_MAX_FPS                120
#define MI_VENC_MIN_ES_BUF_SIZE        0x4000
#define MI_VENC_ES_BUF_ALIGN           0x1000
#define MI_VENC_ES_MIN_ALLOC_SIZE      0x2000
#define MI_VENC_PARAM_KEEP_FRAMES      8
#define MI_VENC_SMOOTH_WINDOW_CNT      8
#define MI_VENC_STAT_TIME_1S_IN_US     997000
#define MI_VENC_STAT_TIME_10S_IN_US    9995000
#define MI_VENC_JPE_SRAM_LINE_WIDTH    8
#define MI_VENC_JPE_MIN_RING_LINES     128
#define MI_VENC_INVALID_PTS            ((MI_U64)-1)

static const MI_VENC_CORE_DevArray_t g_stDevArray = {
    .eChipIdx = E_MI_SYS_CHIP_IDX_IFADO,
    .dev =
        {
            {TRUE, (1 << E_MI_VENC_IMPL_DEV_H264) | (1 << E_MI_VENC_IMPL_DEV_H265), E_MI_VENC_DEV_ID_H26X},
            {TRUE, (1 << E_MI_VENC_IMPL_DEV_JPEG), E_MI_VENC_DEV_ID_JPEG},
        },
};

MI_VENC_CORE_ModRes_t    g_stModRes;
MI_VENC_UserRcCallback_t g_stVencUserCb;

static MI_S32 _MI_VENC_CORE_CreateMhalDevice(MI_U32 u32DevId);
static MI_S32 _MI_VENC_CORE_CreateMiDevice(MI_U32 u32DevId);

MI_VENC_CORE_DevRes_t *MI_VENC_CORE_GetDevResHandle(MI_VENC_DEV VeDev)
{
    if ((MI_U32)VeDev >= MI_VENC_MAX_DEV_NUM)
    {
        DBG_ERR(187, "Invalid device id:%d\n", VeDev);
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
        DBG_ERR(200, "hHalDev null\n");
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
    if ((MI_U32)VeDev >= MI_VENC_MAX_DEV_NUM)
    {
        DBG_ERR(222, "Invalid device id:%d\n", VeDev);
        CamOsCallStack();
        return NULL;
    }
    if ((MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM)
    {
        DBG_ERR(229, "Invalid channel id:%d\n", VeChn);
        CamOsCallStack();
        return NULL;
    }
    if (!g_stModRes.pastDevRes[VeDev])
    {
        DBG_ERR(236, "dev%u is not created.\n", VeDev);
        return NULL;
    }
    return g_stModRes.pastDevRes[VeDev]->pastChnRes[VeChn];
}

MI_BOOL MI_VENC_CORE_FoundChipIdx(mi_sys_ChipIdx_e eChipIdx)
{
    return g_stDevArray.eChipIdx == eChipIdx;
}

MI_BOOL MI_VENC_CORE_IsChipDevice(MI_VENC_DEV VeDev)
{
    MI_U32 i;

    for (i = 0; i < MI_VENC_MAX_DEV_NUM; i++)
    {
        if (g_stDevArray.dev[i].bEnable && g_stDevArray.dev[i].u32DevId == (MI_U32)VeDev)
        {
            return TRUE;
        }
    }
    return FALSE;
}

static MI_U32 _MI_VENC_CORE_GetMaxChnNum(void)
{
    if (g_stMiVencModParam.max_chn_num < 1 || g_stMiVencModParam.max_chn_num > MI_VENC_MAX_CHN_NUM)
    {
        return MI_VENC_MAX_CHN_NUM;
    }
    return g_stMiVencModParam.max_chn_num;
}

MI_S32 MI_VENC_CORE_IsFrameLost(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_EncResult_t *pstEncResult)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_BOOL                bDropFrame          = FALSE;
    MI_BOOL                bDbgFrmLostInfoMode = MI_VENC_DEBUG_IsDbgFrmLostInfoMode(VeDev, VeChn);
    MI_BOOL                bDbgFrmLostWrnMode  = MI_VENC_DEBUG_IsDbgFrmLostWrnMode(VeDev, VeChn);

    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (bDbgFrmLostInfoMode)
    {
        MI_VENC_INFO(282, "ms[%lld] dev%u chn%u u32OutputBufUsed:%u bIframe:%u\n", MI_VENC_BOOT_TIME_MS(), pstChnRes->pstDevRes->u32DevId,
                 pstChnRes->u32ChnId, pstEncResult->u32OutputBufUsed,
                 pstEncResult->stFrameInfo.eRefType == E_MI_VENC_IMPL_REF_TYPE_BASE_IDR);
    }
    if (!pstChnRes->stFrameLost.bFrmLostOpen || !MI_VENC_CORE_IsH26xDevice(pstChnRes->pstDevRes->u32DevId))
    {
        return MI_SUCCESS;
    }

    if (pstChnRes->stFLCtx.s16DropGap >= 0)
    {
        pstChnRes->stFLCtx.s16DropGap--;
    }
    else if (pstEncResult->stFrameInfo.eRefType != E_MI_VENC_IMPL_REF_TYPE_BASE_IDR)
    {
        MI_U32 u32FrmThr;
        MI_U32 u32CurFrameBytes;

        u32CurFrameBytes = (pstChnRes->stFLCtx.u32WindowBytes + pstEncResult->u32OutputBufUsed
                            - pstChnRes->stFLCtx.u32FrmBytes[pstChnRes->stFLCtx.u16Idx])
                           / (MI_U32)g_stMiVencModParam.frm_lost_win;
        u32FrmThr = pstChnRes->stFLCtx.u32PFrmThr;
        MI_VENC_INFO(310, "ms[%lld] dev%u chn%u u32CurFrameBytes:%d u32FrmThr:%d\n", MI_VENC_BOOT_TIME_MS(), pstChnRes->pstDevRes->u32DevId,
                 pstChnRes->u32ChnId, u32CurFrameBytes, u32FrmThr);
        if (u32CurFrameBytes > u32FrmThr)
        {
            pstChnRes->stFLCtx.s16DropGap = pstChnRes->stFrameLost.u32EncFrmGaps - 1;
            bDropFrame                    = TRUE;
        }
    }
    if (bDropFrame)
    {
        if (bDbgFrmLostWrnMode)
        {
            DBG_WRN(320, "dev%u chn%u Frame Lost\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
        }
        pstChnRes->stFLCtx.u32WindowBytes -= pstChnRes->stFLCtx.u32FrmBytes[pstChnRes->stFLCtx.u16Idx];
        pstChnRes->stFLCtx.u32FrmBytes[pstChnRes->stFLCtx.u16Idx] = 0;
        pstChnRes->stFLCtx.u16Idx++;
        if (pstChnRes->stFLCtx.u16Idx >= g_stMiVencModParam.frm_lost_win)
        {
            pstChnRes->stFLCtx.u16Idx = 0;
        }
        pstChnRes->stFLCtx.u32GopFrmCnt++;
        return MI_ERR_VENC_UNDEFINED;
    }

    if (pstEncResult->stFrameInfo.eRefType != E_MI_VENC_IMPL_REF_TYPE_BASE_IDR)
    {
        pstChnRes->stFLCtx.u32WindowBytes -= pstChnRes->stFLCtx.u32FrmBytes[pstChnRes->stFLCtx.u16Idx];
        pstChnRes->stFLCtx.u32WindowBytes += pstEncResult->u32OutputBufUsed;
        pstChnRes->stFLCtx.u32FrmBytes[pstChnRes->stFLCtx.u16Idx] = pstEncResult->u32OutputBufUsed;
        pstChnRes->stFLCtx.u16Idx++;
        if (pstChnRes->stFLCtx.u16Idx >= g_stMiVencModParam.frm_lost_win)
        {
            pstChnRes->stFLCtx.u16Idx = 0;
        }
        pstChnRes->stFLCtx.u32GopPBytes += pstEncResult->u32OutputBufUsed;
        pstChnRes->stFLCtx.u32GopFrmCnt++;
    }
    else
    {
        MI_U32 u32ByteRate;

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
        if (pstChnRes->stFLCtx.u32LastGopPBytes && !pstChnRes->stFLCtx.u32GopFrmCnt)
        {
            u32ByteRate = pstChnRes->stFLCtx.u32ByteRate;
        }
        else if (pstChnRes->stFLCtx.u32LastGopPBytes)
        {
            u32ByteRate = pstChnRes->stFLCtx.u32LastGopPBytes / pstChnRes->stFLCtx.u32GopFrmCnt * pstChnRes->stCtx.u32SrcFrmRateNum
                          / pstChnRes->stCtx.u32SrcFrmRateDen;
        }
        else if (pstChnRes->stCtx.u32TargetBitrate)
        {
            u32ByteRate = pstChnRes->stCtx.u32TargetBitrate / 8;
        }
        else
        {
            u32ByteRate = pstChnRes->stFrameLost.u32FrmLostBpsThr / 16;
        }
        pstChnRes->stFLCtx.u32ByteRate = u32ByteRate;
        if (!pstChnRes->stFLCtx.u32ByteRate)
        {
            DBG_ERR(382, "0 byte rate\n");
            pstChnRes->stFLCtx.u32ByteRate = 1;
        }
        pstChnRes->stFLCtx.u32IFrmThr =
            (MI_U64)(pstChnRes->stFrameLost.u32FrmLostBpsThr / 8) * pstEncResult->u32OutputBufUsed / pstChnRes->stFLCtx.u32ByteRate;
        MI_VENC_INFO(396, "ms[%lld] u32ByteRate:%d (bps:%d)\n", MI_VENC_BOOT_TIME_MS(), pstChnRes->stFLCtx.u32ByteRate,
                 pstChnRes->stFLCtx.u32ByteRate * 8);
        MI_VENC_INFO(397, "ms[%lld] New I.thr:%d  (%d/%d)\n", MI_VENC_BOOT_TIME_MS(), pstChnRes->stFLCtx.u32IFrmThr,
                 pstChnRes->stFLCtx.u32ByteRate * 8, pstChnRes->stFrameLost.u32FrmLostBpsThr);
        if (pstChnRes->stFLCtx.u32LastGopPBytes && pstChnRes->stFLCtx.u32GopFrmCnt)
        {
            pstChnRes->stFLCtx.u32PFrmThr = (MI_U64)(pstChnRes->stFrameLost.u32FrmLostBpsThr / 8) * pstChnRes->stFLCtx.u32LastGopPBytes
                                            / pstChnRes->stFLCtx.u32ByteRate / pstChnRes->stFLCtx.u32GopFrmCnt;
            MI_VENC_INFO(412, "ms[%lld] GopBytes:%d Last:%d cnt:%d\n", MI_VENC_BOOT_TIME_MS(), pstChnRes->stFLCtx.u32GopPBytes,
                     pstChnRes->stFLCtx.u32LastGopPBytes, pstChnRes->stFLCtx.u32GopFrmCnt);
            MI_VENC_INFO(414, "ms[%lld] New P.thr:%d\n", MI_VENC_BOOT_TIME_MS(), pstChnRes->stFLCtx.u32PFrmThr);
        }
        pstChnRes->stFLCtx.u32GopFrmCnt = 0;
        pstChnRes->stFLCtx.u32GopPBytes = 0;
    }
    return MI_SUCCESS;
}

MI_BOOL MI_VENC_CORE_IsSuperFrame(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_EncResult_t *pstEncResult)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_U32                 u32BitsThr;

    MI_VENC_DEBUG_IsDbgSupFrmInfoMode(VeDev, VeChn);
    MI_VENC_DEBUG_IsDbgSupFrmWrnMode(VeDev, VeChn);
    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    if (pstChnRes->stSuperFrame.eSuperFrmMode == E_MI_VENC_SUPERFRM_NONE)
    {
        return FALSE;
    }
    if (MI_VENC_CORE_IsH26xDevice(pstChnRes->pstDevRes->u32DevId)
        && pstChnRes->stSuperFrame.eSuperFrmMode == E_MI_VENC_SUPERFRM_REENCODE)
    {
        return FALSE;
    }
    if (MI_VENC_CORE_IsJpegDevice(pstChnRes->pstDevRes->u32DevId)
        || pstEncResult->stFrameInfo.eRefType == E_MI_VENC_IMPL_REF_TYPE_BASE_IDR)
    {
        u32BitsThr = pstChnRes->stSuperFrame.u32SuperIFrmBitsThr;
    }
    else
    {
        u32BitsThr = pstChnRes->stSuperFrame.u32SuperPFrmBitsThr;
    }
    if (pstChnRes->eRcPriority == E_MI_VENC_RC_PRIORITY_BITRATE_FIRST
        && pstChnRes->stStat1s.u32Kbps * 1000 < pstChnRes->stCtx.u32TargetBitrate)
    {
        return FALSE;
    }
    MI_VENC_INFO(485, "ms[%lld] dev%u chn%u I_bit:%d\n", MI_VENC_BOOT_TIME_MS(), pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
             pstEncResult->u32OutputBufUsed * 8);
    if (pstEncResult->u32OutputBufUsed * 8 >= u32BitsThr && u32BitsThr)
    {
        MI_VENC_INFO(496, "ms[%lld] Super I Frame: dev%u chn%u bits:%d, thr:%d, times:%d\n", MI_VENC_BOOT_TIME_MS(),
                 pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstEncResult->u32OutputBufUsed * 8, u32BitsThr,
                 pstChnRes->stFLCtx.u8AbortCnt);
        return TRUE;
    }
    return FALSE;
}

void MI_VENC_CORE_ReportChnFps(MI_VENC_Utilization_t *pstUtil, void *pUser)
{
    MI_VENC_CORE_ChnRes_t * pstChnRes = (MI_VENC_CORE_ChnRes_t *)pUser;
    MI_U64                  u64Divisor;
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
    MI_S32  s32Ret  = MI_SUCCESS;
    MI_BOOL bJpegRc = pstAttr->stRcAttr.eRcMode >= E_MI_VENC_RC_MODE_MJPEGCBR && pstAttr->stRcAttr.eRcMode <= E_MI_VENC_RC_MODE_MJPEGFIXQP;

    if (pstAttr->stVeAttr.eType == E_MI_VENC_MODTYPE_JPEGE)
    {
        if (!bJpegRc || !MI_VENC_CORE_IsJpegDevice(VeDev))
        {
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        }
    }
    else if (bJpegRc || MI_VENC_CORE_IsJpegDevice(VeDev))
    {
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
    }
    return s32Ret;
}

MI_S32 MI_VENC_CORE_ValidateResolution(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_U32                     u32PicWidth;
    MI_U32                     u32PicHeight;
    MI_U32                     u32MaxPicWidth;
    MI_U32                     u32MaxPicHeight;
    MI_U32                     u32MhalWidth  = 0;
    MI_U32                     u32MhalHeight = 0;
    MI_U32                     u32AlignW;
    MI_VENC_IMPL_Dev_e         eDevType;
    MI_VENC_CORE_DevRes_t *    pstDevRes;
    MI_VENC_CORE_ChnRes_t *    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_VENC_CORE_ChnRes_t *    pstPrevChnRes;
    MI_VENC_CORE_ChnRes_t *    pstNextChnRes;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb;

    if (!pstAttr)
    {
        DBG_ERR(598, "%s null ptr\n", "pstAttr");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!pstChnRes)
    {
        DBG_ERR(599, "%s null ptr\n", "pstChnRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    switch (pstAttr->stVeAttr.eType)
    {
        case E_MI_VENC_MODTYPE_H264E:
            u32PicWidth     = pstAttr->stVeAttr.stAttrH264e.u32PicWidth;
            u32PicHeight    = pstAttr->stVeAttr.stAttrH264e.u32PicHeight;
            u32MaxPicWidth  = pstAttr->stVeAttr.stAttrH264e.u32MaxPicWidth;
            u32MaxPicHeight = pstAttr->stVeAttr.stAttrH264e.u32MaxPicHeight;
            eDevType        = pstChnRes->eDevType;
            break;
        case E_MI_VENC_MODTYPE_H265E:
            u32PicWidth     = pstAttr->stVeAttr.stAttrH265e.u32PicWidth;
            u32PicHeight    = pstAttr->stVeAttr.stAttrH265e.u32PicHeight;
            u32MaxPicWidth  = pstAttr->stVeAttr.stAttrH265e.u32MaxPicWidth;
            u32MaxPicHeight = pstAttr->stVeAttr.stAttrH265e.u32MaxPicHeight;
            eDevType        = pstChnRes->eDevType;
            break;
        case E_MI_VENC_MODTYPE_JPEGE:
            u32PicWidth     = pstAttr->stVeAttr.stAttrJpeg.u32PicWidth;
            u32PicHeight    = pstAttr->stVeAttr.stAttrJpeg.u32PicHeight;
            u32MaxPicWidth  = pstAttr->stVeAttr.stAttrJpeg.u32MaxPicWidth;
            u32MaxPicHeight = pstAttr->stVeAttr.stAttrJpeg.u32MaxPicHeight;
            eDevType        = pstChnRes->eDevType;
            break;
        default:
            return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (u32PicWidth > u32MaxPicWidth)
    {
        DBG_ERR(633, "Channel width:%d exceeds max channel width:%d\n", u32PicWidth, u32MaxPicWidth);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstDevRes = pstChnRes->pstDevRes;
    if (u32PicHeight > u32MaxPicHeight
        && (MI_U64)MI_VENC_ALIGN_UP(u32PicWidth, 32) * MI_VENC_ALIGN_UP((MI_U64)u32PicHeight, 32)
               > (MI_U64)MI_VENC_ALIGN_UP(u32MaxPicWidth, 32) * MI_VENC_ALIGN_UP((MI_U64)u32MaxPicHeight, 32))
    {
        DBG_ERR(633, "Channel resolution:%dx%d exceeds max channel resolution:%dx%d\n", u32PicWidth, u32PicHeight, u32MaxPicWidth, u32MaxPicHeight);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if ((MI_U64)u32MaxPicWidth * u32MaxPicHeight > (MI_U64)pstDevRes->u32DevMaxWidth * pstDevRes->u32DevMaxHeight)
    {
        DBG_ERR(639, "Channel max resolution(%dx%d) exceeds device max resolution(%dx%d)\n", u32MaxPicWidth, u32MaxPicHeight,
                pstDevRes->u32DevMaxWidth, pstDevRes->u32DevMaxHeight);
        if (pstDevRes->u32DevMaxWidth * pstDevRes->u32DevMaxHeight < pstDevRes->astSpec[eDevType].u32MaxPixel)
        {
            DBG_WRN(644, "Please use MI_VENC_CreateDev to set device%d max width&height, max pixel(%d=%dx%d)\n", pstDevRes->u32DevId,
                    pstDevRes->astSpec[eDevType].u32MaxPixel, pstDevRes->astSpec[eDevType].u32MaxWidth,
                    pstDevRes->astSpec[eDevType].u32MaxPixel / pstDevRes->astSpec[eDevType].u32MaxWidth);
        }
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (u32PicWidth < 128 && !MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId))
    {
        u32AlignW = 2;
    }
    else
    {
        u32AlignW = pstDevRes->stAlign.u32AlignW;
    }
    if ((u32PicWidth & (u32AlignW - 1)) || (u32PicHeight & (pstDevRes->stAlign.u32AlignH - 1)))
    {
        DBG_ERR(665, "Invalid Resolution %dx%d, which should align with %dx%d\n", u32PicWidth, u32PicHeight, pstDevRes->stAlign.u32AlignW,
                pstDevRes->stAlign.u32AlignH);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (u32PicWidth < pstDevRes->astSpec[eDevType].u32MinWidth || u32PicHeight < pstDevRes->astSpec[eDevType].u32MinHeight)
    {
        DBG_ERR(672, "Invalid Resolution %dx%d, MinWidth is %d and MinHeight is %d\n", u32PicWidth, u32PicHeight,
                pstDevRes->astSpec[eDevType].u32MinWidth, pstDevRes->astSpec[eDevType].u32MinHeight);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (u32PicWidth > pstDevRes->astSpec[eDevType].u32MaxWidth
        || (MI_U64)u32PicWidth * u32PicHeight > pstDevRes->astSpec[eDevType].u32MaxPixel)
    {
        DBG_ERR(679, "Invalid Resolution %dx%d, MaxWidth is %d and MaxPixel is %d\n", u32PicWidth, u32PicHeight,
                pstDevRes->astSpec[eDevType].u32MaxWidth, pstDevRes->astSpec[eDevType].u32MaxPixel);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (pstChnRes->bOutPortEn
        && (pstChnRes->stOutPortParam.u32Width > u32PicWidth || pstChnRes->stOutPortParam.u32Height > u32PicHeight))
    {
        DBG_ERR(686, "%dx%d scdn to %dx%d err\n", u32PicWidth, u32PicHeight, pstChnRes->stOutPortParam.u32Width,
                pstChnRes->stOutPortParam.u32Height);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    pstPrevChnRes = pstChnRes->pstPrevChnRes;
    pstHalDevCb   = pstDevRes->pstHalDevCb;
    if (pstPrevChnRes)
    {
        if (u32PicWidth > pstPrevChnRes->stUserDynamicParam.u32SourceW || u32PicHeight > pstPrevChnRes->stUserDynamicParam.u32SourceH)
        {
            DBG_ERR(695, "cur chn %ux%u is bigger than prev chn %ux%u\n", u32PicWidth, u32PicHeight,
                    pstPrevChnRes->stUserDynamicParam.u32SourceW, pstPrevChnRes->stUserDynamicParam.u32SourceH);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (pstPrevChnRes->bStart)
        {
            if (pstHalDevCb->GetResolution && pstHalDevCb->GetResolution(pstPrevChnRes->hInst, &u32MhalWidth, &u32MhalHeight))
            {
                DBG_ERR(708, "dev%u chn%u get prev channel mhal resolution failed!\n", pstDevRes->u32DevId, pstChnRes->u32ChnId);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
            if (u32PicWidth > u32MhalWidth || u32PicHeight > u32MhalHeight)
            {
                DBG_ERR(715, "cur chn %ux%u is bigger than prev chn %ux%u\n", u32PicWidth, u32PicHeight, u32MhalWidth, u32MhalHeight);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
    }
    pstNextChnRes = pstChnRes->pstNextChnRes;
    if (pstNextChnRes)
    {
        if (u32PicWidth < pstNextChnRes->stUserDynamicParam.u32SourceW || u32PicHeight < pstNextChnRes->stUserDynamicParam.u32SourceH)
        {
            DBG_ERR(734, "cur chn %ux%u is smaller than next chn %ux%u\n", u32PicWidth, u32PicHeight,
                    pstNextChnRes->stUserDynamicParam.u32SourceW, pstNextChnRes->stUserDynamicParam.u32SourceH);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (pstNextChnRes->bStart)
        {
            if (pstHalDevCb->GetResolution && pstHalDevCb->GetResolution(pstNextChnRes->hInst, &u32MhalWidth, &u32MhalHeight))
            {
                DBG_ERR(747, "dev%u chn%u get next channel mhal resolution failed!\n", pstDevRes->u32DevId, pstChnRes->u32ChnId);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
            if (u32PicWidth < u32MhalWidth || u32PicHeight < u32MhalHeight)
            {
                DBG_ERR(754, "cur chn %ux%u is smaller than next chn %ux%u\n", u32PicWidth, u32PicHeight, u32MhalWidth, u32MhalHeight);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_ValidBufferSize(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_InOutBuf_t *pstInOutBuf)
{
    MI_U32                        u32InputYUVBuf1Size;
    MI_U32                        u32PicYStride;
    MI_U32                        u32BufHeight;
    MI_U32                        u32AlignTemp;
    MI_U32                        u32Udma;
    MI_U32                        u32YuvStride;
    MI_U32                        u32YuvBufferSizeNeeded;
    MI_U32                        u32MaxRingHeightDiv;
    MI_VENC_CORE_ChnRes_t *       pstChnRes       = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_VENC_CORE_CommonBufInfo_t *pstInputBufInfo = &pstChnRes->stInputBufInfo;

    if (pstInputBufInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || pstInputBufInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU)
    {
        u32PicYStride = MI_VENC_ALIGN_UP(pstInputBufInfo->u16Width * 2, pstChnRes->u8AlignBufW);
    }
    else
    {
        u32PicYStride = MI_VENC_ALIGN_UP(pstInputBufInfo->u16Width, pstChnRes->u8AlignBufW);
    }
    if (pstInputBufInfo->u32Stride[0] < u32PicYStride)
    {
        DBG_WRN(799, "dev%d chn%d buff stride %d is smaller than pic stride %d\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                pstInputBufInfo->u32Stride[0], u32PicYStride);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }

    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_JPEGE)
    {
        input_mode_e eTempInBufMode;

        if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            u32InputYUVBuf1Size = pstInputBufInfo->u32RamSize;
            if (pstInputBufInfo->ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV
                && pstInputBufInfo->ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV422_YVYU)
            {
                u32InputYUVBuf1Size = u32InputYUVBuf1Size * 2 / 3;
            }
            if (pstInputBufInfo->eRam == E_MI_SYS_SRAM)
            {
                u32BufHeight = pstInputBufInfo->u32BufSize / pstInputBufInfo->u32Stride[0];
            }
            else if (pstInputBufInfo->eRam == E_MI_SYS_DRAM)
            {
                u32BufHeight = pstInputBufInfo->u16RingBufRealTotalHeight;
            }
            else
            {
                u32BufHeight = 0;
            }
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
            DBG_WRN(842, "dev%d chn%d InputYUVBufSize %d is smaller than %dx%d\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                    u32InputYUVBuf1Size, u32PicYStride, MI_VENC_ALIGN_UP(u32BufHeight, pstChnRes->u8AlignBufH));
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (pstInOutBuf->eInputMode == E_MI_VENC_IMPL_INPUT_IMI)
        {
            eTempInBufMode = VENC_INPUT_IMI;
            DBG_ERR(856, "input mode %x not support!\n", eTempInBufMode);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (!pstInOutBuf->phyInputYUVBuf1)
        {
            DBG_ERR(862, "JPE Input buffer is not assigned\n");
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (pstInOutBuf->eInputMode == E_MI_VENC_IMPL_INPUT_RING || pstInOutBuf->eInputMode == E_MI_VENC_IMPL_INPUT_IMI)
        {
            if (!pstInOutBuf->pCmdQ)
            {
                DBG_ERR(873, "**********IMI/EMI mode need with CMDQ!**********\n");
            }
            if (pstInputBufInfo->u16Width != pstInputBufInfo->stContentCropWindow.u16Width
                || pstInputBufInfo->u16Height != pstInputBufInfo->stContentCropWindow.u16Height)
            {
                DBG_ERR(882, "JPE input mod[%d] not support crop\n", pstInOutBuf->eInputMode);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
            if (pstInOutBuf->eInputMode == E_MI_VENC_IMPL_INPUT_RING)
            {
                MI_U16 u16BufHeightAlign;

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
                    DBG_ERR(896, "JPE ringbuf height not %d aligned!%d.\n", u16BufHeightAlign, pstInOutBuf->u16RingBufHeight);
                    return MI_ERR_VENC_ILLEGAL_PARAM;
                }
                if (pstInOutBuf->u16RingBufHeight < MI_VENC_JPE_MIN_RING_LINES)
                {
                    DBG_WRN(901, "JPE ringbuf line<%d\n", MI_VENC_JPE_MIN_RING_LINES);
                    return MI_ERR_VENC_ILLEGAL_PARAM;
                }
            }
            else if (pstInputBufInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
                     || pstInputBufInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21)
            {
                if (pstInOutBuf->u32InputYUVBuf1Size < ((pstInputBufInfo->u16Width + 7) >> 3) * 128
                    || pstInOutBuf->u32InputYUVBuf2Size < ((pstInputBufInfo->u16Width + 7) >> 3) * 64)
                {
                    DBG_ERR(922, "%s:%d sram size is not enough, u32SramSize=%d, %d, u32MaxJpegSramSize=%d.\n", __FUNCTION__, 922,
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
                    DBG_ERR(931, "%s:%d sram size is not enough, u32SramSize=%d u32MaxJpegSramSize=%d.\n", __FUNCTION__, 931,
                            pstInOutBuf->u32InputYUVBuf1Size, ((pstInputBufInfo->u16Width + 7) >> 3) * 8);
                    return MI_ERR_VENC_ILLEGAL_PARAM;
                }
            }
            else
            {
                DBG_ERR(937, "%s:%d unknown format=%d \n", __FUNCTION__, 937, pstInputBufInfo->ePixelFormat);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
        if (!pstInOutBuf->phyOutputBuf || !pstInOutBuf->u32OutputBufSize || (pstInOutBuf->phyOutputBuf & 0xF)
            || (pstInOutBuf->u32OutputBufSize & 0xF))
        {
            DBG_ERR(945, "invalid output buffer, Addr:%llx Size:%d\n", pstInOutBuf->phyOutputBuf, pstInOutBuf->u32OutputBufSize);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        return MI_SUCCESS;
    }

    u32MaxRingHeightDiv = pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING && !pstChnRes->pstPrevChnRes;
    u32YuvStride        = pstChnRes->stCtx.u32YuvContentW;
    if (pstChnRes->eInputCompressMode == E_MI_SYS_COMPRESS_MODE_IFC)
    {
        u32AlignTemp = pstChnRes->stCtx.u32YuvContentH * u32YuvStride;
        if (u32MaxRingHeightDiv)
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
        u32Udma      = 32;
        u32YuvStride = (u32YuvStride + 31) & ~31;
        if ((pstInputBufInfo->u32Stride[0] & 31) || pstInputBufInfo->u32Stride[0] < u32YuvStride)
        {
            DBG_ERR(969, "YUVBuf1Stride %u not aligned %u/%u\n", pstInputBufInfo->u32Stride[0], u32Udma, u32YuvStride);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        if (u32MaxRingHeightDiv)
        {
            u32YuvBufferSizeNeeded = pstInputBufInfo->u32Stride[0] * ((pstInputBufInfo->u16Height + 1) >> 1) * 2 / 4;
        }
        else
        {
            u32YuvBufferSizeNeeded = pstInputBufInfo->u32Stride[0] * ((pstChnRes->stCtx.u32YuvContentH + 31) & ~31);
        }
    }
    if (pstInputBufInfo->u32YBufSize < u32YuvBufferSizeNeeded)
    {
        DBG_WRN(1002, "dev%d chn%d InputYUVBufSize %d is smaller than %d\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                pstInputBufInfo->u32YBufSize, u32YuvBufferSizeNeeded);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_VerifyFps(MI_VENC_ChnAttr_t *pstAttr, MI_U32 *pu32FrmRateNum, MI_U32 *pu32FrmRateDen)
{
    MI_U32 *pu32Num;
    MI_U32 *pu32Den;

    switch (pstAttr->stRcAttr.eRcMode)
    {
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
            pu32Num = &pstAttr->stRcAttr.stAttrCbr.u32SrcFrmRateNum;
            pu32Den = &pstAttr->stRcAttr.stAttrCbr.u32SrcFrmRateDen;
            break;
        case E_MI_VENC_RC_MODE_H264FIXQP:
        case E_MI_VENC_RC_MODE_H265FIXQP:
        case E_MI_VENC_RC_MODE_FIXQP:
            pu32Num = &pstAttr->stRcAttr.stAttrFixQp.u32SrcFrmRateNum;
            pu32Den = &pstAttr->stRcAttr.stAttrFixQp.u32SrcFrmRateDen;
            break;
        case E_MI_VENC_RC_MODE_MJPEGCBR:
            pu32Num = &pstAttr->stRcAttr.stAttrMjpegCbr.u32SrcFrmRateNum;
            pu32Den = &pstAttr->stRcAttr.stAttrMjpegCbr.u32SrcFrmRateDen;
            break;
        case E_MI_VENC_RC_MODE_MJPEGVBR:
            pu32Num = &pstAttr->stRcAttr.stAttrMjpegVbr.u32SrcFrmRateNum;
            pu32Den = &pstAttr->stRcAttr.stAttrMjpegVbr.u32SrcFrmRateDen;
            break;
        case E_MI_VENC_RC_MODE_MJPEGFIXQP:
            pu32Num = &pstAttr->stRcAttr.stAttrMjpegFixQp.u32SrcFrmRateNum;
            pu32Den = &pstAttr->stRcAttr.stAttrMjpegFixQp.u32SrcFrmRateDen;
            break;
        default:
            DBG_ERR(1073, "Rc mode:%u unsupport\n", pstAttr->stRcAttr.eRcMode);
            return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (*pu32Den == 0)
    {
        DBG_ERR(1079, "Invalid SrcFrmRateDen:%d. Set to 1\n", *pu32Den);
        *pu32Den = 1;
    }
    if (*pu32Num == 0)
    {
        DBG_ERR(1085, "Invalid SrcFrmRateNum:%d. Set to 30\n", *pu32Num);
        *pu32Num = 30;
    }
    if (*pu32Num / *pu32Den > MI_VENC_MAX_FPS)
    {
        DBG_ERR(1091, "Invalid FPS:%d/%d is over %d, set 30/1 by default\n", *pu32Num, *pu32Den, MI_VENC_MAX_FPS);
        *pu32Num = 30;
        *pu32Den = 1;
    }
    if (pu32FrmRateNum && pu32FrmRateDen)
    {
        *pu32FrmRateNum = *pu32Num;
        *pu32FrmRateDen = *pu32Den;
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_SetResolution(MI_VENC_ChnAttr_t *pstAttr, MI_U32 u32PicWidth, MI_U32 u32PicHeight)
{
    if (!pstAttr)
    {
        DBG_ERR(1110, "%s null ptr\n", "pstAttr");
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
            DBG_ERR(1131, "Unsupport eType:%u\n", pstAttr->stVeAttr.eType);
            return MI_ERR_VENC_NOT_SUPPORT;
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_CheckYuvOutputBufSize(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_SYS_BufInfo_t *pstBufInfo)
{
    MI_U16                 u16AlignW;
    MI_U16                 u16AlignH;
    MI_U32                 u32Width;
    MI_U32                 u32Height;
    MI_VENC_CORE_DevRes_t *pstDevRes;
    MI_VENC_CORE_ChnRes_t *pstNextChnRes;
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (!pstBufInfo)
    {
        return MI_SUCCESS;
    }
    pstDevRes     = pstChnRes->pstDevRes;
    pstNextChnRes = pstChnRes->pstNextChnRes;
    u16AlignW     = pstDevRes->stAlign.stInputFrame420.u32AlignBufW;
    u16AlignH     = pstDevRes->stAlign.stInputFrame420.u32AlignBufH;
    u32Width      = pstBufInfo->stFrameData.u16Width;
    u32Height     = pstBufInfo->stFrameData.u16Height;
    if (pstNextChnRes)
    {
        u32Height = MI_VENC_ALIGN_UP(pstBufInfo->stFrameData.u16Height, u16AlignH);
        u32Width  = MI_VENC_ALIGN_UP(pstBufInfo->stFrameData.u16Width, u16AlignW);
    }
    if (pstBufInfo->stFrameData.u32BufSize < u32Width * u32Height * 3 / 2)
    {
        DBG_ERR(1171, "dev%u chn%u yuv output size: %ux%u over than private pool size: %u, please refine private pool!\n",
                pstDevRes->u32DevId, pstChnRes->u32ChnId, pstBufInfo->stFrameData.u16Width, pstBufInfo->stFrameData.u16Height,
                pstBufInfo->stFrameData.u32BufSize);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (pstNextChnRes && pstNextChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
    {
        if (!pstChnRes->pstPrevChnRes)
        {
            pstDevRes->u16SubChannelMaxStride = pstBufInfo->stFrameData.u32Stride[0];
        }
        if (pstBufInfo->stFrameData.u32Stride[0] != pstDevRes->u16SubChannelMaxStride
            || pstBufInfo->stFrameData.u32Stride[0] != pstBufInfo->stFrameData.u32Stride[1])
        {
            DBG_WRN(1186, "output yuv stride[%u,%u] not equal to %u\n", pstBufInfo->stFrameData.u32Stride[0],
                    pstBufInfo->stFrameData.u32Stride[1], pstDevRes->u16SubChannelMaxStride);
        }
    }
    return MI_SUCCESS;
}

void MI_VENC_CORE_ReleaseFd(MI_COMMON_PollFile_t *c)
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

MI_COMMON_PollFlag_e MI_VENC_CORE_PollFdState(MI_COMMON_PollFile_t *c)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes;

    if (!c)
    {
        DBG_ERR(1222, "PollFile_t is NULL\n");
        return E_MI_COMMON_POLL_NOT_READY;
    }
    pstChnRes = (MI_VENC_CORE_ChnRes_t *)c->private;
    if (!pstChnRes || !pstChnRes->pstPollFile || !pstChnRes->hRingPoolHandle)
    {
        return E_MI_COMMON_POLL_NOT_READY;
    }
    if (pstChnRes->b2PoolExistandSwitchedto2nd && pstChnRes->htmpRingPoolHandle)
    {
        g_mi_sys_internal_apis.mi_sys_Ringpool_GetRecordUnreadNum(pstChnRes->htmpRingPoolHandle, pstChnRes->u32ChnId, FALSE,
                                                                  &pstChnRes->u32RingBufUnreadCount);
    }
    else
    {
        g_mi_sys_internal_apis.mi_sys_Ringpool_GetRecordUnreadNum(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, FALSE,
                                                                  &pstChnRes->u32RingBufUnreadCount);
    }
    if (pstChnRes->u32RingBufUnreadCount)
    {
        pstChnRes->u32PollReadyCnt++;
        return E_MI_COMMON_FRAME_READY_FOR_READ;
    }
    pstChnRes->u32PollFailCnt++;
    return E_MI_COMMON_POLL_NOT_READY;
}

void MI_VENC_CORE_SetPollState(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (pstChnRes && pstChnRes->pstPollFile)
    {
        MI_COMMON_WakeUpClient(&pstChnRes->pstPollFile);
    }
}

static MI_S32 _MI_VENC_CORE_CalChnStdBufsize(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_U32 *pu32Size)
{
    MI_U32 u32Size;

    u32Size = *pstChnRes->stCtx.pu32MaxW * *pstChnRes->stCtx.pu32MaxH;
    if (u32Size / 2 > 0x25800)
    {
        *pu32Size = u32Size / 2;
    }
    else
    {
        *pu32Size = u32Size / 2 * 2;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_CORE_CalChnBufsize(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                 s32Ret    = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (!pstChnRes->u32BufSize)
    {
        s32Ret = _MI_VENC_CORE_CalChnStdBufsize(pstChnRes, &pstChnRes->u32BufSize);
    }
    if (pstChnRes->u32BufSize > (MI_U32) - (MI_S32)MI_VENC_ES_BUF_ALIGN)
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (pstChnRes->u32BufSize < MI_VENC_MIN_ES_BUF_SIZE)
    {
        pstChnRes->u32BufSize = MI_VENC_MIN_ES_BUF_SIZE;
    }
    pstChnRes->u32BufSize = (pstChnRes->u32BufSize + MI_VENC_ES_BUF_ALIGN - 1) & ~(MI_VENC_ES_BUF_ALIGN - 1);
    MI_VENC_INFO(1326, "ms[%lld] dev%u chn%u u32BufSize:0x%x s32Ret:0x%x\n", MI_VENC_BOOT_TIME_MS(), pstChnRes->pstDevRes->u32DevId,
             pstChnRes->u32ChnId, pstChnRes->u32BufSize, s32Ret);
    return s32Ret;
}

static MI_S32 _MI_VENC_CORE_SetBspRingBuffer(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_SYS_RINGPOOL_HANDLE hRingPoolHandle,
                                             MI_VENC_IMPL_Buffer_t *pstBspRingBuffer)
{
    MI_S32                   s32Ret;
    MI_SYS_RingPool_Record_t stRecord;

    CamOsMemset(&stRecord, 0, sizeof(stRecord));
    s32Ret = g_mi_sys_internal_apis.mi_sys_RingPool_GetRingPoolTotalSpace(hRingPoolHandle, &stRecord);
    if (s32Ret == MI_SUCCESS)
    {
        pstBspRingBuffer->u64phyAddress   = stRecord.PA;
        pstBspRingBuffer->pVirtualAddress = stRecord.VA_In_Kernel;
        pstBspRingBuffer->u32Size         = stRecord.u32Length;
        MI_VENC_KMSG(1344, "ms[%lld] dev%u chn%u bsp ring info: 0x%llx 0x%px 0x%x\n", MI_VENC_BOOT_TIME_MS(), pstChnRes->pstDevRes->u32DevId,
                 pstChnRes->u32ChnId, pstBspRingBuffer->u64phyAddress, pstBspRingBuffer->pVirtualAddress, pstBspRingBuffer->u32Size);
    }
    else
    {
        pstChnRes->pstDevRes->bBspRingEnable = FALSE;
        DBG_ERR(1352, "dev%u chn%u bsp ring alloc failed\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
    }
    return s32Ret;
}

MI_S32 MI_VENC_CORE_CreateRingPool(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                   s32Ret              = MI_SUCCESS;
    MI_U8                    u8RingPoolName[32]  = {0};
    MI_VENC_CORE_ChnRes_t *  pstChnRes           = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_SYS_RingPool_Config_t stRingPoolConf;

    s32Ret = _MI_VENC_CORE_CalChnBufsize(VeDev, VeChn);
    if (s32Ret)
    {
        return s32Ret;
    }
    stRingPoolConf.u32Alignment         = pstChnRes->pstDevRes->bBspRingEnable ? 16 : CamOsGetCacheLineSize();
    stRingPoolConf.OnContentAvailable   = NULL;
    stRingPoolConf.OnFreeSpaceAvailable = NULL;
    stRingPoolConf.pDrvPrivateData      = NULL;
    stRingPoolConf.u32RingPoolNum       = pstChnRes->pstDevRes->bBspRingEnable ? 1 : pstChnRes->u8MaxTaskCnt;
    stRingPoolConf.bByFrame             = pstChnRes->stCtx.bByFrame;
    stRingPoolConf.bNonIsrUsageOnly     = FALSE;
    if (!pstChnRes->hRingPoolHandle)
    {
        CamOsSnprintf(u8RingPoolName, sizeof(u8RingPoolName), "%s_%d_%d", "ven_es_out", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
        stRingPoolConf.u32SizeOfPool   = pstChnRes->u32BufSize;
        pstChnRes->u32MinAllocSize     = MI_VENC_ES_MIN_ALLOC_SIZE;
        stRingPoolConf.u32MinAllocSize = MI_VENC_ES_MIN_ALLOC_SIZE;
        CamOsTsemDown(&pstChnRes->stPollSemlock);
        s32Ret = g_mi_sys_internal_apis.mi_sys_RingPool_Create(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId, NULL, u8RingPoolName,
                                                               &stRingPoolConf, &pstChnRes->hRingPoolHandle);
        CamOsTsemUp(&pstChnRes->stPollSemlock);
        if (s32Ret == MI_SUCCESS && pstChnRes->pstDevRes->bBspRingEnable && pstChnRes->hRingPoolHandle)
        {
            s32Ret = _MI_VENC_CORE_SetBspRingBuffer(pstChnRes, pstChnRes->hRingPoolHandle, &pstChnRes->stVencInternalBuf.stOutputEsRringBuf);
        }
    }
    return s32Ret;
}

MI_S32 MI_VENC_CORE_DestroyRingPool(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_SYS_RINGPOOL_HANDLE *phRingPoolHandle)
{
    MI_S32                 s32Ret;
    MI_SYS_RINGPOOL_HANDLE hRingPoolHandle = *phRingPoolHandle;

    *phRingPoolHandle = NULL;
    MI_COMMON_WakeUpClient(&pstChnRes->pstPollFile);
    s32Ret = g_mi_sys_internal_apis.mi_sys_RingPool_Destroy(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId, hRingPoolHandle);
    if (s32Ret)
    {
        DBG_ERR(1804, "mi_sys_RingPool_Destroy error %x\n", s32Ret);
    }
    return s32Ret;
}

static void _MI_VENC_CORE_AllocSmoothWindowInfo(MI_VENC_CORE_SmoothWindowInfo_t *pstSmoothWindowInfo, MI_U8 u8SmoothWindowMaxCnt)
{
    CamOsMemset(pstSmoothWindowInfo, 0, sizeof(MI_VENC_CORE_SmoothWindowInfo_t));
    pstSmoothWindowInfo->u8SmoothWindowMaxCnt   = u8SmoothWindowMaxCnt;
    pstSmoothWindowInfo->pau32SmoothWindowValue = CamOsMemAlloc(u8SmoothWindowMaxCnt * sizeof(MI_U32));
    if (!pstSmoothWindowInfo->pau32SmoothWindowValue)
    {
        return;
    }
    CamOsMemset(pstSmoothWindowInfo->pau32SmoothWindowValue, 0, u8SmoothWindowMaxCnt * sizeof(MI_U32));
}

void MI_VENC_CORE_EncodeSmoothWindowInit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    _MI_VENC_CORE_AllocSmoothWindowInfo(&pstChnRes->stSmoothWindowEncodeInfo.stSmoothWindowEncodeTime, MI_VENC_SMOOTH_WINDOW_CNT);
}

void MI_VENC_CORE_EncodeTimeDeinit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (pstChnRes && pstChnRes->stSmoothWindowEncodeInfo.stSmoothWindowEncodeTime.pau32SmoothWindowValue)
    {
        CamOsMemRelease(pstChnRes->stSmoothWindowEncodeInfo.stSmoothWindowEncodeTime.pau32SmoothWindowValue);
    }
}

void MI_VENC_CORE_EncodeTimeRecordStart(MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    pstChnRes->stSmoothWindowEncodeInfo.u32EncodeFireTimeMs = MI_VENC_BOOT_TIME_MS();
}

static void _MI_VENC_CORE_AppendSmoothWindowValue(MI_VENC_CORE_SmoothWindowInfo_t *pstSmoothWindowInfo, MI_U32 u32Value)
{
    if (!pstSmoothWindowInfo->pau32SmoothWindowValue)
    {
        return;
    }
    pstSmoothWindowInfo->u32SmoothWindowSum -= pstSmoothWindowInfo->pau32SmoothWindowValue[pstSmoothWindowInfo->u8CurSmoothWindowId];
    pstSmoothWindowInfo->pau32SmoothWindowValue[pstSmoothWindowInfo->u8CurSmoothWindowId] = u32Value;
    pstSmoothWindowInfo->u32SmoothWindowSum += u32Value;
    pstSmoothWindowInfo->u8CurSmoothWindowId++;
    if (pstSmoothWindowInfo->u8CurSmoothWindowId >= pstSmoothWindowInfo->u8SmoothWindowMaxCnt)
    {
        pstSmoothWindowInfo->u8CurSmoothWindowId = 0;
    }
    if (pstSmoothWindowInfo->u8SmoothWindowActiveCnt < pstSmoothWindowInfo->u8SmoothWindowMaxCnt)
    {
        pstSmoothWindowInfo->u8SmoothWindowActiveCnt++;
    }
    pstSmoothWindowInfo->u32SmoothValue = pstSmoothWindowInfo->u32SmoothWindowSum / pstSmoothWindowInfo->u8SmoothWindowActiveCnt;
}

void MI_VENC_CORE_EncodeTimeRecordEnd(MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_VENC_CORE_SmoothWindowEncodeInfo_t *pstInfo = &pstChnRes->stSmoothWindowEncodeInfo;

    pstInfo->u32EncodeDoneTimeMs = MI_VENC_BOOT_TIME_MS();
    if (pstInfo->u32EncodeDoneTimeMs > pstInfo->u32EncodeFireTimeMs)
    {
        _MI_VENC_CORE_AppendSmoothWindowValue(&pstInfo->stSmoothWindowEncodeTime,
                                              pstInfo->u32EncodeDoneTimeMs - pstInfo->u32EncodeFireTimeMs);
    }
}

MI_U32 MI_VENC_CORE_GetSmoothEncodeTime(MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    return pstChnRes->stSmoothWindowEncodeInfo.stSmoothWindowEncodeTime.u32SmoothValue;
}

MS_S32 MI_VENC_CORE_MhalReleaseFrame(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_Buffer_t *pstBuffer)
{
    MS_S32                 s32Ret    = MI_SUCCESS;
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_VENC_CORE_DevRes_t *pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);

    if (pstDevRes->pstHalDevCb->ReleaseFrame)
    {
        s32Ret = pstDevRes->pstHalDevCb->ReleaseFrame(pstChnRes->hInst, pstBuffer);
        if (s32Ret)
        {
            DBG_ERR(1582, "err:0x%x\n", s32Ret);
        }
    }
    return s32Ret;
}

MI_VENC_IMPL_Buffer_t *MI_VENC_CORE_GetBspRingBuffer(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_SYS_RingPool_Record_t *pstRingPoolRecord)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    return &pstChnRes->stVencInternalBuf.stOutputEsRringBuf;
}

void MI_VENC_CORE_ReleaseBspRingBuffer(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_SYS_RingPool_Record_t *pstRingPoolRecord)
{
    MI_VENC_IMPL_Buffer_t  stFrameBuf;
    MI_VENC_CORE_ChnRes_t *pstChnRes             = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_VENC_IMPL_Buffer_t *pstCurOutputEsRringBuf = MI_VENC_CORE_GetBspRingBuffer(VeDev, VeChn, pstRingPoolRecord);
    MI_S32                 s32Ret;

    CamOsMemset(&stFrameBuf, 0, sizeof(stFrameBuf));
    if (!pstChnRes->pstDevRes->bBspRingEnable)
    {
        return;
    }
    stFrameBuf.u64phyAddress = pstRingPoolRecord->PA;
    stFrameBuf.u32Size       = pstRingPoolRecord->u32Length;
    MI_VENC_INFO(1623, "ms[%lld] dev%u chn%u phyAddr[0x%llx] BufSize[0x%x] FrmNum: %u\n", MI_VENC_BOOT_TIME_MS(), VeDev, VeChn,
             stFrameBuf.u64phyAddress, stFrameBuf.u32Size, pstChnRes->u32OutFrameCnt);
    s32Ret = MI_VENC_CORE_MhalReleaseFrame(VeDev, VeChn, &stFrameBuf);
    if (s32Ret == MI_SUCCESS && pstChnRes->u32LastBufFullCnt != pstChnRes->u32BufFullIsrCnt)
    {
        pstChnRes->u32LastBufFullCnt = pstChnRes->u32BufFullIsrCnt;
    }

    CamOsMutexLock(&pstChnRes->stJpeRecordMutex);
    while (!CAM_OS_LIST_EMPTY(&pstChnRes->list_entry_jpe_drop_record))
    {
        MI_VENC_CORE_BspRingRecord_t *pstBspRingHeadRecord;
        MI_U64                        u64LastEndPhy;

        u64LastEndPhy = stFrameBuf.u64phyAddress + ((stFrameBuf.u32Size + 15) & ~15);
        do
        {
            if (u64LastEndPhy >= pstCurOutputEsRringBuf->u64phyAddress + pstCurOutputEsRringBuf->u32Size)
            {
                u64LastEndPhy -= pstCurOutputEsRringBuf->u32Size;
            }
            pstBspRingHeadRecord =
                CAM_OS_LIST_FIRST_ENTRY(&pstChnRes->list_entry_jpe_drop_record, MI_VENC_CORE_BspRingRecord_t, record_for_bsp_ring);
        } while (!pstBspRingHeadRecord);
        if (pstBspRingHeadRecord->stFreeSpace.PA != u64LastEndPhy)
        {
            MI_VENC_INFO(1666, "ms[%lld] dev%u chn%u addr fail 0x%llx 0x%llx\n", MI_VENC_BOOT_TIME_MS(), VeDev, VeChn, u64LastEndPhy,
                     pstBspRingHeadRecord->stFreeSpace.PA);
            break;
        }
        stFrameBuf.u64phyAddress = u64LastEndPhy;
        stFrameBuf.u32Size       = pstBspRingHeadRecord->stFreeSpace.u32Length;
        s32Ret                   = MI_VENC_CORE_MhalReleaseFrame(VeDev, VeChn, &stFrameBuf);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1653, "dev%u chn%u ReleaseFrame 0x%llx 0x%x err:0x%x\n", VeDev, VeChn, stFrameBuf.u64phyAddress, stFrameBuf.u32Size,
                    s32Ret);
            break;
        }
        _CAM_OS_LIST_DEL_ENTRY(&pstBspRingHeadRecord->record_for_bsp_ring);
        CamOsMemRelease(pstBspRingHeadRecord);
    }
    CamOsMutexUnlock(&pstChnRes->stJpeRecordMutex);
}

void MI_VENC_CORE_ReleaseRingPoolRecords(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                   s32Ret;
    int                      i;
    MI_SYS_RINGPOOL_HANDLE   hRingPoolHandle;
    MI_SYS_RingPool_Record_t stRecord;
    MI_VENC_CORE_ChnRes_t *  pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    CamOsTsemDown(&pstChnRes->stPollSemlock);
    for (i = 0; i < 2; i++)
    {
        if (i == 0)
        {
            hRingPoolHandle = pstChnRes->b2PoolExistandSwitchedto2nd ? pstChnRes->htmpRingPoolHandle : pstChnRes->hRingPoolHandle;
        }
        else
        {
            if (!pstChnRes->b2PoolExistandSwitchedto2nd)
            {
                break;
            }
            hRingPoolHandle = pstChnRes->hRingPoolHandle;
        }
        if (!hRingPoolHandle)
        {
            continue;
        }
        while (g_mi_sys_internal_apis.mi_sys_RingPool_GetHeadRecordTimeout(hRingPoolHandle, pstChnRes->u32ChnId, &stRecord, TRUE, 0)
               == MI_SUCCESS)
        {
            if (stRecord.u64ExtFlags & 1)
            {
                pstChnRes->u32InternalRlsCnt++;
            }
            g_mi_sys_internal_apis.mi_sys_RingPool_ReleaseHeadRecord(hRingPoolHandle, pstChnRes->u32ChnId, FALSE);
            MI_VENC_CORE_ReleaseBspRingBuffer(VeDev, VeChn, &stRecord);
        }
    }
    pstChnRes->u32LeftStreamBytes = 0;
    if (pstChnRes->htmpRingPoolHandle && pstChnRes->b2PoolExistandSwitchedto2nd && pstChnRes->ref_cnt == 0)
    {
        MI_VENC_CORE_DestroyRingPool(pstChnRes, &pstChnRes->htmpRingPoolHandle);
        pstChnRes->b2PoolExistandSwitchedto2nd = FALSE;
    }
    CamOsTsemUp(&pstChnRes->stPollSemlock);
}

MI_S32 MI_VENC_CORE_FreeCustMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                 s32Ret;
    int                    i;
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    for (i = 0; i < MI_VENC_MAX_CUSTMAP_NUM; i++)
    {
        if (pstChnRes->stCustMap[i].pVirAddr)
        {
            g_mi_sys_internal_apis.mi_sys_UnVmap(pstChnRes->stCustMap[i].pVirAddr);
            pstChnRes->stCustMap[i].pVirAddr = NULL;
        }
        if (pstChnRes->stCustMap[i].phyAddr)
        {
            s32Ret = g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapFree(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId,
                                                                         pstChnRes->stCustMap[i].phyAddr);
            if (s32Ret)
            {
                DBG_ERR(1773, "dev%u chn%u FreeChnHeap err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                return s32Ret;
            }
        }
        pstChnRes->stCustMap[i].phyAddr  = 0;
        pstChnRes->stCustMap[i].pVirAddr = NULL;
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
        CamOsTsemDown(&pstChnRes->stPollSemlock);
        s32Ret = MI_VENC_CORE_DestroyRingPool(pstChnRes, &pstChnRes->hRingPoolHandle);
        CamOsTsemUp(&pstChnRes->stPollSemlock);
    }
    if (pstChnRes->htmpRingPoolHandle)
    {
        s32Ret = MI_VENC_CORE_DestroyRingPool(pstChnRes, &pstChnRes->htmpRingPoolHandle);
        pstChnRes->b2PoolExistandSwitchedto2nd = FALSE;
    }
    pstChnRes->u32MaxStrmCntPreload = -1;
    return s32Ret;
}

MI_S32 MI_VENC_CORE_AllocChnMemory(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_S32                      s32Ret = MI_SUCCESS;
    MI_VENC_IMPL_InternalBuf_t *pstInternalBuf;

    if (MI_VENC_CORE_IsJpegDevice(pstChnRes->pstDevRes->u32DevId))
    {
        MI_U8 au8Name[32] = {0};

        pstInternalBuf = &pstChnRes->stVencInternalBuf;
        CamOsMemset(pstInternalBuf, 0, sizeof(MI_VENC_IMPL_InternalBuf_t));
        pstChnRes->pstDevRes->pstHalDevCb->QueryBufSize(pstChnRes->hInst, pstInternalBuf);
        if (pstInternalBuf->stChannelBuf.u32Size && !pstInternalBuf->stChannelBuf.u64phyAddress
            && !pstInternalBuf->stChannelBuf.pVirtualAddress)
        {
            CamOsSnprintf(au8Name, sizeof(au8Name), "jpe-alg%d", pstChnRes->u32ChnId);
            s32Ret = g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapAlloc(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId, NULL, au8Name,
                                                                          pstInternalBuf->stChannelBuf.u32Size,
                                                                          &pstInternalBuf->stChannelBuf.u64phyAddress, FALSE);
            if (s32Ret)
            {
                DBG_ERR(1853, "dev%u chn%u AllocChnHeap %s err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, au8Name,
                        s32Ret);
                return MI_ERR_VENC_NOTREADY;
            }
            pstInternalBuf->stChannelBuf.pVirtualAddress =
                g_mi_sys_internal_apis.mi_sys_Vmap(pstInternalBuf->stChannelBuf.u64phyAddress, pstInternalBuf->stChannelBuf.u32Size, TRUE);
            if (!pstInternalBuf->stChannelBuf.pVirtualAddress)
            {
                g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapFree(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId,
                                                                    pstInternalBuf->stChannelBuf.u64phyAddress);
                pstInternalBuf->stChannelBuf.u64phyAddress = 0;
                DBG_ERR(1865, "dev%u chn%u null InternalBuf.pVirAddr\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
                return MI_ERR_VENC_NOTREADY;
            }
            MI_VENC_INFO(1869, "ms[%lld] dev%u chn%u InternalBuf:phyAddr[0x%llx] pVirAddr[%px] size[0x%x]\n", MI_VENC_BOOT_TIME_MS(),
                     pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstInternalBuf->stChannelBuf.u64phyAddress,
                     pstInternalBuf->stChannelBuf.pVirtualAddress, pstInternalBuf->stChannelBuf.u32Size);
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_FreeChnMemory(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (!pstChnRes)
    {
        DBG_ERR(1887, "%s null ptr\n", "pstChnRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (MI_VENC_CORE_IsJpegDevice(pstChnRes->pstDevRes->u32DevId))
    {
        if (pstChnRes->stVencInternalBuf.stChannelBuf.pVirtualAddress)
        {
            MI_VENC_DRVCFG_MiSysVFlushInvCache(pstChnRes->stVencInternalBuf.stChannelBuf.pVirtualAddress,
                                               pstChnRes->stVencInternalBuf.stChannelBuf.u32Size);
            g_mi_sys_internal_apis.mi_sys_UnVmap(pstChnRes->stVencInternalBuf.stChannelBuf.pVirtualAddress);
            pstChnRes->stVencInternalBuf.stChannelBuf.pVirtualAddress = NULL;
        }
        if (pstChnRes->stVencInternalBuf.stChannelBuf.u64phyAddress)
        {
            g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapFree(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId,
                                                                pstChnRes->stVencInternalBuf.stChannelBuf.u64phyAddress);
            pstChnRes->stVencInternalBuf.stChannelBuf.u64phyAddress = 0;
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_GetResolution(MI_VENC_ChnAttr_t *pstAttr, MI_U32 *pu32PicWidth, MI_U32 *pu32PicHeight)
{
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
            DBG_ERR(1933, "Unsupport eType:%u\n", pstAttr->stVeAttr.eType);
            return MI_ERR_VENC_NOT_SUPPORT;
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_ClearInterAttrIfResChange(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_U32                 i;
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (!MI_VENC_CORE_IsJpegDevice(pstChnRes->pstDevRes->u32DevId))
    {
        for (i = 0; i < MI_VENC_MAX_ROI_NUM; i++)
        {
            CamOsMemset(&pstChnRes->stRoiAresCfg.astRoiCfg[i], 0, sizeof(MI_VENC_RoiCfg_t));
            pstChnRes->stRoiAresCfg.astRoiCfg[i].u32Index = i;
            pstChnRes->stRoiAresCfg.u32RoiIndexNumberTobeSetFlag |= 1 << i;
        }
        pstChnRes->stRoiAresCfg.u32RoiIndexNumberEnableFlag = 0;
        if (pstChnRes->stAdvCustRcAttr.bEnableQPMap || pstChnRes->stAdvCustRcAttr.bEnableModeMap)
        {
            CamOsMemset(&pstChnRes->stAdvCustRcAttr, 0, sizeof(MI_VENC_AdvCustRcAttr_t));
            pstChnRes->u32SetParam |= MI_VENC_PARAM_ROI_QPMAP;
        }
        pstChnRes->stSplit.bSplitEnable     = FALSE;
        pstChnRes->stSplit.eSliceMode       = E_MI_ONE_SLICE;
        pstChnRes->stSplit.u32SliceRowCount = 0;
        pstChnRes->stSplit.bSliceIrqEnable  = FALSE;
        pstChnRes->stSplit.u8SliceNum       = 1;
        CamOsMemset(&pstChnRes->stCoreFrameIntraFresh, 0, sizeof(ST_HalIntraRefresh));
    }
    else if (pstChnRes->stJpeUserParams.stJpeRstMarkerParams.u32RestartIntervalRowCount)
    {
        pstChnRes->u32SetParam |= MI_VENC_PARAM_RESTART_INTERVAL;
    }
    CamOsMemset(&pstChnRes->stCrop, 0, sizeof(MI_VENC_CropCfg_t));
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_ClearUserAttrIfResChange(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_U32                 i;
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (!MI_VENC_CORE_IsJpegDevice(pstChnRes->pstDevRes->u32DevId))
    {
        for (i = 0; i < MI_VENC_MAX_ROI_NUM; i++)
        {
            CamOsMemset(&pstChnRes->stUserDynamicParam.stUserRoi.astRoiCfg[i], 0, sizeof(MI_VENC_RoiCfg_t));
            pstChnRes->stUserDynamicParam.stUserRoi.astRoiCfg[i].u32Index = i;
            pstChnRes->stUserDynamicParam.stUserRoi.u32RoiIndexNumberTobeSetFlag |= 1 << i;
        }
        pstChnRes->stUserDynamicParam.stUserRoi.u32RoiIndexNumberEnableFlag = 0;
        if (pstChnRes->stAdvCustRcAttr.bEnableQPMap || pstChnRes->stAdvCustRcAttr.bEnableModeMap)
        {
            CamOsMemset(&pstChnRes->stAdvCustRcAttr, 0, sizeof(MI_VENC_AdvCustRcAttr_t));
            pstChnRes->u32SetParam |= MI_VENC_PARAM_ROI_QPMAP;
        }
        pstChnRes->stUserDynamicParam.stUserSplit.bSplitEnable     = FALSE;
        pstChnRes->stUserDynamicParam.stUserSplit.eSliceMode       = E_MI_ONE_SLICE;
        pstChnRes->stUserDynamicParam.stUserSplit.u32SliceRowCount = 0;
        pstChnRes->stUserDynamicParam.stUserSplit.bSliceIrqEnable  = FALSE;
        pstChnRes->stUserDynamicParam.stUserSplit.u8SliceNum       = 1;
        CamOsMemset(&pstChnRes->stUserDynamicParam.stUserFrameIntraFresh, 0, sizeof(ST_HalIntraRefresh));
    }
    else if (pstChnRes->stJpeUserParams.stJpeRstMarkerParams.u32RestartIntervalRowCount)
    {
        pstChnRes->u32SetParam |= MI_VENC_PARAM_RESTART_INTERVAL;
    }
    CamOsMemset(&pstChnRes->stUserDynamicParam.stUserCrop, 0, sizeof(MI_VENC_CropCfg_t));
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_CheckResolution(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U16 u16Width, MI_U16 u16Height)
{
    MI_S32                 s32Ret;
    MI_VENC_ChnAttr_t      stChnAttr;
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    CamOsMemcpy(&stChnAttr, &pstChnRes->stChnAttr, sizeof(MI_VENC_ChnAttr_t));
    s32Ret = MI_VENC_CORE_SetResolution(&stChnAttr, u16Width, u16Height);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(2055, "dev%u chn%u unable to set resolution\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    s32Ret = MI_VENC_CORE_ValidateResolution(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, &stChnAttr);
    if (s32Ret != MI_SUCCESS)
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

void MI_VENC_CORE_AddRecordToBspRingList(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_TaskInfo_t *pstTaskInfo,
                                         MI_SYS_RingPool_Record_t *pNextRecord, MI_BOOL bFromISR, MI_BOOL bContentClosed,
                                         MI_BOOL bSuperFrameDrop)
{
    MI_VENC_CORE_BspRingRecord_t *pstBspRingRecord;
    MI_VENC_CORE_BufFullRecord_t *pstBufFullRecord;
    MI_VENC_CORE_ChnRes_t *       pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (!pstTaskInfo || !pNextRecord)
    {
        pstChnRes->u32ExceptionFlag |= 4;
        return;
    }
    if (MI_VENC_DEBUG_IsDumpOut(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId) && !bContentClosed)
    {
        if (bFromISR)
        {
            pstBufFullRecord = CamOsMemAllocAtomic(sizeof(MI_VENC_CORE_BufFullRecord_t));
        }
        else
        {
            pstBufFullRecord = CamOsMemAlloc(sizeof(MI_VENC_CORE_BufFullRecord_t));
        }
        if (pstBufFullRecord)
        {
            pstBufFullRecord->VA_In_Kernel = pNextRecord->VA_In_Kernel;
            pstBufFullRecord->u32Length    = pNextRecord->u32Length;
            MI_VENC_DEBUG_AddBufferFullRecord(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                                              &pstBufFullRecord->list_entry_record_buf_full);
        }
    }
    if (bFromISR)
    {
        pstBspRingRecord = CamOsMemAllocAtomic(sizeof(MI_VENC_CORE_BspRingRecord_t));
    }
    else
    {
        pstBspRingRecord = CamOsMemAlloc(sizeof(MI_VENC_CORE_BspRingRecord_t));
    }
    if (!pstBspRingRecord)
    {
        pstChnRes->u32ExceptionFlag |= 4;
        return;
    }
    CamOsMemcpy(&pstBspRingRecord->stFreeSpace, pNextRecord, sizeof(MI_SYS_RingPool_Record_t));
    pstBspRingRecord->bContentClosed = bContentClosed;
    if (bFromISR)
    {
        CamOsSpinLockIrqSave(&pstChnRes->spinlock_of_bsp_ring_list);
        CAM_OS_LIST_ADD_TAIL(&pstBspRingRecord->record_for_bsp_ring, &pstTaskInfo->list_entry_record_of_bsp_ring);
        CamOsSpinUnlockIrqRestore(&pstChnRes->spinlock_of_bsp_ring_list);
    }
    else if (bSuperFrameDrop)
    {
        CamOsMutexLock(&pstChnRes->stJpeRecordMutex);
        CAM_OS_LIST_ADD_TAIL(&pstBspRingRecord->record_for_bsp_ring, &pstChnRes->list_entry_jpe_drop_record);
        CamOsMutexUnlock(&pstChnRes->stJpeRecordMutex);
    }
    else
    {
        CamOsSpinLockIrqSave(&pstChnRes->spinlock_of_bsp_ring_list);
        CAM_OS_LIST_ADD_TAIL(&pstBspRingRecord->record_for_bsp_ring, &pstTaskInfo->list_entry_record_of_bsp_ring);
        CamOsSpinUnlockIrqRestore(&pstChnRes->spinlock_of_bsp_ring_list);
    }
}

void MI_VENC_CORE_AppendContentTailRecord(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_TaskInfo_t *pstTaskInfo, MI_BOOL bBufferFull)
{
    MI_S32                        s32Ret;
    struct CamOsListHead_t *      pstPos;
    struct CamOsListHead_t *      pstNext;
    MI_VENC_CORE_BspRingRecord_t *pstBspRingRecord;
    MI_VENC_CORE_ChnRes_t *       pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    CamOsSpinLockIrqSave(&pstChnRes->spinlock_of_bsp_ring_list);
    CAM_OS_LIST_FOR_EACH_SAFE(pstPos, pstNext, &pstTaskInfo->list_entry_record_of_bsp_ring)
    {
        pstBspRingRecord = CAM_OS_LIST_ENTRY(pstPos, MI_VENC_CORE_BspRingRecord_t, record_for_bsp_ring);
        if (bBufferFull && CAM_OS_LIST_IS_LAST(pstPos, &pstTaskInfo->list_entry_record_of_bsp_ring))
        {
            pstBspRingRecord->bContentClosed = TRUE;
            pstBspRingRecord->stFreeSpace.u64ExtFlags |= 1;
        }
        MI_VENC_INFO(2152,
                 "ms[%lld] dev%u chn%u TaskInfo[0x%px] AppendRecord[0x%llx 0x%px 0x%x] ContentClosed[%d] BufferFull[%d] FrameNum[%u]\n",
                 MI_VENC_BOOT_TIME_MS(), pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo,
                 pstBspRingRecord->stFreeSpace.PA, pstBspRingRecord->stFreeSpace.VA_In_Kernel, pstBspRingRecord->stFreeSpace.u32Length,
                 pstBspRingRecord->bContentClosed, bBufferFull, pstChnRes->u32OutFrameCnt);
        s32Ret = g_mi_sys_internal_apis.mi_sys_RingPool_AppendTailContentTailRecord(
            pstTaskInfo->handle, pstChnRes->u32ChnId, FALSE, pstBspRingRecord->bContentClosed, &pstBspRingRecord->stFreeSpace);
        if (s32Ret)
        {
            DBG_ERR(2162, "mi_sys_RingPool_AppendTailContentTailRecord error %x\n", s32Ret);
        }
        CAM_OS_LIST_DEL_INIT(pstPos);
        CamOsMemRelease(pstBspRingRecord);
    }
    CamOsSpinUnlockIrqRestore(&pstChnRes->spinlock_of_bsp_ring_list);
}

void MI_VENC_CORE_JpeRecordBspRingInfo(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_CORE_TaskInfo_t *pstTaskInfo,
                                       MI_VENC_IMPL_EncResult_t *pstEncResult, MI_VENC_IMPL_Status_t *pstStatus, MI_BOOL bFromISR,
                                       MI_BOOL bSuperFrameDrop)
{
    MI_U64 u64Pts = 0;
    MI_U64 phyCurrOutBuf;
    MI_U32 u32CurrOutBufSize;

    if ((!bFromISR && !pstEncResult) || (bFromISR && !pstStatus))
    {
        DBG_ERR(2181, "status null pointer\n");
        CamOsCallStack();
        return;
    }
    if (bFromISR)
    {
        phyCurrOutBuf     = pstStatus->phyCurrOutBuf;
        u32CurrOutBufSize = pstStatus->u32CurrOutBufSize;
    }
    else
    {
        phyCurrOutBuf     = pstEncResult->phyOutputBuf;
        u32CurrOutBufSize = pstEncResult->u32OutputBufUsed - pstTaskInfo->u32HasEncodeSize;
    }
    if (!u32CurrOutBufSize || phyCurrOutBuf < pstTaskInfo->stOutputEsRringBuf.u64phyAddress
        || phyCurrOutBuf >= pstTaskInfo->stOutputEsRringBuf.u64phyAddress + pstTaskInfo->stOutputEsRringBuf.u32Size)
    {
        DBG_ERR(2200, "dev%u chn%u CurrOutBuf: 0x%llx u64phyAddress:0x%llx CurrOutBufSize: 0x%x PoolSize: 0x%x\n",
                pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, phyCurrOutBuf, pstTaskInfo->stOutputEsRringBuf.u64phyAddress,
                u32CurrOutBufSize, pstTaskInfo->stOutputEsRringBuf.u32Size);
        MI_SYS_Proc_BugOn(2204);
        return;
    }

    if (phyCurrOutBuf + u32CurrOutBufSize
        > pstTaskInfo->stOutputEsRringBuf.u64phyAddress + pstTaskInfo->stOutputEsRringBuf.u32Size)
    {
        MI_SYS_RingPool_Record_t stFirstRecord;

        CamOsMemcpy(&stFirstRecord, &pstTaskInfo->stNextFreeSpace, sizeof(MI_SYS_RingPool_Record_t));
        stFirstRecord.PA           = phyCurrOutBuf;
        stFirstRecord.bEndOfStream = FALSE;
        stFirstRecord.VA_In_Kernel =
            (char *)pstTaskInfo->stOutputEsRringBuf.pVirtualAddress + (phyCurrOutBuf - pstTaskInfo->stOutputEsRringBuf.u64phyAddress);
        stFirstRecord.u32Length =
            pstTaskInfo->stOutputEsRringBuf.u64phyAddress + pstTaskInfo->stOutputEsRringBuf.u32Size - phyCurrOutBuf;
        if (bFromISR)
        {
            stFirstRecord.u8PicQP = pstStatus->u8PicQp;
            g_mi_sys_internal_apis.mi_sys_GetCurPts(&u64Pts);
            stFirstRecord.u64Pts = stFirstRecord.u64Pts == MI_VENC_INVALID_PTS ? u64Pts : stFirstRecord.u64Pts;
        }
        else
        {
            stFirstRecord.u64ExtFlags &= ~1ULL;
        }
        MI_VENC_CORE_AddRecordToBspRingList(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo, &stFirstRecord, bFromISR,
                                            FALSE, bSuperFrameDrop);
        pstTaskInfo->stNextFreeSpace.PA           = pstTaskInfo->stOutputEsRringBuf.u64phyAddress;
        pstTaskInfo->stNextFreeSpace.VA_In_Kernel = pstTaskInfo->stOutputEsRringBuf.pVirtualAddress;
        pstTaskInfo->stNextFreeSpace.u32Length    = u32CurrOutBufSize - stFirstRecord.u32Length;
        if (bFromISR)
        {
            pstTaskInfo->stNextFreeSpace.u64Pts =
                pstTaskInfo->stNextFreeSpace.u64Pts == MI_VENC_INVALID_PTS ? u64Pts : pstTaskInfo->stNextFreeSpace.u64Pts;
        }
    }
    else
    {
        pstTaskInfo->stNextFreeSpace.PA = phyCurrOutBuf;
        pstTaskInfo->stNextFreeSpace.VA_In_Kernel =
            (char *)pstTaskInfo->stOutputEsRringBuf.pVirtualAddress + (phyCurrOutBuf - pstTaskInfo->stOutputEsRringBuf.u64phyAddress);
        pstTaskInfo->stNextFreeSpace.u32Length = u32CurrOutBufSize;
        if (bFromISR)
        {
            g_mi_sys_internal_apis.mi_sys_GetCurPts(&u64Pts);
            pstTaskInfo->stNextFreeSpace.u64Pts =
                pstTaskInfo->stNextFreeSpace.u64Pts == MI_VENC_INVALID_PTS ? u64Pts : pstTaskInfo->stNextFreeSpace.u64Pts;
        }
    }
    MI_VENC_CORE_AddRecordToBspRingList(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo, &pstTaskInfo->stNextFreeSpace,
                                        bFromISR, !bFromISR, bSuperFrameDrop);
    MI_VENC_INFO(2265, "ms[%lld] dev%u chn%u TaskInfo 0x%px CurrOutBuf 0x%llx CurrOutBufSize 0x%x FrameNum %u\n", MI_VENC_BOOT_TIME_MS(),
             pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo, phyCurrOutBuf, u32CurrOutBufSize,
             pstChnRes->u32OutFrameCnt);
}

MI_U32 MI_VENC_CORE_GetJpeDropRecordCnt(MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_U32                  u32Cnt = 0;
    struct CamOsListHead_t *pstPos;
    struct CamOsListHead_t *pstNext;

    CamOsMutexLock(&pstChnRes->stJpeRecordMutex);
    CAM_OS_LIST_FOR_EACH_SAFE(pstPos, pstNext, &pstChnRes->list_entry_jpe_drop_record)
    {
        if (CAM_OS_LIST_ENTRY(pstPos, MI_VENC_CORE_BspRingRecord_t, record_for_bsp_ring))
        {
            u32Cnt++;
        }
    }
    CamOsMutexUnlock(&pstChnRes->stJpeRecordMutex);
    return u32Cnt;
}

void MI_VENC_CORE_ReleaseJpeDropRecord(MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    struct CamOsListHead_t *      pstPos;
    struct CamOsListHead_t *      pstNext;
    MI_VENC_CORE_BspRingRecord_t *pstBspRingRecord;

    CamOsMutexLock(&pstChnRes->stJpeRecordMutex);
    CAM_OS_LIST_FOR_EACH_SAFE(pstPos, pstNext, &pstChnRes->list_entry_jpe_drop_record)
    {
        pstBspRingRecord = CAM_OS_LIST_ENTRY(pstPos, MI_VENC_CORE_BspRingRecord_t, record_for_bsp_ring);
        if (pstBspRingRecord)
        {
            _CAM_OS_LIST_DEL_ENTRY(&pstBspRingRecord->record_for_bsp_ring);
            CamOsMemRelease(pstBspRingRecord);
        }
    }
    CamOsMutexUnlock(&pstChnRes->stJpeRecordMutex);
}

void MI_VENC_CORE_ProcessTaskDone(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                  MI_VENC_IMPL_EncResult_t *pstEncResult)
{
    MI_S32                   s32Ret;
    MI_U32                   u32CurEncodeSize;
    MI_VENC_CORE_DevRes_t *  pstDevRes;
    MI_VENC_CORE_ChnRes_t *  pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_VENC_CORE_TaskInfo_t *pstTaskInfo =
        CAM_OS_LIST_FIRST_ENTRY(&pstChnRes->list_head_task_info, MI_VENC_CORE_TaskInfo_t, list_entry_task_info);

    if (pstEncResult->u32OutputBufUsed <= pstTaskInfo->u32HasEncodeSize)
    {
        DBG_ERR(2322, "dev%u chn%u u64SeqNum[%llu] u32OutputBufUsed[0x%x] u32HasEncodeSize[0x%x], buflength[0x%x]\n",
                pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->u64SeqNum, pstEncResult->u32OutputBufUsed,
                pstTaskInfo->u32HasEncodeSize, pstTaskInfo->stNextFreeSpace.u32Length);
        return;
    }
    pstDevRes        = pstChnRes->pstDevRes;
    u32CurEncodeSize = pstEncResult->u32OutputBufUsed - pstTaskInfo->u32HasEncodeSize;
    if (!pstDevRes->bBspRingEnable && u32CurEncodeSize > pstTaskInfo->stNextFreeSpace.u32Length)
    {
        DBG_ERR(2348, "dev%u chn%u SeqNum[%llu] OutputBufUsed[0x%x] HasEncodeSize[0x%x] CurEncodeSize[0x%x] BufSize[0x%x]\n",
                pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->u64SeqNum, pstEncResult->u32OutputBufUsed,
                pstTaskInfo->u32HasEncodeSize, u32CurEncodeSize, pstTaskInfo->stNextFreeSpace.u32Length);
        return;
    }
    MI_VENC_INFO(2355,
             "ms[%lld] dev%u chn%u u64SeqNum[%llu] eRefType[%u] u32OutputBufUsed[0x%x] u32HasEncodeSize[0x%x] u32CurEncodeSize[0x%x] "
             "u32BufSize[0x%x]\n",
             MI_VENC_BOOT_TIME_MS(), pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->u64SeqNum,
             pstEncResult->stFrameInfo.eRefType, pstEncResult->u32OutputBufUsed, pstTaskInfo->u32HasEncodeSize, u32CurEncodeSize,
             pstTaskInfo->stNextFreeSpace.u32Length);

    pstTaskInfo->stNextFreeSpace.u64ExtFlags |= (pstEncResult->stFrameInfo.eRefType << 4) | 1;
    pstTaskInfo->stNextFreeSpace.u32Length = u32CurEncodeSize;
    pstTaskInfo->stNextFreeSpace.u64Pts    = pstInputTask->pastInputPortBufInfo[0]->u64Pts == MI_VENC_INVALID_PTS
                                              ? pstDevRes->last_wakeup_event_US
                                              : pstInputTask->pastInputPortBufInfo[0]->u64Pts;
    pstTaskInfo->stNextFreeSpace.u8PicQP   = pstEncResult->stFrameInfo.u8PicQp;
    pstTaskInfo->stNextFreeSpace.s32PocNum = pstEncResult->stFrameInfo.s32Poc;
    pstChnRes->u8LastQp                    = pstEncResult->stFrameInfo.u8PicQp;
    if (pstDevRes->bBspRingEnable)
    {
        MI_VENC_CORE_JpeRecordBspRingInfo(pstChnRes, pstTaskInfo, pstEncResult, NULL, FALSE, FALSE);
    }
    if (pstEncResult->stFrameInfo.eRefType == E_MI_VENC_IMPL_REF_TYPE_BASE_IDR)
    {
        MI_VENC_DEBUG_SetStartDumpOut(pstDevRes->u32DevId, pstChnRes->u32ChnId);
    }
    MI_VENC_DEBUG_DumpOutputBuf(pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo->stNextFreeSpace.VA_In_Kernel,
                                pstTaskInfo->stNextFreeSpace.u32Length);
    if (pstTaskInfo->bOutputEs && !pstDevRes->bBspRingEnable)
    {
        s32Ret = g_mi_sys_internal_apis.mi_sys_RingPool_AppendTailContentTailRecord(pstTaskInfo->handle, pstChnRes->u32ChnId, FALSE, TRUE,
                                                                                    &pstTaskInfo->stNextFreeSpace);
        if (s32Ret)
        {
            DBG_ERR(2392, "mi_sys_RingPool_AppendTailContentTailRecord error %x\n", s32Ret);
        }
    }
    else if (pstDevRes->bBspRingEnable)
    {
        MI_VENC_CORE_AppendContentTailRecord(VeDev, VeChn, pstTaskInfo, FALSE);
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

    g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0, -1, FALSE);
}

MI_S32 MI_VENC_CORE_FindChnByInstHandle(MI_VENC_DEV eDevId, MHAL_VENC_INST_HANDLE hInst)
{
    int                    i;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_VENC_CORE_DevRes_t *pstDevRes = MI_VENC_CORE_GetDevResHandle(eDevId);

    if (!pstDevRes)
    {
        DBG_ERR(2449, "dev%u is not created.\n", eDevId);
        return MI_ERR_VENC_INVALID_DEVID;
    }
    if (!hInst)
    {
        pstDevRes->s32CacheMmaChn = -1;
        return pstDevRes->s32CacheMmaChn;
    }
    if (pstDevRes->s32CacheMmaChn >= 0 && pstDevRes->s32CacheMmaChn < MI_VENC_MAX_CHN_NUM)
    {
        pstChnRes = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId, pstDevRes->s32CacheMmaChn);
        if (pstChnRes && pstChnRes->hInst == hInst)
        {
            return pstDevRes->s32CacheMmaChn;
        }
    }
    for (i = 0; i < MI_VENC_MAX_CHN_NUM; i++)
    {
        if (pstDevRes->pastChnRes[i] && pstDevRes->pastChnRes[i]->hInst == hInst)
        {
            pstDevRes->s32CacheMmaChn = pstDevRes->pastChnRes[i]->u32ChnId;
            return pstDevRes->s32CacheMmaChn;
        }
    }
    DBG_ERR(2483, "dev%u cannot find available channel by inst handle:0x%px\n", pstDevRes->u32DevId, hInst);
    pstDevRes->s32CacheMmaChn = -1;
    return pstDevRes->s32CacheMmaChn;
}

MI_VENC_CORE_TaskInfo_t *MI_VENC_CORE_GetFreeTaskInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    int                      i;
    MI_VENC_CORE_TaskInfo_t *pstTaskInfo = NULL;
    MI_VENC_CORE_ChnRes_t *  pstChnRes   = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    for (i = 0; i < pstChnRes->u8MaxTaskCnt; i++)
    {
        pstTaskInfo = &pstChnRes->pstTaskInfoPool[i];
        if (!pstTaskInfo->bUsed)
        {
            CamOsMemset(pstTaskInfo, 0, sizeof(MI_VENC_CORE_TaskInfo_t));
            CAM_OS_INIT_LIST_HEAD(&pstTaskInfo->list_entry_task_info);
            CAM_OS_INIT_LIST_HEAD(&pstTaskInfo->list_entry_task_info_of_device);
            CamOsSpinLockIrqSave(&pstChnRes->spinlock_of_bsp_ring_list);
            CAM_OS_INIT_LIST_HEAD(&pstTaskInfo->list_entry_record_of_bsp_ring);
            CamOsSpinUnlockIrqRestore(&pstChnRes->spinlock_of_bsp_ring_list);
            pstTaskInfo->bUsed = TRUE;
            break;
        }
    }
    if (pstChnRes->u8MaxTaskCnt == i)
    {
        MI_SYS_Proc_BugOn(2517);
    }
    return pstTaskInfo;
}

void MI_VENC_CORE_InitDropTaskInfo(MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_VENC_CORE_TaskInfo_t *pstTaskInfo = &pstChnRes->stDropTaskInfo;

    CamOsMemset(pstTaskInfo, 0, sizeof(MI_VENC_CORE_TaskInfo_t));
    CAM_OS_INIT_LIST_HEAD(&pstTaskInfo->list_entry_task_info);
    CAM_OS_INIT_LIST_HEAD(&pstTaskInfo->list_entry_task_info_of_device);
    CAM_OS_INIT_LIST_HEAD(&pstTaskInfo->list_entry_record_of_bsp_ring);
    pstTaskInfo->pstChnRes = pstChnRes;
    CamOsGetMonotonicTime(&pstTaskInfo->stEnqueTime);
}

MI_VENC_CORE_TaskInfo_t *MI_VENC_CORE_GetFirstTaskInfo(MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    if (CAM_OS_LIST_EMPTY(&pstChnRes->list_head_task_info))
    {
        return &pstChnRes->stDropTaskInfo;
    }
    return CAM_OS_LIST_FIRST_ENTRY(&pstChnRes->list_head_task_info, MI_VENC_CORE_TaskInfo_t, list_entry_task_info);
}

void MI_VENC_CORE_PutTaskInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_TaskInfo_t *pstTaskInfo)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (pstTaskInfo)
    {
        CAM_OS_LIST_DEL(&pstTaskInfo->list_entry_task_info);
        CAM_OS_LIST_DEL(&pstTaskInfo->list_entry_task_info_of_device);
        CamOsSpinLockIrqSave(&pstChnRes->spinlock_of_bsp_ring_list);
        CAM_OS_LIST_DEL(&pstTaskInfo->list_entry_record_of_bsp_ring);
        CamOsSpinUnlockIrqRestore(&pstChnRes->spinlock_of_bsp_ring_list);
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
    MI_U8                  u8AlignW;
    MI_U8                  u8AlignH420;
    MI_U8                  u8AlignH422;
    MI_VENC_CORE_DevRes_t *pstDevRes;
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (!pstChnRes || !pstChnRes->pstDevRes)
    {
        DBG_ERR(2558, "null pointer error, pstChnRes:%px\n", pstChnRes);
        return MI_ERR_VENC_NULL_PTR;
    }
    pstDevRes = pstChnRes->pstDevRes;
    if (MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId))
    {
        u8AlignH420 = pstDevRes->stAlign.u32AlighRingH420;
        u8AlignH422 = pstDevRes->stAlign.u32AlighRingH422;
    }
    else
    {
        u8AlignH420 = pstDevRes->stAlign.u32AlignH;
        u8AlignH422 = pstDevRes->stAlign.u32AlignH;
    }
    u8AlignW = pstDevRes->stAlign.u32AlignW;
    pstChnRes->u64BuffAlign =
        ((MI_U64)(0x30000000 | (pstChnRes->u8AlignBufW << 8) | pstChnRes->u8AlignBufH) << 32)
        | (MI_U32)((u8AlignW << 24) | (u8AlignH422 << 16) | (u8AlignW << 8) | u8AlignH420);
    g_mi_sys_internal_apis.mi_sys_SetInputPortSidebandMsg(pstDevRes->hMiDev, VeChn, 0, 0, pstChnRes->u64BuffAlign);
    MI_VENC_INFO(2581, "ms[%lld] dev%u chn%u u8AlignBuffW:%u u8AlignBuffH:%u u8AlignBuff422W:%u u8AlignBuff422H:%u u64Msg:0x%llx\n",
             MI_VENC_BOOT_TIME_MS(), pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, u8AlignW, u8AlignH420, u8AlignW, u8AlignH422,
             pstChnRes->u64BuffAlign);
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_SetInputPortBufExtConf(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_SYS_BindType_e eBindType)
{
    MI_S32                       s32Ret;
    MI_U32                       u32AlignW;
    MI_U32                       u32AlignH;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;
    MI_VENC_CORE_DevRes_t *      pstDevRes;
    MI_VENC_CORE_ChnRes_t *      pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (!pstChnRes || !pstChnRes->pstDevRes)
    {
        DBG_ERR(2597, "null pointer error, pstChnRes:%px\n", pstChnRes);
        return MI_ERR_VENC_NULL_PTR;
    }
    pstDevRes = pstChnRes->pstDevRes;
    CamOsMemset(&stBufExtraConf, 0, sizeof(stBufExtraConf));
    if (MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId))
    {
        MI_VENC_IMPL_InputBufAlign_t *pstAlign420;
        MI_VENC_IMPL_InputBufAlign_t *pstAlign422;

        if (eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            pstAlign420 = &pstDevRes->stAlign.stInputRing420;
            pstAlign422 = &pstDevRes->stAlign.stInputRing422;
        }
        else
        {
            pstAlign420 = &pstDevRes->stAlign.stInputFrame420;
            pstAlign422 = &pstDevRes->stAlign.stInputFrame422;
        }
        u32AlignW = pstAlign422->u32AlignBufW * 2 > pstAlign420->u32AlignBufW ? pstAlign422->u32AlignBufW * 2 : pstAlign420->u32AlignBufW;
        u32AlignH = pstAlign422->u32AlignBufH > pstAlign420->u32AlignBufH ? pstAlign422->u32AlignBufH : pstAlign420->u32AlignBufH;
    }
    else if (eBindType == E_MI_SYS_BIND_TYPE_HW_RING && !pstChnRes->pstPrevChnRes)
    {
        u32AlignW = pstDevRes->stAlign.stInputRing420.u32AlignBufW;
        u32AlignH = pstDevRes->stAlign.stInputRing420.u32AlignBufH;
    }
    else
    {
        u32AlignW = pstDevRes->stAlign.stInputFrame420.u32AlignBufW;
        u32AlignH = pstDevRes->stAlign.stInputFrame420.u32AlignBufH;
    }
    stBufExtraConf.u16BufHAlignment        = u32AlignW;
    stBufExtraConf.u16BufVAlignment        = u32AlignH;
    stBufExtraConf.u16BufChromaAlignment   = 1;
    stBufExtraConf.u16BufCompressAlignment = stBufExtraConf.u16BufHAlignment;
    s32Ret = g_mi_sys_internal_apis.mi_sys_SetInputPortBufExtConf(pstDevRes->hMiDev, pstChnRes->u32ChnId, 0, 0, &stBufExtraConf);
    if (s32Ret)
    {
        DBG_ERR(2652, "dev%u chn%u set BufExtConf err:0x%x\n", pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
    }
    pstChnRes->u8AlignBufW = stBufExtraConf.u16BufHAlignment;
    pstChnRes->u8AlignBufH = stBufExtraConf.u16BufVAlignment;
    MI_VENC_INFO(2659,
             "ms[%lld] dev%u chn%u u16BufHAlignment:%u u16BufVAlignment:%u bClearPadding:%u u16BufChromaAlignment:%u u64BuffAlign:0x%llx\n",
             MI_VENC_BOOT_TIME_MS(), VeDev, VeChn, stBufExtraConf.u16BufHAlignment, stBufExtraConf.u16BufVAlignment,
             stBufExtraConf.bClearPadding, stBufExtraConf.u16BufChromaAlignment, pstChnRes->u64BuffAlign);
    return s32Ret;
}

MI_S32 MI_VENC_CORE_SetRestartInterval(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32                     s32Ret;
    MI_U32                     u32Width;
    MI_U32                     u32Height;
    MI_U32                     u32RowCnt;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb;
    MI_VENC_CORE_ChnRes_t *    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (pstAttr->stVeAttr.eType != E_MI_VENC_MODTYPE_JPEGE)
    {
        return MI_SUCCESS;
    }
    u32Width    = pstChnRes->stCtx.u32EncW;
    u32Height   = pstChnRes->stCtx.u32EncH;
    pstHalDevCb = pstChnRes->pstDevRes->pstHalDevCb;
    u32RowCnt   = pstAttr->stVeAttr.stAttrJpeg.u32RestartMakerPerRowCnt;
    if (u32RowCnt && u32RowCnt < (u32Height + 15) / 16)
    {
        pstChnRes->stJpeUserParams.stJpeRstMarkerParams.u32RestartIntervalRowCount = u32RowCnt;
        pstChnRes->stJpeUserParams.stJpeRstMarkerParams.u32RestartInterval         = (u32Width + 15) / 16 * u32RowCnt;
        pstChnRes->stJpeUserParams.stJpeRstMarkerParams.u8RstIrqEnable             = pstChnRes->stCtx.bByFrame ? FALSE : TRUE;
    }
    else
    {
        DBG_WRN(2690, "Restart Interval Invalid Force disbale rowCount %d %dx%d\n", pstAttr->stVeAttr.stAttrJpeg.u32RestartMakerPerRowCnt,
                u32Width, u32Height);
        CamOsMemset(&pstChnRes->stJpeUserParams.stJpeRstMarkerParams, 0, sizeof(ST_JpeRstMarkerParams));
    }
    if (pstHalDevCb->SetRestartInterval)
    {
        s32Ret = pstHalDevCb->SetRestartInterval(pstChnRes->hInst, &pstChnRes->stJpeUserParams);
        if (s32Ret)
        {
            DBG_ERR(2701, "dev%u chn%u set jpeg restart interval err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
    }
    pstChnRes->u32SliceRowCnt = pstChnRes->stJpeUserParams.stJpeRstMarkerParams.u32RestartIntervalRowCount;
    pstChnRes->bSetSlice      = TRUE;
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_ConfigVeAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (!pstChnRes)
    {
        DBG_ERR(2721, "%s null ptr\n", "pstChnRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstChnRes->u32SetParam |= MI_VENC_PARAM_STREAM | MI_VENC_PARAM_RESOLUTION;
    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
    {
        pstChnRes->u32SetParam |= MI_VENC_PARAM_H264_PROFILE;
    }
    if (pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32RestartMakerPerRowCnt)
    {
        pstChnRes->u32SetParam |= MI_VENC_PARAM_RESTART_INTERVAL;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_CORE_ConfigRcAttr(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_S32                     s32Ret;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb;

    if (!pstChnRes)
    {
        DBG_ERR(2743, "%s null ptr\n", "pstChnRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!pstAttr)
    {
        DBG_ERR(2744, "%s null ptr\n", "pstAttr");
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
                DBG_ERR(2755, "dev%u chn%u set RC err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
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
                DBG_ERR(2767, "dev%u chn%u set RC err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_ConfigInstance(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (!pstChnRes)
    {
        DBG_ERR(2782, "%s null ptr\n", "pstChnRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!pstAttr)
    {
        DBG_ERR(2783, "%s null ptr\n", "pstAttr");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstChnRes->u32SetParam |= MI_VENC_PARAM_STREAM | MI_VENC_PARAM_RESOLUTION | MI_VENC_PARAM_RC_ATTR;
    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
    {
        pstChnRes->u32SetParam |= MI_VENC_PARAM_H264_PROFILE;
    }
    if (pstChnRes->stChnAttr.stVeAttr.stAttrJpeg.u32RestartMakerPerRowCnt)
    {
        pstChnRes->u32SetParam |= MI_VENC_PARAM_RESTART_INTERVAL;
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_SetRoiCfg(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_U32 u32Index)
{
    MI_S32                     s32Ret;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb;

    if (!pstChnRes || u32Index >= MI_VENC_MAX_ROI_NUM)
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (pstChnRes->stRoiAresCfg.u32RoiIndexNumberTobeSetFlag & (1 << u32Index))
    {
        pstHalDevCb = pstChnRes->pstDevRes->pstHalDevCb;
        if (pstHalDevCb->SetRoiCfg)
        {
            s32Ret =
                pstHalDevCb->SetRoiCfg(pstChnRes->hInst, E_MI_VENC_IMPL_ROI_MODE_ROIAREA, &pstChnRes->stRoiAresCfg.astRoiCfg[u32Index]);
            if (s32Ret)
            {
                CamOsMemset(&pstChnRes->stRoiAresCfg.astRoiCfg[u32Index], 0, sizeof(MI_VENC_RoiCfg_t));
                DBG_ERR(2822, "dev%u chn%u set param err 0x%x.\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                return MI_ERR_VENC_UNDEFINED;
            }
        }
        pstChnRes->stRoiAresCfg.u32RoiIndexNumberTobeSetFlag &= ~(1 << u32Index);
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
                DBG_ERR(2847, "dev%u chn%u set param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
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
                DBG_ERR(2859, "dev%u chn%u set RC err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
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
            DBG_ERR(2882, "dev%u chn%u set param err:0x%x.\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
            return MI_ERR_VENC_UNDEFINED;
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_SetCustomMap(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                         s32Ret;
    int                            i;
    MI_VENC_DRVCFG_HalDevCb_t *    pstHalDevCb;
    MI_VENC_CORE_CustMap_t *       pstHwUseMap  = NULL;
    MI_VENC_CORE_CustMap_t *       pstToSetMap  = NULL;
    MI_VENC_CORE_CustMap_t         stCustMap;
    MI_VENC_CORE_CustomerMapInfo_t stCustMapInfo;
    MI_VENC_CORE_ChnRes_t *        pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (!pstChnRes)
    {
        DBG_ERR(2901, "%s null ptr\n", "pstChnRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstHalDevCb = pstChnRes->pstDevRes->pstHalDevCb;
    CamOsMemset(&stCustMap, 0, sizeof(stCustMap));
    for (i = 0; i < MI_VENC_MAX_CUSTMAP_NUM; i++)
    {
        if (pstChnRes->stCustMap[i].eState == E_MI_VENC_CUSTOM_MAP_BUFSTATE_WAIT_TO_SET)
        {
            if (pstToSetMap)
            {
                pstToSetMap->eState = E_MI_VENC_CUSTOM_MAP_BUFSTATE_IDLE;
            }
            pstToSetMap = &pstChnRes->stCustMap[i];
        }
        if (pstChnRes->stCustMap[i].eState == E_MI_VENC_CUSTOM_MAP_BUFSTATE_HW_USE)
        {
            pstHwUseMap = &pstChnRes->stCustMap[i];
        }
    }
    if (pstToSetMap)
    {
        CamOsMemset(&stCustMapInfo, 0, sizeof(stCustMapInfo));
        stCustMapInfo.u32PicWidth  = *pstChnRes->stCtx.pu32MaxW;
        stCustMapInfo.u32PicHeight = *pstChnRes->stCtx.pu32MaxH;
        MI_VENC_CORE_GetCustomMapSize(pstChnRes, &stCustMapInfo);
        pstToSetMap->eState            = E_MI_VENC_CUSTOM_MAP_BUFSTATE_HW_USE;
        stCustMap                      = *pstToSetMap;
        stCustMap.u32Size              = stCustMapInfo.u32CustmapSize;
        stCustMap.enCustomerMapBufType = E_MI_VENC_CUSTOME_ROI_QP_TYPE;
        if (pstHalDevCb->SetCustomerMapBuffer)
        {
            s32Ret = pstHalDevCb->SetCustomerMapBuffer(pstChnRes->hInst, stCustMap);
            if (s32Ret)
            {
                DBG_ERR(2942, "dev%u chn%u set param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                pstToSetMap->eState = E_MI_VENC_CUSTOM_MAP_BUFSTATE_WAIT_TO_SET;
                return MI_ERR_VENC_UNDEFINED;
            }
        }
        if (pstHwUseMap)
        {
            pstHwUseMap->eState = E_MI_VENC_CUSTOM_MAP_BUFSTATE_IDLE;
        }
    }
    MI_VENC_DEBUG_DumpCustMap(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
    pstChnRes->u32SetParam &= ~MI_VENC_PARAM_CUST_MAP;
    return MI_SUCCESS;
}

MI_S32 _MI_VENC_CORE_CalculateVuiTimingInfo(MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_U32 u32FrmRateNum = pstChnRes->stCtx.u32SrcFrmRateNum;
    MI_U32 u32FrmRateDen = pstChnRes->stCtx.u32SrcFrmRateDen;

    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
    {
        MI_VENC_ParamH264VuiTimeInfo_t *pstTimeInfo = &pstChnRes->stH264Vui.stVuiTimeInfo;

        if (pstTimeInfo->u8TimingInfoPresentFlag
            && (!pstTimeInfo->u32TimeScale
                || pstTimeInfo->u32TimeScale != u32FrmRateNum * pstTimeInfo->u32NumUnitsInTick * 2 / u32FrmRateDen))
        {
            pstTimeInfo->u32NumUnitsInTick = 1001;
            pstTimeInfo->u32TimeScale      = u32FrmRateNum * 1001 * 2 / u32FrmRateDen;
            pstChnRes->u32SetParam |= MI_VENC_PARAM_VUI;
            return MI_SUCCESS;
        }
    }
    else if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
    {
        MI_VENC_ParamH265VuiTimeInfo_t *pstTimeInfo = &pstChnRes->stH265Vui.stVuiTimeInfo;

        if (pstTimeInfo->u8TimingInfoPresentFlag
            && (!pstTimeInfo->u32TimeScale || pstTimeInfo->u32TimeScale != u32FrmRateNum * pstTimeInfo->u32NumUnitsInTick / u32FrmRateDen))
        {
            pstTimeInfo->u32NumUnitsInTick = 1001;
            pstTimeInfo->u32TimeScale      = u32FrmRateNum * 1001 / u32FrmRateDen;
            pstChnRes->u32SetParam |= MI_VENC_PARAM_VUI;
            return MI_SUCCESS;
        }
    }
    return -1;
}

static MI_S32 _MI_VENC_CORE_SetSplitInfo(MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32BlockSize;
    MI_U32 u32SliceRow;
    MI_U16 u16BlockRows;
    MI_U8  u8SliceNum;

    if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
    {
        u32BlockSize = 64;
        u32SliceRow  = pstChnRes->stSplit.u32SliceRowCount / 2 + (pstChnRes->stSplit.u32SliceRowCount & 1);
    }
    else if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
    {
        u32BlockSize = 32;
        u32SliceRow  = pstChnRes->stSplit.u32SliceRowCount / 2 + (pstChnRes->stSplit.u32SliceRowCount & 1);
    }
    else
    {
        u32BlockSize = 0;
        u32SliceRow  = 0;
    }
    if (pstChnRes->stSplit.eSliceMode == E_MI_ONE_SLICE)
    {
        goto DISABLE_SPLIT;
    }
    u16BlockRows = MI_VENC_ALIGN_UP(pstChnRes->stCtx.u32EncH, u32BlockSize) / u32BlockSize;
    if (!u16BlockRows)
    {
        goto DISABLE_SPLIT;
    }
    if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING && !pstChnRes->pstPrevChnRes && !pstChnRes->stCtx.bByFrame)
    {
        DBG_WRN(3088, "chn%u is ringmode, can not set SplitEnable without by frame\n", VeChn);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto DISABLE_SPLIT;
    }
    if (u32SliceRow > u16BlockRows)
    {
        DBG_ERR(3094, "chn%d error muti slice param: slice row :0x%x, height in mb 0x%x\n", VeChn, pstChnRes->stSplit.u32SliceRowCount,
                u16BlockRows);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto DISABLE_SPLIT;
    }
    if (pstChnRes->stSplit.u32SliceRowCount & 1)
    {
        DBG_WRN(3104, "chn%d codec %d multislice unit is %d, set rows[%d]->[%d].\n", VeChn, pstChnRes->stChnAttr.stVeAttr.eType,
                u32BlockSize, pstChnRes->stSplit.u32SliceRowCount, u32SliceRow * 2);
        pstChnRes->stSplit.u32SliceRowCount = u32SliceRow * 2;
    }
    u8SliceNum = MI_VENC_ALIGN_UP(u16BlockRows, u32SliceRow) / u32SliceRow;
    if (u8SliceNum > MI_VENC_MAX_SLICE_NUM)
    {
        DBG_ERR(3111, "chn%d multi slice %d>%d(max). height=%d, row=%d\n", VeChn, u8SliceNum, MI_VENC_MAX_SLICE_NUM,
                pstChnRes->stCtx.u32EncH, u32SliceRow);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto DISABLE_SPLIT;
    }
    pstChnRes->stSplit.u8SliceNum = u8SliceNum;
    return MI_SUCCESS;

DISABLE_SPLIT:
    pstChnRes->stSplit.eSliceMode       = E_MI_ONE_SLICE;
    pstChnRes->stSplit.u32SliceRowCount = 0;
    pstChnRes->stSplit.bSplitEnable     = FALSE;
    pstChnRes->stSplit.bSliceIrqEnable  = FALSE;
    pstChnRes->stSplit.u8SliceNum       = 1;
    pstChnRes->u32SetParam |= MI_VENC_PARAM_SPLIT;
    return s32Ret;
}

static MI_S32 _VencWrapperSetIntraRefreshInfo(MI_VENC_CHN VeChn, ST_HalIntraRefresh *pstIntraRefresh, MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8  u8MaxLineNum;
    MI_U8  u8FrameNum;
    MI_U16 u16RefreshLines;

    if (!pstIntraRefresh->u8IntraRefreshSeqEn || !pstChnRes->stCtx.u32EncH)
    {
        goto DISABLE_REFRESH;
    }
    u8MaxLineNum = MI_VENC_ALIGN_UP(pstChnRes->stCtx.u32EncH, pstIntraRefresh->u8IntraRefreshMb) / pstIntraRefresh->u8IntraRefreshMb;
    if (!pstIntraRefresh->u8IntraRefreshLineNum || pstIntraRefresh->u8IntraRefreshLineNum > u8MaxLineNum)
    {
        DBG_ERR(3147, "chn%d Disable IntraRefresh, RefreshLineNum %d invalid. max %d\n", VeChn, pstIntraRefresh->u8IntraRefreshLineNum,
                u8MaxLineNum);
        goto DISABLE_ALL;
    }
    if (pstChnRes->stRefParam.u32Enhance)
    {
        DBG_WRN(3154, "chn%d Disable IntraRefresh, because mutiple layer ref or long term layer ref on\n", VeChn);
        goto DISABLE_ALL;
    }
    u16RefreshLines = pstIntraRefresh->u8IntraRefreshMb * pstIntraRefresh->u8IntraRefreshLineNum;
    u8FrameNum      = MI_VENC_ALIGN_UP(pstChnRes->stCtx.u32EncH, u16RefreshLines) / u16RefreshLines;
    if (u8FrameNum > MI_VENC_MAX_SLICE_NUM)
    {
        DBG_ERR(3161, "chn%d %d>max, height=%d, line=%d\n", VeChn, u8FrameNum, pstChnRes->stCtx.u32EncH,
                pstIntraRefresh->u8IntraRefreshLineNum);
        goto DISABLE_ALL;
    }
    if (u8FrameNum > pstChnRes->stCtx.u32Gop)
    {
        DBG_WRN(3169, "chn%d Disable IntraRefresh, GDR frame :%d>GOP size:%d\n", VeChn, u8FrameNum, pstChnRes->stCtx.u32Gop);
        goto DISABLE_ALL;
    }
    pstIntraRefresh->u8IntraRefreshFrameSliceNum  = u8FrameNum;
    pstIntraRefresh->u8IntraRefreshFrameEn        = FALSE;
    pstIntraRefresh->u8IntraRefreshPictureYPosEnd = u8MaxLineNum;
    pstIntraRefresh->u8IntraRefreshYPosMin        = 0;
    pstIntraRefresh->u8IntraRefreshYPosMax        = 0;
    pstChnRes->bRequestIdr                        = TRUE;
    pstChnRes->stSplit.eSliceMode                 = E_MI_ONE_SLICE;
    pstChnRes->stSplit.u32SliceRowCount           = 0;
    pstChnRes->stSplit.u8SliceNum                 = 1;
    return MI_SUCCESS;

DISABLE_ALL:
    pstChnRes->bRequestIdr              = FALSE;
    pstChnRes->stSplit.bSplitEnable     = FALSE;
    pstChnRes->stSplit.eSliceMode       = E_MI_ONE_SLICE;
    pstChnRes->stSplit.u32SliceRowCount = 0;
    pstChnRes->stSplit.bSliceIrqEnable  = FALSE;
    pstChnRes->stSplit.u8SliceNum       = 1;
    pstChnRes->u32SetParam |= MI_VENC_PARAM_SPLIT;
    s32Ret = E_MI_ERR_NOT_SUPPORT;

DISABLE_REFRESH:
    CamOsMemset(pstIntraRefresh, 0, sizeof(ST_HalIntraRefresh));
    pstChnRes->u32SetParam |= MI_VENC_PARAM_INTRA_REFRESH;
    return s32Ret;
}

MI_S32 MI_VENC_CORE_SetDynamicAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                     s32Ret = MI_SUCCESS;
    MI_U32                     i;
    MI_U32                     u32SetParam;
    MI_VENC_CORE_ChnRes_t *    pstChnRes   = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_VENC_CORE_DevRes_t *    pstDevRes   = pstChnRes->pstDevRes;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb = pstDevRes->pstHalDevCb;

    if (!pstHalDevCb)
    {
        DBG_ERR(3214, "%s null ptr\n", "pstHalDevCb");
        return MI_ERR_VENC_NULL_PTR;
    }
    u32SetParam = pstChnRes->u32SetParam;
    if (!u32SetParam)
    {
        return MI_SUCCESS;
    }
    if (u32SetParam & MI_VENC_PARAM_CROP)
    {
        pstChnRes->stCrop = pstChnRes->stUserDynamicParam.stUserCrop;
    }
    if (u32SetParam & MI_VENC_PARAM_SPLIT)
    {
        pstChnRes->stSplit = pstChnRes->stUserDynamicParam.stUserSplit;
    }
    if (u32SetParam & MI_VENC_PARAM_INTRA_REFRESH)
    {
        pstChnRes->stCoreFrameIntraFresh = pstChnRes->stUserDynamicParam.stUserFrameIntraFresh;
    }
    if (u32SetParam & MI_VENC_PARAM_ROI_AREA)
    {
        pstChnRes->stRoiAresCfg = pstChnRes->stUserDynamicParam.stUserRoi;
    }
    if (u32SetParam & MI_VENC_PARAM_RESOLUTION)
    {
        pstChnRes->stUserDynamicParam.stUserCrop            = pstChnRes->stCrop;
        pstChnRes->stUserDynamicParam.stUserSplit           = pstChnRes->stSplit;
        pstChnRes->stUserDynamicParam.stUserFrameIntraFresh = pstChnRes->stCoreFrameIntraFresh;
        pstChnRes->stUserDynamicParam.stUserRoi             = pstChnRes->stRoiAresCfg;
    }
    if ((u32SetParam
         & (MI_VENC_PARAM_SPLIT | MI_VENC_PARAM_INTRA_REFRESH | MI_VENC_PARAM_CROP | MI_VENC_PARAM_RESOLUTION))
        && MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId))
    {
        _MI_VENC_CORE_SetSplitInfo(VeChn, pstChnRes);
        _VencWrapperSetIntraRefreshInfo(VeChn, &pstChnRes->stCoreFrameIntraFresh, pstChnRes);
    }

    if ((pstChnRes->u32SetParam & MI_VENC_PARAM_STREAM) && pstChnRes->bStart && pstChnRes->bStreamOn)
    {
        if (!CAM_OS_LIST_EMPTY(&pstChnRes->list_head_task_info))
        {
            MI_VENC_INFO(3273, "ms[%lld] dev%u chn%u is busy\n", MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, VeChn);
            return MI_ERR_VENC_BUSY;
        }
        if (pstHalDevCb->StreamOff)
        {
            s32Ret = pstHalDevCb->StreamOff(pstChnRes->hInst);
            if (s32Ret)
            {
                DBG_ERR(3283, "dev%u chn%u STREAM OFF err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                return MI_ERR_VENC_UNDEFINED;
            }
        }
        pstChnRes->bStreamOn = FALSE;
    }

    if (pstChnRes->u32SetParam & MI_VENC_PARAM_RESOLUTION)
    {
        if (MI_VENC_CORE_IsJpegDevice(pstChnRes->pstDevRes->u32DevId))
        {
            pstChnRes->stJpeUserParams.stJpeResolutionParams.u32Width       = pstChnRes->stCtx.u32YuvContentW;
            pstChnRes->stJpeUserParams.stJpeResolutionParams.u32Height      = pstChnRes->stCtx.u32YuvContentH;
            pstChnRes->stJpeUserParams.stJpeResolutionParams.u32CropW       = pstChnRes->stCtx.u32YuvContentW;
            pstChnRes->stJpeUserParams.stJpeResolutionParams.u32CropH       = pstChnRes->stCtx.u32YuvContentH;
            pstChnRes->stJpeUserParams.stJpeResolutionParams.u32CropOffsetX = 0;
            pstChnRes->stJpeUserParams.stJpeResolutionParams.u32CropOffsetY = 0;
            switch (pstChnRes->eInputFormat)
            {
                case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
                    pstChnRes->stJpeUserParams.stJpeResolutionParams.eRawFormat = JPE_RAW_YUYV;
                    break;
                case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
                    pstChnRes->stJpeUserParams.stJpeResolutionParams.eRawFormat = JPE_RAW_YVYU;
                    break;
                case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
                    pstChnRes->stJpeUserParams.stJpeResolutionParams.eRawFormat = JPE_RAW_NV12;
                    break;
                case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
                    pstChnRes->stJpeUserParams.stJpeResolutionParams.eRawFormat = JPE_RAW_NV21;
                    break;
                default:
                    DBG_ERR(3322, "dev%u chn%u error format\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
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
                DBG_ERR(3332, "dev%u chn%u set resolution err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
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
                 && pstChnRes->stUserDynamicParam.u32SourceH == pstChnRes->stCtx.u32YuvContentH)
        {
            pstChnRes->stUserDynamicParam.bSetRes = FALSE;
        }
        else
        {
            DBG_WRN(3371, "yuv new resolution(%dx%d) not equal to user set (%dx%d)\n", pstChnRes->stCtx.u32YuvContentW,
                    pstChnRes->stCtx.u32YuvContentH, pstChnRes->stUserDynamicParam.u32SourceW, pstChnRes->stUserDynamicParam.u32SourceH);
        }
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_RESOLUTION;
    }

    if (pstChnRes->u32SetParam & MI_VENC_PARAM_CROP)
    {
        MI_VENC_Rect_t stRect = pstChnRes->stCrop.stRect;

        if (!pstChnRes->stCrop.bEnable)
        {
            stRect.u32Left   = 0;
            stRect.u32Top    = 0;
            stRect.u32Width  = pstChnRes->stCtx.u32EncW;
            stRect.u32Height = pstChnRes->stCtx.u32EncH;
        }
        if (pstHalDevCb->SetCrop)
        {
            s32Ret = pstHalDevCb->SetCrop(pstChnRes->hInst, &stRect);
            if (s32Ret)
            {
                DBG_ERR(3392, "dev%u chn%u set param err:0x%x. en:%d (%d,%d %dx%d)\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                        s32Ret, pstChnRes->stCrop.bEnable, stRect.u32Left, stRect.u32Top, stRect.u32Width, stRect.u32Height);
                CamOsMemset(&pstChnRes->stCrop, 0, sizeof(MI_VENC_CropCfg_t));
                pstChnRes->stUserDynamicParam.stUserCrop = pstChnRes->stCrop;
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
        }
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_CROP;
    }

    s32Ret = MI_SUCCESS;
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
        s32Ret = MI_VENC_CORE_SetRestartInterval(VeDev, VeChn, &pstChnRes->stChnAttr);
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
    if (pstChnRes->u32SetParam & MI_VENC_PARAM_ROI_AREA)
    {
        for (i = 0; i < MI_VENC_MAX_ROI_NUM; i++)
        {
            s32Ret = MI_VENC_CORE_SetRoiCfg(pstChnRes, i);
        }
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_ROI_AREA;
    }
    if (pstChnRes->u32SetParam & MI_VENC_PARAM_ROI_QPMAP)
    {
        if (pstHalDevCb->SetRoiCfg)
        {
            s32Ret = pstHalDevCb->SetRoiCfg(pstChnRes->hInst, E_MI_VENC_IMPL_ROI_MODE_QPMAP, &pstChnRes->stAdvCustRcAttr);
        }
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_ROI_QPMAP;
    }
    if (pstChnRes->u32SetParam & MI_VENC_PARAM_ROI_BG_FPS)
    {
        if (pstHalDevCb->SetRoiCfg)
        {
            s32Ret = pstHalDevCb->SetRoiCfg(pstChnRes->hInst, E_MI_VENC_IMPL_ROI_MODE_BGFPS, &pstChnRes->stRoiBgFrmRate);
        }
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_ROI_BG_FPS;
    }
    if (pstChnRes->u32SetParam & MI_VENC_PARAM_CUST_MAP)
    {
        MI_VENC_CORE_SetCustomMap(pstDevRes->u32DevId, VeChn);
        pstChnRes->u32SetParam &= ~MI_VENC_PARAM_CUST_MAP;
    }
    if (pstChnRes->u32SetParam & MI_VENC_PARAM_RC_ATTR)
    {
        s32Ret = _MI_VENC_CORE_ConfigRcAttr(pstChnRes, &pstChnRes->stChnAttr);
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
    if (pstChnRes->u32SetParam & MI_VENC_PARAM_USER_DATA)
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
                DBG_ERR(3583, "dev%u chn%u SetVui err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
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
        if (pstHalDevCb->SetCompRatio)
        {
            s32Ret = pstHalDevCb->SetCompRatio(pstChnRes->hInst, g_stMiVencModParam.u32YBuffRatio, g_stMiVencModParam.u32UvBuffRatio);
        }
        if (pstHalDevCb->StreamOn)
        {
            s32Ret = pstHalDevCb->StreamOn(pstChnRes->hInst, &pstChnRes->stVencInternalBuf);
        }
        if (s32Ret)
        {
            DBG_ERR(3619, "dev%u chn%u STREAM_ON err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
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
            DBG_WRN(3635, "dev%u chn%u resolution 0x%x keep more than %d frames\n", pstDevRes->u32DevId, VeChn, pstChnRes->u32SetParam,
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
        DBG_ERR(3654, "dev%u chn%u SetParam err:0x%x\n", pstDevRes->u32DevId, VeChn, s32Ret);
    }
    return s32Ret;
}

void MI_VENC_CORE_StreamOnAllChannel(MI_VENC_CORE_DevRes_t *pstDevRes, MI_VENC_CORE_ChnRes_t *pstLockedChnRes)
{
    MI_S32                     s32Ret = MI_SUCCESS;
    MI_U32                     i;
    MI_U32                     u32RoiIdx;
    MI_VENC_CORE_ChnRes_t *    pstChnRes;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb = pstDevRes->pstHalDevCb;

    if (!pstHalDevCb)
    {
        DBG_ERR(3672, "dev%d pstHalDevCb null ptr\n", pstDevRes->u32DevId);
        return;
    }
    for (i = 0; i < MI_VENC_MAX_CHN_NUM; i++)
    {
        pstChnRes = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId, i);
        if (!pstChnRes || !pstChnRes->bCreate || pstChnRes->pstDevRes != pstDevRes)
        {
            continue;
        }
        if (pstChnRes != pstLockedChnRes)
        {
            CamOsMutexLock(&pstChnRes->semLock);
        }
        if (pstChnRes->bStart)
        {
            if (pstHalDevCb->SetCompRatio)
            {
                s32Ret = pstHalDevCb->SetCompRatio(pstChnRes->hInst, g_stMiVencModParam.u32YBuffRatio, g_stMiVencModParam.u32UvBuffRatio);
            }
            if (pstHalDevCb->StreamOn)
            {
                s32Ret = pstHalDevCb->StreamOn(pstChnRes->hInst, &pstChnRes->stVencInternalBuf);
            }
            if (s32Ret)
            {
                DBG_ERR(3699, "dev%u chn%u temp STREAM on err:0x%x\n", pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
            }
            else
            {
                pstChnRes->bStreamOn = TRUE;
                for (u32RoiIdx = 0; u32RoiIdx < MI_VENC_MAX_ROI_NUM; u32RoiIdx++)
                {
                    s32Ret = MI_VENC_CORE_SetRoiCfg(pstChnRes, u32RoiIdx);
                    if (s32Ret)
                    {
                        DBG_ERR(3714, "dev%u chn%u SetRoiCfg err:0x%x\n", pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
                    }
                }
            }
        }
        if (pstChnRes != pstLockedChnRes)
        {
            CamOsMutexUnlock(&pstChnRes->semLock);
        }
    }
}

void MI_VENC_CORE_DisableChannel(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                 s32Ret;
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    pstChnRes->bPortsOff = TRUE;
    s32Ret = g_mi_sys_internal_apis.mi_sys_DisableInputPort(pstChnRes->pstDevRes->hMiDev, VeChn, 0, 0, 1500);
    if (s32Ret)
    {
        DBG_WRN(3736, "Unable disable dev%u chn%u input port err:0x%x\n", VeDev, VeChn, s32Ret);
    }
    if (MI_VENC_CORE_IsH26xDevice(VeDev))
    {
        s32Ret = g_mi_sys_internal_apis.mi_sys_DisableOutputPort(pstChnRes->pstDevRes->hMiDev, VeChn, 0, 0, -1);
        if (s32Ret)
        {
            DBG_WRN(3745, "Unable disable dev%u chn%u output port err:0x%x\n", VeDev, VeChn, s32Ret);
        }
        s32Ret = g_mi_sys_internal_apis.mi_sys_DisableOutputPort(pstChnRes->pstDevRes->hMiDev, VeChn, 0, 1, -1);
        if (s32Ret)
        {
            DBG_WRN(3752, "Unable disable dev%u chn%u output port err:0x%x\n", VeDev, VeChn, s32Ret);
        }
    }
    s32Ret = g_mi_sys_internal_apis.mi_sys_DisableChannel(pstChnRes->pstDevRes->hMiDev, VeChn);
    if (s32Ret)
    {
        DBG_WRN(3759, "Unable disable dev%u chn%u err:0x%x\n", VeDev, VeChn, s32Ret);
    }
}

MI_S32 MI_VENC_CORE_EnableChannel(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                 s32Ret;
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    pstChnRes->bPortsOff = TRUE;
    s32Ret = g_mi_sys_internal_apis.mi_sys_EnableInputPort(pstChnRes->pstDevRes->hMiDev, VeChn, 0, 0);
    if (s32Ret)
    {
        DBG_WRN(3773, "dev%u chn%u unable enable input port err:0x%x\n", VeDev, VeChn, s32Ret);
        return s32Ret;
    }
    if (MI_VENC_CORE_IsH26xDevice(VeDev))
    {
        s32Ret = g_mi_sys_internal_apis.mi_sys_EnableOutputPort(pstChnRes->pstDevRes->hMiDev, VeChn, 0, 0);
        if (s32Ret)
        {
            DBG_WRN(3782, "dev%u chn%u unable enable output port err:0x%x\n", VeDev, VeChn, s32Ret);
            return s32Ret;
        }
        s32Ret = g_mi_sys_internal_apis.mi_sys_EnableOutputPort(pstChnRes->pstDevRes->hMiDev, VeChn, 0, 1);
        if (s32Ret)
        {
            DBG_WRN(3789, "dev%u chn%u unable enable output port err:0x%x\n", VeDev, VeChn, s32Ret);
            return s32Ret;
        }
    }
    s32Ret = g_mi_sys_internal_apis.mi_sys_EnableChannel(pstChnRes->pstDevRes->hMiDev, VeChn);
    if (s32Ret)
    {
        DBG_WRN(3797, "dev%u chn%u unable enable output err:0x%x\n", VeDev, VeChn, s32Ret);
    }
    else
    {
        pstChnRes->bPortsOff = FALSE;
    }
    return s32Ret;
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
        DBG_ERR(3814, "%s null ptr\n", "pstHalDevCb");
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
        DBG_ERR(3828, "dev%u chn%u not support eType:%u\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                pstChnRes->stChnAttr.stVeAttr.eType);
        return MI_ERR_VENC_NOT_SUPPORT;
    }
    if (pstChnRes->stCtx.bByFrame == TRUE)
    {
        DBG_ERR(3835, "dev%u chn%u bByFrame is true!!!\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
        return MI_ERR_VENC_NOT_PERM;
    }
    stSplit.bSplitEnable    = TRUE;
    stSplit.bSliceIrqEnable = TRUE;
    if (pstHalDevCb->SetSplitCtl)
    {
        s32Ret = pstHalDevCb->SetSplitCtl(pstChnRes->hInst, &stSplit);
        if (s32Ret)
        {
            DBG_ERR(3847, "dev%u chn%u set param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
            return MI_ERR_VENC_UNDEFINED;
        }
    }
    pstChnRes->stUserDynamicParam.stUserSplit = stSplit;
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_UpdateUserAttr(MI_VENC_ChnAttr_t *pstChnAttr, MI_VENC_UserRcChnAttr_t *pstUserAttr)
{
    if (pstChnAttr->stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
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
    else if (pstChnAttr->stVeAttr.eType == E_MI_VENC_MODTYPE_H265E)
    {
        pstUserAttr->u32Gop           = pstChnAttr->stRcAttr.stAttrH265Ubr.u32Gop;
        pstUserAttr->u32PicWidth      = pstChnAttr->stVeAttr.stAttrH265e.u32PicWidth;
        pstUserAttr->u32PicHeight     = pstChnAttr->stVeAttr.stAttrH265e.u32PicHeight;
        pstUserAttr->u32SrcFrmRateNum = pstChnAttr->stRcAttr.stAttrH265Ubr.u32SrcFrmRateNum;
        pstUserAttr->u32SrcFrmRateDen = pstChnAttr->stRcAttr.stAttrH265Ubr.u32SrcFrmRateDen;
        pstUserAttr->u32Bitrate       = pstChnAttr->stRcAttr.stAttrH265Ubr.u32MaxBitRate;
        pstUserAttr->u32MaxQp         = pstChnAttr->stRcAttr.stAttrH265Ubr.u32MaxQp;
        pstUserAttr->u32MinQp         = pstChnAttr->stRcAttr.stAttrH265Ubr.u32MinQp;
        pstUserAttr->eUbrMode         = pstChnAttr->stRcAttr.stAttrH265Ubr.eUbrMode;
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
    MI_VENC_IMPL_NextFrameAttr_t stNextFrameAttr;
    MI_VENC_UserRcEncParam_t     stEncParam;
    MI_VENC_UserRcFrameAttr_t    stFrameAttr;
    MI_VENC_DRVCFG_HalDevCb_t *  pstHalDevCb;
    MI_VENC_CORE_ChnRes_t *      pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    if (!pstChnRes)
    {
        DBG_ERR(3901, "%s null ptr\n", "pstChnRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!pstEncBufs)
    {
        DBG_ERR(3902, "%s null ptr\n", "pstEncBufs");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstHalDevCb = pstChnRes->pstDevRes->pstHalDevCb;
    if (!pstHalDevCb)
    {
        DBG_ERR(3904, "%s null ptr\n", "pstHalDevCb");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!g_stVencUserCb.OnVencUserRcCalc)
    {
        DBG_ERR(3908, "dev%u chn%u Ubr CallBack is null\n", VeDev, VeChn);
        return MI_ERR_VENC_NOT_SUPPORT;
    }
    CamOsMemset(&stNextFrameAttr, 0, sizeof(stNextFrameAttr));
    if (pstHalDevCb->GetNextFrameAttr)
    {
        pstHalDevCb->GetNextFrameAttr(pstChnRes->hInst, &stNextFrameAttr);
    }
    stFrameAttr.bLtrFrame       = stNextFrameAttr.bLTRFrame;
    stFrameAttr.eRefType        = pstEncBufs->bRequestI ? E_MI_VENC_BASE_IDR : stNextFrameAttr.eFrameType;
    stFrameAttr.u32FrameIdx     = stNextFrameAttr.u32FrameIdx;
    stFrameAttr.u32PreFrameBits = pstChnRes->u32PrevSize * 8;
    CamOsMemset(&stEncParam, 0, sizeof(stEncParam));
    s32Ret = g_stVencUserCb.OnVencUserRcCalc(VeDev, VeChn, &stFrameAttr, &stEncParam);
    if (s32Ret)
    {
        DBG_ERR(3933, "dev%u chn%u ubr callback return failed, %d\n", VeDev, VeChn, s32Ret);
        return MI_ERR_VENC_UNDEFINED;
    }
    if (stEncParam.u8FrameQp > pstChnRes->stUserChnAttr.u32MaxQp || stEncParam.u8FrameQp < pstChnRes->stUserChnAttr.u32MinQp)
    {
        DBG_ERR(3940, "dev%u chn%u ubr return Qp[%u] out of range[%u~%u]\n", VeDev, VeChn, stEncParam.u8FrameQp,
                pstChnRes->stUserChnAttr.u32MinQp, pstChnRes->stUserChnAttr.u32MaxQp);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    pstChnRes->stUserEncParam.u8FrameQp         = stEncParam.u8FrameQp;
    pstChnRes->stUserEncParam.u32PicTargetBits  = stEncParam.u32PicTargetBits;
    pstChnRes->stUserEncParam.bDropCurrentFrame = stEncParam.bDropCurrentFrame;
    pstChnRes->stUserEncParam.bForceSkip        = stEncParam.bForceSkip;
    pstEncBufs->stUserRcFrame.u8FrameQP         = stEncParam.u8FrameQp;
    pstEncBufs->stUserRcFrame.u32PicTargetBits  = stEncParam.u32PicTargetBits;
    pstEncBufs->bForceSkip                      = stEncParam.bForceSkip;
    MI_VENC_INFO(3956,
             "ms[%lld] dev%u chn%u bLtrFrame:%d eFrameType:%d u32FrameIdx:%u u32PreFrameBits:%u, u8FrameQp:%u u32PicTargetBits:%u "
             "bDropCurrentFrame:%u bForceSkip:%u\n",
             MI_VENC_BOOT_TIME_MS(), pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, stFrameAttr.bLtrFrame, stFrameAttr.eRefType,
             stFrameAttr.u32FrameIdx, stFrameAttr.u32PreFrameBits, stEncParam.u8FrameQp, stEncParam.u32PicTargetBits,
             stEncParam.bDropCurrentFrame, stEncParam.bForceSkip);
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_ExecUserRcFunc(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (!g_stVencUserCb.OnVencUserRcInit || !g_stVencUserCb.OnVencUserRcDeinit || !g_stVencUserCb.OnVencUserRcCalc
        || !g_stVencUserCb.OnVencUserRcAttrChange)
    {
        DBG_ERR(3974, "dev%u chn%u Ubr CallBack is null\n", VeDev, VeChn);
        return MI_ERR_VENC_NOT_SUPPORT;
    }
    if (pstChnRes->u32UbrFlag & 4)
    {
        switch (pstChnRes->u32UbrFlag & 3)
        {
            case 1:
                s32Ret = g_stVencUserCb.OnVencUserRcDeinit(VeDev, VeChn);
                CamOsMemset(&pstChnRes->stUserChnAttr, 0, sizeof(MI_VENC_UserRcChnAttr_t));
                break;
            case 2:
                s32Ret = g_stVencUserCb.OnVencUserRcInit(VeDev, VeChn, &pstChnRes->stUserChnAttr);
                break;
            case 3:
                s32Ret = g_stVencUserCb.OnVencUserRcAttrChange(VeDev, VeChn, &pstChnRes->stUserChnAttr);
                break;
            default:
                break;
        }
        pstChnRes->u32UbrFlag &= 3;
    }
    return s32Ret;
}

MI_S32 MI_VENC_CORE_ConfigFrcPort(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 u32UserFrcNum, MI_U32 u32UserFrcDen)
{
    MI_S32                  s32Ret;
    MI_U32                  u32SrcFrameRate;
    MI_U32                  u32DstFrameRate;
    MI_SYS_ChnPort_t        stChnPort;
    MI_SYS_ChnPortFrcAttr_t stFrcAttr;
    MI_VENC_CORE_ChnRes_t * pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    u32DstFrameRate = (u32UserFrcNum & 0xFFFF) | (u32UserFrcDen << 16);
    if (g_stMiVencModParam.use_bind_frc && pstChnRes->u32UserFrcDen && pstChnRes->u32UserFrcNum)
    {
        u32SrcFrameRate = (pstChnRes->u32UserFrcNum & 0xFFFF) | (pstChnRes->u32UserFrcDen << 16);
    }
    else
    {
        u32SrcFrameRate = ((u32UserFrcNum - 1) & 0xFFFF) | (u32UserFrcDen << 16);
    }
    CamOsMemset(&stChnPort, 0, sizeof(stChnPort));
    stChnPort.eModId    = E_MI_MODULE_ID_VENC;
    stChnPort.u32DevId  = pstChnRes->pstDevRes->u32DevId;
    stChnPort.u32ChnId  = pstChnRes->u32ChnId;
    stChnPort.u32PortId = 1;
    CamOsMemset(&stFrcAttr, 0, sizeof(stFrcAttr));
    stFrcAttr.eType           = E_MI_SYS_FRC_TYPE_PIPELINE;
    stFrcAttr.eStrategy       = E_MI_SYS_FRC_STRATEGY_BY_PERIOD;
    stFrcAttr.u32SrcFrameRate = u32SrcFrameRate;
    stFrcAttr.u32DstFrameRate = u32DstFrameRate;
    s32Ret                    = g_mi_sys_internal_apis.mi_sys_SetChnOutputPortUserFrc(&stChnPort, &stFrcAttr);
    if (s32Ret)
    {
        DBG_ERR(4036, "dev%u chn%u SetUserFrc err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return E_MI_ERR_FAILED;
    }
    s32Ret = g_mi_sys_internal_apis.mi_sys_SetChnOutputPortDepth(&stChnPort, 2, 4);
    if (s32Ret)
    {
        DBG_ERR(4043, "dev%u chn%u SetPortDepth err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
        return E_MI_ERR_FAILED;
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_TransSysInputTaskToCommonBufferInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                        MI_VENC_CORE_CommonBufInfo_t *pstInputBufInfo)
{
    MI_VENC_CORE_DevRes_t *pstDevRes;
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_SYS_BufInfo_t *     pstInBuf  = pstInputTask->pastInputPortBufInfo[0];

    if (!pstInBuf)
    {
        DBG_ERR(4061, "%s null ptr\n", "pstInBuf");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstDevRes = pstChnRes->pstDevRes;
    if (pstInBuf->eBufType != E_MI_SYS_BUFDATA_FRAME)
    {
        DBG_ERR(4165, "dev%u chn%u unsupport buf type:%d\n", pstDevRes->u32DevId, pstChnRes->u32ChnId, pstInBuf->eBufType);
        return MI_ERR_VENC_NOT_SUPPORT;
    }
    pstInputBufInfo->eBufType       = E_MI_SYS_BUFDATA_FRAME;
    pstInputBufInfo->ePixelFormat   = pstInBuf->stFrameData.ePixelFormat;
    pstInputBufInfo->eCompressMode  = pstInBuf->stFrameData.eCompressMode;
    pstInputBufInfo->ePhylayoutType = pstInBuf->stFrameData.ePhylayoutType;
    pstInputBufInfo->u16Width       = pstInBuf->stFrameData.u16Width;
    pstInputBufInfo->u16Height      = pstInBuf->stFrameData.u16Height;
    CamOsMemcpy(pstInputBufInfo->pVirAddr, pstInBuf->stFrameData.pVirAddr, sizeof(pstInputBufInfo->pVirAddr));
    CamOsMemcpy(pstInputBufInfo->phyAddr, pstInBuf->stFrameData.phyAddr, sizeof(pstInputBufInfo->phyAddr));
    CamOsMemcpy(pstInputBufInfo->u32Stride, pstInBuf->stFrameData.u32Stride, sizeof(pstInputBufInfo->u32Stride));
    pstInputBufInfo->u32BufSize = pstInBuf->stFrameData.u32BufSize;
    if (pstInputBufInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV
        || pstInputBufInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU)
    {
        pstInputBufInfo->u32YBufSize = pstInputBufInfo->u32BufSize;
    }
    else
    {
        pstInputBufInfo->u32YBufSize = pstInputBufInfo->phyAddr[1] - pstInputBufInfo->phyAddr[0];
    }
    pstInputBufInfo->u16RingBufRealTotalHeight = pstInBuf->stFrameData.u16RingBufRealTotalHeight;
    CamOsMemcpy(&pstInputBufInfo->stFrameIspInfo, &pstInBuf->stFrameData.stFrameIspInfo, sizeof(MI_SYS_FrameIspInfo_t));
    CamOsMemcpy(&pstInputBufInfo->stContentCropWindow, &pstInBuf->stFrameData.stContentCropWindow, sizeof(MI_SYS_WindowRect_t));
    MI_VENC_INFO(4095,
             "ms[%lld] dev%u chn%u eBufType:%u ePixelFormat:%u eCompressMode:%u ePhylayoutType:%u u16Width:%u u16Height:%u\n",
             MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, pstChnRes->u32ChnId, pstInputBufInfo->eBufType, pstInputBufInfo->ePixelFormat,
             pstInputBufInfo->eCompressMode, pstInputBufInfo->ePhylayoutType, pstInputBufInfo->u16Width, pstInputBufInfo->u16Height);
    MI_VENC_INFO(4100,
             "ms[%lld] pVirAddr(0x%px 0x%px 0x%px) phyAddr(0x%llx 0x%llx 0x%llx) Stride(%u %u %u) BufSize:0x%x YBufSize:0x%x\n",
             MI_VENC_BOOT_TIME_MS(), pstInputBufInfo->pVirAddr[0], pstInputBufInfo->pVirAddr[1], pstInputBufInfo->pVirAddr[2],
             pstInputBufInfo->phyAddr[0], pstInputBufInfo->phyAddr[1], pstInputBufInfo->phyAddr[2], pstInputBufInfo->u32Stride[0],
             pstInputBufInfo->u32Stride[1], pstInputBufInfo->u32Stride[2], pstInputBufInfo->u32BufSize, pstInputBufInfo->u32YBufSize);
    MI_VENC_INFO(4107, "ms[%lld] RingBufRealTotalHeight:%u ContentCropWindow(%u %u %u %u)\n", MI_VENC_BOOT_TIME_MS(),
             pstInputBufInfo->u16RingBufRealTotalHeight, pstInputBufInfo->stContentCropWindow.u16X,
             pstInputBufInfo->stContentCropWindow.u16Y, pstInputBufInfo->stContentCropWindow.u16Width,
             pstInputBufInfo->stContentCropWindow.u16Height);
    pstInputBufInfo->bDrop             = pstInBuf->bDrop;
    pstInputBufInfo->bEndOfStream      = pstInBuf->bEndOfStream;
    pstInputBufInfo->u64Pts            = pstInBuf->u64Pts;
    pstInputBufInfo->u32SequenceNumber = pstInBuf->u32SequenceNumber;
    pstInputBufInfo->eRam              = pstInputTask->eRam;
    pstInputBufInfo->u32RamSize        = pstInputTask->u32RamSize;
    MI_VENC_INFO(4174, "ms[%lld] dev%u chn%u bDrop:%u bEndOfStream:%u u64Pts:%llu u32SequenceNumber:%u\n", MI_VENC_BOOT_TIME_MS(),
             pstDevRes->u32DevId, pstChnRes->u32ChnId, pstInputBufInfo->bDrop, pstInputBufInfo->bEndOfStream, pstInputBufInfo->u64Pts,
             pstInputBufInfo->u32SequenceNumber);
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_PreResetCodec(MI_VENC_CORE_DevRes_t *pstDevRes, MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_S32                       s32Ret;
    MI_VENC_IMPL_PreResetResult_e ePreResetResult = E_MI_VENC_IMPL_PRE_RESET_FAIL;
    MI_VENC_DRVCFG_HalDevCb_t *   pstHalDevCb;

    if (!MI_VENC_CORE_IsH26xDevice(pstDevRes->u32DevId))
    {
        MI_VENC_DRVCFG_MhalVencEncodeCancel(pstDevRes->u32DevId, pstChnRes->u32ChnId);
        pstDevRes->u32PreResetCount++;
        CamOsGetMonotonicTime(&pstDevRes->stResetTimeStart);
        return -1;
    }
    pstHalDevCb = pstDevRes->pstHalDevCb;
    if ((!g_stMiVencModParam.mi_timeout_reset && !pstChnRes->bOwnerExit) || pstDevRes->bProcessTimeout == TRUE)
    {
        return -1;
    }
    pstDevRes->bProcessTimeout = TRUE;
    if (pstHalDevCb->DevPreReset)
    {
        s32Ret = pstHalDevCb->DevPreReset(pstDevRes->hHalDev, &ePreResetResult);
        if (s32Ret)
        {
            DBG_ERR(4197, "unable to pre reset hal s32Ret:%d\n", s32Ret);
        }
        g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, 0, -1, FALSE);
    }
    DBG_WRN(4202, "ePreResetResult:%u\n", ePreResetResult);
    pstDevRes->u32PreResetCount++;
    CamOsGetMonotonicTime(&pstDevRes->stResetTimeStart);
    return MI_SUCCESS;
}

void MI_VENC_CORE_StreamOffAllChannel(MI_VENC_CORE_DevRes_t *pstDevRes, MI_VENC_CORE_ChnRes_t *pstLockedChnRes)
{
    MI_S32                     s32Ret = MI_SUCCESS;
    MI_U32                     i;
    MI_VENC_CORE_ChnRes_t *    pstChnRes;
    MI_VENC_DRVCFG_HalDevCb_t *pstHalDevCb = pstDevRes->pstHalDevCb;

    if (!pstHalDevCb)
    {
        DBG_ERR(4232, "dev%d pstHalDevCb null ptr\n", pstDevRes->u32DevId);
        return;
    }
    for (i = 0; i < MI_VENC_MAX_CHN_NUM; i++)
    {
        pstChnRes = MI_VENC_CORE_GetChnResHandle(pstDevRes->u32DevId, i);
        if (!pstChnRes || !pstChnRes->bCreate || pstChnRes->pstDevRes != pstDevRes)
        {
            continue;
        }
        if (pstChnRes != pstLockedChnRes)
        {
            CamOsMutexLock(&pstChnRes->semLock);
        }
        if (pstChnRes->bStart)
        {
            if (pstHalDevCb->StreamOff)
            {
                s32Ret = pstHalDevCb->StreamOff(pstChnRes->hInst);
            }
            if (s32Ret)
            {
                DBG_ERR(4256, "dev%u chn%u temp STREAM off err:0x%x\n", pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
            }
            else
            {
                pstChnRes->bStreamOn = FALSE;
            }
        }
        if (pstChnRes != pstLockedChnRes)
        {
            CamOsMutexUnlock(&pstChnRes->semLock);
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
    MI_S32                 s32Ret = MI_SUCCESS;
    MI_U32                 i;
    MI_U32                 u32ChnId;
    MI_U32                 u32Retry = 5;
    MI_BOOL                bAllClear;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MI_VENC_CORE_DevRes_t *pstDevRes = MI_VENC_CORE_GetDevResHandle(u32DevId);

    if (!pstDevRes)
    {
        DBG_ERR(4288, "dev%u is not created.\n", u32DevId);
        return MI_ERR_VENC_UNEXIST;
    }
    if (pstDevRes->bStart)
    {
        while (--u32Retry)
        {
            bAllClear = TRUE;
            for (i = 0; i < pstDevRes->u32MaxChnNum; i++)
            {
                pstChnRes = pstDevRes->pastChnRes[i];
                if (!pstChnRes)
                {
                    continue;
                }
                u32ChnId = pstChnRes->u32ChnId;
                if (g_stModRes.bQuit)
                {
                    pstChnRes->bOwnerExit = TRUE;
                }
                MI_VENC_INFO(4312, "ms[%lld] dev%u pstChnRes:0x%px i:%u chn:%u\n", MI_VENC_BOOT_TIME_MS(), u32DevId, pstChnRes, i, u32ChnId);
                if (pstChnRes->bStart)
                {
                    DBG_WRN(4316, "dev%u chn%u is still running!\n", u32DevId, u32ChnId);
                    s32Ret = MI_VENC_IMPL_StopRecvPic(u32DevId, u32ChnId, NULL);
                    if (s32Ret)
                    {
                        DBG_ERR(4320, "Unable to stop dev%u chn%u\n", u32DevId, u32ChnId);
                        bAllClear = FALSE;
                    }
                }
                if (pstChnRes->bCreate)
                {
                    DBG_WRN(4327, "dev%u chn%u is still created!\n", u32DevId, u32ChnId);
                    s32Ret = MI_VENC_IMPL_DestroyChn(u32DevId, u32ChnId);
                    if (s32Ret)
                    {
                        DBG_ERR(4331, "Unable to destroy dev%u chu%u\n", u32DevId, u32ChnId);
                        bAllClear = FALSE;
                    }
                }
            }
            if (bAllClear)
            {
                break;
            }
            DBG_ERR(4343, "Sleep 1000\n");
            CamOsMsSleepInterruptible(1000);
        }
        if (!u32Retry)
        {
            DBG_WRN(4349, "dev%d is busy\n", u32DevId);
            return MI_ERR_VENC_BUSY;
        }
    }
    pstDevRes->bStart = FALSE;
    return s32Ret;
}

static MI_S32 _MI_VENC_CORE_DestroyMhalDevice(MI_U32 u32DevId, MI_VENC_IMPL_Dev_e eDevType)
{
    MI_S32                 s32Ret    = MI_SUCCESS;
    MI_VENC_CORE_DevRes_t *pstDevRes = MI_VENC_CORE_GetDevResHandle(u32DevId);

    if (!pstDevRes)
    {
        DBG_ERR(4371, "dev%u dev_type%u is not created.\n", u32DevId, eDevType);
        return MI_ERR_VENC_UNEXIST;
    }
    if (pstDevRes->hHalDev)
    {
        s32Ret = pstDevRes->pstHalDevCb->DestroyDevice(pstDevRes->hHalDev);
        if (s32Ret)
        {
            DBG_ERR(4382, "Unable to destroy dev%u dev_type%u, s32Ret:0x%x\n", u32DevId, eDevType, s32Ret);
            return s32Ret;
        }
        pstDevRes->u8UserCnt--;
        if (!pstDevRes->u8UserCnt)
        {
            pstDevRes->hHalDev   = NULL;
            pstDevRes->bInitMhal = FALSE;
        }
    }
    return s32Ret;
}

void MI_VENC_CORE_DeInitChnOsRes(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_DevRes_t *pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);

    CamOsMutexDestroy(&pstDevRes->pastChnRes[VeChn]->semLock);
    CamOsTsemDeinit(&pstDevRes->pastChnRes[VeChn]->stPollSemlock);
}

MI_S32 MI_VENC_CORE_FreeChnResHandle(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                 s32Ret = MI_SUCCESS;
    MI_VENC_CORE_DevRes_t *pstDevRes;

    if ((MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM)
    {
        DBG_ERR(4413, "Invalid channel id:%d\n", VeChn);
        CamOsCallStack();
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);
    if (!pstDevRes)
    {
        DBG_ERR(4421, "dev%u is not created.\n", VeDev);
        return MI_ERR_VENC_UNEXIST;
    }
    if (pstDevRes->pastChnRes[VeChn])
    {
        if (pstDevRes->pastChnRes[VeChn]->pstPollFile)
        {
            MI_COMMON_PollFile_t *pstPollFile = NULL;

            s32Ret = MI_VENC_IMPL_SetParams(VeDev, VeChn, E_MI_VENC_BASE_POOL_DATA, &pstPollFile);
        }
        MI_VENC_CORE_DeInitChnOsRes(VeDev, VeChn);
        CamOsMemRelease(pstDevRes->pastChnRes[VeChn]);
        pstDevRes->pastChnRes[VeChn] = NULL;
    }
    return s32Ret;
}

static MI_S32 _MI_VENC_CORE_DestroyMiDevice(MI_U32 u32DevId)
{
    MI_S32                 s32Ret;
    MI_VENC_CORE_DevRes_t *pstDevRes = MI_VENC_CORE_GetDevResHandle(u32DevId);

    if (!pstDevRes || !pstDevRes->bInit)
    {
        return MI_SUCCESS;
    }
    s32Ret = g_mi_sys_internal_apis.mi_sys_UnRegisterDev(pstDevRes->hMiDev);
    if (s32Ret)
    {
        DBG_ERR(4457, "dev%u mi_sys_UnRegisterDev, s32Ret:0x%x\n", u32DevId, s32Ret);
        return MI_ERR_VENC_INVALID_DEVID;
    }
    CamOsMutexDestroy(&pstDevRes->semLock);
    pstDevRes->pstHalDevCb   = NULL;
    pstDevRes->bInit         = FALSE;
    pstDevRes->bSetDefaultRc = FALSE;
    MI_VENC_CORE_FreeDevResHandle(u32DevId);
    MI_VENC_DEBUG_FreeDevDbgFsInfoHandle(u32DevId);
    MI_VENC_DEBUG_DeInitProcfsParam();
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_DestroyDevice(MI_VENC_DEV VeDev)
{
    MI_S32                 s32Ret;
    int                    i;
    MI_VENC_IMPL_Dev_e     eDevType;
    MI_VENC_CORE_DevRes_t *pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);

    if (!pstDevRes)
    {
        return MI_ERR_VENC_UNEXIST;
    }
    for (i = 0; i < MI_VENC_MAX_DEV_NUM; i++)
    {
        if (g_stDevArray.dev[i].bEnable && g_stDevArray.dev[i].u32DevId == VeDev && pstDevRes->bStart)
        {
            MI_VENC_INFO(4493, "ms[%lld] stop mi dev%u\n", MI_VENC_BOOT_TIME_MS(), VeDev);
            s32Ret = _MI_VENC_CORE_StopMiDevice(VeDev);
            if (s32Ret)
            {
                DBG_ERR(4497, "Unable to stop mi dev%u\n", VeDev);
                return s32Ret;
            }
            MI_VENC_RGN_CloseGwin(VeDev);
        }
    }
    if (MI_VENC_CORE_IsH26xDevice(VeDev))
    {
        MI_VENC_RGN_DestroyMemCmdq(VeDev);
    }
    for (i = 0; i < MI_VENC_MAX_DEV_NUM; i++)
    {
        if (g_stDevArray.dev[i].bEnable && g_stDevArray.dev[i].u32DevId == VeDev)
        {
            for (eDevType = E_MI_VENC_IMPL_DEV_H264; eDevType < E_MI_VENC_IMPL_DEV_MAX; eDevType++)
            {
                if (g_stDevArray.dev[i].u32DevType & (1 << eDevType))
                {
                    MI_VENC_INFO(4518, "ms[%lld] destroy mhal dev%u dev_type%u\n", MI_VENC_BOOT_TIME_MS(), VeDev, eDevType);
                    s32Ret = _MI_VENC_CORE_DestroyMhalDevice(VeDev, eDevType);
                    if (s32Ret)
                    {
                        DBG_ERR(4522, "Unable to destroy mhal dev%u dev_type%u\n", VeDev, eDevType);
                        return MI_ERR_VENC_NOT_CONFIG;
                    }
                }
            }
            if (pstDevRes->u8UserCnt)
            {
                DBG_ERR(4529, "Unable to destroy mhal dev%u dev_type%u\n", VeDev, eDevType);
                return MI_ERR_VENC_NOT_CONFIG;
            }
        }
    }
    for (i = 0; i < MI_VENC_MAX_DEV_NUM; i++)
    {
        if (g_stDevArray.dev[i].bEnable && g_stDevArray.dev[i].u32DevId == VeDev)
        {
            MI_VENC_INFO(4542, "ms[%lld] destroy mi dev%u\n", MI_VENC_BOOT_TIME_MS(), VeDev);
            s32Ret = _MI_VENC_CORE_DestroyMiDevice(VeDev);
            if (s32Ret)
            {
                DBG_ERR(4546, "Unable to destroy mi dev%u\n", VeDev);
                return MI_ERR_VENC_NOT_CONFIG;
            }
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_DeInitDev(MI_VENC_DEV VeDev)
{
    MI_S32                 s32Ret;
    int                    i;
    MI_VENC_CORE_DevRes_t *pstDevRes;

    if (!g_stModRes.u8InitDev[VeDev])
    {
        return MI_ERR_VENC_NOT_PERM;
    }
    if (g_stModRes.u8InitDev[VeDev] == 1)
    {
        pstDevRes = g_stModRes.pastDevRes[VeDev];
        if (!pstDevRes)
        {
            DBG_WRN(4577, "Dev%u res ptr null\n", VeDev);
            return MI_ERR_VENC_NULL_PTR;
        }
        for (i = 0; i < MI_VENC_MAX_CHN_NUM; i++)
        {
            if (pstDevRes->pastChnRes[i] && pstDevRes->pastChnRes[i]->u8ChnInitCnt && !g_stModRes.bQuit)
            {
                DBG_ERR(4589, "Dev%u Chn%u not destroyed. Deinit dev fail.\n", VeDev, i);
                return MI_ERR_VENC_BUSY;
            }
        }
    }
    g_stModRes.u8InitDev[VeDev]--;
    if (!g_stModRes.u8InitDev[VeDev])
    {
        s32Ret = MI_VENC_CORE_DestroyDevice(VeDev);
        if (s32Ret)
        {
            g_stModRes.u8InitDev[VeDev]++;
        }
        return s32Ret;
    }
    return MI_ERR_VENC_EXIST;
}

MI_S32 MI_VENC_CORE_DeinitDevInChannel(MI_VENC_DEV u32DevId)
{
    MI_S32                 s32Ret = MI_SUCCESS;
    MI_U32                 i;
    MI_VENC_CORE_DevRes_t *pstDevRes;

    if (g_stModRes.bCreateDevInChannel[u32DevId] && g_stModRes.u8InitDev[u32DevId])
    {
        pstDevRes = MI_VENC_CORE_GetDevResHandle(u32DevId);
        if (!pstDevRes)
        {
            DBG_ERR(4627, "Dev%u pstDevRes is null\n", u32DevId);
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
            DBG_ERR(4644, "Deinit dev%u err:0x%x\n", u32DevId, s32Ret);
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

    if (!pstDevRes->pastChnRes[VeChn])
    {
        DBG_ERR(4667, "null pointer\n");
        return;
    }
    CamOsMutexInit(&pstDevRes->pastChnRes[VeChn]->semLock);
    CamOsTsemInit(&pstDevRes->pastChnRes[VeChn]->stPollSemlock, 1);
}

MI_S32 MI_VENC_CORE_AllocChnResHandle(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_COMMON_PollFile_t * pstPollFile = NULL;
    MI_VENC_CORE_DevRes_t *pstDevRes   = MI_VENC_CORE_GetDevResHandle(VeDev);

    if (!pstDevRes->pastChnRes[VeChn])
    {
        pstDevRes->pastChnRes[VeChn] = CamOsMemAlloc(sizeof(MI_VENC_CORE_ChnRes_t));
        if (!pstDevRes->pastChnRes[VeChn])
        {
            DBG_WRN(4687, "dev%u chn%u CamOsMemAlloc failed.\n", VeDev, VeChn);
            return MI_ERR_VENC_NOMEM;
        }
    }
    else
    {
        if (pstDevRes->pastChnRes[VeChn]->bCreate)
        {
            DBG_WRN(4695, "dev%u chn%u is already created.\n", VeDev, VeChn);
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
    if ((MI_U32)VeDev >= MI_VENC_MAX_DEV_NUM)
    {
        DBG_ERR(4717, "Invalid device id:%d\n", VeDev);
        return NULL;
    }
    if (!g_stModRes.pastDevRes[VeDev])
    {
        g_stModRes.pastDevRes[VeDev] = CamOsMemAlloc(sizeof(MI_VENC_CORE_DevRes_t));
        if (!g_stModRes.pastDevRes[VeDev])
        {
            DBG_WRN(4726, "dev%u CamOsMemAlloc failed\n", VeDev);
            return NULL;
        }
    }
    return g_stModRes.pastDevRes[VeDev];
}

MI_S32 MI_VENC_CORE_FreeDevResHandle(MI_VENC_DEV VeDev)
{
    if ((MI_U32)VeDev >= MI_VENC_MAX_DEV_NUM)
    {
        DBG_ERR(4741, "Invalid device id:%d\n", VeDev);
        return MI_ERR_VENC_INVALID_DEVID;
    }
    if (g_stModRes.pastDevRes[VeDev])
    {
        CamOsMemRelease(g_stModRes.pastDevRes[VeDev]);
        g_stModRes.pastDevRes[VeDev] = NULL;
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_GetCustomMapSize(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_CORE_CustomerMapInfo_t *pstCustMapInfo)
{
    pstCustMapInfo->u32CustmapSize = (pstCustMapInfo->u32PicWidth + 31) / 32 * ((pstCustMapInfo->u32PicHeight + 31) / 32);
    pstCustMapInfo->u32CustmapSize = (pstCustMapInfo->u32CustmapSize + 127) / 128 * 128;
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_CORE_OnConfigSramBuf(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8DevId, mi_sys_RamBufConf_t *pstRamBufCfg)
{
    MI_VENC_CORE_DevRes_t *pstDevRes = MI_VENC_CORE_GetDevResHandle(u8DevId);

    if (!pstDevRes || !pstDevRes->bInitMhal)
    {
        pstRamBufCfg->eRamTypeCfg = E_MI_SYS_NONEND_RAM;
        pstRamBufCfg->u32RamSize  = 0;
    }
    else if (pstDevRes->stSramCfgInfo.bUsePreDevBuf)
    {
        pstRamBufCfg->eRamTypeCfg = E_MI_SYS_NEND_PREDEVBUF;
    }
    else if (pstDevRes->stSramCfgInfo.bNeedSram)
    {
        pstRamBufCfg->eRamTypeCfg = E_MI_SYS_NEND_SRAM;
        pstRamBufCfg->u32RamSize  = pstDevRes->stSramCfgInfo.u32SramSize;
    }
    return MI_SUCCESS;
}

void MI_VENC_CORE_PmTryWake(MI_VENC_DEV VeDev)
{
    MI_VENC_CORE_DevRes_t *pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);

    if (!pstDevRes)
    {
        DBG_ERR(4812, "dev%u is not created.\n", VeDev);
        return;
    }
    if (pstDevRes->hMiDev)
    {
        g_mi_sys_internal_apis.mi_sys_PmTryWake(pstDevRes->hMiDev, 0);
    }
}

void MI_VENC_CORE_PmTrySleep(MI_VENC_DEV VeDev)
{
    MI_VENC_CORE_DevRes_t *pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);

    if (!pstDevRes)
    {
        DBG_WRN(4829, "dev%u is not created.\n", VeDev);
        return;
    }
    if (pstDevRes->hMiDev)
    {
        g_mi_sys_internal_apis.mi_sys_PmTrySleep(pstDevRes->hMiDev, 0);
    }
}

static MI_S32 _MI_VENC_CORE_CreateMiDevice(MI_U32 u32DevId)
{
    MI_U32                   u32MaxTaskCnt;
    MI_U32                   u32MaxDevTaskCnt;
    MI_BOOL                  bIsH26xDevice;
    mi_sys_ModuleDevInfo_t * pstModInfo;
    mi_sys_DevPassOpsInfo_t *pstPassOps;
    MI_VENC_CORE_DevRes_t *  pstDevRes = MI_VENC_CORE_GetDevResHandle(u32DevId);

    if (!pstDevRes)
    {
        DBG_ERR(4854, "dev%u is not created.\n", u32DevId);
        return MI_ERR_VENC_UNEXIST;
    }
    if (pstDevRes->bInit)
    {
        MI_VENC_INFO(4860, "ms[%lld] dev%u has been inited\n", MI_VENC_BOOT_TIME_MS(), u32DevId);
        return MI_SUCCESS;
    }
    pstDevRes->u32DevId                       = u32DevId;
    pstDevRes->pstHalDevCb                    = MI_VENC_DRVCFG_GetHalDevCb(u32DevId);
    pstDevRes->stDevPassRes.pstDevRes         = pstDevRes;
    pstDevRes->stDevPassRes.u8PassId          = 0;
    pstPassOps                                = &pstDevRes->stDevPassRes.stDevPassOpsInfo;
    pstPassOps->OnPreProcessInputTask         = MI_VENC_PASS_OnPreProcessInputTask;
    pstPassOps->EnqueueInputTask              = MI_VENC_PASS_EnqueueInputTask;
    pstPassOps->BarrierInputTask              = MI_VENC_PASS_BarrierInputTask;
    pstPassOps->CheckInputTaskStatus          = MI_VENC_PASS_CheckInputTaskStatus;
    pstPassOps->DequeueInputTask              = MI_VENC_PASS_DequeueInputTask;
    pstPassOps->CheckOutputTaskStatus         = MI_VENC_PASS_CheckOutputTaskStatus;
    pstPassOps->DequeueOutputTask             = MI_VENC_PASS_DequeueOutputTask;
    pstPassOps->OnGetInputPortBindCapability  = MI_VENC_PASS_OnGetInputPortBindCapability;
    pstPassOps->OnGetOutputPortBindCapability = MI_VENC_PASS_OnGetOutputPortBindCapability;
    pstPassOps->NeedIndividualWorkThread      = MI_VENC_PASS_NeedIndividualWorkThread;
    pstPassOps->OnBindInputPort               = MI_VENC_PASS_OnBindInputPort;
    pstPassOps->OnBindInputPortPost           = MI_VENC_PASS_OnBindInputPortPost;
    pstPassOps->OnUnBindInputPort             = MI_VENC_PASS_OnUnBindInputPort;
    pstPassOps->OnUnBindInputPortPost         = MI_VENC_PASS_OnUnBindInputPortPost;
    pstPassOps->OnBindOutputPort              = MI_VENC_PASS_OnBindOutputPort;
    pstPassOps->OnUnBindOutputPort            = MI_VENC_PASS_OnUnBindOutputPort;
    pstPassOps->OnCusFrcChanged               = MI_VENC_PASS_OnCusFrcChanged;
    pstPassOps->OnInputPortFrcChanged         = MI_VENC_PASS_OnInputPortFrcChanged;
    pstPassOps->RejectCmdq                    = MI_VENC_PASS_RejectCmdq;
    pstPassOps->OnResetDevPass                = MI_VENC_PASS_ResetDevPass;
    pstPassOps->OnPmSuspendNotify             = MI_VENC_PASS_OnPmSuspendNotify;
    pstPassOps->OnPmResumeNotify              = MI_VENC_PASS_OnPmResumeNotify;
    pstPassOps->OnSuspend                     = MI_VENC_PASS_OnSuspend;
    pstPassOps->OnResume                      = MI_VENC_PASS_OnResume;
    CamOsSnprintf(pstPassOps->as8DevPassName, sizeof(pstPassOps->as8DevPassName) - 1, "VENC-DEV%d", u32DevId);
    pstPassOps->u64PmTimeoutLatencyNS = 1000000000;

    bIsH26xDevice = MI_VENC_CORE_IsH26xDevice(u32DevId);
    if (bIsH26xDevice)
    {
        u32MaxTaskCnt                                 = 4;
        pstDevRes->stExtraCaps.bInputRingSupport      = TRUE;
        pstDevRes->stExtraCaps.bInputRealtimeSupport  = FALSE;
        pstDevRes->stExtraCaps.u8MaxCountPerChn       = 1;
        pstDevRes->stExtraCaps.u8MaxCountPerDev       = 4;
        pstDevRes->stExtraCaps.bParallelChannelInqueue = TRUE;
        pstDevRes->stExtraCaps.bGopSupport            = TRUE;
        pstDevRes->stExtraCaps.bBspRingSupport        = FALSE;
        pstDevRes->stExtraCaps.bHwHandShakeSupport    = TRUE;
        pstPassOps->u16InputTaskTimeoutMS             = 1000;
    }
    else
    {
        u32MaxTaskCnt                                 = g_stMiVencModParam.max_jpe_task;
        pstDevRes->stExtraCaps.bInputRingSupport      = FALSE;
        pstDevRes->stExtraCaps.bInputRealtimeSupport  = TRUE;
        pstDevRes->stExtraCaps.u8MaxCountPerChn       = 2;
        pstDevRes->stExtraCaps.u8MaxCountPerDev       = 2;
        pstDevRes->stExtraCaps.bParallelChannelInqueue = TRUE;
        pstDevRes->stExtraCaps.bGopSupport            = FALSE;
        pstDevRes->stExtraCaps.bBspRingSupport        = TRUE;
        pstDevRes->stExtraCaps.bHwHandShakeSupport    = TRUE;
        pstPassOps->u16InputTaskTimeoutMS             = 800;
        if (u32MaxTaskCnt > 4)
        {
            DBG_WRN(4935, "dev%u module param max_xxx_task:(%d) should be [1,%d], set to 1 as default\n", u32DevId, u32MaxTaskCnt, 4);
            u32MaxTaskCnt = 1;
        }
    }
    u32MaxDevTaskCnt = pstDevRes->stExtraCaps.u8MaxCountPerChn;
    if (pstDevRes->stExtraCaps.bParallelChannelInqueue)
    {
        u32MaxDevTaskCnt *= MI_VENC_MAX_CHN_NUM;
    }
    if (u32MaxDevTaskCnt >= pstDevRes->stExtraCaps.u8MaxCountPerDev)
    {
        u32MaxDevTaskCnt = pstDevRes->stExtraCaps.u8MaxCountPerDev;
    }
    if (u32MaxTaskCnt >= u32MaxDevTaskCnt)
    {
        u32MaxTaskCnt = u32MaxDevTaskCnt;
    }
    pstPassOps->force_accept_multi_inputtsk_count = u32MaxTaskCnt;
    if (!pstPassOps->force_accept_multi_inputtsk_count)
    {
        DBG_ERR(4954, "dev%u force_accept_multi_inputtsk_count is 0, need check!!!\n", u32DevId);
        pstPassOps->force_accept_multi_inputtsk_count = 1;
    }
    if (MI_VENC_CORE_IsJpegDevice(pstDevRes->u32DevId))
    {
        pstPassOps->force_accept_multi_inputtsk_count = 1;
    }

    pstModInfo = CamOsMemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
    if (!pstModInfo)
    {
        DBG_ERR(4966, "dev%u CamOsMemAlloc pstModInfo Faild\n", u32DevId);
        return MI_ERR_VENC_NOMEM;
    }
    CamOsMemset(pstModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    pstModInfo->eModuleId        = E_MI_MODULE_ID_VENC;
    pstModInfo->u8DevId          = u32DevId;
    pstModInfo->u8DevInputPortNum = 1;
    pstModInfo->u8DevPassNum     = 1;
    pstModInfo->u16DevChnNum     = _MI_VENC_CORE_GetMaxChnNum();
    if (bIsH26xDevice)
    {
        pstModInfo->u8ThreadPriority  = g_stMiVencModParam.h26x_thread_priority;
        pstModInfo->u8DevOutputPortNum = 2;
        pstModInfo->bCountDelayTask   = g_stMiVencModParam.h26x_strict_task_seq ? TRUE : FALSE;
        if (g_stMiVencModParam.u32H26xThreadRunTime && g_stMiVencModParam.u32H26xThreadDeadLine)
        {
            pstModInfo->u32SchedRuntime  = g_stMiVencModParam.u32H26xThreadRunTime;
            pstModInfo->u32SchedDeadline = g_stMiVencModParam.u32H26xThreadDeadLine;
        }
        else
        {
            pstModInfo->bSchedFifo = TRUE;
        }
        pstModInfo->bUseRingHeapStride = TRUE;
    }
    else
    {
        pstModInfo->u8ThreadPriority   = g_stMiVencModParam.jpe_thread_priority;
        pstModInfo->bCountDelayTask    = FALSE;
        pstModInfo->u8DevOutputPortNum = 0;
    }
    pstModInfo->u64DevAddrRange = 0x100000000ULL;
    CamOsMemcpy(&pstModInfo->astDevPassOps[0], pstPassOps, sizeof(mi_sys_DevPassOpsInfo_t));
    pstModInfo->astModuleDevOps.onConfigRamBuf = _MI_VENC_CORE_OnConfigSramBuf;
    pstDevRes->hMiDev =
        g_mi_sys_internal_apis.mi_sys_RegisterDev(pstModInfo, pstDevRes, MI_VENC_DEBUG_InitProcfsParam(), MI_DEVICE_GetSelfDir_venc());
    CamOsMemRelease(pstModInfo);
    if (!pstDevRes->hMiDev)
    {
        DBG_ERR(5024, "dev%u fail to register device\n", u32DevId);
        MI_VENC_DEBUG_DeInitProcfsParam();
        return MI_ERR_VENC_NOT_CONFIG;
    }
    MI_VENC_DEBUG_AllocDevDbgFsInfoHandle(u32DevId);
    pstDevRes->u32MaxChnNum = _MI_VENC_CORE_GetMaxChnNum();
    pstDevRes->u8MaxTaskCnt = pstPassOps->force_accept_multi_inputtsk_count;
    CamOsAtomicSet(&pstDevRes->stAtomTaskCnt, 0);
    CamOsAtomicSet(&pstDevRes->stAtomNumRealtimeBind, 0);
    CamOsAtomicSet(&pstDevRes->stAtomRingMode, 0);
    CamOsAtomicSet(&pstDevRes->stAtomNumFrameBaseMode, 0);
    CamOsMutexInit(&pstDevRes->semLock);
    CAM_OS_INIT_LIST_HEAD(&pstDevRes->list_head_task_info_of_device);
    pstDevRes->bInit   = TRUE;
    pstDevRes->bStart  = TRUE;
    pstDevRes->u32LastEnqChnId = MI_VENC_MAX_CHN_NUM;
    return MI_SUCCESS;
}

static MI_S32 _MI_VENC_CORE_CreateMhalDevice(MI_U32 u32DevId)
{
    MI_S32                       s32Ret;
    MI_VENC_IMPL_Dev_e           eDevType;
    MI_BOOL                      bIsH26xDevice;
    MHAL_VENC_DEV_HANDLE         hHalDev      = NULL;
    MI_VENC_DRVCFG_DevConfig_t * pstDevConfig = MI_VENC_DRVCFG_GetMiDeviceConfigHandle(u32DevId);
    MI_VENC_CORE_DevRes_t *      pstDevRes    = MI_VENC_CORE_GetDevResHandle(u32DevId);
    MI_VENC_DRVCFG_HalDevCb_t *  pstHalDevCb;
    MI_VENC_ModuleParam_t *      pstModParam;

    if (!pstDevRes->bInit)
    {
        DBG_ERR(5082, "dev%u has not been inited\n", u32DevId);
        return MI_ERR_VENC_NOT_CONFIG;
    }
    pstModParam   = MI_VENC_MODPARAM_GetHandle();
    pstHalDevCb   = pstDevRes->pstHalDevCb;
    bIsH26xDevice = MI_VENC_CORE_IsH26xDevice(u32DevId);
    if (bIsH26xDevice)
    {
        pstDevRes->stAlign.u32AlignW                    = 8;
        pstDevRes->stAlign.u32AlignH                    = 2;
        pstDevRes->stAlign.u32AlignCropX                = 16;
        pstDevRes->stAlign.u32AlignCropY                = 16;
        pstDevRes->stAlign.stInputFrame420.u32AlignBufW = 32;
        pstDevRes->stAlign.stInputFrame420.u32AlignBufH = 32;
        pstDevRes->stAlign.stInputRing420.u32AlignBufW  = 32;
        pstDevRes->stAlign.stInputRing420.u32AlignBufH  = 2;
        pstDevRes->stSramCfgInfo.bNeedSram              = FALSE;
        pstDevRes->stSramCfgInfo.bUsePreDevBuf          = FALSE;
        pstDevRes->stSramCfgInfo.bAllowPreemptionSram   = FALSE;
        pstDevRes->stSramCfgInfo.u32SramSize            = 0;
        for (eDevType = E_MI_VENC_IMPL_DEV_H264; eDevType < E_MI_VENC_IMPL_DEV_MAX; eDevType++)
        {
            MI_U32 u32MaxWidth;
            MI_U32 u32MaxHeight;

            if (eDevType == E_MI_VENC_IMPL_DEV_JPEG)
            {
                continue;
            }
            if (eDevType == E_MI_VENC_IMPL_DEV_AV1)
            {
                pstDevRes->astSpec[E_MI_VENC_IMPL_DEV_AV1].u32MaxWidth = 0;
                pstDevRes->astSpec[E_MI_VENC_IMPL_DEV_AV1].u32MaxPixel = 0;
            }
            else
            {
                pstDevRes->astSpec[eDevType].u32MaxWidth = 2560;
                pstDevRes->astSpec[eDevType].u32MaxPixel = 2560 * 2560;
            }
            pstDevRes->astSpec[eDevType].u32MinWidth        = 114;
            pstDevRes->astSpec[eDevType].u32MinHeight       = 114;
            pstDevRes->astSWSpec[eDevType].u32MaxQp         = 48;
            pstDevRes->astSWSpec[eDevType].u32MinQp         = 12;
            pstDevRes->astSWSpec[eDevType].s32RelativeQpMax = 31;
            pstDevRes->astSWSpec[eDevType].s32RelativeQpMin = -32;
            u32MaxWidth                                     = pstDevRes->astSpec[eDevType].u32MaxWidth;
            u32MaxHeight                                    = 0;
            if (u32MaxWidth)
            {
                u32MaxHeight = pstDevRes->astSpec[eDevType].u32MaxPixel / u32MaxWidth;
                u32MaxHeight = pstDevRes->u32DevMaxHeight < u32MaxHeight ? pstDevRes->u32DevMaxHeight : u32MaxHeight;
            }
            if (pstHalDevCb->SetDevMaxRes)
            {
                u32MaxWidth = pstDevRes->u32DevMaxWidth < u32MaxWidth ? pstDevRes->u32DevMaxWidth : u32MaxWidth;
                s32Ret      = pstHalDevCb->SetDevMaxRes(pstDevConfig->u32MhalDevId, eDevType, u32MaxWidth, u32MaxHeight);
                if (s32Ret)
                {
                    DBG_ERR(5150, "dev%u dev_type%u set max resolution, s32Ret:0x%x\n", u32DevId, eDevType, s32Ret);
                    return MI_ERR_VENC_NOT_CONFIG;
                }
            }
        }
    }
    else
    {
        pstDevRes->stAlign.u32AlignW                             = 8;
        pstDevRes->stAlign.u32AlignH                             = 2;
        pstDevRes->stAlign.u32AlignCropX                         = 16;
        pstDevRes->stAlign.u32AlignCropY                         = 2;
        pstDevRes->stAlign.u32AlighRingH420                      = 16;
        pstDevRes->stAlign.u32AlighRingH422                      = 8;
        pstDevRes->stAlign.stInputFrame420.u32AlignBufW          = 16;
        pstDevRes->stAlign.stInputFrame420.u32AlignBufH          = 16;
        pstDevRes->stAlign.stInputFrame422.u32AlignBufW          = 16;
        pstDevRes->stAlign.stInputFrame422.u32AlignBufH          = 8;
        pstDevRes->stAlign.stInputRing420.u32AlignBufW           = 16;
        pstDevRes->stAlign.stInputRing420.u32AlignBufH           = 16;
        pstDevRes->stAlign.stInputRing422.u32AlignBufW           = 16;
        pstDevRes->stAlign.stInputRing422.u32AlignBufH           = 8;
        pstDevRes->astSpec[E_MI_VENC_IMPL_DEV_JPEG].u32MinWidth  = 16;
        pstDevRes->astSpec[E_MI_VENC_IMPL_DEV_JPEG].u32MinHeight = 16;
        pstDevRes->astSpec[E_MI_VENC_IMPL_DEV_JPEG].u32MaxWidth  = 2688;
        pstDevRes->astSpec[E_MI_VENC_IMPL_DEV_JPEG].u32MaxPixel  = 2688 * 2688;
        pstDevRes->stSramCfgInfo.bNeedSram                       = FALSE;
        pstDevRes->stSramCfgInfo.bUsePreDevBuf                   = TRUE;
        pstDevRes->stSramCfgInfo.bAllowPreemptionSram            = FALSE;
        pstDevRes->stSramCfgInfo.u32SramSize                     = 0;
    }

    pstDevConfig->pMmaHandle = pstDevRes->hMiDev;
    s32Ret                   = pstHalDevCb->SetDevMmaCb(pstDevConfig->u32MhalDevId, pstDevConfig);
    if (s32Ret)
    {
        DBG_ERR(5191, "dev%u config memory callback, s32Ret:0x%x\n", u32DevId, s32Ret);
        return MI_ERR_VENC_NOT_CONFIG;
    }
    if (bIsH26xDevice && pstHalDevCb->SetDevClk)
    {
        if (pstModParam->u32VenClk)
        {
            pstHalDevCb->SetDevClk(pstDevConfig->u32MhalDevId, pstModParam->u32VenClk, 0);
        }
        if (pstModParam->u32VenRiscClk)
        {
            pstHalDevCb->SetDevClk(pstDevConfig->u32MhalDevId, pstModParam->u32VenRiscClk, 1);
        }
    }
    if (MI_VENC_CORE_IsJpegDevice(u32DevId) && pstHalDevCb->SetDevClk)
    {
        if (pstModParam->u32JpeClk)
        {
            pstHalDevCb->SetDevClk(pstDevConfig->u32MhalDevId, pstModParam->u32JpeClk, 0);
        }
    }
    s32Ret = pstHalDevCb->CreateDevice(pstDevConfig->u32MhalDevId, &hHalDev);
    if (s32Ret)
    {
        DBG_ERR(5217, "dev%u create device s32Ret:0x%x\n", u32DevId, s32Ret);
        return MI_ERR_VENC_INVALID_DEVID;
    }
    pstDevRes->u8UserCnt++;
    pstDevRes->hHalDev = hHalDev;
    s32Ret             = pstHalDevCb->SetDevIsrCb(hHalDev, pstDevConfig->IsrCB);
    if (s32Ret)
    {
        DBG_ERR(5226, "Unable to set isr callback.\n");
        if (pstDevRes->hHalDev)
        {
            s32Ret = pstHalDevCb->DestroyDevice(pstDevRes->hHalDev);
            if (s32Ret)
            {
                DBG_ERR(5246, "dev%u destroy device, s32Ret:0x%x\n", u32DevId, s32Ret);
            }
            pstDevRes->hHalDev = NULL;
            pstDevRes->u8UserCnt--;
        }
        return MI_ERR_VENC_NOT_CONFIG;
    }
    if (bIsH26xDevice)
    {
        pstDevRes->u32MaxSramSize = 0x20000;
    }
    pstDevRes->bInitMhal = TRUE;
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_CreateDevice(MI_VENC_DEV VeDev)
{
    MI_S32 s32Ret;
    int    i;

    for (i = 0; i < MI_VENC_MAX_DEV_NUM; i++)
    {
        if (g_stDevArray.dev[i].bEnable && g_stDevArray.dev[i].u32DevId == VeDev)
        {
            MI_VENC_INFO(5267, "ms[%lld] Create mi dev%u\n", MI_VENC_BOOT_TIME_MS(), VeDev);
            s32Ret = _MI_VENC_CORE_CreateMiDevice(VeDev);
            if (s32Ret)
            {
                DBG_ERR(5273, "Unable to Create mi dev%u\n", VeDev);
                return MI_ERR_VENC_NOT_CONFIG;
            }
            s32Ret = _MI_VENC_CORE_CreateMhalDevice(VeDev);
            if (s32Ret)
            {
                DBG_ERR(5281, "Unable to Create mhal dev%u\n", VeDev);
                return MI_ERR_VENC_NOT_CONFIG;
            }
        }
    }
    return MI_SUCCESS;
}

MI_BOOL MI_VENC_CORE_GopSupport(MI_VENC_DEV VeDev)
{
    return MI_VENC_CORE_IsH26xDevice(VeDev) ? TRUE : FALSE;
}
