#ifndef _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6C_PUB_INFINITY6C_REG_ISP_DMAGR_H_
#define _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6C_PUB_INFINITY6C_REG_ISP_DMAGR_H_


typedef struct
{
    unsigned int reg_isp_rdma_mode : 4;
    unsigned int : 28;
    unsigned int reg_load_reg : 1;
    unsigned int reg_lock_mode : 1;
    unsigned int : 30;
    unsigned int reg_isp_rdma_valid_mode : 2;
    unsigned int : 30;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int reg_isp_rdma_startx : 6;
    unsigned int : 26;
    unsigned int reg_isp_rdma_tg_hblk : 6;
    unsigned int : 9;
    unsigned int reg_isp_rdma_initwaitack_en : 1;
    unsigned int : 16;
    unsigned int reg_isp_rdma_msb_align : 1;
    unsigned int : 1;
    unsigned int reg_422ymsb_mode : 1;
    unsigned int : 5;
    unsigned int reg_isp_rdma_align_en : 1;
    unsigned int : 23;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
} __attribute__((packed)) Infinity6c_reg_isp_dmagr;

#endif
