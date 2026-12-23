#ifndef _MI_ISP_IQ_DATATYPE_H_
#define _MI_ISP_IQ_DATATYPE_H_

#include "../inc/camalgo/iq_apiset.h"

typedef enum
{
    E_SS_CALI_ITEM_AWB = 0,
    E_SS_CALI_ITEM_OBC = 1,
    E_SS_CALI_ITEM_SDC = 2,
    E_SS_CALI_ITEM_ALSC = 3,
    E_SS_CALI_ITEM_LSC = 4,
    E_SS_CALI_ITEM_AWB_EX = 5,
    E_SS_CALI_ITEM_FPN = 6,
    E_SS_CALI_ITEM_NE = 7,
    E_SS_CALI_ITEM_MAX = 8,
} MI_ISP_IQ_CaliItem_e;

typedef enum
{
    E_SS_IQ_FALSE = 0,
    E_SS_IQ_TRUE = 1,
    E_SS_IQ_BOOL_MAX = 2,
} MI_ISP_IQ_Bool_e;

typedef enum
{
    E_SS_IQ_OP_TYP_AUTO = 0,
    E_SS_IQ_OP_TYP_MANUAL = 1,
    E_SS_IQ_OP_TYP_MODE_MAX = 2,
} MI_ISP_IQ_OpType_e;

typedef enum
{
    E_API20_AUTO = 0,
    E_API20_FPN = 1,
    E_API20_CCM = 2,
    E_API20_SAT = 3,
    E_API20_OBC = 4,
    E_API20_OBC_P1 = 5,
    E_API20_FCOLOR = 6,
    E_API20_CR = 7,
    E_API20_NR_DESPIKE = 8,
    E_API20_SHP = 9,
    E_API20_NR_3D = 10,
    E_API20_BRI = 11,
    E_API20_LIG = 12,
    E_API20_CST = 13,
    E_API20_GMA = 14,
    E_API20_CTG = 15,
    E_API20_NR_NLM = 16,
    E_API20_DEFOG = 17,
    E_API20_DRC = 18,
    E_API20_DPC = 19,
    E_API20_HSV = 20,
    E_API20_WDR_LOC = 21,
    E_API20_RGBIR = 22,
    E_API20_YUVGMA = 23,
    E_API20_HDR16TO12 = 24,
    E_API20_COLORTRANS = 25,
    E_API20_HDR = 26,
    E_API20_EFFECT = 27,
    E_API20_PFC = 28,
    E_API20_SIIR = 29,
    E_API20_DM = 30,
    E_API20_NR_3D_P1 = 31,
    E_API20_WDR_CURVE_ADV = 32,
    E_API20_MXNR = 33,
    E_API20_R2Y = 34,
    E_API20_LSC = 35,
    E_API20_LSC_CTRL = 36,
    E_API20_ALSC = 37,
    E_API20_ALSC_CTRL = 38,
    E_API20_DPC_CLUSTER = 39,
    E_API20_PFC_EX = 40,
    E_API20_HDR_EX = 41,
    E_API20_SHP_EX = 42,
    E_API20_NR_3D_EX = 43,
    E_API20_GNR = 44,
    E_API20_DUMMY = 45,
    E_API20_DUMMY_EX = 46,
    E_API20_WDR_CURVE_FULL = 47,
    E_API20_ADAPTIVE_GMA = 48,
    E_API20_XNR = 49,
    E_API20_TEMP = 50,
    E_API20_TEMP_INFO = 51,
    E_API20_CSA = 52,
    E_API20_WDR_LCE = 53,
    E_API20_WDR_NR = 54,
    E_API20_YCLPF = 55,
    E_API20_DARKSHADING = 56,
    E_API20_WDR_LTM = 57,
    E_API20_COLORTRANS_EX = 58,
    E_API20_ROI = 59,
    E_API20_FPN_CTRL = 60,
    E_API20_ALSC_REL = 61,
    E_API20_ALSC_ADJ = 62,
    E_API20_MAX = 63,
} MI_ISP_IQ_ApiId_e;

typedef struct
{
    MI_U16 u16NumOfPoints;
    MI_S32 s32Y[16];
    MI_S32 s32X[16];
} MI_ISP_IQ_IntpLut_t;

struct MI_ISP_IQ_ColorToGrayType_s
{
    MI_ISP_IQ_Bool_e bEnable;
};

typedef struct MI_ISP_IQ_ColorToGrayType_s MI_ISP_IQ_ColorToGrayType_t;

struct MI_ISP_IQ_LevelBaseParam_s
{
    MI_U32 u32Lev;
};

typedef struct MI_ISP_IQ_LevelBaseParam_s MI_ISP_IQ_LevelBaseParam_t;

struct MI_ISP_IQ_LightnessManualAttr_s
{
    MI_ISP_IQ_LevelBaseParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_LightnessManualAttr_s MI_ISP_IQ_LightnessManualAttr_t;

struct MI_ISP_IQ_LightnessAutoAttr_s
{
    MI_ISP_IQ_LevelBaseParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_LightnessAutoAttr_s MI_ISP_IQ_LightnessAutoAttr_t;

struct MI_ISP_IQ_LightnessType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_LightnessAutoAttr_t stAuto;
    MI_ISP_IQ_LightnessManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_LightnessType_s MI_ISP_IQ_LightnessType_t;

struct MI_ISP_IQ_ContrastManualAttr_s
{
    MI_ISP_IQ_LevelBaseParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_ContrastManualAttr_s MI_ISP_IQ_ContrastManualAttr_t;

struct MI_ISP_IQ_ContrastAutoAttr_s
{
    MI_ISP_IQ_LevelBaseParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_ContrastAutoAttr_s MI_ISP_IQ_ContrastAutoAttr_t;

struct MI_ISP_IQ_ContrastType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_ContrastAutoAttr_t stAuto;
    MI_ISP_IQ_ContrastManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_ContrastType_s MI_ISP_IQ_ContrastType_t;

struct MI_ISP_IQ_BrightnessManualAttr_s
{
    MI_ISP_IQ_LevelBaseParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_BrightnessManualAttr_s MI_ISP_IQ_BrightnessManualAttr_t;

struct MI_ISP_IQ_BrightnessAutoAttr_s
{
    MI_ISP_IQ_LevelBaseParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_BrightnessAutoAttr_s MI_ISP_IQ_BrightnessAutoAttr_t;

struct MI_ISP_IQ_BrightnessType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_BrightnessAutoAttr_t stAuto;
    MI_ISP_IQ_BrightnessManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_BrightnessType_s MI_ISP_IQ_BrightnessType_t;

struct MI_ISP_IQ_RgbGammaParam_s
{
    MI_U16 u16LutR[256];
    MI_U16 u16LutG[256];
    MI_U16 u16LutB[256];
};

typedef struct MI_ISP_IQ_RgbGammaParam_s MI_ISP_IQ_RgbGammaParam_t;

struct MI_ISP_IQ_RgbGammaManualAttr_s
{
    MI_ISP_IQ_RgbGammaParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_RgbGammaManualAttr_s MI_ISP_IQ_RgbGammaManualAttr_t;

struct MI_ISP_IQ_RgbGammaAutoAttr_s
{
    MI_ISP_IQ_RgbGammaParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_RgbGammaAutoAttr_s MI_ISP_IQ_RgbGammaAutoAttr_t;

struct MI_ISP_IQ_RgbGammaType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_RgbGammaAutoAttr_t stAuto;
    MI_ISP_IQ_RgbGammaManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_RgbGammaType_s MI_ISP_IQ_RgbGammaType_t;

struct MI_ISP_IQ_YuvGammaParam_s
{
    MI_U16 u16LutY[256];
    MI_U16 u16LutU[128];
    MI_U16 u16LutV[128];
};

typedef struct MI_ISP_IQ_YuvGammaParam_s MI_ISP_IQ_YuvGammaParam_t;

struct MI_ISP_IQ_YuvGammaManualAttr_s
{
    MI_ISP_IQ_YuvGammaParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_YuvGammaManualAttr_s MI_ISP_IQ_YuvGammaManualAttr_t;

struct MI_ISP_IQ_YuvGammaAutoAttr_s
{
    MI_ISP_IQ_YuvGammaParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_YuvGammaAutoAttr_s MI_ISP_IQ_YuvGammaAutoAttr_t;

struct MI_ISP_IQ_YuvGammaType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_YuvGammaAutoAttr_t stAuto;
    MI_ISP_IQ_YuvGammaManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_YuvGammaType_s MI_ISP_IQ_YuvGammaType_t;

struct MI_ISP_IQ_AdaptiveGammaType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_U16 u16BTGamma[256];
    MI_U16 u16DTGamma[256];
};

typedef struct MI_ISP_IQ_AdaptiveGammaType_s MI_ISP_IQ_AdaptiveGammaType_t;

struct MI_ISP_IQ_SaturationParam_s
{
    MI_U8 u8SatAllStr;
    MI_U8 u8SatByYSFTAdv[5];
    MI_U8 u8SatByYLUTAdv[6];
    MI_U8 u8SatBySSFTAdv[5];
    MI_U8 u8SatBySLUTAdv[6];
    MI_U8 u8SatCoring;
};

typedef struct MI_ISP_IQ_SaturationParam_s MI_ISP_IQ_SaturationParam_t;

struct MI_ISP_IQ_SaturationManualAttr_s
{
    MI_ISP_IQ_SaturationParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_SaturationManualAttr_s MI_ISP_IQ_SaturationManualAttr_t;

struct MI_ISP_IQ_SaturationAutoAttr_s
{
    MI_ISP_IQ_SaturationParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_SaturationAutoAttr_s MI_ISP_IQ_SaturationAutoAttr_t;

struct MI_ISP_IQ_SaturationType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_SaturationAutoAttr_t stAuto;
    MI_ISP_IQ_SaturationManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_SaturationType_s MI_ISP_IQ_SaturationType_t;

struct MI_ISP_IQ_DefogParam_s
{
    MI_U8 u8Strength;
};

typedef struct MI_ISP_IQ_DefogParam_s MI_ISP_IQ_DefogParam_t;

struct MI_ISP_IQ_DefogManualAttr_s
{
    MI_ISP_IQ_DefogParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_DefogManualAttr_s MI_ISP_IQ_DefogManualAttr_t;

struct MI_ISP_IQ_DefogAutoAttr_s
{
    MI_ISP_IQ_DefogParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_DefogAutoAttr_s MI_ISP_IQ_DefogAutoAttr_t;

struct MI_ISP_IQ_DefogType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_DefogAutoAttr_t stAuto;
    MI_ISP_IQ_DefogManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_DefogType_s MI_ISP_IQ_DefogType_t;

struct MI_ISP_IQ_RgbMatrixParam_s
{
    MI_U16 u16CCTthr;
    MI_U16 u16CCM[12];
    MI_U8 u8CCMSat;
};

typedef struct MI_ISP_IQ_RgbMatrixParam_s MI_ISP_IQ_RgbMatrixParam_t;

struct MI_ISP_IQ_RgbMatrixManualAttr_s
{
    MI_U16 u16CCM[12];
    MI_U8 u8CCMSat;
};

typedef struct MI_ISP_IQ_RgbMatrixManualAttr_s MI_ISP_IQ_RgbMatrixManualAttr_t;

struct MI_ISP_IQ_RgbMatrixAutoAttr_s
{
    MI_ISP_IQ_Bool_e bISOActEn;
    MI_ISP_IQ_RgbMatrixParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_RgbMatrixAutoAttr_s MI_ISP_IQ_RgbMatrixAutoAttr_t;

struct MI_ISP_IQ_RgbMatrixType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_RgbMatrixAutoAttr_t stAuto;
    MI_ISP_IQ_RgbMatrixManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_RgbMatrixType_s MI_ISP_IQ_RgbMatrixType_t;

struct MI_ISP_IQ_CcmInfoType_s
{
    MI_U16 u16CCM[12];
    MI_U16 u16CCT;
};

typedef struct MI_ISP_IQ_CcmInfoType_s MI_ISP_IQ_CcmInfoType_t;

struct MI_ISP_IQ_FalseColorParam_s
{
    MI_ISP_IQ_Bool_e bDbgEn;
    MI_U8 u8ColorSpaceSel;
    MI_U8 u8Preserve;
    MI_U8 u8Strength;
};

typedef struct MI_ISP_IQ_FalseColorParam_s MI_ISP_IQ_FalseColorParam_t;

struct MI_ISP_IQ_FalseColorManualAttr_s
{
    MI_ISP_IQ_FalseColorParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_FalseColorManualAttr_s MI_ISP_IQ_FalseColorManualAttr_t;

struct MI_ISP_IQ_FalseColorAutoAttr_s
{
    MI_ISP_IQ_FalseColorParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_FalseColorAutoAttr_s MI_ISP_IQ_FalseColorAutoAttr_t;

struct MI_ISP_IQ_FalseColorType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_FalseColorAutoAttr_t stAuto;
    MI_ISP_IQ_FalseColorManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_FalseColorType_s MI_ISP_IQ_FalseColorType_t;

struct MI_ISP_IQ_Nr3dParam_s
{
    MI_U8 u8TfStrY;
    MI_U8 u8TfStrC;
    MI_U8 u8MdThd;
    MI_U16 u16MdGain;
    MI_U16 u16MotEdgeRefineStr;
    MI_U8 u8MdThdByY[12];
    MI_U8 u8MdGainByY[12];
    MI_U8 u8M2SLut[16];
    MI_U8 u8M2SHistDelayByDiff[16];
    MI_U16 u16TfLut[16];
    MI_U8 u8MotShpBlendLut[16];
};

typedef struct MI_ISP_IQ_Nr3dParam_s MI_ISP_IQ_Nr3dParam_t;

struct MI_ISP_IQ_Nr3dManualAttr_s
{
    MI_ISP_IQ_Nr3dParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_Nr3dManualAttr_s MI_ISP_IQ_Nr3dManualAttr_t;

struct MI_ISP_IQ_Nr3dAutoAttr_s
{
    MI_ISP_IQ_Nr3dParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_Nr3dAutoAttr_s MI_ISP_IQ_Nr3dAutoAttr_t;

struct MI_ISP_IQ_Nr3dType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_Nr3dAutoAttr_t stAuto;
    MI_ISP_IQ_Nr3dManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_Nr3dType_s MI_ISP_IQ_Nr3dType_t;

struct MI_ISP_IQ_Nr3dExParam_s
{
    MI_ISP_IQ_Bool_e bDbgEn;
    MI_ISP_IQ_Bool_e bAREn;
    MI_U8 u8ARLumaTh[2];
    MI_U8 u8ARMotTh[2];
};

typedef struct MI_ISP_IQ_Nr3dExParam_s MI_ISP_IQ_Nr3dExParam_t;

struct MI_ISP_IQ_Nr3dExManualAttr_s
{
    MI_ISP_IQ_Nr3dExParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_Nr3dExManualAttr_s MI_ISP_IQ_Nr3dExManualAttr_t;

struct MI_ISP_IQ_Nr3dExType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_Nr3dExManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_Nr3dExType_s MI_ISP_IQ_Nr3dExType_t;

struct MI_ISP_IQ_Nr3dP1Type_s
{
    MI_ISP_IQ_Bool_e bEnable;
};

typedef struct MI_ISP_IQ_Nr3dP1Type_s MI_ISP_IQ_Nr3dP1Type_t;

struct MI_ISP_IQ_NrDespikeParam_s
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

typedef struct MI_ISP_IQ_NrDespikeParam_s MI_ISP_IQ_NrDespikeParam_t;

struct MI_ISP_IQ_NrDespikeManualAttr_s
{
    MI_ISP_IQ_NrDespikeParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_NrDespikeManualAttr_s MI_ISP_IQ_NrDespikeManualAttr_t;

struct MI_ISP_IQ_NrDespikeAutoAttr_s
{
    MI_ISP_IQ_NrDespikeParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_NrDespikeAutoAttr_s MI_ISP_IQ_NrDespikeAutoAttr_t;

struct MI_ISP_IQ_NrDespikeType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_NrDespikeAutoAttr_t stAuto;
    MI_ISP_IQ_NrDespikeManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_NrDespikeType_s MI_ISP_IQ_NrDespikeType_t;

struct MI_ISP_IQ_NrLumaAdvParam_s
{
    MI_U8 u8HotPixCnt;
    MI_U8 u8DarkPixCnt;
    MI_U8 u8HotPix[4];
    MI_U8 u8DarkPix[4];
    MI_U8 u8DbgMode;
    MI_U16 u16EdgeThByLuma[8];
    MI_U8 u8LumaSft[7];
    MI_U8 u8EdgeThByMot[16];
    MI_U8 u8EdgeThByMot1[16];
    MI_U8 u8SF1_str;
    MI_U8 u8SF2_str;
    MI_U8 u8SF3_KerStr;
    MI_U8 u8SF3_KerWei[16];
    MI_U8 u8SF3_StrByLuma[8];
    MI_U8 u8SF3_StrByMot[16];
    MI_U8 u8SF3_StrByHue[24];
    MI_U8 u8SF3_StrByHue_SatTh[2];
    MI_U8 u8SF3_StrByRadius_Sft[5];
    MI_U8 u8SF3_StrByRadius[6];
    MI_U8 u8SF4_KerStr;
    MI_U8 u8SF4_KerWei[16];
    MI_U8 u8SF4_StrByMot[16];
    MI_U16 u16Strength[2];
    MI_U8 u8StrengthByMot[16];
    MI_U8 u8StrengthByLuma[8];
};

typedef struct MI_ISP_IQ_NrLumaAdvParam_s MI_ISP_IQ_NrLumaAdvParam_t;

struct MI_ISP_IQ_NrLumaAdvManualAttr_s
{
    MI_ISP_IQ_NrLumaAdvParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_NrLumaAdvManualAttr_s MI_ISP_IQ_NrLumaAdvManualAttr_t;

struct MI_ISP_IQ_NrLumaAdvAutoAttr_s
{
    MI_ISP_IQ_NrLumaAdvParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_NrLumaAdvAutoAttr_s MI_ISP_IQ_NrLumaAdvAutoAttr_t;

struct MI_ISP_IQ_NrLumaAdvType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_NrLumaAdvAutoAttr_t stAuto;
    MI_ISP_IQ_NrLumaAdvManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_NrLumaAdvType_s MI_ISP_IQ_NrLumaAdvType_t;

struct MI_ISP_IQ_NrChromaParam_s
{
    MI_U8 u8MatchRatio;
    MI_U16 u16UvTh;
    MI_U16 u16StrengthByCEdge[6];
};

typedef struct MI_ISP_IQ_NrChromaParam_s MI_ISP_IQ_NrChromaParam_t;

struct MI_ISP_IQ_NrChromaManualAttr_s
{
    MI_ISP_IQ_NrChromaParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_NrChromaManualAttr_s MI_ISP_IQ_NrChromaManualAttr_t;

struct MI_ISP_IQ_NrChromaAutoAttr_s
{
    MI_ISP_IQ_NrChromaParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_NrChromaAutoAttr_s MI_ISP_IQ_NrChromaAutoAttr_t;

struct MI_ISP_IQ_NrChromaType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_NrChromaAutoAttr_t stAuto;
    MI_ISP_IQ_NrChromaManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_NrChromaType_s MI_ISP_IQ_NrChromaType_t;

struct MI_ISP_IQ_NrChromaAdvParam_s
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

typedef struct MI_ISP_IQ_NrChromaAdvParam_s MI_ISP_IQ_NrChromaAdvParam_t;

struct MI_ISP_IQ_NrChromaAdvManualAttr_s
{
    MI_ISP_IQ_NrChromaAdvParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_NrChromaAdvManualAttr_s MI_ISP_IQ_NrChromaAdvManualAttr_t;

struct MI_ISP_IQ_NrChromaAdvAutoAttr_s
{
    MI_ISP_IQ_NrChromaAdvParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_NrChromaAdvAutoAttr_s MI_ISP_IQ_NrChromaAdvAutoAttr_t;

struct MI_ISP_IQ_NrChromaAdvType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_NrChromaAdvAutoAttr_t stAuto;
    MI_ISP_IQ_NrChromaAdvManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_NrChromaAdvType_s MI_ISP_IQ_NrChromaAdvType_t;

struct MI_ISP_IQ_NrChromaPreParam_s
{
    MI_ISP_IQ_Bool_e bDbgEn;
    MI_U16 u16Strength;
    MI_U8 u8MotionEnhance[2];
    MI_U16 u16MaskGenTh;
    MI_U16 u16MeanFilterTh[2];
    MI_U16 u16MedianFilterTh[2];
    MI_U16 u16BlendTh;
    MI_U8 u8BlendGap;
};

typedef struct MI_ISP_IQ_NrChromaPreParam_s MI_ISP_IQ_NrChromaPreParam_t;

struct MI_ISP_IQ_NrChromaPreManualAttr_s
{
    MI_ISP_IQ_NrChromaPreParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_NrChromaPreManualAttr_s MI_ISP_IQ_NrChromaPreManualAttr_t;

struct MI_ISP_IQ_NrChromaPreAutoAttr_s
{
    MI_ISP_IQ_NrChromaPreParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_NrChromaPreAutoAttr_s MI_ISP_IQ_NrChromaPreAutoAttr_t;

struct MI_ISP_IQ_NrChromaPreType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_NrChromaPreAutoAttr_t stAuto;
    MI_ISP_IQ_NrChromaPreManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_NrChromaPreType_s MI_ISP_IQ_NrChromaPreType_t;

struct MI_ISP_IQ_SharpnessParam_s
{
    MI_U8 u8SharpnessUD[3];
    MI_U8 u8SharpnessD[3];
    MI_U8 u8PreCorUD[3];
    MI_U8 u8PreCorD[3];
    MI_U8 u8FilterSel;
    MI_U8 u8StateByGain[2];
    MI_U8 u8StateByOffset[2];
    MI_U8 u8StdvByY[9];
    MI_U8 u8StdvByMot[16];
    MI_U16 u16UDWeiByState[4];
    MI_U16 u16DWeiByState[4];
    MI_U16 u16UDWeiByMot[16];
    MI_U16 u16DWeiByMot[16];
    MI_U8 u8UDGainByStd[7];
    MI_U8 u8DGainByStd[7];
    MI_U16 u16UDEdgeKillLutUp[7];
    MI_U16 u16UDEdgeKillLutDown[7];
    MI_U16 u16DEdgeKillLutUp[7];
    MI_U16 u16DEdgeKillLutDown[7];
    MI_U16 u16DRatioByState[9];
    MI_U16 u16EdgeGain;
    MI_U8 u8GainByStd[7];
    MI_U8 u8GainByStdSft[6];
    MI_U8 u8CorByY[9];
    MI_U8 u8SclByY[9];
    MI_U8 u8GainByMot[16];
    MI_U8 u8DerRmNRCnt[2];
    MI_U8 u8DerOverShootGain[7];
    MI_U8 u8DerUnderShootGain[7];
    MI_U8 u8DerGainByMot[16];
    MI_U16 u16DerOverShootLimitByY[9];
    MI_U16 u16DerUnderShootLimitByY[9];
    MI_U8 u8StrengthByHue[24];
    MI_U8 u8StrengthBySat[2];
    MI_U8 u8BranchStrength;
    MI_U8 u8BranchGainByStd[7];
    MI_ISP_IQ_Bool_e bDbgEn;
};

typedef struct MI_ISP_IQ_SharpnessParam_s MI_ISP_IQ_SharpnessParam_t;

struct MI_ISP_IQ_SharpnessManualAttr_s
{
    MI_ISP_IQ_SharpnessParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_SharpnessManualAttr_s MI_ISP_IQ_SharpnessManualAttr_t;

struct MI_ISP_IQ_SharpnessAutoAttr_s
{
    MI_ISP_IQ_SharpnessParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_SharpnessAutoAttr_s MI_ISP_IQ_SharpnessAutoAttr_t;

struct MI_ISP_IQ_SharpnessType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_SharpnessAutoAttr_t stAuto;
    MI_ISP_IQ_SharpnessManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_SharpnessType_s MI_ISP_IQ_SharpnessType_t;

struct MI_ISP_IQ_SharpnessExParam_s
{
    MI_U8 u8Sharpness[2];
    MI_U8 u8PreCor[2];
    MI_U8 u8StateByGain;
    MI_U8 u8StateByOffset;
    MI_U8 u8StdvByY[9];
    MI_U8 u8StdvByMot[16];
    MI_U16 u16WeiByState[4];
    MI_U16 u16WeiByMot[16];
    MI_U16 u16EdgeGain;
    MI_U8 u8GainByStd[7];
    MI_U8 u8GainByStdSft[6];
    MI_U8 u8CorByY[9];
    MI_U8 u8SclByY[9];
    MI_U8 u8GainByMot[16];
    MI_U8 u8DerOverShootGain[7];
    MI_U8 u8DerUnderShootGain[7];
    MI_U8 u8DerGainByMot[16];
    MI_U16 u16DerOverShootLimitByY[9];
    MI_U16 u16DerUnderShootLimitByY[9];
    MI_U8 u8StrengthByHue[24];
    MI_U8 u8StrengthBySat[2];
    MI_ISP_IQ_Bool_e bDbgEn;
};

typedef struct MI_ISP_IQ_SharpnessExParam_s MI_ISP_IQ_SharpnessExParam_t;

struct MI_ISP_IQ_SharpnessExManualAttr_s
{
    MI_ISP_IQ_SharpnessExParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_SharpnessExManualAttr_s MI_ISP_IQ_SharpnessExManualAttr_t;

struct MI_ISP_IQ_SharpnessExAutoAttr_s
{
    MI_ISP_IQ_SharpnessExParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_SharpnessExAutoAttr_s MI_ISP_IQ_SharpnessExAutoAttr_t;

struct MI_ISP_IQ_SharpnessExType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_SharpnessExAutoAttr_t stAuto;
    MI_ISP_IQ_SharpnessExManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_SharpnessExType_s MI_ISP_IQ_SharpnessExType_t;

struct MI_ISP_IQ_DarkShadingParam_s
{
    MI_U16 u16Radius;
    MI_U8 u8SmoothBoundary;
};

typedef struct MI_ISP_IQ_DarkShadingParam_s MI_ISP_IQ_DarkShadingParam_t;

struct MI_ISP_IQ_DarkShadingManualAttr_s
{
    MI_ISP_IQ_DarkShadingParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_DarkShadingManualAttr_s MI_ISP_IQ_DarkShadingManualAttr_t;

struct MI_ISP_IQ_DarkShadingType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_DarkShadingManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_DarkShadingType_s MI_ISP_IQ_DarkShadingType_t;

struct MI_ISP_IQ_CrosstalkParam_s
{
    MI_U8 u8Strength;
    MI_U8 u8StrengthByY[15];
    MI_U8 u8Threshold;
    MI_U16 u16Offset;
};

typedef struct MI_ISP_IQ_CrosstalkParam_s MI_ISP_IQ_CrosstalkParam_t;

struct MI_ISP_IQ_CrosstalkManualAttr_s
{
    MI_ISP_IQ_CrosstalkParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_CrosstalkManualAttr_s MI_ISP_IQ_CrosstalkManualAttr_t;

struct MI_ISP_IQ_CrosstalkAutoAttr_s
{
    MI_ISP_IQ_CrosstalkParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_CrosstalkAutoAttr_s MI_ISP_IQ_CrosstalkAutoAttr_t;

struct MI_ISP_IQ_CrosstalkType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_CrosstalkAutoAttr_t stAuto;
    MI_ISP_IQ_CrosstalkManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_CrosstalkType_s MI_ISP_IQ_CrosstalkType_t;

struct MI_ISP_IQ_ObcParam_s
{
    MI_U16 u16ValR;
    MI_U16 u16ValGr;
    MI_U16 u16ValGb;
    MI_U16 u16ValB;
};

typedef struct MI_ISP_IQ_ObcParam_s MI_ISP_IQ_ObcParam_t;

struct MI_ISP_IQ_ObcManualAttr_s
{
    MI_ISP_IQ_ObcParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_ObcManualAttr_s MI_ISP_IQ_ObcManualAttr_t;

struct MI_ISP_IQ_ObcAutoAttr_s
{
    MI_ISP_IQ_ObcParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_ObcAutoAttr_s MI_ISP_IQ_ObcAutoAttr_t;

struct MI_ISP_IQ_ObcType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_ObcAutoAttr_t stAuto;
    MI_ISP_IQ_ObcManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_ObcType_s MI_ISP_IQ_ObcType_t;

struct MI_ISP_IQ_WdrParam_s
{
    MI_U8 u8GlobalDarkToneEnhance;
    MI_U8 u8WDRStrByY[33];
    MI_U8 u8Strength;
    MI_U8 u8DarkLimit;
    MI_U8 u8BrightLimit;
    MI_U8 u8DeSatSrcSel;
    MI_ISP_IQ_Bool_e bDeSatCrEn;
    MI_U8 u8DeSatCbLut[33];
    MI_U8 u8DeSatCrLut[33];
};

typedef struct MI_ISP_IQ_WdrParam_s MI_ISP_IQ_WdrParam_t;

struct MI_ISP_IQ_WdrManualAttr_s
{
    MI_ISP_IQ_WdrParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_WdrManualAttr_s MI_ISP_IQ_WdrManualAttr_t;

struct MI_ISP_IQ_WdrAutoAttr_s
{
    MI_ISP_IQ_WdrParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_WdrAutoAttr_s MI_ISP_IQ_WdrAutoAttr_t;

struct MI_ISP_IQ_WdrType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_WdrAutoAttr_t stAuto;
    MI_ISP_IQ_WdrManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_WdrType_s MI_ISP_IQ_WdrType_t;

struct MI_ISP_IQ_WdrLtmParam_s
{
    MI_U8 u8LocalStr;
    MI_U8 u8LevelStr;
    MI_U8 u8CoarseBoxNum;
    MI_U8 u8CoarseFltCoef;
    MI_U8 u8CoarseToneMapStr;
    MI_U8 u8FineBoxNum;
    MI_U8 u8FineFltCoef;
    MI_U8 u8FineToneMapStr;
};

typedef struct MI_ISP_IQ_WdrLtmParam_s MI_ISP_IQ_WdrLtmParam_t;

struct MI_ISP_IQ_WdrLtmManualAttr_s
{
    MI_ISP_IQ_WdrLtmParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_WdrLtmManualAttr_s MI_ISP_IQ_WdrLtmManualAttr_t;

struct MI_ISP_IQ_WdrLtmAutoAttr_s
{
    MI_ISP_IQ_WdrLtmParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_WdrLtmAutoAttr_s MI_ISP_IQ_WdrLtmAutoAttr_t;

struct MI_ISP_IQ_WdrLtmType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_WdrLtmAutoAttr_t stAuto;
    MI_ISP_IQ_WdrLtmManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_WdrLtmType_s MI_ISP_IQ_WdrLtmType_t;

struct MI_ISP_IQ_WdrNrParam_s
{
    MI_U8 u8Strength;
    MI_U16 u16NrThdScl;
    MI_U16 u16NrGainScl;
    MI_U8 u8NrSft[12];
    MI_U16 u16NrRThd[13];
    MI_U16 u16NrRGain[13];
    MI_U16 u16NrGThd[13];
    MI_U16 u16NrGGain[13];
    MI_U16 u16NrBThd[13];
    MI_U16 u16NrBGain[13];
    MI_U8 u8NrStrMot[16];
    MI_U8 u8NrNosMot[16];
    MI_U8 u8VNDSft[8];
    MI_U16 u16VNDThd[9];
    MI_U16 u16VNDGain[9];
    MI_ISP_IQ_Bool_e bVNDByPass;
};

typedef struct MI_ISP_IQ_WdrNrParam_s MI_ISP_IQ_WdrNrParam_t;

struct MI_ISP_IQ_WdrNrManualAttr_s
{
    MI_ISP_IQ_WdrNrParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_WdrNrManualAttr_s MI_ISP_IQ_WdrNrManualAttr_t;

struct MI_ISP_IQ_WdrNrAutoAttr_s
{
    MI_ISP_IQ_WdrNrParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_WdrNrAutoAttr_s MI_ISP_IQ_WdrNrAutoAttr_t;

struct MI_ISP_IQ_WdrNrType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_WdrNrAutoAttr_t stAuto;
    MI_ISP_IQ_WdrNrManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_WdrNrType_s MI_ISP_IQ_WdrNrType_t;

struct MI_ISP_IQ_WdrCurveFullParam_s
{
    MI_U8 u8GlobalToneSft[31];
    MI_U16 u16GlobalToneLut[32];
    MI_U16 u16Curve1[33];
    MI_U16 u16Curve2[33];
};

typedef struct MI_ISP_IQ_WdrCurveFullParam_s MI_ISP_IQ_WdrCurveFullParam_t;

struct MI_ISP_IQ_WdrCurveFullManualAttr_s
{
    MI_ISP_IQ_WdrCurveFullParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_WdrCurveFullManualAttr_s MI_ISP_IQ_WdrCurveFullManualAttr_t;

struct MI_ISP_IQ_WdrCurveFullAutoAttr_s
{
    MI_ISP_IQ_WdrCurveFullParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_WdrCurveFullAutoAttr_s MI_ISP_IQ_WdrCurveFullAutoAttr_t;

struct MI_ISP_IQ_WdrCurveFullType_s
{
    MI_ISP_IQ_Bool_e bEnable[3];
    MI_ISP_IQ_OpType_e enOpType[3];
    MI_ISP_IQ_WdrCurveFullAutoAttr_t stAuto;
    MI_ISP_IQ_WdrCurveFullManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_WdrCurveFullType_s MI_ISP_IQ_WdrCurveFullType_t;

struct MI_ISP_IQ_WdrCurveAdvType_s
{
    MI_ISP_IQ_Bool_e bEnable;
};

typedef struct MI_ISP_IQ_WdrCurveAdvType_s MI_ISP_IQ_WdrCurveAdvType_t;

struct MI_ISP_IQ_DynamicDpParam_s
{
    MI_ISP_IQ_Bool_e bHotPixEn;
    MI_U16 u16HotPixCompSlpoe;
    MI_ISP_IQ_Bool_e bDarkPixEn;
    MI_U16 u16DarkPixCompSlpoe;
    MI_U16 u16DPCTH;
    MI_ISP_IQ_Bool_e bBlendEn;
    MI_U16 u16DiffLut[6];
    MI_U16 u16YLut[6];
};

typedef struct MI_ISP_IQ_DynamicDpParam_s MI_ISP_IQ_DynamicDpParam_t;

struct MI_ISP_IQ_DynamicDpManualAttr_s
{
    MI_ISP_IQ_DynamicDpParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_DynamicDpManualAttr_s MI_ISP_IQ_DynamicDpManualAttr_t;

struct MI_ISP_IQ_DynamicDpAutoAttr_s
{
    MI_ISP_IQ_DynamicDpParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_DynamicDpAutoAttr_s MI_ISP_IQ_DynamicDpAutoAttr_t;

struct MI_ISP_IQ_DynamicDpType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_DynamicDpAutoAttr_t stAuto;
    MI_ISP_IQ_DynamicDpManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_DynamicDpType_s MI_ISP_IQ_DynamicDpType_t;

struct MI_ISP_IQ_DynamicDpClusterAttr_s
{
    MI_ISP_IQ_Bool_e bEdgeMode;
    MI_U16 u16NeiDeltaTh;
    MI_U8 u8NeiSmooth;
    MI_ISP_IQ_Bool_e bSortEn;
    MI_ISP_IQ_Bool_e bSortRGGBEn[4];
    MI_ISP_IQ_Bool_e bSort1x3ModeEn;
    MI_U16 u16SortLumTblL[6];
    MI_U16 u16SortLumTblD[6];
    MI_U16 u16SortLumTblS[6];
};

typedef struct MI_ISP_IQ_DynamicDpClusterAttr_s MI_ISP_IQ_DynamicDpClusterAttr_t;

struct MI_ISP_IQ_DynamicDpClusterManualAttr_s
{
    MI_ISP_IQ_DynamicDpClusterAttr_t stParaAPI;
};

typedef struct MI_ISP_IQ_DynamicDpClusterManualAttr_s MI_ISP_IQ_DynamicDpClusterManualAttr_t;

struct MI_ISP_IQ_DynamicDpClusterAutoAttr_s
{
    MI_ISP_IQ_DynamicDpClusterAttr_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_DynamicDpClusterAutoAttr_s MI_ISP_IQ_DynamicDpClusterAutoAttr_t;

struct MI_ISP_IQ_DynamicDpClusterType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_DynamicDpClusterAutoAttr_t stAuto;
    MI_ISP_IQ_DynamicDpClusterManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_DynamicDpClusterType_s MI_ISP_IQ_DynamicDpClusterType_t;

struct MI_ISP_IQ_HsvParam_s
{
    MI_S16 s16HueByHueLut[36];
    MI_U16 u16HueBySatLut[9];
    MI_U16 u16HueByYLut[9];
    MI_U16 u16SatByHueLut[36];
    MI_S16 s16SatBySatLut[9];
    MI_U16 u16SatByYLut[9];
    MI_S16 s16SatBySYLut[9];
    MI_S16 s16YByHueLut[36];
    MI_U16 u16YBySatLut[9];
    MI_U16 u16YByYLut[9];
    MI_S16 s16HueByHueLut_ByIso[36];
    MI_U16 u16HueBySatLut_ByIso[9];
    MI_U16 u16HueByYLut_ByIso[9];
    MI_U16 u16SatByHueLut_ByIso[36];
    MI_S16 s16SatBySatLut_ByIso[9];
    MI_U16 u16SatByYLut_ByIso[9];
    MI_S16 s16SatBySYLut_ByIso[9];
    MI_S16 s16YByHueLut_ByIso[36];
    MI_U16 u16YBySatLut_ByIso[9];
    MI_U16 u16YByYLut_ByIso[9];
    MI_ISP_IQ_Bool_e bVibranceEn;
    MI_U8 u8GrayProtectStrength;
    MI_U16 u16GrayProtectTh;
    MI_U8 u8DebugMode;
};

typedef struct MI_ISP_IQ_HsvParam_s MI_ISP_IQ_HsvParam_t;

struct MI_ISP_IQ_HsvManualAttr_s
{
    MI_ISP_IQ_HsvParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_HsvManualAttr_s MI_ISP_IQ_HsvManualAttr_t;

struct MI_ISP_IQ_HsvAutoAttr_s
{
    MI_ISP_IQ_HsvParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_HsvAutoAttr_s MI_ISP_IQ_HsvAutoAttr_t;

struct MI_ISP_IQ_HsvType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_HsvAutoAttr_t stAuto;
    MI_ISP_IQ_HsvManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_HsvType_s MI_ISP_IQ_HsvType_t;

struct MI_ISP_IQ_RgbirParam_s
{
    MI_U8 u8IrPosType;
    MI_ISP_IQ_Bool_e bRemovelEn;
    MI_U16 u16Ratio_R[6];
    MI_U16 u16Ratio_G[6];
    MI_U16 u16Ratio_B[6];
};

typedef struct MI_ISP_IQ_RgbirParam_s MI_ISP_IQ_RgbirParam_t;

struct MI_ISP_IQ_RgbirManualAttr_s
{
    MI_ISP_IQ_RgbirParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_RgbirManualAttr_s MI_ISP_IQ_RgbirManualAttr_t;

struct MI_ISP_IQ_RgbirAutoAttr_s
{
    MI_ISP_IQ_RgbirParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_RgbirAutoAttr_s MI_ISP_IQ_RgbirAutoAttr_t;

struct MI_ISP_IQ_RgbirType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_RgbirAutoAttr_t stAuto;
    MI_ISP_IQ_RgbirManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_RgbirType_s MI_ISP_IQ_RgbirType_t;

struct MI_ISP_IQ_FpnType_s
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
    MI_U8 u8Table[3840];
};

typedef struct MI_ISP_IQ_FpnType_s MI_ISP_IQ_FpnType_t;

struct MI_ISP_IQ_FpnCtrlParam_s
{
    MI_U32 u32Strength;
};

typedef struct MI_ISP_IQ_FpnCtrlParam_s MI_ISP_IQ_FpnCtrlParam_t;

struct MI_ISP_IQ_FpnCtrlManualAttr_s
{
    MI_ISP_IQ_FpnCtrlParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_FpnCtrlManualAttr_s MI_ISP_IQ_FpnCtrlManualAttr_t;

struct MI_ISP_IQ_FpnCtrlAutoAttr_s
{
    MI_ISP_IQ_FpnCtrlParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_FpnCtrlAutoAttr_s MI_ISP_IQ_FpnCtrlAutoAttr_t;

struct MI_ISP_IQ_FpnCtrlType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_FpnCtrlAutoAttr_t stAuto;
    MI_ISP_IQ_FpnCtrlManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_FpnCtrlType_s MI_ISP_IQ_FpnCtrlType_t;

struct MI_ISP_IQ_PfcParam_s
{
    MI_U8 u8Strength;
    MI_U8 u8UStrength;
    MI_U8 u8VStrength;
    MI_U8 u8StrengthByY[8];
    MI_U8 u8FlatProtect;
    MI_U8 u8SatByY[2];
    MI_U8 u8StrengthByContrast[8];
};

typedef struct MI_ISP_IQ_PfcParam_s MI_ISP_IQ_PfcParam_t;

struct MI_ISP_IQ_PfcManualAttr_s
{
    MI_ISP_IQ_PfcParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_PfcManualAttr_s MI_ISP_IQ_PfcManualAttr_t;

struct MI_ISP_IQ_PfcAutoAttr_s
{
    MI_ISP_IQ_PfcParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_PfcAutoAttr_s MI_ISP_IQ_PfcAutoAttr_t;

struct MI_ISP_IQ_PfcType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_PfcAutoAttr_t stAuto;
    MI_ISP_IQ_PfcManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_PfcType_s MI_ISP_IQ_PfcType_t;

struct MI_ISP_IQ_PfcExParam_s
{
    MI_ISP_IQ_Bool_e bDbgEn;
    MI_U8 u8SatMaskSel;
    MI_ISP_IQ_Bool_e bSatAmpEn;
    MI_U8 u8StrengthByHue[13];
};

typedef struct MI_ISP_IQ_PfcExParam_s MI_ISP_IQ_PfcExParam_t;

struct MI_ISP_IQ_PfcExManualAttr_s
{
    MI_ISP_IQ_PfcExParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_PfcExManualAttr_s MI_ISP_IQ_PfcExManualAttr_t;

struct MI_ISP_IQ_PfcExType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_PfcExManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_PfcExType_s MI_ISP_IQ_PfcExType_t;

struct MI_ISP_IQ_DemosaicParam_s
{
    MI_U8 u8DbgMode;
    MI_U8 u8IsoTh;
    MI_U8 u8GradientTh;
    MI_ISP_IQ_Bool_e bSmoEn;
    MI_U8 u8SmoRange;
    MI_U8 u8SmoStrength;
    MI_ISP_IQ_Bool_e bDtlEn;
    MI_ISP_IQ_Bool_e bDtlBypassColorCheck;
    MI_U8 u8DtlColorRatio;
    MI_U8 u8DtlColorOft;
    MI_U8 u8DtlHScale;
    MI_U8 u8DtlMScale;
};

typedef struct MI_ISP_IQ_DemosaicParam_s MI_ISP_IQ_DemosaicParam_t;

struct MI_ISP_IQ_DemosaicManualAttr_s
{
    MI_ISP_IQ_DemosaicParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_DemosaicManualAttr_s MI_ISP_IQ_DemosaicManualAttr_t;

struct MI_ISP_IQ_DemosaicAutoAttr_s
{
    MI_ISP_IQ_DemosaicParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_DemosaicAutoAttr_s MI_ISP_IQ_DemosaicAutoAttr_t;

struct MI_ISP_IQ_DemosaicType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_DemosaicAutoAttr_t stAuto;
    MI_ISP_IQ_DemosaicManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_DemosaicType_s MI_ISP_IQ_DemosaicType_t;

struct MI_ISP_IQ_ColorTransParam_s
{
    MI_U16 u16Y_OFST;
    MI_U16 u16U_OFST;
    MI_U16 u16V_OFST;
    MI_U16 u16Matrix[9];
};

typedef struct MI_ISP_IQ_ColorTransParam_s MI_ISP_IQ_ColorTransParam_t;

struct MI_ISP_IQ_ColorTransManualAttr_s
{
    MI_ISP_IQ_ColorTransParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_ColorTransManualAttr_s MI_ISP_IQ_ColorTransManualAttr_t;

struct MI_ISP_IQ_ColorTransType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_ColorTransManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_ColorTransType_s MI_ISP_IQ_ColorTransType_t;

struct MI_ISP_IQ_CTEx_s
{
    MI_U8 u8Type;
};

typedef struct MI_ISP_IQ_CTEx_s MI_ISP_IQ_CTEx_t;

struct MI_ISP_IQ_CTExManualAttr_s
{
    MI_ISP_IQ_CTEx_t stParaAPI;
};

typedef struct MI_ISP_IQ_CTExManualAttr_s MI_ISP_IQ_CTExManualAttr_t;

struct MI_ISP_IQ_CTExType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_CTExManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_CTExType_s MI_ISP_IQ_CTExType_t;

struct MI_ISP_IQ_HdrParam_s
{
    MI_U16 u16YwtTh1;
    MI_U16 u16YwtTh2;
    MI_U16 u16NoiseLevel[16];
    MI_U8 u8YSrcStr[2];
    MI_U8 u8NrStr;
    MI_U8 u8NrPreStr;
    MI_U16 u16NrYTh1;
    MI_U16 u16NrYTh2;
    MI_U8 u8NrYGain[7];
    MI_U8 u8NrYSft[6];
    MI_U8 u8NrKernelStr;
    MI_U8 u8NrKernelStrWei[32];
    MI_U8 u8MotAdjSft1[6];
    MI_U8 u8MoLuBlendSft[6];
    MI_U16 u16MotAdj1[7];
    MI_U16 u16MotAdj2[7];
    MI_U16 u16MotAdj3[7];
    MI_U16 u16MoLuBlendY[7];
};

typedef struct MI_ISP_IQ_HdrParam_s MI_ISP_IQ_HdrParam_t;

struct MI_ISP_IQ_HdrManualAttr_s
{
    MI_ISP_IQ_HdrParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_HdrManualAttr_s MI_ISP_IQ_HdrManualAttr_t;

struct MI_ISP_IQ_HdrAutoAttr_s
{
    MI_ISP_IQ_HdrParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_HdrAutoAttr_s MI_ISP_IQ_HdrAutoAttr_t;

struct MI_ISP_IQ_HdrType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_HdrAutoAttr_t stAuto;
    MI_ISP_IQ_HdrManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_HdrType_s MI_ISP_IQ_HdrType_t;

struct MI_ISP_IQ_HdrExParam_s
{
    MI_ISP_IQ_Bool_e bDbgEn;
    MI_ISP_IQ_Bool_e bDynRatioEn;
    MI_ISP_IQ_Bool_e bNrEn;
    MI_U16 u16SensorExpRatio;
    MI_U8 u8DynRatioSrcSel;
    MI_U8 u8YSrcSel;
    MI_U8 u8NoiseLevelSrcSel;
    MI_U8 u8MotMaxVal;
    MI_U8 u8MotAdjSft2[6];
};

typedef struct MI_ISP_IQ_HdrExParam_s MI_ISP_IQ_HdrExParam_t;

struct MI_ISP_IQ_HdrExManualAttr_s
{
    MI_ISP_IQ_HdrExParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_HdrExManualAttr_s MI_ISP_IQ_HdrExManualAttr_t;

struct MI_ISP_IQ_HdrExType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_HdrExManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_HdrExType_s MI_ISP_IQ_HdrExType_t;

typedef enum
{
    E_EFFECT_VIVID = 0,
    E_EFFECT_PALE = 1,
    E_EFFECT_SEPIA = 2,
    E_EFFECT_BLACK_WHITE = 3,
    E_EFFECT_EMBOSS = 4,
    E_EFFECT_NEGATIVE = 5,
    E_EFFECT_SKETCH = 6,
    E_EFFECT_OIL = 7,
    E_EFFECT_MAX = 8,
} MI_ISP_IQ_Effect_e;

struct MI_ISP_IQ_EffectType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_Effect_e eStyle;
    MI_U8 u8Level;
};

typedef struct MI_ISP_IQ_EffectType_s MI_ISP_IQ_EffectType_t;

struct MI_ISP_IQ_SysMcnrMemoryType_s
{
    MI_ISP_IQ_Bool_e bEnable;
};

typedef struct MI_ISP_IQ_SysMcnrMemoryType_s MI_ISP_IQ_SysMcnrMemoryType_t;

struct MI_ISP_IQ_LscType_s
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
};

typedef struct MI_ISP_IQ_LscType_s MI_ISP_IQ_LscType_t;

struct MI_ISP_IQ_LscCtrlType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_U8 u8RRatioByCct[3];
    MI_U8 u8GRatioByCct[3];
    MI_U8 u8BRatioByCct[3];
    MI_ISP_IQ_IntpLut_t RatioByBv;
};

typedef struct MI_ISP_IQ_LscCtrlType_s MI_ISP_IQ_LscCtrlType_t;

struct MI_ISP_IQ_AlscType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_U8 u8GridX;
    MI_U8 u8GridY;
    MI_U16 u16CCTthr[3];
    MI_U8 u8DeltaMode;
    MI_ISP_IQ_Bool_e bDeltaModeAdvEn;
    MI_U8 u8DeltaLutX[26];
    MI_U8 u8DeltaLutY[26];
    MI_U16 u16TableR[3][459];
    MI_U16 u16TableG[3][459];
    MI_U16 u16TableB[3][459];
};

typedef struct MI_ISP_IQ_AlscType_s MI_ISP_IQ_AlscType_t;

struct MI_ISP_IQ_AlscCtrlType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_U8 u8RRatioByCct[3];
    MI_U8 u8GRatioByCct[3];
    MI_U8 u8BRatioByCct[3];
    MI_ISP_IQ_IntpLut_t RatioByBv;
};

typedef struct MI_ISP_IQ_AlscCtrlType_s MI_ISP_IQ_AlscCtrlType_t;

struct MI_ISP_IQ_AlscRelType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_U8 u8Shift;
    MI_U16 u16CCTthr[3];
    MI_U16 u16RGainTable[512];
    MI_U16 u16GGainTable[512];
    MI_U16 u16BGainTable[512];
};

typedef struct MI_ISP_IQ_AlscRelType_s MI_ISP_IQ_AlscRelType_t;

struct MI_ISP_IQ_R2YParam_s
{
    MI_U16 u16Matrix[9];
    MI_U8 u8AddY16;
};

typedef struct MI_ISP_IQ_R2YParam_s MI_ISP_IQ_R2YParam_t;

struct MI_ISP_IQ_R2YManualAttr_s
{
    MI_ISP_IQ_R2YParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_R2YManualAttr_s MI_ISP_IQ_R2YManualAttr_t;

struct MI_ISP_IQ_R2YType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_R2YManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_R2YType_s MI_ISP_IQ_R2YType_t;

struct MI_ISP_IQ_DummyAttr_s
{
    MI_S16 s16Dummy0[256];
    MI_S16 s16Dummy1[256];
    MI_S16 s16Dummy2[256];
    MI_S16 s16Dummy3;
    MI_S16 s16Dummy4;
};

typedef struct MI_ISP_IQ_DummyAttr_s MI_ISP_IQ_DummyAttr_t;

struct MI_ISP_IQ_DummyManualAttr_s
{
    MI_ISP_IQ_DummyAttr_t stParaAPI;
};

typedef struct MI_ISP_IQ_DummyManualAttr_s MI_ISP_IQ_DummyManualAttr_t;

struct MI_ISP_IQ_DummyAutoAttr_s
{
    MI_ISP_IQ_DummyAttr_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_DummyAutoAttr_s MI_ISP_IQ_DummyAutoAttr_t;

struct MI_ISP_IQ_DummyType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_Bool_e bLogEn;
    MI_ISP_IQ_DummyAutoAttr_t stAuto;
    MI_ISP_IQ_DummyManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_DummyType_s MI_ISP_IQ_DummyType_t;

struct MI_ISP_IQ_DummyExAttr_s
{
    MI_S16 s16DummyEx0[256];
    MI_S16 s16DummyEx1[256];
    MI_S16 s16DummyEx2[256];
    MI_S16 s16DummyEx3;
    MI_S16 s16DummyEx4;
};

typedef struct MI_ISP_IQ_DummyExAttr_s MI_ISP_IQ_DummyExAttr_t;

struct MI_ISP_IQ_DummyExManualAttr_s
{
    MI_ISP_IQ_DummyExAttr_t stParaAPI;
};

typedef struct MI_ISP_IQ_DummyExManualAttr_s MI_ISP_IQ_DummyExManualAttr_t;

struct MI_ISP_IQ_DummyExType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_Bool_e bLogEn;
    MI_ISP_IQ_DummyExManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_DummyExType_s MI_ISP_IQ_DummyExType_t;

struct MI_ISP_IQ_ROIWinType_s
{
    MI_U16 u16StartX;
    MI_U16 u16StartY;
    MI_U16 u16Width;
    MI_U16 u16Height;
};

typedef struct MI_ISP_IQ_ROIWinType_s MI_ISP_IQ_ROIWinType_t;

struct MI_ISP_IQ_ROIType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_ROIWinType_t stROI[8];
    MI_U8 u8SharpStr[8];
    MI_U8 u8SharpEXStr[8];
    MI_U8 u8NRStr[8];
    MI_ISP_IQ_YuvGammaParam_t stYUVGamma;
};

typedef struct MI_ISP_IQ_ROIType_s MI_ISP_IQ_ROIType_t;

struct MI_ISP_IQ_TempParam_s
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

typedef struct MI_ISP_IQ_TempParam_s MI_ISP_IQ_TempParam_t;

struct MI_ISP_IQ_TempManualAttr_s
{
    MI_ISP_IQ_TempParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_TempManualAttr_s MI_ISP_IQ_TempManualAttr_t;

struct MI_ISP_IQ_TempAutoAttr_s
{
    MI_ISP_IQ_TempParam_t stParaAPI[16];
};

typedef struct MI_ISP_IQ_TempAutoAttr_s MI_ISP_IQ_TempAutoAttr_t;

struct MI_ISP_IQ_TempType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_U8 u8TemperatureLut[16];
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_TempAutoAttr_t stAuto;
    MI_ISP_IQ_TempManualAttr_t stManual;
};

typedef struct MI_ISP_IQ_TempType_s MI_ISP_IQ_TempType_t;

struct MI_ISP_IQ_TempInfoType_s
{
    MI_U8 u8Temperature;
};

typedef struct MI_ISP_IQ_TempInfoType_s MI_ISP_IQ_TempInfoType_t;

struct MI_ISP_IQ_ALSC_ADJ_s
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
};

typedef struct MI_ISP_IQ_ALSC_ADJ_s MI_ISP_IQ_ALSC_ADJ_t;

struct MI_ISP_IQ_CsaType_s
{
};

typedef struct MI_ISP_IQ_CsaType_s MI_ISP_IQ_CsaType_t;

struct MI_ISP_IQ_DaynightInfoType_s
{
    MI_ISP_IQ_Bool_e bD2N;
    MI_ISP_IQ_Bool_e bN2D;
    MI_U32 u32N2D_VsbLtScore;
};

typedef struct MI_ISP_IQ_DaynightInfoType_s MI_ISP_IQ_DaynightInfoType_t;

struct MI_ISP_IQ_DaynightDetectionType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_S32 s32D2N_BvThd;
    MI_U32 u32N2D_VsbLtScoreThd;
};

typedef struct MI_ISP_IQ_DaynightDetectionType_s MI_ISP_IQ_DaynightDetectionType_t;

struct MI_ISP_IQ_NrLumaType_s
{
};

typedef struct MI_ISP_IQ_NrLumaType_s MI_ISP_IQ_NrLumaType_t;

struct MI_ISP_IQ_YclpfType_s
{
};

typedef struct MI_ISP_IQ_YclpfType_s MI_ISP_IQ_YclpfType_t;

struct MI_ISP_IQ_WdrLceType_s
{
};

typedef struct MI_ISP_IQ_WdrLceType_s MI_ISP_IQ_WdrLceType_t;

struct MI_ISP_IQ_VersionInfoParam_s
{
    MI_U32 u32Vendor;
    MI_U32 u32Major;
    MI_U32 u32Minor;
};

typedef struct MI_ISP_IQ_VersionInfoParam_s MI_ISP_IQ_VersionInfoParam_t;

struct MI_ISP_IQ_VersionInfoType_s
{
    MI_ISP_IQ_VersionInfoParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_VersionInfoType_s MI_ISP_IQ_VersionInfoType_t;

struct MI_ISP_IQ_ParamInitInfoParam_s
{
    MI_ISP_IQ_Bool_e bFlag;
};

typedef struct MI_ISP_IQ_ParamInitInfoParam_s MI_ISP_IQ_ParamInitInfoParam_t;

struct MI_ISP_IQ_ParamInitInfoType_s
{
    MI_ISP_IQ_ParamInitInfoParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_ParamInitInfoType_s MI_ISP_IQ_ParamInitInfoType_t;

struct MI_ISP_IQ_FastModeParam_s
{
    MI_ISP_IQ_Bool_e bFastMode;
};

typedef struct MI_ISP_IQ_FastModeParam_s MI_ISP_IQ_FastModeParam_t;

struct MI_ISP_IQ_FastModeType_s
{
    MI_ISP_IQ_FastModeParam_t stParaAPI;
};

typedef struct MI_ISP_IQ_FastModeType_s MI_ISP_IQ_FastModeType_t;

typedef enum
{
    E_SS_IQ_PARAM_MODE_NORMAL = 0,
    E_SS_IQ_PARAM_MODE_NIGHT = 1,
    E_SS_IQ_PARAM_MODE_MAX = 2,
} MI_ISP_IQ_ParamMode_e;

struct MI_ISP_IQ_Obc4ChType_s
{
    MI_U16 u16OBC4Ch[4];
};

typedef struct MI_ISP_IQ_Obc4ChType_s MI_ISP_IQ_Obc4ChType_t;

typedef enum
{
    E_SS_IQ_INDEX_0 = 0,
    E_SS_IQ_INDEX_1 = 1,
    E_SS_IQ_INDEX_2 = 2,
    E_SS_IQ_INDEX_3 = 3,
    E_SS_IQ_INDEX_4 = 4,
    E_SS_IQ_INDEX_5 = 5,
    E_SS_IQ_INDEX_6 = 6,
    E_SS_IQ_INDEX_7 = 7,
    E_SS_IQ_INDEX_8 = 8,
    E_SS_IQ_INDEX_9 = 9,
    E_SS_IQ_INDEX_10 = 10,
    E_SS_IQ_INDEX_11 = 11,
    E_SS_IQ_INDEX_12 = 12,
    E_SS_IQ_INDEX_13 = 13,
    E_SS_IQ_INDEX_14 = 14,
    E_SS_IQ_INDEX_15 = 15,
    E_SS_IQ_INDEX_MAX = 16,
} MI_ISP_IQ_Index_e;

typedef enum
{
    E_SS_BYPASS_OFF = 0,
    E_SS_BYPASS_ON = 1,
    E_SS_BYPASS_MAX = 2,
} MI_ISP_IQ_BypassMode_e;

struct MI_ISP_IQ_ApiBypassType_s
{
    MI_ISP_IQ_BypassMode_e bEnable;
    MI_ISP_IQ_ApiId_e eAPIIndex;
};

typedef struct MI_ISP_IQ_ApiBypassType_s MI_ISP_IQ_ApiBypassType_t;

#endif
