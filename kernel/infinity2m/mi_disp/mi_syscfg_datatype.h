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

#endif
