#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFORD_VENC_RATE_CONTROL_SOURCE_FRAME_RC_DEFLOAT_SS_DEFLOAT_PARAM_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFORD_VENC_RATE_CONTROL_SOURCE_FRAME_RC_DEFLOAT_SS_DEFLOAT_PARAM_H_

#include "ms_platform.h"

typedef struct
{
    int defloat_grad_thr;
    int defloat_mvd_thr;
    int defloat_intra32_penalty;
    int defloat_intra16_penalty;
    int defloat_intra8_penalty;
} defloat_params_t;

void ss_set_defloat_param(int strength, defloat_params_t *param);

void ss_set_rc_defloat_sensitivity(int large_mv_percent_ex, int rc_unstable_flag, int *p_rc_defloat_sensitivity);

#endif
