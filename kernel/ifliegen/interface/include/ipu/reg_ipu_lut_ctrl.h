#ifndef _REG_IPU_LUT_CTRL_H_
#define _REG_IPU_LUT_CTRL_H_

typedef struct _reg_ipu_lut_ctrl_ reg_ipu_lut_ctrl;

#include "ipu_std_datatype.h"

struct _reg_ipu_lut_ctrl_
{
    union
    {
        struct
        {
            volatile uint32_t lut_reg_rd_sel_0 : 4;
            volatile uint32_t table0_param_init_0_rsvd_2 : 28;
        };
        volatile uint32_t table0_param_init_0;
    };
    union
    {
        struct
        {
            volatile uint32_t vec_cutin_disable : 1;
            volatile uint32_t vec_cutin_ctrl_rsvd_2 : 31;
        };
        volatile uint32_t vec_cutin_ctrl;
    };
};

typedef struct _reg_ipu_lut_ctrl_ reg_ipu_lut_ctrl;

#endif
