#ifndef _INTERFACE_INCLUDE_LDC_MI_LDC_INTERNAL_H_
#define _INTERFACE_INCLUDE_LDC_MI_LDC_INTERNAL_H_

#include "../../../mhal/include/ispmid/mhal_vpe_isp.h"
#include "mi_sys_datatype.h"

struct mi_ldc_ChnParam_s
{
    MHalVpeIspRotationType_e eRotType;
    MI_SYS_WindowRect_t stInputRect;
};

typedef struct mi_ldc_ChnParam_s mi_ldc_ChnParam_t;

#endif
