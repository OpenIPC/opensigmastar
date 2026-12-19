#ifndef _CHIP_COMMON_VIF_HAL_MERCURY6_INC_HAL_ISP_PRIVATE_VIF_H_
#define _CHIP_COMMON_VIF_HAL_MERCURY6_INC_HAL_ISP_PRIVATE_VIF_H_

#include "arch/Mercury6_reg_isp0.h"
#include "arch/Mercury6_reg_isp1.h"
#include "arch/Mercury6_reg_isp_dma_fbc.h"
#include "arch/Mercury6_reg_isp_wdma.h"
#include "arch/Mercury6_reg_isp_xvr.h"

typedef struct
{
    volatile Mercury6_reg_isp0 *isp0_cfg;
    volatile Mercury6_reg_isp1 *isp1_cfg;
    volatile Mercury6_reg_isp_xvr *isp_xvr_cfg;
    volatile Mercury6_reg_isp_wdma *wdma0_cfg;
    volatile Mercury6_reg_isp_wdma *wdma1_cfg;
    volatile Mercury6_reg_isp_wdma *wdma2_cfg;
    volatile Mercury6_reg_isp_wdma *wdma3_cfg;
    volatile Mercury6_reg_isp_wdma *wdma4_cfg;
    volatile Mercury6_reg_isp_wdma *wdma5_cfg;
    volatile Mercury6_reg_isp_wdma *wdma6_cfg;
    volatile Mercury6_reg_isp_wdma *wdma7_cfg;
    volatile Mercury6_reg_isp_wdma *wdma8_cfg;
    volatile Mercury6_reg_isp_wdma *wdma9_cfg;
    volatile Mercury6_reg_isp_wdma *wdma10_cfg;
    volatile Mercury6_reg_isp_wdma *wdma11_cfg;
    volatile Mercury6_reg_isp_wdma *wdma12_cfg;
    volatile Mercury6_reg_isp_wdma *wdma13_cfg;
    volatile Mercury6_reg_isp_wdma *wdma14_cfg;
    volatile Mercury6_reg_isp_wdma *wdma15_cfg;
    volatile Mercury6_reg_isp_dma_fbc *dma_fbc0_cfg;
    volatile Mercury6_reg_isp_dma_fbc *dma_fbc1_cfg;
    volatile Mercury6_reg_isp_dma_fbc *dma_fbc2_cfg;
    volatile Mercury6_reg_isp_dma_fbc *dma_fbc3_cfg;
} isp_handle_t;

typedef struct
{
    volatile Mercury6_reg_isp0 *isp0_cfg;
    volatile Mercury6_reg_isp1 *isp1_cfg;
    volatile Mercury6_reg_isp_xvr *isp_xvr_cfg;
    volatile Mercury6_reg_isp_wdma *wdma0_cfg;
    volatile Mercury6_reg_isp_wdma *wdma1_cfg;
    volatile Mercury6_reg_isp_wdma *wdma2_cfg;
    volatile Mercury6_reg_isp_wdma *wdma3_cfg;
    volatile Mercury6_reg_isp_wdma *wdma4_cfg;
    volatile Mercury6_reg_isp_wdma *wdma5_cfg;
    volatile Mercury6_reg_isp_wdma *wdma6_cfg;
    volatile Mercury6_reg_isp_wdma *wdma7_cfg;
    volatile Mercury6_reg_isp_wdma *wdma8_cfg;
    volatile Mercury6_reg_isp_wdma *wdma9_cfg;
    volatile Mercury6_reg_isp_wdma *wdma10_cfg;
    volatile Mercury6_reg_isp_wdma *wdma11_cfg;
    volatile Mercury6_reg_isp_wdma *wdma12_cfg;
    volatile Mercury6_reg_isp_wdma *wdma13_cfg;
    volatile Mercury6_reg_isp_wdma *wdma14_cfg;
    volatile Mercury6_reg_isp_wdma *wdma15_cfg;
    volatile Mercury6_reg_isp_dma_fbc *dma_fbc0_cfg;
    volatile Mercury6_reg_isp_dma_fbc *dma_fbc1_cfg;
    volatile Mercury6_reg_isp_dma_fbc *dma_fbc2_cfg;
    volatile Mercury6_reg_isp_dma_fbc *dma_fbc3_cfg;
} isp_hal_handle;

#endif
