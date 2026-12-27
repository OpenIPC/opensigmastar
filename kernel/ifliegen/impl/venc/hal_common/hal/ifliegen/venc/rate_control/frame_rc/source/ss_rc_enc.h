#ifndef _SS_RC_ENC_H_
#define _SS_RC_ENC_H_


#include "ms_platform.h"
#include "ss_rc_fw_util.h"

enum host_codec_type
{
    HOST_CODEC_AV1 = 0,
    HOST_CODEC_HEVC = 1,
    HOST_CODEC_AVC = 2,
    HOST_CODEC_MAX = 3,
};

typedef struct
{
    s32 pic_type;
    s32 curr_poc;
    s32 qp;
    s32 temporal_id;
    s32 ref_poc[2];
} fw_gop_entry_t;

typedef struct
{
    FLOAT_T a;
    FLOAT_T b;
} rc_grad_iqp_const_param_t;

typedef struct
{
    rc_grad_iqp_const_param_t *const_param;
    FLOAT_T prevI_gradient;
    FLOAT_T prev_gradient;
    FLOAT_T pic_gradient;
    int currI_gradient_cond;
    int currP_gradient_cond;
    int curr_gradient_cond;
    void *seq_param;
} rc_grad_iqp_model_t;

#endif
