#include <math.h>
#include <stdlib.h>
#include "atan2_lut.h"

#define ATAN2_TABLE_MAX 100

void atan2_init(atan2_handle *aptatan2Handle, short *atan2_table)
{
    aptatan2Handle->atan2Table = atan2_table;
    aptatan2Handle->pi_Q15 = FloatoQ15(3.14159265f);
    aptatan2Handle->pi_half_Q15 = FloatoQ15(1.57079633f);
    aptatan2Handle->D1_Q15 = IntoQ15(1);
}

Q15 atan_linear_interpolation(atan2_handle *aptatan2Handle, Q15 xy)
{
    Q15 xy_int_Q15;
    Q15 xy_float_Q15;
    Q15 w_Q15;
    Q15 cur_LUT_Q15;
    Q15 nxt_LUT_Q15;
    Q15 angle_new_Q15;
    int xy_int;
    int cur_index;
    int nxt_index;
    short *atan2Table = aptatan2Handle->atan2Table;

    xy = xy * ATAN2_TABLE_MAX;
    xy_int = Q15toInt(xy);
    xy_int_Q15 = IntoQ15(xy_int);
    xy_float_Q15 = Q15_sub(xy, xy_int_Q15);
    w_Q15 = xy_float_Q15;
    cur_index = xy_int;
    nxt_index = xy_int + 1;
    if (nxt_index >= ATAN2_TABLE_MAX)
        nxt_index = ATAN2_TABLE_MAX;
    cur_LUT_Q15 = atan2Table[cur_index];
    nxt_LUT_Q15 = atan2Table[nxt_index];
    angle_new_Q15 = Q15_mul(w_Q15, nxt_LUT_Q15 - cur_LUT_Q15);
    angle_new_Q15 = angle_new_Q15 + cur_LUT_Q15;

    return angle_new_Q15;
}

Q15 atan_cal(atan2_handle *aptatan2Handle, Q15 yx_Q15, Q15 xy_Q15)
{
    Q15 arctan_Q15;
    Q15 Q1 = aptatan2Handle->D1_Q15;
    Q15 deg_Q15;
    Q15 pi_half_Q15 = aptatan2Handle->pi_half_Q15;

    if (abs(yx_Q15) > Q1)
    {
        if (yx_Q15 > 0)
        {
            arctan_Q15 = atan_linear_interpolation(aptatan2Handle, xy_Q15);
            deg_Q15 = Q15_sub(pi_half_Q15, arctan_Q15);
        }
        else
        {
            arctan_Q15 = atan_linear_interpolation(aptatan2Handle, -xy_Q15);
            deg_Q15 = Q15_sub(arctan_Q15, pi_half_Q15);
        }
    }
    else
    {
        if (yx_Q15 > 0)
        {
            deg_Q15 = atan_linear_interpolation(aptatan2Handle, yx_Q15);
        }
        else
        {
            arctan_Q15 = atan_linear_interpolation(aptatan2Handle, -yx_Q15);
            deg_Q15 = -arctan_Q15;
        }
    }

    return deg_Q15;
}

Q15 arctangent2_cal(atan2_handle *aptatan2Handle, Q15 y_Q15, Q15 x_Q15, Q15 arct_Q15)
{
    Q15 theta_Q15 = 0;
    Q15 pi_Q15 = aptatan2Handle->pi_Q15;
    Q15 pi_half_Q15 = aptatan2Handle->pi_half_Q15;

    if (x_Q15 > 0)
        theta_Q15 = arct_Q15;
    else if (y_Q15 >= 0 && x_Q15 < 0)
        theta_Q15 = Q15_add(pi_Q15, arct_Q15);
    else if (y_Q15 < 0 && x_Q15 < 0)
        theta_Q15 = Q15_sub(arct_Q15, pi_Q15);
    else if (y_Q15 > 0 && x_Q15 == 0)
        theta_Q15 = pi_half_Q15;
    else if (y_Q15 < 0 && x_Q15 == 0)
        theta_Q15 = -pi_half_Q15;

    return theta_Q15;
}

Q15 atan2_LUT(atan2_handle *aptatan2Handle, Q15 y_Q15, Q15 x_Q15)
{
    float x = Q15toFloat(x_Q15);
    float y = Q15toFloat(y_Q15);
    float theta = atan2(y, x);
    Q15 theta_Q15 = FloatoQ15(theta);

    return theta_Q15;
}
