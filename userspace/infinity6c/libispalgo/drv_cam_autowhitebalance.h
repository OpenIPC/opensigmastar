#ifndef _DRV_CAM_AUTOWHITEBALANCE_H_
#define _DRV_CAM_AUTOWHITEBALANCE_H_

#include "iq_utility.h"
#include "isp_3a_if.h"
#include "sigma_isp_general.h"

struct __cam_awb_handle_t;

typedef enum
{
    AWB_API_STATE_NORMAL = 0,
    AWB_API_STATE_PAUSE = 1,
} AWB_API_STATE;

typedef enum
{
    AWB_API_MODE_AUTO = 0,
    AWB_API_MODE_MANUAL = 1,
    AWB_API_MODE_CTMANUAL = 2,
} AWB_API_MODE;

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
    AWB_ADV_PRO = 2,
    AWB_ADV_NUM = 3,
} AWB_ADV_MODE;

typedef struct
{
    MS_U16 u2MaxRgain;
    MS_U16 u2MinRgain;
    MS_U16 u2MaxBgain;
    MS_U16 u2MinBgain;
} AWB_CTLIMIT;

struct AWB_PRE_GAIN_
{
    MS_U32 u4Confidence;
    MS_U32 u4FrameCnt;
    MS_U32 u4Rgain;
    MS_U32 u4Bgain;
};

typedef struct AWB_PRE_GAIN_ AWB_PRE_GAIN;

struct AWB_RBGAIN_
{
    MS_U32 u4Rgain;
    MS_U32 u4Bgain;
};

typedef struct AWB_RBGAIN_ AWB_RBGAIN;

typedef enum
{
    AWB_SM_CAL = 0,
    AWB_SM_MANUAL = 1,
    AWB_SM_CTMANUAL = 2,
    AWB_SM_STOP = 3,
    AWB_SM_PAUSE = 4,
    AWB_SM_RESUME = 5,
    AWB_SM_END = 6,
} AWB_SM;

typedef struct
{
    MS_S32 P0_X;
    MS_S32 P0_Y;
    MS_S32 P1_X;
    MS_S32 P1_Y;
    MS_S32 P2_X;
    MS_S32 P2_Y;
    MS_S32 P3_X;
    MS_S32 P3_Y;
} AWB_LIGHT_AREA;

typedef struct
{
    MS_CAM_BOOL bEnable;
    MS_CAM_BOOL bExclude;
    MS_U16 u2LvValue;
} AWB_LIGHT_USER;

typedef struct
{
    MS_U16 u2ColorTemp;
    MS_U16 u2Rgain;
    MS_U16 u2Grgain;
    MS_U16 u2Gbgain;
    MS_U16 u2Bgain;
} AWB_CT_CURVE;

typedef struct
{
    MS_U32 u4Count;
    MS_U32 u4RegionCount;
    MS_U32 u4Weight;
    MS_U32 u4LvWeight;
    MS_U32 u4SumR;
    MS_U32 u4SumG;
    MS_U32 u4SumB;
} AWB_LIGHT_COUNT;

typedef struct
{
    MS_U32 u4Rgain;
    MS_U32 u4Grgain;
    MS_U32 u4Gbgain;
    MS_U32 u4Bgain;
} AWB_ISP_GAIN;

typedef struct
{
    AWB_SM eAwbState;
    AWB_API_STATE eApiState;
    AWB_API_MODE eApiMode;
    MS_U8 uSpeed;
    MS_U8 uConvInThd;
    MS_U8 uConvOutThd;
    AWB_ALG_MODE eAlgType;
    AWB_ADV_MODE eAdvType;
    MS_U8 uRGStrength;
    MS_U8 uBGStrength;
    AWB_CTLIMIT stCTLimit;
    MS_U16 u2LvWeight[10][18];
    MS_U16 u2PreferRRatio[10][18];
    MS_U16 u2PreferBRatio[10][18];
    MS_U16 u2WpWeight[10];
    MS_U32 u4WeightWin[9][9];
} AWB_PARAMS;

typedef struct
{
    MS_U16 u2Rgain;
    MS_U16 u2Grgain;
    MS_U16 u2Gbgain;
    MS_U16 u2Bgain;
} MWB_PARAMS;

typedef struct
{
    MS_U32 u4CT;
} CTMWB_PARAMS;

struct _AWB_WHITE_LT_S
{
    MS_U16 u2WhiteRgain;
    MS_U16 u2WhiteBgain;
    MS_U16 u2LvValue;
    MS_U8 uAreaSize;
    MS_CAM_BOOL bExclude;
};

typedef struct _AWB_WHITE_LT_S ADV_LT_UNIT;

typedef struct
{
    MS_CAM_BOOL bEnable;
    ADV_LT_UNIT stUserArea[4];
} ADV_PARAMS;

typedef struct
{
    MS_U8 uCenterX;
    MS_U8 uCenterY;
    MS_U8 uHalfWidth;
    MS_U8 uHalfHeight;
} RECTANGLE_CENTER;

typedef struct
{
    MS_CAM_BOOL bEnable;
    MS_CAM_BOOL bAreaEnable[8];
    INTP_LUT_IQ stBvWeightTbl[8];
    RECTANGLE_CENTER stAreaParam[8];
} PRO_INCLUDE_PARAMS;

typedef struct
{
    MS_S32 s4BvThdLow;
    MS_S32 s4BvThdHigh;
    MS_U16 u2CountThd;
    MS_U16 u2Count;
} PRO_EXCLUDE_FILTER_PARAMS;

typedef struct
{
    MS_CAM_BOOL bEnable;
    MS_CAM_BOOL bAreaEnable[8];
    PRO_EXCLUDE_FILTER_PARAMS stFilter[8];
    RECTANGLE_CENTER stAreaParam[8];
    INTP_LUT_IQ stBvWeightTbl;
} PRO_EXCLUDE_PARAMS;

typedef struct
{
    AWB_PARAMS Awb;
    MWB_PARAMS Mwb;
    CTMWB_PARAMS CtMwb;
    ADV_PARAMS Adv;
    PRO_INCLUDE_PARAMS Include;
    PRO_EXCLUDE_PARAMS Exclude;
    MS_U16 u2LightStart;
    MS_U16 u2LightEnd;
    AWB_LIGHT_AREA stAwbLightArea[10];
    AWB_LIGHT_AREA stAwbLightAreaHighPreTotal[19];
    AWB_LIGHT_AREA stAwbCaliLightArea[10];
    AWB_LIGHT_AREA stAwbLightUserArea[4];
    AWB_LIGHT_AREA stAwbLightUserProIncludeArea[8];
    AWB_LIGHT_AREA stAwbLightUserProExcludeArea[8];
    AWB_LIGHT_USER stAwbLightUserParam[4];
    AWB_CT_CURVE stAwbCtCurve[10];
    MS_U8 uDbgLevel;
    MS_U16 u2SubSampleX;
    MS_U16 u2SubSampleY;
    MS_U16 u2LumMax;
    MS_U16 u2LumMin;
    MS_U16 u2CountThd;
    MS_U8 uDoFastAWBThr;
    MS_U8 uMixThirdThd;
    MS_U16 u2AwbDefaultGainPercent[10][18];
    MS_U16 u2LowLuxThd;
} AWB_ADJUSTABLE_SETTING;

typedef struct
{
    MS_CAM_BOOL bEnable;
    MS_U16 u2CaliLightNum;
    AWB_RBGAIN sCaliGain[4];
} AWB_CALIDATA;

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

typedef struct
{
    MS_CAM_BOOL bEnable;
    MS_U8 uSensitive;
    MS_U8 uCaliStrength;
    MS_U16 u2CcmForLow[9];
    MS_U16 u2CcmForHigh[9];
} AWB_MULTI_LS_PARAM;

typedef struct
{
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
} AWB_MULTI_LS_INFO;

typedef struct
{
    AWB_MULTI_LS_PARAM sParam;
    AWB_MULTI_LS_INFO sInfo;
    MS_U16 u2AwbDynamicCTWeight[2][10];
    MS_U32 u4ChkWpWeight[10];
    MS_U8 uRefWPInd;
    MS_U8 uRefWPStableCount;
} AWB_MULTI_LS;

typedef struct
{
    MS_CAM_BOOL bEnable;
    MS_S32 s4D2N_BvThd;
    MS_U32 u4N2D_VsbLtScoreThd;
} AWB_DAYNIGHT_DETECTION_PARAM;

typedef struct
{
    MS_CAM_BOOL bNight2Day;
    MS_U32 u4N2D_VsbLtScore;
} AWB_DAYNIGHT_DETECTION_INFO;

typedef struct
{
    AWB_DAYNIGHT_DETECTION_PARAM strParam;
    AWB_DAYNIGHT_DETECTION_INFO strInfo;
} AWB_DAYNIGHT_DETECTION;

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
} AWB_SPECIAL_MODE_TYPE_e;

typedef struct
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
    AWB_SPECIAL_MODE_TYPE_e eMode;
    MS_U16 u2Weight[10];
    MS_U32 u4PreferCT;
    MS_U16 u2PreferRgain;
    MS_U16 u2PreferBgain;
} AWB_SPECIALCASE_CASE_S;

typedef struct
{
    MS_U32 u4CaseNum;
    AWB_SPECIALCASE_CASE_S strCase[4];
} AWB_SPECIALCASE_PARAM;

typedef struct
{
    MS_U32 u4Group1Cnt[4];
    MS_U32 u4Group1CntRatio[4];
    MS_U32 u4Group2Cnt[4];
    MS_U32 u4Group2CntRatio[4];
    MS_U32 u4BvRatio[4];
    MS_U32 u4CaseRatio[4];
    MS_U16 u2CaseWeight[4][10];
    MS_U16 u2SpecialWeight[10];
    MS_U16 u2SpecialRgain[4];
    MS_U16 u2SpecialBgain[4];
} AWB_SPECIALCASE_INFO;

typedef struct
{
    AWB_SPECIALCASE_PARAM strParam;
    AWB_SPECIALCASE_INFO strInfo;
    MS_U32 u4HistCaseRatio[4];
} AWB_SPECIAL;

typedef struct
{
    MS_U32 u4NodeNum;
    MS_S32 s4LutX_BV[4];
    MS_S32 s4LutY_HighThd[4];
    MS_S32 s4LutY_LowThd[4];
} AWB_STATIS_FILTER_PARAM;

typedef struct
{
    AWB_STATIS_FILTER_PARAM strParam;
} AWB_STATIS_FILTER;

struct AWB_VERSION_INFO_TYPE_s
{
    MS_U32 u4ReleaseDate;
    MS_U32 u4ReportID;
    MS_U8 uMajor;
    MS_U8 uMinor;
    MS_U8 uTestVer;
    MS_U8 uReserve;
};

typedef struct AWB_VERSION_INFO_TYPE_s AWB_VERSION_INFO_TYPE_t;

typedef enum
{
    AWB_STATIS_LONG = 0,
    AWB_STATIS_SHORT = 1,
    AWB_STATIS_END = 2,
} AWB_STATIS_SOURCE;

typedef struct
{
    MS_U32 u4NodeNum;
    MS_S32 s4LutX_BV[4];
    MS_S32 s4LutY_SfLvl[4];
    MS_S32 s4LutY_TfLvl[4];
} AWB_STATIS_NR_PARAM;

typedef struct
{
    AWB_STATIS_NR_PARAM strParam;
    MS_U8 uXStep;
    MS_U8 uYStep;
    MS_U8 uCurSfLvl;
    MS_U8 uCurTfLvl;
} AWB_STATIS_NR;

typedef struct
{
    MS_U32 u4IncludeCnt[8];
    MS_U32 u4ExcludeCnt[10];
    MS_U32 u4ExcludeAllCnt[10];
    MS_U32 u4IncludeRgain;
    MS_U32 u4IncludeBgain;
    MS_U32 u4ExcludeRgain;
    MS_U32 u4ExcludeBgain;
    MS_U32 u4ExcludeAllRgain;
    MS_U32 u4ExcludeAllBgain;
    MS_U8 uIncludeFirstLSInd;
    MS_U8 uIncludeBvRatio;
    MS_U8 uExcludeBvRatio;
} AWB_PROATTR_INFO;

typedef enum
{
    AWB_BLOCK_ALL,
    AWB_BLOCK_USER_AREA,
    AWB_BLOCK_SKIP,
} AWB_BLOCK_USE;

typedef MS_S32 (*AWB_SetApiState)(struct __cam_awb_handle_t *, AWB_API_STATE);

typedef MS_S32 (*AWB_GetApiState)(struct __cam_awb_handle_t *, AWB_API_STATE *);

typedef MS_S32 (*AWB_SetApiMode)(struct __cam_awb_handle_t *, AWB_API_MODE);

typedef MS_S32 (*AWB_GetApiMode)(struct __cam_awb_handle_t *, AWB_API_MODE *);

typedef MS_S32 (*AWB_SetMwbAttr)(struct __cam_awb_handle_t *, MWB_PARAMS *);

typedef MS_S32 (*AWB_GetMwbAttr)(struct __cam_awb_handle_t *, MWB_PARAMS *);

typedef MS_S32 (*AWB_SetConvergeSpeed)(struct __cam_awb_handle_t *, MS_U8);

typedef MS_S32 (*AWB_GetConvergeSpeed)(struct __cam_awb_handle_t *, MS_U8 *);

typedef MS_S32 (*AWB_SetConvergeThd)(struct __cam_awb_handle_t *, MS_U8, MS_U8);

typedef MS_S32 (*AWB_GetConvergeThd)(struct __cam_awb_handle_t *, MS_U8 *, MS_U8 *);

typedef MS_S32 (*AWB_SetAwbAlgMode)(struct __cam_awb_handle_t *, AWB_ALG_MODE);

typedef MS_S32 (*AWB_GetAwbAlgMode)(struct __cam_awb_handle_t *, MS_U16 *);

typedef MS_S32 (*AWB_SetAwbAdvMode)(struct __cam_awb_handle_t *, MS_U16);

typedef MS_S32 (*AWB_GetAwbAdvMode)(struct __cam_awb_handle_t *, MS_U16 *);

typedef MS_S32 (*AWB_SetGainStrength)(struct __cam_awb_handle_t *, MS_U8, MS_U8);

typedef MS_S32 (*AWB_GetGainStrength)(struct __cam_awb_handle_t *, MS_U8 *, MS_U8 *);

typedef MS_S32 (*AWB_SetCtLimit)(struct __cam_awb_handle_t *, AWB_CTLIMIT);

typedef MS_S32 (*AWB_GetCtLimit)(struct __cam_awb_handle_t *, AWB_CTLIMIT *);

typedef MS_S32 (*AWB_SetLvColorTempWeight)(struct __cam_awb_handle_t *, MS_U16, MS_U16 *);

typedef MS_S32 (*AWB_GetLvColorTempWeight)(struct __cam_awb_handle_t *, MS_U16, MS_U16 *);

typedef MS_S32 (*AWB_SetPreferRRatio)(struct __cam_awb_handle_t *, MS_U16, MS_U16 *);

typedef MS_S32 (*AWB_GetPreferRRatio)(struct __cam_awb_handle_t *, MS_U16, MS_U16 *);

typedef MS_S32 (*AWB_SetPreferBRatio)(struct __cam_awb_handle_t *, MS_U16, MS_U16 *);

typedef MS_S32 (*AWB_GetPreferBRatio)(struct __cam_awb_handle_t *, MS_U16, MS_U16 *);

typedef MS_S32 (*AWB_SetWpWeight)(struct __cam_awb_handle_t *, MS_U16 *);

typedef MS_S32 (*AWB_GetWpWeight)(struct __cam_awb_handle_t *, MS_U16 *);

typedef MS_S32 (*AWB_SetWeightWin)(struct __cam_awb_handle_t *, MS_U32 *);

typedef MS_S32 (*AWB_GetWeightWin)(struct __cam_awb_handle_t *, MS_U32 *);

typedef MS_S32 (*AWB_SetUserExtraArea)(struct __cam_awb_handle_t *, ADV_PARAMS);

typedef MS_S32 (*AWB_GetUserExtraArea)(struct __cam_awb_handle_t *, ADV_PARAMS *);

typedef MS_S32 (*AWB_SetCTMwb)(struct __cam_awb_handle_t *, CTMWB_PARAMS *);

typedef MS_S32 (*AWB_GetCTMwb)(struct __cam_awb_handle_t *, CTMWB_PARAMS *);

typedef MS_S32 (*AWB_SetDayNightDetectionParam)(struct __cam_awb_handle_t *, AWB_DAYNIGHT_DETECTION_PARAM *);

typedef MS_S32 (*AWB_GetDayNightDetectionParam)(struct __cam_awb_handle_t *, AWB_DAYNIGHT_DETECTION_PARAM *);

typedef MS_S32 (*AWB_SetGoldenLightArea)(struct __cam_awb_handle_t *, AWB_CT_CALIB_S *);

typedef MS_S32 (*AWB_GetGoldenLightArea)(struct __cam_awb_handle_t *, AWB_CT_CALIB_S *);

typedef MS_S32 (*AWB_GetCurLightArea)(struct __cam_awb_handle_t *, AWB_CT_PARAMS_S *);

typedef MS_S32 (*AWB_GetCTStatistics)(struct __cam_awb_handle_t *, MS_U16 *, MS_U16 *, MS_U16 *, MS_U16 *);

typedef enum
{
    AWB_FWST_KEEP,
    AWB_FWST_MIX_PREFERGAIN,
    AWB_FWST_MIX_GRAYWORLD,
} AWB_FWST_ALG_TYPE;

typedef struct
{
    AWB_FWST_ALG_TYPE eAlgType;
    MS_U32 u4CntThd;
    MS_U32 u4SmoothWidth;
    MS_U32 u4PreferCT;
} AWB_FWST_STRATEGY_PARAM;

typedef struct
{
    AWB_FWST_STRATEGY_PARAM strParam;
    MS_U32 u4EffectCount;
} AWB_FWST_STRATEGY;

typedef MS_S32 (*AWB_SetFWST_Strategy)(struct __cam_awb_handle_t *, AWB_FWST_STRATEGY_PARAM *);

typedef MS_S32 (*AWB_GetFWST_Strategy)(struct __cam_awb_handle_t *, AWB_FWST_STRATEGY_PARAM *);

#ifdef ISPALGO_IFADO
typedef struct
{
    MI_ISP_AWB_FdAwbParam_t strParam;
    MI_ISP_AWB_FdAwbInfoType_t strInfo;
    MS_U16 u2UnStbCnt;
} AWB_FACE;

typedef struct
{
    MI_ISP_AWB_AIAwbStatisType_t strStatis;
    MI_ISP_AWB_AIAwbAdjType_t strAdj;
    MI_ISP_AWB_AIAwbInfoType_t strInfo;
} AWB_AIAWB;

typedef MS_S32 (*AWB_SetFdInfo)(struct __cam_awb_handle_t *, MI_ISP_AWB_FdInfoType_t *);

typedef MS_S32 (*AWB_SetFdAwbParam)(struct __cam_awb_handle_t *, MI_ISP_AWB_FdAwbParam_t *);

typedef MS_S32 (*AWB_GetFdAwbParam)(struct __cam_awb_handle_t *, MI_ISP_AWB_FdAwbParam_t *);

typedef MS_S32 (*AWB_GetFdAwbInfo)(struct __cam_awb_handle_t *, MI_ISP_AWB_FdAwbInfoType_t *);

typedef MS_S32 (*AWB_SetAIAwbStatis)(struct __cam_awb_handle_t *, MI_ISP_AWB_AIAwbStatisType_t *);

typedef MS_S32 (*AWB_SetAIAwbAdj)(struct __cam_awb_handle_t *, MI_ISP_AWB_AIAwbAdjType_t *);

typedef MS_S32 (*AWB_GetAIAwbAdj)(struct __cam_awb_handle_t *, MI_ISP_AWB_AIAwbAdjType_t *);

typedef MS_S32 (*AWB_GetAIAwbInfo)(struct __cam_awb_handle_t *, MI_ISP_AWB_AIAwbInfoType_t *);
#endif

typedef MS_S32 (*AWB_SetRunPeriod)(struct __cam_awb_handle_t *, MS_U8);

typedef MS_S32 (*AWB_GetRunPeriod)(struct __cam_awb_handle_t *, MS_U8 *);

typedef MS_S32 (*AWB_SetStabilizer)(struct __cam_awb_handle_t *, AWB_STABILIZER_PARAM *);

typedef MS_S32 (*AWB_GetStabilizer)(struct __cam_awb_handle_t *, AWB_STABILIZER_PARAM *);

typedef MS_S32 (*AWB_SetSpecialCase)(struct __cam_awb_handle_t *, AWB_SPECIALCASE_PARAM *);

typedef MS_S32 (*AWB_GetSpecialCase)(struct __cam_awb_handle_t *, AWB_SPECIALCASE_PARAM *);

typedef MS_S32 (*AWB_GetSpecialCaseInfo)(struct __cam_awb_handle_t *, AWB_SPECIALCASE_INFO *);

typedef MS_S32 (*AWB_SetStatisFilter)(struct __cam_awb_handle_t *, AWB_STATIS_FILTER_PARAM *);

typedef MS_S32 (*AWB_GetStatisFilter)(struct __cam_awb_handle_t *, AWB_STATIS_FILTER_PARAM *);

typedef MS_S32 (*AWB_SetStatisNr)(struct __cam_awb_handle_t *, AWB_STATIS_NR_PARAM *);

typedef MS_S32 (*AWB_GetStatisNr)(struct __cam_awb_handle_t *, AWB_STATIS_NR_PARAM *);

typedef MS_S32 (*AWB_SetUserProIncludeParam)(struct __cam_awb_handle_t *, PRO_INCLUDE_PARAMS *);

typedef MS_S32 (*AWB_GetUserProIncludeParam)(struct __cam_awb_handle_t *, PRO_INCLUDE_PARAMS *);

typedef MS_S32 (*AWB_SetUserProExcludeParam)(struct __cam_awb_handle_t *, PRO_EXCLUDE_PARAMS *);

typedef MS_S32 (*AWB_GetUserProExcludeParam)(struct __cam_awb_handle_t *, PRO_EXCLUDE_PARAMS *);

typedef MS_S32 (*AWB_SetUserProArea)(struct __cam_awb_handle_t *, RECTANGLE_CENTER *, MS_U8, MS_CAM_BOOL);

typedef MS_S32 (*AWB_GetProAttrInfo)(struct __cam_awb_handle_t *, AWB_PROATTR_INFO *);

typedef MS_S32 (*AWB_ApplyUnitCalibration)(struct __cam_awb_handle_t *, AWB_UNIT_CALIB_ATTR_S *);

typedef MS_S32 (*AWB_GetVersionInfo)(struct __cam_awb_handle_t *, AWB_VERSION_INFO_TYPE_t *);

typedef MS_S32 (*AWB_GetStatisLong)(struct __cam_awb_handle_t *, IspAwbStatis_t *);

typedef MS_S32 (*AWB_GetStatisShort)(struct __cam_awb_handle_t *, IspAwbStatis_t *);

struct __cam_awb_handle_t
{
    AWB_SetApiState pAWB_SetApiState;
    AWB_GetApiState pAWB_GetApiState;
    AWB_SetApiMode pAWB_SetApiMode;
    AWB_GetApiMode pAWB_GetApiMode;
    AWB_SetMwbAttr pAWB_SetMwbAttr;
    AWB_GetMwbAttr pAWB_GetMwbAttr;
    AWB_SetConvergeSpeed pAWB_SetConvergeSpeed;
    AWB_GetConvergeSpeed pAWB_GetConvergeSpeed;
    AWB_SetConvergeThd pAWB_SetConvergeThd;
    AWB_GetConvergeThd pAWB_GetConvergeThd;
    AWB_SetAwbAlgMode pAWB_SetAwbAlgMode;
    AWB_GetAwbAlgMode pAWB_GetAwbAlgMode;
    AWB_SetAwbAdvMode pAWB_SetAwbAdvMode;
    AWB_GetAwbAdvMode pAWB_GetAwbAdvMode;
    AWB_SetGainStrength pAWB_SetGainStrength;
    AWB_GetGainStrength pAWB_GetGainStrength;
    AWB_SetCtLimit pAWB_SetCtLimit;
    AWB_GetCtLimit pAWB_GetCtLimit;
    AWB_SetLvColorTempWeight pAWB_SetLvColorTempWeight;
    AWB_GetLvColorTempWeight pAWB_GetLvColorTempWeight;
    AWB_SetPreferRRatio pAWB_SetPreferRRatio;
    AWB_GetPreferRRatio pAWB_GetPreferRRatio;
    AWB_SetPreferBRatio pAWB_SetPreferBRatio;
    AWB_GetPreferBRatio pAWB_GetPreferBRatio;
    AWB_SetWpWeight pAWB_SetWpWeight;
    AWB_GetWpWeight pAWB_GetWpWeight;
    AWB_SetWeightWin pAWB_SetWeightWin;
    AWB_GetWeightWin pAWB_GetWeightWin;
    AWB_SetUserExtraArea pAWB_SetUserExtraArea;
    AWB_GetUserExtraArea pAWB_GetUserExtraArea;
    AWB_SetCTMwb pAWB_SetCTMwb;
    AWB_GetCTMwb pAWB_GetCTMwb;
    AWB_SetDayNightDetectionParam pAWB_SetDayNightDetectionParam;
    AWB_GetDayNightDetectionParam pAWB_GetDayNightDetectionParam;
    AWB_SetGoldenLightArea pAWB_SetGoldenLightArea;
    AWB_GetGoldenLightArea pAWB_GetGoldenLightArea;
    AWB_GetCurLightArea pAWB_GetCurLightArea;
    AWB_SetStabilizer pAWB_SetStabilizer;
#ifdef ISPALGO_IFADO
    AWB_SetFWST_Strategy pAWB_SetFWST_Strategy;
    AWB_GetFWST_Strategy pAWB_GetFWST_Strategy;
    AWB_SetFdInfo pAWB_SetFdInfo;
    AWB_SetFdAwbParam pAWB_SetFdAwbParam;
    AWB_GetFdAwbParam pAWB_GetFdAwbParam;
    AWB_GetFdAwbInfo pAWB_GetFdAwbInfo;
    AWB_SetAIAwbStatis pAWB_SetAIAwbStatis;
    AWB_SetAIAwbAdj pAWB_SetAIAwbAdj;
    AWB_GetAIAwbAdj pAWB_GetAIAwbAdj;
    AWB_GetAIAwbInfo pAWB_GetAIAwbInfo;
    AWB_SetRunPeriod pAWB_SetRunPeriod;
    AWB_GetRunPeriod pAWB_GetRunPeriod;
#endif
    AWB_GetStabilizer pAWB_GetStabilizer;
    AWB_GetStatisLong pAWB_GetStatisLong;
    AWB_GetStatisShort pAWB_GetStatisShort;
    AWB_SetSpecialCase pAWB_SetSpecialCase;
    AWB_GetSpecialCase pAWB_GetSpecialCase;
    AWB_GetSpecialCaseInfo pAWB_GetSpecialCaseInfo;
    AWB_SetStatisFilter pAWB_SetStatisFilter;
    AWB_GetStatisFilter pAWB_GetStatisFilter;
    AWB_SetStatisNr pAWB_SetStatisNr;
    AWB_GetStatisNr pAWB_GetStatisNr;
    AWB_SetUserProIncludeParam pAWB_SetUserProIncludeParam;
    AWB_GetUserProIncludeParam pAWB_GetUserProIncludeParam;
    AWB_SetUserProExcludeParam pAWB_SetUserProExcludeParam;
    AWB_GetUserProExcludeParam pAWB_GetUserProExcludeParam;
    AWB_SetUserProArea pAWB_SetUserProArea;
    AWB_GetProAttrInfo pAWB_GetProAttrInfo;
    AWB_ApplyUnitCalibration pAWB_ApplyUnitCalibration;
    AWB_GetCTStatistics pAWB_GetCTStatistics;
    AWB_GetVersionInfo pAWB_GetVersionInfo;
    MS_U32 (*release)(struct __cam_awb_handle_t *);
    AwbInput_t *AwbInputParameter;
    AwbOutput_t *AwbOutputParameter;
    MS_CAM_BOOL bAwbInitSatis;
    IspAwbStatis_t AwbStatisLong __attribute__((aligned(16)));
    IspAwbStatis_t AwbStatisShort __attribute__((aligned(16)));
    MS_U32 u4LvValue;
    MS_CAM_BOOL bDoInitFrameCnt;
    MS_U32 u4InitFrameCnt;
    MS_U32 u4SyncFrameCnt;
    MS_U16 u2PreColorTemp;
    MS_U16 u2ColorTemp;
    AWB_LIGHT_COUNT sTotalCount;
    AWB_LIGHT_COUNT sLightCount[10];
    AWB_LIGHT_COUNT sLightCountHighPre[19];
    AWB_LIGHT_COUNT sUserCount[4];
    AWB_LIGHT_COUNT sUserProCount[8];
    AWB_LIGHT_COUNT sLightFullWeightCount[10];
    AWB_LIGHT_COUNT sGrayWorldCount;
    AWB_ISP_GAIN sCurGain;
    AWB_ISP_GAIN sApplyGain;
    MS_U32 u4EffectTotalCount;
    MS_U8 uLightFirst;
    MS_U8 uLightSecond;
    MS_U8 uLightThird;
    MS_U8 uLightFullWeightFirst;
    MS_U8 uLightFullWeightSecond;
    MS_U8 uLightFullWeightThird;
    MS_U8 uUserLightFirst;
    MS_U8 uUserProLightFirst;
    AWB_PRE_GAIN sPreGain[8];
    AWB_RBGAIN sLightGain[10];
    MS_U8 IsStable;
    MS_U8 IsFirstStable;
    MS_U8 uGainStableCount;
    AWB_ISP_GAIN sInitGain;
    MS_CAM_BOOL bForceUpdate;
    INTP_LUT sAngleLut;
    MS_S32 s4PreCurYx10;
    AWB_LIGHT_AREA *pLightArea;
    AWB_ADJUSTABLE_SETTING AwbParam;
    AWB_CALIDATA sCaliData;
    AWB_MULTI_LS sMultiLS;
    AWB_DAYNIGHT_DETECTION sDNDetection;
    AWB_STABILIZER sStabilizer;
#ifdef ISPALGO_IFADO
    AWB_FWST_STRATEGY sFWST;
    MS_U8 uRunPeriod;
    AWB_FACE sFace;
    AWB_AIAWB sAIAwb;
#endif
    AWB_SPECIAL sSpecial;
    AWB_PROATTR_INFO sProInfo;
    AWB_STATIS_FILTER sStatisFilter;
    AWB_STATIS_NR sStatisNr;
    AWB_ISP_GAIN sCurIspGain;
    AWB_VERSION_INFO_TYPE_t strAwbVerInfo;
    ISP_DBGBUF_HANDLE isp_dbg_buf_handle;
} __attribute__((aligned(16)));

typedef struct __cam_awb_handle_t cam_awb_handle_t;

#endif
