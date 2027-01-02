#include "../../../common/inc/mhve_def.h"
#include "../inc/jpe_rc_util.h"
#include "../inc/jpe_enc_rc.h"
#include "cam_os_wrapper.h"
#include "../../../../../drv/common/inc/drv_venc_sys.h"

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
static inline void init_rq_model(rc_pic_t *rc);
static inline void update_rq_model(rq_model_t *model, FLOAT_T bpp, int qp);
static inline void init_rc_buf(rc_pic_t *rc, int xmit_bps, int buf_size_ms, int buf_lv);
void update_rc_buf(rc_pic_t *rc, int pic_bit, int *filler_bytes_size);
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

static inline void init_rq_model(rc_pic_t *rc)
{
    rc->intra_model.bpp = rc->avg_bpp;
    rc->intra_model.dqp = 0;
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

void jpe_enc_rc_init(rc_pic_t *rc)
{
    FLOAT_T FVar1;

    if (rc == NULL)
    {
        if (0 < ven_log_filters[6].log_level)
        {
            CamOsPrintf("[ven-w][%s] rc is null\n", ven_log_filters[6].tag_str);
            return;
        }
    }
    else
    {
        rc->frame_num = 0;
        FVar1 = FINIT(-0x34d,-8);
        (rc->intra_model).a = FVar1;
        FVar1 = FINIT(0x19cd,-8);
        (rc->intra_model).b = FVar1;
    }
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
    char *pcVar1;
    int iVar2;
    FLOAT_T FVar3;
    FLOAT_T FVar4;
    int32 iVar5;
    int32 iVar6;
    int32 iVar7;
    int iVar8;
    rq_model_t *prVar9;
    int iVar10;
    FLOAT_T weight;

    rc->curr_model = &rc->intra_model;
    (rc->intra_model).bpp = rc->avg_bpp;
    iVar2 = rc->buf_size;
    iVar8 = rc->buf_level;
    if ((int)(iVar2 + 0x80000000) >= iVar8)
    {
        FVar3 = FINIT(0x80000000,0);
        FVar4 = FINIT(rc->init_level - rc->buf_size,0);
    }
    else if (iVar8 < rc->init_level)
    {
        FVar3 = FINIT(((iVar8 * 2 - iVar2) - rc->init_level) * 2,0);
        FVar4 = FINIT(rc->init_level - rc->buf_size,0);
    }
    else
    {
        FVar3 = FINIT(iVar8 - iVar2,0);
        FVar4 = FINIT(rc->init_level - rc->buf_size,0);
    }
    weight = FDIV(FVar3,FVar4);
    FVar4 = FINIT(0x1a,-8);
    FVar3 = FINIT(0xc,0);
    weight = FMINMAX(FVar4,FVar3,weight);
    FVar4 = FMUL(rc->curr_model->bpp,weight);
    FVar3 = FINIT(rc->num_pixel_in_pic,0);
    FVar4 = FMUL(FVar4,FVar3);
    iVar5 = FINT(FVar4);
    iVar2 = rc->buf_level;
    iVar8 = rc->buf_size - iVar2;
    if (iVar8 < iVar5 >> (rc->prevent_overflow_shift & 0xffU))
        iVar5 = iVar8 << (rc->prevent_overflow_shift & 0xffU);
    if ((iVar2 < rc->xmit_pic_bit) && (iVar2 = rc->xmit_pic_bit - iVar2, iVar5 < iVar2))
    {
        FVar4 = FINIT(iVar2,0);
        FVar3 = FINIT(rc->xmit_pic_bit,0);
        weight = FDIV(FVar4,FVar3);
        FVar4 = FINIT(1,-1);
        FVar3 = FINIT(iVar5,0);
        FVar3 = FMUL(FVar3,weight);
        FVar4 = FMUL(FVar4,FVar3);
        iVar6 = FINT(FVar4);
        iVar5 = fw_util_min(iVar6 + iVar5,rc->xmit_pic_bit - rc->buf_level);
    }
    iVar5 = fw_util_max(iVar5,1);
    if (0 < rc->max_size_bit)
        iVar5 = fw_util_min(iVar5,rc->max_size_bit);
    pcVar1 = ven_log_filters[6].tag_str;
    if (2 < ven_log_filters[6].log_level)
    {
        iVar10 = rc->num_pixel_in_pic;
        iVar2 = debug_get_integer(&weight);
        iVar8 = debug_get_decimal(&weight);
        CamOsPrintf("[ven-i][%s] [%s] pic_bit:%d num_pixel_in_pic:%d weight:%d.%d\n", pcVar1, "alloc_pic_bit", iVar5, iVar10, iVar2, iVar8);
    }
    FVar4 = FINIT(iVar5,0);
    FVar3 = FINIT(rc->num_pixel_in_pic,0);
    FVar4 = FDIV(FVar4,FVar3);
    weight = calc_qp_from_bpp(rc->curr_model,FVar4);
    iVar6 = FINT(weight);
    iVar7 = fw_util_min_max(rc->min_qp,rc->max_qp,iVar6);
    *pic_qp = iVar7;
    if (((u32)rc->initial_qp < 0x65) && (rc->frame_num == 0))
    {
        iVar7 = fw_util_min_max(rc->min_qp,rc->max_qp,rc->initial_qp);
        *pic_qp = iVar7;
    }
    iVar2 = rc->pre_qp;
    if (iVar2 != 0)
    {
        iVar7 = fw_util_min_max(iVar2 + -6,iVar2 + 6,*pic_qp);
        *pic_qp = iVar7;
        iVar7 = fw_util_min_max(rc->min_qp,rc->max_qp,iVar7);
        *pic_qp = iVar7;
    }
    if (*pic_qp != iVar6)
    {
        prVar9 = rc->curr_model;
        FVar4 = FINIT(*pic_qp,0);
        weight = FSUB(FVar4,prVar9->b);
        FVar4 = FDIV(weight,prVar9->a);
        FVar4 = FPOW2(FVar4);
        FVar3 = FINIT(rc->num_pixel_in_pic,0);
        FVar4 = FMUL(FVar4,FVar3);
        iVar5 = FINT(FVar4);
    }
    rc->pre_qp = *pic_qp;
    *pic_target_bit = iVar5;
    if (2 < ven_log_filters[6].log_level)
        CamOsPrintf("[ven-i][%s] [%s] qp %d\n", ven_log_filters[6].tag_str, __FUNCTION__, *pic_qp) ;
}

void jpe_enc_rc_pic_end(rc_pic_t *rc, int avg_qp, int real_pic_bit, int *filler_bytes_size)
{
    FLOAT_T bpp = FDIV(FINIT(real_pic_bit, 0), FINIT(rc->num_pixel_in_pic, 0));

    VEN_INFO("[%s] real_bit:%u qp:%d, bpp %d.%d\n", __FUNCTION__, real_pic_bit, avg_qp, debug_get_integer(&bpp),
              debug_get_decimal(&bpp));

    update_rq_model(rc->curr_model, bpp, avg_qp);

    update_rc_buf(rc, real_pic_bit, filler_bytes_size);

    rc->frame_num++;
}
