#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_INC_REG_REG_GPCTRL_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_INC_REG_REG_GPCTRL_H_

#include "../../../../common/inc/mhve_def.h"

typedef struct
{
    union
    {
        struct
        {
            uint16 reg_abort_high_wd_ost_cnt : 9;
            uint16 reg_resvd : 3;
            uint16 reg_color_bar_fc_idex : 3;
            uint16 reg_color_bar_en : 1;
        };
        uint16 reg59;
    };
} ST_RegGpctrl;

#endif
