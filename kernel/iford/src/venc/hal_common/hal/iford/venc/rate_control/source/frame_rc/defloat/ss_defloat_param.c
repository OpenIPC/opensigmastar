#include "ss_defloat_param.h"

typedef struct
{
    int defloat_grad_thr;
    int defloat_mvd_thr;
    int defloat_intra32_penalty;
    int defloat_intra16_penalty;
    int defloat_intra8_penalty;
} defloat_param_table_t;

static const int DEFLOAT_PARAM[8][5] = {
    {0},
    {256, 20, -32, -16, -8},
    {256, 16, -48, -24, -12},
    {288, 12, -64, -32, -16},
    {320, 12, -80, -40, -20},
    {352, 10, -96, -48, -24},
    {416, 10, -128, -64, -32},
    {480, 8, -255, -128, -64},
};


void ss_set_defloat_param(int strength, defloat_params_t *param)
{
    int iVar1;

    if (strength - 1U < 7)
    {
        param->defloat_grad_thr = DEFLOAT_PARAM[strength][0];
        param->defloat_mvd_thr = DEFLOAT_PARAM[strength][1];
        param->defloat_intra32_penalty = DEFLOAT_PARAM[strength][2];
        iVar1 = DEFLOAT_PARAM[strength][4];
        param->defloat_intra16_penalty = DEFLOAT_PARAM[strength][3];
        param->defloat_intra8_penalty = iVar1;
    }
}

void ss_set_rc_defloat_sensitivity(int large_mv_percent_ex, int rc_unstable_flag, int *p_rc_defloat_sensitivity)
{
    int iVar1;

    if (rc_unstable_flag == 1)
    {
        iVar1 = 0;
    }
    else if ((large_mv_percent_ex == 0) || (99 < large_mv_percent_ex - 1U))
    {
        iVar1 = 3;
    }
    else
        iVar1 = 2;
    *p_rc_defloat_sensitivity = iVar1;
}
