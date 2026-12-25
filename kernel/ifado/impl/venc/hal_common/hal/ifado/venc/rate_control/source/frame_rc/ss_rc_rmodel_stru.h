#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_RATE_CONTROL_SOURCE_FRAME_RC_SS_RC_RMODEL_STRU_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_RATE_CONTROL_SOURCE_FRAME_RC_SS_RC_RMODEL_STRU_H_

#include "ms_platform.h"
#include "ss_rc_fw_util.h"

typedef struct
{
    FLOAT_T QPAVGlast;
    FLOAT_T qp_filt;
    FLOAT_T calcqp_filt;
    FLOAT_T avg_qplast;
    u8 pframe_num;
} QP_filt_t;

typedef struct
{
    u32 rc_lambda_dq_step;
    u32 rc_lambda_rq_step;
    u32 rc_lambda_clip_min_I;
    u32 rc_lambda_clip_max_I;
    u32 rc_lambda_clip_min_P;
    u32 rc_lambda_clip_max_P;
    u32 rc_lambda_iir_step;
    u32 rc_lambda_dq_qplimit;
    u32 rc_lambda_rq_qplimit;
    FLOAT_T rc_lambda_dq_qplimit2FLOAT;
    FLOAT_T rc_lambda_rq_qplimit2FLOAT;
    FLOAT_T rc_lambda_dq_step2FLOAT;
    FLOAT_T rc_lambda_rq_step2FLOAT;
    u32 rc_lambda_min_I[52];
    u32 rc_lambda_max_I[52];
    u32 rc_lambda_min_P[52];
    u32 rc_lambda_max_P[52];
} rdq_model_const_param_t;

typedef struct
{
    FLOAT_T qstep;
    FLOAT_T adq;
    FLOAT_T bdq;
    FLOAT_T mud;
    FLOAT_T arq;
    FLOAT_T brq;
    FLOAT_T mur;
    FLOAT_T LambdaP1;
    FLOAT_T LambdaP2;
    FLOAT_T LOGLambdaP1;
} rdq_model_t;

typedef struct
{
    FLOAT_T last_qp;
    FLOAT_T last_bpp;
    int intra_init_idx;
} intra_rq_init_update_t;

typedef struct
{
    rdq_model_t intra_model;
    rdq_model_t inter_model;
    rdq_model_t *curr_model;
    rdq_model_const_param_t rdq_lambda;
    int cur_lambda_cal_alg;
} rdq_model_group_t;

typedef struct
{
    union
    {
        FLOAT_T a;
        FLOAT_T alpha;
    };
    union
    {
        FLOAT_T b;
        FLOAT_T beta;
    };
    FLOAT_T bpp;
    int dqp;
    union
    {
        FLOAT_T avg_skip_rate;
        FLOAT_T long_avg_skip_rate;
    };
    FLOAT_T short_avg_skip_rate;
    FLOAT_T min_short_skip_rate;
    FLOAT_T pre_skip_rate;
    FLOAT_T prev_dpp;
    int model_stable;
} r_model_t;

typedef struct
{
    r_model_t intra_model;
    r_model_t inter_model[8];
    r_model_t *curr_model;
    r_model_t *prev_model;
    r_model_t *anchor_model;
    intra_rq_init_update_t intra_rq_init;
    QP_filt_t QPfilt;
    int model_qp_offset;
    FLOAT_T curr_qp;
    int qp_lambda_offset;
} r_model_group_t;

#endif
