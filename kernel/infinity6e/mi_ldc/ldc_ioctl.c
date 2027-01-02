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
#include "mi_module.h"
#include "mi_print.h"
#include "mi_ldc_impl.h"

static DEFINE_MUTEX(mutex);

static MI_S32 MI_LDC_IOCTL_Init(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_LDC_IMPL_Init();

    return s32Ret;
}

static MI_S32 MI_LDC_IOCTL_DeInit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_LDC_IMPL_DeInit();

    return s32Ret;
}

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

static MI_S32 MI_LDC_IOCTL_CreateChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_LDC_CreateChannel_t stCreateChnInfo;

    memcpy(&stCreateChnInfo, ptr, sizeof(MI_LDC_CreateChannel_t));
    AUTO_LOCK(env, mutex);
    s32Ret = MI_LDC_IMPL_CreateChannel_V3(stCreateChnInfo.devId, stCreateChnInfo.chnId, &stCreateChnInfo.stChnnAttr);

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

static MI_S32 MI_LDC_IOCTL_SetChnParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_LDC_SetChnParam_t *pstSetChnParam = (MI_LDC_SetChnParam_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_LDC_IMPL_SetChnParam(pstSetChnParam->devId, pstSetChnParam->chnId, &pstSetChnParam->stChnParam);

    return s32Ret;
}

static MI_S32 MI_LDC_IOCTL_DoLutDirectTask(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_LDC_DoLutDirectTask_t *pstDoLutTask = (MI_LDC_DoLutDirectTask_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_LDC_IMPL_DoLutDirectTask(pstDoLutTask->devId, pstDoLutTask->chnId, pstDoLutTask->stLutTask);

    return s32Ret;
}

static MI_S32 MI_LDC_IOCTL_GetChnAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_LDC_GetChnAttr_t *pstGetChnAttr = (MI_LDC_GetChnAttr_t *)ptr;

    AUTO_LOCK(env, mutex);
    s32Ret = MI_LDC_IMPL_GetChnAttr(pstGetChnAttr->devId, pstGetChnAttr->chnId, &pstGetChnAttr->stChnAttr);

    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t ioctl_table[] = {
    MI_LDC_IOCTL_Init,
    MI_LDC_IOCTL_DeInit,
    MI_LDC_IOCTL_CreateDevice,
    MI_LDC_IOCTL_DestroyDevice,
    MI_LDC_IOCTL_CreateChannel,
    MI_LDC_IOCTL_DestroyChannel,
    MI_LDC_IOCTL_GetOutputPortAttr,
    MI_LDC_IOCTL_StartChannel,
    MI_LDC_IOCTL_StopChannel,
    MI_LDC_IOCTL_SetChnParam,
    MI_LDC_IOCTL_DoLutDirectTask,
    MI_LDC_IOCTL_GetChnAttr,
};

#define MI_LDC_IOCTL_NUM (sizeof(ioctl_table) / sizeof(ioctl_table[0]))

static void mi_ldc_insmod(const char *name)
{
    MI_COMMON_Print("module [%s] init\n", name);
}

static void mi_ldc_process_init(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    MI_LDC_IMPL_Init();
}

static void mi_ldc_process_exit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_LDC_IMPL_DeInit();
}

MI_MODULE_DECLARE(ldc, "20220607095135", ioctl_table, MI_LDC_IOCTL_NUM, mi_ldc_insmod, mi_ldc_process_init, mi_ldc_process_exit, NULL, NULL);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Sigmastar");
