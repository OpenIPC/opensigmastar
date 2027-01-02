#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "sys/mi_sys_proc_fs_internal.h"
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

#define MI_VENC_MAX(a, b) ((a) > (b) ? (a) : (b))

static MI_S32 _MI_VENC_CORE_StopMiDevice(MI_U32 u32DevId);
static MI_S32 _MI_VENC_CORE_DestroyMiDevice(MI_U32 u32DevId);

#define MI_VENC_BOOT_TIME_MS() (mi_sys_get_boot_time_in_ns() / 1000000)

#define MI_VENC_ALIGN_UP(val, align) ((((val) + (align)-1) / (align)) * (align))

#define MI_VENC_MAX_DEV_NUM            10
#define MI_VENC_MAX_CHN_NUM            64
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
    .eChipIdx = E_MI_SYS_CHIP_IDX_IFORD,
    .dev = {{.bEnable = 1, .u32DevType = 3}, {.bEnable = 1, .u32DevType = 8, .u32DevId = 8}},
};

MI_VENC_CORE_ModRes_t    g_stModRes;
MI_VENC_UserRcCallback_t g_stVencUserCb;

static MI_S32 _MI_VENC_CORE_CreateMhalDevice(MI_U32 u32DevId);
static MI_S32 _MI_VENC_CORE_CreateMiDevice(MI_U32 u32DevId);

MI_VENC_CORE_DevRes_t *MI_VENC_CORE_GetDevResHandle(MI_VENC_DEV VeDev)
{
    if ((MI_U32)VeDev >= MI_VENC_MAX_DEV_NUM)
    {
        DBG_ERR(0xbf, "Invalid device id:%d\n", VeDev);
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
        DBG_ERR(0xcc, "hHalDev null\n");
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
    if ((u32)VeDev < 10)
    {
        if ((u32)VeChn < 0x40)
        {
            if (g_stModRes.pastDevRes[VeDev] == NULL)
            {
                DBG_ERR(240, "dev%u is not created.\n", VeDev);
                return NULL;
            }
            return g_stModRes.pastDevRes[VeDev]->pastChnRes[VeChn];
        }
        VeDev = VeChn;
        DBG_ERR(233, "Invalid channel id:%d\n", VeDev);
    }
    else
        DBG_ERR(226, "Invalid device id:%d\n", VeDev);
    CamOsCallStack();
    return NULL;
}

MI_BOOL MI_VENC_CORE_IsMiTimeout(MI_VENC_DEV VeDev)
{
    MI_VENC_CORE_DevRes_t *pMVar1;
    MI_BOOL bVar2;

    pMVar1 = MI_VENC_CORE_GetDevResHandle(VeDev);
    bVar2 = 1;
    if (((pMVar1->bWaitBigReset != 1) && (bVar2 = 1, pMVar1->bDevHangNoHandshakeWithVdec != 1)) && (bVar2 = 1, pMVar1->bDevHangHandshakeWithVdec != 1))
        bVar2 = pMVar1->bWaitVCodecPreReset == 1;
    return bVar2;
}

MI_BOOL MI_VENC_CORE_IsJpegTimeout(MI_VENC_DEV VeDev)
{
    MI_VENC_CORE_DevRes_t *pMVar1;

    pMVar1 = MI_VENC_CORE_GetDevResHandle(VeDev);
    return pMVar1->bWaitCmdqReset == 1;
}

MI_BOOL MI_VENC_CORE_IsHwTimeout(MI_VENC_DEV VeDev)
{
    MI_VENC_CORE_DevRes_t *pMVar1;
    MI_BOOL bVar2;

    pMVar1 = MI_VENC_CORE_GetDevResHandle(VeDev);
    bVar2 = 1;
    if (pMVar1->bProcessTimeout != 1)
        bVar2 = pMVar1->bWaitSmallReset == 1;
    return bVar2;
}

MI_BOOL MI_VENC_CORE_FoundChipIdx(mi_sys_ChipIdx_e eChipIdx)
{
    return eChipIdx == E_MI_SYS_CHIP_IDX_IFORD;
}

MI_S32 MI_VENC_CORE_IsFrameLost(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_EncResult_t *pstEncResult)
{
    short sVar1;
    MI_BOOL MVar2;
    MI_BOOL MVar3;
    MI_VENC_CORE_ChnRes_t *pMVar4;
    u32 uVar6;
    int iVar7;
    u32 uVar8;
    MI_U32 MVar9;
    MI_U32 MVar10;
    u32 uVar12;
    u32 uVar13;
    u64 uVar16;

    MVar2 = MI_VENC_DEBUG_IsDbgFrmLostInfoMode(VeDev,VeChn);
    MVar3 = MI_VENC_DEBUG_IsDbgFrmLostWrnMode(VeDev,VeChn);
    pMVar4 = MI_VENC_CORE_GetChnResHandle(VeDev,VeChn);
    if (MVar2 != 0)
    {
        uVar8 = (u32)(pstEncResult->stFrameInfo.eRefType == E_MI_VENC_IMPL_REF_TYPE_BASE_IDR);
        MVar9 = pstEncResult->u32OutputBufUsed;
        MVar10 = pMVar4->u32ChnId;
        MI_VENC_INFO(311, "ms[%lld] dev%u chn%u u32OutputBufUsed:%u bIframe:%u\n", mi_sys_get_boot_time_in_ns() / 1000000, pMVar4->pstDevRes->u32DevId, pMVar4->u32ChnId, pstEncResult->u32OutputBufUsed, uVar8);
    }
    if (pMVar4->stFrameLost.bFrmLostOpen == 0)
        return 0;
    MVar2 = MI_VENC_CORE_IsH26xDevice(pMVar4->pstDevRes->u32DevId);
    if (MVar2 == 0)
        return 0;
    sVar1 = pMVar4->stFLCtx.s16DropGap;
    if (sVar1 < 0)
    {
        if (pstEncResult->stFrameInfo.eRefType == E_MI_VENC_IMPL_REF_TYPE_BASE_IDR)
            goto LAB_60009dd0;
        uVar6 = ((u32)((pMVar4->stFLCtx.u32WindowBytes + pstEncResult->u32OutputBufUsed) - pMVar4->stFLCtx.u32FrmBytes[pMVar4->stFLCtx.u16Idx]) / (u32)(g_stMiVencModParam.frm_lost_win));
        uVar13 = pMVar4->stFLCtx.u32PFrmThr;
        MVar9 = pMVar4->u32ChnId;
        MVar10 = pMVar4->pstDevRes->u32DevId;
        uVar8 = uVar6;
        uVar12 = uVar13;
        MI_VENC_INFO(339, "ms[%lld] dev%u chn%u u32CurFrameBytes:%d u32FrmThr:%d\n", mi_sys_get_boot_time_in_ns() / 1000000, pMVar4->pstDevRes->u32DevId, pMVar4->u32ChnId, uVar6, pMVar4->stFLCtx.u32PFrmThr);
        if (uVar13 < uVar6)
        {
            pMVar4->stFLCtx.s16DropGap = (short)pMVar4->stFrameLost.u32EncFrmGaps + -1;
            if (MVar3 != 0)
                DBG_WRN(349, "dev%u chn%u Frame Lost\n", pMVar4->pstDevRes->u32DevId, pMVar4->u32ChnId);
            uVar8 = (u32)pMVar4->stFLCtx.u16Idx;
            pMVar4->stFLCtx.u32WindowBytes = pMVar4->stFLCtx.u32WindowBytes - pMVar4->stFLCtx.u32FrmBytes[uVar8];
            pMVar4->stFLCtx.u32FrmBytes[uVar8] = 0;
            iVar7 = g_stMiVencModParam.frm_lost_win;
            pMVar4->stFLCtx.u16Idx = (MI_U16)(uVar8 + 1);
            if (iVar7 <= (int)((uVar8 + 1) & 0xffff))
                pMVar4->stFLCtx.u16Idx = 0;
            pMVar4->stFLCtx.u32GopFrmCnt = pMVar4->stFLCtx.u32GopFrmCnt + 1;
            return MI_ERR_VENC_UNDEFINED;
        }
    }
    else
        pMVar4->stFLCtx.s16DropGap = sVar1 + -1;
    if (pstEncResult->stFrameInfo.eRefType != E_MI_VENC_IMPL_REF_TYPE_BASE_IDR)
    {
        uVar8 = (u32)pMVar4->stFLCtx.u16Idx;
        MVar9 = pMVar4->stFLCtx.u32WindowBytes - pMVar4->stFLCtx.u32FrmBytes[uVar8];
        pMVar4->stFLCtx.u32WindowBytes = MVar9;
        pMVar4->stFLCtx.u32WindowBytes = MVar9 + pstEncResult->u32OutputBufUsed;
        pMVar4->stFLCtx.u32FrmBytes[uVar8] = pstEncResult->u32OutputBufUsed;
        pMVar4->stFLCtx.u16Idx = (MI_U16)(uVar8 + 1);
        if (g_stMiVencModParam.frm_lost_win <= (int)((uVar8 + 1) & 0xffff))
            pMVar4->stFLCtx.u16Idx = 0;
        pMVar4->stFLCtx.u32GopPBytes = pMVar4->stFLCtx.u32GopPBytes + pstEncResult->u32OutputBufUsed ;
        pMVar4->stFLCtx.u32GopFrmCnt = pMVar4->stFLCtx.u32GopFrmCnt + 1;
        return 0;
    }
LAB_60009dd0:
    MVar9 = pMVar4->stFLCtx.u32GopPBytes;
    if (MVar9 != 0)
    {
        MVar10 = pMVar4->stFLCtx.u32LastGopPBytes;
        if (MVar10 == 0)
        {
            pMVar4->stFLCtx.u32LastGopPBytes = MVar9;
        }
        else
            pMVar4->stFLCtx.u32LastGopPBytes = (MVar10 * 3 + MVar9) >> 2;
    }
    uVar8 = pMVar4->stFLCtx.u32LastGopPBytes;
    if (uVar8 == 0)
    {
        uVar8 = pMVar4->stCtx.u32TargetBitrate;
        if (uVar8 == 0)
        {
            MVar9 = pMVar4->stFrameLost.u32FrmLostBpsThr >> 4;
        }
        else
            MVar9 = uVar8 >> 3;
    }
    else
    {
        uVar8 = ((u32)(uVar8) / (u32)(pMVar4->stFLCtx.u32GopFrmCnt));
        MVar9 = ((u32)(pMVar4->stCtx.u32SrcFrmRateNum * uVar8) / (u32)(pMVar4->stCtx.u32SrcFrmRateDen)) ;
    }
    pMVar4->stFLCtx.u32ByteRate = MVar9;
    if (MVar9 == 0)
    {
        DBG_ERR(411, "0 byte rate\n");
        pMVar4->stFLCtx.u32ByteRate = 1;
    }
    uVar16 = ((u64)((u64)(pMVar4->stFrameLost.u32FrmLostBpsThr >> 3) * (u64)pstEncResult->u32OutputBufUsed) / (u64)((u64)pMVar4->stFLCtx.u32ByteRate));
    pMVar4->stFLCtx.u32IFrmThr = (MI_U32)uVar16;
    MVar9 = pMVar4->stFLCtx.u32ByteRate;
    iVar7 = MVar9 << 3;
    MI_VENC_INFO(425, "ms[%lld] u32ByteRate:%d (bps:%d)\n", mi_sys_get_boot_time_in_ns() / 1000000, pMVar4->stFLCtx.u32ByteRate, iVar7);
    MVar9 = pMVar4->stFrameLost.u32FrmLostBpsThr;
    iVar7 = pMVar4->stFLCtx.u32ByteRate << 3;
    MVar10 = pMVar4->stFLCtx.u32IFrmThr;
    MI_VENC_INFO(426, "ms[%lld] New I.thr:%d  (%d/%d)\n", mi_sys_get_boot_time_in_ns() / 1000000, pMVar4->stFLCtx.u32IFrmThr, iVar7, pMVar4->stFrameLost.u32FrmLostBpsThr);
    uVar8 = pMVar4->stFLCtx.u32LastGopPBytes;
    if ((uVar8 != 0) && (uVar12 = pMVar4->stFLCtx.u32GopFrmCnt, uVar12 != 0))
    {
        uVar16 = ((u64)((u64)(pMVar4->stFrameLost.u32FrmLostBpsThr >> 3) * (u64)uVar8) / (u64)((u64)pMVar4->stFLCtx.u32ByteRate));
        uVar16 = ((u64)(uVar16) / (u64)((u64)uVar12));
        pMVar4->stFLCtx.u32PFrmThr = (MI_U32)uVar16;
        MVar9 = pMVar4->stFLCtx.u32GopFrmCnt;
        MVar10 = pMVar4->stFLCtx.u32LastGopPBytes;
        MI_VENC_INFO(441, "ms[%lld] GopBytes:%d Last:%d cnt:%d\n", mi_sys_get_boot_time_in_ns() / 1000000, pMVar4->stFLCtx.u32GopPBytes, pMVar4->stFLCtx.u32LastGopPBytes, pMVar4->stFLCtx.u32GopFrmCnt);
        MVar9 = pMVar4->stFLCtx.u32PFrmThr;
        MI_VENC_INFO(443, "ms[%lld] New P.thr:%d\n", mi_sys_get_boot_time_in_ns() / 1000000, pMVar4->stFLCtx.u32PFrmThr);
    }
    pMVar4->stFLCtx.u32GopFrmCnt = 0;
    pMVar4->stFLCtx.u32GopPBytes = 0;
    return 0;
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
    MI_VENC_INFO(0x202, "ms[%lld] dev%u chn%u I_bit:%d\n", MI_VENC_BOOT_TIME_MS(), pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
             pstEncResult->u32OutputBufUsed * 8);
    if (pstEncResult->u32OutputBufUsed * 8 >= u32BitsThr && u32BitsThr)
    {
        MI_VENC_INFO(0x20d, "ms[%lld] Super I Frame: dev%u chn%u bits:%d, thr:%d, times:%d\n", MI_VENC_BOOT_TIME_MS(),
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
            s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
    }
    else if (bJpegRc || MI_VENC_CORE_IsJpegDevice(VeDev))
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
    return s32Ret;
}

MI_S32 MI_VENC_CORE_ValidateResolution(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr)
{
    MI_BOOL MVar1;
    MI_VENC_CORE_ChnRes_t *pMVar2;
    u8 *puVar4;
    MS_S32 MVar6;
    u32 uVar7;
    MI_VENC_ModType_e MVar9;
    u32 uVar10;
    MS_S32 (*p_Var11)(void *, MI_U32 *, MI_U32 *);
    MI_U32 MVar12;
    u32 a;
    struct MI_VENC_CORE_DevRes_s *pMVar13;
    MI_VENC_IMPL_Dev_e MVar14;
    struct MI_VENC_CORE_ChnRes_s *pMVar15;
    MI_U32 MVar16;
    MI_VENC_DRVCFG_HalDevCb_t *pMVar17;
    MI_U32 MVar18;
    MI_U32 u32MhalWidth;
    MI_U32 u32MhalHeight;

    u32MhalWidth = 0;
    u32MhalHeight = 0;
    pMVar2 = MI_VENC_CORE_GetChnResHandle(VeDev,VeChn);
    if (pstAttr == NULL)
    {
        DBG_ERR(627, "%s null ptr\n", "pstAttr");
    }
    else
    {
        if (pMVar2 != NULL)
        {
            MVar9 = pstAttr->stVeAttr.eType;
            if (MVar9 == E_MI_VENC_MODTYPE_H265E)
            {
            LAB_6000a3f6:
                MVar12 = pstAttr->stVeAttr.stAttrH264e.u32PicWidth;
                a = pstAttr->stVeAttr.stAttrH264e.u32PicHeight;
            LAB_6000a3c0:
                MVar16 = pstAttr->stVeAttr.stAttrH264e.u32MaxPicWidth;
                MVar18 = pstAttr->stVeAttr.stAttrH264e.u32MaxPicHeight;
                MVar14 = pMVar2->eDevType;
                if (MVar16 < MVar12)
                {
                    DBG_ERR(662, "Channel width:%d exceeds max channel width:%d\n", MVar12, MVar16);
                LAB_p1: ;
                }
                else
                {
                    pMVar13 = pMVar2->pstDevRes;
                    uVar7 = MVar18 * MVar16;
                    uVar10 = pMVar13->u32DevMaxWidth * pMVar13->u32DevMaxHeight;
                    if (uVar7 < uVar10 || uVar7 - uVar10 == 0)
                    {
                        if ((MVar12 < 0x80) && (MVar1 = MI_VENC_CORE_IsJpegDevice(pMVar13->u32DevId), MVar1 == 0))
                        {
                            uVar7 = 1;
                        }
                        else
                            uVar7 = pMVar13->stAlign.u32AlignW - 1;
                        if ((uVar7 & MVar12) == 0 && ((pMVar13->stAlign.u32AlignH - 1) & a) == 0)
                        {
                            if ((MVar12 < pMVar13->astSpec[MVar14].u32MinWidth) || (a < pMVar13->astSpec[MVar14].u32MinHeight))
                            {
                                MVar18 = pMVar13->astSpec[MVar14].u32MinHeight;
                                MVar16 = pMVar13->astSpec[MVar14].u32MinWidth;
                                DBG_ERR(701, "Invalid Resolution %dx%d, MinWidth is %d and MinHeight is %d\n", MVar12, a, pMVar13->astSpec[MVar14].u32MinWidth, pMVar13->astSpec[MVar14].u32MinHeight);
                            }
                            else if ((pMVar13->astSpec[MVar14].u32MaxWidth < MVar12) || (uVar7 = pMVar13->astSpec[MVar14].u32MaxPixel, uVar7 <= a * MVar12 && a * MVar12 - uVar7 != 0))
                            {
                                MVar18 = pMVar13->astSpec[MVar14].u32MaxPixel;
                                MVar16 = pMVar13->astSpec[MVar14].u32MaxWidth;
                                DBG_ERR(708, "Invalid Resolution %dx%d, MaxWidth is %d and MaxPixel is %d\n", MVar12, a, pMVar13->astSpec[MVar14].u32MaxWidth, pMVar13->astSpec[MVar14].u32MaxPixel);
                            }
                            else
                            {
                                if ((pMVar2->bOutPortEn == 0) || ((pMVar2->stOutPortParam.u32Width <= MVar12 && (pMVar2->stOutPortParam.u32Height <= a))))
                                {
                                    pMVar15 = pMVar2->pstPrevChnRes;
                                    pMVar17 = pMVar13->pstHalDevCb;
                                    if (pMVar15 != NULL)
                                    {
                                        if ((pMVar15->stUserDynamicParam.u32SourceW < MVar12) || (pMVar15->stUserDynamicParam.u32SourceH < a))
                                        {
                                            MVar16 = pMVar15->stUserDynamicParam.u32SourceW;
                                            MVar18 = pMVar15->stUserDynamicParam.u32SourceH;
                                            DBG_ERR(724, "cur chn %ux%u is bigger than prev chn %ux%u\n", MVar12, a, pMVar15->stUserDynamicParam.u32SourceW, pMVar15->stUserDynamicParam.u32SourceH);
                                            goto LAB_p2;
                                        }
                                        if (pMVar15->bStart != 0)
                                        {
                                            p_Var11 = pMVar17->GetResolution;
                                            if ((p_Var11 != NULL) && (MVar6 = (*p_Var11)(pMVar15->hInst,&u32MhalWidth,&u32MhalHeight), MVar6 != 0))
                                            {
                                                MVar16 = pMVar2->u32ChnId;
                                                MVar12 = pMVar13->u32DevId;
                                                DBG_ERR(737, "dev%u chn%u get prev channel mhal resolution failed!\n", pMVar13->u32DevId, pMVar2->u32ChnId);
                                                goto LAB_p1;
                                            }
                                            if ((u32MhalWidth < MVar12) || (u32MhalHeight < a))
                                            {
                                                MVar16 = u32MhalWidth;
                                                MVar18 = u32MhalHeight;
                                                DBG_ERR(744, "cur chn %ux%u is bigger than prev chn %ux%u\n", MVar12, a, u32MhalWidth, u32MhalHeight);
                                                goto LAB_p2;
                                            }
                                        }
                                    }
                                    pMVar15 = pMVar2->pstNextChnRes;
                                    if (pMVar15 != NULL)
                                    {
                                        if ((MVar12 < pMVar15->stUserDynamicParam.u32SourceW) || (a < pMVar15->stUserDynamicParam.u32SourceH))
                                        {
                                            MVar16 = pMVar15->stUserDynamicParam.u32SourceW;
                                            MVar18 = pMVar15->stUserDynamicParam.u32SourceH;
                                            DBG_ERR(763, "cur chn %ux%u is smaller than next chn %ux%u\n", MVar12, a, pMVar15->stUserDynamicParam.u32SourceW, pMVar15->stUserDynamicParam.u32SourceH);
                                            goto LAB_p2;
                                        }
                                        if (pMVar15->bStart != 0)
                                        {
                                            p_Var11 = pMVar17->GetResolution;
                                            if ((p_Var11 != NULL) && (MVar6 = (*p_Var11)(pMVar15->hInst,&u32MhalWidth,&u32MhalHeight), MVar6 != 0))
                                            {
                                                MVar16 = pMVar2->u32ChnId;
                                                MVar12 = pMVar13->u32DevId;
                                                DBG_ERR(776, "dev%u chn%u get next channel mhal resolution failed!\n", pMVar13->u32DevId, pMVar2->u32ChnId);
                                                goto LAB_p1;
                                            }
                                            if ((MVar12 < u32MhalWidth) || (a < u32MhalHeight))
                                            {
                                                MVar16 = u32MhalWidth;
                                                MVar18 = u32MhalHeight;
                                                DBG_ERR(783, "cur chn %ux%u is smaller than next chn %ux%u\n", MVar12, a, u32MhalWidth, u32MhalHeight);
                                                goto LAB_p2;
                                            }
                                        }
                                    }
                                    puVar4 = NULL;
                                    goto LAB_6000a38a;
                                }
                                MVar18 = pMVar2->stOutPortParam.u32Height;
                                MVar16 = pMVar2->stOutPortParam.u32Width;
                                DBG_ERR(715, "%dx%d scdn to %dx%d err\n", MVar12, a, pMVar2->stOutPortParam.u32Width, pMVar2->stOutPortParam.u32Height);
                            }
                        }
                        else
                        {
                            MVar18 = pMVar13->stAlign.u32AlignH;
                            MVar16 = pMVar13->stAlign.u32AlignW;
                            DBG_ERR(694, "Invalid Resolution %dx%d, which should align with %dx%d\n", MVar12, a, pMVar13->stAlign.u32AlignW, pMVar13->stAlign.u32AlignH);
                        }
                    LAB_p2: ;
                    }
                    else
                    {
                        DBG_ERR(668, "Channel max resolution(%dx%d) exceeds device max resolution(%dx%d)\n", MVar16, MVar18, pMVar13->u32DevMaxWidth, pMVar13->u32DevMaxHeight);
                        if (pMVar13->astSpec[MVar14].u32MaxPixel <= pMVar13->u32DevMaxWidth * pMVar13->u32DevMaxHeight)
                            goto LAB_6000a3b8;
                        MVar16 = pMVar13->astSpec[MVar14].u32MaxWidth;
                        a = pMVar13->astSpec[MVar14].u32MaxPixel;
                        MVar18 = ((u32)(a) / (u32)(MVar16));
                        MVar12 = pMVar13->u32DevId;
                        DBG_WRN(673, "Please use MI_VENC_CreateDev to set device%d max width&height, max pixel(%d=%dx%d)\n", pMVar13->u32DevId, pMVar13->astSpec[MVar14].u32MaxPixel, pMVar13->astSpec[MVar14].u32MaxWidth, MVar18);
                    }
                }
            }
            else
            {
                if (MVar9 == E_MI_VENC_MODTYPE_JPEGE)
                {
                    MVar12 = pstAttr->stVeAttr.stAttrJpeg.u32PicWidth;
                    a = pstAttr->stVeAttr.stAttrH264e.u32PicWidth;
                    goto LAB_6000a3c0;
                }
                if (MVar9 == E_MI_VENC_MODTYPE_H264E)
                    goto LAB_6000a3f6;
            }
        LAB_6000a3b8:
            puVar4 = (u8 *)MI_ERR_VENC_ILLEGAL_PARAM;
            goto LAB_6000a38a;
        }
        DBG_ERR(628, "%s null ptr\n", "pstChnRes");
    }
    puVar4 = (u8 *)MI_ERR_VENC_NULL_PTR;
LAB_6000a38a:
    return (MI_S32)puVar4;
}

MI_S32 MI_VENC_CORE_ValidBufferSize(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_InOutBuf_t *pstInOutBuf)
{
    MI_BOOL bVar1;
    MI_VENC_CORE_ChnRes_t *pMVar2;
    u32 uVar3;
    int iVar4;
    MI_SYS_PixelFormat_e b;
    MI_U32 MVar7;
    char *pcVar9;
    MI_SYS_RAM_e MVar11;
    int iVar13;
    u32 uVar14;
    MI_SYS_PixelFormat_e MVar15;
    MI_SYS_PixelFormat_e MVar16;
    u32 b_00;

    pMVar2 = MI_VENC_CORE_GetChnResHandle(VeDev,VeChn);
    MVar16 = pMVar2->stInputBufInfo.ePixelFormat;
    uVar14 = (u32)pMVar2->u8AlignBufW;
    uVar3 = (u32)pMVar2->stInputBufInfo.u16Width;
    if ((MVar16 == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV) || (MVar16 == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU))
    {
        iVar4 = (uVar14 - 1) + uVar3 * 2;
    }
    else
        iVar4 = uVar3 + uVar14 + -1;
    iVar4 = ((int)(iVar4) / (int)(uVar14));
    b = pMVar2->stInputBufInfo.u32Stride[0];
    MVar15 = iVar4 * uVar14;
    if (b < MVar15)
    {
        MVar7 = pMVar2->u32ChnId;
        iVar4 = 2;
        DBG_WRN(828, "dev%d chn%d buff stride %d is smaller than pic stride %d\n", (char *)pMVar2->pstDevRes->u32DevId, pMVar2->u32ChnId, pMVar2->stInputBufInfo.u32Stride[0], MVar15);
    }
    else
    {
        if (pMVar2->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_JPEGE)
        {
            if (pMVar2->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
            {
                MVar7 = pMVar2->stInputBufInfo.u32RamSize;
                if ((MVar16 != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV) && (MVar16 != E_MI_SYS_PIXEL_FRAME_YUV422_YVYU))
                    MVar7 = (MVar7 << 1) / 3;
                MVar11 = pMVar2->stInputBufInfo.eRam;
                if (MVar11 == E_MI_SYS_SRAM)
                {
                    uVar3 = ((u32)(pMVar2->stInputBufInfo.u32BufSize) / (u32)(b));
                }
                else if (MVar11 == E_MI_SYS_DRAM)
                {
                    uVar3 = (u32)pMVar2->stInputBufInfo.u16RingBufRealTotalHeight;
                }
                else
                    uVar3 = 0;
            }
            else
            {
                MVar7 = pMVar2->stInputBufInfo.u32YBufSize;
                if ((pMVar2->stInputBufInfo.stContentCropWindow.u16Width == 0) || (uVar3 = (u32)pMVar2->stInputBufInfo.stContentCropWindow.u16Height, uVar3 == 0))
                    uVar3 = (u32)pMVar2->stInputBufInfo.u16Height;
            }
            b_00 = (u32)pMVar2->u8AlignBufH;
            uVar14 = ((u32)((b_00 - 1) + uVar3) / (u32)(b_00));
            uVar14 = MVar15 * b_00 * uVar14;
            if (MVar7 <= uVar14 && uVar14 - MVar7 != 0)
            {
                uVar14 = (u32)pMVar2->u8AlignBufH;
                uVar3 = ((u32)((uVar14 - 1) + uVar3) / (u32)(uVar14));
                iVar4 = 2;
                iVar13 = uVar3 * uVar14;
                pcVar9 = "\x1b[1;33m";
                DBG_WRN(871, "dev%d chn%d InputYUVBufSize %d is smaller than %dx%d\n", (char *)pMVar2->pstDevRes->u32DevId, pMVar2->u32ChnId, MVar7, MVar15, iVar13);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
            if (pstInOutBuf->eInputMode == E_MI_VENC_IMPL_INPUT_IMI)
            {
                DBG_ERR(885, "input mode %x not support!\n", 4);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
            if (pstInOutBuf->phyInputYUVBuf1 == 0)
            {
                iVar4 = 1;
                DBG_ERR(891, "JPE Input buffer is not assigned\n");
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
            if (1 < pstInOutBuf->eInputMode - E_MI_VENC_IMPL_INPUT_RING)
                goto LAB_6000aab4;
            if (pstInOutBuf->pCmdQ == NULL)
                DBG_ERR(902, "**********IMI/EMI mode need with CMDQ!**********\n");
            *(u16 *)((char *)&iVar4 + 0) = pMVar2->stInputBufInfo.u16Width;
            *(u16 *)((char *)&iVar4 + 2) = pMVar2->stInputBufInfo.u16Height;
            *(u16 *)((char *)&iVar13 + 0) = pMVar2->stInputBufInfo.stContentCropWindow.u16Width;
            *(u16 *)((char *)&iVar13 + 2) = pMVar2->stInputBufInfo.stContentCropWindow.u16Height;
            if (iVar4 != iVar13)
            {
                DBG_ERR(911, "JPE input mod[%d] not support crop\n", pstInOutBuf->eInputMode);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
            MVar16 = pMVar2->stInputBufInfo.ePixelFormat;
            if (pstInOutBuf->eInputMode == E_MI_VENC_IMPL_INPUT_RING)
            {
                if (MVar16 == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
                {
                    pcVar9 = (char *)0x8;
                }
                else if (MVar16 == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU)
                {
                    pcVar9 = (char *)0x8;
                }
                else
                    pcVar9 = (char *)0x10;
                if ((((u32)pstInOutBuf->u16RingBufStartline & (u32)(pcVar9 + -1)) != 0) || (((u32)pstInOutBuf->u16RingBufHeight & (u32)(pcVar9 + -1)) != 0))
                {
                    MVar16 = (MI_SYS_PixelFormat_e)pstInOutBuf->u16RingBufHeight;
                    uVar3 = (u32)pstInOutBuf->u16RingBufStartline;
                    DBG_ERR(925, "JPE ringbuf height not %d aligned! %d,%d.\n", pcVar9, (u32)pstInOutBuf->u16RingBufStartline, MVar16);
                    return MI_ERR_VENC_ILLEGAL_PARAM;
                }
                if (pstInOutBuf->u16RingBufHeight < 0x100)
                {
                    iVar4 = 2;
                    DBG_WRN(930, "JPE ringbuf height < 256\n");
                    return MI_ERR_VENC_ILLEGAL_PARAM;
                }
            LAB_6000aab4:
                uVar3 = (u32)pstInOutBuf->phyOutputBuf;
                if ((((uVar3 != 0 || *(int *)((int)&pstInOutBuf->phyOutputBuf + 4) != 0) && (pstInOutBuf->u32OutputBufSize != 0)) && ((uVar3 & 0xf) == 0)) && ((pstInOutBuf->u32OutputBufSize & 0xf) == 0))
                    return 0;
                DBG_ERR(974, "invalid output buffer, Addr:%llx Size:%d\n", pstInOutBuf->phyOutputBuf, pstInOutBuf->u32OutputBufSize);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
            if (MVar16 - E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 < 2)
            {
                iVar4 = (int)(pMVar2->stInputBufInfo.u16Width + 7) >> 3;
                if ((pstInOutBuf->u32InputYUVBuf1Size < (u32)(iVar4 << 7)) || (pstInOutBuf->u32InputYUVBuf2Size < (u32)(iVar4 << 6)))
                {
                    iVar4 = 1;
                    iVar13 = ((int)(pMVar2->stInputBufInfo.u16Width + 7) >> 3) * 0xc0;
                    MVar15 = pstInOutBuf->u32InputYUVBuf2Size;
                    MVar7 = pstInOutBuf->u32InputYUVBuf1Size;
                    pcVar9 = "\x1b[1;31m";
                    DBG_ERR(951, "%s:%d sram size is not enough, u32SramSize=%d, %d, u32MaxJpegSramSize=%d.\n", "MI_VENC_CORE_ValidBufferSize", 0x3b7, pstInOutBuf->u32InputYUVBuf1Size, pstInOutBuf->u32InputYUVBuf2Size, iVar13);
                    return MI_ERR_VENC_ILLEGAL_PARAM;
                }
                goto LAB_6000aab4;
            }
            if ((MVar16 != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV) && (MVar16 != E_MI_SYS_PIXEL_FRAME_YUV422_YVYU))
            {
                MVar16 = pMVar2->stInputBufInfo.ePixelFormat;
                pcVar9 = "MI_VENC_CORE_ValidBufferSize";
                DBG_ERR(966, "%s:%d unknown format=%d \n", "MI_VENC_CORE_ValidBufferSize", 0x3c6, pMVar2->stInputBufInfo.ePixelFormat);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
            if ((u32)(((int)(pMVar2->stInputBufInfo.u16Width + 7) >> 3) << 8) <= pstInOutBuf->u32InputYUVBuf1Size)
                goto LAB_6000aab4;
            iVar4 = 1;
            MVar15 = ((int)(pMVar2->stInputBufInfo.u16Width + 7) >> 3) << 3;
            DBG_ERR(960, "%s:%d sram size is not enough, u32SramSize=%d u32MaxJpegSramSize=%d.\n", "MI_VENC_CORE_ValidBufferSize", 0x3c0, pstInOutBuf->u32InputYUVBuf1Size, MVar15);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
        MVar7 = pMVar2->stCtx.u32YuvContentW;
        if (pMVar2->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
        {
            bVar1 = pMVar2->pstPrevChnRes == NULL;
        }
        else
            bVar1 = 0;
        if (pMVar2->eInputCompressMode == E_MI_SYS_COMPRESS_MODE_IFC)
        {
            MVar15 = (pMVar2->stCtx.u32YuvContentH * MVar7 + E_MI_SYS_PIXEL_FRAME_YUV422_YVYU) & ~E_MI_SYS_PIXEL_FRAME_YUV422_YVYU;
        }
        else
        {
            MVar16 = (MVar7 + (E_MI_SYS_PIXEL_FRAME_YUV422_VYUY|E_MI_SYS_PIXEL_FRAME_YUV422_YVYU)) & ~(E_MI_SYS_PIXEL_FRAME_YUV422_VYUY|E_MI_SYS_PIXEL_FRAME_YUV422_YVYU);
            if (((b & (E_MI_SYS_PIXEL_FRAME_YUV422_VYUY|E_MI_SYS_PIXEL_FRAME_YUV422_YVYU)) != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV) || (b < MVar16))
            {
                uVar3 = 0x20;
                pcVar9 = (char *)pMVar2->stInputBufInfo.u32Stride[0];
                DBG_ERR(998, "YUVBuf1Stride %u not aligned %u/%u\n", (char *)pMVar2->stInputBufInfo.u32Stride[0], 0x20, MVar16);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
            if (bVar1)
            {
                MVar15 = ((int)(pMVar2->stInputBufInfo.u16Height + 1) >> 1) * b * 2;
            }
            else
                MVar15 = b * ((pMVar2->stCtx.u32YuvContentH + 0x1f) & 0xffffffe0);
        }
        if (MVar15 <= pMVar2->stInputBufInfo.u32YBufSize)
            return 0;
        MVar7 = pMVar2->u32ChnId;
        iVar4 = 2;
        DBG_WRN(1031, "dev%d chn%d InputYUVBufSize %d is smaller than %d\n", (char *)pMVar2->pstDevRes->u32DevId, pMVar2->u32ChnId, pMVar2->stInputBufInfo.u32YBufSize, MVar15);
    }
    return MI_ERR_VENC_ILLEGAL_PARAM;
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
            DBG_ERR(0x44e, "Rc mode:%u unsupport\n", pstAttr->stRcAttr.eRcMode);
            return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    if (*pu32Den == 0)
    {
        DBG_ERR(0x454, "Invalid SrcFrmRateDen:%d. Set to 1\n", *pu32Den);
        *pu32Den = 1;
    }
    if (*pu32Num == 0)
    {
        DBG_ERR(0x45a, "Invalid SrcFrmRateNum:%d. Set to 30\n", *pu32Num);
        *pu32Num = 30;
    }
    if (*pu32Num / *pu32Den > MI_VENC_MAX_FPS)
    {
        DBG_ERR(0x460, "Invalid FPS:%d/%d is over %d, set 30/1 by default\n", *pu32Num, *pu32Den, MI_VENC_MAX_FPS);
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
        DBG_ERR(0x473, "%s null ptr\n", "pstAttr");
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
            DBG_ERR(0x488, "Unsupport eType:%u\n", pstAttr->stVeAttr.eType);
            return MI_ERR_VENC_NOT_SUPPORT;
    }
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_CheckYuvOutputBufSize(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_SYS_BufInfo_t *pstBufInfo)
{
    MI_VENC_CORE_ChnRes_t *pMVar1;
    u32 uVar2;
    int iVar3;
    u32 uVar4;
    u32 uVar5;
    struct MI_VENC_CORE_DevRes_s *pMVar6;
    u32 b;
    u32 uVar7;

    pMVar1 = MI_VENC_CORE_GetChnResHandle(VeDev,VeChn);
    if (pstBufInfo != NULL)
    {
        pMVar6 = pMVar1->pstDevRes;
        uVar4 = (u32)pstBufInfo->stFrameData.u16Height;
        uVar7 = pMVar6->stAlign.stInputFrame420.u32AlignBufW;
        uVar2 = pMVar6->stAlign.stInputFrame420.u32AlignBufH;
        uVar5 = (u32)pstBufInfo->stFrameData.u16Width;
        if (pMVar1->pstNextChnRes != NULL)
        {
            b = uVar2 & 0xffff;
            iVar3 = ((int)((uVar4 - 1) + (uVar2 & 0xffff)) / (int)(b));
            uVar4 = b * iVar3;
            uVar2 = uVar7 & 0xffff;
            iVar3 = ((int)((uVar5 - 1) + (uVar7 & 0xffff)) / (int)(uVar2));
            uVar5 = uVar2 * iVar3;
        }
        if (pstBufInfo->stFrameData.u32BufSize < uVar5 * uVar4 * 3 >> 1)
        {
            DBG_ERR(1200, "dev%u chn%u yuv output size: %ux%u over than private pool size: %u, please refine private pool!\n", pMVar6->u32DevId, pMVar1->u32ChnId, (u32)pstBufInfo->stFrameData.u16Width, (u32)pstBufInfo->stFrameData.u16Height, pstBufInfo->stFrameData.u32BufSize);
            return MI_ERR_VENC_ILLEGAL_PARAM;
        }
    }
    return 0;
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
        DBG_ERR(1237, "PollFile_t is NULL\n");
        return E_MI_COMMON_POLL_NOT_READY;
    }
    pstChnRes = (MI_VENC_CORE_ChnRes_t *)c->private;
    if (!pstChnRes || !pstChnRes->pstPollFile || !pstChnRes->hRingPoolHandle)
        return E_MI_COMMON_POLL_NOT_READY;
    if (pstChnRes->b2PoolExistandSwitchedto2nd && pstChnRes->htmpRingPoolHandle)
    {
        g_mi_sys_internal_apis.mi_sys_Ringpool_GetRecordUnreadNum(pstChnRes->htmpRingPoolHandle, pstChnRes->u32ChnId, FALSE, &pstChnRes->u32RingBufUnreadCount);
    }
    else
        g_mi_sys_internal_apis.mi_sys_Ringpool_GetRecordUnreadNum(pstChnRes->hRingPoolHandle, pstChnRes->u32ChnId, FALSE, &pstChnRes->u32RingBufUnreadCount);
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
    pstChnRes->u32BufSize = MI_VENC_MAX(pstChnRes->u32BufSize, MI_VENC_MIN_ES_BUF_SIZE);
    pstChnRes->u32BufSize = (pstChnRes->u32BufSize + MI_VENC_ES_BUF_ALIGN - 1) & ~(MI_VENC_ES_BUF_ALIGN - 1);
    MI_VENC_INFO(1341, "ms[%lld] dev%u chn%u u32BufSize:0x%x s32Ret:0x%x\n", MI_VENC_BOOT_TIME_MS(), pstChnRes->pstDevRes->u32DevId,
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
        MI_VENC_KMSG(0x54f, "ms[%lld] dev%u chn%u bsp ring info: 0x%llx 0x%px 0x%x\n", MI_VENC_BOOT_TIME_MS(), pstChnRes->pstDevRes->u32DevId,
                 pstChnRes->u32ChnId, pstBspRingBuffer->u64phyAddress, pstBspRingBuffer->pVirtualAddress, pstBspRingBuffer->u32Size);
    }
    else
    {
        pstChnRes->pstDevRes->bBspRingEnable = FALSE;
        DBG_ERR(0x557, "dev%u chn%u bsp ring alloc failed\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
    }
    return s32Ret;
}

MI_S32 MI_VENC_CORE_CreateRingPool(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                   s32Ret              = MI_SUCCESS;
    MI_U8                    u8RingPoolName[32]  = {0};
    MI_VENC_CORE_ChnRes_t *  pstChnRes           = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_SYS_RingPool_Config_t stRingPoolConf;
    _MI_VENC_CORE_CalChnBufsize(VeDev, VeChn);
    stRingPoolConf.u32Alignment         = pstChnRes->pstDevRes->bBspRingEnable ? 16 : CamOsGetCacheLineSize();
    stRingPoolConf.OnContentAvailable   = NULL;
    stRingPoolConf.OnFreeSpaceAvailable = NULL;
    stRingPoolConf.pDrvPrivateData      = NULL;
    stRingPoolConf.u32RingPoolNum       = pstChnRes->pstDevRes->bBspRingEnable ? 1 : pstChnRes->u8MaxTaskCnt;
    stRingPoolConf.bByFrame             = pstChnRes->stCtx.bByFrame;
    stRingPoolConf.bNonIsrUsageOnly     = FALSE;
    if (!pstChnRes->hRingPoolHandle)
    {
        CamOsSnprintf((char *)u8RingPoolName, sizeof(u8RingPoolName), "%s_%d_%d", "ven_es_out", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
        stRingPoolConf.u32SizeOfPool   = pstChnRes->u32BufSize;
        pstChnRes->u32MinAllocSize     = MI_VENC_ES_MIN_ALLOC_SIZE;
        stRingPoolConf.u32MinAllocSize = MI_VENC_ES_MIN_ALLOC_SIZE;
        CamOsTsemDown(&pstChnRes->stPollSemlock);
        s32Ret = g_mi_sys_internal_apis.mi_sys_RingPool_Create(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId, NULL, u8RingPoolName, &stRingPoolConf, &pstChnRes->hRingPoolHandle);
        CamOsTsemUp(&pstChnRes->stPollSemlock);
        if (s32Ret == MI_SUCCESS && pstChnRes->pstDevRes->bBspRingEnable && pstChnRes->hRingPoolHandle)
            _MI_VENC_CORE_SetBspRingBuffer(pstChnRes, pstChnRes->hRingPoolHandle, &pstChnRes->stVencInternalBuf.stOutputEsRringBuf);
    }
    return s32Ret;
}

static void _MI_VENC_CORE_AllocSmoothWindowInfo(MI_VENC_CORE_SmoothWindowInfo_t *pstSmoothWindowInfo)
{
    CamOsMemset(pstSmoothWindowInfo, 0, sizeof(MI_VENC_CORE_SmoothWindowInfo_t));
    pstSmoothWindowInfo->u8SmoothWindowMaxCnt   = 8;
    pstSmoothWindowInfo->pau32SmoothWindowValue = CamOsMemAlloc(8 * sizeof(MI_U32));
    CamOsMemset(pstSmoothWindowInfo->pau32SmoothWindowValue, 0, 8 * sizeof(MI_U32));
}

void MI_VENC_CORE_EncodeSmoothWindowInit(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    _MI_VENC_CORE_AllocSmoothWindowInfo(&pstChnRes->stSmoothWindowEncodeInfo.stSmoothWindowEncodeTime);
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
            DBG_ERR(0x63d, "err:0x%x\n", s32Ret);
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
        return;
    stFrameBuf.u64phyAddress = pstRingPoolRecord->PA;
    stFrameBuf.u32Size       = pstRingPoolRecord->u32Length;
    MI_VENC_INFO(1638, "ms[%lld] dev%u chn%u phyAddr[0x%llx] BufSize[0x%x] FrmNum: %u\n", MI_VENC_BOOT_TIME_MS(), VeDev, VeChn, stFrameBuf.u64phyAddress, stFrameBuf.u32Size, pstChnRes->u32OutFrameCnt);
    s32Ret = MI_VENC_CORE_MhalReleaseFrame(VeDev, VeChn, &stFrameBuf);
    if (s32Ret == MI_SUCCESS && pstChnRes->u32LastBufFullCnt != pstChnRes->u32BufFullIsrCnt)
        pstChnRes->u32LastBufFullCnt = pstChnRes->u32BufFullIsrCnt;
    CamOsMutexLock(&pstChnRes->stJpeRecordMutex);
    while (!CAM_OS_LIST_EMPTY(&pstChnRes->list_entry_jpe_drop_record))
    {
        MI_VENC_CORE_BspRingRecord_t *pstBspRingHeadRecord;
        MI_U64                        u64LastEndPhy;
        u64LastEndPhy = stFrameBuf.u64phyAddress + ((stFrameBuf.u32Size + 15) & ~15);
        do
        {
            if (u64LastEndPhy >= pstCurOutputEsRringBuf->u64phyAddress + pstCurOutputEsRringBuf->u32Size)
                u64LastEndPhy -= pstCurOutputEsRringBuf->u32Size;
            pstBspRingHeadRecord = CAM_OS_LIST_FIRST_ENTRY(&pstChnRes->list_entry_jpe_drop_record, MI_VENC_CORE_BspRingRecord_t, record_for_bsp_ring);
        } while (!pstBspRingHeadRecord);
        if (pstBspRingHeadRecord->stFreeSpace.PA != u64LastEndPhy)
        {
            MI_VENC_INFO(1681, "ms[%lld] dev%u chn%u addr fail 0x%llx 0x%llx\n", MI_VENC_BOOT_TIME_MS(), VeDev, VeChn, u64LastEndPhy, pstBspRingHeadRecord->stFreeSpace.PA);
            break;
        }
        stFrameBuf.u64phyAddress = u64LastEndPhy;
        stFrameBuf.u32Size       = pstBspRingHeadRecord->stFreeSpace.u32Length;
        s32Ret                   = MI_VENC_CORE_MhalReleaseFrame(VeDev, VeChn, &stFrameBuf);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1668, "dev%u chn%u ReleaseFrame 0x%llx 0x%x err:0x%x\n", VeDev, VeChn, stFrameBuf.u64phyAddress, stFrameBuf.u32Size, s32Ret);
            break;
        }
        _CAM_OS_LIST_DEL_ENTRY(&pstBspRingHeadRecord->record_for_bsp_ring);
        CamOsMemRelease(pstBspRingHeadRecord);
    }
    CamOsMutexUnlock(&pstChnRes->stJpeRecordMutex);
}

void MI_VENC_CORE_ReleaseRingPoolRecords(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_SYS_RINGPOOL_HANDLE *ppvVar1;
    MI_VENC_CORE_ChnRes_t *pMVar2;
    u32 v2;
    char *v0;
    MI_S32 MVar3;
    MI_S16 MVar4;
    MI_SYS_RINGPOOL_HANDLE pvVar5;
    int p0;
    MI_SYS_RingPool_Record_t stRingPoolRecord;

    p0 = 0;
    pMVar2 = MI_VENC_CORE_GetChnResHandle(VeDev,VeChn);
    CamOsTsemDown(&pMVar2->stPollSemlock);
    while ( 1 )
    {
        ppvVar1 = &pMVar2->htmpRingPoolHandle;
        if (p0 == 0)
            ppvVar1 = &pMVar2->hRingPoolHandle;
        pvVar5 = *ppvVar1;
        if (pvVar5 != (MI_SYS_RINGPOOL_HANDLE)0x0)
        {
            MVar4 = (MI_S16)pMVar2->u32ChnId;
            while (MVar3 = g_mi_sys_internal_apis.mi_sys_RingPool_GetHeadRecordTimeout (pvVar5,MVar4,&stRingPoolRecord,1,0), MVar3 == 0)
            {
                if (((u32)stRingPoolRecord.u64ExtFlags & 1) != 0)
                    pMVar2->u32InternalRlsCnt = pMVar2->u32InternalRlsCnt + 1;
                g_mi_sys_internal_apis.mi_sys_RingPool_ReleaseHeadRecord (pvVar5,(MI_S16)pMVar2->u32ChnId,0);
                MI_VENC_CORE_ReleaseBspRingBuffer(VeDev,VeChn,&stRingPoolRecord);
                MVar4 = (MI_S16)pMVar2->u32ChnId;
            }
        }
        if (p0 != 0)
            break;
        p0 = 1;
    }
    pMVar2->u32LeftStreamBytes = 0;
    if (((pMVar2->htmpRingPoolHandle != (MI_SYS_RINGPOOL_HANDLE)0x0) && (pMVar2->b2PoolExistandSwitchedto2nd != 0)) && (pMVar2->ref_cnt == 0))
    {
        v2 = g_mi_sys_internal_apis.mi_sys_RingPool_Destroy (pMVar2->pstDevRes->hMiDev,(MI_S16)pMVar2->u32ChnId,pMVar2->htmpRingPoolHandle);
        if (v2 != 0)
        {
            v0 = MI_SYS_Proc_FuncName();
            MI_SYS_Proc_Print(p0,p0,"","\x1b[1;31m","mi_sys_RingPool_Destroy error %x\n", IS_PRINT_MATCH_venc, __FILE__ ,v0,0x6cd,v2);
        }
        pMVar2->b2PoolExistandSwitchedto2nd = 0;
        pMVar2->htmpRingPoolHandle = (MI_SYS_RINGPOOL_HANDLE)0x0;
    }
    CamOsTsemUp(&pMVar2->stPollSemlock);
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
        }
        if (pstChnRes->stCustMap[i].phyAddr)
        {
            s32Ret = g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapFree(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId,
                                                                         pstChnRes->stCustMap[i].phyAddr);
            if (s32Ret)
            {
                DBG_ERR(0x6e9, "dev%u chn%u FreeChnHeap err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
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
        return s32Ret;
    if (pstChnRes->hRingPoolHandle)
    {
        CamOsTsemDown(&pstChnRes->stPollSemlock);
        s32Ret = g_mi_sys_internal_apis.mi_sys_RingPool_Destroy(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId, pstChnRes->hRingPoolHandle);
        if (s32Ret)
            DBG_ERR(1800, "mi_sys_RingPool_Destroy error %x\n", s32Ret);
        pstChnRes->hRingPoolHandle = NULL;
        CamOsTsemUp(&pstChnRes->stPollSemlock);
    }
    if (pstChnRes->htmpRingPoolHandle)
    {
        s32Ret = g_mi_sys_internal_apis.mi_sys_RingPool_Destroy(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId, pstChnRes->htmpRingPoolHandle);
        if (s32Ret)
            DBG_ERR(1811, "mi_sys_RingPool_Destroy error %x\n", s32Ret);
        pstChnRes->htmpRingPoolHandle          = NULL;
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
            CamOsSnprintf((char *)au8Name, sizeof(au8Name), "jpe-alg%d", pstChnRes->u32ChnId);
            s32Ret = g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapAlloc(pstChnRes->pstDevRes->hMiDev, pstChnRes->u32ChnId, NULL, au8Name,
                                                                          pstInternalBuf->stChannelBuf.u32Size,
                                                                          &pstInternalBuf->stChannelBuf.u64phyAddress, FALSE);
            if (s32Ret)
            {
                DBG_ERR(0x739, "dev%u chn%u AllocChnHeap %s err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, au8Name,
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
                DBG_ERR(0x745, "dev%u chn%u null InternalBuf.pVirAddr\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
                return MI_ERR_VENC_NOTREADY;
            }
            MI_VENC_INFO(0x749, "ms[%lld] dev%u chn%u InternalBuf:phyAddr[0x%llx] pVirAddr[%px] size[0x%x]\n", MI_VENC_BOOT_TIME_MS(),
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
        DBG_ERR(0x75b, "%s null ptr\n", "pstChnRes");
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
            DBG_ERR(0x789, "Unsupport eType:%u\n", pstAttr->stVeAttr.eType);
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
        pstChnRes->u32SetParam |= MI_VENC_PARAM_RESTART_INTERVAL;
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
        pstChnRes->u32SetParam |= MI_VENC_PARAM_RESTART_INTERVAL;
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
        DBG_ERR(0x803, "dev%u chn%u unable to set resolution\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    s32Ret = MI_VENC_CORE_ValidateResolution(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, &stChnAttr);
    if (s32Ret != MI_SUCCESS)
    {
        return MI_ERR_VENC_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

void MI_VENC_CORE_AddRecordToBspRingList(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_CORE_TaskInfo_t *pstTaskInfo, MI_SYS_RingPool_Record_t *pNextRecord, MI_BOOL bFromISR, MI_BOOL bContentClosed, MI_BOOL bSuperFrameDrop)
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
        pstBufFullRecord->VA_In_Kernel = pNextRecord->VA_In_Kernel;
        pstBufFullRecord->u32Length    = pNextRecord->u32Length;
        MI_VENC_DEBUG_AddBufferFullRecord(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId,
                                          &pstBufFullRecord->list_entry_record_buf_full);
    }
    if (bFromISR)
    {
        pstBspRingRecord = CamOsMemAllocAtomic(sizeof(MI_VENC_CORE_BspRingRecord_t));
        CamOsMemcpy(&pstBspRingRecord->stFreeSpace, pNextRecord, sizeof(MI_SYS_RingPool_Record_t));
        pstBspRingRecord->bContentClosed = bContentClosed;
        CAM_OS_LIST_ADD_TAIL(&pstBspRingRecord->record_for_bsp_ring, &pstTaskInfo->list_entry_record_of_bsp_ring);
    }
    else if (bSuperFrameDrop)
    {
        pstBspRingRecord = CamOsMemAlloc(sizeof(MI_VENC_CORE_BspRingRecord_t));
        CamOsMemcpy(&pstBspRingRecord->stFreeSpace, pNextRecord, sizeof(MI_SYS_RingPool_Record_t));
        pstBspRingRecord->bContentClosed = bContentClosed;
        CamOsMutexLock(&pstChnRes->stJpeRecordMutex);
        CAM_OS_LIST_ADD_TAIL(&pstBspRingRecord->record_for_bsp_ring, &pstChnRes->list_entry_jpe_drop_record);
        CamOsMutexUnlock(&pstChnRes->stJpeRecordMutex);
    }
    else
    {
        CamOsSpinLockIrqSave(&pstChnRes->spinlock_of_bsp_ring_list);
        pstBspRingRecord = CamOsMemAlloc(sizeof(MI_VENC_CORE_BspRingRecord_t));
        CamOsMemcpy(&pstBspRingRecord->stFreeSpace, pNextRecord, sizeof(MI_SYS_RingPool_Record_t));
        pstBspRingRecord->bContentClosed = bContentClosed;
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
        MI_VENC_INFO(0x864, "ms[%lld] dev%u chn%u TaskInfo[0x%px] AppendRecord[0x%llx 0x%px 0x%x] ContentClosed[%d] BufferFull[%d] FrameNum[%u]\n", MI_VENC_BOOT_TIME_MS(), pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo, pstBspRingRecord->stFreeSpace.PA, pstBspRingRecord->stFreeSpace.VA_In_Kernel, pstBspRingRecord->stFreeSpace.u32Length, pstBspRingRecord->bContentClosed, bBufferFull, pstChnRes->u32OutFrameCnt);
        s32Ret = g_mi_sys_internal_apis.mi_sys_RingPool_AppendTailContentTailRecord( pstTaskInfo->handle, pstChnRes->u32ChnId, FALSE, pstBspRingRecord->bContentClosed, &pstBspRingRecord->stFreeSpace);
        if (s32Ret)
            DBG_ERR(2158, "mi_sys_RingPool_AppendTailContentTailRecord error %x\n", s32Ret);
        CAM_OS_LIST_DEL_INIT(pstPos);
        CamOsMemRelease(pstBspRingRecord);
    }
    CamOsSpinUnlockIrqRestore(&pstChnRes->spinlock_of_bsp_ring_list);
}

void MI_VENC_CORE_JpeRecordBspRingInfo(MI_VENC_CORE_ChnRes_t *pstChnRes, MI_VENC_CORE_TaskInfo_t *pstTaskInfo, MI_VENC_IMPL_EncResult_t *pstEncResult, MI_VENC_IMPL_Status_t *pstStatus, MI_BOOL bFromISR, MI_BOOL bSuperFrameDrop)
{
    MI_U64 u64Pts = 0;
    MI_U64 phyCurrOutBuf;
    MI_U32 u32CurrOutBufSize;

    if ((!bFromISR && !pstEncResult) || (bFromISR && !pstStatus))
    {
        DBG_ERR(2177, "status null pointer\n");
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
    if (!u32CurrOutBufSize || phyCurrOutBuf < pstTaskInfo->stOutputEsRringBuf.u64phyAddress || phyCurrOutBuf >= pstTaskInfo->stOutputEsRringBuf.u64phyAddress + pstTaskInfo->stOutputEsRringBuf.u32Size)
    {
        DBG_ERR(2196, "dev%u chn%u CurrOutBuf: 0x%llx u64phyAddress:0x%llx CurrOutBufSize: 0x%x PoolSize: 0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, phyCurrOutBuf, pstTaskInfo->stOutputEsRringBuf.u64phyAddress, u32CurrOutBufSize, pstTaskInfo->stOutputEsRringBuf.u32Size);
        MI_SYS_Proc_BugOn(2200);
        return;
    }
    if (phyCurrOutBuf + u32CurrOutBufSize > pstTaskInfo->stOutputEsRringBuf.u64phyAddress + pstTaskInfo->stOutputEsRringBuf.u32Size)
    {
        MI_SYS_RingPool_Record_t stFirstRecord;
        CamOsMemcpy(&stFirstRecord, &pstTaskInfo->stNextFreeSpace, sizeof(MI_SYS_RingPool_Record_t));
        stFirstRecord.PA           = phyCurrOutBuf;
        stFirstRecord.bEndOfStream = FALSE;
        stFirstRecord.VA_In_Kernel = (char *)pstTaskInfo->stOutputEsRringBuf.pVirtualAddress + (phyCurrOutBuf - pstTaskInfo->stOutputEsRringBuf.u64phyAddress);
        stFirstRecord.u32Length = pstTaskInfo->stOutputEsRringBuf.u64phyAddress + pstTaskInfo->stOutputEsRringBuf.u32Size - phyCurrOutBuf;
        if (bFromISR)
        {
            stFirstRecord.u8PicQP = pstStatus->u8PicQp;
            g_mi_sys_internal_apis.mi_sys_GetCurPts(&u64Pts);
            stFirstRecord.u64Pts = stFirstRecord.u64Pts == MI_VENC_INVALID_PTS ? u64Pts : stFirstRecord.u64Pts;
        }
        else
            stFirstRecord.u64ExtFlags &= ~1ULL;
        MI_VENC_CORE_AddRecordToBspRingList(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo, &stFirstRecord, bFromISR, FALSE, bSuperFrameDrop);
        pstTaskInfo->stNextFreeSpace.PA           = pstTaskInfo->stOutputEsRringBuf.u64phyAddress;
        pstTaskInfo->stNextFreeSpace.VA_In_Kernel = pstTaskInfo->stOutputEsRringBuf.pVirtualAddress;
        pstTaskInfo->stNextFreeSpace.u32Length    = u32CurrOutBufSize - stFirstRecord.u32Length;
        if (bFromISR)
            pstTaskInfo->stNextFreeSpace.u64Pts = pstTaskInfo->stNextFreeSpace.u64Pts == MI_VENC_INVALID_PTS ? u64Pts : pstTaskInfo->stNextFreeSpace.u64Pts;
    }
    else
    {
        pstTaskInfo->stNextFreeSpace.PA = phyCurrOutBuf;
        pstTaskInfo->stNextFreeSpace.VA_In_Kernel = (char *)pstTaskInfo->stOutputEsRringBuf.pVirtualAddress + (phyCurrOutBuf - pstTaskInfo->stOutputEsRringBuf.u64phyAddress);
        pstTaskInfo->stNextFreeSpace.u32Length = u32CurrOutBufSize;
        if (bFromISR)
        {
            g_mi_sys_internal_apis.mi_sys_GetCurPts(&u64Pts);
            pstTaskInfo->stNextFreeSpace.u64Pts = pstTaskInfo->stNextFreeSpace.u64Pts == MI_VENC_INVALID_PTS ? u64Pts : pstTaskInfo->stNextFreeSpace.u64Pts;
        }
    }
    MI_VENC_CORE_AddRecordToBspRingList(pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo, &pstTaskInfo->stNextFreeSpace, bFromISR, !bFromISR, bSuperFrameDrop);
    MI_VENC_INFO(0x8d5, "ms[%lld] dev%u chn%u TaskInfo 0x%px CurrOutBuf 0x%llx CurrOutBufSize 0x%x FrameNum %u\n", MI_VENC_BOOT_TIME_MS(), pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo, phyCurrOutBuf, u32CurrOutBufSize, pstChnRes->u32OutFrameCnt);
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

void MI_VENC_CORE_ProcessTaskDone(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_VENC_IMPL_EncResult_t *pstEncResult)
{
    MI_S32                   s32Ret;
    MI_U32                   u32CurEncodeSize;
    MI_VENC_CORE_DevRes_t *  pstDevRes;
    MI_VENC_CORE_ChnRes_t *  pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    MI_VENC_CORE_TaskInfo_t *pstTaskInfo = CAM_OS_LIST_FIRST_ENTRY(&pstChnRes->list_head_task_info, MI_VENC_CORE_TaskInfo_t, list_entry_task_info);
    if (pstEncResult->u32OutputBufUsed <= pstTaskInfo->u32HasEncodeSize)
    {
        DBG_ERR(2318, "dev%u chn%u u64SeqNum[%llu] u32OutputBufUsed[0x%x] u32HasEncodeSize[0x%x], buflength[0x%x]\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->u64SeqNum, pstEncResult->u32OutputBufUsed, pstTaskInfo->u32HasEncodeSize, pstTaskInfo->stNextFreeSpace.u32Length);
        return;
    }
    pstDevRes        = pstChnRes->pstDevRes;
    u32CurEncodeSize = pstEncResult->u32OutputBufUsed - pstTaskInfo->u32HasEncodeSize;
    if (!pstDevRes->bBspRingEnable && u32CurEncodeSize > pstTaskInfo->stNextFreeSpace.u32Length)
    {
        DBG_ERR(2344, "dev%u chn%u SeqNum[%llu] OutputBufUsed[0x%x] HasEncodeSize[0x%x] CurEncodeSize[0x%x] BufSize[0x%x]\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->u64SeqNum, pstEncResult->u32OutputBufUsed, pstTaskInfo->u32HasEncodeSize, u32CurEncodeSize, pstTaskInfo->stNextFreeSpace.u32Length);
        return;
    }
    MI_VENC_INFO(0x92f, "ms[%lld] dev%u chn%u u64SeqNum[%llu] eRefType[%u] u32OutputBufUsed[0x%x] u32HasEncodeSize[0x%x] u32CurEncodeSize[0x%x] " "u32BufSize[0x%x]\n", MI_VENC_BOOT_TIME_MS(), pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->u64SeqNum, pstEncResult->stFrameInfo.eRefType, pstEncResult->u32OutputBufUsed, pstTaskInfo->u32HasEncodeSize, u32CurEncodeSize, pstTaskInfo->stNextFreeSpace.u32Length);
    pstTaskInfo->stNextFreeSpace.u64ExtFlags |= (pstEncResult->stFrameInfo.eRefType << 4) | 1;
    pstTaskInfo->stNextFreeSpace.u32Length = u32CurEncodeSize;
    pstTaskInfo->stNextFreeSpace.u64Pts    = pstInputTask->pastInputPortBufInfo[0]->u64Pts == MI_VENC_INVALID_PTS ? pstDevRes->last_wakeup_event_US : pstInputTask->pastInputPortBufInfo[0]->u64Pts;
    pstTaskInfo->stNextFreeSpace.u8PicQP   = pstEncResult->stFrameInfo.u8PicQp;
    pstTaskInfo->stNextFreeSpace.s32PocNum = pstEncResult->stFrameInfo.s32Poc;
    pstChnRes->u8LastQp                    = pstEncResult->stFrameInfo.u8PicQp;
    if (pstDevRes->bBspRingEnable)
        MI_VENC_CORE_JpeRecordBspRingInfo(pstChnRes, pstTaskInfo, pstEncResult, NULL, FALSE, FALSE);
    if (pstEncResult->stFrameInfo.eRefType == E_MI_VENC_IMPL_REF_TYPE_BASE_IDR)
        MI_VENC_DEBUG_SetStartDumpOut(pstDevRes->u32DevId, pstChnRes->u32ChnId);
    MI_VENC_DEBUG_DumpOutputBuf(pstDevRes->u32DevId, pstChnRes->u32ChnId, pstTaskInfo->stNextFreeSpace.VA_In_Kernel, pstTaskInfo->stNextFreeSpace.u32Length);
    if (pstTaskInfo->bOutputEs && !pstDevRes->bBspRingEnable)
    {
        s32Ret = g_mi_sys_internal_apis.mi_sys_RingPool_AppendTailContentTailRecord(pstTaskInfo->handle, pstChnRes->u32ChnId, FALSE, TRUE, &pstTaskInfo->stNextFreeSpace);
        if (s32Ret)
            DBG_ERR(2388, "mi_sys_RingPool_AppendTailContentTailRecord error %x\n", s32Ret);
    }
    else if (pstDevRes->bBspRingEnable)
        MI_VENC_CORE_AppendContentTailRecord(VeDev, VeChn, pstTaskInfo, FALSE);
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
    MI_VENC_CORE_DevRes_t *pMVar1;
    MI_VENC_CORE_ChnRes_t *pMVar3;
    MI_U32 MVar4;
    MI_VENC_CORE_ChnRes_t **ppMVar5;
    MI_VENC_CORE_ChnRes_t **ppMVar6;

    pMVar1 = MI_VENC_CORE_GetDevResHandle(eDevId);
    if (pMVar1 == NULL)
    {
        DBG_ERR(2445, "dev%u is not created.\n", eDevId);
        return -0x5ffddfff;
    }
    if (hInst != (MHAL_VENC_INST_HANDLE)0x0)
    {
        if ((((u32)pMVar1->s32CacheMmaChn < 0x40) && (pMVar3 = MI_VENC_CORE_GetChnResHandle(pMVar1->u32DevId,pMVar1->s32CacheMmaChn), pMVar3 != NULL)) && (pMVar3->hInst == hInst))
        {
            MVar4 = pMVar1->s32CacheMmaChn;
            goto LAB_0001c300;
        }
        ppMVar5 = pMVar1->pastChnRes;
        do
        {
            ppMVar6 = ppMVar5 + 1;
            pMVar3 = *ppMVar5;
            if ((pMVar3 != NULL) && (pMVar3->hInst == hInst))
            {
                MVar4 = pMVar3->u32ChnId;
                goto LAB_0001c300;
            }
            ppMVar5 = ppMVar6;
        } while (ppMVar6 != &pMVar1->pastChnRes[64]);
        DBG_ERR(2479, "dev%u cannot find available channel by inst handle:0x%px\n", pMVar1->u32DevId, hInst);
    }
    MVar4 = 0xffffffff;
LAB_0001c300:
    pMVar1->s32CacheMmaChn = MVar4;
    return MVar4;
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
        MI_SYS_Proc_BugOn(0x9d1);
    }
    return pstTaskInfo;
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
    u16 uVar1;
    MI_BOOL MVar2;
    MI_VENC_CORE_ChnRes_t *v2;
    MI_S32 MVar4;
    u32 uVar5;
    struct MI_VENC_CORE_DevRes_s *pMVar6;
    u32 uVar7;
    u32 v5;
    u32 v8;
    u32 v6;
    MI_U16 local_2c;

    v2 = MI_VENC_CORE_GetChnResHandle(VeDev,VeChn);
    if ((v2 == NULL) || (pMVar6 = v2->pstDevRes, pMVar6 == NULL))
    {
        DBG_ERR(2554, "null pointer error, pstChnRes:%px\n", v2);
        MVar4 = MI_ERR_VENC_NULL_PTR;
    }
    else
    {
        MVar2 = MI_VENC_CORE_IsJpegDevice(pMVar6->u32DevId);
        if (MVar2 == 0)
        {
            v8 = (u32)(u8)pMVar6->stAlign.u32AlignH;
            v6 = v8;
        }
        else
        {
            v8 = (u32)(u8)pMVar6->stAlign.u32AlighRingH422;
            v6 = (u32)(u8)pMVar6->stAlign.u32AlighRingH420;
        }
        uVar7 = pMVar6->stAlign.u32AlignW;
        uVar1 = (((u32)(u8)(v2->u8AlignBufW) << 8) | (u8)(v2->u8AlignBufH));
        local_2c = (MI_U16)VeChn;
        v5 = uVar7 & 0xff;
        uVar7 = (uVar7 & 0xff) << 8 | v8 << 0x10 | uVar7 << 0x18 | v6;
        *(u32 *)&v2->u64BuffAlign = uVar7;
        *(u32 *)((int)&v2->u64BuffAlign + 4) = uVar1 | 0x30000000;
        g_mi_sys_internal_apis.mi_sys_SetInputPortSidebandMsg (pMVar6->hMiDev,local_2c,0,0, (u64)(((u64)(u16)(uVar1) << 32) | (u32)(uVar7)) | 0x3000000000000000);
        uVar5 = *(u32 *)((int)&v2->u64BuffAlign + 4);
        uVar7 = v5;
        MI_VENC_INFO(2577, "ms[%lld] dev%u chn%u u8AlignBuffW:%u u8AlignBuffH:%u u8AlignBuff422W:%u u8AlignBuff422H:%u u64Msg:0x%llx\n", mi_sys_get_boot_time_in_ns() / 1000000, v2->pstDevRes->u32DevId, v2->u32ChnId, v5, v6, v5, v8, (((u64)(u32)(uVar5) << 32) | (u32)((u32)v2->u64BuffAlign)));
        MVar4 = 0;
    }
    return MVar4;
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
        DBG_ERR(2593, "null pointer error, pstChnRes:%px\n", pstChnRes);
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
        DBG_ERR(2648, "dev%u chn%u set BufExtConf err:0x%x\n", pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
    }
    pstChnRes->u8AlignBufW = stBufExtraConf.u16BufHAlignment;
    pstChnRes->u8AlignBufH = stBufExtraConf.u16BufVAlignment;
    MI_VENC_INFO(2655,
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
        DBG_WRN(2686, "Restart Interval Invalid Force disbale rowCount %d %dx%d\n", pstAttr->stVeAttr.stAttrJpeg.u32RestartMakerPerRowCnt,
                u32Width, u32Height);
        CamOsMemset(&pstChnRes->stJpeUserParams.stJpeRstMarkerParams, 0, sizeof(ST_JpeRstMarkerParams));
    }
    if (pstHalDevCb->SetRestartInterval)
    {
        s32Ret = pstHalDevCb->SetRestartInterval(pstChnRes->hInst, &pstChnRes->stJpeUserParams);
        if (s32Ret)
        {
            DBG_ERR(2697, "dev%u chn%u set jpeg restart interval err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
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
        DBG_ERR(0xa9d, "%s null ptr\n", "pstChnRes");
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
        DBG_ERR(0xab3, "%s null ptr\n", "pstChnRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!pstAttr)
    {
        DBG_ERR(0xab4, "%s null ptr\n", "pstAttr");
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
                DBG_ERR(0xabf, "dev%u chn%u set RC err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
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
                DBG_ERR(0xacb, "dev%u chn%u set RC err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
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
        DBG_ERR(0xada, "%s null ptr\n", "pstChnRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!pstAttr)
    {
        DBG_ERR(0xadb, "%s null ptr\n", "pstAttr");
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
                DBG_ERR(0xb02, "dev%u chn%u set param err 0x%x.\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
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
                DBG_ERR(0xb1b, "dev%u chn%u set param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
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
                DBG_ERR(0xb27, "dev%u chn%u set RC err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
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
            DBG_ERR(0xb3e, "dev%u chn%u set param err:0x%x.\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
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
        DBG_ERR(2897, "%s null ptr\n", "pstChnRes");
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
                DBG_ERR(2938, "dev%u chn%u set param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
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
        u32SliceRow  = (pstChnRes->stSplit.u32SliceRowCount + 1) / 2;
    }
    else if (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E)
    {
        u32BlockSize = 32;
        u32SliceRow  = (pstChnRes->stSplit.u32SliceRowCount + 1) / 2;
    }
    else
    {
        u32BlockSize = 0;
        u32SliceRow  = 0;
    }
    if (pstChnRes->stSplit.eSliceMode == E_MI_ONE_SLICE)
        goto DISABLE_SPLIT;
    u16BlockRows = MI_VENC_ALIGN_UP(pstChnRes->stCtx.u32EncH, u32BlockSize) / u32BlockSize;
    if (!u16BlockRows)
        goto DISABLE_SPLIT;
    if (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING && !pstChnRes->pstPrevChnRes && !pstChnRes->stCtx.bByFrame)
    {
        DBG_WRN(3084, "chn%u is ringmode, can not set SplitEnable without by frame\n", VeChn);
        s32Ret = MI_ERR_VENC_NOT_SUPPORT;
        goto DISABLE_SPLIT;
    }
    if (u32SliceRow > u16BlockRows)
    {
        DBG_ERR(3090, "chn%d error muti slice param: slice row :0x%x, height in mb 0x%x\n", VeChn, pstChnRes->stSplit.u32SliceRowCount, u16BlockRows);
        s32Ret = MI_ERR_VENC_ILLEGAL_PARAM;
        goto DISABLE_SPLIT;
    }
    if (pstChnRes->stSplit.u32SliceRowCount & 1)
    {
        DBG_WRN(3100, "chn%d codec %d multislice unit is %d, set rows[%d]->[%d].\n", VeChn, pstChnRes->stChnAttr.stVeAttr.eType, u32BlockSize, pstChnRes->stSplit.u32SliceRowCount, u32SliceRow * 2);
        pstChnRes->stSplit.u32SliceRowCount = u32SliceRow * 2;
    }
    u8SliceNum = MI_VENC_ALIGN_UP(u16BlockRows, u32SliceRow) / u32SliceRow;
    if (u8SliceNum > MI_VENC_MAX_SLICE_NUM)
    {
        DBG_ERR(3107, "chn%d multi slice %d>%d(max). height=%d, row=%d\n", VeChn, u8SliceNum, MI_VENC_MAX_SLICE_NUM, pstChnRes->stCtx.u32EncH, u32SliceRow);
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

MI_S32 _VencWrapperSetIntraRefreshInfo(MI_VENC_CHN VeChn, ST_HalIntraRefresh *pstIntraRefresh, MI_VENC_CORE_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8  u8MaxLineNum;
    MI_U8  u8FrameNum;
    MI_U16 u16RefreshLines;

    if (!pstIntraRefresh->u8IntraRefreshSeqEn || !pstChnRes->stCtx.u32EncH)
        goto DISABLE_REFRESH;
    u8MaxLineNum = MI_VENC_ALIGN_UP(pstChnRes->stCtx.u32EncH, pstIntraRefresh->u8IntraRefreshMb) / pstIntraRefresh->u8IntraRefreshMb;
    if (!pstIntraRefresh->u8IntraRefreshLineNum || pstIntraRefresh->u8IntraRefreshLineNum > u8MaxLineNum)
    {
        DBG_ERR(3143, "chn%d Disable IntraRefresh, RefreshLineNum %d invalid. max %d\n", VeChn, pstIntraRefresh->u8IntraRefreshLineNum, u8MaxLineNum);
        goto DISABLE_ALL;
    }
    if (pstChnRes->stRefParam.u32Enhance)
    {
        DBG_WRN(3150, "chn%d Disable IntraRefresh, because mutiple layer ref or long term layer ref on\n", VeChn);
        goto DISABLE_ALL;
    }
    u16RefreshLines = pstIntraRefresh->u8IntraRefreshMb * pstIntraRefresh->u8IntraRefreshLineNum;
    u8FrameNum      = MI_VENC_ALIGN_UP(pstChnRes->stCtx.u32EncH, u16RefreshLines) / u16RefreshLines;
    if (u8FrameNum > MI_VENC_MAX_SLICE_NUM)
    {
        DBG_ERR(3157, "chn%d %d>max, height=%d, line=%d\n", VeChn, u8FrameNum, pstChnRes->stCtx.u32EncH, pstIntraRefresh->u8IntraRefreshLineNum);
        goto DISABLE_ALL;
    }
    if (u8FrameNum > pstChnRes->stCtx.u32Gop)
    {
        DBG_WRN(3165, "chn%d Disable IntraRefresh, GDR frame :%d>GOP size:%d\n", VeChn, u8FrameNum, pstChnRes->stCtx.u32Gop);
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
    MS_U8 MVar1;
    u32 uVar2;
    MI_U8 MVar3;
    u16 uVar4;
    uint8 uVar5;
    uint8 uVar6;
    uint8 uVar7;
    uint8 uVar8;
    uint8 uVar9;
    uint8 uVar10;
    uint8 uVar11;
    u8 uVar12;
    MI_BOOL MVar13;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    int iVar15;
    MS_S32 MVar16;
    u32 uVar18;
    MI_U32 MVar19;
    uint32 uVar20;
    MI_U32 MVar21;
    MI_VENC_ModType_e MVar22;
    u32 uVar23;
    u8 bVar24;
    MI_U32 MVar25;
    MI_VENC_SLICE_MODE_e MVar26;
    MI_SYS_PixelFormat_e MVar27;
    E_JPE_RAW_FORMAT EVar28;
    MI_VENC_DEBUG_ProcSet_t *pMVar29;
    u32 uVar30;
    MI_VENC_CropCfg_t *p0;
    MI_VENC_DRVCFG_HalDevCb_t *pMVar31;
    struct MI_VENC_CORE_DevRes_s *pMVar32;
    u32 uVar33;
    MI_VENC_Rect_t stCropRect;

    pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev,VeChn);
    pMVar32 = pstChnRes->pstDevRes;
    pMVar31 = pMVar32->pstHalDevCb;
    if (pMVar31 == NULL)
    {
        DBG_ERR(3210, "%s null ptr\n", "pstHalDevCb");
        return MI_ERR_VENC_NULL_PTR;
    }
    uVar30 = pstChnRes->u32SetParam;
    if (uVar30 == 0)
        return 0;
    if ((int)(uVar30 << 0x1a) < 0)
    {
        uVar2 = *(u32 *)((u8 *)&pstChnRes->stUserDynamicParam.stUserCrop + 0x1);
        MVar19 = pstChnRes->stUserDynamicParam.stUserCrop.stRect.u32Left;
        MVar21 = pstChnRes->stUserDynamicParam.stUserCrop.stRect.u32Top;
        MVar25 = pstChnRes->stUserDynamicParam.stUserCrop.stRect.u32Width;
        pstChnRes->stCrop.bEnable = pstChnRes->stUserDynamicParam.stUserCrop.bEnable;
        *(u32 *)((u8 *)&(pstChnRes->stCrop) + 0x1) = uVar2;
        pstChnRes->stCrop.stRect.u32Left = MVar19;
        pstChnRes->stCrop.stRect.u32Top = MVar21;
        pstChnRes->stCrop.stRect.u32Width = MVar25;
        pstChnRes->stCrop.stRect.u32Height = pstChnRes->stUserDynamicParam.stUserCrop.stRect.u32Height;
    }
    if ((int)(uVar30 << 0xd) < 0)
    {
        uVar2 = *(u32 *)((u8 *)&pstChnRes->stUserDynamicParam.stUserSplit + 0x1);
        MVar19 = pstChnRes->stUserDynamicParam.stUserSplit.u32SliceRowCount;
        MVar13 = pstChnRes->stUserDynamicParam.stUserSplit.bSliceIrqEnable;
        MVar3 = pstChnRes->stUserDynamicParam.stUserSplit.u8SliceNum;
        uVar4 = *(u16 *)((u8 *)&pstChnRes->stUserDynamicParam.stUserSplit + 0xa);
        MVar26 = pstChnRes->stUserDynamicParam.stUserSplit.eSliceMode;
        pstChnRes->stSplit.bSplitEnable = pstChnRes->stUserDynamicParam.stUserSplit.bSplitEnable;
        *(u32 *)((u8 *)&(pstChnRes->stSplit) + 0x1) = uVar2;
        pstChnRes->stSplit.u32SliceRowCount = MVar19;
        pstChnRes->stSplit.bSliceIrqEnable = MVar13;
        pstChnRes->stSplit.u8SliceNum = MVar3;
        *(u16 *)((u8 *)&(pstChnRes->stSplit) + 0xa) = uVar4;
        pstChnRes->stSplit.eSliceMode = MVar26;
    }
    if ((int)(uVar30 << 0x10) < 0)
    {
        uVar2 = *(u32 *)((u8 *)&pstChnRes->stUserDynamicParam.stUserFrameIntraFresh + 0x1);
        uVar20 = pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshLineNum;
        uVar5 = pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshFrameEn;
        uVar6 = pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshFrameSliceNum;
        uVar7 = pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshMb;
        uVar8 = pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshPictureYPosEnd;
        uVar9 = pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshYPosMin;
        uVar10 = pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshYPosMax;
        uVar11 = pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshPosFactor;
        uVar12 = *((u8 *)&pstChnRes->stUserDynamicParam.stUserFrameIntraFresh + 0xf);
        pstChnRes->stCoreFrameIntraFresh.u8IntraRefreshSeqEn = pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshSeqEn;
        *(u32 *)((u8 *)&(pstChnRes->stCoreFrameIntraFresh) + 0x1) = uVar2;
        pstChnRes->stCoreFrameIntraFresh.u8IntraRefreshLineNum = uVar20;
        pstChnRes->stCoreFrameIntraFresh.u8IntraRefreshFrameEn = uVar5;
        pstChnRes->stCoreFrameIntraFresh.u8IntraRefreshFrameSliceNum = uVar6;
        pstChnRes->stCoreFrameIntraFresh.u8IntraRefreshMb = uVar7;
        pstChnRes->stCoreFrameIntraFresh.u8IntraRefreshPictureYPosEnd = uVar8;
        pstChnRes->stCoreFrameIntraFresh.u8IntraRefreshYPosMin = uVar9;
        pstChnRes->stCoreFrameIntraFresh.u8IntraRefreshYPosMax = uVar10;
        pstChnRes->stCoreFrameIntraFresh.u8IntraRefreshPosFactor = uVar11;
        *((u8 *)&(pstChnRes->stCoreFrameIntraFresh) + 0xf) = uVar12;
    }
    if ((int)(uVar30 << 0x18) < 0)
        memcpy(&pstChnRes->stRoiAresCfg,&pstChnRes->stUserDynamicParam.stUserRoi,0x1cc);
    if ((int)(uVar30 << 0x1e) < 0)
    {
        uVar2 = *(u32 *)((u8 *)&(pstChnRes->stCrop) + 0x1);
        MVar19 = pstChnRes->stCrop.stRect.u32Left;
        MVar21 = pstChnRes->stCrop.stRect.u32Top;
        MVar25 = pstChnRes->stCrop.stRect.u32Width;
        pstChnRes->stUserDynamicParam.stUserCrop.bEnable = pstChnRes->stCrop.bEnable;
        *(u32 *)((u8 *)&pstChnRes->stUserDynamicParam.stUserCrop + 0x1) = uVar2;
        pstChnRes->stUserDynamicParam.stUserCrop.stRect.u32Left = MVar19;
        pstChnRes->stUserDynamicParam.stUserCrop.stRect.u32Top = MVar21;
        pstChnRes->stUserDynamicParam.stUserCrop.stRect.u32Width = MVar25;
        pstChnRes->stUserDynamicParam.stUserCrop.stRect.u32Height = pstChnRes->stCrop.stRect.u32Height;
        uVar2 = *(u32 *)((u8 *)&(pstChnRes->stSplit) + 0x1);
        MVar19 = pstChnRes->stSplit.u32SliceRowCount;
        MVar13 = pstChnRes->stSplit.bSliceIrqEnable;
        MVar3 = pstChnRes->stSplit.u8SliceNum;
        uVar4 = *(u16 *)((u8 *)&(pstChnRes->stSplit) + 0xa);
        MVar26 = pstChnRes->stSplit.eSliceMode;
        pstChnRes->stUserDynamicParam.stUserSplit.bSplitEnable = pstChnRes->stSplit.bSplitEnable;
        *(u32 *)((u8 *)&pstChnRes->stUserDynamicParam.stUserSplit + 0x1) = uVar2;
        pstChnRes->stUserDynamicParam.stUserSplit.u32SliceRowCount = MVar19;
        pstChnRes->stUserDynamicParam.stUserSplit.bSliceIrqEnable = MVar13;
        pstChnRes->stUserDynamicParam.stUserSplit.u8SliceNum = MVar3;
        *(u16 *)((u8 *)&pstChnRes->stUserDynamicParam.stUserSplit + 0xa) = uVar4;
        pstChnRes->stUserDynamicParam.stUserSplit.eSliceMode = MVar26;
        uVar2 = *(u32 *)((u8 *)&(pstChnRes->stCoreFrameIntraFresh) + 0x1);
        uVar20 = pstChnRes->stCoreFrameIntraFresh.u8IntraRefreshLineNum;
        uVar5 = pstChnRes->stCoreFrameIntraFresh.u8IntraRefreshFrameEn;
        uVar6 = pstChnRes->stCoreFrameIntraFresh.u8IntraRefreshFrameSliceNum;
        uVar7 = pstChnRes->stCoreFrameIntraFresh.u8IntraRefreshMb;
        uVar8 = pstChnRes->stCoreFrameIntraFresh.u8IntraRefreshPictureYPosEnd;
        uVar9 = pstChnRes->stCoreFrameIntraFresh.u8IntraRefreshYPosMin;
        uVar10 = pstChnRes->stCoreFrameIntraFresh.u8IntraRefreshYPosMax;
        uVar11 = pstChnRes->stCoreFrameIntraFresh.u8IntraRefreshPosFactor;
        uVar12 = *((u8 *)&(pstChnRes->stCoreFrameIntraFresh) + 0xf);
        pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshSeqEn = pstChnRes->stCoreFrameIntraFresh.u8IntraRefreshSeqEn;
        *(u32 *)((u8 *)&pstChnRes->stUserDynamicParam.stUserFrameIntraFresh + 0x1) = uVar2;
        pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshLineNum = uVar20;
        pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshFrameEn = uVar5;
        pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshFrameSliceNum = uVar6;
        pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshMb = uVar7;
        pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshPictureYPosEnd = uVar8;
        pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshYPosMin = uVar9;
        pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshYPosMax = uVar10;
        pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshPosFactor = uVar11;
        *((u8 *)&pstChnRes->stUserDynamicParam.stUserFrameIntraFresh + 0xf) = uVar12;
        memcpy(&pstChnRes->stUserDynamicParam.stUserRoi,&pstChnRes->stRoiAresCfg,0x1cc);
    }
    if (((uVar30 & 0x48022) != 0) && (MVar13 = MI_VENC_CORE_IsH26xDevice(pMVar32->u32DevId), MVar13 != 0))
    {
        _MI_VENC_CORE_SetSplitInfo(VeChn,pstChnRes);
        _VencWrapperSetIntraRefreshInfo(VeChn,&pstChnRes->stCoreFrameIntraFresh,pstChnRes);
    }
    if ((((int)(pstChnRes->u32SetParam << 0x1f) < 0) && (pstChnRes->bStart != 0)) && (pstChnRes->bStreamOn != 0))
    {
        iVar15 = CAM_OS_LIST_EMPTY(&pstChnRes->list_head_task_info);
        if (iVar15 == 0)
        {
            MVar19 = pMVar32->u32DevId;
            MI_VENC_INFO(3269, "ms[%lld] dev%u chn%u is busy\n", mi_sys_get_boot_time_in_ns() / 1000000, pMVar32->u32DevId, VeChn);
            return MI_ERR_VENC_BUSY;
        }
        if ((pMVar31->StreamOff == NULL) || (MVar16 = (*pMVar31->StreamOff)(pstChnRes->hInst), MVar16 == 0))
        {
            pstChnRes->bStreamOn = 0;
            goto LAB_6000e430;
        }
        MVar19 = pstChnRes->pstDevRes->u32DevId;
        DBG_ERR(3279, "dev%u chn%u STREAM OFF err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, MVar16);
    LAB_p1:
        uVar30 = MI_ERR_VENC_UNDEFINED;
    }
    else
    {
    LAB_6000e430:
        if ((int)(pstChnRes->u32SetParam << 0x1e) < 0)
        {
            MVar13 = MI_VENC_CORE_IsJpegDevice(pstChnRes->pstDevRes->u32DevId);
            if (MVar13 != 0)
            {
                MVar21 = pstChnRes->stCtx.u32YuvContentH;
                MVar19 = pstChnRes->stCtx.u32YuvContentW;
                pstChnRes->stJpeUserParams.stJpeResolutionParams.u32CropOffsetX = 0;
                pstChnRes->stJpeUserParams.stJpeResolutionParams.u32CropOffsetY = 0;
                pstChnRes->stJpeUserParams.stJpeResolutionParams.u32CropH = MVar21;
                pstChnRes->stJpeUserParams.stJpeResolutionParams.u32Width = MVar19;
                pstChnRes->stJpeUserParams.stJpeResolutionParams.u32Height = MVar21;
                MVar27 = pstChnRes->eInputFormat;
                pstChnRes->stJpeUserParams.stJpeResolutionParams.u32CropW = MVar19;
                if (MVar27 == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21)
                {
                    EVar28 = JPE_RAW_NV21;
                }
                else if (MVar27 < E_MI_SYS_PIXEL_FRAME_YUV_TILE_420)
                {
                    EVar28 = JPE_RAW_YUYV;
                    if (MVar27 != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
                    {
                        if (MVar27 != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
                            goto LAB_6000e46c;
                        EVar28 = JPE_RAW_NV12;
                    }
                }
                else
                {
                    if (MVar27 != E_MI_SYS_PIXEL_FRAME_YUV422_YVYU)
                    {
                    LAB_6000e46c:
                        DBG_ERR(3318, "dev%u chn%u error format\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
                        goto LAB_6000e4ae;
                    }
                    EVar28 = JPE_RAW_YVYU;
                }
                pstChnRes->stJpeUserParams.stJpeResolutionParams.eRawFormat = EVar28;
            }
        LAB_6000e4ae:
            if ((pMVar31->SetResolution != NULL) && (uVar30 = (*pMVar31->SetResolution) (pstChnRes->hInst,pstChnRes->stCtx.u32YuvContentW, pstChnRes->stCtx.u32YuvContentH,pstChnRes->eInputFormat), uVar30 != 0))
            {
                DBG_ERR(3328, "dev%u chn%u set resolution err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, uVar30);
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
            MVar19 = pstChnRes->stCtx.u32YuvContentW;
            if (pstChnRes->stUserDynamicParam.bSetRes == 0)
            {
                MVar13 = MI_VENC_CORE_IsJpegDevice(pstChnRes->pstDevRes->u32DevId);
                MVar21 = pstChnRes->stCtx.u32YuvContentH;
                if (MVar13 == 0)
                {
                    pstChnRes->stUserDynamicParam.u32SourceW = MVar19;
                    pstChnRes->stUserDynamicParam.u32SourceH = MVar21;
                }
                else
                {
                    uVar33 = pMVar32->stAlign.u32AlignW;
                    uVar30 = pMVar32->stAlign.u32AlignH;
                    if ((pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME) || (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING))
                    {
                        if (pstChnRes->eInputFormat - E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 < 2)
                        {
                            uVar30 = pMVar32->stAlign.u32AlighRingH420;
                        }
                        else
                            uVar30 = pMVar32->stAlign.u32AlighRingH422;
                    }
                    uVar18 = ((u32)((pstChnRes->stUserDynamicParam.u32SourceH - 1) + uVar30) / (u32)(uVar30));
                    if (uVar18 * uVar30 - MVar21 != 0)
                        pstChnRes->stUserDynamicParam.u32SourceH = MVar21;
                    uVar30 = ((u32)((pstChnRes->stUserDynamicParam.u32SourceW - 1) + uVar33) / (u32)(uVar33));
                    if (uVar33 * uVar30 - MVar19 != 0)
                        pstChnRes->stUserDynamicParam.u32SourceW = MVar19;
                }
            }
            else if ((pstChnRes->stUserDynamicParam.u32SourceW == MVar19) && (pstChnRes->stCtx.u32YuvContentH == pstChnRes->stUserDynamicParam.u32SourceH))
            {
                pstChnRes->stUserDynamicParam.bSetRes = 0;
            }
            else
                DBG_WRN(3367, "yuv new resolution(%dx%d) not equal to user set (%dx%d)\n", pstChnRes->stCtx.u32YuvContentW, pstChnRes->stCtx.u32YuvContentH, pstChnRes->stUserDynamicParam.u32SourceW, pstChnRes->stUserDynamicParam.u32SourceH);
            pstChnRes->u32SetParam = pstChnRes->u32SetParam & 0xfffffffd;
        }
        if ((int)(pstChnRes->u32SetParam << 0x1a) < 0)
        {
            stCropRect.u32Left = pstChnRes->stCrop.stRect.u32Left;
            stCropRect.u32Top = pstChnRes->stCrop.stRect.u32Top;
            stCropRect.u32Width = pstChnRes->stCrop.stRect.u32Width;
            stCropRect.u32Height = pstChnRes->stCrop.stRect.u32Height;
            if (pstChnRes->stCrop.bEnable == 0)
            {
                stCropRect.u32Width = pstChnRes->stCtx.u32EncW;
                stCropRect.u32Height = pstChnRes->stCtx.u32EncH;
                stCropRect.u32Left = 0;
                stCropRect.u32Top = 0;
            }
            if ((pMVar31->SetCrop != NULL) && (uVar30 = (*pMVar31->SetCrop)(pstChnRes->hInst,&stCropRect), uVar30 != 0))
            {
                p0 = &pstChnRes->stCrop;
                DBG_ERR(3388, "dev%u chn%u set param err:0x%x. en:%d (%d,%d %dx%d)\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, uVar30, (u32)pstChnRes->stCrop.bEnable, stCropRect.u32Left, stCropRect.u32Top, stCropRect.u32Width, stCropRect.u32Height);
                CamOsMemset(p0,0,0x14);
                uVar2 = *(u32 *)((u8 *)p0 + 0x1);
                MVar19 = pstChnRes->stCrop.stRect.u32Left;
                MVar21 = pstChnRes->stCrop.stRect.u32Top;
                MVar25 = pstChnRes->stCrop.stRect.u32Width;
                pstChnRes->stUserDynamicParam.stUserCrop.bEnable = p0->bEnable;
                *(u32 *)((u8 *)&pstChnRes->stUserDynamicParam.stUserCrop + 0x1) = uVar2;
                pstChnRes->stUserDynamicParam.stUserCrop.stRect.u32Left = MVar19;
                pstChnRes->stUserDynamicParam.stUserCrop.stRect.u32Top = MVar21;
                pstChnRes->stUserDynamicParam.stUserCrop.stRect.u32Width = MVar25;
                pstChnRes->stUserDynamicParam.stUserCrop.stRect.u32Height = pstChnRes->stCrop.stRect.u32Height;
                return MI_ERR_VENC_ILLEGAL_PARAM;
            }
            pstChnRes->u32SetParam = pstChnRes->u32SetParam & 0xffffffdf;
        }
        if ((pstChnRes->u32SetParam & 0x10) == 0)
        {
            uVar30 = 0;
        }
        else
        {
            uVar30 = 0;
            if (pMVar31->SetParamRef != NULL)
                uVar30 = (*pMVar31->SetParamRef)(pstChnRes->hInst,&pstChnRes->stRefParam);
            pstChnRes->u32SetParam = pstChnRes->u32SetParam & 0xffffffef;
        }
        if ((int)(pstChnRes->u32SetParam << 0x1d) < 0)
        {
            if ((pMVar31->SetProfile != NULL) && (pstChnRes->stChnAttr.stVeAttr.eType == E_MI_VENC_MODTYPE_H264E))
                uVar30 = (*pMVar31->SetProfile) (pstChnRes->hInst, pstChnRes->stChnAttr.stVeAttr.stAttrH264e.u32Profile);
            pstChnRes->u32SetParam = pstChnRes->u32SetParam & 0xfffffffb;
        }
        if ((int)(pstChnRes->u32SetParam << 0xd) < 0)
        {
            if (pMVar31->SetSplitCtl != NULL)
                uVar30 = (*pMVar31->SetSplitCtl)(pstChnRes->hInst,&pstChnRes->stSplit);
            pstChnRes->u32SetParam = pstChnRes->u32SetParam & 0xfffbffff;
        }
        if ((int)(pstChnRes->u32SetParam << 0x1c) < 0)
        {
            uVar30 = MI_VENC_CORE_SetRestartInterval(VeDev,VeChn,&pstChnRes->stChnAttr);
            pstChnRes->u32SetParam = pstChnRes->u32SetParam & 0xfffffff7;
        }
        if ((int)(pstChnRes->u32SetParam << 0x10) < 0)
        {
            if (pMVar31->SetIntraRefresh != NULL)
                uVar30 = (*pMVar31->SetIntraRefresh)(pstChnRes->hInst,&pstChnRes->stCoreFrameIntraFresh);
            pstChnRes->u32SetParam = pstChnRes->u32SetParam & 0xffff7fff;
        }
        if ((int)(pstChnRes->u32SetParam << 0x18) < 0)
        {
            MVar19 = 0;
            do
            {
                uVar30 = MI_VENC_CORE_SetRoiCfg(pstChnRes,MVar19);
                MVar19 = MVar19 + 1;
            } while (MVar19 != 0x10);
            pstChnRes->u32SetParam = pstChnRes->u32SetParam & 0xffffff7f;
        }
        if ((int)(pstChnRes->u32SetParam << 0x17) < 0)
        {
            if (pMVar31->SetRoiCfg != NULL)
                uVar30 = (*pMVar31->SetRoiCfg) (pstChnRes->hInst,E_MI_VENC_IMPL_ROI_MODE_QPMAP, &pstChnRes->stAdvCustRcAttr);
            pstChnRes->u32SetParam = pstChnRes->u32SetParam & 0xfffffeff;
        }
        if ((int)(pstChnRes->u32SetParam << 0x15) < 0)
        {
            if (pMVar31->SetRoiCfg != NULL)
                uVar30 = (*pMVar31->SetRoiCfg) (pstChnRes->hInst,E_MI_VENC_IMPL_ROI_MODE_BGFPS, &pstChnRes->stRoiBgFrmRate);
            pstChnRes->u32SetParam = pstChnRes->u32SetParam & 0xfffffbff;
        }
        if ((int)(pstChnRes->u32SetParam << 0x16) < 0)
        {
            MI_VENC_CORE_SetCustomMap(pMVar32->u32DevId,VeChn);
            pstChnRes->u32SetParam = pstChnRes->u32SetParam & 0xfffffdff;
        }
        if ((int)(pstChnRes->u32SetParam << 0x13) < 0)
        {
            uVar30 = _MI_VENC_CORE_ConfigRcAttr(pstChnRes,&pstChnRes->stChnAttr);
            pstChnRes->u32SetParam = pstChnRes->u32SetParam & 0xffffefff;
            pMVar29 = pstChnRes->pstDebugProcSet;
            if ((pMVar29 != NULL) && (pMVar29->u8Setflag != 0))
            {
                pMVar29->u8Setflag = 0;
                if ((pstChnRes->pstDebugProcSet->stScalingList.s32Scalinglist != -1) && (pMVar31->SetParamScalinglist != NULL))
                {
                    uVar30 = (*pMVar31->SetParamScalinglist) (pstChnRes->hInst,&pstChnRes->pstDebugProcSet->stScalingList);
                    pstChnRes->pstDebugProcSet->stScalingList.s32Scalinglist = -1;
                }
                pMVar29 = pstChnRes->pstDebugProcSet;
                if ((pMVar29->stPenalty.u64ChangeMask != 0) && (pMVar31->SetParamPenalty != NULL))
                {
                    uVar30 = (*pMVar31->SetParamPenalty)(pstChnRes->hInst,&pMVar29->stPenalty);
                    pMVar29 = pstChnRes->pstDebugProcSet;
                    pMVar29->stPenalty.u64ChangeMask = 0;
                }
                MVar1 = pstChnRes->pstDebugProcSet->s8DefloatLevel;
                if ((MVar1 != 0xff) && (pMVar31->SetParamDefloat != NULL))
                {
                    uVar30 = (*pMVar31->SetParamDefloat)(pstChnRes->hInst,MVar1);
                    pstChnRes->pstDebugProcSet->s8DefloatLevel = -1;
                }
                pMVar29 = pstChnRes->pstDebugProcSet;
                if ((pMVar29->stProcDebugParams.s64ChangeMask != 0) && (pMVar31->SetProcRcParams != NULL))
                {
                    uVar30 = (*pMVar31->SetProcRcParams)(pstChnRes->hInst,&pMVar29->stProcDebugParams);
                    pMVar29 = pstChnRes->pstDebugProcSet;
                    pMVar29->stProcDebugParams.s64ChangeMask = 0;
                }
            }
        }
        if ((int)(pstChnRes->u32SetParam << 0x12) < 0)
        {
            uVar30 = _MI_VENC_CORE_SetRcParam(pstChnRes);
            pstChnRes->u32SetParam = pstChnRes->u32SetParam & 0xffffdfff;
        }
        if ((int)(pstChnRes->u32SetParam << 0x11) < 0)
        {
            uVar30 = _MI_VENC_CORE_SetJpegParam(pstChnRes);
            pstChnRes->u32SetParam = pstChnRes->u32SetParam & 0xffffbfff;
        }
        if ((int)(pstChnRes->u32SetParam << 0xf) < 0)
        {
            if (pMVar31->SetTrans != NULL)
            {
                MVar16 = pstChnRes->stH264Trans.s32ChromaQpIndexOffset;
                uVar30 = (*pMVar31->SetTrans)(pstChnRes->hInst,MVar16,MVar16);
            }
            pstChnRes->u32SetParam = pstChnRes->u32SetParam & 0xfffeffff;
        }
        if ((int)(pstChnRes->u32SetParam << 0xe) < 0)
        {
            if (pMVar31->SetTrans != NULL)
            {
                MVar16 = pstChnRes->stH264Trans.s32ChromaQpIndexOffset;
                uVar30 = (*pMVar31->SetTrans)(pstChnRes->hInst,MVar16,MVar16);
            }
            pstChnRes->u32SetParam = pstChnRes->u32SetParam & 0xfffdffff;
        }
        if ((int)(pstChnRes->u32SetParam << 0x14) < 0)
        {
            if ((pMVar31->SetDblk != NULL) && ((MVar22 = pstChnRes->stChnAttr.stVeAttr.eType, MVar22 == E_MI_VENC_MODTYPE_H264E || (MVar22 == E_MI_VENC_MODTYPE_H265E))))
                uVar30 = (*pMVar31->SetDblk)(pstChnRes->hInst,&pstChnRes->stH264Dblk);
            pstChnRes->u32SetParam = pstChnRes->u32SetParam & 0xfffff7ff;
        }
        if ((int)(pstChnRes->u32SetParam << 0xc) < 0)
        {
            if (pMVar31->SetParamDeflicker != NULL)
                uVar30 = (*pMVar31->SetParamDeflicker)(pstChnRes->hInst,&pstChnRes->stVencDeflicker);
            pstChnRes->u32SetParam = pstChnRes->u32SetParam & 0xfff7ffff;
        }
        if ((int)(pstChnRes->u32SetParam << 0xb) < 0)
        {
            if (pMVar31->SetUserData != NULL)
                uVar30 = (*pMVar31->SetUserData)(pstChnRes->hInst,&pstChnRes->stUserData);
            pstChnRes->u32SetParam = pstChnRes->u32SetParam & 0xffefffff;
        }
        if ((int)(pstChnRes->u32SetParam << 0x19) < 0)
        {
            if (pMVar31->SetVui != NULL)
            {
                MVar22 = pstChnRes->stChnAttr.stVeAttr.eType;
                if ((MVar22 == E_MI_VENC_MODTYPE_H264E) || (MVar22 == E_MI_VENC_MODTYPE_H265E))
                    uVar30 = (*pMVar31->SetVui)(pstChnRes->hInst,&pstChnRes->stH264Vui);
                if (uVar30 != 0)
                    DBG_ERR(3608, "dev%u chn%u SetVui err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, uVar30);
            }
            pstChnRes->u32SetParam = pstChnRes->u32SetParam & 0xffffffbf;
        }
        if ((int)(pstChnRes->u32SetParam << 10) < 0)
        {
            if (pMVar31->SetInputCompressMode != NULL)
            {
                uVar30 = (*pMVar31->SetInputCompressMode)(pstChnRes->hInst,pstChnRes->eInputCompressMode);
                uVar33 = (u32)pMVar32->u64VencIfcRingChnBitmap;
                uVar18 = *(u32 *)((int)&pMVar32->u64VencIfcRingChnBitmap + 4);
                if (((pstChnRes->eInputCompressMode == E_MI_SYS_COMPRESS_MODE_IFC) && (pstChnRes->eBindType == E_MI_SYS_BIND_TYPE_HW_RING)) && (pstChnRes->pstPrevChnRes == NULL))
                {
                    uVar23 = 1 << (pstChnRes->u32ChnId & 0xff);
                    uVar33 = uVar33 | uVar23;
                    uVar18 = uVar18 | (int)uVar23 >> 0x1f;
                }
                else
                {
                    uVar23 = ~(1 << (pstChnRes->u32ChnId & 0xff));
                    uVar33 = uVar33 & uVar23;
                    uVar18 = uVar18 & (int)uVar23 >> 0x1f;
                }
                *(u32 *)&pMVar32->u64VencIfcRingChnBitmap = uVar33;
                *(u32 *)((int)&pMVar32->u64VencIfcRingChnBitmap + 4) = uVar18;
            }
            pstChnRes->u32SetParam = pstChnRes->u32SetParam & 0xffdfffff;
        }
        if ((((int)(pstChnRes->u32SetParam << 0x1f) < 0) && (pstChnRes->bStart != 0)) && (pstChnRes->bStreamOn == 0))
        {
            if (pMVar31->StreamOn != NULL)
                uVar30 = (*pMVar31->StreamOn)(pstChnRes->hInst,&pstChnRes->stVencInternalBuf);
            if (uVar30 != 0)
            {
                MVar19 = pstChnRes->pstDevRes->u32DevId;
                DBG_ERR(3640, "dev%u chn%u STREAM_ON err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, uVar30);
                goto LAB_p1;
            }
            pstChnRes->bStreamOn = 1;
            pstChnRes->u32SetParam = pstChnRes->u32SetParam & 0xfffffffe;
            uVar30 = 0;
        }
        if (pstChnRes->stUserDynamicParam.bSetRes == 0)
        {
            pstChnRes->u8ParamKeepCnt = 0;
        }
        else
        {
            bVar24 = pstChnRes->u8ParamKeepCnt + 1;
            pstChnRes->u8ParamKeepCnt = bVar24;
            if (8 < bVar24)
            {
                DBG_WRN(3656, "dev%u chn%u resolution 0x%x keep more than %d frames\n", pMVar32->u32DevId, VeChn, pstChnRes->u32SetParam, 8);
                MVar19 = pstChnRes->stCtx.u32YuvContentW;
                pstChnRes->stUserDynamicParam.bSetRes = 0;
                pstChnRes->stUserDynamicParam.u32SourceW = MVar19;
                pstChnRes->stUserDynamicParam.u32SourceH = pstChnRes->stCtx.u32YuvContentH;
                uVar2 = *(u32 *)((u8 *)&(pstChnRes->stCrop) + 0x1);
                MVar19 = pstChnRes->stCrop.stRect.u32Left;
                MVar21 = pstChnRes->stCrop.stRect.u32Top;
                MVar25 = pstChnRes->stCrop.stRect.u32Width;
                pstChnRes->stUserDynamicParam.stUserCrop.bEnable = pstChnRes->stCrop.bEnable;
                *(u32 *)((u8 *)&pstChnRes->stUserDynamicParam.stUserCrop + 0x1) = uVar2;
                pstChnRes->stUserDynamicParam.stUserCrop.stRect.u32Left = MVar19;
                pstChnRes->stUserDynamicParam.stUserCrop.stRect.u32Top = MVar21;
                pstChnRes->stUserDynamicParam.stUserCrop.stRect.u32Width = MVar25;
                pstChnRes->stUserDynamicParam.stUserCrop.stRect.u32Height = pstChnRes->stCrop.stRect.u32Height;
                uVar2 = *(u32 *)((u8 *)&(pstChnRes->stSplit) + 0x1);
                MVar19 = pstChnRes->stSplit.u32SliceRowCount;
                MVar13 = pstChnRes->stSplit.bSliceIrqEnable;
                MVar3 = pstChnRes->stSplit.u8SliceNum;
                uVar4 = *(u16 *)((u8 *)&(pstChnRes->stSplit) + 0xa);
                MVar26 = pstChnRes->stSplit.eSliceMode;
                pstChnRes->stUserDynamicParam.stUserSplit.bSplitEnable = pstChnRes->stSplit.bSplitEnable ;
                *(u32 *)((u8 *)&pstChnRes->stUserDynamicParam.stUserSplit + 0x1) = uVar2;
                pstChnRes->stUserDynamicParam.stUserSplit.u32SliceRowCount = MVar19;
                pstChnRes->stUserDynamicParam.stUserSplit.bSliceIrqEnable = MVar13;
                pstChnRes->stUserDynamicParam.stUserSplit.u8SliceNum = MVar3;
                *(u16 *)((u8 *)&pstChnRes->stUserDynamicParam.stUserSplit + 0xa) = uVar4;
                pstChnRes->stUserDynamicParam.stUserSplit.eSliceMode = MVar26;
                uVar2 = *(u32 *)((u8 *)&(pstChnRes->stCoreFrameIntraFresh) + 0x1);
                uVar20 = pstChnRes->stCoreFrameIntraFresh.u8IntraRefreshLineNum;
                uVar5 = pstChnRes->stCoreFrameIntraFresh.u8IntraRefreshFrameEn;
                uVar6 = pstChnRes->stCoreFrameIntraFresh.u8IntraRefreshFrameSliceNum;
                uVar7 = pstChnRes->stCoreFrameIntraFresh.u8IntraRefreshMb;
                uVar8 = pstChnRes->stCoreFrameIntraFresh.u8IntraRefreshPictureYPosEnd;
                uVar9 = pstChnRes->stCoreFrameIntraFresh.u8IntraRefreshYPosMin;
                uVar10 = pstChnRes->stCoreFrameIntraFresh.u8IntraRefreshYPosMax;
                uVar11 = pstChnRes->stCoreFrameIntraFresh.u8IntraRefreshPosFactor;
                uVar12 = *((u8 *)&(pstChnRes->stCoreFrameIntraFresh) + 0xf);
                pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshSeqEn = pstChnRes->stCoreFrameIntraFresh.u8IntraRefreshSeqEn;
                *(u32 *)((u8 *)&pstChnRes->stUserDynamicParam.stUserFrameIntraFresh + 0x1) = uVar2;
                pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshLineNum = uVar20;
                pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshFrameEn = uVar5;
                pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshFrameSliceNum = uVar6;
                pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshMb = uVar7;
                pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshPictureYPosEnd = uVar8;
                pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshYPosMin = uVar9;
                pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshYPosMax = uVar10;
                pstChnRes->stUserDynamicParam.stUserFrameIntraFresh.u8IntraRefreshPosFactor = uVar11;
                *((u8 *)&pstChnRes->stUserDynamicParam.stUserFrameIntraFresh + 0xf) = uVar12;
                memcpy(&pstChnRes->stUserDynamicParam.stUserRoi,&pstChnRes->stRoiAresCfg,0x1cc);
                pstChnRes->u8ParamKeepCnt = 0;
            }
        }
        if (uVar30 != 0)
            DBG_ERR(3675, "dev%u chn%u SetParam err:0x%x\n", pMVar32->u32DevId, VeChn, uVar30);
    }
    return uVar30;
}

void MI_VENC_CORE_StreamOnAllChannel(MI_VENC_DEV VeDev)
{
    MI_VENC_CORE_DevRes_t *pMVar1;
    MI_VENC_CORE_ChnRes_t *pstChnRes;
    MS_S32 (*p_Var3)(void *, MI_VENC_IMPL_InternalBuf_t *);
    u32 v4;
    int VeChn;
    MI_U32 u32Index;
    MI_VENC_DRVCFG_HalDevCb_t *pMVar4;

    pMVar1 = MI_VENC_CORE_GetDevResHandle(VeDev);
    pMVar4 = pMVar1->pstHalDevCb;
    if (pMVar4 == NULL)
    {
        DBG_ERR(3695, "dev%d pstHalDevCb null ptr\n", VeDev);
    }
    else
    {
        v4 = 0;
        VeChn = 0;
        do
        {
            pstChnRes = MI_VENC_CORE_GetChnResHandle(pMVar1->u32DevId,VeChn);
            if (((pstChnRes != NULL) && (pstChnRes->bCreate != 0)) && (pstChnRes->pstDevRes == pMVar1))
            {
                CamOsTsemDown(&pstChnRes->semLock);
                if (pstChnRes->bStart != 0)
                {
                    p_Var3 = pMVar4->StreamOn;
                    if (p_Var3 != NULL)
                        v4 = (*p_Var3)(pstChnRes->hInst,&pstChnRes->stVencInternalBuf);
                    if (v4 == 0)
                    {
                        pstChnRes->bStreamOn = 1;
                        u32Index = 0;
                        do
                        {
                            v4 = MI_VENC_CORE_SetRoiCfg(pstChnRes,u32Index);
                            if (v4 != 0)
                                DBG_ERR(3729, "dev%u chn%u SetRoiCfg err:0x%x\n", pMVar1->u32DevId, pstChnRes->u32ChnId, v4);
                            u32Index = u32Index + 1;
                        } while (u32Index != 0x10);
                    }
                    else
                        DBG_ERR(3717, "dev%u chn%u temp STREAM on err:0x%x\n", pMVar1->u32DevId, pstChnRes->u32ChnId, v4);
                }
                CamOsTsemUp(&pstChnRes->semLock);
            }
            VeChn = VeChn + 1;
        } while (VeChn != 0x40);
    }
}

void MI_VENC_CORE_DisableChannel(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_U16 MVar1;
    MI_BOOL MVar2;
    MI_VENC_CORE_ChnRes_t *pMVar3;
    MI_S32 MVar4;

    pMVar3 = MI_VENC_CORE_GetChnResHandle(VeDev,VeChn);
    MVar1 = (MI_U16)VeChn;
    MVar4 = g_mi_sys_internal_apis.mi_sys_DisableChannel(pMVar3->pstDevRes->hMiDev,MVar1);
    if (MVar4 != 0)
        DBG_WRN(3748, "Unable disable dev%u chn%u err:0x%x\n", VeDev, VeChn, MVar4);
    MVar4 = g_mi_sys_internal_apis.mi_sys_DisableInputPort (pMVar3->pstDevRes->hMiDev,MVar1,0,0,0x5dc);
    if (MVar4 != 0)
        DBG_WRN(3754, "Unable disable dev%u chn%u input port err:0x%x\n", VeDev, VeChn, MVar4);
    MVar2 = MI_VENC_CORE_IsH26xDevice(VeDev);
    if (MVar2 != 0)
    {
        MVar4 = g_mi_sys_internal_apis.mi_sys_DisableOutputPort (pMVar3->pstDevRes->hMiDev,MVar1,0,0,-1);
        if (MVar4 != 0)
            DBG_WRN(3763, "Unable disable dev%u chn%u output port err:0x%x\n", VeDev, VeChn, MVar4);
        MVar4 = g_mi_sys_internal_apis.mi_sys_DisableOutputPort (pMVar3->pstDevRes->hMiDev,MVar1,0,1,-1);
        if (MVar4 != 0)
            DBG_WRN(3770, "Unable disable dev%u chn%u output port err:0x%x\n", VeDev, VeChn, MVar4);
    }
}

void MI_VENC_CORE_EnableChannel(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                 s32Ret;
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);

    s32Ret = g_mi_sys_internal_apis.mi_sys_EnableInputPort(pstChnRes->pstDevRes->hMiDev, VeChn, 0, 0);
    if (s32Ret)
    {
        DBG_WRN(0xec9, "dev%u chn%u unable enable input port err:0x%x\n", VeDev, VeChn, s32Ret);
        return;
    }
    if (MI_VENC_CORE_IsH26xDevice(VeDev))
    {
        s32Ret = g_mi_sys_internal_apis.mi_sys_EnableOutputPort(pstChnRes->pstDevRes->hMiDev, VeChn, 0, 0);
        if (s32Ret)
        {
            DBG_WRN(0xed2, "dev%u chn%u unable enable output port err:0x%x", VeDev, VeChn, s32Ret);
            return;
        }
        s32Ret = g_mi_sys_internal_apis.mi_sys_EnableOutputPort(pstChnRes->pstDevRes->hMiDev, VeChn, 0, 1);
        if (s32Ret)
        {
            DBG_WRN(0xed9, "dev%u chn%u unable enable output port err:0x%x", VeDev, VeChn, s32Ret);
            return;
        }
    }
    s32Ret = g_mi_sys_internal_apis.mi_sys_EnableChannel(pstChnRes->pstDevRes->hMiDev, VeChn);
    if (s32Ret)
    {
        DBG_WRN(0xee1, "dev%u chn%u unable enable output err:0x%x", VeDev, VeChn, s32Ret);
    }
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
        DBG_ERR(3826, "%s null ptr\n", "pstHalDevCb");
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
        DBG_ERR(3840, "dev%u chn%u not support eType:%u\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, pstChnRes->stChnAttr.stVeAttr.eType);
        return MI_ERR_VENC_NOT_SUPPORT;
    }
    if (pstChnRes->stCtx.bByFrame == TRUE)
    {
        DBG_ERR(3847, "dev%u chn%u bByFrame is true!!!\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId);
        return MI_ERR_VENC_NOT_PERM;
    }
    stSplit.bSplitEnable    = TRUE;
    stSplit.bSliceIrqEnable = TRUE;
    if (pstHalDevCb->SetSplitCtl)
    {
        s32Ret = pstHalDevCb->SetSplitCtl(pstChnRes->hInst, &stSplit);
        if (s32Ret)
        {
            DBG_ERR(3859, "dev%u chn%u set param err:0x%x\n", pstChnRes->pstDevRes->u32DevId, pstChnRes->u32ChnId, s32Ret);
            return MI_ERR_VENC_UNDEFINED;
        }
    }
    pstChnRes->stUserDynamicParam.stUserSplit = stSplit;
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_UpdateUserAttr(MI_VENC_ChnAttr_t *pstChnAttr, MI_VENC_UserRcChnAttr_t *pstUserAttr)
{
    if (pstChnAttr->stVeAttr.eType - E_MI_VENC_MODTYPE_H264E < 2)
    {
        pstUserAttr->u32Gop = pstChnAttr->stRcAttr.stAttrH264Cbr.u32Gop;
        pstUserAttr->u32PicWidth = pstChnAttr->stVeAttr.stAttrH264e.u32PicWidth;
        pstUserAttr->u32PicHeight = pstChnAttr->stVeAttr.stAttrH264e.u32PicHeight;
        pstUserAttr->u32SrcFrmRateNum = pstChnAttr->stRcAttr.stAttrH264Cbr.u32SrcFrmRateNum;
        pstUserAttr->u32SrcFrmRateDen = pstChnAttr->stRcAttr.stAttrH264Cbr.u32SrcFrmRateDen;
        pstUserAttr->u32Bitrate = pstChnAttr->stRcAttr.stAttrH264Cbr.u32BitRate;
        pstUserAttr->u32MaxQp = pstChnAttr->stRcAttr.stAttrH264Cbr.u32FluctuateLevel;
        pstUserAttr->u32MinQp = pstChnAttr->stRcAttr.stAttrH264Vbr.u32MinQp;
        pstUserAttr->eUbrMode = pstChnAttr->stRcAttr.stAttrH264Ubr.eUbrMode;
        return 0;
    }
    return MI_ERR_VENC_ILLEGAL_PARAM;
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
        DBG_ERR(3913, "%s null ptr\n", "pstChnRes");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!pstEncBufs)
    {
        DBG_ERR(3914, "%s null ptr\n", "pstEncBufs");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstHalDevCb = pstChnRes->pstDevRes->pstHalDevCb;
    if (!pstHalDevCb)
    {
        DBG_ERR(3916, "%s null ptr\n", "pstHalDevCb");
        return MI_ERR_VENC_NULL_PTR;
    }
    if (!g_stVencUserCb.OnVencUserRcCalc)
    {
        DBG_ERR(3920, "dev%u chn%u Ubr CallBack is null", VeDev, VeChn);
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
        DBG_ERR(3945, "dev%u chn%u ubr callback return failed, %d\n", VeDev, VeChn, s32Ret);
        return MI_ERR_VENC_UNDEFINED;
    }
    if (stUserEncParam.u8FrameQp > pstChnRes->stUserChnAttr.u32MaxQp || stUserEncParam.u8FrameQp < pstChnRes->stUserChnAttr.u32MinQp)
    {
        DBG_ERR(3952, "dev%u chn%u ubr return Qp[%u] out of range[%u~%u]\n", VeDev, VeChn, stUserEncParam.u8FrameQp,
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
    MI_VENC_INFO(3968,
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

    if (!g_stVencUserCb.OnVencUserRcInit || !g_stVencUserCb.OnVencUserRcDeinit || !g_stVencUserCb.OnVencUserRcCalc || !g_stVencUserCb.OnVencUserRcAttrChange)
    {
        DBG_ERR(3986, "dev%u chn%u Ubr CallBack is null", VeDev, VeChn);
        return MI_ERR_VENC_NOT_SUPPORT;
    }
    if (pstChnRes->u32UbrFlag & 0x4)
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
    MI_VENC_CORE_ChnRes_t *pMVar1;
    MI_S32 MVar2;
    MI_SYS_ChnPort_t stUserPort;
    MI_SYS_ChnPortFrcAttr_t stFrcAttr;

    pMVar1 = MI_VENC_CORE_GetChnResHandle(VeDev,VeChn);
    CamOsMemset(&stUserPort,0,0x10);
    stUserPort.eModId = E_MI_MODULE_ID_VENC;
    stUserPort.u32DevId = pMVar1->pstDevRes->u32DevId;
    stUserPort.u32PortId = 1;
    stUserPort.u32ChnId = pMVar1->u32ChnId;
    CamOsMemset(&stFrcAttr,0,0x10);
    stFrcAttr.u32DstFrameRate = (u32UserFrcNum & 0xffff) | u32UserFrcDen << 0x10;
    stFrcAttr.eType = E_MI_SYS_FRC_TYPE_PIPELINE;
    stFrcAttr.eStrategy = E_MI_SYS_FRC_STRATEGY_BY_PERIOD;
    stFrcAttr.u32SrcFrameRate = ((u32UserFrcNum - 1) & 0xffff) | u32UserFrcDen << 0x10;
    MVar2 = g_mi_sys_internal_apis.mi_sys_SetChnOutputPortUserFrc(&stUserPort,&stFrcAttr);
    if (MVar2 == 0)
    {
        MVar2 = g_mi_sys_internal_apis.mi_sys_SetChnOutputPortDepth(&stUserPort,2,4);
        if (MVar2 == 0)
            return 0;
        DBG_ERR(4044, "dev%u chn%u SetPortDepth err:0x%x\n", pMVar1->pstDevRes->u32DevId, pMVar1->u32ChnId, MVar2);
    }
    else
        DBG_ERR(4037, "dev%u chn%u SetUserFrc err:0x%x\n", pMVar1->pstDevRes->u32DevId, pMVar1->u32ChnId, MVar2);
    return 0x1f;
}

MI_S32 MI_VENC_CORE_TransSysInputTaskToCommonBufferInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                        MI_VENC_CORE_CommonBufInfo_t *pstInputBufInfo)
{
    MI_VENC_CORE_DevRes_t *pstDevRes;
    MI_VENC_CORE_ChnRes_t *pstChnRes = MI_VENC_CORE_GetChnResHandle(VeDev, VeChn);
    MI_SYS_BufInfo_t *     pstInBuf  = pstInputTask->pastInputPortBufInfo[0];

    if (!pstInBuf)
    {
        DBG_ERR(4062, "%s null ptr\n", "pstInBuf");
        return MI_ERR_VENC_NULL_PTR;
    }
    pstDevRes = pstChnRes->pstDevRes;
    if (pstInBuf->eBufType != E_MI_SYS_BUFDATA_FRAME)
    {
        DBG_ERR(4166, "dev%u chn%u unsupport buf type:%d\n", pstDevRes->u32DevId, pstChnRes->u32ChnId, pstInBuf->eBufType);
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
    MI_VENC_INFO(4096,
             "ms[%lld] dev%u chn%u eBufType:%u ePixelFormat:%u eCompressMode:%u ePhylayoutType:%u u16Width:%u u16Height:%u\n",
             MI_VENC_BOOT_TIME_MS(), pstDevRes->u32DevId, pstChnRes->u32ChnId, pstInputBufInfo->eBufType, pstInputBufInfo->ePixelFormat,
             pstInputBufInfo->eCompressMode, pstInputBufInfo->ePhylayoutType, pstInputBufInfo->u16Width, pstInputBufInfo->u16Height);
    MI_VENC_INFO(4101,
             "ms[%lld] pVirAddr(0x%px 0x%px 0x%px) phyAddr(0x%llx 0x%llx 0x%llx) Stride(%u %u %u) BufSize:0x%x YBufSize:0x%x\n",
             MI_VENC_BOOT_TIME_MS(), pstInputBufInfo->pVirAddr[0], pstInputBufInfo->pVirAddr[1], pstInputBufInfo->pVirAddr[2],
             pstInputBufInfo->phyAddr[0], pstInputBufInfo->phyAddr[1], pstInputBufInfo->phyAddr[2], pstInputBufInfo->u32Stride[0],
             pstInputBufInfo->u32Stride[1], pstInputBufInfo->u32Stride[2], pstInputBufInfo->u32BufSize, pstInputBufInfo->u32YBufSize);
    MI_VENC_INFO(4108, "ms[%lld] RingBufRealTotalHeight:%u ContentCropWindow(%u %u %u %u)\n", MI_VENC_BOOT_TIME_MS(),
             pstInputBufInfo->u16RingBufRealTotalHeight, pstInputBufInfo->stContentCropWindow.u16X,
             pstInputBufInfo->stContentCropWindow.u16Y, pstInputBufInfo->stContentCropWindow.u16Width,
             pstInputBufInfo->stContentCropWindow.u16Height);
    pstInputBufInfo->bDrop             = pstInBuf->bDrop;
    pstInputBufInfo->bEndOfStream      = pstInBuf->bEndOfStream;
    pstInputBufInfo->u64Pts            = pstInBuf->u64Pts;
    pstInputBufInfo->u32SequenceNumber = pstInBuf->u32SequenceNumber;
    pstInputBufInfo->eRam              = pstInputTask->eRam;
    pstInputBufInfo->u32RamSize        = pstInputTask->u32RamSize;
    MI_VENC_INFO(4175, "ms[%lld] dev%u chn%u bDrop:%u bEndOfStream:%u u64Pts:%llu u32SequenceNumber:%u\n", MI_VENC_BOOT_TIME_MS(),
             pstDevRes->u32DevId, pstChnRes->u32ChnId, pstInputBufInfo->bDrop, pstInputBufInfo->bEndOfStream, pstInputBufInfo->u64Pts,
             pstInputBufInfo->u32SequenceNumber);
    return MI_SUCCESS;
}

MI_S32 MI_VENC_CORE_PreResetCodec(MI_VENC_DEV VeDev)
{
    MI_VENC_CORE_DevRes_t *pMVar1;
    MS_S32 (*p_Var3)(void *, MI_VENC_IMPL_PreResetResult_e *);
    MS_S32 MVar4;
    MI_VENC_IMPL_PreResetResult_e ePreResetResult;

    ePreResetResult = E_MI_VENC_IMPL_PRE_RESET_FAIL;
    pMVar1 = MI_VENC_CORE_GetDevResHandle(VeDev);
    if (pMVar1->pstHalDevCb == NULL)
    {
        MVar4 = MI_ERR_VENC_NULL_PTR;
        DBG_ERR(4191, "%s null ptr\n", "pstHalDevCb");
    }
    else
    {
        p_Var3 = pMVar1->pstHalDevCb->DevPreReset;
        if ((p_Var3 == NULL) || (MVar4 = (*p_Var3)(pMVar1->hHalDev,&ePreResetResult), MVar4 == 0))
        {
            MVar4 = 0;
            if (ePreResetResult == E_MI_VENC_IMPL_PRE_RESET_WAIT_CB)
                pMVar1->bWaitVCodecPreReset = 1;
            DBG_WRN(4207, "bWaitVCodecPreReset:%u ePreResetResult:%u\n", (u32)pMVar1->bWaitVCodecPreReset, ePreResetResult);
            pMVar1->bDevHangHandshakeWithVdec = 0;
        }
        else
            DBG_ERR(4199, "unable to pre reset\n");
    }
    return MVar4;
}

void MI_VENC_CORE_StreamOffAllChannel(MI_VENC_DEV VeDev)
{
    MI_VENC_CORE_DevRes_t *pMVar1;
    MI_VENC_CORE_ChnRes_t *pMVar3;
    MS_S32 (*p_Var4)(void *);
    u32 v4;
    int VeChn;
    MI_VENC_DRVCFG_HalDevCb_t *pMVar5;

    pMVar1 = MI_VENC_CORE_GetDevResHandle(VeDev);
    pMVar5 = pMVar1->pstHalDevCb;
    if (pMVar5 == NULL)
    {
        DBG_ERR(4225, "dev%d pstHalDevCb null ptr\n", VeDev);
    }
    else
    {
        v4 = 0;
        VeChn = 0;
        do
        {
            pMVar3 = MI_VENC_CORE_GetChnResHandle(pMVar1->u32DevId,VeChn);
            if (((pMVar3 != NULL) && (pMVar3->bCreate != 0)) && (pMVar3->pstDevRes == pMVar1))
            {
                CamOsTsemDown(&pMVar3->semLock);
                if (pMVar3->bStart != 0)
                {
                    p_Var4 = pMVar5->StreamOff;
                    if (p_Var4 != NULL)
                        v4 = (*p_Var4)(pMVar3->hInst);
                    if (v4 == 0)
                    {
                        pMVar3->bStreamOn = 0;
                    }
                    else
                        DBG_ERR(4247, "dev%u chn%u temp STREAM off err:0x%x\n", pMVar1->u32DevId, pMVar3->u32ChnId, v4);
                }
                CamOsTsemUp(&pMVar3->semLock);
            }
            VeChn = VeChn + 1;
        } while (VeChn != 0x40);
    }
}

void MI_VENC_CORE_InitModRes(void)
{
    CamOsMemset(&g_stModRes, 0, sizeof(g_stModRes));
    CamOsTsemInit(&g_stModRes.semLock, 1);
}

static MI_S32 _MI_VENC_CORE_StopMiDevice(MI_U32 u32DevId)
{
    MI_BOOL bVar1;
    MI_VENC_CORE_DevRes_t *pMVar2;
    MI_S32 MVar4;
    u32 v3;
    MI_VENC_CORE_ChnRes_t *pMVar5;
    u32 uVar6;
    MI_VENC_CORE_ChnRes_t **local_34;
    int local_30;

    pMVar2 = MI_VENC_CORE_GetDevResHandle(u32DevId);
    if (pMVar2 == NULL)
    {
        MVar4 = MI_ERR_VENC_UNEXIST;
        DBG_ERR(4277, "dev%u is not created.\n", u32DevId);
    }
    else
    {
        MVar4 = 0;
        if (pMVar2->bStart == 0)
        {
        LAB_60009090:
            pMVar2->bStart = 0;
        }
        else
        {
            MVar4 = 0;
            local_30 = 5;
            while (local_30 = local_30 + -1, local_30 != 0)
            {
                bVar1 = 1;
                local_34 = pMVar2->pastChnRes;
                for (uVar6 = 0; uVar6 < pMVar2->u32MaxChnNum; uVar6 = uVar6 + 1)
                {
                    pMVar5 = *local_34;
                    if (pMVar5 != NULL)
                    {
                        v3 = pMVar5->u32ChnId;
                        MI_VENC_INFO(4301, "ms[%lld] dev%u pstChnRes:0x%px i:%u chn:%u\n", mi_sys_get_boot_time_in_ns() / 1000000, u32DevId, pMVar5, uVar6, pMVar5->u32ChnId);
                        if (pMVar5->bStart != 0)
                        {
                            DBG_WRN(4305, "dev%u chn%u is still running!\n", u32DevId, v3);
                            MVar4 = MI_VENC_IMPL_StopRecvPic(u32DevId,v3);
                            if (MVar4 != 0)
                            {
                                DBG_ERR(4309, "Unable to stop dev%u chn%u\n", u32DevId, v3);
                                bVar1 = 0;
                            }
                        }
                        if (pMVar5->bCreate != 0)
                        {
                            DBG_WRN(4316, "dev%u chn%u is still created!\n", u32DevId, v3);
                            MVar4 = MI_VENC_IMPL_DestroyChn(u32DevId,v3);
                            if (MVar4 != 0)
                            {
                                DBG_ERR(4320, "Unable to destroy dev%u chu%u\n", u32DevId, v3);
                                bVar1 = 0;
                            }
                        }
                    }
                    local_34 = local_34 + 1;
                }
                if (bVar1)
                    goto LAB_60009090;
                DBG_ERR(4332, "Sleep 1000\n");
                CamOsMsSleepInterruptible(1000);
            }
            MVar4 = MI_ERR_VENC_BUSY;
            DBG_WRN(4338, "dev%d is busy\n", u32DevId);
        }
    }
    return MVar4;
}

static MI_S32 _MI_VENC_CORE_DestroyMhalDevice(MI_U32 u32DevId, MI_VENC_IMPL_Dev_e eDevType)
{
    MI_S32                 s32Ret    = MI_SUCCESS;
    MI_VENC_CORE_DevRes_t *pstDevRes = MI_VENC_CORE_GetDevResHandle(u32DevId);

    if (!pstDevRes)
    {
        DBG_ERR(0x1108, "dev%u dev_type%u is not created.\n", u32DevId, eDevType);
        return MI_ERR_VENC_UNEXIST;
    }
    if (pstDevRes->hHalDev)
    {
        s32Ret = pstDevRes->pstHalDevCb->DestroyDevice(pstDevRes->hHalDev);
        if (s32Ret)
        {
            DBG_ERR(0x1113, "Unable to destroy dev%u dev_type%u, s32Ret:0x%x\n", u32DevId, eDevType, s32Ret);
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

    CamOsTsemDeinit(&pstDevRes->pastChnRes[VeChn]->semLock);
    CamOsTsemDeinit(&pstDevRes->pastChnRes[VeChn]->stPollSemlock);
}

MI_S32 MI_VENC_CORE_FreeChnResHandle(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn)
{
    MI_S32                 s32Ret = MI_SUCCESS;
    MI_VENC_CORE_DevRes_t *pstDevRes;

    if ((MI_U32)VeChn >= MI_VENC_MAX_CHN_NUM)
    {
        DBG_ERR(4402, "Invalid channel id:%d\n", VeChn);
        CamOsCallStack();
        return MI_ERR_VENC_INVALID_CHNID;
    }
    pstDevRes = MI_VENC_CORE_GetDevResHandle(VeDev);
    if (!pstDevRes)
    {
        DBG_ERR(4410, "dev%u is not created.\n", VeDev);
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
    MI_VENC_CORE_DevRes_t *pMVar1;
    u32 v3;
    MI_S32 MVar2;

    pMVar1 = MI_VENC_CORE_GetDevResHandle(u32DevId);
    if (pMVar1 == NULL)
    {
        MVar2 = 0;
    }
    else
    {
        MVar2 = 0;
        if (pMVar1->bInit != 0)
        {
            CamOsTsemDeinit(&pMVar1->semLock);
            CamOsConditionDeinit(&pMVar1->MiTimeoutWaitqueue);
            v3 = g_mi_sys_internal_apis.mi_sys_UnRegisterDev(pMVar1->hMiDev);
            if (v3 == 0)
            {
                pMVar1->pstHalDevCb = NULL;
                pMVar1->bInit = 0;
                MI_VENC_CORE_FreeDevResHandle(u32DevId);
                MI_VENC_DEBUG_FreeDevDbgFsInfoHandle(u32DevId);
                MI_VENC_DEBUG_DeInitProcfsParam();
                MVar2 = 0;
            }
            else
            {
                MVar2 = MI_ERR_VENC_INVALID_DEVID;
                DBG_ERR(4447, "dev%u mi_sys_UnRegisterDev, s32Ret:0x%x\n", u32DevId, v3);
            }
        }
    }
    return MVar2;
}

MI_S32 MI_VENC_CORE_DestroyDevice(MI_VENC_DEV VeDev)
{
    MI_VENC_CORE_DevRes_t *pMVar1;
    MI_S32 MVar2;
    MI_VENC_IMPL_Dev_e eDevType;
    const MI_VENC_CORE_DevArray_t *pMVar4;
    const MI_VENC_CORE_DevArray_t *pMVar5;
    int iVar6;

    pMVar1 = MI_VENC_CORE_GetDevResHandle(VeDev);
    pMVar4 = &g_stDevArray;
    iVar6 = 0;
    pMVar5 = &g_stDevArray;
    do
    {
        if ((pMVar5->dev[0].bEnable != 0) && (pMVar5->dev[0].u32DevId == VeDev))
        {
            CamOsPrintf("stop mi dev%u\n", VeDev);
            MVar2 = _MI_VENC_CORE_StopMiDevice(VeDev);
            if (MVar2 != 0)
            {
                DBG_ERR(4481, "Unable to stop mi dev%u\n", VeDev);
                return MVar2;
            }
            MI_VENC_RGN_CloseGwin(VeDev);
        }
        iVar6 = iVar6 + 1;
        pMVar5 = (const MI_VENC_CORE_DevArray_t *)&pMVar5->dev[0].u32DevId;
    } while (iVar6 != 10);
    iVar6 = 1;
    pMVar5 = &g_stDevArray;
    do
    {
        if ((pMVar5->dev[0].bEnable != 0) && (pMVar5->dev[0].u32DevId == VeDev))
        {
            eDevType = E_MI_VENC_IMPL_DEV_H264;
            do
            {
                if ((1 << (eDevType & 0xff) & pMVar5->dev[0].u32DevType) != 0)
                {
                    CamOsPrintf("destroy mhal dev%u dev_type%u\n", VeDev, eDevType);
                    MVar2 = _MI_VENC_CORE_DestroyMhalDevice(VeDev,eDevType);
                    if (MVar2 != 0)
                    {
                        DBG_ERR(4504, "Unable to destroy mhal dev%u dev_type%u\n", VeDev, eDevType);
                        return MI_ERR_VENC_NOT_CONFIG;
                    }
                }
                eDevType = eDevType + E_MI_VENC_IMPL_DEV_H265;
            } while (eDevType != E_MI_VENC_IMPL_DEV_MAX);
            if (pMVar1->u8UserCnt != 0)
            {
                DBG_ERR(4511, "Unable to destroy mhal dev%u dev_type%u\n", VeDev, eDevType);
                return MI_ERR_VENC_NOT_CONFIG;
            }
        }
        iVar6 = iVar6 + 1;
        pMVar5 = (const MI_VENC_CORE_DevArray_t *)&pMVar5->dev[0].u32DevId;
        if (iVar6 == 0xb)
        {
            iVar6 = 0;
            do
            {
                if ((pMVar4->dev[0].bEnable != 0) && (pMVar4->dev[0].u32DevId == VeDev))
                {
                    CamOsPrintf("destroy mi dev%u\n", VeDev);
                    MVar2 = _MI_VENC_CORE_DestroyMiDevice(VeDev);
                    if (MVar2 != 0)
                    {
                        DBG_ERR(4528, "Unable to destroy mi dev%u\n", VeDev);
                        return MI_ERR_VENC_NOT_CONFIG;
                    }
                }
                iVar6 = iVar6 + 1;
                pMVar4 = (const MI_VENC_CORE_DevArray_t *)&pMVar4->dev[0].u32DevId;
            } while (iVar6 != 10);
            return 0;
        }
    } while ( 1 );
}

MI_S32 MI_VENC_CORE_DeInitDev(MI_VENC_DEV VeDev)
{
    MI_U8 MVar1;
    MI_BOOL MVar2;
    MI_S32 MVar3;

    MVar1 = g_stModRes.u8InitDev[VeDev];
    if (MVar1 == 0)
    {
        MVar3 = MI_ERR_VENC_NOT_PERM;
    }
    else
    {
        g_stModRes.u8InitDev[VeDev] = MVar1 + 0xff;
        if (MVar1 == 1)
        {
            MVar2 = MI_VENC_CORE_IsH26xDevice(VeDev);
            if (MVar2 != 0)
                MI_VENC_RGN_DestroyMemCmdq(VeDev);
            MVar3 = MI_VENC_CORE_DestroyDevice(VeDev);
            if (MVar3 == MI_ERR_VENC_BUSY) /* nothing is destroyed yet */
                g_stModRes.u8InitDev[VeDev] = 1;
            return MVar3;
        }
        MVar3 = MI_ERR_VENC_EXIST;
    }
    return MVar3;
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
            DBG_ERR(0x11e6, "Dev%u pstDevRes is null\n", u32DevId);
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
            DBG_ERR(0x11f7, "Deinit dev%u err:0x%x\n", u32DevId, s32Ret);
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
    MI_VENC_CORE_DevRes_t *pMVar1;

    pMVar1 = MI_VENC_CORE_GetDevResHandle(VeDev);
    if (pMVar1->pastChnRes[VeChn] == NULL)
    {
        DBG_ERR(4622, "null pointer\n");
        return;
    }
    CamOsTsemInit(&pMVar1->pastChnRes[VeChn]->semLock,1);
    CamOsTsemInit(&pMVar1->pastChnRes[VeChn]->stPollSemlock,1);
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
            DBG_WRN(0x1222, "dev%u chn%u CamOsMemAlloc failed.\n", VeDev, VeChn);
            return MI_ERR_VENC_NOMEM;
        }
    }
    else
    {
        if (pstDevRes->pastChnRes[VeChn]->bCreate)
        {
            DBG_WRN(0x122a, "dev%u chn%u is already created.\n", VeDev, VeChn);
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
        DBG_ERR(0x1240, "Invalid device id:%d\n", VeDev);
        return NULL;
    }
    if (!g_stModRes.pastDevRes[VeDev])
    {
        g_stModRes.pastDevRes[VeDev] = CamOsMemAlloc(sizeof(MI_VENC_CORE_DevRes_t));
        if (!g_stModRes.pastDevRes[VeDev])
        {
            DBG_WRN(0x1249, "dev%u CamOsMemAlloc failed\n", VeDev);
            return NULL;
        }
    }
    return g_stModRes.pastDevRes[VeDev];
}

MI_S32 MI_VENC_CORE_FreeDevResHandle(MI_VENC_DEV VeDev)
{
    if ((MI_U32)VeDev >= MI_VENC_MAX_DEV_NUM)
    {
        DBG_ERR(0x1258, "Invalid device id:%d\n", VeDev);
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
        DBG_ERR(0x129f, "dev%u is not created.\n", VeDev);
        return;
    }
    if (pstDevRes->hMiDev)
    {
        g_mi_sys_internal_apis.mi_sys_PmTryWake(pstDevRes->hMiDev, 0);
    }
}

void MI_VENC_CORE_PmTrySleep(MI_VENC_DEV VeDev)
{
    MI_VENC_CORE_DevRes_t *pMVar1;

    pMVar1 = MI_VENC_CORE_GetDevResHandle(VeDev);
    if (pMVar1 == NULL)
    {
        DBG_ERR(4784, "dev%u is not created.\n", VeDev);
    }
    else if (pMVar1->hMiDev != (MI_SYS_DRV_HANDLE)0x0)
    {
        g_mi_sys_internal_apis.mi_sys_PmTrySleep(pMVar1->hMiDev,0);
        return;
    }
}

static MI_S32 _MI_VENC_CORE_CreateMiDevice(MI_U32 u32DevId)
{
    void * (*p_Var1)(mi_sys_ModuleDevInfo_t *, void *, void *, CamProcEntry_t *);
    MI_BOOL MVar2;
    MI_VENC_CORE_DevRes_t *pMVar3;
    MI_VENC_DRVCFG_HalDevCb_t *pMVar5;
    mi_sys_ModuleDevInfo_t *p0;
    void *pvVar6;
    CamProcEntry_t *pCVar7;
    MI_SYS_DRV_HANDLE pvVar8;
    u32 uVar9;
    u32 uVar10;
    int iVar11;
    MI_U32 MVar12;
    u32 v3;

    pMVar3 = MI_VENC_CORE_GetDevResHandle(u32DevId);
    if (pMVar3 == NULL)
    {
        DBG_ERR(4809, "dev%u dev_type%u is not created.\n", u32DevId);
        return MI_ERR_VENC_UNEXIST;
    }
    if (pMVar3->bInit == 0)
    {
        pMVar3->u32DevId = u32DevId;
        pMVar5 = MI_VENC_DRVCFG_GetHalDevCb(u32DevId);
        pMVar3->stDevPassRes.pstDevRes = pMVar3;
        pMVar3->stDevPassRes.stDevPassOpsInfo.OnPreProcessInputTask = MI_VENC_PASS_OnPreProcessInputTask;
        pMVar3->stDevPassRes.u8PassId = 0;
        pMVar3->stDevPassRes.stDevPassOpsInfo.EnqueueInputTask = MI_VENC_PASS_EnqueueInputTask;
        pMVar3->stDevPassRes.stDevPassOpsInfo.BarrierInputTask = MI_VENC_PASS_BarrierInputTask;
        pMVar3->stDevPassRes.stDevPassOpsInfo.CheckInputTaskStatus = MI_VENC_PASS_CheckInputTaskStatus ;
        pMVar3->stDevPassRes.stDevPassOpsInfo.DequeueInputTask = MI_VENC_PASS_DequeueInputTask;
        pMVar3->stDevPassRes.stDevPassOpsInfo.CheckOutputTaskStatus = MI_VENC_PASS_CheckOutputTaskStatus;
        pMVar3->stDevPassRes.stDevPassOpsInfo.DequeueOutputTask = MI_VENC_PASS_DequeueOutputTask;
        pMVar3->stDevPassRes.stDevPassOpsInfo.OnGetInputPortBindCapability = MI_VENC_PASS_OnGetInputPortBindCapability;
        pMVar3->pstHalDevCb = pMVar5;
        pMVar3->stDevPassRes.stDevPassOpsInfo.OnGetOutputPortBindCapability = MI_VENC_PASS_OnGetOutputPortBindCapability;
        pMVar3->stDevPassRes.stDevPassOpsInfo.NeedIndividualWorkThread = MI_VENC_PASS_NeedIndividualWorkThread;
        pMVar3->stDevPassRes.stDevPassOpsInfo.OnBindInputPort = MI_VENC_PASS_OnBindInputPort;
        pMVar3->stDevPassRes.stDevPassOpsInfo.OnBindInputPortPost = MI_VENC_PASS_OnBindInputPortPost;
        pMVar3->stDevPassRes.stDevPassOpsInfo.OnUnBindInputPort = MI_VENC_PASS_OnUnBindInputPort;
        pMVar3->stDevPassRes.stDevPassOpsInfo.OnUnBindInputPortPost = MI_VENC_PASS_OnUnBindInputPortPost;
        pMVar3->stDevPassRes.stDevPassOpsInfo.OnBindOutputPort = MI_VENC_PASS_OnBindOutputPort;
        pMVar3->stDevPassRes.stDevPassOpsInfo.OnUnBindOutputPort = MI_VENC_PASS_OnUnBindOutputPort;
        pMVar3->stDevPassRes.stDevPassOpsInfo.OnInputPortFrcChanged = MI_VENC_PASS_OnInputPortFrcChanged;
        pMVar3->stDevPassRes.stDevPassOpsInfo.RejectCmdq = MI_VENC_PASS_RejectCmdq;
        pMVar3->stDevPassRes.stDevPassOpsInfo.OnResetDevPass = MI_VENC_PASS_ResetDevPass;
        pMVar3->stDevPassRes.stDevPassOpsInfo.OnPmSuspendNotify = MI_VENC_PASS_OnPmSuspendNotify;
        pMVar3->stDevPassRes.stDevPassOpsInfo.OnPmResumeNotify = MI_VENC_PASS_OnPmResumeNotify;
        pMVar3->stDevPassRes.stDevPassOpsInfo.OnSuspend = MI_VENC_PASS_OnSuspend;
        pMVar3->stDevPassRes.stDevPassOpsInfo.OnResume = MI_VENC_PASS_OnResume;
        CamOsSnprintf((char *)pMVar3->stDevPassRes.stDevPassOpsInfo.as8DevPassName,0x1f,"VENC-DEV%d",u32DevId) ;
        *(u32 *)&pMVar3->stDevPassRes.stDevPassOpsInfo.u64PmTimeoutLatencyNS = 1000000000;
        *(u32 *)((int)&pMVar3->stDevPassRes.stDevPassOpsInfo.u64PmTimeoutLatencyNS + 4) = 0;
        MVar2 = MI_VENC_CORE_IsH26xDevice(u32DevId);
        if (MVar2 == 0)
        {
            pMVar3->stExtraCaps.bBspRingSupport = 1;
            v3 = g_stMiVencModParam.max_jpe_task;
            pMVar3->stExtraCaps.bInputRingSupport = 0;
            pMVar3->stExtraCaps.bInputRealtimeSupport = 1;
            pMVar3->stExtraCaps.u8MaxCountPerChn = 2;
            pMVar3->stExtraCaps.u8MaxCountPerDev = 2;
            pMVar3->stExtraCaps.bParallelChannelInqueue = 1;
            pMVar3->stExtraCaps.bGopSupport = 1;
            pMVar3->stDevPassRes.stDevPassOpsInfo.u16InputTaskTimeoutMS = 200;
            if (4 < v3)
            {
                DBG_WRN(4887, "dev%u module param max_xxx_task:(%d) should be [1,%d], set to 1 as default\n", u32DevId, v3, 4);
                v3 = 1;
            }
        }
        else
        {
            pMVar3->stExtraCaps.bBspRingSupport = 0;
            pMVar3->stExtraCaps.bInputRingSupport = 1;
            pMVar3->stExtraCaps.u8MaxCountPerChn = 1;
            pMVar3->stExtraCaps.u8MaxCountPerDev = 4;
            pMVar3->stExtraCaps.bParallelChannelInqueue = 1;
            pMVar3->stExtraCaps.bGopSupport = 1;
            pMVar3->stDevPassRes.stDevPassOpsInfo.u16InputTaskTimeoutMS = 1000;
            v3 = 4;
        }
        uVar10 = (u32)pMVar3->stExtraCaps.u8MaxCountPerChn;
        uVar9 = (u32)pMVar3->stExtraCaps.u8MaxCountPerDev;
        if (pMVar3->stExtraCaps.bParallelChannelInqueue != 0)
            uVar10 = uVar10 << 6;
        if (uVar9 <= uVar10)
            uVar10 = uVar9;
        if (uVar10 <= v3)
            v3 = uVar10;
        pMVar3->stDevPassRes.stDevPassOpsInfo.force_accept_multi_inputtsk_count = v3;
        if (v3 == 0)
        {
            DBG_ERR(4906, "dev%u force_accept_multi_inputtsk_count is 0, need check!!!\n", u32DevId);
            pMVar3->stDevPassRes.stDevPassOpsInfo.force_accept_multi_inputtsk_count = 1;
        }
        p0 = CamOsMemAlloc(0x3a8);
        if (p0 == NULL)
        {
            DBG_ERR(4918, "dev%u CamOsMemAlloc pstModInfo Faild\n", u32DevId);
            return MI_ERR_VENC_NOMEM;
        }
        CamOsMemset(p0,0,0x3a8);
        p0->eModuleId = E_MI_MODULE_ID_VENC;
        p0->u8DevId = (MI_U8)u32DevId;
        p0->u8DevInputPortNum = 1;
        if (MVar2 == 0)
        {
            p0->u8DevOutputPortNum = 0;
        }
        else
        {
            p0->u8DevOutputPortNum = 2;
            p0->bUseRingHeapStride = 1;
        }
        iVar11 = g_stMiVencModParam.max_chn_num;
        p0->u8DevPassNum = 1;
        if (0x3f < iVar11)
            iVar11 = 0x40;
        p0->u16DevChnNum = (MI_U16)iVar11;
        p0->u8ThreadPriority = (MI_U8)g_stMiVencModParam.thread_priority;
        *(u32 *)&p0->u64DevAddrRange = 0;
        *(u32 *)((int)&p0->u64DevAddrRange + 4) = 1;
        CamOsMemcpy(p0->astDevPassOps,&pMVar3->stDevPassRes.stDevPassOpsInfo,0xe0);
        p0->astModuleDevOps.onConfigRamBuf = _MI_VENC_CORE_OnConfigSramBuf;
        p_Var1 = g_mi_sys_internal_apis.mi_sys_RegisterDev;
        pvVar6 = MI_VENC_DEBUG_InitProcfsParam();
        pCVar7 = MI_DEVICE_GetSelfDir_venc();
        pvVar8 = (*p_Var1)(p0,pMVar3,pvVar6,pCVar7);
        pMVar3->hMiDev = pvVar8;
        CamOsMemRelease(p0);
        if (pMVar3->hMiDev == (MI_SYS_DRV_HANDLE)0x0)
        {
            DBG_ERR(4954, "dev%u fail to register device", u32DevId);
            return MI_ERR_VENC_NOT_CONFIG;
        }
        MI_VENC_DEBUG_AllocDevDbgFsInfoHandle(u32DevId);
        MVar12 = g_stMiVencModParam.max_chn_num;
        if (0x3f < g_stMiVencModParam.max_chn_num)
            MVar12 = 0x40;
        pMVar3->u32MaxChnNum = MVar12;
        pMVar3->u8MaxTaskCnt = (MI_U8)pMVar3->stDevPassRes.stDevPassOpsInfo.force_accept_multi_inputtsk_count;
        CamOsAtomicSet(&pMVar3->stAtomTaskCnt,0);
        CamOsAtomicSet(&pMVar3->stAtomNumRealtimeBind,0);
        CamOsAtomicSet(&pMVar3->stAtomRingMode,0);
        CamOsAtomicSet(&pMVar3->stAtomNumFrameBaseMode,0);
        CamOsTsemInit(&pMVar3->semLock,1);
        CamOsConditionInit(&pMVar3->MiTimeoutWaitqueue);
        CAM_OS_INIT_LIST_HEAD(&pMVar3->list_head_task_info_of_device);
        pMVar3->bInit = 1;
        pMVar3->bStart = 1;
    }
    else
    {
        MI_VENC_INFO(4815, "ms[%lld] dev%u has been inited\n", mi_sys_get_boot_time_in_ns() / 1000000, u32DevId);
    }
    return 0;
}

static MI_S32 _MI_VENC_CORE_CreateMhalDevice(MI_U32 u32DevId)
{
    MI_BOOL MVar1;
    MI_BOOL MVar2;
    MI_VENC_DRVCFG_DevConfig_t *pMVar3;
    MI_VENC_CORE_DevRes_t *pMVar4;
    void *pvVar6;
    u32 uVar7;
    MS_S32 MVar8;
    u32 uVar9;
    MS_U32 MVar10;
    MI_VENC_IMPL_Dev_e v3;
    u8 *puVar11;
    MI_VENC_CORE_DevRes_t *pMVar12;
    MI_VENC_DRVCFG_HalDevCb_t *pMVar13;
    MHAL_VENC_DEV_HANDLE hHalDev;

    v3 = E_MI_VENC_IMPL_DEV_H264;
    hHalDev = (MHAL_VENC_DEV_HANDLE)0x0;
    pMVar3 = MI_VENC_DRVCFG_GetMiDeviceConfigHandle(u32DevId);
    pMVar4 = MI_VENC_CORE_GetDevResHandle(u32DevId);
    if (pMVar4->bInit == 0)
    {
        DBG_ERR(5012, "dev%u has not been inited\n", u32DevId);
    }
    else
    {
        pvVar6 = MI_VENC_MODPARAM_GetHandle();
        pMVar13 = pMVar4->pstHalDevCb;
        MVar1 = MI_VENC_CORE_IsH26xDevice(u32DevId);
        pMVar4->stAlign.u32AlignW = 8;
        pMVar4->stAlign.u32AlignH = 2;
        pMVar4->stAlign.u32AlignCropX = 0x10;
        if (MVar1 == 0)
        {
            pMVar4->stAlign.u32AlighRingH422 = 8;
            pMVar4->stAlign.stInputFrame420.u32AlignBufW = 0x10;
            pMVar4->stAlign.stInputFrame422.u32AlignBufH = 8;
            pMVar4->stAlign.stInputRing420.u32AlignBufW = 0x10;
            pMVar4->stAlign.u32AlignCropY = 2;
            pMVar4->stAlign.u32AlighRingH420 = 0x10;
            pMVar4->stAlign.stInputFrame420.u32AlignBufH = 0x10;
            pMVar4->stAlign.stInputFrame422.u32AlignBufW = 0x10;
            pMVar4->stAlign.stInputRing420.u32AlignBufH = 0x10;
            pMVar4->stAlign.stInputRing422.u32AlignBufW = 0x10;
            pMVar4->stAlign.stInputRing422.u32AlignBufH = 8;
            pMVar4->astSpec[3].u32MinWidth = 0x10;
            pMVar4->astSpec[3].u32MinHeight = 0x10;
            pMVar4->stSramCfgInfo.bNeedSram = 0;
            pMVar4->stSramCfgInfo.bUsePreDevBuf = 1;
            pMVar4->stSramCfgInfo.bAllowPreemptionSram = 0;
            pMVar4->stSramCfgInfo.u32SramSize = 0;
            pMVar4->astSpec[3].u32MaxWidth = 0xf00;
            pMVar4->astSpec[3].u32MaxPixel = 0xe10000;
        }
        else
        {
            pMVar4->stAlign.u32AlignCropY = 0x10;
            pMVar4->stSramCfgInfo.bNeedSram = 0;
            pMVar4->stSramCfgInfo.bUsePreDevBuf = 0;
            pMVar4->stSramCfgInfo.bAllowPreemptionSram = 0;
            pMVar4->stAlign.stInputFrame420.u32AlignBufW = 0x20;
            pMVar4->stAlign.stInputFrame420.u32AlignBufH = 0x20;
            pMVar4->stAlign.stInputRing420.u32AlignBufW = 0x20;
            pMVar4->stAlign.stInputRing420.u32AlignBufH = 2;
            pMVar4->stSramCfgInfo.u32SramSize = 0;
            pMVar12 = pMVar4;
            do
            {
                if (v3 != E_MI_VENC_IMPL_DEV_JPEG)
                {
                    if (v3 == E_MI_VENC_IMPL_DEV_AV1)
                    {
                        pMVar4->astSpec[2].u32MaxWidth = 0;
                        pMVar4->astSpec[2].u32MaxPixel = 0;
                    }
                    else
                    {
                        pMVar12->astSpec[0].u32MaxWidth = 0xf00;
                        pMVar12->astSpec[0].u32MaxPixel = 0xe10000;
                    }
                    pMVar12->astSpec[0].u32MinWidth = 0x72;
                    pMVar12->astSpec[0].u32MinHeight = 0x72;
                    pMVar12->astSWSpec[0].u32MaxQp = 0x30;
                    pMVar12->astSWSpec[0].u32MinQp = 0xc;
                    uVar9 = pMVar12->astSpec[0].u32MaxWidth;
                    pMVar12->astSWSpec[0].s32RelativeQpMax = 0x1f;
                    pMVar12->astSWSpec[0].s32RelativeQpMin = -0x20;
                    if (uVar9 == 0)
                    {
                        MVar10 = 0;
                    }
                    else
                    {
                        uVar7 = ((u32)(pMVar12->astSpec[0].u32MaxPixel) / (u32)(uVar9));
                        MVar10 = pMVar4->u32DevMaxHeight;
                        if (uVar7 <= pMVar4->u32DevMaxHeight)
                            MVar10 = uVar7;
                    }
                    if (pMVar13->SetDevMaxRes != NULL)
                    {
                        uVar7 = pMVar4->u32DevMaxWidth;
                        if (uVar9 <= pMVar4->u32DevMaxWidth)
                            uVar7 = uVar9;
                        uVar9 = (*pMVar13->SetDevMaxRes)(pMVar3->u32MhalDevId,v3,uVar7,MVar10);
                        if (uVar9 != 0)
                        {
                            DBG_ERR(5080, "dev%u dev_type%u set max resolution, s32Ret:0x%x\n", u32DevId, v3, uVar9);
                            goto LAB_600097fa;
                        }
                    }
                }
                v3 = v3 + E_MI_VENC_IMPL_DEV_H265;
                pMVar12 = (MI_VENC_CORE_DevRes_t *)&pMVar12->stDevPassRes;
            } while (v3 != E_MI_VENC_IMPL_DEV_MAX);
        }
        pMVar3->pMmaHandle = pMVar4->hMiDev;
        uVar9 = (*pMVar13->SetDevMmaCb)(pMVar3->u32MhalDevId,pMVar3);
        if (uVar9 == 0)
        {
            if ((MVar1 != 0) && (pMVar13->SetDevClk != NULL))
            {
                if (*(MS_U32 *)((int)pvVar6 + 0x54) != 0)
                    (*pMVar13->SetDevClk)(pMVar3->u32MhalDevId,*(MS_U32 *)((int)pvVar6 + 0x54),0);
                if (*(MS_U32 *)((int)pvVar6 + 0x58) != 0)
                    (*pMVar13->SetDevClk)(pMVar3->u32MhalDevId,*(MS_U32 *)((int)pvVar6 + 0x58),1);
            }
            MVar2 = MI_VENC_CORE_IsJpegDevice(u32DevId);
            if (((MVar2 != 0) && (pMVar13->SetDevClk != NULL)) && (*(MS_U32 *)((int)pvVar6 + 0x5c) != 0))
                (*pMVar13->SetDevClk)(pMVar3->u32MhalDevId,*(MS_U32 *)((int)pvVar6 + 0x5c),0);
            uVar9 = (*pMVar13->CreateDevice)(pMVar3->u32MhalDevId,&hHalDev);
            if (uVar9 != 0)
            {
                puVar11 = (u8 *)MI_ERR_VENC_INVALID_DEVID;
                DBG_ERR(5147, "dev%u create device s32Ret:0x%x\n", u32DevId, uVar9);
                goto LAB_600099dc;
            }
            pMVar4->u8UserCnt = pMVar4->u8UserCnt + 1;
            pMVar4->hHalDev = hHalDev;
            MVar8 = (*pMVar13->SetDevIsrCb)(hHalDev,pMVar3->IsrCB);
            if (MVar8 == 0)
            {
                if (MVar1 != 0)
                {
                    if ((pMVar13->SetDevResetCb != NULL) && (uVar9 = (*pMVar13->SetDevResetCb)(hHalDev,pMVar3->ResetCB), uVar9 != 0))
                    {
                        DBG_ERR(5168, "dev%u set reset callback, s32Ret:0x%x\n", u32DevId, uVar9);
                        goto LAB_60009a2a;
                    }
                    pMVar4->u32MaxSramSize = 0x20000;
                }
                pMVar4->bInitMhal = 1;
                puVar11 = NULL;
                goto LAB_600099dc;
            }
            DBG_ERR(5156, "Unable to set isr callback.\n");
        LAB_60009a2a:
            if (pMVar4->hHalDev != (MHAL_VENC_DEV_HANDLE)0x0)
            {
                uVar9 = (*pMVar13->DestroyDevice)(pMVar4->hHalDev);
                if (uVar9 != 0)
                    DBG_ERR(5186, "dev%u destroy device, s32Ret:0x%x\n", u32DevId, uVar9);
                pMVar4->hHalDev = (MHAL_VENC_DEV_HANDLE)0x0;
            }
        }
        else
            DBG_ERR(5121, "dev% config memory callback, s32Ret:0x%x\n", u32DevId, uVar9);
    }
LAB_600097fa:
    puVar11 = (u8 *)MI_ERR_VENC_NOT_CONFIG;
LAB_600099dc:
    return (MI_S32)puVar11;
}

MI_S32 MI_VENC_CORE_CreateDevice(MI_VENC_DEV VeDev)
{
    MI_S32 MVar1;
    const MI_VENC_CORE_DevArray_t *pMVar3;
    int iVar4;

    pMVar3 = &g_stDevArray;
    iVar4 = 0;
    do
    {
        if ((pMVar3->dev[0].bEnable != 0) && (pMVar3->dev[0].u32DevId == VeDev))
        {
            CamOsPrintf("Create mi dev%u\n", VeDev);
            MVar1 = _MI_VENC_CORE_CreateMiDevice(VeDev);
            if (MVar1 != 0)
            {
                DBG_ERR(5213, "Unable to Create mi dev%u\n", VeDev);
                return MI_ERR_VENC_NOT_CONFIG;
            }
            MVar1 = _MI_VENC_CORE_CreateMhalDevice(VeDev);
            if (MVar1 != 0)
            {
                DBG_ERR(5221, "Unable to Create mhal dev%u\n", VeDev);
                return MI_ERR_VENC_NOT_CONFIG;
            }
        }
        iVar4 = iVar4 + 1;
        pMVar3 = (MI_VENC_CORE_DevArray_t *)&pMVar3->dev[0].u32DevId;
        if (iVar4 == 10)
            return 0;
    } while ( 1 );
}

