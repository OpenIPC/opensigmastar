#ifndef _MHAL_CHIP_COMMON_ISPALGO_DRV_INC_CAMALGO_DRV_CAM_AUTOWHITEBALANCE_H_
#define _MHAL_CHIP_COMMON_ISPALGO_DRV_INC_CAMALGO_DRV_CAM_AUTOWHITEBALANCE_H_

#include "../../../hal/infinity6b0/inc/camalgo/calibration_api.h"
#include "../../../hal/infinity6b0/inc/camalgo/iq_apiset.h"
#include "../../pub/drv_ms_rwcfg.h"
#include "../../pub/isp_3a_if.h"

typedef enum
{
    AWB_SM_START = 0,
    AWB_SM_CAL = 1,
    AWB_SM_MANUAL = 2,
    AWB_SM_CTMANUAL = 3,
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
    short unsigned int Rgain;
    short unsigned int Ggain;
    short unsigned int Bgain;
};

typedef struct AWB_GAIN_ AWB_GAIN;

struct AWB_ISP_GAIN_
{
    unsigned int Rgain;
    unsigned int Grgain;
    unsigned int Gbgain;
    unsigned int Bgain;
};

typedef struct AWB_ISP_GAIN_ AWB_ISP_GAIN;

struct AWB_RBGAIN_
{
    short unsigned int Rgain;
    short unsigned int Bgain;
};

typedef struct AWB_RBGAIN_ AWB_RBGAIN;

typedef enum
{
    AWB_ALG_GRAYWORLD = 0,
    AWB_ALG_NORMAL = 1,
    AWB_ALG_BALANCE = 2,
    AWB_ALG_FOCUS = 3,
    AWB_ALG_NUM = 4,
} AWB_ALG_MODE;

typedef enum
{
    AWB_ADV_DEFAULT = 0,
    AWB_ADV_ADVANCE = 1,
    AWB_ADV_NUM = 2,
} AWB_ADV_MODE;

struct _AWB_LIGHT_AREA
{
    int P0_X;
    int P0_Y;
    int P1_X;
    int P1_Y;
    int P2_X;
    int P2_Y;
    int P3_X;
    int P3_Y;
};

typedef struct _AWB_LIGHT_AREA AWB_LIGHT_AREA;

struct _AWB_LIGHT_USER
{
    MS_CAM_BOOL bEnable;
    MS_CAM_BOOL bExclude;
    short unsigned int LvValue;
};

typedef struct _AWB_LIGHT_USER AWB_LIGHT_USER;

struct _AWB_CT_CURVE
{
    short unsigned int ColorTemp;
    short unsigned int Rgain;
    short unsigned int Grgain;
    short unsigned int Gbgain;
    short unsigned int Bgain;
};

typedef struct _AWB_CT_CURVE AWB_CT_CURVE;

typedef struct
{
    short unsigned int u2LumMax;
    short unsigned int u2LumMin;
} AWB_USER_SETTING;

typedef struct
{
    unsigned char uDither;
    unsigned char uBeforeNoise;
} AWB_GAIN_CONFIG;

struct AWB_LIGHT_COUNT_
{
    unsigned int u4Count;
    unsigned int u4RegionCount;
    unsigned int u4Weight;
    unsigned int u4SumR;
    unsigned int u4SumG;
    unsigned int u4SumB;
};

typedef struct AWB_LIGHT_COUNT_ AWB_LIGHT_COUNT;

struct AWB_PURECOLOR_CFG_
{
    short unsigned int u2Enable;
    short unsigned int u2Threshold;
    short unsigned int u2Weight;
    short unsigned int u2GMin;
    short unsigned int u2GMax;
    short unsigned int u2LvMin;
    short unsigned int u2LvMax;
    short unsigned int u2TargetCT1;
    short unsigned int u2TargetCT2;
    short unsigned int u2CTindx;
    short unsigned int u2CTindx2;
    short unsigned int u2Reserve;
};

typedef struct AWB_PURECOLOR_CFG_ AWB_PURECOLOR_CFG;

struct AWB_PRE_GAIN_
{
    unsigned int u4Confidence;
    unsigned int u4FrameCnt;
    unsigned int Rgain;
    unsigned int Bgain;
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
    AWB_API_MODE_CTMANUAL = 2,
};

typedef enum AWB_API_MODE AWB_API_MODE;

struct MWB_GAIN_
{
    short unsigned int u2Rgain;
    short unsigned int u2Grgain;
    short unsigned int u2Gbgain;
    short unsigned int u2Bgain;
};

typedef struct MWB_GAIN_ MWB_GAIN;

struct _MWB_ATTR_S
{
    short unsigned int u2Rgain;
    short unsigned int u2Grgain;
    short unsigned int u2Gbgain;
    short unsigned int u2Bgain;
};

typedef struct _MWB_ATTR_S MWB_ATTR_S;

struct _AWB_ATTR_S
{
    unsigned char uSpeed;
    short unsigned int u2LvWeightEn;
    short unsigned int u2LvWeight[10][18];
    short unsigned int u2PreferRRatioEn;
    short unsigned int u2PreferRRatio[10][18];
    short unsigned int u2PreferBRatio[10][18];
};

typedef struct _AWB_ATTR_S AWB_ATTR_S;

struct _AWB_CT_LIMIT_ATTR_S
{
    short unsigned int u2MaxRgain;
    short unsigned int u2MinRgain;
    short unsigned int u2MaxBgain;
    short unsigned int u2MinBgain;
};

typedef struct _AWB_CT_LIMIT_ATTR_S AWB_CT_LIMIT_ATTR_S;

struct _AWB_WHITE_LT_S
{
    short unsigned int u2WhiteRgain;
    short unsigned int u2WhiteBgain;
    short unsigned int u2LvValue;
    unsigned char uAreaSize;
    MS_CAM_BOOL bExclude;
};

typedef struct _AWB_WHITE_LT_S AWB_WHITE_LT_S;

struct _AWB_EXTRA_LT_S
{
    MS_CAM_BOOL bEnable;
    AWB_WHITE_LT_S pUserArea[4];
};

typedef struct _AWB_EXTRA_LT_S AWB_EXTRA_LT_S;

struct _AWB_CALIB_GLOBAL_S
{
    short unsigned int u2RefColorTemp;
    short unsigned int Rgain;
    short unsigned int Bgain;
};

typedef struct _AWB_CALIB_GLOBAL_S AWB_CALIB_GLOBAL_S;

struct _AWB_CT_CALIB_S
{
    short unsigned int u2StartIdx;
    short unsigned int u2EndIdx;
    short unsigned int u2CtParams[40];
};

typedef struct _AWB_CT_CALIB_S AWB_CT_CALIB_S;

struct _AWB_CT_PARAMS_S
{
    short unsigned int u2CtParams[40];
};

typedef struct _AWB_CT_PARAMS_S AWB_CT_PARAMS_S;

struct _AWB_UNIT_CALIB_GAIN_S
{
    short unsigned int u2HighRg;
    short unsigned int u2HighBg;
    short unsigned int u2LowRg;
    short unsigned int u2LowBg;
};

typedef struct _AWB_UNIT_CALIB_GAIN_S AWB_UNIT_CALIB_GAIN_S;

struct _AWB_UNIT_CALIB_ATTR_S
{
    unsigned int u4HighCT;
    unsigned int u4LowCT;
    unsigned int u4CaliNum;
    AWB_UNIT_CALIB_GAIN_S sGolden;
    AWB_UNIT_CALIB_GAIN_S sModule;
};

typedef struct _AWB_UNIT_CALIB_ATTR_S AWB_UNIT_CALIB_ATTR_S;

struct _AWB_MULTI_LS_ATTR_S
{
    MS_CAM_BOOL bEnable;
    unsigned char uSensitive;
    unsigned char uCaliStrength;
    short unsigned int u2CcmForLow[9];
    short unsigned int u2CcmForHigh[9];
    MS_CAM_BOOL bMultiLSDetected;
    MS_CAM_BOOL bApiCcmUpdate;
    unsigned char uFisrtLSInd;
    unsigned char uSecondLSInd;
    signed char Rratio_Target;
    signed char Bratio_Target;
    signed char Rratio_Current;
    signed char Bratio_Current;
    signed char Rratio_Previous;
    signed char Bratio_Previous;
};

typedef struct _AWB_MULTI_LS_ATTR_S AWB_MULTI_LS_ATTR_S;

typedef struct
{
    unsigned int u4CT;
} AWB_CTMWB_PARAM;

typedef struct
{
    short unsigned int u2Rgain;
    short unsigned int u2Grgain;
    short unsigned int u2Gbgain;
    short unsigned int u2Bgain;
} AWB_CTMWB_INFO;

struct _AWB_CTMWB_ATTR_S
{
    AWB_CTMWB_PARAM strParam;
    AWB_CTMWB_INFO strInfo;
};

typedef struct _AWB_CTMWB_ATTR_S AWB_CTMWB_ATTR_S;

struct __cam_awb_handle_t;

typedef void (*AWB_TESTPIN)(struct __cam_awb_handle_t *);

typedef int (*AWB_InitCaliParam)(struct __cam_awb_handle_t *, MS_CAM_BOOL);

typedef int (*AWB_SetGain)(struct __cam_awb_handle_t *, AWB_GAIN);

typedef int (*AWB_GetGain)(struct __cam_awb_handle_t *, AWB_GAIN *);

typedef int (*AWB_SetApiState)(struct __cam_awb_handle_t *, AWB_API_STATE);

typedef int (*AWB_GetApiState)(struct __cam_awb_handle_t *, AWB_API_STATE *);

typedef int (*AWB_SetApiMode)(struct __cam_awb_handle_t *, AWB_API_MODE);

typedef int (*AWB_GetApiMode)(struct __cam_awb_handle_t *, AWB_API_MODE *);

typedef int (*AWB_SetMode)(struct __cam_awb_handle_t *, AWB_MODE);

typedef int (*AWB_GetAwbAlgMode)(struct __cam_awb_handle_t *, short unsigned int *);

typedef int (*AWB_SetAwbAlgMode)(struct __cam_awb_handle_t *, AWB_ALG_MODE);

typedef int (*AWB_SetScene)(struct __cam_awb_handle_t *, AWB_SCENE);

typedef int (*AWB_SetFastMode)(struct __cam_awb_handle_t *, MS_CAM_BOOL);

typedef unsigned char (*AWB_WaitAWBStable)(struct __cam_awb_handle_t *);

typedef unsigned char (*AWB_IsStable)(struct __cam_awb_handle_t *);

typedef MS_CAM_BOOL (*AWB_isConverged)(struct __cam_awb_handle_t *);

typedef int (*AWB_Pause)(struct __cam_awb_handle_t *);

typedef int (*AWB_Resume)(struct __cam_awb_handle_t *);

typedef MS_CAM_BOOL (*AWB_GetLockStatus)(struct __cam_awb_handle_t *);

typedef MS_CAM_BOOL (*AWB_GetLockSupport)(struct __cam_awb_handle_t *);

typedef int (*AWB_SetConvergeSpeed)(struct __cam_awb_handle_t *, unsigned char);

typedef int (*AWB_GetConvergeSpeed)(struct __cam_awb_handle_t *, unsigned char *);

typedef int (*AWB_GetConvergeThd)(struct __cam_awb_handle_t *, unsigned char *, unsigned char *);

typedef int (*AWB_SetConvergeThd)(struct __cam_awb_handle_t *, unsigned char, unsigned char);

typedef int (*AWB_SetControlMode)(struct __cam_awb_handle_t *, short unsigned int);

typedef int (*AWB_GetControlMode)(struct __cam_awb_handle_t *, short unsigned int *);

typedef int (*AWB_CalcSumGain)(struct __cam_awb_handle_t *);

typedef int (*AWB_Process)(struct __cam_awb_handle_t *);

typedef int (*AWB_SetCalibrationData)(struct __cam_awb_handle_t *, unsigned int *, short unsigned int);

typedef int (*AWB_GetDebugInfo)(struct __cam_awb_handle_t *, void *);

typedef int (*AWB_SetDebugInfoByItem)(struct __cam_awb_handle_t *, void *, unsigned int);

typedef int (*AWB_GetDebugInfoByItem)(struct __cam_awb_handle_t *, void *, unsigned int);

typedef int (*AWB_GetParamFromCfg)(struct __cam_awb_handle_t *);

typedef int (*AWB_SetParamToCfg)(struct __cam_awb_handle_t *);

typedef int (*AWB_Enable)(struct __cam_awb_handle_t *);

typedef int (*AWB_Disable)(struct __cam_awb_handle_t *);

typedef int (*AWB_GetSMState)(struct __cam_awb_handle_t *);

typedef void (*AWB_GetDebugLevel)(struct __cam_awb_handle_t *);

typedef void (*AWB_SetDebugParam)(struct __cam_awb_handle_t *);

typedef int (*AWB_SetCheckingIROff)(struct __cam_awb_handle_t *, MS_CAM_BOOL);

typedef int (*AWB_SetAllGain)(struct __cam_awb_handle_t *, MWB_GAIN);

typedef int (*AWB_GetAwbAdvMode)(struct __cam_awb_handle_t *, short unsigned int *);

typedef int (*AWB_SetAwbAdvMode)(struct __cam_awb_handle_t *, short unsigned int);

typedef int (*AWB_GetCTMwb)(struct __cam_awb_handle_t *, AWB_CTMWB_PARAM *);

typedef int (*AWB_SetCTMwb)(struct __cam_awb_handle_t *, AWB_CTMWB_PARAM *);

typedef int (*AWB_GetAwbAttr)(struct __cam_awb_handle_t *, AWB_ATTR_S *);

typedef int (*AWB_SetAwbAttr)(struct __cam_awb_handle_t *, AWB_ATTR_S *);

typedef int (*AWB_GetMwbAttr)(struct __cam_awb_handle_t *, MWB_ATTR_S *);

typedef int (*AWB_SetMwbAttr)(struct __cam_awb_handle_t *, MWB_ATTR_S *);

typedef int (*AWB_GetColorTemp)(struct __cam_awb_handle_t *, short unsigned int *);

typedef int (*AWB_GetWBIspGain)(struct __cam_awb_handle_t *, AWB_ISP_GAIN *);

typedef int (*AWB_GetGainStrength)(struct __cam_awb_handle_t *, unsigned char *, unsigned char *);

typedef int (*AWB_SetGainStrength)(struct __cam_awb_handle_t *, unsigned char, unsigned char);

typedef int (*AWB_GetUserExtraArea)(struct __cam_awb_handle_t *, AWB_EXTRA_LT_S *);

typedef int (*AWB_SetUserExtraArea)(struct __cam_awb_handle_t *, AWB_EXTRA_LT_S);

typedef int (*AWB_GetCtLimit)(struct __cam_awb_handle_t *, AWB_CT_LIMIT_ATTR_S *);

typedef int (*AWB_SetCtLimit)(struct __cam_awb_handle_t *, AWB_CT_LIMIT_ATTR_S);

typedef int (*AWB_GetCtWeight)(struct __cam_awb_handle_t *, short unsigned int, unsigned char, unsigned char *);

typedef int (*AWB_SetCtWeight)(struct __cam_awb_handle_t *, short unsigned int, unsigned char, unsigned char);

typedef int (*AWB_GetCTCalibParam)(struct __cam_awb_handle_t *, AWB_CT_CALIB_S *);

typedef int (*AWB_SetCTCalibParam)(struct __cam_awb_handle_t *, AWB_CT_CALIB_S *);

typedef int (*AWB_GetCurCTCalibParam)(struct __cam_awb_handle_t *, AWB_CT_PARAMS_S *);

typedef int (*AWB_GetUnitCalibGain)(struct __cam_awb_handle_t *, short unsigned int *, short unsigned int *);

typedef int (*AWB_DoUnitCalibration)(struct __cam_awb_handle_t *, AWB_UNIT_CALIB_STATE, AWB_UNIT_CALIB_ATTR_S *);

typedef int (*AWB_ApplyUnitCalibration)(struct __cam_awb_handle_t *, AWB_UNIT_CALIB_ATTR_S *);

typedef int (*AWB_VerifyUnitCalibration)(struct __cam_awb_handle_t *, AWB_UNIT_CALIB_ATTR_S *);

typedef int (*AWB_GetCTStatistics)(struct __cam_awb_handle_t *, short unsigned int *, short unsigned int *, short unsigned int *, short unsigned int *);

typedef int (*AWB_GetLvColorTempWeight)(struct __cam_awb_handle_t *, short unsigned int, short unsigned int *);

typedef int (*AWB_SetLvColorTempWeight)(struct __cam_awb_handle_t *, short unsigned int, short unsigned int *);

typedef int (*AWB_GetPreferRRatio)(struct __cam_awb_handle_t *, short unsigned int, short unsigned int *);

typedef int (*AWB_SetPreferRRatio)(struct __cam_awb_handle_t *, short unsigned int, short unsigned int *);

typedef int (*AWB_GetPreferBRatio)(struct __cam_awb_handle_t *, short unsigned int, short unsigned int *);

typedef int (*AWB_SetPreferBRatio)(struct __cam_awb_handle_t *, short unsigned int, short unsigned int *);

typedef int (*AWB_GetWpWeight)(struct __cam_awb_handle_t *, short unsigned int *);

typedef int (*AWB_SetWpWeight)(struct __cam_awb_handle_t *, short unsigned int *);

typedef int (*AWB_GetWeightWin)(struct __cam_awb_handle_t *, unsigned int *);

typedef int (*AWB_SetWeightWin)(struct __cam_awb_handle_t *, unsigned int *);

typedef int (*AWB_ColorTempToGain)(struct __cam_awb_handle_t *, short unsigned int, short unsigned int *, short unsigned int *);

struct __cam_awb_handle_t
{
    AWB_TESTPIN pAWB_TESTPIN;
    AWB_SetApiState pAWB_SetApiState;
    AWB_GetApiState pAWB_GetApiState;
    AWB_SetApiMode pAWB_SetApiMode;
    AWB_GetApiMode pAWB_GetApiMode;
    AWB_SetMode pAWB_SetMode;
    AWB_GetAwbAlgMode pAWB_GetAwbAlgMode;
    AWB_SetAwbAlgMode pAWB_SetAwbAlgMode;
    AWB_SetScene pAWB_SetScene;
    AWB_SetFastMode pAWB_SetFastMode;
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
    AWB_Process pAWB_Process;
    AWB_CalcSumGain pAWB_CalcSumGain;
    AWB_InitCaliParam pAWB_InitCaliParam;
    AWB_SetGain pAWB_SetGain;
    AWB_GetGain pAWB_GetGain;
    AWB_SetCalibrationData pAWB_SetCalibrationData;
    AWB_GetConvergeThd pAWB_GetConvergeThd;
    AWB_SetConvergeThd pAWB_SetConvergeThd;
    AWB_SetAllGain pAWB_SetAllGain;
    AWB_GetCTMwb pAWB_GetCTMwb;
    AWB_SetCTMwb pAWB_SetCTMwb;
    AWB_GetAwbAttr pAWB_GetAwbAttr;
    AWB_SetAwbAttr pAWB_SetAwbAttr;
    AWB_GetMwbAttr pAWB_GetMwbAttr;
    AWB_SetMwbAttr pAWB_SetMwbAttr;
    AWB_GetColorTemp pAWB_GetColorTemp;
    AWB_GetGainStrength pAWB_GetGainStrength;
    AWB_SetGainStrength pAWB_SetGainStrength;
    AWB_GetWBIspGain pAWB_GetWBIspGain;
    AWB_GetUserExtraArea pAWB_GetUserExtraArea;
    AWB_SetUserExtraArea pAWB_SetUserExtraArea;
    AWB_GetAwbAdvMode pAWB_GetAwbAdvMode;
    AWB_SetAwbAdvMode pAWB_SetAwbAdvMode;
    AWB_GetCtLimit pAWB_GetCtLimit;
    AWB_SetCtLimit pAWB_SetCtLimit;
    AWB_GetCtWeight pAWB_GetCtWeight;
    AWB_SetCtWeight pAWB_SetCtWeight;
    AWB_GetCTCalibParam pAWB_GetCTCalibParam;
    AWB_SetCTCalibParam pAWB_SetCTCalibParam;
    AWB_GetCurCTCalibParam pAWB_GetCurCTCalibParam;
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
    AWB_GetWeightWin pAWB_GetWeightWin;
    AWB_SetWeightWin pAWB_SetWeightWin;
    AWB_ColorTempToGain pAWB_ColorTempToGain;
    unsigned int (*release)(struct __cam_awb_handle_t *);
    AWB_GetDebugInfo pAWB_GetDebugInfo;
    AWB_SetDebugInfoByItem pAWB_SetDebugInfoByItem;
    AWB_GetDebugInfoByItem pAWB_GetDebugInfoByItem;
    AWB_GetParamFromCfg pAWB_GetParamFromCfg;
    AWB_SetParamToCfg pAWB_SetParamToCfg;
    AWB_GetDebugLevel pAWB_GetDebugLevel;
    AWB_SetDebugParam pAWB_SetDebugParam;
    AWB_SM eAwbState;
    AWB_PRE_GAIN asPreGain[8];
    AWB_RBGAIN asLightGain[10];
    AWB_GAIN sInitGain;
    AWB_GAIN sCurGain;
    AWB_GAIN sApplyGain;
    AWB_GAIN sCTGain;
    AWB_ISP_GAIN sCurIspGain;
    short unsigned int u2CaliLightNum;
    AWB_RBGAIN asCaliGain[4];
    AWB_LIGHT_AREA *pLightArea;
    AWB_LIGHT_AREA *pLightAreaHighPrecision;
    AWB_LIGHT_AREA *pSpecialArea;
    AWB_RBGAIN *pPresetGain;
    AWB_CT_CURVE *pCtCurve;
    unsigned int u4SyncFrameCnt;
    unsigned int u4FrameCntDiffThd;
    unsigned int u4ChkWpWeight[10];
    AWB_LIGHT_COUNT sTotalCount;
    AWB_LIGHT_COUNT sLightCount[10];
    AWB_LIGHT_COUNT sLightCountHighPre[19];
    AWB_LIGHT_COUNT sSpecialCount[5];
    unsigned int u4NoFoundCount;
    unsigned int u4EffectTotalCount;
    unsigned char uRefWPInd;
    unsigned char uLightFirst;
    unsigned char uLightSecond;
    unsigned char uLightThird;
    unsigned char uPreLightFirst;
    unsigned char uPreLightSecond;
    unsigned char uLightNum;
    unsigned char uLightStart;
    unsigned char uLightEnd;
    short unsigned int u2LumMax;
    short unsigned int u2LumMin;
    short unsigned int u2CnvgThd;
    short unsigned int u2CnvgOutThd;
    short unsigned int u2CountThd;
    unsigned char uSpeed;
    unsigned int u4LvValue;
    short unsigned int u2SpecialNum;
    short unsigned int u2IROffYmin;
    short unsigned int u2IROffRatio;
    short unsigned int u2IROffCountThd;
    unsigned int u4IROffCount;
    unsigned int u4IROffTotalCount;
    short unsigned int u2IROffStableThd;
    short unsigned int u2IROffStableCnt;
    MS_CAM_BOOL IsIROff;
    MS_CAM_BOOL bCheckIROff;
    short unsigned int u2SubSampleX;
    short unsigned int u2SubSampleY;
    short unsigned int u2StatisW;
    short unsigned int u2StatisH;
    unsigned char uMixThirdThd;
    MS_CAM_BOOL bEnableAvgRGB;
    short unsigned int u2LowLuxThd;
    short unsigned int **pLtCoordinate;
    short unsigned int u2LtCoordXMax;
    short unsigned int u2LtCoordYMax;
    unsigned char uGainStableCount;
    unsigned char uRefWPStableCount;
    AWB_USER_SETTING UserSetting;
    AWB_GAIN_CONFIG sGainConfig;
    AWB_ALG_MODE eAwbAlgMode;
    AWB_MODE eAwbMode;
    AWB_ADV_MODE eAwbAdvMode;
    AWB_SCENE eAwbSceneMode;
    AWB_CONTROL_MODE eAwbCtrlMode;
    short unsigned int u2PreGainIdx;
    unsigned char IsStable;
    unsigned char UnStableCount;
    MS_CAM_BOOL bFastMode;
    unsigned char uDbgLevel;
    unsigned char uDbgApi;
    unsigned char uDbgPrefer;
    unsigned char uRGStrength;
    unsigned char uBGStrength;
    MS_CAM_BOOL bDoInitFrameCnt;
    unsigned int u4InitFrameCnt;
    unsigned char uDoFastAWBThr;
    MS_CAM_BOOL bEnableUserArea;
    AWB_LIGHT_COUNT sUserCount[4];
    AWB_WHITE_LT_S sUserArea[4];
    unsigned char uUserLightFirst;
    AWB_API_STATE eAwbApiState;
    AWB_API_MODE eAwbApiMode;
    AWB_ATTR_S sAwbAttr;
    MWB_ATTR_S sMwbAttr;
    AWB_CTMWB_ATTR_S sCTMwbAttr;
    AWB_EXTRA_LT_S sExtraAttr;
    AWB_CT_LIMIT_ATTR_S sCtLimitAttr;
    AWB_CALIB_GLOBAL_S sCalibGlobalAttr;
    AWB_MULTI_LS_ATTR_S sMultiLSAttr;
    short unsigned int u2ColorTemp;
    short unsigned int u2ColorTempUnit;
    short unsigned int u2AreaXMax;
    short unsigned int u2AreaXMin;
    short unsigned int u2AreaYMax;
    short unsigned int u2AreaYMin;
    short unsigned int u2AreaSizeMax;
    unsigned char uAreaScaleMax;
    unsigned char uAreaScale;
    AWB_CT_CALIB_S sCtCalibAttr;
    MS_CAM_BOOL bForceUpdate;
    short unsigned int u2StatisBlkValidX;
    short unsigned int u2StatisBlkValidY;
    short unsigned int u2StatisBlkValidLowLuxX;
    short unsigned int u2StatisBlkValidLowLuxY;
    unsigned int u4ProcessFrameCount;
    unsigned int u4IntervalFrameCount;
    ISP_DBGBUF_HANDLE isp_dbg_buf_handle;
    AwbInput_t *AwbInputParameter;
    AwbOutput_t *AwbOutputParameter;
    unsigned int AwbWeightWin[9][9];
    unsigned char uRegionWeightBase;
    AWB_LIGHT_AREA AwbLightArea[10];
    AWB_LIGHT_AREA AwbCaliLightArea[10];
    AWB_LIGHT_AREA AwbSpecialArea[8];
    AWB_LIGHT_AREA AwbCaliSpecialArea[8];
    AWB_RBGAIN AwbLightGain[9];
    AWB_RBGAIN AwbCaliLightGain[9];
    short unsigned int AwbDynamicCTWeight[2][10];
    short unsigned int AwbLvWeight[10][18];
    short unsigned int AwbDefaultGainPercent[10][18];
    short unsigned int AwbPreferenceRGain[10][18];
    short unsigned int AwbPreferenceBGain[10][18];
    short unsigned int AwbWpWeight[10];
    AWB_LIGHT_AREA AwbLightAreaHighPreTotal[19];
    AWB_CT_CURVE AwbCtCurve[10];
    AWB_LIGHT_AREA AwbLightUserArea[4];
    AWB_LIGHT_USER AwbLightUserParam[4];
    AWB_PURECOLOR_CFG AwbPureColorCfg[8];
};

typedef struct __cam_awb_handle_t cam_awb_handle_t;

#endif
