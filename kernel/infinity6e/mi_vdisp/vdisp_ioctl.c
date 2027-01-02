#include <linux/module.h>
#include <linux/ioctl.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/proc_fs.h>
#include <linux/string.h>

#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_common_internal.h"
#include "mi_module.h"
#include "mi_vdisp_datatype.h"
#include "vdisp_ioctl.h"
#include "mi_print.h"
#include "mi_sys_debug.h"
#include "mi_vdisp_impl.h"

static DEFINE_MUTEX(mutex);

static MI_S32 MI_VDISP_IOCTL_Init(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;

    AUTO_LOCK(env, mutex);
    DBG_INFO(67, "<%s> \n", __func__);
    s32Ret = MI_VDISP_IMPL_Init();
    return s32Ret;
}

static MI_S32 MI_VDISP_IOCTL_Exit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;

    AUTO_LOCK(env, mutex);
    DBG_INFO(78, "<%s>\n", __func__);
    s32Ret = MI_VDISP_IMPL_Exit();
    return s32Ret;
}

static MI_S32 MI_VDISP_IOCTL_OpenDevice(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDISP_DEV *pstDev = (MI_VDISP_DEV *)ptr;
    MI_VDISP_DEV DevId = *pstDev;

    AUTO_LOCK(env, mutex);
    DBG_INFO(90, "<%s> DevId: %d.\n", __func__, DevId);
    s32Ret = MI_VDISP_IMPL_OpenDevice(DevId);
    return s32Ret;
}

static MI_S32 MI_VDISP_IOCTL_CloseDevice(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDISP_DEV *pstDev = (MI_VDISP_DEV *)ptr;
    MI_VDISP_DEV DevId = *pstDev;

    AUTO_LOCK(env, mutex);
    DBG_INFO(102, "<%s> DevId: %d.\n", __func__, DevId);
    s32Ret = MI_VDISP_IMPL_CloseDevice(DevId);
    return s32Ret;
}

static MI_S32 MI_VDISP_IOCTL_SetOutputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDISP_SetOutputPortAttr_t *pstArg = (MI_VDISP_SetOutputPortAttr_t *)ptr;
    MI_VDISP_DEV DevId = pstArg->DevId;
    MI_VDISP_PORT PortId = pstArg->PortId;
    MI_VDISP_OutputPortAttr_t *pstOutputPortAttr = &pstArg->stOutputPortAttr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(117, "<%s>\n", __func__);
    s32Ret = MI_VDISP_IMPL_SetOutputPortAttr(DevId, PortId, pstOutputPortAttr);
    return s32Ret;
}

static MI_S32 MI_VDISP_IOCTL_GetOutputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDISP_GetOutputPortAttr_t *pstArg = (MI_VDISP_GetOutputPortAttr_t *)ptr;
    MI_VDISP_DEV DevId = pstArg->DevId;
    MI_VDISP_PORT PortId = pstArg->PortId;
    MI_VDISP_OutputPortAttr_t *pstOutputPortAttr = &pstArg->stOutputPortAttr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(132, "<%s>\n", __func__);
    s32Ret = MI_VDISP_IMPL_GetOutputPortAttr(DevId, PortId, pstOutputPortAttr);
    return s32Ret;
}

static MI_S32 MI_VDISP_IOCTL_SetInputChannelAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDISP_SetInputChnAttr_t *pstArg = (MI_VDISP_SetInputChnAttr_t *)ptr;
    MI_VDISP_DEV DevId = pstArg->DevId;
    MI_VDISP_CHN ChnId = pstArg->ChnId;
    MI_VDISP_InputChnAttr_t *pstInputChnAttr = &pstArg->stInputChnAttr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(147, "<%s> .\n", __func__);
    s32Ret = MI_VDISP_IMPL_SetInputChannelAttr(DevId, ChnId, pstInputChnAttr);
    return s32Ret;
}

static MI_S32 MI_VDISP_IOCTL_GetInputChannelAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDISP_GetInputChnAttr_t *pstArg = (MI_VDISP_GetInputChnAttr_t *)ptr;
    MI_VDISP_DEV DevId = pstArg->DevId;
    MI_VDISP_CHN ChnId = pstArg->ChnId;
    MI_VDISP_InputChnAttr_t *pstInputChnAttr = &pstArg->stInputChnAttr;

    AUTO_LOCK(env, mutex);
    DBG_INFO(162, "<%s> .\n", __func__);
    s32Ret = MI_VDISP_IMPL_GetInputChannelAttr(DevId, ChnId, pstInputChnAttr);
    return s32Ret;
}

static MI_S32 MI_VDISP_IOCTL_EnableInputChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDISP_EnableInputChn_t *pstArg = (MI_VDISP_EnableInputChn_t *)ptr;
    MI_VDISP_DEV DevId = pstArg->DevId;
    MI_VDISP_CHN ChnId = pstArg->ChnId;

    AUTO_LOCK(env, mutex);
    DBG_INFO(176, "<%s> Dev: %d, Chn: %d.\n", __func__, DevId, ChnId);
    s32Ret = MI_VDISP_IMPL_EnableInputChannel(DevId, ChnId);
    return s32Ret;
}

static MI_S32 MI_VDISP_IOCTL_DisableInputChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDISP_DisableInputChn_t *pstArg = (MI_VDISP_DisableInputChn_t *)ptr;
    MI_VDISP_DEV DevId = pstArg->DevId;
    MI_VDISP_CHN ChnId = pstArg->ChnId;

    AUTO_LOCK(env, mutex);
    DBG_INFO(190, "<%s> Dev: %d, Chn: %d.\n", __func__, DevId, ChnId);
    s32Ret = MI_VDISP_IMPL_DisableInputChannel(DevId, ChnId);
    return s32Ret;
}

static MI_S32 MI_VDISP_IOCTL_StartDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDISP_DEV *pstDev = (MI_VDISP_DEV *)ptr;
    MI_VDISP_DEV DevId = *pstDev;

    AUTO_LOCK(env, mutex);
    DBG_INFO(203, "<%s> Dev: %d.\n", __func__, DevId);
    s32Ret = MI_VDISP_IMPL_StartDev(DevId);
    return s32Ret;
}

static MI_S32 MI_VDISP_IOCTL_StopDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDISP_DEV *pstDev = (MI_VDISP_DEV *)ptr;
    MI_VDISP_DEV DevId = *pstDev;

    AUTO_LOCK(env, mutex);
    DBG_INFO(216, "<%s> Dev: %d.\n", __func__, DevId);
    s32Ret = MI_VDISP_IMPL_StopDev(DevId);
    return s32Ret;
}

static MI_DEVICE_WrapperFunction_t ioctl_table[] = {
    MI_VDISP_IOCTL_Init,
    MI_VDISP_IOCTL_Exit,
    MI_VDISP_IOCTL_OpenDevice,
    MI_VDISP_IOCTL_CloseDevice,
    MI_VDISP_IOCTL_SetOutputPortAttr,
    MI_VDISP_IOCTL_GetOutputPortAttr,
    MI_VDISP_IOCTL_SetInputChannelAttr,
    MI_VDISP_IOCTL_GetInputChannelAttr,
    MI_VDISP_IOCTL_EnableInputChannel,
    MI_VDISP_IOCTL_DisableInputChannel,
    MI_VDISP_IOCTL_StartDev,
    MI_VDISP_IOCTL_StopDev,
};

static void mi_vdisp_insmod(const char *name)
{
    MI_COMMON_Print("module [%s] init\n", name);
}

/* the open files: the first sets the module up, the last takes it down. Under the mutex, as both run with it */
static int s_clients;

static void mi_vdisp_process_init(MI_COMMON_Client_t *client)
{
    /* what a program before could not close, because another module had a picture */
    if (!s_clients++)
        MI_VDISP_IMPL_Abandon();
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
}

static void mi_vdisp_process_exit(MI_COMMON_Client_t *client)
{
    if (!--s_clients)
        MI_VDISP_IMPL_Abandon();
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
}

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Sigmastar");

MI_MODULE_DECLARE(vdisp, "20210913182332", ioctl_table, ARRAY_SIZE(ioctl_table), mi_vdisp_insmod, mi_vdisp_process_init, mi_vdisp_process_exit, NULL, NULL);
