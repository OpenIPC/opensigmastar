#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_RATE_CONTROL_SOURCE_FRAME_RC_DEFLICKER_SS_DEFLICKER_CALC_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_RATE_CONTROL_SOURCE_FRAME_RC_DEFLICKER_SS_DEFLICKER_CALC_H_

#include "../ss_rc.h"

typedef struct
{
    int rec_blend_alpha;
    int deflicker_msse_max_thr;
    int deflicker_msse_min_thr;
    int deflicker_grad_thr;
    int deflicker_uv_delta_thr;
} deflicker_params_t;

void ss_deflicker_calc_hevc_sao_offset_max(int enable_in_gop, int deflicker_sao_offset_max_init_value, int step, int frame_idx_in_intra_period, int *sao_offset_max);

void ss_get_deflicker_param(seq_param_t *seq_param, unsigned int strength, deflicker_params_t *param);

void ss_get_deflicker_rc_param(deflicker_rc_param_t *param);

unsigned int ss_deflicker_motion_sad_calcFactor(unsigned int h_scale_mode, unsigned int v_scale_mode, unsigned int dividend, unsigned int divisor);

unsigned int ss_deflicker_motion_sad_calcSADFactor(unsigned int h_scale_mode, unsigned int v_scale_mode, int scale_w, int scale_h, unsigned int *prightfactor, unsigned int *pbottomfactor, unsigned int *plastfactor);

#endif
