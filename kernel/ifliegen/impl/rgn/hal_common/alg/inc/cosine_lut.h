#ifndef _COSINE_LUT_H_
#define _COSINE_LUT_H_

typedef struct SINE_LUT_SineHandle_s SINE_LUT_SineHandle_t;

#include "q15.h"

Q15 COSINE_LUT_Lut(SINE_LUT_SineHandle_t *aptsineHandle, Q15 x_Q15);

#endif
