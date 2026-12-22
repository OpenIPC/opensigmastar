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
#include "mi_sensor_datatype.h"
#include "sensor_ioctl.h"
#include "mi_print.h"
#include "mi_sensor_impl.h"

#define AUTO_LOCK(env, mutex)                \
    do                                       \
    {                                        \
        MI_DEVICE_Context_t *_env = env;     \
        CamOsMutexLock(&mutex);              \
        _env->pstMutex = &mutex;             \
    } while (0)

static CamOsMutex_t mutex;

static MI_S32 MI_SENSOR_IOCTL_Enable(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_Enable_t *pstSnrPadId = (MI_SENSOR_Enable_t *)ptr;
    MI_SNR_PADID ePadId = pstSnrPadId->eSnrPadId;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SENSOR_IMPL_Enable(ePadId);
    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_Disable(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_Disable_t *pstSnrPadId = (MI_SENSOR_Disable_t *)ptr;
    MI_SNR_PADID ePadId = pstSnrPadId->eSnrPadId;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SENSOR_IMPL_Disable(ePadId);
    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_GetPadInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_GetPadInfo_t *pstSnrGetPadInfo = (MI_SENSOR_GetPadInfo_t *)ptr;
    MI_SNR_PADID ePadId = pstSnrGetPadInfo->eSnrPadId;
    MI_SNR_PADInfo_t *pstPadInfo = &pstSnrGetPadInfo->stPadInfo;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SENSOR_IMPL_GetPadInfo(ePadId, pstPadInfo);
    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_GetPlaneInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_GetPlaneInfo_t *pstSnrGetPlaneInfo = (MI_SENSOR_GetPlaneInfo_t *)ptr;
    MI_SNR_PADID ePadId = pstSnrGetPlaneInfo->eSnrPadId;
    MI_U32 u32PlaneId = pstSnrGetPlaneInfo->u32PlaneId;
    MI_SNR_PlaneInfo_t *pstPlaneInfo = &pstSnrGetPlaneInfo->stPlaneInfo;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SENSOR_IMPL_GetPlaneInfo(ePadId, u32PlaneId, pstPlaneInfo);
    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_GetFps(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_GetFps_t *pstSnrGetfps = (MI_SENSOR_GetFps_t *)ptr;
    MI_SNR_PADID ePadId = pstSnrGetfps->eSnrPadId;
    MI_U32 *pu32fps = &pstSnrGetfps->u32Fps;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SENSOR_IMPL_GetFps(ePadId, pu32fps);
    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_SetFps(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_SetFps_t *pstSnrSetfps = (MI_SENSOR_SetFps_t *)ptr;
    MI_SNR_PADID ePadId = pstSnrSetfps->eSnrPadId;
    MI_U32 u32fps = pstSnrSetfps->u32Fps;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SENSOR_IMPL_SetFps(ePadId, u32fps);
    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_GetAnadecSrcAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_AnadecSrcAttr_t *pstGetBT656SrcType = (MI_SENSOR_AnadecSrcAttr_t *)ptr;
    MI_SNR_PADID ePadId = pstGetBT656SrcType->eSnrPadId;
    MI_U32 u32PlaneId = pstGetBT656SrcType->u32PlaneId;
    MI_SNR_Anadec_SrcAttr_t *pstSrcType = &pstGetBT656SrcType->stSrcType;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SENSOR_IMPL_GetAnadecSrcType(ePadId, u32PlaneId, pstSrcType);
    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_SetAnadecSrcAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_AnadecSrcAttr_t *pstSetBT656SrcType = (MI_SENSOR_AnadecSrcAttr_t *)ptr;
    MI_SNR_PADID ePadId = pstSetBT656SrcType->eSnrPadId;
    MI_U32 u32PlaneId = pstSetBT656SrcType->u32PlaneId;
    MI_SNR_Anadec_SrcAttr_t *pstSrcType = &pstSetBT656SrcType->stSrcType;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SENSOR_IMPL_SetAnadecSrcType(ePadId, u32PlaneId, pstSrcType);
    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_QueryResCount(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_QueryResCount_t *pstQueryResCount = (MI_SENSOR_QueryResCount_t *)ptr;
    MI_SNR_PADID ePadId = pstQueryResCount->eSnrPadId;
    MI_U32 *pu32ResCount = &pstQueryResCount->u32ResCount;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SENSOR_IMPL_QueryResCount(ePadId, pu32ResCount);
    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_GetRes(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_GetRes_t *pstGetRes = (MI_SENSOR_GetRes_t *)ptr;
    MI_SNR_PADID ePadId = pstGetRes->eSnrPadId;
    MI_U8 u8ResIndex = pstGetRes->u8ResIndex;
    MI_SNR_Res_t *pstRes = &pstGetRes->stSnrRes;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SENSOR_IMPL_GetRes(ePadId, u8ResIndex, pstRes);
    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_GetCurRes(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_GetCurRes_t *pstGetCurRes = (MI_SENSOR_GetCurRes_t *)ptr;
    MI_SNR_PADID ePadId = pstGetCurRes->eSnrPadId;
    MI_U8 *pu8CurResIndex = &pstGetCurRes->u8ResIndex;
    MI_SNR_Res_t *pstCurRes = &pstGetCurRes->stSnrRes;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SENSOR_IMPL_GetCurRes(ePadId, pu8CurResIndex, pstCurRes);
    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_SetRes(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_SetRes_t *pstSetRes = (MI_SENSOR_SetRes_t *)ptr;
    MI_SNR_PADID ePadId = pstSetRes->eSnrPadId;
    MI_U8 u8SetResIndex = pstSetRes->u8ResIndex;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SENSOR_IMPL_SetRes(ePadId, u8SetResIndex);
    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_SetOrien(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_SetOrien_t *pstSetOrien = (MI_SENSOR_SetOrien_t *)ptr;
    MI_SNR_PADID ePadId = pstSetOrien->eSnrPadId;
    MI_BOOL bMirror = pstSetOrien->bMirror;
    MI_BOOL bFlip = pstSetOrien->bFlip;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SENSOR_IMPL_SetOrien(ePadId, bMirror, bFlip);
    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_GetOrien(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_GetOrien_t *pstSetOrien = (MI_SENSOR_GetOrien_t *)ptr;
    MI_SNR_PADID ePadId = pstSetOrien->eSnrPadId;
    MI_BOOL *pbMirror = &pstSetOrien->bMirror;
    MI_BOOL *pbFlip = &pstSetOrien->bFlip;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SENSOR_IMPL_GetOrien(ePadId, pbMirror, pbFlip);
    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_SetPlaneMode(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_SetPlaneMode_t *pstPlaneMode = (MI_SENSOR_SetPlaneMode_t *)ptr;
    MI_SNR_PADID ePadId = pstPlaneMode->eSnrPadId;
    MI_BOOL bEnable = pstPlaneMode->bEnable;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SENSOR_IMPL_SetPlaneMode(ePadId, bEnable);
    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_GetPlaneMode(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_GetPlaneMode_t *pstPlaneMode = (MI_SENSOR_GetPlaneMode_t *)ptr;
    MI_SNR_PADID ePadId = pstPlaneMode->eSnrPadId;
    MI_BOOL *pbmode = &pstPlaneMode->bEnable;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SENSOR_IMPL_GetPlaneMode(ePadId, pbmode);
    return s32Ret;
}

static MI_S32 MI_SENSOR_IOCTL_CustFunction(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SENSOR_CustFunc_t *pstCustFunc = (MI_SENSOR_CustFunc_t *)ptr;
    MI_SNR_PADID ePadId = pstCustFunc->eSnrPadId;
    MI_U32 u32CmdId = pstCustFunc->u32CmdId;
    MI_U32 u32DataSize = pstCustFunc->u32DataSize;
    void *pCustData = pstCustFunc->pCustData;
    MI_SNR_CUST_DIR_e eDir = pstCustFunc->eDir;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_SENSOR_IMPL_CustFunction(ePadId, u32CmdId, u32DataSize, pCustData, eDir);
    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t g_ioctlTable[] = {
    MI_SENSOR_IOCTL_Enable,
    MI_SENSOR_IOCTL_Disable,
    MI_SENSOR_IOCTL_GetPadInfo,
    MI_SENSOR_IOCTL_GetPlaneInfo,
    MI_SENSOR_IOCTL_GetFps,
    MI_SENSOR_IOCTL_SetFps,
    MI_SENSOR_IOCTL_GetAnadecSrcAttr,
    MI_SENSOR_IOCTL_SetAnadecSrcAttr,
    MI_SENSOR_IOCTL_QueryResCount,
    MI_SENSOR_IOCTL_GetRes,
    MI_SENSOR_IOCTL_GetCurRes,
    MI_SENSOR_IOCTL_SetRes,
    MI_SENSOR_IOCTL_SetOrien,
    MI_SENSOR_IOCTL_GetOrien,
    MI_SENSOR_IOCTL_SetPlaneMode,
    MI_SENSOR_IOCTL_GetPlaneMode,
    MI_SENSOR_IOCTL_CustFunction,
};

#define MI_SENSOR_IOCTL_NUM (sizeof(g_ioctlTable) / sizeof(g_ioctlTable[0]))

static inline void MI_SENSOR_IOCTL_Insmod(const char *name)
{
    MI_COMMON_Print("module [%s] init\n", name);
}

static void MI_SENSOR_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    CamOsMutexLock(&mutex);
    MI_SENSOR_IMPL_Init();
    CamOsMutexUnlock(&mutex);
}

static void MI_SENSOR_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    CamOsMutexLock(&mutex);
    MI_SENSOR_IMPL_DeInit();
    CamOsMutexUnlock(&mutex);
}

MODULE_LICENSE("Proprietary");
MODULE_AUTHOR("Sigmastar");

static MI_DEVICE_Object_t EXTRA_MODULE_NAME__midevice = {
    .name = "sensor",
    .minor = 0,
    .ioctl_table = g_ioctlTable,
    .table_size = MI_SENSOR_IOCTL_NUM,
    .connected = MI_SENSOR_IOCTL_ProcessInit,
    .disconnected = MI_SENSOR_IOCTL_ProcessExit,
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

    if (nr < MI_SENSOR_IOCTL_NUM)
        return g_ioctlTable[nr];
    return NULL;
}

static int __init EXTRA_MODULE_NAME__module_init(void)
{
    INIT_LIST_HEAD(&EXTRA_MODULE_NAME__midevice.list);
    CamOsMutexInit(&mutex);
    EXTRA_MODULE_NAME__midevice.dir = proc_mkdir("mi_sensor", MI_DEVICE_GetProcModuleDir());
    debug_level_file = proc_create_data("debug_level", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_number_ops, &debug_level);
    debug_file_file = proc_create_data("debug_file", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_debug_file_ops, debug_file);
    debug_func_file = proc_create_data("debug_func", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_debug_func_ops, debug_func);
    module_version_file = proc_create_data("module_version_file", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_version_ops,
                                           "Sigmastar Module mi_sensor version: project_commit.4314ad5 sdk_commit.0912413 build_time.20211116181439");
    MI_SENSOR_IOCTL_Insmod(EXTRA_MODULE_NAME__midevice.name);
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
