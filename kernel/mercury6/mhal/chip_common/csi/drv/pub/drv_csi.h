#ifndef _CHIP_COMMON_CSI_DRV_PUB_DRV_CSI_H_
#define _CHIP_COMMON_CSI_DRV_PUB_DRV_CSI_H_

#include "cam_os_wrapper.h"

typedef enum
{
    CSI_DISABLE = 0,
    CSI_ENABLE = 1,
} CSI_ONOFF_e;

typedef enum
{
    CSI_DATA_LANE_0 = 0,
    CSI_DATA_LANE_1 = 1,
    CSI_DATA_LANE_2 = 2,
    CSI_DATA_LANE_3 = 3,
} CSI_DATA_LANE_e;

typedef enum
{
    CSI_MAC_FUNC_MODE_NORMAL = 0,
    CSI_MAC_FUNC_MODE_ONE_FRAME = 1,
    CSI_MAC_FUNC_MODE_STREAM_BYPASS1 = 2,
    CSI_MAC_FUNC_MODE_STREAM_BYPASS2 = 3,
} CSI_MAC_FUNC_MODE_e;

typedef enum
{
    CSI_CHANNEL_0 = 0,
    CSI_CHANNEL_1 = 1,
    CSI_CHANNEL_2 = 2,
    CSI_CHANNEL_3 = 3,
    CSI_CHANNEL_4 = 4,
} CSI_CHANNEL_e;

typedef enum
{
    CSI_VIRTUAL_CHANNEL_0 = 0,
    CSI_VIRTUAL_CHANNEL_1 = 1,
    CSI_VIRTUAL_CHANNEL_2 = 2,
    CSI_VIRTUAL_CHANNEL_3 = 3,
} CSI_VIRTUAL_CHANNEL_e;

typedef enum
{
    CSI_YUV422_8BIT_OUT_MODE_YUYV = 0,
    CSI_YUV422_8BIT_OUT_MODE_UYVY = 1,
} CSI_YUV422_8BIT_OUT_MODE_e;

typedef enum
{
    CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_HEADER_EDGE = 0,
    CSI_VIRTUAL_CHANNEL_HSYNC_MODE_LINE_END_EDGE = 1,
    CSI_VIRTUAL_CHANNEL_HSYNC_MODE_LINE_START_EDGE = 2,
    CSI_VIRTUAL_CHANNEL_HSYNC_MODE_PACKET_FOOTER_EDGE = 3,
} CSI_VIRTUAL_CHANNEL_HSYNC_MODE_e;

typedef enum
{
    CSI_VIRTUAL_CHANNEL_VSYNC_MODE_FRAME_START_EDGE = 0,
    CSI_VIRTUAL_CHANNEL_VSYNC_MODE_FRAME_END_EDGE = 1,
} CSI_VIRTUAL_CHANNEL_VSYNC_MODE_e;

typedef enum
{
    CSI_CLK_POLARITY_HIGH_ACTIVE = 0,
    CSI_CLK_POLARITY_LOW_ACTIVE = 1,
} CSI_CLK_POLARITY_e;

typedef enum
{
    CSI_REPORT_FRAME_NUM_START = 0,
    CSI_REPORT_FRAME_NUM_END = 1,
} CSI_REPORT_FRAME_NUM_e;

typedef enum
{
    CSI_REPORT_LINE_NUM_START = 0,
    CSI_REPORT_LINE_NUM_END = 1,
} CSI_REPORT_LINE_NUM_e;

typedef enum
{
    CSI_FSM_LANE_TYPE_CLK = 0,
    CSI_FSM_LANE_TYPE_DATA0 = 1,
    CSI_FSM_LANE_TYPE_DATA1 = 2,
    CSI_FSM_LANE_TYPE_DATA2 = 3,
    CSI_FSM_LANE_TYPE_DATA3 = 4,
} CSI_FSM_LANE_TYPE_e;

typedef enum
{
    CSI_HDR_MODE_NONE = 0,
    CSI_HDR_MODE_SONY_290_326 = 1,
    CSI_HDR_MODE_EMBEDDED_RAW8 = 2,
    CSI_HDR_MODE_EMBEDDED_RAW10 = 3,
    CSI_HDR_MODE_EMBEDDED_RAW12 = 4,
    CSI_HDR_MODE_EMBEDDED_RAW16 = 5,
} CSI_HDR_MODE_e;

typedef enum
{
    CSI_CLK_DIV_1 = 0,
    CSI_CLK_DIV_2 = 1,
    CSI_CLK_DIV_4 = 2,
    CSI_CLK_DIV_8 = 3,
    CSI_CLK_DIV_16 = 4,
    CSI_CLK_DIV_32 = 5,
    CSI_CLK_DIV_64 = 6,
    CSI_CLK_DIV_128 = 7,
} CSI_CLK_DIV_e;

typedef enum
{
    RXCLK_RX4LANE_CLK0_2 = 0,
    RXCLK_FORBIDDEN = 1,
    RXCLK_RX_2or2x2LANE = 2,
    RXCLK_RX4LANE_CLK3_5 = 3,
} CSI_SELECT_RXCLK;

int Drv_CSISetClk(u32 usmipi_pad, u32 clk);

int Drv_CSISetLane(u32 usmipi_pad, u16 lane, u8 bon_off);

void Drv_CSISetVC0HSMode(u16 usmipi_pad, CSI_VIRTUAL_CHANNEL_e virtual_ch_num, u16 hs_mode);

int Drv_CSISetLongPacket(u32 usmipi_pad, u16 ctl_cfg0_15, u16 ctl_cfg16_31, u16 ctl_cfg32_47);

int Drv_CSISetClkDataSkip(u32 usmipi_pad, u8 rx_clk_skip_ns, u8 rx_data_skip_ns);

int Drv_CSISetHDRMode(u16 usmipi_pad, CSI_HDR_MODE_e csi_hdr_mode, u8 bon_off);

s32 Drv_CSIQueryLaneNum(u32 usmipi_pad, u8 *lane_num);

int Drv_CSIInit(u32 id);

int Drv_CSIUinit(u32 id);

#endif
