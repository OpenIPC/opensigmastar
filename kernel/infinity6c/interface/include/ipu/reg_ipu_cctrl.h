#ifndef _INTERFACE_INCLUDE_IPU_REG_IPU_CCTRL_H_
#define _INTERFACE_INCLUDE_IPU_REG_IPU_CCTRL_H_

#include <linux/types.h>

struct _reg_ipu_cctrl_
{
    union
    {
        struct
        {
            volatile uint32_t sw_reset_used : 1;
            volatile uint32_t inst_dec_reset : 1;
            volatile uint32_t inst_dma_reset : 1;
            volatile uint32_t log_reset : 1;
            volatile uint32_t sw_reset_rsvd_5 : 28;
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
            volatile uint32_t inst_dec0_ctrl_rsvd_7 : 26;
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
            volatile uint32_t dynamic_buf_level_full_depth : 11;
            volatile uint32_t inst_mem_level_depth_rsvd_2 : 21;
        };
        volatile uint32_t inst_mem_level_depth;
    };
    uint32_t rsvd0;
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
    uint32_t rsvd1;
    uint32_t rsvd2;
    uint32_t rsvd3;
    uint32_t rsvd4;
    uint32_t rsvd5;
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_fsm : 17;
            volatile uint32_t inst_dec0_status_rsvd_2 : 15;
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
            volatile uint32_t inst_dec0_irq_status_rsvd_4 : 26;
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
            volatile uint32_t inst_dec0_irq_mask_rsvd_4 : 26;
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
            volatile uint32_t inst_dec0_irq_clr_rsvd_4 : 26;
        };
        volatile uint32_t inst_dec0_irq_clr;
    };
    uint32_t rsvd6;
    uint32_t rsvd7;
    uint32_t rsvd8;
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_udef_cctrl_inst_status : 1;
            volatile uint32_t inst_dec0_udef_ccdisp_inst_status : 1;
            volatile uint32_t inst_huffman_wen_err_status : 1;
            volatile uint32_t inst_huffman_delay_done_err_status : 1;
            volatile uint32_t inst_huffman_early_done_err_status : 1;
            volatile uint32_t inst_huffman_unmatch_err_status : 1;
            volatile uint32_t inst_dec0_status_fifo_underflow_err_status : 6;
            volatile uint32_t cctrl_err_irq_status_rsvd_8 : 20;
        };
        volatile uint32_t cctrl_err_irq_status;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_udef_cctrl_inst_mask : 1;
            volatile uint32_t inst_dec0_udef_ccdisp_inst_mask : 1;
            volatile uint32_t inst_huffman_wen_err_mask : 1;
            volatile uint32_t inst_huffman_delay_done_err_mask : 1;
            volatile uint32_t inst_huffman_early_done_err_mask : 1;
            volatile uint32_t inst_huffman_unmatch_err_mask : 1;
            volatile uint32_t inst_dec0_status_fifo_underflow_err_mask : 6;
            volatile uint32_t cctrl_err_irq_mask_rsvd_8 : 20;
        };
        volatile uint32_t cctrl_err_irq_mask;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_udef_cctrl_inst_clr : 1;
            volatile uint32_t inst_dec0_udef_ccdisp_inst_clr : 1;
            volatile uint32_t inst_huffman_wen_err_clr : 1;
            volatile uint32_t inst_huffman_delay_done_err_clr : 1;
            volatile uint32_t inst_huffman_early_done_err_clr : 1;
            volatile uint32_t inst_huffman_unmatch_err_clr : 1;
            volatile uint32_t inst_dec0_status_fifo_underflow_err_clr : 6;
            volatile uint32_t cctrl_err_irq_clr_rsvd_8 : 20;
        };
        volatile uint32_t cctrl_err_irq_clr;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_fsm_timeout_status : 1;
            volatile uint32_t inst_huffman_timeout_status : 1;
            volatile uint32_t cctrl_timeout_irq_status_rsvd_3 : 30;
        };
        volatile uint32_t cctrl_timeout_irq_status;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_fsm_timeout_mask : 1;
            volatile uint32_t inst_huffman_timeout_mask : 1;
            volatile uint32_t cctrl_timeout_irq_mask_rsvd_3 : 30;
        };
        volatile uint32_t cctrl_timeout_irq_mask;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_fsm_timeout_clr : 1;
            volatile uint32_t inst_huffman_timeout_clr : 1;
            volatile uint32_t cctrl_timeout_irq_clr_rsvd_3 : 30;
        };
        volatile uint32_t cctrl_timeout_irq_clr;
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
            volatile uint32_t inst_dec_misc_ctrl_rsvd_4 : 24;
        };
        volatile uint32_t inst_dec_misc_ctrl;
    };
    uint32_t rsvd9;
    uint32_t rsvd10;
    uint32_t rsvd11;
    union
    {
        struct
        {
            volatile uint32_t inst_huffman_crc_en : 1;
            volatile uint32_t inst_exec_crc_en : 1;
            volatile uint32_t inst_crc_ctrl_rsvd_3 : 30;
        };
        volatile uint32_t inst_crc_ctrl;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_huffman_crc_fifo_clr : 1;
            volatile uint32_t inst_exec_crc_clr : 1;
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
    uint32_t rsvd12;
    uint32_t rsvd13;
    uint32_t rsvd14;
    uint32_t rsvd15;
    uint32_t rsvd16;
    uint32_t rsvd17;
    uint32_t rsvd18;
    uint32_t rsvd19;
    uint32_t rsvd20;
    uint32_t rsvd21;
    uint32_t rsvd22;
    union
    {
        struct
        {
            volatile uint32_t ipu_cctrl_reserved0_used : 32;
        };
        volatile uint32_t ipu_cctrl_reserved0;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_cctrl_reserved1_used : 32;
        };
        volatile uint32_t ipu_cctrl_reserved1;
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
    union
    {
        struct
        {
            volatile uint32_t ipu_cctrl_setreg_reserved0_used : 32;
        };
        volatile uint32_t ipu_cctrl_setreg_reserved0;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_cctrl_setreg_reserved1_used : 32;
        };
        volatile uint32_t ipu_cctrl_setreg_reserved1;
    };
    uint32_t rsvd23;
    uint32_t rsvd24;
    uint32_t rsvd25;
    uint32_t rsvd26;
    uint32_t rsvd27;
    uint32_t rsvd28;
    uint32_t rsvd29;
    uint32_t rsvd30;
    uint32_t rsvd31;
    uint32_t rsvd32;
    uint32_t rsvd33;
    uint32_t rsvd34;
    uint32_t rsvd35;
    uint32_t rsvd36;
    uint32_t rsvd37;
    uint32_t rsvd38;
    uint32_t rsvd39;
    uint32_t rsvd40;
    uint32_t rsvd41;
    uint32_t rsvd42;
    uint32_t rsvd43;
    uint32_t rsvd44;
    uint32_t rsvd45;
    uint32_t rsvd46;
    uint32_t rsvd47;
    uint32_t rsvd48;
    uint32_t rsvd49;
    uint32_t rsvd50;
    uint32_t rsvd51;
    uint32_t rsvd52;
    uint32_t rsvd53;
    uint32_t rsvd54;
    uint32_t rsvd55;
    uint32_t rsvd56;
    uint32_t rsvd57;
    uint32_t rsvd58;
    uint32_t rsvd59;
    uint32_t rsvd60;
    uint32_t rsvd61;
    uint32_t rsvd62;
    uint32_t rsvd63;
    uint32_t rsvd64;
    uint32_t rsvd65;
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_cur_disp_inst_id_used : 32;
        };
        volatile uint32_t inst_dec0_cur_disp_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t swdisp0_inst_id_used : 32;
        };
        volatile uint32_t swdisp0_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t swdisp1_inst_id_used : 32;
        };
        volatile uint32_t swdisp1_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t swdisp2_inst_id_used : 32;
        };
        volatile uint32_t swdisp2_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t swdisp3_inst_id_used : 32;
        };
        volatile uint32_t swdisp3_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t swdisp4_inst_id_used : 32;
        };
        volatile uint32_t swdisp4_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t swdisp5_inst_id_used : 32;
        };
        volatile uint32_t swdisp5_inst_id;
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
            volatile uint32_t inst_huffman_timeout_cnt_used : 24;
            volatile uint32_t inst_huffman_timeout_cnt_rsvd_2 : 8;
        };
        volatile uint32_t inst_huffman_timeout_cnt;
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
            volatile uint32_t inst_dec0_cur_disp_inst_used : 32;
        };
        volatile uint32_t inst_dec0_cur_disp_inst;
    };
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
            volatile uint32_t ipu_engine_idle_used : 6;
            volatile uint32_t ipu_engine_idle_rsvd_2 : 26;
        };
        volatile uint32_t ipu_engine_idle;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_engine_instq_empty_used : 6;
            volatile uint32_t ipu_engine_instq_empty_rsvd_2 : 26;
        };
        volatile uint32_t ipu_engine_instq_empty;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_jump_fsm : 6;
            volatile uint32_t inst_dec0_jump_status_rsvd_2 : 26;
        };
        volatile uint32_t inst_dec0_jump_status;
    };
    uint32_t rsvd66;
    uint32_t rsvd67;
    uint32_t rsvd68;
    uint32_t rsvd69;
    uint32_t rsvd70;
    uint32_t rsvd71;
    uint32_t rsvd72;
    uint32_t rsvd73;
    uint32_t rsvd74;
    uint32_t rsvd75;
    uint32_t rsvd76;
    uint32_t rsvd77;
    uint32_t rsvd78;
    uint32_t rsvd79;
    uint32_t rsvd80;
    uint32_t rsvd81;
    uint32_t rsvd82;
    uint32_t rsvd83;
    uint32_t rsvd84;
    uint32_t rsvd85;
    uint32_t rsvd86;
    uint32_t rsvd87;
    uint32_t rsvd88;
    uint32_t rsvd89;
    uint32_t rsvd90;
    uint32_t rsvd91;
    uint32_t rsvd92;
    uint32_t rsvd93;
    uint32_t rsvd94;
    uint32_t rsvd95;
    uint32_t rsvd96;
    uint32_t rsvd97;
    uint32_t rsvd98;
    uint32_t rsvd99;
    uint32_t rsvd100;
    uint32_t rsvd101;
    uint32_t rsvd102;
    uint32_t rsvd103;
    uint32_t rsvd104;
    uint32_t rsvd105;
    uint32_t rsvd106;
    uint32_t rsvd107;
    uint32_t rsvd108;
    uint32_t rsvd109;
    uint32_t rsvd110;
    uint32_t rsvd111;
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

typedef struct _reg_ipu_cctrl_ reg_ipu_cctrl;

#endif
