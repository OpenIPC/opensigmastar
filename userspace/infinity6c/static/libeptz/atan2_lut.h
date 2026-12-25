#ifndef _ATAN2_LUT_H_
#define _ATAN2_LUT_H_

#include "q15.h"

struct _atan2_handle
{
    short *atan2Table;
    Q15 pi_Q15;
    Q15 pi_half_Q15;
    Q15 D1_Q15;
};

typedef struct _atan2_handle atan2_handle;

void atan2_init(atan2_handle *aptatan2Handle, short *atan2_table);

Q15 atan2_LUT(atan2_handle *aptatan2Handle, Q15 y_Q15, Q15 x_Q15);

Q15 atan_linear_interpolation(atan2_handle *aptatan2Handle, Q15 xy);

Q15 atan_cal(atan2_handle *aptatan2Handle, Q15 yx_Q15, Q15 xy_Q15);

Q15 arctangent2_cal(atan2_handle *aptatan2Handle, Q15 y_Q15, Q15 x_Q15, Q15 arct_Q15);

#endif
