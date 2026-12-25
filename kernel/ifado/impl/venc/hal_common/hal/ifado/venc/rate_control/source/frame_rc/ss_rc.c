#include "ss_rc.h"
#include "ss_rc_priv.h"
#include "ss_rc_rmodel.h"
#include "deflicker/ss_deflicker_calc.h"
#include "../../../inc/ss_rc_internal.h"

#define SZ_FLOAT(x, i) FCONVERTtoS(x, seq_param->temp.sz_float[i])

#define RC_S32_MAX 0x7fffffff
#define RC_S32_MIN (-RC_S32_MAX - 1)

#define RC_CLIP3(min, max, x) ((x) > (max) ? (max) : ((x) <= (min) ? (min) : (x)))

#define RC_USE_VBR_BUF(mode) ((mode) == VBR || (mode) == AVBR || (mode) == CVBR)

#define CHECK_RANGE(x, min, max)                                                                          \
    if ((x) < (min) || (x) > (max))                                                                       \
    {                                                                                                     \
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", #x, x, min, max);               \
        ret = -1;                                                                                         \
    }

#define CHECK_EQUAL(x, y)                                                                                 \
    if ((x) != (y))                                                                                       \
    {                                                                                                     \
        CamOsPrintf("ERROR: %s(%d) shouold be == %s(%d)\n", #x, x, #y, y);                                \
        ret = -1;                                                                                         \
    }

#define CHECK_LESS(x, y)                                                                                  \
    if ((int)(x) > (int)(y))                                                                                        \
    {                                                                                                     \
        CamOsPrintf("ERROR: %s(%d) shouold be < %s(%d)\n", #x, x, #y, y);                                 \
        ret = -1;                                                                                         \
    }

#define CHECK_SEQ_PARAM_NULL()                                                                            \
    if (!seq_param)                                                                                       \
    {                                                                                                     \
        CamOsPrintf(">>>> seq_param cannot be NULL\n");                                                   \
        CamOsPrintf("     %s exit abnormally\n", __func__);                                               \
        return -1;                                                                                        \
    }

#define CHECK_RC_STATE(state)                                                                             \
    if ((seq_param->temp.rc_state & (state)) != (state))                                                  \
    {                                                                                                     \
        CamOsPrintf(">>>> some init funcs not successfully run yet!\n");                                  \
        CamOsPrintf("     %s exit abnormally\n", __func__);                                               \
        return -1;                                                                                        \
    }

#define CHECK_RET()                                                                                       \
    if (ret < 0)                                                                                          \
    {                                                                                                     \
        CamOsPrintf(">>>> %s exit abnormally\n", __func__);                                               \
        return -1;                                                                                        \
    }

unsigned int rc_log_ctrl;

static const u32 lambda_pow2_lut_10bit[52] = {
    64,     81,     102,    128,    161,    203,     256,     323,     406,     512,     645,     813,     1024,
    1290,   1625,   2048,   2580,   3251,   4096,    5160,    6501,    8192,    10320,   13003,   16384,   20639,
    26003,  32768,  41278,  52006,  65536,  82556,   104012,  131072,  165112,  208024,  262144,  330160,  416048,
    524288, 660320, 832096, 1048576, 1320640, 1664192, 2097152, 2641280, 3328384, 4194304, 5284492, 6656768, 8388608,
};

static const u8 g_aucChromaScale[58] = {
    0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28,
    29, 29, 30, 31, 32, 33, 33, 34, 34, 35, 35, 36, 36, 37, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51,
};

static int rc_check_seq_param(seq_param_t *seq_param)
{
    int i;
    int ret = 0;

    CHECK_RANGE(seq_param->seq.enc_advance_param.lambda_factor_i, 0, 100);
    CHECK_RANGE(seq_param->seq.enc_advance_param.lambda_factor_p, 0, 100);
    CHECK_RANGE(seq_param->seq.enc_advance_param.lambda_cal_alg, 0, 3);
    if (seq_param->seq.frame_lv_param.rc_mode != FIXQP)
    {
        CHECK_RANGE(seq_param->seq.gop_param.intra_period, 1, 65535);
    }
    CHECK_RANGE(seq_param->seq.gop_param.frame_rate.num, 1, 65535);
    CHECK_RANGE(seq_param->seq.gop_param.frame_rate.den, 1, 65535);
    CHECK_RANGE(seq_param->seq.gop_param.gop_size, 1, 8);
    for (i = 0; i < seq_param->seq.gop_param.gop_size; i++)
    {
        CHECK_EQUAL(seq_param->seq.gop_param.intra_qp, seq_param->seq.gop_param.gop_entry[i].qp);
        CHECK_EQUAL(seq_param->seq.gop_param.gop_entry[i].pic_type, HOST_PIC_TYPE_P);
        CHECK_RANGE(seq_param->seq.gop_param.gop_entry[i].curr_poc, 1, seq_param->seq.gop_param.gop_size);
    }
    CHECK_RANGE(seq_param->seq.frame_lv_param.rc_mode, -1, 4);
    if (seq_param->seq.frame_lv_param.rc_mode != FIXQP)
    {
        CHECK_RANGE(seq_param->seq.frame_lv_param.target_rate, 2000, 102400000);
    }
    CHECK_RANGE(seq_param->seq.frame_lv_param.bit_tolerance, 0, 120);
    CHECK_RANGE(seq_param->seq.frame_lv_param.initial_delay, 0, 25000);
    CHECK_RANGE(seq_param->seq.frame_lv_param.initial_buf_level, 1, 15);
    CHECK_RANGE(seq_param->seq.frame_lv_param.rc_init_qp, -1, 51);
    if (seq_param->seq.frame_lv_param.rc_mode != CBR)
    {
        CHECK_RANGE(seq_param->seq.frame_lv_param.avbr_param.change_pos, 5, 100);
    }
    if (seq_param->seq.frame_lv_param.rc_mode == AVBR)
    {
        CHECK_RANGE(seq_param->seq.frame_lv_param.avbr_param.min_still_percent, 5, 100);
        CHECK_RANGE(seq_param->seq.frame_lv_param.avbr_param.md_sensitivity, 0, 7);
        CHECK_RANGE(seq_param->seq.frame_lv_param.avbr_param.md_response_speed, 20, 100);
        CHECK_RANGE(seq_param->seq.frame_lv_param.avbr_param.md_down_speed_ratio, 0, 7);
        CHECK_RANGE(seq_param->seq.frame_lv_param.avbr_param.still_bitrate_compensate, 0, 4);
    }
    CHECK_RANGE(seq_param->seq.frame_lv_param.max_inc_qp, 1, 50);
    CHECK_RANGE(seq_param->seq.frame_lv_param.max_dec_qp, 1, 50);
    CHECK_RANGE(seq_param->seq.frame_lv_advance_param.min_qp, 1, 51);
    CHECK_RANGE(seq_param->seq.frame_lv_advance_param.max_qp, 1, 51);
    CHECK_LESS(seq_param->seq.frame_lv_advance_param.min_qp, seq_param->seq.frame_lv_advance_param.max_qp);
    CHECK_RANGE(seq_param->seq.frame_lv_advance_param.min_i_qp, 1, 51);
    CHECK_RANGE(seq_param->seq.frame_lv_advance_param.max_i_qp, 1, 51);
    CHECK_LESS(seq_param->seq.frame_lv_advance_param.min_i_qp, seq_param->seq.frame_lv_advance_param.max_i_qp);
    CHECK_RANGE(seq_param->seq.frame_lv_advance_param.ip_qp_delta, -12, 12);
    CHECK_RANGE(seq_param->seq.frame_lv_advance_param.max_ip_prop, 0, 200000);
    CHECK_RANGE(seq_param->seq.frame_lv_advance_param.i_bit_refer_pre_period, 0, 1);
    CHECK_RANGE(seq_param->seq.frame_lv_advance_param.min_ip_model_bpp_ratio, 0, 10);
    CHECK_RANGE(seq_param->seq.frame_lv_advance_param.deflicker_param.deflicker_min_intra_bit_ratio, 0, 14);
    CHECK_RANGE(seq_param->seq.frame_lv_advance_param.deflicker_param.deflicker_max_ip_dec_qp, 1, 50);
    CHECK_RANGE(seq_param->seq.frame_lv_advance_param.deflicker_param.deflicker_max_ip_inc_qp, 1, 50);
    CHECK_RANGE(seq_param->seq.frame_lv_advance_param.deflicker_param.deflicker_min_intra_bit_ratio_ex, 0, 8);
    CHECK_RANGE(seq_param->seq.frame_lv_advance_param.advance_options, 0, 31);
    CHECK_RANGE(seq_param->seq.frame_lv_advance_param.quality_style, 1, 3);

    return ret;
}

static int check_large_roi_area(seq_param_t *seq_param, pic_param_t *pic_param)
{
    int is_large_roi_area = 0;
    int map_side_log2[3]  = {6, 5, 5};
    int codec_type        = seq_param->temp.codec_type;
    int map_table_cols    = (seq_param->seq.enc_param.pic_width + (1 << map_side_log2[codec_type]) - 1) >> map_side_log2[codec_type];
    int map_table_rows    = (seq_param->seq.enc_param.pic_height + (1 << map_side_log2[codec_type]) - 1) >> map_side_log2[codec_type];
    int roi_map_entries_cnt      = map_table_cols * map_table_rows;
    int check_large_roi_area_cnt = roi_map_entries_cnt / 10;

    if (pic_param->init_in.roi_map_param.roi_qp_mode && pic_param->init_in.roi_map_param.roi_qp_map_en)
    {
        is_large_roi_area = pic_param->init_in.roi_map_param.roi_cnt > check_large_roi_area_cnt;
        RC_LOG_FUNC(seq_param, RC_LOG_PIC, "roi_cnt=%d, check_large_roi_area_cnt=%d, is_large=%d\n",
                    pic_param->init_in.roi_map_param.roi_cnt, check_large_roi_area_cnt, is_large_roi_area);
    }

    return is_large_roi_area;
}

static void update_deflicker_i_r_model_stable_flag(seq_param_t *seq_param, pic_param_t *pic_param)
{
    FLOAT_T          real_i_bits_ratio;
    FLOAT_T          max_i_bits;
    r_model_group_t *r_model_group = &seq_param->temp.r_model_group;
    rc_buf_model_t * rc_buf        = &seq_param->temp.rc_buf_model;

    max_i_bits = SWFINIT(rc_buf->intra_xmit_pic_bit ? rc_buf->intra_xmit_pic_bit : rc_buf->xmit_pic_bit, 0);
    if (seq_param->seq.frame_lv_param.rc_mode == AVBR || seq_param->seq.frame_lv_param.rc_mode == CVBR)
    {
        real_i_bits_ratio = SWFDIV(SWFMUL(SWFINIT(pic_param->end_in.real_pic_bit, 0), SWFINIT(100, 0)), rc_buf->still_percent);
    }
    else
    {
        real_i_bits_ratio = SWFINIT(pic_param->end_in.real_pic_bit, 0);
    }
    real_i_bits_ratio = SWFDIV(real_i_bits_ratio, max_i_bits);
    if (FGT(SWFINIT(1, -1), real_i_bits_ratio))
    {
        r_model_group->intra_model.model_stable = 0;
    }
    RC_LOG(seq_param, RC_LOG_RQ_MODEL, " i_r_model_stable:  THRED=%s real_i_bits_ratio=%s model_stable=%d \n",
           SZ_FLOAT(SWFINIT(1, -1), 0), SZ_FLOAT(real_i_bits_ratio, 1), r_model_group->intra_model.model_stable);
}

static int rc_get_allow_hw_deflicker_flag(seq_param_t *seq_param)
{
    int allow_hw_deflicker_flag = 0;

    if (seq_param->temp.seq_pos_param.curr_intraperiod_pos == 0)
    {
        RC_LOG_FUNC(seq_param, RC_LOG_PIC, "allow_hw_deflicker_flag=%d\n", allow_hw_deflicker_flag);
        return allow_hw_deflicker_flag;
    }

    if (seq_param->temp.seq_pos_param.alpha_blend_indicate_pos >= 2 * seq_param->seq.gop_param.intra_period)
    {
        if (seq_param->temp.frame_seq_param.pre_period_md_info < 0 || seq_param->temp.frame_seq_param.pre_period_md_info > 100)
        {
            if (seq_param->temp.r_model_group.intra_model.model_stable)
            {
                allow_hw_deflicker_flag = !seq_param->temp.rc_unstable_flag;
            }
        }
        else if (seq_param->temp.r_model_group.intra_model.model_stable || seq_param->temp.seq_pos_param.scene_frame_idx > 99)
        {
            if (seq_param->temp.frame_seq_param.pre_period_md_info <= 9)
            {
                allow_hw_deflicker_flag = !seq_param->temp.rc_unstable_flag;
            }
        }
        RC_LOG_FUNC(seq_param, RC_LOG_PIC, "allow_hw_deflicker_flag=%d (i_r_model_stable_flag=%d, md_info=%d) rc_unstable_flag=%d\n",
                    allow_hw_deflicker_flag, seq_param->temp.r_model_group.intra_model.model_stable,
                    seq_param->temp.frame_seq_param.pre_period_md_info, seq_param->temp.rc_unstable_flag);
    }
    RC_LOG_FUNC(seq_param, RC_LOG_PIC, "allow_hw_deflicker_flag=%d alpha_blend_indicate_pos=%d curr_intraperiod_pos=%d\n",
                allow_hw_deflicker_flag, seq_param->temp.seq_pos_param.alpha_blend_indicate_pos,
                seq_param->temp.seq_pos_param.curr_intraperiod_pos);

    return allow_hw_deflicker_flag;
}

static void init_rc_buf(seq_param_t *seq_param, int xmit_bps, int buf_size_ms)
{
    int               gop_idx;
    rc_buf_model_t *  rc_buf         = &seq_param->temp.rc_buf_model;
    frame_lv_param_t *frame_lv_param = &seq_param->seq.frame_lv_param;
    s64               init_level;

    if (frame_lv_param->rc_mode == AVBR)
    {
        if (frame_lv_param->avbr_param.avbr_bitrate_mode == AVBR_UNCONSTRAINED_BITRATE_MODE)
        {
            buf_size_ms *= 5;
        }
        else
        {
            buf_size_ms = buf_size_ms * 100 / frame_lv_param->avbr_param.min_still_percent;
        }
    }
    else if (frame_lv_param->rc_mode == CVBR)
    {
        buf_size_ms = buf_size_ms * 100 / frame_lv_param->avbr_param.min_still_percent;
    }

    rc_buf->buf_size               = fw_util_min_64b((s64)(xmit_bps / 1000) * buf_size_ms, RC_S32_MAX);
    rc_buf->prevent_overflow_shift = 1;
    if (frame_lv_param->initial_buf_level > 7)
    {
        init_level         = (s64)(frame_lv_param->initial_buf_level * 6 + 2) * rc_buf->buf_size / 100;
        rc_buf->init_level = fw_util_min_64b(init_level, RC_S32_MAX);
        if (frame_lv_param->initial_buf_level > 13)
        {
            rc_buf->prevent_overflow_shift = 3;
        }
        else if (frame_lv_param->initial_buf_level > 11)
        {
            rc_buf->prevent_overflow_shift = 2;
        }
    }
    else
    {
        init_level         = (s64)(frame_lv_param->initial_buf_level * 6 + 2) * rc_buf->buf_size / 100;
        rc_buf->init_level = fw_util_min_64b(init_level, RC_S32_MAX);
        if (frame_lv_param->initial_buf_level < 6)
        {
            rc_buf->prevent_overflow_shift = 0;
        }
    }

    if (frame_lv_param->rc_mode == AVBR && frame_lv_param->avbr_param.avbr_bitrate_mode == AVBR_UNCONSTRAINED_BITRATE_MODE)
    {
        rc_buf->init_level = 0;
    }
    rc_buf->underflow_num      = 0;
    rc_buf->buf_level          = rc_buf->init_level;
    rc_buf->real_buf_level     = rc_buf->init_level;
    rc_buf->intra_xmit_pic_bit = 0;
    for (gop_idx = 0; gop_idx < 8; gop_idx++)
    {
        rc_buf->inter_xmit_pic_bit[gop_idx] = 0;
    }
    RC_LOG_FUNC(seq_param, RC_LOG_BUF, "buf_size=%d, init_level=buf_level=%d\n", rc_buf->buf_size, rc_buf->init_level);
}

#define RC_XMIT_PIC_BIT()                                                                                 \
    (is_intra ? (rc_buf->intra_xmit_pic_bit ? rc_buf->intra_xmit_pic_bit : rc_buf->xmit_pic_bit)          \
              : (rc_buf->inter_xmit_pic_bit[curr_gop_idx] ? rc_buf->inter_xmit_pic_bit[curr_gop_idx] : rc_buf->xmit_pic_bit))

static void update_rc_buf(seq_param_t *seq_param, int pic_bit, int *filter_bytes_size)
{
    rc_buf_model_t *  rc_buf         = &seq_param->temp.rc_buf_model;
    frame_lv_param_t *frame_lv_param = &seq_param->seq.frame_lv_param;
    r_model_group_t * r_model_group  = &seq_param->temp.r_model_group;
    int               is_intra       = r_model_group->curr_model == &r_model_group->intra_model;
    int               curr_gop_idx   = seq_param->temp.seq_pos_param.curr_gop_idx;
    s64               buf_level      = rc_buf->real_buf_level;

    if ((frame_lv_param->rc_mode == AVBR && frame_lv_param->avbr_param.avbr_bitrate_mode == AVBR_DEFAULT_BITRATE_MODE)
        || frame_lv_param->rc_mode == CVBR)
    {
        buf_level += SWFINT(SWFDIV(SWFMUL(SWFINIT(pic_bit, 0), SWFINIT(100, 0)), rc_buf->still_percent));
    }
    else
    {
        buf_level += pic_bit;
    }

    rc_buf->buf_level      = fw_util_min_max_64b(RC_S32_MIN, RC_S32_MAX, buf_level - RC_XMIT_PIC_BIT());
    *filter_bytes_size     = fw_util_max(0, -rc_buf->buf_level) >> 3;
    rc_buf->real_buf_level = rc_buf->buf_level;
    rc_buf->buf_level      = fw_util_min_max(0, rc_buf->buf_size, rc_buf->buf_level);
    if (frame_lv_param->rc_mode == AVBR && frame_lv_param->avbr_param.avbr_bitrate_mode == AVBR_UNCONSTRAINED_BITRATE_MODE
        && !seq_param->temp.rc_unstable_flag && rc_buf->buf_level > rc_buf->init_level)
    {
        rc_buf->buf_level = rc_buf->init_level + (rc_buf->buf_level - rc_buf->init_level) * 5 / 10;
    }
    if (rc_buf->real_buf_level < 0)
    {
        rc_buf->underflow_num++;
        rc_buf->underflow_num = fw_util_min(20 * seq_param->seq.gop_param.intra_period, rc_buf->underflow_num);
    }
    else if (rc_buf->underflow_num > 0)
    {
        rc_buf->underflow_num--;
    }
    RC_LOG_FUNC(seq_param, RC_LOG_BUF, "+%d -%d buf_level=%d(%d)\n", pic_bit, RC_XMIT_PIC_BIT(), rc_buf->buf_level, rc_buf->real_buf_level);
}

static int alloc_pic_bit(seq_param_t *seq_param)
{
    FLOAT_T                   weight;
    int                       pic_bit;
    int                       extra_pic_bit;
    rc_buf_model_t *          rc_buf                 = &seq_param->temp.rc_buf_model;
    frame_lv_param_t *        frame_lv_param         = &seq_param->seq.frame_lv_param;
    frame_lv_advance_param_t *frame_lv_advance_param = &seq_param->seq.frame_lv_advance_param;
    r_model_group_t *         r_model_group          = &seq_param->temp.r_model_group;
    frame_seq_param_t *       frame_seq              = &seq_param->temp.frame_seq_param;
    int                       is_intra               = r_model_group->curr_model == &r_model_group->intra_model;

    if (rc_buf->buf_level <= rc_buf->buf_size + RC_S32_MIN)
    {
        weight = SWFDIV(SWFINIT(RC_S32_MIN, 0), SWFINIT(rc_buf->init_level - rc_buf->buf_size, 0));
    }
    else
    {
        if (rc_buf->buf_level >= rc_buf->init_level)
        {
            weight = SWFDIV(SWFINIT(rc_buf->buf_level - rc_buf->buf_size, 0), SWFINIT(rc_buf->init_level - rc_buf->buf_size, 0));
        }
        else
        {
            weight = SWFDIV(SWFINIT(fw_util_min_64b(3 * (s64)rc_buf->buf_level - 2 * (s64)rc_buf->init_level - rc_buf->buf_size, RC_S32_MAX), 0),
                            SWFINIT(rc_buf->init_level - rc_buf->buf_size, 0));
        }
        if (((frame_lv_advance_param->advance_options & RC_ADV_OPTION_RESTRICT_BIT_WEIGHT)
             && (is_intra || SWFINT(rc_buf->bit_clip.period_inter_frame_left) <= 2))
            || (frame_lv_advance_param->deflicker_param.deflicker_min_intra_bit_ratio_ex && is_intra))
        {
            if (FGT(SWFINIT(217, -8), weight))
            {
                int compens_level = (rc_buf->buf_level - rc_buf->init_level) / 2;

                RC_LOG_FUNC(seq_param, RC_LOG_PIC, "org weight=%s => ", SZ_FLOAT(weight, 0));
                weight = SWFDIV(SWFINIT(rc_buf->init_level - rc_buf->buf_size + compens_level, 0),
                                SWFINIT(rc_buf->init_level - rc_buf->buf_size, 0));
                RC_LOG(seq_param, RC_LOG_PIC, "%s\n", SZ_FLOAT(weight, 0));
            }
            else if (FGT(weight, SWFINIT(3, 0)))
            {
                int compens_level = (rc_buf->buf_level - rc_buf->init_level) / 2;

                RC_LOG_FUNC(seq_param, RC_LOG_PIC, "org weight=%s => ", SZ_FLOAT(weight, 0));
                weight = SWFDIV(SWFINIT(rc_buf->init_level - rc_buf->buf_size + compens_level, 0),
                                SWFINIT(rc_buf->init_level - rc_buf->buf_size, 0));
            }
        }
    }
    RC_LOG_FUNC(seq_param, RC_LOG_PIC, "");
    weight = FMINMAX(SWFINIT(26, -8), SWFINIT(12, 0), weight);
    if (frame_lv_param->rc_mode == VBR)
    {
        FLOAT_T compare = SWFSUB(weight, SWFINIT(1, 0));

        if (FSIG(compare) < 0)
        {
            weight = SWFMUL(weight, rc_buf->vbr_overflow_weight);
            weight = FMIN(weight, SWFINIT(0x7d70, -15));
        }
    }
    pic_bit = SWFINT(SWFMUL(SWFMUL(r_model_group->curr_model->bpp, weight), SWFINIT(frame_seq->num_pixel_in_pic, 0)));
    RC_LOG(seq_param, RC_LOG_PIC, "weight=%s pic_bit=%d => ", SZ_FLOAT(weight, 0), pic_bit);

    if (frame_lv_param->rc_mode >= CBR && frame_lv_param->rc_mode <= CVBR)
    {
        if (is_intra)
        {
            if ((pic_bit >> rc_buf->prevent_overflow_shift) > rc_buf->buf_size - rc_buf->buf_level)
            {
                pic_bit = (rc_buf->buf_size - rc_buf->buf_level) << rc_buf->prevent_overflow_shift;
            }
            if (frame_lv_param->rc_mode == AVBR || frame_lv_param->rc_mode == CVBR)
            {
                pic_bit = fw_util_min(pic_bit, rc_buf->buf_size - rc_buf->buf_level + rc_buf->intra_xmit_pic_bit);
            }
        }
        else
        {
            int curr_gop_idx = seq_param->temp.seq_pos_param.curr_gop_idx;

            pic_bit = fw_util_min(pic_bit, rc_buf->buf_size + (rc_buf->inter_xmit_pic_bit[curr_gop_idx] - rc_buf->buf_level));
        }
    }
    if (frame_lv_param->rc_mode == CBR && rc_buf->xmit_pic_bit > rc_buf->buf_level && rc_buf->xmit_pic_bit - rc_buf->buf_level > pic_bit)
    {
        weight        = SWFDIV(SWFINIT(rc_buf->xmit_pic_bit - rc_buf->buf_level, 0), SWFINIT(rc_buf->xmit_pic_bit, 0));
        extra_pic_bit = SWFINT(SWFMUL(SWFINIT(1, -1), SWFMUL(SWFINIT(pic_bit, 0), weight)));
        RC_LOG(seq_param, RC_LOG_PIC, "<weight = %s, extra_pic_bit = %d> ", SZ_FLOAT(weight, 0), extra_pic_bit);
        pic_bit = fw_util_min(pic_bit + extra_pic_bit, rc_buf->xmit_pic_bit - rc_buf->buf_level);
    }
    pic_bit               = fw_util_max(pic_bit, 400);
    rc_buf->buffer_weight = weight;
    if (is_intra)
    {
        if (frame_lv_advance_param->max_i_size_bit)
        {
            pic_bit = fw_util_umin(pic_bit, frame_lv_advance_param->max_i_size_bit);
        }
    }
    else
    {
        if (frame_lv_advance_param->max_p_size_bit)
        {
            pic_bit = fw_util_umin(pic_bit, frame_lv_advance_param->max_p_size_bit);
        }
    }
    RC_LOG(seq_param, RC_LOG_PIC, "pic_bit=%d, buf_level=%d, buf_size=%d\n", pic_bit, rc_buf->buf_level, rc_buf->buf_size);

    return pic_bit;
}

static void do_i_bit_refer_pre_period(seq_param_t *seq_param, pic_param_t *pic_param)
{
    frame_seq_param_t *       frame_seq              = &seq_param->temp.frame_seq_param;
    frame_lv_advance_param_t *frame_lv_advance_param = &seq_param->seq.frame_lv_advance_param;
    rc_buf_model_t *          rc_buf                 = &seq_param->temp.rc_buf_model;
    int                       is_intra               = pic_param->init_in.frame_type == 1;

    if (seq_param->temp.para_changed || frame_seq->para_changed_in_period || frame_lv_advance_param->i_bit_refer_pre_period != 1
        || seq_param->seq.gop_param.intra_period == 1)
    {
        return;
    }

    if (is_intra)
    {
        if (seq_param->temp.seq_pos_param.curr_intraperiod_pos > 1
            && rc_buf->pre_inter_qp_diff_accumulate * 3 > seq_param->seq.gop_param.intra_period - 2
            && (rc_buf->pre_inter_qp_max - rc_buf->pre_inter_qp_min) * 3 > seq_param->seq.gop_param.intra_period - 1)
        {
            RC_LOG(seq_param, RC_LOG_PIC, "before force set intra qp:pre_intra_qp=%d,pre_inter_qp_total=%d,pic_qp=%d\n",
                   rc_buf->pre_intra_qp, rc_buf->pre_inter_qp_total, pic_param->init_out.pic_qp);
            pic_param->init_out.pic_qp = (pic_param->init_out.pic_qp * 3 + rc_buf->pre_intra_qp * 5
                                          + rc_buf->pre_inter_qp_total * 2 / (seq_param->seq.gop_param.intra_period - 1)) / 10;
            pic_param->init_out.pic_qp = fw_util_min_max(frame_lv_advance_param->min_i_qp, frame_lv_advance_param->max_i_qp, pic_param->init_out.pic_qp);
            RC_LOG(seq_param, RC_LOG_PIC, "3*%d > %d   and  3*[%d-%d] > %d  ,so force set intra qp with %d\n",
                   rc_buf->pre_inter_qp_diff_accumulate, seq_param->seq.gop_param.intra_period - 2, rc_buf->pre_inter_qp_max,
                   rc_buf->pre_inter_qp_min, seq_param->seq.gop_param.intra_period - 1, pic_param->init_out.pic_qp);
        }
        rc_buf->pre_inter_qp_min             = 0xff;
        rc_buf->pre_inter_qp_max             = 0;
        rc_buf->pre_intra_qp                 = pic_param->init_out.pic_qp;
        rc_buf->pre_inter_qp_diff_accumulate = 0;
        rc_buf->pre_inter_qp_total           = 0;
    }
    else
    {
        if (seq_param->temp.seq_pos_param.curr_idx_in_intraperiod != 1 && rc_buf->pre_qp != pic_param->init_out.pic_qp)
        {
            rc_buf->pre_inter_qp_diff_accumulate++;
        }
        if (rc_buf->pre_inter_qp_min > pic_param->init_out.pic_qp)
        {
            rc_buf->pre_inter_qp_min = pic_param->init_out.pic_qp;
        }
        if (rc_buf->pre_inter_qp_max < pic_param->init_out.pic_qp)
        {
            rc_buf->pre_inter_qp_max = pic_param->init_out.pic_qp;
        }
        rc_buf->pre_inter_qp_total += pic_param->init_out.pic_qp;
    }
}

static int ss_rc_cvbr_new_param_equal_cur_param(cvbr_param_t *new_cvbr_param, cvbr_param_t *cur_cvbr_param)
{
    int ret = 0;

    if (new_cvbr_param->long_term_stats_time == cur_cvbr_param->long_term_stats_time
        && new_cvbr_param->long_term_max_bitrate == cur_cvbr_param->long_term_max_bitrate
        && new_cvbr_param->long_term_min_bitrate == cur_cvbr_param->long_term_min_bitrate
        && new_cvbr_param->short_term_stats_time == cur_cvbr_param->short_term_stats_time)
    {
        ret = 1;
    }

    return ret;
}

static int ss_rc_cvbr_get_state_by_level(rc_cvbr_group_t *rc_cvbr_group)
{
    int long_term_state;

    if (rc_cvbr_group->long_term_curr_level < rc_cvbr_group->long_term_min_level)
    {
        long_term_state = CVBR_STATE_LOWER_THAN_MIN;
    }
    else if (rc_cvbr_group->long_term_curr_level > rc_cvbr_group->long_term_use_short_max_level)
    {
        if (rc_cvbr_group->long_term_curr_level > rc_cvbr_group->long_term_max_level)
        {
            long_term_state = CVBR_STATE_HIGHER_THAN_MAX;
        }
        else
        {
            long_term_state = CVBR_STATE_HIGHER_THAN_USE_SHORT_MAX;
        }
    }
    else
    {
        long_term_state = CVBR_STATE_NORMAL;
    }

    return long_term_state;
}

u32 ss_rc_cvbr_longterm_init(seq_param_t *seq_param)
{
    frame_lv_param_t *frame_level_param = &seq_param->seq.frame_lv_param;
    rc_cvbr_group_t * rc_cvbr_group     = &seq_param->temp.rc_cvbr_group;
    cvbr_param_t *    cvbr_param        = &frame_level_param->cvbr_param;
    s64               pre_rest_rate     = 0;
    u32               target_rate;

    seq_param->temp.frame_seq_param.cur_cvbr_param.long_term_stats_time  = cvbr_param->long_term_stats_time;
    seq_param->temp.frame_seq_param.cur_cvbr_param.long_term_max_bitrate = cvbr_param->long_term_max_bitrate;
    seq_param->temp.frame_seq_param.cur_cvbr_param.long_term_min_bitrate = cvbr_param->long_term_min_bitrate;
    seq_param->temp.frame_seq_param.cur_cvbr_param.short_term_stats_time = cvbr_param->short_term_stats_time;

    if (rc_cvbr_group->long_term_max_level)
    {
        pre_rest_rate = rc_cvbr_group->long_term_curr_level - rc_cvbr_group->long_term_min_level;
        if (pre_rest_rate > 0)
        {
            rc_cvbr_group->use_pre_rest_rate = 1;
        }
        RC_LOG_FUNC(seq_param, RC_LOG_INIT, "use_pre_rest_rate=%d long_term_max_level= %lld  pre_rest_rate=%lld \n",
                    rc_cvbr_group->use_pre_rest_rate, rc_cvbr_group->long_term_max_level, pre_rest_rate);
    }
    else
    {
        rc_cvbr_group->long_term_frame_num  = 0;
        rc_cvbr_group->short_term_frame_num = 0;
        RC_LOG_FUNC(seq_param, RC_LOG_INIT, "use_pre_rest_rate=%d long_term_max_level=%lld  long_term_frame_num=%d short_term_frame_num=%d\n",
                    rc_cvbr_group->use_pre_rest_rate, rc_cvbr_group->long_term_max_level, rc_cvbr_group->long_term_frame_num,
                    rc_cvbr_group->short_term_frame_num);
    }

    rc_cvbr_group->long_term_max_pic_bit = fw_util_min_64b(
        (u64)seq_param->seq.gop_param.frame_rate.den * cvbr_param->long_term_max_bitrate / seq_param->seq.gop_param.frame_rate.num, RC_S32_MAX);
    rc_cvbr_group->long_term_period =
        (u64)seq_param->seq.gop_param.frame_rate.num * cvbr_param->long_term_stats_time * 60 / seq_param->seq.gop_param.frame_rate.den;
    rc_cvbr_group->short_term_period =
        seq_param->seq.gop_param.frame_rate.num * cvbr_param->short_term_stats_time / seq_param->seq.gop_param.frame_rate.den;
    rc_cvbr_group->long_term_buf_size            = (u64)cvbr_param->long_term_stats_time * cvbr_param->max_bit_rate * 60;
    rc_cvbr_group->long_term_max_level           = (u64)cvbr_param->long_term_stats_time * cvbr_param->long_term_max_bitrate * 60;
    rc_cvbr_group->long_term_min_level           = (u64)cvbr_param->long_term_stats_time * cvbr_param->long_term_min_bitrate * 60;
    rc_cvbr_group->long_term_curr_level          = rc_cvbr_group->long_term_min_level;
    rc_cvbr_group->long_term_use_short_max_level = rc_cvbr_group->long_term_min_level + (u64)cvbr_param->max_bit_rate * cvbr_param->short_term_stats_time;
    rc_cvbr_group->long_term_reset_level =
        fw_util_min_64b(rc_cvbr_group->long_term_max_level / 20 + rc_cvbr_group->long_term_min_level, rc_cvbr_group->long_term_max_level);
    RC_LOG_FUNC(seq_param, RC_LOG_INIT,
           "    long_term_max_pic_bit=%d  long_term_period=%d  short_term_period=%d   long_term_buf_size=%lld  long_term_max_level=%lld  "
           "long_term_min_level=%lld   long_term_curr_level=%lld  long_term_use_short_max_level=%lld  long_term_reset_level=%lld  \n",
           rc_cvbr_group->long_term_max_pic_bit, rc_cvbr_group->long_term_period, rc_cvbr_group->short_term_period,
           rc_cvbr_group->long_term_buf_size, rc_cvbr_group->long_term_max_level, rc_cvbr_group->long_term_min_level,
           rc_cvbr_group->long_term_curr_level, rc_cvbr_group->long_term_use_short_max_level, rc_cvbr_group->long_term_reset_level);
    if (rc_cvbr_group->use_pre_rest_rate)
    {
        rc_cvbr_group->long_term_curr_level += pre_rest_rate;
        rc_cvbr_group->long_term_curr_level =
            fw_util_min_64b(rc_cvbr_group->long_term_curr_level, (rc_cvbr_group->long_term_min_level + rc_cvbr_group->long_term_max_level) / 2);
        rc_cvbr_group->long_term_clip_max_bitrate =
            fw_util_min_64b((cvbr_param->long_term_max_bitrate - cvbr_param->long_term_min_bitrate)
                                    * ((rc_cvbr_group->long_term_max_level - rc_cvbr_group->long_term_curr_level) / 1000)
                                    / ((rc_cvbr_group->long_term_max_level - rc_cvbr_group->long_term_min_level) / 1000)
                                + cvbr_param->long_term_min_bitrate,
                            RC_S32_MAX);
        rc_cvbr_group->long_term_clip_max_pic_bit =
            fw_util_min_64b((u64)rc_cvbr_group->long_term_clip_max_bitrate * seq_param->seq.gop_param.frame_rate.den / seq_param->seq.gop_param.frame_rate.num,
                            RC_S32_MAX);
    }
    rc_cvbr_group->grad_div_coef    = 2;
    rc_cvbr_group->max_grad_percent = SWFDIV(SWFMUL(SWFINIT((int)cvbr_param->long_term_max_bitrate * 19 / 20, 0), SWFINIT(100, 0)), SWFINIT(cvbr_param->max_bit_rate, 0));
    RC_LOG_FUNC(seq_param, RC_LOG_PIC, "    max_grad_percent=%s \n", SZ_FLOAT(rc_cvbr_group->max_grad_percent, 0));
    frame_level_param->avbr_param.change_pos               = 100;
    frame_level_param->avbr_param.md_sensitivity           = 3;
    frame_level_param->avbr_param.md_response_speed        = 100;
    frame_level_param->avbr_param.md_down_speed_ratio      = 7;
    frame_level_param->avbr_param.still_bitrate_compensate = 4;
    rc_cvbr_group->long_term_state                         = ss_rc_cvbr_get_state_by_level(rc_cvbr_group);
    rc_cvbr_group->short_term_update_flag                  = 0;
    if (rc_cvbr_group->long_term_state <= CVBR_STATE_NORMAL)
    {
        target_rate = rc_cvbr_group->use_pre_rest_rate ? rc_cvbr_group->long_term_clip_max_bitrate : cvbr_param->long_term_max_bitrate;
    }
    else
    {
        target_rate = cvbr_param->max_bit_rate;
    }
    RC_LOG_FUNC(seq_param, RC_LOG_INIT, "   long_term_state=%d   target_rate=%d  \n", rc_cvbr_group->long_term_state, target_rate);

    return target_rate;
}

static void ss_rc_cvbr_long_term_deinit(seq_param_t *seq_param)
{
    CamOsMemset(&seq_param->temp.rc_cvbr_group, 0, sizeof(seq_param->temp.rc_cvbr_group));
}

static void ss_rc_cvbr_short_term_update_buf(seq_param_t *seq_param)
{
    rc_cvbr_group_t *rc_cvbr_group = &seq_param->temp.rc_cvbr_group;
    u32              target_rate;
    s32              long_term_curr_rate;

    if (rc_cvbr_group->long_term_state <= CVBR_STATE_NORMAL)
    {
        target_rate = rc_cvbr_group->use_pre_rest_rate ? rc_cvbr_group->long_term_clip_max_bitrate : seq_param->seq.frame_lv_param.cvbr_param.long_term_max_bitrate;
    }
    else
    {
        target_rate = seq_param->seq.frame_lv_param.cvbr_param.max_bit_rate;
    }
    long_term_curr_rate =
        fw_util_min_64b(rc_cvbr_group->long_term_curr_level / ((s64)seq_param->seq.frame_lv_param.cvbr_param.long_term_stats_time * 60), RC_S32_MAX);
    RC_LOG_FUNC(seq_param, RC_LOG_PIC, "   target_rate=%d long_term_curr_level=%lld long_term_curr_rate=%d\n", target_rate,
                rc_cvbr_group->long_term_curr_level, long_term_curr_rate);
    if (seq_param->temp.rc_buf_model.vbr_max_pic_bit != (s32)fw_util_min_64b((s64)seq_param->seq.gop_param.frame_rate.den * target_rate / seq_param->seq.gop_param.frame_rate.num, RC_S32_MAX))
    {
        s64             avg_pic_bit;
        rc_buf_model_t *rc_buf = &seq_param->temp.rc_buf_model;
        int             cur_buf_offset;

        seq_param->temp.para_changed = 1;
        rc_buf->vbr_max_pic_bit      = fw_util_min_64b((s64)seq_param->seq.gop_param.frame_rate.den * target_rate / seq_param->seq.gop_param.frame_rate.num, RC_S32_MAX);
        avg_pic_bit          = (s64)seq_param->seq.gop_param.frame_rate.den * target_rate / seq_param->seq.gop_param.frame_rate.num;
        rc_buf->avg_pic_bit  = fw_util_min_64b(avg_pic_bit, RC_S32_MAX);
        rc_buf->xmit_pic_bit = rc_buf->avg_pic_bit;
        seq_param->temp.frame_seq_param.avg_bpp =
            SWFDIV(SWFINIT(rc_buf->avg_pic_bit, 0), SWFINIT(seq_param->temp.frame_seq_param.num_pixel_in_pic, 0));
        RC_LOG_FUNC(seq_param, RC_LOG_PIC, "  avg_pic_bit=%d  avg_bpp=%s\n", rc_buf->avg_pic_bit, SZ_FLOAT(seq_param->temp.frame_seq_param.avg_bpp, 0));
        cur_buf_offset = rc_buf->buf_level - rc_buf->init_level;
        init_rc_buf(seq_param, target_rate, seq_param->seq.frame_lv_param.initial_delay);
        rc_buf->buf_level += cur_buf_offset;
        RC_LOG_FUNC(seq_param, RC_LOG_PIC, "  buffer_level=%d \n", rc_buf->buf_level);
        reset_r_model_bpp_dqp(seq_param);
    }
    seq_param->temp.rc_buf_model.max_motion_percent = SWFINIT(100, 0);
    if (rc_cvbr_group->long_term_state == CVBR_STATE_LOWER_THAN_MIN || rc_cvbr_group->long_term_state == CVBR_STATE_HIGHER_THAN_MAX)
    {
        seq_param->temp.rc_buf_model.min_still_percent =
            FMAX(SWFDIV(SWFMUL(SWFINIT(long_term_curr_rate, 0), SWFINIT(100, 0)), SWFINIT(target_rate, 0)), SWFINIT(1, 0));
        if (rc_cvbr_group->long_term_state == CVBR_STATE_LOWER_THAN_MIN)
        {
            seq_param->temp.rc_buf_model.max_motion_percent =
                SWFDIV(SWFADD(seq_param->temp.rc_buf_model.min_still_percent, seq_param->temp.rc_buf_model.max_motion_percent), SWFINIT(2, 0));
        }
    }
    else
    {
        seq_param->temp.rc_buf_model.min_still_percent =
            SWFDIV(SWFMUL(SWFINIT(seq_param->seq.frame_lv_param.cvbr_param.long_term_min_bitrate, 0), SWFINIT(100, 0)), SWFINIT(target_rate, 0));
    }
    RC_LOG_FUNC(seq_param, RC_LOG_PIC, "  long_term_state=%d min_still_percent=%s  max_motion_percent=%s\n", rc_cvbr_group->long_term_state,
           SZ_FLOAT(seq_param->temp.rc_buf_model.min_still_percent, 0), SZ_FLOAT(seq_param->temp.rc_buf_model.max_motion_percent, 1));
}

static void ss_rc_cvbr_long_term_update(seq_param_t *seq_param)
{
    int              long_term_state;
    s64              long_term_level;
    rc_cvbr_group_t *rc_cvbr_group = &seq_param->temp.rc_cvbr_group;

    RC_LOG_FUNC(seq_param, RC_LOG_PIC, "  long_term_curr_level(%lld) + short_term_bits_error_accum(%d)= %lld\n", rc_cvbr_group->long_term_curr_level,
                rc_cvbr_group->short_term_bits_error_accum, rc_cvbr_group->long_term_curr_level + rc_cvbr_group->short_term_bits_error_accum);
    long_term_level = rc_cvbr_group->long_term_curr_level + rc_cvbr_group->short_term_bits_error_accum;
    if (long_term_level < 0)
    {
        rc_cvbr_group->long_term_curr_level = 0;
    }
    else if (long_term_level > rc_cvbr_group->long_term_buf_size)
    {
        rc_cvbr_group->long_term_curr_level = rc_cvbr_group->long_term_buf_size;
    }
    else
    {
        rc_cvbr_group->long_term_curr_level = long_term_level;
    }
    RC_LOG_FUNC(seq_param, RC_LOG_PIC, "  long_term_curr_level=%lld long_term_reset_flag=%d rc_cvbr_group->long_term_reset_level=%lld => ",
           rc_cvbr_group->long_term_curr_level, rc_cvbr_group->long_term_reset_flag, rc_cvbr_group->long_term_reset_level);
    if (rc_cvbr_group->long_term_curr_level > rc_cvbr_group->long_term_max_level && rc_cvbr_group->long_term_reset_flag)
    {
        rc_cvbr_group->long_term_curr_level = rc_cvbr_group->long_term_curr_level + rc_cvbr_group->long_term_min_level - rc_cvbr_group->long_term_reset_level;
        rc_cvbr_group->long_term_reset_flag = 0;
    }
    RC_LOG_FUNC(seq_param, RC_LOG_PIC, "   new long_term_curr_level=%lld\n", rc_cvbr_group->long_term_curr_level);
    long_term_state = ss_rc_cvbr_get_state_by_level(rc_cvbr_group);
    RC_LOG_FUNC(seq_param, RC_LOG_PIC, "   old_long_term_state=%d new_long_term_state==%d\n", rc_cvbr_group->long_term_state, long_term_state);
    if (rc_cvbr_group->long_term_state != long_term_state)
    {
        rc_cvbr_group->long_term_state        = long_term_state;
        rc_cvbr_group->short_term_update_flag = 1;
    }
}

static void ss_rc_cvbr_pic_end(seq_param_t *seq_param, pic_param_t *pic_param)
{
    rc_cvbr_group_t *rc_cvbr_group = &seq_param->temp.rc_cvbr_group;

    rc_cvbr_group->short_term_bits_error_accum = rc_cvbr_group->short_term_bits_error_accum - pic_param->end_in.real_pic_bit
                                                 + (rc_cvbr_group->use_pre_rest_rate ? rc_cvbr_group->long_term_clip_max_pic_bit : rc_cvbr_group->long_term_max_pic_bit);
    RC_LOG_FUNC(seq_param, RC_LOG_PIC, "  short_term_bits_error_accum=%d use_pre_rest_rate==%d\n", rc_cvbr_group->short_term_bits_error_accum,
                rc_cvbr_group->use_pre_rest_rate);
    RC_LOG_FUNC(seq_param, RC_LOG_PIC, "  short_term_frame_num=%d long_term_frame_num==%d\n", rc_cvbr_group->short_term_frame_num,
                rc_cvbr_group->long_term_frame_num);
    if (rc_cvbr_group->short_term_frame_num == rc_cvbr_group->short_term_period - 1)
    {
        ss_rc_cvbr_long_term_update(seq_param);
        rc_cvbr_group->short_term_bits_error_accum = 0;
        rc_cvbr_group->short_term_frame_num        = 0;
    }
    else
    {
        rc_cvbr_group->short_term_frame_num++;
    }
    if (rc_cvbr_group->long_term_frame_num == rc_cvbr_group->long_term_period - 1)
    {
        rc_cvbr_group->use_pre_rest_rate = 0;
        if (rc_cvbr_group->long_term_curr_level > rc_cvbr_group->long_term_reset_level)
        {
            rc_cvbr_group->long_term_curr_level = rc_cvbr_group->long_term_reset_level;
            rc_cvbr_group->long_term_reset_flag = 1;
        }
        else
        {
            rc_cvbr_group->long_term_reset_flag = 0;
        }
        rc_cvbr_group->long_term_frame_num = 0;
    }
    else
    {
        rc_cvbr_group->long_term_frame_num++;
    }
}

int ss_rc_init(seq_param_t *seq_param, int codec_type)
{
    int ret = 0;

    CHECK_SEQ_PARAM_NULL();
    seq_param->temp.rc_state = RC_STATE_NONE;
    CHECK_RANGE(codec_type, 0, 3);
    CHECK_RET();
    seq_param->temp.para_changed               = 0;
    seq_param->temp.codec_type                 = codec_type == HOST_CODEC_MAX ? HOST_CODEC_HEVC : codec_type;
    seq_param->temp.seq_pos_param.scene_status = RC_STATUS_NONE;
    seq_param->temp.rc_state                   = RC_STATE_RC_INITED;

    return 0;
}

static void rc_updte_max_I_pic_bit(seq_param_t *seq_param, int clip_I_size_prop)
{
    s64 max_I_pic_bit;
    int max_ip_prop      = 29 * clip_I_size_prop / (100 - clip_I_size_prop);
    int max_i_size_ratio = 100 * max_ip_prop / (max_ip_prop + seq_param->seq.gop_param.intra_period - 1);

    max_I_pic_bit = (s64)seq_param->seq.gop_param.intra_period * seq_param->temp.rc_buf_model.xmit_pic_bit * max_i_size_ratio / 100;
    seq_param->temp.rc_buf_model.max_I_pic_bit    = fw_util_min_64b(max_I_pic_bit, RC_S32_MAX);
    seq_param->temp.rc_buf_model.max_I_size_ratio = max_i_size_ratio;
    RC_LOG_FUNC(seq_param, RC_LOG_INIT, "max_i_size_ratio=%d, max_I_pic_bit=%d\n", max_i_size_ratio, seq_param->temp.rc_buf_model.max_I_pic_bit);
}

static void reset_bits_deviate_model(seq_param_t *seq_param)
{
    bits_deviate_model_t *m = &seq_param->temp.bits_deviate_model;

    m->bits_deviate_cnt   = 0;
    m->alloc_bits         = 0;
    m->enc_bits           = 0;
    m->model_unstable_cnt = 0;
}

static void reset_bits_bumpy_model(seq_param_t *seq_param)
{
    bits_bumpy_model_t *bumpy_model = &seq_param->temp.bits_bumpy_model;

    bumpy_model->pre_enc_bits      = 0;
    bumpy_model->bumpy_detect_flag = 0;
    bumpy_model->bumpy_cnt         = 0;
    bumpy_model->is_bumpy          = 0;
    RC_LOG_FUNC(seq_param, RC_LOG_INIT, "\n");
}

static void clear_bits_bumpy_model_status(seq_param_t *seq_param)
{
    bits_bumpy_model_t *bumpy_model = &seq_param->temp.bits_bumpy_model;

    bumpy_model->bumpy_detect_flag = 0;
    bumpy_model->bumpy_cnt         = 0;
    bumpy_model->is_bumpy          = 0;
}

static int bits_bumpy_factor(int bits_min)
{
    if (bits_min < 1024)
    {
        return 10;
    }
    else if (bits_min < 10240)
    {
        return 5;
    }
    else
    {
        return 3;
    }
}

int get_and_update_bits_bumpy_model_status(seq_param_t *seq_param, int md_percentage, int scene_change_flag, int pic_qp)
{
    bits_bumpy_model_t *bumpy_model = &seq_param->temp.bits_bumpy_model;
    rc_buf_model_t *    rc_buf      = &seq_param->temp.rc_buf_model;
    int                 is_bumpy    = 0;

    if (seq_param->seq.frame_lv_advance_param.advance_options & RC_ADV_OPTION_BITS_BUMPY_DETECT)
    {
        if ((md_percentage > 0 && md_percentage < 100) || scene_change_flag)
        {
            clear_bits_bumpy_model_status(seq_param);
        }
        else
        {
            is_bumpy = bumpy_model->is_bumpy;
        }
        bumpy_model->bumpy_detect_flag = fw_util_abs(rc_buf->pre_qp - pic_qp) <= 1;
    }

    return is_bumpy;
}

void update_bits_bumpy_model(seq_param_t *seq_param, int enc_pic_bits)
{
    bits_bumpy_model_t *bumpy_model = &seq_param->temp.bits_bumpy_model;
    int                 bits_min;
    int                 bits_diff;

    if (!(seq_param->seq.frame_lv_advance_param.advance_options & RC_ADV_OPTION_BITS_BUMPY_DETECT))
    {
        return;
    }
    if (bumpy_model->bumpy_detect_flag && !bumpy_model->is_bumpy)
    {
        bits_min  = fw_util_min(bumpy_model->pre_enc_bits, enc_pic_bits);
        bits_diff = fw_util_abs(bumpy_model->pre_enc_bits - enc_pic_bits);
        if (bits_diff >= bits_min * bits_bumpy_factor(bits_min))
        {
            bumpy_model->bumpy_cnt++;
            if (bumpy_model->bumpy_cnt > 4)
            {
                bumpy_model->is_bumpy = 1;
            }
        }
    }
    RC_LOG_FUNC(seq_param, RC_LOG_INIT, "detect_flag=%d, bits=(%d,%d) cnt=%d\n", bumpy_model->bumpy_detect_flag, bumpy_model->pre_enc_bits,
                enc_pic_bits, bumpy_model->bumpy_cnt);
    bumpy_model->pre_enc_bits = enc_pic_bits;
}

int ss_rc_cal_pic_avg_qp(int width, int height, int codec_type, u32 acc_qp, int *avg_qp_precision)
{
    u8  block_size[3]  = {0x40, 0x20, 0x20};
    u8  block_shift[3] = {6, 5, 5};
    int block_num;

    block_num = ((width - 1 + block_size[codec_type]) >> block_shift[codec_type]) * ((height - 1 + block_size[codec_type]) >> block_shift[codec_type]);
    if (codec_type == HOST_CODEC_AVC)
    {
        block_num *= 4;
    }
    *avg_qp_precision = 0;

    return (int)(acc_qp + (block_num >> 1)) / block_num;
}

int ss_rc_cal_pic_grad(int width, int height, int codec_type, int acc_gmb)
{
    static const u8 block_size[3] = {0x40, 0x40, 0x20};
    int             size          = block_size[codec_type];

    return acc_gmb / (((width - 1 + size) / size) * ((height - 1 + size) / size));
}

#define RC_ALIGN32(x)       (((x) + 31) & ~31)
#define RC_DIV_CEIL(x, y)   ((x) % (y) == 0 ? (x) / (y) : (x) / (y) + 1)

void md_percent_cal_init(seq_param_t *seq_param, int is_seq_init)
{
    int scale_table[4] = {1, 2, 4, 8};
    int pic_width      = seq_param->seq.enc_param.pic_width;
    int pic_height     = seq_param->seq.enc_param.pic_height;
    int cols;
    int rows;
    u8  scale;

    scale = scale_table[seq_param->seq.md_sad_param.sad_h_sc_mode];
    cols  = RC_DIV_CEIL(RC_ALIGN32(pic_width), scale) * scale >> 5;
    scale = scale_table[seq_param->seq.md_sad_param.sad_v_sc_mode];
    rows  = RC_DIV_CEIL(RC_ALIGN32(pic_height), scale) * scale >> 5;
    if (is_seq_init == 1)
    {
        seq_param->temp.md_percent_info.md_percentage = -1;
    }
    seq_param->temp.md_percent_info.pic_block32_cnt = cols * rows;
}

int ss_rc_cal_md_percent(seq_param_t *seq_param, pic_param_t *pic_param)
{
    int md_percentage = seq_param->temp.md_percent_info.md_percentage;

    if (pic_param->init_in.md_sad_hist.sad_hist_available == 1)
    {
        md_percentage = (seq_param->temp.md_percent_info.pic_block32_cnt
                         - (pic_param->init_in.md_sad_hist.sad_hist[0] + pic_param->init_in.md_sad_hist.sad_hist[1]))
                        * 100 / seq_param->temp.md_percent_info.pic_block32_cnt;
    }

    return md_percentage;
}

static void rc_seq_init_setting(seq_param_t *seq_param, int is_seq_init)
{
    u32               i;
    u64               enc_bps;
    int               buf_size_ms;
    rc_buf_model_t *  rc_buf        = &seq_param->temp.rc_buf_model;
    rc_avbr_group_t * rc_avbr_group = &seq_param->temp.rc_avbr_group;
    s64               avg_pic_bit;
    frame_lv_param_t *frame_lv_param = &seq_param->seq.frame_lv_param;
    u32               target_rate;

    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if (seq_param->seq.frame_lv_advance_param.deflicker_param.deflicker_mode
        && seq_param->seq.frame_lv_advance_param.deflicker_param.deflicker_rc_strength <= 10)
    {
        ss_get_deflicker_rc_param(&seq_param->seq.frame_lv_advance_param.deflicker_param);
    }
#define RC_AUTO_DELAY() \
    fw_util_min_64b((s64)(3000 * (u64)seq_param->seq.gop_param.frame_rate.den) / seq_param->seq.gop_param.frame_rate.num * seq_param->seq.gop_param.intra_period, RC_S32_MAX)
    if (frame_lv_param->initial_delay == 0)
    {
        frame_lv_param->initial_delay = RC_CLIP3(1000, 25000, (int)RC_AUTO_DELAY());
    }
#undef RC_AUTO_DELAY
    buf_size_ms = frame_lv_param->initial_delay;
    RC_LOG_FUNC(seq_param, RC_LOG_INIT,
                "initQp=%d, target_rate=%d, frame_rate=%d/%d, pic_width=%d, pic_height=%d, gop_size=%d, intra_period=%d\n",
                frame_lv_param->rc_init_qp, frame_lv_param->target_rate, seq_param->seq.gop_param.frame_rate.num,
                seq_param->seq.gop_param.frame_rate.den, seq_param->seq.enc_param.pic_width, seq_param->seq.enc_param.pic_height,
                seq_param->seq.gop_param.gop_size, seq_param->seq.gop_param.intra_period);
    RC_LOG(seq_param, RC_LOG_INIT,
           "            min_qp=%d, max_qp=%d, min_i_qp=%d, max_i_qp=%d, max_i_size_bit=%u max_p_size_bit=%u,max_frame_size_bit=%u, "
           "i_bit_referPrePeriod=%d, options=0x%x, qualStyle=%d, ip_qp_delta=%d, max_ip_prop=%d, min_ip_model_bpp_ratio=%d\n",
           seq_param->seq.frame_lv_advance_param.min_qp, seq_param->seq.frame_lv_advance_param.max_qp,
           seq_param->seq.frame_lv_advance_param.min_i_qp, seq_param->seq.frame_lv_advance_param.max_i_qp,
           seq_param->seq.frame_lv_advance_param.max_i_size_bit, seq_param->seq.frame_lv_advance_param.max_p_size_bit,
           seq_param->seq.frame_lv_advance_param.max_frame_size_bit, seq_param->seq.frame_lv_advance_param.i_bit_refer_pre_period,
           seq_param->seq.frame_lv_advance_param.advance_options, seq_param->seq.frame_lv_advance_param.quality_style,
           seq_param->seq.frame_lv_advance_param.ip_qp_delta, seq_param->seq.frame_lv_advance_param.max_ip_prop,
           seq_param->seq.frame_lv_advance_param.min_ip_model_bpp_ratio);
    RC_LOG(seq_param, RC_LOG_INIT,
           "            change_pos=%d, max_inc_qp=%d, max_dec_qp=%d, bit_tolerance=%d, min_still_percent=%d, rc_mode=%d, "
           "avbr_bitrate_mode=%d, lambda_alg=%d, motion_ada_delta_qp=%d\n",
           frame_lv_param->avbr_param.change_pos, frame_lv_param->max_inc_qp, frame_lv_param->max_dec_qp, frame_lv_param->bit_tolerance,
           frame_lv_param->avbr_param.min_still_percent, frame_lv_param->rc_mode, frame_lv_param->avbr_param.avbr_bitrate_mode,
           seq_param->seq.enc_advance_param.lambda_cal_alg, frame_lv_param->motion_ada_delta_qp);
    RC_LOG(seq_param, RC_LOG_INIT, "            md_sensitivity=%d, md_response_speed=%d, md_down_speed_ratio=%d, still_bitrate_compensate=%d\n",
           frame_lv_param->avbr_param.md_sensitivity, frame_lv_param->avbr_param.md_response_speed,
           frame_lv_param->avbr_param.md_down_speed_ratio, frame_lv_param->avbr_param.still_bitrate_compensate);
    RC_LOG(seq_param, RC_LOG_INIT,
           "            deflicker_min_intra_bit_ratio=%d, deflicker_max_ip_dec_qp=%d, deflicker_max_ip_inc_qp=%d, deflicker_mode=%d\n",
           seq_param->seq.frame_lv_advance_param.deflicker_param.deflicker_min_intra_bit_ratio,
           seq_param->seq.frame_lv_advance_param.deflicker_param.deflicker_max_ip_dec_qp,
           seq_param->seq.frame_lv_advance_param.deflicker_param.deflicker_max_ip_inc_qp,
           seq_param->seq.frame_lv_advance_param.deflicker_param.deflicker_mode);
    RC_LOG(seq_param, RC_LOG_INIT,
           "            cvbr_extra_bit_percent=%d, cvbr_long_term_stats_time=%d, cvbr_long_term_max_bitrate=%d, cvbr_long_term_min_bitrate=%d "
           "cvbr_max_bit_rate=%d cvbr_short_term_stats_time=%d cvbr_md_bound_en=%d cvbr_md_upper_bound=%d cvbr_md_lower_bound=%d\n",
           frame_lv_param->cvbr_param.extra_bit_percent, frame_lv_param->cvbr_param.long_term_stats_time,
           frame_lv_param->cvbr_param.long_term_max_bitrate, frame_lv_param->cvbr_param.long_term_min_bitrate,
           frame_lv_param->cvbr_param.max_bit_rate, frame_lv_param->cvbr_param.short_term_stats_time, frame_lv_param->md_param.md_bound_en,
           frame_lv_param->md_param.md_upper_bound, frame_lv_param->md_param.md_lower_bound);

    if (frame_lv_param->rc_mode == CVBR)
    {
        target_rate = ss_rc_cvbr_longterm_init(seq_param);
        RC_LOG_FUNC(seq_param, RC_LOG_INIT, "target_rate=%d\n", target_rate);
    }
    else
    {
        target_rate = frame_lv_param->target_rate;
    }
    enc_bps = target_rate;
    if (RC_USE_VBR_BUF(frame_lv_param->rc_mode))
    {
        rc_buf->vbr_max_pic_bit =
            fw_util_min_64b((u64)seq_param->seq.gop_param.frame_rate.den * target_rate / seq_param->seq.gop_param.frame_rate.num, RC_S32_MAX);
        enc_bps                   = (u64)target_rate * frame_lv_param->avbr_param.change_pos / 100;
        rc_buf->min_still_percent = SWFINIT(frame_lv_param->avbr_param.min_still_percent, 0);
        if (frame_lv_param->rc_mode == VBR || frame_lv_param->rc_mode == AVBR)
        {
            rc_buf->min_still_percent = SWFINIT(frame_lv_param->avbr_param.min_still_percent, 0);
        }
        else if (frame_lv_param->rc_mode == CVBR)
        {
            rc_buf->min_still_percent =
                SWFDIV(SWFMUL(SWFINIT(frame_lv_param->cvbr_param.long_term_min_bitrate, 0), SWFINIT(100, 0)), SWFINIT(target_rate, 0));
            RC_LOG_FUNC(seq_param, RC_LOG_INIT, "min_still_percent=%s, long_term_min_bitrate=%d, target_rate=%d\n",
                        SZ_FLOAT(rc_buf->min_still_percent, 0), frame_lv_param->cvbr_param.long_term_min_bitrate, target_rate);
        }
    }

    seq_param->temp.para_changed                             = 1;
    seq_param->temp.frame_seq_param.max_md_percentage_in_seq = 0;
    seq_param->temp.frame_seq_param.num_pixel_in_pic         = seq_param->seq.enc_param.pic_width * seq_param->seq.enc_param.pic_height;
    seq_param->temp.frame_seq_param.seq_md_percentage        = SWFINIT(0, 0);
    seq_param->temp.frame_seq_param.pre_period_md_info       = -1;
    seq_param->temp.frame_seq_param.seq_period_md_info       = SWFINIT(0, 0);
    seq_param->temp.frame_seq_param.lambda_factor_offset     = 0;
    avg_pic_bit          = (s64)(seq_param->seq.gop_param.frame_rate.den * enc_bps) / seq_param->seq.gop_param.frame_rate.num;
    rc_buf->avg_pic_bit  = fw_util_min_64b(avg_pic_bit, RC_S32_MAX);
    rc_buf->xmit_pic_bit = rc_buf->avg_pic_bit;
    rc_updte_max_I_pic_bit(seq_param, 90);
    seq_param->temp.frame_seq_param.avg_bpp = SWFDIV(SWFINIT(rc_buf->avg_pic_bit, 0), SWFINIT(seq_param->temp.frame_seq_param.num_pixel_in_pic, 0));
    RC_LOG_FUNC(seq_param, RC_LOG_INIT, "avg_pic_bit=%d, num_pixel_in_pic=%d, avg_bpp=%s\n", rc_buf->avg_pic_bit,
                seq_param->temp.frame_seq_param.num_pixel_in_pic, SZ_FLOAT(seq_param->temp.frame_seq_param.avg_bpp, 0));
    if (is_seq_init)
    {
        rc_buf->pre_qp = 0;
    }
    rc_buf->bit_clip.scope_i_bits    = 0;
    rc_buf->bit_clip.scope_p_bits    = 0;
    rc_buf->bit_clip.scope_avg_p_bpp = SWFINIT(0, 0);
    if (RC_USE_VBR_BUF(frame_lv_param->rc_mode))
    {
        if (frame_lv_param->avbr_param.change_pos > 80)
        {
            rc_buf->vbr_overflow_weight = SWFSUB(
                SWFINIT(1, 0), SWFMUL(SWFDIV(SWFINIT(frame_lv_param->avbr_param.change_pos - 80, 0), SWFINIT(20, 0)), SWFINIT(0x6666, -17)));
        }
        else if (frame_lv_param->avbr_param.change_pos == 80)
        {
            rc_buf->vbr_overflow_weight = SWFINIT(1, 0);
        }
        else
        {
            rc_buf->vbr_overflow_weight = SWFADD(
                SWFINIT(1, 0), SWFMUL(SWFDIV(SWFINIT(80 - frame_lv_param->avbr_param.change_pos, 0), SWFINIT(80, 0)), SWFINIT(0x4000, -15)));
        }
    }
    rc_buf->max_motion_percent = SWFDIV(SWFINIT(10000, 0), SWFINIT(frame_lv_param->avbr_param.change_pos, 0));
    switch (frame_lv_param->avbr_param.md_sensitivity)
    {
        case 1:
            rc_avbr_group->avbr_md_upper_bound = 10;
            rc_avbr_group->avbr_md_lower_bound = 2;
            break;
        case 2:
            rc_avbr_group->avbr_md_upper_bound = 8;
            rc_avbr_group->avbr_md_lower_bound = 2;
            break;
        case 3:
            rc_avbr_group->avbr_md_upper_bound = 6;
            rc_avbr_group->avbr_md_lower_bound = 1;
            break;
        case 4:
            rc_avbr_group->avbr_md_upper_bound = 4;
            rc_avbr_group->avbr_md_lower_bound = 1;
            break;
        case 5:
            rc_avbr_group->avbr_md_upper_bound = 3;
            rc_avbr_group->avbr_md_lower_bound = 0;
            break;
        case 6:
            rc_avbr_group->avbr_md_upper_bound = 2;
            rc_avbr_group->avbr_md_lower_bound = 0;
            break;
        case 7:
            rc_avbr_group->avbr_md_upper_bound = 1;
            rc_avbr_group->avbr_md_lower_bound = 0;
            break;
        default:
            rc_avbr_group->avbr_md_upper_bound = 3;
            rc_avbr_group->avbr_md_lower_bound = 0;
            break;
    }
    if (frame_lv_param->rc_mode == CVBR && frame_lv_param->md_param.md_bound_en == 1)
    {
        rc_avbr_group->avbr_md_upper_bound = frame_lv_param->md_param.md_upper_bound;
        rc_avbr_group->avbr_md_lower_bound = frame_lv_param->md_param.md_lower_bound;
    }
    rc_avbr_group->md_alpha_coef = SWFDIV(SWFINIT(frame_lv_param->avbr_param.md_response_speed, 0), SWFINIT(100, 0));
    switch (frame_lv_param->avbr_param.md_down_speed_ratio)
    {
        case 1:
            rc_avbr_group->md_down_ratio = SWFINIT(0x6666, -15);
            break;
        case 2:
            rc_avbr_group->md_down_ratio = SWFINIT(0x5333, -15);
            break;
        case 3:
            rc_avbr_group->md_down_ratio = SWFINIT(0x4000, -15);
            break;
        case 4:
            rc_avbr_group->md_down_ratio = SWFINIT(0x5999, -16);
            break;
        case 5:
            rc_avbr_group->md_down_ratio = SWFINIT(0x6666, -17);
            break;
        case 6:
            rc_avbr_group->md_down_ratio = SWFINIT(0x6666, -18);
            break;
        case 7:
            rc_avbr_group->md_down_ratio = SWFINIT(0x51eb, -18);
            break;
        default:
            rc_avbr_group->md_down_ratio = SWFINIT(1, 0);
            break;
    }
    switch (frame_lv_param->avbr_param.still_bitrate_compensate)
    {
        case 1:
            rc_avbr_group->still_grad_upper_bound = SWFINIT(18, 0);
            rc_avbr_group->still_grad_lower_bound = SWFINIT(11, 0);
            break;
        case 2:
            rc_avbr_group->still_grad_upper_bound = SWFINIT(16, 0);
            rc_avbr_group->still_grad_lower_bound = SWFINIT(9, 0);
            break;
        case 3:
            rc_avbr_group->still_grad_upper_bound = SWFINIT(14, 0);
            rc_avbr_group->still_grad_lower_bound = SWFINIT(7, 0);
            break;
        case 4:
            rc_avbr_group->still_grad_upper_bound = SWFINIT(12, 0);
            rc_avbr_group->still_grad_lower_bound = SWFINIT(5, 0);
            break;
        default:
            rc_avbr_group->still_grad_upper_bound = SWFINIT(0, 0);
            rc_avbr_group->still_grad_lower_bound = SWFINIT(0, 0);
            break;
    }
    rc_buf->md_level = SWFINIT(0, 0);
    init_rc_buf(seq_param, enc_bps, buf_size_ms);
    reset_bits_deviate_model(seq_param);
    reset_bits_bumpy_model(seq_param);
    for (i = 0; i < seq_param->seq.gop_param.gop_size; i++)
    {
        RC_LOG_FUNC(seq_param, RC_LOG_INIT, " GOP pic_typeP:%d, poc:%d qp:%d tem_id:%d ref(%d,%d)\n\n",
                    seq_param->seq.gop_param.gop_entry[i].pic_type, seq_param->seq.gop_param.gop_entry[i].curr_poc,
                    seq_param->seq.gop_param.gop_entry[i].qp, seq_param->seq.gop_param.gop_entry[i].temporal_id,
                    seq_param->seq.gop_param.gop_entry[i].ref_poc[0], seq_param->seq.gop_param.gop_entry[i].ref_poc[1]);
    }
    if (is_seq_init)
    {
        init_rc_models(seq_param);
        rc_buf->pre_intra_bits                                 = 0;
        rc_buf->pre_intra_Gmb                                  = 0x1000;
        seq_param->temp.seq_pos_param.frame_num                = 0;
        seq_param->temp.seq_pos_param.scene_frame_idx          = 0;
        seq_param->temp.frame_seq_param.cur_frame_rc_mode      = frame_lv_param->rc_mode;
        seq_param->temp.seq_pos_param.alpha_blend_indicate_pos = 0;
        seq_param->temp.seq_pos_param.curr_intraperiod_pos     = RC_INTRAPERIOD_NONE;
        seq_param->temp.seq_pos_param.scene_status             = RC_STATUS_NONE;
    }
    else
    {
        reset_r_model_seq_param(seq_param);
    }
    md_percent_cal_init(seq_param, is_seq_init);
}

int ss_rc_seq_init(seq_param_t *seq_param)
{
    int ret;

    CHECK_SEQ_PARAM_NULL();
    CHECK_RC_STATE(RC_STATE_RC_INITED);
    ret = rc_check_seq_param(seq_param);
    if (ret)
    {
        CamOsPrintf(">>>> %s exit abnormally\n", __func__);
        return -1;
    }
    rc_seq_init_setting(seq_param, 1);
    seq_param->temp.rc_state |= RC_STATE_SEQ_INITED;

    return 0;
}

int ss_rc_seq_change(seq_param_t *seq_param)
{
    int ret;

    CHECK_SEQ_PARAM_NULL();
    CHECK_RC_STATE(RC_STATE_RC_INITED);
    ret = rc_check_seq_param(seq_param);
    if (ret)
    {
        CamOsPrintf(">>>> %s exit abnormally\n", __func__);
        return -1;
    }
    if (seq_param->temp.frame_seq_param.cur_frame_rc_mode != seq_param->seq.frame_lv_param.rc_mode)
    {
        if (seq_param->seq.frame_lv_param.rc_mode == CVBR)
        {
            ss_rc_cvbr_long_term_deinit(seq_param);
        }
        rc_seq_init_setting(seq_param, 1);
    }
    else
    {
        if (!ss_rc_cvbr_new_param_equal_cur_param(&seq_param->seq.frame_lv_param.cvbr_param, &seq_param->temp.frame_seq_param.cur_cvbr_param))
        {
            ss_rc_cvbr_long_term_deinit(seq_param);
        }
        rc_seq_init_setting(seq_param, 0);
    }
    seq_param->temp.rc_state |= RC_STATE_SEQ_INITED;

    return 0;
}

static void init_rc_clip(seq_param_t *seq_param)
{
    u32                       gop_idx;
    FLOAT_T                   total_bit;
    FLOAT_T                   intra_period;
    FLOAT_T                   intra_bit_ratio;
    FLOAT_T                   inter_bit;
    FLOAT_T                   total_inter_xmit_bit;
    FLOAT_T                   inter_xmit_bit;
    FLOAT_T                   inter_bpp;
    FLOAT_T                   gop_num;
    FLOAT_T                   max_ip_prop;
    rc_buf_model_t *          rc_buf                 = &seq_param->temp.rc_buf_model;
    gop_param_t *             gop_param              = &seq_param->seq.gop_param;
    r_model_group_t *         r_model_group          = &seq_param->temp.r_model_group;
    frame_lv_param_t *        frame_lv_param         = &seq_param->seq.frame_lv_param;
    frame_lv_advance_param_t *frame_lv_advance_param = &seq_param->seq.frame_lv_advance_param;

    if (gop_param->intra_period <= 1)
    {
        return;
    }
    CamOsMemset(&rc_buf->bit_clip, 0, sizeof(rc_buf->bit_clip));
    intra_period = SWFINIT(gop_param->intra_period, 0);
    total_bit    = SWFMUL(SWFINIT(rc_buf->avg_pic_bit, 0), intra_period);
    if (frame_lv_param->rc_mode == AVBR && frame_lv_param->avbr_param.avbr_bitrate_mode == AVBR_UNCONSTRAINED_BITRATE_MODE)
    {
        FLOAT_T max_bits       = SWFMUL(SWFINIT(rc_buf->vbr_max_pic_bit, 0), intra_period);
        int     vbr_resv_ratio = fw_util_min(100 - frame_lv_param->avbr_param.change_pos, frame_lv_param->bit_tolerance) / 2;

        rc_buf->bit_clip.scope_bit_tolerance_left = SWFMUL(max_bits, SWFDIV(SWFINIT(vbr_resv_ratio, 0), SWFINIT(100, 0)));
        rc_buf->bit_clip.scope_bit_left           = SWFSUB(max_bits, rc_buf->bit_clip.scope_bit_tolerance_left);
    }
    else
    {
        if (RC_USE_VBR_BUF(frame_lv_param->rc_mode))
        {
            rc_buf->bit_clip.scope_bit_left = SWFMUL(SWFINIT(rc_buf->vbr_max_pic_bit, 0), intra_period);
        }
        else
        {
            rc_buf->bit_clip.scope_bit_left = total_bit;
        }
        rc_buf->bit_clip.scope_bit_tolerance_left = SWFMUL(total_bit, SWFDIV(SWFINIT(frame_lv_param->bit_tolerance, 0), SWFINIT(100, 0)));
    }
    if (frame_lv_advance_param->advance_options & RC_ADV_OPTION_BIT_TOLERANCE_RESVD)
    {
        int nframes = gop_param->intra_period - 1 > 2 ? 2 : 0;

        rc_buf->bit_clip.period_inter_frame_left = SWFSUB(intra_period, SWFINIT(1, 0));
        rc_buf->bit_clip.avg_bit_tolerance       = SWFDIV(rc_buf->bit_clip.scope_bit_tolerance_left, rc_buf->bit_clip.period_inter_frame_left);
        rc_buf->bit_clip.scope_bit_tolerance_left =
            SWFSUB(rc_buf->bit_clip.scope_bit_tolerance_left, SWFMUL(rc_buf->bit_clip.avg_bit_tolerance, SWFINIT(nframes, 0)));
    }
    RC_LOG_FUNC(seq_param, RC_LOG_PIC_END, "intra_period=%s,total_bit=%s, bit_tolerance=%d, scope_bit_left=%s\n", SZ_FLOAT(intra_period, 0),
                SZ_FLOAT(total_bit, 1), frame_lv_param->bit_tolerance, SZ_FLOAT(rc_buf->bit_clip.scope_bit_left, 2));
    gop_num   = SWFDIV(intra_period, SWFINIT(gop_param->gop_size, 0));
    inter_bpp = SWFINIT(0, 0);
    for (gop_idx = 0; gop_idx < gop_param->gop_size; gop_idx++)
    {
        if (gop_idx == 0)
        {
            rc_buf->bit_clip.inter_frame_left[gop_idx] = SWFSUB(gop_num, SWFINIT(1, 0));
        }
        else
        {
            rc_buf->bit_clip.inter_frame_left[gop_idx] = gop_num;
        }
        inter_bpp = SWFADD(inter_bpp, SWFMUL(r_model_group->inter_model[gop_idx].bpp, rc_buf->bit_clip.inter_frame_left[gop_idx]));
        RC_LOG_FUNC(seq_param, RC_LOG_PIC_END, "inter_bpp=%s,inter_bpp[%d]=%s, inter_frame_left=%d\n", SZ_FLOAT(inter_bpp, 0), gop_idx,
                    SZ_FLOAT(r_model_group->inter_model[gop_idx].bpp, 1), SWFINT(rc_buf->bit_clip.inter_frame_left[gop_idx]));
    }
    intra_bit_ratio = SWFDIV(r_model_group->intra_model.bpp, SWFADD(r_model_group->intra_model.bpp, inter_bpp));
    if (frame_lv_advance_param->max_ip_prop)
    {
        max_ip_prop     = SWFINIT(frame_lv_advance_param->max_ip_prop, 0);
        intra_bit_ratio = FMIN(intra_bit_ratio, SWFDIV(max_ip_prop, SWFADD(max_ip_prop, SWFSUB(intra_period, SWFINIT(1, 0)))));
    }
    rc_buf->bit_clip.intra_max_bit = SWFMUL(total_bit, intra_bit_ratio);
    RC_LOG_FUNC(seq_param, RC_LOG_PIC_END, "intra_bit_ratio=%s bit_clip.intra_max_bit=%d, ", SZ_FLOAT(intra_bit_ratio, 0),
                SWFINT(rc_buf->bit_clip.intra_max_bit));
    inter_bit            = SWFMUL(total_bit, SWFSUB(SWFINIT(1, 0), intra_bit_ratio));
    total_inter_xmit_bit = SWFINIT(0, 0);
    for (gop_idx = 0; gop_idx < gop_param->gop_size; gop_idx++)
    {
        inter_xmit_bit                      = SWFDIV(SWFMUL(inter_bit, r_model_group->inter_model[gop_idx].bpp), inter_bpp);
        rc_buf->inter_xmit_pic_bit[gop_idx] = SWFINT(inter_xmit_bit);
        RC_LOG(seq_param, RC_LOG_PIC_END, "inter_xmit_pic_bit[%d]=%d, ", gop_idx, rc_buf->inter_xmit_pic_bit[gop_idx]);
        total_inter_xmit_bit = SWFADD(total_inter_xmit_bit, SWFMUL(inter_xmit_bit, rc_buf->bit_clip.inter_frame_left[gop_idx]));
    }
    rc_buf->intra_xmit_pic_bit = SWFINT(SWFSUB(total_bit, total_inter_xmit_bit));
    RC_LOG(seq_param, RC_LOG_PIC_END, "intra_xmit_pic_bit=%d\n", rc_buf->intra_xmit_pic_bit);
}

static void setup_rc_clip(seq_param_t *seq_param, int gop_idx)
{
    seq_param->temp.seq_pos_param.curr_gop_idx = gop_idx;
}

static int get_rc_clip(seq_param_t *seq_param)
{
    if ((seq_param->seq.frame_lv_advance_param.advance_options & RC_ADV_OPTION_MOTION_TREND_QUALUTY) && seq_param->temp.motion_trend.motion_trend_cnt > 2)
    {
        return 0x0fffffff;
    }
    if (seq_param->seq.gop_param.intra_period <= 1)
    {
        return 0;
    }
    if (seq_param->temp.seq_pos_param.curr_gop_idx < 0)
    {
        return SWFINT(seq_param->temp.rc_buf_model.bit_clip.intra_max_bit);
    }
    else
    {
        return SWFINT(seq_param->temp.rc_buf_model.bit_clip.inter_max_bit[seq_param->temp.seq_pos_param.curr_gop_idx]);
    }
}

void update_rc_clip(seq_param_t *seq_param, int real_enc_bit)
{
    u32                gop_idx;
    int                frame_num_left[8] = {0};
    FLOAT_T            inter_bpp;
    FLOAT_T            scope_bit;
    FLOAT_T            scope_bit_ratio;
    gop_param_t *      gop_param     = &seq_param->seq.gop_param;
    int                curr_gop_idx  = seq_param->temp.seq_pos_param.curr_gop_idx;
    r_model_group_t *  r_model_group = &seq_param->temp.r_model_group;
    rc_buf_model_t *   rc_buf        = &seq_param->temp.rc_buf_model;
    frame_seq_param_t *frame_seq     = &seq_param->temp.frame_seq_param;
    int option_bit_toler_resvd = gop_param->intra_period > 2 && (seq_param->seq.frame_lv_advance_param.advance_options & RC_ADV_OPTION_BIT_TOLERANCE_RESVD);

    inter_bpp = SWFINIT(0, 0);
    if (gop_param->intra_period <= 1)
    {
        return;
    }
    if (curr_gop_idx >= 0)
    {
        rc_buf->bit_clip.inter_frame_left[curr_gop_idx] = SWFSUB(rc_buf->bit_clip.inter_frame_left[curr_gop_idx], SWFINIT(1, 0));
    }
    if (FSIG(rc_buf->bit_clip.scope_bit_left) < 0)
    {
        rc_buf->bit_clip.scope_bit_tolerance_left = SWFSUB(rc_buf->bit_clip.scope_bit_tolerance_left, SWFINIT(real_enc_bit, 0));
    }
    rc_buf->bit_clip.scope_bit_left = SWFSUB(rc_buf->bit_clip.scope_bit_left, SWFINIT(real_enc_bit, 0));
    if (option_bit_toler_resvd)
    {
        if (FSIG(rc_buf->bit_clip.scope_bit_left) < 0 && SWFINT(rc_buf->bit_clip.period_inter_frame_left) <= 2)
        {
            rc_buf->bit_clip.scope_bit_tolerance_left = SWFADD(rc_buf->bit_clip.scope_bit_tolerance_left, rc_buf->bit_clip.avg_bit_tolerance);
        }
        if (curr_gop_idx >= 0)
        {
            rc_buf->bit_clip.period_inter_frame_left = SWFSUB(rc_buf->bit_clip.period_inter_frame_left, SWFINIT(1, 0));
        }
    }
    if (r_model_group->curr_model == &r_model_group->intra_model)
    {
        rc_buf->bit_clip.scope_avg_p_bpp = SWFINIT(0, 0);
    }
    else
    {
        rc_buf->bit_clip.scope_avg_p_bpp =
            SWFADD(SWFMUL(rc_buf->bit_clip.scope_avg_p_bpp, SWFINIT(1, -1)),
                   SWFMUL(SWFDIV(SWFINIT(rc_buf->bit_clip.scope_p_bits, 0), SWFINIT(frame_seq->num_pixel_in_pic, 0)), SWFINIT(1, -1)));
    }
    RC_LOG_FUNC(seq_param, RC_LOG_PIC_END, "");
    for (gop_idx = 0; gop_idx < gop_param->gop_size; gop_idx++)
    {
        frame_num_left[gop_idx] = SWFINT(rc_buf->bit_clip.inter_frame_left[gop_idx]);
        if (frame_num_left[gop_idx] > 0)
        {
            inter_bpp = SWFADD(inter_bpp, SWFMUL(r_model_group->inter_model[gop_idx].bpp, rc_buf->bit_clip.inter_frame_left[gop_idx]));
        }
        RC_LOG(seq_param, RC_LOG_PIC_END, "[%d]rq_interbpp: %s*%d=%s, ", gop_idx, SZ_FLOAT(r_model_group->inter_model[gop_idx].bpp, 0),
               frame_num_left[gop_idx], SZ_FLOAT(inter_bpp, 1));
    }
    for (gop_idx = 0; gop_idx < gop_param->gop_size; gop_idx++)
    {
        if (frame_num_left[gop_idx] > 0)
        {
            if (FSIG(rc_buf->bit_clip.scope_bit_left) > 0)
            {
                scope_bit_ratio = SWFDIV(rc_buf->bit_clip.scope_bit_tolerance_left,
                                         SWFADD(rc_buf->bit_clip.scope_bit_left, rc_buf->bit_clip.scope_bit_tolerance_left));
                RC_LOG(seq_param, RC_LOG_PIC_END, "scope_bit_ratio=%s(md=%s) ", SZ_FLOAT(scope_bit_ratio, 0), SZ_FLOAT(rc_buf->md_level, 1));
                scope_bit = SWFADD(rc_buf->bit_clip.scope_bit_left, SWFMUL(scope_bit_ratio, rc_buf->bit_clip.scope_bit_tolerance_left));
                rc_buf->bit_clip.inter_max_bit[gop_idx] = SWFMUL(scope_bit, SWFDIV(r_model_group->inter_model[gop_idx].bpp, inter_bpp));
            }
            else
            {
                rc_buf->bit_clip.inter_max_bit[gop_idx] =
                    SWFMUL(rc_buf->bit_clip.scope_bit_tolerance_left, SWFDIV(r_model_group->inter_model[gop_idx].bpp, inter_bpp));
                if (option_bit_toler_resvd && SWFINT(rc_buf->bit_clip.period_inter_frame_left) <= 2)
                {
                    RC_LOG(seq_param, RC_LOG_PIC_END, "inter_max_bit=%d", SWFINT(rc_buf->bit_clip.inter_max_bit[gop_idx]));
                    if (FSIG(rc_buf->bit_clip.inter_max_bit[gop_idx]) > 0)
                    {
                        rc_buf->bit_clip.inter_max_bit[gop_idx] = SWFADD(rc_buf->bit_clip.inter_max_bit[gop_idx], rc_buf->bit_clip.avg_bit_tolerance);
                        RC_LOG(seq_param, RC_LOG_PIC_END, "+%d", SWFINT(rc_buf->bit_clip.avg_bit_tolerance));
                    }
                    else
                    {
                        rc_buf->bit_clip.inter_max_bit[gop_idx] = rc_buf->bit_clip.avg_bit_tolerance;
                    }
                    RC_LOG(seq_param, RC_LOG_PIC_END, "->%d,", SWFINT(rc_buf->bit_clip.inter_max_bit[gop_idx]));
                }
            }
        }
        rc_buf->bit_clip.inter_max_bit[gop_idx] = FMAX(rc_buf->bit_clip.inter_max_bit[gop_idx], SWFINIT(400, 0));
        RC_LOG(seq_param, RC_LOG_PIC_END, "scope_bit_left=%d, scope_bit_tolerance_left:%d, inter_max_bit[%d]=%d, ",
               SWFINT(rc_buf->bit_clip.scope_bit_left), SWFINT(rc_buf->bit_clip.scope_bit_tolerance_left), gop_idx,
               SWFINT(rc_buf->bit_clip.inter_max_bit[gop_idx]));
    }
    RC_LOG(seq_param, RC_LOG_PIC_END, "\n");
}

static void detect_still_to_motion_trend(seq_param_t *seq_param, int is_intra, int md_percentage)
{
    motion_trend_t *motion_trend = &seq_param->temp.motion_trend;

    if (is_intra)
    {
        motion_trend->last_md_percentage = 0;
        motion_trend->motion_trend_cnt   = 0;
        motion_trend->detect_flag        = md_percentage == 0;
        motion_trend->qp_raise_trend_cnt = 0;
    }
    else if (motion_trend->detect_flag)
    {
        if (motion_trend->last_md_percentage < md_percentage)
        {
            motion_trend->motion_trend_cnt++;
        }
        motion_trend->last_md_percentage = md_percentage;
    }
}

static void update_luma_scene_model(seq_param_t *seq_param, int is_intra, void *p_rc_fw_frame_dump)
{
    luma_scene_model_t *luma_model = &seq_param->temp.luma_scene_model;
    u16                 pic_luma;

    luma_model->luma_scene_chg_flag = 0;
    if (!p_rc_fw_frame_dump)
    {
        return;
    }
    pic_luma = ((rc_fw_frame_dump_t *)p_rc_fw_frame_dump)->pic_luma;
    if (!is_intra && seq_param->temp.seq_pos_param.curr_intraperiod_pos && luma_model->prev_pic_luma
        && fw_util_abs(pic_luma - luma_model->prev_pic_luma) >= seq_param->seq.frame_lv_advance_param.luma_scene_chg_thr)
    {
        luma_model->luma_scene_chg_flag = 1;
    }
    RC_LOG_FUNC(seq_param, RC_LOG_PIC, "[%u] luma_scene_chg_thr=%hu luma_diff:%d-%d=%d\n", seq_param->temp.seq_pos_param.frame_num,
                seq_param->seq.frame_lv_advance_param.luma_scene_chg_thr, pic_luma, luma_model->prev_pic_luma, pic_luma - luma_model->prev_pic_luma);
    luma_model->prev_pic_luma = pic_luma;
}

void get_user_rc_setting(seq_param_t *seq_param, int is_intra, pic_init_in_t *init_in, pic_init_out_t *init_out)
{
    int pic_qp;

    if (is_intra)
    {
        pic_qp = fw_util_min_max(seq_param->seq.frame_lv_advance_param.min_i_qp, seq_param->seq.frame_lv_advance_param.max_i_qp,
                                 init_in->ubr_param.user_slice_qp);
    }
    else
    {
        pic_qp = fw_util_min_max(seq_param->seq.frame_lv_advance_param.min_qp, seq_param->seq.frame_lv_advance_param.max_qp,
                                 init_in->ubr_param.user_slice_qp);
    }
    if (seq_param->seq_reg.ven_cturc_param.reg_ven_rc_ifbc_en)
    {
        init_out->pic_target_bit = init_in->ubr_param.user_target_bits;
    }
    else if (seq_param->temp.luma_scene_model.luma_scene_chg_flag)
    {
        init_out->pic_target_bit = ss_rc_get_pic_bits_from_qp(seq_param, pic_qp - seq_param->seq.frame_lv_advance_param.luma_scene_chg_dqp);
        RC_LOG_FUNC(seq_param, RC_LOG_PIC, "[%u] ubr luma_scene_chg: qp=%d pic_target_bit=%d\n", seq_param->temp.seq_pos_param.frame_num, pic_qp,
                    init_out->pic_target_bit);
    }
    else
    {
        init_out->pic_target_bit = ss_rc_get_pic_bits_from_qp(seq_param, pic_qp);
    }
    init_out->pic_qp = pic_qp;
}

#define RC_IS_DEFLICKER_IP()                                                                                                         \
    (frame_lv_advance_param->deflicker_param.deflicker_mode                                                                          \
     && ((seq_param->temp.seq_pos_param.curr_intraperiod_pos > 0 && pic_param->init_in.frame_type == 1)                              \
         || seq_param->temp.seq_pos_param.curr_idx_in_intraperiod == 1))

int ss_rc_pic_init(seq_param_t *seq_param, pic_param_t *pic_param)
{
    int                       is_anchor;
    int                       pic_bit;
    int                       org_qp;
    int                       chk_bit_clip;
    int                       pic_bit_clip;
    FLOAT_T                   max_motion_percent;
    FLOAT_T                   bpp;
    r_model_group_t *         r_model_group;
    rc_buf_model_t *          rc_buf;
    rc_avbr_group_t *         rc_avbr_group;
    rc_cvbr_group_t *         rc_cvbr_group;
    frame_lv_param_t *        frame_lv_param;
    frame_lv_advance_param_t *frame_lv_advance_param;
    rdq_model_group_t *       rdq_model_group;
    rc_grad_iqp_model_t *     iQP_model;
    frame_seq_param_t *       frame_seq;
    int                       is_intra;
    int                       ret = 0;
    int                       pic_min_qp;
    int                       pic_max_qp;
    int                       pre_scope_bit_left;
    u32                       max_size_bit;
    FLOAT_T                   ratio_in_seq;
    FLOAT_T                   ratio_in_period;
    int                       md_valid;
    int                       is_bumpy;

    CHECK_SEQ_PARAM_NULL();
    CHECK_RC_STATE(RC_STATE_RC_INITED | RC_STATE_SEQ_INITED);

    r_model_group          = &seq_param->temp.r_model_group;
    rc_buf                 = &seq_param->temp.rc_buf_model;
    rc_avbr_group          = &seq_param->temp.rc_avbr_group;
    rc_cvbr_group          = &seq_param->temp.rc_cvbr_group;
    frame_lv_param         = &seq_param->seq.frame_lv_param;
    frame_lv_advance_param = &seq_param->seq.frame_lv_advance_param;
    rdq_model_group        = &seq_param->temp.rdq_model_group;
    iQP_model              = &seq_param->temp.iQP_model;
    frame_seq              = &seq_param->temp.frame_seq_param;
    is_intra               = pic_param->init_in.frame_type == 1;

    if (is_intra)
    {
        if (seq_param->temp.seq_pos_param.curr_intraperiod_pos <= RC_INTRAPERIOD_2)
        {
            seq_param->temp.seq_pos_param.curr_intraperiod_pos++;
        }
        seq_param->temp.seq_pos_param.curr_idx_in_intraperiod = 0;
    }
    else
    {
        seq_param->temp.seq_pos_param.curr_idx_in_intraperiod++;
    }
    if (frame_lv_param->rc_mode == FIXQP)
    {
        return 0;
    }

    CHECK_RANGE(pic_param->init_in.frame_type, 0, 2);
    CHECK_RANGE(pic_param->init_in.enc_order_in_gop, 0, seq_param->seq.gop_param.gop_size - 1);
    CHECK_RET();

    seq_param->temp.md_percent_info.md_percentage = ss_rc_cal_md_percent(seq_param, pic_param);
    frame_seq->pre_frame_type                     = frame_seq->cur_frame_type;
    frame_seq->cur_frame_type                     = pic_param->init_in.frame_type;

    if (seq_param->temp.seq_pos_param.scene_status == RC_STATUS_NONE && seq_param->temp.seq_pos_param.frame_num)
    {
        seq_param->temp.seq_pos_param.scene_frame_idx++;
        seq_param->temp.seq_pos_param.scene_status = RC_STATUS_INIT;
    }
    else if (!is_intra && seq_param->temp.seq_pos_param.scene_status != RC_STATUS_STABLE)
    {
        seq_param->temp.seq_pos_param.scene_frame_idx++;
        if (seq_param->temp.seq_pos_param.scene_frame_idx > 200)
        {
            seq_param->temp.seq_pos_param.scene_status = RC_STATUS_STABLE;
        }
    }

    r_model_group->prev_model =
        seq_param->temp.seq_pos_param.scene_status == RC_STATUS_NONE ? &r_model_group->intra_model : r_model_group->curr_model;
    if (is_intra)
    {
        r_model_group->curr_model   = &r_model_group->intra_model;
        rdq_model_group->curr_model = &rdq_model_group->intra_model;
        pic_min_qp                  = frame_lv_advance_param->min_i_qp;
        pic_max_qp                  = frame_lv_advance_param->max_i_qp;
        is_anchor                   = 1;
    }
    else
    {
        r_model_group->curr_model   = &r_model_group->inter_model[pic_param->init_in.enc_order_in_gop];
        rdq_model_group->curr_model = &rdq_model_group->inter_model;
        is_anchor                   = r_model_group->anchor_model == r_model_group->curr_model;
        pic_min_qp                  = frame_lv_advance_param->min_qp;
        pic_max_qp                  = frame_lv_advance_param->max_qp;
    }

    if (frame_lv_param->rc_mode == CVBR && rc_cvbr_group->short_term_update_flag)
    {
        ss_rc_cvbr_short_term_update_buf(seq_param);
        rc_cvbr_group->short_term_update_flag = 0;
    }

    if (seq_param->temp.reg_ven_rc_pic_grad_ex || seq_param->temp.seq_pos_param.curr_intraperiod_pos
        || seq_param->temp.seq_pos_param.curr_idx_in_intraperiod)
    {
        iQP_model->pic_gradient = SWFDIV(SWFINIT(seq_param->temp.reg_ven_rc_pic_grad_ex, 0), SWFINIT(1, 4));
        if (seq_param->seq.enc_advance_param.lambda_cal_alg == LAMBDA_ALG_DECIDED_BY_RC)
        {
            int lambda_alg = SWFINT(iQP_model->pic_gradient) > 18 ? LAMBDA_I_P_ADAPT : LAMBDA_ONLY_I_ADAPT;

            rc_change_rdq_model_status(rdq_model_group, lambda_alg);
        }
    }
    GradIQP_update_cond(seq_param, is_intra);

    if (is_intra
        && (iQP_model->currI_gradient_cond
            || (seq_param->temp.rc_unstable_flag == 1 && seq_param->temp.seq_pos_param.curr_intraperiod_pos == RC_INTRAPERIOD_1))
        && seq_param->seq.gop_param.intra_period != 1)
    {
        u64 enc_bps;
        int buf_size_ms;
        u32 target_rate = frame_lv_param->target_rate;

        enc_bps = target_rate;
        if (RC_USE_VBR_BUF(frame_lv_param->rc_mode))
        {
            enc_bps = (u64)target_rate * frame_lv_param->avbr_param.change_pos / 100;
        }
        buf_size_ms = frame_lv_param->initial_delay;
        init_rc_buf(seq_param, enc_bps, buf_size_ms);
    }
    if (iQP_model->curr_gradient_cond && seq_param->temp.seq_pos_param.scene_status != RC_STATUS_NONE)
    {
        seq_param->temp.seq_pos_param.scene_status    = RC_STATUS_SCENE_CHANGE;
        seq_param->temp.seq_pos_param.scene_frame_idx = 1;
    }
    RC_LOG_FUNC(seq_param, RC_LOG_INIT, "scene_status=%d, scene_frame_idx=%d \n", seq_param->temp.seq_pos_param.scene_status,
                seq_param->temp.seq_pos_param.scene_frame_idx);

    if (seq_param->temp.md_percent_info.md_percentage > 100)
    {
        rc_buf->md_level   = SWFADD(SWFMUL(rc_buf->md_level, SWFSUB(SWFINIT(1, 0), rc_avbr_group->md_alpha_coef)),
                                  SWFMUL(SWFINIT(rc_avbr_group->avbr_md_upper_bound, 0), rc_avbr_group->md_alpha_coef));
        max_motion_percent = SWFINIT(0, 0);
        md_valid           = 0;
    }
    else if (seq_param->temp.md_percent_info.md_percentage >= 0)
    {
        FLOAT_T md_alpha_coef;

        if (FGE(SWFINIT(seq_param->temp.md_percent_info.md_percentage, 0), rc_buf->md_level))
        {
            md_alpha_coef = rc_avbr_group->md_alpha_coef;
        }
        else
        {
            md_alpha_coef = SWFMUL(rc_avbr_group->md_alpha_coef, rc_avbr_group->md_down_ratio);
        }
        rc_buf->md_level = SWFADD(SWFMUL(rc_buf->md_level, SWFSUB(SWFINIT(1, 0), md_alpha_coef)),
                                  SWFMUL(SWFINIT(seq_param->temp.md_percent_info.md_percentage, 0), md_alpha_coef));

        ratio_in_seq                 = SWFDIV(SWFINIT(1, 0), SWFINIT(seq_param->temp.seq_pos_param.frame_num, 0));
        frame_seq->seq_md_percentage = SWFADD(SWFMUL(frame_seq->seq_md_percentage, SWFSUB(SWFINIT(1, 0), ratio_in_seq)),
                                              SWFMUL(SWFINIT(seq_param->temp.md_percent_info.md_percentage, 0), ratio_in_seq));
        if (seq_param->temp.seq_pos_param.curr_idx_in_intraperiod > 0)
        {
            ratio_in_period = SWFDIV(SWFINIT(1, 0), SWFINIT(seq_param->temp.seq_pos_param.curr_idx_in_intraperiod, 0));
            RC_LOG(seq_param, RC_LOG_PIC, "pre cal period_md_percentage=%s md_percentage=%d =>\n", SZ_FLOAT(frame_seq->period_md_percentage, 0),
                   seq_param->temp.md_percent_info.md_percentage);
            frame_seq->period_md_percentage = SWFADD(SWFMUL(frame_seq->period_md_percentage, SWFSUB(SWFINIT(1, 0), ratio_in_period)),
                                                     SWFMUL(SWFINIT(seq_param->temp.md_percent_info.md_percentage, 0), ratio_in_period));
            RC_LOG(seq_param, RC_LOG_PIC, "period_md_percentage=%s\n", SZ_FLOAT(frame_seq->period_md_percentage, 0));
        }
        else
        {
            FLOAT_T period_md_ratio = SWFINIT(77, -8);
            FLOAT_T period_md_info  = SWFADD(SWFMUL(frame_seq->period_md_percentage, period_md_ratio),
                                            SWFMUL(SWFINIT(seq_param->temp.md_percent_info.md_percentage, 0), SWFSUB(SWFINIT(1, 0), period_md_ratio)));

            frame_seq->pre_period_md_info = SWFINT(period_md_info);
            RC_LOG_FUNC(seq_param, RC_LOG_PIC, "md_percentage=%d period_md_percentage=%s period_weight=%s period_md_info=%d\n",
                        seq_param->temp.md_percent_info.md_percentage, SZ_FLOAT(frame_seq->period_md_percentage, 0), SZ_FLOAT(period_md_ratio, 1),
                        frame_seq->pre_period_md_info);
        }
        detect_still_to_motion_trend(seq_param, is_intra, seq_param->temp.md_percent_info.md_percentage);
        max_motion_percent = rc_buf->max_motion_percent;
        md_valid           = 1;
    }
    else
    {
        max_motion_percent = rc_buf->max_motion_percent;
        md_valid           = 0;
    }

    if (seq_param->temp.md_percent_info.md_percentage > frame_seq->max_md_percentage_in_seq && !iQP_model->curr_gradient_cond)
    {
        frame_seq->max_md_percentage_in_seq = seq_param->temp.md_percent_info.md_percentage;
        if (seq_param->temp.md_percent_info.md_percentage > 8)
        {
            rc_updte_max_I_pic_bit(seq_param, 70);
        }
    }
    else if (seq_param->temp.md_percent_info.md_percentage < frame_seq->max_md_percentage_in_seq
             && seq_param->temp.md_percent_info.md_percentage <= 2)
    {
        rc_updte_max_I_pic_bit(seq_param, 90);
        frame_seq->max_md_percentage_in_seq = seq_param->temp.md_percent_info.md_percentage;
    }
    RC_LOG_FUNC(seq_param, RC_LOG_MOTION, "cur md_percent=%d, md_level=%s, md_alpha_coef=%s, md_down_ratio=%s \n",
                seq_param->temp.md_percent_info.md_percentage, SZ_FLOAT(rc_buf->md_level, 0), SZ_FLOAT(rc_avbr_group->md_alpha_coef, 1),
                SZ_FLOAT(rc_avbr_group->md_down_ratio, 2));

    if (frame_lv_param->rc_mode == AVBR || frame_lv_param->rc_mode == CVBR)
    {
        FLOAT_T mixed_min_still_percent = rc_buf->min_still_percent;

        if (FSIG(rc_avbr_group->still_grad_lower_bound) && SWFINT(iQP_model->pic_gradient) <= 255
            && FGT(iQP_model->pic_gradient, rc_avbr_group->still_grad_lower_bound))
        {
            FLOAT_T max_grad_percent = SWFINIT(100, 0);

            mixed_min_still_percent =
                SWFADD(rc_buf->min_still_percent, SWFDIV(SWFMUL(SWFSUB(SWFINIT(100, 0), rc_buf->min_still_percent),
                                                                SWFSUB(iQP_model->pic_gradient, rc_avbr_group->still_grad_lower_bound)),
                                                         SWFSUB(rc_avbr_group->still_grad_upper_bound, rc_avbr_group->still_grad_lower_bound)));
            if (frame_lv_param->rc_mode == CVBR && md_valid)
            {
                max_grad_percent = SWFADD(rc_buf->min_still_percent, SWFDIV(SWFSUB(max_grad_percent, rc_buf->min_still_percent),
                                                                            SWFINIT(rc_cvbr_group->grad_div_coef, 0)));
                RC_LOG_FUNC(seq_param, RC_LOG_MOTION, "max_grad_percent=%s, min_still_percent:%s \n", SZ_FLOAT(max_grad_percent, 0),
                            SZ_FLOAT(rc_buf->min_still_percent, 1));
                if (rc_cvbr_group->long_term_state > CVBR_STATE_NORMAL)
                {
                    mixed_min_still_percent =
                        SWFADD(rc_buf->min_still_percent, SWFDIV(SWFMUL(SWFSUB(rc_cvbr_group->max_grad_percent, rc_buf->min_still_percent),
                                                                        SWFSUB(iQP_model->pic_gradient, rc_avbr_group->still_grad_lower_bound)),
                                                                 SWFSUB(rc_avbr_group->still_grad_upper_bound, rc_avbr_group->still_grad_lower_bound)));
                }
            }
            mixed_min_still_percent = FMIN(mixed_min_still_percent, max_grad_percent);
        }
        rc_buf->still_percent = SWFADD(SWFMUL(SWFDIV(SWFSUB(rc_buf->md_level, SWFINIT(rc_avbr_group->avbr_md_lower_bound, 0)),
                                                     SWFINIT(rc_avbr_group->avbr_md_upper_bound - rc_avbr_group->avbr_md_lower_bound, 0)),
                                              SWFSUB(max_motion_percent, rc_buf->min_still_percent)),
                                       rc_buf->min_still_percent);
        rc_buf->still_percent = FMINMAX(mixed_min_still_percent, max_motion_percent, rc_buf->still_percent);
        if (frame_lv_param->rc_mode == CVBR && !md_valid)
        {
            rc_buf->still_percent = FMINMAX(rc_buf->min_still_percent, SWFINIT(100, 0), mixed_min_still_percent);
        }
        RC_LOG_FUNC(seq_param, RC_LOG_MOTION, "still_percent=%s, mixed_min_still_percent:%s \n", SZ_FLOAT(rc_buf->still_percent, 0),
                    SZ_FLOAT(mixed_min_still_percent, 1));
    }

    if (!is_intra && seq_param->temp.para_changed)
    {
        frame_seq->para_changed_in_period = 1;
    }
    if (is_anchor || seq_param->temp.para_changed)
    {
        alloc_gop_bit(seq_param, pic_param);
    }
    pre_scope_bit_left = 0;
    if (is_intra)
    {
        pre_scope_bit_left = SWFINT(rc_buf->bit_clip.scope_bit_left);
        init_rc_clip(seq_param);
    }
    else if (frame_lv_param->rc_mode == CVBR && seq_param->temp.para_changed)
    {
        init_rc_clip(seq_param);
    }

    setup_rc_clip(seq_param, pic_param->init_in.frame_type == 1 || pic_param->init_in.frame_type == 2 ? -1 : pic_param->init_in.enc_order_in_gop);
    pic_bit      = alloc_pic_bit(seq_param);
    pic_bit_clip = get_rc_clip(seq_param);
    if (is_intra)
    {
        pic_bit_clip = pic_bit_clip ? fw_util_min(pic_bit_clip, rc_buf->max_I_pic_bit) : rc_buf->max_I_pic_bit;
    }
    if (pic_bit > pic_bit_clip)
    {
        RC_LOG_FUNC(seq_param, RC_LOG_PIC_END, "pic_bit first clip %d => %d\n", pic_bit, pic_bit_clip);
        pic_bit = pic_bit_clip;
    }
    if (RC_IS_DEFLICKER_IP())
    {
        seq_param->temp.max_inc_qp = frame_lv_advance_param->deflicker_param.deflicker_max_ip_inc_qp;
        seq_param->temp.max_dec_qp = frame_lv_advance_param->deflicker_param.deflicker_max_ip_dec_qp;
    }
    else
    {
        seq_param->temp.max_inc_qp = frame_lv_param->max_inc_qp;
        seq_param->temp.max_dec_qp = frame_lv_param->max_dec_qp;
    }
    pic_param->init_out.pic_qp = calc_pic_qp(seq_param, &pic_bit, &org_qp);
    RC_LOG(seq_param, RC_LOG_PIC_END, "    stage 1: gop_idx=%d, pic_bit : %d, qp=%d\n", pic_param->init_in.enc_order_in_gop, pic_bit,
           pic_param->init_out.pic_qp);
    if (frame_lv_param->rc_init_qp >= 0 && frame_lv_param->rc_init_qp <= 51 && seq_param->temp.seq_pos_param.curr_intraperiod_pos == 0
        && seq_param->temp.seq_pos_param.curr_idx_in_intraperiod == 0)
    {
        pic_param->init_out.pic_qp = fw_util_min_max(pic_min_qp, pic_max_qp, frame_lv_param->rc_init_qp);
    }

    if (rc_buf->pre_qp)
    {
        int max_inc_qp = seq_param->temp.max_inc_qp;
        int max_dec_qp = seq_param->temp.max_dec_qp;

        do_i_bit_refer_pre_period(seq_param, pic_param);
        if (RC_IS_DEFLICKER_IP())
        {
            if (pic_param->init_out.pic_qp - rc_buf->pre_qp > max_inc_qp)
            {
                pic_param->init_out.pic_qp = rc_buf->pre_qp + max_inc_qp;
            }
            else if (rc_buf->pre_qp - pic_param->init_out.pic_qp > max_dec_qp)
            {
                pic_param->init_out.pic_qp = rc_buf->pre_qp - max_dec_qp;
            }
        }
        else
        {
            if (rc_buf->qp_trend_limit > 0)
            {
                max_inc_qp = 1;
            }
            else if (rc_buf->qp_trend_limit < 0)
            {
                max_dec_qp = 1;
            }
            RC_LOG_FUNC(seq_param, RC_LOG_PIC, "trend_limit:%d max_dqp:-%d,+%d ", rc_buf->qp_trend_limit, max_dec_qp, max_inc_qp);
            if ((frame_lv_advance_param->advance_options & RC_ADV_OPTION_BIT_TOLERANCE_RESVD) && seq_param->seq.gop_param.intra_period > 6
                && SWFINT(rc_buf->bit_clip.period_inter_frame_left) <= 2)
            {
                max_inc_qp = 1;
            }
            if (pic_param->init_out.pic_qp - rc_buf->pre_qp > max_inc_qp)
            {
                pic_param->init_out.pic_qp = rc_buf->pre_qp + max_inc_qp;
            }
            else if (rc_buf->pre_qp - pic_param->init_out.pic_qp > max_dec_qp)
            {
                pic_param->init_out.pic_qp = rc_buf->pre_qp - max_dec_qp;
            }
            if (is_intra)
            {
                rc_buf->qp_trend_limit = 0;
            }
            else if (pic_param->init_out.pic_qp - rc_buf->pre_qp > 1)
            {
                rc_buf->qp_trend_limit = -1;
            }
            else if (rc_buf->pre_qp - pic_param->init_out.pic_qp > 1)
            {
                rc_buf->qp_trend_limit = 1;
            }
            else
            {
                rc_buf->qp_trend_limit = 0;
            }
            RC_LOG(seq_param, RC_LOG_PIC, "->qp=%d pre_qp=%d trend_limit:%d\n", pic_param->init_out.pic_qp, rc_buf->pre_qp, rc_buf->qp_trend_limit);
        }
        if (is_intra)
        {
            int ip_qp_delta = frame_lv_advance_param->ip_qp_delta_ada_enable ? seq_param->temp.pic_adapt_param.ip_qp_delta_ada
                                                                             : frame_lv_advance_param->ip_qp_delta;

            if (ip_qp_delta
                && !((seq_param->temp.seq_pos_param.curr_intraperiod_pos == RC_INTRAPERIOD_0
                      || seq_param->temp.seq_pos_param.curr_intraperiod_pos == RC_INTRAPERIOD_1)
                     && seq_param->temp.seq_pos_param.curr_idx_in_intraperiod == 0))
            {
                int i_deltaqp       = rc_buf->pre_qp - pic_param->init_out.pic_qp;
                int i_deltaqp_diff  = ip_qp_delta - i_deltaqp;
                int ip_qp_delta_abs = fw_util_abs(ip_qp_delta);

                pic_param->init_out.pic_qp -= fw_util_min_max(-ip_qp_delta_abs, ip_qp_delta_abs, i_deltaqp_diff);
                RC_LOG_FUNC(seq_param, RC_LOG_PIC, "pre_qp=%d, i_deltaqp=%d, i_deltaqp_diff:%d -> qp=%d \n", rc_buf->pre_qp, i_deltaqp, i_deltaqp_diff,
                            pic_param->init_out.pic_qp);
            }
        }
        if (pic_param->init_in.qp_offset)
        {
            pic_param->init_out.pic_qp += pic_param->init_in.qp_offset;
            RC_LOG_FUNC(seq_param, RC_LOG_PIC, "qp_offset:%d -> qp=%d \n", pic_param->init_in.qp_offset, pic_param->init_out.pic_qp);
        }
    }

    if (seq_param->temp.luma_scene_model.luma_scene_chg_flag)
    {
        RC_LOG_FUNC(seq_param, RC_LOG_PIC, "[%u] luma_scene_chg: org qp=%d pic_target_bit=%d\n", seq_param->temp.seq_pos_param.frame_num,
                    pic_param->init_out.pic_qp, pic_bit);
        pic_param->init_out.pic_qp -= frame_lv_advance_param->luma_scene_chg_dqp;
        pic_bit_clip = -1;
    }

    chk_bit_clip                   = 0;
    r_model_group->model_qp_offset = 0;
    if (pic_param->init_out.pic_qp != org_qp)
    {
        if (frame_lv_param->rc_mode == CBR && pic_param->init_out.pic_qp == pic_min_qp)
        {
            r_model_group->model_qp_offset = pic_min_qp - org_qp;
        }
        else
        {
            bpp          = rc_calc_bpp_from_qp(seq_param, r_model_group->curr_model, pic_param->init_out.pic_qp);
            pic_bit      = SWFINT(SWFMUL(bpp, SWFINIT(frame_seq->num_pixel_in_pic, 0)));
            chk_bit_clip = 1;
        }
        RC_LOG_FUNC(seq_param, RC_LOG_PIC, "model_qp_offset:%d-%d=%d \n", pic_param->init_out.pic_qp, org_qp, r_model_group->model_qp_offset);
    }

    if (is_intra && seq_param->temp.seq_pos_param.curr_intraperiod_pos > RC_INTRAPERIOD_2 && seq_param->temp.reg_ven_rc_pic_grad_ex < 0x1000
        && rc_buf->pre_intra_Gmb < 0x1000)
    {
        int refined_qp = pic_param->init_out.pic_qp;
        int diff_Gmb   = seq_param->temp.reg_ven_rc_pic_grad_ex - rc_buf->pre_intra_Gmb;
        int grad_thd   = SWFINT(SWFMUL(SWFINIT(rc_buf->pre_intra_Gmb, 0), SWFINIT(3, -3)));

        diff_Gmb = diff_Gmb < 0 ? -diff_Gmb : diff_Gmb;
        if (diff_Gmb < grad_thd)
        {
            if (rc_buf->pre_intra_bits < pic_bit >> 1)
            {
                refined_qp++;
            }
            else if (rc_buf->pre_intra_bits > pic_bit << 1)
            {
                refined_qp--;
            }
        }
        if (refined_qp != pic_param->init_out.pic_qp)
        {
            bpp          = rc_calc_bpp_from_qp(seq_param, r_model_group->curr_model, refined_qp);
            pic_bit      = SWFINT(SWFMUL(bpp, SWFINIT(frame_seq->num_pixel_in_pic, 0)));
            chk_bit_clip = 1;
        }
    }
    rc_buf->pre_intra_Gmb = seq_param->temp.reg_ven_rc_pic_grad_ex;

    max_size_bit = is_intra ? frame_lv_advance_param->max_i_size_bit : frame_lv_advance_param->max_p_size_bit;
    if (frame_lv_advance_param->max_frame_size_bit)
    {
        max_size_bit = max_size_bit ? fw_util_min(frame_lv_advance_param->max_frame_size_bit, max_size_bit) : frame_lv_advance_param->max_frame_size_bit;
    }
    if (max_size_bit)
    {
        pic_bit_clip = fw_util_min(max_size_bit, pic_bit_clip);
    }
    if ((max_size_bit || chk_bit_clip) && pic_bit_clip > 0 && pic_bit > pic_bit_clip)
    {
        RC_LOG_FUNC(seq_param, RC_LOG_PIC_END, "pic_bit final clip %d => %d\n", pic_bit, pic_bit_clip);
        pic_bit = pic_bit_clip;
        if (max_size_bit)
        {
            pic_param->init_out.pic_qp = calc_pic_qp(seq_param, &pic_bit, &org_qp);
        }
    }
    pic_param->init_out.pic_qp = fw_util_min_max(pic_min_qp, pic_max_qp, pic_param->init_out.pic_qp);
    RC_LOG_FUNC(seq_param, RC_LOG_PIC, "check !org_gp pic_bit=%d, qp=%d, org_qp=%d(offset=%d)\n", pic_bit, pic_param->init_out.pic_qp, org_qp,
                r_model_group->model_qp_offset);

    if (is_intra && seq_param->temp.seq_pos_param.curr_intraperiod_pos > RC_INTRAPERIOD_0)
    {
        s64 period_bits;
        s64 period_tolerance;
        int bits_left_offset    = 0;
        int rc_stable_tolerance = frame_lv_param->bit_tolerance;

        if (frame_lv_param->rc_mode == CVBR)
        {
            period_tolerance = SWFINT(SWFDIV(SWFMUL(rc_buf->bit_clip.scope_bit_left, SWFSUB(SWFINIT(100, 0), rc_buf->min_still_percent)), SWFINIT(100, 0)));
            period_bits      = SWFINT(SWFDIV(SWFMUL(rc_buf->bit_clip.scope_bit_left, rc_buf->min_still_percent), SWFINIT(100, 0)));
        }
        else
        {
            period_tolerance = 0;
            period_bits      = SWFINT(rc_buf->bit_clip.scope_bit_left);
            if (frame_lv_param->rc_mode != CBR && pre_scope_bit_left >= 0)
            {
                bits_left_offset = (100 - frame_lv_param->avbr_param.change_pos) * period_bits / 100;
            }
        }
        rc_stable_tolerance = rc_stable_tolerance + (frame_seq->pre_period_md_info >> 2) + ((frame_seq->pre_period_md_info + rc_stable_tolerance + 1) >> 1);
        if (rc_stable_tolerance < 15)
        {
            rc_stable_tolerance = 15;
        }
        if (rc_stable_tolerance > 30)
        {
            rc_stable_tolerance = 30;
        }
        rc_stable_tolerance = fw_util_min_64b(period_tolerance + rc_stable_tolerance * period_bits / 100, RC_S32_MAX);
        pre_scope_bit_left -= bits_left_offset;
        if (!(frame_lv_param->rc_mode == AVBR && frame_lv_param->avbr_param.avbr_bitrate_mode == AVBR_UNCONSTRAINED_BITRATE_MODE))
        {
            pre_scope_bit_left = fw_util_abs(pre_scope_bit_left);
        }
        seq_param->temp.rc_unstable_flag = pre_scope_bit_left > rc_stable_tolerance;
        RC_LOG_FUNC(seq_param, RC_LOG_PIC,
                    "pre_scope_bit_left=%d, bits_off=%d, rc_stable_tolerance=%d, period_bits=%lld min_still_percent=%s period_stable_tolerance=%lld\n",
                    pre_scope_bit_left, bits_left_offset, rc_stable_tolerance, period_bits, SZ_FLOAT(rc_buf->min_still_percent, 0), period_tolerance);
    }

    pic_param->init_out.ifbc_lv0_flag      = seq_param->temp.rc_unstable_flag;
    pic_param->init_out.ifbc_lv0_buf_level = rc_buf->buf_level;
    pic_param->init_out.ifbc_lv0_buf_size  = rc_buf->buf_size;
    is_bumpy                               = 0;
    if (!(pic_param->init_in.frame_type == 1 || pic_param->init_in.frame_type == 2) && frame_seq->pre_frame_type != 2
        && seq_param->temp.seq_pos_param.curr_idx_in_intraperiod != 1)
    {
        is_bumpy = get_and_update_bits_bumpy_model_status(seq_param, seq_param->temp.md_percent_info.md_percentage, iQP_model->curr_gradient_cond,
                                                          pic_param->init_out.pic_qp);
    }
    if (is_bumpy)
    {
        pic_param->init_out.ifbc_lv0_buf_size  = 0;
        pic_param->init_out.ifbc_lv0_buf_level = 0;
    }
    else if (frame_lv_param->rc_mode == AVBR && frame_lv_param->avbr_param.avbr_bitrate_mode == AVBR_UNCONSTRAINED_BITRATE_MODE)
    {
        pic_param->init_out.ifbc_lv0_buf_level = rc_buf->buf_level / 5;
        pic_param->init_out.ifbc_lv0_buf_size  = rc_buf->buf_size / 5;
    }
    if (seq_param->temp.luma_scene_model.luma_scene_chg_flag)
    {
        pic_param->init_out.ifbc_lv0_flag = 1;
    }
    if (!is_intra && seq_param->temp.seq_pos_param.curr_intraperiod_pos && seq_param->temp.md_percent_info.md_percentage <= 100
        && seq_param->temp.md_percent_info.md_percentage > frame_lv_advance_param->ifbc_ada_motion_thr)
    {
        pic_param->init_out.ifbc_lv0_flag = 1;
    }
    if (pic_param->init_out.ifbc_lv0_flag == 1
        && (seq_param->temp.seq_pos_param.curr_intraperiod_pos || seq_param->temp.seq_pos_param.curr_idx_in_intraperiod)
        && (FGT(SWFINIT(232, -8), rc_buf->buffer_weight) || seq_param->temp.luma_scene_model.luma_scene_chg_flag))
    {
        pic_param->init_out.ifbc_lv0_buf_size  = fw_util_min(pic_bit * (is_intra ? 2 : 6), rc_buf->buf_size);
        pic_param->init_out.ifbc_lv0_buf_level = pic_param->init_out.ifbc_lv0_buf_size >> 1;
    }
    if (max_size_bit
        && (!r_model_group->intra_model.model_stable || seq_param->temp.rc_unstable_flag == 1 || pic_bit >= max_size_bit * 8 / 10))
    {
        pic_param->init_out.ifbc_lv0_flag      = 1;
        pic_param->init_out.ifbc_lv0_buf_size  = fw_util_min(max_size_bit / 10, pic_param->init_out.ifbc_lv0_buf_size);
        pic_param->init_out.ifbc_lv0_buf_level = pic_param->init_out.ifbc_lv0_buf_size >> 1;
    }
    if (check_large_roi_area(seq_param, pic_param) || pic_param->init_in.frame_type == 2)
    {
        pic_param->init_out.ifbc_lv0_flag = 1;
    }
    RC_LOG_FUNC(seq_param, RC_LOG_PIC, "ifbc_lv0_flag=(%d,%d)%d, rc_unstable_=%d opt=%d ifbc_ada_motion_thr=%d, frame_type=%d\n",
                pic_param->init_out.ifbc_lv0_buf_size, pic_param->init_out.ifbc_lv0_buf_level, pic_param->init_out.ifbc_lv0_flag,
                seq_param->temp.rc_unstable_flag, frame_lv_advance_param->advance_options, frame_lv_advance_param->ifbc_ada_motion_thr,
                frame_seq->cur_frame_type);

    frame_seq->cur_alloc_pic_bits = pic_bit;
    if (frame_lv_param->rc_mode != CBR || iQP_model->curr_gradient_cond)
    {
        frame_seq->lambda_factor_offset = 0;
    }
    pic_param->init_out.pic_target_bit = pic_bit;
    RC_LOG_FUNC(seq_param, RC_LOG_PIC, "final pic_bit=%d, qp=%d, lambda_cal_alg=%d\n", pic_bit, pic_param->init_out.pic_qp,
                rdq_model_group->cur_lambda_cal_alg);
    seq_param->temp.para_changed = 0;
    if (is_intra)
    {
        frame_seq->para_changed_in_period         = 0;
        pic_param->init_out.allow_hw_deflicker_flag = rc_get_allow_hw_deflicker_flag(seq_param);
        frame_seq->period_md_percentage           = SWFINIT(0, 0);
    }
    if (seq_param->temp.md_percent_info.md_percentage > 80)
    {
        seq_param->temp.seq_pos_param.alpha_blend_indicate_pos = 1;
    }
    else if (seq_param->temp.seq_pos_param.alpha_blend_indicate_pos < 2 * seq_param->seq.gop_param.intra_period)
    {
        seq_param->temp.seq_pos_param.alpha_blend_indicate_pos++;
    }
    rc_buf->pre_qp                  = pic_param->init_out.pic_qp;
    r_model_group->curr_qp          = SWFINIT(pic_param->init_out.pic_qp, 0);
    r_model_group->qp_lambda_offset = pic_param->init_out.pic_qp - org_qp;
    seq_param->temp.rc_state |= RC_STATE_PIC_INITED;
    if (frame_lv_param->rc_mode == UBR)
    {
        get_user_rc_setting(seq_param, is_intra, &pic_param->init_in, &pic_param->init_out);
    }

    return 0;
}

void update_lambda_factor(seq_param_t *seq_param, int enc_pic_bits)
{
    frame_seq_param_t *       frame_seq              = &seq_param->temp.frame_seq_param;
    frame_lv_advance_param_t *frame_lv_advance_param = &seq_param->seq.frame_lv_advance_param;
    rc_buf_model_t *          rc_buf                 = &seq_param->temp.rc_buf_model;
    bits_deviate_model_t *    bits_deviate_model     = &seq_param->temp.bits_deviate_model;
    int                       bit_diff_thres;
    int                       lambda_factor;
    int                       penalty_factor = 0;

    if (seq_param->temp.iQP_model.curr_gradient_cond)
    {
        frame_seq->lambda_factor_offset = 0;
        reset_bits_deviate_model(seq_param);
    }
    else if (!seq_param->temp.r_model_group.curr_model->model_stable)
    {
        bits_deviate_model->model_unstable_cnt++;
        if (bits_deviate_model->model_unstable_cnt > 2)
        {
            reset_bits_deviate_model(seq_param);
        }
        RC_LOG_FUNC(seq_param, RC_LOG_PIC, "");
    }
    else
    {
        bits_deviate_model->model_unstable_cnt = 0;
        RC_LOG_FUNC(seq_param, RC_LOG_PIC, "");
        lambda_factor = frame_seq->lambda_factor_offset;
        if (lambda_factor == 0)
        {
            if (rc_buf->real_buf_level < 0
                && (rc_buf->pre_qp == frame_lv_advance_param->min_qp || -rc_buf->real_buf_level > (rc_buf->buf_size - rc_buf->init_level) / 2))
            {
                FLOAT_T weight = SWFDIV(SWFINIT(fw_util_min_64b(((s64)rc_buf->real_buf_level * 10 - rc_buf->init_level) * 2 - rc_buf->buf_size, RC_S32_MAX), 0),
                                        SWFINIT(rc_buf->init_level - rc_buf->buf_size, 0));

                penalty_factor = rc_buf->underflow_num * 5 / seq_param->seq.gop_param.intra_period + 2;
                frame_seq->lambda_factor_offset = SWFINT(SWFMUL(weight, SWFINIT(10, 0))) + penalty_factor * 5;
            }
        }
        else
        {
            lambda_factor  = seq_param->seq.enc_advance_param.lambda_factor_p - lambda_factor;
            bit_diff_thres = frame_seq->cur_alloc_pic_bits * 3 / 10;
            if (frame_seq->cur_alloc_pic_bits > enc_pic_bits)
            {
                if (frame_seq->cur_alloc_pic_bits > enc_pic_bits + bit_diff_thres)
                {
                    if (bits_deviate_model->bits_deviate_cnt >= 0)
                    {
                        bits_deviate_model->bits_deviate_cnt++;
                        bits_deviate_model->alloc_bits += frame_seq->cur_alloc_pic_bits;
                        bits_deviate_model->enc_bits += enc_pic_bits;
                    }
                    else
                    {
                        bits_deviate_model->bits_deviate_cnt = 0;
                    }
                }
            }
            else if (frame_seq->cur_alloc_pic_bits < enc_pic_bits)
            {
                if (frame_seq->cur_alloc_pic_bits < enc_pic_bits - bit_diff_thres)
                {
                    if (bits_deviate_model->bits_deviate_cnt <= 0)
                    {
                        bits_deviate_model->bits_deviate_cnt--;
                        bits_deviate_model->alloc_bits += frame_seq->cur_alloc_pic_bits;
                        bits_deviate_model->enc_bits += enc_pic_bits;
                    }
                    else
                    {
                        bits_deviate_model->bits_deviate_cnt = 0;
                    }
                }
            }
            RC_LOG(seq_param, RC_LOG_PIC, "(%d,%d,%d,%d)", bits_deviate_model->bits_deviate_cnt, bits_deviate_model->alloc_bits,
                   bits_deviate_model->enc_bits, bits_deviate_model->model_unstable_cnt);
            if (bits_deviate_model->bits_deviate_cnt > 2 || bits_deviate_model->bits_deviate_cnt < -2)
            {
                if (frame_seq->lambda_factor_offset == 0)
                {
                    lambda_factor = lambda_factor * bits_deviate_model->enc_bits / bits_deviate_model->alloc_bits;
                }
                else
                {
                    lambda_factor -= bits_deviate_model->bits_deviate_cnt / 3 * 10;
                }
                frame_seq->lambda_factor_offset      = seq_param->seq.enc_advance_param.lambda_factor_p - lambda_factor;
                bits_deviate_model->bits_deviate_cnt = 0;
                bits_deviate_model->alloc_bits       = 0;
                bits_deviate_model->enc_bits         = 0;
            }
            else if (bits_deviate_model->bits_deviate_cnt == 0)
            {
                bits_deviate_model->alloc_bits = 0;
                bits_deviate_model->enc_bits   = 0;
            }
        }
    }
    RC_LOG(seq_param, RC_LOG_PIC, "lambda_factor_offset=%d penalty=%d\n", frame_seq->lambda_factor_offset, penalty_factor);
}

int ss_rc_pic_end(seq_param_t *seq_param, pic_param_t *pic_param)
{
    FLOAT_T            avg_qp;
    r_model_group_t *  r_model_group;
    frame_seq_param_t *frame_seq;
    rc_buf_model_t *   rc_buf;
    int                codec_type;
    FLOAT_T            dpp;
    FLOAT_T            bpp;
    FLOAT_T            skip_rate;
    int                ret = 0;
    int                is_intra;
    int                block_num;
    int                block_width_shift;
    int                avg_qp_int;
    int                avg_qp_precision;
    void *             p_rc_fw_frame_dump = pic_param->end_in.p_rc_fw_frame_dump;
    int                acc_gmb            = pic_param->end_in.acc_gmb;

    CHECK_SEQ_PARAM_NULL();

    r_model_group = &seq_param->temp.r_model_group;
    frame_seq     = &seq_param->temp.frame_seq_param;
    rc_buf        = &seq_param->temp.rc_buf_model;
    codec_type    = seq_param->temp.codec_type;

    seq_param->temp.reg_ven_rc_pic_grad_ex =
        ss_rc_cal_pic_grad(seq_param->seq.enc_param.pic_width, seq_param->seq.enc_param.pic_height, codec_type, acc_gmb);
    if (seq_param->seq.frame_lv_param.rc_mode == FIXQP)
    {
        return 0;
    }
    CHECK_RC_STATE(RC_STATE_RC_INITED | RC_STATE_SEQ_INITED | RC_STATE_PIC_INITED);

    avg_qp_int = ss_rc_cal_pic_avg_qp(seq_param->seq.enc_param.pic_width, seq_param->seq.enc_param.pic_height, codec_type, pic_param->end_in.acc_qp,
                                      &avg_qp_precision);
    CHECK_RANGE(avg_qp_precision, 0, 8);
    CHECK_RANGE(avg_qp_int, 0, 51 << avg_qp_precision);
    CHECK_RET();

    is_intra = r_model_group->curr_model == &r_model_group->intra_model;
    avg_qp   = SWFINIT(avg_qp_int, -avg_qp_precision);
    if (avg_qp_precision)
    {
        avg_qp_int = (avg_qp_int + (1 << (avg_qp_precision - 1))) >> avg_qp_precision;
    }
    RC_LOG(seq_param, RC_LOG_RQ_MODEL, "\n    %-24s: ..... avg_qp=%s(%d) real_pic_bit=%d real_dist=%lld frm_skip_flag=%d skip=%d\n", __FUNCTION__,
           SZ_FLOAT(avg_qp, 0), avg_qp_int, pic_param->end_in.real_pic_bit, pic_param->end_in.real_dist, pic_param->end_in.frm_skip_flag,
           pic_param->end_in.skip_cnt);

    dpp = SWFDIV(FINIT_U64(pic_param->end_in.real_dist, 0), SWFINIT(frame_seq->num_pixel_in_pic, 0));
    bpp = SWFDIV(SWFINIT(pic_param->end_in.real_pic_bit, 0), SWFINIT(frame_seq->num_pixel_in_pic, 0));
    if (!pic_param->end_in.frm_skip_flag)
    {
        block_width_shift = 0;
        if (codec_type == HOST_CODEC_HEVC)
        {
            block_width_shift = 3;
        }
        else if (codec_type == HOST_CODEC_AVC)
        {
            block_width_shift = 4;
        }
        else
        {
            CamOsPrintf(">>>> %s unknow codec type\n", __func__);
        }
        block_num = (((seq_param->seq.enc_param.pic_width - 1) >> block_width_shift) + 1)
                    * (((seq_param->seq.enc_param.pic_height - 1) >> block_width_shift) + 1);
        skip_rate = SWFDIV(SWFINIT(pic_param->end_in.skip_cnt, 0), SWFINIT(block_num, 0));
        update_rc_models(seq_param, bpp, dpp, avg_qp, seq_param->temp.reg_ven_rc_pic_grad_ex, skip_rate);
    }
    update_rc_buf(seq_param, pic_param->end_in.real_pic_bit, &pic_param->end_out.filter_bytes_size);
    if (seq_param->seq.frame_lv_param.rc_mode == CBR && r_model_group->curr_model != &r_model_group->intra_model && !frame_seq->cur_frame_type)
    {
        update_lambda_factor(seq_param, pic_param->end_in.real_pic_bit);
    }
    if (is_intra && r_model_group->intra_model.model_stable)
    {
        update_deflicker_i_r_model_stable_flag(seq_param, pic_param);
    }
    if (frame_seq->cur_frame_type == 1)
    {
        rc_buf->bit_clip.scope_i_bits = pic_param->end_in.real_pic_bit;
    }
    else
    {
        rc_buf->bit_clip.scope_p_bits = pic_param->end_in.real_pic_bit;
    }
    update_rc_clip(seq_param, pic_param->end_in.real_pic_bit);
    if (frame_seq->cur_frame_type == 1)
    {
        rc_buf->pre_intra_bits = pic_param->end_in.real_pic_bit;
    }
    if (seq_param->seq.frame_lv_param.rc_mode == CVBR)
    {
        ss_rc_cvbr_pic_end(seq_param, pic_param);
    }
    update_bits_bumpy_model(seq_param, pic_param->end_in.real_pic_bit);
    update_luma_scene_model(seq_param, is_intra, p_rc_fw_frame_dump);
    seq_param->temp.seq_pos_param.frame_num++;
    RC_LOG(seq_param, RC_LOG_RQ_MODEL, "[%d] pic end\n", seq_param->temp.seq_pos_param.frame_num - 1);
    seq_param->temp.rc_state &= ~RC_STATE_PIC_INITED;

    return 0;
}

u32 ss_rc_calc_fixPt_lambda_from_qp(seq_param_t *seq_param, int is_intra, int qp, int *p_lambda_precision_bits, int low_precision)
{
    int       codec_type;
    const int default_lambda_factor_i[3] = {42, 52, 25};
    const int default_lambda_factor_p[3] = {72, 84, 60};
    int       factor;

    is_intra                 = is_intra == 1;
    *p_lambda_precision_bits = 10;
    if (!seq_param)
    {
        return -1;
    }
    codec_type = seq_param->temp.codec_type;
    if (use_lambda_from_model(seq_param, is_intra))
    {
        return SWFINT(rc_get_lambda(seq_param, SWFINIT(qp, 0), *p_lambda_precision_bits, low_precision));
    }
    if (is_intra)
    {
        factor = seq_param->seq.enc_advance_param.lambda_factor_i;
        if (!factor)
        {
            factor = default_lambda_factor_i[codec_type];
        }
    }
    else
    {
        factor = seq_param->seq.enc_advance_param.lambda_factor_p;
        if (!factor)
        {
            factor = default_lambda_factor_p[codec_type];
        }
    }
    factor = fw_util_min_max(1, 100, factor - seq_param->temp.frame_seq_param.lambda_factor_offset);

    return lambda_pow2_lut_10bit[qp] * factor / 100;
}

#define FLOAT_ROUND_FIX(x) SWFADD(x, SWFINIT(0, -1))
#define FLOAT_ROUND(x)     SWFADD(x, SWFINIT(1, -1))

int ss_rc_get_hevc_lambda_setting(seq_param_t *seq_param, int frame_type, int qp, int chromaWeight_percent, int chroma_qp_offset, ven_lambda_t *lambda_param)
{
    const int SHIFT_QP = 12;
    int       ret      = 0;
    FLOAT_T   dLambda;
    FLOAT_T   weight;
    FLOAT_T   lambdaArray[2];
    FLOAT_T   lambda_recip[2];
    u32       uiLambda;
    int       sqrtLambda;
    u32       uLambda;
    int       qpcb;
    FLOAT_T   chromaWeight_factor;
    int       slice_lambda_shift;
    int       lambda_recip_shift;
    int       shift;
    int       lambda_bits;
    int       lambda_uv;

    CHECK_SEQ_PARAM_NULL();
    CHECK_RANGE(frame_type, 0, 2);
    CHECK_RANGE(qp, 0, 51);
    CHECK_RANGE(chromaWeight_percent, 0, 400);
    CHECK_RANGE(chroma_qp_offset, -12, 12);
    CHECK_RET();

    weight              = SWFINIT(1, 0);
    uiLambda            = ss_rc_calc_fixPt_lambda_from_qp(seq_param, frame_type, qp, &lambda_bits, 0);
    dLambda             = SWFDIV(SWFINIT(uiLambda, 0), SWFINIT(1, lambda_bits));
    chromaWeight_factor = SWFDIV(SWFINIT(13, 0), SWFINIT(10, 0));
    slice_lambda_shift  = 6 - qp / SHIFT_QP;
    lambda_recip_shift  = 15 + qp / SHIFT_QP;
    if (chromaWeight_percent > 0)
    {
        chromaWeight_factor = SWFMUL(chromaWeight_factor, SWFDIV(SWFINIT(chromaWeight_percent, 0), SWFINIT(100, 0)));
        qpcb                = qp + chroma_qp_offset;
        qpcb                = qpcb < 0 ? 0 : qpcb;
        qpcb                = g_aucChromaScale[qpcb > 57 ? 57 : qpcb];
        weight              = SWFMUL(SWFPOW2_wPrecision(SWFDIV(SWFINIT(qp - qpcb, 0), SWFINIT(3, 0)), 5), chromaWeight_factor);
    }
    lambdaArray[0]  = dLambda;
    lambdaArray[1]  = SWFDIV(dLambda, weight);
    lambda_recip[0] = FLOAT_ROUND(SWFDIV(SWFINIT(1, lambda_recip_shift), lambdaArray[0]));
    lambda_recip[1] = FLOAT_ROUND(SWFDIV(SWFINIT(1, lambda_recip_shift), lambdaArray[1]));
    lambdaArray[0]  = FLOAT_ROUND_FIX(SWFMUL(lambdaArray[0], SWFINIT(1, slice_lambda_shift)));
    lambdaArray[1]  = FLOAT_ROUND_FIX(SWFMUL(lambdaArray[1], SWFINIT(1, slice_lambda_shift)));
    shift           = lambda_bits - slice_lambda_shift;
    uLambda         = (uiLambda + (1 << (shift - 1))) >> shift;
    uLambda         = uLambda > 0xffff ? 0xffff : uLambda;
    lambda_uv       = RC_CLIP3(0, 0xffff, SWFINT(lambdaArray[1]));
    weight          = FLOAT_ROUND_FIX(SWFMUL(weight, SWFINIT(1, 10)));

    lambda_param->chroma_weight            = RC_CLIP3(0, 0xffff, SWFINT(weight));
    sqrtLambda                             = SWFINT(FLOAT_ROUND(SWFMUL(SWFSQRT(dLambda), SWFINIT(1, slice_lambda_shift))));
    lambda_param->fastrdo_lambda           = uLambda << 1;
    lambda_param->fastrdo_lambda_shift     = slice_lambda_shift;
    lambda_param->fullrdo_lambda           = uLambda;
    lambda_param->fullrdo_lambda_shift     = slice_lambda_shift;
    lambda_param->me_lambda                = sqrtLambda;
    lambda_param->me_lambda_shift          = slice_lambda_shift;
    lambda_param->sao_lambda_y             = uLambda;
    lambda_param->sao_lambda_uv            = lambda_uv;
    lambda_param->sao_lambda_shift         = slice_lambda_shift;
    lambda_param->sao_lambda_recip_y       = RC_CLIP3(0, 0xffff, SWFINT(lambda_recip[0]));
    lambda_param->sao_lambda_recip_uv      = RC_CLIP3(0, 0xffff, SWFINT(lambda_recip[1]));
    lambda_param->sao_lambda_recip_shift   = lambda_recip_shift;
    lambda_param->luma_weight              = 1024;
    lambda_param->chroma_lambda_shift      = 0;
    lambda_param->reg_ven_chroma_qp_offset = chroma_qp_offset;

    return 0;
}

int ss_rc_get_avc_lambda_setting(seq_param_t *seq_param, int frame_type, int qp, int chromaWeight_percent, int chroma_qp_offset, ven_lambda_t *lambda_param)
{
    int     uLambda;
    u16     lambda_mdfp;
    u16     lambda_me;
    int     slice_lambda_shift;
    FLOAT_T lambda_md;
    int     lambda_bits;
    int     qpcb;
    int     shift;
    FLOAT_T chroma_weight;
    FLOAT_T chromaWeight_factor;
    int     ret = 0;

    CHECK_SEQ_PARAM_NULL();
    CHECK_RANGE(frame_type, 0, 2);
    CHECK_RANGE(qp, 0, 51);
    CHECK_RANGE(chromaWeight_percent, 0, 400);
    CHECK_RANGE(chroma_qp_offset, -12, 12);
    CHECK_RET();

    chromaWeight_factor = SWFINIT(1, 0);
    chroma_weight       = SWFINIT(1, 0);
    uLambda             = ss_rc_calc_fixPt_lambda_from_qp(seq_param, frame_type, qp, &lambda_bits, 0);
    if (chromaWeight_percent > 0)
    {
        chromaWeight_factor = SWFMUL(chromaWeight_factor, SWFDIV(SWFINIT(chromaWeight_percent, 0), SWFINIT(100, 0)));
        qpcb                = qp + chroma_qp_offset;
        qpcb                = qpcb < 0 ? 0 : qpcb;
        qpcb                = g_aucChromaScale[qpcb > 51 ? 51 : qpcb];
        chroma_weight       = SWFMUL(SWFPOW2_wPrecision(SWFDIV(SWFINIT(qp - qpcb, 0), SWFINIT(3, 0)), 5), chromaWeight_factor);
    }
    uLambda            = (uLambda * 95 + 50) / 100;
    lambda_md          = SWFDIV(SWFINIT(uLambda, 0), SWFINIT(1, lambda_bits));
    slice_lambda_shift = 7 - (qp * 43 >> 9);
    shift              = lambda_bits - slice_lambda_shift;
    lambda_mdfp        = (uLambda + (1 << (shift - 1))) >> shift;
    lambda_me          = SWFINT(FLOAT_ROUND(SWFMUL(SWFINIT(1, slice_lambda_shift), SWFSQRT(lambda_md))));

    CamOsMemset(lambda_param, 0, sizeof(ven_lambda_t));
    lambda_param->luma_weight              = 1024;
    lambda_param->fastrdo_lambda           = lambda_mdfp;
    lambda_param->fastrdo_lambda_shift     = slice_lambda_shift;
    lambda_param->fullrdo_lambda           = lambda_mdfp;
    lambda_param->fullrdo_lambda_shift     = slice_lambda_shift;
    lambda_param->me_lambda                = lambda_me;
    lambda_param->me_lambda_shift          = slice_lambda_shift;
    lambda_param->chroma_weight            = SWFINT(SWFMUL(SWFINIT(1, 10), chroma_weight));
    lambda_param->reg_ven_chroma_qp_offset = chroma_qp_offset;
    lambda_param->chroma_lambda_shift      = 6;

    return 0;
}

int ss_rc_get_av1_lambda_setting(seq_param_t *seq_param, int frame_type, int qp, int chromaWeight_percent, ven_lambda_t *lambda_param)
{
    FLOAT_T dLambda;
    FLOAT_T weight;
    int     weight_fixpt;
    int     uiLambda;
    int     sqrtLambda;
    int     uLambda;
    FLOAT_T chromaWeight_factor;
    int     slice_lambda_shift;
    int     shift;
    int     lambda_bits;
    int     ret = 0;

    CHECK_SEQ_PARAM_NULL();
    CHECK_RANGE(frame_type, 0, 2);
    CHECK_RANGE(qp, 0, 51);
    CHECK_RANGE(chromaWeight_percent, 0, 400);
    CHECK_RET();

    weight              = SWFINIT(1, 0);
    uiLambda            = ss_rc_calc_fixPt_lambda_from_qp(seq_param, frame_type, qp, &lambda_bits, 0);
    dLambda             = SWFDIV(SWFINIT(uiLambda, 0), SWFINIT(1, lambda_bits));
    chromaWeight_factor = SWFDIV(SWFINIT(13, 0), SWFINIT(10, 0));
    slice_lambda_shift  = 6 - qp / 12;
    if (chromaWeight_percent > 0)
    {
        weight = SWFMUL(chromaWeight_factor, SWFDIV(SWFINIT(chromaWeight_percent, 0), SWFINIT(100, 0)));
    }
    weight       = FLOAT_ROUND_FIX(SWFMUL(weight, SWFINIT(1, 10)));
    weight_fixpt = RC_CLIP3(0, 0xffff, SWFINT(weight));
    sqrtLambda   = SWFINT(FLOAT_ROUND(SWFMUL(SWFSQRT(dLambda), SWFINIT(1, slice_lambda_shift))));
    shift        = lambda_bits - slice_lambda_shift;
    uLambda      = (uiLambda + (1 << (shift - 1))) >> shift;
    uLambda      = RC_CLIP3(0, 0xffff, uLambda);

    CamOsMemset(lambda_param, 0, sizeof(ven_lambda_t));
    lambda_param->fastrdo_lambda       = uLambda;
    lambda_param->fastrdo_lambda_shift = slice_lambda_shift;
    lambda_param->fullrdo_lambda       = uLambda;
    lambda_param->fullrdo_lambda_shift = slice_lambda_shift;
    lambda_param->me_lambda            = sqrtLambda;
    lambda_param->me_lambda_shift      = slice_lambda_shift;
    lambda_param->luma_weight          = 1024;
    lambda_param->chroma_weight        = weight_fixpt;
    lambda_param->chroma_lambda_shift  = 0;

    return 0;
}

int ss_rc_get_bpp_lut(seq_param_t *seq_param, int frame_type, int pic_qp, int ctu_pic_min_qp, int ctu_pic_max_qp, u16 *bpp_LUT, u8 *bpp_shift)
{
    u32     bpp_32b;
    int     min_qp;
    int     max_qp;
    int     i;
    int     qp;
    int     shift;
    int     msb;
    FLOAT_T bpp;
    int     ret = 0;

    CHECK_SEQ_PARAM_NULL();
    CHECK_RC_STATE(RC_STATE_RC_INITED | RC_STATE_SEQ_INITED);
    CHECK_RANGE(frame_type, 0, 2);
    CHECK_RANGE(pic_qp, 0, 51);
    CHECK_RET();

    min_qp  = pic_qp - 15 > ctu_pic_min_qp ? pic_qp - 15 : ctu_pic_min_qp;
    max_qp  = pic_qp + 15 < ctu_pic_max_qp ? pic_qp + 15 : ctu_pic_max_qp;
    max_qp  = max_qp < min_qp ? min_qp : max_qp;
    bpp     = rc_calc_bpp_from_qp(seq_param, seq_param->temp.r_model_group.curr_model, min_qp);
    shift   = bpp.exp + 16;
    bpp_32b = shift >= 0 ? bpp.sig << shift : bpp.sig >> fw_util_abs(shift);
    msb     = bpp_32b >= 0x10000 ? fw_util_msb(16, bpp_32b >> 16) + 1 : 0;

    *bpp_shift = 16 - msb;
    for (qp = min_qp, i = 0; qp <= max_qp; qp++, i++)
    {
        bpp        = rc_calc_bpp_from_qp(seq_param, seq_param->temp.r_model_group.curr_model, qp);
        shift      = *bpp_shift + bpp.exp;
        bpp_LUT[i] = shift >= 0 ? bpp.sig << shift : bpp.sig >> fw_util_abs(shift);
    }
    if (max_qp - min_qp + 1 < 31)
    {
        bpp_LUT[max_qp - min_qp + 1] = 0;
    }

    return 0;
}

int ss_rc_get_lambda_lut(seq_param_t *seq_param, int frame_type, int pic_qp, int cu_inc_deltaQp, int cu_dec_deltaQp, u16 *lambda_LUT)
{
    int qp;
    int shift;
    int codec_type;
    u32 uLambda;
    int lambda_bits;
    int ret = 0;
    int min_qp;
    int max_qp;
    int rc_cu_pic_min_qp;
    int rc_cu_pic_max_qp;

    CHECK_SEQ_PARAM_NULL();
    codec_type       = seq_param->temp.codec_type;
    rc_cu_pic_min_qp = frame_type == 1 ? seq_param->seq.frame_lv_advance_param.min_i_qp : seq_param->seq.frame_lv_advance_param.min_qp;
    rc_cu_pic_max_qp = frame_type == 1 ? seq_param->seq.frame_lv_advance_param.max_i_qp : seq_param->seq.frame_lv_advance_param.max_qp;
    if (pic_qp + cu_inc_deltaQp > rc_cu_pic_max_qp)
    {
        cu_inc_deltaQp = rc_cu_pic_max_qp - pic_qp;
        cu_inc_deltaQp = cu_inc_deltaQp < 0 ? 0 : cu_inc_deltaQp;
    }
    if (pic_qp < cu_dec_deltaQp + rc_cu_pic_min_qp)
    {
        cu_dec_deltaQp = pic_qp - rc_cu_pic_min_qp;
        cu_dec_deltaQp = cu_dec_deltaQp < 0 ? 0 : cu_dec_deltaQp;
    }
    min_qp = pic_qp - cu_dec_deltaQp;
    max_qp = pic_qp + cu_inc_deltaQp;
    min_qp = min_qp < pic_qp - 15 ? pic_qp - 15 : min_qp;
    max_qp = max_qp > pic_qp + 15 ? pic_qp + 15 : max_qp;
    CHECK_RANGE(frame_type, 0, 2);
    CHECK_RANGE(min_qp, 0, 51);
    CHECK_RANGE(max_qp, 0, 51);
    CHECK_LESS(min_qp, max_qp);
    CHECK_RET();

    for (qp = 0; qp < 52; qp++)
    {
        uLambda = ss_rc_calc_fixPt_lambda_from_qp(seq_param, frame_type, qp, &lambda_bits, qp < min_qp || qp > max_qp);
        if (codec_type == HOST_CODEC_HEVC)
        {
            shift   = lambda_bits - (6 - qp / 12);
            uLambda = (uLambda + (1 << (shift - 1))) >> shift;
        }
        else if (codec_type == HOST_CODEC_AVC)
        {
            shift   = lambda_bits - (7 - (qp * 43 >> 9));
            uLambda = ((uLambda * 95 + 50) / 100 + (1 << (shift - 1))) >> shift;
        }
        else
        {
            shift   = lambda_bits - (6 - qp / 12);
            uLambda = (uLambda + (1 << (shift - 1))) >> shift;
        }
        lambda_LUT[qp] = uLambda > 0xffff ? 0xffff : uLambda;
    }

    return 0;
}

int ss_rc_get_pic_bits_from_qp(seq_param_t *seq_param, int qp)
{
    FLOAT_T bpp = rc_calc_bpp_from_qp(seq_param, seq_param->temp.r_model_group.curr_model, qp);

    return SWFINT(SWFMUL(bpp, SWFINIT(seq_param->temp.frame_seq_param.num_pixel_in_pic, 0)));
}
