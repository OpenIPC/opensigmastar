#ifndef _REG_IPU_GLOBAL_CTRL_H_
#define _REG_IPU_GLOBAL_CTRL_H_

typedef struct _reg_ipu_global_ctrl_ reg_ipu_global_ctrl;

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
            volatile uint32_t ipu_peri_debug_clk_force : 1;
            volatile uint32_t ipu_scalar_clk_force : 1;
            volatile uint32_t ipu_sr_clk_force : 1;
            volatile uint32_t ipu_ctrl_inst_dep_clk_force : 1;
            volatile uint32_t ipu_ctrl_inst_queue_clk_force : 1;
            volatile uint32_t ipu_conv_mac_clk_force : 1;
            volatile uint32_t clk_force_rsvd_14 : 2;
            volatile uint32_t ipu_conv_sub_occ_clk_force : 3;
            volatile uint32_t ipu_ctrl_inst_huffman_clk_force : 1;
            volatile uint32_t ipu_ctrl_end_task_clk_force : 1;
            volatile uint32_t ipu_ctrl_log_clk_force : 1;
            volatile uint32_t ipu_ctrl_instq_depth_clk_force : 1;
            volatile uint32_t ipu_ctrl_timer_clk_force : 1;
            volatile uint32_t ipu_ctrl_tilegroup_clk_force : 1;
            volatile uint32_t ipu_intc_clk_force : 1;
            volatile uint32_t ipu_l1mem_clk_force : 1;
            volatile uint32_t clk_force_rsvd_24 : 6;
        };
        volatile uint32_t clk_force;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_core_clk_en : 1;
            volatile uint32_t ipu_mmu_clk_en : 1;
            volatile uint32_t ipu_dma_clk_en : 1;
            volatile uint32_t clk_en_rsvd_4 : 1;
            volatile uint32_t ipu_peri_log_clk_en : 1;
            volatile uint32_t ipu_peri_debug_clk_en : 1;
            volatile uint32_t clk_en_rsvd_7 : 2;
            volatile uint32_t ipu_core_bus_clk_en : 1;
            volatile uint32_t clk_en_rsvd_9 : 1;
            volatile uint32_t ipu_core_vector_clk_en : 1;
            volatile uint32_t ipu_core_ctrl_clk_en : 1;
            volatile uint32_t ipu_core_scalar_clk_en : 1;
            volatile uint32_t ipu_core_sr_clk_en : 1;
            volatile uint32_t clk_en_rsvd_14 : 1;
            volatile uint32_t ipu_core_settable_clk_en : 1;
            volatile uint32_t clk_en_rsvd_16 : 16;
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
            volatile uint32_t l1mem_sw_reset : 1;
            volatile uint32_t reset_ctrl_rsvd_8 : 25;
        };
        volatile uint32_t reset_ctrl;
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
    volatile uint32_t rsvd0;
    volatile uint32_t rsvd1;
    volatile uint32_t rsvd2;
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
    volatile uint32_t rsvd3;
    volatile uint32_t rsvd4;
    volatile uint32_t rsvd5;
    volatile uint32_t rsvd6;
    volatile uint32_t rsvd7;
    volatile uint32_t rsvd8;
    volatile uint32_t rsvd9;
    volatile uint32_t rsvd10;
    volatile uint32_t rsvd11;
    volatile uint32_t rsvd12;
    volatile uint32_t rsvd13;
    volatile uint32_t rsvd14;
    union
    {
        struct
        {
            volatile uint32_t dma_int_clr0_used : 32;
        };
        volatile uint32_t dma_int_clr0;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_int_mask0_used : 32;
        };
        volatile uint32_t dma_int_mask0;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_int_sts0_used : 32;
        };
        volatile uint32_t dma_int_sts0;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_int_clr1_used : 32;
        };
        volatile uint32_t dma_int_clr1;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_int_mask1_used : 32;
        };
        volatile uint32_t dma_int_mask1;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_int_sts1_used : 32;
        };
        volatile uint32_t dma_int_sts1;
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
            volatile uint32_t l3dma_int_clr_used : 32;
        };
        volatile uint32_t l3dma_int_clr;
    };
    union
    {
        struct
        {
            volatile uint32_t l3dma_int_mask_used : 32;
        };
        volatile uint32_t l3dma_int_mask;
    };
    union
    {
        struct
        {
            volatile uint32_t l3dma_int_sts_used : 32;
        };
        volatile uint32_t l3dma_int_sts;
    };
    union
    {
        struct
        {
            volatile uint32_t int_irq_mask_used : 32;
        };
        volatile uint32_t int_irq_mask;
    };
    union
    {
        struct
        {
            volatile uint32_t int_irq_raw_sts_used : 32;
        };
        volatile uint32_t int_irq_raw_sts;
    };
    union
    {
        struct
        {
            volatile uint32_t int_irq_sts_used : 32;
        };
        volatile uint32_t int_irq_sts;
    };
    union
    {
        struct
        {
            volatile uint32_t prefetch_int_clr_used : 32;
        };
        volatile uint32_t prefetch_int_clr;
    };
    union
    {
        struct
        {
            volatile uint32_t prefetch_int_mask_used : 32;
        };
        volatile uint32_t prefetch_int_mask;
    };
    union
    {
        struct
        {
            volatile uint32_t prefetch_int_sts_used : 32;
        };
        volatile uint32_t prefetch_int_sts;
    };
    union
    {
        struct
        {
            volatile uint32_t lazystore_int_clr_used : 32;
        };
        volatile uint32_t lazystore_int_clr;
    };
    union
    {
        struct
        {
            volatile uint32_t lazystore_int_mask_used : 32;
        };
        volatile uint32_t lazystore_int_mask;
    };
    union
    {
        struct
        {
            volatile uint32_t lazystore_int_sts_used : 32;
        };
        volatile uint32_t lazystore_int_sts;
    };
    volatile uint32_t rsvd15;
    volatile uint32_t rsvd16;
    volatile uint32_t rsvd17;
    volatile uint32_t rsvd18;
    volatile uint32_t rsvd19;
    volatile uint32_t rsvd20;
    volatile uint32_t rsvd21;
    volatile uint32_t rsvd22;
    volatile uint32_t rsvd23;
    volatile uint32_t rsvd24;
    volatile uint32_t rsvd25;
    volatile uint32_t rsvd26;
    volatile uint32_t rsvd27;
    volatile uint32_t rsvd28;
    volatile uint32_t rsvd29;
    volatile uint32_t rsvd30;
    volatile uint32_t rsvd31;
    volatile uint32_t rsvd32;
    volatile uint32_t rsvd33;
    union
    {
        struct
        {
            volatile uint32_t ipu_int_irq_mask_cmdq_used : 32;
        };
        volatile uint32_t ipu_int_irq_mask_cmdq;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_int_irq_raw_sts_cmdq_used : 32;
        };
        volatile uint32_t ipu_int_irq_raw_sts_cmdq;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_int_irq_sts_cmdq_used : 32;
        };
        volatile uint32_t ipu_int_irq_sts_cmdq;
    };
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
    volatile uint32_t rsvd55;
    volatile uint32_t rsvd56;
    volatile uint32_t rsvd57;
    volatile uint32_t rsvd58;
    volatile uint32_t rsvd59;
    volatile uint32_t rsvd60;
    volatile uint32_t rsvd61;
    volatile uint32_t rsvd62;
    volatile uint32_t rsvd63;
    volatile uint32_t rsvd64;
    volatile uint32_t rsvd65;
    volatile uint32_t rsvd66;
    union
    {
        struct
        {
            volatile uint32_t int_irq_mask_cmdq_used : 32;
        };
        volatile uint32_t int_irq_mask_cmdq;
    };
    union
    {
        struct
        {
            volatile uint32_t int_irq_raw_sts_cmdq_used : 32;
        };
        volatile uint32_t int_irq_raw_sts_cmdq;
    };
    union
    {
        struct
        {
            volatile uint32_t int_irq_sts_cmdq_used : 32;
        };
        volatile uint32_t int_irq_sts_cmdq;
    };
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
    volatile uint32_t rsvd79;
    volatile uint32_t rsvd80;
    volatile uint32_t rsvd81;
    volatile uint32_t rsvd82;
    volatile uint32_t rsvd83;
    volatile uint32_t rsvd84;
    volatile uint32_t rsvd85;
    volatile uint32_t rsvd86;
    union
    {
        struct
        {
            volatile uint32_t ipu_top_clkgen_force_on_used : 32;
        };
        volatile uint32_t ipu_top_clkgen_force_on;
    };
    union
    {
        struct
        {
            volatile uint32_t block_num_w : 8;
            volatile uint32_t block_num_h : 8;
            volatile uint32_t block_num_rsvd_3 : 16;
        };
        volatile uint32_t block_num;
    };
    union
    {
        struct
        {
            volatile uint32_t multi_trig_cond_sel_used : 1;
            volatile uint32_t multi_trig_cond_sel_rsvd_2 : 31;
        };
        volatile uint32_t multi_trig_cond_sel;
    };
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
    volatile uint32_t rsvd111;
    volatile uint32_t rsvd112;
    volatile uint32_t rsvd113;
    volatile uint32_t rsvd114;
    volatile uint32_t rsvd115;
    volatile uint32_t rsvd116;
    volatile uint32_t rsvd117;
    volatile uint32_t rsvd118;
    volatile uint32_t rsvd119;
    volatile uint32_t rsvd120;
    volatile uint32_t rsvd121;
    volatile uint32_t rsvd122;
    volatile uint32_t rsvd123;
    volatile uint32_t rsvd124;
    volatile uint32_t rsvd125;
    volatile uint32_t rsvd126;
    volatile uint32_t rsvd127;
    volatile uint32_t rsvd128;
    volatile uint32_t rsvd129;
    volatile uint32_t rsvd130;
    volatile uint32_t rsvd131;
    volatile uint32_t rsvd132;
    volatile uint32_t rsvd133;
    volatile uint32_t rsvd134;
    volatile uint32_t rsvd135;
    volatile uint32_t rsvd136;
    volatile uint32_t rsvd137;
    volatile uint32_t rsvd138;
    volatile uint32_t rsvd139;
    volatile uint32_t rsvd140;
    volatile uint32_t rsvd141;
    volatile uint32_t rsvd142;
    volatile uint32_t rsvd143;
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
