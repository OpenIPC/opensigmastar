#ifndef _DRV_CAM_AUTOWHITEBALANCE_H_
#define _DRV_CAM_AUTOWHITEBALANCE_H_

#include <pthread.h>
#include "hal_ms_isp.h"
#include "drv_ms_isp_hal.h"
#include "drv_cam_autoexposure.h"
#include "MsTypes.h"

struct __cam_awb_handle_t;
struct __camsensor_handle_t;

typedef struct __camsensor_handle_t camsensor_handle_t;

typedef enum
{
    AWB_SM_START = 0,
    AWB_SM_CAL = 1,
    AWB_SM_MANUAL = 2,
    AWB_SM_NIGHT = 3,
    AWB_SM_STOP = 4,
    AWB_SM_PAUSE = 5,
    AWB_SM_RESUME = 6,
    AWB_SM_END = 7,
} AWB_SM;

typedef enum
{
    AWB_MODE_AUTO = 0,
    AWB_MODE_MANUAL = 1,
    AWB_MODE_MODE_CALI = 2,
    AWB_MODE_END = 3,
} AWB_MODE;

typedef enum
{
    AWB_SCENE_DAYLIGHT = 0,
    AWB_SCENE_CLOUDY = 1,
    AWB_SCENE_SHADE = 2,
    AWB_SCENE_TUNGSTEN = 3,
    AWB_SCENE_FLUORESCENT = 4,
    AWB_SCENE_INCANDESCENT = 5,
    AWB_SCENE_FLASH = 6,
    AWB_SCENE_HORIZON = 7,
    AWB_SCENE_BACKLIGHT = 8,
    AWB_SCENE_BEACH = 9,
    AWB_SCENE_FIREWORKS = 10,
    AWB_SCENE_LANDSCAPE = 11,
    AWB_SCENE_MACRO = 12,
    AWB_SCENE_NIGHT = 13,
    AWB_SCENE_PARTY = 14,
    AWB_SCENE_PORTRAIT = 15,
    AWB_SCENE_SPORTS = 16,
    AWB_SCENE_SUNSET = 17,
    AWB_SCENE_AQUARIUM = 18,
    AWB_SCENE_FOLIAGE = 19,
} AWB_SCENE;

enum AWB_CONTROL_MODE_
{
    AWB_CONTROL_OFF = 0,
    AWB_CONTROL_AUTO = 1,
    AWB_CONTROL_SUNLIGHT = 2,
    AWB_CONTROL_CLOUDY = 3,
    AWB_CONTROL_SHADE = 4,
    AWB_CONTROL_TUNGSTEN = 5,
    AWB_CONTROL_FLUORESCENT = 6,
    AWB_CONTROL_INCANDESCENT = 7,
    AWB_CONTROL_FLASH = 8,
    AWB_CONTROL_HORIZON = 9,
    AWB_CONTROL_MANUAL = 10,
    AWB_CONTROL_NUM = 11,
};

typedef enum AWB_CONTROL_MODE_ AWB_CONTROL_MODE;
struct AWB_GAIN_
{
    u32 Rgain;
    u32 Ggain;
    u32 Bgain;
};

typedef struct AWB_GAIN_ AWB_GAIN;
struct AWB_ISP_GAIN_
{
    u32 Rgain;
    u32 Grgain;
    u32 Gbgain;
    u32 Bgain;
};

typedef struct AWB_ISP_GAIN_ AWB_ISP_GAIN;
struct AWB_RBGAIN_
{
    u16 Rgain;
    u16 Bgain;
};

typedef struct AWB_RBGAIN_ AWB_RBGAIN;
typedef enum
{
    AWB_OP_NORMAL = 0,
    AWB_OP_SUM = 1,
    AWB_OP_CALI = 2,
    AWB_OP_TUNING = 3,
} AWB_OP_MODE;

typedef enum
{
    AWB_ALG_DEFAULT = 0,
    AWB_ALG_ADVANCE = 1,
    AWB_ALG_NUM = 2,
} AWB_ALG_MODE;

struct _AWB_LIGHT_AREA
{
    s32 P0_X;
    s32 P0_Y;
    s32 P1_X;
    s32 P1_Y;
    s32 P2_X;
    s32 P2_Y;
    s32 P3_X;
    s32 P3_Y;
};

typedef struct _AWB_LIGHT_AREA AWB_LIGHT_AREA;
struct _AWB_LIGHT_USER
{
    bool bEnable;
    bool bExclude;
    u16 LvValue;
};

typedef struct _AWB_LIGHT_USER AWB_LIGHT_USER;
struct _AWB_CT_CURVE
{
    u16 ColorTemp;
    u16 Rgain;
    u16 Grgain;
    u16 Gbgain;
    u16 Bgain;
};

typedef struct _AWB_CT_CURVE AWB_CT_CURVE;
typedef struct
{
    u16 u2LumMax;
    u16 u2LumMin;
} AWB_USER_SETTING;

typedef struct
{
    u8 uDither;
    u8 uBeforeNoise;
} AWB_GAIN_CONFIG;

struct AWB_LIGHT_COUNT_
{
    u32 u4Count;
    u32 u4Weight;
    u32 u4AvgR;
    u32 u4AvgG;
    u32 u4AvgB;
};

typedef struct AWB_LIGHT_COUNT_ AWB_LIGHT_COUNT;
struct AWB_COMPENSATE_CFG_
{
    u16 u2Threshold;
    u16 u2Ratio;
};

typedef struct AWB_COMPENSATE_CFG_ AWB_COMPENSATE_CFG;
struct AWB_PURECOLOR_CFG_
{
    u16 u2Enable;
    u16 u2Threshold;
    u16 u2Weight;
    u16 u2GMin;
    u16 u2GMax;
    u16 u2LvMin;
    u16 u2LvMax;
    u16 u2TargetCT1;
    u16 u2TargetCT2;
    u16 u2CTindx;
    u16 u2CTindx2;
    u16 u2Reserve;
};

typedef struct AWB_PURECOLOR_CFG_ AWB_PURECOLOR_CFG;
struct AWB_PRE_GAIN_
{
    u32 u4Confidence;
    u32 u4FrameCnt;
    u32 Rgain;
    u32 Bgain;
};

typedef struct AWB_PRE_GAIN_ AWB_PRE_GAIN;
enum AWB_API_STATE
{
    AWB_API_STATE_NORMAL = 0,
    AWB_API_STATE_PAUSE = 1,
};

typedef enum AWB_API_STATE AWB_API_STATE;
enum AWB_API_MODE
{
    AWB_API_MODE_AUTO = 0,
    AWB_API_MODE_MANUAL = 1,
};

typedef enum AWB_API_MODE AWB_API_MODE;
struct MWB_GAIN_
{
    u16 u2Rgain;
    u16 u2Grgain;
    u16 u2Gbgain;
    u16 u2Bgain;
};

typedef struct MWB_GAIN_ MWB_GAIN;
struct _MWB_ATTR_S
{
    u16 u2Rgain;
    u16 u2Grgain;
    u16 u2Gbgain;
    u16 u2Bgain;
};

typedef struct _MWB_ATTR_S MWB_ATTR_S;
struct _AWB_ATTR_S
{
    u16 u2Speed;
    u16 u2LvWeightEn;
    u16 u2LvWeight[10][18];
    u16 u2PreferRRatioEn;
    u16 u2PreferRRatio[10][18];
    u16 u2PreferBRatio[10][18];
};

typedef struct _AWB_ATTR_S AWB_ATTR_S;
struct _AWB_INFO_S
{
    u16 u2Rgain;
    u16 u2Grgain;
    u16 u2Gbgain;
    u16 u2Bgain;
    u16 u2ColorTemp;
};

typedef struct _AWB_INFO_S AWB_INFO_S;
typedef enum
{
    AWB_CT_LIMIT_AUTO = 0,
    AWB_CT_LIMIT_MANUAL = 1,
    AWB_CT_LIMIT_NUM = 2,
} AWB_CT_LIMIT_TYPE;

struct _AWB_CT_LIMIT_ATTR_S
{
    bool bEnable;
    AWB_CT_LIMIT_TYPE eOpType;
    u16 u2HighRgLimit;
    u16 u2HighBgLimit;
    u16 u2LowRgLimit;
    u16 u2LowBgLimit;
};

typedef struct _AWB_CT_LIMIT_ATTR_S AWB_CT_LIMIT_ATTR_S;
struct _AWB_WHITE_LT_S
{
    u16 u2WhiteRgain;
    u16 u2WhiteBgain;
    u16 u2LvValue;
    u8 uAreaSize;
    bool bExclude;
};

typedef struct _AWB_WHITE_LT_S AWB_WHITE_LT_S;
struct _AWB_EXTRA_LT_S
{
    bool bEnable;
    AWB_WHITE_LT_S pUserArea[4];
};

typedef struct _AWB_EXTRA_LT_S AWB_EXTRA_LT_S;
struct _AWB_CALIB_GLOBAL_S
{
    u16 u2RefColorTemp;
    u16 Rgain;
    u16 Bgain;
};

typedef struct _AWB_CALIB_GLOBAL_S AWB_CALIB_GLOBAL_S;
struct _AWB_LT_WEIGHT_S
{
    u16 u2ColorTemp;
    u8 uLvValue;
    u8 uWeight;
};

typedef struct _AWB_LT_WEIGHT_S AWB_LT_WEIGHT_S;
struct _AWB_CT_CALIB_S
{
    u16 u2StartIdx;
    u16 u2EndIdx;
    u16 u2CtParams[40];
};

typedef struct _AWB_CT_CALIB_S AWB_CT_CALIB_S;
typedef enum
{
    AWB_UNIT_CALIB_GOLDEN_H = 0,
    AWB_UNIT_CALIB_GOLDEN_L = 1,
    AWB_UNIT_CALIB_H = 2,
    AWB_UNIT_CALIB_L = 3,
    AWB_UNIT_CALIB_VERIFY = 4,
    AWB_UNIT_CALIB_NUM = 5,
} AWB_UNIT_CALIB_STATE;

struct _AWB_UNIT_CALIB_GAIN_S
{
    u16 u2HighRg;
    u16 u2HighBg;
    u16 u2LowRg;
    u16 u2LowBg;
};

typedef struct _AWB_UNIT_CALIB_GAIN_S AWB_UNIT_CALIB_GAIN_S;
struct _AWB_UNIT_CALIB_ATTR_S
{
    u32 u4HighCT;
    u32 u4LowCT;
    u32 u4CaliNum;
    AWB_UNIT_CALIB_GAIN_S sGolden;
    AWB_UNIT_CALIB_GAIN_S sModule;
};

typedef struct _AWB_UNIT_CALIB_ATTR_S AWB_UNIT_CALIB_ATTR_S;
struct AWB_RGBG_RATIO_STATIS
{
    u32 u4rg_ratio;
    u32 u4bg_ratio;
};

typedef struct AWB_RGBG_RATIO_STATIS AWB_RGBG_RATIO_STATIS;
typedef void (*AWB_TESTPIN)(struct __cam_awb_handle_t *);
typedef int (*AWB_StateMachine)(struct __cam_awb_handle_t *);
typedef int (*AWB_StateMachineCB)(struct __cam_awb_handle_t *);
typedef int (*AWB_InitParameters)(struct __cam_awb_handle_t *);
typedef int (*AWB_InitCaliParam)(struct __cam_awb_handle_t *, bool);
typedef int (*AWB_SetGain)(struct __cam_awb_handle_t *, AWB_GAIN);
typedef int (*AWB_GetGain)(struct __cam_awb_handle_t *, AWB_GAIN *);
typedef int (*AWB_ApplyGain)(struct __cam_awb_handle_t *);
typedef int (*AWB_SetApiState)(struct __cam_awb_handle_t *, AWB_API_STATE);
typedef int (*AWB_GetApiState)(struct __cam_awb_handle_t *, AWB_API_STATE *);
typedef int (*AWB_SetApiMode)(struct __cam_awb_handle_t *, AWB_API_MODE);
typedef int (*AWB_GetApiMode)(struct __cam_awb_handle_t *, AWB_API_MODE *);
typedef int (*AWB_SetMode)(struct __cam_awb_handle_t *, AWB_MODE);
typedef int (*AWB_GetOpMode)(struct __cam_awb_handle_t *, u16 *);
typedef int (*AWB_SetOpMode)(struct __cam_awb_handle_t *, AWB_OP_MODE);
typedef int (*AWB_SetScene)(struct __cam_awb_handle_t *, AWB_SCENE);
typedef int (*AWB_SetFastMode)(struct __cam_awb_handle_t *, bool);
typedef int (*AWB_SetAWBWin)(struct __cam_awb_handle_t *, ISP_AEAWB_WIN);
typedef u8 (*AWB_WaitAWBStable)(struct __cam_awb_handle_t *);
typedef u8 (*AWB_IsStable)(struct __cam_awb_handle_t *);
typedef bool (*AWB_isConverged)(struct __cam_awb_handle_t *);
typedef int (*AWB_Pause)(struct __cam_awb_handle_t *);
typedef int (*AWB_Resume)(struct __cam_awb_handle_t *);
typedef bool (*AWB_GetLockStatus)(struct __cam_awb_handle_t *);
typedef bool (*AWB_GetLockSupport)(struct __cam_awb_handle_t *);
typedef int (*AWB_SetConvergeSpeed)(struct __cam_awb_handle_t *, u16);
typedef int (*AWB_GetConvergeSpeed)(struct __cam_awb_handle_t *, u16 *);
typedef int (*AWB_GetConvergeThd)(struct __cam_awb_handle_t *, u8 *);
typedef int (*AWB_SetConvergeThd)(struct __cam_awb_handle_t *, u8);
typedef int (*AWB_SetControlMode)(struct __cam_awb_handle_t *, u16);
typedef int (*AWB_GetControlMode)(struct __cam_awb_handle_t *, u16 *);
typedef int (*AWB_CalcSumGain)(struct __cam_awb_handle_t *);
typedef int (*AWB_GetStatistics)(struct __cam_awb_handle_t *);
typedef int (*AWB_Process)(struct __cam_awb_handle_t *);
typedef int (*AWB_SetCalibrationData)(struct __cam_awb_handle_t *, u32 *, u16);
typedef int (*AWB_GetDebugInfo)(struct __cam_awb_handle_t *, void *);
typedef int (*AWB_SetDebugInfoByItem)(struct __cam_awb_handle_t *, void *, u32);
typedef int (*AWB_GetDebugInfoByItem)(struct __cam_awb_handle_t *, void *, u32);
typedef int (*AWB_GetParamFromCfg)(struct __cam_awb_handle_t *);
typedef int (*AWB_SetParamToCfg)(struct __cam_awb_handle_t *);
typedef int (*AWB_Enable)(struct __cam_awb_handle_t *);
typedef int (*AWB_Disable)(struct __cam_awb_handle_t *);
typedef int (*AWB_GetSMState)(struct __cam_awb_handle_t *);
typedef void (*AWB_GetDebugLevel)(struct __cam_awb_handle_t *);
typedef void (*AWB_SetDebugParam)(struct __cam_awb_handle_t *);
typedef int (*AWB_SetCheckingIROff)(struct __cam_awb_handle_t *, bool);
typedef int (*AWB_SetAllGain)(struct __cam_awb_handle_t *, MWB_GAIN);
typedef int (*AWB_GetAwbAttr)(struct __cam_awb_handle_t *, AWB_ATTR_S *);
typedef int (*AWB_SetAwbAttr)(struct __cam_awb_handle_t *, AWB_ATTR_S *);
typedef int (*AWB_GetMwbAttr)(struct __cam_awb_handle_t *, MWB_ATTR_S *);
typedef int (*AWB_SetMwbAttr)(struct __cam_awb_handle_t *, MWB_ATTR_S *);
typedef int (*AWB_GetColorTemp)(struct __cam_awb_handle_t *, u16 *);
typedef int (*AWB_GetDayNightSwitchIndex)(struct __cam_awb_handle_t *, s32 *);
typedef int (*AWB_GetWBIspGain)(struct __cam_awb_handle_t *, AWB_ISP_GAIN *);
typedef int (*AWB_GetGainStrength)(struct __cam_awb_handle_t *, u8 *, u8 *);
typedef int (*AWB_SetGainStrength)(struct __cam_awb_handle_t *, u8, u8);
typedef int (*AWB_GetLightAreaScale)(struct __cam_awb_handle_t *, u8 *);
typedef int (*AWB_SetLightAreaScale)(struct __cam_awb_handle_t *, u8);
typedef int (*AWB_GetCalibGlobalAttr)(struct __cam_awb_handle_t *, AWB_CALIB_GLOBAL_S *);
typedef int (*AWB_SetCalibGlobalAttr)(struct __cam_awb_handle_t *, AWB_CALIB_GLOBAL_S);
typedef int (*AWB_GetUserExtraArea)(struct __cam_awb_handle_t *, AWB_EXTRA_LT_S *);
typedef int (*AWB_SetUserExtraArea)(struct __cam_awb_handle_t *, AWB_EXTRA_LT_S);
typedef int (*AWB_GetCtHighLow)(struct __cam_awb_handle_t *, u16 *, u16 *);
typedef int (*AWB_SetCtHighLow)(struct __cam_awb_handle_t *, u16, u16);
typedef int (*AWB_GetCtLimit)(struct __cam_awb_handle_t *, AWB_CT_LIMIT_ATTR_S *);
typedef int (*AWB_SetCtLimit)(struct __cam_awb_handle_t *, AWB_CT_LIMIT_ATTR_S);
typedef int (*AWB_GetCtWeight)(struct __cam_awb_handle_t *, u16, u8, u8 *);
typedef int (*AWB_SetCtWeight)(struct __cam_awb_handle_t *, u16, u8, u8);
typedef int (*AWB_GetCTCalibParam)(struct __cam_awb_handle_t *, AWB_CT_CALIB_S *);
typedef int (*AWB_SetCTCalibParam)(struct __cam_awb_handle_t *, AWB_CT_CALIB_S *);
typedef int (*AWB_GetUnitCalibGain)(struct __cam_awb_handle_t *, u16 *, u16 *);
typedef int (*AWB_DoUnitCalibration)(struct __cam_awb_handle_t *, AWB_UNIT_CALIB_STATE, AWB_UNIT_CALIB_ATTR_S *);
typedef int (*AWB_ApplyUnitCalibration)(struct __cam_awb_handle_t *, AWB_UNIT_CALIB_ATTR_S *);
typedef int (*AWB_VerifyUnitCalibration)(struct __cam_awb_handle_t *, AWB_UNIT_CALIB_ATTR_S *);
typedef int (*AWB_GetCTStatistics)(struct __cam_awb_handle_t *, u16 *, u16 *, u16 *, u16 *);
typedef int (*AWB_GetLvColorTempWeight)(struct __cam_awb_handle_t *, u16, u16 *);
typedef int (*AWB_SetLvColorTempWeight)(struct __cam_awb_handle_t *, u16, u16 *);
typedef int (*AWB_GetPreferRRatio)(struct __cam_awb_handle_t *, u16, u16 *);
typedef int (*AWB_SetPreferRRatio)(struct __cam_awb_handle_t *, u16, u16 *);
typedef int (*AWB_GetPreferBRatio)(struct __cam_awb_handle_t *, u16, u16 *);
typedef int (*AWB_SetPreferBRatio)(struct __cam_awb_handle_t *, u16, u16 *);
typedef int (*AWB_GetWpWeight)(struct __cam_awb_handle_t *, u16 *);
typedef int (*AWB_SetWpWeight)(struct __cam_awb_handle_t *, u16 *);
struct __cam_awb_handle_t
{
    AWB_TESTPIN pAWB_TESTPIN;
    AWB_SetApiState pAWB_SetApiState;
    AWB_GetApiState pAWB_GetApiState;
    AWB_SetApiMode pAWB_SetApiMode;
    AWB_GetApiMode pAWB_GetApiMode;
    AWB_SetMode pAWB_SetMode;
    AWB_GetOpMode pAWB_GetOpMode;
    AWB_SetOpMode pAWB_SetOpMode;
    AWB_SetScene pAWB_SetScene;
    AWB_SetFastMode pAWB_SetFastMode;
    AWB_SetAWBWin pAWB_SetAWBWin;
    AWB_SetConvergeSpeed pAWB_SetConvergeSpeed;
    AWB_GetConvergeSpeed pAWB_GetConvergeSpeed;
    AWB_WaitAWBStable pAWB_WaitAWBStable;
    AWB_isConverged pAWB_isConverged;
    AWB_IsStable pAWB_IsStable;
    AWB_SetControlMode pAWB_SetControlMode;
    AWB_GetControlMode pAWB_GetControlMode;
    AWB_GetLockStatus pAWB_GetLockStatus;
    AWB_GetLockSupport pAWB_GetLockSupport;
    AWB_SetCheckingIROff pAWB_SetCheckingIROff;
    AWB_Pause pAWB_Pause;
    AWB_Resume pAWB_Resume;
    AWB_Enable pAWB_Enable;
    AWB_Disable pAWB_Disable;
    AWB_GetSMState pAWB_GetSMState;
    AWB_GetStatistics pAWB_GetStatistics;
    AWB_Process pAWB_Process;
    AWB_CalcSumGain pAWB_CalcSumGain;
    AWB_StateMachine pAWB_StateMachine;
    AWB_StateMachineCB pAWB_StateMachineCB;
    AWB_InitParameters pAWB_InitParameters;
    AWB_InitCaliParam pAWB_InitCaliParam;
    AWB_SetGain pAWB_SetGain;
    AWB_GetGain pAWB_GetGain;
    AWB_ApplyGain pAWB_ApplyGain;
    AWB_SetCalibrationData pAWB_SetCalibrationData;
    AWB_GetConvergeThd pAWB_GetConvergeThd;
    AWB_SetConvergeThd pAWB_SetConvergeThd;
    AWB_SetAllGain pAWB_SetAllGain;
    AWB_GetAwbAttr pAWB_GetAwbAttr;
    AWB_SetAwbAttr pAWB_SetAwbAttr;
    AWB_GetMwbAttr pAWB_GetMwbAttr;
    AWB_SetMwbAttr pAWB_SetMwbAttr;
    AWB_GetColorTemp pAWB_GetColorTemp;
    AWB_GetDayNightSwitchIndex pAWB_GetDayNightSwitchIndex;
    AWB_GetGainStrength pAWB_GetGainStrength;
    AWB_SetGainStrength pAWB_SetGainStrength;
    AWB_GetWBIspGain pAWB_GetWBIspGain;
    AWB_GetLightAreaScale pAWB_GetLightAreaScale;
    AWB_SetLightAreaScale pAWB_SetLightAreaScale;
    AWB_GetCalibGlobalAttr pAWB_GetCalibGlobalAttr;
    AWB_SetCalibGlobalAttr pAWB_SetCalibGlobalAttr;
    AWB_GetUserExtraArea pAWB_GetUserExtraArea;
    AWB_SetUserExtraArea pAWB_SetUserExtraArea;
    int (*pAWB_GetAwbAlgType)(struct __cam_awb_handle_t *, u16 *);
    int (*pAWB_SetAwbAlgType)(struct __cam_awb_handle_t *, u16);
    AWB_GetCtHighLow pAWB_GetCtHighLow;
    AWB_SetCtHighLow pAWB_SetCtHighLow;
    AWB_GetCtLimit pAWB_GetCtLimit;
    AWB_SetCtLimit pAWB_SetCtLimit;
    AWB_GetCtWeight pAWB_GetCtWeight;
    AWB_SetCtWeight pAWB_SetCtWeight;
    AWB_GetCTCalibParam pAWB_GetCTCalibParam;
    AWB_SetCTCalibParam pAWB_SetCTCalibParam;
    AWB_GetUnitCalibGain pAWB_GetUnitCalibGain;
    AWB_DoUnitCalibration pAWB_DoUnitCalibration;
    AWB_ApplyUnitCalibration pAWB_ApplyUnitCalibration;
    AWB_VerifyUnitCalibration pAWB_VerifyUnitCalibration;
    AWB_GetCTStatistics pAWB_GetCTStatistics;
    AWB_GetLvColorTempWeight pAWB_GetLvColorTempWeight;
    AWB_SetLvColorTempWeight pAWB_SetLvColorTempWeight;
    AWB_GetPreferRRatio pAWB_GetPreferRRatio;
    AWB_SetPreferRRatio pAWB_SetPreferRRatio;
    AWB_GetPreferBRatio pAWB_GetPreferBRatio;
    AWB_SetPreferBRatio pAWB_SetPreferBRatio;
    AWB_GetWpWeight pAWB_GetWpWeight;
    AWB_SetWpWeight pAWB_SetWpWeight;
    u32 (*release)(struct __cam_awb_handle_t *);
    AWB_GetDebugInfo pAWB_GetDebugInfo;
    AWB_SetDebugInfoByItem pAWB_SetDebugInfoByItem;
    AWB_GetDebugInfoByItem pAWB_GetDebugInfoByItem;
    AWB_GetParamFromCfg pAWB_GetParamFromCfg;
    AWB_SetParamToCfg pAWB_SetParamToCfg;
    AWB_GetDebugLevel pAWB_GetDebugLevel;
    AWB_SetDebugParam pAWB_SetDebugParam;
    AWB_SM eAwbState;
    AWB_SM eAwbStateCurrent;
    AWB_PRE_GAIN asPreGain[8];
    AWB_RBGAIN asLightGain[10];
    AWB_GAIN sCurGain;
    AWB_GAIN sApplyGain;
    AWB_GAIN sCTGain;
    AWB_ISP_GAIN sCurIspGain;
    u16 u2CaliLightNum;
    AWB_RBGAIN asCaliGain[4];
    AWB_LIGHT_AREA *pLightArea;
    AWB_LIGHT_AREA *pSpecialArea;
    AWB_RBGAIN *pPresetGain;
    AWB_CT_CURVE *pCtCurve;
    u32 u4SyncFrameCnt;
    u32 u4FrameCntDiffThd;
    u32 u4ChkWpWeight[10];
    AWB_LIGHT_COUNT sLightCount[10];
    AWB_LIGHT_COUNT sSpecialCount[5];
    u32 u4NoFoundCount;
    u32 u4TotalCount;
    u8 uRefWPInd;
    u8 uLightFirst;
    u8 uLightSecond;
    u8 uLightThird;
    u8 uPreLightFirst;
    u8 uPreLightSecond;
    u8 uLightNum;
    u8 uLightStart;
    u8 uLightEnd;
    u16 u2LumMax;
    u16 u2LumMin;
    u16 u2CnvgThd;
    u16 u2CnvgOutThd;
    u16 u2CountThd;
    u16 u2Speed;
    u32 u4LvValue;
    u16 u2SpecialCase;
    u16 u2SpecialNum;
    u16 u2IROffYmin;
    u16 u2IROffRatio;
    u16 u2IROffCountThd;
    u32 u4IROffCount;
    u32 u4IROffTotalCount;
    u16 u2IROffStableThd;
    u16 u2IROffStableCnt;
    bool IsIROff;
    bool bCheckIROff;
    u16 u2SubSampleX;
    u16 u2SubSampleY;
    u16 u2StatisW;
    u16 u2StatisH;
    u8 uMixThirdThd;
    bool bEnableAvgRGB;
    u16 u2LowLuxThd;
    u16 **pLtCoordinate;
    u16 u2LtCoordXMax;
    u16 u2LtCoordYMax;
    AWB_USER_SETTING UserSetting;
    AWB_GAIN_CONFIG sGainConfig;
    AWB_OP_MODE eAwbOpMode;
    AWB_MODE eAwbMode;
    AWB_ALG_MODE eAwbAlgMode;
    AWB_SCENE eAwbSceneMode;
    AWB_CONTROL_MODE eAwbCtrlMode;
    u16 u2PreGainIdx;
    u8 IsStable;
    bool bFastMode;
    u8 uDbgLevel;
    u8 uDbgApi;
    u8 uDbgPrefer;
    u8 uRGStrength;
    u8 uBGStrength;
    bool bDoInitFrameCnt;
    u32 u4InitFrameCnt;
    u8 uDoFastAWBThr;
    bool bDebugInfoShow;
    bool bEnableUserArea;
    AWB_LIGHT_COUNT sUserCount[4];
    AWB_WHITE_LT_S sUserArea[4];
    u8 uUserLightFirst;
    AWB_API_STATE eAwbApiState;
    AWB_API_MODE eAwbApiMode;
    AWB_ATTR_S sAwbAttr;
    MWB_ATTR_S sMwbAttr;
    AWB_EXTRA_LT_S sExtraAttr;
    AWB_CT_LIMIT_ATTR_S sCtLimitAttr;
    AWB_CALIB_GLOBAL_S sCalibGlobalAttr;
    u16 u2ColorTemp;
    u16 u2ColorTempUnit;
    u16 u2HighCT;
    u16 u2LowCT;
    u16 u2AreaXMax;
    u16 u2AreaXMin;
    u16 u2AreaYMax;
    u16 u2AreaYMin;
    u16 u2AreaSizeMax;
    u8 uAreaScaleMax;
    u8 uAreaScale;
    AWB_CT_CALIB_S sCtCalibAttr;
    bool bForceUpdate;
    bool bWpWeightEnable;
    u16 u2StatisBlkValidX;
    u16 u2StatisBlkValidY;
    u16 u2StatisBlkValidLowLuxX;
    u16 u2StatisBlkValidLowLuxY;
    u32 u4ProcessFrameCount;
    u32 u4IntervalFrameCount;
    pthread_mutex_t CmdMutex;
    pthread_cond_t CmdCond;
    struct __camsensor_handle_t *sensor;
    isp_hal_handle_t *isp_hal;
    cam_ae_handle_t *ae;
};

typedef struct __cam_awb_handle_t cam_awb_handle_t;
u32 awb_handle_init(void *, isp_hal_handle_t *, cam_ae_handle_t *, struct __camsensor_handle_t *);
u32 awb_handle_release(struct __cam_awb_handle_t *);

#endif
