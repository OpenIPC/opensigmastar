#ifndef _CHIP_COMMON_ISPSCL_HAL_MERCURY6_PUB_MERCURY6_REG_ISP_YUV2BAY_H_
#define _CHIP_COMMON_ISPSCL_HAL_MERCURY6_PUB_MERCURY6_REG_ISP_YUV2BAY_H_


typedef struct
{
    unsigned int reg_yuv2bayer_en : 1;
    unsigned int : 31;
    unsigned int reg_src_width_m1 : 12;
    unsigned int : 20;
    unsigned int reg_yc_swap : 1;
    unsigned int reg_uv_swap : 1;
    unsigned int reg_sensor_array : 2;
    unsigned int reg_yuv2bayer_pipe_guard_cycle : 7;
    unsigned int reg_yuv2bayer_pipe_save_power_en : 1;
    unsigned int reg_yuv2bayer_hs_en : 1;
    unsigned int : 19;
    unsigned int reg_422to444_mode : 1;
    unsigned int : 3;
    unsigned int reg_yuv2bayer_mode : 2;
    unsigned int : 26;
    unsigned int reg_yuv2bayer_m11 : 13;
    unsigned int : 19;
    unsigned int reg_yuv2bayer_m12 : 13;
    unsigned int : 19;
    unsigned int reg_yuv2bayer_m13 : 13;
    unsigned int : 19;
    unsigned int reg_yuv2bayer_m21 : 13;
    unsigned int : 19;
    unsigned int : 32;
    unsigned int reg_yuv2bayer_m23 : 13;
    unsigned int : 19;
    unsigned int reg_yuv2bayer_m31 : 13;
    unsigned int : 19;
    unsigned int reg_yuv2bayer_m32 : 13;
    unsigned int : 19;
    unsigned int reg_yuv2bayer_m33 : 13;
    unsigned int : 19;
    unsigned int reg_yuv2bayer_y_offset : 9;
    unsigned int : 23;
    unsigned int reg_yuv2bayer_u_offset : 9;
    unsigned int : 23;
    unsigned int reg_yuv2bayer_v_offset : 9;
    unsigned int : 23;
} __attribute__((packed)) Mercury6_reg_isp_yuv2bay;

#endif
