#ifndef _MHAL_CHIP_COMMON_LDC_HAL_INFINITY6C_INC_HAL_LDC_REG_H_
#define _MHAL_CHIP_COMMON_LDC_HAL_INFINITY6C_INC_HAL_LDC_REG_H_

#include "../../common/pub/hal_ldc_def_all.h"

typedef struct
{
    union
    {
        struct
        {
            UINT16 bk0_reg00_ldc_en : 1;
            UINT16 bk0_reg00_img_wh_by_setting : 1;
            UINT16 bk0_reg00_boundary_extend : 1;
        } tBk0Reg00;
        UINT16 nBk0Reg00;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg01_rsvd0 : 16;
        } tBk0Reg01;
        UINT16 nBk0Reg01;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg02_ldc_sw_rst : 2;
        } tBk0Reg02;
        UINT16 nBk0Reg02;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg03_rsvd0 : 16;
        } tBk0Reg03;
        UINT16 nBk0Reg03;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg04_in_img_w : 13;
        } tBk0Reg04;
        UINT16 nBk0Reg04;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg05_in_img_h : 13;
        } tBk0Reg05;
        UINT16 nBk0Reg05;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg06_out_img_w : 13;
        } tBk0Reg06;
        UINT16 nBk0Reg06;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg07_out_img_h : 13;
        } tBk0Reg07;
        UINT16 nBk0Reg07;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg08_map_gridbits : 3;
            UINT16 bk0_reg08_rsvd0 : 5;
            UINT16 bk0_reg08_map_fixpointbits : 3;
        } tBk0Reg08;
        UINT16 nBk0Reg08;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg09_map_w_aligned : 9;
        } tBk0Reg09;
        UINT16 nBk0Reg09;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg0a_map_h : 9;
        } tBk0Reg0a;
        UINT16 nBk0Reg0a;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg0b_map_rdy : 1;
        } tBk0Reg0b;
        UINT16 nBk0Reg0b;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg0c_pattern_gen_y_0 : 8;
            UINT16 bk0_reg0c_pattern_gen_u_0 : 8;
        } tBk0Reg0c;
        UINT16 nBk0Reg0c;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg0d_pattern_gen_v_0 : 8;
            UINT16 bk0_reg0d_pattern_gen_y_1 : 8;
        } tBk0Reg0d;
        UINT16 nBk0Reg0d;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg0e_pattern_gen_u_1 : 8;
            UINT16 bk0_reg0e_pattern_gen_v_1 : 8;
        } tBk0Reg0e;
        UINT16 nBk0Reg0e;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg0f_pattern_gen_colorbar_w_m1 : 8;
            UINT16 bk0_reg0f_rsvd0 : 7;
            UINT16 bk0_reg0f_pattern_gen_en : 1;
        } tBk0Reg0f;
        UINT16 nBk0Reg0f;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg10_irq_mask : 8;
        } tBk0Reg10;
        UINT16 nBk0Reg10;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg11_irq_force : 8;
        } tBk0Reg11;
        UINT16 nBk0Reg11;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg12_irq_clr : 8;
        } tBk0Reg12;
        UINT16 nBk0Reg12;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg13_final_status : 8;
        } tBk0Reg13;
        UINT16 nBk0Reg13;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg14_cmdq_irq_mask : 8;
        } tBk0Reg14;
        UINT16 nBk0Reg14;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg15_cmdq_irq_force : 8;
        } tBk0Reg15;
        UINT16 nBk0Reg15;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg16_cmdq_irq_clr : 8;
        } tBk0Reg16;
        UINT16 nBk0Reg16;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg17_cmdq_final_status : 8;
        } tBk0Reg17;
        UINT16 nBk0Reg17;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg18_irq_raw_status : 8;
        } tBk0Reg18;
        UINT16 nBk0Reg18;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg19_cmdq_irq_raw_status : 8;
        } tBk0Reg19;
        UINT16 nBk0Reg19;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg1a_rd_img_w : 13;
        } tBk0Reg1a;
        UINT16 nBk0Reg1a;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg1b_rd_img_h : 13;
        } tBk0Reg1b;
        UINT16 nBk0Reg1b;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg1c_coordinate_x : 13;
        } tBk0Reg1c;
        UINT16 nBk0Reg1c;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg1d_coordinate_y : 13;
        } tBk0Reg1d;
        UINT16 nBk0Reg1d;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg1e_coordinate_y_map_not_ready : 13;
            UINT16 bk0_reg1e_rsvd0 : 2;
            UINT16 bk0_reg1e_map_not_ready_flag : 1;
        } tBk0Reg1e;
        UINT16 nBk0Reg1e;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg2b_sram_bist_fail : 5;
        } tBk0Reg2b;
        UINT16 nBk0Reg2b;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg2c_testbus_out_15_0 : 16;
        } tBk0Reg2c;
        UINT16 nBk0Reg2c;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg2d_testbus_out_23_16 : 8;
            UINT16 bk0_reg2d_rsvd0 : 4;
            UINT16 bk0_reg2d_test_bus_sel : 4;
        } tBk0Reg2d;
        UINT16 nBk0Reg2d;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg2e_dummy0 : 16;
        } tBk0Reg2e;
        UINT16 nBk0Reg2e;
    };
    union
    {
        struct
        {
            UINT16 bk0_reg2f_dummy1 : 16;
        } tBk0Reg2f;
        UINT16 nBk0Reg2f;
    };
    union
    {
        struct
        {
            UINT16 bk1_reg00_rdma_en : 1;
            UINT16 bk1_reg00_rsvd0 : 1;
            UINT16 bk1_reg00_rreq_rst : 1;
            UINT16 bk1_reg00_rbase_clr : 1;
            UINT16 bk1_reg00_raddr_fifo_push : 1;
            UINT16 bk1_reg00_rstatus_clr : 1;
            UINT16 bk1_reg00_rsvd1 : 2;
            UINT16 bk1_reg00_trigger : 1;
            UINT16 bk1_reg00_vsync_falling_md : 1;
            UINT16 bk1_reg00_trigger_md : 2;
            UINT16 bk1_reg00_swrst_eng : 1;
            UINT16 bk1_reg00_swrst_axi : 1;
            UINT16 bk1_reg00_swrst_top : 1;
            UINT16 bk1_reg00_nofire_rst : 1;
        } tBk1Reg00;
        UINT16 nBk1Reg00;
    };
    union
    {
        struct
        {
            UINT16 bk1_reg01_rfield_md : 1;
            UINT16 bk1_reg01_rsvd0 : 1;
            UINT16 bk1_reg01_rfieldirq_mode : 1;
            UINT16 bk1_reg01_whqueue_mode : 1;
            UINT16 bk1_reg01_rfifo_mode : 2;
            UINT16 bk1_reg01_rfifo_nums : 2;
            UINT16 bk1_reg01_rfifosize : 3;
            UINT16 bk1_reg01_linear_en : 1;
            UINT16 bk1_reg01_rfifostart : 2;
            UINT16 bk1_reg01_mirror : 1;
            UINT16 bk1_reg01_flip : 1;
        } tBk1Reg01;
        UINT16 nBk1Reg01;
    };
    union
    {
        struct
        {
            UINT16 bk1_reg02_rwidth : 13;
        } tBk1Reg02;
        UINT16 nBk1Reg02;
    };
    union
    {
        struct
        {
            UINT16 bk1_reg03_rheight : 16;
        } tBk1Reg03;
        UINT16 nBk1Reg03;
    };
    union
    {
        struct
        {
            UINT16 bk1_reg04_rpitch : 15;
            UINT16 bk1_reg04_rskip : 1;
        } tBk1Reg04;
        UINT16 nBk1Reg04;
    };
    union
    {
        struct
        {
            UINT16 bk1_reg05_rwidth_pixels : 16;
        } tBk1Reg05;
        UINT16 nBk1Reg05;
    };
    union
    {
        struct
        {
            UINT16 bk1_reg06_raddr0_15_0 : 16;
        } tBk1Reg06;
        UINT16 nBk1Reg06;
    };
    union
    {
        struct
        {
            UINT16 bk1_reg07_raddr0_31_16 : 16;
        } tBk1Reg07;
        UINT16 nBk1Reg07;
    };
    union
    {
        struct
        {
            UINT16 bk1_reg08_raddr1_15_0 : 16;
        } tBk1Reg08;
        UINT16 nBk1Reg08;
    };
    union
    {
        struct
        {
            UINT16 bk1_reg09_raddr1_31_16 : 16;
        } tBk1Reg09;
        UINT16 nBk1Reg09;
    };
    union
    {
        struct
        {
            UINT16 bk1_reg0a_rreqth : 9;
            UINT16 bk1_reg0a_rsvd0 : 3;
            UINT16 bk1_reg0a_rsize : 3;
        } tBk1Reg0a;
        UINT16 nBk1Reg0a;
    };
    union
    {
        struct
        {
            UINT16 bk1_reg0b_rqosth : 9;
        } tBk1Reg0b;
        UINT16 nBk1Reg0b;
    };
    union
    {
        struct
        {
            UINT16 bk1_reg0c_r_nofifoemptyirq_md : 2;
            UINT16 bk1_reg0c_ralmostempty_irq_en : 2;
            UINT16 bk1_reg0c_rfifoirq_th : 2;
            UINT16 bk1_reg0c_rsvd0 : 2;
            UINT16 bk1_reg0c_rinfo_sel : 6;
        } tBk1Reg0c;
        UINT16 nBk1Reg0c;
    };
    union
    {
        struct
        {
            UINT16 bk1_reg0d_rdummy : 16;
        } tBk1Reg0d;
        UINT16 nBk1Reg0d;
    };
    union
    {
        struct
        {
            UINT16 bk1_reg0e_r_info_15_0 : 16;
        } tBk1Reg0e;
        UINT16 nBk1Reg0e;
    };
    union
    {
        struct
        {
            UINT16 bk1_reg0f_r_info_31_16 : 16;
        } tBk1Reg0f;
        UINT16 nBk1Reg0f;
    };
    union
    {
        struct
        {
            UINT16 bk1_reg10_revent_clr : 8;
            UINT16 bk1_reg10_revent_status : 8;
        } tBk1Reg10;
        UINT16 nBk1Reg10;
    };
    union
    {
        struct
        {
            UINT16 bk1_reg11_revent_mask : 16;
        } tBk1Reg11;
        UINT16 nBk1Reg11;
    };
    union
    {
        struct
        {
            UINT16 bk1_reg12_rsvd0 : 8;
            UINT16 bk1_reg12_revent_cut_mode : 8;
        } tBk1Reg12;
        UINT16 nBk1Reg12;
    };
    union
    {
        struct
        {
            UINT16 bk1_reg13_ring_buf_linesm1 : 16;
        } tBk1Reg13;
        UINT16 nBk1Reg13;
    };
    union
    {
        struct
        {
            UINT16 bk1_reg14_crc_mode : 2;
            UINT16 bk1_reg14_waitburst3_en : 1;
            UINT16 bk1_reg14_rsvd0 : 1;
            UINT16 bk1_reg14_ring_buf_mode : 2;
            UINT16 bk1_reg14_ring_holdext_mode : 2;
        } tBk1Reg14;
        UINT16 nBk1Reg14;
    };
    union
    {
        struct
        {
            UINT16 bk1_reg15_rirqlinex : 16;
        } tBk1Reg15;
        UINT16 nBk1Reg15;
    };
    union
    {
        struct
        {
            UINT16 bk1_reg16_rreqmax : 9;
        } tBk1Reg16;
        UINT16 nBk1Reg16;
    };
    union
    {
        struct
        {
            UINT16 bk2_reg18_axitest_out_15_0 : 16;
        } tBk2Reg18;
        UINT16 nBk2Reg18;
    };
    union
    {
        struct
        {
            UINT16 bk2_reg19_axitest_out_23_16 : 8;
            UINT16 bk2_reg19_axitest_sel : 8;
        } tBk2Reg19;
        UINT16 nBk2Reg19;
    };
} LdcReg_t;

#endif
