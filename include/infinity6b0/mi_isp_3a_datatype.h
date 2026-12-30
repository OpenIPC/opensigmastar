#ifndef _MI_ISP_3A_DATATYPE_H_
#define _MI_ISP_3A_DATATYPE_H_

#include "mi_common_datatype.h"

#define MI_ISP_AWB_LV_CT_TBL_NUM (18)
#define MI_ISP_AWB_CT_TBL_NUM (10)
#define MI_ISP_AWB_WEIGHT_WIN_NUM (81)

typedef enum
{
    SS_FALSE,
    SS_TRUE,
    SS_BOOL_MAX,
} MI_ISP_BOOL_e;

typedef enum
{
    SS_OP_TYP_AUTO,
    SS_OP_TYP_MANUAL,
    SS_OP_TYP_MODE_MAX,
} MI_ISP_OP_TYPE_e;

typedef enum
{
    SS_ISP_STATE_NORMAL,
    SS_ISP_STATE_PAUSE,
    SS_ISP_STATE_MAX,
} MI_ISP_SM_STATE_TYPE_e;

typedef enum
{
    SS_AE_MODE_A,
    SS_AE_MODE_AV,
    SS_AE_MODE_SV,
    SS_AE_MODE_TV,
    SS_AE_MODE_M,
    SS_AE_MODE_MAX,
} MI_ISP_AE_MODE_TYPE_e;

typedef enum
{
    SS_AE_WEIGHT_AVERAGE,
    SS_AE_WEIGHT_CENTER,
    SS_AE_WEIGHT_SPOT,
    SS_AE_WEIGHT_MAX,
} MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e;

typedef enum
{
    SS_AE_FLICKER_TYPE_DISABLE,
    SS_AE_FLICKER_TYPE_60HZ,
    SS_AE_FLICKER_TYPE_50HZ,
    SS_AE_FLICKER_TYPE_AUTO,
    SS_AE_FLICKER_TYPE_MAX,
} MI_ISP_AE_FLICKER_TYPE_e;

typedef enum
{
    SS_AE_FLICKER_TYPE_DETECT_60HZ,
    SS_AE_FLICKER_TYPE_DETECT_50HZ,
    SS_AE_FLICKER_TYPE_DETECT_MAX,
} MI_ISP_AE_FLICKER_DETECT_TYPE_e;

typedef struct MI_ISP_AE_FLICKER_EX_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    MI_U8 u8AmpSensitivity;
    MI_U8 u8ScoreThd;
    MI_U8 uRefreshCycles;
    MI_U8 u8ValidTimesThd;
    MI_ISP_AE_FLICKER_DETECT_TYPE_e eFlickerType;
} MI_ISP_AE_FLICKER_EX_TYPE_t;

typedef struct MI_ISP_AE_FLICKER_EX_INFO_TYPE_s
{
    MI_ISP_BOOL_e bIsEffective;
    MI_ISP_AE_FLICKER_DETECT_TYPE_e eFlickerType;
    MI_U16 u16Score;
} MI_ISP_AE_FLICKER_EX_INFO_TYPE_t;

typedef enum
{
    SS_AE_STRATEGY_BRIGHTTONE,
    SS_AE_STRATEGY_DARKTONE,
    SS_AE_STRATEGY_AUTO,
    SS_AE_STRATEGY_MAX,
} MI_ISP_AE_STRATEGY_TYPE_e;

typedef struct MI_ISP_AE_HIST_WEIGHT_Y_TYPE_s
{
    MI_U32 u32LumY;
    MI_U32 u32AvgY;
    MI_U32 u32Hits[128];
} MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t;

typedef struct MI_ISP_AE_EXPO_VALUE_TYPE_s
{
    MI_U32 u32FNx10;
    MI_U32 u32SensorGain;
    MI_U32 u32ISPGain;
    MI_U32 u32US;
} MI_ISP_AE_EXPO_VALUE_TYPE_t;

typedef struct MI_ISP_AE_EXPO_INFO_TYPE_s
{
    MI_ISP_BOOL_e bIsStable;
    MI_ISP_BOOL_e bIsReachBoundary;
    MI_ISP_AE_EXPO_VALUE_TYPE_t stExpoValueLong;
    MI_ISP_AE_EXPO_VALUE_TYPE_t stExpoValueShort;
    MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t stHistWeightY;
    MI_U32 u32LVx10;
    MI_S32 s32BV;
    MI_U32 u32SceneTarget;
} MI_ISP_AE_EXPO_INFO_TYPE_t;

typedef struct MI_ISP_AE_EV_COMP_TYPE_s
{
    MI_S32 s32EV;
    MI_U32 u32Grad;
} MI_ISP_AE_EV_COMP_TYPE_t;

typedef struct MI_ISP_AE_INTP_LUT_TYPE_s
{
    MI_U16 u16NumOfPoints;
    MI_U32 u32Y[16];
    MI_U32 u32X[16];
} MI_ISP_AE_INTP_LUT_TYPE_t;

typedef struct CONV_SPEED_PARAM_s
{
    MI_U32 u32SpeedX[4];
    MI_U32 u32SpeedY[4];
} CONV_SPEED_PARAM_t;

typedef struct CONV_THD_PARAM_s
{
    MI_U32 u32InThd;
    MI_U32 u32OutThd;
} CONV_THD_PARAM_t;

typedef struct MI_ISP_AE_CONV_CONDITON_TYPE_s
{
    CONV_THD_PARAM_t stConvThrd;
    CONV_SPEED_PARAM_t stConvSpeed;
} MI_ISP_AE_CONV_CONDITON_TYPE_t;

typedef struct MI_ISP_AE_EXPO_LIMIT_TYPE_s
{
    MI_U32 u32MinShutterUS;
    MI_U32 u32MaxShutterUS;
    MI_U32 u32MinFNx10;
    MI_U32 u32MaxFNx10;
    MI_U32 u32MinSensorGain;
    MI_U32 u32MinISPGain;
    MI_U32 u32MaxSensorGain;
    MI_U32 u32MaxISPGain;
} MI_ISP_AE_EXPO_LIMIT_TYPE_t;

typedef struct EXPO_POINT_PARAM_s
{
    MI_U32 u32FNumx10;
    MI_U32 u32Shutter;
    MI_U32 u32TotalGain;
    MI_U32 u32SensorGain;
} EXPO_POINT_PARAM_t;

typedef struct MI_ISP_AE_EXPO_TABLE_TYPE_s
{
    MI_U32 u32NumPoints;
    EXPO_POINT_PARAM_t stExpoTbl[16];
} MI_ISP_AE_EXPO_TABLE_TYPE_t;

typedef struct WIN_WEIGHT_PARAM_s
{
    MI_U8 u8AverageTbl[1024];
    MI_U8 u8CenterTbl[1024];
    MI_U8 u8SpotTbl[1024];
} WIN_WEIGHT_PARAM_t;

typedef struct MI_ISP_AE_WIN_WEIGHT_TYPE_s
{
    MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e eTypeID;
    WIN_WEIGHT_PARAM_t stParaAPI;
} MI_ISP_AE_WIN_WEIGHT_TYPE_t;

typedef struct MI_ISP_AE_STRATEGY_TYPE_s
{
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
} MI_ISP_AE_STRATEGY_TYPE_t;

typedef enum
{
    SS_AE_STRATEGY_EX_BRIGHTTONE,
    SS_AE_STRATEGY_EX_DARKTONE,
} MI_ISP_AE_STRATEGY_EX_PRIORITY_e;

typedef enum
{
    SS_AE_STRATEGY_EX_COUNT,
    SS_AE_STRATEGY_EX_TARGET,
} MI_ISP_AE_STRATEGY_EX_MODE_e;

typedef struct MI_ISP_AE_STRATEGY_EX_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_AE_STRATEGY_EX_MODE_e eMode;
    MI_ISP_AE_STRATEGY_EX_PRIORITY_e ePriority;
    MI_U16 u16BT_NodeNum;
    MI_S32 u32BT_NodeBV[16];
    MI_U32 u32BT_ThdY[16];
    MI_U32 u32BT_Percentx10[16];
    MI_U32 u32BT_TargetYx10[16];
    MI_U32 u32BT_MaxOffsetDown[16];
    MI_U16 u16DT_NodeNum;
    MI_S32 u32DT_NodeBV[16];
    MI_U32 u32DT_ThdY[16];
    MI_U32 u32DT_Percentx10[16];
    MI_U32 u32DT_TargetYx10[16];
    MI_U32 u32DT_MaxOffsetUp[16];
} MI_ISP_AE_STRATEGY_EX_TYPE_t;

typedef struct MI_ISP_AE_STRATEGY_EX_INFO_TYPE_s
{
    MI_U16 u16GMBlendRatio;
    MI_U16 u16UpperLimitTargetx10;
    MI_U16 u16LowerLimitTargetx10;
    MI_U16 u16BTCntPcntx10;
    MI_U16 u16DTCntPcntx10;
    MI_U16 u16BTYx10;
    MI_U16 u16DTYx10;
} MI_ISP_AE_STRATEGY_EX_INFO_TYPE_t;

typedef struct MI_ISP_AE_RGBIR_AE_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_U16 u16MaxYWithIR;
    MI_U16 u16MinISPGainCompRatio;
} MI_ISP_AE_RGBIR_AE_TYPE_t;

typedef struct MI_ISP_AE_HDR_TYPE_s
{
    MI_ISP_AE_INTP_LUT_TYPE_t stAeHdrRatio;
} MI_ISP_AE_HDR_TYPE_t;

typedef struct MI_ISP_AE_STABILIZER_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_U16 u16DiffThd;
    MI_U16 u16Percent;
} MI_ISP_AE_STABILIZER_TYPE_t;

typedef struct MI_ISP_AWB_QUERY_INFO_TYPE_s
{
    MI_ISP_BOOL_e bIsStable;
    MI_U16 u16Rgain;
    MI_U16 u16Grgain;
    MI_U16 u16Gbgain;
    MI_U16 u16Bgain;
    MI_U16 u16ColorTemp;
    MI_U8 u8WPInd;
    MI_ISP_BOOL_e bMultiLSDetected;
    MI_U8 u8FirstLSInd;
    MI_U8 u8SecondLSInd;
} MI_ISP_AWB_QUERY_INFO_TYPE_t;

typedef enum
{
    SS_AWB_MODE_AUTO,
    SS_AWB_MODE_MANUAL,
    SS_AWB_MODE_CTMANUAL,
    SS_AWB_MODE_MAX,
} MI_ISP_AWB_MODE_TYPE_e;

typedef enum
{
    SS_AWB_ALG_GRAYWORLD,
    SS_AWB_ALG_NORMAL,
    SS_AWB_ALG_BALANCE,
    SS_AWB_ALG_FOCUS,
    SS_AWB_ALG_MAX = 0xffffffff,
} MI_ISP_AWB_ALG_TYPE_e;

typedef enum
{
    SS_AWB_ADV_DEFAULT,
    SS_AWB_ADV_ADVANCE,
    SS_AWB_ADV_MAX = 0xffffffff,
} MI_ISP_AWB_ADV_TYPE_e;

typedef struct CT_LIMIT_PARAM_s
{
    MI_U16 u16MaxRgain;
    MI_U16 u16MinRgain;
    MI_U16 u16MaxBgain;
    MI_U16 u16MinBgain;
} CT_LIMIT_PARAM_t;

typedef struct CT_WEIGHT_PARAM_s
{
    MI_U16 u16Weight[MI_ISP_AWB_CT_TBL_NUM];
} CT_WEIGHT_PARAM_t;

typedef struct CT_RATIO_PARAM_s
{
    MI_U16 u16Ratio[MI_ISP_AWB_CT_TBL_NUM];
} CT_RATIO_PARAM_t;

typedef struct AWB_ATTR_PARAM_s
{
    MI_U8 u8Speed;
    MI_U8 u8ConvInThd;
    MI_U8 u8ConvOutThd;
    MI_ISP_AWB_ALG_TYPE_e eAlgType;
    MI_ISP_AWB_ADV_TYPE_e eAdvType;
    MI_U8 u8RGStrength;
    MI_U8 u8BGStrength;
    CT_LIMIT_PARAM_t stCTLimit;
    CT_WEIGHT_PARAM_t stLvWeight[MI_ISP_AWB_LV_CT_TBL_NUM];
    CT_RATIO_PARAM_t stPreferRRatio[MI_ISP_AWB_LV_CT_TBL_NUM];
    CT_RATIO_PARAM_t stPreferBRatio[MI_ISP_AWB_LV_CT_TBL_NUM];
    MI_U16 u16WpWeight[MI_ISP_AWB_CT_TBL_NUM];
    MI_U32 u32WeightWin[MI_ISP_AWB_WEIGHT_WIN_NUM];
} AWB_ATTR_PARAM_t;

typedef struct MWB_ATTR_PARAM_s
{
    MI_U16 u16Rgain;
    MI_U16 u16Grgain;
    MI_U16 u16Gbgain;
    MI_U16 u16Bgain;
} MWB_ATTR_PARAM_t;

typedef struct MI_ISP_AWB_ATTR_TYPE_s
{
    MI_ISP_SM_STATE_TYPE_e eState;
    MI_ISP_AWB_MODE_TYPE_e eOpType;
    MWB_ATTR_PARAM_t stManualParaAPI;
    AWB_ATTR_PARAM_t stAutoParaAPI;
} MI_ISP_AWB_ATTR_TYPE_t;

typedef struct AWB_ATTR_EXTRA_LIGHTSOURCE_PARAM_s
{
    MI_U16 u16WhiteRgain;
    MI_U16 u16WhiteBgain;
    MI_U8 u8AreaSize;
    MI_ISP_BOOL_e bExclude;
} AWB_ATTR_EXTRA_LIGHTSOURCE_PARAM_t;

typedef struct MI_ISP_AWB_ATTR_EX_TYPE_s
{
    MI_ISP_BOOL_e bExtraLightEn;
    AWB_ATTR_EXTRA_LIGHTSOURCE_PARAM_t stLightInfo[4];
} MI_ISP_AWB_ATTR_EX_TYPE_t;

typedef struct MI_ISP_AWB_MULTILS_LS_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_U8 u8Sensitive;
    MI_U8 u8CaliStrength;
    MI_U16 u16CcmForLow[9];
    MI_U16 u16CcmForHigh[9];
} MI_ISP_AWB_MULTILS_LS_TYPE_t;

typedef struct MI_ISP_AWB_CT_WEIGHT_TYPE_s
{
    MI_U16 u16LvIndex;
    CT_WEIGHT_PARAM_t stParaAPI;
} MI_ISP_AWB_CT_WEIGHT_TYPE_t;

typedef struct MI_ISP_AWB_CT_CALI_TYPE_s
{
    MI_U16 u16StartIdx;
    MI_U16 u16EndIdx;
    MI_U16 u16CtParams[40];
} MI_ISP_AWB_CT_CALI_TYPE_t;

typedef struct MI_ISP_AWB_CUR_CT_CALI_TYPE_s
{
    MI_U16 u16CtParams[40];
} MI_ISP_AWB_CUR_CT_CALI_TYPE_t;

typedef struct MI_ISP_AWB_CT_STATISTICS_TYPE_s
{
    MI_U16 u16Width;
    MI_U16 u16Height;
    MI_U16 u16StatisX[5760];
    MI_U16 u16StatisY[5760];
} MI_ISP_AWB_CT_STATISTICS_TYPE_t;

typedef struct MI_ISP_AWB_HW_STATISTICS_TYPE_s
{
    MI_U8 u8AwbBuffer[34560];
} MI_ISP_AWB_HW_STATISTICS_TYPE_t;

typedef struct MI_ISP_AWB_CTMWB_PARAM_s
{
    MI_U32 u32CT;
} MI_ISP_AWB_CTMWB_PARAM_t;

#endif
