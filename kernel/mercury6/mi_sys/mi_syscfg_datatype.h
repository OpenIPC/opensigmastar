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

typedef enum
{
    E_MAPI_PNL_INTF_TTL = 0,
    E_MAPI_PNL_INTF_LVDS = 1,
    E_MAPI_PNL_INTF_RSDS = 2,
    E_MAPI_PNL_INTF_MINILVDS = 3,
    E_MAPI_PNL_INTF_ANALOG_MINILVDS = 4,
    E_MAPI_PNL_INTF_DIGITAL_MINILVDS = 5,
    E_MAPI_PNL_INTF_MFC = 6,
    E_MAPI_PNL_INTF_DAC_I = 7,
    E_MAPI_PNL_INTF_DAC_P = 8,
    E_MAPI_PNL_INTF_PDPLVDS = 9,
    E_MAPI_PNL_INTF_EXT = 10,
    E_MAPI_PNL_INTF_MIPI_DSI = 11,
    E_MAPI_PNL_INTF_BT656 = 12,
    E_MAPI_PNL_INTF_BT601 = 13,
    E_MAPI_PNL_INTF_BT1120 = 14,
    E_MAPI_PNL_INTF_MCU_TYPE = 15,
    E_MAPI_PNL_INTF_SRGB = 16,
    E_MAPI_PNL_INTF_TTL_SPI_IF = 17,
} MAPI_PNL_INTF_TYPE;

typedef enum
{
    E_MAPI_OUTPUT_10BIT_MODE = 0,
    E_MAPI_OUTPUT_6BIT_MODE = 1,
    E_MAPI_OUTPUT_8BIT_MODE = 2,
    E_MAPI_OUTPUT_565BIT_MODE = 3,
} MAPI_PNL_OUTPUTFORMAT_BITMODE;

typedef enum
{
    DISPLAYTIMING_MIN = 0,
    DISPLAYTIMING_DACOUT_DEFAULT = 0,
    DISPLAYTIMING_DACOUT_FULL_HD = 1,
    DISPLAYTIMING_DACOUT_480I = 2,
    DISPLAYTIMING_DACOUT_480P = 3,
    DISPLAYTIMING_DACOUT_576I = 4,
    DISPLAYTIMING_DACOUT_576P = 5,
    DISPLAYTIMING_DACOUT_800x600P = 6,
    DISPLAYTIMING_DACOUT_720P_50 = 7,
    DISPLAYTIMING_DACOUT_720P_60 = 8,
    DISPLAYTIMING_DACOUT_1080P_24 = 9,
    DISPLAYTIMING_DACOUT_1080P_25 = 10,
    DISPLAYTIMING_DACOUT_1080P_30 = 11,
    DISPLAYTIMING_DACOUT_1080I_50 = 12,
    DISPLAYTIMING_DACOUT_1080P_50 = 13,
    DISPLAYTIMING_DACOUT_1080I_60 = 14,
    DISPLAYTIMING_DACOUT_1080P_60 = 15,
    DISPLAYTIMING_DACOUT_1440P_50 = 16,
    DISPLAYTIMING_DACOUT_1470P_24 = 17,
    DISPLAYTIMING_DACOUT_1470P_30 = 18,
    DISPLAYTIMING_DACOUT_1470P_60 = 19,
    DISPLAYTIMING_DACOUT_2205P_24 = 20,
    DISPLAYTIMING_DACOUT_2K2KP_24 = 21,
    DISPLAYTIMING_DACOUT_2K2KP_25 = 22,
    DISPLAYTIMING_DACOUT_2K2KP_30 = 23,
    DISPLAYTIMING_DACOUT_2K2KP_60 = 24,
    DISPLAYTIMING_DACOUT_4K540P_240 = 25,
    DISPLAYTIMING_DACOUT_4K1KP_30 = 26,
    DISPLAYTIMING_DACOUT_4K1KP_60 = 27,
    DISPLAYTIMING_DACOUT_4K1KP_120 = 28,
    DISPLAYTIMING_DACOUT_4K2KP_24 = 29,
    DISPLAYTIMING_DACOUT_4K2KP_25 = 30,
    DISPLAYTIMING_DACOUT_4K2KP_30 = 31,
    DISPLAYTIMING_DACOUT_4K2KP_50 = 32,
    DISPLAYTIMING_DACOUT_4K2KP_60 = 33,
    DISPLAYTIMING_DACOUT_4096P_24 = 34,
    DISPLAYTIMING_DACOUT_4096P_25 = 35,
    DISPLAYTIMING_DACOUT_4096P_30 = 36,
    DISPLAYTIMING_DACOUT_4096P_50 = 37,
    DISPLAYTIMING_DACOUT_4096P_60 = 38,
    DISPLAYTIMING_VGAOUT_640x480P_60 = 39,
    DISPLAYTIMING_VGAOUT_1280x720P_60 = 40,
    DISPLAYTIMING_VGAOUT_1024x768P_60 = 41,
    DISPLAYTIMING_VGAOUT_1366x768P_60 = 42,
    DISPLAYTIMING_VGAOUT_1280x800P_60 = 43,
    DISPLAYTIMING_VGAOUT_1280x1024P_60 = 44,
    DISPLAYTIMING_VGAOUT_1440x900P_60 = 45,
    DISPLAYTIMING_VGAOUT_1600x1200P_60 = 46,
    DISPLAYTIMING_VGAOUT_1680x1050P_60 = 47,
    DISPLAYTIMING_VGAOUT_1920x1080P_60 = 48,
    DISPLAYTIMING_TTLOUT_480X272_60 = 49,
    DISPLAYTIMING_DACOUT_4K2KP_120 = 50,
    DISPLAYTIMING_USER = 51,
    DISPLAYTIMING_MAX_NUM = 52,
} EN_DISPLAYTIMING_RES_TYPE;

typedef enum
{
    E_MAPI_MIPI_DSI_LANE_NONE = 0,
    E_MAPI_MIPI_DSI_LANE_1 = 1,
    E_MAPI_MIPI_DSI_LANE_2 = 2,
    E_MAPI_MIPI_DSI_LANE_3 = 3,
    E_MAPI_MIPI_DSI_LANE_4 = 4,
} MAPI_PNL_MIPI_DSI_LANE_MODE;

typedef enum
{
    E_MAPI_MIPI_DSI_RGB565 = 0,
    E_MAPI_MIPI_DSI_RGB666 = 1,
    E_MAPI_MIPI_DSI_LOOSELY_RGB666 = 2,
    E_MAPI_MIPI_DSI_RGB888 = 3,
} MAPI_PNL_MIPI_DSI_FORMAT;

typedef enum
{
    E_MAPI_MIPI_DSI_CMD_MODE = 0,
    E_MAPI_MIPI_DSI_SYNC_PULSE = 1,
    E_MAPI_MIPI_DSI_SYNC_EVENT = 2,
    E_MAPI_MIPI_DSI_BURST_MODE = 3,
} MAPI_PNL_MIPI_DSI_CTRL_MODE;

typedef enum
{
    E_MAPI_MIPI_DSI_PACKET_TYPE_DCS = 0,
    E_MAPI_MIPI_DSI_PACKET_TYPE_GENERIC = 1,
} MAPI_PNL_MIPI_DSI_PACKET_TYPE;

typedef enum
{
    E_MAPI_PNL_RGB_DTYPE_RGB888 = 0,
    E_MAPI_PNL_RGB_DTYPE_RGB666 = 1,
    E_MAPI_PNL_RGB_DTYPE_RGB565 = 2,
    E_MAPI_PNL_RGB_DTYPE_RGB444 = 3,
    E_MAPI_PNL_RGB_DTYPE_RGB333 = 4,
    E_MAPI_PNL_RGB_DTYPE_RGB332 = 5,
    E_MAPI_PNL_RGB_DTYPE_BGR888 = 6,
    E_MAPI_PNL_RGB_DTYPE_BGR666 = 7,
    E_MAPI_PNL_RGB_DTYPE_BGR565 = 8,
    E_MAPI_PNL_RGB_DTYPE_BGR444 = 9,
    E_MAPI_PNL_RGB_DTYPE_BGR333 = 10,
    E_MAPI_PNL_RGB_DTYPE_BGR332 = 11,
    E_MAPI_PNL_RGB_DTYPE_YUV422_UY0VY1 = 12,
    E_MAPI_PNL_RGB_DTYPE_YUV422_VY0UY1 = 13,
    E_MAPI_PNL_RGB_DTYPE_YUV422_UY1VY0 = 14,
    E_MAPI_PNL_RGB_DTYPE_YUV422_VY1UY0 = 15,
    E_MAPI_PNL_RGB_DTYPE_YUV422_Y0UY1V = 16,
    E_MAPI_PNL_RGB_DTYPE_YUV422_Y0VY1U = 17,
    E_MAPI_PNL_RGB_DTYPE_YUV422_Y1UY0V = 18,
    E_MAPI_PNL_RGB_DTYPE_YUV422_Y1VY0U = 19,
} MAPI_PNL_RGB_DATA_TYPE;

typedef enum
{
    E_MAPI_PNL_RGB_DELTA_RGB_MODE = 0,
    E_MAPI_PNL_RGB_DELTA_RBG_MODE = 1,
    E_MAPI_PNL_RGB_DELTA_GRB_MODE = 2,
    E_MAPI_PNL_RGB_DELTA_GBR_MODE = 3,
    E_MAPI_PNL_RGB_DELTA_BRG_MODE = 4,
    E_MAPI_PNL_RGB_DELTA_BGR_MODE = 5,
} MAPI_PNL_RGB_DELTA_MODE;

typedef struct
{
    MI_U16 wPanelHSyncWidth;
    MI_U16 wPanelHSyncBackPorch;
    MI_U16 wPanelVSyncWidth;
    MI_U16 wPanelVBackPorch;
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
    MI_U32 wPanelMaxDCLK;
    MI_U32 wPanelDCLK;
    MI_U32 wPanelMinDCLK;
} PanelTgnTimingCfg_t;

typedef struct
{
    MI_U8 bPanelInvDCLK;
    MI_U8 bPanelInvDE;
    MI_U8 bPanelInvHSync;
    MI_U8 bPanelInvVSync;
} PanelTgnPolarityCfg_t;

typedef struct
{
    MI_U8 ucPanelSwapChnR;
    MI_U8 ucPanelSwapChnG;
    MI_U8 ucPanelSwapChnB;
    MI_U8 ucPanelSwapRgbML;
} PanelTgnRgbOuputSwapCfg_t;

typedef struct
{
    MI_U16 wSpreadSpectrumStep;
    MI_U16 wSpreadSpectrumSpan;
} PanelTgnSpreadSpectrumCfg_t;

typedef struct
{
    MI_U16 wHsTrail;
    MI_U16 wHsPrpr;
    MI_U16 wHsZero;
    MI_U16 wClkHsPrpr;
    MI_U16 wClkHsExit;
    MI_U16 wClkTrail;
    MI_U16 wClkZero;
    MI_U16 wClkHsPost;
    MI_U16 wDaHsExit;
    MI_U16 wContDet;
    MI_U16 wLpx;
    MI_U16 wTaGet;
    MI_U16 wTaSure;
    MI_U16 wTaGo;
    MI_U16 wHactive;
    MI_U16 wHpw;
    MI_U16 wHbp;
    MI_U16 wHfp;
    MI_U16 wVactive;
    MI_U16 wVpw;
    MI_U16 wVbp;
    MI_U16 wVfp;
    MI_U16 wBllp;
    MI_U16 wFps;
    MAPI_PNL_MIPI_DSI_LANE_MODE enLaneNum;
    MAPI_PNL_MIPI_DSI_FORMAT enFormat;
    MAPI_PNL_MIPI_DSI_CTRL_MODE enCtrl;
    MI_U8 *pu8CmdBuf;
    MI_U32 dwCmdBufSize;
    MI_U16 wSyncCalibrate;
    MI_U16 wVirHsyncSt;
    MI_U16 wVirHsyncEnd;
    MI_U16 wVsyncRef;
    MI_U16 wDataClkSkew;
    MI_U8 ucPolCh0;
    MI_U8 ucPolCh1;
    MI_U8 ucPolCh2;
    MI_U8 ucPolCh3;
    MI_U8 ucPolCh4;
    MI_U8 ucSwapCh0;
    MI_U8 ucSwapCh1;
    MI_U8 ucSwapCh2;
    MI_U8 ucSwapCh3;
    MI_U8 ucSwapCh4;
    MAPI_PNL_MIPI_DSI_PACKET_TYPE enPacketType;
} PanelMipiDsiCfg_t;

typedef struct
{
    MAPI_PNL_RGB_DELTA_MODE eOddLine;
    MAPI_PNL_RGB_DELTA_MODE eEvenLine;
} PanelRgbDeltaCfg_t;

typedef enum
{
    E_MAPI_LCD_MCU_68SYS = 0,
    E_MAPI_LCD_MCU_80SYS = 1,
} PanelMcuType_e;

typedef enum
{
    E_MAPI_MCU_RGB565_BUS16_CFG = 0,
    E_MAPI_MCU_RGB444_BUS16_CFG = 1,
    E_MAPI_MCU_RGB666_BUS16_CFG = 2,
    E_MAPI_MCU_RGB888_BUS8_CFG = 3,
    E_MAPI_MCU_RGB332_BUS8_CFG = 4,
    E_MAPI_MCU_RGB444_BUS8_CFG = 5,
    E_MAPI_MCU_RGB666_BUS8_CFG = 6,
    E_MAPI_MCU_RGB565_BUS8_CFG = 7,
    E_MAPI_MCU_RGB666_BUS18_CFG = 8,
    E_MAPI_MCU_RGB666_BUS18_9_9_CFG = 9,
    E_MAPI_MCU_RGB666_BUS18_2_16_CFG = 10,
    E_MAPI_MCU_RGB666_BUS18_16_2_CFG = 11,
    E_MAPI_MCU_RGB24_BUS18_16_8_CFG = 12,
    E_MAPI_MCU_RGB24_BUS18_8_16_CFG = 13,
    E_MAPI_MCU_RGB18_BUS8_2_8_8_CFG = 14,
    E_MAPI_MCU_RGB666_BUS8_2_7_CFG = 15,
    E_MAPI_MCU_RGB444_B12_EXT_B16_CFG = 16,
    E_MAPI_MCU_RGB444_B15_4_CFG = 17,
    E_MAPI_MCU_RGBB9_9_17_CFG = 18,
    E_MAPI_MCU_CFG_NOT_SUPPORT = 19,
} PanelMcuDataBusCfg_e;

typedef struct
{
    MI_U32 *pu32CmdBuf;
    MI_U32 u32CmdBufSize;
} PanelMcuInitCmdCfg_t;

typedef struct
{
    MI_U32 *pu32CmdBuf;
    MI_U32 u32CmdBufSize;
} PanelMcuAutoCmdCfg_t;

typedef struct
{
    MI_U32 u32HActive;
    MI_U32 u32VActive;
    MI_U8 u8WRCycleCnt;
    MI_U8 u8CSLeadWRCycleCnt;
    MI_U8 u8RSLeadCSCycleCnt;
    PanelMcuType_e eMcuType;
    PanelMcuDataBusCfg_e eMcuDataBusCfg;
    PanelMcuInitCmdCfg_t stMcuInitCmd;
    PanelMcuAutoCmdCfg_t stMcuAutoCmd;
} PanelMcuCfg_t;

typedef struct
{
    MI_U16 u16DispPath;
    char pPanelName[128];
    MI_U8 bPanelDither;
    MAPI_PNL_INTF_TYPE eIntfType;
    EN_DISPLAYTIMING_RES_TYPE eDisplayTiming;
    MI_BOOL bTgnTimingFlag;
    MI_BOOL bTgnPolarityFlag;
    MI_BOOL bTgnRgbSwapFlag;
    MI_BOOL bTgnSscFlag;
    MI_BOOL bTgnOutputBitMdFlag;
    MI_BOOL bTgnFixedDclkFlag;
    MI_BOOL bTgnPadMuxFlag;
    MI_BOOL bMipiDsiFlag;
    MI_BOOL bRgbDataFlag;
    MI_BOOL bRgbDeltaMdFlag;
    MI_BOOL bMcuPhaseFlag;
    MI_BOOL bMcuPolarityFlag;
    MI_BOOL bMcuRsPolarityFlag;
    MI_BOOL bMcuConfigFlag;
    PanelTgnTimingCfg_t stTgnTimingCfg;
    PanelTgnPolarityCfg_t stTgnPolarityCfg;
    PanelTgnRgbOuputSwapCfg_t stTgnRgbSwapCfg;
    PanelTgnSpreadSpectrumCfg_t stTgnSscCfg;
    MAPI_PNL_OUTPUTFORMAT_BITMODE eOutputFormatBitMode;
    MI_U32 u32FDclk;
    MI_U16 u16PadMux;
    MI_U8 u8McuPhase;
    MI_U8 u8McuPolarity;
    MI_U8 u8McuRsPolarity;
    PanelMcuCfg_t stMcuCfg;
    PanelMipiDsiCfg_t stMipiDsiCfg;
    MAPI_PNL_RGB_DATA_TYPE eRgbDtype;
    MI_U8 u8RgbDswap;
    PanelRgbDeltaCfg_t stRgbDeltaCfg;
} PanelInfo_t;

typedef struct
{
    int PanelCnt;
    PanelInfo_t astPanelInfo[100];
} PanelConfig_t;

struct MI_SYSCFG_Config_s
{
    MI_U8 m_u8DLCTableCount;
    PanelConfig_t stPanelCfg;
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
    MI_U32 m_u32PqTblSize;
    MI_U8 *m_pu8tDynamicNRTbl_Noise;
    MI_U8 *m_pu8tDynamicNRTbl_Motion;
    MI_U8 *m_pu8tDynamicNRTbl_Motion_HDMI_DTV;
    MI_U8 *m_pu8tDynamicNRTbl_Motion_COMP_PC;
    MAPI_PQL_DYNAMIC_NR_MISC_PARAM *tDynamicNRTbl_MISC_Param;
    MAPI_PQL_DYNAMIC_NR_MISC_PARAM_LUMA *tDynamicNRTbl_MISC_Luma;
    MAPI_PQL_DYNAMIC_NR_MISC_PARAM_NOISE *tDynamicNR_MISC_Noise;
    MI_U8 *m_pu8PqTbl;
};

typedef struct MI_SYSCFG_PQConfig_s MI_SYSCFG_PQConfig_t;

#endif
