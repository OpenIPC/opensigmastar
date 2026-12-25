#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_INC_REG_REG_AV1_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_INC_REG_REG_AV1_H_

#include "../../../../common/inc/mhve_def.h"

struct _reg_reg_av1_
{
    union
    {
        struct
        {
            uint32 reg_av1_single_ref_type : 4;
            uint32 reg_av1_cdf_dump_tile_id : 8;
            uint32 reg_av1_cdf_coeff_q_ctx : 2;
            uint32 reg_av1_rate_primary_buf_nul : 1;
            uint32 reg_av1_ec_primary_buf_nul : 1;
            uint32 av1_0_rsvd_6 : 16;
        };
        uint32 av1_0;
    };
    uint32 av1_0_addr;
    union
    {
        struct
        {
            uint32 reg_av1_reserved_0 : 32;
        };
        uint32 av1_1;
    };
    uint32 av1_1_addr;
    union
    {
        struct
        {
            uint32 reg_av1_transform_skip_en : 1;
            uint32 av1_2_rsvd_2 : 3;
            uint32 reg_av1_rate_for_rc_factor : 7;
            uint32 av1_2_rsvd_4 : 1;
            uint32 reg_av1_rate_for_rc_offset : 14;
            uint32 av1_2_rsvd_6 : 6;
        };
        uint32 av1_2;
    };
    uint32 av1_2_addr;
    union
    {
        struct
        {
            uint32 reg_av1_dbf_level_v : 6;
            uint32 dbf_level_rsvd_2 : 2;
            uint32 reg_av1_dbf_level_u : 6;
            uint32 dbf_level_rsvd_4 : 2;
            uint32 reg_av1_dbf_level_y_h : 6;
            uint32 dbf_level_rsvd_6 : 2;
            uint32 reg_av1_dbf_level_y_v : 6;
            uint32 dbf_level_rsvd_8 : 2;
        };
        uint32 dbf_level;
    };
    uint32 dbf_level_addr;
    union
    {
        struct
        {
            uint32 reg_av1_cdef_y_sec_str_3 : 2;
            uint32 reg_av1_cdef_y_sec_str_2 : 2;
            uint32 reg_av1_cdef_y_sec_str_1 : 2;
            uint32 reg_av1_cdef_y_sec_str_0 : 2;
            uint32 reg_av1_cdef_y_pri_str_3 : 4;
            uint32 reg_av1_cdef_y_pri_str_2 : 4;
            uint32 reg_av1_cdef_y_pri_str_1 : 4;
            uint32 reg_av1_cdef_y_pri_str_0 : 4;
            uint32 reg_av1_dbf_sharpness : 3;
            uint32 cdef_y_rsvd_10 : 5;
        };
        uint32 cdef_y;
    };
    uint32 cdef_y_addr;
    union
    {
        struct
        {
            uint32 reg_av1_cdef_uv_sec_str_3 : 2;
            uint32 reg_av1_cdef_uv_sec_str_2 : 2;
            uint32 reg_av1_cdef_uv_sec_str_1 : 2;
            uint32 reg_av1_cdef_uv_sec_str_0 : 2;
            uint32 reg_av1_cdef_uv_pri_str_3 : 4;
            uint32 reg_av1_cdef_uv_pri_str_2 : 4;
            uint32 reg_av1_cdef_uv_pri_str_1 : 4;
            uint32 reg_av1_cdef_uv_pri_str_0 : 4;
            uint32 cdef_uv_rsvd_9 : 8;
        };
        uint32 cdef_uv;
    };
    uint32 cdef_uv_addr;
    union
    {
        struct
        {
            uint32 reg_av1_cdef_en : 1;
            uint32 cdef_ctrl_rsvd_2 : 3;
            uint32 reg_av1_cdef_bits : 2;
            uint32 cdef_ctrl_rsvd_4 : 2;
            uint32 reg_av1_cdef_damping : 3;
            uint32 cdef_ctrl_rsvd_6 : 21;
        };
        uint32 cdef_ctrl;
    };
    uint32 cdef_ctrl_addr;
    union
    {
        struct
        {
            uint32 reg_av1_cdef_uv_str_idx7 : 2;
            uint32 reg_av1_cdef_uv_str_idx6 : 2;
            uint32 reg_av1_cdef_uv_str_idx5 : 2;
            uint32 reg_av1_cdef_uv_str_idx4 : 2;
            uint32 reg_av1_cdef_uv_str_idx3 : 2;
            uint32 reg_av1_cdef_uv_str_idx2 : 2;
            uint32 reg_av1_cdef_uv_str_idx1 : 2;
            uint32 reg_av1_cdef_uv_str_idx0 : 2;
            uint32 reg_av1_cdef_y_str_idx7 : 2;
            uint32 reg_av1_cdef_y_str_idx6 : 2;
            uint32 reg_av1_cdef_y_str_idx5 : 2;
            uint32 reg_av1_cdef_y_str_idx4 : 2;
            uint32 reg_av1_cdef_y_str_idx3 : 2;
            uint32 reg_av1_cdef_y_str_idx2 : 2;
            uint32 reg_av1_cdef_y_str_idx1 : 2;
            uint32 reg_av1_cdef_y_str_idx0 : 2;
        };
        uint32 cdef_strn_0;
    };
    uint32 cdef_strn_0_addr;
    union
    {
        struct
        {
            uint32 reg_av1_tmv_cur_offset : 16;
            uint32 reg_av1_tmv_ref_offset : 16;
        };
        uint32 tmv_scale;
    };
    uint32 tmv_scale_addr;
    union
    {
        struct
        {
            uint32 reg_av1_frame_scale_en : 1;
            uint32 s_frame_0_rsvd_2 : 3;
            uint32 reg_av1_frame_scale_use_tmv : 1;
            uint32 s_frame_0_rsvd_4 : 27;
        };
        uint32 s_frame_0;
    };
    uint32 s_frame_0_addr;
    union
    {
        struct
        {
            uint32 reg_av1_frame_scale_factor_h : 16;
            uint32 reg_av1_frame_scale_factor_v : 16;
        };
        uint32 s_frame_1;
    };
    uint32 s_frame_1_addr;
    union
    {
        struct
        {
            uint32 reg_av1_frame_scale_factor_h_recip : 16;
            uint32 reg_av1_frame_scale_factor_v_recip : 16;
        };
        uint32 s_frame_2;
    };
    uint32 s_frame_2_addr;
    union
    {
        struct
        {
            uint32 reg_av1_frame_scale_ref_enc_height : 16;
            uint32 reg_av1_frame_scale_ref_enc_width : 16;
        };
        uint32 s_frame_3;
    };
    uint32 s_frame_3_addr;
    union
    {
        struct
        {
            uint32 reg_av1_tmv_scale_factor : 16;
            uint32 s_frame_4_rsvd_2 : 16;
        };
        uint32 s_frame_4;
    };
    uint32 s_frame_4_addr;
    union
    {
        struct
        {
            uint32 reg_av1_ro_cdef_sum_dist_y_str0 : 32;
        };
        uint32 cdef_sum_0;
    };
    uint32 cdef_sum_0_addr;
    union
    {
        struct
        {
            uint32 reg_av1_ro_cdef_sum_dist_y_str1 : 32;
        };
        uint32 cdef_sum_1;
    };
    uint32 cdef_sum_1_addr;
    union
    {
        struct
        {
            uint32 reg_av1_ro_cdef_sum_dist_y_str2 : 32;
        };
        uint32 cdef_sum_2;
    };
    uint32 cdef_sum_2_addr;
    union
    {
        struct
        {
            uint32 reg_av1_ro_cdef_sum_dist_y_str3 : 32;
        };
        uint32 cdef_sum_3;
    };
    uint32 cdef_sum_3_addr;
    union
    {
        struct
        {
            uint32 reg_av1_ro_cdef_sum_dist_uv_str0 : 32;
        };
        uint32 cdef_sum_4;
    };
    uint32 cdef_sum_4_addr;
    union
    {
        struct
        {
            uint32 reg_av1_ro_cdef_sum_dist_uv_str1 : 32;
        };
        uint32 cdef_sum_5;
    };
    uint32 cdef_sum_5_addr;
    union
    {
        struct
        {
            uint32 reg_av1_ro_cdef_sum_dist_uv_str2 : 32;
        };
        uint32 cdef_sum_6;
    };
    uint32 cdef_sum_6_addr;
    union
    {
        struct
        {
            uint32 reg_av1_ro_cdef_sum_dist_uv_str3 : 32;
        };
        uint32 cdef_sum_7;
    };
    uint32 cdef_sum_7_addr;
    union
    {
        struct
        {
            uint32 reg_av1_ro_cdef_sb_count : 14;
            uint32 cdef_sum_8_rsvd_2 : 18;
        };
        uint32 cdef_sum_8;
    };
    uint32 cdef_sum_8_addr;
};

typedef struct _reg_reg_av1_ reg_reg_av1;

#endif
