#include "ss_rc_rmodel.h"
#include "ss_rc_priv.h"
#include "../../../inc/ss_rc_internal.h"

#define SZ_FLOAT(x, i) FCONVERTtoS(x, seq_param->temp.sz_float[i])

static const s16 QP_to_QStep_AV1_Tbl[52] = {
    4,  10, 10, 10, 10,  10,  10,  10,  10,  13,  13,  17,  17,  20,  20,  24,  27,  31,  34,  38,  44,  48,  54,  61,   67,  77,
    87, 93, 105, 117, 131, 140, 156, 177, 187, 211, 237, 250, 280, 296, 330, 349, 389, 435, 461, 522, 559, 654, 717, 896, 1022, 1184,
};

static rc_grad_iqp_const_param_t grad_iqp_const_param_table[3] = {
    {{-1280, -8}, {3072, -8}},
    {{-1280, -8}, {3072, -8}},
    {{-1280, -8}, {3072, -8}},
};

static void GradIQP_init_rq_model(seq_param_t *seq_param)
{
    rc_grad_iqp_model_t *m = &seq_param->temp.iQP_model;

    m->const_param        = &grad_iqp_const_param_table[seq_param->temp.codec_type];
    m->pic_gradient       = SWFINIT(256, 0);
    m->prevI_gradient     = SWFINIT(256, 0);
    m->prev_gradient      = SWFINIT(256, 0);
    m->curr_gradient_cond = 0;
    m->currI_gradient_cond = 0;
    m->seq_param          = seq_param;
}

void GradIQP_update_cond(seq_param_t *seq_param, int is_intra)
{
    rc_grad_iqp_model_t *model          = &seq_param->temp.iQP_model;
    FLOAT_T              grad_thd       = SWFINIT(2, 0);
    FLOAT_T              grad_chg_ratio = SWFINIT(3, -3);

    if (SWFINT(model->pic_gradient) > 255)
    {
        model->pic_gradient = model->prev_gradient;
    }

    if (SWFINT(model->pic_gradient) > 255 || SWFINT(model->pic_gradient) == 0)
    {
        model->curr_gradient_cond = 0;
    }
    else if (seq_param->temp.seq_pos_param.curr_intraperiod_pos == 0 && seq_param->temp.seq_pos_param.curr_idx_in_intraperiod == 0)
    {
        model->curr_gradient_cond = 1;
    }
    else if (SWFINT(model->prevI_gradient) > 255)
    {
        grad_thd = FMAX(SWFMUL(model->prev_gradient, grad_chg_ratio), SWFINIT(2, 0));
        model->curr_gradient_cond = is_intra ? FGT(FABS(SWFSUB(model->pic_gradient, model->prev_gradient)), grad_thd) : 0;
    }
    else
    {
        grad_thd = FMAX(SWFMUL(model->prevI_gradient, grad_chg_ratio), SWFINIT(2, 0));
        model->curr_gradient_cond = FGT(FABS(SWFSUB(model->pic_gradient, model->prevI_gradient)), grad_thd);
        if (!is_intra)
        {
            grad_thd = SWFMUL(model->prev_gradient, grad_chg_ratio);
            model->currP_gradient_cond = FGT(FABS(SWFSUB(model->pic_gradient, model->prev_gradient)), grad_thd);
            model->curr_gradient_cond  = model->curr_gradient_cond || model->currI_gradient_cond;
        }
    }

    RC_LOG_FUNC(seq_param, RC_LOG_RQ_MODEL, "......gradient=%s,%s cond=%d,%d, chang_ratio=%s thd=%s\n", SZ_FLOAT(model->pic_gradient, 0),
                SZ_FLOAT(model->prevI_gradient, 1), model->currI_gradient_cond, model->curr_gradient_cond, SZ_FLOAT(grad_chg_ratio, 2),
                SZ_FLOAT(grad_thd, 3));

    if (is_intra)
    {
        model->prevI_gradient      = model->pic_gradient;
        model->currI_gradient_cond = model->curr_gradient_cond;
    }
    model->prev_gradient = model->pic_gradient;
}

static FLOAT_T GradIQP_calc_qp_from_bpp(rc_grad_iqp_model_t *m, FLOAT_T bpp, FLOAT_T gradient)
{
    FLOAT_T qp = SWFINIT(-1, 0);

    qp = SWFADD(SWFMUL(m->const_param->a, SWFLOG2_wPrecision(SWFDIV(bpp, gradient), 24)), m->const_param->b);
    return qp;
}

static FLOAT_T GradIQP_calc_bpp_from_qp(rc_grad_iqp_model_t *m, FLOAT_T qp, FLOAT_T gradient)
{
    FLOAT_T bpp;

    qp  = FMINMAX(SWFINIT(0, 1), SWFINIT(51, 0), qp);
    bpp = SWFMUL(SWFPOW2_wPrecision(SWFDIV(SWFSUB(qp, m->const_param->b), m->const_param->a), 5), gradient);
    return bpp;
}

static void GradIQP_check_rq_model(rc_grad_iqp_model_t *model, FLOAT_T bpp, FLOAT_T qp, FLOAT_T gradient, int is_intra)
{
    if (is_intra && model->currI_gradient_cond)
    {
        FLOAT_T error;
        FLOAT_T qp_est;

        qp_est = GradIQP_calc_qp_from_bpp(model, bpp, gradient);
        if (SWFINT(qp_est) != -1)
        {
            error                   = FABS(SWFSUB(qp, qp_est));
            model->warn_large_error = FGT(error, SWFINIT(20, 0)) ? 1 : 0;
        }
    }
}

static FLOAT_T calc_qp_from_bpp(seq_param_t *seq_param, r_model_t *m, FLOAT_T bpp)
{
    FLOAT_T qp;
    int     is_intra = m == &seq_param->temp.r_model_group.intra_model;
    FLOAT_T gpp      = seq_param->temp.iQP_model.pic_gradient;

    if (SWFINT(gpp) > 255)
    {
        gpp = SWFINIT(1600, -8);
    }
    else if (FGT(SWFINIT(1, -4), gpp))
    {
        gpp = SWFINIT(1, -4);
    }

    if (is_intra)
    {
        bpp = SWFDIV(bpp, gpp);
    }
    qp = SWFADD(SWFMUL(m->a, SWFLOG2_wPrecision(bpp, 24)), m->b);
    qp = FMINMAX(SWFINIT(0, 0), SWFINIT(51, 0), qp);

    if (is_intra)
    {
        RC_LOG_FUNC(seq_param, RC_LOG_RQ_MODEL, "..... bpp=%s gpp=%s a=%s b=%s", SZ_FLOAT(SWFMUL(bpp, gpp), 0), SZ_FLOAT(gpp, 1),
                    SZ_FLOAT(seq_param->temp.r_model_group.intra_model.a, 2), SZ_FLOAT(seq_param->temp.r_model_group.intra_model.b, 3));
        RC_LOG(seq_param, RC_LOG_RQ_MODEL, "-->qp=%s\n", SZ_FLOAT(qp, 0));
    }
    else
    {
        RC_LOG_FUNC(seq_param, RC_LOG_RQ_MODEL, "..... bpp=%s a=%s b=%s-->qp=%s\n", SZ_FLOAT(bpp, 0), SZ_FLOAT(m->a, 1), SZ_FLOAT(m->b, 2),
                    SZ_FLOAT(qp, 3));
    }
    return qp;
}

static FLOAT_T calc_bpp_from_qp(seq_param_t *seq_param, r_model_t *m, FLOAT_T qp)
{
    FLOAT_T bpp;
    int     is_intra = m == &seq_param->temp.r_model_group.intra_model;
    FLOAT_T gpp      = seq_param->temp.iQP_model.pic_gradient;

    if (SWFINT(gpp) > 255)
    {
        gpp = SWFINIT(1600, -8);
    }
    else if (FGT(SWFINIT(1, -4), gpp))
    {
        gpp = SWFINIT(1, -4);
    }

    bpp = SWFPOW2_wPrecision(SWFDIV(SWFSUB(qp, m->b), m->a), 5);
    if (is_intra)
    {
        return SWFMUL(bpp, gpp);
    }
    return bpp;
}

FLOAT_T rc_calc_bpp_from_qp(seq_param_t *seq_param, r_model_t *m, int qp)
{
    FLOAT_T              f_qp      = SWFINIT(qp, 0);
    int                  is_intra  = m == &seq_param->temp.r_model_group.intra_model;
    rc_grad_iqp_model_t *iQP_model = &seq_param->temp.iQP_model;

    if (is_intra && iQP_model->curr_gradient_cond)
    {
        return GradIQP_calc_bpp_from_qp(iQP_model, f_qp, iQP_model->pic_gradient);
    }
    return calc_bpp_from_qp(seq_param, m, f_qp);
}

int calc_pic_qp(seq_param_t *seq_param, int *pic_bit, int *org_qp)
{
    FLOAT_T                   bpp;
    FLOAT_T                   qp;
    r_model_group_t *         r_model_group          = &seq_param->temp.r_model_group;
    frame_lv_advance_param_t *frame_lv_advance_param = &seq_param->seq.frame_lv_advance_param;
    int                       int_qp;
    QP_filt_t *               Qtemp     = &r_model_group->QPfilt;
    rc_grad_iqp_model_t *     iQP_model = &seq_param->temp.iQP_model;

    bpp = SWFDIV(SWFINIT(*pic_bit, 0), SWFINIT(seq_param->temp.frame_seq_param.num_pixel_in_pic, 0));

    if (r_model_group->curr_model == &r_model_group->intra_model && iQP_model->curr_gradient_cond)
    {
        qp                                         = GradIQP_calc_qp_from_bpp(iQP_model, bpp, iQP_model->pic_gradient);
        r_model_group->intra_rq_init.intra_init_idx = 0;
    }
    else
    {
        qp = calc_qp_from_bpp(seq_param, r_model_group->curr_model, bpp);
    }

    if (r_model_group->curr_model == &r_model_group->intra_model)
    {
        Qtemp->pframe_num = 1;
        int_qp            = SWFINT(qp);
    }
    else
    {
        Qtemp->qp_filt = SWFINIT(seq_param->temp.rc_buf_model.pre_qp, 0);
        if (Qtemp->pframe_num == 1)
        {
            Qtemp->qp_filt     = qp;
            Qtemp->calcqp_filt = qp;
        }
        else
        {
            if (FGE(SWFINIT(1, 0), FABS(SWFSUB(Qtemp->avg_qplast, qp))))
            {
                Qtemp->calcqp_filt = SWFADD(SWFMUL(SWFINIT(1, -1), Qtemp->calcqp_filt), SWFMUL(SWFINIT(1, -1), qp));
            }
            else
            {
                Qtemp->calcqp_filt = qp;
            }
            if (FGE(SWFINIT(1, 0), FABS(SWFSUB(Qtemp->avg_qplast, Qtemp->calcqp_filt))))
            {
                Qtemp->qp_filt = SWFADD(SWFMUL(SWFINIT(2, -3), Qtemp->qp_filt), SWFMUL(SWFINIT(3, -3), Qtemp->calcqp_filt));
                Qtemp->qp_filt = SWFADD(Qtemp->qp_filt, SWFMUL(SWFINIT(3, -3), Qtemp->QPAVGlast));
            }
            else
            {
                Qtemp->qp_filt = SWFADD(SWFMUL(SWFINIT(4, -3), Qtemp->qp_filt), SWFMUL(SWFINIT(4, -3), Qtemp->calcqp_filt));
            }
        }
        if (Qtemp->pframe_num == seq_param->seq.gop_param.intra_period - 1)
        {
            Qtemp->qp_filt = FMIN(qp, Qtemp->qp_filt);
        }
        int_qp = SWFINT(Qtemp->qp_filt);
    }
    *org_qp = int_qp;

    RC_LOG_FUNC(seq_param, RC_LOG_PIC, "pic_bit=%d, bpp=%s, int_qp=%d, ", *pic_bit, SZ_FLOAT(bpp, 0), int_qp);

    if (r_model_group->curr_model == &r_model_group->intra_model)
    {
        int_qp = fw_util_min_max(frame_lv_advance_param->min_i_qp, frame_lv_advance_param->max_i_qp, int_qp);
    }
    else
    {
        int_qp = fw_util_min_max(frame_lv_advance_param->min_qp, frame_lv_advance_param->max_qp, int_qp);
    }

    RC_LOG(seq_param, RC_LOG_PIC, "final_qp=%d\n", int_qp);
    return int_qp;
}

FLOAT_T rc_get_lambda(seq_param_t *seq_param, FLOAT_T qp, int lambda_precision, int low_precision)
{
    int ulambda;
    int codec_type = seq_param->temp.codec_type;

    ulambda = rc_calc_lambda_from_rdq_model(&seq_param->temp.rdq_model_group, codec_type, SWFINT(qp), low_precision);
    return SWFINIT(ulambda, 0);
}

int use_lambda_from_model(seq_param_t *seq_param, int is_intra)
{
    int                codec_type      = seq_param->temp.codec_type;
    rdq_model_group_t *rdq_model_group = &seq_param->temp.rdq_model_group;

    if (seq_param->seq.frame_lv_param.rc_mode == FIXQP || seq_param->seq.enc_advance_param.lambda_cal_alg == LAMBDA_FIXED)
    {
        return 0;
    }
    if (rdq_model_group->cur_lambda_cal_alg == LAMBDA_I_P_ADAPT || (rdq_model_group->cur_lambda_cal_alg == LAMBDA_ONLY_I_ADAPT && is_intra))
    {
        if (codec_type == HOST_CODEC_AV1)
        {
            return seq_param->temp.seq_pos_param.curr_intraperiod_pos > 0;
        }
        return 1;
    }
    return 0;
}

void init_qp_filter(seq_param_t *seq_param)
{
    seq_param->temp.r_model_group.QPfilt.QPAVGlast   = SWFINIT(0, 0);
    seq_param->temp.r_model_group.QPfilt.qp_filt     = SWFINIT(0, 0);
    seq_param->temp.r_model_group.QPfilt.calcqp_filt = SWFINIT(0, 0);
    seq_param->temp.r_model_group.QPfilt.avg_qplast  = SWFINIT(0, 0);
    seq_param->temp.r_model_group.QPfilt.pframe_num  = 0;
}

void update_qp_filter(seq_param_t *seq_param, FLOAT_T avg_qp)
{
    r_model_group_t *r_model_group = &seq_param->temp.r_model_group;
    QP_filt_t *      Qtemp         = &r_model_group->QPfilt;

    if (r_model_group->curr_model != &r_model_group->intra_model)
    {
        if (Qtemp->pframe_num != 1 && Qtemp->pframe_num != seq_param->seq.gop_param.intra_period - 1
            && FGE(SWFINIT(1, 0), FABS(SWFSUB(Qtemp->avg_qplast, avg_qp))))
        {
            Qtemp->QPAVGlast = SWFADD(SWFMUL(SWFINIT(10923, -14), Qtemp->QPAVGlast), SWFMUL(SWFINIT(5461, -14), avg_qp));
        }
        else
        {
            Qtemp->QPAVGlast = avg_qp;
        }
        Qtemp->avg_qplast = avg_qp;
        Qtemp->pframe_num++;
    }
}

void reset_r_model_bpp_dqp(seq_param_t *seq_param)
{
    int              i;
    r_model_group_t *r_model_group = &seq_param->temp.r_model_group;
    gop_param_t *    gop_param     = &seq_param->seq.gop_param;

    r_model_group->intra_model.bpp = seq_param->temp.frame_seq_param.avg_bpp;
    r_model_group->intra_model.dqp = 0;

    if (gop_param->intra_period != 1)
    {
        int anchor_pos = 0;

        for (i = 0; i < gop_param->gop_size; i++)
        {
            if (gop_param->gop_entry[i].curr_poc == gop_param->gop_size)
            {
                anchor_pos                  = i;
                r_model_group->anchor_model = &r_model_group->inter_model[i];
                break;
            }
        }
        for (i = 0; i < gop_param->gop_size; i++)
        {
            r_model_t *model = &r_model_group->inter_model[i];

            model->dqp           = gop_param->gop_entry[i].qp - gop_param->gop_entry[anchor_pos].qp;
            model->bpp           = seq_param->temp.frame_seq_param.avg_bpp;
            model->avg_skip_rate = SWFINIT(1, -1);
        }
        r_model_group->intra_model.dqp = gop_param->intra_qp - gop_param->gop_entry[anchor_pos].qp;
    }
}

static void init_rq_model(seq_param_t *seq_param)
{
    int i;

    if ((seq_param->seq.enc_param.pic_width >= 2560 && seq_param->seq.enc_param.pic_height >= 1440)
        || (seq_param->seq.enc_param.pic_height >= 2560 && seq_param->seq.enc_param.pic_width >= 1440))
    {
        seq_param->temp.r_model_group.intra_model.a = SWFINIT(-5, 0);
        seq_param->temp.r_model_group.intra_model.b = SWFINIT(12, 0);
    }
    else
    {
        seq_param->temp.r_model_group.intra_model.a = SWFINIT(-845, -8);
        seq_param->temp.r_model_group.intra_model.b = SWFINIT(4371, -8);
    }
    seq_param->temp.r_model_group.intra_rq_init.intra_init_idx = 0;
    seq_param->temp.r_model_group.intra_rq_init.last_qp        = SWFINIT(38, 0);
    seq_param->temp.r_model_group.intra_rq_init.last_bpp       = SWFINIT(1, 0);
    seq_param->temp.r_model_group.intra_model.avg_skip_rate    = SWFINIT(0, 0);
    seq_param->temp.r_model_group.intra_model.pre_skip_rate    = SWFINIT(0, 0);
    seq_param->temp.r_model_group.intra_model.model_stable     = 0;

    for (i = 0; i < 8; i++)
    {
        seq_param->temp.r_model_group.inter_model[i].a             = SWFINIT(-512, -8);
        seq_param->temp.r_model_group.inter_model[i].b             = SWFINIT(5427, -8);
        seq_param->temp.r_model_group.inter_model[i].avg_skip_rate = SWFINIT(0, 0);
        seq_param->temp.r_model_group.inter_model[i].pre_skip_rate = SWFINIT(0, 0);
        seq_param->temp.r_model_group.inter_model[i].model_stable  = 0;
    }

    RC_LOG_FUNC(seq_param, RC_LOG_INIT, "codec_type %d  intra_model(%s,%s)  inter_model(%s,%s)\n", seq_param->temp.codec_type,
                SZ_FLOAT(seq_param->temp.r_model_group.intra_model.a, 0), SZ_FLOAT(seq_param->temp.r_model_group.intra_model.b, 1),
                SZ_FLOAT(seq_param->temp.r_model_group.inter_model[0].a, 2), SZ_FLOAT(seq_param->temp.r_model_group.inter_model[0].b, 3));

    init_qp_filter(seq_param);
    seq_param->temp.rc_unstable_flag = 1;
    seq_param->temp.r_model_group.model_qp_offset   = 0;
    reset_r_model_bpp_dqp(seq_param);
}

static void update_rq_model(seq_param_t *seq_param, FLOAT_T bpp, FLOAT_T qp)
{
    r_model_group_t *       r_model_group = &seq_param->temp.r_model_group;
    r_model_t *             model         = r_model_group->curr_model;
    intra_rq_init_update_t *intra_rq_init = &r_model_group->intra_rq_init;
    FLOAT_T                 gpp           = seq_param->temp.iQP_model.pic_gradient;
    FLOAT_T                 qp_est, error, log2r, gain;
    FLOAT_T                 new_b;
    FLOAT_T                 update_step = SWFINIT(16384, -16);
    int                     is_intra    = model == &r_model_group->intra_model;

    if (is_intra && seq_param->temp.iQP_model.curr_gradient_cond)
    {
        model->a = seq_param->temp.iQP_model.const_param->a;
        model->b = seq_param->temp.iQP_model.const_param->b;
    }
    else if (seq_param->temp.seq_pos_param.curr_intraperiod_pos == 0 && seq_param->temp.seq_pos_param.curr_idx_in_intraperiod == 0)
    {
        model->a = seq_param->temp.iQP_model.const_param->a;
        model->b = seq_param->temp.iQP_model.const_param->b;
    }

    qp_est = calc_qp_from_bpp(seq_param, model, bpp);
    if (FGT(SWFINIT(1, -4), gpp))
    {
        gpp = SWFINIT(1, -4);
    }

    if (is_intra)
    {
        log2r = SWFLOG2_wPrecision(SWFDIV(bpp, gpp), 24);
        if (intra_rq_init->intra_init_idx == 0)
        {
            intra_rq_init->last_qp        = qp;
            intra_rq_init->last_bpp       = log2r;
            intra_rq_init->intra_init_idx = 1;
        }
        else if (intra_rq_init->intra_init_idx == 1)
        {
            intra_rq_init->intra_init_idx = 2;
            if (FGT(FABS(SWFSUB(intra_rq_init->last_qp, qp)), SWFINIT(1, 0)))
            {
                model->a = SWFDIV(SWFSUB(intra_rq_init->last_qp, qp), SWFSUB(intra_rq_init->last_bpp, log2r));
                model->a = FMINMAX(SWFINIT(-15, -1), SWFINIT(-6, -1), model->a);
                model->b = SWFSUB(qp, SWFMUL(model->a, log2r));
                error    = SWFSUB(qp, qp_est);

                RC_LOG_FUNC(seq_param, RC_LOG_RQ_MODEL, "init_intra_update a=%s, b=%s, last_log2bpp=%s, last_qp=%s, ", SZ_FLOAT(model->a, 0),
                            SZ_FLOAT(model->b, 1), SZ_FLOAT(intra_rq_init->last_bpp, 2), SZ_FLOAT(intra_rq_init->last_qp, 3));
                RC_LOG(seq_param, RC_LOG_RQ_MODEL, "log2bpp=%s, qp=%s, qp_est=%s, error=%s \n", SZ_FLOAT(log2r, 0), SZ_FLOAT(qp, 1),
                       SZ_FLOAT(qp_est, 2), SZ_FLOAT(error, 3));

                if (FGT(FABS(error), SWFINIT(3, 0)))
                {
                    r_model_group->curr_model->model_stable = 0;
                }
                else
                {
                    r_model_group->curr_model->model_stable = 1;
                }
                RC_LOG(seq_param, RC_LOG_RQ_MODEL, "intra rq |error|=%s, thred=%d, model_stable=%d\n", SZ_FLOAT(FABS(error), 0), 3,
                       r_model_group->curr_model->model_stable);
                return;
            }
        }
    }
    else
    {
        log2r = SWFLOG2_wPrecision(bpp, 24);
    }

    gain  = SWFDIV(update_step, SWFADD(SWFMUL(log2r, log2r), SWFINIT(1, 0)));
    error = SWFSUB(qp, qp_est);
    RC_LOG_FUNC(seq_param, RC_LOG_RQ_MODEL, "qp=%s, qp_est=%s, bpp=%s, error=%s, ", SZ_FLOAT(qp, 0), SZ_FLOAT(qp_est, 1), SZ_FLOAT(bpp, 2),
                SZ_FLOAT(error, 3));
    RC_LOG(seq_param, RC_LOG_RQ_MODEL, "gain=%s, ", SZ_FLOAT(gain, 0));

    model->a = SWFADD(model->a, SWFMUL(SWFMUL(gain, error), log2r));
    if (is_intra)
    {
        model->a = FMINMAX(SWFINIT(-15, -1), SWFINIT(-6, -1), model->a);
    }
    else
    {
        model->a = FMINMAX(SWFINIT(-4, 0), SWFINIT(-2, 0), model->a);
    }
    new_b               = SWFSUB(qp, SWFMUL(model->a, log2r));
    model->b            = SWFADD(SWFMUL(SWFSUB(SWFINIT(1, 0), update_step), model->b), SWFMUL(update_step, new_b));
    model->model_stable = FGT(SWFINIT(2, 0), FABS(error));
    RC_LOG(seq_param, RC_LOG_RQ_MODEL, "a=%s, b=%s\n", SZ_FLOAT(model->a, 0), SZ_FLOAT(model->b, 1));

    if (is_intra)
    {
        model->model_stable = !FGT(FABS(error), SWFINIT(3, 0));
        RC_LOG(seq_param, RC_LOG_RQ_MODEL, "intra rq |error|=%s, thred=%d, model_stable=%d\n", SZ_FLOAT(FABS(error), 0), 3,
               r_model_group->curr_model->model_stable);
    }
}

void init_rc_models(seq_param_t *seq_param)
{
    rdq_model_group_t *rdq_model_group = &seq_param->temp.rdq_model_group;

    init_rq_model(seq_param);
    rc_init_rdq_model(rdq_model_group, seq_param->temp.codec_type, seq_param->seq.enc_advance_param.lambda_cal_alg);
    GradIQP_init_rq_model(seq_param);
}

void reset_r_model_seq_param(seq_param_t *seq_param)
{
    rdq_model_group_t *rdq_model_group = &seq_param->temp.rdq_model_group;

    reset_r_model_bpp_dqp(seq_param);
    rc_change_rdq_model_status(rdq_model_group, seq_param->seq.enc_advance_param.lambda_cal_alg);
}

void update_rc_models(seq_param_t *seq_param, FLOAT_T bpp, FLOAT_T dpp, FLOAT_T avg_qp, int pic_grad_ex_curr, FLOAT_T skip_rate)
{
    r_model_group_t *    r_model_group   = &seq_param->temp.r_model_group;
    rdq_model_group_t *  rdq_model_group = &seq_param->temp.rdq_model_group;
    int                  is_intra        = r_model_group->curr_model == &r_model_group->intra_model;
    int                  codec_type      = seq_param->temp.codec_type;
    rc_grad_iqp_model_t *iQP_model       = &seq_param->temp.iQP_model;

    GradIQP_check_rq_model(iQP_model, bpp, avg_qp, iQP_model->pic_gradient, is_intra);
    update_qp_filter(seq_param, avg_qp);
    iQP_model->pic_gradient = SWFINIT(pic_grad_ex_curr, -4);

    if (seq_param->temp.frame_seq_param.cur_frame_type != HOST_PIC_TYPE_B)
    {
        update_rq_model(seq_param, bpp, avg_qp);
    }

    if (rdq_model_group->cur_lambda_cal_alg != LAMBDA_FIXED && seq_param->temp.frame_seq_param.cur_frame_type != HOST_PIC_TYPE_B
        && (codec_type != HOST_CODEC_AV1 || seq_param->temp.seq_pos_param.curr_intraperiod_pos > 0))
    {
        FLOAT_T FQstep;
        int     int_qp = SWFINT(avg_qp);

        if (codec_type == HOST_CODEC_AV1)
        {
            FQstep = SWFINIT(QP_to_QStep_AV1_Tbl[int_qp], 0);
        }
        else if (codec_type == HOST_CODEC_HEVC)
        {
            FQstep = SWFPOW2_wPrecision(SWFDIV(SWFADD(avg_qp, SWFINIT(14, 0)), SWFINIT(6, 0)), 5);
        }
        else
        {
            int     pow_val;
            FLOAT_T QP2QSTEP[6] = {SWFINIT(20480, -15), SWFINIT(22528, -15), SWFINIT(26624, -15),
                                   SWFINIT(28672, -15), SWFINIT(16384, -14), SWFINIT(18432, -14)};

            FQstep  = QP2QSTEP[int_qp % 6];
            pow_val = int_qp / 6 + 3;
            FQstep  = SWFMUL(FQstep, SWFPOW2_wPrecision(SWFINIT(pow_val, 0), 5));
        }
        rc_update_rdq_model(rdq_model_group, dpp, bpp, FQstep, codec_type, SWFINT(avg_qp));
    }
}

static void rc_deflicker_calc_Ibit_range(seq_param_t *seq_param, FLOAT_T *intra_min_bpp, FLOAT_T *intra_max_bpp)
{
    FLOAT_T          gop_num, inter_bpp, inter_frame_left, min_intra_bit_ratio, max_intra_bit_ratio, md_factor;
    FLOAT_T          pic_grad = seq_param->temp.iQP_model.pic_gradient;
    FLOAT_T          grad_ratio, base_ratio, base_ratio_add;
    int              gop_idx;
    r_model_group_t *r_model_group = &seq_param->temp.r_model_group;
    gop_param_t *    gop_param     = &seq_param->seq.gop_param;
    int              style         = seq_param->seq.frame_lv_advance_param.quality_style;
    FLOAT_T          cur_md_ratio  = SWFINIT(179, -8);
    int              md_info;
    FLOAT_T          f_md_info;

    f_md_info = SWFADD(SWFMUL(SWFINIT(seq_param->temp.md_percent_info.md_percentage, 0), cur_md_ratio),
                       SWFMUL(seq_param->temp.frame_seq_param.seq_md_percentage, SWFSUB(SWFINIT(1, 0), cur_md_ratio)));
    md_info   = SWFINT(f_md_info);
    gop_num   = SWFDIV(SWFINIT(gop_param->intra_period, 0), SWFINIT(gop_param->gop_size, 0));
    inter_bpp = SWFINIT(0, 0);
    md_factor = SWFINIT(0, 0);
    *intra_max_bpp = SWFINIT(0, 0);

    if (md_info < 0 || md_info > 100)
    {
        return;
    }

    for (gop_idx = 0; gop_idx < gop_param->gop_size; gop_idx++)
    {
        if (gop_idx == 0)
        {
            inter_frame_left = SWFSUB(gop_num, SWFINIT(1, 0));
        }
        else
        {
            inter_frame_left = gop_num;
        }
        inter_bpp = SWFADD(inter_bpp, SWFMUL(r_model_group->inter_model[gop_idx].bpp, inter_frame_left));
        RC_LOG_FUNC(seq_param, RC_LOG_GOP, "inter_bpp=%s,inter_bpp[%d]=%s, inter_frame_left=%d\n", SZ_FLOAT(inter_bpp, 0), gop_idx,
                    SZ_FLOAT(r_model_group->inter_model[gop_idx].bpp, 1), SWFINT(inter_frame_left));
    }

    if (md_info > 7)
    {
        md_factor = SWFINIT(0, 0);
    }
    else
    {
        md_factor = SWFDIV(SWFSUB(SWFINIT(8, 0), f_md_info), SWFINIT(8, 0));
    }
    RC_LOG_FUNC(seq_param, RC_LOG_GOP, "md_percentage=%d,md_level=%s, md_factor=%s\n", seq_param->temp.md_percent_info.md_percentage,
                SZ_FLOAT(f_md_info, 0), SZ_FLOAT(md_factor, 1));

    base_ratio = SWFINIT(fw_util_max(0, style - 1) * 5 + 10, 0);
    if (seq_param->seq.frame_lv_advance_param.deflicker_param.deflicker_min_intra_bit_ratio_ex)
    {
        base_ratio_add = SWFSUB(SWFINIT(7, 0), SWFLOG2_wPrecision(SWFADD(SWFINIT(1, 0), SWFMUL(f_md_info, SWFINIT(1, -3))), 24));
        base_ratio_add = SWFMUL(base_ratio_add, SWFINIT(seq_param->seq.frame_lv_advance_param.deflicker_param.deflicker_min_intra_bit_ratio_ex, -1));
        RC_LOG_FUNC(seq_param, RC_LOG_GOP, "f_md_info=%s,cfg=%d, base_ratio_add=%s\n", SZ_FLOAT(f_md_info, 0),
                    seq_param->seq.frame_lv_advance_param.deflicker_param.deflicker_min_intra_bit_ratio_ex, SZ_FLOAT(base_ratio_add, 1));
        base_ratio = SWFADD(base_ratio, base_ratio_add);
    }

    if (SWFINT(pic_grad) > 24)
    {
        grad_ratio = SWFINIT(style * 5, 0);
    }
    else if (SWFINT(pic_grad) < 10)
    {
        grad_ratio = SWFINIT(0, 0);
    }
    else
    {
        grad_ratio = SWFMUL(SWFDIV(SWFSUB(pic_grad, SWFINIT(10, 0)), SWFINIT(15, 0)), SWFINIT(style * 5, 0));
    }

    min_intra_bit_ratio = SWFADD(base_ratio, SWFMUL(SWFADD(grad_ratio, SWFINIT(seq_param->seq.frame_lv_advance_param.deflicker_param.deflicker_min_intra_bit_ratio * 5, 0)), md_factor));
    RC_LOG_FUNC(seq_param, RC_LOG_GOP, "base_ratio=%s grad_ratio=%s\n", SZ_FLOAT(base_ratio, 0), SZ_FLOAT(grad_ratio, 1));

    min_intra_bit_ratio = FMINMAX(SWFINIT(10, 0), SWFINIT(80, 0), min_intra_bit_ratio);
    max_intra_bit_ratio = FMINMAX(min_intra_bit_ratio, SWFINIT(80, 0), SWFADD(min_intra_bit_ratio, SWFINIT(40, 0)));
    *intra_min_bpp      = SWFDIV(SWFMUL(inter_bpp, min_intra_bit_ratio), SWFSUB(SWFINIT(100, 0), min_intra_bit_ratio));
    *intra_max_bpp      = SWFDIV(SWFMUL(inter_bpp, max_intra_bit_ratio), SWFSUB(SWFINIT(100, 0), max_intra_bit_ratio));
    RC_LOG_FUNC(seq_param, RC_LOG_GOP, "min_intra_bit_ratio=%s intra_min_bpp=%s , max_intra_bit_ratio=%s intra_max_bpp=%s cfg=%d\n",
                SZ_FLOAT(min_intra_bit_ratio, 0), SZ_FLOAT(*intra_min_bpp, 1), SZ_FLOAT(max_intra_bit_ratio, 2), SZ_FLOAT(*intra_max_bpp, 3),
                seq_param->seq.frame_lv_advance_param.deflicker_param.deflicker_min_intra_bit_ratio);
}

static void rc_deflicker_cal_max_i_bpp_from_qp(seq_param_t *seq_param, FLOAT_T *intra_max_bpp_from_qp)
{
    rc_buf_model_t *          rc_buf                 = &seq_param->temp.rc_buf_model;
    frame_lv_advance_param_t *frame_lv_advance_param = &seq_param->seq.frame_lv_advance_param;
    r_model_group_t *         r_model_group          = &seq_param->temp.r_model_group;
    rc_grad_iqp_model_t *     iQP_model              = &seq_param->temp.iQP_model;
    int                       dec_qp_relax           = 3;
    int                       min_qp;

    min_qp = fw_util_max(frame_lv_advance_param->min_i_qp - dec_qp_relax,
                         rc_buf->pre_qp - dec_qp_relax - frame_lv_advance_param->deflicker_param.deflicker_max_ip_dec_qp);
    min_qp = min_qp < 1 ? 1 : min_qp;
    if (iQP_model->curr_gradient_cond)
    {
        *intra_max_bpp_from_qp = GradIQP_calc_bpp_from_qp(iQP_model, SWFINIT(min_qp, 0), iQP_model->pic_gradient);
    }
    else
    {
        *intra_max_bpp_from_qp = calc_bpp_from_qp(seq_param, &r_model_group->intra_model, SWFINIT(min_qp, 0));
    }
    RC_LOG_FUNC(seq_param, RC_LOG_GOP, "dec_qp_relax=%d min_qp=%d intra_max_bpp_from_qp=%s \n", dec_qp_relax, min_qp,
                SZ_FLOAT(*intra_max_bpp_from_qp, 0));
}

void alloc_gop_bit(seq_param_t *seq_param, pic_param_t *pic_param)
{
    u32                       i;
    r_model_group_t *         r_model_group          = &seq_param->temp.r_model_group;
    rc_grad_iqp_model_t *     iQP_model              = &seq_param->temp.iQP_model;
    FLOAT_T                   intra_max_bpp          = SWFINIT(0, 0);
    FLOAT_T                   intra_max_bpp_from_qp  = SWFINIT(0, 0);
    gop_param_t *             gop_param              = &seq_param->seq.gop_param;
    frame_lv_advance_param_t *frame_lv_advance_param = &seq_param->seq.frame_lv_advance_param;
    seq_pos_param_t *         seq_pos_param          = &seq_param->temp.seq_pos_param;

    if (gop_param->intra_period == 1)
    {
        r_model_group->intra_model.bpp = seq_param->temp.frame_seq_param.avg_bpp;
    }
    else
    {
        FLOAT_T anchor_qp;
        FLOAT_T gop_bpp;
        FLOAT_T ratio;
        FLOAT_T anchor_qp_I;
        int     ip_qp_delta = frame_lv_advance_param->ip_qp_delta_ada_enable ? seq_param->temp.pic_adapt_param.ip_qp_delta_ada : frame_lv_advance_param->ip_qp_delta;
        int     is_intra    = pic_param->init_in.frame_type == HOST_PIC_TYPE_P;
        FLOAT_T intra_min_bpp = SWFINIT(0, 0);

        if (frame_lv_advance_param->min_ip_model_bpp_ratio)
        {
            intra_min_bpp = SWFMUL(r_model_group->anchor_model->bpp, SWFINIT(frame_lv_advance_param->min_ip_model_bpp_ratio, 0));
        }
        if (seq_pos_param->curr_intraperiod_pos != 0 && frame_lv_advance_param->deflicker_param.deflicker_mode && is_intra)
        {
            rc_deflicker_calc_Ibit_range(seq_param, &intra_min_bpp, &intra_max_bpp);
            rc_deflicker_cal_max_i_bpp_from_qp(seq_param, &intra_max_bpp_from_qp);
            intra_min_bpp = FMIN(intra_min_bpp, intra_max_bpp_from_qp);
            RC_LOG_FUNC(seq_param, RC_LOG_GOP, "deflicker cal final intra_min_bpp =%s \n", SZ_FLOAT(intra_min_bpp, 0));
        }

        if (iQP_model->curr_gradient_cond && seq_pos_param->curr_intraperiod_pos == 0 && seq_pos_param->curr_idx_in_intraperiod == 1)
        {
            anchor_qp = SWFINIT(seq_param->temp.rc_buf_model.pre_qp, 0);
        }
        else
        {
            anchor_qp = calc_qp_from_bpp(seq_param, r_model_group->anchor_model, r_model_group->anchor_model->bpp);
        }

        if (ip_qp_delta == 0 || (seq_pos_param->curr_intraperiod_pos == 0 && seq_pos_param->curr_idx_in_intraperiod == 0))
        {
            anchor_qp_I = anchor_qp;
        }
        else
        {
            anchor_qp_I = SWFSUB(anchor_qp, SWFINIT(ip_qp_delta, 0));
        }

        if (iQP_model->curr_gradient_cond)
        {
            if (seq_pos_param->curr_intraperiod_pos == 0 && seq_pos_param->curr_idx_in_intraperiod == 0)
            {
                r_model_group->intra_model.bpp = calc_bpp_from_qp(seq_param, &r_model_group->intra_model, SWFADD(anchor_qp_I, SWFINIT(r_model_group->intra_model.dqp, 0)));
            }
            else
            {
                r_model_group->intra_model.bpp = GradIQP_calc_bpp_from_qp(iQP_model, SWFADD(anchor_qp_I, SWFINIT(r_model_group->intra_model.dqp, 0)), iQP_model->pic_gradient);
            }
            if (seq_pos_param->curr_intraperiod_pos != 0 && frame_lv_advance_param->deflicker_param.deflicker_mode && is_intra)
            {
                r_model_group->intra_model.bpp = FMAX(intra_min_bpp, r_model_group->intra_model.bpp);
            }
        }
        else
        {
            r_model_group->intra_model.bpp = calc_bpp_from_qp(seq_param, &r_model_group->intra_model, SWFADD(anchor_qp_I, SWFINIT(r_model_group->intra_model.dqp, 0)));
            r_model_group->intra_model.bpp = FMAX(intra_min_bpp, r_model_group->intra_model.bpp);
        }

        if (gop_param->intra_period == 0)
        {
            gop_bpp = SWFINIT(0, 0);
        }
        else
        {
            gop_bpp = SWFDIV(SWFMUL(r_model_group->intra_model.bpp, SWFINIT(gop_param->gop_size, 0)), SWFINIT(gop_param->intra_period, 0));
        }
        RC_LOG_FUNC(seq_param, RC_LOG_GOP, "anchor_qp=%s, intra_bpp=%s, cond:%d, anchor_qp_I=%s", SZ_FLOAT(anchor_qp, 0),
                    SZ_FLOAT(r_model_group->intra_model.bpp, 1), iQP_model->curr_gradient_cond, SZ_FLOAT(anchor_qp_I, 2));

        for (i = 0; i < gop_param->gop_size; i++)
        {
            r_model_t *model = &r_model_group->inter_model[i];

            model->bpp = calc_bpp_from_qp(seq_param, model, SWFADD(anchor_qp, SWFINIT(model->dqp, 0)));
            RC_LOG(seq_param, RC_LOG_GOP, "\tinter_bpp[%d]=%s, ", i, SZ_FLOAT(model->bpp, 0));
            if (model == r_model_group->anchor_model && gop_param->intra_period != 0)
            {
                gop_bpp = SWFADD(gop_bpp, SWFMUL(model->bpp, SWFSUB(SWFINIT(1, 0), SWFDIV(SWFINIT(gop_param->gop_size, 0), SWFINIT(gop_param->intra_period, 0)))));
            }
            else
            {
                gop_bpp = SWFADD(gop_bpp, model->bpp);
            }
        }

        if (iQP_model->curr_gradient_cond && seq_pos_param->curr_intraperiod_pos == 0 && seq_pos_param->curr_idx_in_intraperiod <= 1)
        {
            ratio = SWFINIT(1, 0);
        }
        else
        {
            ratio = SWFDIV(SWFMUL(seq_param->temp.frame_seq_param.avg_bpp, SWFINIT(gop_param->gop_size, 0)), gop_bpp);
        }
        if (seq_param->seq.frame_lv_param.rc_mode == AVBR || seq_param->seq.frame_lv_param.rc_mode == CVBR)
        {
            ratio = SWFDIV(SWFMUL(ratio, seq_param->temp.rc_buf_model.still_percent), SWFINIT(100, 0));
        }
        r_model_group->intra_model.bpp = SWFMUL(r_model_group->intra_model.bpp, ratio);

        RC_LOG(seq_param, RC_LOG_GOP, "avg_bpp=%s => gop_bpp=%s\n", SZ_FLOAT(seq_param->temp.frame_seq_param.avg_bpp, 0), SZ_FLOAT(gop_bpp, 1));
        RC_LOG(seq_param, RC_LOG_GOP, "ratio=%s => intra_bpp=%s, ", SZ_FLOAT(ratio, 0), SZ_FLOAT(r_model_group->intra_model.bpp, 1));
        for (i = 0; i < gop_param->gop_size; i++)
        {
            r_model_group->inter_model[i].bpp = SWFMUL(r_model_group->inter_model[i].bpp, ratio);
            RC_LOG(seq_param, RC_LOG_GOP, "inter_bpp[%d]=%s, ", i, SZ_FLOAT(r_model_group->inter_model[i].bpp, 0));
        }
    }
    RC_LOG(seq_param, RC_LOG_GOP, "\n");
}
