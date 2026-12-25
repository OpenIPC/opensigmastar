#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_RATE_CONTROL_SOURCE_FRAME_RC_SS_RC_PRIV_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_RATE_CONTROL_SOURCE_FRAME_RC_SS_RC_PRIV_H_

#include "ms_platform.h"
#include "ss_rc_fw_util.h"
#include "ss_rc_rmodel_stru.h"

void rc_init_rdq_model(rdq_model_group_t *rdq_model_group, int codec_type, int lambda_cal_alg);

void rc_change_rdq_model_status(rdq_model_group_t *rdq_model_group, int lambda_cal_alg);

void rc_update_rdq_model(rdq_model_group_t *rdq_model_group, FLOAT_T dpp, FLOAT_T bpp, FLOAT_T qstep, int codec_type, int qp);

int rc_calc_lambda_from_rdq_model(rdq_model_group_t *rdq_model_group, int codec_type, int qp, int low_precision);

static const int quantizer_to_qindex[52];

static const s16 QP_to_QStep_AV1_Tbl[52];

#endif
