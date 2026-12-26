#ifndef _SCL_INIT_H_
#define _SCL_INIT_H_

#include "mi_common_datatype.h"

typedef enum
{
    E_HAL_SCL_COMMON_INMODE_ISP = 0,
    E_HAL_SCL_COMMON_INMODE_VIF = 1,
    E_HAL_SCL_COMMON_INMODE_RDMA = 2,
    E_HAL_SCL_COMMON_INMODE_RDMA1 = 3,
    E_HAL_SCL_COMMON_INMODE_ROT = 4,
    E_HAL_SCL_COMMON_INMODE_VDEC = 5,
    E_HAL_SCL_COMMON_INMODE_MVOP = 6,
    E_HAL_SCL_COMMON_INMODE_MAX = 7,
} HAL_SCL_COMMON_InModeType_e;

void *HAL_SCL_MODULE_GetDevNodeHandle(void);
void  HAL_SCL_MODULE_MatchIrqID(void *pDevNodeHandle, MI_U32 *pu32IrqID);

#endif
