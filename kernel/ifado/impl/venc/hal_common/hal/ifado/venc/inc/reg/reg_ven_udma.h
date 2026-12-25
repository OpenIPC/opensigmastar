#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_INC_REG_REG_VEN_UDMA_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_INC_REG_REG_VEN_UDMA_H_

#include "../../../../common/inc/mhve_def.h"

struct _reg_reg_ven_udma_
{
    union
    {
        struct
        {
            uint32 reg_udma_ifc_en : 1;
            uint32 reg_udma_ring_en : 1;
            uint32 reg_udma_read_en : 1;
            uint32 udma_00_rsvd_4 : 29;
        };
        uint32 reg_00;
    };
    uint32 reg_00_addr;
    union
    {
        struct
        {
            uint32 reg_udma_y_header_addr : 32;
        };
        uint32 reg_01;
    };
    uint32 reg_01_addr;
    uint32 reg_02;
    uint32 reg_02_addr;
    uint32 reg_03;
    uint32 reg_03_addr;
    union
    {
        struct
        {
            uint32 reg_udma_c_header_addr : 32;
        };
        uint32 reg_04;
    };
    uint32 reg_04_addr;
    uint32 reg_05;
    uint32 reg_05_addr;
    uint32 reg_06;
    uint32 reg_06_addr;
    union
    {
        struct
        {
            uint32 reg_udma_y_addr : 32;
        };
        uint32 reg_07;
    };
    uint32 reg_07_addr;
    uint32 reg_08;
    uint32 reg_08_addr;
    uint32 reg_09;
    uint32 reg_09_addr;
    union
    {
        struct
        {
            uint32 reg_udma_c_addr : 32;
        };
        uint32 reg_0a;
    };
    uint32 reg_0a_addr;
    uint32 reg_0b;
    uint32 reg_0b_addr;
    uint32 reg_0c;
    uint32 reg_0c_addr;
    union
    {
        struct
        {
            uint32 reg_udma_c_stride : 16;
            uint32 reg_udma_y_stride : 16;
        };
        uint32 reg_0d;
    };
    uint32 reg_0d_addr;
    union
    {
        struct
        {
            uint32 reg_udma_y_payload_size : 24;
            uint32 udma_0e_rsvd_2 : 8;
        };
        uint32 reg_0e;
    };
    uint32 reg_0e_addr;
    union
    {
        struct
        {
            uint32 reg_udma_c_payload_size : 24;
            uint32 udma_0f_rsvd_2 : 8;
        };
        uint32 reg_0f;
    };
    uint32 reg_0f_addr;
    union
    {
        struct
        {
            uint32 reg_colorbar_idx : 3;
            uint32 reg_colorbar_en : 1;
            uint32 udma_10_rsvd_3 : 28;
        };
        uint32 reg_10;
    };
    uint32 reg_10_addr;
    union
    {
        struct
        {
            uint32 reg_scdn_src_height : 14;
            uint32 udma_11_rsvd_2 : 2;
            uint32 reg_scdn_src_width : 14;
            uint32 udma_11_rsvd_4 : 2;
        };
        uint32 reg_11;
    };
    uint32 reg_11_addr;
    union
    {
        struct
        {
            uint32 reg_scdn_en : 1;
            uint32 reg_scdn_bypass : 1;
            uint32 reg_avg_444to420 : 1;
            uint32 reg_dda_v_enable : 1;
            uint32 reg_dda_h_enable : 1;
            uint32 udma_12_rsvd_6 : 27;
        };
        uint32 reg_12;
    };
    uint32 reg_12_addr;
    union
    {
        struct
        {
            uint32 reg_dda_v_ratio : 16;
            uint32 reg_dda_h_ratio : 16;
        };
        uint32 reg_13;
    };
    uint32 reg_13_addr;
    union
    {
        struct
        {
            uint32 reg_dda_out_height : 14;
            uint32 udma_14_rsvd_2 : 2;
            uint32 reg_dda_out_width : 14;
            uint32 udma_14_rsvd_4 : 2;
        };
        uint32 reg_14;
    };
    uint32 reg_14_addr;
    union
    {
        struct
        {
            uint32 reg_h_factor_ini : 23;
            uint32 udma_15_rsvd_2 : 2;
            uint32 reg_hsd_enable : 1;
            uint32 udma_15_rsvd_4 : 6;
        };
        uint32 reg_15;
    };
    uint32 reg_15_addr;
    union
    {
        struct
        {
            uint32 reg_h_factor : 23;
            uint32 udma_16_rsvd_2 : 9;
        };
        uint32 reg_16;
    };
    uint32 reg_16_addr;
    union
    {
        struct
        {
            uint32 reg_h_coring_th_c : 6;
            uint32 reg_h_coring_en_c : 1;
            uint32 reg_h_fix_coef_sel_c : 1;
            uint32 reg_h_fix_coef_mod_c : 3;
            uint32 reg_h_bilinear_en_c : 1;
            uint32 reg_h_bicubic_en_c : 1;
            uint32 reg_h_coring_en_y : 1;
            uint32 reg_h_coring_th_y : 6;
            uint32 reg_h_fix_coef_sel_y : 1;
            uint32 reg_h_fix_coef_mod_y : 3;
            uint32 reg_h_bilinear_en_y : 1;
            uint32 reg_h_bicubic_en_y : 1;
            uint32 udma_17_rsvd_13 : 6;
        };
        uint32 reg_17;
    };
    uint32 reg_17_addr;
    union
    {
        struct
        {
            uint32 reg_v_factor_ini : 23;
            uint32 udma_18_rsvd_2 : 2;
            uint32 reg_vsd_enable : 1;
            uint32 udma_18_rsvd_4 : 6;
        };
        uint32 reg_18;
    };
    uint32 reg_18_addr;
    union
    {
        struct
        {
            uint32 reg_v_factor : 23;
            uint32 udma_19_rsvd_2 : 9;
        };
        uint32 reg_19;
    };
    uint32 reg_19_addr;
    union
    {
        struct
        {
            uint32 reg_v_coring_th_c : 6;
            uint32 reg_v_coring_en_c : 1;
            uint32 reg_v_fix_coef_sel_c : 1;
            uint32 reg_v_fix_coef_mod_c : 3;
            uint32 reg_v_bilinear_en_c : 1;
            uint32 reg_v_bicubic_en_c : 1;
            uint32 reg_v_coring_en_y : 1;
            uint32 reg_v_coring_th_y : 6;
            uint32 reg_v_fix_coef_sel_y : 1;
            uint32 reg_v_fix_coef_mod_y : 3;
            uint32 reg_v_bilinear_en_y : 1;
            uint32 reg_v_bicubic_en_y : 1;
            uint32 udma_1a_rsvd_13 : 6;
        };
        uint32 reg_1a;
    };
    uint32 reg_1a_addr;
    uint32 reg_1b;
    uint32 reg_1b_addr;
    uint32 reg_1c;
    uint32 reg_1c_addr;
    uint32 reg_1d;
    uint32 reg_1d_addr;
    union
    {
        struct
        {
            uint32 reg_hvsd_out_height : 14;
            uint32 udma_1e_rsvd_2 : 2;
            uint32 reg_hvsd_out_width : 14;
            uint32 udma_1e_rsvd_4 : 2;
        };
        uint32 reg_1e;
    };
    uint32 reg_1e_addr;
    union
    {
        struct
        {
            uint32 reg_scdn_c_stride : 14;
            uint32 udma_1f_rsvd_2 : 2;
            uint32 reg_scdn_y_stride : 14;
            uint32 udma_1f_rsvd_4 : 2;
        };
        uint32 reg_1f;
    };
    uint32 reg_1f_addr;
    union
    {
        struct
        {
            uint32 reg_scdn_y_base : 32;
        };
        uint32 reg_20;
    };
    uint32 reg_20_addr;
    union
    {
        struct
        {
            uint32 reg_scdn_c_base : 32;
        };
        uint32 reg_21;
    };
    uint32 reg_21_addr;
    union
    {
        struct
        {
            uint32 reg_scdn_wreq_en : 1;
            uint32 reg_scdn_wbound_en : 2;
            uint32 udma_22_rsvd_3 : 29;
        };
        uint32 reg_22;
    };
    uint32 reg_22_addr;
    union
    {
        struct
        {
            uint32 reg_scdn_lbound_yadr : 32;
        };
        uint32 reg_23;
    };
    uint32 reg_23_addr;
    union
    {
        struct
        {
            uint32 reg_scdn_ubound_yadr : 32;
        };
        uint32 reg_24;
    };
    uint32 reg_24_addr;
    union
    {
        struct
        {
            uint32 reg_scdn_lbound_cadr : 32;
        };
        uint32 reg_25;
    };
    uint32 reg_25_addr;
    union
    {
        struct
        {
            uint32 reg_scdn_ubound_cadr : 32;
        };
        uint32 reg_26;
    };
    uint32 reg_26_addr;
    uint32 reg_27;
    uint32 reg_27_addr;
    uint32 reg_28;
    uint32 reg_28_addr;
    uint32 reg_29;
    uint32 reg_29_addr;
    uint32 reg_2a;
    uint32 reg_2a_addr;
    uint32 reg_2b;
    uint32 reg_2b_addr;
    uint32 reg_2c;
    uint32 reg_2c_addr;
    uint32 reg_2d;
    uint32 reg_2d_addr;
    uint32 reg_2e;
    uint32 reg_2e_addr;
    uint32 reg_2f;
    uint32 reg_2f_addr;
    uint32 reg_30;
    uint32 reg_30_addr;
    uint32 reg_31;
    uint32 reg_31_addr;
    uint32 reg_32;
    uint32 reg_32_addr;
    uint32 reg_33;
    uint32 reg_33_addr;
    uint32 reg_34;
    uint32 reg_34_addr;
    uint32 reg_35;
    uint32 reg_35_addr;
    uint32 reg_36;
    uint32 reg_36_addr;
    uint32 reg_37;
    uint32 reg_37_addr;
};

typedef struct _reg_reg_ven_udma_ reg_reg_ven_udma;

struct _reg_reg_ven_udma_ctrl_
{
    uint32 reg_00;
    uint32 reg_00_addr;
    uint32 reg_01;
    uint32 reg_01_addr;
    uint32 reg_02;
    uint32 reg_02_addr;
    uint32 reg_03;
    uint32 reg_03_addr;
    uint32 reg_04;
    uint32 reg_04_addr;
    uint32 reg_05;
    uint32 reg_05_addr;
    uint32 reg_06;
    uint32 reg_06_addr;
    uint32 reg_07;
    uint32 reg_07_addr;
    uint32 reg_08;
    uint32 reg_08_addr;
    uint32 reg_09;
    uint32 reg_09_addr;
    uint32 reg_0a;
    uint32 reg_0a_addr;
    uint32 reg_0b;
    uint32 reg_0b_addr;
    uint32 reg_0c;
    uint32 reg_0c_addr;
    uint32 reg_0d;
    uint32 reg_0d_addr;
    uint32 reg_0e;
    uint32 reg_0e_addr;
    uint32 reg_0f;
    uint32 reg_0f_addr;
    uint32 reg_10;
    uint32 reg_10_addr;
    uint32 reg_11;
    uint32 reg_11_addr;
    uint32 reg_12;
    uint32 reg_12_addr;
    uint32 reg_13;
    uint32 reg_13_addr;
    uint32 reg_14;
    uint32 reg_14_addr;
    uint32 reg_15;
    uint32 reg_15_addr;
    uint32 reg_16;
    uint32 reg_16_addr;
    uint32 reg_17;
    uint32 reg_17_addr;
    uint32 reg_18;
    uint32 reg_18_addr;
};

typedef struct _reg_reg_ven_udma_ctrl_ reg_reg_ven_udma_ctrl;

#endif
