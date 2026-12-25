#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_INC_REG_REG_VEN_SCDN_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_INC_REG_REG_VEN_SCDN_H_

#include "../../../../common/inc/mhve_def.h"

typedef struct
{
    union
    {
        struct
        {
            uint16 reg_dda_h_enable : 1;
            uint16 reg_dda_v_enable : 1;
            uint16 reg_scdn_00_reserved : 2;
            uint16 reg_avg_444to420 : 1;
            uint16 reg_scdn_bypass : 1;
            uint16 reg_scdn_src_size_select : 1;
            uint16 reg_scdn_00_reserved_2 : 9;
        };
        uint16 reg00;
    };
    union
    {
        struct
        {
            uint16 reg_dda_h_ratio : 16;
        };
        uint16 reg01;
    };
    union
    {
        struct
        {
            uint16 reg_dda_v_ratio : 16;
        };
        uint16 reg02;
    };
    union
    {
        struct
        {
            uint16 reg_dda_out_width : 14;
            uint16 reg_scdn_03_reserved : 2;
        };
        uint16 reg03;
    };
    union
    {
        struct
        {
            uint16 reg_dda_out_height : 14;
            uint16 reg_scdn_04_reserved : 2;
        };
        uint16 reg04;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_src_width : 14;
            uint16 reg_scdn_08_reserved : 2;
        };
        uint16 reg08;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_src_height : 14;
            uint16 reg_scdn_09_reserved : 2;
        };
        uint16 reg09;
    };
    union
    {
        struct
        {
            uint16 reg_hsd_enable : 1;
            uint16 reg_h_dith_en : 1;
            uint16 reg_scdn_10_reserved : 14;
        };
        uint16 reg10;
    };
    union
    {
        struct
        {
            uint16 reg_h_factor_ini_low : 16;
        };
        uint16 reg11;
    };
    union
    {
        struct
        {
            uint16 reg_h_factor_ini_high : 7;
            uint16 reg_scdn_11_reserved : 9;
        };
        uint16 reg12;
    };
    union
    {
        struct
        {
            uint16 reg_h_factor_low : 16;
        };
        uint16 reg13;
    };
    union
    {
        struct
        {
            uint16 reg_h_factor_high : 7;
            uint16 reg_scdn_14_reserved : 9;
        };
        uint16 reg14;
    };
    union
    {
        struct
        {
            uint16 reg_h_ram_coef_en_y : 1;
            uint16 reg_h_ram_off_mode_y : 1;
            uint16 reg_scdn_15_reserved : 2;
            uint16 reg_h_fix_coef_mod_y : 3;
            uint16 reg_h_fix_coef_en_y : 1;
            uint16 reg_h_coring_th_y : 6;
            uint16 reg_scdn_15_reserved_2 : 1;
            uint16 reg_h_coring_en_y : 1;
        };
        uint16 reg15;
    };
    union
    {
        struct
        {
            uint16 reg_h_ram_coef_en_c : 1;
            uint16 reg_h_ram_off_mode_c : 1;
            uint16 reg_scdn_16_reserved : 2;
            uint16 reg_h_fix_coef_mod_c : 3;
            uint16 reg_h_fix_coef_en_c : 1;
            uint16 reg_h_coring_th_c : 6;
            uint16 reg_scdn_16_reserved_2 : 1;
            uint16 reg_h_coring_en_c : 1;
        };
        uint16 reg16;
    };
    union
    {
        struct
        {
            uint16 reg_vsd_enable : 1;
            uint16 reg_v_dith_en : 1;
            uint16 reg_scdn_18_reserved : 14;
        };
        uint16 reg18;
    };
    union
    {
        struct
        {
            uint16 reg_v_factor_ini_low : 16;
        };
        uint16 reg19;
    };
    union
    {
        struct
        {
            uint16 reg_v_factor_ini_high : 7;
            uint16 reg_scdn_1a_reserved : 9;
        };
        uint16 reg1a;
    };
    union
    {
        struct
        {
            uint16 reg_v_factor_low : 16;
        };
        uint16 reg1b;
    };
    union
    {
        struct
        {
            uint16 reg_v_factor_high : 7;
            uint16 reg_scdn_1c_reserved : 9;
        };
        uint16 reg1c;
    };
    union
    {
        struct
        {
            uint16 reg_v_ram_coef_en_y : 1;
            uint16 reg_v_ram_off_mode_y : 1;
            uint16 reg_scdn_1d_reserved : 2;
            uint16 reg_v_fix_coef_mod_y : 3;
            uint16 reg_v_fix_coef_en_y : 1;
            uint16 reg_v_coring_th_y : 6;
            uint16 reg_scdn_1d_reserved_2 : 1;
            uint16 reg_v_coring_en_y : 1;
        };
        uint16 reg1d;
    };
    union
    {
        struct
        {
            uint16 reg_v_ram_coef_en_c : 1;
            uint16 reg_v_ram_off_mode_c : 1;
            uint16 reg_scdn_1e_reserved : 2;
            uint16 reg_v_fix_coef_mod_c : 3;
            uint16 reg_v_fix_coef_en_c : 1;
            uint16 reg_v_coring_th_c : 6;
            uint16 reg_scdn_1e_reserved_2 : 1;
            uint16 reg_v_coring_en_c : 1;
        };
        uint16 reg1e;
    };
    union
    {
        struct
        {
            uint16 reg_hvsd_coef_adr : 6;
            uint16 reg_scdn_20_reserved : 2;
            uint16 reg_hvsd_coef_table_sel : 2;
            uint16 reg_scdn_20_reserved_2 : 2;
            uint16 reg_hvsd_coef_rw_sel : 1;
            uint16 reg_scdn_20_reserved_3 : 2;
            uint16 reg_fix_coef_ro_en : 1;
        };
        uint16 reg20;
    };
    union
    {
        struct
        {
            uint16 reg_hvsd_coef_wd_low : 16;
        };
        uint16 reg21;
    };
    union
    {
        struct
        {
            uint16 reg_hvsd_coef_wd_mid : 16;
        };
        uint16 reg22;
    };
    union
    {
        struct
        {
            uint16 reg_hvsd_coef_wd_high : 8;
            uint16 reg_scdn_23_reserved : 8;
        };
        uint16 reg23;
    };
    union
    {
        struct
        {
            uint16 reg_hvsd_coef_rw_en : 1;
            uint16 reg_scdn_24_reserved : 15;
        };
        uint16 reg24;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_25_reserved : 16;
        };
        uint16 reg25;
    };
    union
    {
        struct
        {
            uint16 reg_hvsd_out_width : 14;
            uint16 reg_scdn_26_reserved : 2;
        };
        uint16 reg26;
    };
    union
    {
        struct
        {
            uint16 reg_hvsd_out_height : 14;
            uint16 reg_scdn_27_reserved : 2;
        };
        uint16 reg27;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_y_stride : 14;
            uint16 reg_scdn_28_reserved : 2;
        };
        uint16 reg28;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_c_stride : 14;
            uint16 reg_scdn_29_reserved : 2;
        };
        uint16 reg29;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_y_base_low : 16;
        };
        uint16 reg2a;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_y_base_high : 16;
        };
        uint16 reg2b;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_c_base_low : 16;
        };
        uint16 reg2c;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_c_base_high : 16;
        };
        uint16 reg2d;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_wbound_en : 1;
            uint16 reg_scdn_2f_reserved : 7;
            uint16 reg_scdn_wreq_thrd : 2;
            uint16 reg_scdn_2f_reserved_2 : 6;
        };
        uint16 reg2f;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_lbound_yadr_low : 16;
        };
        uint16 reg30;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_lbound_yadr_high : 16;
        };
        uint16 reg31;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_ubound_yadr_low : 16;
        };
        uint16 reg32;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_ubound_yadr_high : 16;
        };
        uint16 reg33;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_lbound_cadr_low : 16;
        };
        uint16 reg34;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_lbound_cadr_high : 16;
        };
        uint16 reg35;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_ubound_cadr_low : 16;
        };
        uint16 reg36;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_ubound_cadr_high : 16;
        };
        uint16 reg37;
    };
    union
    {
        struct
        {
            uint16 reg_ro_ram_coef_rd_low : 16;
        };
        uint16 reg40;
    };
    union
    {
        struct
        {
            uint16 reg_ro_ram_coef_rd_mid : 16;
        };
        uint16 reg41;
    };
    union
    {
        struct
        {
            uint16 reg_ro_ram_coef_rd_high : 8;
            uint16 reg_scdn_dbg_sel : 4;
            uint16 reg_scdn_42_reserved : 4;
        };
        uint16 reg42;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_debug0 : 16;
        };
        uint16 reg43;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_debug1 : 16;
        };
        uint16 reg44;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_debug2 : 16;
        };
        uint16 reg45;
    };
    union
    {
        struct
        {
            uint16 reg_scdn_debug3 : 16;
        };
        uint16 reg46;
    };
    union
    {
        struct
        {
            uint16 reg_bist_fail_scdn : 14;
            uint16 reg_scdn_47_reserved : 2;
        };
        uint16 reg47;
    };
} ST_RegVenScdn;

#endif
