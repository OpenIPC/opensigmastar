#ifndef _MI_ISP_IQ_DATATYPE_H_
#define _MI_ISP_IQ_DATATYPE_H_

#include "mi_common.h"

#define MI_ISP_AUTO_NUM (16)
#define ALSC_TBL_MAX 459
#define ALSC_REL_NUM 128
#define ALSC_REL_TBL_NUM 4
#define ENABLE_CCM_COEFF_SUM_INFO 1
#define STITCH_COEFF_NUM (4)
#define STITCH_STATIS_NUM_MAX (16)
#define RGBGAMMA_NUM 256
#define YUVGAMMA_Y_NUM 256
#define YUVGAMMA_U_NUM 128
#define YUVGAMMA_V_NUM 128
#define ADAPTIVE_GAMMA_NUM 256
#define SAT_LUT_X_NUM 5
#define SAT_LUT_Y_NUM 6
#define CCM_COEFF_SUM_INFO_NUM 12
#define CCM_NUM 9
#define NR3D_BY_Y_NUM 12
#define NR3D_BY_MOT_NUM 16
#define NR3D_BY_EDGE_NUM 5
#define NRDESPIKE_BY_EDGE_NUM 16
#define NRDESPIKE_BY_Y_NUM 12
#define NRDESPIKE_STR_BY_Y_NUM 15
#define NRLUMA_ADV_STR_INDEX 2
#define NRLUMA_ADV_KERWEI_NUM 16
#define NRLUMA_ADV_BY_HUE_NUM 24
#define NRLUMA_ADV_LEVEL_NUM 2
#define NRLUMA_ADV_BY_LUMA_NUM 8
#define NRLUMA_ADV_LUMASFT_NUM 7
#define NRLUMA_ADV_BY_MOT_NUM 16
#define NRLUMA_ADV_BY_TEXT_NUM 16
#define NRLUMA_ADV_PIX_NUM 4
#define NRLUMA_ADV_RADIUSSFT_NUM 5
#define NRLUMA_ADV_RADIUS_NUM 6
#define NRCHROMA_BY_CEDGE_NUM 6
#define NRCHROMA_ADV_BY_Y_NUM 8
#define NRCHROMA_ADV_BY_YEDGE_NUM 8
#define NRCHROMA_ADV_BY_CEDGE_NUM 8
#define NRCHROMA_ADV_BY_MOT_NUM 16
#define NRCHROMA_PRE_YC_NUM 2
#define SHARPNESS_FREQ_NUM 3
#define SHARPNESS_FREQ_WEI_NUM 4
#define SHARPNESS_DA_STATE_NUM 2
#define SHARPNESS_DER_Y_NUM 2
#define SHARPNESS_LUT_X_NUM 6
#define SHARPNESS_LUT_Y_NUM 7
#define SHARPNESS_BY_STATE_NUM 9
#define SHARPNESS_BY_Y_NUM 9
#define SHARPNESS_BY_MOT_NUM 16
#define SHARPNESS_BY_HUE_NUM 24
#define SHARPNESS_BY_SAT_NUM 2
#define SHARPNESSEX_FREQ_NUM 2
#define SHARPNESSEX_FREQ_WEI_NUM 4
#define SHARPNESSEX_DER_Y_NUM 2
#define SHARPNESSEX_LUT_X_NUM 6
#define SHARPNESSEX_LUT_Y_NUM 7
#define SHARPNESSEX_BY_STATE_NUM 9
#define SHARPNESSEX_BY_Y_NUM 9
#define SHARPNESSEX_BY_MOT_NUM 16
#define SHARPNESSEX_BY_HUE_NUM 24
#define SHARPNESSEX_BY_SAT_NUM 2
#define CROSSTALK_BY_STD_NUM 15
#define CROSSTALK_BY_Y_NUM 15
#define WDR_BY_Y_NUM 16
#define WDR_BY_Y_SFT_NUM 15
#define WDR_BY_MOT_NUM 16
#define WDR_LTM_BY_Y_NUM 3
#define WDR_NOISE_LEVEL_NUM 10
#define WDR_VND_LUT_X_NUM 8
#define WDR_VND_LUT_Y_NUM 9
#define WDR_CURVE_FULL_LUT_X_NUM 63
#define WDR_CURVE_FULL_LUT_Y_NUM 64
#define WDR_CURVE_FULL_CURVE_NUM 33
#define WDR_PLANE_NUM 4
#define WDR_CONVERT_WDR_CURVE_F_SFT_NUM 63
#define WDR_CONVERT_WDR_CURVE_F_NUM 64
#define WDR_CONVERT_WDR_CURVE_2_NUM 33
#define DYNAMIC_DP_TH_LUT_NUM 8
#define DYNAMIC_DP_TH_SFT_NUM 7
#define DYNAMIC_DP_LUT_NUM 6
#define DYNAMIC_DP_CLUSTER_CH_NUM 4
#define DYNAMIC_DP_CLUSTER_TBL_NUM 6
#define HSV_HUE_NUM 36
#define HSV_SAT_NUM 9
#define HSV_Y_TH 4
#define HSV_PROTECT_TH 2
#define RGBIR_BY_Y_NUM 6
#define PFC_BY_Y_NUM 14
#define PFC_BY_HUE_NUM 32
#define PFC_BY_CONTRAST_NUM 9
#define PFC_BY_Y_SFT_NUM 13
#define PFC_BY_CONTRAST_SFT_NUM 8
#define COLORTRANS_MATRIX_NUM 9
#define HDR_LUT_X_NUM 6
#define HDR_LUT_Y_NUM 7
#define HDR_MOT_LUT_X_NUM 6
#define HDR_MOT_LUT_Y_NUM 7
#define HDR_BLEND_LUT_X_NUM 6
#define HDR_BLEND_LUT_Y_NUM 7
#define HDR_BLEND_V_NUM 2
#define HDR_BY_Y_NUM 16
#define HDR_STR_BY_DIFF 32
#define HDR_EX_MOT_LUT_X_NUM 6
#define INTP_LUT_NUM 16
#define LSC_TBL_SIZE 32
#define LSC_CCT_NUM_MAX 3
#define ALSC_CCT_NUM_MAX 3
#define ALSC_DELTA_LUT_NUM 26
#define R2Y_MATRIX_NUM 9
#define AIBNR_BY_Y_NUM 8
#define AIBNR_BY_MOT_NUM 16
#define AIBNR_BY_EDGE_NUM 8
#define AIBNR_MAX_CUS_PARAM_NUM 64
#define DUMMY_NUM 256
#define DUMMY_EX_NUM 256
#define TEMP_NR3D_NUM 2
#define TEMP_SHARPNESS_NUM 2
#define TEMP_COLOR_TONE_NUM 3
#define TEMP_LUT_NUM 16
#define WDR_VALUE_MAX (1048576)
#define WDR_FCURVE_MAX (64)
#define WDR_FCURVE_Y_MAX (65535)
#define WDR_FCURVE_NODE_NUM (WDR_FCURVE_MAX + 1)
#define WDR_FCURVE_SHIFT_BITS (4)
#define WDR_FCURVE_SHIFT_BITS_MIN (1)
#define WDR_FCURVE_SHIFT_BITS_MAX (19)
#define WDR_PRECURVE_NODE_NUM (33)
#define WDR_IMPROVE_MIN (0)
#define WDR_IMPROVE_MAX (4)
#define WDR_IMPROVE_DR_INIT (50)
#define WDR_IMPROVE_DR_MIN (0)
#define WDR_IMPROVE_DR_MAX (100)
#define WDR_CURVE_KEEP_LUMA (32768)
#define WDR_CURVE_MAX_RATIO_INIT (65536)
#define WDR_SMOOTH_TAP_INIT (1)
#define WDR_SMOOTH_TAP_MIN (0)
#define WDR_SMOOTH_TAP_MAX (5)
#define HDR_RATIO_BASE (1024)
#define HDR_RATIO_COMP_STR_BASE (1024)
#define HDR_RATIO_COMP_STR_IN_MIN (1024)
#define HDR_RATIO_COMP_STR_IN_MAX (2048)
#define HDR_RATIO_COMP_STR_OUT_MIN (2048)
#define HDR_RATIO_COMP_STR_OUT_MAX (1024)
#define WDR_COMP_STR_BASE (64)
#define WDR_COMP_STR_IN_INIT (128)
#define WDR_COMP_STR_IN_MIN (1)
#define WDR_COMP_STR_IN_MEDIAN (128)
#define WDR_COMP_STR_IN_MAX (255)
#define WDR_COMP_STR_OUT_MIN (1 * WDR_COMP_STR_BASE)
#define WDR_COMP_STR_OUT_MEDIAN (16 * WDR_COMP_STR_BASE)
#define WDR_COMP_STR_OUT_MAX (256 * WDR_COMP_STR_BASE)
#define LINEAR_MAGNIFICATION_BASE (256)
#define HDR_LINEAR_TOTAL_BASE (262144)
#define ENABLE_WDRCURVE_DBG_MSG (0)
#define ENABLE_ALIGN_WDRCURVE_USER (0)
#define ENABLE_WDR_GAMMA_CURVE (0)
#define FPN_TBL_NUM (3840)
#define WDR_CURVE_SETPARAM_GLOBAL_TONE (7)
#define WDR_CURVE_SETPARAM_CURVE1 (9)
#define WDR_CURVE_SETPARAM_CURVE2 (9)
#define AIBNR_RANGE_NUM_MAX (4)
#define AIBNR_PREGAIN_NODE_NUM_MAX (7)
#define GAMMA_LUT_NUM 256
#define OBC4CH_NUM 4

typedef enum
{
    E_SS_IQ_FALSE,
    E_SS_IQ_TRUE,
    E_SS_IQ_BOOL_MAX,
} MI_ISP_IQ_Bool_e;

typedef enum
{
    E_SS_IQ_OP_TYP_AUTO,
    E_SS_IQ_OP_TYP_MANUAL,
    E_SS_IQ_OP_TYP_MODE_MAX,
} MI_ISP_IQ_OpType_e;

typedef enum
{
    E_API20_AUTO,
    E_API20_FPN,
    E_API20_CCM,
    E_API20_SAT,
    E_API20_OBC,
    E_API20_OBC_P1,
    E_API20_FCOLOR,
    E_API20_CR,
    E_API20_NR_DESPIKE,
    E_API20_SHP,
    E_API20_NR_3D,
    E_API20_BRI,
    E_API20_LIG,
    E_API20_CST,
    E_API20_GMA,
    E_API20_CTG,
    E_API20_NR_NLM,
    E_API20_DEFOG,
    E_API20_DRC,
    E_API20_DPC,
    E_API20_HSV,
    E_API20_WDR_LOC,
    E_API20_RGBIR,
    E_API20_YUVGMA,
    E_API20_HDR16TO12,
    E_API20_COLORTRANS,
    E_API20_HDR,
    E_API20_EFFECT,
    E_API20_PFC,
    E_API20_SIIR,
    E_API20_DM,
    E_API20_NR_3D_P1,
    E_API20_WDR_CURVE_ADV,
    E_API20_MXNR,
    E_API20_R2Y,
    E_API20_LSC,
    E_API20_LSC_CTRL,
    E_API20_ALSC,
    E_API20_ALSC_CTRL,
    E_API20_DPC_CLUSTER,
    E_API20_PFC_EX,
    E_API20_HDR_EX,
    E_API20_SHP_EX,
    E_API20_NR_3D_EX,
    E_API20_GNR,
    E_API20_DUMMY,
    E_API20_DUMMY_EX,
    E_API20_WDR_CURVE_FULL,
    E_API20_ADAPTIVE_GMA,
    E_API20_XNR,
    E_API20_TEMP,
    E_API20_TEMP_INFO,
    E_API20_CSA,
    E_API20_WDR_LCE,
    E_API20_WDR_NR,
    E_API20_YCLPF,
    E_API20_DARKSHADING,
    E_API20_WDR_LTM,
    E_API20_ALSC_ADJ,
    E_API20_COLORTRANS_EX,
    E_API20_ROI,
    E_API20_OBC_P2,
    E_API20_THERMAL_IR,
    E_API20_DARKFRAME,
    E_API20_DOBC,
    E_API20_WDRCURVE_HDR2LDR,
    E_API20_WDRCURVE_LDR2HDR,
    E_API20_STITCH_LPF,
    E_API20_WDR_CURVE_PARAM,
    E_API20_ALSC_REL,
    E_API20_FPN_CTRL,
    E_API20_AWBALIGN,
    E_API20_HUE,
    E_API20_AIBNR,
    E_API20_AIBNR_EX,
    E_API20_AIWDR_FINE,
    E_API20_AIWDR_COARSE,
    E_API20_FPN_P1,
    E_API20_FPN_P1_CTRL,
    E_API20_AIBNR_CTRL,
    E_API20_AIBNR_OBC,
    E_API20_AIBNR_CUS_PARAM,
    E_API20_MAX,
} MI_ISP_IQ_ApiId_e;

typedef struct
{
    MI_U16 u16NumOfPoints;
    MI_S32 s32Y[INTP_LUT_NUM];
    MI_S32 s32X[INTP_LUT_NUM];
} MI_ISP_IQ_IntpLut_t;

typedef struct MI_ISP_IQ_ColorToGrayType_s
{
    MI_ISP_IQ_Bool_e bEnable;
} MI_ISP_IQ_ColorToGrayType_t;

typedef struct MI_ISP_IQ_LevelBaseParam_s
{
    MI_U32 u32Lev;
} MI_ISP_IQ_LevelBaseParam_t;

typedef struct MI_ISP_IQ_LightnessManualAttr_s
{
    MI_ISP_IQ_LevelBaseParam_t stParaAPI;
} MI_ISP_IQ_LightnessManualAttr_t;

typedef struct MI_ISP_IQ_LightnessAutoAttr_s
{
    MI_ISP_IQ_LevelBaseParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_LightnessAutoAttr_t;

typedef struct MI_ISP_IQ_LightnessType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_LightnessAutoAttr_t stAuto;
    MI_ISP_IQ_LightnessManualAttr_t stManual;
} MI_ISP_IQ_LightnessType_t;

typedef struct MI_ISP_IQ_ContrastManualAttr_s
{
    MI_ISP_IQ_LevelBaseParam_t stParaAPI;
} MI_ISP_IQ_ContrastManualAttr_t;

typedef struct MI_ISP_IQ_ContrastAutoAttr_s
{
    MI_ISP_IQ_LevelBaseParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_ContrastAutoAttr_t;

typedef struct MI_ISP_IQ_ContrastType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_ContrastAutoAttr_t stAuto;
    MI_ISP_IQ_ContrastManualAttr_t stManual;
} MI_ISP_IQ_ContrastType_t;

typedef struct MI_ISP_IQ_BrightnessManualAttr_s
{
    MI_ISP_IQ_LevelBaseParam_t stParaAPI;
} MI_ISP_IQ_BrightnessManualAttr_t;

typedef struct MI_ISP_IQ_BrightnessAutoAttr_s
{
    MI_ISP_IQ_LevelBaseParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_BrightnessAutoAttr_t;

typedef struct MI_ISP_IQ_BrightnessType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_BrightnessAutoAttr_t stAuto;
    MI_ISP_IQ_BrightnessManualAttr_t stManual;
} MI_ISP_IQ_BrightnessType_t;

typedef struct MI_ISP_IQ_RgbGammaParam_s
{
    MI_U16 u16LutR[RGBGAMMA_NUM];
    MI_U16 u16LutG[RGBGAMMA_NUM];
    MI_U16 u16LutB[RGBGAMMA_NUM];
} MI_ISP_IQ_RgbGammaParam_t;

typedef struct MI_ISP_IQ_RgbGammaManualAttr_s
{
    MI_ISP_IQ_RgbGammaParam_t stParaAPI;
} MI_ISP_IQ_RgbGammaManualAttr_t;

typedef struct MI_ISP_IQ_RgbGammaAutoAttr_s
{
    MI_ISP_IQ_RgbGammaParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_RgbGammaAutoAttr_t;

typedef struct MI_ISP_IQ_RgbGammaType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_RgbGammaAutoAttr_t stAuto;
    MI_ISP_IQ_RgbGammaManualAttr_t stManual;
} MI_ISP_IQ_RgbGammaType_t;

typedef struct MI_ISP_IQ_YuvGammaParam_s
{
    MI_U16 u16LutY[YUVGAMMA_Y_NUM];
    MI_S16 s16LutU[YUVGAMMA_U_NUM];
    MI_S16 s16LutV[YUVGAMMA_V_NUM];
} MI_ISP_IQ_YuvGammaParam_t;

typedef struct MI_ISP_IQ_YuvGammaManualAttr_s
{
    MI_ISP_IQ_YuvGammaParam_t stParaAPI;
} MI_ISP_IQ_YuvGammaManualAttr_t;

typedef struct MI_ISP_IQ_YuvGammaAutoAttr_s
{
    MI_ISP_IQ_YuvGammaParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_YuvGammaAutoAttr_t;

typedef struct MI_ISP_IQ_YuvGammaType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_YuvGammaAutoAttr_t stAuto;
    MI_ISP_IQ_YuvGammaManualAttr_t stManual;
} MI_ISP_IQ_YuvGammaType_t;

typedef struct MI_ISP_IQ_AdaptiveGammaType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_U16 u16BTGamma[ADAPTIVE_GAMMA_NUM];
    MI_U16 u16DTGamma[ADAPTIVE_GAMMA_NUM];
} MI_ISP_IQ_AdaptiveGammaType_t;

typedef struct MI_ISP_IQ_SaturationParam_s
{
    MI_U8 u8SatAllStr;
    MI_U8 u8SatByYSFTAdv[SAT_LUT_X_NUM];
    MI_U8 u8SatByYLUTAdv[SAT_LUT_Y_NUM];
    MI_U8 u8SatBySSFTAdv[SAT_LUT_X_NUM];
    MI_U8 u8SatBySLUTAdv[SAT_LUT_Y_NUM];
    MI_U8 u8SatCoring;
} MI_ISP_IQ_SaturationParam_t;

typedef struct MI_ISP_IQ_SaturationManualAttr_s
{
    MI_ISP_IQ_SaturationParam_t stParaAPI;
} MI_ISP_IQ_SaturationManualAttr_t;

typedef struct MI_ISP_IQ_SaturationAutoAttr_s
{
    MI_ISP_IQ_SaturationParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_SaturationAutoAttr_t;

typedef struct MI_ISP_IQ_SaturationType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_SaturationAutoAttr_t stAuto;
    MI_ISP_IQ_SaturationManualAttr_t stManual;
} MI_ISP_IQ_SaturationType_t;

typedef struct MI_ISP_IQ_HueManualAttr_s
{
    MI_ISP_IQ_LevelBaseParam_t stParaAPI;
} MI_ISP_IQ_HueManualAttr_t;

typedef struct MI_ISP_IQ_HuenAutoAttr_s
{
    MI_ISP_IQ_LevelBaseParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_HueAutoAttr_t;

typedef struct MI_ISP_IQ_HueType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_HueAutoAttr_t stAuto;
    MI_ISP_IQ_HueManualAttr_t stManual;
} MI_ISP_IQ_HueType_t;

typedef struct MI_ISP_IQ_DefogParam_s
{
    MI_U16 u16StrengthByY[7];
    MI_U8 u8StrengthByYSft[6];
    MI_U16 u16ATMColor[3];
} MI_ISP_IQ_DefogParam_t;

typedef struct MI_ISP_IQ_DefogManualAttr_s
{
    MI_ISP_IQ_DefogParam_t stParaAPI;
} MI_ISP_IQ_DefogManualAttr_t;

typedef struct MI_ISP_IQ_DefogAutoAttr_s
{
    MI_ISP_IQ_DefogParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_DefogAutoAttr_t;

typedef struct MI_ISP_IQ_DefogType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_DefogAutoAttr_t stAuto;
    MI_ISP_IQ_DefogManualAttr_t stManual;
} MI_ISP_IQ_DefogType_t;

typedef struct MI_ISP_IQ_DefogInfoType_s
{
    MI_U8 u8FogIndx;
} MI_ISP_IQ_DefogInfoType_t;

typedef struct MI_ISP_IQ_RgbMatrixParam_s
{
    MI_U16 u16CCTthr;
    MI_U16 u16CCM[CCM_COEFF_SUM_INFO_NUM];
    MI_U8 u8CCMSat;
} MI_ISP_IQ_RgbMatrixParam_t;

typedef struct MI_ISP_IQ_RgbMatrixManualAttr_s
{
    MI_U16 u16CCM[CCM_COEFF_SUM_INFO_NUM];
    MI_U8 u8CCMSat;
} MI_ISP_IQ_RgbMatrixManualAttr_t;

typedef struct MI_ISP_IQ_RgbMatrixAutoAttr_s
{
    MI_ISP_IQ_Bool_e bISOActEn;
    MI_ISP_IQ_RgbMatrixParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_RgbMatrixAutoAttr_t;

typedef struct MI_ISP_IQ_RgbMatrixType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_RgbMatrixAutoAttr_t stAuto;
    MI_ISP_IQ_RgbMatrixManualAttr_t stManual;
} MI_ISP_IQ_RgbMatrixType_t;

typedef struct MI_ISP_IQ_CcmInfoType_s
{
    MI_U16 u16CCM[CCM_COEFF_SUM_INFO_NUM];
    MI_U16 u16CCT;
} MI_ISP_IQ_CcmInfoType_t;

typedef struct MI_ISP_IQ_FalseColorParam_s
{
    MI_U8 u8ColorSpaceSel;
    MI_U8 u8Preserve;
    MI_U8 u8Strength;
} MI_ISP_IQ_FalseColorParam_t;

typedef struct MI_ISP_IQ_FalseColorManualAttr_s
{
    MI_ISP_IQ_FalseColorParam_t stParaAPI;
} MI_ISP_IQ_FalseColorManualAttr_t;

typedef struct MI_ISP_IQ_FalseColorAutoAttr_s
{
    MI_ISP_IQ_FalseColorParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_FalseColorAutoAttr_t;

typedef struct MI_ISP_IQ_FalseColorType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_Bool_e bDbgEn;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_FalseColorAutoAttr_t stAuto;
    MI_ISP_IQ_FalseColorManualAttr_t stManual;
} MI_ISP_IQ_FalseColorType_t;

typedef struct MI_ISP_IQ_Nr3dParam_s
{
    MI_U8 u8TfStrY;
    MI_U8 u8TfStrC;
    MI_U8 u8MdThd;
    MI_U8 u8MdSft;
    MI_U16 u16MdGain;
    MI_U16 u16MotEdgeRefineStr;
    MI_U8 u8MdThdByY[NR3D_BY_Y_NUM];
    MI_U8 u8MdGainByY[NR3D_BY_Y_NUM];
    MI_U8 u8MdThdByMot[NR3D_BY_MOT_NUM];
    MI_U8 u8MdGainByMot[NR3D_BY_MOT_NUM];
    MI_U8 u8MdThdByNbrMot[NR3D_BY_MOT_NUM];
    MI_U8 u8MdGainByNbrMot[NR3D_BY_MOT_NUM];
    MI_U8 u8MdThdByEdge[NR3D_BY_EDGE_NUM];
    MI_U8 u8MdGainByEdge[NR3D_BY_EDGE_NUM];
    MI_U16 u16M2SLut[NR3D_BY_MOT_NUM];
    MI_U8 u8S2MLumaTh;
    MI_U8 u8S2MLumaStep;
    MI_U8 u8S2MLumaStr0;
    MI_U8 u8S2MLumaStr1;
    MI_U16 u16S2MMotTh;
    MI_U8 u8S2MMotStep;
    MI_U8 u8S2MMotStr0;
    MI_U8 u8S2MMotStr1;
    MI_U8 u8StillAreaEnhance;
    MI_U8 u8M2SHistDelayByDiff[NR3D_BY_MOT_NUM];
    MI_U8 u8TfLut[15];
    MI_U8 u8MotShpBlendLut[NR3D_BY_MOT_NUM];
    MI_U8 u8MdSensitivity;
    MI_U8 u8PreFilterTh;
    MI_U8 u8WinBlendTh;
    MI_U8 u8WinBlendGain;
} MI_ISP_IQ_Nr3dParam_t;

typedef struct MI_ISP_IQ_Nr3dManualAttr_s
{
    MI_ISP_IQ_Nr3dParam_t stParaAPI;
} MI_ISP_IQ_Nr3dManualAttr_t;

typedef struct MI_ISP_IQ_Nr3dAutoAttr_s
{
    MI_ISP_IQ_Nr3dParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_Nr3dAutoAttr_t;

typedef struct MI_ISP_IQ_Nr3dType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_Bool_e bDbgEn;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_Nr3dAutoAttr_t stAuto;
    MI_ISP_IQ_Nr3dManualAttr_t stManual;
} MI_ISP_IQ_Nr3dType_t;

typedef struct MI_ISP_IQ_Nr3dExParam_s
{
} MI_ISP_IQ_Nr3dExParam_t;

typedef struct MI_ISP_IQ_Nr3dExManualAttr_s
{
} MI_ISP_IQ_Nr3dExManualAttr_t;

typedef struct MI_ISP_IQ_Nr3dExType_s
{
} MI_ISP_IQ_Nr3dExType_t;

typedef struct MI_ISP_IQ_Nr3dP1Type_s
{
} MI_ISP_IQ_Nr3dP1Type_t;

typedef struct MI_ISP_IQ_NrDespikeParam_s
{
    MI_U8 u8BlendRatio;
    MI_U16 u16EdgeThByY[NRDESPIKE_BY_Y_NUM];
    MI_U16 u16EdgeGain;
    MI_U8 u8StrengthByEdge[NRDESPIKE_BY_EDGE_NUM];
    MI_U8 u8NrSlope;
    MI_U8 u8NrLowerBound;
    MI_U16 u16NrThByY[NRDESPIKE_BY_Y_NUM];
    MI_U8 u8StrengthByY[NRDESPIKE_STR_BY_Y_NUM];
} MI_ISP_IQ_NrDespikeParam_t;

typedef struct MI_ISP_IQ_NrDespikeManualAttr_s
{
    MI_ISP_IQ_NrDespikeParam_t stParaAPI;
} MI_ISP_IQ_NrDespikeManualAttr_t;

typedef struct MI_ISP_IQ_NrDespikeAutoAttr_s
{
    MI_ISP_IQ_NrDespikeParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_NrDespikeAutoAttr_t;

typedef struct MI_ISP_IQ_NrDespikeType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_U8 u8DbgMode;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_NrDespikeAutoAttr_t stAuto;
    MI_ISP_IQ_NrDespikeManualAttr_t stManual;
} MI_ISP_IQ_NrDespikeType_t;

typedef struct MI_ISP_IQ_NrLumaAdvParam_s
{
    MI_U8 u8HotPixCnt;
    MI_U8 u8DarkPixCnt;
    MI_U8 u8HotPix[NRLUMA_ADV_PIX_NUM];
    MI_U8 u8DarkPix[NRLUMA_ADV_PIX_NUM];
    MI_U16 u16EdgeThByLuma[NRLUMA_ADV_BY_LUMA_NUM];
    MI_U8 u8LumaSft[NRLUMA_ADV_LUMASFT_NUM];
    MI_U8 u8EdgeThByMot[NRLUMA_ADV_BY_MOT_NUM];
    MI_U8 u8EdgeThByMot1[NRLUMA_ADV_BY_MOT_NUM];
    MI_U8 u8EdgeThByRadius_Sft[NRLUMA_ADV_RADIUSSFT_NUM];
    MI_U8 u8EdgeThByRadius[NRLUMA_ADV_RADIUS_NUM];
    MI_U16 u16SF1_Str;
    MI_U8 u8SF1_KerStr;
    MI_U8 u8SF1_KerStrFine;
    MI_U8 u8SF1_KerWei[NRLUMA_ADV_BY_MOT_NUM];
    MI_U8 u8SF1_flat_str[NRLUMA_ADV_STR_INDEX];
    MI_U8 u8SF1_Flat_slp;
    MI_U8 u8SF1_Flat_th;
    MI_U8 u8SF1_StrByMot[NRLUMA_ADV_BY_MOT_NUM];
    MI_U8 u8SF1_StrByLuma[NRLUMA_ADV_BY_LUMA_NUM];
    MI_U16 u16SF2_Str;
    MI_U8 u8SF2_KerStr;
    MI_U8 u8SF2_KerStrFine;
    MI_U8 u8SF2_KerWei[NRLUMA_ADV_KERWEI_NUM];
    MI_U8 u8SF2_flat_str[NRLUMA_ADV_STR_INDEX];
    MI_U8 u8SF2_Flat_slp;
    MI_U8 u8SF2_Flat_th;
    MI_U8 u8SF2_Grad_str[NRLUMA_ADV_STR_INDEX];
    MI_U8 u8SF2_Grad_slp;
    MI_U8 u8SF2_Grad_th;
    MI_U8 u8SF2_StrByMot[NRLUMA_ADV_BY_MOT_NUM];
    MI_U8 u8SF2_StrByLuma[NRLUMA_ADV_BY_LUMA_NUM];
    MI_U8 u8SF3_Dir_slp;
    MI_U8 u8SF3_Dir_th;
    MI_U8 u8SF3_StrByDir[NRLUMA_ADV_LEVEL_NUM];
    MI_U8 u8SF3_Dir_Sns;
    MI_U8 u8SF3_StrByDir_Sft;
    MI_U8 u8SF4_Dir_slp;
    MI_U8 u8SF4_Dir_th;
    MI_U8 u8SF4_StrByDir[NRLUMA_ADV_LEVEL_NUM];
    MI_U8 u8SF5_KerStr;
    MI_U8 u8SF5_KerWei[NRLUMA_ADV_KERWEI_NUM];
    MI_U16 u16SF5_Str;
    MI_U8 u8SF5_StrByMot[NRLUMA_ADV_BY_MOT_NUM];
    MI_U8 u8SF5_StrByLuma[NRLUMA_ADV_BY_LUMA_NUM];
    MI_U8 u8SF6_Dir_slp;
    MI_U8 u8SF6_Dir_th;
    MI_U8 u8SF6_StrByDir[NRLUMA_ADV_LEVEL_NUM];
    MI_ISP_IQ_Bool_e bDestripeEn;
    MI_U8 u8StrByHue[NRLUMA_ADV_BY_HUE_NUM];
    MI_U8 u8StrByHue_SatTh[NRLUMA_ADV_LEVEL_NUM];
    MI_U8 u8StrengthByMot[NRLUMA_ADV_BY_MOT_NUM];
    MI_U8 u8StrengthByLuma[NRLUMA_ADV_BY_LUMA_NUM];
    MI_U8 u8StrengthByText[NRLUMA_ADV_BY_TEXT_NUM];
    MI_U8 u8StrengthByText_Th;
    MI_U8 u8StrengthByText_Slp;
    MI_U16 u16Strength[NRLUMA_ADV_LEVEL_NUM];
    MI_U8 u8CombinationRatio;
} MI_ISP_IQ_NrLumaAdvParam_t;

typedef struct MI_ISP_IQ_NrLumaAdvManualAttr_s
{
    MI_ISP_IQ_NrLumaAdvParam_t stParaAPI;
} MI_ISP_IQ_NrLumaAdvManualAttr_t;

typedef struct MI_ISP_IQ_NrLumaAdvAutoAttr_s
{
    MI_ISP_IQ_NrLumaAdvParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_NrLumaAdvAutoAttr_t;

typedef struct MI_ISP_IQ_NrLumaAdvType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_U8 u8DbgMode;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_NrLumaAdvAutoAttr_t stAuto;
    MI_ISP_IQ_NrLumaAdvManualAttr_t stManual;
} MI_ISP_IQ_NrLumaAdvType_t;

typedef struct MI_ISP_IQ_NrChromaParam_s
{
    MI_U8 u8MatchRatio;
    MI_U16 u16UvTh;
    MI_U16 u16StrengthByCEdge[NRCHROMA_BY_CEDGE_NUM];
} MI_ISP_IQ_NrChromaParam_t;

typedef struct MI_ISP_IQ_NrChromaManualAttr_s
{
    MI_ISP_IQ_NrChromaParam_t stParaAPI;
} MI_ISP_IQ_NrChromaManualAttr_t;

typedef struct MI_ISP_IQ_NrChromaAutoAttr_s
{
    MI_ISP_IQ_NrChromaParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_NrChromaAutoAttr_t;

typedef struct MI_ISP_IQ_NrChromaType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_NrChromaAutoAttr_t stAuto;
    MI_ISP_IQ_NrChromaManualAttr_t stManual;
} MI_ISP_IQ_NrChromaType_t;

typedef struct MI_ISP_IQ_NrChromaAdvParam_s
{
    MI_U8 u8StrengthByY[NRCHROMA_ADV_BY_Y_NUM];
    MI_U8 u8StrengthByYEdge[NRCHROMA_ADV_BY_YEDGE_NUM];
    MI_U8 u8StrengthByCEdge[NRCHROMA_ADV_BY_CEDGE_NUM];
    MI_U8 u8MaxStrength;
    MI_U8 u8StrengthByMot[NRLUMA_ADV_BY_MOT_NUM];
    MI_U8 u8MotionClip;
    MI_U8 u8MotionColorReduce;
    MI_U8 u8MotionColorRecover;
    MI_U8 u8PreStrength;
} MI_ISP_IQ_NrChromaAdvParam_t;

typedef struct MI_ISP_IQ_NrChromaAdvManualAttr_s
{
    MI_ISP_IQ_NrChromaAdvParam_t stParaAPI;
} MI_ISP_IQ_NrChromaAdvManualAttr_t;

typedef struct MI_ISP_IQ_NrChromaAdvAutoAttr_s
{
    MI_ISP_IQ_NrChromaAdvParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_NrChromaAdvAutoAttr_t;

typedef struct MI_ISP_IQ_NrChromaAdvType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_NrChromaAdvAutoAttr_t stAuto;
    MI_ISP_IQ_NrChromaAdvManualAttr_t stManual;
} MI_ISP_IQ_NrChromaAdvType_t;

typedef struct MI_ISP_IQ_NrChromaPreParam_s
{
    MI_U16 u16Strength;
    MI_U8 u8MotionEnhance[NRCHROMA_PRE_YC_NUM];
    MI_U16 u16MaskGenTh;
    MI_U16 u16MeanFilterTh[NRCHROMA_PRE_YC_NUM];
    MI_U16 u16MedianFilterTh[NRCHROMA_PRE_YC_NUM];
    MI_U16 u16BlendTh;
    MI_U8 u8BlendGap;
} MI_ISP_IQ_NrChromaPreParam_t;

typedef struct MI_ISP_IQ_NrChromaPreManualAttr_s
{
    MI_ISP_IQ_NrChromaPreParam_t stParaAPI;
} MI_ISP_IQ_NrChromaPreManualAttr_t;

typedef struct MI_ISP_IQ_NrChromaPreAutoAttr_s
{
    MI_ISP_IQ_NrChromaPreParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_NrChromaPreAutoAttr_t;

typedef struct MI_ISP_IQ_NrChromaPreType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_Bool_e bDbgEn;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_NrChromaPreAutoAttr_t stAuto;
    MI_ISP_IQ_NrChromaPreManualAttr_t stManual;
} MI_ISP_IQ_NrChromaPreType_t;

typedef struct MI_ISP_IQ_SharpnessParam_s
{
    MI_U8 u8SharpnessUD[SHARPNESS_FREQ_NUM];
    MI_U8 u8SharpnessD[SHARPNESS_FREQ_NUM];
    MI_U8 u8StateByGain[SHARPNESS_DA_STATE_NUM];
    MI_U8 u8StateByOffset[SHARPNESS_DA_STATE_NUM];
    MI_U8 u8StdvByY[SHARPNESS_BY_Y_NUM];
    MI_U8 u8StdvByMot[SHARPNESS_BY_MOT_NUM];
    MI_U16 u16UDWeiByState[SHARPNESS_FREQ_WEI_NUM];
    MI_U16 u16DWeiByState[SHARPNESS_FREQ_WEI_NUM];
    MI_U16 u16UDWeiByMot[SHARPNESS_BY_MOT_NUM];
    MI_U16 u16DWeiByMot[SHARPNESS_BY_MOT_NUM];
    MI_U8 u8UDGainByStd[SHARPNESS_LUT_Y_NUM];
    MI_U8 u8DGainByStd[SHARPNESS_LUT_Y_NUM];
    MI_U16 u16UDEdgeKillLutUp[SHARPNESS_LUT_Y_NUM];
    MI_U16 u16UDEdgeKillLutDown[SHARPNESS_LUT_Y_NUM];
    MI_U16 u16DEdgeKillLutUp[SHARPNESS_LUT_Y_NUM];
    MI_U16 u16DEdgeKillLutDown[SHARPNESS_LUT_Y_NUM];
    MI_U16 u16DRatioByState[SHARPNESS_BY_STATE_NUM];
    MI_U16 u16EdgeGain;
    MI_U8 u8GainByStd[SHARPNESS_LUT_Y_NUM];
    MI_U8 u8GainByStdSft[SHARPNESS_LUT_X_NUM];
    MI_U8 u8CorByY[SHARPNESS_BY_Y_NUM];
    MI_U8 u8SclByY[SHARPNESS_BY_Y_NUM];
    MI_U8 u8GainByMot[SHARPNESS_BY_MOT_NUM];
    MI_U8 u8MotGainByY[SHARPNESS_BY_Y_NUM];
    MI_U8 u8DerRmNRCnt[SHARPNESS_DER_Y_NUM];
    MI_U8 u8DerOverShootGain[SHARPNESS_LUT_Y_NUM];
    MI_U8 u8DerUnderShootGain[SHARPNESS_LUT_Y_NUM];
    MI_U8 u8DerGainByMot[SHARPNESS_BY_MOT_NUM];
    MI_U16 u16DerOverShootLimitByY[SHARPNESS_BY_Y_NUM];
    MI_U16 u16DerUnderShootLimitByY[SHARPNESS_BY_Y_NUM];
    MI_U8 u8DerBlendRatio;
    MI_U8 u8StrengthByHue[SHARPNESS_BY_HUE_NUM];
    MI_U8 u8StrengthBySat[SHARPNESS_BY_SAT_NUM];
    MI_U8 u8BranchStrength;
    MI_U8 u8BranchGainByStd[SHARPNESS_LUT_Y_NUM];
} MI_ISP_IQ_SharpnessParam_t;

typedef struct MI_ISP_IQ_SharpnessManualAttr_s
{
    MI_ISP_IQ_SharpnessParam_t stParaAPI;
} MI_ISP_IQ_SharpnessManualAttr_t;

typedef struct MI_ISP_IQ_SharpnessAutoAttr_s
{
    MI_ISP_IQ_SharpnessParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_SharpnessAutoAttr_t;

typedef struct MI_ISP_IQ_SharpnessType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_Bool_e bDbgEn;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_SharpnessAutoAttr_t stAuto;
    MI_ISP_IQ_SharpnessManualAttr_t stManual;
} MI_ISP_IQ_SharpnessType_t;

typedef struct MI_ISP_IQ_SharpnessExParam_s
{
    MI_U8 u8Sharpness[SHARPNESSEX_FREQ_NUM];
    MI_U8 u8StateByGain;
    MI_U8 u8StateByOffset;
    MI_U8 u8StdvByY[SHARPNESS_BY_Y_NUM];
    MI_U8 u8StdvByMot[SHARPNESS_BY_MOT_NUM];
    MI_U16 u16WeiByState[SHARPNESSEX_FREQ_WEI_NUM];
    MI_U16 u16WeiByMot[SHARPNESSEX_BY_MOT_NUM];
    MI_U16 u16EdgeGain;
    MI_U8 u8GainByStd[SHARPNESS_LUT_Y_NUM];
    MI_U8 u8GainByStdSft[SHARPNESS_LUT_X_NUM];
    MI_U8 u8CorByY[SHARPNESS_BY_Y_NUM];
    MI_U8 u8SclByY[SHARPNESS_BY_Y_NUM];
    MI_U8 u8GainByMot[SHARPNESS_BY_MOT_NUM];
    MI_U8 u8DerOverShootGain[SHARPNESS_LUT_Y_NUM];
    MI_U8 u8DerUnderShootGain[SHARPNESS_LUT_Y_NUM];
    MI_U8 u8DerGainByMot[SHARPNESS_BY_MOT_NUM];
    MI_U16 u16DerOverShootLimitByY[SHARPNESS_BY_Y_NUM];
    MI_U16 u16DerUnderShootLimitByY[SHARPNESS_BY_Y_NUM];
    MI_U8 u8DerBlendRatio;
    MI_U16 u16EdgeKillLutUp[SHARPNESSEX_LUT_Y_NUM];
    MI_U16 u16EdgeKillLutDown[SHARPNESSEX_LUT_Y_NUM];
    MI_U8 u8EdgeKillLutSft[SHARPNESSEX_LUT_X_NUM];
    MI_U8 u8StrengthByHue[SHARPNESS_BY_HUE_NUM];
    MI_U8 u8StrengthBySat[SHARPNESS_BY_SAT_NUM];
} MI_ISP_IQ_SharpnessExParam_t;

typedef struct MI_ISP_IQ_SharpnessExManualAttr_s
{
    MI_ISP_IQ_SharpnessExParam_t stParaAPI;
} MI_ISP_IQ_SharpnessExManualAttr_t;

typedef struct MI_ISP_IQ_SharpnessExAutoAttr_s
{
    MI_ISP_IQ_SharpnessExParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_SharpnessExAutoAttr_t;

typedef struct MI_ISP_IQ_SharpnessExType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_Bool_e bDbgEn;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_SharpnessExAutoAttr_t stAuto;
    MI_ISP_IQ_SharpnessExManualAttr_t stManual;
} MI_ISP_IQ_SharpnessExType_t;

typedef struct MI_ISP_IQ_DarkShadingParam_s
{
    MI_U16 u16Radius;
    MI_U8 u8SmoothBoundary;
} MI_ISP_IQ_DarkShadingParam_t;

typedef struct MI_ISP_IQ_DarkShadingManualAttr_s
{
    MI_ISP_IQ_DarkShadingParam_t stParaAPI;
} MI_ISP_IQ_DarkShadingManualAttr_t;

typedef struct MI_ISP_IQ_DarkShadingType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_DarkShadingManualAttr_t stManual;
} MI_ISP_IQ_DarkShadingType_t;

typedef struct MI_ISP_IQ_CrosstalkParam_s
{
    MI_U8 u8Strength;
    MI_U8 u8StrengthByY[NRDESPIKE_STR_BY_Y_NUM];
    MI_U8 u8Threshold;
    MI_U16 u16Offset;
    MI_U8 u8VarThreshold;
    MI_U8 u8VarStrength;
    MI_U16 u16VarOffset;
    MI_U8 u8SmoBase;
    MI_U8 u8SmoStrength[CROSSTALK_BY_STD_NUM];
} MI_ISP_IQ_CrosstalkParam_t;

typedef struct MI_ISP_IQ_CrosstalkManualAttr_s
{
    MI_ISP_IQ_CrosstalkParam_t stParaAPI;
} MI_ISP_IQ_CrosstalkManualAttr_t;

typedef struct MI_ISP_IQ_CrosstalkAutoAttr_s
{
    MI_ISP_IQ_CrosstalkParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_CrosstalkAutoAttr_t;

typedef struct MI_ISP_IQ_CrosstalkType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_CrosstalkAutoAttr_t stAuto;
    MI_ISP_IQ_CrosstalkManualAttr_t stManual;
} MI_ISP_IQ_CrosstalkType_t;

typedef struct MI_ISP_IQ_DobcParam_s
{
    MI_U16 u16ValR;
    MI_U16 u16ValGr;
    MI_U16 u16ValGb;
    MI_U16 u16ValB;
    MI_ISP_IQ_Bool_e bValByYEn;
    MI_U16 u16ValByYR[8];
    MI_U16 u16ValByYG[8];
    MI_U16 u16ValByYB[8];
    MI_U8 u8ValByYRSft[7];
    MI_U8 u8ValByYGSft[7];
    MI_U8 u8ValByYBSft[7];
} MI_ISP_IQ_DobcParam_t;

typedef struct MI_ISP_IQ_DobcManualAttr_s
{
    MI_ISP_IQ_DobcParam_t stParaAPI;
} MI_ISP_IQ_DobcManualAttr_t;

typedef struct MI_ISP_IQ_DobcAutoAttr_s
{
    MI_ISP_IQ_DobcParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_DobcAutoAttr_t;

typedef struct MI_ISP_IQ_DobcType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_DobcAutoAttr_t stAuto;
    MI_ISP_IQ_DobcManualAttr_t stManual;
} MI_ISP_IQ_DobcType_t;

typedef struct MI_ISP_IQ_ObcParam_s
{
    MI_U16 u16ValR;
    MI_U16 u16ValGr;
    MI_U16 u16ValGb;
    MI_U16 u16ValB;
} MI_ISP_IQ_ObcParam_t;

typedef struct MI_ISP_IQ_ObcManualAttr_s
{
    MI_ISP_IQ_ObcParam_t stParaAPI;
} MI_ISP_IQ_ObcManualAttr_t;

typedef struct MI_ISP_IQ_ObcAutoAttr_s
{
    MI_ISP_IQ_ObcParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_ObcAutoAttr_t;

typedef struct MI_ISP_IQ_ObcType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_ObcAutoAttr_t stAuto;
    MI_ISP_IQ_ObcManualAttr_t stManual;
} MI_ISP_IQ_ObcType_t;

typedef struct MI_ISP_IQ_WdrParam_s
{
    MI_U8 u8GlobalDarkToneEnhance;
    MI_U16 u16WDRStrByY[WDR_BY_Y_NUM];
    MI_U8 u8WDRStrByYSft[WDR_BY_Y_SFT_NUM];
    MI_U16 u16WDRStrByYOft;
    MI_U8 u8Strength;
    MI_U8 u8DarkLimit;
    MI_U8 u8DarkLimitSft;
    MI_U8 u8BrightLimit;
    MI_U8 u8BrightLimitSft;
    MI_U8 u8DeSatSrcSel;
    MI_U8 u8DeSatYMode;
    MI_ISP_IQ_Bool_e bDeSatCrEn;
    MI_U8 u8DeSatCbLut[WDR_BY_Y_NUM];
    MI_U8 u8DeSatCrLut[WDR_BY_Y_NUM];
    MI_U8 u8DeSatSft[WDR_BY_Y_SFT_NUM];
    MI_U16 u16DeSatOft;
    MI_U8 u8DeSatBlendV;
} MI_ISP_IQ_WdrParam_t;

typedef struct MI_ISP_IQ_WdrManualAttr_s
{
    MI_ISP_IQ_WdrParam_t stParaAPI;
} MI_ISP_IQ_WdrManualAttr_t;

typedef struct MI_ISP_IQ_WdrAutoAttr_s
{
    MI_ISP_IQ_WdrParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_WdrAutoAttr_t;

typedef struct MI_ISP_IQ_WdrType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_WdrAutoAttr_t stAuto;
    MI_ISP_IQ_WdrManualAttr_t stManual;
} MI_ISP_IQ_WdrType_t;

typedef struct MI_ISP_IQ_WdrLtmParam_s
{
    MI_U8 u8LocalStr;
    MI_U8 u8LevelStr;
    MI_U8 u8LocalDetailEnhance;
    MI_U8 u8CoarseFltCoef;
    MI_U8 u8CoarseToneMapStr;
    MI_U8 u8FineFltCoef;
    MI_U8 u8FineToneMapStr;
} MI_ISP_IQ_WdrLtmParam_t;

typedef struct MI_ISP_IQ_WdrLtmManualAttr_s
{
    MI_ISP_IQ_WdrLtmParam_t stParaAPI;
} MI_ISP_IQ_WdrLtmManualAttr_t;

typedef struct MI_ISP_IQ_WdrLtmAutoAttr_s
{
    MI_ISP_IQ_WdrLtmParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_WdrLtmAutoAttr_t;

typedef struct MI_ISP_IQ_WdrLtmType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_Bool_e bDbgEn;
    MI_ISP_IQ_OpType_e enOpType;
    MI_U8 u8CoarseBoxNum;
    MI_U8 u8MediumBoxNum;
    MI_U8 u8FineBoxNum;
    MI_ISP_IQ_WdrLtmAutoAttr_t stAuto;
    MI_ISP_IQ_WdrLtmManualAttr_t stManual;
} MI_ISP_IQ_WdrLtmType_t;

typedef struct MI_ISP_IQ_WdrNrParam_s
{
    MI_U8 u8Strength;
    MI_U8 u8NrStrMot[WDR_BY_MOT_NUM];
    MI_U8 u8NrSlp;
    MI_U8 u8NoiseLevelLut_X[WDR_NOISE_LEVEL_NUM];
    MI_U16 u16NoiseLevelLut_Y[WDR_NOISE_LEVEL_NUM];
    MI_U8 u8NoiseLevelMot[WDR_BY_MOT_NUM];
} MI_ISP_IQ_WdrNrParam_t;

typedef struct MI_ISP_IQ_WdrNrManualAttr_s
{
    MI_ISP_IQ_WdrNrParam_t stParaAPI;
} MI_ISP_IQ_WdrNrManualAttr_t;

typedef struct MI_ISP_IQ_WdrNrAutoAttr_s
{
    MI_ISP_IQ_WdrNrParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_WdrNrAutoAttr_t;

typedef struct MI_ISP_IQ_WdrNrType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_WdrNrAutoAttr_t stAuto;
    MI_ISP_IQ_WdrNrManualAttr_t stManual;
} MI_ISP_IQ_WdrNrType_t;

typedef enum
{
    E_WDR_CURVE_FULL_GLOBAL_TONE,
    E_WDR_CURVE_FULL_CURVE1,
    E_WDR_CURVE_FULL_CURVE2,
    E_WDR_CURVE_FULL_MAX,
} MI_ISP_IQ_WdrCurveFull_e;

typedef struct MI_ISP_IQ_WdrCurveFullParam_s
{
    MI_U8 u8GlobalToneSft[WDR_CURVE_FULL_LUT_X_NUM];
    MI_U16 u16GlobalToneLut[WDR_CURVE_FULL_LUT_Y_NUM];
    MI_U16 u16Curve1[WDR_CURVE_FULL_CURVE_NUM];
    MI_U16 u16Curve2[WDR_CURVE_FULL_CURVE_NUM];
} MI_ISP_IQ_WdrCurveFullParam_t;

typedef struct MI_ISP_IQ_WdrCurveFullManualAttr_s
{
    MI_ISP_IQ_WdrCurveFullParam_t stParaAPI;
} MI_ISP_IQ_WdrCurveFullManualAttr_t;

typedef struct MI_ISP_IQ_WdrCurveFullAutoAttr_s
{
    MI_ISP_IQ_WdrCurveFullParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_WdrCurveFullAutoAttr_t;

typedef struct MI_ISP_IQ_WdrCurveFullType_s
{
    MI_ISP_IQ_Bool_e bEnable[3];
    MI_ISP_IQ_OpType_e enOpType[3];
    MI_ISP_IQ_WdrCurveFullAutoAttr_t stAuto;
    MI_ISP_IQ_WdrCurveFullManualAttr_t stManual;
} MI_ISP_IQ_WdrCurveFullType_t;

typedef struct MI_ISP_IQ_WdrCurveAdvType_s
{
    MI_ISP_IQ_Bool_e bEnable;
} MI_ISP_IQ_WdrCurveAdvType_t;

typedef struct MI_ISP_IQ_AiWdrFineParam_s
{
    MI_U16 u16AiBlendRatio;
} MI_ISP_IQ_AiWdrFineParam_t;

typedef struct MI_ISP_IQ_AiWdrFineManualAttr_s
{
    MI_ISP_IQ_AiWdrFineParam_t stParaAPI;
} MI_ISP_IQ_AiWdrFineManualAttr_t;

typedef struct MI_ISP_IQ_AiWdrFineAutoAttr_s
{
    MI_ISP_IQ_AiWdrFineParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_AiWdrFineAutoAttr_t;

typedef struct MI_ISP_IQ_AiWdrFineType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_U8 u8Strength;
    MI_U8 u8LargeScopeStr;
    MI_U8 u8SmallScopeStr;
    MI_ISP_IQ_Bool_e bSmoothEnable;
    MI_ISP_IQ_AiWdrFineAutoAttr_t stAuto;
    MI_ISP_IQ_AiWdrFineManualAttr_t stManual;
} MI_ISP_IQ_AiWdrFineType_t;

typedef struct MI_ISP_IQ_AiWdrCoarseParam_s
{
} MI_ISP_IQ_AiWdrCoarseParam_t;

typedef struct MI_ISP_IQ_AiWdrCoarseManualAttr_s
{
    MI_ISP_IQ_AiWdrCoarseParam_t stParaAPI;
} MI_ISP_IQ_AiWdrCoarseManualAttr_t;

typedef struct MI_ISP_IQ_AiWdrCoarseAutoAttr_s
{
    MI_ISP_IQ_AiWdrCoarseParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_AiWdrCoarseAutoAttr_t;

typedef struct MI_ISP_IQ_AiWdrCoarseType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_AiWdrCoarseAutoAttr_t stAuto;
    MI_ISP_IQ_AiWdrCoarseManualAttr_t stManual;
} MI_ISP_IQ_AiWdrCoarseType_t;

typedef struct MI_ISP_IQ_WDRCurveAlignHDRtoLDR_TYPE_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_U32 u32HDRRatio;
    MI_U8 u8CompleteFlag;
    MI_U16 u16WDRCurve2[WDR_CONVERT_WDR_CURVE_2_NUM];
    MI_U8 u8WDRCurveSft[WDR_CONVERT_WDR_CURVE_F_SFT_NUM];
    MI_U8 u8Reserve;
    MI_ISP_IQ_IntpLut_t strWDRCompStrLut;
    MI_ISP_IQ_IntpLut_t strWDRImproveDRStrLut;
    MI_U32 u32WDRCurve[WDR_CONVERT_WDR_CURVE_F_NUM];
} MI_ISP_IQ_WDRCurveAlignHDRtoLDR_TYPE_t;

typedef struct MI_ISP_IQ_WDRCurveAlignLDRtoHDR_TYPE_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_U32 u32HDRRatio;
    MI_U8 u8ImproveStr;
    MI_U8 u8CompleteFlag;
    MI_U16 u16WDRCurve2[WDR_CONVERT_WDR_CURVE_2_NUM];
    MI_U16 u16HDRAvgYx10;
    MI_U16 u16LDRAvgYx10;
    MI_U8 u8WDRCurveSft[WDR_CONVERT_WDR_CURVE_F_SFT_NUM];
    MI_U8 u8Reserve;
    MI_U32 u32HDRWDRCurve[WDR_CONVERT_WDR_CURVE_F_NUM];
    MI_U32 u32LDRWDRCurve[WDR_CONVERT_WDR_CURVE_F_NUM];
} MI_ISP_IQ_WDRCurveAlignLDRtoHDR_TYPE_t;

typedef struct MI_ISP_IQ_WdrCurveParam_s
{
    MI_S32 s32GlobalTone[WDR_CURVE_SETPARAM_GLOBAL_TONE];
    MI_S32 s32Curve1[WDR_CURVE_SETPARAM_CURVE1];
    MI_S32 s32Curve2[WDR_CURVE_SETPARAM_CURVE2];
} MI_ISP_IQ_WdrCurveParam_t;

typedef struct MI_ISP_IQ_WdrCurveParamManualAttr_s
{
    MI_ISP_IQ_WdrCurveParam_t stParaAPI;
} MI_ISP_IQ_WdrCurveParamManualAttr_t;

typedef struct MI_ISP_IQ_WdrCurveParamAutoAttr_s
{
    MI_ISP_IQ_WdrCurveParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_WdrCurveParamAutoAttr_t;

typedef struct MI_ISP_IQ_WDRCurveParam_TYPE_s
{
    MI_ISP_IQ_WdrCurveParamAutoAttr_t stAuto;
    MI_ISP_IQ_WdrCurveParamManualAttr_t stManual;
} MI_ISP_IQ_WDRCurveParam_TYPE_t;

typedef struct STITCH_LPF_PARAM_s
{
    MI_U16 u16Coeff[STITCH_COEFF_NUM];
    MI_U8 u8EnCycleStitch;
} STITCH_LPF_PARAM_t;

typedef struct MI_ISP_IQ_STITCH_LPF_TYPE_s
{
    MI_ISP_IQ_Bool_e bEnable;
    STITCH_LPF_PARAM_t stParam;
} MI_ISP_IQ_STITCH_LPF_TYPE_t;

typedef struct MI_ISP_IQ_AwbAlign_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_U16 u16Rgain;
    MI_U16 u16Grgain;
    MI_U16 u16Gbgain;
    MI_U16 u16Bgain;
    MI_U32 u32YCompensate;
} MI_ISP_IQ_AwbAlign_t;

typedef struct MI_ISP_IQ_DynamicDpParam_s
{
    MI_ISP_IQ_Bool_e bHotPixEn;
    MI_U16 u16HotPixCompSlpoe;
    MI_ISP_IQ_Bool_e bDarkPixEn;
    MI_U16 u16DarkPixCompSlpoe;
    MI_U8 u8DpcThSft[DYNAMIC_DP_TH_SFT_NUM];
    MI_U16 u16DpcThLut[DYNAMIC_DP_TH_LUT_NUM];
    MI_ISP_IQ_Bool_e bBlendEn;
    MI_U16 u16DiffLut[DYNAMIC_DP_LUT_NUM];
    MI_U16 u16YLut[DYNAMIC_DP_LUT_NUM];
} MI_ISP_IQ_DynamicDpParam_t;

typedef struct MI_ISP_IQ_DynamicDpManualAttr_s
{
    MI_ISP_IQ_DynamicDpParam_t stParaAPI;
} MI_ISP_IQ_DynamicDpManualAttr_t;

typedef struct MI_ISP_IQ_DynamicDpAutoAttr_s
{
    MI_ISP_IQ_DynamicDpParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_DynamicDpAutoAttr_t;

typedef struct MI_ISP_IQ_DynamicDpType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_DynamicDpAutoAttr_t stAuto;
    MI_ISP_IQ_DynamicDpManualAttr_t stManual;
} MI_ISP_IQ_DynamicDpType_t;

typedef struct MI_ISP_IQ_DynamicDpClusterAttr_s
{
    MI_ISP_IQ_Bool_e bSortEn;
    MI_ISP_IQ_Bool_e bSortRGGBEn[DYNAMIC_DP_CLUSTER_CH_NUM];
    MI_U16 u16SortLumTblL[DYNAMIC_DP_CLUSTER_TBL_NUM];
    MI_U16 u16SortLumTblD[DYNAMIC_DP_CLUSTER_TBL_NUM];
} MI_ISP_IQ_DynamicDpClusterAttr_t;

typedef struct MI_ISP_IQ_DynamicDpClusterManualAttr_s
{
    MI_ISP_IQ_DynamicDpClusterAttr_t stParaAPI;
} MI_ISP_IQ_DynamicDpClusterManualAttr_t;

typedef struct MI_ISP_IQ_DynamicDpClusterAutoAttr_s
{
    MI_ISP_IQ_DynamicDpClusterAttr_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_DynamicDpClusterAutoAttr_t;

typedef struct MI_ISP_IQ_DynamicDpClusterType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_DynamicDpClusterAutoAttr_t stAuto;
    MI_ISP_IQ_DynamicDpClusterManualAttr_t stManual;
} MI_ISP_IQ_DynamicDpClusterType_t;

typedef struct MI_ISP_IQ_HsvParam_s
{
    MI_S8 s8HueByHueLut[HSV_HUE_NUM];
    MI_S8 s8HueByHueLutByIso[HSV_HUE_NUM];
    MI_U8 u8SatByHueLut[HSV_HUE_NUM];
    MI_U8 u8SatBySatLut[HSV_SAT_NUM];
    MI_U8 u8SatBySVLut[HSV_SAT_NUM];
    MI_U8 u8SatByHueLutByIso[HSV_HUE_NUM];
    MI_U8 u8SatBySatLutByIso[HSV_SAT_NUM];
    MI_U8 u8SatBySVLutByIso[HSV_SAT_NUM];
    MI_U16 u16YHighbyHueLut[HSV_HUE_NUM];
    MI_U16 u16YMedbyHueLut[HSV_HUE_NUM];
    MI_U16 u16YLowbyHueLut[HSV_HUE_NUM];
    MI_U16 u16YHighbyHueLutByIso[HSV_HUE_NUM];
    MI_U16 u16YMedbyHueLutByIso[HSV_HUE_NUM];
    MI_U16 u16YLowbyHueLutByIso[HSV_HUE_NUM];
    MI_U16 u16YThbyHue[HSV_Y_TH];
    MI_U8 u8GrayProtectEn_Hue;
    MI_U8 u8GrayProtectEn_Sat;
    MI_U8 u8GrayProtectEn_Y;
    MI_U16 u16GrayProtectTh[HSV_PROTECT_TH];
    MI_U8 u8YProtectEn_Hue;
    MI_U8 u8YProtectEn_Sat;
    MI_U8 u8YProtectEn_Y;
    MI_U16 u16YProtectTh[HSV_PROTECT_TH];
} MI_ISP_IQ_HsvParam_t;

typedef struct MI_ISP_IQ_HsvManualAttr_s
{
    MI_ISP_IQ_HsvParam_t stParaAPI;
} MI_ISP_IQ_HsvManualAttr_t;

typedef struct MI_ISP_IQ_HsvAutoAttr_s
{
    MI_ISP_IQ_HsvParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_HsvAutoAttr_t;

typedef struct MI_ISP_IQ_HsvType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_U8 u8DebugMode;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_HsvAutoAttr_t stAuto;
    MI_ISP_IQ_HsvManualAttr_t stManual;
} MI_ISP_IQ_HsvType_t;

typedef struct MI_ISP_IQ_RgbirParam_s
{
    MI_U8 u8IrPosType;
    MI_ISP_IQ_Bool_e bRemovelEn;
    MI_U16 u16Ratio_R[RGBIR_BY_Y_NUM];
    MI_U16 u16Ratio_G[RGBIR_BY_Y_NUM];
    MI_U16 u16Ratio_B[RGBIR_BY_Y_NUM];
} MI_ISP_IQ_RgbirParam_t;

typedef struct MI_ISP_IQ_RgbirManualAttr_s
{
    MI_ISP_IQ_RgbirParam_t stParaAPI;
} MI_ISP_IQ_RgbirManualAttr_t;

typedef struct MI_ISP_IQ_RgbirAutoAttr_s
{
    MI_ISP_IQ_RgbirParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_RgbirAutoAttr_t;

typedef struct MI_ISP_IQ_RgbirType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_RgbirAutoAttr_t stAuto;
    MI_ISP_IQ_RgbirManualAttr_t stManual;
} MI_ISP_IQ_RgbirType_t;

typedef struct MI_ISP_IQ_ThermalIRType_s
{
} MI_ISP_IQ_ThermalIRType_t;

typedef struct MI_ISP_IQ_FpnType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_U8 u8FpnFormat;
    MI_U8 u8DecompEnable;
    MI_U8 u8DecompRange0;
    MI_U8 u8DecompRange1;
    MI_U8 u8DecompRange2;
    MI_U8 u8DecompRange0F0;
    MI_U8 u8DecompRange1F0;
    MI_U8 u8DecompRange2F0;
    MI_U8 u8DecompRange3F0;
    MI_U8 u8DecompRange0F1;
    MI_U8 u8DecompRange1F1;
    MI_U8 u8DecompRange2F1;
    MI_U8 u8DecompRange3F1;
    MI_U16 u16DecompRange0F2;
    MI_U16 u16DecompRange1F2;
    MI_U16 u16DecompRange2F2;
    MI_U16 u16DecompRange3F2;
    MI_U8 u8Table[FPN_TBL_NUM];
} MI_ISP_IQ_FpnType_t;

typedef struct MI_ISP_IQ_FpnCtrlParam_s
{
    MI_U32 u32Strength;
} MI_ISP_IQ_FpnCtrlParam_t;

typedef struct MI_ISP_IQ_FpnCtrlManualAttr_s
{
    MI_ISP_IQ_FpnCtrlParam_t stParaAPI;
} MI_ISP_IQ_FpnCtrlManualAttr_t;

typedef struct MI_ISP_IQ_FpnCtrlAutoAttr_s
{
    MI_ISP_IQ_FpnCtrlParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_FpnCtrlAutoAttr_t;

typedef struct MI_ISP_IQ_FpnCtrlType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_FpnCtrlAutoAttr_t stAuto;
    MI_ISP_IQ_FpnCtrlManualAttr_t stManual;
} MI_ISP_IQ_FpnCtrlType_t;

typedef struct MI_ISP_IQ_DarkFrameType_s
{
} MI_ISP_IQ_DarkFrameType_t;

typedef struct MI_ISP_IQ_PfcParam_s
{
    MI_U8 u8MaskSel;
    MI_U8 u8UStrength;
    MI_U8 u8VStrength;
    MI_U8 u8UStrengthLimit;
    MI_U8 u8VStrengthLimit;
    MI_U16 u16PFCByY[PFC_BY_Y_NUM];
    MI_U8 u8PFCByHue[PFC_BY_HUE_NUM];
    MI_U16 u16PFCByContrast[PFC_BY_CONTRAST_NUM];
    MI_U16 u16BLCCByY[PFC_BY_Y_NUM];
    MI_U8 u8BLCCByHue[PFC_BY_HUE_NUM];
    MI_U16 u16BLCCByContrast[PFC_BY_CONTRAST_NUM];
    MI_U8 u8ByYSft[PFC_BY_Y_SFT_NUM];
    MI_U8 u8ByContrastSft[PFC_BY_CONTRAST_SFT_NUM];
} MI_ISP_IQ_PfcParam_t;

typedef struct MI_ISP_IQ_PfcManualAttr_s
{
    MI_ISP_IQ_PfcParam_t stParaAPI;
} MI_ISP_IQ_PfcManualAttr_t;

typedef struct MI_ISP_IQ_PfcAutoAttr_s
{
    MI_ISP_IQ_PfcParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_PfcAutoAttr_t;

typedef struct MI_ISP_IQ_PfcType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_U8 u8DbgEn;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_PfcAutoAttr_t stAuto;
    MI_ISP_IQ_PfcManualAttr_t stManual;
} MI_ISP_IQ_PfcType_t;

typedef struct MI_ISP_IQ_PfcExParam_s
{
} MI_ISP_IQ_PfcExParam_t;

typedef struct MI_ISP_IQ_PfcExManualAttr_s
{
    MI_ISP_IQ_PfcExParam_t stParaAPI;
} MI_ISP_IQ_PfcExManualAttr_t;

typedef struct MI_ISP_IQ_PfcExType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_PfcExManualAttr_t stManual;
} MI_ISP_IQ_PfcExType_t;

typedef struct MI_ISP_IQ_DemosaicParam_s
{
    MI_U8 u8GradientTh;
    MI_ISP_IQ_Bool_e bDetailIntpEn;
    MI_U8 u8BRatio;
    MI_ISP_IQ_Bool_e bSmoEn2;
    MI_U8 u8SmoRange;
    MI_U8 u8SmoStrength;
    MI_ISP_IQ_Bool_e bVarThEn;
    MI_U8 u8VarThX[8];
    MI_U16 u16VarThY[8];
    MI_ISP_IQ_Bool_e bSmoEn1;
    MI_ISP_IQ_Bool_e bGrayEn;
} MI_ISP_IQ_DemosaicParam_t;

typedef struct MI_ISP_IQ_DemosaicManualAttr_s
{
    MI_ISP_IQ_DemosaicParam_t stParaAPI;
} MI_ISP_IQ_DemosaicManualAttr_t;

typedef struct MI_ISP_IQ_DemosaicAutoAttr_s
{
    MI_ISP_IQ_DemosaicParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_DemosaicAutoAttr_t;

typedef struct MI_ISP_IQ_DemosaicType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_U8 u8DbgMode;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_DemosaicAutoAttr_t stAuto;
    MI_ISP_IQ_DemosaicManualAttr_t stManual;
} MI_ISP_IQ_DemosaicType_t;

typedef struct MI_ISP_IQ_ColorTransParam_s
{
    MI_U16 u16Y_OFST;
    MI_U16 u16U_OFST;
    MI_U16 u16V_OFST;
    MI_U16 u16Matrix[COLORTRANS_MATRIX_NUM];
} MI_ISP_IQ_ColorTransParam_t;

typedef struct MI_ISP_IQ_ColorTransManualAttr_s
{
    MI_ISP_IQ_ColorTransParam_t stParaAPI;
} MI_ISP_IQ_ColorTransManualAttr_t;

typedef struct MI_ISP_IQ_ColorTransType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_ColorTransManualAttr_t stManual;
} MI_ISP_IQ_ColorTransType_t;

typedef struct MI_ISP_IQ_CTEx_s
{
    MI_U8 u8Type;
} MI_ISP_IQ_CTEx_t;

typedef struct MI_ISP_IQ_CTExManualAttr_s
{
    MI_ISP_IQ_CTEx_t stParaAPI;
} MI_ISP_IQ_CTExManualAttr_t;

typedef struct MI_ISP_IQ_CTExType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_CTExManualAttr_t stManual;
} MI_ISP_IQ_CTExType_t;

typedef struct MI_ISP_IQ_HdrParam_s
{
    MI_U16 u16YwtTh1;
    MI_U16 u16YwtTh2;
    MI_U16 u16NoiseLevel[HDR_BY_Y_NUM];
    MI_U8 u8YSrcStr[HDR_BLEND_V_NUM];
    MI_U8 u8NrStr;
    MI_U8 u8NrPreStr;
    MI_U16 u16NrYTh1;
    MI_U16 u16NrYTh2;
    MI_U8 u8NrYGain[HDR_LUT_Y_NUM];
    MI_U8 u8NrYSft[HDR_LUT_X_NUM];
    MI_U8 u8NrKernelStr;
    MI_U8 u8NrKernelStrWei[HDR_STR_BY_DIFF];
    MI_U8 u8MotAdjSft1[HDR_MOT_LUT_X_NUM];
    MI_U8 u8MoLuBlendSft[HDR_BLEND_LUT_X_NUM];
    MI_U16 u16MotAdj1[HDR_MOT_LUT_Y_NUM];
    MI_U16 u16MotAdj2[HDR_MOT_LUT_Y_NUM];
    MI_U16 u16MotAdj3[HDR_MOT_LUT_Y_NUM];
    MI_U16 u16MoLuBlendY[HDR_BLEND_LUT_Y_NUM];
} MI_ISP_IQ_HdrParam_t;

typedef struct MI_ISP_IQ_HdrManualAttr_s
{
    MI_ISP_IQ_HdrParam_t stParaAPI;
} MI_ISP_IQ_HdrManualAttr_t;

typedef struct MI_ISP_IQ_HdrAutoAttr_s
{
    MI_ISP_IQ_HdrParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_HdrAutoAttr_t;

typedef struct MI_ISP_IQ_HdrType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_HdrAutoAttr_t stAuto;
    MI_ISP_IQ_HdrManualAttr_t stManual;
} MI_ISP_IQ_HdrType_t;

typedef struct MI_ISP_IQ_HdrExParam_s
{
    MI_ISP_IQ_Bool_e bDbgEn;
    MI_ISP_IQ_Bool_e bDynRatioEn;
    MI_ISP_IQ_Bool_e bNrEn;
    MI_U8 u8DynRatioSrcSel;
    MI_U8 u8YSrcSel;
    MI_U8 u8NoiseLevelSrcSel;
    MI_U8 u8MotMaxVal;
    MI_U8 u8MotAdjSft2[HDR_EX_MOT_LUT_X_NUM];
    MI_U8 u8MotScale;
    MI_U16 u16PostGain;
} MI_ISP_IQ_HdrExParam_t;

typedef struct MI_ISP_IQ_HdrExManualAttr_s
{
    MI_ISP_IQ_HdrExParam_t stParaAPI;
} MI_ISP_IQ_HdrExManualAttr_t;

typedef struct MI_ISP_IQ_HdrExType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_HdrExManualAttr_t stManual;
} MI_ISP_IQ_HdrExType_t;

typedef enum
{
    E_EFFECT_VIVID,
    E_EFFECT_PALE,
    E_EFFECT_SEPIA,
    E_EFFECT_BLACK_WHITE,
    E_EFFECT_EMBOSS,
    E_EFFECT_NEGATIVE,
    E_EFFECT_SKETCH,
    E_EFFECT_OIL,
    E_EFFECT_MAX,
} MI_ISP_IQ_Effect_e;

typedef struct MI_ISP_IQ_EffectType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_Effect_e eStyle;
    MI_U8 u8Level;
} MI_ISP_IQ_EffectType_t;

typedef struct MI_ISP_IQ_SysMcnrMemoryType_s
{
    MI_ISP_IQ_Bool_e bEnable;
} MI_ISP_IQ_SysMcnrMemoryType_t;

typedef struct MI_ISP_IQ_LscType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_U16 u16CenterX;
    MI_U16 u16CenterY;
    MI_U16 u16RateX;
    MI_U16 u16RateY;
    MI_U8 u8Shift;
    MI_U16 u16RGainTable[96];
    MI_U16 u16GGainTable[96];
    MI_U16 u16BGainTable[96];
} MI_ISP_IQ_LscType_t;

typedef struct MI_ISP_IQ_LscCtrlType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_U8 u8RRatioByCct[LSC_CCT_NUM_MAX];
    MI_U8 u8GRatioByCct[LSC_CCT_NUM_MAX];
    MI_U8 u8BRatioByCct[LSC_CCT_NUM_MAX];
    MI_ISP_IQ_IntpLut_t RatioByBv;
} MI_ISP_IQ_LscCtrlType_t;

typedef struct MI_ISP_IQ_AlscType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_U8 u8GridX;
    MI_U8 u8GridY;
    MI_U16 u16CCTthr[ALSC_CCT_NUM_MAX];
    MI_U8 u8DeltaMode;
    MI_ISP_IQ_Bool_e bDeltaModeAdvEn;
    MI_U8 u8DeltaLutX[ALSC_DELTA_LUT_NUM];
    MI_U8 u8DeltaLutY[ALSC_DELTA_LUT_NUM];
    MI_U16 u16TableR[ALSC_CCT_NUM_MAX][ALSC_TBL_MAX];
    MI_U16 u16TableG[ALSC_CCT_NUM_MAX][ALSC_TBL_MAX];
    MI_U16 u16TableB[ALSC_CCT_NUM_MAX][ALSC_TBL_MAX];
} MI_ISP_IQ_AlscType_t;

typedef struct MI_ISP_IQ_AlscCtrlType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_U8 u8RRatioByCct[LSC_CCT_NUM_MAX];
    MI_U8 u8GRatioByCct[LSC_CCT_NUM_MAX];
    MI_U8 u8BRatioByCct[LSC_CCT_NUM_MAX];
    MI_ISP_IQ_IntpLut_t RatioByBv;
} MI_ISP_IQ_AlscCtrlType_t;

typedef struct MI_ISP_IQ_AlscRelType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_U8 u8Shift;
    MI_U16 u16CCTthr[ALSC_CCT_NUM_MAX];
    MI_U16 u16RGainTable[512];
    MI_U16 u16GGainTable[512];
    MI_U16 u16BGainTable[512];
} MI_ISP_IQ_AlscRelType_t;

typedef struct MI_ISP_IQ_R2YParam_s
{
    MI_U16 u16Matrix[COLORTRANS_MATRIX_NUM];
    MI_U8 u8AddY16;
} MI_ISP_IQ_R2YParam_t;

typedef struct MI_ISP_IQ_R2YManualAttr_s
{
    MI_ISP_IQ_R2YParam_t stParaAPI;
} MI_ISP_IQ_R2YManualAttr_t;

typedef struct MI_ISP_IQ_R2YType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_R2YManualAttr_t stManual;
} MI_ISP_IQ_R2YType_t;

typedef struct MI_ISP_IQ_CustomAiBnrType_s
{
    MI_U8 u8ParamNum;
    MI_S16 s16AiBnrParam[AIBNR_MAX_CUS_PARAM_NUM];
} MI_ISP_IQ_CustomAiBnrType_t;

typedef struct MI_ISP_IQ_AiBnrParam_s
{
    MI_U8 u8SrcNoiseLevel;
    MI_U8 u8SrcDetailByMot[AIBNR_BY_MOT_NUM];
    MI_U8 u8SrcDetailByY[AIBNR_BY_Y_NUM];
    MI_U8 u8SrcDetailByEdge[AIBNR_BY_EDGE_NUM];
    MI_U8 u8SrcFreqByMot[AIBNR_BY_MOT_NUM];
    MI_U8 u8SrcFreqByEdge[AIBNR_BY_EDGE_NUM];
    MI_U8 u8BlendSrcByMot[AIBNR_BY_MOT_NUM];
    MI_U8 u8BlendSrcByY[AIBNR_BY_Y_NUM];
} MI_ISP_IQ_AiBnrParam_t;

typedef struct MI_ISP_IQ_AiBnrAutoAttr_s
{
    MI_ISP_IQ_AiBnrParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_AiBnrAutoAttr_t;

typedef struct MI_ISP_IQ_AiBnrManualAttr_s
{
    MI_ISP_IQ_AiBnrParam_t stParaAPI;
} MI_ISP_IQ_AiBnrManualAttr_t;

typedef struct MI_ISP_IQ_AiBnrType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_U8 u8DbgMode;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_AiBnrAutoAttr_t stAuto;
    MI_ISP_IQ_AiBnrManualAttr_t stManual;
} MI_ISP_IQ_AiBnrType_t;

typedef struct MI_ISP_IQ_AiBnrExParam_s
{
    MI_U8 u8AiNoiseLevel;
    MI_U8 u8AiDetailByMot[AIBNR_BY_MOT_NUM];
    MI_U8 u8AiDetailByY[AIBNR_BY_Y_NUM];
    MI_U8 u8AiDetailByEdge[AIBNR_BY_EDGE_NUM];
    MI_U8 u8AiFreqByMot[AIBNR_BY_MOT_NUM];
    MI_U8 u8AiFreqByEdge[AIBNR_BY_EDGE_NUM];
} MI_ISP_IQ_AiBnrExParam_t;

typedef struct MI_ISP_IQ_AiBnrExAutoAttr_s
{
    MI_ISP_IQ_AiBnrExParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_AiBnrExAutoAttr_t;

typedef struct MI_ISP_IQ_AiBnrExManualAttr_s
{
    MI_ISP_IQ_AiBnrExParam_t stParaAPI;
} MI_ISP_IQ_AiBnrExManualAttr_t;

typedef struct MI_ISP_IQ_AiBnrExType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_AiBnrExAutoAttr_t stAuto;
    MI_ISP_IQ_AiBnrExManualAttr_t stManual;
} MI_ISP_IQ_AiBnrExType_t;

typedef struct MI_ISP_IQ_AiBnrCtrlParam_s
{
    MI_U8 u8MinNoiseRatio;
    MI_U8 u8MaxNoiseRatio;
} MI_ISP_IQ_AiBnrCtrlParam_t;

typedef struct MI_ISP_IQ_AiBnrCtrlManualAttr_s
{
    MI_ISP_IQ_AiBnrCtrlParam_t stParaAPI;
} MI_ISP_IQ_AiBnrCtrlManualAttr_t;

typedef struct MI_ISP_IQ_AiBnrCtrlAutoAttr_s
{
    MI_ISP_IQ_AiBnrCtrlParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_AiBnrCtrlAutoAttr_t;

typedef struct MI_ISP_IQ_AiBnrCtrlType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_AiBnrCtrlAutoAttr_t stAuto;
    MI_ISP_IQ_AiBnrCtrlManualAttr_t stManual;
} MI_ISP_IQ_AiBnrCtrlType_t;

typedef struct MI_ISP_IQ_AiBnrObcType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_ObcAutoAttr_t stAuto;
    MI_ISP_IQ_ObcManualAttr_t stManual;
} MI_ISP_IQ_AiBnrObcType_t;

typedef struct MI_ISP_IQ_DummyAttr_s
{
    MI_S16 s16Dummy0[DUMMY_NUM];
    MI_S16 s16Dummy1[DUMMY_NUM];
    MI_S16 s16Dummy2[DUMMY_NUM];
    MI_S16 s16Dummy3;
    MI_S16 s16Dummy4;
} MI_ISP_IQ_DummyAttr_t;

typedef struct MI_ISP_IQ_DummyManualAttr_s
{
    MI_ISP_IQ_DummyAttr_t stParaAPI;
} MI_ISP_IQ_DummyManualAttr_t;

typedef struct MI_ISP_IQ_DummyAutoAttr_s
{
    MI_ISP_IQ_DummyAttr_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_DummyAutoAttr_t;

typedef struct MI_ISP_IQ_DummyType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_Bool_e bLogEn;
    MI_ISP_IQ_DummyAutoAttr_t stAuto;
    MI_ISP_IQ_DummyManualAttr_t stManual;
} MI_ISP_IQ_DummyType_t;

typedef struct MI_ISP_IQ_DummyExAttr_s
{
    MI_S16 s16DummyEx0[DUMMY_EX_NUM];
    MI_S16 s16DummyEx1[DUMMY_EX_NUM];
    MI_S16 s16DummyEx2[DUMMY_EX_NUM];
    MI_S16 s16DummyEx3;
    MI_S16 s16DummyEx4;
} MI_ISP_IQ_DummyExAttr_t;

typedef struct MI_ISP_IQ_DummyExManualAttr_s
{
    MI_ISP_IQ_DummyExAttr_t stParaAPI;
} MI_ISP_IQ_DummyExManualAttr_t;

typedef struct MI_ISP_IQ_DummyExType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_Bool_e bLogEn;
    MI_ISP_IQ_DummyExManualAttr_t stManual;
} MI_ISP_IQ_DummyExType_t;

typedef struct MI_ISP_IQ_ROIWinType_s
{
    MI_U16 u16StartX;
    MI_U16 u16StartY;
    MI_U16 u16Width;
    MI_U16 u16Height;
} MI_ISP_IQ_ROIWinType_t;

typedef struct MI_ISP_IQ_ROIType_s
{
} MI_ISP_IQ_ROIType_t;

typedef struct MI_ISP_IQ_TempParam_s
{
    MI_S16 s16ObcOffset;
    MI_U8 u8DynamicDPRatio;
    MI_U8 u8CrosstalkRatio;
    MI_U8 u8NRDeSpikeRatio;
    MI_U8 u8NR3DRatio[TEMP_NR3D_NUM];
    MI_U8 u8NRLumaRatio;
    MI_U8 u8SharpnessRatio[TEMP_SHARPNESS_NUM];
    MI_U8 u8SaturationRatio;
    MI_U8 u8ColorToneRatio[TEMP_COLOR_TONE_NUM];
} MI_ISP_IQ_TempParam_t;

typedef struct MI_ISP_IQ_TempManualAttr_s
{
    MI_ISP_IQ_TempParam_t stParaAPI;
} MI_ISP_IQ_TempManualAttr_t;

typedef struct MI_ISP_IQ_TempAutoAttr_s
{
    MI_ISP_IQ_TempParam_t stParaAPI[MI_ISP_AUTO_NUM];
} MI_ISP_IQ_TempAutoAttr_t;

typedef struct MI_ISP_IQ_TempType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_U8 u8TemperatureLut[TEMP_LUT_NUM];
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_TempAutoAttr_t stAuto;
    MI_ISP_IQ_TempManualAttr_t stManual;
} MI_ISP_IQ_TempType_t;

typedef struct MI_ISP_IQ_TempInfoType_s
{
    MI_U8 u8Temperature;
} MI_ISP_IQ_TempInfoType_t;

typedef enum
{
    E_IND0_GRAY,
    E_IND1_R1,
    E_IND2_G1,
    E_IND3_B1,
    E_IND4_C1,
    E_IND5_M1,
    E_IND6_Y1,
    E_IND7_R2,
    E_IND8_G2,
    E_IND9_B2,
    E_IND10_C2,
    E_IND11_M2,
    E_IND12_Y2,
    E_IND13_SKIN1,
    E_IND14_SKIN2,
    E_IND15_SKIN3,
    E_IND16_MAX,
} MI_ISP_IQ_CsaLutInd_e;

typedef enum
{
    E_CSA_MOD_BLUE,
    E_CSA_MOD_GREEN,
    E_CSA_MOD_BG,
    E_CSA_MOD_SKIN,
    E_CSA_MOD_VIVID,
    E_CSA_MOD_MANUAL,
    E_CSA_MOD_MAX,
} MI_ISP_IQ_CsaMode_e;

typedef struct MI_ISP_IQ_CsaParam_s
{
} MI_ISP_IQ_CsaParam_t;

typedef struct MI_ISP_IQ_CsaManualAttr_s
{
} MI_ISP_IQ_CsaManualAttr_t;

typedef struct MI_ISP_IQ_CsaType_s
{
} MI_ISP_IQ_CsaType_t;

typedef struct MI_ISP_IQ_DaynightInfoType_s
{
    MI_ISP_IQ_Bool_e bD2N;
    MI_ISP_IQ_Bool_e bN2D;
    MI_U32 u32N2D_VsbLtScore;
} MI_ISP_IQ_DaynightInfoType_t;

typedef struct MI_ISP_IQ_DaynightDetectionType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_S32 s32D2N_BvThd;
    MI_U32 u32N2D_VsbLtScoreThd;
} MI_ISP_IQ_DaynightDetectionType_t;

typedef struct MI_ISP_IQ_NrLumaParam_s
{
} MI_ISP_IQ_NrLumaParam_t;

typedef struct MI_ISP_IQ_NrLumaManualAttr_s
{
} MI_ISP_IQ_NrLumaManualAttr_t;

typedef struct MI_ISP_IQ_NrLumaType_s
{
} MI_ISP_IQ_NrLumaType_t;

typedef struct MI_ISP_IQ_YclpfParam_s
{
} MI_ISP_IQ_YclpfParam_t;

typedef struct MI_ISP_IQ_YclpfManualAttr_s
{
} MI_ISP_IQ_YclpfManualAttr_t;

typedef struct MI_ISP_IQ_YclpfType_s
{
} MI_ISP_IQ_YclpfType_t;

typedef struct MI_ISP_IQ_AlscAdjType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_U16 u16ComplexTH;
    MI_U16 u16MaxAdjustR;
    MI_U16 u16MinAdjustR;
    MI_U16 u16MaxAdjustB;
    MI_U16 u16MinAdjustB;
    MI_U8 u8CheckRange;
    MI_U8 u8UniformLineTH;
    MI_U8 u8DebugLevel;
    MI_ISP_IQ_IntpLut_t GlobalStrengthByBv;
} MI_ISP_IQ_AlscAdjType_t;

typedef struct MI_ISP_IQ_WdrLceParam_s
{
} MI_ISP_IQ_WdrLceParam_t;

typedef struct MI_ISP_IQ_WdrLceManualAttr_s
{
} MI_ISP_IQ_WdrLceManualAttr_t;

typedef struct MI_ISP_IQ_WdrLceType_s
{
} MI_ISP_IQ_WdrLceType_t;

typedef struct MI_ISP_IQ_AiBnrInfoType_s
{
    MI_S32 s32Uint8AkFixed[AIBNR_RANGE_NUM_MAX];
    MI_S32 s32Uint8AkShift[AIBNR_RANGE_NUM_MAX];
    MI_S32 s32Uint8BkFixed[AIBNR_RANGE_NUM_MAX];
    MI_S32 s32Uint8BkShift[AIBNR_RANGE_NUM_MAX];
    MI_S32 s32Uint8AsFixed[AIBNR_RANGE_NUM_MAX];
    MI_S32 s32Uint8AsShift[AIBNR_RANGE_NUM_MAX];
    MI_S32 s32Uint8BsFixed[AIBNR_RANGE_NUM_MAX];
    MI_S32 s32Uint8BsShift[AIBNR_RANGE_NUM_MAX];
    MI_S32 s32Int16AkFixed[AIBNR_RANGE_NUM_MAX];
    MI_S32 s32Int16AkShift[AIBNR_RANGE_NUM_MAX];
    MI_S32 s32Int16BkFixed[AIBNR_RANGE_NUM_MAX];
    MI_S32 s32Int16BkShift[AIBNR_RANGE_NUM_MAX];
    MI_S32 s32Int16AsFixed[AIBNR_RANGE_NUM_MAX];
    MI_S32 s32Int16AsShift[AIBNR_RANGE_NUM_MAX];
    MI_S32 s32Int16BsFixed[AIBNR_RANGE_NUM_MAX];
    MI_S32 s32Int16BsShift[AIBNR_RANGE_NUM_MAX];
    MI_S32 s32KSCurveNode[3];
    MI_U8 u8PreGainNodeNum;
    MI_U8 u8PreGain[AIBNR_PREGAIN_NODE_NUM_MAX];
    MI_U32 u32TotalGain[AIBNR_PREGAIN_NODE_NUM_MAX];
    MI_U8 u8MinNoiseRatio;
    MI_U8 u8MaxNoiseRatio;
} MI_ISP_IQ_AiBnrInfoType_t;

typedef struct MI_ISP_IQ_AiWdrFineInfoType_s
{
    MI_U8 u8Scope;
    MI_U8 u8ScopeMax;
    MI_U16 u16Sigma6;
    MI_U16 u16Sigma6Max;
    MI_U16 u16Sigma1;
    MI_U16 u16Sigma1Max;
} MI_ISP_IQ_AiWdrFineInfoType_t;

typedef struct MI_ISP_IQ_VersionInfoParam_s
{
    MI_U32 u32Vendor;
    MI_U32 u32Major;
    MI_U32 u32Minor;
} MI_ISP_IQ_VersionInfoParam_t;

typedef struct MI_ISP_IQ_VersionInfoType_s
{
    MI_ISP_IQ_VersionInfoParam_t stParaAPI;
} MI_ISP_IQ_VersionInfoType_t;

typedef struct MI_ISP_IQ_FastSwitchModeParam_s
{
    MI_U8 bEnable;
    MI_U8 bIsHdr;
} MI_ISP_IQ_FastSwitchModeParam_t;

typedef struct MI_ISP_IQ_FastModeParam_s
{
    MI_ISP_IQ_Bool_e bFastMode;
} MI_ISP_IQ_FastModeParam_t;

typedef struct MI_ISP_IQ_FastModeType_s
{
    MI_ISP_IQ_FastModeParam_t stParaAPI;
} MI_ISP_IQ_FastModeType_t;

typedef enum
{
    E_SS_IQ_PARAM_MODE_NORMAL,
    E_SS_IQ_PARAM_MODE_NIGHT,
    E_SS_IQ_PARAM_MODE_MAX,
} MI_ISP_IQ_ParamMode_e;

typedef struct MI_ISP_IQ_GammaLutType_s
{
    MI_U16 u16LutR[RGBGAMMA_NUM];
    MI_U16 u16LutG[RGBGAMMA_NUM];
    MI_U16 u16LutB[RGBGAMMA_NUM];
} MI_ISP_IQ_GammaLutType_t;

typedef struct MI_ISP_IQ_Obc4ChType_s
{
    MI_U16 u16OBC4Ch[OBC4CH_NUM];
} MI_ISP_IQ_Obc4ChType_t;

typedef enum
{
    E_SS_IQ_INDEX_0,
    E_SS_IQ_INDEX_1,
    E_SS_IQ_INDEX_2,
    E_SS_IQ_INDEX_3,
    E_SS_IQ_INDEX_4,
    E_SS_IQ_INDEX_5,
    E_SS_IQ_INDEX_6,
    E_SS_IQ_INDEX_7,
    E_SS_IQ_INDEX_8,
    E_SS_IQ_INDEX_9,
    E_SS_IQ_INDEX_10,
    E_SS_IQ_INDEX_11,
    E_SS_IQ_INDEX_12,
    E_SS_IQ_INDEX_13,
    E_SS_IQ_INDEX_14,
    E_SS_IQ_INDEX_15,
    E_SS_IQ_INDEX_MAX,
} MI_ISP_IQ_Index_e;

typedef enum
{
    E_SS_BYPASS_OFF,
    E_SS_BYPASS_ON,
    E_SS_BYPASS_MAX,
} MI_ISP_IQ_BypassMode_e;

typedef struct MI_ISP_IQ_ApiBypassType_s
{
    MI_ISP_IQ_BypassMode_e bEnable;
    MI_ISP_IQ_ApiId_e eAPIIndex;
} MI_ISP_IQ_ApiBypassType_t;

#endif
