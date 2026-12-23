#ifndef _MHAL_RGN_DATATYPE_H_
#define _MHAL_RGN_DATATYPE_H_

#include "../../../../include/common/mhal_cmdq.h"
#include <linux/types.h>

typedef enum
{
    E_MHAL_RGN_GOP_TYPE_SCL = 0,
    E_MHAL_RGN_GOP_TYPE_DISP_UI = 1,
    E_MHAL_RGN_GOP_TYPE_DISP_CUR_0 = 2,
    E_MHAL_RGN_GOP_TYPE_DISP_CUR_1 = 3,
    E_MHAL_RGN_GOP_TYPE_LDC = 4,
    E_MHAL_RGN_GOP_TYPE_VENC = 5,
    E_MHAL_RGN_GOP_TYPE_JPE = 6,
    E_MHAL_RGN_GOP_TYPE_MAX = 7,
} MhalRgnGopType_e;

typedef enum
{
    E_MHAL_GOP_GWIN_ALPHA_CONSTANT = 0,
    E_MHAL_GOP_GWIN_ALPHA_PIXEL = 1,
    E_MHAL_GOP_GWIN_ALPHA_NUM = 2,
} MhalRgnGopGwinAlphaType_e;

typedef enum
{
    E_MHAL_GOP_GWIN_ARGB1555_ALPHA0 = 0,
    E_MHAL_GOP_GWIN_ARGB1555_ALPHA1 = 1,
    E_MHAL_GOP_GWIN_ARGB1555_ALPHA_MAX = 2,
} MhalRgnGopGwinArgb1555AlpahType_e;

typedef enum
{
    E_MHAL_GOP_OUT_FMT_RGB = 0,
    E_MHAL_GOP_OUT_FMT_YUV = 1,
    E_MHAL_GOP_OUT_FMT_NUM = 2,
} MhalRgnGopOutFmtType_e;

typedef enum
{
    E_MHAL_GOP_PIXEL_FORMAT_ARGB1555 = 0,
    E_MHAL_GOP_PIXEL_FORMAT_ARGB4444 = 1,
    E_MHAL_GOP_PIXEL_FORMAT_I2 = 2,
    E_MHAL_GOP_PIXEL_FORMAT_I4 = 3,
    E_MHAL_GOP_PIXEL_FORMAT_I8 = 4,
    E_MHAL_GOP_PIXEL_FORMAT_RGB565 = 5,
    E_MHAL_GOP_PIXEL_FORMAT_ARGB8888 = 6,
    E_MHAL_GOP_PIXEL_FORMAT_UV8Y8 = 7,
    E_MHAL_GOP_PIXEL_FORMAT_MAX = 8,
} MhalRgnGopPixelFormat_e;

typedef enum
{
    E_MHAL_RGN_CHIP_GOP_FMT_SUPPORT = 0,
    E_MHAL_RGN_CHIP_GOP_OVERLAP_SUPPORT = 1,
    E_MHAL_RGN_CHIP_GOP_XPOS_OVERLAP_SUPPORT = 2,
    E_MHAL_RGN_CHIP_GOP_WIDTH_ALIGNMENT = 3,
    E_MHAL_RGN_CHIP_GOP_XPOS_ALIGNMENT = 4,
    E_MHAL_RGN_CHIP_GOP_PITCH_ALIGNMENT = 5,
    E_MHAL_RGN_CHIP_GOP_HW_GWIN_CNT = 6,
    E_MHAL_RGN_CHIP_COVER_HW_WIN_CNT = 7,
    E_MHAL_RGN_CHIP_GOP_COLORKEY_SUPPORT = 8,
    E_MHAL_RGN_CHIP_GOP_HW_COUNT = 9,
    E_MHAL_RGN_CHIP_MAX = 10,
} MhalRgnChipCapType_e;

typedef enum
{
    E_MHAL_GOP_ENC_MD_VENC_H265_MODE0 = 0,
    E_MHAL_GOP_ENC_MD_VENC_H265_MODE1 = 1,
    E_MHAL_GOP_ENC_MD_VENC_H264 = 2,
    E_MHAL_GOP_ENC_MD_JPE_420 = 3,
    E_MHAL_GOP_ENC_MD_JPE_422 = 4,
    E_MHAL_GOP_ENC_MD_MAX = 5,
} MhalRgnGopEncMode_e;

struct MhalRgnWindowConfig_s
{
    u16 u16X;
    u16 u16Y;
    u16 u16Width;
    u16 u16Height;
};

typedef struct MhalRgnWindowConfig_s MhalRgnWindowConfig_t;

struct MhalRgnGopTimingInfoConfig_s
{
    u16 u16Htotal;
    u16 u16Vtotal;
    u16 u16HdeStart;
    u16 u16VdeStart;
    u16 u16Width;
    u16 u16Height;
    u8 bInterlaceMode;
    u8 bYuvOutput;
};

typedef struct MhalRgnGopTimingInfoConfig_s MhalRgnGopTimingInfoConfig_t;

typedef struct
{
    u8 u8Idx;
    u8 u8A;
    u8 u8R;
    u8 u8G;
    u8 u8B;
} MHalRgnGopPaletteConfig_t;

typedef struct
{
    u8 u8A;
    u8 u8R;
    u8 u8G;
    u8 u8B;
} MhalRgnGopPaletteEntry_t;

typedef struct
{
    u32 u32EntryNum;
    MhalRgnGopPaletteEntry_t *ptEntry;
} MhalRgnGopPaletteTblConfig_t;

typedef struct
{
    MhalRgnWindowConfig_t tSrcWinCfg;
    MhalRgnWindowConfig_t tDestWinCfg;
} MhalRgnGopStretchWinConfig_t;

typedef struct
{
    u32 u32GwinId;
    MhalRgnGopPixelFormat_e ePixelFormat;
} MhalRgnGopGwinPixelFmtConfig_t;

typedef struct
{
    u32 u32GwinId;
    u32 u32Stride;
    MhalRgnWindowConfig_t tWinCfg;
} MhalRgnGopGwinWinConfig_t;

typedef struct
{
    u32 u32GwinId;
    u16 u16Xoffset;
    u64 phyAddr;
} MhalRgnGopGwinBufferConfig_t;

typedef struct
{
    u32 u32GwinId;
    u8 bEn;
} MhalRgnGopGwinOnOffConfig_t;

typedef struct
{
    u8 bEn;
    u8 u8R;
    u8 u8G;
    u8 u8B;
} MhalRgnGopColorKeyConfig_t;

typedef struct
{
    u32 u32GwinId;
    MhalRgnGopGwinAlphaType_e eAlphaType;
    u8 u8ConstAlphaVal;
} MhalRgnGopGwinAlphaConfig_t;

typedef struct
{
    u32 u32GwinId;
    MhalRgnGopGwinArgb1555AlpahType_e eAlphaType;
    u8 u8AlphaVal;
} MhalRgnGopGwinArgb1555AlphaConfig_t;

typedef struct
{
    u8 bEn;
    u8 bConstAlpha;
    MhalRgnGopPixelFormat_e ePixelFormat;
} MhalRgnGopAlphaZeroOpaqueConfig_t;

typedef struct
{
    MhalRgnGopOutFmtType_e eFmt;
} MhalRgnGopOutputFmtConfig_t;

typedef struct
{
    MhalRgnGopEncMode_e eEncMode;
} MhalRgnGopEncFormatConfig_t;

typedef struct
{
    MHAL_CMDQ_CmdqInterface_t *ptCmdqInf;
} MhalRgnCmdqConfig_t;

typedef struct
{
    MhalRgnChipCapType_e eCapType;
    MhalRgnGopType_e eGopType;
    u32 u32InData;
    u32 u32OutData;
} MhalRgnChipCapConfig_t;

typedef struct
{
    u32 u32WinId;
    u32 u32Color;
} MhalRgnCoverColorConfig_t;

typedef struct
{
    u32 u32WinId;
    MhalRgnWindowConfig_t tWinCfg;
} MhalRgnCoverWindowConfig_t;

typedef struct
{
    u32 u32WinId;
    u8 bEn;
} MhalRgnCoverOnOffConfig_t;

#endif
