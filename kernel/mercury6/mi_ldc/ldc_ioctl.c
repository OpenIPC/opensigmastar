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
#include "mi_ldc_datatype.h"
#include "mi_eptz_linux.h"
#include "mi_ldc_impl_datatype.h"
#include "ldc_ioctl.h"
#include "mi_print.h"
#include "mi_ldc_impl.h"

#define AUTO_LOCK(env, mutex)                \
    do                                       \
    {                                        \
        MI_DEVICE_Context_t *_env = env;     \
        CamOsMutexLock(&mutex);              \
        _env->pstMutex = &mutex;             \
    } while (0)

typedef enum
{
    E_MI_LDC_CMD_CREATE_DEVICE,
    E_MI_LDC_CMD_DESTROY_DEVICE,
    E_MI_LDC_CMD_CREATE_CHANNEL,
    E_MI_LDC_CMD_DESTROY_CHANNEL,
    E_MI_LDC_CMD_GET_OUTPUT_PORT_ATTR,
    E_MI_LDC_CMD_SET_OUTPUT_PORT_ATTR,
    E_MI_LDC_CMD_START_CHANNEL,
    E_MI_LDC_CMD_STOP_CHANNEL,
    E_MI_LDC_CMD_SET_CHN_PARAM,
    E_MI_LDC_CMD_DO_LUT_DIRECT_TASK,
    E_MI_LDC_CMD_GET_CHN_ATTR,
    E_MI_LDC_CMD_MAX,
} MI_LDC_Cmd_e;

static CamOsMutex_t mutex;

static MI_S32 MI_LDC_IOCTL_CreateDevice(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_LDC_CreateDevice_t *pstCreateDev = (MI_LDC_CreateDevice_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_LDC_IMPL_CreateDevice(pstCreateDev->devId);

    return s32Ret;
}

static MI_S32 MI_LDC_IOCTL_DestroyDevice(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_LDC_DEV devId = *(MI_LDC_DEV *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_LDC_IMPL_DestroyDevice(devId);

    return s32Ret;
}

static void MI_LDC_IOCTL_ChnAttrToV2(MI_LDC_ChnAttrV2_t *pstDst, const MI_LDC_ChnAttr_t *pstSrc)
{
    memset(pstDst, 0, sizeof(MI_LDC_ChnAttrV2_t));
    pstDst->eMode = pstSrc->eMode;
    pstDst->bUseProjection3x3Matrix = pstSrc->bUseProjection3x3Matrix;
    memcpy(pstDst->as32Projection3x3Matrix, pstSrc->as32Projection3x3Matrix, sizeof(pstDst->as32Projection3x3Matrix));
    pstDst->u16UserSliceNum = pstSrc->u16UserSliceNum;
    pstDst->u32FocalLengthX = pstSrc->u16FocalLength;
    pstDst->u32FocalLengthY = pstSrc->u16FocalLength;
    pstDst->pConfigAddr = pstSrc->pConfigAddr;
    pstDst->u32ConfigSize = pstSrc->u32ConfigSize;
    pstDst->eInfoType = pstSrc->eInfoType;
    pstDst->stDispMapInfo = pstSrc->stDispMapInfo;
}

static void MI_LDC_IOCTL_ChnAttrFromV2(MI_LDC_ChnAttr_t *pstDst, const MI_LDC_ChnAttrV2_t *pstSrc)
{
    pstDst->eMode = pstSrc->eMode;
    pstDst->bUseProjection3x3Matrix = pstSrc->bUseProjection3x3Matrix;
    memcpy(pstDst->as32Projection3x3Matrix, pstSrc->as32Projection3x3Matrix, sizeof(pstDst->as32Projection3x3Matrix));
    pstDst->u16UserSliceNum = pstSrc->u16UserSliceNum;
    pstDst->u16FocalLength = min_t(MI_U32, pstSrc->u32FocalLengthX, 0xffff);
    pstDst->eInfoType = pstSrc->eInfoType;
}

static void MI_LDC_IOCTL_ChnParamToV2(MI_LDC_ChnParamV2_t *pstDst, const MI_LDC_ChnParam_t *pstSrc)
{
    memset(pstDst, 0, sizeof(MI_LDC_ChnParamV2_t));
    pstDst->bUseProjection3x3Matrix = pstSrc->bUseProjection3x3Matrix;
    memcpy(pstDst->as32Projection3x3Matrix, pstSrc->as32Projection3x3Matrix, sizeof(pstDst->as32Projection3x3Matrix));
    pstDst->u32FocalLengthX = pstSrc->u16FocalLength;
    pstDst->u32FocalLengthY = pstSrc->u16FocalLength;
    pstDst->pConfigAddr = pstSrc->pConfigAddr;
    pstDst->u32ConfigSize = pstSrc->u32ConfigSize;
    pstDst->stDispMapInfo = pstSrc->stDispMapInfo;
}

static MI_S32 MI_LDC_IOCTL_CreateChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_LDC_CreateChannel_t *pstCreateChn = (MI_LDC_CreateChannel_t *)ptr;
    MI_LDC_CreateChannelV2_t stCreateChnInfo;

    if (_IOC_SIZE(env->u32Cmd) >= sizeof(MI_LDC_CreateChannelV2_t))
    {
        memcpy(&stCreateChnInfo, ptr, sizeof(MI_LDC_CreateChannelV2_t));
    }
    else
    {
        stCreateChnInfo.devId = pstCreateChn->devId;
        stCreateChnInfo.chnId = pstCreateChn->chnId;
        MI_LDC_IOCTL_ChnAttrToV2(&stCreateChnInfo.stChnnAttr, &pstCreateChn->stChnnAttr);
    }
    AUTO_LOCK(env, mutex);
    s32Ret = MI_LDC_IMPL_CreateChannelV3(stCreateChnInfo.devId, stCreateChnInfo.chnId, &stCreateChnInfo.stChnnAttr);

    return s32Ret;
}

static MI_S32 MI_LDC_IOCTL_DestroyChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_LDC_DestroyChannel_t stDestroyChnInfo = *(MI_LDC_DestroyChannel_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_LDC_IMPL_DestroyChannel(stDestroyChnInfo.devId, stDestroyChnInfo.chnId);

    return s32Ret;
}

static MI_S32 MI_LDC_IOCTL_SetOutputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_LDC_SetOutputPortAttr_t *pstSetOutputAttr = (MI_LDC_SetOutputPortAttr_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_LDC_IMPL_SetOutputPortAttr(pstSetOutputAttr->devId, pstSetOutputAttr->chnId, &pstSetOutputAttr->stSetOutputAttr);

    return s32Ret;
}

static MI_S32 MI_LDC_IOCTL_GetOutputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_LDC_GetOutputPortAttr_t *pstGetOutputAttr = (MI_LDC_GetOutputPortAttr_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_LDC_IMPL_GetOutputPortAttr(pstGetOutputAttr->devId, pstGetOutputAttr->chnId, &pstGetOutputAttr->stGetOutputAttr);

    return s32Ret;
}

static MI_S32 MI_LDC_IOCTL_StartChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_LDC_StartChannel_t *pstStartChn = (MI_LDC_StartChannel_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_LDC_IMPL_StartChannel(pstStartChn->devId, pstStartChn->chnId);

    return s32Ret;
}

static MI_S32 MI_LDC_IOCTL_StopChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_LDC_StopChannel_t *pstStopChn = (MI_LDC_StopChannel_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_LDC_IMPL_StopChannel(pstStopChn->devId, pstStopChn->chnId);

    return s32Ret;
}

static MI_S32 MI_LDC_IOCTL_GetChnAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_LDC_GetChnAttr_t *pstGetChnAttr = (MI_LDC_GetChnAttr_t *)ptr;
    MI_LDC_ChnAttrV2_t stChnAttr;

    memset(&stChnAttr, 0, sizeof(stChnAttr));
    AUTO_LOCK(env, mutex);
    s32Ret = MI_LDC_IMPL_GetChnAttr(pstGetChnAttr->devId, pstGetChnAttr->chnId, &stChnAttr);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    if (_IOC_SIZE(env->u32Cmd) >= sizeof(MI_LDC_GetChnAttrV2_t))
        ((MI_LDC_GetChnAttrV2_t *)ptr)->stChnAttr = stChnAttr;
    else
        MI_LDC_IOCTL_ChnAttrFromV2(&pstGetChnAttr->stChnAttr, &stChnAttr);

    return s32Ret;
}

static MI_S32 MI_LDC_IOCTL_SetChnParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_LDC_SetChnParam_t *pstSetChnParam = (MI_LDC_SetChnParam_t *)ptr;
    MI_LDC_ChnParamV2_t stChnParam;

    if (_IOC_SIZE(env->u32Cmd) >= sizeof(MI_LDC_SetChnParamV2_t))
        stChnParam = ((MI_LDC_SetChnParamV2_t *)ptr)->stChnParam;
    else
        MI_LDC_IOCTL_ChnParamToV2(&stChnParam, &pstSetChnParam->stChnParam);

    AUTO_LOCK(env, mutex);
    s32Ret = MI_LDC_IMPL_SetChnParam(pstSetChnParam->devId, pstSetChnParam->chnId, &stChnParam);

    return s32Ret;
}

static MI_S32 MI_LDC_IOCTL_DoLutDirectTask(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_LDC_DoLutDirectTask_t *pstDoLutTask = (MI_LDC_DoLutDirectTask_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_LDC_IMPL_DoLutDirectTask(pstDoLutTask->devId, pstDoLutTask->chnId, &pstDoLutTask->stLutTask);

    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t g_ioctlTable[E_MI_LDC_CMD_MAX] = {
    [E_MI_LDC_CMD_CREATE_DEVICE] = MI_LDC_IOCTL_CreateDevice,
    [E_MI_LDC_CMD_DESTROY_DEVICE] = MI_LDC_IOCTL_DestroyDevice,
    [E_MI_LDC_CMD_CREATE_CHANNEL] = MI_LDC_IOCTL_CreateChannel,
    [E_MI_LDC_CMD_DESTROY_CHANNEL] = MI_LDC_IOCTL_DestroyChannel,
    [E_MI_LDC_CMD_GET_OUTPUT_PORT_ATTR] = MI_LDC_IOCTL_GetOutputPortAttr,
    [E_MI_LDC_CMD_SET_OUTPUT_PORT_ATTR] = MI_LDC_IOCTL_SetOutputPortAttr,
    [E_MI_LDC_CMD_START_CHANNEL] = MI_LDC_IOCTL_StartChannel,
    [E_MI_LDC_CMD_STOP_CHANNEL] = MI_LDC_IOCTL_StopChannel,
    [E_MI_LDC_CMD_SET_CHN_PARAM] = MI_LDC_IOCTL_SetChnParam,
    [E_MI_LDC_CMD_DO_LUT_DIRECT_TASK] = MI_LDC_IOCTL_DoLutDirectTask,
    [E_MI_LDC_CMD_GET_CHN_ATTR] = MI_LDC_IOCTL_GetChnAttr,
};

static inline void mi_ldc_insmod(const char *name)
{
    MI_COMMON_Print("module [%s] init\n", name);
}

static void mi_ldc_process_init(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    CamOsMutexLock(&mutex);
    MI_LDC_IMPL_Init();
    CamOsMutexUnlock(&mutex);
}

static void mi_ldc_process_exit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    CamOsMutexLock(&mutex);
    MI_LDC_IMPL_DeInit();
    CamOsMutexUnlock(&mutex);
}

MODULE_LICENSE("Proprietary");
MODULE_AUTHOR("Sigmastar");

static MI_DEVICE_Object_t EXTRA_MODULE_NAME__midevice = {
    .name = "ldc",
    .minor = 0,
    .ioctl_table = g_ioctlTable,
    .table_size = E_MI_LDC_CMD_MAX,
    .connected = mi_ldc_process_init,
    .disconnected = mi_ldc_process_exit,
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

    if (nr < E_MI_LDC_CMD_MAX)
        return g_ioctlTable[nr];
    return NULL;
}

static int __init EXTRA_MODULE_NAME__module_init(void)
{
    INIT_LIST_HEAD(&EXTRA_MODULE_NAME__midevice.list);
    CamOsMutexInit(&mutex);
    EXTRA_MODULE_NAME__midevice.dir = proc_mkdir("mi_ldc", MI_DEVICE_GetProcModuleDir());
    debug_level_file = proc_create_data("debug_level", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_number_ops, &debug_level);
    debug_file_file = proc_create_data("debug_file", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_debug_file_ops, debug_file);
    debug_func_file = proc_create_data("debug_func", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_debug_func_ops, debug_func);
    module_version_file = proc_create_data("module_version_file", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_version_ops,
                                           "Sigmastar Module mi_ldc version: project_commit.4314ad5 sdk_commit.0912413 build_time.20211116181504");
    mi_ldc_insmod(EXTRA_MODULE_NAME__midevice.name);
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
