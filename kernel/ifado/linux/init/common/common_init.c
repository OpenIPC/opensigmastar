#include <linux/sched.h>
#include "mi_common_datatype.h"
#include "mi_common_internal.h"

MI_BOOL MI_DEVICE_IsCurrentExiting(void);
int     MI_DEVICE_IsMmExist(void);
int     MI_DEVICE_GetPid(void);
int     MI_DEVICE_GetTgid(void);
int     core_module_init(void);
void    core_module_exit(void);

MI_BOOL MI_DEVICE_IsCurrentExiting(void)
{
    return current->flags & PF_EXITING;
}

int MI_DEVICE_IsMmExist(void)
{
    return current->mm != NULL;
}

int MI_DEVICE_GetPid(void)
{
    return current->pid;
}

int MI_DEVICE_GetTgid(void)
{
    return current->tgid;
}

MI_MODULE_DEFINE(common, core_module_init, core_module_exit);
