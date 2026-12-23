#ifndef _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6C_PUB_INFINITY6C_REG_ISP_DMAG_FBD_H_
#define _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6C_PUB_INFINITY6C_REG_ISP_DMAG_FBD_H_


typedef struct
{
    unsigned int reg_de_bypass_en : 1;
    unsigned int reg_de_disable : 1;
    unsigned int reg_de_pix_10bto8b_md : 1;
    unsigned int : 1;
    unsigned int reg_de_src_is_not_align_clr : 1;
    unsigned int reg_read_de_src_is_not_align : 1;
    unsigned int reg_de_dummy0 : 10;
    unsigned int : 16;
    unsigned int reg_de_dummy1 : 16;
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
} __attribute__((packed)) Infinity6c_reg_isp_dmag_fbd;

#endif
