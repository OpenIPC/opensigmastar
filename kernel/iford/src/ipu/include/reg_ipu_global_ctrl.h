#ifndef _INTERFACE_INCLUDE_IPU_REG_IPU_GLOBAL_CTRL_H_
#define _INTERFACE_INCLUDE_IPU_REG_IPU_GLOBAL_CTRL_H_

#include "ipu_std_datatype.h"

struct _reg_ipu_global_ctrl_
{
    union
    {
        struct
        {
            volatile uint32_t hardware_version_used : 32;
        };
        volatile uint32_t hardware_version;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_ctrl_clk_force : 1;
            volatile uint32_t ipu_vec0_clk_force : 1;
            volatile uint32_t ipu_conv_clk_force : 1;
            volatile uint32_t ipu_mmu_clk_force : 1;
            volatile uint32_t ipu_dma_clk_force : 1;
            volatile uint32_t ipu_l2mem_clk_force : 1;
            volatile uint32_t ipu_peri_log_clk_force : 1;
            volatile uint32_t clk_force_rsvd_8 : 1;
            volatile uint32_t ipu_scalar_clk_force : 1;
            volatile uint32_t ipu_sr_clk_force : 1;
            volatile uint32_t ipu_ctrl_inst_dep_clk_force : 1;
            volatile uint32_t ipu_ctrl_inst_queue_clk_force : 1;
            volatile uint32_t ipu_conv_mac_clk_force : 1;
            volatile uint32_t clk_force_rsvd_14 : 3;
            volatile uint32_t ipu_conv_sub_occ_clk_force : 2;
            volatile uint32_t ipu_ctrl_inst_huffman_clk_force : 1;
            volatile uint32_t ipu_ctrl_end_task_clk_force : 1;
            volatile uint32_t ipu_ctrl_log_clk_force : 1;
            volatile uint32_t ipu_ctrl_instq_depth_clk_force : 1;
            volatile uint32_t ipu_ctrl_timer_clk_force : 1;
            volatile uint32_t clk_force_rsvd_21 : 9;
        };
        volatile uint32_t clk_force;
    };
    union
    {
        struct
        {
            volatile uint32_t clk_en_rsvd_1 : 1;
            volatile uint32_t ipu_mmu_clk_en : 1;
            volatile uint32_t ipu_dma_clk_en : 1;
            volatile uint32_t ipu_l2mem_clk_en : 1;
            volatile uint32_t ipu_peri_log_clk_en : 1;
            volatile uint32_t ipu_peri_debug_clk_en : 1;
            volatile uint32_t ipu_monitor_clk_en : 1;
            volatile uint32_t clk_en_rsvd_8 : 1;
            volatile uint32_t ipu_core_bus_clk_en : 1;
            volatile uint32_t ipu_core_conv_clk_en : 1;
            volatile uint32_t ipu_core_vector_clk_en : 1;
            volatile uint32_t ipu_core_ctrl_clk_en : 1;
            volatile uint32_t ipu_core_scalar_clk_en : 1;
            volatile uint32_t ipu_core_sr_clk_en : 1;
            volatile uint32_t clk_en_rsvd_15 : 18;
        };
        volatile uint32_t clk_en;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_core_sw_reset : 1;
            volatile uint32_t mmu_sw_reset : 1;
            volatile uint32_t dma_sw_reset : 1;
            volatile uint32_t l2mem_sw_reset : 1;
            volatile uint32_t ipu_peri_log_sw_reset : 1;
            volatile uint32_t ipu_peri_debug_sw_reset : 1;
            volatile uint32_t ipu_monitor_sw_reset : 1;
            volatile uint32_t sw_reset_rsvd_8 : 25;
        };
        volatile uint32_t sw_reset;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_int_irq_mask_used : 32;
        };
        volatile uint32_t ipu_int_irq_mask;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_int_irq_raw_sts_used : 32;
        };
        volatile uint32_t ipu_int_irq_raw_sts;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_int_irq_sts_used : 32;
        };
        volatile uint32_t ipu_int_irq_sts;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_err_int_irq_mask_used : 32;
        };
        volatile uint32_t ipu_err_int_irq_mask;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_err_int_irq_raw_sts_used : 32;
        };
        volatile uint32_t ipu_err_int_irq_raw_sts;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_err_int_irq_sts_used : 32;
        };
        volatile uint32_t ipu_err_int_irq_sts;
    };
    union
    {
        struct
        {
            volatile uint32_t conv_int_clr_used : 32;
        };
        volatile uint32_t conv_int_clr;
    };
    union
    {
        struct
        {
            volatile uint32_t conv_int_mask_used : 32;
        };
        volatile uint32_t conv_int_mask;
    };
    union
    {
        struct
        {
            volatile uint32_t conv_int_sts_used : 32;
        };
        volatile uint32_t conv_int_sts;
    };
    union
    {
        struct
        {
            volatile uint32_t vec0_int_clr_used : 32;
        };
        volatile uint32_t vec0_int_clr;
    };
    union
    {
        struct
        {
            volatile uint32_t vec0_int_mask_used : 32;
        };
        volatile uint32_t vec0_int_mask;
    };
    union
    {
        struct
        {
            volatile uint32_t vec0_int_sts_used : 32;
        };
        volatile uint32_t vec0_int_sts;
    };
    union
    {
        struct
        {
            volatile uint32_t vec1_int_clr_used : 32;
        };
        volatile uint32_t vec1_int_clr;
    };
    union
    {
        struct
        {
            volatile uint32_t vec1_int_mask_used : 32;
        };
        volatile uint32_t vec1_int_mask;
    };
    union
    {
        struct
        {
            volatile uint32_t vec1_int_sts_used : 32;
        };
        volatile uint32_t vec1_int_sts;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_clr0_used : 32;
        };
        volatile uint32_t l2_int_clr0;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_mask0_used : 32;
        };
        volatile uint32_t l2_int_mask0;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_sts0_used : 32;
        };
        volatile uint32_t l2_int_sts0;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_clr1_used : 32;
        };
        volatile uint32_t l2_int_clr1;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_mask1_used : 32;
        };
        volatile uint32_t l2_int_mask1;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_sts1_used : 32;
        };
        volatile uint32_t l2_int_sts1;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_clr2_used : 32;
        };
        volatile uint32_t l2_int_clr2;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_mask2_used : 32;
        };
        volatile uint32_t l2_int_mask2;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_sts2_used : 32;
        };
        volatile uint32_t l2_int_sts2;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_clr3_used : 32;
        };
        volatile uint32_t l2_int_clr3;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_mask3_used : 32;
        };
        volatile uint32_t l2_int_mask3;
    };
    union
    {
        struct
        {
            volatile uint32_t l2_int_sts3_used : 32;
        };
        volatile uint32_t l2_int_sts3;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_int_clr_used : 32;
        };
        volatile uint32_t dma_int_clr;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_int_mask_used : 32;
        };
        volatile uint32_t dma_int_mask;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_int_sts_used : 32;
        };
        volatile uint32_t dma_int_sts;
    };
    union
    {
        struct
        {
            volatile uint32_t ctrl_int_clr_used : 32;
        };
        volatile uint32_t ctrl_int_clr;
    };
    union
    {
        struct
        {
            volatile uint32_t ctrl_int_mask_used : 32;
        };
        volatile uint32_t ctrl_int_mask;
    };
    union
    {
        struct
        {
            volatile uint32_t ctrl_int_sts_used : 32;
        };
        volatile uint32_t ctrl_int_sts;
    };
    union
    {
        struct
        {
            volatile uint32_t emi_access_busy_used : 1;
            volatile uint32_t emi_access_busy_rsvd_2 : 31;
        };
        volatile uint32_t emi_access_busy;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_mcm_en_used : 1;
            volatile uint32_t ipu_mcm_en_rsvd_2 : 31;
        };
        volatile uint32_t ipu_mcm_en;
    };
    union
    {
        struct
        {
            volatile uint32_t sr_debug_en_used : 1;
            volatile uint32_t sr_debug_en_rsvd_2 : 31;
        };
        volatile uint32_t sr_debug_en;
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
            volatile uint32_t ipu_top_clkgen_force_on_used : 32;
        };
        volatile uint32_t ipu_top_clkgen_force_on;
    };
    volatile uint32_t rsvd0;
    volatile uint32_t rsvd1;
    volatile uint32_t rsvd2;
    union
    {
        struct
        {
            volatile uint32_t ipu_global_reserved0_used : 32;
        };
        volatile uint32_t ipu_global_reserved0;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_global_reserved1_used : 32;
        };
        volatile uint32_t ipu_global_reserved1;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_global_reserved2_used : 32;
        };
        volatile uint32_t ipu_global_reserved2;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_global_reserved3_used : 32;
        };
        volatile uint32_t ipu_global_reserved3;
    };
};

typedef struct _reg_ipu_global_ctrl_ reg_ipu_global_ctrl;

#endif
