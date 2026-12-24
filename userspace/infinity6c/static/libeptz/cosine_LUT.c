#include "cosine_lut.h"

Q15 cosine_LUT(sine_handle *aptsineHandle, Q15 x_Q15)
{
    Q15 data_Q15;
    Q15 deg_Q15;
    Q15 pi_inv_Q15 = aptsineHandle->pi_inv_Q15;
    Q15 d90_Q15 = aptsineHandle->d90_Q15;

    deg_Q15 = Q15_mul(x_Q15, 180 * pi_inv_Q15);
    deg_Q15 = Q15_add(deg_Q15, d90_Q15);
    data_Q15 = sine_cal(aptsineHandle, deg_Q15);

    return data_Q15;
}
