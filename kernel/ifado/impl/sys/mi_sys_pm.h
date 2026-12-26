#ifndef _IMPL_SYS_MI_SYS_PM_H_
#define _IMPL_SYS_MI_SYS_PM_H_

#include "../../interface/include/sys/mi_sys_impl.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "mi_common_datatype.h"

static inline void MI_SYS_PM_RuntimeTryWake(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 u8PassId)
{
}

static inline void MI_SYS_PM_RuntimeTrySleep(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 u8PassId)
{
}

static inline MI_S32 MI_SYS_PM_RuntimeResumeDevPass(MI_SYS_DevPass_t *pstDevPass)
{
    return MI_SUCCESS;
}

static inline MI_S32 MI_SYS_PM_RuntimeSuspendDevPass(MI_SYS_DevPass_t *pstDevPass)
{
    return MI_SUCCESS;
}

#endif
