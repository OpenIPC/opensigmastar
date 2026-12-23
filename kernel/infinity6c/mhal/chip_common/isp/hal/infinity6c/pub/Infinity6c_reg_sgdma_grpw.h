#ifndef _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6C_PUB_INFINITY6C_REG_SGDMA_GRPW_H_
#define _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6C_PUB_INFINITY6C_REG_SGDMA_GRPW_H_


typedef struct
{
    unsigned int reg_req0max : 4;
    unsigned int reg_req1max : 4;
    unsigned int reg_req2max : 4;
    unsigned int reg_req3max : 4;
    unsigned int : 16;
    unsigned int reg_req0syc_md : 2;
    unsigned int reg_req1syc_md : 2;
    unsigned int reg_req2syc_md : 2;
    unsigned int reg_req3syc_md : 2;
    unsigned int : 24;
    unsigned int reg_swrst_eng : 1;
    unsigned int reg_swrst_axi : 1;
    unsigned int reg_load_reg : 1;
    unsigned int reg_lock_mode : 1;
    unsigned int : 28;
    unsigned int reg_sgw_testsel : 4;
    unsigned int : 28;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int reg_engtest_out : 16;
    unsigned int : 16;
    unsigned int reg_engtest_out_1 : 8;
    unsigned int reg_engtest_sel : 8;
    unsigned int : 16;
    unsigned int reg_engtest_rdy_sel : 6;
    unsigned int : 2;
    unsigned int reg_engtest_ack_sel : 6;
    unsigned int : 18;
    unsigned int reg_engtest_last_sel : 5;
    unsigned int : 3;
    unsigned int reg_engtest_vsync_sel : 6;
    unsigned int : 18;
    unsigned int reg_engtest_cnt : 16;
    unsigned int : 16;
    unsigned int reg_engtest_cnt_1 : 16;
    unsigned int : 16;
    unsigned int reg_engtest_cnt_sh : 16;
    unsigned int : 16;
    unsigned int reg_engtest_cnt_sh_1 : 16;
    unsigned int : 16;
    unsigned int reg_axitest_out : 16;
    unsigned int : 16;
    unsigned int reg_axitest_out_1 : 8;
    unsigned int reg_axitest_sel : 8;
    unsigned int : 16;
    unsigned int reg_axitest_rdy_sel : 6;
    unsigned int : 2;
    unsigned int reg_axitest_ack_sel : 6;
    unsigned int : 18;
    unsigned int reg_axitest_last_sel : 5;
    unsigned int : 3;
    unsigned int reg_axitest_vsync_sel : 6;
    unsigned int : 18;
    unsigned int reg_axitest_cnt : 16;
    unsigned int : 16;
    unsigned int reg_axitest_cnt_1 : 16;
    unsigned int : 16;
    unsigned int reg_axitest_cnt_sh : 16;
    unsigned int : 16;
    unsigned int reg_axitest_cnt_sh_1 : 16;
    unsigned int : 16;
} __attribute__((packed)) Infinity6c_reg_sgdma_grpw;

#endif
