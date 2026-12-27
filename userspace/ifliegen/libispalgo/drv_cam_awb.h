#ifndef _DRV_CAM_AWB_H_
#define _DRV_CAM_AWB_H_

typedef struct DRV_CAM_AWB_Handle_s cam_awb_handle_t;

#include "iq_utility.h"
#include "isp_3a_if.h"
#include "ispalgo_types.h"
#include "sgs_isp_general.h"

typedef enum
{
    E_AWB_API_STATE_NORMAL = 0,
    E_AWB_API_STATE_PAUSE = 1,
} AWB_API_STATE;

typedef enum
{
    E_AWB_API_MODE_AUTO = 0,
    E_AWB_API_MODE_MANUAL = 1,
    E_AWB_API_MODE_CTMANUAL = 2,
} AWB_API_MODE;

typedef enum
{
    E_AWB_ALG_GRAYWORLD = 0,
    E_AWB_ALG_NORMAL = 1,
    E_AWB_ALG_BALANCE = 2,
    E_AWB_ALG_FOCUS = 3,
    E_AWB_ALG_NUM = 4,
} AWB_ALG_MODE;

typedef enum
{
    E_AWB_ADV_DEFAULT = 0,
    E_AWB_ADV_ADVANCE = 1,
    E_AWB_ADV_PRO = 2,
    E_AWB_ADV_NUM = 3,
} AWB_ADV_MODE;

typedef struct
{
    MS_U16 u2MaxRgain;
    MS_U16 u2MinRgain;
    MS_U16 u2MaxBgain;
    MS_U16 u2MinBgain;
} AWB_CTLIMIT;

typedef struct
{
    MS_U32 u4Confidence;
    MS_U32 u4FrameCnt;
    MS_U32 u4Rgain;
    MS_U32 u4Bgain;
} AWB_PRE_GAIN;

typedef struct
{
    MS_U32 u4Rgain;
    MS_U32 u4Bgain;
} AWB_RBGAIN;

typedef enum
{
    E_AWB_SM_CAL = 0,
    E_AWB_SM_MANUAL = 1,
    E_AWB_SM_CTMANUAL = 2,
    E_AWB_SM_STOP = 3,
    E_AWB_SM_PAUSE = 4,
    E_AWB_SM_RESUME = 5,
    E_AWB_SM_END = 6,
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

typedef struct
{
    MS_U16 u2WhiteRgain;
    MS_U16 u2WhiteBgain;
    MS_U16 u2LvValue;
    MS_U8 uAreaSize;
    MS_CAM_BOOL bExclude;
} ADV_LT_UNIT;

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
    MS_BOOL bEffective;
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
    AWB_LIGHT_USER stAwbLightUserParam[4];
    AWB_LIGHT_AREA stAwbLightUserProIncludeArea[8];
    AWB_LIGHT_AREA stAwbLightUserProExcludeArea[8];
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
    MS_U16 u2StatisBlkValidX;
    MS_U16 u2StatisBlkValidY;
    MS_U16 u2StatisBlkValidLowLuxX;
    MS_U16 u2StatisBlkValidLowLuxY;
} AWB_ADJUSTABLE_SETTING;

typedef struct
{
    MS_CAM_BOOL bEnable;
    MS_U16 u2CaliLightNum;
    AWB_RBGAIN sCaliGain[4];
} AWB_CALIDATA;

typedef struct
{
    MS_U16 u2StartIdx;
    MS_U16 u2EndIdx;
    MS_U16 u2CtParams[40];
} AWB_CT_CALIB_S;

typedef struct
{
    MS_U16 u2CtParams[40];
} AWB_CT_PARAMS_S;

typedef struct
{
    MS_U16 u2HighRg;
    MS_U16 u2HighBg;
    MS_U16 u2LowRg;
    MS_U16 u2LowBg;
} AWB_UNIT_CALIB_GAIN_S;

typedef struct
{
    MS_U32 u4HighCT;
    MS_U32 u4LowCT;
    MS_U32 u4CaliNum;
    AWB_UNIT_CALIB_GAIN_S sGolden;
    AWB_UNIT_CALIB_GAIN_S sModule;
} AWB_UNIT_CALIB_ATTR_S;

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
    E_AWB_SPECIAL_WEIGHTCTRL = 0,
    E_AWB_SPECIAL_PREFER_CT = 1,
    E_AWB_SPECIAL_PREFER_GAIN = 2,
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

typedef struct
{
    MS_U32 u4ReleaseDate;
    MS_U32 u4ReportID;
    MS_U8 uMajor;
    MS_U8 uMinor;
    MS_U8 uTestVer;
    MS_U8 uReserve;
} AWB_VERSION_INFO_TYPE_t;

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
    MS_U32 u4R[28];
    MS_U32 u4G[28];
    MS_U32 u4B[28];
} AWB_AIAWB_STATIS;

typedef struct
{
    MS_U32 u4NodeNum;
    MS_S32 s4LutX_BV[16];
    MS_S32 s4LutY_AIAwbWeight[16];
} AWB_AIAWB_ADJ_PARAM;

typedef struct
{
    MS_U16 u2CurWeight;
    MS_U16 u2NormalRgain;
    MS_U16 u2NormalGgain;
    MS_U16 u2NormalBgain;
    MS_U16 u2AIRgain;
    MS_U16 u2AIGgain;
    MS_U16 u2AIBgain;
} AWB_AIAWB_INFO;

typedef struct
{
    AWB_AIAWB_ADJ_PARAM strParam;
    AWB_AIAWB_INFO strInfo;
    AWB_AIAWB_STATIS strStatis;
    MS_CAM_BOOL bStatisUpdate;
} AWB_AIAWB;

typedef struct
{
    MS_U16 u16MinX;
    MS_U16 u16MinY;
    MS_U16 u16MaxX;
    MS_U16 u16MaxY;
    MS_U8 u8Brightness;
    MS_U16 u32Area;
} AWB_FDCOR_PARAM_t;

typedef struct
{
    MI_U16 u2FDNum;
    AWB_FDCOR_PARAM_t stFDCor[4];
} AWB_FACE_DETECT_INFO;

typedef enum
{
    E_FDAWB_REFER_TO_SKIN = 0,
    E_FDAWB_ASSIGN_SKIN_COLOR = 1,
} AWB_FDAWB_MODE;

typedef struct
{
    MS_CAM_BOOL bEnable;
    AWB_FDAWB_MODE eMode;
    MS_U16 u16SkinAreaNum;
    MS_U16 u16SkinAreaCntThd;
    MS_U16 u16SkinAreaCT[8];
    MS_U8 u8SkinAreaCenterX[8];
    MS_U8 u8SkinAreaCenterY[8];
    MS_U8 u8SkinAreaRadius[8];
    MS_U8 u8SkinAreaSkipRadius[8];
    MS_U16 u16UnStbCntThd;
    MS_U8 u8GrayNum[8];
    MS_U8 u8GrayCenterX[8][10];
    MS_U8 u8GrayCenterY[8][10];
    MS_U8 u8GrayRadius[8][10];
    MI_U8 u8AssignSkinX[8];
    MI_U8 u8AssignSkinY[8];
    MS_CAM_BOOL bFwstWbFromSkin;
} AWB_FDAWB_PARAM;

typedef struct
{
    MS_U8 u8FaceNum;
    MS_U8 u8FaceCor[4];
    MS_CAM_BOOL bEffective;
    MS_U32 u32EffectiveCnt;
    MS_U32 u32FaceAvgX;
    MS_U32 u32FaceAvgY;
    MS_U16 u16FaceSkinInd;
    MS_U32 u32FaceTarRgain;
    MS_U32 u32FaceTarBgain;
} AWB_FDAWB_INFO;

typedef struct
{
    MS_U16 u16UpCnt;
    MS_U32 u32UpSumR;
    MS_U32 u32UpSumG;
    MS_U32 u32UpSumB;
    MS_U16 u16DownCnt;
    MS_U32 u32DownSumR;
    MS_U32 u32DownSumG;
    MS_U32 u32DownSumB;
    MS_U16 u16FaceSkinInd;
} AWB_FDAWB_TEMP;

typedef struct
{
    AWB_FDAWB_PARAM strParam;
    AWB_FDAWB_INFO strInfo;
    AWB_FDAWB_TEMP strTmp;
    MS_U16 u16UnStableCnt;
} AWB_FDAWB;

typedef enum
{
    E_AWB_FWST_KEEP = 0,
    E_AWB_FWST_MIX_PREFERGAIN = 1,
    E_AWB_FWST_MIX_GRAYWORLD = 2,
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
    MS_U32 u4EffectCount;
} AWB_FWST_STRATEGY_INFO;

typedef struct
{
    AWB_FWST_STRATEGY_PARAM strParam;
    AWB_FWST_STRATEGY_INFO strInfo;
} AWB_FWST_STRATEGY;

typedef struct
{
    MS_U8 uPeriod;
} AWB_RUN_PERIOD;

typedef enum
{
    E_AWB_STATIS_LONG = 0,
    E_AWB_STATIS_SHORT = 1,
    E_AWB_STATIS_BOTH = 2,
} AWB_STATIS_SELECT_MODE;

typedef struct
{
    AWB_STATIS_SELECT_MODE eMode;
} AWB_STATIS_SELECT_PARAM;

typedef struct
{
    AWB_STATIS_SELECT_PARAM strParam;
} AWB_STATIS_SELECT;

typedef struct
{
    MS_CAM_BOOL bIsStatisEnough;
} AWB_STATIS_INFO;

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

typedef MS_S32 (*AWB_SET_API_STATE)(struct DRV_CAM_AWB_Handle_s *, AWB_API_STATE);

typedef MS_S32 (*AWB_GET_API_STATE)(struct DRV_CAM_AWB_Handle_s *, AWB_API_STATE *);

typedef MS_S32 (*AWB_SET_API_MODE)(struct DRV_CAM_AWB_Handle_s *, AWB_API_MODE);

typedef MS_S32 (*AWB_GET_API_MODE)(struct DRV_CAM_AWB_Handle_s *, AWB_API_MODE *);

typedef MS_S32 (*AWB_SET_MWB_ATTR)(struct DRV_CAM_AWB_Handle_s *, MWB_PARAMS *);

typedef MS_S32 (*AWB_GET_MWB_ATTR)(struct DRV_CAM_AWB_Handle_s *, MWB_PARAMS *);

typedef MS_S32 (*AWB_SET_CONVERGE_SPEED)(struct DRV_CAM_AWB_Handle_s *, MS_U8);

typedef MS_S32 (*AWB_GET_CONVERGE_SPEED)(struct DRV_CAM_AWB_Handle_s *, MS_U8 *);

typedef MS_S32 (*AWB_SET_CONVERGE_THD)(struct DRV_CAM_AWB_Handle_s *, MS_U8, MS_U8);

typedef MS_S32 (*AWB_GET_CONVERGE_THD)(struct DRV_CAM_AWB_Handle_s *, MS_U8 *, MS_U8 *);

typedef MS_S32 (*AWB_SET_AWB_ALG_MODE)(struct DRV_CAM_AWB_Handle_s *, AWB_ALG_MODE);

typedef MS_S32 (*AWB_GET_AWB_ALG_MODE)(struct DRV_CAM_AWB_Handle_s *, MS_U16 *);

typedef MS_S32 (*AWB_SET_AWB_ADV_MODE)(struct DRV_CAM_AWB_Handle_s *, MS_U16);

typedef MS_S32 (*AWB_GET_AWB_ADV_MODE)(struct DRV_CAM_AWB_Handle_s *, MS_U16 *);

typedef MS_S32 (*AWB_SET_GAIN_STRENGTH)(struct DRV_CAM_AWB_Handle_s *, MS_U8, MS_U8);

typedef MS_S32 (*AWB_GET_GAIN_STRENGTH)(struct DRV_CAM_AWB_Handle_s *, MS_U8 *, MS_U8 *);

typedef MS_S32 (*AWB_SET_CT_LIMIT)(struct DRV_CAM_AWB_Handle_s *, AWB_CTLIMIT);

typedef MS_S32 (*AWB_GET_CT_LIMIT)(struct DRV_CAM_AWB_Handle_s *, AWB_CTLIMIT *);

typedef MS_S32 (*AWB_SET_LV_COLOR_TEMP_WEIGHT)(struct DRV_CAM_AWB_Handle_s *, MS_U16, MS_U16 *);

typedef MS_S32 (*AWB_GET_LV_COLOR_TEMP_WEIGHT)(struct DRV_CAM_AWB_Handle_s *, MS_U16, MS_U16 *);

typedef MS_S32 (*AWB_SET_PREFER_R_RATIO)(struct DRV_CAM_AWB_Handle_s *, MS_U16, MS_U16 *);

typedef MS_S32 (*AWB_GET_PREFER_R_RATIO)(struct DRV_CAM_AWB_Handle_s *, MS_U16, MS_U16 *);

typedef MS_S32 (*AWB_SET_PREFER_B_RATIO)(struct DRV_CAM_AWB_Handle_s *, MS_U16, MS_U16 *);

typedef MS_S32 (*AWB_GET_PREFER_B_RATIO)(struct DRV_CAM_AWB_Handle_s *, MS_U16, MS_U16 *);

typedef MS_S32 (*AWB_SET_WP_WEIGHT)(struct DRV_CAM_AWB_Handle_s *, MS_U16 *);

typedef MS_S32 (*AWB_GET_WP_WEIGHT)(struct DRV_CAM_AWB_Handle_s *, MS_U16 *);

typedef MS_S32 (*AWB_SET_WEIGHT_WIN)(struct DRV_CAM_AWB_Handle_s *, MS_U32 *);

typedef MS_S32 (*AWB_GET_WEIGHT_WIN)(struct DRV_CAM_AWB_Handle_s *, MS_U32 *);

typedef MS_S32 (*AWB_SET_USER_EXTRA_AREA)(struct DRV_CAM_AWB_Handle_s *, ADV_PARAMS);

typedef MS_S32 (*AWB_GET_USER_EXTRA_AREA)(struct DRV_CAM_AWB_Handle_s *, ADV_PARAMS *);

typedef MS_S32 (*AWB_SET_CT_MWB)(struct DRV_CAM_AWB_Handle_s *, CTMWB_PARAMS *);

typedef MS_S32 (*AWB_GET_CT_MWB)(struct DRV_CAM_AWB_Handle_s *, CTMWB_PARAMS *);

typedef MS_S32 (*AWB_SET_DAY_NIGHT_DETECTION_PARAM)(struct DRV_CAM_AWB_Handle_s *, AWB_DAYNIGHT_DETECTION_PARAM *);

typedef MS_S32 (*AWB_GET_DAY_NIGHT_DETECTION_PARAM)(struct DRV_CAM_AWB_Handle_s *, AWB_DAYNIGHT_DETECTION_PARAM *);

typedef MS_S32 (*AWB_SET_GOLDEN_LIGHT_AREA)(struct DRV_CAM_AWB_Handle_s *, AWB_CT_CALIB_S *);

typedef MS_S32 (*AWB_GET_GOLDEN_LIGHT_AREA)(struct DRV_CAM_AWB_Handle_s *, AWB_CT_CALIB_S *);

typedef MS_S32 (*AWB_GET_CUR_LIGHT_AREA)(struct DRV_CAM_AWB_Handle_s *, AWB_CT_PARAMS_S *);

typedef MS_S32 (*AWB_GET_CT_STATISTICS)(struct DRV_CAM_AWB_Handle_s *, MS_U16 *, MS_U16 *, MS_U16 *, MS_U16 *);

typedef MS_S32 (*AWB_SET_STABILIZER)(struct DRV_CAM_AWB_Handle_s *, AWB_STABILIZER_PARAM *);

typedef MS_S32 (*AWB_GET_STABILIZER)(struct DRV_CAM_AWB_Handle_s *, AWB_STABILIZER_PARAM *);

typedef MS_S32 (*AWB_SET_SPECIAL_CASE)(struct DRV_CAM_AWB_Handle_s *, AWB_SPECIALCASE_PARAM *);

typedef MS_S32 (*AWB_GET_SPECIAL_CASE)(struct DRV_CAM_AWB_Handle_s *, AWB_SPECIALCASE_PARAM *);

typedef MS_S32 (*AWB_GET_SPECIAL_CASE_INFO)(struct DRV_CAM_AWB_Handle_s *, AWB_SPECIALCASE_INFO *);

typedef MS_S32 (*AWB_SET_STATIS_FILTER)(struct DRV_CAM_AWB_Handle_s *, AWB_STATIS_FILTER_PARAM *);

typedef MS_S32 (*AWB_GET_STATIS_FILTER)(struct DRV_CAM_AWB_Handle_s *, AWB_STATIS_FILTER_PARAM *);

typedef MS_S32 (*AWB_SET_STATIS_NR)(struct DRV_CAM_AWB_Handle_s *, AWB_STATIS_NR_PARAM *);

typedef MS_S32 (*AWB_GET_STATIS_NR)(struct DRV_CAM_AWB_Handle_s *, AWB_STATIS_NR_PARAM *);

typedef MS_S32 (*AWB_SET_AI_AWB_STATIS)(struct DRV_CAM_AWB_Handle_s *, AWB_AIAWB_STATIS *);

typedef MS_S32 (*AWB_SET_AI_AWB_ADJ)(struct DRV_CAM_AWB_Handle_s *, AWB_AIAWB_ADJ_PARAM *);

typedef MS_S32 (*AWB_GET_AI_AWB_ADJ)(struct DRV_CAM_AWB_Handle_s *, AWB_AIAWB_ADJ_PARAM *);

typedef MS_S32 (*AWB_GET_AI_AWB_INFO)(struct DRV_CAM_AWB_Handle_s *, AWB_AIAWB_INFO *);

typedef MS_S32 (*AWB_SET_FACE_DETECT_INFO)(struct DRV_CAM_AWB_Handle_s *, AWB_FACE_DETECT_INFO *);

typedef MS_S32 (*AWB_GET_FDAWB_PARAM)(struct DRV_CAM_AWB_Handle_s *, AWB_FDAWB_PARAM *);

typedef MS_S32 (*AWB_SET_FDAWB_PARAM)(struct DRV_CAM_AWB_Handle_s *, AWB_FDAWB_PARAM *);

typedef MS_S32 (*AWB_GET_FDAWB_INFO)(struct DRV_CAM_AWB_Handle_s *, AWB_FDAWB_INFO *);

typedef MS_S32 (*AWB_SET_FWST_STRATEGY)(struct DRV_CAM_AWB_Handle_s *, AWB_FWST_STRATEGY_PARAM *);

typedef MS_S32 (*AWB_GET_FWST_STRATEGY)(struct DRV_CAM_AWB_Handle_s *, AWB_FWST_STRATEGY_PARAM *);

typedef MS_S32 (*AWB_SET_RUN_PERIOD)(struct DRV_CAM_AWB_Handle_s *, AWB_RUN_PERIOD *);

typedef MS_S32 (*AWB_GET_RUN_PERIOD)(struct DRV_CAM_AWB_Handle_s *, AWB_RUN_PERIOD *);

typedef MS_S32 (*AWB_SET_STATIS_SELECT)(struct DRV_CAM_AWB_Handle_s *, AWB_STATIS_SELECT_PARAM *);

typedef MS_S32 (*AWB_GET_STATIS_SELECT)(struct DRV_CAM_AWB_Handle_s *, AWB_STATIS_SELECT_PARAM *);

typedef MS_S32 (*AWB_GET_STATIS_INFO)(struct DRV_CAM_AWB_Handle_s *, AWB_STATIS_INFO *);

typedef MS_S32 (*AWB_SET_USER_PRO_INCLUDE)(struct DRV_CAM_AWB_Handle_s *, PRO_INCLUDE_PARAMS *);

typedef MS_S32 (*AWB_GET_USER_PRO_INCLUDE)(struct DRV_CAM_AWB_Handle_s *, PRO_INCLUDE_PARAMS *);

typedef MS_S32 (*AWB_SET_USER_PRO_EXCLUDE)(struct DRV_CAM_AWB_Handle_s *, PRO_EXCLUDE_PARAMS *);

typedef MS_S32 (*AWB_GET_USER_PRO_EXCLUDE)(struct DRV_CAM_AWB_Handle_s *, PRO_EXCLUDE_PARAMS *);

typedef MS_S32 (*AWB_SET_USER_PRO_AREA)(struct DRV_CAM_AWB_Handle_s *, RECTANGLE_CENTER *, MS_U8, MS_CAM_BOOL);

typedef MS_S32 (*AWB_GET_PRO_ATT_INFO)(struct DRV_CAM_AWB_Handle_s *, AWB_PROATTR_INFO *);

typedef MS_S32 (*AWB_APPLY_UNIT_CALIBRATION)(struct DRV_CAM_AWB_Handle_s *, AWB_UNIT_CALIB_ATTR_S *);

typedef MS_S32 (*AWB_GET_VERSION_INFO)(struct DRV_CAM_AWB_Handle_s *, AWB_VERSION_INFO_TYPE_t *);

typedef MS_S32 (*AWB_GET_STATIS_LONG)(struct DRV_CAM_AWB_Handle_s *, IspAwbStatis_t *);

typedef MS_S32 (*AWB_GET_STATIS_SHORT)(struct DRV_CAM_AWB_Handle_s *, IspAwbStatis_t *);

struct DRV_CAM_AWB_Handle_s
{
    AWB_SET_API_STATE pAWB_SetApiState;
    AWB_GET_API_STATE pAWB_GetApiState;
    AWB_SET_API_MODE pAWB_SetApiMode;
    AWB_GET_API_MODE pAWB_GetApiMode;
    AWB_SET_MWB_ATTR pAWB_SetMwbAttr;
    AWB_GET_MWB_ATTR pAWB_GetMwbAttr;
    AWB_SET_CONVERGE_SPEED pAWB_SetConvergeSpeed;
    AWB_GET_CONVERGE_SPEED pAWB_GetConvergeSpeed;
    AWB_SET_CONVERGE_THD pAWB_SetConvergeThd;
    AWB_GET_CONVERGE_THD pAWB_GetConvergeThd;
    AWB_SET_AWB_ALG_MODE pAWB_SetAwbAlgMode;
    AWB_GET_AWB_ALG_MODE pAWB_GetAwbAlgMode;
    AWB_SET_AWB_ADV_MODE pAWB_SetAwbAdvMode;
    AWB_GET_AWB_ADV_MODE pAWB_GetAwbAdvMode;
    AWB_SET_GAIN_STRENGTH pAWB_SetGainStrength;
    AWB_GET_GAIN_STRENGTH pAWB_GetGainStrength;
    AWB_SET_CT_LIMIT pAWB_SetCtLimit;
    AWB_GET_CT_LIMIT pAWB_GetCtLimit;
    AWB_SET_LV_COLOR_TEMP_WEIGHT pAWB_SetLvColorTempWeight;
    AWB_GET_LV_COLOR_TEMP_WEIGHT pAWB_GetLvColorTempWeight;
    AWB_SET_PREFER_R_RATIO pAWB_SetPreferRRatio;
    AWB_GET_PREFER_R_RATIO pAWB_GetPreferRRatio;
    AWB_SET_PREFER_B_RATIO pAWB_SetPreferBRatio;
    AWB_GET_PREFER_B_RATIO pAWB_GetPreferBRatio;
    AWB_SET_WP_WEIGHT pAWB_SetWpWeight;
    AWB_GET_WP_WEIGHT pAWB_GetWpWeight;
    AWB_SET_WEIGHT_WIN pAWB_SetWeightWin;
    AWB_GET_WEIGHT_WIN pAWB_GetWeightWin;
    AWB_SET_USER_EXTRA_AREA pAWB_SetUserExtraArea;
    AWB_GET_USER_EXTRA_AREA pAWB_GetUserExtraArea;
    AWB_SET_CT_MWB pAWB_SetCTMwb;
    AWB_GET_CT_MWB pAWB_GetCTMwb;
    AWB_SET_DAY_NIGHT_DETECTION_PARAM pAWB_SetDayNightDetectionParam;
    AWB_GET_DAY_NIGHT_DETECTION_PARAM pAWB_GetDayNightDetectionParam;
    AWB_SET_GOLDEN_LIGHT_AREA pAWB_SetGoldenLightArea;
    AWB_GET_GOLDEN_LIGHT_AREA pAWB_GetGoldenLightArea;
    AWB_GET_CUR_LIGHT_AREA pAWB_GetCurLightArea;
    AWB_SET_STABILIZER pAWB_SetStabilizer;
    AWB_GET_STABILIZER pAWB_GetStabilizer;
    AWB_GET_STATIS_LONG pAWB_GetStatisLong;
    AWB_GET_STATIS_SHORT pAWB_GetStatisShort;
    AWB_SET_SPECIAL_CASE pAWB_SetSpecialCase;
    AWB_GET_SPECIAL_CASE pAWB_GetSpecialCase;
    AWB_GET_SPECIAL_CASE_INFO pAWB_GetSpecialCaseInfo;
    AWB_SET_STATIS_FILTER pAWB_SetStatisFilter;
    AWB_GET_STATIS_FILTER pAWB_GetStatisFilter;
    AWB_SET_STATIS_NR pAWB_SetStatisNr;
    AWB_GET_STATIS_NR pAWB_GetStatisNr;
    AWB_SET_AI_AWB_STATIS pAWB_SetAIAwbStatis;
    AWB_SET_AI_AWB_ADJ pAWB_SetAIAwbAdj;
    AWB_GET_AI_AWB_ADJ pAWB_GetAIAwbAdj;
    AWB_GET_AI_AWB_INFO pAWB_GetAIAwbInfo;
    AWB_SET_FACE_DETECT_INFO pAWB_SetFaceDetectInfo;
    AWB_GET_FDAWB_PARAM pAWB_GetFDAWBParam;
    AWB_SET_FDAWB_PARAM pAWB_SetFDAWBParam;
    AWB_GET_FDAWB_INFO pAWB_GetFDAWBInfo;
    AWB_SET_FWST_STRATEGY pAWB_SetFWST_Strategy;
    AWB_GET_FWST_STRATEGY pAWB_GetFWST_Strategy;
    AWB_SET_RUN_PERIOD pAWB_SetRunPeriod;
    AWB_GET_RUN_PERIOD pAWB_GetRunPeriod;
    AWB_SET_STATIS_SELECT pAWB_SetStatisSelect;
    AWB_GET_STATIS_SELECT pAWB_GetStatisSelect;
    AWB_GET_STATIS_INFO pAWB_GetStatisInfo;
    AWB_SET_USER_PRO_INCLUDE pAWB_SetUserProIncludeParam;
    AWB_GET_USER_PRO_INCLUDE pAWB_GetUserProIncludeParam;
    AWB_SET_USER_PRO_EXCLUDE pAWB_SetUserProExcludeParam;
    AWB_GET_USER_PRO_EXCLUDE pAWB_GetUserProExcludeParam;
    AWB_SET_USER_PRO_AREA pAWB_SetUserProArea;
    AWB_GET_PRO_ATT_INFO pAWB_GetProAttrInfo;
    AWB_APPLY_UNIT_CALIBRATION pAWB_ApplyUnitCalibration;
    AWB_GET_CT_STATISTICS pAWB_GetCTStatistics;
    AWB_GET_VERSION_INFO pAWB_GetVersionInfo;
    MS_U32 (*release)(struct DRV_CAM_AWB_Handle_s *);
    AwbInput_t *AwbInputParameter;
    AwbOutput_t *AwbOutputParameter;
    MS_CAM_BOOL bAwbInitSatis;
    IspAwbStatis_t AwbStatisLong __attribute__((aligned(16)));
    IspAwbStatis_t AwbStatisShort __attribute__((aligned(16)));
    MS_U32 nDev;
    MS_U32 nCh;
    MS_U32 u4LvValue;
    MS_CAM_BOOL bDoInitFrameCnt;
    MS_U32 u4InitFrameCnt;
    MS_U32 u4SyncFrameCnt;
    MS_U8 uRunPeriod;
    MS_U16 u2PreColorTemp;
    MS_U16 u2ColorTemp;
    AWB_LIGHT_COUNT sTotalCount;
    AWB_LIGHT_COUNT sLightCount[10];
    AWB_LIGHT_COUNT sLightCountHighPre[19];
    AWB_LIGHT_COUNT sUserCount[4];
    AWB_LIGHT_COUNT sGrayWorldCount;
    AWB_LIGHT_COUNT sUserProCount[8];
    AWB_LIGHT_COUNT sLightFullWeightCount[10];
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
    MS_CAM_BOOL bIsStatisEnough;
    MS_U8 uEffectBlkNumX;
    MS_U8 uEffectBlkNumY;
    AWB_LIGHT_AREA *pLightArea;
    AWB_ADJUSTABLE_SETTING AwbParam;
    AWB_CALIDATA sCaliData;
    AWB_MULTI_LS sMultiLS;
    AWB_DAYNIGHT_DETECTION sDNDetection;
    AWB_STABILIZER sStabilizer;
    AWB_SPECIAL sSpecial;
    AWB_PROATTR_INFO sProInfo;
    AWB_STATIS_FILTER sStatisFilter;
    AWB_STATIS_NR sStatisNr;
    AWB_AIAWB sAIAwb;
    AWB_FACE_DETECT_INFO strFDInfo;
    AWB_FDAWB strFDAWB;
    AWB_FWST_STRATEGY sFWST;
    AWB_STATIS_SELECT sStatisSelect;
    AWB_STATIS_INFO sStatisInfo;
    AWB_ISP_GAIN sCurIspGain;
    AWB_VERSION_INFO_TYPE_t strAwbVerInfo;
    ISP_CFG_BUF_HANDLE isp_dbg_buf_handle;
} __attribute__((aligned(16)));

typedef struct DRV_CAM_AWB_Handle_s cam_awb_handle_t;

MS_S32 DRV_CAM_AWB_GetParamFromCfg(cam_awb_handle_t *handle);
MS_S32 DRV_CAM_AWB_RBgainToXY(cam_awb_handle_t *handle, MS_U16 nRgain, MS_U16 nBgain, MS_S32 *x, MS_S32 *y);
MS_U16 DRV_CAM_AWB_RBgainToAngle(cam_awb_handle_t *handle, MS_U16 nRgain, MS_U16 nBgain);
void DRV_CAM_AWB_UpdateCTCurve(cam_awb_handle_t *handle);
MS_S32 DRV_CAM_AWB_UpdateLightAeraHighPrecision(cam_awb_handle_t *handle);
MS_S32 DRV_CAM_AWB_GetLightArea(cam_awb_handle_t *handle, AWB_LIGHT_AREA *plightarea, MS_U32 lightnum, MS_S32 x, MS_S32 y, MS_U16 StartIdx, MS_U16 EndIdx, MS_CAM_BOOL *bAreaEnable);
MS_S32 DRV_CAM_AWB_GetLightAreaUser(cam_awb_handle_t *handle, MS_S32 x, MS_S32 y, MS_U8 *nLightIdx, MS_CAM_BOOL *bExclude);
void DRV_CAM_AWB_GetLightAreaUserPro(cam_awb_handle_t *handle, MS_S32 x, MS_S32 y, MS_U8 *nLightIdx, MS_CAM_BOOL *bExclude);
void DRV_CAM_AWB_GetLightAreaHighPrecisionCount(cam_awb_handle_t *handle, AWB_LIGHT_AREA *plightarea, MS_U32 lightnum, int x, int y, int index, AWB_STATIS_SELECT_MODE statissrc);
void DRV_CAM_AWB_CheckSpecialCaseCnt(cam_awb_handle_t *handle, MS_S32 x, MS_S32 y);
void DRV_CAM_AWB_CheckSpecialCaseRatio(cam_awb_handle_t *handle);
void DRV_CAM_AWB_MixSpecialCasePreferGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
MS_S32 DRV_CAM_AWB_GetLightWeight(cam_awb_handle_t *handle, MS_U16 lightsouce, MS_U32 lv, MS_U16 *weight);
MS_S32 DRV_CAM_AWB_GetWeight(cam_awb_handle_t *handle, MS_U16 *weight_table, MS_U32 lv, MS_U16 *weight);
MS_U32 DRV_CAM_AWB_GetBlendValue(cam_awb_handle_t *handle, MS_U32 weight1, MS_U32 weight2, MS_U16 value1, MS_U16 value2);
MS_U32 DRV_CAM_AWB_GetSmoothBySpeed(cam_awb_handle_t *handle, MS_U8 uSpeed, MS_U32 curr_value, MS_U32 final_value);
MS_U32 DRV_CAM_AWB_CcmInter(MS_U32 showMSG, MS_U32 doInter, MS_U32 xin, MS_U32 xinL, MS_U32 xinR, MS_U32 yinL, MS_U32 yinR);
MS_S32 DRV_CAM_AWB_ColorTempToGain(cam_awb_handle_t *handle, MS_U32 nCT, MS_U32 *nCtRgain, MS_U32 *nCtBgain);
void DRV_CAM_AWB_UpdateStatisFilterThd(cam_awb_handle_t *handle);
void DRV_CAM_AWB_UpdateStatisNrLevel(cam_awb_handle_t *handle);
MS_S32 DRV_CAM_AWB_SetBlockValidSize(cam_awb_handle_t *handle);
void DRV_CAM_AWB_StatisSmooth(cam_awb_handle_t *handle);
MS_CAM_BOOL DRV_CAM_AWB_CheckCircleArea(cam_awb_handle_t *handle, MS_U32 rg_ratio, MS_U32 bg_ratio, MS_U32 SkinX, MS_U32 SkinY, MS_U32 Radius);
void DRV_CAM_AWB_FDAWBCheckSkinInd(cam_awb_handle_t *handle);
void DRV_CAM_AWB_FDAWBGetFaceAvg(cam_awb_handle_t *handle);
MS_CAM_BOOL DRV_CAM_AWB_FDAWBCheckSkinGray(cam_awb_handle_t *handle, MS_U32 rg_ratio, MS_U32 bg_ratio);
MS_S32 DRV_CAM_AWB_GetStatisticsExt(cam_awb_handle_t *handle);
MS_S32 DRV_CAM_AWB_Process(cam_awb_handle_t *handle);
MS_CAM_BOOL DRV_CAM_AWB_GetLightSource(cam_awb_handle_t *handle, AWB_LIGHT_COUNT *pLightCount, MS_U8 *pFirstLight, MS_U8 *pSecondLight, MS_U8 *pThirdLight);
MS_CAM_BOOL DRV_CAM_AWB_GetUserLight(cam_awb_handle_t *handle);
void DRV_CAM_AWB_GetLightGainStabilizer(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
void DRV_CAM_AWB_GetLightGainGrayWorld(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
void DRV_CAM_AWB_GetLightGainBalance(cam_awb_handle_t *handle, AWB_LIGHT_COUNT *pLightCount, MS_U32 *rgain, MS_U32 *bgain);
void DRV_CAM_AWB_GetLightGainNormal(cam_awb_handle_t *handle, AWB_LIGHT_COUNT *pLightCount, MS_U8 light_first, MS_U8 light_second, MS_U8 light_third, MS_U32 *rgain, MS_U32 *bgain);
void DRV_CAM_AWB_GetUserGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
MS_S32 DRV_CAM_AWB_GetDaylightGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
MS_CAM_BOOL DRV_CAM_AWB_GetPrevGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
void DRV_CAM_AWB_MixDaylightGain(cam_awb_handle_t *handle, MS_U32 default_rgain, MS_U32 default_bgain, MS_U32 *rgain, MS_U32 *bgain);
void DRV_CAM_AWB_MixUserGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
void DRV_CAM_AWB_MixUserProGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
void DRV_CAM_AWB_GetPreferenceGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
MS_CAM_BOOL DRV_CAM_AWB_IsEffectStatisEnough(cam_awb_handle_t *handle);
void DRV_CAM_AWB_MixAssignSkinGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
void DRV_CAM_AWB_MixPreferGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
void DRV_CAM_AWB_MixGrayWorld(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
void DRV_CAM_AWB_FWSTStrategyCheck(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
void DRV_CAM_AWB_GetAIStatistics(cam_awb_handle_t *handle);
void DRV_CAM_AWB_UpdateCurAIAwbWeight(cam_awb_handle_t *handle);
void DRV_CAM_AWB_MixAIAwbGain(cam_awb_handle_t *handle, MS_U32 *rgain, MS_U32 *bgain);
MS_CAM_BOOL DRV_CAM_AWB_CalcGain(cam_awb_handle_t *handle);
MS_CAM_BOOL DRV_CAM_AWB_IsConverged(cam_awb_handle_t *handle);
MS_S32 DRV_CAM_AWB_GainStrength(cam_awb_handle_t *handle);
MS_S32 DRV_CAM_AWB_CheckGain(cam_awb_handle_t *handle);
MS_S32 DRV_CAM_AWB_ApplyGain(cam_awb_handle_t *handle);
MS_CAM_BOOL DRV_CAM_AWB_CheckRefWhitePoint(cam_awb_handle_t *handle);
MS_CAM_BOOL DRV_CAM_AWB_MultiLSCheck(cam_awb_handle_t *handle);
MS_CAM_BOOL DRV_CAM_AWB_MultiLSCountSmooth(cam_awb_handle_t *handle, MS_U32 *LightCountSmooth);
MS_CAM_BOOL DRV_CAM_AWB_MultiLSPeakCheck(cam_awb_handle_t *handle, MS_U32 *LightCountSmooth, MS_U8 *PeakCount, MS_U8 *PeakFirstInd, MS_U8 *PeakSecondInd, MS_U16 *PeakFirstCount, MS_U16 *PeakSecondCount);
MS_CAM_BOOL DRV_CAM_AWB_MultiLSTargetRatioCalc(cam_awb_handle_t *handle, MS_U8 PeakFirstInd, MS_U8 PeakSecondInd, MS_U16 PeakFirstCount, MS_U16 PeakSecondCount);
MS_CAM_BOOL DRV_CAM_AWB_MultiLSRatioSlowChange(cam_awb_handle_t *handle);
MS_CAM_BOOL DRV_CAM_AWB_MultiLSCaliCcmCalc(cam_awb_handle_t *handle);
MS_U16 DRV_CAM_AWB_CalcColorTemp(cam_awb_handle_t *handle, MS_U32 rgain, MS_U32 bgain);
MS_U16 DRV_CAM_AWB_CalcColorTempByWeight(cam_awb_handle_t *handle);
void DRV_CAM_AWB_ManualGain(cam_awb_handle_t *handle);
void DRV_CAM_AWB_CTManualGain(cam_awb_handle_t *handle);
MS_S32 DRV_CAM_AWB_GetAreaOffset(cam_awb_handle_t *handle, MS_S32 PArea, MS_S32 PDefault, MS_S32 PCali, MS_S32 Ratio);
MS_S32 DRV_CAM_AWB_CaliLightArea(cam_awb_handle_t *handle, AWB_LIGHT_AREA *pCaliLightArea, MS_S32 DefaultRG_H, MS_S32 DefaultBG_H, MS_S32 CaliRG_H, MS_S32 CaliBG_H, MS_S32 X_Ratio, MS_S32 Y_Ratio);
MS_S32 DRV_CAM_AWB_InitCaliParam(cam_awb_handle_t *handle, MS_CAM_BOOL bLock);
MS_S32 DRV_CAM_AWB_VerifyUnitCalibration(cam_awb_handle_t *handle, AWB_UNIT_CALIB_ATTR_S *sCalibData);
MS_U32 DRV_CAM_AWB_CombineMultiDevice(cam_awb_handle_t *handle);
void DRV_CAM_AWB_CheckExcludeEffective(cam_awb_handle_t *handle);
void DRV_CAM_AWB_InitGain(cam_awb_handle_t *handle);
void DRV_CAM_AWB_InitFuncPtr(cam_awb_handle_t *handle);
MS_U32 DRV_CAM_AWB_InitParameters(cam_awb_handle_t *handle);
void DRV_CAM_AWB_ShowDebugLog(cam_awb_handle_t *handle);
void DRV_CAM_AWB_ShowApiParameters(cam_awb_handle_t *handle);
void DRV_CAM_AWB_GetDebugLevel(cam_awb_handle_t *handle);

#endif
