#ifndef _MDRV_GRAPHIC_TYPE_H_
#define _MDRV_GRAPHIC_TYPE_H_

#include "mhal_common.h"

typedef enum
{
    E_DR_FB_ALIGN_PITCH = 0,
    E_DR_FB_ALIGN_WIDTH = 1,
    E_DR_FB_ALIGN_XPOS = 2,
} DRV_FB_Align_e;

typedef enum
{
    E_DRV_FB_GOPOUT_RGB = 0,
    E_DRV_FB_GOPOUT_YUV = 1,
} DRV_FB_OutputColorSpace_e;

typedef enum
{
    E_DRV_FB_GOP_SEL_MIU0 = 0,
    E_DRV_FB_GOP_SEL_MIU1 = 1,
    E_DRV_FB_GOP_SEL_MIU2 = 2,
    E_DRV_FB_GOP_SEL_MIU3 = 3,
} DRV_FB_GOP_MiuSel_e;

typedef enum
{
    E_DRV_FB_GOP_DST_IP0 = 0,
    E_DRV_FB_GOP_DST_IP0_SUB = 1,
    E_DRV_FB_GOP_DST_MIXER2VE = 2,
    E_DRV_FB_GOP_DST_OP0 = 3,
    E_DRV_FB_GOP_DST_VOP = 4,
    E_DRV_FB_GOP_DST_IP1 = 5,
    E_DRV_FB_GOP_DST_IP1_SUB = 6,
    E_DRV_FB_GOP_DST_MIXER2OP = 7,
    E_DRV_FB_GOP_DST_VOP_SUB = 8,
    E_DRV_FB_GOP_DST_FRC = 9,
    E_DRV_FB_GOP_DST_VE = 10,
    E_DRV_FB_GOP_DST_BYPASS = 11,
    E_DRV_FB_GOP_DST_OP1 = 12,
    E_DRV_FB_GOP_DST_MIXER2OP1 = 13,
    E_DRV_FB_GOP_DST_DIP = 14,
    E_DRV_FB_GOP_DST_GOPScaling = 15,
    E_DRV_FB_GOP_DST_OP_DUAL_RATE = 16,
    MAX_FB_DRV_GOP_DST_SUPPORT = 17,
    E_FB_DRV_GOP_DST_INVALID = 18,
} DRV_FB_GOP_DstType_e;

typedef enum
{
    E_DRV_FB_GOPTRANSCLR_FMT0 = 0,
    E_DRV_FB_GOPTRANSCLR_FMT1 = 1,
} DRV_FB_GOP_TransClrFmt_e;

typedef enum
{
    E_DRV_FB_GOP_COLOR_RGB555_BLINK = 0,
    E_DRV_FB_GOP_COLOR_RGB565 = 1,
    E_DRV_FB_GOP_COLOR_ARGB4444 = 2,
    E_DRV_FB_GOP_COLOR_2266 = 3,
    E_DRV_FB_GOP_COLOR_I8 = 4,
    E_DRV_FB_GOP_COLOR_ARGB8888 = 5,
    E_DRV_FB_GOP_COLOR_ARGB1555 = 6,
    E_DRV_FB_GOP_COLOR_ABGR8888 = 7,
    E_DRV_FB_GOP_COLOR_RGB555YUV422 = 8,
    E_DRV_FB_GOP_COLOR_YUV422 = 9,
    E_DRV_FB_GOP_COLOR_RGBA5551 = 10,
    E_DRV_FB_GOP_COLOR_RGBA4444 = 11,
    E_DRV_FB_GOP_COLOR_INVALID = 12,
} DRV_FB_GOP_ColorFmt_e;

struct DRV_FB_GwinInfo_s
{
    MS_U16 u16HStart;
    MS_U16 u16HEnd;
    MS_U16 u16VStart;
    MS_U16 u16VEnd;
    MS_U32 u16Pitch;
    MS_U32 u32Addr;
    DRV_FB_GOP_ColorFmt_e clrType;
};

typedef struct DRV_FB_GwinInfo_s DRV_FB_GwinInfo_t;

struct DRV_FB_StretchWinInfo_s
{
    MS_U16 u16Xpos;
    MS_U16 u16Ypos;
    MS_U16 u16SrcWidth;
    MS_U16 u16SrcHeight;
    MS_U16 u16DstWidth;
    MS_U16 u16DstHeight;
};

typedef struct DRV_FB_StretchWinInfo_s DRV_FB_StretchWinInfo_t;

#endif
