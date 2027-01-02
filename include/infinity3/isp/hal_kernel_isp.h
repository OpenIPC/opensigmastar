#ifndef _HAL_KERNEL_ISP_H_
#define _HAL_KERNEL_ISP_H_

#include "MsTypes.h"

typedef struct
{
    u32 reg_af_5x5_sta_en : 1;
    u32 reg_af_sta_mode : 1;
    u32 reg_af_once_trig : 1;
    u32 : 5;
    u32 reg_af_shift : 1;
    u32 rsvd_0x01_0x01[1];
} isp_af_cfg;

typedef struct
{
    u32 reg_af_5x5_sta_win_x_offset : 12;
    u32 : 20;
    u32 reg_af_5x5_sta_win_y_offset : 12;
    u32 : 20;
    u32 reg_af_5x5_sta_win_x_size : 12;
    u32 : 20;
    u32 reg_af_5x5_sta_win_y_size : 12;
} isp_af_win_cfg;

typedef struct
{
    u32 reg_af_sta_contrast_value_r_l : 16;
    u32 : 16;
    u32 reg_af_sta_contrast_value_r_h : 12;
    u32 : 20;
    u32 reg_af_sta_contrast_value_g_l : 16;
    u32 : 16;
    u32 reg_af_sta_contrast_value_g_h : 12;
    u32 : 20;
    u32 reg_af_sta_contrast_value_b_l : 16;
    u32 : 16;
    u32 reg_af_sta_contrast_value_b_h : 12;
} is_af_statistics;

typedef struct
{
    isp_af_cfg af_cfg;
    isp_af_win_cfg af_win[5];
    u32 rsvd_0x16_0x17[2];
    is_af_statistics af_statistics[5];
} isp5_af_cfg_t;

typedef struct
{
    u8 o0 : 4;
    u8 e0 : 4;
    u8 o1 : 4;
    u8 e1 : 4;
    u8 : 8;
    u8 : 8;
} dnr_table;

typedef struct
{
    u32 reg_isp_statis_en : 1;
    u32 reg_statis_once_trig : 1;
    u32 reg_ae_win0_en : 1;
    u32 reg_ae_win1_en : 1;
    u32 : 4;
    u32 reg_ae_int_row_num : 7;
    u32 : 17;
    u32 reg_blksize_x_m1 : 5;
    u32 : 3;
    u32 reg_blksize_y_m1 : 5;
    u32 : 19;
    u32 reg_blknum_x_m1 : 7;
    u32 : 1;
    u32 reg_blknum_y_m1 : 7;
    u32 : 17;
    u32 reg_ae_div_lg : 16;
    u32 : 16;
    u32 reg_ae_div_sm : 16;
    u32 : 16;
    u32 reg_ae_div_g : 16;
    u32 : 16;
    u32 reg_ae_statis_base_l : 16;
    u32 : 16;
    u32 reg_ae_statis_base_m : 11;
    u32 : 21;
    u32 reg_awb_statis_base_l : 16;
    u32 : 16;
    u32 reg_awb_statis_base_h : 11;
    u32 : 21;
    u32 reg_ae_stawin_x_offset_0 : 7;
    u32 : 1;
    u32 reg_ae_stawin_x_size_m1_0 : 7;
    u32 : 17;
    u32 reg_ae_stawin_y_offset_0 : 7;
    u32 : 1;
    u32 reg_ae_stawin_y_size_m1_0 : 7;
    u32 : 17;
    u32 reg_ae_stawin_x_offset_1 : 7;
    u32 : 1;
    u32 reg_ae_stawin_x_size_m1_1 : 7;
    u32 : 17;
    u32 reg_ae_stawin_y_offset_1 : 7;
    u32 : 1;
    u32 reg_ae_stawin_y_size_m1_1 : 7;
    u32 : 17;
    u32 reg_statis_awb_mi_lenx4 : 2;
    u32 reg_statis_awb_mi_mask_cycx16 : 6;
    u32 reg_statis_avg_mi_lenx4 : 2;
    u32 reg_statis_avg_mi_mask_cycx16 : 6;
    u32 : 16;
    u32 reg_statis_histo_mi_lenx4 : 2;
    u32 reg_statis_histo_mi_mask_cycx16 : 6;
    u32 : 24;
    u32 reg_ae_max_wadr_l : 16;
    u32 : 16;
    u32 reg_ae_max_wadr_h : 11;
    u32 : 21;
    u32 reg_awb_max_wadr_l : 16;
    u32 : 16;
    u32 reg_awb_max_wadr_h : 11;
    u32 rsvd_0x14_0x1f[12];
    u32 reg_en_alsc : 1;
    u32 reg_alsc_blk_mode : 1;
    u32 reg_alsc_dither_en : 1;
    u32 : 5;
    u32 reg_alsc_dbg_en : 3;
    u32 reg_alsc_dbg_shift : 2;
    u32 : 19;
    u32 reg_alsc_offsetx : 12;
    u32 : 20;
    u32 reg_alsc_offsety : 12;
    u32 : 20;
    u32 reg_alsc_gtbl_width_m1 : 8;
    u32 reg_alsc_gtbl_height_m1 : 8;
    u32 : 16;
    u32 reg_alsc_gtbl_pitch : 8;
    u32 : 24;
    u32 reg_coef_buf_wd_l : 16;
    u32 : 16;
    u32 reg_coef_buf_wd_h : 16;
    u32 : 16;
    u32 reg_coef_buf_adr : 5;
    u32 : 2;
    u32 reg_coef_buf_sel_v : 1;
    u32 reg_coef_buf_we : 1;
    u32 reg_coef_buf_re : 1;
    u32 : 22;
    u32 reg_coef_buf_rd_l : 16;
    u32 : 16;
    u32 reg_coef_buf_rd_h : 16;
    u32 rsvd_0x2a_0x2f[6];
    u32 reg_dnr_en : 1;
    u32 reg_dnr_lum_en : 1;
    u32 reg_dnr_lum_sh : 1;
    u32 : 1;
    u32 reg_dnr_filter_en : 1;
    u32 reg_dnr_filter_mode : 2;
    u32 : 1;
    u32 reg_dnr_filter_div0 : 3;
    u32 : 1;
    u32 reg_dnr_filter_div1 : 2;
    unsigned int : 16;
    dnr_table reg_dnr_lum_table[2];
    u32 reg_dnr_table_sel : 1;
    u32 reg_dnr_nondither_method : 1;
    u32 reg_dnr_nondither_method_mode : 1;
    u32 reg_round_mode : 2;
    u32 : 3;
    u32 reg_sticky_solver_th : 5;
    u32 : 2;
    u32 reg_sticky_solver_en : 1;
    unsigned int : 16;
    dnr_table reg_dnr_tabley[4];
    u32 reg_dnr_fb_base_0_l : 16;
    u32 : 16;
    u32 reg_dnr_fb_base_0_h : 11;
    u32 : 21;
    u32 reg_dnr_fb_base_1_l : 16;
    u32 : 16;
    u32 reg_dnr_fb_base_1_h : 11;
    u32 : 21;
    u32 reg_dnr_fb_pitch_in_tile : 4;
    u32 reg_dnr_wdma_pri_thd : 4;
    u32 reg_dnr_rdma_pri_thd : 4;
    u32 reg_dnr_rdma_hpri_en : 1;
    u32 : 19;
    u32 reg_motion_en : 1;
    u32 : 7;
    u32 reg_motion_thrd : 8;
    u32 : 16;
    u32 reg_mot_fb_base_l : 16;
    u32 : 16;
    u32 reg_mot_fb_base_h : 11;
    u32 : 21;
    u32 reg_dnr_wdma_uaddr_l : 16;
    u32 : 16;
    u32 reg_dnr_wdma_uaddr_h : 11;
    u32 : 4;
    u32 reg_dnr_wdma_adr_over_max : 1;
    u32 : 16;
    u32 reg_dnr_ofrm_sel : 2;
    u32 reg_rot_ofrm_sel : 1;
    u32 : 29;
    u32 reg_rot_en : 1;
    u32 reg_rot_rate_cyc : 4;
    u32 : 27;
    u32 reg_dnr_wdma_status : 16;
    u32 : 16;
    u32 reg_dnr_rdma_status : 16;
} isp3_stats_t;

typedef struct
{
    u32 reg_isp_load_sram_id : 4;
    u32 reg_isp_sram_read_id : 4;
    u32 reg_isp_sram_rw : 1;
    u32 reg_isp_miu2sram_en : 1;
    u32 reg_isp_load_register_non_full : 1;
    u32 reg_isp_load_done : 1;
    u32 reg_isp_load_wait_hardware_ready_en : 1;
    u32 reg_isp_load_water_level : 2;
    u32 reg_isp_load_sw_rst : 1;
    u32 : 16;
    u32 reg_isp_load_amount : 16;
    u32 : 16;
    u32 reg_isp_sram_st_addr : 16;
    u32 : 16;
    u32 reg_isp_load_st_addr_l : 16;
    u32 : 16;
    u32 reg_isp_load_st_addr_h : 16;
    u32 : 16;
    u32 reg_isp_sram_rd_addr : 16;
    u32 : 16;
    u32 reg_isp_sram_read_data : 16;
    u32 : 16;
    u32 reg_isp_load_register_w1r : 1;
    u32 reg_isp_load_st_w1r : 1;
    u32 reg_isp_sram_read_w1r : 1;
    u32 reg_isp_load_start_error_clear_w1r : 1;
    u32 : 28;
    u32 reg_isp_load_start_error : 1;
} isp4_miu_mload_t;

typedef struct
{
    u32 reg_en_isp : 1;
    u32 reg_en_sensor : 1;
    u32 reg_en_isp_obc : 1;
    u32 reg_en_isp_wbg0 : 1;
    u32 reg_en_isp_wbg1 : 1;
    u32 : 27;
    u32 reg_isp_sw_rstz : 1;
    u32 reg_sensor_sw_rstz : 1;
    u32 reg_sen_pwdn : 1;
    u32 reg_en_isp_clk_sensor_delay : 1;
    u32 reg_en_isp_lsc : 1;
    u32 : 2;
    u32 reg_en_isp_denoise : 1;
    u32 : 4;
    u32 reg_en_sensor_clk : 1;
    u32 : 2;
    u32 reg_load_reg : 1;
    u32 : 16;
    u32 : 14;
    u32 reg_db_batch_done : 1;
    u32 reg_db_batch_mode : 1;
} isp_block_cfg;

typedef struct
{
    u32 reg_fire_mode : 4;
    u32 : 4;
    u32 reg_sensor1_rst : 1;
    u32 reg_sensor1_pwrdn : 1;
    u32 reg_sensor2_rst : 1;
    u32 reg_sensor2_pwrdn : 1;
} isp_camsensor_ctl;

typedef struct
{
    u32 reg_isp_if_rmux_sel : 1;
    u32 : 3;
    u32 reg_isp_if_wmux_sel : 3;
    u32 : 1;
    u32 reg_isp_if_rvs_sel : 1;
    u32 reg_isp_icp_ack_tie1 : 1;
    u32 : 5;
    u32 reg_isp_if_state_rst : 1;
    u32 : 16;
    u32 reg_isp_if_src_sel : 1;
    u32 reg_isp2cmdq_vs_sel : 1;
    u32 : 2;
    u32 reg_isp_if_hs_mode_en : 1;
    u32 : 3;
    u32 reg_isp_if_dp_vc : 2;
    u32 : 2;
    u32 reg_isp_if_wdma_vc : 2;
    u32 rsvd_0x06_0x06[1];
    u32 reg_isp_sensor_mask : 1;
    u32 reg_isp_if_de_mode : 1;
} isp_src_cfg;

typedef struct
{
    u32 reg_en_sw_strobe : 1;
    u32 reg_sw_strobe : 1;
    u32 : 2;
    u32 reg_strobe_polarity : 1;
    u32 : 27;
    u32 reg_strobe_start : 15;
    u32 reg_strobe_ref : 1;
    u32 : 16;
    u32 reg_strobe_end : 15;
    u32 reg_en_hw_strobe : 1;
    u32 : 16;
    u32 reg_hw_strobe_cnt : 4;
    u32 : 10;
    u32 reg_hw_long_strobe_end_ref : 1;
    u32 reg_hw_strobe_mode : 1;
} isp_strobe_cfg;

typedef struct
{
    u32 reg_isp_bist_fail_read_lsb : 16;
    u32 : 16;
    u32 reg_isp_bist_fail_read_msb : 16;
} isp_bist_status;

typedef struct
{
    u32 reg_isp_master_mode : 1;
    u32 reg_isp_clk_sensor_polarity : 1;
    u32 reg_isp_sensor_format_left_sht : 2;
    u32 reg_isp_clk_sensor_delay : 2;
    u32 : 1;
    u32 reg_isp_sensor_bit_swap : 1;
    u32 reg_sensor_hsync_polarity : 1;
    u32 reg_sensor_vsync_polarity : 1;
    u32 reg_isp_sensor_format : 2;
    u32 reg_isp_sensor_rgb_in : 1;
    u32 : 1;
    u32 reg_isp_sensor_format_ext_mode : 2;
    u32 : 16;
    u32 reg_isp_sensor_array : 2;
    u32 : 2;
    u32 reg_isp_sensor_yuv_order : 1;
    u32 : 1;
    u32 reg_isp_sensor_yc16bit : 1;
    u32 : 1;
    u32 reg_isp_sensor_vs_dly : 2;
    u32 : 2;
    u32 reg_isp_sensor_hs_dly : 1;
} isp_sensorif_cfg;

typedef struct
{
    u32 reg_isp_crop_start_x : 12;
    u32 : 20;
    u32 reg_isp_crop_start_y : 12;
    u32 : 20;
    u32 reg_isp_crop_width : 12;
    u32 : 20;
    u32 reg_isp_crop_high : 12;
    u32 : 20;
    u32 reg_isp_wdma_crop_start_x : 12;
    u32 : 20;
    u32 reg_isp_wdma_crop_start_y : 12;
    u32 : 20;
    u32 reg_isp_wdma_crop_width : 16;
    u32 : 16;
    u32 reg_isp_wdma_crop_high : 12;
} isp_crop_cfg;

typedef struct
{
    u32 reg_isp_sensor_line_cnt : 12;
    u32 : 20;
    u32 reg_isp_busy : 1;
    u32 : 3;
    u32 reg_isp_sensor_vsync : 1;
    u32 reg_isp_sensor_hsync : 1;
    u32 : 9;
    u32 reg_isp_fifo_ful : 1;
} isp_status;

typedef struct
{
    u32 rsvd_0x22_0x22[1];
    u32 : 12;
    u32 reg_isp_fpga_clk_polarity : 1;
    u32 : 19;
    u32 : 4;
    u32 reg_capture_en : 1;
    u32 reg_fpga_read_mode : 1;
    u32 reg_dbgsen_oen : 1;
} isp_debug_cfg;

typedef struct
{
    u32 reg_c_irq_mask3 : 8;
    u32 : 24;
    u32 reg_c_irq_force3 : 8;
    u32 reg_c_irq_clr3 : 8;
    u32 : 16;
    u32 reg_irq_final_status3 : 8;
    u32 reg_irq_raw_status3 : 8;
    u32 : 16;
    u32 reg_c_irq_mask : 16;
    u32 : 16;
    u32 reg_c_irq_force : 16;
    u32 : 16;
    u32 reg_c_irq_clr : 16;
    u32 : 16;
    u32 reg_irq_final_status : 16;
    u32 : 16;
    u32 reg_irq_raw_status : 16;
} isp_irq_cfg;

typedef struct
{
    u32 reg_c_irq_mask2 : 4;
    u32 : 4;
    u32 reg_c_irq_force2 : 4;
    u32 : 20;
    u32 reg_c_irq_clr2 : 4;
    u32 : 28;
    u32 reg_irq_final_status2 : 4;
    u32 : 4;
    u32 reg_irq_raw_status2 : 4;
} isp_irq_cfg2;

typedef struct
{
    u32 val : 13;
} isp_ccm_coeff;

typedef struct
{
    u32 reg_c_filter : 3;
    u32 reg_ipm_h_mirror : 1;
    u32 reg_44to42_dith_en : 1;
    u32 reg_rgb2yuv_dith_en : 1;
    u32 : 26;
    u32 reg_color_c_dith_en : 1;
    u32 : 31;
    u32 reg_isp_cc_cmc_en : 1;
    u32 reg_isp_cc_y_sub_16_en : 1;
    u32 reg_isp_cc_r_sub_16_en : 1;
    u32 reg_isp_cc_b_sub_16_en : 1;
    u32 reg_isp_cc_y_add_16_post_en : 1;
    u32 reg_isp_cc_r_add_16_post_en : 1;
    u32 reg_isp_cc_b_add_16_post_en : 1;
    u32 reg_isp_cc_cb_add_128_post_en : 1;
    u32 reg_isp_cc_cr_add_128_post_en : 1;
    u32 reg_isp_cc_rran : 1;
    u32 reg_isp_cc_gran : 1;
    u32 reg_isp_cc_bran : 1;
    isp_ccm_coeff ccm_coeff[9];
    u32 reg_isp_r2y_cmc_en : 1;
    u32 reg_isp_r2y_y_sub_16_en : 1;
    u32 reg_isp_r2y_r_sub_16_en : 1;
    u32 reg_isp_r2y_b_sub_16_en : 1;
    u32 reg_isp_r2y_y_add_16_post_en : 1;
    u32 reg_isp_r2y_r_add_16_post_en : 1;
    u32 reg_isp_r2y_b_add_16_post_en : 1;
    u32 reg_isp_r2y_cb_add_128_post_en : 1;
    u32 reg_isp_r2y_cr_add_128_post_en : 1;
    u32 reg_isp_r2y_rran : 1;
    u32 reg_isp_r2y_gran : 1;
    u32 reg_isp_r2y_bran : 1;
    isp_ccm_coeff r2y_coeff[9];
} isp_ccm_cfg;

typedef struct
{
    u32 reg_isp_gamma_10to12_en : 1;
    u32 reg_isp_gamma_10to12_max_en : 1;
    u32 reg_isp_gamma_10to12_max_data : 12;
    u32 : 18;
    u32 reg_isp_gamma_crct_en : 1;
    u32 reg_isp_gamma_crct_max_en : 1;
    u32 reg_isp_gamma_crct_max_data : 10;
    u32 rsvd_0x48_0x51[10];
    u32 reg_gamma_c_dith_en : 1;
    u32 reg_gamma_ctl_reserved : 15;
    u32 rsvd_0x53_0x5f[13];
} isp_gamma_cfg;

typedef struct
{
    u32 reg_edge_enable : 1;
    u32 : 31;
    u32 reg_blank_space : 12;
    u32 : 20;
    u32 reg_rdpath_en : 1;
    u32 reg_wrpath_en : 1;
    u32 : 30;
    u32 reg_reserved1_m3isp : 16;
} isp_edge_cfg;

typedef struct
{
    u32 : 1;
    u32 reg_isp_dbgw_en : 1;
    u32 reg_isp_dp_gated_clk_en : 1;
    u32 reg_m3isp_rawdn_gated_clk_en : 1;
    u32 reg_m3isp_kernel_gated_clk_en : 1;
    u32 reg_isp_dp_gated_clk_mode : 1;
    u32 : 1;
    u32 reg_latch_mode : 1;
    u32 reg_sensor_hsync : 1;
    u32 reg_sensor_vsync : 1;
} isp_gateclk_cfg;

typedef struct
{
    u32 reg_rdpath_swrst : 1;
    u32 reg_wrpath_swrst : 1;
    u32 reg_dbgwr_swrst : 1;
    u32 : 29;
    u32 reg_isp_dp_rstz_mode : 1;
    u32 reg_m3isp_rawdn_clk_force_dis : 1;
    u32 reg_isp_dp_clk_force_dis : 1;
    u32 reg_dspl2wdma_en : 1;
    u32 reg_dsp_mode : 3;
    u32 reg_fend_rstz_mode : 1;
} isp_pathclk_cfg;

typedef struct
{
    u32 : 32;
    u32 reg_hs_pipe : 4;
    u32 reg_s2p_hs_mask : 1;
    u32 reg_s2p_hs_pol : 1;
    u32 : 26;
    u32 : 32;
} isp_s2p_cfg;

typedef struct
{
    u32 reg_vdos_en : 1;
    u32 reg_vdos_yc_en : 1;
    u32 : 2;
    u32 reg_vdos_byer_mode : 1;
    u32 : 27;
    u32 reg_vdos_sblock_blk : 3;
    u32 : 5;
    u32 reg_vdos_dummy : 8;
    u32 : 16;
    u32 reg_vdos_x_st : 13;
    u32 : 19;
    u32 reg_vdos_y_st : 12;
    u32 : 20;
    u32 reg_vdos_sblock_width : 12;
    u32 : 20;
    u32 reg_vdos_sblock_height : 12;
} isp_eis_cfg;

typedef struct
{
    u32 reg_cfai_en : 1;
    u32 reg_cfai_bypass : 1;
    u32 reg_cfai_dnr_gavg_ref_en : 1;
    u32 reg_cfai_dnr_en : 1;
    u32 : 4;
    u32 reg_cfai_dnr_rb_ratio : 3;
    u32 : 1;
    u32 reg_cfai_dnr_g_ratio : 3;
    u32 : 17;
    u32 reg_demosaic_dvh_slope : 4;
    u32 : 4;
    u32 reg_demosaic_dvh_thrd : 4;
    u32 : 20;
    u32 reg_demosaic_cpxwei_slope : 4;
    u32 : 4;
    u32 reg_demosaic_cpxwei_thrd : 8;
    u32 : 16;
    u32 reg_nb_slope_m : 4;
    u32 : 4;
    u32 reg_nb_slope_s : 4;
} isp_cfai_params;

typedef struct
{
    u32 reg_rgb_falsecolor_en : 1;
    u32 reg_rgb_falsecolor_minmax_round : 1;
    u32 : 2;
    u32 reg_rgb_falsecolor_color_ratio : 3;
    u32 : 1;
    u32 reg_rgb_falsecolor_r_ratio : 3;
    u32 : 1;
    u32 reg_rgb_falsecolor_b_ratio : 3;
} isp_falsecolor;

typedef struct
{
    isp_block_cfg block_cfg;
    isp_camsensor_ctl camsensor_ctl;
    isp_src_cfg src_cfg;
    isp_strobe_cfg strobe_cfg;
    u32 rsvd_0x0c_0x0d[2];
    isp_bist_status bist_status;
    isp_sensorif_cfg sensorif_cfg;
    isp_crop_cfg crop_cfg;
    u32 reg_isp_rdma_cpx_enable : 1;
    u32 rsvd_0x1b_0x1d[3];
    u32 reg_isp_debug_lsb : 16;
    u32 : 16;
    u32 reg_isp_debug_msb : 8;
    u32 : 3;
    u32 reg_isp_debug_mux : 1;
    u32 reg_isp_debug_sel : 4;
    isp_status ro_status;
    isp_debug_cfg debug_cfg;
    isp_irq_cfg irq_cfg;
    isp_irq_cfg2 irq_cfg2;
    isp_ccm_cfg ccm_cfg;
    isp_gamma_cfg gamma_cfg;
    isp_edge_cfg edge_cfg;
    isp_gateclk_cfg gateclk_cfg;
    isp_pathclk_cfg pathclk_cfg;
    isp_s2p_cfg s2p_cfg;
    isp_eis_cfg eis_cfg;
    isp_cfai_params cfai_params;
    isp_falsecolor falsecolor_cfg;
    u32 rsvd_0x75_0x79[5];
    u32 reg_isp_frm_init_cnt : 7;
    u32 : 1;
    u32 reg_isp_frm_done_cnt : 7;
    u32 reg_isp_clr_frm_cnt : 1;
    u32 rsvd_0x7b_0x7d[3];
    u32 reg_sw_specify_int_line : 12;
    u32 : 20;
    u32 reg_debug_status_out : 8;
    u32 reg_debug_status_clr : 8;
} isp0_cfg_t;

typedef struct
{
    u32 reg_isp_obc_a : 8;
    u32 : 24;
    u32 reg_isp_lsc_center_x : 12;
    u32 : 20;
    u32 reg_isp_lsc_center_y : 12;
    u32 : 20;
    u32 reg_isp_lsc_shift : 5;
    u32 : 27;
    u32 reg_obc_dith_en : 1;
    u32 reg_lsc_dith_en : 1;
    u32 : 30;
    u32 reg_isp_obc_b : 14;
    u32 : 18;
    u32 reg_gm12to10_max_data : 10;
    u32 : 2;
    u32 reg_gm12to10_en : 1;
    u32 reg_gm12to10_max_en : 1;
} isp_obc_lsc_cfg;

typedef struct
{
    u32 reg_wbg_dith_en : 1;
    u32 : 31;
    u32 reg_isp_wbg_r_gain : 13;
    u32 : 19;
    u32 reg_isp_wbg_r_offset : 11;
    u32 : 21;
    u32 reg_isp_wbg_gr_gain : 13;
    u32 : 19;
    u32 reg_isp_wbg_gr_offset : 11;
    u32 : 21;
    u32 reg_isp_wbg_b_gain : 13;
    u32 : 19;
    u32 reg_isp_wbg_b_offset : 11;
    u32 : 21;
    u32 reg_isp_wbg_gb_gain : 13;
    u32 : 19;
    u32 reg_isp_wbg_gb_offset : 11;
} isp_wbg_cfg;

typedef struct
{
    u32 reg_isp_lsc_gain_base : 8;
    u32 reg_isp_lsc_gain_slope : 8;
} isp_gain_tbl;

typedef struct
{
    isp_gain_tbl r_gain_tbl[16];
    isp_gain_tbl g_gain_tbl[16];
    isp_gain_tbl b_gain_tbl[16];
} isp_lsc_params;

typedef struct
{
    u32 reg_isp_geq_enable : 1;
    u32 reg_isp_geq_abs_shift : 2;
    u32 : 1;
    u32 reg_isp_geq_th : 8;
    u32 : 20;
    u32 reg_isp_geq_th_stat : 8;
    u32 : 24;
    u32 reg_o_isp_geq_max_count : 16;
    u32 : 16;
    u32 reg_o_isp_geq_max_group : 4;
} isp_green_eq_cfg;

typedef struct
{
    u32 reg_isp_def_pix_en : 1;
    u32 : 31;
    u32 reg_isp_def_pix_no : 11;
    u32 : 21;
    u32 reg_isp_def_pix_crop_x : 12;
    u32 : 20;
    u32 reg_isp_def_pix_crop_y : 12;
    u32 : 20;
    u32 reg_isp_def_pix_crop_x_end : 12;
    u32 : 20;
    u32 reg_isp_def_pix_crop_y_end : 12;
} isp_defpix_cfg;

typedef struct
{
    u8 tbl0 : 4;
    u8 tbl1 : 4;
    u8 tbl2 : 4;
    u8 tbl3 : 4;
    u8 : 8;
    u8 : 8;
} snr_table;

typedef struct
{
    u32 reg_snr_en : 1;
    u32 : 7;
    u32 reg_snr_std_low_thrd : 8;
    u32 : 16;
    u32 reg_snr_strength_gain : 4;
    u32 : 1;
    u32 reg_snr_alpha_step : 3;
    unsigned int : 24;
    snr_table reg_snr_table[4];
    u32 reg_snr_nm_filter_en : 1;
    u32 : 31;
    u32 reg_snr_nm_gain : 6;
    u32 : 26;
    u32 reg_snr_nm_max_thrd : 4;
    u32 reg_snr_nm_min_thrd : 4;
    u32 : 24;
    u32 reg_spike_nr_en : 1;
    u32 : 7;
    u32 reg_spike_nr_coef : 4;
    u32 : 20;
    u32 reg_p_thrd : 8;
    u32 reg_p_thrd_1 : 5;
    u32 : 19;
    u32 reg_p_thrd_2 : 8;
    u32 reg_p_thrd_3 : 8;
    u32 : 16;
    u32 reg_d_11_21_step : 3;
    u32 : 1;
    u32 reg_d_31_step : 3;
    u32 : 1;
    u32 reg_yp_22_step : 3;
    u32 rsvd_0x7d_0x7f[3];
} isp_nr_cfg;

typedef struct
{
    u32 reg_snr_std_low_thrd_r_pix : 8;
    u32 reg_snr_std_low_thrd_b_pix : 8;
    u32 : 16;
    u32 reg_snr_strength_gain_r_pix : 4;
    u32 : 1;
    u32 reg_snr_alpha_step_r_pix : 3;
    u32 reg_snr_strength_gain_b_pix : 4;
    u32 : 1;
    u32 reg_snr_alpha_step_b_pix : 3;
    unsigned int : 16;
    snr_table reg_snr_table_r_pix[4];
    snr_table reg_snr_table_b_pix[4];
    u32 rsvd_0x5a_0x5f[6];
    u32 reg_snr_nm_gain_r_pix : 6;
    u32 : 2;
    u32 reg_snr_nm_gain_b_pix : 6;
    u32 : 18;
    u32 reg_snr_nm_max_thrd_r_pix : 4;
    u32 reg_snr_nm_min_thrd_r_pix : 4;
    u32 reg_snr_nm_max_thrd_b_pix : 4;
    u32 reg_snr_nm_min_thrd_b_pix : 4;
} isp_nr_rb_cfg;

typedef struct
{
    isp_obc_lsc_cfg obc_lsc_cfg;
    isp_wbg_cfg wbg_cfg;
    isp_lsc_params lsc_params;
    isp_green_eq_cfg geq_cfg;
    u32 rsvd_0x44_0x47[4];
    isp_defpix_cfg defpix_cfg;
    u32 rsvd_0x4e_0x4f[2];
    isp_nr_rb_cfg nr_rb_cfg;
    u32 rsvd_0x62_0x67[6];
    u32 reg_isp_lsc_glb_gain : 8;
    u32 rsvd_0x69_0x6f[7];
    isp_nr_cfg nr_cfg;
} isp1_cfg_t;

typedef struct
{
    u32 reg_isp_rdma_en : 1;
    u32 : 1;
    u32 reg_isp_dma_ring_buf_en : 1;
    u32 : 1;
    u32 reg_isp_rdma_auto : 1;
    u32 : 2;
    u32 reg_isp_rdma_rreq_hpri_set : 1;
    u32 reg_isp_rdma_mode : 2;
    u32 : 5;
    u32 reg_isp_rdma_rreq_rst : 1;
    u32 : 16;
    u32 reg_isp_rdma_pitch : 12;
    u32 : 20;
    u32 reg_isp_dma_ring_buf_sz : 4;
    u32 rsvd_0x03_0x07[5];
    u32 reg_isp_rdma_base_l : 16;
    u32 : 16;
    u32 reg_isp_rdma_base_h : 11;
    u32 rsvd_0x0a_0x0b[2];
    u32 reg_isp_rdma_rreq_thrd : 3;
    u32 : 1;
    u32 reg_isp_rdma_rreq_hpri : 4;
    u32 reg_isp_rdma_rreq_max : 4;
    u32 : 20;
    u32 reg_isp_rdma_tg_hblk : 6;
    u32 rsvd_0x0e_0x0f[2];
    u32 reg_isp_rdma_trigger : 1;
    u32 rsvd_0x11_0x16[6];
    u32 reg_sw_rst_mode : 8;
    u32 rsvd_0x18_0x1e[7];
    u32 reg_isp_rdma_eof_read : 1;
} isp_rdma_cfg;

typedef struct
{
    u32 reg_isp_wdma_en : 1;
    u32 : 2;
    u32 reg_isp_wdma_wbe_mask : 1;
    u32 reg_isp_wdma_auto : 1;
    u32 : 2;
    u32 reg_isp_wdma_wreq_hpri_set : 1;
    u32 reg_isp_wdma_mode : 2;
    u32 : 5;
    u32 reg_isp_wdma_wreq_rst : 1;
    u32 : 16;
    u32 reg_isp_wdma_pitch : 13;
    u32 rsvd_0x22_0x24[3];
    u32 : 15;
    u32 reg_isp_wdma_height_en : 1;
    u32 : 16;
    u32 reg_isp_wdma_w_limit_adr_l : 16;
    u32 : 16;
    u32 reg_isp_wdma_w_limit_adr_h : 11;
    u32 : 4;
    u32 reg_isp_wdma_w_limit_en : 1;
    u32 : 16;
    u32 reg_isp_wdma_base_l : 16;
    u32 : 16;
    u32 reg_isp_wdma_base_h : 11;
    u32 rsvd_0x2a_0x2b[2];
    u32 reg_isp_wdma_wreq_thrd : 3;
    u32 : 1;
    u32 reg_isp_wdma_wreq_hpri : 4;
    u32 reg_isp_wdma_wreq_max : 4;
    u32 rsvd_0x2d_0x2f[3];
    u32 reg_isp_wdma_trigger : 1;
    u32 reg_isp_wdma_trigger_mode : 1;
    u32 : 6;
    u32 reg_isp_wdma_align_en : 1;
    u32 rsvd_0x31_0x3e[14];
    u32 reg_isp_wdma_eof_read : 1;
    u32 : 7;
    u32 reg_isp_wdma_lb_full_read : 1;
    u32 : 6;
    u32 reg_isp_wdma_status_clr : 1;
} isp_wdma_cfg;

typedef struct
{
    isp_rdma_cfg rdma_cfg;
    isp_wdma_cfg wdma_cfg;
    u32 reg_mreq_always_active : 1;
    u32 reg_mreq_force_off : 1;
    u32 reg_mreq_wdma_mode : 1;
} isp6_dma_cfg_t;

typedef struct
{
    u32 reg_i2c_en : 1;
    u32 : 7;
    u32 reg_i2c_rstz : 1;
    u32 : 23;
    u32 reg_sen_m2s_2nd_reg_adr : 8;
    u32 : 24;
    u32 reg_sen_m2s_sw_ctrl : 1;
    u32 reg_sen_m2s_mode : 1;
    u32 reg_sen_m2s_cmd_bl : 1;
    u32 reg_sen_m2s_reg_adr_mode : 1;
    u32 : 10;
    u32 reg_sda_i : 1;
    u32 reg_m2s_status : 1;
    u32 : 16;
    u32 reg_sen_m2s_cmd : 16;
    u32 : 16;
    u32 reg_sen_m2s_rw_d : 16;
    u32 : 16;
    u32 reg_sen_prescale : 10;
    u32 : 22;
    u32 reg_sen_sw_scl_oen : 1;
    u32 reg_sen_sw_sda_oen : 1;
    u32 : 30;
    u32 reg_sen_rd : 16;
} isp7_i2c_cfg_t;

typedef struct
{
    u32 reg_pat_tgen_en : 1;
    u32 reg_pat_dgen_en : 1;
    u32 reg_pat_hsgen_en : 1;
    u32 reg_pat_dgen_rst : 1;
    u32 reg_pat_sensor_array : 2;
    u32 reg_pat_de_rate : 3;
} isp7_pgen_cfg_t;

#endif
