#include "ss_defloat_param.h"

typedef struct
{
    int defloat_grad_thr;
    int defloat_mvd_thr;
    int defloat_intra32_penalty;
    int defloat_intra16_penalty;
    int defloat_intra8_penalty;
} defloat_param_table_t;

static const defloat_param_table_t DEFLOAT_PARAM[8] = {
    {0, 0, 0, 0, 0},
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
    if (strength > 0 && strength < 8)
    {
        param->reg_ven_defloat_grad_thr        = DEFLOAT_PARAM[strength].defloat_grad_thr;
        param->reg_ven_defloat_mvd_thr         = DEFLOAT_PARAM[strength].defloat_mvd_thr;
        param->reg_ven_defloat_intra32_penalty = DEFLOAT_PARAM[strength].defloat_intra32_penalty;
        param->reg_ven_defloat_intra16_penalty = DEFLOAT_PARAM[strength].defloat_intra16_penalty;
        param->reg_ven_defloat_intra8_penalty  = DEFLOAT_PARAM[strength].defloat_intra8_penalty;
    }
}

void ss_set_rc_defloat_sensitivity(int rc_defloat_ada_enable, u32 defloat_sensitivity, u32 large_mv_percent, int rc_unstable_flag, int *p_rc_defloat_sensitivity)
{
    if (defloat_sensitivity > 4)
    {
        *p_rc_defloat_sensitivity = 3;
    }
    else if (rc_unstable_flag == 1)
    {
        *p_rc_defloat_sensitivity = 0;
    }
    else
    {
        if (rc_defloat_ada_enable == 1 && large_mv_percent != 0)
        {
            if (large_mv_percent - 1 < 100)
            {
                defloat_sensitivity = (int)defloat_sensitivity < 1 ? 1 : defloat_sensitivity;
                defloat_sensitivity--;
            }
        }
        *p_rc_defloat_sensitivity = defloat_sensitivity;
    }
}
