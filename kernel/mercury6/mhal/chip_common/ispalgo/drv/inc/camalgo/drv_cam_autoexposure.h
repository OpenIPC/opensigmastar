#ifndef _CHIP_COMMON_ISPALGO_DRV_INC_CAMALGO_DRV_CAM_AUTOEXPOSURE_H_
#define _CHIP_COMMON_ISPALGO_DRV_INC_CAMALGO_DRV_CAM_AUTOEXPOSURE_H_

#include "../../../../isp/common/drv_ms_isp_general.h"
#include "../../../hal/mercury6/inc/camalgo/iq_apiset.h"
#include "../../common/ispalgo_types.h"
#include "../../pub/drv_ms_rwcfg.h"
#include "../../pub/isp_3a_if.h"
#include "../../pub/mi_isp_3a_datatype.h"
#include "iq_utility.h"

struct __cam_ae_handle_t;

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
    MS_U32 u4ISO100Gain;
    MS_U32 u4MinISO;
    MS_S32 i4BVOffset;
    MS_S32 i4AVOffset;
    MS_U32 u4ModuleFN;
} AE_CALIDATA;

typedef struct
{
    MS_S32 i4TVxBASE;
    MS_S32 i4SSVxBASE;
    MS_S32 i4DSVxBASE;
    MS_S32 i4AVxBASE;
    MS_S32 i4BVxBASE;
} AE_APEX_EXPO;

typedef struct
{
    MS_U16 u2NumPoints;
    AE_APEX_EXPO Points[16];
    AE_APEX_EXPO MaxBV;
    AE_APEX_EXPO MinBV;
} AE_APEX_EXPOTBL;

typedef struct
{
    MS_U8 Upper;
    MS_U8 Lower;
    MS_S32 i4TargetBV;
    MS_S32 i4DeltaxBASE;
    AE_APEX_EXPO strCurExpo;
    AE_APEX_EXPO strOutputExpo;
} AE_CAL_EXPO;

typedef struct
{
    MS_U16 u2FNumx10;
    MS_U32 u4ExpoUSec;
    MS_U32 u4StdISO;
    MS_U32 u4LVx10;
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
    MS_U32 u4AvgYx10;
    MS_U32 u4AvgYx40;
    MS_U32 u4MaxPcentY;
    MS_U32 u4MaxPcentx10;
    MS_U32 u4AccPcentx10;
    AE_HIST_OP eHistOp;
    AE_TONE eStartPoint;
    MS_CAM_BOOL bSkip;
    MS_U32 u4TotalPcentx10;
    MS_U32 u4SkipPcentx10;
    MS_U32 u4TotalThd;
    MS_U32 u4SkipThd;
    MS_U32 u4FinalBin;
    MS_U32 u4OutputBins;
    MS_U32 u4InputBins;
    MS_U32 u4TotalPixelCnt;
    MS_U16 *pHist;
} AE_HIST_SPEC;

typedef struct
{
    AE_HIST_OP eHistOp;
    AE_TONE eStartPoint;
    MS_CAM_BOOL bSkip;
    INTP_LUT strTotalPcentByLUT;
    INTP_LUT strTargetByLUT;
    MS_U32 u4SkipPcentx10;
    MS_U32 u4StsPcent;
    MS_U32 u4StsTargetx10;
    MS_U32 u4CurYx10;
} AE_HIST_METERING;

typedef struct
{
    INTP_LUT strBrightPcentByLUT;
    MS_U32 u4BTSortBlockYWeighting;
    MS_U32 u4StsBrightPcent;
    MS_U32 u4StsBTYx10;
    MS_U32 u4StsBTBlockYx10;
    INTP_LUT strDarkPcentByLUT;
    MS_U32 u4DTSortBlockYWeighting;
    MS_U32 u4StsDarkPcent;
    MS_U32 u4StsDTBlockYx10;
    MS_U32 u4StsDTYx10;
    MS_U32 u4DR;
} AE_SCENE_DR;

typedef struct
{
    MS_CAM_BOOL bEnable;
    AE_HIST_METERING strBrightTone;
    INTP_LUT strBTTargetByBV;
    INTP_LUT strBTBYWghtLUT;
    MS_U32 u4BTBlockYWeighting;
    MS_U32 u4StsBTBlockYx10;
    MS_U32 u4StsBTWghtYx10;
    MS_U32 u4StsBTBVProb;
    MS_U32 u4StsBTDRTargetx10;
    MS_U32 u4StsBTTargetx10;
    AE_HIST_METERING strMidDarkToneLimit;
    MS_U32 u4StsMTDTTargetUpperx10;
    AE_HIST_METERING strMidTone;
    MS_U32 u4StsMTTargetx10;
    AE_HIST_METERING strDarkTone;
    MS_U32 u4StsNotSmoothedDTTargetx10;
    MS_U32 u4DTBlockYWeighting;
    MS_U32 u4StsDTBlockYx10;
    MS_U32 u4StsDTDarkWghtYx10;
    MS_U32 u4StsDTTargetx10;
    MS_U32 u4Strength;
    MS_U32 u4Sensitivity;
    MS_U32 u4StsFinalTarget;
} AE_TONEBALANCE_TARGET;

typedef struct
{
    MS_U16 u2FNumx10;
    MS_U32 u4USec;
    MS_U32 u4TotalGain;
    MS_U32 u4SensorGain;
} AE_EXPO_POINT;

typedef struct
{
    MS_U16 u2NumPoints;
    MS_U16 u2MinISPGain;
    MS_U16 u2MinSensorGain;
    MS_U16 u2MinUSec;
    MS_U32 u4MaxISPGain;
    MS_U32 u4MaxSensorGain;
    MS_U32 u4MaxUSec;
    AE_EXPO_POINT ExpoTbl[16];
    MS_U64 TotalE[16];
} AE_EXPO_TBL;

typedef enum
{
    AE_HIST_RGB = 0,
    AE_HIST_Y = 1,
} AE_HIST_TYPE;

typedef struct
{
    MS_U32 u4RatioX;
    MS_U32 u4RatioY;
    MS_S32 i4CenterOffsetX;
    MS_S32 i4CenterOffsetY;
    MS_U16 u2NumX;
    MS_U16 u2NumY;
} AE_WIN;

typedef struct
{
    MS_U8 NumX;
    MS_U8 NumY;
    MS_U8 StartX;
    MS_U8 StartY;
    MS_U8 EndX;
    MS_U8 EndY;
    MS_U8 StepX[33];
    MS_U8 StepY[33];
    MS_U32 u4WghtYx10;
    MS_U32 u4AvgYx10;
    MS_U32 *pBlockCnt;
    MS_U32 *pLumYSum;
    MS_U32 *pLumYx10;
    MS_U32 *pSortedLumYx10;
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
    MS_U32 u4MaxLineNum;
    AE_WIN_WGT eWinWght;
    AE_WIN_CFG strWins[2];
    MS_U16 u2Hist[3][128];
    MS_U16 u2IRHist[256];
    MS_U32 u4HistTotalPixel[3];
    MS_U32 u4IRHistTotalPixel;
    MS_U32 u4FlickerDetectACC[2][32];
    MS_S32 u4FlickerDetectAmp[16];
    MS_U32 u4FlickerExACCCur[8][32];
    MS_U32 u4FlickerExACCRef[8][32];
} AE_STAT;

typedef struct
{
    AE_STRATEGY eStrategy;
    MS_U32 u4Weighting;
    INTP_LUT strUpperBound;
    INTP_LUT strLowerBound;
    MS_U32 u4BrightToneStrength;
    MS_U32 u4BrightToneSensitivity;
    MS_U32 u4DarkToneStrength;
    MS_U32 u4DarkToneSensitivity;
    MS_U32 u4AutoStrength;
    MS_U32 u4AutoSensitivity;
} AE_STRATEGY_PARAM;

typedef struct
{
    AE_HIST_METERING strBrightTone;
    MS_U32 u4BTFinalTarget;
    MS_U32 u4BTStrength;
    MS_U32 u4BTSensitivity;
    AE_HIST_METERING strDarkTone;
    MS_U32 u4DTFinalTarget;
    MS_U32 u4DTStrength;
    MS_U32 u4DTSensitivity;
    MS_U32 u4StsFinalTarget;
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
    MS_U16 u2BT_NodeNum;
    MS_S32 u4BT_NodeBV[16];
    MS_U32 u4BT_ThdY[16];
    MS_U32 u4BT_Percentx10[16];
    MS_U32 u4BT_TargetYx10[16];
    MS_U32 u4BT_MaxOffsetDown[16];
    MS_U16 u2DT_NodeNum;
    MS_S32 u4DT_NodeBV[16];
    MS_U32 u4DT_ThdY[16];
    MS_U32 u4DT_Percentx10[16];
    MS_U32 u4DT_TargetYx10[16];
    MS_U32 u4DT_MaxOffsetUp[16];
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
    MS_U16 u2GMBlendRatio;
    MS_U16 u2UpperLimitTargetx10;
    MS_U16 u2LowerLimitTargetx10;
    MS_U16 u2BTCntPcntx10;
    MS_U16 u2DTCntPcntx10;
    MS_U16 u2BTYx10;
    MS_U16 u2DTYx10;
} AE_STRATEGYEX_INFO;

typedef struct
{
    AE_STRATEGYEX_PARAM strParam;
    AE_STRATEGYEX_INFO strInfo;
    MS_U8 uCurBTThdY;
    MS_U8 uCurDTThdY;
    MS_U16 u2MaxOffsetDown;
    MS_U16 u2MaxOffsetUp;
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
    MS_U32 u4SensorGain;
    MS_U32 u4PrevSensorGain;
    MS_U32 u4ISPGain;
    MS_U32 u4PrevISPGain;
    MS_U32 u4TotalGain;
    MS_U32 u4PrevTotalGain;
    MS_U32 u4SensorUSec;
    MS_U32 u4PrevSensorUSec;
    MS_U16 u2Fnx10;
    MS_U16 u2PrevFnx10;
    MS_U64 u8PrevTotalEnergy;
    MS_U64 u8TargetTotalEnergy;
    MS_U32 u4ShutterStepGain;
    MS_CAM_BOOL bLimited;
    MS_U16 u2HWMinAperture;
    MS_U16 u2HWMaxAperture;
    MS_U16 u2MinISPGain;
    MS_U16 u2MinSensorGain;
    MS_U16 u2MinShutter;
    MS_U32 u4MaxISPGain;
    MS_U32 u4MaxSensorGain;
    MS_U32 u4MaxShutter;
    MS_U16 u2HWSensorMinUS;
    MS_U16 u2HWSensorMinGain;
    MS_U32 u4HWSensorMaxUS;
    MS_U32 u4HWSensorMaxGain;
    MS_U32 u4HWSensorShutterStepNS;
    MS_U32 u4HWISPMaxGain;
} AE_EXPOVAL;

typedef struct
{
    MS_U16 u2FNx10;
    MS_U32 u4SensorGain;
    MS_U32 u4ISPGain;
    MS_U32 u4USec;
} AE_MANUAL_PLAIN_EXP;

typedef struct
{
    MS_CAM_BOOL bEnable;
    MS_U16 u16MaxYWithIR;
    MS_U16 u16MinISPGainCompRatio;
} AE_RGBIR_AE;

typedef enum
{
    eMD_LOCAL_MOTION = 0,
    eMD_GLOBAL_MOTION = 1,
    eMD_FORCE_MOTION = 2,
} AE_MD_STATE;

typedef struct
{
    MS_CAM_BOOL bEnable;
    MS_U16 u2DiffThd;
    MS_U16 u2Percent;
} AE_STABILIZER_PARAM;

typedef struct
{
    MS_CAM_BOOL bEnable;
    INTP_LUT strWeightLuma;
    INTP_LUT strWeightSatCnt;
    MS_U16 u2SatCntThd;
} AE_LUMA_WGT_PARAM;

typedef struct
{
    MS_U32 u4Avg60;
    MS_U32 u4Avg50;
    MS_U32 u4RefreshCnt;
    MS_U32 u4DelayCnt;
} AE_FLICKER_DETECT_STATE;

typedef struct
{
    AE_MD_STATE eMDState;
    MS_U16 u2TriggerCnt;
    MS_U16 u2LocalCntThr;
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
    MS_U8 uAmpSensitivity;
    MS_U8 uScoreThd;
    MS_U8 uRefreshCycles;
    MS_U8 uValidTimesThd;
    AE_FLICKER_DETECT_MODE eFlickerType;
};

typedef struct AE_FLICKER_DETECT_TYPE_s AE_FLICKER_DETECT_TYPE_t;

typedef struct
{
    MS_CAM_BOOL bEnable;
    MS_S32 s4D2N_BvThd;
    MS_U32 u4N2D_VsbLtScoreThd;
} AE_DAYNIGHT_DETECTION_PARAM;

typedef struct
{
    MS_CAM_BOOL bDay2Night;
} AE_DAYNIGHT_DETECTION_INFO;

typedef struct
{
    AE_DAYNIGHT_DETECTION_PARAM strParam;
    AE_DAYNIGHT_DETECTION_INFO strInfo;
} AE_DAYNIGHT_DETECTION;

typedef struct
{
    MS_CAM_BOOL bIsChanged;
    MS_U32 u4EVCompGrad;
    MS_S32 i4EVComp;
    MS_U16 u2ConvOutStableThd;
    MS_U16 u2ConvIntoStableThd;
    INTP_LUT strConvRatio;
    AE_STRATEGY_PARAM strStrategyParam;
    AE_STRATEGYEX_PARAM strStrategyExParam;
    AE_DAYNIGHT_DETECTION_PARAM strDNDetectionParam;
    AE_BANDING eFlicker;
    AE_FLICKER_MODE eFlickerMode;
    AE_FLICKER_DETECT_TYPE_t strFlickerEx;
    AE_EXPO_TBL strPlainLongExpoTbl;
    AE_EXPO_TBL strPlainShortExpoTbl;
    AE_MANUAL_PLAIN_EXP strPlainLongExpo;
    AE_MANUAL_PLAIN_EXP strPlainShortExpo;
    AE_APEX_EXPO strApexLongExpo;
    AE_APEX_EXPO strApexShortExpo;
    AE_WIN_WGT eWinWght;
    MS_U8 uWghts[3][1024];
    AE_EXP_MODE eExpMode;
    AE_RGBIR_AE strRGBIRAE;
    INTP_LUT strAeHdr;
    AE_STABILIZER_PARAM strStbParam;
    AE_LUMA_WGT_PARAM strLumaWgtParam;
} AE_USER_SETTING;

typedef struct
{
    MS_CAM_BOOL bEnable;
    MS_U32 u4StableY;
    MS_U32 u4UnStableCount;
    MS_U32 u4BrightYDiffThd;
    MS_U32 u4UnStableBrightCountThd;
    MS_U32 u4DarkYDiffThd;
    MS_U32 u4UnStableDarkCountThd;
} AE_TimeBuffer;

typedef struct
{
    AE_FLICKER_DETECT_TYPE_t strParam;
    MS_U8 bShowMessage;
    MS_U8 bWaitingEffective;
    MS_U8 bScoreEffective;
    MS_U16 u2Score;
    MS_U32 u4FlickerCnt;
    MS_U32 u4SamplingAvg;
    MS_U32 u4ValidTimes;
    MS_U8 uPeriod;
    MS_U8 uCycleCnt;
    MS_U32 u4CycleDiffMax[8];
    MS_U32 u4CycleDiffMin[8];
    MS_U16 u2DetectedCnt;
    MS_U8 uPreFps;
} AE_AUTO_FLICKER_SETTING;

typedef struct
{
    MS_U8 bEnable;
    MS_U8 bIsValid;
    MS_U8 uInvalidCount;
    MS_U16 u2IRFeedBakckRatio;
    MS_U16 u2IRFeedBakckRatioPre;
    MS_U16 u2IRFeedBakckRatioMinLimit;
    MS_U16 u2IRMaxLimit;
    MS_U16 u2TotalMaxLimit;
    MS_U16 u2IRIdx;
    MS_U16 u2IRAvg;
    MS_U16 u2HistIRTop;
    MS_U16 u2HistYTop;
    MS_S32 i4K1_Of_IR_Index_x10000;
} AE_RGBIR_SETTING;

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

typedef MS_S32 (*AE_CalLumY)(struct __cam_ae_handle_t *);

typedef MS_S32 (*AE_GetBV)(struct __cam_ae_handle_t *);

typedef MS_U32 (*AE_GetLV)(struct __cam_ae_handle_t *);

typedef MS_S32 (*AE_ProcessAE)(struct __cam_ae_handle_t *);

typedef MS_U32 (*AE_StrategyEX_GetSceneTarget)(struct __cam_ae_handle_t *);

typedef MS_U32 (*AE_StrategyEX_GetToneY)(struct __cam_ae_handle_t *);

typedef MS_U32 (*AE_StrategyEX_GetCntPcntx10)(struct __cam_ae_handle_t *);

typedef MS_U32 (*AE_StrategyEX_GetGMBlendRatio)(struct __cam_ae_handle_t *);

typedef MS_U32 (*AE_GetSceneTarget)(struct __cam_ae_handle_t *);

typedef MS_S32 (*AE_GetSceneDynamicRange)(struct __cam_ae_handle_t *);

typedef MS_U32 (*AE_GetToneBalanceTarget)(struct __cam_ae_handle_t *);

typedef MS_U32 (*AE_GetStrategyBTDT)(struct __cam_ae_handle_t *);

typedef MS_S32 (*AE_CalHistogram)(struct __cam_ae_handle_t *, AE_HIST_SPEC *);

typedef MS_U32 (*AE_CalSortYByPcent)(struct __cam_ae_handle_t *, MS_U8, MS_CAM_BOOL, MS_U32);

typedef MS_S32 (*AE_CalPvExpo)(struct __cam_ae_handle_t *);

typedef MS_S32 (*AE_CalPvExpoShort)(struct __cam_ae_handle_t *);

typedef MS_S32 (*AE_CalSmoothExpo)(struct __cam_ae_handle_t *);

typedef MS_S32 (*AE_CalIntpApex)(struct __cam_ae_handle_t *, MS_S32);

typedef MS_S32 (*AE_CalIntpApexShort)(struct __cam_ae_handle_t *, MS_S32, MS_U64);

typedef MS_S32 (*AE_CalApexTblIdx)(struct __cam_ae_handle_t *, AE_CAL_EXPO *);

typedef MS_S32 (*AE_CalApexTblIdxShort)(struct __cam_ae_handle_t *, AE_CAL_EXPO *);

typedef MS_S32 (*AE_CalApexAuto2)(struct __cam_ae_handle_t *, MS_U8, MS_U8, AE_APEX_EXPO *, AE_EXPOVAL *);

typedef MS_S32 (*AE_CalApexAV2)(struct __cam_ae_handle_t *, MS_U8, MS_U8, AE_APEX_EXPO *);

typedef MS_S32 (*AE_CalApexSV2)(struct __cam_ae_handle_t *, MS_U8, MS_U8, AE_APEX_EXPO *);

typedef MS_S32 (*AE_CalApexTV)(struct __cam_ae_handle_t *, MS_U8, MS_U8, AE_APEX_EXPO *);

typedef MS_S32 (*AE_DoDeBanding)(struct __cam_ae_handle_t *, AE_APEX_EXPO *, AE_EXPOVAL *);

typedef MS_CAM_BOOL (*AE_FurtherLimitOnAperture)(struct __cam_ae_handle_t *);

typedef MS_S32 (*AE_FindClosestAV)(struct __cam_ae_handle_t *, MS_S32, MS_U8, MS_U8);

typedef MS_S32 (*AE_LimitMinMax)(struct __cam_ae_handle_t *, AE_APEX_EXPO *, AE_EXPOVAL *);

typedef MS_S32 (*AE_SetExposure)(struct __cam_ae_handle_t *, AE_APEX_EXPO *, AE_EXPOVAL *);

typedef MS_U8 (*AE_GetExpTblMaxIdx)(struct __cam_ae_handle_t *);

typedef MS_U8 (*AE_GetExpTblMaxIdxShort)(struct __cam_ae_handle_t *);

typedef MS_CAM_BOOL (*AE_isConverged)(struct __cam_ae_handle_t *);

typedef MS_CAM_BOOL (*AE_isReachBoundary)(struct __cam_ae_handle_t *);

typedef MS_CAM_BOOL (*AE_isStable)(struct __cam_ae_handle_t *);

typedef MS_S32 (*AE_CheckLinearity)(struct __cam_ae_handle_t *, AE_APEX_EXPO, AE_APEX_EXPO, MS_U32, MS_U32);

typedef MS_CAM_BOOL (*AE_CheckTimeBuffer)(struct __cam_ae_handle_t *);

typedef MS_S32 (*AE_SetNthWin)(struct __cam_ae_handle_t *, MS_S32, AE_WIN);

typedef MS_S32 (*AE_SetEVComp)(struct __cam_ae_handle_t *, MS_S32, MS_U32);

typedef MS_S32 (*AE_GetEVComp)(struct __cam_ae_handle_t *, MS_S32 *, MS_U32 *);

typedef MS_S32 (*AE_SetExpMode)(struct __cam_ae_handle_t *, AE_EXP_MODE);

typedef MS_S32 (*AE_GetExpMode)(struct __cam_ae_handle_t *, AE_EXP_MODE *);

typedef MS_S32 (*AE_SetManualExpo)(struct __cam_ae_handle_t *, MS_U16, MS_U32, MS_U32, MS_U32);

typedef MS_S32 (*AE_GetManualExpo)(struct __cam_ae_handle_t *, MS_U16 *, MS_U32 *, MS_U32 *, MS_U32 *);

typedef MS_S32 (*AE_SetManualExpoShort)(struct __cam_ae_handle_t *, MS_U16, MS_U32, MS_U32, MS_U32);

typedef MS_S32 (*AE_GetManualExpoShort)(struct __cam_ae_handle_t *, MS_U16 *, MS_U32 *, MS_U32 *, MS_U32 *);

typedef MS_S32 (*AE_Pause)(struct __cam_ae_handle_t *);

typedef MS_S32 (*AE_Resume)(struct __cam_ae_handle_t *);

typedef MS_S32 (*AE_GetSMState)(struct __cam_ae_handle_t *);

typedef MS_S32 (*AE_SetTarget)(struct __cam_ae_handle_t *, INTP_LUT *);

typedef MS_S32 (*AE_GetTarget)(struct __cam_ae_handle_t *, INTP_LUT *);

typedef MS_S32 (*AE_SetConvergeThd)(struct __cam_ae_handle_t *, MS_U32, MS_U32);

typedef MS_S32 (*AE_GetConvergeThd)(struct __cam_ae_handle_t *, MS_U32 *, MS_U32 *);

typedef MS_S32 (*AE_SetConvergeSpeed)(struct __cam_ae_handle_t *, MS_U32 *, MS_U32 *);

typedef MS_S32 (*AE_GetConvergeSpeed)(struct __cam_ae_handle_t *, MS_U32 *, MS_U32 *);

typedef MS_S32 (*AE_SetMinMaxShutterUS)(struct __cam_ae_handle_t *, MS_U16, MS_U32);

typedef MS_S32 (*AE_GetMinMaxShutterUS)(struct __cam_ae_handle_t *, MS_U16 *, MS_U32 *);

typedef MS_S32 (*AE_SetMinMaxAperture)(struct __cam_ae_handle_t *, MS_U16, MS_U16);

typedef MS_S32 (*AE_GetMinMaxAperture)(struct __cam_ae_handle_t *, MS_U16 *, MS_U16 *);

typedef MS_S32 (*AE_SetMaxGains)(struct __cam_ae_handle_t *, MS_U32, MS_U32);

typedef MS_S32 (*AE_GetMaxGains)(struct __cam_ae_handle_t *, MS_U32 *, MS_U32 *);

typedef MS_S32 (*AE_SetMinGains)(struct __cam_ae_handle_t *, MS_U16, MS_U16);

typedef MS_S32 (*AE_GetMinGains)(struct __cam_ae_handle_t *, MS_U16 *, MS_U16 *);

typedef MS_S32 (*AE_SetPlainExpTbl)(struct __cam_ae_handle_t *, AE_EXPO_TBL *);

typedef MS_S32 (*AE_GetPlainExpTbl)(struct __cam_ae_handle_t *, AE_EXPO_TBL *);

typedef MS_S32 (*AE_SetAeHdrRatio)(struct __cam_ae_handle_t *, AE_HDR_TYPE *);

typedef MS_S32 (*AE_GetAeHdrRatio)(struct __cam_ae_handle_t *, AE_HDR_TYPE *);

typedef MS_S32 (*AE_SetAEWinWgtType)(struct __cam_ae_handle_t *, AE_WIN_WGT);

typedef MS_S32 (*AE_GetAEWinWgtType)(struct __cam_ae_handle_t *, AE_WIN_WGT *);

typedef MS_S32 (*AE_SetAEWinWgtTbl)(struct __cam_ae_handle_t *, MS_U8 *, MS_U8 *, MS_U8 *);

typedef MS_S32 (*AE_GetAEWinWgtTbl)(struct __cam_ae_handle_t *, MS_U8 *, MS_U8 *, MS_U8 *);

typedef MS_S32 (*AE_SetFlicker)(struct __cam_ae_handle_t *, AE_BANDING);

typedef MS_S32 (*AE_GetFlicker)(struct __cam_ae_handle_t *, AE_BANDING *);

typedef MS_S32 (*AE_SetFlickerMode)(struct __cam_ae_handle_t *, AE_FLICKER_MODE);

typedef MS_S32 (*AE_GetFlickerMode)(struct __cam_ae_handle_t *, AE_FLICKER_MODE *);

typedef MS_S32 (*AE_SetFlickerModeEX)(struct __cam_ae_handle_t *, AE_FLICKER_DETECT_TYPE_t *);

typedef MS_S32 (*AE_GetFlickerModeEX)(struct __cam_ae_handle_t *, AE_FLICKER_DETECT_TYPE_t *);

typedef MS_S32 (*AE_SetAEStrategy)(struct __cam_ae_handle_t *, AE_STRATEGY_PARAM *);

typedef MS_S32 (*AE_GetAEStrategy)(struct __cam_ae_handle_t *, AE_STRATEGY_PARAM *);

typedef MS_S32 (*AE_SetAEStrategyEX)(struct __cam_ae_handle_t *, AE_STRATEGYEX_MI_PARAM *);

typedef MS_S32 (*AE_GetAEStrategyEX)(struct __cam_ae_handle_t *, AE_STRATEGYEX_MI_PARAM *);

typedef MS_S32 (*AE_SetRGBIRAE)(struct __cam_ae_handle_t *, AE_RGBIR_AE *);

typedef MS_S32 (*AE_GetRGBIRAE)(struct __cam_ae_handle_t *, AE_RGBIR_AE *);

typedef MS_U32 (*AE_GetLumY)(struct __cam_ae_handle_t *);

typedef MS_U32 (*AE_GetAvgY)(struct __cam_ae_handle_t *);

typedef MS_U32 (*AE_GetHist)(struct __cam_ae_handle_t *, MS_U32 *);

typedef MS_U32 (*AE_GetCurLV)(struct __cam_ae_handle_t *);

typedef MS_S32 (*AE_GetCurBV)(struct __cam_ae_handle_t *);

typedef MS_S32 (*AE_GetCurExpo)(struct __cam_ae_handle_t *, MS_U16 *, MS_U32 *, MS_U32 *, MS_U32 *);

typedef MS_S32 (*AE_GetCurShortExpo)(struct __cam_ae_handle_t *, MS_U16 *, MS_U32 *, MS_U32 *, MS_U32 *);

typedef MS_S32 (*AE_SetStabilizerParam)(struct __cam_ae_handle_t *, AE_STABILIZER_PARAM *);

typedef MS_S32 (*AE_GetStabilizerParam)(struct __cam_ae_handle_t *, AE_STABILIZER_PARAM *);

typedef MS_S32 (*AE_SetLumaWgtParam)(struct __cam_ae_handle_t *, AE_LUMA_WGT_PARAM *);

typedef MS_S32 (*AE_GetLumaWgtParam)(struct __cam_ae_handle_t *, AE_LUMA_WGT_PARAM *);

typedef MS_S32 (*AE_SetDayNightDetectionParam)(struct __cam_ae_handle_t *, AE_DAYNIGHT_DETECTION_PARAM *);

typedef MS_S32 (*AE_GetDayNightDetectionParam)(struct __cam_ae_handle_t *, AE_DAYNIGHT_DETECTION_PARAM *);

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
    AE_SetLumaWgtParam pAE_SetLumaWgtParam;
    AE_GetLumaWgtParam pAE_GetLumaWgtParam;
    AE_SetDayNightDetectionParam pAE_SetDayNightDetectionParam;
    AE_GetDayNightDetectionParam pAE_GetDayNightDetectionParam;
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
    MS_U32 SyncFrameCnt;
    MS_CAM_BOOL bForceReCal;
    MS_CAM_BOOL bAECalDone;
    MS_U16 u2DbgLevel;
    INTP_LUT strTargetLut;
    MS_U32 u4Targetx10;
    MS_U32 u4SceneTargetx10;
    MS_U32 u4UpperTargetx10;
    MS_U32 u4LowerTargetx10;
    INTP_LUT strEvLut;
    MS_U32 u4EVTargetx10;
    MS_U32 u4EVCompGrad;
    MS_S32 i4EVComp;
    MS_S32 i4EVCompValue;
    MS_U16 u2ConvIntoStableThd;
    MS_U16 u2ConvOutStableThd;
    MS_U16 u2CnvgRatio;
    INTP_LUT strConvRatioLut;
    AE_BANDING eFlicker;
    AE_FLICKER_MODE eFlickerMode;
    MS_CAM_BOOL bAutoFlickerFrequencyDetection;
    AE_AUTO_FLICKER_SETTING strFlickerEx;
    AE_EXPO_TBL strPlainLongExpoTbl;
    AE_EXPO_TBL strPlainShortExpoTbl;
    AE_APEX_EXPOTBL strApexLongExpoTbl;
    AE_APEX_EXPOTBL strApexShortExpoTbl;
    AE_CAL_EXPO strCalLongExpo;
    AE_CAL_EXPO strCalShortExpo;
    AE_EXPOVAL strPlainLongExpo;
    AE_EXPOVAL strPlainShortExpo;
    AE_APEX_EXPO strApexPreExpo;
    AE_APEX_EXPO strApexCurExpo;
    AE_APEX_EXPO strNextLongExpo;
    AE_APEX_EXPO strNextShortExpo;
    AE_APEX_EXPO strManualLongExp;
    AE_APEX_EXPO strManualShortExp;
    MS_U8 bStable;
    MS_U8 bConverged;
    MS_U8 bReachBoundary;
    MS_U8 uCurYSyncIdx;
    MS_U8 uBVStableCnt;
    MS_U32 u4StableCnt;
    MS_S32 i4CurBV;
    MS_U32 u4CurLVx10;
    MS_U32 u4CurYx10[2][3];
    MS_U32 u4AvgYx10[2];
    MS_U32 u4PredYx10;
    INTP_LUT strAeHdrLut;
    MS_U8 uRGBHistMaxY;
    MS_U8 uIRHistMaxY;
    MS_U8 uWghts[3][1024];
    MS_S32 i4SmoothDeltaEV;
    MS_U32 u4DeltaEnergyRatio;
    MS_U32 u4InitShutter;
    MS_U32 u4InitGain;
    MS_U32 u4InitFNum;
    MS_U32 u4LinearityDeltaEV;
    INTP_LUT strTargetWeightingByLinearityLut;
    AE_TimeBuffer strAETimeBuffer;
    AE_STRATEGY_PARAM strStrategyParam;
    AE_STRATEGY_BTDT strStrategyBTDT;
    AE_STRATEGYEX strStrategyEx;
    MS_U16 u2GMBlendRatioBuffer[4];
    AE_SCENE_DR strSceneDR;
    AE_TONEBALANCE_TARGET strToneBalance;
    MS_S32 error_cnt;
    AE_STAT strAEStat;
    AE_HIST_SPEC strHistSpec;
    AE_HIST_TYPE eHistType;
    ISP_AE_STATIS *pAEStatis;
    MS_CAM_BOOL bOneShot;
    AE_FPS_CTRL eFPSCtrl;
    AE_SHUTTER_COMP_GAIN eShutterCompGain;
    MS_U32 u4CurFPS;
    MS_U32 u4DebandFPS;
    MS_U32 u4LongShutterLVx10Thd;
    MS_CAM_BOOL bUseDgain2CompBanding;
    MS_U32 u4BandingGain;
    AE_SCENE_MODE eSceneMode;
    AE_SCENE eScene;
    MS_U32 u4NightSceneExtNum;
    AE_CALIDATA strCaliData;
    AE_RGBIR_SETTING strRgbirParam;
    AE_STABILIZER strStabilizer;
    AE_DAYNIGHT_DETECTION strDNDetection;
    AE_LUMA_WGT_PARAM strLumaWgt;
    AE_FLICKER_DETECT_STATE strFlickerDetect;
    AE_USER_SETTING strUserParam;
    ISP_DBGBUF_HANDLE isp_dbg_buf_handle;
    AeInitParam_t *AeInitParameter;
    AeInput_t *AeInputParameter;
    AeOutput_t *AeOutputParameter;
};

typedef struct __cam_ae_handle_t cam_ae_handle_t;

#endif
