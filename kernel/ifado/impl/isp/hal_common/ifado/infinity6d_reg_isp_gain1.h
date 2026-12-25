#ifndef _IMPL_ISP_HAL_COMMON_IFADO_INFINITY6D_REG_ISP_GAIN1_H_
#define _IMPL_ISP_HAL_COMMON_IFADO_INFINITY6D_REG_ISP_GAIN1_H_


typedef struct
{
    unsigned int reg_isp_obc1_en : 1;
    unsigned int reg_isp_obc1_dither_en : 1;
    unsigned int : 30;
    unsigned int reg_isp_obc1_r_ofst : 16;
    unsigned int : 16;
    unsigned int reg_isp_obc1_gr_ofst : 16;
    unsigned int : 16;
    unsigned int reg_isp_obc1_gb_ofst : 16;
    unsigned int : 16;
    unsigned int reg_isp_obc1_b_ofst : 16;
    unsigned int : 16;
    unsigned int reg_isp_obc1_r_gain : 14;
    unsigned int : 18;
    unsigned int reg_isp_obc1_gr_gain : 14;
    unsigned int : 18;
    unsigned int reg_isp_obc1_gb_gain : 14;
    unsigned int : 18;
    unsigned int reg_isp_obc1_b_gain : 14;
    unsigned int : 18;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int reg_isp_obc1_line_cnt1 : 13;
    unsigned int : 19;
    unsigned int reg_isp_obc1_line_cnt2 : 13;
    unsigned int : 19;
    unsigned int reg_isp_obc1_line_cnt3 : 13;
    unsigned int : 19;
    unsigned int reg_isp_ae1_en : 1;
    unsigned int : 31;
    unsigned int reg_isp_ae1_gain_0 : 16;
    unsigned int : 16;
    unsigned int reg_isp_ae1_gain_1 : 2;
    unsigned int : 30;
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
    unsigned int reg_isp_wbg1_en : 1;
    unsigned int reg_isp_wbg1_dith_en : 1;
    unsigned int : 30;
    unsigned int reg_isp_wbg1_r_gain : 13;
    unsigned int : 19;
    unsigned int reg_isp_wbg1_r_offset_0 : 16;
    unsigned int : 16;
    unsigned int reg_isp_wbg1_r_offset_1 : 1;
    unsigned int : 31;
    unsigned int reg_isp_wbg1_gr_gain : 13;
    unsigned int : 19;
    unsigned int reg_isp_wbg1_gr_offset_0 : 16;
    unsigned int : 16;
    unsigned int reg_isp_wbg1_gr_offset_1 : 1;
    unsigned int : 31;
    unsigned int reg_isp_wbg1_gb_gain : 13;
    unsigned int : 19;
    unsigned int reg_isp_wbg1_gb_offset_0 : 16;
    unsigned int : 16;
    unsigned int reg_isp_wbg1_gb_offset_1 : 1;
    unsigned int : 31;
    unsigned int reg_isp_wbg1_b_gain : 13;
    unsigned int : 19;
    unsigned int reg_isp_wbg1_b_offset_0 : 16;
    unsigned int : 16;
    unsigned int reg_isp_wbg1_b_offset_1 : 1;
    unsigned int : 31;
} __attribute__((packed)) infinity6d_reg_isp_gain1;

#endif
