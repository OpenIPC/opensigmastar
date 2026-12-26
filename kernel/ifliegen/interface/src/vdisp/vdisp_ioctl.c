#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_common_process.h"
#include "mi_device.h"
#include "mi_vdisp_datatype.h"
#include "mi_vdisp_impl.h"
#include "vdisp_ioctl.h"
#include "mi_module_define.h"

#define VDISP_RES_MODULE 0
#define VDISP_RES_DEV    1

#define VDISP_RES_KEY(type, val) ((MI_U64)(type) | ((MI_U64)(val) << 32))
#define VDISP_RES_KEY_TYPE(key)  ((MI_U32)(key))
#define VDISP_RES_KEY_VAL(key)   ((MI_U32)((key) >> 32))

static CamOsRwsem_t mi_vdispApiCallRwsem;
extern CamOsTsem_t  gp_moduleSem;

static MI_S32 _MI_VDISP_IOCTL_Init(MI_DEVICE_Context_t *env, void *ptr)
{
    AUTO_LOCK(env, mi_vdispApiCallRwsem);
    return MI_VDISP_IMPL_Init();
}

static MI_S32 _MI_VDISP_IOCTL_Exit(MI_DEVICE_Context_t *env, void *ptr)
{
    AUTO_LOCK(env, mi_vdispApiCallRwsem);
    return MI_VDISP_IMPL_Exit();
}

static MI_S32 _MI_VDISP_IOCTL_OpenDevice(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32       s32Ret;
    MI_VDISP_DEV devId = *(MI_VDISP_DEV *)ptr;

    AUTO_LOCK(env, mi_vdispApiCallRwsem);
    s32Ret = MI_VDISP_IMPL_CreateDevice(devId);
    if (s32Ret == MI_SUCCESS)
    {
        MI_COMMON_PROCESS_ResourceInfo_t stResInfo = {
            .eModuleId     = E_MI_MODULE_ID_VDISP,
            .eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1,
            .s32Pid        = env->pstClient->pid,
            .u64Key        = VDISP_RES_KEY(VDISP_RES_DEV, devId),
        };

        MI_COMMON_PROCESS_AddResource(&stResInfo);
    }

    return s32Ret;
}

static MI_S32 _MI_VDISP_IOCTL_CloseDevice(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                           s32Ret;
    MI_VDISP_DEV                     devId     = *(MI_VDISP_DEV *)ptr;
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo = {0};

    AUTO_LOCK(env, mi_vdispApiCallRwsem);
    stResInfo.eModuleId     = E_MI_MODULE_ID_VDISP;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    stResInfo.s32Pid        = env->pstClient->pid;
    stResInfo.u64Key        = VDISP_RES_KEY(VDISP_RES_DEV, devId);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    s32Ret                  = MI_COMMON_PROCESS_DelResource(&stResInfo);
    if (s32Ret == MI_SUCCESS)
    {
        s32Ret = MI_VDISP_IMPL_DestroyDevice(devId);
        if (s32Ret != MI_SUCCESS)
            MI_COMMON_PROCESS_AddResource(&stResInfo);
    }

    return s32Ret;
}

static MI_S32 _MI_VDISP_IOCTL_SetOutputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VDISP_SetOutputPortAttr_t *pstSetOutputPortAttr = (MI_VDISP_SetOutputPortAttr_t *)ptr;
    MI_VDISP_DEV                  devId                = pstSetOutputPortAttr->DevId;
    MI_VDISP_PORT                 portId               = pstSetOutputPortAttr->PortId;
    MI_VDISP_OutputPortAttr_t *   pstOutputPortAttr    = &pstSetOutputPortAttr->stOutputPortAttr;

    AUTO_LOCK(env, mi_vdispApiCallRwsem);
    return MI_VDISP_IMPL_SetOutputPortAttr(devId, portId, pstOutputPortAttr);
}

static MI_S32 _MI_VDISP_IOCTL_GetOutputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VDISP_GetOutputPortAttr_t *pstGetOutputPortAttr = (MI_VDISP_GetOutputPortAttr_t *)ptr;
    MI_VDISP_DEV                  devId                = pstGetOutputPortAttr->DevId;
    MI_VDISP_PORT                 portId               = pstGetOutputPortAttr->PortId;
    MI_VDISP_OutputPortAttr_t *   pstOutputPortAttr    = &pstGetOutputPortAttr->stOutputPortAttr;

    AUTO_LOCK(env, mi_vdispApiCallRwsem);
    return MI_VDISP_IMPL_GetOutputPortAttr(devId, portId, pstOutputPortAttr);
}

static MI_S32 _MI_VDISP_IOCTL_SetInputChannelAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VDISP_SetInputChnAttr_t *pstSetInputChnAttr = (MI_VDISP_SetInputChnAttr_t *)ptr;
    MI_VDISP_DEV                devId              = pstSetInputChnAttr->DevId;
    MI_VDISP_CHN                chnId              = pstSetInputChnAttr->ChnId;
    MI_VDISP_InputChnAttr_t *   pstInputChnAttr    = &pstSetInputChnAttr->stInputChnAttr;

    AUTO_LOCK(env, mi_vdispApiCallRwsem);
    return MI_VDISP_IMPL_SetInputChannelAttr(devId, chnId, pstInputChnAttr);
}

static MI_S32 _MI_VDISP_IOCTL_GetInputChannelAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VDISP_GetInputChnAttr_t *pstGetInputChnAttr = (MI_VDISP_GetInputChnAttr_t *)ptr;
    MI_VDISP_DEV                devId              = pstGetInputChnAttr->DevId;
    MI_VDISP_CHN                chnId              = pstGetInputChnAttr->ChnId;
    MI_VDISP_InputChnAttr_t *   pstInputChnAttr    = &pstGetInputChnAttr->stInputChnAttr;

    AUTO_LOCK(env, mi_vdispApiCallRwsem);
    return MI_VDISP_IMPL_GetInputChannelAttr(devId, chnId, pstInputChnAttr);
}

static MI_S32 _MI_VDISP_IOCTL_EnableInputChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VDISP_EnableInputChn_t *pstEnableInputChn = (MI_VDISP_EnableInputChn_t *)ptr;
    MI_VDISP_DEV               devId             = pstEnableInputChn->DevId;
    MI_VDISP_CHN               chnId             = pstEnableInputChn->ChnId;

    AUTO_LOCK(env, mi_vdispApiCallRwsem);
    return MI_VDISP_IMPL_EnableInputChannel(devId, chnId);
}

static MI_S32 _MI_VDISP_IOCTL_DisableInputChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VDISP_DisableInputChn_t *pstEnableInputChn = (MI_VDISP_DisableInputChn_t *)ptr;
    MI_VDISP_DEV                devId             = pstEnableInputChn->DevId;
    MI_VDISP_CHN                chnId             = pstEnableInputChn->ChnId;

    AUTO_LOCK(env, mi_vdispApiCallRwsem);
    return MI_VDISP_IMPL_DisableInputChannel(devId, chnId);
}

static MI_S32 _MI_VDISP_IOCTL_ResumeInputChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VDISP_EnableInputChn_t *pstEnableInputChn = (MI_VDISP_EnableInputChn_t *)ptr;
    MI_VDISP_DEV               devId             = pstEnableInputChn->DevId;
    MI_VDISP_CHN               chnId             = pstEnableInputChn->ChnId;

    AUTO_LOCK(env, mi_vdispApiCallRwsem);
    return MI_VDISP_IMPL_ResumeInputChannel(devId, chnId);
}

static MI_S32 _MI_VDISP_IOCTL_PauseInputChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VDISP_DisableInputChn_t *pstEnableInputChn = (MI_VDISP_DisableInputChn_t *)ptr;
    MI_VDISP_DEV                devId             = pstEnableInputChn->DevId;
    MI_VDISP_CHN                chnId             = pstEnableInputChn->ChnId;

    AUTO_LOCK(env, mi_vdispApiCallRwsem);
    return MI_VDISP_IMPL_PauseInputChannel(devId, chnId);
}

static MI_S32 _MI_VDISP_IOCTL_StartDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VDISP_DEV *pstStartDev = (MI_VDISP_DEV *)ptr;
    MI_VDISP_DEV  devId       = *pstStartDev;

    AUTO_LOCK(env, mi_vdispApiCallRwsem);
    return MI_VDISP_IMPL_StartDev(devId);
}

static MI_S32 _MI_VDISP_IOCTL_StopDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VDISP_DEV *pstStartDev = (MI_VDISP_DEV *)ptr;
    MI_VDISP_DEV  devId       = *pstStartDev;

    AUTO_LOCK(env, mi_vdispApiCallRwsem);
    return MI_VDISP_IMPL_StopDev(devId);
}

static MI_S32 _MI_VDISP_IOCTL_MoveToTop(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_VDISP_TopWindow_t *pstTopWindow = (MI_VDISP_TopWindow_t *)ptr;
    MI_VDISP_DEV          devId        = pstTopWindow->devId;
    MI_VDISP_CHN          chnId        = pstTopWindow->chnId;

    AUTO_LOCK(env, mi_vdispApiCallRwsem);
    return MI_VDISP_IMPL_MoveToTop(devId, chnId);
}

static MI_DEVICE_IoctlWrapper_t g_ioctlTable[] = {
    {_MI_VDISP_IOCTL_Init, 0},
    {_MI_VDISP_IOCTL_Exit, 0},
    {_MI_VDISP_IOCTL_OpenDevice, sizeof(MI_VDISP_DEV)},
    {_MI_VDISP_IOCTL_CloseDevice, sizeof(MI_VDISP_DEV)},
    {_MI_VDISP_IOCTL_SetOutputPortAttr, sizeof(MI_VDISP_SetOutputPortAttr_t)},
    {_MI_VDISP_IOCTL_GetOutputPortAttr, sizeof(MI_VDISP_GetOutputPortAttr_t)},
    {_MI_VDISP_IOCTL_SetInputChannelAttr, sizeof(MI_VDISP_SetInputChnAttr_t)},
    {_MI_VDISP_IOCTL_GetInputChannelAttr, sizeof(MI_VDISP_GetInputChnAttr_t)},
    {_MI_VDISP_IOCTL_EnableInputChannel, sizeof(MI_VDISP_EnableInputChn_t)},
    {_MI_VDISP_IOCTL_DisableInputChannel, sizeof(MI_VDISP_DisableInputChn_t)},
    {_MI_VDISP_IOCTL_StartDev, sizeof(MI_VDISP_DEV)},
    {_MI_VDISP_IOCTL_StopDev, sizeof(MI_VDISP_DEV)},
    {_MI_VDISP_IOCTL_ResumeInputChannel, sizeof(MI_VDISP_EnableInputChn_t)},
    {_MI_VDISP_IOCTL_PauseInputChannel, sizeof(MI_VDISP_DisableInputChn_t)},
    {_MI_VDISP_IOCTL_MoveToTop, sizeof(MI_VDISP_TopWindow_t)},
};

static void mi_vdisp_insmod(const char *name)
{
    CamOsTsemInit(&gp_moduleSem, 1);
    CamOsPrintf("module [%s] init\n", name);
}

static void mi_vdisp_rmmod(const char *name)
{
    CamOsTsemDeinit(&gp_moduleSem);
    CamOsPrintf("module [%s] deinit\n", name);
}

static MI_S32 MI_VDISP_IOCTL_FreeResource(MI_COMMON_PROCESS_ResourceInfo_t *pstResInfo)
{
    if (pstResInfo->eModuleId != E_MI_MODULE_ID_VDISP)
        return -1;

    if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_1)
    {
        MI_U32 u32KeyType = VDISP_RES_KEY_TYPE(pstResInfo->u64Key);

        if (u32KeyType == VDISP_RES_DEV)
        {
            MI_VDISP_IMPL_StopDev(VDISP_RES_KEY_VAL(pstResInfo->u64Key));
            MI_VDISP_IMPL_DestroyDevice(VDISP_RES_KEY_VAL(pstResInfo->u64Key));
            CamOsPrintf("\0015[MI_VDISP] UnRegisterDev\n");
        }
    }
    else if (pstResInfo->eProcessLevel == E_MI_COMMON_RESOURCE_LEVEL_0)
    {
        MI_U32 u32KeyType = VDISP_RES_KEY_TYPE(pstResInfo->u64Key);

        if (u32KeyType == VDISP_RES_MODULE)
            MI_VDISP_IMPL_Exit();
        CamOsPrintf("\0015[MI_VDISP] DeInit\n");
    }

    CamOsPrintf("\0015[MI_VDISP] Free Resource Process %d, %llx\n", pstResInfo->eProcessLevel, pstResInfo->u64Key);
    MI_COMMON_PROCESS_DelResource(pstResInfo);

    return MI_SUCCESS;
}

static void mi_vdisp_process_init(MI_COMMON_Client_t *client)
{
    MI_COMMON_PROCESS_ResourceInfo_t stResInfo = {0};

    CamOsPrintf("\0015client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
    stResInfo.eModuleId     = E_MI_MODULE_ID_VDISP;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
    stResInfo.s32Pid        = client->pid;
    stResInfo.u64Key        = VDISP_RES_KEY(VDISP_RES_MODULE, 0);
    stResInfo.pPrivateData  = NULL;
    stResInfo.u32DataSize   = 0;
    MI_COMMON_PROCESS_AddResource(&stResInfo);
}

static void mi_vdisp_process_exit(MI_COMMON_Client_t *client)
{
    CamOsPrintf("\0015client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
    MI_COMMON_PROCESS_Exit(E_MI_MODULE_ID_VDISP, client->pid, MI_VDISP_IOCTL_FreeResource);
}

MI_MODULE_IOCTL_DEFINE(vdisp, E_MI_MODULE_ID_VDISP, mi_vdispApiCallRwsem, g_ioctlTable, mi_vdisp_process_init,
                       mi_vdisp_process_exit, mi_vdisp_insmod, mi_vdisp_rmmod, NULL, NULL, NULL, NULL);
