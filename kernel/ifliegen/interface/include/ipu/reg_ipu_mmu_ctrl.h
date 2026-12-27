#ifndef _REG_IPU_MMU_CTRL_H_
#define _REG_IPU_MMU_CTRL_H_

typedef struct _reg_ipu_mmu_ctrl_ reg_ipu_mmu_ctrl;

#include "ipu_std_datatype.h"

struct _reg_ipu_mmu_ctrl_
{
    union
    {
        struct
        {
            volatile uint32_t sw_reset : 1;
            volatile uint32_t dma_mmu_reset : 1;
            volatile uint32_t setmmu_reset : 1;
            volatile uint32_t mmu_sw_reset_rsvd_4 : 29;
        };
        volatile uint32_t mmu_sw_reset;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_mmu_emi_addr_used : 32;
        };
        volatile uint32_t dma_mmu_emi_addr;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_mmu_emi_len_used : 24;
            volatile uint32_t dma_mmu_emi_len_rsvd_2 : 8;
        };
        volatile uint32_t dma_mmu_emi_len;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_mmu_task_len : 8;
            volatile uint32_t dma_mmu_empty_level : 8;
            volatile uint32_t dma_mmu_mem_cfg_rsvd_3 : 16;
        };
        volatile uint32_t dma_mmu_mem_cfg;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_mmu_trig : 1;
            volatile uint32_t dma_mmu_stop : 1;
            volatile uint32_t dmammu_trig_stop_rsvd_3 : 30;
        };
        volatile uint32_t dmammu_trig_stop;
    };
    union
    {
        struct
        {
            volatile uint32_t mmu_table_bus_access_prot : 1;
            volatile uint32_t ipu_mmu_ctrl_rsvd_2 : 31;
        };
        volatile uint32_t ipu_mmu_ctrl;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_mmu_emi_depth_used : 24;
            volatile uint32_t dma_mmu_emi_depth_rsvd_2 : 8;
        };
        volatile uint32_t dma_mmu_emi_depth;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_mmu_emi_wptr_used : 24;
            volatile uint32_t dma_mmu_emi_wptr_rsvd_2 : 8;
        };
        volatile uint32_t dma_mmu_emi_wptr;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_mmu_emi_rptr_used : 24;
            volatile uint32_t dma_mmu_emi_rptr_rsvd_2 : 8;
        };
        volatile uint32_t dma_mmu_emi_rptr;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_mmu_fsm : 3;
            volatile uint32_t dma_mmu_status_rsvd_2 : 29;
        };
        volatile uint32_t dma_mmu_status;
    };
    union
    {
        struct
        {
            volatile uint32_t mmu_mem_depth_used : 8;
            volatile uint32_t mmu_mem_depth_rsvd_2 : 24;
        };
        volatile uint32_t mmu_mem_depth;
    };
    union
    {
        struct
        {
            volatile uint32_t mmu_mem_wptr_used : 7;
            volatile uint32_t mmu_mem_wptr_rsvd_2 : 25;
        };
        volatile uint32_t mmu_mem_wptr;
    };
    union
    {
        struct
        {
            volatile uint32_t mmu_mem_rptr_used : 7;
            volatile uint32_t mmu_mem_rptr_rsvd_2 : 25;
        };
        volatile uint32_t mmu_mem_rptr;
    };
    union
    {
        struct
        {
            volatile uint32_t mmu_sbuf_depth_used : 6;
            volatile uint32_t mmu_sbuf_depth_rsvd_2 : 26;
        };
        volatile uint32_t mmu_sbuf_depth;
    };
    union
    {
        struct
        {
            volatile uint32_t setmmu_fsm : 7;
            volatile uint32_t setmmu_status_rsvd_2 : 25;
        };
        volatile uint32_t setmmu_status;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_mmu_done_irq_status : 1;
            volatile uint32_t ipu_mmu_irq_status_rsvd_2 : 31;
        };
        volatile uint32_t ipu_mmu_irq_status;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_mmu_done_irq_mask : 1;
            volatile uint32_t ipu_mmu_irq_mask_rsvd_2 : 31;
        };
        volatile uint32_t ipu_mmu_irq_mask;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_mmu_done_irq_clr : 1;
            volatile uint32_t ipu_mmu_irq_clr_rsvd_2 : 31;
        };
        volatile uint32_t ipu_mmu_irq_clr;
    };
    union
    {
        struct
        {
            volatile uint32_t setmmu_len_mismatch_status : 1;
            volatile uint32_t setmmu_tag_mismatch_status : 1;
            volatile uint32_t ipu_mmu_err_irq_status_rsvd_3 : 30;
        };
        volatile uint32_t ipu_mmu_err_irq_status;
    };
    union
    {
        struct
        {
            volatile uint32_t setmmu_len_mismatch_status_mask : 1;
            volatile uint32_t setmmu_tag_mismatch_status_mask : 1;
            volatile uint32_t ipu_mmu_err_irq_mask_rsvd_3 : 30;
        };
        volatile uint32_t ipu_mmu_err_irq_mask;
    };
    union
    {
        struct
        {
            volatile uint32_t setmmu_len_mismatch_status_clr : 1;
            volatile uint32_t setmmu_tag_mismatch_status_clr : 1;
            volatile uint32_t ipu_mmu_err_irq_clr_rsvd_3 : 30;
        };
        volatile uint32_t ipu_mmu_err_irq_clr;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_mmu_reserved0_used : 32;
        };
        volatile uint32_t ipu_mmu_reserved0;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_mmu_reserved1_used : 32;
        };
        volatile uint32_t ipu_mmu_reserved1;
    };
    union
    {
        struct
        {
            volatile uint32_t setmmu_tag_instq : 8;
            volatile uint32_t setmmu_tag_rdata : 8;
            volatile uint32_t ipu_setmmu_tag_rsvd_3 : 16;
        };
        volatile uint32_t ipu_setmmu_tag;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_mmu_cfg_rdy_mode : 1;
            volatile uint32_t mmu_cur_block_num_rsvd_2 : 31;
        };
        volatile uint32_t mmu_cur_block_num;
    };
};

typedef struct _reg_ipu_mmu_ctrl_ reg_ipu_mmu_ctrl;

#endif
