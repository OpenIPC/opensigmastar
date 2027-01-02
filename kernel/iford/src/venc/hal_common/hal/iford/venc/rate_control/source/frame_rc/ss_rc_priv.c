#include "ss_rc_priv.h"
#include "ss_rc.h"

static const FLOAT_T base_lambda_table[52] = {
    {.sig = 20099, .exp = -9},
    {.sig = 25502, .exp = -9},
    {.sig = 32349, .exp = -9},
    {.sig = 20525, .exp = -8},
    {.sig = 26037, .exp = -8},
    {.sig = 16519, .exp = -7},
    {.sig = 20956, .exp = -7},
    {.sig = 26590, .exp = -7},
    {.sig = 16866, .exp = -6},
    {.sig = 21397, .exp = -6},
    {.sig = 27153, .exp = -6},
    {.sig = 17224, .exp = -5},
    {.sig = 21850, .exp = -5},
    {.sig = 27721, .exp = -5},
    {.sig = 17589, .exp = -4},
    {.sig = 22314, .exp = -4},
    {.sig = 28307, .exp = -4},
    {.sig = 17956, .exp = -3},
    {.sig = 22788, .exp = -3},
    {.sig = 28909, .exp = -3},
    {.sig = 18337, .exp = -2},
    {.sig = 23271, .exp = -2},
    {.sig = 29521, .exp = -2},
    {.sig = 18726, .exp = -1},
    {.sig = 23756, .exp = -1},
    {.sig = 30147, .exp = -1},
    {.sig = 19123},
    {.sig = 24260},
    {.sig = 30774},
    {.sig = 19527, .exp = 1},
    {.sig = 24774, .exp = 1},
    {.sig = 31428, .exp = 1},
    {.sig = 19936, .exp = 2},
    {.sig = 25300, .exp = 2},
    {.sig = 32083, .exp = 2},
    {.sig = 20358, .exp = 3},
    {.sig = 25836, .exp = 3},
    {.sig = 16384, .exp = 4},
    {.sig = 20790, .exp = 4},
    {.sig = 26367, .exp = 4},
    {.sig = 16730, .exp = 5},
    {.sig = 21231, .exp = 5},
    {.sig = 26925, .exp = 5},
    {.sig = 17085, .exp = 6},
    {.sig = 21682, .exp = 6},
    {.sig = 27497, .exp = 6},
    {.sig = 17447, .exp = 7},
    {.sig = 22141, .exp = 7},
    {.sig = 28079, .exp = 7},
    {.sig = 17805, .exp = 8},
    {.sig = 22594, .exp = 8},
    {.sig = 28654, .exp = 8},
};

static const FLOAT_T av1_QP2QStep_FLOG2Q[52] = {
    {.sig = 16384, .exp = -13},
    {.sig = 27213, .exp = -13},
    {.sig = 27213, .exp = -13},
    {.sig = 27213, .exp = -13},
    {.sig = 27213, .exp = -13},
    {.sig = 27213, .exp = -13},
    {.sig = 27213, .exp = -13},
    {.sig = 27213, .exp = -13},
    {.sig = 27213, .exp = -13},
    {.sig = 30313, .exp = -13},
    {.sig = 30313, .exp = -13},
    {.sig = 16742, .exp = -12},
    {.sig = 16742, .exp = -12},
    {.sig = 17702, .exp = -12},
    {.sig = 17702, .exp = -12},
    {.sig = 18779, .exp = -12},
    {.sig = 19476, .exp = -12},
    {.sig = 20292, .exp = -12},
    {.sig = 20838, .exp = -12},
    {.sig = 21495, .exp = -12},
    {.sig = 22361, .exp = -12},
    {.sig = 22875, .exp = -12},
    {.sig = 23572, .exp = -12},
    {.sig = 24292, .exp = -12},
    {.sig = 24846, .exp = -12},
    {.sig = 25668, .exp = -12},
    {.sig = 26390, .exp = -12},
    {.sig = 26784, .exp = -12},
    {.sig = 27501, .exp = -12},
    {.sig = 28140, .exp = -12},
    {.sig = 28808, .exp = -12},
    {.sig = 29201, .exp = -12},
    {.sig = 29840, .exp = -12},
    {.sig = 30587, .exp = -12},
    {.sig = 30912, .exp = -12},
    {.sig = 31625, .exp = -12},
    {.sig = 32312, .exp = -12},
    {.sig = 32627, .exp = -12},
    {.sig = 16648, .exp = -11},
    {.sig = 16812, .exp = -11},
    {.sig = 17134, .exp = -11},
    {.sig = 17299, .exp = -11},
    {.sig = 17620, .exp = -11},
    {.sig = 17950, .exp = -11},
    {.sig = 18121, .exp = -11},
    {.sig = 18489, .exp = -11},
    {.sig = 18691, .exp = -11},
    {.sig = 19155, .exp = -11},
    {.sig = 19426, .exp = -11},
    {.sig = 20085, .exp = -11},
    {.sig = 20474, .exp = -11},
    {.sig = 20908, .exp = -11},
};

static const FLOAT_T base_FLOG2Q[52] = {
    {.sig = 19112, .exp = -13},
    {.sig = 20478, .exp = -13},
    {.sig = 21843, .exp = -13},
    {.sig = 23208, .exp = -13},
    {.sig = 24576, .exp = -13},
    {.sig = 25940, .exp = -13},
    {.sig = 27304, .exp = -13},
    {.sig = 28670, .exp = -13},
    {.sig = 30035, .exp = -13},
    {.sig = 31400, .exp = -13},
    {.sig = 16384, .exp = -12},
    {.sig = 17065, .exp = -12},
    {.sig = 17748, .exp = -12},
    {.sig = 18431, .exp = -12},
    {.sig = 19113, .exp = -12},
    {.sig = 19796, .exp = -12},
    {.sig = 20480, .exp = -12},
    {.sig = 21161, .exp = -12},
    {.sig = 21844, .exp = -12},
    {.sig = 22527, .exp = -12},
    {.sig = 23209, .exp = -12},
    {.sig = 23892, .exp = -12},
    {.sig = 24576, .exp = -12},
    {.sig = 25257, .exp = -12},
    {.sig = 25940, .exp = -12},
    {.sig = 26623, .exp = -12},
    {.sig = 27305, .exp = -12},
    {.sig = 27988, .exp = -12},
    {.sig = 28672, .exp = -12},
    {.sig = 29353, .exp = -12},
    {.sig = 30036, .exp = -12},
    {.sig = 30719, .exp = -12},
    {.sig = 31401, .exp = -12},
    {.sig = 32084, .exp = -12},
    {.sig = 16384, .exp = -11},
    {.sig = 16724, .exp = -11},
    {.sig = 17065, .exp = -11},
    {.sig = 17407, .exp = -11},
    {.sig = 17748, .exp = -11},
    {.sig = 18089, .exp = -11},
    {.sig = 18432, .exp = -11},
    {.sig = 18772, .exp = -11},
    {.sig = 19113, .exp = -11},
    {.sig = 19455, .exp = -11},
    {.sig = 19796, .exp = -11},
    {.sig = 20137, .exp = -11},
    {.sig = 20480, .exp = -11},
    {.sig = 20820, .exp = -11},
    {.sig = 21161, .exp = -11},
    {.sig = 21503, .exp = -11},
    {.sig = 21844, .exp = -11},
    {.sig = 22185, .exp = -11},
};

void rc_reset_rdq_model(rdq_model_group_t *rdq_model_group)
{
    rdq_model_group->intra_model.adq         = SWFINIT(410, -8);
    rdq_model_group->intra_model.bdq         = SWFINIT(-1847, -8);
    rdq_model_group->intra_model.arq         = SWFINIT(-282, -8);
    rdq_model_group->intra_model.brq         = SWFINIT(1847, -8);
    rdq_model_group->intra_model.LambdaP1    = SWFINIT(24112, -19);
    rdq_model_group->intra_model.LambdaP2    = SWFINIT(22118, -13);
    rdq_model_group->intra_model.LOGLambdaP1 = SWFLOG2_wPrecision(rdq_model_group->intra_model.LambdaP1, 24);

    rdq_model_group->inter_model.adq         = SWFINIT(256, -8);
    rdq_model_group->inter_model.bdq         = SWFINIT(-739, -8);
    rdq_model_group->inter_model.arq         = SWFINIT(-486, -8);
    rdq_model_group->inter_model.brq         = SWFINIT(2955, -8);
    rdq_model_group->inter_model.mud         = SWFINIT(rdq_model_group->rdq_lambda.rc_lambda_dq_step, -8);
    rdq_model_group->inter_model.mur         = SWFINIT(rdq_model_group->rdq_lambda.rc_lambda_rq_step, -8);
    rdq_model_group->inter_model.LambdaP1    = SWFINIT(217720, -18);
    rdq_model_group->inter_model.LambdaP2    = SWFINIT(23756, -13);
    rdq_model_group->inter_model.LOGLambdaP1 = SWFLOG2_wPrecision(rdq_model_group->inter_model.LambdaP1, 24);
}

void rc_init_rdq_model(rdq_model_group_t *rdq_model_group, int codec_type, int lambda_cal_alg)
{
    rdq_model_const_param_t *rdq_lambda = &rdq_model_group->rdq_lambda;
    FLOAT_T                  LambdaOrg;
    int                      qp;

    rdq_lambda->rc_lambda_dq_step    = 5;
    rdq_lambda->rc_lambda_rq_step    = 5;
    rdq_lambda->rc_lambda_iir_step   = 26;
    rdq_lambda->rc_lambda_dq_qplimit = 204;
    rdq_lambda->rc_lambda_rq_qplimit = 204;
    if (codec_type == HOST_CODEC_AVC)
    {
        rdq_lambda->rc_lambda_clip_min_I = 56;
        rdq_lambda->rc_lambda_clip_max_I = 96;
        rdq_lambda->rc_lambda_clip_min_P = 96;
        rdq_lambda->rc_lambda_clip_max_P = 270;
    }
    else if (codec_type == HOST_CODEC_AV1)
    {
        rdq_lambda->rc_lambda_clip_min_I = 92;
        rdq_lambda->rc_lambda_clip_max_I = 133;
        rdq_lambda->rc_lambda_clip_min_P = 159;
        rdq_lambda->rc_lambda_clip_max_P = 333;
    }
    else
    {
        rdq_lambda->rc_lambda_clip_min_I = 128;
        rdq_lambda->rc_lambda_clip_max_I = 192;
        rdq_lambda->rc_lambda_clip_min_P = 205;
        rdq_lambda->rc_lambda_clip_max_P = 448;
    }
    rdq_lambda->rc_lambda_dq_qplimit2FLOAT = SWFINIT(rdq_lambda->rc_lambda_dq_qplimit, -8);
    rdq_lambda->rc_lambda_rq_qplimit2FLOAT = SWFINIT(rdq_lambda->rc_lambda_rq_qplimit, -8);
    rdq_lambda->rc_lambda_dq_step2FLOAT    = SWFINIT(rdq_lambda->rc_lambda_dq_step, -8);
    rdq_lambda->rc_lambda_rq_step2FLOAT    = SWFINIT(rdq_lambda->rc_lambda_rq_step, -8);

    for (qp = 0; qp < 52; qp++)
    {
        LambdaOrg                       = base_lambda_table[qp];
        rdq_lambda->rc_lambda_min_I[qp] = SWFINT(SWFMUL(SWFINIT(rdq_lambda->rc_lambda_clip_min_I, -8), LambdaOrg));
        rdq_lambda->rc_lambda_max_I[qp] = SWFINT(SWFMUL(SWFINIT(rdq_lambda->rc_lambda_clip_max_I, -8), LambdaOrg));
        rdq_lambda->rc_lambda_min_P[qp] = SWFINT(SWFMUL(SWFINIT(rdq_lambda->rc_lambda_clip_min_P, -8), LambdaOrg));
        rdq_lambda->rc_lambda_max_P[qp] = SWFINT(SWFMUL(SWFINIT(rdq_lambda->rc_lambda_clip_max_P, -8), LambdaOrg));
    }

    rdq_model_group->curr_model = &rdq_model_group->intra_model;
    if (lambda_cal_alg == LAMBDA_ALG_DECIDED_BY_RC)
    {
        lambda_cal_alg = LAMBDA_ONLY_I_ADAPT;
    }
    rdq_model_group->cur_lambda_cal_alg = lambda_cal_alg;
    rc_reset_rdq_model(rdq_model_group);
}

void rc_change_rdq_model_status(rdq_model_group_t *rdq_model_group, int lambda_cal_alg)
{
    if (lambda_cal_alg == LAMBDA_ALG_DECIDED_BY_RC)
    {
        lambda_cal_alg = LAMBDA_ONLY_I_ADAPT;
    }
    if (rdq_model_group->cur_lambda_cal_alg != lambda_cal_alg)
    {
        rc_reset_rdq_model(rdq_model_group);
    }
    rdq_model_group->cur_lambda_cal_alg = lambda_cal_alg;
}

void rc_update_rdq_model(rdq_model_group_t *rdq_model_group, FLOAT_T dpp, FLOAT_T bpp, FLOAT_T qstep, int codec_type, int qp)
{
    rdq_model_t *model = rdq_model_group->curr_model;
    FLOAT_T      LogQstep;
    FLOAT_T      LogDist_real;
    FLOAT_T      LogDist_est;
    FLOAT_T      errorD;
    FLOAT_T      LogR_real;
    FLOAT_T      LogR_est;
    FLOAT_T      errorR;
    FLOAT_T      ParaLambda1_new;
    FLOAT_T      ParaLambda2_new;
    FLOAT_T      ParaLambda1_old;
    FLOAT_T      ParaLambda2_old;
    int          iirstep;
    FLOAT_T      ParaLambda1_Filter;
    FLOAT_T      ParaLambda2_Filter;
    FLOAT_T      errorDMin = {-32768, -15};
    FLOAT_T      errorDMax = {16384, -14};
    FLOAT_T      errorRMin = {-32768, -15};
    FLOAT_T      errorRMax = {16384, -14};

    if (codec_type == HOST_CODEC_AV1)
    {
        LogQstep = av1_QP2QStep_FLOG2Q[qp];
    }
    else
    {
        LogQstep = base_FLOG2Q[qp];
    }

    LogDist_real = SWFLOG2_wPrecision(dpp, 12);
    LogDist_est  = SWFADD(SWFMUL(model->adq, LogQstep), model->bdq);
    errorD       = SWFSUB(LogDist_est, LogDist_real);
    LogR_real    = SWFLOG2_wPrecision(bpp, 12);
    LogR_est     = SWFADD(SWFMUL(model->arq, LogQstep), model->brq);
    errorR       = SWFSUB(LogR_est, LogR_real);

    errorD = FMINMAX(errorDMin, errorDMax, errorD);
    errorR = FMINMAX(errorRMin, errorRMax, errorR);

    if (FEQ(model->qstep, qstep))
    {
        model->mud = SWFMUL(rdq_model_group->rdq_lambda.rc_lambda_dq_qplimit2FLOAT, model->mud);
        model->mur = SWFMUL(rdq_model_group->rdq_lambda.rc_lambda_rq_qplimit2FLOAT, model->mur);
    }
    else
    {
        model->mud = rdq_model_group->rdq_lambda.rc_lambda_dq_step2FLOAT;
        model->mur = rdq_model_group->rdq_lambda.rc_lambda_rq_step2FLOAT;
    }
    model->qstep = qstep;

    model->adq = SWFSUB(model->adq, SWFMUL(SWFMUL(errorD, LogQstep), model->mud));
    model->arq = SWFSUB(model->arq, SWFMUL(SWFMUL(errorR, LogQstep), model->mur));
    model->bdq = SWFSUB(model->bdq, SWFMUL(errorD, model->mud));
    model->brq = SWFSUB(model->brq, SWFMUL(errorR, model->mur));

    ParaLambda1_new = SWFMUL(SWFINIT(-1024, 0), SWFMUL(SWFDIV(model->adq, model->arq), SWFPOW2_wPrecision(SWFSUB(model->bdq, model->brq), 5)));
    ParaLambda2_new = SWFSUB(model->adq, model->arq);
    ParaLambda1_old = model->LambdaP1;
    ParaLambda2_old = model->LambdaP2;

    iirstep            = rdq_model_group->rdq_lambda.rc_lambda_iir_step;
    ParaLambda1_Filter = SWFADD(SWFMUL(SWFINIT(iirstep, -8), ParaLambda1_new), SWFMUL(SWFINIT(256 - iirstep, -8), ParaLambda1_old));
    ParaLambda2_Filter = SWFADD(SWFMUL(SWFINIT(iirstep, -8), ParaLambda2_new), SWFMUL(SWFINIT(256 - iirstep, -8), ParaLambda2_old));
    model->LambdaP1    = ParaLambda1_Filter;
    model->LambdaP2    = ParaLambda2_Filter;
    model->LOGLambdaP1 = SWFLOG2_wPrecision(ParaLambda1_Filter, 12);
}

int rc_calc_lambda_from_rdq_model(rdq_model_group_t *rdq_model_group, int codec_type, int qp, int low_precision)
{
    int     is_intra = rdq_model_group->curr_model == &rdq_model_group->intra_model;
    FLOAT_T FLOG2Q;
    FLOAT_T LambdaP2;
    FLOAT_T LOGLambdaP1;
    FLOAT_T LOGLambda;
    int     LambdaMax;
    int     LambdaMin;
    int     lambda;

    if (codec_type == HOST_CODEC_AV1)
    {
        FLOG2Q = av1_QP2QStep_FLOG2Q[qp];
    }
    else
        FLOG2Q = base_FLOG2Q[qp];
    LambdaP2    = rdq_model_group->curr_model->LambdaP2;
    LOGLambdaP1 = rdq_model_group->curr_model->LOGLambdaP1;
    LOGLambda   = SWFADD(LOGLambdaP1, SWFMUL(LambdaP2, FLOG2Q));
    LambdaMax   = is_intra ? rdq_model_group->rdq_lambda.rc_lambda_max_I[qp] : rdq_model_group->rdq_lambda.rc_lambda_max_P[qp];
    LambdaMin   = is_intra ? rdq_model_group->rdq_lambda.rc_lambda_min_I[qp] : rdq_model_group->rdq_lambda.rc_lambda_min_P[qp];
    lambda      = SWFINT(SWFPOW2_wPrecision(LOGLambda, low_precision ? 2 : 4));
    if (LambdaMax < lambda)
        return LambdaMax;
    return lambda > LambdaMin ? lambda : LambdaMin;
}
