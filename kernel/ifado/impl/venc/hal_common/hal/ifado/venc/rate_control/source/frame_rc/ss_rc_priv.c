#include "ss_rc_priv.h"
#include "ss_rc.h"

static const FLOAT_T base_lambda_table[52] = {
    {20099, -9}, {25502, -9}, {32349, -9}, {20525, -8}, {26037, -8}, {16519, -7},
    {20956, -7}, {26590, -7}, {16866, -6}, {21397, -6}, {27153, -6}, {17224, -5},
    {21850, -5}, {27721, -5}, {17589, -4}, {22314, -4}, {28307, -4}, {17956, -3},
    {22788, -3}, {28909, -3}, {18337, -2}, {23271, -2}, {29521, -2}, {18726, -1},
    {23756, -1}, {30147, -1}, {19123, 0}, {24260, 0}, {30774, 0}, {19527, 1},
    {24774, 1}, {31428, 1}, {19936, 2}, {25300, 2}, {32083, 2}, {20358, 3},
    {25836, 3}, {16384, 4}, {20790, 4}, {26367, 4}, {16730, 5}, {21231, 5},
    {26925, 5}, {17085, 6}, {21682, 6}, {27497, 6}, {17447, 7}, {22141, 7},
    {28079, 7}, {17805, 8}, {22594, 8}, {28654, 8},
};

static const FLOAT_T av1_QP2QStep_FLOG2Q[52] = {
    {16384, -13}, {27213, -13}, {27213, -13}, {27213, -13}, {27213, -13}, {27213, -13},
    {27213, -13}, {27213, -13}, {27213, -13}, {30313, -13}, {30313, -13}, {16742, -12},
    {16742, -12}, {17702, -12}, {17702, -12}, {18779, -12}, {19476, -12}, {20292, -12},
    {20838, -12}, {21495, -12}, {22361, -12}, {22875, -12}, {23572, -12}, {24292, -12},
    {24846, -12}, {25668, -12}, {26390, -12}, {26784, -12}, {27501, -12}, {28140, -12},
    {28808, -12}, {29201, -12}, {29840, -12}, {30587, -12}, {30912, -12}, {31625, -12},
    {32312, -12}, {32627, -12}, {16648, -11}, {16812, -11}, {17134, -11}, {17299, -11},
    {17620, -11}, {17950, -11}, {18121, -11}, {18489, -11}, {18691, -11}, {19155, -11},
    {19426, -11}, {20085, -11}, {20474, -11}, {20908, -11},
};

static const FLOAT_T base_FLOG2Q[52] = {
    {19112, -13}, {20478, -13}, {21843, -13}, {23208, -13}, {24576, -13}, {25940, -13},
    {27304, -13}, {28670, -13}, {30035, -13}, {31400, -13}, {16384, -12}, {17065, -12},
    {17748, -12}, {18431, -12}, {19113, -12}, {19796, -12}, {20480, -12}, {21161, -12},
    {21844, -12}, {22527, -12}, {23209, -12}, {23892, -12}, {24576, -12}, {25257, -12},
    {25940, -12}, {26623, -12}, {27305, -12}, {27988, -12}, {28672, -12}, {29353, -12},
    {30036, -12}, {30719, -12}, {31401, -12}, {32084, -12}, {16384, -11}, {16724, -11},
    {17065, -11}, {17407, -11}, {17748, -11}, {18089, -11}, {18432, -11}, {18772, -11},
    {19113, -11}, {19455, -11}, {19796, -11}, {20137, -11}, {20480, -11}, {20820, -11},
    {21161, -11}, {21503, -11}, {21844, -11}, {22185, -11},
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
    {
        FLOG2Q = base_FLOG2Q[qp];
    }

    LambdaP2    = rdq_model_group->curr_model->LambdaP2;
    LOGLambdaP1 = rdq_model_group->curr_model->LOGLambdaP1;
    LOGLambda   = SWFADD(LOGLambdaP1, SWFMUL(LambdaP2, FLOG2Q));
    LambdaMax   = is_intra ? rdq_model_group->rdq_lambda.rc_lambda_max_I[qp] : rdq_model_group->rdq_lambda.rc_lambda_max_P[qp];
    LambdaMin   = is_intra ? rdq_model_group->rdq_lambda.rc_lambda_min_I[qp] : rdq_model_group->rdq_lambda.rc_lambda_min_P[qp];
    lambda      = SWFINT(SWFPOW2_wPrecision(LOGLambda, low_precision ? 2 : 4));
    if (LambdaMax < lambda)
    {
        return LambdaMax;
    }
    return lambda > LambdaMin ? lambda : LambdaMin;
}
