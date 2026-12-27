#ifndef _REG_IPU_CTRL_H_
#define _REG_IPU_CTRL_H_

typedef struct _reg_ipu_ctrl0_ reg_ipu_ctrl;

#include "ipu_std_datatype.h"

struct _reg_ipu_ctrl0_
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
            volatile uint32_t sw_reset_rsvd_8 : 1;
            volatile uint32_t vec_reset : 1;
            volatile uint32_t scalar_reset : 1;
            volatile uint32_t trig_reset : 1;
            volatile uint32_t settable_reset : 1;
            volatile uint32_t tilegroup_reset : 1;
            volatile uint32_t sw_reset_rsvd_14 : 19;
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
            volatile uint32_t ipu_ctrl_end_task_prot : 1;
            volatile uint32_t ipu_ctrl_vsetcomb_bypass_en : 1;
            volatile uint32_t ipu_ctrl_tg_serial_mode : 1;
            volatile uint32_t ipu_ctrl_off_es_flag : 1;
            volatile uint32_t ipu_ctrl_prefetch_rdy_en : 1;
            volatile uint32_t ipu_ctrl_end_task_single_step_mode : 1;
            volatile uint32_t inst_dec0_ctrl_rsvd_14 : 19;
        };
        volatile uint32_t inst_dec0_ctrl;
    };
    union
    {
        struct
        {
            volatile uint32_t tg_end_task_clk_force_on : 1;
            volatile uint32_t tg_inst_gen_clk_force_on : 1;
            volatile uint32_t tg_done_gen_clk_force_on : 1;
            volatile uint32_t tg_instq_clk_force_on : 1;
            volatile uint32_t tg_fetch_ctrl_clk_force_on : 1;
            volatile uint32_t tg_dep_chk_clk_force_on : 1;
            volatile uint32_t tilegroup_clk_force_rsvd_7 : 26;
        };
        volatile uint32_t tilegroup_clk_force;
    };
    volatile uint32_t rsvd0;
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
            volatile uint32_t inst_dec0_fsm : 24;
            volatile uint32_t inst_dec0_status_rsvd_2 : 8;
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
            volatile uint32_t inst_dec0_irq_mask_rsvd_2 : 1;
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
            volatile uint32_t inst_dec0_irq_clr_rsvd_2 : 1;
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
            volatile uint32_t ipu_ctrl_err_irq_status_rsvd_5 : 4;
            volatile uint32_t cmd_fifo_latch_depth_mismatch_status : 1;
            volatile uint32_t cmd_fifo_latch_rdata_mismatch_status : 1;
            volatile uint32_t cmd_fifo_latch_empty_mismatch_status : 1;
            volatile uint32_t ipu_ctrl_err_irq_status_rsvd_9 : 21;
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
            volatile uint32_t ipu_ctrl_err_irq_mask_rsvd_5 : 4;
            volatile uint32_t cmd_fifo_latch_depth_mismatch_mask : 1;
            volatile uint32_t cmd_fifo_latch_rdata_mismatch_mask : 1;
            volatile uint32_t cmd_fifo_latch_empty_mismatch_mask : 1;
            volatile uint32_t ipu_ctrl_err_irq_mask_rsvd_9 : 21;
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
            volatile uint32_t ipu_ctrl_err_irq_clr_rsvd_5 : 4;
            volatile uint32_t cmd_fifo_latch_depth_mismatch_clr : 1;
            volatile uint32_t cmd_fifo_latch_rdata_mismatch_clr : 1;
            volatile uint32_t cmd_fifo_latch_empty_mismatch_clr : 1;
            volatile uint32_t ipu_ctrl_err_irq_clr_rsvd_9 : 21;
        };
        volatile uint32_t ipu_ctrl_err_irq_clr;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_fsm_timeout_status : 1;
            volatile uint32_t ipu_frame_timeout_status : 1;
            volatile uint32_t ipu_ctrl_timeout_irq_status_rsvd_3 : 30;
        };
        volatile uint32_t ipu_ctrl_timeout_irq_status;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_fsm_timeout_mask : 1;
            volatile uint32_t ipu_frame_timeout_mask : 1;
            volatile uint32_t ipu_ctrl_timeout_irq_mask_rsvd_3 : 30;
        };
        volatile uint32_t ipu_ctrl_timeout_irq_mask;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_fsm_timeout_clr : 1;
            volatile uint32_t ipu_frame_timeout_clr : 1;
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
            volatile uint32_t inst_dec0_vec_pipo_pass_en : 2;
            volatile uint32_t inst_dec0_dma_pipo_pass_en : 7;
            volatile uint32_t inst_dec0_settable_pipo_pass_en : 2;
            volatile uint32_t inst_dec0_pingpong_pass_en_rsvd_5 : 1;
            volatile uint32_t inst_risc_depend0_pipo_pass_en : 2;
            volatile uint32_t inst_risc_flag_pipo_pass_en : 2;
            volatile uint32_t inst_risc_task_pipo_pass_en : 2;
            volatile uint32_t inst_pipo_arb_en : 1;
            volatile uint32_t inst_risc_depend1_pipo_pass_en : 2;
            volatile uint32_t inst_dec0_pingpong_pass_en_rsvd_11 : 9;
        };
        volatile uint32_t inst_dec0_pingpong_pass_en;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_conv_idle_sel : 1;
            volatile uint32_t inst_dec0_engine_idle_sel_rsvd_2 : 1;
            volatile uint32_t inst_dec0_vec_idle_sel : 1;
            volatile uint32_t inst_dec0_dma_idle_sel : 7;
            volatile uint32_t inst_dec0_engine_idle_sel_rsvd_5 : 6;
            volatile uint32_t inst_dec0_settable_idle_sel : 1;
            volatile uint32_t inst_dec0_engine_idle_sel_rsvd_7 : 15;
        };
        volatile uint32_t inst_dec0_engine_idle_sel;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_check_busy : 7;
            volatile uint32_t inst_dec0_evr_depend_check_busy_en_rsvd_2 : 1;
            volatile uint32_t setmmu_check_busy : 2;
            volatile uint32_t l3dma_check_busy : 4;
            volatile uint32_t inst_dec0_evr_depend_check_busy_en_rsvd_5 : 18;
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
    volatile uint32_t rsvd8;
    volatile uint32_t rsvd9;
    volatile uint32_t rsvd10;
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
            volatile uint32_t dma_dy_pri_en : 7;
            volatile uint32_t inst_dec0_dma_dy_pri_en_rsvd_2 : 25;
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
            volatile uint32_t ipu_ctrl_end_task_fsm_used : 10;
            volatile uint32_t ipu_ctrl_end_task_fsm_rsvd_2 : 22;
        };
        volatile uint32_t ipu_ctrl_end_task_fsm;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_ctrl_end_task_rst_cnt : 9;
            volatile uint32_t ipu_ctrl_end_task_trig_rst : 1;
            volatile uint32_t ipu_ctrl_end_task_dec_rst : 1;
            volatile uint32_t ipu_ctrl_end_task_log_rst : 1;
            volatile uint32_t ipu_ctrl_end_task_rst_state_rsvd_5 : 20;
        };
        volatile uint32_t ipu_ctrl_end_task_rst_state;
    };
    volatile uint32_t rsvd11;
    union
    {
        struct
        {
            volatile uint32_t instq_tg_dep_sel_used : 1;
            volatile uint32_t instq_tg_dep_sel_rsvd_2 : 31;
        };
        volatile uint32_t instq_tg_dep_sel;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_ctrl_thread_pri_used : 1;
            volatile uint32_t ipu_ctrl_thread_pri_rsvd_2 : 31;
        };
        volatile uint32_t ipu_ctrl_thread_pri;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_frame_timeout_threshold_used : 32;
        };
        volatile uint32_t ipu_frame_timeout_threshold;
    };
    volatile uint32_t rsvd12;
    volatile uint32_t rsvd13;
    volatile uint32_t rsvd14;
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
            volatile uint32_t ipu_ctrl_end_task_cnt_threshold_used : 8;
            volatile uint32_t ipu_ctrl_end_task_cnt_threshold_rsvd_2 : 24;
        };
        volatile uint32_t ipu_ctrl_end_task_cnt_threshold;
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
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_cur_ctrl_inst_id_used : 32;
        };
        volatile uint32_t inst_dec0_cur_ctrl_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_cur_cctrl_inst_id_used : 32;
        };
        volatile uint32_t inst_dec0_cur_cctrl_inst_id;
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
            volatile uint32_t settable0_inst_id_used : 32;
        };
        volatile uint32_t settable0_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t conv_inst_id_used : 32;
        };
        volatile uint32_t conv_inst_id;
    };
    volatile uint32_t rsvd78;
    union
    {
        struct
        {
            volatile uint32_t vec_inst_id_used : 32;
        };
        volatile uint32_t vec_inst_id;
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
            volatile uint32_t settable1_inst_id_used : 32;
        };
        volatile uint32_t settable1_inst_id;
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
            volatile uint32_t l3dma0_qid0_load_inst_id_used : 32;
        };
        volatile uint32_t l3dma0_qid0_load_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t l3dma0_qid0_store_inst_id_used : 32;
        };
        volatile uint32_t l3dma0_qid0_store_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t tilegroup_inst_id_used : 32;
        };
        volatile uint32_t tilegroup_inst_id;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_ctrl_fetch_inst_id_used : 32;
        };
        volatile uint32_t inst_dec0_ctrl_fetch_inst_id;
    };
    volatile uint32_t rsvd79;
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
    volatile uint32_t rsvd80;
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
            volatile uint32_t inst_dec0_set_reg_FF58_used : 32;
        };
        volatile uint32_t inst_dec0_set_reg_FF58;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_set_reg_FF5C_used : 32;
        };
        volatile uint32_t inst_dec0_set_reg_FF5C;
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
            volatile uint32_t inst_dec0_set_reg_FFC4_used : 32;
        };
        volatile uint32_t inst_dec0_set_reg_FFC4;
    };
    union
    {
        struct
        {
            volatile uint32_t inst_dec0_set_reg_FFC8_used : 32;
        };
        volatile uint32_t inst_dec0_set_reg_FFC8;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_engine_idle_used : 25;
            volatile uint32_t ipu_engine_idle_rsvd_2 : 7;
        };
        volatile uint32_t ipu_engine_idle;
    };
    union
    {
        struct
        {
            volatile uint32_t ipu_engine_instq_empty_used : 24;
            volatile uint32_t ipu_engine_instq_empty_rsvd_2 : 8;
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
    union
    {
        struct
        {
            volatile uint32_t setcomb_trig_idle_used : 1;
            volatile uint32_t setcomb_trig_idle_rsvd_2 : 31;
        };
        volatile uint32_t setcomb_trig_idle;
    };
    volatile uint32_t rsvd81;
    volatile uint32_t rsvd82;
    volatile uint32_t rsvd83;
    volatile uint32_t rsvd84;
    volatile uint32_t rsvd85;
    volatile uint32_t rsvd86;
    volatile uint32_t rsvd87;
    volatile uint32_t rsvd88;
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
    volatile uint32_t rsvd90;
    volatile uint32_t rsvd91;
    volatile uint32_t rsvd92;
    volatile uint32_t rsvd93;
    volatile uint32_t rsvd94;
    union
    {
        struct
        {
            volatile uint32_t tg_debug_reg0_used : 32;
        };
        volatile uint32_t tg_debug_reg0;
    };
    union
    {
        struct
        {
            volatile uint32_t tg_debug_reg1_used : 32;
        };
        volatile uint32_t tg_debug_reg1;
    };
    union
    {
        struct
        {
            volatile uint32_t tg_debug_reg2_used : 32;
        };
        volatile uint32_t tg_debug_reg2;
    };
    union
    {
        struct
        {
            volatile uint32_t tg_debug_reg3_used : 32;
        };
        volatile uint32_t tg_debug_reg3;
    };
    union
    {
        struct
        {
            volatile uint32_t tg_debug_reg4_used : 32;
        };
        volatile uint32_t tg_debug_reg4;
    };
    union
    {
        struct
        {
            volatile uint32_t tg_debug_reg5_used : 32;
        };
        volatile uint32_t tg_debug_reg5;
    };
    union
    {
        struct
        {
            volatile uint32_t tg_debug_reg6_used : 32;
        };
        volatile uint32_t tg_debug_reg6;
    };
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
    union
    {
        struct
        {
            volatile uint32_t dma0_axi_mode_force_en : 1;
            volatile uint32_t dma1_axi_mode_force_en : 1;
            volatile uint32_t dma2_axi_mode_force_en : 1;
            volatile uint32_t dma3_axi_mode_force_en : 1;
            volatile uint32_t dma_load_axi_mode_force_en_rsvd_5 : 28;
        };
        volatile uint32_t dma_load_axi_mode_force_en;
    };
    union
    {
        struct
        {
            volatile uint32_t dma0_axi_mode_force_mode : 2;
            volatile uint32_t dma1_axi_mode_force_mode : 2;
            volatile uint32_t dma2_axi_mode_force_mode : 2;
            volatile uint32_t dma3_axi_mode_force_mode : 2;
            volatile uint32_t dma_load_axi_mode_force_mode_rsvd_5 : 24;
        };
        volatile uint32_t dma_load_axi_mode_force_mode;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_store_dst_done_sel_used : 2;
            volatile uint32_t dma_store_dst_done_sel_rsvd_2 : 30;
        };
        volatile uint32_t dma_store_dst_done_sel;
    };
    union
    {
        struct
        {
            volatile uint32_t dma_load_axi_mode_round_mode_used : 1;
            volatile uint32_t dma_load_axi_mode_round_mode_rsvd_2 : 31;
        };
        volatile uint32_t dma_load_axi_mode_round_mode;
    };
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
    volatile uint32_t rsvd176;
    volatile uint32_t rsvd177;
    volatile uint32_t rsvd178;
    volatile uint32_t rsvd179;
    volatile uint32_t rsvd180;
    volatile uint32_t rsvd181;
    volatile uint32_t rsvd182;
    volatile uint32_t rsvd183;
    volatile uint32_t rsvd184;
    volatile uint32_t rsvd185;
    volatile uint32_t rsvd186;
    volatile uint32_t rsvd187;
    volatile uint32_t rsvd188;
    volatile uint32_t rsvd189;
    volatile uint32_t rsvd190;
    volatile uint32_t rsvd191;
    volatile uint32_t rsvd192;
    volatile uint32_t rsvd193;
    volatile uint32_t rsvd194;
    volatile uint32_t rsvd195;
    volatile uint32_t rsvd196;
    volatile uint32_t rsvd197;
    volatile uint32_t rsvd198;
    union
    {
        struct
        {
            volatile uint32_t cmd_fifo_latch_depth_mismatch_force_irq : 1;
            volatile uint32_t cmd_fifo_latch_rdata_mismatch_force_irq : 1;
            volatile uint32_t cmd_fifo_latch_empty_mismatch_force_irq : 1;
            volatile uint32_t dynamic_cmd_fifo_switch_en : 1;
            volatile uint32_t ipu_ctrl_cmd_latch_fifo_ctrl_rsvd_5 : 28;
        };
        volatile uint32_t ipu_ctrl_cmd_latch_fifo_ctrl;
    };
};

typedef struct _reg_ipu_ctrl0_ reg_ipu_ctrl;

#endif
