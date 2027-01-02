#ifndef _IMPL_SENSOR_DRV_INC_CSI_DRV_CSI_H_
#define _IMPL_SENSOR_DRV_INC_CSI_DRV_CSI_H_

#include "cam_os_wrapper.h"
#include "ms_platform.h"

typedef enum
{
    E_CSI_DISABLE = 0,
    E_CSI_ENABLE = 1,
} CsiOnOff_e;

typedef enum
{
    E_CSI_DATA_LANE_0 = 0,
    E_CSI_DATA_LANE_1 = 1,
    E_CSI_DATA_LANE_2 = 2,
    E_CSI_DATA_LANE_3 = 3,
    E_CSI_DATA_LANE_4 = 4,
    E_CSI_DATA_LANE_5 = 5,
    E_CSI_DATA_LANE_6 = 6,
    E_CSI_DATA_LANE_7 = 7,
    E_CSI_DATA_LANE_MAX = 8,
} CsiDataLane_e;

typedef enum
{
    E_CSI_CHANNEL_0 = 0,
    E_CSI_CHANNEL_1 = 1,
    E_CSI_CHANNEL_2 = 2,
    E_CSI_CHANNEL_3 = 3,
    E_CSI_CHANNEL_4 = 4,
    E_CSI_CHANNEL_5 = 5,
    E_CSI_CHANNEL_6 = 6,
    E_CSI_CHANNEL_7 = 7,
    E_CSI_CHANNEL_8 = 8,
    E_CSI_CHANNEL_MAX = 9,
} CsiChannel_e;

typedef enum
{
    E_CSI_VIRTUAL_CHANNEL_0 = 0,
    E_CSI_VIRTUAL_CHANNEL_1 = 1,
    E_CSI_VIRTUAL_CHANNEL_2 = 2,
    E_CSI_VIRTUAL_CHANNEL_3 = 3,
    E_CSI_VIRTUAL_CHANNEL_4 = 4,
    E_CSI_VIRTUAL_CHANNEL_5 = 5,
    E_CSI_VIRTUAL_CHANNEL_6 = 6,
    E_CSI_VIRTUAL_CHANNEL_7 = 7,
    E_CSI_VIRTUAL_CHANNEL_MAX = 8,
} CsiVirtualChannel_e;

typedef enum
{
    E_CSI_YUV422_8BIT_OUT_MODE_YUYV = 0,
    E_CSI_YUV422_8BIT_OUT_MODE_UYVY = 1,
    E_CSI_YUV422_8BIT_OUT_MODE_MAX = 2,
} CsiYuv4228BitOutMode_e;

typedef enum
{
    E_CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_HEADER_EDGE = 0,
    E_CSI_VIRTUAL_CHANNEL_HSYNC_MODE_LINE_END_EDGE = 1,
    E_CSI_VIRTUAL_CHANNEL_HSYNC_MODE_LINE_START_EDGE = 2,
    E_CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE = 3,
    E_CSI_VIRTUAL_CHANNEL_HSYNC_MODE_MAX = 4,
} CsiVirtualChannelHsyncMode_e;

typedef enum
{
    E_CSI_CLK_POLARITY_HIGH_ACTIVE = 0,
    E_CSI_CLK_POLARITY_LOW_ACTIVE = 1,
    E_CSI_CLK_POLARITY_MAX = 2,
} CsiClkPolarity_e;

typedef enum
{
    E_CSI_HDR_MODE_NONE = 0,
    E_CSI_HDR_MODE_SONY_290_326 = 1,
    E_CSI_HDR_MODE_EMBEDDED_RAW8 = 2,
    E_CSI_HDR_MODE_EMBEDDED_RAW10 = 3,
    E_CSI_HDR_MODE_EMBEDDED_RAW12 = 4,
    E_CSI_HDR_MODE_EMBEDDED_RAW16 = 5,
    E_CSI_HDR_MODE_EMBEDDED_MAX = 6,
} CsiHdrMode_e;

typedef enum
{
    E_CSI_CLK_DIV_1 = 0,
    E_CSI_CLK_DIV_2 = 1,
    E_CSI_CLK_DIV_4 = 2,
    E_CSI_CLK_DIV_8 = 3,
    E_CSI_CLK_DIV_16 = 4,
    E_CSI_CLK_DIV_32 = 5,
    E_CSI_CLK_DIV_64 = 6,
    E_CSI_CLK_DIV_128 = 7,
    E_CSI_CLK_DIV_MAX = 8,
} CsiClkDiv_e;

typedef struct
{
    u16 u16DataPrec;
    u16 u16Height;
    u16 u16Width;
    u16 u16Hblank;
    u16 u16Vblank;
} CsiPatGenCfg_t;

struct Csi_Datalane_status_s
{
    u16 u16Status[8];
    u8 u8LaneCnt;
};

typedef struct Csi_Datalane_status_s Csi_Datalane_status_t;

int DRV_CSI_SetClk(u32 usmipi_pad, u32 clk);

void DRV_CSI_SetClkPreRate(u32 usmipi_pad, u32 clk);

u32 DRV_CSI_GetClkPreRate(u32 usmipi_pad);

int DRV_CSI_SetClkRate(u32 usmipi_pad, u32 clk);

u32 DRV_CSI_GetRateByIdx(u32 usmipi_pad, u32 idx);

u32 DRV_CSI_GetClkDfs(u32 usmipi_pad, u8 *u8ExtClkNumerator, u8 *u8ExtClkDenominator);

int DRV_CSI_GetClkRate(u32 usmipi_pad, u32 *pclk, void *m);

int DRV_CSI_SetLane(u32 usmipi_pad, u16 lane, u8 bon_off);

int DRV_CSI_SetLongPacket(u32 usmipi_pad, u16 ctl_cfg0_15, u16 ctl_cfg16_31, u16 ctl_cfg32_47);

int DRV_CSI_SetHdrMode(u16 usmipi_pad, CsiHdrMode_e csi_hdr_mode, u8 bon_off);

int DRV_CSI_SetYuvOrderSwap(u32 usmipi_pad, u8 swap);

u32 Drv_CSI_SetAnaLaneSwap(u32 usmipi_pad, u32 lane_idx, unsigned char *Swap);

u32 Drv_CSI_SetAnaLaneSelect(u32 usmipi_pad, u32 lane_num, unsigned char *laneselect);

s32 DRV_CSI_SetPatternGen(u32 usmipi_pad, u8 lane_num, CsiPatGenCfg_t tCsiPatgenCfg, u8 u8Enable);

int DRV_CSI_MacSoftwareReset(u32 id, CsiOnOff_e csi_on_off);

int DRV_CSI_MacVCEn(u32 id, u8 vc_en);

int DRV_CSI_AtopPdCh(u32 id, u8 nEn);

int DRV_CSI_DbgChkRecvSize(u32 usmipi_pad);

int DRV_CSI_DbgShowRecvSize(u32 usmipi_pad, void *m);

void DRV_CSI_DbgSetMask(u32 nSnrPad, u32 nMask);

int DRV_CSI_DbgGetMask(void *m);

void DRV_CSI_RptSetMask(u32 nSnrPad, u32 nMask);

int DRV_CSI_RptGetMask(void *m);

s32 DRV_CSI_ClkInit(u32 u32SnrClkId);

s32 DRV_CSI_ClkSetRate(u32 u32SnrClkId, u32 u32Rate);

s32 DRV_CSI_ClkGetNodeRate(u32 u32SnrClkId, u32 *pu32Rate, void *m);

s32 DRV_CSI_ClkEnable(u32 u32SnrClkId);

s32 DRV_CSI_ClkDisable(u32 u32SnrClkId);

void DRV_CSI_ClkDeInit(u32 u32SnrClkId);

u32 DRV_CSI_CLK_GetRateByIdx(u32 u32SnrClkId, u32 idx);

u32 DRV_CSI_CLK_GetClkDfs(u32 u32SnrClkId, u8 *u8ExtClkNumerator, u8 *u8ExtClkDenominator);

int DRV_CSI_Init(u32 usmipi_pad);

int DRV_CSI_Uninit(u32 usmipi_pad);

void DRV_CSI_SetClkDivMac(u32 usmipi_pad, CsiClkDiv_e csi_mac_div, u32 gate, u32 inv);

void DrvCsiSetVc0HsMode(u16 usmipi_pad, CsiVirtualChannel_e virtual_ch_num, u16 hs_mode);

int DrvCsiSetClkDataSkip(u32 usmipi_pad, u8 rx_clk_skip_ns, u8 rx_data_skip_ns);

s32 DRV_CSI_QueryLaneNum(u32 usmipi_pad, u8 *lane_num);

s32 DRV_CSI_ClkGetRate(u32 u32SnrClkId, u32 *u32Rate);

s32 DRV_CSI_CLKGetCurrentIdx(u32 u32SnrClkId);

void DRV_CSI_SetPreSet(u32 usmipi_pad);

void DRV_CSI_DbgSetRecvSize(u32 usmipi_pad, u32 uImgW, u32 uImgH);

void DrvCsiDeInitBank(void);

void DrvCsiInitBank(u32 u32IoPhyBase);

void Csi_ISR(void);

unsigned int Get1LaneGroupNum(void);

unsigned int Get2LaneGroupNum(void);

unsigned int Get4LaneGroupNum(void);

unsigned int GetCsiMaxSensorNum(void);

u32 *GetAnaLaneSwap(unsigned int num);

u32 *GetAnaPnSwap(unsigned int num);

#endif
