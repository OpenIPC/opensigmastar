#ifndef _MHAL_CHIP_COMMON_PANEL_HAL_PUB_HAL_PNL_ST_H_
#define _MHAL_CHIP_COMMON_PANEL_HAL_PUB_HAL_PNL_ST_H_


typedef enum
{
    E_HAL_PNL_QUERY_RET_OK = 0,
    E_HAL_PNL_QUERY_RET_CFGERR = 1,
    E_HAL_PNL_QUERY_RET_NOTSUPPORT = 2,
    E_HAL_PNL_QUERY_RET_NONEED = 3,
} HalPnlQueryRet_e;

typedef enum
{
    E_HAL_PNL_QUERY_PARAM = 0,
    E_HAL_PNL_QUERY_MIPIDSI_PARAM = 1,
    E_HAL_PNL_QUERY_SSC = 2,
    E_HAL_PNL_QUERY_TIMING = 3,
    E_HAL_PNL_QUERY_POWER = 4,
    E_HAL_PNL_QUERY_BACKLIGHT_ONOFF = 5,
    E_HAL_PNL_QUERY_BACKLIGHT_LEVEL = 6,
    E_HAL_PNL_QUERY_CURRENT = 7,
    E_HAL_PNL_QUERY_TESTPAT = 8,
    E_HAL_PNL_QUERY_CLK_SET = 9,
    E_HAL_PNL_QUERY_CLK_GET = 10,
    E_HAL_PNL_QUERY_INIT = 11,
    E_HAL_PNL_QUERY_UNIFIED_PARAM = 12,
    E_HAL_PNL_QUERY_MAX = 13,
} HalPnlQueryType_e;

typedef enum
{
    E_HAL_PNL_LINK_TTL = 0,
    E_HAL_PNL_LINK_LVDS = 1,
    E_HAL_PNL_LINK_RSDS = 2,
    E_HAL_PNL_LINK_MINILVDS = 3,
    E_HAL_PNL_LINK_ANALOG_MINILVDS = 4,
    E_HAL_PNL_LINK_DIGITAL_MINILVDS = 5,
    E_HAL_PNL_LINK_MFC = 6,
    E_HAL_PNL_LINK_DAC_I = 7,
    E_HAL_PNL_LINK_DAC_P = 8,
    E_HAL_PNL_LINK_PDPLVDS = 9,
    E_HAL_PNL_LINK_EXT = 10,
    E_HAL_PNL_LINK_MIPI_DSI = 11,
    E_HAL_PNL_LINK_BT656 = 12,
    E_HAL_PNL_LINK_BT601 = 13,
    E_HAL_PNL_LINK_TTL_SPI_IF = 14,
} HalPnlLinkType_e;

typedef enum
{
    E_HAL_PNL_ASPECT_RATIO_4_3 = 0,
    E_HAL_PNL_ASPECT_RATIO_WIDE = 1,
    E_HAL_PNL_ASPECT_RATIO_OTHER = 2,
} HalPnlAspectRatio_e;

typedef enum
{
    E_HAL_PNL_TI_10BIT_MODE = 0,
    E_HAL_PNL_TI_8BIT_MODE = 2,
    E_HAL_PNL_TI_6BIT_MODE = 3,
} HalPnlTiBitMode_e;

typedef enum
{
    E_HAL_PNL_CHG_DCLK = 0,
    E_HAL_PNL_CHG_HTOTAL = 1,
    E_HAL_PNL_CHG_VTOTAL = 2,
} HalPnlOutputTimingMode_e;

typedef enum
{
    E_HAL_PNL_OUTPUT_10BIT_MODE = 0,
    E_HAL_PNL_OUTPUT_6BIT_MODE = 1,
    E_HAL_PNL_OUTPUT_8BIT_MODE = 2,
    E_HAL_PNL_OUTPUT_565BIT_MODE = 3,
} HalPnlOutputFormatBitMode_e;

typedef enum
{
    E_HAL_PNL_CH_SWAP_0 = 0,
    E_HAL_PNL_CH_SWAP_1 = 1,
    E_HAL_PNL_CH_SWAP_2 = 2,
    E_HAL_PNL_CH_SWAP_3 = 3,
    E_HAL_PNL_CH_SWAP_4 = 4,
} HalPnlChannelSwapType_e;

typedef enum
{
    E_HAL_PNL_MIPI_DSI_CMD_MODE = 0,
    E_HAL_PNL_MIPI_DSI_SYNC_PULSE = 1,
    E_HAL_PNL_MIPI_DSI_SYNC_EVENT = 2,
    E_HAL_PNL_MIPI_DSI_BURST_MODE = 3,
} HalPnlMipiDsiCtrlMode_e;

typedef enum
{
    E_HAL_PNL_MIPI_DSI_RGB565 = 0,
    E_HAL_PNL_MIPI_DSI_RGB666 = 1,
    E_HAL_PNL_MIPI_DSI_LOOSELY_RGB666 = 2,
    E_HAL_PNL_MIPI_DSI_RGB888 = 3,
} HalPnlMipiDsiFormat_e;

typedef enum
{
    E_HAL_PNL_MIPI_DSI_LANE_NONE = 0,
    E_HAL_PNL_MIPI_DSI_LANE_1 = 1,
    E_HAL_PNL_MIPI_DSI_LANE_2 = 2,
    E_HAL_PNL_MIPI_DSI_LANE_3 = 3,
    E_HAL_PNL_MIPI_DSI_LANE_4 = 4,
} HalPnlMipiDsiLaneMode_e;

typedef enum
{
    E_HAL_PNL_MIPI_DSI_PACKET_TYPE_DCS = 0,
    E_HAL_PNL_MIPI_DSI_PACKET_TYPE_GENERIC = 1,
} HalPnlMipiDsiPacketType_e;

typedef enum
{
    E_HAL_PNL_RGB_SWAP_0 = 0,
    E_HAL_PNL_RGB_SWAP_B = 1,
    E_HAL_PNL_RGB_SWAP_G = 2,
    E_HAL_PNL_RGB_SWAP_R = 3,
} HalPnlRgbSwapType_e;

typedef struct
{
    HalPnlQueryType_e enQueryType;
    void *pInCfg;
    long unsigned int u32CfgSize;
} HalPnlQueryInConfig_t;

typedef struct
{
    HalPnlQueryRet_e enQueryRet;
    void (*pSetFunc)(void *, void *);
} HalPnlQueryOutConfig_t;

typedef struct
{
    HalPnlQueryInConfig_t stInCfg;
    HalPnlQueryOutConfig_t stOutCfg;
} HalPnlQueryConfig_t;

typedef struct
{
    const char *pPanelName;
    short unsigned int u32AlignmentDummy0;
    unsigned char u8Dither;
    HalPnlLinkType_e eLinkType;
    unsigned char u8DualPort;
    unsigned char u8SwapPort;
    unsigned char u8SwapOdd_ML;
    unsigned char u8SwapEven_ML;
    unsigned char u8SwapOdd_RB;
    unsigned char u8SwapEven_RB;
    unsigned char u8SwapLVDS_POL;
    unsigned char u8SwapLVDS_CH;
    unsigned char u8PDP10BIT;
    unsigned char u8LVDS_TI_MODE;
    unsigned char u8DCLKDelay;
    unsigned char u8InvDCLK;
    unsigned char u8InvDE;
    unsigned char u8InvHSync;
    unsigned char u8InvVSync;
    unsigned char u8DCKLCurrent;
    unsigned char u8DECurrent;
    unsigned char u8ODDDataCurrent;
    unsigned char u8EvenDataCurrent;
    short unsigned int u16OnTiming1;
    short unsigned int u16OnTiming2;
    short unsigned int u16OffTiming1;
    short unsigned int u16OffTiming2;
    short unsigned int u16HSyncWidth;
    short unsigned int u16HSyncBackPorch;
    short unsigned int u16VSyncWidth;
    short unsigned int u16VSyncBackPorch;
    short unsigned int u16HStart;
    short unsigned int u16VStart;
    short unsigned int u16Width;
    short unsigned int u16Height;
    short unsigned int u16MaxHTotal;
    short unsigned int u16HTotal;
    short unsigned int u16MinHTotal;
    short unsigned int u16MaxVTotal;
    short unsigned int u16VTotal;
    short unsigned int u16MinVTotal;
    short unsigned int u16MaxDCLK;
    short unsigned int u16DCLK;
    short unsigned int u16MinDCLK;
    short unsigned int u16SpreadSpectrumStep;
    short unsigned int u16SpreadSpectrumSpan;
    unsigned char u8PwmPeriodL;
    unsigned char u8PwmPeriodH;
    unsigned char u8PwmDuty;
    unsigned char u8DeinterMode;
    HalPnlAspectRatio_e ePanelAspectRatio;
    short unsigned int u16LVDSTxSwapValue;
    HalPnlTiBitMode_e eTiBitMode;
    HalPnlOutputFormatBitMode_e eOutputFormatBitMode;
    unsigned char u8SwapOdd_RG;
    unsigned char u8SwapEven_RG;
    unsigned char u8SwapOdd_GB;
    unsigned char u8SwapEven_GB;
    unsigned char u8DoubleClk;
    long unsigned int u32MaxSET;
    long unsigned int u32MinSET;
    HalPnlOutputTimingMode_e eOutTimingMode;
    unsigned char u8NoiseDith;
    HalPnlChannelSwapType_e eCh0;
    HalPnlChannelSwapType_e eCh1;
    HalPnlChannelSwapType_e eCh2;
    HalPnlChannelSwapType_e eCh3;
    HalPnlChannelSwapType_e eCh4;
} HalPnlParamConfig_t;

typedef struct
{
    unsigned char u8HsTrail;
    unsigned char u8HsPrpr;
    unsigned char u8HsZero;
    unsigned char u8ClkHsPrpr;
    unsigned char u8ClkHsExit;
    unsigned char u8ClkTrail;
    unsigned char u8ClkZero;
    unsigned char u8ClkHsPost;
    unsigned char u8DaHsExit;
    unsigned char u8ContDet;
    unsigned char u8Lpx;
    unsigned char u8TaGet;
    unsigned char u8TaSure;
    unsigned char u8TaGo;
    short unsigned int u16Hactive;
    short unsigned int u16Hpw;
    short unsigned int u16Hbp;
    short unsigned int u16Hfp;
    short unsigned int u16Vactive;
    short unsigned int u16Vpw;
    short unsigned int u16Vbp;
    short unsigned int u16Vfp;
    short unsigned int u16Bllp;
    short unsigned int u16Fps;
    HalPnlMipiDsiLaneMode_e enLaneNum;
    HalPnlMipiDsiFormat_e enFormat;
    HalPnlMipiDsiCtrlMode_e enCtrl;
    HalPnlChannelSwapType_e enCh[5];
    unsigned char *pu8CmdBuf;
    long unsigned int u32CmdBufSize;
    unsigned char u8SyncCalibrate;
    short unsigned int u16VirHsyncSt;
    short unsigned int u16VirHsyncEnd;
    short unsigned int u16VsyncRef;
    short unsigned int u16DataClkSkew;
    unsigned char u8PolCh0;
    unsigned char u8PolCh1;
    unsigned char u8PolCh2;
    unsigned char u8PolCh3;
    unsigned char u8PolCh4;
    HalPnlMipiDsiPacketType_e enPacketType;
} HalPnlMipiDsiConfig_t;

typedef struct
{
    unsigned char bEn;
    short unsigned int u16Step;
    short unsigned int u16Span;
    short unsigned int u16Modulation;
    short unsigned int u16Deviation;
} HalPnlSscConfig_t;

typedef struct
{
    short unsigned int u16HSyncWidth;
    short unsigned int u16HSyncBackPorch;
    short unsigned int u16HSyncFrontPorch;
    short unsigned int u16VSyncWidth;
    short unsigned int u16VSyncBackPorch;
    short unsigned int u16VSyncFrontPorch;
    short unsigned int u16HStart;
    short unsigned int u16VStart;
    short unsigned int u16HActive;
    short unsigned int u16VActive;
    short unsigned int u16HTotal;
    short unsigned int u16VTotal;
    short unsigned int u16Dclk;
} HalPnlTimingConfig_t;

typedef struct
{
    unsigned char bEn;
} HalPnlPowerConfig_t;

typedef struct
{
    unsigned char bEn;
} HalPnlBackLightOnOffConfig_t;

typedef struct
{
    short unsigned int u16Duty;
    short unsigned int u16Period;
} HalPnlBackLightLevelConfig_t;

typedef struct
{
    short unsigned int u16Val;
} HalPnlCurrentConfig_t;

typedef struct
{
    unsigned char bEn;
    short unsigned int u16R;
    short unsigned int u16G;
    short unsigned int u16B;
} HalPnlTestPatternConfig_t;

typedef struct
{
    unsigned char bEn[1];
    long unsigned int u32Rate[1];
    long unsigned int u32Num;
} HalPnlClkConfig_t;

typedef struct
{
    short unsigned int u16VsyncSt;
    short unsigned int u16VsyncWidth;
    short unsigned int u16VsyncBackPorch;
    short unsigned int u16Vactive;
    short unsigned int u16VTotal;
    short unsigned int u16Vstart;
    short unsigned int u16HsyncSt;
    short unsigned int u16HsyncWidth;
    short unsigned int u16HsyncBackPorch;
    short unsigned int u16Hactive;
    short unsigned int u16HTotal;
    short unsigned int u16Hstart;
} HalPnlHwTimeGenConfig_t;

typedef struct
{
    short unsigned int u16LoopGain;
    short unsigned int u16LoopDiv;
    long unsigned int u32Dclk;
    long unsigned int u32Fps;
} HalPnlHwLpllConfig_t;

typedef struct
{
    unsigned char bClkInv;
    unsigned char bDeInv;
    unsigned char bHsyncInv;
    unsigned char bVsyncInv;
    HalPnlRgbSwapType_e enChR;
    HalPnlRgbSwapType_e enChG;
    HalPnlRgbSwapType_e enChB;
    unsigned char bRgbMlSwap;
} HalPnlHwPolarityConfig_t;

typedef struct
{
    short unsigned int u16Vbp;
    short unsigned int u16Vfp;
    short unsigned int u16Vsa;
    short unsigned int u16Vact;
    short unsigned int u16Hbp;
    short unsigned int u16Hfp;
    short unsigned int u16Hsa;
    short unsigned int u16Hact;
} HalPnlHwMipiDsiConfig_t;

typedef struct
{
    short unsigned int u16HSyncWidth;
    short unsigned int u16HSyncBackPorch;
    short unsigned int u16VSyncWidth;
    short unsigned int u16VSyncBackPorch;
    short unsigned int u16HStart;
    short unsigned int u16VStart;
    short unsigned int u16HActive;
    short unsigned int u16VActive;
    short unsigned int u16HTotal;
    short unsigned int u16VTotal;
    long unsigned int u32Dclk;
} HalPnlUnifiedTgnTimingConfig_t;

typedef struct
{
    unsigned char u8InvDCLK;
    unsigned char u8InvDE;
    unsigned char u8InvHSync;
    unsigned char u8InvVSync;
} HalPnlUnifiedTgnPolarityConfig_t;

typedef struct
{
    unsigned char u8SwapChnR;
    unsigned char u8SwapChnG;
    unsigned char u8SwapChnB;
    unsigned char u8SwapRgbML;
} HalPnlUnifiedTgnRgbOutputSwapConfig_t;

typedef struct
{
    short unsigned int u16SpreadSpectrumStep;
    short unsigned int u16SpreadSpectrumSpan;
} HalPnlUnifiedTgnSpreadSpectrumConfig_t;

typedef struct
{
    const char *pPanelName;
    HalPnlLinkType_e eLinkType;
    unsigned char u8TgnTimingFlag;
    unsigned char u8TgnPolarityFlag;
    unsigned char u8TgnRgbSwapFlag;
    unsigned char u8TgnOutputBitMdFlag;
    unsigned char u8TgnFixedDclkFlag;
    unsigned char u8TgnSscFlag;
    unsigned char u8TgnPadMuxFlag;
    unsigned char u8MpdFlag;
    HalPnlUnifiedTgnTimingConfig_t stTgnTimingInfo;
    HalPnlUnifiedTgnPolarityConfig_t stTgnPolarityInfo;
    HalPnlUnifiedTgnRgbOutputSwapConfig_t stTgnRgbSwapInfo;
    HalPnlOutputFormatBitMode_e eOutputFormatBitMode;
    long unsigned int u32FDclk;
    HalPnlUnifiedTgnSpreadSpectrumConfig_t stTgnSscInfo;
    short unsigned int u16PadMux;
    HalPnlMipiDsiConfig_t stMpdInfo;
} HalPnlUnifiedParamConfig_t;

#endif
