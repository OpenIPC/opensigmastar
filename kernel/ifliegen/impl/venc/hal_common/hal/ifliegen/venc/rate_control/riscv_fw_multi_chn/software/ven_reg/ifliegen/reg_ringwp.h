#ifndef _REG_RINGWP_H_
#define _REG_RINGWP_H_

typedef struct _reg_reg_ringwp_ reg_reg_ringwp;

#include "mhve_def.h"

struct _reg_reg_ringwp_
{
    union
    {
        struct
        {
            uint32 reg_ven_imi_lpc_en : 1;
            uint32 reg_ven_imi_lpc_limit : 7;
            uint32 imi0_rsvd_3 : 24;
        };
        uint32 imi0;
    };
    uint32 imi0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_imi_dbgbus : 32;
        };
        uint32 imi_debug0;
    };
    uint32 imi_debug0_addr;
    union
    {
        struct
        {
            uint32 reg_imi_bus_cmd_debug : 32;
        };
        uint32 imi_debug1;
    };
    uint32 imi_debug1_addr;
    union
    {
        struct
        {
            uint32 reg_imi_cmd_ost_cnt : 16;
            uint32 reg_imi_wd_ost_cnt : 9;
            uint32 imi_debug2_rsvd_3 : 7;
        };
        uint32 imi_debug2;
    };
    uint32 imi_debug2_addr;
    union
    {
        struct
        {
            uint32 imi_reserved0_used : 32;
        };
        uint32 imi_reserved0;
    };
    uint32 imi_reserved0_addr;
    union
    {
        struct
        {
            uint32 imi_reserved1_used : 32;
        };
        uint32 imi_reserved1;
    };
    uint32 imi_reserved1_addr;
    union
    {
        struct
        {
            uint32 reg_high_crc_rid_chn0 : 4;
            uint32 reg_high_crc_en_chn0 : 1;
            uint32 gp0_rsvd_3 : 3;
            uint32 reg_high_crc_data_chn0 : 12;
            uint32 gp0_rsvd_5 : 12;
        };
        uint32 gp0;
    };
    uint32 gp0_addr;
    union
    {
        struct
        {
            uint32 reg_clk_xiu_goff : 1;
            uint32 reg_ven_bist_dis : 16;
            uint32 reg_sram_sd_en : 5;
            uint32 gp1_rsvd_4 : 10;
        };
        uint32 gp1;
    };
    uint32 gp1_addr;
    union
    {
        struct
        {
            uint32 reg_enc_int_polarity : 8;
            uint32 reg_enc_int_rst_irq : 8;
            uint32 reg_enc_int_force_irq : 8;
            uint32 reg_enc_int_mask_irq : 8;
        };
        uint32 gp2;
    };
    uint32 gp2_addr;
    union
    {
        struct
        {
            uint32 reg_enc_test_sel : 15;
            uint32 reg_enc_test_en : 1;
            uint32 reg_enc_int_edge : 8;
            uint32 gp3_rsvd_4 : 8;
        };
        uint32 gp3;
    };
    uint32 gp3_addr;
    union
    {
        struct
        {
            uint32 reg_enc_int_status : 8;
            uint32 gp_debug0_rsvd_2 : 24;
        };
        uint32 gp_debug0;
    };
    uint32 gp_debug0_addr;
    union
    {
        struct
        {
            uint32 reg_abort_debug : 32;
        };
        uint32 gp_debug1;
    };
    uint32 gp_debug1_addr;
    union
    {
        struct
        {
            uint32 reg_abort_ost_cnt : 32;
        };
        uint32 gp_debug2;
    };
    uint32 gp_debug2_addr;
    union
    {
        struct
        {
            uint32 reg_abort_high_wd_ost_cnt : 9;
            uint32 gp_debug3_rsvd_2 : 7;
            uint32 reg_abort_normal_wd_ost_cnt : 9;
            uint32 gp_debug3_rsvd_4 : 7;
        };
        uint32 gp_debug3;
    };
    uint32 gp_debug3_addr;
    union
    {
        struct
        {
            uint32 reg_bist_fail_0 : 32;
        };
        uint32 bistfail_debug0;
    };
    uint32 bistfail_debug0_addr;
    union
    {
        struct
        {
            uint32 reg_bist_fail_1 : 32;
        };
        uint32 bistfail_debug1;
    };
    uint32 bistfail_debug1_addr;
    union
    {
        struct
        {
            uint32 reg_bist_fail_2 : 32;
        };
        uint32 bistfail_debug2;
    };
    uint32 bistfail_debug2_addr;
    union
    {
        struct
        {
            uint32 reg_bist_fail_3 : 32;
        };
        uint32 bistfail_debug3;
    };
    uint32 bistfail_debug3_addr;
    union
    {
        struct
        {
            uint32 reg_bist_fail_4 : 32;
        };
        uint32 bistfail_debug4;
    };
    uint32 bistfail_debug4_addr;
    union
    {
        struct
        {
            uint32 reg_bist_fail_5 : 32;
        };
        uint32 bistfail_debug5;
    };
    uint32 bistfail_debug5_addr;
    union
    {
        struct
        {
            uint32 reg_bist_fail_6 : 32;
        };
        uint32 bistfail_debug6;
    };
    uint32 bistfail_debug6_addr;
    union
    {
        struct
        {
            uint32 reg_bist_fail_7 : 32;
        };
        uint32 bistfail_debug7;
    };
    uint32 bistfail_debug7_addr;
    union
    {
        struct
        {
            uint32 reg_bist_fail_8 : 32;
        };
        uint32 bistfail_debug8;
    };
    uint32 bistfail_debug8_addr;
    union
    {
        struct
        {
            uint32 reg_bist_fail_9 : 32;
        };
        uint32 bistfail_debug9;
    };
    uint32 bistfail_debug9_addr;
    union
    {
        struct
        {
            uint32 reg_bist_fail_10 : 16;
            uint32 bistfail_debug10_rsvd_2 : 16;
        };
        uint32 bistfail_debug10;
    };
    uint32 bistfail_debug10_addr;
    union
    {
        struct
        {
            uint32 reg_high_crc_rid_chn1 : 4;
            uint32 reg_high_crc_en_chn1 : 1;
            uint32 gp4_rsvd_3 : 3;
            uint32 reg_high_crc_data_chn1 : 12;
            uint32 gp4_rsvd_5 : 12;
        };
        uint32 gp4;
    };
    uint32 gp4_addr;
    union
    {
        struct
        {
            uint32 reg_high_crc_rid_chn2 : 4;
            uint32 reg_high_crc_en_chn2 : 1;
            uint32 gp5_rsvd_3 : 3;
            uint32 reg_high_crc_data_chn2 : 12;
            uint32 gp5_rsvd_5 : 12;
        };
        uint32 gp5;
    };
    uint32 gp5_addr;
    union
    {
        struct
        {
            uint32 gp_reserved2_used : 32;
        };
        uint32 gp_reserved2;
    };
    uint32 gp_reserved2_addr;
    union
    {
        struct
        {
            uint32 gp_reserved3_used : 32;
        };
        uint32 gp_reserved3;
    };
    uint32 gp_reserved3_addr;
    union
    {
        struct
        {
            uint32 gp_reserved4_used : 32;
        };
        uint32 gp_reserved4;
    };
    uint32 gp_reserved4_addr;
    union
    {
        struct
        {
            uint32 gp_reserved5_used : 32;
        };
        uint32 gp_reserved5;
    };
    uint32 gp_reserved5_addr;
    union
    {
        struct
        {
            uint32 gp_reserved6_used : 32;
        };
        uint32 gp_reserved6;
    };
    uint32 gp_reserved6_addr;
    union
    {
        struct
        {
            uint32 reg_ring_dyn_gate_en : 1;
            uint32 reg_ven_block_scl_en : 1;
            uint32 reg_ring_entry_mode : 1;
            uint32 sc_ring0_rsvd_4 : 29;
        };
        uint32 sc_ring0;
    };
    uint32 sc_ring0_addr;
    union
    {
        struct
        {
            uint32 reg_header_csafety : 12;
            uint32 sc_ring1_rsvd_2 : 4;
            uint32 reg_header_ysafety : 12;
            uint32 sc_ring1_rsvd_4 : 4;
        };
        uint32 sc_ring1;
    };
    uint32 sc_ring1_addr;
    union
    {
        struct
        {
            uint32 reg_payload_csafety : 12;
            uint32 sc_ring2_rsvd_2 : 4;
            uint32 reg_payload_ysafety : 12;
            uint32 sc_ring2_rsvd_4 : 4;
        };
        uint32 sc_ring2;
    };
    uint32 sc_ring2_addr;
    union
    {
        struct
        {
            uint32 reg_ring_entry_sel : 2;
            uint32 reg_entry_curr_r_idx : 2;
            uint32 reg_overflow_chk_en : 1;
            uint32 reg_overflow_chk_rst : 1;
            uint32 reg_wdma_cnt_trig : 1;
            uint32 reg_wdma_cnt_done_clr : 1;
            uint32 reg_ini_diff_sel : 2;
            uint32 reg_dma_curr_read_sel : 2;
            uint32 reg_ring_bus_dbg_pulse : 1;
            uint32 reg_ring_bus_dbg_cnt : 4;
            uint32 reg_ring_bus_dbg_en : 1;
            uint32 sc_ring3_rsvd_12 : 14;
        };
        uint32 sc_ring3;
    };
    uint32 sc_ring3_addr;
    union
    {
        struct
        {
            uint32 reg_ro_wdma_chn_idx : 8;
            uint32 reg_ro_wdma_frame_idx : 8;
            uint32 reg_ro_wdma_lcnt : 16;
        };
        uint32 ring_sw_check0;
    };
    uint32 ring_sw_check0_addr;
    union
    {
        struct
        {
            uint32 reg_ro_wdma_y_start : 32;
        };
        uint32 ring_sw_check1;
    };
    uint32 ring_sw_check1_addr;
    union
    {
        struct
        {
            uint32 reg_ro_wdma_y_size : 24;
            uint32 reg_ro_entry_curr_w_idx : 2;
            uint32 reg_ro_wdma_status : 2;
            uint32 ring_sw_check2_rsvd_4 : 4;
        };
        uint32 ring_sw_check2;
    };
    uint32 ring_sw_check2_addr;
    union
    {
        struct
        {
            uint32 reg_ro_wdma_c_start : 32;
        };
        uint32 ring_sw_check3;
    };
    uint32 ring_sw_check3_addr;
    union
    {
        struct
        {
            uint32 reg_ro_wdma_c_size : 24;
            uint32 reg_ro_overflow_status : 4;
            uint32 reg_ro_overflow_busy : 1;
            uint32 reg_wdma_cnt_done : 1;
            uint32 reg_ro_same_frame : 1;
            uint32 ring_sw_check4_rsvd_6 : 1;
        };
        uint32 ring_sw_check4;
    };
    uint32 ring_sw_check4_addr;
    union
    {
        struct
        {
            uint32 reg_ro_wdma_header_y_start : 32;
        };
        uint32 ring_sw_check5;
    };
    uint32 ring_sw_check5_addr;
    union
    {
        struct
        {
            uint32 reg_ro_wdma_header_y_size : 20;
            uint32 ring_sw_check6_rsvd_2 : 12;
        };
        uint32 ring_sw_check6;
    };
    uint32 ring_sw_check6_addr;
    union
    {
        struct
        {
            uint32 reg_ro_wdma_header_c_start : 32;
        };
        uint32 ring_sw_check7;
    };
    uint32 ring_sw_check7_addr;
    union
    {
        struct
        {
            uint32 reg_ro_wdma_header_c_size : 20;
            uint32 ring_sw_check8_rsvd_2 : 12;
        };
        uint32 ring_sw_check8;
    };
    uint32 ring_sw_check8_addr;
    union
    {
        struct
        {
            uint32 reg_ro_wdma_curr_addr_y : 32;
        };
        uint32 ring_debug0;
    };
    uint32 ring_debug0_addr;
    union
    {
        struct
        {
            uint32 reg_ro_rdma_curr_addr_y : 32;
        };
        uint32 ring_debug1;
    };
    uint32 ring_debug1_addr;
    union
    {
        struct
        {
            uint32 reg_ro_wdma_curr_addr_c : 32;
        };
        uint32 ring_debug2;
    };
    uint32 ring_debug2_addr;
    union
    {
        struct
        {
            uint32 reg_ro_rdma_curr_addr_c : 32;
        };
        uint32 ring_debug3;
    };
    uint32 ring_debug3_addr;
    union
    {
        struct
        {
            uint32 reg_ro_dma_ini_diff : 32;
        };
        uint32 ring_debug4;
    };
    uint32 ring_debug4_addr;
    union
    {
        struct
        {
            uint32 reg_ro_ovchk_dbg : 16;
            uint32 ring_debug5_rsvd_2 : 16;
        };
        uint32 ring_debug5;
    };
    uint32 ring_debug5_addr;
    union
    {
        struct
        {
            uint32 reg_ro_overflow_dbg_0 : 32;
        };
        uint32 ring_debug6;
    };
    uint32 ring_debug6_addr;
    union
    {
        struct
        {
            uint32 reg_ro_overflow_dbg_1 : 32;
        };
        uint32 ring_debug7;
    };
    uint32 ring_debug7_addr;
    union
    {
        struct
        {
            uint32 reg_ro_overflow_dbg_2 : 32;
        };
        uint32 ring_debug8;
    };
    uint32 ring_debug8_addr;
    union
    {
        struct
        {
            uint32 reg_ro_overflow_dbg_3 : 32;
        };
        uint32 ring_debug9;
    };
    uint32 ring_debug9_addr;
    union
    {
        struct
        {
            uint32 reg_ro_overflow_dbg_4 : 32;
        };
        uint32 ring_debug10;
    };
    uint32 ring_debug10_addr;
    union
    {
        struct
        {
            uint32 reg_ven_block_scl_watch_dog_cnt : 32;
        };
        uint32 ring_watch_dog0;
    };
    uint32 ring_watch_dog0_addr;
    union
    {
        struct
        {
            uint32 reg_ven_block_scl_force_pass_internal_stat : 1;
            uint32 ring_watch_dog1_rsvd_2 : 3;
            uint32 reg_ven_block_scl_force_pass_internal_clr : 1;
            uint32 reg_ven_block_scl_watch_dog_en : 1;
            uint32 reg_ven_block_scl_force_pass : 1;
            uint32 ring_watch_dog1_rsvd_6 : 25;
        };
        uint32 ring_watch_dog1;
    };
    uint32 ring_watch_dog1_addr;
    union
    {
        struct
        {
            uint32 reg_ro_ring_ori_bus_dbg0 : 32;
        };
        uint32 ring_ori_bus_debug0;
    };
    uint32 ring_ori_bus_debug0_addr;
    union
    {
        struct
        {
            uint32 reg_ro_ring_ori_bus_dbg1 : 32;
        };
        uint32 ring_ori_bus_debug1;
    };
    uint32 ring_ori_bus_debug1_addr;
    union
    {
        struct
        {
            uint32 reg_ro_ring_ori_bus_dbg2 : 32;
        };
        uint32 ring_ori_bus_debug2;
    };
    uint32 ring_ori_bus_debug2_addr;
    union
    {
        struct
        {
            uint32 reg_ro_ring_ori_bus_dbg3 : 32;
        };
        uint32 ring_ori_bus_debug3;
    };
    uint32 ring_ori_bus_debug3_addr;
    union
    {
        struct
        {
            uint32 reg_ro_ring_ori_bus_dbg4 : 32;
        };
        uint32 ring_ori_bus_debug4;
    };
    uint32 ring_ori_bus_debug4_addr;
    union
    {
        struct
        {
            uint32 reg_ro_ring_ori_bus_dbg5 : 32;
        };
        uint32 ring_ori_bus_debug5;
    };
    uint32 ring_ori_bus_debug5_addr;
    union
    {
        struct
        {
            uint32 reg_ro_ring_ori_bus_dbg6 : 32;
        };
        uint32 ring_ori_bus_debug6;
    };
    uint32 ring_ori_bus_debug6_addr;
    union
    {
        struct
        {
            uint32 reg_ro_ring_ori_bus_dbg7 : 32;
        };
        uint32 ring_ori_bus_debug7;
    };
    uint32 ring_ori_bus_debug7_addr;
    union
    {
        struct
        {
            uint32 reg_ro_wdma_device_idx : 14;
            uint32 ring_sw_check9_rsvd_2 : 18;
        };
        uint32 ring_sw_check9;
    };
    uint32 ring_sw_check9_addr;
    union
    {
        struct
        {
            uint32 reg_ro_ring_ori_dbg0 : 32;
        };
        uint32 ring_ori_debug0;
    };
    uint32 ring_ori_debug0_addr;
};

typedef struct _reg_reg_ringwp_ reg_reg_ringwp;

#endif
