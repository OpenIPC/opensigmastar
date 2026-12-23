#ifndef _INTERFACE_INCLUDE_IPU_REG_IPU_DMA_CTRL_H_
#define _INTERFACE_INCLUDE_IPU_REG_IPU_DMA_CTRL_H_

#include <linux/types.h>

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
            volatile uint32_t count_clear_used : 1;
            volatile uint32_t count_clear_rsvd_2 : 31;
        };
        volatile uint32_t count_clear;
    };
    union
    {
        struct
        {
            volatile uint32_t count_enable_used : 1;
            volatile uint32_t count_enable_rsvd_2 : 31;
        };
        volatile uint32_t count_enable;
    };
    union
    {
        struct
        {
            volatile uint32_t total_count_load_emi_used : 32;
        };
        volatile uint32_t total_count_load_emi;
    };
    union
    {
        struct
        {
            volatile uint32_t total_count_load_l2_used : 32;
        };
        volatile uint32_t total_count_load_l2;
    };
    union
    {
        struct
        {
            volatile uint32_t total_count_load_l3_used : 32;
        };
        volatile uint32_t total_count_load_l3;
    };
    union
    {
        struct
        {
            volatile uint32_t total_count_store_emi_used : 32;
        };
        volatile uint32_t total_count_store_emi;
    };
    union
    {
        struct
        {
            volatile uint32_t total_count_store_l2_used : 32;
        };
        volatile uint32_t total_count_store_l2;
    };
    union
    {
        struct
        {
            volatile uint32_t total_count_store_l3_used : 32;
        };
        volatile uint32_t total_count_store_l3;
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
};

typedef struct _reg_ipu_dma_ctrl_ reg_ipu_dma_ctrl;

#endif
