#ifndef _INTERFACE_INCLUDE_IPU_REG_IPU_DEBUG_H_
#define _INTERFACE_INCLUDE_IPU_REG_IPU_DEBUG_H_

#include "ipu_std_datatype.h"

struct _reg_ipu_debug_
{
    union
    {
        struct
        {
            volatile uint32_t debug_bus_en_used : 1;
            volatile uint32_t debug_bus_en_rsvd_2 : 31;
        };
        volatile uint32_t debug_bus_en;
    };
    union
    {
        struct
        {
            volatile uint32_t debug_bus_sel_used : 13;
            volatile uint32_t debug_bus_sel_rsvd_2 : 19;
        };
        volatile uint32_t debug_bus_sel;
    };
    union
    {
        struct
        {
            volatile uint32_t debug_bus_sts_used : 32;
        };
        volatile uint32_t debug_bus_sts;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_ctrl_dbgbus_sel_used : 8;
            volatile uint32_t ipu_ctrl_dbgbus_sel_rsvd_2 : 24;
        };
        volatile uint32_t ipu_ctrl_dbgbus_sel;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_vec0_dbgbus_sel_used : 8;
            volatile uint32_t ipu_vec0_dbgbus_sel_rsvd_2 : 24;
        };
        volatile uint32_t ipu_vec0_dbgbus_sel;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_conv_dbgbus_sel_used : 8;
            volatile uint32_t ipu_conv_dbgbus_sel_rsvd_2 : 24;
        };
        volatile uint32_t ipu_conv_dbgbus_sel;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_dma_dbgbus0_sel_used : 8;
            volatile uint32_t ipu_dma_dbgbus0_sel_rsvd_2 : 24;
        };
        volatile uint32_t ipu_dma_dbgbus0_sel;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_dma_dbgbus1_sel_used : 8;
            volatile uint32_t ipu_dma_dbgbus1_sel_rsvd_2 : 24;
        };
        volatile uint32_t ipu_dma_dbgbus1_sel;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_l2_dbgbus_sel_used : 8;
            volatile uint32_t ipu_l2_dbgbus_sel_rsvd_2 : 24;
        };
        volatile uint32_t ipu_l2_dbgbus_sel;
    };
    volatile uint32_t rsvd0;
    union
    {
        struct
        {
            volatile uint32_t ipu_ctrl_dbgbus_used : 32;
        };
        volatile uint32_t ipu_ctrl_dbgbus;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_vec0_dbgbus_used : 32;
        };
        volatile uint32_t ipu_vec0_dbgbus;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_conv_dbgbus_used : 32;
        };
        volatile uint32_t ipu_conv_dbgbus;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_dma_dbgbus0_used : 32;
        };
        volatile uint32_t ipu_dma_dbgbus0;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_dma_dbgbus1_used : 32;
        };
        volatile uint32_t ipu_dma_dbgbus1;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_l2_dbgbus_used : 32;
        };
        volatile uint32_t ipu_l2_dbgbus;
    };
    union
    {
        struct
        {
            volatile uint32_t monitor_dbgbus0_used : 32;
        };
        volatile uint32_t monitor_dbgbus0;
    };
    union
    {
        struct
        {
            volatile uint32_t monitor_dbgbus1_used : 32;
        };
        volatile uint32_t monitor_dbgbus1;
    };
    union
    {
        struct
        {
            volatile uint32_t monitor_dbgbus2_used : 32;
        };
        volatile uint32_t monitor_dbgbus2;
    };
    union
    {
        struct
        {
            volatile uint32_t monitor_dbgbus3_used : 32;
        };
        volatile uint32_t monitor_dbgbus3;
    };
    union
    {
        struct
        {
            volatile uint32_t monitor_dbgbus4_used : 32;
        };
        volatile uint32_t monitor_dbgbus4;
    };
    union
    {
        struct
        {
            volatile uint32_t monitor_dbgbus5_used : 32;
        };
        volatile uint32_t monitor_dbgbus5;
    };
    union
    {
        struct
        {
            volatile uint32_t monitor_dbgbus6_used : 32;
        };
        volatile uint32_t monitor_dbgbus6;
    };
    union
    {
        struct
        {
            volatile uint32_t monitor_dbgbus7_used : 32;
        };
        volatile uint32_t monitor_dbgbus7;
    };
    union
    {
        struct
        {
            volatile uint32_t monitor_dbgbus8_used : 32;
        };
        volatile uint32_t monitor_dbgbus8;
    };
};

typedef struct _reg_ipu_debug_ reg_ipu_debug;

#endif
