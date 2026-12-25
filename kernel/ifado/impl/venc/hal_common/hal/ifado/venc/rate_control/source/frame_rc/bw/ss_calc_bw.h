#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_RATE_CONTROL_SOURCE_FRAME_RC_BW_SS_CALC_BW_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_RATE_CONTROL_SOURCE_FRAME_RC_BW_SS_CALC_BW_H_


typedef struct
{
    unsigned int lastSrRange;
} bw_params_t;

unsigned int ss_bw_calc_frame_lvl_dsr(bw_params_t *params, int bw, int bw_level);

#endif
