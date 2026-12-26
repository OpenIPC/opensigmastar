#ifndef _REG_IPU_DMA_PARA_H_
#define _REG_IPU_DMA_PARA_H_

typedef struct _reg_ipu_dma_para0_ reg_ipu_dma_para;
typedef struct _reg_ipu_lazystore_param_ reg_ipu_lazystore_para;
typedef struct _reg_ipu_prefetch_param_ reg_ipu_prefetch_para;

#include "ipu_std_datatype.h"

struct _reg_ipu_dma_para0_
{
    union
    {
        struct
        {
            volatile uint32_t sw_reset1 : 1;
            volatile uint32_t sw_reset2 : 1;
            volatile uint32_t sw_reset_pixel : 1;
            volatile uint32_t sw_reset_rsvd_4 : 29;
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
            volatile uint32_t time_out_irqle_status : 1;
            volatile uint32_t time_out_irql0_status : 1;
            volatile uint32_t time_out_irql1_status : 1;
            volatile uint32_t time_out_irql2_status : 1;
            volatile uint32_t time_out_irqse_status : 1;
            volatile uint32_t time_out_irqs0_status : 1;
            volatile uint32_t time_out_irqs1_status : 1;
            volatile uint32_t time_out_irq_status_rsvd_8 : 25;
        };
        volatile uint32_t time_out_irq_status;
    };
    union
    {
        struct
        {
            volatile uint32_t time_out_irqle_mask : 1;
            volatile uint32_t time_out_irql0_mask : 1;
            volatile uint32_t time_out_irql1_mask : 1;
            volatile uint32_t time_out_irql2_mask : 1;
            volatile uint32_t time_out_irqse_mask : 1;
            volatile uint32_t time_out_irqs0_mask : 1;
            volatile uint32_t time_out_irqs1_mask : 1;
            volatile uint32_t time_out_irq_mask_rsvd_8 : 25;
        };
        volatile uint32_t time_out_irq_mask;
    };
    union
    {
        struct
        {
            volatile uint32_t time_out_irqle_clear : 1;
            volatile uint32_t time_out_irql0_clear : 1;
            volatile uint32_t time_out_irql1_clear : 1;
            volatile uint32_t time_out_irql2_clear : 1;
            volatile uint32_t time_out_irqse_clear : 1;
            volatile uint32_t time_out_irqs0_clear : 1;
            volatile uint32_t time_out_irqs1_clear : 1;
            volatile uint32_t time_out_irq_clear_rsvd_8 : 25;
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
            volatile uint32_t l2dma_clk_force_on : 1;
            volatile uint32_t l2dma_load_clk_force_on : 1;
            volatile uint32_t l2dma_load_data_clk_force_on : 1;
            volatile uint32_t l2dma_load_cmd_clk_force_on : 1;
            volatile uint32_t l2dma_load_rd_clk_force_on : 1;
            volatile uint32_t l2dma_load_wr_clk_force_on : 1;
            volatile uint32_t l2dma_load_pixel_clk_force_on : 1;
            volatile uint32_t l2dma_store_clk_force_on : 1;
            volatile uint32_t l2dma_store_data_clk_force_on : 1;
            volatile uint32_t l2dma_store_cmd_clk_force_on : 1;
            volatile uint32_t l2dma_store_rd_clk_force_on : 1;
            volatile uint32_t l2dma_store_wr_clk_force_on : 1;
            volatile uint32_t l2dma_mmu_clk_force_on : 1;
            volatile uint32_t l2dma_clk_force_rsvd_14 : 19;
        };
        volatile uint32_t l2dma_clk_force;
    };
    union
    {
        struct
        {
            volatile uint32_t l2dma_load_debug_count_clr : 4;
            volatile uint32_t l2dma_load_debug_ar_clr : 4;
            volatile uint32_t l2dma_load_debug_are_lid_clr : 4;
            volatile uint32_t l2dma_load_debug_ari0_lid_clr : 4;
            volatile uint32_t l2dma_load_debug_ari1_lid_clr : 4;
            volatile uint32_t l2dma_load_debug_ari2_lid_clr : 4;
            volatile uint32_t l2dma_store_debug_count_clr : 2;
            volatile uint32_t debug_clr_rsvd_8 : 6;
        };
        volatile uint32_t debug_clr;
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
    volatile uint32_t rsvd0;
    volatile uint32_t rsvd1;
    volatile uint32_t rsvd2;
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
            volatile uint32_t burst_ost_num_load_e : 6;
            volatile uint32_t ost_set_rsvd_2 : 2;
            volatile uint32_t burst_ost_num_load_i : 4;
            volatile uint32_t ost_set_rsvd_4 : 4;
            volatile uint32_t burst_ost_num_store_e : 6;
            volatile uint32_t ost_set_rsvd_6 : 2;
            volatile uint32_t burst_ost_num_store_i : 4;
            volatile uint32_t ost_set_rsvd_8 : 4;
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
            volatile uint32_t burst_len_set_mmu : 3;
            volatile uint32_t burst_len_set_rsvd_6 : 1;
            volatile uint32_t burst_len_set_log : 3;
            volatile uint32_t burst_len_set_rsvd_8 : 17;
        };
        volatile uint32_t burst_len_set;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_ipu_log_pri : 2;
            volatile uint32_t task_pri_rsvd_2 : 2;
            volatile uint32_t dma_mmu_fetch_pri : 2;
            volatile uint32_t task_pri_rsvd_4 : 26;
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
            volatile uint32_t l3_cfg_size_used : 23;
            volatile uint32_t l3_cfg_size_rsvd_2 : 9;
        };
        volatile uint32_t l3_cfg_size;
    };
    union
    {
        struct
        {
            volatile uint32_t l3_mem_base_used : 23;
            volatile uint32_t l3_mem_base_rsvd_2 : 9;
        };
        volatile uint32_t l3_mem_base;
    };
    volatile uint32_t rsvd55;
    union
    {
        struct
        {
            volatile uint32_t qs_en_load : 4;
            volatile uint32_t qs_en_store : 4;
            volatile uint32_t qs_en_rsvd_3 : 24;
        };
        volatile uint32_t qs_en;
    };
    union
    {
        struct
        {
            volatile uint32_t ost_set_load_on : 1;
            volatile uint32_t ost_set_chnl_rsvd_2 : 3;
            volatile uint32_t ost_set_load_i0 : 4;
            volatile uint32_t ost_set_load_i1 : 4;
            volatile uint32_t ost_set_load_i2 : 4;
            volatile uint32_t ost_set_store_on : 1;
            volatile uint32_t ost_set_chnl_rsvd_7 : 3;
            volatile uint32_t ost_set_store_i0 : 4;
            volatile uint32_t ost_set_store_i1 : 4;
            volatile uint32_t ost_set_chnl_rsvd_10 : 4;
        };
        volatile uint32_t ost_set_chnl;
    };
    union
    {
        struct
        {
            volatile uint32_t burst_set_load_on : 1;
            volatile uint32_t burst_set_chnl_rsvd_2 : 3;
            volatile uint32_t burst_set_load_0 : 3;
            volatile uint32_t burst_set_chnl_rsvd_4 : 1;
            volatile uint32_t burst_set_load_1 : 3;
            volatile uint32_t burst_set_chnl_rsvd_6 : 1;
            volatile uint32_t burst_set_load_2 : 3;
            volatile uint32_t burst_set_chnl_rsvd_8 : 1;
            volatile uint32_t burst_set_store_on : 1;
            volatile uint32_t burst_set_chnl_rsvd_10 : 3;
            volatile uint32_t burst_set_store_0 : 3;
            volatile uint32_t burst_set_chnl_rsvd_12 : 1;
            volatile uint32_t burst_set_store_1 : 3;
            volatile uint32_t burst_set_chnl_rsvd_14 : 5;
        };
        volatile uint32_t burst_set_chnl;
    };
    volatile uint32_t rsvd56;
    union
    {
        struct
        {
            volatile uint32_t qs_emi_off_load : 1;
            volatile uint32_t qs_emi_off_store : 1;
            volatile uint32_t qs_emi_off_rsvd_3 : 30;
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
            volatile uint32_t reg_cm_post_shift : 4;
            volatile uint32_t reg_cm_pre_shift : 4;
            volatile uint32_t reg_cm_shift_rsvd_3 : 24;
        };
        volatile uint32_t reg_cm_shift;
    };
    union
    {
        struct
        {
            volatile uint32_t bayer_shift_q0_used : 2;
            volatile uint32_t bayer_shift_sel_q0 : 1;
            volatile uint32_t bayer_shift_q0_rsvd_3 : 29;
        };
        volatile uint32_t bayer_shift_q0;
    };
    union
    {
        struct
        {
            volatile uint32_t bayer_shift_q1_used : 2;
            volatile uint32_t bayer_shift_sel_q1 : 1;
            volatile uint32_t bayer_shift_q1_rsvd_3 : 29;
        };
        volatile uint32_t bayer_shift_q1;
    };
    union
    {
        struct
        {
            volatile uint32_t bayer_shift_q2_used : 2;
            volatile uint32_t bayer_shift_sel_q2 : 1;
            volatile uint32_t bayer_shift_q2_rsvd_3 : 29;
        };
        volatile uint32_t bayer_shift_q2;
    };
    union
    {
        struct
        {
            volatile uint32_t bayer_shift_q3_used : 2;
            volatile uint32_t bayer_shift_sel_q3 : 1;
            volatile uint32_t bayer_shift_q3_rsvd_3 : 29;
        };
        volatile uint32_t bayer_shift_q3;
    };
    union
    {
        struct
        {
            volatile uint32_t bias_trig_used : 1;
            volatile uint32_t bias_tag_en : 1;
            volatile uint32_t bias_trig_rsvd_3 : 14;
            volatile uint32_t bias_tag : 16;
        };
        volatile uint32_t bias_trig;
    };
    union
    {
        struct
        {
            volatile uint32_t bias_param_0_used : 32;
        };
        volatile uint32_t bias_param_0;
    };
    union
    {
        struct
        {
            volatile uint32_t bias_param_1_used : 10;
            volatile uint32_t bias_br : 4;
            volatile uint32_t bias_param_1_rsvd_3 : 18;
        };
        volatile uint32_t bias_param_1;
    };
    union
    {
        struct
        {
            volatile uint32_t bias_param_2_used : 32;
        };
        volatile uint32_t bias_param_2;
    };
    union
    {
        struct
        {
            volatile uint32_t bias_param_3_used : 32;
        };
        volatile uint32_t bias_param_3;
    };
    union
    {
        struct
        {
            volatile uint32_t bias_param_4_used : 32;
        };
        volatile uint32_t bias_param_4;
    };
    union
    {
        struct
        {
            volatile uint32_t bias_param_5_used : 32;
        };
        volatile uint32_t bias_param_5;
    };
    union
    {
        struct
        {
            volatile uint32_t bias_param_6_used : 32;
        };
        volatile uint32_t bias_param_6;
    };
    union
    {
        struct
        {
            volatile uint32_t bias_crc_l_used : 32;
        };
        volatile uint32_t bias_crc_l;
    };
    union
    {
        struct
        {
            volatile uint32_t bias_crc_h_used : 25;
            volatile uint32_t bias_crc_h_rsvd_2 : 7;
        };
        volatile uint32_t bias_crc_h;
    };
    union
    {
        struct
        {
            volatile uint32_t ar_order_en_used : 3;
            volatile uint32_t ar_order_en_rsvd_2 : 29;
        };
        volatile uint32_t ar_order_en;
    };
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
    union
    {
        struct
        {
            volatile uint32_t rd_emi_ost_set : 7;
            volatile uint32_t rd_emi_ost_cfg_open : 1;
            volatile uint32_t wr_emi_ost_set : 7;
            volatile uint32_t wr_emi_ost_cfg_open : 1;
            volatile uint32_t rd_imi_ost_set : 7;
            volatile uint32_t rd_imi_ost_cfg_open : 1;
            volatile uint32_t wr_imi_ost_set : 7;
            volatile uint32_t wr_imi_ost_cfg_open : 1;
        };
        volatile uint32_t l3dma_common_ost;
    };
    union
    {
        struct
        {
            volatile uint32_t arbiter_clk_force_on : 1;
            volatile uint32_t l3dma_common_clk_force_rsvd_2 : 31;
        };
        volatile uint32_t l3dma_common_clk_force;
    };
    union
    {
        struct
        {
            volatile uint32_t rd_emi_burst_mode : 3;
            volatile uint32_t wr_emi_burst_mode : 3;
            volatile uint32_t rd_imi_burst_mode : 3;
            volatile uint32_t wr_imi_burst_mode : 3;
            volatile uint32_t rd_emi_burst_mode_dy_inst : 3;
            volatile uint32_t rd_emi_burst_mode_st_inst : 3;
            volatile uint32_t l3dma_burst_mode_rsvd_7 : 14;
        };
        volatile uint32_t l3dma_burst_mode;
    };
    union
    {
        struct
        {
            volatile uint32_t rd_pri_dy_inst : 2;
            volatile uint32_t rd_pri_st_inst : 2;
            volatile uint32_t l3dma_split_mode_rsvd_3 : 28;
        };
        volatile uint32_t l3dma_split_mode;
    };
    union
    {
        struct
        {
            volatile uint32_t imi_cfg_size : 23;
            volatile uint32_t l3dma_imi_cfg_size_rsvd_2 : 9;
        };
        volatile uint32_t l3dma_imi_cfg_size;
    };
    union
    {
        struct
        {
            volatile uint32_t imi_base_addr : 23;
            volatile uint32_t l3dma_imi_base_addr_rsvd_2 : 9;
        };
        volatile uint32_t l3dma_imi_base_addr;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_imi_cfg_size : 23;
            volatile uint32_t l3dma_inst_imi_cfg_size_rsvd_2 : 9;
        };
        volatile uint32_t l3dma_inst_imi_cfg_size;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_imi_base_addr : 23;
            volatile uint32_t l3dma_inst_imi_base_addr_rsvd_2 : 9;
        };
        volatile uint32_t l3dma_inst_imi_base_addr;
    };
    union
    {
        struct
        {
            volatile uint32_t rd_emi_qos : 2;
            volatile uint32_t wr_emi_qos : 2;
            volatile uint32_t rd_imi_qos : 2;
            volatile uint32_t wr_imi_qos : 2;
            volatile uint32_t rd_emi_qos_dy_inst : 2;
            volatile uint32_t rd_emi_qos_st_inst : 2;
            volatile uint32_t l3dma_qos_rsvd_7 : 20;
        };
        volatile uint32_t l3dma_qos;
    };
    union
    {
        struct
        {
            volatile uint32_t load_clk_force_on : 2;
            volatile uint32_t store_clk_force_on : 1;
            volatile uint32_t l3dma_top_clk_force : 1;
            volatile uint32_t l3dma_clk_force_rsvd_4 : 28;
        };
        volatile uint32_t l3dma_clk_force;
    };
    union
    {
        struct
        {
            volatile uint32_t l3dma_load_isa_idle : 1;
            volatile uint32_t l3dma_load_inst_idle : 1;
            volatile uint32_t l3dma_store_isa_idle : 1;
            volatile uint32_t l3dma_store_log_idle : 1;
            volatile uint32_t prefch_channel_idle : 1;
            volatile uint32_t lazystore_channel_idle : 1;
            volatile uint32_t l3dma_idle : 1;
            volatile uint32_t l3dma_load_inst_idle1 : 1;
            volatile uint32_t l3dma_status_rsvd_9 : 24;
        };
        volatile uint32_t l3dma_status;
    };
    union
    {
        struct
        {
            volatile uint32_t l3dma_dy_inst_dy_pri_en : 1;
            volatile uint32_t l3dma_st_inst_dy_pri_en : 1;
            volatile uint32_t l3dma_l3tol1_dy_pri_en : 1;
            volatile uint32_t prefch_emi_dy_pri_en : 1;
            volatile uint32_t prefch_imi_dy_pri_en : 1;
            volatile uint32_t lazystore_emi_dy_pri_en : 1;
            volatile uint32_t lazystore_imi_dy_pri_en : 1;
            volatile uint32_t l3dma_dyn_pri_ctrl_rsvd_8 : 9;
            volatile uint32_t l3dma_dy_inst_dy_pri_force : 1;
            volatile uint32_t l3dma_st_inst_dy_pri_force : 1;
            volatile uint32_t l3dma_l3tol1_dy_pri_force : 1;
            volatile uint32_t prefch_emi_dy_pri_force : 1;
            volatile uint32_t prefch_imi_dy_pri_force : 1;
            volatile uint32_t lazystore_emi_dy_pri_force : 1;
            volatile uint32_t lazystore_imi_dy_pri_force : 1;
            volatile uint32_t l3dma_dyn_pri_ctrl_rsvd_16 : 9;
        };
        volatile uint32_t l3dma_dyn_pri_ctrl;
    };
    union
    {
        struct
        {
            volatile uint32_t l3dma_rd_emi_qos_en : 4;
            volatile uint32_t l3dma_wr_emi_qos_en : 4;
            volatile uint32_t l3dma_rd_imi_qos_en : 4;
            volatile uint32_t l3dma_wr_imi_qos_en : 4;
            volatile uint32_t l3dma_qos_en_rsvd_5 : 16;
        };
        volatile uint32_t l3dma_qos_en;
    };
    volatile uint32_t rsvd83;
    volatile uint32_t rsvd84;
    volatile uint32_t rsvd85;
    volatile uint32_t rsvd86;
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
    union
    {
        struct
        {
            volatile uint32_t reg_crc_axi_clr_en : 1;
            volatile uint32_t reg_emi_crc_clr_rsvd_2 : 31;
        };
        volatile uint32_t reg_emi_crc_clr;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_crc_axi_result_q0 : 12;
            volatile uint32_t emi_crc_rsvd_2 : 4;
            volatile uint32_t reg_crc_axi_result_q4 : 12;
            volatile uint32_t emi_crc_rsvd_4 : 4;
        };
        volatile uint32_t emi_crc;
    };
    volatile uint32_t rsvd102;
    volatile uint32_t rsvd103;
    volatile uint32_t rsvd104;
    volatile uint32_t rsvd105;
    volatile uint32_t rsvd106;
    volatile uint32_t rsvd107;
    volatile uint32_t rsvd108;
    volatile uint32_t rsvd109;
    volatile uint32_t rsvd110;
    union
    {
        struct
        {
            volatile uint32_t emi_port_sel_used : 1;
            volatile uint32_t emi_port_sel_rsvd_2 : 31;
        };
        volatile uint32_t emi_port_sel;
    };
    union
    {
        struct
        {
            volatile uint32_t emi_read_clk_force_on : 1;
            volatile uint32_t dma_wp_clk_force_rsvd_2 : 31;
        };
        volatile uint32_t dma_wp_clk_force;
    };
    union
    {
        struct
        {
            volatile uint32_t mmu_page_size_used : 2;
            volatile uint32_t mmu_page_size_rsvd_2 : 30;
        };
        volatile uint32_t mmu_page_size;
    };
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
    union
    {
        struct
        {
            volatile uint32_t prefch_busy_cnt : 2;
            volatile uint32_t prefch1_busy_cnt : 2;
            volatile uint32_t l3dma_prefch_busy_cnt_rsvd_3 : 28;
        };
        volatile uint32_t l3dma_prefch_busy_cnt;
    };
    union
    {
        struct
        {
            volatile uint32_t prefch_src_addr : 32;
        };
        volatile uint32_t l3dma_prefch_cfg_0;
    };
    union
    {
        struct
        {
            volatile uint32_t prefch_len : 16;
            volatile uint32_t prefch_dst_pri : 3;
            volatile uint32_t prefch_src_pri : 3;
            volatile uint32_t l3dma_prefch_cfg_1_rsvd_4 : 10;
        };
        volatile uint32_t l3dma_prefch_cfg_1;
    };
    union
    {
        struct
        {
            volatile uint32_t prefch_dst_addr : 21;
            volatile uint32_t l3dma_prefch_cfg_2_rsvd_2 : 11;
        };
        volatile uint32_t l3dma_prefch_cfg_2;
    };
    union
    {
        struct
        {
            volatile uint32_t prefch_trig : 1;
            volatile uint32_t prefch_tag_en : 1;
            volatile uint32_t l3dma_prefch_cfg_3_rsvd_3 : 14;
            volatile uint32_t prefch_tag : 16;
        };
        volatile uint32_t l3dma_prefch_cfg_3;
    };
    union
    {
        struct
        {
            volatile uint32_t prefch1_src_addr : 32;
        };
        volatile uint32_t l3dma_prefch1_cfg_0;
    };
    union
    {
        struct
        {
            volatile uint32_t prefch1_len : 16;
            volatile uint32_t prefch1_dst_pri : 3;
            volatile uint32_t prefch1_src_pri : 3;
            volatile uint32_t l3dma_prefch1_cfg_1_rsvd_4 : 10;
        };
        volatile uint32_t l3dma_prefch1_cfg_1;
    };
    union
    {
        struct
        {
            volatile uint32_t prefch1_dst_addr : 21;
            volatile uint32_t l3dma_prefch1_cfg_2_rsvd_2 : 11;
        };
        volatile uint32_t l3dma_prefch1_cfg_2;
    };
    union
    {
        struct
        {
            volatile uint32_t prefch1_trig : 1;
            volatile uint32_t prefch1_tag_en : 1;
            volatile uint32_t l3dma_prefch1_cfg_3_rsvd_3 : 14;
            volatile uint32_t prefch1_tag : 16;
        };
        volatile uint32_t l3dma_prefch1_cfg_3;
    };
    union
    {
        struct
        {
            volatile uint32_t prefch1_tag_1 : 16;
            volatile uint32_t prefch1_tag_2 : 16;
        };
        volatile uint32_t l3dma_prefch1_cfg_4;
    };
    union
    {
        struct
        {
            volatile uint32_t prefch1_src_addr_1 : 32;
        };
        volatile uint32_t l3dma_prefch1_cfg_5;
    };
    union
    {
        struct
        {
            volatile uint32_t prefch1_src_addr_2 : 32;
        };
        volatile uint32_t l3dma_prefch1_cfg_6;
    };
    union
    {
        struct
        {
            volatile uint32_t prefch1_len_1 : 16;
            volatile uint32_t prefch1_len_2 : 16;
        };
        volatile uint32_t l3dma_prefch1_cfg_7;
    };
    union
    {
        struct
        {
            volatile uint32_t prefch_rd_emi_burst_mode : 3;
            volatile uint32_t prefch_wr_imi_burst_mode : 3;
            volatile uint32_t l3dma_prefch_burst_mode_rsvd_3 : 26;
        };
        volatile uint32_t l3dma_prefch_burst_mode;
    };
    union
    {
        struct
        {
            volatile uint32_t prefch_rd_emi_qos : 2;
            volatile uint32_t prefch_wr_imi_qos : 2;
            volatile uint32_t l3dma_prefch_qos_rsvd_3 : 28;
        };
        volatile uint32_t l3dma_prefch_qos;
    };
    union
    {
        struct
        {
            volatile uint32_t prefch_load_clk_force_on : 1;
            volatile uint32_t l3dma_prefch_clk_force_rsvd_2 : 31;
        };
        volatile uint32_t l3dma_prefch_clk_force;
    };
    union
    {
        struct
        {
            volatile uint32_t fbd_sw_rst : 1;
            volatile uint32_t fbc_sw_rst : 1;
            volatile uint32_t fbdc_sw_rst_rsvd_3 : 14;
            volatile uint32_t fbd_idle : 1;
            volatile uint32_t fbc_idle : 1;
            volatile uint32_t fbdc_sw_rst_rsvd_6 : 14;
        };
        volatile uint32_t fbdc_sw_rst;
    };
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
    volatile uint32_t rsvd144;
    volatile uint32_t rsvd145;
    volatile uint32_t rsvd146;
    volatile uint32_t rsvd147;
    volatile uint32_t rsvd148;
    volatile uint32_t rsvd149;
    volatile uint32_t rsvd150;
    volatile uint32_t rsvd151;
    volatile uint32_t rsvd152;
    volatile uint32_t rsvd153;
    volatile uint32_t rsvd154;
    volatile uint32_t rsvd155;
    volatile uint32_t rsvd156;
    volatile uint32_t rsvd157;
    volatile uint32_t rsvd158;
    volatile uint32_t rsvd159;
    volatile uint32_t rsvd160;
    volatile uint32_t rsvd161;
    volatile uint32_t rsvd162;
    volatile uint32_t rsvd163;
    volatile uint32_t rsvd164;
    volatile uint32_t rsvd165;
    volatile uint32_t rsvd166;
    volatile uint32_t rsvd167;
    volatile uint32_t rsvd168;
    volatile uint32_t rsvd169;
    volatile uint32_t rsvd170;
    volatile uint32_t rsvd171;
    volatile uint32_t rsvd172;
    volatile uint32_t rsvd173;
    volatile uint32_t rsvd174;
    volatile uint32_t rsvd175;
    union
    {
        struct
        {
            volatile uint32_t prefetch_trig_0 : 1;
            volatile uint32_t prefetch_trig_1 : 1;
            volatile uint32_t prefetch_trig_2 : 1;
            volatile uint32_t prefetch_trig_3 : 1;
            volatile uint32_t prefetch_trig_rsvd_5 : 28;
        };
        volatile uint32_t prefetch_trig;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_prefetch_len_0 : 16;
            volatile uint32_t ch0_prefetch_len_1_0 : 16;
        };
        volatile uint32_t ch0_prefetch_pd0;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_prefetch_len_1_1 : 16;
            volatile uint32_t ch0_prefetch_len_1_2 : 16;
        };
        volatile uint32_t ch0_prefetch_pd1;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_prefetch_len_2 : 16;
            volatile uint32_t ch0_prefetch_len_3 : 16;
        };
        volatile uint32_t ch0_prefetch_pd2;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_prefetch_str_0 : 16;
            volatile uint32_t ch0_prefetch_pd3_rsvd_2 : 16;
        };
        volatile uint32_t ch0_prefetch_pd3;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_prefetch_str_1_0 : 32;
        };
        volatile uint32_t ch0_prefetch_pd4;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_prefetch_str_1_1 : 32;
        };
        volatile uint32_t ch0_prefetch_pd5;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_prefetch_str_1_2 : 32;
        };
        volatile uint32_t ch0_prefetch_pd6;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_prefetch_str_1_offset_h1_h0 : 32;
        };
        volatile uint32_t ch0_prefetch_pd7;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_prefetch_str_1_offset_h2_h0 : 32;
        };
        volatile uint32_t ch0_prefetch_pd8;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_prefetch_str_2_0 : 32;
        };
        volatile uint32_t ch0_prefetch_pd9;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_prefetch_str_2_1 : 32;
        };
        volatile uint32_t ch0_prefetch_pd10;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_prefetch_str_2_2 : 32;
        };
        volatile uint32_t ch0_prefetch_pd11;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_prefetch_emi_start_addr_l : 32;
        };
        volatile uint32_t ch0_prefetch_pd12;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_prefetch_imi_start_addr : 16;
            volatile uint32_t ch0_prefetch_pixel_num : 16;
        };
        volatile uint32_t ch0_prefetch_pd13;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_prefetch_imi_base_addr : 16;
            volatile uint32_t ch0_prefetch_padding_num_2 : 8;
            volatile uint32_t ch0_prefetch_pd14_rsvd_3 : 4;
            volatile uint32_t ch0_prefetch_emi_start_addr_h : 4;
        };
        volatile uint32_t ch0_prefetch_pd14;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_prefetch_line : 4;
            volatile uint32_t ch0_prefetch_imi_pri : 3;
            volatile uint32_t ch0_prefetch_emi_pri : 3;
            volatile uint32_t ch0_prefetch_extract : 2;
            volatile uint32_t ch0_prefetch_merge_mode : 2;
            volatile uint32_t ch0_prefetch_fbd_mode : 1;
            volatile uint32_t ch0_prefetch_padding_num_0 : 8;
            volatile uint32_t ch0_prefetch_padding_num_1 : 8;
            volatile uint32_t ch0_prefetch_pd15_rsvd_9 : 1;
        };
        volatile uint32_t ch0_prefetch_pd15;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_prefetch_ring_start_addr_l : 32;
        };
        volatile uint32_t ch0_prefetch_pd16;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_prefetch_is_ring_mode : 1;
            volatile uint32_t ch0_prefetch_is_isp_pipe : 1;
            volatile uint32_t ch0_prefetch_ring_buffer_size : 24;
            volatile uint32_t ch0_prefetch_pd17_rsvd_4 : 2;
            volatile uint32_t ch0_prefetch_ring_start_addr_h : 4;
        };
        volatile uint32_t ch0_prefetch_pd17;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_prefetch_image_height : 16;
            volatile uint32_t ch0_prefetch_ov_0 : 8;
            volatile uint32_t ch0_prefetch_ov_1t : 8;
        };
        volatile uint32_t ch0_prefetch_pd18;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_prefetch_clk_force_on : 1;
            volatile uint32_t ch0_prefetch_pd19_rsvd_2 : 3;
            volatile uint32_t ch0_prefetch_zero : 1;
            volatile uint32_t ch0_prefetch_param_remap : 1;
            volatile uint32_t ch0_prefetch_ff_zero_mask : 1;
            volatile uint32_t ch0_prefetch_ff_remap_mask : 1;
            volatile uint32_t ch0_prefetch_sf_zero_mask : 1;
            volatile uint32_t ch0_prefetch_sf_remap_mask : 1;
            volatile uint32_t ch0_prefetch_pd19_rsvd_9 : 6;
            volatile uint32_t ch0_prefetch_int_limit : 8;
            volatile uint32_t ch0_prefetch_ov_1b : 8;
        };
        volatile uint32_t ch0_prefetch_pd19;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_prefetch_len_0 : 16;
            volatile uint32_t ch1_prefetch_len_1_0 : 16;
        };
        volatile uint32_t ch1_prefetch_pd0;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_prefetch_len_1_1 : 16;
            volatile uint32_t ch1_prefetch_len_1_2 : 16;
        };
        volatile uint32_t ch1_prefetch_pd1;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_prefetch_len_2 : 16;
            volatile uint32_t ch1_prefetch_len_3 : 16;
        };
        volatile uint32_t ch1_prefetch_pd2;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_prefetch_str_0 : 16;
            volatile uint32_t ch1_prefetch_pd3_rsvd_2 : 16;
        };
        volatile uint32_t ch1_prefetch_pd3;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_prefetch_str_1_0 : 32;
        };
        volatile uint32_t ch1_prefetch_pd4;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_prefetch_str_1_1 : 32;
        };
        volatile uint32_t ch1_prefetch_pd5;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_prefetch_str_1_2 : 32;
        };
        volatile uint32_t ch1_prefetch_pd6;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_prefetch_str_1_offset_h1_h0 : 32;
        };
        volatile uint32_t ch1_prefetch_pd7;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_prefetch_str_1_offset_h2_h0 : 32;
        };
        volatile uint32_t ch1_prefetch_pd8;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_prefetch_str_2_0 : 32;
        };
        volatile uint32_t ch1_prefetch_pd9;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_prefetch_str_2_1 : 32;
        };
        volatile uint32_t ch1_prefetch_pd10;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_prefetch_str_2_2 : 32;
        };
        volatile uint32_t ch1_prefetch_pd11;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_prefetch_emi_start_addr_l : 32;
        };
        volatile uint32_t ch1_prefetch_pd12;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_prefetch_imi_start_addr : 16;
            volatile uint32_t ch1_prefetch_pixel_num : 16;
        };
        volatile uint32_t ch1_prefetch_pd13;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_prefetch_imi_base_addr : 16;
            volatile uint32_t ch1_prefetch_padding_num_2 : 8;
            volatile uint32_t ch1_prefetch_pd14_rsvd_3 : 4;
            volatile uint32_t ch1_prefetch_emi_start_addr_h : 4;
        };
        volatile uint32_t ch1_prefetch_pd14;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_prefetch_line : 4;
            volatile uint32_t ch1_prefetch_imi_pri : 3;
            volatile uint32_t ch1_prefetch_emi_pri : 3;
            volatile uint32_t ch1_prefetch_extract : 2;
            volatile uint32_t ch1_prefetch_merge_mode : 2;
            volatile uint32_t ch1_prefetch_fbd_mode : 1;
            volatile uint32_t ch1_prefetch_padding_num_0 : 8;
            volatile uint32_t ch1_prefetch_padding_num_1 : 8;
            volatile uint32_t ch1_prefetch_pd15_rsvd_9 : 1;
        };
        volatile uint32_t ch1_prefetch_pd15;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_prefetch_ring_start_addr_l : 32;
        };
        volatile uint32_t ch1_prefetch_pd16;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_prefetch_is_ring_mode : 1;
            volatile uint32_t ch1_prefetch_is_isp_pipe : 1;
            volatile uint32_t ch1_prefetch_ring_buffer_size : 24;
            volatile uint32_t ch1_prefetch_pd17_rsvd_4 : 2;
            volatile uint32_t ch1_prefetch_ring_start_addr_h : 4;
        };
        volatile uint32_t ch1_prefetch_pd17;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_prefetch_image_height : 16;
            volatile uint32_t ch1_prefetch_ov_0 : 8;
            volatile uint32_t ch1_prefetch_ov_1t : 8;
        };
        volatile uint32_t ch1_prefetch_pd18;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_prefetch_clk_force_on : 1;
            volatile uint32_t ch1_prefetch_pd19_rsvd_2 : 3;
            volatile uint32_t ch1_prefetch_zero : 1;
            volatile uint32_t ch1_prefetch_param_remap : 1;
            volatile uint32_t ch1_prefetch_ff_zero_mask : 1;
            volatile uint32_t ch1_prefetch_ff_remap_mask : 1;
            volatile uint32_t ch1_prefetch_sf_zero_mask : 1;
            volatile uint32_t ch1_prefetch_sf_remap_mask : 1;
            volatile uint32_t ch1_prefetch_pd19_rsvd_9 : 6;
            volatile uint32_t ch1_prefetch_int_limit : 8;
            volatile uint32_t ch1_prefetch_ov_1b : 8;
        };
        volatile uint32_t ch1_prefetch_pd19;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_prefetch_len_0 : 16;
            volatile uint32_t ch2_prefetch_len_1_0 : 16;
        };
        volatile uint32_t ch2_prefetch_pd0;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_prefetch_len_1_1 : 16;
            volatile uint32_t ch2_prefetch_len_1_2 : 16;
        };
        volatile uint32_t ch2_prefetch_pd1;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_prefetch_len_2 : 16;
            volatile uint32_t ch2_prefetch_len_3 : 16;
        };
        volatile uint32_t ch2_prefetch_pd2;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_prefetch_str_0 : 16;
            volatile uint32_t ch2_prefetch_pd3_rsvd_2 : 16;
        };
        volatile uint32_t ch2_prefetch_pd3;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_prefetch_str_1_0 : 32;
        };
        volatile uint32_t ch2_prefetch_pd4;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_prefetch_str_1_1 : 32;
        };
        volatile uint32_t ch2_prefetch_pd5;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_prefetch_str_1_2 : 32;
        };
        volatile uint32_t ch2_prefetch_pd6;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_prefetch_str_1_offset_h1_h0 : 32;
        };
        volatile uint32_t ch2_prefetch_pd7;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_prefetch_str_1_offset_h2_h0 : 32;
        };
        volatile uint32_t ch2_prefetch_pd8;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_prefetch_str_2_0 : 32;
        };
        volatile uint32_t ch2_prefetch_pd9;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_prefetch_str_2_1 : 32;
        };
        volatile uint32_t ch2_prefetch_pd10;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_prefetch_str_2_2 : 32;
        };
        volatile uint32_t ch2_prefetch_pd11;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_prefetch_emi_start_addr_l : 32;
        };
        volatile uint32_t ch2_prefetch_pd12;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_prefetch_imi_start_addr : 16;
            volatile uint32_t ch2_prefetch_pixel_num : 16;
        };
        volatile uint32_t ch2_prefetch_pd13;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_prefetch_imi_base_addr : 16;
            volatile uint32_t ch2_prefetch_padding_num_2 : 8;
            volatile uint32_t ch2_prefetch_pd14_rsvd_3 : 4;
            volatile uint32_t ch2_prefetch_emi_start_addr_h : 4;
        };
        volatile uint32_t ch2_prefetch_pd14;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_prefetch_line : 4;
            volatile uint32_t ch2_prefetch_imi_pri : 3;
            volatile uint32_t ch2_prefetch_emi_pri : 3;
            volatile uint32_t ch2_prefetch_extract : 2;
            volatile uint32_t ch2_prefetch_merge_mode : 2;
            volatile uint32_t ch2_prefetch_fbd_mode : 1;
            volatile uint32_t ch2_prefetch_padding_num_0 : 8;
            volatile uint32_t ch2_prefetch_padding_num_1 : 8;
            volatile uint32_t ch2_prefetch_pd15_rsvd_9 : 1;
        };
        volatile uint32_t ch2_prefetch_pd15;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_prefetch_ring_start_addr_l : 32;
        };
        volatile uint32_t ch2_prefetch_pd16;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_prefetch_is_ring_mode : 1;
            volatile uint32_t ch2_prefetch_is_isp_pipe : 1;
            volatile uint32_t ch2_prefetch_ring_buffer_size : 24;
            volatile uint32_t ch2_prefetch_pd17_rsvd_4 : 2;
            volatile uint32_t ch2_prefetch_ring_start_addr_h : 4;
        };
        volatile uint32_t ch2_prefetch_pd17;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_prefetch_image_height : 16;
            volatile uint32_t ch2_prefetch_ov_0 : 8;
            volatile uint32_t ch2_prefetch_ov_1t : 8;
        };
        volatile uint32_t ch2_prefetch_pd18;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_prefetch_clk_force_on : 1;
            volatile uint32_t ch2_prefetch_pd19_rsvd_2 : 3;
            volatile uint32_t ch2_prefetch_zero : 1;
            volatile uint32_t ch2_prefetch_param_remap : 1;
            volatile uint32_t ch2_prefetch_ff_zero_mask : 1;
            volatile uint32_t ch2_prefetch_ff_remap_mask : 1;
            volatile uint32_t ch2_prefetch_sf_zero_mask : 1;
            volatile uint32_t ch2_prefetch_sf_remap_mask : 1;
            volatile uint32_t ch2_prefetch_pd19_rsvd_9 : 6;
            volatile uint32_t ch2_prefetch_int_limit : 8;
            volatile uint32_t ch2_prefetch_ov_1b : 8;
        };
        volatile uint32_t ch2_prefetch_pd19;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_prefetch_len_0 : 16;
            volatile uint32_t ch3_prefetch_len_1_0 : 16;
        };
        volatile uint32_t ch3_prefetch_pd0;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_prefetch_len_1_1 : 16;
            volatile uint32_t ch3_prefetch_len_1_2 : 16;
        };
        volatile uint32_t ch3_prefetch_pd1;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_prefetch_len_2 : 16;
            volatile uint32_t ch3_prefetch_len_3 : 16;
        };
        volatile uint32_t ch3_prefetch_pd2;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_prefetch_str_0 : 16;
            volatile uint32_t ch3_prefetch_pd3_rsvd_2 : 16;
        };
        volatile uint32_t ch3_prefetch_pd3;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_prefetch_str_1_0 : 32;
        };
        volatile uint32_t ch3_prefetch_pd4;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_prefetch_str_1_1 : 32;
        };
        volatile uint32_t ch3_prefetch_pd5;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_prefetch_str_1_2 : 32;
        };
        volatile uint32_t ch3_prefetch_pd6;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_prefetch_str_1_offset_h1_h0 : 32;
        };
        volatile uint32_t ch3_prefetch_pd7;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_prefetch_str_1_offset_h2_h0 : 32;
        };
        volatile uint32_t ch3_prefetch_pd8;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_prefetch_str_2_0 : 32;
        };
        volatile uint32_t ch3_prefetch_pd9;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_prefetch_str_2_1 : 32;
        };
        volatile uint32_t ch3_prefetch_pd10;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_prefetch_str_2_2 : 32;
        };
        volatile uint32_t ch3_prefetch_pd11;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_prefetch_emi_start_addr_l : 32;
        };
        volatile uint32_t ch3_prefetch_pd12;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_prefetch_imi_start_addr : 16;
            volatile uint32_t ch3_prefetch_pixel_num : 16;
        };
        volatile uint32_t ch3_prefetch_pd13;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_prefetch_imi_base_addr : 16;
            volatile uint32_t ch3_prefetch_padding_num_2 : 8;
            volatile uint32_t ch3_prefetch_pd14_rsvd_3 : 4;
            volatile uint32_t ch3_prefetch_emi_start_addr_h : 4;
        };
        volatile uint32_t ch3_prefetch_pd14;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_prefetch_line : 4;
            volatile uint32_t ch3_prefetch_imi_pri : 3;
            volatile uint32_t ch3_prefetch_emi_pri : 3;
            volatile uint32_t ch3_prefetch_extract : 2;
            volatile uint32_t ch3_prefetch_merge_mode : 2;
            volatile uint32_t ch3_prefetch_fbd_mode : 1;
            volatile uint32_t ch3_prefetch_padding_num_0 : 8;
            volatile uint32_t ch3_prefetch_padding_num_1 : 8;
            volatile uint32_t ch3_prefetch_pd15_rsvd_9 : 1;
        };
        volatile uint32_t ch3_prefetch_pd15;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_prefetch_ring_start_addr_l : 32;
        };
        volatile uint32_t ch3_prefetch_pd16;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_prefetch_is_ring_mode : 1;
            volatile uint32_t ch3_prefetch_is_isp_pipe : 1;
            volatile uint32_t ch3_prefetch_ring_buffer_size : 24;
            volatile uint32_t ch3_prefetch_pd17_rsvd_4 : 2;
            volatile uint32_t ch3_prefetch_ring_start_addr_h : 4;
        };
        volatile uint32_t ch3_prefetch_pd17;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_prefetch_image_height : 16;
            volatile uint32_t ch3_prefetch_ov_0 : 8;
            volatile uint32_t ch3_prefetch_ov_1t : 8;
        };
        volatile uint32_t ch3_prefetch_pd18;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_prefetch_clk_force_on : 1;
            volatile uint32_t ch3_prefetch_pd19_rsvd_2 : 3;
            volatile uint32_t ch3_prefetch_zero : 1;
            volatile uint32_t ch3_prefetch_param_remap : 1;
            volatile uint32_t ch3_prefetch_ff_zero_mask : 1;
            volatile uint32_t ch3_prefetch_ff_remap_mask : 1;
            volatile uint32_t ch3_prefetch_sf_zero_mask : 1;
            volatile uint32_t ch3_prefetch_sf_remap_mask : 1;
            volatile uint32_t ch3_prefetch_pd19_rsvd_9 : 6;
            volatile uint32_t ch3_prefetch_int_limit : 8;
            volatile uint32_t ch3_prefetch_ov_1b : 8;
        };
        volatile uint32_t ch3_prefetch_pd19;
    };
    union
    {
        struct
        {
            volatile uint32_t lazystore_wr_emi_burst_mode : 3;
            volatile uint32_t lazystore_rd_imi_burst_mode : 3;
            volatile uint32_t l3dma_lazystore_burst_mode_rsvd_3 : 26;
        };
        volatile uint32_t l3dma_lazystore_burst_mode;
    };
    union
    {
        struct
        {
            volatile uint32_t lazystore_wr_emi_qos : 2;
            volatile uint32_t lazystore_rd_imi_qos : 2;
            volatile uint32_t l3dma_lazystore_qos_rsvd_3 : 28;
        };
        volatile uint32_t l3dma_lazystore_qos;
    };
    union
    {
        struct
        {
            volatile uint32_t lazystore_clk_force_on : 1;
            volatile uint32_t l3dma_lazystore_clk_force_rsvd_2 : 31;
        };
        volatile uint32_t l3dma_lazystore_clk_force;
    };
    union
    {
        struct
        {
            volatile uint32_t lazystore_trig_0 : 1;
            volatile uint32_t lazystore_trig_1 : 1;
            volatile uint32_t lazystore_trig_2 : 1;
            volatile uint32_t lazystore_trig_3 : 1;
            volatile uint32_t lazystore_trig_rsvd_5 : 28;
        };
        volatile uint32_t lazystore_trig;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_lazystore_len_0_e0 : 16;
            volatile uint32_t ch0_lazystore_len_0_e1 : 16;
        };
        volatile uint32_t ch0_lazystore_pd0;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_lazystore_len_0_i : 16;
            volatile uint32_t ch0_lazystore_len_1_e0 : 16;
        };
        volatile uint32_t ch0_lazystore_pd1;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_lazystore_len_1_e1 : 16;
            volatile uint32_t ch0_lazystore_len_1_e2 : 16;
        };
        volatile uint32_t ch0_lazystore_pd2;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_lazystore_len_2 : 16;
            volatile uint32_t ch0_lazystore_len_3 : 16;
        };
        volatile uint32_t ch0_lazystore_pd3;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_lazystore_str_0_0 : 16;
            volatile uint32_t ch0_lazystore_str_0_1 : 16;
        };
        volatile uint32_t ch0_lazystore_pd4;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_lazystore_str_1_0 : 32;
        };
        volatile uint32_t ch0_lazystore_pd5;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_lazystore_str_1_1 : 32;
        };
        volatile uint32_t ch0_lazystore_pd6;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_lazystore_str_1_offset_h1_h0 : 32;
        };
        volatile uint32_t ch0_lazystore_pd7;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_lazystore_str_1_offset_h2_h0 : 32;
        };
        volatile uint32_t ch0_lazystore_pd8;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_lazystore_str_2 : 32;
        };
        volatile uint32_t ch0_lazystore_pd9;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_lazystore_emi_start_addr_l : 32;
        };
        volatile uint32_t ch0_lazystore_pd10;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_lazystore_imi_start_addr : 16;
            volatile uint32_t ch0_lazystore_pixel_num_e0 : 16;
        };
        volatile uint32_t ch0_lazystore_pd11;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_lazystore_imi_base_addr : 16;
            volatile uint32_t ch0_lazystore_ring_buffer_size_h : 12;
            volatile uint32_t ch0_lazystore_emi_start_addr_h : 4;
        };
        volatile uint32_t ch0_lazystore_pd12;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_lazystore_line : 4;
            volatile uint32_t ch0_lazystore_imi_pri : 3;
            volatile uint32_t ch0_lazystore_emi_pri : 3;
            volatile uint32_t ch0_lazystore_extract : 2;
            volatile uint32_t ch0_lazystore_split_mode : 2;
            volatile uint32_t ch0_lazystore_fbc_mode : 1;
            volatile uint32_t ch0_lazystore_reverse_flag : 1;
            volatile uint32_t ch0_lazystore_pixel_num_e1 : 16;
        };
        volatile uint32_t ch0_lazystore_pd13;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_lazystore_t_drop_e0 : 8;
            volatile uint32_t ch0_lazystore_t_drop_e1 : 8;
            volatile uint32_t ch0_lazystore_t_drop_e2 : 8;
            volatile uint32_t ch0_lazystore_b_drop_e0 : 8;
        };
        volatile uint32_t ch0_lazystore_pd14;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_lazystore_b_drop_e1 : 8;
            volatile uint32_t ch0_lazystore_b_drop_e2 : 8;
            volatile uint32_t ch0_lazystore_ring_buffer_size_l : 12;
            volatile uint32_t ch0_lazystore_ring_start_addr_h : 4;
        };
        volatile uint32_t ch0_lazystore_pd15;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_lazystore_ring_start_addr_l : 32;
        };
        volatile uint32_t ch0_lazystore_pd16;
    };
    union
    {
        struct
        {
            volatile uint32_t ch0_lazystore_clk_force_on : 1;
            volatile uint32_t ch0_lazystore_pd17_rsvd_2 : 15;
            volatile uint32_t ch0_lazystore_int_limit : 8;
            volatile uint32_t ch0_lazystore_pd17_rsvd_4 : 6;
            volatile uint32_t ch0_lazystore_is_ring_mode : 1;
            volatile uint32_t ch0_lazystore_is_isp_pipe : 1;
        };
        volatile uint32_t ch0_lazystore_pd17;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_lazystore_len_0_e0 : 16;
            volatile uint32_t ch1_lazystore_len_0_e1 : 16;
        };
        volatile uint32_t ch1_lazystore_pd0;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_lazystore_len_0_i : 16;
            volatile uint32_t ch1_lazystore_len_1_e0 : 16;
        };
        volatile uint32_t ch1_lazystore_pd1;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_lazystore_len_1_e1 : 16;
            volatile uint32_t ch1_lazystore_len_1_e2 : 16;
        };
        volatile uint32_t ch1_lazystore_pd2;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_lazystore_len_2 : 16;
            volatile uint32_t ch1_lazystore_len_3 : 16;
        };
        volatile uint32_t ch1_lazystore_pd3;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_lazystore_str_0_0 : 16;
            volatile uint32_t ch1_lazystore_str_0_1 : 16;
        };
        volatile uint32_t ch1_lazystore_pd4;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_lazystore_str_1_0 : 32;
        };
        volatile uint32_t ch1_lazystore_pd5;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_lazystore_str_1_1 : 32;
        };
        volatile uint32_t ch1_lazystore_pd6;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_lazystore_str_1_offset_h1_h0 : 32;
        };
        volatile uint32_t ch1_lazystore_pd7;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_lazystore_str_1_offset_h2_h0 : 32;
        };
        volatile uint32_t ch1_lazystore_pd8;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_lazystore_str_2 : 32;
        };
        volatile uint32_t ch1_lazystore_pd9;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_lazystore_emi_start_addr_l : 32;
        };
        volatile uint32_t ch1_lazystore_pd10;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_lazystore_imi_start_addr : 16;
            volatile uint32_t ch1_lazystore_pixel_num_e0 : 16;
        };
        volatile uint32_t ch1_lazystore_pd11;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_lazystore_imi_base_addr : 16;
            volatile uint32_t ch1_lazystore_ring_buffer_size_h : 12;
            volatile uint32_t ch1_lazystore_emi_start_addr_h : 4;
        };
        volatile uint32_t ch1_lazystore_pd12;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_lazystore_line : 4;
            volatile uint32_t ch1_lazystore_imi_pri : 3;
            volatile uint32_t ch1_lazystore_emi_pri : 3;
            volatile uint32_t ch1_lazystore_extract : 2;
            volatile uint32_t ch1_lazystore_split_mode : 2;
            volatile uint32_t ch1_lazystore_fbc_mode : 1;
            volatile uint32_t ch1_lazystore_reverse_flag : 1;
            volatile uint32_t ch1_lazystore_pixel_num_e1 : 16;
        };
        volatile uint32_t ch1_lazystore_pd13;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_lazystore_t_drop_e0 : 8;
            volatile uint32_t ch1_lazystore_t_drop_e1 : 8;
            volatile uint32_t ch1_lazystore_t_drop_e2 : 8;
            volatile uint32_t ch1_lazystore_b_drop_e0 : 8;
        };
        volatile uint32_t ch1_lazystore_pd14;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_lazystore_b_drop_e1 : 8;
            volatile uint32_t ch1_lazystore_b_drop_e2 : 8;
            volatile uint32_t ch1_lazystore_ring_buffer_size_l : 12;
            volatile uint32_t ch1_lazystore_ring_start_addr_h : 4;
        };
        volatile uint32_t ch1_lazystore_pd15;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_lazystore_ring_start_addr_l : 32;
        };
        volatile uint32_t ch1_lazystore_pd16;
    };
    union
    {
        struct
        {
            volatile uint32_t ch1_lazystore_clk_force_on : 1;
            volatile uint32_t ch1_lazystore_pd17_rsvd_2 : 15;
            volatile uint32_t ch1_lazystore_int_limit : 8;
            volatile uint32_t ch1_lazystore_pd17_rsvd_4 : 6;
            volatile uint32_t ch1_lazystore_is_ring_mode : 1;
            volatile uint32_t ch1_lazystore_is_isp_pipe : 1;
        };
        volatile uint32_t ch1_lazystore_pd17;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_lazystore_len_0_e0 : 16;
            volatile uint32_t ch2_lazystore_len_0_e1 : 16;
        };
        volatile uint32_t ch2_lazystore_pd0;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_lazystore_len_0_i : 16;
            volatile uint32_t ch2_lazystore_len_1_e0 : 16;
        };
        volatile uint32_t ch2_lazystore_pd1;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_lazystore_len_1_e1 : 16;
            volatile uint32_t ch2_lazystore_len_1_e2 : 16;
        };
        volatile uint32_t ch2_lazystore_pd2;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_lazystore_len_2 : 16;
            volatile uint32_t ch2_lazystore_len_3 : 16;
        };
        volatile uint32_t ch2_lazystore_pd3;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_lazystore_str_0_0 : 16;
            volatile uint32_t ch2_lazystore_str_0_1 : 16;
        };
        volatile uint32_t ch2_lazystore_pd4;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_lazystore_str_1_0 : 32;
        };
        volatile uint32_t ch2_lazystore_pd5;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_lazystore_str_1_1 : 32;
        };
        volatile uint32_t ch2_lazystore_pd6;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_lazystore_str_1_offset_h1_h0 : 32;
        };
        volatile uint32_t ch2_lazystore_pd7;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_lazystore_str_1_offset_h2_h0 : 32;
        };
        volatile uint32_t ch2_lazystore_pd8;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_lazystore_str_2 : 32;
        };
        volatile uint32_t ch2_lazystore_pd9;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_lazystore_emi_start_addr_l : 32;
        };
        volatile uint32_t ch2_lazystore_pd10;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_lazystore_imi_start_addr : 16;
            volatile uint32_t ch2_lazystore_pixel_num_e0 : 16;
        };
        volatile uint32_t ch2_lazystore_pd11;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_lazystore_imi_base_addr : 16;
            volatile uint32_t ch2_lazystore_ring_buffer_size_h : 12;
            volatile uint32_t ch2_lazystore_emi_start_addr_h : 4;
        };
        volatile uint32_t ch2_lazystore_pd12;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_lazystore_line : 4;
            volatile uint32_t ch2_lazystore_imi_pri : 3;
            volatile uint32_t ch2_lazystore_emi_pri : 3;
            volatile uint32_t ch2_lazystore_extract : 2;
            volatile uint32_t ch2_lazystore_split_mode : 2;
            volatile uint32_t ch2_lazystore_fbc_mode : 1;
            volatile uint32_t ch2_lazystore_reverse_flag : 1;
            volatile uint32_t ch2_lazystore_pixel_num_e1 : 16;
        };
        volatile uint32_t ch2_lazystore_pd13;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_lazystore_t_drop_e0 : 8;
            volatile uint32_t ch2_lazystore_t_drop_e1 : 8;
            volatile uint32_t ch2_lazystore_t_drop_e2 : 8;
            volatile uint32_t ch2_lazystore_b_drop_e0 : 8;
        };
        volatile uint32_t ch2_lazystore_pd14;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_lazystore_b_drop_e1 : 8;
            volatile uint32_t ch2_lazystore_b_drop_e2 : 8;
            volatile uint32_t ch2_lazystore_ring_buffer_size_l : 12;
            volatile uint32_t ch2_lazystore_ring_start_addr_h : 4;
        };
        volatile uint32_t ch2_lazystore_pd15;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_lazystore_ring_start_addr_l : 32;
        };
        volatile uint32_t ch2_lazystore_pd16;
    };
    union
    {
        struct
        {
            volatile uint32_t ch2_lazystore_clk_force_on : 1;
            volatile uint32_t ch2_lazystore_pd17_rsvd_2 : 15;
            volatile uint32_t ch2_lazystore_int_limit : 8;
            volatile uint32_t ch2_lazystore_pd17_rsvd_4 : 6;
            volatile uint32_t ch2_lazystore_is_ring_mode : 1;
            volatile uint32_t ch2_lazystore_is_isp_pipe : 1;
        };
        volatile uint32_t ch2_lazystore_pd17;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_lazystore_len_0_e0 : 16;
            volatile uint32_t ch3_lazystore_len_0_e1 : 16;
        };
        volatile uint32_t ch3_lazystore_pd0;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_lazystore_len_0_i : 16;
            volatile uint32_t ch3_lazystore_len_1_e0 : 16;
        };
        volatile uint32_t ch3_lazystore_pd1;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_lazystore_len_1_e1 : 16;
            volatile uint32_t ch3_lazystore_len_1_e2 : 16;
        };
        volatile uint32_t ch3_lazystore_pd2;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_lazystore_len_2 : 16;
            volatile uint32_t ch3_lazystore_len_3 : 16;
        };
        volatile uint32_t ch3_lazystore_pd3;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_lazystore_str_0_0 : 16;
            volatile uint32_t ch3_lazystore_str_0_1 : 16;
        };
        volatile uint32_t ch3_lazystore_pd4;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_lazystore_str_1_0 : 32;
        };
        volatile uint32_t ch3_lazystore_pd5;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_lazystore_str_1_1 : 32;
        };
        volatile uint32_t ch3_lazystore_pd6;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_lazystore_str_1_offset_h1_h0 : 32;
        };
        volatile uint32_t ch3_lazystore_pd7;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_lazystore_str_1_offset_h2_h0 : 32;
        };
        volatile uint32_t ch3_lazystore_pd8;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_lazystore_str_2 : 32;
        };
        volatile uint32_t ch3_lazystore_pd9;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_lazystore_emi_start_addr_l : 32;
        };
        volatile uint32_t ch3_lazystore_pd10;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_lazystore_imi_start_addr : 16;
            volatile uint32_t ch3_lazystore_pixel_num_e0 : 16;
        };
        volatile uint32_t ch3_lazystore_pd11;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_lazystore_imi_base_addr : 16;
            volatile uint32_t ch3_lazystore_ring_buffer_size_h : 12;
            volatile uint32_t ch3_lazystore_emi_start_addr_h : 4;
        };
        volatile uint32_t ch3_lazystore_pd12;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_lazystore_line : 4;
            volatile uint32_t ch3_lazystore_imi_pri : 3;
            volatile uint32_t ch3_lazystore_emi_pri : 3;
            volatile uint32_t ch3_lazystore_extract : 2;
            volatile uint32_t ch3_lazystore_split_mode : 2;
            volatile uint32_t ch3_lazystore_fbc_mode : 1;
            volatile uint32_t ch3_lazystore_reverse_flag : 1;
            volatile uint32_t ch3_lazystore_pixel_num_e1 : 16;
        };
        volatile uint32_t ch3_lazystore_pd13;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_lazystore_t_drop_e0 : 8;
            volatile uint32_t ch3_lazystore_t_drop_e1 : 8;
            volatile uint32_t ch3_lazystore_t_drop_e2 : 8;
            volatile uint32_t ch3_lazystore_b_drop_e0 : 8;
        };
        volatile uint32_t ch3_lazystore_pd14;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_lazystore_b_drop_e1 : 8;
            volatile uint32_t ch3_lazystore_b_drop_e2 : 8;
            volatile uint32_t ch3_lazystore_ring_buffer_size_l : 12;
            volatile uint32_t ch3_lazystore_ring_start_addr_h : 4;
        };
        volatile uint32_t ch3_lazystore_pd15;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_lazystore_ring_start_addr_l : 32;
        };
        volatile uint32_t ch3_lazystore_pd16;
    };
    union
    {
        struct
        {
            volatile uint32_t ch3_lazystore_clk_force_on : 1;
            volatile uint32_t ch3_lazystore_pd17_rsvd_2 : 15;
            volatile uint32_t ch3_lazystore_int_limit : 8;
            volatile uint32_t ch3_lazystore_pd17_rsvd_4 : 6;
            volatile uint32_t ch3_lazystore_is_ring_mode : 1;
            volatile uint32_t ch3_lazystore_is_isp_pipe : 1;
        };
        volatile uint32_t ch3_lazystore_pd17;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_compress_enable : 1;
            volatile uint32_t ipu_isp_fbcd_pd0_rsvd_2 : 31;
        };
        volatile uint32_t ipu_isp_fbcd_pd0;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_comp_enc_trun_rnd : 1;
            volatile uint32_t reg_comp_de_tr_round_md : 1;
            volatile uint32_t reg_comp_de_tr_round_zero : 1;
            volatile uint32_t reg_compress_edgefisrt_enable : 1;
            volatile uint32_t ipu_isp_fbcd_pd1_rsvd_5 : 1;
            volatile uint32_t reg_dpcm_stepsize_expansion_en : 2;
            volatile uint32_t reg_dpcm_pmin_lsb_update_en : 1;
            volatile uint32_t reg_dpcm_swing_rounder_en : 1;
            volatile uint32_t reg_tr_ext_en : 1;
            volatile uint32_t ipu_isp_fbcd_pd1_rsvd_10 : 22;
        };
        volatile uint32_t ipu_isp_fbcd_pd1;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_compress_edgefisrt_finalth : 12;
            volatile uint32_t ipu_isp_fbcd_pd2_rsvd_2 : 20;
        };
        volatile uint32_t ipu_isp_fbcd_pd2;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_compress_edgemin_th : 12;
            volatile uint32_t ipu_isp_fbcd_pd3_rsvd_2 : 20;
        };
        volatile uint32_t ipu_isp_fbcd_pd3;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_compress_edgemin_ratio : 8;
            volatile uint32_t ipu_isp_fbcd_pd4_rsvd_2 : 24;
        };
        volatile uint32_t ipu_isp_fbcd_pd4;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_edge_diffmin_th : 12;
            volatile uint32_t ipu_isp_fbcd_pd5_rsvd_2 : 20;
        };
        volatile uint32_t ipu_isp_fbcd_pd5;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_mode_en0 : 1;
            volatile uint32_t reg_mode_en1 : 1;
            volatile uint32_t reg_mode_en2 : 1;
            volatile uint32_t reg_mode_en3 : 1;
            volatile uint32_t reg_mode_en4 : 1;
            volatile uint32_t reg_mode_en5 : 1;
            volatile uint32_t reg_mode_en6 : 1;
            volatile uint32_t reg_mode_en7 : 1;
            volatile uint32_t reg_mode_en8 : 1;
            volatile uint32_t reg_mode_en9 : 1;
            volatile uint32_t reg_mode_en10 : 1;
            volatile uint32_t ipu_isp_fbcd_pd6_rsvd_12 : 1;
            volatile uint32_t reg_tr_ext_rb : 1;
            volatile uint32_t ipu_isp_fbcd_pd6_rsvd_14 : 19;
        };
        volatile uint32_t ipu_isp_fbcd_pd6;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_mode_definition0 : 4;
            volatile uint32_t reg_mode_definition1 : 4;
            volatile uint32_t reg_mode_definition2 : 4;
            volatile uint32_t reg_mode_definition3 : 4;
            volatile uint32_t ipu_isp_fbcd_pd7_rsvd_5 : 16;
        };
        volatile uint32_t ipu_isp_fbcd_pd7;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_mode_definition4 : 4;
            volatile uint32_t reg_mode_definition5 : 4;
            volatile uint32_t reg_mode_definition6 : 4;
            volatile uint32_t reg_mode_definition7 : 4;
            volatile uint32_t ipu_isp_fbcd_pd8_rsvd_5 : 16;
        };
        volatile uint32_t ipu_isp_fbcd_pd8;
    };
    union
    {
        struct
        {
            volatile uint32_t reg_mode_definition8 : 4;
            volatile uint32_t reg_mode_definition9 : 4;
            volatile uint32_t reg_mode_definition10 : 4;
            volatile uint32_t ipu_isp_fbcd_pd9_rsvd_4 : 20;
        };
        volatile uint32_t ipu_isp_fbcd_pd9;
    };
    union
    {
        struct
        {
            volatile uint32_t fbc_block_rst_set : 1;
            volatile uint32_t fbc_img_width_align_set : 1;
            volatile uint32_t ipu_isp_fbcd_pd10_rsvd_3 : 30;
        };
        volatile uint32_t ipu_isp_fbcd_pd10;
    };
};

typedef struct _reg_ipu_dma_para0_ reg_ipu_dma_para;

struct _reg_ipu_prefetch_param_
{
    union
    {
        struct
        {
            volatile uint32_t prefetch_len_0 : 16;
            volatile uint32_t prefetch_len_1_0 : 16;
        };
        volatile uint32_t prefetch_pd0;
    };
    union
    {
        struct
        {
            volatile uint32_t prefetch_len_1_1 : 16;
            volatile uint32_t prefetch_len_1_2 : 16;
        };
        volatile uint32_t prefetch_pd1;
    };
    union
    {
        struct
        {
            volatile uint32_t prefetch_len_2 : 16;
            volatile uint32_t prefetch_len_3 : 16;
        };
        volatile uint32_t prefetch_pd2;
    };
    union
    {
        struct
        {
            volatile uint32_t prefetch_str_0 : 16;
            volatile uint32_t prefetch_pd3_rsvd_2 : 16;
        };
        volatile uint32_t prefetch_pd3;
    };
    union
    {
        struct
        {
            volatile uint32_t prefetch_str_1_0 : 32;
        };
        volatile uint32_t prefetch_pd4;
    };
    union
    {
        struct
        {
            volatile uint32_t prefetch_str_1_1 : 32;
        };
        volatile uint32_t prefetch_pd5;
    };
    union
    {
        struct
        {
            volatile uint32_t prefetch_str_1_2 : 32;
        };
        volatile uint32_t prefetch_pd6;
    };
    union
    {
        struct
        {
            volatile uint32_t prefetch_str_1_offset_h1_h0 : 32;
        };
        volatile uint32_t prefetch_pd7;
    };
    union
    {
        struct
        {
            volatile uint32_t prefetch_str_1_offset_h2_h0 : 32;
        };
        volatile uint32_t prefetch_pd8;
    };
    union
    {
        struct
        {
            volatile uint32_t prefetch_str_2_0 : 32;
        };
        volatile uint32_t prefetch_pd9;
    };
    union
    {
        struct
        {
            volatile uint32_t prefetch_str_2_1 : 32;
        };
        volatile uint32_t prefetch_pd10;
    };
    union
    {
        struct
        {
            volatile uint32_t prefetch_str_2_2 : 32;
        };
        volatile uint32_t prefetch_pd11;
    };
    union
    {
        struct
        {
            volatile uint32_t prefetch_emi_start_addr_l : 32;
        };
        volatile uint32_t prefetch_pd12;
    };
    union
    {
        struct
        {
            volatile uint32_t prefetch_imi_start_addr : 16;
            volatile uint32_t prefetch_pixel_num : 16;
        };
        volatile uint32_t prefetch_pd13;
    };
    union
    {
        struct
        {
            volatile uint32_t prefetch_imi_base_addr : 16;
            volatile uint32_t prefetch_padding_num_2 : 8;
            volatile uint32_t prefetch_pd14_rsvd_3 : 4;
            volatile uint32_t prefetch_emi_start_addr_h : 4;
        };
        volatile uint32_t prefetch_pd14;
    };
    union
    {
        struct
        {
            volatile uint32_t prefetch_line : 4;
            volatile uint32_t prefetch_imi_pri : 3;
            volatile uint32_t prefetch_emi_pri : 3;
            volatile uint32_t prefetch_extract : 2;
            volatile uint32_t prefetch_merge_mode : 2;
            volatile uint32_t prefetch_fbd_mode : 1;
            volatile uint32_t prefetch_padding_num_0 : 8;
            volatile uint32_t prefetch_padding_num_1 : 8;
            volatile uint32_t prefetch_pd15_rsvd_9 : 1;
        };
        volatile uint32_t prefetch_pd15;
    };
    union
    {
        struct
        {
            volatile uint32_t prefetch_ring_start_addr_l : 32;
        };
        volatile uint32_t prefetch_pd16;
    };
    union
    {
        struct
        {
            volatile uint32_t prefetch_is_ring_mode : 1;
            volatile uint32_t prefetch_is_isp_pipe : 1;
            volatile uint32_t prefetch_ring_buffer_size : 24;
            volatile uint32_t prefetch_pd17_rsvd_4 : 2;
            volatile uint32_t prefetch_ring_start_addr_h : 4;
        };
        volatile uint32_t prefetch_pd17;
    };
    union
    {
        struct
        {
            volatile uint32_t prefetch_image_height : 16;
            volatile uint32_t prefetch_ov_0 : 8;
            volatile uint32_t prefetch_ov_1t : 8;
        };
        volatile uint32_t prefetch_pd18;
    };
    union
    {
        struct
        {
            volatile uint32_t prefetch_clk_force_on : 1;
            volatile uint32_t prefetch_pd19_rsvd_2 : 3;
            volatile uint32_t prefetch_zero : 1;
            volatile uint32_t prefetch_param_remap : 1;
            volatile uint32_t prefetch_ff_zero_mask : 1;
            volatile uint32_t prefetch_ff_remap_mask : 1;
            volatile uint32_t prefetch_sf_zero_mask : 1;
            volatile uint32_t prefetch_sf_remap_mask : 1;
            volatile uint32_t prefetch_pd19_rsvd_9 : 6;
            volatile uint32_t prefetch_int_limit : 8;
            volatile uint32_t prefetch_ov_1b : 8;
        };
        volatile uint32_t prefetch_pd19;
    };
};

typedef struct _reg_ipu_prefetch_param_ reg_ipu_prefetch_para;

struct _reg_ipu_lazystore_param_
{
    union
    {
        struct
        {
            volatile uint32_t lazystore_len_0_e0 : 16;
            volatile uint32_t lazystore_len_0_e1 : 16;
        };
        volatile uint32_t lazystore_pd0;
    };
    union
    {
        struct
        {
            volatile uint32_t lazystore_len_0_i : 16;
            volatile uint32_t lazystore_len_1_e0 : 16;
        };
        volatile uint32_t lazystore_pd1;
    };
    union
    {
        struct
        {
            volatile uint32_t lazystore_len_1_e1 : 16;
            volatile uint32_t lazystore_len_1_e2 : 16;
        };
        volatile uint32_t lazystore_pd2;
    };
    union
    {
        struct
        {
            volatile uint32_t lazystore_len_2 : 16;
            volatile uint32_t lazystore_len_3 : 16;
        };
        volatile uint32_t lazystore_pd3;
    };
    union
    {
        struct
        {
            volatile uint32_t lazystore_str_0_0 : 16;
            volatile uint32_t lazystore_str_0_1 : 16;
        };
        volatile uint32_t lazystore_pd4;
    };
    union
    {
        struct
        {
            volatile uint32_t lazystore_str_1_0 : 32;
        };
        volatile uint32_t lazystore_pd5;
    };
    union
    {
        struct
        {
            volatile uint32_t lazystore_str_1_1 : 32;
        };
        volatile uint32_t lazystore_pd6;
    };
    union
    {
        struct
        {
            volatile uint32_t lazystore_str_1_offset_h1_h0 : 32;
        };
        volatile uint32_t lazystore_pd7;
    };
    union
    {
        struct
        {
            volatile uint32_t lazystore_str_1_offset_h2_h0 : 32;
        };
        volatile uint32_t lazystore_pd8;
    };
    union
    {
        struct
        {
            volatile uint32_t lazystore_str_2 : 32;
        };
        volatile uint32_t lazystore_pd9;
    };
    union
    {
        struct
        {
            volatile uint32_t lazystore_emi_start_addr_l : 32;
        };
        volatile uint32_t lazystore_pd10;
    };
    union
    {
        struct
        {
            volatile uint32_t lazystore_imi_start_addr : 16;
            volatile uint32_t lazystore_pixel_num_e0 : 16;
        };
        volatile uint32_t lazystore_pd11;
    };
    union
    {
        struct
        {
            volatile uint32_t lazystore_imi_base_addr : 16;
            volatile uint32_t lazystore_ring_buffer_size_h : 12;
            volatile uint32_t lazystore_emi_start_addr_h : 4;
        };
        volatile uint32_t lazystore_pd12;
    };
    union
    {
        struct
        {
            volatile uint32_t lazystore_line : 4;
            volatile uint32_t lazystore_imi_pri : 3;
            volatile uint32_t lazystore_emi_pri : 3;
            volatile uint32_t lazystore_extract : 2;
            volatile uint32_t lazystore_split_mode : 2;
            volatile uint32_t lazystore_fbc_mode : 1;
            volatile uint32_t lazystore_reverse_flag : 1;
            volatile uint32_t lazystore_pixel_num_e1 : 16;
        };
        volatile uint32_t lazystore_pd13;
    };
    union
    {
        struct
        {
            volatile uint32_t lazystore_t_drop_e0 : 8;
            volatile uint32_t lazystore_t_drop_e1 : 8;
            volatile uint32_t lazystore_t_drop_e2 : 8;
            volatile uint32_t lazystore_b_drop_e0 : 8;
        };
        volatile uint32_t lazystore_pd14;
    };
    union
    {
        struct
        {
            volatile uint32_t lazystore_b_drop_e1 : 8;
            volatile uint32_t lazystore_b_drop_e2 : 8;
            volatile uint32_t lazystore_ring_buffer_size_l : 12;
            volatile uint32_t lazystore_ring_start_addr_h : 4;
        };
        volatile uint32_t lazystore_pd15;
    };
    union
    {
        struct
        {
            volatile uint32_t lazystore_ring_start_addr_l : 32;
        };
        volatile uint32_t lazystore_pd16;
    };
    union
    {
        struct
        {
            volatile uint32_t lazystore_clk_force_on : 1;
            volatile uint32_t lazystore_pd17_rsvd_2 : 15;
            volatile uint32_t lazystore_int_limit : 8;
            volatile uint32_t lazystore_pd17_rsvd_4 : 6;
            volatile uint32_t lazystore_is_ring_mode : 1;
            volatile uint32_t lazystore_is_isp_pipe : 1;
        };
        volatile uint32_t lazystore_pd17;
    };
};

typedef struct _reg_ipu_lazystore_param_ reg_ipu_lazystore_para;

#endif
