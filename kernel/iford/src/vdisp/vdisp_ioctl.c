#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "mi_vdisp_datatype.h"
#include "vdisp_ioctl.h"
#include "mi_vdisp_impl.h"
#include "mi_vdisp_log.h"
#include "internal/kernel/mi_module_ioctl.h"

static MI_S32 MI_VDISP_IOCTL_Init(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VDISP_IOCTL_Exit(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VDISP_IOCTL_OpenDevice(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VDISP_IOCTL_CloseDevice(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VDISP_IOCTL_SetOutputPortAttr(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VDISP_IOCTL_GetOutputPortAttr(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VDISP_IOCTL_SetInputChannelAttr(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VDISP_IOCTL_GetInputChannelAttr(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VDISP_IOCTL_EnableInputChannel(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VDISP_IOCTL_DisableInputChannel(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VDISP_IOCTL_ResumeInputChannel(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VDISP_IOCTL_PauseInputChannel(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VDISP_IOCTL_StartDev(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VDISP_IOCTL_StopDev(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_VDISP_IOCTL_MoveToTop(MI_DEVICE_Context_t *env, void *ptr);




static CamOsRwsem_t mi_vdispApiCallRwsem;


static MI_DEVICE_IoctlWrapper_t g_ioctlTable[15] = {
    {.ioctl_func = MI_VDISP_IOCTL_Init},
    {.ioctl_func = MI_VDISP_IOCTL_Exit},
    {.ioctl_func = MI_VDISP_IOCTL_OpenDevice, .u32IoctlSize = 4},
    {.ioctl_func = MI_VDISP_IOCTL_CloseDevice, .u32IoctlSize = 4},
    {.ioctl_func = MI_VDISP_IOCTL_SetOutputPortAttr, .u32IoctlSize = 40},
    {.ioctl_func = MI_VDISP_IOCTL_GetOutputPortAttr, .u32IoctlSize = 40},
    {.ioctl_func = MI_VDISP_IOCTL_SetInputChannelAttr, .u32IoctlSize = 28},
    {.ioctl_func = MI_VDISP_IOCTL_GetInputChannelAttr, .u32IoctlSize = 28},
    {.ioctl_func = MI_VDISP_IOCTL_EnableInputChannel, .u32IoctlSize = 8},
    {.ioctl_func = MI_VDISP_IOCTL_DisableInputChannel, .u32IoctlSize = 8},
    {.ioctl_func = MI_VDISP_IOCTL_StartDev, .u32IoctlSize = 4},
    {.ioctl_func = MI_VDISP_IOCTL_StopDev, .u32IoctlSize = 4},
    {.ioctl_func = MI_VDISP_IOCTL_ResumeInputChannel, .u32IoctlSize = 8},
    {.ioctl_func = MI_VDISP_IOCTL_PauseInputChannel, .u32IoctlSize = 8},
    {.ioctl_func = MI_VDISP_IOCTL_MoveToTop, .u32IoctlSize = 8},
};

static MI_S32 g_s32InitPid; /* the process that initialised the module */

static MI_S32 MI_VDISP_IOCTL_Init(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_vdispApiCallRwsem);
    env->pstRwsem = &mi_vdispApiCallRwsem;
    env->bRwsem = 1;
    DBG_INFO(64, "<%s> \n", "MI_VDISP_IOCTL_Init");
    MVar1 = MI_VDISP_IMPL_Init();
    if (MVar1 == 0)
        g_s32InitPid = env->pstClient->pid;
    return MVar1;
}

static MI_S32 MI_VDISP_IOCTL_Exit(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_vdispApiCallRwsem);
    env->pstRwsem = &mi_vdispApiCallRwsem;
    env->bRwsem = 1;
    DBG_INFO(76, "<%s>\n", "MI_VDISP_IOCTL_Exit");
    MVar1 = MI_VDISP_IMPL_Exit();
    return MVar1;
}

static MI_S32 MI_VDISP_IOCTL_OpenDevice(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_VDISP_DEV v3;

    v3 = *(MI_VDISP_DEV *)ptr;
    CamOsRwsemDownWrite(&mi_vdispApiCallRwsem);
    env->pstRwsem = &mi_vdispApiCallRwsem;
    env->bRwsem = 1;
    DBG_INFO(88, "<%s> DevId: %d.\n", "MI_VDISP_IOCTL_OpenDevice", v3);
    MVar1 = MI_VDISP_IMPL_OpenDevice(v3);
    return MVar1;
}

static MI_S32 MI_VDISP_IOCTL_CloseDevice(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_VDISP_DEV v3;

    v3 = *(MI_VDISP_DEV *)ptr;
    CamOsRwsemDownWrite(&mi_vdispApiCallRwsem);
    env->pstRwsem = &mi_vdispApiCallRwsem;
    env->bRwsem = 1;
    DBG_INFO(100, "<%s> DevId: %d.\n", "MI_VDISP_IOCTL_CloseDevice", v3);
    MVar1 = MI_VDISP_IMPL_CloseDevice(v3);
    return MVar1;
}

static MI_S32 MI_VDISP_IOCTL_SetOutputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_VDISP_DEV DevId;
    MI_VDISP_PORT PortId;
    MI_VDISP_SetOutputPortAttr_t *pstSetOutputPortAttr = ptr;

    DevId = pstSetOutputPortAttr->DevId;
    PortId = pstSetOutputPortAttr->PortId;
    CamOsRwsemDownWrite(&mi_vdispApiCallRwsem);
    env->pstRwsem = &mi_vdispApiCallRwsem;
    env->bRwsem = 1;
    DBG_INFO(115, "<%s>\n", "MI_VDISP_IOCTL_SetOutputPortAttr");
    MVar1 = MI_VDISP_IMPL_SetOutputPortAttr(DevId,PortId,&pstSetOutputPortAttr->stOutputPortAttr);
    return MVar1;
}

static MI_S32 MI_VDISP_IOCTL_GetOutputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_VDISP_DEV DevId;
    MI_VDISP_PORT PortId;
    MI_VDISP_GetOutputPortAttr_t *pstGetOutputPortAttr = ptr;

    DevId = pstGetOutputPortAttr->DevId;
    PortId = pstGetOutputPortAttr->PortId;
    CamOsRwsemDownWrite(&mi_vdispApiCallRwsem);
    env->pstRwsem = &mi_vdispApiCallRwsem;
    env->bRwsem = 1;
    DBG_INFO(130, "<%s>\n", "MI_VDISP_IOCTL_GetOutputPortAttr");
    MVar1 = MI_VDISP_IMPL_GetOutputPortAttr(DevId,PortId,&pstGetOutputPortAttr->stOutputPortAttr);
    return MVar1;
}

static MI_S32 MI_VDISP_IOCTL_SetInputChannelAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_VDISP_DEV DevId;
    MI_VDISP_CHN ChnId;
    MI_VDISP_SetInputChnAttr_t *pstSetInputChnAttr = ptr;

    DevId = pstSetInputChnAttr->DevId;
    ChnId = pstSetInputChnAttr->ChnId;
    CamOsRwsemDownWrite(&mi_vdispApiCallRwsem);
    env->pstRwsem = &mi_vdispApiCallRwsem;
    env->bRwsem = 1;
    DBG_INFO(145, "<%s> .\n", "MI_VDISP_IOCTL_SetInputChannelAttr");
    MVar1 = MI_VDISP_IMPL_SetInputChannelAttr(DevId,ChnId,&pstSetInputChnAttr->stInputChnAttr);
    return MVar1;
}

static MI_S32 MI_VDISP_IOCTL_GetInputChannelAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_VDISP_DEV DevId;
    MI_VDISP_CHN ChnId;
    MI_VDISP_GetInputChnAttr_t *pstGetInputChnAttr = ptr;

    DevId = pstGetInputChnAttr->DevId;
    ChnId = pstGetInputChnAttr->ChnId;
    CamOsRwsemDownWrite(&mi_vdispApiCallRwsem);
    env->pstRwsem = &mi_vdispApiCallRwsem;
    env->bRwsem = 1;
    DBG_INFO(160, "<%s> .\n", "MI_VDISP_IOCTL_GetInputChannelAttr");
    MVar1 = MI_VDISP_IMPL_GetInputChannelAttr(DevId,ChnId,&pstGetInputChnAttr->stInputChnAttr);
    return MVar1;
}

static MI_S32 MI_VDISP_IOCTL_EnableInputChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_VDISP_DEV v3;
    MI_VDISP_CHN v4;
    MI_VDISP_EnableInputChn_t *pstEnableInputChn = ptr;

    v3 = pstEnableInputChn->DevId;
    v4 = pstEnableInputChn->ChnId;
    CamOsRwsemDownWrite(&mi_vdispApiCallRwsem);
    env->pstRwsem = &mi_vdispApiCallRwsem;
    env->bRwsem = 1;
    DBG_INFO(174, "<%s> Dev: %d, Chn: %d.\n", "MI_VDISP_IOCTL_EnableInputChannel", v3, v4);
    MVar1 = MI_VDISP_IMPL_EnableInputChannel(v3,v4);
    return MVar1;
}

static MI_S32 MI_VDISP_IOCTL_DisableInputChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_VDISP_DEV v3;
    MI_VDISP_CHN v4;
    MI_VDISP_DisableInputChn_t *pstEnableInputChn = ptr;

    v3 = pstEnableInputChn->DevId;
    v4 = pstEnableInputChn->ChnId;
    CamOsRwsemDownWrite(&mi_vdispApiCallRwsem);
    env->pstRwsem = &mi_vdispApiCallRwsem;
    env->bRwsem = 1;
    DBG_INFO(188, "<%s> Dev: %d, Chn: %d.\n", "MI_VDISP_IOCTL_DisableInputChannel", v3, v4);
    MVar1 = MI_VDISP_IMPL_DisableInputChannel(v3,v4);
    return MVar1;
}

static MI_S32 MI_VDISP_IOCTL_ResumeInputChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_VDISP_DEV v3;
    MI_VDISP_CHN v4;
    MI_VDISP_EnableInputChn_t *pstEnableInputChn = ptr;

    v3 = pstEnableInputChn->DevId;
    v4 = pstEnableInputChn->ChnId;
    CamOsRwsemDownWrite(&mi_vdispApiCallRwsem);
    env->pstRwsem = &mi_vdispApiCallRwsem;
    env->bRwsem = 1;
    DBG_INFO(201, "<%s> Dev: %d, Chn: %d.\n", "MI_VDISP_IOCTL_ResumeInputChannel", v3, v4);
    MVar1 = MI_VDISP_IMPL_ResumeInputChannel(v3,v4);
    return MVar1;
}

static MI_S32 MI_VDISP_IOCTL_PauseInputChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_VDISP_DEV v3;
    MI_VDISP_CHN v4;
    MI_VDISP_DisableInputChn_t *pstEnableInputChn = ptr;

    v3 = pstEnableInputChn->DevId;
    v4 = pstEnableInputChn->ChnId;
    CamOsRwsemDownWrite(&mi_vdispApiCallRwsem);
    env->pstRwsem = &mi_vdispApiCallRwsem;
    env->bRwsem = 1;
    DBG_INFO(215, "<%s> Dev: %d, Chn: %d.\n", "MI_VDISP_IOCTL_PauseInputChannel", v3, v4);
    MVar1 = MI_VDISP_IMPL_PauseInputChannel(v3,v4);
    return MVar1;
}

static MI_S32 MI_VDISP_IOCTL_StartDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_VDISP_DEV v3;

    v3 = *(MI_VDISP_DEV *)ptr;
    CamOsRwsemDownWrite(&mi_vdispApiCallRwsem);
    env->pstRwsem = &mi_vdispApiCallRwsem;
    env->bRwsem = 1;
    DBG_INFO(228, "<%s> Dev: %d.\n", "MI_VDISP_IOCTL_StartDev", v3);
    MVar1 = MI_VDISP_IMPL_StartDev(v3);
    return MVar1;
}

static MI_S32 MI_VDISP_IOCTL_StopDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_VDISP_DEV v3;

    v3 = *(MI_VDISP_DEV *)ptr;
    CamOsRwsemDownWrite(&mi_vdispApiCallRwsem);
    env->pstRwsem = &mi_vdispApiCallRwsem;
    env->bRwsem = 1;
    DBG_INFO(241, "<%s> Dev: %d.\n", "MI_VDISP_IOCTL_StopDev", v3);
    MVar1 = MI_VDISP_IMPL_StopDev(v3);
    return MVar1;
}

static MI_S32 MI_VDISP_IOCTL_MoveToTop(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_VDISP_DEV DevId;
    MI_VDISP_CHN ChnId;

    DevId = *(MI_VDISP_DEV *)ptr;
    ChnId = *(MI_VDISP_CHN *)((int)ptr + 4);
    CamOsRwsemDownWrite(&mi_vdispApiCallRwsem);
    env->pstRwsem = &mi_vdispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_VDISP_IMPL_MoveToTop(DevId,ChnId);
    return MVar1;
}

static void MI_VDISP_IOCTL_MiVdispInsmod(const char *name)
{
    CamOsPrintf("module [%s] init\n",name);
}

static void MI_VDISP_IOCTL_MiVdispProcessInit(MI_COMMON_Client_t *client)
{
    CamOsPrintf("\0015client [%d] connected, module:%s\n",client->pid,client->pstDevice->name);
}

static void MI_VDISP_IOCTL_MiVdispProcessExit(MI_COMMON_Client_t *client)
{
    /* any other program only used what this one set up */
    if (client->pid == g_s32InitPid)
    {
        MI_VDISP_IMPL_DisableAllInputChannels();
        MI_VDISP_IMPL_Exit();
    }
    CamOsPrintf("\0015client [%d] disconnected, module:%s\n",client->pid,client->pstDevice->name);
}

MI_MODULE_IOCTL_DEFINE(vdisp, E_MI_MODULE_ID_VDISP, mi_vdispApiCallRwsem, g_ioctlTable, MI_VDISP_IOCTL_MiVdispProcessInit, MI_VDISP_IOCTL_MiVdispProcessExit,
                       MI_VDISP_IOCTL_MiVdispInsmod, NULL, NULL, NULL, NULL, NULL);
