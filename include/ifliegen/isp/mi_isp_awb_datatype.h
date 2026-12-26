#ifndef _MI_ISP_AWB_DATATYPE_H_
#define _MI_ISP_AWB_DATATYPE_H_

#include "mi_common.h"

#define MI_ISP_AWB_LV_CT_TBL_NUM 18
#define MI_ISP_AWB_CT_TBL_NUM 10
#define MI_ISP_AWB_WEIGHT_WIN_NUM 81
#define MI_ISP_AWB_EX_LIGHT_CNT 4
#define MI_ISP_AWB_MULTILS_CNT 9
#define MI_ISP_AWB_CT_CALI_CNT 40
#define MI_ISP_AWB_STAT_BLOCK 128 * 90
#define MI_ISP_AWB_CHN_CNT 3
#define MI_ISP_AWB_SPECIAL_CASE_NUM 4
#define MI_ISP_AWB_SPECIAL_ZONE_NUM 8
#define MI_ISP_AWB_SPECIAL_NODE_NUM 4
#define MI_ISP_AWB_CT_USER_PRO_NUM 8
#define MI_ISP_AWB_STATISFILTER_NODE_NUM 4
#define MI_ISP_AWB_STATISNR_NODE_NUM 4
#define MI_ISP_AWB_AIAWB_ADJ_NUM 16
#define MI_ISP_AWB_MAX_AI_STATIS_NUM 28
#define MI_ISP_FDAWB_SKIN_NUM 8
#define MI_ISP_FDAWB_Gray_NUM 10
#define MI_ISP_AWB_USERDEFAREA_NUM 8
#define MI_ISP_AWB_USERDEFAREA_TBL_NUM 16

typedef enum
{
    E_SS_AWB_FALSE,
    E_SS_AWB_TRUE,
    E_SS_AWB_BOOL_MAX,
} MI_ISP_AWB_Bool_e;

typedef enum
{
    E_SS_AWB_OP_TYP_AUTO,
    E_SS_AWB_OP_TYP_MANUAL,
    E_SS_AWB_OP_TYP_MODE_MAX,
} MI_ISP_AWB_OpType_e;

typedef enum
{
    E_SS_AWB_STATE_NORMAL,
    E_SS_AWB_STATE_PAUSE,
    E_SS_AWB_STATE_MAX,
} MI_ISP_AWB_SmStateType_e;

typedef struct MI_ISP_AWB_QueryInfoType_s
{
    MI_ISP_AWB_Bool_e bIsStable;
    MI_U16 u16Rgain;
    MI_U16 u16Grgain;
    MI_U16 u16Gbgain;
    MI_U16 u16Bgain;
    MI_U16 u16ColorTemp;
    MI_U8 u8WPInd;
    MI_ISP_AWB_Bool_e bMultiLSDetected;
    MI_U8 u8FirstLSInd;
    MI_U8 u8SecondLSInd;
} MI_ISP_AWB_QueryInfoType_t;

typedef enum
{
    E_SS_AWB_MODE_AUTO,
    E_SS_AWB_MODE_MANUAL,
    E_SS_AWB_MODE_CTMANUAL,
    E_SS_AWB_MODE_MAX,
} MI_ISP_AWB_ModeType_e;

typedef enum
{
    E_SS_AWB_ALG_GRAYWORLD,
    E_SS_AWB_ALG_NORMAL,
    E_SS_AWB_ALG_BALANCE,
    E_SS_AWB_ALG_FOCUS,
    E_SS_AWB_ALG_MAX = 0xffffffff,
} MI_ISP_AWB_AlgoType_e;

typedef enum
{
    E_SS_AWB_ADV_DEFAULT,
    E_SS_AWB_ADV_ADVANCE,
    E_SS_AWB_ADV_PRO,
    E_SS_AWB_ADV_MAX = 0xffffffff,
} MI_ISP_AWB_AdvType_e;

typedef struct MI_ISP_AWB_CtLimitParam_s
{
    MI_U16 u16MaxRgain;
    MI_U16 u16MinRgain;
    MI_U16 u16MaxBgain;
    MI_U16 u16MinBgain;
} MI_ISP_AWB_CtLimitParam_t;

typedef struct MI_ISP_AWB_CtWeightParam_s
{
    MI_U16 u16Weight[MI_ISP_AWB_CT_TBL_NUM];
} MI_ISP_AWB_CtWeightParam_t;

typedef struct MI_ISP_AWB_CtRatioParam_s
{
    MI_U16 u16Ratio[MI_ISP_AWB_CT_TBL_NUM];
} MI_ISP_AWB_CtRatioParam_t;

typedef struct MI_ISP_AWB_AttrParam_s
{
    MI_U8 u8Speed;
    MI_U8 u8ConvInThd;
    MI_U8 u8ConvOutThd;
    MI_ISP_AWB_AlgoType_e eAlgType;
    MI_ISP_AWB_AdvType_e eAdvType;
    MI_U8 u8RGStrength;
    MI_U8 u8BGStrength;
    MI_ISP_AWB_CtLimitParam_t stCTLimit;
    MI_ISP_AWB_CtWeightParam_t stLvWeight[MI_ISP_AWB_LV_CT_TBL_NUM];
    MI_ISP_AWB_CtRatioParam_t stPreferRRatio[MI_ISP_AWB_LV_CT_TBL_NUM];
    MI_ISP_AWB_CtRatioParam_t stPreferBRatio[MI_ISP_AWB_LV_CT_TBL_NUM];
    MI_U16 u16WpWeight[MI_ISP_AWB_CT_TBL_NUM];
    MI_U32 u32WeightWin[MI_ISP_AWB_WEIGHT_WIN_NUM];
} MI_ISP_AWB_AttrParam_t;

typedef struct MI_ISP_AWB_MwbAttrParam_s
{
    MI_U16 u16Rgain;
    MI_U16 u16Grgain;
    MI_U16 u16Gbgain;
    MI_U16 u16Bgain;
} MI_ISP_AWB_MwbAttrParam_t;

typedef struct MI_ISP_AWB_AttrType_s
{
    MI_ISP_AWB_SmStateType_e eState;
    MI_ISP_AWB_ModeType_e eOpType;
    MI_ISP_AWB_MwbAttrParam_t stManualParaAPI;
    MI_ISP_AWB_AttrParam_t stAutoParaAPI;
} MI_ISP_AWB_AttrType_t;

typedef struct MI_ISP_AWB_AttrExtraLightsourceParam_s
{
    MI_U16 u16WhiteRgain;
    MI_U16 u16WhiteBgain;
    MI_U8 u8AreaSize;
    MI_ISP_AWB_Bool_e bExclude;
} MI_ISP_AWB_AttrExtraLightsourceParam_t;

typedef struct MI_ISP_AWB_AttrExType_s
{
    MI_ISP_AWB_Bool_e bExtraLightEn;
    MI_ISP_AWB_AttrExtraLightsourceParam_t stLightInfo[MI_ISP_AWB_EX_LIGHT_CNT];
} MI_ISP_AWB_AttrExType_t;

typedef struct MI_ISP_AWB_MultilsLsType_s
{
    MI_ISP_AWB_Bool_e bEnable;
    MI_U8 u8Sensitive;
    MI_U8 u8CaliStrength;
    MI_U16 u16CcmForLow[MI_ISP_AWB_MULTILS_CNT];
    MI_U16 u16CcmForHigh[MI_ISP_AWB_MULTILS_CNT];
} MI_ISP_AWB_MultiLsType_t;

typedef struct MI_ISP_AWB_CtWeightType_s
{
    MI_U16 u16LvIndex;
    MI_ISP_AWB_CtWeightParam_t stParaAPI;
} MI_ISP_AWB_CtWeightType_t;

typedef struct MI_ISP_AWB_CtCaliType_s
{
    MI_U16 u16StartIdx;
    MI_U16 u16EndIdx;
    MI_U16 u16CtParams[MI_ISP_AWB_CT_CALI_CNT];
} MI_ISP_AWB_CtCaliType_t;

typedef struct MI_ISP_AWB_CurCtCaliType_s
{
    MI_U16 u16CtParams[MI_ISP_AWB_CT_CALI_CNT];
} MI_ISP_AWB_CurCtCaliType_t;

typedef struct MI_ISP_AWB_CtStatisticsType_s
{
    MI_U16 u16Width;
    MI_U16 u16Height;
    MI_U16 u16StatisX[5760];
    MI_U16 u16StatisY[5760];
} MI_ISP_AWB_CtStatisticsType_t;

typedef struct MI_ISP_AWB_HwStatisticsType_s
{
    MI_U8 u8AwbBuffer[34560];
} MI_ISP_AWB_HwStatisticsType_t;

typedef struct MI_ISP_AWB_CtmwbParam_s
{
    MI_U32 u32CT;
} MI_ISP_AWB_CtmwbParam_t;

typedef struct MI_ISP_AWB_StabilizerType_s
{
    MI_ISP_AWB_Bool_e bEnable;
    MI_U16 u16GlbGainThd;
    MI_U16 u16CountThd;
    MI_U16 u16ForceTriGainThd;
} MI_ISP_AWB_StabilizerType_t;

typedef struct MI_ISP_AWB_DaynightInfoType_s
{
    MI_ISP_AWB_Bool_e bD2N;
    MI_ISP_AWB_Bool_e bN2D;
    MI_U32 u32N2D_VsbLtScore;
} MI_ISP_AWB_DaynightInfoType_t;

typedef struct MI_ISP_AWB_DaynightDetectionType_s
{
    MI_ISP_AWB_Bool_e bEnable;
    MI_S32 s32D2N_BvThd;
    MI_U32 u32N2D_VsbLtScoreThd;
} MI_ISP_AWB_DaynightDetectionType_t;

typedef enum
{
    E_SS_AWB_SPECIAL_WEIGHTCTRL,
    E_SS_AWB_SPECIAL_PREFER_CT,
    E_SS_AWB_SPECIAL_PREFER_GAIN,
} MI_ISP_AWB_SpecialMode_e;

typedef struct MI_ISP_AWB_SpecialCaseParam_s
{
    MI_U8 u8Group1_ZoneNum;
    MI_U16 u16Group1_CenterX[MI_ISP_AWB_SPECIAL_ZONE_NUM];
    MI_U16 u16Group1_CenterY[MI_ISP_AWB_SPECIAL_ZONE_NUM];
    MI_U8 u8Group1_Radius[MI_ISP_AWB_SPECIAL_ZONE_NUM];
    MI_U8 u8Group1_CntLutNodeNum;
    MI_S32 s32Group1_CntLutX[MI_ISP_AWB_SPECIAL_NODE_NUM];
    MI_S32 s32Group1_CntLutY[MI_ISP_AWB_SPECIAL_NODE_NUM];
    MI_U8 u8Group2_ZoneNum;
    MI_U16 u16Group2_CenterX[MI_ISP_AWB_SPECIAL_ZONE_NUM];
    MI_U16 u16Group2_CenterY[MI_ISP_AWB_SPECIAL_ZONE_NUM];
    MI_U8 u8Group2_Radius[MI_ISP_AWB_SPECIAL_ZONE_NUM];
    MI_U8 u8Group2_CntLutNodeNum;
    MI_S32 s32Group2_CntLutX[MI_ISP_AWB_SPECIAL_NODE_NUM];
    MI_S32 s32Group2_CntLutY[MI_ISP_AWB_SPECIAL_NODE_NUM];
    MI_U8 u8BvLutNodeNum;
    MI_S32 s32BvLutX[MI_ISP_AWB_SPECIAL_NODE_NUM];
    MI_S32 s32BvLutY[MI_ISP_AWB_SPECIAL_NODE_NUM];
    MI_ISP_AWB_SpecialMode_e eMode;
    MI_U16 u16Weight[MI_ISP_AWB_CT_TBL_NUM];
    MI_U32 u32PreferCT;
    MI_U16 u16PreferRgain;
    MI_U16 u16PreferBgain;
} MI_ISP_AWB_SpecialCaseParam_t;

typedef struct MI_ISP_AWB_SpecialCaseType_s
{
    MI_U32 u32CaseNum;
    MI_ISP_AWB_SpecialCaseParam_t stCase[MI_ISP_AWB_SPECIAL_CASE_NUM];
} MI_ISP_AWB_SpecialCaseType_t;

typedef struct MI_ISP_AWB_SpecialCaseInfoType_s
{
    MI_U32 u32Group1Cnt[MI_ISP_AWB_SPECIAL_CASE_NUM];
    MI_U32 u32Group1CntRatio[MI_ISP_AWB_SPECIAL_CASE_NUM];
    MI_U32 u32Group2Cnt[MI_ISP_AWB_SPECIAL_CASE_NUM];
    MI_U32 u32Group2CntRatio[MI_ISP_AWB_SPECIAL_CASE_NUM];
    MI_U32 u32BvRatio[MI_ISP_AWB_SPECIAL_CASE_NUM];
    MI_U32 u32CaseRatio[MI_ISP_AWB_SPECIAL_CASE_NUM];
    MI_U16 u16CaseWeight[MI_ISP_AWB_SPECIAL_CASE_NUM][MI_ISP_AWB_CT_TBL_NUM];
    MI_U16 u16SpecialWeight[MI_ISP_AWB_CT_TBL_NUM];
    MI_U16 u16SpecialRgain[MI_ISP_AWB_SPECIAL_CASE_NUM];
    MI_U16 u16SpecialBgain[MI_ISP_AWB_SPECIAL_CASE_NUM];
} MI_ISP_AWB_SpecialCaseInfoType_t;

typedef struct MI_ISP_AWB_StatisFilterType_s
{
    MI_U32 u32NodeNum;
    MI_S32 s32LutX_BV[MI_ISP_AWB_STATISFILTER_NODE_NUM];
    MI_S32 s32LutY_HighThd[MI_ISP_AWB_STATISFILTER_NODE_NUM];
    MI_S32 s32LutY_LowThd[MI_ISP_AWB_STATISFILTER_NODE_NUM];
} MI_ISP_AWB_StatisFilterType_t;

typedef struct MI_ISP_AWB_VerInfoType_s
{
    MI_U32 u32ReleaseDate;
    MI_U32 u32ReportID;
    MI_U8 u8Major;
    MI_U8 u8Minor;
    MI_U8 u8TestVer;
    MI_U8 u8Reserve;
} MI_ISP_AWB_VerInfoType_t;

typedef struct MI_ISP_AWB_StatisNrType_s
{
    MI_U32 u4NodeNum;
    MI_S32 s4LutX_BV[MI_ISP_AWB_STATISNR_NODE_NUM];
    MI_S32 s4LutY_SfLvl[MI_ISP_AWB_STATISNR_NODE_NUM];
    MI_S32 s4LutY_TfLvl[MI_ISP_AWB_STATISNR_NODE_NUM];
} MI_ISP_AWB_StatisNrType_t;

typedef struct MI_ISP_AWB_AIAwbStatisType_s
{
    MI_U32 u32R[MI_ISP_AWB_MAX_AI_STATIS_NUM];
    MI_U32 u32G[MI_ISP_AWB_MAX_AI_STATIS_NUM];
    MI_U32 u32B[MI_ISP_AWB_MAX_AI_STATIS_NUM];
} MI_ISP_AWB_AIAwbStatisType_t;

typedef struct MI_ISP_AWB_AIAwbAdjType_s
{
    MI_U32 u32NodeNum;
    MI_S32 s32LutX_BV[MI_ISP_AWB_AIAWB_ADJ_NUM];
    MI_S32 s32LutY_AIAwbWeight[MI_ISP_AWB_AIAWB_ADJ_NUM];
} MI_ISP_AWB_AIAwbAdjType_t;

typedef struct MI_ISP_AWB_AIAwbInfoType_s
{
    MI_U16 u2CurWeight;
    MI_U16 u16NormalRgain;
    MI_U16 u16NormalGgain;
    MI_U16 u16NormalBgain;
    MI_U16 u16AIRgain;
    MI_U16 u16AIGgain;
    MI_U16 u16AIBgain;
} MI_ISP_AWB_AIAwbInfoType_t;

typedef struct MI_ISP_AWB_FdCorParam_s
{
    MI_U16 u16MinX;
    MI_U16 u16MinY;
    MI_U16 u16MaxX;
    MI_U16 u16MaxY;
    MI_U8 u8Brightness;
    MI_U16 u32Area;
} MI_ISP_AWB_FdCorParam_t;

typedef struct MI_ISP_AWB_FdInfoType_s
{
    MI_U16 u16FDNum;
    MI_ISP_AWB_FdCorParam_t stFDCor[4];
} MI_ISP_AWB_FdInfoType_t;

typedef enum
{
    E_SS_FDAWB_REFER_TO_SKIN,
    E_SS_FDAWB_ASSIGN_SKIN_COLOR,
} MI_ISP_AWB_FdAwb_Mode_e;

typedef struct MI_ISP_AWB_FdAwbParam_s
{
    MI_ISP_AWB_Bool_e bEnable;
    MI_ISP_AWB_FdAwb_Mode_e eMode;
    MI_U16 u16SkinAreaNum;
    MI_U16 u16SkinAreaCntThd;
    MI_U16 u16SkinAreaCT[MI_ISP_FDAWB_SKIN_NUM];
    MI_U8 u8SkinAreaCenterX[MI_ISP_FDAWB_SKIN_NUM];
    MI_U8 u8SkinAreaCenterY[MI_ISP_FDAWB_SKIN_NUM];
    MI_U8 u8SkinAreaRadius[MI_ISP_FDAWB_SKIN_NUM];
    MI_U8 u8SkinAreaSkipRadius[MI_ISP_FDAWB_SKIN_NUM];
    MI_U16 u16UnStbCntThd;
    MI_U8 u8GrayNum[MI_ISP_FDAWB_SKIN_NUM];
    MI_U8 u8GrayCenterX[MI_ISP_FDAWB_SKIN_NUM][MI_ISP_FDAWB_Gray_NUM];
    MI_U8 u8GrayCenterY[MI_ISP_FDAWB_SKIN_NUM][MI_ISP_FDAWB_Gray_NUM];
    MI_U8 u8GrayRadius[MI_ISP_FDAWB_SKIN_NUM][MI_ISP_FDAWB_Gray_NUM];
    MI_U8 u8AssignSkinX[MI_ISP_FDAWB_SKIN_NUM];
    MI_U8 u8AssignSkinY[MI_ISP_FDAWB_SKIN_NUM];
    MI_ISP_AWB_Bool_e bFwstWbFromSkin;
} MI_ISP_AWB_FdAwbParam_t;

typedef struct MI_ISP_AWB_FdAwbInfoType_s
{
    MI_U8 u8FaceNum;
    MI_U8 u8FaceCor[4];
    MI_ISP_AWB_Bool_e bEffective;
    MI_U32 u32EffectiveCnt;
    MI_U32 u32FaceAvgX;
    MI_U32 u32FaceAvgY;
    MI_U16 u16FaceSkinInd;
    MI_U32 u32FaceTarRgain;
    MI_U32 u32FaceTarBgain;
} MI_ISP_AWB_FdAwbInfoType_t;

typedef enum
{
    E_SS_AWB_FWST_KEEP,
    E_SS_AWB_FWST_MIX_PREFERGAIN,
    E_SS_AWB_FWST_MIX_GRAYWORLD,
} MI_ISP_AWB_Fwst_AlgoType_e;

typedef struct MI_ISP_AWB_FwstStrategyParam_s
{
    MI_ISP_AWB_Fwst_AlgoType_e eAlgType;
    MI_U32 u32CntThd;
    MI_U32 u32SmoothWidth;
    MI_U32 u32PreferCT;
} MI_ISP_AWB_FwstStrategyParam_t;

typedef struct MI_ISP_AWB_RunPeriodParam_s
{
    MI_U8 u8Period;
} MI_ISP_AWB_RunPeriodParam_t;

typedef enum
{
    E_SS_AWB_STATIS_LONG,
    E_SS_AWB_STATIS_SHORT,
    E_SS_AWB_STATIS_BOTH,
} MI_ISP_AWB_StatisSelectMode_e;

typedef struct MI_ISP_AWB_StatisSelectParam_s
{
    MI_ISP_AWB_StatisSelectMode_e eMode;
} MI_ISP_AWB_StatisSelectParam_t;

typedef struct MI_ISP_AWB_StatisInfoType_s
{
    MI_ISP_AWB_Bool_e bIsStatisEnough;
} MI_ISP_AWB_StatisInfoType_t;

typedef struct MI_ISP_AWB_IncludeAreaParam_s
{
    MI_ISP_AWB_Bool_e bAreaEn;
    MI_U8 u8CenterX;
    MI_U8 u8CenterY;
    MI_U8 u8HalfWidth;
    MI_U8 u8HalfHeight;
    MI_U32 u32NodeNum;
    MI_S32 s32LutX_BV[MI_ISP_AWB_AIAWB_ADJ_NUM];
    MI_S32 s32LutY_Weight[MI_ISP_AWB_USERDEFAREA_TBL_NUM];
} MI_ISP_AWB_IncludeAreaParam_t;

typedef struct MI_ISP_AWB_IncludeAreaType_s
{
    MI_ISP_AWB_Bool_e bEnable;
    MI_ISP_AWB_IncludeAreaParam_t stArea[MI_ISP_AWB_USERDEFAREA_NUM];
} MI_ISP_AWB_IncludeAreaType_t;

typedef struct MI_ISP_AWB_ExcludeAreaParam_s
{
    MI_ISP_AWB_Bool_e bAreaEn;
    MI_U8 u8CenterX;
    MI_U8 u8CenterY;
    MI_U8 u8HalfWidth;
    MI_U8 u8HalfHeight;
    MI_S32 s32BvThdLow;
    MI_S32 s32BvThdHigh;
    MI_U16 u16CountThd;
} MI_ISP_AWB_ExcludeAreaParam_t;

typedef struct MI_ISP_AWB_ExcludeAreaType_s
{
    MI_ISP_AWB_Bool_e bEnable;
    MI_ISP_AWB_ExcludeAreaParam_t stArea[MI_ISP_AWB_USERDEFAREA_NUM];
    MI_U32 u32NodeNum;
    MI_S32 s32LutX_BV[MI_ISP_AWB_AIAWB_ADJ_NUM];
    MI_S32 s32LutY_Weight[MI_ISP_AWB_USERDEFAREA_TBL_NUM];
} MI_ISP_AWB_ExcludeAreaType_t;

typedef struct MI_ISP_AWB_ProAttrInfoType_s
{
    MI_U32 u32IncludeCnt[MI_ISP_AWB_CT_USER_PRO_NUM];
    MI_U32 u32ExcludeCnt[MI_ISP_AWB_CT_TBL_NUM];
    MI_U32 u32ExcludeAllCnt[MI_ISP_AWB_CT_TBL_NUM];
    MI_U32 u32IncludeRgain;
    MI_U32 u32IncludeBgain;
    MI_U32 u32ExcludeRgain;
    MI_U32 u32ExcludeBgain;
    MI_U32 u32ExcludeAllRgain;
    MI_U32 u32ExcludeAllBgain;
    MI_U8 u8IncludeFirstLSInd;
    MI_U8 u8IncludeBvRatio;
    MI_U8 u8ExcludeBvRatio;
} MI_ISP_AWB_ProAttrInfoType_t;

#endif
