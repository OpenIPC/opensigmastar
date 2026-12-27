#ifndef _HAL_REG_ISP_XNR_H_
#define _HAL_REG_ISP_XNR_H_



typedef struct
{
    unsigned int reg_xnr_en : 1;
    unsigned int : 31;
    unsigned int reg_xnr_sw_rstz : 1;
    unsigned int : 31;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int reg_xnr_dw_th_u : 10;
    unsigned int : 22;
    unsigned int reg_xnr_dw_th_v : 10;
    unsigned int : 22;
    unsigned int reg_xnr_dw_th_bnd_u : 10;
    unsigned int : 22;
    unsigned int reg_xnr_dw_th_bnd_v : 10;
    unsigned int : 22;
    unsigned int reg_xnr_mean_yth : 10;
    unsigned int : 22;
    unsigned int reg_xnr_mean_uth : 10;
    unsigned int : 22;
    unsigned int reg_xnr_mean_vth : 10;
    unsigned int : 22;
    unsigned int reg_xnr_med_yth : 10;
    unsigned int : 22;
    unsigned int reg_xnr_med_uth : 10;
    unsigned int : 22;
    unsigned int reg_xnr_med_vth : 10;
    unsigned int : 22;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int reg_xnr_mode : 2;
    unsigned int : 30;
    unsigned int : 32;
    unsigned int reg_xnr_duv_lw : 10;
    unsigned int : 22;
    unsigned int reg_xnr_duv_gap : 4;
    unsigned int : 28;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int reg_xnr_mot_y_th_inc : 7;
    unsigned int : 25;
    unsigned int reg_xnr_mot_u_th_inc : 7;
    unsigned int : 25;
    unsigned int reg_xnr_mot_v_th_inc : 7;
    unsigned int : 25;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int reg_xnr_uvm_strength : 8;
    unsigned int : 24;
    unsigned int reg_xnr_blend : 9;
    unsigned int : 23;
    unsigned int reg_xnr_sat_mot_en : 1;
    unsigned int : 31;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int reg_xnr_desat_bymot_0 : 8;
    unsigned int : 24;
    unsigned int reg_xnr_desat_bymot_1 : 8;
    unsigned int : 24;
    unsigned int reg_xnr_desat_bymot_2 : 8;
    unsigned int : 24;
    unsigned int reg_xnr_desat_bymot_3 : 8;
    unsigned int : 24;
    unsigned int reg_xnr_desat_bymot_4 : 8;
    unsigned int : 24;
    unsigned int reg_xnr_desat_bymot_5 : 8;
    unsigned int : 24;
    unsigned int reg_xnr_desat_bymot_6 : 8;
    unsigned int : 24;
    unsigned int reg_xnr_desat_bymot_7 : 8;
    unsigned int : 24;
    unsigned int reg_xnr_desat_bymot_8 : 8;
    unsigned int : 24;
    unsigned int reg_xnr_desat_bymot_9 : 8;
    unsigned int : 24;
    unsigned int reg_xnr_desat_bymot_10 : 8;
    unsigned int : 24;
    unsigned int reg_xnr_desat_bymot_11 : 8;
    unsigned int : 24;
    unsigned int reg_xnr_desat_bymot_12 : 8;
    unsigned int : 24;
    unsigned int reg_xnr_desat_bymot_13 : 8;
    unsigned int : 24;
    unsigned int reg_xnr_desat_bymot_14 : 8;
    unsigned int : 24;
    unsigned int reg_xnr_desat_bymot_15 : 8;
    unsigned int : 24;
} __attribute__((packed)) hal_reg_isp_xnr;

#endif
