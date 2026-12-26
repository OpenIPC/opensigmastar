#ifndef _ATAN2_LUT_H_
#define _ATAN2_LUT_H_

typedef struct ATAN2_LUT_Handle_s ATAN2_LUT_Handle_t;

#include "q15.h"

struct ATAN2_LUT_Handle_s
{
    int *atan2Table;
    Q15 piQ15;
    Q15 piHalfQ15;
    Q15 D1_Q15;
};

typedef struct ATAN2_LUT_Handle_s ATAN2_LUT_Handle_t;

void ATAN2_LUT_Init(ATAN2_LUT_Handle_t *aptatan2Handle, int *atan2_table);

Q15 ATAN2_LUT_Lut(ATAN2_LUT_Handle_t *aptatan2Handle, Q15 y_Q15, Q15 x_Q15);

#endif
