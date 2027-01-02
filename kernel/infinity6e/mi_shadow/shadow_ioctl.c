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
#include "mi_sys_datatype.h"
#include "mi_shadow_datatype.h"
#include "shadow_ioctl.h"
#include "mi_print.h"
#include "mi_shadow_impl.h"

static DEFINE_MUTEX(mutex);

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

static inline void mi_shadow_insmod(const char *name)
{
    MI_COMMON_Print("module [%s] init\n", name);
}

/* the open files: the first sets the module up, the last takes it down. Under the mutex, as both run with it */
static int s_clients;

static void mi_shadow_process_init(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    if (!s_clients++)
        MI_SHADOW_IMPL_Init();
}

static void mi_shadow_process_exit(MI_COMMON_Client_t *client)
{
    printk(KERN_NOTICE "client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    if (!--s_clients)
        MI_SHADOW_IMPL_DeInit();
}

MODULE_LICENSE("GPL");
MODULE_AUTHOR("colin.hu <colin.hu@sigmastar.com.cn>");

MI_MODULE_DECLARE(shadow, "20220607095135", ioctl_table, ARRAY_SIZE(ioctl_table), mi_shadow_insmod, mi_shadow_process_init, mi_shadow_process_exit, NULL, NULL);
