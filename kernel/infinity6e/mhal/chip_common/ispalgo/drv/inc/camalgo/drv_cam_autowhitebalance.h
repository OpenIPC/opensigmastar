#ifndef _CHIP_COMMON_ISPALGO_DRV_INC_CAMALGO_DRV_CAM_AUTOWHITEBALANCE_H_
#define _CHIP_COMMON_ISPALGO_DRV_INC_CAMALGO_DRV_CAM_AUTOWHITEBALANCE_H_

#include "../../../../common/mhal_common.h"
#include "../../../hal/infinity6e/inc/camalgo/calibration_api.h"
#include "../../../hal/infinity6e/inc/camalgo/iq_apiset.h"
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
    MS_U16 Rgain;
    MS_U16 Ggain;
    MS_U16 Bgain;
};

typedef struct AWB_GAIN_ AWB_GAIN;

struct AWB_ISP_GAIN_
{
    MS_U32 Rgain;
    MS_U32 Grgain;
    MS_U32 Gbgain;
    MS_U32 Bgain;
};

typedef struct AWB_ISP_GAIN_ AWB_ISP_GAIN;

struct AWB_RBGAIN_
{
    MS_U32 Rgain;
    MS_U32 Bgain;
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
    MS_S32 P0_X;
    MS_S32 P0_Y;
    MS_S32 P1_X;
    MS_S32 P1_Y;
    MS_S32 P2_X;
    MS_S32 P2_Y;
    MS_S32 P3_X;
    MS_S32 P3_Y;
};

typedef struct _AWB_LIGHT_AREA AWB_LIGHT_AREA;

struct _AWB_LIGHT_USER
{
    MS_CAM_BOOL bEnable;
    MS_CAM_BOOL bExclude;
    MS_U16 LvValue;
};

typedef struct _AWB_LIGHT_USER AWB_LIGHT_USER;

struct _AWB_CT_CURVE
{
    MS_U16 ColorTemp;
    MS_U16 Rgain;
    MS_U16 Grgain;
    MS_U16 Gbgain;
    MS_U16 Bgain;
};

typedef struct _AWB_CT_CURVE AWB_CT_CURVE;

typedef struct
{
    MS_U16 u2LumMax;
    MS_U16 u2LumMin;
} AWB_USER_SETTING;

typedef struct
{
    MS_U8 uDither;
    MS_U8 uBeforeNoise;
} AWB_GAIN_CONFIG;

struct AWB_LIGHT_COUNT_
{
    MS_U32 u4Count;
    MS_U32 u4RegionCount;
    MS_U32 u4Weight;
    MS_U32 u4FinalWeight;
    MS_U32 u4SumR;
    MS_U32 u4SumG;
    MS_U32 u4SumB;
};

typedef struct AWB_LIGHT_COUNT_ AWB_LIGHT_COUNT;

struct AWB_PURECOLOR_CFG_
{
    MS_U16 u2Enable;
    MS_U16 u2Threshold;
    MS_U16 u2Weight;
    MS_U16 u2GMin;
    MS_U16 u2GMax;
    MS_U16 u2LvMin;
    MS_U16 u2LvMax;
    MS_U16 u2TargetCT1;
    MS_U16 u2TargetCT2;
    MS_U16 u2CTindx;
    MS_U16 u2CTindx2;
    MS_U16 u2Reserve;
};

typedef struct AWB_PURECOLOR_CFG_ AWB_PURECOLOR_CFG;

struct AWB_PRE_GAIN_
{
    MS_U32 u4Confidence;
    MS_U32 u4FrameCnt;
    MS_U32 Rgain;
    MS_U32 Bgain;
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
    MS_U16 u2Rgain;
    MS_U16 u2Grgain;
    MS_U16 u2Gbgain;
    MS_U16 u2Bgain;
};

typedef struct MWB_GAIN_ MWB_GAIN;

struct _MWB_ATTR_S
{
    MS_U16 u2Rgain;
    MS_U16 u2Grgain;
    MS_U16 u2Gbgain;
    MS_U16 u2Bgain;
};

typedef struct _MWB_ATTR_S MWB_ATTR_S;

struct _AWB_ATTR_S
{
    MS_U8 uSpeed;
    MS_U16 u2LvWeightEn;
    MS_U16 u2LvWeight[10][18];
    MS_U16 u2PreferRRatioEn;
    MS_U16 u2PreferRRatio[10][18];
    MS_U16 u2PreferBRatio[10][18];
};

typedef struct _AWB_ATTR_S AWB_ATTR_S;

struct _AWB_CT_LIMIT_ATTR_S
{
    MS_U16 u2MaxRgain;
    MS_U16 u2MinRgain;
    MS_U16 u2MaxBgain;
    MS_U16 u2MinBgain;
};

typedef struct _AWB_CT_LIMIT_ATTR_S AWB_CT_LIMIT_ATTR_S;

struct _AWB_WHITE_LT_S
{
    MS_U16 u2WhiteRgain;
    MS_U16 u2WhiteBgain;
    MS_U16 u2LvValue;
    MS_U8 uAreaSize;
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
    MS_U16 u2RefColorTemp;
    MS_U16 Rgain;
    MS_U16 Bgain;
};

typedef struct _AWB_CALIB_GLOBAL_S AWB_CALIB_GLOBAL_S;

struct _AWB_CT_CALIB_S
{
    MS_U16 u2StartIdx;
    MS_U16 u2EndIdx;
    MS_U16 u2CtParams[40];
};

typedef struct _AWB_CT_CALIB_S AWB_CT_CALIB_S;

struct _AWB_CT_PARAMS_S
{
    MS_U16 u2CtParams[40];
};

typedef struct _AWB_CT_PARAMS_S AWB_CT_PARAMS_S;

struct _AWB_UNIT_CALIB_GAIN_S
{
    MS_U16 u2HighRg;
    MS_U16 u2HighBg;
    MS_U16 u2LowRg;
    MS_U16 u2LowBg;
};

typedef struct _AWB_UNIT_CALIB_GAIN_S AWB_UNIT_CALIB_GAIN_S;

struct _AWB_UNIT_CALIB_ATTR_S
{
    MS_U32 u4HighCT;
    MS_U32 u4LowCT;
    MS_U32 u4CaliNum;
    AWB_UNIT_CALIB_GAIN_S sGolden;
    AWB_UNIT_CALIB_GAIN_S sModule;
};

typedef struct _AWB_UNIT_CALIB_ATTR_S AWB_UNIT_CALIB_ATTR_S;

struct _AWB_MULTI_LS_ATTR_S
{
    MS_CAM_BOOL bEnable;
    MS_U8 uSensitive;
    MS_U8 uCaliStrength;
    MS_U16 u2CcmForLow[9];
    MS_U16 u2CcmForHigh[9];
    MS_CAM_BOOL bMultiLSDetected;
    MS_CAM_BOOL bApiCcmUpdate;
    MS_U8 uFisrtLSInd;
    MS_U8 uSecondLSInd;
    MS_S8 Rratio_Target;
    MS_S8 Bratio_Target;
    MS_S8 Rratio_Current;
    MS_S8 Bratio_Current;
    MS_S8 Rratio_Previous;
    MS_S8 Bratio_Previous;
};

typedef struct _AWB_MULTI_LS_ATTR_S AWB_MULTI_LS_ATTR_S;

typedef struct
{
    MS_U32 u4CT;
} AWB_CTMWB_PARAM;

typedef struct
{
    MS_U16 u2Rgain;
    MS_U16 u2Grgain;
    MS_U16 u2Gbgain;
    MS_U16 u2Bgain;
} AWB_CTMWB_INFO;

struct _AWB_CTMWB_ATTR_S
{
    AWB_CTMWB_PARAM strParam;
    AWB_CTMWB_INFO strInfo;
};

typedef struct _AWB_CTMWB_ATTR_S AWB_CTMWB_ATTR_S;

typedef struct
{
    MS_CAM_BOOL bEnable;
    MS_U16 u2GlbGainThd;
    MS_U16 u2CountThd;
    MS_U16 u2ForceTriGainThd;
} AWB_STABILIZER_PARAM;

typedef struct
{
    AWB_RBGAIN RefGW;
    AWB_RBGAIN CurGW;
    MS_U16 u2UnStbCnt;
} AWB_STABILIZER_INFO;

typedef struct
{
    AWB_STABILIZER_PARAM strParam;
    AWB_STABILIZER_INFO strInfo;
} AWB_STABILIZER;

typedef enum
{
    AWB_SPECIAL_WEIGHTCTRL = 0,
    AWB_SPECIAL_PREFER_CT = 1,
    AWB_SPECIAL_PREFER_GAIN = 2,
} AWB_SPECIAL_MODE;

struct _AWB_SPECIAL_CASE_PARAM_S
{
    MS_U8 uGroup1_ZoneNum;
    MS_U16 u2Group1_CenterX[8];
    MS_U16 u2Group1_CenterY[8];
    MS_U8 uGroup1_Radius[8];
    MS_U8 uGroup1_CntLutNodeNum;
    MS_S32 s4Group1_CntLutX[4];
    MS_S32 s4Group1_CntLutY[4];
    MS_U8 uGroup2_ZoneNum;
    MS_U16 u2Group2_CenterX[8];
    MS_U16 u2Group2_CenterY[8];
    MS_U8 uGroup2_Radius[8];
    MS_U8 uGroup2_CntLutNodeNum;
    MS_S32 s4Group2_CntLutX[4];
    MS_S32 s4Group2_CntLutY[4];
    MS_U8 uBvLutNodeNum;
    MS_S32 s4BvLutX[4];
    MS_S32 s4BvLutY[4];
    AWB_SPECIAL_MODE eMode;
    MS_U16 u2Weight[10];
    MS_U32 u4PreferCT;
    MS_U16 u2PreferRgain;
    MS_U16 u2PreferBgain;
};

typedef struct _AWB_SPECIAL_CASE_PARAM_S AWB_SPECIAL_CASE_PARAM_S;

struct _AWB_SPECIAL_CASE_S
{
    MS_U32 u4CaseNum;
    AWB_SPECIAL_CASE_PARAM_S stCase[4];
};

typedef struct _AWB_SPECIAL_CASE_S AWB_SPECIAL_CASE_S;

struct _AWB_SPECIAL_CASE_INFO_S
{
    MS_U32 u4Group1Cnt[4];
    MS_S32 s4Group1CntRatio[4];
    MS_U32 u4Group2Cnt[4];
    MS_S32 s4Group2CntRatio[4];
    MS_S32 s4BvRatio[4];
    MS_U32 u4CaseRatio[4];
    MS_U16 u2CaseWeight[4][10];
    MS_U16 u2SpecialWeight[10];
    MS_U16 u2SpecialRgain[4];
    MS_U16 u2SpecialBgain[4];
};

typedef struct _AWB_SPECIAL_CASE_INFO_S AWB_SPECIAL_CASE_INFO_S;

struct __cam_awb_handle_t;

typedef void (*AWB_TESTPIN)(struct __cam_awb_handle_t *);

typedef MS_S32 (*AWB_InitCaliParam)(struct __cam_awb_handle_t *, MS_CAM_BOOL);

typedef MS_S32 (*AWB_SetGain)(struct __cam_awb_handle_t *, AWB_GAIN);

typedef MS_S32 (*AWB_GetGain)(struct __cam_awb_handle_t *, AWB_GAIN *);

typedef MS_S32 (*AWB_SetApiState)(struct __cam_awb_handle_t *, AWB_API_STATE);

typedef MS_S32 (*AWB_GetApiState)(struct __cam_awb_handle_t *, AWB_API_STATE *);

typedef MS_S32 (*AWB_SetApiMode)(struct __cam_awb_handle_t *, AWB_API_MODE);

typedef MS_S32 (*AWB_GetApiMode)(struct __cam_awb_handle_t *, AWB_API_MODE *);

typedef MS_S32 (*AWB_SetMode)(struct __cam_awb_handle_t *, AWB_MODE);

typedef MS_S32 (*AWB_GetAwbAlgMode)(struct __cam_awb_handle_t *, MS_U16 *);

typedef MS_S32 (*AWB_SetAwbAlgMode)(struct __cam_awb_handle_t *, AWB_ALG_MODE);

typedef MS_S32 (*AWB_SetScene)(struct __cam_awb_handle_t *, AWB_SCENE);

typedef MS_S32 (*AWB_SetFastMode)(struct __cam_awb_handle_t *, MS_CAM_BOOL);

typedef MS_U8 (*AWB_WaitAWBStable)(struct __cam_awb_handle_t *);

typedef MS_U8 (*AWB_IsStable)(struct __cam_awb_handle_t *);

typedef MS_CAM_BOOL (*AWB_isConverged)(struct __cam_awb_handle_t *);

typedef MS_S32 (*AWB_Pause)(struct __cam_awb_handle_t *);

typedef MS_S32 (*AWB_Resume)(struct __cam_awb_handle_t *);

typedef MS_CAM_BOOL (*AWB_GetLockStatus)(struct __cam_awb_handle_t *);

typedef MS_CAM_BOOL (*AWB_GetLockSupport)(struct __cam_awb_handle_t *);

typedef MS_S32 (*AWB_SetConvergeSpeed)(struct __cam_awb_handle_t *, MS_U8);

typedef MS_S32 (*AWB_GetConvergeSpeed)(struct __cam_awb_handle_t *, MS_U8 *);

typedef MS_S32 (*AWB_GetConvergeThd)(struct __cam_awb_handle_t *, MS_U8 *, MS_U8 *);

typedef MS_S32 (*AWB_SetConvergeThd)(struct __cam_awb_handle_t *, MS_U8, MS_U8);

typedef MS_S32 (*AWB_SetControlMode)(struct __cam_awb_handle_t *, MS_U16);

typedef MS_S32 (*AWB_GetControlMode)(struct __cam_awb_handle_t *, MS_U16 *);

typedef MS_S32 (*AWB_CalcSumGain)(struct __cam_awb_handle_t *);

typedef MS_S32 (*AWB_Process)(struct __cam_awb_handle_t *);

typedef MS_S32 (*AWB_SetCalibrationData)(struct __cam_awb_handle_t *, MS_U32 *, MS_U16);

typedef MS_S32 (*AWB_GetDebugInfo)(struct __cam_awb_handle_t *, void *);

typedef MS_S32 (*AWB_SetDebugInfoByItem)(struct __cam_awb_handle_t *, void *, MS_U32);

typedef MS_S32 (*AWB_GetDebugInfoByItem)(struct __cam_awb_handle_t *, void *, MS_U32);

typedef MS_S32 (*AWB_GetParamFromCfg)(struct __cam_awb_handle_t *);

typedef MS_S32 (*AWB_SetParamToCfg)(struct __cam_awb_handle_t *);

typedef MS_S32 (*AWB_Enable)(struct __cam_awb_handle_t *);

typedef MS_S32 (*AWB_Disable)(struct __cam_awb_handle_t *);

typedef MS_S32 (*AWB_GetSMState)(struct __cam_awb_handle_t *);

typedef void (*AWB_GetDebugLevel)(struct __cam_awb_handle_t *);

typedef void (*AWB_SetDebugParam)(struct __cam_awb_handle_t *);

typedef MS_S32 (*AWB_SetCheckingIROff)(struct __cam_awb_handle_t *, MS_CAM_BOOL);

typedef MS_S32 (*AWB_SetAllGain)(struct __cam_awb_handle_t *, MWB_GAIN);

typedef MS_S32 (*AWB_GetAwbAdvMode)(struct __cam_awb_handle_t *, MS_U16 *);

typedef MS_S32 (*AWB_SetAwbAdvMode)(struct __cam_awb_handle_t *, MS_U16);

typedef MS_S32 (*AWB_GetCTMwb)(struct __cam_awb_handle_t *, AWB_CTMWB_PARAM *);

typedef MS_S32 (*AWB_SetCTMwb)(struct __cam_awb_handle_t *, AWB_CTMWB_PARAM *);

typedef MS_S32 (*AWB_GetAwbAttr)(struct __cam_awb_handle_t *, AWB_ATTR_S *);

typedef MS_S32 (*AWB_SetAwbAttr)(struct __cam_awb_handle_t *, AWB_ATTR_S *);

typedef MS_S32 (*AWB_GetMwbAttr)(struct __cam_awb_handle_t *, MWB_ATTR_S *);

typedef MS_S32 (*AWB_SetMwbAttr)(struct __cam_awb_handle_t *, MWB_ATTR_S *);

typedef MS_S32 (*AWB_GetColorTemp)(struct __cam_awb_handle_t *, MS_U16 *);

typedef MS_S32 (*AWB_GetWBIspGain)(struct __cam_awb_handle_t *, AWB_ISP_GAIN *);

typedef MS_S32 (*AWB_GetGainStrength)(struct __cam_awb_handle_t *, MS_U8 *, MS_U8 *);

typedef MS_S32 (*AWB_SetGainStrength)(struct __cam_awb_handle_t *, MS_U8, MS_U8);

typedef MS_S32 (*AWB_GetUserExtraArea)(struct __cam_awb_handle_t *, AWB_EXTRA_LT_S *);

typedef MS_S32 (*AWB_SetUserExtraArea)(struct __cam_awb_handle_t *, AWB_EXTRA_LT_S);

typedef MS_S32 (*AWB_GetCtLimit)(struct __cam_awb_handle_t *, AWB_CT_LIMIT_ATTR_S *);

typedef MS_S32 (*AWB_SetCtLimit)(struct __cam_awb_handle_t *, AWB_CT_LIMIT_ATTR_S);

typedef MS_S32 (*AWB_GetCtWeight)(struct __cam_awb_handle_t *, MS_U16, MS_U8, MS_U8 *);

typedef MS_S32 (*AWB_SetCtWeight)(struct __cam_awb_handle_t *, MS_U16, MS_U8, MS_U8);

typedef MS_S32 (*AWB_GetGoldenLightArea)(struct __cam_awb_handle_t *, AWB_CT_CALIB_S *);

typedef MS_S32 (*AWB_SetGoldenLightArea)(struct __cam_awb_handle_t *, AWB_CT_CALIB_S *);

typedef MS_S32 (*AWB_GetCurLightArea)(struct __cam_awb_handle_t *, AWB_CT_PARAMS_S *);

typedef MS_S32 (*AWB_GetUnitCalibGain)(struct __cam_awb_handle_t *, MS_U16 *, MS_U16 *);

typedef MS_S32 (*AWB_DoUnitCalibration)(struct __cam_awb_handle_t *, AWB_UNIT_CALIB_STATE, AWB_UNIT_CALIB_ATTR_S *);

typedef MS_S32 (*AWB_ApplyUnitCalibration)(struct __cam_awb_handle_t *, AWB_UNIT_CALIB_ATTR_S *);

typedef MS_S32 (*AWB_VerifyUnitCalibration)(struct __cam_awb_handle_t *, AWB_UNIT_CALIB_ATTR_S *);

typedef MS_S32 (*AWB_GetCTStatistics)(struct __cam_awb_handle_t *, MS_U16 *, MS_U16 *, MS_U16 *, MS_U16 *);

typedef MS_S32 (*AWB_GetLvColorTempWeight)(struct __cam_awb_handle_t *, MS_U16, MS_U16 *);

typedef MS_S32 (*AWB_SetLvColorTempWeight)(struct __cam_awb_handle_t *, MS_U16, MS_U16 *);

typedef MS_S32 (*AWB_GetPreferRRatio)(struct __cam_awb_handle_t *, MS_U16, MS_U16 *);

typedef MS_S32 (*AWB_SetPreferRRatio)(struct __cam_awb_handle_t *, MS_U16, MS_U16 *);

typedef MS_S32 (*AWB_GetPreferBRatio)(struct __cam_awb_handle_t *, MS_U16, MS_U16 *);

typedef MS_S32 (*AWB_SetPreferBRatio)(struct __cam_awb_handle_t *, MS_U16, MS_U16 *);

typedef MS_S32 (*AWB_GetWpWeight)(struct __cam_awb_handle_t *, MS_U16 *);

typedef MS_S32 (*AWB_SetWpWeight)(struct __cam_awb_handle_t *, MS_U16 *);

typedef MS_S32 (*AWB_GetWeightWin)(struct __cam_awb_handle_t *, MS_U32 *);

typedef MS_S32 (*AWB_SetWeightWin)(struct __cam_awb_handle_t *, MS_U32 *);

typedef MS_S32 (*AWB_ColorTempToGain)(struct __cam_awb_handle_t *, MS_U32, MS_U32 *, MS_U32 *);

typedef MS_S32 (*AWB_SetStabilizer)(struct __cam_awb_handle_t *, AWB_STABILIZER_PARAM *);

typedef MS_S32 (*AWB_GetStabilizer)(struct __cam_awb_handle_t *, AWB_STABILIZER_PARAM *);

typedef MS_S32 (*AWB_SetSpecialCase)(struct __cam_awb_handle_t *, AWB_SPECIAL_CASE_S *);

typedef MS_S32 (*AWB_GetSpecialCase)(struct __cam_awb_handle_t *, AWB_SPECIAL_CASE_S *);

typedef MS_S32 (*AWB_GetSpecialCaseInfo)(struct __cam_awb_handle_t *, AWB_SPECIAL_CASE_INFO_S *);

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
    AWB_GetGoldenLightArea pAWB_GetGoldenLightArea;
    AWB_SetGoldenLightArea pAWB_SetGoldenLightArea;
    AWB_GetCurLightArea pAWB_GetCurLightArea;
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
    AWB_SetStabilizer pAWB_SetStabilizer;
    AWB_GetStabilizer pAWB_GetStabilizer;
    AWB_SetSpecialCase pAWB_SetSpecialCase;
    AWB_GetSpecialCase pAWB_GetSpecialCase;
    AWB_GetSpecialCaseInfo pAWB_GetSpecialCaseInfo;
    MS_U32 (*release)(struct __cam_awb_handle_t *);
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
    MS_U16 u2CaliLightNum;
    AWB_RBGAIN asCaliGain[4];
    AWB_LIGHT_AREA *pLightArea;
    AWB_LIGHT_AREA *pLightAreaHighPrecision;
    AWB_LIGHT_AREA *pSpecialArea;
    AWB_RBGAIN *pPresetGain;
    AWB_CT_CURVE *pCtCurve;
    MS_U32 u4SyncFrameCnt;
    MS_U32 u4FrameCntDiffThd;
    MS_U32 u4ChkWpWeight[10];
    AWB_LIGHT_COUNT sTotalCount;
    AWB_LIGHT_COUNT sLightCount[10];
    AWB_LIGHT_COUNT sLightCountHighPre[19];
    AWB_LIGHT_COUNT sSpecialCount[5];
    MS_U32 u4NoFoundCount;
    MS_U32 u4EffectTotalCount;
    MS_U8 uRefWPInd;
    MS_U8 uLightFirst;
    MS_U8 uLightSecond;
    MS_U8 uLightThird;
    MS_U8 uPreLightFirst;
    MS_U8 uPreLightSecond;
    MS_U8 uLightNum;
    MS_U8 uLightStart;
    MS_U8 uLightEnd;
    MS_U16 u2LumMax;
    MS_U16 u2LumMin;
    MS_U16 u2CnvgThd;
    MS_U16 u2CnvgOutThd;
    MS_U16 u2CountThd;
    MS_U8 uSpeed;
    MS_U32 u4LvValue;
    MS_U16 u2SpecialNum;
    MS_U16 u2IROffYmin;
    MS_U16 u2IROffRatio;
    MS_U16 u2IROffCountThd;
    MS_U32 u4IROffCount;
    MS_U32 u4IROffTotalCount;
    MS_U16 u2IROffStableThd;
    MS_U16 u2IROffStableCnt;
    MS_CAM_BOOL IsIROff;
    MS_CAM_BOOL bCheckIROff;
    MS_U16 u2SubSampleX;
    MS_U16 u2SubSampleY;
    MS_U16 u2StatisW;
    MS_U16 u2StatisH;
    MS_U8 uMixThirdThd;
    MS_CAM_BOOL bEnableAvgRGB;
    MS_U16 u2LowLuxThd;
    MS_U16 **pLtCoordinate;
    MS_U16 u2LtCoordXMax;
    MS_U16 u2LtCoordYMax;
    MS_U32 u4GainStableCount;
    MS_U8 uRefWPStableCount;
    AWB_USER_SETTING UserSetting;
    AWB_GAIN_CONFIG sGainConfig;
    AWB_ALG_MODE eAwbAlgMode;
    AWB_MODE eAwbMode;
    AWB_ADV_MODE eAwbAdvMode;
    AWB_SCENE eAwbSceneMode;
    AWB_CONTROL_MODE eAwbCtrlMode;
    MS_U16 u2PreGainIdx;
    MS_U8 IsStable;
    MS_CAM_BOOL bFastMode;
    MS_U8 uDbgLevel;
    MS_U8 uDbgApi;
    MS_U8 uDbgPrefer;
    MS_U8 uRGStrength;
    MS_U8 uBGStrength;
    MS_CAM_BOOL bDoInitFrameCnt;
    MS_U32 u4InitFrameCnt;
    MS_U8 uDoFastAWBThr;
    MS_CAM_BOOL bEnableUserArea;
    AWB_LIGHT_COUNT sUserCount[4];
    AWB_WHITE_LT_S sUserArea[4];
    MS_U8 uUserLightFirst;
    AWB_API_STATE eAwbApiState;
    AWB_API_MODE eAwbApiMode;
    AWB_ATTR_S sAwbAttr;
    MWB_ATTR_S sMwbAttr;
    AWB_CTMWB_ATTR_S sCTMwbAttr;
    AWB_EXTRA_LT_S sExtraAttr;
    AWB_CT_LIMIT_ATTR_S sCtLimitAttr;
    AWB_CALIB_GLOBAL_S sCalibGlobalAttr;
    AWB_MULTI_LS_ATTR_S sMultiLSAttr;
    MS_U16 u2ColorTemp;
    MS_U16 u2ColorTempUnit;
    MS_U16 u2AreaXMax;
    MS_U16 u2AreaXMin;
    MS_U16 u2AreaYMax;
    MS_U16 u2AreaYMin;
    MS_U16 u2AreaSizeMax;
    MS_U8 uAreaScaleMax;
    MS_U8 uAreaScale;
    AWB_CT_CALIB_S sCtCalibAttr;
    MS_CAM_BOOL bForceUpdate;
    MS_U16 u2StatisBlkValidX;
    MS_U16 u2StatisBlkValidY;
    MS_U16 u2StatisBlkValidLowLuxX;
    MS_U16 u2StatisBlkValidLowLuxY;
    MS_U32 u4ProcessFrameCount;
    MS_U32 u4IntervalFrameCount;
    AWB_STABILIZER sStabilizer;
    AWB_SPECIAL_CASE_S sSpecialCase;
    AWB_SPECIAL_CASE_INFO_S sSpecialCaseInfo;
    MS_U32 u4PreCaseRatio[4];
    ISP_DBGBUF_HANDLE isp_dbg_buf_handle;
    AwbInput_t *AwbInputParameter;
    AwbOutput_t *AwbOutputParameter;
    MS_U32 AwbWeightWin[9][9];
    MS_U8 uRegionWeightBase;
    AWB_LIGHT_AREA AwbLightArea[10];
    AWB_LIGHT_AREA AwbCaliLightArea[10];
    AWB_LIGHT_AREA AwbSpecialArea[8];
    AWB_LIGHT_AREA AwbCaliSpecialArea[8];
    AWB_RBGAIN AwbLightGain[9];
    AWB_RBGAIN AwbCaliLightGain[9];
    MS_U16 AwbDynamicCTWeight[2][10];
    MS_U16 AwbLvWeight[10][18];
    MS_U16 AwbDefaultGainPercent[10][18];
    MS_U16 AwbPreferenceRGain[10][18];
    MS_U16 AwbPreferenceBGain[10][18];
    MS_U16 AwbWpWeight[10];
    AWB_LIGHT_AREA AwbLightAreaHighPreTotal[19];
    AWB_CT_CURVE AwbCtCurve[10];
    AWB_LIGHT_AREA AwbLightUserArea[4];
    AWB_LIGHT_USER AwbLightUserParam[4];
    AWB_PURECOLOR_CFG AwbPureColorCfg[8];
};

typedef struct __cam_awb_handle_t cam_awb_handle_t;

#endif
