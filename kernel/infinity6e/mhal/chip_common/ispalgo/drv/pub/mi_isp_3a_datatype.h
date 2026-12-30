#ifndef _CHIP_COMMON_ISPALGO_DRV_PUB_MI_ISP_3A_DATATYPE_H_
#define _CHIP_COMMON_ISPALGO_DRV_PUB_MI_ISP_3A_DATATYPE_H_

#include "../../hal/infinity6e/inc/camalgo/iq_apiset.h"

typedef enum
{
    SS_FALSE = 0,
    SS_TRUE = 1,
    SS_BOOL_MAX = 2,
} MI_ISP_BOOL_e;

typedef enum
{
    SS_OP_TYP_AUTO = 0,
    SS_OP_TYP_MANUAL = 1,
    SS_OP_TYP_MODE_MAX = 2,
} MI_ISP_OP_TYPE_e;

typedef enum
{
    SS_ISP_STATE_NORMAL = 0,
    SS_ISP_STATE_PAUSE = 1,
    SS_ISP_STATE_MAX = 2,
} MI_ISP_SM_STATE_TYPE_e;

typedef enum
{
    SS_AE_MODE_A = 0,
    SS_AE_MODE_AV = 1,
    SS_AE_MODE_SV = 2,
    SS_AE_MODE_TV = 3,
    SS_AE_MODE_M = 4,
    SS_AE_MODE_MAX = 5,
} MI_ISP_AE_MODE_TYPE_e;

typedef enum
{
    SS_AE_WEIGHT_AVERAGE = 0,
    SS_AE_WEIGHT_CENTER = 1,
    SS_AE_WEIGHT_SPOT = 2,
    SS_AE_WEIGHT_MAX = 3,
} MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e;

typedef enum
{
    SS_AE_FLICKER_TYPE_DISABLE = 0,
    SS_AE_FLICKER_TYPE_60HZ = 1,
    SS_AE_FLICKER_TYPE_50HZ = 2,
    SS_AE_FLICKER_TYPE_AUTO = 3,
    SS_AE_FLICKER_TYPE_MAX = 4,
} MI_ISP_AE_FLICKER_TYPE_e;

typedef enum
{
    SS_AE_FLICKER_TYPE_DETECT_60HZ = 0,
    SS_AE_FLICKER_TYPE_DETECT_50HZ = 1,
    SS_AE_FLICKER_TYPE_DETECT_MAX = 2,
} MI_ISP_AE_FLICKER_DETECT_TYPE_e;

struct MI_ISP_AE_FLICKER_EX_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_ISP_OP_TYPE_e enOpType;
    MI_U8 u8AmpSensitivity;
    MI_U8 u8ScoreThd;
    MI_U8 uRefreshCycles;
    MI_U8 u8ValidTimesThd;
    MI_ISP_AE_FLICKER_DETECT_TYPE_e eFlickerType;
};

typedef struct MI_ISP_AE_FLICKER_EX_TYPE_s MI_ISP_AE_FLICKER_EX_TYPE_t;

struct MI_ISP_AE_FLICKER_EX_INFO_TYPE_s
{
    MI_ISP_BOOL_e bIsEffective;
    MI_ISP_AE_FLICKER_DETECT_TYPE_e eFlickerType;
    MI_U16 u16Score;
};

typedef struct MI_ISP_AE_FLICKER_EX_INFO_TYPE_s MI_ISP_AE_FLICKER_EX_INFO_TYPE_t;

typedef enum
{
    SS_AE_STRATEGY_BRIGHTTONE = 0,
    SS_AE_STRATEGY_DARKTONE = 1,
    SS_AE_STRATEGY_AUTO = 2,
    SS_AE_STRATEGY_MAX = 3,
} MI_ISP_AE_STRATEGY_TYPE_e;

struct MI_ISP_AE_HIST_WEIGHT_Y_TYPE_s
{
    MI_U32 u32LumY;
    MI_U32 u32AvgY;
    MI_U32 u32Hits[128];
};

typedef struct MI_ISP_AE_HIST_WEIGHT_Y_TYPE_s MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t;

struct MI_ISP_AE_EXPO_VALUE_TYPE_s
{
    MI_U32 u32FNx10;
    MI_U32 u32SensorGain;
    MI_U32 u32ISPGain;
    MI_U32 u32US;
};

typedef struct MI_ISP_AE_EXPO_VALUE_TYPE_s MI_ISP_AE_EXPO_VALUE_TYPE_t;

struct MI_ISP_AE_EXPO_INFO_TYPE_s
{
    MI_ISP_BOOL_e bIsStable;
    MI_ISP_BOOL_e bIsReachBoundary;
    MI_ISP_AE_EXPO_VALUE_TYPE_t stExpoValueLong;
    MI_ISP_AE_EXPO_VALUE_TYPE_t stExpoValueShort;
    MI_ISP_AE_HIST_WEIGHT_Y_TYPE_t stHistWeightY;
    MI_U32 u32LVx10;
    MI_S32 s32BV;
    MI_U32 u32SceneTarget;
};

typedef struct MI_ISP_AE_EXPO_INFO_TYPE_s MI_ISP_AE_EXPO_INFO_TYPE_t;

struct MI_ISP_AE_EV_COMP_TYPE_s
{
    MI_S32 s32EV;
    MI_U32 u32Grad;
};

typedef struct MI_ISP_AE_EV_COMP_TYPE_s MI_ISP_AE_EV_COMP_TYPE_t;

struct MI_ISP_AE_INTP_LUT_TYPE_s
{
    MI_U16 u16NumOfPoints;
    MI_U32 u32Y[16];
    MI_U32 u32X[16];
};

typedef struct MI_ISP_AE_INTP_LUT_TYPE_s MI_ISP_AE_INTP_LUT_TYPE_t;

struct CONV_SPEED_PARAM_s
{
    MI_U32 u32SpeedX[4];
    MI_U32 u32SpeedY[4];
};

typedef struct CONV_SPEED_PARAM_s CONV_SPEED_PARAM_t;

struct CONV_THD_PARAM_s
{
    MI_U32 u32InThd;
    MI_U32 u32OutThd;
};

typedef struct CONV_THD_PARAM_s CONV_THD_PARAM_t;

struct MI_ISP_AE_CONV_CONDITON_TYPE_s
{
    CONV_THD_PARAM_t stConvThrd;
    CONV_SPEED_PARAM_t stConvSpeed;
};

typedef struct MI_ISP_AE_CONV_CONDITON_TYPE_s MI_ISP_AE_CONV_CONDITON_TYPE_t;

struct MI_ISP_AE_EXPO_LIMIT_TYPE_s
{
    MI_U32 u32MinShutterUS;
    MI_U32 u32MaxShutterUS;
    MI_U32 u32MinFNx10;
    MI_U32 u32MaxFNx10;
    MI_U32 u32MinSensorGain;
    MI_U32 u32MinISPGain;
    MI_U32 u32MaxSensorGain;
    MI_U32 u32MaxISPGain;
};

typedef struct MI_ISP_AE_EXPO_LIMIT_TYPE_s MI_ISP_AE_EXPO_LIMIT_TYPE_t;

struct EXPO_POINT_PARAM_s
{
    MI_U32 u32FNumx10;
    MI_U32 u32Shutter;
    MI_U32 u32TotalGain;
    MI_U32 u32SensorGain;
};

typedef struct EXPO_POINT_PARAM_s EXPO_POINT_PARAM_t;

struct MI_ISP_AE_EXPO_TABLE_TYPE_s
{
    MI_U32 u32NumPoints;
    EXPO_POINT_PARAM_t stExpoTbl[16];
};

typedef struct MI_ISP_AE_EXPO_TABLE_TYPE_s MI_ISP_AE_EXPO_TABLE_TYPE_t;

struct WIN_WEIGHT_PARAM_s
{
    MI_U8 u8AverageTbl[1024];
    MI_U8 u8CenterTbl[1024];
    MI_U8 u8SpotTbl[1024];
};

typedef struct WIN_WEIGHT_PARAM_s WIN_WEIGHT_PARAM_t;

struct MI_ISP_AE_WIN_WEIGHT_TYPE_s
{
    MI_ISP_AE_WIN_WEIGHT_MODE_TYPE_e eTypeID;
    WIN_WEIGHT_PARAM_t stParaAPI;
};

typedef struct MI_ISP_AE_WIN_WEIGHT_TYPE_s MI_ISP_AE_WIN_WEIGHT_TYPE_t;

struct MI_ISP_AE_STRATEGY_TYPE_s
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
};

typedef struct MI_ISP_AE_STRATEGY_TYPE_s MI_ISP_AE_STRATEGY_TYPE_t;

typedef enum
{
    SS_AE_STRATEGY_EX_BRIGHTTONE = 0,
    SS_AE_STRATEGY_EX_DARKTONE = 1,
} MI_ISP_AE_STRATEGY_EX_PRIORITY_e;

typedef enum
{
    SS_AE_STRATEGY_EX_COUNT = 0,
    SS_AE_STRATEGY_EX_TARGET = 1,
} MI_ISP_AE_STRATEGY_EX_MODE_e;

struct MI_ISP_AE_STRATEGY_EX_TYPE_s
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
};

typedef struct MI_ISP_AE_STRATEGY_EX_TYPE_s MI_ISP_AE_STRATEGY_EX_TYPE_t;

struct MI_ISP_AE_STRATEGY_EX_INFO_TYPE_s
{
    MI_U16 u16GMBlendRatio;
    MI_U16 u16UpperLimitTargetx10;
    MI_U16 u16LowerLimitTargetx10;
    MI_U16 u16BTCntPcntx10;
    MI_U16 u16DTCntPcntx10;
    MI_U16 u16BTYx10;
    MI_U16 u16DTYx10;
};

typedef struct MI_ISP_AE_STRATEGY_EX_INFO_TYPE_s MI_ISP_AE_STRATEGY_EX_INFO_TYPE_t;

struct MI_ISP_AE_RGBIR_AE_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_U16 u16MaxYWithIR;
    MI_U16 u16MinISPGainCompRatio;
};

typedef struct MI_ISP_AE_RGBIR_AE_TYPE_s MI_ISP_AE_RGBIR_AE_TYPE_t;

struct MI_ISP_AE_HDR_TYPE_s
{
    MI_ISP_AE_INTP_LUT_TYPE_t stAeHdrRatio;
};

typedef struct MI_ISP_AE_HDR_TYPE_s MI_ISP_AE_HDR_TYPE_t;

struct MI_ISP_AE_STABILIZER_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_U16 u16DiffThd;
    MI_U16 u16Percent;
};

typedef struct MI_ISP_AE_STABILIZER_TYPE_s MI_ISP_AE_STABILIZER_TYPE_t;

struct MI_ISP_AWB_STABILIZER_INFO_s
{
    MI_U32 u32RefEnvRgain;
    MI_U32 u32RefEnvBgain;
    MI_U32 u32CurEnvRgain;
    MI_U32 u32CurEnvBgain;
};

typedef struct MI_ISP_AWB_STABILIZER_INFO_s MI_ISP_AWB_STABILIZER_INFO_t;

struct MI_ISP_AWB_QUERY_INFO_TYPE_s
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
};

typedef struct MI_ISP_AWB_QUERY_INFO_TYPE_s MI_ISP_AWB_QUERY_INFO_TYPE_t;

typedef enum
{
    SS_AWB_MODE_AUTO = 0,
    SS_AWB_MODE_MANUAL = 1,
    SS_AWB_MODE_CTMANUAL = 2,
    SS_AWB_MODE_MAX = 3,
} MI_ISP_AWB_MODE_TYPE_e;

typedef enum
{
    SS_AWB_ALG_GRAYWORLD = 0,
    SS_AWB_ALG_NORMAL = 1,
    SS_AWB_ALG_BALANCE = 2,
    SS_AWB_ALG_FOCUS = 3,
    SS_AWB_ALG_MAX = 0xffffffff,
} MI_ISP_AWB_ALG_TYPE_e;

typedef enum
{
    SS_AWB_ADV_DEFAULT = 0,
    SS_AWB_ADV_ADVANCE = 1,
    SS_AWB_ADV_MAX = 0xffffffff,
} MI_ISP_AWB_ADV_TYPE_e;

struct CT_LIMIT_PARAM_s
{
    MI_U16 u16MaxRgain;
    MI_U16 u16MinRgain;
    MI_U16 u16MaxBgain;
    MI_U16 u16MinBgain;
};

typedef struct CT_LIMIT_PARAM_s CT_LIMIT_PARAM_t;

struct CT_WEIGHT_PARAM_s
{
    MI_U16 u16Weight[10];
};

typedef struct CT_WEIGHT_PARAM_s CT_WEIGHT_PARAM_t;

struct CT_RATIO_PARAM_s
{
    MI_U16 u16Ratio[10];
};

typedef struct CT_RATIO_PARAM_s CT_RATIO_PARAM_t;

struct AWB_ATTR_PARAM_s
{
    MI_U8 u8Speed;
    MI_U8 u8ConvInThd;
    MI_U8 u8ConvOutThd;
    MI_ISP_AWB_ALG_TYPE_e eAlgType;
    MI_ISP_AWB_ADV_TYPE_e eAdvType;
    MI_U8 u8RGStrength;
    MI_U8 u8BGStrength;
    CT_LIMIT_PARAM_t stCTLimit;
    CT_WEIGHT_PARAM_t stLvWeight[18];
    CT_RATIO_PARAM_t stPreferRRatio[18];
    CT_RATIO_PARAM_t stPreferBRatio[18];
    MI_U16 u16WpWeight[10];
    MI_U32 u32WeightWin[81];
};

typedef struct AWB_ATTR_PARAM_s AWB_ATTR_PARAM_t;

struct MWB_ATTR_PARAM_s
{
    MI_U16 u16Rgain;
    MI_U16 u16Grgain;
    MI_U16 u16Gbgain;
    MI_U16 u16Bgain;
};

typedef struct MWB_ATTR_PARAM_s MWB_ATTR_PARAM_t;

struct MI_ISP_AWB_ATTR_TYPE_s
{
    MI_ISP_SM_STATE_TYPE_e eState;
    MI_ISP_AWB_MODE_TYPE_e eOpType;
    MWB_ATTR_PARAM_t stManualParaAPI;
    AWB_ATTR_PARAM_t stAutoParaAPI;
};

typedef struct MI_ISP_AWB_ATTR_TYPE_s MI_ISP_AWB_ATTR_TYPE_t;

struct AWB_ATTR_EXTRA_LIGHTSOURCE_PARAM_s
{
    MI_U16 u16WhiteRgain;
    MI_U16 u16WhiteBgain;
    MI_U8 u8AreaSize;
    MI_ISP_BOOL_e bExclude;
};

typedef struct AWB_ATTR_EXTRA_LIGHTSOURCE_PARAM_s AWB_ATTR_EXTRA_LIGHTSOURCE_PARAM_t;

struct MI_ISP_AWB_ATTR_EX_TYPE_s
{
    MI_ISP_BOOL_e bExtraLightEn;
    AWB_ATTR_EXTRA_LIGHTSOURCE_PARAM_t stLightInfo[4];
};

typedef struct MI_ISP_AWB_ATTR_EX_TYPE_s MI_ISP_AWB_ATTR_EX_TYPE_t;

struct MI_ISP_AWB_MULTILS_LS_TYPE_s
{
    MI_ISP_BOOL_e bEnable;
    MI_U8 u8Sensitive;
    MI_U8 u8CaliStrength;
    MI_U16 u16CcmForLow[9];
    MI_U16 u16CcmForHigh[9];
};

typedef struct MI_ISP_AWB_MULTILS_LS_TYPE_s MI_ISP_AWB_MULTILS_LS_TYPE_t;

struct MI_ISP_AWB_CT_WEIGHT_TYPE_s
{
    MI_U16 u16LvIndex;
    CT_WEIGHT_PARAM_t stParaAPI;
};

typedef struct MI_ISP_AWB_CT_WEIGHT_TYPE_s MI_ISP_AWB_CT_WEIGHT_TYPE_t;

struct MI_ISP_AWB_CT_CALI_TYPE_s
{
    MI_U16 u16StartIdx;
    MI_U16 u16EndIdx;
    MI_U16 u16CtParams[40];
};

typedef struct MI_ISP_AWB_CT_CALI_TYPE_s MI_ISP_AWB_CT_CALI_TYPE_t;

struct MI_ISP_AWB_CUR_CT_CALI_TYPE_s
{
    MI_U16 u16CtParams[40];
};

typedef struct MI_ISP_AWB_CUR_CT_CALI_TYPE_s MI_ISP_AWB_CUR_CT_CALI_TYPE_t;

struct MI_ISP_AWB_CT_STATISTICS_TYPE_s
{
    MI_U16 u16Width;
    MI_U16 u16Height;
    MI_U16 u16StatisX[5760];
    MI_U16 u16StatisY[5760];
};

typedef struct MI_ISP_AWB_CT_STATISTICS_TYPE_s MI_ISP_AWB_CT_STATISTICS_TYPE_t;

struct MI_ISP_AWB_HW_STATISTICS_TYPE_s
{
    MI_U8 u8AwbBuffer[34560];
};

typedef struct MI_ISP_AWB_HW_STATISTICS_TYPE_s MI_ISP_AWB_HW_STATISTICS_TYPE_t;

struct MI_ISP_AWB_CTMWB_PARAM_s
{
    MI_U32 u32CT;
};

typedef struct MI_ISP_AWB_CTMWB_PARAM_s MI_ISP_AWB_CTMWB_PARAM_t;

struct MI_ISP_AWB_STABILIZER_PARAM_s
{
    MI_ISP_BOOL_e bEnable;
    MI_U16 u16GlbGainThd;
    MI_U16 u16CountThd;
    MI_U16 u16ForceTriGainThd;
};

typedef struct MI_ISP_AWB_STABILIZER_PARAM_s MI_ISP_AWB_STABILIZER_PARAM_t;

typedef enum
{
    E_SS_AWB_SPECIAL_WEIGHTCTRL = 0,
    E_SS_AWB_SPECIAL_PREFER_CT = 1,
    E_SS_AWB_SPECIAL_PREFER_GAIN = 2,
} MI_ISP_AWB_SpecialMode_e;

struct MI_ISP_AWB_SpecialCaseParam_s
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
};

typedef struct MI_ISP_AWB_SpecialCaseParam_s MI_ISP_AWB_SpecialCaseParam_t;

struct MI_ISP_AWB_SpecialCaseType_s
{
    MI_U32 u32CaseNum;
    MI_ISP_AWB_SpecialCaseParam_t stCase[4];
};

typedef struct MI_ISP_AWB_SpecialCaseType_s MI_ISP_AWB_SpecialCaseType_t;

struct MI_ISP_AWB_SpecialCaseInfoType_s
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
};

typedef struct MI_ISP_AWB_SpecialCaseInfoType_s MI_ISP_AWB_SpecialCaseInfoType_t;

struct MI_ISP_AF_QUERY_INFO_TYPE_s
{
    MI_ISP_BOOL_e bIsStable;
};

typedef struct MI_ISP_AF_QUERY_INFO_TYPE_s MI_ISP_AF_QUERY_INFO_TYPE_t;

typedef enum
{
    SS_AF_ALGO_ONESHOT = 0,
    SS_AF_ALGO_CONTINUOUS = 1,
} MI_ISP_AF_ALGO_TYPE_e;

typedef enum
{
    SS_AF_ACC_IIRH = 0,
    SS_AF_ACC_IIRL = 1,
    SS_AF_ACC_SBLV = 2,
    SS_AF_ACC_SBLH = 3,
    SS_AF_ACC_LUMA = 4,
    SS_AF_ACC_MAX = 0xffffffff,
} MI_ISP_AF_ACC_SEL_TYPE_e;

struct MI_ISP_AF_ATTR_TYPE_s
{
    MI_ISP_SM_STATE_TYPE_e eState;
    MI_ISP_OP_TYPE_e eType;
    MI_U16 u16ManualMotorPos;
    MI_ISP_AF_ALGO_TYPE_e eAlgo;
};

typedef struct MI_ISP_AF_ATTR_TYPE_s MI_ISP_AF_ATTR_TYPE_t;

struct MI_ISP_AF_MOTOR_TYPE_s
{
    MI_U16 u16MinMotorPos;
    MI_U16 u16MaxMotorPos;
    MI_U16 u16MinMotorStep;
    MI_U16 u16MaxMotorStep;
};

typedef struct MI_ISP_AF_MOTOR_TYPE_s MI_ISP_AF_MOTOR_TYPE_t;

struct MI_ISP_AF_ACC_WEIGHT_TYPE_s
{
    MI_U8 u8WinNumX;
    MI_U8 u8WinNumY;
    MI_ISP_BOOL_e bEqualWinWgt;
    MI_U8 u8WinWgt[256];
    MI_ISP_BOOL_e bIIRHBlendEn;
    MI_U8 u8IIRHWgt_FirstBlendIIRL;
    MI_U8 u8IIRHWgt_SecondBlendSBLV;
    MI_U8 u8IIRHWgt_ThirdBlendSBLH;
};

typedef struct MI_ISP_AF_ACC_WEIGHT_TYPE_s MI_ISP_AF_ACC_WEIGHT_TYPE_t;

struct MI_ISP_AF_ONESHOT_TYPE_s
{
    MI_ISP_AF_ACC_SEL_TYPE_e eAccSel;
    MI_U16 u16MotorStep;
};

typedef struct MI_ISP_AF_ONESHOT_TYPE_s MI_ISP_AF_ONESHOT_TYPE_t;

struct MI_ISP_AF_SCENE_CHANGE_TYPE_s
{
    MI_ISP_AF_ACC_SEL_TYPE_e ePreAfAccSel;
    MI_U8 u8PreAeAccDiffThOft;
    MI_U8 u8PreAeAccDiffThSlp;
    MI_U8 u8PreAeAccCntThOft;
    MI_U8 u8PreAeAccCntThSlp;
    MI_U8 u8PreAfAccDiffThOft;
    MI_U8 u8PreAfAccDiffThSlp;
    MI_U8 u8PreAfAccCntThOft;
    MI_U8 u8PreAfAccCntThSlp;
    MI_ISP_AF_ACC_SEL_TYPE_e eFocusAfAccSel;
    MI_U8 u8FocusAeAccDiffTh;
    MI_U8 u8FocusAeAccCntTh;
    MI_U8 u8FocusAfAccDiffTh;
    MI_U8 u8FocusAfAccCntTh;
    MI_U8 u8StableCntTh;
};

typedef struct MI_ISP_AF_SCENE_CHANGE_TYPE_s MI_ISP_AF_SCENE_CHANGE_TYPE_t;

struct MI_ISP_AF_SEARCH_START_TYPE_s
{
    MI_U16 u16SearchMotorStep;
    MI_U16 u16SearchMotorDirByPosTh;
    MI_ISP_AF_ACC_SEL_TYPE_e eSearchAccSel;
};

typedef struct MI_ISP_AF_SEARCH_START_TYPE_s MI_ISP_AF_SEARCH_START_TYPE_t;

struct MI_ISP_AF_SEARCH_TYPE_s
{
    MI_U8 u8MinMaxAccRatioPeakThOft;
    MI_U8 u8MinMaxAccRatioPeakThSlp;
    MI_U8 u8AccDecCntPeakTh;
    MI_U8 u8NowFakeMaxAccRatioPeakTh;
    MI_U8 u8AccDecCntWrongDirTh;
    MI_U8 u8NowFakeMaxAccRatioWrongDirTh;
};

typedef struct MI_ISP_AF_SEARCH_TYPE_s MI_ISP_AF_SEARCH_TYPE_t;

#endif
