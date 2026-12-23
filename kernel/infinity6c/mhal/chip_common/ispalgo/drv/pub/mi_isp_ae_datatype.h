#ifndef _MI_ISP_AE_DATATYPE_H_
#define _MI_ISP_AE_DATATYPE_H_

#include "../../hal/infinity6c/inc/camalgo/iq_apiset.h"

typedef enum
{
    E_SS_AE_FALSE = 0,
    E_SS_AE_TRUE = 1,
    E_SS_AE_BOOL_MAX = 2,
} MI_ISP_AE_Bool_e;

typedef enum
{
    E_SS_AE_OP_TYP_AUTO = 0,
    E_SS_AE_OP_TYP_MANUAL = 1,
    E_SS_AE_OP_TYP_MODE_MAX = 2,
} MI_ISP_AE_OpType_e;

typedef enum
{
    E_SS_AE_STATE_NORMAL = 0,
    E_SS_AE_STATE_PAUSE = 1,
    E_SS_AE_STATE_MAX = 2,
} MI_ISP_AE_SmStateType_e;

typedef enum
{
    E_SS_AE_MODE_A = 0,
    E_SS_AE_MODE_AV = 1,
    E_SS_AE_MODE_SV = 2,
    E_SS_AE_MODE_TV = 3,
    E_SS_AE_MODE_M = 4,
    E_SS_AE_MODE_MAX = 5,
} MI_ISP_AE_ModeType_e;

typedef enum
{
    E_SS_AE_WEIGHT_AVERAGE = 0,
    E_SS_AE_WEIGHT_CENTER = 1,
    E_SS_AE_WEIGHT_SPOT = 2,
    E_SS_AE_WEIGHT_MAX = 3,
} MI_ISP_AE_WinWeightModeType_e;

typedef enum
{
    E_SS_AE_FLICKER_TYPE_DISABLE = 0,
    E_SS_AE_FLICKER_TYPE_60HZ = 1,
    E_SS_AE_FLICKER_TYPE_50HZ = 2,
    E_SS_AE_FLICKER_TYPE_AUTO = 3,
    E_SS_AE_FLICKER_TYPE_MAX = 4,
} MI_ISP_AE_FlickerType_e;

typedef enum
{
    E_SS_AE_FLICKER_TYPE_DETECT_60HZ = 0,
    E_SS_AE_FLICKER_TYPE_DETECT_50HZ = 1,
    E_SS_AE_FLICKER_TYPE_DETECT_MAX = 2,
} MI_ISP_AE_FlickerDetectType_e;

struct MI_ISP_AE_FlickerExType_s
{
    MI_ISP_AE_Bool_e bEnable;
    MI_ISP_AE_OpType_e enOpType;
    MI_U8 u8AmpSensitivity;
    MI_U8 u8ScoreThd;
    MI_U8 uRefreshCycles;
    MI_U8 u8ValidTimesThd;
    MI_ISP_AE_FlickerDetectType_e eFlickerType;
};

typedef struct MI_ISP_AE_FlickerExType_s MI_ISP_AE_FlickerExType_t;

struct MI_ISP_AE_FlickerExInfoType_s
{
    MI_ISP_AE_Bool_e bIsEffective;
    MI_ISP_AE_FlickerDetectType_e eFlickerType;
    MI_U16 u16Score;
};

typedef struct MI_ISP_AE_FlickerExInfoType_s MI_ISP_AE_FlickerExInfoType_t;

typedef enum
{
    E_SS_AE_STRATEGY_BRIGHTTONE = 0,
    E_SS_AE_STRATEGY_DARKTONE = 1,
    E_SS_AE_STRATEGY_AUTO = 2,
    E_SS_AE_STRATEGY_MAX = 3,
} MI_ISP_AE_StrategyType_e;

struct MI_ISP_AE_HistWeightYType_s
{
    MI_U32 u32LumY;
    MI_U32 u32AvgY;
    MI_U32 u32Hits[128];
};

typedef struct MI_ISP_AE_HistWeightYType_s MI_ISP_AE_HistWeightYType_t;

struct MI_ISP_AE_ExpoValueType_s
{
    MI_U32 u32FNx10;
    MI_U32 u32SensorGain;
    MI_U32 u32ISPGain;
    MI_U32 u32US;
};

typedef struct MI_ISP_AE_ExpoValueType_s MI_ISP_AE_ExpoValueType_t;

struct MI_ISP_AE_ExpoInfoType_s
{
    MI_ISP_AE_Bool_e bIsStable;
    MI_ISP_AE_Bool_e bIsReachBoundary;
    MI_ISP_AE_ExpoValueType_t stExpoValueLong;
    MI_ISP_AE_ExpoValueType_t stExpoValueShort;
    MI_ISP_AE_HistWeightYType_t stHistWeightY;
    MI_U32 u32LVx10;
    MI_S32 s32BV;
    MI_U32 u32SceneTarget;
};

typedef struct MI_ISP_AE_ExpoInfoType_s MI_ISP_AE_ExpoInfoType_t;

struct MI_ISP_AE_EvCompType_s
{
    MI_S32 s32EV;
    MI_U32 u32Grad;
};

typedef struct MI_ISP_AE_EvCompType_s MI_ISP_AE_EvCompType_t;

struct MI_ISP_AE_IntpLutType_s
{
    MI_U16 u16NumOfPoints;
    MI_U32 u32Y[16];
    MI_U32 u32X[16];
};

typedef struct MI_ISP_AE_IntpLutType_s MI_ISP_AE_IntpLutType_t;

struct MI_ISP_AE_ConvSpeedParam_s
{
    MI_U32 u32SpeedX[4];
    MI_U32 u32SpeedY[4];
};

typedef struct MI_ISP_AE_ConvSpeedParam_s MI_ISP_AE_ConvSpeedParam_t;

struct MI_ISP_AE_ConvThdParam_s
{
    MI_U32 u32InThd;
    MI_U32 u32OutThd;
};

typedef struct MI_ISP_AE_ConvThdParam_s MI_ISP_AE_ConvThdParam_t;

struct MI_ISP_AE_ConvConditonType_s
{
    MI_ISP_AE_ConvThdParam_t stConvThrd;
    MI_ISP_AE_ConvSpeedParam_t stConvSpeed;
};

typedef struct MI_ISP_AE_ConvConditonType_s MI_ISP_AE_ConvConditonType_t;

struct MI_ISP_AE_ExpoLimitType_s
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

typedef struct MI_ISP_AE_ExpoLimitType_s MI_ISP_AE_ExpoLimitType_t;

struct MI_ISP_AE_ExpoPointParam_s
{
    MI_U32 u32FNumx10;
    MI_U32 u32Shutter;
    MI_U32 u32TotalGain;
    MI_U32 u32SensorGain;
};

typedef struct MI_ISP_AE_ExpoPointParam_s MI_ISP_AE_ExpoPointParam_t;

struct MI_ISP_AE_ExpoTableType_s
{
    MI_U32 u32NumPoints;
    MI_ISP_AE_ExpoPointParam_t stExpoTbl[16];
};

typedef struct MI_ISP_AE_ExpoTableType_s MI_ISP_AE_ExpoTableType_t;

struct MI_ISP_AE_WinWeightParam_s
{
    MI_U8 u8AverageTbl[1024];
    MI_U8 u8CenterTbl[1024];
    MI_U8 u8SpotTbl[1024];
};

typedef struct MI_ISP_AE_WinWeightParam_s MI_ISP_AE_WinWeightParam_t;

struct MI_ISP_AE_WinWeightType_s
{
    MI_ISP_AE_WinWeightModeType_e eTypeID;
    MI_ISP_AE_WinWeightParam_t stParaAPI;
};

typedef struct MI_ISP_AE_WinWeightType_s MI_ISP_AE_WinWeightType_t;

struct MI_ISP_AE_StrategyType_s
{
    MI_ISP_AE_StrategyType_e eAEStrategyMode;
    MI_U32 u32Weighting;
    MI_ISP_AE_IntpLutType_t stUpperOffset;
    MI_ISP_AE_IntpLutType_t stLowerOffset;
    MI_U32 u32BrightToneStrength;
    MI_U32 u32BrightToneSensitivity;
    MI_U32 u32DarkToneStrength;
    MI_U32 u32DarkToneSensitivity;
    MI_U32 u32AutoStrength;
    MI_U32 u32AutoSensitivity;
};

typedef struct MI_ISP_AE_StrategyType_s MI_ISP_AE_StrategyType_t;

typedef enum
{
    E_SS_AE_STRATEGY_EX_BRIGHTTONE = 0,
    E_SS_AE_STRATEGY_EX_DARKTONE = 1,
    E_SS_AE_STRATEGY_EX_HDRAUTO = 2,
} MI_ISP_AE_StrategyExPriority_e;

typedef enum
{
    E_SS_AE_STRATEGY_EX_COUNT = 0,
    E_SS_AE_STRATEGY_EX_TARGET = 1,
} MI_ISP_AE_StrategyExMode_e;

struct MI_ISP_AE_StrategyExType_s
{
    MI_ISP_AE_Bool_e bEnable;
    MI_ISP_AE_StrategyExMode_e eMode;
    MI_ISP_AE_StrategyExPriority_e ePriority;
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

typedef struct MI_ISP_AE_StrategyExType_s MI_ISP_AE_StrategyExType_t;

struct MI_ISP_AE_StrategyExAdvType_s
{
    MI_S16 u16WeightRatio1;
    MI_S16 u16WeightRatio2;
};

typedef struct MI_ISP_AE_StrategyExAdvType_s MI_ISP_AE_StrategyExAdvType_t;

struct MI_ISP_AE_StrategyExInfoType_s
{
    MI_U16 u16GMBlendRatio;
    MI_U16 u16UpperLimitTargetx10;
    MI_U16 u16LowerLimitTargetx10;
    MI_U16 u16BTCntPcntx10;
    MI_U16 u16DTCntPcntx10;
    MI_U16 u16BTYx10;
    MI_U16 u16DTYx10;
};

typedef struct MI_ISP_AE_StrategyExInfoType_s MI_ISP_AE_StrategyExInfoType_t;

struct MI_ISP_AE_RgbirAeType_s
{
    MI_ISP_AE_Bool_e bEnable;
    MI_U16 u16MaxYWithIR;
    MI_U16 u16MinISPGainCompRatio;
};

typedef struct MI_ISP_AE_RgbirAeType_s MI_ISP_AE_RgbirAeType_t;

struct MI_ISP_AE_HdrType_s
{
    MI_ISP_AE_IntpLutType_t stAeHdrRatio;
};

typedef struct MI_ISP_AE_HdrType_s MI_ISP_AE_HdrType_t;

struct MI_ISP_AE_StabilizerType_s
{
    MI_ISP_AE_Bool_e bEnable;
    MI_U16 u16DiffThd;
    MI_U16 u16Percent;
};

typedef struct MI_ISP_AE_StabilizerType_s MI_ISP_AE_StabilizerType_t;

struct MI_ISP_AE_DaynightInfoType_s
{
    MI_ISP_AE_Bool_e bD2N;
    MI_ISP_AE_Bool_e bN2D;
    MI_U32 u32N2D_VsbLtScore;
};

typedef struct MI_ISP_AE_DaynightInfoType_s MI_ISP_AE_DaynightInfoType_t;

struct MI_ISP_AE_DaynightDetectionType_s
{
    MI_ISP_AE_Bool_e bEnable;
    MI_S32 s32D2N_BvThd;
    MI_U32 u32N2D_VsbLtScoreThd;
};

typedef struct MI_ISP_AE_DaynightDetectionType_s MI_ISP_AE_DaynightDetectionType_t;

struct MI_ISP_AE_PowerLineType_s
{
    MI_ISP_AE_Bool_e bEnable;
    MI_U16 u16Ratio;
};

typedef struct MI_ISP_AE_PowerLineType_s MI_ISP_AE_PowerLineType_t;

struct MI_ISP_AE_LumaWgtType_s
{
    MI_ISP_AE_Bool_e bEnable;
    MI_ISP_AE_IntpLutType_t WeightLuma;
    MI_ISP_AE_IntpLutType_t WeightSatCnt;
    MI_U16 u2SatCntThd;
};

typedef struct MI_ISP_AE_LumaWgtType_s MI_ISP_AE_LumaWgtType_t;

struct MI_ISP_AE_PowerLineInfoType_s
{
    MI_S16 s2Direction;
    MI_U16 u2IsEffective;
    MI_U32 u4PreShutter;
};

typedef struct MI_ISP_AE_PowerLineInfoType_s MI_ISP_AE_PowerLineInfoType_t;

struct MI_ISP_AE_VerInfoType_s
{
    MI_U32 u32ReleaseDate;
    MI_U32 u32ReportID;
    MI_U8 u8Major;
    MI_U8 u8Minor;
    MI_U8 u8TestVer;
    MI_U8 u8Reserve;
};

typedef struct MI_ISP_AE_VerInfoType_s MI_ISP_AE_VerInfoType_t;

struct MI_ISP_AE_IrisAEType_s
{
    MI_ISP_AE_Bool_e bFn_ex_valid;
};

typedef struct MI_ISP_AE_IrisAEType_s MI_ISP_AE_IrisAEType_t;

#endif
