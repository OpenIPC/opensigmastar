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
#include "mi_module.h"
#include "mi_sys_datatype.h"
#include "mi_rgn_datatype.h"
#include "rgn_ioctl.h"
#include "mi_print.h"
#include "mi_rgn_internal.h"
#include "mi_rgn_impl.h"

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

static DEFINE_MUTEX(mutex);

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

/* the open files: the first sets the module up, the last takes it down. Under the mutex, as both run with it */
static int s_clients;

static void mi_rgn_process_init(MI_COMMON_Client_t *client)
{
    s_clients++;
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
}

static void mi_rgn_process_exit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    if (!--s_clients)
        MI_RGN_IMPL_DeInit();
}

MODULE_LICENSE("GPL");
MODULE_AUTHOR("malloc.peng@sigmastar.com.cn");

MI_MODULE_DECLARE(rgn, "20220607095135", ioctl_table, ARRAY_SIZE(ioctl_table), mi_rgn_insmod, mi_rgn_process_init, mi_rgn_process_exit, NULL, NULL);
