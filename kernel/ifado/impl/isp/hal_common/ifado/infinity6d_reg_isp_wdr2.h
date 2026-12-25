#ifndef _IMPL_ISP_HAL_COMMON_IFADO_INFINITY6D_REG_ISP_WDR2_H_
#define _IMPL_ISP_HAL_COMMON_IFADO_INFINITY6D_REG_ISP_WDR2_H_


typedef struct
{
    unsigned int reg_wdr_bg2_ly2_s : 4;
    unsigned int : 4;
    unsigned int reg_wdr_bg2_ly2_wm1 : 8;
    unsigned int : 16;
    unsigned int reg_wdr_bg2_ly2_xm1 : 8;
    unsigned int : 24;
    unsigned int reg_wdr_bg2_ly2_ym1 : 8;
    unsigned int : 24;
    unsigned int reg_wdr_bg2_ly3_s : 2;
    unsigned int : 6;
    unsigned int reg_wdr_bg2_ly3_wm1 : 3;
    unsigned int : 21;
    unsigned int reg_wdr_bg2_ly3_xm1 : 7;
    unsigned int : 25;
    unsigned int reg_wdr_bg2_ly3_ym1 : 7;
    unsigned int : 25;
    unsigned int reg_wdr_bg2_eps : 8;
    unsigned int : 24;
    unsigned int reg_wdr_bg2_ly03_s : 4;
    unsigned int reg_wdr_bg2_ly03_wm1 : 11;
    unsigned int : 17;
    unsigned int reg_wdr_bg2_ly2_firen : 1;
    unsigned int : 31;
    unsigned int reg_wdr_bg2_ly2_firc_0 : 8;
    unsigned int : 24;
    unsigned int reg_wdr_bg2_ly2_firc_1 : 8;
    unsigned int : 24;
    unsigned int reg_wdr_bg2_ly2_reci : 10;
    unsigned int : 22;
    unsigned int reg_wdr_bg2_ly3_firen : 1;
    unsigned int : 31;
    unsigned int reg_wdr_bg2_ly3_firc_0 : 8;
    unsigned int : 24;
    unsigned int reg_wdr_bg2_ly3_firc_1 : 8;
    unsigned int : 24;
    unsigned int reg_wdr_bg2_ly3_reci : 10;
    unsigned int : 22;
    unsigned int reg_wdr_bg2_r : 6;
    unsigned int : 26;
} __attribute__((packed)) infinity6d_reg_isp_wdr2;

#endif
