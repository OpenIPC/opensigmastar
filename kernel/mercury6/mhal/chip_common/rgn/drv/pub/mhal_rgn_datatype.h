#ifndef _CHIP_COMMON_RGN_DRV_PUB_MHAL_RGN_DATATYPE_H_
#define _CHIP_COMMON_RGN_DRV_PUB_MHAL_RGN_DATATYPE_H_

#include "../../../../include/common/mhal_common.h"

typedef enum
{
    E_MHAL_COVER_VPE_PORT0 = 0,
    E_MHAL_COVER_VPE_PORT1 = 1,
    E_MHAL_COVER_VPE_PORT2 = 2,
    E_MHAL_COVER_VPE_PORT3 = 3,
    E_MHAL_COVER_DIVP_PORT0 = 4,
    E_MHAL_COVER_VPE_PORT4 = 5,
    E_MHAL_COVER_VPE_PORT5 = 6,
    E_MHAL_COVER_TYPE_MAX = 7,
} MHAL_RGN_CoverType_e;

typedef enum
{
    E_MHAL_COVER_LAYER_0 = 0,
    E_MHAL_COVER_LAYER_1 = 1,
    E_MHAL_COVER_LAYER_2 = 2,
    E_MHAL_COVER_LAYER_3 = 3,
    E_MHAL_COVER_LAYER_MAX = 4,
} MHAL_RGN_CoverLayerId_e;

typedef enum
{
    E_MHAL_GOP_VPE_PORT0 = 0,
    E_MHAL_GOP_VPE_PORT1 = 1,
    E_MHAL_GOP_VPE_PORT2 = 2,
    E_MHAL_GOP_VPE_PORT3 = 3,
    E_MHAL_GOP_DIVP_PORT0 = 4,
    E_MHAL_GOP_LDC_PORT0 = 5,
    E_MHAL_GOP_VPE_PORT4 = 6,
    E_MHAL_GOP_VPE_PORT5 = 7,
    E_MHAL_GOP_DISP0_CUR = 8,
    E_MHAL_GOP_DISP0_UI = 9,
    E_MHAL_GOP_DISP1_CUR = 10,
    E_MHAL_GOP_DISP1_UI = 11,
    E_MHAL_GOP_TYPE_MAX = 12,
} MHAL_RGN_GopType_e;

typedef enum
{
    E_MHAL_RGN_VPE_CMDQ = 0,
    E_MHAL_RGN_DIVP_CMDQ = 1,
    E_MHAL_RGN_LDC_CMDQ = 2,
    E_MHAL_RGN_DISP_CMDQ = 3,
    E_MHAL_RGN_CMDQ_TYPE_MAX = 4,
} MHAL_RGN_CmdqType_e;

typedef enum
{
    E_MHAL_GOP_CSC_OFF = 0,
    E_MHAL_GOP_CSC_R2Y = 1,
    E_MHAL_GOP_CSC_Y2R = 2,
    E_MHAL_GOP_CSC_NUM = 3,
} MHAL_RGN_GopCscType_e;

typedef enum
{
    E_MHAL_RGN_TYPE_SCL = 0,
    E_MHAL_RGN_TYPE_DISP = 1,
    E_MHAL_RGN_TYPE_MAX = 2,
} MHAL_RGN_GopSrcType_e;

typedef enum
{
    E_MHAL_GOP_GWIN_ID_0 = 0,
    E_MHAL_GOP_GWIN_ID_1 = 1,
    E_MHAL_GOP_GWIN_ID_2 = 2,
    E_MHAL_GOP_GWIN_ID_3 = 3,
    E_MHAL_GOP_GWIN_ID_4 = 4,
    E_MHAL_GOP_GWIN_ID_5 = 5,
    E_MHAL_GOP_GWIN_ID_6 = 6,
    E_MHAL_GOP_GWIN_ID_7 = 7,
    E_MHAL_GOP_GWIN_ID_MAX = 8,
} MHAL_RGN_GopGwinId_e;

typedef enum
{
    E_MHAL_GOP_GWIN_ALPHA_CONSTANT = 0,
    E_MHAL_GOP_GWIN_ALPHA_PIXEL = 1,
    E_MHAL_GOP_GWIN_ALPHA_NUM = 2,
} MHAL_RGN_GopGwinAlphaType_e;

typedef enum
{
    E_MHAL_GOP_GWIN_ARGB1555_DEFINE_ALPHA0 = 0,
    E_MHAL_GOP_GWIN_ARGB1555_DEFINE_ALPHA1 = 1,
} MHAL_RGN_GopGwinArgb1555Def_e;

typedef enum
{
    E_MHAL_GOP_OUT_FMT_RGB = 0,
    E_MHAL_GOP_OUT_FMT_YUV = 1,
    E_MHAL_GOP_OUT_FMT_NUM = 2,
} MHAL_RGN_OutFmtType_e;

typedef enum
{
    E_MHAL_RGN_PIXEL_FORMAT_ARGB1555 = 0,
    E_MHAL_RGN_PIXEL_FORMAT_ARGB4444 = 1,
    E_MHAL_RGN_PIXEL_FORMAT_I2 = 2,
    E_MHAL_RGN_PIXEL_FORMAT_I4 = 3,
    E_MHAL_RGN_PIXEL_FORMAT_I8 = 4,
    E_MHAL_RGN_PIXEL_FORMAT_RGB565 = 5,
    E_MHAL_RGN_PIXEL_FORMAT_ARGB8888 = 6,
    E_MHAL_RGN_PIXEL_FORMAT_UV8Y8 = 7,
    E_MHAL_RGN_PIXEL_FORMAT_MAX = 8,
} MHAL_RGN_GopPixelFormat_e;

typedef enum
{
    E_MHAL_RGN_MIRFLIP_NONE = 0,
    E_MHAL_RGN_MIRFLIP_MIRROR = 1,
    E_MHAL_RGN_MIRFLIP_FLIP = 2,
    E_MHAL_RGN_MIRFLIP_MIRROR_FLIP = 3,
    E_MHAL_RGN_MIRFLIP_MAX = 4,
} MHAL_RGN_GopMirFlip_e;

typedef enum
{
    E_MHAL_RGN_CHIP_OSD_FMT_SUPPORT = 0,
    E_MHAL_RGN_CHIP_OSD_OVERLAP_SUPPORT = 1,
    E_MHAL_RGN_CHIP_OSD_XPOS_OVERLAP_SUPPORT = 2,
    E_MHAL_RGN_CHIP_OSD_WIDTH_ALIGNMENT = 3,
    E_MHAL_RGN_CHIP_OSD_XPOS_ALIGNMENT = 4,
    E_MHAL_RGN_CHIP_OSD_PITCH_ALIGNMENT = 5,
    E_MHAL_RGN_CHIP_OSD_HW_GWIN_CNT = 6,
    E_MHAL_RGN_CHIP_MAX = 7,
} MHAL_RGN_ChipCapType_e;

typedef enum
{
    E_MHAL_RGN_GOP_AE0 = 0,
    E_MHAL_RGN_GOP_AE1 = 1,
    E_MHAL_RGN_GOP_AE2 = 2,
    E_MHAL_RGN_GOP_AE3 = 3,
    E_MHAL_RGN_GOP_AE4 = 4,
    E_MHAL_RGN_GOP_AE5 = 5,
    E_MHAL_RGN_GOP_AE6 = 6,
    E_MHAL_RGN_GOP_AE7 = 7,
    E_MHAL_RGN_GOP_MAX = 8,
} MHAL_RGN_GopColorInvWindowIdType_e;

typedef struct
{
    MS_U16 u16Th1;
    MS_U16 u16Th2;
    MS_U16 u16Th3;
    MS_U16 u16X;
    MS_U16 u16Y;
    MS_U16 u16W;
    MS_U16 u16H;
    MS_U16 u16BlkNumX;
    MS_U16 u16BlkNumY;
} MHAL_RGN_GopColorInvConfig_t;

typedef struct
{
    MS_U32 u32X;
    MS_U32 u32Y;
    MS_U32 u32Width;
    MS_U32 u32Height;
} MHAL_RGN_GopWindowConfig_t;

typedef struct
{
    MS_U16 u16Htotal;
    MS_U16 u16Vtotal;
    MS_U16 u16HdeStart;
    MS_U16 u16VdeStart;
    MS_U16 u16Width;
    MS_U16 u16Height;
    MS_BOOL bInterlaceMode;
    MS_BOOL bYuvOutput;
} MHAL_RGN_GopVideoTimingInfoConfig_t;

typedef struct
{
    MHAL_RGN_GopCscType_e eType;
    MS_U8 u8CoefNum;
    MS_U16 *pu16Coef;
} MHAL_RGN_GopCscConfig_t;

#endif
