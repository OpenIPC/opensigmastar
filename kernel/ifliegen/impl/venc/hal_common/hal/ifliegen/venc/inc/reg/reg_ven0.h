#ifndef _REG_VEN0_H_
#define _REG_VEN0_H_

typedef struct _reg_reg_ven0_ reg_reg_ven0;

#include "mhve_def.h"

struct _reg_reg_ven0_
{
    union
    {
        struct
        {
            uint32 reg_ven_reserved_0 : 32;
        };
        uint32 reserved_0;
    };
    uint32 reserved_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_reserved_1 : 32;
        };
        uint32 reserved_1;
    };
    uint32 reserved_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_reserved_2 : 32;
        };
        uint32 reserved_2;
    };
    uint32 reserved_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_reserved_3 : 32;
        };
        uint32 reserved_3;
    };
    uint32 reserved_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_reserved_4 : 32;
        };
        uint32 reserved_4;
    };
    uint32 reserved_4_addr;
    union
    {
        struct
        {
            uint32 reg_ven_reserved_5 : 32;
        };
        uint32 reserved_5;
    };
    uint32 reserved_5_addr;
    union
    {
        struct
        {
            uint32 reg_ven_reserved_6 : 32;
        };
        uint32 reserved_6;
    };
    uint32 reserved_6_addr;
    union
    {
        struct
        {
            uint32 reg_ven_reserved_7 : 32;
        };
        uint32 reserved_7;
    };
    uint32 reserved_7_addr;
    union
    {
        struct
        {
            uint32 reg_ven_reserved_8 : 32;
        };
        uint32 reserved_8;
    };
    uint32 reserved_8_addr;
    union
    {
        struct
        {
            uint32 reg_ven_reserved_9 : 32;
        };
        uint32 reserved_9;
    };
    uint32 reserved_9_addr;
    union
    {
        struct
        {
            uint32 reg_ven_reserved_10 : 32;
        };
        uint32 reserved_10;
    };
    uint32 reserved_10_addr;
    union
    {
        struct
        {
            uint32 reg_ven_reserved_11 : 32;
        };
        uint32 reserved_11;
    };
    uint32 reserved_11_addr;
    union
    {
        struct
        {
            uint32 reg_ven_reserved_12 : 32;
        };
        uint32 reserved_12;
    };
    uint32 reserved_12_addr;
    union
    {
        struct
        {
            uint32 reg_ven_reserved_13 : 32;
        };
        uint32 reserved_13;
    };
    uint32 reserved_13_addr;
    union
    {
        struct
        {
            uint32 reg_ven_reserved_14 : 32;
        };
        uint32 reserved_14;
    };
    uint32 reserved_14_addr;
    union
    {
        struct
        {
            uint32 reg_ven_reserved_15 : 32;
        };
        uint32 reserved_15;
    };
    uint32 reserved_15_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rsv_boot_addr : 32;
        };
        uint32 rsv_boot_addr;
    };
    uint32 rsv_boot_addr_addr;
    union
    {
        struct
        {
            uint32 reg_ven_frame_start : 1;
            uint32 reg_ven_frame_done : 1;
            uint32 reg_ven_frame_abort : 1;
            uint32 reg_ven_frame_abort_done : 1;
            uint32 reg_ven_sw_reset : 1;
            uint32 reg_ven_rsv_reset : 1;
            uint32 reg_ven_rsv_dump_reset : 1;
            uint32 reg_ven_mtx_reset : 1;
            uint32 reg_ven_ctrl_id : 4;
            uint32 start_ctrl_0_rsvd_10 : 20;
        };
        uint32 start_ctrl_0;
    };
    uint32 start_ctrl_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_group_abort_id : 8;
            uint32 reg_ven_group_id : 8;
            uint32 reg_ven_is_fix_penalty : 1;
            uint32 reg_ven_is_fix_qp : 1;
            uint32 reg_ven_frm_watch_dog_en : 1;
            uint32 reg_ven_blk_watch_dog_en : 1;
            uint32 reg_ven_rsv_watch_dog_en : 1;
            uint32 reg_ven_watch_dog_clr : 1;
            uint32 ctrl_0_rsvd_9 : 10;
        };
        uint32 ctrl_0;
    };
    uint32 ctrl_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_loop0_cnt : 16;
            uint32 reg_ven_loop1_cnt : 16;
        };
        uint32 ctrl_9;
    };
    uint32 ctrl_9_addr;
    union
    {
        struct
        {
            uint32 reg_ven_clk_set_0 : 32;
        };
        uint32 clk_set_0;
    };
    uint32 clk_set_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_clk_set_1 : 32;
        };
        uint32 clk_set_1;
    };
    uint32 clk_set_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_pme_clk_force_on : 2;
            uint32 reg_ven_me_clk_force_on : 3;
            uint32 reg_ven_intra_clk_force_on : 1;
            uint32 reg_ven_mc_clk_force_on : 1;
            uint32 reg_ven_dump_clk_force_on : 2;
            uint32 reg_ven_bs_clk_force_on : 16;
            uint32 reg_ven_lf_clk_force_on : 4;
            uint32 reg_ven_load_clk_force_on : 1;
            uint32 reg_ven_ref_rp_clk_force_on : 1;
            uint32 reg_ven_deflicker_clk_force_on : 1;
        };
        uint32 clk_force_on_0;
    };
    uint32 clk_force_on_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_md_clk_force_on : 12;
            uint32 reg_ven_ctrl_clk_force_on : 6;
            uint32 reg_ven_pmbr_clk_force_on : 3;
            uint32 reg_ven_emi_dump_clk_force_on : 11;
        };
        uint32 clk_force_on_1;
    };
    uint32 clk_force_on_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_debug_clk_force_on : 1;
            uint32 clk_force_on_2_rsvd_2 : 29;
            uint32 reg_ven_mcg_mode : 2;
        };
        uint32 clk_force_on_2;
    };
    uint32 clk_force_on_2_addr;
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
            uint32 reg_ven_firmware_offset : 16;
            uint32 reg_ven_firmware_base : 4;
            uint32 reg_ven_firmware_w_en : 1;
            uint32 reg_ven_firmware_r_en : 1;
            uint32 reg_ven_riscv_header_en : 1;
            uint32 reg_ven_wft_trig : 1;
            uint32 ro_ven_wft_flag : 1;
            uint32 firmware_0_rsvd_8 : 7;
        };
        uint32 firmware_0;
    };
    uint32 firmware_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_firmware_wdata : 32;
        };
        uint32 firmware_1;
    };
    uint32 firmware_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_firmware_rdata : 32;
        };
        uint32 firmware_2;
    };
    uint32 firmware_2_addr;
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
            uint32 reg_ven_inst_init_adr : 32;
        };
        uint32 inst_init_0;
    };
    uint32 inst_init_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_inst_init_len_min1 : 16;
            uint32 reg_ven_inst_init_en : 1;
            uint32 reg_ven_frame_initial_mode : 1;
            uint32 reg_ven_reg_group_init_en : 1;
            uint32 inst_init_1_rsvd_5 : 2;
            uint32 reg_ven_init_burst_len_min1 : 5;
            uint32 inst_init_1_rsvd_7 : 6;
        };
        uint32 inst_init_1;
    };
    uint32 inst_init_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_itcm_init_adr : 32;
        };
        uint32 itcm_init_0;
    };
    uint32 itcm_init_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_itcm_init_len_min1 : 16;
            uint32 reg_ven_itcm_init_en : 1;
            uint32 itcm_init_1_rsvd_3 : 15;
        };
        uint32 itcm_init_1;
    };
    uint32 itcm_init_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_dtcm0_init_emi_adr : 32;
        };
        uint32 dtcm0_init_0;
    };
    uint32 dtcm0_init_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_dtcm0_init_mem_adr : 32;
        };
        uint32 dtcm0_init_1;
    };
    uint32 dtcm0_init_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_dtcm0_init_len_min1 : 16;
            uint32 reg_ven_dtcm0_init_en : 1;
            uint32 reg_ven_dtcm0_init_step : 15;
        };
        uint32 dtcm0_init_2;
    };
    uint32 dtcm0_init_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_reg_group_init_adr : 32;
        };
        uint32 reg_init_0;
    };
    uint32 reg_init_0_addr;
    union
    {
        struct
        {
            uint32 reg_init_4_rsvd_1 : 16;
            uint32 reg_ven_reg_group_init_len_min1 : 16;
        };
        uint32 reg_init_4;
    };
    uint32 reg_init_4_addr;
    union
    {
        struct
        {
            uint32 reg_ven_toprsv_irq : 32;
        };
        uint32 toprsv_irq_0;
    };
    uint32 toprsv_irq_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_toprsv_irq_clr : 32;
        };
        uint32 toprsv_irq_1;
    };
    uint32 toprsv_irq_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_toprsv_irq_force : 32;
        };
        uint32 toprsv_irq_2;
    };
    uint32 toprsv_irq_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_toprsv_irq_mask : 32;
        };
        uint32 toprsv_irq_3;
    };
    uint32 toprsv_irq_3_addr;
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
            uint32 reg_ven_bs_emi_1_start_adr : 32;
        };
        uint32 bs_1;
    };
    uint32 bs_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bs_emi_1_buf_len_min1 : 16;
            uint32 reg_ven_bs_emi_w_burst_len_min1 : 4;
            uint32 reg_ven_bs_emi_r_burst_len_min1 : 5;
            uint32 reg_ven_bs_emi_1_buf_en : 1;
            uint32 bs_2_rsvd_5 : 6;
        };
        uint32 bs_2;
    };
    uint32 bs_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bs_max_arb_block_cnt : 16;
            uint32 reg_ven_bs_arb_max_dat_num : 16;
        };
        uint32 bs_3;
    };
    uint32 bs_3_addr;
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
            uint32 reg_ven_rsv_dump0_buf_len_m1 : 4;
            uint32 reg_ven_rsv_dump0_clr : 1;
            uint32 rsv_dump_1_rsvd_3 : 27;
        };
        uint32 rsv_dump_1;
    };
    uint32 rsv_dump_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_emi_rdcmd_continue_num : 8;
            uint32 reg_ven_emi_rdcmd_continue_mode : 2;
            uint32 reg_ven_emi_rdcmd_continue_en : 1;
            uint32 reg_ven_emi_rdcmd_ost_set : 5;
            uint32 reg_ven_emi_rdcmd_len_set : 3;
            uint32 reg_ven_emi_rdcmd_wait_thre : 2;
            uint32 reg_ven_emi_rdcmd_wait_en : 1;
            uint32 reg_ven_emi_ddr_page_type : 4;
            uint32 emi_rd_set_rsvd_9 : 6;
        };
        uint32 emi_rd_set;
    };
    uint32 emi_rd_set_addr;
    union
    {
        struct
        {
            uint32 reg_ven_emi_wrcmd_continue_num : 8;
            uint32 reg_ven_emi_wrcmd_continue_mode : 2;
            uint32 reg_ven_emi_wrcmd_continue_en : 1;
            uint32 reg_ven_emi_wrcmd_ost_set : 5;
            uint32 reg_ven_emi_wrcmd_len_set : 3;
            uint32 emi_wr_set_rsvd_6 : 13;
        };
        uint32 emi_wr_set;
    };
    uint32 emi_wr_set_addr;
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
            uint32 reg_ven_imi_rd_addr_min : 32;
        };
        uint32 imi_pro_addr_0;
    };
    uint32 imi_pro_addr_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_imi_rd_addr_max : 32;
        };
        uint32 imi_pro_addr_1;
    };
    uint32 imi_pro_addr_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_imi_wr_addr_min : 32;
        };
        uint32 imi_pro_addr_2;
    };
    uint32 imi_pro_addr_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_imi_wr_addr_max : 32;
        };
        uint32 imi_pro_addr_3;
    };
    uint32 imi_pro_addr_3_addr;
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
            uint32 reg_ven_cur_payload_r_burst_mode : 3;
            uint32 reg_ven_ref_payload_r_burst_mode : 3;
            uint32 reg_ven_cur_header_r_burst_mode : 3;
            uint32 reg_ven_ref_header_r_burst_mode : 3;
            uint32 reg_ven_cur_payload_r_cmd : 2;
            uint32 reg_ven_ref_payload_r_cmd : 2;
            uint32 reg_ven_cur_header_r_cmd : 2;
            uint32 reg_ven_ref_header_r_cmd : 2;
            uint32 reg_ven_load_qos : 4;
            uint32 reg_ven_ref_flush_period : 8;
        };
        uint32 load_0;
    };
    uint32 load_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_load_timeout_cnt : 14;
            uint32 reg_ven_load_timeout_en : 1;
            uint32 load_3_rsvd_3 : 17;
        };
        uint32 load_3;
    };
    uint32 load_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_lbuf_switch_step : 3;
            uint32 reg_ven_scdnc_lbuf_switch_step : 3;
            uint32 reg_ven_scdny_lbuf_switch_step : 3;
            uint32 lbuf_0_rsvd_4 : 23;
        };
        uint32 lbuf_0;
    };
    uint32 lbuf_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_scdn_c_cmd_num_min1 : 6;
            uint32 reg_ven_scdn_y_cmd_num_min1 : 7;
            uint32 reg_ven_scdn_y_burst_len : 3;
            uint32 reg_ven_scdn_c_pri : 4;
            uint32 reg_ven_scdn_y_pri : 4;
            uint32 reg_ven_scdn_c_burst_len : 3;
            uint32 reg_ven_emi_dump_scdn_hevc_pp_en : 1;
            uint32 reg_ven_emi_dump_force_qos_pri : 1;
            uint32 reg_ven_emi_dump_qos_en : 1;
            uint32 reg_ven_sdump_burst_len : 2;
        };
        uint32 emi_dump_0;
    };
    uint32 emi_dump_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_ec_cmd_num_min1 : 4;
            uint32 reg_ven_ec_burst_len : 4;
            uint32 reg_ven_pme_cmd_num_min1 : 4;
            uint32 reg_ven_pme_burst_len : 4;
            uint32 emi_dump_1_rsvd_5 : 1;
            uint32 reg_ven_sad_cmd_num_min1 : 1;
            uint32 reg_ven_sad_burst_len : 2;
            uint32 reg_ven_ec_pri : 4;
            uint32 reg_ven_sad_pri : 4;
            uint32 reg_ven_pme_pri : 4;
        };
        uint32 emi_dump_1;
    };
    uint32 emi_dump_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_lf_head_cmd_num_min1 : 2;
            uint32 reg_ven_lf_head_burst_len : 3;
            uint32 reg_ven_lf_body_cmd_num_min1 : 4;
            uint32 reg_ven_lf_body_burst_len : 5;
            uint32 reg_ven_lf_pri : 4;
            uint32 reg_ven_bs_burst_len : 2;
            uint32 reg_ven_emi_dump_qos_step : 12;
        };
        uint32 emi_dump_2;
    };
    uint32 emi_dump_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_pme_flush_period : 16;
            uint32 reg_ven_blk_cmd_num_min1 : 1;
            uint32 reg_ven_blk_burst_len : 1;
            uint32 reg_ven_blk_tmv_cmd_num_min1 : 2;
            uint32 reg_ven_blk_tmv_burst_len : 2;
            uint32 reg_ven_rsv_cmd_num_min1 : 1;
            uint32 reg_ven_rsv_burst_len : 1;
            uint32 reg_ven_blk_pri : 4;
            uint32 reg_ven_rsv_pri : 4;
        };
        uint32 emi_dump_3;
    };
    uint32 emi_dump_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_dump_flush_period : 16;
            uint32 reg_ven_rsv_flush_period : 16;
        };
        uint32 emi_dump_4;
    };
    uint32 emi_dump_4_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bs_flush_period : 16;
            uint32 reg_ven_lf_flush_period : 16;
        };
        uint32 emi_dump_5;
    };
    uint32 emi_dump_5_addr;
    union
    {
        struct
        {
            uint32 reg_ven_scdn_c_flush_period : 16;
            uint32 reg_ven_scdn_y_flush_period : 16;
        };
        uint32 emi_dump_6;
    };
    uint32 emi_dump_6_addr;
    union
    {
        struct
        {
            uint32 reg_ven_emi_dump_qos_count_target : 12;
            uint32 reg_ven_sdump_cmd_num_min1 : 2;
            uint32 reg_ven_bs_cmd_num_min1 : 2;
            uint32 reg_ven_sad_flush_period : 16;
        };
        uint32 emi_dump_7;
    };
    uint32 emi_dump_7_addr;
    union
    {
        struct
        {
            uint32 reg_ven_emi_dump_ost_num_min1 : 5;
            uint32 reg_ven_sdump_pri : 4;
            uint32 reg_ven_bs_pri : 4;
            uint32 reg_ven_lbuf_pri : 4;
            uint32 reg_ven_lbuf_burst_len : 3;
            uint32 reg_ven_lbuf_cmd_num_min1 : 2;
            uint32 emi_dump_8_rsvd_7 : 10;
        };
        uint32 emi_dump_8;
    };
    uint32 emi_dump_8_addr;
    union
    {
        struct
        {
            uint32 reg_ven_sdump_flush_period : 16;
            uint32 reg_ven_ec_flush_period : 16;
        };
        uint32 emi_dump_9;
    };
    uint32 emi_dump_9_addr;
    union
    {
        struct
        {
            uint32 reg_ven_lbuf_flush_period : 16;
            uint32 emi_dump_10_rsvd_2 : 16;
        };
        uint32 emi_dump_10;
    };
    uint32 emi_dump_10_addr;
    union
    {
        struct
        {
            uint32 reg_ven_gds_0_start_addr : 32;
        };
        uint32 gds_0;
    };
    uint32 gds_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_gds_0_end_addr : 32;
        };
        uint32 gds_1;
    };
    uint32 gds_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_gds_1_start_addr : 32;
        };
        uint32 gds_2;
    };
    uint32 gds_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_gds_1_end_addr : 32;
        };
        uint32 gds_3;
    };
    uint32 gds_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_gds_2_start_addr : 32;
        };
        uint32 gds_4;
    };
    uint32 gds_4_addr;
    union
    {
        struct
        {
            uint32 reg_ven_gds_2_end_addr : 32;
        };
        uint32 gds_5;
    };
    uint32 gds_5_addr;
    union
    {
        struct
        {
            uint32 reg_ven_emi_rdcmd_arb_continue_num : 8;
            uint32 reg_ven_emi_rdcmd_arb_qos_type : 2;
            uint32 reg_ven_emi_rdcmd_arb_continue_mode : 2;
            uint32 reg_ven_emi_rdcmd_arb_continue_en : 1;
            uint32 gds_6_rsvd_5 : 3;
            uint32 reg_ven_tmvld_r_flush_period : 8;
            uint32 reg_ven_bs_r_flush_period : 8;
        };
        uint32 gds_6;
    };
    uint32 gds_6_addr;
    union
    {
        struct
        {
            uint32 reg_ven_emi_rdcmd_abb_qos_margin : 32;
        };
        uint32 gds_7;
    };
    uint32 gds_7_addr;
    union
    {
        struct
        {
            uint32 reg_ven_gds_3_start_addr : 32;
        };
        uint32 gds_8;
    };
    uint32 gds_8_addr;
    union
    {
        struct
        {
            uint32 reg_ven_gds_3_end_addr : 32;
        };
        uint32 gds_9;
    };
    uint32 gds_9_addr;
    union
    {
        struct
        {
            uint32 reg_ven_gds_3_sram_reboot_set : 4;
            uint32 reg_ven_gds_2_sram_reboot_set : 4;
            uint32 reg_ven_gds_1_sram_reboot_set : 4;
            uint32 reg_ven_gds_0_sram_reboot_set : 4;
            uint32 reg_ven_tmv_r_burst_len : 8;
            uint32 reg_ven_bs_r_burst_len : 8;
        };
        uint32 gds_10;
    };
    uint32 gds_10_addr;
    union
    {
        struct
        {
            uint32 reg_ven_wp_dump_ring_start : 32;
        };
        uint32 wp_dbg_0;
    };
    uint32 wp_dbg_0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_wp_dump_ring_end : 32;
        };
        uint32 wp_dbg_1;
    };
    uint32 wp_dbg_1_addr;
    union
    {
        struct
        {
            uint32 reg_ven_wp_dump_start_addr : 32;
        };
        uint32 wp_dbg_2;
    };
    uint32 wp_dbg_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_wp_dump_last_addr : 32;
        };
        uint32 wp_dbg_3;
    };
    uint32 wp_dbg_3_addr;
    union
    {
        struct
        {
            uint32 reg_ven_debug_adr : 16;
            uint32 reg_ven_wp_dump_en : 1;
            uint32 reg_ven_trace_chnswch_sample_period_m1 : 8;
            uint32 dbg_0_rsvd_4 : 7;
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
            uint32 ro_ven_ctrl_pla_pc : 12;
            uint32 dbg_2_rsvd_3 : 17;
        };
        uint32 dbg_2;
    };
    uint32 dbg_2_addr;
    union
    {
        struct
        {
            uint32 reg_ven_bs_offline_err : 1;
            uint32 reg_ven_bs_offline_buf_full : 1;
            uint32 reg_ven_bs_offline_timeout : 1;
            uint32 reg_wp_afifo_overrun_flag : 1;
            uint32 dbg_3_rsvd_5 : 28;
        };
        uint32 dbg_3;
    };
    uint32 dbg_3_addr;
    union
    {
        struct
        {
            uint32 ro_ven_bs_offline_imi_wdat_cnt : 32;
        };
        uint32 dbg_5;
    };
    uint32 dbg_5_addr;
    union
    {
        struct
        {
            uint32 ro_ven_bs_offline_emi_wdat_cnt : 32;
        };
        uint32 dbg_6;
    };
    uint32 dbg_6_addr;
    union
    {
        struct
        {
            uint32 reg_ven_frame_run_time : 32;
        };
        uint32 dbg_7;
    };
    uint32 dbg_7_addr;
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
            uint32 ro_riscv_trigger_id : 8;
            uint32 ro_riscv_db_tcm_state : 4;
            uint32 ro_riscv_db_commit_ack : 2;
            uint32 rsv_db_bus_6_rsvd_4 : 18;
        };
        uint32 rsv_db_bus_6;
    };
    uint32 rsv_db_bus_6_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rec_y_body_crc : 12;
            uint32 reg_ven_rec_y_head_crc : 12;
            uint32 rec_y_crc_rsvd_3 : 8;
        };
        uint32 rec_y_crc;
    };
    uint32 rec_y_crc_addr;
    union
    {
        struct
        {
            uint32 reg_ven_rec_c_body_crc : 12;
            uint32 reg_ven_rec_c_head_crc : 12;
            uint32 rec_c_crc_rsvd_3 : 8;
        };
        uint32 rec_c_crc;
    };
    uint32 rec_c_crc_addr;
    union
    {
        struct
        {
            uint32 reg_ven0_reserved_0_sw : 32;
        };
        uint32 reserved_0_sw;
    };
    uint32 reserved_0_sw_addr;
    union
    {
        struct
        {
            uint32 reg_ven0_reserved_1_sw : 32;
        };
        uint32 reserved_1_sw;
    };
    uint32 reserved_1_sw_addr;
    union
    {
        struct
        {
            uint32 reg_ven0_reserved_2_sw : 32;
        };
        uint32 reserved_2_sw;
    };
    uint32 reserved_2_sw_addr;
    union
    {
        struct
        {
            uint32 reg_ven0_reserved_3_sw : 32;
        };
        uint32 reserved_3_sw;
    };
    uint32 reserved_3_sw_addr;
};

typedef struct _reg_reg_ven0_ reg_reg_ven0;

#endif
