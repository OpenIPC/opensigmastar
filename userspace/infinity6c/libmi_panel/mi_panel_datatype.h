#ifndef _MI_PANEL_DATATYPE_H_
#define _MI_PANEL_DATATYPE_H_

#include "mi_common_datatype.h"

#define MI_ERR_PANEL_NULL_PTR MI_DEF_ERR(E_MI_MODULE_ID_PANEL, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NULL_PTR)

typedef enum
{
    E_MI_PNL_MIPI_DSI_LANE_NONE,
    E_MI_PNL_MIPI_DSI_LANE_1,
    E_MI_PNL_MIPI_DSI_LANE_2,
    E_MI_PNL_MIPI_DSI_LANE_3,
    E_MI_PNL_MIPI_DSI_LANE_4,
} MI_PANEL_MipiDsiLaneMode_e;

typedef enum
{
    E_MI_PNL_MIPI_DSI_RGB565,
    E_MI_PNL_MIPI_DSI_RGB666,
    E_MI_PNL_MIPI_DSI_LOOSELY_RGB666,
    E_MI_PNL_MIPI_DSI_RGB888,
} MI_PANEL_MipiDsiFormat_e;

typedef enum
{
    E_MI_PNL_MIPI_DSI_CMD_MODE,
    E_MI_PNL_MIPI_DSI_SYNC_PULSE,
    E_MI_PNL_MIPI_DSI_SYNC_EVENT,
    E_MI_PNL_MIPI_DSI_BURST_MODE,
} MI_PANEL_MipiDsiCtrlMode_e;

typedef enum
{
    E_MI_PNL_INTF_TTL,
    E_MI_PNL_INTF_LVDS,
    E_MI_PNL_INTF_RSDS,
    E_MI_PNL_INTF_MINILVDS,
    E_MI_PNL_INTF_ANALOG_MINILVDS,
    E_MI_PNL_INTF_DIGITAL_MINILVDS,
    E_MI_PNL_INTF_MFC,
    E_MI_PNL_INTF_DAC_I,
    E_MI_PNL_INTF_DAC_P,
    E_MI_PNL_INTF_PDPLVDS,
    E_MI_PNL_INTF_EXT,
    E_MI_PNL_INTF_MIPI_DSI,
    E_MI_PNL_INTF_BT656,
    E_MI_PNL_INTF_BT601,
    E_MI_PNL_INTF_BT1120,
    E_MI_PNL_INTF_MCU_TYPE,
    E_MI_PNL_INTF_SRGB,
    E_MI_PNL_INTF_TTL_SPI_IF,
    E_MI_PNL_INTF_BT1120_DDR,
    E_MI_PNL_INTF_MAX,
} MI_PANEL_IntfType_e;

typedef enum
{
    E_MI_PNL_ASPECT_RATIO_4_3,
    E_MI_PNL_ASPECT_RATIO_WIDE,
    E_MI_PNL_ASPECT_RATIO_OTHER,
} MI_PANEL_AspectRatio_e;

typedef enum
{
    E_MI_PNL_TI_10BIT_MODE,
    E_MI_PNL_TI_8BIT_MODE = 2,
    E_MI_PNL_TI_6BIT_MODE,
} MI_PANEL_TiBitMode_e;

typedef enum
{
    E_MI_PNL_OUTPUT_10BIT_MODE,
    E_MI_PNL_OUTPUT_6BIT_MODE,
    E_MI_PNL_OUTPUT_8BIT_MODE,
    E_MI_PNL_OUTPUT_565BIT_MODE,
} MI_PANEL_OutputFormatBitMode_e;

typedef enum
{
    E_MI_PNL_CHG_DCLK,
    E_MI_PNL_CHG_HTOTAL,
    E_MI_PNL_CHG_VTOTAL,
} MI_PANEL_OutputTimingMode_e;

typedef enum
{
    E_MI_PNL_CH_SWAP_0,
    E_MI_PNL_CH_SWAP_1,
    E_MI_PNL_CH_SWAP_2,
    E_MI_PNL_CH_SWAP_3,
    E_MI_PNL_CH_SWAP_4,
} MI_PANEL_ChannelSwapType_e;

typedef enum
{
    E_MI_PNL_MIPI_DSI_PACKET_TYPE_DCS,
    E_MI_PNL_MIPI_DSI_PACKET_TYPE_GENERIC,
} MI_PANEL_MipiDsiPacketType_e;

typedef struct
{
    MI_BOOL bEn;
} MI_PANEL_PowerConfig_t;

typedef struct
{
    MI_BOOL bEn;
    MI_U16 u16Duty;
    MI_U16 u16Period;
} MI_PANEL_BackLightConfig_t;

typedef struct
{
    MI_BOOL bEn;
    MI_U16 u16Freq;
    MI_U16 u16Ratio;
} MI_PANEL_SscConfig_t;

typedef struct
{
    MI_U8 u8HsTrail;
    MI_U8 u8HsPrpr;
    MI_U8 u8HsZero;
    MI_U8 u8ClkHsPrpr;
    MI_U8 u8ClkHsExit;
    MI_U8 u8ClkTrail;
    MI_U8 u8ClkZero;
    MI_U8 u8ClkHsPost;
    MI_U8 u8DaHsExit;
    MI_U8 u8ContDet;
    MI_U8 u8Lpx;
    MI_U8 u8TaGet;
    MI_U8 u8TaSure;
    MI_U8 u8TaGo;
    MI_U16 u16Hactive;
    MI_U16 u16Hpw;
    MI_U16 u16Hbp;
    MI_U16 u16Hfp;
    MI_U16 u16Vactive;
    MI_U16 u16Vpw;
    MI_U16 u16Vbp;
    MI_U16 u16Vfp;
    MI_U16 u16Bllp;
    MI_U16 u16Fps;
    MI_PANEL_MipiDsiLaneMode_e enLaneNum;
    MI_PANEL_MipiDsiFormat_e enformat;
    MI_PANEL_MipiDsiCtrlMode_e enCtrl;
    MI_U8 *pu8CmdBuf;
    MI_U32 u32CmdBufSize;
    MI_U8 u8SyncCalibrate;
    MI_U16 u16VirHsyncSt;
    MI_U16 u16VirHsyncEnd;
    MI_U16 u16VsyncRef;
    MI_U16 u16DataClkSkew;
    MI_U8 u8PolCh0;
    MI_U8 u8PolCh1;
    MI_U8 u8PolCh2;
    MI_U8 u8PolCh3;
    MI_U8 u8PolCh4;
    MI_PANEL_MipiDsiPacketType_e ePacketType;
} MI_PANEL_MipiDsiConfig_t;

typedef struct
{
    MI_U16 u16HSyncWidth;
    MI_U16 u16HSyncBackPorch;
    MI_U16 u16HSyncFrontPorch;
    MI_U16 u16VSyncWidth;
    MI_U16 u16VSyncBackPorch;
    MI_U16 u16VSyncFrontPorch;
    MI_U16 u16HStart;
    MI_U16 u16VStart;
    MI_U16 u16Height;
    MI_U16 u16Width;
    MI_U16 u16HTotal;
    MI_U16 u16VTotal;
    MI_U16 u16Dclk;
} MI_PANEL_TimingConfig_t;

typedef struct
{
    MI_U16 u16DrvCurrent;
} MI_PANEL_DrvCurrentConfig_t;

typedef struct
{
    MI_BOOL bEn;
    MI_U16 u16R;
    MI_U16 u16G;
    MI_U16 u16B;
} MI_PANEL_TestPatternConfig_t;

typedef struct
{
    const char *pPanelName;
    MI_U8 u8Dither;
    MI_PANEL_IntfType_e eIntfType;
    MI_U8 u8DualPort;
    MI_U8 u8SwapPort;
    MI_U8 u8SwapOdd_ML;
    MI_U8 u8SwapEven_ML;
    MI_U8 u8SwapOdd_RB;
    MI_U8 u8SwapEven_RB;
    MI_U8 u8SwapLVDS_POL;
    MI_U8 u8SwapLVDS_CH;
    MI_U8 u8PDP10BIT;
    MI_U8 u8LVDS_TI_MODE;
    MI_U8 u8DCLKDelay;
    MI_U8 u8InvDCLK;
    MI_U8 u8InvDE;
    MI_U8 u8InvHSync;
    MI_U8 u8InvVSync;
    MI_U8 u8DCKLCurrent;
    MI_U8 u8DECurrent;
    MI_U8 u8ODDDataCurrent;
    MI_U8 u8EvenDataCurrent;
    MI_U16 u16OnTiming1;
    MI_U16 u16OnTiming2;
    MI_U16 u16OffTiming1;
    MI_U16 u16OffTiming2;
    MI_U16 u16HSyncWidth;
    MI_U16 u16HSyncBackPorch;
    MI_U16 u16VSyncWidth;
    MI_U16 u16VSyncBackPorch;
    MI_U16 u16HStart;
    MI_U16 u16VStart;
    MI_U16 u16Width;
    MI_U16 u16Height;
    MI_U16 u16MaxHTotal;
    MI_U16 u16HTotal;
    MI_U16 u16MinHTotal;
    MI_U16 u16MaxVTotal;
    MI_U16 u16VTotal;
    MI_U16 u16MinVTotal;
    MI_U16 u16MaxDCLK;
    MI_U16 u16DCLK;
    MI_U16 u16MinDCLK;
    MI_U16 u16SpreadSpectrumStep;
    MI_U16 u16SpreadSpectrumSpan;
    MI_U8 u8PwmPeriodL;
    MI_U8 u8PwmPeriodH;
    MI_U8 u8PwmDuty;
    MI_U8 u8DeinterMode;
    MI_PANEL_AspectRatio_e ePanelAspectRatio;
    MI_U16 u16LVDSTxSwapValue;
    MI_PANEL_TiBitMode_e eTiBitMode;
    MI_PANEL_OutputFormatBitMode_e eOutputFormatBitMode;
    MI_U8 u8SwapOdd_RG;
    MI_U8 u8SwapEven_RG;
    MI_U8 u8SwapOdd_GB;
    MI_U8 u8SwapEven_GB;
    MI_U8 u8DoubleClk;
    MI_U32 u32MaxSET;
    MI_U32 u32MinSET;
    MI_PANEL_OutputTimingMode_e eOutTimingMode;
    MI_U8 u8NoiseDith;
    MI_PANEL_ChannelSwapType_e eCh0;
    MI_PANEL_ChannelSwapType_e eCh1;
    MI_PANEL_ChannelSwapType_e eCh2;
    MI_PANEL_ChannelSwapType_e eCh3;
    MI_PANEL_ChannelSwapType_e eCh4;
} MI_PANEL_ParamConfig_t;

typedef struct MI_PANEL_InitParam_s
{
    MI_PANEL_IntfType_e eIntfType;
} MI_PANEL_InitParam_t;

#endif
