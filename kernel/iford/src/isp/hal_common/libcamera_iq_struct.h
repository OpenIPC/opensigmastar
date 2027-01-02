#ifndef _IMPL_ISP_HAL_COMMON_LIBCAMERA_IQ_STRUCT_H_
#define _IMPL_ISP_HAL_COMMON_LIBCAMERA_IQ_STRUCT_H_

#include "mi_common_datatype.h"
#include "mi_isp_hw_dep_datatype.h"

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

struct MS_CAM_ROTATIONTYPE
{
    MI_U32 nRotation;
};

typedef struct MS_CAM_ROTATIONTYPE MS_CAM_ROTATIONTYPE;

typedef struct
{
    MI_U32 SizeX;
    MI_U32 SizeY;
    MI_U32 IncRatio;
} MS_AWB_Sample_t;

typedef struct
{
    MI_U8 uAvgR;
    MI_U8 uAvgG;
    MI_U8 uAvgB;
    MI_U8 uAvgY;
} MS_AE_AVGS;

typedef struct
{
    MI_U32 nBlkX;
    MI_U32 nBlkY;
    MS_AE_AVGS nAvg[11520];
} ISP_AE_HW_STATISTICS_t;

typedef struct
{
    MI_U8 uAvgR;
    MI_U8 uAvgG;
    MI_U8 uAvgB;
} MS_AWB_AVGS;

typedef struct
{
    MI_U32 nBlkX;
    MI_U32 nBlkY;
    MS_AWB_AVGS nAvg[11520];
} ISP_AWB_HW_STATISTICS_t;

typedef struct
{
    MI_U16 nHisto[128];
} ISP_HISTO_HW_STATISTICS_t;

typedef struct
{
    MI_U16 nHisto[256];
} ISP_RGBIR_HISTO_HW_STATISTICS_t;

typedef struct
{
    MI_U16 nHisto[256];
} ISP_VIP_HISTO_HW_STATISTICS_t;

typedef struct
{
    MI_U8 high_iir[80];
    MI_U8 low_iir[80];
    MI_U8 luma[80];
    MI_U8 sobel_v[80];
    MI_U8 sobel_h[80];
    MI_U8 ysat[48];
} MS_CAM_AF_STATS_ONE_ROW;

typedef enum
{
    MS_AF_ROI_MODE_NORMAL = 0,
    MS_AF_ROI_MODE_MATRIX = 1,
} MS_CAM_AF_ROI_MODE_e;

typedef struct
{
    MI_U32 start_x;
    MI_U32 start_y;
    MI_U32 end_x;
    MI_U32 end_y;
} MS_CAM_AF_WIN;

typedef struct
{
    MS_CAM_AF_ROI_MODE_e mode;
    MI_U32 u32_vertical_block_number;
    MS_CAM_AF_WIN stParaAPI[16];
} MS_CAM_AF_WINDOW_TYPE_t;

typedef struct
{
    MI_U32 u32Src1Cnt[16];
    MI_U32 u32Src2Cnt[16];
} MS_CAM_AF_WIN_PX_CNT_ONE_ROW;

typedef struct
{
    MS_CAM_AF_WIN_PX_CNT_ONE_ROW win_px_cnt[16];
} MS_CAM_AF_WIN_PX_CNT_TYPE_t;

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
    MI_U16 u16Coeff[70];
} MS_CAM_AF_FILTER_ATTR;

typedef struct
{
    MI_U16 u2Stawin_x_offset;
    MI_U16 u2Stawin_x_size;
    MI_U16 u2Stawin_y_offset;
    MI_U16 u2Stawin_y_size;
    MI_U16 u2WinIdx;
} MS_CAM_AE_HIST_WIN;

typedef struct
{
    MI_U16 u2CropX;
    MI_U16 u2CropY;
    MI_U16 u2CropW;
    MI_U16 u2CropH;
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
    MI_U8 r;
    MI_U8 g;
    MI_U8 b;
} MS_CAM_AF_YPARAM;

typedef enum
{
    MS_AF_SOURCE_BF_3DNR_AF_HDR = 0,
    MS_AF_SOURCE_INSIDE_CI = 1,
    MS_AF_SOURCE_FROM_SE_OBC_BF_HDR = 2,
    MS_AF_SOURCE_FROM_SE_ALSC_AF_HDR = 4,
    MS_AF_SOURCE_FROM_ME_OBC_BF_HDR = 6,
    MS_AF_SOURCE_FROM_LE_OBC_BF_HDR = 8,
} MS_CAM_AF_SOURCE_e;

typedef enum
{
    E_AE_SOURCE_FROM_SE_OBC_BF_HDR = 2,
    E_AE_SOURCE_FROM_SE_WBG_BF_HDR = 3,
    E_AE_SOURCE_FROM_SE_ALSC_AF_HDR = 4,
    E_AE_SOURCE_FROM_SE_WBG_AF_HDR = 5,
    E_AE_SOURCE_FROM_ME_OBC_BF_HDR = 6,
    E_AE_SOURCE_FROM_ME_WBG_BF_HDR = 7,
    E_AE_SOURCE_FROM_LE_OBC_BF_HDR = 8,
    E_AE_SOURCE_FROM_LE_WBG_BF_HDR = 9,
    E_AE_SOURCE_FROM_RDMA_OUT = 10,
} MS_CAM_AE_SOURCE_e;

typedef enum
{
    MS_HISTO_SOURCE_FROM_SE_DECOMP_BF_HDR = 0,
    MS_HISTO_SOURCE_FROM_SE_HSY_AF_HDR = 1,
    MS_HISTO_SOURCE_FROM_SE_OBC_BF_HDR = 2,
    MS_HISTO_SOURCE_FROM_SE_WBG_BF_HDR = 3,
    MS_HISTO_SOURCE_FROM_SE_ALSC_AF_HDR = 4,
    MS_HISTO_SOURCE_FROM_SE_WBG_AF_HDR = 5,
    MS_HISTO_SOURCE_FROM_ME_OBC_BF_HDR = 6,
    MS_HISTO_SOURCE_FROM_ME_WBG_BF_HDR = 7,
    MS_HISTO_SOURCE_FROM_LE_OBC_BF_HDR = 8,
    MS_HISTO_SOURCE_FROM_LE_WBG_BF_HDR = 9,
    MS_HISTO_SOURCE_FROM_SE_CT_AF_HDR = 10,
} MS_CAM_HISTO_SOURCE_e;

typedef enum
{
    E_AWB_SOURCE_SE_OBC_BF_HDR = 2,
    E_AWB_SOURCE_SE_ALSC_AF_HDR = 4,
    E_AWB_SOURCE_ME_OBC_BF_HDR = 6,
    E_AWB_SOURCE_LE_OBC_BF_HDR = 8,
    E_AWB_SOURCE_FROM_RDMA_OUT = 10,
} MS_CAM_AWB_SOURCE_e;

typedef struct
{
    MS_CAM_AWB_SOURCE_e eAwbSrcSE;
    MS_CAM_AWB_SOURCE_e eAwbSrcME;
    MS_CAM_AWB_SOURCE_e eAwbSrcLE;
} MS_CAM_AWB_SOURCE_Exposure_t;

typedef struct
{
    MI_U32 u32image_width;
    MI_U32 u32image_height;
    MI_U32 u32Node;
    MI_U32 u32PixelDepth;
} MS_CAM_IMAGE_RESOLUTION;

typedef struct
{
    MI_U32 u32enable;
    MI_U32 u32image_width;
    MI_U32 u32image_height;
    MI_U64 u64physical_address;
    MI_U32 u32Node;
} MS_CAM_ISP_OUT_IMAGE;

typedef struct
{
    MI_U32 u32HdrRawEnable;
    MI_U32 u32HdrRawImageWidth;
    MI_U32 u32HdrRawImageHeight;
    MI_U64 u64HdrRawPhysicalAddress;
    MI_U32 u32HdrRawNode;
    MI_U32 u32HdrRawPixelDepth;
} MS_CAM_HDR_RAW_IMAGE;

typedef struct
{
    MI_U32 u32Pipe;
    MI_U64 u64RawPhysicalAddress;
} MS_CAM_CAPTURE_RAW_IMAGE;

typedef struct
{
    MI_U64 u64Pts;
    MI_U32 u32Shutter;
    MI_U32 u32SensorGain;
    MI_U32 u32ColorTmp;
} MS_CAM_ISP_FRAME_META_INFO_T;

typedef struct
{
    MI_S8 strIspRoot[64];
} MS_CAM_ISP_ROOT_PATH_T;

typedef struct
{
    MI_BOOL bCamEarlyAwbDoneEn;
    MI_U16 nCamEarlyAwbDoneRatio;
} MS_CAM_EARLY_AWB_DONE_T;

typedef enum
{
    MS_AE_STATS_PP_TYPE_MERGE_AVG = 0,
    MS_AE_STATS_PP_TYPE_SEP = 1,
    MS_AE_STATS_PP_TYPE_MAX = 2,
} MS_CAM_AE_STATS_POST_PROCESSING_e;

typedef enum
{
    MS_AWB_STATS_PP_TYPE_MERGE_LINE_INTERLEAVE = 0,
    MS_AWB_STATS_PP_TYPE_SEP = 1,
    MS_AWB_STATS_PP_TYPE_MAX = 2,
} MS_CAM_AWB_STATS_POST_PROCESSING_e;

typedef union
{
    ISP_AE_HW_STATISTICS_t stAeHwAvgStats;
    ISP_HISTO_HW_STATISTICS_t stHistoHwStats;
    ISP_RGBIR_HISTO_HW_STATISTICS_t stRgbIrHistoHwStats;
    ISP_VIP_HISTO_HW_STATISTICS_t stVipHistoHwStats;
    MI_S32 s32AEDebugLev;
    MI_S32 s32AwbPerFrames;
    MI_S32 s32AWBDebugLev;
    MS_CAM_AE_WIN_BLOCK_NUM stAeWinBlockNum;
    MS_CAM_AE_AWB_CROP_SIZE stAeCropSize;
    MS_CAM_AE_AWB_CROP_SIZE stAwbCropSize;
    MS_CAM_AE_HIST_WIN stAeHistWin;
    ISP_AWB_HW_STATISTICS_t stAwbHWStats;
    MS_AWB_Sample_t stAwbSample;
    MS_CAM_EARLY_AWB_DONE_T stEarlyAwbDone;
    MS_CAM_AF_STATS tAfInfo;
    MS_CAM_AF_WINDOW_TYPE_t tAFWindow;
    MS_CAM_AF_WIN_PX_CNT_TYPE_t tAFWindowPixelCount;
    MS_CAM_AF_FILTER_ATTR tAfFilter;
    MS_CAM_AF_YPARAM tAfYParam;
    MS_CAM_AF_SOURCE_e tAfSource;
    MS_CAM_AE_SOURCE_e tAeSource;
    MS_CAM_HISTO_SOURCE_e tHistoSource;
    MS_CAM_AWB_SOURCE_Exposure_t tAwbSource;
    MI_S32 s32AFDebugLev;
    MS_CAM_AE_AWB_CROP_SIZE stInputSize;
    MS_CAM_IMAGE_RESOLUTION tImageResolution;
    MS_CAM_ISP_OUT_IMAGE tISPOutImage;
    MI_U32 uISPOutImageCount;
    MS_CAM_HDR_RAW_IMAGE tHdrRawImage;
    MS_CAM_CAPTURE_RAW_IMAGE tCaptureRawImage;
    CusInject3AEnable_t stCusInject3AEnable;
    Cus3AEnable_t stCus3AEnable;
    CusAEInitParam_t stCusAEInitParam;
    CusAEInfo_t stCusAEInfo __attribute__((aligned(1)));
    CusAEResult_t stCusAEResult __attribute__((aligned(1)));
    CusAWBInfo_t stCusAWBInfo __attribute__((aligned(1)));
    CusAWBResult_t stCusAWBResult;
    CusAFInfo_t stCusAFInfo __attribute__((aligned(1)));
    CusAfResult_t stCusAfResult __attribute__((aligned(1)));
    MS_CAM_AE_STATS_POST_PROCESSING_e eAeStatsPostProcessing;
    MS_CAM_AWB_STATS_POST_PROCESSING_e eAwbStatsPostProcessing;
    MS_CAM_ISP_FRAME_META_INFO_T stFrameMetaInfo;
    CusSensorI2cParam_t stSensorI2cParam;
    MS_CAM_ISP_ROOT_PATH_T stIspRoot;
    CusAeOpMode_e eAeOpMode;
    MI_U32 uDoAeCount;
    MI_U32 uIqSize;
    MI_PTR pCfgBufHnd;
} __attribute__((aligned(8))) IspuData_u;

#endif
