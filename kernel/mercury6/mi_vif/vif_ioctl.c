#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/proc_fs.h>
#include <linux/string.h>

#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_sys_datatype.h"
#include "mi_vif_datatype.h"
#include "mi_vif_impl.h"
#include "vif_ioctl.h"
#include "mi_print.h"

#define AUTO_LOCK(env, mutex)                \
    do                                       \
    {                                        \
        MI_DEVICE_Context_t *_env = env;     \
        CamOsMutexLock(&mutex);              \
        _env->pstMutex = &mutex;             \
    } while (0)

MI_S32 MI_VIF_IOCTL_CreateDevGroup(MI_DEVICE_Context_t *env, void *ptr);
MI_S32 MI_VIF_IOCTL_CreateDevGroupExt(MI_DEVICE_Context_t *env, void *ptr);
MI_S32 MI_VIF_IOCTL_DestroyDevGroup(MI_DEVICE_Context_t *env, void *ptr);
MI_S32 MI_VIF_IOCTL_GetDevGroupAttr(MI_DEVICE_Context_t *env, void *ptr);
MI_S32 MI_VIF_IOCTL_CallBackTaskRegister(MI_DEVICE_Context_t *env, void *ptr);
MI_S32 MI_VIF_IOCTL_CallBackTaskUnRegister(MI_DEVICE_Context_t *env, void *ptr);
MI_DBG_LEVEL_e MI_DEVICE_GetDebugLevel(void);
struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
MI_DEVICE_Object_t *MI_DEVICE_Instance(void);
MI_BOOL MI_DEVICE_IsDebugFileMatch(const char *str);
MI_BOOL MI_DEVICE_IsDebugFuncMatch(const char *str);
MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction(int cmd);

static CamOsMutex_t mutex;

MI_S32 MI_VIF_IOCTL_CreateDevGroup(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_GroupDevAttr_t *pstGroupDevAttr = (MI_VIF_GroupDevAttr_t *)ptr;
    MI_VIF_GROUP u32VifGroup = pstGroupDevAttr->GroupId;
    MI_VIF_GroupAttr_t *pstGroupAttr = &pstGroupDevAttr->stGroupAttr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VIF_IMPL_CreateDevGroup(u32VifGroup, pstGroupAttr);

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_CreateDevGroupExt(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_GroupDevExtAttr_t *pstGroupDevExtAttr = (MI_VIF_GroupDevExtAttr_t *)ptr;
    MI_VIF_GROUP u32VifGroup = pstGroupDevExtAttr->GroupId;
    MI_VIF_GroupAttr_t *pstGroupAttr = &pstGroupDevExtAttr->stGroupAttr;
    MI_VIF_GroupExtAttr_t *pstGroupExtAttr = &pstGroupDevExtAttr->stGroupExtAttr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VIF_IMPL_CreateDevGroupExt(u32VifGroup, pstGroupAttr, pstGroupExtAttr);

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_DestroyDevGroup(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_DestroyGroup_t *pstGroupDevAttr = (MI_VIF_DestroyGroup_t *)ptr;
    MI_VIF_GROUP u32VifGroup = pstGroupDevAttr->GroupId;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VIF_IMPL_DestroyDevGroup(u32VifGroup);

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_GetDevGroupAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_GroupDevAttr_t *pstGroupDevAttr = (MI_VIF_GroupDevAttr_t *)ptr;
    MI_VIF_GROUP u32VifGroup = pstGroupDevAttr->GroupId;
    MI_VIF_GroupAttr_t *pstGroupAttr = &pstGroupDevAttr->stGroupAttr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VIF_IMPL_GetDevGroupAttr(u32VifGroup, pstGroupAttr);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_SetDevAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_SetDevAttr_t *pstSetDevAttr = (MI_VIF_SetDevAttr_t *)ptr;
    MI_VIF_DEV u32VifDev = pstSetDevAttr->u32VifDev;
    MI_VIF_DevAttr_t *pstDevAttr = &pstSetDevAttr->stDevAttr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VIF_IMPL_SetDevAttr(u32VifDev, pstDevAttr);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_GetDevAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_GetDevAttr_t *pstGetDevAttr = (MI_VIF_GetDevAttr_t *)ptr;
    MI_VIF_DEV u32VifDev = pstGetDevAttr->u32VifDev;
    MI_VIF_DevAttr_t *pstDevAttr = &pstGetDevAttr->stDevAttr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VIF_IMPL_GetDevAttr(u32VifDev, pstDevAttr);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_EnableDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_EnableDev_t *pstEnableDev = (MI_VIF_EnableDev_t *)ptr;
    MI_VIF_DEV u32VifDev = pstEnableDev->u32VifDev;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VIF_IMPL_EnableDev(u32VifDev);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_DisableDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_DisableDev_t *pstDIsableDev = (MI_VIF_DisableDev_t *)ptr;
    MI_VIF_DEV u32VifDev = pstDIsableDev->u32VifDev;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VIF_IMPL_DisableDev(u32VifDev);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_GetDevStatus(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_GetDevStatus_t *pstDev2SnrPadMux = (MI_VIF_GetDevStatus_t *)ptr;
    MI_VIF_DevStatus_t *pstVifDevStatus = &pstDev2SnrPadMux->pstVifDevStatus;
    MI_U32 u32Vifdev = pstDev2SnrPadMux->u32Vifdev;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VIF_IMPL_GetDevStatus(u32Vifdev, pstVifDevStatus);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_SetOutputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_IoctlOutputPortAttr_t *pstSetChnPortAttr = (MI_VIF_IoctlOutputPortAttr_t *)ptr;
    MI_VIF_DEV u32VifDev = pstSetChnPortAttr->u32VifDev;
    MI_VIF_PORT u32ChnPort = pstSetChnPortAttr->u32PortId;
    MI_VIF_OutputPortAttr_t *pstAttr = &pstSetChnPortAttr->stAttr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VIF_IMPL_SetOutputPortAttr(u32VifDev, u32ChnPort, pstAttr);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_GetOutputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_IoctlOutputPortAttr_t *pstGetChnPortAttr = (MI_VIF_IoctlOutputPortAttr_t *)ptr;
    MI_VIF_DEV u32VifDev = pstGetChnPortAttr->u32VifDev;
    MI_VIF_PORT u32ChnPort = pstGetChnPortAttr->u32PortId;
    MI_VIF_OutputPortAttr_t *pstAttr = &pstGetChnPortAttr->stAttr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VIF_IMPL_GetOutputPortAttr(u32VifDev, u32ChnPort, pstAttr);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_EnableOutputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_DevPort_t *pstEnableChnPort = (MI_VIF_DevPort_t *)ptr;
    MI_VIF_DEV u32VifDev = pstEnableChnPort->u32VifDev;
    MI_VIF_PORT u32ChnPort = pstEnableChnPort->u32ChnPort;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VIF_IMPL_EnableOutputPort(u32VifDev, u32ChnPort);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_DisableOutputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_DevPort_t *pstDisableChnPort = (MI_VIF_DevPort_t *)ptr;
    MI_VIF_DEV u32VifDev = pstDisableChnPort->u32VifDev;
    MI_VIF_PORT u32ChnPort = pstDisableChnPort->u32ChnPort;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VIF_IMPL_DisableOutputPort(u32VifDev, u32ChnPort);

    return s32Ret;
}

static MI_S32 MI_VIF_IOCTL_Query(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_Query_t *pstQuery = (MI_VIF_Query_t *)ptr;
    MI_VIF_DEV u32VifDev = pstQuery->u32VifDev;
    MI_VIF_PORT u32ChnPort = pstQuery->u32ChnPort;
    MI_VIF_DevPortStat_t *pstStat = &pstQuery->stStat;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_VIF_IMPL_Query(u32VifDev, u32ChnPort, pstStat);

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_CallBackTaskRegister(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_InternalCallBackParamCfg_t *pstInternalCBParamcfg = (MI_VIF_InternalCallBackParamCfg_t *)ptr;
    MI_VIF_DEV u32VifDev = pstInternalCBParamcfg->u32Vifdev;
    MI_VIF_IMPL_CallBackParam_t pstInternalCBParam;

    memset(&pstInternalCBParam, 0, sizeof(MI_VIF_IMPL_CallBackParam_t));
    AUTO_LOCK(env, mutex);
    CamOsPrintf("MI_VIF_IOCTL_CallBackTask_Register u32VifDev=%d\n", u32VifDev);
    memcpy(&pstInternalCBParam.stCallBackParam, pstInternalCBParamcfg->stCallBackParam, sizeof(MI_VIF_CallBackParam_t));
    s32Ret = MI_VIF_IMPL_CallBackTaskRegister(u32VifDev, &pstInternalCBParam);

    return s32Ret;
}

MI_S32 MI_VIF_IOCTL_CallBackTaskUnRegister(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VIF_InternalCallBackParamCfg_t *pstInternalCBParamcfg = (MI_VIF_InternalCallBackParamCfg_t *)ptr;
    MI_VIF_DEV u32Vifdev = pstInternalCBParamcfg->u32Vifdev;
    MI_VIF_IMPL_CallBackParam_t pstInternalCBParam;

    memset(&pstInternalCBParam, 0, sizeof(MI_VIF_IMPL_CallBackParam_t));
    AUTO_LOCK(env, mutex);
    memcpy(&pstInternalCBParam.stCallBackParam, pstInternalCBParamcfg->stCallBackParam, sizeof(MI_VIF_CallBackParam_t));
    s32Ret = MI_VIF_IMPL_CallBackTaskUnRegister(u32Vifdev, &pstInternalCBParam);

    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t g_ioctlTable[E_MI_VIF_CMD_MAX] = {
    MI_VIF_IOCTL_CreateDevGroup,
    MI_VIF_IOCTL_CreateDevGroupExt,
    MI_VIF_IOCTL_DestroyDevGroup,
    MI_VIF_IOCTL_GetDevGroupAttr,
    MI_VIF_IOCTL_SetDevAttr,
    MI_VIF_IOCTL_GetDevAttr,
    MI_VIF_IOCTL_EnableDev,
    MI_VIF_IOCTL_DisableDev,
    MI_VIF_IOCTL_GetDevStatus,
    MI_VIF_IOCTL_SetOutputPortAttr,
    MI_VIF_IOCTL_GetOutputPortAttr,
    MI_VIF_IOCTL_EnableOutputPort,
    MI_VIF_IOCTL_DisableOutputPort,
    MI_VIF_IOCTL_Query,
    MI_VIF_IOCTL_CallBackTaskRegister,
    MI_VIF_IOCTL_CallBackTaskUnRegister,
};

static inline void MI_VIF_IOCTL_Insmod(const char *name)
{
    MI_COMMON_Print("module [%s] init\n", name);
    MI_VIF_IMPL_Insmod();
}

static void MI_VIF_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    CamOsMutexLock(&mutex);
    MI_VIF_IMPL_Init();
    CamOsMutexUnlock(&mutex);
}

static void MI_VIF_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    CamOsMutexLock(&mutex);
    MI_VIF_IMPL_DeInit();
    CamOsMutexUnlock(&mutex);
}

MODULE_LICENSE("Proprietary");
MODULE_AUTHOR("Sigmastar");

static MI_DEVICE_Object_t EXTRA_MODULE_NAME__midevice = {
    .name = "vif",
    .ioctl_table = g_ioctlTable,
    .table_size = E_MI_VIF_CMD_MAX,
    .connected = MI_VIF_IOCTL_ProcessInit,
    .disconnected = MI_VIF_IOCTL_ProcessExit,
};

static MI_DBG_LEVEL_e debug_level = MI_DBG_WRN;
static char debug_file[256];
static char debug_func[256];
module_param(debug_level, uint, 0644);
module_param_string(debug_file, debug_file, sizeof(debug_file), 0644);
module_param_string(debug_func, debug_func, sizeof(debug_func), 0644);

static struct proc_dir_entry *debug_level_file;
static struct proc_dir_entry *debug_file_file;
static struct proc_dir_entry *debug_func_file;
static struct proc_dir_entry *module_version_file;

MI_DBG_LEVEL_e MI_DEVICE_GetDebugLevel(void)
{
    return debug_level;
}

inline struct proc_dir_entry *MI_DEVICE_GetSelfDir(void)
{
    return EXTRA_MODULE_NAME__midevice.dir;
}

MI_DEVICE_Object_t *MI_DEVICE_Instance(void)
{
    return &EXTRA_MODULE_NAME__midevice;
}

MI_BOOL MI_DEVICE_IsDebugFileMatch(const char *str)
{
    const char *p;

    if (!debug_file[0])
        return FALSE;
    p = strrchr(str, '/');
    if (p)
        str = p + 1;
    return strstr(debug_file, str) ? TRUE : FALSE;
}

MI_BOOL MI_DEVICE_IsDebugFuncMatch(const char *str)
{
    if (!debug_func[0])
        return FALSE;
    return strstr(debug_func, str) ? TRUE : FALSE;
}

MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction(int cmd)
{
    int nr = _IOC_NR(cmd);

    if (nr < E_MI_VIF_CMD_MAX)
        return g_ioctlTable[nr];
    return NULL;
}

static int __init EXTRA_MODULE_NAME__module_init(void)
{
    INIT_LIST_HEAD(&EXTRA_MODULE_NAME__midevice.list);
    CamOsMutexInit(&mutex);
    EXTRA_MODULE_NAME__midevice.dir = proc_mkdir("mi_vif", MI_DEVICE_GetProcModuleDir());
    debug_level_file = proc_create_data("debug_level", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_number_ops, &debug_level);
    debug_file_file = proc_create_data("debug_file", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_debug_file_ops, debug_file);
    debug_func_file = proc_create_data("debug_func", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_debug_func_ops, debug_func);
    module_version_file = proc_create_data("module_version_file", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_version_ops,
                                           "Sigmastar Module mi_vif version: project_commit.4314ad5 sdk_commit.0912413 build_time.20211116181525");
    MI_VIF_IOCTL_Insmod(EXTRA_MODULE_NAME__midevice.name);
    return MI_DEVICE_Register(&EXTRA_MODULE_NAME__midevice);
}

static void __exit EXTRA_MODULE_NAME__module_exit(void)
{
    proc_remove(debug_level_file);
    proc_remove(debug_file_file);
    proc_remove(debug_func_file);
    proc_remove(module_version_file);
    proc_remove(EXTRA_MODULE_NAME__midevice.dir);
    CamOsMutexDestroy(&mutex);
    MI_DEVICE_Unregister(&EXTRA_MODULE_NAME__midevice);
}

module_init(EXTRA_MODULE_NAME__module_init);
module_exit(EXTRA_MODULE_NAME__module_exit);
