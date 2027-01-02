#ifndef _MI_ISP_DATATYPE_H_
#define _MI_ISP_DATATYPE_H_

#include "mi_common.h"
#include "mi_sys_datatype.h"
#include "mi_isp_3a_datatype.h"
#include "mi_isp_iq_datatype.h"


typedef struct
{
    MI_U8 uAvgR;
    MI_U8 uAvgG;
    MI_U8 uAvgB;
    MI_U8 uAvgY;
} MI_ISP_AE_AVGS;

typedef struct
{
    MI_U32 nBlkX;
    MI_U32 nBlkY;
    MI_ISP_AE_AVGS nAvg[11520];
} MI_ISP_AE_HW_STATISTICS_t;

typedef struct
{
    MI_U8 uAvgR;
    MI_U8 uAvgG;
    MI_U8 uAvgB;
} MI_ISP_AWB_AVGS;

typedef struct
{
    MI_U32 nBlkX;
    MI_U32 nBlkY;
    MI_ISP_AWB_AVGS nAvg[11520];
} MI_ISP_AWB_HW_STATISTICS_t;

typedef struct
{
    MI_U16 nHisto[128];
} MI_ISP_HISTO_HW_STATISTICS_t;

typedef struct
{
    MI_U16 nHisto[256];
} MI_ISP_RGBIR_HISTO_HW_STATISTICS_t;

typedef struct
{
    MI_BOOL bAE;
    MI_BOOL bAWB;
    MI_BOOL bAF;
} Cus3AEnable_t;

typedef struct
{
    MI_U32 Size;
    char sensor_id[32];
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
} CusAEInitParam_t;

typedef struct
{
    MI_U32 Size;
    char sensor_id[32];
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
} CusAeInitParam_t;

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
} __attribute__((packed)) CusAEInfo_t;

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
} __attribute__((packed)) CusAeInput_t;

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
    MI_U32 u4BVx16384;
    MI_U32 AvgY;
    MI_U32 HdrRatio;
    MI_U32 FNx10;
    MI_U32 DebandFPS;
    MI_U32 WeightY;
} __attribute__((packed)) CusAEResult_t;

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
    MI_U32 u4BVx16384;
    MI_U32 AvgY;
    MI_U32 HdrRatio;
    MI_U32 FNx10;
    MI_U32 DebandFPS;
    MI_U32 WeightY;
} __attribute__((packed)) CusAeOutput_t;

typedef struct
{
    MI_U32 Size;
    MI_U32 AvgBlkX;
    MI_U32 AvgBlkY;
    MI_U32 CurRGain;
    MI_U32 CurGGain;
    MI_U32 CurBGain;
    void *avgs;
    MI_U8 HDRMode;
    void **pAwbStatisShort;
    MI_U32 u4BVx16384;
    MI_S32 WeightY;
} __attribute__((packed)) CusAWBInfo_t;

typedef struct
{
    MI_U32 Size;
    MI_U32 AvgBlkX;
    MI_U32 AvgBlkY;
    MI_U32 CurRGain;
    MI_U32 CurGGain;
    MI_U32 CurBGain;
    void *avgs;
    MI_U8 HDRMode;
    void **pAwbStatisShort;
    MI_U32 u4BVx16384;
    MI_S32 WeightY;
} __attribute__((packed)) CusAWBInput_t;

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
    MI_U8 luma[64];
    MI_U8 fir_v[80];
    MI_U8 fir_h[80];
    MI_U8 ysat[48];
} AF_STATS_PARAM_t;

typedef struct
{
    AF_STATS_PARAM_t stParaAPI[16];
} CusAFStats_t;

typedef struct AF_WINDOW_PARAM_s
{
    MI_U32 u32StartX;
    MI_U32 u32StartY;
    MI_U32 u32EndX;
    MI_U32 u32EndY;
} AF_WINDOW_PARAM_t;

typedef struct
{
    MI_U8 u8WindowIndex;
    AF_WINDOW_PARAM_t stParaAPI;
} CusAFWin_t;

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
    MI_U16 u16Coeff[70];
} CusAFFilter_Geo_t;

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
    MI_U8 u8AFTblX[12];
    MI_U16 u16AFTblY[13];
} CusAFFilterSq_t;

typedef enum
{
    AF_ROI_MODE_NORMAL,
    AF_ROI_MODE_MATRIX,
} ISP_AF_ROI_MODE_e;

typedef struct
{
    ISP_AF_ROI_MODE_e mode;
    MI_U32 u32_vertical_block_number;
} CusAFRoiMode_t;

typedef struct
{
    MI_U8 r;
    MI_U8 g;
    MI_U8 b;
} CusAFYParam_t;

typedef enum
{
    AF_SOURCE_FROM_SE_OBC_BF_HDR = 2,
    AF_SOURCE_FROM_SE_WBG_BF_HDR,
    AF_SOURCE_FROM_ALSC_AF_HDR,
    AF_SOURCE_FROM_WBG_AF_HDR,
    AF_SOURCE_FROM_LE_OBC_BF_HDR,
    AF_SOURCE_FROM_LE_WBG_BF_HDR,
} CusAFSource_e;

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
    MI_U32 u32physical_address;
    MI_U32 u32Node;
} CusISPOutImage_t;

typedef struct
{
    MI_U32 u32enable;
    MI_U32 u32image_width;
    MI_U32 u32image_height;
    MI_U32 u32physical_address;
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
} __attribute__((packed)) CusAFInfo_t;

typedef struct
{
    MI_U32 Size;
    MI_U32 MinPos;
    MI_U32 MaxPos;
    MI_U32 CurPos;
} __attribute__((packed)) CusAfInput_t;

typedef struct
{
    MI_U32 Size;
    MI_U32 Change;
    MI_U32 NextPos;
} __attribute__((packed)) CusAfResult_t;

typedef struct
{
    MI_U32 Size;
    MI_U32 Change;
    MI_U32 NextPos;
} __attribute__((packed)) CusAfOutput_t;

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
    MI_S8 strIspRoot[64];
} MI_ISP_ROOT_PATH_T;

#endif
