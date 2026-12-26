#ifndef _INTERFACE_INCLUDE_IPU_REG_IPU_CTRL_H_
#define _INTERFACE_INCLUDE_IPU_REG_IPU_CTRL_H_

#include "ipu_std_datatype.h"

struct _reg_ipu_ctrl_
{
    union
    {
        struct
        {
            volatile uint32_t sw_reset_used : 1;
            volatile uint32_t inst_dec0_reset : 1;
            volatile uint32_t inst_dma_reset : 1;
            volatile uint32_t sw_reset_rsvd_4 : 1;
            volatile uint32_t sw_reset_rsvd_5 : 1;
            volatile uint32_t log_reset : 1;
            volatile uint32_t conv_reset : 1;
            volatile uint32_t vec0_reset : 1;
            volatile uint32_t vec1_reset : 1;
            volatile uint32_t scalar_reset : 1;
            volatile uint32_t trig_reset : 1;
            volatile uint32_t sw_reset_rsvd_12 : 21;
        };
        volatile uint32_t sw_reset;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_mem0_cfg_rsvd_1 : 9;
            volatile uint32_t inst_dec0_buf_mode : 1;
            volatile uint32_t inst_mem0_cfg_rsvd_3 : 22;
        };
        volatile uint32_t inst_mem0_cfg;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_en : 1;
            volatile uint32_t inst_dec0_cmd_wr_prot : 1;
            volatile uint32_t inst_dec0_mem_wr_prot : 1;
            volatile uint32_t inst_dec0_udef_stall_en : 1;
            volatile uint32_t inst_dec0_serial_mode : 1;
            volatile uint32_t inst_dec0_single_step_mode : 1;
            volatile uint32_t inst_dec0_ctrl_rsvd_7 : 1;
            volatile uint32_t ipu_ctrl_end_task_prot : 1;
            volatile uint32_t inst_dec0_ctrl_rsvd_9 : 1;
            volatile uint32_t inst_dec0_serial_mode_ext : 1;
            volatile uint32_t inst_dec0_ctrl_rsvd_11 : 22;
        };
        volatile uint32_t inst_dec0_ctrl;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dma_emi_addr : 32;
        };
        volatile uint32_t inst_dma_addr;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dma_emi_len : 24;
            volatile uint32_t inst_dma_len_rsvd_2 : 8;
        };
        volatile uint32_t inst_dma_len;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_emi_depth : 24;
            volatile uint32_t inst_dma_emi_depth_rsvd_2 : 8;
        };
        volatile uint32_t inst_dma_emi_depth;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_emi_wptr : 24;
            volatile uint32_t inst_dma_emi_wptr_rsvd_2 : 8;
        };
        volatile uint32_t inst_dma_emi_wptr;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_emi_rptr : 24;
            volatile uint32_t inst_dma_emi_rptr_rsvd_2 : 8;
        };
        volatile uint32_t inst_dma_emi_rptr;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dma_mem_task_len : 8;
            volatile uint32_t inst_dma_mem_empty_level : 8;
            volatile uint32_t inst_dma_mem_cfg_rsvd_3 : 16;
        };
        volatile uint32_t inst_dma_mem_cfg;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dma_trig : 1;
            volatile uint32_t inst_dma_stop : 1;
            volatile uint32_t inst_dma_trig_stop_rsvd_3 : 30;
        };
        volatile uint32_t inst_dma_trig_stop;
    };
    union
    {
        struct
        {
            volatile uint32_t dynamic_buf_level_full_depth : 10;
            volatile uint32_t inst_mem_level_depth_rsvd_2 : 22;
        };
        volatile uint32_t inst_mem_level_depth;
    };
    volatile uint32_t rsvd0;
    union
    {
        struct
        {
            volatile uint32_t inst_mem0_cmd_data : 32;
        };
        volatile uint32_t inst_mem0_cmd;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_mem0_depth_used : 11;
            volatile uint32_t inst_mem0_depth_rsvd_2 : 21;
        };
        volatile uint32_t inst_mem0_depth;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_mem0_wr_ptr : 10;
            volatile uint32_t inst_mem0_wptr_rsvd_2 : 22;
        };
        volatile uint32_t inst_mem0_wptr;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_mem0_rd_ptr : 10;
            volatile uint32_t inst_mem0_rptr_rsvd_2 : 22;
        };
        volatile uint32_t inst_mem0_rptr;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_timeout_threshold_used : 32;
        };
        volatile uint32_t inst_dec0_timeout_threshold;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_int_task0_used : 32;
        };
        volatile uint32_t inst_dec0_int_task0;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_int_task1_used : 32;
        };
        volatile uint32_t inst_dec0_int_task1;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_int_task2_used : 32;
        };
        volatile uint32_t inst_dec0_int_task2;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_int_task3_used : 32;
        };
        volatile uint32_t inst_dec0_int_task3;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_swdisp_task_used : 32;
        };
        volatile uint32_t inst_dec0_swdisp_task;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_swdisp_flag0_used : 32;
        };
        volatile uint32_t inst_dec0_swdisp_flag0;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_swdisp_flag1_used : 32;
        };
        volatile uint32_t inst_dec0_swdisp_flag1;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_swdisp_flag2_used : 32;
        };
        volatile uint32_t inst_dec0_swdisp_flag2;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_swdisp_flag3_used : 32;
        };
        volatile uint32_t inst_dec0_swdisp_flag3;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_fsm : 20;
            volatile uint32_t inst_dec0_status_rsvd_2 : 12;
        };
        volatile uint32_t inst_dec0_status;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_done_irq_status : 1;
            volatile uint32_t inst_dma_done_irq_status : 1;
            volatile uint32_t int_immed_dec0_irq_status : 4;
            volatile uint32_t ipu_ctrl_end_task_done_irq_status : 1;
            volatile uint32_t inst_dec0_irq_status_rsvd_5 : 25;
        };
        volatile uint32_t inst_dec0_irq_status;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_done_irq_mask : 1;
            volatile uint32_t inst_dma_done_irq_mask : 1;
            volatile uint32_t int_immed_dec0_irq_mask : 4;
            volatile uint32_t ipu_ctrl_end_task_done_irq_mask : 1;
            volatile uint32_t inst_dec0_irq_mask_rsvd_5 : 25;
        };
        volatile uint32_t inst_dec0_irq_mask;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_done_irq_clr : 1;
            volatile uint32_t inst_dma_done_irq_clr : 1;
            volatile uint32_t int_immed_dec0_irq_clr : 4;
            volatile uint32_t ipu_ctrl_end_task_done_irq_clr : 1;
            volatile uint32_t inst_dec0_irq_clr_rsvd_5 : 25;
        };
        volatile uint32_t inst_dec0_irq_clr;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_swdisp_task_irq_status : 1;
            volatile uint32_t inst_dec0_swdisp_flag_irq_status : 4;
            volatile uint32_t inst_dec0_swdisp_irq_status_rsvd_3 : 27;
        };
        volatile uint32_t inst_dec0_swdisp_irq_status;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_swdisp_task_irq_mask : 1;
            volatile uint32_t inst_dec0_swdisp_flag_irq_mask : 4;
            volatile uint32_t inst_dec0_swdisp_irq_mask_rsvd_3 : 27;
        };
        volatile uint32_t inst_dec0_swdisp_irq_mask;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_swdisp_task_irq_clr : 1;
            volatile uint32_t inst_dec0_swdisp_flag_irq_clr : 4;
            volatile uint32_t inst_dec0_swdisp_irq_clr_rsvd_3 : 27;
        };
        volatile uint32_t inst_dec0_swdisp_irq_clr;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_udef_ctrl_inst_status : 1;
            volatile uint32_t inst_dec0_udef_ipu_inst_status : 1;
            volatile uint32_t inst_dec0_udef_static_inst_status : 1;
            volatile uint32_t inst_dec0_udef_seq_inst_status : 1;
            volatile uint32_t inst_huffman_wen_err_status : 1;
            volatile uint32_t inst_huffman_delay_done_err_status : 1;
            volatile uint32_t inst_huffman_early_done_err_status : 1;
            volatile uint32_t inst_huffman_unmatch_err_status : 1;
            volatile uint32_t ipu_ctrl_err_irq_status_rsvd_9 : 24;
        };
        volatile uint32_t ipu_ctrl_err_irq_status;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_udef_ctrl_inst_mask : 1;
            volatile uint32_t inst_dec0_udef_ipu_inst_mask : 1;
            volatile uint32_t inst_dec0_udef_static_inst_mask : 1;
            volatile uint32_t inst_dec0_udef_seq_inst_mask : 1;
            volatile uint32_t inst_huffman_wen_err_mask : 1;
            volatile uint32_t inst_huffman_delay_done_err_mask : 1;
            volatile uint32_t inst_huffman_early_done_err_mask : 1;
            volatile uint32_t inst_huffman_unmatch_err_mask : 1;
            volatile uint32_t ipu_ctrl_err_irq_mask_rsvd_9 : 24;
        };
        volatile uint32_t ipu_ctrl_err_irq_mask;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_udef_ctrl_inst_clr : 1;
            volatile uint32_t inst_dec0_udef_ipu_inst_clr : 1;
            volatile uint32_t inst_dec0_udef_static_inst_clr : 1;
            volatile uint32_t inst_dec0_udef_seq_inst_clr : 1;
            volatile uint32_t inst_huffman_wen_err_clr : 1;
            volatile uint32_t inst_huffman_delay_done_err_clr : 1;
            volatile uint32_t inst_huffman_early_done_err_clr : 1;
            volatile uint32_t inst_huffman_unmatch_err_clr : 1;
            volatile uint32_t ipu_ctrl_err_irq_clr_rsvd_9 : 24;
        };
        volatile uint32_t ipu_ctrl_err_irq_clr;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_fsm_timeout_status : 1;
            volatile uint32_t inst_huffman_timeout_status : 1;
            volatile uint32_t ipu_ctrl_timeout_irq_status_rsvd_3 : 30;
        };
        volatile uint32_t ipu_ctrl_timeout_irq_status;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_fsm_timeout_mask : 1;
            volatile uint32_t inst_huffman_timeout_mask : 1;
            volatile uint32_t ipu_ctrl_timeout_irq_mask_rsvd_3 : 30;
        };
        volatile uint32_t ipu_ctrl_timeout_irq_mask;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_fsm_timeout_clr : 1;
            volatile uint32_t inst_huffman_timeout_clr : 1;
            volatile uint32_t ipu_ctrl_timeout_irq_clr_rsvd_3 : 30;
        };
        volatile uint32_t ipu_ctrl_timeout_irq_clr;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_single_step_tar_addr_used : 32;
        };
        volatile uint32_t inst_dec0_single_step_tar_addr;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_single_step_trig_used : 1;
            volatile uint32_t inst_dec0_single_step_trig_rsvd_2 : 31;
        };
        volatile uint32_t inst_dec0_single_step_trig;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_id_monitor_sel : 2;
            volatile uint32_t inst_dec_log_en : 1;
            volatile uint32_t inst_dec_misc_reserved : 5;
            volatile uint32_t inst_dec_engine_log_en : 24;
        };
        volatile uint32_t inst_dec_misc_ctrl;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_conv_pipo_pass_en : 2;
            volatile uint32_t inst_dec0_vec0_mem_pipo_pass_en : 2;
            volatile uint32_t inst_dec0_vec1_pipo_pass_en : 2;
            volatile uint32_t inst_dec0_dma_pipo_pass_en : 2;
            volatile uint32_t inst_dec0_pingpong_pass_en_rsvd_5 : 6;
            volatile uint32_t inst_risc_depend0_pipo_pass_en : 2;
            volatile uint32_t inst_risc_flag_pipo_pass_en : 2;
            volatile uint32_t inst_risc_task_pipo_pass_en : 2;
            volatile uint32_t inst_pipo_arb_en : 1;
            volatile uint32_t inst_dec0_pingpong_pass_en_rsvd_10 : 11;
        };
        volatile uint32_t inst_dec0_pingpong_pass_en;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_conv_idle_sel : 1;
            volatile uint32_t inst_dec0_vec0_mem_idle_sel : 1;
            volatile uint32_t inst_dec0_vec1_idle_sel : 1;
            volatile uint32_t inst_dec0_dma_idle_sel : 2;
            volatile uint32_t inst_dec0_engine_idle_sel_rsvd_5 : 6;
            volatile uint32_t inst_dec0_engine_idle_sel_rsvd_6 : 8;
            volatile uint32_t inst_dec0_engine_idle_sel_rsvd_7 : 13;
        };
        volatile uint32_t inst_dec0_engine_idle_sel;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_check_busy : 2;
            volatile uint32_t inst_dec0_evr_depend_check_busy_en_rsvd_2 : 6;
            volatile uint32_t setmmu_check_busy : 2;
            volatile uint32_t inst_dec0_evr_depend_check_busy_en_rsvd_4 : 4;
            volatile uint32_t inst_dec0_evr_depend_check_busy_en_rsvd_5 : 18;
        };
        volatile uint32_t inst_dec0_evr_depend_check_busy_en;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_exec_crc_en : 1;
            volatile uint32_t inst_huffman_crc_en : 1;
            volatile uint32_t inst_crc_ctrl_rsvd_3 : 30;
        };
        volatile uint32_t inst_crc_ctrl;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_exec_crc_clr : 1;
            volatile uint32_t inst_huffman_crc_fifo_clr : 1;
            volatile uint32_t inst_huffman_crc_index_clr : 1;
            volatile uint32_t inst_crc_clr_rsvd_4 : 29;
        };
        volatile uint32_t inst_crc_clr;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_huffman_crc_fifo_depth_used : 6;
            volatile uint32_t inst_huffman_crc_fifo_depth_rsvd_2 : 26;
        };
        volatile uint32_t inst_huffman_crc_fifo_depth;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_huffman_crc_rd_used : 1;
            volatile uint32_t inst_huffman_crc_rd_rsvd_2 : 31;
        };
        volatile uint32_t inst_huffman_crc_rd;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_huffman_crc_result_used : 32;
        };
        volatile uint32_t inst_huffman_crc_result;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_exec_crc_result_used : 32;
        };
        volatile uint32_t inst_exec_crc_result;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_dy_pri_en : 2;
            volatile uint32_t inst_dec0_dma_dy_pri_en_rsvd_2 : 6;
            volatile uint32_t inst_dec0_dma_dy_pri_en_rsvd_3 : 24;
        };
        volatile uint32_t inst_dec0_dma_dy_pri_en;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_ctrl_end_task_trig_used : 1;
            volatile uint32_t ipu_ctrl_end_task_trig_rsvd_2 : 31;
        };
        volatile uint32_t ipu_ctrl_end_task_trig;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_ctrl_end_task_fsm_used : 6;
            volatile uint32_t ipu_ctrl_end_task_fsm_rsvd_2 : 26;
        };
        volatile uint32_t ipu_ctrl_end_task_fsm;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_ctrl_end_task_rst_cnt : 5;
            volatile uint32_t ipu_ctrl_end_task_trig_rst : 1;
            volatile uint32_t ipu_ctrl_end_task_dec_rst : 1;
            volatile uint32_t ipu_ctrl_end_task_rst_state_rsvd_4 : 25;
        };
        volatile uint32_t ipu_ctrl_end_task_rst_state;
    };
    volatile uint32_t rsvd1;
    volatile uint32_t rsvd2;
    volatile uint32_t rsvd3;
    volatile uint32_t rsvd4;
    volatile uint32_t rsvd5;
    volatile uint32_t rsvd6;
    volatile uint32_t rsvd7;
    union
    {
        struct
        {
            volatile uint32_t ipu_ctrl_reserved0_used : 32;
        };
        volatile uint32_t ipu_ctrl_reserved0;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_ctrl_reserved1_used : 32;
        };
        volatile uint32_t ipu_ctrl_reserved1;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_huffman_dec_en : 1;
            volatile uint32_t inst_huffman_2x_mode : 1;
            volatile uint32_t inst_huffman_ctrl_rsvd_3 : 30;
        };
        volatile uint32_t inst_huffman_ctrl;
    };
    union
    {
        struct
        {
            volatile uint32_t code_word0 : 14;
            volatile uint32_t code_mask0 : 14;
            volatile uint32_t code_width0 : 4;
        };
        volatile uint32_t huffman_dcmprs_para0;
    };
    union
    {
        struct
        {
            volatile uint32_t code_word1 : 14;
            volatile uint32_t code_mask1 : 14;
            volatile uint32_t code_width1 : 4;
        };
        volatile uint32_t huffman_dcmprs_para1;
    };
    union
    {
        struct
        {
            volatile uint32_t code_word2 : 14;
            volatile uint32_t code_mask2 : 14;
            volatile uint32_t code_width2 : 4;
        };
        volatile uint32_t huffman_dcmprs_para2;
    };
    union
    {
        struct
        {
            volatile uint32_t code_word3 : 14;
            volatile uint32_t code_mask3 : 14;
            volatile uint32_t code_width3 : 4;
        };
        volatile uint32_t huffman_dcmprs_para3;
    };
    union
    {
        struct
        {
            volatile uint32_t code_word4 : 14;
            volatile uint32_t code_mask4 : 14;
            volatile uint32_t code_width4 : 4;
        };
        volatile uint32_t huffman_dcmprs_para4;
    };
    union
    {
        struct
        {
            volatile uint32_t code_word5 : 14;
            volatile uint32_t code_mask5 : 14;
            volatile uint32_t code_width5 : 4;
        };
        volatile uint32_t huffman_dcmprs_para5;
    };
    union
    {
        struct
        {
            volatile uint32_t code_word6 : 14;
            volatile uint32_t code_mask6 : 14;
            volatile uint32_t code_width6 : 4;
        };
        volatile uint32_t huffman_dcmprs_para6;
    };
    union
    {
        struct
        {
            volatile uint32_t code_word7 : 14;
            volatile uint32_t code_mask7 : 14;
            volatile uint32_t code_width7 : 4;
        };
        volatile uint32_t huffman_dcmprs_para7;
    };
    union
    {
        struct
        {
            volatile uint32_t code_word8 : 14;
            volatile uint32_t code_mask8 : 14;
            volatile uint32_t code_width8 : 4;
        };
        volatile uint32_t huffman_dcmprs_para8;
    };
    union
    {
        struct
        {
            volatile uint32_t code_word9 : 14;
            volatile uint32_t code_mask9 : 14;
            volatile uint32_t code_width9 : 4;
        };
        volatile uint32_t huffman_dcmprs_para9;
    };
    union
    {
        struct
        {
            volatile uint32_t code_word10 : 14;
            volatile uint32_t code_mask10 : 14;
            volatile uint32_t code_width10 : 4;
        };
        volatile uint32_t huffman_dcmprs_para10;
    };
    union
    {
        struct
        {
            volatile uint32_t code_word11 : 14;
            volatile uint32_t code_mask11 : 14;
            volatile uint32_t code_width11 : 4;
        };
        volatile uint32_t huffman_dcmprs_para11;
    };
    union
    {
        struct
        {
            volatile uint32_t code_word12 : 14;
            volatile uint32_t code_mask12 : 14;
            volatile uint32_t code_width12 : 4;
        };
        volatile uint32_t huffman_dcmprs_para12;
    };
    union
    {
        struct
        {
            volatile uint32_t code_word13 : 14;
            volatile uint32_t code_mask13 : 14;
            volatile uint32_t code_width13 : 4;
        };
        volatile uint32_t huffman_dcmprs_para13;
    };
    union
    {
        struct
        {
            volatile uint32_t code_word14 : 14;
            volatile uint32_t code_mask14 : 14;
            volatile uint32_t code_width14 : 4;
        };
        volatile uint32_t huffman_dcmprs_para14;
    };
    union
    {
        struct
        {
            volatile uint32_t code_word15 : 14;
            volatile uint32_t code_mask15 : 14;
            volatile uint32_t code_width15 : 4;
        };
        volatile uint32_t huffman_dcmprs_para15;
    };
    union
    {
        struct
        {
            volatile uint32_t huffmantable_online_cfg_en : 1;
            volatile uint32_t huffmantable_online_cfg_rsvd_2 : 31;
        };
        volatile uint32_t huffmantable_online_cfg;
    };
    union
    {
        struct
        {
            volatile uint32_t huffmantable_offline_cfg_trig_used : 1;
            volatile uint32_t huffmantable_offline_cfg_trig_rsvd_2 : 31;
        };
        volatile uint32_t huffmantable_offline_cfg_trig;
    };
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
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_cur_crc_inst_id_used : 32;
        };
        volatile uint32_t inst_dec0_cur_crc_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_cur_perf_inst_id_used : 32;
        };
        volatile uint32_t inst_dec0_cur_perf_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_dynamic_fetch_inst_id_used : 32;
        };
        volatile uint32_t inst_dec0_dynamic_fetch_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_static_fetch_inst_id_used : 32;
        };
        volatile uint32_t inst_dec0_static_fetch_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t conv_inst_id_used : 32;
        };
        volatile uint32_t conv_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t vec0_mem_inst_id_used : 32;
        };
        volatile uint32_t vec0_mem_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t vec1_inst_id_used : 32;
        };
        volatile uint32_t vec1_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t dma0_inst_id_used : 32;
        };
        volatile uint32_t dma0_inst_id;
    };
    volatile uint32_t rsvd53;
    volatile uint32_t rsvd54;
    volatile uint32_t rsvd55;
    volatile uint32_t rsvd56;
    union
    {
        struct
        {
            volatile uint32_t dma5_inst_id_used : 32;
        };
        volatile uint32_t dma5_inst_id;
    };
    volatile uint32_t rsvd57;
    volatile uint32_t rsvd58;
    union
    {
        struct
        {
            volatile uint32_t setmmu_inst_id_used : 32;
        };
        volatile uint32_t setmmu_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t scalar_inst_id_used : 32;
        };
        volatile uint32_t scalar_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t risc_depend0_inst_id_used : 32;
        };
        volatile uint32_t risc_depend0_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t risc_depend1_inst_id_used : 32;
        };
        volatile uint32_t risc_depend1_inst_id;
    };
    volatile uint32_t rsvd59;
    volatile uint32_t rsvd60;
    volatile uint32_t rsvd61;
    volatile uint32_t rsvd62;
    union
    {
        struct
        {
            volatile uint32_t risc_flag_inst_id_used : 32;
        };
        volatile uint32_t risc_flag_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t risc_task_inst_id_used : 32;
        };
        volatile uint32_t risc_task_inst_id;
    };
    volatile uint32_t rsvd63;
    volatile uint32_t rsvd64;
    volatile uint32_t rsvd65;
    volatile uint32_t rsvd66;
    volatile uint32_t rsvd67;
    volatile uint32_t rsvd68;
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_cur_disp_inst_used : 32;
        };
        volatile uint32_t inst_dec0_cur_disp_inst;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_huffman_timeout_cnt_used : 24;
            volatile uint32_t inst_huffman_timeout_cnt_rsvd_2 : 8;
        };
        volatile uint32_t inst_huffman_timeout_cnt;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_timeout_cnt_used : 32;
        };
        volatile uint32_t inst_dec0_timeout_cnt;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_set_reg_FF00_used : 32;
        };
        volatile uint32_t inst_dec0_set_reg_FF00;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_set_reg_FF04_used : 32;
        };
        volatile uint32_t inst_dec0_set_reg_FF04;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_set_reg_FF08_used : 32;
        };
        volatile uint32_t inst_dec0_set_reg_FF08;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_set_reg_FF0C_used : 32;
        };
        volatile uint32_t inst_dec0_set_reg_FF0C;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_set_reg_FF30_used : 32;
        };
        volatile uint32_t inst_dec0_set_reg_FF30;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_set_reg_FF34_used : 32;
        };
        volatile uint32_t inst_dec0_set_reg_FF34;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_set_reg_FF38_used : 32;
        };
        volatile uint32_t inst_dec0_set_reg_FF38;
    };
    volatile uint32_t rsvd69;
    volatile uint32_t rsvd70;
    volatile uint32_t rsvd71;
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_set_reg_FF48_used : 32;
        };
        volatile uint32_t inst_dec0_set_reg_FF48;
    };
    volatile uint32_t rsvd72;
    volatile uint32_t rsvd73;
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_set_reg_FF54_used : 32;
        };
        volatile uint32_t inst_dec0_set_reg_FF54;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_set_reg_FFFC_used : 32;
        };
        volatile uint32_t inst_dec0_set_reg_FFFC;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_engine_idle_used : 11;
            volatile uint32_t ipu_engine_idle_rsvd_2 : 21;
        };
        volatile uint32_t ipu_engine_idle;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_engine_instq_empty_used : 11;
            volatile uint32_t ipu_engine_instq_empty_rsvd_2 : 21;
        };
        volatile uint32_t ipu_engine_instq_empty;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_jump_fsm : 7;
            volatile uint32_t inst_dec0_jump_status_rsvd_2 : 25;
        };
        volatile uint32_t inst_dec0_jump_status;
    };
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
    union
    {
        struct
        {
            volatile uint32_t dma0_crc_result_used : 24;
            volatile uint32_t dma0_crc_result_rsvd_2 : 8;
        };
        volatile uint32_t dma0_crc_result;
    };
    volatile uint32_t rsvd86;
    volatile uint32_t rsvd87;
    volatile uint32_t rsvd88;
    volatile uint32_t rsvd89;
    union
    {
        struct
        {
            volatile uint32_t dma5_crc_result_used : 24;
            volatile uint32_t dma5_crc_result_rsvd_2 : 8;
        };
        volatile uint32_t dma5_crc_result;
    };
    volatile uint32_t rsvd90;
    volatile uint32_t rsvd91;
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_cur_disp_static_inst_addr_used : 8;
            volatile uint32_t inst_dec0_cur_disp_static_inst_addr_rsvd_2 : 24;
        };
        volatile uint32_t inst_dec0_cur_disp_static_inst_addr;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_timer_lo_cur_used : 32;
        };
        volatile uint32_t ipu_timer_lo_cur;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_timer_hi_cur_used : 32;
        };
        volatile uint32_t ipu_timer_hi_cur;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_timer_lo_last_used : 32;
        };
        volatile uint32_t ipu_timer_lo_last;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_timer_hi_last_used : 32;
        };
        volatile uint32_t ipu_timer_hi_last;
    };
};

typedef struct _reg_ipu_ctrl_ reg_ipu_ctrl;

#endif
