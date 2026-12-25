#ifndef _IMPL_VIF_HAL_PUB_HAL_VIF_DATATYPE_PUB_H_
#define _IMPL_VIF_HAL_PUB_HAL_VIF_DATATYPE_PUB_H_

#include "cam_os_wrapper.h"

typedef enum
{
    E_VIF_DEVICE_TYPE_CHN = 0,
    E_VIF_DEVICE_TYPE_AFIFO = 1,
    E_VIF_DEVICE_TYPE_PIPE = 2,
    E_VIF_DEVICE_TYPE_WDMA = 3,
    E_VIF_DEVICE_TYPE_REAL_ISP = 4,
    E_VIF_DEVICE_TYPE_REAL_SCL = 5,
    E_VIF_DEVICE_TYPE_MAX = 6,
} VifDeviceType_e;

typedef enum
{
    E_VIF_SUBDEV_STATE_INVAILD = 0,
    E_VIF_SUBDEV_STATE_READY = 1,
    E_VIF_SUBDEV_STATE_USED = 2,
    E_VIF_SUBDEV_STATE_WORKING = 3,
    E_VIF_SUBDEV_STATE_MAX = 4,
} VifSubdevState_e;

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
    E_VIF_GROUP_SRC_MIPI_0 = 0,
    E_VIF_GROUP_SRC_PARALLEL_SENSOR_0 = 3,
    E_VIF_GROUP_SRC_BT656_BT1120_ITU = 4,
    E_VIF_GROUP_SRC_BT656 = 5,
    E_VIF_GROUP_SRC_BT1120 = 7,
    E_VIF_GROUP_SRC_PATTERN_GEN = 31,
    E_VIF_GROUP_SRC_NONE = 32,
} VifGroupSource_e;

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

typedef struct
{
    u32 uReceiveWidth;
    u32 uReceiveHeight;
} VifInfo_t;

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

typedef enum
{
    E_VIF_AFIFO_TRANSFOR_MODE_ONE_CHN = 0,
    E_VIF_AFIFO_TRANSFOR_MODE_MULTI_CHN = 1,
    E_VIF_AFIFO_TRANSFOR_MODE_MAX = 2,
} VifAfifoTransMode_e;

typedef enum
{
    E_VIF_AFIFO_TYPE_COMBINED = 0,
    E_VIF_AFIFO_TYPE_CH = 1,
} VifAFifoType_e;

typedef struct
{
    u32 PAT_ImgWidthM1;
    u32 PAT_ImgHeightM1;
    u32 PAT_VsLine;
    u32 PAT_HsPxl;
    u32 PAT_Hblank;
    u32 PAT_Vblank;
    u32 PAT_BlkWidthM1;
    u32 PAT_BlkHeightM1;
    u32 PAT_ColorInitIdx;
    u32 PAT_ColorPercent;
    u32 PAT_FrmChgRate;
    u32 PAT_FrmChgX;
    u32 PAT_FrmChgY;
    u32 PAT_TestYcSwap;
    u32 PAT_Dgen4PMode;
    u32 PAT_PatFdEn;
    u32 PAT_ChnNum;
} VifPatInfoParam_t;

enum vif_clk_type
{
    E_VIF_CLK_TYPE_ISP = 0,
    E_VIF_CLK_TYPE_MAX = 1,
};

typedef struct
{
    u64 u64pts;
    u32 u32prev_hwcount;
} VifFramePts_t;

typedef struct
{
    u32 WffStart;
    u32 WffSize;
} WdmaFifoBuffInfo_t;

typedef struct
{
    u8 u8ValidCnt;
    u8 u8WdmaInactive;
    u32 uWidth;
    u32 uHeight;
} WdmaInfo_t;

enum vif_irq_type
{
    E_VIF_IRQ_TYPE_VIF_FRONT = 0,
    E_VIF_IRQ_TYPE_VIF_DMA = 1,
    E_VIF_IRQ_TYPE_MAX = 2,
};

struct VifCmdqIf_s
{
    void (*RegW)(unsigned int, struct VifCmdqIf_s *, unsigned int, short unsigned int);
    void (*RegWM)(unsigned int, struct VifCmdqIf_s *, unsigned int, short unsigned int, short unsigned int);
    unsigned int (*RegWMaskMulti)(unsigned int, struct VifCmdqIf_s *, void *, short unsigned int);
    int (*RegPollWait)(unsigned int, struct VifCmdqIf_s *, unsigned int, short unsigned int, short unsigned int, unsigned int);
    void (*CmdDelay)(unsigned int, struct VifCmdqIf_s *, unsigned int);
};

typedef struct VifCmdqIf_s VifCmdqIf_t;

struct VifCmdqParam_s
{
    u32 IspDevId;
};

typedef struct VifCmdqParam_s VifCmdqParam_t;

#endif
