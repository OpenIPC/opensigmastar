#ifndef _SINE_LUT_H_
#define _SINE_LUT_H_

typedef struct SINE_LUT_SineHandle_s SINE_LUT_SineHandle_t;

#include "q15.h"

struct SINE_LUT_SineHandle_s
{
    int *sineTable;
    Q15 piQ15;
    Q15 piInvQ15;
    Q15 d90Q15;
    Q15 d180_Q15;
    Q15 d270_Q15;
    Q15 d360_Q15;
};

typedef struct SINE_LUT_SineHandle_s SINE_LUT_SineHandle_t;

void SINE_LUT_Init(SINE_LUT_SineHandle_t *aptsineHandle, int *sine_table);

Q15 SINE_LUT_Lut(SINE_LUT_SineHandle_t *aptsineHandle, Q15 x_Q15);

Q15 SINE_LUT_Cal(SINE_LUT_SineHandle_t *aptsineHandle, Q15 deg_Q15);

#endif
