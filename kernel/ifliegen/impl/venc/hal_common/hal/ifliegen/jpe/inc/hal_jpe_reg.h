#ifndef _HAL_JPE_REG_H_
#define _HAL_JPE_REG_H_

typedef struct HAL_JPE_REG_RegTable_s HAL_JPE_REG_RegTable_t;

#include "drv_types.h"

struct HAL_JPE_REG_RegTable_s
{
    union
    {
        struct
        {
            u16 reg_opr_jpeg_enc_en : 1;
            u16 reg_jpe_g_soft_rstz : 1;
            u16 reg_jpe_g_enc_format : 1;
            u16 reg_jpe_g_c_swap : 1;
            u16 reg_jpe_g_frame_idx : 4;
            u16 reg_opr_jpeg420_enc : 1;
            u16 reg_jpe2gop_mode_sel : 1;
            u16 reg_dummy : 2;
            u16 reg_opr_hw_marker_enable : 1;
            u16 reg_opr_mjpeg_enc_en : 1;
            u16 reg_opr_mjpeg_marker_enable : 1;
        } tReg00;
        u16 nReg00;
    } uReg00;
    union
    {
        struct
        {
            u16 reg_opr_enc_h_res : 16;
        } tReg01;
        u16 nReg01;
    } uReg01;
    union
    {
        struct
        {
            u16 reg_opr_enc_v_res : 16;
        } tReg02;
        u16 nReg02;
    } uReg02;
    union
    {
        struct
        {
            u16 reg_jpe2sc_hsk_off : 1;
            u16 reg_opr_jpeg2fb_dis : 1;
            u16 reg_opr_cbcr_dc_quan_dir : 1;
            u16 reg_jpe2sc_int_hsk_off : 1;
            u16 reg_de_bypass_en : 1;
            u16 reg_de_disable : 1;
            u16 reg_de_pix_10bto8b_md : 1;
            u16 reg_de_src_is_not_align_clr : 1;
            u16 reg_read_de_src_is_not_align : 1;
        } tReg03;
        u16 nReg03;
    } uReg03;
    union
    {
        struct
        {
            u16 reg_scale_factor_buf1 : 14;
        } tReg04;
        u16 nReg04;
    } uReg04;
    union
    {
        struct
        {
            u16 reg_scale_factor_buf2 : 14;
        } tReg05;
        u16 nReg05;
    } uReg05;
    union
    {
        struct
        {
            u16 reg_reserved_0 : 16;
        } tReg06;
        u16 nReg06;
    } uReg06;
    union
    {
        struct
        {
            u16 reg_reserved_1 : 16;
        } tReg07;
        u16 nReg07;
    } uReg07;
    union
    {
        struct
        {
            u16 reg_jpe_g_buf_y_adr_low : 16;
        } tReg08;
        u16 nReg08;
    } uReg08;
    union
    {
        struct
        {
            u16 reg_jpe_g_buf_y_adr_high : 16;
        } tReg09;
        u16 nReg09;
    } uReg09;
    union
    {
        struct
        {
            u16 reg_jpe_g_buf_c_adr_low : 16;
        } tReg0a;
        u16 nReg0a;
    } uReg0a;
    union
    {
        struct
        {
            u16 reg_jpe_g_buf_c_adr_high : 16;
        } tReg0b;
        u16 nReg0b;
    } uReg0b;
    union
    {
        struct
        {
            u16 reg_jpe_g_y_pitch : 12;
        } tReg0c;
        u16 nReg0c;
    } uReg0c;
    union
    {
        struct
        {
            u16 reg_jpe_g_c_pitch : 12;
        } tReg0d;
        u16 nReg0d;
    } uReg0d;
    union
    {
        struct
        {
            u16 reg_jpe_padding_right_num : 4;
            u16 reg_jpe_padding_bottom_num : 4;
            u16 reg_jpe_padding_method : 1;
        } tReg0e;
        u16 nReg0e;
    } uReg0e;
    union
    {
        struct
        {
            u16 reg_miu_clk_dynamic_en : 1;
            u16 reg_jpg_clk_dynamic_en : 1;
            u16 reg_jpe_mcm_off : 1;
            u16 reg_jpe_mcm_speed_up_sel : 1;
            u16 reg_miu_clk_free_run_en : 1;
            u16 reg_miu_clk_p_dynamic_en : 1;
            u16 reg_jpg_clk_p_dynamic_en : 1;
            u16 rev_reg0f_0 : 1;
            u16 reg_ring_overflow_stop_en : 1;
            u16 reg_timeout_stop_en : 1;
            u16 reg_irq_pause_enc_en : 1;
        } tReg0f;
        u16 nReg0f;
    } uReg0f;
    union
    {
        struct
        {
            u16 reg_jpe_s_yuvldr_imi_en : 1;
            u16 reg_jpe_s_yuvldr_ring_en : 1;
            u16 dummy : 2;
            u16 reg_jpe_tlb : 1;
        } tReg11;
        u16 nReg11;
    } uReg11;
    union
    {
        struct
        {
            u16 reg_jpe_yuvldr_ring_y_st_adr_low : 16;
        } tReg12;
        u16 nReg12;
    } uReg12;
    union
    {
        struct
        {
            u16 reg_jpe_yuvldr_ring_y_st_adr_high : 16;
        } tReg13;
        u16 nReg13;
    } uReg13;
    union
    {
        struct
        {
            u16 reg_jpe_yuvldr_ring_c_st_adr_low : 16;
        } tReg14;
        u16 nReg14;
    } uReg14;
    union
    {
        struct
        {
            u16 reg_jpe_yuvldr_ring_c_st_adr_high : 16;
        } tReg15;
        u16 nReg15;
    } uReg15;
    union
    {
        struct
        {
            u16 reg_jpe_yuvldr_ring_start_mb_num : 13;
        } tReg16;
        u16 nReg16;
    } uReg16;
    union
    {
        struct
        {
            u16 reg_jpe_yuvldr_ring_total_mb_num : 13;
        } tReg17;
        u16 nReg17;
    } uReg17;
    union
    {
        struct
        {
            u16 reg_opr_chroma_comp_dc : 1;
            u16 reg_opr_chroma_comp_ac : 1;
            u16 dummy : 2;
            u16 reg_opr_comp_th_y : 4;
            u16 reg_opr_comp_th_cb : 4;
            u16 reg_opr_comp_th_cr : 4;
        } tReg18;
        u16 nReg18;
    } uReg18;
    union
    {
        struct
        {
            u16 reg_opr_jpeg_wr_comp_urg_en : 1;
            u16 reg_comp_urg_th_upd : 1;
            u16 dummy : 2;
            u16 reg_opr_jpeg_wr_comp_urg_th : 3;
        } tReg19;
        u16 nReg19;
    } uReg19;
    union
    {
        struct
        {
            u16 reg_rst_mcu_cnt_num : 16;
        } tReg1a;
        u16 nReg1a;
    } uReg1a;
    union
    {
        struct
        {
            u16 reg_rstmarker_irq_en : 1;
        } tReg1b;
        u16 nReg1b;
    } uReg1b;
    union
    {
        struct
        {
            u16 reg_header_copy_enable : 1;
            u16 reg_rsv1 : 7;
            u16 reg_header_size : 7;
        } tReg1c;
        u16 nReg1c;
    } uReg1c;
    union
    {
        struct
        {
            u16 reg_header_addr_low : 16;
        } tReg1d;
        u16 nReg1d;
    } uReg1d;
    union
    {
        struct
        {
            u16 reg_header_addr_high : 16;
        } tReg1e;
        u16 nReg1e;
    } uReg1e;
    union
    {
        struct
        {
            u16 reg_jpe_g_irq_mask : 8;
        } tReg20;
        u16 nReg20;
    } uReg20;
    union
    {
        struct
        {
            u16 reg_jpe_g_irq_clr : 7;
        } tReg21;
        u16 nReg21;
    } uReg21;
    union
    {
        struct
        {
            u16 reg_jpe_g_irq_cpu : 8;
        } tReg22;
        u16 nReg22;
    } uReg22;
    union
    {
        struct
        {
            u16 reg_jpe_g_irq_force : 8;
        } tReg23;
        u16 nReg23;
    } uReg23;
    union
    {
        struct
        {
            u16 reg_bsp_size_ovf_thd_low : 16;
        } tReg26;
        u16 nReg26;
    } uReg26;
    union
    {
        struct
        {
            u16 reg_bsp_size_ovf_thd_high : 14;
            u16 reg_bsp_size_clear : 1;
            u16 reg_bsp_size_check_en : 1;
        } tReg27;
        u16 nReg27;
    } uReg27;
    union
    {
        struct
        {
            u16 reg_jpe_g_cmq_irq_mask : 8;
        } tReg28;
        u16 nReg28;
    } uReg28;
    union
    {
        struct
        {
            u16 reg_jpe_g_cmq_irq_clr : 7;
        } tReg29;
        u16 nReg29;
    } uReg29;
    union
    {
        struct
        {
            u16 reg_jpe_g_cmq_irq_cpu : 8;
        } tReg2a;
        u16 nReg2a;
    } uReg2a;
    union
    {
        struct
        {
            u16 reg_jpe_g_cmq_irq_force : 8;
        } tReg2b;
        u16 nReg2b;
    } uReg2b;
    union
    {
        struct
        {
            u16 reg_jpe_ifbc_en : 1;
            u16 reg_dummy : 3;
            u16 reg_jpe_mcu_smooth_win : 4;
            u16 reg_jpe_mcu_size_thr : 8;
        } tReg35;
        u16 nReg35;
    } uReg35;
    union
    {
        struct
        {
            u16 reg_jpe_acfz_end_lpos : 5;
            u16 reg_jpe_adj_step_inc : 3;
            u16 reg_jpe_acfz_end_cpos : 5;
            u16 reg_jpe_adj_step_dec : 3;
        } tReg36;
        u16 nReg36;
    } uReg36;
    union
    {
        struct
        {
            u16 reg_jpe_start_mcu_pos_low : 16;
        } tReg37;
        u16 nReg37;
    } uReg37;
    union
    {
        struct
        {
            u16 reg_jpe_start_mcu_pos_high : 2;
            u16 reg_dummy : 2;
            u16 reg_jpe_target_per_mcu : 12;
        } tReg38;
        u16 nReg38;
    } uReg38;
    union
    {
        struct
        {
            u16 reg_jpe_roi_en : 1;
            u16 reg_dummy : 3;
            u16 reg_jpe_roi_level_ex : 5;
        } tReg39;
        u16 nReg39;
    } uReg39;
    union
    {
        struct
        {
            u16 reg_jpe_roi_level1 : 6;
            u16 reg_jpe_roi_level2 : 5;
            u16 reg_dummy : 1;
            u16 reg_jpe_roi_level3 : 4;
        } tReg3a;
        u16 nReg3a;
    } uReg3a;
    union
    {
        struct
        {
            u16 reg_jpe_roi_bit_flag : 16;
        } tReg3b;
        u16 nReg3b;
    } uReg3b;
    union
    {
        struct
        {
            u16 reg_jpe_roi_base_adr_low : 16;
        } tReg3c;
        u16 nReg3c;
    } uReg3c;
    union
    {
        struct
        {
            u16 reg_jpe_roi_base_adr_high : 16;
        } tReg3d;
        u16 nReg3d;
    } uReg3d;
    union
    {
        struct
        {
            u16 reg_qtab_mem_load_en : 1;
            u16 reg_qtab_ren : 1;
            u16 reg_qtab_wen : 1;
        } tReg40;
        u16 nReg40;
    } uReg40;
    union
    {
        struct
        {
            u16 reg_qtab_mem_base_adr_low : 16;
        } tReg41;
        u16 nReg41;
    } uReg41;
    union
    {
        struct
        {
            u16 reg_qtab_mem_base_adr_high : 16;
        } tReg42;
        u16 nReg42;
    } uReg42;
    union
    {
        struct
        {
            u16 reg_qtab_radr : 8;
            u16 reg_qtab_rdata : 8;
        } tReg43;
        u16 nReg43;
    } uReg43;
    union
    {
        struct
        {
            u16 reg_qtab_wadr : 8;
            u16 reg_qtab_wdata : 8;
        } tReg44;
        u16 nReg44;
    } uReg44;
    union
    {
        struct
        {
            u16 reg_jpe_frm_cyc_en : 1;
        } tReg45;
        u16 nReg45;
    } uReg45;
    union
    {
        struct
        {
            u16 reg_jpe_frm_cyc_cnt_low : 16;
        } tReg46;
        u16 nReg46;
    } uReg46;
    union
    {
        struct
        {
            u16 reg_jpe_frm_cyc_cnt_high : 16;
        } tReg47;
        u16 nReg47;
    } uReg47;
    union
    {
        struct
        {
            u16 reg_sw_ctx_id : 8;
            u16 reg_sw_task_idx : 2;
        } tReg48;
        u16 nReg48;
    } uReg48;
    union
    {
        struct
        {
            u16 reg_sw_jpe_header_size : 15;
            u16 reg_sw_jpe_header_used : 1;
        } tReg49;
        u16 nReg49;
    } uReg49;
    union
    {
        struct
        {
            u16 reg_sw_frame_num : 8;
            u16 reserve : 8;
        } tReg4a;
        u16 nReg4a;
    } uReg4a;
    union
    {
        struct
        {
            u16 reg_obuf_full_stop_en : 1;
            u16 reg_jpeg_obuf_adr_set : 1;
        } tReg50;
        u16 nReg50;
    } uReg50;
    union
    {
        struct
        {
            u16 reg_jpeg_wr_base_addr_low : 16;
        } tReg51;
        u16 nReg51;
    } uReg51;
    union
    {
        struct
        {
            u16 reg_jpeg_wr_base_addr_high : 16;
        } tReg52;
        u16 nReg52;
    } uReg52;
    union
    {
        struct
        {
            u16 reg_jpeg_wr_end_addr_low : 16;
        } tReg53;
        u16 nReg53;
    } uReg53;
    union
    {
        struct
        {
            u16 reg_jpeg_wr_end_addr_high : 16;
        } tReg54;
        u16 nReg54;
    } uReg54;
    union
    {
        struct
        {
            u16 reg_jpeg_qns_bypass_en : 1;
            u16 reg_jpeg_qns_load_en : 1;
            u16 reg_rsv1 : 2;
            u16 reg_jpeg_qns_lamda : 12;
        } tReg55;
        u16 nReg55;
    } uReg55;
    union
    {
        struct
        {
            u16 reg_jpeg_qns_base_adr_low : 16;
        } tReg56;
        u16 nReg56;
    } uReg56;
    union
    {
        struct
        {
            u16 reg_jpeg_qns_base_adr_high : 16;
        } tReg57;
        u16 nReg57;
    } uReg57;
    union
    {
        struct
        {
            u16 reg_jpeg_timeout_en : 1;
        } tReg58;
        u16 nReg58;
    } uReg58;
    union
    {
        struct
        {
            u16 reg_pjeg_timeout_cnt_st : 8;
            u16 reg_pjeg_timeout_cnt_af : 8;
        } tReg59;
        u16 nReg59;
    } uReg59;
    union
    {
        struct
        {
            u16 reg_bsp_output_ring_en : 1;
            u16 reg_entry_table_imi_en : 1;
            u16 reg_rsv1 : 2;
            u16 reg_buffer_ful_threshold : 4;
        } tReg5a;
        u16 nReg5a;
    } uReg5a;
    union
    {
        struct
        {
            u16 reg_bsp_output_ring_entry_addr_low : 16;
        } tReg5b;
        u16 nReg5b;
    } uReg5b;
    union
    {
        struct
        {
            u16 reg_bsp_output_ring_entry_addr_high : 16;
        } tReg5c;
        u16 nReg5c;
    } uReg5c;
    union
    {
        struct
        {
            u16 reg_magic_value_low : 16;
        } tReg5d;
        u16 nReg5d;
    } uReg5d;
    union
    {
        struct
        {
            u16 reg_magic_value_high : 16;
        } tReg5e;
        u16 nReg5e;
    } uReg5e;
    union
    {
        struct
        {
            u16 reg_dump_reg_en : 1;
        } tReg60;
        u16 nReg60;
    } uReg60;
    union
    {
        struct
        {
            u16 reg_dump_reg_sadr_low : 16;
        } tReg61;
        u16 nReg61;
    } uReg61;
    union
    {
        struct
        {
            u16 reg_dump_reg_sadr_high : 16;
        } tReg62;
        u16 nReg62;
    } uReg62;
    union
    {
        struct
        {
            u16 reg_ro_obuf_sadr_low : 16;
        } tReg63;
        u16 nReg63;
    } uReg63;
    union
    {
        struct
        {
            u16 reg_ro_obuf_sadr_high : 16;
        } tReg64;
        u16 nReg64;
    } uReg64;
    union
    {
        struct
        {
            u16 reg_ro_obuf_eadr_low : 16;
        } tReg65;
        u16 nReg65;
    } uReg65;
    union
    {
        struct
        {
            u16 reg_ro_obuf_eadr_high : 16;
        } tReg66;
        u16 nReg66;
    } uReg66;
    union
    {
        struct
        {
            u16 reg_ro_obuf_size_low : 16;
        } tReg67;
        u16 nReg67;
    } uReg67;
    union
    {
        struct
        {
            u16 reg_ro_obuf_size_high : 16;
        } tReg68;
        u16 nReg68;
    } uReg68;
    union
    {
        struct
        {
            u16 reg_ro_w2mi_end_adr_low : 16;
        } tReg69;
        u16 nReg69;
    } uReg69;
    union
    {
        struct
        {
            u16 reg_ro_w2mi_end_adr_high : 16;
        } tReg6a;
        u16 nReg6a;
    } uReg6a;
    union
    {
        struct
        {
            u16 reg_ro_jpg_wbyte_cnt_low : 16;
        } tReg6b;
        u16 nReg6b;
    } uReg6b;
    union
    {
        struct
        {
            u16 reg_ro_jpg_wbyte_cnt_high : 16;
        } tReg6c;
        u16 nReg6c;
    } uReg6c;
    union
    {
        struct
        {
            u16 reg_ro_w2mi_obuf_idx : 4;
        } tReg6d;
        u16 nReg6d;
    } uReg6d;
    union
    {
        struct
        {
            u16 reg_bsp_size_dbg_low : 16;
        } tReg6e;
        u16 nReg6e;
    } uReg6e;
    union
    {
        struct
        {
            u16 reg_bsp_size_dbg_high : 14;
        } tReg6f;
        u16 nReg6f;
    } uReg6f;
    union
    {
        struct
        {
            u16 reg_jpeg_debug1 : 16;
        } tReg70;
        u16 nReg70;
    } uReg70;
    union
    {
        struct
        {
            u16 reg_jpeg_debug2 : 16;
        } tReg71;
        u16 nReg71;
    } uReg71;
    union
    {
        struct
        {
            u16 reg_jpeg_debug3 : 16;
        } tReg72;
        u16 nReg72;
    } uReg72;
    union
    {
        struct
        {
            u16 reg_jpeg_debug4 : 16;
        } tReg73;
        u16 nReg73;
    } uReg73;
    union
    {
        struct
        {
            u16 reg_jpeg_debug5 : 16;
        } tReg74;
        u16 nReg74;
    } uReg74;
    union
    {
        struct
        {
            u16 reg_jpeg_debug6 : 16;
        } tReg75;
        u16 nReg75;
    } uReg75;
    union
    {
        struct
        {
            u16 reg_jpeg_debug7 : 16;
        } tReg76;
        u16 nReg76;
    } uReg76;
    union
    {
        struct
        {
            u16 reg_jpeg_debug8_0 : 16;
        } tReg77;
        u16 nReg77;
    } uReg77;
    union
    {
        struct
        {
            u16 reg_jpeg_debug9 : 16;
        } tReg7a;
        u16 nReg7a;
    } uReg7a;
    union
    {
        struct
        {
            u16 reg_jpeg_debug10 : 16;
        } tReg7b;
        u16 nReg7b;
    } uReg7b;
    union
    {
        struct
        {
            u16 reg_jpe_rsv2 : 16;
        } tReg7f;
        u16 nReg7f;
    } uReg7f;
};

typedef struct HAL_JPE_REG_RegTable_s HAL_JPE_REG_RegTable_t;

#endif
