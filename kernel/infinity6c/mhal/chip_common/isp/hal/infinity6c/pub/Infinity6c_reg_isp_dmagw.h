#ifndef _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6C_PUB_INFINITY6C_REG_ISP_DMAGW_H_
#define _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6C_PUB_INFINITY6C_REG_ISP_DMAGW_H_


typedef struct
{
    unsigned int reg_isp_wdma_mode : 4;
    unsigned int : 28;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int reg_isp_wdma_msb_align : 1;
    unsigned int reg_ce_bypass_en : 1;
    unsigned int reg_422ymsb_mode : 1;
    unsigned int : 1;
    unsigned int reg_isp_wdma_lsb_shift : 4;
    unsigned int reg_isp_wdma_align_en : 1;
    unsigned int : 23;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
} __attribute__((packed)) Infinity6c_reg_isp_dmagw;

#endif
