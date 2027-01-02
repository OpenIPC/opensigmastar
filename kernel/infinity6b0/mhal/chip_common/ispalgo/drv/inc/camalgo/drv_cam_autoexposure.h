#ifndef _MHAL_CHIP_COMMON_ISPALGO_DRV_INC_CAMALGO_DRV_CAM_AUTOEXPOSURE_H_
#define _MHAL_CHIP_COMMON_ISPALGO_DRV_INC_CAMALGO_DRV_CAM_AUTOEXPOSURE_H_

#include "../../../../isp/common/drv_ms_isp_general.h"
#include "../../../hal/infinity6b0/inc/camalgo/iq_apiset.h"
#include "../../pub/drv_ms_rwcfg.h"
#include "../../pub/isp_3a_if.h"
#include "../../pub/mi_isp_3a_datatype.h"
#include "iq_utility.h"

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
    AE_FLICKER_DETECT_60HZ = 0,
    AE_FLICKER_DETECT_50HZ = 1,
} AE_FLICKER_DETECT_MODE;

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
    unsigned int u4ISO100Gain;
    unsigned int u4MinISO;
    int i4BVOffset;
    int i4AVOffset;
    unsigned int u4ModuleFN;
} AE_CALIDATA;

typedef struct
{
    int i4TVxBASE;
    int i4SSVxBASE;
    int i4DSVxBASE;
    int i4AVxBASE;
    int i4BVxBASE;
} AE_APEX_EXPO;

typedef struct
{
    short unsigned int u2NumPoints;
    AE_APEX_EXPO Points[16];
    AE_APEX_EXPO MaxBV;
    AE_APEX_EXPO MinBV;
} AE_APEX_EXPOTBL;

typedef struct
{
    unsigned char Upper;
    unsigned char Lower;
    int i4TargetBV;
    int i4DeltaxBASE;
    AE_APEX_EXPO strCurExpo;
    AE_APEX_EXPO strOutputExpo;
} AE_CAL_EXPO;

typedef struct
{
    short unsigned int u2FNumx10;
    unsigned int u4ExpoUSec;
    unsigned int u4StdISO;
    unsigned int u4LVx10;
} AE_PLAIN_EXPO;

typedef struct
{
    AE_PLAIN_EXPO strPlainExpo;
    AE_APEX_EXPO strApexExpo;
} AE_EV_CONVERSION;

typedef struct
{
    INTP_LUT AeHdrRatio;
} AE_HDR_TYPE;

typedef enum
{
    AE_TONE_BRIGHT = 0,
    AE_TONE_DARK = 1,
} AE_TONE;

typedef enum
{
    AE_HIST_OP_ACC_PCENT = 0,
    AE_HIST_OP_ACC_THD = 1,
} AE_HIST_OP;

typedef struct
{
    unsigned int u4AvgYx10;
    unsigned int u4AvgYx40;
    unsigned int u4MaxPcentY;
    unsigned int u4MaxPcentx10;
    unsigned int u4AccPcentx10;
    AE_HIST_OP eHistOp;
    AE_TONE eStartPoint;
    MS_CAM_BOOL bSkip;
    unsigned int u4TotalPcentx10;
    unsigned int u4SkipPcentx10;
    unsigned int u4TotalThd;
    unsigned int u4SkipThd;
    unsigned int u4FinalBin;
    unsigned int u4OutputBins;
    unsigned int u4InputBins;
    unsigned int u4TotalPixelCnt;
    unsigned int *pHist;
} AE_HIST_SPEC;

typedef struct
{
    AE_HIST_OP eHistOp;
    AE_TONE eStartPoint;
    MS_CAM_BOOL bSkip;
    INTP_LUT strTotalPcentByLUT;
    INTP_LUT strTargetByLUT;
    unsigned int u4SkipPcentx10;
    unsigned int u4StsPcent;
    unsigned int u4StsTargetx10;
    unsigned int u4CurYx10;
} AE_HIST_METERING;

typedef struct
{
    INTP_LUT strBrightPcentByLUT;
    unsigned int u4BTSortBlockYWeighting;
    unsigned int u4StsBrightPcent;
    unsigned int u4StsBTYx10;
    unsigned int u4StsBTBlockYx10;
    INTP_LUT strDarkPcentByLUT;
    unsigned int u4DTSortBlockYWeighting;
    unsigned int u4StsDarkPcent;
    unsigned int u4StsDTBlockYx10;
    unsigned int u4StsDTYx10;
    unsigned int u4DR;
} AE_SCENE_DR;

typedef struct
{
    MS_CAM_BOOL bEnable;
    AE_HIST_METERING strBrightTone;
    INTP_LUT strBTTargetByBV;
    INTP_LUT strBTBYWghtLUT;
    unsigned int u4BTBlockYWeighting;
    unsigned int u4StsBTBlockYx10;
    unsigned int u4StsBTWghtYx10;
    unsigned int u4StsBTBVProb;
    unsigned int u4StsBTDRTargetx10;
    unsigned int u4StsBTTargetx10;
    AE_HIST_METERING strMidDarkToneLimit;
    unsigned int u4StsMTDTTargetUpperx10;
    AE_HIST_METERING strMidTone;
    unsigned int u4StsMTTargetx10;
    AE_HIST_METERING strDarkTone;
    unsigned int u4StsNotSmoothedDTTargetx10;
    unsigned int u4DTBlockYWeighting;
    unsigned int u4StsDTBlockYx10;
    unsigned int u4StsDTDarkWghtYx10;
    unsigned int u4StsDTTargetx10;
    unsigned int u4Strength;
    unsigned int u4Sensitivity;
    unsigned int u4StsFinalTarget;
} AE_TONEBALANCE_TARGET;

typedef struct
{
    short unsigned int u2FNumx10;
    unsigned int u4USec;
    unsigned int u4TotalGain;
    unsigned int u4SensorGain;
} AE_EXPO_POINT;

typedef struct
{
    short unsigned int u2NumPoints;
    short unsigned int u2MinISPGain;
    short unsigned int u2MinSensorGain;
    short unsigned int u2MinUSec;
    unsigned int u4MaxISPGain;
    unsigned int u4MaxSensorGain;
    unsigned int u4MaxUSec;
    AE_EXPO_POINT ExpoTbl[16];
    long long unsigned int TotalE[16];
} AE_EXPO_TBL;

typedef enum
{
    AE_HIST_RGB = 0,
    AE_HIST_Y = 1,
} AE_HIST_TYPE;

typedef struct
{
    unsigned int u4RatioX;
    unsigned int u4RatioY;
    int i4CenterOffsetX;
    int i4CenterOffsetY;
    short unsigned int u2NumX;
    short unsigned int u2NumY;
} AE_WIN;

typedef struct
{
    unsigned char NumX;
    unsigned char NumY;
    unsigned char StartX;
    unsigned char StartY;
    unsigned char EndX;
    unsigned char EndY;
    unsigned char StepX[33];
    unsigned char StepY[33];
    unsigned int u4WghtYx10;
    unsigned int u4AvgYx10;
    unsigned int *pBlockCnt;
    unsigned int *pLumYSum;
    unsigned int *pLumYx10;
    unsigned int *pSortedLumYx10;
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
    unsigned int u4MaxLineNum;
    AE_WIN_WGT eWinWght;
    AE_WIN_CFG strWins[2];
    unsigned int u4Hist[3][128];
    unsigned int u4HistTotalPixel[3];
    unsigned int u4FlickerDetectACC[2][32];
    int u4FlickerDetectAmp[16];
    unsigned int u4FlickerExACCCur[8][32];
    unsigned int u4FlickerExACCRef[8][32];
} AE_STAT;

typedef struct
{
    AE_STRATEGY eStrategy;
    unsigned int u4Weighting;
    INTP_LUT strUpperBound;
    INTP_LUT strLowerBound;
    unsigned int u4BrightToneStrength;
    unsigned int u4BrightToneSensitivity;
    unsigned int u4DarkToneStrength;
    unsigned int u4DarkToneSensitivity;
    unsigned int u4AutoStrength;
    unsigned int u4AutoSensitivity;
} AE_STRATEGY_PARAM;

typedef struct
{
    AE_HIST_METERING strBrightTone;
    unsigned int u4BTFinalTarget;
    unsigned int u4BTStrength;
    unsigned int u4BTSensitivity;
    AE_HIST_METERING strDarkTone;
    unsigned int u4DTFinalTarget;
    unsigned int u4DTStrength;
    unsigned int u4DTSensitivity;
    unsigned int u4StsFinalTarget;
} AE_STRATEGY_BTDT;

typedef enum
{
    AE_STGY_PRIORITY_BRIGHTTONE = 0,
    AE_STGY_PRIORITY_DARKTONE = 1,
} AE_STRATEGYEX_PRIORITY;

typedef enum
{
    AE_STGY_MODE_COUNT = 0,
    AE_STGY_MODE_TARGET = 1,
} AE_STRATEGYEX_MODE;

typedef struct
{
    MI_ISP_BOOL_e bEnable;
    AE_STRATEGYEX_MODE eMode;
    AE_STRATEGYEX_PRIORITY ePriority;
    short unsigned int u2BT_NodeNum;
    int u4BT_NodeBV[16];
    unsigned int u4BT_ThdY[16];
    unsigned int u4BT_Percentx10[16];
    unsigned int u4BT_TargetYx10[16];
    unsigned int u4BT_MaxOffsetDown[16];
    short unsigned int u2DT_NodeNum;
    int u4DT_NodeBV[16];
    unsigned int u4DT_ThdY[16];
    unsigned int u4DT_Percentx10[16];
    unsigned int u4DT_TargetYx10[16];
    unsigned int u4DT_MaxOffsetUp[16];
} AE_STRATEGYEX_MI_PARAM;

typedef struct
{
    MS_CAM_BOOL bEnable;
    AE_STRATEGYEX_MODE eMode;
    AE_STRATEGYEX_PRIORITY ePriority;
    INTP_LUT strBTThdY;
    INTP_LUT strBTPercentx10;
    INTP_LUT strBTTargetx10;
    INTP_LUT strLowerBound;
    INTP_LUT strDTThdY;
    INTP_LUT strDTPercentx10;
    INTP_LUT strDTTargetx10;
    INTP_LUT strUpperBound;
} AE_STRATEGYEX_PARAM;

typedef struct
{
    short unsigned int u2GMBlendRatio;
    short unsigned int u2UpperLimitTargetx10;
    short unsigned int u2LowerLimitTargetx10;
    short unsigned int u2BTCntPcntx10;
    short unsigned int u2DTCntPcntx10;
    short unsigned int u2BTYx10;
    short unsigned int u2DTYx10;
} AE_STRATEGYEX_INFO;

typedef struct
{
    AE_STRATEGYEX_PARAM strParam;
    AE_STRATEGYEX_INFO strInfo;
    unsigned char uCurBTThdY;
    unsigned char uCurDTThdY;
    short unsigned int u2MaxOffsetDown;
    short unsigned int u2MaxOffsetUp;
} AE_STRATEGYEX;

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
    MS_CAM_BOOL bRefLV;
    AE_PLAIN_EXPO strPlainExpo;
    AE_GEN_APEX eOption;
    AE_APEX_EXPO strApexExpo;
} AE_EV_CONV;

typedef struct
{
    unsigned int u4SensorGain;
    unsigned int u4PrevSensorGain;
    unsigned int u4ISPGain;
    unsigned int u4PrevISPGain;
    unsigned int u4TotalGain;
    unsigned int u4PrevTotalGain;
    unsigned int u4SensorUSec;
    unsigned int u4PrevSensorUSec;
    short unsigned int u2Fnx10;
    short unsigned int u2PrevFnx10;
    long long unsigned int u8PrevTotalEnergy;
    long long unsigned int u8TargetTotalEnergy;
    unsigned int u4ShutterStepGain;
    MS_CAM_BOOL bLimited;
    short unsigned int u2HWMinAperture;
    short unsigned int u2HWMaxAperture;
    short unsigned int u2MinISPGain;
    short unsigned int u2MinSensorGain;
    short unsigned int u2MinShutter;
    unsigned int u4MaxISPGain;
    unsigned int u4MaxSensorGain;
    unsigned int u4MaxShutter;
    short unsigned int u2HWSensorMinUS;
    short unsigned int u2HWSensorMinGain;
    unsigned int u4HWSensorMaxUS;
    unsigned int u4HWSensorMaxGain;
    unsigned int u4HWSensorShutterStepNS;
    unsigned int u4HWISPMaxGain;
} AE_EXPOVAL;

typedef struct
{
    int i4Max;
    int i4Min;
} AE_MAXMIN_THD;

typedef struct
{
    short unsigned int u2FNx10;
    unsigned int u4SensorGain;
    unsigned int u4ISPGain;
    unsigned int u4USec;
} AE_MANUAL_PLAIN_EXP;

typedef struct
{
    MS_CAM_BOOL bEnable;
    short unsigned int u16MaxYWithIR;
    short unsigned int u16MinISPGainCompRatio;
} AE_RGBIR_AE;

typedef enum
{
    eMD_LOCAL_MOTION = 0,
    eMD_GLOBAL_MOTION = 1,
} AE_MD_STATE;

typedef struct
{
    MS_CAM_BOOL bEnable;
    short unsigned int u2DiffThd;
    short unsigned int u2Percent;
} AE_STABILIZER_PARAM;

typedef struct
{
    AE_MD_STATE eMDState;
    short unsigned int u2TriggerCnt;
    ISP_AE_AVGS strRefAEStatis[1024];
} AE_STABILIZER_INFO;

typedef struct
{
    AE_STABILIZER_PARAM strParam;
    AE_STABILIZER_INFO strInfo;
} AE_STABILIZER;

struct AE_FLICKER_DETECT_TYPE_s
{
    MS_CAM_BOOL bEnable;
    OP_TYPE enOpType;
    unsigned char uAmpSensitivity;
    unsigned char uScoreThd;
    unsigned char uRefreshCycles;
    unsigned char uValidTimesThd;
    AE_FLICKER_DETECT_MODE eFlickerType;
};

typedef struct AE_FLICKER_DETECT_TYPE_s AE_FLICKER_DETECT_TYPE_t;

typedef struct
{
    unsigned int u4EVCompGrad;
    int i4EVComp;
    short unsigned int u2ConvOutStableThd;
    short unsigned int u2ConvIntoStableThd;
    INTP_LUT strConvRatio;
    AE_STRATEGY_PARAM strStrategyParam;
    AE_STRATEGYEX_PARAM strStrategyExParam;
    AE_BANDING eFlicker;
    AE_FLICKER_MODE eFlickerMode;
    AE_FLICKER_DETECT_TYPE_t strFlickerEx;
    AE_EXPO_TBL strPlainExpoTbl;
    AE_EXPO_TBL strPlainShortExpoTbl;
    AE_MANUAL_PLAIN_EXP strPlainExpo;
    AE_MANUAL_PLAIN_EXP strPlainExpoShort;
    AE_APEX_EXPO strApexExpo;
    AE_APEX_EXPO strApexExpoShort;
    AE_WIN_WGT eWinWght;
    AE_WIN_WGT eChangeWinWght;
    unsigned char uWghts[3][1024];
    AE_EXP_MODE eExpMode;
    AE_SCENE_MODE eSceneMode;
    AE_SCENE eScene;
    AE_RGBIR_AE strRGBIRAE;
    INTP_LUT strAeHdr;
    AE_MAXMIN_THD strIrLED;
    AE_STABILIZER_PARAM strStbParam;
} AE_USER_SETTING;

typedef struct
{
    MS_CAM_BOOL bEnable;
    unsigned int u4StableY;
    unsigned int u4UnStableCount;
    unsigned int u4BrightYDiffThd;
    unsigned int u4UnStableBrightCountThd;
    unsigned int u4DarkYDiffThd;
    unsigned int u4UnStableDarkCountThd;
} AE_TimeBuffer;

typedef struct
{
    AE_FLICKER_DETECT_TYPE_t strParam;
    unsigned char bShowMessage;
    unsigned char bWaitingEffective;
    unsigned char bScoreEffective;
    short unsigned int u2Score;
    unsigned int u4FlickerCnt;
    unsigned int u4SamplingAvg;
    unsigned int u4ValidTimes;
    unsigned char uPeriod;
    unsigned char uCycleCnt;
    unsigned int u4CycleDiffMax[8];
    unsigned int u4CycleDiffMin[8];
    short unsigned int u2DetectedCnt;
    unsigned char uPreFps;
} AE_AUTO_FLICKER_SETTING;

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

struct __cam_ae_handle_t;

typedef int (*AE_CalLumY)(struct __cam_ae_handle_t *);

typedef int (*AE_GetBV)(struct __cam_ae_handle_t *, AE_APEX_EXPO, unsigned int);

typedef unsigned int (*AE_GetLV)(struct __cam_ae_handle_t *, AE_APEX_EXPO);

typedef int (*AE_ProcessAE)(struct __cam_ae_handle_t *);

typedef unsigned int (*AE_StrategyEX_GetSceneTarget)(struct __cam_ae_handle_t *);

typedef unsigned int (*AE_StrategyEX_GetToneY)(struct __cam_ae_handle_t *);

typedef unsigned int (*AE_StrategyEX_GetCntPcntx10)(struct __cam_ae_handle_t *);

typedef unsigned int (*AE_StrategyEX_GetGMBlendRatio)(struct __cam_ae_handle_t *);

typedef unsigned int (*AE_GetSceneTarget)(struct __cam_ae_handle_t *);

typedef int (*AE_GetSceneDynamicRange)(struct __cam_ae_handle_t *);

typedef unsigned int (*AE_GetToneBalanceTarget)(struct __cam_ae_handle_t *);

typedef unsigned int (*AE_GetStrategyBTDT)(struct __cam_ae_handle_t *);

typedef int (*AE_CalHistogram)(struct __cam_ae_handle_t *, AE_HIST_SPEC *);

typedef unsigned int (*AE_CalSortYByPcent)(struct __cam_ae_handle_t *, unsigned char, MS_CAM_BOOL, unsigned int);

typedef int (*AE_CalPvExpo)(struct __cam_ae_handle_t *, AE_APEX_EXPO *, AE_APEX_EXPO *);

typedef int (*AE_CalPvExpoShort)(struct __cam_ae_handle_t *, AE_APEX_EXPO *);

typedef int (*AE_CalSmoothExpo)(struct __cam_ae_handle_t *);

typedef int (*AE_CalIntpApex)(struct __cam_ae_handle_t *, int, long long unsigned int, AE_CAL_EXPO *, AE_APEX_EXPO *, AE_EXPOVAL *);

typedef int (*AE_CalIntpApexShort)(struct __cam_ae_handle_t *, int, long long unsigned int, AE_CAL_EXPO *, AE_APEX_EXPO *, AE_EXPOVAL *);

typedef int (*AE_CalApexTblIdx)(struct __cam_ae_handle_t *, AE_CAL_EXPO *);

typedef int (*AE_CalApexTblIdxShort)(struct __cam_ae_handle_t *, AE_CAL_EXPO *);

typedef int (*AE_CalApexAuto2)(struct __cam_ae_handle_t *, unsigned char, unsigned char, AE_APEX_EXPO *, AE_EXPOVAL *);

typedef int (*AE_CalApexAV2)(struct __cam_ae_handle_t *, unsigned char, unsigned char, AE_APEX_EXPO *);

typedef int (*AE_CalApexSV2)(struct __cam_ae_handle_t *, unsigned char, unsigned char, AE_APEX_EXPO *);

typedef int (*AE_CalApexTV)(struct __cam_ae_handle_t *, unsigned char, unsigned char, AE_APEX_EXPO *);

typedef int (*AE_DoDeBanding)(struct __cam_ae_handle_t *, AE_APEX_EXPO *, AE_EXPOVAL *);

typedef MS_CAM_BOOL (*AE_FurtherLimitOnAperture)(struct __cam_ae_handle_t *);

typedef int (*AE_FindClosestAV)(struct __cam_ae_handle_t *, int, unsigned char, unsigned char);

typedef int (*AE_LimitMinMax)(struct __cam_ae_handle_t *, AE_APEX_EXPO *, AE_EXPOVAL *);

typedef int (*AE_SetExposure)(struct __cam_ae_handle_t *, AE_APEX_EXPO, AE_EXPOVAL *);

typedef unsigned char (*AE_GetExpTblMaxIdx)(struct __cam_ae_handle_t *);

typedef unsigned char (*AE_GetExpTblMaxIdxShort)(struct __cam_ae_handle_t *);

typedef MS_CAM_BOOL (*AE_isConverged)(struct __cam_ae_handle_t *);

typedef MS_CAM_BOOL (*AE_isReachBoundary)(struct __cam_ae_handle_t *);

typedef MS_CAM_BOOL (*AE_isStable)(struct __cam_ae_handle_t *);

typedef int (*AE_CheckLinearity)(struct __cam_ae_handle_t *, AE_APEX_EXPO, AE_APEX_EXPO, unsigned int, unsigned int);

typedef MS_CAM_BOOL (*AE_CheckTimeBuffer)(struct __cam_ae_handle_t *);

typedef int (*AE_SetNthWin)(struct __cam_ae_handle_t *, int, AE_WIN);

typedef int (*AE_SetEVComp)(struct __cam_ae_handle_t *, int, unsigned int);

typedef int (*AE_GetEVComp)(struct __cam_ae_handle_t *, int *, unsigned int *);

typedef int (*AE_SetExpMode)(struct __cam_ae_handle_t *, AE_EXP_MODE);

typedef int (*AE_GetExpMode)(struct __cam_ae_handle_t *, AE_EXP_MODE *);

typedef int (*AE_SetManualExpo)(struct __cam_ae_handle_t *, short unsigned int, unsigned int, unsigned int, unsigned int);

typedef int (*AE_GetManualExpo)(struct __cam_ae_handle_t *, short unsigned int *, unsigned int *, unsigned int *, unsigned int *);

typedef int (*AE_SetManualExpoShort)(struct __cam_ae_handle_t *, short unsigned int, unsigned int, unsigned int, unsigned int);

typedef int (*AE_GetManualExpoShort)(struct __cam_ae_handle_t *, short unsigned int *, unsigned int *, unsigned int *, unsigned int *);

typedef int (*AE_Pause)(struct __cam_ae_handle_t *);

typedef int (*AE_Resume)(struct __cam_ae_handle_t *);

typedef int (*AE_GetSMState)(struct __cam_ae_handle_t *);

typedef int (*AE_SetTarget)(struct __cam_ae_handle_t *, INTP_LUT *);

typedef int (*AE_GetTarget)(struct __cam_ae_handle_t *, INTP_LUT *);

typedef int (*AE_SetConvergeThd)(struct __cam_ae_handle_t *, unsigned int, unsigned int);

typedef int (*AE_GetConvergeThd)(struct __cam_ae_handle_t *, unsigned int *, unsigned int *);

typedef int (*AE_SetConvergeSpeed)(struct __cam_ae_handle_t *, unsigned int *, unsigned int *);

typedef int (*AE_GetConvergeSpeed)(struct __cam_ae_handle_t *, unsigned int *, unsigned int *);

typedef int (*AE_SetMinMaxShutterUS)(struct __cam_ae_handle_t *, short unsigned int, unsigned int);

typedef int (*AE_GetMinMaxShutterUS)(struct __cam_ae_handle_t *, short unsigned int *, unsigned int *);

typedef int (*AE_SetMinMaxAperture)(struct __cam_ae_handle_t *, short unsigned int, short unsigned int);

typedef int (*AE_GetMinMaxAperture)(struct __cam_ae_handle_t *, short unsigned int *, short unsigned int *);

typedef int (*AE_SetMaxGains)(struct __cam_ae_handle_t *, unsigned int, unsigned int);

typedef int (*AE_GetMaxGains)(struct __cam_ae_handle_t *, unsigned int *, unsigned int *);

typedef int (*AE_SetMinGains)(struct __cam_ae_handle_t *, short unsigned int, short unsigned int);

typedef int (*AE_GetMinGains)(struct __cam_ae_handle_t *, short unsigned int *, short unsigned int *);

typedef int (*AE_SetPlainExpTbl)(struct __cam_ae_handle_t *, AE_EXPO_TBL *);

typedef int (*AE_GetPlainExpTbl)(struct __cam_ae_handle_t *, AE_EXPO_TBL *);

typedef int (*AE_SetAeHdrRatio)(struct __cam_ae_handle_t *, AE_HDR_TYPE *);

typedef int (*AE_GetAeHdrRatio)(struct __cam_ae_handle_t *, AE_HDR_TYPE *);

typedef int (*AE_SetAEWinWgtType)(struct __cam_ae_handle_t *, AE_WIN_WGT);

typedef int (*AE_GetAEWinWgtType)(struct __cam_ae_handle_t *, AE_WIN_WGT *);

typedef int (*AE_SetAEWinWgtTbl)(struct __cam_ae_handle_t *, unsigned char *, unsigned char *, unsigned char *);

typedef int (*AE_GetAEWinWgtTbl)(struct __cam_ae_handle_t *, unsigned char *, unsigned char *, unsigned char *);

typedef int (*AE_SetFlicker)(struct __cam_ae_handle_t *, AE_BANDING);

typedef int (*AE_GetFlicker)(struct __cam_ae_handle_t *, AE_BANDING *);

typedef int (*AE_SetFlickerMode)(struct __cam_ae_handle_t *, AE_FLICKER_MODE);

typedef int (*AE_GetFlickerMode)(struct __cam_ae_handle_t *, AE_FLICKER_MODE *);

typedef int (*AE_SetFlickerModeEX)(struct __cam_ae_handle_t *, AE_FLICKER_DETECT_TYPE_t *);

typedef int (*AE_GetFlickerModeEX)(struct __cam_ae_handle_t *, AE_FLICKER_DETECT_TYPE_t *);

typedef int (*AE_SetAEStrategy)(struct __cam_ae_handle_t *, AE_STRATEGY_PARAM *);

typedef int (*AE_GetAEStrategy)(struct __cam_ae_handle_t *, AE_STRATEGY_PARAM *);

typedef int (*AE_SetAEStrategyEX)(struct __cam_ae_handle_t *, AE_STRATEGYEX_MI_PARAM *);

typedef int (*AE_GetAEStrategyEX)(struct __cam_ae_handle_t *, AE_STRATEGYEX_MI_PARAM *);

typedef int (*AE_SetRGBIRAE)(struct __cam_ae_handle_t *, AE_RGBIR_AE *);

typedef int (*AE_GetRGBIRAE)(struct __cam_ae_handle_t *, AE_RGBIR_AE *);

typedef unsigned int (*AE_GetLumY)(struct __cam_ae_handle_t *);

typedef unsigned int (*AE_GetAvgY)(struct __cam_ae_handle_t *);

typedef unsigned int (*AE_GetHist)(struct __cam_ae_handle_t *, unsigned int *);

typedef unsigned int (*AE_GetCurLV)(struct __cam_ae_handle_t *);

typedef int (*AE_GetCurBV)(struct __cam_ae_handle_t *);

typedef int (*AE_GetCurExpo)(struct __cam_ae_handle_t *, short unsigned int *, unsigned int *, unsigned int *, unsigned int *);

typedef int (*AE_GetCurShortExpo)(struct __cam_ae_handle_t *, short unsigned int *, unsigned int *, unsigned int *, unsigned int *);

typedef int (*AE_SetStabilizerParam)(struct __cam_ae_handle_t *, AE_STABILIZER_PARAM *);

typedef int (*AE_GetStabilizerParam)(struct __cam_ae_handle_t *, AE_STABILIZER_PARAM *);

struct __cam_ae_handle_t
{
    AE_CalLumY pAE_CalLumY;
    AE_GetBV pAE_GetBV;
    AE_GetLV pAE_GetLV;
    AE_ProcessAE pAE_ProcessAE;
    AE_StrategyEX_GetSceneTarget pAE_StrategyEX_GetSceneTarget;
    AE_StrategyEX_GetToneY pAE_StrategyEX_GetToneY;
    AE_StrategyEX_GetCntPcntx10 pAE_StrategyEX_GetCntPcntx10;
    AE_StrategyEX_GetGMBlendRatio pAE_StrategyEX_GetGMBlendRatio;
    AE_GetSceneTarget pAE_GetSceneTarget;
    AE_GetSceneDynamicRange pAE_GetSceneDynamicRange;
    AE_GetToneBalanceTarget pAE_GetToneBalanceTarget;
    AE_GetStrategyBTDT pAE_GetStrategyBTDT;
    AE_CalHistogram pAE_CalHistogram;
    AE_CalSortYByPcent pAE_CalSortYByPcent;
    AE_CalPvExpo pAE_CalPvExpo;
    AE_CalPvExpoShort pAE_CalPvExpoShort;
    AE_CalSmoothExpo pAE_CalSmoothExpo;
    AE_CalIntpApex pAE_CalIntpApex;
    AE_CalIntpApexShort pAE_CalIntpApexShort;
    AE_CalApexTblIdx pAE_CalApexTblIdx;
    AE_CalApexTblIdxShort pAE_CalApexTblIdxShort;
    AE_CalApexAuto2 pAE_CalApexAuto2;
    AE_CalApexAV2 pAE_CalApexAV2;
    AE_CalApexSV2 pAE_CalApexSV2;
    AE_CalApexTV pAE_CalApexTV;
    AE_DoDeBanding pAE_DoDeBanding;
    AE_FurtherLimitOnAperture pAE_FurtherLimitOnAperture;
    AE_FindClosestAV pAE_FindClosestAV;
    AE_LimitMinMax pAE_LimitMinMax;
    AE_SetExposure pAE_SetExposure;
    AE_GetExpTblMaxIdx pAE_GetExpTblMaxIdx;
    AE_GetExpTblMaxIdxShort pAE_GetExpTblMaxIdxShort;
    AE_isConverged pAE_isConverged;
    AE_isReachBoundary pAE_isReachBoundary;
    AE_isStable pAE_isStable;
    AE_CheckLinearity pAE_CheckLinearity;
    AE_CheckTimeBuffer pAE_CheckTimeBuffer;
    AE_SetNthWin pAE_SetNthWin;
    AE_SetEVComp pAE_SetEVComp;
    AE_GetEVComp pAE_GetEVComp;
    AE_SetExpMode pAE_SetExpMode;
    AE_GetExpMode pAE_GetExpMode;
    AE_SetManualExpo pAE_SetManualExpo;
    AE_GetManualExpo pAE_GetManualExpo;
    AE_SetManualExpoShort pAE_SetManualExpoShort;
    AE_GetManualExpoShort pAE_GetManualExpoShort;
    AE_Pause pAE_Pause;
    AE_Resume pAE_Resume;
    AE_GetSMState pAE_GetSMState;
    AE_SetTarget pAE_SetTarget;
    AE_GetTarget pAE_GetTarget;
    AE_SetConvergeThd pAE_SetConvergeThd;
    AE_GetConvergeThd pAE_GetConvergeThd;
    AE_SetConvergeSpeed pAE_SetConvergeSpeed;
    AE_GetConvergeSpeed pAE_GetConvergeSpeed;
    AE_SetMinMaxShutterUS pAE_SetMinMaxShutterUS;
    AE_GetMinMaxShutterUS pAE_GetMinMaxShutterUS;
    AE_SetMinMaxAperture pAE_SetMinMaxAperture;
    AE_GetMinMaxAperture pAE_GetMinMaxAperture;
    AE_SetMaxGains pAE_SetMaxGains;
    AE_GetMaxGains pAE_GetMaxGains;
    AE_SetMinGains pAE_SetMinGains;
    AE_GetMinGains pAE_GetMinGains;
    AE_SetPlainExpTbl pAE_SetPlainExpTbl;
    AE_SetPlainExpTbl pAE_SetPlainShortExpTbl;
    AE_GetPlainExpTbl pAE_GetPlainExpTbl;
    AE_GetPlainExpTbl pAE_GetPlainShortExpTbl;
    AE_SetAEWinWgtType pAE_SetAEWinWgtType;
    AE_GetAEWinWgtType pAE_GetAEWinWgtType;
    AE_SetAEWinWgtTbl pAE_SetAEWinWgtTbl;
    AE_GetAEWinWgtTbl pAE_GetAEWinWgtTbl;
    AE_SetFlicker pAE_SetFlicker;
    AE_GetFlicker pAE_GetFlicker;
    AE_SetFlickerMode pAE_SetFlickerMode;
    AE_GetFlickerMode pAE_GetFlickerMode;
    AE_SetFlickerModeEX pAE_SetFlickerModeEX;
    AE_GetFlickerModeEX pAE_GetFlickerModeEX;
    AE_SetAEStrategy pAE_SetAEStrategy;
    AE_GetAEStrategy pAE_GetAEStrategy;
    AE_SetAEStrategyEX pAE_SetAEStrategyEX;
    AE_GetAEStrategyEX pAE_GetAEStrategyEX;
    AE_SetRGBIRAE pAE_SetRGBIRAE;
    AE_GetRGBIRAE pAE_GetRGBIRAE;
    AE_SetAeHdrRatio pAE_SetAeHdrRatio;
    AE_GetAeHdrRatio pAE_GetAeHdrRatio;
    AE_SetStabilizerParam pAE_SetStabilizerParam;
    AE_GetStabilizerParam pAE_GetStabilizerParam;
    AE_GetLumY pAE_GetLumY;
    AE_GetAvgY pAE_GetAvgY;
    AE_GetHist pAE_GetHist;
    AE_GetCurBV pAE_GetCurBV;
    AE_GetCurLV pAE_GetCurLV;
    AE_GetCurExpo pAE_GetCurExpo;
    AE_GetCurShortExpo pAE_GetCurShortExpo;
    AE_SM state;
    AE_EXP_MODE eExpMode;
    AE_OP_MODE eOpMode;
    unsigned int SyncFrameCnt;
    MS_CAM_BOOL bForceReCal;
    MS_CAM_BOOL bAECalDone;
    short unsigned int u2DbgLevel;
    unsigned int u4Targetx10;
    INTP_LUT strTargetLut;
    unsigned int u4SceneTargetx10;
    unsigned int u4UpperTargetx10;
    unsigned int u4LowerTargetx10;
    INTP_LUT EVLUT;
    unsigned int u4EVTargetx10;
    unsigned int u4EVCompGrad;
    int i4EVComp;
    int i4EVCompValue;
    short unsigned int u2ConvIntoStableThd;
    short unsigned int u2ConvOutStableThd;
    short unsigned int u2CnvgRatio;
    INTP_LUT strConvRatio;
    AE_BANDING eFlicker;
    AE_FLICKER_MODE eFlickerMode;
    MS_CAM_BOOL bAutoFlickerFrequencyDetection;
    AE_AUTO_FLICKER_SETTING strFlickerEx;
    AE_EXPO_TBL strPlainExpoTbl;
    AE_EXPO_TBL strPlainShortExpoTbl;
    AE_APEX_EXPOTBL strCurExpoTbl;
    AE_APEX_EXPOTBL strCurExpoTblShort;
    unsigned char bStable;
    unsigned int u4StableCnt;
    unsigned char bConverged;
    unsigned char bReachBoundary;
    unsigned int u4PredYx10;
    unsigned int u4PreYx10;
    unsigned int u4CurYx10;
    unsigned int u4CurY1x10;
    unsigned int u4PreAvgYx10;
    unsigned int u4AvgYx10;
    unsigned int u4AvgY1x10;
    unsigned int u4ISO;
    unsigned int u4CurLVx10;
    int i4CurBV;
    AE_EXPOVAL strExpoVal;
    AE_EXPOVAL strExpoValShort;
    INTP_LUT strAeHdr;
    unsigned char uHistMaxY;
    unsigned char uWghts[3][1024];
    int i4DeltaEV;
    unsigned int u4DeltaEnergyRatio;
    unsigned int u4InitShutter;
    unsigned int u4InitGain;
    unsigned int u4InitFNum;
    unsigned int u4LinearityDeltaEV;
    INTP_LUT strTargetWeightingByLinearityLUT;
    AE_CAL_EXPO strCalExpo;
    AE_CAL_EXPO strCalExpoShort;
    AE_APEX_EXPO strPreExpo;
    AE_APEX_EXPO strCurExpo;
    AE_APEX_EXPO strNextExpo;
    AE_APEX_EXPO strNextExpoShort;
    AE_APEX_EXPO strManualExp;
    AE_APEX_EXPO strManualExpShort;
    AE_TimeBuffer strAETimeBuffer;
    AE_STAT strAEStat;
    AE_STRATEGY_PARAM strStrategyParam;
    AE_STRATEGY_BTDT strStrategyBTDT;
    AE_STRATEGYEX strStrategyEx;
    short unsigned int u2GMBlendRatioBuffer[4];
    AE_SCENE_DR strSceneDR;
    AE_TONEBALANCE_TARGET strToneBalance;
    AE_CALIDATA strCaliData;
    AE_HIST_TYPE eHistType;
    ISP_AE_STATIS *pAEStatis;
    int error_cnt;
    AE_HIST_SPEC strHistSpec;
    AE_STABILIZER strStabilizer;
    MS_CAM_BOOL bIrLedOn;
    MS_CAM_BOOL bOneShot;
    AE_FPS_CTRL eFPSCtrl;
    AE_SHUTTER_COMP_GAIN eShutterCompGain;
    unsigned int u4CurFPS;
    unsigned int u4DebandFPS;
    unsigned int u4LongShutterLVx10Thd;
    MS_CAM_BOOL bUseDgain2CompBanding;
    unsigned int u4BandingGain;
    AE_SCENE_MODE eSceneMode;
    AE_SCENE eScene;
    unsigned int u4NightSceneExtNum;
    AE_MAXMIN_THD strIrLED;
    MS_CAM_BOOL bEnableRGBIRAE;
    short unsigned int u2IRFeedBakckRatio;
    short unsigned int u2IRFeedBakckRatioPre;
    short unsigned int u2IRFeedBakckRatioMinLimit;
    short unsigned int u2IRMaxLimit;
    short unsigned int u2BTofCurY1x10;
    MS_CAM_BOOL user_setting_changed;
    AE_USER_SETTING user_setting;
    ISP_DBGBUF_HANDLE isp_dbg_buf_handle;
    AeInitParam_t *AeInitParameter;
    AeInput_t *AeInputParameter;
    AeOutput_t *AeOutputParameter;
};

typedef struct __cam_ae_handle_t cam_ae_handle_t;

#endif
