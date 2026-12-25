#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_RATE_CONTROL_SOURCE_FRAME_RC_SS_RC_RMODEL_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_RATE_CONTROL_SOURCE_FRAME_RC_SS_RC_RMODEL_H_

#include "ss_rc.h"
#include "ss_rc_fw_util.h"
#include "ss_rc_rmodel_stru.h"

void init_rc_models(seq_param_t *seq_param);

void reset_r_model_seq_param(seq_param_t *seq_param);

void update_rc_models(seq_param_t *seq_param, FLOAT_T bpp, FLOAT_T dpp, FLOAT_T avg_qp, int pic_grad_ex_curr, FLOAT_T skip_rate);

void init_qp_filter(seq_param_t *seq_param);

void update_qp_filter(seq_param_t *seq_param, FLOAT_T avg_qp);

void reset_r_model_bpp_dqp(seq_param_t *seq_param);

void alloc_gop_bit(seq_param_t *seq_param, pic_param_t *pic_param);

void GradIQP_update_cond(seq_param_t *seq_param, int is_intra);

FLOAT_T rc_calc_bpp_from_qp(seq_param_t *seq_param, r_model_t *m, int qp);

int calc_pic_qp(seq_param_t *seq_param, int *pic_bit, int *org_qp);

int use_lambda_from_model(seq_param_t *seq_param, int is_intra);

FLOAT_T rc_get_lambda(seq_param_t *seq_param, FLOAT_T qp, int lambda_precision, int low_precision);

#endif
