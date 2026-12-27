#ifndef _DRV_CAM_AE_H_
#define _DRV_CAM_AE_H_

typedef struct DRV_CAM_AE_ExpoTableMdoeType_s AE_EXPO_TABLE_MDOE_TYPE_t;
typedef struct DRV_CAM_AE_FlickerDetectType_s AE_FLICKER_DETECT_TYPE_t;
typedef struct DRV_CAM_AE_HdrDynamicRatioType_s AE_HDR_DYNAMIC_RATIO_TYPE_t;
typedef struct DRV_CAM_AE_LumaWgtType_s AE_LUMA_WGT_TYPE_t;
typedef struct DRV_CAM_AE_LumaWgtWinType_s AE_LUMA_WGT_WIN_TYPE_t;
typedef struct DRV_CAM_AE_QueryHdrDynamicRatioInfoType_s AE_QUERY_HDR_DYNAMIC_RATIO_INFO_TYPE_t;
typedef struct DRV_CAM_AE_VersionInfoType_s AE_VERSION_INFO_TYPE_t;
typedef struct DRV_CAM_AE_Handle_s cam_ae_handle_t;

#include "iq_utility.h"
#include "isp_3a_if.h"
#include "ispalgo_types.h"
#include "mi_isp_ae_datatype.h"
#include "mi_isp_hw_dep_datatype.h"
#include "sgs_isp_general.h"

typedef enum
{
    E_AE_MODE_A = 0,
    E_AE_MODE_AV = 1,
    E_AE_MODE_SV = 2,
    E_AE_MODE_TV = 3,
    E_AE_MODE_M = 4,
} AE_EXP_MODE;

typedef enum
{
    E_AE_OP_NORMAL = 0,
    E_AE_OP_CALI = 1,
    E_AE_OP_TUNING = 2,
    E_AE_OP_ENG = 3,
} AE_OP_MODE;

typedef enum
{
    E_BANDING_50HZ = 0,
    E_BANDING_60HZ = 1,
} AE_BANDING;

typedef enum
{
    E_AE_FLICKER_AUTO = 0,
    E_AE_FLICKER_DISABLE = 1,
    E_AE_FLICKER_MANUAL = 2,
} AE_FLICKER_MODE;

typedef enum
{
    E_AE_FLICKER_DETECT_60HZ = 0,
    E_AE_FLICKER_DETECT_50HZ = 1,
} AE_FLICKER_DETECT_MODE;

typedef enum
{
    E_SCENE_MODE_OFF = 0,
    E_SCENE_MODE_AUTO = 1,
    E_SCENE_MODE_MANUAL = 2,
} AE_SCENE_MODE;

typedef enum
{
    E_AE_SCENE_NONE = 0,
    E_AE_SCENE_AUTO = 1,
    E_AE_SCENE_BACKLIGHT = 2,
    E_AE_SCENE_BEACH = 3,
    E_AE_SCENE_FIREWORKS = 4,
    E_AE_SCENE_LANDSCAPE = 5,
    E_AE_SCENE_MACRO = 6,
    E_AE_SCENE_NIGHT = 7,
    E_AE_SCENE_PARTY = 8,
    E_AE_SCENE_PORTRAIT = 9,
    E_AE_SCENE_SPORTS = 10,
    E_AE_SCENE_SUNSET = 11,
    E_AE_SCENE_AQUARIUM = 12,
    E_AE_SCENE_FOLIAGE = 13,
    E_AE_SCENE_LARGE_APERTURE = 14,
    E_AE_SCENE_SMALL_APERTURE = 15,
    E_AE_SCENE_SPOTLIGHT = 16,
} AE_SCENE;

typedef enum
{
    E_AE_SM_START = 0,
    E_AE_SM_CAL = 1,
    E_AE_SM_RESUME = 2,
    E_AE_SM_PAUSE = 3,
    E_AE_SM_STOP = 4,
    E_AE_SM_EXIT = 5,
} AE_SM;

typedef enum
{
    E_AE_HDR_TYPE_DISABLE = 0,
    E_AE_HDR_TYPE_2FRAME = 1,
    E_AE_HDR_TYPE_3FRAME = 2,
} AE_HDR_TYPE_e;

typedef enum
{
    E_AE_HDR_SHARE_TYPE_DISABLE = 0,
    E_AE_HDR_SHARE_TYPE_SHARE_GAIN_SEPARATE_SHUTTER = 1,
    E_AE_HDR_SHARE_TYPE_SEPARATE_GAIN_SHARE_SHUTTER = 2,
    E_AE_HDR_SHARE_TYPE_SEPARATE_GAIN_SHUTTER = 3,
    E_AE_HDR_SHARE_TYPE_3GAIN_2SHUTTER = 4,
    E_AE_HDR_SHARE_TYPE_3GAIN_3SHUTTER = 5,
    E_AE_HDR_SHARE_TYPE_MAX = 6,
} AE_HDR_SHARE_TYPE_e;

typedef enum
{
    E_AE_HDR_CFG_TYPE_OFF = 0,
    E_AE_HDR_CFG_TYPE_VC = 1,
    E_AE_HDR_CFG_TYPE_DOL = 2,
    E_AE_HDR_CFG_TYPE_COMP = 4,
    E_AE_HDR_CFG_TYPE_LI = 8,
    E_AE_HDR_CFG_TYPE_COMPVS = 16,
    E_AE_HDR_CFG_TYPE_DCG = 32,
    E_AE_HDR_CFG_TYPE_MAX = 33,
} AE_HDR_CFG_TYPE_e;

typedef struct
{
    float x;
    float y;
} POINT2F;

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
    MS_FLOAT f4TVxBASE;
    MS_FLOAT f4SSVxBASE;
    MS_FLOAT f4DSVxBASE;
    MS_FLOAT f4AVxBASE;
    MS_FLOAT f4BVxBASE;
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
    E_AE_TONE_BRIGHT = 0,
    E_AE_TONE_DARK = 1,
} AE_TONE;

typedef enum
{
    E_AE_HIST_OP_ACC_PCENT = 0,
    E_AE_HIST_OP_ACC_THD = 1,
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
    MS_U16 u2FNumx10;
    MS_U32 u4USec;
    MS_U32 u4TotalGain;
    MS_U32 u4SensorGain;
} AE_EXPO_POINT;

typedef struct
{
    MS_U16 u2NumPoints;
    MS_U32 u4MinISPGain;
    MS_U32 u4MinSensorGain;
    MS_U32 u4MinUSec;
    MS_U32 u4MaxISPGain;
    MS_U32 u4MaxSensorGain;
    MS_U32 u4MaxUSec;
    AE_EXPO_POINT ExpoTbl[16];
    MS_U64 TotalE[16];
} AE_EXPO_TBL;

typedef enum
{
    E_AE_HIST_RGB = 0,
    E_AE_HIST_Y = 1,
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
    MS_U8 StepX[129];
    MS_U8 StepY[91];
    MS_U32 u4WghtYx10;
    MS_U32 u4AvgYx10;
    MS_U32 *pBlockCnt;
    MS_U32 *pLumYSum;
    MS_U32 *pLumYx10;
    MS_U32 *pSortedLumYx10;
} AE_WIN_CFG;

typedef enum
{
    E_AE_AVERAGE = 0,
    E_AE_CENTER_WGHT = 1,
    E_AE_SPOT = 2,
    E_AE_WGT_END = 3,
} AE_WIN_WGT;

typedef struct
{
    MS_U32 u4MaxLineNum;
    AE_WIN_WGT eWinWght;
    AE_WIN_CFG strWins[2];
    MS_U16 u2Hist[3][128];
    MS_U16 u2HistShort[3][128];
    MS_U32 u4HistTotalPixel[3];
    MS_U32 u4HistShortTotalPixel[3];
    MS_U32 u4HistAvgY[3];
    MS_U32 u4HistShortAvgY[3];
    MS_U32 u4FlickerDetectACC[2][90];
    MS_S32 u4FlickerDetectAmp[45];
    MS_U32 u4FlickerExACCCur[32][90];
    MS_U32 u4FlickerExACCRef[32][90];
} AE_STAT;

typedef struct
{
} AE_STRATEGY_PARAM;

typedef enum
{
    E_FD_SM_NO_FACE = 0,
    E_FD_SM_REAL_FACE_CHECK = 1,
    E_FD_SM_REAL_FACE = 2,
    E_FD_SM_FAKE_FACE = 3,
} FD_AE_SM;

typedef struct
{
    MS_U8 uY;
    MS_U16 fWeight;
} AE_FACE_BLOCK_WEIGHT;

typedef struct
{
    MS_U16 u2FaceAvgY;
    MS_U32 u4FrameCount;
    MS_BOOL bFaceConverge;
    MS_BOOL bTargetResume;
    MS_BOOL bInit;
    MS_BOOL bEnvLock;
    MS_U32 uFaceAvgYx10;
    MS_U8 uFakeFaceCnt;
    MS_U8 uRealFaceCnt;
    MS_U8 uCountDown;
    MS_U8 uSmoothCounter;
    MS_U32 u4SceneTargetx10;
    MS_U32 u4CurrYx10;
    MS_U16 fFaceRatio;
    AE_FACE_BLOCK_WEIGHT strYWeight[11520];
    FD_AE_SM eState;
    MI_ISP_AE_FDCorParam_t strLastface;
} AE_FACE_DETECT_VAR;

typedef enum
{
    E_AE_STGY_PRIORITY_BRIGHTTONE = 0,
    E_AE_STGY_PRIORITY_DARKTONE = 1,
    E_AE_STGY_PRIORITY_HDRAUTO = 2,
} AE_STRATEGYEX_PRIORITY;

typedef enum
{
    E_AE_STGY_MODE_COUNT = 0,
    E_AE_STGY_MODE_TARGET = 1,
} AE_STRATEGYEX_MODE;

typedef struct
{
    INTP_LUT strBTPcentByLUT;
    INTP_LUT strDTPcentByLUT;
    MS_U32 u4BTPcentx10;
    MS_U32 u4BTYx10;
    MS_U32 u4BTSortBlockYWeighting;
    MS_U32 u4BTBlockYx10;
    MS_U32 u4DTPcentx10;
    MS_U32 u4DTYx10;
    MS_U32 u4DTSortBlockYWeighting;
    MS_U32 u4DTBlockYx10;
    MS_U32 u4DR;
} AE_STRATEGYEX_SCENE_DR;

typedef struct
{
    MS_CAM_BOOL bEnable;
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
    MS_S16 u2WeightRatio1;
    MS_S16 u2WeightRatio2;
} AE_STRATEGYEX_ADV_MI_PARAM;

typedef struct
{
    MS_CAM_BOOL bEnable;
    AE_STRATEGYEX_MODE eMode;
    AE_STRATEGYEX_PRIORITY ePriority;
    AE_STRATEGYEX_SCENE_DR strSceneDR;
    INTP_LUT strBTThdY;
    INTP_LUT strBTPercentx10;
    INTP_LUT strBTTargetx10;
    INTP_LUT strLowerBound;
    INTP_LUT strDTThdY;
    INTP_LUT strDTPercentx10;
    INTP_LUT strDTTargetx10;
    INTP_LUT strUpperBound;
    MS_S16 u2WeightRatio1;
    MS_S16 u2WeightRatio2;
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
    E_AE_GEN_AV = 0,
    E_AE_GEN_TV = 1,
    E_AE_GEN_SV = 2,
    E_AE_GEN_BV = 3,
    E_AE_GEN_ALL = 4,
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
    MS_U32 u4MinISPGain;
    MS_U32 u4MinSensorGain;
    MS_U32 u4MinShutter;
    MS_U32 u4MaxISPGain;
    MS_U32 u4MaxSensorGain;
    MS_U32 u4MaxShutter;
    MS_U32 u4HWSensorMinUS;
    MS_U32 u4HWSensorMinGain;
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
} AE_RGBIR_AE;

typedef struct
{
} AE_STABILIZER_PARAM;

typedef struct
{
} AE_STABILIZEREX_PARAM;

struct DRV_CAM_AE_FlickerDetectType_s
{
    MS_CAM_BOOL bEnable;
    OP_TYPE enOpType;
    MS_U8 uAmpSensitivity;
    MS_U8 uScoreThd;
    MS_U8 uRefreshCycles;
    MS_U8 uValidTimesThd;
    AE_FLICKER_DETECT_MODE eFlickerType;
};

typedef struct DRV_CAM_AE_FlickerDetectType_s AE_FLICKER_DETECT_TYPE_t;

typedef struct
{
    MS_CAM_BOOL bEnable;
    INTP_LUT strConvRatio;
} AE_CONVSPEEDEX_PARAM;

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
    MS_CAM_BOOL bEnable;
    MS_U16 u2Ratio;
} AE_POWERLINE_FLICKER_PARAM;

typedef struct
{
    MS_S16 s2Direction;
    MS_U16 u2IsEffective;
    MS_U32 u4PreShutter;
} AE_POWERLINE_FLICKER_INFO;

typedef struct
{
    AE_POWERLINE_FLICKER_PARAM strParam;
    AE_POWERLINE_FLICKER_INFO strInfo;
} AE_POWERLINE_FLICKER;

struct DRV_CAM_AE_HdrDynamicRatioType_s
{
    OP_TYPE enOpType;
    INTP_LUT ExpoRatio;
    INTP_LUT ExpoRatioOffset;
    MS_U16 u2ExpoRatioSensitivity;
    MS_U16 u2ExpoRatioTolerance;
    INTP_LUT ExpoRatioMin;
    INTP_LUT ExpoRatioMax;
    OP_TYPE enOpTypeShortExpTab;
    MS_U32 u4ShortShutterMax;
};

typedef struct DRV_CAM_AE_HdrDynamicRatioType_s AE_HDR_DYNAMIC_RATIO_TYPE_t;

typedef struct
{
    OP_TYPE enOpType;
    INTP_LUT ExpoRatio;
    INTP_LUT ExpoRatioOffset;
    MS_U16 u2ExpoRatioSensitivity;
    MS_U16 u2ExpoRatioTolerance;
    MS_U16 u2ExpoRatio_NodeNum;
    MS_U32 u4ExpoRatio_Min[16];
    MS_U32 u4ExpoRatio_Max[16];
    MS_S32 u4ExpoRatio_NodeBV[16];
    OP_TYPE enOpTypeShortExpTab;
    MS_U32 u4ShortShutterMax;
} AE_HDR_DYNAMIC_RATIO_MI_PARAM;

struct DRV_CAM_AE_ExpoTableMdoeType_s
{
    OP_TYPE enOpType;
};

typedef struct DRV_CAM_AE_ExpoTableMdoeType_s AE_EXPO_TABLE_MDOE_TYPE_t;

struct DRV_CAM_AE_QueryHdrDynamicRatioInfoType_s
{
    MS_U32 u4ExpoRatio[2];
    MS_CAM_BOOL IsHDRRatioChange[2];
};

typedef struct DRV_CAM_AE_QueryHdrDynamicRatioInfoType_s AE_QUERY_HDR_DYNAMIC_RATIO_INFO_TYPE_t;

struct DRV_CAM_AE_LumaWgtType_s
{
    MS_CAM_BOOL bEnable;
    INTP_LUT WeightLuma;
    INTP_LUT WeightSatCnt;
    MS_U16 u2SatCntThd;
};

typedef struct DRV_CAM_AE_LumaWgtType_s AE_LUMA_WGT_TYPE_t;

struct DRV_CAM_AE_LumaWgtWinType_s
{
    MS_CAM_BOOL bEnable;
    MS_U8 uWghtsByWin[1024];
};

typedef struct DRV_CAM_AE_LumaWgtWinType_s AE_LUMA_WGT_WIN_TYPE_t;

struct DRV_CAM_AE_VersionInfoType_s
{
    MS_U32 u4ReleaseDate;
    MS_U32 u4ReportID;
    MS_U8 uMajor;
    MS_U8 uMinor;
    MS_U8 uTestVer;
    MS_U8 uReserve;
};

typedef struct DRV_CAM_AE_VersionInfoType_s AE_VERSION_INFO_TYPE_t;

typedef struct
{
    MI_U16 u2FDNum;
    MI_U32 u4FDInitTarget;
    MI_ISP_AE_FDCorParam_t stFDCor[4];
} AE_FACE_DETECT_INFO;

typedef struct
{
    MS_CAM_BOOL bEnable;
    MS_U8 uFacetargetY;
    MS_U8 uTolerance;
    MS_U8 uSpeed;
    MS_U8 uFaceChangePcnt;
    MS_U8 uEnvChangePcnt;
    MS_U16 u2Upper;
    MS_U16 u2Lower;
} AE_FACE_DETECT_PARAM;

typedef struct
{
    MS_U16 u2DetectEnvChangeRatio;
    MS_U16 u2DetectOverExposureDiff;
    MS_U16 u2DetectBlackDiff;
    MS_U16 u2ConvSpeedX[4];
    MS_U16 u2ConvSpeedY[4];
    MS_U16 u2UnStableArea[4];
    MS_U8 uStableXTh_UnStableArea;
    MS_U8 uStableYTh_UnStableArea;
    MS_U8 uStableXTh;
    MS_U8 uStableYTh;
    MS_U8 uStableAreaTh;
    MS_U8 uStableCnt;
    MS_U8 uFaceToNoFaceSpeed;
    MS_U8 uCompensationArea;
    MS_U8 uCompensationRatio;
    MS_U8 uExcludeFaceRatio;
} AE_FACE_DETECT_PARAM_EX;

typedef struct
{
    MS_U32 u4FNx10;
    MS_U32 u4SG;
    MS_U32 u4AG;
    MS_U32 u4ST;
} AE_EXPO_VALUE;

typedef enum
{
    E_FDAE_EX_OP_MODE_NORMAL = 0,
    E_FDAE_EX_OP_MODE_ADV = 1,
    E_FDAE_EX_OP_MODE_MAX = 2,
} FDAE_EX_OP_MODE;

typedef enum
{
    E_FDEX_SWITCH_MODE_DISABLE = 0,
    E_FDEX_SWITCH_MODE_KEEP = 1,
    E_FDEX_SWITCH_MODE_SMOOTH = 2,
    E_FDEX_SWITCH_MODE_MAX = 3,
} FDEX_SWITCH_MODE;

typedef struct
{
    MS_U16 u16MinX;
    MS_U16 u16MinY;
    MS_U16 u16MaxX;
    MS_U16 u16MaxY;
    MS_U8 u8Brightness;
    MS_U32 u32Area;
} AE_FD_COR_PARAM_t;

typedef struct
{
    MS_U8 bIsFaceEffective;
    MS_U8 bIsReachFDMinMaxBoundary;
    MS_U8 uIsAFStable;
    MS_U16 u2FDNum;
    AE_FD_COR_PARAM_t stFDCor[4];
} AE_FD_EX_INFO_TYPE_t;

typedef struct
{
    MS_CAM_BOOL bEnable;
    MS_CAM_BOOL bEnDbgMsg;
    MS_CAM_BOOL bIgnoreAFStable;
    MS_U8 uFDCalCycleNum;
    MS_U16 u2FDStableCountThr;
    MS_U16 u2FDUnstableCountThr;
    MS_U16 u2FDFastReTriggerCountThr;
    MS_U16 u2FDLumaNodeNum;
    MS_S32 u4FDLumaTarget[16];
    MS_S32 u4FDLumaTolerance[16];
    MS_S32 u4FDSceneTargetMin[16];
    MS_S32 u4FDSceneTargetMax[16];
    MS_S32 u4FDLumaNodeBV[16];
    MS_U16 u2FDConvRatioNum;
    MS_S32 u4FDConvRatioX[16];
    MS_S32 u4FDConvRatioY[16];
} AE_FD_EX_MI_PARAM;

typedef struct
{
    MS_S32 u4FDLumaToleranceOut[16];
} AE_FD_EX_II_MI_PARAM;

typedef struct
{
    FDEX_SWITCH_MODE enSwitchMode;
    AE_EXPO_VALUE strLongParam;
    AE_EXPO_VALUE strShortParam;
    AE_EXPO_VALUE strVeryShortParam;
} AE_FD_EX_ADV_MI_PARAM;

typedef struct
{
    MS_CAM_BOOL bEnable;
    MS_CAM_BOOL bEnDbgMsg;
    MS_CAM_BOOL bIgnoreAFStable;
    MS_U8 uFDCalCycleNum;
    FDAE_EX_OP_MODE eOpMode;
    MS_U16 u2FDStableCountThr;
    MS_U16 u2FDUnstableCountThr;
    MS_U16 u2FDFastReTriggerCountThr;
    INTP_LUT strFDLumaTarget;
    INTP_LUT strFDLumaTolerance;
    INTP_LUT strFDSceneTargetMin;
    INTP_LUT strFDSceneTargetMax;
    INTP_LUT strFDConvRatio;
} AE_FD_EX_PARAM;

typedef struct
{
    INTP_LUT strFDLumaToleranceOut;
} AE_FD_EX_II_PARAM;

typedef struct
{
    FDEX_SWITCH_MODE enSwitchMode;
    AE_EXPO_VALUE strLongParam;
    AE_EXPO_VALUE strShortParam;
    AE_EXPO_VALUE strVeryShortParam;
} AE_FD_EX_ADV_PARAM;

typedef struct
{
    MS_U32 u4FDSceneTarget;
    MS_S32 u4FDLumaDiffVal[4];
    MS_S32 u4FDLumaDiffMin;
    MS_S32 u4FDOfstDiffVal[4];
    MS_S32 u4FDOfstDiffMin;
    MS_U8 uFDLumaTarget;
    MS_U8 uFDLumaTolerance;
    MS_U8 uFDLumaToleranceOut;
    MS_U8 uFDLumaTargetLower;
    MS_U8 uFDLumaTargetUpper;
    MS_U8 uLumaIdx;
    MS_U8 uPreLumaIdx;
    MS_U8 uOfstIdx;
    MS_U8 uPreOfstIdx;
    MS_U16 u2StableFDNum;
    MS_U16 u2FaceLuma;
    MS_U16 u2FDStableCount;
    MS_U16 u2FDUnstableCount;
    MS_U16 u2FDNumChangeCount;
    MS_U16 u2FDFastTriggerCount;
    MS_U16 u2FDFastReTriggerCount;
    MS_U16 u2AEStableCount;
    MS_U16 u2FDMinTarget;
    MS_U16 u2FDMaxTarget;
    MS_U16 u2FDMinMaxBoundaryCount;
    MS_U16 u2FDMinMaxBoundaryCountThr;
    MS_U16 u2FDStableDiffLumaThr;
    MS_U16 u2FDStableDiffOfstThr;
    MS_U16 u2AEStableCountThr;
    MS_U16 u2FDAESwitchSmoothCount;
    MS_U16 u2FDAESwitchSmoothCountThr;
    MS_BOOL bIsFaceEffective;
    MS_BOOL bIsReachFDMinMaxBoundary;
    MS_BOOL bIsLockCurYFlag;
    MS_BOOL bIsAEStableFlag;
    MS_BOOL bIsFDAEStableFlag;
    MS_BOOL bIsFDAETriggerFlag;
    MS_BOOL bIsFastTriggerFlag;
    MS_BOOL bIsFaceNumChangeFlag;
    MS_BOOL bIsFirstStableFDFlag;
    MS_BOOL bIsFirstFastTriggerFlag;
    MS_BOOL bIsFastReTriggerEffective;
    MS_BOOL bIsForceTriggerEffective;
    AE_FD_COR_PARAM_t strStableFDInfo;
} AE_FD_EX_VARIABLE;

typedef struct
{
    AE_FD_EX_PARAM strParam;
    AE_FD_EX_II_PARAM strIIParam;
    AE_FD_EX_ADV_PARAM strAdvParam;
    AE_FD_EX_VARIABLE strVar;
} AE_FD_EX_TYPE_t;

typedef struct
{
    MS_CAM_BOOL bEnable;
} AE_DCG_ENHANCE_MODE;

typedef struct
{
    MS_CAM_BOOL bIsChanged;
    MS_CAM_BOOL bExpModeIsChanged;
    MS_CAM_BOOL bExpManualIsChanged;
    MS_CAM_BOOL bFDExInfoIsChanged;
    MS_U32 u4EVCompGrad;
    MS_S32 i4EVComp;
    MS_U16 u2ConvOutStableThd;
    MS_U16 u2ConvIntoStableThd;
    INTP_LUT strConvRatio;
    AE_CONVSPEEDEX_PARAM strConvSpeedExParam;
    AE_STRATEGYEX_PARAM strStrategyExParam;
    AE_DAYNIGHT_DETECTION_PARAM strDNDetectionParam;
    AE_LUMA_WGT_TYPE_t strLumaWgtParam;
    AE_LUMA_WGT_WIN_TYPE_t strLumaWgtWinParam;
    AE_HDR_DYNAMIC_RATIO_TYPE_t strHDRMLDynamicRatioParam;
    AE_HDR_DYNAMIC_RATIO_TYPE_t strHDRSMDynamicRatioParam;
    AE_FLICKER_DETECT_TYPE_t strFlickerEx;
    AE_EXPO_TBL strPlainLongExpoTbl;
    AE_EXPO_TBL strPlainShortExpoTbl;
    AE_EXPO_TBL strPlainVeryShortExpoTbl;
    AE_MANUAL_PLAIN_EXP strPlainLongExpo;
    AE_MANUAL_PLAIN_EXP strPlainShortExpo;
    AE_MANUAL_PLAIN_EXP strPlainVeryShortExpo;
    AE_APEX_EXPO strApexLongExpo;
    AE_APEX_EXPO strApexShortExpo;
    AE_APEX_EXPO strApexVeryShortExpo;
    AE_WIN_WGT eWinWght;
    MS_U8 uWghts[3][1024];
    AE_EXP_MODE eExpMode;
    INTP_LUT strAeHdr;
    AE_FACE_DETECT_PARAM strFDAEParam;
    AE_FACE_DETECT_PARAM_EX strFDAEParam_EX;
    AE_FD_EX_PARAM strFDExParam;
    AE_FD_EX_II_PARAM strFDExIIParam;
    AE_FD_EX_ADV_PARAM strFDExAdvParam;
    AE_FD_EX_INFO_TYPE_t strFDExInfo;
    AE_POWERLINE_FLICKER_PARAM strPLParam;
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
} AE_TIME_BUFFER;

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
    MS_U32 u4CycleDiffMax[32];
    MS_U32 u4CycleDiffMin[32];
    MS_U16 u2DetectedCnt;
    MS_U8 uPreFps;
} AE_AUTO_FLICKER_SETTING;

typedef enum
{
    E_FPS_FIX = 0,
    E_FPS_FLOAT_W_STEP = 1,
    E_FPS_FLOAT_WO_STEP = 2,
} AE_FPS_CTRL;

typedef enum
{
    E_COMP_BY_ISP_GAIN = 0,
    E_COMP_BY_SENSOR_GAIN = 1,
} AE_SHUTTER_COMP_GAIN;

typedef MS_S32 (*AE_CAL_LUM_Y)(struct DRV_CAM_AE_Handle_s *);

typedef MS_S32 (*AE_GET_BV)(struct DRV_CAM_AE_Handle_s *);

typedef MS_U32 (*AE_GET_LV)(struct DRV_CAM_AE_Handle_s *);

typedef MS_S32 (*AE_PROCESS_AE)(struct DRV_CAM_AE_Handle_s *);

typedef MS_U32 (*AE_STRATEGY_EX_GET_SCENE_TARGET)(struct DRV_CAM_AE_Handle_s *);

typedef MS_U32 (*AE_STRATEGY_EX_GET_SCENE_DR)(struct DRV_CAM_AE_Handle_s *);

typedef MS_U32 (*AE_STRATEGY_EX_GET_TONE_Y)(struct DRV_CAM_AE_Handle_s *);

typedef MS_U32 (*AE_STRATEGY_EX_GET_CNT_PCNTX10)(struct DRV_CAM_AE_Handle_s *);

typedef MS_U32 (*AE_STRATEGY_EX_GET_GM_BLEND_RATIO)(struct DRV_CAM_AE_Handle_s *);

typedef MS_U32 (*AE_GET_SCENE_TARGET)(struct DRV_CAM_AE_Handle_s *);

typedef MS_S32 (*AE_GET_SCENE_DYNAMIC_RANGE)(struct DRV_CAM_AE_Handle_s *);

typedef MS_U32 (*AE_GET_TONE_BALANCE_TARGET)(struct DRV_CAM_AE_Handle_s *);

typedef MS_U32 (*AE_GET_STRATEGY_BTDT)(struct DRV_CAM_AE_Handle_s *);

typedef MS_S32 (*AE_CAL_HISTOGRAM)(struct DRV_CAM_AE_Handle_s *, AE_HIST_SPEC *);

typedef MS_U32 (*AE_CAL_SORT_Y_BY_PCENT)(struct DRV_CAM_AE_Handle_s *, MS_U8, MS_CAM_BOOL, MS_U32);

typedef MS_S32 (*AE_CAL_PV_EXPO)(struct DRV_CAM_AE_Handle_s *);

typedef MS_S32 (*AE_CAL_PV_EXPO_SHORT)(struct DRV_CAM_AE_Handle_s *);

typedef MS_S32 (*AE_CAL_PV_EXPO_VERY_SHORT)(struct DRV_CAM_AE_Handle_s *);

typedef MS_S32 (*AE_CAL_SMOOTH_EXPO)(struct DRV_CAM_AE_Handle_s *);

typedef MS_S32 (*AE_CAL_INTP_APEX)(struct DRV_CAM_AE_Handle_s *, MS_FLOAT);

typedef MS_S32 (*AE_CAL_INTP_APEX_SHORT)(struct DRV_CAM_AE_Handle_s *, MS_FLOAT, MS_U64);

typedef MS_S32 (*AE_CAL_INTP_APEX_VERY_SHORT)(struct DRV_CAM_AE_Handle_s *, MS_FLOAT, MS_U64);

typedef MS_S32 (*AE_CAL_APEX_TBL_IDX)(struct DRV_CAM_AE_Handle_s *, AE_CAL_EXPO *);

typedef MS_S32 (*AE_CAL_APEX_TBL_IDX_SHORT)(struct DRV_CAM_AE_Handle_s *, AE_CAL_EXPO *);

typedef MS_S32 (*AE_CAL_APEX_TBL_IDX_VERY_SHORT)(struct DRV_CAM_AE_Handle_s *, AE_CAL_EXPO *);

typedef MS_S32 (*AE_CAL_APEX_AUTO2)(struct DRV_CAM_AE_Handle_s *, MS_U8, MS_U8, AE_APEX_EXPO *, AE_EXPOVAL *);

typedef MS_S32 (*AE_CAL_APEX_A_V2)(struct DRV_CAM_AE_Handle_s *, MS_U8, MS_U8, AE_APEX_EXPO *);

typedef MS_S32 (*AE_CAL_APEX_S_V2)(struct DRV_CAM_AE_Handle_s *, MS_U8, MS_U8, AE_APEX_EXPO *);

typedef MS_S32 (*AE_CAL_APEX_TV)(struct DRV_CAM_AE_Handle_s *, MS_U8, MS_U8, AE_APEX_EXPO *);

typedef MS_S32 (*AE_DO_DE_BANDING)(struct DRV_CAM_AE_Handle_s *, AE_APEX_EXPO *, AE_EXPOVAL *);

typedef MS_CAM_BOOL (*AE_FURTHER_LIMIT_ON_APERTURE)(struct DRV_CAM_AE_Handle_s *);

typedef MS_S32 (*AE_FIND_CLOSEST_AV)(struct DRV_CAM_AE_Handle_s *, MS_S32, MS_U8, MS_U8);

typedef MS_S32 (*AE_LIMIT_MIN_MAX)(struct DRV_CAM_AE_Handle_s *, AE_APEX_EXPO *, AE_EXPOVAL *);

typedef MS_S32 (*AE_SET_EXPOSURE)(struct DRV_CAM_AE_Handle_s *, AE_APEX_EXPO *, AE_EXPOVAL *);

typedef MS_U8 (*AE_GET_EXP_TBL_MAX_IDX)(struct DRV_CAM_AE_Handle_s *);

typedef MS_U8 (*AE_GET_EXP_TBL_MAX_IDX_SHORT)(struct DRV_CAM_AE_Handle_s *);

typedef MS_U8 (*AE_GET_EXP_TBL_MAX_IDX_VERY_SHORT)(struct DRV_CAM_AE_Handle_s *);

typedef MS_CAM_BOOL (*AE_IS_CONVERGED)(struct DRV_CAM_AE_Handle_s *);

typedef MS_CAM_BOOL (*AE_IS_REACH_BOUNDARY)(struct DRV_CAM_AE_Handle_s *);

typedef MS_CAM_BOOL (*AE_IS_STABLE)(struct DRV_CAM_AE_Handle_s *);

typedef MS_S32 (*AE_CHECK_LINEARITY)(struct DRV_CAM_AE_Handle_s *, AE_APEX_EXPO, AE_APEX_EXPO, MS_U32, MS_U32);

typedef MS_CAM_BOOL (*AE_CHECK_TIME_BUFFER)(struct DRV_CAM_AE_Handle_s *);

typedef MS_S32 (*AE_SET_NTH_WIN)(struct DRV_CAM_AE_Handle_s *, MS_S32, AE_WIN);

typedef MS_S32 (*AE_FDAE)(struct DRV_CAM_AE_Handle_s *);

typedef MS_S32 (*AE_FDAE_EX)(struct DRV_CAM_AE_Handle_s *);

typedef MS_S32 (*AE_SET_EV_COMP)(struct DRV_CAM_AE_Handle_s *, MS_S32, MS_U32);

typedef MS_S32 (*AE_GET_EV_COMP)(struct DRV_CAM_AE_Handle_s *, MS_S32 *, MS_U32 *);

typedef MS_S32 (*AE_SET_EXP_MODE)(struct DRV_CAM_AE_Handle_s *, AE_EXP_MODE);

typedef MS_S32 (*AE_GET_EXP_MODE)(struct DRV_CAM_AE_Handle_s *, AE_EXP_MODE *);

typedef MS_S32 (*AE_SET_MANUAL_EXPO)(struct DRV_CAM_AE_Handle_s *, MS_U16, MS_U32, MS_U32, MS_U32);

typedef MS_S32 (*AE_GET_MANUAL_EXPO)(struct DRV_CAM_AE_Handle_s *, MS_U16 *, MS_U32 *, MS_U32 *, MS_U32 *);

typedef MS_S32 (*AE_SET_MANUAL_EXPO_SHORT)(struct DRV_CAM_AE_Handle_s *, MS_U16, MS_U32, MS_U32, MS_U32);

typedef MS_S32 (*AE_GET_MANUAL_EXPO_SHORT)(struct DRV_CAM_AE_Handle_s *, MS_U16 *, MS_U32 *, MS_U32 *, MS_U32 *);

typedef MS_S32 (*AE_SET_MANUAL_EXPO_VERY_SHORT)(struct DRV_CAM_AE_Handle_s *, MS_U16, MS_U32, MS_U32, MS_U32);

typedef MS_S32 (*AE_GET_MANUAL_EXPO_VERY_SHORT)(struct DRV_CAM_AE_Handle_s *, MS_U16 *, MS_U32 *, MS_U32 *, MS_U32 *);

typedef MS_S32 (*AE_PAUSE)(struct DRV_CAM_AE_Handle_s *);

typedef MS_S32 (*AE_RESUME)(struct DRV_CAM_AE_Handle_s *);

typedef MS_S32 (*AE_GET_SM_STATE)(struct DRV_CAM_AE_Handle_s *);

typedef MS_S32 (*AE_SET_FAST_MODE)(struct DRV_CAM_AE_Handle_s *, MS_CAM_BOOL *);

typedef MS_S32 (*AE_GET_FAST_MODE)(struct DRV_CAM_AE_Handle_s *, MS_CAM_BOOL *);

typedef MS_S32 (*AE_SET_TARGET)(struct DRV_CAM_AE_Handle_s *, INTP_LUT *);

typedef MS_S32 (*AE_GET_TARGET)(struct DRV_CAM_AE_Handle_s *, INTP_LUT *);

typedef MS_S32 (*AE_SET_CONVERGE_THD)(struct DRV_CAM_AE_Handle_s *, MS_U32, MS_U32);

typedef MS_S32 (*AE_GET_CONVERGE_THD)(struct DRV_CAM_AE_Handle_s *, MS_U32 *, MS_U32 *);

typedef MS_S32 (*AE_SET_CONVERGE_SPEED)(struct DRV_CAM_AE_Handle_s *, MS_U32 *, MS_U32 *);

typedef MS_S32 (*AE_GET_CONVERGE_SPEED)(struct DRV_CAM_AE_Handle_s *, MS_U32 *, MS_U32 *);

typedef MS_S32 (*AE_SET_CONVERGE_SPEED_EX)(struct DRV_CAM_AE_Handle_s *, MS_CAM_BOOL, MS_U32 *, MS_U32 *);

typedef MS_S32 (*AE_GET_CONVERGE_SPEED_EX)(struct DRV_CAM_AE_Handle_s *, MS_CAM_BOOL *, MS_U32 *, MS_U32 *);

typedef MS_S32 (*AE_SET_MIN_MAX_SHUTTER_US)(struct DRV_CAM_AE_Handle_s *, MS_U32, MS_U32);

typedef MS_S32 (*AE_GET_MIN_MAX_SHUTTER_US)(struct DRV_CAM_AE_Handle_s *, MS_U32 *, MS_U32 *);

typedef MS_S32 (*AE_SET_MIN_MAX_APERTURE)(struct DRV_CAM_AE_Handle_s *, MS_U16, MS_U16);

typedef MS_S32 (*AE_GET_MIN_MAX_APERTURE)(struct DRV_CAM_AE_Handle_s *, MS_U16 *, MS_U16 *);

typedef MS_S32 (*AE_SET_MAX_GAINS)(struct DRV_CAM_AE_Handle_s *, MS_U32, MS_U32);

typedef MS_S32 (*AE_GET_MAX_GAINS)(struct DRV_CAM_AE_Handle_s *, MS_U32 *, MS_U32 *);

typedef MS_S32 (*AE_SET_MIN_GAINS)(struct DRV_CAM_AE_Handle_s *, MS_U32, MS_U32);

typedef MS_S32 (*AE_GET_MIN_GAINS)(struct DRV_CAM_AE_Handle_s *, MS_U32 *, MS_U32 *);

typedef MS_S32 (*AE_SET_PLAIN_EXP_TBL)(struct DRV_CAM_AE_Handle_s *, AE_EXPO_TBL *, MS_CAM_BOOL);

typedef MS_S32 (*AE_GET_PLAIN_EXP_TBL)(struct DRV_CAM_AE_Handle_s *, AE_EXPO_TBL *);

typedef MS_S32 (*AE_SET_PLAIN_SHORT_EXP_TBL)(struct DRV_CAM_AE_Handle_s *, AE_EXPO_TBL *, MS_CAM_BOOL);

typedef MS_S32 (*AE_GET_PLAIN_SHORT_EXP_TBL)(struct DRV_CAM_AE_Handle_s *, AE_EXPO_TBL *);

typedef MS_S32 (*AE_SET_PLAIN_VERY_SHORT_EXP_TBL)(struct DRV_CAM_AE_Handle_s *, AE_EXPO_TBL *, MS_CAM_BOOL);

typedef MS_S32 (*AE_GET_PLAIN_VERY_SHORT_EXP_TBL)(struct DRV_CAM_AE_Handle_s *, AE_EXPO_TBL *);

typedef MS_S32 (*AE_SET_AE_HDR_RATIO)(struct DRV_CAM_AE_Handle_s *, AE_HDR_TYPE *);

typedef MS_S32 (*AE_GET_AE_HDR_RATIO)(struct DRV_CAM_AE_Handle_s *, AE_HDR_TYPE *);

typedef MS_S32 (*AE_SET_AE_WIN_WGT_TYPE)(struct DRV_CAM_AE_Handle_s *, AE_WIN_WGT);

typedef MS_S32 (*AE_GET_AE_WIN_WGT_TYPE)(struct DRV_CAM_AE_Handle_s *, AE_WIN_WGT *);

typedef MS_S32 (*AE_SET_AE_WIN_WGT_TBL)(struct DRV_CAM_AE_Handle_s *, MS_U8 *, MS_U8 *, MS_U8 *);

typedef MS_S32 (*AE_GET_AE_WIN_WGT_TBL)(struct DRV_CAM_AE_Handle_s *, MS_U8 *, MS_U8 *, MS_U8 *);

typedef MS_S32 (*AE_SET_FLICKER)(struct DRV_CAM_AE_Handle_s *, AE_BANDING);

typedef MS_S32 (*AE_GET_FLICKER)(struct DRV_CAM_AE_Handle_s *, AE_BANDING *);

typedef MS_S32 (*AE_SET_FLICKER_MODE)(struct DRV_CAM_AE_Handle_s *, AE_FLICKER_MODE);

typedef MS_S32 (*AE_GET_FLICKER_MODE)(struct DRV_CAM_AE_Handle_s *, AE_FLICKER_MODE *);

typedef MS_S32 (*AE_SET_FLICKER_MODE_EX)(struct DRV_CAM_AE_Handle_s *, AE_FLICKER_DETECT_TYPE_t *);

typedef MS_S32 (*AE_GET_FLICKER_MODE_EX)(struct DRV_CAM_AE_Handle_s *, AE_FLICKER_DETECT_TYPE_t *);

typedef MS_S32 (*AE_SET_AE_STRATEGY)(struct DRV_CAM_AE_Handle_s *, AE_STRATEGY_PARAM *);

typedef MS_S32 (*AE_GET_AE_STRATEGY)(struct DRV_CAM_AE_Handle_s *, AE_STRATEGY_PARAM *);

typedef MS_S32 (*AE_SET_AE_STRATEGY_EX)(struct DRV_CAM_AE_Handle_s *, AE_STRATEGYEX_MI_PARAM *);

typedef MS_S32 (*AE_GET_AE_STRATEGY_EX)(struct DRV_CAM_AE_Handle_s *, AE_STRATEGYEX_MI_PARAM *);

typedef MS_S32 (*AE_SET_AE_STRATEGY_EX_ADV)(struct DRV_CAM_AE_Handle_s *, AE_STRATEGYEX_ADV_MI_PARAM *);

typedef MS_S32 (*AE_GET_AE_STRATEGY_EX_ADV)(struct DRV_CAM_AE_Handle_s *, AE_STRATEGYEX_ADV_MI_PARAM *);

typedef MS_S32 (*AE_SET_RGBIRAE)(struct DRV_CAM_AE_Handle_s *, AE_RGBIR_AE *);

typedef MS_S32 (*AE_GET_RGBIRAE)(struct DRV_CAM_AE_Handle_s *, AE_RGBIR_AE *);

typedef MS_U32 (*AE_GET_LUM_Y)(struct DRV_CAM_AE_Handle_s *);

typedef MS_U32 (*AE_GET_AVG_Y)(struct DRV_CAM_AE_Handle_s *);

typedef MS_U32 (*AE_GET_HIST)(struct DRV_CAM_AE_Handle_s *, MS_U32 *);

typedef MS_U32 (*AE_GET_SHORT_HIST)(struct DRV_CAM_AE_Handle_s *, MS_U32 *);

typedef MS_U32 (*AE_GET_VERY_SHORT_HIST)(struct DRV_CAM_AE_Handle_s *, MS_U32 *);

typedef MS_U32 (*AE_GET_CUR_LV)(struct DRV_CAM_AE_Handle_s *);

typedef MS_S32 (*AE_GET_CUR_BV)(struct DRV_CAM_AE_Handle_s *);

typedef MS_S32 (*AE_GET_CUR_EXPO)(struct DRV_CAM_AE_Handle_s *, MS_U16 *, MS_U32 *, MS_U32 *, MS_U32 *);

typedef MS_S32 (*AE_GET_CUR_SHORT_EXPO)(struct DRV_CAM_AE_Handle_s *, MS_U16 *, MS_U32 *, MS_U32 *, MS_U32 *);

typedef MS_S32 (*AE_GET_CUR_VERY_SHORT_EXPO)(struct DRV_CAM_AE_Handle_s *, MS_U16 *, MS_U32 *, MS_U32 *, MS_U32 *);

typedef MS_S32 (*AE_SET_STABILIZER_PARAM)(struct DRV_CAM_AE_Handle_s *, AE_STABILIZER_PARAM *);

typedef MS_S32 (*AE_GET_STABILIZER_PARAM)(struct DRV_CAM_AE_Handle_s *, AE_STABILIZER_PARAM *);

typedef MS_S32 (*AE_SET_STABILIZER_EX_PARAM)(struct DRV_CAM_AE_Handle_s *, AE_STABILIZEREX_PARAM *);

typedef MS_S32 (*AE_GET_STABILIZER_EX_PARAM)(struct DRV_CAM_AE_Handle_s *, AE_STABILIZEREX_PARAM *);

typedef MS_S32 (*AE_SET_DAY_NIGHT_DETECTION_PARAM)(struct DRV_CAM_AE_Handle_s *, AE_DAYNIGHT_DETECTION_PARAM *);

typedef MS_S32 (*AE_GET_DAY_NIGHT_DETECTION_PARAM)(struct DRV_CAM_AE_Handle_s *, AE_DAYNIGHT_DETECTION_PARAM *);

typedef MS_S32 (*AE_SET_POWER_LINE_PARAM)(struct DRV_CAM_AE_Handle_s *, AE_POWERLINE_FLICKER_PARAM *);

typedef MS_S32 (*AE_GET_POWER_LINE_PARAM)(struct DRV_CAM_AE_Handle_s *, AE_POWERLINE_FLICKER_PARAM *);

typedef MS_S32 (*AE_SET_LUMA_WGT_PARAM)(struct DRV_CAM_AE_Handle_s *, AE_LUMA_WGT_TYPE_t *);

typedef MS_S32 (*AE_GET_LUMA_WGT_PARAM)(struct DRV_CAM_AE_Handle_s *, AE_LUMA_WGT_TYPE_t *);

typedef MS_S32 (*AE_SET_LUMA_WGT_WIN_PARAM)(struct DRV_CAM_AE_Handle_s *, AE_LUMA_WGT_WIN_TYPE_t *);

typedef MS_S32 (*AE_GET_LUMA_WGT_WIN_PARAM)(struct DRV_CAM_AE_Handle_s *, AE_LUMA_WGT_WIN_TYPE_t *);

typedef MS_S32 (*AE_SET_HDRML_DYNAMIC_RATIO_PARAM)(struct DRV_CAM_AE_Handle_s *, AE_HDR_DYNAMIC_RATIO_MI_PARAM *);

typedef MS_S32 (*AE_GET_HDRML_DYNAMIC_RATIO_PARAM)(struct DRV_CAM_AE_Handle_s *, AE_HDR_DYNAMIC_RATIO_MI_PARAM *);

typedef MS_S32 (*AE_SET_HDRSM_DYNAMIC_RATIO_PARAM)(struct DRV_CAM_AE_Handle_s *, AE_HDR_DYNAMIC_RATIO_MI_PARAM *);

typedef MS_S32 (*AE_GET_HDRSM_DYNAMIC_RATIO_PARAM)(struct DRV_CAM_AE_Handle_s *, AE_HDR_DYNAMIC_RATIO_MI_PARAM *);

typedef MS_S32 (*AE_SET_EXPO_TABLE_MODE_PARAM)(struct DRV_CAM_AE_Handle_s *, AE_EXPO_TABLE_MDOE_TYPE_t *);

typedef MS_S32 (*AE_GET_EXPO_TABLE_MODE_PARAM)(struct DRV_CAM_AE_Handle_s *, AE_EXPO_TABLE_MDOE_TYPE_t *);

typedef MS_S32 (*AE_GET_HDR_DYNAMIC_RATIO_INFO)(struct DRV_CAM_AE_Handle_s *, AE_QUERY_HDR_DYNAMIC_RATIO_INFO_TYPE_t *);

typedef MS_S32 (*AE_GET_POWER_LINE_INFO)(struct DRV_CAM_AE_Handle_s *, AE_POWERLINE_FLICKER_INFO *);

typedef MS_S32 (*AE_SET_FACE_DETECT_INFO)(struct DRV_CAM_AE_Handle_s *, AE_FACE_DETECT_INFO *);

typedef MS_S32 (*AE_SET_FACE_DETECT_PARAM)(struct DRV_CAM_AE_Handle_s *, AE_FACE_DETECT_PARAM *);

typedef MS_S32 (*AE_GET_FACE_DETECT_PARAM)(struct DRV_CAM_AE_Handle_s *, AE_FACE_DETECT_PARAM *);

typedef MS_S32 (*AE_SET_FACE_DETECT_PARAM_EX)(struct DRV_CAM_AE_Handle_s *, AE_FACE_DETECT_PARAM_EX *);

typedef MS_S32 (*AE_GET_FACE_DETECT_PARAM_EX)(struct DRV_CAM_AE_Handle_s *, AE_FACE_DETECT_PARAM_EX *);

typedef MS_S32 (*AE_SET_FD_EX_INFO)(struct DRV_CAM_AE_Handle_s *, AE_FD_EX_INFO_TYPE_t *);

typedef MS_S32 (*AE_GET_FD_EX_INFO)(struct DRV_CAM_AE_Handle_s *, AE_FD_EX_INFO_TYPE_t *);

typedef MS_S32 (*AE_SET_FD_EX_PARAM)(struct DRV_CAM_AE_Handle_s *, AE_FD_EX_MI_PARAM *);

typedef MS_S32 (*AE_GET_FD_EX_PARAM)(struct DRV_CAM_AE_Handle_s *, AE_FD_EX_MI_PARAM *);

typedef MS_S32 (*AE_SET_FD_EX_II_PARAM)(struct DRV_CAM_AE_Handle_s *, AE_FD_EX_II_MI_PARAM *);

typedef MS_S32 (*AE_GET_FD_EX_II_PARAM)(struct DRV_CAM_AE_Handle_s *, AE_FD_EX_II_MI_PARAM *);

typedef MS_S32 (*AE_SET_FD_EX_ADV_PARAM)(struct DRV_CAM_AE_Handle_s *, AE_FD_EX_ADV_MI_PARAM *);

typedef MS_S32 (*AE_GET_FD_EX_ADV_PARAM)(struct DRV_CAM_AE_Handle_s *, AE_FD_EX_ADV_MI_PARAM *);

typedef MS_S32 (*AE_SET_DCG_ENHANCE_MODE)(struct DRV_CAM_AE_Handle_s *, AE_DCG_ENHANCE_MODE *);

typedef MS_S32 (*AE_GET_DCG_ENHANCE_MODE)(struct DRV_CAM_AE_Handle_s *, AE_DCG_ENHANCE_MODE *);

typedef MS_S32 (*AE_GET_VERSION_INFO)(struct DRV_CAM_AE_Handle_s *, AE_VERSION_INFO_TYPE_t *);

struct DRV_CAM_AE_Handle_s
{
    AE_CAL_LUM_Y pAE_CalLumY;
    AE_GET_BV pAE_GetBV;
    AE_GET_LV pAE_GetLV;
    AE_PROCESS_AE pAE_ProcessAE;
    AE_STRATEGY_EX_GET_SCENE_TARGET pAE_StrategyEX_GetSceneTarget;
    AE_STRATEGY_EX_GET_SCENE_DR pAE_StrategyEX_GetSceneDR;
    AE_STRATEGY_EX_GET_TONE_Y pAE_StrategyEX_GetToneY;
    AE_STRATEGY_EX_GET_CNT_PCNTX10 pAE_StrategyEX_GetCntPcntx10;
    AE_STRATEGY_EX_GET_GM_BLEND_RATIO pAE_StrategyEX_GetGMBlendRatio;
    AE_GET_SCENE_TARGET pAE_GetSceneTarget;
    AE_GET_SCENE_DYNAMIC_RANGE pAE_GetSceneDynamicRange;
    AE_GET_TONE_BALANCE_TARGET pAE_GetToneBalanceTarget;
    AE_GET_STRATEGY_BTDT pAE_GetStrategyBTDT;
    AE_CAL_HISTOGRAM pAE_CalHistogram;
    AE_CAL_SORT_Y_BY_PCENT pAE_CalSortYByPcent;
    AE_CAL_PV_EXPO pAE_CalPvExpo;
    AE_CAL_PV_EXPO_SHORT pAE_CalPvExpoShort;
    AE_CAL_PV_EXPO_VERY_SHORT pAE_CalPvExpoVeryShort;
    AE_CAL_SMOOTH_EXPO pAE_CalSmoothExpo;
    AE_CAL_INTP_APEX pAE_CalIntpApex;
    AE_CAL_INTP_APEX_SHORT pAE_CalIntpApexShort;
    AE_CAL_INTP_APEX_VERY_SHORT pAE_CalIntpApexVeryShort;
    AE_CAL_APEX_TBL_IDX pAE_CalApexTblIdx;
    AE_CAL_APEX_TBL_IDX_SHORT pAE_CalApexTblIdxShort;
    AE_CAL_APEX_TBL_IDX_VERY_SHORT pAE_CalApexTblIdxVeryShort;
    AE_CAL_APEX_AUTO2 pAE_CalApexAuto2;
    AE_CAL_APEX_A_V2 pAE_CalApexAV2;
    AE_CAL_APEX_S_V2 pAE_CalApexSV2;
    AE_CAL_APEX_TV pAE_CalApexTV;
    AE_DO_DE_BANDING pAE_DoDeBanding;
    AE_FURTHER_LIMIT_ON_APERTURE pAE_FurtherLimitOnAperture;
    AE_FIND_CLOSEST_AV pAE_FindClosestAV;
    AE_LIMIT_MIN_MAX pAE_LimitMinMax;
    AE_SET_EXPOSURE pAE_SetExposure;
    AE_GET_EXP_TBL_MAX_IDX pAE_GetExpTblMaxIdx;
    AE_GET_EXP_TBL_MAX_IDX_SHORT pAE_GetExpTblMaxIdxShort;
    AE_GET_EXP_TBL_MAX_IDX_VERY_SHORT pAE_GetExpTblMaxIdxVeryShort;
    AE_IS_CONVERGED pAE_isConverged;
    AE_IS_REACH_BOUNDARY pAE_isReachBoundary;
    AE_IS_STABLE pAE_isStable;
    AE_CHECK_LINEARITY pAE_CheckLinearity;
    AE_CHECK_TIME_BUFFER pAE_CheckTimeBuffer;
    AE_SET_NTH_WIN pAE_SetNthWin;
    AE_FDAE pAE_FDAE;
    AE_FDAE_EX pAE_FDAE_EX;
    AE_SET_EV_COMP pAE_SetEVComp;
    AE_GET_EV_COMP pAE_GetEVComp;
    AE_SET_EXP_MODE pAE_SetExpMode;
    AE_GET_EXP_MODE pAE_GetExpMode;
    AE_SET_MANUAL_EXPO pAE_SetManualExpo;
    AE_GET_MANUAL_EXPO pAE_GetManualExpo;
    AE_SET_MANUAL_EXPO_SHORT pAE_SetManualExpoShort;
    AE_GET_MANUAL_EXPO_SHORT pAE_GetManualExpoShort;
    AE_SET_MANUAL_EXPO_VERY_SHORT pAE_SetManualExpoVeryShort;
    AE_GET_MANUAL_EXPO_VERY_SHORT pAE_GetManualExpoVeryShort;
    AE_PAUSE pAE_Pause;
    AE_RESUME pAE_Resume;
    AE_GET_SM_STATE pAE_GetSMState;
    AE_SET_FAST_MODE pAE_SetFastMode;
    AE_GET_FAST_MODE pAE_GetFastMode;
    AE_SET_TARGET pAE_SetTarget;
    AE_GET_TARGET pAE_GetTarget;
    AE_SET_CONVERGE_THD pAE_SetConvergeThd;
    AE_GET_CONVERGE_THD pAE_GetConvergeThd;
    AE_SET_CONVERGE_SPEED pAE_SetConvergeSpeed;
    AE_GET_CONVERGE_SPEED pAE_GetConvergeSpeed;
    AE_SET_CONVERGE_SPEED_EX pAE_SetConvergeSpeedEX;
    AE_GET_CONVERGE_SPEED_EX pAE_GetConvergeSpeedEX;
    AE_SET_MIN_MAX_SHUTTER_US pAE_SetMinMaxShutterUS;
    AE_GET_MIN_MAX_SHUTTER_US pAE_GetMinMaxShutterUS;
    AE_SET_MIN_MAX_APERTURE pAE_SetMinMaxAperture;
    AE_GET_MIN_MAX_APERTURE pAE_GetMinMaxAperture;
    AE_SET_MAX_GAINS pAE_SetMaxGains;
    AE_GET_MAX_GAINS pAE_GetMaxGains;
    AE_SET_MIN_GAINS pAE_SetMinGains;
    AE_GET_MIN_GAINS pAE_GetMinGains;
    AE_SET_PLAIN_EXP_TBL pAE_SetPlainExpTbl;
    AE_SET_PLAIN_SHORT_EXP_TBL pAE_SetPlainShortExpTbl;
    AE_SET_PLAIN_VERY_SHORT_EXP_TBL pAE_SetPlainVeryShortExpTbl;
    AE_GET_PLAIN_EXP_TBL pAE_GetPlainExpTbl;
    AE_GET_PLAIN_SHORT_EXP_TBL pAE_GetPlainShortExpTbl;
    AE_GET_PLAIN_VERY_SHORT_EXP_TBL pAE_GetPlainVeryShortExpTbl;
    AE_SET_AE_WIN_WGT_TYPE pAE_SetAEWinWgtType;
    AE_GET_AE_WIN_WGT_TYPE pAE_GetAEWinWgtType;
    AE_SET_AE_WIN_WGT_TBL pAE_SetAEWinWgtTbl;
    AE_GET_AE_WIN_WGT_TBL pAE_GetAEWinWgtTbl;
    AE_SET_FLICKER pAE_SetFlicker;
    AE_GET_FLICKER pAE_GetFlicker;
    AE_SET_FLICKER_MODE pAE_SetFlickerMode;
    AE_GET_FLICKER_MODE pAE_GetFlickerMode;
    AE_SET_FLICKER_MODE_EX pAE_SetFlickerModeEX;
    AE_GET_FLICKER_MODE_EX pAE_GetFlickerModeEX;
    AE_SET_AE_STRATEGY pAE_SetAEStrategy;
    AE_GET_AE_STRATEGY pAE_GetAEStrategy;
    AE_SET_AE_STRATEGY_EX pAE_SetAEStrategyEX;
    AE_GET_AE_STRATEGY_EX pAE_GetAEStrategyEX;
    AE_SET_AE_STRATEGY_EX_ADV pAE_SetAEStrategyEX_ADV;
    AE_GET_AE_STRATEGY_EX_ADV pAE_GetAEStrategyEX_ADV;
    AE_SET_RGBIRAE pAE_SetRGBIRAE;
    AE_GET_RGBIRAE pAE_GetRGBIRAE;
    AE_SET_AE_HDR_RATIO pAE_SetAeHdrRatio;
    AE_GET_AE_HDR_RATIO pAE_GetAeHdrRatio;
    AE_SET_STABILIZER_PARAM pAE_SetStabilizerParam;
    AE_GET_STABILIZER_PARAM pAE_GetStabilizerParam;
    AE_SET_STABILIZER_EX_PARAM pAE_SetStabilizerExParam;
    AE_GET_STABILIZER_EX_PARAM pAE_GetStabilizerExParam;
    AE_SET_FACE_DETECT_INFO pAE_SetFaceDetectInfo;
    AE_SET_FACE_DETECT_PARAM pAE_SetFaceDetectParam;
    AE_GET_FACE_DETECT_PARAM pAE_GetFaceDetectParam;
    AE_SET_FACE_DETECT_PARAM_EX pAE_SetFaceDetectParam_EX;
    AE_GET_FACE_DETECT_PARAM_EX pAE_GetFaceDetectParam_EX;
    AE_SET_FD_EX_INFO pAE_SetFDExInfo;
    AE_GET_FD_EX_INFO pAE_GetFDExInfo;
    AE_SET_FD_EX_PARAM pAE_SetFDExParam;
    AE_GET_FD_EX_PARAM pAE_GetFDExParam;
    AE_SET_FD_EX_II_PARAM pAE_SetFDExIIParam;
    AE_GET_FD_EX_II_PARAM pAE_GetFDExIIParam;
    AE_SET_FD_EX_ADV_PARAM pAE_SetFDExAdvParam;
    AE_GET_FD_EX_ADV_PARAM pAE_GetFDExAdvParam;
    AE_SET_DAY_NIGHT_DETECTION_PARAM pAE_SetDayNightDetectionParam;
    AE_GET_DAY_NIGHT_DETECTION_PARAM pAE_GetDayNightDetectionParam;
    AE_SET_POWER_LINE_PARAM pAE_SetPowerLineParam;
    AE_GET_POWER_LINE_PARAM pAE_GetPowerLineParam;
    AE_SET_LUMA_WGT_PARAM pAE_SetLumaWgtParam;
    AE_GET_LUMA_WGT_PARAM pAE_GetLumaWgtParam;
    AE_SET_LUMA_WGT_WIN_PARAM pAE_SetLumaWgtWinParam;
    AE_GET_LUMA_WGT_WIN_PARAM pAE_GetLumaWgtWinParam;
    AE_SET_HDRML_DYNAMIC_RATIO_PARAM pAE_SetHDRMLDynamicRatioParam;
    AE_GET_HDRML_DYNAMIC_RATIO_PARAM pAE_GetHDRMLDynamicRatioParam;
    AE_SET_HDRSM_DYNAMIC_RATIO_PARAM pAE_SetHDRSMDynamicRatioParam;
    AE_GET_HDRSM_DYNAMIC_RATIO_PARAM pAE_GetHDRSMDynamicRatioParam;
    AE_SET_EXPO_TABLE_MODE_PARAM pAE_SetExpoTableModeParam;
    AE_GET_EXPO_TABLE_MODE_PARAM pAE_GetExpoTableModeParam;
    AE_GET_HDR_DYNAMIC_RATIO_INFO pAE_GetHDRDynamicRatioInfo;
    AE_GET_POWER_LINE_INFO pAE_GetPowerLineInfo;
    AE_SET_DCG_ENHANCE_MODE pAE_SetDcgEnhanceMode;
    AE_GET_DCG_ENHANCE_MODE pAE_GetDcgEnhanceMode;
    AE_GET_LUM_Y pAE_GetLumY;
    AE_GET_AVG_Y pAE_GetAvgY;
    AE_GET_HIST pAE_GetHist;
    AE_GET_SHORT_HIST pAE_GetShortHist;
    AE_GET_VERY_SHORT_HIST pAE_GetVeryShortHist;
    AE_GET_CUR_BV pAE_GetCurBV;
    AE_GET_CUR_LV pAE_GetCurLV;
    AE_GET_CUR_EXPO pAE_GetCurExpo;
    AE_GET_CUR_SHORT_EXPO pAE_GetCurShortExpo;
    AE_GET_CUR_VERY_SHORT_EXPO pAE_GetCurVeryShortExpo;
    AE_GET_VERSION_INFO pAE_GetVersionInfo;
    AE_SM state;
    AE_EXP_MODE eExpMode;
    AE_OP_MODE eOpMode;
    MS_U32 SyncFrameCnt;
    MS_CAM_BOOL bForceReCal;
    MS_CAM_BOOL bAECalDone;
    MS_U16 u2DbgLevel;
    MS_U32 nDev;
    MS_U32 nCh;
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
    MS_U32 prevShortHistVal;
    MS_U32 ratioScale;
    INTP_LUT strConvRatioLut;
    INTP_LUT strConvRatioLutFDAE;
    AE_BANDING eFlicker;
    AE_FLICKER_MODE eFlickerMode;
    MS_CAM_BOOL bAutoFlickerFrequencyDetection;
    AE_AUTO_FLICKER_SETTING strFlickerEx;
    AE_EXPO_TBL strPlainLongExpoTbl;
    AE_EXPO_TBL strPlainShortExpoTbl;
    AE_EXPO_TBL strPlainVeryShortExpoTbl;
    AE_APEX_EXPOTBL strApexLongExpoTbl;
    AE_APEX_EXPOTBL strApexShortExpoTbl;
    AE_APEX_EXPOTBL strApexVeryShortExpoTbl;
    AE_CAL_EXPO strCalLongExpo;
    AE_CAL_EXPO strCalShortExpo;
    AE_CAL_EXPO strCalVeryShortExpo;
    AE_EXPOVAL strPlainLongExpo;
    AE_EXPOVAL strPlainShortExpo;
    AE_EXPOVAL strPlainVeryShortExpo;
    AE_APEX_EXPO strApexPreExpo;
    AE_APEX_EXPO strApexCurExpo;
    AE_APEX_EXPO strNextLongExpo;
    AE_APEX_EXPO strNextShortExpo;
    AE_APEX_EXPO strNextVeryShortExpo;
    AE_APEX_EXPO strManualLongExp;
    AE_APEX_EXPO strManualShortExp;
    AE_APEX_EXPO strManualVeryShortExp;
    MS_U16 u16AWBStableCT;
    MS_U16 u16FaceStableRatio;
    MS_U8 bFDAEStable;
    MS_U8 bStable;
    MS_U8 bFirstStableFlag;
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
    MS_U8 uRGBHistShortMaxY;
    MS_U8 uIRHistMaxY;
    MS_U8 uWghts[3][1024];
    MS_S32 i4SmoothDeltaEV;
    MS_U32 u4DeltaEnergyRatio;
    MS_U32 u4InitShutter;
    MS_U32 u4InitGain;
    MS_U32 u4InitFNum;
    MS_U32 u4LinearityDeltaEV;
    INTP_LUT strTargetWeightingByLinearityLut;
    AE_TIME_BUFFER strAETimeBuffer;
    AE_STRATEGYEX strStrategyEx;
    MS_U16 u2GMBlendRatioBuffer[4];
    MS_S32 error_cnt;
    AE_STAT strAEStat;
    AE_HIST_SPEC strHistSpec;
    AE_HIST_TYPE eHistType;
    ISP_AE_STATIS *pAEStatis;
    MI_ISP_AWB_HW_STATISTICS_t strAWBStatis;
    MS_U16 u2HistAWB[128];
    MS_U16 u2HistAWBShort[128];
    MS_CAM_BOOL bUseAWBStatis;
    MS_CAM_BOOL bOneShotCur;
    MS_CAM_BOOL bOneShotPrev;
    MS_CAM_BOOL bOneShotCtrl;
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
    MS_CAM_BOOL bFDAEConverge;
    MS_U8 uFaceChangeCnt;
    MS_U8 uDectFaceOverExposureCnt;
    MS_U8 uDectFaceBlackCnt;
    MS_U8 uDectAWBChangeCnt;
    MS_U8 uEnvChangeCnt;
    MS_U16 u16CurStartX;
    MS_U16 u16CurStartY;
    MS_U16 u16CurEndX;
    MS_U16 u16CurEndY;
    MS_U32 u32CurFaceArea;
    MS_U16 u16PreStartX;
    MS_U16 u16PreStartY;
    MS_U16 u16PreEndX;
    MS_U16 u16PreEndY;
    MS_U16 u16BlendY;
    MS_U32 u32PreFaceArea;
    AE_FACE_DETECT_INFO strFDInfo;
    AE_FACE_DETECT_VAR strFDVar;
    AE_FD_EX_TYPE_t strFDEx;
    AE_FD_EX_INFO_TYPE_t strFDExInfo;
    MS_U32 u4HDRDynamicRatioTarget[2];
    MS_U32 u4HDRDynamicRatioSmooth[2];
    MS_U32 u4HDRDynamicRatioMin[2];
    MS_U32 u4HDRDynamicRatioMax[2];
    MS_U32 u4HDRDynamicRatioTriggerCnt[2];
    MS_U32 u4SensorDelayFrame;
    AE_CALIDATA strCaliData;
    AE_DAYNIGHT_DETECTION strDNDetection;
    AE_LUMA_WGT_TYPE_t strLumaWgt;
    AE_LUMA_WGT_WIN_TYPE_t strLumaWgtWin;
    AE_HDR_DYNAMIC_RATIO_TYPE_t strHDRMLDynamicRatio;
    AE_HDR_DYNAMIC_RATIO_TYPE_t strHDRSMDynamicRatio;
    AE_QUERY_HDR_DYNAMIC_RATIO_INFO_TYPE_t strHDRDynamicRatioInfo;
    AE_POWERLINE_FLICKER strPowerLine;
    AE_VERSION_INFO_TYPE_t strAeVerInfo;
    AE_USER_SETTING strUserParam;
    MS_SENSOR_SHARE_MODE_TYPE_t *strHDRCtrlMode;
    AE_HDR_TYPE_e eHDRType;
    AE_HDR_SHARE_TYPE_e eHDRShareType;
    AE_HDR_CFG_TYPE_e eHDRCfgType;
    AE_EXPO_TABLE_MDOE_TYPE_t strExpoTableMode;
    ISP_CFG_BUF_HANDLE isp_dbg_buf_handle;
    AeInitParam_t *AeInitParameter;
    AeInput_t *AeInputParameter;
    AeOutput_t *AeOutputParameter;
};

typedef struct DRV_CAM_AE_Handle_s cam_ae_handle_t;

MS_S32 DRV_CAM_AE_LimitMin(MS_S32 inA, MS_S32 inB);
MS_S32 DRV_CAM_AE_LimitMax(MS_S32 inA, MS_S32 inB);
MS_S32 DRV_CAM_AE_LimitMin3(MS_S32 inA, MS_S32 inB, MS_S32 inC);
MS_S32 DRV_CAM_AE_LimitMax3(MS_S32 inA, MS_S32 inB, MS_S32 inC);
MS_S32 DRV_CAM_AE_LimitMid3(MS_S32 inA, MS_S32 inB, MS_S32 inC);
MS_S32 DRV_CAM_AE_FindArrayMin(MS_S32 *inList, MS_S32 count, MS_S32 *outMinValue, MS_S32 *outMinIndex, MS_S32 minCount, MS_CAM_BOOL bFromHigh);
void DRV_CAM_AE_GetIntersection(POINT2F lineFirstStar, POINT2F lineFirstEnd, POINT2F lineSecondStar, POINT2F lineSecondEnd, POINT2F *CrossPoint);
MS_U32 DRV_CAM_AE_CombineMultiDevice(cam_ae_handle_t *handle);
MS_S32 DRV_CAM_AE_GetBV(cam_ae_handle_t *handle);
MS_U32 DRV_CAM_AE_GetLV(cam_ae_handle_t *handle);
MS_S32 DRV_CAM_AE_ProcessAe(cam_ae_handle_t *handle);
MS_S32 DRV_CAM_AE_CalHistogram(cam_ae_handle_t *handle, AE_HIST_SPEC *pHistSpec);
MS_S32 DRV_CAM_AE_CalSmoothExpo(cam_ae_handle_t *handle);
MS_S32 DRV_CAM_AE_CalIntpApex(cam_ae_handle_t *handle, MS_FLOAT f4BVxBASE);
MS_S32 DRV_CAM_AE_CalIntpApexShort(cam_ae_handle_t *handle, MS_FLOAT f4BVxBASE, MS_U64 u8TargetEnergy);
MS_S32 DRV_CAM_AE_CalApexTblIdx(cam_ae_handle_t *handle, AE_CAL_EXPO *pCalExpoApex);
MS_S32 DRV_CAM_AE_CalApexTblIdxShort(cam_ae_handle_t *handle, AE_CAL_EXPO *pCalShortExpoApex);
MS_S32 DRV_CAM_AE_CalRgbirTargetwithSmooth(cam_ae_handle_t *handle);
MS_S32 DRV_CAM_AE_CalApexSVforHdrShort(cam_ae_handle_t *handle, AE_APEX_EXPO *pOutExpoApex, AE_EXPOVAL *pOutExpo);
MS_S32 DRV_CAM_AE_CalApexTVforHdrShort(cam_ae_handle_t *handle, AE_APEX_EXPO *pOutExpo);
MS_S32 DRV_CAM_AE_DoDeBanding(cam_ae_handle_t *handle, AE_APEX_EXPO *pExpo, AE_EXPOVAL *strExpoVal);
MS_S32 DRV_CAM_AE_LimitMinMax(cam_ae_handle_t *handle, AE_APEX_EXPO *pCurExpo, AE_EXPOVAL *pExpoVal);
MS_S32 DRV_CAM_AE_ConvertNextExpoToExpoVal(cam_ae_handle_t *handle, AE_APEX_EXPO strCurExpo, AE_EXPOVAL *pExpoVal);
MS_S32 DRV_CAM_AE_CalNewDGainWithIR(cam_ae_handle_t *handle, MS_U32 dgain);
MS_S32 DRV_CAM_AE_SetNthWin(cam_ae_handle_t *handle, MS_S32 idx, AE_WIN win);
MS_S32 DRV_CAM_AE_SetEVComp(cam_ae_handle_t *handle, MS_S32 i4EV, MS_U32 u4Grad);
MS_S32 DRV_CAM_AE_GetEVComp(cam_ae_handle_t *handle, MS_S32 *i4EV, MS_U32 *u4Grad);
MS_S32 DRV_CAM_AE_SetExpMode(cam_ae_handle_t *handle, AE_EXP_MODE mode);
MS_S32 DRV_CAM_AE_GetExpMode(cam_ae_handle_t *handle, AE_EXP_MODE *mode);
MS_S32 DRV_CAM_AE_SetManualExpo(cam_ae_handle_t *handle, MS_U16 u2FNx10, MS_U32 u4SensorGain, MS_U32 u4ISPGain, MS_U32 u4US);
MS_S32 DRV_CAM_AE_GetManualExpo(cam_ae_handle_t *handle, MS_U16 *u2FNx10, MS_U32 *u4SensorGain, MS_U32 *u4ISPGain, MS_U32 *u4US);
MS_S32 DRV_CAM_AE_SetManualExpoShort(cam_ae_handle_t *handle, MS_U16 u2FNx10, MS_U32 u4SensorGain, MS_U32 u4ISPGain, MS_U32 u4US);
MS_S32 DRV_CAM_AE_GetManualExpoShort(cam_ae_handle_t *handle, MS_U16 *u2FNx10, MS_U32 *u4SensorGain, MS_U32 *u4ISPGain, MS_U32 *u4US);
MS_S32 DRV_CAM_AE_Pause(cam_ae_handle_t *handle);
MS_S32 DRV_CAM_AE_Resume(cam_ae_handle_t *handle);
MS_S32 DRV_CAM_AE_GetSmState(cam_ae_handle_t *handle);
MS_S32 DRV_CAM_AE_SetTarget(cam_ae_handle_t *handle, INTP_LUT *target);
MS_S32 DRV_CAM_AE_GetTarget(cam_ae_handle_t *handle, INTP_LUT *target);
MS_S32 DRV_CAM_AE_SetConvergeThd(cam_ae_handle_t *handle, MS_U32 Inthd, MS_U32 Outthd);
MS_S32 DRV_CAM_AE_GetConvergeThd(cam_ae_handle_t *handle, MS_U32 *Inthd, MS_U32 *Outthd);
MS_S32 DRV_CAM_AE_SetConvergeSpeed(cam_ae_handle_t *handle, MS_U32 *speed_X, MS_U32 *speed_Y);
MS_S32 DRV_CAM_AE_SetConvergeSpeedEx(cam_ae_handle_t *handle, MS_CAM_BOOL bEnable, MS_U32 *speed_X, MS_U32 *speed_Y);
MS_S32 DRV_CAM_AE_GetConvergeSpeedEx(cam_ae_handle_t *handle, MS_CAM_BOOL *pEnable, MS_U32 *speed_X, MS_U32 *speed_Y);
MS_S32 DRV_CAM_AE_GetConvergeSpeed(cam_ae_handle_t *handle, MS_U32 *speed_X, MS_U32 *speed_Y);
MS_S32 DRV_CAM_AE_SetMinMaxShutterUs(cam_ae_handle_t *handle, MS_U32 u4MinShutterUS, MS_U32 u4MaxShutterUS);
MS_S32 DRV_CAM_AE_GetMinMaxShutterUs(cam_ae_handle_t *handle, MS_U32 *u4MinShutterUS, MS_U32 *u4MaxShutterUS);
MS_S32 DRV_CAM_AE_SetMinMaxAperture(cam_ae_handle_t *handle, MS_U16 u2MinAperture, MS_U16 u2MaxAperture);
MS_S32 DRV_CAM_AE_GetMinMaxAperture(cam_ae_handle_t *handle, MS_U16 *u2MinAperture, MS_U16 *u2MaxAperture);
MS_S32 DRV_CAM_AE_SetMaxGains(cam_ae_handle_t *handle, MS_U32 u4MaxISPGain, MS_U32 u4MaxSensorGain);
MS_S32 DRV_CAM_AE_GetMaxGains(cam_ae_handle_t *handle, MS_U32 *u4MaxISPGain, MS_U32 *u4MaxSensorGain);
MS_S32 DRV_CAM_AE_SetMinGains(cam_ae_handle_t *handle, MS_U32 u4MinISPGain, MS_U32 u4MinSensorGain);
MS_S32 DRV_CAM_AE_GetMinGains(cam_ae_handle_t *handle, MS_U32 *u4MinISPGain, MS_U32 *u4MinSensorGain);
MS_S32 DRV_CAM_AE_SetPlainExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainLongExpoTbl, MS_CAM_BOOL bForceReCal);
MS_S32 DRV_CAM_AE_SetPlainShortExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainShortExpoTbl, MS_CAM_BOOL bForceReCal);
MS_S32 DRV_CAM_AE_GetPlainExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainLongExpoTbl);
MS_S32 DRV_CAM_AE_GetPlainShortExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainShortExpoTbl);
MS_S32 DRV_CAM_AE_SetAeWinWgtType(cam_ae_handle_t *handle, AE_WIN_WGT wght);
MS_S32 DRV_CAM_AE_GetAeWinWgtType(cam_ae_handle_t *handle, AE_WIN_WGT *wght);
MS_S32 DRV_CAM_AE_SetAeWinWgtTbl(cam_ae_handle_t *handle, MS_U8 *pAverageWghtTbl, MS_U8 *pCenterWghtTbl, MS_U8 *pSpotWghtTbl);
MS_S32 DRV_CAM_AE_GetAeWinWgtTbl(cam_ae_handle_t *handle, MS_U8 *pAverageWghtTbl, MS_U8 *pCenterWghtTbl, MS_U8 *pSpotWghtTbl);
MS_S32 DRV_CAM_AE_SetFlicker(cam_ae_handle_t *handle, AE_BANDING bs);
MS_S32 DRV_CAM_AE_GetFlicker(cam_ae_handle_t *handle, AE_BANDING *bs);
MS_S32 DRV_CAM_AE_SetFlickerMode(cam_ae_handle_t *handle, AE_FLICKER_MODE mode);
MS_S32 DRV_CAM_AE_GetFlickerMode(cam_ae_handle_t *handle, AE_FLICKER_MODE *mode);
MS_S32 DRV_CAM_AE_SetFlickerModeEx(cam_ae_handle_t *handle, AE_FLICKER_DETECT_TYPE_t *strParam);
MS_S32 DRV_CAM_AE_GetFlickerModeEx(cam_ae_handle_t *handle, AE_FLICKER_DETECT_TYPE_t *strParam);
MS_S32 DRV_CAM_AE_SetAeStrategy(cam_ae_handle_t *handle, AE_STRATEGY_PARAM *strParam);
MS_S32 DRV_CAM_AE_GetAeStrategy(cam_ae_handle_t *handle, AE_STRATEGY_PARAM *strParam);
MS_S32 DRV_CAM_AE_SetAeStrategyEx(cam_ae_handle_t *handle, AE_STRATEGYEX_MI_PARAM *strParam);
MS_S32 DRV_CAM_AE_SetAeStrategyExAdv(cam_ae_handle_t *handle, AE_STRATEGYEX_ADV_MI_PARAM *strParam);
MS_S32 DRV_CAM_AE_GetAeStrategyEx(cam_ae_handle_t *handle, AE_STRATEGYEX_MI_PARAM *strParam);
MS_S32 DRV_CAM_AE_GetAeStrategyExAdv(cam_ae_handle_t *handle, AE_STRATEGYEX_ADV_MI_PARAM *strParam);
MS_S32 DRV_CAM_AE_SetRgbirAE(cam_ae_handle_t *handle, AE_RGBIR_AE *strParam);
MS_S32 DRV_CAM_AE_GetRgbirAE(cam_ae_handle_t *handle, AE_RGBIR_AE *strParam);
MS_S32 DRV_CAM_AE_SetAeHdrRatio(cam_ae_handle_t *handle, AE_HDR_TYPE *AeHdr);
MS_S32 DRV_CAM_AE_GetAeHdrRatio(cam_ae_handle_t *handle, AE_HDR_TYPE *AeHdr);
MS_U32 DRV_CAM_AE_GetLumY(cam_ae_handle_t *handle);
MS_U32 DRV_CAM_AE_GetAvgY(cam_ae_handle_t *handle);
MS_U32 DRV_CAM_AE_GetHist(cam_ae_handle_t *handle, MS_U32 *pHist128);
MS_U32 DRV_CAM_AE_GetShortHist(cam_ae_handle_t *handle, MS_U32 *pHist128);
MS_U32 DRV_CAM_AE_GetCurLV(cam_ae_handle_t *handle);
MS_S32 DRV_CAM_AE_GetCurBV(cam_ae_handle_t *handle);
MS_S32 DRV_CAM_AE_GetCurExpo(cam_ae_handle_t *handle, MS_U16 *u2FNx10, MS_U32 *u4SensorGain, MS_U32 *u4ISPGain, MS_U32 *u4US);
MS_S32 DRV_CAM_AE_GetCurShortExpo(cam_ae_handle_t *handle, MS_U16 *u2FNx10, MS_U32 *u4SensorGain, MS_U32 *u4ISPGain, MS_U32 *u4US);
MS_S32 DRV_CAM_AE_SetStabilizerParam(cam_ae_handle_t *handle, AE_STABILIZER_PARAM *StrStbParam);
MS_S32 DRV_CAM_AE_GetStabilizerParam(cam_ae_handle_t *handle, AE_STABILIZER_PARAM *StrStbParam);
MS_S32 DRV_CAM_AE_SetLumaWgtParam(cam_ae_handle_t *handle, AE_LUMA_WGT_TYPE_t *strParam);
MS_S32 DRV_CAM_AE_GetLumaWgtParam(cam_ae_handle_t *handle, AE_LUMA_WGT_TYPE_t *strParam);
MS_S32 DRV_CAM_AE_SetPowerLineParam(cam_ae_handle_t *handle, AE_POWERLINE_FLICKER_PARAM *StrPLParam);
MS_S32 DRV_CAM_AE_GetPowerLineParam(cam_ae_handle_t *handle, AE_POWERLINE_FLICKER_PARAM *StrPLParam);
MS_S32 DRV_CAM_AE_GetPowerLineInfo(cam_ae_handle_t *handle, AE_POWERLINE_FLICKER_INFO *StrPLInfo);
MS_S32 DRV_CAM_AE_GetVersionInfo(cam_ae_handle_t *handle, AE_VERSION_INFO_TYPE_t *strAeVerInfo);
MS_S32 DRV_CAM_AE_SetDayNightDetectionParam(cam_ae_handle_t *handle, AE_DAYNIGHT_DETECTION_PARAM *StrDNDetectParam);
MS_S32 DRV_CAM_AE_GetDayNightDetectionParam(cam_ae_handle_t *handle, AE_DAYNIGHT_DETECTION_PARAM *StrDNDetectParam);
MS_S32 DRV_CAM_AE_FlickerFrequencyDetect(cam_ae_handle_t *handle);
MS_S32 DRV_CAM_AE_FlickerFrequencyDetectRunTimeMode(cam_ae_handle_t *handle);
void DRV_CAM_AE_InitFuncPtr(cam_ae_handle_t *handle);
void DRV_CAM_AE_InitParameters(cam_ae_handle_t *handle);
void DRV_CAM_AE_InitBV(cam_ae_handle_t *handle);
MS_S32 DRV_CAM_AE_GetParamFromCfg(cam_ae_handle_t *handle);
MS_S32 DRV_CAM_AE_Plain2Apex(AE_EV_CONVERSION *pConv);
MS_S32 DRV_CAM_AE_Apex2Plain(AE_EV_CONV *pConv);
MS_S32 DRV_CAM_AE_ConversionExpoTbl(AE_APEX_EXPOTBL *pApexTbl, AE_EXPO_TBL *pPlainTbl);
MS_S32 DRV_CAM_AE_MotionDetection(cam_ae_handle_t *handle);
MS_S32 DRV_CAM_AE_ProcessAPI(cam_ae_handle_t *handle);
MS_U32 DRV_CAM_AE_FindHistInfo(cam_ae_handle_t *handle);
MS_U32 DRV_CAM_AE_FindIRHistInfo(cam_ae_handle_t *handle);
MS_S32 DRV_CAM_AE_CalApexSVforHdrVeryShort(cam_ae_handle_t *handle, AE_APEX_EXPO *pOutExpoApex, AE_EXPOVAL *pOutExpo);
MS_S32 DRV_CAM_AE_CalApexTVforHdrVeryShort(cam_ae_handle_t *handle, AE_APEX_EXPO *pOutExpo);
MS_S32 DRV_CAM_AE_CalIntpApexVeryShort(cam_ae_handle_t *handle, MS_FLOAT f4BVxBASE, MS_U64 u8TargetEnergy);
MS_S32 DRV_CAM_AE_CalApexTblIdxVeryShort(cam_ae_handle_t *handle, AE_CAL_EXPO *pCalVeryShortExpoApex);
MS_S32 DRV_CAM_AE_SetPlainVeryShortExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainVeryShortExpoTbl, MS_CAM_BOOL bForceReCal);
MS_S32 DRV_CAM_AE_SetManualExpoVeryShort(cam_ae_handle_t *handle, MS_U16 u2FNx10, MS_U32 u4SensorGain, MS_U32 u4ISPGain, MS_U32 u4US);
MS_S32 DRV_CAM_AE_GetPlainVeryShortExpTbl(cam_ae_handle_t *handle, AE_EXPO_TBL *pPlainVeryShortExpoTbl);
MS_S32 DRV_CAM_AE_GetManualExpoVeryShort(cam_ae_handle_t *handle, MS_U16 *u2FNx10, MS_U32 *u4SensorGain, MS_U32 *u4ISPGain, MS_U32 *u4US);
MS_S32 DRV_CAM_AE_GetCurVeryShortExpo(cam_ae_handle_t *handle, MS_U16 *u2FNx10, MS_U32 *u4SensorGain, MS_U32 *u4ISPGain, MS_U32 *u4US);
MS_S32 DRV_CAM_AE_SwitchSmoothExpoVal(cam_ae_handle_t *handle, AE_APEX_EXPO *pCurExpo, AE_EXPOVAL *pExpoVal, AE_EXPO_VALUE *pExpoParam);
MS_S32 DRV_CAM_AE_SetDcgEnhanceMode(cam_ae_handle_t *handle, AE_DCG_ENHANCE_MODE *strParam);
MS_S32 DRV_CAM_AE_SetExpoTableModeParam(cam_ae_handle_t *handle, AE_EXPO_TABLE_MDOE_TYPE_t *strParam);
MS_S32 DRV_CAM_AE_SetFastMode(cam_ae_handle_t *handle, MS_CAM_BOOL *enable);
MS_S32 DRV_CAM_AE_SetLumaWgtWinParam(cam_ae_handle_t *handle, AE_LUMA_WGT_WIN_TYPE_t *strParam);
MS_S32 DRV_CAM_AE_SetStabilizerExParam(cam_ae_handle_t *handle, AE_STABILIZEREX_PARAM *StrStbExParam);
MS_S32 DRV_CAM_AE_SetHdrMLDynamicRatioParam(cam_ae_handle_t *handle, AE_HDR_DYNAMIC_RATIO_MI_PARAM *strParam);
MS_S32 DRV_CAM_AE_SetHdrSMDynamicRatioParam(cam_ae_handle_t *handle, AE_HDR_DYNAMIC_RATIO_MI_PARAM *strParam);
MS_S32 DRV_CAM_AE_GetDcgEnhanceMode(cam_ae_handle_t *handle, AE_DCG_ENHANCE_MODE *strParam);
MS_S32 DRV_CAM_AE_GetExpoTableModeParam(cam_ae_handle_t *handle, AE_EXPO_TABLE_MDOE_TYPE_t *strParam);
MS_S32 DRV_CAM_AE_GetFastMode(cam_ae_handle_t *handle, MS_CAM_BOOL *enable);
MS_S32 DRV_CAM_AE_GetLumaWgtWinParam(cam_ae_handle_t *handle, AE_LUMA_WGT_WIN_TYPE_t *strParam);
MS_S32 DRV_CAM_AE_GetStabilizerExParam(cam_ae_handle_t *handle, AE_STABILIZEREX_PARAM *StrStbExParam);
MS_S32 DRV_CAM_AE_GetHdrMLDynamicRatioParam(cam_ae_handle_t *handle, AE_HDR_DYNAMIC_RATIO_MI_PARAM *strParam);
MS_S32 DRV_CAM_AE_GetHdrSMDynamicRatioParam(cam_ae_handle_t *handle, AE_HDR_DYNAMIC_RATIO_MI_PARAM *strParam);
MS_S32 DRV_CAM_AE_GetHdrDynamicRatioInfo(cam_ae_handle_t *handle, AE_QUERY_HDR_DYNAMIC_RATIO_INFO_TYPE_t *strParamInfo);
MS_S32 DRV_CAM_AE_SetFaceDetectInfo(cam_ae_handle_t *handle, AE_FACE_DETECT_INFO *strFDInfo);
MS_S32 DRV_CAM_AE_SetFaceDetectParam(cam_ae_handle_t *handle, AE_FACE_DETECT_PARAM *strFDParam);
MS_S32 DRV_CAM_AE_GetFaceDetectParam(cam_ae_handle_t *handle, AE_FACE_DETECT_PARAM *strFDParam);
MS_S32 DRV_CAM_AE_SetFaceDetectParamEx(cam_ae_handle_t *handle, AE_FACE_DETECT_PARAM_EX *strFDParam_EX);
MS_S32 DRV_CAM_AE_GetFaceDetectParamEx(cam_ae_handle_t *handle, AE_FACE_DETECT_PARAM_EX *strFDParam_EX);
MS_S32 DRV_CAM_AE_SetFDExInfo(cam_ae_handle_t *handle, AE_FD_EX_INFO_TYPE_t *strFDExInfo);
MS_S32 DRV_CAM_AE_GetFDExInfo(cam_ae_handle_t *handle, AE_FD_EX_INFO_TYPE_t *strFDExInfo);
MS_S32 DRV_CAM_AE_SetFDExParam(cam_ae_handle_t *handle, AE_FD_EX_MI_PARAM *strFDExParam);
MS_S32 DRV_CAM_AE_GetFDExParam(cam_ae_handle_t *handle, AE_FD_EX_MI_PARAM *strFDExParam);
MS_S32 DRV_CAM_AE_SetFDExIIParam(cam_ae_handle_t *handle, AE_FD_EX_II_MI_PARAM *strFDExIIParam);
MS_S32 DRV_CAM_AE_GetFDExIIParam(cam_ae_handle_t *handle, AE_FD_EX_II_MI_PARAM *strFDExIIParam);
MS_S32 DRV_CAM_AE_SetFDExAdvParam(cam_ae_handle_t *handle, AE_FD_EX_ADV_MI_PARAM *strFDExAdvParam);
MS_S32 DRV_CAM_AE_GetFDExAdvParam(cam_ae_handle_t *handle, AE_FD_EX_ADV_MI_PARAM *strFDExAdvParam);
MS_U32 DRV_CAM_AE_GetVeryShortHist(cam_ae_handle_t *handle, MS_U32 *pHist128);
MS_S32 DRV_CAM_AE_GetHdrTypeState(cam_ae_handle_t *handle);
MS_S32 DRV_CAM_AE_GetHdrShareTypeMode(cam_ae_handle_t *handle);
MS_U32 DRV_CAM_AE_UpdateAWBStatis(cam_ae_handle_t *handle);
MS_U32 DRV_CAM_AE_CalHistEntropy(cam_ae_handle_t *handle);
MS_U32 DRV_CAM_AE_UpdateShortExpoTbl(cam_ae_handle_t *handle);

#endif
