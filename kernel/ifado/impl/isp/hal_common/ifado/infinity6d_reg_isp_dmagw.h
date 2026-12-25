#ifndef _IMPL_ISP_HAL_COMMON_IFADO_INFINITY6D_REG_ISP_DMAGW_H_
#define _IMPL_ISP_HAL_COMMON_IFADO_INFINITY6D_REG_ISP_DMAGW_H_


typedef struct
{
    unsigned int reg_isp_wdma_mode : 4;
    unsigned int : 28;
    unsigned int reg_isp_wdma_msb_align : 1;
    unsigned int reg_ce_bypass_en : 1;
    unsigned int reg_422ymsb_mode : 1;
    unsigned int : 1;
    unsigned int reg_isp_wdma_lsb_shift : 4;
    unsigned int reg_isp_wdma_align_en : 1;
    unsigned int : 23;
} __attribute__((packed)) infinity6d_reg_isp_dmagw;

#endif
