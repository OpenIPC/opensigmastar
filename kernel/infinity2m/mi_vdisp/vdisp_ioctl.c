#include <linux/module.h>
#include <linux/ioctl.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/proc_fs.h>
#include <linux/string.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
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
    DBG_INFO(68, "<%s> \n", __func__);
    s32Ret = MI_VDISP_IMPL_Init();
    return s32Ret;
}

static MI_S32 MI_VDISP_IOCTL_Exit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;

    AUTO_LOCK(env, mutex);
    DBG_INFO(79, "<%s>\n", __func__);
    s32Ret = MI_VDISP_IMPL_Exit();
    return s32Ret;
}

static MI_S32 MI_VDISP_IOCTL_OpenDevice(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDISP_DEV *pstDev = (MI_VDISP_DEV *)ptr;
    MI_VDISP_DEV DevId = *pstDev;

    AUTO_LOCK(env, mutex);
    DBG_INFO(91, "<%s> DevId: %d.\n", __func__, DevId);
    s32Ret = MI_VDISP_IMPL_OpenDevice(DevId);
    return s32Ret;
}

static MI_S32 MI_VDISP_IOCTL_CloseDevice(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDISP_DEV *pstDev = (MI_VDISP_DEV *)ptr;
    MI_VDISP_DEV DevId = *pstDev;

    AUTO_LOCK(env, mutex);
    DBG_INFO(103, "<%s> DevId: %d.\n", __func__, DevId);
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
    DBG_INFO(118, "<%s>\n", __func__);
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
    DBG_INFO(133, "<%s>\n", __func__);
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
    DBG_INFO(148, "<%s> .\n", __func__);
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
    DBG_INFO(163, "<%s> .\n", __func__);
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
    DBG_INFO(177, "<%s> Dev: %d, Chn: %d.\n", __func__, DevId, ChnId);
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
    DBG_INFO(191, "<%s> Dev: %d, Chn: %d.\n", __func__, DevId, ChnId);
    s32Ret = MI_VDISP_IMPL_DisableInputChannel(DevId, ChnId);
    return s32Ret;
}

static MI_S32 MI_VDISP_IOCTL_StartDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDISP_DEV *pstDev = (MI_VDISP_DEV *)ptr;
    MI_VDISP_DEV DevId = *pstDev;

    AUTO_LOCK(env, mutex);
    DBG_INFO(204, "<%s> Dev: %d.\n", __func__, DevId);
    s32Ret = MI_VDISP_IMPL_StartDev(DevId);
    return s32Ret;
}

static MI_S32 MI_VDISP_IOCTL_StopDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_VDISP_DEV *pstDev = (MI_VDISP_DEV *)ptr;
    MI_VDISP_DEV DevId = *pstDev;

    AUTO_LOCK(env, mutex);
    DBG_INFO(217, "<%s> Dev: %d.\n", __func__, DevId);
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

static void mi_vdisp_process_init(MI_COMMON_Client_t *client)
{
    MI_COMMON_Print("client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    /* what a program before could not close, because another module had a picture */
    MI_VDISP_IMPL_Abandon();
}

static void mi_vdisp_process_exit(MI_COMMON_Client_t *client)
{
    MI_COMMON_Print("client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_VDISP_IMPL_Abandon();
}

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Sigmastar");

#undef MI_MODULE_VERSION
#define MI_MODULE_VERSION "project_commit.c2cb4fc sdk_commit.1e7f3ee build_time.20220616105523"

MI_MODULE_DECLARE(vdisp, ioctl_table, ARRAY_SIZE(ioctl_table), mi_vdisp_insmod, mi_vdisp_process_init, mi_vdisp_process_exit);
