#ifndef _IMPL_SYS_MI_SYS_PM_H_
#define _IMPL_SYS_MI_SYS_PM_H_

#include "sys/mi_sys_impl.h"
#include "sys/mi_sys_internal.h"
#include "sys/mi_sys_internal_rel.h"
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

static inline MI_BOOL MI_SYS_PM_RuntimeIsPrivPd(MI_U32 u32PDId)
{
    return FALSE;
}

MI_S32 MI_SYS_TryToFreeze(void);

extern CamOsMutex_t g_miSysPmNotifyMutex;
void MI_SYS_IMPL_InitPmNotify(void);
void MI_SYS_IMPL_DeInitPmNotify(void);

extern struct CamOsListHead_t g_miSysSuspendedList;

MI_S32 MI_SYS_PM_PostSuspendDevPass(MI_SYS_DevPass_t *pstDevPass, mi_sys_TaskStatus_e eTaskStatus);

MI_BOOL MI_SYS_PM_StrCheck(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass);

MI_S32 MI_SYS_PM_StrSuspend(void);

MI_S32 MI_SYS_PM_StrSuspendLate(void);

MI_S32 MI_SYS_PM_StrResumeEarly(void);

MI_S32 MI_SYS_PM_StrResume(void);

MI_S32 MI_SYS_PM_StrSuspendPrepare(void);

MI_S32 MI_SYS_PM_StrPostSuspend(void);

#endif
