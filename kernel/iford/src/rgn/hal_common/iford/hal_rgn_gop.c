#include "hal_rgn_gop.h"
#include "../rgn_debug.h"
#include "cam_os_wrapper.h"
#include "hal_rgn_cmdq.h"

#define HAL_RGN_GOP_RIU_BASE 0xFD000000
#define HAL_RGN_GOP_REG(reg) (*(volatile MS_U16 *)(HAL_RGN_GOP_RIU_BASE + ((reg) << 1)))

#define HAL_RGN_GOP_REG_CUR_BASE 0x128100
#define HAL_RGN_GOP_REG_CUR_OSD_BASE 0x123cc0
#define HAL_RGN_GOP_REG_VENC_BASE 0x168300
#define HAL_RGN_GOP_REG_JPE_BASE 0x123500
#define HAL_RGN_GOP_REG_CUR_MUX 0x12101e
#define HAL_RGN_GOP_GWIN_NUM 4
#define HAL_RGN_GOP_PALETTE_NUM 256

typedef struct HAL_RGN_GOP_GwinInfo_s
{
    MS_U32 u32GwinRegBase;
    MS_PHYADDR phyAddr;
    MHAL_RGN_WindowConfig_t stWinCfg;
    HAL_RGN_GOP_GwinSrcFormat_e ePixelFmt;
    MS_U32 u32Stride;
    MS_U16 u16XOffset;
    MHAL_RGN_GopGwinAlphaType_e eAlphaType;
    MS_U8 u8ConstAlphaVal;
    MS_U8 au8Argb1555AlphaVal[2];
    MS_U8 u8PaletteIdx;
    MS_BOOL bEn;
} HAL_RGN_GOP_GwinInfo_t;

typedef struct HAL_RGN_GOP_Dev_s
{
    MHAL_RGN_GopDev_t stGopDev;
    MS_U32 u32GopRegBase;
    MS_U32 u32OsdRegBase;
    MHAL_RGN_GopPaletteEntry_t astPalette[256];
    MHAL_RGN_GopStretchWinConfig_t stBaseWindow;
    MHAL_RGN_GopColorKeyConfig_t stColorKey;
    MS_BOOL bAlphaZeroOpaque;
    MHAL_RGN_GopOutputFmtConfig_t stOutputFmtCfg;
    MHAL_RGN_GopEncFormatConfig_t stEncFmtCfg;
    MHAL_RGN_GopContrastConfig_t stContrastCfg;
    MHAL_RGN_GopBrightnessConfig_t stBirghtnessCfg;
    MS_U32 u32DmaThrd;
    MS_BOOL bUpdateSram;
    HAL_RGN_GOP_GwinInfo_t *pastGwinInfo;
    MS_U8 u8GwinNum;
    MS_U8 u8GwinEnCnt;
} HAL_RGN_GOP_Dev_t;

static MS_U32 au32IrqNums[E_MHAL_RGN_TARGET_TYPE_MAX][16];

static MS_U32 _HAL_RGN_GOP_GetGwinRegBaseAddr(MS_U32 u32GopRegBase, MS_U8 u8GwinId)
{
    MS_U32 u32Bank;
    MS_U32 u32Offset;

    u32Bank = u8GwinId < 4 ? 0x100 : 0x200;
    u32Offset = (u8GwinId == 1 || u8GwinId == 5) ? 0x20 : (u8GwinId == 2 || u8GwinId == 6) ? 0x40 : (u8GwinId == 3 || u8GwinId == 7) ? 0x60 : 0;
    return u32GopRegBase + u32Bank + u32Offset;
}

static inline void _HAL_RGN_GOP_GetStretchWinAlign(MHAL_RGN_GopEncMode_e eEncMode, MS_U32 *pu32WidthAlign, MS_U32 *pu32HeightAlign)
{
    switch (eEncMode)
    {
        case E_MHAL_GOP_ENC_MD_VENC_H264:
        case E_MHAL_GOP_ENC_MD_VENC_H265:
        case E_MHAL_GOP_ENC_MD_VENC_AV1:
            *pu32WidthAlign = 8;
            *pu32HeightAlign = 2;
            break;
        case E_MHAL_GOP_ENC_MD_JPE_420:
            *pu32WidthAlign = 16;
            *pu32HeightAlign = 16;
            break;
        case E_MHAL_GOP_ENC_MD_JPE_422:
            *pu32WidthAlign = 16;
            *pu32HeightAlign = 8;
            break;
        default:
            break;
    }
}

static void _HAL_RGN_GOP_DataReset(HAL_RGN_GOP_Dev_t *pstRgnGopDev)
{
    MHAL_RGN_TargetType_e eTargetType = pstRgnGopDev->stGopDev.stRgnDev.stRgnDevAttr.eTargetType;
    MS_BOOL bYuv = !(eTargetType == E_MHAL_RGN_TARGET_TYPE_DISP_UI || eTargetType == E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0
                     || eTargetType == E_MHAL_RGN_TARGET_TYPE_DISP_CUR_1);
    int i;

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
    pstRgnGopDev->bAlphaZeroOpaque = 0;
    pstRgnGopDev->stOutputFmtCfg.eFmt = bYuv ? E_MHAL_GOP_OUT_FMT_YUV : E_MHAL_GOP_OUT_FMT_RGB;
    pstRgnGopDev->stEncFmtCfg.eEncMode = E_MHAL_GOP_ENC_MD_VENC_H264;
    pstRgnGopDev->stContrastCfg.u8Gain_R = 0x10;
    pstRgnGopDev->stContrastCfg.u8Gain_G = 0x10;
    pstRgnGopDev->stContrastCfg.u8Gain_B = 0x10;
    pstRgnGopDev->stBirghtnessCfg.s16Brightness = 0;
    pstRgnGopDev->u32DmaThrd = bYuv ? 0xd0 : 0x30;
    for (i = 0; i < pstRgnGopDev->u8GwinNum; i++)
    {
        pstRgnGopDev->pastGwinInfo[i].phyAddr = 0;
        pstRgnGopDev->pastGwinInfo[i].stWinCfg.u32X = 0;
        pstRgnGopDev->pastGwinInfo[i].stWinCfg.u32Y = 0;
        pstRgnGopDev->pastGwinInfo[i].stWinCfg.u32Width = 0;
        pstRgnGopDev->pastGwinInfo[i].stWinCfg.u32Height = 0;
        pstRgnGopDev->pastGwinInfo[i].ePixelFmt = E_HAL_GOP_NEW_GWIN_SRC_ARGB1555;
        pstRgnGopDev->pastGwinInfo[i].u32Stride = 0;
        pstRgnGopDev->pastGwinInfo[i].u16XOffset = 0;
        pstRgnGopDev->pastGwinInfo[i].eAlphaType = E_MHAL_GOP_GWIN_ALPHA_CONSTANT;
        pstRgnGopDev->pastGwinInfo[i].u8ConstAlphaVal = 0xff;
        pstRgnGopDev->pastGwinInfo[i].au8Argb1555AlphaVal[0] = 0xff;
        pstRgnGopDev->pastGwinInfo[i].au8Argb1555AlphaVal[1] = 0xff;
        pstRgnGopDev->pastGwinInfo[i].bEn = 0;
    }
}

static void _HAL_RGN_GOP_WriteDoubleBuffer(const HAL_RGN_GOP_Dev_t *pstGopDev)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;

    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0xfe, 0x80, 0x80, pstRgnCmdq);
}

static void _HAL_RGN_GOP_RegResetForVenc(const HAL_RGN_GOP_Dev_t *pstRgnGopDev)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstRgnGopDev->stGopDev.stRgnDev.pstRgnCmdq;

    HAL_RGN_CMDQ_W2BMSK(pstRgnGopDev->u32GopRegBase, 1, 1, pstRgnCmdq);
    if (pstRgnGopDev->stGopDev.stRgnDev.stRgnDevAttr.eTargetType == E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0)
    {
        HAL_RGN_CMDQ_W2BMSK(0x166858, 1, 1, pstRgnCmdq);
        HAL_RGN_CMDQ_PollyRegEq(0x166862, 0, 0x1000, pstRgnCmdq);
        HAL_RGN_CMDQ_W2BMSK(0x166858, 0, 1, pstRgnCmdq);
    }
    else if (pstRgnGopDev->stGopDev.stRgnDev.stRgnDevAttr.eTargetType == E_MHAL_RGN_TARGET_TYPE_JPE)
    {
        HAL_RGN_CMDQ_W2BMSK(0x166956, 1, 1, pstRgnCmdq);
        HAL_RGN_CMDQ_PollyRegEq(0x166962, 0, 0x800, pstRgnCmdq);
        HAL_RGN_CMDQ_W2BMSK(0x166956, 0, 1, pstRgnCmdq);
    }
    HAL_RGN_CMDQ_W2BMSK(pstRgnGopDev->u32GopRegBase, 0, 1, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstRgnGopDev->u32GopRegBase, pstRgnGopDev->stOutputFmtCfg.eFmt << 10, 0x400, pstRgnCmdq);
    if (pstRgnGopDev->stGopDev.stRgnDev.stRgnDevAttr.eTargetType == E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0)
    {
        HAL_RGN_CMDQ_W2BMSK(pstRgnGopDev->u32GopRegBase + 0x90, 0xa, 0xa, pstRgnCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstRgnGopDev->u32GopRegBase + 0xfe, 0, 0x100, pstRgnCmdq);
    }
    HAL_RGN_CMDQ_W2BMSK(pstRgnGopDev->u32GopRegBase + 0x32, pstRgnGopDev->u32DmaThrd, 0xff, pstRgnCmdq);
    if (pstRgnGopDev->stGopDev.stRgnDev.stRgnDevAttr.eTargetType == E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0)
    {
        HAL_RGN_CMDQ_W2BMSK(HAL_RGN_GOP_REG_CUR_MUX, pstRgnGopDev->stGopDev.stRgnDev.stRgnDevAttr.u32Id == 0 ? 0xe00 : 0, 0xe00, pstRgnGopDev->stGopDev.stRgnDev.pstRgnCmdq);
    }
}

static void _HAL_RGN_GOP_SetPalette(const HAL_RGN_GOP_Dev_t *pstGopDev, MS_U8 u8Idx)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;

    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0xa, 0x8000, 0x8000, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x6, (pstGopDev->astPalette[u8Idx].u8G << 8) | pstGopDev->astPalette[u8Idx].u8B, 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x8, (pstGopDev->astPalette[u8Idx].u8A << 8) | pstGopDev->astPalette[u8Idx].u8R, 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0xa, u8Idx | 0x100, 0x1ff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0xa, 0, 0x100, pstRgnCmdq);
    if (pstGopDev->stGopDev.stRgnDev.stRgnDevAttr.eTargetType == E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0)
    {
        HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0xa, 0, 0x100, pstRgnCmdq);
    }
    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0xa, 0, 0x8000, pstRgnCmdq);
}

static void _HAL_RGN_GOP_SetPaletteTbl(const HAL_RGN_GOP_Dev_t *pstGopDev)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;
    MS_U16 i;

    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0xa, 0x8000, 0x8000, pstRgnCmdq);
    for (i = 0; i < HAL_RGN_GOP_PALETTE_NUM; i++)
    {
        HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x6, (pstGopDev->astPalette[i].u8G << 8) | pstGopDev->astPalette[i].u8B, 0xffff, pstRgnCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x8, (pstGopDev->astPalette[i].u8A << 8) | pstGopDev->astPalette[i].u8R, 0xffff, pstRgnCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0xa, i | 0x100, 0x1ff, pstRgnCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0xa, 0, 0x100, pstRgnCmdq);
        if (pstGopDev->stGopDev.stRgnDev.stRgnDevAttr.eTargetType == E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0)
        {
            HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0xa, 0, 0x100, pstRgnCmdq);
        }
    }
    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0xa, 0, 0x8000, pstRgnCmdq);
}

static void _HAL_RGN_GOP_SetColorKey(const HAL_RGN_GOP_Dev_t *pstGopDev)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;
    MS_U8 u8R;
    MS_U8 u8G;
    MS_U8 u8B;

    if (pstGopDev->stColorKey.bEn)
    {
        u8R = pstGopDev->stColorKey.u8R;
        u8G = pstGopDev->stColorKey.u8G;
        u8B = pstGopDev->stColorKey.u8B;
        HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase, 0x800, 0x800, pstRgnCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x48, (u8G << 8) | u8B, 0xffff, pstRgnCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x4a, u8R, 0xffff, pstRgnCmdq);
    }
    else
    {
        HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase, 0, 0x800, pstRgnCmdq);
    }
}

static void _HAL_RGN_GOP_SetBaseWindowPixelBase(const HAL_RGN_GOP_Dev_t *pstGopDev)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;
    MS_U16 u16X = pstGopDev->stBaseWindow.stSrcWinCfg.u32X;
    MS_U16 u16Y = pstGopDev->stBaseWindow.stSrcWinCfg.u32Y;
    MS_U16 u16Width = pstGopDev->stBaseWindow.stSrcWinCfg.u32Width;
    MS_U16 u16Height = pstGopDev->stBaseWindow.stSrcWinCfg.u32Height;

    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x60, u16Width, 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x62, u16Height, 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x64, u16X, 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x68, u16Y, 0xffff, pstRgnCmdq);
}

static void _HAL_RGN_GOP_SetAlphaInvert(const HAL_RGN_GOP_Dev_t *pstGopDev)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;

    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase, pstGopDev->bAlphaZeroOpaque ? 0x8000 : 0, 0x8000, pstRgnCmdq);
}

static void _HAL_RGN_GOP_SetOutputFormat(const HAL_RGN_GOP_Dev_t *pstGopDev)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;

    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase, pstGopDev->stOutputFmtCfg.eFmt == E_MHAL_GOP_OUT_FMT_RGB ? 0 : 0x400, 0x400, pstRgnCmdq);
}

static void _HAL_RGN_GOP_SetEncMode(const HAL_RGN_GOP_Dev_t *pstGopDev)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;
    MHAL_RGN_GopEncMode_e eEncMode = pstGopDev->stEncFmtCfg.eEncMode;
    MS_U16 u16Val;

    if (eEncMode == E_MHAL_GOP_ENC_MD_VENC_H264)
    {
        u16Val = 7;
    }
    else if (eEncMode == E_MHAL_GOP_ENC_MD_VENC_H265 || eEncMode == E_MHAL_GOP_ENC_MD_VENC_AV1)
    {
        u16Val = 4;
    }
    else if (eEncMode == E_MHAL_GOP_ENC_MD_JPE_422)
    {
        u16Val = 1;
    }
    else
    {
        u16Val = 0;
    }
    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x90, u16Val << 4, 0x70, pstRgnCmdq);
}

static void _HAL_RGN_GOP_SetContrast(const HAL_RGN_GOP_Dev_t *pstGopDev)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;
    MS_U8 u8Gain_R = pstGopDev->stContrastCfg.u8Gain_R;
    MS_U8 u8Gain_G = pstGopDev->stContrastCfg.u8Gain_G;
    MS_U8 u8Gain_B = pstGopDev->stContrastCfg.u8Gain_B;

    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x22, u8Gain_G << 9, 0xfe00, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x24, (u8Gain_B & 0x3f) | ((u8Gain_R & 0x3f) << 8), 0x3fff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x24, 0x8000, 0x8000, pstRgnCmdq);
}

static void _HAL_RGN_GOP_SetBrightness(const HAL_RGN_GOP_Dev_t *pstGopDev)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;
    MS_S16 s16Brightness = pstGopDev->stBirghtnessCfg.s16Brightness;

    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x22, s16Brightness < 0 ? ((s16Brightness & 0xff) | 0x100) : s16Brightness, 0x1ff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x24, 0x8000, 0x8000, pstRgnCmdq);
}

static void _HAL_RGN_GOP_SetArgb1555Alpha(const HAL_RGN_GOP_Dev_t *pstGopDev, const HAL_RGN_GOP_GwinInfo_t *pstGwinInfo, MHAL_RGN_GopGwinArgb1555AlpahType_e eAlphaType)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;
    MS_U32 u32Offset = eAlphaType == E_MHAL_GOP_GWIN_ARGB1555_ALPHA0 ? 0x10 : 0x12;

    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + u32Offset, pstGwinInfo->au8Argb1555AlphaVal[eAlphaType], 0xff, pstRgnCmdq);
}

static void _HAL_RGN_GOP_SetGwinSrcFmt(const HAL_RGN_GOP_Dev_t *pstGopDev, const HAL_RGN_GOP_GwinInfo_t *pstGwinInfo)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;

    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase, pstGwinInfo->ePixelFmt << 4, 0xf0, pstRgnCmdq);
}

static void _HAL_RGN_GOP_SetGwinPaletteIdx(const HAL_RGN_GOP_Dev_t *pstGopDev, const HAL_RGN_GOP_GwinInfo_t *pstGwinInfo)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;

    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase, pstGwinInfo->u8PaletteIdx << 8, 0x3f00, pstRgnCmdq);
}

static void _HAL_RGN_GOP_SetGwinSizePixelBase(const HAL_RGN_GOP_Dev_t *pstGopDev, const HAL_RGN_GOP_GwinInfo_t *pstGwinInfo)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;
    MS_U16 u16XStart = pstGwinInfo->stWinCfg.u32X;
    MS_U16 u16YStart = pstGwinInfo->stWinCfg.u32Y;
    MS_U16 u16XEnd = u16XStart + pstGwinInfo->stWinCfg.u32Width;
    MS_U16 u16YEnd = u16YStart + pstGwinInfo->stWinCfg.u32Height;
    MS_U16 u16Stride = pstGwinInfo->u32Stride >> 4;

    if (u16XEnd)
    {
        u16XEnd--;
    }
    if (u16YEnd)
    {
        u16YEnd--;
    }
    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0x6, u16XStart, 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0x8, u16XEnd, 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0xa, u16YStart, 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0xc, u16YEnd, 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0xe, u16Stride, 0x7fff, pstRgnCmdq);
}

static void _HAL_RGN_GOP_SetGwinBuffer(const HAL_RGN_GOP_Dev_t *pstGopDev, const HAL_RGN_GOP_GwinInfo_t *pstGwinInfo)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;
    MS_U32 u32Addr = pstGwinInfo->phyAddr >> 4;

    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0x2, u32Addr & 0xffff, 0xffff, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0x4, u32Addr >> 16, 0xffff, pstRgnCmdq);
}

static void _HAL_RGN_GOP_EnableGwin(const HAL_RGN_GOP_Dev_t *pstGopDev, const HAL_RGN_GOP_GwinInfo_t *pstGwinInfo)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;

    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase, pstGwinInfo->bEn ? 1 : 0, 1, pstRgnCmdq);
}

static void _HAL_RGN_GOP_SetAlphaBlendingPixelBase(const HAL_RGN_GOP_Dev_t *pstGopDev, const HAL_RGN_GOP_GwinInfo_t *pstGwinInfo)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;

    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase, pstGwinInfo->eAlphaType == E_MHAL_GOP_GWIN_ALPHA_CONSTANT ? 0 : 2, 2, pstRgnCmdq);
    HAL_RGN_CMDQ_W2BMSK(pstGwinInfo->u32GwinRegBase + 0x10, pstGwinInfo->u8ConstAlphaVal, 0xff, pstRgnCmdq);
}

static void _HAL_RGN_GOP_OsdEnable(const HAL_RGN_GOP_Dev_t *pstGopDev)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;

    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32OsdRegBase, pstGopDev->u8GwinEnCnt ? 1 : 0, 1, pstRgnCmdq);
}

static void _HAL_RGN_GOP_SetEncVsTrig(const HAL_RGN_GOP_Dev_t *pstGopDev)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstGopDev->stGopDev.stRgnDev.pstRgnCmdq;

    HAL_RGN_CMDQ_W2BMSK(pstGopDev->u32GopRegBase + 0x90, 0x1, 0x1, pstRgnCmdq);
}

MS_S32 HAL_RGN_GOP_SetPalette(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopPaletteConfig_t *pstPaletteCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = (HAL_RGN_GOP_Dev_t *)pstRgnGopDev;

    pstGopDev->astPalette[pstPaletteCfg->u8Idx].u8A = pstPaletteCfg->stEntry.u8A;
    pstGopDev->astPalette[pstPaletteCfg->u8Idx].u8R = pstPaletteCfg->stEntry.u8R;
    pstGopDev->astPalette[pstPaletteCfg->u8Idx].u8G = pstPaletteCfg->stEntry.u8G;
    pstGopDev->astPalette[pstPaletteCfg->u8Idx].u8B = pstPaletteCfg->stEntry.u8B;
    _HAL_RGN_GOP_SetPalette(pstGopDev, pstPaletteCfg->u8Idx);
    RGN_DBG(RGN_DBG_GOP, 736, "%d, (%x, %x, %x, %x)", pstPaletteCfg->u8Idx, pstPaletteCfg->stEntry.u8A, pstPaletteCfg->stEntry.u8R, pstPaletteCfg->stEntry.u8G,
            pstPaletteCfg->stEntry.u8B);
    return 0;
}

MS_S32 HAL_RGN_GOP_SetPaletteTbl(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopPaletteTblConfig_t *pstPaletteTblCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = (HAL_RGN_GOP_Dev_t *)pstRgnGopDev;

    if (pstPaletteTblCfg->u32EntryNum > HAL_RGN_GOP_PALETTE_NUM)
    {
        RGN_ERR(744, "Palette entry num out of range");
        return -1;
    }
    CamOsMemcpy(pstGopDev->astPalette, pstPaletteTblCfg->pstEntry, pstPaletteTblCfg->u32EntryNum * sizeof(MHAL_RGN_GopPaletteEntry_t));
    pstGopDev->bUpdateSram = 1;
    RGN_DBG(RGN_DBG_GOP, 748, "%d, %px", pstPaletteTblCfg->u32EntryNum, pstPaletteTblCfg->pstEntry);
    return 0;
}

MS_S32 HAL_RGN_GOP_SetColorKey(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopColorKeyConfig_t *pstColorKeyCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = (HAL_RGN_GOP_Dev_t *)pstRgnGopDev;

    pstGopDev->stColorKey = *pstColorKeyCfg;
    _HAL_RGN_GOP_SetColorKey(pstGopDev);
    RGN_DBG(RGN_DBG_GOP, 757, "%d, (%d, %d, %d)", pstColorKeyCfg->bEn, pstColorKeyCfg->u8R, pstColorKeyCfg->u8G, pstColorKeyCfg->u8B);
    return 0;
}

MS_S32 HAL_RGN_GOP_SetBaseWindowForVencJpe(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopStretchWinConfig_t *pstStretchWinCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = (HAL_RGN_GOP_Dev_t *)pstRgnGopDev;
    MS_U32 u32WidthAlign = 0;
    MS_U32 u32HeightAlign = 0;

    _HAL_RGN_GOP_GetStretchWinAlign(pstGopDev->stEncFmtCfg.eEncMode, &u32WidthAlign, &u32HeightAlign);
    pstGopDev->stBaseWindow.stSrcWinCfg.u32X = pstStretchWinCfg->stSrcWinCfg.u32X;
    pstGopDev->stBaseWindow.stSrcWinCfg.u32Y = pstStretchWinCfg->stSrcWinCfg.u32Y;
    pstGopDev->stBaseWindow.stSrcWinCfg.u32Width = (pstStretchWinCfg->stSrcWinCfg.u32Width & (u32WidthAlign - 1))
                                                       ? ((pstStretchWinCfg->stSrcWinCfg.u32Width + u32WidthAlign - 1) & ~(u32WidthAlign - 1))
                                                       : pstStretchWinCfg->stSrcWinCfg.u32Width;
    pstGopDev->stBaseWindow.stSrcWinCfg.u32Height = (pstStretchWinCfg->stSrcWinCfg.u32Height & (u32HeightAlign - 1))
                                                        ? ((pstStretchWinCfg->stSrcWinCfg.u32Height + u32HeightAlign - 1) & ~(u32HeightAlign - 1))
                                                        : pstStretchWinCfg->stSrcWinCfg.u32Height;
    _HAL_RGN_GOP_SetBaseWindowPixelBase(pstGopDev);
    RGN_DBG(RGN_DBG_GOP, 776, "Src - (%d, %d, %d, %d)", pstStretchWinCfg->stSrcWinCfg.u32X, pstStretchWinCfg->stSrcWinCfg.u32Y, pstStretchWinCfg->stSrcWinCfg.u32Width,
            pstStretchWinCfg->stSrcWinCfg.u32Height);
    return 0;
}

MS_S32 HAL_RGN_GOP_SetBaseWindow(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopStretchWinConfig_t *pstStretchWinCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = (HAL_RGN_GOP_Dev_t *)pstRgnGopDev;

    pstGopDev->stBaseWindow.stSrcWinCfg.u32X = pstStretchWinCfg->stSrcWinCfg.u32X;
    pstGopDev->stBaseWindow.stSrcWinCfg.u32Y = pstStretchWinCfg->stSrcWinCfg.u32Y;
    pstGopDev->stBaseWindow.stSrcWinCfg.u32Width = pstStretchWinCfg->stSrcWinCfg.u32Width;
    pstGopDev->stBaseWindow.stSrcWinCfg.u32Height = pstStretchWinCfg->stSrcWinCfg.u32Height;
    _HAL_RGN_GOP_SetBaseWindowPixelBase(pstGopDev);
    RGN_DBG(RGN_DBG_GOP, 789, "Src - (%d, %d, %d, %d)", pstStretchWinCfg->stSrcWinCfg.u32X, pstStretchWinCfg->stSrcWinCfg.u32Y, pstStretchWinCfg->stSrcWinCfg.u32Width,
            pstStretchWinCfg->stSrcWinCfg.u32Height);
    return 0;
}

MS_S32 HAL_RGN_GOP_SetAlphaZeroOpaque(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopAlphaZeroOpaqueConfig_t *pstAlphaZeroOpaqueCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = (HAL_RGN_GOP_Dev_t *)pstRgnGopDev;

    pstGopDev->bAlphaZeroOpaque = pstAlphaZeroOpaqueCfg->bEn;
    _HAL_RGN_GOP_SetAlphaInvert(pstGopDev);
    RGN_DBG(RGN_DBG_GOP, 799, "%d, %d, %d", pstAlphaZeroOpaqueCfg->ePixelFormat, pstAlphaZeroOpaqueCfg->bConstAlpha, pstAlphaZeroOpaqueCfg->bEn);
    return 0;
}

MS_S32 HAL_RGN_GOP_SetOutputFormat(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopOutputFmtConfig_t *pstFmtCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = (HAL_RGN_GOP_Dev_t *)pstRgnGopDev;

    pstGopDev->stOutputFmtCfg = *pstFmtCfg;
    _HAL_RGN_GOP_SetOutputFormat(pstGopDev);
    RGN_DBG(RGN_DBG_GOP, 809, "%d", pstFmtCfg->eFmt);
    return 0;
}

MS_S32 HAL_RGN_GOP_SetEncMode(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopEncFormatConfig_t *pstEncFmtCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = (HAL_RGN_GOP_Dev_t *)pstRgnGopDev;

    pstGopDev->stEncFmtCfg = *pstEncFmtCfg;
    _HAL_RGN_GOP_SetEncMode(pstGopDev);
    RGN_DBG(RGN_DBG_GOP, 817, "%d", pstEncFmtCfg->eEncMode);
    return 0;
}

MS_S32 HAL_RGN_GOP_SetContrast(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopContrastConfig_t *pstContrastCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = (HAL_RGN_GOP_Dev_t *)pstRgnGopDev;

    pstGopDev->stContrastCfg = *pstContrastCfg;
    _HAL_RGN_GOP_SetContrast(pstGopDev);
    RGN_DBG(RGN_DBG_GOP, 826, "%d, %d, %d", pstContrastCfg->u8Gain_B, pstContrastCfg->u8Gain_G, pstContrastCfg->u8Gain_B);
    return 0;
}

MS_S32 HAL_RGN_GOP_SetBrightness(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopBrightnessConfig_t *pstBirghtnessCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = (HAL_RGN_GOP_Dev_t *)pstRgnGopDev;

    pstGopDev->stBirghtnessCfg = *pstBirghtnessCfg;
    _HAL_RGN_GOP_SetBrightness(pstGopDev);
    RGN_DBG(RGN_DBG_GOP, 835, "%d", pstBirghtnessCfg->s16Brightness);
    return 0;
}

MS_S32 HAL_RGN_GOP_SetArgb1555AlphaVal(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopGwinArgb1555AlphaConfig_t *pstAlphaCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = (HAL_RGN_GOP_Dev_t *)pstRgnGopDev;

    if (pstAlphaCfg->u32GwinId >= pstGopDev->u8GwinNum)
    {
        RGN_ERR(842, "gwin %d out of range.", pstAlphaCfg->u32GwinId);
        return -1;
    }
    if (pstAlphaCfg->eAlphaType >= E_MHAL_GOP_GWIN_ARGB1555_ALPHA_MAX)
    {
        RGN_ERR(0x34c, "alpha type %d out of range", pstAlphaCfg->eAlphaType);
        return -1;
    }
    pstGopDev->pastGwinInfo[pstAlphaCfg->u32GwinId].au8Argb1555AlphaVal[pstAlphaCfg->eAlphaType] = pstAlphaCfg->u8AlphaVal;
    _HAL_RGN_GOP_SetArgb1555Alpha(pstGopDev, &pstGopDev->pastGwinInfo[pstAlphaCfg->u32GwinId], pstAlphaCfg->eAlphaType);
    RGN_DBG(RGN_DBG_GOP, 849, "[%d][%d] - %d", pstAlphaCfg->u32GwinId, pstAlphaCfg->eAlphaType, pstAlphaCfg->u8AlphaVal);
    return 0;
}

MS_S32 HAL_RGN_GOP_GwinSetPixelFormatForVenc(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopGwinPixelFmtConfig_t *pstPixelFmtCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = (HAL_RGN_GOP_Dev_t *)pstRgnGopDev;
    HAL_RGN_GOP_GwinSrcFormat_e aeFmt[] = {
        E_HAL_GOP_NEW_GWIN_SRC_ARGB1555, E_HAL_GOP_NEW_GWIN_SRC_ARGB4444, E_HAL_GOP_NEW_GWIN_SRC_I2_PALETTE, E_HAL_GOP_NEW_GWIN_SRC_I4_PALETTE,
        E_HAL_GOP_NEW_GWIN_SRC_I8_PALETTE, E_HAL_GOP_GWIN_SRC_VAL_NOTSUPPORT, E_HAL_GOP_GWIN_SRC_VAL_NOTSUPPORT, E_HAL_GOP_GWIN_SRC_VAL_NOTSUPPORT,
    };

    if (pstPixelFmtCfg->u32GwinId >= pstGopDev->u8GwinNum)
    {
        RGN_ERR(866, "gwin %d out of range.", pstPixelFmtCfg->u32GwinId);
        return -1;
    }
    if (pstPixelFmtCfg->ePixelFormat >= E_MHAL_GOP_PIXEL_FORMAT_MAX)
    {
        RGN_ERR(0x364, "pixel fmt %d out of range", pstPixelFmtCfg->ePixelFormat);
        return -1;
    }
    if (aeFmt[pstPixelFmtCfg->ePixelFormat] == E_HAL_GOP_GWIN_SRC_VAL_NOTSUPPORT)
    {
        RGN_ERR(0x366, "pixel fmt %d is not support", pstPixelFmtCfg->ePixelFormat);
        return -1;
    }
    pstGopDev->pastGwinInfo[pstPixelFmtCfg->u32GwinId].ePixelFmt = aeFmt[pstPixelFmtCfg->ePixelFormat];
    _HAL_RGN_GOP_SetGwinSrcFmt(pstGopDev, &pstGopDev->pastGwinInfo[pstPixelFmtCfg->u32GwinId]);
    RGN_DBG(RGN_DBG_GOP, 874, "[%d] - %d", pstPixelFmtCfg->u32GwinId, pstPixelFmtCfg->ePixelFormat);
    return 0;
}

MS_S32 HAL_RGN_GOP_GwinSetPixelFormat(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopGwinPixelFmtConfig_t *pstPixelFmtCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = (HAL_RGN_GOP_Dev_t *)pstRgnGopDev;
    HAL_RGN_GOP_GwinSrcFormat_e aeFmt[] = {
        E_HAL_GOP_NEW_GWIN_SRC_ARGB1555, E_HAL_GOP_NEW_GWIN_SRC_ARGB4444, E_HAL_GOP_NEW_GWIN_SRC_I2_PALETTE, E_HAL_GOP_NEW_GWIN_SRC_I4_PALETTE,
        E_HAL_GOP_NEW_GWIN_SRC_I8_PALETTE, E_HAL_GOP_NEW_GWIN_SRC_RGB565, E_HAL_GOP_NEW_GWIN_SRC_ARGB8888, E_HAL_GOP_GWIN_SRC_VAL_NOTSUPPORT,
    };

    if (pstPixelFmtCfg->u32GwinId >= pstGopDev->u8GwinNum)
    {
        RGN_ERR(891, "gwin %d out of range.", pstPixelFmtCfg->u32GwinId);
        return -1;
    }
    if (pstPixelFmtCfg->ePixelFormat >= E_MHAL_GOP_PIXEL_FORMAT_MAX)
    {
        RGN_ERR(0x37d, "pixel fmt %d out of range", pstPixelFmtCfg->ePixelFormat);
        return -1;
    }
    if (aeFmt[pstPixelFmtCfg->ePixelFormat] == E_HAL_GOP_GWIN_SRC_VAL_NOTSUPPORT)
    {
        RGN_ERR(0x37f, "pixel fmt %d is not support", pstPixelFmtCfg->ePixelFormat);
        return -1;
    }
    pstGopDev->pastGwinInfo[pstPixelFmtCfg->u32GwinId].ePixelFmt = aeFmt[pstPixelFmtCfg->ePixelFormat];
    _HAL_RGN_GOP_SetGwinSrcFmt(pstGopDev, &pstGopDev->pastGwinInfo[pstPixelFmtCfg->u32GwinId]);
    RGN_DBG(RGN_DBG_GOP, 899, "[%d] - %d", pstPixelFmtCfg->u32GwinId, pstPixelFmtCfg->ePixelFormat);
    return 0;
}

MS_S32 HAL_RGN_GOP_GwinSetPaletteIdx(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopGwinPaletteIdxConfig_t *pstPltIdxCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = (HAL_RGN_GOP_Dev_t *)pstRgnGopDev;

    if (pstPltIdxCfg->u32GwinId >= pstGopDev->u8GwinNum)
    {
        RGN_ERR(906, "gwin %d out of range.", pstPltIdxCfg->u32GwinId);
        return -1;
    }
    pstGopDev->pastGwinInfo[pstPltIdxCfg->u32GwinId].u8PaletteIdx = pstPltIdxCfg->u8PaletteIdx;
    _HAL_RGN_GOP_SetGwinPaletteIdx(pstGopDev, &pstGopDev->pastGwinInfo[pstPltIdxCfg->u32GwinId]);
    RGN_DBG(RGN_DBG_GOP, 911, "[%d] - %d", pstPltIdxCfg->u32GwinId, pstPltIdxCfg->u8PaletteIdx);
    return 0;
}

MS_S32 HAL_RGN_GOP_GwinSetWindow(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopGwinWinConfig_t *pstWinCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = (HAL_RGN_GOP_Dev_t *)pstRgnGopDev;

    if (pstWinCfg->u32GwinId >= pstGopDev->u8GwinNum)
    {
        RGN_ERR(917, "gwin %d out of range.", pstWinCfg->u32GwinId);
        return -1;
    }
    pstGopDev->pastGwinInfo[pstWinCfg->u32GwinId].stWinCfg = pstWinCfg->stWinCfg;
    pstGopDev->pastGwinInfo[pstWinCfg->u32GwinId].u32Stride = pstWinCfg->u32Stride;
    _HAL_RGN_GOP_SetGwinSizePixelBase(pstGopDev, &pstGopDev->pastGwinInfo[pstWinCfg->u32GwinId]);
    RGN_DBG(RGN_DBG_GOP, 922, "[%d] - (%d, %d, %d, %d), %d", pstWinCfg->u32GwinId, pstWinCfg->stWinCfg.u32X, pstWinCfg->stWinCfg.u32Y, pstWinCfg->stWinCfg.u32Width,
            pstWinCfg->stWinCfg.u32Height, pstWinCfg->u32Stride);
    return 0;
}

MS_S32 HAL_RGN_GOP_GwinSetWindowForVencJpe(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopGwinWinConfig_t *pstWinCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = (HAL_RGN_GOP_Dev_t *)pstRgnGopDev;

    if (pstWinCfg->u32GwinId >= pstGopDev->u8GwinNum)
    {
        RGN_ERR(931, "gwin %d out of range.", pstWinCfg->u32GwinId);
        return -1;
    }
    pstGopDev->pastGwinInfo[pstWinCfg->u32GwinId].stWinCfg.u32X = pstWinCfg->stWinCfg.u32X & ~1;
    pstGopDev->pastGwinInfo[pstWinCfg->u32GwinId].stWinCfg.u32Y = pstWinCfg->stWinCfg.u32Y & ~1;
    pstGopDev->pastGwinInfo[pstWinCfg->u32GwinId].stWinCfg.u32Width = pstWinCfg->stWinCfg.u32Width & ~1;
    pstGopDev->pastGwinInfo[pstWinCfg->u32GwinId].stWinCfg.u32Height = pstWinCfg->stWinCfg.u32Height & ~1;
    pstGopDev->pastGwinInfo[pstWinCfg->u32GwinId].u32Stride = pstWinCfg->u32Stride;
    _HAL_RGN_GOP_SetGwinSizePixelBase(pstGopDev, &pstGopDev->pastGwinInfo[pstWinCfg->u32GwinId]);
    RGN_DBG(RGN_DBG_GOP, 939, "[%d] - (%d, %d, %d, %d), %d", pstWinCfg->u32GwinId, pstWinCfg->stWinCfg.u32X, pstWinCfg->stWinCfg.u32Y, pstWinCfg->stWinCfg.u32Width,
            pstWinCfg->stWinCfg.u32Height, pstWinCfg->u32Stride);
    return 0;
}

MS_S32 HAL_RGN_GOP_GwinSetBuffer(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopGwinBufferConfig_t *pstBufferCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = (HAL_RGN_GOP_Dev_t *)pstRgnGopDev;

    if (pstBufferCfg->u32GwinId >= pstGopDev->u8GwinNum)
    {
        RGN_ERR(948, "gwin %d out of range.", pstBufferCfg->u32GwinId);
        return -1;
    }
    pstGopDev->pastGwinInfo[pstBufferCfg->u32GwinId].phyAddr = pstBufferCfg->phyAddr;
    pstGopDev->pastGwinInfo[pstBufferCfg->u32GwinId].u16XOffset = pstBufferCfg->u16Xoffset;
    _HAL_RGN_GOP_SetGwinBuffer(pstGopDev, &pstGopDev->pastGwinInfo[pstBufferCfg->u32GwinId]);
    RGN_DBG(RGN_DBG_GOP, 954, "[%d] - %llx, %d", pstBufferCfg->u32GwinId, pstBufferCfg->phyAddr, pstBufferCfg->u16Xoffset);
    return 0;
}

MS_S32 HAL_RGN_GOP_GwinSetBufferForVenc(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopGwinBufferConfig_t *pstBufferCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = (HAL_RGN_GOP_Dev_t *)pstRgnGopDev;

    if (pstBufferCfg->u32GwinId >= pstGopDev->u8GwinNum)
    {
        RGN_ERR(961, "gwin %d out of range.", pstBufferCfg->u32GwinId);
        return -1;
    }
    pstGopDev->pastGwinInfo[pstBufferCfg->u32GwinId].phyAddr = pstBufferCfg->phyAddr;
    _HAL_RGN_GOP_SetGwinBuffer(pstGopDev, &pstGopDev->pastGwinInfo[pstBufferCfg->u32GwinId]);
    RGN_DBG(RGN_DBG_GOP, 965, "[%d] - %llx, %d", pstBufferCfg->u32GwinId, pstBufferCfg->phyAddr, pstBufferCfg->u16Xoffset);
    return 0;
}

MS_S32 HAL_RGN_GOP_GwinSetOnOffForScl(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopGwinOnOffConfig_t *pstOnOffCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = (HAL_RGN_GOP_Dev_t *)pstRgnGopDev;

    if (pstOnOffCfg->u32GwinId >= pstGopDev->u8GwinNum)
    {
        RGN_ERR(972, "gwin %d out of range.", pstOnOffCfg->u32GwinId);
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
    _HAL_RGN_GOP_EnableGwin(pstGopDev, &pstGopDev->pastGwinInfo[pstOnOffCfg->u32GwinId]);
    _HAL_RGN_GOP_OsdEnable(pstGopDev);
    RGN_DBG(RGN_DBG_GOP, 985, "[%d] - %d / %d", pstOnOffCfg->u32GwinId, pstOnOffCfg->bEn, pstGopDev->u8GwinEnCnt);
    return 0;
}

MS_S32 HAL_RGN_GOP_GwinSetOnOff(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopGwinOnOffConfig_t *pstOnOffCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = (HAL_RGN_GOP_Dev_t *)pstRgnGopDev;

    if (pstOnOffCfg->u32GwinId >= pstGopDev->u8GwinNum)
    {
        RGN_ERR(991, "gwin %d out of range.", pstOnOffCfg->u32GwinId);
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
    _HAL_RGN_GOP_EnableGwin(pstGopDev, &pstGopDev->pastGwinInfo[pstOnOffCfg->u32GwinId]);
    RGN_DBG(RGN_DBG_GOP, 1003, "[%d] - %d", pstOnOffCfg->u32GwinId, pstOnOffCfg->bEn);
    return 0;
}

MS_S32 HAL_RGN_GOP_GwinSetAlphaType(const MHAL_RGN_GopDev_t *pstRgnGopDev, const MHAL_RGN_GopGwinAlphaConfig_t *pstAlphaCfg)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = (HAL_RGN_GOP_Dev_t *)pstRgnGopDev;

    if (pstAlphaCfg->u32GwinId >= pstGopDev->u8GwinNum)
    {
        RGN_ERR(1010, "gwin %d out of range.", pstAlphaCfg->u32GwinId);
        return -1;
    }
    pstGopDev->pastGwinInfo[pstAlphaCfg->u32GwinId].eAlphaType = pstAlphaCfg->eAlphaType;
    pstGopDev->pastGwinInfo[pstAlphaCfg->u32GwinId].u8ConstAlphaVal = pstAlphaCfg->u8ConstAlphaVal;
    _HAL_RGN_GOP_SetAlphaBlendingPixelBase(pstGopDev, &pstGopDev->pastGwinInfo[pstAlphaCfg->u32GwinId]);
    RGN_DBG(RGN_DBG_GOP, 1015, "[%d] - %d, %d", pstAlphaCfg->u32GwinId, pstAlphaCfg->eAlphaType, pstAlphaCfg->u8ConstAlphaVal);
    return 0;
}

MS_S32 HAL_RGN_GOP_Reset(const MHAL_RGN_Dev_t *pstRgnDev, MHAL_RGN_ResetMode_e eRstMode)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = (HAL_RGN_GOP_Dev_t *)pstRgnDev;
    MS_U32 i;

    if (eRstMode & E_MHAL_RESET_MD_SW_INIT)
    {
        _HAL_RGN_GOP_DataReset(pstGopDev);
        RGN_DBG(RGN_DBG_GOP, 1027, "SW_INIT");
    }
    if (eRstMode & E_MHAL_RESET_MD_HW_INIT)
    {
        _HAL_RGN_GOP_RegResetForVenc(pstGopDev);
        RGN_DBG(RGN_DBG_GOP, 1032, "HW_INIT");
    }
    if (eRstMode & E_MHAL_RESET_MD_REG_SYNC)
    {
        _HAL_RGN_GOP_SetColorKey(pstGopDev);
        _HAL_RGN_GOP_SetBaseWindowPixelBase(pstGopDev);
        _HAL_RGN_GOP_SetAlphaInvert(pstGopDev);
        _HAL_RGN_GOP_SetOutputFormat(pstGopDev);
        _HAL_RGN_GOP_SetBrightness(pstGopDev);
        _HAL_RGN_GOP_SetContrast(pstGopDev);
        for (i = 0; i < pstGopDev->u8GwinNum; i++)
        {
            _HAL_RGN_GOP_SetGwinSrcFmt(pstGopDev, &pstGopDev->pastGwinInfo[i]);
            _HAL_RGN_GOP_SetGwinSizePixelBase(pstGopDev, &pstGopDev->pastGwinInfo[i]);
            _HAL_RGN_GOP_SetAlphaBlendingPixelBase(pstGopDev, &pstGopDev->pastGwinInfo[i]);
            _HAL_RGN_GOP_SetArgb1555Alpha(pstGopDev, &pstGopDev->pastGwinInfo[i], E_MHAL_GOP_GWIN_ARGB1555_ALPHA0);
            _HAL_RGN_GOP_SetArgb1555Alpha(pstGopDev, &pstGopDev->pastGwinInfo[i], E_MHAL_GOP_GWIN_ARGB1555_ALPHA1);
            _HAL_RGN_GOP_SetGwinBuffer(pstGopDev, &pstGopDev->pastGwinInfo[i]);
            _HAL_RGN_GOP_EnableGwin(pstGopDev, &pstGopDev->pastGwinInfo[i]);
        }
        _HAL_RGN_GOP_OsdEnable(pstGopDev);
        RGN_DBG(RGN_DBG_GOP, 1068, "REG SYNC");
    }
    if (eRstMode & E_MHAL_RESET_MD_SRAM_SYNC)
    {
        pstGopDev->bUpdateSram = 1;
        RGN_DBG(RGN_DBG_GOP, 1073, "SRAM SYNC");
    }
    return 0;
}

MS_S32 HAL_RGN_GOP_ResetForVenc(const MHAL_RGN_Dev_t *pstRgnDev, MHAL_RGN_ResetMode_e eRstMode)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = (HAL_RGN_GOP_Dev_t *)pstRgnDev;

    if (eRstMode & E_MHAL_RESET_MD_SW_INIT)
    {
        _HAL_RGN_GOP_DataReset(pstGopDev);
        RGN_DBG(RGN_DBG_GOP, 1085, "SW_INIT");
    }
    if (eRstMode & E_MHAL_RESET_MD_HW_INIT)
    {
        _HAL_RGN_GOP_RegResetForVenc(pstGopDev);
        RGN_DBG(RGN_DBG_GOP, 1090, "HW_INIT");
    }
    if (eRstMode & E_MHAL_RESET_MD_SRAM_SYNC)
    {
        pstGopDev->bUpdateSram = 1;
        RGN_DBG(RGN_DBG_GOP, 1095, "SRAM SYNC");
    }
    if (eRstMode & E_MHAL_RESET_MD_REG_SYNC)
    {
        _HAL_RGN_GOP_SetColorKey(pstGopDev);
        _HAL_RGN_GOP_SetBaseWindowPixelBase(pstGopDev);
        _HAL_RGN_GOP_SetAlphaInvert(pstGopDev);
        _HAL_RGN_GOP_SetOutputFormat(pstGopDev);
        _HAL_RGN_GOP_SetBrightness(pstGopDev);
        _HAL_RGN_GOP_SetContrast(pstGopDev);
        RGN_DBG(RGN_DBG_GOP, 1111, "REG SYNC");
    }
    return 0;
}

MS_S32 HAL_RGN_GOP_ProcessForVenc(const MHAL_RGN_Dev_t *pstRgnDev)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = (HAL_RGN_GOP_Dev_t *)pstRgnDev;

    if (pstGopDev->bUpdateSram)
    {
        _HAL_RGN_GOP_SetPaletteTbl(pstGopDev);
        pstGopDev->bUpdateSram = 0;
    }
    _HAL_RGN_GOP_SetEncVsTrig(pstGopDev);
    HAL_RGN_CMDQ_RegUpdate(pstGopDev->stGopDev.stRgnDev.pstRgnCmdq);
    RGN_DBG(RGN_DBG_GOP, 1137, "");
    return 0;
}

MS_S32 HAL_RGN_GOP_Process(const MHAL_RGN_Dev_t *pstRgnDev)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = (HAL_RGN_GOP_Dev_t *)pstRgnDev;

    if (pstGopDev->bUpdateSram)
    {
        _HAL_RGN_GOP_SetPaletteTbl(pstGopDev);
        pstGopDev->bUpdateSram = 0;
    }
    _HAL_RGN_GOP_WriteDoubleBuffer(pstGopDev);
    HAL_RGN_CMDQ_RegUpdate(pstGopDev->stGopDev.stRgnDev.pstRgnCmdq);
    RGN_DBG(RGN_DBG_GOP, 1154, "");
    return 0;
}

MS_S32 HAL_RGN_GOP_Activate(const MHAL_RGN_Dev_t *pstRgnDev)
{
    MS_U16 u16Val = 0;

    if (pstRgnDev->stRgnDevAttr.eTargetType == E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0)
    {
        u16Val = pstRgnDev->stRgnDevAttr.u32Id == 0 ? 7 : 0;
    }
    HAL_RGN_CMDQ_W2BMSK(HAL_RGN_GOP_REG_CUR_MUX, u16Val << 9, 0xe00, pstRgnDev->pstRgnCmdq);
    return 0;
}

MS_S32 HAL_RGN_GOP_Deactivate(const MHAL_RGN_Dev_t *pstRgnDev)
{
    return 0;
}

MS_U32 HAL_RGN_GOP_GetGopGwinCnt(MHAL_RGN_TargetType_e eTargetType)
{
    MS_U32 u32GwinCnt = 0;

    switch (eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0:
            u32GwinCnt = HAL_RGN_GOP_GWIN_NUM;
            break;
        case E_MHAL_RGN_TARGET_TYPE_DISP_CUR_1:
            u32GwinCnt = HAL_RGN_GOP_GWIN_NUM;
            break;
        case E_MHAL_RGN_TARGET_TYPE_VENC:
            u32GwinCnt = HAL_RGN_GOP_GWIN_NUM;
            break;
        case E_MHAL_RGN_TARGET_TYPE_JPE:
            u32GwinCnt = HAL_RGN_GOP_GWIN_NUM;
            break;
        default:
            break;
    }
    return u32GwinCnt;
}

MS_U32 HAL_RGN_GOP_GetGopWidthAlign(MHAL_RGN_GopPixelFormat_e ePixelFormat)
{
    switch (ePixelFormat)
    {
        case E_MHAL_GOP_PIXEL_FORMAT_ARGB1555:
        case E_MHAL_GOP_PIXEL_FORMAT_ARGB4444:
        case E_MHAL_GOP_PIXEL_FORMAT_I2:
        case E_MHAL_GOP_PIXEL_FORMAT_I4:
        case E_MHAL_GOP_PIXEL_FORMAT_I8:
        case E_MHAL_GOP_PIXEL_FORMAT_RGB565:
        case E_MHAL_GOP_PIXEL_FORMAT_ARGB8888:
            return 1;
        default:
            return 0;
    }
}

MS_U32 HAL_RGN_GOP_GetGopXPosAlign(MHAL_RGN_GopPixelFormat_e ePixelFormat)
{
    return HAL_RGN_GOP_GetGopWidthAlign(ePixelFormat);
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
        return au32IrqNums[eTargetType][u32Id];
    }
    return 0;
}

MS_S32 HAL_RGN_GOP_ClearGopIrq(MHAL_RGN_TargetType_e eTargetType, MS_U32 u32Id, MHAL_RGN_GopIrqType_e eIrqType)
{
    MS_U8 u8Clr;

    if (eTargetType == E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0 && u32Id == 0)
    {
        switch (eIrqType)
        {
            case E_MHAL_RGN_GOP_IRQ_TYPE_VSYNC:
                u8Clr = 1;
                break;
            case E_MHAL_RGN_GOP_IRQ_TYPE_TIMEOUT:
                u8Clr = 2;
                break;
            case E_MHAL_RGN_GOP_IRQ_TYPE_ERROR:
                u8Clr = 4;
                break;
            default:
                return -1;
        }
        HAL_RGN_GOP_REG(0x12813c) = (HAL_RGN_GOP_REG(0x12813c) & ~0x700) | (u8Clr << 8);
    }
    return 0;
}

MS_S32 HAL_RGN_GOP_SetGopIrqNum(MHAL_RGN_TargetType_e eTargetType, MS_U32 u32Id, MI_U32 u32IrqNum)
{
    if (eTargetType == E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0 && u32Id == 0)
    {
        au32IrqNums[eTargetType][u32Id] = u32IrqNum;
        return 0;
    }
    return -1;
}

MS_S32 HAL_RGN_GOP_SetGopIrq(MHAL_RGN_TargetType_e eTargetType, MS_U32 u32Id, MHAL_RGN_GopIrqConfig_t *pstIrqCfg)
{
    MS_U8 u8Mask;

    if (eTargetType == E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0 && u32Id == 0)
    {
        switch (pstIrqCfg->eType)
        {
            case E_MHAL_RGN_GOP_IRQ_TYPE_VSYNC:
                u8Mask = pstIrqCfg->bEn ? 6 : 7;
                break;
            case E_MHAL_RGN_GOP_IRQ_TYPE_TIMEOUT:
                u8Mask = pstIrqCfg->bEn ? 5 : 7;
                HAL_RGN_GOP_REG(0x1281e2) = (HAL_RGN_GOP_REG(0x1281e2) & 0x4000) | (pstIrqCfg->u16TimeoutCnt & 0x3fff) | (pstIrqCfg->bEn ? 0x8000 : 0);
                break;
            case E_MHAL_RGN_GOP_IRQ_TYPE_ERROR:
                u8Mask = pstIrqCfg->bEn ? 3 : 7;
                if (pstIrqCfg->bEn)
                {
                    HAL_RGN_GOP_REG(0x128100) |= 0x1;
                    HAL_RGN_GOP_REG(0x128100) &= ~0x1;
                }
                HAL_RGN_GOP_REG(0x128180) = (HAL_RGN_GOP_REG(0x128180) & ~0x10) | (pstIrqCfg->bEn ? 0x10 : 0);
                break;
            default:
                return -1;
        }
        HAL_RGN_GOP_REG(0x12813c) = (HAL_RGN_GOP_REG(0x12813c) & ~0x70) | (u8Mask << 4);
        HAL_RGN_GOP_REG(0x12813c) |= 0x700;
    }
    return 0;
}

MS_BOOL HAL_RGN_GOP_IsSupportGopIrq(MHAL_RGN_TargetType_e eTargetType)
{
    return eTargetType == E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0;
}

MS_BOOL HAL_RGN_GOP_IsSupportGopFmt(MHAL_RGN_TargetType_e eTargetType, MHAL_RGN_GopPixelFormat_e ePixelFormat)
{
    switch (eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0:
            return 1;
        case E_MHAL_RGN_TARGET_TYPE_VENC:
        case E_MHAL_RGN_TARGET_TYPE_JPE:
            switch (ePixelFormat)
            {
                case E_MHAL_GOP_PIXEL_FORMAT_ARGB1555:
                case E_MHAL_GOP_PIXEL_FORMAT_ARGB4444:
                case E_MHAL_GOP_PIXEL_FORMAT_I2:
                case E_MHAL_GOP_PIXEL_FORMAT_I4:
                case E_MHAL_GOP_PIXEL_FORMAT_I8:
                    return 1;
                default:
                    return 0;
            }
        default:
            return 0;
    }
}

MS_BOOL HAL_RGN_GOP_IsSupportGopColorkey(MHAL_RGN_TargetType_e eTargetType)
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

MS_BOOL HAL_RGN_GOP_IsSupportGopOverlap(MHAL_RGN_TargetType_e eTargetType)
{
    return 1;
}

MS_BOOL HAL_RGN_GOP_IsSupportGopXOverlap(MHAL_RGN_TargetType_e eTargetType)
{
    return HAL_RGN_GOP_IsSupportGopOverlap(eTargetType);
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

static const MHAL_RGN_GopOps_t G_ST_SCL_GOP_OPS = {
    .fpSetPalette = HAL_RGN_GOP_SetPalette,
    .fpSetPaletteTbl = HAL_RGN_GOP_SetPaletteTbl,
    .fpSetBaseWindow = HAL_RGN_GOP_SetBaseWindow,
    .fpSetColorKey = HAL_RGN_GOP_SetColorKey,
    .fpSetAlphaZeroOpaque = HAL_RGN_GOP_SetAlphaZeroOpaque,
    .fpSetOutputFormat = HAL_RGN_GOP_SetOutputFormat,
    .fpSetContrast = HAL_RGN_GOP_SetContrast,
    .fpSetBrightness = HAL_RGN_GOP_SetBrightness,
    .fpGwinSetPixelFormat = HAL_RGN_GOP_GwinSetPixelFormat,
    .fpGwinSetPaletteIndex = HAL_RGN_GOP_GwinSetPaletteIdx,
    .fpGwinSetWindow = HAL_RGN_GOP_GwinSetWindow,
    .fpGwinSetBuffer = HAL_RGN_GOP_GwinSetBuffer,
    .fpGwinSetOnOff = HAL_RGN_GOP_GwinSetOnOffForScl,
    .fpGwinSetAlphaType = HAL_RGN_GOP_GwinSetAlphaType,
    .fpSetArgb1555AlphaVal = HAL_RGN_GOP_SetArgb1555AlphaVal,
};

static const MHAL_RGN_DevOps_t G_ST_GOP_DEV_OPS = {
    .fpReset = HAL_RGN_GOP_Reset,
    .fpProcess = HAL_RGN_GOP_Process,
};

static const MHAL_RGN_GopOps_t G_ST_VENC_JPE_GOP_OPS = {
    .fpSetPalette = HAL_RGN_GOP_SetPalette,
    .fpSetPaletteTbl = HAL_RGN_GOP_SetPaletteTbl,
    .fpSetBaseWindow = HAL_RGN_GOP_SetBaseWindowForVencJpe,
    .fpSetColorKey = HAL_RGN_GOP_SetColorKey,
    .fpSetAlphaZeroOpaque = HAL_RGN_GOP_SetAlphaZeroOpaque,
    .fpSetOutputFormat = HAL_RGN_GOP_SetOutputFormat,
    .fpSetContrast = HAL_RGN_GOP_SetContrast,
    .fpSetBrightness = HAL_RGN_GOP_SetBrightness,
    .fpSetEncMode = HAL_RGN_GOP_SetEncMode,
    .fpGwinSetPixelFormat = HAL_RGN_GOP_GwinSetPixelFormatForVenc,
    .fpGwinSetPaletteIndex = HAL_RGN_GOP_GwinSetPaletteIdx,
    .fpGwinSetWindow = HAL_RGN_GOP_GwinSetWindowForVencJpe,
    .fpGwinSetBuffer = HAL_RGN_GOP_GwinSetBufferForVenc,
    .fpGwinSetOnOff = HAL_RGN_GOP_GwinSetOnOff,
    .fpGwinSetAlphaType = HAL_RGN_GOP_GwinSetAlphaType,
    .fpSetArgb1555AlphaVal = HAL_RGN_GOP_SetArgb1555AlphaVal,
};

static const MHAL_RGN_DevOps_t G_ST_VENC_JPE_GOP_DEV_OPS = {
    .fpReset = HAL_RGN_GOP_ResetForVenc,
    .fpProcess = HAL_RGN_GOP_ProcessForVenc,
};

MHAL_RGN_Dev_t *HAL_RGN_GOP_Create(const MHAL_RGN_DevAttr_t *pstRgnDevAttr)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = CamOsMemAlloc(sizeof(HAL_RGN_GOP_Dev_t));
    MS_U32 u32Id = pstRgnDevAttr->u32Id;
    MS_U8 i;

    if (!pstGopDev)
    {
        RGN_ERR(1404, "Gop Dev Alloc.");
        return NULL;
    }
    CamOsMemset(pstGopDev, 0, sizeof(HAL_RGN_GOP_Dev_t));
    switch (pstRgnDevAttr->eTargetType)
    {
        case E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0:
            pstGopDev->u32GopRegBase = HAL_RGN_GOP_REG_CUR_BASE;
            pstGopDev->u32OsdRegBase = HAL_RGN_GOP_REG_CUR_OSD_BASE;
            pstGopDev->u8GwinNum = HAL_RGN_GOP_GWIN_NUM;
            pstGopDev->stGopDev.pstOps = &G_ST_SCL_GOP_OPS;
            pstGopDev->stGopDev.stRgnDev.pstOps = &G_ST_GOP_DEV_OPS;
            break;
        case E_MHAL_RGN_TARGET_TYPE_VENC:
            pstGopDev->u32GopRegBase = u32Id == 0 ? HAL_RGN_GOP_REG_VENC_BASE : 0;
            pstGopDev->u32OsdRegBase = 0;
            pstGopDev->u8GwinNum = HAL_RGN_GOP_GWIN_NUM;
            pstGopDev->stGopDev.pstOps = &G_ST_VENC_JPE_GOP_OPS;
            pstGopDev->stGopDev.stRgnDev.pstOps = &G_ST_VENC_JPE_GOP_DEV_OPS;
            break;
        case E_MHAL_RGN_TARGET_TYPE_JPE:
            pstGopDev->u32GopRegBase = u32Id == 0 ? HAL_RGN_GOP_REG_JPE_BASE : 0;
            pstGopDev->u32OsdRegBase = 0;
            pstGopDev->u8GwinNum = HAL_RGN_GOP_GWIN_NUM;
            pstGopDev->stGopDev.pstOps = &G_ST_VENC_JPE_GOP_OPS;
            pstGopDev->stGopDev.stRgnDev.pstOps = &G_ST_VENC_JPE_GOP_DEV_OPS;
            break;
        default:
            goto FREE_DEV;
    }
    pstGopDev->pastGwinInfo = CamOsMemAlloc(HAL_RGN_GOP_GWIN_NUM * sizeof(HAL_RGN_GOP_GwinInfo_t));
    if (!pstGopDev->pastGwinInfo)
    {
        RGN_ERR(1465, "Gop Win Alloc.");
        goto FREE_DEV;
    }
    CamOsMemset(pstGopDev->pastGwinInfo, 0, pstGopDev->u8GwinNum * sizeof(HAL_RGN_GOP_GwinInfo_t));
    for (i = 0; i < pstGopDev->u8GwinNum; i++)
    {
        pstGopDev->pastGwinInfo[i].u32GwinRegBase = _HAL_RGN_GOP_GetGwinRegBaseAddr(pstGopDev->u32GopRegBase, i);
    }
    return &pstGopDev->stGopDev.stRgnDev;
FREE_DEV:
    CamOsMemRelease(pstGopDev);
    return NULL;
}

void HAL_RGN_GOP_Destory(const MHAL_RGN_Dev_t *pstRgnDev)
{
    HAL_RGN_GOP_Dev_t *pstGopDev = (HAL_RGN_GOP_Dev_t *)pstRgnDev;

    CamOsMemRelease(pstGopDev->pastGwinInfo);
    CamOsMemRelease(pstGopDev);
}

MS_S32 HAL_RGN_GOP_GetCap(MHAL_RGN_ChipCapOps_t *pstChipCapOps)
{
    pstChipCapOps->fpGetGopGwinCnt = HAL_RGN_GOP_GetGopGwinCnt;
    pstChipCapOps->fpGetGopWidthAlign = HAL_RGN_GOP_GetGopWidthAlign;
    pstChipCapOps->fpGetGopXPosAlign = HAL_RGN_GOP_GetGopXPosAlign;
    pstChipCapOps->fpGetGopPitchAlign = HAL_RGN_GOP_GetGopPitchAlign;
    pstChipCapOps->fpGetGopNumByType = HAL_RGN_GOP_GetGopNumByType;
    pstChipCapOps->fpSetGopIrqNum = HAL_RGN_GOP_SetGopIrqNum;
    pstChipCapOps->fpGetGopIrqNum = HAL_RGN_GOP_GetGopIrqNum;
    pstChipCapOps->fpSetGopIrq = HAL_RGN_GOP_SetGopIrq;
    pstChipCapOps->fpClearGopIrq = HAL_RGN_GOP_ClearGopIrq;
    pstChipCapOps->fpIsSupportGopIrq = HAL_RGN_GOP_IsSupportGopIrq;
    pstChipCapOps->fpIsSupportGopFmt = HAL_RGN_GOP_IsSupportGopFmt;
    pstChipCapOps->fpIsSupportGopDiffFmt = HAL_RGN_GOP_IsSupportGopDiffFmt;
    pstChipCapOps->fpIsSupportGopColorkey = HAL_RGN_GOP_IsSupportGopColorkey;
    pstChipCapOps->fpIsSupportGopOverlap = HAL_RGN_GOP_IsSupportGopOverlap;
    pstChipCapOps->fpIsSupportGopXOverlap = HAL_RGN_GOP_IsSupportGopXOverlap;
    return 0;
}
