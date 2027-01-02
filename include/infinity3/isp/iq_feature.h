#ifndef _IQ_FEATURE_H_
#define _IQ_FEATURE_H_

#include "MsTypes.h"

struct __feature_iq;

typedef struct
{
    u8 ucCGCCGain_offset;
    u8 ucCGCChroma_GainLimitH;
    u8 ucCGCChroma_GainLimitL;
    u8 ucCGCYCslope;
    u8 ucCGCYth;
    u8 ucDlcPureImageMode;
    u8 ucDlcLevelLimit;
    u8 ucDlcAvgDelta;
    u8 ucDlcAvgDeltaStill;
    u8 ucDlcFastAlphaBlending;
    u8 ucDlcSlowEvent;
    u8 ucDlcTimeOut;
    u8 ucDlcFlickAlphaStart;
    u8 ucDlcYAvgThresholdH;
    u8 ucDlcYAvgThresholdL;
    u8 ucDlcBLEPoint;
    u8 ucDlcWLEPoint;
    u8 bCGCCGainCtrl : 1;
    u8 bEnableBLE : 1;
    u8 bEnableWLE : 1;
    u8 ucDlcYAvgThresholdM;
    u8 ucDlcCurveMode;
    u8 ucDlcCurveModeMixAlpha;
    u8 ucDlcAlgorithmMode;
    u8 ucDlcHistogramLimitCurve[66];
    u8 ucDlcSepPointH;
    u8 ucDlcSepPointL;
    u16 uwDlcBleStartPointTH;
    u16 uwDlcBleEndPointTH;
    u8 ucDlcCurveDiff_L_TH;
    u8 ucDlcCurveDiff_H_TH;
    u16 uwDlcBLESlopPoint_1;
    u16 uwDlcBLESlopPoint_2;
    u16 uwDlcBLESlopPoint_3;
    u16 uwDlcBLESlopPoint_4;
    u16 uwDlcBLESlopPoint_5;
    u16 uwDlcDark_BLE_Slop_Min;
    u8 ucDlcCurveDiffCoringTH;
    u8 ucDlcAlphaBlendingMin;
    u8 ucDlcAlphaBlendingMax;
    u8 ucDlcFlicker_alpha;
    u8 ucDlcYAVG_L_TH;
    u8 ucDlcYAVG_H_TH;
    u8 ucDlcDiffBase_L;
    u8 ucDlcDiffBase_M;
    u8 ucDlcDiffBase_H;
    u16 ucLMaxThreshold;
    u8 ucLMinThreshold;
    u8 ucLMaxCorrection;
    u8 ucLMinCorrection;
    u8 ucRMaxThreshold;
    u8 ucRMinThreshold;
    u8 ucRMaxCorrection;
    u8 ucRMinCorrection;
    u8 ucAllowLoseContrast;
} StuDlc_FinetuneParamaters1;

typedef struct
{
    unsigned short in_LumaHistogram[256];
    unsigned int in_total_pixel_count_reg;
    unsigned int in_total_pixel_weight_reg;
    unsigned int out_ucYAvg;
    short WDR_calc[66];
    short WDR_Para[66];
} stuWDRIF_WDRPara;

typedef struct
{
    u8 enable;
    u32 mode;
    u16 auto_level;
    u16 manual_level;
} stuWDRIF_DefogAPI;

typedef struct
{
    u8 bEnable;
    u32 u32WhiteLevel;
    u32 u32BlackLevel;
    u32 u32Asymmetry;
    u32 u32BrigntEnhance;
    u32 eMode;
    u32 u32ManualLevel;
    u32 u32AutoLevel;
} stuWDRIF_DrcAPI;

typedef void (*WDR_INIT)(struct __feature_iq *);
typedef void (*WDR_IF_Curve_Gen)(struct __feature_iq *, stuWDRIF_WDRPara *);
typedef void (*WDR_IF_Curve_Smooth)(struct __feature_iq *, stuWDRIF_WDRPara *);
typedef void (*WDR_IF_DRC_SetAPI)(struct __feature_iq *, stuWDRIF_DrcAPI);
typedef void (*WDR_IF_DRC_GetAPI)(struct __feature_iq *, stuWDRIF_DrcAPI *);
typedef void (*WDR_IF_Defog_SetAPI)(struct __feature_iq *, stuWDRIF_DefogAPI);
typedef void (*WDR_IF_Defog_GetAPI)(struct __feature_iq *, stuWDRIF_DefogAPI *);
typedef void (*WDR_IF_Set_YUV_Range)(struct __feature_iq *, u8);
struct __feature_iq_wdr
{
    bool bLevelCtrlByAE;
    u8 uLevelMinMax[2];
    u8 WDR_enable;
    u8 WDR_enable_pre_state;
    u8 WDR_level;
    u8 WDR_stable;
    float WDR_UpCurve_gama;
    float WDR_LoCurve_gama;
    s16 WDR_UpCurve[66];
    s16 WDR_LoCurve[66];
    u8 u8DbgLev;
    u8 YUVRange;
    stuWDRIF_WDRPara para;
    StuDlc_FinetuneParamaters1 g_DlcParameters;
    WDR_INIT f_init;
    stuWDRIF_DefogAPI defog_api;
    WDR_IF_Defog_SetAPI if_defog_setapi;
    WDR_IF_Defog_GetAPI if_defog_getapi;
    stuWDRIF_DrcAPI drc_api;
    WDR_IF_DRC_SetAPI if_drc_setapi;
    WDR_IF_DRC_GetAPI if_drc_getapi;
    WDR_IF_Curve_Gen if_curve_gen;
    WDR_IF_Curve_Smooth if_curve_smooth;
    WDR_IF_Set_YUV_Range if_set_yuv_range;
};

typedef struct __feature_iq_wdr FEATURE_IQ_WDR;
struct __feature_iq
{
    FEATURE_IQ_WDR wdr;
};

typedef struct __feature_iq FEATURE_IQ;
void feature_iq_init(FEATURE_IQ *handle);

#endif
