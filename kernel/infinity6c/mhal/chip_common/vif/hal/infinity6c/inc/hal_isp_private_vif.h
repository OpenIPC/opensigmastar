#ifndef _MHAL_CHIP_COMMON_VIF_HAL_INFINITY6C_INC_HAL_ISP_PRIVATE_VIF_H_
#define _MHAL_CHIP_COMMON_VIF_HAL_INFINITY6C_INC_HAL_ISP_PRIVATE_VIF_H_

#include "arch/infinity6c_reg_CLKGEN.h"
#include "arch/infinity6c_reg_isp0.h"
#include "arch/infinity6c_reg_isp1.h"
#include "arch/infinity6c_reg_isp_dmag.h"
#include "arch/infinity6c_reg_isp_xvr.h"
#include "arch/infinity6c_reg_sgdma.h"

typedef struct
{
    volatile infinity6c_reg_isp0 *isp0_cfg;
    volatile infinity6c_reg_isp1 *isp1_cfg;
    volatile infinity6c_reg_isp_xvr *isp_xvr_cfg;
    volatile infinity6c_reg_isp_dmag *wdma0_cfg;
    volatile infinity6c_reg_isp_dmag *wdma1_cfg;
    volatile infinity6c_reg_isp_dmag *wdma2_cfg;
    volatile infinity6c_reg_isp_dmag *wdma3_cfg;
    volatile infinity6c_reg_sgdma *sgdma0_cfg;
    volatile infinity6c_reg_sgdma *sgdma1_cfg;
    volatile infinity6c_reg_sgdma *sgdma2_cfg;
    volatile infinity6c_reg_sgdma *sgdma3_cfg;
    volatile infinity6c_reg_CLKGEN *clkgen_cfg;
} isp_handle_t;

typedef struct
{
    volatile infinity6c_reg_isp0 *isp0_cfg;
    volatile infinity6c_reg_isp1 *isp1_cfg;
    volatile infinity6c_reg_isp_xvr *isp_xvr_cfg;
    volatile infinity6c_reg_isp_dmag *wdma0_cfg;
    volatile infinity6c_reg_isp_dmag *wdma1_cfg;
    volatile infinity6c_reg_isp_dmag *wdma2_cfg;
    volatile infinity6c_reg_isp_dmag *wdma3_cfg;
    volatile infinity6c_reg_sgdma *sgdma0_cfg;
    volatile infinity6c_reg_sgdma *sgdma1_cfg;
    volatile infinity6c_reg_sgdma *sgdma2_cfg;
    volatile infinity6c_reg_sgdma *sgdma3_cfg;
    volatile infinity6c_reg_CLKGEN *clkgen_cfg;
} isp_hal_handle;

#endif
