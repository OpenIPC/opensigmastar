#ifndef _REG_IPU_DEBUG_H_
#define _REG_IPU_DEBUG_H_

typedef struct _reg_ipu_debug_ reg_ipu_debug;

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
            volatile uint32_t ipu_vec_dbgbus_sel_used : 8;
            volatile uint32_t ipu_vec_dbgbus_sel_rsvd_2 : 24;
        };
        volatile uint32_t ipu_vec_dbgbus_sel;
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
            volatile uint32_t ipu_dma_dbgbus_sel_used : 8;
            volatile uint32_t ipu_dma_dbgbus_sel_rsvd_2 : 24;
        };
        volatile uint32_t ipu_dma_dbgbus_sel;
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
    union
    {
        struct
        {
            volatile uint32_t ipu_l3dma_dbgbus_sel_used : 8;
            volatile uint32_t ipu_l3dma_dbgbus_sel_rsvd_2 : 24;
        };
        volatile uint32_t ipu_l3dma_dbgbus_sel;
    };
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
            volatile uint32_t ipu_vec_dbgbus_used : 32;
        };
        volatile uint32_t ipu_vec_dbgbus;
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
            volatile uint32_t ipu_dma_dbgbus_used : 32;
        };
        volatile uint32_t ipu_dma_dbgbus;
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
            volatile uint32_t ipu_l3dma_dbgbus_used : 32;
        };
        volatile uint32_t ipu_l3dma_dbgbus;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_pre_ls_dbgbus_sel_used : 8;
            volatile uint32_t ipu_pre_ls_dbgbus_sel_rsvd_2 : 24;
        };
        volatile uint32_t ipu_pre_ls_dbgbus_sel;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_pre_ls_dbgbus_used : 32;
        };
        volatile uint32_t ipu_pre_ls_dbgbus;
    };
};

typedef struct _reg_ipu_debug_ reg_ipu_debug;

#endif
