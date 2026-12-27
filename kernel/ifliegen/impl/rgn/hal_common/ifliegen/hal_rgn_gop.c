#include "hal_rgn_gop.h"
#include "rgn_debug.h"
#include "cam_os_wrapper.h"
#include <linux/kernel.h>
#include "hal_rgn_cmdq.h"
#include "hal_rgn_gop_sc.h"
#include "hal_rgn_gop_ven.h"
#include "hal_rgn_gop_jpe.h"
#include "rgn_macros.h"

#define HAL_RGN_GOP_SRC_FMT_NUM 8

MS_S32 HAL_RGN_GOP_Reset(const MHAL_RGN_Dev_t *pstRgnDev, MHAL_RGN_ResetMode_e eRstMode);
MS_S32 HAL_RGN_GOP_Process(const MHAL_RGN_Dev_t *pstRgnDev);
MS_S32 HAL_RGN_GOP_Activate(const MHAL_RGN_Dev_t *pstRgnDev);
MS_S32 HAL_RGN_GOP_Deactivate(const MHAL_RGN_Dev_t *pstRgnDev);
MS_S32 HAL_RGN_GOP_SetPaletteTbl(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopPaletteTblConfig_t *pstPaletteTblCfg);
MS_S32 HAL_RGN_GOP_SetPalette(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopPaletteConfig_t *pstPaletteCfg);
MS_S32 HAL_RGN_GOP_SetColorKey(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopColorKeyConfig_t *pstColorKeyCfg);
MS_S32 HAL_RGN_GOP_SetBaseWindow(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopStretchWinConfig_t *pstStretchWinCfg);
MS_S32 HAL_RGN_GOP_SetEncMode(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopEncFormatConfig_t *pstEncFmtCfg);
MS_S32 HAL_RGN_GOP_SetArgb1555AlphaVal(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopGwinArgb1555AlphaConfig_t *pstAlphaCfg);
MS_S32 HAL_RGN_GOP_SetDest(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopDestConfig_t *pstGopDestCfg);
MS_S32 HAL_RGN_GOP_SetAlphaZeroOpaque(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopAlphaZeroOpaqueConfig_t *pstAlphaZeroOpaqueCfg);
MS_S32 HAL_RGN_GOP_SetOutputFormat(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopOutputFmtConfig_t *pstFmtCfg);
MS_S32 HAL_RGN_GOP_SetBlend(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopBlendConfig_t *pstBlendCfg);
MS_S32 HAL_RGN_GOP_GwinSetPixelFormat(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopGwinPixelFmtConfig_t *pstPixelFmtCfg);
MS_S32 HAL_RGN_GOP_GwinSetPaletteIdx(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopGwinPaletteIdxConfig_t *pstPltIdxCfg);
MS_S32 HAL_RGN_GOP_GwinSetWindow(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopGwinWinConfig_t *pstWinCfg);
MS_S32 HAL_RGN_GOP_GwinSetBuffer(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopGwinBufferConfig_t *pstBufferCfg);
MS_S32 HAL_RGN_GOP_GwinSetOnOff(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopGwinOnOffConfig_t *pstOnOffCfg);
MS_S32 HAL_RGN_GOP_GwinSetAlphaType(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopGwinAlphaConfig_t *pstAlphaCfg);

static MS_U32 g_au32IrqNums[E_MHAL_RGN_TARGET_TYPE_MAX][16];

static const MHAL_RGN_DevOps_t g_stGopDevOps = {
    .fpReset = HAL_RGN_GOP_Reset,
    .fpProcess = HAL_RGN_GOP_Process,
    .fpActivate = HAL_RGN_GOP_Activate,
    .fpDeactivate = HAL_RGN_GOP_Deactivate,
};

static const MHAL_RGN_GopOps_t g_stGopOps = {
    .fpSetPalette = HAL_RGN_GOP_SetPalette,
    .fpSetPaletteTbl = HAL_RGN_GOP_SetPaletteTbl,
    .fpSetBaseWindow = HAL_RGN_GOP_SetBaseWindow,
    .fpSetColorKey = HAL_RGN_GOP_SetColorKey,
    .fpSetAlphaZeroOpaque = HAL_RGN_GOP_SetAlphaZeroOpaque,
    .fpSetOutputFormat = HAL_RGN_GOP_SetOutputFormat,
    .fpSetEncMode = HAL_RGN_GOP_SetEncMode,
    .fpSetDest = HAL_RGN_GOP_SetDest,
    .fpGwinSetPixelFormat = HAL_RGN_GOP_GwinSetPixelFormat,
    .fpGwinSetPaletteIndex = HAL_RGN_GOP_GwinSetPaletteIdx,
    .fpGwinSetWindow = HAL_RGN_GOP_GwinSetWindow,
    .fpGwinSetBuffer = HAL_RGN_GOP_GwinSetBuffer,
    .fpGwinSetOnOff = HAL_RGN_GOP_GwinSetOnOff,
    .fpGwinSetAlphaType = HAL_RGN_GOP_GwinSetAlphaType,
    .fpSetArgb1555AlphaVal = HAL_RGN_GOP_SetArgb1555AlphaVal,
    .fpSetBlend = HAL_RGN_GOP_SetBlend,
};

static void _HAL_RGN_GOP_DataReset(HAL_RGN_GOP_Dev_t *pstRgnGopDev)
{
    int i;
    MHAL_RGN_TargetType_e eTargetType = pstRgnGopDev->stGopDev.stRgnDev.stRgnDevAttr.eTargetType;

    CamOsMemset(pstRgnGopDev->astPalette, 0, sizeof(pstRgnGopDev->astPalette));
    pstRgnGopDev->stBaseWindow.stSrcWinCfg.u32X = 0;
    pstRgnGopDev->stBaseWindow.stSrcWinCfg.u32Y = 0;
    pstRgnGopDev->stBaseWindow.stSrcWinCfg.u32Width = 0;
    pstRgnGopDev->stBaseWindow.stSrcWinCfg.u32Height = 0;
    pstRgnGopDev->stBaseWindow.stDestWinCfg.u32X = 0;
    pstRgnGopDev->stBaseWindow.stDestWinCfg.u32Y = 0;
    pstRgnGopDev->stBaseWindow.stDestWinCfg.u32Width = 0;
    pstRgnGopDev->stBaseWindow.stDestWinCfg.u32Height = 0;
    pstRgnGopDev->stColorKey.bEn = 0;
    pstRgnGopDev->stColorKey.u8R = 0;
    pstRgnGopDev->stColorKey.u8G = 0;
    pstRgnGopDev->stColorKey.u8B = 0;
    if (eTargetType == E_MHAL_RGN_TARGET_TYPE_DISP_UI || eTargetType == E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0 || eTargetType == E_MHAL_RGN_TARGET_TYPE_DISP_CUR_1)
    {
        pstRgnGopDev->stOutputFmtCfg.eFmt = E_MHAL_GOP_OUT_FMT_RGB;
    }
    else
    {
        pstRgnGopDev->stOutputFmtCfg.eFmt = E_MHAL_GOP_OUT_FMT_YUV;
    }
    pstRgnGopDev->bAlphaZeroOpaque = 0;
    pstRgnGopDev->stEncFmtCfg.eEncMode = E_MHAL_GOP_ENC_MD_VENC_H264;
    pstRgnGopDev->u32DmaThrd = 208;
    for (i = 0; i < pstRgnGopDev->u8GwinNum; i++)
    {
        pstRgnGopDev->pastGwinInfo[i].phyAddr = 0;
        pstRgnGopDev->pastGwinInfo[i].stSrcWinCfg.u32X = 0;
        pstRgnGopDev->pastGwinInfo[i].stSrcWinCfg.u32Y = 0;
        pstRgnGopDev->pastGwinInfo[i].stSrcWinCfg.u32Width = 0;
        pstRgnGopDev->pastGwinInfo[i].stSrcWinCfg.u32Height = 0;
        pstRgnGopDev->pastGwinInfo[i].stDestWinCfg.u32X = 0;
        pstRgnGopDev->pastGwinInfo[i].stDestWinCfg.u32Y = 0;
        pstRgnGopDev->pastGwinInfo[i].stDestWinCfg.u32Width = 0;
        pstRgnGopDev->pastGwinInfo[i].stDestWinCfg.u32Height = 0;
        pstRgnGopDev->pastGwinInfo[i].ePixelFmt = E_MHAL_GOP_PIXEL_FORMAT_ARGB1555;
        pstRgnGopDev->pastGwinInfo[i].u32Stride = 0;
        pstRgnGopDev->pastGwinInfo[i].u16XOffset = 0;
        pstRgnGopDev->pastGwinInfo[i].eAlphaType = E_MHAL_GOP_GWIN_ALPHA_CONSTANT;
        pstRgnGopDev->pastGwinInfo[i].u8ConstAlphaVal = 0xff;
        pstRgnGopDev->pastGwinInfo[i].au8Argb1555AlphaVal[0] = 0xff;
        pstRgnGopDev->pastGwinInfo[i].au8Argb1555AlphaVal[1] = 0xff;
        pstRgnGopDev->pastGwinInfo[i].bEn = 0;
    }
}

MS_S32 HAL_RGN_GOP_Reset(const MHAL_RGN_Dev_t *pstRgnDev, MHAL_RGN_ResetMode_e eRstMode)
{
    MHAL_RGN_GopDev_t *pstRgnGopDev = container_of(pstRgnDev, MHAL_RGN_GopDev_t, stRgnDev);
    HAL_RGN_GOP_Dev_t *pstGopDev = container_of(pstRgnGopDev, HAL_RGN_GOP_Dev_t, stGopDev);

    if ((eRstMode & E_MHAL_RESET_MD_SW_INIT) && !(pstGopDev->eResetMode & E_MHAL_RESET_MD_SW_INIT))
    {
        _HAL_RGN_GOP_DataReset(pstGopDev);
        pstGopDev->eResetMode |= E_MHAL_RESET_MD_SW_INIT;
        RGN_DBG(RGN_DBG_GOP, 188, "SW_INIT");
    }
    if ((eRstMode & E_MHAL_RESET_MD_HW_INIT) && !(pstGopDev->eResetMode & E_MHAL_RESET_MD_HW_INIT))
    {
        if (pstGopDev->stGopOps.fpRegReset)
        {
            pstGopDev->stGopOps.fpRegReset(pstGopDev);
        }
        pstGopDev->eResetMode |= E_MHAL_RESET_MD_HW_INIT;
        RGN_DBG(RGN_DBG_GOP, 200, "HW_INIT");
    }
    if ((eRstMode & E_MHAL_RESET_MD_REG_SYNC) && !(pstGopDev->eResetMode & E_MHAL_RESET_MD_REG_SYNC))
    {
        if (pstGopDev->stGopOps.fpRegSync)
        {
            pstGopDev->stGopOps.fpRegSync(pstGopDev);
        }
        pstGopDev->eResetMode |= E_MHAL_RESET_MD_REG_SYNC;
        RGN_DBG(RGN_DBG_GOP, 212, "REG SYNC");
    }
    if ((eRstMode & E_MHAL_RESET_MD_SRAM_SYNC) && !(pstGopDev->eResetMode & E_MHAL_RESET_MD_SRAM_SYNC))
    {
        pstGopDev->eResetMode |= E_MHAL_RESET_MD_SRAM_SYNC;
        RGN_DBG(RGN_DBG_GOP, 220, "SRAM SYNC");
    }
    return 0;
}

MS_S32 HAL_RGN_GOP_Process(const MHAL_RGN_Dev_t *pstRgnDev)
{
    MHAL_RGN_GopDev_t *pstRgnGopDev = container_of(pstRgnDev, MHAL_RGN_GopDev_t, stRgnDev);
    HAL_RGN_GOP_Dev_t *pstGopDev = container_of(pstRgnGopDev, HAL_RGN_GOP_Dev_t, stGopDev);

    if (pstGopDev->stGopOps.fpProcess)
    {
        pstGopDev->stGopOps.fpProcess(pstGopDev);
    }
    pstGopDev->eResetMode = 0;
    RGN_DBG(RGN_DBG_GOP, 234, "");
    return HAL_RGN_CMDQ_RegUpdate(pstRgnDev->pstRgnCmdq);
}

MS_S32 HAL_RGN_GOP_Activate(const MHAL_RGN_Dev_t *pstRgnDev)
{
    MHAL_RGN_GopDev_t *pstRgnGopDev = container_of(pstRgnDev, MHAL_RGN_GopDev_t, stRgnDev);
    HAL_RGN_GOP_Dev_t *pstGopDev = container_of(pstRgnGopDev, HAL_RGN_GOP_Dev_t, stGopDev);

    if (pstGopDev->stGopOps.fpActivate)
    {
        pstGopDev->stGopOps.fpActivate(pstGopDev);
    }
    RGN_DBG(RGN_DBG_GOP, 245, "");
    return HAL_RGN_CMDQ_RegUpdate(pstRgnDev->pstRgnCmdq);
}

MS_S32 HAL_RGN_GOP_Deactivate(const MHAL_RGN_Dev_t *pstRgnDev)
{
    MHAL_RGN_GopDev_t *pstRgnGopDev = container_of(pstRgnDev, MHAL_RGN_GopDev_t, stRgnDev);
    HAL_RGN_GOP_Dev_t *pstGopDev = container_of(pstRgnGopDev, HAL_RGN_GOP_Dev_t, stGopDev);

    if (pstGopDev->stGopOps.fpDeactivate)
    {
        pstGopDev->stGopOps.fpDeactivate(pstGopDev);
    }
    RGN_DBG(RGN_DBG_GOP, 256, "");
    return HAL_RGN_CMDQ_RegUpdate(pstRgnDev->pstRgnCmdq);
}

MS_S32 HAL_RGN_GOP_SetPaletteTbl(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopPaletteTblConfig_t *pstPaletteTblCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = container_of(pstRgnGopDev, HAL_RGN_GOP_Dev_t, stGopDev);

    if (pstPaletteTblCfg->u32EntryNum > 256)
    {
        RGN_ERR(263, "Palette entry num out of range");
        return -1;
    }
    CamOsMemcpy(pstGopDev->astPalette, pstPaletteTblCfg->pstEntry, pstPaletteTblCfg->u32EntryNum * sizeof(MHAL_RGN_GopPaletteEntry_t));
    pstGopDev->eResetMode |= E_MHAL_RESET_MD_SRAM_SYNC;
    RGN_DBG(RGN_DBG_GOP, 267, "%d, %px", pstPaletteTblCfg->u32EntryNum, pstPaletteTblCfg->pstEntry);
    return 0;
}

MS_S32 HAL_RGN_GOP_SetPalette(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopPaletteConfig_t *pstPaletteCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = container_of(pstRgnGopDev, HAL_RGN_GOP_Dev_t, stGopDev);

    pstGopDev->astPalette[pstPaletteCfg->u8Idx].u8A = pstPaletteCfg->stEntry.u8A;
    pstGopDev->astPalette[pstPaletteCfg->u8Idx].u8R = pstPaletteCfg->stEntry.u8R;
    pstGopDev->astPalette[pstPaletteCfg->u8Idx].u8G = pstPaletteCfg->stEntry.u8G;
    pstGopDev->astPalette[pstPaletteCfg->u8Idx].u8B = pstPaletteCfg->stEntry.u8B;
    if (pstGopDev->stGopOps.fpSetPalette)
    {
        pstGopDev->stGopOps.fpSetPalette(pstGopDev, pstPaletteCfg->u8Idx);
    }
    RGN_DBG(RGN_DBG_GOP, 281, "%d, (%x, %x, %x, %x)", pstPaletteCfg->u8Idx, pstPaletteCfg->stEntry.u8A, pstPaletteCfg->stEntry.u8R,
            pstPaletteCfg->stEntry.u8G, pstPaletteCfg->stEntry.u8B);
    return 0;
}

MS_S32 HAL_RGN_GOP_SetColorKey(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopColorKeyConfig_t *pstColorKeyCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = container_of(pstRgnGopDev, HAL_RGN_GOP_Dev_t, stGopDev);

    pstGopDev->stColorKey = *pstColorKeyCfg;
    if (pstGopDev->stGopOps.fpSetColorKey)
    {
        pstGopDev->stGopOps.fpSetColorKey(pstGopDev);
    }
    RGN_DBG(RGN_DBG_GOP, 294, "%d, (%d, %d, %d)", pstColorKeyCfg->bEn, pstColorKeyCfg->u8R, pstColorKeyCfg->u8G, pstColorKeyCfg->u8B);
    return 0;
}

MS_S32 HAL_RGN_GOP_SetBaseWindow(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopStretchWinConfig_t *pstStretchWinCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = container_of(pstRgnGopDev, HAL_RGN_GOP_Dev_t, stGopDev);

    pstGopDev->stBaseWindow.stSrcWinCfg.u32X = pstStretchWinCfg->stSrcWinCfg.u32X;
    pstGopDev->stBaseWindow.stSrcWinCfg.u32Y = pstStretchWinCfg->stSrcWinCfg.u32Y;
    pstGopDev->stBaseWindow.stSrcWinCfg.u32Width = pstStretchWinCfg->stSrcWinCfg.u32Width;
    pstGopDev->stBaseWindow.stSrcWinCfg.u32Height = pstStretchWinCfg->stSrcWinCfg.u32Height;
    pstGopDev->stBaseWindow.stDestWinCfg.u32X = pstStretchWinCfg->stDestWinCfg.u32X;
    pstGopDev->stBaseWindow.stDestWinCfg.u32Y = pstStretchWinCfg->stDestWinCfg.u32Y;
    pstGopDev->stBaseWindow.stDestWinCfg.u32Width = pstStretchWinCfg->stDestWinCfg.u32Width;
    pstGopDev->stBaseWindow.stDestWinCfg.u32Height = pstStretchWinCfg->stDestWinCfg.u32Height;
    if (pstGopDev->stGopOps.fpSetBaseWindow)
    {
        pstGopDev->stGopOps.fpSetBaseWindow(pstGopDev);
    }
    RGN_DBG(RGN_DBG_GOP, 315, "Src - (%d, %d, %d, %d)", pstStretchWinCfg->stSrcWinCfg.u32X, pstStretchWinCfg->stSrcWinCfg.u32Y,
            pstStretchWinCfg->stSrcWinCfg.u32Width, pstStretchWinCfg->stSrcWinCfg.u32Height);
    return 0;
}

MS_S32 HAL_RGN_GOP_SetEncMode(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopEncFormatConfig_t *pstEncFmtCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = container_of(pstRgnGopDev, HAL_RGN_GOP_Dev_t, stGopDev);

    pstGopDev->stEncFmtCfg.eEncMode = pstEncFmtCfg->eEncMode;
    if (pstGopDev->stGopOps.fpSetEncMode)
    {
        pstGopDev->stGopOps.fpSetEncMode(pstGopDev);
    }
    RGN_DBG(RGN_DBG_GOP, 327, "%d", pstEncFmtCfg->eEncMode);
    return 0;
}

MS_S32 HAL_RGN_GOP_SetArgb1555AlphaVal(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopGwinArgb1555AlphaConfig_t *pstAlphaCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = container_of(pstRgnGopDev, HAL_RGN_GOP_Dev_t, stGopDev);

    if (pstAlphaCfg->u32GwinId >= pstGopDev->u8GwinNum)
    {
        RGN_ERR(334, "gwin %d out of range.", pstAlphaCfg->u32GwinId);
        return -1;
    }
    if (pstAlphaCfg->eAlphaType >= E_MHAL_GOP_GWIN_ARGB1555_ALPHA_MAX)
    {
        RGN_ERR(336, "alpha type %d out of range", pstAlphaCfg->eAlphaType);
        return -1;
    }
    pstGopDev->pastGwinInfo[pstAlphaCfg->u32GwinId].au8Argb1555AlphaVal[pstAlphaCfg->eAlphaType] = pstAlphaCfg->u8AlphaVal;
    if (pstGopDev->stGopOps.fpSetGwinArgb1555Alpha)
    {
        pstGopDev->stGopOps.fpSetGwinArgb1555Alpha(pstGopDev, &pstGopDev->pastGwinInfo[pstAlphaCfg->u32GwinId], pstAlphaCfg->eAlphaType);
    }
    RGN_DBG(RGN_DBG_GOP, 345, "[%d][%d] - %d", pstAlphaCfg->u32GwinId, pstAlphaCfg->eAlphaType, pstAlphaCfg->u8AlphaVal);
    return 0;
}

MS_S32 HAL_RGN_GOP_SetDest(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopDestConfig_t *pstGopDestCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = container_of(pstRgnGopDev, HAL_RGN_GOP_Dev_t, stGopDev);

    pstGopDev->stDestCfg.eDestType = pstGopDestCfg->eDestType;
    if (pstGopDev->stGopOps.fpSetDest)
    {
        pstGopDev->stGopOps.fpSetDest(pstGopDev);
    }
    RGN_DBG(RGN_DBG_GOP, 356, "%d", pstGopDev->stDestCfg.eDestType);
    return 0;
}

MS_S32 HAL_RGN_GOP_SetAlphaZeroOpaque(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopAlphaZeroOpaqueConfig_t *pstAlphaZeroOpaqueCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = container_of(pstRgnGopDev, HAL_RGN_GOP_Dev_t, stGopDev);

    pstGopDev->bAlphaZeroOpaque = pstAlphaZeroOpaqueCfg->bEn;
    if (pstGopDev->stGopOps.fpSetAlphaInvert)
    {
        pstGopDev->stGopOps.fpSetAlphaInvert(pstGopDev);
    }
    RGN_DBG(RGN_DBG_GOP, 369, "%d, %d, %d", pstAlphaZeroOpaqueCfg->ePixelFormat, pstAlphaZeroOpaqueCfg->bConstAlpha, pstAlphaZeroOpaqueCfg->bEn);
    return 0;
}

MS_S32 HAL_RGN_GOP_SetOutputFormat(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopOutputFmtConfig_t *pstFmtCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = container_of(pstRgnGopDev, HAL_RGN_GOP_Dev_t, stGopDev);

    pstGopDev->stOutputFmtCfg.eFmt = pstFmtCfg->eFmt;
    if (pstGopDev->stGopOps.fpSetOutputFormat)
    {
        pstGopDev->stGopOps.fpSetOutputFormat(pstGopDev);
    }
    RGN_DBG(RGN_DBG_GOP, 383, "%d", pstFmtCfg->eFmt);
    return 0;
}

MS_S32 HAL_RGN_GOP_SetBlend(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopBlendConfig_t *pstBlendCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = container_of(pstRgnGopDev, HAL_RGN_GOP_Dev_t, stGopDev);

    pstGopDev->stBlendCfg = *pstBlendCfg;
    if (pstGopDev->stGopOps.fpSetBlendMode)
    {
        pstGopDev->stGopOps.fpSetBlendMode(pstGopDev);
    }
    RGN_DBG(RGN_DBG_GOP, 395, "Blend type - %d", pstGopDev->stBlendCfg.eBlendType);
    return 0;
}

MS_S32 HAL_RGN_GOP_GwinSetPixelFormat(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopGwinPixelFmtConfig_t *pstPixelFmtCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = container_of(pstRgnGopDev, HAL_RGN_GOP_Dev_t, stGopDev);

    if (pstPixelFmtCfg->u32GwinId >= pstGopDev->u8GwinNum)
    {
        RGN_ERR(402, "gwin %d out of range.", pstPixelFmtCfg->u32GwinId);
        return -1;
    }
    if (pstPixelFmtCfg->ePixelFormat >= HAL_RGN_GOP_SRC_FMT_NUM)
    {
        RGN_ERR(404, "pixel fmt %d out of range", pstPixelFmtCfg->ePixelFormat);
        return -1;
    }
    pstGopDev->pastGwinInfo[pstPixelFmtCfg->u32GwinId].ePixelFmt = pstPixelFmtCfg->ePixelFormat;
    if (pstGopDev->stGopOps.fpSetGwinSrcFmt)
    {
        pstGopDev->stGopOps.fpSetGwinSrcFmt(pstGopDev, &pstGopDev->pastGwinInfo[pstPixelFmtCfg->u32GwinId]);
    }
    RGN_DBG(RGN_DBG_GOP, 411, "[%d] - %d", pstPixelFmtCfg->u32GwinId, pstPixelFmtCfg->ePixelFormat);
    return 0;
}

MS_S32 HAL_RGN_GOP_GwinSetPaletteIdx(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopGwinPaletteIdxConfig_t *pstPltIdxCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = container_of(pstRgnGopDev, HAL_RGN_GOP_Dev_t, stGopDev);

    if (pstPltIdxCfg->u32GwinId >= pstGopDev->u8GwinNum)
    {
        RGN_ERR(418, "gwin %d out of range.", pstPltIdxCfg->u32GwinId);
        return -1;
    }
    pstGopDev->pastGwinInfo[pstPltIdxCfg->u32GwinId].u8PaletteIdx = pstPltIdxCfg->u8PaletteIdx;
    if (pstGopDev->stGopOps.fpSetGwinPaletteIdx)
    {
        pstGopDev->stGopOps.fpSetGwinPaletteIdx(pstGopDev, &pstGopDev->pastGwinInfo[pstPltIdxCfg->u32GwinId]);
    }
    RGN_DBG(RGN_DBG_GOP, 426, "[%d] - %d", pstPltIdxCfg->u32GwinId, pstPltIdxCfg->u8PaletteIdx);
    return 0;
}

MS_S32 HAL_RGN_GOP_GwinSetWindow(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopGwinWinConfig_t *pstWinCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = container_of(pstRgnGopDev, HAL_RGN_GOP_Dev_t, stGopDev);

    if (pstWinCfg->u32GwinId >= pstGopDev->u8GwinNum)
    {
        RGN_ERR(432, "gwin %d out of range.", pstWinCfg->u32GwinId);
        return -1;
    }
    pstGopDev->pastGwinInfo[pstWinCfg->u32GwinId].stSrcWinCfg.u32X = pstWinCfg->stWinCfg.u32X;
    pstGopDev->pastGwinInfo[pstWinCfg->u32GwinId].stSrcWinCfg.u32Y = pstWinCfg->stWinCfg.u32Y;
    pstGopDev->pastGwinInfo[pstWinCfg->u32GwinId].stSrcWinCfg.u32Width = pstWinCfg->stWinCfg.u32Width;
    pstGopDev->pastGwinInfo[pstWinCfg->u32GwinId].stSrcWinCfg.u32Height = pstWinCfg->stWinCfg.u32Height;
    pstGopDev->pastGwinInfo[pstWinCfg->u32GwinId].stDestWinCfg.u32X = pstWinCfg->stDestWinCfg.u32X;
    pstGopDev->pastGwinInfo[pstWinCfg->u32GwinId].stDestWinCfg.u32Y = pstWinCfg->stDestWinCfg.u32Y;
    pstGopDev->pastGwinInfo[pstWinCfg->u32GwinId].stDestWinCfg.u32Width = pstWinCfg->stDestWinCfg.u32Width;
    pstGopDev->pastGwinInfo[pstWinCfg->u32GwinId].stDestWinCfg.u32Height = pstWinCfg->stDestWinCfg.u32Height;
    pstGopDev->pastGwinInfo[pstWinCfg->u32GwinId].u32Stride = pstWinCfg->u32Stride;
    if (pstGopDev->stGopOps.fpSetGwinSize)
    {
        pstGopDev->stGopOps.fpSetGwinSize(pstGopDev, &pstGopDev->pastGwinInfo[pstWinCfg->u32GwinId]);
    }
    RGN_DBG(RGN_DBG_GOP, 447, "[%d] - (%d, %d, %d, %d), %d", pstWinCfg->u32GwinId, pstWinCfg->stWinCfg.u32X, pstWinCfg->stWinCfg.u32Y,
            pstWinCfg->stWinCfg.u32Width, pstWinCfg->stWinCfg.u32Height, pstWinCfg->u32Stride);
    return 0;
}

MS_S32 HAL_RGN_GOP_GwinSetBuffer(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopGwinBufferConfig_t *pstBufferCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = container_of(pstRgnGopDev, HAL_RGN_GOP_Dev_t, stGopDev);

    if (pstBufferCfg->u32GwinId >= pstGopDev->u8GwinNum)
    {
        RGN_ERR(456, "gwin %d out of range.", pstBufferCfg->u32GwinId);
        return -1;
    }
    pstGopDev->pastGwinInfo[pstBufferCfg->u32GwinId].phyAddr = pstBufferCfg->phyAddr;
    if (pstGopDev->stGopOps.fpSetGwinBuffer)
    {
        pstGopDev->stGopOps.fpSetGwinBuffer(pstGopDev, &pstGopDev->pastGwinInfo[pstBufferCfg->u32GwinId]);
    }
    RGN_DBG(RGN_DBG_GOP, 463, "[%d] - %lx, %d", pstBufferCfg->u32GwinId, pstBufferCfg->phyAddr, pstBufferCfg->u16Xoffset);
    return 0;
}

MS_S32 HAL_RGN_GOP_GwinSetOnOff(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopGwinOnOffConfig_t *pstOnOffCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = container_of(pstRgnGopDev, HAL_RGN_GOP_Dev_t, stGopDev);

    if (pstOnOffCfg->u32GwinId >= pstGopDev->u8GwinNum)
    {
        RGN_ERR(469, "gwin %d out of range.", pstOnOffCfg->u32GwinId);
        return -1;
    }
    if (!pstGopDev->pastGwinInfo[pstOnOffCfg->u32GwinId].bEn && pstOnOffCfg->bEn)
    {
        pstGopDev->u8GwinEnCnt++;
    }
    else if (pstGopDev->pastGwinInfo[pstOnOffCfg->u32GwinId].bEn && !pstOnOffCfg->bEn)
    {
        pstGopDev->u8GwinEnCnt--;
    }
    pstGopDev->pastGwinInfo[pstOnOffCfg->u32GwinId].bEn = pstOnOffCfg->bEn;
    if (pstGopDev->stGopOps.fpSetGwinEnable)
    {
        pstGopDev->stGopOps.fpSetGwinEnable(pstGopDev, &pstGopDev->pastGwinInfo[pstOnOffCfg->u32GwinId]);
    }
    if (pstGopDev->stGopOps.fpSetOsdEnable)
    {
        pstGopDev->stGopOps.fpSetOsdEnable(pstGopDev);
    }
    RGN_DBG(RGN_DBG_GOP, 488, "[%d] - %d", pstOnOffCfg->u32GwinId, pstOnOffCfg->bEn);
    return 0;
}

MS_S32 HAL_RGN_GOP_GwinSetAlphaType(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopGwinAlphaConfig_t *pstAlphaCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = container_of(pstRgnGopDev, HAL_RGN_GOP_Dev_t, stGopDev);

    if (pstAlphaCfg->u32GwinId >= pstGopDev->u8GwinNum)
    {
        RGN_ERR(495, "gwin %d out of range.", pstAlphaCfg->u32GwinId);
        return -1;
    }
    pstGopDev->pastGwinInfo[pstAlphaCfg->u32GwinId].eAlphaType = pstAlphaCfg->eAlphaType;
    pstGopDev->pastGwinInfo[pstAlphaCfg->u32GwinId].u8ConstAlphaVal = pstAlphaCfg->u8ConstAlphaVal;
    if (pstGopDev->stGopOps.fpSetGwinAlphaType)
    {
        pstGopDev->stGopOps.fpSetGwinAlphaType(pstGopDev, &pstGopDev->pastGwinInfo[pstAlphaCfg->u32GwinId]);
    }
    RGN_DBG(RGN_DBG_GOP, 503, "[%d] - %d, %d", pstAlphaCfg->u32GwinId, pstAlphaCfg->eAlphaType, pstAlphaCfg->u8ConstAlphaVal);
    return 0;
}

MS_U32 HAL_RGN_GOP_GetGopGwinCnt(MHAL_RGN_TargetType_e eTargetType)
{
    switch (eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_SCL:
            return 1;
        case E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0:
            return 1;
        case E_MHAL_RGN_TARGET_TYPE_VENC:
            return 8;
        case E_MHAL_RGN_TARGET_TYPE_JPE:
            return 8;
        default:
            return 0;
    }
}

MS_U32 HAL_RGN_GOP_GetGopWidthAlign(MHAL_RGN_TargetType_e eMhalTargetType)
{
    return 2;
}

MS_U32 HAL_RGN_GOP_GetGopXPosAlign(void)
{
    return 2;
}

MS_U32 HAL_RGN_GOP_GetGopPitchAlign(void)
{
    return 16;
}

MI_U32 HAL_RGN_GOP_GetGopNumByType(MHAL_RGN_TargetType_e eTargetType)
{
    switch (eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0:
            return 1;
        case E_MHAL_RGN_TARGET_TYPE_VENC:
        case E_MHAL_RGN_TARGET_TYPE_JPE:
            return 1;
        default:
            return 0;
    }
}

MS_U32 HAL_RGN_GOP_GetGopIrqNum(MHAL_RGN_TargetType_e eTargetType, MS_U32 u32Id)
{
    if (eTargetType == E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0 && u32Id == 0)
    {
        return g_au32IrqNums[eTargetType][u32Id];
    }
    return 0;
}

MS_S32 HAL_RGN_GOP_ClearGopIrq(MHAL_RGN_TargetType_e eTargetType, MS_U32 u32Id, MHAL_RGN_GopIrqType_e eIrqType)
{
    if (eTargetType == E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0 && u32Id == 0)
    {
        HAL_RGN_GOP_ScClearIrq(u32Id, eIrqType);
    }
    return 0;
}

MS_S32 HAL_RGN_GOP_SetGopIrqNum(MHAL_RGN_TargetType_e eTargetType, MS_U32 u32Id, MI_U32 u32IrqNum)
{
    if (eTargetType == E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0 && u32Id == 0)
    {
        g_au32IrqNums[eTargetType][u32Id] = u32IrqNum;
        return 0;
    }
    return -1;
}

MS_S32 HAL_RGN_GOP_SetGopIrq(MHAL_RGN_TargetType_e eTargetType, MS_U32 u32Id, MHAL_RGN_GopIrqConfig_t *pstIrqCfg)
{
    if (eTargetType == E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0 && u32Id == 0)
    {
        return HAL_RGN_GOP_ScSetIrq(u32Id, pstIrqCfg);
    }
    return 0;
}

MS_BOOL HAL_RGN_GOP_IsSupportGopIrq(MHAL_RGN_TargetType_e eTargetType)
{
    return eTargetType == E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0;
}

MS_BOOL HAL_RGN_GOP_IsSupportPatGen(MHAL_RGN_TargetType_e eTargetType)
{
    return eTargetType == E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0;
}

MS_S32 HAL_RGN_GOP_SetPatternGen(MHAL_RGN_TargetType_e eTargetType, MI_U8 u8Id, MHAL_RGN_PatternGenConfig_t *pstPatgenCfg)
{
    switch (eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0:
            HAL_RGN_GOP_ScSetPatternGen(u8Id, pstPatgenCfg);
            break;
        case E_MHAL_RGN_TARGET_TYPE_JPE:
            HAL_RGN_GOP_JpeSetPatternGen(u8Id, pstPatgenCfg);
            break;
        default:
            return -1;
    }
    return 0;
}

MS_BOOL HAL_RGN_GOP_IsSupportGopFmt(MHAL_RGN_TargetType_e eTargetType, MHAL_RGN_GopPixelFormat_e ePixelFormat)
{
    switch (eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_SCL:
        case E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0:
            return 1;
        case E_MHAL_RGN_TARGET_TYPE_VENC:
            return ePixelFormat == E_MHAL_GOP_PIXEL_FORMAT_ARGB1555 || ePixelFormat == E_MHAL_GOP_PIXEL_FORMAT_ARGB4444 || ePixelFormat == E_MHAL_GOP_PIXEL_FORMAT_I2 || ePixelFormat == E_MHAL_GOP_PIXEL_FORMAT_I4;
        case E_MHAL_RGN_TARGET_TYPE_JPE:
            return ePixelFormat == E_MHAL_GOP_PIXEL_FORMAT_ARGB1555 || ePixelFormat == E_MHAL_GOP_PIXEL_FORMAT_ARGB4444 || ePixelFormat == E_MHAL_GOP_PIXEL_FORMAT_I2 || ePixelFormat == E_MHAL_GOP_PIXEL_FORMAT_I4 || ePixelFormat == E_MHAL_GOP_PIXEL_FORMAT_I8;
        default:
            return 0;
    }
}

MS_BOOL HAL_RGN_GOP_IsSupportGopDiffFmt(MHAL_RGN_TargetType_e eTargetType)
{
    switch (eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_SCL:
        case E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0:
        case E_MHAL_RGN_TARGET_TYPE_VENC:
        case E_MHAL_RGN_TARGET_TYPE_JPE:
            return 1;
        default:
            return 0;
    }
}

MS_BOOL HAL_RGN_GOP_IsSupportGopColorkey(MHAL_RGN_TargetType_e eTargetType)
{
    switch (eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_SCL:
        case E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0:
        case E_MHAL_RGN_TARGET_TYPE_VENC:
        case E_MHAL_RGN_TARGET_TYPE_JPE:
            return 1;
        default:
            return 0;
    }
}

MS_BOOL HAL_RGN_GOP_IsSupportGopOverlap(MHAL_RGN_TargetType_e eTargetType)
{
    return 1;
}

MS_BOOL HAL_RGN_GOP_IsSupportGopXOverlap(MHAL_RGN_TargetType_e eTargetType)
{
    return 1;
}

MS_U32 HAL_RGN_GOP_GetPaletteNum(MHAL_RGN_TargetType_e eTargetType)
{
    return eTargetType != E_MHAL_RGN_TARGET_TYPE_VENC ? 256 : 16;
}

MS_S32 HAL_RGN_GOP_GetGopGroupNum(MHAL_RGN_TargetType_e eTargetType)
{
    MS_S32 s32Num = 0;

    switch (eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_DISP_UI:
        case E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0:
        case E_MHAL_RGN_TARGET_TYPE_DISP_CUR_1:
            s32Num = 1;
            break;
        default:
            break;
    }
    return s32Num;
}

MS_BOOL HAL_RGN_GOP_IsSupportAlpha01(MHAL_RGN_TargetType_e eTargetType)
{
    return 1;
}

MHAL_RGN_Dev_t *HAL_RGN_GOP_Create(const MHAL_RGN_DevAttr_t *pstRgnDevAttr)
{
    MS_S32 s32Ret = -1;
    HAL_RGN_GOP_Dev_t *pstGopDev;

    pstGopDev = CamOsMemAlloc(sizeof(HAL_RGN_GOP_Dev_t));
    if (!pstGopDev)
    {
        RGN_ERR(743, "Gop Dev Alloc.");
        goto EXIT;
    }
    CamOsMemset(pstGopDev, 0, sizeof(HAL_RGN_GOP_Dev_t));
    pstGopDev->stGopDev.stRgnDev.pstOps = &g_stGopDevOps;
    pstGopDev->stGopDev.pstOps = &g_stGopOps;
    switch (pstRgnDevAttr->eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_SCL:
        case E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0:
            s32Ret = HAL_RGN_GOP_ScCreate(pstGopDev, pstRgnDevAttr);
            break;
        case E_MHAL_RGN_TARGET_TYPE_JPE:
            s32Ret = HAL_RGN_GOP_JpeCreate(pstGopDev, pstRgnDevAttr);
            break;
        case E_MHAL_RGN_TARGET_TYPE_VENC:
            s32Ret = HAL_RGN_GOP_VenCreate(pstGopDev, pstRgnDevAttr);
            break;
        default:
            break;
    }
    if (s32Ret)
    {
        CamOsMemRelease(pstGopDev);
        pstGopDev = NULL;
    }
EXIT:
    return (MHAL_RGN_Dev_t *)pstGopDev;
}

void HAL_RGN_GOP_Destory(const MHAL_RGN_Dev_t *pstRgnDev)
{
    MHAL_RGN_GopDev_t *pstRgnGopDev = container_of(pstRgnDev, MHAL_RGN_GopDev_t, stRgnDev);
    HAL_RGN_GOP_Dev_t *pstGopDev = container_of(pstRgnGopDev, HAL_RGN_GOP_Dev_t, stGopDev);

    switch (pstRgnDev->stRgnDevAttr.eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_SCL:
        case E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0:
            HAL_RGN_GOP_ScDestory(pstGopDev);
            break;
        case E_MHAL_RGN_TARGET_TYPE_JPE:
            HAL_RGN_GOP_JpeDestory(pstGopDev);
            break;
        case E_MHAL_RGN_TARGET_TYPE_VENC:
            HAL_RGN_GOP_VenDestory(pstGopDev);
            break;
        default:
            break;
    }
    CamOsMemRelease(pstGopDev);
}

MS_S32 HAL_RGN_GOP_GetCap(MHAL_RGN_ChipCapOps_t *pstChipCapOps)
{
    pstChipCapOps->fpGetGopGwinCnt = HAL_RGN_GOP_GetGopGwinCnt;
    pstChipCapOps->fpGetGopHAlign = HAL_RGN_GOP_GetGopWidthAlign;
    pstChipCapOps->fpGetGopVAlign = HAL_RGN_GOP_GetGopWidthAlign;
    pstChipCapOps->fpGetGopXPosAlign = HAL_RGN_GOP_GetGopXPosAlign;
    pstChipCapOps->fpGetGopYPosAlign = HAL_RGN_GOP_GetGopXPosAlign;
    pstChipCapOps->fpGetGopPitchAlign = HAL_RGN_GOP_GetGopPitchAlign;
    pstChipCapOps->fpSetGopIrqNum = HAL_RGN_GOP_SetGopIrqNum;
    pstChipCapOps->fpGetGopIrqNum = HAL_RGN_GOP_GetGopIrqNum;
    pstChipCapOps->fpSetGopIrq = HAL_RGN_GOP_SetGopIrq;
    pstChipCapOps->fpClearGopIrq = HAL_RGN_GOP_ClearGopIrq;
    pstChipCapOps->fpIsSupportGopIrq = HAL_RGN_GOP_IsSupportGopIrq;
    pstChipCapOps->fpIsSupportGopPatgen = HAL_RGN_GOP_IsSupportPatGen;
    pstChipCapOps->fpSetGopPatgen = HAL_RGN_GOP_SetPatternGen;
    pstChipCapOps->fpIsSupportGopFmt = HAL_RGN_GOP_IsSupportGopFmt;
    pstChipCapOps->fpIsSupportGopDiffFmt = HAL_RGN_GOP_IsSupportGopDiffFmt;
    pstChipCapOps->fpIsSupportGopColorkey = HAL_RGN_GOP_IsSupportGopColorkey;
    pstChipCapOps->fpIsSupportGopOverlap = HAL_RGN_GOP_IsSupportGopOverlap;
    pstChipCapOps->fpIsSupportGopXOverlap = HAL_RGN_GOP_IsSupportGopXOverlap;
    pstChipCapOps->fpGetGopPaletteNum = HAL_RGN_GOP_GetPaletteNum;
    pstChipCapOps->fpGetGopGroupNum = HAL_RGN_GOP_GetGopGroupNum;
    pstChipCapOps->fpIsSupportAlpha01 = HAL_RGN_GOP_IsSupportAlpha01;
    return 0;
}
