#ifndef _REG_VEN1_H_
#define _REG_VEN1_H_

typedef struct _reg_reg_ven1_ reg_reg_ven1;

#include "mhve_def.h"

struct _reg_reg_ven1_
{
    union
    {
        struct
        {
            uint32 reg_ven_chn_id : 2;
            uint32 chn0_ven_scl_same_frm : 1;
            uint32 chn_info_rsvd_3 : 29;
        };
        uint32 chn_info;
    };
    uint32 chn_info_addr;
    union
    {
        struct
        {
            uint32 reg_ven_tile_cnt_min1 : 4;
            uint32 ctrl_0_rsvd_2 : 26;
            uint32 reg_ven_uv_swap : 1;
            uint32 reg_ven_iframe_use_ref : 1;
        };
        uint32 ctrl_0;
    };
    uint32 ctrl_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_src_width : 16;
            uint32 reg_ven_src_height : 16;
        };
        uint32 ctrl_1;
    };
    uint32 ctrl_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_roi_qp_init_len_min : 16;
            uint32 reg_ven_lambda_init_en : 1;
            uint32 reg_ven_scaling_list_init_en : 1;
            uint32 reg_ven_scaling_list_init_len_min1 : 8;
            uint32 reg_ven_roi_qp_init_en : 1;
            uint32 init_0_rsvd_6 : 5;
        };
        uint32 init_0;
    };
    uint32 init_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_lambda_init_adr : 32;
        };
        uint32 init_1;
    };
    uint32 init_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_scaling_list_init_adr : 32;
        };
        uint32 init_2;
    };
    uint32 init_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_roi_qp_init_adr : 32;
        };
        uint32 init_3;
    };
    uint32 init_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_max_ref_offset_yadr : 24;
            uint32 load_1_rsvd_2 : 8;
        };
        uint32 load_1;
    };
    uint32 load_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_max_ref_offset_cadr : 24;
            uint32 load_2_rsvd_2 : 8;
        };
        uint32 load_2;
    };
    uint32 load_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ref_y_header_ring_start : 32;
        };
        uint32 refy_header_0;
    };
    uint32 refy_header_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ref_y_header_start_addr : 32;
        };
        uint32 refy_header_1;
    };
    uint32 refy_header_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ref_y_header_ring_end : 32;
        };
        uint32 refy_header_3;
    };
    uint32 refy_header_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ref_c_header_ring_start : 32;
        };
        uint32 refc_header_0;
    };
    uint32 refc_header_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ref_c_header_start_addr : 32;
        };
        uint32 refc_header_1;
    };
    uint32 refc_header_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ref_c_header_ring_end : 32;
        };
        uint32 refc_header_3;
    };
    uint32 refc_header_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ref_y_ring_start : 32;
        };
        uint32 refy_buf_0;
    };
    uint32 refy_buf_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ref_y_start_addr : 32;
        };
        uint32 refy_buf_1;
    };
    uint32 refy_buf_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ref_y_ring_end : 32;
        };
        uint32 refy_buf_3;
    };
    uint32 refy_buf_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ref_c_ring_start : 32;
        };
        uint32 refc_buf_0;
    };
    uint32 refc_buf_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ref_c_start_addr : 32;
        };
        uint32 refc_buf_1;
    };
    uint32 refc_buf_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ref_c_ring_end : 32;
        };
        uint32 refc_buf_3;
    };
    uint32 refc_buf_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_tmv_r_start_addr : 32;
        };
        uint32 tmv_buf_1;
    };
    uint32 tmv_buf_1_addr;
    union
    {
        struct
        {
            uint32 reg_hevc_tmv_scale_factor : 16;
            uint32 reg_ven_tmv_r_ref_frame_offset : 5;
            uint32 reg_ven_tmv_r_cur_frame_offset : 5;
            uint32 reg_ven_rec_fbc_en : 1;
            uint32 reg_ven_tmv_hevc_load_mode : 1;
            uint32 reg_ven_tmv_buf_r_en : 1;
            uint32 reg_ven_tmvp_en : 1;
            uint32 reg_ven_ref_buf_mode : 1;
            uint32 reg_ven_ref_buf_r_en : 1;
        };
        uint32 tmv_buf_2;
    };
    uint32 tmv_buf_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_sse_load_start_addr : 32;
        };
        uint32 sse_buf_0;
    };
    uint32 sse_buf_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_gop_load_start_addr : 32;
        };
        uint32 gop_buf_0;
    };
    uint32 gop_buf_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_sse_load_len_min1 : 16;
            uint32 reg_ven_sse_load_en : 1;
            uint32 reg_ven_gop_load_en : 1;
            uint32 reg_ven_ds_cur_load_en : 1;
            uint32 reg_ven_ds_cur_load_buf_mode : 1;
            uint32 reg_ven_gop_load_len_min1 : 12;
        };
        uint32 gop_buf_1;
    };
    uint32 gop_buf_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_scdn_y_ring_start : 32;
        };
        uint32 scdn_buf_0;
    };
    uint32 scdn_buf_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_scdn_y_ring_end : 32;
        };
        uint32 scdn_buf_1;
    };
    uint32 scdn_buf_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_scdn_y_start_addr : 32;
        };
        uint32 scdn_buf_2;
    };
    uint32 scdn_buf_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_scdn_c_stride : 14;
            uint32 reg_ven_scdn_buf_mode : 1;
            uint32 scdn_buf_3_rsvd_3 : 1;
            uint32 reg_ven_scdn_y_stride : 14;
            uint32 scdn_buf_3_rsvd_5 : 2;
        };
        uint32 scdn_buf_3;
    };
    uint32 scdn_buf_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_scdn_c_ring_start : 32;
        };
        uint32 scdn_buf_4;
    };
    uint32 scdn_buf_4_addr;
    union
    {
        struct
        {
            uint32 reg_ven_scdn_c_ring_end : 32;
        };
        uint32 scdn_buf_5;
    };
    uint32 scdn_buf_5_addr;
    union
    {
        struct
        {
            uint32 reg_ven_scdn_c_start_addr : 32;
        };
        uint32 scdn_buf_6;
    };
    uint32 scdn_buf_6_addr;
    union
    {
        struct
        {
            uint32 reg_ven_fw_load_start_addr : 32;
        };
        uint32 fw_buf_0;
    };
    uint32 fw_buf_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_fw_load_len_min1 : 16;
            uint32 reg_ven_fw_load_byte_min1 : 4;
            uint32 reg_ven_fw_load_en : 1;
            uint32 reg_ven_roilambda_load_en : 1;
            uint32 fw_buf_1_rsvd_5 : 1;
            uint32 reg_ven_header_init_en : 1;
            uint32 fw_buf_1_rsvd_7 : 8;
        };
        uint32 fw_buf_1;
    };
    uint32 fw_buf_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_roilambda_load_start_addr : 32;
        };
        uint32 fw_buf_3;
    };
    uint32 fw_buf_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_roilambda_load_len_min1 : 16;
            uint32 fw_buf_4_rsvd_2 : 16;
        };
        uint32 fw_buf_4;
    };
    uint32 fw_buf_4_addr;
    union
    {
        struct
        {
            uint32 reg_ven_header_init_adr : 32;
        };
        uint32 header_init_0;
    };
    uint32 header_init_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_header_init_len_min1 : 16;
            uint32 header_init_1_rsvd_2 : 16;
        };
        uint32 header_init_1;
    };
    uint32 header_init_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ds_cur_load_ring_start : 32;
        };
        uint32 dscur_buf_1;
    };
    uint32 dscur_buf_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ds_cur_load_ring_end : 32;
        };
        uint32 dscur_buf_2;
    };
    uint32 dscur_buf_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ds_cur_load_start_addr : 32;
        };
        uint32 dscur_buf_5;
    };
    uint32 dscur_buf_5_addr;
    union
    {
        struct
        {
            uint32 reg_ven_dsr_y_base : 4;
            uint32 reg_ven_dsr_y_delta : 4;
            uint32 reg_ven_dsr_scale_en : 1;
            uint32 reg_ven_dsr_shift_en : 1;
            uint32 reg_ven_dsr_mode : 1;
            uint32 reg_ven_dsr_scale_margin : 5;
            uint32 reg_ven_sad_v_sc_mode : 2;
            uint32 reg_ven_sad_h_sc_mode : 2;
            uint32 dsr_rsvd_9 : 12;
        };
        uint32 dsr;
    };
    uint32 dsr_addr;
    union
    {
        struct
        {
            uint32 reg_ven_deflicker_grad_thr : 12;
            uint32 reg_ven_gop_alpha_thr : 10;
            uint32 pmbr_rsvd_3 : 10;
        };
        uint32 pmbr;
    };
    uint32 pmbr_addr;
    union
    {
        struct
        {
            uint32 reg_ven_base_64g_prp : 16;
            uint32 reg_ven_enc_frm_row_num : 13;
            uint32 reg_ven_row_diff_record_en : 1;
            uint32 reg_ven_row_diff_record_clr : 1;
            uint32 to_ven_top_wp_0_rsvd_5 : 1;
        };
        uint32 to_ven_top_wp_0;
    };
    uint32 to_ven_top_wp_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_prp_pic_width : 14;
            uint32 reg_ven_prp_pic_height : 14;
            uint32 reg_ven_preload_en : 1;
            uint32 reg_ven_inplace_prp_enable : 1;
            uint32 reg_ven_sub_frm_sync_on_reg : 1;
            uint32 to_ven_top_wp_1_rsvd_6 : 1;
        };
        uint32 to_ven_top_wp_1;
    };
    uint32 to_ven_top_wp_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_prp_pic_ystride : 16;
            uint32 reg_ven_prp_pic_cstride : 16;
        };
        uint32 to_ven_top_wp_2;
    };
    uint32 to_ven_top_wp_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_prp_pic_ybase : 32;
        };
        uint32 to_ven_top_wp_3;
    };
    uint32 to_ven_top_wp_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_prp_pic_cbase : 32;
        };
        uint32 to_ven_top_wp_4;
    };
    uint32 to_ven_top_wp_4_addr;
    union
    {
        struct
        {
            uint32 reg_ven_inplace_prp_yenda : 32;
        };
        uint32 to_ven_top_wp_5;
    };
    uint32 to_ven_top_wp_5_addr;
    union
    {
        struct
        {
            uint32 reg_ven_inplace_prp_cenda : 32;
        };
        uint32 to_ven_top_wp_6;
    };
    uint32 to_ven_top_wp_6_addr;
    union
    {
        struct
        {
            uint32 reg_ven_inplace_prp_ybufsize : 32;
        };
        uint32 to_ven_top_wp_7;
    };
    uint32 to_ven_top_wp_7_addr;
    union
    {
        struct
        {
            uint32 reg_ven_inplace_prp_cbufsize : 32;
        };
        uint32 to_ven_top_wp_8;
    };
    uint32 to_ven_top_wp_8_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rc_buf_size : 32;
        };
        uint32 fm_0;
    };
    uint32 fm_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rc_buf_level : 32;
        };
        uint32 fm_5;
    };
    uint32 fm_5_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rc_cu_dec_delta_qp : 8;
            uint32 reg_ven_rc_cu_inc_delta_qp : 8;
            uint32 reg_ven_rc_ifbc_level : 3;
            uint32 fm_1_rsvd_4 : 1;
            uint32 reg_ven_rc_hvs_level : 4;
            uint32 reg_ven_rc_hvs_en : 1;
            uint32 reg_ven_rc_ifbc_en : 1;
            uint32 fm_1_rsvd_8 : 2;
            uint32 reg_ven_rc_hvs_mode : 4;
        };
        uint32 fm_1;
    };
    uint32 fm_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rc_pic_target_bits : 32;
        };
        uint32 fm_2;
    };
    uint32 fm_2_addr;
    union
    {
        struct
        {
            uint32 fm_4_rsvd_1 : 8;
            uint32 reg_ven_roi_base_qp : 8;
            uint32 reg_ven_roi_qp_mode : 2;
            uint32 reg_ven_roi_qp_map_en : 1;
            uint32 reg_ven_roi_lambda_map_en : 1;
            uint32 reg_ven_roi_map_en : 1;
            uint32 fm_4_rsvd_7 : 11;
        };
        uint32 fm_4;
    };
    uint32 fm_4_addr;
    union
    {
        struct
        {
            uint32 reg_ven_last_gop_flag_en : 1;
            uint32 reg_ven_cur_gop_flag_en : 1;
            uint32 reg_ven_riscv_gop_en : 1;
            uint32 reg_ven_riscv_motion_sad_en : 1;
            uint32 reg_ven_riscv_motion_sad_thr : 8;
            uint32 reg_ven_cur_face_flag_en : 1;
            uint32 reg_ven_cur_face_mode : 1;
            uint32 reg_ven_mosaic_flag_en : 1;
            uint32 gop_0_rsvd_9 : 17;
        };
        uint32 gop_0;
    };
    uint32 gop_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rec_fbc_head_err : 1;
            uint32 reg_ven_load_timeout : 1;
            uint32 reg_ven_load_header_err_type : 2;
            uint32 reg_ven_load_header_err_id : 3;
            uint32 dbg_0_rsvd_5 : 25;
        };
        uint32 dbg_0;
    };
    uint32 dbg_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_load_header_err_dat : 32;
        };
        uint32 dbg_1;
    };
    uint32 dbg_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ro_reserved_0 : 32;
        };
        uint32 ro_reserved_0;
    };
    uint32 ro_reserved_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_sad_dump_len_min1 : 10;
            uint32 reg_ven_sad_dump_en : 1;
            uint32 reg_ven_ds_cur_dump_en : 1;
            uint32 reg_ven_ds_cur_dump_buf_mode : 1;
            uint32 dscur_buf_0_rsvd_5 : 19;
        };
        uint32 dscur_buf_0;
    };
    uint32 dscur_buf_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ds_cur_dump_ring_start : 32;
        };
        uint32 dscur_buf_3;
    };
    uint32 dscur_buf_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ds_cur_dump_ring_end : 32;
        };
        uint32 dscur_buf_4;
    };
    uint32 dscur_buf_4_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ds_cur_dump_start_addr : 32;
        };
        uint32 dscur_buf_7;
    };
    uint32 dscur_buf_7_addr;
    union
    {
        struct
        {
            uint32 reg_ven_sad_dump_start_addr : 32;
        };
        uint32 sad_buf;
    };
    uint32 sad_buf_addr;
    union
    {
        struct
        {
            uint32 sad_0_rsvd_1 : 8;
            uint32 reg_ven_me_lambda : 16;
            uint32 reg_ven_me_lambda_shift : 3;
            uint32 reg_ven_me_use_mvcost : 1;
            uint32 sad_0_rsvd_5 : 4;
        };
        uint32 sad_0;
    };
    uint32 sad_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_sad_sw_threhold3 : 8;
            uint32 reg_ven_sad_sw_threhold2 : 8;
            uint32 reg_ven_sad_sw_threhold1 : 8;
            uint32 reg_ven_sad_sw_threhold0 : 8;
        };
        uint32 sad_1;
    };
    uint32 sad_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_sad_hw_threhold3 : 8;
            uint32 reg_ven_sad_hw_threhold2 : 8;
            uint32 reg_ven_sad_hw_threhold1 : 8;
            uint32 reg_ven_sad_hw_threhold0 : 8;
        };
        uint32 sad_2;
    };
    uint32 sad_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_deflicker_msse_min_thr : 10;
            uint32 reg_ven_deflicker_msse_max_thr : 13;
            uint32 deflicker_0_rsvd_3 : 5;
            uint32 reg_ven_deflicker_rec_blend_alpha : 4;
        };
        uint32 deflicker_0;
    };
    uint32 deflicker_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_deflicker_uv_delta_thr : 13;
            uint32 deflicker_1_rsvd_2 : 19;
        };
        uint32 deflicker_1;
    };
    uint32 deflicker_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bpp_table_1 : 16;
            uint32 reg_ven_bpp_table_0 : 16;
        };
        uint32 bpp_0;
    };
    uint32 bpp_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bpp_table_3 : 16;
            uint32 reg_ven_bpp_table_2 : 16;
        };
        uint32 bpp_1;
    };
    uint32 bpp_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bpp_table_5 : 16;
            uint32 reg_ven_bpp_table_4 : 16;
        };
        uint32 bpp_2;
    };
    uint32 bpp_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bpp_table_7 : 16;
            uint32 reg_ven_bpp_table_6 : 16;
        };
        uint32 bpp_3;
    };
    uint32 bpp_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bpp_table_9 : 16;
            uint32 reg_ven_bpp_table_8 : 16;
        };
        uint32 bpp_4;
    };
    uint32 bpp_4_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bpp_table_11 : 16;
            uint32 reg_ven_bpp_table_10 : 16;
        };
        uint32 bpp_5;
    };
    uint32 bpp_5_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bpp_table_13 : 16;
            uint32 reg_ven_bpp_table_12 : 16;
        };
        uint32 bpp_6;
    };
    uint32 bpp_6_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bpp_table_15 : 16;
            uint32 reg_ven_bpp_table_14 : 16;
        };
        uint32 bpp_7;
    };
    uint32 bpp_7_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bpp_table_17 : 16;
            uint32 reg_ven_bpp_table_16 : 16;
        };
        uint32 bpp_8;
    };
    uint32 bpp_8_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bpp_table_19 : 16;
            uint32 reg_ven_bpp_table_18 : 16;
        };
        uint32 bpp_9;
    };
    uint32 bpp_9_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bpp_table_21 : 16;
            uint32 reg_ven_bpp_table_20 : 16;
        };
        uint32 bpp_10;
    };
    uint32 bpp_10_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bpp_table_23 : 16;
            uint32 reg_ven_bpp_table_22 : 16;
        };
        uint32 bpp_11;
    };
    uint32 bpp_11_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bpp_table_25 : 16;
            uint32 reg_ven_bpp_table_24 : 16;
        };
        uint32 bpp_12;
    };
    uint32 bpp_12_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bpp_table_27 : 16;
            uint32 reg_ven_bpp_table_26 : 16;
        };
        uint32 bpp_13;
    };
    uint32 bpp_13_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bpp_table_29 : 16;
            uint32 reg_ven_bpp_table_28 : 16;
        };
        uint32 bpp_14;
    };
    uint32 bpp_14_addr;
    union
    {
        struct
        {
            uint32 reg_ven_qp : 8;
            uint32 reg_ven_bpp_lut_min_qp : 8;
            uint32 reg_ven_bpp_table_30 : 16;
        };
        uint32 bpp_15;
    };
    uint32 bpp_15_addr;
    union
    {
        struct
        {
            uint32 reg_ven_penalty_intra8 : 10;
            uint32 reg_ven_penalty_intra4 : 10;
            uint32 reg_ven_force_type : 2;
            uint32 penalty_1_rsvd_4 : 10;
        };
        uint32 penalty_1;
    };
    uint32 penalty_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_penalty_intra32 : 10;
            uint32 reg_ven_penalty_intra16 : 10;
            uint32 reg_hevc_sao_skip_sad_thr : 8;
            uint32 reg_hevc_skip_blk_sao_en : 1;
            uint32 reg_hevc_force_sao_skip_en : 1;
            uint32 reg_ven_roi_force_type_map_en : 1;
            uint32 penalty_2_rsvd_7 : 1;
        };
        uint32 penalty_2;
    };
    uint32 penalty_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_penalty_inter16 : 10;
            uint32 reg_ven_penalty_inter8 : 10;
            uint32 reg_hevc_skip_sao_grad_thr : 12;
        };
        uint32 penalty_3;
    };
    uint32 penalty_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_penalty_skip16 : 10;
            uint32 reg_ven_penalty_skip8 : 10;
            uint32 reg_ven_penalty_inter32 : 10;
            uint32 penalty_4_rsvd_4 : 2;
        };
        uint32 penalty_4;
    };
    uint32 penalty_4_addr;
    union
    {
        struct
        {
            uint32 reg_ven_penalty_split32 : 10;
            uint32 reg_ven_penalty_split16 : 10;
            uint32 reg_ven_penalty_skip32 : 10;
            uint32 penalty_5_rsvd_4 : 2;
        };
        uint32 penalty_5;
    };
    uint32 penalty_5_addr;
    union
    {
        struct
        {
            uint32 reg_avc_chroma_lambda_shift : 8;
            uint32 reg_avc_intra_dc_fast_penalty : 5;
            uint32 reg_ven_fastrdo_lambda_shift : 3;
            uint32 reg_ven_fastrdo_lambda : 16;
        };
        uint32 fastrdo_lambda;
    };
    uint32 fastrdo_lambda_addr;
    union
    {
        struct
        {
            uint32 reg_hevc_intra_dc_fast_penalty_cu32 : 8;
            uint32 reg_hevc_intra_dc_fast_penalty_cu16 : 8;
            uint32 reg_hevc_intra_dc_fast_penalty_cu8 : 8;
            uint32 reg_hevc_intra_dm_en : 1;
            uint32 reg_hevc_strong_filter_en : 2;
            uint32 dc_penalty_rsvd_6 : 5;
        };
        uint32 dc_penalty;
    };
    uint32 dc_penalty_addr;
    union
    {
        struct
        {
            uint32 reg_ven_intra_pu32_penalty : 8;
            uint32 reg_hevc_cu16_delta_qp_en : 1;
            uint32 reg_ven_hvs_by_hw_en : 1;
            uint32 reg_ven_rc_pic_grad_ex : 12;
            uint32 reg_ven_bpp_shift : 5;
            uint32 penalty_0_rsvd_6 : 5;
        };
        uint32 penalty_0;
    };
    uint32 penalty_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_defloat_grad_thr : 10;
            uint32 reg_ven_defloat_strength : 3;
            uint32 reg_hevc_prior_dc_planar_by_grad_en : 1;
            uint32 reg_hevc_dc_planar_grad_thr_min : 8;
            uint32 reg_hevc_dc_planar_grad_thr_max : 10;
        };
        uint32 hevc_0;
    };
    uint32 hevc_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_semi_grad_thr : 10;
            uint32 reg_ven_scaling_list_mode : 2;
            uint32 reg_ven_dynamic_semiscal_enable : 1;
            uint32 reg_ven_fullrdo_lambda_shift : 3;
            uint32 reg_ven_fullrdo_lambda : 16;
        };
        uint32 lambda;
    };
    uint32 lambda_addr;
    union
    {
        struct
        {
            uint32 qp_adj_rsvd_1 : 16;
            uint32 reg_ven_qpadj_dec_qpoffset1 : 3;
            uint32 reg_ven_qpadj_dec_qpoffset0 : 3;
            uint32 reg_ven_qpadj_inc_qpoffset1 : 3;
            uint32 reg_ven_qpadj_inc_qpoffset0 : 3;
            uint32 reg_hevc_cu16_qpadj_use_dc : 1;
            uint32 reg_hevc_cu32_qpadj_use_dc : 1;
            uint32 reg_hevc_qpadj_hw_en : 1;
            uint32 reg_hevc_dct_coe_en : 1;
        };
        uint32 qp_adj;
    };
    uint32 qp_adj_addr;
    union
    {
        struct
        {
            uint32 fm_3_rsvd_1 : 16;
            uint32 reg_ven_rc_pic_max_qp : 8;
            uint32 reg_ven_rc_pic_min_qp : 8;
        };
        uint32 fm_3;
    };
    uint32 fm_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_defloat_intra8_penalty : 8;
            uint32 reg_ven_defloat_intra16_penalty : 8;
            uint32 reg_ven_defloat_intra32_penalty : 8;
            uint32 reg_ven_defloat_mvd_thr : 8;
        };
        uint32 defloat_0;
    };
    uint32 defloat_0_addr;
    union
    {
        struct
        {
            uint32 chroma_weight_rsvd_1 : 8;
            uint32 reg_avc_transform_8x8_mode_flag : 1;
            uint32 reg_avc_odd_1st_mb_force_nonskip : 1;
            uint32 reg_avc_odd_1st_mb_force_skip_win : 1;
            uint32 reg_ven_chroma_qp_offset : 5;
            uint32 reg_ven_chroma_weight : 16;
        };
        uint32 chroma_weight;
    };
    uint32 chroma_weight_addr;
    union
    {
        struct
        {
            uint32 reg_avc_q_offsetlist_inter : 10;
            uint32 reg_avc_q_offsetlist_intra : 10;
            uint32 reg_avc_intra_dc_full_penalty : 5;
            uint32 avc_0_rsvd_4 : 7;
        };
        uint32 avc_0;
    };
    uint32 avc_0_addr;
    union
    {
        struct
        {
            uint32 reg_hevc_sdh_en : 1;
            uint32 reg_hevc_zero_residual_candidate_en : 1;
            uint32 reg_hevc_split_use_around_info_en : 1;
            uint32 reg_hevc_virtual_cu64_en : 1;
            uint32 reg_hevc_transform_skip_en : 1;
            uint32 hevc_1_rsvd_6 : 3;
            uint32 reg_hevc_intra_dc_full_penalty_cu32 : 8;
            uint32 reg_hevc_intra_dc_full_penalty_cu16 : 8;
            uint32 reg_hevc_intra_dc_full_penalty_cu8 : 8;
        };
        uint32 hevc_1;
    };
    uint32 hevc_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rec_c_buf_size : 22;
            uint32 rec_buf_0_rsvd_2 : 1;
            uint32 reg_ven_rec_crc_en : 1;
            uint32 reg_ven_rec_buf_w_en : 1;
            uint32 rec_buf_0_rsvd_5 : 7;
        };
        uint32 rec_buf_0;
    };
    uint32 rec_buf_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rec_y_buf_size : 23;
            uint32 rec_buf_1_rsvd_2 : 9;
        };
        uint32 rec_buf_1;
    };
    uint32 rec_buf_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rec_y_buf_level_size : 23;
            uint32 recy_buf_4_rsvd_2 : 9;
        };
        uint32 recy_buf_4;
    };
    uint32 recy_buf_4_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rec_c_buf_level_size : 22;
            uint32 recc_buf_4_rsvd_2 : 10;
        };
        uint32 recc_buf_4;
    };
    uint32 recc_buf_4_addr;
    union
    {
        struct
        {
            uint32 reg_avc_dbf_idc : 2;
            uint32 reg_avc_dbf_alpha_div2 : 4;
            uint32 reg_avc_dbf_beta_div2 : 4;
            uint32 avc_1_rsvd_4 : 22;
        };
        uint32 avc_1;
    };
    uint32 avc_1_addr;
    union
    {
        struct
        {
            uint32 reg_hevc_sao_lambda_recip_shift : 5;
            uint32 reg_hevc_sao_lambda_shift : 3;
            uint32 reg_hevc_sao_offset_max : 3;
            uint32 reg_hevc_sao_en : 1;
            uint32 reg_hevc_lf_across_slice_en : 1;
            uint32 reg_hevc_lf_across_tile_en : 1;
            uint32 reg_hevc_dbf_tc_div2 : 4;
            uint32 reg_hevc_dbf_beta_div2 : 4;
            uint32 reg_hevc_dbf_en : 1;
            uint32 hevc_2_rsvd_10 : 9;
        };
        uint32 hevc_2;
    };
    uint32 hevc_2_addr;
    union
    {
        struct
        {
            uint32 reg_hevc_sao_lambda_uv : 16;
            uint32 reg_hevc_sao_lambda_y : 16;
        };
        uint32 hevc_3;
    };
    uint32 hevc_3_addr;
    union
    {
        struct
        {
            uint32 reg_hevc_sao_lambda_recip_uv : 16;
            uint32 reg_hevc_sao_lambda_recip_y : 16;
        };
        uint32 hevc_4;
    };
    uint32 hevc_4_addr;
    union
    {
        struct
        {
            uint32 reg_ven_dump_en : 16;
            uint32 reg_ven_dump_burst_len : 5;
            uint32 dump_en_rsvd_3 : 11;
        };
        uint32 dump_en;
    };
    uint32 dump_en_addr;
    union
    {
        struct
        {
            uint32 reg_ven_imv_dump_start_addr : 32;
        };
        uint32 imv_dump;
    };
    uint32 imv_dump_addr;
    union
    {
        struct
        {
            uint32 reg_ven_mad_dump_start_addr : 32;
        };
        uint32 mad_dump;
    };
    uint32 mad_dump_addr;
    union
    {
        struct
        {
            uint32 reg_ven_psnr_dump_start_addr : 32;
        };
        uint32 psnr_dump;
    };
    uint32 psnr_dump_addr;
    union
    {
        struct
        {
            uint32 reg_ven_mode_dump_start_addr : 32;
        };
        uint32 mode_dump;
    };
    uint32 mode_dump_addr;
    union
    {
        struct
        {
            uint32 reg_ven_mv_dump_start_addr : 32;
        };
        uint32 mv_dump;
    };
    uint32 mv_dump_addr;
    union
    {
        struct
        {
            uint32 reg_ven_grad_dump_start_addr : 32;
        };
        uint32 grad_dump;
    };
    uint32 grad_dump_addr;
    union
    {
        struct
        {
            uint32 reg_ven_qp_dump_start_addr : 32;
        };
        uint32 qp_dump;
    };
    uint32 qp_dump_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bits_dump_start_addr : 32;
        };
        uint32 bits_dump;
    };
    uint32 bits_dump_addr;
    union
    {
        struct
        {
            uint32 reg_ven_cdef_idx_dump_start_addr : 32;
        };
        uint32 cdef_idx_dump;
    };
    uint32 cdef_idx_dump_addr;
    union
    {
        struct
        {
            uint32 reg_ven_frame_dump_start_addr : 32;
        };
        uint32 frame_dump;
    };
    uint32 frame_dump_addr;
    union
    {
        struct
        {
            uint32 reg_ven_gop_dump_start_addr : 32;
        };
        uint32 gop_buf_2;
    };
    uint32 gop_buf_2_addr;
    union
    {
        struct
        {
            uint32 gop_buf_3_rsvd_1 : 19;
            uint32 reg_ven_gop_dump_en : 1;
            uint32 reg_ven_gop_dump_len_min1 : 12;
        };
        uint32 gop_buf_3;
    };
    uint32 gop_buf_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ec_cdf_init_en : 1;
            uint32 cdf_en_rsvd_2 : 3;
            uint32 reg_ven_ec_cdf_dump_en : 1;
            uint32 cdf_en_rsvd_4 : 3;
            uint32 reg_ven_rate_cdf_init_en : 1;
            uint32 cdf_en_rsvd_6 : 3;
            uint32 reg_ven_rate_cdf_dump_en : 1;
            uint32 cdf_en_rsvd_8 : 19;
        };
        uint32 cdf_en;
    };
    uint32 cdf_en_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rate_cdf_init_start_addr : 32;
        };
        uint32 rate_init_addr;
    };
    uint32 rate_init_addr_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rate_cdf_dump_start_addr : 32;
        };
        uint32 rate_dump_addr;
    };
    uint32 rate_dump_addr_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ec_cdf_init_start_addr : 32;
        };
        uint32 ec_init_addr;
    };
    uint32 ec_init_addr_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ec_cdf_dump_start_addr : 32;
        };
        uint32 ec_dump_addr;
    };
    uint32 ec_dump_addr_addr;
};

typedef struct _reg_reg_ven1_ reg_reg_ven1;

#endif
