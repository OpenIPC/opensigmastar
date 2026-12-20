#ifndef _CHIP_COMMON_VIF_HAL_MERCURY6_PUB_VIF_DATATYPE_H_
#define _CHIP_COMMON_VIF_HAL_MERCURY6_PUB_VIF_DATATYPE_H_

#include "cam_os_wrapper.h"
#include "int-ll64.h"

typedef enum
{
    eVIF_CKGGEN_ISP_IMG_123M = 0,
    eVIF_CKGGEN_ISP_IMG_86M = 1,
    eVIF_CKGGEN_ISP_IMG_72M = 2,
    eVIF_CKGGEN_ISP_IMG_216M = 3,
    eVIF_CKGGEN_ISP_IMG_144M = 4,
    eVIF_CKGGEN_ISP_IMG_172M = 5,
    eVIF_CKGGEN_ISP_IMG_192M = 6,
    eVIF_CKGGEN_ISP_IMG_240M = 7,
} VifClkgenIsp_e;

typedef enum
{
    VIF_CHANNEL_0 = 0,
    VIF_CHANNEL_1 = 1,
    VIF_CHANNEL_2 = 2,
    VIF_CHANNEL_3 = 3,
    VIF_CHANNEL_4 = 4,
    VIF_CHANNEL_5 = 5,
    VIF_CHANNEL_6 = 6,
    VIF_CHANNEL_7 = 7,
    VIF_CHANNEL_8 = 8,
    VIF_CHANNEL_9 = 9,
    VIF_CHANNEL_10 = 10,
    VIF_CHANNEL_11 = 11,
    VIF_CHANNEL_12 = 12,
    VIF_CHANNEL_13 = 13,
    VIF_CHANNEL_14 = 14,
    VIF_CHANNEL_15 = 15,
    VIF_CHANNEL_NUM = 16,
} VIF_CHANNEL_e;

typedef enum
{
    VIF_DISABLE = 0,
    VIF_ENABLE = 1,
} VIF_ONOFF_e;

typedef enum
{
    VIF_FRAMERATE_FULL = 0,
    VIF_FRAMERATE_HALF = 1,
    VIF_FRAMERATE_QUARTER = 2,
    VIF_FRAMERATE_OCTANT = 3,
    VIF_FRAMERATE_THREE_QUARTERS = 4,
    VIF_FRAMERATE_MANUAL = 5,
    VIF_FRAMERATE_MAX = 6,
} VIF_FrameRate_e;

typedef enum
{
    VIF_CH_SRC_MIPI_0 = 0,
    VIF_CH_SRC_MIPI_1 = 1,
    VIF_CH_SRC_MIPI_2 = 2,
    VIF_CH_SRC_PARALLEL_SENSOR_0 = 3,
    VIF_CH_SRC_BT656_BT1120_ITU = 4,
    VIF_CH_SRC_BT656 = 5,
    VIF_CH_SRC_BT1120 = 6,
    VIF_CH_SRC_NONE = 7,
} VIF_CHANNEL_SOURCE_e;

typedef enum
{
    VIF_HDR_VC0 = 0,
    VIF_HDR_VC1 = 1,
    VIF_HDR_VC2 = 2,
    VIF_HDR_VC3 = 3,
} VIF_HDR_SOURCE_e;

typedef enum
{
    VIF_STROBE_POLARITY_HIGH_ACTIVE = 0,
    VIF_STROBE_POLARITY_LOW_ACTIVE = 1,
} VIF_STROBE_POLARITY_e;

typedef enum
{
    VIF_STROBE_VERTICAL_ACTIVE_START = 0,
    VIF_STROBE_VERTICAL_BLANKING_START = 1,
} VIF_STROBE_VERTICAL_START_e;

typedef enum
{
    VIF_STROBE_SHORT = 0,
    VIF_STROBE_LONG = 1,
} VIF_STROBE_MODE_e;

typedef enum
{
    VIF_SENSOR_POLARITY_HIGH_ACTIVE = 0,
    VIF_SENSOR_POLARITY_LOW_ACTIVE = 1,
} VIF_SENSOR_POLARITY_e;

typedef enum
{
    VIF_SENSOR_FORMAT_8BIT = 0,
    VIF_SENSOR_FORMAT_10BIT = 1,
    VIF_SENSOR_FORMAT_16BIT = 2,
    VIF_SENSOR_FORMAT_12BIT = 3,
} VIF_SENSOR_FORMAT_e;

typedef enum
{
    VIF_SENSOR_PIXEL_SHIFT_OFF = 0,
    VIF_SENSOR_PIXEL_SHIFT_2BIT = 1,
    VIF_SENSOR_PIXEL_SHIFT_4BIT = 2,
    VIF_SENSOR_PIXEL_SHIFT_6BIT = 3,
} VIF_SENSOR_PIXEL_BIT_SHIFT_e;

typedef enum
{
    VIF_SENSOR_INPUT_FORMAT_YUV422 = 0,
    VIF_SENSOR_INPUT_FORMAT_RGB = 1,
} VIF_SENSOR_INPUT_FORMAT_e;

typedef enum
{
    VIF_SENSOR_BIT_MODE_0 = 0,
    VIF_SENSOR_BIT_MODE_1 = 1,
    VIF_SENSOR_BIT_MODE_2 = 2,
    VIF_SENSOR_BIT_MODE_3 = 3,
} VIF_SENSOR_BIT_MODE_e;

typedef enum
{
    VIF_SENSOR_YC_SEPARATE = 0,
    VIF_SENSOR_YC_16BIT = 1,
} VIF_SENSOR_YC_INPUT_FORMAT_e;

typedef enum
{
    VIF_SENSOR_VS_FALLING_EDGE = 0,
    VIF_SENSOR_VS_FALLING_EDGE_DELAY_2_LINE = 1,
    VIF_SENSOR_VS_FALLING_EDGE_DELAY_1_LINE = 2,
    VIF_SENSOR_VS_RISING_EDGE = 3,
} VIF_SENSOR_VS_DELAY_e;

typedef enum
{
    VIF_SENSOR_HS_RISING_EDGE = 0,
    VIF_SENSOR_HS_FALLING_EDGE = 1,
} VIF_SENSOR_HS_DELAY_e;

typedef enum
{
    VIF_SENSOR_BT656_YC = 0,
    VIF_SENSOR_BT656_CY = 1,
} VIF_SENSOR_BT656_FORMAT_e;

typedef enum
{
    VIF_RGRG_GBGB = 0,
    VIF_GRGR_BGBG = 1,
    VIF_BGBG_GRGR = 2,
    VIF_GBGB_RGRG = 3,
} VIF_BAYER_MODE_e;

typedef enum
{
    VIF_BT656_EAV_DETECT = 0,
    VIF_BT656_SAV_DETECT = 1,
} VIF_BT656_CHANNEL_SELECT_e;

typedef enum
{
    VIF_BT656_VSYNC_DELAY_1LINE = 0,
    VIF_BT656_VSYNC_DELAY_2LINE = 1,
    VIF_BT656_VSYNC_DELAY_0LINE = 2,
    VIF_BT656_VSYNC_DELAY_BT656 = 3,
} VIF_BT656_VSYNC_DELAY_e;

typedef enum
{
    VIF_BT656_CH_MODE_1MULTIPLEX = 0,
    VIF_BT656_CH_MODE_2MULTIPLEX = 1,
    VIF_BT656_CH_MODE_4MULTIPLEX = 2,
} Vif_BT656_CHANNELMode_e;

typedef enum
{
    VIF_CLK_EDGE_SINGLE_UP = 0,
    VIF_CLK_EDGE_SINGLE_DOWN = 1,
    VIF_CLK_EDGE_DOUBLE = 2,
    VIF_CLK_EDGE_MAX = 3,
} VIF_BT656_CLKEDGE_e;

struct VifPatGenCfg_s
{
    u32 nWidth;
    u32 nHeight;
    u32 nFps;
};

typedef struct VifPatGenCfg_s VifPatGenCfg_t;

typedef enum
{
    VIF_CLK_POL_POS = 0,
    VIF_CLK_POL_NEG = 1,
} VIF_CLK_POL;

typedef enum
{
    VIF_PIN_POL_POS = 0,
    VIF_PIN_POL_NEG = 1,
} VIF_PIN_POL;

typedef enum
{
    VIF_PCLK_MIPI_0 = 0,
    VIF_PCLK_MIPI_1 = 1,
    VIF_PCLK_MIPI_2 = 2,
    VIF_PLCK_BT656_P0_0 = 4,
    VIF_PLCK_BT656_P0_1 = 5,
    VIF_PLCK_BT656_P1_0 = 6,
    VIF_PLCK_BT656_P1_1 = 7,
    VIF_PLCK_SENSOR = 8,
} VifPclk_e;

typedef enum
{
    VIF_MCLK_27M = 0,
    VIF_MCLK_72M = 1,
    VIF_MCLK_61P7M = 2,
    VIF_MCLK_54M = 3,
    VIF_MCLK_48M = 4,
    VIF_MCLK_43P2M = 5,
    VIF_MCLK_36M = 6,
    VIF_MCLK_24M = 7,
    VIF_MCLK_21P6M = 8,
    VIF_MCLK_12M = 9,
    VIF_MCLK_5P4M = 10,
    VIF_MCLK_LPLL = 11,
    VIF_MCLK_LPLL_DIV2 = 12,
    VIF_MCLK_LPLL_DIV4 = 13,
    VIF_MCLK_LPLL_DIV8 = 14,
} VifMclk_e;

typedef enum
{
    VIF_EXT_MCLK_12MHZ = 0,
    VIF_EXT_MCLK_18MHZ = 1,
    VIF_EXT_MCLK_27MHZ = 2,
    VIF_EXT_MCLK_36MHZ = 3,
    VIF_EXT_MCLK_54MHZ = 4,
    VIF_EXT_MCLK_108MHZ = 5,
    VIF_EXT_MCLK_MAX = 6,
} VifMclkExt_e;

typedef struct
{
    u32 uReceiveWidth;
    u32 uReceiveHeight;
} VifInfo_t;

typedef struct
{
    u8 nPadConfigMode;
    char nPadConfigName[32];
} VifPadConfig_t;

typedef struct
{
    u8 bEn;
    u8 nSrc;
    u8 nInputFmt;
    u8 nPixelFmt;
    u8 bHDR;
    u8 nVC;
    u8 bCrop;
    u32 nCropW;
    u32 nCropH;
    u32 nRecvW;
    u32 nRecvH;
    u32 nCropX;
    u32 nCropY;
} HalVifInfo_t;

typedef struct
{
    u32 uCrop_X;
    u32 uCrop_Y;
    u32 uCrop_W;
    u32 uCrop_H;
} VIFChnParam_t;

#endif
