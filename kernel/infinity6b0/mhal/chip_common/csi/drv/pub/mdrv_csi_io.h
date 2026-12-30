#ifndef _MHAL_CHIP_COMMON_CSI_DRV_PUB_MDRV_CSI_IO_H_
#define _MHAL_CHIP_COMMON_CSI_DRV_PUB_MDRV_CSI_IO_H_

#include "../../hal/infinity6b0/pub/hal_csi.h"
#include "drv_csi.h"

union CSI_IOCTL_CMD
{
    struct
    {
        unsigned int usmipi_pad;
        CSI_CLK_e clk;
    } CSI_SetClk;
    struct
    {
        unsigned int usmipi_pad;
        unsigned int lane;
        unsigned int bon_off;
    } CSI_SetLane;
    struct
    {
        unsigned int usmipi_pad;
        unsigned int hs_mode;
        CSI_VIRTUAL_CHANNEL_e vc;
    } CSI_SetVC0HSMode;
    struct
    {
        unsigned int usmipi_pad;
        unsigned int ctl_cfg0_15;
        unsigned int ctl_cfg16_31;
        unsigned int ctl_cfg32_47;
    } CSI_SetLongPacket;
    struct
    {
        unsigned int usmipi_pad;
        unsigned int rx_clk_skip_ns;
        unsigned int rx_data_skip_ns;
    } CSI_SetClkDataSkip;
    struct
    {
        unsigned int usmipi_pad;
        unsigned int bon_off;
        CSI_HDR_MODE_e csi_hdr_mode;
    } CSI_SetHDRMode;
};

typedef union CSI_IOCTL_CMD CSI_CMD_st;

#endif
