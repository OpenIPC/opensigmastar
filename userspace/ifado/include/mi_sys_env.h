#ifndef _MI_SYS_ENV_H_
#define _MI_SYS_ENV_H_

#include "mi_common_datatype.h"

typedef enum
{
    E_MI_SYS_RUN_ON_DUAL_OS_LINUX_USER_SIDE,
    E_MI_SYS_RUN_ON_RTOS_SIDE,
    E_MI_SYS_RUN_ON_LINUX_USER_SIDE,
    E_MI_SYS_RUN_ON_LINUX_KERNEL_SIDE,
    E_MI_SYS_RUN_ENV_INVALID,
} MI_SYS_RunEnv_e;

MI_S32 MI_SYS_GetRunEnvOnce(MI_U16 u16SocId, MI_SYS_RunEnv_e *peRunEnv);

#endif
