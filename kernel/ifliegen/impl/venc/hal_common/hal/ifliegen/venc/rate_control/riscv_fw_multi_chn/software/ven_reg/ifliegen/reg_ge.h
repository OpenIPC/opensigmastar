#ifndef _REG_GE_H_
#define _REG_GE_H_

typedef struct _reg_reg_ge_ reg_reg_ge;

#include "mhve_def.h"

struct _reg_reg_ge_
{
    union
    {
        struct
        {
            uint32 ge_reserved0_used : 32;
        };
        uint32 ge_reserved0;
    };
    uint32 ge_reserved0_addr;
    union
    {
        struct
        {
            uint32 ge_reserved1_used : 32;
        };
        uint32 ge_reserved1;
    };
    uint32 ge_reserved1_addr;
    union
    {
        struct
        {
            uint32 ge_reserved2_used : 32;
        };
        uint32 ge_reserved2;
    };
    uint32 ge_reserved2_addr;
    union
    {
        struct
        {
            uint32 ge_reserved3_used : 32;
        };
        uint32 ge_reserved3;
    };
    uint32 ge_reserved3_addr;
    union
    {
        struct
        {
            uint32 reg_ff_cover_num : 8;
            uint32 reg_min_max_en : 1;
            uint32 reg_ff_cover_xy_loadmem : 1;
            uint32 reg_ff_cover_gate_en : 1;
            uint32 reg_ff_cover_en : 1;
            uint32 ff_cover0_rsvd_6 : 20;
        };
        uint32 ff_cover0;
    };
    uint32 ff_cover0_addr;
    union
    {
        struct
        {
            uint32 reg_ff_cover_xy_base : 32;
        };
        uint32 ff_cover1;
    };
    uint32 ff_cover1_addr;
    union
    {
        struct
        {
            uint32 reg_ff_cover_xy_start : 32;
        };
        uint32 ff_cover2;
    };
    uint32 ff_cover2_addr;
    union
    {
        struct
        {
            uint32 reg_ff_cover_xy_end : 32;
        };
        uint32 ff_cover3;
    };
    uint32 ff_cover3_addr;
    union
    {
        struct
        {
            uint32 reg_ff_cover_xy_top : 32;
        };
        uint32 ff_cover4;
    };
    uint32 ff_cover4_addr;
    union
    {
        struct
        {
            uint32 reg_ff_cover_xy_left : 32;
        };
        uint32 ff_cover5;
    };
    uint32 ff_cover5_addr;
    union
    {
        struct
        {
            uint32 reg_ff_cover_xy_right : 32;
        };
        uint32 ff_cover6;
    };
    uint32 ff_cover6_addr;
    union
    {
        struct
        {
            uint32 reg_ff_cover_xy_down : 32;
        };
        uint32 ff_cover7;
    };
    uint32 ff_cover7_addr;
    union
    {
        struct
        {
            uint32 reg_ff_cover_rot_h_sin : 32;
        };
        uint32 ff_cover8;
    };
    uint32 ff_cover8_addr;
    union
    {
        struct
        {
            uint32 reg_ff_cover_rot_h_cos : 32;
        };
        uint32 ff_cover9;
    };
    uint32 ff_cover9_addr;
    union
    {
        struct
        {
            uint32 reg_border_color_idx : 4;
            uint32 reg_ff_width : 4;
            uint32 reg_ff_cover_type : 1;
            uint32 reg_ff_cover_xy_re_sel : 2;
            uint32 reg_ff_cover_xy_re : 1;
            uint32 reg_ff_cover_xy_we : 1;
            uint32 reg_ff_cover_xy_adr : 8;
            uint32 ff_cover10_rsvd_8 : 11;
        };
        uint32 ff_cover10;
    };
    uint32 ff_cover10_addr;
    union
    {
        struct
        {
            uint32 reg_border_color_00 : 24;
            uint32 ffcmos_com0_rsvd_2 : 8;
        };
        uint32 ffcmos_com0;
    };
    uint32 ffcmos_com0_addr;
    union
    {
        struct
        {
            uint32 reg_border_color_01 : 24;
            uint32 ffcmos_com1_rsvd_2 : 8;
        };
        uint32 ffcmos_com1;
    };
    uint32 ffcmos_com1_addr;
    union
    {
        struct
        {
            uint32 reg_border_color_02 : 24;
            uint32 ffcmos_com2_rsvd_2 : 8;
        };
        uint32 ffcmos_com2;
    };
    uint32 ffcmos_com2_addr;
    union
    {
        struct
        {
            uint32 reg_border_color_03 : 24;
            uint32 ffcmos_com3_rsvd_2 : 8;
        };
        uint32 ffcmos_com3;
    };
    uint32 ffcmos_com3_addr;
    union
    {
        struct
        {
            uint32 reg_border_color_04 : 24;
            uint32 ffcmos_com4_rsvd_2 : 8;
        };
        uint32 ffcmos_com4;
    };
    uint32 ffcmos_com4_addr;
    union
    {
        struct
        {
            uint32 reg_border_color_05 : 24;
            uint32 ffcmos_com5_rsvd_2 : 8;
        };
        uint32 ffcmos_com5;
    };
    uint32 ffcmos_com5_addr;
    union
    {
        struct
        {
            uint32 reg_border_color_06 : 24;
            uint32 ffcmos_com6_rsvd_2 : 8;
        };
        uint32 ffcmos_com6;
    };
    uint32 ffcmos_com6_addr;
    union
    {
        struct
        {
            uint32 reg_border_color_07 : 24;
            uint32 ffcmos_com7_rsvd_2 : 8;
        };
        uint32 ffcmos_com7;
    };
    uint32 ffcmos_com7_addr;
    union
    {
        struct
        {
            uint32 reg_border_color_08 : 24;
            uint32 ffcmos_com8_rsvd_2 : 8;
        };
        uint32 ffcmos_com8;
    };
    uint32 ffcmos_com8_addr;
    union
    {
        struct
        {
            uint32 reg_border_color_09 : 24;
            uint32 ffcmos_com9_rsvd_2 : 8;
        };
        uint32 ffcmos_com9;
    };
    uint32 ffcmos_com9_addr;
    union
    {
        struct
        {
            uint32 reg_border_color_10 : 24;
            uint32 ffcmos_com10_rsvd_2 : 8;
        };
        uint32 ffcmos_com10;
    };
    uint32 ffcmos_com10_addr;
    union
    {
        struct
        {
            uint32 reg_border_color_11 : 24;
            uint32 ffcmos_com11_rsvd_2 : 8;
        };
        uint32 ffcmos_com11;
    };
    uint32 ffcmos_com11_addr;
    union
    {
        struct
        {
            uint32 reg_border_color_12 : 24;
            uint32 ffcmos_com12_rsvd_2 : 8;
        };
        uint32 ffcmos_com12;
    };
    uint32 ffcmos_com12_addr;
    union
    {
        struct
        {
            uint32 reg_border_color_13 : 24;
            uint32 ffcmos_com13_rsvd_2 : 8;
        };
        uint32 ffcmos_com13;
    };
    uint32 ffcmos_com13_addr;
    union
    {
        struct
        {
            uint32 reg_border_color_14 : 24;
            uint32 ffcmos_com14_rsvd_2 : 8;
        };
        uint32 ffcmos_com14;
    };
    uint32 ffcmos_com14_addr;
    union
    {
        struct
        {
            uint32 reg_border_color_15 : 24;
            uint32 ffcmos_com15_rsvd_2 : 8;
        };
        uint32 ffcmos_com15;
    };
    uint32 ffcmos_com15_addr;
    union
    {
        struct
        {
            uint32 reg_ff_cover_debug_1 : 16;
            uint32 reg_ff_cover_debug_0 : 16;
        };
        uint32 ff_cover_debug0;
    };
    uint32 ff_cover_debug0_addr;
    union
    {
        struct
        {
            uint32 reg_ff_cover_debug_3 : 16;
            uint32 reg_ff_cover_debug_2 : 16;
        };
        uint32 ff_cover_debug1;
    };
    uint32 ff_cover_debug1_addr;
    union
    {
        struct
        {
            uint32 reg_ff_cover_debug_5 : 16;
            uint32 reg_ff_cover_debug_4 : 16;
        };
        uint32 ff_cover_debug2;
    };
    uint32 ff_cover_debug2_addr;
    union
    {
        struct
        {
            uint32 reg_ff_cover_debug_6 : 16;
            uint32 ff_cover_debug3_rsvd_2 : 16;
        };
        uint32 ff_cover_debug3;
    };
    uint32 ff_cover_debug3_addr;
    union
    {
        struct
        {
            uint32 reg_ff_cover_debug_7 : 32;
        };
        uint32 ff_cover_debug4;
    };
    uint32 ff_cover_debug4_addr;
    union
    {
        struct
        {
            uint32 reg_mosaic_tile_mask_en : 1;
            uint32 reg_mosaic_number : 8;
            uint32 reg_mosaic_blk_size : 3;
            uint32 reg_mosaic_xy_loadmem : 1;
            uint32 reg_mosaic_gate_en : 1;
            uint32 reg_mosaic_en : 1;
            uint32 mosaic0_rsvd_7 : 17;
        };
        uint32 mosaic0;
    };
    uint32 mosaic0_addr;
    union
    {
        struct
        {
            uint32 reg_mosaic_xy_base : 32;
        };
        uint32 mosaic1;
    };
    uint32 mosaic1_addr;
    union
    {
        struct
        {
            uint32 reg_mosaic_xy_start : 32;
        };
        uint32 mosaic2;
    };
    uint32 mosaic2_addr;
    union
    {
        struct
        {
            uint32 reg_mosaic_xy_end : 32;
        };
        uint32 mosaic3;
    };
    uint32 mosaic3_addr;
    union
    {
        struct
        {
            uint32 reg_mosaic_xy_re_sel : 1;
            uint32 reg_mosaic_xy_re : 1;
            uint32 reg_mosaic_xy_we : 1;
            uint32 reg_mosaic_xy_adr : 8;
            uint32 mosaic4_rsvd_5 : 21;
        };
        uint32 mosaic4;
    };
    uint32 mosaic4_addr;
    union
    {
        struct
        {
            uint32 reg_mos_debug_1 : 16;
            uint32 reg_mos_debug_0 : 16;
        };
        uint32 mosaic_debug0;
    };
    uint32 mosaic_debug0_addr;
    union
    {
        struct
        {
            uint32 reg_mos_debug_3 : 16;
            uint32 reg_mos_debug_2 : 16;
        };
        uint32 mosaic_debug1;
    };
    uint32 mosaic_debug1_addr;
    union
    {
        struct
        {
            uint32 reg_mos_debug_5 : 16;
            uint32 reg_mos_debug_4 : 16;
        };
        uint32 mosaic_debug2;
    };
    uint32 mosaic_debug2_addr;
    union
    {
        struct
        {
            uint32 reg_mos_debug_7 : 16;
            uint32 reg_mos_debug_6 : 16;
        };
        uint32 mosaic_debug3;
    };
    uint32 mosaic_debug3_addr;
    union
    {
        struct
        {
            uint32 mosaic_reserved0_used : 32;
        };
        uint32 mosaic_reserved0;
    };
    uint32 mosaic_reserved0_addr;
    union
    {
        struct
        {
            uint32 mosaic_reserved1_used : 32;
        };
        uint32 mosaic_reserved1;
    };
    uint32 mosaic_reserved1_addr;
    union
    {
        struct
        {
            uint32 mosaic_reserved2_used : 32;
        };
        uint32 mosaic_reserved2;
    };
    uint32 mosaic_reserved2_addr;
    union
    {
        struct
        {
            uint32 reg_gop_psram_loadmem : 1;
            uint32 reg_gop_psram_clk_on : 1;
            uint32 reg_gclk_gop_on : 1;
            uint32 reg_gclk_miu_on : 1;
            uint32 reg_gop_debug_en : 1;
            uint32 reg_gop_debug_sel : 4;
            uint32 reg_gop_test_out_en : 1;
            uint32 reg_gop_frm_start_rst_en : 1;
            uint32 reg_gop_mcm_sideband_ctrl : 1;
            uint32 reg_gwin_rst : 1;
            uint32 gop_com0_rsvd_11 : 19;
        };
        uint32 gop_com0;
    };
    uint32 gop_com0_addr;
    union
    {
        struct
        {
            uint32 reg_gop_psram_base : 32;
        };
        uint32 gop_com1;
    };
    uint32 gop_com1_addr;
    union
    {
        struct
        {
            uint32 reg_gop_psram_wd : 32;
        };
        uint32 gop_palette0;
    };
    uint32 gop_palette0_addr;
    union
    {
        struct
        {
            uint32 reg_gop_psram_re : 1;
            uint32 reg_gop_psram_we : 1;
            uint32 reg_gop_psram_adr : 8;
            uint32 gop_palette1_rsvd_4 : 22;
        };
        uint32 gop_palette1;
    };
    uint32 gop_palette1_addr;
    union
    {
        struct
        {
            uint32 reg_gop_psram_rd : 32;
        };
        uint32 gop_palette2;
    };
    uint32 gop_palette2_addr;
    union
    {
        struct
        {
            uint32 reg_gwin7_pri : 3;
            uint32 reg_gwin7_en : 1;
            uint32 reg_gwin6_pri : 3;
            uint32 reg_gwin6_en : 1;
            uint32 reg_gwin5_pri : 3;
            uint32 reg_gwin5_en : 1;
            uint32 reg_gwin4_pri : 3;
            uint32 reg_gwin4_en : 1;
            uint32 reg_gwin3_pri : 3;
            uint32 reg_gwin3_en : 1;
            uint32 reg_gwin2_pri : 3;
            uint32 reg_gwin2_en : 1;
            uint32 reg_gwin1_pri : 3;
            uint32 reg_gwin1_en : 1;
            uint32 reg_gwin0_pri : 3;
            uint32 reg_gwin0_en : 1;
        };
        uint32 gop_scan0;
    };
    uint32 gop_scan0_addr;
    union
    {
        struct
        {
            uint32 reg_gwin0_hend : 16;
            uint32 reg_gwin0_hstr : 16;
        };
        uint32 gop_scan1;
    };
    uint32 gop_scan1_addr;
    union
    {
        struct
        {
            uint32 reg_gwin0_vend : 16;
            uint32 reg_gwin0_vstr : 16;
        };
        uint32 gop_scan2;
    };
    uint32 gop_scan2_addr;
    union
    {
        struct
        {
            uint32 reg_gwin1_hend : 16;
            uint32 reg_gwin1_hstr : 16;
        };
        uint32 gop_scan3;
    };
    uint32 gop_scan3_addr;
    union
    {
        struct
        {
            uint32 reg_gwin1_vend : 16;
            uint32 reg_gwin1_vstr : 16;
        };
        uint32 gop_scan4;
    };
    uint32 gop_scan4_addr;
    union
    {
        struct
        {
            uint32 reg_gwin2_hend : 16;
            uint32 reg_gwin2_hstr : 16;
        };
        uint32 gop_scan5;
    };
    uint32 gop_scan5_addr;
    union
    {
        struct
        {
            uint32 reg_gwin2_vend : 16;
            uint32 reg_gwin2_vstr : 16;
        };
        uint32 gop_scan6;
    };
    uint32 gop_scan6_addr;
    union
    {
        struct
        {
            uint32 reg_gwin3_hend : 16;
            uint32 reg_gwin3_hstr : 16;
        };
        uint32 gop_scan7;
    };
    uint32 gop_scan7_addr;
    union
    {
        struct
        {
            uint32 reg_gwin3_vend : 16;
            uint32 reg_gwin3_vstr : 16;
        };
        uint32 gop_scan8;
    };
    uint32 gop_scan8_addr;
    union
    {
        struct
        {
            uint32 reg_gwin4_hend : 16;
            uint32 reg_gwin4_hstr : 16;
        };
        uint32 gop_scan9;
    };
    uint32 gop_scan9_addr;
    union
    {
        struct
        {
            uint32 reg_gwin4_vend : 16;
            uint32 reg_gwin4_vstr : 16;
        };
        uint32 gop_scan10;
    };
    uint32 gop_scan10_addr;
    union
    {
        struct
        {
            uint32 reg_gwin5_hend : 16;
            uint32 reg_gwin5_hstr : 16;
        };
        uint32 gop_scan11;
    };
    uint32 gop_scan11_addr;
    union
    {
        struct
        {
            uint32 reg_gwin5_vend : 16;
            uint32 reg_gwin5_vstr : 16;
        };
        uint32 gop_scan12;
    };
    uint32 gop_scan12_addr;
    union
    {
        struct
        {
            uint32 reg_gwin6_hend : 16;
            uint32 reg_gwin6_hstr : 16;
        };
        uint32 gop_scan13;
    };
    uint32 gop_scan13_addr;
    union
    {
        struct
        {
            uint32 reg_gwin6_vend : 16;
            uint32 reg_gwin6_vstr : 16;
        };
        uint32 gop_scan14;
    };
    uint32 gop_scan14_addr;
    union
    {
        struct
        {
            uint32 reg_gwin7_hend : 16;
            uint32 reg_gwin7_hstr : 16;
        };
        uint32 gop_scan15;
    };
    uint32 gop_scan15_addr;
    union
    {
        struct
        {
            uint32 reg_gwin7_vend : 16;
            uint32 reg_gwin7_vstr : 16;
        };
        uint32 gop_scan16;
    };
    uint32 gop_scan16_addr;
    union
    {
        struct
        {
            uint32 reg_gop_miu_req_disable : 1;
            uint32 reg_gop_accurate_hi_tsh_en : 1;
            uint32 reg_gop_accurate_gw_hi_tsh : 8;
            uint32 reg_gop_dma_thd : 8;
            uint32 gop_rdma0_rsvd_5 : 14;
        };
        uint32 gop_rdma0;
    };
    uint32 gop_rdma0_addr;
    union
    {
        struct
        {
            uint32 reg_gwin0_dtype : 4;
            uint32 reg_gwin1_dtype : 4;
            uint32 reg_gwin2_dtype : 4;
            uint32 reg_gwin3_dtype : 4;
            uint32 reg_gwin4_dtype : 4;
            uint32 reg_gwin5_dtype : 4;
            uint32 reg_gwin6_dtype : 4;
            uint32 reg_gwin7_dtype : 4;
        };
        uint32 gop_rdma1;
    };
    uint32 gop_rdma1_addr;
    union
    {
        struct
        {
            uint32 reg_gop_dram_rblk0_str : 32;
        };
        uint32 gop_rdma2;
    };
    uint32 gop_rdma2_addr;
    union
    {
        struct
        {
            uint32 reg_gop_dram_rblk1_str : 32;
        };
        uint32 gop_rdma3;
    };
    uint32 gop_rdma3_addr;
    union
    {
        struct
        {
            uint32 reg_gop_dram_rblk2_str : 32;
        };
        uint32 gop_rdma4;
    };
    uint32 gop_rdma4_addr;
    union
    {
        struct
        {
            uint32 reg_gop_dram_rblk3_str : 32;
        };
        uint32 gop_rdma5;
    };
    uint32 gop_rdma5_addr;
    union
    {
        struct
        {
            uint32 reg_gop_dram_rblk4_str : 32;
        };
        uint32 gop_rdma6;
    };
    uint32 gop_rdma6_addr;
    union
    {
        struct
        {
            uint32 reg_gop_dram_rblk5_str : 32;
        };
        uint32 gop_rdma7;
    };
    uint32 gop_rdma7_addr;
    union
    {
        struct
        {
            uint32 reg_gop_dram_rblk6_str : 32;
        };
        uint32 gop_rdma8;
    };
    uint32 gop_rdma8_addr;
    union
    {
        struct
        {
            uint32 reg_gop_dram_rblk7_str : 32;
        };
        uint32 gop_rdma9;
    };
    uint32 gop_rdma9_addr;
    union
    {
        struct
        {
            uint32 reg_gop_rblk1_hsize : 15;
            uint32 gop_rdma10_rsvd_2 : 1;
            uint32 reg_gop_rblk0_hsize : 15;
            uint32 gop_rdma10_rsvd_4 : 1;
        };
        uint32 gop_rdma10;
    };
    uint32 gop_rdma10_addr;
    union
    {
        struct
        {
            uint32 reg_gop_rblk3_hsize : 15;
            uint32 gop_rdma11_rsvd_2 : 1;
            uint32 reg_gop_rblk2_hsize : 15;
            uint32 gop_rdma11_rsvd_4 : 1;
        };
        uint32 gop_rdma11;
    };
    uint32 gop_rdma11_addr;
    union
    {
        struct
        {
            uint32 reg_gop_rblk5_hsize : 15;
            uint32 gop_rdma12_rsvd_2 : 1;
            uint32 reg_gop_rblk4_hsize : 15;
            uint32 gop_rdma12_rsvd_4 : 1;
        };
        uint32 gop_rdma12;
    };
    uint32 gop_rdma12_addr;
    union
    {
        struct
        {
            uint32 reg_gop_rblk7_hsize : 15;
            uint32 gop_rdma13_rsvd_2 : 1;
            uint32 reg_gop_rblk6_hsize : 15;
            uint32 gop_rdma13_rsvd_4 : 1;
        };
        uint32 gop_rdma13;
    };
    uint32 gop_rdma13_addr;
    union
    {
        struct
        {
            uint32 reg_gwin1_alpha1 : 8;
            uint32 reg_gwin1_alpha0 : 8;
            uint32 reg_gwin0_alpha1 : 8;
            uint32 reg_gwin0_alpha0 : 8;
        };
        uint32 gop_cal_depack0;
    };
    uint32 gop_cal_depack0_addr;
    union
    {
        struct
        {
            uint32 reg_gwin3_alpha1 : 8;
            uint32 reg_gwin3_alpha0 : 8;
            uint32 reg_gwin2_alpha1 : 8;
            uint32 reg_gwin2_alpha0 : 8;
        };
        uint32 gop_cal_depack1;
    };
    uint32 gop_cal_depack1_addr;
    union
    {
        struct
        {
            uint32 reg_gwin5_alpha1 : 8;
            uint32 reg_gwin5_alpha0 : 8;
            uint32 reg_gwin4_alpha1 : 8;
            uint32 reg_gwin4_alpha0 : 8;
        };
        uint32 gop_cal_depack2;
    };
    uint32 gop_cal_depack2_addr;
    union
    {
        struct
        {
            uint32 reg_gwin7_alpha1 : 8;
            uint32 reg_gwin7_alpha0 : 8;
            uint32 reg_gwin6_alpha1 : 8;
            uint32 reg_gwin6_alpha0 : 8;
        };
        uint32 gop_cal_depack3;
    };
    uint32 gop_cal_depack3_addr;
    union
    {
        struct
        {
            uint32 reg_gwin3_psram_idx : 6;
            uint32 reg_gwin3_alpha_en : 1;
            uint32 gop_cal_depack4_rsvd_3 : 1;
            uint32 reg_gwin2_psram_idx : 6;
            uint32 reg_gwin2_alpha_en : 1;
            uint32 gop_cal_depack4_rsvd_6 : 1;
            uint32 reg_gwin1_psram_idx : 6;
            uint32 reg_gwin1_alpha_en : 1;
            uint32 gop_cal_depack4_rsvd_9 : 1;
            uint32 reg_gwin0_psram_idx : 6;
            uint32 reg_gwin0_alpha_en : 1;
            uint32 gop_cal_depack4_rsvd_12 : 1;
        };
        uint32 gop_cal_depack4;
    };
    uint32 gop_cal_depack4_addr;
    union
    {
        struct
        {
            uint32 reg_gwin7_psram_idx : 6;
            uint32 reg_gwin7_alpha_en : 1;
            uint32 gop_cal_depack5_rsvd_3 : 1;
            uint32 reg_gwin6_psram_idx : 6;
            uint32 reg_gwin6_alpha_en : 1;
            uint32 gop_cal_depack5_rsvd_6 : 1;
            uint32 reg_gwin5_psram_idx : 6;
            uint32 reg_gwin5_alpha_en : 1;
            uint32 gop_cal_depack5_rsvd_9 : 1;
            uint32 reg_gwin4_psram_idx : 6;
            uint32 reg_gwin4_alpha_en : 1;
            uint32 gop_cal_depack5_rsvd_12 : 1;
        };
        uint32 gop_cal_depack5;
    };
    uint32 gop_cal_depack5_addr;
    union
    {
        struct
        {
            uint32 reg_gop_switch : 1;
            uint32 reg_gop_max_alpha_en : 1;
            uint32 reg_gop_uv_swap : 1;
            uint32 reg_gop_alpha_inv : 1;
            uint32 reg_gwin_yuvout_mode : 1;
            uint32 reg_gwin_yuvout : 1;
            uint32 reg_gop_rgb_trs_en : 1;
            uint32 reg_gop_trs2gray_en : 1;
            uint32 reg_gop_trs_clr_rgb : 24;
        };
        uint32 gop_cal_proc0;
    };
    uint32 gop_cal_proc0_addr;
    union
    {
        struct
        {
            uint32 reg_gop_debug_status1 : 16;
            uint32 reg_gop_debug_status0 : 16;
        };
        uint32 gop_debug0;
    };
    uint32 gop_debug0_addr;
    union
    {
        struct
        {
            uint32 reg_gop_debug_status3 : 16;
            uint32 reg_gop_debug_status2 : 16;
        };
        uint32 gop_debug1;
    };
    uint32 gop_debug1_addr;
    union
    {
        struct
        {
            uint32 reg_gop_debug_status5 : 16;
            uint32 reg_gop_debug_status4 : 16;
        };
        uint32 gop_debug2;
    };
    uint32 gop_debug2_addr;
    union
    {
        struct
        {
            uint32 reg_gop_debug_status7 : 16;
            uint32 reg_gop_debug_status6 : 16;
        };
        uint32 gop_debug3;
    };
    uint32 gop_debug3_addr;
    union
    {
        struct
        {
            uint32 reg_gop_debug_status9 : 16;
            uint32 reg_gop_debug_status8 : 16;
        };
        uint32 gop_debug4;
    };
    uint32 gop_debug4_addr;
    union
    {
        struct
        {
            uint32 reg_gop_debug_status11 : 16;
            uint32 reg_gop_debug_status10 : 16;
        };
        uint32 gop_debug5;
    };
    uint32 gop_debug5_addr;
    union
    {
        struct
        {
            uint32 reg_gop_debug_status13 : 16;
            uint32 reg_gop_debug_status12 : 16;
        };
        uint32 gop_debug6;
    };
    uint32 gop_debug6_addr;
    union
    {
        struct
        {
            uint32 reg_gop_debug_status15 : 16;
            uint32 reg_gop_debug_status14 : 16;
        };
        uint32 gop_debug7;
    };
    uint32 gop_debug7_addr;
    union
    {
        struct
        {
            uint32 reg_gop_debug_status17 : 16;
            uint32 reg_gop_debug_status16 : 16;
        };
        uint32 gop_debug8;
    };
    uint32 gop_debug8_addr;
    union
    {
        struct
        {
            uint32 gop_reserved0_used : 32;
        };
        uint32 gop_reserved0;
    };
    uint32 gop_reserved0_addr;
    union
    {
        struct
        {
            uint32 reg_wpcur_ldr_dbg_0 : 32;
        };
        uint32 ge_load_debug0;
    };
    uint32 ge_load_debug0_addr;
    union
    {
        struct
        {
            uint32 reg_wpcur_ldr_dbg_1 : 32;
        };
        uint32 ge_load_debug1;
    };
    uint32 ge_load_debug1_addr;
    union
    {
        struct
        {
            uint32 reg_wpcur_ldr_dbg_2 : 32;
        };
        uint32 ge_load_debug2;
    };
    uint32 ge_load_debug2_addr;
    union
    {
        struct
        {
            uint32 reg_ge_max_blk_cycle : 16;
            uint32 reg_ge_min_blk_cycle : 16;
        };
        uint32 ge_debug0;
    };
    uint32 ge_debug0_addr;
    union
    {
        struct
        {
            uint32 reg_ge_debug0 : 32;
        };
        uint32 ge_debug1;
    };
    uint32 ge_debug1_addr;
    union
    {
        struct
        {
            uint32 reg_ge_debug1 : 32;
        };
        uint32 ge_debug2;
    };
    uint32 ge_debug2_addr;
    union
    {
        struct
        {
            uint32 ge_reserved4_used : 32;
        };
        uint32 ge_reserved4;
    };
    uint32 ge_reserved4_addr;
};

typedef struct _reg_reg_ge_ reg_reg_ge;

#endif
