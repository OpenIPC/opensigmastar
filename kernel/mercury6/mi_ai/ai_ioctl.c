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
#include "mi_aio_datatype.h"
#include "mi_ai_datatype.h"
#include "ai_ioctl.h"
#include "mi_print.h"
#include "mi_ai_impl.h"

#define AUTO_LOCK(env, mutex)                \
    do                                       \
    {                                        \
        MI_DEVICE_Context_t *_env = env;     \
        CamOsMutexLock(&mutex);              \
        _env->pstMutex = &mutex;             \
    } while (0)

static CamOsMutex_t mutex;

static MI_S32 MI_AI_IOCTL_SetPubAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_SetPubAttr_t *pstSetPubAttr = (MI_AI_SetPubAttr_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstSetPubAttr->AiDevId;
    MI_AUDIO_Attr_t *pstAttr = &pstSetPubAttr->stAttr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_SetPubAttr(AiDevId, pstAttr);
    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_GetPubAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_GetPubAttr_t *pstGetPubAttr = (MI_AI_GetPubAttr_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstGetPubAttr->AiDevId;
    MI_AUDIO_Attr_t *pstAttr = &pstGetPubAttr->stAttr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_GetPubAttr(AiDevId, pstAttr);
    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_Enable(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AUDIO_DEV AiDevId = *(MI_AUDIO_DEV *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_Enable(AiDevId);
    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_Disable(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AUDIO_DEV AiDevId = *(MI_AUDIO_DEV *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_Disable(AiDevId);
    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_EnableChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_EnableChn_t *pstEnableChn = (MI_AI_EnableChn_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstEnableChn->AiDevId;
    MI_AI_CHN AiChn = pstEnableChn->AiChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_EnableChn(AiDevId, AiChn);
    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_DisableChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_DisableChn_t *pstDisableChn = (MI_AI_DisableChn_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstDisableChn->AiDevId;
    MI_AI_CHN AiChn = pstDisableChn->AiChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_DisableChn(AiDevId, AiChn);
    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_SetChnParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_SetChnParam_t *pstSetChnParam = (MI_AI_SetChnParam_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstSetChnParam->AiDevId;
    MI_AI_CHN AiChn = pstSetChnParam->AiChn;
    MI_AI_ChnParam_t *pstChnParam = &pstSetChnParam->stChnParam;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_SetChnParam(AiDevId, AiChn, pstChnParam);
    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_GetChnParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_GetChnParam_t *pstGetChnParam = (MI_AI_GetChnParam_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstGetChnParam->AiDevId;
    MI_AI_CHN AiChn = pstGetChnParam->AiChn;
    MI_AI_ChnParam_t *pstChnParam = &pstGetChnParam->stChnParam;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_GetChnParam(AiDevId, AiChn, pstChnParam);
    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_ClrPubAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AUDIO_DEV AiDevId = *(MI_AUDIO_DEV *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_ClrPubAttr(AiDevId);
    return s32Ret;
}

static MI_S32 MI_AI_IOCLT_SetVqeVolume(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_SetVqeVolume_t *pstVqeVolume = (MI_AI_SetVqeVolume_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstVqeVolume->AiDevId;
    MI_AI_CHN AiChn = pstVqeVolume->AiChn;
    MI_S32 s32VolumeDb = pstVqeVolume->s32VolumeDb;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_SetVqeVolume(AiDevId, AiChn, s32VolumeDb);
    return s32Ret;
}

static MI_S32 MI_AI_IOCLT_GetVqeVolume(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_GetVqeVolume_t *pstVqeVolume = (MI_AI_GetVqeVolume_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstVqeVolume->AiDevId;
    MI_AI_CHN AiChn = pstVqeVolume->AiChn;
    MI_S32 *ps32VolumeDb = &pstVqeVolume->s32VolumeDb;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_GetVqeVolume(AiDevId, AiChn, ps32VolumeDb);
    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_Init(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    s32Ret = _MI_AI_Init();
    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_Deinit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    s32Ret = _MI_AI_DeInit();
    return s32Ret;
}

static MI_S32 MI_AI_IOCLT_SetExtAecChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_SetExtAecChn_t *pstExtAecChn = (MI_AI_SetExtAecChn_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstExtAecChn->AiDevId;
    MI_AI_CHN AiChn = pstExtAecChn->AiChn;
    MI_AI_CHN AiAECSndChn = pstExtAecChn->AiAECSndChn;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_SetExtAecChn(AiDevId, AiChn, AiAECSndChn);
    return s32Ret;
}

static MI_S32 MI_AI_IOCLT_GetChipDevNum(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_GetChipDevNum_t *pstGetChipDevNum = (MI_AI_GetChipDevNum_t *)ptr;
    MI_U8 *pu8ChipDevNum = &pstGetChipDevNum->u8ChipDevNum;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_GetChipDevNum(pu8ChipDevNum);
    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_MuteChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_MuteChn_t *pstMuteChn = (MI_AI_MuteChn_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstMuteChn->AiDevId;
    MI_AI_CHN AiChn = pstMuteChn->AiChn;
    MI_BOOL bMute = pstMuteChn->bMute;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_MuteChn(AiDevId, AiChn, bMute);
    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_GetChnMuteStatus(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_GetChnMuteStatus_t *pstGetChnMuteStatus = (MI_AI_GetChnMuteStatus_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstGetChnMuteStatus->AiDevId;
    MI_AI_CHN AiChn = pstGetChnMuteStatus->AiChn;
    MI_BOOL *pbMute = &pstGetChnMuteStatus->bMute;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_GetChnMuteStatus(AiDevId, AiChn, pbMute);
    return s32Ret;
}

static MI_S32 MI_AI_IOCTL_GetChnDataInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_AI_GetChnDataInfo_t *pstGetChnDataInfo = (MI_AI_GetChnDataInfo_t *)ptr;
    MI_AUDIO_DEV AiDevId = pstGetChnDataInfo->AiDevId;
    MI_AI_CHN AiChn = pstGetChnDataInfo->AiChn;
    MI_U32 *pu32MicDataChnCnt = &pstGetChnDataInfo->u32MicDataChnCnt;
    MI_U32 *pu32SrcDataChnCnt = &pstGetChnDataInfo->u32SrcDataChnCnt;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_AI_IMPL_GetChnDataInfo(AiDevId, AiChn, pu32MicDataChnCnt, pu32SrcDataChnCnt);
    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t ioctl_table[] = {
    MI_AI_IOCTL_SetPubAttr,
    MI_AI_IOCTL_GetPubAttr,
    MI_AI_IOCTL_Enable,
    MI_AI_IOCTL_Disable,
    MI_AI_IOCTL_EnableChn,
    MI_AI_IOCTL_DisableChn,
    MI_AI_IOCTL_SetChnParam,
    MI_AI_IOCTL_GetChnParam,
    MI_AI_IOCTL_ClrPubAttr,
    MI_AI_IOCLT_SetVqeVolume,
    MI_AI_IOCLT_GetVqeVolume,
    MI_AI_IOCTL_Init,
    MI_AI_IOCTL_Deinit,
    MI_AI_IOCLT_SetExtAecChn,
    MI_AI_IOCLT_GetChipDevNum,
    MI_AI_IOCTL_MuteChn,
    MI_AI_IOCTL_GetChnMuteStatus,
    MI_AI_IOCTL_GetChnDataInfo,
};

#define MI_AI_IOCTL_NUM (sizeof(ioctl_table) / sizeof(ioctl_table[0]))

static inline void mi_ai_insmod(const char *name)
{
    MI_COMMON_Print("module [%s] init\n", name);
}

static void mi_ai_process_init(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    _MI_AI_Init();
}

static void mi_ai_process_exit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    _MI_AI_DeInit();
}

MODULE_LICENSE("GPL v2");
MODULE_AUTHOR("Sigmastar");

static MI_DEVICE_Object_t EXTRA_MODULE_NAME__midevice = {
    .name = "ai",
    .minor = 0,
    .ioctl_table = ioctl_table,
    .table_size = MI_AI_IOCTL_NUM,
    .connected = mi_ai_process_init,
    .disconnected = mi_ai_process_exit,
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

MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction(int cmd)
{
    int nr = _IOC_NR(cmd);

    if (nr < MI_AI_IOCTL_NUM)
        return ioctl_table[nr];
    return NULL;
}

MI_DBG_LEVEL_e MI_DEVICE_GetDebugLevel(void)
{
    return debug_level;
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

MI_DEVICE_Object_t *MI_DEVICE_Instance(void)
{
    return &EXTRA_MODULE_NAME__midevice;
}

struct proc_dir_entry *MI_DEVICE_GetSelfDir(void)
{
    return EXTRA_MODULE_NAME__midevice.dir;
}

static int __init EXTRA_MODULE_NAME__module_init(void)
{
    INIT_LIST_HEAD(&EXTRA_MODULE_NAME__midevice.list);
    CamOsMutexInit(&mutex);
    EXTRA_MODULE_NAME__midevice.dir = proc_mkdir("mi_ai", MI_DEVICE_GetProcModuleDir());
    debug_level_file = proc_create_data("debug_level", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_number_ops, &debug_level);
    debug_file_file = proc_create_data("debug_file", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_debug_file_ops, debug_file);
    debug_func_file = proc_create_data("debug_func", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_debug_func_ops, debug_func);
    module_version_file = proc_create_data("module_version_file", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_version_ops,
                                           "Sigmastar Module mi_ai version: project_commit.bfeeaaa sdk_commit.460fb72 build_time.20220422200344");
    _MI_AI_IMPL_InitGlobalData();
    mi_ai_insmod("ai");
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
