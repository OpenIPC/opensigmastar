/*
 * Types, prototypes and globals of libmi_iqserver.so. Names and types are from a later
 * SigmaStar build of the library with debug information, corrected to this one.
 */
#ifndef LIBMI_IQSERVER_H
#define LIBMI_IQSERVER_H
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
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <signal.h>
#include <strings.h>
#include <sys/stat.h>

struct MI_IQSERVER_Buff_s;
struct MI_IQSERVER_CmdHeader_s;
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
struct MI_ISP_AWB_ATTR_TYPE_s;
struct MI_ISP_AWB_ATTR_EX_TYPE_s;
struct MI_ISP_AWB_CT_CALI_TYPE_s;
struct MI_ISP_AWB_CT_STATISTICS_TYPE_s;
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
struct MI_SNR_PADInfo_s;
struct MI_SNR_PlaneInfo_s;
struct MI_SYS_ChnPort_s;
struct MI_SYS_BufInfo_s;
struct MI_VENC_ChnAttr_s;
struct MI_VENC_Stream_s;
struct MI_VIF_ChnPortAttr_s;
struct MI_VIF_VIFDev2SnrPadMuxConf_s;
struct MI_VIF_DevAttr_s;
struct MI_VPE_PortMode_s;
struct MI_SYS_WindowRect_s;
struct MI_SNR_AttrParallel_s;
struct MI_VIF_SyncAttr_s;
struct MI_SNR_MipiAttr_s;
struct MI_SNR_AttrBt656_s;
struct MI_SYS_WindowSize_s;
struct MI_ISP_API_CHANNEL_ID_TYPE_s;
struct MI_IQSERVER_SensorInfo_s;
struct MI_VENC_Pack_s;
struct MI_VENC_StreamInfoH264_s;
struct MI_VENC_StreamInfoJpeg_s;
struct MI_VENC_StreamInfoH265_s;
union MI_VENC_DataType_s;
struct MI_VENC_PackInfo_s;
struct MI_VENC_Attr_s;
struct MI_VENC_AttrH264_s;
struct MI_VENC_AttrJpeg_s;
struct MI_VENC_AttrH265_s;
struct MI_VENC_RcAttr_s;
struct MI_VENC_AttrH264Cbr_s;
struct MI_VENC_AttrH264Vbr_s;
struct MI_VENC_AttrH264FixQp_s;
struct MI_VENC_AttrH264Abr_s;
struct MI_VENC_AttrH264Avbr_s;
struct MI_VENC_AttrMjpegCbr_s;
struct MI_VENC_AttrMjpegFixQp_s;
struct MI_VENC_AttrH265Cbr_s;
struct MI_VENC_AttrH265Vbr_s;
struct MI_VENC_AttrH265FixQp_s;
struct MI_VENC_AttrH265Avbr_s;
struct MI_VENC_ChnStat_s;
struct MI_IQSERVER_CmdResponse_s;
struct MI_SYS_FrameData_s;
struct MI_SYS_FrameIspInfo_s;
struct MI_SYS_RawData_s;
struct MI_SYS_MetaData_s;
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
struct AWB_ATTR_EXTRA_LIGHTSOURCE_PARAM_s;
struct MWB_ATTR_PARAM_s;
struct AWB_ATTR_PARAM_s;
struct CT_LIMIT_PARAM_s;
struct CT_WEIGHT_PARAM_s;
struct CT_RATIO_PARAM_s;
struct WIN_WEIGHT_PARAM_s;
struct EXPO_POINT_PARAM_s;
struct CONV_THD_PARAM_s;
struct CONV_SPEED_PARAM_s;

typedef enum {
	E_MI_SYS_DATA_PRECISION_8BPP = 0,
	E_MI_SYS_DATA_PRECISION_10BPP = 1,
	E_MI_SYS_DATA_PRECISION_12BPP = 2,
	E_MI_SYS_DATA_PRECISION_14BPP = 3,
	E_MI_SYS_DATA_PRECISION_16BPP = 4,
	E_MI_SYS_DATA_PRECISION_MAX = 5,
} MI_SYS_DataPrecision_e;
typedef unsigned char MI_BOOL;
typedef int MI_S32;
typedef struct MI_IQSERVER_Buff_s MI_IQSERVER_Buff_t;
typedef unsigned int MI_U32;
typedef unsigned char MI_U8;
typedef unsigned short MI_U16;
typedef struct MI_IQSERVER_CmdHeader_s MI_IQSERVER_CmdHeader_t;
typedef enum {
	E_MI_IQSERVER_CMD_RESERVED = 0,
	E_MI_IQSERVER_CMD_CUST_DEF = 1,
	E_MI_IQSERVER_CMD_SET_MODE = 2,
	E_MI_IQSERVER_CMD_GET_MODE = 3,
	E_MI_IQSERVER_CMD_GET_PIC = 4,
	E_MI_IQSERVER_CMD_SET_API = 5,
	E_MI_IQSERVER_CMD_GET_API = 6,
	E_MI_IQSERVER_CMD_UPLOAD_FILE = 7,
	E_MI_IQSERVER_CMD_DOWNLOAD_FILE = 8,
} MI_IQSERVER_CmdType_e;
struct MI_IQSERVER_CmdHeader_s {
	MI_IQSERVER_CmdType_e CmdType;
	MI_U32 CmdLen;
};
typedef enum {
	E_MI_IQSERVER_RES_OK = 0,
	E_MI_IQSERVER_RES_ERROR = 1,
} MI_IQSERVER_ResCode_e;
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
typedef struct MI_ISP_AWB_ATTR_TYPE_s MI_ISP_AWB_ATTR_TYPE_t;
typedef struct MI_ISP_AWB_ATTR_EX_TYPE_s MI_ISP_AWB_ATTR_EX_TYPE_t;
typedef struct MI_ISP_AWB_CT_CALI_TYPE_s MI_ISP_AWB_CT_CALI_TYPE_t;
typedef struct MI_ISP_AWB_CT_STATISTICS_TYPE_s MI_ISP_AWB_CT_STATISTICS_TYPE_t;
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
	MI_U32 u32image_width;
	MI_U32 u32image_height;
	MI_U32 u32Node;
	MI_U32 u32PixelDepth;
} CusImageResolution_t;
_Static_assert(sizeof(CusImageResolution_t) == 16, "CusImageResolution_t");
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
typedef enum {
	E_MI_SNR_PAD_ID_0 = 0,
	E_MI_SNR_PAD_ID_1 = 1,
	E_MI_SNR_PAD_ID_2 = 2,
	E_MI_SNR_PAD_ID_3 = 3,
	E_MI_SNR_PAD_ID_MAX = 3,
	E_MI_SNR_PAD_ID_NA = 255,
} MI_SNR_PAD_ID_e;
typedef struct MI_SNR_PADInfo_s MI_SNR_PADInfo_t;
typedef struct MI_SNR_PlaneInfo_s MI_SNR_PlaneInfo_t;
typedef struct MI_SYS_ChnPort_s MI_SYS_ChnPort_t;
typedef enum {
	E_MI_SYS_BIND_TYPE_FRAME_BASE = 1,
	E_MI_SYS_BIND_TYPE_SW_LOW_LATENCY = 2,
	E_MI_SYS_BIND_TYPE_REALTIME = 4,
	E_MI_SYS_BIND_TYPE_HW_AUTOSYNC = 8,
	E_MI_SYS_BIND_TYPE_HW_RING = 16,
} MI_SYS_BindType_e;
typedef struct MI_SYS_BufInfo_s MI_SYS_BufInfo_t;
typedef MI_S32 MI_SYS_BUF_HANDLE;
typedef unsigned long long MI_PHY;
typedef MI_S32 MI_VENC_CHN;
typedef struct MI_VENC_ChnAttr_s MI_VENC_ChnAttr_t;
typedef struct MI_VENC_Stream_s MI_VENC_Stream_t;
typedef int MI_VIF_CHN;
typedef int MI_VIF_PORT;
typedef MI_S32 MI_VIF_DEV;
typedef struct MI_VIF_ChnPortAttr_s MI_VIF_ChnPortAttr_t;
typedef struct MI_VIF_VIFDev2SnrPadMuxConf_s MI_VIF_Dev2SnrPadMuxCfg_t;
typedef struct MI_VIF_DevAttr_s MI_VIF_DevAttr_t;
typedef MI_U32 MI_VPE_CHANNEL;
typedef MI_U32 MI_VPE_PORT;
typedef struct MI_VPE_PortMode_s MI_VPE_PortMode_t;
typedef struct MI_SYS_WindowRect_s MI_SYS_WindowRect_t;
typedef enum {
	E_MI_VIF_MODE_BT656 = 0,
	E_MI_VIF_MODE_DIGITAL_CAMERA = 1,
	E_MI_VIF_MODE_BT1120_STANDARD = 2,
	E_MI_VIF_MODE_BT1120_INTERLEAVED = 3,
	E_MI_VIF_MODE_MIPI = 4,
	E_MI_VIF_MODE_MAX = 5,
} MI_VIF_IntfMode_e;
typedef enum {
	E_MI_VIF_HDR_TYPE_OFF = 0,
	E_MI_VIF_HDR_TYPE_VC = 1,
	E_MI_VIF_HDR_TYPE_DOL = 2,
	E_MI_VIF_HDR_TYPE_EMBEDDED = 3,
	E_MI_VIF_HDR_TYPE_LI = 4,
	E_MI_VIF_HDR_TYPE_MAX = 5,
} MI_VIF_HDRType_e;
typedef struct MI_SNR_AttrParallel_s MI_SNR_AttrParallel_t;
typedef struct MI_VIF_SyncAttr_s MI_VIF_SyncAttr_t;
typedef enum {
	E_MI_VIF_PIN_POLAR_POS = 0,
	E_MI_VIF_PIN_POLAR_NEG = 1,
} MI_VIF_Polar_e;
struct MI_VIF_SyncAttr_s {
	MI_VIF_Polar_e eVsyncPolarity;
	MI_VIF_Polar_e eHsyncPolarity;
	MI_VIF_Polar_e ePclkPolarity;
	MI_U32 VsyncDelay;
	MI_U32 HsyncDelay;
	MI_U32 PclkDelay;
};
struct MI_SNR_AttrParallel_s {
	MI_VIF_SyncAttr_t stSyncAttr;
};
typedef struct MI_SNR_MipiAttr_s MI_SNR_MipiAttr_t;
typedef enum {
	E_MI_VIF_INPUT_DATA_VUVU = 0,
	E_MI_VIF_INPUT_DATA_UVUV = 1,
	E_MI_VIF_INPUT_DATA_UYVY = 0,
	E_MI_VIF_INPUT_DATA_VYUY = 1,
	E_MI_VIF_INPUT_DATA_YUYV = 2,
	E_MI_VIF_INPUT_DATA_YVYU = 3,
	E_MI_VIF_INPUT_DATA_MAX = 4,
} MI_VIF_DataYuvSeq_e;
typedef enum {
	E_MI_SNR_HDR_HW_MODE_NONE = 0,
	E_MI_SNR_HDR_HW_MODE_SONY_DOL = 1,
	E_MI_SNR_HDR_HW_MODE_DCG = 2,
	E_MI_SNR_HDR_HW_MODE_EMBEDDED_RAW8 = 3,
	E_MI_SNR_HDR_HW_MODE_EMBEDDED_RAW10 = 4,
	E_MI_SNR_HDR_HW_MODE_EMBEDDED_RAW12 = 5,
	E_MI_SNR_HDR_HW_MODE_EMBEDDED_RAW16 = 6,
} MI_SNR_HDRHWMode_e;
struct MI_SNR_MipiAttr_s {
	MI_U32 u32LaneNum;
	MI_U32 u32DataFormat;
	MI_VIF_DataYuvSeq_e eDataYUVOrder;
	MI_U32 u32HsyncMode;
	MI_U32 u32Sampling_delay;
	MI_SNR_HDRHWMode_e eHdrHWmode;
	MI_U32 u32Hdr_Virchn_num;
	MI_U32 u32Long_packet_type[2];
};
typedef struct MI_SNR_AttrBt656_s MI_SNR_AttrBt656_t;
typedef enum {
	E_MI_VIF_CLK_EDGE_SINGLE_UP = 0,
	E_MI_VIF_CLK_EDGE_SINGLE_DOWN = 1,
	E_MI_VIF_CLK_EDGE_DOUBLE = 2,
	E_MI_VIF_CLK_EDGE_MAX = 3,
} MI_VIF_ClkEdge_e;
typedef enum {
	E_MI_VIF_BITORDER_NORMAL = 0,
	E_MI_VIF_BITORDER_REVERSED = 1,
} MI_VIF_BitOrder_e;
struct MI_SNR_AttrBt656_s {
	MI_U32 u32Multiplex_num;
	MI_VIF_SyncAttr_t stSyncAttr;
	MI_VIF_ClkEdge_e eClkEdge;
	MI_VIF_BitOrder_e eBitSwap;
};
typedef union {
	MI_SNR_AttrParallel_t stParallelAttr;
	MI_SNR_MipiAttr_t stMipiAttr;
	MI_SNR_AttrBt656_t stBt656Attr;
} MI_SNR_IntfAttr_u;
struct MI_SNR_PADInfo_s {
	MI_U32 u32PlaneCount;
	MI_VIF_IntfMode_e eIntfMode;
	MI_VIF_HDRType_e eHDRMode;
	MI_SNR_IntfAttr_u unIntfAttr;
};
typedef signed char MI_S8;
struct MI_SYS_WindowRect_s {
	MI_U16 u16X;
	MI_U16 u16Y;
	MI_U16 u16Width;
	MI_U16 u16Height;
};
typedef enum {
	E_MI_SYS_PIXEL_BAYERID_RG = 0,
	E_MI_SYS_PIXEL_BAYERID_GR = 1,
	E_MI_SYS_PIXEL_BAYERID_BG = 2,
	E_MI_SYS_PIXEL_BAYERID_GB = 3,
	E_MI_SYS_PIXEL_RGBIR_R0 = 4,
	E_MI_SYS_PIXEL_RGBIR_G0 = 5,
	E_MI_SYS_PIXEL_RGBIR_B0 = 6,
	E_MI_SYS_PIXEL_RGBIR_G1 = 7,
	E_MI_SYS_PIXEL_RGBIR_G2 = 8,
	E_MI_SYS_PIXEL_RGBIR_I0 = 9,
	E_MI_SYS_PIXEL_RGBIR_G3 = 10,
	E_MI_SYS_PIXEL_RGBIR_I1 = 11,
	E_MI_SYS_PIXEL_BAYERID_MAX = 12,
} MI_SYS_BayerId_e;
typedef enum {
	E_MI_SNR_HDR_SOURCE_VC0 = 0,
	E_MI_SNR_HDR_SOURCE_VC1 = 1,
	E_MI_SNR_HDR_SOURCE_VC2 = 2,
	E_MI_SNR_HDR_SOURCE_VC3 = 3,
	E_MI_SNR_HDR_SOURCE_MAX = 4,
} MI_SNR_HDRSrc_e;
typedef enum {
	E_MI_SYS_PIXEL_FRAME_YUV422_YUYV = 0,
	E_MI_SYS_PIXEL_FRAME_ARGB8888 = 1,
	E_MI_SYS_PIXEL_FRAME_ABGR8888 = 2,
	E_MI_SYS_PIXEL_FRAME_BGRA8888 = 3,
	E_MI_SYS_PIXEL_FRAME_RGB565 = 4,
	E_MI_SYS_PIXEL_FRAME_ARGB1555 = 5,
	E_MI_SYS_PIXEL_FRAME_ARGB4444 = 6,
	E_MI_SYS_PIXEL_FRAME_I2 = 7,
	E_MI_SYS_PIXEL_FRAME_I4 = 8,
	E_MI_SYS_PIXEL_FRAME_I8 = 9,
	E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 = 10,
	E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 = 11,
	E_MI_SYS_PIXEL_FRAME_YUV_MST_420 = 12,
	E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE1_H264 = 13,
	E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE2_H265 = 14,
	E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE3_H265 = 15,
	E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE = 16,
	E_MI_SYS_PIXEL_FRAME_RGB_BAYER_NUM = 75,
	E_MI_SYS_PIXEL_FRAME_FORMAT_MAX = 76,
} MI_SYS_PixelFormat_e;
struct MI_SNR_PlaneInfo_s {
	MI_U32 u32PlaneID;
	MI_S8 s8SensorName[32];
	MI_SYS_WindowRect_t stCapRect;
	MI_SYS_BayerId_e eBayerId;
	MI_SYS_DataPrecision_e ePixPrecision;
	MI_SNR_HDRSrc_e eHdrSrc;
};
typedef enum {
	E_MI_VIF_FRAMERATE_FULL = 0,
	E_MI_VIF_FRAMERATE_HALF = 1,
	E_MI_VIF_FRAMERATE_QUARTER = 2,
	E_MI_VIF_FRAMERATE_OCTANT = 3,
	E_MI_VIF_FRAMERATE_THREE_QUARTERS = 4,
	E_MI_VIF_FRAMERATE_MAX = 5,
} MI_VIF_FrameRate_e;
typedef enum {
	E_MI_VIF_SNRPAD_ID_0 = 0,
	E_MI_VIF_SNRPAD_ID_1 = 1,
	E_MI_VIF_SNRPAD_ID_2 = 2,
	E_MI_VIF_SNRPAD_ID_3 = 3,
	E_MI_VIF_SNRPAD_ID_MAX = 4,
	E_MI_VIF_SNRPAD_ID_NA = 255,
} MI_VIF_SNRPad_e;
struct MI_VIF_VIFDev2SnrPadMuxConf_s {
	MI_VIF_SNRPad_e eSensorPadID;
	MI_U32 u32PlaneID;
};
typedef enum {
	E_MI_VIF_WORK_MODE_1MULTIPLEX = 0,
	E_MI_VIF_WORK_MODE_2MULTIPLEX = 1,
	E_MI_VIF_WORK_MODE_4MULTIPLEX = 2,
	E_MI_VIF_WORK_MODE_RGB_REALTIME = 3,
	E_MI_VIF_WORK_MODE_RGB_FRAMEMODE = 4,
	E_MI_VIF_WORK_MODE_MAX = 5,
} MI_VIF_WorkMode_e;
struct MI_VIF_DevAttr_s {
	MI_VIF_IntfMode_e eIntfMode;
	MI_VIF_WorkMode_e eWorkMode;
	MI_VIF_HDRType_e eHDRType;
	MI_VIF_ClkEdge_e eClkEdge;
	MI_VIF_DataYuvSeq_e eDataSeq;
	MI_VIF_BitOrder_e eBitOrder;
	MI_VIF_SyncAttr_t stSyncAttr;
};
typedef struct MI_SYS_WindowSize_s MI_SYS_WindowSize_t;
struct MI_SYS_WindowSize_s {
	MI_U16 u16Width;
	MI_U16 u16Height;
};
typedef enum {
	E_MI_SYS_FIELDTYPE_NONE = 0,
	E_MI_SYS_FIELDTYPE_TOP = 1,
	E_MI_SYS_FIELDTYPE_BOTTOM = 2,
	E_MI_SYS_FIELDTYPE_BOTH = 3,
	E_MI_SYS_FIELDTYPE_NUM = 4,
} MI_SYS_FieldType_e;
typedef enum {
	E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE = 0,
	E_MI_SYS_FRAME_SCAN_MODE_INTERLACE = 1,
	E_MI_SYS_FRAME_SCAN_MODE_MAX = 2,
} MI_SYS_FrameScanMode_e;
struct MI_VIF_ChnPortAttr_s {
	MI_SYS_WindowRect_t stCapRect;
	MI_SYS_WindowSize_t stDestSize;
	MI_SYS_FieldType_e eCapSel;
	MI_SYS_FrameScanMode_e eScanMode;
	MI_SYS_PixelFormat_e ePixFormat;
	MI_VIF_FrameRate_e eFrameRate;
	MI_U32 u32FrameModeLineCount;
};
typedef enum {
	E_MI_MODULE_ID_IVE = 0,
	E_MI_MODULE_ID_VDF = 1,
	E_MI_MODULE_ID_VENC = 2,
	E_MI_MODULE_ID_RGN = 3,
	E_MI_MODULE_ID_AI = 4,
	E_MI_MODULE_ID_AO = 5,
	E_MI_MODULE_ID_VIF = 6,
	E_MI_MODULE_ID_VPE = 7,
	E_MI_MODULE_ID_VDEC = 8,
	E_MI_MODULE_ID_SYS = 9,
	E_MI_MODULE_ID_FB = 10,
	E_MI_MODULE_ID_HDMI = 11,
	E_MI_MODULE_ID_DIVP = 12,
	E_MI_MODULE_ID_GFX = 13,
	E_MI_MODULE_ID_VDISP = 14,
	E_MI_MODULE_ID_DISP = 15,
	E_MI_MODULE_ID_OS = 16,
	E_MI_MODULE_ID_IAE = 17,
	E_MI_MODULE_ID_MD = 18,
	E_MI_MODULE_ID_OD = 19,
	E_MI_MODULE_ID_SHADOW = 20,
	E_MI_MODULE_ID_WARP = 21,
	E_MI_MODULE_ID_UAC = 22,
	E_MI_MODULE_ID_LDC = 23,
	E_MI_MODULE_ID_SD = 24,
	E_MI_MODULE_ID_PANEL = 25,
	E_MI_MODULE_ID_CIPHER = 26,
	E_MI_MODULE_ID_SNR = 27,
	E_MI_MODULE_ID_MAX = 28,
} MI_ModuleId_e;
struct MI_SYS_ChnPort_s {
	MI_ModuleId_e eModId;
	MI_U32 u32DevId;
	MI_U32 u32ChnId;
	MI_U32 u32PortId;
};
typedef struct {
	MI_U32 u32SlaveAddr;
	MI_U32 u32RegLen;
	MI_U32 u32DataLen;
	MI_U32 u32I2cSpeed;
	MI_U32 u32Reg;
	MI_U32 u32Data;
} CusSensorI2cParam_t;
_Static_assert(sizeof(CusSensorI2cParam_t) == 24, "CusSensorI2cParam_t");
typedef struct MI_ISP_API_CHANNEL_ID_TYPE_s MI_ISP_API_CHANNEL_ID_TYPE_t;
typedef struct MI_IQSERVER_SensorInfo_s MI_IQSERVER_SensorInfo_t;
struct MI_IQSERVER_SensorInfo_s {
	MI_U32 width;
	MI_U32 height;
	MI_SYS_BayerId_e bayer_id;
	MI_SYS_DataPrecision_e precision;
};
typedef enum {
	eRawStoreNode_P0HEAD = 0,
	eRawStoreNode_P1HEAD = 1,
	eRawStoreNode_P0TAIL = 2,
	eRawStoreNode_P1TAIL = 3,
	eRawStoreNode_ISPOUT = 4,
	eRawStoreNode_VDOS = 5,
	eRawStoreNode_ISPOUT_BEFORE_YEE = 6,
	eRawStoreNode_RGBIR_IR_ONLY = 7,
} CameraRawStoreNode_e;
typedef struct MI_VENC_Pack_s MI_VENC_Pack_t;
typedef struct MI_VENC_StreamInfoH264_s MI_VENC_StreamInfoH264_t;
typedef enum {
	E_MI_VENC_H264E_REFSLICE_FOR_1X = 1,
	E_MI_VENC_H264E_REFSLICE_FOR_2X = 2,
	E_MI_VENC_H264E_REFSLICE_FOR_4X = 3,
	E_MI_VENC_H264E_REFSLICE_FOR_MAX = 5,
} MI_VENC_H264eRefSliceType_e;
typedef enum {
	E_MI_VENC_BASE_IDR = 0,
	E_MI_VENC_BASE_P_REFTOIDR = 1,
	E_MI_VENC_BASE_P_REFBYBASE = 2,
	E_MI_VENC_BASE_P_REFBYENHANCE = 3,
	E_MI_VENC_ENHANCE_P_REFBYENHANCE = 4,
	E_MI_VENC_ENHANCE_P_NOTFORREF = 5,
	E_MI_VENC_REF_TYPE_MAX = 6,
} MI_VENC_H264eRefType_e;
struct MI_VENC_StreamInfoH264_s {
	MI_U32 u32PicBytesNum;
	MI_U32 u32PSkipMbNum;
	MI_U32 u32IpcmMbNum;
	MI_U32 u32Inter16x8MbNum;
	MI_U32 u32Inter16x16MbNum;
	MI_U32 u32Inter8x16MbNum;
	MI_U32 u32Inter8x8MbNum;
	MI_U32 u32Intra16MbNum;
	MI_U32 u32Intra8MbNum;
	MI_U32 u32Intra4MbNum;
	MI_VENC_H264eRefSliceType_e eRefSliceType;
	MI_VENC_H264eRefType_e eRefType;
	MI_U32 u32UpdateAttrCnt;
	MI_U32 u32StartQp;
};
typedef struct MI_VENC_StreamInfoJpeg_s MI_VENC_StreamInfoJpeg_t;
struct MI_VENC_StreamInfoJpeg_s {
	MI_U32 u32PicBytesNum;
	MI_U32 u32UpdateAttrCnt;
	MI_U32 u32Qfactor;
};
typedef struct MI_VENC_StreamInfoH265_s MI_VENC_StreamInfoH265_t;
typedef MI_VENC_H264eRefType_e MI_VENC_H265eRefType_e;
struct MI_VENC_StreamInfoH265_s {
	MI_U32 u32PicBytesNum;
	MI_U32 u32Inter64x64CuNum;
	MI_U32 u32Inter32x32CuNum;
	MI_U32 u32Inter16x16CuNum;
	MI_U32 u32Inter8x8CuNum;
	MI_U32 u32Intra32x32CuNum;
	MI_U32 u32Intra16x16CuNum;
	MI_U32 u32Intra8x8CuNum;
	MI_U32 u32Intra4x4CuNum;
	MI_VENC_H265eRefType_e eRefType;
	MI_U32 u32UpdateAttrCnt;
	MI_U32 u32StartQp;
};
struct MI_VENC_Stream_s {
	MI_VENC_Pack_t *pstPack;
	MI_U32 u32PackCount;
	MI_U32 u32Seq;
	MI_SYS_BUF_HANDLE hMiSys;
	union {
		MI_VENC_StreamInfoH264_t stH264Info;
		MI_VENC_StreamInfoJpeg_t stJpegInfo;
		MI_VENC_StreamInfoH265_t stH265Info;
	};
};
typedef unsigned long long MI_U64;
typedef union MI_VENC_DataType_s MI_VENC_DataType_t;
typedef enum {
	E_MI_VENC_H264E_NALU_PSLICE = 1,
	E_MI_VENC_H264E_NALU_ISLICE = 5,
	E_MI_VENC_H264E_NALU_SEI = 6,
	E_MI_VENC_H264E_NALU_SPS = 7,
	E_MI_VENC_H264E_NALU_PPS = 8,
	E_MI_VENC_H264E_NALU_IPSLICE = 9,
	E_MI_VENC_H264E_NALU_PREFIX = 14,
	E_MI_VENC_H264E_NALU_MAX = 15,
} MI_VENC_H264eNaluType_e;
typedef enum {
	E_MI_VENC_JPEGE_PACK_ECS = 5,
	E_MI_VENC_JPEGE_PACK_APP = 6,
	E_MI_VENC_JPEGE_PACK_VDO = 7,
	E_MI_VENC_JPEGE_PACK_PIC = 8,
	E_MI_VENC_JPEGE_PACK_MAX = 9,
} MI_VENC_JpegePackType_e;
typedef enum {
	E_MI_VENC_H265E_NALU_PSLICE = 1,
	E_MI_VENC_H265E_NALU_ISLICE = 19,
	E_MI_VENC_H265E_NALU_VPS = 32,
	E_MI_VENC_H265E_NALU_SPS = 33,
	E_MI_VENC_H265E_NALU_PPS = 34,
	E_MI_VENC_H265E_NALU_SEI = 39,
	E_MI_VENC_H265E_NALU_MAX = 40,
} MI_VENC_H265eNaulType_e;
union MI_VENC_DataType_s {
	MI_VENC_H264eNaluType_e eH264EType;
	MI_VENC_JpegePackType_e eJPEGEType;
	MI_VENC_H265eNaulType_e eH265EType;
};
typedef struct MI_VENC_PackInfo_s MI_VENC_PackInfo_t;
struct MI_VENC_PackInfo_s {
	MI_VENC_DataType_t stPackType;
	MI_U32 u32PackOffset;
	MI_U32 u32PackLength;
};
struct MI_VENC_Pack_s {
	MI_PHY phyAddr;
	MI_U8 *pu8Addr;
	MI_U32 u32Len;
	MI_U64 u64PTS;
	MI_BOOL bFrameEnd;
	MI_VENC_DataType_t stDataType;
	MI_U32 u32Offset;
	MI_U32 u32DataNum;
	MI_VENC_PackInfo_t asackInfo[8];
};
typedef struct MI_VENC_Attr_s MI_VENC_Attr_t;
typedef enum {
	E_MI_VENC_MODTYPE_VENC = 1,
	E_MI_VENC_MODTYPE_H264E = 2,
	E_MI_VENC_MODTYPE_H265E = 3,
	E_MI_VENC_MODTYPE_JPEGE = 4,
	E_MI_VENC_MODTYPE_MAX = 5,
} MI_VENC_ModType_e;
typedef struct MI_VENC_AttrH264_s MI_VENC_AttrH264_t;
struct MI_VENC_AttrH264_s {
	MI_U32 u32MaxPicWidth;
	MI_U32 u32MaxPicHeight;
	MI_U32 u32BufSize;
	MI_U32 u32Profile;
	MI_BOOL bByFrame;
	MI_U32 u32PicWidth;
	MI_U32 u32PicHeight;
	MI_U32 u32BFrameNum;
	MI_U32 u32RefNum;
};
typedef struct MI_VENC_AttrJpeg_s MI_VENC_AttrJpeg_t;
struct MI_VENC_AttrJpeg_s {
	MI_U32 u32MaxPicWidth;
	MI_U32 u32MaxPicHeight;
	MI_U32 u32BufSize;
	MI_BOOL bByFrame;
	MI_U32 u32PicWidth;
	MI_U32 u32PicHeight;
	MI_BOOL bSupportDCF;
};
typedef struct MI_VENC_AttrH265_s MI_VENC_AttrH265_t;
struct MI_VENC_AttrH265_s {
	MI_U32 u32MaxPicWidth;
	MI_U32 u32MaxPicHeight;
	MI_U32 u32BufSize;
	MI_U32 u32Profile;
	MI_BOOL bByFrame;
	MI_U32 u32PicWidth;
	MI_U32 u32PicHeight;
	MI_U32 u32BFrameNum;
	MI_U32 u32RefNum;
};
struct MI_VENC_Attr_s {
	MI_VENC_ModType_e eType;
	union {
		MI_VENC_AttrH264_t stAttrH264e;
		MI_VENC_AttrJpeg_t stAttrJpeg;
		MI_VENC_AttrH265_t stAttrH265e;
	};
};
typedef struct MI_VENC_RcAttr_s MI_VENC_RcAttr_t;
typedef enum {
	E_MI_VENC_RC_MODE_H264CBR = 1,
	E_MI_VENC_RC_MODE_H264VBR = 2,
	E_MI_VENC_RC_MODE_H264ABR = 3,
	E_MI_VENC_RC_MODE_H264FIXQP = 4,
	E_MI_VENC_RC_MODE_MJPEGCBR = 5,
	E_MI_VENC_RC_MODE_MJPEGFIXQP = 6,
	E_MI_VENC_RC_MODE_H265CBR = 7,
	E_MI_VENC_RC_MODE_H265VBR = 8,
	E_MI_VENC_RC_MODE_H265FIXQP = 9,
	E_MI_VENC_RC_MODE_MAX = 10,
} MI_VENC_RcMode_e;
typedef struct MI_VENC_AttrH264Cbr_s MI_VENC_AttrH264Cbr_t;
struct MI_VENC_AttrH264Cbr_s {
	MI_U32 u32Gop;
	MI_U32 u32StatTime;
	MI_U32 u32SrcFrmRateNum;
	MI_U32 u32SrcFrmRateDen;
	MI_U32 u32BitRate;
	MI_U32 u32FluctuateLevel;
};
typedef struct MI_VENC_AttrH264Vbr_s MI_VENC_AttrH264Vbr_t;
struct MI_VENC_AttrH264Vbr_s {
	MI_U32 u32Gop;
	MI_U32 u32StatTime;
	MI_U32 u32SrcFrmRateNum;
	MI_U32 u32SrcFrmRateDen;
	MI_U32 u32MaxBitRate;
	MI_U32 u32MaxQp;
	MI_U32 u32MinQp;
};
typedef struct MI_VENC_AttrH264FixQp_s MI_VENC_AttrH264FixQp_t;
struct MI_VENC_AttrH264FixQp_s {
	MI_U32 u32Gop;
	MI_U32 u32SrcFrmRateNum;
	MI_U32 u32SrcFrmRateDen;
	MI_U32 u32IQp;
	MI_U32 u32PQp;
};
typedef struct MI_VENC_AttrH264Abr_s MI_VENC_AttrH264Abr_t;
struct MI_VENC_AttrH264Abr_s {
	MI_U32 u32Gop;
	MI_U32 u32StatTime;
	MI_U32 u32SrcFrmRateNum;
	MI_U32 u32SrcFrmRateDen;
	MI_U32 u32AvgBitRate;
	MI_U32 u32MaxBitRate;
};
typedef struct MI_VENC_AttrH264Avbr_s MI_VENC_AttrH264Avbr_t;
struct MI_VENC_AttrH264Avbr_s {
	MI_U32 u32Gop;
	MI_U32 u32StatTime;
	MI_U32 u32SrcFrmRateNum;
	MI_U32 u32SrcFrmRateDen;
	MI_U32 u32MaxBitRate;
	MI_U32 u32MaxQp;
	MI_U32 u32MinQp;
};
typedef struct MI_VENC_AttrMjpegCbr_s MI_VENC_AttrMjpegCbr_t;
struct MI_VENC_AttrMjpegCbr_s {
	MI_U32 u32BitRate;
	MI_U32 u32SrcFrmRateNum;
	MI_U32 u32SrcFrmRateDen;
};
typedef struct MI_VENC_AttrMjpegFixQp_s MI_VENC_AttrMjpegFixQp_t;
struct MI_VENC_AttrMjpegFixQp_s {
	MI_U32 u32SrcFrmRateNum;
	MI_U32 u32SrcFrmRateDen;
	MI_U32 u32Qfactor;
};
typedef struct MI_VENC_AttrH265Cbr_s MI_VENC_AttrH265Cbr_t;
struct MI_VENC_AttrH265Cbr_s {
	MI_U32 u32Gop;
	MI_U32 u32StatTime;
	MI_U32 u32SrcFrmRateNum;
	MI_U32 u32SrcFrmRateDen;
	MI_U32 u32BitRate;
	MI_U32 u32FluctuateLevel;
};
typedef struct MI_VENC_AttrH265Vbr_s MI_VENC_AttrH265Vbr_t;
struct MI_VENC_AttrH265Vbr_s {
	MI_U32 u32Gop;
	MI_U32 u32StatTime;
	MI_U32 u32SrcFrmRateNum;
	MI_U32 u32SrcFrmRateDen;
	MI_U32 u32MaxBitRate;
	MI_U32 u32MaxQp;
	MI_U32 u32MinQp;
};
typedef struct MI_VENC_AttrH265FixQp_s MI_VENC_AttrH265FixQp_t;
struct MI_VENC_AttrH265FixQp_s {
	MI_U32 u32Gop;
	MI_U32 u32SrcFrmRateNum;
	MI_U32 u32SrcFrmRateDen;
	MI_U32 u32IQp;
	MI_U32 u32PQp;
};
typedef struct MI_VENC_AttrH265Avbr_s MI_VENC_AttrH265Avbr_t;
struct MI_VENC_AttrH265Avbr_s {
	MI_U32 u32Gop;
	MI_U32 u32StatTime;
	MI_U32 u32SrcFrmRateNum;
	MI_U32 u32SrcFrmRateDen;
	MI_U32 u32MaxBitRate;
	MI_U32 u32MaxQp;
	MI_U32 u32MinQp;
};
struct MI_VENC_RcAttr_s {
	MI_VENC_RcMode_e eRcMode;
	union {
		MI_VENC_AttrH264Cbr_t stAttrH264Cbr;
		MI_VENC_AttrH264Vbr_t stAttrH264Vbr;
		MI_VENC_AttrH264FixQp_t stAttrH264FixQp;
		MI_VENC_AttrH264Abr_t stAttrH264Abr;
		MI_VENC_AttrH264Avbr_t stAttrH264Avbr;
		MI_VENC_AttrMjpegCbr_t stAttrMjpegCbr;
		MI_VENC_AttrMjpegFixQp_t stAttrMjpegFixQp;
		MI_VENC_AttrH265Cbr_t stAttrH265Cbr;
		MI_VENC_AttrH265Vbr_t stAttrH265Vbr;
		MI_VENC_AttrH265FixQp_t stAttrH265FixQp;
		MI_VENC_AttrH265Avbr_t stAttrH265Avbr;
	};
	void *pRcAttr;
};
struct MI_VENC_ChnAttr_s {
	MI_VENC_Attr_t stVeAttr;
	MI_VENC_RcAttr_t stRcAttr;
};
typedef enum {
	E_MI_SYS_COMPRESS_MODE_NONE = 0,
	E_MI_SYS_COMPRESS_MODE_SEG = 1,
	E_MI_SYS_COMPRESS_MODE_LINE = 2,
	E_MI_SYS_COMPRESS_MODE_FRAME = 3,
	E_MI_SYS_COMPRESS_MODE_BUTT = 4,
} MI_SYS_CompressMode_e;
struct MI_VPE_PortMode_s {
	MI_U16 u16Width;
	MI_U16 u16Height;
	MI_BOOL bMirror;
	MI_BOOL bFlip;
	MI_SYS_PixelFormat_e ePixelFormat;
	MI_SYS_CompressMode_e eCompressMode;
};
typedef struct MI_VENC_ChnStat_s MI_VENC_ChnStat_t;
struct MI_VENC_ChnStat_s {
	MI_U32 u32LeftPics;
	MI_U32 u32LeftStreamBytes;
	MI_U32 u32LeftStreamFrames;
	MI_U32 u32LeftStreamMillisec;
	MI_U32 u32CurPacks;
	MI_U32 u32LeftRecvPics;
	MI_U32 u32LeftEncPics;
	MI_U32 u32FrmRateNum;
	MI_U32 u32FrmRateDen;
	MI_U32 u32BitRate;
};
typedef struct MI_IQSERVER_CmdResponse_s MI_IQSERVER_CmdResponse_t;
struct MI_IQSERVER_CmdResponse_s {
	MI_IQSERVER_ResCode_e ResCode;
	MI_U32 DataLen;
};
struct MI_IQSERVER_Buff_s {
	MI_U8 *pAddr;
	MI_U32 u32Size;
	MI_U32 u32ContentSize;
};
struct MI_ISP_API_CHANNEL_ID_TYPE_s {
	MI_U32 u32ChannelID;
};
typedef enum {
	E_MI_SYS_BUFDATA_RAW = 0,
	E_MI_SYS_BUFDATA_FRAME = 1,
} MI_SYS_BufDataType_e;
typedef struct MI_SYS_FrameData_s MI_SYS_FrameData_t;
typedef enum {
	E_MI_SYS_FRAME_TILE_MODE_NONE = 0,
	E_MI_SYS_FRAME_TILE_MODE_16x16 = 1,
	E_MI_SYS_FRAME_TILE_MODE_16x32 = 2,
	E_MI_SYS_FRAME_TILE_MODE_32x16 = 3,
	E_MI_SYS_FRAME_TILE_MODE_32x32 = 4,
	E_MI_SYS_FRAME_TILE_MODE_MAX = 5,
} MI_SYS_FrameTileMode_e;
typedef enum {
	REALTIME_FRAME_DATA = 0,
	RINGBUF_FRAME_DATA = 1,
	NORMAL_FRAME_DATA = 2,
} MI_SYS_FrameData_PhySignalType;
typedef struct MI_SYS_FrameIspInfo_s MI_SYS_FrameIspInfo_t;
typedef enum {
	E_MI_SYS_FRAME_ISP_INFO_TYPE_NONE = 0,
	E_MI_SYS_FRAME_ISP_INFO_TYPE_GLOBAL_GRADIENT = 1,
} MI_SYS_FrameIspInfoType_e;
struct MI_SYS_FrameIspInfo_s {
	MI_SYS_FrameIspInfoType_e eType;
	union {
		MI_U32 u32GlobalGradient;
	} uIspInfo;
};
struct MI_SYS_FrameData_s {
	MI_SYS_FrameTileMode_e eTileMode;
	MI_SYS_PixelFormat_e ePixelFormat;
	MI_SYS_CompressMode_e eCompressMode;
	MI_SYS_FrameScanMode_e eFrameScanMode;
	MI_SYS_FieldType_e eFieldType;
	MI_SYS_FrameData_PhySignalType ePhylayoutType;
	MI_U16 u16Width;
	MI_U16 u16Height;
	void *pVirAddr[3];
	MI_PHY phyAddr[3];
	MI_U32 u32Stride[3];
	MI_U32 u32BufSize;
	MI_U16 u16RingBufStartLine;
	MI_U16 u16RingBufRealTotalHeight;
	MI_SYS_FrameIspInfo_t stFrameIspInfo;
};
typedef struct MI_SYS_RawData_s MI_SYS_RawData_t;
struct MI_SYS_RawData_s {
	void *pVirAddr;
	MI_PHY phyAddr;
	MI_U32 u32BufSize;
	MI_U32 u32ContentSize;
	MI_BOOL bEndOfFrame;
	MI_U64 u64SeqNum;
};
typedef struct MI_SYS_MetaData_s MI_SYS_MetaData_t;
struct MI_SYS_MetaData_s {
	void *pVirAddr;
	MI_PHY phyAddr;
	MI_U32 u32Size;
	MI_U32 u32ExtraData;
	MI_ModuleId_e eDataFromModule;
};
struct MI_SYS_BufInfo_s {
	MI_U64 u64Pts;
	MI_U64 u64SidebandMsg;
	MI_SYS_BufDataType_e eBufType;
	MI_BOOL bEndOfStream;
	MI_BOOL bUsrBuf;
	MI_U32 u32SequenceNumber;
	union {
		MI_SYS_FrameData_t stFrameData;
		MI_SYS_RawData_t stRawData;
	};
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
	MI_U8 u8AwbBuffer[34560];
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
typedef struct CT_WEIGHT_PARAM_s CT_WEIGHT_PARAM_t;
struct CT_WEIGHT_PARAM_s {
	MI_U16 u16Weight[10];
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

extern void Convert10BitsTo16Bits(unsigned char *pInbuf, unsigned short *pOutbuf, unsigned long *pu32InSize, unsigned long *pu32OutSize);
extern void Convert12BitsTo16Bits(unsigned char *pInbuf, unsigned short *pOutbuf, unsigned long *pu32InSize, unsigned long *pu32OutSize);
extern void Convert8BitsTo16Bits(unsigned char *pInbuf, unsigned short *pOutbuf, unsigned long *pu32InSize, unsigned long *pu32OutSize);
extern void ConvertOneLineTo16Bits(unsigned char *pbufin, unsigned short *pbufout, unsigned long ulinbufsize, unsigned long uloutbufsize, unsigned short usbitwidth);
extern void ConvertRawImageTo16Bits(void *pBufin, void *pBufout, unsigned long u32Width, unsigned long u32Height, unsigned long u32BitDepth);
extern int IQSERVER_load_xml_data(char **pData, MI_S32 *data_size);
extern MI_S32 MI_IQSERVER_Close(void);
extern void MI_IQSERVER_DisableVif(void);
extern int MI_IQSERVER_DownloadFile(char *CmdBuf, MI_U32 CmdLen, char **GetBuf, int *GetLen);
extern void MI_IQSERVER_EnableVif(MI_BOOL hdrMode);
extern int MI_IQSERVER_FreeDmaBuffer(const char *pName, MI_U32 u32MiuAddr, void *pVirtAddr, MI_U32 u32FreeSize);
extern int MI_IQSERVER_GetApi(int channel, char *CmdBuf, MI_U32 CmdLen, char *GetBuf, int *GetLen);
extern int MI_IQSERVER_GetCameraMode(char *CmdBuf, MI_U32 CmdLen, char *GetBuf, int *GetLen);
extern int MI_IQSERVER_GetIspOutput(MI_U32 vpeChn, char **GetBuf, int *GetLen);
extern int MI_IQSERVER_GetJpeg(MI_U32 vpeChn, char **GetBuf, int *GetLen);
extern int MI_IQSERVER_GetPicture(char *CmdBuf, MI_U32 CmdLen, char **GetBuf, int *GetLen);
extern MI_S32 MI_IQSERVER_Open(MI_U16 width, MI_U16 height, MI_S32 vpeChn);
extern MI_S32 MI_IQSERVER_ProcessCmd(MI_IQSERVER_CmdHeader_t CmdHeader, char *CmdBuf, MI_U32 CmdLen, char **GetBuf, int *GetLen);
extern int MI_IQSERVER_SetApi(int channel, char *CmdBuf, MI_U32 CmdLen);
extern MI_S32 MI_IQSERVER_SetDataPath(char *path);
extern int MI_IQSERVER_UploadFile(char *CmdBuf, int CmdLen, char *GetBuf, int *GetLen, MI_IQSERVER_ResCode_e *ResCode);
extern void *MI_IQSERVER_pAllocDmaBuffer(const char *pName, MI_U32 nReqSize, MI_U32 *pPhysAddr, MI_U32 *pMiuAddr, MI_U8 bCache);
extern int SendResponseData(int Sock, MI_U8 *SndBuf, int SndLen);
extern int SendResponseHeader(int Sock, MI_IQSERVER_ResCode_e ResCode, int DataLen);
extern int mst_ConnectSockCreate(const char *Domain, const char *Port);
extern int mst_ListenSockCreate(int Ip, int Port);
extern int mst_NoBlock_Recv(int Sock, char *pRcvBuf, int BufSize, int RcvSize);
extern int mst_NoBlock_Send(int Sock, char *SndBuf, int Size);
extern int mst_Select(int *sockfdArray, int sockfdNum, int sockfdType, int timeout);
extern int mst_Set_Sock_Attr(int Sock, int SndTimeO, int RcvTimeO, int SndBuf, int RcvBuf);
extern int mst_Set_Sock_KeepAlive(int Sock);
extern int mst_Set_Sock_NoBlock(int Sock);
extern int mst_Set_Sock_NoDelay(int Sock);
extern int mst_Set_Sock_RecvBuf(int Sock, int RcvBuf);
extern int mst_Set_Sock_RecvTimeout(int Sock, int RecvTimeO);
extern int mst_Set_Sock_ReuseAddr(int Sock, int ReuseAddr);
extern int mst_Set_Sock_SendBuf(int Sock, int SendBuf);
extern int mst_Set_Sock_SendTimeout(int Sock, int SendTimeO);
extern int mst_Sock_Accept(int Sock, struct sockaddr *pSockAddr, int *pSockAddrLen);
extern int mst_Sock_Close(int sock);
extern int mst_Sock_Connect(const char *hostname, const char *serv);
extern int mst_Sock_Listen(int Ip, int Port);
extern void thread_cmd_handle(void *arg);
extern void thread_connect_handle(void);
extern void thread_listen_handle(void);
extern MI_S32 MI_ISP_AE_GetConverge(MI_U32 Channel, MI_ISP_AE_CONV_CONDITON_TYPE_t *data);
extern MI_S32 MI_ISP_AE_GetEVComp(MI_U32 Channel, MI_ISP_AE_EV_COMP_TYPE_t *data);
extern MI_S32 MI_ISP_AE_GetExpoMode(MI_U32 Channel, MI_ISP_AE_MODE_TYPE_e *data);
extern MI_S32 MI_ISP_AE_GetExposureLimit(MI_U32 Channel, MI_ISP_AE_EXPO_LIMIT_TYPE_t *data);
extern MI_S32 MI_ISP_AE_GetFlicker(MI_U32 Channel, MI_ISP_AE_FLICKER_TYPE_e *data);
extern MI_S32 MI_ISP_AE_GetHDR(MI_U32 Channel, MI_ISP_AE_HDR_TYPE_t *data);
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
extern MI_S32 MI_ISP_AWB_GetAttr(MI_U32 Channel, MI_ISP_AWB_ATTR_TYPE_t *data);
extern MI_S32 MI_ISP_AWB_GetAttrEx(MI_U32 Channel, MI_ISP_AWB_ATTR_EX_TYPE_t *data);
extern MI_S32 MI_ISP_AWB_GetCTCaliAttr(MI_U32 Channel, MI_ISP_AWB_CT_CALI_TYPE_t *data);
extern MI_S32 MI_ISP_AWB_GetCTStats(MI_U32 Channel, MI_ISP_AWB_CT_STATISTICS_TYPE_t *data);
extern MI_S32 MI_ISP_AWB_GetHWStats(MI_U32 Channel, MI_ISP_AWB_HW_STATISTICS_TYPE_t *data);
extern MI_S32 MI_ISP_AWB_GetMultiLSAttr(MI_U32 Channel, MI_ISP_AWB_MULTILS_LS_TYPE_t *data);
extern MI_S32 MI_ISP_AWB_QueryInfo(MI_U32 Channel, MI_ISP_AWB_QUERY_INFO_TYPE_t *data);
extern MI_S32 MI_ISP_AWB_SetAttr(MI_U32 Channel, MI_ISP_AWB_ATTR_TYPE_t *data);
extern MI_S32 MI_ISP_AWB_SetAttrEx(MI_U32 Channel, MI_ISP_AWB_ATTR_EX_TYPE_t *data);
extern MI_S32 MI_ISP_AWB_SetCTCaliAttr(MI_U32 Channel, MI_ISP_AWB_CT_CALI_TYPE_t *data);
extern MI_S32 MI_ISP_AWB_SetMultiLSAttr(MI_U32 Channel, MI_ISP_AWB_MULTILS_LS_TYPE_t *data);
extern MI_S32 MI_ISP_CUS3A_CaptureHdrRawImage(MI_U32 Channel, CusHdrRawImage_t *data);
extern MI_S32 MI_ISP_CUS3A_EnableISPOutImage(MI_U32 Channel, CusISPOutImage_t *data);
extern MI_S32 MI_ISP_CUS3A_GetAFFilter(MI_U32 Channel, CusAFFilter_t *data);
extern MI_S32 MI_ISP_CUS3A_GetAFFilterSq(MI_U32 Channel, CusAFFilterSq_t *data);
extern MI_S32 MI_ISP_CUS3A_GetAFRoiMode(MI_U32 Channel, CusAFRoiMode_t *data);
extern MI_S32 MI_ISP_CUS3A_GetAFStats(MI_U32 Channel, CusAFStats_t *data);
extern MI_S32 MI_ISP_CUS3A_GetAFWindow(MI_U32 Channel, CusAFWin_t *data);
extern MI_S32 MI_ISP_CUS3A_GetISPOutImageCount(MI_U32 Channel, MI_U32 *data);
extern MI_S32 MI_ISP_CUS3A_GetImageResolution(MI_U32 Channel, CusImageResolution_t *data);
extern MI_S32 MI_ISP_CUS3A_SetAFFilter(MI_U32 Channel, CusAFFilter_t *data);
extern MI_S32 MI_ISP_CUS3A_SetAFFilterSq(MI_U32 Channel, CusAFFilterSq_t *data);
extern MI_S32 MI_ISP_CUS3A_SetAFRoiMode(MI_U32 Channel, CusAFRoiMode_t *data);
extern MI_S32 MI_ISP_CUS3A_SetAFWindow(MI_U32 Channel, CusAFWin_t *data);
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
extern MI_S32 MI_SNR_GetPadInfo(MI_SNR_PAD_ID_e ePADId, MI_SNR_PADInfo_t *pstPadInfo);
extern MI_S32 MI_SNR_GetPlaneInfo(MI_SNR_PAD_ID_e ePADId, MI_U32 u32PlaneID, MI_SNR_PlaneInfo_t *pstPlaneInfo);
extern MI_S32 MI_SNR_GetPlaneMode(MI_SNR_PAD_ID_e ePADId, MI_BOOL *pbEnable);
extern MI_S32 MI_SYS_BindChnPort2(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_U32 u32SrcFrmrate, MI_U32 u32DstFrmrate, MI_SYS_BindType_e eBindType, MI_U32 u32BindParam);
extern MI_S32 MI_SYS_ChnOutputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *pBufHandle);
extern MI_S32 MI_SYS_ChnOutputPortPutBuf(MI_SYS_BUF_HANDLE bufHandle);
extern MI_S32 MI_SYS_MMA_Alloc(MI_U8 *szMMAHeapName, MI_U32 blkSize, MI_PHY *pu64PhyAddr);
extern MI_S32 MI_SYS_MMA_Free(MI_PHY phyAddr);
extern MI_S32 MI_SYS_Mmap(MI_PHY phyAddr, MI_U32 u32Size, void **ppVirtualAddress, MI_BOOL bCache);
extern MI_S32 MI_SYS_Munmap(void *pVirtualAddress, MI_U32 u32Size);
extern MI_S32 MI_SYS_SetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U32 u32UserFrameDepth, MI_U32 u32BufQueueDepth);
extern MI_S32 MI_SYS_UnBindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort);
extern MI_S32 MI_VENC_CreateChn(MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);
extern MI_S32 MI_VENC_DestroyChn(MI_VENC_CHN VeChn);
extern MI_S32 MI_VENC_GetChnDevid(MI_VENC_CHN VeChn, MI_U32 *pu32Devid);
extern MI_S32 MI_VENC_GetStream(MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream, MI_S32 s32MilliSec);
extern MI_S32 MI_VENC_ReleaseStream(MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream);
extern MI_S32 MI_VENC_StartRecvPic(MI_VENC_CHN VeChn);
extern MI_S32 MI_VENC_StopRecvPic(MI_VENC_CHN VeChn);
extern MI_S32 MI_VIF_DisableChnPort(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort);
extern MI_S32 MI_VIF_DisableDev(MI_VIF_DEV u32VifDev);
extern MI_S32 MI_VIF_EnableChnPort(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort);
extern MI_S32 MI_VIF_EnableDev(MI_VIF_DEV u32VifDev);
extern MI_S32 MI_VIF_GetChnPortAttr(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortAttr_t *pstAttr);
extern MI_S32 MI_VIF_SetChnPortAttr(MI_VIF_CHN u32VifChn, MI_VIF_PORT u32ChnPort, MI_VIF_ChnPortAttr_t *pstAttr);
extern MI_S32 MI_VIF_SetDev2SnrPadMux(MI_VIF_Dev2SnrPadMuxCfg_t *pstVifDevMap, MI_U8 u8Length);
extern MI_S32 MI_VIF_SetDevAttr(MI_VIF_DEV u32VifDev, MI_VIF_DevAttr_t *pstDevAttr);
extern MI_S32 MI_VPE_EnablePort(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort);
extern MI_S32 MI_VPE_GetPortMode(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_VPE_PortMode_t *pstVpeMode);
extern MI_S32 MI_VPE_SetPortCrop(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_SYS_WindowRect_t *pstOutCropInfo);
extern MI_S32 MI_VPE_SetPortMode(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_VPE_PortMode_t *pstVpeMode);

extern __attribute__((visibility("hidden"))) MI_U32 vencCaptureChn;
extern __attribute__((visibility("hidden"))) pthread_t threadHdl;
#endif
