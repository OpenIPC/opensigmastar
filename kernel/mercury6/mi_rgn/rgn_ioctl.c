#include <linux/module.h>
#include <linux/moduleparam.h>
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
#include "mi_rgn_datatype.h"
#include "rgn_ioctl.h"
#include "mi_print.h"
#include "mi_rgn_internal.h"
#include "mi_rgn_impl.h"

#define AUTO_LOCK(env, mutex)                \
    do                                       \
    {                                        \
        MI_DEVICE_Context_t *_env = env;     \
        CamOsMutexLock(&mutex);              \
        _env->pstMutex = &mutex;             \
    } while (0)

static MI_S32 MI_RGN_IOCTL_Init(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_RGN_IOCTL_DeInit(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_RGN_IOCTL_Create(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_RGN_IOCTL_Destroy(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_RGN_IOCTL_GetAttr(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_RGN_IOCTL_SetBitMap(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_RGN_IOCTL_AttachToChn(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_RGN_IOCTL_DetachFromChn(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_RGN_IOCTL_SetDisplayAttr(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_RGN_IOCTL_GetDisplayAttr(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_RGN_IOCTL_GetCanvasInfo(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_RGN_IOCTL_UpdateCanvas(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_RGN_IOCTL_ScaleRect(MI_DEVICE_Context_t *env, void *ptr);
static inline void mi_rgn_insmod(const char *name);
static void mi_rgn_process_init(MI_COMMON_Client_t *client);
static void mi_rgn_process_exit(MI_COMMON_Client_t *client);
struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
MI_DEVICE_Object_t *MI_DEVICE_Instance(void);
MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction(int cmd);

static CamOsMutex_t mutex;

static MI_S32 MI_RGN_IOCTL_Init(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_RGN_PaletteTable_t *pstInit = *(MI_RGN_PaletteTable_t **)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_RGN_IMPL_Init(pstInit);
    return s32Ret;
}

static MI_S32 MI_RGN_IOCTL_DeInit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_RGN_IMPL_DeInit();
    return s32Ret;
}

static MI_S32 MI_RGN_IOCTL_Create(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_RGN_CreatePara_t *pstCreate = (MI_RGN_CreatePara_t *)ptr;
    MI_RGN_HANDLE hHandle = pstCreate->hHandle;
    MI_RGN_Attr_t *pstRgnAttr = &pstCreate->stRegion;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_RGN_IMPL_Create(hHandle, pstRgnAttr);
    return s32Ret;
}

static MI_S32 MI_RGN_IOCTL_Destroy(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_RGN_HANDLE hHandle = *(MI_RGN_HANDLE *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_RGN_IMPL_Destroy(hHandle);
    return s32Ret;
}

static MI_S32 MI_RGN_IOCTL_GetAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_RGN_CreatePara_t *pstGetAttr = (MI_RGN_CreatePara_t *)ptr;
    MI_RGN_HANDLE hHandle = pstGetAttr->hHandle;
    MI_RGN_Attr_t *pstRegion = &pstGetAttr->stRegion;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_RGN_IMPL_GetAttr(hHandle, pstRegion);
    return s32Ret;
}

static MI_S32 MI_RGN_IOCTL_SetBitMap(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_RGN_SetBitMapPara_t *pstSetBitMap = (MI_RGN_SetBitMapPara_t *)ptr;
    MI_RGN_HANDLE hHandle = pstSetBitMap->hHandle;
    MI_RGN_Bitmap_t *pstBitMap = &pstSetBitMap->stBitmap;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_RGN_IMPL_SetBitMap(hHandle, pstBitMap);
    return s32Ret;
}

static MI_S32 MI_RGN_IOCTL_AttachToChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_RGN_AttachToChnPara_t *pstAttachToChn = (MI_RGN_AttachToChnPara_t *)ptr;
    MI_RGN_HANDLE hHandle = pstAttachToChn->hHandle;
    MI_RGN_ChnPort_t *pstChnPort = &pstAttachToChn->stChnPort;
    MI_RGN_ChnPortParam_t *pstChnAttr = &pstAttachToChn->stChnAttr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_RGN_IMPL_AttachToChn(hHandle, pstChnPort, pstChnAttr);
    return s32Ret;
}

static MI_S32 MI_RGN_IOCTL_DetachFromChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_RGN_DetachFromChnPara_t *pstDetechAttr = (MI_RGN_DetachFromChnPara_t *)ptr;
    MI_RGN_HANDLE hHandle = pstDetechAttr->hHandle;
    MI_RGN_ChnPort_t *pstChnPort = &pstDetechAttr->stChnPort;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_RGN_IMPL_DetachFromChn(hHandle, pstChnPort);
    return s32Ret;
}

static MI_S32 MI_RGN_IOCTL_SetDisplayAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_RGN_AttachToChnPara_t *pstSetDispAttr = (MI_RGN_AttachToChnPara_t *)ptr;
    MI_RGN_HANDLE hHandle = pstSetDispAttr->hHandle;
    MI_RGN_ChnPort_t *pstChnPort = &pstSetDispAttr->stChnPort;
    MI_RGN_ChnPortParam_t *pstChnPortPara = &pstSetDispAttr->stChnAttr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_RGN_IMPL_SetDisplayAttr(hHandle, pstChnPort, pstChnPortPara);
    return s32Ret;
}

static MI_S32 MI_RGN_IOCTL_GetDisplayAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_RGN_AttachToChnPara_t *pstGetDispAttr = (MI_RGN_AttachToChnPara_t *)ptr;
    MI_RGN_HANDLE hHandle = pstGetDispAttr->hHandle;
    MI_RGN_ChnPort_t *pstChnPort = &pstGetDispAttr->stChnPort;
    MI_RGN_ChnPortParam_t *pstChnPortPara = &pstGetDispAttr->stChnAttr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_RGN_IMPL_GetDisplayAttr(hHandle, pstChnPort, pstChnPortPara);
    return s32Ret;
}

static MI_S32 MI_RGN_IOCTL_GetCanvasInfo(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_RGN_GetCanvasInfoPara_t *pstGetCanvasInfo = (MI_RGN_GetCanvasInfoPara_t *)ptr;
    MI_RGN_HANDLE hHandle = pstGetCanvasInfo->hHandle;
    MI_RGN_CanvasInfo_t *pstCanvasInfo = &pstGetCanvasInfo->stCanvasInfo;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_RGN_IMPL_GetCanvasInfo(hHandle, pstCanvasInfo);
    return s32Ret;
}

static MI_S32 MI_RGN_IOCTL_UpdateCanvas(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_RGN_HANDLE hHandle = *(MI_RGN_HANDLE *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_RGN_IMPL_UpdateCanvas(hHandle);
    return s32Ret;
}

static MI_S32 MI_RGN_IOCTL_ScaleRect(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_RGN_ScaleRectPara_t *pstScaleRect = (MI_RGN_ScaleRectPara_t *)ptr;
    MI_RGN_ChnPort_t *pstChnPort = &pstScaleRect->stChnPort;
    MI_RGN_Size_t *pstCanvasSize = &pstScaleRect->stCanvasSize;
    MI_RGN_Size_t *pstScreenSize = &pstScaleRect->stScreenSize;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_RGN_IMPL_ScaleRect(pstChnPort, pstCanvasSize, pstScreenSize);
    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t ioctl_table[] = {
    MI_RGN_IOCTL_Init,
    MI_RGN_IOCTL_DeInit,
    MI_RGN_IOCTL_Create,
    MI_RGN_IOCTL_Destroy,
    MI_RGN_IOCTL_GetAttr,
    MI_RGN_IOCTL_SetBitMap,
    MI_RGN_IOCTL_AttachToChn,
    MI_RGN_IOCTL_DetachFromChn,
    MI_RGN_IOCTL_SetDisplayAttr,
    MI_RGN_IOCTL_GetDisplayAttr,
    MI_RGN_IOCTL_GetCanvasInfo,
    MI_RGN_IOCTL_UpdateCanvas,
    MI_RGN_IOCTL_ScaleRect,
};

static inline void mi_rgn_insmod(const char *name)
{
    MI_COMMON_Print("module [%s] init\n", name);
    mi_rgn_SetEnv();
}

static void mi_rgn_process_init(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
}

static void mi_rgn_process_exit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    CamOsMutexLock(&mutex);
    MI_RGN_IMPL_DeInit();
    CamOsMutexUnlock(&mutex);
}

MODULE_LICENSE("Proprietary");
MODULE_AUTHOR("malloc.peng@sigmastar.com.cn");

static MI_DEVICE_Object_t EXTRA_MODULE_NAME__midevice = {
    .name = "rgn",
    .ioctl_table = ioctl_table,
    .table_size = ARRAY_SIZE(ioctl_table),
    .connected = mi_rgn_process_init,
    .disconnected = mi_rgn_process_exit,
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

    if (nr < ARRAY_SIZE(ioctl_table))
        return ioctl_table[nr];
    return NULL;
}

static int __init mi_rgn_module_init(void)
{
    INIT_LIST_HEAD(&EXTRA_MODULE_NAME__midevice.list);
    CamOsMutexInit(&mutex);
    EXTRA_MODULE_NAME__midevice.dir = proc_mkdir("mi_rgn", MI_DEVICE_GetProcModuleDir());
    debug_level_file = proc_create_data("debug_level", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_number_ops, &debug_level);
    debug_file_file = proc_create_data("debug_file", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_debug_file_ops, debug_file);
    debug_func_file = proc_create_data("debug_func", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_debug_func_ops, debug_func);
    module_version_file = proc_create_data("module_version_file", 0640, EXTRA_MODULE_NAME__midevice.dir, &mi_device_version_ops,
                                           "Sigmastar Module mi_rgn version: project_commit.4314ad5 sdk_commit.0912413 build_time.20211116181528");
    mi_rgn_insmod(EXTRA_MODULE_NAME__midevice.name);
    return MI_DEVICE_Register(&EXTRA_MODULE_NAME__midevice);
}

static void __exit mi_rgn_module_exit(void)
{
    proc_remove(debug_level_file);
    proc_remove(debug_file_file);
    proc_remove(debug_func_file);
    proc_remove(module_version_file);
    proc_remove(EXTRA_MODULE_NAME__midevice.dir);
    CamOsMutexDestroy(&mutex);
    MI_DEVICE_Unregister(&EXTRA_MODULE_NAME__midevice);
}

module_init(mi_rgn_module_init);
module_exit(mi_rgn_module_exit);
