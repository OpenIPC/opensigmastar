#include "rgn/mhal_rgn_internal.h"
#include "rgn/mi_rgn_internal.h"
#include "cam_os_wrapper.h"
#include "hal_rgn_if.h"
#include "mhal_rgn_datatype.h"
#include "mhal_rgn_internal_datatype.h"
#include "rgn_debug.h"

#define MHAL_RGN_INFO(line, fmt, args...)                                                            \
    do                                                                                               \
    {                                                                                                \
        if (g_u32DebugLevel & RGN_DBG_INFO)                                                          \
        {                                                                                            \
            CamOsPrintf("\x1b[1;32mRGN_INFO[%s, %d] > " fmt "\x1b[m\n", __FUNCTION__, line, ##args); \
        }                                                                                            \
    } while (0)

#define MHAL_RGN_CHECK_DEV(dev, ops, line)      \
    do                                          \
    {                                           \
        if (!(dev) || !(ops))                   \
        {                                       \
            RGN_ERR(line, "Dev not create.");   \
            return -1;                          \
        }                                       \
    } while (0)

MS_U32 g_u32DebugLevel = 0;

MS_U32 MHAL_RGN_GetGopNumByType(MS_U32 eTargetType)
{
    MHAL_RGN_ChipCapOps_t stChipCapOps;

    CamOsMemset(&stChipCapOps, 0, sizeof(stChipCapOps));
    HAL_RGN_IF_GetChipCapOps(&stChipCapOps);
    if (stChipCapOps.fpGetGopNumByType)
    {
        return stChipCapOps.fpGetGopNumByType(eTargetType);
    }
    return 0;
}

MS_U32 MHAL_RGN_GetTargetMax(void)
{
    return E_MHAL_RGN_TARGET_TYPE_MAX;
}

MS_S32 MHAL_RGN_SetIrqNum(MS_U32 eTargetType, MI_U8 u8Id, MI_U32 u32IrqNum)
{
    MHAL_RGN_ChipCapOps_t stChipCapOps;

    CamOsMemset(&stChipCapOps, 0, sizeof(stChipCapOps));
    HAL_RGN_IF_GetChipCapOps(&stChipCapOps);
    if (stChipCapOps.fpSetGopIrqNum)
    {
        return stChipCapOps.fpSetGopIrqNum(eTargetType, u8Id, u32IrqNum);
    }
    return -1;
}

static MS_U32 _MHAL_RGN_Internal_GetDebugLevel(void)
{
    return g_u32DebugLevel;
}

static void _MHAL_RGN_Internal_SetDebugLevel(MS_U32 u32DbgLv)
{
    g_u32DebugLevel = u32DbgLv;
}

static MS_S32 _MHAL_RGN_Internal_GetChipCapOps(MHAL_RGN_ChipCapOps_t *pstChipCapOps)
{
    return HAL_RGN_IF_GetChipCapOps(pstChipCapOps);
}

static MS_S32 _MHAL_RGN_Internal_Create(const MHAL_RGN_DevAttr_t *pstDevAttr, void **pCtx)
{
    *pCtx = HAL_RGN_IF_Create(pstDevAttr);
    MHAL_RGN_INFO(0x70, "(%d, %d, %d) -> %px", pstDevAttr->eDevType, pstDevAttr->eTargetType, pstDevAttr->u32Id, *pCtx);
    return *pCtx ? 0 : -1;
}

static MS_S32 _MHAL_RGN_Internal_Destory(const void *pCtx)
{
    HAL_RGN_IF_Destory(pCtx);
    MHAL_RGN_INFO(0x77, "%px", pCtx);
    return 0;
}

static MS_S32 _MHAL_RGN_Internal_Active(const void *pCtx)
{
    if (!pCtx)
    {
        RGN_ERR(125, "Dev not create");
        return -1;
    }
    MHAL_RGN_INFO(0x7e, "%px", pCtx);
    return HAL_RGN_IF_Active(pCtx);
}

static MS_S32 _MHAL_RGN_Internal_Deactive(const void *pCtx)
{
    if (!pCtx)
    {
        RGN_ERR(132, "Dev not create");
        return -1;
    }
    MHAL_RGN_INFO(0x85, "%px", pCtx);
    return HAL_RGN_IF_Deactive(pCtx);
}

static MS_S32 _MHAL_RGN_Internal_Reset(const void *pCtx)
{
    if (!pCtx)
    {
        RGN_ERR(139, "Dev not create");
        return -1;
    }
    MHAL_RGN_INFO(0x8c, "%px", pCtx);
    return HAL_RGN_IF_Reset(pCtx);
}

static MS_S32 _MHAL_RGN_Internal_SetCmdq(const void *pCtx, const MHAL_RGN_CmdqConfig_t *pstCmdqCfg)
{
    const MHAL_RGN_Dev_t *pstRgnDev = pCtx;

    if (!pstRgnDev || !pstRgnDev->pstRgnCmdq)
    {
        RGN_ERR(147, "Dev not create");
        return -1;
    }
    pstRgnDev->pstRgnCmdq->pstCmdqInf = pstCmdqCfg->pstCmdqInf;
    MHAL_RGN_INFO(0x95, "%px: %px", pCtx, pstCmdqCfg->pstCmdqInf);
    return 0;
}

static MS_S32 _MHAL_RGN_Internal_Resume(const void *pCtx)
{
    const MHAL_RGN_Dev_t *pstRgnDev = pCtx;

    if (!pstRgnDev)
    {
        RGN_ERR(156, "Dev not create");
        return -1;
    }
    MHAL_RGN_INFO(0x9d, "%px", pCtx);
    return pstRgnDev->pstOps->fpReset(pstRgnDev, 0xd);
}

static MS_S32 _MHAL_RGN_Internal_Suspend(const void *pCtx)
{
    return 0;
}

static MS_S32 _MHAL_RGN_Internal_SetResolution(const char *pCtx, const MHAL_RGN_ResolutionConfig_t *pstResolutionCfg)
{
    const MHAL_RGN_Dev_t *pstRgnDev = (const MHAL_RGN_Dev_t *)pCtx;

    MHAL_RGN_CHECK_DEV(pstRgnDev, pstRgnDev->pstOps, 170);
    if (!pstRgnDev->pstOps->fpSetResolution)
    {
        return -1;
    }
    MHAL_RGN_INFO(0xab, "%px: %dx%d", pCtx, pstResolutionCfg->u32Width, pstResolutionCfg->u32Height);
    return pstRgnDev->pstOps->fpSetResolution(pstRgnDev, pstResolutionCfg);
}

static MS_S32 _MHAL_RGN_Internal_Process(const void *pCtx)
{
    const MHAL_RGN_Dev_t *pstRgnDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstRgnDev, pstRgnDev->pstOps, 178);
    if (!pstRgnDev->pstOps->fpProcess)
    {
        return -1;
    }
    MHAL_RGN_INFO(0xb3, "%px", pCtx);
    return pstRgnDev->pstOps->fpProcess(pstRgnDev);
}

static MS_S32 _MHAL_RGN_Internal_GopSetPalette(const void *pCtx, const MHAL_RGN_GopPaletteConfig_t *pstPaletteCfg)
{
    const MHAL_RGN_GopDev_t *pstGopDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstGopDev, pstGopDev->pstOps, 186);
    if (!pstGopDev->pstOps->fpSetPalette)
    {
        return -1;
    }
    MHAL_RGN_INFO(187, "%px: [%2x]=0x%02x%02x%02x%02x", pCtx, pstPaletteCfg->u8Idx, pstPaletteCfg->stEntry.u8A, pstPaletteCfg->stEntry.u8R, pstPaletteCfg->stEntry.u8G, pstPaletteCfg->stEntry.u8B);
    return pstGopDev->pstOps->fpSetPalette(pstGopDev, pstPaletteCfg);
}

static MS_S32 _MHAL_RGN_Internal_GopSetPaletteTbl(const void *pCtx, const MHAL_RGN_GopPaletteTblConfig_t *pstPaletteTblCfg)
{
    const MHAL_RGN_GopDev_t *pstGopDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstGopDev, pstGopDev->pstOps, 196);
    if (!pstGopDev->pstOps->fpSetPaletteTbl)
    {
        return -1;
    }
    MHAL_RGN_INFO(197, "%px: %px, %d", pCtx, pstPaletteTblCfg->pstEntry, pstPaletteTblCfg->u32EntryNum);
    return pstGopDev->pstOps->fpSetPaletteTbl(pstGopDev, pstPaletteTblCfg);
}

static MS_S32 _MHAL_RGN_Internal_GopSetBaseWindow(const void *pCtx, const MHAL_RGN_GopStretchWinConfig_t *pstStretchWinCfg)
{
    const MHAL_RGN_GopDev_t *pstGopDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstGopDev, pstGopDev->pstOps, 205);
    if (!pstGopDev->pstOps->fpSetBaseWindow)
    {
        return -1;
    }
    MHAL_RGN_INFO(206, "%px: (%d, %d, %dx%d)->(%d, %d, %dx%d)", pCtx, pstStretchWinCfg->stSrcWinCfg.u32X, pstStretchWinCfg->stSrcWinCfg.u32Y, pstStretchWinCfg->stSrcWinCfg.u32Width, pstStretchWinCfg->stSrcWinCfg.u32Height, pstStretchWinCfg->stDestWinCfg.u32X, pstStretchWinCfg->stDestWinCfg.u32Y, pstStretchWinCfg->stDestWinCfg.u32Width, pstStretchWinCfg->stDestWinCfg.u32Height);
    return pstGopDev->pstOps->fpSetBaseWindow(pstGopDev, pstStretchWinCfg);
}

static MS_S32 _MHAL_RGN_Internal_GopSetColorKey(const void *pCtx, const MHAL_RGN_GopColorKeyConfig_t *pstColorKeyCfg)
{
    const MHAL_RGN_GopDev_t *pstGopDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstGopDev, pstGopDev->pstOps, 217);
    if (!pstGopDev->pstOps->fpSetColorKey)
    {
        return -1;
    }
    MHAL_RGN_INFO(218, "%px: %d, 0x%02x%02x%02x", pCtx, pstColorKeyCfg->bEn, pstColorKeyCfg->bEn, pstColorKeyCfg->u8R, pstColorKeyCfg->u8G, pstColorKeyCfg->u8B);
    return pstGopDev->pstOps->fpSetColorKey(pstGopDev, pstColorKeyCfg);
}

static MS_S32 _MHAL_RGN_Internal_GopSetAlphaZeroOpaque(const void *pCtx, const MHAL_RGN_GopAlphaZeroOpaqueConfig_t *pstAlphaZeroOpaqueCfg)
{
    const MHAL_RGN_GopDev_t *pstGopDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstGopDev, pstGopDev->pstOps, 227);
    if (!pstGopDev->pstOps->fpSetAlphaZeroOpaque)
    {
        return -1;
    }
    MHAL_RGN_INFO(228, "%px: %d, %d, %d", pCtx, pstAlphaZeroOpaqueCfg->ePixelFormat, pstAlphaZeroOpaqueCfg->bConstAlpha, pstAlphaZeroOpaqueCfg->bEn);
    return pstGopDev->pstOps->fpSetAlphaZeroOpaque(pstGopDev, pstAlphaZeroOpaqueCfg);
}

static MS_S32 _MHAL_RGN_Internal_GopSetOutputFormat(const void *pCtx, const MHAL_RGN_GopOutputFmtConfig_t *pstFmtCfg)
{
    const MHAL_RGN_GopDev_t *pstGopDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstGopDev, pstGopDev->pstOps, 236);
    if (!pstGopDev->pstOps->fpSetOutputFormat)
    {
        return -1;
    }
    MHAL_RGN_INFO(237, "%px: %d", pCtx, pstFmtCfg->eFmt);
    return pstGopDev->pstOps->fpSetOutputFormat(pstGopDev, pstFmtCfg);
}

static MS_S32 _MHAL_RGN_Internal_GopSetContrast(const void *pCtx, const MHAL_RGN_GopContrastConfig_t *pstContrastCfg)
{
    const MHAL_RGN_GopDev_t *pstGopDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstGopDev, pstGopDev->pstOps, 244);
    if (!pstGopDev->pstOps->fpSetContrast)
    {
        return -1;
    }
    MHAL_RGN_INFO(245, "%px: %02x,%02x,%02x", pCtx, pstContrastCfg->u8Gain_R, pstContrastCfg->u8Gain_G, pstContrastCfg->u8Gain_B);
    return pstGopDev->pstOps->fpSetContrast(pstGopDev, pstContrastCfg);
}

static MS_S32 _MHAL_RGN_Internal_GopSetBrightness(const void *pCtx, const MHAL_RGN_GopBrightnessConfig_t *pstBirghtnessCfg)
{
    const MHAL_RGN_GopDev_t *pstGopDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstGopDev, pstGopDev->pstOps, 254);
    if (!pstGopDev->pstOps->fpSetBrightness)
    {
        return -1;
    }
    MHAL_RGN_INFO(255, "%px: %d", pCtx, pstBirghtnessCfg->s16Brightness);
    return pstGopDev->pstOps->fpSetBrightness(pstGopDev, pstBirghtnessCfg);
}

static MS_S32 _MHAL_RGN_Internal_GopSetEncMode(const void *pCtx, const MHAL_RGN_GopEncFormatConfig_t *pstEncFmtCfg)
{
    const MHAL_RGN_GopDev_t *pstGopDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstGopDev, pstGopDev->pstOps, 262);
    if (!pstGopDev->pstOps->fpSetEncMode)
    {
        return -1;
    }
    MHAL_RGN_INFO(263, "%px: %d", pCtx, pstEncFmtCfg->eEncMode);
    return pstGopDev->pstOps->fpSetEncMode(pstGopDev, pstEncFmtCfg);
}

static MS_S32 _MHAL_RGN_Internal_GopSetDmaThreahold(const void *pCtx, const MHAL_RGN_GopDmaThreaholdConfig_t *pstDmaThrdCfg)
{
    const MHAL_RGN_GopDev_t *pstGopDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstGopDev, pstGopDev->pstOps, 271);
    if (!pstGopDev->pstOps->fpSetDmaThreahold)
    {
        return -1;
    }
    MHAL_RGN_INFO(272, "%px: %d", pCtx, pstDmaThrdCfg->u32Val);
    return pstGopDev->pstOps->fpSetDmaThreahold(pstGopDev, pstDmaThrdCfg);
}

static MS_S32 _MHAL_RGN_Internal_GopGwinSetPixelFormat(const void *pCtx, const MHAL_RGN_GopGwinPixelFmtConfig_t *pstPixelFmtCfg)
{
    const MHAL_RGN_GopDev_t *pstGopDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstGopDev, pstGopDev->pstOps, 280);
    if (!pstGopDev->pstOps->fpGwinSetPixelFormat)
    {
        return -1;
    }
    MHAL_RGN_INFO(281, "%px: [%2d]=%d", pCtx, pstPixelFmtCfg->u32GwinId, pstPixelFmtCfg->ePixelFormat);
    return pstGopDev->pstOps->fpGwinSetPixelFormat(pstGopDev, pstPixelFmtCfg);
}

static MS_S32 _MHAL_RGN_Internal_GopGwinSetPaletteIndex(const void *pCtx, const MHAL_RGN_GopGwinPaletteIdxConfig_t *pstPltIdxCfg)
{
    const MHAL_RGN_GopDev_t *pstGopDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstGopDev, pstGopDev->pstOps, 289);
    if (!pstGopDev->pstOps->fpGwinSetPaletteIndex)
    {
        return -1;
    }
    MHAL_RGN_INFO(290, "%px: [%2d]=%d", pCtx, pstPltIdxCfg->u32GwinId, pstPltIdxCfg->u8PaletteIdx);
    return pstGopDev->pstOps->fpGwinSetPaletteIndex(pstGopDev, pstPltIdxCfg);
}

static MS_S32 _MHAL_RGN_Internal_GopGwinSetWindow(const void *pCtx, const MHAL_RGN_GopGwinWinConfig_t *pstWinCfg)
{
    const MHAL_RGN_GopDev_t *pstGopDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstGopDev, pstGopDev->pstOps, 297);
    if (!pstGopDev->pstOps->fpGwinSetWindow)
    {
        return -1;
    }
    MHAL_RGN_INFO(298, "%px: [%2d]=(%d, %d, %dx%d) (%d, %d, %dx%d), %d)", pCtx, pstWinCfg->u32GwinId, pstWinCfg->stWinCfg.u32X, pstWinCfg->stWinCfg.u32Y, pstWinCfg->stWinCfg.u32Width,
                  pstWinCfg->stWinCfg.u32Height, pstWinCfg->stDestWinCfg.u32X, pstWinCfg->stDestWinCfg.u32Y, pstWinCfg->stDestWinCfg.u32Width, pstWinCfg->stDestWinCfg.u32Height, pstWinCfg->u32Stride);
    return pstGopDev->pstOps->fpGwinSetWindow(pstGopDev, pstWinCfg);
}

static MS_S32 _MHAL_RGN_Internal_GopGwinSetBuffer(const void *pCtx, const MHAL_RGN_GopGwinBufferConfig_t *pstBufferCfg)
{
    const MHAL_RGN_GopDev_t *pstGopDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstGopDev, pstGopDev->pstOps, 308);
    if (!pstGopDev->pstOps->fpGwinSetBuffer)
    {
        return -1;
    }
    MHAL_RGN_INFO(309, "%px: [%2d]=(%lx,%d)", pCtx, pstBufferCfg->u32GwinId, pstBufferCfg->phyAddr, pstBufferCfg->u16Xoffset);
    return pstGopDev->pstOps->fpGwinSetBuffer(pstGopDev, pstBufferCfg);
}

static MS_S32 _MHAL_RGN_Internal_GopGwinSetOnOff(const void *pCtx, const MHAL_RGN_GopGwinOnOffConfig_t *pstOnOffCfg)
{
    const MHAL_RGN_GopDev_t *pstGopDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstGopDev, pstGopDev->pstOps, 317);
    if (!pstGopDev->pstOps->fpGwinSetOnOff)
    {
        return -1;
    }
    MHAL_RGN_INFO(318, "%px: [%2d]=(%d)", pCtx, pstOnOffCfg->u32GwinId, pstOnOffCfg->bEn);
    return pstGopDev->pstOps->fpGwinSetOnOff(pstGopDev, pstOnOffCfg);
}

static MS_S32 _MHAL_RGN_Internal_GopGwinSetAlphaType(const void *pCtx, const MHAL_RGN_GopGwinAlphaConfig_t *pstAlphaCfg)
{
    const MHAL_RGN_GopDev_t *pstGopDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstGopDev, pstGopDev->pstOps, 325);
    if (!pstGopDev->pstOps->fpGwinSetAlphaType)
    {
        return -1;
    }
    MHAL_RGN_INFO(326, "%px: [%2d]=(%d, 0x%02x)", pCtx, pstAlphaCfg->u32GwinId, pstAlphaCfg->eAlphaType, pstAlphaCfg->u8ConstAlphaVal);
    return pstGopDev->pstOps->fpGwinSetAlphaType(pstGopDev, pstAlphaCfg);
}

static MS_S32 _MHAL_RGN_Internal_GopSetArgb1555AlphaVal(const void *pCtx, const MHAL_RGN_GopGwinArgb1555AlphaConfig_t *pstAlphaCfg)
{
    const MHAL_RGN_GopDev_t *pstGopDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstGopDev, pstGopDev->pstOps, 335);
    if (!pstGopDev->pstOps->fpSetArgb1555AlphaVal)
    {
        return -1;
    }
    MHAL_RGN_INFO(336, "%px: [%2d]=(%d, 0x%02x)", pCtx, pstAlphaCfg->u32GwinId, pstAlphaCfg->eAlphaType, pstAlphaCfg->u8AlphaVal);
    return pstGopDev->pstOps->fpSetArgb1555AlphaVal(pstGopDev, pstAlphaCfg);
}

static MS_S32 _MHAL_RGN_Internal_GopSetBlend(const void *pCtx, const MHAL_RGN_GopBlendConfig_t *pstBlendCfg)
{
    const MHAL_RGN_GopDev_t *pstGopDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstGopDev, pstGopDev->pstOps, 344);
    if (!pstGopDev->pstOps->fpSetBlend)
    {
        return -1;
    }
    MHAL_RGN_INFO(345, "%px: %d %d", pCtx, pstBlendCfg->eBlendType, pstBlendCfg->u16PlaneAlpha);
    return pstGopDev->pstOps->fpSetBlend(pstGopDev, pstBlendCfg);
}

static MS_S32 _MHAL_RGN_Internal_MffSetPalette(const void *pCtx, const MHAL_RGN_MffPaletteConfig_t *pstPaletteCfg)
{
    const MHAL_RGN_MffDev_t *pstMffDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstMffDev, pstMffDev->pstOps, 352);
    if (!pstMffDev->pstOps->fpSetPalette)
    {
        return -1;
    }
    MHAL_RGN_INFO(353, "%px: [%2d] [%d]-(%02x, %02x, %02x)", pCtx, pstPaletteCfg->u32GroupId, pstPaletteCfg->u8Idx, pstPaletteCfg->stEntry.u8Y, pstPaletteCfg->stEntry.u8U, pstPaletteCfg->stEntry.u8V);
    return pstMffDev->pstOps->fpSetPalette(pstMffDev, pstPaletteCfg);
}

static MS_S32 _MHAL_RGN_Internal_MffSetWindowBuffer(const void *pCtx, const MHAL_RGN_BufferConfig_t *pstBufferCfg)
{
    const MHAL_RGN_MffDev_t *pstMffDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstMffDev, pstMffDev->pstOps, 361);
    if (!pstMffDev->pstOps->fpSetWinBuffer)
    {
        return -1;
    }
    MHAL_RGN_INFO(362, "%px: 0x%llx, 0x%lx", pCtx, pstBufferCfg->phyAddr, pstBufferCfg->pAddr);
    return pstMffDev->pstOps->fpSetWinBuffer(pstMffDev, pstBufferCfg);
}

static MS_S32 _MHAL_RGN_Internal_MffCoverSetMap(const void *pCtx, const MHAL_RGN_MffMapConfig_t *pstMapCfg)
{
    const MHAL_RGN_MffDev_t *pstMffDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstMffDev, pstMffDev->pstOps, 369);
    if (!pstMffDev->pstOps->fpSetCoverMap)
    {
        return -1;
    }
    MHAL_RGN_INFO(370, "%px: %d, %lx, %d", pCtx, pstMapCfg->bEn, pstMapCfg->phyAddr, pstMapCfg->eBlockSize);
    return pstMffDev->pstOps->fpSetCoverMap(pstMffDev, pstMapCfg);
}

static MS_S32 _MHAL_RGN_Internal_MffSetColor(const void *pCtx, const MHAL_RGN_MffColorConfig_t *pstColorCfg)
{
    const MHAL_RGN_MffDev_t *pstMffDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstMffDev, pstMffDev->pstOps, 377);
    if (!pstMffDev->pstOps->fpSetColor)
    {
        return -1;
    }
    MHAL_RGN_INFO(378, "%px: [%2d][%2d]=%d, 0x%x", pCtx, pstColorCfg->u32GroupId, pstColorCfg->u32WinId, pstColorCfg->eColorMode, pstColorCfg->u32Color);
    return pstMffDev->pstOps->fpSetColor(pstMffDev, pstColorCfg);
}

static MS_S32 _MHAL_RGN_Internal_MffSetWindow(const void *pCtx, const MHAL_RGN_MffWindowConfig_t *pstWinCfg)
{
    const MHAL_RGN_MffDev_t *pstMffDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstMffDev, pstMffDev->pstOps, 385);
    if (!pstMffDev->pstOps->fpSetWindow)
    {
        return -1;
    }
    MHAL_RGN_INFO(386, "%px: [%2d][%d]=%d, %d, %dx%d", pCtx, pstWinCfg->u32GroupId, pstWinCfg->u32WinId, pstWinCfg->stWinCfg.u32X, pstWinCfg->stWinCfg.u32Y, pstWinCfg->stWinCfg.u32Width,
                  pstWinCfg->stWinCfg.u32Height);
    return pstMffDev->pstOps->fpSetWindow(pstMffDev, pstWinCfg);
}

static MS_S32 _MHAL_RGN_Internal_MffSetOnOff(const void *pCtx, const MHAL_RGN_MffOnOffConfig_t *pstOnOffCfg)
{
    const MHAL_RGN_MffDev_t *pstMffDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstMffDev, pstMffDev->pstOps, 394);
    if (!pstMffDev->pstOps->fpSetOnOff)
    {
        return -1;
    }
    MHAL_RGN_INFO(395, "%px: [%2d][%d]-%d", pCtx, pstOnOffCfg->u32GroupId, pstOnOffCfg->u32WinId, pstOnOffCfg->bEn);
    return pstMffDev->pstOps->fpSetOnOff(pstMffDev, pstOnOffCfg);
}

static MS_S32 _MHAL_RGN_Internal_MffSetBlockSize(const void *pCtx, const MHAL_RGN_MffBlockSizeConfig_t *pstBlockSizeCfg)
{
    const MHAL_RGN_MffDev_t *pstMffDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstMffDev, pstMffDev->pstOps, 402);
    if (!pstMffDev->pstOps->fpSetBlockSize)
    {
        return -1;
    }
    MHAL_RGN_INFO(403, "%px: [%2d][%2d]=%d", pCtx, pstBlockSizeCfg->u32GroupId, pstBlockSizeCfg->u32WinId, pstBlockSizeCfg->eBlockSize);
    return pstMffDev->pstOps->fpSetBlockSize(pstMffDev, pstBlockSizeCfg);
}

static MS_S32 _MHAL_RGN_Internal_MffSetBorder(const void *pCtx, const MHAL_RGN_MffBorderConfig_t *pstBorderCfg)
{
    const MHAL_RGN_MffDev_t *pstMffDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstMffDev, pstMffDev->pstOps, 410);
    if (!pstMffDev->pstOps->fpSetBorder)
    {
        return -1;
    }
    MHAL_RGN_INFO(411, "%px: [%2d][%2d]=%d", pCtx, pstBorderCfg->u32GroupId, pstBorderCfg->u32WinId, pstBorderCfg->u32Size);
    return pstMffDev->pstOps->fpSetBorder(pstMffDev, pstBorderCfg);
}

static MS_S32 _MHAL_RGN_Internal_MffSetInputResolution(const void *pCtx, const MHAL_RGN_ResolutionConfig_t *pstResolutionCfg)
{
    const MHAL_RGN_MffDev_t *pstMffDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstMffDev, pstMffDev->pstOps, 419);
    if (!pstMffDev->pstOps->fpSetInputResolution)
    {
        return -1;
    }
    MHAL_RGN_INFO(420, "%px: %dx%d", pCtx, pstResolutionCfg->u32Width, pstResolutionCfg->u32Height);
    return pstMffDev->pstOps->fpSetInputResolution(pstMffDev, pstResolutionCfg);
}

static MS_S32 _MHAL_RGN_Internal_IfcdSetAttr(const void *pCtx, const MHAL_RGN_IfcdAttrConfig_t *pstAttrCfg)
{
    const MHAL_RGN_IfcdDev_t *pstIfcdDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstIfcdDev, pstIfcdDev->pstOps, 484);
    if (!pstIfcdDev->pstOps->fpSetAttr)
    {
        return -1;
    }
    MHAL_RGN_INFO(485, "%px: %d, %d, %d, %d, %dx%d", pCtx, pstAttrCfg->bHalfBlock, pstAttrCfg->bBlockSplit, pstAttrCfg->bColorTransform, pstAttrCfg->ePixelFmt, pstAttrCfg->u16Width, pstAttrCfg->u16Height);
    return pstIfcdDev->pstOps->fpSetAttr(pstIfcdDev, pstAttrCfg);
}

static MS_S32 _MHAL_RGN_Internal_IfcdSetBuffer(const void *pCtx, const MHAL_RGN_IfcdBufferConfig_t *pstBufferCfg)
{
    const MHAL_RGN_IfcdDev_t *pstIfcdDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstIfcdDev, pstIfcdDev->pstOps, 493);
    if (!pstIfcdDev->pstOps->fpSetBuffer)
    {
        return -1;
    }
    MHAL_RGN_INFO(494, "%px: %lx, %lx", pCtx, pstBufferCfg->phyHeaderAddr, pstBufferCfg->phyImiAddr);
    return pstIfcdDev->pstOps->fpSetBuffer(pstIfcdDev, pstBufferCfg);
}

static MS_S32 _MHAL_RGN_Internal_IfcdSetOnOff(const void *pCtx, const MHAL_RGN_IfcdOnOffConfig_t *pstOnOffCfg)
{
    const MHAL_RGN_IfcdDev_t *pstIfcdDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstIfcdDev, pstIfcdDev->pstOps, 501);
    if (!pstIfcdDev->pstOps->fpSetOnOff)
    {
        return -1;
    }
    MHAL_RGN_INFO(502, "%px: %d", pCtx, pstOnOffCfg->bEn);
    return pstIfcdDev->pstOps->fpSetOnOff(pstIfcdDev, pstOnOffCfg);
}

MHAL_RGN_InternalApis_t g_stMhalRgnInternalApis = {
    .fpGetDebugLevel = _MHAL_RGN_Internal_GetDebugLevel,
    .fpSetDebugLevel = _MHAL_RGN_Internal_SetDebugLevel,
    .fpGetChipCapOps = _MHAL_RGN_Internal_GetChipCapOps,
    .fpCreate = _MHAL_RGN_Internal_Create,
    .fpDestory = _MHAL_RGN_Internal_Destory,
    .fpActive = _MHAL_RGN_Internal_Active,
    .fpDeactive = _MHAL_RGN_Internal_Deactive,
    .fpReset = _MHAL_RGN_Internal_Reset,
    .fpSetCmdq = _MHAL_RGN_Internal_SetCmdq,
    .fpResume = _MHAL_RGN_Internal_Resume,
    .fpSuspend = _MHAL_RGN_Internal_Suspend,
    .fpSetResolution = _MHAL_RGN_Internal_SetResolution,
    .fpProcess = _MHAL_RGN_Internal_Process,
    .fpGopSetPalette = _MHAL_RGN_Internal_GopSetPalette,
    .fpGopSetPaletteTbl = _MHAL_RGN_Internal_GopSetPaletteTbl,
    .fpGopSetBaseWindow = _MHAL_RGN_Internal_GopSetBaseWindow,
    .fpGopSetColorKey = _MHAL_RGN_Internal_GopSetColorKey,
    .fpGopSetAlphaZeroOpaque = _MHAL_RGN_Internal_GopSetAlphaZeroOpaque,
    .fpGopSetOutputFormat = _MHAL_RGN_Internal_GopSetOutputFormat,
    .fpGopSetContrast = _MHAL_RGN_Internal_GopSetContrast,
    .fpGopSetBrightness = _MHAL_RGN_Internal_GopSetBrightness,
    .fpGopSetEncMode = _MHAL_RGN_Internal_GopSetEncMode,
    .fpGopSetDmaThreahold = _MHAL_RGN_Internal_GopSetDmaThreahold,
    .fpGopGwinSetPixelFormat = _MHAL_RGN_Internal_GopGwinSetPixelFormat,
    .fpGopGwinSetPaletteIndex = _MHAL_RGN_Internal_GopGwinSetPaletteIndex,
    .fpGopGwinSetWindow = _MHAL_RGN_Internal_GopGwinSetWindow,
    .fpGopGwinSetBuffer = _MHAL_RGN_Internal_GopGwinSetBuffer,
    .fpGopGwinSetOnOff = _MHAL_RGN_Internal_GopGwinSetOnOff,
    .fpGopGwinSetAlphaType = _MHAL_RGN_Internal_GopGwinSetAlphaType,
    .fpGopSetArgb1555AlphaVal = _MHAL_RGN_Internal_GopSetArgb1555AlphaVal,
    .fpGopSetBlend = _MHAL_RGN_Internal_GopSetBlend,
    .fpMffSetPalette = _MHAL_RGN_Internal_MffSetPalette,
    .fpMffSetWindowBuffer = _MHAL_RGN_Internal_MffSetWindowBuffer,
    .fpMffCoverSetMap = _MHAL_RGN_Internal_MffCoverSetMap,
    .fpMffSetColor = _MHAL_RGN_Internal_MffSetColor,
    .fpMffSetWindow = _MHAL_RGN_Internal_MffSetWindow,
    .fpMffSetOnOff = _MHAL_RGN_Internal_MffSetOnOff,
    .fpMffSetBlock = _MHAL_RGN_Internal_MffSetBlockSize,
    .fpMffSetBorder = _MHAL_RGN_Internal_MffSetBorder,
    .fpMffSetInputResolution = _MHAL_RGN_Internal_MffSetInputResolution,
    .fpIfcdSetAttr = _MHAL_RGN_Internal_IfcdSetAttr,
    .fpIfcdSetBuffer = _MHAL_RGN_Internal_IfcdSetBuffer,
    .fpIfcdSetOnOff = _MHAL_RGN_Internal_IfcdSetOnOff,
};

void *MHAL_RGN_GetInternalApis(void)
{
    return &g_stMhalRgnInternalApis;
}
