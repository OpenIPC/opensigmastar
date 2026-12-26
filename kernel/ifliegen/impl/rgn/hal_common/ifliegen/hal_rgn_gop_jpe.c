#include "hal_rgn_gop.h"
#include "hal_rgn_gop_jpe.h"
#include "rgn_debug.h"
#include "cam_os_wrapper.h"
#include "hal_rgn_cmdq.h"
#include "rgn_macros.h"

#define HAL_RGN_GOP_JPE_REG(reg) (*(volatile MS_U16 *)(0xFD000000 + ((reg) << 1)))
#define HAL_RGN_GOP_JPE_ALIGN_DOWN(val) (((val) & 1) ? (((val)-1) & ~1) : (val))
#define HAL_RGN_GOP_JPE_REG_BASE 0x123500
#define HAL_RGN_GOP_JPE_GWIN_NUM 8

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
} HAL_RGN_GOP_JpeGwinSrcFormat_e;

static MS_BOOL g_bPatgenEnable = 0;
static MS_U32 g_u16PatgenAlpha = 0xff;

static MS_U32 _HAL_RGN_GOP_JpeGetGwinRegBaseAddr(MS_U32 u32GopRegBase, MS_U8 u8GwinId)
{
    MS_U32 u32GwinBase;
    MS_U32 u32RegBaseShift;

    u32GwinBase = u8GwinId <= 3 ? 0x100 : 0x200;
    u32RegBaseShift = (u8GwinId == 1 || u8GwinId == 5) ? 0x20 : (u8GwinId == 2 || u8GwinId == 6) ? 0x40 : (u8GwinId == 3 || u8GwinId == 7) ? 0x60 : 0;
    return u32GopRegBase + u32GwinBase + u32RegBaseShift;
}

static void _HAL_RGN_GOP_JpeSetPatgenAlpha(const HAL_RGN_GOP_Dev_t *pstGopDev)
{
    MS_U8 i;
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;

    if (g_bPatgenEnable)
    {
        for (i = 0; i < pstGopDev->u8GwinNum; i++)
        {
            HAL_RGN_CMDQ_W2BMSK(pstGopDev->pastGwinInfo[i].u32GwinRegBase + 0x10, g_u16PatgenAlpha & 0xff, 0xff, pstCmdq);
        }
    }
}

static void _HAL_RGN_GOP_JpeSetOutputFmt(const HAL_RGN_GOP_Dev_t *pstGopDev)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;

    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase, 0x400, 0x400, pstCmdq);
}

static void _HAL_RGN_GOP_JpeSetGwinXOffset(const HAL_RGN_GOP_Dev_t *pstGopDev, const HAL_RGN_GOP_GwinInfo_t *pstGwinInfo)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;

    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0x10, (pstGwinInfo->u16XOffset << 8) & 0x3f00, 0x3f00, pstCmdq);
}

static void _HAL_RGN_GOP_JpeSetPaletteTbl(HAL_RGN_GOP_Dev_t *pstGopDev)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;
    MS_U16 i;

    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0xa, 0x8000, 0x8000, pstCmdq);
    for (i = 0; i < 256; i++)
    {
        const MHAL_RGN_GopPaletteEntry_t *pstEntry = &pstGopDev->astPalette[i];

        HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x6, (pstEntry->u8G << 8) | pstEntry->u8B, 0xffff, pstCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x8, (pstEntry->u8A << 8) | pstEntry->u8R, 0xffff, pstCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0xa, i | 0x100, 0x1ff, pstCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0xa, 0, 0x100, pstCmdq);
    }
    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0xa, 0x8000, 0x8000, pstCmdq);
}

static void _HAL_RGN_GOP_JpeSetColorKey(HAL_RGN_GOP_Dev_t *pstGopDev)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;
    MS_BOOL bEn = pstGopDev->stColorKey.bEn;
    MS_U8 u8R = pstGopDev->stColorKey.u8R;
    MS_U8 u8G = pstGopDev->stColorKey.u8G;
    MS_U8 u8B = pstGopDev->stColorKey.u8B;

    if (bEn)
    {
        HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase, 0x800, 0x800, pstCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x48, (u8G << 8) | u8B, 0xffff, pstCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x4a, u8R, 0xff, pstCmdq);
    }
    else
    {
        HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase, 0, 0x800, pstCmdq);
    }
}

static void _HAL_RGN_GOP_JpeSetBaseWindow(HAL_RGN_GOP_Dev_t *pstGopDev)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;
    MS_U16 u16Width = pstGopDev->stBaseWindow.stSrcWinCfg.u32Width;
    MS_U16 u16Height = pstGopDev->stBaseWindow.stSrcWinCfg.u32Height;

    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x60, u16Width, 0xffff, pstCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x62, u16Height, 0xffff, pstCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x64, 0, 0xffff, pstCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x68, 0, 0xffff, pstCmdq);
}

static void _HAL_RGN_GOP_JpeSetEncMode(HAL_RGN_GOP_Dev_t *pstGopDev)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;
    MS_U16 u16Val = pstGopDev->stEncFmtCfg.eEncMode == E_MHAL_GOP_ENC_MD_JPE_422 ? 1 : 0;

    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x90, u16Val << 4, 0x70, pstCmdq);
}

static void _HAL_RGN_GOP_JpeSetGwinArgb1555Alpha(const HAL_RGN_GOP_Dev_t *pstGopDev, HAL_RGN_GOP_GwinInfo_t *pstGwinInfo, MHAL_RGN_GopGwinArgb1555AlpahType_e eAlphaType)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;
    MS_U16 u16Reg = eAlphaType == E_MHAL_GOP_GWIN_ARGB1555_ALPHA0 ? 0x10 : 0x12;
    MS_U16 u16Msk = 0xff;
    MS_U8 u8AlphaVal = pstGwinInfo->au8Argb1555AlphaVal[eAlphaType];
    MS_U16 u16Val = u8AlphaVal;

    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + u16Reg, u16Val, u16Msk, pstCmdq);
}

static void _HAL_RGN_GOP_JpeSetGwinSrcFmt(const HAL_RGN_GOP_Dev_t *pstGopDev, HAL_RGN_GOP_GwinInfo_t *pstGwinInfo)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;
    const HAL_RGN_GOP_JpeGwinSrcFormat_e aePixelFmtMapping[8] = {
        E_HAL_GOP_NEW_GWIN_SRC_ARGB1555,   E_HAL_GOP_NEW_GWIN_SRC_ARGB4444,   E_HAL_GOP_NEW_GWIN_SRC_I2_PALETTE, E_HAL_GOP_NEW_GWIN_SRC_I4_PALETTE,
        E_HAL_GOP_NEW_GWIN_SRC_I8_PALETTE, E_HAL_GOP_GWIN_SRC_VAL_NOTSUPPORT, E_HAL_GOP_GWIN_SRC_VAL_NOTSUPPORT, E_HAL_GOP_GWIN_SRC_VAL_NOTSUPPORT,
    };

    if (aePixelFmtMapping[pstGwinInfo->ePixelFmt] == E_HAL_GOP_GWIN_SRC_VAL_NOTSUPPORT)
    {
        RGN_ERR(274, "pixel fmt %d is not support", pstGwinInfo->ePixelFmt);
        return;
    }
    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase, (aePixelFmtMapping[pstGwinInfo->ePixelFmt] << 4) & 0xf0, 0xf0, pstCmdq);
}

static void _HAL_RGN_GOP_JpeSetGwinPaletteIdx(const HAL_RGN_GOP_Dev_t *pstGopDev, HAL_RGN_GOP_GwinInfo_t *pstGwinInfo)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;

    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase, (pstGwinInfo->u8PaletteIdx << 8) & 0x3f00, 0x3f00, pstCmdq);
}

static void _HAL_RGN_GOP_JpeSetGwinSize(const HAL_RGN_GOP_Dev_t *pstGopDev, HAL_RGN_GOP_GwinInfo_t *pstGwinInfo)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;
    MS_U16 u16MiuBus = 16;
    MS_U16 u16HStart = HAL_RGN_GOP_JPE_ALIGN_DOWN(pstGwinInfo->stSrcWinCfg.u32X);
    MS_U16 u16VStart = HAL_RGN_GOP_JPE_ALIGN_DOWN(pstGwinInfo->stSrcWinCfg.u32Y);
    MS_U16 u16HEnd = HAL_RGN_GOP_JPE_ALIGN_DOWN(u16HStart + pstGwinInfo->stSrcWinCfg.u32Width);
    MS_U16 u16VEnd = HAL_RGN_GOP_JPE_ALIGN_DOWN(u16VStart + pstGwinInfo->stSrcWinCfg.u32Height);
    MS_U16 u16Stride = pstGwinInfo->u32Stride / u16MiuBus;

    u16HEnd = u16HEnd ? u16HEnd - 1 : 0;
    u16VEnd = u16VEnd ? u16VEnd - 1 : 0;
    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0x6, u16HStart, 0xffff, pstCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0x8, u16HEnd, 0xffff, pstCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0xa, u16VStart, 0xffff, pstCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0xc, u16VEnd, 0xffff, pstCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0xe, u16Stride & 0x7fff, 0x7fff, pstCmdq);
}

static void _HAL_RGN_GOP_JpeSetGwinBuffer(const HAL_RGN_GOP_Dev_t *pstGopDev, HAL_RGN_GOP_GwinInfo_t *pstGwinInfo)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;
    MS_U32 u32TempVal;
    MS_U16 u16MiuBus = 16;

    u32TempVal = pstGwinInfo->phyAddr / u16MiuBus;
    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0x2, u32TempVal & 0xffff, 0xffff, pstCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0x4, (u32TempVal >> 16) & 0xffff, 0xffff, pstCmdq);
    _HAL_RGN_GOP_JpeSetGwinXOffset(pstGopDev, pstGwinInfo);
}

static void _HAL_RGN_GOP_JpeSetGwinEnable(const HAL_RGN_GOP_Dev_t *pstGopDev, HAL_RGN_GOP_GwinInfo_t *pstGwinInfo)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;

    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase, pstGwinInfo->bEn ? 1 : 0, 0x1, pstCmdq);
}

static void _HAL_RGN_GOP_JpeSetGwinAlphaType(const HAL_RGN_GOP_Dev_t *pstGopDev, HAL_RGN_GOP_GwinInfo_t *pstGwinInfo)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;
    MS_U16 u16Val = pstGwinInfo->eAlphaType == E_MHAL_GOP_GWIN_ALPHA_CONSTANT ? 0 : 1;

    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase, u16Val << 1, 0x2, pstCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0x10, pstGwinInfo->u8ConstAlphaVal, 0xff, pstCmdq);
}

static void _HAL_RGN_GOP_JpeSetEncVsTrig(const HAL_RGN_GOP_Dev_t *pstGopDev)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;

    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x90, 1, 0x1, pstCmdq);
}

static void _HAL_RGN_GOP_JpeRegReset(const HAL_RGN_GOP_Dev_t *pstGopDev)
{
    MHAL_RGN_Cmdq_t *pstCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;

    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x90, 2, 0x2, pstCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x32, pstGopDev->u32DmaThrd & 0xff, 0xff, pstCmdq);
}

static void _HAL_RGN_GOP_JpeRegSync(struct HAL_RGN_GOP_Dev_s *pstGopDev)
{
    _HAL_RGN_GOP_JpeSetOutputFmt(pstGopDev);
}

static void _HAL_RGN_GOP_JpeProcess(struct HAL_RGN_GOP_Dev_s *pstGopDev)
{
    if (pstGopDev->eResetMode && (pstGopDev->eResetMode & E_MHAL_RESET_MD_SRAM_SYNC))
    {
        _HAL_RGN_GOP_JpeSetPaletteTbl(pstGopDev);
    }
    _HAL_RGN_GOP_JpeSetPatgenAlpha(pstGopDev);
    _HAL_RGN_GOP_JpeSetEncVsTrig(pstGopDev);
    RGN_DBG(RGN_DBG_GOP, 410, "");
}

MS_S32 HAL_RGN_GOP_JpeSetPatternGen(MS_U32 u32Id, MHAL_RGN_PatternGenConfig_t *pstPatgenCfg)
{
    if (u32Id != 0)
    {
        return -1;
    }
    if (pstPatgenCfg->bEn)
    {
        HAL_RGN_GOP_JPE_REG(0x12350c) |= 0x1;
        HAL_RGN_GOP_JPE_REG(0x12350c) |= 0x2;
        HAL_RGN_GOP_JPE_REG(0x12350e) = (HAL_RGN_GOP_JPE_REG(0x12350e) & ~0xffff) | pstPatgenCfg->u16Select;
    }
    else
    {
        HAL_RGN_GOP_JPE_REG(0x12350c) &= ~0x1;
    }
    g_bPatgenEnable = pstPatgenCfg->bEn;
    g_u16PatgenAlpha = pstPatgenCfg->u16ConstAlphaValue;
    return 0;
}

MS_S32 HAL_RGN_GOP_JpeCreate(HAL_RGN_GOP_Dev_t *pstGopDev, const MHAL_RGN_DevAttr_t *pstRgnDevAttr)
{
    MS_U8 i;
    MS_U32 u32DevId = pstRgnDevAttr->u32Id;

    pstGopDev->u32GopRegBase = u32DevId == 0 ? HAL_RGN_GOP_JPE_REG_BASE : 0;
    pstGopDev->u32OsdRegBase = 0;
    pstGopDev->u8GwinNum = HAL_RGN_GOP_JPE_GWIN_NUM;
    pstGopDev->pastGwinInfo = CamOsMemAlloc(pstGopDev->u8GwinNum * sizeof(HAL_RGN_GOP_GwinInfo_t));
    if (!pstGopDev->pastGwinInfo)
    {
        RGN_ERR(451, "Gop Win Alloc.");
        return -1;
    }
    CamOsMemset(pstGopDev->pastGwinInfo, 0, pstGopDev->u8GwinNum * sizeof(HAL_RGN_GOP_GwinInfo_t));
    for (i = 0; i < pstGopDev->u8GwinNum; i++)
    {
        pstGopDev->pastGwinInfo[i].u32GwinRegBase = _HAL_RGN_GOP_JpeGetGwinRegBaseAddr(pstGopDev->u32GopRegBase, i);
    }
    pstGopDev->stGopOps.fpSetBaseWindow = _HAL_RGN_GOP_JpeSetBaseWindow;
    pstGopDev->stGopOps.fpSetColorKey = _HAL_RGN_GOP_JpeSetColorKey;
    pstGopDev->stGopOps.fpSetPaletteTbl = _HAL_RGN_GOP_JpeSetPaletteTbl;
    pstGopDev->stGopOps.fpSetGwinPaletteIdx = _HAL_RGN_GOP_JpeSetGwinPaletteIdx;
    pstGopDev->stGopOps.fpSetGwinArgb1555Alpha = _HAL_RGN_GOP_JpeSetGwinArgb1555Alpha;
    pstGopDev->stGopOps.fpSetGwinSrcFmt = _HAL_RGN_GOP_JpeSetGwinSrcFmt;
    pstGopDev->stGopOps.fpSetGwinSize = _HAL_RGN_GOP_JpeSetGwinSize;
    pstGopDev->stGopOps.fpSetGwinBuffer = _HAL_RGN_GOP_JpeSetGwinBuffer;
    pstGopDev->stGopOps.fpSetGwinEnable = _HAL_RGN_GOP_JpeSetGwinEnable;
    pstGopDev->stGopOps.fpSetGwinAlphaType = _HAL_RGN_GOP_JpeSetGwinAlphaType;
    pstGopDev->stGopOps.fpSetEncMode = _HAL_RGN_GOP_JpeSetEncMode;
    pstGopDev->stGopOps.fpRegReset = _HAL_RGN_GOP_JpeRegReset;
    pstGopDev->stGopOps.fpRegSync = _HAL_RGN_GOP_JpeRegSync;
    pstGopDev->stGopOps.fpProcess = _HAL_RGN_GOP_JpeProcess;
    return 0;
}

void HAL_RGN_GOP_JpeDestory(HAL_RGN_GOP_Dev_t *pstGopDev)
{
    CamOsMemRelease(pstGopDev->pastGwinInfo);
}
