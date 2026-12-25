#ifndef _IMPL_ISP_HAL_COMMON_IFADO_INFINITY6D_REG_ISP_PATGEN_H_
#define _IMPL_ISP_HAL_COMMON_IFADO_INFINITY6D_REG_ISP_PATGEN_H_


typedef struct
{
    unsigned int reg_pat_tgen_en : 1;
    unsigned int reg_pat_dgen_en : 1;
    unsigned int reg_pat_hsgen_en : 1;
    unsigned int reg_pat_dgen_rst : 1;
    unsigned int reg_pat_sensor_array : 2;
    unsigned int : 2;
    unsigned int reg_pat_de_rate : 3;
    unsigned int : 21;
    unsigned int reg_pat_img_width_m1 : 13;
    unsigned int : 19;
    unsigned int reg_pat_img_height_m1 : 13;
    unsigned int : 19;
    unsigned int reg_pat_vs_line : 8;
    unsigned int reg_pat_hs_pxl : 8;
    unsigned int : 16;
    unsigned int reg_pat_hblank : 8;
    unsigned int reg_pat_vblank : 8;
    unsigned int : 16;
    unsigned int reg_pat_blk_width_m1 : 13;
    unsigned int : 19;
    unsigned int reg_pat_blk_height_m1 : 13;
    unsigned int : 19;
    unsigned int reg_pat_color_init_idx : 3;
    unsigned int : 1;
    unsigned int reg_pat_color_percent : 2;
    unsigned int : 26;
    unsigned int reg_pat_frm_chg_rate : 8;
    unsigned int reg_pat_frm_chg_x : 4;
    unsigned int reg_pat_frm_chg_y : 4;
    unsigned int : 16;
    unsigned int reg_input_hs_cnt : 13;
    unsigned int : 19;
    unsigned int reg_input_de_cnt : 13;
    unsigned int : 19;
    unsigned int reg_test_yc_swap : 1;
    unsigned int : 31;
    unsigned int reg_pat_vc : 2;
    unsigned int reg_sensor_rgb_in : 1;
    unsigned int reg_sensor_yc16bit : 1;
    unsigned int : 28;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
} __attribute__((packed)) infinity6d_reg_isp_patgen;

#endif
