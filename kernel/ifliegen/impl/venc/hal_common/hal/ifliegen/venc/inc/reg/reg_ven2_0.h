#ifndef _REG_VEN2_0_H_
#define _REG_VEN2_0_H_

typedef struct _reg_reg_ven2_0_ reg_reg_ven2_0;

#include "mhve_def.h"

struct _reg_reg_ven2_0_
{
    union
    {
        struct
        {
            uint32 reg_ven_chn_step : 8;
            uint32 reg_ven_chn_en : 1;
            uint32 reg_ven_reg_init_en : 1;
            uint32 reg_ven_reg_rgn_init_en : 1;
            uint32 ctrl_0_rsvd_5 : 21;
        };
        uint32 ctrl_0;
    };
    uint32 ctrl_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_reg_init_adr : 32;
        };
        uint32 reg_init_0;
    };
    uint32 reg_init_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_reg_rgn_init_adr : 32;
        };
        uint32 reg_init_1;
    };
    uint32 reg_init_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_reg_rgn_init_len_min1 : 16;
            uint32 reg_ven_reg_init_len_min1 : 16;
        };
        uint32 reg_init_2;
    };
    uint32 reg_init_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_pme_en : 1;
            uint32 reg_ven_ime_en : 1;
            uint32 reg_ven_fme_en : 1;
            uint32 reg_ven_ref_en : 1;
            uint32 reg_ven_tmv_en : 1;
            uint32 reg_ven_scdn_mode : 2;
            uint32 module_en_rsvd_7 : 1;
            uint32 reg_ven_prmd_en : 1;
            uint32 reg_ven_mc_en : 1;
            uint32 module_en_rsvd_10 : 1;
            uint32 reg_ven_pmbr_en : 1;
            uint32 reg_ven_ds_sad_en : 1;
            uint32 reg_ven_pme_pred_mv_en : 1;
            uint32 reg_ven_pme_trig_en : 1;
            uint32 reg_ven_dsr_trig_en : 1;
            uint32 module_en_rsvd_16 : 16;
        };
        uint32 module_en;
    };
    uint32 module_en_addr;
    union
    {
        struct
        {
            uint32 reg_ven_frame_type : 32;
        };
        uint32 alg_0;
    };
    uint32 alg_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_enc_width : 16;
            uint32 reg_ven_enc_height : 16;
        };
        uint32 alg_1;
    };
    uint32 alg_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_tile_width : 8;
            uint32 reg_ven_tile_height : 8;
            uint32 reg_ven_cur_y_down_padding : 6;
            uint32 reg_ven_cur_y_right_padding : 6;
            uint32 alg_2_rsvd_5 : 4;
        };
        uint32 alg_2;
    };
    uint32 alg_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_cur_c_down_padding : 6;
            uint32 reg_ven_cur_c_right_padding : 6;
            uint32 reg_ven_rec_buf_mode : 1;
            uint32 alg_3_rsvd_4 : 3;
            uint32 reg_ven_slice_height : 10;
            uint32 alg_3_rsvd_6 : 6;
        };
        uint32 alg_3;
    };
    uint32 alg_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ref_buf_reduce_blk_y : 10;
            uint32 reg_ven_ref_buf_reduce_en : 1;
            uint32 reg_ven_mvcost_use_tmv : 1;
            uint32 reg_ven_search_range_h : 8;
            uint32 reg_ven_search_range_w : 8;
            uint32 reg_avc_entropy_coding_mode_flag : 1;
            uint32 reg_ven_deflicker_enable : 1;
            uint32 reg_ven_enc_mode : 2;
        };
        uint32 alg_4;
    };
    uint32 alg_4_addr;
    union
    {
        struct
        {
            uint32 reg_ven_cur_ring_buf_max_line_cnt : 32;
        };
        uint32 buf_size;
    };
    uint32 buf_size_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bsp_buf_mode : 2;
            uint32 reg_ven_bsp_addr_set : 1;
            uint32 reg_ven_bsp_init_crc_set : 1;
            uint32 reg_ven_bsp_init_crc : 12;
            uint32 bsp_buf_0_rsvd_5 : 16;
        };
        uint32 bsp_buf_0;
    };
    uint32 bsp_buf_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bsp_start_addr : 32;
        };
        uint32 bsp_buf_1;
    };
    uint32 bsp_buf_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bsp_buf_len : 32;
        };
        uint32 bsp_buf_2;
    };
    uint32 bsp_buf_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bsp_ring_start : 32;
        };
        uint32 bsp_buf_3;
    };
    uint32 bsp_buf_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bsp_ring_end : 32;
        };
        uint32 bsp_buf_4;
    };
    uint32 bsp_buf_4_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bsp_last_addr : 32;
        };
        uint32 bsp_buf_5;
    };
    uint32 bsp_buf_5_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rc_avg_qp : 8;
            uint32 fw_0_rsvd_2 : 24;
        };
        uint32 fw_0;
    };
    uint32 fw_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rsv_dump1_buf_len_m1 : 4;
            uint32 reg_ven_rsv_dump2_buf_len_m1 : 4;
            uint32 reg_ven_rsv_dump3_buf_len_m1 : 4;
            uint32 reg_ven_rsv_dump1_clr : 1;
            uint32 reg_ven_rsv_dump2_clr : 1;
            uint32 reg_ven_rsv_dump3_clr : 1;
            uint32 rsv_dump_0_rsvd_7 : 17;
        };
        uint32 rsv_dump_0;
    };
    uint32 rsv_dump_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rsv_dump1_start_addr : 32;
        };
        uint32 rsv_dump_1;
    };
    uint32 rsv_dump_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rsv_dump2_start_addr : 32;
        };
        uint32 rsv_dump_2;
    };
    uint32 rsv_dump_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rsv_dump3_start_addr : 32;
        };
        uint32 rsv_dump_3;
    };
    uint32 rsv_dump_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rec_y_header_ring_start : 32;
        };
        uint32 recy_header_0;
    };
    uint32 recy_header_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rec_y_header_start_addr : 32;
        };
        uint32 recy_header_1;
    };
    uint32 recy_header_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rec_y_header_ring_end : 32;
        };
        uint32 recy_header_3;
    };
    uint32 recy_header_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rec_c_header_ring_start : 32;
        };
        uint32 recc_header_0;
    };
    uint32 recc_header_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rec_c_header_start_addr : 32;
        };
        uint32 recc_header_1;
    };
    uint32 recc_header_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rec_c_header_ring_end : 32;
        };
        uint32 recc_header_3;
    };
    uint32 recc_header_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rec_y_ring_start : 32;
        };
        uint32 recy_buf_0;
    };
    uint32 recy_buf_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rec_y_start_addr : 32;
        };
        uint32 recy_buf_1;
    };
    uint32 recy_buf_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rec_y_ring_end : 32;
        };
        uint32 recy_buf_3;
    };
    uint32 recy_buf_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rec_c_ring_start : 32;
        };
        uint32 recc_buf_0;
    };
    uint32 recc_buf_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rec_c_start_addr : 32;
        };
        uint32 recc_buf_1;
    };
    uint32 recc_buf_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rec_c_ring_end : 32;
        };
        uint32 recc_buf_3;
    };
    uint32 recc_buf_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_dtcm1_init_emi_adr : 32;
        };
        uint32 dtcm1_init_0;
    };
    uint32 dtcm1_init_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_dtcm1_init_mem_adr : 32;
        };
        uint32 dtcm1_init_1;
    };
    uint32 dtcm1_init_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_dtcm1_init_len_min1 : 16;
            uint32 reg_ven_dtcm1_init_en : 1;
            uint32 reg_ven_dtcm1_init_step : 15;
        };
        uint32 dtcm1_init_2;
    };
    uint32 dtcm1_init_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_dtcm2_init_emi_adr : 32;
        };
        uint32 dtcm2_init_0;
    };
    uint32 dtcm2_init_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_dtcm2_init_mem_adr : 32;
        };
        uint32 dtcm2_init_1;
    };
    uint32 dtcm2_init_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_dtcm2_init_len_min1 : 16;
            uint32 reg_ven_dtcm2_init_en : 1;
            uint32 reg_ven_dtcm2_init_step : 15;
        };
        uint32 dtcm2_init_2;
    };
    uint32 dtcm2_init_2_addr;
    union
    {
        struct
        {
            uint32 reg_ringbufsize_line_num : 14;
            uint32 reg_ringbuf_overflow : 1;
            uint32 rsv_dbg_rsvd_3 : 17;
        };
        uint32 rsv_dbg;
    };
    uint32 rsv_dbg_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rec_y_header_last_addr : 32;
        };
        uint32 recy_header_2;
    };
    uint32 recy_header_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rec_c_header_last_addr : 32;
        };
        uint32 recc_header_2;
    };
    uint32 recc_header_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rec_y_last_addr : 32;
        };
        uint32 recy_buf_2;
    };
    uint32 recy_buf_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rec_y_buf_full_blk_x : 10;
            uint32 recy_buf_6_rsvd_2 : 2;
            uint32 reg_ven_rec_y_buf_full_blk_y : 10;
            uint32 recy_buf_6_rsvd_4 : 2;
            uint32 reg_ven_rec_y_buf_full : 1;
            uint32 reg_ven_rec_y_buf_level_full : 1;
            uint32 recy_buf_6_rsvd_7 : 6;
        };
        uint32 recy_buf_6;
    };
    uint32 recy_buf_6_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rec_c_last_addr : 32;
        };
        uint32 recc_buf_2;
    };
    uint32 recc_buf_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rec_c_buf_full_blk_x : 10;
            uint32 recc_buf_6_rsvd_2 : 2;
            uint32 reg_ven_rec_c_buf_full_blk_y : 10;
            uint32 recc_buf_6_rsvd_4 : 2;
            uint32 reg_ven_rec_c_buf_full : 1;
            uint32 reg_ven_rec_c_buf_level_full : 1;
            uint32 recc_buf_6_rsvd_7 : 6;
        };
        uint32 recc_buf_6;
    };
    uint32 recc_buf_6_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bsp_bit_cnt : 32;
        };
        uint32 bsp_0;
    };
    uint32 bsp_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bsp_crc : 12;
            uint32 ro_ven_bsp_buf_full : 1;
            uint32 bsp_1_rsvd_3 : 19;
        };
        uint32 bsp_1;
    };
    uint32 bsp_1_addr;
    union
    {
        struct
        {
            uint32 ro_ven_bsp_blk_cnt : 32;
        };
        uint32 bsp_2;
    };
    uint32 bsp_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_sdump_wr_cnt : 32;
        };
        uint32 emi_cnt_8;
    };
    uint32 emi_cnt_8_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ds_cur_load_last_addr : 32;
        };
        uint32 dscur_buf_6;
    };
    uint32 dscur_buf_6_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ds_cur_dump_last_addr : 32;
        };
        uint32 dscur_buf_8;
    };
    uint32 dscur_buf_8_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rc_skip_cnt : 28;
            uint32 fm_5_rsvd_2 : 4;
        };
        uint32 fm_5;
    };
    uint32 fm_5_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rc_sse_h : 32;
        };
        uint32 fm_6;
    };
    uint32 fm_6_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rc_sse_l : 32;
        };
        uint32 fm_7;
    };
    uint32 fm_7_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rc_acc_qp : 32;
        };
        uint32 fm_8;
    };
    uint32 fm_8_addr;
    union
    {
        struct
        {
            uint32 reg_ven_skip_acc_qp : 32;
        };
        uint32 fm_9;
    };
    uint32 fm_9_addr;
    union
    {
        struct
        {
            uint32 reg_ven_acc_gmb : 27;
            uint32 gmb_0_rsvd_2 : 5;
        };
        uint32 gmb_0;
    };
    uint32 gmb_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_max_gmb : 32;
        };
        uint32 gmb_1;
    };
    uint32 gmb_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_min_gmb : 32;
        };
        uint32 gmb_2;
    };
    uint32 gmb_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_gmb_bin1 : 16;
            uint32 reg_ven_gmb_bin0 : 16;
        };
        uint32 gmb_3;
    };
    uint32 gmb_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_gmb_bin3 : 16;
            uint32 reg_ven_gmb_bin2 : 16;
        };
        uint32 gmb_4;
    };
    uint32 gmb_4_addr;
    union
    {
        struct
        {
            uint32 reg_ven_gmb_bin5 : 16;
            uint32 reg_ven_gmb_bin4 : 16;
        };
        uint32 gmb_5;
    };
    uint32 gmb_5_addr;
    union
    {
        struct
        {
            uint32 reg_ven_gmb_bin7 : 16;
            uint32 reg_ven_gmb_bin6 : 16;
        };
        uint32 gmb_6;
    };
    uint32 gmb_6_addr;
    union
    {
        struct
        {
            uint32 reg_ven_gmb_bin9 : 16;
            uint32 reg_ven_gmb_bin8 : 16;
        };
        uint32 gmb_7;
    };
    uint32 gmb_7_addr;
    union
    {
        struct
        {
            uint32 reg_ven_gmb_bin11 : 16;
            uint32 reg_ven_gmb_bin10 : 16;
        };
        uint32 gmb_8;
    };
    uint32 gmb_8_addr;
    union
    {
        struct
        {
            uint32 reg_ven_gmb_bin13 : 16;
            uint32 reg_ven_gmb_bin12 : 16;
        };
        uint32 gmb_9;
    };
    uint32 gmb_9_addr;
    union
    {
        struct
        {
            uint32 reg_ven_gmb_bin15 : 16;
            uint32 reg_ven_gmb_bin14 : 16;
        };
        uint32 gmb_10;
    };
    uint32 gmb_10_addr;
    union
    {
        struct
        {
            uint32 reg_ven_madi_val_sum0 : 32;
        };
        uint32 madi_val_sum0;
    };
    uint32 madi_val_sum0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_madi_val_sum1 : 32;
        };
        uint32 madi_val_sum1;
    };
    uint32 madi_val_sum1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_residual_bits_cnt : 32;
        };
        uint32 residual_bits;
    };
    uint32 residual_bits_addr;
    union
    {
        struct
        {
            uint32 reg_ven_header_bits_cnt : 32;
        };
        uint32 header_bits;
    };
    uint32 header_bits_addr;
    union
    {
        struct
        {
            uint32 reg_ven_madp_val_sum : 32;
        };
        uint32 madp_val_sum;
    };
    uint32 madp_val_sum_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rec_y_data_size : 32;
        };
        uint32 rec_0;
    };
    uint32 rec_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rec_c_data_size : 32;
        };
        uint32 rec_1;
    };
    uint32 rec_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_cur_rd_line_cnt : 14;
            uint32 cur_0_rsvd_2 : 2;
            uint32 reg_ven_cur_wr_line_cnt : 14;
            uint32 cur_0_rsvd_4 : 2;
        };
        uint32 cur_0;
    };
    uint32 cur_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_roi_map_acc_qp : 32;
        };
        uint32 roi_map_1;
    };
    uint32 roi_map_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_roi_acc_qp : 32;
        };
        uint32 roi_map_2;
    };
    uint32 roi_map_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_roi_cnt : 16;
            uint32 roi_map_3_rsvd_2 : 16;
        };
        uint32 roi_map_3;
    };
    uint32 roi_map_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_scdn_y_last_addr : 32;
        };
        uint32 scdn_buf_7;
    };
    uint32 scdn_buf_7_addr;
    union
    {
        struct
        {
            uint32 reg_ven_scdn_c_last_addr : 32;
        };
        uint32 scdn_buf_8;
    };
    uint32 scdn_buf_8_addr;
    union
    {
        struct
        {
            uint32 reg_ven_acc_delta_qp_cu16 : 16;
            uint32 reg_ven_acc_delta_qp_cu32 : 16;
        };
        uint32 acc_deltaqp;
    };
    uint32 acc_deltaqp_addr;
};

typedef struct _reg_reg_ven2_0_ reg_reg_ven2_0;

#endif
