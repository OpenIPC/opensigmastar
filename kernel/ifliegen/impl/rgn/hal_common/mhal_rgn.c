#include "cam_os_wrapper.h"
#include "hal_rgn_if.h"
#include "mhal_rgn_datatype.h"
#include "mhal_rgn_internal_datatype.h"
#include "rgn_debug.h"
#include "rgn_macros.h"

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
MS_BOOL g_bMask = 0;

MS_U32 MHAL_RGN_GetGopNumByType(MS_U32 eTargetType)
{
    MHAL_RGN_ChipCapOps_t stChipCapOps;

    CamOsMemset(&stChipCapOps, 0, sizeof(stChipCapOps));
    HAL_RGN_IF_GetChipCapOps(&stChipCapOps);
    if (stChipCapOps.fpGetGopGroupNum)
    {
        return stChipCapOps.fpGetGopGroupNum(eTargetType);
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

static MS_U32 _MHAL_RGN_InternalGetDebugLevel(void)
{
    return g_u32DebugLevel;
}

static void _MHAL_RGN_InternalSetDebugLevel(MS_U32 u32DbgLv)
{
    g_u32DebugLevel = u32DbgLv;
}

static MS_BOOL _MHAL_RGN_InternalGetMask(void)
{
    return g_bMask;
}

static void _MHAL_RGN_InternalSetMask(MS_BOOL bMask)
{
    g_bMask = bMask;
}

static MS_S32 _MHAL_RGN_InternalGetChipCapOps(MHAL_RGN_ChipCapOps_t *pstChipCapOps)
{
    return HAL_RGN_IF_GetChipCapOps(pstChipCapOps);
}

static MS_S32 _MHAL_RGN_InternalCreate(const MHAL_RGN_DevAttr_t *pstDevAttr, void **pCtx)
{
    *pCtx = HAL_RGN_IF_Create(pstDevAttr);
    MHAL_RGN_INFO(121, "(%d, %d, %d) -> %px", pstDevAttr->eDevType, pstDevAttr->eTargetType, pstDevAttr->u32Id, *pCtx);
    return *pCtx ? 0 : -1;
}

static MS_S32 _MHAL_RGN_InternalDestory(const void *pCtx)
{
    HAL_RGN_IF_Destory(pCtx);
    MHAL_RGN_INFO(128, "%px", pCtx);
    return 0;
}

static MS_S32 _MHAL_RGN_InternalActive(const void *pCtx)
{
    if (!pCtx)
    {
        RGN_ERR(134, "Dev not create");
        return -1;
    }
    MHAL_RGN_INFO(135, "%px", pCtx);
    return HAL_RGN_IF_Active(pCtx);
}

static MS_S32 _MHAL_RGN_InternalDeactive(const void *pCtx)
{
    if (!pCtx)
    {
        RGN_ERR(141, "Dev not create");
        return -1;
    }
    MHAL_RGN_INFO(142, "%px", pCtx);
    return HAL_RGN_IF_Deactive(pCtx);
}

static MS_S32 _MHAL_RGN_InternalReset(const void *pCtx)
{
    if (!pCtx)
    {
        RGN_ERR(148, "Dev not create");
        return -1;
    }
    MHAL_RGN_INFO(149, "%px", pCtx);
    return HAL_RGN_IF_Reset(pCtx);
}

static MS_S32 _MHAL_RGN_InternalSetCmdq(const void *pCtx, const MHAL_RGN_CmdqConfig_t *pstCmdqCfg)
{
    MHAL_RGN_Dev_t *pstRgnDev = (MHAL_RGN_Dev_t *)pCtx;

    if (!pstRgnDev || !pstRgnDev->pstRgnCmdq)
    {
        RGN_ERR(156, "Dev not create");
        return -1;
    }
    pstRgnDev->pstRgnCmdq->pstCmdqInf = pstCmdqCfg->pstCmdqInf;
    pstRgnDev->pstCmdBuf = pstCmdqCfg->pstCmdBuf;
    MHAL_RGN_INFO(159, "%px: %px %px", pCtx, pstCmdqCfg->pstCmdqInf, pstCmdqCfg->pstCmdBuf);
    return 0;
}

static MS_S32 _MHAL_RGN_InternalResume(const void *pCtx)
{
    const MHAL_RGN_Dev_t *pstRgnDev = pCtx;

    if (!pstRgnDev)
    {
        RGN_ERR(166, "Dev not create");
        return -1;
    }
    MHAL_RGN_INFO(167, "%px", pCtx);
    return pstRgnDev->pstOps->fpReset(pstRgnDev, 0xd);
}

static MS_S32 _MHAL_RGN_InternalSuspend(const void *pCtx)
{
    return 0;
}

static MS_S32 _MHAL_RGN_InternalSetResolution(const char *pCtx, const MHAL_RGN_ResolutionConfig_t *pstResolutionCfg)
{
    const MHAL_RGN_Dev_t *pstRgnDev = (const MHAL_RGN_Dev_t *)pCtx;

    MHAL_RGN_CHECK_DEV(pstRgnDev, pstRgnDev->pstOps, 181);
    if (!pstRgnDev->pstOps->fpSetResolution)
    {
        return -1;
    }
    MHAL_RGN_INFO(182, "%px: %dx%d", pCtx, pstResolutionCfg->u32Width, pstResolutionCfg->u32Height);
    return pstRgnDev->pstOps->fpSetResolution(pstRgnDev, pstResolutionCfg);
}

static MS_S32 _MHAL_RGN_InternalProcess(const void *pCtx)
{
    MS_S32 s32Ret;
    const MHAL_RGN_Dev_t *pstRgnDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstRgnDev, pstRgnDev->pstOps, 190);
    if (!pstRgnDev->pstOps->fpProcess)
    {
        return -1;
    }
    MHAL_RGN_INFO(191, "%px", pCtx);
    s32Ret = pstRgnDev->pstOps->fpProcess(pstRgnDev);
    if (s32Ret == -1)
    {
        RGN_ERR(195, "[%d-%d-%d] Cmd overflow!", pstRgnDev->stRgnDevAttr.eTargetType, pstRgnDev->stRgnDevAttr.u32Id, pstRgnDev->stRgnDevAttr.eDevType);
    }
    return s32Ret;
}

static MS_S32 _MHAL_RGN_InternalGopSetPalette(const void *pCtx, const MHAL_RGN_GopPaletteConfig_t *pstPaletteCfg)
{
    const MHAL_RGN_GopDev_t *pstGopDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstGopDev, pstGopDev->pstOps, 205);
    if (!pstGopDev->pstOps->fpSetPalette)
    {
        return -1;
    }
    MHAL_RGN_INFO(206, "%px: [%2x]=0x%02x%02x%02x%02x", pCtx, pstPaletteCfg->u8Idx, pstPaletteCfg->stEntry.u8A, pstPaletteCfg->stEntry.u8R, pstPaletteCfg->stEntry.u8G, pstPaletteCfg->stEntry.u8B);
    return pstGopDev->pstOps->fpSetPalette(pstGopDev, pstPaletteCfg);
}

static MS_S32 _MHAL_RGN_InternalGopSetPaletteTbl(const void *pCtx, const MHAL_RGN_GopPaletteTblConfig_t *pstPaletteTblCfg)
{
    const MHAL_RGN_GopDev_t *pstGopDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstGopDev, pstGopDev->pstOps, 215);
    if (!pstGopDev->pstOps->fpSetPaletteTbl)
    {
        return -1;
    }
    MHAL_RGN_INFO(216, "%px: %px, %d", pCtx, pstPaletteTblCfg->pstEntry, pstPaletteTblCfg->u32EntryNum);
    return pstGopDev->pstOps->fpSetPaletteTbl(pstGopDev, pstPaletteTblCfg);
}

static MS_S32 _MHAL_RGN_InternalGopSetBaseWindow(const void *pCtx, const MHAL_RGN_GopStretchWinConfig_t *pstStretchWinCfg)
{
    const MHAL_RGN_GopDev_t *pstGopDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstGopDev, pstGopDev->pstOps, 224);
    if (!pstGopDev->pstOps->fpSetBaseWindow)
    {
        return -1;
    }
    MHAL_RGN_INFO(225, "%px: (%d, %d, %dx%d)->(%d, %d, %dx%d)", pCtx, pstStretchWinCfg->stSrcWinCfg.u32X, pstStretchWinCfg->stSrcWinCfg.u32Y, pstStretchWinCfg->stSrcWinCfg.u32Width, pstStretchWinCfg->stSrcWinCfg.u32Height, pstStretchWinCfg->stDestWinCfg.u32X, pstStretchWinCfg->stDestWinCfg.u32Y, pstStretchWinCfg->stDestWinCfg.u32Width, pstStretchWinCfg->stDestWinCfg.u32Height);
    return pstGopDev->pstOps->fpSetBaseWindow(pstGopDev, pstStretchWinCfg);
}

static MS_S32 _MHAL_RGN_InternalGopSetColorKey(const void *pCtx, const MHAL_RGN_GopColorKeyConfig_t *pstColorKeyCfg)
{
    const MHAL_RGN_GopDev_t *pstGopDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstGopDev, pstGopDev->pstOps, 236);
    if (!pstGopDev->pstOps->fpSetColorKey)
    {
        return -1;
    }
    MHAL_RGN_INFO(237, "%px: %d, 0x%02x%02x%02x", pCtx, pstColorKeyCfg->bEn, pstColorKeyCfg->u8R, pstColorKeyCfg->u8G, pstColorKeyCfg->u8B);
    return pstGopDev->pstOps->fpSetColorKey(pstGopDev, pstColorKeyCfg);
}

static MS_S32 _MHAL_RGN_InternalGopSetAlphaZeroOpaque(const void *pCtx, const MHAL_RGN_GopAlphaZeroOpaqueConfig_t *pstAlphaZeroOpaqueCfg)
{
    const MHAL_RGN_GopDev_t *pstGopDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstGopDev, pstGopDev->pstOps, 246);
    if (!pstGopDev->pstOps->fpSetAlphaZeroOpaque)
    {
        return -1;
    }
    MHAL_RGN_INFO(247, "%px: %d, %d, %d", pCtx, pstAlphaZeroOpaqueCfg->ePixelFormat, pstAlphaZeroOpaqueCfg->bConstAlpha, pstAlphaZeroOpaqueCfg->bEn);
    return pstGopDev->pstOps->fpSetAlphaZeroOpaque(pstGopDev, pstAlphaZeroOpaqueCfg);
}

static MS_S32 _MHAL_RGN_InternalGopSetOutputFormat(const void *pCtx, const MHAL_RGN_GopOutputFmtConfig_t *pstFmtCfg)
{
    const MHAL_RGN_GopDev_t *pstGopDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstGopDev, pstGopDev->pstOps, 255);
    if (!pstGopDev->pstOps->fpSetOutputFormat)
    {
        return -1;
    }
    MHAL_RGN_INFO(256, "%px: %d", pCtx, pstFmtCfg->eFmt);
    return pstGopDev->pstOps->fpSetOutputFormat(pstGopDev, pstFmtCfg);
}

static MS_S32 _MHAL_RGN_InternalGopSetEncMode(const void *pCtx, const MHAL_RGN_GopEncFormatConfig_t *pstEncFmtCfg)
{
    const MHAL_RGN_GopDev_t *pstGopDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstGopDev, pstGopDev->pstOps, 263);
    if (!pstGopDev->pstOps->fpSetEncMode)
    {
        return -1;
    }
    MHAL_RGN_INFO(264, "%px: %d", pCtx, pstEncFmtCfg->eEncMode);
    return pstGopDev->pstOps->fpSetEncMode(pstGopDev, pstEncFmtCfg);
}

static MS_S32 _MHAL_RGN_InternalGopSetDest(const void *pCtx, const MHAL_RGN_GopDestConfig_t *pstDestCfg)
{
    const MHAL_RGN_GopDev_t *pstGopDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstGopDev, pstGopDev->pstOps, 271);
    if (!pstGopDev->pstOps->fpSetDest)
    {
        return -1;
    }
    MHAL_RGN_INFO(272, "%px: %d", pCtx, pstDestCfg->eDestType);
    return pstGopDev->pstOps->fpSetDest(pstGopDev, pstDestCfg);
}

static MS_S32 _MHAL_RGN_InternalGopGwinSetPixelFormat(const void *pCtx, const MHAL_RGN_GopGwinPixelFmtConfig_t *pstPixelFmtCfg)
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

static MS_S32 _MHAL_RGN_InternalGopGwinSetPaletteIndex(const void *pCtx, const MHAL_RGN_GopGwinPaletteIdxConfig_t *pstPltIdxCfg)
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

static MS_S32 _MHAL_RGN_InternalGopGwinSetWindow(const void *pCtx, const MHAL_RGN_GopGwinWinConfig_t *pstWinCfg)
{
    const MHAL_RGN_GopDev_t *pstGopDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstGopDev, pstGopDev->pstOps, 297);
    if (!pstGopDev->pstOps->fpGwinSetWindow)
    {
        return -1;
    }
    MHAL_RGN_INFO(298, "%px: [%2d]=(%d, %d, %dx%d) (%d, %d, %dx%d), %d)", pCtx, pstWinCfg->u32GwinId, pstWinCfg->stWinCfg.u32X, pstWinCfg->stWinCfg.u32Y, pstWinCfg->stWinCfg.u32Width, pstWinCfg->stWinCfg.u32Height, pstWinCfg->stDestWinCfg.u32X, pstWinCfg->stDestWinCfg.u32Y, pstWinCfg->stDestWinCfg.u32Width, pstWinCfg->stDestWinCfg.u32Height, pstWinCfg->u32Stride);
    return pstGopDev->pstOps->fpGwinSetWindow(pstGopDev, pstWinCfg);
}

static MS_S32 _MHAL_RGN_InternalGopGwinSetBuffer(const void *pCtx, const MHAL_RGN_GopGwinBufferConfig_t *pstBufferCfg)
{
    const MHAL_RGN_GopDev_t *pstGopDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstGopDev, pstGopDev->pstOps, 308);
    if (!pstGopDev->pstOps->fpGwinSetBuffer)
    {
        return -1;
    }
    MHAL_RGN_INFO(309, "%px: [%2d]=(%llx,%d)", pCtx, pstBufferCfg->u32GwinId, pstBufferCfg->phyAddr, pstBufferCfg->u16Xoffset);
    return pstGopDev->pstOps->fpGwinSetBuffer(pstGopDev, pstBufferCfg);
}

static MS_S32 _MHAL_RGN_InternalGopGwinSetOnOff(const void *pCtx, const MHAL_RGN_GopGwinOnOffConfig_t *pstOnOffCfg)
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

static MS_S32 _MHAL_RGN_InternalGopGwinSetAlphaType(const void *pCtx, const MHAL_RGN_GopGwinAlphaConfig_t *pstAlphaCfg)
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

static MS_S32 _MHAL_RGN_InternalGopSetArgb1555AlphaVal(const void *pCtx, const MHAL_RGN_GopGwinArgb1555AlphaConfig_t *pstAlphaCfg)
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

static MS_S32 _MHAL_RGN_InternalGopSetBlend(const void *pCtx, const MHAL_RGN_GopBlendConfig_t *pstBlendCfg)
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

static MS_S32 _MHAL_RGN_InternalMffSetPalette(const void *pCtx, const MHAL_RGN_MffPaletteConfig_t *pstPaletteCfg)
{
    const MHAL_RGN_MffDev_t *pstMffDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstMffDev, pstMffDev->pstOps, 352);
    if (!pstMffDev->pstOps->fpSetPalette)
    {
        return -1;
    }
    MHAL_RGN_INFO(353, "%px: [%2d] [%d]-(%02x, %02x, %02x)", pCtx, pstPaletteCfg->u8GroupId, pstPaletteCfg->u8Idx, pstPaletteCfg->stEntry.u8Y, pstPaletteCfg->stEntry.u8U, pstPaletteCfg->stEntry.u8V);
    return pstMffDev->pstOps->fpSetPalette(pstMffDev, pstPaletteCfg);
}

static MS_S32 _MHAL_RGN_InternalMffSetWindow(const void *pCtx, const MHAL_RGN_MffWindowConfig_t *pstWinCfg)
{
    const MHAL_RGN_MffDev_t *pstMffDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstMffDev, pstMffDev->pstOps, 381);
    if (!pstMffDev->pstOps->fpSetWindow)
    {
        return -1;
    }
    if (pstWinCfg->eAreaType == E_MHAL_RGN_AREA_TYPE_RECT)
    {
        MHAL_RGN_INFO(384, "%px: [%2d][%d]=%d, %d, %dx%d", pCtx, pstWinCfg->u8GroupId, pstWinCfg->u16WinId, pstWinCfg->stRect.u32X, pstWinCfg->stRect.u32Y, pstWinCfg->stRect.u32Width,
                      pstWinCfg->stRect.u32Height);
    }
    else
    {
        MHAL_RGN_INFO(390, "%px: [%2d][%d]=[%d, %d] [%d, %d] %d", pCtx, pstWinCfg->u8GroupId, pstWinCfg->u16WinId, pstWinCfg->stLine.stPointFrom.s16X,
                      pstWinCfg->stLine.stPointFrom.s16Y, pstWinCfg->stLine.stPointTo.s16X, pstWinCfg->stLine.stPointTo.s16Y, pstWinCfg->stLine.u32Width);
    }
    return pstMffDev->pstOps->fpSetWindow(pstMffDev, pstWinCfg);
}

static MS_S32 _MHAL_RGN_InternalMffDisableAllWindow(const void *pCtx, const MI_U8 u8GroupId)
{
    const MHAL_RGN_MffDev_t *pstMffDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstMffDev, pstMffDev->pstOps, 400);
    if (!pstMffDev->pstOps->fpDisableAllWindow)
    {
        return -1;
    }
    MHAL_RGN_INFO(401, "%px: %d", pCtx, u8GroupId);
    return pstMffDev->pstOps->fpDisableAllWindow(pstMffDev, u8GroupId);
}

static MS_S32 _MHAL_RGN_InternalMffSetInputResolution(const void *pCtx, const MHAL_RGN_ResolutionConfig_t *pstResolutionCfg)
{
    const MHAL_RGN_MffDev_t *pstMffDev = pCtx;

    MHAL_RGN_CHECK_DEV(pstMffDev, pstMffDev->pstOps, 408);
    if (!pstMffDev->pstOps->fpSetInputResolution)
    {
        return -1;
    }
    MHAL_RGN_INFO(409, "%px: %dx%d", pCtx, pstResolutionCfg->u32Width, pstResolutionCfg->u32Height);
    return pstMffDev->pstOps->fpSetInputResolution(pstMffDev, pstResolutionCfg);
}

MHAL_RGN_InternalApis_t g_stMhalRgnInternalApis = {
    .fpGetDebugLevel = _MHAL_RGN_InternalGetDebugLevel,
    .fpSetDebugLevel = _MHAL_RGN_InternalSetDebugLevel,
    .fpGetChipCapOps = _MHAL_RGN_InternalGetChipCapOps,
    .fpCreate = _MHAL_RGN_InternalCreate,
    .fpDestory = _MHAL_RGN_InternalDestory,
    .fpActive = _MHAL_RGN_InternalActive,
    .fpDeactive = _MHAL_RGN_InternalDeactive,
    .fpReset = _MHAL_RGN_InternalReset,
    .fpSetCmdq = _MHAL_RGN_InternalSetCmdq,
    .fpResume = _MHAL_RGN_InternalResume,
    .fpSuspend = _MHAL_RGN_InternalSuspend,
    .fpSetResolution = _MHAL_RGN_InternalSetResolution,
    .fpProcess = _MHAL_RGN_InternalProcess,
    .fpGopSetPalette = _MHAL_RGN_InternalGopSetPalette,
    .fpGopSetPaletteTbl = _MHAL_RGN_InternalGopSetPaletteTbl,
    .fpGopSetBaseWindow = _MHAL_RGN_InternalGopSetBaseWindow,
    .fpGopSetColorKey = _MHAL_RGN_InternalGopSetColorKey,
    .fpGopSetAlphaZeroOpaque = _MHAL_RGN_InternalGopSetAlphaZeroOpaque,
    .fpGopSetOutputFormat = _MHAL_RGN_InternalGopSetOutputFormat,
    .fpGopSetEncMode = _MHAL_RGN_InternalGopSetEncMode,
    .fpGopSetDest = _MHAL_RGN_InternalGopSetDest,
    .fpGopGwinSetPixelFormat = _MHAL_RGN_InternalGopGwinSetPixelFormat,
    .fpGopGwinSetPaletteIndex = _MHAL_RGN_InternalGopGwinSetPaletteIndex,
    .fpGopGwinSetWindow = _MHAL_RGN_InternalGopGwinSetWindow,
    .fpGopGwinSetBuffer = _MHAL_RGN_InternalGopGwinSetBuffer,
    .fpGopGwinSetOnOff = _MHAL_RGN_InternalGopGwinSetOnOff,
    .fpGopGwinSetAlphaType = _MHAL_RGN_InternalGopGwinSetAlphaType,
    .fpGopSetArgb1555AlphaVal = _MHAL_RGN_InternalGopSetArgb1555AlphaVal,
    .fpGopSetBlend = _MHAL_RGN_InternalGopSetBlend,
    .fpMffSetInputResolution = _MHAL_RGN_InternalMffSetInputResolution,
    .fpMffSetPalette = _MHAL_RGN_InternalMffSetPalette,
    .fpMffSetWindow = _MHAL_RGN_InternalMffSetWindow,
    .fpMffDisableAllWindow = _MHAL_RGN_InternalMffDisableAllWindow,
    .fpGetMask = _MHAL_RGN_InternalGetMask,
    .fpSetMask = _MHAL_RGN_InternalSetMask,
};

void *MHAL_RGN_GetInternalApis(void)
{
    return &g_stMhalRgnInternalApis;
}
