#ifndef _CHIP_COMMON_RGN_DRV_INC_DRV_GOP_H_
#define _CHIP_COMMON_RGN_DRV_INC_DRV_GOP_H_

#include "../../hal/common/hal_gop_if.h"
#include "cam_os_wrapper.h"

typedef enum
{
    E_DRV_GOP_ID_0 = 0,
    E_DRV_GOP_ID_1 = 1,
    E_DRV_GOP_ID_2 = 2,
    E_DRV_GOP_ID_3 = 3,
    E_DRV_GOP_ID_4 = 4,
    E_DRV_GOP_ID_5 = 5,
    E_DRV_GOP_ID_6 = 6,
    E_DRV_GOP_ID_7 = 7,
    E_DRV_GOP_ID_8 = 8,
    E_DRV_GOP_ID_9 = 9,
    E_DRV_GOP_UNBIND = 10,
} DrvGopIdType_e;

typedef enum
{
    E_DRV_GOP_OUT_FMT_RGB = 0,
    E_DRV_GOP_OUT_FMT_YUV = 1,
    E_DRV_GOP_OUT_FMT_NUM = 2,
} DrvGopOutFmtType_e;

typedef enum
{
    E_DRV_GOP_DISPLAY_MD_INTERLACE = 0,
    E_DRV_GOP_DISPLAY_MD_PROGRESS = 1,
    E_DRV_GOP_DISPLAY_MD_NUM = 2,
} DrvGopDisplayModeType_e;

typedef enum
{
    E_DRV_GOP_TYPE_SCL = 0,
    E_DRV_GOP_TYPE_DISP = 1,
    E_DRV_GOP_TYPE_MAX = 2,
} DrvGopSrcType_e;

typedef enum
{
    E_DRV_GOP_GWIN_ID_0 = 0,
    E_DRV_GOP_GWIN_ID_1 = 1,
    E_DRV_GOP_GWIN_ID_2 = 2,
    E_DRV_GOP_GWIN_ID_3 = 3,
    E_DRV_GOP_GWIN_ID_4 = 4,
    E_DRV_GOP_GWIN_ID_5 = 5,
    E_DRV_GOP_GWIN_ID_6 = 6,
    E_DRV_GOP_GWIN_ID_7 = 7,
} DrvGopGwinIdType_e;

typedef enum
{
    E_DRV_GOP_GWIN_SRC_FMT_RGB1555 = 0,
    E_DRV_GOP_GWIN_SRC_FMT_RGB565 = 1,
    E_DRV_GOP_GWIN_SRC_FMT_ARGB4444 = 2,
    E_DRV_GOP_GWIN_SRC_FMT_2266 = 3,
    E_DRV_GOP_GWIN_SRC_FMT_I8_PALETTE = 4,
    E_DRV_GOP_GWIN_SRC_FMT_ARGB8888 = 5,
    E_DRV_GOP_GWIN_SRC_FMT_ARGB1555 = 6,
    E_DRV_GOP_GWIN_SRC_FMT_ABGR8888 = 7,
    E_DRV_GOP_GWIN_SRC_FMT_UV7Y8 = 8,
    E_DRV_GOP_GWIN_SRC_FMT_UV8Y8 = 9,
    E_DRV_GOP_GWIN_SRC_FMT_RGBA5551 = 10,
    E_DRV_GOP_GWIN_SRC_FMT_RGBA4444 = 11,
    E_DRV_GOP_GWIN_SRC_I4_PALETTE = 13,
    E_DRV_GOP_GWIN_SRC_I2_PALETTE = 14,
    E_DRV_GOP_GWIN_SRC_FMT_NUM = 15,
} DrvGopGwinSrcFmtType_e;

typedef enum
{
    E_DRV_GOP_GWIN_ALPHA_CONSTANT = 0,
    E_DRV_GOP_GWIN_ALPHA_PIXEL = 1,
    E_DRV_GOP_GWIN_ALPHA_NUM = 2,
} DrvGopGwinAlphaType_e;

typedef enum
{
    E_DRV_GOP_GWIN_ARGB1555_DEFINE_ALPHA0 = 0,
    E_DRV_GOP_GWIN_ARGB1555_DEFINE_ALPHA1 = 1,
    E_DRV_GOP_GWIN_ARGB1555_DEFINE_NOUSE = 2,
} DrvGopGwinArgb1555Def_e;

typedef enum
{
    E_DRV_GOP_CSC_OFF = 0,
    E_DRV_GOP_CSC_R2Y = 1,
    E_DRV_GOP_CSC_Y2R = 2,
    E_DRV_GOP_CSC_NUM = 3,
} DrvGopCscType_e;

typedef struct
{
    u16 u16X;
    u16 u16Y;
    u16 u16Width;
    u16 u16Height;
} DrvGopWindowConfig_t;

typedef struct
{
    DrvGopGwinIdType_e eGwinId;
    DrvGopGwinSrcFmtType_e eSrcFmt;
    DrvGopWindowConfig_t tDisplayWin;
    u32 u32BaseAddr;
    u16 u16Base_XOffset;
    u32 u32Base_YOffset;
} DrvGopGwinConfig_t;

typedef struct
{
    DrvGopGwinAlphaType_e eAlphaType;
    DrvGopGwinArgb1555Def_e ePixelAlphaType;
    HalGopGwinAlphaVal_t tAlphaVal;
} DrvGopGwinAlphaConfig_t;

typedef struct
{
    unsigned char bEn;
    u8 u8R;
    u8 u8G;
    u8 u8B;
} DrvGopColorKeyConfig_t;

typedef struct
{
    u8 u8Idx;
    u8 u8A;
    u8 u8R;
    u8 u8G;
    u8 u8B;
} DrvGopPaletteConfig_t;

typedef struct
{
    u16 u16Htotal;
    u16 u16Vtotal;
    u16 u16HdeStart;
    u16 u16VdeStart;
    u16 u16Width;
    u16 u16Height;
    unsigned char bInterlaceMode;
    unsigned char bYuvOutput;
} DrvGopVideoTimingInfoConfig_t;

typedef struct
{
    unsigned char bGwinEn;
    DrvGopGwinConfig_t tGwinGenSet;
    DrvGopGwinAlphaConfig_t tGwinAblSet;
    u32 u32MemPitch;
    u8 *p8ConstantAlphaVal;
    u8 *p8Argb1555Alpha0Val;
    u8 *p8Argb1555Alpha1Val;
} _DrvGopGwinLocalSettingsConfig_t;

typedef struct
{
    DrvGopOutFmtType_e eGopOutFmtSet;
    DrvGopDisplayModeType_e eGopDispModeSet;
    DrvGopWindowConfig_t tGopSrcStrWinSet;
    DrvGopWindowConfig_t tGopDstStrWinSet;
    DrvGopColorKeyConfig_t tGopColorKeySet;
    u8 u8GWinNum;
    DrvGopGwinSrcFmtType_e eSrcFmt;
    unsigned char bMirror;
    unsigned char bFlip;
    _DrvGopGwinLocalSettingsConfig_t tGwinLocSet[8];
    DrvGopVideoTimingInfoConfig_t tVideoTiming;
} _DrvGopLocalSettingsConfig_t;

typedef struct
{
    DrvGopCscType_e eType;
    u8 u8CoefNum;
    u16 *pu16Coef;
} DrvGopCscConfig_t;

typedef struct
{
    DrvGopCscType_e eType;
    u16 u16Coef[10];
} _DrvGopLocalCscSettingConfig_t;

unsigned char DrvGopRgnInit(void);

unsigned char DrvGopSetBindOsd(void);

u8 DrvGopClkRegister(void);

u8 DrvGopClkUnregister(void);

u8 DrvGopGetGwinEnableCount(DrvGopIdType_e eGopId, DrvGopGwinIdType_e *eGwinId);

unsigned char DrvGopRgnSetEnable(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, unsigned char bEn);

unsigned char DrvGopUpdateBase(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, u32 u32BaseAddr);

unsigned char DrvGopUpdateBufferXoffset(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, u16 u16Hoffset);

unsigned char DrvGopSetMirror(DrvGopIdType_e eGopId, unsigned char bEn);

unsigned char DrvGopSetFlip(DrvGopIdType_e eGopId, unsigned char bEn);

unsigned char DrvGopSetMemPitchDirect(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, u32 u32MemPitch);

unsigned char DrvGopSetSrcFmt(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, DrvGopGwinSrcFmtType_e eSrcFmt);

unsigned char DrvGopSetAlphaBlending(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, DrvGopGwinAlphaConfig_t *ptAlphaCfg);

unsigned char DrvGopSetColorKey(DrvGopIdType_e eGopId, DrvGopColorKeyConfig_t *ptColorKeyCfg, unsigned char bVYU);

unsigned char DrvGopSetPaletteRiuOneMem(DrvGopIdType_e eGopId, DrvGopPaletteConfig_t *ptCfg);

unsigned char DrvGopSetGwinSizeWithoutFmt(DrvGopIdType_e eGopId, DrvGopGwinIdType_e eGwinId, DrvGopWindowConfig_t *ptWinCfg);

unsigned char DrvGopSetStretchWindowSize(DrvGopIdType_e eGopId, DrvGopWindowConfig_t *ptSrcWinCfg, DrvGopWindowConfig_t *ptDstWinCfg);

unsigned char DrvGopSetAlphaZeroOpaque(DrvGopIdType_e eGopId, unsigned char bEn, unsigned char bConAlpha, DrvGopGwinSrcFmtType_e eSrcFmt);

unsigned char DrvGopSetVideoTimingInfo(DrvGopIdType_e eGopId, DrvGopVideoTimingInfoConfig_t *ptTimingCfg);

unsigned char DrvGopSetCscConfig(DrvGopIdType_e eGopId, DrvGopCscConfig_t *pCscCfg);

unsigned char DrvGopInitCscConfig(DrvGopIdType_e eGopId);

unsigned char DrvGopSetOutputFormat(DrvGopIdType_e eGopId, DrvGopOutFmtType_e eFmt);

unsigned char DrvGopRgnInitByType(DrvGopSrcType_e eType);

unsigned char DrvGopCheckAvailable(DrvGopIdType_e eGopId);

#endif
