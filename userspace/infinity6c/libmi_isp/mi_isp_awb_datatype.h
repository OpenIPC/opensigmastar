#ifndef _MI_ISP_AWB_DATATYPE_H_
#define _MI_ISP_AWB_DATATYPE_H_

#include "mi_common_datatype.h"

typedef enum
{
    E_SS_AWB_FALSE,
    E_SS_AWB_TRUE,
    E_SS_AWB_BOOL_MAX,
} MI_ISP_AWB_Bool_e;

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
    MI_U16 u16Weight[10];
} MI_ISP_AWB_CtWeightParam_t;

typedef struct MI_ISP_AWB_CtRatioParam_s
{
    MI_U16 u16Ratio[10];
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
    MI_ISP_AWB_CtWeightParam_t stLvWeight[18];
    MI_ISP_AWB_CtRatioParam_t stPreferRRatio[18];
    MI_ISP_AWB_CtRatioParam_t stPreferBRatio[18];
    MI_U16 u16WpWeight[10];
    MI_U32 u32WeightWin[81];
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
    MI_ISP_AWB_AttrExtraLightsourceParam_t stLightInfo[4];
} MI_ISP_AWB_AttrExType_t;

typedef struct MI_ISP_AWB_MultilsLsType_s
{
    MI_ISP_AWB_Bool_e bEnable;
    MI_U8 u8Sensitive;
    MI_U8 u8CaliStrength;
    MI_U16 u16CcmForLow[9];
    MI_U16 u16CcmForHigh[9];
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
    MI_U16 u16CtParams[40];
} MI_ISP_AWB_CtCaliType_t;

typedef struct MI_ISP_AWB_CurCtCaliType_s
{
    MI_U16 u16CtParams[40];
} MI_ISP_AWB_CurCtCaliType_t;

typedef struct MI_ISP_AWB_CtStatisticsType_s
{
    MI_U16 u16Width;
    MI_U16 u16Height;
    MI_U16 u16StatisX[5760];
    MI_U16 u16StatisY[5760];
} MI_ISP_AWB_CtStatisticsType_t;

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
    MI_U16 u16Group1_CenterX[8];
    MI_U16 u16Group1_CenterY[8];
    MI_U8 u8Group1_Radius[8];
    MI_U8 u8Group1_CntLutNodeNum;
    MI_S32 s32Group1_CntLutX[4];
    MI_S32 s32Group1_CntLutY[4];
    MI_U8 u8Group2_ZoneNum;
    MI_U16 u16Group2_CenterX[8];
    MI_U16 u16Group2_CenterY[8];
    MI_U8 u8Group2_Radius[8];
    MI_U8 u8Group2_CntLutNodeNum;
    MI_S32 s32Group2_CntLutX[4];
    MI_S32 s32Group2_CntLutY[4];
    MI_U8 u8BvLutNodeNum;
    MI_S32 s32BvLutX[4];
    MI_S32 s32BvLutY[4];
    MI_ISP_AWB_SpecialMode_e eMode;
    MI_U16 u16Weight[10];
    MI_U32 u32PreferCT;
    MI_U16 u16PreferRgain;
    MI_U16 u16PreferBgain;
} MI_ISP_AWB_SpecialCaseParam_t;

typedef struct MI_ISP_AWB_SpecialCaseType_s
{
    MI_U32 u32CaseNum;
    MI_ISP_AWB_SpecialCaseParam_t stCase[4];
} MI_ISP_AWB_SpecialCaseType_t;

typedef struct MI_ISP_AWB_SpecialCaseInfoType_s
{
    MI_U32 u32Group1Cnt[4];
    MI_U32 u32Group1CntRatio[4];
    MI_U32 u32Group2Cnt[4];
    MI_U32 u32Group2CntRatio[4];
    MI_U32 u32BvRatio[4];
    MI_U32 u32CaseRatio[4];
    MI_U16 u16CaseWeight[4][10];
    MI_U16 u16SpecialWeight[10];
    MI_U16 u16SpecialRgain[4];
    MI_U16 u16SpecialBgain[4];
} MI_ISP_AWB_SpecialCaseInfoType_t;

typedef struct MI_ISP_AWB_StatisFilterType_s
{
    MI_U32 u32NodeNum;
    MI_S32 s32LutX_BV[4];
    MI_S32 s32LutY_HighThd[4];
    MI_S32 s32LutY_LowThd[4];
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
    MI_S32 s4LutX_BV[4];
    MI_S32 s4LutY_SfLvl[4];
    MI_S32 s4LutY_TfLvl[4];
} MI_ISP_AWB_StatisNrType_t;

typedef struct MI_ISP_AWB_IncludeAreaParam_s
{
    MI_ISP_AWB_Bool_e bAreaEn;
    MI_U8 u8CenterX;
    MI_U8 u8CenterY;
    MI_U8 u8HalfWidth;
    MI_U8 u8HalfHeight;
    MI_U32 u32NodeNum;
    MI_S32 s32LutX_BV[16];
    MI_S32 s32LutY_Weight[16];
} MI_ISP_AWB_IncludeAreaParam_t;

typedef struct MI_ISP_AWB_IncludeAreaType_s
{
    MI_ISP_AWB_Bool_e bEnable;
    MI_ISP_AWB_IncludeAreaParam_t stArea[8];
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
    MI_ISP_AWB_ExcludeAreaParam_t stArea[8];
    MI_U32 u32NodeNum;
    MI_S32 s32LutX_BV[16];
    MI_S32 s32LutY_Weight[16];
} MI_ISP_AWB_ExcludeAreaType_t;

typedef struct MI_ISP_AWB_ProAttrInfoType_s
{
    MI_U32 u32IncludeCnt[8];
    MI_U32 u32ExcludeCnt[10];
    MI_U32 u32ExcludeAllCnt[10];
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
