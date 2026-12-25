#ifndef _IMPL_ISP_HAL_COMMON_IFADO_INFINITY6D_REG_ISP_XVR2_H_
#define _IMPL_ISP_HAL_COMMON_IFADO_INFINITY6D_REG_ISP_XVR2_H_


typedef struct
{
    unsigned int reg_pxl_crop_en : 16;
    unsigned int : 16;
    unsigned int reg_pxl_fix_en : 16;
    unsigned int : 16;
    unsigned int reg_hs_nomask : 16;
    unsigned int : 16;
    unsigned int : 32;
    unsigned int reg_pxl_fix_range0 : 8;
    unsigned int reg_pxl_fix_range1 : 8;
    unsigned int : 16;
    unsigned int : 32;
    unsigned int reg_pxl_fix_range4 : 8;
    unsigned int : 24;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int reg_pxl_st0 : 13;
    unsigned int : 19;
    unsigned int reg_pxl_end0 : 13;
    unsigned int : 19;
    unsigned int reg_line_st0 : 13;
    unsigned int : 19;
    unsigned int reg_line_end0 : 13;
    unsigned int : 19;
    unsigned int reg_pxl_st1 : 13;
    unsigned int : 19;
    unsigned int reg_pxl_end1 : 13;
    unsigned int : 19;
    unsigned int reg_line_st1 : 13;
    unsigned int : 19;
    unsigned int reg_line_end1 : 13;
    unsigned int : 19;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int reg_pxl_st4 : 13;
    unsigned int : 19;
    unsigned int reg_pxl_end4 : 13;
    unsigned int : 19;
    unsigned int reg_line_st4 : 13;
    unsigned int : 19;
    unsigned int reg_line_end4 : 13;
    unsigned int : 19;
} __attribute__((packed)) infinity6d_reg_isp_xvr2;

#endif
