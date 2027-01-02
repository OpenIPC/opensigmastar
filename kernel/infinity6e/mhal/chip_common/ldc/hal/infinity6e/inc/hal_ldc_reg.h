#ifndef _CHIP_COMMON_LDC_HAL_INFINITY6E_INC_HAL_LDC_REG_H_
#define _CHIP_COMMON_LDC_HAL_INFINITY6E_INC_HAL_LDC_REG_H_

#include "../../common/pub/hal_ldc_def_all.h"

typedef struct
{
    union
    {
        struct
        {
            uint16 bk0_reg00_ldc_en : 1;
            uint16 bk0_reg00_rsvd0 : 1;
            uint16 bk0_reg00_en_clk_ldc : 1;
            uint16 bk0_reg00_rsvd1 : 1;
            uint16 bk0_reg00_clk_ldc_working_mgn : 4;
            uint16 bk0_reg00_clk_ldc_idle_mgn : 4;
            uint16 bk0_reg00_probe_sel : 3;
            uint16 bk0_reg00_rsvd2 : 1;
        } tBk0Reg00;
        uint16 nBk0Reg00;
    };
    union
    {
        struct
        {
            uint16 bk0_reg01_rsvd0 : 2;
            uint16 bk0_reg01_grab_en : 1;
            uint16 bk0_reg01_rsvd1 : 1;
            uint16 bk0_reg01_fb_mode : 3;
            uint16 bk0_reg01_rsvd2 : 9;
        } tBk0Reg01;
        uint16 nBk0Reg01;
    };
    union
    {
        struct
        {
            uint16 bk0_reg02_init_x_ofst : 13;
        } tBk0Reg02;
        uint16 nBk0Reg02;
    };
    union
    {
        struct
        {
            uint16 bk0_reg03_init_y_ofst : 13;
        } tBk0Reg03;
        uint16 nBk0Reg03;
    };
    union
    {
        struct
        {
            uint16 bk0_reg04_proc_x_start : 13;
        } tBk0Reg04;
        uint16 nBk0Reg04;
    };
    union
    {
        struct
        {
            uint16 bk0_reg05_proc_y_start : 13;
        } tBk0Reg05;
        uint16 nBk0Reg05;
    };
    union
    {
        struct
        {
            uint16 bk0_reg06_in_x_start : 13;
        } tBk0Reg06;
        uint16 nBk0Reg06;
    };
    union
    {
        struct
        {
            uint16 bk0_reg07_in_y_start : 13;
        } tBk0Reg07;
        uint16 nBk0Reg07;
    };
    union
    {
        struct
        {
            uint16 bk0_reg08_in_grab_w : 13;
        } tBk0Reg08;
        uint16 nBk0Reg08;
    };
    union
    {
        struct
        {
            uint16 bk0_reg09_in_grab_h : 13;
        } tBk0Reg09;
        uint16 nBk0Reg09;
    };
    union
    {
        struct
        {
            uint16 bk0_reg0a_out_crop_en : 1;
            uint16 bk0_reg0a_scl_busy_chk : 1;
            uint16 bk0_reg0a_rsvd0 : 2;
            uint16 bk0_reg0a_out_line_blanking : 8;
        } tBk0Reg0a;
        uint16 nBk0Reg0a;
    };
    union
    {
        struct
        {
            uint16 bk0_reg0b_in_frm_w : 13;
        } tBk0Reg0b;
        uint16 nBk0Reg0b;
    };
    union
    {
        struct
        {
            uint16 bk0_reg0b_in_frm_h : 13;
        } tBk0Reg0c;
        uint16 nBk0Reg0c;
    };
    union
    {
        struct
        {
            uint16 bk0_reg0d_out_crop_x_start : 13;
        } tBk0Reg0d;
        uint16 nBk0Reg0d;
    };
    union
    {
        struct
        {
            uint16 bk0_reg0e_out_crop_y_start : 13;
        } tBk0Reg0e;
        uint16 nBk0Reg0e;
    };
    union
    {
        struct
        {
            uint16 bk0_reg0f_out_crop_w : 13;
        } tBk0Reg0f;
        uint16 nBk0Reg0f;
    };
    union
    {
        struct
        {
            uint16 bk0_reg10_out_crop_h : 13;
        } tBk0Reg10;
        uint16 nBk0Reg10;
    };
    union
    {
        struct
        {
            uint16 bk0_reg11_bound_ext : 1;
            uint16 bk0_reg11_uv_ovf_val : 1;
            uint16 bk0_reg11_eol_rst_load_fsm : 1;
            uint16 bk0_reg11_extra_buf_en : 1;
            uint16 bk0_reg11_fb_margin : 4;
        } tBk0Reg11;
        uint16 nBk0Reg11;
    };
    union
    {
        struct
        {
            uint16 bk0_reg12_share_fb_deep : 13;
        } tBk0Reg12;
        uint16 nBk0Reg12;
    };
    union
    {
        struct
        {
            uint16 bk0_reg13_bicubic_int_en : 1;
            uint16 bk0_reg13_utility_tbl_en : 1;
            uint16 bk0_reg13_rsvd0 : 2;
            uint16 bk0_reg13_x_scale_ratio : 3;
            uint16 bk0_reg13_y_scale_ratio : 3;
            uint16 bk0_reg13_x_delta_base : 3;
            uint16 bk0_reg13_y_delta_base : 3;
        } tBk0Reg13;
        uint16 nBk0Reg13;
    };
    union
    {
        struct
        {
            uint16 bk0_reg14_y_src_offset : 8;
            uint16 bk0_reg14_y_tgt_offset : 8;
        } tBk0Reg14;
        uint16 nBk0Reg14;
    };
    union
    {
        struct
        {
            uint16 bk0_reg15_y_out_clip_high_thd : 8;
            uint16 bk0_reg15_y_out_clip_low_thd : 8;
        } tBk0Reg15;
        uint16 nBk0Reg15;
    };
    union
    {
        struct
        {
            uint16 bk0_reg16_u_src_offset : 8;
            uint16 bk0_reg16_u_tgt_offset : 8;
        } tBk0Reg16;
        uint16 nBk0Reg16;
    };
    union
    {
        struct
        {
            uint16 bk0_reg17_u_out_clip_high_thd : 8;
            uint16 bk0_reg17_u_out_clip_low_thd : 8;
        } tBk0Reg17;
        uint16 nBk0Reg17;
    };
    union
    {
        struct
        {
            uint16 bk0_reg18_v_src_offset : 8;
            uint16 bk0_reg18_v_tgt_offset : 8;
        } tBk0Reg18;
        uint16 nBk0Reg18;
    };
    union
    {
        struct
        {
            uint16 bk0_reg19_v_out_clip_high_thd : 8;
            uint16 bk0_reg19_v_out_clip_low_thd : 8;
        } tBk0Reg19;
        uint16 nBk0Reg19;
    };
    union
    {
        struct
        {
            uint16 bk0_reg1a_y_low_bound_ini : 13;
            uint16 bk0_reg1a_rsvd : 2;
            uint16 bk0_reg1a_y_low_bound_ini_en : 1;
        } tBk0Reg1a;
        uint16 nBk0Reg1a;
    };
    union
    {
        struct
        {
            uint16 bk0_reg1b_vsync_width : 4;
        } tBk0Reg1b;
        uint16 nBk0Reg1b;
    };
    union
    {
        struct
        {
            uint16 bk0_reg20_hp_cut_in_en0 : 1;
            uint16 bk0_reg20_hp_cut_in_en1 : 1;
            uint16 bk0_reg20_hp_mask : 2;
            uint16 bk0_reg20_req_mask : 2;
            uint16 bk0_reg20_rsvd0 : 2;
            uint16 bk0_reg20_last_ctrl : 3;
            uint16 bk0_reg20_rsvd1 : 1;
            uint16 bk0_reg20_mdma_argb_mode : 1;
            uint16 bk0_reg20_vsync_inv : 1;
            uint16 bk0_reg20_422_pack : 1;
            uint16 bk0_reg20_dma_en : 1;
        } tBk0Reg20;
        uint16 nBk0Reg20;
    };
    union
    {
        struct
        {
            uint16 bk0_reg21_444_y_location : 2;
            uint16 bk0_reg21_444_u_location : 2;
            uint16 bk0_reg21_444_v_location : 2;
        } tBk0Reg21;
        uint16 nBk0Reg21;
    };
    union
    {
        struct
        {
            uint16 bk0_reg22_420_planer_md : 1;
            uint16 bk0_reg22_422_sep : 1;
            uint16 bk0_reg22_422_planer : 1;
            uint16 bk0_reg22_uv_req_mask : 2;
            uint16 bk0_reg22_uv_inv : 1;
            uint16 bk0_reg22_rsvd0 : 2;
            uint16 bk0_reg22_c_filter : 3;
            uint16 bk0_reg22_422to420_md : 1;
            uint16 bk0_reg22_uv_last_ctrl : 3;
            uint16 bk0_reg22_10to8_md : 1;
        } tBk0Reg22;
        uint16 nBk0Reg22;
    };
    union
    {
        struct
        {
            uint16 bk0_reg23_req_len_c : 8;
            uint16 bk0_reg23_req_th_c : 8;
        } tBk0Reg23;
        uint16 nBk0Reg23;
    };
    union
    {
        struct
        {
            uint16 bk0_reg24_base_y_adr0_low : 16;
        } tBk0Reg24;
        uint16 nBk0Reg24;
    };
    union
    {
        struct
        {
            uint16 bk0_reg25_base_y_adr0_high : 12;
        } tBk0Reg25;
        uint16 nBk0Reg25;
    };
    union
    {
        struct
        {
            uint16 bk0_reg26_base_c_adr0_low : 16;
        } tBk0Reg26;
        uint16 nBk0Reg26;
    };
    union
    {
        struct
        {
            uint16 bk0_reg27_base_c_adr0_high : 12;
        } tBk0Reg27;
        uint16 nBk0Reg27;
    };
    union
    {
        struct
        {
            uint16 bk0_reg28_base_v_adr0_low : 16;
        } tBk0Reg28;
        uint16 nBk0Reg28;
    };
    union
    {
        struct
        {
            uint16 bk0_reg29_base_v_adr0_high : 12;
        } tBk0Reg29;
        uint16 nBk0Reg29;
    };
    union
    {
        struct
        {
            uint16 bk0_reg2a_base_y_adr1_low : 16;
        } tBk0Reg2a;
        uint16 nBk0Reg2a;
    };
    union
    {
        struct
        {
            uint16 bk0_reg2b_base_y_adr1_high : 12;
        } tBk0Reg2b;
        uint16 nBk0Reg2b;
    };
    union
    {
        struct
        {
            uint16 bk0_reg2c_base_c_adr1_low : 16;
        } tBk0Reg2c;
        uint16 nBk0Reg2c;
    };
    union
    {
        struct
        {
            uint16 bk0_reg2d_base_c_adr1_high : 12;
        } tBk0Reg2d;
        uint16 nBk0Reg2d;
    };
    union
    {
        struct
        {
            uint16 bk0_reg2e_base_v_adr1_low : 16;
        } tBk0Reg2e;
        uint16 nBk0Reg2e;
    };
    union
    {
        struct
        {
            uint16 bk0_reg2f_base_v_adr1_high : 12;
        } tBk0Reg2f;
        uint16 nBk0Reg2f;
    };
    union
    {
        struct
        {
            uint16 bk0_reg30_base_y_adr2_low : 16;
        } tBk0Reg30;
        uint16 nBk0Reg30;
    };
    union
    {
        struct
        {
            uint16 bk0_reg31_base_y_adr2_high : 12;
        } tBk0Reg31;
        uint16 nBk0Reg31;
    };
    union
    {
        struct
        {
            uint16 bk0_reg32_base_c_adr2_low : 16;
        } tBk0Reg32;
        uint16 nBk0Reg32;
    };
    union
    {
        struct
        {
            uint16 bk0_reg33_base_c_adr2_high : 12;
        } tBk0Reg33;
        uint16 nBk0Reg33;
    };
    union
    {
        struct
        {
            uint16 bk0_reg34_base_v_adr2_low : 16;
        } tBk0Reg34;
        uint16 nBk0Reg34;
    };
    union
    {
        struct
        {
            uint16 bk0_reg35_base_v_adr2_high : 12;
        } tBk0Reg35;
        uint16 nBk0Reg35;
    };
    union
    {
        struct
        {
            uint16 bk0_reg36_base_y_adr3_low : 16;
        } tBk0Reg36;
        uint16 nBk0Reg36;
    };
    union
    {
        struct
        {
            uint16 bk0_reg37_base_y_adr3_high : 12;
        } tBk0Reg37;
        uint16 nBk0Reg37;
    };
    union
    {
        struct
        {
            uint16 bk0_reg38_base_c_adr3_low : 16;
        } tBk0Reg38;
        uint16 nBk0Reg38;
    };
    union
    {
        struct
        {
            uint16 bk0_reg39_base_c_adr3_high : 12;
        } tBk0Reg39;
        uint16 nBk0Reg39;
    };
    union
    {
        struct
        {
            uint16 bk0_reg3a_base_v_adr3_low : 16;
        } tBk0Reg3a;
        uint16 nBk0Reg3a;
    };
    union
    {
        struct
        {
            uint16 bk0_reg3b_base_v_adr3_high : 12;
        } tBk0Reg3b;
        uint16 nBk0Reg3b;
    };
    union
    {
        struct
        {
            uint16 bk0_reg3c_force_priority : 1;
            uint16 bk0_reg3c_force_priority_by_wf : 1;
            uint16 bk0_reg3c_priority_by_wf : 1;
            uint16 bk0_reg3c_idx_md : 2;
            uint16 bk0_reg3c_rsvd0 : 1;
            uint16 bk0_reg3c_ldcw_miu_sel : 2;
            uint16 bk0_reg3c_pri_thd : 8;
        } tBk0Reg3c;
        uint16 nBk0Reg3c;
    };
    union
    {
        struct
        {
            uint16 bk0_reg3d_req_th : 8;
            uint16 bk0_reg3d_req_len : 8;
        } tBk0Reg3d;
        uint16 nBk0Reg3d;
    };
    union
    {
        struct
        {
            uint16 bk0_reg3e_wdma_hsize : 16;
        } tBk0Reg3e;
        uint16 nBk0Reg3e;
    };
    union
    {
        struct
        {
            uint16 bk0_reg3f_wdma_vsize : 16;
        } tBk0Reg3f;
        uint16 nBk0Reg3f;
    };
    union
    {
        struct
        {
            uint16 bk0_reg40_max_length_r0 : 8;
            uint16 bk0_reg40_max_length_r1 : 8;
        } tBk0Reg40;
        uint16 nBk0Reg40;
    };
    union
    {
        struct
        {
            uint16 bk0_reg41_max_length_all : 8;
        } tBk0Reg41;
        uint16 nBk0Reg41;
    };
    union
    {
        struct
        {
            uint16 bk0_reg42_hp_cut_min0 : 8;
            uint16 bk0_reg42_hp_cut_min1 : 8;
        } tBk0Reg42;
        uint16 nBk0Reg42;
    };
    union
    {
        struct
        {
            uint16 bk0_reg43_idx : 2;
            uint16 bk0_reg43_sm_st_y : 2;
            uint16 bk0_reg43_sm_st_c : 2;
            uint16 bk0_reg43_imi_en : 1;
            uint16 bk0_reg43_lf_en : 1;
        } tBk0Reg43;
        uint16 nBk0Reg43;
    };
    union
    {
        struct
        {
            uint16 bk0_reg44_v_cnt_y : 16;
        } tBk0Reg44;
        uint16 nBk0Reg44;
    };
    union
    {
        struct
        {
            uint16 bk0_reg45_v_cnt_c : 16;
        } tBk0Reg45;
        uint16 nBk0Reg45;
    };
    union
    {
        struct
        {
            uint16 bk0_reg46_imi_offset_y_low : 16;
        } tBk0Reg46;
        uint16 nBk0Reg46;
    };
    union
    {
        struct
        {
            uint16 bk0_reg47_imi_offset_y_high : 12;
        } tBk0Reg47;
        uint16 nBk0Reg47;
    };
    union
    {
        struct
        {
            uint16 bk0_reg48_imi_offset_c_low : 16;
        } tBk0Reg48;
        uint16 nBk0Reg48;
    };
    union
    {
        struct
        {
            uint16 bk0_reg49_imi_offset_c_high : 12;
        } tBk0Reg49;
        uint16 nBk0Reg49;
    };
    union
    {
        struct
        {
            uint16 bk0_reg4a_match_v1 : 16;
        } tBk0Reg4a;
        uint16 nBk0Reg4a;
    };
    union
    {
        struct
        {
            uint16 bk0_reg4b_match_v2 : 16;
        } tBk0Reg4b;
        uint16 nBk0Reg4b;
    };
    union
    {
        struct
        {
            uint16 bk0_reg4c_lineoffset_y : 16;
        } tBk0Reg4c;
        uint16 nBk0Reg4c;
    };
    union
    {
        struct
        {
            uint16 bk0_reg4d_lineoffset_c : 16;
        } tBk0Reg4d;
        uint16 nBk0Reg4d;
    };
    union
    {
        struct
        {
            uint16 bk0_reg4e_frm_offset_low : 16;
        } tBk0Reg4e;
        uint16 nBk0Reg4e;
    };
    union
    {
        struct
        {
            uint16 bk0_reg4f_frm_offset_high : 16;
        } tBk0Reg4f;
        uint16 nBk0Reg4f;
    };
    union
    {
        struct
        {
            uint16 bk0_reg50_ldcr_miu_sel : 2;
            uint16 bk0_reg50_h_mirror : 1;
            uint16 bk0_reg50_v_flip : 1;
            uint16 bk0_reg50_444_pack : 1;
            uint16 bk0_reg50_ldc_priority : 1;
        } tBk0Reg50;
        uint16 nBk0Reg50;
    };
    union
    {
        struct
        {
            uint16 bk0_reg51_yreq_th : 8;
            uint16 bk0_reg51_creq_th : 8;
        } tBk0Reg51;
        uint16 nBk0Reg51;
    };
    union
    {
        struct
        {
            uint16 bk0_reg52_bist_fail_low : 16;
        } tBk0Reg52;
        uint16 nBk0Reg52;
    };
    union
    {
        struct
        {
            uint16 bk0_reg53_bist_fail_high : 8;
        } tBk0Reg53;
        uint16 nBk0Reg53;
    };
    union
    {
        struct
        {
            uint16 bk0_reg54_debug_bus_low : 16;
        } tBk0Reg54;
        uint16 nBk0Reg54;
    };
    union
    {
        struct
        {
            uint16 bk0_reg55_debug_bus_high : 8;
        } tBk0Reg55;
        uint16 nBk0Reg55;
    };
    union
    {
        struct
        {
            uint16 bk0_reg60_mdma_cbs_bri : 8;
            uint16 bk0_reg60_mdma_cbs_clamp_mode : 1;
        } tBk0Reg60;
        uint16 nBk0Reg60;
    };
    union
    {
        struct
        {
            uint16 bk0_reg61_mdma_csc_y2r_en : 1;
            uint16 bk0_reg61_rsvd0 : 7;
            uint16 bk0_reg61_mdma_csc_y2r_y_ofset8 : 8;
        } tBk0Reg61;
        uint16 nBk0Reg61;
    };
    union
    {
        struct
        {
            uint16 bk0_reg62_mdma_csc_y2r_cb_ofset8 : 8;
            uint16 bk0_reg62_mdma_csc_y2r_cr_ofset8 : 8;
        } tBk0Reg62;
        uint16 nBk0Reg62;
    };
    union
    {
        struct
        {
            uint16 bk0_reg63_mdma_csc_y2r_a11 : 14;
        } tBk0Reg63;
        uint16 nBk0Reg63;
    };
    union
    {
        struct
        {
            uint16 bk0_reg64_mdma_csc_y2r_a12 : 14;
        } tBk0Reg64;
        uint16 nBk0Reg64;
    };
    union
    {
        struct
        {
            uint16 bk0_reg65_mdma_csc_y2r_a13 : 14;
        } tBk0Reg65;
        uint16 nBk0Reg65;
    };
    union
    {
        struct
        {
            uint16 bk0_reg66_mdma_csc_y2r_a21 : 14;
        } tBk0Reg66;
        uint16 nBk0Reg66;
    };
    union
    {
        struct
        {
            uint16 bk0_reg67_mdma_csc_y2r_a22 : 14;
        } tBk0Reg67;
        uint16 nBk0Reg67;
    };
    union
    {
        struct
        {
            uint16 bk0_reg68_mdma_csc_y2r_a23 : 14;
        } tBk0Reg68;
        uint16 nBk0Reg68;
    };
    union
    {
        struct
        {
            uint16 bk0_reg69_mdma_csc_y2r_a31 : 14;
        } tBk0Reg69;
        uint16 nBk0Reg69;
    };
    union
    {
        struct
        {
            uint16 bk0_reg6a_mdma_csc_y2r_a32 : 14;
        } tBk0Reg6a;
        uint16 nBk0Reg6a;
    };
    union
    {
        struct
        {
            uint16 bk0_reg6b_mdma_csc_y2r_a33 : 14;
        } tBk0Reg6b;
        uint16 nBk0Reg6b;
    };
    union
    {
        struct
        {
            uint16 bk0_reg6c_rsvd0 : 8;
            uint16 bk0_reg6c_444_a_value : 8;
        } tBk0Reg6c;
        uint16 nBk0Reg6c;
    };
    union
    {
        struct
        {
            uint16 bk0_reg71_osd_en : 1;
            uint16 bk0_reg71_osd_de_mode : 1;
            uint16 bk0_reg71_osd_foregnd : 1;
            uint16 bk0_reg71_osd_hs_sel : 1;
            uint16 bk0_reg71_osd_alpha_sel : 2;
            uint16 bk0_reg71_osd_vs_inv : 1;
            uint16 bk0_reg71_osd_db_en : 1;
            uint16 bk0_reg71_osd_alpha : 6;
        } tBk0Reg71;
        uint16 nBk0Reg71;
    };
    union
    {
        struct
        {
            uint16 bk0_reg72_hfac_ini_low : 16;
        } tBk0Reg72;
        uint16 nBk0Reg72;
    };
    union
    {
        struct
        {
            uint16 bk0_reg73_hfac_ini_high : 4;
            uint16 bk0_reg73_rsvd0 : 9;
            uint16 bk0_reg73_hout_proc : 1;
            uint16 bk0_reg73_hsd_dithen : 1;
            uint16 bk0_reg73_hsd_flt_mode : 1;
        } tBk0Reg73;
        uint16 nBk0Reg73;
    };
    union
    {
        struct
        {
            uint16 bk0_reg74_hfac_low : 16;
        } tBk0Reg74;
        uint16 nBk0Reg74;
    };
    union
    {
        struct
        {
            uint16 bk0_reg75_hfac_high : 7;
            uint16 bk0_reg75_rsvd0 : 1;
            uint16 bk0_reg75_osdb_method_sel : 2;
            uint16 bk0_reg75_gop_mode1_alpha_en : 1;
            uint16 bk0_reg75_gop_mode1_px_en : 1;
            uint16 bk0_reg75_gop_mode1_sum_en : 1;
            uint16 bk0_reg75_gop_switch : 1;
            uint16 bk0_reg75_gop_blend_backward : 1;
        } tBk0Reg75;
        uint16 nBk0Reg75;
    };
    union
    {
        struct
        {
            uint16 bk1_reg00_sw_rst : 1;
        } tBk1Reg00;
        uint16 nBk1Reg00;
    };
    union
    {
        struct
        {
            uint16 bk1_reg01_fisheye_go : 1;
        } tBk1Reg01;
        uint16 nBk1Reg01;
    };
    union
    {
        struct
        {
            uint16 bk1_reg02_data_mask_en : 1;
            uint16 bk1_reg02_load_delta_tbl_en : 1;
            uint16 bk1_reg02_rsvd0 : 2;
            uint16 bk1_reg02_in_format : 1;
            uint16 bk1_reg02_rsvd1 : 3;
            uint16 bk1_reg02_fifo_thd : 7;
        } tBk1Reg02;
        uint16 nBk1Reg02;
    };
    union
    {
        struct
        {
            uint16 bk1_reg03_delta_tbl_addr_low : 16;
        } tBk1Reg03;
        uint16 nBk1Reg03;
    };
    union
    {
        struct
        {
            uint16 bk1_reg04_delta_tbl_addr_high : 11;
        } tBk1Reg04;
        uint16 nBk1Reg04;
    };
    union
    {
        struct
        {
            uint16 bk1_reg05_src_y_addr_low : 16;
        } tBk1Reg05;
        uint16 nBk1Reg05;
    };
    union
    {
        struct
        {
            uint16 bk1_reg06_src_y_addr_high : 11;
        } tBk1Reg06;
        uint16 nBk1Reg06;
    };
    union
    {
        struct
        {
            uint16 bk1_reg07_src_u_addr_low : 16;
        } tBk1Reg07;
        uint16 nBk1Reg07;
    };
    union
    {
        struct
        {
            uint16 bk1_reg08_src_u_addr_high : 11;
        } tBk1Reg08;
        uint16 nBk1Reg08;
    };
    union
    {
        struct
        {
            uint16 bk1_reg09_src_v_addr_low : 16;
        } tBk1Reg09;
        uint16 nBk1Reg09;
    };
    union
    {
        struct
        {
            uint16 bk1_reg0a_src_v_addr_high : 11;
        } tBk1Reg0a;
        uint16 nBk1Reg0a;
    };
    union
    {
        struct
        {
            uint16 bk1_reg0b_src_pitch : 13;
        } tBk1Reg0b;
        uint16 nBk1Reg0b;
    };
    union
    {
        struct
        {
            uint16 bk1_reg0c_src_x_start : 13;
        } tBk1Reg0c;
        uint16 nBk1Reg0c;
    };
    union
    {
        struct
        {
            uint16 bk1_reg0d_src_y_start : 13;
        } tBk1Reg0d;
        uint16 nBk1Reg0d;
    };
    union
    {
        struct
        {
            uint16 bk1_reg0e_src_width : 13;
        } tBk1Reg0e;
        uint16 nBk1Reg0e;
    };
    union
    {
        struct
        {
            uint16 bk1_reg0f_src_height : 13;
        } tBk1Reg0f;
        uint16 nBk1Reg0f;
    };
    union
    {
        struct
        {
            uint16 bk1_reg10_pos_tbl_addr_low : 16;
        } tBk1Reg10;
        uint16 nBk1Reg10;
    };
    union
    {
        struct
        {
            uint16 bk1_reg11_pos_tbl_addr_high : 11;
        } tBk1Reg11;
        uint16 nBk1Reg11;
    };
    union
    {
        struct
        {
            uint16 bk1_reg12_mask_tbl_addr_low : 16;
        } tBk1Reg12;
        uint16 nBk1Reg12;
    };
    union
    {
        struct
        {
            uint16 bk1_reg13_mask_tbl_addr_high : 11;
        } tBk1Reg13;
        uint16 nBk1Reg13;
    };
    union
    {
        struct
        {
            uint16 bk1_reg30_irq_mask : 16;
        } tBk1Reg30;
        uint16 nBk1Reg30;
    };
    union
    {
        struct
        {
            uint16 bk1_reg31_irq_force : 16;
        } tBk1Reg31;
        uint16 nBk1Reg31;
    };
    union
    {
        struct
        {
            uint16 bk1_reg32_irq_raw_status : 16;
        } tBk1Reg32;
        uint16 nBk1Reg32;
    };
    union
    {
        struct
        {
            uint16 bk1_reg33_irq_final_status : 16;
        } tBk1Reg33;
        uint16 nBk1Reg33;
    };
    union
    {
        struct
        {
            uint16 bk1_reg34_irq_sel : 1;
        } tBk1Reg34;
        uint16 nBk1Reg34;
    };
    union
    {
        struct
        {
            uint16 bk1_reg35_woc_irq_clrldc : 8;
            uint16 bk1_reg35_woc_irq_clrmiu : 8;
        } tBk1Reg35;
        uint16 nBk1Reg35;
    };
    union
    {
        struct
        {
            uint16 bk1_reg36_cmdq_irq_mask : 16;
        } tBk1Reg36;
        uint16 nBk1Reg36;
    };
    union
    {
        struct
        {
            uint16 bk1_reg37_cmdq_irq_force : 16;
        } tBk1Reg37;
        uint16 nBk1Reg37;
    };
    union
    {
        struct
        {
            uint16 bk1_reg38_cmdq_irq_raw_status : 16;
        } tBk1Reg38;
        uint16 nBk1Reg38;
    };
    union
    {
        struct
        {
            uint16 bk1_reg39_cmdq_irq_final_status : 16;
        } tBk1Reg39;
        uint16 nBk1Reg39;
    };
    union
    {
        struct
        {
            uint16 bk1_reg3a_cmdq_irq_sel : 1;
        } tBk1Reg3a;
        uint16 nBk1Reg3a;
    };
    union
    {
        struct
        {
            uint16 bk1_reg3b_cmdq_woc_trig_clrldc : 8;
            uint16 bk1_reg3b_cmdq_woc_trig_clrmiu : 8;
        } tBk1Reg3b;
        uint16 nBk1Reg3b;
    };
    union
    {
        struct
        {
            uint16 bk1_reg40_sram_access_en : 1;
        } tBk1Reg40;
        uint16 nBk1Reg40;
    };
    union
    {
        struct
        {
            uint16 bk1_reg41_sram_sel : 4;
            uint16 bk1_reg41_sram_rw_sel : 1;
        } tBk1Reg41;
        uint16 nBk1Reg41;
    };
    union
    {
        struct
        {
            uint16 bk1_reg42_sram_addr : 16;
        } tBk1Reg42;
        uint16 nBk1Reg42;
    };
    union
    {
        struct
        {
            uint16 bk1_reg43_sram_wdata_0 : 16;
        } tBk1Reg43;
        uint16 nBk1Reg43;
    };
    union
    {
        struct
        {
            uint16 bk1_reg44_sram_wdata_1 : 16;
        } tBk1Reg44;
        uint16 nBk1Reg44;
    };
    union
    {
        struct
        {
            uint16 bk1_reg45_sram_wdata_2 : 16;
        } tBk1Reg45;
        uint16 nBk1Reg45;
    };
    union
    {
        struct
        {
            uint16 bk1_reg46_sram_wdata_3 : 16;
        } tBk1Reg46;
        uint16 nBk1Reg46;
    };
    union
    {
        struct
        {
            uint16 bk1_reg47_sram_wdata_4 : 16;
        } tBk1Reg47;
        uint16 nBk1Reg47;
    };
    union
    {
        struct
        {
            uint16 bk1_reg48_sram_wdata_5 : 16;
        } tBk1Reg48;
        uint16 nBk1Reg48;
    };
    union
    {
        struct
        {
            uint16 bk1_reg49_sram_wdata_6 : 16;
        } tBk1Reg49;
        uint16 nBk1Reg49;
    };
    union
    {
        struct
        {
            uint16 bk1_reg4a_sram_wdata_7 : 16;
        } tBk1Reg4a;
        uint16 nBk1Reg4a;
    };
    union
    {
        struct
        {
            uint16 bk1_reg4b_sram_rdata_0 : 16;
        } tBk1Reg4b;
        uint16 nBk1Reg4b;
    };
    union
    {
        struct
        {
            uint16 bk1_reg4c_sram_rdata_1 : 16;
        } tBk1Reg4c;
        uint16 nBk1Reg4c;
    };
    union
    {
        struct
        {
            uint16 bk1_reg4d_sram_rdata_2 : 16;
        } tBk1Reg4d;
        uint16 nBk1Reg4d;
    };
    union
    {
        struct
        {
            uint16 bk1_reg4e_sram_rdata_3 : 16;
        } tBk1Reg4e;
        uint16 nBk1Reg4e;
    };
    union
    {
        struct
        {
            uint16 bk1_reg4f_sram_rdata_4 : 16;
        } tBk1Reg4f;
        uint16 nBk1Reg4f;
    };
    union
    {
        struct
        {
            uint16 bk1_reg50_sram_rdata_5 : 16;
        } tBk1Reg50;
        uint16 nBk1Reg50;
    };
    union
    {
        struct
        {
            uint16 bk1_reg51_sram_rdata_6 : 16;
        } tBk1Reg51;
        uint16 nBk1Reg51;
    };
    union
    {
        struct
        {
            uint16 bk1_reg52_sram_rdata_7 : 16;
        } tBk1Reg52;
        uint16 nBk1Reg52;
    };
} LdcReg_t;

#endif
