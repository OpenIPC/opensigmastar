#ifndef _IMPL_SYS_MI_SYS_PROC_H_
#define _IMPL_SYS_MI_SYS_PROC_H_

#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_common_datatype.h"
#include <linux/sched.h>

MI_S32 MI_SYS_Proc_DrvInit(void);

void MI_SYS_Proc_DrvExit(void);

MI_S32 MI_SYS_Proc_AllocatorCreate(MI_U8 *allocator_proc_name, mi_sys_AllocatorProcfsOps_t *Ops, void *allocator_private_data);

void MI_SYS_Proc_AllocatorRemove(MI_U8 *allocator_proc_name);

void MI_SYS_Proc_DebugRegister(void);

void MI_SYS_Proc_DebugUnRegister(void);

void MI_SYS_Proc_ShowTask(struct task_struct *p);

#endif
