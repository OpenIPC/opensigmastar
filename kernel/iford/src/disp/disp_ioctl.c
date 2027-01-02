#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "common/mi_common_process.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "mi_disp_datatype.h"
#include "disp/mi_disp_impl_datatype.h"
#include "mi_disp_modparam.h"
#include "hal_common/disp_debug.h"
#include "mi_disp_common.h"
#include "disp_ioctl.h"
#include "mi_disp_impl.h"
#include "mi_disp_log.h"
#include "internal/kernel/mi_module_ioctl.h"

void DRV_DISP_ModuleDeviceInit(void);
void DRV_DISP_ModuleDeviceDeInit(void);

static void mi_disp_insmod(const char *name);
static void mi_disp_rmmod(const char *name);
static void mi_disp_process_init(MI_COMMON_Client_t *client);
static void mi_disp_process_exit(MI_COMMON_Client_t *client);

static MI_S32 MI_DISP_IOCTL_Enable(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_Disable(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_SetPubAttr(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_GetPubAttr(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_EnableVideoLayer(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_DisableVideoLayer(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_SetVideoLayerAttr(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_GetVideoLayerAttr(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_BindVideoLayer(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_UnBindVideoLayer(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_SetPlayToleration(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_GetPlayToleration(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_GetOutputtiming(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_SetVideoLayerAttrBatchBegin(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_SetVideoLayerAttrBatchEnd(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_SetInputPortAttr(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_GetInputPortAttr(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_EnableInputPort(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_DisableInputPort(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_SetInputPortDispPos(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_GetInputPortDispPos(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_PauseInputPort(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_ResumeInputPort(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_StepInputPort(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_ShowInputPort(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_HideInputPort(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_SetInputPortSyncMode(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_QueryInputPortStat(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_SetZoomInWindow(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_GetVgaParam(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_SetVgaParam(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_GetHdmiParam(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_SetHdmiParam(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_GetLcdParam(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_SetLcdParam(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_GetCvbsParam(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_SetCvbsParam(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_ClearInputportBuffer(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_SetVideoLayerRotateMode(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_DeviceSetColorTempeture(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_DeviceGetColorTempeture(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_DeviceSetGammaParam(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_GetCurrentPts(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_SetPowerConfig(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_WriteMipiDsiCmd(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_DISP_IOCTL_ReadMipiDsiCmd(MI_DEVICE_Context_t *env, void *ptr);




static CamOsRwsem_t mi_dispApiCallRwsem;


static MI_DEVICE_IoctlWrapper_t g_ioctlTable[53] = {
    {.ioctl_func = MI_DISP_IOCTL_Enable, .u32IoctlSize = 4},
    {.ioctl_func = MI_DISP_IOCTL_Disable, .u32IoctlSize = 4},
    {.ioctl_func = MI_DISP_IOCTL_SetPubAttr, .u32IoctlSize = 56},
    {.ioctl_func = MI_DISP_IOCTL_GetPubAttr, .u32IoctlSize = 56},
    {.ioctl_func = MI_DISP_IOCTL_EnableVideoLayer, .u32IoctlSize = 4},
    {.ioctl_func = MI_DISP_IOCTL_DisableVideoLayer, .u32IoctlSize = 4},
    {.ioctl_func = MI_DISP_IOCTL_SetVideoLayerAttr, .u32IoctlSize = 24},
    {.ioctl_func = MI_DISP_IOCTL_GetVideoLayerAttr, .u32IoctlSize = 24},
    {.ioctl_func = MI_DISP_IOCTL_BindVideoLayer, .u32IoctlSize = 8},
    {.ioctl_func = MI_DISP_IOCTL_UnBindVideoLayer, .u32IoctlSize = 8},
    {0},
    {.ioctl_func = MI_DISP_IOCTL_SetPlayToleration, .u32IoctlSize = 8},
    {.ioctl_func = MI_DISP_IOCTL_GetPlayToleration, .u32IoctlSize = 8},
    {.ioctl_func = MI_DISP_IOCTL_GetOutputtiming, .u32IoctlSize = 48},
    {.ioctl_func = MI_DISP_IOCTL_SetVideoLayerAttrBatchBegin, .u32IoctlSize = 4},
    {.ioctl_func = MI_DISP_IOCTL_SetVideoLayerAttrBatchEnd, .u32IoctlSize = 4},
    {.ioctl_func = MI_DISP_IOCTL_SetInputPortAttr, .u32IoctlSize = 24},
    {.ioctl_func = MI_DISP_IOCTL_GetInputPortAttr, .u32IoctlSize = 24},
    {.ioctl_func = MI_DISP_IOCTL_EnableInputPort, .u32IoctlSize = 8},
    {.ioctl_func = MI_DISP_IOCTL_DisableInputPort, .u32IoctlSize = 8},
    {.ioctl_func = MI_DISP_IOCTL_SetInputPortDispPos, .u32IoctlSize = 12},
    {.ioctl_func = MI_DISP_IOCTL_GetInputPortDispPos, .u32IoctlSize = 12},
    {.ioctl_func = MI_DISP_IOCTL_PauseInputPort, .u32IoctlSize = 8},
    {.ioctl_func = MI_DISP_IOCTL_ResumeInputPort, .u32IoctlSize = 8},
    {.ioctl_func = MI_DISP_IOCTL_StepInputPort, .u32IoctlSize = 8},
    {.ioctl_func = MI_DISP_IOCTL_ShowInputPort, .u32IoctlSize = 8},
    {.ioctl_func = MI_DISP_IOCTL_HideInputPort, .u32IoctlSize = 8},
    {.ioctl_func = MI_DISP_IOCTL_SetInputPortSyncMode, .u32IoctlSize = 12},
    {.ioctl_func = MI_DISP_IOCTL_QueryInputPortStat, .u32IoctlSize = 16},
    {.ioctl_func = MI_DISP_IOCTL_SetZoomInWindow, .u32IoctlSize = 16},
    {.ioctl_func = MI_DISP_IOCTL_GetVgaParam, .u32IoctlSize = 32},
    {.ioctl_func = MI_DISP_IOCTL_SetVgaParam, .u32IoctlSize = 32},
    {.ioctl_func = MI_DISP_IOCTL_GetHdmiParam, .u32IoctlSize = 32},
    {.ioctl_func = MI_DISP_IOCTL_SetHdmiParam, .u32IoctlSize = 32},
    {.ioctl_func = MI_DISP_IOCTL_GetLcdParam, .u32IoctlSize = 28},
    {.ioctl_func = MI_DISP_IOCTL_SetLcdParam, .u32IoctlSize = 28},
    {.ioctl_func = MI_DISP_IOCTL_GetCvbsParam, .u32IoctlSize = 28},
    {.ioctl_func = MI_DISP_IOCTL_SetCvbsParam, .u32IoctlSize = 28},
    {.ioctl_func = MI_DISP_IOCTL_ClearInputportBuffer, .u32IoctlSize = 12},
    {.ioctl_func = MI_DISP_IOCTL_SetVideoLayerRotateMode, .u32IoctlSize = 8},
    {.ioctl_func = MI_DISP_IOCTL_DeviceSetColorTempeture, .u32IoctlSize = 16},
    {.ioctl_func = MI_DISP_IOCTL_DeviceGetColorTempeture, .u32IoctlSize = 16},
    {.ioctl_func = MI_DISP_IOCTL_DeviceSetGammaParam, .u32IoctlSize = 40},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {.ioctl_func = MI_DISP_IOCTL_GetCurrentPts, .u32IoctlSize = 16},
    {.ioctl_func = MI_DISP_IOCTL_SetPowerConfig, .u32IoctlSize = 8},
    {.ioctl_func = MI_DISP_IOCTL_WriteMipiDsiCmd, .u32IoctlSize = 24},
    {.ioctl_func = MI_DISP_IOCTL_ReadMipiDsiCmd, .u32IoctlSize = 24},
};


static CamOsTsem_t g_miDispProcessConnect;

MI_MODULE_IOCTL_DEFINE(disp, E_MI_MODULE_ID_DISP, mi_dispApiCallRwsem, g_ioctlTable, mi_disp_process_init, mi_disp_process_exit,
                       mi_disp_insmod, mi_disp_rmmod, NULL, NULL, NULL, NULL);

static MI_S32 MI_DISP_IOCTL_Enable(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_DEV DispDev;
    MI_COMMON_ResourceInfo_t stResInfo;

    DispDev = *(MI_DISP_DEV *)ptr;
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_Enable(DispDev);
    if (MVar1 == 0)
    {
        CamOsMemset(&stResInfo,0,0x20);
        stResInfo.eModuleId = E_MI_MODULE_ID_DISP;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid = env->pstClient->pid;
        *(u32 *)&stResInfo.u64Key = 1;
        *(u32 *)((char *)&stResInfo.u64Key + 4) = DispDev;
        MI_COMMON_AddResource(&stResInfo);
    }
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_Disable(MI_DEVICE_Context_t *env, void *ptr)
{
    int iVar1;
    MI_S32 MVar2;
    MI_DISP_DEV DispDev;
    MI_COMMON_ResourceInfo_t stResInfo;

    DispDev = *(MI_DISP_DEV *)ptr;
    CamOsMemset(&stResInfo,0,0x20);
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    stResInfo.eModuleId = E_MI_MODULE_ID_DISP;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    env->bRwsem = 1;
    stResInfo.s32Pid = env->pstClient->pid;
    *(u32 *)&stResInfo.u64Key = 1;
    *(u32 *)((char *)&stResInfo.u64Key + 4) = DispDev;
    iVar1 = MI_COMMON_DelResource(&stResInfo);
    if (iVar1 == 0)
    {
        MVar2 = MI_DISP_IMPL_Disable(DispDev);
        if (MVar2 != 0)
            MI_COMMON_AddResource(&stResInfo);
    }
    else
    {
        MVar2 = MI_ERR_DISP_DEV_NOT_ENABLE;
        DBG_ERR(107, "Dev %d is disabled\n", DispDev);
    }
    return MVar2;
}

static MI_S32 MI_DISP_IOCTL_SetPubAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_DEV DispDev;

    DispDev = *(MI_DISP_DEV *)ptr;
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_SetPubAttr(DispDev,(MI_DISP_PubAttr_t *)((int)ptr + 4));
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_GetPubAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_DEV DispDev;

    DispDev = *(MI_DISP_DEV *)ptr;
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_GetPubAttr(DispDev,(MI_DISP_PubAttr_t *)((int)ptr + 4));
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_EnableVideoLayer(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_LAYER DispLayer;
    MI_COMMON_ResourceInfo_t stResInfo;

    DispLayer = *(MI_DISP_LAYER *)ptr;
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_EnableVideoLayer(DispLayer);
    if (MVar1 == 0)
    {
        CamOsMemset(&stResInfo,0,0x20);
        stResInfo.eModuleId = E_MI_MODULE_ID_DISP;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_3;
        stResInfo.s32Pid = env->pstClient->pid;
        *(u32 *)&stResInfo.u64Key = 7;
        *(u32 *)((char *)&stResInfo.u64Key + 4) = DispLayer;
        MI_COMMON_AddResource(&stResInfo);
    }
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_DisableVideoLayer(MI_DEVICE_Context_t *env, void *ptr)
{
    int iVar1;
    MI_S32 MVar2;
    MI_DISP_LAYER DispLayer;
    MI_COMMON_ResourceInfo_t stResInfo;

    DispLayer = *(MI_DISP_LAYER *)ptr;
    CamOsMemset(&stResInfo,0,0x20);
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    stResInfo.eModuleId = E_MI_MODULE_ID_DISP;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_3;
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    stResInfo.s32Pid = env->pstClient->pid;
    *(u32 *)&stResInfo.u64Key = 7;
    *(u32 *)((char *)&stResInfo.u64Key + 4) = DispLayer;
    iVar1 = MI_COMMON_DelResource(&stResInfo);
    if (iVar1 == 0)
    {
        MVar2 = MI_DISP_IMPL_DisableVideoLayer(DispLayer);
        if (MVar2 != 0)
            MI_COMMON_AddResource(&stResInfo);
    }
    else
    {
        MVar2 = MI_ERR_DISP_LAYER_NOT_ENABLE;
        DBG_ERR(280, "Layer %d is disabled\n", DispLayer);
    }
    return MVar2;
}

static MI_S32 MI_DISP_IOCTL_SetVideoLayerAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_LAYER DispLayer;

    DispLayer = *(MI_DISP_LAYER *)ptr;
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_SetVideoLayerAttr(DispLayer,(MI_DISP_VideoLayerAttr_t *)((int)ptr + 4));
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_GetVideoLayerAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_LAYER DispLayer;

    DispLayer = *(MI_DISP_LAYER *)ptr;
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_GetVideoLayerAttr(DispLayer,(MI_DISP_VideoLayerAttr_t *)((int)ptr + 4));
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_BindVideoLayer(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    u32 DispDev;
    int DispLayer;
    MI_COMMON_ResourceInfo_t stResInfo;
    MI_DISP_BindVideoLayer_t *pstBindVideoLayer = ptr;

    DispLayer = pstBindVideoLayer->DispLayer;
    DispDev = pstBindVideoLayer->DispDev;
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_BindVideoLayer(DispLayer,DispDev);
    if (MVar1 == 0)
    {
        CamOsMemset(&stResInfo,0,0x20);
        stResInfo.eModuleId = E_MI_MODULE_ID_DISP;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
        stResInfo.s32Pid = env->pstClient->pid;
        *(u32 *)&stResInfo.u64Key = 10;
        *(u32 *)((char *)&stResInfo.u64Key + 4) = DispDev | DispLayer << 8;
        MI_COMMON_AddResource(&stResInfo);
    }
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_UnBindVideoLayer(MI_DEVICE_Context_t *env, void *ptr)
{
    int iVar1;
    MI_S32 MVar2;
    int DispLayer;
    u32 DispDev;
    MI_COMMON_ResourceInfo_t stResInfo;

    DispLayer = *(int *)ptr;
    DispDev = *(u32 *)((int)ptr + 4);
    CamOsMemset(&stResInfo,0,0x20);
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    stResInfo.eModuleId = E_MI_MODULE_ID_DISP;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    stResInfo.s32Pid = env->pstClient->pid;
    *(u32 *)((char *)&stResInfo.u64Key + 4) = DispDev | DispLayer << 8;
    *(u32 *)&stResInfo.u64Key = 10;
    iVar1 = MI_COMMON_DelResource(&stResInfo);
    if (iVar1 == 0)
    {
        MVar2 = MI_DISP_IMPL_UnBindVideoLayer(DispLayer,DispDev);
        if (MVar2 != 0)
            MI_COMMON_AddResource(&stResInfo);
    }
    else
    {
        MVar2 = MI_ERR_DISP_LAYER_NOT_BIND;
        DBG_ERR(357, "Layer %d no bind Dev %d\n", DispLayer, DispDev);
    }
    return MVar2;
}

static MI_S32 MI_DISP_IOCTL_SetPlayToleration(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_LAYER DispLayer;
    MI_U32 u32Toleration;

    DispLayer = *(MI_DISP_LAYER *)ptr;
    u32Toleration = *(MI_U32 *)((int)ptr + 4);
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_SetPlayToleration(DispLayer,u32Toleration);
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_GetPlayToleration(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_LAYER DispLayer;

    DispLayer = *(MI_DISP_LAYER *)ptr;
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_GetPlayToleration(DispLayer,(MI_U32 *)((int)ptr + 4));
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_GetOutputtiming(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_LAYER DispLayer;

    DispLayer = *(MI_DISP_LAYER *)ptr;
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_GetOutputTiming(DispLayer,(MI_DISP_OutputTiming_e *)((int)ptr + 4), (MI_DISP_SyncInfo_t *)((int)ptr + 8));
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_SetVideoLayerAttrBatchBegin(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_LAYER DispLayer;
    MI_COMMON_ResourceInfo_t stResInfo;

    DispLayer = *(MI_DISP_LAYER *)ptr;
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_SetVideoLayerAttrBatchBegin(DispLayer);
    if (MVar1 == 0)
    {
        CamOsMemset(&stResInfo,0,0x20);
        stResInfo.eModuleId = E_MI_MODULE_ID_DISP;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_5;
        stResInfo.s32Pid = env->pstClient->pid;
        *(u32 *)&stResInfo.u64Key = 7;
        *(u32 *)((char *)&stResInfo.u64Key + 4) = DispLayer;
        MI_COMMON_AddResource(&stResInfo);
    }
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_SetVideoLayerAttrBatchEnd(MI_DEVICE_Context_t *env, void *ptr)
{
    int iVar1;
    MI_S32 MVar2;
    MI_DISP_LAYER DispLayer;
    MI_COMMON_ResourceInfo_t stResInfo;

    DispLayer = *(MI_DISP_LAYER *)ptr;
    CamOsMemset(&stResInfo,0,0x20);
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    stResInfo.eModuleId = E_MI_MODULE_ID_DISP;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_5;
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    stResInfo.s32Pid = env->pstClient->pid;
    *(u32 *)&stResInfo.u64Key = 7;
    *(u32 *)((char *)&stResInfo.u64Key + 4) = DispLayer;
    iVar1 = MI_COMMON_DelResource(&stResInfo);
    if (iVar1 == 0)
    {
        MVar2 = MI_DISP_IMPL_SetVideoLayerAttrBatchEnd(DispLayer);
        if (MVar2 != 0)
            MI_COMMON_AddResource(&stResInfo);
    }
    else
    {
        MVar2 = MI_ERR_DISP_LAYER_NOT_ENABLE;
        DBG_ERR(443, "Layer %d batch is\'t began\n", DispLayer);
    }
    return MVar2;
}

static MI_S32 MI_DISP_IOCTL_SetInputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;

    DispLayer = *(MI_DISP_LAYER *)ptr;
    LayerInputPort = *(MI_DISP_INPUTPORT *)((int)ptr + 4);
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_SetInputPortAttr(DispLayer,LayerInputPort,(MI_DISP_InputPortAttr_t *)((int)ptr + 8));
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_GetInputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;

    DispLayer = *(MI_DISP_LAYER *)ptr;
    LayerInputPort = *(MI_DISP_INPUTPORT *)((int)ptr + 4);
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_GetInputPortAttr(DispLayer,LayerInputPort,(MI_DISP_InputPortAttr_t *)((int)ptr + 8));
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_EnableInputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    u32 DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
    MI_COMMON_ResourceInfo_t stResInfo;
    MI_DISP_EnableInputPort_t *pstEnableInputPort = ptr;

    DispLayer = pstEnableInputPort->DispLayer;
    LayerInputPort = pstEnableInputPort->LayerInputPort;
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_EnableInputPort(DispLayer,LayerInputPort);
    if (MVar1 == 0)
    {
        CamOsMemset(&stResInfo,0,0x20);
        stResInfo.eModuleId = E_MI_MODULE_ID_DISP;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_4;
        stResInfo.s32Pid = env->pstClient->pid;
        *(u32 *)&stResInfo.u64Key = 2;
        *(u32 *)((char *)&stResInfo.u64Key + 4) = DispLayer | LayerInputPort << 8;
        MI_COMMON_AddResource(&stResInfo);
    }
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_DisableInputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    int iVar1;
    MI_S32 MVar2;
    u32 DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
    MI_COMMON_ResourceInfo_t stResInfo;

    DispLayer = *(u32 *)ptr;
    LayerInputPort = *(MI_DISP_INPUTPORT *)((int)ptr + 4);
    CamOsMemset(&stResInfo,0,0x20);
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    stResInfo.eModuleId = E_MI_MODULE_ID_DISP;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_4;
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    stResInfo.s32Pid = env->pstClient->pid;
    *(u32 *)((char *)&stResInfo.u64Key + 4) = DispLayer | LayerInputPort << 8;
    *(u32 *)&stResInfo.u64Key = 2;
    iVar1 = MI_COMMON_DelResource(&stResInfo);
    if (iVar1 == 0)
    {
        MVar2 = MI_DISP_IMPL_DisableInputPort(DispLayer,LayerInputPort);
        if (MVar2 != 0)
            MI_COMMON_AddResource(&stResInfo);
    }
    else
    {
        MVar2 = MI_ERR_DISP_INPUTPORT_NOT_ENABLE;
        DBG_ERR(522, "Layer %d Port %d is disabled\n", DispLayer, LayerInputPort);
    }
    return MVar2;
}

static MI_S32 MI_DISP_IOCTL_SetInputPortDispPos(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;

    DispLayer = *(MI_DISP_LAYER *)ptr;
    LayerInputPort = *(MI_DISP_INPUTPORT *)((int)ptr + 4);
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_SetInputPortDispPos(DispLayer,LayerInputPort,(MI_DISP_Position_t *)((int)ptr + 8));
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_GetInputPortDispPos(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;

    DispLayer = *(MI_DISP_LAYER *)ptr;
    LayerInputPort = *(MI_DISP_INPUTPORT *)((int)ptr + 4);
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_GetInputPortDispPos(DispLayer,LayerInputPort,(MI_DISP_Position_t *)((int)ptr + 8));
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_PauseInputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;

    DispLayer = *(MI_DISP_LAYER *)ptr;
    LayerInputPort = *(MI_DISP_INPUTPORT *)((int)ptr + 4);
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_PauseInputPort(DispLayer,LayerInputPort);
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_ResumeInputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;

    DispLayer = *(MI_DISP_LAYER *)ptr;
    LayerInputPort = *(MI_DISP_INPUTPORT *)((int)ptr + 4);
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_ResumeInputPort(DispLayer,LayerInputPort);
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_StepInputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;

    DispLayer = *(MI_DISP_LAYER *)ptr;
    LayerInputPort = *(MI_DISP_INPUTPORT *)((int)ptr + 4);
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_StepInputPort(DispLayer,LayerInputPort);
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_ShowInputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;

    DispLayer = *(MI_DISP_LAYER *)ptr;
    LayerInputPort = *(MI_DISP_INPUTPORT *)((int)ptr + 4);
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_ShowInputPort(DispLayer,LayerInputPort);
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_HideInputPort(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;

    DispLayer = *(MI_DISP_LAYER *)ptr;
    LayerInputPort = *(MI_DISP_INPUTPORT *)((int)ptr + 4);
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_HideInputPort(DispLayer,LayerInputPort);
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_SetInputPortSyncMode(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
    MI_DISP_SyncMode_e eMode;

    DispLayer = *(MI_DISP_LAYER *)ptr;
    LayerInputPort = *(MI_DISP_INPUTPORT *)((int)ptr + 4);
    eMode = *(MI_DISP_SyncMode_e *)((int)ptr + 8);
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_SetInputPortSyncMode(DispLayer,LayerInputPort,eMode);
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_QueryInputPortStat(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;

    DispLayer = *(MI_DISP_LAYER *)ptr;
    LayerInputPort = *(MI_DISP_INPUTPORT *)((int)ptr + 4);
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_QueryInputPortStat(DispLayer,LayerInputPort,(MI_DISP_QueryChannelStatus_t *)((int)ptr + 8));
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_SetZoomInWindow(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;
    MI_DISP_VidWinRect_t stCropWin;

    DispLayer = *(MI_DISP_LAYER *)ptr;
    LayerInputPort = *(MI_DISP_INPUTPORT *)((int)ptr + 4);
    *(u32 *)&stCropWin = *(u32 *)((int)ptr + 8);
    *(u32 *)((char *)&stCropWin + 4) = *(u32 *)((int)ptr + 0xc);
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->bRwsem = 1;
    env->pstRwsem = &mi_dispApiCallRwsem;
    MVar1 = MI_DISP_IMPL_SetZoomInWindow(DispLayer,LayerInputPort,&stCropWin);
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_GetVgaParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_DEV DispDev;

    DispDev = *(MI_DISP_DEV *)ptr;
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_GetVgaParam(DispDev,(MI_DISP_VgaParam_t *)((int)ptr + 4));
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_SetVgaParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_DEV DispDev;

    DispDev = *(MI_DISP_DEV *)ptr;
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_SetVgaParam(DispDev,(MI_DISP_VgaParam_t *)((int)ptr + 4));
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_GetHdmiParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_DEV DispDev;

    DispDev = *(MI_DISP_DEV *)ptr;
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_GetHdmiParam(DispDev,(MI_DISP_HdmiParam_t *)((int)ptr + 4));
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_SetHdmiParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_DEV DispDev;

    DispDev = *(MI_DISP_DEV *)ptr;
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_SetHdmiParam(DispDev,(MI_DISP_HdmiParam_t *)((int)ptr + 4));
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_GetLcdParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_DEV DispDev;

    DispDev = *(MI_DISP_DEV *)ptr;
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_GetLcdParam(DispDev,(MI_DISP_LcdParam_t *)((int)ptr + 4));
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_SetLcdParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_DEV DispDev;

    DispDev = *(MI_DISP_DEV *)ptr;
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_SetLcdParam(DispDev,(MI_DISP_LcdParam_t *)((int)ptr + 4));
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_GetCvbsParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_DEV DispDev;

    DispDev = *(MI_DISP_DEV *)ptr;
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_GetCvbsParam(DispDev,(MI_DISP_CvbsParam_t *)((int)ptr + 4));
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_SetCvbsParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_DEV DispDev;

    DispDev = *(MI_DISP_DEV *)ptr;
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_SetCvbsParam(DispDev,(MI_DISP_CvbsParam_t *)((int)ptr + 4));
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_ClearInputportBuffer(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_BOOL bClrAll;
    MI_S32 MVar1;
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;

    DispLayer = *(MI_DISP_LAYER *)ptr;
    LayerInputPort = *(MI_DISP_INPUTPORT *)((int)ptr + 4);
    bClrAll = *(MI_BOOL *)((int)ptr + 8);
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_ClearInputPortBuffer(DispLayer,LayerInputPort,bClrAll);
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_SetVideoLayerRotateMode(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_LAYER DispLayer;

    DispLayer = *(MI_DISP_LAYER *)ptr;
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_SetVideoLayerRotateMode(DispLayer,(MI_DISP_RotateConfig_t *)((int)ptr + 4));
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_DeviceSetColorTempeture(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_DEV DispDev;

    DispDev = *(MI_DISP_DEV *)ptr;
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_DeviceSetColorTempeture(DispDev,(MI_DISP_ColorTemperature_t *)((int)ptr + 4)) ;
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_DeviceGetColorTempeture(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_DEV DispDev;

    DispDev = *(MI_DISP_DEV *)ptr;
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_DeviceGetColorTempeture(DispDev,(MI_DISP_ColorTemperature_t *)((int)ptr + 4)) ;
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_DeviceSetGammaParam(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_DEV DispDev;

    DispDev = *(MI_DISP_DEV *)ptr;
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_DeviceSetGammaParam(DispDev,(MI_DISP_GammaParam_t *)((int)ptr + 8));
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_GetCurrentPts(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_LAYER DispLayer;
    MI_DISP_INPUTPORT LayerInputPort;

    DispLayer = *(MI_DISP_LAYER *)ptr;
    LayerInputPort = *(MI_DISP_INPUTPORT *)((int)ptr + 4);
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_GetCurrentPts(DispLayer,LayerInputPort,(MI_U64 *)((int)ptr + 8));
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_SetPowerConfig(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_DEV DispDev;

    DispDev = *(MI_DISP_DEV *)ptr;
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_SetPowerConfig(DispDev,(MI_DISP_PowerConfig_t *)((int)ptr + 4));
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_WriteMipiDsiCmd(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_DEV DispDev;

    DispDev = *(MI_DISP_DEV *)ptr;
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_WriteMipiDsiCmd(DispDev,(MI_DISP_WriteMipiDsiCmd_t *)((int)ptr + 8));
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_ReadMipiDsiCmd(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_DISP_DEV DispDev;

    DispDev = *(MI_DISP_DEV *)ptr;
    CamOsRwsemDownWrite(&mi_dispApiCallRwsem);
    env->pstRwsem = &mi_dispApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_DISP_IMPL_ReadMipiDsiCmd(DispDev,(MI_DISP_ReadMipiDsiCmd_t *)((int)ptr + 8));
    return MVar1;
}

static MI_S32 MI_DISP_IOCTL_FreeResource(MI_COMMON_ResourceInfo_t *pstResInfo)
{
    u32 uVar2;

    if (pstResInfo->eModuleId == E_MI_MODULE_ID_DISP)
    {
        switch (pstResInfo->eProcessLevel)
        {
            case E_MI_COMMON_RESOURCE_LEVEL_0:
                if ((int)pstResInfo->u64Key == 0)
                    MI_DISP_IMPL_DeInit();
                break;
            case E_MI_COMMON_RESOURCE_LEVEL_1:
                if ((int)pstResInfo->u64Key == 1)
                    MI_DISP_IMPL_Disable(*(MI_DISP_DEV *)((int)&pstResInfo->u64Key + 4));
                break;
            case E_MI_COMMON_RESOURCE_LEVEL_2:
                uVar2 = *(u32 *)((int)&pstResInfo->u64Key + 4);
                if ((int)pstResInfo->u64Key == 10)
                    MI_DISP_IMPL_UnBindVideoLayer((uVar2 & 0xffff) >> 8,uVar2 & 0xff);
                break;
            case E_MI_COMMON_RESOURCE_LEVEL_3:
                if ((int)pstResInfo->u64Key == 7)
                    MI_DISP_IMPL_DisableVideoLayer(*(MI_DISP_LAYER *)((int)&pstResInfo->u64Key + 4));
                break;
            case E_MI_COMMON_RESOURCE_LEVEL_4:
                uVar2 = *(u32 *)((int)&pstResInfo->u64Key + 4);
                if ((int)pstResInfo->u64Key == 2)
                    MI_DISP_IMPL_DisableInputPort(uVar2 & 0xff,(uVar2 & 0xffff) >> 8);
                break;
            case E_MI_COMMON_RESOURCE_LEVEL_5:
                if ((int)pstResInfo->u64Key == 7)
                    MI_DISP_IMPL_SetVideoLayerAttrBatchEnd(*(MI_DISP_LAYER *)((int)&pstResInfo->u64Key + 4));
                break;
            default:
                DBG_INFO(999, "UnKnown res level: %d\n", pstResInfo->eProcessLevel);
        }
    }
    else if (pstResInfo->eModuleId != E_MI_MODULE_ID_WBC)
    {
        DBG_INFO(935, "It is\'t self. eModuleId: %d\n", pstResInfo->eModuleId);
        return -1;
    }
    DBG_INFO(1024, "Free Res. Level %d, key: 0x%llx\n", pstResInfo->eProcessLevel, pstResInfo->u64Key);
    MI_COMMON_DelResource(pstResInfo);
    return 0;
}

static void mi_disp_insmod(const char *name)
{
    CamOsTsemInit(&g_miDispProcessConnect,1);
    DRV_DISP_ModuleDeviceInit();
    MI_DISP_IMPL_Insmod();
    CamOsPrintf("module [%s] init\n",name);
}

static void mi_disp_rmmod(const char *name)
{
    MI_DISP_IMPL_Rmmod();
    DRV_DISP_ModuleDeviceDeInit();
    CamOsTsemDeinit(&g_miDispProcessConnect);
    CamOsPrintf("module [%s] deinit\n",name);
}

static void mi_disp_process_init(MI_COMMON_Client_t *client)
{
    MI_COMMON_ResourceInfo_t stResInfo;

    CamOsMemset(&stResInfo,0,0x20);
    CamOsTsemDown(&g_miDispProcessConnect);
    CamOsPrintf("\0015client [%d] connected, module:%s\n",client->pid,client->pstDevice->name);
    MI_DISP_IMPL_Init();
    stResInfo.eModuleId = E_MI_MODULE_ID_DISP;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
    stResInfo.s32Pid = client->pid;
    stResInfo.u64Key = 0;
    MI_COMMON_AddResource(&stResInfo);
    CamOsTsemUp(&g_miDispProcessConnect);
}

static void mi_disp_process_exit(MI_COMMON_Client_t *client)
{
    CamOsTsemDown(&g_miDispProcessConnect);
    CamOsPrintf("\0015client [%d] disconnected, module:%s\n",client->pid,client->pstDevice->name);
    MI_COMMON_ProcessExit(0x23,client->pid,MI_DISP_IOCTL_FreeResource);
    MI_COMMON_ProcessExit(0xf,client->pid,MI_DISP_IOCTL_FreeResource);
    CamOsTsemUp(&g_miDispProcessConnect);
}
