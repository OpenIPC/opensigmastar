#ifndef _IMPL_DISP_HAL_LINUX_DRV_DISP_OS_HEADER_H_
#define _IMPL_DISP_HAL_LINUX_DRV_DISP_OS_HEADER_H_

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"

typedef struct
{
    MI_S32 argc;
    MI_U8 *argv[128];
} DRV_DISP_OS_StrConfig_t;

typedef struct
{
    MI_S32 s32Id;
    CamOsMutex_t stMutxCfg;
} DRV_DISP_OS_MutexConfig_t;

#endif
