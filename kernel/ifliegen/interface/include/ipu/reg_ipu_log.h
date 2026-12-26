#ifndef _REG_IPU_LOG_H_
#define _REG_IPU_LOG_H_

typedef struct _reg_ipu_log_ reg_ipu_log;

#include "ipu_std_datatype.h"

struct _reg_ipu_log_
{
    union
    {
        struct
        {
            volatile uint32_t ipu_log_start_used : 1;
            volatile uint32_t ipu_log_start_rsvd_2 : 31;
        };
        volatile uint32_t ipu_log_start;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_log_stop_used : 1;
            volatile uint32_t ipu_log_stop_rsvd_2 : 31;
        };
        volatile uint32_t ipu_log_stop;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_log_dma_buf_addr_used : 32;
        };
        volatile uint32_t ipu_log_dma_buf_addr;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_log_dma_buf_depth_used : 32;
        };
        volatile uint32_t ipu_log_dma_buf_depth;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_log_dma_buf_wptr_used : 32;
        };
        volatile uint32_t ipu_log_dma_buf_wptr;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_log_dma_rst_used : 1;
            volatile uint32_t ipu_log_dma_rst_rsvd_2 : 31;
        };
        volatile uint32_t ipu_log_dma_rst;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_log_dma_int_mask_used : 5;
            volatile uint32_t ipu_log_dma_int_mask_rsvd_2 : 27;
        };
        volatile uint32_t ipu_log_dma_int_mask;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_log_dma_int_clr_used : 5;
            volatile uint32_t ipu_log_dma_int_clr_rsvd_2 : 27;
        };
        volatile uint32_t ipu_log_dma_int_clr;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_log_dma_overflow : 1;
            volatile uint32_t ipu_log_dma_underflow : 1;
            volatile uint32_t ipu_log_int_sts : 3;
            volatile uint32_t ipu_log_busy : 1;
            volatile uint32_t ipu_log_dma_sts_rsvd_5 : 26;
        };
        volatile uint32_t ipu_log_dma_sts;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_log_id_used : 32;
        };
        volatile uint32_t ipu_log_id;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_log_pri_level_used : 7;
            volatile uint32_t ipu_log_pri_level_rsvd_2 : 25;
        };
        volatile uint32_t ipu_log_pri_level;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_log_task_len_used : 7;
            volatile uint32_t ipu_log_task_len_rsvd_2 : 25;
        };
        volatile uint32_t ipu_log_task_len;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_log_trig_mode_used : 1;
            volatile uint32_t ipu_log_trig_mode_rsvd_2 : 31;
        };
        volatile uint32_t ipu_log_trig_mode;
    };
};

typedef struct _reg_ipu_log_ reg_ipu_log;

#endif
