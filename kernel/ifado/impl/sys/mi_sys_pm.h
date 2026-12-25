#ifndef _IMPL_SYS_MI_SYS_PM_H_
#define _IMPL_SYS_MI_SYS_PM_H_

#include "../../interface/include/sys/mi_sys_impl.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "mi_common_datatype.h"

MI_BOOL MI_SYS_PM_StrCheck(mi_sys_DevPassRTInfo_t *pstRTInfo, MI_SYS_DevPass_t *pstDevPass);

MI_S32 MI_SYS_PM_StrSuspend(void);

MI_S32 MI_SYS_PM_StrSuspendLate(void);

MI_S32 MI_SYS_PM_StrResumeEarly(void);

MI_S32 MI_SYS_PM_StrResume(void);

MI_S32 MI_SYS_PM_PostSuspendDevPass(MI_SYS_DevPass_t *pstDevPass, mi_sys_TaskStatus_e eTaskStatus);

#endif
