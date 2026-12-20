#ifndef _CHIP_COMMON_CSI_DRV_PUB_MDRV_CSI_IO_H_
#define _CHIP_COMMON_CSI_DRV_PUB_MDRV_CSI_IO_H_

#include "../../hal/mercury6/pub/hal_csi.h"
#include "drv_csi.h"
#include <asm-generic/int-ll64.h>

union CSI_IOCTL_CMD
{
    struct
    {
        u32 usmipi_pad;
        CSI_CLK_e clk;
    } CSI_SetClk;
    struct
    {
        u32 usmipi_pad;
        u32 lane;
        u32 bon_off;
    } CSI_SetLane;
    struct
    {
        u32 usmipi_pad;
        u32 hs_mode;
        CSI_VIRTUAL_CHANNEL_e vc;
    } CSI_SetVC0HSMode;
    struct
    {
        u32 usmipi_pad;
        u32 ctl_cfg0_15;
        u32 ctl_cfg16_31;
        u32 ctl_cfg32_47;
    } CSI_SetLongPacket;
    struct
    {
        u32 usmipi_pad;
        u32 rx_clk_skip_ns;
        u32 rx_data_skip_ns;
    } CSI_SetClkDataSkip;
    struct
    {
        u32 usmipi_pad;
        u32 bon_off;
        CSI_HDR_MODE_e csi_hdr_mode;
    } CSI_SetHDRMode;
};

typedef union CSI_IOCTL_CMD CSI_CMD_st;

#endif
