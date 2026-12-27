#include "cosine_lut.h"
#include "sine_lut.h"

Q15 COSINE_LUT_Lut(SINE_LUT_SineHandle_t *aptsineHandle, Q15 x_Q15)
{
    Q15 dataQ15;
    Q15 degQ15;
    Q15 piInvQ15 = aptsineHandle->piInvQ15;
    Q15 d90Q15   = aptsineHandle->d90Q15;

    degQ15  = Q15_Add(Q15_Mul(x_Q15, piInvQ15 * 180), d90Q15);
    dataQ15 = SINE_LUT_Cal(aptsineHandle, degQ15);
    return dataQ15;
}
