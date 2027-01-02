#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "common/mi_common_process.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_device.h"
#include "mi_sys_datatype.h"
#include "mi_shadow_datatype.h"
#include "shadow_ioctl.h"
#include "mi_shadow_impl.h"
#include "internal/kernel/mi_module_ioctl.h"

#define MI_SHADOW_RES_KEY_INIT 0
#define MI_SHADOW_RES_KEY_DEV  1

#define MI_SHADOW_RES_KEY(func, val) (((MI_U64)(val) << 32) | (func))

static CamOsRwsem_t mi_shadowApiCallRwsem;

MI_S32 MI_SHADOW_IOCTL_RegisterDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SHADOW_RegisterDev_t *arg = (MI_SHADOW_RegisterDev_t *)ptr;
    MI_SHADOW_ModuleDevInfo_t *pstModDevInfo = &arg->stModDevInfo;
    MI_COMMON_ResourceInfo_t stResInfo = {0};

    AUTO_LOCK(env, mi_shadowApiCallRwsem);
    s32Ret = MI_SHADOW_IMPL_RegisterDev(pstModDevInfo, &arg->hShadow);
    if (s32Ret == MI_SUCCESS)
    {
        MI_HANDLE hshadow = arg->hShadow;

        stResInfo.eModuleId     = E_MI_MODULE_ID_SHADOW;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid        = env->pstClient->pid;
        stResInfo.u64Key        = MI_SHADOW_RES_KEY(MI_SHADOW_RES_KEY_DEV, hshadow);
        stResInfo.pPrivateData  = NULL;
        stResInfo.u32DataSize   = 0;
        MI_COMMON_AddResource(&stResInfo);
    }
    return s32Ret;
}

MI_S32 MI_SHADOW_IOCTL_UnRegisterDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SHADOW_UnRegisterDev_t *pstUnRegDevInfo = (MI_SHADOW_UnRegisterDev_t *)ptr;
    MI_HANDLE hshadow = pstUnRegDevInfo->hShadow;
    MI_COMMON_ResourceInfo_t stResInfo = {0};

    AUTO_LOCK(env, mi_shadowApiCallRwsem);
    stResInfo.eModuleId     = E_MI_MODULE_ID_SHADOW;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid        = env->pstClient->pid;
    stResInfo.u64Key        = MI_SHADOW_RES_KEY(MI_SHADOW_RES_KEY_DEV, hshadow);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    s32Ret = MI_COMMON_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_SHADOW_IMPL_UnRegisterDev(pstUnRegDevInfo->hShadow);
        if (s32Ret != MI_SUCCESS)
        {
            MI_COMMON_AddResource(&stResInfo);
        }
    }
    return s32Ret;
}

MI_S32 MI_SHADOW_IOCTL_GetOutputPortBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SHADOW_GetOutputPortBuf_t *arg = (MI_SHADOW_GetOutputPortBuf_t *)ptr;
    MI_SHADOW_GetPortBuf_t *pstGetPortBuf = &arg->stGetPortBuf;
    MI_SYS_BufConf_t *pstBufCfg = &arg->stBufCfg;

    AUTO_LOCK(env, mi_shadowApiCallRwsem);
    s32Ret = MI_SHADOW_IMPL_GetOutputPortBuf(pstGetPortBuf->hShadow, pstGetPortBuf->u32ChnId, pstGetPortBuf->u32PortId, pstBufCfg,
                                             &pstGetPortBuf->stBufInfo, &arg->bBlockedByRateCtrl, &pstGetPortBuf->hBufHandle);
    return s32Ret;
}

MI_S32 MI_SHADOW_IOCTL_GetInputPortBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SHADOW_GetPortBuf_t *pstGetPortBuf = (MI_SHADOW_GetPortBuf_t *)ptr;

    AUTO_LOCK(env, mi_shadowApiCallRwsem);
    s32Ret = MI_SHADOW_IMPL_GetInputPortBuf(pstGetPortBuf->hShadow, pstGetPortBuf->u32ChnId, pstGetPortBuf->u32PortId,
                                            &pstGetPortBuf->stBufInfo, &pstGetPortBuf->hBufHandle);
    return s32Ret;
}

MI_S32 MI_SHADOW_IOCTL_FinishBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SHADOW_FinishBuf_t *pstFinishBuf = (MI_SHADOW_FinishBuf_t *)ptr;

    AUTO_LOCK(env, mi_shadowApiCallRwsem);
    s32Ret = MI_SHADOW_IMPL_FinishBuf(pstFinishBuf->hShadow, pstFinishBuf->hBufHandle);
    return s32Ret;
}

MI_S32 MI_SHADOW_IOCTL_RewindBuf(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SHADOW_FinishBuf_t *pstRewindBuf = (MI_SHADOW_FinishBuf_t *)ptr;

    AUTO_LOCK(env, mi_shadowApiCallRwsem);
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

    AUTO_LOCK(env, mi_shadowApiCallRwsem);
    s32Ret = MI_SHADOW_IMPL_ExitEventThread(pstUnRegDevInfo->hShadow);
    return s32Ret;
}

MI_S32 MI_SHADOW_IOCTL_CopyDumpBufFromUser(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;
    MI_SHADOW_CopyDumpBufFromUser_t *pstDumpBuf = (MI_SHADOW_CopyDumpBufFromUser_t *)ptr;

    AUTO_LOCK(env, mi_shadowApiCallRwsem);
    s32Ret = MI_SHADOW_IMPL_CopyDumpBufFromUser(pstDumpBuf->hShadow, pstDumpBuf->pDumpBuf);
    return s32Ret;
}

static MI_DEVICE_IoctlWrapper_t g_ioctlTable[] = {
    {MI_SHADOW_IOCTL_RegisterDev, sizeof(MI_SHADOW_RegisterDev_t)},
    {MI_SHADOW_IOCTL_UnRegisterDev, sizeof(MI_SHADOW_UnRegisterDev_t)},
    {MI_SHADOW_IOCTL_GetOutputPortBuf, sizeof(MI_SHADOW_GetOutputPortBuf_t)},
    {MI_SHADOW_IOCTL_GetInputPortBuf, sizeof(MI_SHADOW_GetPortBuf_t)},
    {MI_SHADOW_IOCTL_FinishBuf, sizeof(MI_SHADOW_FinishBuf_t)},
    {MI_SHADOW_IOCTL_RewindBuf, sizeof(MI_SHADOW_FinishBuf_t)},
    {MI_SHADOW_IOCTL_WaitOnInputTaskAvailable, sizeof(MI_SHADOW_WaitOnInputTaskAvailable_t)},
    {MI_SHADOW_IOCTL_WaitCallback, sizeof(MI_SHADOW_CallbackInfo_t)},
    {MI_SHADOW_IOCTL_SetCallbackResult, sizeof(MI_SHADOW_SetCallbackResult_t)},
    {MI_SHADOW_IOCTL_SetChannelStatus, sizeof(MI_SHADOW_SetChannelStatus_t)},
    {MI_SHADOW_IOCTL_SetInputPortBufExtConf, sizeof(MI_SHADOW_SetPortExtraConf_t)},
    {MI_SHADOW_IOCTL_SetOutputPortBufExtConf, sizeof(MI_SHADOW_SetPortExtraConf_t)},
    {MI_SHADOW_IOCTL_ExitEventThread, sizeof(MI_SHADOW_RegisterDev_t)},
    {MI_SHADOW_IOCTL_CopyDumpBufFromUser, sizeof(MI_SHADOW_CopyDumpBufFromUser_t)},
};

static void MI_SHADOW_IOCTL_Insmod(const char *name)
{
    CamOsPrintf("module [%s] init\n", name);
}

static MI_S32 MI_SHADOW_IOCTL_FreeResource(MI_COMMON_ResourceInfo_t *pstResInfo)
{
    if (pstResInfo->eModuleId != E_MI_MODULE_ID_SHADOW)
    {
        return -1;
    }

    switch (pstResInfo->eProcessLevel)
    {
        case E_MI_COMMON_RESOURCE_LEVEL_1:
            if ((MI_U32)pstResInfo->u64Key == MI_SHADOW_RES_KEY_DEV)
            {
                MI_SHADOW_IMPL_UnRegisterDev((MI_HANDLE)(pstResInfo->u64Key >> 32));
                CamOsPrintf("\0015[MI_SHADOW] UnRegisterDev\n");
            }
            break;
        case E_MI_COMMON_RESOURCE_LEVEL_0:
            if ((MI_U32)pstResInfo->u64Key == MI_SHADOW_RES_KEY_INIT)
            {
                MI_SHADOW_IMPL_DeInit();
            }
            CamOsPrintf("\0015[MI_SHADOW] DeInit\n");
            break;
        default:
            break;
    }

    CamOsPrintf("\0015[MI_SHADOW] Free Resource Process %d, %llx\n", pstResInfo->eProcessLevel, pstResInfo->u64Key);
    MI_COMMON_DelResource(pstResInfo);
    return MI_SUCCESS;
}

static void MI_SHADOW_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    MI_COMMON_ResourceInfo_t stResInfo = {0};

    CamOsPrintf("\0015client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    MI_SHADOW_IMPL_Init();
    stResInfo.eModuleId     = E_MI_MODULE_ID_SHADOW;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
    stResInfo.s32Pid        = client->pid;
    stResInfo.u64Key        = MI_SHADOW_RES_KEY(MI_SHADOW_RES_KEY_INIT, 0);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    MI_COMMON_AddResource(&stResInfo);
}

static void MI_SHADOW_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    CamOsPrintf("\0015client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_COMMON_ProcessExit(E_MI_MODULE_ID_SHADOW, client->pid, MI_SHADOW_IOCTL_FreeResource);
}

MI_MODULE_IOCTL_DEFINE(shadow, E_MI_MODULE_ID_SHADOW, mi_shadowApiCallRwsem, g_ioctlTable, MI_SHADOW_IOCTL_ProcessInit,
                       MI_SHADOW_IOCTL_ProcessExit, MI_SHADOW_IOCTL_Insmod, NULL, NULL, NULL, NULL, NULL);
