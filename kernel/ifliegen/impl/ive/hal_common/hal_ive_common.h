#ifndef _HAL_IVE_COMMON_H_
#define _HAL_IVE_COMMON_H_


#include "drv_types.h"

extern u32 g_u32BurstOutstanding;

typedef enum
{
    E_HAL_IVE_CONFIG_WH_CHECK_NONE = 0,
    E_HAL_IVE_CONFIG_WH_CHECK_MATCH = 1,
    E_HAL_IVE_CONFIG_WH_CHECK_INPUT = 2,
    E_HAL_IVE_CONFIG_WH_CHECK_OUTPUT = 4,
} HAL_IVE_CONFIG_WH_CHECK_e;

typedef enum
{
    E_HAL_IVE_SUCCESS = 0,
    E_HAL_IVE_FAIL = 1,
} HAL_IVE_RET_e;

#endif
