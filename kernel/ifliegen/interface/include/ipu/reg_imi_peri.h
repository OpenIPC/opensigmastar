#ifndef _REG_IMI_PERI_H_
#define _REG_IMI_PERI_H_

typedef struct _reg_imi_peri_ reg_imi_peri;

#include "ipu_std_datatype.h"

struct _reg_imi_peri_
{
    volatile uint32_t rsvd0;
    volatile uint32_t rsvd1;
    volatile uint32_t rsvd2;
    volatile uint32_t rsvd3;
    volatile uint32_t rsvd4;
    volatile uint32_t rsvd5;
    volatile uint32_t rsvd6;
    volatile uint32_t rsvd7;
    union
    {
        struct
        {
            volatile uint32_t mcg_en_rsvd_1 : 1;
            volatile uint32_t mcg_en_rsvd_2 : 7;
            volatile uint32_t reg_router_mcg_en : 1;
            volatile uint32_t mcg_en_rsvd_4 : 7;
            volatile uint32_t reg_mem_ctrl_mcg_en : 1;
            volatile uint32_t mcg_en_rsvd_6 : 7;
            volatile uint32_t reg_monitor_clk_en : 1;
            volatile uint32_t mcg_en_rsvd_8 : 3;
            volatile uint32_t mcg_en_rsvd_9 : 1;
            volatile uint32_t mcg_en_rsvd_10 : 3;
        };
        volatile uint32_t mcg_en;
    };
    volatile uint32_t rsvd8;
    union
    {
        struct
        {
            volatile uint32_t reg_ls_en : 1;
            volatile uint32_t light_sleep_rsvd_2 : 1;
            volatile uint32_t reg_ls_effct : 6;
            volatile uint32_t reg_ls_enter_cycle : 8;
            volatile uint32_t reg_ls_exit_cycle : 8;
            volatile uint32_t light_sleep_rsvd_6 : 8;
        };
        volatile uint32_t light_sleep;
    };
    volatile uint32_t rsvd9;
    union
    {
        struct
        {
            volatile uint32_t reg_sa_mode : 1;
            volatile uint32_t reg_interlv_size : 3;
            volatile uint32_t interlv_mode_rsvd_3 : 1;
            volatile uint32_t interlv_mode_rsvd_4 : 27;
        };
        volatile uint32_t interlv_mode;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_share_size : 16;
            volatile uint32_t share_size_rsvd_2 : 16;
        };
        volatile uint32_t share_size;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_lbcc_en : 6;
            volatile uint32_t lbcc_cfg_rsvd_2 : 2;
            volatile uint32_t reg_lbcc_limit : 5;
            volatile uint32_t lbcc_cfg_rsvd_4 : 19;
        };
        volatile uint32_t lbcc_cfg;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_rw_arb_mode : 1;
            volatile uint32_t rw_arb_mode_rsvd_2 : 31;
        };
        volatile uint32_t rw_arb_mode;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_blacklist0_en : 1;
            volatile uint32_t blacklist_00_rsvd_2 : 31;
        };
        volatile uint32_t blacklist_00;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_blacklist0_start_addr : 24;
            volatile uint32_t blacklist_01_rsvd_2 : 8;
        };
        volatile uint32_t blacklist_01;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_blacklist0_end_addr : 24;
            volatile uint32_t blacklist_02_rsvd_2 : 8;
        };
        volatile uint32_t blacklist_02;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_blacklist1_en : 1;
            volatile uint32_t blacklist_10_rsvd_2 : 31;
        };
        volatile uint32_t blacklist_10;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_blacklist1_start_addr : 24;
            volatile uint32_t blacklist_11_rsvd_2 : 8;
        };
        volatile uint32_t blacklist_11;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_blacklist1_end_addr : 24;
            volatile uint32_t blacklist_12_rsvd_2 : 8;
        };
        volatile uint32_t blacklist_12;
    };
    volatile uint32_t rsvd10;
    volatile uint32_t rsvd11;
    volatile uint32_t rsvd12;
    volatile uint32_t rsvd13;
    volatile uint32_t rsvd14;
    volatile uint32_t rsvd15;
    volatile uint32_t rsvd16;
    volatile uint32_t rsvd17;
    volatile uint32_t rsvd18;
    volatile uint32_t rsvd19;
    union
    {
        struct
        {
            volatile uint32_t reg_rd_ost_m0 : 5;
            volatile uint32_t outstanding01_rsvd_2 : 3;
            volatile uint32_t reg_wr_ost_m0 : 5;
            volatile uint32_t outstanding01_rsvd_4 : 3;
            volatile uint32_t reg_rd_ost_m1 : 5;
            volatile uint32_t outstanding01_rsvd_6 : 3;
            volatile uint32_t reg_wr_ost_m1 : 5;
            volatile uint32_t outstanding01_rsvd_8 : 3;
        };
        volatile uint32_t outstanding01;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_rd_ost_m2 : 5;
            volatile uint32_t outstanding23_rsvd_2 : 3;
            volatile uint32_t reg_wr_ost_m2 : 5;
            volatile uint32_t outstanding23_rsvd_4 : 3;
            volatile uint32_t reg_rd_ost_m3 : 5;
            volatile uint32_t outstanding23_rsvd_6 : 3;
            volatile uint32_t reg_wr_ost_m3 : 5;
            volatile uint32_t outstanding23_rsvd_8 : 3;
        };
        volatile uint32_t outstanding23;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_rd_ost_m4 : 5;
            volatile uint32_t outstanding45_rsvd_2 : 3;
            volatile uint32_t reg_wr_ost_m4 : 5;
            volatile uint32_t outstanding45_rsvd_4 : 3;
            volatile uint32_t reg_rd_ost_m5 : 5;
            volatile uint32_t outstanding45_rsvd_6 : 3;
            volatile uint32_t reg_wr_ost_m5 : 5;
            volatile uint32_t outstanding45_rsvd_8 : 3;
        };
        volatile uint32_t outstanding45;
    };
    volatile uint32_t rsvd20;
    volatile uint32_t rsvd21;
    volatile uint32_t rsvd22;
    volatile uint32_t rsvd23;
    volatile uint32_t rsvd24;
    union
    {
        struct
        {
            volatile uint32_t reg_fc_intv_m0 : 5;
            volatile uint32_t flow_ctrl_03_rsvd_2 : 3;
            volatile uint32_t reg_fc_intv_m1 : 5;
            volatile uint32_t flow_ctrl_03_rsvd_4 : 3;
            volatile uint32_t reg_fc_intv_m2 : 5;
            volatile uint32_t flow_ctrl_03_rsvd_6 : 3;
            volatile uint32_t reg_fc_intv_m3 : 5;
            volatile uint32_t flow_ctrl_03_rsvd_8 : 3;
        };
        volatile uint32_t flow_ctrl_03;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_fc_intv_m4 : 5;
            volatile uint32_t flow_ctrl_47_rsvd_2 : 3;
            volatile uint32_t reg_fc_intv_m5 : 5;
            volatile uint32_t flow_ctrl_47_rsvd_4 : 3;
            volatile uint32_t flow_ctrl_47_rsvd_5 : 5;
            volatile uint32_t flow_ctrl_47_rsvd_6 : 3;
            volatile uint32_t flow_ctrl_47_rsvd_7 : 5;
            volatile uint32_t flow_ctrl_47_rsvd_8 : 3;
        };
        volatile uint32_t flow_ctrl_47;
    };
    volatile uint32_t rsvd25;
    volatile uint32_t rsvd26;
    volatile uint32_t rsvd27;
    volatile uint32_t rsvd28;
    volatile uint32_t rsvd29;
    volatile uint32_t rsvd30;
    volatile uint32_t rsvd31;
    volatile uint32_t rsvd32;
    volatile uint32_t rsvd33;
    volatile uint32_t rsvd34;
    volatile uint32_t rsvd35;
    volatile uint32_t rsvd36;
    volatile uint32_t rsvd37;
    volatile uint32_t rsvd38;
    volatile uint32_t rsvd39;
    volatile uint32_t rsvd40;
    volatile uint32_t rsvd41;
    volatile uint32_t rsvd42;
    volatile uint32_t rsvd43;
    volatile uint32_t rsvd44;
    volatile uint32_t rsvd45;
    volatile uint32_t rsvd46;
    volatile uint32_t rsvd47;
    volatile uint32_t rsvd48;
    volatile uint32_t rsvd49;
    volatile uint32_t rsvd50;
    volatile uint32_t rsvd51;
    volatile uint32_t rsvd52;
    volatile uint32_t rsvd53;
    volatile uint32_t rsvd54;
    union
    {
        struct
        {
            volatile uint32_t reg_intc_irq_status : 16;
            volatile uint32_t interrupt0_rsvd_2 : 16;
        };
        volatile uint32_t interrupt0;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_intc_irq_clr : 16;
            volatile uint32_t interrupt1_rsvd_2 : 16;
        };
        volatile uint32_t interrupt1;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_intc_irq_force : 16;
            volatile uint32_t interrupt2_rsvd_2 : 16;
        };
        volatile uint32_t interrupt2;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_intc_irq_mask : 16;
            volatile uint32_t interrupt3_rsvd_2 : 16;
        };
        volatile uint32_t interrupt3;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_intc_irq_raw : 16;
            volatile uint32_t interrupt4_rsvd_2 : 16;
        };
        volatile uint32_t interrupt4;
    };
    volatile uint32_t rsvd55;
    volatile uint32_t rsvd56;
    volatile uint32_t rsvd57;
    union
    {
        struct
        {
            volatile uint32_t reg_stat_win_enable : 6;
            volatile uint32_t stat_win_enable_rsvd_2 : 26;
        };
        volatile uint32_t stat_win_enable;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_stat_win_len : 32;
        };
        volatile uint32_t stat_win_len;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_monitor_dbg_en : 1;
            volatile uint32_t monitor_dbg_en_rsvd_2 : 31;
        };
        volatile uint32_t monitor_dbg_en;
    };
    volatile uint32_t rsvd58;
    volatile uint32_t rsvd59;
    volatile uint32_t rsvd60;
    volatile uint32_t rsvd61;
    volatile uint32_t rsvd62;
    volatile uint32_t rsvd63;
    volatile uint32_t rsvd64;
    volatile uint32_t rsvd65;
    volatile uint32_t rsvd66;
    volatile uint32_t rsvd67;
    volatile uint32_t rsvd68;
    volatile uint32_t rsvd69;
    volatile uint32_t rsvd70;
    volatile uint32_t rsvd71;
    volatile uint32_t rsvd72;
    volatile uint32_t rsvd73;
    volatile uint32_t rsvd74;
    volatile uint32_t rsvd75;
    volatile uint32_t rsvd76;
    volatile uint32_t rsvd77;
    volatile uint32_t rsvd78;
    union
    {
        struct
        {
            volatile uint32_t reg_mem_ctrl_dbg_sel : 6;
            volatile uint32_t mem_ctrl_dbg_sel_rsvd_2 : 26;
        };
        volatile uint32_t mem_ctrl_dbg_sel;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_mem_ctrl_dbg : 32;
        };
        volatile uint32_t mem_ctrl_dbg;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_port0_dbg_sel : 6;
            volatile uint32_t port0_dbg_sel_rsvd_2 : 26;
        };
        volatile uint32_t port0_dbg_sel;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_port0_dbg : 32;
        };
        volatile uint32_t port0_dbg;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_port1_dbg_sel : 6;
            volatile uint32_t port1_dbg_sel_rsvd_2 : 26;
        };
        volatile uint32_t port1_dbg_sel;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_port1_dbg : 32;
        };
        volatile uint32_t port1_dbg;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_port2_dbg_sel : 6;
            volatile uint32_t port2_dbg_sel_rsvd_2 : 26;
        };
        volatile uint32_t port2_dbg_sel;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_port2_dbg : 32;
        };
        volatile uint32_t port2_dbg;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_port3_dbg_sel : 6;
            volatile uint32_t port3_dbg_sel_rsvd_2 : 26;
        };
        volatile uint32_t port3_dbg_sel;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_port3_dbg : 32;
        };
        volatile uint32_t port3_dbg;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_port4_dbg_sel : 6;
            volatile uint32_t port4_dbg_sel_rsvd_2 : 26;
        };
        volatile uint32_t port4_dbg_sel;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_port4_dbg : 32;
        };
        volatile uint32_t port4_dbg;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_port5_dbg_sel : 6;
            volatile uint32_t port5_dbg_sel_rsvd_2 : 26;
        };
        volatile uint32_t port5_dbg_sel;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_port5_dbg : 32;
        };
        volatile uint32_t port5_dbg;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_port6_dbg_sel : 6;
            volatile uint32_t port6_dbg_sel_rsvd_2 : 26;
        };
        volatile uint32_t port6_dbg_sel;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_port6_dbg : 32;
        };
        volatile uint32_t port6_dbg;
    };
    volatile uint32_t rsvd79;
    volatile uint32_t rsvd80;
    volatile uint32_t rsvd81;
    volatile uint32_t rsvd82;
    volatile uint32_t rsvd83;
    volatile uint32_t rsvd84;
    volatile uint32_t rsvd85;
    volatile uint32_t rsvd86;
    volatile uint32_t rsvd87;
    volatile uint32_t rsvd88;
    volatile uint32_t rsvd89;
    volatile uint32_t rsvd90;
    volatile uint32_t rsvd91;
    volatile uint32_t rsvd92;
    volatile uint32_t rsvd93;
    volatile uint32_t rsvd94;
    volatile uint32_t rsvd95;
    volatile uint32_t rsvd96;
    volatile uint32_t rsvd97;
    volatile uint32_t rsvd98;
    volatile uint32_t rsvd99;
    volatile uint32_t rsvd100;
    volatile uint32_t rsvd101;
    volatile uint32_t rsvd102;
    volatile uint32_t rsvd103;
    volatile uint32_t rsvd104;
    volatile uint32_t rsvd105;
    volatile uint32_t rsvd106;
    volatile uint32_t rsvd107;
    volatile uint32_t rsvd108;
    volatile uint32_t rsvd109;
    volatile uint32_t rsvd110;
    union
    {
        struct
        {
            volatile uint32_t reg_lbcc_debug : 32;
        };
        volatile uint32_t lbcc_debug;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_dbg_en : 1;
            volatile uint32_t dbg_en_rsvd_2 : 31;
        };
        volatile uint32_t dbg_en;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_dbg_sel : 10;
            volatile uint32_t dbg_sel_rsvd_2 : 22;
        };
        volatile uint32_t dbg_sel;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_dbg_bus : 32;
        };
        volatile uint32_t dbg_bus;
    };
};

typedef struct _reg_imi_peri_ reg_imi_peri;

#endif
