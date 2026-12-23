#ifndef _MHAL_CHIP_COMMON_CSI_DRV_PUB_DRV_CSI_H_
#define _MHAL_CHIP_COMMON_CSI_DRV_PUB_DRV_CSI_H_

#include "cam_os_wrapper.h"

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

int DrvCsiSetClk(u32 usmipi_pad, u32 clk);

int DrvCsiSetLane(u32 usmipi_pad, u16 lane, u8 bon_off);

void DrvCsiSetVc0HsMode(u16 usmipi_pad, CsiVirtualChannel_e virtual_ch_num, u16 hs_mode);

int DrvCsiSetLongPacket(u32 usmipi_pad, u16 ctl_cfg0_15, u16 ctl_cfg16_31, u16 ctl_cfg32_47);

int DrvCsiSetClkDataSkip(u32 usmipi_pad, u8 rx_clk_skip_ns, u8 rx_data_skip_ns);

int DrvCsiSetHdrMode(u16 usmipi_pad, CsiHdrMode_e csi_hdr_mode, u8 bon_off);

int DrvCsiInit(u32 id);

int DrvCsiUninit(u32 id);

u32 Drv_CSISetAnaLaneSwap(u32 usmipi_pad, u32 lane_idx, unsigned char *Swap);

u32 Drv_CSISetAnaLaneSelect(u32 usmipi_pad, u32 lane_num, unsigned char *laneselect);

void DrvCsiDbgSetRecvSize(u32 id, u32 uImgW, u32 uImgH);

int DrvCsiDbgChkRecvSize(u32 id);

int DrvCsiDbgShowRecvSize(u32 id, char *sBuf, unsigned int nStrLen);

#endif
