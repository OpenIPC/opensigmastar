#ifndef _MHAL_CHIP_COMMON_VIF_HAL_INFINITY6B0_INC_HAL_ISP_PRIVATE_VIF_H_
#define _MHAL_CHIP_COMMON_VIF_HAL_INFINITY6B0_INC_HAL_ISP_PRIVATE_VIF_H_

#include "arch/infinity6b0_reg_isp0.h"
#include "arch/infinity6b0_reg_isp_wdma.h"

typedef struct
{
    volatile infinity6b0_reg_isp0 *isp0_cfg;
    volatile infinity6b0_reg_isp_wdma *wdma0_cfg;
    volatile infinity6b0_reg_isp_wdma *wdma1_cfg;
    volatile infinity6b0_reg_isp_wdma *wdma2_cfg;
} isp_handle_t;

typedef struct
{
    volatile infinity6b0_reg_isp0 *isp0_cfg;
    volatile infinity6b0_reg_isp_wdma *wdma0_cfg;
    volatile infinity6b0_reg_isp_wdma *wdma1_cfg;
    volatile infinity6b0_reg_isp_wdma *wdma2_cfg;
} isp_hal_handle;

#endif
