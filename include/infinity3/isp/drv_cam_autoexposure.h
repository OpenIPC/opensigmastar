#ifndef _DRV_CAM_AUTOEXPOSURE_H_
#define _DRV_CAM_AUTOEXPOSURE_H_

#include <pthread.h>
#include "hal_ms_isp.h"
#include "drv_ms_isp_hal.h"
#include "ae_utility.h"
#include "ae_types.h"
#include "ae_expo_tbl.h"
#include "MsTypes.h"

struct __cam_ae_handle_t;
struct __camsensor_handle_t;

typedef struct __camsensor_handle_t camsensor_handle_t;

typedef ISP_AE_STATIS AE_STATIS;
typedef enum
{
    AE_CALI_BS_50 = 0,
    AE_CALI_BS_60 = 1,
    AE_CALI_OB = 2,
    AE_CALI_PREGAIN = 3,
    AE_CALI_LSC = 4,
    AE_CALI_NOISE = 5,
    AE_CALI_APEX_SV = 6,
    AE_CALI_APEX_TV = 7,
    AE_CALI_ISO100 = 8,
    AE_CALI_DONOTHING = 9,
} AE_CALI;

typedef enum
{
    AE_MODE_A = 0,
    AE_MODE_AV = 1,
    AE_MODE_SV = 2,
    AE_MODE_TV = 3,
    AE_MODE_M = 4,
} AE_EXP_MODE;

typedef enum
{
    AE_STGY_BRIGHTTONE = 0,
    AE_STGY_DARKTONE = 1,
    AE_STGY_AUTO = 2,
} AE_STRATEGY;

typedef enum
{
    AE_OP_NORMAL = 0,
    AE_OP_CALI = 1,
    AE_OP_TUNING = 2,
    AE_OP_ENG = 3,
} AE_OP_MODE;

typedef enum
{
    BANDING_50HZ = 0,
    BANDING_60HZ = 1,
} AE_BANDING;

typedef enum
{
    AE_FLICKER_AUTO = 0,
    AE_FLICKER_DISABLE = 1,
    AE_FLICKER_MANUAL = 2,
} AE_FLICKER_MODE;

typedef enum
{
    SCENE_MODE_OFF = 0,
    SCENE_MODE_AUTO = 1,
    SCENE_MODE_MANUAL = 2,
} AE_SCENE_MODE;

typedef enum
{
    AE_SCENE_NONE = 0,
    AE_SCENE_AUTO = 1,
    AE_SCENE_BACKLIGHT = 2,
    AE_SCENE_BEACH = 3,
    AE_SCENE_FIREWORKS = 4,
    AE_SCENE_LANDSCAPE = 5,
    AE_SCENE_MACRO = 6,
    AE_SCENE_NIGHT = 7,
    AE_SCENE_PARTY = 8,
    AE_SCENE_PORTRAIT = 9,
    AE_SCENE_SPORTS = 10,
    AE_SCENE_SUNSET = 11,
    AE_SCENE_AQUARIUM = 12,
    AE_SCENE_FOLIAGE = 13,
    AE_SCENE_LARGE_APERTURE = 14,
    AE_SCENE_SMALL_APERTURE = 15,
    AE_SCENE_SPOTLIGHT = 16,
} AE_SCENE;

typedef enum
{
    AE_SM_START = 0,
    AE_SM_CAL = 1,
    AE_SM_RESUME = 2,
    AE_SM_PAUSE = 3,
    AE_SM_STOP = 4,
    AE_SM_EXIT = 5,
} AE_SM;

typedef struct
{
    u32 BS50HZ;
    u32 BS60HZ;
} AE_BS;

typedef struct
{
    u32 u4ISO100Gain;
    u32 u4MinISO;
    s32 i4BVOffset;
    s32 i4AVOffset;
    u32 u4ModuleFN;
} AE_CALIDATA;

typedef struct
{
    s32 i4TVxBASE;
    s32 i4SSVxBASE;
    s32 i4DSVxBASE;
    s32 i4AVxBASE;
    s32 i4BVxBASE;
} AE_APEX_EXPO;

typedef struct
{
    u32 u4NumPoints;
    AE_APEX_EXPO Points[16];
    AE_APEX_EXPO MaxBV;
    AE_APEX_EXPO MinBV;
} AE_APEX_EXPOTBL;

typedef struct
{
    s32 i4TargetBV;
    u32 u4Upper;
    u32 u4Lower;
    s32 i4DeltaxBASE;
    AE_APEX_EXPO strCurExpo;
    AE_APEX_EXPO strOutputExpo;
} AE_CAL_EXPO;

typedef struct
{
    u32 u4FNumx10;
    u32 u4ExpoUSec;
    u32 u4StdISO;
    u32 u4LVx10;
} AE_PLAIN_EXPO;

typedef enum
{
    AE_GEN_AV = 0,
    AE_GEN_TV = 1,
    AE_GEN_SV = 2,
    AE_GEN_BV = 3,
    AE_GEN_ALL = 4,
} AE_GEN_APEX;

typedef struct
{
    bool bRefLV;
    AE_PLAIN_EXPO strPlainExpo;
    AE_GEN_APEX eOption;
    AE_APEX_EXPO strApexExpo;
} AE_EV_CONV;

typedef enum
{
    AE_HIST_RGB = 0,
    AE_HIST_Y = 1,
} AE_HIST_TYPE;

typedef struct
{
    s32 u4RatioX;
    s32 u4RatioY;
    s32 i4CenterOffsetX;
    s32 i4CenterOffsetY;
    s32 u4NumX;
    s32 u4NumY;
} AE_WIN;

typedef struct
{
    u32 u4NumX;
    u32 u4NumY;
    u32 u4StartX;
    u32 u4StartY;
    u32 u4EndX;
    u32 u4EndY;
    u32 u4StepX[32];
    u32 u4StepY[32];
    u32 u4WghtY;
    u32 u4AvgY;
    u32 u4BlockCnt[1024];
    u32 u4LumYSum[1024];
    u32 u4LumY[1024];
    u32 u4SortedLumY[1024];
    u32 u4R[1024];
    u32 u4G[1024];
    u32 u4B[1024];
} AE_WIN_CFG;

typedef enum
{
    AE_AVERAGE = 0,
    AE_CENTER_WGHT = 1,
    AE_SPOT = 2,
    AE_WGT_END = 3,
} AE_WIN_WGT;

typedef struct
{
    u32 u4MaxLineNum;
    AE_WIN_WGT eWinWght;
    AE_WIN_CFG strWins[2];
    AE_WIN_CFG strObjWins[0];
    ISP_AE_SUBWIN strWinCfg[2];
    u32 u4FlareHist[3][40];
    u32 u4Hist[3][128];
    u32 u4IRHist[256];
    u32 u4HistTotalPixel[3];
} AE_STAT;

typedef enum
{
    CB_CALI_OB_DONE = 0,
    CB_CALI_OB_FAIL = 1,
    CB_CALI_LSC_DONE = 2,
    CB_CALI_LSC_FAIL = 3,
    CB_CALI_ISO100_DONE = 4,
    CB_CALI_ISO100_FAIL = 5,
    CB_AE_STABLE = 6,
    CB_AE_UNSTABLE = 7,
} AE_CALLBACK_TYPE;

typedef struct
{
    AE_STRATEGY eStrategy;
    u32 u4Weighting;
    INTP_LUT strUpperBound;
    INTP_LUT strLowerBound;
} AE_STRATEGY_PARAM;

typedef struct
{
    AE_HIST_METERING strBrightTone;
    u32 u4BTFinalTarget;
    u32 u4BTStrength;
    u32 u4BTSensitivity;
    AE_HIST_METERING strDarkTone;
    u32 u4DTFinalTarget;
    u32 u4DTStrength;
    u32 u4DTSensitivity;
    u32 u4StsFinalTarget;
} AE_STRATEGY_BTDT;

typedef void (*AE_TESTPIN)(struct __cam_ae_handle_t *);
typedef int (*AE_CALLBACK)(AE_CALLBACK_TYPE, void *);
typedef int (*AE_StateMachine)(struct __cam_ae_handle_t *);
typedef int (*AE_ProcessCMD)(struct __cam_ae_handle_t *);
typedef int (*AE_ChangeSensor)(struct __cam_ae_handle_t *, struct __camsensor_handle_t *);
typedef int (*AE_Enable)(struct __cam_ae_handle_t *);
typedef int (*AE_Disable)(struct __cam_ae_handle_t *);
typedef int (*AE_Pause)(struct __cam_ae_handle_t *);
typedef int (*AE_Resume)(struct __cam_ae_handle_t *);
typedef int (*AE_GetSMState)(struct __cam_ae_handle_t *);
typedef int (*AE_SetTarget)(struct __cam_ae_handle_t *, INTP_LUT *);
typedef int (*AE_GetTarget)(struct __cam_ae_handle_t *, INTP_LUT *);
typedef int (*AE_SetExpMode)(struct __cam_ae_handle_t *, AE_EXP_MODE);
typedef int (*AE_GetExpMode)(struct __cam_ae_handle_t *, AE_EXP_MODE *);
typedef int (*AE_SetOpMode)(struct __cam_ae_handle_t *, AE_OP_MODE);
typedef int (*AE_SetSV)(struct __cam_ae_handle_t *, u32);
typedef int (*AE_GetSV)(struct __cam_ae_handle_t *, u32 *);
typedef int (*AE_SetTV)(struct __cam_ae_handle_t *, u32);
typedef int (*AE_GetTV)(struct __cam_ae_handle_t *, u32 *);
typedef int (*AE_SetAV)(struct __cam_ae_handle_t *, u32);
typedef int (*AE_GetAV)(struct __cam_ae_handle_t *, u32 *);
typedef int (*AE_SetManualExpo)(struct __cam_ae_handle_t *, u32, u32, u32);
typedef int (*AE_GetManualExpo)(struct __cam_ae_handle_t *, u32 *, u32 *, u32 *);
typedef int (*AE_GetCurExpo)(struct __cam_ae_handle_t *, u32 *, u32 *, u32 *);
typedef int (*AE_SetManualExpoWGain)(struct __cam_ae_handle_t *, u32, u32, u32, u32);
typedef int (*AE_GetManualExpoWGain)(struct __cam_ae_handle_t *, u32 *, u32 *, u32 *, u32 *);
typedef int (*AE_GetCurExpoWGain)(struct __cam_ae_handle_t *, u32 *, u32 *, u32 *, u32 *);
typedef int (*AE_SetMinMaxShutterUS)(struct __cam_ae_handle_t *, u32, u32);
typedef int (*AE_GetMinMaxShutterUS)(struct __cam_ae_handle_t *, u32 *, u32 *);
typedef int (*AE_SetMinMaxAperture)(struct __cam_ae_handle_t *, u32, u32);
typedef int (*AE_GetMinMaxAperture)(struct __cam_ae_handle_t *, u32 *, u32 *);
typedef int (*AE_SetLongShutterLVx10Thd)(struct __cam_ae_handle_t *, u32);
typedef int (*AE_GetLongShutterLVx10Thd)(struct __cam_ae_handle_t *, u32 *);
typedef int (*AE_SetMaxGains)(struct __cam_ae_handle_t *, u32, u32);
typedef int (*AE_GetMaxGains)(struct __cam_ae_handle_t *, u32 *, u32 *);
typedef int (*AE_SetMinGains)(struct __cam_ae_handle_t *, u32, u32);
typedef int (*AE_GetMinGains)(struct __cam_ae_handle_t *, u32 *, u32 *);
typedef int (*AE_SetPlainExpTbl)(struct __cam_ae_handle_t *, AE_EXPO_TBL *);
typedef int (*AE_GetPlainExpTbl)(struct __cam_ae_handle_t *, AE_EXPO_TBL *);
typedef int (*AE_SetEVComp)(struct __cam_ae_handle_t *, s32);
typedef int (*AE_GetEVComp)(struct __cam_ae_handle_t *, s32 *);
typedef int (*AE_SetEVGrad)(struct __cam_ae_handle_t *, u32);
typedef int (*AE_GetEVGrad)(struct __cam_ae_handle_t *, u32 *);
typedef int (*AE_Plain2Apex)(struct __cam_ae_handle_t *, AE_EV_CONV *);
typedef int (*AE_Apex2Plain)(struct __cam_ae_handle_t *, AE_EV_CONV *);
typedef int (*AE_SetCaliType)(struct __cam_ae_handle_t *, AE_CALI);
typedef u32 (*AE_GetLV)(struct __cam_ae_handle_t *, AE_APEX_EXPO);
typedef u32 (*AE_GetCurLV)(struct __cam_ae_handle_t *);
typedef s32 (*AE_GetCurBV)(struct __cam_ae_handle_t *);
typedef u32 (*AE_GetISO2Gain)(struct __cam_ae_handle_t *, u32);
typedef u32 (*AE_GetSV2Gain)(struct __cam_ae_handle_t *, s32);
typedef u32 (*AE_GetTV2USec)(struct __cam_ae_handle_t *, s32);
typedef int (*AE_SetCalibrationData)(struct __cam_ae_handle_t *, AE_CALIDATA);
typedef int (*AE_SetNthWin)(struct __cam_ae_handle_t *, int, AE_WIN);
typedef int (*AE_GetNumWin)(struct __cam_ae_handle_t *, int *);
typedef int (*AE_SetAEWin)(struct __cam_ae_handle_t *, int, int, int, int);
typedef int (*AE_SetAEWinWgtType)(struct __cam_ae_handle_t *, AE_WIN_WGT);
typedef int (*AE_SetAEWinWgt)(struct __cam_ae_handle_t *, u32, u32 *);
typedef int (*AE_GetAEWinWgtType)(struct __cam_ae_handle_t *, AE_WIN_WGT *);
typedef int (*AE_GetAEWinWgt)(struct __cam_ae_handle_t *, u32, u32 *);
typedef u32 (*AE_GetAvgY)(struct __cam_ae_handle_t *);
typedef u32 (*AE_GetHist)(struct __cam_ae_handle_t *, u32 *);
typedef u32 (*AE_GetLumY)(struct __cam_ae_handle_t *);
typedef u32 (*AE_CalLumY)(struct __cam_ae_handle_t *);
typedef u32 (*AE_GetFFPS)(struct __cam_ae_handle_t *, int);
typedef int (*AE_SetFFPS)(struct __cam_ae_handle_t *, u32, u32);
typedef int (*AE_SetISO)(struct __cam_ae_handle_t *, bool, u32);
typedef int (*AE_GetISO)(struct __cam_ae_handle_t *, u32 *);
typedef int (*AE_SetGain)(struct __cam_ae_handle_t *, u32);
typedef int (*AE_GetGain)(struct __cam_ae_handle_t *, u32 *);
typedef int (*AE_GetScene)(struct __cam_ae_handle_t *, AE_SCENE *);
typedef int (*AE_SetScene)(struct __cam_ae_handle_t *, AE_SCENE);
typedef int (*AE_SetFlickerMode)(struct __cam_ae_handle_t *, AE_FLICKER_MODE);
typedef int (*AE_GetFlickerMode)(struct __cam_ae_handle_t *, AE_FLICKER_MODE *);
typedef int (*AE_GetFlicker)(struct __cam_ae_handle_t *, AE_BANDING *);
typedef int (*AE_SetFlicker)(struct __cam_ae_handle_t *, AE_BANDING);
typedef int (*AE_SetFastMode)(struct __cam_ae_handle_t *, bool);
typedef int (*AE_SetConvergeThd)(struct __cam_ae_handle_t *, u32, u32);
typedef int (*AE_GetConvergeThd)(struct __cam_ae_handle_t *, u32 *, u32 *);
typedef int (*AE_SetConvergeSpeed)(struct __cam_ae_handle_t *, u32 *, u32 *);
typedef int (*AE_GetConvergeSpeed)(struct __cam_ae_handle_t *, u32 *, u32 *);
typedef int (*AE_SetAEStrategy)(struct __cam_ae_handle_t *, AE_STRATEGY_PARAM);
typedef int (*AE_GetAEStrategy)(struct __cam_ae_handle_t *, AE_STRATEGY_PARAM *);
typedef int (*AE_SetAEStrategyProp)(struct __cam_ae_handle_t *, u32, u32);
typedef int (*AE_GetAEStrategyProp)(struct __cam_ae_handle_t *, u32 *, u32 *);
typedef bool (*AE_isStable)(struct __cam_ae_handle_t *);
typedef bool (*AE_isReachBoundary)(struct __cam_ae_handle_t *);
typedef bool (*AE_needFlash)(struct __cam_ae_handle_t *);
typedef int (*AE_SetFlash)(struct __cam_ae_handle_t *, bool);
typedef int (*AE_SetNightVisionThd)(struct __cam_ae_handle_t *, s32, s32);
typedef bool (*AE_needIRLED)(struct __cam_ae_handle_t *);
typedef int (*AE_GetMV)(struct __cam_ae_handle_t *, s32 *);
typedef int (*AE_GetAvgRGB)(struct __cam_ae_handle_t *, u8 *);
typedef int (*AE_GetWDRRatio)(struct __cam_ae_handle_t *, u32 *);
typedef int (*AE_SetWDREnable)(struct __cam_ae_handle_t *, bool);
typedef int (*AE_GetWDREnable)(struct __cam_ae_handle_t *, bool *);
typedef int (*AE_CustomerApertureCBFunc)(int, void *);
typedef int (*AE_GetDebugInfo)(struct __cam_ae_handle_t *, void *);
typedef int (*AE_SetDebugInfoByItem)(struct __cam_ae_handle_t *, u32);
typedef int (*AE_GetDebugInfoByItem)(struct __cam_ae_handle_t *, u32);
typedef int (*AE_GetParamFromCfg)(struct __cam_ae_handle_t *);
typedef int (*AE_SetParamToCfg)(struct __cam_ae_handle_t *);
typedef struct
{
    u32 u4SensorGain;
    u32 u4PrevSensorGain;
    u32 u4ISPGain;
    u32 u4PrevISPGain;
    u32 u4TotalGain;
    u32 u4PrevTotalGain;
    u32 u4SensorUSec;
    u32 u4PrevSensorUSec;
    u32 u4Fnx10;
    u32 u4PrevFnx10;
    u32 u4ShutterStepGain;
    u32 gain_delay;
    u32 dgain_delay;
    u32 usec_delay;
    bool bAGainDone;
    bool bDGainDone;
    bool bUSecDone;
    bool bApertureDone;
    u8 uAGainDelayCnt;
    u8 uDGainDelayCnt;
    u8 uUsecDelayCnt;
    u8 uMaxDelayCnt;
    bool bLimited;
    u32 u4MinISPGain;
    u32 u4MinSensorGain;
    u32 u4MinShutter;
    u32 u4MaxISPGain;
    u32 u4MaxSensorGain;
    u32 u4MaxShutter;
    u32 u4HWMaxAperture;
    u32 u4HWMinAperture;
    u32 u4HWSensorMaxGain;
    u32 u4HWSensorMinGain;
    u32 u4HWSensorMaxUS;
    u32 u4HWSensorMinUS;
    u32 u4HWSensorShutterStepNS;
    u32 u4HWISPMaxGain;
} AE_EXPOVAL;

typedef struct
{
    s32 i4Max;
    s32 i4Min;
} AE_MAXMIN_THD;

typedef struct
{
    u32 u4FNx10;
    u32 u4SensorGain;
    u32 u4ISPGain;
    u32 u4USec;
} AE_MANUAL_PLAIN_EXP;

typedef struct
{
    u32 u4Target;
    u32 u4SceneTarget;
    u32 u4EVCompGrad;
    s32 i4EVComp;
    u16 u2ConvOutStableThd;
    u16 u2ConvIntoStableThd;
    INTP_LUT strConvRatio;
    AE_STRATEGY_PARAM strStrategyParam;
    AE_BANDING eFlicker;
    AE_FLICKER_MODE eFlickerMode;
    AE_EXPO_TBL strPlainExpoTbl;
    AE_MANUAL_PLAIN_EXP strPlainExpo;
    AE_APEX_EXPO strApexExpo;
    AE_WIN_WGT eWinWght;
    AE_WIN_WGT eChangeWinWght;
    u32 u4Wghts[1024];
    bool bBacklight;
    AE_SCENE_MODE eSceneMode;
    AE_SCENE eScene;
    AE_MAXMIN_THD strIrLED;
} AE_USER_SETTING;

typedef struct
{
    bool bEnable;
    u32 u4StableY;
    u32 u4UnStableCount;
    u32 u4BrightYDiffThd;
    u32 u4UnStableBrightCountThd;
    u32 u4DarkYDiffThd;
    u32 u4UnStableDarkCountThd;
} AE_AS;

typedef struct
{
    u32 u4X_Proj[16][80];
    u32 u4X_ProjSumY[16][16];
    u32 u4Y_Proj[16][128];
    u32 u4Y_ProjSumY[16][16];
    u32 u4XPrj_Center[16];
    u32 u4XPrj_Upper[16];
    u32 u4XPrj_Lower[16];
    u32 u4YPrj_Center[16];
    u32 u4YPrj_Upper[16];
    u32 u4YPrj_Lower[16];
    u32 u4XMV0SAD[16][16];
    u32 u4YMV0SAD[16][16];
    u32 uXSAD[16][16];
    u32 uXQLow[16][16];
    u32 uXQHigh[16][16];
    u32 uYSAD[16][16];
    u32 uYQLow[16][16];
    u32 uYQHigh[16][16];
    s32 i4XVector[16][16];
    s32 i4YVector[16][16];
    u32 uXVectorConf[16][16];
    u32 uXVectorSum[16][16];
    u32 uYVectorConf[16][16];
    u32 uYVectorSum[16][16];
    u32 u4MVSAD[16][16];
    u32 u4XYSAD[16][16];
    u32 u4WholeFrameAvgY;
} XYMotionVector;

typedef struct
{
    u32 u4XFrames;
    u32 u4YFrames;
} MotionSpeed;

typedef enum
{
    eFPS_FIX = 0,
    eFPS_FLOAT_W_STEP = 1,
    eFPS_FLOAT_WO_STEP = 2,
} AE_FPS_CTRL;

typedef enum
{
    COMP_BY_ISP_GAIN = 0,
    COMP_BY_SENSOR_GAIN = 1,
} AE_SHUTTER_COMP_GAIN;

struct __cam_ae_handle_t
{
    AE_StateMachine pAE_StateMachine;
    AE_ChangeSensor pAE_ChangeSensor;
    AE_ProcessCMD pAE_ProcessCMD;
    AE_CALLBACK pAE_CALLBACK;
    AE_Enable pAE_Enable;
    AE_Disable pAE_Disable;
    AE_Pause pAE_Pause;
    AE_Resume pAE_Resume;
    AE_GetSMState pAE_GetSMState;
    AE_TESTPIN pAE_TESTPIN;
    AE_SetTarget pAE_SetTarget;
    AE_GetTarget pAE_GetTarget;
    AE_SetExpMode pAE_SetExpMode;
    AE_GetExpMode pAE_GetExpMode;
    AE_SetOpMode pAE_SetOpMode;
    AE_SetSV pAE_SetSV;
    AE_GetSV pAE_GetSV;
    AE_SetTV pAE_SetTV;
    AE_GetTV pAE_GetTV;
    AE_SetAV pAE_SetAV;
    AE_GetAV pAE_GetAV;
    AE_SetManualExpo pAE_SetManualExpo;
    AE_GetManualExpo pAE_GetManualExpo;
    AE_GetCurExpo pAE_GetCurExpo;
    AE_SetManualExpoWGain pAE_SetManualExpoWGain;
    AE_GetManualExpoWGain pAE_GetManualExpoWGain;
    AE_GetCurExpoWGain pAE_GetCurExpoWGain;
    AE_SetMinMaxShutterUS pAE_SetMinMaxShutterUS;
    AE_GetMinMaxShutterUS pAE_GetMinMaxShutterUS;
    AE_SetMinMaxAperture pAE_SetMinMaxAperture;
    AE_GetMinMaxAperture pAE_GetMinMaxAperture;
    AE_SetLongShutterLVx10Thd pAE_SetLongShutterLVx10Thd;
    AE_GetLongShutterLVx10Thd pAE_GetLongShutterLVx10Thd;
    AE_SetMaxGains pAE_SetMaxGains;
    AE_GetMaxGains pAE_GetMaxGains;
    AE_SetMinGains pAE_SetMinGains;
    AE_GetMinGains pAE_GetMinGains;
    AE_SetPlainExpTbl pAE_SetPlainExpTbl;
    AE_GetPlainExpTbl pAE_GetPlainExpTbl;
    AE_SetEVComp pAE_SetEVComp;
    AE_GetEVComp pAE_GetEVComp;
    AE_SetEVGrad pAE_SetEVGrad;
    AE_GetEVGrad pAE_GetEVGrad;
    AE_SetCaliType pAE_SetCaliType;
    AE_SetFastMode pAE_SetFastMode;
    AE_SetConvergeThd pAE_SetConvergeThd;
    AE_GetConvergeThd pAE_GetConvergeThd;
    AE_SetConvergeSpeed pAE_SetConvergeSpeed;
    AE_GetConvergeSpeed pAE_GetConvergeSpeed;
    AE_SetAEStrategy pAE_SetAEStrategy;
    AE_GetAEStrategy pAE_GetAEStrategy;
    AE_SetAEStrategyProp pAE_SetAEStrategyProp;
    AE_GetAEStrategyProp pAE_GetAEStrategyProp;
    AE_isStable pAE_isStable;
    AE_isReachBoundary pAE_isReachBoundary;
    AE_needFlash pAE_needFlash;
    AE_SetFlash pAE_SetFlash;
    AE_Plain2Apex pAE_Plain2Apex;
    AE_Apex2Plain pAE_Apex2Plain;
    AE_GetISO2Gain pAE_GetISO2Gain;
    AE_GetSV2Gain pAE_GetSV2Gain;
    AE_GetTV2USec pAE_GetTV2USec;
    AE_GetLV pAE_GetLV;
    AE_GetCurLV pAE_GetCurLV;
    AE_GetCurBV pAE_GetCurBV;
    AE_SetNightVisionThd pAE_SetNightVisionThd;
    AE_needIRLED pAE_needIRLED;
    AE_SetCalibrationData pAE_SetCalibrationData;
    AE_GetAvgY pAE_GetAvgY;
    AE_GetHist pAE_GetHist;
    AE_GetLumY pAE_GetLumY;
    AE_CalLumY pAE_CalLumY;
    AE_SetAEWinWgtType pAE_SetAEWinWgtType;
    AE_SetAEWinWgt pAE_SetAEWinWgt;
    AE_GetAEWinWgtType pAE_GetAEWinWgtType;
    AE_GetAEWinWgt pAE_GetAEWinWgt;
    AE_SetNthWin pAE_SetNthWin;
    AE_GetNumWin pAE_GetNumWin;
    AE_SetNthWin pAE_SetNthObjWin;
    AE_GetNumWin pAE_GetNumObjWin;
    AE_SetAEWin pAE_SetAEWin;
    AE_GetFFPS pAE_GetFFPS;
    AE_SetFFPS pAE_SetFFPS;
    AE_SetISO pAE_SetISO;
    AE_GetISO pAE_GetISO;
    AE_SetGain pAE_SetGain;
    AE_GetGain pAE_GetGain;
    AE_GetScene pAE_GetScene;
    AE_SetScene pAE_SetScene;
    AE_GetFlicker pAE_GetFlicker;
    AE_SetFlicker pAE_SetFlicker;
    AE_SetFlickerMode pAE_SetFlickerMode;
    AE_GetFlickerMode pAE_GetFlickerMode;
    AE_GetMV pAE_GetMV;
    AE_GetAvgRGB pAE_GetAvgRGB;
    AE_GetWDRRatio pAE_GetWDRRatio;
    AE_SetWDREnable pAE_SetWDREnable;
    AE_GetWDREnable pAE_GetWDREnable;
    AE_GetDebugInfo pAE_GetDebugInfo;
    AE_SetDebugInfoByItem pAE_SetDebugInfoByItem;
    AE_GetDebugInfoByItem pAE_GetDebugInfoByItem;
    AE_GetParamFromCfg pAE_GetParamFromCfg;
    AE_SetParamToCfg pAE_SetParamToCfg;
    AE_CustomerApertureCBFunc pAE_CustomerApertureCBFunc;
    void *pAE_CustomerApertureCBData;
    u32 (*release)(struct __cam_ae_handle_t *);
    AE_SM state;
    AE_EXP_MODE eExpMode;
    AE_OP_MODE eOpMode;
    u32 SyncFrameCnt;
    bool bForceReCal;
    bool bAECalDone;
    u8 uDbgLevel;
    u32 u4Target;
    INTP_LUT strTargetLut;
    u32 u4SceneTarget;
    u32 u4UpperTarget;
    u32 u4LowerTarget;
    u32 u4EVCompGrad;
    s32 i4EVComp;
    s32 i4EVCompValue;
    u16 u2ConvIntoStableThd;
    u16 u2ConvOutStableThd;
    u16 u2CnvgRatio;
    INTP_LUT strConvRatio;
    u16 u2IRFeedBakckRatio;
    u16 u2IRFeedBakckRatioPre;
    u16 u2IRFeedBakckRatioMinLimit;
    u16 u2IRMaxLimit;
    u16 u2TotalMaxLimit;
    u16 u2IRMaxLimitBackup;
    u16 u2TotalMaxLimitBackup;
    s32 i4_K1_Of_IR_Index_x10000;
    AE_BANDING eFlicker;
    AE_FLICKER_MODE eFlickerMode;
    AE_EXPO_TBL strPlainExpoTbl;
    AE_APEX_EXPOTBL strCurExpoTbl;
    u8 bStable;
    u32 u4PredY;
    u32 u4PreY;
    u32 u4CurY;
    u32 u4PreAvgY;
    u32 u4AvgY;
    u8 uHistMaxY;
    u32 u4AvgY_IR;
    u16 u2IR_idx;
    u32 u4ISO;
    u32 u4CurLVx10;
    s32 i4CurBV;
    u32 u4AppliedGain;
    AE_EXPOVAL strExpoVal;
    bool bDoFastAE;
    u32 u4Wghts[3][1024];
    u32 u4LumY[1024];
    s32 i4DeltaEV;
    u32 u4InitShutter;
    u32 u4InitGain;
    u32 u4InitFNum;
    u32 u4LinearityDeltaEV;
    INTP_LUT strTargetWeightingByLinearityLUT;
    AE_CAL_EXPO strCalExpo;
    AE_APEX_EXPO strPreExpo;
    AE_APEX_EXPO strCurExpo;
    AE_APEX_EXPO strNextExpo;
    AE_APEX_EXPO strManualExp;
    AE_AS strAEAS;
    AE_STAT strAEStat;
    u32 u4GridNum;
    u32 u4SearchRange;
    XYMotionVector strPrevProj;
    XYMotionVector strCurProj;
    MotionSpeed strSpeed;
    u32 u4MSmooth;
    AE_STRATEGY_PARAM strStrategyParam;
    AE_STRATEGY_BTDT strStrategyBTDT;
    AE_SCENE_DR strSceneDR;
    AE_TONEBALANCE_TARGET strToneBalance;
    AE_FGBGBALANCE_TARGET strFgBgBalance;
    AE_WDR_SPEC strWDR;
    AE_CALIDATA strCaliData;
    AE_HIST_TYPE eHistType;
    AE_STATIS *pAEStatis;
    unsigned int : 32;
    unsigned int : 32;
    AE_STATIS strDRAMAEStatis;
    int error_cnt;
    bool bEnableWDR;
    bool bIrLedOn;
    bool bFlashOn;
    bool bOneShot;
    AE_FPS_CTRL eFPSCtrl;
    AE_SHUTTER_COMP_GAIN eShutterCompGain;
    u32 u4CurFPS;
    u32 u4FPSGetFromSetFFPS;
    u32 u4LongShutterLVx10Thd;
    bool bUseDgain2CompBanding;
    u32 u4BandingGain;
    AE_SCENE_MODE eSceneMode;
    AE_SCENE eScene;
    u32 u4NightSceneExtNum;
    AE_MAXMIN_THD strIrLED;
    bool user_setting_changed;
    AE_USER_SETTING user_setting;
    pthread_mutex_t CmdMutex;
    pthread_cond_t CmdCond;
    pthread_mutex_t MutexAECalDone;
    pthread_cond_t CondAECalDone;
    pthread_t u4StateMachineID;
    bool bSMExitFlag;
    struct __camsensor_handle_t *sensor;
    isp_hal_handle_t *isp;
    unsigned int : 32;
    unsigned int : 32;
};

typedef struct __cam_ae_handle_t cam_ae_handle_t;
u32 ae_handle_init(void *, isp_hal_handle_t *, struct __camsensor_handle_t *);
u32 ae_handle_release(struct __cam_ae_handle_t *);

#endif
