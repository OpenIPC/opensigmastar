#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_INC_REG_REG_HEVC_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_INC_REG_REG_HEVC_H_

#include "../../../../common/inc/mhve_def.h"

struct _reg_reg_hevc_
{
    union
    {
        struct
        {
            uint32 reg_hevc_reserved_0 : 32;
        };
        uint32 hevc_0;
    };
    uint32 hevc_0_addr;
    union
    {
        struct
        {
            uint32 reg_hevc_sao_en : 1;
            uint32 hevc_1_rsvd_2 : 3;
            uint32 reg_hevc_tmv_scale_factor : 16;
            uint32 reg_hevc_strong_filter_en : 2;
            uint32 hevc_1_rsvd_5 : 2;
            uint32 reg_hevc_intra_dm_en : 1;
            uint32 hevc_1_rsvd_7 : 3;
            uint32 reg_hevc_transform_skip_en : 1;
            uint32 hevc_1_rsvd_9 : 3;
        };
        uint32 hevc_1;
    };
    uint32 hevc_1_addr;
    union
    {
        struct
        {
            uint32 reg_hevc_lf_across_slice_en : 1;
            uint32 hevc_2_rsvd_2 : 3;
            uint32 reg_hevc_lf_across_tile_en : 1;
            uint32 hevc_2_rsvd_4 : 3;
            uint32 reg_hevc_dbf_en : 1;
            uint32 hevc_2_rsvd_6 : 3;
            uint32 reg_hevc_dbf_tc_div2 : 4;
            uint32 reg_hevc_dbf_beta_div2 : 4;
            uint32 reg_hevc_force_sao_skip_en : 1;
            uint32 hevc_2_rsvd_10 : 3;
            uint32 reg_hevc_bs2rate_et_en : 1;
            uint32 hevc_2_rsvd_12 : 3;
            uint32 reg_hevc_sao_offset_max : 3;
            uint32 hevc_2_rsvd_14 : 1;
        };
        uint32 hevc_2;
    };
    uint32 hevc_2_addr;
    union
    {
        struct
        {
            uint32 reg_hevc_bs2rate_et_max_num : 16;
            uint32 hevc_3_rsvd_2 : 16;
        };
        uint32 hevc_3;
    };
    uint32 hevc_3_addr;
    union
    {
        struct
        {
            uint32 reg_hevc_skip_sao_grad_thr : 12;
            uint32 reg_hevc_skip_blk_sao_en : 1;
            uint32 hevc_4_rsvd_3 : 19;
        };
        uint32 hevc_4;
    };
    uint32 hevc_4_addr;
    union
    {
        struct
        {
            uint32 reg_hevc_dc_planar_grad_thr_max : 10;
            uint32 hevc_5_rsvd_2 : 2;
            uint32 reg_hevc_dc_planar_grad_thr_min : 8;
            uint32 reg_hevc_prior_dc_planar_by_grad_en : 1;
            uint32 reg_hevc_zero_residual_candidate_en : 1;
            uint32 reg_hevc_split_use_around_info_en : 1;
            uint32 hevc_5_rsvd_7 : 9;
        };
        uint32 hevc_5;
    };
    uint32 hevc_5_addr;
};

typedef struct _reg_reg_hevc_ reg_reg_hevc;

#endif
