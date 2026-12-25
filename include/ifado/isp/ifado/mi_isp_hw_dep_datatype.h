#ifndef _MI_ISP_HW_DEP_DATATYPE_H_
#define _MI_ISP_HW_DEP_DATATYPE_H_

#include "mi_common.h"
#include "mi_sys_datatype.h"
#include "mi_isp_af_datatype.h"
#include "mi_isp_iq_datatype.h"

#define MI_ISP_NAME ISP_MUFFIN
#define SENSOR_ID_CHAR_SIZE 32
#define ROOT_PATH_STRING_SIZE 64
#define AE_HW_STAT_BLOCK 128 * 90
#define AWB_HW_STAT_BLOCK 128 * 90
#define HISTO_HW_STAT_BIN 128
#define RGBIR_HISTO_HW_STAT_BIN 256
#define YUV_HISTO_HW_STAT_BIN 256
#define AF_STATS_IIR_1_SIZE 5
#define AF_STATS_IIR_2_SIZE 5
#define AF_STATS_LUMA_SIZE 5
#define AF_STATS_FIR_V_SIZE 5
#define AF_STATS_FIR_H_SIZE 5
#define AF_STATS_YSAT_SIZE 3
#define AF_STATS_VERTICAL_BLOCK_MAX 16

typedef struct
{
    MI_U8 u8AvgR;
    MI_U8 u8AvgG;
    MI_U8 u8AvgB;
    MI_U8 u8AvgY;
} MI_ISP_AE_AVGS;

typedef struct
{
    MI_U32 nBlkX;
    MI_U32 nBlkY;
    MI_ISP_AE_AVGS nAvg[AE_HW_STAT_BLOCK];
} MI_ISP_AE_HW_STATISTICS_t;

typedef struct
{
    MI_U8 u8AvgR;
    MI_U8 u8AvgG;
    MI_U8 u8AvgB;
} MI_ISP_AWB_AVGS;

typedef struct
{
    MI_U32 nBlkX;
    MI_U32 nBlkY;
    MI_ISP_AWB_AVGS nAvg[AE_HW_STAT_BLOCK];
} MI_ISP_AWB_HW_STATISTICS_t;

typedef struct
{
    MI_U16 nHisto[HISTO_HW_STAT_BIN];
} MI_ISP_HISTO_HW_STATISTICS_t;

typedef struct
{
    MI_U16 nHisto[RGBIR_HISTO_HW_STAT_BIN];
} MI_ISP_RGBIR_HISTO_HW_STATISTICS_t;

typedef struct
{
    MI_U16 nHisto[RGBIR_HISTO_HW_STAT_BIN];
} MI_ISP_YUV_HISTO_HW_STATISTICS_t;

typedef struct
{
    MI_BOOL bAE;
    MI_BOOL bAWB;
    MI_BOOL bAF;
} Cus3AEnable_t;

typedef struct
{
    MI_BOOL bInject3A;
} CusInject3AEnable_t;

typedef enum
{
    AE_STATS_PP_TYPE_MERGE_AVG,
    AE_STATS_PP_TYPE_SEP,
    AE_STATS_PP_TYPE_MAX,
} CusAeStatsPostProcessing_e;

typedef enum
{
    AWB_STATS_PP_TYPE_MERGE_LINE_INTERLEAVE,
    AWB_STATS_PP_TYPE_SEP,
    AWB_STATS_PP_TYPE_MAX,
} CusAwbStatsPostProcessing_e;

typedef struct
{
    MI_BOOL bEarlyAwbDoneEn;
    MI_U16 u16EarlyAwbDoneRatio;
} CusEarlyAwbDoneEnable_t;

typedef enum
{
    AE_OP_MODE_NORMAL,
    AE_OP_MODE_AOV_SENSOR_AE,
} CusAeOpMode_e;

typedef struct
{
    MI_U32 Size;
    char sensor_id[SENSOR_ID_CHAR_SIZE];
    MI_U32 shutter;
    MI_U32 shutter_step;
    MI_U32 shutter_min;
    MI_U32 shutter_max;
    MI_U32 sensor_gain;
    MI_U32 sensor_gain_min;
    MI_U32 sensor_gain_max;
    MI_U32 isp_gain;
    MI_U32 isp_gain_max;
    MI_U32 FNx10;
    MI_U32 fps;
    MI_U32 shutterHDRShort_step;
    MI_U32 shutterHDRShort_min;
    MI_U32 shutterHDRShort_max;
    MI_U32 sensor_gainHDRShort_min;
    MI_U32 sensor_gainHDRShort_max;
    MI_U32 AvgBlkX;
    MI_U32 AvgBlkY;
    MI_U32 u32SensorDelayValidStatsFrame;
} CusAEInitParam_t;

typedef struct
{
    MI_U32 Size;
    char sensor_id[SENSOR_ID_CHAR_SIZE];
    MI_U32 shutter;
    MI_U32 shutter_step;
    MI_U32 shutter_min;
    MI_U32 shutter_max;
    MI_U32 sensor_gain;
    MI_U32 sensor_gain_min;
    MI_U32 sensor_gain_max;
    MI_U32 isp_gain;
    MI_U32 isp_gain_max;
    MI_U32 FNx10;
    MI_U32 fps;
    MI_U32 shutterHDRShort_step;
    MI_U32 shutterHDRShort_min;
    MI_U32 shutterHDRShort_max;
    MI_U32 sensor_gainHDRShort_min;
    MI_U32 sensor_gainHDRShort_max;
    MI_U32 AvgBlkX;
    MI_U32 AvgBlkY;
    MI_U32 u32SensorDelayValidStatsFrame;
} CusAeInitParam_t;

typedef struct
{
    MI_U8 nDevId;
    MI_U8 nCh;
} CusSync3AChanMap;

typedef struct
{
    MI_U32 Size;
    void *hist1;
    void *hist2;
    MI_U32 AvgBlkX;
    MI_U32 AvgBlkY;
    void *avgs;
    MI_U32 Shutter;
    MI_U32 SensorGain;
    MI_U32 IspGain;
    MI_U32 ShutterHDRShort;
    MI_U32 SensorGainHDRShort;
    MI_U32 IspGainHDRShort;
    MI_U32 PreAvgY;
    MI_U8 HDRCtlMode;
    MI_U32 FNx10;
    MI_U32 CurFPS;
    MI_U32 PreWeightY;
    MI_U8 nChGroupID;
    MI_U32 nChSync3AType;
    MI_U8 nGroupSyncChNum;
    CusSync3AChanMap stSync3AChMap[8];
    MI_U32 nAeStatsPostProcessing;
    MI_U32 u32SensorDelayValidStatsFrame;
} __attribute__((packed, aligned(1))) CusAEInfo_t;

typedef struct
{
    MI_U32 Size;
    void *hist1;
    void *hist2;
    MI_U32 AvgBlkX;
    MI_U32 AvgBlkY;
    void *avgs;
    MI_U32 Shutter;
    MI_U32 SensorGain;
    MI_U32 IspGain;
    MI_U32 ShutterHDRShort;
    MI_U32 SensorGainHDRShort;
    MI_U32 IspGainHDRShort;
    MI_U32 PreAvgY;
    MI_U8 HDRCtlMode;
    MI_U32 FNx10;
    MI_U32 CurFPS;
    MI_U32 PreWeightY;
    MI_U8 nChGroupID;
    MI_U32 nChSync3AType;
    MI_U8 nGroupSyncChNum;
    CusSync3AChanMap stSync3AChMap[8];
    MI_U32 nAeStatsPostProcessing;
    MI_U32 u32SensorDelayValidStatsFrame;
} __attribute__((packed, aligned(1))) CusAeInput_t;

typedef struct
{
    MI_U32 Size;
    MI_U32 Change;
    MI_U32 Shutter;
    MI_U32 SensorGain;
    MI_U32 IspGain;
    MI_U32 ShutterHdrShort;
    MI_U32 SensorGainHdrShort;
    MI_U32 IspGainHdrShort;
    MI_S32 i4BVx16384;
    MI_U32 AvgY;
    MI_U32 HdrRatio;
    MI_U32 HdrRatio1;
    MI_U32 FNx10;
    MI_U32 DebandFPS;
    MI_U32 WeightY;
    MI_U16 GMBlendRatio;
} __attribute__((packed, aligned(1))) CusAEResult_t;

typedef struct
{
    MI_U32 Size;
    MI_U32 Change;
    MI_U32 Shutter;
    MI_U32 SensorGain;
    MI_U32 IspGain;
    MI_U32 ShutterHdrShort;
    MI_U32 SensorGainHdrShort;
    MI_U32 IspGainHdrShort;
    MI_S32 i4BVx16384;
    MI_U32 AvgY;
    MI_U32 HdrRatio;
    MI_U32 HdrRatio1;
    MI_U32 FNx10;
    MI_U32 DebandFPS;
    MI_U32 WeightY;
    MI_U16 GMBlendRatio;
} __attribute__((packed, aligned(1))) CusAeOutput_t;

typedef struct
{
    MI_U32 Size;
    MI_U32 AvgBlkX;
    MI_U32 AvgBlkY;
    MI_U32 CurRGain;
    MI_U32 CurGGain;
    MI_U32 CurBGain;
    MI_U8 HDRMode;
    MI_S32 i4BVx16384;
    MI_S32 WeightY;
    MI_U8 nChGroupID;
    MI_U32 nChSync3AType;
    MI_U8 nGroupSyncChNum;
    CusSync3AChanMap stSync3AChMap[8];
    MI_U32 nAwbStatsPostProcessing;
} __attribute__((packed, aligned(1))) CusAWBInfo_t;

typedef struct
{
    MI_U32 Size;
    MI_U32 AvgBlkX;
    MI_U32 AvgBlkY;
    MI_U32 CurRGain;
    MI_U32 CurGGain;
    MI_U32 CurBGain;
    MI_U8 HDRMode;
    MI_S32 i4BVx16384;
    MI_S32 WeightY;
    MI_U8 nChGroupID;
    MI_U32 nChSync3AType;
    MI_U8 nGroupSyncChNum;
    CusSync3AChanMap stSync3AChMap[8];
    MI_U32 nAwbStatsPostProcessing;
} __attribute__((packed, aligned(1))) CusAWBInput_t;

typedef struct
{
    MI_U32 Size;
    MI_U32 Change;
    MI_U32 R_gain;
    MI_U32 G_gain;
    MI_U32 B_gain;
    MI_U32 ColorTmp;
} CusAWBResult_t;

typedef struct
{
    MI_U32 Size;
    MI_U32 Change;
    MI_U32 R_gain;
    MI_U32 G_gain;
    MI_U32 B_gain;
    MI_U32 ColorTmp;
} CusAwbOutput_t;

typedef enum
{
    SS_AE_16x24,
    SS_AE_32x24,
    SS_AE_64x48,
    SS_AE_64x45,
    SS_AE_128x80,
    SS_AE_128x90,
    SS_AE_32x32,
} MS_CUST_AE_WIN_BLOCK_NUM_TYPE_e;

typedef struct
{
    MI_U16 u2Stawin_x_offset;
    MI_U16 u2Stawin_x_size;
    MI_U16 u2Stawin_y_offset;
    MI_U16 u2Stawin_y_size;
    MI_U16 u2WinIdx;
} CusAEHistWin_t;

typedef struct
{
    MI_U32 SizeX;
    MI_U32 SizeY;
    MI_U32 IncRatio;
} CusAWBSample_t;

typedef struct
{
    MI_U16 CropX;
    MI_U16 CropY;
    MI_U16 CropW;
    MI_U16 CropH;
} CusAEAWBCropSize_t;

typedef struct
{
    MI_U8 iir_1[80];
    MI_U8 iir_2[80];
    MI_U8 luma[80];
    MI_U8 fir_v[80];
    MI_U8 fir_h[80];
    MI_U8 ysat[48];
} AF_STATS_PARAM_t;

typedef struct
{
    AF_STATS_PARAM_t stParaAPI[AF_STATS_VERTICAL_BLOCK_MAX];
} CusAFStats_t;

typedef struct
{
    MI_U8 u8Pdaf[9360];
} PDAF_STATS_PARAM_t;

typedef struct
{
    PDAF_STATS_PARAM_t stParaAPI[1];
} CusPdafStats_t;

typedef enum
{
    AF_ROI_MODE_NORMAL,
    AF_ROI_MODE_MATRIX,
} ISP_AF_ROI_MODE_e;

typedef struct AF_WINDOW_PARAM_s
{
    MI_U32 u32StartX;
    MI_U32 u32StartY;
    MI_U32 u32EndX;
    MI_U32 u32EndY;
} AF_WINDOW_PARAM_t;

typedef struct
{
    ISP_AF_ROI_MODE_e mode;
    MI_U32 u32_vertical_block_number;
    AF_WINDOW_PARAM_t stParaAPI[AF_STATS_VERTICAL_BLOCK_MAX];
} CusAFWin_t;

typedef struct
{
    MI_U32 u32Src1Cnt[AF_HW_WIN_NUM];
    MI_U32 u32Src2Cnt[AF_HW_WIN_NUM];
} CusAFWinPxCntOneRow_t;

typedef struct
{
    CusAFWinPxCntOneRow_t win_px_cnt[AF_STATS_VERTICAL_BLOCK_MAX];
} CusAFWinPxCnt_t;

typedef struct
{
    MI_U16 u16IIR1_a0;
    MI_U16 u16IIR1_a1;
    MI_U16 u16IIR1_a2;
    MI_U16 u16IIR1_b1;
    MI_U16 u16IIR1_b2;
    MI_U16 u16IIR1_1st_low_clip;
    MI_U16 u16IIR1_1st_high_clip;
    MI_U16 u16IIR1_2nd_low_clip;
    MI_U16 u16IIR1_2nd_high_clip;
    MI_U16 u16IIR2_a0;
    MI_U16 u16IIR2_a1;
    MI_U16 u16IIR2_a2;
    MI_U16 u16IIR2_b1;
    MI_U16 u16IIR2_b2;
    MI_U16 u16IIR2_1st_low_clip;
    MI_U16 u16IIR2_1st_high_clip;
    MI_U16 u16IIR2_2nd_low_clip;
    MI_U16 u16IIR2_2nd_high_clip;
    MI_U16 u16IIR1_e1_en;
    MI_U16 u16IIR1_e1_a0;
    MI_U16 u16IIR1_e1_a1;
    MI_U16 u16IIR1_e1_a2;
    MI_U16 u16IIR1_e1_b1;
    MI_U16 u16IIR1_e1_b2;
    MI_U16 u16IIR1_e2_en;
    MI_U16 u16IIR1_e2_a0;
    MI_U16 u16IIR1_e2_a1;
    MI_U16 u16IIR1_e2_a2;
    MI_U16 u16IIR1_e2_b1;
    MI_U16 u16IIR1_e2_b2;
    MI_U16 u16IIR2_e1_en;
    MI_U16 u16IIR2_e1_a0;
    MI_U16 u16IIR2_e1_a1;
    MI_U16 u16IIR2_e1_a2;
    MI_U16 u16IIR2_e1_b1;
    MI_U16 u16IIR2_e1_b2;
    MI_U16 u16IIR2_e2_en;
    MI_U16 u16IIR2_e2_a0;
    MI_U16 u16IIR2_e2_a1;
    MI_U16 u16IIR2_e2_a2;
    MI_U16 u16IIR2_e2_b1;
    MI_U16 u16IIR2_e2_b2;
} CusAFFilter_t;

typedef struct
{
    MI_BOOL bSobelYSatEn;
    MI_U16 u16SobelYThd;
    MI_BOOL bIIRSquareAccEn;
    MI_BOOL bSobelSquareAccEn;
    MI_U16 u16IIR1Thd;
    MI_U16 u16IIR2Thd;
    MI_U16 u16SobelHThd;
    MI_U16 u16SobelVThd;
    MI_U8 u8AFTbl1X[AF_FILTER_SQ_TBL_X_NUM];
    MI_U16 u16AFTbl1Y[AF_FILTER_SQ_TBL_Y_NUM];
    MI_U8 u8AFTbl2X[AF_FILTER_SQ_TBL_X_NUM];
    MI_U16 u16AFTbl2Y[AF_FILTER_SQ_TBL_Y_NUM];
} CusAFFilterSq_t;

typedef struct
{
    MI_U8 u8BnrEn;
    MI_U8 u8FilterStr;
} CusAFBNR_t;

typedef struct
{
    MI_U8 r;
    MI_U8 g;
    MI_U8 b;
} CusAFYParam_t;

typedef enum
{
    AF_SOURCE_BF_3DNR_AF_HDR,
    AF_SOURCE_INSIDE_CI,
    AF_SOURCE_FROM_SE_OBC_BF_HDR,
    AF_SOURCE_FROM_SE_ALSC_AF_HDR = 4,
    AF_SOURCE_FROM_LE_OBC_BF_HDR = 6,
} CusAFSource_e;

typedef enum
{
    AE_SOURCE_FROM_SE_OBC_BF_HDR = 2,
    AE_SOURCE_FROM_SE_WBG_BF_HDR,
    AE_SOURCE_FROM_SE_ALSC_AF_HDR,
    AE_SOURCE_FROM_SE_WBG_AF_HDR,
    AE_SOURCE_FROM_LE_OBC_BF_HDR,
    AE_SOURCE_FROM_LE_WBG_BF_HDR,
    AE_SOURCE_RDMA_OUT,
} CusAESource_e;

typedef enum
{
    HISTO_SOURCE_FROM_SE_DECOMP_BF_HDR,
    HISTO_SOURCE_FROM_SE_HSY_AF_HDR,
    HISTO_SOURCE_FROM_SE_OBC_BF_HDR,
    HISTO_SOURCE_FROM_SE_WBG_BF_HDR,
    HISTO_SOURCE_FROM_SE_ALSC_AF_HDR,
    HISTO_SOURCE_FROM_SE_WBG_AF_HDR,
    HISTO_SOURCE_FROM_ME_OBC_BF_HDR,
    HISTO_SOURCE_FROM_ME_WBG_BF_HDR,
    HISTO_SOURCE_FROM_LE_OBC_BF_HDR,
    HISTO_SOURCE_FROM_LE_WBG_BF_HDR,
    HISTO_SOURCE_FROM_SE_CT_AF_HDR,
} CusHISTOSource_e;

typedef enum
{
    AWB_SOURCE_SE_OBC_BF_HDR = 2,
    AWB_SOURCE_SE_ALSC_AF_HDR = 4,
    AWB_SOURCE_LE_OBC_BF_HDR = 6,
    AWB_SOURCE_RDMA_OUT = 8,
} CusAWBSource_e;

typedef struct
{
    CusAWBSource_e eAwbSrcSE;
    CusAWBSource_e eAwbSrcME;
    CusAWBSource_e eAwbSrcLE;
} CusAWBSourceExposure_t;

typedef struct
{
    MI_U8 u8IIR1En;
    MI_U8 u8IIR1Cor;
    MI_U8 u8IIR1Hor;
    MI_U8 u8IIR1Vert;
    MI_U8 u8IIR1Cent;
    MI_U8 u8IIR1Div;
    MI_U8 u8IIR2En;
    MI_U8 u8IIR2Cor;
    MI_U8 u8IIR2Hor;
    MI_U8 u8IIR2Vert;
    MI_U8 u8IIR2Cent;
    MI_U8 u8IIR2Div;
} CusAFPreFilter_t;

typedef struct
{
    MI_U8 u8FIR_b0;
    MI_U8 u8FIR_b1;
    MI_U8 u8FIR_b2;
} CusAFFirFilter_t;

typedef struct
{
    MI_U8 u8YMapEn;
    MI_U8 u8YMapLumaSource;
    MI_U8 u8YMapX[AF_YMAP_X_NUM];
    MI_U16 u16YMapY[AF_YMAP_Y_NUM];
    MI_U8 u8LumaSrc;
} CusAFYMap_t;

typedef struct
{
    MI_U8 u8IIR1En;
    MI_U8 u8IIR2En;
    MI_U8 u8FIRHEn;
    MI_U8 u8FIRVEn;
    MI_U16 u16IIRCurveX[AF_LDG_LUT_NUM];
    MI_U8 u8IIRCurveY[AF_LDG_LUT_NUM];
    MI_U16 u16FIRCurveX[AF_LDG_LUT_NUM];
    MI_U8 u8FIRCurveY[AF_LDG_LUT_NUM];
} CusAFLdg_t;

typedef struct
{
    MI_U8 u8IIR1En;
    MI_U8 u8IIR2En;
    MI_U8 u8SubSample;
    MI_U8 u8Overlap;
} CusAFPeakMode_t;

typedef struct
{
    MI_U8 u8GModeEn;
} CusAFGMode_t;

typedef enum
{
    eRawStoreNode_P0HEAD,
    eRawStoreNode_P1HEAD,
    eRawStoreNode_P0TAIL,
    eRawStoreNode_P1TAIL,
    eRawStoreNode_ISPOUT,
    eRawStoreNode_VDOS,
    eRawStoreNode_ISPOUT_BEFORE_YEE,
    eRawStoreNode_RGBIR_IR_ONLY,
    eRawStoreNode_ISPOUT_CROP,
    eRawStoreNode_ISP1OUT,
    eRawStoreNode_WDMA_PIPE,
    eRawStoreNode_EXT_WDMA_HDROUT,
    eRawStoreNode_EXT_WDMA_BF_3DNR,
    eRawStoreNode_EXT_WDMA_BF_WDR,
    eRawStoreNode_EXT_WDMA_BF_RGB2YUV,
    eRawStoreNode_EXT_DMA_PATH0,
    eRawStoreNode_WDMA_NONE,
} CameraRawStoreNode_e;

typedef struct
{
    MI_U32 u32image_width;
    MI_U32 u32image_height;
    MI_U32 u32Node;
    MI_U32 u32PixelDepth;
} CusImageResolution_t;

typedef struct
{
    MI_U32 u32enable;
    MI_U32 u32image_width;
    MI_U32 u32image_height;
    MI_U64 u64physical_address;
    MI_U32 u32Node;
} CusISPOutImage_t;

typedef struct
{
    MI_U32 u32enable;
    MI_U32 u32image_width;
    MI_U32 u32image_height;
    MI_U64 u64physical_address;
    MI_U32 u32Node;
    MI_U32 u32PixelDepth;
} CusHdrRawImage_t;

typedef struct
{
    MI_U64 u64Pts;
    MI_U32 u32Shutter;
    MI_U32 u32SensorGain;
    MI_U32 u32ColorTmp;
} IspFrameMetaInfo_t;

typedef struct
{
    MI_U32 Size;
    MI_U32 MinPos;
    MI_U32 MaxPos;
    MI_U32 CurPos;
} __attribute__((packed, aligned(1))) CusAFInfo_t;

typedef struct
{
    MI_U32 Size;
    MI_U32 MinPos;
    MI_U32 MaxPos;
    MI_U32 CurPos;
} __attribute__((packed, aligned(1))) CusAfInput_t;

typedef struct
{
    MI_U32 Size;
    MI_U32 Change;
    MI_U32 NextPos;
} __attribute__((packed, aligned(1))) CusAfResult_t;

typedef struct
{
    MI_U32 Size;
    MI_U32 Change;
    MI_U32 NextPos;
} __attribute__((packed, aligned(1))) CusAfOutput_t;

typedef struct
{
    MI_U32 u32SlaveAddr;
    MI_U32 u32RegLen;
    MI_U32 u32DataLen;
    MI_U32 u32I2cSpeed;
    MI_U32 u32Reg;
    MI_U32 u32Data;
} CusSensorI2cParam_t;

typedef struct MI_ISP_API_CHANNEL_ID_TYPE_s
{
    MI_U32 u32ChannelID;
} MI_ISP_API_CHANNEL_ID_TYPE_t;

typedef struct MI_ISP_API_USERSPACE3A_ATTR_s
{
    MI_SYS_PixelFormat_e ePixelFmt;
    MI_U32 eSensorBindId;
} MI_ISP_API_USERSPACE3A_ATTR_t;

typedef struct
{
    MI_S8 strIspRoot[ROOT_PATH_STRING_SIZE];
} MI_ISP_ROOT_PATH_T;

typedef struct MI_ISP_API_DEVICE_ID_TYPE_s
{
    MI_U32 u32DeviceID;
} MI_ISP_API_DEVICE_ID_TYPE_t;

#endif
