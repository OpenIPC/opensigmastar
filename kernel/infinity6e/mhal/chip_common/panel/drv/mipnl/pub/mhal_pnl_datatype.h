#ifndef _CHIP_COMMON_PANEL_DRV_MIPNL_PUB_MHAL_PNL_DATATYPE_H_
#define _CHIP_COMMON_PANEL_DRV_MIPNL_PUB_MHAL_PNL_DATATYPE_H_

#include "int-ll64.h"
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
    u16 u32AlignmentDummy0;
    u8 u8Dither;
    MhalPnlLinkType_e eLinkType;
    u8 u8DualPort;
    u8 u8SwapPort;
    u8 u8SwapOdd_ML;
    u8 u8SwapEven_ML;
    u8 u8SwapOdd_RB;
    u8 u8SwapEven_RB;
    u8 u8SwapLVDS_POL;
    u8 u8SwapLVDS_CH;
    u8 u8PDP10BIT;
    u8 u8LVDS_TI_MODE;
    u8 u8DCLKDelay;
    u8 u8InvDCLK;
    u8 u8InvDE;
    u8 u8InvHSync;
    u8 u8InvVSync;
    u8 u8DCKLCurrent;
    u8 u8DECurrent;
    u8 u8ODDDataCurrent;
    u8 u8EvenDataCurrent;
    u16 u16OnTiming1;
    u16 u16OnTiming2;
    u16 u16OffTiming1;
    u16 u16OffTiming2;
    u16 u16HSyncWidth;
    u16 u16HSyncBackPorch;
    u16 u16VSyncWidth;
    u16 u16VSyncBackPorch;
    u16 u16HStart;
    u16 u16VStart;
    u16 u16Width;
    u16 u16Height;
    u16 u16MaxHTotal;
    u16 u16HTotal;
    u16 u16MinHTotal;
    u16 u16MaxVTotal;
    u16 u16VTotal;
    u16 u16MinVTotal;
    u16 u16MaxDCLK;
    u16 u16DCLK;
    u16 u16MinDCLK;
    u16 u16SpreadSpectrumStep;
    u16 u16SpreadSpectrumSpan;
    u8 u8PwmPeriodL;
    u8 u8PwmPeriodH;
    u8 u8PwmDuty;
    u8 u8DeinterMode;
    MhalPnlAspectRatio_e ePanelAspectRatio;
    u16 u16LVDSTxSwapValue;
    MhalPnlTiBitMode_e eTiBitMode;
    MhalPnlOutputFormatBitMode_e eOutputFormatBitMode;
    u8 u8SwapOdd_RG;
    u8 u8SwapEven_RG;
    u8 u8SwapOdd_GB;
    u8 u8SwapEven_GB;
    u8 u8DoubleClk;
    u32 u32MaxSET;
    u32 u32MinSET;
    MhalPnlOutputTimingMode_e eOutTimingMode;
    u8 u8NoiseDith;
    MhalPnlChannelSwapType_e eCh0;
    MhalPnlChannelSwapType_e eCh1;
    MhalPnlChannelSwapType_e eCh2;
    MhalPnlChannelSwapType_e eCh3;
    MhalPnlChannelSwapType_e eCh4;
    MhalPnlMipiDsiPacketType_e enPacketType;
} MhalPnlParamConfig_t;

typedef struct
{
    u8 u8HsTrail;
    u8 u8HsPrpr;
    u8 u8HsZero;
    u8 u8ClkHsPrpr;
    u8 u8ClkHsExit;
    u8 u8ClkTrail;
    u8 u8ClkZero;
    u8 u8ClkHsPost;
    u8 u8DaHsExit;
    u8 u8ContDet;
    u8 u8Lpx;
    u8 u8TaGet;
    u8 u8TaSure;
    u8 u8TaGo;
    u16 u16Hactive;
    u16 u16Hpw;
    u16 u16Hbp;
    u16 u16Hfp;
    u16 u16Vactive;
    u16 u16Vpw;
    u16 u16Vbp;
    u16 u16Vfp;
    u16 u16Bllp;
    u16 u16Fps;
    MhalPnlMipiDsiLaneMode_e enLaneNum;
    MhalPnlMipiDsiFormat_e enFormat;
    MhalPnlMipiDsiCtrlMode_e enCtrl;
    u8 *pu8CmdBuf;
    u32 u32CmdBufSize;
    u8 u8SyncCalibrate;
    u16 u16VirHsyncSt;
    u16 u16VirHsyncEnd;
    u16 u16VsyncRef;
    u16 u16DataClkSkew;
    u8 u8PolCh0;
    u8 u8PolCh1;
    u8 u8PolCh2;
    u8 u8PolCh3;
    u8 u8PolCh4;
    MhalPnlMipiDsiPacketType_e enPacketType;
} MhalPnlMipiDsiConfig_t;

typedef struct
{
    bool bEn;
    u16 u16Step;
    u16 u16Span;
    u16 u16Modulation;
    u16 u16Deviation;
} MhalPnlSscConfig_t;

typedef struct
{
    u16 u16HSyncWidth;
    u16 u16HSyncBackPorch;
    u16 u16HSyncFrontPorch;
    u16 u16VSyncWidth;
    u16 u16VSyncBackPorch;
    u16 u16VSyncFrontPorch;
    u16 u16HStart;
    u16 u16VStart;
    u16 u16HActive;
    u16 u16VActive;
    u16 u16HTotal;
    u16 u16VTotal;
    u16 u16Dclk;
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
    u16 u16Duty;
    u16 u16Period;
} MhalPnlBackLightLevelConfig_t;

typedef struct
{
    u16 u16Val;
} MhalPnlDrvCurrentConfig_t;

typedef struct
{
    bool bEn;
    u16 u16R;
    u16 u16G;
    u16 u16B;
} MhalPnlTestPatternConfig_t;

typedef struct
{
    u16 u16HSyncWidth;
    u16 u16HSyncBackPorch;
    u16 u16VSyncWidth;
    u16 u16VSyncBackPorch;
    u16 u16HStart;
    u16 u16VStart;
    u16 u16HActive;
    u16 u16VActive;
    u16 u16HTotal;
    u16 u16VTotal;
    u32 u32Dclk;
    u16 u16Dclk;
} MhalPnlUnifiedTgnTimingConfig_t;

typedef struct
{
    u8 u8InvDCLK;
    u8 u8InvDE;
    u8 u8InvHSync;
    u8 u8InvVSync;
} MhalPnlUnifiedTgnPolarityConfig_t;

typedef struct
{
    u8 u8SwapChnR;
    u8 u8SwapChnG;
    u8 u8SwapChnB;
    u8 u8SwapRgbML;
} MhalPnlUnifiedTgnRgbOutputSwapConfig_t;

typedef struct
{
    u16 u16SpreadSpectrumStep;
    u16 u16SpreadSpectrumSpan;
} MhalPnlUnifiedTgnSpreadSpectrumConfig_t;

typedef struct
{
    u8 u8HsTrail;
    u8 u8HsPrpr;
    u8 u8HsZero;
    u8 u8ClkHsPrpr;
    u8 u8ClkHsExit;
    u8 u8ClkTrail;
    u8 u8ClkZero;
    u8 u8ClkHsPost;
    u8 u8DaHsExit;
    u8 u8ContDet;
    u8 u8Lpx;
    u8 u8TaGet;
    u8 u8TaSure;
    u8 u8TaGo;
    u16 u16Hactive;
    u16 u16Hpw;
    u16 u16Hbp;
    u16 u16Hfp;
    u16 u16Vactive;
    u16 u16Vpw;
    u16 u16Vbp;
    u16 u16Vfp;
    u16 u16Bllp;
    u16 u16Fps;
    MhalPnlMipiDsiLaneMode_e enLaneNum;
    MhalPnlMipiDsiFormat_e enFormat;
    MhalPnlMipiDsiCtrlMode_e enCtrl;
    u8 *pu8CmdBuf;
    u32 u32CmdBufSize;
    u8 u8SyncCalibrate;
    u16 u16VirHsyncSt;
    u16 u16VirHsyncEnd;
    u16 u16VsyncRef;
    u16 u16DataClkSkew;
    u8 u8PolCh0;
    u8 u8PolCh1;
    u8 u8PolCh2;
    u8 u8PolCh3;
    u8 u8PolCh4;
    u8 u8SwapCh0;
    u8 u8SwapCh1;
    u8 u8SwapCh2;
    u8 u8SwapCh3;
    u8 u8SwapCh4;
    MhalPnlMipiDsiPacketType_e enPacketType;
} MhalPnlUnifiedMipiDsiConfig_t;

typedef struct
{
    const char *pPanelName;
    MhalPnlLinkType_e eLinkType;
    u8 u8TgnTimingFlag;
    u8 u8TgnPolarityFlag;
    u8 u8TgnRgbSwapFlag;
    u8 u8TgnOutputBitMdFlag;
    u8 u8TgnFixedDclkFlag;
    u8 u8TgnSscFlag;
    u8 u8TgnPadMuxFlag;
    u8 u8MpdFlag;
    MhalPnlUnifiedTgnTimingConfig_t stTgnTimingInfo;
    MhalPnlUnifiedTgnPolarityConfig_t stTgnPolarityInfo;
    MhalPnlUnifiedTgnRgbOutputSwapConfig_t stTgnRgbSwapInfo;
    MhalPnlOutputFormatBitMode_e eOutputFormatBitMode;
    u32 u32FDclk;
    u16 u16FDclk;
    MhalPnlUnifiedTgnSpreadSpectrumConfig_t stTgnSscInfo;
    u16 u16PadMux;
    MhalPnlUnifiedMipiDsiConfig_t stMpdInfo;
} MhalPnlUnifiedParamConfig_t;

#endif
