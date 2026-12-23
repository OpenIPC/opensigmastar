#ifndef _INTERFACE_INCLUDE_IPU_REG_IPU_CTRL_H_
#define _INTERFACE_INCLUDE_IPU_REG_IPU_CTRL_H_

#include <linux/types.h>

struct _reg_ipu_ctrl_
{
    union
    {
        struct
        {
            volatile uint32_t sw_reset_used : 1;
            volatile uint32_t inst_dec0_reset : 1;
            volatile uint32_t sw_reset_rsvd_3 : 1;
            volatile uint32_t sw_reset_rsvd_4 : 1;
            volatile uint32_t sw_reset_rsvd_5 : 1;
            volatile uint32_t log_reset : 1;
            volatile uint32_t conv_reset : 1;
            volatile uint32_t vec0_reset : 1;
            volatile uint32_t vec1_reset : 1;
            volatile uint32_t scalar_reset : 1;
            volatile uint32_t sw_reset_rsvd_11 : 22;
        };
        volatile uint32_t sw_reset;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_mem0_cfg_rsvd_1 : 9;
            volatile uint32_t inst_dec0_buf_mode : 1;
            volatile uint32_t inst_dec0_buf_level_full_depth : 9;
            volatile uint32_t inst_mem0_cfg_rsvd_4 : 13;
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
            volatile uint32_t inst_dec0_ipu_ctrl_disp_mode : 1;
            volatile uint32_t inst_dec0_ctrl_rsvd_8 : 25;
        };
        volatile uint32_t inst_dec0_ctrl;
    };
    uint32_t rsvd0;
    uint32_t rsvd1;
    uint32_t rsvd2;
    uint32_t rsvd3;
    uint32_t rsvd4;
    uint32_t rsvd5;
    uint32_t rsvd6;
    uint32_t rsvd7;
    uint32_t rsvd8;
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
            volatile uint32_t inst_mem0_depth_used : 9;
            volatile uint32_t inst_mem0_depth_rsvd_2 : 23;
        };
        volatile uint32_t inst_mem0_depth;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_mem0_wr_ptr : 8;
            volatile uint32_t inst_mem0_wptr_rsvd_2 : 24;
        };
        volatile uint32_t inst_mem0_wptr;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_mem0_rd_ptr : 8;
            volatile uint32_t inst_mem0_rptr_rsvd_2 : 24;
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
            volatile uint32_t inst_dec0_fsm : 22;
            volatile uint32_t inst_dec0_status_rsvd_2 : 10;
        };
        volatile uint32_t inst_dec0_status;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_done_irq_status : 1;
            volatile uint32_t inst_dec0_irq_status_rsvd_2 : 1;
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
            volatile uint32_t inst_dec0_irq_mask_rsvd_2 : 1;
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
            volatile uint32_t inst_dec0_irq_clr_rsvd_2 : 1;
            volatile uint32_t int_immed_dec0_irq_clr : 4;
            volatile uint32_t inst_dec0_irq_clr_rsvd_4 : 26;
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
            volatile uint32_t ipu_ctrl_err_irq_status_rsvd_5 : 28;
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
            volatile uint32_t ipu_ctrl_err_irq_mask_rsvd_5 : 28;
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
            volatile uint32_t ipu_ctrl_err_irq_clr_rsvd_5 : 28;
        };
        volatile uint32_t ipu_ctrl_err_irq_clr;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_fsm_timeout_status : 1;
            volatile uint32_t ipu_ctrl_timeout_irq_status_rsvd_2 : 31;
        };
        volatile uint32_t ipu_ctrl_timeout_irq_status;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_fsm_timeout_mask : 1;
            volatile uint32_t ipu_ctrl_timeout_irq_mask_rsvd_2 : 31;
        };
        volatile uint32_t ipu_ctrl_timeout_irq_mask;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_fsm_timeout_clr : 1;
            volatile uint32_t ipu_ctrl_timeout_irq_clr_rsvd_2 : 31;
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
            volatile uint32_t inst_dec0_dma_pipo_pass_en : 8;
            volatile uint32_t inst_risc_depend0_pipo_pass_en : 2;
            volatile uint32_t inst_risc_flag_pipo_pass_en : 2;
            volatile uint32_t inst_risc_task_pipo_pass_en : 2;
            volatile uint32_t inst_pipo_arb_en : 1;
            volatile uint32_t inst_dec0_pingpong_pass_en_rsvd_9 : 11;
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
            volatile uint32_t inst_dec0_dma_idle_sel : 8;
            volatile uint32_t inst_dec0_dma_load_evr_busy_sel : 8;
            volatile uint32_t inst_dec0_engine_idle_sel_rsvd_6 : 13;
        };
        volatile uint32_t inst_dec0_engine_idle_sel;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_check_busy : 8;
            volatile uint32_t setmmu_check_busy : 2;
            volatile uint32_t inst_dec0_evr_depend_check_busy_en_rsvd_3 : 22;
        };
        volatile uint32_t inst_dec0_evr_depend_check_busy_en;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_exec_crc_en : 1;
            volatile uint32_t inst_crc_ctrl_rsvd_2 : 31;
        };
        volatile uint32_t inst_crc_ctrl;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_exec_crc_clr : 1;
            volatile uint32_t inst_crc_clr_rsvd_2 : 31;
        };
        volatile uint32_t inst_crc_clr;
    };
    uint32_t rsvd9;
    uint32_t rsvd10;
    uint32_t rsvd11;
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
            volatile uint32_t dma_dy_pri_en : 8;
            volatile uint32_t inst_dec0_dma_dy_pri_en_rsvd_2 : 24;
        };
        volatile uint32_t inst_dec0_dma_dy_pri_en;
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
    uint32_t rsvd22;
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
    uint32_t rsvd86;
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
    union
    {
        struct
        {
            volatile uint32_t dma1_inst_id_used : 32;
        };
        volatile uint32_t dma1_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t dma2_inst_id_used : 32;
        };
        volatile uint32_t dma2_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t dma3_inst_id_used : 32;
        };
        volatile uint32_t dma3_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t dma4_inst_id_used : 32;
        };
        volatile uint32_t dma4_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t dma5_inst_id_used : 32;
        };
        volatile uint32_t dma5_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t dma6_inst_id_used : 32;
        };
        volatile uint32_t dma6_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t dma7_inst_id_used : 32;
        };
        volatile uint32_t dma7_inst_id;
    };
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
    union
    {
        struct
        {
            volatile uint32_t risc_depend2_inst_id_used : 32;
        };
        volatile uint32_t risc_depend2_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t risc_depend3_inst_id_used : 32;
        };
        volatile uint32_t risc_depend3_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t risc_depend4_inst_id_used : 32;
        };
        volatile uint32_t risc_depend4_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t risc_depend5_inst_id_used : 32;
        };
        volatile uint32_t risc_depend5_inst_id;
    };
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
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_cur_disp_head_used : 32;
        };
        volatile uint32_t inst_dec0_cur_disp_head;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_cur_disp_inst_used : 32;
        };
        volatile uint32_t inst_dec0_cur_disp_inst;
    };
    uint32_t rsvd87;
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
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_set_reg_FF3C_used : 32;
        };
        volatile uint32_t inst_dec0_set_reg_FF3C;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_set_reg_FF40_used : 32;
        };
        volatile uint32_t inst_dec0_set_reg_FF40;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_set_reg_FF44_used : 32;
        };
        volatile uint32_t inst_dec0_set_reg_FF44;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_set_reg_FF48_used : 32;
        };
        volatile uint32_t inst_dec0_set_reg_FF48;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_set_reg_FF4C_used : 32;
        };
        volatile uint32_t inst_dec0_set_reg_FF4C;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_set_reg_FF50_used : 32;
        };
        volatile uint32_t inst_dec0_set_reg_FF50;
    };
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
            volatile uint32_t ipu_engine_idle_used : 21;
            volatile uint32_t ipu_engine_idle_rsvd_2 : 11;
        };
        volatile uint32_t ipu_engine_idle;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_engine_instq_empty_used : 21;
            volatile uint32_t ipu_engine_instq_empty_rsvd_2 : 11;
        };
        volatile uint32_t ipu_engine_instq_empty;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_jump_fsm : 3;
            volatile uint32_t inst_dec0_jump_status_rsvd_2 : 29;
        };
        volatile uint32_t inst_dec0_jump_status;
    };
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
    union
    {
        struct
        {
            volatile uint32_t dma0_crc_result_used : 24;
            volatile uint32_t dma0_crc_result_rsvd_2 : 8;
        };
        volatile uint32_t dma0_crc_result;
    };
    union
    {
        struct
        {
            volatile uint32_t dma1_crc_result_used : 24;
            volatile uint32_t dma1_crc_result_rsvd_2 : 8;
        };
        volatile uint32_t dma1_crc_result;
    };
    union
    {
        struct
        {
            volatile uint32_t dma2_crc_result_used : 24;
            volatile uint32_t dma2_crc_result_rsvd_2 : 8;
        };
        volatile uint32_t dma2_crc_result;
    };
    union
    {
        struct
        {
            volatile uint32_t dma3_crc_result_used : 24;
            volatile uint32_t dma3_crc_result_rsvd_2 : 8;
        };
        volatile uint32_t dma3_crc_result;
    };
    union
    {
        struct
        {
            volatile uint32_t dma4_crc_result_used : 24;
            volatile uint32_t dma4_crc_result_rsvd_2 : 8;
        };
        volatile uint32_t dma4_crc_result;
    };
    union
    {
        struct
        {
            volatile uint32_t dma5_crc_result_used : 24;
            volatile uint32_t dma5_crc_result_rsvd_2 : 8;
        };
        volatile uint32_t dma5_crc_result;
    };
    union
    {
        struct
        {
            volatile uint32_t dma6_crc_result_used : 24;
            volatile uint32_t dma6_crc_result_rsvd_2 : 8;
        };
        volatile uint32_t dma6_crc_result;
    };
    union
    {
        struct
        {
            volatile uint32_t dma7_crc_result_used : 24;
            volatile uint32_t dma7_crc_result_rsvd_2 : 8;
        };
        volatile uint32_t dma7_crc_result;
    };
};

typedef struct _reg_ipu_ctrl_ reg_ipu_ctrl;

#endif
