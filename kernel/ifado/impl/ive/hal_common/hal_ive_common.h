#ifndef _IMPL_IVE_HAL_COMMON_HAL_IVE_COMMON_H_
#define _IMPL_IVE_HAL_COMMON_HAL_IVE_COMMON_H_

#include "cam_os_wrapper.h"

#define IVE_MSG_ERR "(3)"
#define IVE_MSG_WRN "(4)"

#define IVE_MSG(level, fmt, ...) CamOsPrintf("[%s, %s] " fmt, level, __FUNCTION__, ##__VA_ARGS__)

extern u32 g_u32BurstOutstanding;

typedef enum
{
    IVE_CONFIG_WH_CHECK_NONE = 0,
    IVE_CONFIG_WH_CHECK_MATCH = 1,
    IVE_CONFIG_WH_CHECK_INPUT = 2,
    IVE_CONFIG_WH_CHECK_OUTPUT = 4,
} IVE_CONFIG_WH_CHECK_E;

typedef enum
{
    IVE_HAL_SUCCESS = 0,
    IVE_HAL_FAIL = 1,
} IVE_HAL_RET_E;

#endif
