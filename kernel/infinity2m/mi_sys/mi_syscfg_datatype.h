#ifndef _MI_SYSCFG_DATATYPE_H_
#define _MI_SYSCFG_DATATYPE_H_

#include "mi_common_datatype.h"

struct MI_SYSCFG_MmapInfo_s
{
    MI_U8 u8Gid;
    MI_U8 u8Layer;
    MI_U8 u8MiuNo;
    MI_U8 u8CMAHid;
    MI_U32 u32Addr;
    MI_U32 u32Size;
    MI_U32 u32Align;
    MI_U32 u32MemoryType;
};

typedef struct MI_SYSCFG_MmapInfo_s MI_SYSCFG_MmapInfo_t;

struct MI_SYSCFG_MemoryInfo_s
{
    MI_U32 u32TotalSize;
    MI_U32 u32Miu0Size;
    MI_U32 u32Miu1Size;
    MI_U32 u32MiuBoundary;
    MI_U32 u32MmapItemsNum;
    MI_BOOL bIs4kAlign;
    MI_BOOL bMiu1Enable;
};

typedef struct MI_SYSCFG_MemoryInfo_s MI_SYSCFG_MemoryInfo_t;

typedef struct
{
    int nResolutionSize;
} ResolutionInfoSize;

typedef enum
{
    E_CURRENT_MODE_FULL = 0,
    E_CURRENT_MODE_HALF = 1,
    E_CURRENT_MODE_QUART = 2,
    E_CURRENT_MODE_NUM = 3,
    E_CURRENT_MODE_NONE = 3,
} EN_CURRENT_MODE_TYPE;

struct _MAPI_VIDEO_INPUTSRCTABLE
{
    MI_U32 u32EnablePort;
    MI_U32 u32Port[2];
};

typedef struct _MAPI_VIDEO_INPUTSRCTABLE MAPI_VIDEO_INPUTSRCTABLE;

typedef enum
{
    EN_Mode_1135 = 0,
    EN_Mode_1135_1P5 = 1,
    EN_Mode_Dynamic = 2,
} EN_VD_CAPTURE_WINDOW_MODE;

typedef struct
{
    MI_U32 u32Port;
} AudioMux_t;

typedef struct
{
    MI_U32 u32Path;
} AudioPath_t;

typedef struct
{
    MI_U32 u32Output;
} AudioOutputType_t;

typedef enum
{
    MAPI_AUDIO_SOURCE_DTV = 0,
    MAPI_AUDIO_SOURCE_DTV2 = 1,
    MAPI_AUDIO_SOURCE_DTV_MAX = 1,
    MAPI_AUDIO_SOURCE_ATV = 2,
    MAPI_AUDIO_SOURCE_PC = 3,
    MAPI_AUDIO_SOURCE_YPBPR = 4,
    MAPI_AUDIO_SOURCE_YPBPR2 = 5,
    MAPI_AUDIO_SOURCE_YPBPR_MAX = 5,
    MAPI_AUDIO_SOURCE_AV = 6,
    MAPI_AUDIO_SOURCE_AV2 = 7,
    MAPI_AUDIO_SOURCE_AV3 = 8,
    MAPI_AUDIO_SOURCE_AV_MAX = 8,
    MAPI_AUDIO_SOURCE_SV = 9,
    MAPI_AUDIO_SOURCE_SV2 = 10,
    MAPI_AUDIO_SOURCE_SV_MAX = 10,
    MAPI_AUDIO_SOURCE_SCART = 11,
    MAPI_AUDIO_SOURCE_SCART2 = 12,
    MAPI_AUDIO_SOURCE_SCART_MAX = 12,
    MAPI_AUDIO_SOURCE_HDMI = 13,
    MAPI_AUDIO_SOURCE_HDMI2 = 14,
    MAPI_AUDIO_SOURCE_HDMI3 = 15,
    MAPI_AUDIO_SOURCE_HDMI_MAX = 15,
    MAPI_AUDIO_SOURCE_DVI = 16,
    MAPI_AUDIO_SOURCE_DVI2 = 17,
    MAPI_AUDIO_SOURCE_DVI3 = 18,
    MAPI_AUDIO_SOURCE_DVI_MAX = 18,
    MAPI_AUDIO_SOURCE_KTV = 19,
    MAPI_AUDIO_SOURC_NUM = 20,
    MAPI_AUDIO_SOURCE_NONE = 20,
} MAPI_AUDIO_INPUT_SOURCE_TYPE;

typedef enum
{
    MAPI_AUDIO_PATH_MAIN_SPEAKER = 0,
    MAPI_AUDIO_PATH_HP = 1,
    MAPI_AUDIO_PATH_LINEOUT = 2,
    MAPI_AUDIO_PATH_SIFOUT = 3,
    MAPI_AUDIO_PATH_SCART1 = 4,
    MAPI_AUDIO_PATH_SCART2 = 5,
    MAPI_AUDIO_PATH_SCART_MAX = 5,
    MAPI_AUDIO_PATH_SPDIF = 6,
    MAPI_AUDIO_PATH_HDMI = 7,
    MAPI_AUDIO_PATH_NUM = 8,
    MAPI_AUDIO_PATH_NONE = 8,
} MAPI_AUDIO_PATH_TYPE;

typedef enum
{
    MAPI_AUDIO_OUTPUT_MAIN_SPEAKER = 0,
    MAPI_AUDIO_OUTPUT_HP = 1,
    MAPI_AUDIO_OUTPUT_LINEOUT = 2,
    MAPI_AUDIO_OUTPUT_SIFOUT = 3,
    MAPI_AUDIO_OUTPUT_SCART1 = 4,
    MAPI_AUDIO_OUTPUT_SCART2 = 5,
    MAPI_AUDIO_OUTPUT_SCART_MAX = 5,
    MAPI_AUDIO_OUTPUT_NUM = 6,
    MAPI_AUDIO_OUTPUT_NONE = 6,
} MAPI_AUDIO_OUTPUT_TYPE;

typedef struct
{
    MAPI_AUDIO_INPUT_SOURCE_TYPE eAudioSrc;
    MAPI_AUDIO_PATH_TYPE eAudioPath;
    MAPI_AUDIO_OUTPUT_TYPE eAudioOutput;
} AudioDefualtInit_t;

struct HDMITx_Analog_Param_s
{
    MI_U8 tm_txcurrent;
    MI_U8 tm_pren2;
    MI_U8 tm_precon;
    MI_U8 tm_pren;
    MI_U8 tm_tenpre;
    MI_U8 tm_ten;
};

typedef struct HDMITx_Analog_Param_s HDMITx_Analog_Param_t;

typedef struct
{
    MI_U16 u16H_CapStart;
    MI_U16 u16V_CapStart;
    MI_U8 u8HCrop_Left;
    MI_U8 u8HCrop_Right;
    MI_U8 u8VCrop_Up;
    MI_U8 u8VCrop_Down;
} ST_MAPI_VIDEO_WINDOW_INFO;

typedef struct
{
    MI_U8 ucLumaCurve[16];
    MI_U8 ucLumaCurve2_a[16];
    MI_U8 ucLumaCurve2_b[16];
    MI_U8 ucLumaCurve2[16];
    MI_U8 u8_L_L_U;
    MI_U8 u8_L_L_D;
    MI_U8 u8_L_H_U;
    MI_U8 u8_L_H_D;
    MI_U8 u8_S_L_U;
    MI_U8 u8_S_L_D;
    MI_U8 u8_S_H_U;
    MI_U8 u8_S_H_D;
    MI_U8 ucCGCCGain_offset;
    MI_U8 ucCGCChroma_GainLimitH;
    MI_U8 ucCGCChroma_GainLimitL;
    MI_U8 ucCGCYCslope;
    MI_U8 ucCGCYth;
    MI_U8 ucDlcPureImageMode;
    MI_U8 ucDlcLevelLimit;
    MI_U8 ucDlcAvgDelta;
    MI_U8 ucDlcAvgDeltaStill;
    MI_U8 ucDlcFastAlphaBlending;
    MI_U8 ucDlcSlowEvent;
    MI_U8 ucDlcTimeOut;
    MI_U8 ucDlcFlickAlphaStart;
    MI_U8 ucDlcYAvgThresholdH;
    MI_U8 ucDlcYAvgThresholdL;
    MI_U8 ucDlcBLEPoint;
    MI_U8 ucDlcWLEPoint;
    MI_U8 bCGCCGainCtrl : 1;
    MI_U8 bEnableBLE : 1;
    MI_U8 bEnableWLE : 1;
} MAPI_XC_DLC_MFinit;

typedef struct
{
    MI_U32 u32DLC_MFinit_Ex_Version;
    MI_U8 ucLumaCurve[16];
    MI_U8 ucLumaCurve2_a[16];
    MI_U8 ucLumaCurve2_b[16];
    MI_U8 ucLumaCurve2[16];
    MI_U8 u8_L_L_U;
    MI_U8 u8_L_L_D;
    MI_U8 u8_L_H_U;
    MI_U8 u8_L_H_D;
    MI_U8 u8_S_L_U;
    MI_U8 u8_S_L_D;
    MI_U8 u8_S_H_U;
    MI_U8 u8_S_H_D;
    MI_U8 ucCGCCGain_offset;
    MI_U8 ucCGCChroma_GainLimitH;
    MI_U8 ucCGCChroma_GainLimitL;
    MI_U8 ucCGCYCslope;
    MI_U8 ucCGCYth;
    MI_U8 ucDlcPureImageMode;
    MI_U8 ucDlcLevelLimit;
    MI_U8 ucDlcAvgDelta;
    MI_U8 ucDlcAvgDeltaStill;
    MI_U8 ucDlcFastAlphaBlending;
    MI_U8 ucDlcSlowEvent;
    MI_U8 ucDlcTimeOut;
    MI_U8 ucDlcFlickAlphaStart;
    MI_U8 ucDlcYAvgThresholdH;
    MI_U8 ucDlcYAvgThresholdL;
    MI_U8 ucDlcBLEPoint;
    MI_U8 ucDlcWLEPoint;
    MI_U8 bCGCCGainCtrl : 1;
    MI_U8 bEnableBLE : 1;
    MI_U8 bEnableWLE : 1;
    MI_U8 ucDlcYAvgThresholdM;
    MI_U8 ucDlcCurveMode;
    MI_U8 ucDlcCurveModeMixAlpha;
    MI_U8 ucDlcAlgorithmMode;
    MI_U8 ucDlcHistogramLimitCurve[17];
    MI_U8 ucDlcSepPointH;
    MI_U8 ucDlcSepPointL;
    MI_U16 uwDlcBleStartPointTH;
    MI_U16 uwDlcBleEndPointTH;
    MI_U8 ucDlcCurveDiff_L_TH;
    MI_U8 ucDlcCurveDiff_H_TH;
    MI_U16 uwDlcBLESlopPoint_1;
    MI_U16 uwDlcBLESlopPoint_2;
    MI_U16 uwDlcBLESlopPoint_3;
    MI_U16 uwDlcBLESlopPoint_4;
    MI_U16 uwDlcBLESlopPoint_5;
    MI_U16 uwDlcDark_BLE_Slop_Min;
    MI_U8 ucDlcCurveDiffCoringTH;
    MI_U8 ucDlcAlphaBlendingMin;
    MI_U8 ucDlcAlphaBlendingMax;
    MI_U8 ucDlcFlicker_alpha;
    MI_U8 ucDlcYAVG_L_TH;
    MI_U8 ucDlcYAVG_H_TH;
    MI_U8 ucDlcDiffBase_L;
    MI_U8 ucDlcDiffBase_M;
    MI_U8 ucDlcDiffBase_H;
} MAPI_XC_DLC_MFinit_Ex;

typedef struct
{
    MI_U8 ucMaxPWM;
    MI_U8 ucMinPWM;
    MI_U8 ucMax_Video;
    MI_U8 ucMid_Video;
    MI_U8 ucMin_Video;
    MI_U8 ucCurrentPWM;
    MI_U8 ucAlpha;
    MI_U8 ucBackLight_Thres;
    MI_U8 ucAvgDelta;
    MI_U8 ucFlickAlpha;
    MI_U8 ucFastAlphaBlending;
    MI_U8 ucLoop_Dly;
    MI_U8 ucLoop_Dly_H_Init;
    MI_U8 ucLoop_Dly_MH_Init;
    MI_U8 ucLoop_Dly_ML_Init;
    MI_U8 ucLoop_Dly_L_Init;
    MI_U8 ucY_Gain_H;
    MI_U8 ucC_Gain_H;
    MI_U8 ucY_Gain_M;
    MI_U8 ucC_Gain_M;
    MI_U8 ucY_Gain_L;
    MI_U8 ucC_Gain_L;
    MI_U8 bYGainCtrl : 1;
    MI_U8 bCGainCtrl : 1;
} MAPI_XC_DLC_DBC_MFinit;

typedef struct
{
    MI_S16 s16SDYuv2Rgb[9];
    MI_S16 s16HDYuv2Rgb[9];
    MI_S16 s16Default[32];
    MI_S16 s16HDTV[32];
    MI_S16 s16SDTV[32];
    MI_S16 s16ATV[32];
    MI_S16 s16SdYPbPr[32];
    MI_S16 s16HdYPbPr[32];
    MI_S16 s16HdHdmi[32];
    MI_S16 s16SdHdmi[32];
    MI_S16 s16AV[32];
    MI_S16 s16SV[32];
    MI_S16 s16Vga[32];
    MI_S16 s16DAC[32];
} MAPI_COLOR_MATRIX;

typedef struct
{
    MAPI_XC_DLC_MFinit DLC_MFinit;
    MAPI_XC_DLC_MFinit_Ex DLC_MFinit_Ex;
    MI_U16 u16CurveHStart;
    MI_U16 u16CurveHEnd;
    MI_U16 u16CurveVStart;
    MI_U16 u16CurveVEnd;
    MAPI_XC_DLC_DBC_MFinit DLC_DBC_MFinit;
} MAPI_XC_DLC_init;

typedef struct
{
    MI_U8 u8ContrastCurve[101];
    MI_U8 u8BrightnessCurve[101];
    MI_U8 u8SaturationCurve[101];
    MI_U8 u8SharpnessCurve[101];
    MI_U8 u8HueCurve[101];
} PictureModeCurve_t;

typedef struct
{
    int nSize;
} MuxSize;

typedef struct
{
    MI_U8 nGammaTableSize;
} GammaTableSize_t;

typedef struct
{
    MI_U8 NormalGammaR[386];
    MI_U8 NormalGammaG[386];
    MI_U8 NormalGammaB[386];
} GAMMA_TABLE_t;

typedef enum
{
    E_MAPI_LINK_TTL = 0,
    E_MAPI_LINK_LVDS = 1,
    E_MAPI_LINK_RSDS = 2,
    E_MAPI_LINK_MINILVDS = 3,
    E_MAPI_LINK_ANALOG_MINILVDS = 4,
    E_MAPI_LINK_DIGITAL_MINILVDS = 5,
    E_MAPI_LINK_MFC = 6,
    E_MAPI_LINK_DAC_I = 7,
    E_MAPI_LINK_DAC_P = 8,
    E_MAPI_LINK_PDPLVDS = 9,
    E_MAPI_LINK_EXT = 10,
} MAPI_APIPNL_LINK_TYPE;

typedef enum
{
    E_MAPI_PNL_ASPECT_RATIO_4_3 = 0,
    E_MAPI_PNL_ASPECT_RATIO_WIDE = 1,
    E_MAPI_PNL_ASPECT_RATIO_OTHER = 2,
} MAPI_PNL_ASPECT_RATIO;

typedef enum
{
    E_MAPI_TI_10BIT_MODE = 0,
    E_MAPI_TI_8BIT_MODE = 2,
    E_MAPI_TI_6BIT_MODE = 3,
} MAPI_APIPNL_TIBITMODE;

typedef enum
{
    E_MAPI_OUTPUT_10BIT_MODE = 0,
    E_MAPI_OUTPUT_6BIT_MODE = 1,
    E_MAPI_OUTPUT_8BIT_MODE = 2,
} MAPI_APIPNL_OUTPUTFORMAT_BITMODE;

typedef enum
{
    E_MAPI_PNL_CHG_DCLK = 0,
    E_MAPI_PNL_CHG_HTOTAL = 1,
    E_MAPI_PNL_CHG_VTOTAL = 2,
} MAPI_APIPNL_OUT_TIMING_MODE;

typedef struct
{
    MI_U16 u16tRx;
    MI_U16 u16tRy;
    MI_U16 u16tGx;
    MI_U16 u16tGy;
    MI_U16 u16tBx;
    MI_U16 u16tBy;
    MI_U16 u16tWx;
    MI_U16 u16tWy;
    MI_U16 u16MaxLuminance;
    MI_U16 u16MedLuminance;
    MI_U16 u16MinLuminance;
    MI_U8 u8ColorFormat;
    MI_U8 u8ColorDataFormat;
    MI_BOOL bIsFullRange;
    MI_BOOL bLinearRgb;
    MI_BOOL bCustomerColorPrimaries;
    MI_U16 u16SourceWx;
    MI_U16 u16SourceWy;
} ST_MAPI_PANEL_CFD_ATTRIBUTE;

typedef struct
{
    char pPanelName[128];
    MI_U8 bPanelDither;
    MAPI_APIPNL_LINK_TYPE ePanelLinkType;
    MI_U8 bPanelDualPort;
    MI_U8 bPanelSwapPort;
    MI_U8 bPanelSwapOdd_ML;
    MI_U8 bPanelSwapEven_ML;
    MI_U8 bPanelSwapOdd_RB;
    MI_U8 bPanelSwapEven_RB;
    MI_U8 bPanelSwapLVDS_POL;
    MI_U8 bPanelSwapLVDS_CH;
    MI_U8 bPanelPDP10BIT;
    MI_U8 bPanelLVDS_TI_MODE;
    MI_U8 ucPanelDCLKDelay;
    MI_U8 bPanelInvDCLK;
    MI_U8 bPanelInvDE;
    MI_U8 bPanelInvHSync;
    MI_U8 bPanelInvVSync;
    MI_U8 ucPanelDCKLCurrent;
    MI_U8 ucPanelDECurrent;
    MI_U8 ucPanelODDDataCurrent;
    MI_U8 ucPanelEvenDataCurrent;
    MI_U16 wPanelOnTiming1;
    MI_U16 wPanelOnTiming2;
    MI_U16 wPanelOffTiming1;
    MI_U16 wPanelOffTiming2;
    MI_U8 ucPanelHSyncWidth;
    MI_U16 ucPanelHSyncBackPorch;
    MI_U8 ucPanelVSyncWidth;
    MI_U8 ucPanelVBackPorch;
    MI_U16 wPanelHStart;
    MI_U16 wPanelVStart;
    MI_U16 wPanelWidth;
    MI_U16 wPanelHeight;
    MI_U16 wPanelMaxHTotal;
    MI_U16 wPanelHTotal;
    MI_U16 wPanelMinHTotal;
    MI_U16 wPanelMaxVTotal;
    MI_U16 wPanelVTotal;
    MI_U16 wPanelMinVTotal;
    MI_U8 dwPanelMaxDCLK;
    MI_U8 dwPanelDCLK;
    MI_U8 dwPanelMinDCLK;
    MI_U16 wSpreadSpectrumStep;
    MI_U16 wSpreadSpectrumSpan;
    MI_U8 ucDimmingCtl;
    MI_U8 ucMaxPWMVal;
    MI_U8 ucMinPWMVal;
    MI_U8 bPanelDeinterMode;
    MAPI_PNL_ASPECT_RATIO ucPanelAspectRatio;
    MI_U16 u16LVDSTxSwapValue;
    MAPI_APIPNL_TIBITMODE ucTiBitMode;
    MAPI_APIPNL_OUTPUTFORMAT_BITMODE ucOutputFormatBitMode;
    MI_U8 bPanelSwapOdd_RG;
    MI_U8 bPanelSwapEven_RG;
    MI_U8 bPanelSwapOdd_GB;
    MI_U8 bPanelSwapEven_GB;
    MI_U8 bPanelDoubleClk;
    MI_U32 dwPanelMaxSET;
    MI_U32 dwPanelMinSET;
    MAPI_APIPNL_OUT_TIMING_MODE ucOutTimingMode;
    MI_U8 bPanelNoiseDith;
    MI_BOOL bPanel3DFreerunFlag;
    MI_BOOL bPanel2DFreerunFlag;
    MI_BOOL bPanelReverseFlag;
    MI_BOOL bSGPanelFlag;
    MI_BOOL bXCOutput120hzSGPanelFlag;
    MI_U16 u16PanelMaxDCLK;
    MI_U16 u16PanelDCLK;
    MI_U16 u16PanelMinDCLK;
    ST_MAPI_PANEL_CFD_ATTRIBUTE stCfdAttribute;
    MI_U16 bMirrorMode;
    MI_U16 bMirrorModeH;
    MI_U16 bMirrorModeV;
} MAPI_PanelType;

typedef struct
{
    int nSize;
} PanelSize;

typedef enum
{
    DISPLAYTIMING_MIN = 0,
    DISPLAYTIMING_DACOUT_DEFAULT = 0,
    DISPLAYTIMING_DACOUT_FULL_HD = 1,
    DISPLAYTIMING_DACOUT_480I = 2,
    DISPLAYTIMING_DACOUT_480P = 3,
    DISPLAYTIMING_DACOUT_576I = 4,
    DISPLAYTIMING_DACOUT_576P = 5,
    DISPLAYTIMING_DACOUT_720P_50 = 6,
    DISPLAYTIMING_DACOUT_720P_60 = 7,
    DISPLAYTIMING_DACOUT_1080P_24 = 8,
    DISPLAYTIMING_DACOUT_1080P_25 = 9,
    DISPLAYTIMING_DACOUT_1080P_30 = 10,
    DISPLAYTIMING_DACOUT_1080I_50 = 11,
    DISPLAYTIMING_DACOUT_1080P_50 = 12,
    DISPLAYTIMING_DACOUT_1080I_60 = 13,
    DISPLAYTIMING_DACOUT_1080P_60 = 14,
    DISPLAYTIMING_DACOUT_1440P_50 = 15,
    DISPLAYTIMING_DACOUT_1470P_24 = 16,
    DISPLAYTIMING_DACOUT_1470P_30 = 17,
    DISPLAYTIMING_DACOUT_1470P_60 = 18,
    DISPLAYTIMING_DACOUT_2205P_24 = 19,
    DISPLAYTIMING_DACOUT_2K2KP_24 = 20,
    DISPLAYTIMING_DACOUT_2K2KP_25 = 21,
    DISPLAYTIMING_DACOUT_2K2KP_30 = 22,
    DISPLAYTIMING_DACOUT_2K2KP_60 = 23,
    DISPLAYTIMING_DACOUT_4K540P_240 = 24,
    DISPLAYTIMING_DACOUT_4K1KP_30 = 25,
    DISPLAYTIMING_DACOUT_4K1KP_60 = 26,
    DISPLAYTIMING_DACOUT_4K1KP_120 = 27,
    DISPLAYTIMING_DACOUT_4K2KP_24 = 28,
    DISPLAYTIMING_DACOUT_4K2KP_25 = 29,
    DISPLAYTIMING_DACOUT_4K2KP_30 = 30,
    DISPLAYTIMING_DACOUT_4K2KP_50 = 31,
    DISPLAYTIMING_DACOUT_4K2KP_60 = 32,
    DISPLAYTIMING_DACOUT_4096P_24 = 33,
    DISPLAYTIMING_DACOUT_4096P_25 = 34,
    DISPLAYTIMING_DACOUT_4096P_30 = 35,
    DISPLAYTIMING_DACOUT_4096P_50 = 36,
    DISPLAYTIMING_DACOUT_4096P_60 = 37,
    DISPLAYTIMING_VGAOUT_640x480P_60 = 38,
    DISPLAYTIMING_VGAOUT_1280x720P_60 = 39,
    DISPLAYTIMING_VGAOUT_1024x768P_60 = 40,
    DISPLAYTIMING_VGAOUT_1366x768P_60 = 41,
    DISPLAYTIMING_VGAOUT_1280x800P_60 = 42,
    DISPLAYTIMING_VGAOUT_1280x1024P_60 = 43,
    DISPLAYTIMING_VGAOUT_1440x900P_60 = 44,
    DISPLAYTIMING_VGAOUT_1600x1200P_60 = 45,
    DISPLAYTIMING_VGAOUT_1680x1050P_60 = 46,
    DISPLAYTIMING_VGAOUT_1920x1080P_60 = 47,
    DISPLAYTIMING_TTLOUT_480X272_60 = 48,
    DISPLAYTIMING_DACOUT_4K2KP_120 = 49,
    DISPLAYTIMING_MAX_NUM = 50,
} EN_DISPLAYTIMING_RES_TYPE;

typedef struct
{
    MAPI_PanelType PanelAttr;
    MI_U16 u16PanelLinkExtType;
    EN_DISPLAYTIMING_RES_TYPE eTiming;
    MI_BOOL bHdmiTx;
} PanelInfo_t;

typedef enum
{
    DUAL_SAW = 0,
    EXTERNAL_SINGLE_SAW = 1,
    SILICON_TUNER = 2,
    INTERNAL_SINGLE_SAW_DIF = 2,
    NO_SAW = 3,
    INTERNAL_SINGLE_SAW_VIF = 4,
    NO_SAW_DIF = 5,
    SAW6 = 6,
    SAW_NUMS = 7,
} SawArchitecture;

typedef struct
{
    MI_U32 u32PeriodPWM;
    MI_U32 u32DutyPWM;
    MI_U16 u16DivPWM;
    MI_U16 u16MaxPWMvalue;
    MI_U16 u16MaxPWMvalueMSB;
    MI_U16 u16MinPWMvalue;
    MI_U16 u16MinPWMvalueMSB;
    MI_U8 u8PWMPort;
    MI_BOOL bPolPWM;
    MI_BOOL bBakclightFreq2Vfreq;
} PanelBacklightPWMInfo;

typedef struct
{
    MI_BOOL bEnabled;
    MI_BOOL bPanelModPvddPowerType;
} PanelModPvddPowerInfo;

struct DLL_PUBLIC
{
    MI_U16 u16AutoNr_L2M_Thr;
    MI_U16 u16AutoNr_M2L_Thr;
    MI_U16 u16AutoNr_M2H_Thr;
    MI_U16 u16AutoNr_H2M_Thr;
    MI_U8 u8DebugLevel;
};

typedef struct DLL_PUBLIC MAPI_AUTO_NR_INIT_PARAM;

struct MI_SYSCFG_Config_s
{
    MuxSize m_MuxConf;
    MAPI_VIDEO_INPUTSRCTABLE m_pU32MuxInfo[43];
    EN_VD_CAPTURE_WINDOW_MODE m_VDCaptureWinMode;
    AudioMux_t m_pAudioMuxInfo[30];
    AudioPath_t m_pAudioPathInfo[30];
    AudioOutputType_t m_pAudioOutputTypeInfo[30];
    AudioDefualtInit_t m_AudioDefaultInit;
    AudioPath_t m_AudioMicPath;
    HDMITx_Analog_Param_t m_pHdmiTxAnalogInfo[30];
    MI_BOOL m_bEnablePictureModeUseFacCurve;
    PictureModeCurve_t m_PictureModeCurve;
    GammaTableSize_t m_GammaConf;
    GAMMA_TABLE_t m_pGammaTableInfo[10];
    MI_U8 m_u8DefaultGammaIdx;
    MI_U8 m_u8DLCTableCount;
    char m_strPanelName[256];
    PanelSize m_PanelConf;
    PanelInfo_t *m_pCurrentPanelInfo;
    PanelInfo_t m_pPanelInfo[100];
    char m_pPanelInfoValidate[100];
    PanelBacklightPWMInfo m_PanelBacklightPWMInfo;
    PanelModPvddPowerInfo m_PanelModPvddPowerInfo;
    MI_U16 m_u16LVDS_Output_type;
    MAPI_AUTO_NR_INIT_PARAM m_AutoNrParam;
    SawArchitecture enSawType;
    char pMainPQPath[256];
    char pSubPQPath[256];
    MI_BOOL m_bMirrorVideo;
    MI_U8 m_u8MirrorMode;
    ResolutionInfoSize m_ResoSize[30];
    ST_MAPI_VIDEO_WINDOW_INFO m_pVideoWinInfo[12][64][64];
    MI_BOOL m_bPqBypassSupported;
    MI_BOOL m_bEnableFreerun[2];
    MI_BOOL m_bIsSGPanel;
    MI_BOOL m_bIsXCOutput120hzSGPanel;
    MI_U32 m_u32FBLThreshold;
    MI_BOOL m_bUseCustomerScreenMuteColor;
    MI_U8 m_u8CustomerScreenMuteColorType;
    MI_U8 m_u8CustomerFrameColorType[3];
    MI_U16 m_u16MacSPIOffset;
    char pAmpInitBinPath[256];
    MI_U8 m_PQPathName[256];
    MAPI_XC_DLC_init Board_DLC_init[10];
    EN_CURRENT_MODE_TYPE m_CurrentMode;
    MAPI_COLOR_MATRIX m_stMatrx;
    MI_BOOL m_bBwCusMode;
};

typedef struct MI_SYSCFG_Config_s MI_SYSCFG_Config_t;

typedef struct
{
    MI_U8 u8CoringOffset;
    MI_U8 u8SNROffset;
} MAPI_PQL_DYNAMIC_NR_MISC_PARAM_LUMA;

typedef struct
{
    MI_U8 u8Spike_NR_0;
    MI_U8 u8Spike_NR_1;
    MI_U8 u8Gray_Guard_En;
    MI_U8 u8Gray_Guard_Gain;
} MAPI_PQL_DYNAMIC_NR_MISC_PARAM;

typedef struct
{
    MI_U8 u8CoringOffset;
    MI_U8 u8SharpnessOffset;
    MI_U8 u8NM_V;
    MI_U8 u8NM_H_0;
    MI_U8 u8NM_H_1;
    MI_U8 u8SC_Coring;
    MI_U8 u8GNR_0;
    MI_U8 u8GNR_1;
    MI_U8 u8SpikeNR_0;
    MI_U8 u8SpikeNR_1;
    MI_U8 u8CP;
    MI_U8 u8DP;
    MI_U8 u8AGC_Gain_Offset;
    MI_U8 u8Gray_Guard_En;
    MI_U8 u8Gray_Guard_Gain;
} MAPI_PQL_DYNAMIC_NR_MISC_PARAM_NOISE;

struct MI_SYSCFG_PQConfig_s
{
    MI_U8 m_u8DBC_MAX_VIDEO_DBC;
    MI_U8 m_u8DBC_MID_VIDEO_DBC;
    MI_U8 m_u8DBC_MIN_VIDEO_DBC;
    MI_U8 m_u8DBC_MAX_PWM;
    MI_U8 m_u8DBC_BACKLIGHT_THRES;
    MI_U8 m_u8DBC_MIN_PWM;
    MI_U8 m_u8DBC_Y_GAIN_M;
    MI_U8 m_u8DBC_Y_GAIN_L;
    MI_U8 m_u8DBC_C_GAIN_M;
    MI_U8 m_u8DBC_C_GAIN_L;
    MI_U8 m_u8DBC_ALPHA_BLENDING_CURRENT;
    MI_U8 m_u8DBC_AVG_DELTA;
    MI_U8 m_u8DBC_FAST_ALPHABLENDING;
    MI_U8 m_u8DBC_LOOP_DLY_H;
    MI_U8 m_u8DBC_LOOP_DLY_MH;
    MI_U8 m_u8DBC_LOOP_DLY_ML;
    MI_U8 m_u8DBC_LOOP_DLY_L;
    MI_U8 m_u8tDynamicNRTbl_Motion_rows;
    MI_U8 m_u8tDynamicNRTbl_Motion_cols;
    MI_U8 m_u8tDynamicNRTbl_Motion_HDMI_DTV_rows;
    MI_U8 m_u8tDynamicNRTbl_Motion_HDMI_DTV_cols;
    MI_U8 m_u8tDynamicNRTbl_Motion_COMP_PC_rows;
    MI_U8 m_u8tDynamicNRTbl_Motion_COMP_PC_cols;
    MI_U8 m_u8tDynamicNRTbl_MISC_Param_rows;
    MI_U8 m_u8tDynamicNRTbl_MISC_Param_cols;
    MI_U8 m_u8tDynamicNRTbl_MISC_Luma_rows;
    MI_U8 m_u8tDynamicNRTbl_MISC_Luma_cols;
    MI_U8 m_u8tDynamicNRTbl_Noise_rows;
    MI_U8 m_u8tDynamicNRTbl_Noise_cols;
    MI_U8 m_u8tDynamicNR_MISC_Noise_rows;
    MI_U8 m_u8tDynamicNR_MISC_Noise_cols;
    MI_U8 *m_pu8tDynamicNRTbl_Noise;
    MI_U8 *m_pu8tDynamicNRTbl_Motion;
    MI_U8 *m_pu8tDynamicNRTbl_Motion_HDMI_DTV;
    MI_U8 *m_pu8tDynamicNRTbl_Motion_COMP_PC;
    MAPI_PQL_DYNAMIC_NR_MISC_PARAM *tDynamicNRTbl_MISC_Param;
    MAPI_PQL_DYNAMIC_NR_MISC_PARAM_LUMA *tDynamicNRTbl_MISC_Luma;
    MAPI_PQL_DYNAMIC_NR_MISC_PARAM_NOISE *tDynamicNR_MISC_Noise;
};

typedef struct MI_SYSCFG_PQConfig_s MI_SYSCFG_PQConfig_t;

#endif
