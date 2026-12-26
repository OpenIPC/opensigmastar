#include <linux/module.h>

#include "MsTypes.h"
#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "drv_clock.h"
#include "mi_common_datatype.h"
#include "mi_ipu_datatype.h"
#include "mi_sys_datatype.h"
#include "../../../../interface/include/internal/kernel/mi_print.h"
#include "../../../../interface/include/ipu/hal_ipu_private.h"
#include "../../../../interface/include/ipu/hal_ipu_public.h"
#include "../../../../interface/include/ipu/ipu_interface.h"
#include "../../../../interface/include/ipu/ipu_task.h"
#include "../../../../interface/include/sys/mi_sys_internal.h"

#define MI_PRINT_MATCH IS_PRINT_MATCH_ipu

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
module_param(perfMonitor, int, 0644);
module_param(freqExpe, int, 0644);

static MI_S32           _s32InvokeCnt;
static CamOsSpinlock_t  _stSpinLockForInvokeCnt;
static int              _strStatus;

static MI_S32 _MI_IPU_Track_Get_CHN(MI_IPU_CHN channel, pid_t tgid);
static MI_S32 _MI_IPU_Track_Put_CHN(MI_IPU_CHN channel, pid_t tgid);
static void   MI_IPU_PllInit(void);
static void   MI_IPU_PllDeInit(void);

static __always_inline void _MI_IPU_LockAll(void)
{
    int i;

    for (i = 0; i < E_DevInUse_Max; i++)
        MI_IPU_DevInUse_Lock(i);
}

static __always_inline void _MI_IPU_UnlockAll(void)
{
    int i;

    for (i = 0; i < E_DevInUse_Max; i++)
        MI_IPU_DevInUse_Unlock(i);
}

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

static MI_S32 _MI_IPU_CheckOwner(MI_IPU_CHN u32ChnId, pid_t tgid)
{
    if (stDrvStruct.as32ChnOwner[u32ChnId] != tgid)
    {
        CamOsPrintf("channel%u does not belong to process %d\n", u32ChnId, tgid);
        return E_IPU_ERR_NOT_SHARED;
    }

    return 0;
}

MI_S32 MI_IPU_IMPL_GetChannelId(MI_IPU_CHN *ptChnId, pid_t tgid)
{
    MI_S32 s32Ret = 0;
    int    id;

    *ptChnId = 256;

    CamOsMutexLock(&stDrvStruct.stChnIdMutex);
    for (id = 0; id < MI_IPU_MAX_CHN; id++)
    {
        if (!stDrvStruct.baChnBeUsed[id] && !stDrvStruct.pastCHN[id])
        {
            s32Ret = _MI_IPU_Track_Get_CHN(id, tgid);
            if (!s32Ret)
            {
                stDrvStruct.baChnBeUsed[id]  = TRUE;
                stDrvStruct.as32ChnOwner[id] = tgid;
                *ptChnId                     = id;
            }
            break;
        }
    }
    CamOsMutexUnlock(&stDrvStruct.stChnIdMutex);

    return s32Ret;
}

MI_S32 MI_IPU_IMPL_PutChannelId(MI_IPU_CHN *ptChnId, pid_t tgid)
{
    MI_S32 s32Ret;

    if (*ptChnId >= MI_IPU_MAX_CHN)
        return E_IPU_ERR_ILLEGAL_CHN;

    CamOsRwsemDownWrite(&stDrvStruct.astChnResRWsem[*ptChnId]);
    CamOsMutexLock(&stDrvStruct.stChnIdMutex);
    if (!stDrvStruct.baChnBeUsed[*ptChnId])
    {
        CamOsPrintf("channel%u is not exist\n", *ptChnId);
        s32Ret = E_IPU_ERR_CHN_NOT_EXIST;
    }
    else
    {
        s32Ret = _MI_IPU_CheckOwner(*ptChnId, tgid);
        if (!s32Ret && stDrvStruct.pastCHN[*ptChnId])
        {
            CamOsPrintf("channel%u is not destroyed yet\n", *ptChnId);
            s32Ret = E_IPU_ERR_CHN_EXIST;
        }
    }

    if (!s32Ret)
    {
        stDrvStruct.baChnBeUsed[*ptChnId] = FALSE;
        _MI_IPU_Track_Put_CHN(*ptChnId, tgid);
    }
    CamOsMutexUnlock(&stDrvStruct.stChnIdMutex);
    CamOsRwsemUpWrite(&stDrvStruct.astChnResRWsem[*ptChnId]);

    return s32Ret;
}

static __always_inline void _MI_IPU_PowerOff(void)
{
    stDrvStruct.bIpuTopInit         = FALSE;
    stDrvStruct.bIpuSchedPolicyInit = FALSE;
    stDrvStruct.bIpuHwSemInit       = FALSE;
    MI_IPU_Shutdown_SysTop();
    MI_IPU_PllDeInit();
}

MI_S32 MI_IPU_IMPL_CreateDev(MI_IPU_DevParam_t *pstDevParam, pid_t tgid)
{
    MI_IPU_InitParam_t    stInitParam;
    MI_IPU_RecLockedIpu_t stLockedIpu;
    MI_S32                s32Ret;
    int                   i;

    if (pstDevParam->u32VariableGroup >= IPU_VAR_GROUP_NUM)
    {
        CamOsPrintf("Error: invalid variable group: %u\n", pstDevParam->u32VariableGroup);
        return E_IPU_ERR_BOOT_PARAM;
    }

    _MI_IPU_LockAll();

    if (!stDrvStruct.u32IpuAliveStatus)
    {
        MI_IPU_PllInit();
        CamOsMemset(&stDrvStruct.stIpuLibVer, 0, sizeof(stDrvStruct.stIpuLibVer));
        CamOsMemset(stDrvStruct.lfw_ver, 0, sizeof(stDrvStruct.lfw_ver));
        CamOsMemset(&stDrvStruct.stDevInfo, 0, sizeof(stDrvStruct.stDevInfo));
        for (i = 0; i < IPU_CORE_NUM; i++)
            stDrvStruct.stDevInfo.abResumeTask[i] = FALSE;
    }

    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        if (!(pstDevParam->u32BootArg & (1 << i)))
            continue;

        stInitParam.u32VariableGroup      = pstDevParam->u32VariableGroup;
        stInitParam.u32MaxVariableBufSize = pstDevParam->u32VariableSize;

        s32Ret = MI_IPU_Create_Dev(i, &stInitParam, IPU_TASK_DEPTH, IPU_TASK_DEPTH_RT);
        if (s32Ret)
        {
            if (!stDrvStruct.u32IpuAliveStatus)
                _MI_IPU_PowerOff();
            _MI_IPU_UnlockAll();
            return s32Ret;
        }
    }

    _MI_IPU_UnlockAll();

    stLockedIpu.pid              = CamOsThreadGetPID();
    stLockedIpu.u32LockedIpu     = pstDevParam->u32BootArg;
    stLockedIpu.u32VariableGroup = pstDevParam->u32VariableGroup;
    MI_IPU_IMPL_CreateDeviceRecord(&stLockedIpu);

    return 0;
}

MI_S32 MI_IPU_IMPL_DestroyDev(MI_IPU_DestroyParam_t *pstDestroyParam, pid_t tgid)
{
    MI_U32                  u32Ipu = pstDestroyParam->u32Ipu;
    MI_S32                  s32Ret = E_IPU_ERR_DEV_NOT_LOCKED;
    MI_IPU_RecUnlockedIpu_t stUnlockedIpu;
    MI_U32                  u32AliveStatus;
    int                     i;

    if (pstDestroyParam->u32VariableGroup >= IPU_VAR_GROUP_NUM)
    {
        CamOsPrintf("Error: invalid variable group: %u\n", pstDestroyParam->u32VariableGroup);
        return E_IPU_ERR_SHUTDOWN_PARAM;
    }

    _MI_IPU_LockAll();

    u32AliveStatus = stDrvStruct.u32IpuAliveStatus;

    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        if (!(u32Ipu & (1 << i)))
            continue;

        stUnlockedIpu.pid              = CamOsThreadGetPID();
        stUnlockedIpu.u32UnlockedIpu   = 1 << i;
        stUnlockedIpu.u32VariableGroup = pstDestroyParam->u32VariableGroup;
        if (!MI_IPU_IMPL_DestroyDeviceRecord(&stUnlockedIpu))
        {
            MI_IPU_Destroy_Dev(i, pstDestroyParam->u32VariableGroup, E_DestroyDev_Shutdown);
            s32Ret = 0;
        }
    }

    if (!stDrvStruct.u32IpuAliveStatus && u32AliveStatus)
        _MI_IPU_PowerOff();

    _MI_IPU_UnlockAll();

    return s32Ret;
}

MI_S32 MI_IPU_IMPL_ResetDev(MI_U32 u32ResetIpu)
{
    MI_S32 s32Ret;

    if (!stDrvStruct.u32AutoReset)
    {
        CamOsPrintf("IPU reset function is off\n");
        return E_IPU_ERR_RESET_OFF;
    }

    if (!u32ResetIpu)
    {
        CamOsPrintf("no reset ipu\n");
        return E_IPU_ERR_NO_RESET_IPU;
    }

    _MI_IPU_LockAll();
    s32Ret = MI_IPU_Reset_Dev(u32ResetIpu);
    if (s32Ret)
        CamOsPrintf("fail to reset ipu:0x%x\n", u32ResetIpu);
    _MI_IPU_UnlockAll();

    return s32Ret;
}

MI_S32 MI_IPU_IMPL_RecoverDevStat(MI_U32 u32ResetIpu)
{
    MI_S32 s32Ret;

    if (!stDrvStruct.u32AutoReset)
    {
        CamOsPrintf("IPU recover function is off\n");
        return E_IPU_ERR_RESET_OFF;
    }

    if (!u32ResetIpu)
    {
        CamOsPrintf("no recover ipu\n");
        return E_IPU_ERR_NO_RESET_IPU;
    }

    _MI_IPU_LockAll();
    s32Ret = MI_IPU_Recover_DevStat(u32ResetIpu);
    if (s32Ret)
        CamOsPrintf("fail to recover ipu queue status:0x%x\n", u32ResetIpu);
    _MI_IPU_UnlockAll();

    return s32Ret;
}

MI_S32 MI_IPU_IMPL_CheckImgEfuse(MI_U32 u32ImgEfuse)
{
    return 0;
}

static int _MI_IPU_ThreadDestroyDevice(MI_IPU_Task_t *task)
{
    MI_IPU_DevInfo_t *pstDevInfo = &stDrvStruct.stDevInfo;
    MI_U32            u32AliveStatus;
    MI_U32            u32Group;
    int               i;

    _MI_IPU_LockAll();

    u32AliveStatus = stDrvStruct.u32IpuAliveStatus;

    for (u32Group = 0; u32Group < IPU_VAR_GROUP_NUM; u32Group++)
    {
        for (i = 0; i < IPU_CORE_NUM; i++)
        {
            MI_S32 *ps32RefCnt = &task->astVariableRef[u32Group].as32VariableRefCnt[i];

            if (*ps32RefCnt > pstDevInfo->astVariableGroupInfo[u32Group].as32VariableRefCnt[i])
                CamOsPrintf("Error: reference count is wrong: %d %d\n", pstDevInfo->astVariableGroupInfo[u32Group].as32VariableRefCnt[i],
                            *ps32RefCnt);

            while (*ps32RefCnt > 0)
            {
                (*ps32RefCnt)--;
                MI_IPU_Destroy_Dev(i, u32Group, E_DestroyDev_Shutdown);
            }
        }
    }

    if (!stDrvStruct.u32IpuAliveStatus && u32AliveStatus)
        _MI_IPU_PowerOff();

    _MI_IPU_UnlockAll();

    return 0;
}

static MI_S32 _MI_IPU_CreateChannelCheck(MI_U32 u32ChnId)
{
    if (u32ChnId >= MI_IPU_MAX_CHN)
    {
        CamOsPrintf("channel%u exceed max channel limit:%d\n", u32ChnId, MI_IPU_MAX_CHN);
        return E_IPU_ERR_ILLEGAL_CHN;
    }

    if (stDrvStruct.pastCHN[u32ChnId])
    {
        CamOsPrintf("error: channel%u exists\n", u32ChnId);
        return E_IPU_ERR_CHN_EXIST;
    }

    return 0;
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
    MI_S32 s32Ret;
    void * pVirtAddr;

    CamOsRwsemDownRead(&stDrvStruct.astChnResRWsem[pstSyncRes->u32ChnId]);

    s32Ret = _MI_IPU_CheckChannel(pstSyncRes->u32ChnId);
    if (!s32Ret && stDrvStruct.pastCHN[pstSyncRes->u32ChnId]->pstCHNShare)
    {
        pVirtAddr = g_mi_sys_internal_apis.mi_sys_Vmap(pstSyncRes->u64PhyAddr, sizeof(MI_IPU_CHN_Share_t), TRUE);
        if (pVirtAddr)
        {
            CamOsMemcpy(pVirtAddr, stDrvStruct.pastCHN[pstSyncRes->u32ChnId]->pstCHNShare, sizeof(MI_IPU_CHN_Share_t));
            g_mi_sys_internal_apis.mi_sys_VFlushInvCache(pVirtAddr, sizeof(MI_IPU_CHN_Share_t));
            g_mi_sys_internal_apis.mi_sys_UnVmap(pVirtAddr);
        }
        else
        {
            CamOsPrintf("Error: mapping interprocess channel temp buffer on rtos\n");
            s32Ret = E_IPU_ERR_MAP_FAILED;
        }
    }

    CamOsRwsemUpRead(&stDrvStruct.astChnResRWsem[pstSyncRes->u32ChnId]);

    return s32Ret;
}

static MI_S32 _MI_IPU_SyncInterProcessTensors(MI_IPU_SyncInterProcessRes_t *pstSyncRes)
{
    MI_U32              u32ChnId = pstSyncRes->u32ChnId;
    MI_IPU_CHN_Share_t *pstCHNShare;
    fnGetPutTensors     pfnTensors  = NULL;
    fnGetPutTensors2    pfnTensors2 = NULL;
    MI_U32              u32Size;
    void *              pVirtAddr;
    MI_S32              s32Ret;

    CamOsRwsemDownRead(&stDrvStruct.astChnResRWsem[u32ChnId]);

    s32Ret = _MI_IPU_CheckChannel(u32ChnId);
    if (s32Ret)
        goto unlock;

    pstCHNShare = stDrvStruct.pastCHN[u32ChnId]->pstCHNShare;
    if (!pstCHNShare)
    {
        s32Ret = E_IPU_ERR_NOT_SHARED;
        goto unlock;
    }

    if (pstSyncRes->eResType == E_InterProcess_InputTensors || pstSyncRes->eResType == E_InterProcess_OutputTensors)
    {
        if (!pstCHNShare->getInputTensors || !pstCHNShare->putInputTensors || !pstCHNShare->getOutputTensors
            || !pstCHNShare->putOutputTensors)
        {
            s32Ret = E_IPU_ERR_NOT_SHARED;
            goto unlock;
        }

        u32Size   = sizeof(MI_IPU_TensorVector_t);
        pVirtAddr = g_mi_sys_internal_apis.mi_sys_Vmap(pstSyncRes->u64PhyAddr, u32Size, TRUE);
        if (!pVirtAddr)
        {
            CamOsPrintf("Error: mapping interprocess tensors temp buffer on rtos\n");
            s32Ret = E_IPU_ERR_MAP_FAILED;
            goto unlock;
        }

        if (pstSyncRes->eResType == E_InterProcess_InputTensors)
        {
            if (pstSyncRes->eOpType == E_InterProcess_GetTensors)
                pfnTensors = pstCHNShare->getInputTensors;
            else if (pstSyncRes->eOpType == E_InterProcess_PutTensors)
                pfnTensors = pstCHNShare->putInputTensors;
        }
        else
        {
            if (pstSyncRes->eOpType == E_InterProcess_GetTensors)
                pfnTensors = pstCHNShare->getOutputTensors;
            else if (pstSyncRes->eOpType == E_InterProcess_PutTensors)
                pfnTensors = pstCHNShare->putOutputTensors;
        }

        if (pfnTensors && pfnTensors(u32ChnId, pVirtAddr))
            s32Ret = E_IPU_ERR_INTER_PROCESS;
    }
    else
    {
        if (!pstCHNShare->getInputTensors2 || !pstCHNShare->putInputTensors2 || !pstCHNShare->getOutputTensors2
            || !pstCHNShare->putOutputTensors2)
        {
            s32Ret = E_IPU_ERR_NOT_SHARED;
            goto unlock;
        }

        u32Size   = sizeof(MI_IPU_BatchInvokeParam_t);
        pVirtAddr = g_mi_sys_internal_apis.mi_sys_Vmap(pstSyncRes->u64PhyAddr, u32Size, TRUE);
        if (!pVirtAddr)
        {
            CamOsPrintf("Error: mapping interprocess batch tensors temp buffer on rtos\n");
            s32Ret = E_IPU_ERR_MAP_FAILED;
            goto unlock;
        }

        if (pstSyncRes->eResType == E_InterProcess_InputTensors2)
        {
            if (pstSyncRes->eOpType == E_InterProcess_GetTensors)
                pfnTensors2 = pstCHNShare->getInputTensors2;
            else if (pstSyncRes->eOpType == E_InterProcess_PutTensors)
                pfnTensors2 = pstCHNShare->putInputTensors2;
        }
        else if (pstSyncRes->eResType == E_InterProcess_OutputTensors2)
        {
            if (pstSyncRes->eOpType == E_InterProcess_GetTensors)
                pfnTensors2 = pstCHNShare->getOutputTensors2;
            else if (pstSyncRes->eOpType == E_InterProcess_PutTensors)
                pfnTensors2 = pstCHNShare->putOutputTensors2;
        }

        if (pfnTensors2 && pfnTensors2(u32ChnId, pVirtAddr))
            s32Ret = E_IPU_ERR_INTER_PROCESS;
    }

    if (!s32Ret)
        g_mi_sys_internal_apis.mi_sys_VFlushInvCache(pVirtAddr, u32Size);
    g_mi_sys_internal_apis.mi_sys_UnVmap(pVirtAddr);

unlock:
    CamOsRwsemUpRead(&stDrvStruct.astChnResRWsem[u32ChnId]);

    return s32Ret;
}

MI_S32 MI_IPU_IMPL_SyncInterProcessRes(MI_IPU_SyncInterProcessRes_t *pstSyncRes)
{
    if (pstSyncRes->u32ChnId >= MI_IPU_MAX_CHN)
        return E_IPU_ERR_ILLEGAL_CHN;

    if (pstSyncRes->eResType == E_InterProcess_ChnId)
        return _MI_IPU_SyncInterProcessChn(pstSyncRes);

    if (pstSyncRes->eResType <= E_InterProcess_OutputTensors2 && pstSyncRes->eOpType <= E_InterProcess_PutTensors)
        return _MI_IPU_SyncInterProcessTensors(pstSyncRes);

    return 1;
}

static MI_BOOL _MI_IPU_IsMmaRange(MI_U32 u32Addr, MI_U32 u32Size)
{
    return g_mi_sys_internal_apis.mi_sys_PhyAddrIsInMmaHeapRange((MI_PHY)u32Addr << 4, max(1U, u32Size));
}

static MI_S32 _MI_IPU_CheckModelAddr(MI_IPU_Model_Info_t *pstInfo)
{
    MI_U32 i;

    if (!_MI_IPU_IsMmaRange(pstInfo->u32ModelPhyAddr, pstInfo->u32ModelSize)
        || (pstInfo->u32SwdispDataSize && !_MI_IPU_IsMmaRange(pstInfo->u32SwdispDataPhyAddr, pstInfo->u32SwdispDataSize))
        || (pstInfo->u32IpuFwPhyAddrExt && !_MI_IPU_IsMmaRange(pstInfo->u32IpuFwPhyAddrExt, pstInfo->u32IpuFwSize)))
        return -1;

    for (i = 0; i < pstInfo->u32TotalBatchTypes; i++)
    {
        if (!_MI_IPU_IsMmaRange(pstInfo->au32OfflineCmdAddr[i], pstInfo->au32OfflineCmdSize[i])
            || (pstInfo->au32MmuCfgSize[i] && !_MI_IPU_IsMmaRange(pstInfo->au32MmuCfgAddr[i], pstInfo->au32MmuCfgSize[i])))
            return -1;
    }

    return 0;
}

static MI_S32 _MI_IPU_CreateChannel(MI_IPU_Model_Info_t *pstInfo, pid_t tgid)
{
    MI_U32                   u32ChnId = pstInfo->u8ChnId;
    MI_IPU_Drv_CHN_t *       pstCHN;
    MI_IPU_Drv_Model_Info_t *pstModelInfo;
    MI_S32                   s32Ret;
    MI_U32                   i;

    s32Ret = _MI_IPU_CreateChannelCheck(u32ChnId);
    if (!s32Ret)
        s32Ret = _MI_IPU_CheckOwner(u32ChnId, tgid);
    if (!s32Ret && !stDrvStruct.baChnBeUsed[u32ChnId])
    {
        CamOsPrintf("channel%u is not exist\n", u32ChnId);
        s32Ret = E_IPU_ERR_CHN_NOT_EXIST;
    }
    if (s32Ret)
        return s32Ret;

    if (pstInfo->u32TotalBatchTypes > IPU_BATCH_MAX)
    {
        CamOsPrintf("channel%u has too many batch types: %u\n", u32ChnId, pstInfo->u32TotalBatchTypes);
        return E_IPU_ERR_BATCH_TYPE_NUM;
    }

    if (_MI_IPU_CheckModelAddr(pstInfo))
    {
        CamOsPrintf("channel%u: the model or its commands are outside of the MMA heaps\n", u32ChnId);
        return E_IPU_ERR_MODEL_ADDR;
    }

    pstCHN = CamOsMemCalloc(1, sizeof(MI_IPU_Drv_CHN_t));
    if (!pstCHN)
    {
        CamOsPrintf("fail to allocate memory for channel %u: out of memory\n", u32ChnId);
        return E_IPU_ERR_NO_MEMORY;
    }

    pstModelInfo                       = &pstCHN->stModelInfo;
    pstModelInfo->u8ChnId              = pstInfo->u8ChnId;
    pstModelInfo->u8IpuAffinity        = pstInfo->u8IpuAffinity;
    pstModelInfo->u8HeavyTask          = pstInfo->u8HeavyTask;
    pstModelInfo->u32ModelPhyAddr      = pstInfo->u32ModelPhyAddr;
    pstModelInfo->u32ModelSize         = pstInfo->u32ModelSize;
    pstModelInfo->u32IpuFwPhyAddrExt   = pstInfo->u32IpuFwPhyAddrExt;
    pstModelInfo->u32IpuFwSize         = pstInfo->u32IpuFwSize;
    pstModelInfo->u32SwdispDataPhyAddr = pstInfo->u32SwdispDataPhyAddr;
    pstModelInfo->u32SwdispDataSize    = pstInfo->u32SwdispDataSize;
    pstModelInfo->u8Valid              = 1;

    for (i = 0; i < pstInfo->u32TotalBatchTypes; i++)
    {
        pstModelInfo->au32OfflineCmdAddr[i] = pstInfo->au32OfflineCmdAddr[i];
        pstModelInfo->au32OfflineCmdSize[i] = pstInfo->au32OfflineCmdSize[i];
        pstModelInfo->au32MmuCfgAddr[i]     = pstInfo->au32MmuCfgAddr[i];
        pstModelInfo->au32MmuCfgSize[i]     = pstInfo->au32MmuCfgSize[i];
    }

    pstCHN->u32TotalBatchTypes = pstInfo->u32TotalBatchTypes;
    pstCHN->u32NonStackSize    = pstInfo->u32NonStackSize;
    pstCHN->u32NonStackAlign   = pstInfo->u32NonStackAlign;
    pstCHN->u32StackSize       = pstInfo->u32StackSize;

    if (pstInfo->pstCHNShare)
        pstCHN->s32SharedOwnerTgid = tgid;
    pstCHN->pstCHNShare = NULL;

    if (pstModelInfo->u32SwdispDataSize)
    {
        MI_IPU_MemAlign_t *pstData      = &pstCHN->stSwdispMem.stSwdispData;
        MI_PHY             phyAddr      = (MI_PHY)pstModelInfo->u32SwdispDataPhyAddr << 4;
        MI_PHY             phyAddrAlign = phyAddr & ~(MI_PHY)0xfff;

        pstData->pVirtAddrAlign =
            g_mi_sys_internal_apis.mi_sys_Vmap(phyAddrAlign, pstModelInfo->u32SwdispDataSize + (phyAddr - phyAddrAlign), FALSE);
        if (!pstData->pVirtAddrAlign)
        {
            CamOsMemRelease(pstCHN);
            CamOsPrintf("Error: fail to map swdisp address\n");
            return E_IPU_ERR_MAP_FAILED;
        }
        pstData->pVirtAddr = pstData->pVirtAddrAlign + (phyAddr - phyAddrAlign);
    }

    if (perfMonitor)
    {
        pstCHN->stTimeConsume.u64Total = 0;
        pstCHN->stTimeConsume.u32Cnt   = 0;
        pstCHN->stTimeConsume.u64Avg   = 0;
        pstCHN->stTimeConsume.u64Min   = 0;
        pstCHN->stTimeConsume.u64Max   = 0;
        CamOsSpinInit(&pstCHN->stTimeConsume.stSpinlock);
        CamOsTsemDown(&stDrvStruct.stChnTsem);
    }

    stDrvStruct.pastCHN[u32ChnId] = pstCHN;

    if (perfMonitor)
        CamOsTsemUp(&stDrvStruct.stChnTsem);

    g_mi_sys_internal_apis.mi_sys_EnableChannel(stDrvStruct.ipuSysDrvHandle, u32ChnId);

    return s32Ret;
}

MI_S32 MI_IPU_IMPL_CreateCHN(MI_IPU_Model_Info_t *pstInfo, pid_t tgid)
{
    MI_U32 u32ChnId = pstInfo->u8ChnId;
    MI_S32 s32Ret;

    if (u32ChnId >= MI_IPU_MAX_CHN)
    {
        CamOsPrintf("channel%u exceed max channel limit:%d\n", u32ChnId, MI_IPU_MAX_CHN);
        return E_IPU_ERR_ILLEGAL_CHN;
    }

    CamOsRwsemDownWrite(&stDrvStruct.astChnResRWsem[u32ChnId]);
    s32Ret = _MI_IPU_CreateChannel(pstInfo, tgid);
    CamOsRwsemUpWrite(&stDrvStruct.astChnResRWsem[u32ChnId]);

    return s32Ret;
}

MI_S32 MI_IPU_IMPL_DestroyCHN(MI_IPU_CHN *pu32ChnId, pid_t tgid)
{
    MI_S32 s32Ret;
    int    i;

    if (*pu32ChnId >= MI_IPU_MAX_CHN)
        return E_IPU_ERR_ILLEGAL_CHN;

    CamOsRwsemDownWrite(&stDrvStruct.astChnResRWsem[*pu32ChnId]);

    s32Ret = _MI_IPU_CheckChannel(*pu32ChnId);
    if (!s32Ret)
        s32Ret = _MI_IPU_CheckOwner(*pu32ChnId, tgid);
    if (s32Ret)
    {
        CamOsRwsemUpWrite(&stDrvStruct.astChnResRWsem[*pu32ChnId]);
        return s32Ret;
    }

    if (stDrvStruct.pastCHN[*pu32ChnId]->stModelInfo.u32SwdispDataSize)
    {
        if (stDrvStruct.pastCHN[*pu32ChnId]->stSwdispMem.stVarMem.pVirtAddrAlign)
            g_mi_sys_internal_apis.mi_sys_UnVmap(stDrvStruct.pastCHN[*pu32ChnId]->stSwdispMem.stVarMem.pVirtAddrAlign);

        for (i = 0; i < IPU_TENSOR_MAX; i++)
        {
            if (stDrvStruct.pastCHN[*pu32ChnId]->stSwdispMem.stTensorMem[i].pVirtAddrAlign)
                g_mi_sys_internal_apis.mi_sys_UnVmap(stDrvStruct.pastCHN[*pu32ChnId]->stSwdispMem.stTensorMem[i].pVirtAddrAlign);
        }

        g_mi_sys_internal_apis.mi_sys_UnVmap(stDrvStruct.pastCHN[*pu32ChnId]->stSwdispMem.stSwdispData.pVirtAddrAlign);
    }

    if (perfMonitor)
    {
        CamOsSpinDeinit(&stDrvStruct.pastCHN[*pu32ChnId]->stTimeConsume.stSpinlock);
        CamOsTsemDown(&stDrvStruct.stChnTsem);
    }

    CamOsMemRelease(stDrvStruct.pastCHN[*pu32ChnId]);
    stDrvStruct.pastCHN[*pu32ChnId] = NULL;

    if (perfMonitor)
        CamOsTsemUp(&stDrvStruct.stChnTsem);

    CamOsRwsemUpWrite(&stDrvStruct.astChnResRWsem[*pu32ChnId]);

    g_mi_sys_internal_apis.mi_sys_DisableChannel(stDrvStruct.ipuSysDrvHandle, *pu32ChnId);

    return s32Ret;
}

static MI_S32 MI_IPU_ThreadDestroyCHN(MI_IPU_CHN u32ChnId)
{
    MI_S32 s32Ret;
    int    i;

    if (u32ChnId >= MI_IPU_MAX_CHN)
        return E_IPU_ERR_ILLEGAL_CHN;

    CamOsRwsemDownWrite(&stDrvStruct.astChnResRWsem[u32ChnId]);

    s32Ret = _MI_IPU_CheckChannel(u32ChnId);
    if (!s32Ret)
    {
        if (stDrvStruct.pastCHN[u32ChnId]->stModelInfo.u32SwdispDataSize)
        {
            if (stDrvStruct.pastCHN[u32ChnId]->stSwdispMem.stVarMem.pVirtAddrAlign)
                g_mi_sys_internal_apis.mi_sys_UnVmap(stDrvStruct.pastCHN[u32ChnId]->stSwdispMem.stVarMem.pVirtAddrAlign);

            for (i = 0; i < IPU_TENSOR_MAX; i++)
            {
                if (stDrvStruct.pastCHN[u32ChnId]->stSwdispMem.stTensorMem[i].pVirtAddrAlign)
                    g_mi_sys_internal_apis.mi_sys_UnVmap(stDrvStruct.pastCHN[u32ChnId]->stSwdispMem.stTensorMem[i].pVirtAddrAlign);
            }

            g_mi_sys_internal_apis.mi_sys_UnVmap(stDrvStruct.pastCHN[u32ChnId]->stSwdispMem.stSwdispData.pVirtAddrAlign);
        }

        if (perfMonitor)
        {
            CamOsSpinDeinit(&stDrvStruct.pastCHN[u32ChnId]->stTimeConsume.stSpinlock);
            CamOsTsemDown(&stDrvStruct.stChnTsem);
        }

        CamOsMemRelease(stDrvStruct.pastCHN[u32ChnId]);
        stDrvStruct.pastCHN[u32ChnId] = NULL;

        if (perfMonitor)
            CamOsTsemUp(&stDrvStruct.stChnTsem);

        g_mi_sys_internal_apis.mi_sys_DisableChannel(stDrvStruct.ipuSysDrvHandle, u32ChnId);
    }

    CamOsMutexLock(&stDrvStruct.stChnIdMutex);
    if (!stDrvStruct.baChnBeUsed[u32ChnId])
    {
        CamOsMutexUnlock(&stDrvStruct.stChnIdMutex);
        CamOsRwsemUpWrite(&stDrvStruct.astChnResRWsem[u32ChnId]);
        CamOsPrintf("channel id%u is not exist\n", u32ChnId);
        return E_IPU_ERR_CHN_NOT_EXIST;
    }
    stDrvStruct.baChnBeUsed[u32ChnId] = FALSE;
    CamOsMutexUnlock(&stDrvStruct.stChnIdMutex);
    CamOsRwsemUpWrite(&stDrvStruct.astChnResRWsem[u32ChnId]);

    return 0;
}

static MI_S32 _MI_IPU_CheckTensorCount(MI_IPU_InOutTensorVector_t *pstVector)
{
    MI_U64 u64TaskCnt   = 0;
    MI_U64 u64TensorCnt = 0;
    MI_U32 u32Tensors;
    MI_U32 u32Tasks;
    int    i;

    for (i = 0; i < IPU_BATCH_MAX; i++)
    {
        u32Tasks = pstVector->au32BatchGroup[i];
        if (!u32Tasks)
            continue;

        if (pstVector->au32InputTensorCnt[i] > IPU_TENSOR_MAX || pstVector->au32OutputTensorCnt[i] > IPU_TENSOR_MAX)
            return -1;
        u32Tensors = pstVector->au32InputTensorCnt[i] + pstVector->au32OutputTensorCnt[i];
        if (u32Tensors > IPU_TENSOR_MAX)
            return -1;

        u64TaskCnt += u32Tasks;
        u64TensorCnt += (MI_U64)u32Tasks * u32Tensors;
    }

    if (u64TaskCnt != pstVector->u32TaskCnt || u64TaskCnt > IPU_TASK_MAX)
        return -1;
    if (pstVector->u32TotalInputTensors > IPU_TASK_MAX * IPU_TENSOR_MAX || pstVector->u32TotalOutputTensors > IPU_TASK_MAX * IPU_TENSOR_MAX)
        return -1;
    if (u64TensorCnt != pstVector->u32TotalInputTensors + pstVector->u32TotalOutputTensors)
        return -1;

    return 0;
}

static MI_S32 _MI_IPU_CheckBatchType(MI_IPU_InOutTensorVector_t *pstVector)
{
    MI_U32 u32BatchTypes = stDrvStruct.pastCHN[pstVector->u32Chn]->u32TotalBatchTypes;
    int    i;

    for (i = 0; i < IPU_BATCH_MAX; i++)
    {
        if (pstVector->au32BatchGroup[i] && pstVector->au32BatchModeIndex[i] >= u32BatchTypes)
        {
            CamOsPrintf("Error: channel%u has %u batch types, not type %u\n", pstVector->u32Chn, u32BatchTypes, pstVector->au32BatchModeIndex[i]);
            return E_IPU_ERR_BATCH_TYPE_NUM;
        }
    }

    return 0;
}

static MI_S32 _MI_IPU_CheckTensorAddr(MI_IPU_InOutTensorVector_t *pstVector)
{
    MI_U32 i;

    for (i = 0; i < pstVector->u32TotalInputTensors + pstVector->u32TotalOutputTensors; i++)
    {
        if (!_MI_IPU_IsMmaRange(pstVector->pstArrayTensors[i].u32PhyTensorAddr, pstVector->pstArrayTensors[i].u32TensorSize))
        {
            CamOsPrintf("Error: tensor %u is outside of the MMA heaps: %llx, %u\n", i, (MI_PHY)pstVector->pstArrayTensors[i].u32PhyTensorAddr << 4,
                        pstVector->pstArrayTensors[i].u32TensorSize);
            return E_IPU_ERR_TENSOR_ADDR;
        }
    }

    return 0;
}

MI_S32 MI_IPU_IMPL_Invoke(MI_IPU_InOutTensorVector_t *pstVector, pid_t tgid)
{
    MI_IPU_TensorInternal_t    astTensors[IPU_TENSOR_MAX];
    MI_IPU_InOutTensorVector_t stVector;
    MI_IPU_Invoke_t            stInvoke;
    MI_IPU_Invoke_t *          pstInvoke;
    MI_U32                     u32Size;
    MI_S32                     s32Ret;

    s32Ret = _MI_IPU_CheckChannel(pstVector->u32Chn);
    if (!s32Ret)
        s32Ret = _MI_IPU_CheckOwner(pstVector->u32Chn, tgid);
    if (s32Ret)
        return s32Ret;

    if (_MI_IPU_IncreaseInvokeCnt())
    {
        CamOsPrintf("ERR:In suspend status, please check suspend resume flow!\n");
        return E_IPU_ERR_SUSPENDED;
    }

    if (!pstVector->u32TaskCnt)
    {
        CamOsPrintf("Error: invalid task count: %u\n", pstVector->u32TaskCnt);
        _MI_IPU_DecreaseInvokeCnt();
        return E_IPU_ERR_TASK_CNT;
    }

    if (pstVector->u32VariableSize
        && !g_mi_sys_internal_apis.mi_sys_PhyAddrIsInMmaHeapRange((MI_PHY)pstVector->u32VariableAddr << 4, pstVector->u32VariableSize))
    {
        CamOsPrintf("Error: invalid variable physical address or size: %llx, %u\n", (MI_PHY)pstVector->u32VariableAddr << 4,
                    pstVector->u32VariableSize);
        _MI_IPU_DecreaseInvokeCnt();
        return E_IPU_ERR_VARIABLE_ADDR;
    }

    memcpy(&stVector, pstVector, sizeof(stVector));
    if (_MI_IPU_CheckTensorCount(&stVector))
    {
        CamOsPrintf("Error: invalid tensor count or batch group, count: %u + %u\n", stVector.u32TotalInputTensors,
                    stVector.u32TotalOutputTensors);
        _MI_IPU_DecreaseInvokeCnt();
        return E_IPU_ERR_INVALID_TENSOR;
    }

    if (pstVector->u32TaskCnt == 1)
    {
        pstInvoke = &stInvoke;
    }
    else
    {
        pstInvoke = CamOsMemCalloc(1, pstVector->u32TaskCnt * sizeof(MI_IPU_Invoke_t));
        if (!pstInvoke)
        {
            CamOsPrintf("Error: out of memory, count: %u\n", pstVector->u32TaskCnt);
            _MI_IPU_DecreaseInvokeCnt();
            return E_IPU_ERR_NO_MEMORY;
        }
    }

    u32Size = (stVector.u32TotalInputTensors + stVector.u32TotalOutputTensors) * sizeof(MI_IPU_TensorInternal_t);

    if (pstVector->u32TaskCnt == 1)
    {
        stVector.pstArrayTensors = astTensors;
        if (CamOsCopyFromUpperLayer(stVector.pstArrayTensors, pstVector->pstArrayTensors, u32Size))
        {
            CamOsPrintf("Error: fail to copy data from user to kernel\n");
            _MI_IPU_DecreaseInvokeCnt();
            return E_IPU_ERR_COPY_FROM_USER;
        }
    }
    else
    {
        stVector.pstArrayTensors = CamOsMemAlloc(u32Size);
        if (!stVector.pstArrayTensors)
        {
            CamOsPrintf("Error: out of memory when allocate tensor array\n");
            s32Ret = E_IPU_ERR_NO_MEMORY;
            goto free_invoke;
        }

        if (CamOsCopyFromUpperLayer(stVector.pstArrayTensors, pstVector->pstArrayTensors, u32Size))
        {
            CamOsPrintf("Error: fail to copy data from user to kernel\n");
            s32Ret = E_IPU_ERR_COPY_FROM_USER;
            goto free_tensors;
        }
    }

    CamOsRwsemDownRead(&stDrvStruct.astChnResRWsem[pstVector->u32Chn]);
    s32Ret = _MI_IPU_CheckChannel(pstVector->u32Chn);
    if (!s32Ret)
        s32Ret = _MI_IPU_CheckBatchType(&stVector);
    if (!s32Ret)
        s32Ret = _MI_IPU_CheckTensorAddr(&stVector);
    if (!s32Ret)
    {
        s32Ret                   = MI_IPU_PostTask(&stVector, pstInvoke, stDrvStruct.pastCHN[pstVector->u32Chn]);
        pstVector->u32ResetIpu   = stVector.u32ResetIpu;
        pstVector->stRuntimeInfo = stVector.stRuntimeInfo;
    }
    CamOsRwsemUpRead(&stDrvStruct.astChnResRWsem[pstVector->u32Chn]);

    if (pstVector->u32TaskCnt <= 1)
        goto exit;

free_tensors:
    CamOsMemRelease(stVector.pstArrayTensors);
free_invoke:
    CamOsMemRelease(pstInvoke);
exit:
    _MI_IPU_DecreaseInvokeCnt();

    return s32Ret;
}

MI_S32 MI_IPU_IMPL_SetLibVer(MI_IPU_LibVer_t *pstLibVer)
{
    CamOsMemcpy(&stDrvStruct.stIpuLibVer, pstLibVer, sizeof(MI_IPU_LibVer_t));
    return 0;
}

MI_S32 MI_IPU_IMPL_CancelInvoke(MI_IPU_CancelInvokeParam_t *pstCancelParam)
{
    return MI_IPU_CancelTask(pstCancelParam);
}

static MI_S32 _MI_IPU_Suspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u32PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                              MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    if (_MI_IPU_SuspendCheck())
    {
        CamOsPrintf("Can not suspend IPU due to existing ipu invoke task running, please check suspend flow!\n");
        return -1;
    }

    CamOsPrintf("\0017Suspend IPU start\n");
    if (stDrvStruct.u32IpuAliveStatus)
    {
        MI_IPU_RestoreDevPower(1, TRUE);
        MI_IPU_Suspend_Dev(0);
        stDrvStruct.stPowerManage.u32Online &= ~1;
        stDrvStruct.bIpuTopInit         = FALSE;
        stDrvStruct.bIpuCoreInit[0]     = FALSE;
        stDrvStruct.bIpuSchedPolicyInit = FALSE;
        stDrvStruct.bIpuHwSemInit       = FALSE;
        stDrvStruct.u32ReleaseDla       = 0;
        MI_IPU_Shutdown_SysTop();
        MI_IPU_PllDeInit();
    }
    CamOsPrintf("\0017Suspend IPU end\n");

    return 0;
}

static MI_S32 _MI_IPU_Resume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u32PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                             MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    if (!_strStatus)
    {
        CamOsPrintf("IPU was not suspend, no need to resume\n");
        return 0;
    }

    CamOsPrintf("\0017Resume IPU start\n");
    if (stDrvStruct.u32IpuAliveStatus)
    {
        MI_IPU_PllInit();
        MI_IPU_Resume_Dev(0);
        stDrvStruct.stPowerManage.u32Online |= 1;
        MI_IPU_SaveDevPower(1, TRUE);
    }
    CamOsPrintf("\0017Resume IPU end\n");
    _strStatus = 0;

    return 0;
}

static int mi_ipu_register(void)
{
    mi_sys_ModuleDevInfo_t *pstModInfo;

    if (stDrvStruct.ipuSysDrvHandle)
        return 0;

    pstModInfo = CamOsMemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
    if (!pstModInfo)
    {
        DBG_ERR(1168, "fail to alloc mem\n");
        return MI_ERR_SYS_NOMEM;
    }

    CamOsMemset(pstModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    pstModInfo->eModuleId                             = E_MI_MODULE_ID_IPU;
    pstModInfo->u8DevId                               = 0;
    pstModInfo->u8DevPassNum                          = 1;
    pstModInfo->u8DevInputPortNum                     = 1;
    pstModInfo->u8DevOutputPortNum                    = 1;
    pstModInfo->u16DevChnNum                          = MI_IPU_MAX_CHN;
    pstModInfo->astDevPassOps[0].OnSuspend            = _MI_IPU_Suspend;
    pstModInfo->astDevPassOps[0].OnResume             = _MI_IPU_Resume;
    pstModInfo->astDevPassOps[0].u64PmTimeoutLatencyNS = 0;

    stDrvStruct.ipuSysDrvHandle =
        g_mi_sys_internal_apis.mi_sys_RegisterDev(pstModInfo, NULL, &stDrvStruct.stProcFsCallback, MI_DEVICE_GetSelfDir_ipu());
    if (!stDrvStruct.ipuSysDrvHandle)
    {
        CamOsPrintf("mi_ipu: mi_sys_RegisterDev error.\n");
        CamOsMemRelease(pstModInfo);
        return -1;
    }

    CamOsMemRelease(pstModInfo);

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

static IPU_FreqTable_t stIpuFreqTable[] = {
    {0x45, 0x1e, 0xb8, 0x00, 0x01, 800},
    {0x27, 0x7f, 0x44, 0x10, 0x01, 700},
    {0x2e, 0x14, 0x7b, 0x10, 0x01, 600},
    {0x37, 0x4b, 0xc6, 0x10, 0x01, 500},
    {0x45, 0x1e, 0xb8, 0x10, 0x01, 400},
    {0x2e, 0x14, 0x7b, 0x00, 0x07, 300},
};

#define IPU_FREQ_NUM (sizeof(stIpuFreqTable) / sizeof(stIpuFreqTable[0]))

static int _MI_IPU_GetPllClk(void)
{
    return MI_IPU_GetPllClk(&stDrvStruct.stPll.pIpuPll);
}

static int _MI_IPU_Scaling_Freq(unsigned int freq_mhz, MI_BOOL bForce, MI_BOOL bOnlyStore)
{
    int i;

    if (freq_mhz > stDrvStruct.stFreqInfo.ipu_max_safe_freq && !freqExpe)
    {
        CamOsPrintf("invalid frequency: %uMHz\n", freq_mhz);
        return -1;
    }

    for (i = 0; i < IPU_FREQ_NUM; i++)
    {
        if (stIpuFreqTable[i].freq_mhz == freq_mhz)
            break;
    }

    if (i == IPU_FREQ_NUM)
    {
        CamOsPrintf("do not support scaling to %uMHz, miss table\n", freq_mhz);
        return -1;
    }

    CamOsTsemDown(&stDrvStruct.stFreqInfo.freq_scaling_sem);
    if (bForce || stDrvStruct.stFreqInfo.ipu_cur_freq != freq_mhz)
    {
        stDrvStruct.stFreqInfo.ipu_cur_freq = freq_mhz;
        if (!bOnlyStore)
        {
            if (stDrvStruct.stPll.pIpuPll)
                sstar_clk_set_rate(stDrvStruct.stPll.pIpuPll, freq_mhz * 1000000);
            else
                Hal_Ipu_ScalingFreq(stDrvStruct.pChipTopSpace, &stIpuFreqTable[i]);
        }
    }
    CamOsTsemUp(&stDrvStruct.stFreqInfo.freq_scaling_sem);

    return 0;
}

static int MI_IPU_Scaling_Freq(unsigned int freq_mhz)
{
    _MI_IPU_Scaling_Freq(freq_mhz, FALSE, !stDrvStruct.u32IpuAliveStatus);
    return 0;
}

static void MI_IPU_PllInit(void)
{
    _MI_IPU_Scaling_Freq(stDrvStruct.stFreqInfo.ipu_cur_freq, TRUE, FALSE);
    if (stDrvStruct.stPll.pIpuPll)
        sstar_clk_prepare_enable(stDrvStruct.stPll.pIpuPll);
    else
        Hal_Ipu_PowerOnPll(stDrvStruct.pChipTopSpace);
    CamOsUsSleep(1);
}

static void MI_IPU_PllDeInit(void)
{
    if (stDrvStruct.stPll.pIpuPll)
        sstar_clk_set_rate(stDrvStruct.stPll.pIpuPll, 0);

    if (stDrvStruct.stPll.pIpuPll)
        sstar_clk_disable_unprepare(stDrvStruct.stPll.pIpuPll);
    else
        Hal_Ipu_PowerOffPll(stDrvStruct.pChipTopSpace);
}

static void _MI_IPU_Update_ChnTimeConsumeRange(MI_U32 u32Range)
{
    if (stDrvStruct.u32ChnTimeConsumeRange != u32Range)
        stDrvStruct.u32ChnTimeConsumeRange = u32Range;
}

static __always_inline int _MI_IPU_ParseSwitch(const char *buf, MI_U32 *pu32Value)
{
    if (!CamOsStrncmp(buf, "on", CamOsStrlen("on")))
        *pu32Value = 1;
    else if (!CamOsStrncmp(buf, "off", CamOsStrlen("off")))
        *pu32Value = 0;
    else
        return -EINVAL;
    return 0;
}

static int serial_mode_show(CamProcSeqFile_t *buf)
{
    CamProcSeqPrintf(buf, "%s\n", stDrvStruct.u32SerialMode ? "on" : "off");
    return 0;
}

static int serial_mode_store(const char *buf, int n)
{
    if (_MI_IPU_ParseSwitch(buf, &stDrvStruct.u32SerialMode))
        return -EINVAL;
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
    return _MI_IPU_ParseSwitch(buf, &stDrvStruct.u32AutoReset) ? -EINVAL : n;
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
                     0, (MI_U64)pstLog->addr_param[0].addr << 4, pstLog->addr_param[0].size << 4, pstLog->addr_param[0].used_size,
                     (MI_U64)pstLog->corectrl_log_param[0].addr << 4, pstLog->corectrl_log_param[0].size << 4,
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
    ipu_log_param *pstLog          = &stDrvStruct.ipu_log_param;
    int            s32CtrlSize     = -1;
    int            s32CoreCtrlSize = -1;
    int            s32Ctrl         = 0;
    int            s32CoreCtrl     = 0;
    MI_BOOL        bCtrl           = FALSE;
    MI_BOOL        bCoreCtrl       = FALSE;
    MI_BOOL        bSize           = FALSE;
    char           cmd[64];
    MI_PHY         u64MiuAddr;
    int            pos = 0;
    int            len;

    while (pos < n && buf[pos])
    {
        len = 0;
        while (pos < n && buf[pos])
        {
            char c = buf[pos++];

            if (c == ' ' || c == '\n' || len == sizeof(cmd) - 1)
                break;
            cmd[len++] = c;
        }
        cmd[len] = '\0';

        if (!cmd[0])
            continue;

        if (!CamOsStrncmp(cmd, "ctrl_size=", CamOsStrlen("ctrl_size=")))
        {
            s32CtrlSize = CamOsStrtol(cmd + CamOsStrlen("ctrl_size="), NULL, 0);
            if (s32CtrlSize < 0)
            {
                CamOsPrintf("ctrl_size must be a positive number or 0: %s\n", cmd);
                return -EINVAL;
            }
        }
        else if (!CamOsStrncmp(cmd, "corectrl_size=", CamOsStrlen("corectrl_size=")))
        {
            s32CoreCtrlSize = CamOsStrtol(cmd + CamOsStrlen("corectrl_size="), NULL, 0);
            if (s32CoreCtrlSize < 0)
            {
                CamOsPrintf("corectrl_size must be a positive number or 0: %s\n", cmd);
                return -EINVAL;
            }
        }
        else if (!CamOsStrncmp(cmd, "ctrl=", CamOsStrlen("ctrl=")))
        {
            s32Ctrl = CamOsStrtol(cmd + CamOsStrlen("ctrl="), NULL, 0);
            if (s32Ctrl < 0)
            {
                CamOsPrintf("invalid argument: %s\n", cmd);
                return -EINVAL;
            }
            bCtrl = TRUE;
        }
        else if (!CamOsStrncmp(cmd, "corectrl=", CamOsStrlen("corectrl=")))
        {
            s32CoreCtrl = CamOsStrtol(cmd + CamOsStrlen("corectrl="), NULL, 0);
            if (s32CoreCtrl < 0)
            {
                CamOsPrintf("invalid argument: %s\n", cmd);
                return -EINVAL;
            }
            bCoreCtrl = TRUE;
        }
        else
        {
            CamOsPrintf("invaild argument: %s\n", cmd);
        }
    }

    if (s32CtrlSize != -1 && pstLog->addr_param[0].size != s32CtrlSize >> 4)
    {
        if (pstLog->addr_param[0].addr)
        {
            g_mi_sys_internal_apis.mi_sys_MMA_Free((MI_PHY)pstLog->addr_param[0].addr << 4);
            pstLog->addr_param[0].addr = 0;
            pstLog->addr_param[0].size = 0;
        }
        if (s32CtrlSize)
        {
            CamOsSprintf(cmd, "ipu_log_%d", 0);
            if (g_mi_sys_internal_apis.mi_sys_MMA_Alloc(NULL, (MI_U8 *)cmd, s32CtrlSize, &u64MiuAddr))
            {
                CamOsPrintf("fail to allocate memory for %s, size=%lu\n", cmd, (unsigned long)s32CtrlSize);
                return n;
            }
            pstLog->addr_param[0].addr = u64MiuAddr >> 4;
            pstLog->addr_param[0].size = s32CtrlSize >> 4;
        }
        bSize = TRUE;
    }

    if (s32CoreCtrlSize != -1 && pstLog->corectrl_log_param[0].size != s32CoreCtrlSize >> 4)
    {
        if (pstLog->corectrl_log_param[0].addr)
        {
            g_mi_sys_internal_apis.mi_sys_MMA_Free((MI_PHY)pstLog->corectrl_log_param[0].addr << 4);
            pstLog->corectrl_log_param[0].addr = 0;
            pstLog->corectrl_log_param[0].size = 0;
        }
        if (s32CoreCtrlSize)
        {
            CamOsSprintf(cmd, "ipu_corectrl_log_%d", 0);
            if (g_mi_sys_internal_apis.mi_sys_MMA_Alloc(NULL, (MI_U8 *)cmd, s32CoreCtrlSize, &u64MiuAddr))
            {
                CamOsPrintf("fail to allocate memory for %s, size=%lu\n", cmd, (unsigned long)s32CoreCtrlSize);
                return n;
            }
            pstLog->corectrl_log_param[0].addr = u64MiuAddr >> 4;
            pstLog->corectrl_log_param[0].size = s32CoreCtrlSize >> 4;
        }
        bSize = TRUE;
    }

    if (bSize)
        pstLog->u32IpuLogEnable = pstLog->addr_param[0].size || pstLog->corectrl_log_param[0].size;

    if (bCtrl)
        pstLog->ipu_ctrl_crc_cfg = s32Ctrl;
    if (bCoreCtrl)
        pstLog->ipu_cctrl_crc_cfg = s32CoreCtrl;

    if (bCtrl || bCoreCtrl || bSize)
        MI_IPU_Update_IpuLog_Param(pstLog);

    return n;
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
    unsigned int freq_mhz = CamOsStrtoul(buf, NULL, 0);
    int          ret;

    if (!freq_mhz)
        return -EINVAL;

    MI_IPU_DevInUse_Lock(E_DevInUse_Debug);
    ret = _MI_IPU_Scaling_Freq(freq_mhz, FALSE, !stDrvStruct.u32IpuAliveStatus);
    MI_IPU_DevInUse_Unlock(E_DevInUse_Debug);

    return ret ? -EINVAL : n;
}

static int version_show(CamProcSeqFile_t *buf)
{
    char temp[256];
    int  len = 0;

    if (stDrvStruct.stIpuLibVer.lib_ver[0])
        len += CamOsSprintf(temp + len, "lib version: %s\n", stDrvStruct.stIpuLibVer.lib_ver);
    len += CamOsSprintf(temp + len, "driver version: %s\n", IPU_DRV_VERSION);
    if (stDrvStruct.lfw_ver[0])
        CamOsSprintf(temp + len, "firmware version: %s\n", stDrvStruct.lfw_ver);
    CamProcSeqPrintf(buf, "%s", temp);
    return 0;
}

static int debug_show(CamProcSeqFile_t *buf)
{
    CamProcSeqPrintf(buf, "%s\n", stDrvStruct.u32Debug ? "on" : "off");
    return 0;
}

static int debug_store(const char *buf, int n)
{
    return _MI_IPU_ParseSwitch(buf, &stDrvStruct.u32Debug) ? -EINVAL : n;
}

static int time_stat_show(CamProcSeqFile_t *buf)
{
    MI_IPU_Drv_CHN_t *pstCHN;
    char              temp[512];
    int               len;
    int               i;

    if (perfMonitor)
    {
        CamOsTsemDown(&stDrvStruct.stChnTsem);
        len = CamOsSprintf(temp, "you can \"echo interval > /sys/dla/time_stat\" to modify statistic interval, default is 1000, unit "
                                 "is millisecond\nEach channel time statistic(us):\n");
        for (i = 0; i < MI_IPU_MAX_CHN; i++)
        {
            pstCHN = stDrvStruct.pastCHN[i];
            if (pstCHN)
                len += CamOsSprintf(temp + len, "[channel%d] avg:%llu min: %llu max: %llu\n", i, pstCHN->stTimeConsume.u64Avg,
                                    pstCHN->stTimeConsume.u64Min, pstCHN->stTimeConsume.u64Max);
        }
        CamOsTsemUp(&stDrvStruct.stChnTsem);
    }
    else
    {
        CamOsSprintf(temp, "time stat function is off, please add perfMonitor=1 to mi_ipu driver parameter to open this function\n");
    }

    CamProcSeqPrintf(buf, "%s", temp);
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
    return _MI_IPU_ParseSwitch(buf, &stDrvStruct.u32MonitorBusClkEn) ? -EINVAL : n;
}

static MI_IPU_Task_t *_MI_IPU_Track_Find(pid_t tgid)
{
    MI_IPU_Task_t *task;

    CAM_OS_LIST_FOR_EACH_ENTRY(task, &stDrvStruct.stDeviceThread.stThreadListHead, entry)
    {
        if (task->tgid == tgid)
            return task;
    }

    return NULL;
}

static MI_S32 _MI_IPU_Track_Get_CHN(MI_IPU_CHN channel, pid_t tgid)
{
    MI_IPU_Task_t *    task;
    MI_IPU_CHN_List_t *pstChn;

    pstChn = CamOsMemAlloc(sizeof(MI_IPU_CHN_List_t));
    if (!pstChn)
    {
        CamOsPrintf("no enough memory to allocate channel_list\n");
        return E_IPU_ERR_NO_MEMORY;
    }
    pstChn->channel = channel;

    CamOsMutexLock(&stDrvStruct.stDeviceThread.stThreadMutex);
    task = _MI_IPU_Track_Find(tgid);
    if (task)
        CAM_OS_LIST_ADD_TAIL(&pstChn->entry, &task->chn_list_head);
    CamOsMutexUnlock(&stDrvStruct.stDeviceThread.stThreadMutex);

    if (!task)
    {
        CamOsMemRelease(pstChn);
        CamOsPrintf("no find matched task_list when get channel, pid=%d\n", tgid);
        return 1;
    }

    return 0;
}

static MI_S32 _MI_IPU_Track_Put_CHN(MI_IPU_CHN channel, pid_t tgid)
{
    MI_IPU_Task_t *    task;
    MI_IPU_CHN_List_t *pstChn;

    CamOsMutexLock(&stDrvStruct.stDeviceThread.stThreadMutex);
    task = _MI_IPU_Track_Find(tgid);
    if (!task)
    {
        CamOsMutexUnlock(&stDrvStruct.stDeviceThread.stThreadMutex);
        CamOsPrintf("no find matched task_list when put channel, pid=%d\n", tgid);
        return 1;
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(pstChn, &task->chn_list_head, entry)
    {
        if (pstChn->channel == channel)
        {
            CAM_OS_LIST_DEL(&pstChn->entry);
            CamOsMutexUnlock(&stDrvStruct.stDeviceThread.stThreadMutex);
            CamOsMemRelease(pstChn);
            return 0;
        }
    }
    CamOsMutexUnlock(&stDrvStruct.stDeviceThread.stThreadMutex);
    CamOsPrintf("no find matched chn_list in task(%d) list\n", tgid);

    return 1;
}

MI_S32 MI_IPU_TrackThreadInit(pid_t tgid)
{
    MI_IPU_Task_t *task;
    MI_S32         s32Ret = 0;

    CamOsMutexLock(&stDrvStruct.stDeviceThread.stThreadMutex);
    if (!stDrvStruct.stDeviceThread.s32Threads)
        mi_ipu_register();
    stDrvStruct.stDeviceThread.s32Threads++;

    task = _MI_IPU_Track_Find(tgid);
    if (!task)
    {
        task = CamOsMemCalloc(1, sizeof(MI_IPU_Task_t));
        if (task)
        {
            task->tgid = tgid;
            CAM_OS_INIT_LIST_HEAD(&task->chn_list_head);
            CAM_OS_LIST_ADD_TAIL(&task->entry, &stDrvStruct.stDeviceThread.stThreadListHead);
        }
    }

    if (task)
    {
        task->u32OpenCnt++;
    }
    else
    {
        CamOsPrintf("no enough memory to allocate track_task\n");
        s32Ret = E_IPU_ERR_NO_MEMORY;
    }
    CamOsMutexUnlock(&stDrvStruct.stDeviceThread.stThreadMutex);

    return s32Ret;
}

MI_S32 MI_IPU_TrackThreadExit(pid_t tgid)
{
    MI_IPU_Task_t *    task;
    MI_IPU_CHN_List_t *pstChn;
    MI_IPU_CHN_List_t *pstNext;

    CamOsMutexLock(&stDrvStruct.stDeviceThread.stThreadMutex);
    task = _MI_IPU_Track_Find(tgid);
    if (task && --task->u32OpenCnt)
    {
        stDrvStruct.stDeviceThread.s32Threads--;
        CamOsMutexUnlock(&stDrvStruct.stDeviceThread.stThreadMutex);
        return 0;
    }
    if (task)
        CAM_OS_LIST_DEL(&task->entry);
    CamOsMutexUnlock(&stDrvStruct.stDeviceThread.stThreadMutex);

    if (task)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstChn, pstNext, &task->chn_list_head, entry)
        {
            CamOsPrintf("collect channel%u's resource\n", pstChn->channel);
            MI_IPU_ThreadDestroyCHN(pstChn->channel);
            CAM_OS_LIST_DEL(&pstChn->entry);
            CamOsMemRelease(pstChn);
        }

        if (stDrvStruct.stDeviceLock.pid != tgid)
            MI_IPU_IMPL_DeviceLock(tgid);
        _MI_IPU_ThreadDestroyDevice(task);
        MI_IPU_IMPL_DeviceUnlock();

        CamOsMemRelease(task);
    }

    CamOsMutexLock(&stDrvStruct.stDeviceThread.stThreadMutex);
    stDrvStruct.stDeviceThread.s32Threads--;
    if (!stDrvStruct.stDeviceThread.s32Threads)
        mi_ipu_unregister();
    if (stDrvStruct.stDeviceLock.pid == tgid)
        MI_IPU_IMPL_DeviceUnlock();
    MI_IPU_Track_SuspendQueue_Process(tgid);
    CamOsMutexUnlock(&stDrvStruct.stDeviceThread.stThreadMutex);

    return 0;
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

MI_S32 MI_IPU_Init(ipu_dev_t **ppstIpuDev, IPU_Task_Struct_t **ppastTaskStruct, MI_IPU_drv_struct **ppstDrvStruct)
{
    int i;

    CamOsMemset(&stDrvStruct, 0, sizeof(stDrvStruct));
    CamOsTsemInit(&stDrvStruct.stDeviceLock.stDeviceTsem, 1);
    CamOsMutexInit(&stDrvStruct.stDeviceThread.stThreadMutex);
    CAM_OS_INIT_LIST_HEAD(&stDrvStruct.stDeviceThread.stThreadListHead);
    stDrvStruct.u32MonitorBusClkEn = 1;

    _MI_IPU_LinuxInit();
    _MI_IPU_ProcFsCallback_Init();

    *ppstDrvStruct = &stDrvStruct;
    MI_IPU_Mapping_Riu_ChipTop_IPU_Space(ppstIpuDev, ppastTaskStruct, &stDrvStruct);

    CamOsTsemInit(&stDrvStruct.stFreqInfo.freq_scaling_sem, 1);
    _MI_IPU_GetPllClk();
    stDrvStruct.stFreqInfo.ipu_cur_freq      = IPU_DEFAULT_FREQ;
    stDrvStruct.stFreqInfo.ipu_max_safe_freq = IPU_MAX_FREQ;

    for (i = 0; i < TASK_PRIO_NUM; i++)
        CAM_OS_INIT_LIST_HEAD(&stDrvStruct.st_task_rq.astTaskList[i]);
    stDrvStruct.st_task_rq.s32MaxRunningCnt = 0;
    stDrvStruct.st_task_rq.pstFirstEntity   = NULL;
    stDrvStruct.st_task_rq.s32FirstPrio     = TASK_PRIO_MAX;
    CamOsSpinInit(&stDrvStruct.st_task_rq.stSpinlock);

    for (i = 0; i < IPU_CORE_NUM; i++)
        CamOsSpinInit(&stDrvStruct.stIpuUtil.astSpinlock[i]);

    if (perfMonitor)
    {
        _MI_IPU_Update_ChnTimeConsumeRange(IPU_TIME_RANGE);
        CamOsTsemInit(&stDrvStruct.stChnTsem, 1);
    }

    CamOsTsemInit(&stDrvStruct.stPowerManage.stTsem, 1);
    CamOsTsemInit(&stDrvStruct.stSuspendQueueRecord.stTsem, 1);
    CamOsSpinInit(&_stSpinLockForInvokeCnt);
    MI_IPU_Init_GlobalVar();
    CamOsMutexInit(&stDrvStruct.stChnIdMutex);

    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        CamOsTsemInit(&stDrvStruct.stCoreSem.astVariablesem[i], 0);
        CamOsTsemInit(&stDrvStruct.stCoreSem.astResumeSem[i], 0);
        CamOsTsemInit(&stDrvStruct.stCoreSem.astTaskSem[i], 0);
    }

    for (i = 0; i < MI_IPU_MAX_CHN; i++)
        CamOsRwsemInit(&stDrvStruct.astChnResRWsem[i]);

    return 0;
}

MI_S32 MI_IPU_Deinit(ipu_dev_t **ppstIpuDev)
{
    int i;

    CamOsTsemDeinit(&stDrvStruct.stDeviceLock.stDeviceTsem);
    CamOsMutexDestroy(&stDrvStruct.stDeviceThread.stThreadMutex);
    MI_IPU_Unmap_ChipTop_IPU_Space(ppstIpuDev, &stDrvStruct);
    MI_IPU_PutPllClk(stDrvStruct.stPll.pIpuPll);
    stDrvStruct.stPll.pIpuPll = NULL;
    CamOsTsemDeinit(&stDrvStruct.stFreqInfo.freq_scaling_sem);
    CamOsSpinDeinit(&stDrvStruct.st_task_rq.stSpinlock);

    for (i = 0; i < IPU_CORE_NUM; i++)
        CamOsSpinDeinit(&stDrvStruct.stIpuUtil.astSpinlock[i]);

    if (perfMonitor)
        CamOsTsemDeinit(&stDrvStruct.stChnTsem);

    CamOsTsemDeinit(&stDrvStruct.stPowerManage.stTsem);
    CamOsTsemDeinit(&stDrvStruct.stSuspendQueueRecord.stTsem);
    CamOsSpinDeinit(&_stSpinLockForInvokeCnt);
    MI_IPU_Deinit_GlobalVar();
    CamOsMutexDestroy(&stDrvStruct.stChnIdMutex);

    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        CamOsTsemDeinit(&stDrvStruct.stCoreSem.astVariablesem[i]);
        CamOsTsemDeinit(&stDrvStruct.stCoreSem.astResumeSem[i]);
        CamOsTsemDeinit(&stDrvStruct.stCoreSem.astTaskSem[i]);
    }

    for (i = 0; i < MI_IPU_MAX_CHN; i++)
        CamOsRwsemDeinit(&stDrvStruct.astChnResRWsem[i]);

    return 0;
}
