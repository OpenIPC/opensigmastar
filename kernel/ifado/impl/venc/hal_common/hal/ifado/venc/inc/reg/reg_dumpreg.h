#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_INC_REG_REG_DUMPREG_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_INC_REG_REG_DUMPREG_H_

#include "../../../../common/inc/mhve_def.h"

struct _reg_reg_ven_dumpreg_
{
    uint32 reg_ven_reserved_24;
    uint32 reg_ven_reserved_25;
    uint32 reg_ven_reserved_26;
    uint32 reg_ven_reserved_27;
    uint32 reg_ven_reserved_28;
    uint32 reg_ven_reserved_29;
    uint32 reg_ven_reserved_30;
    uint32 reg_ven_reserved_31;
    uint8 reg_ven_frame_channel;
    uint8 reg_ven_cur_buf_mode;
    uint8 reg_ven_cur_frm_idx;
    uint8 reg_ven_dump_done;
    uint32 reg_ven_frame_type;
    uint32 reg_ven_enc_blk_cnt;
    uint32 reg_ven_intc_irq;
    uint32 reg_ven_irq_pulse;
    uint32 reg_ven_rec_y_header_last_addr;
    uint32 reg_ven_rec_c_header_last_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bs_offline_timeout : 1;
            uint32 reg_ven_bs_offline_buf_full : 1;
            uint32 reg_ven_bs_offline_err : 1;
            uint32 reg_ven_rec_fbc_head_err : 1;
            uint32 reg_ven_rec_fbc_body_err : 1;
            uint32 reg_ven_fbcd_err_flag : 4;
        };
        uint32 reg_ven_buf_error;
    };
    uint32 reg_ven_bsp_start_addr;
    uint32 reg_ven_bsp_bit_cnt;
    uint32 reg_ven_cur_y_ring_start;
    uint32 reg_ven_cur_y_start_addr;
    uint32 reg_ven_cur_y_last_addr;
    uint32 reg_ven_cur_c_last_addr;
    uint32 reg_ven_rec_y_last_addr;
    uint32 reg_ven_rec_c_last_addr;
    uint32 emi2ctrl_r0_data_count;
    uint32 emi2ref_r0_data_count;
    uint32 emi2ref_r1_data_count;
    uint32 emi2tmvld_r_data_count;
    uint32 emi2sseld_r_data_count;
    uint32 emi2lastgopld_r_data_count;
    uint32 emi2bs_r1_data_count;
    uint32 rw_total_count;
    uint32 ec2emi_w_data_count;
    uint32 lf2emi_w_data_count;
    uint32 blk2emi_w_data_count;
    uint32 cdfdp2emi_ec_w_data_count;
    uint32 bs2emi_w1_data_count;
    uint32 rsv2emi_w_data_count;
    uint32 cdfdp2emi_rate_w_data_count;
    uint32 trace2emi_w_data_count;
    uint16 reg_ref_arvalid_cnt_win;
    uint16 reg_ref_awvalid_cnt_win;
    uint32 reg_ref_rvalid_cnt_win;
    uint32 reg_ref_wvalid_cnt_win;
    uint16 reg_cur_arvalid_cnt_win;
    uint16 reg_cur_awvalid_cnt_win;
    uint32 reg_cur_rvalid_cnt_win;
    uint32 reg_cur_wvalid_cnt_win;
    uint16 reg_normal_arvalid_cnt_win;
    uint16 reg_normal_awvalid_cnt_win;
    uint32 reg_normal_rvalid_cnt_win;
    uint32 reg_normal_wvalid_cnt_win;
    uint16 wp_debug_info;
    uint16 reg_ven_rec_c_buf_full_blk_y;
    uint16 reg_ven_rec_c_buf_full_blk_x;
    uint16 reg_ven_rec_y_buf_full_blk_y;
    uint16 reg_ven_rec_y_buf_full_blk_x;
    uint16 rec_buf_status;
    uint32 reg_ven_deflicker_sad_count;
    uint32 reg_ven_deflicker_sad_sum;
    uint32 reg_ven_rec_y_data_size;
    uint32 reg_ven_rec_c_data_size;
    union
    {
        struct
        {
            uint32 reg_ven_fm_acc_gmb : 28;
            uint32 reg_ven_fm_skip_cnt_low : 4;
        };
        uint32 reg_ven_fm_1;
    };
    union
    {
        struct
        {
            uint32 reg_ven_fm_skip_cnt_high : 24;
            uint8 reg_ven_avg_qp : 8;
        };
        uint32 reg_ven_fm_2;
    };
    uint32 reg_ven_fm_acc_qp;
    uint32 reg_ven_skip_acc_qp;
    uint32 reg_ven_fm_sse_l;
    uint32 reg_ven_fm_sse_h;
    uint32 reserved_0_low;
    uint32 reserved_0_high;
    uint32 reg_ven_max_gmb;
    uint32 reg_ven_min_gmb;
    uint32 reg_dummy1;
    uint32 reg_dummy2;
    uint16 reg_ven_gmb_bin0;
    uint16 reg_ven_gmb_bin1;
    uint16 reg_ven_gmb_bin2;
    uint16 reg_ven_gmb_bin3;
    uint16 reg_ven_gmb_bin4;
    uint16 reg_ven_gmb_bin5;
    uint16 reg_ven_gmb_bin6;
    uint16 reg_ven_gmb_bin7;
    uint16 reg_ven_gmb_bin8;
    uint16 reg_ven_gmb_bin9;
    uint16 reg_ven_gmb_bin10;
    uint16 reg_ven_gmb_bin11;
    uint16 reg_ven_gmb_bin12;
    uint16 reg_ven_gmb_bin13;
    uint16 reg_ven_gmb_bin14;
    uint16 reg_ven_gmb_bin15;
    uint32 reg_ven_qp_0_16_cnt;
    uint32 reg_ven_qp_17_20_cnt;
    uint32 reg_ven_qp_21_24_cnt;
    uint32 reg_ven_qp_25_26_cnt;
    uint32 reg_ven_qp_27_28_cnt;
    uint32 reg_ven_qp_29_30_cnt;
    uint32 reg_ven_qp_31_32_cnt;
    uint32 reg_ven_qp_33_34_cnt;
    uint32 reg_ven_qp_35_36_cnt;
    uint32 reg_ven_qp_37_38_cnt;
    uint32 reg_ven_qp_39_40_cnt;
    uint32 reg_ven_qp_41_42_cnt;
    uint32 reg_ven_qp_43_44_cnt;
    uint32 reg_ven_qp_45_46_cnt;
    uint32 reg_ven_qp_47_48_cnt;
    uint32 reg_ven_qp_49_50_cnt;
    uint32 reg_ven_qp_51_52_cnt;
    uint32 reg_ven_qp_53_56_cnt;
    uint32 reg_ven_qp_57_60_cnt;
    uint32 reg_ven_qp_61_63_cnt;
    union
    {
        struct
        {
            uint32 reg_hevc_intra_depth1_cnt;
            uint32 reg_hevc_inter_depth1_cnt;
            uint32 reg_hevc_merge_depth1_cnt;
            uint32 reg_hevc_skip_depth1_cnt;
        };
        struct
        {
            uint32 reg_avc_intra16_cnt;
            uint32 reg_avc_intra8_cnt;
            uint32 reg_avc_intra4_cnt;
            uint32 reg_avc_inter16tu4_cnt;
        };
        struct
        {
            uint32 reg_av1_intra_depth1_cnt;
            uint32 reg_av1_inter_depth1_cnt;
            uint32 reg_av1_merge_depth1_cnt;
            uint32 reg_av1_skip_depth1_cnt;
        };
    };
    union
    {
        struct
        {
            uint32 reg_hevc_intra_depth2_cnt;
            uint32 reg_hevc_inter_depth2_cnt;
            uint32 reg_hevc_merge_depth2_cnt;
            uint32 reg_hevc_skip_depth2_cnt;
        };
        struct
        {
            uint32 reg_avc_inter16tu8_cnt;
            uint32 reg_avc_inter8tu4_cnt;
            uint32 reg_avc_inter8tu8_cnt;
            uint32 reg_avc_skip_cnt;
        };
        struct
        {
            uint32 reg_av1_intra_depth2_cnt;
            uint32 reg_av1_inter_depth2_cnt;
            uint32 reg_av1_merge_depth2_cnt;
            uint32 reg_av1_skip_depth2_cnt;
        };
    };
    union
    {
        struct
        {
            uint32 reg_hevc_intra_depth3_cnt;
            uint32 reg_hevc_inter_depth3_cnt;
            uint32 reg_hevc_merge_depth3_cnt;
            uint32 reg_hevc_skip_depth3_cnt;
        };
        struct
        {
            uint32 reg_avc_reserved_12_0;
            uint32 reg_avc_reserved_12_1;
            uint32 reg_avc_reserved_12_2;
            uint32 reg_avc_reserved_12_3;
        };
        struct
        {
            uint32 reg_av1_intra_depth3_cnt;
            uint32 reg_av1_inter_depth3_cnt;
            uint32 reg_av1_merge_depth3_cnt;
            uint32 reg_av1_skip_depth3_cnt;
        };
    };
    union
    {
        struct
        {
            uint32 reg_hevc_intra_depth4_cnt;
            uint32 reg_hevc_reserved_13_0;
            uint32 reg_hevc_reserved_13_1;
            uint32 reg_hevc_reserved_13_2;
        };
        struct
        {
            uint32 reg_avc_reserved_13_0;
            uint32 reg_avc_reserved_13_1;
            uint32 reg_avc_reserved_13_2;
            uint32 reg_avc_reserved_13_3;
        };
        struct
        {
            uint32 reg_av1_intra_depth4_cnt;
            uint32 reg_av1_reserved_13_0;
            uint32 reg_av1_reserved_13_1;
            uint32 reg_av1_reserved_13_2;
        };
    };
    union
    {
        struct
        {
            uint16 reg_ven_hevc_rdo_pu8_crc;
            uint16 reg_ven_hevc_rdo_pu16_crc;
            uint16 reg_ven_hevc_rdo_pu32_crc;
            uint16 reg_ven_hevc_rec_y_head_crc;
            uint16 reg_ven_hevc_rec_y_body_crc;
            uint16 reg_ven_hevc_rec_c_head_crc;
            uint16 reg_ven_hevc_rec_c_body_crc;
            uint16 reg_ven_hevc_bsp_crc;
        };
        struct
        {
            uint16 reg_ven_avc_rdo_crc;
            uint16 reg_ven_avc_rec_y_head_crc;
            uint16 reg_ven_avc_rec_y_body_crc;
            uint16 reg_ven_avc_rec_c_head_crc;
            uint16 reg_ven_avc_rec_c_body_crc;
            uint16 reg_ven_avc_bsp_crc;
        };
        struct
        {
            uint16 reg_ven_rdo_pu8_crc;
            uint16 reg_ven_rdo_pu16_crc;
            uint16 reg_ven_rdo_pu32_crc;
            uint16 reg_ven_rec_y_head_crc;
            uint16 reg_ven_rec_y_body_crc;
            uint16 reg_ven_rec_c_head_crc;
            uint16 reg_ven_rec_c_body_crc;
            uint16 reg_ven_bsp_crc;
        };
    };
    union
    {
        struct
        {
            uint32 reg_ven_et_skip_cost_l;
            uint32 reg_ven_et_skip_cost_h;
            uint32 reg_ven_et_skip_num;
        };
        struct
        {
            uint32 reg_av1_ro_cdef_sum_dist_y_str0;
            uint32 reg_av1_ro_cdef_sum_dist_y_str1;
            uint32 reg_av1_ro_cdef_sum_dist_y_str2;
            uint32 reg_av1_ro_cdef_sum_dist_y_str3;
        };
    };
    uint32 reg_av1_ro_cdef_sum_dist_uv_str0;
    uint32 reg_av1_ro_cdef_sum_dist_uv_str1;
    uint32 reg_av1_ro_cdef_sum_dist_uv_str2;
    uint32 reg_av1_ro_cdef_sum_dist_uv_str3;
    uint32 reg_av1_ro_cdef_sb_count;
    uint32 reg_ven_reserved_32;
    uint32 reg_ven_reserved_33;
    uint32 reg_ven_reserved_34;
    uint32 reg_av1_bsp_tile_0_byte_cnt;
    uint32 reg_av1_bsp_tile_1_start_addr;
    uint32 reg_av1_bsp_tile_0_last_addr;
    uint32 reg_av1_bsp_tile_0_last_offset;
    uint32 reg_av1_bsp_tile_1_byte_cnt;
    uint32 reg_av1_bsp_tile_2_start_addr;
    uint32 reg_av1_bsp_tile_1_last_addr;
    uint32 reg_av1_bsp_tile_1_last_offset;
    uint32 reg_av1_bsp_tile_2_byte_cnt;
    uint32 reg_av1_bsp_tile_3_start_addr;
    uint32 reg_av1_bsp_tile_2_last_addr;
    uint32 reg_av1_bsp_tile_2_last_offset;
    uint32 reg_av1_bsp_tile_3_byte_cnt;
    uint32 reg_av1_bsp_tile_4_start_addr;
    uint32 reg_av1_bsp_tile_3_last_addr;
    uint32 reg_av1_bsp_tile_3_last_offset;
    uint32 reg_av1_bsp_tile_4_byte_cnt;
    uint32 reg_av1_bsp_tile_5_start_addr;
    uint32 reg_av1_bsp_tile_4_last_addr;
    uint32 reg_av1_bsp_tile_4_last_offset;
    uint32 reg_av1_bsp_tile_5_byte_cnt;
    uint32 reg_av1_bsp_tile_6_start_addr;
    uint32 reg_av1_bsp_tile_5_last_addr;
    uint32 reg_av1_bsp_tile_5_last_offset;
    uint32 reg_av1_bsp_tile_6_byte_cnt;
    uint32 reg_av1_bsp_tile_7_start_addr;
    uint32 reg_av1_bsp_tile_6_last_addr;
    uint32 reg_av1_bsp_tile_6_last_offset;
    uint32 reg_av1_bsp_tile_7_byte_cnt;
    uint32 reg_av1_bsp_tile_8_start_addr;
    uint32 reg_av1_bsp_tile_7_last_addr;
    uint32 reg_av1_bsp_tile_7_last_offset;
    uint32 reg_av1_bsp_tile_8_byte_cnt;
    uint32 reg_av1_bsp_tile_9_start_addr;
    uint32 reg_av1_bsp_tile_8_last_addr;
    uint32 reg_av1_bsp_tile_8_last_offset;
    uint32 reg_av1_bsp_tile_9_byte_cnt;
    uint32 reg_av1_bsp_tile_10_start_addr;
    uint32 reg_av1_bsp_tile_9_last_addr;
    uint32 reg_av1_bsp_tile_9_last_offset;
    uint32 reg_av1_bsp_tile_10_byte_cnt;
    uint32 reg_av1_bsp_tile_11_start_addr;
    uint32 reg_av1_bsp_tile_10_last_addr;
    uint32 reg_av1_bsp_tile_10_last_offset;
    uint32 reg_av1_bsp_tile_11_byte_cnt;
    uint32 reg_av1_bsp_tile_12_start_addr;
    uint32 reg_av1_bsp_tile_11_last_addr;
    uint32 reg_av1_bsp_tile_11_last_offset;
    uint32 reg_av1_bsp_tile_12_byte_cnt;
    uint32 reg_av1_bsp_tile_13_start_addr;
    uint32 reg_av1_bsp_tile_12_last_addr;
    uint32 reg_av1_bsp_tile_12_last_offset;
    uint32 reg_av1_bsp_tile_13_byte_cnt;
    uint32 reg_av1_bsp_tile_14_start_addr;
    uint32 reg_av1_bsp_tile_13_last_addr;
    uint32 reg_av1_bsp_tile_13_last_offset;
    uint32 reg_av1_bsp_tile_14_byte_cnt;
    uint32 reg_av1_bsp_tile_15_start_addr;
    uint32 reg_av1_bsp_tile_14_last_addr;
    uint32 reg_av1_bsp_tile_14_last_offset;
    uint32 reg_av1_bsp_tile_15_byte_cnt;
    uint32 reg_ven_reserved_36;
    uint32 reg_av1_bsp_tile_15_last_addr;
    uint32 reg_av1_bsp_tile_15_last_offset;
};

typedef struct _reg_reg_ven_dumpreg_ ST_DumpReg;

#endif
