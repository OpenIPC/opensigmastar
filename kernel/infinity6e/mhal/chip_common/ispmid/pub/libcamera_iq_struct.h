#ifndef _CHIP_COMMON_ISPMID_PUB_LIBCAMERA_IQ_STRUCT_H_
#define _CHIP_COMMON_ISPMID_PUB_LIBCAMERA_IQ_STRUCT_H_

#include "../../common/mhal_common.h"
#include "libcamera_cus3a.h"

typedef enum
{
    CAMSENSOR_M0F0R0 = 0,
    CAMSENSOR_M1F0R0 = 1,
    CAMSENSOR_M0F1R0 = 2,
    CAMSENSOR_M1F1R0 = 3,
    CAMSENSOR_M0F0R1 = 4,
    CAMSENSOR_M1F0R1 = 5,
    CAMSENSOR_M0F1R1 = 6,
    CAMSENSOR_M1F1R1 = 7,
} MS_MIRRORFLIPTYPE;

struct MS_CAM_MIRRORFLIPTYPE
{
    MS_MIRRORFLIPTYPE eMirrorFlip;
};

typedef struct MS_CAM_MIRRORFLIPTYPE MS_CAM_MIRRORFLIPTYPE;

struct MS_CAM_SENSOR_IDTYPE
{
    MS_U32 sensor_id;
    MS_U8 strSensor_id[32];
};

typedef struct MS_CAM_SENSOR_IDTYPE MS_CAM_SENSOR_IDTYPE;

struct MS_CAM_ROTATIONTYPE
{
    MS_U32 nRotation;
};

typedef struct MS_CAM_ROTATIONTYPE MS_CAM_ROTATIONTYPE;

typedef enum
{
    CAMSENSOR_NO_MIRROR_FLIP = 0,
    CAMSENSOR_FLIP = 1,
    CAMSENSOR_MIRROR = 2,
    CAMSENSOR_MIRROR_FLIP = 3,
} MS_MIRRORTYPE;

struct MS_CAM_MIRRORTYPE
{
    MS_MIRRORTYPE eMirror;
};

typedef struct MS_CAM_MIRRORTYPE MS_CAM_MIRRORTYPE;

typedef enum
{
    MS_CAM_BAYER_RG = 0,
    MS_CAM_BAYER_GR = 1,
    MS_CAM_BAYER_BG = 2,
    MS_CAM_BAYER_GB = 3,
} MS_CAM_SEN_BAYER;

typedef enum
{
    MS_CAM_ISP_DATAPRECISION_8 = 0,
    MS_CAM_ISP_DATAPRECISION_10 = 1,
    MS_CAM_ISP_DATAPRECISION_12 = 2,
    MS_CAM_ISP_DATAPRECISION_16 = 3,
} MS_CAM_ISP_DATAPRECISION;

struct MS_CAM_SENSORINFO
{
    MS_U32 u4Width;
    MS_U32 u4Height;
    MS_CAM_SEN_BAYER BayerID;
    MS_CAM_ISP_DATAPRECISION Precision;
};

typedef struct MS_CAM_SENSORINFO MS_CAM_SENSORINFO;

typedef struct
{
    MS_U32 SizeX;
    MS_U32 SizeY;
    MS_U32 IncRatio;
} MS_AWB_Sample_t;

typedef struct
{
    MS_U8 uAvgR;
    MS_U8 uAvgG;
    MS_U8 uAvgB;
    MS_U8 uAvgY;
} MS_AE_AVGS;

typedef struct
{
    MS_U32 nBlkX;
    MS_U32 nBlkY;
    MS_AE_AVGS nAvg[11520];
} ISP_AE_HW_STATISTICS_t;

typedef struct
{
    MS_U8 uAvgR;
    MS_U8 uAvgG;
    MS_U8 uAvgB;
} MS_AWB_AVGS;

typedef struct
{
    MS_U32 nBlkX;
    MS_U32 nBlkY;
    MS_AWB_AVGS nAvg[11520];
} ISP_AWB_HW_STATISTICS_t;

typedef struct
{
    MS_U16 nHisto[128];
} ISP_HISTO_HW_STATISTICS_t;

typedef struct
{
    MS_U16 nHisto[256];
} ISP_RGBIR_HISTO_HW_STATISTICS_t;

typedef struct
{
    MS_U8 high_iir[80];
    MS_U8 low_iir[80];
    MS_U8 luma[64];
    MS_U8 sobel_v[80];
    MS_U8 sobel_h[80];
    MS_U8 ysat[48];
} MS_CAM_AF_STATS_ONE_ROW;

typedef struct
{
    MS_U32 start_x;
    MS_U32 start_y;
    MS_U32 end_x;
    MS_U32 end_y;
} MS_CAM_AF_WIN;

typedef struct
{
    MS_U8 u8WindowIndex;
    MS_CAM_AF_WIN stParaAPI;
} MS_CAM_AF_WINDOW_TYPE_t;

typedef struct
{
    MS_CAM_AF_STATS_ONE_ROW af_stats[16];
} MS_CAM_AF_STATS;

typedef struct
{
    MS_CAM_AF_STATS_ONE_ROW af_stats[16];
} ISP_AF_HW_STATSISTICS_t;

typedef struct
{
    MS_U16 u16Coeff[70];
} MS_CAM_AF_FILTER_ATTR;

typedef struct
{
    MS_U16 u2Stawin_x_offset;
    MS_U16 u2Stawin_x_size;
    MS_U16 u2Stawin_y_offset;
    MS_U16 u2Stawin_y_size;
    MS_U16 u2WinIdx;
} MS_CAM_AE_HIST_WIN;

typedef struct
{
    MS_U16 u2CropX;
    MS_U16 u2CropY;
    MS_U16 u2CropW;
    MS_U16 u2CropH;
} MS_CAM_AE_AWB_CROP_SIZE;

typedef enum
{
    MS_AE_16x24 = 0,
    MS_AE_32x24 = 1,
    MS_AE_64x48 = 2,
    MS_AE_64x45 = 3,
    MS_AE_128x80 = 4,
    MS_AE_128x90 = 5,
    MS_AE_32x32 = 6,
} MS_CAM_AE_WIN_BLOCK_NUM;

typedef struct
{
    MS_BOOL bSobelYSatEn;
    MS_U16 u16SobelYThd;
    MS_BOOL bIIRSquareAccEn;
    MS_BOOL bSobelSquareAccEn;
    MS_U16 u16IIR1Thd;
    MS_U16 u16IIR2Thd;
    MS_U16 u16SobelHThd;
    MS_U16 u16SobelVThd;
    MS_U8 u8AFTblX[12];
    MS_U16 u16AFTblY[13];
} MS_CAM_AF_SILTER_SQ;

typedef enum
{
    MS_AF_ROI_MODE_NORMAL = 0,
    MS_AF_ROI_MODE_MATRIX = 1,
} MS_CAM_AF_ROI_MODE_e;

typedef struct
{
    MS_CAM_AF_ROI_MODE_e mode;
    MS_U32 u32_vertical_block_number;
} MS_CAM_AF_ROI_MODE;

typedef struct
{
    MS_U8 r;
    MS_U8 g;
    MS_U8 b;
} MS_CAM_AF_YPARAM;

typedef enum
{
    MS_AF_SOURCE_FROM_SE_OBC_BF_HDR = 2,
    MS_AF_SOURCE_FROM_SE_WBG_BF_HDR = 3,
    MS_AF_SOURCE_FROM_ALSC_AF_HDR = 4,
    MS_AF_SOURCE_FROM_WBG_AF_HDR = 5,
    MS_AF_SOURCE_FROM_LE_OBC_BF_HDR = 6,
    MS_AF_SOURCE_FROM_LE_WBG_BF_HDR = 7,
} MS_CAM_AF_SOURCE_e;

typedef struct
{
    MS_U32 u32image_width;
    MS_U32 u32image_height;
    MS_U32 u32Node;
    MS_U32 u32PixelDepth;
} MS_CAM_IMAGE_RESOLUTION;

typedef struct
{
    MS_U32 u32enable;
    MS_U32 u32image_width;
    MS_U32 u32image_height;
    MS_U32 u32physical_address;
    MS_U32 u32Node;
} MS_CAM_ISP_OUT_IMAGE;

typedef struct
{
    MS_U32 u32HdrRawEnable;
    MS_U32 u32HdrRawImageWidth;
    MS_U32 u32HdrRawImageHeight;
    MS_U32 u32HdrRawPhysicalAddress;
    MS_U32 u32HdrRawNode;
    MS_U32 u32HdrRawPixelDepth;
} MS_CAM_HDR_RAW_IMAGE;

typedef struct
{
    MS_U32 u32Pipe;
    MS_U32 u32RawPhysicalAddress;
} MS_CAM_CAPTURE_RAW_IMAGE;

typedef struct
{
    MS_U64 u64Pts;
    MS_U32 u32Shutter;
    MS_U32 u32SensorGain;
    MS_U32 u32ColorTmp;
} MS_CAM_ISP_FRAME_META_INFO_T;

typedef struct
{
    MS_S8 strIspRoot[64];
} MS_CAM_ISP_ROOT_PATH_T;

typedef union
{
    ISP_AE_HW_STATISTICS_t stAeHwAvgStats;
    ISP_HISTO_HW_STATISTICS_t stHistoHwStats;
    ISP_RGBIR_HISTO_HW_STATISTICS_t stRgbIrHistoHwStats;
    MS_S32 s32AEDebugLev;
    MS_S32 s32AwbPerFrames;
    MS_S32 s32AWBDebugLev;
    MS_CAM_AE_WIN_BLOCK_NUM stAeWinBlockNum;
    MS_CAM_AE_AWB_CROP_SIZE stAeCropSize;
    MS_CAM_AE_AWB_CROP_SIZE stAwbCropSize;
    MS_CAM_AE_HIST_WIN stAeHistWin;
    ISP_AWB_HW_STATISTICS_t stAwbHWStats;
    MS_AWB_Sample_t stAwbSample;
    MS_CAM_AF_STATS tAfInfo;
    MS_CAM_AF_WINDOW_TYPE_t tAFWindow;
    MS_CAM_AF_FILTER_ATTR tAfFilter;
    MS_CAM_AF_SILTER_SQ tAfFilterSq;
    MS_CAM_AF_ROI_MODE tAfRoiMode;
    MS_CAM_AF_YPARAM tAfYParam;
    MS_CAM_AF_SOURCE_e tAfSource;
    MS_S32 s32AFDebugLev;
    MS_CAM_IMAGE_RESOLUTION tImageResolution;
    MS_CAM_ISP_OUT_IMAGE tISPOutImage;
    MS_U32 uISPOutImageCount;
    MS_CAM_HDR_RAW_IMAGE tHdrRawImage;
    MS_CAM_CAPTURE_RAW_IMAGE tCaptureRawImage;
    Cus3AEnable_t stCus3AEnable;
    CusAEInitParam_t stCusAEInitParam;
    CusAEInfo_t stCusAEInfo __attribute__((aligned(1)));
    CusAEResult_t stCusAEResult __attribute__((aligned(1)));
    CusAWBInfo_t stCusAWBInfo __attribute__((aligned(1)));
    CusAWBResult_t stCusAWBResult;
    CusAFInfo_t stCusAFInfo __attribute__((aligned(1)));
    CusAfResult_t stCusAfResult __attribute__((aligned(1)));
    MS_CAM_ISP_FRAME_META_INFO_T stFrameMetaInfo;
    CusSensorI2cParam stSensorI2cParam;
    MS_CAM_ISP_ROOT_PATH_T stIspRoot;
} __attribute__((aligned(8))) IspuData_u;

#endif
