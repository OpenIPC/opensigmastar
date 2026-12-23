#include "cam_os_wrapper.h"
#include "../../../../../drv/common/inc/drv_venc_sys.h"
#include "../../../common/inc/mhve_def.h"
#include "../inc/jpe_rc_util.h"
#include "../inc/jpe_enc_rc.h"

int g_bit_offset;

#define VEN_WRN(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level > 0)                                    \
            CamOsPrintf("[ven-w][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_INFO(fmt, args...)                                                             \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level > 2)                                    \
            CamOsPrintf("[ven-i][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

static int debug_get_decimal(FLOAT_T *t);
static int debug_get_integer(FLOAT_T *t);
static FLOAT_T calc_qp_from_bpp(rq_model_t *m, FLOAT_T bpp);
static inline FLOAT_T calc_bpp_from_qp(rq_model_t *m, FLOAT_T qp);
static inline void init_rq_model(rc_pic_t *rc);
static inline void alloc_gop_bit(rc_pic_t *rc);
static inline void update_rq_model(rq_model_t *model, FLOAT_T bpp, int qp);
static inline void init_rc_buf(rc_pic_t *rc, int xmit_bps, int buf_size_ms, int buf_lv);
void update_rc_buf(rc_pic_t *rc, int pic_bit, int *filler_bytes_size);
static int alloc_pic_bit(rc_pic_t *rc);
static inline int calc_pic_qp(rc_pic_t *rc, int pic_bit, int *org_qp);
void jpe_enc_rc_init(rc_pic_t *rc);
void jpe_enc_rc_seq_init(rc_pic_t *rc, seq_t *seq, int buf_lv, int change_rc_param);
void jpe_enc_rc_pic_init(rc_pic_t *rc, int *pic_qp, int *pic_target_bit);
void jpe_enc_rc_pic_end(rc_pic_t *rc, int avg_qp, int real_pic_bit, int *filler_bytes_size);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_OPS;

static int debug_get_decimal(FLOAT_T *t)
{
    int dec = FINT(FMUL(*t, FINIT(1000, 0))) % 1000;
    return (dec < 0) ? -dec : dec;
}

static int debug_get_integer(FLOAT_T *t)
{
    return FINT(FMUL(*t, FINIT(1000, 0))) / 1000;
}

static FLOAT_T calc_qp_from_bpp(rq_model_t *m, FLOAT_T bpp)
{
    FLOAT_T qp;

    qp = FADD(FMUL(m->a, FLOG2(bpp)), m->b);

    return qp;
}

static inline FLOAT_T calc_bpp_from_qp(rq_model_t *m, FLOAT_T qp)
{
    FLOAT_T bpp;

    bpp = FPOW2(FDIV(FSUB(qp, m->b), m->a));

    return bpp;
}

static inline void init_rq_model(rc_pic_t *rc)
{
    rc->intra_model.bpp = rc->avg_bpp;
    rc->intra_model.dqp = 0;
}

static inline void alloc_gop_bit(rc_pic_t *rc)
{
    rc->intra_model.bpp = rc->avg_bpp;
}

static inline void update_rq_model(rq_model_t *model, FLOAT_T bpp, int qp)
{
    FLOAT_T qp_est;
    FLOAT_T error;
    FLOAT_T log2r;
    FLOAT_T new_b;
    FLOAT_T gain;

    qp_est = calc_qp_from_bpp(model, bpp);

    error = FSUB(FINIT(qp, 0), qp_est);
    log2r = FLOG2(bpp);

    gain = FDIV(FINIT(0x4000, -16), FADD(FMUL(log2r, log2r), FINIT(1, 0)));

    model->a = FADD(model->a, FMUL(FMUL(gain, error), log2r));

    model->a = FMINMAX(FINIT(-4, 0), FINIT(-2, 0), model->a);

    new_b = FSUB(FINIT(qp, 0), FMUL(model->a, log2r));

    model->b = FADD(FMUL(FINIT(0x6000, -15), model->b), FMUL(FINIT(0x4000, -16), new_b));
    VEN_INFO("[%s] new a %d.%d new b %d.%d\n", __FUNCTION__, debug_get_integer(&model->a), debug_get_decimal(&model->a),
              debug_get_integer(&model->b), debug_get_decimal(&model->b));
}

static inline void init_rc_buf(rc_pic_t *rc, int xmit_bps, int buf_size_ms, int buf_lv)
{
    int init_buf_lv;

    rc->buf_size = buf_size_ms * (xmit_bps / 1000);
    init_buf_lv = buf_lv * 6 + 2;
    rc->init_level = (rc->buf_size / 100) * init_buf_lv;

    if (buf_lv < 6)
        rc->prevent_overflow_shift = 0;
    else if (buf_lv < 12)
        rc->prevent_overflow_shift = 1;
    else if (buf_lv < 14)
        rc->prevent_overflow_shift = 2;
    else
        rc->prevent_overflow_shift = 3;

    rc->buf_level = rc->init_level;
    VEN_INFO("[%s] init_level:%d\n", __FUNCTION__, rc->init_level);
}

void update_rc_buf(rc_pic_t *rc, int pic_bit, int *filler_bytes_size)
{
    rc->buf_level += pic_bit;
    rc->buf_level -= rc->xmit_pic_bit;

    g_bit_offset += pic_bit;
    g_bit_offset -= rc->xmit_pic_bit;

    *filler_bytes_size = fw_util_max(0, -rc->buf_level) >> 3;
    rc->buf_level = fw_util_min_max(0, rc->buf_size, rc->buf_level);

    VEN_INFO("[%s] +bit_error %d, buf_level %d\n", __FUNCTION__, pic_bit - rc->xmit_pic_bit, rc->buf_level);
}

static int alloc_pic_bit(rc_pic_t *rc)
{
    FLOAT_T weight;
    int pic_bit;
    int extra_pic_bit;

    if (rc->buf_level <= rc->buf_size + (int)0x80000000)
        weight = FDIV(FINIT(0x80000000, 0), FINIT(rc->init_level - rc->buf_size, 0));
    else if (rc->buf_level >= rc->init_level)
        weight = FDIV(FINIT(rc->buf_level - rc->buf_size, 0), FINIT(rc->init_level - rc->buf_size, 0));
    else
        weight = FDIV(FINIT((rc->buf_level * 2 - rc->buf_size - rc->init_level) * 2, 0), FINIT(rc->init_level - rc->buf_size, 0));

    weight = FMINMAX(FINIT(26, -8), FINIT(12, 0), weight);

    pic_bit = FINT(FMUL(FMUL(rc->curr_model->bpp, weight), FINIT(rc->num_pixel_in_pic, 0)));

    if ((pic_bit >> rc->prevent_overflow_shift) > rc->buf_size - rc->buf_level)
        pic_bit = (rc->buf_size - rc->buf_level) << rc->prevent_overflow_shift;

    if (rc->buf_level < rc->xmit_pic_bit && rc->xmit_pic_bit - rc->buf_level > pic_bit)
    {
        weight = FDIV(FINIT(rc->xmit_pic_bit - rc->buf_level, 0), FINIT(rc->xmit_pic_bit, 0));
        extra_pic_bit = FINT(FMUL(FINIT(1, -1), FMUL(FINIT(pic_bit, 0), weight)));
        pic_bit = fw_util_min(pic_bit + extra_pic_bit, rc->xmit_pic_bit - rc->buf_level);
    }

    pic_bit = fw_util_max(pic_bit, 1);

    if (rc->max_size_bit > 0)
    {
        pic_bit = fw_util_min(pic_bit, rc->max_size_bit);
    }

    VEN_INFO("[%s] pic_bit:%d num_pixel_in_pic:%d weight:%d.%d\n", __FUNCTION__, pic_bit, rc->num_pixel_in_pic,
              debug_get_integer(&weight), debug_get_decimal(&weight));

    return pic_bit;
}

static inline int calc_pic_qp(rc_pic_t *rc, int pic_bit, int *org_qp)
{
    int int_qp;
    FLOAT_T bpp;
    FLOAT_T qp;

    bpp = FDIV(FINIT(pic_bit, 0), FINIT(rc->num_pixel_in_pic, 0));

    qp = calc_qp_from_bpp(rc->curr_model, bpp);

    int_qp = FINT(qp);
    *org_qp = int_qp;
    return fw_util_min_max(rc->min_qp, rc->max_qp, int_qp);
}

void jpe_enc_rc_init(rc_pic_t *rc)
{
    if (rc == NULL)
    {
        VEN_WRN("rc is null\n");
        return;
    }

    rc->frame_num = 0;
    rc->intra_model.a = FINIT(-820, -8);
    rc->intra_model.b = FINIT(12225, -8);
}

void jpe_enc_rc_seq_init(rc_pic_t *rc, seq_t *seq, int buf_lv, int change_rc_param)
{
    int buf_size_ms = seq->initial_delay;
    int enc_bps;

    rc->num_pixel_in_pic = seq->pic_width * seq->pic_height;

    enc_bps = fw_util_min(seq->target_rate, 800000000);

    rc->mode = 0;

    rc->avg_pic_bit = enc_bps * seq->frame_rate_v2.frame_rate_den / seq->frame_rate_v2.frame_rate_num;
    rc->xmit_pic_bit = enc_bps * seq->frame_rate_v2.frame_rate_den / seq->frame_rate_v2.frame_rate_num;

    rc->avg_bpp = FDIV(FINIT(rc->avg_pic_bit, 0), FINIT(rc->num_pixel_in_pic, 0));

    rc->min_qp = seq->min_qp;
    rc->max_qp = seq->max_qp;
    rc->max_size_bit = seq->max_size << 3;
    rc->pre_qp = 0;

    rc->initial_qp = seq->rc_init_qp;

    if (change_rc_param & 4)
    {
        init_rc_buf(rc, enc_bps, buf_size_ms, buf_lv);
    }
    if (change_rc_param & 6)
    {
        init_rq_model(rc);
    }

    VEN_INFO("[%s] pic_bit:%d, num_pixel_in_pic:%d, enc_bps:%d, avg_bpp %d.%d\n", __FUNCTION__, rc->avg_pic_bit,
              rc->num_pixel_in_pic, enc_bps, debug_get_integer(&rc->avg_bpp), debug_get_decimal(&rc->avg_bpp));
}

void jpe_enc_rc_pic_init(rc_pic_t *rc, int *pic_qp, int *pic_target_bit)
{
    int pic_bit;
    int pic_bit_clip;
    int org_qp;

    rc->curr_model = &rc->intra_model;

    alloc_gop_bit(rc);

    pic_bit = alloc_pic_bit(rc);
    *pic_qp = calc_pic_qp(rc, pic_bit, &org_qp);

    if (rc->frame_num == 0)
    {
        if (rc->initial_qp > 0 && rc->initial_qp < 100)
        {
            *pic_qp = fw_util_min_max(rc->min_qp, rc->max_qp, rc->initial_qp);
        }
        else
        {
            *pic_qp = 100 - FINT(FDIV(FSUB(rc->intra_model.bpp, FINIT(0x254D, -16)), FINIT(0x2FF, -16)));
            *pic_qp = fw_util_min_max(rc->min_qp, rc->max_qp, *pic_qp);
        }
    }

    if (rc->pre_qp != 0)
    {
        *pic_qp = fw_util_min_max(rc->pre_qp - 6, rc->pre_qp + 6, *pic_qp);
        *pic_qp = fw_util_min_max(rc->min_qp, rc->max_qp, *pic_qp);
    }

    if (*pic_qp != org_qp)
    {
        pic_bit_clip = FINT(FMUL(calc_bpp_from_qp(rc->curr_model, FINIT(*pic_qp, 0)), FINIT(rc->num_pixel_in_pic, 0)));
        pic_bit = pic_bit_clip;
    }

    rc->pre_qp = *pic_qp;
    *pic_target_bit = pic_bit;
    VEN_INFO("[%s] qp %d\n", __FUNCTION__, *pic_qp);
}

void jpe_enc_rc_pic_end(rc_pic_t *rc, int avg_qp, int real_pic_bit, int *filler_bytes_size)
{
    FLOAT_T bpp = FDIV(FINIT(real_pic_bit, 0), FINIT(rc->num_pixel_in_pic, 0));

    VEN_INFO("[%s] real_bit:%u qp:%d, bpp %d.%d\n", __FUNCTION__, real_pic_bit, avg_qp, debug_get_integer(&bpp),
              debug_get_decimal(&bpp));

    if (rc->curr_model == NULL)
        return;

    update_rq_model(rc->curr_model, bpp, avg_qp);

    update_rc_buf(rc, real_pic_bit, filler_bytes_size);

    rc->frame_num++;
}
