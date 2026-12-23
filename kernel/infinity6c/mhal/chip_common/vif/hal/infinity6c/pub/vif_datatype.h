#ifndef _MHAL_CHIP_COMMON_VIF_HAL_INFINITY6C_PUB_VIF_DATATYPE_H_
#define _MHAL_CHIP_COMMON_VIF_HAL_INFINITY6C_PUB_VIF_DATATYPE_H_

#include "cam_os_wrapper.h"
#include <linux/types.h>

typedef enum
{
    E_VIF_CHANNEL_0 = 0,
    E_VIF_CHANNEL_1 = 1,
    E_VIF_CHANNEL_2 = 2,
    E_VIF_CHANNEL_3 = 3,
    E_VIF_CHANNEL_4 = 4,
    E_VIF_CHANNEL_5 = 5,
    E_VIF_CHANNEL_6 = 6,
    E_VIF_CHANNEL_7 = 7,
    E_VIF_CHANNEL_8 = 8,
    E_VIF_CHANNEL_9 = 9,
    E_VIF_CHANNEL_10 = 10,
    E_VIF_CHANNEL_11 = 11,
    E_VIF_CHANNEL_NUM = 12,
} VifChannel_e;

typedef enum
{
    E_VIF_DISABLE = 0,
    E_VIF_ENABLE = 1,
} VifOnOff_e;

typedef enum
{
    E_VIF_FRAMERATE_FULL = 0,
    E_VIF_FRAMERATE_HALF = 1,
    E_VIF_FRAMERATE_QUARTER = 2,
    E_VIF_FRAMERATE_OCTANT = 3,
    E_VIF_FRAMERATE_THREE_QUARTERS = 4,
    E_VIF_FRAMERATE_MANUAL = 5,
    E_VIF_FRAMERATE_MAX = 6,
} VifFrameRate_e;

typedef enum
{
    E_VIF_CH_SRC_MIPI_0 = 0,
    E_VIF_CH_SRC_MIPI_1 = 1,
    E_VIF_CH_SRC_MIPI_2 = 2,
    E_VIF_CH_SRC_PARALLEL_SENSOR_0 = 3,
    E_VIF_CH_SRC_BT656_BT1120_ITU = 4,
    E_VIF_CH_SRC_BT656 = 5,
    E_VIF_CH_SRC_BT1120 = 7,
    E_VIF_CH_SRC_PATTERN_GEN = 31,
    E_VIF_CH_SRC_NONE = 32,
} VifChannelSource_e;

typedef enum
{
    E_VIF_SENSOR_POLARITY_HIGH_ACTIVE = 0,
    E_VIF_SENSOR_POLARITY_LOW_ACTIVE = 1,
} VifSensorPolarity_e;

typedef enum
{
    E_VIF_SENSOR_FORMAT_8BIT = 0,
    E_VIF_SENSOR_FORMAT_10BIT = 1,
    E_VIF_SENSOR_FORMAT_16BIT = 2,
    E_VIF_SENSOR_FORMAT_12BIT = 3,
} VifSensorFormat_e;

typedef enum
{
    E_VIF_SENSOR_PIXEL_SHIFT_OFF = 0,
    E_VIF_SENSOR_PIXEL_SHIFT_2BIT = 1,
    E_VIF_SENSOR_PIXEL_SHIFT_4BIT = 2,
    E_VIF_SENSOR_PIXEL_SHIFT_6BIT = 3,
} VifSensorPixelBitShift_e;

typedef enum
{
    E_VIF_SENSOR_INPUT_FORMAT_YUV422 = 0,
    E_VIF_SENSOR_INPUT_FORMAT_RGB = 1,
} VifSensorInputFormat_e;

typedef enum
{
    E_VIF_SENSOR_BIT_MODE_0 = 0,
    E_VIF_SENSOR_BIT_MODE_1 = 1,
    E_VIF_SENSOR_BIT_MODE_2 = 2,
    E_VIF_SENSOR_BIT_MODE_3 = 3,
} VifSensorBitMode_e;

typedef enum
{
    E_VIF_SENSOR_YC_SEPARATE = 0,
    E_VIF_SENSOR_YC_16BIT = 1,
} VifSensorYcInputFormat_e;

typedef enum
{
    E_VIF_SENSOR_HS_RISING_EDGE = 0,
    E_VIF_SENSOR_HS_FALLING_EDGE = 1,
} VifSensorHsDelay_e;

typedef enum
{
    E_VIF_RGRG_GBGB = 0,
    E_VIF_GRGR_BGBG = 1,
    E_VIF_BGBG_GRGR = 2,
    E_VIF_GBGB_RGRG = 3,
} VifBayerMode_e;

typedef enum
{
    E_VIF_BT656_VSYNC_DELAY_1LINE = 0,
    E_VIF_BT656_VSYNC_DELAY_2LINE = 1,
    E_VIF_BT656_VSYNC_DELAY_0LINE = 2,
    E_VIF_BT656_VSYNC_DELAY_BT656 = 3,
} VifBt656VsyncDelay_e;

typedef enum
{
    E_VIF_BUS_TYPE_PARL = 0,
    E_VIF_BUS_TYPE_MIPI = 1,
    E_VIF_BUS_TYPE_BT601 = 2,
    E_VIF_BUS_TYPE_BT656 = 3,
    E_VIF_BUS_TYPE_BT1120 = 4,
    E_VIF_BUS_TYPE_MAX = 5,
} VifBusType_e;

typedef enum
{
    E_VIF_BT656_CH_MODE_1MULTIPLEX = 0,
    E_VIF_BT656_CH_MODE_2MULTIPLEX = 1,
    E_VIF_BT656_CH_MODE_4MULTIPLEX = 2,
} VifBt656ChannelMode_e;

typedef enum
{
    E_VIF_CLK_EDGE_SINGLE_UP = 0,
    E_VIF_CLK_EDGE_SINGLE_DOWN = 1,
    E_VIF_CLK_EDGE_DOUBLE = 2,
    E_VIF_CLK_EDGE_MAX = 3,
} VifBt656ClkEdge_e;

struct VifPatGenCfg_s
{
    u32 nWidth;
    u32 nHeight;
    u32 nFps;
    u32 nFieldModeEnable;
    u8 nColorPer;
    u8 nChn;
    u8 nEnable;
    u8 RESERVED;
    VifSensorInputFormat_e eInputFmt;
    VifBayerMode_e eBayerID;
    VifSensorFormat_e eSensorFormat_e;
};

typedef struct VifPatGenCfg_s VifPatGenCfg_t;

typedef enum
{
    E_VIF_PCLK_MIPI_0 = 0,
    E_VIF_PCLK_MIPI_1 = 1,
    E_VIF_PCLK_MIPI_2 = 2,
    E_VIF_PLCK_BT656_P0_0 = 4,
    E_VIF_PLCK_BT656_P0_1 = 5,
    E_VIF_PLCK_BT656_P1_0 = 6,
    E_VIF_PLCK_BT656_P1_1 = 7,
    E_VIF_PLCK_SENSOR = 8,
} VifPclk_e;

typedef enum
{
    E_VIF_MCLK_27M = 0,
    E_VIF_MCLK_72M = 1,
    E_VIF_MCLK_61P7M = 2,
    E_VIF_MCLK_54M = 3,
    E_VIF_MCLK_48M = 4,
    E_VIF_MCLK_43P2M = 5,
    E_VIF_MCLK_36M = 6,
    E_VIF_MCLK_24M = 7,
    E_VIF_MCLK_21P6M = 8,
    E_VIF_MCLK_12M = 9,
    E_VIF_MCLK_5P4M = 10,
    E_VIF_MCLK_LPLL = 11,
    E_VIF_MCLK_LPLL_DIV2 = 12,
    E_VIF_MCLK_LPLL_DIV4 = 13,
    E_VIF_MCLK_LPLL_DIV8 = 14,
} VifMclk_e;

typedef struct
{
    u32 uReceiveWidth;
    u32 uReceiveHeight;
} VifInfo_t;

typedef enum
{
    E_VIF_EVENT_FRAME_START_INT_CB = 0,
    E_VIF_EVENT_FRAME_END_INT_CB = 1,
    E_VIF_EVENT_LINE_CNT0_INT_CB = 2,
    E_VIF_EVENT_LINE_CNT1_INT_CB = 3,
    E_VIF_EVENT_IRLED_START_INT_CB = 4,
    E_VIF_EVENT_IRLED_END_INT_CB = 5,
    E_VIF_EVENT_FIFO_FULL_CB = 6,
    E_VIF_EVENT_WDMA_INPUT_OVER_SIZE_CB = 7,
    E_VIF_EVENT_WDMA_DOUBLE_VSYNC_CB = 8,
    E_VIF_EVENT_WDMA_LINE_COUNT_HIT_CB = 9,
    E_VIF_EVENT_WDMA_FRAME_START_CB = 10,
    E_VIF_EVENT_CB_NUM = 11,
} VifEventCbType_e;

typedef enum
{
    E_VIF_FRAME_EVENT_WDMA_INPUT_OVER_SIZE_CB = 0,
    E_VIF_FRAME_EVENT_WDMA_DOUBLE_VSYNC_CB = 1,
    E_VIF_FRAME_EVENT_WDMA_FRAME_START_CB = 2,
    E_VIF_FRAME_EVENT_WDMA_DONE_CB = 3,
    E_VIF_FRAME_EVENT_WDMA_LINE_CNT_CB = 4,
    E_VIF_FRAME_EVENT_CB_NUM = 5,
} VifFrameEventCbType_e;

typedef enum
{
    E_VIF_DUAL_SNR_RT_PWM_SYNC = 0,
    E_VIF_DUAL_SNR_RT_PWM_PIN = 1,
    E_VIF_DUAL_SNR_RT_PWM_SR0 = 2,
    E_VIF_DUAL_SNR_RT_PWM_SR1 = 3,
    E_VIF_DUAL_SNR_RT_PWM_CYCLE = 4,
    E_VIF_DUAL_SNR_RT_MAX = 5,
} VifDualSnrPWMConfig_e;

typedef struct
{
    u8 nPadConfigMode;
    char nPadConfigName[32];
} VifPadConfig_t;

typedef struct
{
    u8 nDualSNR_PWMConfig;
    char nDualSNR_PWMName[32];
} DualSNR_PWMConfig_t;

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
    u32 nRecvTotalW;
    u32 nRecvTotalH;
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

typedef enum
{
    E_VIF_AFIFO_TYPE_COMBINED = 0,
    E_VIF_AFIFO_TYPE_CH = 1,
} VifAFifoType_e;

typedef enum
{
    E_VIF_ISR_WDMA_DONE = 0,
    E_VIF_ISR_WDMA_LINECNT0 = 1,
    E_VIF_ISR_WDMA_FRAME_START = 2,
    E_VIF_ISR_WDMA_NUM = 3,
} VifIsrType_e;

#endif
