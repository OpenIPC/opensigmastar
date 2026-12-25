#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_RATE_CONTROL_SOURCE_FRAME_RC_DEFLOAT_SS_DEFLOAT_PARAM_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_RATE_CONTROL_SOURCE_FRAME_RC_DEFLOAT_SS_DEFLOAT_PARAM_H_

#include "ms_platform.h"

typedef struct
{
    u16 reg_ven_defloat_grad_thr;
    u8 reg_ven_defloat_mvd_thr;
    s16 reg_ven_defloat_intra8_penalty;
    s16 reg_ven_defloat_intra16_penalty;
    s16 reg_ven_defloat_intra32_penalty;
} defloat_params_t;

void ss_set_defloat_param(int strength, defloat_params_t *param);

void ss_set_rc_defloat_sensitivity(int rc_defloat_ada_enable, u32 defloat_sensitivity, u32 large_mv_percent, int rc_unstable_flag, int *p_rc_defloat_sensitivity);

#endif
