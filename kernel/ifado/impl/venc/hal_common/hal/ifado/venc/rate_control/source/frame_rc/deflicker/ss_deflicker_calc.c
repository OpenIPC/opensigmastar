#include "ss_deflicker_calc.h"

static const deflicker_params_t DEFLICKER_PARAM[8] = {
    {1, 5000, 100, 175, 1024}, {2, 5000, 100, 175, 1024}, {3, 5000, 100, 175, 1024}, {4, 5000, 100, 150, 1024},
    {5, 5000, 100, 150, 1024}, {6, 5000, 100, 150, 1024}, {7, 5000, 81, 125, 1024},  {8, 5000, 65, 100, 1024},
};

static const int DEFLICKER_RC_PARAM[11] = {3, 3, 3, 3, 3, 3, 3, 4, 5, 6, 6};

static const int ss_deflicker_motion_sad_scale_size[4] = {32, 16, 8, 4};

void ss_deflicker_calc_hevc_sao_offset_max(int enable_in_gop, int deflicker_sao_offset_max_init_value, int step, int frame_idx_in_intra_period, int *sao_offset_max)
{
    int i;

    if (enable_in_gop == 0)
    {
        *sao_offset_max = 7;
    }
    else if (enable_in_gop == 1)
    {
        for (i = 0; i <= 7 - deflicker_sao_offset_max_init_value; i++)
        {
            if (frame_idx_in_intra_period < step * (i + 1))
            {
                *sao_offset_max = deflicker_sao_offset_max_init_value + i;
                break;
            }
        }
    }
}

void ss_get_deflicker_param(seq_param_t *seq_param, unsigned int strength, deflicker_params_t *param)
{
    if (strength > 7)
    {
        strength = 5;
    }
    if (seq_param->temp.frame_seq_param.pre_period_md_info > 4)
    {
        param->rec_blend_alpha = DEFLICKER_PARAM[strength].rec_blend_alpha / 2;
    }
    else
    {
        param->rec_blend_alpha = DEFLICKER_PARAM[strength].rec_blend_alpha;
    }
    param->deflicker_msse_max_thr = DEFLICKER_PARAM[strength].deflicker_msse_max_thr;
    param->deflicker_msse_min_thr = DEFLICKER_PARAM[strength].deflicker_msse_min_thr;
    param->deflicker_grad_thr     = DEFLICKER_PARAM[strength].deflicker_grad_thr;
    param->deflicker_uv_delta_thr = DEFLICKER_PARAM[strength].deflicker_uv_delta_thr;
}

void ss_get_deflicker_rc_param(deflicker_rc_param_t *param)
{
    if (param->deflicker_rc_strength > 10)
    {
        param->deflicker_rc_strength = 6;
    }
    param->deflicker_min_intra_bit_ratio = param->deflicker_rc_strength;
    param->deflicker_max_ip_dec_qp       = DEFLICKER_RC_PARAM[param->deflicker_rc_strength];
    param->deflicker_max_ip_inc_qp       = DEFLICKER_RC_PARAM[param->deflicker_rc_strength];
}

unsigned int ss_deflicker_motion_sad_calcFactor(unsigned int h_scale_mode, unsigned int v_scale_mode, unsigned int dividend, unsigned int divisor)
{
    unsigned int factor;
    unsigned int left;
    unsigned int decimal = 0;
    int          i;
    int          width_unit          = ss_deflicker_motion_sad_scale_size[h_scale_mode];
    int          height_unit         = ss_deflicker_motion_sad_scale_size[v_scale_mode];
    int          deflicker_sad_least = width_unit * height_unit >> 4;

    if (divisor == 0)
    {
        return 16;
    }
    if (divisor <= deflicker_sad_least)
    {
        return 255;
    }
    factor = (dividend / divisor) << 4;
    left   = dividend % divisor;
    for (i = 3; i >= 0; i--)
    {
        left <<= 1;
        if (left >= divisor)
        {
            decimal += 1 << i;
            left -= divisor;
        }
    }
    return factor + decimal;
}

unsigned int ss_deflicker_motion_sad_calcSADFactor(unsigned int h_scale_mode, unsigned int v_scale_mode, int scale_w, int scale_h, unsigned int *prightfactor, unsigned int *pbottomfactor, unsigned int *plastfactor)
{
    int width_unit  = ss_deflicker_motion_sad_scale_size[h_scale_mode];
    int height_unit = ss_deflicker_motion_sad_scale_size[v_scale_mode];

    *prightfactor  = ss_deflicker_motion_sad_calcFactor(h_scale_mode, v_scale_mode, width_unit * height_unit, (scale_w % width_unit) * height_unit);
    *pbottomfactor = ss_deflicker_motion_sad_calcFactor(h_scale_mode, v_scale_mode, width_unit * height_unit, (scale_h % height_unit) * width_unit);
    if (scale_w % width_unit && scale_h % width_unit)
    {
        *plastfactor = ss_deflicker_motion_sad_calcFactor(h_scale_mode, v_scale_mode, width_unit * height_unit, (scale_w % width_unit) * (scale_h % height_unit));
    }
    else if (scale_w % width_unit)
    {
        *plastfactor = *prightfactor;
    }
    else if (scale_h % width_unit)
    {
        *plastfactor = *pbottomfactor;
    }
    else
    {
        *plastfactor = 16;
    }
    return 0;
}
