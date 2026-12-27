#ifndef _REG_PRELOADWP_H_
#define _REG_PRELOADWP_H_

typedef struct _reg_reg_preloadwp_ reg_reg_preloadwp;

#include "mhve_def.h"

struct _reg_reg_preloadwp_
{
    union
    {
        struct
        {
            uint32 reg_wp_global_gate_force_off : 1;
            uint32 reg_wp_global_gate_force_on : 1;
            uint32 reg_wpcur_ldr_gate_en : 1;
            uint32 reg_preload_clk_gate_en : 1;
            uint32 reg_hvsd_dyn_gate_en : 1;
            uint32 reg_dda_dyn_gate_en : 1;
            uint32 reg_fbcd_ring_enable : 1;
            uint32 reg_fbcd_dec_enable : 1;
            uint32 reg_ge_first_trig_dly_en : 1;
            uint32 preload0_rsvd_10 : 23;
        };
        uint32 preload0;
    };
    uint32 preload0_addr;
    union
    {
        struct
        {
            uint32 reg_a2m_debug_en : 1;
            uint32 reg_debug_status_sel : 1;
            uint32 reg_prp_preload_mode : 1;
            uint32 reg_row_diff_marginal : 4;
            uint32 reg_pload_rreq_wait_cnt : 10;
            uint32 reg_cur_cmd_wait_thre : 2;
            uint32 reg_cur_cmd_wait_en : 1;
            uint32 reg_color_bar_fc_idex : 3;
            uint32 reg_color_bar_en : 1;
            uint32 reg_max_offset_chk_en : 1;
            uint32 reg_pload_rreq_en4_mask : 1;
            uint32 preload1_rsvd_12 : 6;
        };
        uint32 preload1;
    };
    uint32 preload1_addr;
    union
    {
        struct
        {
            uint32 reg_rhpriority_number : 8;
            uint32 reg_rreq_outstand_num : 8;
            uint32 reg_max_rreq_number : 8;
            uint32 preload2_rsvd_4 : 8;
        };
        uint32 preload2;
    };
    uint32 preload2_addr;
    union
    {
        struct
        {
            uint32 reg_header_ystart : 32;
        };
        uint32 preload3;
    };
    uint32 preload3_addr;
    union
    {
        struct
        {
            uint32 reg_header_yenda : 32;
        };
        uint32 preload4;
    };
    uint32 preload4_addr;
    union
    {
        struct
        {
            uint32 reg_header_ybufsize : 23;
            uint32 preload5_rsvd_2 : 9;
        };
        uint32 preload5;
    };
    uint32 preload5_addr;
    union
    {
        struct
        {
            uint32 reg_header_cstart : 32;
        };
        uint32 preload6;
    };
    uint32 preload6_addr;
    union
    {
        struct
        {
            uint32 reg_header_cenda : 32;
        };
        uint32 preload7;
    };
    uint32 preload7_addr;
    union
    {
        struct
        {
            uint32 reg_header_cbufsize : 23;
            uint32 preload8_rsvd_2 : 9;
        };
        uint32 preload8;
    };
    uint32 preload8_addr;
    union
    {
        struct
        {
            uint32 reg_payload_ystart : 32;
        };
        uint32 preload9;
    };
    uint32 preload9_addr;
    union
    {
        struct
        {
            uint32 reg_payload_yenda : 32;
        };
        uint32 preload10;
    };
    uint32 preload10_addr;
    union
    {
        struct
        {
            uint32 reg_payload_ybufsize : 23;
            uint32 preload11_rsvd_2 : 9;
        };
        uint32 preload11;
    };
    uint32 preload11_addr;
    union
    {
        struct
        {
            uint32 reg_payload_cstart : 32;
        };
        uint32 preload12;
    };
    uint32 preload12_addr;
    union
    {
        struct
        {
            uint32 reg_payload_cenda : 32;
        };
        uint32 preload13;
    };
    uint32 preload13_addr;
    union
    {
        struct
        {
            uint32 reg_payload_cbufsize : 23;
            uint32 preload14_rsvd_2 : 9;
        };
        uint32 preload14;
    };
    uint32 preload14_addr;
    union
    {
        struct
        {
            uint32 reg_payload_cstride : 16;
            uint32 reg_payload_ystride : 16;
        };
        uint32 preload15;
    };
    uint32 preload15_addr;
    union
    {
        struct
        {
            uint32 reg_max_offset_yadr : 24;
            uint32 preload16_rsvd_2 : 8;
        };
        uint32 preload16;
    };
    uint32 preload16_addr;
    union
    {
        struct
        {
            uint32 reg_max_offset_cadr : 24;
            uint32 preload17_rsvd_2 : 8;
        };
        uint32 preload17;
    };
    uint32 preload17_addr;
    union
    {
        struct
        {
            uint32 reg_debug_status_0 : 32;
        };
        uint32 preload_debug0;
    };
    uint32 preload_debug0_addr;
    union
    {
        struct
        {
            uint32 reg_debug_status_1 : 32;
        };
        uint32 preload_debug1;
    };
    uint32 preload_debug1_addr;
    union
    {
        struct
        {
            uint32 reg_debug_status_2 : 32;
        };
        uint32 preload_debug2;
    };
    uint32 preload_debug2_addr;
    union
    {
        struct
        {
            uint32 reg_debug_status_3 : 32;
        };
        uint32 preload_debug3;
    };
    uint32 preload_debug3_addr;
    union
    {
        struct
        {
            uint32 reg_debug_status_4 : 32;
        };
        uint32 preload_debug4;
    };
    uint32 preload_debug4_addr;
    union
    {
        struct
        {
            uint32 reg_debug_status_5 : 32;
        };
        uint32 preload_debug5;
    };
    uint32 preload_debug5_addr;
    union
    {
        struct
        {
            uint32 reg_debug_status_6 : 32;
        };
        uint32 preload_debug6;
    };
    uint32 preload_debug6_addr;
    union
    {
        struct
        {
            uint32 reg_debug_lat_data_0 : 32;
        };
        uint32 preload_debug7;
    };
    uint32 preload_debug7_addr;
    union
    {
        struct
        {
            uint32 reg_debug_lat_data_1 : 32;
        };
        uint32 preload_debug8;
    };
    uint32 preload_debug8_addr;
    union
    {
        struct
        {
            uint32 reg_debug_lat_data_2 : 32;
        };
        uint32 preload_debug9;
    };
    uint32 preload_debug9_addr;
    union
    {
        struct
        {
            uint32 reg_debug_lat_data_3 : 32;
        };
        uint32 preload_debug10;
    };
    uint32 preload_debug10_addr;
    union
    {
        struct
        {
            uint32 reg_debug_status_7 : 32;
        };
        uint32 preload_debug11;
    };
    uint32 preload_debug11_addr;
    union
    {
        struct
        {
            uint32 reg_debug_status_8 : 32;
        };
        uint32 preload_debug12;
    };
    uint32 preload_debug12_addr;
    union
    {
        struct
        {
            uint32 reg_debug_status_9 : 32;
        };
        uint32 preload_debug13;
    };
    uint32 preload_debug13_addr;
    union
    {
        struct
        {
            uint32 reg_debug_status_10 : 32;
        };
        uint32 preload_debug14;
    };
    uint32 preload_debug14_addr;
    union
    {
        struct
        {
            uint32 reg_debug_status_11 : 32;
        };
        uint32 preload_debug15;
    };
    uint32 preload_debug15_addr;
    union
    {
        struct
        {
            uint32 reg_debug_status_12 : 32;
        };
        uint32 preload_debug16;
    };
    uint32 preload_debug16_addr;
    union
    {
        struct
        {
            uint32 reg_debug_status_13 : 32;
        };
        uint32 preload_debug17;
    };
    uint32 preload_debug17_addr;
    union
    {
        struct
        {
            uint32 reg_debug_status_14 : 32;
        };
        uint32 preload_debug18;
    };
    uint32 preload_debug18_addr;
    union
    {
        struct
        {
            uint32 reg_debug_status_15 : 32;
        };
        uint32 preload_debug19;
    };
    uint32 preload_debug19_addr;
    union
    {
        struct
        {
            uint32 reg_debug_status_16 : 32;
        };
        uint32 preload_debug20;
    };
    uint32 preload_debug20_addr;
    union
    {
        struct
        {
            uint32 reg_debug_status_17 : 32;
        };
        uint32 preload_debug21;
    };
    uint32 preload_debug21_addr;
    union
    {
        struct
        {
            uint32 reg_debug_status_18 : 32;
        };
        uint32 preload_debug22;
    };
    uint32 preload_debug22_addr;
    union
    {
        struct
        {
            uint32 reg_debug_status_19 : 32;
        };
        uint32 preload_debug23;
    };
    uint32 preload_debug23_addr;
    union
    {
        struct
        {
            uint32 reg_debug_status_20 : 32;
        };
        uint32 preload_debug24;
    };
    uint32 preload_debug24_addr;
    union
    {
        struct
        {
            uint32 preload_reserved14_used : 32;
        };
        uint32 preload_reserved14;
    };
    uint32 preload_reserved14_addr;
    union
    {
        struct
        {
            uint32 preload_reserved15_used : 32;
        };
        uint32 preload_reserved15;
    };
    uint32 preload_reserved15_addr;
    union
    {
        struct
        {
            uint32 preload_reserved16_used : 32;
        };
        uint32 preload_reserved16;
    };
    uint32 preload_reserved16_addr;
    union
    {
        struct
        {
            uint32 preload_reserved17_used : 32;
        };
        uint32 preload_reserved17;
    };
    uint32 preload_reserved17_addr;
    union
    {
        struct
        {
            uint32 reg_dda_v_ratio : 16;
            uint32 reg_dda_h_ratio : 16;
        };
        uint32 scdn16;
    };
    uint32 scdn16_addr;
    union
    {
        struct
        {
            uint32 reg_dda_out_height : 14;
            uint32 reg_dda_out_width : 14;
            uint32 reg_dda_v_enable : 1;
            uint32 reg_dda_h_enable : 1;
            uint32 scdn0_rsvd_5 : 2;
        };
        uint32 scdn0;
    };
    uint32 scdn0_addr;
    union
    {
        struct
        {
            uint32 reg_h_factor_ini : 23;
            uint32 scdn1_rsvd_2 : 9;
        };
        uint32 scdn1;
    };
    uint32 scdn1_addr;
    union
    {
        struct
        {
            uint32 reg_h_factor : 23;
            uint32 scdn2_rsvd_2 : 9;
        };
        uint32 scdn2;
    };
    uint32 scdn2_addr;
    union
    {
        struct
        {
            uint32 reg_h_coring_en_c : 1;
            uint32 reg_h_coring_th_c : 6;
            uint32 reg_h_fix_coef_en_c : 1;
            uint32 reg_h_fix_coef_mod_c : 3;
            uint32 reg_h_ram_off_mode_c : 1;
            uint32 reg_h_ram_coef_en_c : 1;
            uint32 reg_ven_ge_picture_debug : 1;
            uint32 reg_h_dith_en : 1;
            uint32 reg_hsd_enable : 1;
            uint32 reg_h_coring_en_y : 1;
            uint32 reg_h_coring_th_y : 6;
            uint32 reg_h_fix_coef_en_y : 1;
            uint32 reg_h_fix_coef_mod_y : 3;
            uint32 reg_h_ram_off_mode_y : 1;
            uint32 reg_h_ram_coef_en_y : 1;
            uint32 scdn3_rsvd_16 : 3;
        };
        uint32 scdn3;
    };
    uint32 scdn3_addr;
    union
    {
        struct
        {
            uint32 reg_v_factor_ini : 23;
            uint32 scdn4_rsvd_2 : 9;
        };
        uint32 scdn4;
    };
    uint32 scdn4_addr;
    union
    {
        struct
        {
            uint32 reg_v_factor : 23;
            uint32 scdn5_rsvd_2 : 9;
        };
        uint32 scdn5;
    };
    uint32 scdn5_addr;
    union
    {
        struct
        {
            uint32 reg_v_coring_en_c : 1;
            uint32 reg_v_coring_th_c : 6;
            uint32 reg_v_fix_coef_en_c : 1;
            uint32 reg_v_fix_coef_mod_c : 3;
            uint32 reg_v_ram_off_mode_c : 1;
            uint32 reg_v_ram_coef_en_c : 1;
            uint32 scdn6_rsvd_7 : 1;
            uint32 reg_v_dith_en : 1;
            uint32 reg_vsd_enable : 1;
            uint32 reg_v_coring_en_y : 1;
            uint32 reg_v_coring_th_y : 6;
            uint32 reg_v_fix_coef_en_y : 1;
            uint32 reg_v_fix_coef_mod_y : 3;
            uint32 reg_v_ram_off_mode_y : 1;
            uint32 reg_v_ram_coef_en_y : 1;
            uint32 scdn6_rsvd_16 : 3;
        };
        uint32 scdn6;
    };
    uint32 scdn6_addr;
    union
    {
        struct
        {
            uint32 reg_hvsd_coef_wd_0 : 32;
        };
        uint32 scdn7;
    };
    uint32 scdn7_addr;
    union
    {
        struct
        {
            uint32 reg_hvsd_coef_rw_en : 1;
            uint32 reg_fix_coef_ro_en : 1;
            uint32 reg_hvsd_coef_rw_sel : 1;
            uint32 reg_hvsd_coef_table_sel : 2;
            uint32 reg_hvsd_coef_adr : 6;
            uint32 reg_hvsd_coef_wd_1 : 8;
            uint32 scdn8_rsvd_7 : 13;
        };
        uint32 scdn8;
    };
    uint32 scdn8_addr;
    union
    {
        struct
        {
            uint32 reg_hvsd_out_height : 14;
            uint32 reg_scdn_bypass : 1;
            uint32 reg_avg_444to420 : 1;
            uint32 reg_hvsd_out_width : 14;
            uint32 scdn9_rsvd_5 : 2;
        };
        uint32 scdn9;
    };
    uint32 scdn9_addr;
    union
    {
        struct
        {
            uint32 reg_scdn_c_stride : 14;
            uint32 scdn10_rsvd_2 : 2;
            uint32 reg_scdn_y_stride : 14;
            uint32 scdn10_rsvd_4 : 2;
        };
        uint32 scdn10;
    };
    uint32 scdn10_addr;
    union
    {
        struct
        {
            uint32 reg_scdn_y_base : 32;
        };
        uint32 scdn11;
    };
    uint32 scdn11_addr;
    union
    {
        struct
        {
            uint32 reg_scdn_c_base : 32;
        };
        uint32 scdn12;
    };
    uint32 scdn12_addr;
    union
    {
        struct
        {
            uint32 reg_scdn_dbg_sel : 4;
            uint32 reg_imi_wr_bl_c : 5;
            uint32 reg_imi_wr_bl_y : 4;
            uint32 reg_imi_wr_bl_sel : 1;
            uint32 reg_scdn_imi_buf_mode : 1;
            uint32 scdn13_rsvd_6 : 17;
        };
        uint32 scdn13;
    };
    uint32 scdn13_addr;
    union
    {
        struct
        {
            uint32 reg_ro_ram_coef_rd_0 : 32;
        };
        uint32 scdn14;
    };
    uint32 scdn14_addr;
    union
    {
        struct
        {
            uint32 reg_bist_fail_scdn : 14;
            uint32 reg_ro_ram_coef_rd_1 : 8;
            uint32 scdn15_rsvd_3 : 10;
        };
        uint32 scdn15;
    };
    uint32 scdn15_addr;
    union
    {
        struct
        {
            uint32 reg_scdn_debug0 : 32;
        };
        uint32 scdn_debug0;
    };
    uint32 scdn_debug0_addr;
    union
    {
        struct
        {
            uint32 reg_scdn_debug1 : 32;
        };
        uint32 scdn_debug1;
    };
    uint32 scdn_debug1_addr;
    union
    {
        struct
        {
            uint32 reg_scdn_debug2 : 32;
        };
        uint32 scdn_debug2;
    };
    uint32 scdn_debug2_addr;
    union
    {
        struct
        {
            uint32 reg_scdn_debug3 : 32;
        };
        uint32 scdn_debug3;
    };
    uint32 scdn_debug3_addr;
    union
    {
        struct
        {
            uint32 reg_scdn_debug4 : 32;
        };
        uint32 scdn_debug4;
    };
    uint32 scdn_debug4_addr;
    union
    {
        struct
        {
            uint32 reg_scdn_debug5 : 32;
        };
        uint32 scdn_debug5;
    };
    uint32 scdn_debug5_addr;
    union
    {
        struct
        {
            uint32 reg_scdn_debug6 : 32;
        };
        uint32 scdn_debug6;
    };
    uint32 scdn_debug6_addr;
    union
    {
        struct
        {
            uint32 reg_scdn_debug7 : 32;
        };
        uint32 scdn_debug7;
    };
    uint32 scdn_debug7_addr;
    union
    {
        struct
        {
            uint32 reg_scdn_debug8 : 32;
        };
        uint32 scdn_debug8;
    };
    uint32 scdn_debug8_addr;
    union
    {
        struct
        {
            uint32 reg_scdn_debug9 : 32;
        };
        uint32 scdn_debug9;
    };
    uint32 scdn_debug9_addr;
    union
    {
        struct
        {
            uint32 reg_scdn_debug10 : 32;
        };
        uint32 scdn_debug10;
    };
    uint32 scdn_debug10_addr;
    union
    {
        struct
        {
            uint32 reg_scdn_debug11 : 32;
        };
        uint32 scdn_debug11;
    };
    uint32 scdn_debug11_addr;
    union
    {
        struct
        {
            uint32 reg_scdn_debug12 : 32;
        };
        uint32 scdn_debug12;
    };
    uint32 scdn_debug12_addr;
    union
    {
        struct
        {
            uint32 reg_scdn_debug13 : 32;
        };
        uint32 scdn_debug13;
    };
    uint32 scdn_debug13_addr;
};

typedef struct _reg_reg_preloadwp_ reg_reg_preloadwp;

#endif
