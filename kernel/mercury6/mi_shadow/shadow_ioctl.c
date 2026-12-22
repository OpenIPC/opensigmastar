#include <linux/module.h>
#include <linux/ioctl.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/proc_fs.h>
#include <linux/string.h>

#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_sys_datatype.h"
#include "mi_shadow_datatype.h"
#include "shadow_ioctl.h"
#include "mi_print.h"
#include "mi_shadow_impl.h"

#define AUTO_LOCK(env, mutex)                \
    do                                       \
    {                                        \
        MI_DEVICE_Context_t *_env = env;     \
        CamOsMutexLock(&mutex);              \
        _env->pstMutex = &mutex;             \
    } while (0)

static CamOsMutex_t mutex;

MI_S32 MI_SHADOW_IOCTL_RegisterDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SHADOW_RegisterDev_t *arg = (MI_SHADOW_RegisterDev_t *)ptr;
    MI_SHADOW_ModuleDevInfo_t *pstModDevInfo = &arg->stModDevInfo;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SHADOW_IMPL_RegisterDev(pstModDevInfo, &arg->hShadow);
    return s32Ret;
}

MI_S32 MI_SHADOW_IOCTL_UnRegisterDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SHADOW_UnRegisterDev_t *pstUnRegDevInfo = (MI_SHADOW_UnRegisterDev_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SHADOW_IMPL_UnRegisterDev(pstUnRegDevInfo->hShadow);
    return s32Ret;
}

MI_S32 MI_SHADOW_IOCTL_GetOutputPortBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SHADOW_GetOutputPortBuf_t *arg = (MI_SHADOW_GetOutputPortBuf_t *)ptr;
    MI_SHADOW_GetPortBuf_t *pstGetPortBuf = &arg->stGetPortBuf;
    MI_SYS_BufConf_t *pstBufCfg = &arg->stBufCfg;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SHADOW_IMPL_GetOutputPortBuf(pstGetPortBuf->hShadow, pstGetPortBuf->u32ChnId, pstGetPortBuf->u32PortId, pstBufCfg,
                                             &pstGetPortBuf->stBufInfo, &arg->bBlockedByRateCtrl, &pstGetPortBuf->hBufHandle);
    return s32Ret;
}

MI_S32 MI_SHADOW_IOCTL_GetInputPortBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SHADOW_GetPortBuf_t *pstGetPortBuf = (MI_SHADOW_GetPortBuf_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SHADOW_IMPL_GetInputPortBuf(pstGetPortBuf->hShadow, pstGetPortBuf->u32ChnId, pstGetPortBuf->u32PortId,
                                            &pstGetPortBuf->stBufInfo, &pstGetPortBuf->hBufHandle);
    return s32Ret;
}

MI_S32 MI_SHADOW_IOCTL_FinishBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SHADOW_FinishBuf_t *pstFinishBuf = (MI_SHADOW_FinishBuf_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SHADOW_IMPL_FinishBuf(pstFinishBuf->hShadow, pstFinishBuf->hBufHandle);
    return s32Ret;
}

MI_S32 MI_SHADOW_IOCTL_RewindBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SHADOW_FinishBuf_t *pstRewindBuf = (MI_SHADOW_FinishBuf_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SHADOW_IMPL_RewindBuf(pstRewindBuf->hShadow, pstRewindBuf->hBufHandle);
    return s32Ret;
}

MI_S32 MI_SHADOW_IOCTL_WaitOnInputTaskAvailable(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SHADOW_WaitOnInputTaskAvailable_t *pstWaitOnInputTaskAvailable = (MI_SHADOW_WaitOnInputTaskAvailable_t *)ptr;

    s32Ret = MI_SHADOW_IMPL_WaitOnInputTaskAvailable(pstWaitOnInputTaskAvailable->hShadow, pstWaitOnInputTaskAvailable->u32TimeOutMs);
    return s32Ret;
}

MI_S32 MI_SHADOW_IOCTL_WaitCallback(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SHADOW_CallbackInfo_t *pstCallbackInfo = (MI_SHADOW_CallbackInfo_t *)ptr;

    s32Ret = MI_SHADOW_IMPL_WaitCallBack(pstCallbackInfo->hShadow, pstCallbackInfo->s32TimeOutMs, &pstCallbackInfo->stChnCurryPort,
                                         &pstCallbackInfo->stChnPeerPort, &pstCallbackInfo->argc, pstCallbackInfo->argv,
                                         &pstCallbackInfo->eCallbackEvent);
    return s32Ret;
}

MI_S32 MI_SHADOW_IOCTL_SetCallbackResult(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SHADOW_SetCallbackResult_t *pstSetCallbackResult = (MI_SHADOW_SetCallbackResult_t *)ptr;

    MI_SHADOW_IMPL_SetCallbackResult(pstSetCallbackResult->hShadow, pstSetCallbackResult->s32Result);
    return MI_SUCCESS;
}

MI_S32 MI_SHADOW_IOCTL_SetChannelStatus(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SHADOW_SetChannelStatus_t *pstSetChnStatus = (MI_SHADOW_SetChannelStatus_t *)ptr;

    return MI_SHADOW_IMPL_SetChannelStatus(pstSetChnStatus->hShadow, pstSetChnStatus->u32ChnId, pstSetChnStatus->u32PortId,
                                           pstSetChnStatus->bEnable, pstSetChnStatus->bChn, pstSetChnStatus->bInputPort);
}

MI_S32 MI_SHADOW_IOCTL_SetInputPortBufExtConf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SHADOW_SetPortExtraConf_t *pstSetPortExtraConf = (MI_SHADOW_SetPortExtraConf_t *)ptr;

    return MI_SHADOW_IMPL_SetInputPortBufExtConf(pstSetPortExtraConf->hShadow, pstSetPortExtraConf->u32ChnId, pstSetPortExtraConf->u32PortId,
                                                 &pstSetPortExtraConf->stBufExtraConf);
}

MI_S32 MI_SHADOW_IOCTL_SetOutputPortBufExtConf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_SHADOW_SetPortExtraConf_t *pstSetPortExtraConf = (MI_SHADOW_SetPortExtraConf_t *)ptr;

    return MI_SHADOW_IMPL_SetOutputPortBufExtConf(pstSetPortExtraConf->hShadow, pstSetPortExtraConf->u32ChnId, pstSetPortExtraConf->u32PortId,
                                                  &pstSetPortExtraConf->stBufExtraConf);
}

MI_S32 MI_SHADOW_IOCTL_ExitEventThread(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SHADOW_UnRegisterDev_t *pstUnRegDevInfo = (MI_SHADOW_UnRegisterDev_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SHADOW_IMPL_ExitEventThread(pstUnRegDevInfo->hShadow);
    return s32Ret;
}

MI_S32 MI_SHADOW_IOCTL_CopyDumpBufFromUser(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SHADOW_CopyDumpBufFromUser_t *pstDumpBuf = (MI_SHADOW_CopyDumpBufFromUser_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SHADOW_IMPL_CopyDumpBufFromUser(pstDumpBuf->hShadow, pstDumpBuf->pDumpBuf);
    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t ioctl_table[] = {
    MI_SHADOW_IOCTL_RegisterDev,
    MI_SHADOW_IOCTL_UnRegisterDev,
    MI_SHADOW_IOCTL_GetOutputPortBuf,
    MI_SHADOW_IOCTL_GetInputPortBuf,
    MI_SHADOW_IOCTL_FinishBuf,
    MI_SHADOW_IOCTL_RewindBuf,
    MI_SHADOW_IOCTL_WaitOnInputTaskAvailable,
    MI_SHADOW_IOCTL_WaitCallback,
    MI_SHADOW_IOCTL_SetCallbackResult,
    MI_SHADOW_IOCTL_SetChannelStatus,
    MI_SHADOW_IOCTL_SetInputPortBufExtConf,
    MI_SHADOW_IOCTL_SetOutputPortBufExtConf,
    MI_SHADOW_IOCTL_ExitEventThread,
    MI_SHADOW_IOCTL_CopyDumpBufFromUser,
};

#define MI_SHADOW_IOCTL_NUM (sizeof(ioctl_table) / sizeof(ioctl_table[0]))

static inline void mi_shadow_insmod(const char *name)
{
    MI_COMMON_Print("module [%s] init\n", name);
}

static void mi_shadow_process_init(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    CamOsMutexLock(&mutex);
    MI_SHADOW_IMPL_Init();
    CamOsMutexUnlock(&mutex);
}

static void mi_shadow_process_exit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    CamOsMutexLock(&mutex);
    MI_SHADOW_IMPL_DeInit();
    CamOsMutexUnlock(&mutex);
}

MODULE_LICENSE("Proprietary");
MODULE_AUTHOR("colin.hu <colin.hu@sigmastar.com.cn>");

static MI_DEVICE_Object_t EXTRA_MODULE_NAME__midevice = {
    .name = "shadow",
    .minor = 0,
    .ioctl_table = ioctl_table,
    .table_size = MI_SHADOW_IOCTL_NUM,
    .connected = mi_shadow_process_init,
    .disconnected = mi_shadow_process_exit,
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

struct proc_dir_entry *MI_DEVICE_GetSelfDir(void)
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

    if (nr < MI_SHADOW_IOCTL_NUM)
        return ioctl_table[nr];
    return NULL;
}

static int __init EXTRA_MODULE_NAME__module_init(void)
{
    INIT_LIST_HEAD(&EXTRA_MODULE_NAME__midevice.list);
    CamOsMutexInit(&mutex);
    EXTRA_MODULE_NAME__midevice.dir = proc_mkdir("mi_shadow", MI_DEVICE_GetProcModuleDir());
    debug_level_file = proc_create_data("debug_level", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_number_ops, &debug_level);
    debug_file_file = proc_create_data("debug_file", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_debug_file_ops, debug_file);
    debug_func_file = proc_create_data("debug_func", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_debug_func_ops, debug_func);
    module_version_file = proc_create_data("module_version_file", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_version_ops,
                                           "Sigmastar Module mi_shadow version: project_commit.4314ad5 sdk_commit.0912413 build_time.20211116181455");
    mi_shadow_insmod(EXTRA_MODULE_NAME__midevice.name);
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
