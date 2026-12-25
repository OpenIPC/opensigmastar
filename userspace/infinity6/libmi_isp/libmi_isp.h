/*
 * Types, prototypes and globals of libmi_isp.so. Names and types are from a later
 * SigmaStar build of the library with debug information, corrected to this one.
 */
#ifndef LIBMI_ISP_H
#define LIBMI_ISP_H
#define HIDDEN __attribute__((visibility("hidden")))
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>
#include <dlfcn.h>
#include <stdbool.h>
#include <stdarg.h>
#include <sys/ioctl.h>
#include <sys/select.h>

struct MI_ISP_AE_CONV_CONDITON_TYPE_s;
struct MI_ISP_AE_EV_COMP_TYPE_s;
struct MI_ISP_AE_EXPO_LIMIT_TYPE_s;
struct MI_ISP_AE_HDR_TYPE_s;
struct MI_ISP_AE_HIST_WEIGHT_Y_TYPE_s;
struct MI_ISP_AE_EXPO_VALUE_TYPE_s;
struct MI_ISP_AE_EXPO_TABLE_TYPE_s;
struct MI_ISP_AE_RGBIR_AE_TYPE_s;
struct MI_ISP_AE_STRATEGY_TYPE_s;
struct MI_ISP_AE_INTP_LUT_TYPE_s;
struct MI_ISP_AE_WIN_WEIGHT_TYPE_s;
struct MI_ISP_AE_EXPO_INFO_TYPE_s;
struct MI_ISP_API_PARAM_s;
struct MI_ISP_CMD_HEADER_s;
struct MI_ISP_AWB_ATTR_TYPE_s;
struct MI_ISP_AWB_ATTR_EX_TYPE_s;
struct MI_ISP_AWB_CT_CALI_TYPE_s;
struct MI_ISP_AWB_CT_STATISTICS_TYPE_s;
struct MI_ISP_AWB_CT_WEIGHT_TYPE_s;
struct MI_ISP_AWB_HW_STATISTICS_TYPE_s;
struct MI_ISP_AWB_MULTILS_LS_TYPE_s;
struct MI_ISP_AWB_QUERY_INFO_TYPE_s;
struct AF_WINDOW_PARAM_s;
struct MI_ISP_API_BYPASS_TYPE_s;
struct MI_ISP_IQ_BRIGHTNESS_TYPE_s;
struct MI_ISP_IQ_COLORTRANS_TYPE_s;
struct MI_ISP_IQ_COLORTOGRAY_TYPE_s;
struct MI_ISP_IQ_CONTRAST_TYPE_s;
struct MI_ISP_IQ_CROSSTALK_TYPE_s;
struct MI_ISP_IQ_DEMOSAIC_TYPE_s;
struct MI_ISP_IQ_DEFOG_TYPE_s;
struct MI_ISP_IQ_DYNAMIC_DP_TYPE_s;
struct MI_ISP_IQ_EFFECT_TYPE_s;
struct MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_s;
struct MI_ISP_IQ_FPN_TYPE_s;
struct MI_ISP_IQ_FALSECOLOR_TYPE_s;
struct MI_ISP_IQ_FAST_MODE_TYPE_s;
struct MI_ISP_IQ_HDR_TYPE_s;
struct MI_ISP_IQ_HSV_TYPE_s;
struct MI_ISP_IQ_LSC_TYPE_s;
struct MI_ISP_IQ_LIGHTNESS_TYPE_s;
struct MI_ISP_IQ_NR3D_TYPE_s;
struct MI_ISP_IQ_NR3D_P1_TYPE_s;
struct MI_ISP_IQ_NRChroma_TYPE_s;
struct MI_ISP_IQ_NRDESPIKE_TYPE_s;
struct MI_ISP_IQ_NRLUMA_TYPE_s;
struct MI_ISP_IQ_OBC_TYPE_s;
struct MI_ISP_IQ_PFC_TYPE_s;
struct MI_ISP_IQ_PARAM_INIT_INFO_TYPE_s;
struct MI_ISP_IQ_R2Y_TYPE_s;
struct MI_ISP_IQ_RGBGAMMA_TYPE_s;
struct MI_ISP_IQ_RGBIR_TYPE_s;
struct MI_ISP_IQ_RGBMATRIX_TYPE_s;
struct MI_ISP_IQ_SATURATION_TYPE_s;
struct MI_ISP_IQ_SHARPNESS_TYPE_s;
struct MI_ISP_IQ_VERSION_INFO_TYPE_s;
struct MI_ISP_IQ_WDR_TYPE_s;
struct MI_ISP_IQ_WDRCurveAdv_TYPE_s;
struct MI_ISP_IQ_YUVGAMMA_TYPE_s;
struct MI_VPE_IspApiHeader_s;
struct MI_ISP_EXCUTE_CMD_ARRAY_s;
struct YUVGAMMA_AUTO_ATTR_s;
struct YUVGAMMA_PAMAR_s;
struct YUVGAMMA_MANUAL_ATTR_s;
struct WDRCurveAdv_AUTO_ATTR_s;
struct WDRCurveAdv_PARAM_s;
struct WDRCurveAdv_MANUAL_ATTR_s;
struct WDR_AUTO_ATTR_s;
struct WDR_PARAM_s;
struct WDR_MANUAL_ATTR_s;
struct IQ_VERSION_INFO_PARAM_s;
struct SHARPNESS_AUTO_ATTR_s;
struct SHARPNESS_PARAM_s;
struct SHARPNESS_MANUAL_ATTR_s;
struct SATURATION_AUTO_ATTR_s;
struct SATURATION_PARAM_s;
struct SATURATION_MANUAL_ATTR_s;
struct RGBMATRIX_AUTO_ATTR_s;
struct RGBMATRIX_PARAM_s;
struct RGBMATRIX_MANUAL_ATTR_s;
struct RGBIR_AUTO_ATTR_s;
struct RGBIR_PARAM_s;
struct RGBIR_MANUAL_ATTR_s;
struct RGBGAMMA_AUTO_ATTR_s;
struct RGBGAMMA_PARAM_s;
struct RGBGAMMA_MANUAL_ATTR_s;
struct R2Y_MANUAL_ATTR_s;
struct R2Y_PARAM_s;
struct IQ_PARAM_INIT_INFO_PARAM_s;
struct PFC_AUTO_ATTR_s;
struct PFC_PARAM_s;
struct PFC_MANUAL_ATTR_s;
struct OBC_AUTO_ATTR_s;
struct OBC_PARAM_s;
struct OBC_MANUAL_ATTR_s;
struct NRLUMA_AUTO_ATTR_s;
struct NRLUMA_PARAM_s;
struct NRLUMA_MANUAL_ATTR_s;
struct NRDESPIKE_AUTO_ATTR_s;
struct NRDESPIKE_PARAM_s;
struct NRDESPIKE_MANUAL_ATTR_s;
struct NRChroma_AUTO_ATTR_s;
struct NRChroma_PARAM_s;
struct NRChroma_MANUAL_ATTR_s;
struct NR3D_AUTO_ATTR_s;
struct NR3D_PARAM_s;
struct NR3D_MANUAL_ATTR_s;
struct LIGHTNESS_AUTO_ATTR_s;
struct LEVEL_BASE_PARAM_s;
struct LIGHTNESS_MANUAL_ATTR_s;
struct HSV_AUTO_ATTR_s;
struct HSV_PARAM_s;
struct HSV_MANUAL_ATTR_s;
struct HDR_AUTO_ATTR_s;
struct HDR_PARAM_s;
struct HDR_MANUAL_ATTR_s;
struct FAST_MODE_PARAM_s;
struct FALSECOLOR_AUTO_ATTR_s;
struct FALSECOLOR_PARAM_s;
struct FALSECOLOR_MANUAL_ATTR_s;
struct DYNAMIC_DP_AUTO_ATTR_s;
struct DYNAMIC_DP_PARAM_s;
struct DYNAMIC_DP_MANUAL_ATTR_s;
struct DEMOSAIC_MANUAL_ATTR_s;
struct DEMOSAIC_PARAM_s;
struct CROSSTALK_AUTO_ATTR_s;
struct CROSSTALK_PARAM_s;
struct CROSSTALK_MANUAL_ATTR_s;
struct CONTRAST_AUTO_ATTR_s;
struct CONTRAST_MANUAL_ATTR_s;
struct COLORTRANS_MANUAL_ATTR_s;
struct COLORTRANS_PARAM_s;
struct BRIGHTNESS_AUTO_ATTR_s;
struct BRIGHTNESS_MANUAL_ATTR_s;
struct CT_WEIGHT_PARAM_s;
struct AWB_ATTR_EXTRA_LIGHTSOURCE_PARAM_s;
struct MWB_ATTR_PARAM_s;
struct AWB_ATTR_PARAM_s;
struct CT_LIMIT_PARAM_s;
struct CT_RATIO_PARAM_s;
struct WIN_WEIGHT_PARAM_s;
struct EXPO_POINT_PARAM_s;
struct CONV_THD_PARAM_s;
struct CONV_SPEED_PARAM_s;

typedef unsigned int MI_U32;
typedef unsigned char MI_U8;
typedef struct {
	MI_U8 uAvgR;
	MI_U8 uAvgG;
	MI_U8 uAvgB;
	MI_U8 uAvgY;
} MI_ISP_AE_AVGS;
_Static_assert(sizeof(MI_ISP_AE_AVGS) == 4, "MI_ISP_AE_AVGS");
typedef struct {
	MI_U32 nBlkX;
	MI_U32 nBlkY;
	MI_ISP_AE_AVGS nAvg[11520];
} MI_ISP_AE_HW_STATISTICS_t;
_Static_assert(sizeof(MI_ISP_AE_HW_STATISTICS_t) == 46088, "MI_ISP_AE_HW_STATISTICS_t");
typedef int MI_S32;
typedef struct MI_ISP_AE_CONV_CONDITON_TYPE_s MI_ISP_AE_CONV_CONDITON_TYPE_t;
typedef struct MI_ISP_AE_EV_COMP_TYPE_s MI_ISP_AE_EV_COMP_TYPE_t;
typedef enum {
	SS_AE_MODE_A = 0,
	SS_AE_MODE_AV = 1,
	SS_AE_MODE_SV = 2,
	SS_AE_MODE_TV = 3,
	SS_AE_MODE_M = 4,
	SS_AE_MODE_MAX = 5,
} MI_ISP_AE_MODE_TYPE_e;
typedef struct MI_ISP_AE_EXPO_LIMIT_TYPE_s MI_ISP_AE_EXPO_LIMIT_TYPE_t;
typedef enum {
	SS_AE_FLICKER_TYPE_DISABLE = 0,
	SS_AE_FLICKER_TYPE_60HZ = 1,
	SS_AE_FLICKER_TYPE_50HZ = 2,
	SS_AE_FLICKER_TYPE_MAX = 3,
} MI_ISP_AE_FLICKER_TYPE_e;
typedef struct MI_ISP_AE_HDR_TYPE_s MI_ISP_AE_HDR_TYPE_t;
typedef unsigned short MI_U16;
typedef struct {
	MI_U16 nHisto[128];
} MI_ISP_HISTO_HW_STATISTICS_t;
_Static_assert(sizeof(MI_ISP_HISTO_HW_STATISTICS_t) == 256, "MI_ISP_HISTO_HW_STATISTICS_t");
typedef struct MI_ISP_AE_HIST_WEIGHT_Y_TYPE_s MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t;
typedef struct MI_ISP_AE_EXPO_VALUE_TYPE_s MI_ISP_AE_EXPO_VALUE_TYPE_t;
typedef struct MI_ISP_AE_EXPO_TABLE_TYPE_s MI_ISP_AE_EXPO_TABLE_TYPE_t;
typedef struct MI_ISP_AE_RGBIR_AE_TYPE_s MI_ISP_AE_RGBIR_AE_TYPE_t;
typedef enum {
	SS_ISP_STATE_NORMAL = 0,
	SS_ISP_STATE_PAUSE = 1,
	SS_ISP_STATE_MAX = 2,
} MI_ISP_SM_STATE_TYPE_e;
typedef struct MI_ISP_AE_STRATEGY_TYPE_s MI_ISP_AE_STRATEGY_TYPE_t;
typedef struct MI_ISP_AE_INTP_LUT_TYPE_s MI_ISP_AE_INTP_LUT_TYPE_t;
typedef struct MI_ISP_AE_WIN_WEIGHT_TYPE_s MI_ISP_AE_WIN_WEIGHT_TYPE_t;
typedef enum {
	SS_AE_WEIGHT_AVERAGE = 0,
	SS_AE_WEIGHT_CENTER = 1,
	SS_AE_WEIGHT_SPOT = 2,
	SS_AE_WEIGHT_MAX = 3,
} MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e;
typedef struct MI_ISP_AE_EXPO_INFO_TYPE_s MI_ISP_AE_EXPO_INFO_TYPE_t;
typedef enum {
	SS_CALI_ITEM_AWB = 0,
	SS_CALI_ITEM_OBC = 1,
	SS_CALI_ITEM_SDC = 2,
	SS_CALI_ITEM_ALSC = 3,
	SS_CALI_ITEM_MAX = 4,
} MI_ISP_CALI_ITEM_e;
typedef struct MI_ISP_API_PARAM_s MI_ISP_API_PARAM_t;
typedef struct MI_ISP_CMD_HEADER_s MI_ISP_CMD_HEADER_t;
typedef enum {
	MI_ISP_CAMERA_CMD_SET = 0,
	MI_ISP_CAMERA_CMD_GET = 1,
	MI_ISP_CAMERA_CMD_SET_MODE = 2,
	MI_ISP_CAMERA_CMD_GET_MODE = 3,
	MI_ISP_CAMERA_CMD_GET_PIC = 4,
	MI_ISP_CAMERA_CMD_SET_API = 5,
	MI_ISP_CAMERA_CMD_GET_API = 6,
	MI_ISP_CAMERA_CMD_UPLOAD_FILE = 7,
	MI_ISP_CAMERA_CMD_DOWNLOAD_FILE = 8,
} MI_ISP_CAMERA_EXT_CMD_TYPE_e;
struct MI_ISP_CMD_HEADER_s {
	MI_ISP_CAMERA_EXT_CMD_TYPE_e CmdType;
	MI_S32 CmdLen;
};
struct MI_ISP_API_PARAM_s {
	MI_U32 u32MagicKey;
	MI_ISP_CMD_HEADER_t sCmdheader;
	MI_U16 u16APIID;
	MI_U16 u16ParamNum;
};
typedef struct MI_ISP_AWB_ATTR_TYPE_s MI_ISP_AWB_ATTR_TYPE_t;
typedef struct MI_ISP_AWB_ATTR_EX_TYPE_s MI_ISP_AWB_ATTR_EX_TYPE_t;
typedef struct {
	MI_U8 uAvgR;
	MI_U8 uAvgG;
	MI_U8 uAvgB;
} MI_ISP_AWB_AVGS;
_Static_assert(sizeof(MI_ISP_AWB_AVGS) == 3, "MI_ISP_AWB_AVGS");
typedef struct {
	MI_U32 nBlkX;
	MI_U32 nBlkY;
	MI_ISP_AWB_AVGS nAvg[11520];
} MI_ISP_AWB_HW_STATISTICS_t;
_Static_assert(sizeof(MI_ISP_AWB_HW_STATISTICS_t) == 34568, "MI_ISP_AWB_HW_STATISTICS_t");
typedef struct MI_ISP_AWB_CT_CALI_TYPE_s MI_ISP_AWB_CT_CALI_TYPE_t;
typedef struct MI_ISP_AWB_CT_STATISTICS_TYPE_s MI_ISP_AWB_CT_STATISTICS_TYPE_t;
typedef struct MI_ISP_AWB_CT_WEIGHT_TYPE_s MI_ISP_AWB_CT_WEIGHT_TYPE_t;
typedef struct MI_ISP_AWB_HW_STATISTICS_TYPE_s MI_ISP_AWB_HW_STATISTICS_TYPE_t;
typedef struct MI_ISP_AWB_MULTILS_LS_TYPE_s MI_ISP_AWB_MULTILS_LS_TYPE_t;
typedef struct MI_ISP_AWB_QUERY_INFO_TYPE_s MI_ISP_AWB_QUERY_INFO_TYPE_t;
typedef struct {
	MI_U32 u32enable;
	MI_U32 u32image_width;
	MI_U32 u32image_height;
	MI_U32 u32physical_address;
	MI_U32 u32Node;
	MI_U32 u32PixelDepth;
} CusHdrRawImage_t;
_Static_assert(sizeof(CusHdrRawImage_t) == 24, "CusHdrRawImage_t");
typedef unsigned char MI_BOOL;
typedef struct {
	MI_BOOL bAE;
	MI_BOOL bAWB;
	MI_BOOL bAF;
} Cus3AEnable_t;
_Static_assert(sizeof(Cus3AEnable_t) == 3, "Cus3AEnable_t");
typedef struct {
	MI_U32 u32enable;
	MI_U32 u32image_width;
	MI_U32 u32image_height;
	MI_U32 u32physical_address;
	MI_U32 u32Node;
} CusISPOutImage_t;
_Static_assert(sizeof(CusISPOutImage_t) == 20, "CusISPOutImage_t");
typedef struct {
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
} CusAFFilter_t;
_Static_assert(sizeof(CusAFFilter_t) == 36, "CusAFFilter_t");
typedef struct {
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
_Static_assert(sizeof(CusAFFilterSq_t) == 52, "CusAFFilterSq_t");
typedef enum {
	AF_ROI_MODE_NORMAL = 0,
	AF_ROI_MODE_MATRIX = 1,
} ISP_AF_ROI_MODE_e;
typedef struct {
	ISP_AF_ROI_MODE_e mode;
	MI_U32 u32_vertical_block_number;
} CusAFRoiMode_t;
_Static_assert(sizeof(CusAFRoiMode_t) == 8, "CusAFRoiMode_t");
typedef struct {
	MI_U8 iir_1[80];
	MI_U8 iir_2[80];
	MI_U8 luma[64];
	MI_U8 fir_v[80];
	MI_U8 fir_h[80];
	MI_U8 ysat[48];
} AF_STATS_PARAM_t;
_Static_assert(sizeof(AF_STATS_PARAM_t) == 432, "AF_STATS_PARAM_t");
typedef struct {
	AF_STATS_PARAM_t stParaAPI[16];
} CusAFStats_t;
_Static_assert(sizeof(CusAFStats_t) == 6912, "CusAFStats_t");
typedef struct AF_WINDOW_PARAM_s AF_WINDOW_PARAM_t;
struct AF_WINDOW_PARAM_s {
	MI_U32 u32StartX;
	MI_U32 u32StartY;
	MI_U32 u32EndX;
	MI_U32 u32EndY;
};
typedef struct {
	MI_U8 u8WindowIndex;
	AF_WINDOW_PARAM_t stParaAPI;
} CusAFWin_t;
_Static_assert(sizeof(CusAFWin_t) == 20, "CusAFWin_t");
typedef struct {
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
} CusAEInitParam_t;
_Static_assert(sizeof(CusAEInitParam_t) == 100, "CusAEInitParam_t");
typedef struct __attribute__((packed)) {
	MI_U32 Size;
	void *hist1;
	void *hist2;
	MI_U32 AvgBlkX;
	MI_U32 AvgBlkY;
	void * avgs;
	MI_U32 Shutter;
	MI_U32 SensorGain;
	MI_U32 IspGain;
	MI_U32 ShutterHDRShort;
	MI_U32 SensorGainHDRShort;
	MI_U32 IspGainHDRShort;
} CusAEInfo_t;
_Static_assert(sizeof(CusAEInfo_t) == 48, "CusAEInfo_t");
typedef struct __attribute__((packed)) {
	MI_U32 Size;
	MI_U32 AvgBlkX;
	MI_U32 AvgBlkY;
	MI_U32 CurRGain;
	MI_U32 CurGGain;
	MI_U32 CurBGain;
	void *avgs;
} CusAWBInfo_t;
_Static_assert(sizeof(CusAWBInfo_t) == 28, "CusAWBInfo_t");
typedef struct {
	MI_U32 u32image_width;
	MI_U32 u32image_height;
	MI_U32 u32Node;
	MI_U32 u32PixelDepth;
} CusImageResolution_t;
_Static_assert(sizeof(CusImageResolution_t) == 16, "CusImageResolution_t");
typedef struct {
	MI_U16 u2Stawin_x_offset;
	MI_U16 u2Stawin_x_size;
	MI_U16 u2Stawin_y_offset;
	MI_U16 u2Stawin_y_size;
	MI_U16 u2WinIdx;
} CusAEHistWin_t;
_Static_assert(sizeof(CusAEHistWin_t) == 10, "CusAEHistWin_t");
typedef enum {
	SS_AE_16x24 = 0,
	SS_AE_32x24 = 1,
	SS_AE_64x48 = 2,
	SS_AE_64x45 = 3,
	SS_AE_128x80 = 4,
	SS_AE_128x90 = 5,
	SS_AE_32x32 = 6,
} MS_CUST_AE_WIN_BLOCK_NUM_TYPE_e;
typedef struct {
	MI_U32 SizeX;
	MI_U32 SizeY;
	MI_U32 IncRatio;
} CusAWBSample_t;
_Static_assert(sizeof(CusAWBSample_t) == 12, "CusAWBSample_t");
typedef struct __attribute__((packed)) {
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
} CusAEResult_t;
_Static_assert(sizeof(CusAEResult_t) == 44, "CusAEResult_t");
typedef struct {
	MI_U32 Size;
	MI_U32 Change;
	MI_U32 R_gain;
	MI_U32 G_gain;
	MI_U32 B_gain;
	MI_U32 ColorTmp;
} CusAWBResult_t;
_Static_assert(sizeof(CusAWBResult_t) == 24, "CusAWBResult_t");
typedef struct MI_ISP_API_BYPASS_TYPE_s MI_ISP_API_BYPASS_TYPE_t;
typedef struct MI_ISP_IQ_BRIGHTNESS_TYPE_s MI_ISP_IQ_BRIGHTNESS_TYPE_t;
typedef struct MI_ISP_IQ_COLORTRANS_TYPE_s MI_ISP_IQ_COLORTRANS_TYPE_t;
typedef struct MI_ISP_IQ_COLORTOGRAY_TYPE_s MI_ISP_IQ_COLORTOGRAY_TYPE_t;
typedef struct MI_ISP_IQ_CONTRAST_TYPE_s MI_ISP_IQ_CONTRAST_TYPE_t;
typedef struct MI_ISP_IQ_CROSSTALK_TYPE_s MI_ISP_IQ_CROSSTALK_TYPE_t;
typedef struct MI_ISP_IQ_DEMOSAIC_TYPE_s MI_ISP_IQ_DEMOSAIC_TYPE_t;
typedef struct MI_ISP_IQ_DEFOG_TYPE_s MI_ISP_IQ_DEFOG_TYPE_t;
typedef struct MI_ISP_IQ_DYNAMIC_DP_TYPE_s MI_ISP_IQ_DYNAMIC_DP_TYPE_t;
typedef struct MI_ISP_IQ_EFFECT_TYPE_s MI_ISP_IQ_EFFECT_TYPE_t;
typedef struct MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_s MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t;
typedef struct MI_ISP_IQ_FPN_TYPE_s MI_ISP_IQ_FPN_TYPE_t;
typedef struct MI_ISP_IQ_FALSECOLOR_TYPE_s MI_ISP_IQ_FALSECOLOR_TYPE_t;
typedef struct MI_ISP_IQ_FAST_MODE_TYPE_s MI_ISP_IQ_FAST_MODE_TYPE_t;
typedef struct MI_ISP_IQ_HDR_TYPE_s MI_ISP_IQ_HDR_TYPE_t;
typedef struct MI_ISP_IQ_HSV_TYPE_s MI_ISP_IQ_HSV_TYPE_t;
typedef enum {
	SS_IQ_PARAM_MODE_NORMAL = 0,
	SS_IQ_PARAM_MODE_NIGHT = 1,
	SS_IQ_PARAM_MODE_MAX = 2,
} MI_ISP_IQ_PARAM_MODE_e;
typedef enum {
	SS_IQ_INDEX_0 = 0,
	SS_IQ_INDEX_1 = 1,
	SS_IQ_INDEX_2 = 2,
	SS_IQ_INDEX_3 = 3,
	SS_IQ_INDEX_4 = 4,
	SS_IQ_INDEX_5 = 5,
	SS_IQ_INDEX_6 = 6,
	SS_IQ_INDEX_7 = 7,
	SS_IQ_INDEX_8 = 8,
	SS_IQ_INDEX_9 = 9,
	SS_IQ_INDEX_10 = 10,
	SS_IQ_INDEX_11 = 11,
	SS_IQ_INDEX_12 = 12,
	SS_IQ_INDEX_13 = 13,
	SS_IQ_INDEX_14 = 14,
	SS_IQ_INDEX_15 = 15,
	SS_IQ_INDEX_MAX = 16,
} MI_ISP_IQ_INDEX_e;
typedef struct MI_ISP_IQ_LSC_TYPE_s MI_ISP_IQ_LSC_TYPE_t;
typedef struct MI_ISP_IQ_LIGHTNESS_TYPE_s MI_ISP_IQ_LIGHTNESS_TYPE_t;
typedef struct MI_ISP_IQ_NR3D_TYPE_s MI_ISP_IQ_NR3D_TYPE_t;
typedef struct MI_ISP_IQ_NR3D_P1_TYPE_s MI_ISP_IQ_NR3D_P1_TYPE_t;
typedef struct MI_ISP_IQ_NRChroma_TYPE_s MI_ISP_IQ_NRChroma_TYPE_t;
typedef struct MI_ISP_IQ_NRDESPIKE_TYPE_s MI_ISP_IQ_NRDESPIKE_TYPE_t;
typedef struct MI_ISP_IQ_NRLUMA_TYPE_s MI_ISP_IQ_NRLUMA_TYPE_t;
typedef struct MI_ISP_IQ_OBC_TYPE_s MI_ISP_IQ_OBC_TYPE_t;
typedef struct MI_ISP_IQ_PFC_TYPE_s MI_ISP_IQ_PFC_TYPE_t;
typedef struct MI_ISP_IQ_PARAM_INIT_INFO_TYPE_s MI_ISP_IQ_PARAM_INIT_INFO_TYPE_t;
typedef struct MI_ISP_IQ_R2Y_TYPE_s MI_ISP_IQ_R2Y_TYPE_t;
typedef struct MI_ISP_IQ_RGBGAMMA_TYPE_s MI_ISP_IQ_RGBGAMMA_TYPE_t;
typedef struct MI_ISP_IQ_RGBIR_TYPE_s MI_ISP_IQ_RGBIR_TYPE_t;
typedef struct MI_ISP_IQ_RGBMATRIX_TYPE_s MI_ISP_IQ_RGBMATRIX_TYPE_t;
typedef struct MI_ISP_IQ_SATURATION_TYPE_s MI_ISP_IQ_SATURATION_TYPE_t;
typedef struct MI_ISP_IQ_SHARPNESS_TYPE_s MI_ISP_IQ_SHARPNESS_TYPE_t;
typedef struct MI_ISP_IQ_VERSION_INFO_TYPE_s MI_ISP_IQ_VERSION_INFO_TYPE_t;
typedef struct MI_ISP_IQ_WDR_TYPE_s MI_ISP_IQ_WDR_TYPE_t;
typedef struct MI_ISP_IQ_WDRCurveAdv_TYPE_s MI_ISP_IQ_WDRCurveAdv_TYPE_t;
typedef struct MI_ISP_IQ_YUVGAMMA_TYPE_s MI_ISP_IQ_YUVGAMMA_TYPE_t;
typedef struct MI_VPE_IspApiHeader_s MI_VPE_IspApiHeader_t;
typedef struct MI_ISP_EXCUTE_CMD_ARRAY_s MI_ISP_EXCUTE_CMD_ARRAY_t;
struct MI_ISP_EXCUTE_CMD_ARRAY_s {
	MI_U32 u32CmdType;
	MI_U16 u16APIID;
	MI_S32 (*callback)(MI_U32, MI_U8 **, MI_U8);
};
struct MI_VPE_IspApiHeader_s {
	MI_U32 u32HeadSize;
	MI_U32 u32DataLen;
	MI_U32 u32CtrlID;
	MI_U32 u32Channel;
	MI_S32 s32Ret;
};
typedef enum {
	SS_FALSE = 0,
	SS_TRUE = 1,
	SS_BOOL_MAX = 2,
} MI_ISP_BOOL_e;
typedef enum {
	SS_OP_TYP_AUTO = 0,
	SS_OP_TYP_MANUAL = 1,
	SS_OP_TYP_MODE_MAX = 2,
} MI_ISP_OP_TYPE_e;
typedef struct YUVGAMMA_AUTO_ATTR_s YUVGAMMA_AUTO_ATTR_t;
typedef struct YUVGAMMA_PAMAR_s YUVGAMMA_PAMAR_t;
struct YUVGAMMA_PAMAR_s {
	MI_U16 u16LutY[256];
	MI_U16 u16LutU[128];
	MI_U16 u16LutV[128];
};
struct YUVGAMMA_AUTO_ATTR_s {
	YUVGAMMA_PAMAR_t stParaAPI[16];
};
typedef struct YUVGAMMA_MANUAL_ATTR_s YUVGAMMA_MANUAL_ATTR_t;
struct YUVGAMMA_MANUAL_ATTR_s {
	YUVGAMMA_PAMAR_t stParaAPI;
};
struct MI_ISP_IQ_YUVGAMMA_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	MI_ISP_OP_TYPE_e enOpType;
	YUVGAMMA_AUTO_ATTR_t stAuto;
	YUVGAMMA_MANUAL_ATTR_t stManual;
};
typedef struct WDRCurveAdv_AUTO_ATTR_s WDRCurveAdv_AUTO_ATTR_t;
typedef struct WDRCurveAdv_PARAM_s WDRCurveAdv_PARAM_t;
struct WDRCurveAdv_PARAM_s {
	MI_U16 u16Slope;
	MI_U8 u8TransitionPoint0;
	MI_U8 u8TransitionPoint1;
	MI_U8 u8SaturatedPoint;
	MI_U8 u8CurveModeSel;
};
struct WDRCurveAdv_AUTO_ATTR_s {
	WDRCurveAdv_PARAM_t stParaAPI[16];
};
typedef struct WDRCurveAdv_MANUAL_ATTR_s WDRCurveAdv_MANUAL_ATTR_t;
struct WDRCurveAdv_MANUAL_ATTR_s {
	WDRCurveAdv_PARAM_t stParaAPI;
};
struct MI_ISP_IQ_WDRCurveAdv_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	MI_ISP_OP_TYPE_e enOpType;
	WDRCurveAdv_AUTO_ATTR_t stAuto;
	WDRCurveAdv_MANUAL_ATTR_t stManual;
};
typedef struct WDR_AUTO_ATTR_s WDR_AUTO_ATTR_t;
typedef struct WDR_PARAM_s WDR_PARAM_t;
struct WDR_PARAM_s {
	MI_U8 u8BoxNum;
	MI_ISP_BOOL_e bAutoDetailEnhance;
	MI_U8 u8ManualDetailEnhance;
	MI_U8 u8GlobalDarkToneEnhance;
	MI_U8 u8WDRStrByY[33];
	MI_U8 u8Strength;
	MI_U8 u8DarkLimit;
	MI_U8 u8BrightLimit;
};
struct WDR_AUTO_ATTR_s {
	WDR_PARAM_t stParaAPI[(16)];
};
typedef struct WDR_MANUAL_ATTR_s WDR_MANUAL_ATTR_t;
struct WDR_MANUAL_ATTR_s {
	WDR_PARAM_t stParaAPI;
};
struct MI_ISP_IQ_WDR_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	MI_ISP_OP_TYPE_e enOpType;
	WDR_AUTO_ATTR_t stAuto;
	WDR_MANUAL_ATTR_t stManual;
};
typedef struct IQ_VERSION_INFO_PARAM_s IQ_VERSION_INFO_PARAM_t;
struct IQ_VERSION_INFO_PARAM_s {
	MI_U32 u32Vendor;
	MI_U32 u32Major;
	MI_U32 u32Minor;
};
struct MI_ISP_IQ_VERSION_INFO_TYPE_s {
	IQ_VERSION_INFO_PARAM_t stParaAPI;
};
typedef struct SHARPNESS_AUTO_ATTR_s SHARPNESS_AUTO_ATTR_t;
typedef struct SHARPNESS_PARAM_s SHARPNESS_PARAM_t;
struct SHARPNESS_PARAM_s {
	struct {
		MI_U8 u8OverShootGain;
		MI_U8 u8UnderShootGain;
		MI_U8 u8CorLUT[6];
		MI_U8 u8SclLUT[6];
	} stEdgeCtrl;
	struct {
		MI_U8 u8OverShootGain;
		MI_U8 u8UnderShootGain;
		MI_U8 u8CorLUT[6];
		MI_U8 u8SclLUT[6];
	} stTextureCtrl;
	MI_U8 u8EdgeKillLUT[6];
	MI_U8 u8CornerReduce;
	MI_ISP_BOOL_e bDirEn;
	MI_U16 u16SharpnessUD;
	MI_U16 u16SharpnessD;
	MI_U16 u16DetailTh;
	MI_U8 u8DetailByY[6];
	MI_U16 u16OverShootLimit;
	MI_U16 u16UnderShootLimit;
};
struct SHARPNESS_AUTO_ATTR_s {
	SHARPNESS_PARAM_t stParaAPI[(16)];
};
typedef struct SHARPNESS_MANUAL_ATTR_s SHARPNESS_MANUAL_ATTR_t;
struct SHARPNESS_MANUAL_ATTR_s {
	SHARPNESS_PARAM_t stParaAPI;
};
struct MI_ISP_IQ_SHARPNESS_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	MI_ISP_OP_TYPE_e enOpType;
	SHARPNESS_AUTO_ATTR_t stAuto;
	SHARPNESS_MANUAL_ATTR_t stManual;
};
typedef struct SATURATION_AUTO_ATTR_s SATURATION_AUTO_ATTR_t;
typedef struct SATURATION_PARAM_s SATURATION_PARAM_t;
struct SATURATION_PARAM_s {
	MI_U8 u8SatAllStr;
	MI_U8 u8SatByYSFTAdv[5];
	MI_U8 u8SatByYLUTAdv[6];
	MI_U8 u8SatBySSFTAdv[5];
	MI_U8 u8SatBySLUTAdv[6];
	MI_U8 u8SatCoring;
};
struct SATURATION_AUTO_ATTR_s {
	SATURATION_PARAM_t stParaAPI[16];
};
typedef struct SATURATION_MANUAL_ATTR_s SATURATION_MANUAL_ATTR_t;
struct SATURATION_MANUAL_ATTR_s {
	SATURATION_PARAM_t stParaAPI;
};
struct MI_ISP_IQ_SATURATION_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	MI_ISP_OP_TYPE_e enOpType;
	SATURATION_AUTO_ATTR_t stAuto;
	SATURATION_MANUAL_ATTR_t stManual;
};
typedef struct RGBMATRIX_AUTO_ATTR_s RGBMATRIX_AUTO_ATTR_t;
typedef struct RGBMATRIX_PARAM_s RGBMATRIX_PARAM_t;
struct RGBMATRIX_PARAM_s {
	MI_U16 u16CCTthr;
	MI_U16 u16CCM[9];
	MI_U8 u8CCMSat;
};
struct RGBMATRIX_AUTO_ATTR_s {
	MI_ISP_BOOL_e bISOActEn;
	RGBMATRIX_PARAM_t stParaAPI[(16)];
};
typedef struct RGBMATRIX_MANUAL_ATTR_s RGBMATRIX_MANUAL_ATTR_t;
struct RGBMATRIX_MANUAL_ATTR_s {
	MI_U16 u16CCM[9];
	MI_U8 u8CCMSat;
};
struct MI_ISP_IQ_RGBMATRIX_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	MI_ISP_OP_TYPE_e enOpType;
	RGBMATRIX_AUTO_ATTR_t stAuto;
	RGBMATRIX_MANUAL_ATTR_t stManual;
};
typedef struct RGBIR_AUTO_ATTR_s RGBIR_AUTO_ATTR_t;
typedef struct RGBIR_PARAM_s RGBIR_PARAM_t;
struct RGBIR_PARAM_s {
	MI_U8 u8IrPosType;
	MI_ISP_BOOL_e bRemovelEn;
	MI_U16 u16Ratio_R[6];
	MI_U16 u16Ratio_G[6];
	MI_U16 u16Ratio_B[6];
};
struct RGBIR_AUTO_ATTR_s {
	RGBIR_PARAM_t stParaAPI[16];
};
typedef struct RGBIR_MANUAL_ATTR_s RGBIR_MANUAL_ATTR_t;
struct RGBIR_MANUAL_ATTR_s {
	RGBIR_PARAM_t stParaAPI;
};
struct MI_ISP_IQ_RGBIR_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	MI_ISP_OP_TYPE_e enOpType;
	RGBIR_AUTO_ATTR_t stAuto;
	RGBIR_MANUAL_ATTR_t stManual;
};
typedef struct RGBGAMMA_AUTO_ATTR_s RGBGAMMA_AUTO_ATTR_t;
typedef struct RGBGAMMA_PARAM_s RGBGAMMA_PARAM_t;
struct RGBGAMMA_PARAM_s {
	MI_U16 u16LutR[256];
	MI_U16 u16LutG[256];
	MI_U16 u16LutB[256];
};
struct RGBGAMMA_AUTO_ATTR_s {
	RGBGAMMA_PARAM_t stParaAPI[16];
};
typedef struct RGBGAMMA_MANUAL_ATTR_s RGBGAMMA_MANUAL_ATTR_t;
struct RGBGAMMA_MANUAL_ATTR_s {
	RGBGAMMA_PARAM_t stParaAPI;
};
struct MI_ISP_IQ_RGBGAMMA_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	MI_ISP_OP_TYPE_e enOpType;
	RGBGAMMA_AUTO_ATTR_t stAuto;
	RGBGAMMA_MANUAL_ATTR_t stManual;
};
typedef struct R2Y_MANUAL_ATTR_s R2Y_MANUAL_ATTR_t;
typedef struct R2Y_PARAM_s R2Y_PARAM_t;
struct R2Y_PARAM_s {
	MI_U16 u16Matrix[9];
	MI_U8 u8AddY16;
};
struct R2Y_MANUAL_ATTR_s {
	R2Y_PARAM_t stParaAPI;
};
struct MI_ISP_IQ_R2Y_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	R2Y_MANUAL_ATTR_t stManual;
};
typedef struct IQ_PARAM_INIT_INFO_PARAM_s IQ_PARAM_INIT_INFO_PARAM_t;
struct IQ_PARAM_INIT_INFO_PARAM_s {
	MI_ISP_BOOL_e bFlag;
};
struct MI_ISP_IQ_PARAM_INIT_INFO_TYPE_s {
	IQ_PARAM_INIT_INFO_PARAM_t stParaAPI;
};
typedef struct PFC_AUTO_ATTR_s PFC_AUTO_ATTR_t;
typedef struct PFC_PARAM_s PFC_PARAM_t;
struct PFC_PARAM_s {
	MI_U8 u8Strength;
	MI_U16 u16HueAngleStart;
	MI_U16 u16HueAngleEnd;
	MI_U16 u16SatThreshold;
	MI_U8 u8YSensitivity;
	MI_U16 u16StrengthByDY[8];
};
struct PFC_AUTO_ATTR_s {
	PFC_PARAM_t paraAPI[(16)];
};
typedef struct PFC_MANUAL_ATTR_s PFC_MANUAL_ATTR_t;
struct PFC_MANUAL_ATTR_s {
	PFC_PARAM_t paraAPI;
};
struct MI_ISP_IQ_PFC_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	MI_ISP_OP_TYPE_e enOpType;
	PFC_AUTO_ATTR_t stAuto;
	PFC_MANUAL_ATTR_t stManual;
};
typedef struct OBC_AUTO_ATTR_s OBC_AUTO_ATTR_t;
typedef struct OBC_PARAM_s OBC_PARAM_t;
struct OBC_PARAM_s {
	MI_U16 u16ValR;
	MI_U16 u16ValGr;
	MI_U16 u16ValGb;
	MI_U16 u16ValB;
};
struct OBC_AUTO_ATTR_s {
	OBC_PARAM_t stParaAPI[16];
};
typedef struct OBC_MANUAL_ATTR_s OBC_MANUAL_ATTR_t;
struct OBC_MANUAL_ATTR_s {
	OBC_PARAM_t stParaAPI;
};
struct MI_ISP_IQ_OBC_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	MI_ISP_OP_TYPE_e enOpType;
	OBC_AUTO_ATTR_t stAuto;
	OBC_MANUAL_ATTR_t stManual;
};
typedef struct NRLUMA_AUTO_ATTR_s NRLUMA_AUTO_ATTR_t;
typedef struct NRLUMA_PARAM_s NRLUMA_PARAM_t;
struct NRLUMA_PARAM_s {
	MI_ISP_BOOL_e bLumaAdjEn;
	MI_U8 u8LumaX[9];
	MI_U16 u16LumaStrByY[10];
	MI_U8 u8Wei[20];
};
struct NRLUMA_AUTO_ATTR_s {
	NRLUMA_PARAM_t stParaAPI[(16)];
};
typedef struct NRLUMA_MANUAL_ATTR_s NRLUMA_MANUAL_ATTR_t;
struct NRLUMA_MANUAL_ATTR_s {
	NRLUMA_PARAM_t stParaAPI;
};
struct MI_ISP_IQ_NRLUMA_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	MI_ISP_OP_TYPE_e enOpType;
	NRLUMA_AUTO_ATTR_t stAuto;
	NRLUMA_MANUAL_ATTR_t stManual;
};
typedef struct NRDESPIKE_AUTO_ATTR_s NRDESPIKE_AUTO_ATTR_t;
typedef struct NRDESPIKE_PARAM_s NRDESPIKE_PARAM_t;
struct NRDESPIKE_PARAM_s {
	MI_U8 u8BlendRatio;
	MI_U8 u8StrengthCenterNeighbor;
	MI_U8 u8StrengthMeanStd;
	MI_U8 u8StrengthCornerCross;
	MI_U8 u8DiffGainMeanStd;
	MI_U16 u16DiffGainCenterNeighbor;
	MI_U16 u16DiffThdCornerCross;
};
struct NRDESPIKE_AUTO_ATTR_s {
	NRDESPIKE_PARAM_t stParaAPI[(16)];
};
typedef struct NRDESPIKE_MANUAL_ATTR_s NRDESPIKE_MANUAL_ATTR_t;
struct NRDESPIKE_MANUAL_ATTR_s {
	NRDESPIKE_PARAM_t stParaAPI;
};
struct MI_ISP_IQ_NRDESPIKE_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	MI_ISP_OP_TYPE_e enOpType;
	NRDESPIKE_AUTO_ATTR_t stAuto;
	NRDESPIKE_MANUAL_ATTR_t stManual;
};
typedef struct NRChroma_AUTO_ATTR_s NRChroma_AUTO_ATTR_t;
typedef struct NRChroma_PARAM_s NRChroma_PARAM_t;
struct NRChroma_PARAM_s {
	MI_U8 u8MatchRatio;
	MI_U16 u16UvTh;
	MI_U16 u16StrengthByCEdge[6];
};
struct NRChroma_AUTO_ATTR_s {
	NRChroma_PARAM_t stParaAPI[16];
};
typedef struct NRChroma_MANUAL_ATTR_s NRChroma_MANUAL_ATTR_t;
struct NRChroma_MANUAL_ATTR_s {
	NRChroma_PARAM_t stParaAPI;
};
struct MI_ISP_IQ_NRChroma_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	MI_ISP_OP_TYPE_e enOpType;
	NRChroma_AUTO_ATTR_t stAuto;
	NRChroma_MANUAL_ATTR_t stManual;
};
struct MI_ISP_IQ_NR3D_P1_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	MI_ISP_OP_TYPE_e enOpType;
	struct {
		struct {
			MI_U16 u16MdThd;
			MI_U16 u16MdGain;
			MI_U8 u8TfStr;
			MI_U8 u8TfStrEx;
			MI_U8 u8MdThdByY[16];
			MI_U8 u8MdGainByY[16];
			MI_U8 u8M2SLut[16];
			MI_U8 u8TfLut[16];
		} stParaAPI[(16)];
	} stAuto;
	struct {
		struct {
			MI_U16 u16MdThd;
			MI_U16 u16MdGain;
			MI_U8 u8TfStr;
			MI_U8 u8TfStrEx;
			MI_U8 u8MdThdByY[16];
			MI_U8 u8MdGainByY[16];
			MI_U8 u8M2SLut[16];
			MI_U8 u8TfLut[16];
		} stParaAPI;
	} stManual;
};
typedef struct NR3D_AUTO_ATTR_s NR3D_AUTO_ATTR_t;
typedef struct NR3D_PARAM_s NR3D_PARAM_t;
struct NR3D_PARAM_s {
	MI_U16 u16MdThd;
	MI_U16 u16MdGain;
	MI_U8 u8TfStr;
	MI_U8 u8TfStrEx;
	MI_U8 u8MdThdByY[16];
	MI_U8 u8MdGainByY[16];
	MI_U8 u8M2SLut[16];
	MI_U8 u8TfLut[16];
	MI_U8 u8YSfStr;
	MI_U8 u8YSfBlendLut[16];
};
struct NR3D_AUTO_ATTR_s {
	NR3D_PARAM_t stParaAPI[(16)];
};
typedef struct NR3D_MANUAL_ATTR_s NR3D_MANUAL_ATTR_t;
struct NR3D_MANUAL_ATTR_s {
	NR3D_PARAM_t stParaAPI;
};
struct MI_ISP_IQ_NR3D_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	MI_ISP_OP_TYPE_e enOpType;
	NR3D_AUTO_ATTR_t stAuto;
	NR3D_MANUAL_ATTR_t stManual;
};
typedef struct LIGHTNESS_AUTO_ATTR_s LIGHTNESS_AUTO_ATTR_t;
typedef struct LEVEL_BASE_PARAM_s LEVEL_BASE_PARAM_t;
struct LEVEL_BASE_PARAM_s {
	MI_U32 u32Lev;
};
struct LIGHTNESS_AUTO_ATTR_s {
	LEVEL_BASE_PARAM_t stParaAPI[16];
};
typedef struct LIGHTNESS_MANUAL_ATTR_s LIGHTNESS_MANUAL_ATTR_t;
struct LIGHTNESS_MANUAL_ATTR_s {
	LEVEL_BASE_PARAM_t stParaAPI;
};
struct MI_ISP_IQ_LIGHTNESS_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	MI_ISP_OP_TYPE_e enOpType;
	LIGHTNESS_AUTO_ATTR_t stAuto;
	LIGHTNESS_MANUAL_ATTR_t stManual;
};
struct MI_ISP_IQ_LSC_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	MI_U16 u16RGainTable[255];
	MI_U16 u16GGainTable[255];
	MI_U16 u16BGainTable[255];
};
typedef struct HSV_AUTO_ATTR_s HSV_AUTO_ATTR_t;
typedef struct HSV_PARAM_s HSV_PARAM_t;
typedef short MI_S16;
struct HSV_PARAM_s {
	MI_S16 s16HueLut[24];
	MI_U16 u16SatLut[24];
	MI_S16 s16HueLut_ForUnitCCM[24];
	MI_U16 u16SatLut_ForUnitCCM[24];
	MI_U8 u8GlobalSat;
};
struct HSV_AUTO_ATTR_s {
	HSV_PARAM_t stParaAPI[16];
};
typedef struct HSV_MANUAL_ATTR_s HSV_MANUAL_ATTR_t;
struct HSV_MANUAL_ATTR_s {
	HSV_PARAM_t stParaAPI;
};
struct MI_ISP_IQ_HSV_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	MI_ISP_OP_TYPE_e enOpType;
	HSV_AUTO_ATTR_t stAuto;
	HSV_MANUAL_ATTR_t stManual;
};
typedef struct HDR_AUTO_ATTR_s HDR_AUTO_ATTR_t;
typedef struct HDR_PARAM_s HDR_PARAM_t;
struct HDR_PARAM_s {
	MI_U16 u16SensorExpRatio;
	MI_ISP_BOOL_e bNrEn;
	MI_ISP_BOOL_e bDynRatioEn;
	MI_U8 u8CRefSel;
	MI_U16 u16YwtTh1;
	MI_U16 u16YwtTh2;
};
struct HDR_AUTO_ATTR_s {
	HDR_PARAM_t stParaAPI[(16)];
};
typedef struct HDR_MANUAL_ATTR_s HDR_MANUAL_ATTR_t;
struct HDR_MANUAL_ATTR_s {
	HDR_PARAM_t stParaAPI;
};
struct MI_ISP_IQ_HDR_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	MI_ISP_OP_TYPE_e enOpType;
	HDR_AUTO_ATTR_t stAuto;
	HDR_MANUAL_ATTR_t stManual;
};
typedef struct FAST_MODE_PARAM_s FAST_MODE_PARAM_t;
struct FAST_MODE_PARAM_s {
	MI_ISP_BOOL_e bFastMode;
};
struct MI_ISP_IQ_FAST_MODE_TYPE_s {
	FAST_MODE_PARAM_t stParaAPI;
};
typedef struct FALSECOLOR_AUTO_ATTR_s FALSECOLOR_AUTO_ATTR_t;
typedef struct FALSECOLOR_PARAM_s FALSECOLOR_PARAM_t;
struct FALSECOLOR_PARAM_s {
	MI_U8 u8FreqThrd;
	MI_U8 u8EdgeScoreThrd;
	MI_U8 u8ChromaThrdOfStrengthMax;
	MI_U8 u8ChromaThrdOfStrengthMid;
	MI_U8 u8ChromaThrdOfStrengthMin;
	MI_U8 u8StrengthMid;
	MI_U8 u8StrengthMin;
};
struct FALSECOLOR_AUTO_ATTR_s {
	FALSECOLOR_PARAM_t stParaAPI[16];
};
typedef struct FALSECOLOR_MANUAL_ATTR_s FALSECOLOR_MANUAL_ATTR_t;
struct FALSECOLOR_MANUAL_ATTR_s {
	FALSECOLOR_PARAM_t stParaAPI;
};
struct MI_ISP_IQ_FALSECOLOR_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	MI_ISP_OP_TYPE_e enOpType;
	FALSECOLOR_AUTO_ATTR_t stAuto;
	FALSECOLOR_MANUAL_ATTR_t stManual;
};
struct MI_ISP_IQ_FPN_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	MI_ISP_OP_TYPE_e enOpType;
	struct {
		struct {
			MI_U16 u16Start_X;
			MI_U16 u16Start_Y;
			MI_U16 u16Width;
			MI_U8 u8Height;
			MI_U16 u16Pre_Offset;
			MI_U8 u8Pre_Offset_Sign;
			MI_U16 u16Diff_TH;
			MI_U16 u16Cmp_Ratio;
			MI_U8 u8Frame_Num;
			MI_U8 u8SW_Offset_En;
			MI_U16 u16SW_Cmp_Ratio;
		} stParaAPI[(16)];
	} stAuto;
	struct {
		struct {
			MI_U16 u16Start_X;
			MI_U16 u16Start_Y;
			MI_U16 u16Width;
			MI_U8 u8Height;
			MI_U16 u16Pre_Offset;
			MI_U8 u8Pre_Offset_Sign;
			MI_U16 u16Diff_TH;
			MI_U16 u16Cmp_Ratio;
			MI_U8 u8Frame_Num;
			MI_U8 u8SW_Offset_En;
			MI_U16 u16SW_Cmp_Ratio;
		} stParaAPI;
	} stManual;
};
struct MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_s {
	MI_ISP_BOOL_e bEnable;
};
struct MI_ISP_IQ_EFFECT_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	MI_ISP_BOOL_e bResetFlag;
	struct {
		struct {
			MI_ISP_BOOL_e bEn;
			MI_U8 u8Level;
		} stParaColorToGrey;
		struct {
			MI_ISP_BOOL_e bEn;
			MI_U8 u8Level;
		} stParaSepia;
		struct {
			MI_ISP_BOOL_e bEn;
			MI_U8 u8Level;
		} stParaNegative;
		struct {
			MI_ISP_BOOL_e bEn;
			MI_U8 u8Level;
		} stParaSatOffset;
		struct {
			MI_ISP_BOOL_e bEn;
			MI_U8 u8Level;
		} stParaSatVivid;
		struct {
			MI_ISP_BOOL_e bEn;
			MI_U8 u8Level;
		} stParaSatPale;
		struct {
			MI_ISP_BOOL_e bEn;
			MI_U8 u8Level;
		} stParaSharpOffset;
	} stManual;
};
typedef struct DYNAMIC_DP_AUTO_ATTR_s DYNAMIC_DP_AUTO_ATTR_t;
typedef struct DYNAMIC_DP_PARAM_s DYNAMIC_DP_PARAM_t;
struct DYNAMIC_DP_PARAM_s {
	MI_ISP_BOOL_e bHotPixEn;
	MI_U16 u16HotPixCompSlpoe;
	MI_ISP_BOOL_e bDarkPixEn;
	MI_U16 u16DarkPixCompSlpoe;
	MI_U16 u16DPCTH;
	MI_ISP_BOOL_e bBlendEn;
	MI_U16 u16DiffLut[6];
	MI_U16 u16YLut[6];
};
struct DYNAMIC_DP_AUTO_ATTR_s {
	DYNAMIC_DP_PARAM_t stParaAPI[16];
};
typedef struct DYNAMIC_DP_MANUAL_ATTR_s DYNAMIC_DP_MANUAL_ATTR_t;
struct DYNAMIC_DP_MANUAL_ATTR_s {
	DYNAMIC_DP_PARAM_t stParaAPI;
};
struct MI_ISP_IQ_DYNAMIC_DP_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	MI_ISP_OP_TYPE_e enOpType;
	DYNAMIC_DP_AUTO_ATTR_t stAuto;
	DYNAMIC_DP_MANUAL_ATTR_t stManual;
};
struct MI_ISP_IQ_DEFOG_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	MI_ISP_OP_TYPE_e enOpType;
	MI_U8 u8FlatThrd;
	MI_U8 u8DensityThrd;
	MI_U8 u8ColorSatByColorSatX[8];
	MI_U8 u8ColorSatByColorSatY[8];
	MI_U8 u8ColorSatByDefogGainX[8];
	MI_U8 u8ColorSatByDefogGainY[8];
	MI_U8 u8Strength;
};
typedef struct DEMOSAIC_MANUAL_ATTR_s DEMOSAIC_MANUAL_ATTR_t;
typedef struct DEMOSAIC_PARAM_s DEMOSAIC_PARAM_t;
struct DEMOSAIC_PARAM_s {
	MI_U8 u8DirThrd;
	MI_U8 u8EdgeSmoothThrdY;
	MI_U8 u8EdgeSmoothThrdC;
};
struct DEMOSAIC_MANUAL_ATTR_s {
	DEMOSAIC_PARAM_t stParaAPI;
};
struct MI_ISP_IQ_DEMOSAIC_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	DEMOSAIC_MANUAL_ATTR_t stManual;
};
typedef struct CROSSTALK_AUTO_ATTR_s CROSSTALK_AUTO_ATTR_t;
typedef struct CROSSTALK_PARAM_s CROSSTALK_PARAM_t;
struct CROSSTALK_PARAM_s {
	MI_U8 u8StrengthV2;
	MI_U16 u16ThresholdV2;
	MI_U16 u16ThresholdOffsetV2;
};
struct CROSSTALK_AUTO_ATTR_s {
	CROSSTALK_PARAM_t stParaAPI[(16)];
};
typedef struct CROSSTALK_MANUAL_ATTR_s CROSSTALK_MANUAL_ATTR_t;
struct CROSSTALK_MANUAL_ATTR_s {
	CROSSTALK_PARAM_t stParaAPI;
};
struct MI_ISP_IQ_CROSSTALK_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	MI_ISP_OP_TYPE_e enOpType;
	CROSSTALK_AUTO_ATTR_t stAuto;
	CROSSTALK_MANUAL_ATTR_t stManual;
};
typedef struct CONTRAST_AUTO_ATTR_s CONTRAST_AUTO_ATTR_t;
struct CONTRAST_AUTO_ATTR_s {
	LEVEL_BASE_PARAM_t stParaAPI[16];
};
typedef struct CONTRAST_MANUAL_ATTR_s CONTRAST_MANUAL_ATTR_t;
struct CONTRAST_MANUAL_ATTR_s {
	LEVEL_BASE_PARAM_t stParaAPI;
};
struct MI_ISP_IQ_CONTRAST_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	MI_ISP_OP_TYPE_e enOpType;
	CONTRAST_AUTO_ATTR_t stAuto;
	CONTRAST_MANUAL_ATTR_t stManual;
};
struct MI_ISP_IQ_COLORTOGRAY_TYPE_s {
	MI_ISP_BOOL_e bEnable;
};
typedef struct COLORTRANS_MANUAL_ATTR_s COLORTRANS_MANUAL_ATTR_t;
typedef struct COLORTRANS_PARAM_s COLORTRANS_PARAM_t;
struct COLORTRANS_PARAM_s {
	MI_U16 u16Y_OFST;
	MI_U16 u16U_OFST;
	MI_U16 u16V_OFST;
	MI_U16 u16Matrix[9];
};
struct COLORTRANS_MANUAL_ATTR_s {
	COLORTRANS_PARAM_t stParaAPI;
};
struct MI_ISP_IQ_COLORTRANS_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	COLORTRANS_MANUAL_ATTR_t stManual;
};
typedef struct BRIGHTNESS_AUTO_ATTR_s BRIGHTNESS_AUTO_ATTR_t;
struct BRIGHTNESS_AUTO_ATTR_s {
	LEVEL_BASE_PARAM_t stParaAPI[16];
};
typedef struct BRIGHTNESS_MANUAL_ATTR_s BRIGHTNESS_MANUAL_ATTR_t;
struct BRIGHTNESS_MANUAL_ATTR_s {
	LEVEL_BASE_PARAM_t stParaAPI;
};
struct MI_ISP_IQ_BRIGHTNESS_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	MI_ISP_OP_TYPE_e enOpType;
	BRIGHTNESS_AUTO_ATTR_t stAuto;
	BRIGHTNESS_MANUAL_ATTR_t stManual;
};
typedef enum {
	SS_BYPASS_OFF = 0,
	SS_BYPASS_ON = 1,
	SS_BYPASS_MAX = 2,
} MI_ISP_BYPASS_MODE_e;
typedef enum {
	API20_AUTO = 0,
	API20_FPN = 1,
	API20_CCM = 2,
	API20_SAT = 3,
	API20_OBC = 4,
	API20_OBC_P1 = 5,
	API20_FCOLOR = 6,
	API20_CR = 7,
	API20_NR_DeSpike = 8,
	API20_SHP2 = 9,
	API20_NR_3D = 10,
	API20_BRI = 11,
	API20_LIG = 12,
	API20_CST = 13,
	API20_GMA = 14,
	API20_CTG = 15,
	API20_NR_NLM = 16,
	API20_DEFOG = 17,
	API20_DRC = 18,
	API20_DPC = 19,
	API20_HSV = 20,
	API20_WDR_LOC = 21,
	API20_RGBIR = 22,
	API20_YUVGMA = 23,
	API20_HDR16to12 = 24,
	API20_COLORTRANS = 25,
	API20_HDR = 26,
	API20_EFFECT = 27,
	API20_PFC = 28,
	API20_NRChroma = 29,
	API20_DM = 30,
	API20_NR_3D_P1 = 31,
	API20_WDRCurveAdv = 32,
	API20_MAX = 33,
} MI_ISP_API_ID_e;
struct MI_ISP_API_BYPASS_TYPE_s {
	MI_ISP_BYPASS_MODE_e bEnable;
	MI_ISP_API_ID_e eAPIIndex;
};
struct MI_ISP_AWB_QUERY_INFO_TYPE_s {
	MI_U16 u16Rgain;
	MI_U16 u16Grgain;
	MI_U16 u16Gbgain;
	MI_U16 u16Bgain;
	MI_U16 u16ColorTemp;
	MI_U8 u8WPInd;
	MI_ISP_BOOL_e bMultiLSDetected;
	MI_U8 u8FirstLSInd;
	MI_U8 u8SecondLSInd;
};
struct MI_ISP_AWB_MULTILS_LS_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	MI_U8 u8Sensitive;
	MI_U8 u8CaliStrength;
	MI_U16 u16CcmForLow[9];
	MI_U16 u16CcmForHigh[9];
};
struct MI_ISP_AWB_HW_STATISTICS_TYPE_s {
	MI_U32 nBlkX;
	MI_U32 nBlkY;
	MI_U8 u8AwbBuffer[34560];
};
typedef struct CT_WEIGHT_PARAM_s CT_WEIGHT_PARAM_t;
struct CT_WEIGHT_PARAM_s {
	MI_U16 u16Weight[10];
};
struct MI_ISP_AWB_CT_WEIGHT_TYPE_s {
	MI_U16 u16LvIndex;
	CT_WEIGHT_PARAM_t stParaAPI;
};
struct MI_ISP_AWB_CT_STATISTICS_TYPE_s {
	MI_U16 u16Width;
	MI_U16 u16Height;
	MI_U16 u16StatisX[5760];
	MI_U16 u16StatisY[5760];
};
struct MI_ISP_AWB_CT_CALI_TYPE_s {
	MI_U16 u16StartIdx;
	MI_U16 u16EndIdx;
	MI_U16 u16CtParams[40];
};
typedef struct AWB_ATTR_EXTRA_LIGHTSOURCE_PARAM_s AWB_ATTR_EXTRA_LIGHTSOURCE_PARAM_t;
struct AWB_ATTR_EXTRA_LIGHTSOURCE_PARAM_s {
	MI_U16 u16WhiteRgain;
	MI_U16 u16WhiteBgain;
	MI_U8 u8AreaSize;
	MI_ISP_BOOL_e bExclude;
};
struct MI_ISP_AWB_ATTR_EX_TYPE_s {
	MI_U8 u8AreaScale;
	MI_ISP_BOOL_e bExtraLightEn;
	AWB_ATTR_EXTRA_LIGHTSOURCE_PARAM_t stLightInfo[4];
};
typedef struct MWB_ATTR_PARAM_s MWB_ATTR_PARAM_t;
struct MWB_ATTR_PARAM_s {
	MI_U16 u16Rgain;
	MI_U16 u16Grgain;
	MI_U16 u16Gbgain;
	MI_U16 u16Bgain;
};
typedef struct AWB_ATTR_PARAM_s AWB_ATTR_PARAM_t;
typedef enum {
	SS_AWB_ALG_DEFAULT = 0,
	SS_AWB_ALG_ADVANCE = 1,
	SS_AWB_ALG_MAX = 2,
} MI_ISP_AWB_ALG_TYPE_e;
typedef enum {
	SS_AWB_ADV_DEFAULT = 0,
	SS_AWB_ADV_ADVANCE = 1,
	SS_AWB_ADV_MAX = 0xffffffff,
} MI_ISP_AWB_ADV_TYPE_e;
typedef struct CT_LIMIT_PARAM_s CT_LIMIT_PARAM_t;
struct CT_LIMIT_PARAM_s {
	MI_U16 u16MaxRgain;
	MI_U16 u16MinRgain;
	MI_U16 u16MaxBgain;
	MI_U16 u16MinBgain;
};
typedef struct CT_RATIO_PARAM_s CT_RATIO_PARAM_t;
struct CT_RATIO_PARAM_s {
	MI_U16 u16Ratio[10];
};
struct AWB_ATTR_PARAM_s {
	MI_U8 u8Speed;
	MI_U8 u8Tolerance;
	MI_U16 u16RefColorTemp;
	MI_U16 u16RefRgain;
	MI_U16 u16RefBgain;
	MI_U16 u16ZoneSel;
	MI_ISP_AWB_ALG_TYPE_e eAlgType;
	MI_U8 u8RGStrength;
	MI_U8 u8BGStrength;
	CT_LIMIT_PARAM_t stCTLimit;
	CT_WEIGHT_PARAM_t stLvWeight[(18)];
	CT_RATIO_PARAM_t stPreferRRatio[(18)];
	CT_RATIO_PARAM_t stPreferBRatio[(18)];
	MI_ISP_BOOL_e bWpWeightEnable;
	MI_U16 u16WpWeight[(10)];
	MI_U32 u32WeightWin[(81)];
};
struct MI_ISP_AWB_ATTR_TYPE_s {
	MI_ISP_SM_STATE_TYPE_e eState;
	MI_ISP_OP_TYPE_e eOpType;
	MWB_ATTR_PARAM_t stManualParaAPI;
	AWB_ATTR_PARAM_t stAutoParaAPI;
};
struct MI_ISP_AE_EXPO_VALUE_TYPE_s {
	MI_U32 u32FNx10;
	MI_U32 u32SensorGain;
	MI_U32 u32ISPGain;
	MI_U32 u32US;
};
struct MI_ISP_AE_HIST_WEIGHT_Y_TYPE_s {
	MI_U32 u32LumY;
	MI_U32 u32AvgY;
	MI_U32 u32Hits[128];
};
struct MI_ISP_AE_EXPO_INFO_TYPE_s {
	MI_ISP_BOOL_e bIsStable;
	MI_ISP_BOOL_e bIsReachBoundary;
	MI_ISP_AE_EXPO_VALUE_TYPE_t stExpoValueLong;
	MI_ISP_AE_EXPO_VALUE_TYPE_t stExpoValueShort;
	MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t stHistWeightY;
	MI_U32 u32LVx10;
	MI_S32 s32BV;
	MI_U32 u32SceneTarget;
};
typedef struct WIN_WEIGHT_PARAM_s WIN_WEIGHT_PARAM_t;
struct WIN_WEIGHT_PARAM_s {
	MI_U8 u8AverageTbl[1024];
	MI_U8 u8CenterTbl[1024];
	MI_U8 u8SpotTbl[1024];
};
struct MI_ISP_AE_WIN_WEIGHT_TYPE_s {
	MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e eTypeID;
	WIN_WEIGHT_PARAM_t stParaAPI;
};
struct MI_ISP_AE_INTP_LUT_TYPE_s {
	MI_U16 u16NumOfPoints;
	MI_U32 u32Y[16];
	MI_U32 u32X[16];
};
typedef enum {
	SS_AE_STRATEGY_BRIGHTTONE = 0,
	SS_AE_STRATEGY_DARKTONE = 1,
	SS_AE_STRATEGY_AUTO = 2,
	SS_AE_STRATEGY_MAX = 3,
} MI_ISP_AE_STRATEGY_TYPE_e;
struct MI_ISP_AE_STRATEGY_TYPE_s {
	MI_ISP_AE_STRATEGY_TYPE_e eAEStrategyMode;
	MI_U32 u32Weighting;
	MI_ISP_AE_INTP_LUT_TYPE_t stUpperOffset;
	MI_ISP_AE_INTP_LUT_TYPE_t stLowerOffset;
	MI_U32 u32BrightToneStrength;
	MI_U32 u32BrightToneSensitivity;
	MI_U32 u32DarkToneStrength;
	MI_U32 u32DarkToneSensitivity;
	MI_U32 u32AutoStrength;
	MI_U32 u32AutoSensitivity;
};
struct MI_ISP_AE_RGBIR_AE_TYPE_s {
	MI_ISP_BOOL_e bEnable;
	MI_U16 u16MaxYWithIR;
	MI_U16 u16MinISPGainCompRatio;
};
typedef struct EXPO_POINT_PARAM_s EXPO_POINT_PARAM_t;
struct EXPO_POINT_PARAM_s {
	MI_U32 u32FNumx10;
	MI_U32 u32Shutter;
	MI_U32 u32TotalGain;
	MI_U32 u32SensorGain;
};
struct MI_ISP_AE_EXPO_TABLE_TYPE_s {
	MI_U32 u32NumPoints;
	EXPO_POINT_PARAM_t stExpoTbl[16];
};
struct MI_ISP_AE_HDR_TYPE_s {
	MI_ISP_AE_INTP_LUT_TYPE_t stAeHdrRatio;
};
struct MI_ISP_AE_EXPO_LIMIT_TYPE_s {
	MI_U32 u32MinShutterUS;
	MI_U32 u32MaxShutterUS;
	MI_U32 u32MinFNx10;
	MI_U32 u32MaxFNx10;
	MI_U32 u32MinSensorGain;
	MI_U32 u32MinISPGain;
	MI_U32 u32MaxSensorGain;
	MI_U32 u32MaxISPGain;
};
struct MI_ISP_AE_EV_COMP_TYPE_s {
	MI_S32 s32EV;
	MI_U32 u32Grad;
};
typedef struct CONV_THD_PARAM_s CONV_THD_PARAM_t;
struct CONV_THD_PARAM_s {
	MI_U32 u32InThd;
	MI_U32 u32OutThd;
};
typedef struct CONV_SPEED_PARAM_s CONV_SPEED_PARAM_t;
struct CONV_SPEED_PARAM_s {
	MI_U32 u32SpeedX[4];
	MI_U32 u32SpeedY[4];
};
struct MI_ISP_AE_CONV_CONDITON_TYPE_s {
	CONV_THD_PARAM_t stConvThrd;
	CONV_SPEED_PARAM_t stConvSpeed;
};

extern MI_S32 MI_ISP_AE_GetAeHwAvgStats(MI_U32 Channel, MI_ISP_AE_HW_STATISTICS_t *data);
extern MI_S32 MI_ISP_AE_GetConverge(MI_U32 Channel, MI_ISP_AE_CONV_CONDITON_TYPE_t *data);
extern MI_S32 MI_ISP_AE_GetEVComp(MI_U32 Channel, MI_ISP_AE_EV_COMP_TYPE_t *data);
extern MI_S32 MI_ISP_AE_GetExpoMode(MI_U32 Channel, MI_ISP_AE_MODE_TYPE_e *data);
extern MI_S32 MI_ISP_AE_GetExposureLimit(MI_U32 Channel, MI_ISP_AE_EXPO_LIMIT_TYPE_t *data);
extern MI_S32 MI_ISP_AE_GetFlicker(MI_U32 Channel, MI_ISP_AE_FLICKER_TYPE_e *data);
extern MI_S32 MI_ISP_AE_GetHDR(MI_U32 Channel, MI_ISP_AE_HDR_TYPE_t *data);
extern MI_S32 MI_ISP_AE_GetHisto0HwStats(MI_U32 Channel, MI_ISP_HISTO_HW_STATISTICS_t *data);
extern MI_S32 MI_ISP_AE_GetHisto1HwStats(MI_U32 Channel, MI_ISP_HISTO_HW_STATISTICS_t *data);
extern MI_S32 MI_ISP_AE_GetHistoWghtY(MI_U32 Channel, MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t *data);
extern MI_S32 MI_ISP_AE_GetManualExpo(MI_U32 Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data);
extern MI_S32 MI_ISP_AE_GetManualShortExpo(MI_U32 Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data);
extern MI_S32 MI_ISP_AE_GetPlainLongExpoTable(MI_U32 Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data);
extern MI_S32 MI_ISP_AE_GetPlainShortExpoTable(MI_U32 Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data);
extern MI_S32 MI_ISP_AE_GetRGBIRAE(MI_U32 Channel, MI_ISP_AE_RGBIR_AE_TYPE_t *data);
extern MI_S32 MI_ISP_AE_GetState(MI_U32 Channel, MI_ISP_SM_STATE_TYPE_e *data);
extern MI_S32 MI_ISP_AE_GetStrategy(MI_U32 Channel, MI_ISP_AE_STRATEGY_TYPE_t *data);
extern MI_S32 MI_ISP_AE_GetTarget(MI_U32 Channel, MI_ISP_AE_INTP_LUT_TYPE_t *data);
extern MI_S32 MI_ISP_AE_GetWinWgt(MI_U32 Channel, MI_ISP_AE_WIN_WEIGHT_TYPE_t *data);
extern MI_S32 MI_ISP_AE_GetWinWgtType(MI_U32 Channel, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *data);
extern MI_S32 MI_ISP_AE_QueryExposureInfo(MI_U32 Channel, MI_ISP_AE_EXPO_INFO_TYPE_t *data);
extern MI_S32 MI_ISP_AE_SetConverge(MI_U32 Channel, MI_ISP_AE_CONV_CONDITON_TYPE_t *data);
extern MI_S32 MI_ISP_AE_SetEVComp(MI_U32 Channel, MI_ISP_AE_EV_COMP_TYPE_t *data);
extern MI_S32 MI_ISP_AE_SetExpoMode(MI_U32 Channel, MI_ISP_AE_MODE_TYPE_e *data);
extern MI_S32 MI_ISP_AE_SetExposureLimit(MI_U32 Channel, MI_ISP_AE_EXPO_LIMIT_TYPE_t *data);
extern MI_S32 MI_ISP_AE_SetFlicker(MI_U32 Channel, MI_ISP_AE_FLICKER_TYPE_e *data);
extern MI_S32 MI_ISP_AE_SetHDR(MI_U32 Channel, MI_ISP_AE_HDR_TYPE_t *data);
extern MI_S32 MI_ISP_AE_SetManualExpo(MI_U32 Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data);
extern MI_S32 MI_ISP_AE_SetManualShortExpo(MI_U32 Channel, MI_ISP_AE_EXPO_VALUE_TYPE_t *data);
extern MI_S32 MI_ISP_AE_SetPlainLongExpoTable(MI_U32 Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data);
extern MI_S32 MI_ISP_AE_SetPlainShortExpoTable(MI_U32 Channel, MI_ISP_AE_EXPO_TABLE_TYPE_t *data);
extern MI_S32 MI_ISP_AE_SetRGBIRAE(MI_U32 Channel, MI_ISP_AE_RGBIR_AE_TYPE_t *data);
extern MI_S32 MI_ISP_AE_SetState(MI_U32 Channel, MI_ISP_SM_STATE_TYPE_e *data);
extern MI_S32 MI_ISP_AE_SetStrategy(MI_U32 Channel, MI_ISP_AE_STRATEGY_TYPE_t *data);
extern MI_S32 MI_ISP_AE_SetTarget(MI_U32 Channel, MI_ISP_AE_INTP_LUT_TYPE_t *data);
extern MI_S32 MI_ISP_AE_SetWinWgt(MI_U32 Channel, MI_ISP_AE_WIN_WEIGHT_TYPE_t *data);
extern MI_S32 MI_ISP_AE_SetWinWgtType(MI_U32 Channel, MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e *data);
extern MI_U32 MI_ISP_API_CRC32(MI_U8 *data, MI_U32 len);
extern MI_S32 MI_ISP_API_CmdLoadBinFile(MI_U32 Channel, char *filepath, MI_U32 user_key);
extern MI_S32 MI_ISP_API_CmdLoadCaliData(MI_U32 Channel, MI_ISP_CALI_ITEM_e eCaliItem, char *filepath);
extern void MI_ISP_API_DUMP_PARAM(MI_ISP_API_PARAM_t param);
extern MI_S32 MI_ISP_API_EXCUTE_CMD(MI_U32 Channel, MI_U32 cmd_type, MI_U8 *param_buf);
extern MI_S32 MI_ISP_AWB_GetAttr(MI_U32 Channel, MI_ISP_AWB_ATTR_TYPE_t *data);
extern MI_S32 MI_ISP_AWB_GetAttrEx(MI_U32 Channel, MI_ISP_AWB_ATTR_EX_TYPE_t *data);
extern MI_S32 MI_ISP_AWB_GetAwbHwAvgStats(MI_U32 Channel, MI_ISP_AWB_HW_STATISTICS_t *data);
extern MI_S32 MI_ISP_AWB_GetCTCaliAttr(MI_U32 Channel, MI_ISP_AWB_CT_CALI_TYPE_t *data);
extern MI_S32 MI_ISP_AWB_GetCTStats(MI_U32 Channel, MI_ISP_AWB_CT_STATISTICS_TYPE_t *data);
extern MI_S32 MI_ISP_AWB_GetCTWeight(MI_U32 Channel, MI_ISP_AWB_CT_WEIGHT_TYPE_t *data);
extern MI_S32 MI_ISP_AWB_GetHWStats(MI_U32 Channel, MI_ISP_AWB_HW_STATISTICS_TYPE_t *data);
extern MI_S32 MI_ISP_AWB_GetMultiLSAttr(MI_U32 Channel, MI_ISP_AWB_MULTILS_LS_TYPE_t *data);
extern MI_S32 MI_ISP_AWB_QueryInfo(MI_U32 Channel, MI_ISP_AWB_QUERY_INFO_TYPE_t *data);
extern MI_S32 MI_ISP_AWB_SetAttr(MI_U32 Channel, MI_ISP_AWB_ATTR_TYPE_t *data);
extern MI_S32 MI_ISP_AWB_SetAttrEx(MI_U32 Channel, MI_ISP_AWB_ATTR_EX_TYPE_t *data);
extern MI_S32 MI_ISP_AWB_SetCTCaliAttr(MI_U32 Channel, MI_ISP_AWB_CT_CALI_TYPE_t *data);
extern MI_S32 MI_ISP_AWB_SetCTWeight(MI_U32 Channel, MI_ISP_AWB_CT_WEIGHT_TYPE_t *data);
extern MI_S32 MI_ISP_AWB_SetMultiLSAttr(MI_U32 Channel, MI_ISP_AWB_MULTILS_LS_TYPE_t *data);
extern MI_S32 MI_ISP_CUS3A_CaptureHdrRawImage(MI_U32 Channel, CusHdrRawImage_t *data);
extern MI_S32 MI_ISP_CUS3A_Enable(MI_U32 Channel, Cus3AEnable_t *data);
extern MI_S32 MI_ISP_CUS3A_EnableISPOutImage(MI_U32 Channel, CusISPOutImage_t *data);
extern MI_S32 MI_ISP_CUS3A_GetAFFilter(MI_U32 Channel, CusAFFilter_t *data);
extern MI_S32 MI_ISP_CUS3A_GetAFFilterSq(MI_U32 Channel, CusAFFilterSq_t *data);
extern MI_S32 MI_ISP_CUS3A_GetAFRoiMode(MI_U32 Channel, CusAFRoiMode_t *data);
extern MI_S32 MI_ISP_CUS3A_GetAFStats(MI_U32 Channel, CusAFStats_t *data);
extern MI_S32 MI_ISP_CUS3A_GetAFWindow(MI_U32 Channel, CusAFWin_t *data);
extern MI_S32 MI_ISP_CUS3A_GetAeInitStatus(MI_U32 Channel, CusAEInitParam_t *data);
extern MI_S32 MI_ISP_CUS3A_GetAeStatus(MI_U32 Channel, CusAEInfo_t *data);
extern MI_S32 MI_ISP_CUS3A_GetAwbStatus(MI_U32 Channel, CusAWBInfo_t *data);
extern MI_S32 MI_ISP_CUS3A_GetISPOutImageCount(MI_U32 Channel, MI_U32 *data);
extern MI_S32 MI_ISP_CUS3A_GetImageResolution(MI_U32 Channel, CusImageResolution_t *data);
extern MI_S32 MI_ISP_CUS3A_SetAEHistogramWindow(MI_U32 Channel, CusAEHistWin_t *data);
extern MI_S32 MI_ISP_CUS3A_SetAEWindowBlockNumber(MI_U32 Channel, MS_CUST_AE_WIN_BLOCK_NUM_TYPE_e *data);
extern MI_S32 MI_ISP_CUS3A_SetAFFilter(MI_U32 Channel, CusAFFilter_t *data);
extern MI_S32 MI_ISP_CUS3A_SetAFFilterSq(MI_U32 Channel, CusAFFilterSq_t *data);
extern MI_S32 MI_ISP_CUS3A_SetAFRoiMode(MI_U32 Channel, CusAFRoiMode_t *data);
extern MI_S32 MI_ISP_CUS3A_SetAFWindow(MI_U32 Channel, CusAFWin_t *data);
extern MI_S32 MI_ISP_CUS3A_SetAWBSampling(MI_U32 Channel, CusAWBSample_t *data);
extern MI_S32 MI_ISP_CUS3A_SetAeParam(MI_U32 Channel, CusAEResult_t *data);
extern MI_S32 MI_ISP_CUS3A_SetAwbParam(MI_U32 Channel, CusAWBResult_t *data);
extern MI_S32 MI_ISP_GetDebugLevel_AE(MI_U32 Channel, MI_S32 *data);
extern MI_S32 MI_ISP_GetDebugLevel_AWB(MI_U32 Channel, MI_S32 *data);
extern MI_S32 MI_ISP_IQ_GetAPIBypassMode(MI_U32 Channel, MI_ISP_API_BYPASS_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetBrightness(MI_U32 Channel, MI_ISP_IQ_BRIGHTNESS_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetCOLORTRANS(MI_U32 Channel, MI_ISP_IQ_COLORTRANS_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetColorToGray(MI_U32 Channel, MI_ISP_IQ_COLORTOGRAY_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetContrast(MI_U32 Channel, MI_ISP_IQ_CONTRAST_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetCrossTalk(MI_U32 Channel, MI_ISP_IQ_CROSSTALK_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetDEMOSAIC(MI_U32 Channel, MI_ISP_IQ_DEMOSAIC_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetDefog(MI_U32 Channel, MI_ISP_IQ_DEFOG_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetDynamicDP(MI_U32 Channel, MI_ISP_IQ_DYNAMIC_DP_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetEffect(MI_U32 Channel, MI_ISP_IQ_EFFECT_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetEnSysMcnrMemory(MI_U32 Channel, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetFPN(MI_U32 Channel, MI_ISP_IQ_FPN_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetFalseColor(MI_U32 Channel, MI_ISP_IQ_FALSECOLOR_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetFastMode(MI_U32 Channel, MI_ISP_IQ_FAST_MODE_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetHDR(MI_U32 Channel, MI_ISP_IQ_HDR_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetHSV(MI_U32 Channel, MI_ISP_IQ_HSV_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetIQMode(MI_U32 Channel, MI_ISP_IQ_PARAM_MODE_e *data);
extern MI_S32 MI_ISP_IQ_GetIQind(MI_U32 Channel, MI_ISP_IQ_INDEX_e *data);
extern MI_S32 MI_ISP_IQ_GetLSC(MI_U32 Channel, MI_ISP_IQ_LSC_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetLightness(MI_U32 Channel, MI_ISP_IQ_LIGHTNESS_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetNR3D(MI_U32 Channel, MI_ISP_IQ_NR3D_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetNR3D_P1(MI_U32 Channel, MI_ISP_IQ_NR3D_P1_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetNRChroma(MI_U32 Channel, MI_ISP_IQ_NRChroma_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetNRDeSpike(MI_U32 Channel, MI_ISP_IQ_NRDESPIKE_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetNRLuma(MI_U32 Channel, MI_ISP_IQ_NRLUMA_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetOBC(MI_U32 Channel, MI_ISP_IQ_OBC_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetOBC_P1(MI_U32 Channel, MI_ISP_IQ_OBC_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetPFC(MI_U32 Channel, MI_ISP_IQ_PFC_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetParaInitStatus(MI_U32 Channel, MI_ISP_IQ_PARAM_INIT_INFO_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetR2Y(MI_U32 Channel, MI_ISP_IQ_R2Y_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetRGBGamma(MI_U32 Channel, MI_ISP_IQ_RGBGAMMA_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetRGBIR(MI_U32 Channel, MI_ISP_IQ_RGBIR_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetRGBMatrix(MI_U32 Channel, MI_ISP_IQ_RGBMATRIX_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetSaturation(MI_U32 Channel, MI_ISP_IQ_SATURATION_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetSharpness(MI_U32 Channel, MI_ISP_IQ_SHARPNESS_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetVersionInfo(MI_U32 Channel, MI_ISP_IQ_VERSION_INFO_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetWDR(MI_U32 Channel, MI_ISP_IQ_WDR_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetWDRCurveAdv(MI_U32 Channel, MI_ISP_IQ_WDRCurveAdv_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_GetYUVGamma(MI_U32 Channel, MI_ISP_IQ_YUVGAMMA_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetAPIBypassMode(MI_U32 Channel, MI_ISP_API_BYPASS_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetBrightness(MI_U32 Channel, MI_ISP_IQ_BRIGHTNESS_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetCOLORTRANS(MI_U32 Channel, MI_ISP_IQ_COLORTRANS_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetColorToGray(MI_U32 Channel, MI_ISP_IQ_COLORTOGRAY_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetContrast(MI_U32 Channel, MI_ISP_IQ_CONTRAST_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetCrossTalk(MI_U32 Channel, MI_ISP_IQ_CROSSTALK_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetDEMOSAIC(MI_U32 Channel, MI_ISP_IQ_DEMOSAIC_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetDefog(MI_U32 Channel, MI_ISP_IQ_DEFOG_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetDynamicDP(MI_U32 Channel, MI_ISP_IQ_DYNAMIC_DP_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetEffect(MI_U32 Channel, MI_ISP_IQ_EFFECT_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetEnSysMcnrMemory(MI_U32 Channel, MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetFPN(MI_U32 Channel, MI_ISP_IQ_FPN_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetFalseColor(MI_U32 Channel, MI_ISP_IQ_FALSECOLOR_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetFastMode(MI_U32 Channel, MI_ISP_IQ_FAST_MODE_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetHDR(MI_U32 Channel, MI_ISP_IQ_HDR_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetHSV(MI_U32 Channel, MI_ISP_IQ_HSV_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetIQMode(MI_U32 Channel, MI_ISP_IQ_PARAM_MODE_e *data);
extern MI_S32 MI_ISP_IQ_SetLSC(MI_U32 Channel, MI_ISP_IQ_LSC_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetLightness(MI_U32 Channel, MI_ISP_IQ_LIGHTNESS_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetNR3D(MI_U32 Channel, MI_ISP_IQ_NR3D_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetNR3D_P1(MI_U32 Channel, MI_ISP_IQ_NR3D_P1_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetNRChroma(MI_U32 Channel, MI_ISP_IQ_NRChroma_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetNRDeSpike(MI_U32 Channel, MI_ISP_IQ_NRDESPIKE_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetNRLuma(MI_U32 Channel, MI_ISP_IQ_NRLUMA_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetOBC(MI_U32 Channel, MI_ISP_IQ_OBC_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetOBC_P1(MI_U32 Channel, MI_ISP_IQ_OBC_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetPFC(MI_U32 Channel, MI_ISP_IQ_PFC_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetR2Y(MI_U32 Channel, MI_ISP_IQ_R2Y_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetRGBGamma(MI_U32 Channel, MI_ISP_IQ_RGBGAMMA_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetRGBIR(MI_U32 Channel, MI_ISP_IQ_RGBIR_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetRGBMatrix(MI_U32 Channel, MI_ISP_IQ_RGBMATRIX_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetSaturation(MI_U32 Channel, MI_ISP_IQ_SATURATION_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetSharpness(MI_U32 Channel, MI_ISP_IQ_SHARPNESS_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetWDR(MI_U32 Channel, MI_ISP_IQ_WDR_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetWDRCurveAdv(MI_U32 Channel, MI_ISP_IQ_WDRCurveAdv_TYPE_t *data);
extern MI_S32 MI_ISP_IQ_SetYUVGamma(MI_U32 Channel, MI_ISP_IQ_YUVGAMMA_TYPE_t *data);
extern MI_S32 MI_ISP_SetDebugLevel_AE(MI_U32 Channel, MI_S32 *data);
extern MI_S32 MI_ISP_SetDebugLevel_AWB(MI_U32 Channel, MI_S32 *data);
extern MI_S32 call_MI_ISP_AE_SetAEHDR(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_AE_SetConverge(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_AE_SetEVComp(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_AE_SetExpoMode(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_AE_SetExposureLimit(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_AE_SetFlicker(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_AE_SetManualExpo(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_AE_SetManualShortExpo(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_AE_SetPlainLongExpoTable(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_AE_SetPlainShortExpoTable(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_AE_SetRGBIRAE(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_AE_SetState(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_AE_SetStrategy(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_AE_SetTarget(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_AE_SetWinWgt(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_AWB_SetAttr(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_AWB_SetAttrEx(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_AWB_SetCTCaliAttr(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_AWB_SetMultiLSAttr(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetBrightness(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetCOLORTRANS(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetColorToGray(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetContrast(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetCrossTalk(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetDeMosaic(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetDefog(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetDynamicDP(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetFPN(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetFalseColor(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetHDR(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetHSV(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetLSC(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetLightness(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetNR3D(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetNR3D_P1(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetNRChroma(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetNRDeSpike(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetNRLuma(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetOBC(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetOBC_P1(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetPFC(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetRGBGamma(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetRGBIR(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetRGBMatrix(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetSaturation(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetSharpness(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetWDR(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetWDRCurveAdv(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 call_MI_ISP_IQ_SetYUVGamma(MI_U32 Channel, MI_U8 **param_ary, MI_U8 param_num);
extern MI_S32 MI_VPE_GetIspApiData(MI_VPE_IspApiHeader_t *pstIspDataHeader, void *pVirData);
extern MI_S32 MI_VPE_SetIspApiData(MI_VPE_IspApiHeader_t *pstIspDataHeader, void *pVirData);

extern __attribute__((visibility("hidden"))) MI_ISP_EXCUTE_CMD_ARRAY_t isp_cmd_tbl[49];
#endif
