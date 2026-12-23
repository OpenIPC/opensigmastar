#ifndef _INTERFACE_INCLUDE_IPU_REG_IPU_DMA_PARA_H_
#define _INTERFACE_INCLUDE_IPU_REG_IPU_DMA_PARA_H_

#include <linux/types.h>

struct _reg_ipu_dma_para_
{
    union
    {
        struct
        {
            volatile uint32_t scale : 16;
            volatile uint32_t offset : 16;
        };
        volatile uint32_t cmprs_para0;
    };
    union
    {
        struct
        {
            volatile uint32_t shift1 : 5;
            volatile uint32_t shift2 : 5;
            volatile uint32_t cmprs_para1_rsvd_3 : 22;
        };
        volatile uint32_t cmprs_para1;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_cm3x3_coef11 : 16;
            volatile uint32_t reg_cm3x3_coef12 : 16;
        };
        volatile uint32_t reg_cm_cm10;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_cm3x3_coef13 : 16;
            volatile uint32_t reg_bri_r : 15;
            volatile uint32_t reg_cm_cm11_rsvd_3 : 1;
        };
        volatile uint32_t reg_cm_cm11;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_cm3x3_coef21 : 16;
            volatile uint32_t reg_cm3x3_coef22 : 16;
        };
        volatile uint32_t reg_cm_cm20;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_cm3x3_coef23 : 16;
            volatile uint32_t reg_bri_g : 15;
            volatile uint32_t reg_cm_cm21_rsvd_3 : 1;
        };
        volatile uint32_t reg_cm_cm21;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_cm3x3_coef31 : 16;
            volatile uint32_t reg_cm3x3_coef32 : 16;
        };
        volatile uint32_t reg_cm_cm30;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_cm3x3_coef33 : 16;
            volatile uint32_t reg_bri_b : 15;
            volatile uint32_t reg_cm_cm31_rsvd_3 : 1;
        };
        volatile uint32_t reg_cm_cm31;
    };
    union
    {
        struct
        {
            volatile uint32_t burst_ost_num_load : 6;
            volatile uint32_t ost_set_rsvd_2 : 2;
            volatile uint32_t burst_ost_num_store : 6;
            volatile uint32_t ost_set_rsvd_4 : 18;
        };
        volatile uint32_t ost_set;
    };
    union
    {
        struct
        {
            volatile uint32_t burst_len_set_load : 3;
            volatile uint32_t burst_len_set_rsvd_2 : 1;
            volatile uint32_t burst_len_set_store : 3;
            volatile uint32_t burst_len_set_rsvd_4 : 1;
            volatile uint32_t burst_len_set_log : 3;
            volatile uint32_t burst_len_set_rsvd_6 : 1;
            volatile uint32_t burst_len_set_mmu : 3;
            volatile uint32_t burst_len_set_rsvd_8 : 1;
            volatile uint32_t burst_len_set_inst : 3;
            volatile uint32_t burst_len_set_rsvd_10 : 1;
            volatile uint32_t burst_len_set_tcm : 3;
            volatile uint32_t burst_len_set_rsvd_12 : 9;
        };
        volatile uint32_t burst_len_set;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_tcm_fetch_trig : 1;
            volatile uint32_t tcm_trig_rsvd_2 : 15;
            volatile uint32_t dma_tcm_fetch_crc : 12;
            volatile uint32_t tcm_trig_rsvd_4 : 4;
        };
        volatile uint32_t tcm_trig;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_tcm_fetch_start_addr : 32;
        };
        volatile uint32_t tcm_addr;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_tcm_fetch_len : 8;
            volatile uint32_t dma_tcm_fetch_riscv_addr : 16;
            volatile uint32_t tcm_param_rsvd_3 : 8;
        };
        volatile uint32_t tcm_param;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_ipu_log_pri : 3;
            volatile uint32_t task_pri_rsvd_2 : 1;
            volatile uint32_t dma_mmu_fetch_pri : 2;
            volatile uint32_t dma_inst_fetch_pri : 2;
            volatile uint32_t dma_tcm_fetch_pri : 2;
            volatile uint32_t task_pri_rsvd_6 : 22;
        };
        volatile uint32_t task_pri;
    };
    union
    {
        struct
        {
            volatile uint32_t load_pri_used : 2;
            volatile uint32_t load_pri_rsvd_2 : 30;
        };
        volatile uint32_t load_pri;
    };
    union
    {
        struct
        {
            volatile uint32_t mmu_en_used : 1;
            volatile uint32_t mmu_en_rsvd_2 : 31;
        };
        volatile uint32_t mmu_en;
    };
    union
    {
        struct
        {
            volatile uint32_t qs_en_used : 4;
            volatile uint32_t qs_en_rsvd_2 : 28;
        };
        volatile uint32_t qs_en;
    };
    union
    {
        struct
        {
            volatile uint32_t qs_emi_off_used : 1;
            volatile uint32_t qs_emi_off_rsvd_2 : 31;
        };
        volatile uint32_t qs_emi_off;
    };
    union
    {
        struct
        {
            volatile uint32_t ooo_ost_rst_used : 1;
            volatile uint32_t ooo_ost_rst_rsvd_2 : 31;
        };
        volatile uint32_t ooo_ost_rst;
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

typedef struct _reg_ipu_dma_para_ reg_ipu_dma_para;

#endif
