#ifndef _CHIP_COMMON_VIF_HAL_MERCURY6_INC_ARCH_MERCURY6_REG_ISP_DMA_FBC_H_
#define _CHIP_COMMON_VIF_HAL_MERCURY6_INC_ARCH_MERCURY6_REG_ISP_DMA_FBC_H_


typedef struct
{
    unsigned int : 4;
    unsigned int reg_fbc0_enable : 1;
    unsigned int reg_fbc1_enable : 1;
    unsigned int reg_fbc2_enable : 1;
    unsigned int reg_fbc3_enable : 1;
    unsigned int reg_fbd0_enable : 1;
    unsigned int reg_fbd1_enable : 1;
    unsigned int : 3;
    unsigned int reg_imi_mode : 1;
    unsigned int reg_timer32_rstp : 1;
    unsigned int reg_timer32_en : 1;
    unsigned int : 16;
    unsigned int reg_isp_sensor0_format : 2;
    unsigned int reg_p0_dma_pk_msb : 1;
    unsigned int : 1;
    unsigned int reg_isp_sensor1_format : 2;
    unsigned int reg_p1_dma_pk_msb : 1;
    unsigned int : 1;
    unsigned int reg_isp_sensor2_format : 2;
    unsigned int reg_p2_dma_pk_msb : 1;
    unsigned int : 1;
    unsigned int reg_isp_sensor3_format : 2;
    unsigned int reg_p3_dma_pk_msb : 1;
    unsigned int : 17;
    unsigned int reg_cfa_type0 : 2;
    unsigned int : 2;
    unsigned int reg_cfa_type1 : 2;
    unsigned int : 2;
    unsigned int reg_cfa_type2 : 2;
    unsigned int : 2;
    unsigned int reg_cfa_type3 : 2;
    unsigned int : 18;
    unsigned int : 32;
    unsigned int reg_wdma_finishtime : 16;
    unsigned int : 16;
    unsigned int : 32;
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
} __attribute__((packed)) Mercury6_reg_isp_dma_fbc;

#endif
