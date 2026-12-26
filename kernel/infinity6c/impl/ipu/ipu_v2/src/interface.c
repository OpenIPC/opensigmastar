#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "../../../../interface/include/internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "../../../../mhal/include/common/mhal_common.h"
#include "../../../../mhal/include/common/mhal_cmdq.h"
#include "../../../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../../../interface/include/sys/mi_sys_internal.h"
#include "../../../../interface/include/ipu/hal_ipu_datatype.h"
#include "mi_ipu_datatype.h"
#include "../../../../interface/include/ipu/ipu_datatype_internal.h"
#include "../../../../interface/include/ipu/ipu_common_datatype.h"
#include "../../../../interface/include/ipu/ipu_ccif_datatype.h"
#include "../../../../interface/include/ipu/mi_ipu_internal_datatype.h"
#include "../../../../interface/include/ipu/run_queue.h"
#include "../../../../interface/include/ipu/ipu_task.h"
#include "../../../../interface/include/ipu/hal_ipu_private.h"

#include <linux/kernel.h>
#include <linux/kobject.h>
#include <linux/moduleparam.h>
#include <linux/sched.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/sysfs.h>
#include <linux/uaccess.h>
#include <linux/vmalloc.h>
#include "cam_os_util_list.h"
#include "cam_proc_wrapper.h"
#include "cam_sysfs.h"

#define IPU_DRV_VERSION "v1.0.21"

#define IPU_MAX_CHN_NUM       48
#define IPU_TASK_DEPTH        3
#define IPU_TASK_DEPTH_RT     2
#define IPU_DEFAULT_FREQ      800
#define IPU_DEFAULT_TIMERANGE 1000
#define IPU_MAX_TENSOR_NUM    60
#define IPU_MAX_BATCH_TYPES   10
#define IPU_MAX_TASK_NUM      1024
#define IPU_VAR_GROUP_NUM     4

#define E_IPU_ERR_CHN_INVALID    1
#define E_IPU_ERR_CHN_EXIST      2
#define E_IPU_ERR_CHN_NOT_EXIST  3
#define E_IPU_ERR_NO_MEMORY      4
#define E_IPU_ERR_TENSOR_ADDR    6
#define E_IPU_ERR_TENSOR_CNT     12
#define E_IPU_ERR_MAP_FAILED     13
#define E_IPU_ERR_DEV_NOT_LOCKED 21
#define E_IPU_ERR_COPY_FROM_USER 25
#define E_IPU_ERR_BOOT_PARAM     28
#define E_IPU_ERR_SHUTDOWN_PARAM 29
#define E_IPU_ERR_RESET_OFF      36
#define E_IPU_ERR_TASK_CNT       37
#define E_IPU_ERR_BATCH_TYPE     38
#define E_IPU_ERR_NO_RESET_IPU   42
#define E_IPU_ERR_MODEL_ADDR     44
#define E_IPU_ERR_VARIABLE_ADDR  45

MI_BOOL IS_PRINT_MATCH_ipu(int level, const char *file, const char *func);

CamProcEntry_t *MI_DEVICE_GetSelfDir_ipu(void);
CamProcEntry_t *MI_SYS_Proc_CommonRealGetSelfDir(CamProcEntry_t *proc_dir_entry);

static inline MI_S32 _MI_IPU_Track_Get_CHN(MI_IPU_CHN channel, pid_t tgid);
static inline MI_S32 _MI_IPU_Track_Put_CHN(MI_IPU_CHN channel, pid_t tgid);

static MI_IPU_drv_struct stDrvStruct;
static MI_IPU_drv_struct *pstDrvStruct = &stDrvStruct;
static CamOsRwsem_t       astChnRwsem[IPU_MAX_CHN_NUM];
static pid_t              atChnOwner[IPU_MAX_CHN_NUM];

int perfMonitor;
module_param(perfMonitor, int, 0644);

MI_S32 MI_IPU_IMPL_DeviceLock(pid_t tgid)
{
    CamOsTsemDown(&stDrvStruct.stDeviceLock.stDeviceTsem);
    stDrvStruct.stDeviceLock.pid = current->tgid;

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

static inline MI_S32 MI_IPU_IMPL_CreateDeviceRecord(MI_IPU_RecLockedIpu_t *pstLockedIpu)
{
    MI_U32         u32DevId;
    MI_U32         u32LockedIpu = pstLockedIpu->u32LockedIpu;
    MI_IPU_Task_t *task;

    CamOsMutexLock(&stDrvStruct.stDeviceThread.stThreadMutex);
    CAM_OS_LIST_FOR_EACH_ENTRY(task, &stDrvStruct.stDeviceThread.stThreadListHead, entry)
    {
        if (pstLockedIpu->pid == task->tgid)
        {
            for (u32DevId = 0; u32DevId < 1; u32DevId++)
            {
                if (u32LockedIpu & (1 << u32DevId))
                {
                    task->astVariableRef[pstLockedIpu->u32VariableGroup].as32VariableRefCnt[u32DevId]++;
                }
            }
            break;
        }
    }
    CamOsMutexUnlock(&stDrvStruct.stDeviceThread.stThreadMutex);

    if (&task->entry == &stDrvStruct.stDeviceThread.stThreadListHead)
    {
        CamOsPrintf("Error: didn't find task%d when lock ipu\n", pstLockedIpu->pid);
        return -1;
    }

    return 0;
}

static inline MI_S32 MI_IPU_IMPL_DestroyDeviceRecord(MI_IPU_RecUnlockedIpu_t *pstUnlockedIpu)
{
    MI_U32         u32DevId;
    MI_U32         u32UnRefCnt   = 0;
    MI_U32         u32UnlockedIpu = pstUnlockedIpu->u32UnlockedIpu;
    MI_IPU_Task_t *task;

    CamOsMutexLock(&stDrvStruct.stDeviceThread.stThreadMutex);
    CAM_OS_LIST_FOR_EACH_ENTRY(task, &stDrvStruct.stDeviceThread.stThreadListHead, entry)
    {
        if (pstUnlockedIpu->pid == task->tgid)
        {
            for (u32DevId = 0; u32DevId < 1; u32DevId++)
            {
                if (u32UnlockedIpu & (1 << u32DevId))
                {
                    if (task->astVariableRef[pstUnlockedIpu->u32VariableGroup].as32VariableRefCnt[u32DevId] > 0)
                    {
                        task->astVariableRef[pstUnlockedIpu->u32VariableGroup].as32VariableRefCnt[u32DevId]--;
                    }
                    else
                    {
                        u32UnRefCnt++;
                    }
                }
            }
            break;
        }
    }
    CamOsMutexUnlock(&stDrvStruct.stDeviceThread.stThreadMutex);

    if (&task->entry == &stDrvStruct.stDeviceThread.stThreadListHead)
    {
        CamOsPrintf("Error: didn't find task%d when unlock ipu\n", pstUnlockedIpu->pid);
        return -1;
    }

    return u32UnRefCnt;
}

static inline void dla_poweron(void)
{
}

static inline void dla_poweroff(void)
{
}

MI_S32 MI_IPU_IMPL_GetChannelId(MI_IPU_CHN *ptChnId, pid_t tgid)
{
    MI_S32 id;
    MI_S32 s32Ret = E_IPU_ERR_CHN_INVALID;

    *ptChnId = 256;

    CamOsMutexLock(&stDrvStruct.stChnIdMutex);
    for (id = 0; id < IPU_MAX_CHN_NUM; id++)
    {
        if (!stDrvStruct.baChnBeUsed[id])
        {
            stDrvStruct.baChnBeUsed[id] = TRUE;
            atChnOwner[id]              = tgid;
            *ptChnId                    = id;
            _MI_IPU_Track_Get_CHN(id, tgid);
            s32Ret = 0;
            break;
        }
    }
    CamOsMutexUnlock(&stDrvStruct.stChnIdMutex);

    return s32Ret;
}

static MI_S32 _MI_IPU_CheckOwner(MI_U32 u32ChnId, pid_t tgid)
{
    if (stDrvStruct.baChnBeUsed[u32ChnId] && atChnOwner[u32ChnId] != tgid)
    {
        CamOsPrintf("channel%u belongs to process %d, not to %d\n", u32ChnId, atChnOwner[u32ChnId], tgid);
        return E_IPU_ERR_CHN_INVALID;
    }

    return 0;
}

MI_S32 MI_IPU_IMPL_PutChannelId(MI_IPU_CHN *ptChnId, pid_t tgid)
{
    MI_S32 s32Ret;

    if (*ptChnId >= IPU_MAX_CHN_NUM)
    {
        return E_IPU_ERR_CHN_INVALID;
    }

    CamOsRwsemDownWrite(&astChnRwsem[*ptChnId]);
    CamOsMutexLock(&stDrvStruct.stChnIdMutex);
    s32Ret = _MI_IPU_CheckOwner(*ptChnId, tgid);
    if (!s32Ret && !stDrvStruct.baChnBeUsed[*ptChnId])
    {
        CamOsPrintf("channel%u is not exist\n", *ptChnId);
        s32Ret = E_IPU_ERR_CHN_NOT_EXIST;
    }
    else if (!s32Ret && stDrvStruct.pastCHN[*ptChnId])
    {
        CamOsPrintf("channel%u is not destroyed yet\n", *ptChnId);
        s32Ret = E_IPU_ERR_CHN_EXIST;
    }

    if (!s32Ret)
    {
        stDrvStruct.baChnBeUsed[*ptChnId] = FALSE;
        _MI_IPU_Track_Put_CHN(*ptChnId, tgid);
    }
    CamOsMutexUnlock(&stDrvStruct.stChnIdMutex);
    CamOsRwsemUpWrite(&astChnRwsem[*ptChnId]);

    return s32Ret;
}

MI_S32 MI_IPU_IMPL_GetFwInfo(MI_IPU_Fw_Info_t *pstFwInfo)
{
    *pstFwInfo = stDrvStruct.stFwInfo;

    return 0;
}

MI_S32 MI_IPU_IMPL_SetFwInfo(MI_IPU_Fw_Info_t *pstFwInfo)
{
    stDrvStruct.stFwInfo = *pstFwInfo;

    return 0;
}

MI_S32 MI_IPU_IMPL_CreateDev(MI_IPU_DevParam_t *pstDevParam, pid_t tgid)
{
    MI_S32                i;
    MI_S32                s32Ret = 0;
    MI_S32                s32DevId;
    MI_IPU_InitParam_t    stInitParam;
    MI_IPU_RecLockedIpu_t stLockedIpu;

    if (pstDevParam->u32VariableGroup >= IPU_VAR_GROUP_NUM)
    {
        CamOsPrintf("Error: invalid variable group: %u\n", pstDevParam->u32VariableGroup);
        return E_IPU_ERR_BOOT_PARAM;
    }

    if (!stDrvStruct.u32IpuAliveStatus)
    {
        memset(&stDrvStruct.stIpuLibVer, 0, sizeof(stDrvStruct.stIpuLibVer));
        memset(stDrvStruct.lfw_ver, 0, sizeof(stDrvStruct.lfw_ver));
        memset(&stDrvStruct.stDevInfo, 0, sizeof(stDrvStruct.stDevInfo));
    }

    for (i = 0; i < E_DevInUse_Max; i++)
    {
        MI_IPU_DevInUse_Lock(i);
    }

    for (s32DevId = 0; s32DevId < 1; s32DevId++)
    {
        if (pstDevParam->u32BootArg & (1 << s32DevId))
        {
            stInitParam.u32VariableGroup      = pstDevParam->u32VariableGroup;
            stInitParam.u32MaxVariableBufSize = pstDevParam->u32VariableSize;

            s32Ret = MI_IPU_Create_Dev(s32DevId, &stInitParam, IPU_TASK_DEPTH, IPU_TASK_DEPTH_RT);
            if (s32Ret)
            {
                goto create_fail;
            }
        }
    }

    for (i = 0; i < E_DevInUse_Max; i++)
    {
        MI_IPU_DevInUse_Unlock(i);
    }

    stLockedIpu.pid              = current->tgid;
    stLockedIpu.u32LockedIpu     = pstDevParam->u32BootArg;
    stLockedIpu.u32VariableGroup = pstDevParam->u32VariableGroup;
    MI_IPU_IMPL_CreateDeviceRecord(&stLockedIpu);

    return 0;

create_fail:
    if (!stDrvStruct.u32IpuAliveStatus)
    {
        stDrvStruct.bIpuTopInit         = FALSE;
        stDrvStruct.bIpuSchedPolicyInit = FALSE;
        stDrvStruct.bIpuHwSemInit       = FALSE;
        MI_IPU_Shutdown_SysTop();
    }

    for (i = 0; i < E_DevInUse_Max; i++)
    {
        MI_IPU_DevInUse_Unlock(i);
    }

    return s32Ret;
}

MI_S32 MI_IPU_IMPL_DestroyDev(MI_IPU_DestroyParam_t *pstDestroyParam, pid_t tgid)
{
    MI_S32                  i;
    MI_S32                  s32DevId;
    MI_S32                  s32Ret         = E_IPU_ERR_DEV_NOT_LOCKED;
    MI_U32                  u32ShutdownArg = pstDestroyParam->u32Ipu;
    MI_IPU_RecUnlockedIpu_t stUnlockedIpu;
    MI_U32                  u32IpuAliveStatusTemp;

    if (pstDestroyParam->u32VariableGroup >= IPU_VAR_GROUP_NUM)
    {
        CamOsPrintf("Error: invalid variable group: %u\n", pstDestroyParam->u32VariableGroup);
        return E_IPU_ERR_SHUTDOWN_PARAM;
    }

    for (i = 0; i < E_DevInUse_Max; i++)
    {
        MI_IPU_DevInUse_Lock(i);
    }

    u32IpuAliveStatusTemp = stDrvStruct.u32IpuAliveStatus;

    for (s32DevId = 0; s32DevId < 1; s32DevId++)
    {
        if (u32ShutdownArg & (1 << s32DevId))
        {
            stUnlockedIpu.pid              = current->tgid;
            stUnlockedIpu.u32UnlockedIpu   = 1 << s32DevId;
            stUnlockedIpu.u32VariableGroup = pstDestroyParam->u32VariableGroup;
            if (!MI_IPU_IMPL_DestroyDeviceRecord(&stUnlockedIpu))
            {
                MI_IPU_Destroy_Dev(s32DevId, pstDestroyParam->u32VariableGroup, E_DestroyDev_Shutdown);
                s32Ret = 0;
            }
        }
    }

    if (!stDrvStruct.u32IpuAliveStatus && u32IpuAliveStatusTemp)
    {
        stDrvStruct.bIpuTopInit         = FALSE;
        stDrvStruct.bIpuSchedPolicyInit = FALSE;
        stDrvStruct.bIpuHwSemInit       = FALSE;
        MI_IPU_Shutdown_SysTop();
    }

    for (i = 0; i < E_DevInUse_Max; i++)
    {
        MI_IPU_DevInUse_Unlock(i);
    }

    return s32Ret;
}

MI_S32 MI_IPU_IMPL_ResetDev(MI_U32 u32ResetIpu)
{
    MI_S32 i;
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

    for (i = 0; i < E_DevInUse_Max; i++)
    {
        MI_IPU_DevInUse_Lock(i);
    }

    s32Ret = MI_IPU_Reset_Dev(u32ResetIpu);
    if (s32Ret)
    {
        CamOsPrintf("fail to reset ipu:0x%x\n", u32ResetIpu);
    }

    for (i = 0; i < E_DevInUse_Max; i++)
    {
        MI_IPU_DevInUse_Unlock(i);
    }

    return s32Ret;
}

MI_S32 MI_IPU_IMPL_RecoverDevStat(MI_U32 u32ResetIpu)
{
    MI_S32 i;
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

    for (i = 0; i < E_DevInUse_Max; i++)
    {
        MI_IPU_DevInUse_Lock(i);
    }

    s32Ret = MI_IPU_Recover_DevStat(u32ResetIpu);
    if (s32Ret)
    {
        CamOsPrintf("fail to recover ipu queue status:0x%x\n", u32ResetIpu);
    }

    for (i = 0; i < E_DevInUse_Max; i++)
    {
        MI_IPU_DevInUse_Unlock(i);
    }

    return s32Ret;
}

static inline int _MI_IPU_ThreadDestroyDevice(MI_IPU_Task_t *task)
{
    MI_S32            i;
    MI_S32            s32DevId;
    MI_S32            group;
    MI_IPU_DevInfo_t *pstDevInfo = &stDrvStruct.stDevInfo;
    MI_U32            u32IpuAliveStatusTemp;

    for (i = 0; i < E_DevInUse_Max; i++)
    {
        MI_IPU_DevInUse_Lock(i);
    }

    u32IpuAliveStatusTemp = stDrvStruct.u32IpuAliveStatus;

    for (group = 0; group < 4; group++)
    {
        for (s32DevId = 0; s32DevId < 1; s32DevId++)
        {
            if (pstDevInfo->astVariableGroupInfo[group].as32VariableRefCnt[s32DevId]
                < task->astVariableRef[group].as32VariableRefCnt[s32DevId])
            {
                CamOsPrintf("Error: reference count is wrong: %d %d\n",
                            pstDevInfo->astVariableGroupInfo[group].as32VariableRefCnt[s32DevId],
                            task->astVariableRef[group].as32VariableRefCnt[s32DevId]);
            }

            while (task->astVariableRef[group].as32VariableRefCnt[s32DevId] > 0)
            {
                task->astVariableRef[group].as32VariableRefCnt[s32DevId]--;
                MI_IPU_Destroy_Dev(s32DevId, group, E_DestroyDev_Shutdown);
            }
        }
    }

    if (!stDrvStruct.u32IpuAliveStatus && u32IpuAliveStatusTemp)
    {
        stDrvStruct.bIpuTopInit         = FALSE;
        stDrvStruct.bIpuSchedPolicyInit = FALSE;
        stDrvStruct.bIpuHwSemInit       = FALSE;
        MI_IPU_Shutdown_SysTop();
    }

    for (i = 0; i < E_DevInUse_Max; i++)
    {
        MI_IPU_DevInUse_Unlock(i);
    }

    return 0;
}

static inline MI_S32 _MI_IPU_CheckChannelId(MI_U32 u32ChnId)
{
    if (u32ChnId >= IPU_MAX_CHN_NUM)
    {
        CamOsPrintf("channel%u exceed max channel limit:%d\n", u32ChnId, IPU_MAX_CHN_NUM);
        return E_IPU_ERR_CHN_INVALID;
    }

    return 0;
}

static inline MI_S32 _MI_IPU_CreateChannelCheck(MI_U32 u32ChnId)
{
    if (!stDrvStruct.baChnBeUsed[u32ChnId])
    {
        CamOsPrintf("channel%u is not exist\n", u32ChnId);
        return E_IPU_ERR_CHN_NOT_EXIST;
    }

    if (stDrvStruct.pastCHN[u32ChnId])
    {
        CamOsPrintf("error: channel%u exists\n", u32ChnId);
        return E_IPU_ERR_CHN_EXIST;
    }

    return 0;
}

static inline MI_S32 _MI_IPU_CheckChannel(MI_U32 u32ChnId)
{
    if (!stDrvStruct.pastCHN[u32ChnId])
    {
        CamOsPrintf("channel%u is not exist\n", u32ChnId);
        return E_IPU_ERR_CHN_NOT_EXIST;
    }

    return 0;
}

static MI_BOOL _MI_IPU_IsMmaRange(MI_U32 u32Addr, MI_U32 u32Size)
{
    return mi_sys_PhyAddrIsInMmaHeapRange((MI_PHY)u32Addr << 4, max(1U, u32Size));
}

static MI_BOOL _MI_IPU_IsModelInMma(MI_IPU_Model_Info_t *pstInfo)
{
    MI_U32 i;

    if (!_MI_IPU_IsMmaRange(pstInfo->u32ModelPhyAddr, pstInfo->u32ModelSize)
        || (pstInfo->u32SwdispDataSize && !_MI_IPU_IsMmaRange(pstInfo->u32SwdispDataPhyAddr, pstInfo->u32SwdispDataSize))
        || (pstInfo->u32IpuFwPhyAddrExt && !_MI_IPU_IsMmaRange(pstInfo->u32IpuFwPhyAddrExt, pstInfo->u32IpuFwSize)))
    {
        return FALSE;
    }

    for (i = 0; i < pstInfo->u32TotalBatchTypes; i++)
    {
        if (!_MI_IPU_IsMmaRange(pstInfo->au32OfflineCmdAddr[i], pstInfo->au32OfflineCmdSize[i])
            || (pstInfo->au32MmuCfgSize[i] && !_MI_IPU_IsMmaRange(pstInfo->au32MmuCfgAddr[i], pstInfo->au32MmuCfgSize[i])))
        {
            return FALSE;
        }
    }

    return TRUE;
}

static MI_S32 _MI_IPU_CreateChannel(MI_IPU_Model_Info_t *pstInfo)
{
    MI_S32            i;
    MI_S32            s32Ret;
    MI_U32            u32ChnId = pstInfo->u8ChnId;
    MI_IPU_Drv_CHN_t *pstCHN;

    s32Ret = _MI_IPU_CreateChannelCheck(u32ChnId);
    if (s32Ret)
    {
        return s32Ret;
    }

    if (pstInfo->u32TotalBatchTypes > IPU_MAX_BATCH_TYPES)
    {
        CamOsPrintf("channel%u has too many batch types: %u\n", u32ChnId, pstInfo->u32TotalBatchTypes);
        return E_IPU_ERR_BATCH_TYPE;
    }

    if (pstInfo->u32UserModelAddr)
    {
        if (!_MI_IPU_IsMmaRange(pstInfo->u32UserModelAddr, pstInfo->u32ImgSize))
        {
            CamOsPrintf("Error: invalid model physical address or size: %llx, %u\n",
                        (MI_PHY)pstInfo->u32UserModelAddr << 4, pstInfo->u32ImgSize);
            return E_IPU_ERR_MODEL_ADDR;
        }
    }

    if (!_MI_IPU_IsModelInMma(pstInfo))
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

    pstCHN->stModelInfo.u8ChnId              = pstInfo->u8ChnId;
    pstCHN->stModelInfo.u8IpuAffinity        = pstInfo->u8IpuAffinity;
    pstCHN->stModelInfo.u8HeavyTask          = pstInfo->u8HeavyTask;
    pstCHN->stModelInfo.u32ModelPhyAddr      = pstInfo->u32ModelPhyAddr;
    pstCHN->stModelInfo.u32ModelSize         = pstInfo->u32ModelSize;
    pstCHN->stModelInfo.u32IpuFwPhyAddrExt   = pstInfo->u32IpuFwPhyAddrExt;
    pstCHN->stModelInfo.u32IpuFwSize         = pstInfo->u32IpuFwSize;
    pstCHN->stModelInfo.u32SwdispDataPhyAddr = pstInfo->u32SwdispDataPhyAddr;
    pstCHN->stModelInfo.u32SwdispDataSize    = pstInfo->u32SwdispDataSize;
    pstCHN->stModelInfo.u8Valid              = 1;

    for (i = 0; i < pstInfo->u32TotalBatchTypes; i++)
    {
        pstCHN->stModelInfo.au32OfflineCmdAddr[i] = pstInfo->au32OfflineCmdAddr[i];
        pstCHN->stModelInfo.au32OfflineCmdSize[i] = pstInfo->au32OfflineCmdSize[i];
        pstCHN->stModelInfo.au32MmuCfgAddr[i]     = pstInfo->au32MmuCfgAddr[i];
        pstCHN->stModelInfo.au32MmuCfgSize[i]     = pstInfo->au32MmuCfgSize[i];
    }

    pstCHN->u32TotalBatchTypes = pstInfo->u32TotalBatchTypes;
    pstCHN->u32NonStackSize    = pstInfo->u32NonStackSize;
    pstCHN->u32StackSize       = pstInfo->u32StackSize;

    if (pstCHN->stModelInfo.u32SwdispDataSize)
    {
        MI_PHY phySwdispData      = (MI_PHY)pstCHN->stModelInfo.u32SwdispDataPhyAddr << 4;
        MI_PHY phySwdispDataAlign = phySwdispData & ~(MI_PHY)(PAGE_SIZE - 1);

        pstCHN->stSwdispMem.stSwdispData.pVirtAddrAlign =
            mi_sys_Vmap(phySwdispDataAlign,
                        pstCHN->stModelInfo.u32SwdispDataSize + (phySwdispData - phySwdispDataAlign), FALSE);
        if (!pstCHN->stSwdispMem.stSwdispData.pVirtAddrAlign)
        {
            CamOsMemRelease(pstCHN);
            CamOsPrintf("Error: fail to map swdisp address\n");
            return E_IPU_ERR_MAP_FAILED;
        }
        pstCHN->stSwdispMem.stSwdispData.pVirtAddr =
            pstCHN->stSwdispMem.stSwdispData.pVirtAddrAlign + (phySwdispData - phySwdispDataAlign);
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
    {
        CamOsTsemUp(&stDrvStruct.stChnTsem);
    }

    mi_sys_EnableChannel(stDrvStruct.ipuSysDrvHandle, u32ChnId);

    return 0;
}

MI_S32 MI_IPU_IMPL_CreateCHN(MI_IPU_Model_Info_t *pstInfo, pid_t tgid)
{
    MI_U32 u32ChnId = pstInfo->u8ChnId;
    MI_S32 s32Ret;

    s32Ret = _MI_IPU_CheckChannelId(u32ChnId);
    if (s32Ret)
    {
        return s32Ret;
    }

    CamOsRwsemDownWrite(&astChnRwsem[u32ChnId]);
    s32Ret = _MI_IPU_CheckOwner(u32ChnId, tgid);
    if (!s32Ret)
    {
        s32Ret = _MI_IPU_CreateChannel(pstInfo);
    }
    CamOsRwsemUpWrite(&astChnRwsem[u32ChnId]);

    return s32Ret;
}

static MI_S32 _MI_IPU_DestroyChannel(MI_U32 u32ChnId)
{
    MI_IPU_Drv_CHN_t *pstCHN;
    MI_S32            s32Ret;
    int               i;

    s32Ret = _MI_IPU_CheckChannel(u32ChnId);
    if (s32Ret)
    {
        return s32Ret;
    }
    pstCHN = stDrvStruct.pastCHN[u32ChnId];

    if (pstCHN->stModelInfo.u32SwdispDataSize)
    {
        if (pstCHN->stSwdispMem.stVarMem.pVirtAddrAlign)
        {
            mi_sys_UnVmap(pstCHN->stSwdispMem.stVarMem.pVirtAddrAlign);
        }

        for (i = 0; i < 20; i++)
        {
            if (pstCHN->stSwdispMem.stTensorMem[i].pVirtAddrAlign)
            {
                mi_sys_UnVmap(pstCHN->stSwdispMem.stTensorMem[i].pVirtAddrAlign);
            }
        }

        mi_sys_UnVmap(pstCHN->stSwdispMem.stSwdispData.pVirtAddrAlign);
    }

    if (perfMonitor)
    {
        CamOsSpinDeinit(&pstCHN->stTimeConsume.stSpinlock);
        CamOsTsemDown(&stDrvStruct.stChnTsem);
    }

    CamOsMemRelease(pstCHN);
    stDrvStruct.pastCHN[u32ChnId] = NULL;

    if (perfMonitor)
    {
        CamOsTsemUp(&stDrvStruct.stChnTsem);
    }

    mi_sys_DisableChannel(stDrvStruct.ipuSysDrvHandle, u32ChnId);

    return 0;
}

MI_S32 MI_IPU_IMPL_DestroyCHN(MI_IPU_CHN *pu32ChnId, pid_t tgid)
{
    MI_S32 s32Ret;

    s32Ret = _MI_IPU_CheckChannelId(*pu32ChnId);
    if (s32Ret)
    {
        return s32Ret;
    }

    CamOsRwsemDownWrite(&astChnRwsem[*pu32ChnId]);
    s32Ret = _MI_IPU_CheckOwner(*pu32ChnId, tgid);
    if (!s32Ret)
    {
        s32Ret = _MI_IPU_DestroyChannel(*pu32ChnId);
    }
    CamOsRwsemUpWrite(&astChnRwsem[*pu32ChnId]);

    return s32Ret;
}

static inline MI_S32 MI_IPU_ThreadDestroyCHN(MI_IPU_CHN u32ChnId)
{
    CamOsRwsemDownWrite(&astChnRwsem[u32ChnId]);
    _MI_IPU_DestroyChannel(u32ChnId);
    CamOsRwsemUpWrite(&astChnRwsem[u32ChnId]);

    CamOsMutexLock(&stDrvStruct.stChnIdMutex);
    if (!stDrvStruct.baChnBeUsed[u32ChnId])
    {
        CamOsMutexUnlock(&stDrvStruct.stChnIdMutex);
        CamOsPrintf("channel id%u is not exist\n", u32ChnId);
        return E_IPU_ERR_CHN_NOT_EXIST;
    }
    stDrvStruct.baChnBeUsed[u32ChnId] = FALSE;
    CamOsMutexUnlock(&stDrvStruct.stChnIdMutex);

    return 0;
}

static MI_BOOL _MI_IPU_IsTaskValid(MI_IPU_InOutTensorVector_t *pstVector)
{
    MI_U64 u64Tasks   = 0;
    MI_U64 u64Tensors = 0;
    MI_U64 u64InTask;
    MI_U32 i;

    for (i = 0; i < IPU_MAX_BATCH_TYPES; i++)
    {
        if (!pstVector->au32BatchGroup[i])
        {
            continue;
        }

        u64InTask = (MI_U64)pstVector->au32InputTensorCnt[i] + pstVector->au32OutputTensorCnt[i];
        if (u64InTask > IPU_MAX_TENSOR_NUM)
        {
            return FALSE;
        }
        u64Tasks += pstVector->au32BatchGroup[i];
        u64Tensors += pstVector->au32BatchGroup[i] * u64InTask;
    }

    return u64Tasks == pstVector->u32TaskCnt && u64Tasks <= IPU_MAX_TASK_NUM
           && u64Tensors == (MI_U64)pstVector->u32TotalInputTensors + pstVector->u32TotalOutputTensors;
}

static MI_S32 _MI_IPU_CheckBatchType(MI_IPU_InOutTensorVector_t *pstVector)
{
    MI_U32 u32BatchTypes = stDrvStruct.pastCHN[pstVector->u32Chn]->u32TotalBatchTypes;
    MI_U32 i;

    for (i = 0; i < IPU_MAX_BATCH_TYPES; i++)
    {
        if (pstVector->au32BatchGroup[i] && pstVector->au32BatchModeIndex[i] >= u32BatchTypes)
        {
            CamOsPrintf("Error: channel%u has %u batch types, not type %u\n", pstVector->u32Chn, u32BatchTypes,
                        pstVector->au32BatchModeIndex[i]);
            return E_IPU_ERR_BATCH_TYPE;
        }
    }

    return 0;
}

static MI_S32 _MI_IPU_CheckTensorAddr(MI_IPU_InOutTensorVector_t *pstVector)
{
    MI_U32 i;

    for (i = 0; i < pstVector->u32TotalInputTensors + pstVector->u32TotalOutputTensors; i++)
    {
        if (!_MI_IPU_IsMmaRange(pstVector->pstArrayTensors[i].u32PhyTensorAddr, 1))
        {
            CamOsPrintf("Error: tensor %u is outside of the MMA heaps: %llx\n", i,
                        (MI_PHY)pstVector->pstArrayTensors[i].u32PhyTensorAddr << 4);
            return E_IPU_ERR_TENSOR_ADDR;
        }
    }

    return 0;
}

MI_S32 MI_IPU_IMPL_Invoke(MI_IPU_InOutTensorVector_t *pstVector, pid_t tgid)
{
    MI_BOOL                     bVaild;
    MI_S32                      s32Ret;
    MI_U32                      u32TotalSize;
    MI_IPU_InOutTensorVector_t  stVector;
    MI_IPU_Invoke_t             stInvoke;
    MI_IPU_Invoke_t *           pstInvoke;
    MI_IPU_TensorInternal_t     astArrayTensors[IPU_MAX_TENSOR_NUM];

    s32Ret = _MI_IPU_CheckChannelId(pstVector->u32Chn);
    if (s32Ret)
    {
        return s32Ret;
    }

    if (!pstVector->u32TaskCnt)
    {
        CamOsPrintf("Error: invalid task count: %u\n", pstVector->u32TaskCnt);
        return E_IPU_ERR_TASK_CNT;
    }

    if (!_MI_IPU_IsTaskValid(pstVector))
    {
        CamOsPrintf("Error: invalid number of tensors or tasks: %u + %u, %u\n", pstVector->u32TotalInputTensors,
                    pstVector->u32TotalOutputTensors, pstVector->u32TaskCnt);
        return E_IPU_ERR_TENSOR_CNT;
    }

    if (pstVector->u32VariableSize)
    {
        bVaild =
            mi_sys_PhyAddrIsInMmaHeapRange((MI_PHY)pstVector->u32VariableAddr << 4, pstVector->u32VariableSize);
        if (!bVaild)
        {
            CamOsPrintf("Error: invalid variable physical address or size: %llx, %u\n",
                        (MI_PHY)pstVector->u32VariableAddr << 4, pstVector->u32VariableSize);
            return E_IPU_ERR_VARIABLE_ADDR;
        }
    }

    if (pstVector->u32TaskCnt == 1)
    {
        pstInvoke = &stInvoke;
    }
    else
    {
        u32TotalSize = pstVector->u32TaskCnt * sizeof(MI_IPU_Invoke_t);
        if (u32TotalSize > PAGE_SIZE)
        {
            pstInvoke = vmalloc(u32TotalSize);
        }
        else
        {
            pstInvoke = kmalloc(u32TotalSize, GFP_KERNEL);
        }

        if (!pstInvoke)
        {
            CamOsPrintf("Error: out of memory, count: %u\n", pstVector->u32TaskCnt);
            return E_IPU_ERR_NO_MEMORY;
        }
    }

    memcpy(&stVector, pstVector, sizeof(MI_IPU_InOutTensorVector_t));
    u32TotalSize =
        (stVector.u32TotalInputTensors + stVector.u32TotalOutputTensors) * sizeof(MI_IPU_TensorInternal_t);

    if (pstVector->u32TaskCnt == 1)
    {
        stVector.pstArrayTensors = astArrayTensors;
        if (copy_from_user(astArrayTensors, pstVector->pstArrayTensors, u32TotalSize))
        {
            CamOsPrintf("Error: fail to copy data from user to kernel\n");
            return E_IPU_ERR_COPY_FROM_USER;
        }
    }
    else
    {
        if (u32TotalSize > PAGE_SIZE)
        {
            stVector.pstArrayTensors = vmalloc(u32TotalSize);
        }
        else
        {
            stVector.pstArrayTensors = kmalloc(u32TotalSize, GFP_KERNEL);
        }

        if (!stVector.pstArrayTensors)
        {
            CamOsPrintf("Error: out of memory when allocate tensor array\n");
            s32Ret = E_IPU_ERR_NO_MEMORY;
            goto free_invoke;
        }

        if (copy_from_user(stVector.pstArrayTensors, pstVector->pstArrayTensors, u32TotalSize))
        {
            CamOsPrintf("Error: fail to copy data from user to kernel\n");
            s32Ret = E_IPU_ERR_COPY_FROM_USER;
            goto free_tensors;
        }
    }

    CamOsRwsemDownRead(&astChnRwsem[stVector.u32Chn]);
    s32Ret = _MI_IPU_CheckOwner(stVector.u32Chn, tgid);
    if (!s32Ret)
    {
        s32Ret = _MI_IPU_CheckChannel(stVector.u32Chn);
    }
    if (!s32Ret)
    {
        s32Ret = _MI_IPU_CheckBatchType(&stVector);
    }
    if (!s32Ret)
    {
        s32Ret = _MI_IPU_CheckTensorAddr(&stVector);
    }
    if (!s32Ret)
    {
        s32Ret = MI_IPU_PostTask(&stVector, pstInvoke, stDrvStruct.pastCHN[stVector.u32Chn]);

        pstVector->u32ResetIpu   = stVector.u32ResetIpu;
        pstVector->stRuntimeInfo = stVector.stRuntimeInfo;
    }
    CamOsRwsemUpRead(&astChnRwsem[stVector.u32Chn]);

    if (pstVector->u32TaskCnt <= 1)
    {
        return s32Ret;
    }

free_tensors:
    u32TotalSize =
        (stVector.u32TotalInputTensors + stVector.u32TotalOutputTensors) * sizeof(MI_IPU_TensorInternal_t);
    if (u32TotalSize > PAGE_SIZE)
    {
        vfree(stVector.pstArrayTensors);
    }
    else
    {
        kfree(stVector.pstArrayTensors);
    }

free_invoke:
    u32TotalSize = pstVector->u32TaskCnt * sizeof(MI_IPU_Invoke_t);
    if (u32TotalSize > PAGE_SIZE)
    {
        vfree(pstInvoke);
    }
    else
    {
        kfree(pstInvoke);
    }

    return s32Ret;
}

MI_S32 MI_IPU_IMPL_SetLibVer(MI_IPU_LibVer_t *pstLibVer)
{
    stDrvStruct.stIpuLibVer = *pstLibVer;

    return 0;
}

static inline int mi_ipu_register(void)
{
    mi_sys_ModuleDevInfo_t *    pstModInfo;
    mi_sys_ModuleDevProcfsOps_t pstModuleProcfsOps;

    if (stDrvStruct.stDeviceThread.s32Threads == 0 && !stDrvStruct.ipuSysDrvHandle)
    {
        pstModInfo = CamOsMemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
        if (!pstModInfo)
        {
            MI_SYS_Proc_Print(1, 1, "", "\x1b[1;31m", "fail to alloc mem\n", IS_PRINT_MATCH_ipu, "", "", 0x357);
            return -1;
        }

        memset(pstModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
        pstModInfo->eModuleId          = E_MI_MODULE_ID_IPU;
        pstModInfo->u32DevId           = 0;
        pstModInfo->u32DevPassNum      = 1;
        pstModInfo->u32DevInputPortNum = 1;
        pstModInfo->u32DevOutputPortNum = 1;
        pstModInfo->u32DevChnNum       = IPU_MAX_CHN_NUM;

        memset(&pstModuleProcfsOps, 0, sizeof(mi_sys_ModuleDevProcfsOps_t));

        stDrvStruct.ipuSysDrvHandle = mi_sys_RegisterDev(pstModInfo, NULL, &pstModuleProcfsOps,
                                                         MI_SYS_Proc_CommonRealGetSelfDir(MI_DEVICE_GetSelfDir_ipu()));
        if (!stDrvStruct.ipuSysDrvHandle)
        {
            CamOsPrintf("mi_ipu: mi_sys_RegisterDev error.\n");
        }

        CamOsMemRelease(pstModInfo);
    }

    return 0;
}

static inline int mi_ipu_unregister(void)
{
    if (stDrvStruct.stDeviceThread.s32Threads == 0 && stDrvStruct.ipuSysDrvHandle)
    {
        mi_sys_UnRegisterDev(stDrvStruct.ipuSysDrvHandle);
        stDrvStruct.ipuSysDrvHandle = NULL;
    }

    return 0;
}

static IPU_FreqTable_t stIpuFreqTable[12] = {
    {0x27, 0x7f, 0x45, 1400}, {0x2a, 0x89, 0x0f, 1300}, {0x2e, 0x14, 0x7b, 1200}, {0x32, 0x44, 0xe3, 1100},
    {0x37, 0x4b, 0xc6, 1000}, {0x3d, 0x70, 0xa3, 900},  {0x45, 0x1e, 0xb8, 800},  {0x4e, 0xfe, 0x89, 700},
    {0x5c, 0x28, 0xf5, 600},  {0x6e, 0x97, 0x8d, 500},  {0x8a, 0x3d, 0x70, 400},  {0xb8, 0x51, 0xeb, 300},
};

int MI_IPU_Scaling_Freq(unsigned int freq_mhz)
{
    int index;

    for (index = 0; index < ARRAY_SIZE(stIpuFreqTable); index++)
    {
        if (stIpuFreqTable[index].freq_mhz == freq_mhz)
        {
            CamOsTsemDown(&stDrvStruct.stFreqInfo.freq_scaling_sem);
            if (stDrvStruct.stFreqInfo.ipu_cur_freq != freq_mhz)
            {
                stDrvStruct.stFreqInfo.ipu_cur_freq = freq_mhz;
                Hal_Ipu_ScalingFreq(stDrvStruct.pChipTopSpace, &stIpuFreqTable[index]);
            }
            CamOsTsemUp(&stDrvStruct.stFreqInfo.freq_scaling_sem);
            return 0;
        }
    }

    CamOsPrintf("do not support scaling to %uMHz, miss table\n", freq_mhz);

    return -1;
}

static inline void _MI_IPU_Update_ChnTimeConsumeRange(MI_U32 u32Range)
{
    if (stDrvStruct.u32ChnTimeConsumeRange != u32Range)
    {
        stDrvStruct.u32ChnTimeConsumeRange = u32Range;
    }
}

static ssize_t serial_mode_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    return sprintf(buf, "%s\n", stDrvStruct.u32SerialMode ? "on" : "off");
}

static ssize_t serial_mode_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t n)
{
    if (!strncmp(buf, "on", 2))
    {
        stDrvStruct.u32SerialMode = 1;
    }
    else if (!strncmp(buf, "off", 3))
    {
        stDrvStruct.u32SerialMode = 0;
    }
    else
    {
        return -EINVAL;
    }

    MI_IPU_Update_SerialMode(stDrvStruct.u32SerialMode);

    return n;
}

static struct kobj_attribute serial_mode_attr = __ATTR(serial_mode, 0644, serial_mode_show, serial_mode_store);

static ssize_t auto_reset_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    return sprintf(buf, "%s\n", stDrvStruct.u32AutoReset ? "on" : "off");
}

static ssize_t auto_reset_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t n)
{
    if (!strncmp(buf, "on", 2))
    {
        stDrvStruct.u32AutoReset = 1;
    }
    else if (!strncmp(buf, "off", 3))
    {
        stDrvStruct.u32AutoReset = 0;
    }
    else
    {
        return -EINVAL;
    }

    return n;
}

static struct kobj_attribute auto_reset_attr = __ATTR(auto_reset, 0644, auto_reset_show, auto_reset_store);

static inline ssize_t ipu_log_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    ssize_t n = 0;
    MI_U32  u32DevId;

    if (!stDrvStruct.ipu_log_param.u32IpuLogEnable)
    {
        return sprintf(buf,
                       "ipu log is off\nusage: ctrl_size=0x800000 corectrl_size=0x800000 ctrl=0xffffff "
                       "corectrl=0x1fff\n");
    }

    for (u32DevId = 0; u32DevId < 1; u32DevId++)
    {
        n += sprintf(buf + n,
                     "[ipu%u] ctrl addr=%llx total_size=%u used_size=%u corectrl addr=%llx total_size=%u used_size=%u "
                     "ctrl=%x cctrl=%x\n",
                     u32DevId, (MI_PHY)stDrvStruct.ipu_log_param.addr_param[u32DevId].addr << 5,
                     stDrvStruct.ipu_log_param.addr_param[u32DevId].size << 5,
                     stDrvStruct.ipu_log_param.addr_param[u32DevId].used_size,
                     (MI_PHY)stDrvStruct.ipu_log_param.corectrl_log_param[u32DevId].addr << 5,
                     stDrvStruct.ipu_log_param.corectrl_log_param[u32DevId].size << 5,
                     stDrvStruct.ipu_log_param.corectrl_log_param[u32DevId].used_size,
                     stDrvStruct.ipu_log_param.ipu_ctrl_crc_cfg, stDrvStruct.ipu_log_param.ipu_cctrl_crc_cfg);
    }

    return n;
}

static ssize_t ipu_log_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t n)
{
    int      i;
    int      index             = 0;
    int      update            = 0;
    int      ctrl_cfg_flag     = 0;
    int      corectrl_cfg_flag = 0;
    long int ctrl_size         = -1;
    long int corectrl_size     = -1;
    long int ctrl              = 0;
    long int corectrl          = 0;
    char     cmd[64];
    MI_PHY   u64MiuAddr;
    MI_PHY   u64OldCtrl     = 0;
    MI_PHY   u64OldCoreCtrl = 0;

    while (buf[index] && index < n)
    {
        i = 0;
        while (buf[index] != ' ' && i < sizeof(cmd) - 1)
        {
            cmd[i++] = buf[index++];
        }
        cmd[i] = '\0';
        index++;

        if (!cmd[0])
        {
            continue;
        }

        if (!strncmp(cmd, "ctrl_size=", strlen("ctrl_size=")))
        {
            if (kstrtol(cmd + strlen("ctrl_size="), 0, &ctrl_size))
            {
                goto invalid;
            }
            if (ctrl_size < 0)
            {
                CamOsPrintf("ctrl_size must be a positive number or 0: %s\n", cmd);
                return -EINVAL;
            }
        }
        else if (!strncmp(cmd, "corectrl_size=", strlen("corectrl_size=")))
        {
            if (kstrtol(cmd + strlen("corectrl_size="), 0, &corectrl_size))
            {
                goto invalid;
            }
            if (corectrl_size < 0)
            {
                CamOsPrintf("corectrl_size must be a positive number or 0: %s\n", cmd);
                return -EINVAL;
            }
        }
        else if (!strncmp(cmd, "ctrl=", strlen("ctrl=")))
        {
            if (kstrtol(cmd + strlen("ctrl="), 0, &ctrl))
            {
                goto invalid;
            }
            ctrl_cfg_flag = 1;
        }
        else if (!strncmp(cmd, "corectrl=", strlen("corectrl=")))
        {
            if (kstrtol(cmd + strlen("corectrl="), 0, &corectrl))
            {
                goto invalid;
            }
            corectrl_cfg_flag = 1;
        }
        else
        {
            CamOsPrintf("invaild argument: %s\n", cmd);
        }
    }

    if (ctrl_size >= 0 && stDrvStruct.ipu_log_param.addr_param[0].size != ctrl_size >> 5)
    {
        u64MiuAddr = 0;
        sprintf(cmd, "ipu_log_%d", 0);
        if (ctrl_size && mi_sys_MMA_Alloc(NULL, (MI_U8 *)cmd, ctrl_size, &u64MiuAddr))
        {
            CamOsPrintf("fail to allocate memory for %s, size=%lu\n", cmd, ctrl_size);
            return n;
        }
        u64OldCtrl = (MI_PHY)stDrvStruct.ipu_log_param.addr_param[0].addr << 5;
        stDrvStruct.ipu_log_param.addr_param[0].addr = u64MiuAddr >> 5;
        stDrvStruct.ipu_log_param.addr_param[0].size = ctrl_size >> 5;
        update = 1;
    }

    if (corectrl_size >= 0 && stDrvStruct.ipu_log_param.corectrl_log_param[0].size != corectrl_size >> 5)
    {
        u64MiuAddr = 0;
        sprintf(cmd, "ipu_corectrl_log_%d", 0);
        if (corectrl_size && mi_sys_MMA_Alloc(NULL, (MI_U8 *)cmd, corectrl_size, &u64MiuAddr))
        {
            CamOsPrintf("fail to allocate memory for %s, size=%lu\n", cmd, corectrl_size);
        }
        else
        {
            u64OldCoreCtrl = (MI_PHY)stDrvStruct.ipu_log_param.corectrl_log_param[0].addr << 5;
            stDrvStruct.ipu_log_param.corectrl_log_param[0].addr = u64MiuAddr >> 5;
            stDrvStruct.ipu_log_param.corectrl_log_param[0].size = corectrl_size >> 5;
            update = 1;
        }
    }

    if (update)
    {
        if (stDrvStruct.ipu_log_param.addr_param[0].size || stDrvStruct.ipu_log_param.corectrl_log_param[0].size)
        {
            stDrvStruct.ipu_log_param.u32IpuLogEnable = 1;
        }
        else
        {
            stDrvStruct.ipu_log_param.u32IpuLogEnable = 0;
        }
    }

    if (ctrl_cfg_flag)
    {
        stDrvStruct.ipu_log_param.ipu_ctrl_crc_cfg = ctrl;
    }

    if (corectrl_cfg_flag)
    {
        stDrvStruct.ipu_log_param.ipu_cctrl_crc_cfg = corectrl;
    }

    if (update || ctrl_cfg_flag || corectrl_cfg_flag)
    {
        MI_IPU_Update_IpuLog_Param(&stDrvStruct.ipu_log_param);
    }

    if (u64OldCtrl)
    {
        mi_sys_MMA_Free(u64OldCtrl);
    }
    if (u64OldCoreCtrl)
    {
        mi_sys_MMA_Free(u64OldCoreCtrl);
    }

    return n;

invalid:
    CamOsPrintf("invalid argument: %s\n", cmd);
    return -EINVAL;
}

static struct kobj_attribute ipu_log_attr = __ATTR(ipu_log, 0644, ipu_log_show, ipu_log_store);

static ssize_t ipu_status_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    MI_U32 u32DevId;
    MI_U32 n = 0;
    MI_U64 au64IpuUtil[1];

    for (u32DevId = 0; u32DevId < 1; u32DevId++)
    {
        au64IpuUtil[u32DevId] = MI_IPU_Get_Util(u32DevId);
    }

    for (u32DevId = 0; u32DevId < 1; u32DevId++)
    {
        n += sprintf(buf + n, "%llu", au64IpuUtil[u32DevId]);
    }

    return n;
}

static struct kobj_attribute ipu_status_attr = __ATTR(ipu_status, 0444, ipu_status_show, NULL);

static ssize_t freq_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    int n;
    int m;

    n = sprintf(buf, "current ipu clock frequency: %uMHz\navailable frequency:\n",
                stDrvStruct.stFreqInfo.ipu_cur_freq);
    for (m = 0; m < ARRAY_SIZE(stIpuFreqTable); m++)
    {
        n += sprintf(buf + n, "%uMHz\n", stIpuFreqTable[m].freq_mhz);
    }

    return n;
}

static ssize_t freq_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t n)
{
    unsigned long freq_mhz;

    if (kstrtoul(buf, 10, &freq_mhz))
    {
        return -EINVAL;
    }

    if (MI_IPU_Scaling_Freq(freq_mhz))
    {
        return -EINVAL;
    }

    return n;
}

static struct kobj_attribute freq_attr = __ATTR(freq, 0644, freq_show, freq_store);

static ssize_t version_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    int n = 0;

    if (stDrvStruct.stIpuLibVer.lib_ver[0])
    {
        n += sprintf(buf + n, "lib version: %s\n", stDrvStruct.stIpuLibVer.lib_ver);
    }

    n += sprintf(buf + n, "driver version: %s\n", IPU_DRV_VERSION);

    if (stDrvStruct.lfw_ver[0])
    {
        n += sprintf(buf + n, "firmware version: %s\n", stDrvStruct.lfw_ver);
    }

    return n;
}

static struct kobj_attribute version_attr = __ATTR(version, 0444, version_show, NULL);

static ssize_t debug_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    return sprintf(buf, "%s\n", stDrvStruct.u32Debug ? "on" : "off");
}

static ssize_t debug_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t n)
{
    if (!strncmp(buf, "on", 2))
    {
        stDrvStruct.u32Debug = 1;
    }
    else if (!strncmp(buf, "off", 3))
    {
        stDrvStruct.u32Debug = 0;
    }
    else
    {
        return -EINVAL;
    }

    return n;
}

static struct kobj_attribute debug_attr = __ATTR(debug, 0644, debug_show, debug_store);

static inline ssize_t time_stat_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    int                     chn;
    int                     n = 0;
    MI_IPU_CHN_TimeConsume_t *pstTimeConsume;

    if (!perfMonitor)
    {
        return sprintf(
            buf, "time stat function is off, please add perfMonitor=1 to mi_ipu driver parameter to open this function\n");
    }

    CamOsTsemDown(&stDrvStruct.stChnTsem);
    n += sprintf(buf + n,
                 "you can \"echo interval > /sys/dla/time_stat\" to modify statistic interval, default is 1000, unit is "
                 "millisecond\nEach channel time statistic(us):\n");
    for (chn = 0; chn < IPU_MAX_CHN_NUM; chn++)
    {
        if (stDrvStruct.pastCHN[chn])
        {
            pstTimeConsume = &stDrvStruct.pastCHN[chn]->stTimeConsume;
            n += sprintf(buf + n, "[channel%d] avg:%llu min: %llu max: %llu\n", chn, pstTimeConsume->u64Avg,
                         pstTimeConsume->u64Min, pstTimeConsume->u64Max);
        }
    }
    CamOsTsemUp(&stDrvStruct.stChnTsem);

    return n;
}

static ssize_t time_stat_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t n)
{
    unsigned long interval;

    if (perfMonitor)
    {
        if (kstrtoul(buf, 10, &interval))
        {
            return -EINVAL;
        }
        _MI_IPU_Update_ChnTimeConsumeRange(interval);
    }

    return n;
}

static struct kobj_attribute time_stat_attr = __ATTR(time_stat, 0644, time_stat_show, time_stat_store);

static const struct attribute *dla_g[9] = {
    &serial_mode_attr.attr,
    &auto_reset_attr.attr,
    &ipu_log_attr.attr,
    &ipu_status_attr.attr,
    &freq_attr.attr,
    &version_attr.attr,
    &debug_attr.attr,
    &time_stat_attr.attr,
    NULL,
};

static struct kobject *dla_kobj;

static inline MI_S32 MI_IPU_SysFsInit(void)
{
    dla_kobj = CamKobjectCreateAndAdd("dla", NULL);
    if (!dla_kobj)
    {
        return -1;
    }

    return CamSysfsCreateFiles(dla_kobj, dla_g);
}

static MI_IPU_Task_t *_MI_IPU_Track_Find(pid_t tgid)
{
    MI_IPU_Task_t *task;

    CAM_OS_LIST_FOR_EACH_ENTRY(task, &stDrvStruct.stDeviceThread.stThreadListHead, entry)
    {
        if (tgid == task->tgid)
        {
            return task;
        }
    }

    return NULL;
}

static inline MI_S32 _MI_IPU_Track_Get_CHN(MI_IPU_CHN channel, pid_t tgid)
{
    MI_IPU_Task_t *    task;
    MI_IPU_CHN_List_t *chn_list;

    chn_list = CamOsMemAlloc(sizeof(MI_IPU_CHN_List_t));
    if (!chn_list)
    {
        CamOsPrintf("no enough memory to allocate channel_list\n");
        return E_IPU_ERR_NO_MEMORY;
    }
    chn_list->channel = channel;

    CamOsMutexLock(&stDrvStruct.stDeviceThread.stThreadMutex);
    task = _MI_IPU_Track_Find(tgid);
    if (task)
    {
        CAM_OS_LIST_ADD_TAIL(&chn_list->entry, &task->chn_list_head);
    }
    CamOsMutexUnlock(&stDrvStruct.stDeviceThread.stThreadMutex);

    if (!task)
    {
        CamOsMemRelease(chn_list);
        CamOsPrintf("no find matched task_list when get channel, pid=%d\n", tgid);
        return -1;
    }

    return 0;
}

static inline MI_S32 _MI_IPU_Track_Put_CHN(MI_IPU_CHN channel, pid_t tgid)
{
    MI_IPU_Task_t *    task;
    MI_IPU_CHN_List_t *chn_list;

    CamOsMutexLock(&stDrvStruct.stDeviceThread.stThreadMutex);
    task = _MI_IPU_Track_Find(tgid);
    if (!task)
    {
        CamOsMutexUnlock(&stDrvStruct.stDeviceThread.stThreadMutex);
        CamOsPrintf("no find matched task_list when put channel, pid=%d\n", tgid);
        return -1;
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(chn_list, &task->chn_list_head, entry)
    {
        if (channel == chn_list->channel)
        {
            CAM_OS_LIST_DEL(&chn_list->entry);
            CamOsMutexUnlock(&stDrvStruct.stDeviceThread.stThreadMutex);
            CamOsMemRelease(chn_list);
            return 0;
        }
    }
    CamOsMutexUnlock(&stDrvStruct.stDeviceThread.stThreadMutex);
    CamOsPrintf("no find matched chn_list in task(%d) list\n", tgid);

    return -1;
}

MI_S32 MI_IPU_TrackThreadInit(pid_t tgid)
{
    MI_S32         s32Ret = 0;
    MI_IPU_Task_t *task;

    CamOsMutexLock(&stDrvStruct.stDeviceThread.stThreadMutex);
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
    MI_IPU_CHN_List_t *chn_list;
    MI_IPU_CHN_List_t *tmp;

    CamOsMutexLock(&stDrvStruct.stDeviceThread.stThreadMutex);
    task = _MI_IPU_Track_Find(tgid);
    if (task && --task->u32OpenCnt)
    {
        stDrvStruct.stDeviceThread.s32Threads--;
        CamOsMutexUnlock(&stDrvStruct.stDeviceThread.stThreadMutex);
        return 0;
    }
    if (task)
    {
        CAM_OS_LIST_DEL(&task->entry);
    }
    CamOsMutexUnlock(&stDrvStruct.stDeviceThread.stThreadMutex);

    if (task)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(chn_list, tmp, &task->chn_list_head, entry)
        {
            CamOsPrintf("collect channel%u's resource\n", chn_list->channel);
            MI_IPU_ThreadDestroyCHN(chn_list->channel);
            CAM_OS_LIST_DEL(&chn_list->entry);
            CamOsMemRelease(chn_list);
        }

        if (stDrvStruct.stDeviceLock.pid != tgid)
        {
            MI_IPU_IMPL_DeviceLock(tgid);
        }
        _MI_IPU_ThreadDestroyDevice(task);
        MI_IPU_IMPL_DeviceUnlock();

        CamOsMemRelease(task);
    }

    CamOsMutexLock(&stDrvStruct.stDeviceThread.stThreadMutex);
    stDrvStruct.stDeviceThread.s32Threads--;
    mi_ipu_unregister();
    if (stDrvStruct.stDeviceLock.pid == tgid)
    {
        MI_IPU_IMPL_DeviceUnlock();
    }
    MI_IPU_Track_SuspendQueue_Process(tgid);
    CamOsMutexUnlock(&stDrvStruct.stDeviceThread.stThreadMutex);

    return 0;
}

static inline void MI_IPU_ClockInit(void)
{
    CamOsTsemInit(&stDrvStruct.stFreqInfo.freq_scaling_sem, 1);
    MI_IPU_Scaling_Freq(IPU_DEFAULT_FREQ);
    Hal_Ipu_PowerOnPll(stDrvStruct.pChipTopSpace);
}

static void MI_IPU_SysFsDeInit(void)
{
    if (dla_kobj)
    {
        sysfs_remove_files(dla_kobj, dla_g);
        kobject_put(dla_kobj);
        dla_kobj = NULL;
    }
}

void MI_IPU_DeInit(void)
{
    int i;

    MI_IPU_SysFsDeInit();
    MI_IPU_Unmapping_Riu_ChipTop_IPU_Space(pstDrvStruct);

    for (i = 0; i < IPU_MAX_CHN_NUM; i++)
    {
        CamOsRwsemDeinit(&astChnRwsem[i]);
    }
}

MI_S32 MI_IPU_Init(ipu_dev_t **ppstIpuDev, IPU_Task_Struct_t **ppastTaskStruct, MI_IPU_drv_struct **ppstDrvStruct)
{
    int    i;
    MI_S32 s32DevId;

    memset(&stDrvStruct, 0, sizeof(stDrvStruct));
    CamOsTsemInit(&stDrvStruct.stDeviceLock.stDeviceTsem, 1);
    CamOsMutexInit(&stDrvStruct.stDeviceThread.stThreadMutex);
    CAM_OS_INIT_LIST_HEAD(&stDrvStruct.stDeviceThread.stThreadListHead);

    MI_IPU_SysFsInit();

    *ppstDrvStruct = pstDrvStruct;
    MI_IPU_Mapping_Riu_ChipTop_IPU_Space(ppstIpuDev, ppastTaskStruct, pstDrvStruct);
    MI_IPU_ClockInit();

    stDrvStruct.st_task_rq.tasks_root       = RB_ROOT;
    stDrvStruct.st_task_rq.s32MaxRunningCnt = 0;
    CamOsSpinInit(&stDrvStruct.st_task_rq.stSpinlock);

    for (s32DevId = 0; s32DevId < 1; s32DevId++)
    {
        CamOsSpinInit(&stDrvStruct.stIpuUtil.astSpinlock[s32DevId]);
    }

    if (perfMonitor)
    {
        _MI_IPU_Update_ChnTimeConsumeRange(IPU_DEFAULT_TIMERANGE);
        CamOsTsemInit(&stDrvStruct.stChnTsem, 1);
    }

    CamOsTsemInit(&stDrvStruct.stPowerManage.stTsem, 1);
    CamOsTsemInit(&stDrvStruct.stSuspendQueueRecord.stTsem, 1);
    MI_IPU_Init_GlobalVar();
    CamOsMutexInit(&stDrvStruct.stChnIdMutex);

    for (i = 0; i < IPU_MAX_CHN_NUM; i++)
    {
        CamOsRwsemInit(&astChnRwsem[i]);
    }

    for (i = 0; i < 1; i++)
    {
        CamOsTsemInit(&stDrvStruct.stCoreSem.astVariablesem[i], 0);
        CamOsTsemInit(&stDrvStruct.stCoreSem.astResumeSem[i], 0);
        CamOsTsemInit(&stDrvStruct.stCoreSem.astTaskSem[i], 0);
    }

    return 0;
}
