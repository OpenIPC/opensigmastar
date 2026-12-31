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
    E_MAPI_PNL_LINK_BT1120 = 14,
    E_MAPI_PNL_LINK_MCU_TYPE = 15,
    E_MAPI_PNL_LINK_SRGB = 16,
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
    DISPLAYTIMING_USER = 50,
    DISPLAYTIMING_MAX_NUM = 51,
} EN_DISPLAYTIMING_RES_TYPE;

typedef enum
{
    E_MAPI_MIPI_DSI_LANE_NONE = 0,
    E_MAPI_MIPI_DSI_LANE_1 = 1,
    E_MAPI_MIPI_DSI_LANE_2 = 2,
    E_MAPI_MIPI_DSI_LANE_3 = 3,
    E_MAPI_MIPI_DSI_LANE_4 = 4,
} MAPI_MIPI_DSI_LANE_MODE;

typedef enum
{
    E_MAPI_MIPI_DSI_RGB565 = 0,
    E_MAPI_MIPI_DSI_RGB666 = 1,
    E_MAPI_MIPI_DSI_LOOSELY_RGB666 = 2,
    E_MAPI_MIPI_DSI_RGB888 = 3,
} MAPI_MIPI_DSI_FORMAT;

typedef enum
{
    E_MAPI_MIPI_DSI_CMD_MODE = 0,
    E_MAPI_MIPI_DSI_SYNC_PULSE = 1,
    E_MAPI_MIPI_DSI_SYNC_EVENT = 2,
    E_MAPI_MIPI_DSI_BURST_MODE = 3,
} MAPI_MIPI_DSI_CTRL_MODE;

typedef enum
{
    E_MAPI_MIPI_DSI_PACKET_TYPE_DCS = 0,
    E_MAPI_MIPI_DSI_PACKET_TYPE_GENERIC = 1,
} MAPI_MIPI_DSI_PACKET_TYPE;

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
} TgnTimingCfg_t;

typedef struct
{
    MI_U8 bPanelInvDCLK;
    MI_U8 bPanelInvDE;
    MI_U8 bPanelInvHSync;
    MI_U8 bPanelInvVSync;
} TgnPolarityCfg_t;

typedef struct
{
    MI_U8 ucPanelSwapChnR;
    MI_U8 ucPanelSwapChnG;
    MI_U8 ucPanelSwapChnB;
    MI_U8 ucPanelSwapRgbML;
} TgnRgbOuputSwapCfg_t;

typedef struct
{
    MI_U16 wSpreadSpectrumStep;
    MI_U16 wSpreadSpectrumSpan;
} TgnSpreadSpectrumCfg_t;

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
    MAPI_MIPI_DSI_LANE_MODE enLaneNum;
    MAPI_MIPI_DSI_FORMAT enFormat;
    MAPI_MIPI_DSI_CTRL_MODE enCtrl;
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
    MAPI_MIPI_DSI_PACKET_TYPE enPacketType;
} MipiDsiCfg_t;

typedef struct
{
    char pPanelName[128];
    MI_U8 bPanelDither;
    MAPI_PNL_INTF_TYPE eIntfType;
    EN_DISPLAYTIMING_RES_TYPE eDisplayTiming;
    MI_U8 bTgnTimingFlag;
    MI_U8 bTgnPolarityFlag;
    MI_U8 bTgnRgbSwapFlag;
    MI_U8 bTgnSscFlag;
    MI_U8 bTgnOutputBitMdFlag;
    MI_U8 bTgnFixedDclkFlag;
    MI_U8 bTgnPadMuxFlag;
    MI_U8 bMipiDsiFlag;
    TgnTimingCfg_t stTgnTimingCfg;
    TgnPolarityCfg_t stTgnPolarityCfg;
    TgnRgbOuputSwapCfg_t stTgnRgbSwapCfg;
    TgnSpreadSpectrumCfg_t stTgnSscCfg;
    MAPI_PNL_OUTPUTFORMAT_BITMODE eOutputFormatBitMode;
    MI_U32 u32FDclk;
    MI_U16 u16PadMux;
    MipiDsiCfg_t stMipiDsiCfg;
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
