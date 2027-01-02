#ifndef _MHAL_CHIP_COMMON_PANEL_DRV_MIPNL_PUB_MHAL_PNL_DATATYPE_H_
#define _MHAL_CHIP_COMMON_PANEL_DRV_MIPNL_PUB_MHAL_PNL_DATATYPE_H_

#include <linux/types.h>

typedef enum
{
    E_MHAL_PNL_LINK_TTL = 0,
    E_MHAL_PNL_LINK_LVDS = 1,
    E_MHAL_PNL_LINK_RSDS = 2,
    E_MHAL_PNL_LINK_MINILVDS = 3,
    E_MHAL_PNL_LINK_ANALOG_MINILVDS = 4,
    E_MHAL_PNL_LINK_DIGITAL_MINILVDS = 5,
    E_MHAL_PNL_LINK_MFC = 6,
    E_MHAL_PNL_LINK_DAC_I = 7,
    E_MHAL_PNL_LINK_DAC_P = 8,
    E_MHAL_PNL_LINK_PDPLVDS = 9,
    E_MHAL_PNL_LINK_EXT = 10,
    E_MHAL_PNL_LINK_MIPI_DSI = 11,
    E_MHAL_PNL_LINK_BT656 = 12,
    E_MHAL_PNL_LINK_BT601 = 13,
    E_MHAL_PNL_LINK_TTL_SPI_IF = 14,
} MhalPnlLinkType_e;

typedef enum
{
    E_MHAL_PNL_ASPECT_RATIO_4_3 = 0,
    E_MHAL_PNL_ASPECT_RATIO_WIDE = 1,
    E_MHAL_PNL_ASPECT_RATIO_OTHER = 2,
} MhalPnlAspectRatio_e;

typedef enum
{
    E_MHAL_PNL_TI_10BIT_MODE = 0,
    E_MHAL_PNL_TI_8BIT_MODE = 2,
    E_MHAL_PNL_TI_6BIT_MODE = 3,
} MhalPnlTiBitMode_e;

typedef enum
{
    E_MHAL_PNL_CHG_DCLK = 0,
    E_MHAL_PNL_CHG_HTOTAL = 1,
    E_MHAL_PNL_CHG_VTOTAL = 2,
} MhalPnlOutputTimingMode_e;

typedef enum
{
    E_MHAL_PNL_OUTPUT_10BIT_MODE = 0,
    E_MHAL_PNL_OUTPUT_6BIT_MODE = 1,
    E_MHAL_PNL_OUTPUT_8BIT_MODE = 2,
    E_MHAL_PNL_OUTPUT_565BIT_MODE = 3,
} MhalPnlOutputFormatBitMode_e;

typedef enum
{
    E_MHAL_PNL_CH_SWAP_0 = 0,
    E_MHAL_PNL_CH_SWAP_1 = 1,
    E_MHAL_PNL_CH_SWAP_2 = 2,
    E_MHAL_PNL_CH_SWAP_3 = 3,
    E_MHAL_PNL_CH_SWAP_4 = 4,
} MhalPnlChannelSwapType_e;

typedef enum
{
    E_MHAL_PNL_MIPI_DSI_CMD_MODE = 0,
    E_MHAL_PNL_MIPI_DSI_SYNC_PULSE = 1,
    E_MHAL_PNL_MIPI_DSI_SYNC_EVENT = 2,
    E_MHAL_PNL_MIPI_DSI_BURST_MODE = 3,
} MhalPnlMipiDsiCtrlMode_e;

typedef enum
{
    E_MHAL_PNL_MIPI_DSI_RGB565 = 0,
    E_MHAL_PNL_MIPI_DSI_RGB666 = 1,
    E_MHAL_PNL_MIPI_DSI_LOOSELY_RGB666 = 2,
    E_MHAL_PNL_MIPI_DSI_RGB888 = 3,
} MhalPnlMipiDsiFormat_e;

typedef enum
{
    E_MHAL_PNL_MIPI_DSI_LANE_NONE = 0,
    E_MHAL_PNL_MIPI_DSI_LANE_1 = 1,
    E_MHAL_PNL_MIPI_DSI_LANE_2 = 2,
    E_MHAL_PNL_MIPI_DSI_LANE_3 = 3,
    E_MHAL_PNL_MIPI_DSI_LANE_4 = 4,
} MhalPnlMipiDsiLaneMode_e;

typedef enum
{
    E_MHAL_PNL_MIPI_DSI_PACKET_TYPE_DCS = 0,
    E_MHAL_PNL_MIPI_DSI_PACKET_TYPE_GENERIC = 1,
} MhalPnlMipiDsiPacketType_e;

typedef struct
{
    const char *pPanelName;
    short unsigned int u32AlignmentDummy0;
    unsigned char u8Dither;
    MhalPnlLinkType_e eLinkType;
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
    MhalPnlAspectRatio_e ePanelAspectRatio;
    short unsigned int u16LVDSTxSwapValue;
    MhalPnlTiBitMode_e eTiBitMode;
    MhalPnlOutputFormatBitMode_e eOutputFormatBitMode;
    unsigned char u8SwapOdd_RG;
    unsigned char u8SwapEven_RG;
    unsigned char u8SwapOdd_GB;
    unsigned char u8SwapEven_GB;
    unsigned char u8DoubleClk;
    unsigned int u32MaxSET;
    unsigned int u32MinSET;
    MhalPnlOutputTimingMode_e eOutTimingMode;
    unsigned char u8NoiseDith;
    MhalPnlChannelSwapType_e eCh0;
    MhalPnlChannelSwapType_e eCh1;
    MhalPnlChannelSwapType_e eCh2;
    MhalPnlChannelSwapType_e eCh3;
    MhalPnlChannelSwapType_e eCh4;
    MhalPnlMipiDsiPacketType_e enPacketType;
} MhalPnlParamConfig_t;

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
    MhalPnlMipiDsiLaneMode_e enLaneNum;
    MhalPnlMipiDsiFormat_e enFormat;
    MhalPnlMipiDsiCtrlMode_e enCtrl;
    unsigned char *pu8CmdBuf;
    unsigned int u32CmdBufSize;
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
    MhalPnlMipiDsiPacketType_e enPacketType;
} MhalPnlMipiDsiConfig_t;

typedef struct
{
    bool bEn;
    short unsigned int u16Step;
    short unsigned int u16Span;
    short unsigned int u16Modulation;
    short unsigned int u16Deviation;
} MhalPnlSscConfig_t;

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
} MhalPnlTimingConfig_t;

typedef struct
{
    bool bEn;
} MhalPnlPowerConfig_t;

typedef struct
{
    bool bEn;
} MhalPnlBackLightOnOffConfig_t;

typedef struct
{
    short unsigned int u16Duty;
    short unsigned int u16Period;
} MhalPnlBackLightLevelConfig_t;

typedef struct
{
    short unsigned int u16Val;
} MhalPnlDrvCurrentConfig_t;

typedef struct
{
    bool bEn;
    short unsigned int u16R;
    short unsigned int u16G;
    short unsigned int u16B;
} MhalPnlTestPatternConfig_t;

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
    unsigned int u32Dclk;
    short unsigned int u16Dclk;
} MhalPnlUnifiedTgnTimingConfig_t;

typedef struct
{
    unsigned char u8InvDCLK;
    unsigned char u8InvDE;
    unsigned char u8InvHSync;
    unsigned char u8InvVSync;
} MhalPnlUnifiedTgnPolarityConfig_t;

typedef struct
{
    unsigned char u8SwapChnR;
    unsigned char u8SwapChnG;
    unsigned char u8SwapChnB;
    unsigned char u8SwapRgbML;
} MhalPnlUnifiedTgnRgbOutputSwapConfig_t;

typedef struct
{
    short unsigned int u16SpreadSpectrumStep;
    short unsigned int u16SpreadSpectrumSpan;
} MhalPnlUnifiedTgnSpreadSpectrumConfig_t;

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
    MhalPnlMipiDsiLaneMode_e enLaneNum;
    MhalPnlMipiDsiFormat_e enFormat;
    MhalPnlMipiDsiCtrlMode_e enCtrl;
    unsigned char *pu8CmdBuf;
    unsigned int u32CmdBufSize;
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
    unsigned char u8SwapCh0;
    unsigned char u8SwapCh1;
    unsigned char u8SwapCh2;
    unsigned char u8SwapCh3;
    unsigned char u8SwapCh4;
    MhalPnlMipiDsiPacketType_e enPacketType;
} MhalPnlUnifiedMipiDsiConfig_t;

typedef struct
{
    const char *pPanelName;
    MhalPnlLinkType_e eLinkType;
    unsigned char u8TgnTimingFlag;
    unsigned char u8TgnPolarityFlag;
    unsigned char u8TgnRgbSwapFlag;
    unsigned char u8TgnOutputBitMdFlag;
    unsigned char u8TgnFixedDclkFlag;
    unsigned char u8TgnSscFlag;
    unsigned char u8TgnPadMuxFlag;
    unsigned char u8MpdFlag;
    MhalPnlUnifiedTgnTimingConfig_t stTgnTimingInfo;
    MhalPnlUnifiedTgnPolarityConfig_t stTgnPolarityInfo;
    MhalPnlUnifiedTgnRgbOutputSwapConfig_t stTgnRgbSwapInfo;
    MhalPnlOutputFormatBitMode_e eOutputFormatBitMode;
    unsigned int u32FDclk;
    short unsigned int u16FDclk;
    MhalPnlUnifiedTgnSpreadSpectrumConfig_t stTgnSscInfo;
    short unsigned int u16PadMux;
    MhalPnlUnifiedMipiDsiConfig_t stMpdInfo;
} MhalPnlUnifiedParamConfig_t;

#endif
