#ifndef _IMPL_ISP_HAL_COMMON_IFADO_IFADO_REG_ISP_DMAG_FBD_H_
#define _IMPL_ISP_HAL_COMMON_IFADO_IFADO_REG_ISP_DMAG_FBD_H_


typedef struct
{
    unsigned int reg_dmag_chn[64];
    unsigned int reg_de_bypass_en : 1;
    unsigned int reg_de_disable : 1;
    unsigned int reg_de_pix_10bto8b_md : 1;
    unsigned int : 1;
    unsigned int reg_de_src_is_not_align_clr : 1;
    unsigned int reg_read_de_src_is_not_align : 1;
    unsigned int reg_de_dummy0 : 10;
    unsigned int : 16;
    unsigned int reg_de_dummy1_0 : 16;
    unsigned int : 16;
    unsigned int reg_de_dummy1_1 : 16;
    unsigned int : 16;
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
    unsigned int : 32;
    unsigned int reg_fbd0_imgw_m1 : 13;
    unsigned int : 2;
    unsigned int reg_fbd0_enable : 1;
    unsigned int : 16;
    unsigned int reg_fbd1_imgw_m1 : 13;
    unsigned int : 2;
    unsigned int reg_fbd1_enable : 1;
    unsigned int : 16;
    unsigned int reg_fbd2_imgw_m1 : 13;
    unsigned int : 2;
    unsigned int reg_fbd2_enable : 1;
    unsigned int : 16;
    unsigned int reg_fbd3_imgw_m1 : 13;
    unsigned int : 2;
    unsigned int reg_fbd3_enable : 1;
    unsigned int : 16;
    unsigned int reg_dummyr : 16;
    unsigned int : 16;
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
} __attribute__((packed)) ifado_reg_isp_dmag_fbd;

#endif
