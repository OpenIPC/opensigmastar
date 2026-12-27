#ifndef _SS_DEFLOAT_PARAM_H_
#define _SS_DEFLOAT_PARAM_H_


#include "ms_platform.h"

typedef struct
{
    u16 reg_ven_defloat_grad_thr;
    u8 reg_ven_defloat_mvd_thr;
    s16 reg_ven_defloat_intra8_penalty;
    s16 reg_ven_defloat_intra16_penalty;
    s16 reg_ven_defloat_intra32_penalty;
} defloat_params_t;

#endif
