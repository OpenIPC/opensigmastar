#include "hal_rgn_gop.h"
#include "hal_rgn_gop_sc.h"
#include "rgn_debug.h"
#include "cam_os_wrapper.h"
#include "hal_rgn_cmdq.h"
#include "rgn_macros.h"

#define HAL_RGN_GOP_SC_REG(reg) (*(volatile MS_U16 *)(0xFD000000 + ((reg) << 1)))
#define HAL_RGN_GOP_SC_ALIGN_DOWN(val) (((val) & 1) ? (((val)-1) & ~1) : (val))
#define HAL_RGN_GOP_SC_REG_BASE 0x128100
#define HAL_RGN_GOP_SC_GWIN_NUM 1

typedef enum
{
    E_HAL_GOP_NEW_GWIN_SRC_I8_PALETTE = 0,
    E_HAL_GOP_NEW_GWIN_SRC_I4_PALETTE = 1,
    E_HAL_GOP_NEW_GWIN_SRC_I2_PALETTE = 2,
    E_HAL_GOP_NEW_GWIN_SRC_ARGB1555 = 3,
    E_HAL_GOP_NEW_GWIN_SRC_ARGB4444 = 4,
    E_HAL_GOP_NEW_GWIN_SRC_RGB565 = 5,
    E_HAL_GOP_NEW_GWIN_SRC_ARGB8888 = 6,
    E_HAL_GOP_GWIN_SRC_VAL_NOTSUPPORT = 0xff,
} HAL_RGN_GOP_ScGwinSrcFormat_e;

static MS_BOOL g_bPatgenEnable = 0;
static MS_U32 g_u16PatgenAlpha = 0xff;

static void _HAL_RGN_GOP_ScDisableAllOsd(const HAL_RGN_GOP_Dev_t *pstGopDev)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;

    HAL_RGN_CMDQ_W2BMSK(0x1215a0, 0, 0x1, pstCmdq);
    HAL_RGN_CMDQ_W2BMSK(0x1216a0, 0, 0x1, pstCmdq);
    HAL_RGN_CMDQ_W2BMSK(0x1217a0, 0, 0x1, pstCmdq);
}

static void _HAL_RGN_GOP_ScSetOsdOnOff(const HAL_RGN_GOP_Dev_t *pstGopDev, MS_BOOL bEn)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;

    if (bEn)
    {
        HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32OsdRegBase, 1, 0x1, pstCmdq);
    }
    else
    {
        HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32OsdRegBase, 0, 0x1, pstCmdq);
    }
}

static void _HAL_RGN_GOP_ScWriteDoubleBuffer(const HAL_RGN_GOP_Dev_t *pstGopDev)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;

    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0xfe, 0x100, 0x100, pstCmdq);
}

static void _HAL_RGN_GOP_ScSetPatgenAlpha(const HAL_RGN_GOP_Dev_t *pstGopDev)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;

    if (g_bPatgenEnable)
    {
        HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x22, g_u16PatgenAlpha & 0xff, 0xff, pstCmdq);
    }
}

static void _HAL_RGN_GOP_ScSetPalette(HAL_RGN_GOP_Dev_t *pstGopDev, MS_U8 u8Idx)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;
    const MHAL_RGN_GopPaletteEntry_t *pstEntry = &pstGopDev->astPalette[u8Idx];

    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x14, 0x8000, 0x8000, pstCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x10, (pstEntry->u8G << 8) | pstEntry->u8B, 0xffff, pstCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x12, (pstEntry->u8A << 8) | pstEntry->u8R, 0xffff, pstCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x14, u8Idx | 0x100, 0x1ff, pstCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x14, 0, 0x100, pstCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x14, 0, 0x8000, pstCmdq);
}

static void _HAL_RGN_GOP_ScSetPaletteTbl(HAL_RGN_GOP_Dev_t *pstGopDev)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;
    MS_U16 i;

    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x14, 0x8000, 0x8000, pstCmdq);
    for (i = 0; i < 256; i++)
    {
        const MHAL_RGN_GopPaletteEntry_t *pstEntry = &pstGopDev->astPalette[i];

        HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x10, (pstEntry->u8G << 8) | pstEntry->u8B, 0xffff, pstCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x12, (pstEntry->u8A << 8) | pstEntry->u8R, 0xffff, pstCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x14, i | 0x100, 0x1ff, pstCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x14, 0, 0x100, pstCmdq);
        if (pstGopDev->stGopDev.stRgnDev.stRgnDevAttr.eTargetType == E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0)
        {
            HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x14, 0, 0x100, pstCmdq);
        }
    }
    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x14, 0, 0x8000, pstCmdq);
}

static void _HAL_RGN_GOP_ScSetColorKey(HAL_RGN_GOP_Dev_t *pstGopDev)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;
    MS_BOOL bEn = pstGopDev->stColorKey.bEn;
    MS_U8 u8R = pstGopDev->stColorKey.u8R;
    MS_U8 u8G = pstGopDev->stColorKey.u8G;
    MS_U8 u8B = pstGopDev->stColorKey.u8B;

    if (bEn)
    {
        HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x4, 0x8000, 0x8000, pstCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x2, (u8G << 8) | u8B, 0xffff, pstCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x4, u8R, 0xff, pstCmdq);
    }
    else
    {
        HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x4, 0, 0x8000, pstCmdq);
    }
}

static void _HAL_RGN_GOP_ScSetDest(HAL_RGN_GOP_Dev_t *pstGopDev)
{
    MHAL_RGN_TargetType_e eTargetType = pstGopDev->stGopDev.stRgnDev.stRgnDevAttr.eTargetType;

    if (eTargetType == E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0)
    {
        MI_U16 u16Val = pstGopDev->stDestCfg.eDestType == E_MHAL_GOP_DST_FRONT ? 0 : 0x2000;
        MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;

        HAL_RGN_CMDQ_W2BMSK(0x115040, u16Val, 0x2000, pstCmdq);
    }
}

static void _HAL_RGN_GOP_ScSetAlphaInvert(HAL_RGN_GOP_Dev_t *pstGopDev)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;

    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase, pstGopDev->bAlphaZeroOpaque ? 0x8000 : 0, 0x8000, pstCmdq);
}

static void _HAL_RGN_GOP_ScSetOutputFormat(HAL_RGN_GOP_Dev_t *pstGopDev)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;
    MS_U16 u16Val = pstGopDev->stOutputFmtCfg.eFmt == E_MHAL_GOP_OUT_FMT_RGB ? 0 : 0x400;

    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase, u16Val, 0x400, pstCmdq);
}

static void _HAL_RGN_GOP_ScSetGwinArgb1555Alpha(const HAL_RGN_GOP_Dev_t *pstGopDev, HAL_RGN_GOP_GwinInfo_t *pstGwinInfo,
                                                MHAL_RGN_GopGwinArgb1555AlpahType_e eAlphaType)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;
    MS_U16 u16Msk = eAlphaType == E_MHAL_GOP_GWIN_ARGB1555_ALPHA0 ? 0xff : 0xff00;
    MS_U8 u8AlphaVal = pstGwinInfo->au8Argb1555AlphaVal[eAlphaType];
    MS_U16 u16Val = eAlphaType == E_MHAL_GOP_GWIN_ARGB1555_ALPHA0 ? u8AlphaVal : u8AlphaVal << 8;

    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0x22, u16Val, u16Msk, pstCmdq);
}

static void _HAL_RGN_GOP_ScSetGwinSrcFmt(const HAL_RGN_GOP_Dev_t *pstGopDev, HAL_RGN_GOP_GwinInfo_t *pstGwinInfo)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;
    const HAL_RGN_GOP_ScGwinSrcFormat_e aePixelFmtMapping[8] = {
        E_HAL_GOP_NEW_GWIN_SRC_ARGB1555,   E_HAL_GOP_NEW_GWIN_SRC_ARGB4444, E_HAL_GOP_NEW_GWIN_SRC_I2_PALETTE, E_HAL_GOP_NEW_GWIN_SRC_I4_PALETTE,
        E_HAL_GOP_NEW_GWIN_SRC_I8_PALETTE, E_HAL_GOP_NEW_GWIN_SRC_RGB565,   E_HAL_GOP_NEW_GWIN_SRC_ARGB8888,   E_HAL_GOP_GWIN_SRC_VAL_NOTSUPPORT,
    };

    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0x20, (aePixelFmtMapping[pstGwinInfo->ePixelFmt] << 4) & 0xf0, 0xf0, pstCmdq);
}

static void _HAL_RGN_GOP_ScSetGwinSize(const HAL_RGN_GOP_Dev_t *pstGopDev, HAL_RGN_GOP_GwinInfo_t *pstGwinInfo)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;
    MS_U16 u16MiuBus = 16;
    MS_U16 u16Stride = pstGwinInfo->u32Stride / u16MiuBus;
    MS_U16 u16HStart = HAL_RGN_GOP_SC_ALIGN_DOWN(pstGwinInfo->stDestWinCfg.u32X);
    MS_U16 u16VStart = HAL_RGN_GOP_SC_ALIGN_DOWN(pstGwinInfo->stDestWinCfg.u32Y);
    MS_U16 u16Width = HAL_RGN_GOP_SC_ALIGN_DOWN(pstGwinInfo->stDestWinCfg.u32Width);
    MS_U16 u16Height = HAL_RGN_GOP_SC_ALIGN_DOWN(pstGwinInfo->stDestWinCfg.u32Height);
    MS_U16 u16HEnd = u16HStart + u16Width;
    MS_U16 u16VEnd = u16VStart + u16Height;

    u16HEnd = u16HEnd ? u16HEnd - 1 : 0;
    u16VEnd = u16VEnd ? u16VEnd - 1 : 0;
    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0x24, u16Width, 0xffff, pstCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0x26, u16Height, 0xffff, pstCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0x28, u16Stride & 0x7fff, 0x7fff, pstCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0x30, u16HStart, 0xffff, pstCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0x32, u16HEnd, 0xffff, pstCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0x34, u16VStart, 0xffff, pstCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0x36, u16VEnd, 0xffff, pstCmdq);
}

static void _HAL_RGN_GOP_ScSetGwinBuffer(const HAL_RGN_GOP_Dev_t *pstGopDev, HAL_RGN_GOP_GwinInfo_t *pstGwinInfo)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;
    MS_U32 u32TempVal;
    MS_U16 u16MiuBus = 16;

    u32TempVal = pstGwinInfo->phyAddr / u16MiuBus;
    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0x2a, u32TempVal & 0xffff, 0xffff, pstCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0x2c, (u32TempVal >> 16) & 0xffff, 0xffff, pstCmdq);
}

static void _HAL_RGN_GOP_ScSetGwinEnable(const HAL_RGN_GOP_Dev_t *pstGopDev, HAL_RGN_GOP_GwinInfo_t *pstGwinInfo)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;

    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0x20, pstGwinInfo->bEn ? 1 : 0, 0x1, pstCmdq);
}

static void _HAL_RGN_GOP_ScOsdEnable(const HAL_RGN_GOP_Dev_t *pstGopDev)
{
    if (pstGopDev->u8GwinEnCnt)
    {
        _HAL_RGN_GOP_ScSetOsdOnOff(pstGopDev, 1);
    }
    else
    {
        _HAL_RGN_GOP_ScSetOsdOnOff(pstGopDev, 0);
    }
}

static void _HAL_RGN_GOP_ScSetBlendMode(HAL_RGN_GOP_Dev_t *pstGopDev)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;
    MS_U16 u16Mode = pstGopDev->stBlendCfg.eBlendType == E_MHAL_GOP_BLEND_SRC_ALPHA_DEST_ALPHA         ? 0
                     : pstGopDev->stBlendCfg.eBlendType == E_MHAL_GOP_BLEND_SRC_ALPHA_PALNE_DEST_PLANE ? 0x100
                     : pstGopDev->stBlendCfg.eBlendType == E_MHAL_GOP_BLEND_SRC_DEST_ALPHA             ? 0x200
                     : pstGopDev->stBlendCfg.eBlendType == E_MHAL_GOP_BLEND_SRC_PLANE_DEST_ALPHA_PLANE ? 0x300
                                                                                                       : 0;

    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x8, u16Mode, 0x300, pstCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0xa, pstGopDev->stBlendCfg.u16PlaneAlpha, 0xffff, pstCmdq);
}

static void _HAL_RGN_GOP_ScSetGwinAlphaType(const HAL_RGN_GOP_Dev_t *pstGopDev, HAL_RGN_GOP_GwinInfo_t *pstGwinInfo)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;
    MS_U16 u16Val = pstGwinInfo->eAlphaType == E_MHAL_GOP_GWIN_ALPHA_CONSTANT ? 0 : 0x2;

    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0x20, u16Val, 0x2, pstCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0x22, pstGwinInfo->u8ConstAlphaVal, 0xff, pstCmdq);
}

static void _HAL_RGN_GOP_SetGwinPaletteIdx(const HAL_RGN_GOP_Dev_t *pstGopDev, HAL_RGN_GOP_GwinInfo_t *pstGwinInfo)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;

    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0x20, (pstGwinInfo->u8PaletteIdx << 8) & 0x3f00, 0x3f00, pstCmdq);
}

static void _HAL_RGN_GOP_ScSetBaseWindow(struct HAL_RGN_GOP_Dev_s *pstGopDev)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;
    MS_U16 u16DstWidth = pstGopDev->stBaseWindow.stDestWinCfg.u32Width;
    MS_U16 u16DstHeight = pstGopDev->stBaseWindow.stDestWinCfg.u32Height;

    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x38, u16DstWidth, 0xffff, pstCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x3a, u16DstHeight, 0xffff, pstCmdq);
}

static void _HAL_RGN_GOP_ScRegReset(const struct HAL_RGN_GOP_Dev_s *pstGopDev)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;

    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x6, 0x200, 0x200, pstCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase, 0x1000, 0x1000, pstCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase, 0, 0x100, pstCmdq);
    _HAL_RGN_GOP_ScDisableAllOsd(pstGopDev);
}

static void _HAL_RGN_GOP_ScRegSync(struct HAL_RGN_GOP_Dev_s *pstGopDev)
{
    MS_U8 i;

    _HAL_RGN_GOP_ScSetColorKey(pstGopDev);
    _HAL_RGN_GOP_ScSetBaseWindow(pstGopDev);
    _HAL_RGN_GOP_ScSetAlphaInvert(pstGopDev);
    _HAL_RGN_GOP_ScSetOutputFormat(pstGopDev);
    _HAL_RGN_GOP_ScSetBlendMode(pstGopDev);
    for (i = 0; i < pstGopDev->u8GwinNum; i++)
    {
        _HAL_RGN_GOP_ScSetGwinSrcFmt(pstGopDev, &pstGopDev->pastGwinInfo[i]);
        _HAL_RGN_GOP_ScSetGwinSize(pstGopDev, &pstGopDev->pastGwinInfo[i]);
        _HAL_RGN_GOP_ScSetGwinAlphaType(pstGopDev, &pstGopDev->pastGwinInfo[i]);
        _HAL_RGN_GOP_ScSetGwinArgb1555Alpha(pstGopDev, &pstGopDev->pastGwinInfo[i], E_MHAL_GOP_GWIN_ARGB1555_ALPHA0);
        _HAL_RGN_GOP_ScSetGwinArgb1555Alpha(pstGopDev, &pstGopDev->pastGwinInfo[i], E_MHAL_GOP_GWIN_ARGB1555_ALPHA1);
        _HAL_RGN_GOP_ScSetGwinBuffer(pstGopDev, &pstGopDev->pastGwinInfo[i]);
        _HAL_RGN_GOP_ScSetGwinEnable(pstGopDev, &pstGopDev->pastGwinInfo[i]);
    }
    _HAL_RGN_GOP_ScOsdEnable(pstGopDev);
}

static void _HAL_RGN_GOP_ScProcess(struct HAL_RGN_GOP_Dev_s *pstGopDev)
{
    if (pstGopDev->eResetMode && (pstGopDev->eResetMode & E_MHAL_RESET_MD_SRAM_SYNC) && pstGopDev->stGopOps.fpSetPaletteTbl)
    {
        _HAL_RGN_GOP_ScSetPaletteTbl(pstGopDev);
    }
    _HAL_RGN_GOP_ScSetPatgenAlpha(pstGopDev);
    _HAL_RGN_GOP_ScWriteDoubleBuffer(pstGopDev);
    RGN_DBG(RGN_DBG_GOP, 440, "");
}

static void _HAL_RGN_GOP_ScActivate(const struct HAL_RGN_GOP_Dev_s *pstGopDev)
{
    MS_U16 u16RegGopToOsdVal;

    if (pstGopDev->stGopDev.stRgnDev.stRgnDevAttr.eTargetType == E_MHAL_RGN_TARGET_TYPE_SCL)
    {
        u16RegGopToOsdVal = pstGopDev->stGopDev.stRgnDev.stRgnDevAttr.u32Id == 0   ? 0
                            : pstGopDev->stGopDev.stRgnDev.stRgnDevAttr.u32Id == 1 ? 1
                                : pstGopDev->stGopDev.stRgnDev.stRgnDevAttr.u32Id == 2 ? 2
                                                                                       : 0;
    }
    else if (pstGopDev->stGopDev.stRgnDev.stRgnDevAttr.eTargetType == E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0)
    {
        u16RegGopToOsdVal = pstGopDev->stGopDev.stRgnDev.stRgnDevAttr.u32Id == 0 ? 7 : 0;
    }
    else
    {
        u16RegGopToOsdVal = 0;
    }
    HAL_RGN_CMDQ_W2BMSK(0x12101e, u16RegGopToOsdVal << 9, 0xe00, pstGopDev->stGopDev.stRgnDev.pstRgnCmdq);
}

MS_S32 HAL_RGN_GOP_ScSetPatternGen(MS_U32 u32Id, MHAL_RGN_PatternGenConfig_t *pstPatgenCfg)
{
    if (u32Id != 0)
    {
        return -1;
    }
    if (pstPatgenCfg->bEn)
    {
        HAL_RGN_GOP_SC_REG(0x12810e) |= 0x80;
        HAL_RGN_GOP_SC_REG(0x12810e) = (HAL_RGN_GOP_SC_REG(0x12810e) & ~0x40) | ((pstPatgenCfg->u16Mode << 6) & 0x40);
        HAL_RGN_GOP_SC_REG(0x12810e) &= ~0x40;
        HAL_RGN_GOP_SC_REG(0x128122) = (HAL_RGN_GOP_SC_REG(0x128122) & 0xff00) | (pstPatgenCfg->u16ConstAlphaValue & 0xff);
    }
    else
    {
        HAL_RGN_GOP_SC_REG(0x12810e) &= ~0x80;
    }
    HAL_RGN_GOP_SC_REG(0x1281fe) |= 0x100;
    g_bPatgenEnable = pstPatgenCfg->bEn;
    g_u16PatgenAlpha = pstPatgenCfg->u16ConstAlphaValue;
    return 0;
}

MS_S32 HAL_RGN_GOP_ScSetIrq(MS_U32 u32Id, MHAL_RGN_GopIrqConfig_t *pstIrqCfg)
{
    MS_U8 u8IrqMask;

    if (u32Id != 0)
    {
        return -1;
    }
    switch (pstIrqCfg->eType)
    {
        case E_MHAL_RGN_GOP_IRQ_TYPE_VSYNC:
            u8IrqMask = pstIrqCfg->bEn ? 6 : 7;
            break;
        case E_MHAL_RGN_GOP_IRQ_TYPE_ERROR:
            u8IrqMask = pstIrqCfg->bEn ? 5 : 7;
            if (pstIrqCfg->bEn)
            {
                HAL_RGN_GOP_SC_REG(0x128100) |= 0x1;
                HAL_RGN_GOP_SC_REG(0x128100) &= ~0x1;
            }
            HAL_RGN_GOP_SC_REG(0x12817e) = (HAL_RGN_GOP_SC_REG(0x12817e) & ~0x1) | (pstIrqCfg->bEn ? 1 : 0);
            break;
        default:
            RGN_ERR(520, "Unsupport int type:%d", pstIrqCfg->eType);
            return -1;
    }
    HAL_RGN_GOP_SC_REG(0x12813c) = (HAL_RGN_GOP_SC_REG(0x12813c) & ~0x30) | ((u8IrqMask << 4) & 0x30);
    HAL_RGN_GOP_SC_REG(0x12813c) |= 0x100;
    HAL_RGN_GOP_SC_REG(0x12813c) |= 0x200;
    return 0;
}

MS_S32 HAL_RGN_GOP_ScClearIrq(MS_U32 u32Id, MHAL_RGN_GopIrqType_e eIrqType)
{
    if (u32Id != 0)
    {
        return -1;
    }
    switch (eIrqType)
    {
        case E_MHAL_RGN_GOP_IRQ_TYPE_VSYNC:
            HAL_RGN_GOP_SC_REG(0x12813c) |= 0x100;
            break;
        case E_MHAL_RGN_GOP_IRQ_TYPE_ERROR:
            HAL_RGN_GOP_SC_REG(0x12813c) |= 0x200;
            break;
        default:
            return -1;
    }
    return 0;
}

MS_S32 HAL_RGN_GOP_ScCreate(HAL_RGN_GOP_Dev_t *pstGopDev, const MHAL_RGN_DevAttr_t *pstRgnDevAttr)
{
    MS_U8 i;
    MS_U32 u32DevId = pstRgnDevAttr->u32Id;

    pstGopDev->u32GopRegBase = HAL_RGN_GOP_SC_REG_BASE;
    if (pstRgnDevAttr->eTargetType == E_MHAL_RGN_TARGET_TYPE_SCL)
    {
        pstGopDev->u32OsdRegBase = u32DevId == 0 ? 0x1215a0 : u32DevId == 1 ? 0x1216a0 : u32DevId == 2 ? 0x1217a0 : 0;
    }
    else if (pstRgnDevAttr->eTargetType == E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0)
    {
        pstGopDev->u32OsdRegBase = u32DevId == 0 ? 0x123cc0 : 0;
    }
    else
    {
        return -1;
    }
    pstGopDev->u8GwinNum = HAL_RGN_GOP_SC_GWIN_NUM;
    pstGopDev->pastGwinInfo = CamOsMemAlloc(pstGopDev->u8GwinNum * sizeof(HAL_RGN_GOP_GwinInfo_t));
    if (!pstGopDev->pastGwinInfo)
    {
        RGN_ERR(589, "Gop Win Alloc.");
        return -1;
    }
    CamOsMemset(pstGopDev->pastGwinInfo, 0, pstGopDev->u8GwinNum * sizeof(HAL_RGN_GOP_GwinInfo_t));
    for (i = 0; i < pstGopDev->u8GwinNum; i++)
    {
        pstGopDev->pastGwinInfo[i].u32GwinRegBase = HAL_RGN_GOP_SC_REG_BASE;
    }
    pstGopDev->stGopOps.fpSetBaseWindow = _HAL_RGN_GOP_ScSetBaseWindow;
    pstGopDev->stGopOps.fpSetAlphaInvert = _HAL_RGN_GOP_ScSetAlphaInvert;
    pstGopDev->stGopOps.fpSetOutputFormat = _HAL_RGN_GOP_ScSetOutputFormat;
    pstGopDev->stGopOps.fpSetDest = _HAL_RGN_GOP_ScSetDest;
    pstGopDev->stGopOps.fpSetColorKey = _HAL_RGN_GOP_ScSetColorKey;
    pstGopDev->stGopOps.fpSetBlendMode = _HAL_RGN_GOP_ScSetBlendMode;
    pstGopDev->stGopOps.fpSetPalette = _HAL_RGN_GOP_ScSetPalette;
    pstGopDev->stGopOps.fpSetPaletteTbl = _HAL_RGN_GOP_ScSetPaletteTbl;
    pstGopDev->stGopOps.fpSetGwinPaletteIdx = _HAL_RGN_GOP_SetGwinPaletteIdx;
    pstGopDev->stGopOps.fpSetGwinArgb1555Alpha = _HAL_RGN_GOP_ScSetGwinArgb1555Alpha;
    pstGopDev->stGopOps.fpSetGwinSrcFmt = _HAL_RGN_GOP_ScSetGwinSrcFmt;
    pstGopDev->stGopOps.fpSetGwinSize = _HAL_RGN_GOP_ScSetGwinSize;
    pstGopDev->stGopOps.fpSetGwinBuffer = _HAL_RGN_GOP_ScSetGwinBuffer;
    pstGopDev->stGopOps.fpSetGwinEnable = _HAL_RGN_GOP_ScSetGwinEnable;
    pstGopDev->stGopOps.fpSetGwinAlphaType = _HAL_RGN_GOP_ScSetGwinAlphaType;
    pstGopDev->stGopOps.fpSetOsdEnable = _HAL_RGN_GOP_ScOsdEnable;
    pstGopDev->stGopOps.fpRegReset = _HAL_RGN_GOP_ScRegReset;
    pstGopDev->stGopOps.fpRegSync = _HAL_RGN_GOP_ScRegSync;
    pstGopDev->stGopOps.fpProcess = _HAL_RGN_GOP_ScProcess;
    pstGopDev->stGopOps.fpActivate = _HAL_RGN_GOP_ScActivate;
    return 0;
}

void HAL_RGN_GOP_ScDestory(HAL_RGN_GOP_Dev_t *pstGopDev)
{
    CamOsMemRelease(pstGopDev->pastGwinInfo);
}
