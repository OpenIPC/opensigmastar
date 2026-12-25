#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_INC_REG_REG_VEN1_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_INC_REG_REG_VEN1_H_

#include "../../../../common/inc/mhve_def.h"

struct _reg_reg_ven1_
{
    union
    {
        struct
        {
            uint32 reg_ven_version_id : 32;
        };
        uint32 version_id;
    };
    uint32 version_id_addr;
    union
    {
        struct
        {
            uint32 reg_ven_emi_wr_otsding_len : 3;
            uint32 emi_otsding_0_rsvd_2 : 1;
            uint32 reg_ven_emi_wr_otsding_num : 5;
            uint32 emi_otsding_0_rsvd_4 : 3;
            uint32 reg_ven_emi_rd_otsding_len : 3;
            uint32 emi_otsding_0_rsvd_6 : 1;
            uint32 reg_ven_emi_rd_otsding_num : 5;
            uint32 emi_otsding_0_rsvd_8 : 3;
            uint32 reg_ven_emi_rd_align_set : 2;
            uint32 emi_otsding_0_rsvd_10 : 2;
            uint32 reg_ven_emi_wr_align_set : 2;
            uint32 emi_otsding_0_rsvd_12 : 2;
        };
        uint32 emi_otsding_0;
    };
    uint32 emi_otsding_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_emi_0_wr_idle : 1;
            uint32 reg_ven_emi_0_rd_idle : 1;
            uint32 reg_ven_emi_1_wr_idle : 1;
            uint32 reg_ven_emi_1_rd_idle : 1;
            uint32 emi_intrpt_2_rsvd_5 : 28;
        };
        uint32 emi_intrpt_2;
    };
    uint32 emi_intrpt_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_emi_0_rd_intrpt_addr : 32;
        };
        uint32 emi_intrpt_3;
    };
    uint32 emi_intrpt_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_emi_0_wr_intrpt_addr : 32;
        };
        uint32 emi_intrpt_4;
    };
    uint32 emi_intrpt_4_addr;
    union
    {
        struct
        {
            uint32 reg_ven_emi_1_rd_intrpt_addr : 32;
        };
        uint32 emi_intrpt_5;
    };
    uint32 emi_intrpt_5_addr;
    union
    {
        struct
        {
            uint32 reg_ven_emi_1_wr_intrpt_addr : 32;
        };
        uint32 emi_intrpt_6;
    };
    uint32 emi_intrpt_6_addr;
    union
    {
        struct
        {
            uint32 reg_ven_emi_rd_addr_min : 32;
        };
        uint32 emi_pro_addr_0;
    };
    uint32 emi_pro_addr_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_emi_rd_addr_max : 32;
        };
        uint32 emi_pro_addr_1;
    };
    uint32 emi_pro_addr_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_emi_wr_addr_min : 32;
        };
        uint32 emi_pro_addr_2;
    };
    uint32 emi_pro_addr_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_emi_wr_addr_max : 32;
        };
        uint32 emi_pro_addr_3;
    };
    uint32 emi_pro_addr_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_emi_0_rd_data_cnt : 32;
        };
        uint32 emi_cnt_0;
    };
    uint32 emi_cnt_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_emi_0_rd_timing_cnt : 32;
        };
        uint32 emi_cnt_1;
    };
    uint32 emi_cnt_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_emi_0_wr_data_cnt : 32;
        };
        uint32 emi_cnt_2;
    };
    uint32 emi_cnt_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_emi_0_wr_timing_cnt : 32;
        };
        uint32 emi_cnt_3;
    };
    uint32 emi_cnt_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_emi_1_rd_data_cnt : 32;
        };
        uint32 emi_cnt_4;
    };
    uint32 emi_cnt_4_addr;
    union
    {
        struct
        {
            uint32 reg_ven_emi_1_rd_timing_cnt : 32;
        };
        uint32 emi_cnt_5;
    };
    uint32 emi_cnt_5_addr;
    union
    {
        struct
        {
            uint32 reg_ven_emi_1_wr_data_cnt : 32;
        };
        uint32 emi_cnt_6;
    };
    uint32 emi_cnt_6_addr;
    union
    {
        struct
        {
            uint32 reg_ven_emi_1_wr_timing_cnt : 32;
        };
        uint32 emi_cnt_7;
    };
    uint32 emi_cnt_7_addr;
    union
    {
        struct
        {
            uint32 reg_ven_emi_ext_0 : 32;
        };
        uint32 emi_ext_0;
    };
    uint32 emi_ext_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_emi_ext_1 : 32;
        };
        uint32 emi_ext_1;
    };
    uint32 emi_ext_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_emi_ext_2 : 32;
        };
        uint32 emi_ext_2;
    };
    uint32 emi_ext_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_emi_ext_3 : 32;
        };
        uint32 emi_ext_3;
    };
    uint32 emi_ext_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_emi_ext_4 : 32;
        };
        uint32 emi_ext_4;
    };
    uint32 emi_ext_4_addr;
    union
    {
        struct
        {
            uint32 reg_ven_intc_irq : 32;
        };
        uint32 irq_2;
    };
    uint32 irq_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_intc_irq_clr : 32;
        };
        uint32 irq_3;
    };
    uint32 irq_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_intc_irq_force : 32;
        };
        uint32 irq_4;
    };
    uint32 irq_4_addr;
    union
    {
        struct
        {
            uint32 reg_ven_intc_irq_mask : 32;
        };
        uint32 irq_5;
    };
    uint32 irq_5_addr;
    union
    {
        struct
        {
            uint32 reg_ven_frm_watch_dog_en : 1;
            uint32 watch_dog_0_rsvd_2 : 3;
            uint32 reg_ven_blk_watch_dog_en : 1;
            uint32 watch_dog_0_rsvd_4 : 3;
            uint32 reg_ven_rsv_watch_dog_en : 1;
            uint32 watch_dog_0_rsvd_6 : 3;
            uint32 reg_ven_watch_dog_clr : 1;
            uint32 watch_dog_0_rsvd_8 : 19;
        };
        uint32 watch_dog_0;
    };
    uint32 watch_dog_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_frm_watch_dog_per : 16;
            uint32 reg_ven_blk_watch_dog_per : 16;
        };
        uint32 watch_dog_1;
    };
    uint32 watch_dog_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_watch_dog_src_0 : 32;
        };
        uint32 watch_dog_2;
    };
    uint32 watch_dog_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_watch_dog_src_1 : 32;
        };
        uint32 watch_dog_3;
    };
    uint32 watch_dog_3_addr;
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
            uint32 reg_ven_rsv_dump0_start_addr : 32;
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
            uint32 reg_ven_rsv_dump0_buf_len_m1 : 4;
            uint32 reg_ven_rsv_dump1_buf_len_m1 : 4;
            uint32 reg_ven_rsv_dump2_buf_len_m1 : 4;
            uint32 reg_ven_rsv_dump3_buf_len_m1 : 4;
            uint32 reg_ven_rsv_dump0_clr : 1;
            uint32 reg_ven_rsv_dump1_clr : 1;
            uint32 reg_ven_rsv_dump2_clr : 1;
            uint32 reg_ven_rsv_dump3_clr : 1;
            uint32 reg_ven_rsv_dump_reset : 1;
            uint32 rsv_dump_4_rsvd_10 : 11;
        };
        uint32 rsv_dump_4;
    };
    uint32 rsv_dump_4_addr;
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
            uint32 reg_ven_firmware_w_en : 1;
            uint32 firmware_0_rsvd_2 : 3;
            uint32 reg_ven_firmware_r_en : 1;
            uint32 firmware_0_rsvd_4 : 27;
        };
        uint32 firmware_0;
    };
    uint32 firmware_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_firmware_offset : 16;
            uint32 reg_ven_firmware_base : 4;
            uint32 firmware_1_rsvd_3 : 12;
        };
        uint32 firmware_1;
    };
    uint32 firmware_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_firmware_wdata : 32;
        };
        uint32 firmware_2;
    };
    uint32 firmware_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_firmware_rdata : 32;
        };
        uint32 firmware_3;
    };
    uint32 firmware_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_coeff_cdf_q_ctx : 2;
            uint32 cdf_ld_0_rsvd_2 : 2;
            uint32 reg_ven_cdf_load_crc_chk_en : 1;
            uint32 reg_ven_tmv_hevc_load_mode : 1;
            uint32 cdf_ld_0_rsvd_5 : 26;
        };
        uint32 cdf_ld_0;
    };
    uint32 cdf_ld_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_cdf_load_start_addr : 32;
        };
        uint32 cdf_ld_1;
    };
    uint32 cdf_ld_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_cdf_dump_start_addr : 32;
        };
        uint32 cdf_dp_0;
    };
    uint32 cdf_dp_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bs_imi_buf_len_min1 : 12;
            uint32 bs_imi_0_rsvd_2 : 4;
            uint32 reg_ven_bs_imi_start_addr : 16;
        };
        uint32 bs_imi_0;
    };
    uint32 bs_imi_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_lf_imi_0_buf_len_min1 : 11;
            uint32 lf_lbuf_0_rsvd_2 : 5;
            uint32 reg_ven_lf_imi_0_start_addr : 16;
        };
        uint32 lf_lbuf_0;
    };
    uint32 lf_lbuf_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_lf_imi_1_buf_len_min1 : 11;
            uint32 lf_lbuf_1_rsvd_2 : 5;
            uint32 reg_ven_lf_imi_1_start_addr : 16;
        };
        uint32 lf_lbuf_1;
    };
    uint32 lf_lbuf_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_lf_imi_2_buf_len_min1 : 11;
            uint32 lf_lbuf_2_rsvd_2 : 5;
            uint32 reg_ven_lf_imi_2_start_addr : 16;
        };
        uint32 lf_lbuf_2;
    };
    uint32 lf_lbuf_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_lf_imi_3_buf_len_min1 : 12;
            uint32 lf_lbuf_3_rsvd_2 : 4;
            uint32 reg_ven_lf_imi_3_start_addr : 16;
        };
        uint32 lf_lbuf_3;
    };
    uint32 lf_lbuf_3_addr;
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
            uint32 reg_ven_sse_load_len_min1 : 16;
            uint32 reg_ven_sse_load_en : 1;
            uint32 sse_buf_1_rsvd_3 : 15;
        };
        uint32 sse_buf_1;
    };
    uint32 sse_buf_1_addr;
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
            uint32 reg_ven_gop_dump_start_addr : 32;
        };
        uint32 gop_buf_1;
    };
    uint32 gop_buf_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_gop_dump_en : 1;
            uint32 reg_ven_gop_load_en : 1;
            uint32 gop_buf_2_rsvd_3 : 2;
            uint32 reg_ven_gop_dump_len_min1 : 12;
            uint32 reg_ven_gop_load_len_min1 : 12;
            uint32 gop_buf_2_rsvd_6 : 4;
        };
        uint32 gop_buf_2;
    };
    uint32 gop_buf_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_lf_imi_4_buf_len_min1 : 9;
            uint32 lf_lbuf_4_rsvd_2 : 7;
            uint32 reg_ven_lf_imi_4_start_addr : 16;
        };
        uint32 lf_lbuf_4;
    };
    uint32 lf_lbuf_4_addr;
    union
    {
        struct
        {
            uint32 reg_ven_lf_imi_5_buf_len_min1 : 10;
            uint32 lf_lbuf_5_rsvd_2 : 6;
            uint32 reg_ven_lf_imi_5_start_addr : 16;
        };
        uint32 lf_lbuf_5;
    };
    uint32 lf_lbuf_5_addr;
    union
    {
        struct
        {
            uint32 reg_ven_blk_sad_dump_len_min1 : 10;
            uint32 reg_ven_blk_sad_dump_en : 1;
            uint32 reg_ven_sad_w_en : 1;
            uint32 reg_ven_sad_r_en : 1;
            uint32 reg_ven_rec_mode_0 : 1;
            uint32 reg_ven_rec_mode_1 : 1;
            uint32 sad_buf_0_rsvd_7 : 17;
        };
        uint32 sad_buf_0;
    };
    uint32 sad_buf_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_sad_r_ring_start : 32;
        };
        uint32 sad_buf_1;
    };
    uint32 sad_buf_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_sad_r_ring_end : 32;
        };
        uint32 sad_buf_2;
    };
    uint32 sad_buf_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_sad_w_ring_start : 32;
        };
        uint32 sad_buf_3;
    };
    uint32 sad_buf_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_sad_w_ring_end : 32;
        };
        uint32 sad_buf_4;
    };
    uint32 sad_buf_4_addr;
    union
    {
        struct
        {
            uint32 reg_ven_sad_r_start_addr : 32;
        };
        uint32 sad_buf_5;
    };
    uint32 sad_buf_5_addr;
    union
    {
        struct
        {
            uint32 reg_ven_sad_buf_6 : 32;
        };
        uint32 sad_buf_6;
    };
    uint32 sad_buf_6_addr;
    union
    {
        struct
        {
            uint32 reg_ven_sad_w_start_addr : 32;
        };
        uint32 sad_buf_7;
    };
    uint32 sad_buf_7_addr;
    union
    {
        struct
        {
            uint32 reg_ven_sad_buf_8 : 32;
        };
        uint32 sad_buf_8;
    };
    uint32 sad_buf_8_addr;
    union
    {
        struct
        {
            uint32 reg_ven_blk_sad_dump_start_addr : 32;
        };
        uint32 sad_buf_9;
    };
    uint32 sad_buf_9_addr;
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
            uint32 reg_ven_debug_adr : 16;
            uint32 reg_ven_bsp_init_crc_set : 1;
            uint32 dbg_0_rsvd_3 : 3;
            uint32 reg_ven_bsp_init_crc : 12;
        };
        uint32 dbg_0;
    };
    uint32 dbg_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_debug_dat : 32;
        };
        uint32 dbg_1;
    };
    uint32 dbg_1_addr;
    union
    {
        struct
        {
            uint32 ro_ven_ctrl_cs_ctrl : 3;
            uint32 dbg_2_rsvd_2 : 1;
            uint32 ro_ven_ctrl_pla_pc : 12;
            uint32 dbg_2_rsvd_4 : 16;
        };
        uint32 dbg_2;
    };
    uint32 dbg_2_addr;
    union
    {
        struct
        {
            uint32 ro_ven_bsp_buf_full : 1;
            uint32 dbg_8_rsvd_2 : 31;
        };
        uint32 dbg_8;
    };
    uint32 dbg_8_addr;
    union
    {
        struct
        {
            uint32 ro_ven_bsp_bit_cnt : 32;
        };
        uint32 dbg_9;
    };
    uint32 dbg_9_addr;
    union
    {
        struct
        {
            uint32 ro_ven_bsp_blk_cnt : 32;
        };
        uint32 dbg_10;
    };
    uint32 dbg_10_addr;
    union
    {
        struct
        {
            uint32 reg_ven_avc_rdo_crc : 12;
            uint32 dbg_11_rsvd_2 : 4;
            uint32 reg_ven_rdo_pu8_crc : 12;
            uint32 dbg_11_rsvd_4 : 4;
        };
        uint32 dbg_11;
    };
    uint32 dbg_11_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rdo_pu16_crc : 12;
            uint32 dbg_12_rsvd_2 : 4;
            uint32 reg_ven_rdo_pu32_crc : 12;
            uint32 dbg_12_rsvd_4 : 4;
        };
        uint32 dbg_12;
    };
    uint32 dbg_12_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rec_y_head_crc : 12;
            uint32 dbg_13_rsvd_2 : 4;
            uint32 reg_ven_rec_y_body_crc : 12;
            uint32 dbg_13_rsvd_4 : 4;
        };
        uint32 dbg_13;
    };
    uint32 dbg_13_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rec_c_head_crc : 12;
            uint32 dbg_14_rsvd_2 : 4;
            uint32 reg_ven_rec_c_body_crc : 12;
            uint32 dbg_14_rsvd_4 : 4;
        };
        uint32 dbg_14;
    };
    uint32 dbg_14_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bsp_crc : 12;
            uint32 reg_ven_rec_fbc_head_err : 1;
            uint32 dbg_15_rsvd_3 : 3;
            uint32 reg_ven_bs_offline_err : 1;
            uint32 dbg_15_rsvd_5 : 3;
            uint32 reg_ven_bs_offline_buf_full : 1;
            uint32 dbg_15_rsvd_7 : 3;
            uint32 reg_ven_bs_offline_timeout : 1;
            uint32 dbg_15_rsvd_9 : 3;
            uint32 reg_ven_cinv_wfull_err : 1;
            uint32 dbg_15_rsvd_11 : 3;
        };
        uint32 dbg_15;
    };
    uint32 dbg_15_addr;
    union
    {
        struct
        {
            uint32 ro_ven_bs_offline_imi_wdat_cnt : 32;
        };
        uint32 dbg_23;
    };
    uint32 dbg_23_addr;
    union
    {
        struct
        {
            uint32 ro_ven_bs_offline_emi_wdat_cnt : 32;
        };
        uint32 dbg_24;
    };
    uint32 dbg_24_addr;
    union
    {
        struct
        {
            uint32 reg_ven_frame_run_time : 32;
        };
        uint32 dbg_25;
    };
    uint32 dbg_25_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr1 : 32;
        };
        uint32 rsv_db_gpr1;
    };
    uint32 rsv_db_gpr1_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr2 : 32;
        };
        uint32 rsv_db_gpr2;
    };
    uint32 rsv_db_gpr2_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr3 : 32;
        };
        uint32 rsv_db_gpr3;
    };
    uint32 rsv_db_gpr3_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr4 : 32;
        };
        uint32 rsv_db_gpr4;
    };
    uint32 rsv_db_gpr4_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr5 : 32;
        };
        uint32 rsv_db_gpr5;
    };
    uint32 rsv_db_gpr5_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr6 : 32;
        };
        uint32 rsv_db_gpr6;
    };
    uint32 rsv_db_gpr6_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr7 : 32;
        };
        uint32 rsv_db_gpr7;
    };
    uint32 rsv_db_gpr7_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr8 : 32;
        };
        uint32 rsv_db_gpr8;
    };
    uint32 rsv_db_gpr8_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr9 : 32;
        };
        uint32 rsv_db_gpr9;
    };
    uint32 rsv_db_gpr9_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr10 : 32;
        };
        uint32 rsv_db_gpr10;
    };
    uint32 rsv_db_gpr10_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr11 : 32;
        };
        uint32 rsv_db_gpr11;
    };
    uint32 rsv_db_gpr11_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr12 : 32;
        };
        uint32 rsv_db_gpr12;
    };
    uint32 rsv_db_gpr12_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr13 : 32;
        };
        uint32 rsv_db_gpr13;
    };
    uint32 rsv_db_gpr13_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr14 : 32;
        };
        uint32 rsv_db_gpr14;
    };
    uint32 rsv_db_gpr14_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr15 : 32;
        };
        uint32 rsv_db_gpr15;
    };
    uint32 rsv_db_gpr15_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr16 : 32;
        };
        uint32 rsv_db_gpr16;
    };
    uint32 rsv_db_gpr16_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr17 : 32;
        };
        uint32 rsv_db_gpr17;
    };
    uint32 rsv_db_gpr17_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr18 : 32;
        };
        uint32 rsv_db_gpr18;
    };
    uint32 rsv_db_gpr18_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr19 : 32;
        };
        uint32 rsv_db_gpr19;
    };
    uint32 rsv_db_gpr19_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr20 : 32;
        };
        uint32 rsv_db_gpr20;
    };
    uint32 rsv_db_gpr20_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr21 : 32;
        };
        uint32 rsv_db_gpr21;
    };
    uint32 rsv_db_gpr21_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr22 : 32;
        };
        uint32 rsv_db_gpr22;
    };
    uint32 rsv_db_gpr22_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr23 : 32;
        };
        uint32 rsv_db_gpr23;
    };
    uint32 rsv_db_gpr23_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr24 : 32;
        };
        uint32 rsv_db_gpr24;
    };
    uint32 rsv_db_gpr24_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr25 : 32;
        };
        uint32 rsv_db_gpr25;
    };
    uint32 rsv_db_gpr25_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr26 : 32;
        };
        uint32 rsv_db_gpr26;
    };
    uint32 rsv_db_gpr26_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr27 : 32;
        };
        uint32 rsv_db_gpr27;
    };
    uint32 rsv_db_gpr27_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr28 : 32;
        };
        uint32 rsv_db_gpr28;
    };
    uint32 rsv_db_gpr28_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr29 : 32;
        };
        uint32 rsv_db_gpr29;
    };
    uint32 rsv_db_gpr29_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr30 : 32;
        };
        uint32 rsv_db_gpr30;
    };
    uint32 rsv_db_gpr30_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_gpr31 : 32;
        };
        uint32 rsv_db_gpr31;
    };
    uint32 rsv_db_gpr31_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_mstatus : 32;
        };
        uint32 rsv_db_csr_0;
    };
    uint32 rsv_db_csr_0_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_mie : 32;
        };
        uint32 rsv_db_csr_1;
    };
    uint32 rsv_db_csr_1_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_mtvec : 32;
        };
        uint32 rsv_db_csr_2;
    };
    uint32 rsv_db_csr_2_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_mscratch : 32;
        };
        uint32 rsv_db_csr_3;
    };
    uint32 rsv_db_csr_3_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_mepc : 32;
        };
        uint32 rsv_db_csr_4;
    };
    uint32 rsv_db_csr_4_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_mcause : 32;
        };
        uint32 rsv_db_csr_5;
    };
    uint32 rsv_db_csr_5_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_mtval : 32;
        };
        uint32 rsv_db_csr_6;
    };
    uint32 rsv_db_csr_6_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_mip : 32;
        };
        uint32 rsv_db_csr_7;
    };
    uint32 rsv_db_csr_7_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_mcycle : 32;
        };
        uint32 rsv_db_csr_8;
    };
    uint32 rsv_db_csr_8_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_mcycleh : 32;
        };
        uint32 rsv_db_csr_9;
    };
    uint32 rsv_db_csr_9_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_minstret : 32;
        };
        uint32 rsv_db_csr_10;
    };
    uint32 rsv_db_csr_10_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_minstreth : 32;
        };
        uint32 rsv_db_csr_11;
    };
    uint32 rsv_db_csr_11_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_commit_instr1_pc : 32;
        };
        uint32 rsv_db_bus_0;
    };
    uint32 rsv_db_bus_0_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_lsu_state : 32;
        };
        uint32 rsv_db_bus_1;
    };
    uint32 rsv_db_bus_1_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_issue_state : 32;
        };
        uint32 rsv_db_bus_2;
    };
    uint32 rsv_db_bus_2_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_control_state : 32;
        };
        uint32 rsv_db_bus_3;
    };
    uint32 rsv_db_bus_3_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_latest_target_addr : 32;
        };
        uint32 rsv_db_bus_4;
    };
    uint32 rsv_db_bus_4_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_current_commit_pc : 32;
        };
        uint32 rsv_db_bus_5;
    };
    uint32 rsv_db_bus_5_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_db_tcm_state : 4;
            uint32 ro_riscv_db_commit_ack : 2;
            uint32 rsv_db_bus_6_rsvd_3 : 26;
        };
        uint32 rsv_db_bus_6;
    };
    uint32 rsv_db_bus_6_addr;
    union
    {
        struct
        {
            uint32 ro_riscv_trigger_id : 8;
            uint32 rsv_db_bus_7_rsvd_2 : 24;
        };
        uint32 rsv_db_bus_7;
    };
    uint32 rsv_db_bus_7_addr;
    union
    {
        struct
        {
            uint32 reg_ven_dump_flush_period : 8;
            uint32 reg_ven_ref_flush_period : 8;
            uint32 flush_period_0_rsvd_3 : 16;
        };
        uint32 flush_period_0;
    };
    uint32 flush_period_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ref_emi0_r_len : 8;
            uint32 reg_ven_ref_emi1_r_len : 8;
            uint32 burst_len_0_rsvd_3 : 16;
        };
        uint32 burst_len_0;
    };
    uint32 burst_len_0_addr;
    union
    {
        struct
        {
            uint32 reg_venc_sw_rsv_pre_reset : 1;
            uint32 rsv_ctrl_0_rsvd_2 : 3;
            uint32 reg_venc_sw_rsv_trig_rsv : 1;
            uint32 rsv_ctrl_0_rsvd_4 : 3;
            uint32 reg_venc_sw_rsv_trig_rsv_id : 8;
            uint32 reg_venc_sw_rsv_busy : 1;
            uint32 rsv_ctrl_0_rsvd_7 : 15;
        };
        uint32 rsv_ctrl_0;
    };
    uint32 rsv_ctrl_0_addr;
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
            uint32 reg_ven_cmdq_irq : 32;
        };
        uint32 cmdq_irq_0;
    };
    uint32 cmdq_irq_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_cmdq_irq_clr : 32;
        };
        uint32 cmdq_irq_1;
    };
    uint32 cmdq_irq_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_cmdq_irq_force : 32;
        };
        uint32 cmdq_irq_2;
    };
    uint32 cmdq_irq_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_cmdq_irq_mask : 32;
        };
        uint32 cmdq_irq_3;
    };
    uint32 cmdq_irq_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ref_buf_ext_0 : 32;
        };
        uint32 ref_buf_ext_0;
    };
    uint32 ref_buf_ext_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ref_y_ring_size : 24;
            uint32 ref_buf_ext_1_rsvd_2 : 8;
        };
        uint32 ref_buf_ext_1;
    };
    uint32 ref_buf_ext_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ref_c_ring_size : 24;
            uint32 ref_buf_ext_2_rsvd_2 : 8;
        };
        uint32 ref_buf_ext_2;
    };
    uint32 ref_buf_ext_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ref_buf_ext_3 : 32;
        };
        uint32 ref_buf_ext_3;
    };
    uint32 ref_buf_ext_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_trace_en : 1;
            uint32 reg_ven_trace_dmpdbus_en : 1;
            uint32 reg_ven_trace_burst_len : 5;
            uint32 reg_ven_trace_flag_event_drop : 1;
            uint32 reg_ven_trace_flag_clr : 1;
            uint32 trace_0_rsvd_6 : 23;
        };
        uint32 trace_0;
    };
    uint32 trace_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_trace_ba_ring_start : 32;
        };
        uint32 trace_1;
    };
    uint32 trace_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_trace_ba_start_addr : 32;
        };
        uint32 trace_2;
    };
    uint32 trace_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_trace_ba_ring_end : 32;
        };
        uint32 trace_3;
    };
    uint32 trace_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_trace_dmpdbus_ba_ring_start : 32;
        };
        uint32 trace_4;
    };
    uint32 trace_4_addr;
    union
    {
        struct
        {
            uint32 reg_ven_trace_dmpdbus_ba_start_addr : 32;
        };
        uint32 trace_5;
    };
    uint32 trace_5_addr;
    union
    {
        struct
        {
            uint32 reg_ven_trace_dmpdbus_ba_ring_end : 32;
        };
        uint32 trace_6;
    };
    uint32 trace_6_addr;
    union
    {
        struct
        {
            uint32 reg_ven_trace_event_en_lo : 32;
        };
        uint32 trace_7;
    };
    uint32 trace_7_addr;
    union
    {
        struct
        {
            uint32 reg_ven_trace_event_en_hi : 32;
        };
        uint32 trace_8;
    };
    uint32 trace_8_addr;
    union
    {
        struct
        {
            uint32 reg_ven1_reserved_0_sw : 32;
        };
        uint32 reserved_0_sw;
    };
    uint32 reserved_0_sw_addr;
    union
    {
        struct
        {
            uint32 reg_ven1_reserved_1_sw : 32;
        };
        uint32 reserved_1_sw;
    };
    uint32 reserved_1_sw_addr;
    union
    {
        struct
        {
            uint32 reg_ven1_reserved_2_sw : 32;
        };
        uint32 reserved_2_sw;
    };
    uint32 reserved_2_sw_addr;
    union
    {
        struct
        {
            uint32 reg_ven1_reserved_3_sw : 32;
        };
        uint32 reserved_3_sw;
    };
    uint32 reserved_3_sw_addr;
};

typedef struct _reg_reg_ven1_ reg_reg_ven1;

#endif
