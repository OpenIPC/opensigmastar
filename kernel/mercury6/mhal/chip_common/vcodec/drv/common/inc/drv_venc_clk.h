#ifndef _CHIP_COMMON_VCODEC_DRV_COMMON_INC_DRV_VENC_CLK_H_
#define _CHIP_COMMON_VCODEC_DRV_COMMON_INC_DRV_VENC_CLK_H_

#include "drv_venc_module.h"

typedef enum
{
    E_VENC_CLK_TYPE_HW = 0,
    E_VENC_CLK_TYPE_2NDPU = 1,
    E_VENC_CLK_TYPE_AXI = 2,
    E_VENC_CLK_TYPE_MAX_NUM = 3,
} venc_clk_type_e;

int venc_clock_on(struct venc_device *dev, int on);

int venc_clock_init(venc_clk_type_e e_type, struct venc_device *dev, int clk_rate);

int venc_clock_deinit(struct venc_device *dev);

int venc_clock_check_valid(unsigned int clk, unsigned int clk_2nd);

#endif
