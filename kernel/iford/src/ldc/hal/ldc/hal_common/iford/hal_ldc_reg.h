#ifndef _IMPL_LDC_HAL_LDC_HAL_COMMON_IFORD_HAL_LDC_REG_H_
#define _IMPL_LDC_HAL_LDC_HAL_COMMON_IFORD_HAL_LDC_REG_H_

#include "mi_common_datatype.h"

typedef struct
{
    union
    {
        struct
        {
            MI_U32 bk0_reg00_ldc_feye_go : 1;
            MI_U32 bk0_reg00_ldc_clk_force_en : 1;
            MI_U32 bk0_reg00_ldc_sw_reset : 1;
            MI_U32 bk0_reg00_ldc_ll_frame_id_toggle : 1;
            MI_U32 bk0_reg00_ldc_blk_clk_force_on : 4;
            MI_U32 bk0_reg00_rsvd0 : 24;
        } tBk0Reg00;
        MI_U32 nBk0Reg00;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg01_rsvd0 : 3;
            MI_U32 bk0_reg01_proc_cnt_debug_en : 1;
            MI_U32 bk0_reg01_connect_mode : 2;
            MI_U32 bk0_reg01_rsvd1 : 1;
            MI_U32 bk0_reg01_tile_frmbuf_ring_dis : 1;
            MI_U32 bk0_reg01_rsvd2 : 24;
        } tBk0Reg01;
        MI_U32 nBk0Reg01;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg03_frame_idx_cfg : 8;
            MI_U32 bk0_reg03_ldc_rd_isp_margin : 3;
            MI_U32 bk0_reg03_rsvd0 : 4;
            MI_U32 bk0_reg03_ll_force_isp_disable : 1;
            MI_U32 bk0_reg03_frame_height : 13;
            MI_U32 bk0_reg03_rsvd1 : 3;
        } tBk0Reg03;
        MI_U32 nBk0Reg03;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg04_isp2ldc_fidx_force : 1;
            MI_U32 bk0_reg04_isp2ldc_fidx_sw : 8;
            MI_U32 bk0_reg04_rsvd0 : 23;
        } tBk0Reg04;
        MI_U32 nBk0Reg04;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg05_tb_ba : 32;
        } tBk0Reg05;
        MI_U32 nBk0Reg05;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg06_src_ba_y : 32;
        } tBk0Reg06;
        MI_U32 nBk0Reg06;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg07_src_ba_cbcr : 32;
        } tBk0Reg07;
        MI_U32 nBk0Reg07;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg08_mask_ba : 32;
        } tBk0Reg08;
        MI_U32 nBk0Reg08;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg09_tile_para_addr : 32;
        } tBk0Reg09;
        MI_U32 nBk0Reg09;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg0a_base_y_adr0 : 32;
        } tBk0Reg0a;
        MI_U32 nBk0Reg0a;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg0c_base_uv_adr0 : 32;
        } tBk0Reg0c;
        MI_U32 nBk0Reg0c;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg0e_src_pitch : 16;
            MI_U32 bk0_reg0e_tile_num : 10;
            MI_U32 bk0_reg0e_rsvd0 : 6;
        } tBk0Reg0e;
        MI_U32 nBk0Reg0e;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg0f_out_stride0 : 16;
            MI_U32 bk0_reg0f_rsvd0 : 16;
        } tBk0Reg0f;
        MI_U32 nBk0Reg0f;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg10_bound_ext : 1;
            MI_U32 bk0_reg10_uv_out_frame : 1;
            MI_U32 bk0_reg10_rsvd0 : 2;
            MI_U32 bk0_reg10_ldc_deltaxbase : 3;
            MI_U32 bk0_reg10_rsvd1 : 1;
            MI_U32 bk0_reg10_ldc_deltaybase : 3;
            MI_U32 bk0_reg10_rsvd2 : 1;
            MI_U32 bk0_reg10_y_low_bound_margin : 3;
            MI_U32 bk0_reg10_rsvd3 : 1;
            MI_U32 bk0_reg10_y_low_bound_ini : 13;
            MI_U32 bk0_reg10_rsvd4 : 2;
            MI_U32 bk0_reg10_y_low_bound_ini_en : 1;
        } tBk0Reg10;
        MI_U32 nBk0Reg10;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg11_src_offset_y : 8;
            MI_U32 bk0_reg11_tar_offset_y : 8;
            MI_U32 bk0_reg11_out_clip_h_y : 8;
            MI_U32 bk0_reg11_out_clip_l_y : 8;
        } tBk0Reg11;
        MI_U32 nBk0Reg11;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg12_src_offset_u : 8;
            MI_U32 bk0_reg12_tar_offset_u : 8;
            MI_U32 bk0_reg12_out_clip_h_u : 8;
            MI_U32 bk0_reg12_out_clip_l_u : 8;
        } tBk0Reg12;
        MI_U32 nBk0Reg12;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg13_src_offset_v : 8;
            MI_U32 bk0_reg13_tar_offset_v : 8;
            MI_U32 bk0_reg13_out_clip_h_v : 8;
            MI_U32 bk0_reg13_out_clip_l_v : 8;
        } tBk0Reg13;
        MI_U32 nBk0Reg13;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg14_ldc_pattern_set_y : 8;
            MI_U32 bk0_reg14_ldc_pattern_set_u : 8;
            MI_U32 bk0_reg14_ldc_pattern_set_v : 8;
            MI_U32 bk0_reg14_ldc_pattern_set_en : 1;
            MI_U32 bk0_reg14_debug_bus_sel : 3;
            MI_U32 bk0_reg14_rsvd0 : 4;
        } tBk0Reg14;
        MI_U32 nBk0Reg14;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg1c_rsvd0 : 10;
            MI_U32 bk0_reg1c_422to420_md : 1;
            MI_U32 bk0_reg1c_c_filter : 1;
            MI_U32 bk0_reg1c_422_pack : 1;
            MI_U32 bk0_reg1c_rsvd1 : 19;
        } tBk0Reg1c;
        MI_U32 nBk0Reg1c;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg27_ldc_cmdq_irq_mask : 8;
            MI_U32 bk0_reg27_rsvd0 : 8;
            MI_U32 bk0_reg27_ldc_cpu_irq_mask : 8;
            MI_U32 bk0_reg27_rsvd1 : 8;
        } tBk0Reg27;
        MI_U32 nBk0Reg27;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg28_ldc_cmdq_irq_clc : 8;
            MI_U32 bk0_reg28_rsvd0 : 8;
            MI_U32 bk0_reg28_ldc_cpu_irq_clc : 8;
            MI_U32 bk0_reg28_rsvd1 : 8;
        } tBk0Reg28;
        MI_U32 nBk0Reg28;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg29_ldc_cmdq_irq_status : 8;
            MI_U32 bk0_reg29_rsvd0 : 8;
            MI_U32 bk0_reg29_ldc_cpu_irq_status : 8;
            MI_U32 bk0_reg29_rsvd1 : 8;
        } tBk0Reg29;
        MI_U32 nBk0Reg29;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg2a_opr_time_limit : 32;
        } tBk0Reg2a;
        MI_U32 nBk0Reg2a;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg2b_proc_cnt_debug : 32;
        } tBk0Reg2b;
        MI_U32 nBk0Reg2b;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg2c_frame_in_v_cnt : 13;
            MI_U32 bk0_reg2c_rsvd0 : 3;
            MI_U32 bk0_reg2c_frame_out_v_cnt : 13;
            MI_U32 bk0_reg2c_rsvd1 : 3;
        } tBk0Reg2c;
        MI_U32 nBk0Reg2c;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg2d_rd0_qos : 3;
            MI_U32 bk0_reg2d_rd1_qos : 3;
            MI_U32 bk0_reg2d_wr0_qos : 3;
            MI_U32 bk0_reg2d_wr1_qos : 3;
            MI_U32 bk0_reg2d_rsvd0 : 20;
        } tBk0Reg2d;
        MI_U32 nBk0Reg2d;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg2e_dummy_rd0 : 32;
        } tBk0Reg2e;
        MI_U32 nBk0Reg2e;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg2f_dummy_rd1 : 32;
        } tBk0Reg2f;
        MI_U32 nBk0Reg2f;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg30_dummy_rd2 : 32;
        } tBk0Reg30;
        MI_U32 nBk0Reg30;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg31_dummy_rd3 : 32;
        } tBk0Reg31;
        MI_U32 nBk0Reg31;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg32_dummy_rd4 : 32;
        } tBk0Reg32;
        MI_U32 nBk0Reg32;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg33_dummy_rd5 : 32;
        } tBk0Reg33;
        MI_U32 nBk0Reg33;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg34_dummy_0 : 32;
        } tBk0Reg34;
        MI_U32 nBk0Reg34;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg35_dummy_1 : 32;
        } tBk0Reg35;
        MI_U32 nBk0Reg35;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg38_tile0_src_x : 13;
            MI_U32 bk0_reg38_rsvd0 : 3;
            MI_U32 bk0_reg38_tile0_src_y : 13;
            MI_U32 bk0_reg38_rsvd1 : 3;
        } tBk0Reg38;
        MI_U32 nBk0Reg38;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg39_tile0_src_width : 13;
            MI_U32 bk0_reg39_rsvd0 : 3;
            MI_U32 bk0_reg39_tile0_src_height : 13;
            MI_U32 bk0_reg39_rsvd1 : 3;
        } tBk0Reg39;
        MI_U32 nBk0Reg39;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg3a_tile0_out_x : 13;
            MI_U32 bk0_reg3a_rsvd0 : 3;
            MI_U32 bk0_reg3a_tile0_out_y : 13;
            MI_U32 bk0_reg3a_rsvd1 : 3;
        } tBk0Reg3a;
        MI_U32 nBk0Reg3a;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg3b_tile0_ldc_x_outlen : 13;
            MI_U32 bk0_reg3b_rsvd0 : 3;
            MI_U32 bk0_reg3b_tile0_ldc_y_outlen : 13;
            MI_U32 bk0_reg3b_rsvd1 : 3;
        } tBk0Reg3b;
        MI_U32 nBk0Reg3b;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg3d_tile0_height : 13;
            MI_U32 bk0_reg3d_rsvd0 : 3;
            MI_U32 bk0_reg3d_tile0_width : 4;
            MI_U32 bk0_reg3d_tile0_mode : 3;
            MI_U32 bk0_reg3d_tile0_mask_en : 1;
            MI_U32 bk0_reg3d_rsvd1 : 1;
            MI_U32 bk0_reg3d_tile0_frm_buf_ring_dis : 1;
            MI_U32 bk0_reg3d_rsvd2 : 6;
        } tBk0Reg3d;
        MI_U32 nBk0Reg3d;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg3e_tile0_delta_addr_offset : 22;
            MI_U32 bk0_reg3e_tile0_para_num : 10;
        } tBk0Reg3e;
        MI_U32 nBk0Reg3e;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg3f_tile0_release_rd_line_cnt : 13;
            MI_U32 bk0_reg3f_tile0_row_last_line : 1;
            MI_U32 bk0_reg3f_rsvd0 : 2;
            MI_U32 bk0_reg3f_tile0_release_wr_line_cnt : 16;
        } tBk0Reg3f;
        MI_U32 nBk0Reg3f;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg40_tile1_src_x : 13;
            MI_U32 bk0_reg40_rsvd0 : 3;
            MI_U32 bk0_reg40_tile1_src_y : 13;
            MI_U32 bk0_reg40_rsvd1 : 3;
        } tBk0Reg40;
        MI_U32 nBk0Reg40;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg41_tile1_src_width : 13;
            MI_U32 bk0_reg41_rsvd0 : 3;
            MI_U32 bk0_reg41_tile1_src_height : 13;
            MI_U32 bk0_reg41_rsvd1 : 3;
        } tBk0Reg41;
        MI_U32 nBk0Reg41;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg42_tile1_out_x : 13;
            MI_U32 bk0_reg42_rsvd0 : 3;
            MI_U32 bk0_reg42_tile1_out_y : 13;
            MI_U32 bk0_reg42_rsvd1 : 3;
        } tBk0Reg42;
        MI_U32 nBk0Reg42;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg43_tile1_ldc_x_outlen : 13;
            MI_U32 bk0_reg43_rsvd0 : 3;
            MI_U32 bk0_reg43_tile1_ldc_y_outlen : 13;
            MI_U32 bk0_reg43_rsvd1 : 3;
        } tBk0Reg43;
        MI_U32 nBk0Reg43;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg45_tile1_height : 13;
            MI_U32 bk0_reg45_rsvd0 : 3;
            MI_U32 bk0_reg45_tile1_width : 4;
            MI_U32 bk0_reg45_tile1_mode : 3;
            MI_U32 bk0_reg45_tile1_mask_en : 1;
            MI_U32 bk0_reg45_rsvd1 : 1;
            MI_U32 bk0_reg45_tile1_frm_buf_ring_dis : 1;
            MI_U32 bk0_reg45_rsvd2 : 6;
        } tBk0Reg45;
        MI_U32 nBk0Reg45;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg46_tile1_delta_addr_offset : 22;
            MI_U32 bk0_reg46_tile1_para_num : 10;
        } tBk0Reg46;
        MI_U32 nBk0Reg46;
    };
    union
    {
        struct
        {
            MI_U32 bk0_reg47_tile1_release_rd_line_cnt : 13;
            MI_U32 bk0_reg47_tile1_row_last_line : 1;
            MI_U32 bk0_reg47_rsvd0 : 2;
            MI_U32 bk0_reg47_tile1_release_wr_line_cnt : 16;
        } tBk0Reg47;
        MI_U32 nBk0Reg47;
    };
    union
    {
        struct
        {
            MI_U32 bk1_reg33_load_channel_rst : 8;
            MI_U32 bk1_reg33_rsvd0 : 8;
            MI_U32 bk1_reg33_store_channel_rst : 8;
            MI_U32 bk1_reg33_rsvd1 : 8;
        } tBk1Reg33;
        MI_U32 nBk1Reg33;
    };
} LdcReg_t;

#endif
