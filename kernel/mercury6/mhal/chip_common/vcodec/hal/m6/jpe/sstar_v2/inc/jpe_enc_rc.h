#ifndef _CHIP_COMMON_VCODEC_HAL_M6_JPE_SSTAR_V2_INC_JPE_ENC_RC_H_
#define _CHIP_COMMON_VCODEC_HAL_M6_JPE_SSTAR_V2_INC_JPE_ENC_RC_H_

#include "../../../common/inc/mhve_def.h"
#include "jpe_rc_util.h"

extern int g_bit_offset;

typedef struct
{
    int dqp;
    FLOAT_T a;
    FLOAT_T b;
    FLOAT_T bpp;
} rq_model_t;

typedef struct
{
    int num_pixel_in_pic;
    int mode;
    int avg_pic_bit;
    int xmit_pic_bit;
    rq_model_t intra_model;
    rq_model_t *curr_model;
    FLOAT_T avg_bpp;
    int min_qp;
    int max_qp;
    int max_size_bit;
    int prevent_overflow_shift;
    int buf_level;
    int init_level;
    int buf_size;
    int frame_num;
    int initial_qp;
    int pre_qp;
    uint32 gradient_level_rc;
} rc_pic_t;

typedef struct
{
    uint32 pic_width;
    uint32 pic_height;
    union
    {
        struct
        {
            uint32 frame_rate_num : 16;
            uint32 frame_rate_den : 16;
        } frame_rate_v2;
        uint32 frame_rate_v1;
    };
    uint32 initial_delay;
    uint32 target_rate;
    uint8 rc_init_qp;
    uint8 min_qp;
    uint8 max_qp;
    uint32 max_size;
} seq_t;

void jpe_enc_rc_init(rc_pic_t *rc);

void jpe_enc_rc_seq_init(rc_pic_t *rc, seq_t *seq, int buf_lv, int change_rc_param);

void jpe_enc_rc_pic_init(rc_pic_t *rc, int *pic_qp, int *pic_target_bit);

void jpe_enc_rc_pic_end(rc_pic_t *rc, int avg_qp, int real_pic_bit, int *filler_bytes_size);

#endif
