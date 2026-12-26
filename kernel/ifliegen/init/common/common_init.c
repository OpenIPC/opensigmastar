#include <linux/sched.h>
#include "cam_os_wrapper.h"
#include "cam_sysfs.h"
#include "mi_common_cjson.h"
#include "mi_common_modparam.h"
#include "mi_common_process.h"
#include "mi_common_rgnsub.h"
#include "mi_device.h"
#include "mi_module.h"

#define JSON_PATH_LEN 128

extern char  g_modParamPath[JSON_PATH_LEN];
extern char  g_configJsonPath[JSON_PATH_LEN];
extern char *gp_jsonPath;

int    core_module_init(void);
void   core_module_exit(void);
void   recode_timestamp(int mark, const char *name);
MI_S32 MI_DEVICE_RemoteWrapper(unsigned short socid, MI_ModuleId_e module_id, int cmd, void *arg, int len);
cJSON *MI_COMMON_MODPARAM_GetCjsonObjectItem(const char *const modid, const char *const val_name);
char * MI_COMMON_CJSON_GetConfigJsonPath(void);
cJSON *MI_COMMON_CJSON_GetCustomerCjson(const char *path);
void   MI_COMMON_CJSON_FreeCustomerCjson(const char *path);

MI_BOOL MI_DEVICE_IsCurrentExiting(void)
{
    return !!(current->flags & PF_EXITING);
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

void MI_COMMON_RecodeTimeStamp(int mark, const char *name)
{
#ifdef CONFIG_SGS_PROFILING_TIME
    recode_timestamp(mark, name);
#endif
}

module_param_string(g_modParamPath, g_modParamPath, sizeof(g_modParamPath), 0644);
module_param_string(g_configJsonPath, g_configJsonPath, sizeof(g_configJsonPath), 0644);
module_param(gp_jsonPath, charp, 0444);

EXPORT_SYMBOL(MI_DEVICE_Register);
EXPORT_SYMBOL(MI_DEVICE_Unregister);
EXPORT_SYMBOL(MI_DEVICE_RemoteWrapper);
EXPORT_SYMBOL(MI_DEVICE_NotifyMiSysExit);
EXPORT_SYMBOL(MI_DEVICE_GetClass);
EXPORT_SYMBOL(MI_DEVICE_GetTgid);
EXPORT_SYMBOL(MI_DEVICE_IsMmExist);
EXPORT_SYMBOL(MI_DEVICE_GetProcModuleDir);
EXPORT_SYMBOL(MI_DEVICE_GetProcHalDir_Tag);
EXPORT_SYMBOL(MI_DEVICE_SetProcHalDir_Tag);
EXPORT_SYMBOL(MI_DEVICE_VersionShow);
EXPORT_SYMBOL(MI_DEVICE_DebugShow);
EXPORT_SYMBOL(MI_DEVICE_DebugWrite);
EXPORT_SYMBOL(MI_DEVICE_NumberShow);
EXPORT_SYMBOL(MI_DEVICE_NumberWrite);

EXPORT_SYMBOL(MI_COMMON_ModuleIdToPrefixName);
EXPORT_SYMBOL(MI_COMMON_RecodeTimeStamp);

EXPORT_SYMBOL(MI_COMMON_MODPARAM_GetCjsonObjectItem);
EXPORT_SYMBOL(MI_COMMON_MODPARAM_GETVALUE);
EXPORT_SYMBOL(MI_COMMON_MODPARAM_GETSTRING);
EXPORT_SYMBOL(MI_COMMON_MODPARAM_GETARRAY);

EXPORT_SYMBOL(MI_COMMON_PROCESS_GetResKeyVal);
EXPORT_SYMBOL(MI_COMMON_PROCESS_FindResourcePidByKey);
EXPORT_SYMBOL(MI_COMMON_PROCESS_CheckResourceExist);
EXPORT_SYMBOL(MI_COMMON_PROCESS_AddResource);
EXPORT_SYMBOL(MI_COMMON_PROCESS_DelResource);
EXPORT_SYMBOL(MI_COMMON_PROCESS_RegisterEarlyFreeCb);
EXPORT_SYMBOL(MI_COMMON_PROCESS_ExitFull);
EXPORT_SYMBOL(MI_COMMON_PROCESS_Exit);

EXPORT_SYMBOL(MI_COMMON_CJSON_GetConfigJsonPath);
EXPORT_SYMBOL(MI_COMMON_CJSON_GetCustomerCjson);
EXPORT_SYMBOL(MI_COMMON_CJSON_FreeCustomerCjson);
EXPORT_SYMBOL(MI_COMMON_CJSON_Load);
EXPORT_SYMBOL(MI_COMMON_CJSON_Parse);
EXPORT_SYMBOL(MI_COMMON_CJSON_Print);
EXPORT_SYMBOL(MI_COMMON_CJSON_Delete);
EXPORT_SYMBOL(MI_COMMON_CJSON_HasObjectItem);
EXPORT_SYMBOL(MI_COMMON_CJSON_GetObjectItem);
EXPORT_SYMBOL(MI_COMMON_CJSON_GetArraySize);
EXPORT_SYMBOL(MI_COMMON_CJSON_GetArrayItem);

EXPORT_SYMBOL(MI_COMMON_RGNSUB_InitRgn);
EXPORT_SYMBOL(MI_COMMON_RGNSUB_DeinitRgn);
EXPORT_SYMBOL(MI_COMMON_RGNSUB_InitClipRgn);
EXPORT_SYMBOL(MI_COMMON_RGNSUB_EmptyClipRgn);
EXPORT_SYMBOL(MI_COMMON_RGNSUB_IsEmptyClipRgn);
EXPORT_SYMBOL(MI_COMMON_RGNSUB_AddClipRect);
EXPORT_SYMBOL(MI_COMMON_RGNSUB_SubtractRgn);
EXPORT_SYMBOL(MI_COMMON_RGNSUB_DbgDumpRgn);

MI_MODULE_ENTRY(core_module_init, core_module_exit);
