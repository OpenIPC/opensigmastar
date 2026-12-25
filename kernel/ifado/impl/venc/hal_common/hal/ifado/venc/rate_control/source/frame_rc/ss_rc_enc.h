#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_RATE_CONTROL_SOURCE_FRAME_RC_SS_RC_ENC_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_RATE_CONTROL_SOURCE_FRAME_RC_SS_RC_ENC_H_

#include "ms_platform.h"
#include "ss_rc_fw_util.h"

enum host_codec_type
{
    HOST_CODEC_AV1 = 0,
    HOST_CODEC_HEVC = 1,
    HOST_CODEC_AVC = 2,
    HOST_CODEC_MAX = 3,
};

enum host_pic_type
{
    HOST_PIC_TYPE_I = 0,
    HOST_PIC_TYPE_P = 1,
    HOST_PIC_TYPE_B = 2,
    HOST_PIC_TYPE_MAX = 3,
};

enum ss_rc_state
{
    RC_STATE_NONE = 0,
    RC_STATE_RC_INITED = 1,
    RC_STATE_SEQ_INITED = 2,
    RC_STATE_PIC_INITED = 4,
};

enum ss_rc_status
{
    RC_STATUS_NONE = -1,
    RC_STATUS_INIT = 0,
    RC_STATUS_SCENE_CHANGE = 1,
    RC_STATUS_STABLE = 2,
    RC_STATUS_OTHER = 3,
};

enum ss_rc_intraperiod_pos
{
    RC_INTRAPERIOD_NONE = -1,
    RC_INTRAPERIOD_0 = 0,
    RC_INTRAPERIOD_1 = 1,
    RC_INTRAPERIOD_2 = 2,
    RC_INTRAPERIOD_OTHER = 3,
};

enum ss_cvbr_state
{
    CVBR_STATE_LOWER_THAN_MIN = 0,
    CVBR_STATE_NORMAL = 1,
    CVBR_STATE_HIGHER_THAN_USE_SHORT_MAX = 2,
    CVBR_STATE_HIGHER_THAN_MAX = 3,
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
    int warn_large_error;
} rc_grad_iqp_model_t;

#endif
