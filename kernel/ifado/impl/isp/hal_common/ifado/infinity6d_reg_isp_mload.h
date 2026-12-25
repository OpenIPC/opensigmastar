#ifndef _IMPL_ISP_HAL_COMMON_IFADO_INFINITY6D_REG_ISP_MLOAD_H_
#define _IMPL_ISP_HAL_COMMON_IFADO_INFINITY6D_REG_ISP_MLOAD_H_


typedef struct
{
    unsigned int reg_isp_load_sram_id : 5;
    unsigned int : 3;
    unsigned int reg_isp_sram_read_id : 5;
    unsigned int : 19;
    unsigned int reg_isp_load_amount : 16;
    unsigned int : 16;
    unsigned int reg_isp_sram_st_addr : 16;
    unsigned int : 16;
    unsigned int reg_isp_load_st_addr_0 : 16;
    unsigned int : 16;
    unsigned int reg_isp_load_st_addr_1 : 16;
    unsigned int : 16;
    unsigned int reg_isp_sram_rd_addr : 16;
    unsigned int : 16;
    unsigned int reg_isp_sram_read_data_0 : 16;
    unsigned int : 16;
    unsigned int reg_isp_sram_read_data_1 : 16;
    unsigned int : 16;
    unsigned int reg_isp_sram_read_data_2 : 16;
    unsigned int : 16;
    unsigned int reg_isp_load_register_w1r : 1;
    unsigned int reg_isp_load_st_w1r : 1;
    unsigned int reg_isp_sram_read_w1r : 1;
    unsigned int reg_isp_load_start_error_clear_w1r : 1;
    unsigned int : 28;
    unsigned int reg_isp_load_start_error : 1;
    unsigned int reg_load_busy : 1;
    unsigned int : 30;
    unsigned int reg_isp_sram_width : 2;
    unsigned int : 6;
    unsigned int reg_isp_sram_rw : 1;
    unsigned int reg_isp_miu2sram_en : 1;
    unsigned int reg_isp_load_register_non_full : 1;
    unsigned int reg_isp_load_done : 1;
    unsigned int reg_isp_load_wait_hardware_ready_en : 1;
    unsigned int reg_isp_load_water_level : 2;
    unsigned int reg_isp_load_sw_rst : 1;
    unsigned int : 16;
    unsigned int reg_isp_sram_read_data_h : 16;
    unsigned int : 16;
    unsigned int : 32;
    unsigned int reg_isp_mload_seg_sel : 3;
    unsigned int : 29;
} __attribute__((packed)) infinity6d_reg_isp_mload;

#endif
