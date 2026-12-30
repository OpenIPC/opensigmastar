#ifndef _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6B0_PUB_INFINITY6B0_REG_ISP_DMA_FBC_H_
#define _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6B0_PUB_INFINITY6B0_REG_ISP_DMA_FBC_H_


typedef struct
{
    unsigned int reg_compress6b_enable : 1;
    unsigned int : 3;
    unsigned int reg_fbc0_enable : 1;
    unsigned int reg_fbc1_enable : 1;
    unsigned int reg_fbc2_enable : 1;
    unsigned int reg_fbc3_enable : 1;
    unsigned int reg_fbd0_enable : 1;
    unsigned int reg_fbd1_enable : 1;
    unsigned int : 22;
    unsigned int : 1;
    unsigned int reg_comp_enc_trun_rnd : 1;
    unsigned int reg_comp_de_tr_round_md : 1;
    unsigned int reg_comp_de_tr_round_zero : 1;
    unsigned int reg_compress6b_edgefisrt_enable : 1;
    unsigned int : 27;
    unsigned int reg_compress6b_edgefisrt_finalth : 12;
    unsigned int : 20;
    unsigned int reg_compress6b_edgemin_th : 12;
    unsigned int : 20;
    unsigned int reg_compress6b_edgemin_ratio : 8;
    unsigned int : 24;
    unsigned int reg_edge_diffmin_th : 12;
    unsigned int : 20;
    unsigned int reg_ch0_wff_start : 2;
    unsigned int reg_ch1_wff_start : 2;
    unsigned int reg_ch2_wff_start : 2;
    unsigned int reg_ch3_wff_start : 2;
    unsigned int reg_ch0_wff_size : 2;
    unsigned int reg_ch1_wff_size : 2;
    unsigned int reg_ch2_wff_size : 2;
    unsigned int reg_ch3_wff_size : 2;
    unsigned int : 16;
    unsigned int reg_chx_fbc_enable : 4;
    unsigned int reg_fbc_vs_sel : 2;
    unsigned int reg_fbc_vs_val : 1;
    unsigned int : 25;
} __attribute__((packed, aligned(1))) iNfinity6b0_reg_isp_dma_fbc;

#endif
