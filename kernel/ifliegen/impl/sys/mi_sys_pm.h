#ifndef _MI_SYS_PM_H_
#define _MI_SYS_PM_H_

typedef struct MI_SYS_IMPL_DevPassRTInfo_s MI_SYS_IMPL_DevPassRTInfo_t;
typedef struct MI_SYS_IMPL_DevPass_s MI_SYS_IMPL_DevPass_t;

#include "mi_common_datatype.h"
#include "mi_sys_internal_rel.h"

MI_BOOL MI_SYS_PM_StrTryToFreeze(MI_SYS_IMPL_DevPassRTInfo_t *pstRTInfo, MI_SYS_IMPL_DevPass_t *pstDevPass);

MI_S32 MI_SYS_PM_StrSuspend(void);

MI_S32 MI_SYS_PM_StrSuspendLate(void);

MI_S32 MI_SYS_PM_StrResumeEarly(void);

MI_S32 MI_SYS_PM_StrResume(void);

MI_S32 MI_SYS_PM_AllowToFreeze(MI_SYS_IMPL_DevPass_t *pstDevPass, MI_BOOL bMainWorkerThread);

void MI_SYS_PM_Init(void);

void MI_SYS_PM_Exit(void);

static void MI_SYS_PM_RuntimeTryWake(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 u8PassId);

static void MI_SYS_PM_RuntimeTrySleep(MI_SYS_DRV_HANDLE miSysDrvHandle, MI_U8 u8PassId);

static MI_BOOL MI_SYS_PM_RuntimeSuspendCheck(MI_SYS_IMPL_DevPass_t *pstDevPass);

static MI_S32 MI_SYS_PM_RuntimeSuspendDevPass(MI_SYS_IMPL_DevPass_t *pstDevPass);

static MI_S32 MI_SYS_PM_RuntimeResumeDevPass(MI_SYS_IMPL_DevPass_t *pstDevPass);

static MI_BOOL _MI_SYS_PM_RuntimeIsPrivPd(MI_U32 u32PDId);

#endif
