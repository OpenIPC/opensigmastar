#ifndef _MHAL_CHIP_COMMON_ISPMID_PUB_LIBCAMERA_IQ_STRUCT_H_
#define _MHAL_CHIP_COMMON_ISPMID_PUB_LIBCAMERA_IQ_STRUCT_H_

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
    unsigned int sensor_id;
    unsigned char strSensor_id[32];
};

typedef struct MS_CAM_SENSOR_IDTYPE MS_CAM_SENSOR_IDTYPE;

struct MS_CAM_ROTATIONTYPE
{
    unsigned int nRotation;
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
    unsigned int u4Width;
    unsigned int u4Height;
    MS_CAM_SEN_BAYER BayerID;
    MS_CAM_ISP_DATAPRECISION Precision;
};

typedef struct MS_CAM_SENSORINFO MS_CAM_SENSORINFO;

typedef struct
{
    unsigned int SizeX;
    unsigned int SizeY;
    unsigned int IncRatio;
} MS_AWB_Sample_t;

typedef struct
{
    unsigned char uAvgR;
    unsigned char uAvgG;
    unsigned char uAvgB;
    unsigned char uAvgY;
} MS_AE_AVGS;

typedef struct
{
    unsigned int nBlkX;
    unsigned int nBlkY;
    MS_AE_AVGS nAvg[11520];
} ISP_AE_HW_STATISTICS_t;

typedef struct
{
    unsigned char uAvgR;
    unsigned char uAvgG;
    unsigned char uAvgB;
} MS_AWB_AVGS;

typedef struct
{
    unsigned int nBlkX;
    unsigned int nBlkY;
    MS_AWB_AVGS nAvg[11520];
} ISP_AWB_HW_STATISTICS_t;

typedef struct
{
    short unsigned int nHisto[128];
} ISP_HISTO_HW_STATISTICS_t;

typedef struct
{
    short unsigned int nHisto[256];
} ISP_RGBIR_HISTO_HW_STATISTICS_t;

typedef struct
{
    unsigned char high_iir[80];
    unsigned char low_iir[80];
    unsigned char luma[64];
    unsigned char sobel_v[80];
    unsigned char sobel_h[80];
    unsigned char ysat[48];
} MS_CAM_AF_STATS_ONE_ROW;

typedef struct
{
    unsigned int start_x;
    unsigned int start_y;
    unsigned int end_x;
    unsigned int end_y;
} MS_CAM_AF_WIN;

typedef struct
{
    unsigned char u8WindowIndex;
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
    short unsigned int iir1_a0;
    short unsigned int iir1_a1;
    short unsigned int iir1_a2;
    short unsigned int iir1_b1;
    short unsigned int iir1_b2;
    short unsigned int iir1_1st_low_clip;
    short unsigned int iir1_1st_high_clip;
    short unsigned int iir1_2nd_low_clip;
    short unsigned int iir1_2nd_high_clip;
    short unsigned int iir2_a0;
    short unsigned int iir2_a1;
    short unsigned int iir2_a2;
    short unsigned int iir2_b1;
    short unsigned int iir2_b2;
    short unsigned int iir2_1st_low_clip;
    short unsigned int iir2_1st_high_clip;
    short unsigned int iir2_2nd_low_clip;
    short unsigned int iir2_2nd_high_clip;
    short unsigned int u16IIR1_e1_en;
    short unsigned int u16IIR1_e1_a0;
    short unsigned int u16IIR1_e1_a1;
    short unsigned int u16IIR1_e1_a2;
    short unsigned int u16IIR1_e1_b1;
    short unsigned int u16IIR1_e1_b2;
    short unsigned int u16IIR1_e2_en;
    short unsigned int u16IIR1_e2_a0;
    short unsigned int u16IIR1_e2_a1;
    short unsigned int u16IIR1_e2_a2;
    short unsigned int u16IIR1_e2_b1;
    short unsigned int u16IIR1_e2_b2;
    short unsigned int u16IIR2_e1_en;
    short unsigned int u16IIR2_e1_a0;
    short unsigned int u16IIR2_e1_a1;
    short unsigned int u16IIR2_e1_a2;
    short unsigned int u16IIR2_e1_b1;
    short unsigned int u16IIR2_e1_b2;
    short unsigned int u16IIR2_e2_en;
    short unsigned int u16IIR2_e2_a0;
    short unsigned int u16IIR2_e2_a1;
    short unsigned int u16IIR2_e2_a2;
    short unsigned int u16IIR2_e2_b1;
    short unsigned int u16IIR2_e2_b2;
} MS_CAM_AF_FILTER_ATTR;

typedef struct
{
    short unsigned int u2Stawin_x_offset;
    short unsigned int u2Stawin_x_size;
    short unsigned int u2Stawin_y_offset;
    short unsigned int u2Stawin_y_size;
    short unsigned int u2WinIdx;
} MS_CAM_AE_HIST_WIN;

typedef struct
{
    short unsigned int u2CropX;
    short unsigned int u2CropY;
    short unsigned int u2CropW;
    short unsigned int u2CropH;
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
    unsigned char bSobelYSatEn;
    short unsigned int u16SobelYThd;
    unsigned char bIIRSquareAccEn;
    unsigned char bSobelSquareAccEn;
    short unsigned int u16IIR1Thd;
    short unsigned int u16IIR2Thd;
    short unsigned int u16SobelHThd;
    short unsigned int u16SobelVThd;
    unsigned char u8AFTblX[12];
    short unsigned int u16AFTblY[13];
} MS_CAM_AF_SILTER_SQ;

typedef enum
{
    MS_AF_ROI_MODE_NORMAL = 0,
    MS_AF_ROI_MODE_MATRIX = 1,
} MS_CAM_AF_ROI_MODE_e;

typedef struct
{
    MS_CAM_AF_ROI_MODE_e mode;
    unsigned int u32_vertical_block_number;
} MS_CAM_AF_ROI_MODE;

typedef struct
{
    unsigned int u32image_width;
    unsigned int u32image_height;
    unsigned int u32Node;
    unsigned int u32PixelDepth;
} MS_CAM_IMAGE_RESOLUTION;

typedef struct
{
    unsigned int u32enable;
    unsigned int u32image_width;
    unsigned int u32image_height;
    unsigned int u32physical_address;
    unsigned int u32Node;
} MS_CAM_ISP_OUT_IMAGE;

typedef struct
{
    unsigned int u32HdrRawEnable;
    unsigned int u32HdrRawImageWidth;
    unsigned int u32HdrRawImageHeight;
    unsigned int u32HdrRawPhysicalAddress;
    unsigned int u32HdrRawNode;
    unsigned int u32HdrRawPixelDepth;
} MS_CAM_HDR_RAW_IMAGE;

typedef struct
{
    unsigned int u32Pipe;
    unsigned int u32RawPhysicalAddress;
} MS_CAM_CAPTURE_RAW_IMAGE;

typedef struct
{
    long long unsigned int u64Pts;
    unsigned int u32Shutter;
    unsigned int u32SensorGain;
    unsigned int u32ColorTmp;
} MS_CAM_ISP_FRAME_META_INFO_T;

typedef struct
{
    signed char strIspRoot[64];
} MS_CAM_ISP_ROOT_PATH_T;

typedef struct
{
    unsigned char bCamEarlyAeDoneEn;
    short unsigned int nCamEarlyAeDoneRatio;
} MS_CAM_EARLY_AE_DONE_T;

typedef union
{
    ISP_AE_HW_STATISTICS_t stAeHwAvgStats;
    ISP_HISTO_HW_STATISTICS_t stHistoHwStats;
    ISP_RGBIR_HISTO_HW_STATISTICS_t stRgbIrHistoHwStats;
    int s32AEDebugLev;
    int s32AwbPerFrames;
    int s32AWBDebugLev;
    MS_CAM_AE_WIN_BLOCK_NUM stAeWinBlockNum;
    MS_CAM_AE_AWB_CROP_SIZE stAeCropSize;
    MS_CAM_AE_AWB_CROP_SIZE stAwbCropSize;
    MS_CAM_AE_HIST_WIN stAeHistWin;
    MS_CAM_EARLY_AE_DONE_T stEarlyAeDone;
    ISP_AWB_HW_STATISTICS_t stAwbHWStats;
    MS_AWB_Sample_t stAwbSample;
    MS_CAM_AF_STATS tAfInfo;
    MS_CAM_AF_WINDOW_TYPE_t tAFWindow;
    MS_CAM_AF_FILTER_ATTR tAfFilter;
    MS_CAM_AF_SILTER_SQ tAfFilterSq;
    MS_CAM_AF_ROI_MODE tAfRoiMode;
    MS_CAM_IMAGE_RESOLUTION tImageResolution;
    MS_CAM_ISP_OUT_IMAGE tISPOutImage;
    unsigned int uISPOutImageCount;
    MS_CAM_HDR_RAW_IMAGE tHdrRawImage;
    MS_CAM_CAPTURE_RAW_IMAGE tCaptureRawImage;
    Cus3AEnable_t stCus3AEnable;
    CusAEInitParam_t stCusAEInitParam;
    CusAEInfo_t stCusAEInfo;
    CusAEResult_t stCusAEResult;
    CusAWBInfo_t stCusAWBInfo;
    CusAWBResult_t stCusAWBResult;
    MS_CAM_ISP_FRAME_META_INFO_T stFrameMetaInfo;
    CusSensorI2cParam stSensorI2cParam;
    MS_CAM_ISP_ROOT_PATH_T stIspRoot;
} IspuData_u;

#endif
