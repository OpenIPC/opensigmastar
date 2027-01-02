#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "MsTypes.h"
#include "mi_common_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_device.h"
#include "internal/kernel/mi_print.h"
#include "common/mi_common_process.h"
#include "mi_ipu_datatype.h"
#include "../include/ipu_interface.h"
#include "../include/ipu_irq.h"
#include "internal/kernel/mi_module_ioctl.h"

static MI_S32 MI_IPU_IOCTL_Invoke(MI_DEVICE_Context_t *env, void *ptr);

static CamOsRwsem_t mi_ipuApiCallRwsem;
static ipu_dev_t *  g_pstIpuDev;

static MI_S32 MI_IPU_IOCTL_GetChannelId(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_GetChannelId((MI_IPU_CHN *)ptr, env->pstClient->pid);
}

static MI_S32 MI_IPU_IOCTL_PutChannelId(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_PutChannelId((MI_IPU_CHN *)ptr, env->pstClient->pid);
}

static MI_S32 MI_IPU_IOCTL_CreateDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;

    MI_IPU_IMPL_DeviceLock(env->pstClient->pid);
    s32Ret = MI_IPU_IMPL_CreateDev((MI_IPU_DevParam_t *)ptr, env->pstClient->pid);
    MI_IPU_IMPL_DeviceUnlock();
    return s32Ret;
}

static MI_S32 MI_IPU_IOCTL_DestroyDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;

    MI_IPU_IMPL_DeviceLock(env->pstClient->pid);
    s32Ret = MI_IPU_IMPL_DestroyDev((MI_IPU_DestroyParam_t *)ptr, env->pstClient->pid);
    MI_IPU_IMPL_DeviceUnlock();
    return s32Ret;
}

static MI_S32 MI_IPU_IOCTL_ResetDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_U32 u32ResetIpu = *(MI_U32 *)ptr;
    MI_S32 s32Ret;

    MI_IPU_IMPL_DeviceLock(env->pstClient->pid);
    s32Ret = MI_IPU_IMPL_ResetDev(u32ResetIpu);
    MI_IPU_IMPL_DeviceUnlock();
    return s32Ret;
}

static MI_S32 MI_IPU_IOCTL_CreateCHN(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_CreateCHN((MI_IPU_Model_Info_t *)ptr, env->pstClient->pid);
}

static MI_S32 MI_IPU_IOCTL_DestroyCHN(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_DestroyCHN((MI_IPU_CHN *)ptr, env->pstClient->pid);
}

static MI_S32 MI_IPU_IOCTL_Invoke(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_Invoke((MI_IPU_InOutTensorVector_t *)ptr);
}

static MI_S32 MI_IPU_IOCTL_SetLibVer(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_SetLibVer((MI_IPU_LibVer_t *)ptr);
}

static MI_S32 MI_IPU_IOCTL_RecoverDevStat(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_RecoverDevStat(*(MI_U32 *)ptr);
}

static MI_S32 MI_IPU_IOCTL_CheckImgEfuse(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_CheckImgEfuse(*(MI_U32 *)ptr);
}

static MI_S32 MI_IPU_IOCTL_CancelInvoke(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_CancelInvoke((MI_IPU_CancelInvokeParam_t *)ptr);
}

static MI_S32 MI_IPU_IOCTL_SyncInterProcessRes(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_SyncInterProcessRes((MI_IPU_SyncInterProcessRes_t *)ptr);
}

static MI_DEVICE_IoctlWrapper_t ioctl_table[16] = {
    {.ioctl_func = MI_IPU_IOCTL_GetChannelId, .u32IoctlSize = 4},
    {.ioctl_func = MI_IPU_IOCTL_PutChannelId, .u32IoctlSize = 4},
    {0},
    {.ioctl_func = MI_IPU_IOCTL_CreateDev, .u32IoctlSize = 12},
    {.ioctl_func = MI_IPU_IOCTL_DestroyDev, .u32IoctlSize = 8},
    {.ioctl_func = MI_IPU_IOCTL_ResetDev, .u32IoctlSize = 4},
    {.ioctl_func = MI_IPU_IOCTL_CreateCHN, .u32IoctlSize = 296},
    {.ioctl_func = MI_IPU_IOCTL_DestroyCHN, .u32IoctlSize = 4},
    {.ioctl_func = MI_IPU_IOCTL_Invoke, .u32IoctlSize = 280},
    {.ioctl_func = MI_IPU_IOCTL_SetLibVer, .u32IoctlSize = 32},
    {0},
    {0},
    {.ioctl_func = MI_IPU_IOCTL_RecoverDevStat, .u32IoctlSize = 4},
    {.ioctl_func = MI_IPU_IOCTL_CheckImgEfuse, .u32IoctlSize = 4},
    {.ioctl_func = MI_IPU_IOCTL_CancelInvoke, .u32IoctlSize = 8},
    {.ioctl_func = MI_IPU_IOCTL_SyncInterProcessRes, .u32IoctlSize = 24},
};

static void mi_ipu_insmod(const char *name)
{
    ipu_dev_t *pstIpuDev;
    MI_IPU_drv_struct *pstDrvStruct;
    IPU_Task_Struct_t *pastTaskStruct[1];

    MI_IPU_Init(&pstIpuDev,pastTaskStruct,&pstDrvStruct);
    MI_IPU_CCIF_dev_init(pstIpuDev,pastTaskStruct,pstDrvStruct);
    CamOsPrintf("module [%s] init\n",name);
}

static void mi_ipu_rmmod(const char *name)
{
    ipu_dev_t *pstIpuDev;

    MI_IPU_Deinit(&pstIpuDev);
    MI_IPU_CCIF_dev_deinit(pstIpuDev);
    CamOsPrintf("module [%s] deinit\n",name);
}

static void mi_ipu_process_init(MI_COMMON_Client_t *client)
{
    MI_IPU_TrackThreadInit(client->pid);
    CamOsPrintf("client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
}

static void mi_ipu_process_exit(MI_COMMON_Client_t *client)
{
    MI_IPU_TrackThreadExit(client->pid);
    CamOsPrintf("client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
}

MI_MODULE_IOCTL_DEFINE(ipu, E_MI_MODULE_ID_IPU, mi_ipuApiCallRwsem, ioctl_table, mi_ipu_process_init, mi_ipu_process_exit, mi_ipu_insmod,
                       mi_ipu_rmmod, NULL, NULL, NULL, NULL);
