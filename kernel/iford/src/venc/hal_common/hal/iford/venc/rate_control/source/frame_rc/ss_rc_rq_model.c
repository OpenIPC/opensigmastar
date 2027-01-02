#include "ss_rc_rmodel.h"
#include "ss_rc_priv.h"
#include "../../../inc/ss_rc_internal.h"

#define SZ_FLOAT(x, i) FCONVERTtoS(x, seq_param->temp.sz_float[i])

static const s16 QP_to_QStep_AV1_Tbl[52] = {
    4,  10, 10, 10, 10,  10,  10,  10,  10,  13,  13,  17,  17,  20,  20,  24,  27,  31,  34,  38,  44,  48,  54,  61,   67,  77,
    87, 93, 105, 117, 131, 140, 156, 177, 187, 211, 237, 250, 280, 296, 330, 349, 389, 435, 461, 522, 559, 654, 717, 896, 1022, 1184,
};

static rc_grad_iqp_const_param_t grad_iqp_const_param_table[3] = {
    {.a = {.sig = -1280, .exp = -8}, .b = {.sig = 3072, .exp = -8}},
    {.a = {.sig = -1280, .exp = -8}, .b = {.sig = 3072, .exp = -8}},
    {.a = {.sig = -1280, .exp = -8}, .b = {.sig = 3072, .exp = -8}},
};

static void GradIQP_init_rq_model(seq_param_t *seq_param)
{
    FLOAT_T FVar1;

    seq_param->temp.iQP_model.const_param = grad_iqp_const_param_table + seq_param->seq.enc_param.codec_type;
    FVar1 = SWFINIT(0x100,0);
    seq_param->temp.iQP_model.pic_gradient = FVar1;
    FVar1 = SWFINIT(0x100,0);
    seq_param->temp.iQP_model.prevI_gradient = FVar1;
    FVar1 = SWFINIT(0x100,0);
    seq_param->temp.iQP_model.seq_param = seq_param;
    seq_param->temp.iQP_model.curr_gradient_cond = 0;
    seq_param->temp.iQP_model.currI_gradient_cond = 0;
    seq_param->temp.iQP_model.prev_gradient = FVar1;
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
        gpp = SWFINIT(1, -4);
    if (is_intra)
        bpp = SWFDIV(bpp, gpp);
    qp = SWFADD(SWFMUL(m->a, SWFLOG2_wPrecision(bpp, 24)), m->b);
    qp = FMINMAX(SWFINIT(0, 0), SWFINIT(51, 0), qp);
    if (is_intra)
    {
        RC_LOG_FUNC(seq_param, RC_LOG_RQ_MODEL, "..... bpp=%s gpp=%s a=%s b=%s", SZ_FLOAT(SWFMUL(bpp, gpp), 0), SZ_FLOAT(gpp, 1), SZ_FLOAT(seq_param->temp.r_model_group.intra_model.a, 2), SZ_FLOAT(seq_param->temp.r_model_group.intra_model.b, 3));
        RC_LOG(seq_param, RC_LOG_RQ_MODEL, "-->qp=%s\n", SZ_FLOAT(qp, 0));
    }
    else
        RC_LOG_FUNC(seq_param, RC_LOG_RQ_MODEL, "..... bpp=%s a=%s b=%s-->qp=%s\n", SZ_FLOAT(bpp, 0), SZ_FLOAT(m->a, 1), SZ_FLOAT(m->b, 2), SZ_FLOAT(qp, 3));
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
        return GradIQP_calc_bpp_from_qp(iQP_model, f_qp, iQP_model->pic_gradient);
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
    s32 qp_00;
    FLOAT_T FVar1;
    int iVar2;

    iVar2 = seq_param->seq.enc_param.codec_type;
    qp_00 = SWFINT(qp);
    iVar2 = rc_calc_lambda_from_rdq_model(&seq_param->temp.rdq_model_group,iVar2,qp_00,low_precision);
    FVar1 = SWFINIT(iVar2,0);
    return FVar1;
}

int use_lambda_from_model(seq_param_t *seq_param, int is_intra)
{
    int iVar1;

    iVar1 = seq_param->temp.rdq_model_group.cur_lambda_cal_alg;
    if (iVar1 != 1)
    {
        if (iVar1 != 2)
            return 0;
        if (is_intra == 0)
            return 0;
    }
    if (seq_param->seq.enc_param.codec_type != 0)
        return 1;
    return (u32)(0 < seq_param->temp.seq_pos_param.curr_intraperiod_pos);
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
    FLOAT_T FVar1;
    s32 sig;
    char *v2;
    char *v3;
    char *v4;
    char *v5;
    s32 exp;
    u32 uVar2;
    int iVar3;
    int iVar4;
    char rc_log_buf[256];

    uVar2 = seq_param->seq.enc_param.pic_width;
    if (uVar2 < 0xa00)
    {
        if (0x59f < uVar2)
            goto LAB_6002de78;
    LAB_6002dfd0:
        FVar1 = SWFINIT(-0x34d,-8);
        exp = -8;
        seq_param->temp.r_model_group.intra_model.a = FVar1;
        sig = 0x1113;
    }
    else
    {
        if (seq_param->seq.enc_param.pic_height < 0x5a0)
        {
        LAB_6002de78:
            if (seq_param->seq.enc_param.pic_height < 0xa00)
                goto LAB_6002dfd0;
        }
        FVar1 = SWFINIT(-5,0);
        exp = 0;
        seq_param->temp.r_model_group.intra_model.a = FVar1;
        sig = 0xc;
    }
    FVar1 = SWFINIT(sig,exp);
    seq_param->temp.r_model_group.intra_rq_init.intra_init_idx = 0;
    seq_param->temp.r_model_group.intra_model.b = FVar1;
    FVar1 = SWFINIT(0x26,0);
    seq_param->temp.r_model_group.intra_rq_init.last_qp = FVar1;
    FVar1 = SWFINIT(1,0);
    seq_param->temp.r_model_group.intra_rq_init.last_bpp = FVar1;
    FVar1 = SWFINIT(0,0);
    seq_param->temp.r_model_group.intra_model.avg_skip_rate = FVar1;
    FVar1 = SWFINIT(0,0);
    seq_param->temp.r_model_group.intra_model.model_stable = 0;
    seq_param->temp.r_model_group.intra_model.pre_skip_rate = FVar1;
    iVar4 = 0;
    do
    {
        FVar1 = SWFINIT(-0x200,-8);
        iVar3 = iVar4 + 1;
        *(FLOAT_T *)(seq_param->temp.r_model_group.inter_model + iVar4) = FVar1;
        FVar1 = SWFINIT(0x1533,-8);
        seq_param->temp.r_model_group.inter_model[iVar4].b = FVar1;
        FVar1 = SWFINIT(0,0);
        seq_param->temp.r_model_group.inter_model[iVar4].avg_skip_rate = FVar1;
        FVar1 = SWFINIT(0,0);
        seq_param->temp.r_model_group.inter_model[iVar4].pre_skip_rate = FVar1;
        seq_param->temp.r_model_group.inter_model[iVar4].model_stable = 0;
        iVar4 = iVar3;
    } while (iVar3 != 8);
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if ((int)(rc_log_ctrl << 0x1f) < 0)
    {
        iVar4 = seq_param->seq.enc_param.codec_type;
        v2 = FCONVERTtoS(seq_param->temp.r_model_group.intra_model.a, seq_param->temp.sz_float[0]);
        v3 = FCONVERTtoS(seq_param->temp.r_model_group.intra_model.b, seq_param->temp.sz_float[1]);
        v4 = FCONVERTtoS(seq_param->temp.r_model_group.inter_model[0].a, seq_param->temp.sz_float[2]);
        v5 = FCONVERTtoS(seq_param->temp.r_model_group.inter_model[0].b, seq_param->temp.sz_float[3]);
        iVar4 = CamOsSnprintf(rc_log_buf,0x100, "    %-24s: codec_type %d  intra_model(%s,%s)  inter_model(%s,%s)\n", "init_rq_model",iVar4,v2,v3,v4,v5);
        if (0xff < iVar4)
        {
            rc_log_buf[0xff] = 0;
            rc_log_buf[0xfe] = '\n';
        }
        CamOsPrintString(rc_log_buf);
    }
    init_qp_filter(seq_param);
    seq_param->temp.rc_unstable_flag = 1;
    seq_param->temp.r_model_group.model_qp_offset = 0;
    reset_r_model_bpp_dqp(seq_param);
}

static void update_rq_model(seq_param_t *seq_param, FLOAT_T bpp, FLOAT_T qp)
{
    FLOAT_T FVar1;
    FLOAT_T FVar2;
    FLOAT_T FVar3;
    int iVar4;
    FLOAT_T FVar5;
    char *pcVar6;
    char *pcVar7;
    char *pcVar8;
    char *pcVar9;
    FLOAT_T x;

    __typeof__(((r_model_t *)0)->a) *paVar10;
    int iVar11;
    r_model_t *m;
    r_model_group_t *prVar12;
    FLOAT_T gpp;
    FLOAT_T qp_est;
    FLOAT_T error;
    FLOAT_T log2r;
    FLOAT_T gain;
    char rc_log_buf[256];
    gpp = seq_param->temp.iQP_model.pic_gradient;
    m = seq_param->temp.r_model_group.curr_model;
    prVar12 = &seq_param->temp.r_model_group;
    FVar1 = SWFINIT(0x4000,-0x10);
    if (((r_model_group_t *)m == prVar12) && (seq_param->temp.iQP_model.curr_gradient_cond != 0))
    {
        paVar10 = (__typeof__(((r_model_t *)0)->a) *)seq_param->temp.iQP_model.const_param;
        m->a = *paVar10;
        seq_param->temp.r_model_group.intra_model.b = (__typeof__(((r_model_t *)0)->b))paVar10[1];
    }
    else if ((seq_param->temp.seq_pos_param.curr_intraperiod_pos == 0) && (seq_param->temp.seq_pos_param.curr_idx_in_intraperiod == 0))
    {
        m->a = *(__typeof__(((r_model_t *)0)->a) *)seq_param->temp.iQP_model.const_param ;
        m->b = *(__typeof__(((r_model_t *)0)->b) *) &(seq_param->temp.iQP_model.const_param)->b;
    }
    FVar2 = calc_qp_from_bpp(seq_param,m,bpp);
    FVar3 = SWFINIT(1,-4);
    iVar4 = FGT(FVar3,gpp);
    if (iVar4 != 0)
        gpp = SWFINIT(1,-4);
    if ((r_model_group_t *)m == prVar12)
    {
        FVar3 = SWFDIV(bpp,gpp);
        log2r = SWFLOG2_wPrecision(FVar3,0x18);
        iVar4 = seq_param->temp.r_model_group.intra_rq_init.intra_init_idx;
        if (iVar4 == 0)
        {
            seq_param->temp.r_model_group.intra_rq_init.last_qp = qp;
            seq_param->temp.r_model_group.intra_rq_init.last_bpp = log2r;
            seq_param->temp.r_model_group.intra_rq_init.intra_init_idx = 1;
        }
        else if (iVar4 == 1)
        {
            seq_param->temp.r_model_group.intra_rq_init.intra_init_idx = 2;
            FVar3 = SWFSUB(seq_param->temp.r_model_group.intra_rq_init.last_qp,qp);
            FVar3 = FABS(FVar3);
            FVar5 = SWFINIT(1,0);
            iVar4 = FGT(FVar3,FVar5);
            if (iVar4 != 0)
            {
                FVar1 = SWFSUB(seq_param->temp.r_model_group.intra_rq_init.last_qp,qp);
                FVar3 = SWFSUB(seq_param->temp.r_model_group.intra_rq_init.last_bpp,log2r);
                FVar1 = SWFDIV(FVar1,FVar3);
                m->a = FVar1;
                FVar1 = SWFINIT(-0xf,-1);
                FVar3 = SWFINIT(-6,-1);
                FVar1 = FMINMAX(FVar1,FVar3,m->a);
                m->a = FVar1;
                FVar1 = SWFMUL(FVar1,log2r);
                FVar1 = SWFSUB(qp,FVar1);
                m->b = FVar1;
                FVar1 = SWFSUB(qp,FVar2);
                rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
                if ((int)(rc_log_ctrl << 0x1e) < 0)
                {
                    pcVar6 = FCONVERTtoS(m->a,seq_param->temp.sz_float[0]);
                    pcVar7 = FCONVERTtoS(m->b,seq_param->temp.sz_float[1]);
                    pcVar8 = FCONVERTtoS(seq_param->temp.r_model_group.intra_rq_init.last_bpp, seq_param->temp.sz_float[2]);
                    pcVar9 = FCONVERTtoS(seq_param->temp.r_model_group.intra_rq_init.last_qp, seq_param->temp.sz_float[3]);
                    iVar4 = CamOsSnprintf(rc_log_buf,0x100, "    %-24s: init_intra_update a=%s, b=%s, last_log2bpp=%s, last_qp=%s, " ,"update_rq_model",pcVar6,pcVar7,pcVar8,pcVar9);
                    if (0xff < iVar4)
                    {
                        rc_log_buf[0xfe] = '\n';
                        rc_log_buf[0xff] = 0;
                    }
                    CamOsPrintString(rc_log_buf);
                }
                rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
                if ((int)(rc_log_ctrl << 0x1e) < 0)
                {
                    pcVar6 = FCONVERTtoS(log2r,seq_param->temp.sz_float[0]);
                    pcVar7 = FCONVERTtoS(qp,seq_param->temp.sz_float[1]);
                    pcVar8 = FCONVERTtoS(FVar2,seq_param->temp.sz_float[2]);
                    pcVar9 = FCONVERTtoS(FVar1,seq_param->temp.sz_float[3]);
                    iVar4 = CamOsSnprintf(rc_log_buf,0x100,"log2bpp=%s, qp=%s, qp_est=%s, error=%s \n",pcVar6, pcVar7,pcVar8,pcVar9);
                    if (0xff < iVar4)
                    {
                        rc_log_buf[0xfe] = '\n';
                        rc_log_buf[0xff] = 0;
                    }
                    CamOsPrintString(rc_log_buf);
                }
                FVar2 = FABS(FVar1);
                FVar3 = SWFINIT(3,0);
                iVar4 = FGT(FVar2,FVar3);
                (seq_param->temp.r_model_group.curr_model)->model_stable = (u32)(iVar4 == 0);
                rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
                if (-1 < (int)(rc_log_ctrl << 0x1e))
                    return;
                FVar1 = FABS(FVar1);
                goto LAB_6002d3cc;
            }
        }
    }
    else
        log2r = SWFLOG2_wPrecision(bpp,0x18);
    FVar3 = SWFMUL(log2r,log2r);
    FVar5 = SWFINIT(1,0);
    FVar3 = SWFADD(FVar3,FVar5);
    FVar3 = SWFDIV(FVar1,FVar3);
    FVar5 = SWFSUB(qp,FVar2);
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if ((int)(rc_log_ctrl << 0x1e) < 0)
    {
        pcVar6 = FCONVERTtoS(qp,seq_param->temp.sz_float[0]);
        pcVar7 = FCONVERTtoS(FVar2,seq_param->temp.sz_float[1]);
        pcVar8 = FCONVERTtoS(bpp,seq_param->temp.sz_float[2]);
        pcVar9 = FCONVERTtoS(FVar5,seq_param->temp.sz_float[3]);
        iVar4 = CamOsSnprintf(rc_log_buf,0x100,"    %-24s: qp=%s, qp_est=%s, bpp=%s, error=%s, ", "update_rq_model",pcVar6,pcVar7,pcVar8,pcVar9);
        if (0xff < iVar4)
        {
            rc_log_buf[0xfe] = '\n';
            rc_log_buf[0xff] = 0;
        }
        CamOsPrintString(rc_log_buf);
    }
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if ((int)(rc_log_ctrl << 0x1e) < 0)
    {
        pcVar6 = FCONVERTtoS(FVar3,seq_param->temp.sz_float[0]);
        iVar4 = CamOsSnprintf(rc_log_buf,0x100,"gain=%s, ",pcVar6);
        if (0xff < iVar4)
        {
            rc_log_buf[0xfe] = '\n';
            rc_log_buf[0xff] = 0;
        }
        CamOsPrintString(rc_log_buf);
    }
    FVar2 = SWFMUL(FVar3,FVar5);
    FVar2 = SWFMUL(FVar2,log2r);
    FVar2 = SWFADD(m->a,FVar2);
    m->a = FVar2;
    if ((r_model_group_t *)m == prVar12)
    {
        FVar3 = SWFINIT(-0xf,-1);
        FVar2 = SWFINIT(-6,-1);
        x = m->a;
    }
    else
    {
        FVar3 = SWFINIT(-4,0);
        FVar2 = SWFINIT(-2,0);
        x = m->a;
    }
    FVar2 = FMINMAX(FVar3,FVar2,x);
    m->a = FVar2;
    FVar2 = SWFMUL(m->a,log2r);
    FVar2 = SWFSUB(qp,FVar2);
    FVar3 = SWFINIT(1,0);
    FVar3 = SWFSUB(FVar3,FVar1);
    FVar3 = SWFMUL(FVar3,m->b);
    FVar1 = SWFMUL(FVar1,FVar2);
    FVar1 = SWFADD(FVar3,FVar1);
    m->b = FVar1;
    FVar1 = SWFINIT(2,0);
    FVar2 = FABS(FVar5);
    iVar4 = FGT(FVar1,FVar2);
    m->model_stable = iVar4;
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if ((int)(rc_log_ctrl << 0x1e) < 0)
    {
        pcVar6 = FCONVERTtoS(m->a,seq_param->temp.sz_float[0]);
        pcVar7 = FCONVERTtoS(m->b,seq_param->temp.sz_float[1]);
        iVar4 = CamOsSnprintf(rc_log_buf,0x100,"a=%s, b=%s\n",pcVar6,pcVar7);
        if (0xff < iVar4)
        {
            rc_log_buf[0xfe] = '\n';
            rc_log_buf[0xff] = 0;
        }
        CamOsPrintString(rc_log_buf);
    }
    if ((r_model_group_t *)m != prVar12)
        return;
    FVar1 = FABS(FVar5);
    FVar2 = SWFINIT(3,0);
    iVar4 = FGT(FVar1,FVar2);
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    iVar11 = rc_log_ctrl << 0x1e;
    seq_param->temp.r_model_group.intra_model.model_stable = (u32)(iVar4 == 0);
    if (-1 < iVar11)
        return;
    FVar1 = FABS(FVar5);
LAB_6002d3cc:
    pcVar6 = FCONVERTtoS(FVar1,seq_param->temp.sz_float[0]);
    iVar4 = CamOsSnprintf(rc_log_buf,0x100,"intra rq |error|=%s, thred=%d, model_stable=%d\n",pcVar6,3 ,(seq_param->temp.r_model_group.curr_model)->model_stable);
    if (0xff < iVar4)
    {
        rc_log_buf[0xfe] = '\n';
        rc_log_buf[0xff] = 0;
    }
    CamOsPrintString(rc_log_buf);
}

void init_rc_models(seq_param_t *seq_param)
{
    init_rq_model(seq_param);
    rc_init_rdq_model(&seq_param->temp.rdq_model_group,seq_param->seq.enc_param.codec_type, seq_param->seq.enc_advance_param.lambda_cal_alg);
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
    FLOAT_T FVar1;
    s32 sVar2;
    FLOAT_T FVar3;
    int codec_type;
    u64 uVar4;
    FLOAT_T QP2QSTEP[6];

    codec_type = seq_param->seq.enc_param.codec_type;
    GradIQP_check_rq_model(&seq_param->temp.iQP_model,bpp,avg_qp,seq_param->temp.iQP_model.pic_gradient, (u32)((r_model_group_t *)seq_param->temp.r_model_group.curr_model == &seq_param->temp.r_model_group));
    update_qp_filter(seq_param,avg_qp);
    FVar1 = SWFINIT(pic_grad_ex_curr,-4);
    seq_param->temp.iQP_model.pic_gradient = FVar1;
    update_rq_model(seq_param,bpp,avg_qp);
    if ((seq_param->temp.rdq_model_group.cur_lambda_cal_alg != 0) && ((codec_type != 0 || (0 < seq_param->temp.seq_pos_param.curr_intraperiod_pos))))
    {
        sVar2 = SWFINT(avg_qp);
        if (codec_type == 0)
        {
            FVar1 = SWFINIT((int)QP_to_QStep_AV1_Tbl[sVar2],0);
        }
        else if (codec_type == 1)
        {
            FVar1 = SWFINIT(0xe,0);
            FVar1 = SWFADD(avg_qp,FVar1);
            FVar3 = SWFINIT(6,0);
            FVar1 = SWFDIV(FVar1,FVar3);
            FVar1 = SWFPOW2_wPrecision(FVar1,5);
        }
        else
        {
            QP2QSTEP[0] = SWFINIT(0x5000,-0xf);
            QP2QSTEP[1] = SWFINIT(0x5800,-0xf);
            QP2QSTEP[2] = SWFINIT(0x6800,-0xf);
            QP2QSTEP[3] = SWFINIT(0x7000,-0xf);
            QP2QSTEP[4] = SWFINIT(0x4000,-0xe);
            QP2QSTEP[5] = SWFINIT(0x4800,-0xe);
            uVar4 = (((u64)(u32)((int)(sVar2) % (int)(6)) << 32) | (u32)((int)(sVar2) / (int)(6)));
            FVar3 = QP2QSTEP[(int)(uVar4 >> 0x20)];
            FVar1 = SWFINIT(sVar2 / 6 + 3,0);
            FVar1 = SWFPOW2_wPrecision(FVar1,5);
            FVar1 = SWFMUL(FVar3,FVar1);
        }
        sVar2 = SWFINT(avg_qp);
        rc_update_rdq_model(&seq_param->temp.rdq_model_group,dpp,bpp,FVar1,codec_type,sVar2);
        return;
    }
}

static void rc_deflicker_calc_Ibit_range(seq_param_t *seq_param, pic_param_t *pic_param, FLOAT_T *intra_min_bpp, FLOAT_T *intra_max_bpp)
{
    FLOAT_T FVar1;
    FLOAT_T FVar2;
    FLOAT_T FVar3;
    u32 uVar4;
    char *pcVar5;
    char *pcVar6;
    s32 sVar7;
    FLOAT_T FVar8;
    FLOAT_T FVar9;
    char *v3;
    char *v4;
    FLOAT_T FVar10;
    u32 v2;
    u32 uVar11;
    int iVar12;
    u32 v2_00;
    FLOAT_T inter_bpp;
    FLOAT_T inter_frame_left;
    FLOAT_T min_intra_bit_ratio;
    FLOAT_T max_intra_bit_ratio;
    FLOAT_T md_factor;
    FLOAT_T grad_ratio;
    FLOAT_T base_ratio;
    FLOAT_T base_ratio_add;
    FLOAT_T f_md_info;
    char rc_log_buf[256];

    uVar11 = seq_param->seq.frame_lv_advance_param.quality_style;
    FVar10 = seq_param->temp.iQP_model.pic_gradient;
    FVar1 = SWFINIT(0xb3,-8);
    FVar2 = SWFINIT(pic_param->init_in.md_percentage,0);
    FVar2 = SWFMUL(FVar2,FVar1);
    FVar3 = SWFINIT(1,0);
    FVar1 = SWFSUB(FVar3,FVar1);
    FVar1 = SWFMUL(seq_param->temp.frame_seq_param.seq_md_percentage,FVar1);
    FVar1 = SWFADD(FVar2,FVar1);
    uVar4 = SWFINT(FVar1);
    FVar2 = SWFINIT(seq_param->seq.gop_param.intra_period,0);
    FVar3 = SWFINIT(seq_param->seq.gop_param.gop_size,0);
    FVar2 = SWFDIV(FVar2,FVar3);
    inter_bpp = SWFINIT(0,0);
    SWFINIT(0,0);
    FVar3 = SWFINIT(0,0);
    intra_max_bpp->sig = FVar3.sig;
    intra_max_bpp->exp = FVar3.exp;
    if (100 < uVar4)
        return;
    for (v2 = 0; v2 < seq_param->seq.gop_param.gop_size; v2 = v2 + 1)
    {
        inter_frame_left = FVar2;
        if (v2 == 0)
        {
            FVar3 = SWFINIT(1,0);
            inter_frame_left = SWFSUB(FVar2,FVar3);
        }
        FVar3 = SWFMUL(seq_param->temp.r_model_group.inter_model[v2].bpp,inter_frame_left);
        inter_bpp = SWFADD(inter_bpp,FVar3);
        rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
        if ((int)(rc_log_ctrl << 0x1c) < 0)
        {
            pcVar5 = FCONVERTtoS(inter_bpp,seq_param->temp.sz_float[0]);
            pcVar6 = FCONVERTtoS(seq_param->temp.r_model_group.inter_model[v2].bpp, seq_param->temp.sz_float[1]);
            sVar7 = SWFINT(inter_frame_left);
            iVar12 = CamOsSnprintf(rc_log_buf,0x100, "    %-24s: inter_bpp=%s,inter_bpp[%d]=%s, inter_frame_left=%d\n", "rc_deflicker_calc_Ibit_range",pcVar5,v2,pcVar6,sVar7);
            if (0xff < iVar12)
            {
                rc_log_buf[0xfe] = '\n';
                rc_log_buf[0xff] = 0;
            }
            CamOsPrintString(rc_log_buf);
        }
    }
    if ((int)uVar4 < 8)
    {
        FVar2 = SWFINIT(8,0);
        FVar2 = SWFSUB(FVar2,FVar1);
        FVar3 = SWFINIT(8,0);
        FVar2 = SWFDIV(FVar2,FVar3);
    }
    else
        FVar2 = SWFINIT(0,0);
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if ((int)(rc_log_ctrl << 0x1c) < 0)
    {
        iVar12 = pic_param->init_in.md_percentage;
        pcVar5 = FCONVERTtoS(FVar1,seq_param->temp.sz_float[0]);
        pcVar6 = FCONVERTtoS(FVar2,seq_param->temp.sz_float[1]);
        iVar12 = CamOsSnprintf(rc_log_buf,0x100, "    %-24s: md_percentage=%d,md_level=%s, md_factor=%s\n", "rc_deflicker_calc_Ibit_range",iVar12,pcVar5,pcVar6);
        if (0xff < iVar12)
        {
            rc_log_buf[0xfe] = '\n';
            rc_log_buf[0xff] = 0;
        }
        CamOsPrintString(rc_log_buf);
    }
    sVar7 = fw_util_max(0,uVar11 - 1);
    base_ratio = SWFINIT(sVar7 * 5 + 10,0);
    if (seq_param->seq.frame_lv_advance_param.deflicker_min_intra_bit_ratio_ex != 0)
    {
        FVar3 = SWFINIT(7,0);
        FVar8 = SWFINIT(1,0);
        FVar9 = SWFINIT(1,-3);
        FVar9 = SWFMUL(FVar1,FVar9);
        FVar8 = SWFADD(FVar8,FVar9);
        FVar8 = SWFLOG2_wPrecision(FVar8,0x18);
        FVar3 = SWFSUB(FVar3,FVar8);
        FVar8 = SWFINIT(seq_param->seq.frame_lv_advance_param.deflicker_min_intra_bit_ratio_ex,-1);
        FVar3 = SWFMUL(FVar3,FVar8);
        rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
        if ((int)(rc_log_ctrl << 0x1c) < 0)
        {
            pcVar5 = FCONVERTtoS(FVar1,seq_param->temp.sz_float[0]);
            v2_00 = seq_param->seq.frame_lv_advance_param.deflicker_min_intra_bit_ratio_ex;
            pcVar6 = FCONVERTtoS(FVar3,seq_param->temp.sz_float[1]);
            iVar12 = CamOsSnprintf(rc_log_buf,0x100,"    %-24s: f_md_info=%s,cfg=%d, base_ratio_add=%s\n", "rc_deflicker_calc_Ibit_range",pcVar5,v2_00,pcVar6);
            if (0xff < iVar12)
            {
                rc_log_buf[0xfe] = '\n';
                rc_log_buf[0xff] = 0;
            }
            CamOsPrintString(rc_log_buf);
        }
        base_ratio = SWFADD(base_ratio,FVar3);
    }
    sVar7 = SWFINT(FVar10);
    if (sVar7 < 0x19)
    {
        sVar7 = SWFINT(FVar10);
        iVar12 = 0;
        if (9 < sVar7)
        {
            FVar1 = SWFINIT(10,0);
            FVar1 = SWFSUB(FVar10,FVar1);
            FVar3 = SWFINIT(0xf,0);
            FVar1 = SWFDIV(FVar1,FVar3);
            FVar3 = SWFINIT(uVar11 * 5,0);
            FVar1 = SWFMUL(FVar1,FVar3);
            goto LAB_6002cee2;
        }
    }
    else
        iVar12 = uVar11 * 5;
    FVar1 = SWFINIT(iVar12,0);
LAB_6002cee2:
    FVar3 = SWFINIT(seq_param->seq.frame_lv_advance_param.deflicker_min_intra_bit_ratio * 5,0);
    FVar3 = SWFADD(FVar1,FVar3);
    FVar2 = SWFMUL(FVar3,FVar2);
    FVar2 = SWFADD(base_ratio,FVar2);
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if ((int)(rc_log_ctrl << 0x1c) < 0)
    {
        pcVar5 = FCONVERTtoS(base_ratio,seq_param->temp.sz_float[0]);
        pcVar6 = FCONVERTtoS(FVar1,seq_param->temp.sz_float[1]);
        iVar12 = CamOsSnprintf(rc_log_buf,0x100,"    %-24s: base_ratio=%s grad_ratio=%s\n", "rc_deflicker_calc_Ibit_range",pcVar5,pcVar6);
        if (0xff < iVar12)
        {
            rc_log_buf[0xfe] = '\n';
            rc_log_buf[0xff] = 0;
        }
        CamOsPrintString(rc_log_buf);
    }
    FVar1 = SWFINIT(10,0);
    FVar3 = SWFINIT(0x50,0);
    FVar1 = FMINMAX(FVar1,FVar3,FVar2);
    FVar2 = SWFINIT(0x50,0);
    FVar3 = SWFINIT(0x28,0);
    FVar3 = SWFADD(FVar1,FVar3);
    FVar2 = FMINMAX(FVar1,FVar2,FVar3);
    FVar3 = SWFMUL(inter_bpp,FVar1);
    FVar10 = SWFINIT(100,0);
    FVar10 = SWFSUB(FVar10,FVar1);
    FVar3 = SWFDIV(FVar3,FVar10);
    intra_min_bpp->sig = FVar3.sig;
    intra_min_bpp->exp = FVar3.exp;
    FVar3 = SWFMUL(inter_bpp,FVar2);
    FVar10 = SWFINIT(100,0);
    FVar10 = SWFSUB(FVar10,FVar2);
    FVar3 = SWFDIV(FVar3,FVar10);
    intra_max_bpp->sig = FVar3.sig;
    intra_max_bpp->exp = FVar3.exp;
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if ((int)(rc_log_ctrl << 0x1c) < 0)
    {
        pcVar5 = FCONVERTtoS(FVar1,seq_param->temp.sz_float[0]);
        pcVar6 = FCONVERTtoS(*intra_min_bpp,seq_param->temp.sz_float[1]);
        v3 = FCONVERTtoS(FVar2,seq_param->temp.sz_float[2]);
        v4 = FCONVERTtoS(*intra_max_bpp,seq_param->temp.sz_float[3]);
        iVar12 = CamOsSnprintf(rc_log_buf,0x100, "    %-24s: min_intra_bit_ratio=%s intra_min_bpp=%s , max_intra_bit_ratio=%s intra_max_bpp=%s cfg=%d\n" ,"rc_deflicker_calc_Ibit_range",pcVar5,pcVar6,v3,v4, seq_param->seq.frame_lv_advance_param.deflicker_min_intra_bit_ratio);
        if (0xff < iVar12)
        {
            rc_log_buf[0xfe] = '\n';
            rc_log_buf[0xff] = 0;
        }
        CamOsPrintString(rc_log_buf);
    }
}

static void rc_deflicker_cal_max_i_bpp_from_qp(seq_param_t *seq_param, FLOAT_T *intra_max_bpp_from_qp)
{
    s32 sig;
    FLOAT_T FVar1;
    char *v3;
    int iVar2;
    char rc_log_buf[256];

    sig = fw_util_max(seq_param->seq.frame_lv_advance_param.min_i_qp - 3, (seq_param->temp.rc_buf_model.pre_qp - seq_param->seq.frame_lv_advance_param.deflicker_max_ip_dec_qp) + -3);
    if (sig < 1)
        sig = 1;
    if (seq_param->temp.iQP_model.curr_gradient_cond == 0)
    {
        FVar1 = SWFINIT(sig,0);
        FVar1 = calc_bpp_from_qp(seq_param,&seq_param->temp.r_model_group.intra_model,FVar1);
    }
    else
    {
        FVar1 = SWFINIT(sig,0);
        FVar1 = GradIQP_calc_bpp_from_qp(&seq_param->temp.iQP_model,FVar1,seq_param->temp.iQP_model.pic_gradient);
    }
    intra_max_bpp_from_qp->sig = FVar1.sig;
    intra_max_bpp_from_qp->exp = FVar1.exp;
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if ((int)(rc_log_ctrl << 0x1c) < 0)
    {
        v3 = FCONVERTtoS(*intra_max_bpp_from_qp,seq_param->temp.sz_float[0]);
        iVar2 = CamOsSnprintf(rc_log_buf,0x100, "    %-24s: dec_qp_relax=%d min_qp=%d intra_max_bpp_from_qp=%s \n", "rc_deflicker_cal_max_i_bpp_from_qp",3,sig,v3);
        if (0xff < iVar2)
        {
            rc_log_buf[0xfe] = '\n';
            rc_log_buf[0xff] = 0;
        }
        CamOsPrintString(rc_log_buf);
    }
}

void alloc_gop_bit(seq_param_t *seq_param, pic_param_t *pic_param)
{
    int iVar1;
    u32 sig;
    FLOAT_T FVar2;
    char *pcVar3;
    FLOAT_T FVar4;
    s32 sig_00;
    char *pcVar5;
    char *v4;
    u32 sig_01;
    FLOAT_T FVar6;
    FLOAT_T y;
    r_model_t *prVar7;
    r_model_group_t *m;
    u32 uVar8;
    FLOAT_T intra_max_bpp;
    FLOAT_T intra_max_bpp_from_qp;
    FLOAT_T anchor_qp;
    FLOAT_T gop_bpp;
    FLOAT_T ratio;
    FLOAT_T anchor_qp_I;
    FLOAT_T intra_min_bpp;
    char rc_log_buf[256];

    intra_max_bpp = SWFINIT(0,0);
    intra_max_bpp_from_qp = SWFINIT(0,0);
    if (seq_param->seq.gop_param.intra_period == 1)
    {
        seq_param->temp.r_model_group.intra_model.bpp = seq_param->temp.frame_seq_param.avg_bpp;
        goto LAB_6002e1f8;
    }
    intra_min_bpp = SWFINIT(0,0);
    sig = seq_param->seq.frame_lv_advance_param.min_ip_model_bpp_ratio;
    if (sig != 0)
    {
        prVar7 = seq_param->temp.r_model_group.anchor_model;
        FVar2 = SWFINIT(sig,0);
        intra_min_bpp = SWFMUL(prVar7->bpp,FVar2);
    }
    if (((seq_param->temp.seq_pos_param.curr_intraperiod_pos != 0) && (seq_param->seq.frame_lv_advance_param.deflicker_mode != 0)) && (pic_param->init_in.is_intra != 0))
    {
        rc_deflicker_calc_Ibit_range(seq_param,pic_param,&intra_min_bpp,&intra_max_bpp);
        rc_deflicker_cal_max_i_bpp_from_qp(seq_param,&intra_max_bpp_from_qp);
        intra_min_bpp = FMIN(intra_min_bpp,intra_max_bpp_from_qp);
        rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
        if ((int)(rc_log_ctrl << 0x1c) < 0)
        {
            pcVar3 = FCONVERTtoS(intra_min_bpp,seq_param->temp.sz_float[0]);
            iVar1 = CamOsSnprintf(rc_log_buf,0x100,"    %-24s: deflicker cal final intra_min_bpp =%s \n", "alloc_gop_bit",pcVar3);
            if (0xff < iVar1)
            {
                rc_log_buf[0xfe] = '\n';
                rc_log_buf[0xff] = 0;
            }
            CamOsPrintString(rc_log_buf);
        }
    }
    if (((seq_param->temp.iQP_model.curr_gradient_cond == 0) || (seq_param->temp.seq_pos_param.curr_intraperiod_pos != 0)) || (seq_param->temp.seq_pos_param.curr_idx_in_intraperiod != 1))
    {
        prVar7 = seq_param->temp.r_model_group.anchor_model;
        FVar2 = calc_qp_from_bpp(seq_param,prVar7,prVar7->bpp);
    }
    else
        FVar2 = SWFINIT(seq_param->temp.rc_buf_model.pre_qp,0);
    iVar1 = pic_param->init_in.ip_qp_delta;
    anchor_qp_I = FVar2;
    if (iVar1 != 0)
    {
        FVar4 = SWFINIT(iVar1,0);
        anchor_qp_I = SWFSUB(FVar2,FVar4);
    }
    m = &seq_param->temp.r_model_group;
    sig_00 = seq_param->temp.r_model_group.intra_model.dqp;
    if (seq_param->temp.iQP_model.curr_gradient_cond == 0)
    {
        FVar4 = SWFINIT(sig_00,0);
        FVar4 = SWFADD(anchor_qp_I,FVar4);
        FVar4 = calc_bpp_from_qp(seq_param,&m->intra_model,FVar4);
        seq_param->temp.r_model_group.intra_model.bpp = FVar4;
    LAB_6002e362:
        FVar4 = FMAX(intra_min_bpp,FVar4);
        seq_param->temp.r_model_group.intra_model.bpp = FVar4;
    }
    else
    {
        if ((seq_param->temp.seq_pos_param.curr_intraperiod_pos == 0) && (seq_param->temp.seq_pos_param.curr_idx_in_intraperiod == 0))
        {
            FVar4 = SWFINIT(sig_00,0);
            FVar4 = SWFADD(anchor_qp_I,FVar4);
            FVar4 = calc_bpp_from_qp(seq_param,&m->intra_model,FVar4);
        }
        else
        {
            FVar4 = SWFINIT(sig_00,0);
            FVar4 = SWFADD(anchor_qp_I,FVar4);
            FVar4 = GradIQP_calc_bpp_from_qp(&seq_param->temp.iQP_model,FVar4,seq_param->temp.iQP_model.pic_gradient );
        }
        seq_param->temp.r_model_group.intra_model.bpp = FVar4;
        if (((seq_param->temp.seq_pos_param.curr_intraperiod_pos != 0) && (seq_param->seq.frame_lv_advance_param.deflicker_mode != 0)) && (pic_param->init_in.is_intra != 0))
        {
            FVar4 = seq_param->temp.r_model_group.intra_model.bpp;
            goto LAB_6002e362;
        }
    }
    if (seq_param->seq.gop_param.intra_period == 0)
    {
        gop_bpp = SWFINIT(0,0);
    }
    else
    {
        FVar4 = SWFINIT(seq_param->seq.gop_param.gop_size,0);
        FVar4 = SWFMUL(seq_param->temp.r_model_group.intra_model.bpp,FVar4);
        FVar6 = SWFINIT(seq_param->seq.gop_param.intra_period,0);
        gop_bpp = SWFDIV(FVar4,FVar6);
    }
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if ((int)(rc_log_ctrl << 0x1c) < 0)
    {
        pcVar3 = FCONVERTtoS(FVar2,seq_param->temp.sz_float[0]);
        pcVar5 = FCONVERTtoS(seq_param->temp.r_model_group.intra_model.bpp, seq_param->temp.sz_float[1]);
        iVar1 = seq_param->temp.iQP_model.curr_gradient_cond;
        v4 = FCONVERTtoS(anchor_qp_I,seq_param->temp.sz_float[2]);
        iVar1 = CamOsSnprintf(rc_log_buf,0x100, "    %-24s: anchor_qp=%s, intra_bpp=%s, cond:%d, anchor_qp_I=%s", "alloc_gop_bit",pcVar3,pcVar5,iVar1,v4);
        if (0xff < iVar1)
        {
            rc_log_buf[0xfe] = '\n';
            rc_log_buf[0xff] = 0;
        }
        CamOsPrintString(rc_log_buf);
    }
    prVar7 = seq_param->temp.r_model_group.inter_model;
    uVar8 = 0;
    while (sig_01 = seq_param->seq.gop_param.gop_size, uVar8 < sig_01)
    {
        FVar4 = SWFINIT(prVar7->dqp,0);
        FVar4 = SWFADD(FVar2,FVar4);
        FVar4 = calc_bpp_from_qp(seq_param,prVar7,FVar4);
        prVar7->bpp = FVar4;
        rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
        if ((int)(rc_log_ctrl << 0x1c) < 0)
        {
            pcVar3 = FCONVERTtoS(FVar4,seq_param->temp.sz_float[0]);
            iVar1 = CamOsSnprintf(rc_log_buf,0x100,"\tinter_bpp[%d]=%s, ",uVar8,pcVar3);
            if (0xff < iVar1)
            {
                rc_log_buf[0xff] = 0;
                rc_log_buf[0xfe] = '\n';
            }
            CamOsPrintString(rc_log_buf);
        }
        if ((seq_param->temp.r_model_group.anchor_model == prVar7) && (seq_param->seq.gop_param.intra_period != 0))
        {
            FVar4 = SWFINIT(1,0);
            FVar6 = SWFINIT(seq_param->seq.gop_param.gop_size,0);
            y = SWFINIT(seq_param->seq.gop_param.intra_period,0);
            FVar6 = SWFDIV(FVar6,y);
            FVar4 = SWFSUB(FVar4,FVar6);
            FVar4 = SWFMUL(prVar7->bpp,FVar4);
        }
        else
            FVar4 = prVar7->bpp;
        prVar7 = prVar7 + 1;
        gop_bpp = SWFADD(gop_bpp,FVar4);
        uVar8 = uVar8 + 1;
    }
    if (((seq_param->temp.iQP_model.curr_gradient_cond == 0) || (seq_param->temp.seq_pos_param.curr_intraperiod_pos != 0)) || (1 < seq_param->temp.seq_pos_param.curr_idx_in_intraperiod))
    {
        FVar2 = SWFINIT(sig_01,0);
        FVar2 = SWFMUL(seq_param->temp.frame_seq_param.avg_bpp,FVar2);
        ratio = SWFDIV(FVar2,gop_bpp);
    }
    else
        ratio = SWFINIT(1,0);
    if (seq_param->seq.frame_lv_param.rc_mode - 2U < 2)
    {
        FVar2 = SWFMUL(ratio,seq_param->temp.rc_buf_model.still_percent);
        FVar4 = SWFINIT(100,0);
        ratio = SWFDIV(FVar2,FVar4);
    }
    FVar2 = SWFMUL(seq_param->temp.r_model_group.intra_model.bpp,ratio);
    seq_param->temp.r_model_group.intra_model.bpp = FVar2;
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if ((int)(rc_log_ctrl << 0x1c) < 0)
    {
        pcVar3 = FCONVERTtoS(seq_param->temp.frame_seq_param.avg_bpp,seq_param->temp.sz_float[0]);
        pcVar5 = FCONVERTtoS(gop_bpp,seq_param->temp.sz_float[1]);
        iVar1 = CamOsSnprintf(rc_log_buf,0x100,"avg_bpp=%s => gop_bpp=%s\n",pcVar3,pcVar5);
        if (0xff < iVar1)
        {
            rc_log_buf[0xfe] = '\n';
            rc_log_buf[0xff] = 0;
        }
        CamOsPrintString(rc_log_buf);
    }
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if ((int)(rc_log_ctrl << 0x1c) < 0)
    {
        pcVar3 = FCONVERTtoS(ratio,seq_param->temp.sz_float[0]);
        pcVar5 = FCONVERTtoS(seq_param->temp.r_model_group.intra_model.bpp, seq_param->temp.sz_float[1]);
        iVar1 = CamOsSnprintf(rc_log_buf,0x100,"ratio=%s => intra_bpp=%s, ",pcVar3,pcVar5);
        if (0xff < iVar1)
        {
            rc_log_buf[0xfe] = '\n';
            rc_log_buf[0xff] = 0;
        }
        CamOsPrintString(rc_log_buf);
    }
    for (uVar8 = 0; uVar8 < seq_param->seq.gop_param.gop_size; uVar8 = uVar8 + 1)
    {
        FVar2 = SWFMUL(m->inter_model[uVar8].bpp,ratio);
        m->inter_model[uVar8].bpp = FVar2;
        rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
        if ((int)(rc_log_ctrl << 0x1c) < 0)
        {
            pcVar3 = FCONVERTtoS(FVar2,seq_param->temp.sz_float[0]);
            iVar1 = CamOsSnprintf(rc_log_buf,0x100,"inter_bpp[%d]=%s, ",uVar8,pcVar3);
            if (0xff < iVar1)
            {
                rc_log_buf[0xfe] = '\n';
                rc_log_buf[0xff] = 0;
            }
            CamOsPrintString(rc_log_buf);
        }
    }
LAB_6002e1f8:
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if ((int)(rc_log_ctrl << 0x1c) < 0)
    {
        iVar1 = CamOsSnprintf(rc_log_buf,0x100,"\n");
        if (0xff < iVar1)
        {
            rc_log_buf[0xfe] = '\n';
            rc_log_buf[0xff] = 0;
        }
        CamOsPrintString(rc_log_buf);
    }
}

