#ifndef _SINE_LUT_H_
#define _SINE_LUT_H_

#include "q15.h"

struct _sine_handle
{
    short *sineTable;
    Q15 pi_Q15;
    Q15 pi_inv_Q15;
    Q15 d90_Q15;
    Q15 d180_Q15;
    Q15 d270_Q15;
    Q15 d360_Q15;
};

typedef struct _sine_handle sine_handle;

void sine_init(sine_handle *aptsineHandle, short *sine_table);

Q15 sine_LUT(sine_handle *aptsineHandle, Q15 x_Q15);

Q15 sine_cal(sine_handle *aptsineHandle, Q15 deg_Q15);

Q15 sine_linear_interpolation(sine_handle *aptsineHandle, Q15 x);

#endif
