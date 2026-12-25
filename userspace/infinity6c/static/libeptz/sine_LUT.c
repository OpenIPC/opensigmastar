#include <stdlib.h>
#include "sine_lut.h"

#define SINE_TABLE_MAX 90

void sine_init(sine_handle *aptsineHandle, short *sine_table)
{
    aptsineHandle->pi_Q15 = FloatoQ15(3.14159265f);
    aptsineHandle->pi_inv_Q15 = FloatoQ15(0.31830987f);
    aptsineHandle->sineTable = sine_table;
    aptsineHandle->d90_Q15 = IntoQ15(90);
    aptsineHandle->d180_Q15 = IntoQ15(180);
    aptsineHandle->d270_Q15 = IntoQ15(270);
    aptsineHandle->d360_Q15 = IntoQ15(360);
}

Q15 sine_linear_interpolation(sine_handle *aptsineHandle, Q15 x)
{
    Q15 x_int_Q15;
    Q15 x_float_Q15;
    Q15 w_Q15;
    Q15 cur_LUT_Q15;
    Q15 nxt_LUT_Q15;
    Q15 angle_new_Q15;
    int x_int;
    int cur_index;
    int nxt_index;

    x_int = Q15toInt(x);
    x_int_Q15 = IntoQ15(x_int);
    x_float_Q15 = Q15_sub(x, x_int_Q15);
    w_Q15 = x_float_Q15;
    cur_index = x_int;
    nxt_index = x_int + 1;
    if (nxt_index >= SINE_TABLE_MAX)
        nxt_index = SINE_TABLE_MAX;
    cur_LUT_Q15 = aptsineHandle->sineTable[cur_index];
    nxt_LUT_Q15 = aptsineHandle->sineTable[nxt_index];
    angle_new_Q15 = Q15_mul(w_Q15, nxt_LUT_Q15 - cur_LUT_Q15);
    angle_new_Q15 = angle_new_Q15 + cur_LUT_Q15;

    return angle_new_Q15;
}

Q15 sine_cal(sine_handle *aptsineHandle, Q15 deg_Q15)
{
    Q15 theta_Q15;
    Q15 x_Q15;
    Q15 y_Q15;
    Q15 d90_Q15 = aptsineHandle->d90_Q15;
    Q15 d180_Q15 = aptsineHandle->d180_Q15;
    Q15 d270_Q15 = aptsineHandle->d270_Q15;
    Q15 d360_Q15 = aptsineHandle->d360_Q15;
    Q15 data_Q15;
    Q15 deg_Q15_abs;

    deg_Q15_abs = abs(deg_Q15);
    x_Q15 = deg_Q15_abs % d360_Q15;
    y_Q15 = deg_Q15_abs % d90_Q15;
    if (x_Q15 < d90_Q15)
    {
        data_Q15 = sine_linear_interpolation(aptsineHandle, y_Q15);
    }
    else if (x_Q15 < d180_Q15)
    {
        theta_Q15 = Q15_sub(d90_Q15, y_Q15);
        data_Q15 = sine_linear_interpolation(aptsineHandle, theta_Q15);
    }
    else if (x_Q15 < d270_Q15)
    {
        data_Q15 = -sine_linear_interpolation(aptsineHandle, y_Q15);
    }
    else
    {
        theta_Q15 = Q15_sub(d90_Q15, y_Q15);
        data_Q15 = -sine_linear_interpolation(aptsineHandle, theta_Q15);
    }
    if (deg_Q15 < 0)
        data_Q15 = -data_Q15;

    return data_Q15;
}

Q15 sine_LUT(sine_handle *aptsineHandle, Q15 x_Q15)
{
    Q15 data_Q15;
    Q15 deg_Q15;
    Q15 pi_inv_Q15 = aptsineHandle->pi_inv_Q15;

    deg_Q15 = Q15_mul(x_Q15, 180 * pi_inv_Q15);
    data_Q15 = sine_cal(aptsineHandle, deg_Q15);

    return data_Q15;
}
