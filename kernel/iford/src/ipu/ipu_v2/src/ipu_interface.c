#include "common/mi_common_modparam.h"
#include <linux/module.h>

#include "MsTypes.h"
#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "drv_clock.h"
#include "mi_common_datatype.h"
#include "mi_ipu_datatype.h"
#include "mi_sys_datatype.h"
#include "internal/kernel/mi_print.h"
#include "../../include/hal_ipu_private.h"
#include "../../include/hal_ipu_public.h"
#include "../../include/ipu_interface.h"
#include "../../include/ipu_task.h"
#include "sys/mi_sys_internal.h"
#include "../../mi_ipu_log.h"

#define IPU_CANCEL_BY_APP   1

#define IPU_DRV_VERSION "v1.0.0"

#define IPU_CORE_NUM      1
#define IPU_VAR_GROUP_NUM 4
#define IPU_BATCH_MAX     10
#define IPU_TENSOR_MAX    60
#define IPU_TASK_MAX      1024
#define IPU_TASK_DEPTH    3
#define IPU_TASK_DEPTH_RT 2
#define IPU_DEFAULT_FREQ  600
#define IPU_MAX_FREQ      800
#define IPU_TIME_RANGE    1000

#define E_IPU_ERR_ILLEGAL_CHN      1
#define E_IPU_ERR_CHN_EXIST        2
#define E_IPU_ERR_CHN_NOT_EXIST    3
#define E_IPU_ERR_NO_MEMORY        4
#define E_IPU_ERR_INTER_PROCESS    5
#define E_IPU_ERR_TENSOR_ADDR      6
#define E_IPU_ERR_INVALID_TENSOR   12
#define E_IPU_ERR_MAP_FAILED       13
#define E_IPU_ERR_DEV_NOT_LOCKED   21
#define E_IPU_ERR_BOOT_PARAM       28
#define E_IPU_ERR_SHUTDOWN_PARAM   29
#define E_IPU_ERR_COPY_FROM_USER   25
#define E_IPU_ERR_SUSPENDED        32
#define E_IPU_ERR_RESET_OFF        36
#define E_IPU_ERR_TASK_CNT         37
#define E_IPU_ERR_BATCH_TYPE_NUM   38
#define E_IPU_ERR_NO_RESET_IPU     42
#define E_IPU_ERR_MODEL_ADDR       44
#define E_IPU_ERR_VARIABLE_ADDR    45
#define E_IPU_ERR_NOT_SHARED       59

MI_BOOL         IS_PRINT_MATCH_ipu(int level, const char *file, const char *func);
CamProcEntry_t *MI_DEVICE_GetSelfDir_ipu(void);
void            MI_IPU_IMPL_FreqInfo(void);

static MI_IPU_drv_struct stDrvStruct;

int freqExpe;
int perfMonitor;

static MI_S32           _s32InvokeCnt;
static CamOsSpinlock_t  _stSpinLockForInvokeCnt;
static int              _strStatus;

static MI_S32 _MI_IPU_Track_Get_CHN(MI_IPU_CHN channel, pid_t tgid);
static MI_S32 _MI_IPU_Track_Put_CHN(MI_IPU_CHN channel, pid_t tgid);
static void   MI_IPU_PllInit(void);
static void   MI_IPU_PllDeInit(void);

static MI_S32 _MI_IPU_IncreaseInvokeCnt(void)
{
    MI_S32 s32Ret = -1;

    CamOsSpinLock(&_stSpinLockForInvokeCnt);
    if (!_strStatus)
    {
        _s32InvokeCnt++;
        s32Ret = 0;
    }
    CamOsSpinUnlock(&_stSpinLockForInvokeCnt);
    return s32Ret;
}

static void _MI_IPU_DecreaseInvokeCnt(void)
{
    CamOsSpinLock(&_stSpinLockForInvokeCnt);
    _s32InvokeCnt--;
    CamOsSpinUnlock(&_stSpinLockForInvokeCnt);
}

static MI_S32 _MI_IPU_SuspendCheck(void)
{
    MI_S32 s32Ret = -1;

    CamOsSpinLock(&_stSpinLockForInvokeCnt);
    if (!_s32InvokeCnt)
    {
        _strStatus = 1;
        s32Ret     = 0;
    }
    CamOsSpinUnlock(&_stSpinLockForInvokeCnt);
    return s32Ret;
}

MI_S32 MI_IPU_IMPL_DeviceLock(pid_t tgid)
{
    CamOsTsemDown(&stDrvStruct.stDeviceLock.stDeviceTsem);
    stDrvStruct.stDeviceLock.pid = CamOsThreadGetPID();
    return 0;
}

MI_S32 MI_IPU_IMPL_DeviceUnlock(void)
{
    stDrvStruct.stDeviceLock.pid = 0;
    CamOsTsemUp(&stDrvStruct.stDeviceLock.stDeviceTsem);
    return 0;
}

MI_S32 MI_IPU_IMPL_DeviceAliveStatus(MI_U32 *pu32IpuAliveStatus)
{
    *pu32IpuAliveStatus = stDrvStruct.u32IpuAliveStatus;
    return 0;
}

static MI_S32 MI_IPU_IMPL_CreateDeviceRecord(MI_IPU_RecLockedIpu_t *pstLockedIpu)
{
    MI_U32         u32LockedIpu = pstLockedIpu->u32LockedIpu;
    MI_IPU_Task_t *task;
    int            i;

    CamOsMutexLock(&stDrvStruct.stDeviceThread.stThreadMutex);
    CAM_OS_LIST_FOR_EACH_ENTRY(task, &stDrvStruct.stDeviceThread.stThreadListHead, entry)
    {
        if (task->tgid == pstLockedIpu->pid)
        {
            for (i = 0; i < IPU_CORE_NUM; i++)
            {
                if (u32LockedIpu & (1 << i))
                    task->astVariableRef[pstLockedIpu->u32VariableGroup].as32VariableRefCnt[i]++;
            }
            break;
        }
    }
    CamOsMutexUnlock(&stDrvStruct.stDeviceThread.stThreadMutex);

    if (&task->entry == &stDrvStruct.stDeviceThread.stThreadListHead)
        CamOsPrintf("Error: didn't find task%d when lock ipu\n", pstLockedIpu->pid);

    return 0;
}

static MI_S32 MI_IPU_IMPL_DestroyDeviceRecord(MI_IPU_RecUnlockedIpu_t *pstUnlockedIpu)
{
    MI_IPU_Task_t *task;
    MI_BOOL        bFailed = FALSE;

    CamOsMutexLock(&stDrvStruct.stDeviceThread.stThreadMutex);
    CAM_OS_LIST_FOR_EACH_ENTRY(task, &stDrvStruct.stDeviceThread.stThreadListHead, entry)
    {
        if (task->tgid == pstUnlockedIpu->pid)
        {
            if (task->astVariableRef[pstUnlockedIpu->u32VariableGroup].as32VariableRefCnt[0] > 0)
                task->astVariableRef[pstUnlockedIpu->u32VariableGroup].as32VariableRefCnt[0]--;
            else
                bFailed = TRUE;
            break;
        }
    }
    CamOsMutexUnlock(&stDrvStruct.stDeviceThread.stThreadMutex);

    if (&task->entry == &stDrvStruct.stDeviceThread.stThreadListHead)
    {
        CamOsPrintf("Error: didn't find task%d when unlock ipu\n", pstUnlockedIpu->pid);
        return -1;
    }

    return bFailed ? -1 : 0;
}

static void dla_poweron(void)
{
    Hal_Ipu_MtcmosPowerOn((unsigned long)stDrvStruct.pChipTopSpace);
}

static void dla_poweroff(void)
{
    Hal_Ipu_MtcmosPowerOff((unsigned long)stDrvStruct.pChipTopSpace);
}

MI_S32 MI_IPU_IMPL_GetChannelId(MI_IPU_CHN *ptChnId, pid_t tgid)
{
    u32 tgid_00;
    MI_BOOL *pMVar1;
    MI_IPU_CHN channel;

    *ptChnId = 0x100;
    channel = 0;
    CamOsMutexLock(&stDrvStruct.stChnIdMutex);
    pMVar1 = stDrvStruct.baChnBeUsed;
    do
    {
        if (*pMVar1 == 0)
        {
            stDrvStruct.baChnBeUsed[channel] = 1;
            *ptChnId = channel;
            tgid_00 = CamOsThreadGetPID();
            _MI_IPU_Track_Get_CHN(channel,tgid_00);
            break;
        }
        channel = channel + 1;
        pMVar1 = pMVar1 + 1;
    } while (channel != 0x30);
    CamOsMutexUnlock(&stDrvStruct.stChnIdMutex);
    return 0;
}

MI_S32 MI_IPU_IMPL_PutChannelId(MI_IPU_CHN *ptChnId, pid_t tgid)
{
    MI_S32 MVar1;
    u32 tgid_00;
    MI_IPU_CHN channel;

    if (*ptChnId < 0x30)
    {
        CamOsMutexLock(&stDrvStruct.stChnIdMutex);
        if (stDrvStruct.baChnBeUsed[*ptChnId] == 0)
        {
            CamOsMutexUnlock(&stDrvStruct.stChnIdMutex);
            CamOsPrintf("channel%u is not exist\n",*ptChnId);
            MVar1 = 3;
        }
        else
        {
            MVar1 = 0;
            stDrvStruct.baChnBeUsed[*ptChnId] = 0;
            channel = *ptChnId;
            tgid_00 = CamOsThreadGetPID();
            _MI_IPU_Track_Put_CHN(channel,tgid_00);
            CamOsMutexUnlock(&stDrvStruct.stChnIdMutex);
        }
    }
    else
        MVar1 = 1;
    return MVar1;
}

MI_S32 MI_IPU_IMPL_GetFwInfo(MI_IPU_Fw_Info_t *pstFwInfo)
{
    u32 uVar1;
    MI_U32 MVar2;
    u32 uVar3;

    uVar3 = *(u32 *)((char *)&stDrvStruct.stFwInfo + 12);
    MVar2 = stDrvStruct.stFwInfo.u32FwSize;
    uVar1 = *(u32 *)((char *)&stDrvStruct.stFwInfo.u64IpuLfwPhyAddr + 4);
    *(u32 *)&pstFwInfo->u64IpuLfwPhyAddr = (u32)stDrvStruct.stFwInfo.u64IpuLfwPhyAddr;
    *(u32 *)((int)&pstFwInfo->u64IpuLfwPhyAddr + 4) = uVar1;
    pstFwInfo->u32FwSize = MVar2;
    *(u32 *)((u8 *)pstFwInfo + 0xc) = uVar3;
    return 0;
}

MI_S32 MI_IPU_IMPL_SetFwInfo(MI_IPU_Fw_Info_t *pstFwInfo)
{
    stDrvStruct.stFwInfo.u64IpuLfwPhyAddr = pstFwInfo->u64IpuLfwPhyAddr;
    stDrvStruct.stFwInfo.u32FwSize = pstFwInfo->u32FwSize;
    *(u32 *)((char *)&stDrvStruct.stFwInfo + 12) = *(u32 *)((u8 *)pstFwInfo + 0xc);
    return 0;
}

MI_S32 MI_IPU_IMPL_CreateDev(MI_IPU_DevParam_t *pstDevParam, pid_t tgid)
{
    MI_S32 MVar1;
    MI_IPU_InitParam_t stInitParam;
    MI_IPU_RecLockedIpu_t stLockedIpu;

    MI_IPU_DevInUse_Lock(E_DevInUse_Chn);
    MI_IPU_DevInUse_Lock(E_DevInUse_Invoke);
    MI_IPU_DevInUse_Lock(E_DevInUse_Debug);
    MI_IPU_DevInUse_Lock(E_DevInUse_ProcessErr);
    MI_IPU_DevInUse_Lock(E_DevInUse_CancelTask);
    if (stDrvStruct.u32IpuAliveStatus == 0)
    {
        dla_poweron();
        MI_IPU_PllInit();
        CamOsMemset(stDrvStruct.baChnBeUsed,0,0x30);
        CamOsMemset(&stDrvStruct.stIpuLibVer,0,0x20);
        CamOsMemset(stDrvStruct.lfw_ver,0,0x10);
        CamOsMemset(&stDrvStruct.stDevInfo,0,0x70);
        stDrvStruct.stDevInfo.abResumeTask[0] = 0;
    }
    if ((int)(pstDevParam->u32BootArg << 0x1f) < 0)
    {
        stInitParam.u32VariableGroup = pstDevParam->u32VariableGroup;
        stInitParam.u32MaxVariableBufSize = pstDevParam->u32VariableSize;
        MVar1 = MI_IPU_Create_Dev(0,&stInitParam,3,2);
        if (MVar1 != 0)
        {
            MI_IPU_DevInUse_Unlock(E_DevInUse_Chn);
            MI_IPU_DevInUse_Unlock(E_DevInUse_Invoke);
            MI_IPU_DevInUse_Unlock(E_DevInUse_Debug);
            MI_IPU_DevInUse_Unlock(E_DevInUse_ProcessErr);
            MI_IPU_DevInUse_Unlock(E_DevInUse_CancelTask);
            return MVar1;
        }
    }
    MI_IPU_DevInUse_Unlock(E_DevInUse_Chn);
    MI_IPU_DevInUse_Unlock(E_DevInUse_Invoke);
    MI_IPU_DevInUse_Unlock(E_DevInUse_Debug);
    MI_IPU_DevInUse_Unlock(E_DevInUse_ProcessErr);
    MI_IPU_DevInUse_Unlock(E_DevInUse_CancelTask);
    stLockedIpu.pid = CamOsThreadGetPID();
    stLockedIpu.u32LockedIpu = pstDevParam->u32BootArg;
    stLockedIpu.u32VariableGroup = pstDevParam->u32VariableGroup;
    MI_IPU_IMPL_CreateDeviceRecord(&stLockedIpu);
    return 0;
}

MI_S32 MI_IPU_IMPL_DestroyDev(MI_IPU_DestroyParam_t *pstDestroyParam, pid_t tgid)
{
    MI_U32 MVar1;
    MI_U32 MVar2;
    MI_S32 MVar3;
    MI_IPU_RecUnlockedIpu_t stUnlockedIpu;

    MVar2 = pstDestroyParam->u32Ipu;
    MI_IPU_DevInUse_Lock(E_DevInUse_Chn);
    MI_IPU_DevInUse_Lock(E_DevInUse_Invoke);
    MI_IPU_DevInUse_Lock(E_DevInUse_Debug);
    MI_IPU_DevInUse_Lock(E_DevInUse_ProcessErr);
    MI_IPU_DevInUse_Lock(E_DevInUse_CancelTask);
    MVar1 = stDrvStruct.u32IpuAliveStatus;
    if ((int)(MVar2 << 0x1f) < 0)
    {
        stUnlockedIpu.pid = CamOsThreadGetPID();
        stUnlockedIpu.u32UnlockedIpu = 1;
        stUnlockedIpu.u32VariableGroup = pstDestroyParam->u32VariableGroup;
        MVar3 = MI_IPU_IMPL_DestroyDeviceRecord(&stUnlockedIpu);
        if (MVar3 == 0)
        {
            MI_IPU_Destroy_Dev(0,pstDestroyParam->u32VariableGroup,E_DestroyDev_Shutdown);
            MVar3 = 0;
            goto LAB_60001988;
        }
    }
    MVar3 = 0x15;
LAB_60001988:
    if ((stDrvStruct.u32IpuAliveStatus == 0) && (MVar1 != 0))
    {
        stDrvStruct.bIpuTopInit = 0;
        stDrvStruct.bIpuSchedPolicyInit = 0;
        stDrvStruct.bIpuHwSemInit = 0;
        MI_IPU_Shutdown_SysTop();
        MI_IPU_PllDeInit();
        dla_poweroff();
    }
    MI_IPU_DevInUse_Unlock(E_DevInUse_Chn);
    MI_IPU_DevInUse_Unlock(E_DevInUse_Invoke);
    MI_IPU_DevInUse_Unlock(E_DevInUse_Debug);
    MI_IPU_DevInUse_Unlock(E_DevInUse_ProcessErr);
    MI_IPU_DevInUse_Unlock(E_DevInUse_CancelTask);
    return MVar3;
}

MI_S32 MI_IPU_IMPL_ResetDev(MI_U32 u32ResetIpu)
{
    MI_S32 MVar1;

    if (stDrvStruct.u32AutoReset == 0)
    {
        MVar1 = 0x24;
        CamOsPrintf("IPU reset function is off\n");
    }
    else if (u32ResetIpu == 0)
    {
        MVar1 = 0x2a;
        CamOsPrintf("no reset ipu\n");
    }
    else
    {
        MI_IPU_DevInUse_Lock(E_DevInUse_Chn);
        MI_IPU_DevInUse_Lock(E_DevInUse_Invoke);
        MI_IPU_DevInUse_Lock(E_DevInUse_Debug);
        MI_IPU_DevInUse_Lock(E_DevInUse_ProcessErr);
        MI_IPU_DevInUse_Lock(E_DevInUse_CancelTask);
        MVar1 = MI_IPU_Reset_Dev(u32ResetIpu);
        if (MVar1 != 0)
            CamOsPrintf("fail to reset ipu:0x%x\n",u32ResetIpu);
        MI_IPU_DevInUse_Unlock(E_DevInUse_Chn);
        MI_IPU_DevInUse_Unlock(E_DevInUse_Invoke);
        MI_IPU_DevInUse_Unlock(E_DevInUse_Debug);
        MI_IPU_DevInUse_Unlock(E_DevInUse_ProcessErr);
        MI_IPU_DevInUse_Unlock(E_DevInUse_CancelTask);
    }
    return MVar1;
}

MI_S32 MI_IPU_IMPL_RecoverDevStat(MI_U32 u32ResetIpu)
{
    MI_S32 MVar1;

    if (stDrvStruct.u32AutoReset == 0)
    {
        MVar1 = 0x24;
        CamOsPrintf("IPU recover function is off\n");
    }
    else if (u32ResetIpu == 0)
    {
        MVar1 = 0x2a;
        CamOsPrintf("no recover ipu\n");
    }
    else
    {
        MI_IPU_DevInUse_Lock(E_DevInUse_Chn);
        MI_IPU_DevInUse_Lock(E_DevInUse_Invoke);
        MI_IPU_DevInUse_Lock(E_DevInUse_Debug);
        MI_IPU_DevInUse_Lock(E_DevInUse_ProcessErr);
        MI_IPU_DevInUse_Lock(E_DevInUse_CancelTask);
        MVar1 = MI_IPU_Recover_DevStat(u32ResetIpu);
        if (MVar1 != 0)
            CamOsPrintf("fail to recover ipu queue status:0x%x\n",u32ResetIpu);
        MI_IPU_DevInUse_Unlock(E_DevInUse_Chn);
        MI_IPU_DevInUse_Unlock(E_DevInUse_Invoke);
        MI_IPU_DevInUse_Unlock(E_DevInUse_Debug);
        MI_IPU_DevInUse_Unlock(E_DevInUse_ProcessErr);
        MI_IPU_DevInUse_Unlock(E_DevInUse_CancelTask);
    }
    return MVar1;
}

MI_S32 MI_IPU_IMPL_CheckImgEfuse(MI_U32 u32ImgEfuse)
{
    return 0;
}

static int _MI_IPU_ThreadDestroyDevice(MI_IPU_Task_t *task)
{
    MI_U32 MVar1;
    int v0;
    MI_IPU_VariableRef_t *pMVar2;
    MI_U32 u32VariableGroup;
    MI_IPU_drv_struct *pMVar3;

    pMVar3 = &stDrvStruct;
    MI_IPU_DevInUse_Lock(E_DevInUse_Chn);
    MI_IPU_DevInUse_Lock(E_DevInUse_Invoke);
    MI_IPU_DevInUse_Lock(E_DevInUse_Debug);
    MI_IPU_DevInUse_Lock(E_DevInUse_ProcessErr);
    MI_IPU_DevInUse_Lock(E_DevInUse_CancelTask);
    MVar1 = stDrvStruct.u32IpuAliveStatus;
    u32VariableGroup = 0;
    pMVar2 = task->astVariableRef;
    do
    {
        v0 = pMVar3->stDevInfo.astVariableGroupInfo[0].as32VariableRefCnt[0];
        if (v0 < pMVar2->as32VariableRefCnt[0])
            CamOsPrintf("Error: reference count is wrong: %d %d\n",v0,pMVar2->as32VariableRefCnt[0]);
        while (0 < pMVar2->as32VariableRefCnt[0])
        {
            pMVar2->as32VariableRefCnt[0] = pMVar2->as32VariableRefCnt[0] + -1;
            MI_IPU_Destroy_Dev(0,u32VariableGroup,E_DestroyDev_Shutdown);
        }
        u32VariableGroup = u32VariableGroup + 1;
        pMVar3 = (MI_IPU_drv_struct *)(pMVar3->pastCHN + 1);
        pMVar2 = pMVar2 + 1;
    } while (u32VariableGroup != 4);
    if ((stDrvStruct.u32IpuAliveStatus == 0) && (MVar1 != 0))
    {
        stDrvStruct.bIpuSchedPolicyInit = 0;
        stDrvStruct.bIpuHwSemInit = 0;
        stDrvStruct.bIpuTopInit = 0;
        MI_IPU_Shutdown_SysTop();
        MI_IPU_PllDeInit();
        dla_poweroff();
    }
    MI_IPU_DevInUse_Unlock(E_DevInUse_Chn);
    MI_IPU_DevInUse_Unlock(E_DevInUse_Invoke);
    MI_IPU_DevInUse_Unlock(E_DevInUse_Debug);
    MI_IPU_DevInUse_Unlock(E_DevInUse_ProcessErr);
    MI_IPU_DevInUse_Unlock(E_DevInUse_CancelTask);
    return 0;
}

static MI_S32 _MI_IPU_CreateChannelCheck(MI_U32 u32ChnId)
{
    MI_S32 MVar1;

    if (u32ChnId < 0x30)
    {
        MVar1 = 0;
        if (stDrvStruct.pastCHN[u32ChnId] != NULL)
        {
            CamOsPrintf("error: channel%u exists\n",u32ChnId);
            MVar1 = 2;
        }
    }
    else
    {
        CamOsPrintf("channel%u exceed max channel limit:%d\n",u32ChnId,0x30);
        MVar1 = 1;
    }
    return MVar1;
}

static MI_S32 _MI_IPU_CheckChannel(MI_U32 u32ChnId)
{
    if (u32ChnId >= MI_IPU_MAX_CHN)
    {
        CamOsPrintf("channel%u exceed max channel limit:%d\n", u32ChnId, MI_IPU_MAX_CHN);
        return E_IPU_ERR_ILLEGAL_CHN;
    }

    if (!stDrvStruct.pastCHN[u32ChnId])
    {
        CamOsPrintf("channel%u is not exist\n", u32ChnId);
        return E_IPU_ERR_CHN_NOT_EXIST;
    }

    return 0;
}

static MI_S32 _MI_IPU_SyncInterProcessChn(MI_IPU_SyncInterProcessRes_t *pstSyncRes)
{
    MI_S32 MVar1;
    void *p0;

    CamOsRwsemDownRead(stDrvStruct.astChnResRWsem + pstSyncRes->u32ChnId);
    MVar1 = _MI_IPU_CheckChannel(pstSyncRes->u32ChnId);
    if ((MVar1 == 0) && (stDrvStruct.pastCHN[pstSyncRes->u32ChnId]->pstCHNShare != NULL))
    {
        p0 = g_mi_sys_internal_apis.mi_sys_Vmap(pstSyncRes->u64PhyAddr,0xa5a8,1);
        if (p0 == NULL)
        {
            MVar1 = 0xd;
            CamOsPrintf("Error: mapping interprocess channel temp buffer on rtos\n");
        }
        else
        {
            CamOsMemcpy(p0,stDrvStruct.pastCHN[pstSyncRes->u32ChnId]->pstCHNShare,0xa5a8);
            g_mi_sys_internal_apis.mi_sys_VFlushInvCache(p0,0xa5a8);
            g_mi_sys_internal_apis.mi_sys_UnVmap(p0);
        }
    }
    CamOsRwsemUpRead(stDrvStruct.astChnResRWsem + pstSyncRes->u32ChnId);
    return MVar1;
}

static MI_S32 _MI_IPU_SyncInterProcessTensors(MI_IPU_SyncInterProcessRes_t *pstSyncRes)
{
    MI_U32 u32ChnId = pstSyncRes->u32ChnId;
    MI_IPU_CHN_Share_t *pstShare;
    MI_U32 u32Size;
    void *pVir;
    int s32Ret = 0;
    MI_S32 eRet;

    CamOsRwsemDownRead(stDrvStruct.astChnResRWsem + u32ChnId);
    eRet = _MI_IPU_CheckChannel(u32ChnId);
    if (eRet != 0)
        goto exit;

    pstShare = stDrvStruct.pastCHN[u32ChnId]->pstCHNShare;
    if (pstShare == NULL)
    {
        eRet = 0x3b;
        goto exit;
    }

    if (pstSyncRes->eResType == E_InterProcess_InputTensors || pstSyncRes->eResType == E_InterProcess_OutputTensors)
    {
        if (!pstShare->getInputTensors || !pstShare->putInputTensors || !pstShare->getOutputTensors || !pstShare->putOutputTensors)
        {
            eRet = 0x3b;
            goto exit;
        }
        u32Size = sizeof(MI_IPU_TensorVector_t);
        pVir = g_mi_sys_internal_apis.mi_sys_Vmap(pstSyncRes->u64PhyAddr, u32Size, 1);
        if (pVir == NULL)
        {
            CamOsPrintf("Error: mapping interprocess tensors temp buffer on rtos\n");
            eRet = 0xd;
            goto exit;
        }
        if (pstSyncRes->eResType == E_InterProcess_InputTensors)
        {
            if (pstSyncRes->eOpType == E_InterProcess_GetTensors)
                s32Ret = pstShare->getInputTensors(u32ChnId, pVir);
            else if (pstSyncRes->eOpType == E_InterProcess_PutTensors)
                s32Ret = pstShare->putInputTensors(u32ChnId, pVir);
        }
        else
        {
            if (pstSyncRes->eOpType == E_InterProcess_GetTensors)
                s32Ret = pstShare->getOutputTensors(u32ChnId, pVir);
            else if (pstSyncRes->eOpType == E_InterProcess_PutTensors)
                s32Ret = pstShare->putOutputTensors(u32ChnId, pVir);
        }
    }
    else
    {
        if (!pstShare->getInputTensors2 || !pstShare->putInputTensors2 || !pstShare->getOutputTensors2 || !pstShare->putOutputTensors2)
        {
            eRet = 0x3b;
            goto exit;
        }
        u32Size = sizeof(MI_IPU_BatchInvokeParam_t);
        pVir = g_mi_sys_internal_apis.mi_sys_Vmap(pstSyncRes->u64PhyAddr, u32Size, 1);
        if (pVir == NULL)
        {
            CamOsPrintf("Error: mapping interprocess batch tensors temp buffer on rtos\n");
            eRet = 0xd;
            goto exit;
        }
        if (pstSyncRes->eResType == E_InterProcess_InputTensors2)
        {
            if (pstSyncRes->eOpType == E_InterProcess_GetTensors)
                s32Ret = pstShare->getInputTensors2(u32ChnId, pVir);
            else if (pstSyncRes->eOpType == E_InterProcess_PutTensors)
                s32Ret = pstShare->putInputTensors2(u32ChnId, pVir);
        }
        else if (pstSyncRes->eResType == E_InterProcess_OutputTensors2)
        {
            if (pstSyncRes->eOpType == E_InterProcess_GetTensors)
                s32Ret = pstShare->getOutputTensors2(u32ChnId, pVir);
            else if (pstSyncRes->eOpType == E_InterProcess_PutTensors)
                s32Ret = pstShare->putOutputTensors2(u32ChnId, pVir);
        }
    }

    if (s32Ret == 0)
        g_mi_sys_internal_apis.mi_sys_VFlushInvCache(pVir, u32Size);
    else
        eRet = 5;
    g_mi_sys_internal_apis.mi_sys_UnVmap(pVir);

exit:
    CamOsRwsemUpRead(stDrvStruct.astChnResRWsem + u32ChnId);
    return eRet;
}

MI_S32 MI_IPU_IMPL_SyncInterProcessRes(MI_IPU_SyncInterProcessRes_t *pstSyncRes)
{
    MI_S32 MVar1;

    if (pstSyncRes->eResType == E_InterProcess_ChnId)
    {
        MVar1 = _MI_IPU_SyncInterProcessChn(pstSyncRes);
        return MVar1;
    }
    if ((pstSyncRes->eResType - E_InterProcess_InputTensors < 4) && (pstSyncRes->eOpType < 2))
    {
        MVar1 = _MI_IPU_SyncInterProcessTensors(pstSyncRes);
        return MVar1;
    }
    return 1;
}

MI_S32 MI_IPU_IMPL_CreateCHN(MI_IPU_Model_Info_t *pstInfo, pid_t tgid)
{
    u8 bVar1;
    MI_S32 MVar2;
    MI_IPU_Drv_CHN_t *p0;
    uint32_t *puVar3;
    void *pvVar4;
    u32 uVar5;
    uint32_t uVar6;
    u32 u32ChnId;
    uint32_t *puVar7;
    u32 uVar8;

    bVar1 = pstInfo->u8ChnId;
    u32ChnId = (u32)bVar1;
    MVar2 = _MI_IPU_CreateChannelCheck(u32ChnId);
    if (MVar2 == 0)
    {
        p0 = CamOsMemCalloc(1,0x6e0);
        if (p0 == NULL)
        {
            CamOsPrintf("fail to allocate memory for channel %u: out of memory\n",u32ChnId);
            MVar2 = 4;
        }
        else
        {
            p0->stModelInfo.u8ChnId = pstInfo->u8ChnId;
            p0->stModelInfo.u8IpuAffinity = pstInfo->u8IpuAffinity;
            p0->stModelInfo.u8HeavyTask = pstInfo->u8HeavyTask;
            p0->stModelInfo.u32ModelPhyAddr = pstInfo->u32ModelPhyAddr;
            p0->stModelInfo.u32ModelSize = pstInfo->u32ModelSize;
            p0->stModelInfo.u32IpuFwPhyAddrExt = pstInfo->u32IpuFwPhyAddrExt;
            p0->stModelInfo.u32IpuFwSize = pstInfo->u32IpuFwSize;
            uVar5 = pstInfo->u32SwdispDataPhyAddr;
            p0->stModelInfo.u32SwdispDataPhyAddr = uVar5;
            uVar6 = pstInfo->u32SwdispDataSize;
            p0->stModelInfo.u8Valid = 1;
            p0->stModelInfo.u32SwdispDataSize = uVar6;
            puVar3 = pstInfo->au32OfflineCmdAddr;
            puVar7 = p0->stModelInfo.au32OfflineCmdAddr;
            for (uVar8 = 0; uVar8 < pstInfo->u32TotalBatchTypes; uVar8 = uVar8 + 1)
            {
                *puVar7 = *puVar3;
                puVar7[10] = puVar3[10];
                puVar7[0x18] = puVar3[0x18];
                puVar7[0x22] = puVar3[0x22];
                puVar3 = puVar3 + 1;
                puVar7 = puVar7 + 1;
            }
            p0->u32NonStackSize = pstInfo->u32NonStackSize;
            p0->u32NonStackAlign = pstInfo->u32NonStackAlign;
            p0->u32StackSize = pstInfo->u32StackSize;
            if (pstInfo->pstCHNShare == NULL)
            {
                p0->pstCHNShare = NULL;
            }
            else
            {
                p0->s32SharedOwnerTgid = tgid;
                p0->pstCHNShare = NULL;
            }
            if (uVar6 != 0)
            {
                uVar8 = uVar5 & 0xfffff00;
                pvVar4 = g_mi_sys_internal_apis.mi_sys_Vmap ((((u64)(u32)(uVar5 >> 0x1c) << 32) | (u32)(uVar8 * 0x10)), uVar6 + uVar5 * 0x10 + uVar8 * -0x10,0);
                p0->stSwdispMem.stSwdispData.pVirtAddrAlign = pvVar4;
                if (pvVar4 == NULL)
                {
                    CamOsMemRelease(p0);
                    CamOsPrintf("Error: fail to map swdisp address\n");
                    return 0xd;
                }
                p0->stSwdispMem.stSwdispData.pVirtAddr = (void *)((int)pvVar4 + uVar5 * 0x10 + uVar8 * -0x10);
            }
            if (perfMonitor != 0)
            {
                p0->stTimeConsume.u64Total = 0;
                p0->stTimeConsume.u32Cnt = 0;
                p0->stTimeConsume.u64Avg = 0;
                p0->stTimeConsume.u64Min = 0;
                p0->stTimeConsume.u64Max = 0;
                CamOsSpinInit(&p0->stTimeConsume.stSpinlock);
                CamOsTsemDown(&stDrvStruct.stChnTsem);
            }
            stDrvStruct.pastCHN[u32ChnId] = p0;
            if (perfMonitor != 0)
                CamOsTsemUp(&stDrvStruct.stChnTsem);
            g_mi_sys_internal_apis.mi_sys_EnableChannel(stDrvStruct.ipuSysDrvHandle,(u16)bVar1);
        }
    }
    return MVar2;
}

MI_S32 MI_IPU_IMPL_DestroyCHN(MI_IPU_CHN *pu32ChnId, pid_t tgid)
{
    MI_S32 MVar1;
    void *pvVar2;
    int iVar3;

    CamOsRwsemDownWrite(stDrvStruct.astChnResRWsem + *pu32ChnId);
    MVar1 = _MI_IPU_CheckChannel(*pu32ChnId);
    if (MVar1 == 0)
    {
        if (stDrvStruct.pastCHN[*pu32ChnId]->stModelInfo.u32SwdispDataSize != 0)
        {
            pvVar2 = stDrvStruct.pastCHN[*pu32ChnId]->stSwdispMem.stVarMem.pVirtAddrAlign;
            if (pvVar2 != NULL)
                g_mi_sys_internal_apis.mi_sys_UnVmap(pvVar2);
            iVar3 = 0;
            do
            {
                pvVar2 = *(void **)((int)(&stDrvStruct.pastCHN[*pu32ChnId]->stModelInfo + 1) + (iVar3 * 6 + 0x13) * 4);
                if (pvVar2 != NULL)
                    g_mi_sys_internal_apis.mi_sys_UnVmap(pvVar2);
                iVar3 = iVar3 + 1;
            } while (iVar3 != 0x3c);
            g_mi_sys_internal_apis.mi_sys_UnVmap (stDrvStruct.pastCHN[*pu32ChnId]->stSwdispMem.stSwdispData.pVirtAddrAlign);
        }
        if (perfMonitor != 0)
        {
            CamOsSpinDeinit(&stDrvStruct.pastCHN[*pu32ChnId]->stTimeConsume.stSpinlock);
            CamOsTsemDown(&stDrvStruct.stChnTsem);
        }
        CamOsMemRelease(stDrvStruct.pastCHN[*pu32ChnId]);
        stDrvStruct.pastCHN[*pu32ChnId] = NULL;
        if (perfMonitor != 0)
            CamOsTsemUp(&stDrvStruct.stChnTsem);
        CamOsRwsemUpWrite(stDrvStruct.astChnResRWsem + *pu32ChnId);
        g_mi_sys_internal_apis.mi_sys_DisableChannel(stDrvStruct.ipuSysDrvHandle,(MI_U16)*pu32ChnId);
    }
    else
        CamOsRwsemUpWrite(stDrvStruct.astChnResRWsem + *pu32ChnId);
    return MVar1;
}

static MI_S32 MI_IPU_ThreadDestroyCHN(MI_IPU_CHN u32ChnId)
{
    MI_S32 MVar1;
    void *pvVar2;
    int iVar3;

    MVar1 = _MI_IPU_CheckChannel(u32ChnId);
    if (MVar1 == 0)
    {
        if (stDrvStruct.pastCHN[u32ChnId]->stModelInfo.u32SwdispDataSize != 0)
        {
            pvVar2 = stDrvStruct.pastCHN[u32ChnId]->stSwdispMem.stVarMem.pVirtAddrAlign;
            if (pvVar2 != NULL)
                g_mi_sys_internal_apis.mi_sys_UnVmap(pvVar2);
            iVar3 = 0;
            do
            {
                pvVar2 = *(void **)((int)(&stDrvStruct.pastCHN[u32ChnId]->stModelInfo + 1) + (iVar3 * 6 + 0x13) * 4);
                if (pvVar2 != NULL)
                    g_mi_sys_internal_apis.mi_sys_UnVmap(pvVar2);
                iVar3 = iVar3 + 1;
            } while (iVar3 != 0x3c);
            g_mi_sys_internal_apis.mi_sys_UnVmap (stDrvStruct.pastCHN[u32ChnId]->stSwdispMem.stSwdispData.pVirtAddrAlign);
        }
        if (perfMonitor != 0)
        {
            CamOsSpinDeinit(&stDrvStruct.pastCHN[u32ChnId]->stTimeConsume.stSpinlock);
            CamOsTsemDown(&stDrvStruct.stChnTsem);
        }
        CamOsMemRelease(stDrvStruct.pastCHN[u32ChnId]);
        stDrvStruct.pastCHN[u32ChnId] = NULL;
        if (perfMonitor != 0)
            CamOsTsemUp(&stDrvStruct.stChnTsem);
        g_mi_sys_internal_apis.mi_sys_DisableChannel(stDrvStruct.ipuSysDrvHandle,(MI_U16)u32ChnId);
    }
    else if (MVar1 != 3)
        return MVar1;
    CamOsMutexLock(&stDrvStruct.stChnIdMutex);
    if (stDrvStruct.baChnBeUsed[u32ChnId] == 0)
    {
        MVar1 = 3;
        CamOsMutexUnlock(&stDrvStruct.stChnIdMutex);
        CamOsPrintf("channel id%u is not exist\n",u32ChnId);
    }
    else
    {
        MVar1 = 0;
        stDrvStruct.baChnBeUsed[u32ChnId] = 0;
        CamOsMutexUnlock(&stDrvStruct.stChnIdMutex);
    }
    return MVar1;
}

/* The counts come from the program: a task has room for IPU_TENSOR_MAX tensors, and the tasks share one array */
static MI_BOOL _MI_IPU_CheckTensorCounts(const MI_IPU_InOutTensorVector_t *pstVector)
{
    MI_U32 u32Tasks = pstVector->u32TaskCnt;
    MI_U32 u32Left  = pstVector->u32TotalInputTensors + pstVector->u32TotalOutputTensors;
    MI_U32 i;

    if (u32Tasks > 0xffffffff / sizeof(MI_IPU_Invoke_t) || pstVector->u32TotalInputTensors > 0xfffffff
        || pstVector->u32TotalOutputTensors > 0xfffffff || u32Left > 0xffffffff / sizeof(MI_IPU_TensorInternal_t))
        return FALSE;
    for (i = 0; i < IPU_BATCH_MAX && u32Tasks; i++)
    {
        MI_U32 u32In    = pstVector->au32InputTensorCnt[i];
        MI_U32 u32Out   = pstVector->au32OutputTensorCnt[i];
        MI_U32 u32Group = pstVector->au32BatchGroup[i] < u32Tasks ? pstVector->au32BatchGroup[i] : u32Tasks;

        if (!u32Group)
            continue;
        if (u32In > IPU_TENSOR_MAX || u32Out > IPU_TENSOR_MAX - u32In)
            return FALSE;
        if (u32In + u32Out && u32Group > u32Left / (u32In + u32Out))
            return FALSE;
        u32Left -= u32Group * (u32In + u32Out);
        u32Tasks -= u32Group;
    }
    return !u32Tasks;
}

MI_S32 MI_IPU_IMPL_Invoke(MI_IPU_InOutTensorVector_t *pstVector)
{
    MI_BOOL MVar1;
    MI_S32 MVar2;
    MI_IPU_Invoke_t *pInvokeGrp;
    u32 uVar3;
    MI_IPU_Invoke_t stInvoke;
    MI_IPU_InOutTensorVector_t stVector;

    MVar2 = _MI_IPU_CheckChannel(pstVector->u32Chn);
    if (MVar2 == 0)
    {
        MVar2 = _MI_IPU_IncreaseInvokeCnt();
        if (MVar2 == 0)
        {
            if (pstVector->u32TaskCnt == 0)
            {
                CamOsPrintf("Error: invalid task count: %u\n",0);
                MVar2 = 0x25;
                _MI_IPU_DecreaseInvokeCnt();
            }
            else if (!_MI_IPU_CheckTensorCounts(pstVector))
            {
                CamOsPrintf("Error: invalid tensor count, tasks: %u\n",pstVector->u32TaskCnt);
                MVar2 = E_IPU_ERR_INVALID_TENSOR;
                _MI_IPU_DecreaseInvokeCnt();
            }
            else if ((pstVector->u32VariableSize == 0) || (MVar1 = g_mi_sys_internal_apis.mi_sys_PhyAddrIsInMmaHeapRange ((((u64)(u32)(pstVector->u32VariableAddr >> 0x1c) << 32) | (u32)(pstVector->u32VariableAddr << 4)), pstVector->u32VariableSize), MVar1 != 0))
            {
                if (pstVector->u32TaskCnt == 1)
                {
                    pInvokeGrp = &stInvoke;
                }
                else
                {
                    pInvokeGrp = CamOsMemCalloc(1,pstVector->u32TaskCnt * 0xa0);
                    if (pInvokeGrp == NULL)
                    {
                        CamOsPrintf("Error: out of memory, count: %u\n",pstVector->u32TaskCnt);
                        _MI_IPU_DecreaseInvokeCnt();
                        return 4;
                    }
                }
                memcpy(&stVector,pstVector,0x118);
                uVar3 = (stVector.u32TotalInputTensors + stVector.u32TotalOutputTensors) * 8;
                stVector.pstArrayTensors = CamOsMemAlloc(uVar3);
                if (stVector.pstArrayTensors == NULL)
                {
                    MVar2 = 4;
                    CamOsPrintf("Error: out of memory when allocate tensor array\n");
                }
                else
                {
                    uVar3 = CamOsCopyFromUpperLayer(stVector.pstArrayTensors,pstVector->pstArrayTensors,uVar3) ;
                    if (uVar3 == 0)
                    {
                        CamOsRwsemDownRead(stDrvStruct.astChnResRWsem + pstVector->u32Chn);
                        MVar2 = _MI_IPU_CheckChannel(pstVector->u32Chn);
                        if (MVar2 == 0)
                        {
                            MVar2 = MI_IPU_PostTask(&stVector,pInvokeGrp,stDrvStruct.pastCHN[pstVector->u32Chn]);
                            pstVector->u32ResetIpu = stVector.u32ResetIpu;
                            pstVector->stRuntimeInfo.u64BandWidth = stVector.stRuntimeInfo.u64BandWidth;
                            pstVector->stRuntimeInfo.u64IpuTime = stVector.stRuntimeInfo.u64IpuTime;
                            pstVector->stRuntimeInfo.u64BandWidthRead = stVector.stRuntimeInfo.u64BandWidthRead;
                            pstVector->stRuntimeInfo.u64BandWidthWrite = stVector.stRuntimeInfo.u64BandWidthWrite;
                            pstVector->stRuntimeInfo.au32Reserve[0] = stVector.stRuntimeInfo.au32Reserve[0];
                            pstVector->stRuntimeInfo.au32Reserve[1] = stVector.stRuntimeInfo.au32Reserve[1];
                            pstVector->stRuntimeInfo.au32Reserve[2] = stVector.stRuntimeInfo.au32Reserve[2];
                            pstVector->stRuntimeInfo.au32Reserve[3] = stVector.stRuntimeInfo.au32Reserve[3];
                            pstVector->stRuntimeInfo.au32Reserve[4] = stVector.stRuntimeInfo.au32Reserve[4];
                            pstVector->stRuntimeInfo.au32Reserve[5] = stVector.stRuntimeInfo.au32Reserve[5];
                            pstVector->stRuntimeInfo.au32Reserve[6] = stVector.stRuntimeInfo.au32Reserve[6];
                            pstVector->stRuntimeInfo.au32Reserve[7] = stVector.stRuntimeInfo.au32Reserve[7];
                        }
                        CamOsRwsemUpRead(stDrvStruct.astChnResRWsem + pstVector->u32Chn);
                    }
                    else
                    {
                        MVar2 = 0x19;
                        CamOsPrintf("Error: fail to copy data from user to kernel\n");
                    }
                    CamOsMemRelease(stVector.pstArrayTensors);
                }
                if (1 < pstVector->u32TaskCnt)
                    CamOsMemRelease(pInvokeGrp);
                _MI_IPU_DecreaseInvokeCnt();
            }
            else
            {
                MVar2 = 0x2d;
                CamOsPrintf("Error: invalid variable physical address or size: %llx, %u\n", (((u64)(u32)(pstVector->u32VariableAddr >> 0x1c) << 32) | (u32)(pstVector->u32VariableAddr << 4)), pstVector->u32VariableSize);
                _MI_IPU_DecreaseInvokeCnt();
            }
        }
        else
        {
            MVar2 = 0x20;
            CamOsPrintf("ERR:In suspend status, please check suspend resume flow!\n");
        }
    }
    return MVar2;
}

MI_S32 MI_IPU_IMPL_SetLibVer(MI_IPU_LibVer_t *pstLibVer)
{
    CamOsMemcpy(&stDrvStruct.stIpuLibVer, pstLibVer, sizeof(MI_IPU_LibVer_t));
    return 0;
}

MI_S32 MI_IPU_IMPL_CancelInvoke(MI_IPU_CancelInvokeParam_t *pstCancelParam)
{
    MI_S32 MVar1;

    MVar1 = _MI_IPU_IncreaseInvokeCnt();
    if (MVar1 == 0)
    {
        MVar1 = MI_IPU_CancelTask(pstCancelParam);
        _MI_IPU_DecreaseInvokeCnt();
    }
    else
    {
        MVar1 = 0x20;
        CamOsPrintf("ERR:In suspend status, please check suspend resume flow!\n");
    }
    return MVar1;
}

static MI_S32 _MI_IPU_Suspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u32PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    MI_U32 MVar1;
    MI_S32 MVar2;

    MVar1 = _MI_IPU_SuspendCheck();
    if (MVar1 == 0)
    {
        CamOsPrintf("\0017Suspend IPU start\n");
        if (stDrvStruct.u32IpuAliveStatus != 0)
        {
            MI_IPU_RestoreDevPower(1,1);
            MI_IPU_Suspend_Dev(0);
            stDrvStruct.stPowerManage.u32Online = stDrvStruct.stPowerManage.u32Online & 0xfffffffe;
            *(u32 *)((char *)&stDrvStruct + 404) = MVar1;
            stDrvStruct.u32ReleaseDla = MVar1;
            MI_IPU_Shutdown_SysTop();
            MI_IPU_PllDeInit();
            dla_poweroff();
        }
        CamOsPrintf("\0017Suspend IPU end\n");
        MVar2 = 0;
    }
    else
    {
        MVar2 = -1;
        CamOsPrintf( "Can not suspend IPU due to existing ipu invoke task running, please check suspend flow!\n" );
    }
    return MVar2;
}

static MI_S32 _MI_IPU_Resume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u32PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    if (_strStatus == 0)
    {
        CamOsPrintf("IPU was not suspend, no need to resume\n");
    }
    else
    {
        CamOsPrintf("\0017Resume IPU start\n");
        if (stDrvStruct.u32IpuAliveStatus != 0)
        {
            MI_IPU_PllInit();
            MI_IPU_Resume_Dev(0);
            stDrvStruct.stPowerManage.u32Online = stDrvStruct.stPowerManage.u32Online | 1;
            MI_IPU_SaveDevPower(1,1);
        }
        CamOsPrintf("\0017Resume IPU end\n");
        _strStatus = 0;
    }
    return 0;
}

static int mi_ipu_register(void)
{
    void * (*p_Var1)(mi_sys_ModuleDevInfo_t *, void *, void *, CamProcEntry_t *);
    mi_sys_ModuleDevInfo_t *p0;
    CamProcEntry_t *pCVar2;

    if (stDrvStruct.ipuSysDrvHandle == (MI_SYS_DRV_HANDLE)0x0)
    {
        p0 = CamOsMemAlloc(0x3a8);
        if (p0 == NULL)
        {
            DBG_ERR(1150, "fail to alloc mem\n");
            return MI_ERR_SYS_NOMEM;
        }
        CamOsMemset(p0,0,0x3a8);
        p0->u16DevChnNum = 0x30;
        p0->u8DevPassNum = 1;
        p0->u8DevOutputPortNum = 1;
        p0->eModuleId = E_MI_MODULE_ID_IPU;
        p0->u8DevId = 0;
        p0->u8DevInputPortNum = 1;
        p0->astDevPassOps[0].OnSuspend = _MI_IPU_Suspend;
        p0->astDevPassOps[0].OnResume = _MI_IPU_Resume;
        p0->astDevPassOps[0].u64PmTimeoutLatencyNS = 0;
        p_Var1 = g_mi_sys_internal_apis.mi_sys_RegisterDev;
        pCVar2 = MI_DEVICE_GetSelfDir_ipu();
        stDrvStruct.ipuSysDrvHandle = (*p_Var1)(p0,NULL,&stDrvStruct.stProcFsCallback,pCVar2);
        if (stDrvStruct.ipuSysDrvHandle == (MI_SYS_DRV_HANDLE)0x0)
        {
            CamOsPrintf("mi_ipu: mi_sys_RegisterDev error.\n");
            CamOsMemRelease(p0);
            return -1;
        }
        CamOsMemRelease(p0);
    }
    return 0;
}

static int mi_ipu_unregister(void)
{
    if (stDrvStruct.ipuSysDrvHandle)
    {
        g_mi_sys_internal_apis.mi_sys_UnRegisterDev(stDrvStruct.ipuSysDrvHandle);
        stDrvStruct.ipuSysDrvHandle = NULL;
    }
    return 0;
}

static int __MI_IPU_GetPllClk(MI_IPU_Pll_t *pstPll)
{
    int iVar1;
    void *p1;

    iVar1 = MI_IPU_GetPllClk((void **)pstPll,0);
    if (((iVar1 == 0) && (iVar1 = MI_IPU_GetPllClk(&pstPll->pClkIpu,1), iVar1 == 0)) && (iVar1 = MI_IPU_GetPllClk(&pstPll->pClkIpuff,2), iVar1 == 0))
    {
        p1 = sstar_clk_get_parent_by_index(pstPll->pClkIpuff,1);
        sstar_clk_set_parent(pstPll->pClkIpuff,p1);
        pstPll->u32EnableCcf = 1;
    }
    return iVar1;
}

static int _MI_IPU_GetPllClk(void)
{
    int iVar1;

    iVar1 = __MI_IPU_GetPllClk(&stDrvStruct.stPll);
    return iVar1;
}

static IPU_FreqTable_t stIpuFreqTable[4] = {
    {.high = 46, .mid = 20, .low = 123, .outDiv = 16, .postDiv = 1, .freq_mhz = 600},
    {.high = 55, .mid = 75, .low = 198, .outDiv = 16, .postDiv = 1, .freq_mhz = 500},
    {.high = 69, .mid = 30, .low = 184, .outDiv = 16, .postDiv = 1, .freq_mhz = 400},
    {.high = 46, .mid = 20, .low = 123, .postDiv = 7, .freq_mhz = 300},
};

#define IPU_FREQ_NUM (sizeof(stIpuFreqTable) / sizeof(stIpuFreqTable[0]))

static int _MI_IPU_Scaling_Freq(unsigned int freq_mhz, MI_BOOL bForce, MI_BOOL bOnlyStore)
{
    char *p0;
    IPU_FreqTable_t *pIVar1;
    int iVar2;

    if ((stDrvStruct.stFreqInfo.ipu_max_safe_freq < freq_mhz) && (freqExpe == 0))
    {
        p0 = "invalid frequency: %uMHz\n";
    }
    else
    {
        pIVar1 = stIpuFreqTable;
        iVar2 = 0;
        do
        {
            if (pIVar1->freq_mhz == freq_mhz)
            {
                CamOsTsemDown((void **)&stDrvStruct.stFreqInfo);
                if (((bForce != 0) || (stDrvStruct.stFreqInfo.ipu_cur_freq != freq_mhz)) && (stDrvStruct.stFreqInfo.ipu_cur_freq = freq_mhz, bOnlyStore == 0))
                {
                    if (stDrvStruct.stPll.u32EnableCcf == 0)
                    {
                        Hal_Ipu_ScalingFreq(stDrvStruct.pChipTopSpace,stIpuFreqTable + iVar2);
                    }
                    else
                        sstar_clk_set_rate(stDrvStruct.stPll.pIpuPll,freq_mhz * 1000000);
                }
                CamOsTsemUp((void **)&stDrvStruct.stFreqInfo);
                return 0;
            }
            iVar2 = iVar2 + 1;
            pIVar1 = pIVar1 + 1;
        } while (iVar2 != 4);
        p0 = "do not support scaling to %uMHz, miss table\n";
    }
    CamOsPrintf(p0,freq_mhz);
    return -1;
}

static int MI_IPU_Scaling_Freq(unsigned int freq_mhz)
{
    _MI_IPU_Scaling_Freq(freq_mhz, FALSE, !stDrvStruct.u32IpuAliveStatus);
    return 0;
}

static void _MI_IPU_EnablePllByCcf(MI_IPU_Pll_t *pstPll)
{
    sstar_clk_prepare_enable(pstPll->pIpuPll);
    sstar_clk_prepare_enable(pstPll->pClkIpu);
    sstar_clk_prepare_enable(pstPll->pClkIpuff);
    pstPll->u32InitSetting = (u32)*(volatile u16 *)((int)stDrvStruct.pChipTopSpace + 0x207140);
}

static void _MI_IPU_DisablePllByCcf(MI_IPU_Pll_t *pstPll)
{
    *(volatile short *)((int)stDrvStruct.pChipTopSpace + 0x207140) = (short)pstPll->u32InitSetting;
    sstar_clk_disable_unprepare(pstPll->pIpuPll);
    sstar_clk_disable_unprepare(pstPll->pClkIpu);
    sstar_clk_disable_unprepare(pstPll->pClkIpuff);
}

static void MI_IPU_PllInit(void)
{
    _MI_IPU_Scaling_Freq(stDrvStruct.stFreqInfo.ipu_cur_freq,1,0);
    if (stDrvStruct.stPll.u32EnableCcf == 0)
    {
        Hal_Ipu_PowerOnPll(stDrvStruct.pChipTopSpace);
    }
    else
        _MI_IPU_EnablePllByCcf(&stDrvStruct.stPll);
    CamOsUsSleep(10);
}

static void MI_IPU_PllDeInit(void)
{
    if ((stDrvStruct.stPll.u32EnableCcf != 0) && (sstar_clk_set_rate(stDrvStruct.stPll.pIpuPll,0), stDrvStruct.stPll.u32EnableCcf != 0))
    {
        _MI_IPU_DisablePllByCcf(&stDrvStruct.stPll);
        return;
    }
    Hal_Ipu_PowerOffPll(stDrvStruct.pChipTopSpace);
}

static void _MI_IPU_Update_ChnTimeConsumeRange(MI_U32 u32Range)
{
    if (stDrvStruct.u32ChnTimeConsumeRange != u32Range)
        stDrvStruct.u32ChnTimeConsumeRange = u32Range;
}

static int serial_mode_show(CamProcSeqFile_t *buf)
{
    CamProcSeqPrintf(buf, "%s\n", stDrvStruct.u32SerialMode ? "on" : "off");
    return 0;
}

static int serial_mode_store(const char *buf, int n)
{
    u32 uVar1;
    int iVar2;

    uVar1 = CamOsStrlen("on");
    iVar2 = CamOsStrncmp(buf,"on",uVar1);
    if (iVar2 == 0)
    {
        stDrvStruct.u32SerialMode = 1;
    }
    else
    {
        uVar1 = CamOsStrlen("off");
        iVar2 = CamOsStrncmp(buf,"off",uVar1);
        if (iVar2 != 0)
            return -0x16;
        stDrvStruct.u32SerialMode = 0;
    }
    MI_IPU_Update_SerialMode(stDrvStruct.u32SerialMode);
    return n;
}

static int auto_reset_show(CamProcSeqFile_t *buf)
{
    CamProcSeqPrintf(buf, "%s\n", stDrvStruct.u32AutoReset ? "on" : "off");
    return 0;
}

static int auto_reset_store(const char *buf, int n)
{
    u32 uVar1;
    int iVar2;

    uVar1 = CamOsStrlen("on");
    iVar2 = CamOsStrncmp(buf,"on",uVar1);
    if (iVar2 == 0)
    {
        stDrvStruct.u32AutoReset = 1;
    }
    else
    {
        uVar1 = CamOsStrlen("off");
        iVar2 = CamOsStrncmp(buf,"off",uVar1);
        if (iVar2 == 0)
        {
            stDrvStruct.u32AutoReset = 0;
        }
        else
            n = -0x16;
    }
    return n;
}

static int ipu_log_show(CamProcSeqFile_t *buf)
{
    ipu_log_param *pstLog = &stDrvStruct.ipu_log_param;
    char           temp[512];

    if (pstLog->u32IpuLogEnable)
    {
        CamOsSprintf(temp,
                     "[ipu%u] ctrl addr=%llx total_size=%u used_size=%u corectrl addr=%llx total_size=%u used_size=%u ctrl=%x "
                     "cctrl=%x\n",
                     0, (MI_U64)pstLog->addr_param[0].addr << 0x5, pstLog->addr_param[0].size << 0x5, pstLog->addr_param[0].used_size,
                     (MI_U64)pstLog->corectrl_log_param[0].addr << 0x5, pstLog->corectrl_log_param[0].size << 0x5,
                     pstLog->corectrl_log_param[0].used_size, pstLog->ipu_ctrl_crc_cfg, pstLog->ipu_cctrl_crc_cfg);
    }
    else
    {
        CamOsSprintf(temp, "ipu log is off\nusage: ctrl_size=0x800000 corectrl_size=0x800000 ctrl=0xffffff corectrl=0x1fff\n");
    }

    CamProcSeqPrintf(buf, "%s", temp);
    return 0;
}

static int ipu_log_store(const char *buf, int n)
{
    char *pcVar1;
    MI_BOOL bVar2;
    MI_BOOL bVar3;
    MI_BOOL bVar4;
    u32 uVar5;
    char *pcVar6;
    MI_S32 MVar7;
    int iVar8;
    MI_U32 MVar9;
    MI_U32 v1;
    uint32_t uVar10;
    int iVar11;
    uint32_t local_84;
    MI_PHY u64MiuAddr;
    char cmd[64];

    uVar10 = 0;
    MVar9 = 0xffffffff;
    v1 = 0xffffffff;
    iVar11 = 0;
    local_84 = 0;
    bVar3 = 0;
    bVar4 = 0;
LAB_6000138c:
    do
    {
        do
        {
            if ((buf[iVar11] == 0) || (n <= iVar11))
            {
                if ((v1 == 0xffffffff) || (stDrvStruct.ipu_log_param.addr_param[0].size == v1))
                {
                    if (MVar9 != 0xffffffff)
                    {
                        bVar2 = 0;
                        goto LAB_600015bc;
                    }
                LAB_600015ca:
                    bVar2 = 0;
                }
                else
                {
                    if (stDrvStruct.ipu_log_param.addr_param[0].addr != 0)
                    {
                        g_mi_sys_internal_apis.mi_sys_MMA_Free ((((u64)(u32)(stDrvStruct.ipu_log_param.addr_param[0].addr >> 0x1b) << 32) | (u32)(stDrvStruct.ipu_log_param.addr_param[0].addr << 5)));
                        stDrvStruct.ipu_log_param.addr_param[0].addr = 0;
                        stDrvStruct.ipu_log_param.addr_param[0].size = 0;
                    }
                    if (v1 != 0)
                    {
                        CamOsSprintf(cmd,"ipu_log_%d",0);
                        MVar7 = g_mi_sys_internal_apis.mi_sys_MMA_Alloc (NULL,(MI_U8 *)cmd,v1,&u64MiuAddr);
                        if (MVar7 != 0)
                            goto LAB_600014ca;
                        stDrvStruct.ipu_log_param.addr_param[0].size = (int)v1 >> 5;
                        stDrvStruct.ipu_log_param.addr_param[0].addr = (u32)u64MiuAddr >> 5 | *(u32 *)((char *)&u64MiuAddr + 4) << 0x1b;
                    }
                    if (MVar9 != 0xffffffff)
                    {
                        bVar2 = 1;
                    LAB_600015bc:
                        if (stDrvStruct.ipu_log_param.corectrl_log_param[0].size == MVar9)
                        {
                            if (!bVar2)
                                goto LAB_600015ca;
                        }
                        else
                        {
                            if (stDrvStruct.ipu_log_param.corectrl_log_param[0].addr != 0)
                            {
                                g_mi_sys_internal_apis.mi_sys_MMA_Free ((((u64)(u32)(stDrvStruct.ipu_log_param.corectrl_log_param[0].addr >> 0x1b) << 32) | (u32)(stDrvStruct.ipu_log_param.corectrl_log_param[0].addr << 5)));
                                stDrvStruct.ipu_log_param.corectrl_log_param[0].addr = 0;
                                stDrvStruct.ipu_log_param.corectrl_log_param[0].size = 0;
                            }
                            if (MVar9 != 0)
                            {
                                CamOsSprintf(cmd,"ipu_corectrl_log_%d",0);
                                MVar7 = g_mi_sys_internal_apis.mi_sys_MMA_Alloc (NULL,(MI_U8 *)cmd,MVar9,&u64MiuAddr);
                                v1 = MVar9;
                                if (MVar7 != 0)
                                {
                                LAB_600014ca:
                                    CamOsPrintf("fail to allocate memory for %s, size=%lu\n",cmd,v1);
                                    return n;
                                }
                                stDrvStruct.ipu_log_param.corectrl_log_param[0].size = (int)MVar9 >> 5;
                                stDrvStruct.ipu_log_param.corectrl_log_param[0].addr = (u32)u64MiuAddr >> 5 | *(u32 *)((char *)&u64MiuAddr + 4) << 0x1b;
                            }
                        }
                    }
                    if ((stDrvStruct.ipu_log_param.addr_param[0].size == 0) && (stDrvStruct.ipu_log_param.corectrl_log_param[0].size == 0))
                    {
                        stDrvStruct.ipu_log_param.u32IpuLogEnable = stDrvStruct.ipu_log_param.corectrl_log_param[0].size;
                        bVar2 = 1;
                    }
                    else
                    {
                        bVar2 = 1;
                        stDrvStruct.ipu_log_param.u32IpuLogEnable = 1;
                    }
                }
                if (bVar4)
                {
                    stDrvStruct.ipu_log_param.ipu_ctrl_crc_cfg = local_84;
                    if (!bVar3)
                        goto LAB_600015e4;
                }
                else if (!bVar3)
                {
                    if (!bVar2)
                        return n;
                    goto LAB_600015e4;
                }
                stDrvStruct.ipu_log_param.ipu_cctrl_crc_cfg = uVar10;
            LAB_600015e4:
                MI_IPU_Update_IpuLog_Param(&stDrvStruct.ipu_log_param);
                return n;
            }
            iVar8 = 0;
            pcVar6 = cmd;
            while ( 1 )
            {
                pcVar1 = (void *)(buf + iVar11);
                iVar11 = iVar11 + 1;
                if ((*pcVar1 == ' ') || (iVar8 == 0x3f))
                    break;
                iVar8 = iVar8 + 1;
                *pcVar6 = *pcVar1;
                pcVar6 = pcVar6 + 1;
            }
            cmd[iVar8] = 0;
        } while (cmd[0] == 0);
        uVar5 = CamOsStrlen("ctrl_size=");
        iVar8 = CamOsStrncmp(cmd,"ctrl_size=",uVar5);
        if (iVar8 != 0)
        {
            uVar5 = CamOsStrlen("corectrl_size=");
            iVar8 = CamOsStrncmp(cmd,"corectrl_size=",uVar5);
            if (iVar8 == 0)
            {
                iVar8 = CamOsStrlen("corectrl_size=");
                MVar9 = CamOsStrtol(cmd + iVar8,NULL,0);
                if ((int)MVar9 < 0)
                {
                    pcVar6 = "corectrl_size must be a positive number or 0: %s\n";
                    goto LAB_600013fc;
                }
                goto LAB_6000138c;
            }
            uVar5 = CamOsStrlen("ctrl=");
            iVar8 = CamOsStrncmp(cmd,"ctrl=",uVar5);
            if (iVar8 == 0)
            {
                iVar8 = CamOsStrlen("ctrl=");
                local_84 = CamOsStrtol(cmd + iVar8,NULL,0);
                if (-1 < (int)local_84)
                {
                    bVar4 = 1;
                    goto LAB_6000138c;
                }
            }
            else
            {
                uVar5 = CamOsStrlen("corectrl=");
                iVar8 = CamOsStrncmp(cmd,"corectrl=",uVar5);
                if (iVar8 != 0)
                {
                    CamOsPrintf("invaild argument: %s\n",cmd);
                    goto LAB_6000138c;
                }
                iVar8 = CamOsStrlen("corectrl=");
                uVar10 = CamOsStrtol(cmd + iVar8,NULL,0);
                if (-1 < (int)uVar10)
                {
                    bVar3 = 1;
                    goto LAB_6000138c;
                }
            }
            pcVar6 = "invalid argument: %s\n";
            goto LAB_600013fc;
        }
        iVar8 = CamOsStrlen("ctrl_size=");
        v1 = CamOsStrtol(cmd + iVar8,NULL,0);
        if ((int)v1 < 0)
        {
            pcVar6 = "ctrl_size must be a positive number or 0: %s\n";
        LAB_600013fc:
            CamOsPrintf(pcVar6,cmd);
            return -0x16;
        }
    } while ( 1 );
}

static int ipu_status_show(CamProcSeqFile_t *buf)
{
    char temp[256];

    CamOsSprintf(temp, "%llu", MI_IPU_Get_Util(0));
    CamProcSeqPrintf(buf, "%s", temp);
    return 0;
}

static int freq_show(CamProcSeqFile_t *buf)
{
    char temp[512];
    int  len;
    int  i;

    len = CamOsSprintf(temp, "current ipu clock frequency: %uMHz\navailable frequency:\n", stDrvStruct.stFreqInfo.ipu_cur_freq);
    for (i = 0; i < IPU_FREQ_NUM; i++)
    {
        if (stIpuFreqTable[i].freq_mhz <= stDrvStruct.stFreqInfo.ipu_max_safe_freq || freqExpe)
            len += CamOsSprintf(temp + len, "%uMHz\n", stIpuFreqTable[i].freq_mhz);
    }
    CamProcSeqPrintf(buf, "%s", temp);
    return 0;
}

static int freq_store(const char *buf, int n)
{
    u32 freq_mhz;
    int iVar1;

    freq_mhz = CamOsStrtoul(buf,NULL,0);
    if (freq_mhz != 0)
    {
        MI_IPU_DevInUse_Lock(E_DevInUse_Debug);
        iVar1 = _MI_IPU_Scaling_Freq(freq_mhz,0,stDrvStruct.u32IpuAliveStatus == 0);
        if (iVar1 == 0)
        {
            MI_IPU_DevInUse_Unlock(E_DevInUse_Debug);
            return n;
        }
        MI_IPU_DevInUse_Unlock(E_DevInUse_Debug);
    }
    return -0x16;
}

static int version_show(CamProcSeqFile_t *buf)
{
    int iVar1;
    int iVar2;
    char temp[256];

    iVar1 = 0;
    if (stDrvStruct.stIpuLibVer.lib_ver[0] != 0)
        iVar1 = CamOsSprintf(temp,"lib version: %s\n",stDrvStruct.stIpuLibVer.lib_ver);
    iVar2 = CamOsSprintf(temp + iVar1,"driver version: %s\n","v1.0.3");
    if (stDrvStruct.lfw_ver[0] != 0)
        CamOsSprintf(temp + iVar2 + iVar1,"firmware version: %s\n",stDrvStruct.lfw_ver);
    CamProcSeqPrintf(buf,"%s",temp);
    return 0;
}

static int debug_show(CamProcSeqFile_t *buf)
{
    CamProcSeqPrintf(buf, "%s\n", stDrvStruct.u32Debug ? "on" : "off");
    return 0;
}

static int debug_store(const char *buf, int n)
{
    u32 uVar1;
    int iVar2;

    uVar1 = CamOsStrlen("on");
    iVar2 = CamOsStrncmp(buf,"on",uVar1);
    if (iVar2 == 0)
    {
        stDrvStruct.u32Debug = 1;
    }
    else
    {
        uVar1 = CamOsStrlen("off");
        iVar2 = CamOsStrncmp(buf,"off",uVar1);
        if (iVar2 == 0)
        {
            stDrvStruct.u32Debug = 0;
        }
        else
            n = -0x16;
    }
    return n;
}

static int time_stat_show(CamProcSeqFile_t *buf)
{
    int iVar1;
    int iVar2;
    MI_IPU_Drv_CHN_t *pMVar3;
    MI_IPU_Drv_CHN_t **ppMVar4;
    int v0;
    char temp[512];

    if (perfMonitor == 0)
    {
        CamOsSprintf(temp, "time stat function is off, please add perfMonitor=1 to mi_ipu driver parameter to open this function\n" );
    }
    else
    {
        CamOsTsemDown(&stDrvStruct.stChnTsem);
        iVar1 = CamOsSprintf(temp, "you can \"echo interval > /sys/dla/time_stat\" to modify statistic interval, default is 1000, unit is millisecond\nEach channel time statistic(us):\n" );
        v0 = 0;
        ppMVar4 = stDrvStruct.pastCHN;
        do
        {
            pMVar3 = *ppMVar4;
            if (pMVar3 != NULL)
            {
                iVar2 = CamOsSprintf(temp + iVar1, "[channel%d] avg:%llu min: %llu max: %llu\n", v0, pMVar3->stTimeConsume.u64Avg, pMVar3->stTimeConsume.u64Min, pMVar3->stTimeConsume.u64Max);
                iVar1 = iVar1 + iVar2;
            }
            v0 = v0 + 1;
            ppMVar4 = ppMVar4 + 1;
        } while (v0 != 0x30);
        CamOsTsemUp(&stDrvStruct.stChnTsem);
    }
    CamProcSeqPrintf(buf,"%s",temp);
    return 0;
}

static int time_stat_store(const char *buf, int n)
{
    MI_U32 u32Range;

    if (perfMonitor)
    {
        u32Range = CamOsStrtoul(buf, NULL, 0);
        if (!u32Range)
            return -EINVAL;
        _MI_IPU_Update_ChnTimeConsumeRange(u32Range);
    }
    return n;
}

static int monitor_bus_clk_show(CamProcSeqFile_t *buf)
{
    CamProcSeqPrintf(buf, "%s\n", stDrvStruct.u32MonitorBusClkEn ? "on" : "off");
    return 0;
}

static int monitor_bus_clk_store(const char *buf, int n)
{
    u32 uVar1;
    int iVar2;

    uVar1 = CamOsStrlen("on");
    iVar2 = CamOsStrncmp(buf,"on",uVar1);
    if (iVar2 == 0)
    {
        stDrvStruct.u32MonitorBusClkEn = 1;
    }
    else
    {
        uVar1 = CamOsStrlen("off");
        iVar2 = CamOsStrncmp(buf,"off",uVar1);
        if (iVar2 == 0)
        {
            stDrvStruct.u32MonitorBusClkEn = 0;
        }
        else
            n = -0x16;
    }
    return n;
}

static MI_S32 _MI_IPU_Track_Get_CHN(MI_IPU_CHN channel, pid_t tgid)
{
    struct CamOsListHead_t *pNew;
    struct CamOsListHead_t *pCVar1;

    CamOsMutexLock(&stDrvStruct.stDeviceThread.stThreadMutex);
    pCVar1 = stDrvStruct.stDeviceThread.stThreadListHead.pNext;
    while ( 1 )
    {
        if (pCVar1 == &stDrvStruct.stDeviceThread.stThreadListHead)
        {
            CamOsMutexUnlock(&stDrvStruct.stDeviceThread.stThreadMutex);
            CamOsPrintf("no find matched task_list when get channel, pid=%d\n",tgid);
            return 1;
        }
        if (pCVar1[1].pNext == (struct CamOsListHead_t *)tgid)
            break;
        pCVar1 = pCVar1->pNext;
    }
    CamOsMutexUnlock(&stDrvStruct.stDeviceThread.stThreadMutex);
    pNew = CamOsMemAlloc(0xc);
    if (pNew == NULL)
    {
        CamOsPrintf("no enough memory to allocate channel_list\n");
        return 4;
    }
    pNew[1].pNext = (struct CamOsListHead_t *)channel;
    CamOsMutexLock((void **)&pCVar1[2].pPrev);
    CAM_OS_LIST_ADD_TAIL(pNew,(struct CamOsListHead_t *)&pCVar1[1].pPrev);
    CamOsMutexUnlock((void **)&pCVar1[2].pPrev);
    return 0;
}

static MI_S32 _MI_IPU_Track_Put_CHN(MI_IPU_CHN channel, pid_t tgid)
{
    char *p0;
    struct CamOsListHead_t *pCVar1;
    struct CamOsListHead_t *pEntry;
    struct CamOsListHead_t **p0_00;

    CamOsMutexLock(&stDrvStruct.stDeviceThread.stThreadMutex);
    pCVar1 = stDrvStruct.stDeviceThread.stThreadListHead.pNext;
    do
    {
        if (pCVar1 == &stDrvStruct.stDeviceThread.stThreadListHead)
        {
            CamOsMutexUnlock(&stDrvStruct.stDeviceThread.stThreadMutex);
            p0 = "no find matched task_list when put channel, pid=%d\n";
        LAB_60000638:
            CamOsPrintf(p0,tgid);
            return 1;
        }
        if (pCVar1[1].pNext == (struct CamOsListHead_t *)tgid)
        {
            p0_00 = &pCVar1[2].pPrev;
            CamOsMutexUnlock(&stDrvStruct.stDeviceThread.stThreadMutex);
            CamOsMutexLock((void **)p0_00);
            for (pEntry = pCVar1[1].pPrev; pEntry != (struct CamOsListHead_t *)&pCVar1[1].pPrev; pEntry = pEntry->pNext)
            {
                if (pEntry[1].pNext == (struct CamOsListHead_t *)channel)
                {
                    CAM_OS_LIST_DEL(pEntry);
                    CamOsMutexUnlock((void **)p0_00);
                    CamOsMemRelease(pEntry);
                    return 0;
                }
            }
            CamOsMutexUnlock((void **)p0_00);
            p0 = "no find matched chn_list in task(%d) list\n";
            goto LAB_60000638;
        }
        pCVar1 = pCVar1->pNext;
    } while ( 1 );
}

MI_S32 MI_IPU_TrackThreadInit(pid_t tgid)
{
    struct CamOsListHead_t *pNew;
    MI_S32 MVar1;

    pNew = CamOsMemCalloc(1,0x28);
    if (pNew == NULL)
    {
        MVar1 = 4;
        CamOsPrintf("no enough memory to allocate track_task\n");
    }
    else
    {
        pNew[1].pNext = (struct CamOsListHead_t *)tgid;
        CAM_OS_INIT_LIST_HEAD((struct CamOsListHead_t *)&pNew[1].pPrev);
        CamOsMutexInit((void **)&pNew[2].pPrev);
        MVar1 = 0;
    }
    CamOsMutexLock(&stDrvStruct.stDeviceThread.stThreadMutex);
    if (stDrvStruct.stDeviceThread.s32Threads == 0)
        mi_ipu_register();
    stDrvStruct.stDeviceThread.s32Threads = stDrvStruct.stDeviceThread.s32Threads + 1;
    if (pNew != NULL)
        CAM_OS_LIST_ADD_TAIL(pNew,&stDrvStruct.stDeviceThread.stThreadListHead);
    CamOsMutexUnlock(&stDrvStruct.stDeviceThread.stThreadMutex);
    return MVar1;
}

MI_S32 MI_IPU_TrackThreadExit(pid_t tgid)
{
    MI_IPU_Task_t *task;
    struct CamOsListHead_t *pEntry;
    struct CamOsListHead_t *pCVar1;

    CamOsMutexLock(&stDrvStruct.stDeviceThread.stThreadMutex);
    task = (MI_IPU_Task_t *)stDrvStruct.stDeviceThread.stThreadListHead.pNext;
    do
    {
        if (task == (MI_IPU_Task_t *)&stDrvStruct.stDeviceThread.stThreadListHead)
        {
            CamOsMutexUnlock(&stDrvStruct.stDeviceThread.stThreadMutex);
        LAB_60002024:
            CamOsMutexLock(&stDrvStruct.stDeviceThread.stThreadMutex);
            stDrvStruct.stDeviceThread.s32Threads = stDrvStruct.stDeviceThread.s32Threads + -1;
            if (stDrvStruct.stDeviceThread.s32Threads == 0)
                mi_ipu_unregister();
            if (stDrvStruct.stDeviceLock.pid == tgid)
                MI_IPU_IMPL_DeviceUnlock();
            MI_IPU_Track_SuspendQueue_Process(tgid);
            CamOsMutexUnlock(&stDrvStruct.stDeviceThread.stThreadMutex);
            return 0;
        }
        if (task->tgid == tgid)
        {
            CAM_OS_LIST_DEL(&task->entry);
            CamOsMutexUnlock(&stDrvStruct.stDeviceThread.stThreadMutex);
            pEntry = task->chn_list_head.pNext;
            pCVar1 = pEntry->pNext;
            while (pEntry != &task->chn_list_head)
            {
                CamOsPrintf("collect channel%u\'s resource\n",(u32)pEntry[1].pNext);
                MI_IPU_ThreadDestroyCHN((MI_IPU_CHN)pEntry[1].pNext);
                CAM_OS_LIST_DEL(pEntry);
                CamOsMemRelease(pEntry);
                pEntry = pCVar1;
                pCVar1 = pCVar1->pNext;
            }
            CamOsMutexDestroy(&task->chn_mutex);
            if (stDrvStruct.stDeviceLock.pid != tgid)
                MI_IPU_IMPL_DeviceLock(tgid);
            _MI_IPU_ThreadDestroyDevice(task);
            MI_IPU_IMPL_DeviceUnlock();
            CamOsMemRelease(task);
            goto LAB_60002024;
        }
        task = (MI_IPU_Task_t *)task->entry.pNext;
    } while ( 1 );
}

static int _MI_IPU_LinuxInit(void)
{
    MI_IPU_Common_Callback_t stCallback;

    stCallback.scaling_freq = MI_IPU_Scaling_Freq;
    return MI_IPU_LinuxInit(&stCallback);
}

static void _MI_IPU_ProcFsCallback_Init(void)
{
    MI_IPU_ProcFs_Callback_t *pstCallback = &stDrvStruct.stProcFsCallback;

    pstCallback->serial_mode_show      = serial_mode_show;
    pstCallback->serial_mode_store     = serial_mode_store;
    pstCallback->auto_reset_show       = auto_reset_show;
    pstCallback->auto_reset_store      = auto_reset_store;
    pstCallback->ipu_log_show          = ipu_log_show;
    pstCallback->ipu_log_store         = ipu_log_store;
    pstCallback->ipu_status_show       = ipu_status_show;
    pstCallback->ipu_status_store      = NULL;
    pstCallback->freq_show             = freq_show;
    pstCallback->freq_store            = freq_store;
    pstCallback->version_show          = version_show;
    pstCallback->version_store         = NULL;
    pstCallback->debug_show            = debug_show;
    pstCallback->debug_store           = debug_store;
    pstCallback->time_stat_show        = time_stat_show;
    pstCallback->time_stat_store       = time_stat_store;
    pstCallback->monitor_bus_clk_show  = monitor_bus_clk_show;
    pstCallback->monitor_bus_clk_store = monitor_bus_clk_store;
    g_mi_sys_internal_apis.mi_sys_Debug_InitMod(E_MI_MODULE_ID_IPU, pstCallback);
}

static void _MI_IPU_GetModParam(MI_IPU_ModParam_t *pstModParam)
{
    CamOsMemset(pstModParam,0,4);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_IPU","ipu_clk",2,pstModParam);
    if (pstModParam->u32Freq != 0)
        pstModParam->u32Freq = pstModParam->u32Freq / 1000000;
}

static void _MI_IPU_InitFreqSetting(int freq_mhz)
{
    u32 uVar1;
    IPU_FreqTable_t *pIVar2;
    int iVar3;

    stDrvStruct.stFreqInfo.ipu_cur_freq = 600;
    stDrvStruct.stFreqInfo.ipu_max_safe_freq = 600;
    uVar1 = stDrvStruct.stFreqInfo.ipu_cur_freq;
    if (freq_mhz != 0)
    {
        pIVar2 = stIpuFreqTable;
        iVar3 = 0;
        while (uVar1 = freq_mhz, pIVar2->freq_mhz != freq_mhz)
        {
            iVar3 = iVar3 + 1;
            pIVar2 = pIVar2 + 1;
            if (iVar3 == 4)
            {
                CamOsPrintf("[ipu] do not support scaling to %uMHz\n",freq_mhz);
                return;
            }
        }
    }
    stDrvStruct.stFreqInfo.ipu_cur_freq = uVar1;
}

MI_S32 MI_IPU_Init(ipu_dev_t **ppstIpuDev, IPU_Task_Struct_t **ppastTaskStruct, MI_IPU_drv_struct **ppstDrvStruct)
{
    void *p0;
    int iVar1;
    MI_IPU_ModParam_t stModParam;

    stModParam.u32Freq = (MI_U32)ppstIpuDev;
    CamOsMemset(&stDrvStruct,0,0x548);
    CamOsTsemInit((void **)&stDrvStruct.stDeviceLock,1);
    CamOsMutexInit(&stDrvStruct.stDeviceThread.stThreadMutex);
    CAM_OS_INIT_LIST_HEAD(&stDrvStruct.stDeviceThread.stThreadListHead);
    stDrvStruct.u32MonitorBusClkEn = 1;
    _MI_IPU_GetModParam(&stModParam);
    _MI_IPU_LinuxInit();
    _MI_IPU_ProcFsCallback_Init();
    *ppstDrvStruct = &stDrvStruct;
    MI_IPU_Mapping_Riu_ChipTop_IPU_Space(ppstIpuDev,ppastTaskStruct,&stDrvStruct);
    CamOsTsemInit((void **)&stDrvStruct.stFreqInfo,1);
    _MI_IPU_GetPllClk();
    _MI_IPU_InitFreqSetting(stModParam.u32Freq);
    iVar1 = 0;
    do
    {
        CAM_OS_INIT_LIST_HEAD((struct CamOsListHead_t *)((int)&stDrvStruct.st_task_rq.astTaskList[0].pNext + iVar1));
        iVar1 = iVar1 + 8;
    } while (iVar1 != 400);
    stDrvStruct.st_task_rq.s32MaxRunningCnt = 0;
    stDrvStruct.st_task_rq.pstFirstEntity = NULL;
    stDrvStruct.st_task_rq.s32FirstPrio = 0x28;
    CamOsSpinInit(&stDrvStruct.st_task_rq.stSpinlock);
    CamOsSpinInit(stDrvStruct.stIpuUtil.astSpinlock);
    if (perfMonitor != 0)
    {
        _MI_IPU_Update_ChnTimeConsumeRange(1000);
        CamOsTsemInit(&stDrvStruct.stChnTsem,1);
    }
    CamOsTsemInit(&stDrvStruct.stPowerManage.stTsem,1);
    CamOsTsemInit(&stDrvStruct.stSuspendQueueRecord.stTsem,1);
    CamOsSpinInit(&_stSpinLockForInvokeCnt);
    iVar1 = 0;
    MI_IPU_Init_GlobalVar();
    CamOsMutexInit(&stDrvStruct.stChnIdMutex);
    CamOsTsemInit((void **)&stDrvStruct.stCoreSem,0);
    CamOsTsemInit(stDrvStruct.stCoreSem.astTaskSem,0);
    do
    {
        p0 = (void *)((int)stDrvStruct.astChnResRWsem + iVar1);
        iVar1 = iVar1 + 4;
        CamOsRwsemInit(p0);
    } while (iVar1 != 0xc0);
    dla_poweroff();
    return 0;
}

MI_S32 MI_IPU_Deinit(ipu_dev_t **ppstIpuDev)
{
    void *p0;
    int iVar1;

    CamOsTsemDeinit((void **)&stDrvStruct.stDeviceLock);
    CamOsMutexDestroy(&stDrvStruct.stDeviceThread.stThreadMutex);
    MI_IPU_Unmap_ChipTop_IPU_Space(ppstIpuDev,&stDrvStruct);
    CamOsTsemDeinit((void **)&stDrvStruct.stFreqInfo);
    CamOsSpinDeinit(&stDrvStruct.st_task_rq.stSpinlock);
    CamOsSpinDeinit(stDrvStruct.stIpuUtil.astSpinlock);
    if (perfMonitor != 0)
        CamOsTsemDeinit(&stDrvStruct.stChnTsem);
    iVar1 = 0;
    CamOsTsemDeinit(&stDrvStruct.stPowerManage.stTsem);
    CamOsTsemDeinit(&stDrvStruct.stSuspendQueueRecord.stTsem);
    CamOsSpinDeinit(&_stSpinLockForInvokeCnt);
    MI_IPU_Deinit_GlobalVar();
    CamOsMutexDestroy(&stDrvStruct.stChnIdMutex);
    CamOsTsemDeinit((void **)&stDrvStruct.stCoreSem);
    CamOsTsemDeinit(stDrvStruct.stCoreSem.astTaskSem);
    do
    {
        p0 = (void *)((int)stDrvStruct.astChnResRWsem + iVar1);
        iVar1 = iVar1 + 4;
        CamOsRwsemDeinit(p0);
    } while (iVar1 != 0xc0);
    return 0;
}

