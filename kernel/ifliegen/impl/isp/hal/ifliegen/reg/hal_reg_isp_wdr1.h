#ifndef _HAL_REG_ISP_WDR1_H_
#define _HAL_REG_ISP_WDR1_H_



typedef struct
{
    unsigned int reg_wdr_bg1_sigma_0 : 12;
    unsigned int : 20;
    unsigned int reg_wdr_bg1_sigma_1 : 12;
    unsigned int : 20;
    unsigned int reg_wdr_bg1_sigma_2 : 12;
    unsigned int : 20;
    unsigned int reg_wdr_eis_bg1_m : 3;
    unsigned int : 1;
    unsigned int reg_wdr_eis_bg1_n : 3;
    unsigned int : 25;
    unsigned int reg_wdr_eis_bg1_ofsx : 10;
    unsigned int : 22;
    unsigned int reg_wdr_eis_bg1_ofsy : 10;
    unsigned int : 22;
    unsigned int reg_wdr_eis_bg1_xm1 : 5;
    unsigned int : 3;
    unsigned int reg_wdr_eis_bg1_ym1 : 5;
    unsigned int : 19;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int reg_wdr_bg1_boxw : 10;
    unsigned int : 22;
    unsigned int reg_wdr_bg1_boxh : 10;
    unsigned int : 22;
    unsigned int reg_wdr_bg1_reci_mw : 13;
    unsigned int : 19;
    unsigned int reg_wdr_bg1_reci_mh : 13;
    unsigned int : 19;
    unsigned int reg_wdr_bg1_xnum_m1 : 5;
    unsigned int : 3;
    unsigned int reg_wdr_bg1_ynum_m1 : 5;
    unsigned int : 19;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int reg_wdr_bg1_firh_0 : 9;
    unsigned int : 23;
    unsigned int reg_wdr_bg1_firh_1 : 9;
    unsigned int : 23;
    unsigned int reg_wdr_bg1_firh_2 : 9;
    unsigned int : 23;
    unsigned int reg_wdr_bg1_firh_3 : 9;
    unsigned int : 23;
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
    unsigned int reg_wdr_bg1_firv_0 : 9;
    unsigned int : 23;
    unsigned int reg_wdr_bg1_firv_1 : 9;
    unsigned int : 23;
    unsigned int reg_wdr_bg1_firv_2 : 9;
    unsigned int : 23;
    unsigned int reg_wdr_bg1_firv_3 : 9;
    unsigned int : 23;
} __attribute__((packed)) hal_reg_isp_wdr1;

#endif
