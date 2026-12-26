#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "MsTypes.h"
#include "mi_common_datatype.h"
#include "../../../include/internal/kernel/mi_common_internal.h"
#include "../../../include/internal/kernel/mi_device.h"
#include "../../../include/internal/kernel/mi_print.h"
#include "../../../include/common/mi_common_process.h"
#include "mi_ipu_datatype.h"
#include "../../../include/ipu/ipu_interface.h"
#include "../../../include/ipu/ipu_irq.h"
#include "../../../include/internal/kernel/mi_module_ioctl.h"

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
    return MI_IPU_IMPL_Invoke((MI_IPU_InOutTensorVector_t *)ptr, env->pstClient->pid);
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

static MI_DEVICE_IoctlWrapper_t ioctl_table[] = {
    [0]  = {MI_IPU_IOCTL_GetChannelId, sizeof(MI_IPU_CHN)},
    [1]  = {MI_IPU_IOCTL_PutChannelId, sizeof(MI_IPU_CHN)},
    [3]  = {MI_IPU_IOCTL_CreateDev, sizeof(MI_IPU_DevParam_t)},
    [4]  = {MI_IPU_IOCTL_DestroyDev, sizeof(MI_IPU_DestroyParam_t)},
    [5]  = {MI_IPU_IOCTL_ResetDev, sizeof(MI_U32)},
    [6]  = {MI_IPU_IOCTL_CreateCHN, sizeof(MI_IPU_Model_Info_t)},
    [7]  = {MI_IPU_IOCTL_DestroyCHN, sizeof(MI_IPU_CHN)},
    [8]  = {MI_IPU_IOCTL_Invoke, sizeof(MI_IPU_InOutTensorVector_t)},
    [9]  = {MI_IPU_IOCTL_SetLibVer, sizeof(MI_IPU_LibVer_t)},
    [12] = {MI_IPU_IOCTL_RecoverDevStat, sizeof(MI_U32)},
    [13] = {MI_IPU_IOCTL_CheckImgEfuse, sizeof(MI_U32)},
    [14] = {MI_IPU_IOCTL_CancelInvoke, sizeof(MI_IPU_CancelInvokeParam_t)},
    [15] = {MI_IPU_IOCTL_SyncInterProcessRes, sizeof(MI_IPU_SyncInterProcessRes_t)},
};

static void mi_ipu_insmod(const char *name)
{
    IPU_Task_Struct_t *pastTaskStruct;
    MI_IPU_drv_struct *pstDrvStruct;

    MI_IPU_Init(&g_pstIpuDev, &pastTaskStruct, &pstDrvStruct);
    if (MI_IPU_CCIF_dev_init(g_pstIpuDev, &pastTaskStruct, pstDrvStruct))
        CamOsPrintf("module [%s] works without interrupt, no model can run\n", name);
    CamOsPrintf("module [%s] init\n", name);
}

static void mi_ipu_rmmod(const char *name)
{
    MI_IPU_CCIF_dev_deinit(g_pstIpuDev);
    MI_IPU_Deinit(&g_pstIpuDev);
    CamOsPrintf("module [%s] deinit\n", name);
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
