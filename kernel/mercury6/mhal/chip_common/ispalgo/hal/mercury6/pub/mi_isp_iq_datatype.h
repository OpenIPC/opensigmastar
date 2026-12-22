#ifndef _CHIP_COMMON_ISPALGO_HAL_MERCURY6_PUB_MI_ISP_IQ_DATATYPE_H_
#define _CHIP_COMMON_ISPALGO_HAL_MERCURY6_PUB_MI_ISP_IQ_DATATYPE_H_

#include "../../../drv/pub/mi_isp_3a_datatype.h"
#include "../inc/camalgo/iq_apiset.h"

typedef enum
{
    SS_CALI_ITEM_AWB = 0,
    SS_CALI_ITEM_OBC = 1,
    SS_CALI_ITEM_SDC = 2,
    SS_CALI_ITEM_ALSC = 3,
    SS_CALI_ITEM_LSC = 4,
    SS_CALI_ITEM_MAX = 5,
} MI_ISP_CALI_ITEM_e;

typedef enum
{
    IQ_AF_ROI_MODE_NORMAL = 0,
    IQ_AF_ROI_MODE_MATRIX = 1,
} AF_ROI_MODE_TYPE_e;

struct MI_ISP_AF_HW_ROI_MODE_TYPE_s
{
    AF_ROI_MODE_TYPE_e eMode;
    MI_U32 u32VerticalBlockNumber;
};

typedef struct MI_ISP_AF_HW_ROI_MODE_TYPE_s MI_ISP_AF_HW_ROI_MODE_TYPE_t;

struct AF_WIN_TYPE_s
{
    MI_U16 u16StartX;
    MI_U16 u16StartY;
    MI_U16 u16EndX;
    MI_U16 u16EndY;
};

typedef struct AF_WIN_TYPE_s AF_WIN_TYPE_t;

struct MI_ISP_AF_HW_WIN_TYPE_s
{
    AF_WIN_TYPE_t stParaAPI[16];
};

typedef struct MI_ISP_AF_HW_WIN_TYPE_s MI_ISP_AF_HW_WIN_TYPE_t;

struct MI_ISP_AF_HW_FILTER_ATTR_TYPE_s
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
};

typedef struct MI_ISP_AF_HW_FILTER_ATTR_TYPE_s MI_ISP_AF_HW_FILTER_ATTR_TYPE_t;

struct MI_ISP_AF_HW_FILTERSQ_TYPE_s
{
    MI_U8 bSobelYSatEn;
    MI_U16 u16SobelYThd;
    MI_U8 bIIRSquareAccEn;
    MI_U8 bSobelSquareAccEn;
    MI_U16 u16IIR1Thd;
    MI_U16 u16IIR2Thd;
    MI_U16 u16SobelHThd;
    MI_U16 u16SobelVThd;
    MI_U8 u8AFTblX[12];
    MI_U16 u16AFTblY[13];
};

typedef struct MI_ISP_AF_HW_FILTERSQ_TYPE_s MI_ISP_AF_HW_FILTERSQ_TYPE_t;

struct MI_ISP_AF_HW_YPARAM_TYPE_s
{
    MI_U8 u8R;
    MI_U8 u8G;
    MI_U8 u8B;
};

typedef struct MI_ISP_AF_HW_YPARAM_TYPE_s MI_ISP_AF_HW_YPARAM_TYPE_t;

typedef enum
{
    IQ_AF_SOURCE_FROM_SE_OBC_BF_HDR = 2,
    IQ_AF_SOURCE_FROM_SE_WBG_BF_HDR = 3,
    IQ_AF_SOURCE_FROM_ALSC_AF_HDR = 4,
    IQ_AF_SOURCE_FROM_WBG_AF_HDR = 5,
    IQ_AF_SOURCE_FROM_LE_OBC_BF_HDR = 6,
    IQ_AF_SOURCE_FROM_LE_WBG_BF_HDR = 7,
} MI_ISP_AF_HW_SOURCE_TYPE_e;

struct MI_ISP_AF_HW_PREFILTER_TYPE_s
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
};

typedef struct MI_ISP_AF_HW_PREFILTER_TYPE_s MI_ISP_AF_HW_PREFILTER_TYPE_t;

struct MI_ISP_AF_HW_YMAP_TYPE_s
{
    MI_U8 u8En;
    MI_U8 u8LumaSource;
    MI_U8 u8YMapX[8];
    MI_U16 u16YMapY[9];
};

typedef struct MI_ISP_AF_HW_YMAP_TYPE_s MI_ISP_AF_HW_YMAP_TYPE_t;

struct MI_ISP_AF_HW_LDG_TYPE_s
{
    MI_U8 u8IIR1En;
    MI_U8 u8IIR2En;
    MI_U8 u8FIRHEn;
    MI_U8 u8FIRVEn;
    MI_U16 u16IIRCurveX[6];
    MI_U8 u8IIRCurveY[6];
    MI_U16 u16FIRCurveX[6];
    MI_U8 u8FIRCurveY[6];
};

typedef struct MI_ISP_AF_HW_LDG_TYPE_s MI_ISP_AF_HW_LDG_TYPE_t;

typedef struct
{
    MI_U16 u16NumOfPoints;
    MI_S32 s32Y[16];
    MI_S32 s32X[16];
} MI_INTP_LUT_IQ;

typedef enum
{
    API20_AUTO = 0,
    API20_FPN = 1,
    API20_CCM = 2,
    API20_SAT = 3,
    API20_OBC = 4,
    API20_OBC_P1 = 5,
    API20_FCOLOR = 6,
    API20_CR = 7,
    API20_NR_DeSpike = 8,
    API20_SHP = 9,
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
    API20_SIIR = 29,
    API20_DM = 30,
    API20_NR_3D_P1 = 31,
    API20_WDRCurveAdv = 32,
    API20_MXNR = 33,
    API20_R2Y = 34,
    API20_LSC = 35,
    API20_LSC_CTRL = 36,
    API20_ALSC = 37,
    API20_ALSC_CTRL = 38,
    API20_DPC_CLUSTER = 39,
    API20_PFC_EX = 40,
    API20_HDR_EX = 41,
    API20_SHP_EX = 42,
    API20_NR_3D_EX = 43,
    API20_GNR = 44,
    API20_DUMMY = 45,
    API20_DUMMY_EX = 46,
    API20_WDRCurveFull = 47,
    API20_ADAPTIVE_GMA = 48,
    API20_XNR = 49,
    API20_TEMP = 50,
    API20_TEMP_INFO = 51,
    API20_ALSC_ADJ = 52,
    API20_ALSC_OFFSET = 53,
    API20_STITCH_LPF = 54,
    API20_AWBALIGN = 55,
    API20_MAX = 56,
} MI_ISP_API_ID_e;

struct MI_ISP_IQ_COLORTOGRAY_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
};

typedef struct MI_ISP_IQ_COLORTOGRAY_TYPE_s MI_ISP_IQ_COLORTOGRAY_TYPE_t;

struct LEVEL_BASE_PARAM_s
{
    MI_U32 u32Lev;
};

typedef struct LEVEL_BASE_PARAM_s LEVEL_BASE_PARAM_t;

struct LIGHTNESS_MANUAL_ATTR_s
{
    LEVEL_BASE_PARAM_t stParaAPI;
};

typedef struct LIGHTNESS_MANUAL_ATTR_s LIGHTNESS_MANUAL_ATTR_t;

struct LIGHTNESS_AUTO_ATTR_s
{
    LEVEL_BASE_PARAM_t stParaAPI[16];
};

typedef struct LIGHTNESS_AUTO_ATTR_s LIGHTNESS_AUTO_ATTR_t;

struct MI_ISP_IQ_LIGHTNESS_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    LIGHTNESS_AUTO_ATTR_t stAuto;
    LIGHTNESS_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_LIGHTNESS_TYPE_s MI_ISP_IQ_LIGHTNESS_TYPE_t;

struct CONTRAST_MANUAL_ATTR_s
{
    LEVEL_BASE_PARAM_t stParaAPI;
};

typedef struct CONTRAST_MANUAL_ATTR_s CONTRAST_MANUAL_ATTR_t;

struct CONTRAST_AUTO_ATTR_s
{
    LEVEL_BASE_PARAM_t stParaAPI[16];
};

typedef struct CONTRAST_AUTO_ATTR_s CONTRAST_AUTO_ATTR_t;

struct MI_ISP_IQ_CONTRAST_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    CONTRAST_AUTO_ATTR_t stAuto;
    CONTRAST_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_CONTRAST_TYPE_s MI_ISP_IQ_CONTRAST_TYPE_t;

struct BRIGHTNESS_MANUAL_ATTR_s
{
    LEVEL_BASE_PARAM_t stParaAPI;
};

typedef struct BRIGHTNESS_MANUAL_ATTR_s BRIGHTNESS_MANUAL_ATTR_t;

struct BRIGHTNESS_AUTO_ATTR_s
{
    LEVEL_BASE_PARAM_t stParaAPI[16];
};

typedef struct BRIGHTNESS_AUTO_ATTR_s BRIGHTNESS_AUTO_ATTR_t;

struct MI_ISP_IQ_BRIGHTNESS_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    BRIGHTNESS_AUTO_ATTR_t stAuto;
    BRIGHTNESS_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_BRIGHTNESS_TYPE_s MI_ISP_IQ_BRIGHTNESS_TYPE_t;

struct RGBGAMMA_PARAM_s
{
    MI_U16 u16LutR[256];
    MI_U16 u16LutG[256];
    MI_U16 u16LutB[256];
};

typedef struct RGBGAMMA_PARAM_s RGBGAMMA_PARAM_t;

struct RGBGAMMA_MANUAL_ATTR_s
{
    RGBGAMMA_PARAM_t stParaAPI;
};

typedef struct RGBGAMMA_MANUAL_ATTR_s RGBGAMMA_MANUAL_ATTR_t;

struct RGBGAMMA_AUTO_ATTR_s
{
    RGBGAMMA_PARAM_t stParaAPI[16];
};

typedef struct RGBGAMMA_AUTO_ATTR_s RGBGAMMA_AUTO_ATTR_t;

struct MI_ISP_IQ_RGBGAMMA_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    RGBGAMMA_AUTO_ATTR_t stAuto;
    RGBGAMMA_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_RGBGAMMA_TYPE_s MI_ISP_IQ_RGBGAMMA_TYPE_t;

struct YUVGAMMA_PAMAR_s
{
    MI_U16 u16LutY[256];
    MI_U16 u16LutU[128];
    MI_U16 u16LutV[128];
};

typedef struct YUVGAMMA_PAMAR_s YUVGAMMA_PAMAR_t;

struct YUVGAMMA_MANUAL_ATTR_s
{
    YUVGAMMA_PAMAR_t stParaAPI;
};

typedef struct YUVGAMMA_MANUAL_ATTR_s YUVGAMMA_MANUAL_ATTR_t;

struct YUVGAMMA_AUTO_ATTR_s
{
    YUVGAMMA_PAMAR_t stParaAPI[16];
};

typedef struct YUVGAMMA_AUTO_ATTR_s YUVGAMMA_AUTO_ATTR_t;

struct MI_ISP_IQ_YUVGAMMA_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    YUVGAMMA_AUTO_ATTR_t stAuto;
    YUVGAMMA_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_YUVGAMMA_TYPE_s MI_ISP_IQ_YUVGAMMA_TYPE_t;

struct SATURATION_PARAM_s
{
    MI_U8 u8SatAllStr;
    MI_U8 u8SatByYSFTAdv[5];
    MI_U8 u8SatByYLUTAdv[6];
    MI_U8 u8SatBySSFTAdv[5];
    MI_U8 u8SatBySLUTAdv[6];
    MI_U8 u8SatCoring;
};

typedef struct SATURATION_PARAM_s SATURATION_PARAM_t;

struct SATURATION_MANUAL_ATTR_s
{
    SATURATION_PARAM_t stParaAPI;
};

typedef struct SATURATION_MANUAL_ATTR_s SATURATION_MANUAL_ATTR_t;

struct SATURATION_AUTO_ATTR_s
{
    SATURATION_PARAM_t stParaAPI[16];
};

typedef struct SATURATION_AUTO_ATTR_s SATURATION_AUTO_ATTR_t;

struct MI_ISP_IQ_SATURATION_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    SATURATION_AUTO_ATTR_t stAuto;
    SATURATION_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_SATURATION_TYPE_s MI_ISP_IQ_SATURATION_TYPE_t;

struct DEFOG_PARAM_s
{
    MI_U8 u8Strength;
};

typedef struct DEFOG_PARAM_s DEFOG_PARAM_t;

struct DEFOG_MANUAL_ATTR_s
{
    DEFOG_PARAM_t stParaAPI;
};

typedef struct DEFOG_MANUAL_ATTR_s DEFOG_MANUAL_ATTR_t;

struct DEFOG_AUTO_ATTR_s
{
    DEFOG_PARAM_t stParaAPI[16];
};

typedef struct DEFOG_AUTO_ATTR_s DEFOG_AUTO_ATTR_t;

struct MI_ISP_IQ_DEFOG_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    DEFOG_AUTO_ATTR_t stAuto;
    DEFOG_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_DEFOG_TYPE_s MI_ISP_IQ_DEFOG_TYPE_t;

struct RGBMATRIX_PARAM_s
{
    MI_U16 u16CCTthr;
    MI_U16 u16CCM[12];
    MI_U8 u8CCMSat;
};

typedef struct RGBMATRIX_PARAM_s RGBMATRIX_PARAM_t;

struct RGBMATRIX_MANUAL_ATTR_s
{
    MI_U16 u16CCM[12];
    MI_U8 u8CCMSat;
};

typedef struct RGBMATRIX_MANUAL_ATTR_s RGBMATRIX_MANUAL_ATTR_t;

struct RGBMATRIX_AUTO_ATTR_s
{
    MI_ISP_BOOL_e bISOActEn;
    RGBMATRIX_PARAM_t stParaAPI[16];
};

typedef struct RGBMATRIX_AUTO_ATTR_s RGBMATRIX_AUTO_ATTR_t;

struct MI_ISP_IQ_RGBMATRIX_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    RGBMATRIX_AUTO_ATTR_t stAuto;
    RGBMATRIX_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_RGBMATRIX_TYPE_s MI_ISP_IQ_RGBMATRIX_TYPE_t;

struct MI_ISP_IQ_CCM_INFO_TYPE_s
{
    MI_U16 u16CCM[12];
    MI_U16 u16CCT;
};

typedef struct MI_ISP_IQ_CCM_INFO_TYPE_s MI_ISP_IQ_CCM_INFO_TYPE_t;

struct FALSECOLOR_PARAM_s
{
    MI_ISP_BOOL_e bDbgEn;
    MI_U8 u8ColorSpaceSel;
    MI_U8 u8Preserve;
    MI_U8 u8Strength;
};

typedef struct FALSECOLOR_PARAM_s FALSECOLOR_PARAM_t;

struct FALSECOLOR_MANUAL_ATTR_s
{
    FALSECOLOR_PARAM_t stParaAPI;
};

typedef struct FALSECOLOR_MANUAL_ATTR_s FALSECOLOR_MANUAL_ATTR_t;

struct FALSECOLOR_AUTO_ATTR_s
{
    FALSECOLOR_PARAM_t stParaAPI[16];
};

typedef struct FALSECOLOR_AUTO_ATTR_s FALSECOLOR_AUTO_ATTR_t;

struct MI_ISP_IQ_FALSECOLOR_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    FALSECOLOR_AUTO_ATTR_t stAuto;
    FALSECOLOR_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_FALSECOLOR_TYPE_s MI_ISP_IQ_FALSECOLOR_TYPE_t;

struct NR3D_PARAM_s
{
    MI_U8 u8MdThd;
    MI_U16 u16MdGain;
    MI_U8 u8TfStr;
    MI_U8 u8TfStrEx;
    MI_U8 u8MdThdByY[16];
    MI_U8 u8MdGainByY[16];
    MI_U8 u8M2SLut[16];
    MI_U16 u16TfLut[16];
    MI_U8 u8YSfBlendLut[16];
    MI_U8 u8YSfBlendOffset;
    MI_U8 u8MotHistDelayByDiff[16];
    MI_U16 u16DeDotDiffOffset;
    MI_U8 u8DeDotDiffShift;
};

typedef struct NR3D_PARAM_s NR3D_PARAM_t;

struct NR3D_MANUAL_ATTR_s
{
    NR3D_PARAM_t stParaAPI;
};

typedef struct NR3D_MANUAL_ATTR_s NR3D_MANUAL_ATTR_t;

struct NR3D_AUTO_ATTR_s
{
    NR3D_PARAM_t stParaAPI[16];
};

typedef struct NR3D_AUTO_ATTR_s NR3D_AUTO_ATTR_t;

struct MI_ISP_IQ_NR3D_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    NR3D_AUTO_ATTR_t stAuto;
    NR3D_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_NR3D_TYPE_s MI_ISP_IQ_NR3D_TYPE_t;

struct NR3D_EX_PARAM_s
{
    MI_ISP_BOOL_e bDbgEn;
    MI_U8 u8WinSizeSel;
    MI_U8 u8MotHistMapSel;
    MI_ISP_BOOL_e bAREn;
    MI_U8 u8ARLumaTh[2];
    MI_U8 u8ARMotTh[2];
    MI_ISP_BOOL_e bPREn;
    MI_U16 u16PRDiffTh;
    MI_U8 u8PRRatioConf[4];
    MI_U8 u8PRContrastTh[2];
    MI_U8 u8PRMotTh[2];
};

typedef struct NR3D_EX_PARAM_s NR3D_EX_PARAM_t;

struct NR3D_EX_MANUAL_ATTR_s
{
    NR3D_EX_PARAM_t stParaAPI;
};

typedef struct NR3D_EX_MANUAL_ATTR_s NR3D_EX_MANUAL_ATTR_t;

struct MI_ISP_IQ_NR3D_EX_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    NR3D_EX_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_NR3D_EX_TYPE_s MI_ISP_IQ_NR3D_EX_TYPE_t;

struct MI_ISP_IQ_NR3D_P1_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
};

typedef struct MI_ISP_IQ_NR3D_P1_TYPE_s MI_ISP_IQ_NR3D_P1_TYPE_t;

struct NRDESPIKE_PARAM_s
{
    MI_U8 u8BlendRatio;
    MI_U8 u8StrengthCenterNeighbor;
    MI_U8 u8StrengthMeanStd;
    MI_U8 u8StrengthCornerCross;
    MI_U8 u8DiffGainMeanStd;
    MI_U8 u8DiffGainCenterNeighbor;
    MI_U8 u8DiffThdCornerCross;
    MI_U16 u16BlendLut[5];
    MI_U8 u8StrengthByY[15];
};

typedef struct NRDESPIKE_PARAM_s NRDESPIKE_PARAM_t;

struct NRDESPIKE_MANUAL_ATTR_s
{
    NRDESPIKE_PARAM_t stParaAPI;
};

typedef struct NRDESPIKE_MANUAL_ATTR_s NRDESPIKE_MANUAL_ATTR_t;

struct NRDESPIKE_AUTO_ATTR_s
{
    NRDESPIKE_PARAM_t stParaAPI[16];
};

typedef struct NRDESPIKE_AUTO_ATTR_s NRDESPIKE_AUTO_ATTR_t;

struct MI_ISP_IQ_NRDESPIKE_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    NRDESPIKE_AUTO_ATTR_t stAuto;
    NRDESPIKE_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_NRDESPIKE_TYPE_s MI_ISP_IQ_NRDESPIKE_TYPE_t;

struct NRLUMA_PARAM_s
{
    MI_U8 u8Strength;
    MI_U8 u8KernelStr;
    MI_U8 u8KernelStrByDiff[32];
};

typedef struct NRLUMA_PARAM_s NRLUMA_PARAM_t;

struct NRLUMA_MANUAL_ATTR_s
{
    NRLUMA_PARAM_t stParaAPI;
};

typedef struct NRLUMA_MANUAL_ATTR_s NRLUMA_MANUAL_ATTR_t;

struct NRLUMA_AUTO_ATTR_s
{
    NRLUMA_PARAM_t stParaAPI[16];
};

typedef struct NRLUMA_AUTO_ATTR_s NRLUMA_AUTO_ATTR_t;

struct MI_ISP_IQ_NRLUMA_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    NRLUMA_AUTO_ATTR_t stAuto;
    NRLUMA_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_NRLUMA_TYPE_s MI_ISP_IQ_NRLUMA_TYPE_t;

struct NRLUMA_Adv_PARAM_s
{
    MI_U8 u8DbgMode;
    MI_U16 u16EdgeTh[16];
    MI_U8 u8SmoDeltaSft;
    MI_U16 u16SmoDeltaTh[16];
    MI_U8 u8SmoDeltaLut[16];
    MI_U8 u8SmoByMot[16];
    MI_U16 u16Strength[2];
    MI_U8 u8StrengthByHue[24];
    MI_U8 u8StrengthBySat[2];
    MI_U8 u8StrengthByMot[16];
};

typedef struct NRLUMA_Adv_PARAM_s NRLUMA_Adv_PARAM_t;

struct NRLUMA_Adv_MANUAL_ATTR_s
{
    NRLUMA_Adv_PARAM_t stParaAPI;
};

typedef struct NRLUMA_Adv_MANUAL_ATTR_s NRLUMA_Adv_MANUAL_ATTR_t;

struct NRLUMA_Adv_AUTO_ATTR_s
{
    NRLUMA_Adv_PARAM_t stParaAPI[16];
};

typedef struct NRLUMA_Adv_AUTO_ATTR_s NRLUMA_Adv_AUTO_ATTR_t;

struct MI_ISP_IQ_NRLuma_Adv_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    NRLUMA_Adv_AUTO_ATTR_t stAuto;
    NRLUMA_Adv_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_NRLuma_Adv_TYPE_s MI_ISP_IQ_NRLuma_Adv_TYPE_t;

struct NRChroma_PARAM_s
{
    MI_U8 u8MatchRatio;
    MI_U16 u16UvTh;
    MI_U16 u16StrengthByCEdge[6];
};

typedef struct NRChroma_PARAM_s NRChroma_PARAM_t;

struct NRChroma_MANUAL_ATTR_s
{
    NRChroma_PARAM_t stParaAPI;
};

typedef struct NRChroma_MANUAL_ATTR_s NRChroma_MANUAL_ATTR_t;

struct NRChroma_AUTO_ATTR_s
{
    NRChroma_PARAM_t stParaAPI[16];
};

typedef struct NRChroma_AUTO_ATTR_s NRChroma_AUTO_ATTR_t;

struct MI_ISP_IQ_NRChroma_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    NRChroma_AUTO_ATTR_t stAuto;
    NRChroma_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_NRChroma_TYPE_s MI_ISP_IQ_NRChroma_TYPE_t;

struct NRChroma_Adv_PARAM_s
{
    MI_U8 u8StrengthByY[8];
    MI_U8 u8StrengthByYEdge[8];
    MI_U8 u8StrengthByCEdge[8];
    MI_U8 u8MaxStrength;
    MI_U8 u8StrengthByMot[16];
    MI_U8 u8MotionClip;
    MI_U8 u8MotionColorReduce;
    MI_U8 u8MotionColorRecover;
    MI_U8 u8PreStrength;
};

typedef struct NRChroma_Adv_PARAM_s NRChroma_Adv_PARAM_t;

struct NRChroma_Adv_MANUAL_ATTR_s
{
    NRChroma_Adv_PARAM_t stParaAPI;
};

typedef struct NRChroma_Adv_MANUAL_ATTR_s NRChroma_Adv_MANUAL_ATTR_t;

struct NRChroma_Adv_AUTO_ATTR_s
{
    NRChroma_Adv_PARAM_t stParaAPI[16];
};

typedef struct NRChroma_Adv_AUTO_ATTR_s NRChroma_Adv_AUTO_ATTR_t;

struct MI_ISP_IQ_NRChroma_Adv_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    NRChroma_Adv_AUTO_ATTR_t stAuto;
    NRChroma_Adv_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_NRChroma_Adv_TYPE_s MI_ISP_IQ_NRChroma_Adv_TYPE_t;

struct NRChroma_Pre_PARAM_s
{
    MI_ISP_BOOL_e bDbgEn;
    MI_U16 u16Strength;
    MI_U8 u8MotionEnhance[2];
    MI_U16 u16MaskGenTh;
    MI_U16 u16MeanFilterTh[2];
    MI_U16 u16MedianFilterTh[2];
    MI_U16 u16BlendTh;
    MI_U8 u8BlendGap;
};

typedef struct NRChroma_Pre_PARAM_s NRChroma_Pre_PARAM_t;

struct NRChroma_Pre_MANUAL_ATTR_s
{
    NRChroma_Pre_PARAM_t stParaAPI;
};

typedef struct NRChroma_Pre_MANUAL_ATTR_s NRChroma_Pre_MANUAL_ATTR_t;

struct NRChroma_Pre_AUTO_ATTR_s
{
    NRChroma_Pre_PARAM_t stParaAPI[16];
};

typedef struct NRChroma_Pre_AUTO_ATTR_s NRChroma_Pre_AUTO_ATTR_t;

struct MI_ISP_IQ_NRChroma_Pre_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    NRChroma_Pre_AUTO_ATTR_t stAuto;
    NRChroma_Pre_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_NRChroma_Pre_TYPE_s MI_ISP_IQ_NRChroma_Pre_TYPE_t;

struct SHARPNESS_PARAM_s
{
    MI_U8 u8SharpnessUD[3];
    MI_U8 u8SharpnessD[3];
    MI_U8 u8PreCorUD[3];
    MI_U8 u8PreCorD[3];
    MI_U16 u16MidRatioUDByMot[16];
    MI_U16 u16HighRatioUDByMot[16];
    MI_U16 u16MidRatioDByMot[16];
    MI_U16 u16HighRatioDByMot[16];
    MI_U16 u16HighRatioUDByState[3];
    MI_U16 u16HighRatioDByState[3];
    MI_U8 u8DetailGainUDByMot[16];
    MI_U16 u16DirRatioByState[9];
    MI_U8 u8StdAdjByMot[16];
    MI_U8 u8StdAdjByY[9];
    MI_U8 u8GainByStd[7];
    MI_U8 u8CorByY[9];
    MI_U8 u8CorByMot[16];
    MI_U8 u8OverShootGain;
    MI_U8 u8UnderShootGain;
    MI_U8 u8SclByY[9];
    MI_U16 u16EdgeKillLut[7];
    MI_U16 u16OverShootLimit;
    MI_U16 u16UnderShootLimit;
    MI_U8 u8GainByMot[16];
};

typedef struct SHARPNESS_PARAM_s SHARPNESS_PARAM_t;

struct SHARPNESS_MANUAL_ATTR_s
{
    SHARPNESS_PARAM_t stParaAPI;
};

typedef struct SHARPNESS_MANUAL_ATTR_s SHARPNESS_MANUAL_ATTR_t;

struct SHARPNESS_AUTO_ATTR_s
{
    SHARPNESS_PARAM_t stParaAPI[16];
};

typedef struct SHARPNESS_AUTO_ATTR_s SHARPNESS_AUTO_ATTR_t;

struct MI_ISP_IQ_SHARPNESS_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    SHARPNESS_AUTO_ATTR_t stAuto;
    SHARPNESS_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_SHARPNESS_TYPE_s MI_ISP_IQ_SHARPNESS_TYPE_t;

struct SHARPNESS_EX_PARAM_s
{
    MI_ISP_BOOL_e bDbgEn;
    MI_U8 u8SmoNRFilterSel;
    MI_U16 u16SmoDiffThByY[8];
    MI_U8 u8SmoBlendByStd[7];
    MI_U8 u8SmoBlendByMot[16];
    MI_U8 u8SblLut[6];
    MI_U8 u8EdgeLabelSel;
    MI_U8 u8GainByStdSft[6];
    MI_U8 u8EdgeKillLutSft[6];
    MI_U8 u8StrengthByHue[24];
    MI_U8 u8StrengthBySat[2];
};

typedef struct SHARPNESS_EX_PARAM_s SHARPNESS_EX_PARAM_t;

struct SHARPNESS_EX_MANUAL_ATTR_s
{
    SHARPNESS_EX_PARAM_t stParaAPI;
};

typedef struct SHARPNESS_EX_MANUAL_ATTR_s SHARPNESS_EX_MANUAL_ATTR_t;

struct SHARPNESS_EX_AUTO_ATTR_s
{
    SHARPNESS_EX_PARAM_t stParaAPI[16];
};

typedef struct SHARPNESS_EX_AUTO_ATTR_s SHARPNESS_EX_AUTO_ATTR_t;

struct MI_ISP_IQ_SHARPNESS_EX_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    SHARPNESS_EX_AUTO_ATTR_t stAuto;
    SHARPNESS_EX_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_SHARPNESS_EX_TYPE_s MI_ISP_IQ_SHARPNESS_EX_TYPE_t;

struct CROSSTALK_PARAM_s
{
    MI_U8 u8Strength;
    MI_U8 u8StrengthByY[15];
    MI_U8 u8Threshold;
    MI_U16 u16Offset;
};

typedef struct CROSSTALK_PARAM_s CROSSTALK_PARAM_t;

struct CROSSTALK_MANUAL_ATTR_s
{
    CROSSTALK_PARAM_t stParaAPI;
};

typedef struct CROSSTALK_MANUAL_ATTR_s CROSSTALK_MANUAL_ATTR_t;

struct CROSSTALK_AUTO_ATTR_s
{
    CROSSTALK_PARAM_t stParaAPI[16];
};

typedef struct CROSSTALK_AUTO_ATTR_s CROSSTALK_AUTO_ATTR_t;

struct MI_ISP_IQ_CROSSTALK_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    CROSSTALK_AUTO_ATTR_t stAuto;
    CROSSTALK_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_CROSSTALK_TYPE_s MI_ISP_IQ_CROSSTALK_TYPE_t;

struct OBC_PARAM_s
{
    MI_U16 u16ValR;
    MI_U16 u16ValGr;
    MI_U16 u16ValGb;
    MI_U16 u16ValB;
};

typedef struct OBC_PARAM_s OBC_PARAM_t;

struct OBC_MANUAL_ATTR_s
{
    OBC_PARAM_t stParaAPI;
};

typedef struct OBC_MANUAL_ATTR_s OBC_MANUAL_ATTR_t;

struct OBC_AUTO_ATTR_s
{
    OBC_PARAM_t stParaAPI[16];
};

typedef struct OBC_AUTO_ATTR_s OBC_AUTO_ATTR_t;

struct MI_ISP_IQ_OBC_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    OBC_AUTO_ATTR_t stAuto;
    OBC_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_OBC_TYPE_s MI_ISP_IQ_OBC_TYPE_t;

struct WDR_PARAM_s
{
    MI_U8 u8BoxNum;
    MI_ISP_BOOL_e bAutoDetailEnhance;
    MI_U8 u8ManualDetailEnhance;
    MI_U8 u8GlobalDarkToneEnhance;
    MI_U8 u8WDRStrByY[33];
    MI_U8 u8Strength;
    MI_U8 u8DarkLimit;
    MI_U8 u8BrightLimit;
    MI_U16 u16StrengthByOpsCnt[8];
    MI_U8 u8DeSatSrcSel;
    MI_U8 u8DeSatLut[33];
};

typedef struct WDR_PARAM_s WDR_PARAM_t;

struct WDR_MANUAL_ATTR_s
{
    WDR_PARAM_t stParaAPI;
};

typedef struct WDR_MANUAL_ATTR_s WDR_MANUAL_ATTR_t;

struct WDR_AUTO_ATTR_s
{
    WDR_PARAM_t stParaAPI[16];
};

typedef struct WDR_AUTO_ATTR_s WDR_AUTO_ATTR_t;

struct MI_ISP_IQ_WDR_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    WDR_AUTO_ATTR_t stAuto;
    WDR_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_WDR_TYPE_s MI_ISP_IQ_WDR_TYPE_t;

struct WDRCurveFull_PARAM_s
{
    MI_U8 u8GlobalToneSft[31];
    MI_U16 u16GlobalToneLut[32];
    MI_U16 u16Curve1[33];
    MI_U16 u16Curve2[33];
};

typedef struct WDRCurveFull_PARAM_s WDRCurveFull_PARAM_t;

struct WDRCurveFull_MANUAL_ATTR_s
{
    WDRCurveFull_PARAM_t stParaAPI;
};

typedef struct WDRCurveFull_MANUAL_ATTR_s WDRCurveFull_MANUAL_ATTR_t;

struct WDRCurveFull_AUTO_ATTR_s
{
    WDRCurveFull_PARAM_t stParaAPI[16];
};

typedef struct WDRCurveFull_AUTO_ATTR_s WDRCurveFull_AUTO_ATTR_t;

struct MI_ISP_IQ_WDRCurveFull_TYPE_s
{
    MI_ISP_BOOL_e bEnable[3];
    MI_ISP_OP_TYPE_e enOpType[3];
    WDRCurveFull_AUTO_ATTR_t stAuto;
    WDRCurveFull_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_WDRCurveFull_TYPE_s MI_ISP_IQ_WDRCurveFull_TYPE_t;

struct MI_ISP_IQ_WDRCurveAdv_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
};

typedef struct MI_ISP_IQ_WDRCurveAdv_TYPE_s MI_ISP_IQ_WDRCurveAdv_TYPE_t;

struct DYNAMIC_DP_PARAM_s
{
    MI_ISP_BOOL_e bHotPixEn;
    MI_U16 u16HotPixCompSlpoe;
    MI_ISP_BOOL_e bDarkPixEn;
    MI_U16 u16DarkPixCompSlpoe;
    MI_U16 u16DPCTH;
    MI_ISP_BOOL_e bBlendEn;
    MI_U16 u16DiffLut[6];
    MI_U16 u16YLut[6];
};

typedef struct DYNAMIC_DP_PARAM_s DYNAMIC_DP_PARAM_t;

struct DYNAMIC_DP_MANUAL_ATTR_s
{
    DYNAMIC_DP_PARAM_t stParaAPI;
};

typedef struct DYNAMIC_DP_MANUAL_ATTR_s DYNAMIC_DP_MANUAL_ATTR_t;

struct DYNAMIC_DP_AUTO_ATTR_s
{
    DYNAMIC_DP_PARAM_t stParaAPI[16];
};

typedef struct DYNAMIC_DP_AUTO_ATTR_s DYNAMIC_DP_AUTO_ATTR_t;

struct MI_ISP_IQ_DYNAMIC_DP_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    DYNAMIC_DP_AUTO_ATTR_t stAuto;
    DYNAMIC_DP_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_DYNAMIC_DP_TYPE_s MI_ISP_IQ_DYNAMIC_DP_TYPE_t;

struct DYNAMIC_DP_CLUSTER_ATTR_S
{
    MI_ISP_BOOL_e bEdgeMode;
    MI_U16 u16NeiDeltaTh;
    MI_U8 u8NeiSmooth;
    MI_ISP_BOOL_e bSortEn;
    MI_ISP_BOOL_e bSortRGGBEn[4];
    MI_ISP_BOOL_e bSort1x3ModeEn;
    MI_U16 u16SortLumTblL[6];
    MI_U16 u16SortLumTblD[6];
    MI_U16 u16SortLumTblS[6];
};

typedef struct DYNAMIC_DP_CLUSTER_ATTR_S DYNAMIC_DP_CLUSTER_ATTR_S;

typedef struct
{
    DYNAMIC_DP_CLUSTER_ATTR_S stParaAPI;
} DYNAMIC_DP_CLUSTER_MANUAL_ATTR_S;

typedef struct
{
    DYNAMIC_DP_CLUSTER_ATTR_S stParaAPI[16];
} DYNAMIC_DP_CLUSTER_AUTO_ATTR_S;

struct MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    DYNAMIC_DP_CLUSTER_AUTO_ATTR_S stAuto;
    DYNAMIC_DP_CLUSTER_MANUAL_ATTR_S stManual;
};

typedef struct MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_s MI_ISP_IQ_DYNAMIC_DP_CLUSTER_TYPE_t;

struct HSV_PARAM_s
{
    MI_S16 s16HueLut[24];
    MI_U16 u16SatLut[24];
    MI_S16 s16HueLut_ByIso[24];
    MI_U16 u16SatLut_ByIso[24];
    MI_S16 s16HueLut_ForUnitCCM[24];
    MI_U16 u16SatLut_ForUnitCCM[24];
    MI_U8 u8GlobalSat;
};

typedef struct HSV_PARAM_s HSV_PARAM_t;

struct HSV_MANUAL_ATTR_s
{
    HSV_PARAM_t stParaAPI;
};

typedef struct HSV_MANUAL_ATTR_s HSV_MANUAL_ATTR_t;

struct HSV_AUTO_ATTR_s
{
    HSV_PARAM_t stParaAPI[16];
};

typedef struct HSV_AUTO_ATTR_s HSV_AUTO_ATTR_t;

struct MI_ISP_IQ_HSV_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    HSV_AUTO_ATTR_t stAuto;
    HSV_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_HSV_TYPE_s MI_ISP_IQ_HSV_TYPE_t;

struct RGBIR_PARAM_s
{
    MI_U8 u8IrPosType;
    MI_ISP_BOOL_e bRemovelEn;
    MI_U16 u16Ratio_R[6];
    MI_U16 u16Ratio_G[6];
    MI_U16 u16Ratio_B[6];
};

typedef struct RGBIR_PARAM_s RGBIR_PARAM_t;

struct RGBIR_MANUAL_ATTR_s
{
    RGBIR_PARAM_t stParaAPI;
};

typedef struct RGBIR_MANUAL_ATTR_s RGBIR_MANUAL_ATTR_t;

struct RGBIR_AUTO_ATTR_s
{
    RGBIR_PARAM_t stParaAPI[16];
};

typedef struct RGBIR_AUTO_ATTR_s RGBIR_AUTO_ATTR_t;

struct MI_ISP_IQ_RGBIR_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    RGBIR_AUTO_ATTR_t stAuto;
    RGBIR_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_RGBIR_TYPE_s MI_ISP_IQ_RGBIR_TYPE_t;

struct MI_ISP_IQ_FPN_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
};

typedef struct MI_ISP_IQ_FPN_TYPE_s MI_ISP_IQ_FPN_TYPE_t;

struct PFC_PARAM_s
{
    MI_U8 u8Strength;
    MI_U8 u8UStrength;
    MI_U8 u8VStrength;
    MI_U8 u8StrengthByY[8];
    MI_U8 u8FlatProtect;
    MI_U8 u8SatByY[2];
    MI_U8 u8SatSrcSel;
    MI_U8 u8StrengthByContrast[8];
};

typedef struct PFC_PARAM_s PFC_PARAM_t;

struct PFC_MANUAL_ATTR_s
{
    PFC_PARAM_t stParaAPI;
};

typedef struct PFC_MANUAL_ATTR_s PFC_MANUAL_ATTR_t;

struct PFC_AUTO_ATTR_s
{
    PFC_PARAM_t stParaAPI[16];
};

typedef struct PFC_AUTO_ATTR_s PFC_AUTO_ATTR_t;

struct MI_ISP_IQ_PFC_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    PFC_AUTO_ATTR_t stAuto;
    PFC_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_PFC_TYPE_s MI_ISP_IQ_PFC_TYPE_t;

struct PFC_EX_PARAM_s
{
    MI_ISP_BOOL_e bDbgEn;
    MI_ISP_BOOL_e bGSkipEn;
    MI_U8 u8SatMaskSel;
    MI_ISP_BOOL_e bSatAmpEn;
    MI_U8 u8StrengthByHue[12];
};

typedef struct PFC_EX_PARAM_s PFC_EX_PARAM_t;

struct PFC_EX_MANUAL_ATTR_s
{
    PFC_EX_PARAM_t stParaAPI;
};

typedef struct PFC_EX_MANUAL_ATTR_s PFC_EX_MANUAL_ATTR_t;

struct MI_ISP_IQ_PFC_EX_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    PFC_EX_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_PFC_EX_TYPE_s MI_ISP_IQ_PFC_EX_TYPE_t;

struct DEMOSAIC_PARAM_s
{
    MI_U8 u8DbgMode;
    MI_U8 u8IsoTh;
    MI_U8 u8GradientTh;
    MI_ISP_BOOL_e bSmoEn;
    MI_U8 u8SmoRange;
    MI_U8 u8SmoStrength;
    MI_ISP_BOOL_e bDtlEn;
    MI_ISP_BOOL_e bDtlBypassColorCheck;
    MI_U8 u8DtlColorRatio;
    MI_U8 u8DtlColorOft;
    MI_U8 u8DtlHScale;
    MI_U8 u8DtlMScale;
};

typedef struct DEMOSAIC_PARAM_s DEMOSAIC_PARAM_t;

struct DEMOSAIC_MANUAL_ATTR_s
{
    DEMOSAIC_PARAM_t stParaAPI;
};

typedef struct DEMOSAIC_MANUAL_ATTR_s DEMOSAIC_MANUAL_ATTR_t;

struct DEMOSAIC_AUTO_ATTR_s
{
    DEMOSAIC_PARAM_t stParaAPI[16];
};

typedef struct DEMOSAIC_AUTO_ATTR_s DEMOSAIC_AUTO_ATTR_t;

struct MI_ISP_IQ_DEMOSAIC_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    DEMOSAIC_AUTO_ATTR_t stAuto;
    DEMOSAIC_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_DEMOSAIC_TYPE_s MI_ISP_IQ_DEMOSAIC_TYPE_t;

struct COLORTRANS_PARAM_s
{
    MI_U16 u16Y_OFST;
    MI_U16 u16U_OFST;
    MI_U16 u16V_OFST;
    MI_U16 u16Matrix[9];
};

typedef struct COLORTRANS_PARAM_s COLORTRANS_PARAM_t;

struct COLORTRANS_MANUAL_ATTR_s
{
    COLORTRANS_PARAM_t stParaAPI;
};

typedef struct COLORTRANS_MANUAL_ATTR_s COLORTRANS_MANUAL_ATTR_t;

struct MI_ISP_IQ_COLORTRANS_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    COLORTRANS_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_COLORTRANS_TYPE_s MI_ISP_IQ_COLORTRANS_TYPE_t;

struct HDR_PARAM_s
{
    MI_ISP_BOOL_e bNrEn;
    MI_U16 u16YwtTh1;
    MI_U16 u16YwtTh2;
    MI_U16 u16NoiseLevel[16];
    MI_U16 u16MotionTh;
    MI_U16 u16MotionAdjLut[7];
};

typedef struct HDR_PARAM_s HDR_PARAM_t;

struct HDR_MANUAL_ATTR_s
{
    HDR_PARAM_t stParaAPI;
};

typedef struct HDR_MANUAL_ATTR_s HDR_MANUAL_ATTR_t;

struct HDR_AUTO_ATTR_s
{
    HDR_PARAM_t stParaAPI[16];
};

typedef struct HDR_AUTO_ATTR_s HDR_AUTO_ATTR_t;

struct MI_ISP_IQ_HDR_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    HDR_AUTO_ATTR_t stAuto;
    HDR_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_HDR_TYPE_s MI_ISP_IQ_HDR_TYPE_t;

struct HDR_EX_PARAM_s
{
    MI_ISP_BOOL_e bDbgEn;
    MI_U16 u16SensorExpRatio;
    MI_ISP_BOOL_e bDynRatioEn;
    MI_U8 u8DynRatioSrcSel;
    MI_U8 u8YSrcSel;
    MI_U8 u8NoiseLevelSrcSel;
    MI_U8 u8MotionMaxVal;
    MI_U16 u16MotionLumaTh;
    MI_U8 u8MotionAdjSft[6];
};

typedef struct HDR_EX_PARAM_s HDR_EX_PARAM_t;

struct HDR_EX_MANUAL_ATTR_s
{
    HDR_EX_PARAM_t stParaAPI;
};

typedef struct HDR_EX_MANUAL_ATTR_s HDR_EX_MANUAL_ATTR_t;

struct MI_ISP_IQ_HDR_EX_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    HDR_EX_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_HDR_EX_TYPE_s MI_ISP_IQ_HDR_EX_TYPE_t;

typedef enum
{
    eEFFECT_Vivid = 0,
    eEFFECT_Pale = 1,
    eEFFECT_Sepia = 2,
    eEFFECT_BlackWhite = 3,
    eEFFECT_Emboss = 4,
    eEFFECT_Negative = 5,
    eEFFECT_Sketch = 6,
    eEFFECT_Oil = 7,
    eEFFECT_MAX = 8,
} MI_ISP_IQ_EFFECT_e;

struct MI_ISP_IQ_EFFECT_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_IQ_EFFECT_e eStyle;
    MI_U8 u8Level;
};

typedef struct MI_ISP_IQ_EFFECT_TYPE_s MI_ISP_IQ_EFFECT_TYPE_t;

struct MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
};

typedef struct MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_s MI_ISP_IQ_SYS_MCNR_MEMORY_TYPE_t;

struct MI_ISP_IQ_LSC_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_U16 u16CenterX;
    MI_U16 u16CenterY;
    MI_U16 u16RateX;
    MI_U16 u16RateY;
    MI_U8 u8Shift;
    MI_U16 u16RGainTable[96];
    MI_U16 u16GGainTable[96];
    MI_U16 u16BGainTable[96];
};

typedef struct MI_ISP_IQ_LSC_TYPE_s MI_ISP_IQ_LSC_TYPE_t;

struct MI_ISP_IQ_LSC_CTRL_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_U8 u8RRatioByCct[3];
    MI_U8 u8GRatioByCct[3];
    MI_U8 u8BRatioByCct[3];
    MI_INTP_LUT_IQ RatioByBv;
};

typedef struct MI_ISP_IQ_LSC_CTRL_TYPE_s MI_ISP_IQ_LSC_CTRL_TYPE_t;

struct MI_ISP_IQ_ALSC_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_U8 u8GridX;
    MI_U8 u8GridY;
    MI_U16 u16CCTthr[3];
    MI_U8 u8DeltaMode;
    MI_ISP_BOOL_e bDeltaModeAdvEn;
    MI_U8 u8DeltaLutX[26];
    MI_U8 u8DeltaLutY[26];
    MI_U16 u16TableR[3][459];
    MI_U16 u16TableG[3][459];
    MI_U16 u16TableB[3][459];
};

typedef struct MI_ISP_IQ_ALSC_TYPE_s MI_ISP_IQ_ALSC_TYPE_t;

struct MI_ISP_IQ_ALSC_CTRL_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_U8 u8RRatioByCct[3];
    MI_U8 u8GRatioByCct[3];
    MI_U8 u8BRatioByCct[3];
    MI_INTP_LUT_IQ RatioByBv;
};

typedef struct MI_ISP_IQ_ALSC_CTRL_TYPE_s MI_ISP_IQ_ALSC_CTRL_TYPE_t;

struct MI_ISP_IQ_ALSC_ADJ_s
{
    MI_ISP_BOOL_e bEnable;
    MI_U16 u16ComplexTH;
    MI_U16 u16MaxAdjustR;
    MI_U16 u16MinAdjustR;
    MI_U16 u16MaxAdjustB;
    MI_U16 u16MinAdjustB;
    MI_U8 u8CheckRange;
    MI_U8 u8UniformLineTH;
    MI_U8 u8DebugLevel;
    MI_INTP_LUT_IQ GlobalStrengthByBv;
};

typedef struct MI_ISP_IQ_ALSC_ADJ_s MI_ISP_IQ_ALSC_ADJ_t;

typedef struct MI_ISP_IQ_ALSC_OFFSET_s
{
    MI_ISP_BOOL_e bEnable;
    MI_U16        u16OffsetX;
    MI_U16        u16OffsetY;
    MI_U16        u16Width;
    MI_U16        u16Height;
} MI_ISP_IQ_ALSC_OFFSET_t;

#define STITCH_COEFF_NUM 4

typedef struct STITCH_LPF_PARAM_s
{
    MI_U16 u16Coeff[STITCH_COEFF_NUM];
    MI_U8  u8EnCycleStitch;
} STITCH_LPF_PARAM_t;

typedef struct MI_ISP_IQ_STITCH_LPF_TYPE_s
{
    MI_ISP_BOOL_e      bEnable;
    STITCH_LPF_PARAM_t stParam;
} MI_ISP_IQ_STITCH_LPF_TYPE_t;

typedef struct MI_ISP_IQ_AwbAlign_s
{
    MI_ISP_BOOL_e bEnable;
    MI_U16        u16Rgain;
    MI_U16        u16Grgain;
    MI_U16        u16Gbgain;
    MI_U16        u16Bgain;
    MI_U32        u32YCompensate;
} MI_ISP_IQ_AwbAlign_t;

struct R2Y_PARAM_s
{
    MI_U16 u16Matrix[9];
    MI_U8 u8AddY16;
};

typedef struct R2Y_PARAM_s R2Y_PARAM_t;

struct R2Y_MANUAL_ATTR_s
{
    R2Y_PARAM_t stParaAPI;
};

typedef struct R2Y_MANUAL_ATTR_s R2Y_MANUAL_ATTR_t;

struct MI_ISP_IQ_R2Y_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    R2Y_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_R2Y_TYPE_s MI_ISP_IQ_R2Y_TYPE_t;

struct DUMMY_ATTR_s
{
    MI_S16 s16Dummy0[256];
    MI_S16 s16Dummy1[256];
    MI_S16 s16Dummy2[256];
    MI_S16 s16Dummy3;
    MI_S16 s16Dummy4;
};

typedef struct DUMMY_ATTR_s DUMMY_ATTR_t;

struct DUMMY_MANUAL_ATTR_s
{
    DUMMY_ATTR_t stParaAPI;
};

typedef struct DUMMY_MANUAL_ATTR_s DUMMY_MANUAL_ATTR_t;

struct DUMMY_AUTO_ATTR_s
{
    DUMMY_ATTR_t stParaAPI[16];
};

typedef struct DUMMY_AUTO_ATTR_s DUMMY_AUTO_ATTR_t;

struct MI_ISP_IQ_DUMMY_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    MI_ISP_BOOL_e bLogEn;
    DUMMY_AUTO_ATTR_t stAuto;
    DUMMY_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_DUMMY_TYPE_s MI_ISP_IQ_DUMMY_TYPE_t;

struct DUMMY_EX_ATTR_s
{
    MI_S16 s16DummyEx0[256];
    MI_S16 s16DummyEx1[256];
    MI_S16 s16DummyEx2[256];
    MI_S16 s16DummyEx3;
    MI_S16 s16DummyEx4;
};

typedef struct DUMMY_EX_ATTR_s DUMMY_EX_ATTR_t;

typedef struct
{
    DUMMY_EX_ATTR_t stParaAPI;
} DUMMY_EX_MANUAL_ATTR_S;

struct MI_ISP_IQ_DUMMY_EX_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_BOOL_e bLogEn;
    DUMMY_EX_MANUAL_ATTR_S stManual;
};

typedef struct MI_ISP_IQ_DUMMY_EX_TYPE_s MI_ISP_IQ_DUMMY_EX_TYPE_t;

struct IQ_VERSION_INFO_PARAM_s
{
    MI_U32 u32Vendor;
    MI_U32 u32Major;
    MI_U32 u32Minor;
};

typedef struct IQ_VERSION_INFO_PARAM_s IQ_VERSION_INFO_PARAM_t;

struct MI_ISP_IQ_VERSION_INFO_TYPE_s
{
    IQ_VERSION_INFO_PARAM_t stParaAPI;
};

typedef struct MI_ISP_IQ_VERSION_INFO_TYPE_s MI_ISP_IQ_VERSION_INFO_TYPE_t;

struct IQ_PARAM_INIT_INFO_PARAM_s
{
    MI_ISP_BOOL_e bFlag;
};

typedef struct IQ_PARAM_INIT_INFO_PARAM_s IQ_PARAM_INIT_INFO_PARAM_t;

struct MI_ISP_IQ_PARAM_INIT_INFO_TYPE_s
{
    IQ_PARAM_INIT_INFO_PARAM_t stParaAPI;
};

typedef struct MI_ISP_IQ_PARAM_INIT_INFO_TYPE_s MI_ISP_IQ_PARAM_INIT_INFO_TYPE_t;

struct FAST_MODE_PARAM_s
{
    MI_ISP_BOOL_e bFastMode;
};

typedef struct FAST_MODE_PARAM_s FAST_MODE_PARAM_t;

struct MI_ISP_IQ_FAST_MODE_TYPE_s
{
    FAST_MODE_PARAM_t stParaAPI;
};

typedef struct MI_ISP_IQ_FAST_MODE_TYPE_s MI_ISP_IQ_FAST_MODE_TYPE_t;

typedef enum
{
    SS_IQ_PARAM_MODE_NORMAL = 0,
    SS_IQ_PARAM_MODE_NIGHT = 1,
    SS_IQ_PARAM_MODE_MAX = 2,
} MI_ISP_IQ_PARAM_MODE_e;

struct MI_ISP_IQ_GAMMA_LUT_TYPE_s
{
    MI_U16 u16LutR[256];
    MI_U16 u16LutG[256];
    MI_U16 u16LutB[256];
};

typedef struct MI_ISP_IQ_GAMMA_LUT_TYPE_s MI_ISP_IQ_GAMMA_LUT_TYPE_t;

struct MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_U16 u16BTGamma[256];
    MI_U16 u16DTGamma[256];
};

typedef struct MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_s MI_ISP_IQ_ADAPTIVE_GAMMA_TYPE_t;

struct MI_ISP_IQ_OBC4Ch_TYPE_s
{
    MI_U16 u16OBC4Ch[4];
};

typedef struct MI_ISP_IQ_OBC4Ch_TYPE_s MI_ISP_IQ_OBC4Ch_TYPE_t;

struct TEMP_PARAM_s
{
    MI_S16 s16ObcOffset;
    MI_U8 u8DynamicDPRatio;
    MI_U8 u8CrosstalkRatio;
    MI_U8 u8NRDeSpikeRatio;
    MI_U8 u8NR3DRatio[2];
    MI_U8 u8NRLumaRatio;
    MI_U8 u8SharpnessRatio[2];
    MI_U8 u8SaturationRatio;
    MI_U8 u8ColorToneRatio[3];
};

typedef struct TEMP_PARAM_s TEMP_PARAM_t;

struct TEMP_MANUAL_ATTR_s
{
    TEMP_PARAM_t stParaAPI;
};

typedef struct TEMP_MANUAL_ATTR_s TEMP_MANUAL_ATTR_t;

struct TEMP_AUTO_ATTR_s
{
    TEMP_PARAM_t stParaAPI[16];
};

typedef struct TEMP_AUTO_ATTR_s TEMP_AUTO_ATTR_t;

struct MI_ISP_IQ_TEMP_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_U8 u8TemperatureLut[16];
    MI_ISP_OP_TYPE_e enOpType;
    TEMP_AUTO_ATTR_t stAuto;
    TEMP_MANUAL_ATTR_t stManual;
};

typedef struct MI_ISP_IQ_TEMP_TYPE_s MI_ISP_IQ_TEMP_TYPE_t;

struct MI_ISP_IQ_TEMP_INFO_TYPE_s
{
    MI_U8 u8Temperature;
};

typedef struct MI_ISP_IQ_TEMP_INFO_TYPE_s MI_ISP_IQ_TEMP_INFO_TYPE_t;

typedef enum
{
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

typedef enum
{
    SS_BYPASS_OFF = 0,
    SS_BYPASS_ON = 1,
    SS_BYPASS_MAX = 2,
} MI_ISP_BYPASS_MODE_e;

struct MI_ISP_API_BYPASS_TYPE_s
{
    MI_ISP_BYPASS_MODE_e bEnable;
    MI_ISP_API_ID_e eAPIIndex;
};

typedef struct MI_ISP_API_BYPASS_TYPE_s MI_ISP_API_BYPASS_TYPE_t;

#endif
