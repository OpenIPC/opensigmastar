#ifndef _MI_ISP_IQ_DATATYPE_H_
#define _MI_ISP_IQ_DATATYPE_H_

#include "mi_common_datatype.h"

typedef enum
{
    E_SS_CALI_ITEM_AWB,
    E_SS_CALI_ITEM_OBC,
    E_SS_CALI_ITEM_SDC,
    E_SS_CALI_ITEM_ALSC,
    E_SS_CALI_ITEM_LSC,
    E_SS_CALI_ITEM_AWB_EX,
    E_SS_CALI_ITEM_FPN,
    E_SS_CALI_ITEM_NE,
    E_SS_CALI_ITEM_MAX,
} MI_ISP_IQ_CaliItem_e;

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
    E_API20_COLORTRANS_EX,
    E_API20_ROI,
    E_API20_FPN_CTRL,
    E_API20_ALSC_REL,
    E_API20_ALSC_ADJ,
    E_API20_MAX,
} MI_ISP_IQ_ApiId_e;

typedef struct
{
    MI_U16 u16NumOfPoints;
    MI_S32 s32Y[16];
    MI_S32 s32X[16];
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
    MI_ISP_IQ_LevelBaseParam_t stParaAPI[16];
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
    MI_ISP_IQ_LevelBaseParam_t stParaAPI[16];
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
    MI_ISP_IQ_LevelBaseParam_t stParaAPI[16];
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
    MI_U16 u16LutR[256];
    MI_U16 u16LutG[256];
    MI_U16 u16LutB[256];
} MI_ISP_IQ_RgbGammaParam_t;

typedef struct MI_ISP_IQ_RgbGammaManualAttr_s
{
    MI_ISP_IQ_RgbGammaParam_t stParaAPI;
} MI_ISP_IQ_RgbGammaManualAttr_t;

typedef struct MI_ISP_IQ_RgbGammaAutoAttr_s
{
    MI_ISP_IQ_RgbGammaParam_t stParaAPI[16];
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
    MI_U16 u16LutY[256];
    MI_U16 u16LutU[128];
    MI_U16 u16LutV[128];
} MI_ISP_IQ_YuvGammaParam_t;

typedef struct MI_ISP_IQ_YuvGammaManualAttr_s
{
    MI_ISP_IQ_YuvGammaParam_t stParaAPI;
} MI_ISP_IQ_YuvGammaManualAttr_t;

typedef struct MI_ISP_IQ_YuvGammaAutoAttr_s
{
    MI_ISP_IQ_YuvGammaParam_t stParaAPI[16];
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
    MI_U16 u16BTGamma[256];
    MI_U16 u16DTGamma[256];
} MI_ISP_IQ_AdaptiveGammaType_t;

typedef struct MI_ISP_IQ_SaturationParam_s
{
    MI_U8 u8SatAllStr;
    MI_U8 u8SatByYSFTAdv[5];
    MI_U8 u8SatByYLUTAdv[6];
    MI_U8 u8SatBySSFTAdv[5];
    MI_U8 u8SatBySLUTAdv[6];
    MI_U8 u8SatCoring;
} MI_ISP_IQ_SaturationParam_t;

typedef struct MI_ISP_IQ_SaturationManualAttr_s
{
    MI_ISP_IQ_SaturationParam_t stParaAPI;
} MI_ISP_IQ_SaturationManualAttr_t;

typedef struct MI_ISP_IQ_SaturationAutoAttr_s
{
    MI_ISP_IQ_SaturationParam_t stParaAPI[16];
} MI_ISP_IQ_SaturationAutoAttr_t;

typedef struct MI_ISP_IQ_SaturationType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_SaturationAutoAttr_t stAuto;
    MI_ISP_IQ_SaturationManualAttr_t stManual;
} MI_ISP_IQ_SaturationType_t;

typedef struct MI_ISP_IQ_DefogParam_s
{
    MI_U8 u8Strength;
} MI_ISP_IQ_DefogParam_t;

typedef struct MI_ISP_IQ_DefogManualAttr_s
{
    MI_ISP_IQ_DefogParam_t stParaAPI;
} MI_ISP_IQ_DefogManualAttr_t;

typedef struct MI_ISP_IQ_DefogAutoAttr_s
{
    MI_ISP_IQ_DefogParam_t stParaAPI[16];
} MI_ISP_IQ_DefogAutoAttr_t;

typedef struct MI_ISP_IQ_DefogType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_DefogAutoAttr_t stAuto;
    MI_ISP_IQ_DefogManualAttr_t stManual;
} MI_ISP_IQ_DefogType_t;

typedef struct MI_ISP_IQ_RgbMatrixParam_s
{
    MI_U16 u16CCTthr;
    MI_U16 u16CCM[12];
    MI_U8 u8CCMSat;
} MI_ISP_IQ_RgbMatrixParam_t;

typedef struct MI_ISP_IQ_RgbMatrixManualAttr_s
{
    MI_U16 u16CCM[12];
    MI_U8 u8CCMSat;
} MI_ISP_IQ_RgbMatrixManualAttr_t;

typedef struct MI_ISP_IQ_RgbMatrixAutoAttr_s
{
    MI_ISP_IQ_Bool_e bISOActEn;
    MI_ISP_IQ_RgbMatrixParam_t stParaAPI[16];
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
    MI_U16 u16CCM[12];
    MI_U16 u16CCT;
} MI_ISP_IQ_CcmInfoType_t;

typedef struct MI_ISP_IQ_FalseColorParam_s
{
    MI_ISP_IQ_Bool_e bDbgEn;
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
    MI_ISP_IQ_FalseColorParam_t stParaAPI[16];
} MI_ISP_IQ_FalseColorAutoAttr_t;

typedef struct MI_ISP_IQ_FalseColorType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_FalseColorAutoAttr_t stAuto;
    MI_ISP_IQ_FalseColorManualAttr_t stManual;
} MI_ISP_IQ_FalseColorType_t;

typedef struct MI_ISP_IQ_Nr3dParam_s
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
} MI_ISP_IQ_Nr3dParam_t;

typedef struct MI_ISP_IQ_Nr3dManualAttr_s
{
    MI_ISP_IQ_Nr3dParam_t stParaAPI;
} MI_ISP_IQ_Nr3dManualAttr_t;

typedef struct MI_ISP_IQ_Nr3dAutoAttr_s
{
    MI_ISP_IQ_Nr3dParam_t stParaAPI[16];
} MI_ISP_IQ_Nr3dAutoAttr_t;

typedef struct MI_ISP_IQ_Nr3dType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_Nr3dAutoAttr_t stAuto;
    MI_ISP_IQ_Nr3dManualAttr_t stManual;
} MI_ISP_IQ_Nr3dType_t;

typedef struct MI_ISP_IQ_Nr3dExParam_s
{
    MI_ISP_IQ_Bool_e bDbgEn;
    MI_ISP_IQ_Bool_e bAREn;
    MI_U8 u8ARLumaTh[2];
    MI_U8 u8ARMotTh[2];
} MI_ISP_IQ_Nr3dExParam_t;

typedef struct MI_ISP_IQ_Nr3dExManualAttr_s
{
    MI_ISP_IQ_Nr3dExParam_t stParaAPI;
} MI_ISP_IQ_Nr3dExManualAttr_t;

typedef struct MI_ISP_IQ_Nr3dExType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_Nr3dExManualAttr_t stManual;
} MI_ISP_IQ_Nr3dExType_t;

typedef struct MI_ISP_IQ_NrDespikeParam_s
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
} MI_ISP_IQ_NrDespikeParam_t;

typedef struct MI_ISP_IQ_NrDespikeManualAttr_s
{
    MI_ISP_IQ_NrDespikeParam_t stParaAPI;
} MI_ISP_IQ_NrDespikeManualAttr_t;

typedef struct MI_ISP_IQ_NrDespikeAutoAttr_s
{
    MI_ISP_IQ_NrDespikeParam_t stParaAPI[16];
} MI_ISP_IQ_NrDespikeAutoAttr_t;

typedef struct MI_ISP_IQ_NrDespikeType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_NrDespikeAutoAttr_t stAuto;
    MI_ISP_IQ_NrDespikeManualAttr_t stManual;
} MI_ISP_IQ_NrDespikeType_t;

typedef struct MI_ISP_IQ_NrLumaAdvParam_s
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
} MI_ISP_IQ_NrLumaAdvParam_t;

typedef struct MI_ISP_IQ_NrLumaAdvManualAttr_s
{
    MI_ISP_IQ_NrLumaAdvParam_t stParaAPI;
} MI_ISP_IQ_NrLumaAdvManualAttr_t;

typedef struct MI_ISP_IQ_NrLumaAdvAutoAttr_s
{
    MI_ISP_IQ_NrLumaAdvParam_t stParaAPI[16];
} MI_ISP_IQ_NrLumaAdvAutoAttr_t;

typedef struct MI_ISP_IQ_NrLumaAdvType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_NrLumaAdvAutoAttr_t stAuto;
    MI_ISP_IQ_NrLumaAdvManualAttr_t stManual;
} MI_ISP_IQ_NrLumaAdvType_t;

typedef struct MI_ISP_IQ_NrChromaParam_s
{
    MI_U8 u8MatchRatio;
    MI_U16 u16UvTh;
    MI_U16 u16StrengthByCEdge[6];
} MI_ISP_IQ_NrChromaParam_t;

typedef struct MI_ISP_IQ_NrChromaManualAttr_s
{
    MI_ISP_IQ_NrChromaParam_t stParaAPI;
} MI_ISP_IQ_NrChromaManualAttr_t;

typedef struct MI_ISP_IQ_NrChromaAutoAttr_s
{
    MI_ISP_IQ_NrChromaParam_t stParaAPI[16];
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
    MI_U8 u8StrengthByY[8];
    MI_U8 u8StrengthByYEdge[8];
    MI_U8 u8StrengthByCEdge[8];
    MI_U8 u8MaxStrength;
    MI_U8 u8StrengthByMot[16];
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
    MI_ISP_IQ_NrChromaAdvParam_t stParaAPI[16];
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
    MI_ISP_IQ_Bool_e bDbgEn;
    MI_U16 u16Strength;
    MI_U8 u8MotionEnhance[2];
    MI_U16 u16MaskGenTh;
    MI_U16 u16MeanFilterTh[2];
    MI_U16 u16MedianFilterTh[2];
    MI_U16 u16BlendTh;
    MI_U8 u8BlendGap;
} MI_ISP_IQ_NrChromaPreParam_t;

typedef struct MI_ISP_IQ_NrChromaPreManualAttr_s
{
    MI_ISP_IQ_NrChromaPreParam_t stParaAPI;
} MI_ISP_IQ_NrChromaPreManualAttr_t;

typedef struct MI_ISP_IQ_NrChromaPreAutoAttr_s
{
    MI_ISP_IQ_NrChromaPreParam_t stParaAPI[16];
} MI_ISP_IQ_NrChromaPreAutoAttr_t;

typedef struct MI_ISP_IQ_NrChromaPreType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_NrChromaPreAutoAttr_t stAuto;
    MI_ISP_IQ_NrChromaPreManualAttr_t stManual;
} MI_ISP_IQ_NrChromaPreType_t;

typedef struct MI_ISP_IQ_SharpnessParam_s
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
} MI_ISP_IQ_SharpnessParam_t;

typedef struct MI_ISP_IQ_SharpnessManualAttr_s
{
    MI_ISP_IQ_SharpnessParam_t stParaAPI;
} MI_ISP_IQ_SharpnessManualAttr_t;

typedef struct MI_ISP_IQ_SharpnessAutoAttr_s
{
    MI_ISP_IQ_SharpnessParam_t stParaAPI[16];
} MI_ISP_IQ_SharpnessAutoAttr_t;

typedef struct MI_ISP_IQ_SharpnessType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_SharpnessAutoAttr_t stAuto;
    MI_ISP_IQ_SharpnessManualAttr_t stManual;
} MI_ISP_IQ_SharpnessType_t;

typedef struct MI_ISP_IQ_SharpnessExParam_s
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
} MI_ISP_IQ_SharpnessExParam_t;

typedef struct MI_ISP_IQ_SharpnessExManualAttr_s
{
    MI_ISP_IQ_SharpnessExParam_t stParaAPI;
} MI_ISP_IQ_SharpnessExManualAttr_t;

typedef struct MI_ISP_IQ_SharpnessExAutoAttr_s
{
    MI_ISP_IQ_SharpnessExParam_t stParaAPI[16];
} MI_ISP_IQ_SharpnessExAutoAttr_t;

typedef struct MI_ISP_IQ_SharpnessExType_s
{
    MI_ISP_IQ_Bool_e bEnable;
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
    MI_U8 u8StrengthByY[15];
    MI_U8 u8Threshold;
    MI_U16 u16Offset;
} MI_ISP_IQ_CrosstalkParam_t;

typedef struct MI_ISP_IQ_CrosstalkManualAttr_s
{
    MI_ISP_IQ_CrosstalkParam_t stParaAPI;
} MI_ISP_IQ_CrosstalkManualAttr_t;

typedef struct MI_ISP_IQ_CrosstalkAutoAttr_s
{
    MI_ISP_IQ_CrosstalkParam_t stParaAPI[16];
} MI_ISP_IQ_CrosstalkAutoAttr_t;

typedef struct MI_ISP_IQ_CrosstalkType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_CrosstalkAutoAttr_t stAuto;
    MI_ISP_IQ_CrosstalkManualAttr_t stManual;
} MI_ISP_IQ_CrosstalkType_t;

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
    MI_ISP_IQ_ObcParam_t stParaAPI[16];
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
    MI_U8 u8WDRStrByY[33];
    MI_U8 u8Strength;
    MI_U8 u8DarkLimit;
    MI_U8 u8BrightLimit;
    MI_U8 u8DeSatSrcSel;
    MI_ISP_IQ_Bool_e bDeSatCrEn;
    MI_U8 u8DeSatCbLut[33];
    MI_U8 u8DeSatCrLut[33];
} MI_ISP_IQ_WdrParam_t;

typedef struct MI_ISP_IQ_WdrManualAttr_s
{
    MI_ISP_IQ_WdrParam_t stParaAPI;
} MI_ISP_IQ_WdrManualAttr_t;

typedef struct MI_ISP_IQ_WdrAutoAttr_s
{
    MI_ISP_IQ_WdrParam_t stParaAPI[16];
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
    MI_U8 u8CoarseBoxNum;
    MI_U8 u8CoarseFltCoef;
    MI_U8 u8CoarseToneMapStr;
    MI_U8 u8FineBoxNum;
    MI_U8 u8FineFltCoef;
    MI_U8 u8FineToneMapStr;
} MI_ISP_IQ_WdrLtmParam_t;

typedef struct MI_ISP_IQ_WdrLtmManualAttr_s
{
    MI_ISP_IQ_WdrLtmParam_t stParaAPI;
} MI_ISP_IQ_WdrLtmManualAttr_t;

typedef struct MI_ISP_IQ_WdrLtmAutoAttr_s
{
    MI_ISP_IQ_WdrLtmParam_t stParaAPI[16];
} MI_ISP_IQ_WdrLtmAutoAttr_t;

typedef struct MI_ISP_IQ_WdrLtmType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_WdrLtmAutoAttr_t stAuto;
    MI_ISP_IQ_WdrLtmManualAttr_t stManual;
} MI_ISP_IQ_WdrLtmType_t;

typedef struct MI_ISP_IQ_WdrNrParam_s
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
} MI_ISP_IQ_WdrNrParam_t;

typedef struct MI_ISP_IQ_WdrNrManualAttr_s
{
    MI_ISP_IQ_WdrNrParam_t stParaAPI;
} MI_ISP_IQ_WdrNrManualAttr_t;

typedef struct MI_ISP_IQ_WdrNrAutoAttr_s
{
    MI_ISP_IQ_WdrNrParam_t stParaAPI[16];
} MI_ISP_IQ_WdrNrAutoAttr_t;

typedef struct MI_ISP_IQ_WdrNrType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_WdrNrAutoAttr_t stAuto;
    MI_ISP_IQ_WdrNrManualAttr_t stManual;
} MI_ISP_IQ_WdrNrType_t;

typedef struct MI_ISP_IQ_WdrCurveFullParam_s
{
    MI_U8 u8GlobalToneSft[31];
    MI_U16 u16GlobalToneLut[32];
    MI_U16 u16Curve1[33];
    MI_U16 u16Curve2[33];
} MI_ISP_IQ_WdrCurveFullParam_t;

typedef struct MI_ISP_IQ_WdrCurveFullManualAttr_s
{
    MI_ISP_IQ_WdrCurveFullParam_t stParaAPI;
} MI_ISP_IQ_WdrCurveFullManualAttr_t;

typedef struct MI_ISP_IQ_WdrCurveFullAutoAttr_s
{
    MI_ISP_IQ_WdrCurveFullParam_t stParaAPI[16];
} MI_ISP_IQ_WdrCurveFullAutoAttr_t;

typedef struct MI_ISP_IQ_WdrCurveFullType_s
{
    MI_ISP_IQ_Bool_e bEnable[3];
    MI_ISP_IQ_OpType_e enOpType[3];
    MI_ISP_IQ_WdrCurveFullAutoAttr_t stAuto;
    MI_ISP_IQ_WdrCurveFullManualAttr_t stManual;
} MI_ISP_IQ_WdrCurveFullType_t;

typedef struct MI_ISP_IQ_DynamicDpParam_s
{
    MI_ISP_IQ_Bool_e bHotPixEn;
    MI_U16 u16HotPixCompSlpoe;
    MI_ISP_IQ_Bool_e bDarkPixEn;
    MI_U16 u16DarkPixCompSlpoe;
    MI_U16 u16DPCTH;
    MI_ISP_IQ_Bool_e bBlendEn;
    MI_U16 u16DiffLut[6];
    MI_U16 u16YLut[6];
} MI_ISP_IQ_DynamicDpParam_t;

typedef struct MI_ISP_IQ_DynamicDpManualAttr_s
{
    MI_ISP_IQ_DynamicDpParam_t stParaAPI;
} MI_ISP_IQ_DynamicDpManualAttr_t;

typedef struct MI_ISP_IQ_DynamicDpAutoAttr_s
{
    MI_ISP_IQ_DynamicDpParam_t stParaAPI[16];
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
    MI_ISP_IQ_Bool_e bEdgeMode;
    MI_U16 u16NeiDeltaTh;
    MI_U8 u8NeiSmooth;
    MI_ISP_IQ_Bool_e bSortEn;
    MI_ISP_IQ_Bool_e bSortRGGBEn[4];
    MI_ISP_IQ_Bool_e bSort1x3ModeEn;
    MI_U16 u16SortLumTblL[6];
    MI_U16 u16SortLumTblD[6];
    MI_U16 u16SortLumTblS[6];
} MI_ISP_IQ_DynamicDpClusterAttr_t;

typedef struct MI_ISP_IQ_DynamicDpClusterManualAttr_s
{
    MI_ISP_IQ_DynamicDpClusterAttr_t stParaAPI;
} MI_ISP_IQ_DynamicDpClusterManualAttr_t;

typedef struct MI_ISP_IQ_DynamicDpClusterAutoAttr_s
{
    MI_ISP_IQ_DynamicDpClusterAttr_t stParaAPI[16];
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
} MI_ISP_IQ_HsvParam_t;

typedef struct MI_ISP_IQ_HsvManualAttr_s
{
    MI_ISP_IQ_HsvParam_t stParaAPI;
} MI_ISP_IQ_HsvManualAttr_t;

typedef struct MI_ISP_IQ_HsvAutoAttr_s
{
    MI_ISP_IQ_HsvParam_t stParaAPI[16];
} MI_ISP_IQ_HsvAutoAttr_t;

typedef struct MI_ISP_IQ_HsvType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_HsvAutoAttr_t stAuto;
    MI_ISP_IQ_HsvManualAttr_t stManual;
} MI_ISP_IQ_HsvType_t;

typedef struct MI_ISP_IQ_RgbirParam_s
{
    MI_U8 u8IrPosType;
    MI_ISP_IQ_Bool_e bRemovelEn;
    MI_U16 u16Ratio_R[6];
    MI_U16 u16Ratio_G[6];
    MI_U16 u16Ratio_B[6];
} MI_ISP_IQ_RgbirParam_t;

typedef struct MI_ISP_IQ_RgbirManualAttr_s
{
    MI_ISP_IQ_RgbirParam_t stParaAPI;
} MI_ISP_IQ_RgbirManualAttr_t;

typedef struct MI_ISP_IQ_RgbirAutoAttr_s
{
    MI_ISP_IQ_RgbirParam_t stParaAPI[16];
} MI_ISP_IQ_RgbirAutoAttr_t;

typedef struct MI_ISP_IQ_RgbirType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_RgbirAutoAttr_t stAuto;
    MI_ISP_IQ_RgbirManualAttr_t stManual;
} MI_ISP_IQ_RgbirType_t;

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
    MI_U8 u8Table[3840];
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
    MI_ISP_IQ_FpnCtrlParam_t stParaAPI[16];
} MI_ISP_IQ_FpnCtrlAutoAttr_t;

typedef struct MI_ISP_IQ_FpnCtrlType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_FpnCtrlAutoAttr_t stAuto;
    MI_ISP_IQ_FpnCtrlManualAttr_t stManual;
} MI_ISP_IQ_FpnCtrlType_t;

typedef struct MI_ISP_IQ_PfcParam_s
{
    MI_U8 u8Strength;
    MI_U8 u8UStrength;
    MI_U8 u8VStrength;
    MI_U8 u8StrengthByY[8];
    MI_U8 u8FlatProtect;
    MI_U8 u8SatByY[2];
    MI_U8 u8StrengthByContrast[8];
} MI_ISP_IQ_PfcParam_t;

typedef struct MI_ISP_IQ_PfcManualAttr_s
{
    MI_ISP_IQ_PfcParam_t stParaAPI;
} MI_ISP_IQ_PfcManualAttr_t;

typedef struct MI_ISP_IQ_PfcAutoAttr_s
{
    MI_ISP_IQ_PfcParam_t stParaAPI[16];
} MI_ISP_IQ_PfcAutoAttr_t;

typedef struct MI_ISP_IQ_PfcType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_PfcAutoAttr_t stAuto;
    MI_ISP_IQ_PfcManualAttr_t stManual;
} MI_ISP_IQ_PfcType_t;

typedef struct MI_ISP_IQ_PfcExParam_s
{
    MI_ISP_IQ_Bool_e bDbgEn;
    MI_U8 u8SatMaskSel;
    MI_ISP_IQ_Bool_e bSatAmpEn;
    MI_U8 u8StrengthByHue[13];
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
} MI_ISP_IQ_DemosaicParam_t;

typedef struct MI_ISP_IQ_DemosaicManualAttr_s
{
    MI_ISP_IQ_DemosaicParam_t stParaAPI;
} MI_ISP_IQ_DemosaicManualAttr_t;

typedef struct MI_ISP_IQ_DemosaicAutoAttr_s
{
    MI_ISP_IQ_DemosaicParam_t stParaAPI[16];
} MI_ISP_IQ_DemosaicAutoAttr_t;

typedef struct MI_ISP_IQ_DemosaicType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_DemosaicAutoAttr_t stAuto;
    MI_ISP_IQ_DemosaicManualAttr_t stManual;
} MI_ISP_IQ_DemosaicType_t;

typedef struct MI_ISP_IQ_ColorTransParam_s
{
    MI_U16 u16Y_OFST;
    MI_U16 u16U_OFST;
    MI_U16 u16V_OFST;
    MI_U16 u16Matrix[9];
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
} MI_ISP_IQ_HdrParam_t;

typedef struct MI_ISP_IQ_HdrManualAttr_s
{
    MI_ISP_IQ_HdrParam_t stParaAPI;
} MI_ISP_IQ_HdrManualAttr_t;

typedef struct MI_ISP_IQ_HdrAutoAttr_s
{
    MI_ISP_IQ_HdrParam_t stParaAPI[16];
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
    MI_U16 u16SensorExpRatio;
    MI_U8 u8DynRatioSrcSel;
    MI_U8 u8YSrcSel;
    MI_U8 u8NoiseLevelSrcSel;
    MI_U8 u8MotMaxVal;
    MI_U8 u8MotAdjSft2[6];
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
    MI_U8 u8RRatioByCct[3];
    MI_U8 u8GRatioByCct[3];
    MI_U8 u8BRatioByCct[3];
    MI_ISP_IQ_IntpLut_t RatioByBv;
} MI_ISP_IQ_LscCtrlType_t;

typedef struct MI_ISP_IQ_AlscType_s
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
} MI_ISP_IQ_AlscType_t;

typedef struct MI_ISP_IQ_AlscCtrlType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_U8 u8RRatioByCct[3];
    MI_U8 u8GRatioByCct[3];
    MI_U8 u8BRatioByCct[3];
    MI_ISP_IQ_IntpLut_t RatioByBv;
} MI_ISP_IQ_AlscCtrlType_t;

typedef struct MI_ISP_IQ_AlscRelType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_U8 u8Shift;
    MI_U16 u16CCTthr[3];
    MI_U16 u16RGainTable[512];
    MI_U16 u16GGainTable[512];
    MI_U16 u16BGainTable[512];
} MI_ISP_IQ_AlscRelType_t;

typedef struct MI_ISP_IQ_R2YParam_s
{
    MI_U16 u16Matrix[9];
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

typedef struct MI_ISP_IQ_DummyAttr_s
{
    MI_S16 s16Dummy0[256];
    MI_S16 s16Dummy1[256];
    MI_S16 s16Dummy2[256];
    MI_S16 s16Dummy3;
    MI_S16 s16Dummy4;
} MI_ISP_IQ_DummyAttr_t;

typedef struct MI_ISP_IQ_DummyManualAttr_s
{
    MI_ISP_IQ_DummyAttr_t stParaAPI;
} MI_ISP_IQ_DummyManualAttr_t;

typedef struct MI_ISP_IQ_DummyAutoAttr_s
{
    MI_ISP_IQ_DummyAttr_t stParaAPI[16];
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
    MI_S16 s16DummyEx0[256];
    MI_S16 s16DummyEx1[256];
    MI_S16 s16DummyEx2[256];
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
    MI_ISP_IQ_Bool_e bEnable;
    MI_ISP_IQ_ROIWinType_t stROI[8];
    MI_U8 u8SharpStr[8];
    MI_U8 u8SharpEXStr[8];
    MI_U8 u8NRStr[8];
    MI_ISP_IQ_YuvGammaParam_t stYUVGamma;
} MI_ISP_IQ_ROIType_t;

typedef struct MI_ISP_IQ_TempParam_s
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
} MI_ISP_IQ_TempParam_t;

typedef struct MI_ISP_IQ_TempManualAttr_s
{
    MI_ISP_IQ_TempParam_t stParaAPI;
} MI_ISP_IQ_TempManualAttr_t;

typedef struct MI_ISP_IQ_TempAutoAttr_s
{
    MI_ISP_IQ_TempParam_t stParaAPI[16];
} MI_ISP_IQ_TempAutoAttr_t;

typedef struct MI_ISP_IQ_TempType_s
{
    MI_ISP_IQ_Bool_e bEnable;
    MI_U8 u8TemperatureLut[16];
    MI_ISP_IQ_OpType_e enOpType;
    MI_ISP_IQ_TempAutoAttr_t stAuto;
    MI_ISP_IQ_TempManualAttr_t stManual;
} MI_ISP_IQ_TempType_t;

typedef struct MI_ISP_IQ_TempInfoType_s
{
    MI_U8 u8Temperature;
} MI_ISP_IQ_TempInfoType_t;

typedef struct MI_ISP_IQ_ALSC_ADJ_s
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
} MI_ISP_IQ_ALSC_ADJ_t;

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

typedef struct MI_ISP_IQ_ParamInitInfoParam_s
{
    MI_ISP_IQ_Bool_e bFlag;
} MI_ISP_IQ_ParamInitInfoParam_t;

typedef struct MI_ISP_IQ_ParamInitInfoType_s
{
    MI_ISP_IQ_ParamInitInfoParam_t stParaAPI;
} MI_ISP_IQ_ParamInitInfoType_t;

typedef enum
{
    E_SS_IQ_PARAM_MODE_NORMAL,
    E_SS_IQ_PARAM_MODE_NIGHT,
    E_SS_IQ_PARAM_MODE_MAX,
} MI_ISP_IQ_ParamMode_e;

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
