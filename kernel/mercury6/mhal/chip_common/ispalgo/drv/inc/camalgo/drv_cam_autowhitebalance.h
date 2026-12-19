#ifndef _CHIP_COMMON_ISPALGO_DRV_INC_CAMALGO_DRV_CAM_AUTOWHITEBALANCE_H_
#define _CHIP_COMMON_ISPALGO_DRV_INC_CAMALGO_DRV_CAM_AUTOWHITEBALANCE_H_

#include "../../../../common/mhal_common.h"
#include "../../../hal/mercury6/inc/camalgo/iq_apiset.h"
#include "../../pub/drv_ms_rwcfg.h"
#include "../../pub/isp_3a_if.h"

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
    AWB_ADV_NUM = 2,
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
    AWB_PARAMS Awb;
    MWB_PARAMS Mwb;
    CTMWB_PARAMS CtMwb;
    ADV_PARAMS Adv;
    MS_U16 u2LightStart;
    MS_U16 u2LightEnd;
    AWB_LIGHT_AREA stAwbLightArea[10];
    AWB_LIGHT_AREA stAwbLightAreaHighPreTotal[19];
    AWB_LIGHT_AREA stAwbCaliLightArea[10];
    AWB_LIGHT_AREA stAwbLightUserArea[4];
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

typedef MS_S32 (*AWB_SetStabilizer)(struct __cam_awb_handle_t *, AWB_STABILIZER_PARAM *);

typedef MS_S32 (*AWB_GetStabilizer)(struct __cam_awb_handle_t *, AWB_STABILIZER_PARAM *);

typedef MS_S32 (*AWB_ApplyUnitCalibration)(struct __cam_awb_handle_t *, AWB_UNIT_CALIB_ATTR_S *);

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
    AWB_GetStabilizer pAWB_GetStabilizer;
    AWB_ApplyUnitCalibration pAWB_ApplyUnitCalibration;
    AWB_GetCTStatistics pAWB_GetCTStatistics;
    MS_U32 (*release)(struct __cam_awb_handle_t *);
    AwbInput_t *AwbInputParameter;
    AwbOutput_t *AwbOutputParameter;
    MS_U32 u4LvValue;
    MS_CAM_BOOL bDoInitFrameCnt;
    MS_U32 u4InitFrameCnt;
    MS_U32 u4SyncFrameCnt;
    MS_U16 u2ColorTemp;
    AWB_LIGHT_COUNT sTotalCount;
    AWB_LIGHT_COUNT sLightCount[10];
    AWB_LIGHT_COUNT sLightCountHighPre[19];
    AWB_LIGHT_COUNT sUserCount[4];
    AWB_ISP_GAIN sCurGain;
    AWB_ISP_GAIN sApplyGain;
    MS_U32 u4EffectTotalCount;
    MS_U8 uLightFirst;
    MS_U8 uLightSecond;
    MS_U8 uLightThird;
    MS_U8 uUserLightFirst;
    AWB_PRE_GAIN sPreGain[8];
    AWB_RBGAIN sLightGain[10];
    MS_U8 IsStable;
    MS_U8 uGainStableCount;
    AWB_ISP_GAIN sInitGain;
    MS_CAM_BOOL bForceUpdate;
    AWB_LIGHT_AREA *pLightArea;
    AWB_ADJUSTABLE_SETTING AwbParam;
    AWB_CALIDATA sCaliData;
    AWB_MULTI_LS sMultiLS;
    AWB_DAYNIGHT_DETECTION sDNDetection;
    AWB_STABILIZER sStabilizer;
    AWB_ISP_GAIN sCurIspGain;
    ISP_DBGBUF_HANDLE isp_dbg_buf_handle;
};

typedef struct __cam_awb_handle_t cam_awb_handle_t;

#endif
