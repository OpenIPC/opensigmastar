#ifndef _REG_IPU_SYS_CTRL_REG_H_
#define _REG_IPU_SYS_CTRL_REG_H_

typedef struct _reg_ipu_sys_ctrl_reg_ reg_ipu_sys_ctrl_reg;

#include "ipu_std_datatype.h"

struct _reg_ipu_sys_ctrl_reg_
{
    union
    {
        struct
        {
            volatile uint32_t reg_version : 32;
        };
        volatile uint32_t version;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_l3_top_clk_force : 1;
            volatile uint32_t ipu_top_mtx_0_clk_force : 1;
            volatile uint32_t ipu_top_mtx_1_clk_force : 1;
            volatile uint32_t ipu_l3_bridge_clk_force : 1;
            volatile uint32_t clk_force_rsvd_5 : 28;
        };
        volatile uint32_t clk_force;
    };
    union
    {
        struct
        {
            volatile uint32_t clk_en_rsvd_1 : 1;
            volatile uint32_t ipu_dma_monitor_nw_clk_en : 1;
            volatile uint32_t ipu_dma_monitor_hw_clk_en : 1;
            volatile uint32_t clk_en_rsvd_4 : 29;
        };
        volatile uint32_t clk_en;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_top_sw_reset : 1;
            volatile uint32_t ipu_dma_monitor_nw_sw_reset : 1;
            volatile uint32_t ipu_dma_monitor_hw_sw_reset : 1;
            volatile uint32_t ipu_l3_top_sw_reset : 1;
            volatile uint32_t sw_reset_rsvd_5 : 28;
        };
        volatile uint32_t sw_reset;
    };
    union
    {
        struct
        {
            volatile uint32_t debug_bus_sel_used : 32;
        };
        volatile uint32_t debug_bus_sel;
    };
    union
    {
        struct
        {
            volatile uint32_t debug_bus_sts_used : 24;
            volatile uint32_t debug_bus_sts_rsvd_2 : 8;
        };
        volatile uint32_t debug_bus_sts;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_timer_sw_rstn_core_used : 4;
            volatile uint32_t ipu_timer_sw_rstn_core_rsvd_2 : 28;
        };
        volatile uint32_t ipu_timer_sw_rstn_core;
    };
    union
    {
        struct
        {
            volatile uint32_t cpu_cfg_arddr_err_clr_0 : 1;
            volatile uint32_t cpu_cfg_awddr_err_clr_0 : 1;
            volatile uint32_t cpu_cfg_arddr_err_clr_1 : 1;
            volatile uint32_t cpu_cfg_awddr_err_clr_1 : 1;
            volatile uint32_t cpu_cfg_addr_err_clr_rsvd_5 : 28;
        };
        volatile uint32_t cpu_cfg_addr_err_clr;
    };
    union
    {
        struct
        {
            volatile uint32_t cpu_cfg_addr_err_remap_en_used : 1;
            volatile uint32_t cpu_cfg_addr_err_remap_en_rsvd_2 : 31;
        };
        volatile uint32_t cpu_cfg_addr_err_remap_en;
    };
    union
    {
        struct
        {
            volatile uint32_t riu_cfg_arddr_err_clr_0 : 1;
            volatile uint32_t riu_cfg_awddr_err_clr_0 : 1;
            volatile uint32_t riu_cfg_arddr_err_clr_1 : 1;
            volatile uint32_t riu_cfg_awddr_err_clr_1 : 1;
            volatile uint32_t riu_cfg_addr_err_clr_rsvd_5 : 28;
        };
        volatile uint32_t riu_cfg_addr_err_clr;
    };
    union
    {
        struct
        {
            volatile uint32_t riu_cfg_addr_err_remap_en_used : 1;
            volatile uint32_t riu_cfg_addr_err_remap_en_rsvd_2 : 31;
        };
        volatile uint32_t riu_cfg_addr_err_remap_en;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_mcm_hw_en : 1;
            volatile uint32_t ipu_mcm_nw_en : 1;
            volatile uint32_t ipu_busy_en_rsvd_3 : 30;
        };
        volatile uint32_t ipu_busy_en;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_dma_split_mode : 2;
            volatile uint32_t reg_dma_split_mode_rsvd_2 : 30;
        };
        volatile uint32_t reg_dma_split_mode;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_l2dma_pri_mode : 1;
            volatile uint32_t ipu_l3dma_pri_mode : 1;
            volatile uint32_t reg_dma_pri_mode_rsvd_3 : 30;
        };
        volatile uint32_t reg_dma_pri_mode;
    };
    union
    {
        struct
        {
            volatile uint32_t conv_mac_free_run_en : 1;
            volatile uint32_t conv_mac_free_run_pipe_en : 1;
            volatile uint32_t conv_mac_free_run_number : 4;
            volatile uint32_t conv_mac_step_busy_en : 1;
            volatile uint32_t conv_mac_step_busy_pipe_en : 1;
            volatile uint32_t conv_mac_step_busy_number : 3;
            volatile uint32_t conv_thread_switch_mode : 1;
            volatile uint32_t conv_predict_function_en : 1;
            volatile uint32_t conv_mac_run_ctrl_rsvd_9 : 19;
        };
        volatile uint32_t conv_mac_run_ctrl;
    };
    union
    {
        struct
        {
            volatile uint32_t vec_cutin_en : 1;
            volatile uint32_t vec_cutin_mask : 9;
            volatile uint32_t vec_cutin_cfg_rsvd_3 : 22;
        };
        volatile uint32_t vec_cutin_cfg;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_sys_ctrl_reg_reserved0_used : 32;
        };
        volatile uint32_t ipu_sys_ctrl_reg_reserved0;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_sys_ctrl_reg_reserved1_used : 32;
        };
        volatile uint32_t ipu_sys_ctrl_reg_reserved1;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_sys_ctrl_reg_reserved2_used : 32;
        };
        volatile uint32_t ipu_sys_ctrl_reg_reserved2;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_sys_ctrl_reg_reserved3_used : 32;
        };
        volatile uint32_t ipu_sys_ctrl_reg_reserved3;
    };
    union
    {
        struct
        {
            volatile uint32_t emi_rd_nw_ost : 7;
            volatile uint32_t ipu_dma_emi_nw_ost_rsvd_2 : 1;
            volatile uint32_t emi_wr_nw_ost : 7;
            volatile uint32_t ipu_dma_emi_nw_ost_rsvd_4 : 17;
        };
        volatile uint32_t ipu_dma_emi_nw_ost;
    };
    union
    {
        struct
        {
            volatile uint32_t emi_rd_hw_ost : 7;
            volatile uint32_t ipu_dma_emi_hw_ost_rsvd_2 : 1;
            volatile uint32_t emi_wr_hw_ost : 7;
            volatile uint32_t ipu_dma_emi_hw_ost_rsvd_4 : 17;
        };
        volatile uint32_t ipu_dma_emi_hw_ost;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_thread_opmode_used : 1;
            volatile uint32_t ipu_thread_opmode_rsvd_2 : 31;
        };
        volatile uint32_t ipu_thread_opmode;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_emi_nw_rd_monitor_sel : 3;
            volatile uint32_t ipu_emi_nw_monitor_sel_rsvd_2 : 1;
            volatile uint32_t ipu_emi_nw_wr_monitor_sel : 3;
            volatile uint32_t ipu_emi_nw_monitor_sel_rsvd_4 : 25;
        };
        volatile uint32_t ipu_emi_nw_monitor_sel;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_emi_nw_monitor_rreq_cnt : 32;
        };
        volatile uint32_t ipu_emi_nw_monitor_rreq;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_emi_nw_monitor_rresp_cnt : 32;
        };
        volatile uint32_t ipu_emi_nw_monitor_rresp;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_emi_nw_monitor_rvalid_cnt : 32;
        };
        volatile uint32_t ipu_emi_nw_monitor_rvalid;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_emi_nw_monitor_rdata_cnt : 32;
        };
        volatile uint32_t ipu_emi_nw_monitor_rdata;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_emi_nw_monitor_wreq_cnt : 32;
        };
        volatile uint32_t ipu_emi_nw_monitor_wreq;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_emi_nw_monitor_wlast_cnt : 32;
        };
        volatile uint32_t ipu_emi_nw_monitor_wlast;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_emi_nw_monitor_bresp_cnt : 32;
        };
        volatile uint32_t ipu_emi_nw_monitor_bresp;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_emi_nw_monitor_wvalid_cnt : 32;
        };
        volatile uint32_t ipu_emi_nw_monitor_wvalid;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_emi_nw_monitor_wdata_cnt : 32;
        };
        volatile uint32_t ipu_emi_nw_monitor_wdata;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_emi_nw_rd_osd_cnt : 8;
            volatile uint32_t ipu_emi_nw_wr_osd_cnt : 8;
            volatile uint32_t ipu_emi_nw_monitor_osd_rsvd_3 : 16;
        };
        volatile uint32_t ipu_emi_nw_monitor_osd;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_emi_hw_rd_monitor_sel : 3;
            volatile uint32_t ipu_emi_hw_monitor_sel_rsvd_2 : 1;
            volatile uint32_t ipu_emi_hw_wr_monitor_sel : 3;
            volatile uint32_t ipu_emi_hw_monitor_sel_rsvd_4 : 25;
        };
        volatile uint32_t ipu_emi_hw_monitor_sel;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_emi_hw_monitor_rreq_cnt : 32;
        };
        volatile uint32_t ipu_emi_hw_monitor_rreq;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_emi_hw_monitor_rresp_cnt : 32;
        };
        volatile uint32_t ipu_emi_hw_monitor_rresp;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_emi_hw_monitor_rvalid_cnt : 32;
        };
        volatile uint32_t ipu_emi_hw_monitor_rvalid;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_emi_hw_monitor_rdata_cnt : 32;
        };
        volatile uint32_t ipu_emi_hw_monitor_rdata;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_emi_hw_monitor_wreq_cnt : 32;
        };
        volatile uint32_t ipu_emi_hw_monitor_wreq;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_emi_hw_monitor_wlast_cnt : 32;
        };
        volatile uint32_t ipu_emi_hw_monitor_wlast;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_emi_hw_monitor_bresp_cnt : 32;
        };
        volatile uint32_t ipu_emi_hw_monitor_bresp;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_emi_hw_monitor_wvalid_cnt : 32;
        };
        volatile uint32_t ipu_emi_hw_monitor_wvalid;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_emi_hw_monitor_wdata_cnt : 32;
        };
        volatile uint32_t ipu_emi_hw_monitor_wdata;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_emi_hw_rd_osd_cnt : 8;
            volatile uint32_t ipu_emi_hw_wr_osd_cnt : 8;
            volatile uint32_t ipu_emi_hw_monitor_osd_rsvd_3 : 16;
        };
        volatile uint32_t ipu_emi_hw_monitor_osd;
    };
};

typedef struct _reg_ipu_sys_ctrl_reg_ reg_ipu_sys_ctrl_reg;

#endif
