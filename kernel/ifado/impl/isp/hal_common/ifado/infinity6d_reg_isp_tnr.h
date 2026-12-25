#ifndef _IMPL_ISP_HAL_COMMON_IFADO_INFINITY6D_REG_ISP_TNR_H_
#define _IMPL_ISP_HAL_COMMON_IFADO_INFINITY6D_REG_ISP_TNR_H_


typedef struct
{
    unsigned int reg_tnr_en : 1;
    unsigned int reg_tnr_ee_blending_en : 1;
    unsigned int reg_tnr_comp_en : 1;
    unsigned int : 1;
    unsigned int reg_tnr_ref_fmt : 1;
    unsigned int reg_tnr_420to422_mode : 1;
    unsigned int : 6;
    unsigned int reg_tnr_pwr_measure : 1;
    unsigned int : 19;
    unsigned int reg_tnr_str_y : 7;
    unsigned int : 1;
    unsigned int reg_tnr_str_c : 7;
    unsigned int : 17;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int reg_tnr_hcnt : 13;
    unsigned int : 19;
    unsigned int reg_tnr_vcnt : 13;
    unsigned int : 19;
    unsigned int reg_tnr_wdma_disable : 1;
    unsigned int reg_tnr_rdma_disable : 1;
    unsigned int : 6;
    unsigned int reg_tnr_dbg : 2;
    unsigned int : 22;
    unsigned int reg_tnr_debug_sel : 4;
    unsigned int : 28;
    unsigned int reg_tnr_debug_out_0 : 16;
    unsigned int : 16;
    unsigned int reg_tnr_debug_out_1 : 8;
    unsigned int : 24;
    unsigned int reg_tnr_ee_blending_w0 : 7;
    unsigned int : 1;
    unsigned int reg_tnr_ee_blending_w1 : 7;
    unsigned int : 17;
    unsigned int reg_tnr_ee_blending_w2 : 7;
    unsigned int : 1;
    unsigned int reg_tnr_ee_blending_w3 : 7;
    unsigned int : 17;
    unsigned int reg_tnr_ee_blending_w4 : 7;
    unsigned int : 1;
    unsigned int reg_tnr_ee_blending_w5 : 7;
    unsigned int : 17;
    unsigned int reg_tnr_ee_blending_w6 : 7;
    unsigned int : 1;
    unsigned int reg_tnr_ee_blending_w7 : 7;
    unsigned int : 17;
    unsigned int reg_tnr_ee_blending_w8 : 7;
    unsigned int : 1;
    unsigned int reg_tnr_ee_blending_w9 : 7;
    unsigned int : 17;
    unsigned int reg_tnr_ee_blending_w10 : 7;
    unsigned int : 1;
    unsigned int reg_tnr_ee_blending_w11 : 7;
    unsigned int : 17;
    unsigned int reg_tnr_ee_blending_w12 : 7;
    unsigned int : 1;
    unsigned int reg_tnr_ee_blending_w13 : 7;
    unsigned int : 17;
    unsigned int reg_tnr_ee_blending_w14 : 7;
    unsigned int : 1;
    unsigned int reg_tnr_ee_blending_w15 : 7;
    unsigned int : 17;
    unsigned int reg_tnr_tr_rounder : 8;
    unsigned int : 7;
    unsigned int reg_tnr_tr_swing_auto_en : 1;
    unsigned int : 16;
    unsigned int reg_vsync_flush_num : 16;
    unsigned int : 16;
    unsigned int reg_hsync_flush_num : 16;
    unsigned int : 16;
} __attribute__((packed)) infinity6d_reg_isp_tnr;

#endif
