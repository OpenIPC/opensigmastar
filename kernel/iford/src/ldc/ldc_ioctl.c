#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "mi_sys_datatype.h"
#include "common/mi_common_process.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "mi_ldc_datatype.h"
#include "include/mi_ldc_share_datatype.h"
#include "mi_ldc_pass.h"
#include "mi_ldc_modparam.h"
#include "mi_ldc_debug.h"
#include "ldc_ioctl.h"
#include "mi_ldc_impl.h"
#include "include/iford/mi_eptz_linux.h"
#include "internal/kernel/mi_module_ioctl.h"

static void mi_ldc_insmod(const char *name);
static void mi_ldc_rmmod(const char *name);
static void mi_ldc_process_init(MI_COMMON_Client_t *client);
static void mi_ldc_process_exit(MI_COMMON_Client_t *client);

static MI_S32 MI_LDC_IOCTL_CreateDevice(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_LDC_IOCTL_DestroyDevice(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_LDC_IOCTL_QueryChannelShareData(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_LDC_IOCTL_CreateChannel(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_LDC_IOCTL_DestroyChannel(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_LDC_IOCTL_SetInputPortAttr(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_LDC_IOCTL_GetInputPortAttr(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_LDC_IOCTL_SetOutputPortAttr(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_LDC_IOCTL_GetOutputPortAttr(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_LDC_IOCTL_StartChannel(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_LDC_IOCTL_StopChannel(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_LDC_IOCTL_AttachToChn(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_LDC_IOCTL_DetachFromChn(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_LDC_IOCTL_DoLutDirectTask(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_LDC_IOCTL_SetBatchCfg(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_LDC_IOCTL_DoneDisEvent(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_LDC_IOCTL_WaitDisEvent(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_LDC_IOCTL_MmaAlloc(MI_DEVICE_Context_t *env, void *ptr);
static MI_S32 MI_LDC_IOCTL_MmaFree(MI_DEVICE_Context_t *env, void *ptr);




static CamOsRwsem_t mi_ldcApiCallRwsem;


static MI_DEVICE_IoctlWrapper_t g_ioctlTable[19] = {
    {.ioctl_func = MI_LDC_IOCTL_CreateDevice, .u32IoctlSize = 4},
    {.ioctl_func = MI_LDC_IOCTL_DestroyDevice, .u32IoctlSize = 4},
    {.ioctl_func = MI_LDC_IOCTL_CreateChannel, .u32IoctlSize = 80},
    {.ioctl_func = MI_LDC_IOCTL_DestroyChannel, .u32IoctlSize = 8},
    {.ioctl_func = MI_LDC_IOCTL_GetInputPortAttr, .u32IoctlSize = 12},
    {.ioctl_func = MI_LDC_IOCTL_SetInputPortAttr, .u32IoctlSize = 12},
    {.ioctl_func = MI_LDC_IOCTL_GetOutputPortAttr, .u32IoctlSize = 16},
    {.ioctl_func = MI_LDC_IOCTL_SetOutputPortAttr, .u32IoctlSize = 16},
    {.ioctl_func = MI_LDC_IOCTL_StartChannel, .u32IoctlSize = 8},
    {.ioctl_func = MI_LDC_IOCTL_StopChannel, .u32IoctlSize = 8},
    {.ioctl_func = MI_LDC_IOCTL_AttachToChn, .u32IoctlSize = 24},
    {.ioctl_func = MI_LDC_IOCTL_DetachFromChn, .u32IoctlSize = 24},
    {.ioctl_func = MI_LDC_IOCTL_DoLutDirectTask, .u32IoctlSize = 168},
    {.ioctl_func = MI_LDC_IOCTL_SetBatchCfg, .u32IoctlSize = 40},
    {.ioctl_func = MI_LDC_IOCTL_DoneDisEvent, .u32IoctlSize = 12},
    {.ioctl_func = MI_LDC_IOCTL_WaitDisEvent, .u32IoctlSize = 12},
    {.ioctl_func = MI_LDC_IOCTL_MmaAlloc, .u32IoctlSize = 80},
    {.ioctl_func = MI_LDC_IOCTL_MmaFree, .u32IoctlSize = 40},
    {.ioctl_func = MI_LDC_IOCTL_QueryChannelShareData, .u32IoctlSize = 72},
};

MI_MODULE_IOCTL_DEFINE(ldc, E_MI_MODULE_ID_LDC, mi_ldcApiCallRwsem, g_ioctlTable, mi_ldc_process_init, mi_ldc_process_exit,
                       mi_ldc_insmod, mi_ldc_rmmod, NULL, NULL, NULL, NULL);

static MI_S32 MI_LDC_IOCTL_CreateDevice(MI_DEVICE_Context_t *env, void *ptr)
{
    void *pvVar1;
    MI_COMMON_ResourceInfo_t stResInfo;

    memset(&stResInfo,0,0x20);
    CamOsRwsemDownWrite(&mi_ldcApiCallRwsem);
    env->pstRwsem = &mi_ldcApiCallRwsem;
    env->bRwsem = 1;
    pvVar1 = (void *)MI_LDC_IMPL_CreateDevice(*(MI_LDC_DEV *)ptr);
    if (pvVar1 == NULL)
    {
        stResInfo.eModuleId = E_MI_MODULE_ID_LDC;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
        stResInfo.s32Pid = env->pstClient->pid;
        *(u32 *)((char *)&stResInfo.u64Key + 4) = *(u32 *)ptr;
        *(u32 *)&stResInfo.u64Key = 1;
        stResInfo.pPrivateData = pvVar1;
        stResInfo.u32DataSize = (MI_U32)pvVar1;
        pvVar1 = (void *)MI_COMMON_AddResource(&stResInfo);
        if (pvVar1 != NULL)
            MI_LDC_IMPL_DestroyDevice(*(MI_LDC_DEV *)ptr);
    }
    return (MI_S32)pvVar1;
}

static MI_S32 MI_LDC_IOCTL_DestroyDevice(MI_DEVICE_Context_t *env, void *ptr)
{
    int iVar1;
    MI_LDC_DEV devId;
    MI_COMMON_ResourceInfo_t stResInfo;

    devId = *(MI_LDC_DEV *)ptr;
    memset(&stResInfo,0,0x20);
    CamOsRwsemDownWrite(&mi_ldcApiCallRwsem);
    stResInfo.eModuleId = E_MI_MODULE_ID_LDC;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_1;
    env->pstRwsem = &mi_ldcApiCallRwsem;
    env->bRwsem = 1;
    stResInfo.s32Pid = env->pstClient->pid;
    *(u32 *)&stResInfo.u64Key = 1;
    stResInfo.pPrivateData = NULL;
    stResInfo.u32DataSize = 0;
    *(u32 *)((char *)&stResInfo.u64Key + 4) = devId;
    iVar1 = MI_COMMON_DelResource(&stResInfo);
    if ((iVar1 == 0) && (iVar1 = MI_LDC_IMPL_DestroyDevice(devId), iVar1 != 0))
        MI_COMMON_AddResource(&stResInfo);
    return iVar1;
}

static MI_S32 MI_LDC_IOCTL_QueryChannelShareData(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    MVar1 = MI_LDC_IMPL_QueryChannelShareData(*(MI_LDC_DEV *)ptr,*(MI_LDC_CHN *)((int)ptr + 4), (mi_ldc_ShareMem_t *)((int)ptr + 8));
    return MVar1;
}

static MI_S32 MI_LDC_IOCTL_CreateChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;
    MI_COMMON_ResourceInfo_t stResInfo;

    CamOsRwsemDownWrite(&mi_ldcApiCallRwsem);
    env->pstRwsem = &mi_ldcApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_LDC_IMPL_CreateChannel(*(MI_LDC_DEV *)ptr,*(MI_LDC_CHN *)((int)ptr + 4), (MI_LDC_ChnAttr_t *)((int)ptr + 8),(mi_ldc_ShareMem_t *)((int)ptr + 0x10));
    if (MVar1 == 0)
    {
        memset(&stResInfo.u64Key,0,0x18);
        stResInfo.eModuleId = E_MI_MODULE_ID_LDC;
        stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
        stResInfo.s32Pid = env->pstClient->pid;
        *(u32 *)((char *)&stResInfo.u64Key + 4) = *(u32 *)((int)ptr + 4) | *(int *)ptr << 8;
        *(u32 *)&stResInfo.u64Key = 2;
        MVar1 = MI_COMMON_AddResource(&stResInfo);
        if (MVar1 != 0)
            MI_LDC_IMPL_DestroyChannel(*(MI_LDC_DEV *)ptr,*(MI_LDC_CHN *)((int)ptr + 4));
    }
    return MVar1;
}

static MI_S32 MI_LDC_IOCTL_DestroyChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    int iVar1;
    MI_COMMON_ResourceInfo_t stResInfo;
    MI_LDC_DestroyChannel_t *pstDestroyChnInfo = ptr;

    memset(&stResInfo,0,0x20);
    CamOsRwsemDownWrite(&mi_ldcApiCallRwsem);
    env->bRwsem = 1;
    stResInfo.eModuleId = E_MI_MODULE_ID_LDC;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_2;
    env->pstRwsem = &mi_ldcApiCallRwsem;
    stResInfo.s32Pid = env->pstClient->pid;
    *(u32 *)((char *)&stResInfo.u64Key + 4) = pstDestroyChnInfo->chnId | pstDestroyChnInfo->devId << 8;
    *(u32 *)&stResInfo.u64Key = 2;
    stResInfo.pPrivateData = NULL;
    stResInfo.u32DataSize = 0;
    iVar1 = MI_COMMON_DelResource(&stResInfo);
    if ((iVar1 == 0) && (iVar1 = MI_LDC_IMPL_DestroyChannel(pstDestroyChnInfo->devId,pstDestroyChnInfo->chnId), iVar1 != 0))
        MI_COMMON_AddResource(&stResInfo);
    return iVar1;
}

static MI_S32 MI_LDC_IOCTL_SetInputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_ldcApiCallRwsem);
    env->pstRwsem = &mi_ldcApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_LDC_IMPL_SetInputPortAttr(*(MI_LDC_DEV *)ptr,*(MI_LDC_CHN *)((int)ptr + 4), (MI_LDC_InputPortAttr_t *)((int)ptr + 8));
    return MVar1;
}

static MI_S32 MI_LDC_IOCTL_GetInputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_ldcApiCallRwsem);
    env->pstRwsem = &mi_ldcApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_LDC_IMPL_GetInputPortAttr(*(MI_LDC_DEV *)ptr,*(MI_LDC_CHN *)((int)ptr + 4), (MI_LDC_InputPortAttr_t *)((int)ptr + 8));
    return MVar1;
}

static MI_S32 MI_LDC_IOCTL_SetOutputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_ldcApiCallRwsem);
    env->pstRwsem = &mi_ldcApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_LDC_IMPL_SetOutputPortAttr(*(MI_LDC_DEV *)ptr,*(MI_LDC_CHN *)((int)ptr + 4), (MI_LDC_OutputPortAttr_t *)((int)ptr + 8));
    return MVar1;
}

static MI_S32 MI_LDC_IOCTL_GetOutputPortAttr(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_ldcApiCallRwsem);
    env->pstRwsem = &mi_ldcApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_LDC_IMPL_GetOutputPortAttr(*(MI_LDC_DEV *)ptr,*(MI_LDC_CHN *)((int)ptr + 4), (MI_LDC_OutputPortAttr_t *)((int)ptr + 8));
    return MVar1;
}

static MI_S32 MI_LDC_IOCTL_StartChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_ldcApiCallRwsem);
    env->pstRwsem = &mi_ldcApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_LDC_IMPL_StartChannel(*(MI_LDC_DEV *)ptr,*(MI_LDC_CHN *)((int)ptr + 4));
    return MVar1;
}

static MI_S32 MI_LDC_IOCTL_StopChannel(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_ldcApiCallRwsem);
    env->pstRwsem = &mi_ldcApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_LDC_IMPL_StopChannel(*(MI_LDC_DEV *)ptr,*(MI_LDC_CHN *)((int)ptr + 4));
    return MVar1;
}

static MI_S32 MI_LDC_IOCTL_AttachToChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_ldcApiCallRwsem);
    env->pstRwsem = &mi_ldcApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_LDC_IMPL_AttachToChn(*(MI_LDC_DEV *)ptr,*(MI_LDC_CHN *)((int)ptr + 4), (MI_SYS_ChnPort_t *)((int)ptr + 8));
    return MVar1;
}

static MI_S32 MI_LDC_IOCTL_DetachFromChn(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_ldcApiCallRwsem);
    env->pstRwsem = &mi_ldcApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_LDC_IMPL_DetachFromChn(*(MI_LDC_DEV *)ptr,*(MI_LDC_CHN *)((int)ptr + 4), (MI_SYS_ChnPort_t *)((int)ptr + 8));
    return MVar1;
}

static MI_S32 MI_LDC_IOCTL_DoLutDirectTask(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    CamOsRwsemDownWrite(&mi_ldcApiCallRwsem);
    env->pstRwsem = &mi_ldcApiCallRwsem;
    env->bRwsem = 1;
    MVar1 = MI_LDC_IMPL_DoLutDirectTask(*(MI_LDC_DEV *)ptr,*(MI_LDC_CHN *)((int)ptr + 4), (MI_LDC_LutTaskAttr_t *)((int)ptr + 8));
    return MVar1;
}

static MI_S32 MI_LDC_IOCTL_SetBatchCfg(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    MVar1 = MI_LDC_IMPL_SetBatchCfg(*(MI_LDC_DEV *)ptr,*(MI_LDC_CHN *)((int)ptr + 4), (mi_ldc_MMaBuf_t *)((int)ptr + 8));
    return MVar1;
}

static MI_S32 MI_LDC_IOCTL_DoneDisEvent(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    MVar1 = MI_LDC_IMPL_DoneDisEvent(*(MI_LDC_DEV *)ptr,*(MI_LDC_CHN *)((int)ptr + 4), (mi_ldc_DisEvent_t *)((int)ptr + 8));
    return MVar1;
}

static MI_S32 MI_LDC_IOCTL_WaitDisEvent(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    MVar1 = MI_LDC_IMPL_WaitDisEvent(*(MI_LDC_DEV *)ptr,*(MI_LDC_CHN *)((int)ptr + 4), (mi_ldc_DisEvent_t *)((int)ptr + 8));
    return MVar1;
}

static MI_S32 MI_LDC_IOCTL_MmaAlloc(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    MVar1 = MI_LDC_IMPL_MmaAlloc(*(MI_LDC_DEV *)ptr,*(MI_LDC_CHN *)((int)ptr + 4),(char *)((int)ptr + 8), *(MI_BOOL *)((int)ptr + 0x28),(mi_ldc_MMaBuf_t *)((int)ptr + 0x30));
    return MVar1;
}

static MI_S32 MI_LDC_IOCTL_MmaFree(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 MVar1;

    MVar1 = MI_LDC_IMPL_MmaFree(*(MI_LDC_DEV *)ptr,*(MI_LDC_CHN *)((int)ptr + 4), (mi_ldc_MMaBuf_t *)((int)ptr + 8));
    return MVar1;
}

static MI_S32 MI_LDC_IOCTL_FreeResource(MI_COMMON_ResourceInfo_t *pstResInfo)
{
    MI_S32 MVar1;
    MI_COMMON_ProcessLevel_e MVar2;
    u32 uVar3;
    u32 devId;

    if (pstResInfo->eModuleId == E_MI_MODULE_ID_LDC)
    {
        MVar2 = pstResInfo->eProcessLevel;
        if (MVar2 == E_MI_COMMON_RESOURCE_LEVEL_2)
        {
            uVar3 = *(u32 *)((int)&pstResInfo->u64Key + 4);
            if ((int)pstResInfo->u64Key == 2)
            {
                devId = (uVar3 & 0xffff) >> 8;
                uVar3 = uVar3 & 0xff;
                MI_LDC_IMPL_UnbindAllInputport(devId,uVar3);
                MI_LDC_IMPL_StopChannel(devId,uVar3);
                MI_LDC_IMPL_DestroyChannel(devId,uVar3);
            }
        }
        else if (MVar2 == E_MI_COMMON_RESOURCE_LEVEL_1)
        {
            if ((int)pstResInfo->u64Key == 1)
                MI_LDC_IMPL_DestroyDevice(*(MI_LDC_DEV *)((int)&pstResInfo->u64Key + 4));
        }
        else if ((MVar2 == E_MI_COMMON_RESOURCE_LEVEL_0) && ((int)pstResInfo->u64Key == 0))
            MI_LDC_IMPL_DeInit();
        MI_COMMON_DelResource(pstResInfo);
        MVar1 = 0;
    }
    else
        MVar1 = -1;
    return MVar1;
}

static void mi_ldc_insmod(const char *name)
{
    MI_LDC_IMPL_Insmod();
    CamOsPrintf("module [%s] init\n",name);
}

static void mi_ldc_rmmod(const char *name)
{
    MI_LDC_IMPL_Rmmod();
    CamOsPrintf("module [%s] deinit\n",name);
}

static void mi_ldc_process_init(MI_COMMON_Client_t *client)
{
    MI_COMMON_ResourceInfo_t stResInfo;

    memset(&stResInfo,0,0x20);
    CamOsPrintf("\0015client [%d] connected, module:%s\n",client->pid,client->pstDevice->name);
    MI_LDC_IMPL_Init();
    stResInfo.eModuleId = E_MI_MODULE_ID_LDC;
    stResInfo.eProcessLevel = E_MI_COMMON_RESOURCE_LEVEL_0;
    stResInfo.s32Pid = client->pid;
    stResInfo.u64Key = 0;
    stResInfo.pPrivateData = NULL;
    stResInfo.u32DataSize = 0;
    MI_COMMON_AddResource(&stResInfo);
}

static void mi_ldc_process_exit(MI_COMMON_Client_t *client)
{
    CamOsPrintf("\0015client [%d] disconnected, module:%s\n",client->pid,client->pstDevice->name);
    MI_COMMON_ProcessExit(0x17,client->pid,MI_LDC_IOCTL_FreeResource);
}
