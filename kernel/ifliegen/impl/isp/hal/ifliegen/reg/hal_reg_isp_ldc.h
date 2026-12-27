#ifndef _HAL_REG_ISP_LDC_H_
#define _HAL_REG_ISP_LDC_H_



typedef struct
{
    unsigned int reg_h_ldc_en : 1;
    unsigned int : 1;
    unsigned int reg_boundary_extend : 1;
    unsigned int : 29;
    unsigned int reg_ldc_sw_rst : 1;
    unsigned int : 31;
    unsigned int reg_u0 : 15;
    unsigned int : 17;
    unsigned int reg_v0 : 15;
    unsigned int : 17;
    unsigned int reg_alpha : 12;
    unsigned int : 20;
    unsigned int reg_beta : 12;
    unsigned int : 20;
    unsigned int reg_left_crop : 11;
    unsigned int : 21;
    unsigned int reg_crop_ratio : 15;
    unsigned int : 17;
    unsigned int reg_width_inv : 15;
    unsigned int : 17;
    unsigned int reg_valid_fraction : 4;
    unsigned int : 28;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int reg_pattern_gen_y_0 : 8;
    unsigned int reg_pattern_gen_u_0 : 8;
    unsigned int : 16;
    unsigned int reg_pattern_gen_v_0 : 8;
    unsigned int reg_pattern_gen_y_1 : 8;
    unsigned int : 16;
    unsigned int reg_pattern_gen_u_1 : 8;
    unsigned int reg_pattern_gen_v_1 : 8;
    unsigned int : 16;
    unsigned int reg_pattern_gen_colorbar_w_m1 : 8;
    unsigned int : 7;
    unsigned int reg_pattern_gen_en : 1;
    unsigned int : 16;
    unsigned int reg_irq_mask : 4;
    unsigned int : 28;
    unsigned int reg_irq_force : 4;
    unsigned int : 28;
    unsigned int reg_irq_clr : 4;
    unsigned int : 28;
    unsigned int reg_irq_final_status : 4;
    unsigned int : 28;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int reg_rd_img_w_m1 : 12;
    unsigned int : 20;
    unsigned int reg_rd_img_h_m1 : 12;
    unsigned int : 20;
    unsigned int reg_coordinate_x : 13;
    unsigned int : 19;
    unsigned int reg_coordinate_y : 13;
    unsigned int : 19;
    unsigned int : 32;
    unsigned int reg_fifo_full_flag : 1;
    unsigned int reg_next_x_plus3 : 1;
    unsigned int reg_next_x_plus4 : 1;
    unsigned int reg_next_x_plus5_more : 1;
    unsigned int reg_over_x_skip_limit : 1;
    unsigned int : 27;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int reg_sram_bist_fail : 1;
    unsigned int : 31;
    unsigned int reg_testbus_out_0 : 16;
    unsigned int : 16;
    unsigned int reg_testbus_out_1 : 8;
    unsigned int : 4;
    unsigned int reg_testbus_sel : 4;
    unsigned int : 16;
    unsigned int reg_dummy0 : 16;
    unsigned int : 16;
    unsigned int reg_dummy1 : 16;
    unsigned int : 16;
} __attribute__((packed)) hal_reg_isp_ldc;

#endif
