#include <linux/moduleparam.h>
#include <linux/sched.h>
#include "mi_common_datatype.h"
#include "mi_common_internal.h"

extern char  config_json_path[128];
extern char *gp_jsonPath;
extern char  g_ModParamPath[128];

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

module_param_string(config_json_path, config_json_path, sizeof(config_json_path), 0644);
module_param(gp_jsonPath, charp, 0444);
module_param_string(g_ModParamPath, g_ModParamPath, sizeof(g_ModParamPath), 0644);

MI_MODULE_DEFINE(common, core_module_init, core_module_exit);
