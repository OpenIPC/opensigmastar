#ifndef _INTERFACE_INCLUDE_IPU_REG_IPU_DMA_CTRL_H_
#define _INTERFACE_INCLUDE_IPU_REG_IPU_DMA_CTRL_H_

#include "ipu_std_datatype.h"

struct _reg_ipu_dma_ctrl_
{
    union
    {
        struct
        {
            volatile uint32_t sw_reset1 : 1;
            volatile uint32_t sw_reset2 : 1;
            volatile uint32_t sw_reset_rsvd_3 : 30;
        };
        volatile uint32_t sw_reset;
    };
    union
    {
        struct
        {
            volatile uint32_t timeout_value_store_used : 32;
        };
        volatile uint32_t timeout_value_store;
    };
    union
    {
        struct
        {
            volatile uint32_t timeout_value_load_used : 32;
        };
        volatile uint32_t timeout_value_load;
    };
    union
    {
        struct
        {
            volatile uint32_t time_out_irql_status : 1;
            volatile uint32_t time_out_irqs_status : 1;
            volatile uint32_t time_out_irq_status_rsvd_3 : 30;
        };
        volatile uint32_t time_out_irq_status;
    };
    union
    {
        struct
        {
            volatile uint32_t time_out_irql_mask : 1;
            volatile uint32_t time_out_irqs_mask : 1;
            volatile uint32_t time_out_irq_mask_rsvd_3 : 30;
        };
        volatile uint32_t time_out_irq_mask;
    };
    union
    {
        struct
        {
            volatile uint32_t time_out_irql_clear : 1;
            volatile uint32_t time_out_irqs_clear : 1;
            volatile uint32_t time_out_irq_clear_rsvd_3 : 30;
        };
        volatile uint32_t time_out_irq_clear;
    };
    union
    {
        struct
        {
            volatile uint32_t xrgb_x_low_used : 1;
            volatile uint32_t xrgb_x_low_rsvd_2 : 31;
        };
        volatile uint32_t xrgb_x_low;
    };
    union
    {
        struct
        {
            volatile uint32_t reserved_0_reg_used : 32;
        };
        volatile uint32_t reserved_0_reg;
    };
    union
    {
        struct
        {
            volatile uint32_t reserved_1_reg_used : 32;
        };
        volatile uint32_t reserved_1_reg;
    };
    union
    {
        struct
        {
            volatile uint32_t store_addr_remap_clk_force_on : 1;
            volatile uint32_t load_l2_data_pro_clk_force_on : 1;
            volatile uint32_t load_pixel_data_pro_clk_force_on : 1;
            volatile uint32_t load_axi_data_pro_clk_force_on : 1;
            volatile uint32_t load_addr_remap_clk_force_on : 1;
            volatile uint32_t clk_force_on_rsvd_6 : 27;
        };
        volatile uint32_t clk_force_on;
    };
};

typedef struct _reg_ipu_dma_ctrl_ reg_ipu_dma_ctrl;

#endif
