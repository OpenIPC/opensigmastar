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
    E_MHAL_PNL_LINK_BT1120 = 14,
    E_MHAL_PNL_LINK_MCU_TYPE = 15,
    E_MHAL_PNL_LINK_SRGB = 16,
    E_MHAL_PNL_LINK_TTL_SPI_IF = 17,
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
    E_MHAL_PNL_RGB_DTYPE_RGB888 = 0,
    E_MHAL_PNL_RGB_DTYPE_RGB666 = 1,
    E_MHAL_PNL_RGB_DTYPE_RGB565 = 2,
    E_MHAL_PNL_RGB_DTYPE_RGB444 = 3,
    E_MHAL_PNL_RGB_DTYPE_RGB333 = 4,
    E_MHAL_PNL_RGB_DTYPE_RGB332 = 5,
    E_MHAL_PNL_RGB_DTYPE_BGR888 = 6,
    E_MHAL_PNL_RGB_DTYPE_BGR666 = 7,
    E_MHAL_PNL_RGB_DTYPE_BGR565 = 8,
    E_MHAL_PNL_RGB_DTYPE_BGR444 = 9,
    E_MHAL_PNL_RGB_DTYPE_BGR333 = 10,
    E_MHAL_PNL_RGB_DTYPE_BGR332 = 11,
    E_MHAL_PNL_RGB_DTYPE_YUV422_UY0VY1 = 12,
    E_MHAL_PNL_RGB_DTYPE_YUV422_VY0UY1 = 13,
    E_MHAL_PNL_RGB_DTYPE_YUV422_UY1VY0 = 14,
    E_MHAL_PNL_RGB_DTYPE_YUV422_VY1UY0 = 15,
    E_MHAL_PNL_RGB_DTYPE_YUV422_Y0UY1V = 16,
    E_MHAL_PNL_RGB_DTYPE_YUV422_Y0VY1U = 17,
    E_MHAL_PNL_RGB_DTYPE_YUV422_Y1UY0V = 18,
    E_MHAL_PNL_RGB_DTYPE_YUV422_Y1VY0U = 19,
} MhalPnlRgbDataType_e;

typedef enum
{
    E_MHAL_PNL_RGB_Delta_RGB_MODE = 0,
    E_MHAL_PNL_RGB_Delta_RBG_MODE = 1,
    E_MHAL_PNL_RGB_Delta_GRB_MODE = 2,
    E_MHAL_PNL_RGB_Delta_GBR_MODE = 3,
    E_MHAL_PNL_RGB_Delta_BRG_MODE = 4,
    E_MHAL_PNL_RGB_Delta_BGR_MODE = 5,
} MhalPnlRgbDeltaMode_e;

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
    E_MHAL_PNL_REG_SWAP_NONE = 0,
    E_MHAL_PNL_RGB_SWAP_R = 1,
    E_MHAL_PNL_RGB_SWAP_G = 2,
    E_MHAL_PNL_RGB_SWAP_B = 3,
} MhalPnlRgbSwapType_e;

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

typedef enum
{
    E_MHAL_LCD_MCU_68SYS = 0,
    E_MHAL_LCD_MCU_80SYS = 1,
} MhalPnlMcuType;

typedef enum
{
    E_MHAL_MCU_RGB565_BUS16_CFG = 0,
    E_MHAL_MCU_RGB444_BUS16_CFG = 1,
    E_MHAL_MCU_RGB666_BUS16_CFG = 2,
    E_MHAL_MCU_RGB888_BUS8_CFG = 3,
    E_MHAL_MCU_RGB332_BUS8_CFG = 4,
    E_MHAL_MCU_RGB444_BUS8_CFG = 5,
    E_MHAL_MCU_RGB666_BUS8_CFG = 6,
    E_MHAL_MCU_RGB565_BUS8_CFG = 7,
    E_MHAL_MCU_RGB666_BUS18_CFG = 8,
    E_MHAL_MCU_RGB666_BUS18_9_9_CFG = 9,
    E_MHAL_MCU_RGB666_BUS18_2_16_CFG = 10,
    E_MHAL_MCU_RGB666_BUS18_16_2_CFG = 11,
    E_MHAL_MCU_RGB24_BUS18_16_8_CFG = 12,
    E_MHAL_MCU_RGB24_BUS18_8_16_CFG = 13,
    E_MHAL_MCU_RGB18_BUS8_2_8_8_CFG = 14,
    E_MHAL_MCU_RGB666_BUS8_2_7_CFG = 15,
    E_MHAL_MCU_RGB444_B12_EXT_B16_CFG = 16,
    E_MHAL_MCU_RGB444_B15_4_CFG = 17,
    E_MHAL_MCU_RGBB9_9_17_CFG = 18,
    E_MHAL_MCU_CFG_NOT_SUPPORT = 19,
} MhalPnlMcuDataBusCfg;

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
    u32 *pu32CmdBuf;
    u32 u32CmdBufSize;
} MhalPnlUnifiedMcuAutoCmdConfig_t;

typedef struct
{
    u32 *pu32CmdBuf;
    u32 u32CmdBufSize;
} MhalPnlUnifiedMcuInitCmdConfig_t;

typedef struct
{
    u32 u32HActive;
    u32 u32VActive;
    u8 u8WRCycleCnt;
    u8 u8CSLeadWRCycleCnt;
    u8 u8RSLeadCSCycleCnt;
    MhalPnlMcuType enMcuType;
    MhalPnlMcuDataBusCfg enMcuDataBusCfg;
    MhalPnlUnifiedMcuInitCmdConfig_t stMcuInitCmd;
    MhalPnlUnifiedMcuAutoCmdConfig_t stMcuAutoCmd;
} MhalPnlUnifiedMcuConfig_t;

typedef struct
{
    u8 u8RgbDswap;
    MhalPnlRgbDataType_e eRgbDtype;
} MhalPnlUnifiedRgbDataConfig_t;

typedef struct
{
    MhalPnlRgbDeltaMode_e eOddLine;
    MhalPnlRgbDeltaMode_e eEvenLine;
} MhalPnlUnifiedRgbDeltaConfig_t;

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
    u8 u8McuPhaseFlag;
    u8 u8McuPolarityFlag;
    u8 u8McuRsPolarityFlag;
    u8 u8McuConfigFlag;
    u8 u8RgbDataFlag;
    u8 u8RgbDeltaMdFlag;
    u8 u8MpdFlag;
    MhalPnlUnifiedTgnTimingConfig_t stTgnTimingInfo;
    MhalPnlUnifiedTgnPolarityConfig_t stTgnPolarityInfo;
    MhalPnlUnifiedTgnRgbOutputSwapConfig_t stTgnRgbSwapInfo;
    MhalPnlOutputFormatBitMode_e eOutputFormatBitMode;
    u32 u32FDclk;
    u16 u16FDclk;
    MhalPnlUnifiedTgnSpreadSpectrumConfig_t stTgnSscInfo;
    u16 u16PadMux;
    u8 u8McuPhase;
    u8 u8McuPolarity;
    u8 u8McuRsPolarity;
    MhalPnlUnifiedMcuConfig_t stMcuInfo;
    MhalPnlUnifiedRgbDataConfig_t stRgbDataInfo;
    MhalPnlUnifiedRgbDeltaConfig_t stRgbDeltaInfo;
    MhalPnlUnifiedMipiDsiConfig_t stMpdInfo;
} MhalPnlUnifiedParamConfig_t;

#endif
