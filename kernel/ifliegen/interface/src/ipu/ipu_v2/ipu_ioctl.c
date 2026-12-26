#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_common_process.h"
#include "mi_device.h"
#include "mi_print.h"
#include "mi_module_define.h"
#include "mi_ipu_datatype.h"
#include "mi_ipu_datatype_aiisp.h"
#include "hal_ipu_datatype.h"
#include "hal_ipu_public.h"
#include "reg_ipu_cctrl.h"
#include "hal_ipu_private.h"
#include "ipu_common_datatype.h"
#include "ipu_datatype_internal.h"
#include "ipu_init.h"
#include "mi_ipu_internal_datatype.h"
#include "mi_ipu_impl.h"
#include "mi_ipu_irq.h"
#include "mi_ipu_task.h"
#include "ipu_macros.h"

static CamOsRwsem_t mi_ipuApiCallRwsem;
static ipu_dev_t *  g_pstIpuDev;

static MI_S32 _MI_IPU_IOCTL_GetChannelId(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_GetChannelId((MI_IPU_CHN *)ptr, env->pstClient->pid);
}

static MI_S32 _MI_IPU_IOCTL_PutChannelId(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_PutChannelId((MI_IPU_CHN *)ptr, env->pstClient->pid);
}

static MI_S32 _MI_IPU_IOCTL_CreateDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;

    MI_IPU_IMPL_DeviceLock(env->pstClient->pid);
    MI_IPU_TASK_EnableGlobalResetProtect();
    s32Ret = MI_IPU_IMPL_CreateDev((MI_IPU_DevParam_t *)ptr, env->pstClient->pid);
    MI_IPU_TASK_DisableGlobalResetProtect();
    MI_IPU_IMPL_DeviceUnlock();
    return s32Ret;
}

static MI_S32 _MI_IPU_IOCTL_DestroyDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;

    MI_IPU_IMPL_DeviceLock(env->pstClient->pid);
    MI_IPU_TASK_EnableGlobalResetProtect();
    s32Ret = MI_IPU_IMPL_DestroyDev((MI_IPU_DestroyParam_t *)ptr, env->pstClient->pid);
    MI_IPU_TASK_DisableGlobalResetProtect();
    MI_IPU_IMPL_DeviceUnlock();
    return s32Ret;
}

static MI_S32 _MI_IPU_IOCTL_ResetDev(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_U32 u32DevId = *(MI_U32 *)ptr;
    MI_S32 s32Ret;

    MI_IPU_IMPL_DeviceLock(env->pstClient->pid);
    MI_IPU_TASK_EnableGlobalResetProtect();
    s32Ret = MI_IPU_IMPL_ResetDev(u32DevId);
    MI_IPU_TASK_DisableGlobalResetProtect();
    MI_IPU_IMPL_DeviceUnlock();
    return s32Ret;
}

static MI_S32 _MI_IPU_IOCTL_CreateCHN(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_CreateCHN((MI_IPU_Model_Info_t *)ptr, env->pstClient->pid);
}

static MI_S32 _MI_IPU_IOCTL_DestroyCHN(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_DestroyCHN((MI_IPU_CHN *)ptr, env->pstClient->pid);
}

static MI_S32 _MI_IPU_IOCTL_Invoke(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_Invoke((MI_IPU_InOutTensorVector_t *)ptr, FALSE, env->pstClient->pid);
}

static MI_S32 _MI_IPU_IOCTL_SetLibVer(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_SetLibVer((MI_IPU_LibVer_t *)ptr);
}

static MI_S32 _MI_IPU_IOCTL_RecoverDevStat(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_U32 u32DevId = *(MI_U32 *)ptr;

    return MI_IPU_IMPL_RecoverDevStat(u32DevId);
}

static MI_S32 _MI_IPU_IOCTL_CheckImgEfuse(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_U32 u32ImgEfuse = *(MI_U32 *)ptr;

    return MI_IPU_IMPL_CheckImgEfuse(u32ImgEfuse);
}

static MI_S32 _MI_IPU_IOCTL_CancelInvoke(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32 s32Ret;

    MI_IPU_TASK_EnableGlobalResetProtect();
    s32Ret = MI_IPU_IMPL_CancelInvoke((MI_IPU_CancelInvokeParam_t *)ptr);
    MI_IPU_TASK_DisableGlobalResetProtect();
    return s32Ret;
}

static MI_S32 _MI_IPU_IOCTL_SyncInterProcessRes(MI_DEVICE_Context_t *env, void *ptr)
{
    return MI_IPU_IMPL_SyncInterProcessRes((MI_IPU_SyncInterProcessRes_t *)ptr);
}

void *MI_IPU_GetInternalApis(void);

extern IPU_DevInfo_t         g_astDevInfo[IPU_CORE_NUM];
extern MI_IPU_drv_struct_t *gp_stDrvStruct;
extern int                  g_preemptASAI;

static MI_S32 _MI_IPU_IOCTL_TestAiisp(MI_DEVICE_Context_t *env, void *ptr)
{
    MI_S32                    s32Ret;
    int                       reset     = 0;
    MI_IPU_TestAiispInfo_t *  pstTest   = ptr;
    MI_U32                    u32PipeId = 0;
    MI_U32                    u32DevId  = 0;
    static MI_BOOL            s_bFirstFrame = TRUE;
    MI_IPU_TestAiispParam_t * pstParam  = &pstTest->stParam;
    e_AccessRegMethod         eMethod;

    s32Ret = MI_IPU_IMPL_GetCmdqService();
    if (s32Ret)
    {
        CamOsPrintf("fail to get cmdq status\n");
        return s32Ret;
    }

    if (s_bFirstFrame)
    {
        Hal_Ipu_ForceFirstFrame(TRUE);
    }

    ((MI_IPU_Aiisp_Callback_t *)MI_IPU_GetInternalApis())
        ->invoke_cmdq(pstTest->u32ChnId, &pstTest->stTensor, 1, u32PipeId, 0, NULL, _gpstDev->pPrivate);
    s_bFirstFrame = FALSE;

    ((MI_IPU_Aiisp_Callback_t *)MI_IPU_GetInternalApis())->wait_done(_gpstDev->pPrivate);

    if (Hal_Get_IpuRegMethod(u32DevId) == E_ACCESS_REG_BY_CMDQ || g_preemptASAI)
    {
        Hal_Ipu_KickOffCmdq();
    }
    else
    {
        CamOsPrintf("[%d], Hal_Get_IpuRegMethod(%u)=%d\n", 519, u32DevId, Hal_Get_IpuRegMethod(u32DevId));
    }

    if (pstParam->u32Cancel)
    {
        CamOsMsSleep(pstParam->u32CancelInterval);
        if (_gpstDev->ipu_core_ctrl[0]->inst_dma_trig_stop & 1)
        {
            ((MI_IPU_Aiisp_Callback_t *)MI_IPU_GetInternalApis())->reset();
            reset = 1;
        }
        else
        {
            CamOsPrintf("ipu isn't triggered, give up cancel task\n");
        }
    }

    s32Ret = CamOsTsemTimedDown(&gp_stDrvStruct->stAiispTestSem, 3000);

    if (g_astDevInfo[u32DevId].stDevInfo.ipu_log_param.u32IpuLogEnable && g_astDevInfo[u32DevId].stDevInfo.ipu_log_param.addr_param[u32DevId].size)
    {
        MI_IPU_TASK_LockRegWriteMethod(u32DevId);
        eMethod = Hal_Get_IpuRegMethod(u32DevId);
        Hal_Setup_IpuRegMethod(u32DevId, E_ACCESS_REG_BY_BIT_FIELD);
        if (Hal_Ipu_GetLogBufferFullStatus(u32DevId))
        {
            CamOsPrintf("ERROR: IPU log buffer is full, please enlarge IPU log size\n");
        }
        Hal_Setup_IpuRegMethod(u32DevId, eMethod);
        Hal_Ipu_LogStop(u32DevId, IPU_SINGLECORE_MODE, &g_astDevInfo[u32DevId].stDevInfo.ipu_log_param);
        MI_IPU_TASK_StopIpuLog(u32DevId);
        MI_IPU_TASK_UnlockRegWriteMethod(u32DevId);
    }

    if (!s32Ret)
    {
        if (reset)
        {
            return E_IPU_ERR_INVOKE_CANCELED;
        }
        MI_IPU_TASK_GetRuntimeInfo(u32DevId, &pstParam->stRuntimeInfo);
        return 0;
    }

    return E_IPU_ERR_FAILED;
}

static MI_DEVICE_IoctlWrapper_t g_stIoctlTable[] = {
    [0]  = {_MI_IPU_IOCTL_GetChannelId, sizeof(MI_IPU_CHN)},
    [1]  = {_MI_IPU_IOCTL_PutChannelId, sizeof(MI_IPU_CHN)},
    [3]  = {_MI_IPU_IOCTL_CreateDev, sizeof(MI_IPU_DevParam_t)},
    [4]  = {_MI_IPU_IOCTL_DestroyDev, sizeof(MI_IPU_DestroyParam_t)},
    [5]  = {_MI_IPU_IOCTL_ResetDev, sizeof(MI_U32)},
    [6]  = {_MI_IPU_IOCTL_CreateCHN, sizeof(MI_IPU_Model_Info_t)},
    [7]  = {_MI_IPU_IOCTL_DestroyCHN, sizeof(MI_IPU_CHN)},
    [8]  = {_MI_IPU_IOCTL_Invoke, sizeof(MI_IPU_InOutTensorVector_t)},
    [9]  = {_MI_IPU_IOCTL_SetLibVer, sizeof(MI_IPU_LibVer_t)},
    [12] = {_MI_IPU_IOCTL_RecoverDevStat, sizeof(MI_U32)},
    [13] = {_MI_IPU_IOCTL_CheckImgEfuse, sizeof(MI_U32)},
    [14] = {_MI_IPU_IOCTL_CancelInvoke, sizeof(MI_IPU_CancelInvokeParam_t)},
    [15] = {_MI_IPU_IOCTL_SyncInterProcessRes, sizeof(MI_IPU_SyncInterProcessRes_t)},
    [16] = {_MI_IPU_IOCTL_TestAiisp, sizeof(MI_IPU_TestAiispInfo_t)},
};

static void _MI_IPU_IOCTL_Insmod(const char *name)
{
    IPU_Task_Struct_t *  pastTaskStruct[IPU_CORE_NUM];
    MI_IPU_drv_struct_t *pstDrvStruct;

    MI_IPU_IMPL_Init(&g_pstIpuDev, pastTaskStruct, &pstDrvStruct);
    if (MI_IPU_IRQ_Init(g_pstIpuDev, pastTaskStruct, pstDrvStruct))
    {
        CamOsPrintf("module [%s] has no interrupt, models can not run\n", name);
    }
    CamOsPrintf("module [%s] init\n", name);
}

static void _MI_IPU_IOCTL_Rmmod(const char *name)
{
    MI_IPU_IRQ_Deinit(g_pstIpuDev);
    MI_IPU_IMPL_Deinit(&g_pstIpuDev);
    CamOsPrintf("module [%s] deinit\n", name);
}

static void _MI_IPU_IOCTL_ProcessInit(MI_COMMON_Client_t *client)
{
    MI_IPU_IMPL_TrackThreadInit(client->pid);
    CamOsPrintf("client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
}

static void _MI_IPU_IOCTL_ProcessExit(MI_COMMON_Client_t *client)
{
    MI_IPU_IMPL_TrackThreadExit(client->pid);
    CamOsPrintf("client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
}

MI_MODULE_IOCTL_DEFINE(ipu, E_MI_MODULE_ID_IPU, mi_ipuApiCallRwsem, g_stIoctlTable, _MI_IPU_IOCTL_ProcessInit, _MI_IPU_IOCTL_ProcessExit, _MI_IPU_IOCTL_Insmod,
                       _MI_IPU_IOCTL_Rmmod, NULL, NULL, NULL, NULL);
