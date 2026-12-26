#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_INC_REG_REG_AVC_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_INC_REG_REG_AVC_H_

#include "../../../../common/inc/mhve_def.h"

struct _reg_reg_avc_
{
    union
    {
        struct
        {
            uint32 avc_0_rsvd_1 : 4;
            uint32 reg_avc_transform_8x8_mode_flag : 1;
            uint32 avc_0_rsvd_3 : 7;
            uint32 reg_avc_entropy_coding_mode_flag : 1;
            uint32 avc_0_rsvd_5 : 3;
            uint32 reg_avc_chroma_lambda_shift : 8;
            uint32 reg_avc_odd_1st_mb_force_nonskip : 1;
            uint32 avc_0_rsvd_8 : 3;
            uint32 reg_avc_odd_1st_mb_force_skip_win : 1;
            uint32 avc_0_rsvd_10 : 3;
        };
        uint32 avc_0;
    };
    uint32 avc_0_addr;
    union
    {
        struct
        {
            uint32 reg_avc_q_offsetlist_inter : 10;
            uint32 avc_1_rsvd_2 : 6;
            uint32 reg_avc_q_offsetlist_intra : 10;
            uint32 avc_1_rsvd_4 : 6;
        };
        uint32 avc_1;
    };
    uint32 avc_1_addr;
    union
    {
        struct
        {
            uint32 reg_avc_dbf_idc : 2;
            uint32 avc_2_rsvd_2 : 2;
            uint32 reg_avc_dbf_alpha_div2 : 4;
            uint32 reg_avc_dbf_beta_div2 : 4;
            uint32 reg_avc_intra16_dc_fast_penalty : 5;
            uint32 avc_2_rsvd_6 : 3;
            uint32 reg_avc_intra16_dc_full_penalty : 5;
            uint32 avc_2_rsvd_8 : 7;
        };
        uint32 avc_2;
    };
    uint32 avc_2_addr;
};

typedef struct _reg_reg_avc_ reg_reg_avc;

#endif
