#include <linux/errno.h>
#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "drv_clock.h"
#include "drv_voltage.h"
#include "mhal_cmdq.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_module_define.h"
#include "mi_print.h"
#include "mi_ipu_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_internal_rel.h"
#include "hal_ipu_datatype.h"
#include "hal_ipu_public.h"
#include "hal_ipu_private.h"
#include "ipu_common_datatype.h"
#include "ipu_datatype_internal.h"
#include "ipu_init.h"
#include "mi_ipu_datatype_aiisp.h"
#include "mi_ipu_debug.h"
#include "mi_ipu_internal_datatype.h"
#include "mi_ipu_kernel.h"
#include "mi_ipu_task.h"
#include "mi_ipu_impl.h"
#include "sgs_img.h"
#include "swdisp_task_psroipooling.h"
#include "swdisp_task_roipooling.h"
#include "swdisp_utility.h"
#include "ipu_macros.h"

#define IPU_DRV_VERSION "v1.0.7"

#define IPU_VAR_GROUP_NUM  4
#define IPU_SWDISP_MEM_NUM 60
#define IPU_TENSOR_NUM     60
#define IPU_BATCH_NUM      10
#define IPU_TASK_NUM_MAX   1024
#define IPU_TASK_DEPTH     3
#define IPU_TASK_DEPTH_RT  2
#define IPU_SUBGRAPH_NUM   3
#define IPU_RING_PIPE_NUM  4
#define IPU_L3_SIZE        0x80000
#define IPU_DEFAULT_FREQ   600
#define IPU_MAX_FREQ       900
#define IPU_TIME_RANGE     1000
#define IPU_POWER_NAME     "cpu_power"

#define IPU_SWDISP_ROIPOOLING   1
#define IPU_SWDISP_PSROIPOOLING 2
#define IPU_SWDISP_ROI_OUT_MAX  16
#define IPU_SWDISP_ROI_BR_IN_SR 0x80
#define IPU_SWDISP_SHIFT_NUM    32
#define IPU_SR16_NUM            16
#define IPU_CMDQ_BUF_SIZE  0x8000
#define IPU_CMDQ_BUF_ALIGN 0x1000
#define IPU_ALL_CORE_MASK  ((1 << IPU_CORE_NUM) - 1)

#define IPU_MODEL_TYPE_OFFLINE            1
#define IPU_MODEL_TYPE_AIISP              2
#define IPU_MODEL_TYPE_AIISP_MULTI_GRAPH  3
#define IPU_MODEL_TYPE_AIAUDIO            5
#define IPU_MODEL_TYPE_OFFLINE_V2         6

#define IPU_AIISP_TYPE_GENERAL 0xff
#define IPU_PREV_TENSOR_NAME   "prev"

#define IPU_LOG_KEY_CTRL_SIZE     "ctrl_size="
#define IPU_LOG_KEY_CORECTRL_SIZE "corectrl_size="
#define IPU_LOG_KEY_CTRL          "ctrl="
#define IPU_LOG_KEY_CORECTRL      "corectrl="
#define IPU_LOG_KEY_CORE_SELECT   "core_select="
#define IPU_LOG_LOCK_TRY          200
#define IPU_LOG_LOCK_WAIT         5

#define IPU_ISP_FBCD_FIRST  0x2a0
#define IPU_ISP_FBCD_SECOND 0x3a0

#define IPU_STATUS_BUSY    0
#define IPU_STATUS_IDLE    1
#define IPU_STATUS_TIMEOUT 3

#define IPU_CANCEL_BY_APP   1
#define IPU_CANCEL_BY_RESET 6

#define IPU_ALIGN_16(x) (((x) + 15) >> 4)

#define IPU_LOCK_ALL(i)                                                             \
    for ((i) = E_DEV_IN_USE_CHN; (i) < E_DEV_IN_USE_MAX; (i)++)                     \
    {                                                                               \
        MI_IPU_TASK_DevInUseLock(i);                                                \
    }

#define IPU_UNLOCK_ALL(i)                                                           \
    for ((i) = E_DEV_IN_USE_CHN; (i) < E_DEV_IN_USE_MAX; (i)++)                     \
    {                                                                               \
        MI_IPU_TASK_DevInUseUnlock(i);                                              \
    }

typedef struct
{
    struct sgs_img_hdr      stHead;
    SGS_ImgRuntimeContext_t astRuntimeCtx[IPU_SUBGRAPH_NUM];
    SGS_ASAIGeneralInfo_t   stGeneralInfo;
} MI_IPU_ModelCopy_t;

CamProcEntry_t *MI_DEVICE_GetSelfDir_ipu(void);

static MI_IPU_drv_struct_t g_stDrvStruct;
static CamOsAtomic_t       g_stAiispChnCnt;

int g_perfMonitor;
int g_freqExpe;
int g_preemptASAI;

static int             g_strStatus;
static MI_S32          g_s32InvokeCnt;
static CamOsSpinlock_t gp_stSpinLockForInvokeCnt;

extern MI_IPU_LFW_Dev_t *      g_pastLfwDev[IPU_CORE_NUM];
extern MI_IPU_LFW_Global_Var_t g_stGlobalVar;

MI_BOOL g_bTimeout;

static MI_S32 _MI_IPU_IMPL_TrackGetCHN(MI_IPU_CHN channel, pid_t tgid);
static MI_S32 _MI_IPU_IMPL_TrackPutCHN(MI_IPU_CHN channel, pid_t tgid);
static void   _MI_IPU_IMPL_PllInit(void);
static void   _MI_IPU_IMPL_PllDeInit(void);
void          MI_IPU_IMPL_GetPerfEngineTimeoutCnt(MI_U32 *pPerfCnt, MI_U32 *pEngineCnt);

static MI_S32 _MI_IPU_IMPL_IncreaseInvokeCnt(void)
{
    MI_S32 s32Ret;

    CamOsSpinLock(&gp_stSpinLockForInvokeCnt);
    if (!g_strStatus)
    {
        g_s32InvokeCnt++;
        s32Ret = 0;
    }
    else
    {
        s32Ret = -1;
    }
    CamOsSpinUnlock(&gp_stSpinLockForInvokeCnt);

    return s32Ret;
}

static void _MI_IPU_IMPL_DecreaseInvokeCnt(void)
{
    CamOsSpinLock(&gp_stSpinLockForInvokeCnt);
    g_s32InvokeCnt--;
    CamOsSpinUnlock(&gp_stSpinLockForInvokeCnt);
}

static MI_S32 _MI_IPU_IMPL_SuspendCheck(void)
{
    MI_S32 s32Ret = 0;

    CamOsSpinLock(&gp_stSpinLockForInvokeCnt);
    if (g_s32InvokeCnt == 0)
    {
        g_strStatus = 1;
    }
    else
    {
        s32Ret = -1;
    }
    CamOsSpinUnlock(&gp_stSpinLockForInvokeCnt);

    return s32Ret;
}

MI_S32 MI_IPU_IMPL_DeviceLock(pid_t tgid)
{
    CamOsTsemDown(&g_stDrvStruct.stDeviceLock.stDeviceTsem);
    g_stDrvStruct.stDeviceLock.pid = tgid;

    return 0;
}

MI_S32 MI_IPU_IMPL_DeviceUnlock(void)
{
    g_stDrvStruct.stDeviceLock.pid = 0;
    CamOsTsemUp(&g_stDrvStruct.stDeviceLock.stDeviceTsem);

    return 0;
}

MI_S32 MI_IPU_IMPL_DeviceAliveStatus(MI_U32 *pu32IpuAliveStatus)
{
    *pu32IpuAliveStatus = g_stDrvStruct.u32IpuAliveStatus;

    return 0;
}

static MI_S32 _MI_IPU_IMPL_CreateDeviceRecord(MI_IPU_RecLockedIpu_t *pstLockedIpu)
{
    MI_U32         u32DevId;
    MI_U32         u32LockedIpu = pstLockedIpu->u32LockedIpu;
    MI_IPU_Task_t *task;

    CamOsMutexLock(&g_stDrvStruct.stDeviceThread.stThreadMutex);

    CAM_OS_LIST_FOR_EACH_ENTRY(task, &g_stDrvStruct.stDeviceThread.stThreadListHead, entry)
    {
        if (task->tgid == pstLockedIpu->pid)
        {
            for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
            {
                if (u32LockedIpu & (1 << u32DevId))
                {
                    task->astVariableRef[pstLockedIpu->u32VariableGroup].as32VariableRefCnt[u32DevId]++;
                }
            }
            break;
        }
    }

    CamOsMutexUnlock(&g_stDrvStruct.stDeviceThread.stThreadMutex);

    if (&task->entry == &g_stDrvStruct.stDeviceThread.stThreadListHead)
    {
        CamOsPrintf("Error: didn't find task%d when lock ipu\n", pstLockedIpu->pid);
    }

    return 0;
}

static MI_S32 _MI_IPU_IMPL_DestroyDeviceRecord(MI_IPU_RecUnlockedIpu_t *pstUnlockedIpu)
{
    MI_U32         u32DevId, u32UnRefCnt = 0;
    MI_U32         u32UnlockedIpu = pstUnlockedIpu->u32UnlockedIpu;
    MI_IPU_Task_t *task;

    CamOsMutexLock(&g_stDrvStruct.stDeviceThread.stThreadMutex);

    CAM_OS_LIST_FOR_EACH_ENTRY(task, &g_stDrvStruct.stDeviceThread.stThreadListHead, entry)
    {
        if (task->tgid == pstUnlockedIpu->pid)
        {
            for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
            {
                if (u32UnlockedIpu & (1 << u32DevId))
                {
                    if (task->astVariableRef[pstUnlockedIpu->u32VariableGroup].as32VariableRefCnt[u32DevId] > 0)
                    {
                        task->astVariableRef[pstUnlockedIpu->u32VariableGroup].as32VariableRefCnt[u32DevId]--;
                    }
                    else
                    {
                        u32UnRefCnt = 1;
                        CamOsPrintf("Error: Variable Refcnt is zero when destroy VariableGroup[%u]-Dev[%u]\n",
                                    pstUnlockedIpu->u32VariableGroup, u32DevId);
                    }
                }
            }
            break;
        }
    }

    CamOsMutexUnlock(&g_stDrvStruct.stDeviceThread.stThreadMutex);

    if (&task->entry == &g_stDrvStruct.stDeviceThread.stThreadListHead)
    {
        CamOsPrintf("Error: didn't find task%d when unlock ipu\n", pstUnlockedIpu->pid);
        return -1;
    }

    if (u32UnRefCnt)
    {
        return -1;
    }

    return 0;
}

static void _MI_IPU_IMPL_DlaPowerOn(void)
{
    _MI_IPU_IMPL_PllInit();
}

static void _MI_IPU_IMPL_DlaPowerOff(void)
{
    MI_IPU_TASK_ShutdownSysTop();
    _MI_IPU_IMPL_PllDeInit();
}

static MI_S32 _MI_IPU_IMPL_CheckOwner(MI_IPU_CHN u32ChnId, pid_t tgid)
{
    if (g_stDrvStruct.as32ChnOwner[u32ChnId] != tgid)
    {
        CamOsPrintf("channel%u does not belong to process %d\n", u32ChnId, tgid);
        return E_IPU_ERR_PERMISSION_DENIED;
    }

    return 0;
}

MI_S32 MI_IPU_IMPL_GetChannelId(MI_IPU_CHN *ptChnId, pid_t tgid)
{
    MI_S32 id, s32Ret = 0;

    *ptChnId = E_IPU_ERR_NO_AVAILABLE_CHNID;

    CamOsMutexLock(&g_stDrvStruct.stChnIdMutex);

    for (id = 0; id < MI_IPU_MAX_CHN; id++)
    {
        if (!g_stDrvStruct.baChnBeUsed[id] && !g_stDrvStruct.pastCHN[id])
        {
            s32Ret = _MI_IPU_IMPL_TrackGetCHN(id, tgid);
            if (!s32Ret)
            {
                g_stDrvStruct.baChnBeUsed[id]  = TRUE;
                g_stDrvStruct.as32ChnOwner[id] = tgid;
                *ptChnId                       = id;
            }
            break;
        }
    }

    CamOsMutexUnlock(&g_stDrvStruct.stChnIdMutex);

    return s32Ret;
}

MI_S32 MI_IPU_IMPL_PutChannelId(MI_IPU_CHN *ptChnId, pid_t tgid)
{
    MI_S32 s32Ret;

    if (*ptChnId >= MI_IPU_MAX_CHN)
    {
        return E_IPU_ERR_INVALID_CHNID;
    }

    CamOsRwsemDownWrite(&g_stDrvStruct.astChnResRWsem[*ptChnId]);
    CamOsMutexLock(&g_stDrvStruct.stChnIdMutex);

    if (!g_stDrvStruct.baChnBeUsed[*ptChnId])
    {
        CamOsPrintf("channel%u is not exist\n", *ptChnId);
        s32Ret = E_IPU_ERR_CHNID_UNEXIST;
    }
    else
    {
        s32Ret = _MI_IPU_IMPL_CheckOwner(*ptChnId, tgid);
        if (!s32Ret && g_stDrvStruct.pastCHN[*ptChnId])
        {
            CamOsPrintf("channel%u is not destroyed yet\n", *ptChnId);
            s32Ret = E_IPU_ERR_CHNID_EXIST;
        }
    }

    if (!s32Ret)
    {
        g_stDrvStruct.baChnBeUsed[*ptChnId] = FALSE;
        _MI_IPU_IMPL_TrackPutCHN(*ptChnId, tgid);
    }

    CamOsMutexUnlock(&g_stDrvStruct.stChnIdMutex);
    CamOsRwsemUpWrite(&g_stDrvStruct.astChnResRWsem[*ptChnId]);

    return s32Ret;
}

MI_S32 MI_IPU_IMPL_GetFwInfo(MI_IPU_Fw_Info_t *pstFwInfo)
{
    *pstFwInfo = g_stDrvStruct.stFwInfo;

    return 0;
}

MI_S32 MI_IPU_IMPL_SetFwInfo(MI_IPU_Fw_Info_t *pstFwInfo)
{
    g_stDrvStruct.stFwInfo = *pstFwInfo;

    return 0;
}

MI_S32 MI_IPU_IMPL_CreateDev(MI_IPU_DevParam_t *pstDevParam, pid_t tgid)
{
    MI_S32                i, s32Ret, s32DevId;
    MI_IPU_InitParam_t    stInitParam;
    MI_IPU_RecLockedIpu_t stLockedIpu;

    if (!(pstDevParam->u32BootArg & IPU_ALL_CORE_MASK) || pstDevParam->u32VariableGroup >= IPU_VAR_GROUP_NUM)
    {
        CamOsPrintf("invalid boot parameter: core 0x%x, variable group %u\n", pstDevParam->u32BootArg, pstDevParam->u32VariableGroup);
        return E_IPU_ERR_INVALID_IPUCORE_BOOTING_PARAM;
    }

    IPU_LOCK_ALL(i);

    if (!g_stDrvStruct.u32IpuAliveStatus)
    {
        _MI_IPU_IMPL_DlaPowerOn();

        CamOsMemset(&g_stDrvStruct.stIpuLibVer, 0, sizeof(g_stDrvStruct.stIpuLibVer));
        CamOsMemset(g_stDrvStruct.lfw_ver, 0, sizeof(g_stDrvStruct.lfw_ver));
        CamOsMemset(&g_stDrvStruct.stDevInfo, 0, sizeof(g_stDrvStruct.stDevInfo));
        for (i = 0; i < IPU_CORE_NUM; i++)
        {
            g_stDrvStruct.stDevInfo.abResumeTask[i] = FALSE;
        }
    }

    for (s32DevId = 0; s32DevId < IPU_CORE_NUM; s32DevId++)
    {
        if (pstDevParam->u32BootArg & (1 << s32DevId))
        {
            stInitParam.u32VariableGroup      = pstDevParam->u32VariableGroup;
            stInitParam.u32MaxVariableBufSize = pstDevParam->u32VariableSize;
            s32Ret = MI_IPU_TASK_CreateDev(s32DevId, &stInitParam, IPU_TASK_DEPTH, IPU_TASK_DEPTH_RT);
            if (s32Ret)
            {
                goto fail;
            }
        }
    }

    IPU_UNLOCK_ALL(i);

    stLockedIpu.pid              = tgid;
    stLockedIpu.u32LockedIpu     = pstDevParam->u32BootArg;
    stLockedIpu.u32VariableGroup = pstDevParam->u32VariableGroup;
    _MI_IPU_IMPL_CreateDeviceRecord(&stLockedIpu);

    return 0;

fail:
    for (s32DevId--; s32DevId >= 0; s32DevId--)
    {
        if (pstDevParam->u32BootArg & (1 << s32DevId))
        {
            MI_IPU_TASK_DestroyDev(s32DevId, pstDevParam->u32VariableGroup, E_DESTROY_DEV_SHUTDOWN);
        }
    }
    if (!g_stDrvStruct.u32IpuAliveStatus)
    {
        g_stDrvStruct.bIpuTopInit         = FALSE;
        g_stDrvStruct.bIpuSchedPolicyInit = FALSE;
        g_stDrvStruct.bIpuHwSemInit       = FALSE;
        _MI_IPU_IMPL_DlaPowerOff();
    }

    IPU_UNLOCK_ALL(i);

    return s32Ret;
}

MI_S32 MI_IPU_IMPL_DestroyDev(MI_IPU_DestroyParam_t *pstDestroyParam, pid_t tgid)
{
    MI_S32                  i, s32DevId, s32Ret = E_IPU_ERR_NO_CREATED_IPU_DEVICE;
    MI_U32                  u32ShutdownArg = pstDestroyParam->u32Ipu;
    MI_IPU_RecUnlockedIpu_t stUnlockedIpu;
    MI_U32                  u32IpuAliveStatusTemp;

    if (pstDestroyParam->u32VariableGroup >= IPU_VAR_GROUP_NUM)
    {
        CamOsPrintf("invalid variable group %u\n", pstDestroyParam->u32VariableGroup);
        return E_IPU_ERR_INVALID_IPUCORE_SHUTDOWNING_PARAM;
    }

    IPU_LOCK_ALL(i);

    u32IpuAliveStatusTemp = g_stDrvStruct.u32IpuAliveStatus;
    for (s32DevId = IPU_CORE_NUM - 1; s32DevId >= 0; s32DevId--)
    {
        if (u32ShutdownArg & (1 << s32DevId))
        {
            stUnlockedIpu.pid              = tgid;
            stUnlockedIpu.u32UnlockedIpu   = 1 << s32DevId;
            stUnlockedIpu.u32VariableGroup = pstDestroyParam->u32VariableGroup;
            if (!_MI_IPU_IMPL_DestroyDeviceRecord(&stUnlockedIpu))
            {
                MI_IPU_TASK_DestroyDev(s32DevId, pstDestroyParam->u32VariableGroup, E_DESTROY_DEV_SHUTDOWN);
                s32Ret = 0;
            }
        }
    }

    if (!g_stDrvStruct.u32IpuAliveStatus && u32IpuAliveStatusTemp)
    {
        g_stDrvStruct.bIpuTopInit         = FALSE;
        g_stDrvStruct.bIpuSchedPolicyInit = FALSE;
        g_stDrvStruct.bIpuHwSemInit       = FALSE;
        _MI_IPU_IMPL_DlaPowerOff();
    }

    IPU_UNLOCK_ALL(i);

    return s32Ret;
}

MI_S32 MI_IPU_IMPL_ResetDev(MI_U32 u32ResetIpu)
{
    MI_S32 i, s32Ret;

    if (!g_stDrvStruct.u32AutoReset)
    {
        CamOsPrintf("IPU reset function is off\n");
        return E_IPU_ERR_RESET_OFF;
    }

    if (!u32ResetIpu)
    {
        CamOsPrintf("no reset ipu\n");
        return E_IPU_ERR_NO_RESET_DEV;
    }

    IPU_LOCK_ALL(i);

    s32Ret = MI_IPU_TASK_ResetDev(u32ResetIpu);
    if (s32Ret)
    {
        CamOsPrintf("fail to reset ipu:0x%x\n", u32ResetIpu);
    }

    IPU_UNLOCK_ALL(i);

    return s32Ret;
}

MI_S32 MI_IPU_IMPL_RecoverDevStat(MI_U32 u32ResetIpu)
{
    MI_S32 i, s32Ret;

    if (!g_stDrvStruct.u32AutoReset)
    {
        CamOsPrintf("IPU recover function is off\n");
        return E_IPU_ERR_RESET_OFF;
    }

    if (!u32ResetIpu)
    {
        CamOsPrintf("no recover ipu\n");
        return E_IPU_ERR_NO_RESET_DEV;
    }

    IPU_LOCK_ALL(i);

    s32Ret = MI_IPU_TASK_RecoverDevStat(u32ResetIpu);
    if (s32Ret)
    {
        CamOsPrintf("fail to recover ipu queue status:0x%x\n", u32ResetIpu);
    }

    IPU_UNLOCK_ALL(i);

    return s32Ret;
}

MI_S32 MI_IPU_IMPL_CheckImgEfuse(MI_U32 u32ImgEfuse)
{
    return 0;
}

static int _MI_IPU_IMPL_ThreadDestroyDevice(MI_IPU_Task_t *task)
{
    MI_S32            i, s32DevId, group;
    MI_IPU_DevInfo_t *pstDevInfo = &g_stDrvStruct.stDevInfo;
    MI_U32            u32IpuAliveStatusTemp;

    IPU_LOCK_ALL(i);

    u32IpuAliveStatusTemp = g_stDrvStruct.u32IpuAliveStatus;
    for (group = 0; group < IPU_VAR_GROUP_NUM; group++)
    {
        for (s32DevId = 0; s32DevId < IPU_CORE_NUM; s32DevId++)
        {
            if (pstDevInfo->astVariableGroupInfo[group].as32VariableRefCnt[s32DevId] < task->astVariableRef[group].as32VariableRefCnt[s32DevId])
            {
                CamOsPrintf("Error: reference count is wrong: %d %d\n",
                            pstDevInfo->astVariableGroupInfo[group].as32VariableRefCnt[s32DevId],
                            task->astVariableRef[group].as32VariableRefCnt[s32DevId]);
            }

            while (task->astVariableRef[group].as32VariableRefCnt[s32DevId] > 0)
            {
                task->astVariableRef[group].as32VariableRefCnt[s32DevId]--;
                MI_IPU_TASK_DestroyDev(s32DevId, group, E_DESTROY_DEV_SHUTDOWN);
            }
        }
    }

    if (!g_stDrvStruct.u32IpuAliveStatus && u32IpuAliveStatusTemp)
    {
        g_stDrvStruct.bIpuTopInit         = FALSE;
        g_stDrvStruct.bIpuSchedPolicyInit = FALSE;
        g_stDrvStruct.bIpuHwSemInit       = FALSE;
        _MI_IPU_IMPL_DlaPowerOff();
    }

    IPU_UNLOCK_ALL(i);

    return 0;
}

static MI_S32 _MI_IPU_IMPL_CreateChannelCheck(MI_U32 u32ChnId)
{
    if (u32ChnId >= MI_IPU_MAX_CHN)
    {
        CamOsPrintf("channel%u exceed max channel limit:%d\n", u32ChnId, MI_IPU_MAX_CHN);
        return E_IPU_ERR_INVALID_CHNID;
    }

    if (g_stDrvStruct.pastCHN[u32ChnId])
    {
        CamOsPrintf("error: channel%u exists\n", u32ChnId);
        return E_IPU_ERR_CHNID_EXIST;
    }

    return 0;
}

MI_S32 MI_IPU_IMPL_CheckChannel(MI_U32 u32ChnId)
{
    if (u32ChnId >= MI_IPU_MAX_CHN)
    {
        CamOsPrintf("channel%u exceed max channel limit:%d\n", u32ChnId, MI_IPU_MAX_CHN);
        return E_IPU_ERR_INVALID_CHNID;
    }

    if (!g_stDrvStruct.pastCHN[u32ChnId])
    {
        CamOsPrintf("channel%u is not exist\n", u32ChnId);
        return E_IPU_ERR_CHNID_UNEXIST;
    }

    return 0;
}

static MI_S32 _MI_IPU_IMPL_SyncInterProcessChn(MI_IPU_SyncInterProcessRes_t *pstSyncRes)
{
    MI_S32              s32Ret;
    MI_IPU_CHN_Share_t *pstCHNShare;

    CamOsRwsemDownRead(&g_stDrvStruct.astChnResRWsem[pstSyncRes->u32ChnId]);

    s32Ret = MI_IPU_IMPL_CheckChannel(pstSyncRes->u32ChnId);
    if (s32Ret)
    {
        goto exit;
    }

    if (g_stDrvStruct.pastCHN[pstSyncRes->u32ChnId]->pstCHNShare)
    {
        pstCHNShare = g_miSysInternalApis.mi_sys_Vmap(pstSyncRes->u64PhyAddr, sizeof(MI_IPU_CHN_Share_t), TRUE);
        if (!pstCHNShare)
        {
            CamOsPrintf("Error: mapping interprocess channel temp buffer on rtos\n");
            s32Ret = E_IPU_ERR_MAP;
            goto exit;
        }

        CamOsMemcpy(pstCHNShare, g_stDrvStruct.pastCHN[pstSyncRes->u32ChnId]->pstCHNShare, sizeof(MI_IPU_CHN_Share_t));
        g_miSysInternalApis.mi_sys_VFlushInvCache(pstCHNShare, sizeof(MI_IPU_CHN_Share_t));
        g_miSysInternalApis.mi_sys_UnVmap(pstCHNShare);
    }

exit:
    CamOsRwsemUpRead(&g_stDrvStruct.astChnResRWsem[pstSyncRes->u32ChnId]);

    return s32Ret;
}

static MI_S32 _MI_IPU_IMPL_SyncInterProcessTensors(MI_IPU_SyncInterProcessRes_t *pstSyncRes)
{
    MI_S32                    s32Ret;
    MI_IPU_CHN                u32ChnId = pstSyncRes->u32ChnId;
    MI_IPU_CHN_Share_t *      pstCHNShare;
    MI_IPU_TensorVector_t *   pTensorVector;
    MI_IPU_BatchInvokeParam_t *pBatchParam;

    CamOsRwsemDownRead(&g_stDrvStruct.astChnResRWsem[u32ChnId]);

    s32Ret = MI_IPU_IMPL_CheckChannel(u32ChnId);
    if (s32Ret)
    {
        goto exit;
    }

    pstCHNShare = g_stDrvStruct.pastCHN[u32ChnId]->pstCHNShare;
    if (!pstCHNShare)
    {
        s32Ret = E_IPU_ERR_PERMISSION_DENIED;
        goto exit;
    }

    if (pstSyncRes->eResType == E_INTER_PROCESS_INPUT_TENSORS || pstSyncRes->eResType == E_INTER_PROCESS_OUTPUT_TENSORS)
    {
        if (!pstCHNShare->getInputTensors || !pstCHNShare->putInputTensors || !pstCHNShare->getOutputTensors
            || !pstCHNShare->putOutputTensors)
        {
            s32Ret = E_IPU_ERR_PERMISSION_DENIED;
            goto exit;
        }

        pTensorVector = g_miSysInternalApis.mi_sys_Vmap(pstSyncRes->u64PhyAddr, sizeof(MI_IPU_TensorVector_t), TRUE);
        if (!pTensorVector)
        {
            CamOsPrintf("Error: mapping interprocess tensors temp buffer on rtos\n");
            s32Ret = E_IPU_ERR_MAP;
            goto exit;
        }

        if (pstSyncRes->eResType == E_INTER_PROCESS_INPUT_TENSORS && pstSyncRes->eOpType == E_INTER_PROCESS_GET_TENSORS)
        {
            s32Ret = pstCHNShare->getInputTensors(u32ChnId, pTensorVector);
        }
        else if (pstSyncRes->eResType == E_INTER_PROCESS_INPUT_TENSORS && pstSyncRes->eOpType == E_INTER_PROCESS_PUT_TENSORS)
        {
            s32Ret = pstCHNShare->putInputTensors(u32ChnId, pTensorVector);
        }
        else if (pstSyncRes->eResType == E_INTER_PROCESS_OUTPUT_TENSORS && pstSyncRes->eOpType == E_INTER_PROCESS_GET_TENSORS)
        {
            s32Ret = pstCHNShare->getOutputTensors(u32ChnId, pTensorVector);
        }
        else if (pstSyncRes->eResType == E_INTER_PROCESS_OUTPUT_TENSORS && pstSyncRes->eOpType == E_INTER_PROCESS_PUT_TENSORS)
        {
            s32Ret = pstCHNShare->putOutputTensors(u32ChnId, pTensorVector);
        }

        if (!s32Ret)
        {
            g_miSysInternalApis.mi_sys_VFlushInvCache(pTensorVector, sizeof(MI_IPU_TensorVector_t));
        }
        else
        {
            s32Ret = E_IPU_ERR_NOBUF;
        }
        g_miSysInternalApis.mi_sys_UnVmap(pTensorVector);
    }
    else
    {
        if (!pstCHNShare->getInputTensors2 || !pstCHNShare->putInputTensors2 || !pstCHNShare->getOutputTensors2
            || !pstCHNShare->putOutputTensors2)
        {
            s32Ret = E_IPU_ERR_PERMISSION_DENIED;
            goto exit;
        }

        pBatchParam = g_miSysInternalApis.mi_sys_Vmap(pstSyncRes->u64PhyAddr, sizeof(MI_IPU_BatchInvokeParam_t), TRUE);
        if (!pBatchParam)
        {
            CamOsPrintf("Error: mapping interprocess batch tensors temp buffer on rtos\n");
            s32Ret = E_IPU_ERR_MAP;
            goto exit;
        }

        if (pstSyncRes->eResType == E_INTER_PROCESS_INPUT_TENSORS2 && pstSyncRes->eOpType == E_INTER_PROCESS_GET_TENSORS)
        {
            s32Ret = pstCHNShare->getInputTensors2(u32ChnId, pBatchParam);
        }
        else if (pstSyncRes->eResType == E_INTER_PROCESS_INPUT_TENSORS2 && pstSyncRes->eOpType == E_INTER_PROCESS_PUT_TENSORS)
        {
            s32Ret = pstCHNShare->putInputTensors2(u32ChnId, pBatchParam);
        }
        else if (pstSyncRes->eResType == E_INTER_PROCESS_OUTPUT_TENSORS2 && pstSyncRes->eOpType == E_INTER_PROCESS_GET_TENSORS)
        {
            s32Ret = pstCHNShare->getOutputTensors2(u32ChnId, pBatchParam);
        }
        else if (pstSyncRes->eResType == E_INTER_PROCESS_OUTPUT_TENSORS2 && pstSyncRes->eOpType == E_INTER_PROCESS_PUT_TENSORS)
        {
            s32Ret = pstCHNShare->putOutputTensors2(u32ChnId, pBatchParam);
        }

        if (!s32Ret)
        {
            g_miSysInternalApis.mi_sys_VFlushInvCache(pBatchParam, sizeof(MI_IPU_BatchInvokeParam_t));
        }
        else
        {
            s32Ret = E_IPU_ERR_NOBUF;
        }
        g_miSysInternalApis.mi_sys_UnVmap(pBatchParam);
    }

exit:
    CamOsRwsemUpRead(&g_stDrvStruct.astChnResRWsem[u32ChnId]);

    return s32Ret;
}

MI_S32 MI_IPU_IMPL_SyncInterProcessRes(MI_IPU_SyncInterProcessRes_t *pstSyncRes)
{
    MI_S32 s32Ret;

    if (pstSyncRes->u32ChnId >= MI_IPU_MAX_CHN)
    {
        return E_IPU_ERR_INVALID_CHNID;
    }

    if (pstSyncRes->eResType == E_INTER_PROCESS_CHN_ID)
    {
        s32Ret = _MI_IPU_IMPL_SyncInterProcessChn(pstSyncRes);
    }
    else if ((pstSyncRes->eResType == E_INTER_PROCESS_INPUT_TENSORS || pstSyncRes->eResType == E_INTER_PROCESS_OUTPUT_TENSORS
              || pstSyncRes->eResType == E_INTER_PROCESS_INPUT_TENSORS2 || pstSyncRes->eResType == E_INTER_PROCESS_OUTPUT_TENSORS2)
             && (pstSyncRes->eOpType == E_INTER_PROCESS_GET_TENSORS || pstSyncRes->eOpType == E_INTER_PROCESS_PUT_TENSORS))
    {
        s32Ret = _MI_IPU_IMPL_SyncInterProcessTensors(pstSyncRes);
    }
    else
    {
        s32Ret = 1;
    }

    return s32Ret;
}

static MI_BOOL _MI_IPU_IMPL_CheckAiispModel(MI_U32 u32ModelType)
{
    if (u32ModelType == IPU_MODEL_TYPE_AIISP || u32ModelType == IPU_MODEL_TYPE_AIISP_MULTI_GRAPH || u32ModelType == IPU_MODEL_TYPE_AIAUDIO)
    {
        return TRUE;
    }

    return FALSE;
}

static MI_S32 _MI_IPU_IMPL_StoreRingDescByChn(MI_IPU_RINGCHN_e eRingChn, void *pTensorExtraInfo, MI_IPU_Drv_CHN_t *pstChn, MI_S32 s32TensorIdx)
{
    if (eRingChn == E_IPU_RINGCHN_RX0 || eRingChn == E_IPU_RINGCHN_RX1)
    {
        SGS_ASAIInTensorExtraInfoV2_t *pstMultiGraphInExtraInfo = pTensorExtraInfo;

        if (pstMultiGraphInExtraInfo->stTensorDescInfo.u32MinRingBufSize)
        {
            pstChn->stRingDesc.u32HBlock[eRingChn] =
                MAX(pstMultiGraphInExtraInfo->stEvenFrameInfo.u32EmiLength1_0,
                    MAX(pstMultiGraphInExtraInfo->stEvenFrameInfo.u32EmiLength1_1, pstMultiGraphInExtraInfo->stEvenFrameInfo.u32EmiLength1_2))
                + 1;
            pstChn->stRingDesc.u32RingBufSize[eRingChn] = IPU_ALIGN_16(pstMultiGraphInExtraInfo->stTensorDescInfo.u32MinRingBufSize);
            pstChn->au32Height[eRingChn]                = pstMultiGraphInExtraInfo->stTensorDescInfo.u32ExternalH;
            pstChn->au32Width[eRingChn]                 = pstMultiGraphInExtraInfo->stTensorDescInfo.u32ExternalW;
            pstChn->stRingDesc.abValid[eRingChn]        = TRUE;
            pstChn->stRingDesc.au32TensorIndex[eRingChn] = s32TensorIdx;
        }
    }
    else if (eRingChn == E_IPU_RINGCHN_IN_ADDR_RING0 || eRingChn == E_IPU_RINGCHN_IN_ADDR_RING1)
    {
        SGS_ASAIInTensorExtraInfoV2_t *pstMultiGraphInExtraInfo = pTensorExtraInfo;

        if (pstMultiGraphInExtraInfo->stTensorDescInfo.u32MinRingBufSize)
        {
            pstChn->stRingDesc.u32HBlock[eRingChn] =
                MAX(pstMultiGraphInExtraInfo->stEvenFrameInfo.u32EmiLength1_0,
                    MAX(pstMultiGraphInExtraInfo->stEvenFrameInfo.u32EmiLength1_1, pstMultiGraphInExtraInfo->stEvenFrameInfo.u32EmiLength1_2))
                + 1;
            pstChn->stRingDesc.u32RingBufSize[eRingChn] = IPU_ALIGN_16(pstMultiGraphInExtraInfo->stTensorDescInfo.u32MinRingBufSize);
            pstChn->au32Height[eRingChn]                = pstMultiGraphInExtraInfo->stTensorDescInfo.u32ExternalH;
            pstChn->au32Width[eRingChn]                 = pstMultiGraphInExtraInfo->stTensorDescInfo.u32ExternalW;
            pstChn->stRingDesc.abValid[eRingChn]        = TRUE;
            pstChn->stRingDesc.au32TensorIndex[eRingChn] = s32TensorIdx;
        }
    }
    else if (eRingChn == E_IPU_RINGCHN_TX0)
    {
        SGS_ASAIOutTensorExtraInfoV2_t *pstMultiGraphOutExtraInfo = pTensorExtraInfo;

        if (pstMultiGraphOutExtraInfo->stTensorDescInfo.u32MinRingBufSize)
        {
            pstChn->stRingDesc.u32HBlock[eRingChn] =
                MAX(pstMultiGraphOutExtraInfo->stEvenFrameInfo.u32EmiLength1_E0,
                    MAX(pstMultiGraphOutExtraInfo->stEvenFrameInfo.u32EmiLength1_E1, pstMultiGraphOutExtraInfo->stEvenFrameInfo.u32EmiLength1_E2))
                + 1;
            pstChn->stRingDesc.u32RingBufSize[eRingChn] = IPU_ALIGN_16(pstMultiGraphOutExtraInfo->stTensorDescInfo.u32MinRingBufSize);
            pstChn->au32Height[eRingChn]                = pstMultiGraphOutExtraInfo->stTensorDescInfo.u32ExternalH;
            pstChn->au32Width[eRingChn]                 = pstMultiGraphOutExtraInfo->stTensorDescInfo.u32ExternalW;
            pstChn->stRingDesc.abValid[eRingChn]        = TRUE;
            pstChn->stRingDesc.au32TensorIndex[eRingChn] = s32TensorIdx;
        }
    }
    else if (eRingChn == E_IPU_RINGCHN_OUT_ADDR_RING0 || eRingChn == E_IPU_RINGCHN_OUT_ADDR_RING1)
    {
        SGS_ASAIOutTensorExtraInfoV2_t *pstMultiGraphOutExtraInfo = pTensorExtraInfo;

        if (pstMultiGraphOutExtraInfo->stTensorDescInfo.u32MinRingBufSize)
        {
            pstChn->stRingDesc.u32HBlock[eRingChn] =
                MAX(pstMultiGraphOutExtraInfo->stEvenFrameInfo.u32EmiLength1_E0,
                    MAX(pstMultiGraphOutExtraInfo->stEvenFrameInfo.u32EmiLength1_E1, pstMultiGraphOutExtraInfo->stEvenFrameInfo.u32EmiLength1_E2))
                + 1;
            pstChn->stRingDesc.u32RingBufSize[eRingChn] = IPU_ALIGN_16(pstMultiGraphOutExtraInfo->stTensorDescInfo.u32MinRingBufSize);
            pstChn->au32Height[eRingChn]                = pstMultiGraphOutExtraInfo->stTensorDescInfo.u32ExternalH;
            pstChn->au32Width[eRingChn]                 = pstMultiGraphOutExtraInfo->stTensorDescInfo.u32ExternalW;
            pstChn->stRingDesc.abValid[eRingChn]        = TRUE;
            pstChn->stRingDesc.au32TensorIndex[eRingChn] = s32TensorIdx;
        }
    }
    else
    {
        CamOsPrintf("Not support ring channel %d\n", eRingChn);
    }

    return 0;
}

static MI_BOOL _MI_IPU_IMPL_InImage(MI_U64 u64ImgSize, MI_U64 u64Offset, MI_U64 u64Size)
{
    return u64Offset <= u64ImgSize && u64Size <= u64ImgSize - u64Offset;
}

static MI_BOOL _MI_IPU_IMPL_AddrInImage(MI_IPU_Model_Info_t *pstInfo, MI_U32 u32Addr, MI_U32 u32Size)
{
    MI_PHY phyImg  = pstInfo->u64ImgPhyAddr & ~0xfULL;
    MI_PHY phyAddr = (MI_PHY)u32Addr << 4;

    return phyAddr >= phyImg
           && _MI_IPU_IMPL_InImage(pstInfo->u32ImgSize + (pstInfo->u64ImgPhyAddr - phyImg), phyAddr - phyImg, u32Size);
}

static MI_S32 _MI_IPU_IMPL_CheckSubGraph(MI_IPU_Model_Info_t *pstInfo, MI_IPU_Model_SubGraph_Info_t *pstSubGraph, MI_U32 u32SubGraphId)
{
    MI_U32 i;

    if (pstSubGraph->u32TotalBatchTypes > IPU_BATCH_NUM || (!u32SubGraphId && !pstSubGraph->u32TotalBatchTypes))
    {
        CamOsPrintf("channel%u has a wrong number of batch types: %u\n", pstInfo->u8ChnId, pstSubGraph->u32TotalBatchTypes);
        return E_IPU_ERR_BATCH_TYPE;
    }

    for (i = 0; i < pstSubGraph->u32TotalBatchTypes; i++)
    {
        if (!u32SubGraphId && !pstSubGraph->au32OfflineCmdSize[i])
        {
            CamOsPrintf("channel%u offline cmd[%u] size is 0\n", pstInfo->u8ChnId, i);
            return E_IPU_ERR_INVALID_MODEL_BUFFER;
        }
        if ((pstSubGraph->au32OfflineCmdSize[i]
             && !_MI_IPU_IMPL_AddrInImage(pstInfo, pstSubGraph->au32OfflineCmdAddr[i], pstSubGraph->au32OfflineCmdSize[i]))
            || (pstSubGraph->au32MmuCfgSize[i]
                && !_MI_IPU_IMPL_AddrInImage(pstInfo, pstSubGraph->au32MmuCfgAddr[i], pstSubGraph->au32MmuCfgSize[i])))
        {
            CamOsPrintf("channel%u subgraph%u batch%u is outside the model\n", pstInfo->u8ChnId, u32SubGraphId, i);
            return E_IPU_ERR_INVALID_MODEL_BUFFER;
        }
    }

    if (pstSubGraph->u32SwdispDataSize
        && !_MI_IPU_IMPL_AddrInImage(pstInfo, pstSubGraph->u32SwdispDataPhyAddr, pstSubGraph->u32SwdispDataSize))
    {
        CamOsPrintf("channel%u subgraph%u swdisp data is outside the model\n", pstInfo->u8ChnId, u32SubGraphId);
        return E_IPU_ERR_INVALID_MODEL_BUFFER;
    }

    return 0;
}

static MI_BOOL _MI_IPU_IMPL_IsRoiParamValid(ST_Swdisp_RoiPoolingParam_t *pstParam)
{
    MI_U32 u32ResultId = pstParam->sr256BufIdResult & ~IPU_SWDISP_ROI_BR_IN_SR;
    MI_U32 u32BaseNum  = pstParam->sr256BufIdResult & IPU_SWDISP_ROI_BR_IN_SR ? IPU_SR16_NUM : IPU_BR32_NUM;

    return pstParam->u16OutputWidth && pstParam->u16OutputWidth <= IPU_SWDISP_ROI_OUT_MAX && pstParam->u16OutputHeight
           && pstParam->u16OutputHeight <= IPU_SWDISP_ROI_OUT_MAX && pstParam->u8Rcshift < IPU_SWDISP_SHIFT_NUM
           && pstParam->sr32BufIdRoiCoordOffset < IPU_SR32_NUM && pstParam->br32BufIdRoiCoordBase < u32BaseNum
           && u32ResultId + 1 < IPU_SRV_NUM;
}

static MI_BOOL _MI_IPU_IMPL_IsPsRoiParamValid(ST_Swdisp_PsRoiPoolingParam_t *pstParam)
{
    return pstParam->u16OutputWidth && pstParam->u16OutputHeight && pstParam->u8Rcshift < IPU_SWDISP_SHIFT_NUM
           && pstParam->sr32BufIdRoiCoordOffset < IPU_SR32_NUM && pstParam->br32BufIdRoiCoordBase < IPU_BR32_NUM
           && pstParam->sr256BufIdResult + 1 < IPU_SRV_NUM;
}

static MI_S32 _MI_IPU_IMPL_CheckSwdispData(MI_U32 u32ChnId, void *pData, MI_U32 u32Size)
{
    ST_SwDispOfflineFuncParamInfoEntry_t *pstEntry = pData + 2 * sizeof(MI_U32);
    MI_U32                                u32EntryNum, u32ZoneSize, u32Offset, i;
    MI_BOOL                               bValid;

    if (u32Size < 2 * sizeof(MI_U32))
    {
        goto wrong_data;
    }
    u32EntryNum = *(MI_U32 *)pData;
    u32ZoneSize = u32Size - 2 * sizeof(MI_U32);
    if (u32EntryNum > u32ZoneSize / sizeof(*pstEntry))
    {
        goto wrong_data;
    }

    for (i = 0; i < u32EntryNum; i++)
    {
        u32Offset = pstEntry[i].u32FuncParamOffsetInZone;
        switch (pstEntry[i].swDispCallbackType)
        {
            case IPU_SWDISP_ROIPOOLING:
                bValid = _MI_IPU_IMPL_InImage(u32ZoneSize, u32Offset, sizeof(ST_Swdisp_RoiPoolingParam_t))
                         && _MI_IPU_IMPL_IsRoiParamValid((void *)pstEntry + u32Offset);
                break;

            case IPU_SWDISP_PSROIPOOLING:
                bValid = _MI_IPU_IMPL_InImage(u32ZoneSize, u32Offset, sizeof(ST_Swdisp_PsRoiPoolingParam_t))
                         && _MI_IPU_IMPL_IsPsRoiParamValid((void *)pstEntry + u32Offset);
                break;

            default:
                continue;
        }
        if (!bValid)
        {
            goto wrong_data;
        }
    }

    return 0;

wrong_data:
    CamOsPrintf("channel%u has wrong swdisp data\n", u32ChnId);

    return E_IPU_ERR_INVALID_MODEL_BUFFER;
}

static void _MI_IPU_IMPL_UnmapSwdispMem(MI_IPU_SwdispInfo_t *pstSwdispMem)
{
    MI_U32 i;

    if (pstSwdispMem->stVarMem.pVirtAddrAlign)
    {
        g_miSysInternalApis.mi_sys_UnVmap(pstSwdispMem->stVarMem.pVirtAddrAlign);
    }

    for (i = 0; i < IPU_SWDISP_MEM_NUM; i++)
    {
        if (pstSwdispMem->stTensorMem[i].pVirtAddrAlign)
        {
            g_miSysInternalApis.mi_sys_UnVmap(pstSwdispMem->stTensorMem[i].pVirtAddrAlign);
        }
    }
}

static void _MI_IPU_IMPL_FreeSwdispData(MI_IPU_Drv_CHN_t *pstCHN)
{
    MI_IPU_MemAlign_t *  pstSwdispData;
    MI_IPU_SwdispInfo_t *pstSwdispMem;
    MI_U32               i, u32DevId;

    for (i = 0; i < pstCHN->stModelInfo.u32SubGraphCnt; i++)
    {
        pstSwdispData = &pstCHN->astSwdispMem[i].stSwdispData;
        pstSwdispMem  = pstSwdispData->pVirtAddrAlign;
        if (pstSwdispMem)
        {
            sgs_swdisp_removeOfflineInfo(pstSwdispData->pVirtAddr + 2 * sizeof(MI_U32));
            for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
            {
                _MI_IPU_IMPL_UnmapSwdispMem(&pstSwdispMem[u32DevId]);
            }
            pstSwdispData->pVirtAddr      = NULL;
            pstSwdispData->pVirtAddrAlign = NULL;
            CamOsMemRelease(pstSwdispMem);
        }
    }
}

static MI_S32 _MI_IPU_IMPL_CopySwdispData(MI_IPU_Drv_CHN_t *pstCHN, MI_U32 u32SubGraphId)
{
    MI_U32               u32ChnId    = pstCHN->stModelInfo.u8ChnId;
    MI_U32               u32DataSize = pstCHN->stModelInfo.pstDrvSubGraph[u32SubGraphId].u32SwdispDataSize;
    MI_PHY               phyData     = (MI_PHY)pstCHN->stModelInfo.pstDrvSubGraph[u32SubGraphId].u32SwdispDataPhyAddr << 4;
    MI_U32               u32Offset   = phyData & 0xfff;
    MI_IPU_SwdispInfo_t *pstSwdispMem;
    void *               pMap, *pData;

    pstSwdispMem = CamOsMemAlloc(IPU_CORE_NUM * sizeof(MI_IPU_SwdispInfo_t) + u32DataSize);
    if (!pstSwdispMem)
    {
        CamOsPrintf("fail to allocate memory for channel%u swdisp data: out of memory\n", u32ChnId);
        return E_IPU_ERR_NOMEM;
    }
    CamOsMemset(pstSwdispMem, 0, IPU_CORE_NUM * sizeof(MI_IPU_SwdispInfo_t));
    pData = pstSwdispMem + IPU_CORE_NUM;
    pstCHN->astSwdispMem[u32SubGraphId].stSwdispData.pVirtAddr      = pData;
    pstCHN->astSwdispMem[u32SubGraphId].stSwdispData.pVirtAddrAlign = pstSwdispMem;

    pMap = g_miSysInternalApis.mi_sys_Vmap(phyData - u32Offset, u32DataSize + u32Offset, FALSE);
    if (!pMap)
    {
        CamOsPrintf("Error: fail to map swdisp address\n");
        return E_IPU_ERR_MAP;
    }
    CamOsMemcpy(pData, pMap + u32Offset, u32DataSize);
    g_miSysInternalApis.mi_sys_UnVmap(pMap);

    return _MI_IPU_IMPL_CheckSwdispData(u32ChnId, pData, u32DataSize);
}

static MI_S32 _MI_IPU_IMPL_StoreAsaiGeneralInfo(MI_IPU_ModelCopy_t *pstCopy, void *pModel, MI_IPU_Drv_CHN_t *pstCHN)
{
    int                              i;
    struct sgs_img_hdr *             pstModelHead       = &pstCopy->stHead;
    SGS_ASAIGeneralInfo_t *          pstAsaiGeneralInfo = &pstCopy->stGeneralInfo;
    MI_U32                           u32Size = (pstModelHead->s32InputNum + pstModelHead->s32OutputNum) * sizeof(MI_IPU_AiIspGeneralTensorInfo_t);
    MI_IPU_AiIspGeneralTensorInfo_t *pstTensorGenralInfo;

    if (pstAsaiGeneralInfo->u32TensorGenInfoSize < sizeof(MI_IPU_AiIspGeneralTensorInfo_t))
    {
        CamOsPrintf("Wrong size of tensor general info %u\n", pstAsaiGeneralInfo->u32TensorGenInfoSize);
        return -1;
    }

    if (!_MI_IPU_IMPL_InImage(pstCHN->stModelInfo.u32ImgSize, pstAsaiGeneralInfo->u64InTensorGenInfoOffset,
                              (MI_U64)pstModelHead->s32InputNum * pstAsaiGeneralInfo->u32TensorGenInfoSize)
        || !_MI_IPU_IMPL_InImage(pstCHN->stModelInfo.u32ImgSize, pstAsaiGeneralInfo->u64OutTensorGenInfoOffset,
                                 (MI_U64)pstModelHead->s32OutputNum * pstAsaiGeneralInfo->u32TensorGenInfoSize))
    {
        CamOsPrintf("channel%u tensor general info is outside the model\n", pstCHN->stModelInfo.u8ChnId);
        return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_DESC;
    }

    pstCHN->pstAsaiTensorGeneralInfo = CamOsMemCalloc(1, u32Size);
    if (!pstCHN->pstAsaiTensorGeneralInfo)
    {
        CamOsPrintf("fail to allocate memory for channel%u general aiisp tensor info: out of memory\n", pstCHN->stModelInfo.u8ChnId);
        return E_IPU_ERR_NOMEM;
    }

    pstTensorGenralInfo = pstCHN->pstAsaiTensorGeneralInfo;
    for (i = 0; i < pstModelHead->s32InputNum; i++)
    {
        CamOsMemcpy(pstTensorGenralInfo,
                    pModel + pstAsaiGeneralInfo->u64InTensorGenInfoOffset + i * pstAsaiGeneralInfo->u32TensorGenInfoSize,
                    sizeof(MI_IPU_AiIspGeneralTensorInfo_t));
        pstTensorGenralInfo++;
    }

    for (i = 0; i < pstModelHead->s32OutputNum; i++)
    {
        CamOsMemcpy(pstTensorGenralInfo,
                    pModel + pstAsaiGeneralInfo->u64OutTensorGenInfoOffset + i * pstAsaiGeneralInfo->u32TensorGenInfoSize,
                    sizeof(MI_IPU_AiIspGeneralTensorInfo_t));
        pstTensorGenralInfo++;
    }

    return 0;
}

static MI_S32 _MI_IPU_IMPL_CheckAsaiInfo(MI_U32 u32ImgSize, struct sgs_img_hdr *pstModelHead, SGS_ASAIInfo_t *pstAsaiInfo)
{
    if (!_MI_IPU_IMPL_InImage(u32ImgSize, pstModelHead->u64ConstBufOffset, pstAsaiInfo->u32ConstBufSizeToL3))
    {
        return -1;
    }
    if (pstAsaiInfo->u32StaticInstBufSize
        && !_MI_IPU_IMPL_InImage(u32ImgSize, pstAsaiInfo->u64StaticInstOffset, pstAsaiInfo->u32StaticInstBufSize))
    {
        return -1;
    }

    return 0;
}

static MI_S32 _MI_IPU_IMPL_CheckBias(MI_U32 u32ImgSize, struct sgs_img_hdr *pstModelHead, SGS_ASAIInfo_t *pstAsaiInfo)
{
    if (!pstAsaiInfo->u32BiasBufSizeToL2)
    {
        return 0;
    }
    if (!_MI_IPU_IMPL_InImage(u32ImgSize, pstAsaiInfo->u64BiasParamOffset, sizeof(SGS_BiasParam_t))
        || !_MI_IPU_IMPL_InImage(u32ImgSize, pstModelHead->u64ConstBufOffset, pstModelHead->u64ConstBufSize)
        || !_MI_IPU_IMPL_InImage(pstModelHead->u64ConstBufSize, pstAsaiInfo->u32ConstBufSizeToL3, pstAsaiInfo->u32BiasBufSizeToL2))
    {
        return -1;
    }

    return 0;
}

static MI_S32 _MI_IPU_IMPL_GetRuntimeContext(MI_U32 u32ImgSize, void *pModel, MI_IPU_ModelCopy_t *pstCopy, SGS_ASAIInfoV2_t *pstInfo)
{
    struct sgs_img_hdr *     pstModelHead   = &pstCopy->stHead;
    MI_U32                   u32SubGraphNum = MIN(pstInfo->u32SubGraphNumInH, IPU_SUBGRAPH_NUM);
    MI_U32                   u32DyInstSize  = pstInfo->u32DyInstBufOffsetInL3 ? pstInfo->u32DyInstBufSize : 0;
    SGS_ImgRuntimeContext_t *pstCtx         = pstCopy->astRuntimeCtx;
    MI_U32                   i;

    if (!_MI_IPU_IMPL_InImage(u32ImgSize, pstModelHead->u64RunTimeConfigOffset, u32SubGraphNum * sizeof(SGS_ImgRuntimeContext_t)))
    {
        return -1;
    }

    CamOsMemcpy(pstCtx, pModel + pstModelHead->u64RunTimeConfigOffset, u32SubGraphNum * sizeof(SGS_ImgRuntimeContext_t));
    for (i = 0; i < u32SubGraphNum; i++)
    {
        if (!_MI_IPU_IMPL_InImage(u32ImgSize, pstCtx[i].au64NBatchInstOffset[0], pstCtx[i].au32OfflineInstSize[0]))
        {
            return -1;
        }
        if ((u32DyInstSize || pstCtx[i].u32InstBufL3Size)
            && (pstCtx[i].u64StaticInfBufOffset < u32DyInstSize
                || !_MI_IPU_IMPL_InImage(u32ImgSize, pstCtx[i].u64StaticInfBufOffset, pstCtx[i].u32InstBufL3Size)))
        {
            return -1;
        }
    }

    return 0;
}

static MI_S32 _MI_IPU_IMPL_GetModelPrivateData(MI_IPU_Drv_CHN_t *pstCHN, MI_IPU_Model_Info_t *pstInfo)
{
    void *                    pModel;
    MI_IPU_ModelCopy_t *      pstCopy;
    struct sgs_img_hdr *      pstModelHead;
    MI_U32                    u32Size;
    SGS_Tensor_t              stTensor;
    int                       i;
    MI_S32                    s32Ret = 0;
    MI_IPU_DrvModelInfoExt_t *pstModelInfoExt;
    SGS_BiasParam_t *         pstBiasParam;
    MI_U32                    u32ImgSize = pstCHN->stModelInfo.u32ImgSize;

    if (!_MI_IPU_IMPL_CheckAiispModel(pstCHN->stModelInfo.u32ModelType))
    {
        return 0;
    }

    if (u32ImgSize < sizeof(struct sgs_img_hdr))
    {
        CamOsPrintf("channel%u model size %u is too small\n", pstCHN->stModelInfo.u8ChnId, u32ImgSize);
        return E_IPU_ERR_INVALID_MODEL_BUFFER;
    }

    pstCopy = CamOsMemAlloc(sizeof(MI_IPU_ModelCopy_t));
    if (!pstCopy)
    {
        CamOsPrintf("fail to allocate memory for channel%u model header: out of memory\n", pstCHN->stModelInfo.u8ChnId);
        return E_IPU_ERR_NOMEM;
    }

    pModel = g_miSysInternalApis.mi_sys_Vmap(pstCHN->stModelInfo.u64ImgPhyAddr, pstCHN->stModelInfo.u32ImgSize, TRUE);
    if (!pModel)
    {
        CamOsPrintf("fail to map model to get model private data\n");
        s32Ret = E_IPU_ERR_MAP;
        goto free_copy;
    }

    pstModelHead = &pstCopy->stHead;
    CamOsMemcpy(pstModelHead, pModel, sizeof(struct sgs_img_hdr));
    if ((MI_U32)pstModelHead->s32InputNum > IPU_TENSOR_NUM || (MI_U32)pstModelHead->s32OutputNum > IPU_TENSOR_NUM
        || pstModelHead->s32InputNum + pstModelHead->s32OutputNum > IPU_TENSOR_NUM)
    {
        CamOsPrintf("channel%u model has too many tensors: %d + %d\n", pstCHN->stModelInfo.u8ChnId, pstModelHead->s32InputNum,
                    pstModelHead->s32OutputNum);
        s32Ret = E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_DESC;
        goto unmap_model;
    }

    if (pstCHN->stModelInfo.u32ModelType == IPU_MODEL_TYPE_AIISP)
    {
        u32Size = sizeof(MI_IPU_DrvModelInfoExt_t) + sizeof(SGS_ASAIInfo_t) + pstModelHead->s32InputNum * sizeof(SGS_ASAIInTensorExtraInfo_t)
                  + pstModelHead->s32OutputNum * sizeof(SGS_ASAIOutTensorExtraInfo_t) + sizeof(SGS_BiasParam_t);
    }
    else if (pstCHN->stModelInfo.u32ModelType == IPU_MODEL_TYPE_AIISP_MULTI_GRAPH)
    {
        u32Size = sizeof(MI_IPU_DrvModelInfoExt_t) + sizeof(SGS_ASAIInfoV2_t) + pstModelHead->s32InputNum * sizeof(SGS_ASAIInTensorExtraInfoV2_t)
                  + pstModelHead->s32OutputNum * sizeof(SGS_ASAIOutTensorExtraInfoV2_t) + IPU_SUBGRAPH_NUM * sizeof(SGS_IPUInstInfo_t)
                  + IPU_SUBGRAPH_NUM * sizeof(SGS_IPUInstInL3Info_t) + sizeof(SGS_BiasParam_t);
    }
    else if (pstCHN->stModelInfo.u32ModelType == IPU_MODEL_TYPE_AIAUDIO)
    {
        u32Size = sizeof(MI_IPU_DrvModelInfoExt_t) + sizeof(SGS_ASAIInfo_t);
    }
    else
    {
        CamOsPrintf("do not support %d type aisp model\n", pstCHN->stModelInfo.u32ModelType);
        s32Ret = E_IPU_ERR_FAILED;
        goto unmap_model;
    }

    pstCHN->stModelInfo.pstModelPrivate = CamOsMemCalloc(1, u32Size);
    if (!pstCHN->stModelInfo.pstModelPrivate)
    {
        CamOsPrintf("fail to allocate memory for channel%u private data: out of memory\n", pstCHN->stModelInfo.u8ChnId);
        s32Ret = E_IPU_ERR_NOMEM;
        goto unmap_model;
    }

    pstModelInfoExt                       = pstCHN->stModelInfo.pstModelPrivate;
    pstModelInfoExt->u32InputTensorCount  = pstModelHead->s32InputNum;
    pstModelInfoExt->u32OutputTensorCount = pstModelHead->s32OutputNum;
    pstModelInfoExt->u64ConstBufOffset    = pstCHN->stModelInfo.u64ImgPhyAddr + pstModelHead->u64ConstBufOffset;

    if (pstCHN->stModelInfo.u32ModelType == IPU_MODEL_TYPE_AIISP)
    {
        SGS_ASAIInfo_t *              pstAsaiInfo;
        SGS_ASAIInTensorExtraInfo_t * pstInExtraInfo;
        SGS_ASAIOutTensorExtraInfo_t *pstOutExtraInfo;

        pstAsaiInfo = pstCHN->stModelInfo.pstModelPrivate + sizeof(MI_IPU_DrvModelInfoExt_t);
        if (!_MI_IPU_IMPL_InImage(u32ImgSize, pstModelHead->u64ModelPrivateOffset, sizeof(SGS_ASAIInfo_t)))
        {
            goto wrong_model;
        }
        CamOsMemcpy(pstAsaiInfo, pModel + pstModelHead->u64ModelPrivateOffset, sizeof(SGS_ASAIInfo_t));
        if (_MI_IPU_IMPL_CheckAsaiInfo(u32ImgSize, pstModelHead, pstAsaiInfo) || _MI_IPU_IMPL_CheckBias(u32ImgSize, pstModelHead, pstAsaiInfo))
        {
            goto wrong_model;
        }
        pstAsaiInfo->u64StaticInstOffset += pstCHN->stModelInfo.u64ImgPhyAddr;
        pstModelInfoExt->u32ConstBufSizeToL3 = pstAsaiInfo->u32ConstBufSizeToL3;

        if (!_MI_IPU_IMPL_InImage(u32ImgSize, pstAsaiInfo->u64InTensorExtraInfoOffset,
                                  pstModelHead->s32InputNum * sizeof(SGS_ASAIInTensorExtraInfo_t))
            || !_MI_IPU_IMPL_InImage(u32ImgSize, pstAsaiInfo->u64OutTensorExtraInfoOffset,
                                     pstModelHead->s32OutputNum * sizeof(SGS_ASAIOutTensorExtraInfo_t)))
        {
            goto wrong_model;
        }

        pstInExtraInfo = (SGS_ASAIInTensorExtraInfo_t *)(pstAsaiInfo + 1);
        CamOsMemcpy(pstInExtraInfo, pModel + pstAsaiInfo->u64InTensorExtraInfoOffset,
                    pstModelHead->s32InputNum * sizeof(SGS_ASAIInTensorExtraInfo_t));

        pstOutExtraInfo = (SGS_ASAIOutTensorExtraInfo_t *)(pstInExtraInfo + pstModelHead->s32InputNum);
        CamOsMemcpy(pstOutExtraInfo, pModel + pstAsaiInfo->u64OutTensorExtraInfoOffset,
                    pstModelHead->s32OutputNum * sizeof(SGS_ASAIOutTensorExtraInfo_t));
        pstBiasParam = (SGS_BiasParam_t *)(pstOutExtraInfo + pstModelHead->s32OutputNum);

        if (pstAsaiInfo->u32BiasBufSizeToL2)
        {
            CamOsMemcpy(pstBiasParam, pModel + pstAsaiInfo->u64BiasParamOffset, sizeof(SGS_BiasParam_t));
            pstModelInfoExt->u64BiasParamOffset =
                pstCHN->stModelInfo.u64ImgPhyAddr + pstAsaiInfo->u32ConstBufSizeToL3 + pstModelHead->u64ConstBufOffset;
        }
    }
    else if (pstCHN->stModelInfo.u32ModelType == IPU_MODEL_TYPE_AIISP_MULTI_GRAPH)
    {
        SGS_ASAIInfoV2_t *              pstAiIspMultiGraphInfo;
        SGS_ASAIInTensorExtraInfoV2_t * pstMultiGraphInExtraInfo;
        SGS_ASAIOutTensorExtraInfoV2_t *pstMultiGraphOutExtraInfo;
        SGS_IPUInstInfo_t *             pstIpuDynamicInfo;
        SGS_IPUInstInL3Info_t *         pstIpuL3InstInfo;
        uint32_t                        u32Idx;
        SGS_ImgRuntimeContext_t *       pstCtx;

        pstAiIspMultiGraphInfo = pstCHN->stModelInfo.pstModelPrivate + sizeof(MI_IPU_DrvModelInfoExt_t);
        if (!_MI_IPU_IMPL_InImage(u32ImgSize, pstModelHead->u64ModelPrivateOffset, sizeof(SGS_ASAIInfoV2_t)))
        {
            goto wrong_model;
        }
        CamOsMemcpy(pstAiIspMultiGraphInfo, pModel + pstModelHead->u64ModelPrivateOffset, sizeof(SGS_ASAIInfoV2_t));
        if (!pstAiIspMultiGraphInfo->u32SubGraphNumInH)
        {
            CamOsPrintf("channel%u model has no subgraph\n", pstCHN->stModelInfo.u8ChnId);
            s32Ret = E_IPU_ERR_INVALID_SUBNET_ID;
            goto unmap_model;
        }
        if (_MI_IPU_IMPL_CheckAsaiInfo(u32ImgSize, pstModelHead, &pstAiIspMultiGraphInfo->stAsaiInfo)
            || _MI_IPU_IMPL_CheckBias(u32ImgSize, pstModelHead, &pstAiIspMultiGraphInfo->stAsaiInfo)
            || !_MI_IPU_IMPL_InImage(u32ImgSize, pstAiIspMultiGraphInfo->stAsaiInfo.u64InTensorExtraInfoOffset,
                                     pstModelHead->s32InputNum * sizeof(SGS_ASAIInTensorExtraInfoV2_t))
            || !_MI_IPU_IMPL_InImage(u32ImgSize, pstAiIspMultiGraphInfo->stAsaiInfo.u64OutTensorExtraInfoOffset,
                                     pstModelHead->s32OutputNum * sizeof(SGS_ASAIOutTensorExtraInfoV2_t))
            || _MI_IPU_IMPL_GetRuntimeContext(u32ImgSize, pModel, pstCopy, pstAiIspMultiGraphInfo))
        {
            goto wrong_model;
        }
        pstAiIspMultiGraphInfo->stAsaiInfo.u64StaticInstOffset += pstCHN->stModelInfo.u64ImgPhyAddr;
        pstModelInfoExt->u32ConstBufSizeToL3 = pstAiIspMultiGraphInfo->stAsaiInfo.u32ConstBufSizeToL3;

        pstMultiGraphInExtraInfo = (SGS_ASAIInTensorExtraInfoV2_t *)(pstAiIspMultiGraphInfo + 1);
        CamOsMemcpy(pstMultiGraphInExtraInfo, pModel + pstAiIspMultiGraphInfo->stAsaiInfo.u64InTensorExtraInfoOffset,
                    pstModelHead->s32InputNum * sizeof(SGS_ASAIInTensorExtraInfoV2_t));
        for (i = 0; i < pstModelHead->s32InputNum; i++)
        {
            if (pstAiIspMultiGraphInfo->stAsaiInfo.u16RingMode)
            {
                if (pstMultiGraphInExtraInfo->stTensorDescInfo.s32ChannelId == 0)
                {
                    _MI_IPU_IMPL_StoreRingDescByChn(E_IPU_RINGCHN_RX0, pstMultiGraphInExtraInfo, pstCHN, i);
                }
                else if (pstMultiGraphInExtraInfo->stTensorDescInfo.s32ChannelId == 1)
                {
                    _MI_IPU_IMPL_StoreRingDescByChn(E_IPU_RINGCHN_IN_ADDR_RING0, pstMultiGraphInExtraInfo, pstCHN, i);
                }
                else if (pstMultiGraphInExtraInfo->stTensorDescInfo.s32ChannelId == 2)
                {
                    _MI_IPU_IMPL_StoreRingDescByChn(E_IPU_RINGCHN_RX1, pstMultiGraphInExtraInfo, pstCHN, i);
                }
                else if (pstMultiGraphInExtraInfo->stTensorDescInfo.s32ChannelId == 3)
                {
                    _MI_IPU_IMPL_StoreRingDescByChn(E_IPU_RINGCHN_IN_ADDR_RING1, pstMultiGraphInExtraInfo, pstCHN, i);
                }
            }
            pstMultiGraphInExtraInfo++;
        }

        pstMultiGraphOutExtraInfo = (SGS_ASAIOutTensorExtraInfoV2_t *)pstMultiGraphInExtraInfo;
        CamOsMemcpy(pstMultiGraphOutExtraInfo, pModel + pstAiIspMultiGraphInfo->stAsaiInfo.u64OutTensorExtraInfoOffset,
                    pstModelHead->s32OutputNum * sizeof(SGS_ASAIOutTensorExtraInfoV2_t));
        for (i = 0; i < pstModelHead->s32OutputNum; i++)
        {
            if (pstAiIspMultiGraphInfo->stAsaiInfo.u16RingMode)
            {
                if (pstMultiGraphOutExtraInfo->stTensorDescInfo.s32ChannelId == 0)
                {
                    _MI_IPU_IMPL_StoreRingDescByChn(E_IPU_RINGCHN_TX0, pstMultiGraphOutExtraInfo, pstCHN, i + pstModelHead->s32InputNum);
                }
                else if (pstMultiGraphOutExtraInfo->stTensorDescInfo.s32ChannelId == 1)
                {
                    _MI_IPU_IMPL_StoreRingDescByChn(E_IPU_RINGCHN_OUT_ADDR_RING0, pstMultiGraphOutExtraInfo, pstCHN,
                                                    i + pstModelHead->s32InputNum);
                }
                else if (pstMultiGraphOutExtraInfo->stTensorDescInfo.s32ChannelId == 2)
                {
                    _MI_IPU_IMPL_StoreRingDescByChn(E_IPU_RINGCHN_OUT_ADDR_RING1, pstMultiGraphOutExtraInfo, pstCHN,
                                                    i + pstModelHead->s32InputNum);
                }
            }
            pstMultiGraphOutExtraInfo++;
        }

        pstIpuDynamicInfo = (SGS_IPUInstInfo_t *)pstMultiGraphOutExtraInfo;
        pstCtx            = pstCopy->astRuntimeCtx;
        for (i = 0; i < IPU_SUBGRAPH_NUM; i++)
        {
            u32Idx = i < pstAiIspMultiGraphInfo->u32SubGraphNumInH ? i : pstAiIspMultiGraphInfo->u32SubGraphNumInH - 1;
            pstIpuDynamicInfo[i].u64InstAddr = pstCHN->stModelInfo.u64ImgPhyAddr + pstCtx[u32Idx].au64NBatchInstOffset[0];
            pstIpuDynamicInfo[i].u64InstAddr += pstCtx[u32Idx].u32InstBufL3Size ? pstCtx[u32Idx].u32DataBufL3Size : 0;
            pstIpuDynamicInfo[i].u32InstSize = pstCtx[u32Idx].au32OfflineInstSize[0];
            if (pstAiIspMultiGraphInfo->u32IsDyInstInL3[i] == 1)
            {
                pstIpuDynamicInfo[i].u32L3Addr = pstAiIspMultiGraphInfo->u32DyInstBufOffsetInL3;
            }
        }

        pstIpuL3InstInfo = (SGS_IPUInstInL3Info_t *)(pstIpuDynamicInfo + IPU_SUBGRAPH_NUM);
        for (i = 0; i < IPU_SUBGRAPH_NUM; i++)
        {
            u32Idx = i < pstAiIspMultiGraphInfo->u32SubGraphNumInH ? i : pstAiIspMultiGraphInfo->u32SubGraphNumInH - 1;
            if (pstAiIspMultiGraphInfo->u32DyInstBufOffsetInL3)
            {
                pstIpuL3InstInfo[i].u32SrcInstSize = pstCtx[u32Idx].u32InstBufL3Size + pstAiIspMultiGraphInfo->u32DyInstBufSize;
                pstIpuL3InstInfo[i].u64SrcInstAddr =
                    pstCHN->stModelInfo.u64ImgPhyAddr - pstAiIspMultiGraphInfo->u32DyInstBufSize + pstCtx[u32Idx].u64StaticInfBufOffset;
                pstIpuL3InstInfo[i].u32Tag       = u32Idx;
                pstIpuL3InstInfo[i].u32DstL3Addr = pstAiIspMultiGraphInfo->u32DyInstBufOffsetInL3;
            }
            else if (pstCtx[u32Idx].u32InstBufL3Size)
            {
                pstIpuL3InstInfo[i].u32SrcInstSize = pstCtx[u32Idx].u32InstBufL3Size;
                pstIpuL3InstInfo[i].u64SrcInstAddr = pstCHN->stModelInfo.u64ImgPhyAddr + pstCtx[u32Idx].u64StaticInfBufOffset;
                pstIpuL3InstInfo[i].u32Tag         = u32Idx;
                pstIpuL3InstInfo[i].u32DstL3Addr   = pstAiIspMultiGraphInfo->stAsaiInfo.u32StaticInstBufOffsetInL3;
            }
        }

        pstBiasParam = (SGS_BiasParam_t *)(pstIpuL3InstInfo + IPU_SUBGRAPH_NUM);
        if (pstAiIspMultiGraphInfo->stAsaiInfo.u32BiasBufSizeToL2)
        {
            CamOsMemcpy(pstBiasParam, pModel + pstAiIspMultiGraphInfo->stAsaiInfo.u64BiasParamOffset, sizeof(SGS_BiasParam_t));
            pstModelInfoExt->u64BiasParamOffset = pstCHN->stModelInfo.u64ImgPhyAddr
                                                  + pstAiIspMultiGraphInfo->stAsaiInfo.u32ConstBufSizeToL3 + pstModelHead->u64ConstBufOffset;
        }

        if (pstAiIspMultiGraphInfo->stAsaiInfo.u16AiIspType == IPU_AIISP_TYPE_GENERAL)
        {
            if (!_MI_IPU_IMPL_InImage(u32ImgSize, pstModelHead->u64ModelPrivateOffset + pstAiIspMultiGraphInfo->stAsaiInfo.u32GeneralInfoRelOffset,
                                      sizeof(SGS_ASAIGeneralInfo_t)))
            {
                goto wrong_model;
            }
            pstCHN->bGeneralAiIspModel = TRUE;
            CamOsMemcpy(&pstCopy->stGeneralInfo,
                        pModel + (MI_U32)(pstModelHead->u64ModelPrivateOffset + pstAiIspMultiGraphInfo->stAsaiInfo.u32GeneralInfoRelOffset),
                        sizeof(SGS_ASAIGeneralInfo_t));
            s32Ret = _MI_IPU_IMPL_StoreAsaiGeneralInfo(pstCopy, pModel, pstCHN);
        }
    }
    else if (pstCHN->stModelInfo.u32ModelType == IPU_MODEL_TYPE_AIAUDIO)
    {
        SGS_ASAIInfo_t *pstAsaiInfo;

        pstAsaiInfo = pstCHN->stModelInfo.pstModelPrivate + sizeof(MI_IPU_DrvModelInfoExt_t);
        if (!_MI_IPU_IMPL_InImage(u32ImgSize, pstModelHead->u64ModelPrivateOffset, sizeof(SGS_ASAIInfo_t)))
        {
            goto wrong_model;
        }
        CamOsMemcpy(pstAsaiInfo, pModel + pstModelHead->u64ModelPrivateOffset, sizeof(SGS_ASAIInfo_t));
        if (_MI_IPU_IMPL_CheckAsaiInfo(u32ImgSize, pstModelHead, pstAsaiInfo))
        {
            goto wrong_model;
        }
        pstAsaiInfo->u64StaticInstOffset += pstCHN->stModelInfo.u64ImgPhyAddr;
        pstModelInfoExt->u32ConstBufSizeToL3 = pstAsaiInfo->u32ConstBufSizeToL3;
        goto exit;
    }

    pstModelInfoExt->s32PrevTensorIndex = -1;
    if (!_MI_IPU_IMPL_InImage(u32ImgSize, pstModelHead->u64InputOffset, pstModelInfoExt->u32InputTensorCount * sizeof(SGS_Tensor_t)))
    {
        goto wrong_model;
    }
    for (i = 0; i < pstModelInfoExt->u32InputTensorCount; i++)
    {
        CamOsMemcpy(&stTensor, pModel + pstModelHead->u64InputOffset + i * sizeof(SGS_Tensor_t), sizeof(SGS_Tensor_t));
        if (!_MI_IPU_IMPL_InImage(u32ImgSize, stTensor.u64TensorNameOffset,
                                  MIN(stTensor.u64TensorNameLength, CamOsStrlen(IPU_PREV_TENSOR_NAME))))
        {
            goto wrong_model;
        }
        if (!CamOsStrncmp(pModel + stTensor.u64TensorNameOffset, IPU_PREV_TENSOR_NAME,
                          MIN(stTensor.u64TensorNameLength, CamOsStrlen(IPU_PREV_TENSOR_NAME))))
        {
            pstModelInfoExt->s32PrevTensorIndex = i;
        }
    }

exit:
    pstModelInfoExt->u32Direct   = 0xffffffff;
    pstModelInfoExt->bFirstFrame = TRUE;
    goto unmap_model;

wrong_model:
    CamOsPrintf("channel%u model has data outside the model\n", pstCHN->stModelInfo.u8ChnId);
    s32Ret = E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_DESC;

unmap_model:
    g_miSysInternalApis.mi_sys_UnVmap(pModel);

free_copy:
    CamOsMemRelease(pstCopy);

    return s32Ret;
}

static MI_S32 _MI_IPU_IMPL_MapModelType(MI_U32 u32ModelType)
{
    switch (u32ModelType)
    {
        case IPU_MODEL_TYPE_AIISP:
        case IPU_MODEL_TYPE_AIISP_MULTI_GRAPH:
            return E_ASAI_MODEL_TYPE_AIISP;

        case IPU_MODEL_TYPE_AIAUDIO:
            return E_ASAI_MODEL_TYPE_AIAUDIO;

        default:
            return -1;
    }
}

static const char *_MI_IPU_IMPL_GetModelTypeStr(E_ASAI_MODEL_TYPE eType)
{
    switch (eType)
    {
        case E_ASAI_MODEL_TYPE_AIISP:
            return "aiisp";

        case E_ASAI_MODEL_TYPE_AIAUDIO:
            return "ai audio";

        default:
            return "unknown";
    }
}

static MI_S32 _MI_IPU_IMPL_CheckModelTypeConflict(MI_U32 u32ModelType, MI_U32 *pu32ModelCntByType)
{
    int    i;
    MI_S32 s32Type;

    if (!_MI_IPU_IMPL_CheckAiispModel(u32ModelType) || g_preemptASAI)
    {
        return 0;
    }

    s32Type = _MI_IPU_IMPL_MapModelType(u32ModelType);
    if (s32Type < 0)
    {
        CamOsPrintf("error: do not support %d aiisp model type\n", u32ModelType);
        return E_IPU_ERR_RESOURCE_CONFLICT;
    }

    for (i = 0; i < E_ASAI_MODEL_TYPE_MAX; i++)
    {
        if (i != s32Type && pu32ModelCntByType[i])
        {
            CamOsPrintf("error: fail to create %s model, %s model still run, please destroy %s model first\n",
                        _MI_IPU_IMPL_GetModelTypeStr(s32Type), _MI_IPU_IMPL_GetModelTypeStr(i), _MI_IPU_IMPL_GetModelTypeStr(i));
            return E_IPU_ERR_RESOURCE_CONFLICT;
        }
    }

    return 0;
}

static void _MI_IPU_IMPL_UpdateModelResConfig(MI_U32 u32ModelType, MI_U32 *pu32ModelCntByType, int s32Add)
{
    MI_S32 s32Type, s32Val;
    MI_U32 u32DevId = 0;

    if (!_MI_IPU_IMPL_CheckAiispModel(u32ModelType) || g_preemptASAI)
    {
        return;
    }

    s32Type = _MI_IPU_IMPL_MapModelType(u32ModelType);
    if (s32Type < 0)
    {
        CamOsPrintf("error: do not support %d aiisp model type\n", u32ModelType);
        return;
    }

    if (s32Add)
    {
        pu32ModelCntByType[s32Type]++;
        if (s32Type == E_ASAI_MODEL_TYPE_AIAUDIO)
        {
            s32Val = E_ACCESS_REG_BY_BIT_FIELD;
        }
        else
        {
            s32Val = E_ACCESS_REG_BY_CMDQ;
        }
        Hal_Setup_IpuRegMethod(u32DevId, s32Val);
    }
    else
    {
        pu32ModelCntByType[s32Type]--;
    }
}

static MI_S32 _MI_IPU_IMPL_CheckModelL3SizeReq(MI_IPU_Model_Info_t *pstInfo)
{
    MI_S32                 i, s32Ret = 0;
    MI_U32 *               pu32Size, *pCur, *pOtherSide, u32DataBufL3Size;
    MI_IPU_L3SizeManage_t *pstL3SizeManage = &g_stDrvStruct.stL3SizeManage;
    MI_BOOL                bAiispModel;

    u32DataBufL3Size = pstInfo->u32DataBufL3Size;
    if (!u32DataBufL3Size)
    {
        if ((pstInfo->u32ModelType == IPU_MODEL_TYPE_OFFLINE || pstInfo->u32ModelType == IPU_MODEL_TYPE_OFFLINE_V2) && pstInfo->u8ExclusiveTask)
        {
            u32DataBufL3Size = IPU_L3_SIZE;
        }
        else
        {
            return 0;
        }
    }

    CamOsSpinLock(&pstL3SizeManage->stSpinLock);

    bAiispModel = _MI_IPU_IMPL_CheckAiispModel(pstInfo->u32ModelType);
    if (bAiispModel)
    {
        pOtherSide = &pstL3SizeManage->u32CommonSizeMax;
        pCur       = &pstL3SizeManage->u32AiispSizeMax;
        pu32Size   = pstL3SizeManage->au32AiispSize;
    }
    else
    {
        pOtherSide = &pstL3SizeManage->u32AiispSizeMax;
        pCur       = &pstL3SizeManage->u32CommonSizeMax;
        pu32Size   = pstL3SizeManage->au32CommonSize;
    }

    if (u32DataBufL3Size + *pOtherSide > IPU_L3_SIZE)
    {
        if (u32DataBufL3Size != IPU_L3_SIZE)
        {
            CamOsPrintf("available resource size(%u) is less than this model's requirement(%u)\n", IPU_L3_SIZE - *pOtherSide, u32DataBufL3Size);
        }
        else
        {
            if (bAiispModel)
            {
                CamOsPrintf("error: fail to create %s model, exclusive model still run, please destroy exclusive model first\n",
                            _MI_IPU_IMPL_GetModelTypeStr(_MI_IPU_IMPL_MapModelType(pstInfo->u32ModelType)));
            }
            else
            {
                for (i = 0; i < E_ASAI_MODEL_TYPE_MAX; i++)
                {
                    if (pstL3SizeManage->au32ModelCntByType[i])
                    {
                        CamOsPrintf("error: fail to create exclusive model, %s model still run, please destroy %s model first\n",
                                    _MI_IPU_IMPL_GetModelTypeStr(i), _MI_IPU_IMPL_GetModelTypeStr(i));
                    }
                }
            }
        }
        s32Ret = E_IPU_ERR_RESOURCE_CONFLICT;
        goto exit;
    }

    s32Ret = _MI_IPU_IMPL_CheckModelTypeConflict(pstInfo->u32ModelType, pstL3SizeManage->au32ModelCntByType);
    if (s32Ret)
    {
        goto exit;
    }

    _MI_IPU_IMPL_UpdateModelResConfig(pstInfo->u32ModelType, pstL3SizeManage->au32ModelCntByType, 1);

    if (u32DataBufL3Size > *pCur)
    {
        *pCur = u32DataBufL3Size;
    }

    for (i = 0; i < MI_IPU_MAX_CHN; i++)
    {
        if (pu32Size[i] == 0)
        {
            pu32Size[i] = u32DataBufL3Size;
            break;
        }
    }

exit:
    CamOsSpinUnlock(&pstL3SizeManage->stSpinLock);

    return s32Ret;
}

static void _MI_IPU_IMPL_RemoveModelL3SizeReq(MI_U32 u32ModelType, MI_U32 u32SizeReq, MI_U8 u8ExclusiveTask)
{
    MI_S32                 i;
    MI_U32 *               pu32Size, *pCur, u32DataBufL3Size, u32Max = 0;
    MI_IPU_L3SizeManage_t *pstL3SizeManage = &g_stDrvStruct.stL3SizeManage;

    u32DataBufL3Size = u32SizeReq;
    if (!u32DataBufL3Size)
    {
        if ((u32ModelType == IPU_MODEL_TYPE_OFFLINE || u32ModelType == IPU_MODEL_TYPE_OFFLINE_V2) && u8ExclusiveTask)
        {
            u32DataBufL3Size = IPU_L3_SIZE;
        }
        else
        {
            return;
        }
    }

    CamOsSpinLock(&pstL3SizeManage->stSpinLock);

    if (_MI_IPU_IMPL_CheckAiispModel(u32ModelType))
    {
        pCur     = &pstL3SizeManage->u32AiispSizeMax;
        pu32Size = pstL3SizeManage->au32AiispSize;
    }
    else
    {
        pCur     = &pstL3SizeManage->u32CommonSizeMax;
        pu32Size = pstL3SizeManage->au32CommonSize;
    }

    for (i = 0; i < MI_IPU_MAX_CHN; i++)
    {
        if (pu32Size[i] == u32DataBufL3Size)
        {
            pu32Size[i] = 0;
            break;
        }
    }

    for (i = 0; i < MI_IPU_MAX_CHN; i++)
    {
        if (pu32Size[i] && pu32Size[i] > u32Max)
        {
            u32Max = pu32Size[i];
        }
    }

    if (*pCur == u32DataBufL3Size)
    {
        *pCur = u32Max;
    }

    _MI_IPU_IMPL_UpdateModelResConfig(u32ModelType, &pstL3SizeManage->au32ModelCntByType[0], 0);

    CamOsSpinUnlock(&pstL3SizeManage->stSpinLock);
}

void MI_IPU_IMPL_ClearPrefetchTag4Chn(MI_IPU_Drv_CHN_t *pstCHN)
{
    if (_MI_IPU_IMPL_CheckAiispModel(pstCHN->stModelInfo.u32ModelType))
    {
        Hal_Ipu_ClearPrefetchTag4Chn(pstCHN->stModelInfo.u8ChnId);
    }
}

static MI_S32 _MI_IPU_IMPL_CreateChannel(MI_IPU_Model_Info_t *pstInfo, pid_t tgid)
{
    MI_S32                        i, s32Ret = 0;
    MI_U32                        u32ChnId = pstInfo->u8ChnId, u32Cnt;
    MI_IPU_Drv_CHN_t *            pstCHN;
    MI_IPU_Model_SubGraph_Info_t *pstModelSubGraph;

    s32Ret = _MI_IPU_IMPL_CreateChannelCheck(u32ChnId);
    if (!s32Ret && !g_stDrvStruct.baChnBeUsed[u32ChnId])
    {
        CamOsPrintf("channel%u is not exist\n", u32ChnId);
        s32Ret = E_IPU_ERR_CHNID_UNEXIST;
    }
    if (!s32Ret)
    {
        s32Ret = _MI_IPU_IMPL_CheckOwner(u32ChnId, tgid);
    }
    if (s32Ret)
    {
        return s32Ret;
    }

    if (!pstInfo->u32SubGraphCnt || pstInfo->u32SubGraphCnt > sizeof(pstCHN->astSwdispMem) / sizeof(pstCHN->astSwdispMem[0]))
    {
        CamOsPrintf("channel%u has a wrong number of subgraphs: %u\n", u32ChnId, pstInfo->u32SubGraphCnt);
        return E_IPU_ERR_INVALID_SUBNET_ID;
    }

    if (!pstInfo->u32ImgSize || !pstInfo->u32ModelSize || !_MI_IPU_IMPL_AddrInImage(pstInfo, pstInfo->u32ModelPhyAddr, pstInfo->u32ModelSize))
    {
        CamOsPrintf("channel%u has a wrong model: image size %u, data size %u\n", u32ChnId, pstInfo->u32ImgSize, pstInfo->u32ModelSize);
        return E_IPU_ERR_INVALID_MODEL_BUFFER;
    }

    if (!g_miSysInternalApis.mi_sys_PhyAddrIsInMmaHeapRange(pstInfo->u64ImgPhyAddr, pstInfo->u32ImgSize))
    {
        CamOsPrintf("channel%u model is outside the media memory: %llx, %u\n", u32ChnId, pstInfo->u64ImgPhyAddr, pstInfo->u32ImgSize);
        return E_IPU_ERR_INVALID_MODEL_BUFFER;
    }

    s32Ret = _MI_IPU_IMPL_CheckModelL3SizeReq(pstInfo);
    if (s32Ret)
    {
        return s32Ret;
    }

    pstCHN = CamOsMemCalloc(1, sizeof(MI_IPU_Drv_CHN_t));
    if (!pstCHN)
    {
        CamOsPrintf("fail to allocate memory for channel %u: out of memory\n", u32ChnId);
        s32Ret = E_IPU_ERR_NOMEM;
        goto remove_l3;
    }

    pstCHN->stModelInfo.pstDrvSubGraph = CamOsMemCalloc(pstInfo->u32SubGraphCnt, sizeof(MI_IPU_Drv_Model_SubGraph_Info_t));
    if (!pstCHN->stModelInfo.pstDrvSubGraph)
    {
        CamOsPrintf("fail to allocate memory for channel %u subgraph: out of memory\n", u32ChnId);
        s32Ret = E_IPU_ERR_NOMEM;
        goto free_chn;
    }

    pstModelSubGraph = CamOsMemCalloc(pstInfo->u32SubGraphCnt, sizeof(MI_IPU_Model_SubGraph_Info_t));
    if (!pstModelSubGraph)
    {
        CamOsPrintf("fail to allocate temp memory for channel %u subgraph: out of memory\n", u32ChnId);
        s32Ret = E_IPU_ERR_NOMEM;
        goto free_drv_subgraph;
    }

    s32Ret = CamOsCopyFromUpperLayer(pstModelSubGraph, pstInfo->pstModelSubGraph, pstInfo->u32SubGraphCnt * sizeof(MI_IPU_Model_SubGraph_Info_t));
    if (s32Ret)
    {
        CamOsPrintf("Error: fail to copy subgraph data from user to kernel\n");
        s32Ret = E_IPU_ERR_FAILED;
        goto free_subgraph;
    }

    pstCHN->stModelInfo.u8ChnId           = pstInfo->u8ChnId;
    pstCHN->stModelInfo.u8IpuAffinity     = pstInfo->u8IpuAffinity;
    pstCHN->stModelInfo.u8HeavyTask       = pstInfo->u8HeavyTask;
    pstCHN->stModelInfo.u8ExclusiveTask   = pstInfo->u8ExclusiveTask;
    pstCHN->stModelInfo.u32ModelPhyAddr   = pstInfo->u32ModelPhyAddr;
    pstCHN->stModelInfo.u32ModelSize      = pstInfo->u32ModelSize;
    pstCHN->stModelInfo.u32IpuFwPhyAddrExt = pstInfo->u32IpuFwPhyAddrExt;
    pstCHN->stModelInfo.u32IpuFwSize      = pstInfo->u32IpuFwSize;
    pstCHN->stModelInfo.u8Valid           = 1;
    pstCHN->stModelInfo.u32SubGraphCnt    = pstInfo->u32SubGraphCnt;
    for (i = 0; i < pstCHN->stModelInfo.u32SubGraphCnt; i++)
    {
        s32Ret = _MI_IPU_IMPL_CheckSubGraph(pstInfo, &pstModelSubGraph[i], i);
        if (s32Ret)
        {
            goto free_subgraph;
        }
        pstCHN->stModelInfo.pstDrvSubGraph[i].u32SwdispDataPhyAddr = pstModelSubGraph[i].u32SwdispDataPhyAddr;
        pstCHN->stModelInfo.pstDrvSubGraph[i].u32SwdispDataSize    = pstModelSubGraph[i].u32SwdispDataSize;
        for (u32Cnt = 0; u32Cnt < pstModelSubGraph[i].u32TotalBatchTypes; u32Cnt++)
        {
            pstCHN->stModelInfo.pstDrvSubGraph[i].au32OfflineCmdAddr[u32Cnt] = pstModelSubGraph[i].au32OfflineCmdAddr[u32Cnt];
            pstCHN->stModelInfo.pstDrvSubGraph[i].au32OfflineCmdSize[u32Cnt] = pstModelSubGraph[i].au32OfflineCmdSize[u32Cnt];
            pstCHN->stModelInfo.pstDrvSubGraph[i].au32MmuCfgAddr[u32Cnt]     = pstModelSubGraph[i].au32MmuCfgAddr[u32Cnt];
            pstCHN->stModelInfo.pstDrvSubGraph[i].au32MmuCfgSize[u32Cnt]     = pstModelSubGraph[i].au32MmuCfgSize[u32Cnt];
        }
        pstCHN->stModelInfo.pstDrvSubGraph[i].u32TotalBatchTypes = pstModelSubGraph[i].u32TotalBatchTypes;
        pstCHN->stModelInfo.pstDrvSubGraph[i].u32NonStackSize = pstModelSubGraph[i].u32NonStackSize;
        pstCHN->stModelInfo.pstDrvSubGraph[i].u32StackSize    = pstModelSubGraph[i].u32StackSize;
    }

    pstCHN->stModelInfo.u32ModelType     = pstInfo->u32ModelType;
    pstCHN->stModelInfo.u64ImgPhyAddr    = pstInfo->u64ImgPhyAddr;
    pstCHN->stModelInfo.u32ImgSize       = pstInfo->u32ImgSize;
    pstCHN->stModelInfo.u32DataBufL3Size = pstInfo->u32DataBufL3Size;

    pstCHN->u32NonStackAlign = pstInfo->u32NonStackAlign;

    if (pstInfo->pstCHNShare)
    {
        pstCHN->pstCHNShare        = NULL;
        pstCHN->s32SharedOwnerTgid = tgid;
    }
    else
    {
        pstCHN->pstCHNShare = NULL;
    }

    s32Ret = _MI_IPU_IMPL_GetModelPrivateData(pstCHN, pstInfo);
    if (s32Ret)
    {
        goto free_private;
    }

    for (i = 0; i < pstCHN->stModelInfo.u32SubGraphCnt; i++)
    {
        if (pstCHN->stModelInfo.pstDrvSubGraph[i].u32SwdispDataSize)
        {
            s32Ret = _MI_IPU_IMPL_CopySwdispData(pstCHN, i);
            if (s32Ret)
            {
                goto free_swdisp;
            }
        }
    }

    if (g_perfMonitor)
    {
        pstCHN->stTimeConsume.u64Total = 0;
        pstCHN->stTimeConsume.u32Cnt   = 0;
        pstCHN->stTimeConsume.u64Avg   = 0;
        pstCHN->stTimeConsume.u64Min   = 0;
        pstCHN->stTimeConsume.u64Max   = 0;
        CamOsSpinInit(&pstCHN->stTimeConsume.stSpinlock);

        CamOsTsemDown(&g_stDrvStruct.stChnTsem);
    }

    if (_MI_IPU_IMPL_CheckAiispModel(pstCHN->stModelInfo.u32ModelType))
    {
        CamOsAtomicIncReturn(&g_stAiispChnCnt);
    }
    CamOsMemoryBarrier();
    g_stDrvStruct.pastCHN[u32ChnId] = pstCHN;

    if (g_perfMonitor)
    {
        CamOsTsemUp(&g_stDrvStruct.stChnTsem);
    }

    g_miSysInternalApis.mi_sys_EnableChannel(g_stDrvStruct.ipuSysDrvHandle, u32ChnId);

    CamOsMemRelease(pstModelSubGraph);

    return 0;

free_swdisp:
    _MI_IPU_IMPL_FreeSwdispData(pstCHN);
free_private:
    if (pstCHN->stModelInfo.pstModelPrivate)
    {
        CamOsMemRelease(pstCHN->stModelInfo.pstModelPrivate);
    }
    if (pstCHN->pstAsaiTensorGeneralInfo)
    {
        CamOsMemRelease(pstCHN->pstAsaiTensorGeneralInfo);
    }
free_subgraph:
    CamOsMemRelease(pstModelSubGraph);
free_drv_subgraph:
    CamOsMemRelease(pstCHN->stModelInfo.pstDrvSubGraph);
free_chn:
    CamOsMemRelease(pstCHN);
remove_l3:
    _MI_IPU_IMPL_RemoveModelL3SizeReq(pstInfo->u32ModelType, pstInfo->u32DataBufL3Size, pstInfo->u8ExclusiveTask);

    return s32Ret;
}

MI_S32 MI_IPU_IMPL_CreateCHN(MI_IPU_Model_Info_t *pstInfo, pid_t tgid)
{
    MI_U32 u32ChnId = pstInfo->u8ChnId;
    MI_S32 s32Ret;

    if (u32ChnId >= MI_IPU_MAX_CHN)
    {
        CamOsPrintf("channel%u exceed max channel limit:%d\n", u32ChnId, MI_IPU_MAX_CHN);
        return E_IPU_ERR_INVALID_CHNID;
    }

    CamOsRwsemDownWrite(&g_stDrvStruct.astChnResRWsem[u32ChnId]);
    s32Ret = _MI_IPU_IMPL_CreateChannel(pstInfo, tgid);
    CamOsRwsemUpWrite(&g_stDrvStruct.astChnResRWsem[u32ChnId]);

    return s32Ret;
}

MI_S32 MI_IPU_IMPL_DestroyCHN(MI_IPU_CHN *pu32ChnId, pid_t tgid)
{
    MI_S32 s32Ret;

    if (*pu32ChnId >= MI_IPU_MAX_CHN)
    {
        return E_IPU_ERR_INVALID_CHNID;
    }

    CamOsRwsemDownWrite(&g_stDrvStruct.astChnResRWsem[*pu32ChnId]);

    s32Ret = MI_IPU_IMPL_CheckChannel(*pu32ChnId);
    if (!s32Ret)
    {
        s32Ret = _MI_IPU_IMPL_CheckOwner(*pu32ChnId, tgid);
    }
    if (s32Ret)
    {
        CamOsRwsemUpWrite(&g_stDrvStruct.astChnResRWsem[*pu32ChnId]);
        return s32Ret;
    }

    _MI_IPU_IMPL_FreeSwdispData(g_stDrvStruct.pastCHN[*pu32ChnId]);

    if (g_perfMonitor)
    {
        CamOsSpinDeinit(&g_stDrvStruct.pastCHN[*pu32ChnId]->stTimeConsume.stSpinlock);

        CamOsTsemDown(&g_stDrvStruct.stChnTsem);
    }

    if (g_stDrvStruct.pastCHN[*pu32ChnId]->stModelInfo.pstModelPrivate)
    {
        CamOsMemRelease(g_stDrvStruct.pastCHN[*pu32ChnId]->stModelInfo.pstModelPrivate);
    }
    if (g_stDrvStruct.pastCHN[*pu32ChnId]->pstAsaiTensorGeneralInfo)
    {
        CamOsMemRelease(g_stDrvStruct.pastCHN[*pu32ChnId]->pstAsaiTensorGeneralInfo);
    }

    _MI_IPU_IMPL_RemoveModelL3SizeReq(g_stDrvStruct.pastCHN[*pu32ChnId]->stModelInfo.u32ModelType,
                                      g_stDrvStruct.pastCHN[*pu32ChnId]->stModelInfo.u32DataBufL3Size,
                                      g_stDrvStruct.pastCHN[*pu32ChnId]->stModelInfo.u8ExclusiveTask);

    if (_MI_IPU_IMPL_CheckAiispModel(g_stDrvStruct.pastCHN[*pu32ChnId]->stModelInfo.u32ModelType))
    {
        CamOsAtomicDecReturn(&g_stAiispChnCnt);
    }
    CamOsMemRelease(g_stDrvStruct.pastCHN[*pu32ChnId]->stModelInfo.pstDrvSubGraph);
    CamOsMemRelease(g_stDrvStruct.pastCHN[*pu32ChnId]);
    g_stDrvStruct.pastCHN[*pu32ChnId] = NULL;

    if (g_perfMonitor)
    {
        CamOsTsemUp(&g_stDrvStruct.stChnTsem);
    }

    CamOsRwsemUpWrite(&g_stDrvStruct.astChnResRWsem[*pu32ChnId]);

    g_miSysInternalApis.mi_sys_DisableChannel(g_stDrvStruct.ipuSysDrvHandle, *pu32ChnId);

    return s32Ret;
}

static MI_S32 _MI_IPU_IMPL_ThreadDestroyCHN(MI_IPU_CHN u32ChnId)
{
    MI_S32 s32Ret;

    if (u32ChnId >= MI_IPU_MAX_CHN)
    {
        return E_IPU_ERR_INVALID_CHNID;
    }

    CamOsRwsemDownWrite(&g_stDrvStruct.astChnResRWsem[u32ChnId]);

    s32Ret = MI_IPU_IMPL_CheckChannel(u32ChnId);
    if (s32Ret)
    {
        goto put_chn;
    }

    _MI_IPU_IMPL_FreeSwdispData(g_stDrvStruct.pastCHN[u32ChnId]);

    if (g_perfMonitor)
    {
        CamOsSpinDeinit(&g_stDrvStruct.pastCHN[u32ChnId]->stTimeConsume.stSpinlock);

        CamOsTsemDown(&g_stDrvStruct.stChnTsem);
    }

    if (g_stDrvStruct.pastCHN[u32ChnId]->stModelInfo.pstModelPrivate)
    {
        CamOsMemRelease(g_stDrvStruct.pastCHN[u32ChnId]->stModelInfo.pstModelPrivate);
    }
    if (g_stDrvStruct.pastCHN[u32ChnId]->pstAsaiTensorGeneralInfo)
    {
        CamOsMemRelease(g_stDrvStruct.pastCHN[u32ChnId]->pstAsaiTensorGeneralInfo);
    }

    _MI_IPU_IMPL_RemoveModelL3SizeReq(g_stDrvStruct.pastCHN[u32ChnId]->stModelInfo.u32ModelType,
                                      g_stDrvStruct.pastCHN[u32ChnId]->stModelInfo.u32DataBufL3Size,
                                      g_stDrvStruct.pastCHN[u32ChnId]->stModelInfo.u8ExclusiveTask);

    if (_MI_IPU_IMPL_CheckAiispModel(g_stDrvStruct.pastCHN[u32ChnId]->stModelInfo.u32ModelType))
    {
        CamOsAtomicDecReturn(&g_stAiispChnCnt);
    }
    CamOsMemRelease(g_stDrvStruct.pastCHN[u32ChnId]->stModelInfo.pstDrvSubGraph);
    CamOsMemRelease(g_stDrvStruct.pastCHN[u32ChnId]);
    g_stDrvStruct.pastCHN[u32ChnId] = NULL;

    if (g_perfMonitor)
    {
        CamOsTsemUp(&g_stDrvStruct.stChnTsem);
    }

    g_miSysInternalApis.mi_sys_DisableChannel(g_stDrvStruct.ipuSysDrvHandle, u32ChnId);

put_chn:
    CamOsMutexLock(&g_stDrvStruct.stChnIdMutex);

    if (!g_stDrvStruct.baChnBeUsed[u32ChnId])
    {
        CamOsMutexUnlock(&g_stDrvStruct.stChnIdMutex);
        CamOsRwsemUpWrite(&g_stDrvStruct.astChnResRWsem[u32ChnId]);
        CamOsPrintf("channel id%u is not exist\n", u32ChnId);
        return E_IPU_ERR_CHNID_UNEXIST;
    }
    g_stDrvStruct.baChnBeUsed[u32ChnId] = FALSE;

    CamOsMutexUnlock(&g_stDrvStruct.stChnIdMutex);
    CamOsRwsemUpWrite(&g_stDrvStruct.astChnResRWsem[u32ChnId]);

    return 0;
}

static MI_S32 _MI_IPU_IMPL_CheckInvokeParam(MI_IPU_InOutTensorVector_t *pstVector)
{
    MI_U64 u64TaskCnt = 0, u64TensorCnt = 0;
    MI_U32 u32Tensors;
    int    i;

    for (i = 0; i < IPU_BATCH_NUM; i++)
    {
        if (!pstVector->au32BatchGroup[i])
        {
            continue;
        }

        if (pstVector->au32InputTensorCnt[i] > IPU_TENSOR_NUM || pstVector->au32OutputTensorCnt[i] > IPU_TENSOR_NUM)
        {
            return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_PARAM;
        }
        u32Tensors = pstVector->au32InputTensorCnt[i] + pstVector->au32OutputTensorCnt[i];
        if (u32Tensors > IPU_TENSOR_NUM)
        {
            return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_PARAM;
        }
        if (pstVector->au32BatchModeIndex[i] >= IPU_BATCH_NUM)
        {
            return E_IPU_ERR_BATCH_MODE;
        }

        u64TaskCnt += pstVector->au32BatchGroup[i];
        u64TensorCnt += (MI_U64)pstVector->au32BatchGroup[i] * u32Tensors;
    }

    if (u64TaskCnt != pstVector->u32TaskCnt || u64TaskCnt > IPU_TASK_NUM_MAX)
    {
        return E_IPU_ERR_INVALID_BATCH_NUM;
    }

    if (u64TensorCnt != (MI_U64)pstVector->u32TotalInputTensors + pstVector->u32TotalOutputTensors)
    {
        return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_PARAM;
    }

    if (pstVector->s32TaskPrio < TASK_PRIO_MIN || pstVector->s32TaskPrio >= TASK_PRIO_MAX)
    {
        return E_IPU_ERR_INVALID_TASK_PRIORITY;
    }

    return 0;
}

static MI_S32 _MI_IPU_IMPL_CheckBatchType(MI_IPU_InOutTensorVector_t *pstVector)
{
    MI_U32 u32BatchTypes = g_stDrvStruct.pastCHN[pstVector->u32Chn]->stModelInfo.pstDrvSubGraph[pstVector->u32SubGraphId].u32TotalBatchTypes;
    int    i;

    for (i = 0; i < IPU_BATCH_NUM; i++)
    {
        if (pstVector->au32BatchGroup[i] && pstVector->au32BatchModeIndex[i] >= u32BatchTypes)
        {
            CamOsPrintf("Error: channel%u has %u batch types, not type %u\n", pstVector->u32Chn, u32BatchTypes, pstVector->au32BatchModeIndex[i]);
            return E_IPU_ERR_BATCH_MODE;
        }
    }

    return 0;
}

MI_S32 MI_IPU_IMPL_Invoke(MI_IPU_InOutTensorVector_t *pstVector, MI_BOOL bCallByKernel, pid_t tgid)
{
    MI_BOOL                    bVaild;
    MI_S32                     s32Ret;
    MI_U32                     u32TotalSize;
    MI_U32                     u32TotalTensorCount;
    MI_IPU_InOutTensorVector_t stVector;
    MI_IPU_Invoke_t            stInvoke, *pstInvoke;
    MI_IPU_TensorInternal_t    astArrayTensors[IPU_TENSOR_NUM];

    s32Ret = MI_IPU_IMPL_CheckChannel(pstVector->u32Chn);
    if (s32Ret)
    {
        return s32Ret;
    }

    if (_MI_IPU_IMPL_IncreaseInvokeCnt())
    {
        CamOsPrintf("ERR:In suspend status, please check suspend resume flow!\n");
        return E_IPU_ERR_DEV_SHUTDOWN;
    }

    if (!pstVector->u32TaskCnt)
    {
        CamOsPrintf("Error: invalid task count: %u\n", pstVector->u32TaskCnt);
        _MI_IPU_IMPL_DecreaseInvokeCnt();
        return E_IPU_ERR_INVALID_BATCH_NUM;
    }

    s32Ret = _MI_IPU_IMPL_CheckInvokeParam(pstVector);
    if (s32Ret)
    {
        CamOsPrintf("Error: invalid task parameter: %u tasks, %u + %u tensors, priority %d\n", pstVector->u32TaskCnt,
                    pstVector->u32TotalInputTensors, pstVector->u32TotalOutputTensors, pstVector->s32TaskPrio);
        _MI_IPU_IMPL_DecreaseInvokeCnt();
        return s32Ret;
    }

    if (pstVector->u32VariableSize)
    {
        bVaild = g_miSysInternalApis.mi_sys_PhyAddrIsInMmaHeapRange((MI_PHY)pstVector->u32VariableAddr << 4, pstVector->u32VariableSize);
        if (!bVaild)
        {
            CamOsPrintf("Error: invalid variable physical address or size: %llx, %u\n", (MI_PHY)pstVector->u32VariableAddr << 4,
                        pstVector->u32VariableSize);
            _MI_IPU_IMPL_DecreaseInvokeCnt();
            return E_IPU_ERR_INVALID_VARIABLE_BUFFER;
        }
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
            _MI_IPU_IMPL_DecreaseInvokeCnt();
            return E_IPU_ERR_NOMEM;
        }
    }

    stVector            = *pstVector;
    u32TotalTensorCount = stVector.u32TotalInputTensors + stVector.u32TotalOutputTensors;
    u32TotalSize        = u32TotalTensorCount * sizeof(MI_IPU_TensorInternal_t);

    if (pstVector->u32TaskCnt == 1)
    {
        stVector.pstArrayTensors = astArrayTensors;
        if (bCallByKernel)
        {
            CamOsMemcpy(stVector.pstArrayTensors, pstVector->pstArrayTensors, u32TotalSize);
        }
        else
        {
            if (CamOsCopyFromUpperLayer(stVector.pstArrayTensors, pstVector->pstArrayTensors, u32TotalSize))
            {
                CamOsPrintf("Error: fail to copy data from user to kernel\n");
                _MI_IPU_IMPL_DecreaseInvokeCnt();
                return E_IPU_ERR_FAILED;
            }
        }
    }
    else
    {
        stVector.pstArrayTensors = CamOsMemAlloc(u32TotalSize);
        if (!stVector.pstArrayTensors)
        {
            CamOsPrintf("Error: out of memory when allocate tensor array\n");
            s32Ret = E_IPU_ERR_NOMEM;
            goto free_invoke;
        }

        if (bCallByKernel)
        {
            CamOsMemcpy(stVector.pstArrayTensors, pstVector->pstArrayTensors, u32TotalSize);
        }
        else
        {
            if (CamOsCopyFromUpperLayer(stVector.pstArrayTensors, pstVector->pstArrayTensors, u32TotalSize))
            {
                CamOsPrintf("Error: fail to copy data from user to kernel\n");
                s32Ret = E_IPU_ERR_FAILED;
                goto free_tensors;
            }
        }
    }

    CamOsRwsemDownRead(&g_stDrvStruct.astChnResRWsem[pstVector->u32Chn]);
    s32Ret = MI_IPU_IMPL_CheckChannel(pstVector->u32Chn);
    if (!s32Ret && !bCallByKernel)
    {
        s32Ret = _MI_IPU_IMPL_CheckOwner(pstVector->u32Chn, tgid);
    }
    if (!s32Ret && pstVector->u32SubGraphId >= g_stDrvStruct.pastCHN[pstVector->u32Chn]->stModelInfo.u32SubGraphCnt)
    {
        s32Ret = E_IPU_ERR_INVALID_SUBNET_ID;
    }
    if (!s32Ret)
    {
        s32Ret = _MI_IPU_IMPL_CheckBatchType(&stVector);
    }
    if (!s32Ret)
    {
        s32Ret                   = MI_IPU_TASK_PostTask(&stVector, pstInvoke, g_stDrvStruct.pastCHN[pstVector->u32Chn]);
        pstVector->u32ResetIpu   = stVector.u32ResetIpu;
        pstVector->stRuntimeInfo = stVector.stRuntimeInfo;
    }
    CamOsRwsemUpRead(&g_stDrvStruct.astChnResRWsem[pstVector->u32Chn]);

free_tensors:
    if (pstVector->u32TaskCnt > 1)
    {
        CamOsMemRelease(stVector.pstArrayTensors);
    }

free_invoke:
    if (pstVector->u32TaskCnt > 1)
    {
        CamOsMemRelease(pstInvoke);
    }

    _MI_IPU_IMPL_DecreaseInvokeCnt();

    return s32Ret;
}

MI_S32 MI_IPU_IMPL_SetLibVer(MI_IPU_LibVer_t *pstLibVer)
{
    CamOsMemcpy(&g_stDrvStruct.stIpuLibVer, pstLibVer, sizeof(MI_IPU_LibVer_t));

    return 0;
}

MI_S32 MI_IPU_IMPL_CancelInvoke(MI_IPU_CancelInvokeParam_t *pstCancelParam)
{
    MI_S32 s32Ret;

    if (_MI_IPU_IMPL_IncreaseInvokeCnt())
    {
        CamOsPrintf("ERR:In suspend status, please check suspend resume flow!\n");
        return E_IPU_ERR_DEV_SHUTDOWN;
    }

    s32Ret = MI_IPU_TASK_CancelTask(pstCancelParam, IPU_CANCEL_BY_APP);

    _MI_IPU_IMPL_DecreaseInvokeCnt();

    return s32Ret;
}

static MI_S32 _MI_IPU_IMPL_Suspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u32PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                   MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    MI_S32 s32DevId;

    if (!_MI_IPU_IMPL_SuspendCheck())
    {
        CamOsPrintf(KERN_DEBUG "Suspend IPU start\n");

        if (g_stDrvStruct.u32IpuAliveStatus)
        {
            MI_IPU_TASK_RestoreDevPower(IPU_ALL_CORE_MASK, TRUE);

            for (s32DevId = IPU_CORE_NUM - 1; s32DevId >= 0; s32DevId--)
            {
                MI_IPU_TASK_SuspendDev(s32DevId);

                g_stDrvStruct.bIpuCoreInit[s32DevId] = FALSE;
                g_stDrvStruct.stPowerManage.u32Online &= ~(1 << s32DevId);
            }

            g_stDrvStruct.u32ReleaseDla       = 0;
            g_stDrvStruct.bIpuTopInit         = FALSE;
            g_stDrvStruct.bIpuSchedPolicyInit = FALSE;
            g_stDrvStruct.bIpuHwSemInit       = FALSE;
            _MI_IPU_IMPL_DlaPowerOff();
        }

        CamOsPrintf(KERN_DEBUG "Suspend IPU end\n");
    }
    else
    {
        CamOsPrintf("Can not suspend IPU due to existing ipu invoke task running, please check suspend flow!\n");
        return -1;
    }

    return 0;
}

static MI_S32 _MI_IPU_IMPL_Resume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u32PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                  MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    MI_S32 s32DevId;

    if (g_strStatus)
    {
        CamOsPrintf(KERN_DEBUG "Resume IPU start\n");

        if (g_stDrvStruct.u32IpuAliveStatus)
        {
            _MI_IPU_IMPL_DlaPowerOn();

            for (s32DevId = 0; s32DevId < IPU_CORE_NUM; s32DevId++)
            {
                MI_IPU_TASK_ResumeDev(s32DevId);

                g_stDrvStruct.stPowerManage.u32Online |= 1 << s32DevId;
            }

            MI_IPU_TASK_SaveDevPower(IPU_ALL_CORE_MASK, TRUE);
        }

        CamOsPrintf(KERN_DEBUG "Resume IPU end\n");
        g_strStatus = 0;
    }
    else
    {
        CamOsPrintf("IPU was not suspend, no need to resume\n");
    }

    return 0;
}

static int _MI_IPU_IMPL_Register(void)
{
    mi_sys_ModuleDevInfo_t *pstModInfo;

    if (g_stDrvStruct.ipuSysDrvHandle)
    {
        return 0;
    }

    pstModInfo = CamOsMemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
    if (!pstModInfo)
    {
        DBG_ERR(2336, "fail to alloc mem\n");
        return MI_ERR_SYS_NOMEM;
    }

    CamOsMemset(pstModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    pstModInfo->eModuleId                              = E_MI_MODULE_ID_IPU;
    pstModInfo->u8DevId                                = 0;
    pstModInfo->u16DevChnNum                           = MI_IPU_MAX_CHN;
    pstModInfo->u8DevPassNum                           = 1;
    pstModInfo->u8DevInputPortNum                      = 1;
    pstModInfo->u8DevOutputPortNum                     = 1;
    pstModInfo->astDevPassOps[0].OnSuspend             = _MI_IPU_IMPL_Suspend;
    pstModInfo->astDevPassOps[0].OnResume              = _MI_IPU_IMPL_Resume;
    pstModInfo->astDevPassOps[0].u64PmTimeoutLatencyNS = 0;

    g_stDrvStruct.ipuSysDrvHandle =
        g_miSysInternalApis.mi_sys_RegisterDev(pstModInfo, NULL, &g_stDrvStruct.stProcFsCallback, MI_DEVICE_GetSelfDir_ipu());
    if (!g_stDrvStruct.ipuSysDrvHandle)
    {
        CamOsPrintf("mi_ipu: mi_sys_RegisterDev error.\n");
    }
    CamOsMemRelease(pstModInfo);

    return 0;
}

static int _MI_IPU_IMPL_UnRegister(void)
{
    if (g_stDrvStruct.ipuSysDrvHandle)
    {
        g_miSysInternalApis.mi_sys_UnRegisterDev(g_stDrvStruct.ipuSysDrvHandle);
        g_stDrvStruct.ipuSysDrvHandle = NULL;
    }

    return 0;
}

static IPU_FreqTable_t g_stIpuFreqTable[] = {
    {0x3d, 0x70, 0xa3, 0x00, 0x01, 900}, {0x41, 0xd4, 0x1d, 0x00, 0x01, 840}, {0x45, 0x1e, 0xb8, 0x00, 0x01, 800},
    {0x27, 0x7f, 0x44, 0x10, 0x01, 700}, {0x2e, 0x14, 0x7b, 0x10, 0x01, 600}, {0x37, 0x4b, 0xc6, 0x10, 0x01, 500},
    {0x45, 0x1e, 0xb8, 0x10, 0x01, 400}, {0x2e, 0x14, 0x7b, 0x00, 0x07, 300},
};

#define IPU_FREQ_NUM (sizeof(g_stIpuFreqTable) / sizeof(g_stIpuFreqTable[0]))

static void _MI_IPU_IMPL_ParseFreqVolTable(void)
{
    char *pCompatible;
    int   adjustFlag = 1;
    int   i;

    pCompatible = Hal_Ipu_GetOppCompatible(g_stDrvStruct.pChipTopSpace);
    if (!MI_IPU_Parse_Freq_Vol_Table(pCompatible, &g_stDrvStruct.stFreqInfo.ipu_opp_tb,
                                     &g_stDrvStruct.stFreqInfo.ipu_opp_tb_len))
    {
        g_stDrvStruct.stFreqInfo.min_voltage = 0xffffffff;
        g_stDrvStruct.stFreqInfo.max_voltage = 0;
        g_stDrvStruct.stFreqInfo.min_mhz     = 0xffffffff;
        g_stDrvStruct.stFreqInfo.max_mhz     = 0;

        for (i = 0; i < g_stDrvStruct.stFreqInfo.ipu_opp_tb_len; i++)
        {
            if (g_stDrvStruct.stFreqInfo.min_mhz > g_stDrvStruct.stFreqInfo.ipu_opp_tb[i].freq_mhz)
            {
                g_stDrvStruct.stFreqInfo.min_mhz = g_stDrvStruct.stFreqInfo.ipu_opp_tb[i].freq_mhz;
            }
            if (g_stDrvStruct.stFreqInfo.max_mhz < g_stDrvStruct.stFreqInfo.ipu_opp_tb[i].freq_mhz)
            {
                g_stDrvStruct.stFreqInfo.max_mhz = g_stDrvStruct.stFreqInfo.ipu_opp_tb[i].freq_mhz;
            }

            if (g_stDrvStruct.stFreqInfo.min_voltage > g_stDrvStruct.stFreqInfo.ipu_opp_tb[i].voltage_mv)
            {
                g_stDrvStruct.stFreqInfo.min_voltage = g_stDrvStruct.stFreqInfo.ipu_opp_tb[i].voltage_mv;
            }
            if (g_stDrvStruct.stFreqInfo.max_voltage < g_stDrvStruct.stFreqInfo.ipu_opp_tb[i].voltage_mv)
            {
                g_stDrvStruct.stFreqInfo.max_voltage = g_stDrvStruct.stFreqInfo.ipu_opp_tb[i].voltage_mv;
            }

            if (g_stDrvStruct.stFreqInfo.ipu_cur_freq == g_stDrvStruct.stFreqInfo.ipu_opp_tb[i].freq_mhz)
            {
                adjustFlag = 0;
            }
        }

        if (adjustFlag)
        {
            g_stDrvStruct.stFreqInfo.ipu_cur_freq = g_stDrvStruct.stFreqInfo.max_mhz;
        }
        if (g_stDrvStruct.stFreqInfo.max_mhz < g_stDrvStruct.stFreqInfo.ipu_max_safe_freq)
        {
            g_stDrvStruct.stFreqInfo.ipu_max_safe_freq = g_stDrvStruct.stFreqInfo.max_mhz;
        }
    }
}

static int _MI_IPU_IMPL_ScalingFreq(unsigned int freq_mhz, MI_BOOL bForce, MI_BOOL bOnlyStore)
{
    int                  index;
    MI_U32               curVoltage = 0;
    unsigned int         reqVoltage = 0;
    char *               powerName  = IPU_POWER_NAME;
    struct voltage_core *ipuPower;

    if (g_stDrvStruct.stFreqInfo.ipu_opp_tb || g_freqExpe)
    {
        for (index = 0; index < g_stDrvStruct.stFreqInfo.ipu_opp_tb_len; index++)
        {
            if (g_stDrvStruct.stFreqInfo.ipu_opp_tb[index].freq_mhz == freq_mhz)
            {
                reqVoltage = g_stDrvStruct.stFreqInfo.ipu_opp_tb[index].voltage_mv;
                break;
            }
        }

        if (index == g_stDrvStruct.stFreqInfo.ipu_opp_tb_len)
        {
            if (!g_freqExpe)
            {
                CamOsPrintf("do not support scaling to %uMHz\n", freq_mhz);
                return -1;
            }
            else if (freq_mhz < g_stDrvStruct.stFreqInfo.min_mhz)
            {
                reqVoltage = g_stDrvStruct.stFreqInfo.min_voltage;
            }
            else if (freq_mhz > g_stDrvStruct.stFreqInfo.max_mhz)
            {
                reqVoltage = g_stDrvStruct.stFreqInfo.max_voltage;
            }
        }
    }

    for (index = 0; index < IPU_FREQ_NUM; index++)
    {
        if (g_stIpuFreqTable[index].freq_mhz == freq_mhz)
        {
            break;
        }
    }

    if (index == IPU_FREQ_NUM)
    {
        CamOsPrintf("do not support scaling to %uMHz, miss table\n", freq_mhz);
        return -1;
    }

    CamOsTsemDown(&g_stDrvStruct.stFreqInfo.freq_scaling_sem);

    if (!bForce && g_stDrvStruct.stFreqInfo.ipu_cur_freq == freq_mhz)
    {
        goto exit;
    }

    g_stDrvStruct.stFreqInfo.ipu_cur_freq = freq_mhz;

    if (bOnlyStore)
    {
        goto exit;
    }

    if (!reqVoltage)
    {
        if (g_stDrvStruct.pstIpuPllClk)
        {
            drv_clk_set_rate(g_stDrvStruct.pstIpuPllClk, freq_mhz * 1000000);
        }
        else
        {
            Hal_Ipu_ScalingFreq(g_stDrvStruct.pChipTopSpace, &g_stIpuFreqTable[index]);
        }
    }
    else
    {
        ipuPower = drv_voltage_get_core(powerName);
        if (!ipuPower)
        {
            CamOsPrintf("fail to get core 'ipuPower'\n");
            goto exit;
        }

        if (drv_voltage_get(ipuPower, &curVoltage))
        {
            CamOsPrintf("fail to get 'ipuPower' current voltage\n");
            goto exit;
        }

        if (curVoltage < reqVoltage)
        {
            drv_voltage_set(ipuPower, VOLTAGE_DEMANDER_IPUFREQ, reqVoltage);
            CamOsUsDelay(10);
            if (g_stDrvStruct.pstIpuPllClk)
            {
                drv_clk_set_rate(g_stDrvStruct.pstIpuPllClk, freq_mhz * 1000000);
            }
            else
            {
                Hal_Ipu_ScalingFreq(g_stDrvStruct.pChipTopSpace, &g_stIpuFreqTable[index]);
            }
        }
        else
        {
            if (g_stDrvStruct.pstIpuPllClk)
            {
                drv_clk_set_rate(g_stDrvStruct.pstIpuPllClk, freq_mhz * 1000000);
            }
            else
            {
                Hal_Ipu_ScalingFreq(g_stDrvStruct.pChipTopSpace, &g_stIpuFreqTable[index]);
            }
            drv_voltage_set(ipuPower, VOLTAGE_DEMANDER_IPUFREQ, reqVoltage);
        }
    }

exit:
    CamOsTsemUp(&g_stDrvStruct.stFreqInfo.freq_scaling_sem);

    return 0;
}

int MI_IPU_IMPL_ScalingFreq(unsigned int freq_mhz)
{
    if (g_stDrvStruct.u32IpuAliveStatus)
    {
        _MI_IPU_IMPL_ScalingFreq(freq_mhz, FALSE, FALSE);
    }
    else
    {
        _MI_IPU_IMPL_ScalingFreq(freq_mhz, FALSE, TRUE);
    }

    return 0;
}

static void _MI_IPU_IMPL_PllInit(void)
{
    _MI_IPU_IMPL_ScalingFreq(g_stDrvStruct.stFreqInfo.ipu_cur_freq, TRUE, FALSE);

    if (g_stDrvStruct.pstIpuPllClk)
    {
        drv_clk_prepare_enable(g_stDrvStruct.pstIpuPllClk);
    }
    else
    {
        Hal_Ipu_PowerOnPll(g_stDrvStruct.pChipTopSpace);
    }

    CamOsUsSleep(200);
}

static void _MI_IPU_IMPL_SetIpuPowerToMinVoltage(void)
{
    MI_U32               u32MinVol;
    char *               powerName = IPU_POWER_NAME;
    struct voltage_core *ipuPower;

    ipuPower = drv_voltage_get_core(powerName);
    if (ipuPower)
    {
        u32MinVol = drv_voltage_get_min(ipuPower);
        drv_voltage_set(ipuPower, VOLTAGE_DEMANDER_IPUFREQ, u32MinVol);
    }
    else
    {
        CamOsPrintf("fail to get core 'ipuPower'\n");
    }
}

static void _MI_IPU_IMPL_PllDeInit(void)
{
    if (g_stDrvStruct.pstIpuPllClk)
    {
        drv_clk_set_rate(g_stDrvStruct.pstIpuPllClk, 0);
    }

    if (g_stDrvStruct.pstIpuPllClk)
    {
        drv_clk_disable_unprepare(g_stDrvStruct.pstIpuPllClk);
    }
    else
    {
        Hal_Ipu_PowerOffPll(g_stDrvStruct.pChipTopSpace);
    }

    _MI_IPU_IMPL_SetIpuPowerToMinVoltage();
}

static void _MI_IPU_IMPL_UpdateChnTimeConsumeRange(MI_U32 u32Range)
{
    if (g_stDrvStruct.u32ChnTimeConsumeRange != u32Range)
    {
        g_stDrvStruct.u32ChnTimeConsumeRange = u32Range;
    }
}

static int _MI_IPU_IMPL_SerialModeShow(CamProcSeqFile_t *buf)
{
    MI_U32 u32DevId;

    for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
    {
        CamProcSeqPrintf(buf, "device%u %s\n", u32DevId, g_stDrvStruct.u32SerialMode[u32DevId] ? "on" : "off");
    }

    return 0;
}

static int _MI_IPU_IMPL_SerialModeStore(const char *buf, int n)
{
    int      i, index = 0;
    char     cmd[64];
    MI_U32   u32SerialMode = 0, u32UpdateFlag = 0;
    long int coreSelect = -1;

    while (index < n && buf[index])
    {
        for (i = 0; index < n && buf[index] && buf[index] != ' ' && buf[index] != '\n' && i < sizeof(cmd) - 1; index++, i++)
        {
            cmd[i] = buf[index];
        }
        index++;
        cmd[i] = '\0';
        if (cmd[0] == '\0')
        {
            continue;
        }

        if (!CamOsStrncmp(cmd, "on", CamOsStrlen("on")))
        {
            u32SerialMode = 1;
            u32UpdateFlag = 1;
        }
        else if (!CamOsStrncmp(cmd, "off", CamOsStrlen("off")))
        {
            u32SerialMode = 0;
            u32UpdateFlag = 1;
        }
        else if (!CamOsStrncmp(cmd, IPU_LOG_KEY_CORE_SELECT, CamOsStrlen(IPU_LOG_KEY_CORE_SELECT)))
        {
            coreSelect = CamOsStrtol(cmd + CamOsStrlen(IPU_LOG_KEY_CORE_SELECT), NULL, 0);
            if (coreSelect < 0)
            {
                CamOsPrintf("ctrlSize must be a positive number or 0: %s\n", cmd);
                return -EINVAL;
            }
        }
        else
        {
            CamOsPrintf("invaild argument: %s\n", cmd);
            return -EINVAL;
        }
    }

    if (u32UpdateFlag)
    {
        for (i = 0; i < IPU_CORE_NUM; i++)
        {
            if (coreSelect != -1 && coreSelect != i)
            {
                continue;
            }
            g_stDrvStruct.u32SerialMode[i] = u32SerialMode;
            MI_IPU_TASK_UpdateSerialMode(u32SerialMode, i);
        }
    }

    return n;
}

static int _MI_IPU_IMPL_AutoResetShow(CamProcSeqFile_t *buf)
{
    CamProcSeqPrintf(buf, "%s\n", g_stDrvStruct.u32AutoReset ? "on" : "off");

    return 0;
}

static int _MI_IPU_IMPL_AutoResetStore(const char *buf, int n)
{
    if (!CamOsStrncmp(buf, "on", CamOsStrlen("on")))
    {
        g_stDrvStruct.u32AutoReset = 1;
    }
    else if (!CamOsStrncmp(buf, "off", CamOsStrlen("off")))
    {
        g_stDrvStruct.u32AutoReset = 0;
    }
    else
    {
        return -EINVAL;
    }

    return n;
}

static void _MI_IPU_IMPL_IpuLogClear(void)
{
    MI_U32 u32DevId;

    if (g_stDrvStruct.ipu_log_param.u32IpuLogEnable)
    {
        for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
        {
            if (g_stDrvStruct.ipu_log_param.addr_param[u32DevId].addr)
            {
                g_miSysInternalApis.mi_sys_MmaFree((MI_PHY)g_stDrvStruct.ipu_log_param.addr_param[u32DevId].addr << 4);
                g_stDrvStruct.ipu_log_param.addr_param[u32DevId].addr = 0;
                g_stDrvStruct.ipu_log_param.addr_param[u32DevId].size = 0;
            }

            if (g_stDrvStruct.ipu_log_param.corectrl_log_param[u32DevId].addr)
            {
                g_miSysInternalApis.mi_sys_MmaFree((MI_PHY)g_stDrvStruct.ipu_log_param.corectrl_log_param[u32DevId].addr << 4);
                g_stDrvStruct.ipu_log_param.corectrl_log_param[u32DevId].addr = 0;
                g_stDrvStruct.ipu_log_param.corectrl_log_param[u32DevId].size = 0;
            }
        }
        g_stDrvStruct.ipu_log_param.u32IpuLogEnable = 0;
    }
}

static int _MI_IPU_IMPL_IpuLogShow(CamProcSeqFile_t *buf)
{
    int    n = 0;
    MI_U32 u32DevId;
    char   temp[512];

    if (g_stDrvStruct.ipu_log_param.u32IpuLogEnable)
    {
        for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
        {
            n += CamOsSprintf(temp + n,
                              "[ipu%u] ctrl addr=%llx total_size=%u used_size=%u corectrl addr=%llx total_size=%u used_size=%u ctrl=%x "
                              "cctrl=%x\n",
                              u32DevId, (MI_U64)g_stDrvStruct.ipu_log_param.addr_param[u32DevId].addr << 4,
                              g_stDrvStruct.ipu_log_param.addr_param[u32DevId].size << 4,
                              g_stDrvStruct.ipu_log_param.addr_param[u32DevId].used_size,
                              (MI_U64)g_stDrvStruct.ipu_log_param.corectrl_log_param[u32DevId].addr << 4,
                              g_stDrvStruct.ipu_log_param.corectrl_log_param[u32DevId].size << 4,
                              g_stDrvStruct.ipu_log_param.corectrl_log_param[u32DevId].used_size,
                              g_stDrvStruct.ipu_log_param.ipu_ctrl_crc_cfg, g_stDrvStruct.ipu_log_param.ipu_cctrl_crc_cfg);
        }
    }
    else
    {
        CamOsSprintf(temp, "ipu log is off\nusage: ctrl_size=0x800000 core_ctrl_size=0x800000 ctrl=0xffffff corectrl=0x1fff\n");
    }

    CamProcSeqPrintf(buf, "%s", temp);

    return 0;
}

static void _MI_IPU_IMPL_IpuLogUnlock(void)
{
    MI_IPU_TASK_DevInUseUnlock(E_DEV_IN_USE_DEBUG);
    MI_IPU_TASK_DevInUseUnlock(E_DEV_IN_USE_INVOKE);
}

static int _MI_IPU_IMPL_IpuLogLock(MI_U32 u32CoreMask)
{
    ipu_log_param stLogParam;
    MI_U32        u32DevId, u32Try;
    MI_BOOL       bOnline;

    for (u32Try = 0; u32Try < IPU_LOG_LOCK_TRY; u32Try++)
    {
        MI_IPU_TASK_DevInUseLock(E_DEV_IN_USE_INVOKE);
        MI_IPU_TASK_DevInUseLock(E_DEV_IN_USE_DEBUG);
        if (!(IPU_RUN_QUEUE_GetCoreMask(&g_stDrvStruct.st_task_rq) & u32CoreMask))
        {
            break;
        }
        _MI_IPU_IMPL_IpuLogUnlock();
        CamOsMsSleep(IPU_LOG_LOCK_WAIT);
    }
    if (u32Try == IPU_LOG_LOCK_TRY)
    {
        return -EBUSY;
    }

    stLogParam = g_stDrvStruct.ipu_log_param;
    for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
    {
        if (u32CoreMask & (1 << u32DevId))
        {
            stLogParam.addr_param[u32DevId].size        = 0;
            stLogParam.corectrl_log_param[u32DevId].size = 0;
        }
    }
    MI_IPU_TASK_UpdateIpuLogParam(&stLogParam);
    CamOsMemoryBarrier();

    if ((u32CoreMask & (1 << MI_IPU_TASK_GetDevId4Pipeline())) && CamOsAtomicRead(&g_stAiispChnCnt)
        && g_stDrvStruct.ipu_log_param.addr_param[MI_IPU_TASK_GetDevId4Pipeline()].size)
    {
        MI_IPU_TASK_UpdateIpuLogParam(&g_stDrvStruct.ipu_log_param);
        _MI_IPU_IMPL_IpuLogUnlock();
        return -EBUSY;
    }

    stLogParam = g_stDrvStruct.ipu_log_param;
    for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
    {
        if ((u32CoreMask & (1 << u32DevId)) && g_pastLfwDev[u32DevId] && stLogParam.addr_param[u32DevId].size)
        {
            bOnline = (g_stDrvStruct.stPowerManage.u32Online & (1 << u32DevId)) != 0;
            MI_IPU_TASK_RestoreDevPower(1 << u32DevId, FALSE);
            Hal_Ipu_LogStop(u32DevId, IPU_SINGLECORE_MODE, &stLogParam);
            if (!bOnline)
            {
                MI_IPU_TASK_SaveDevPower(1 << u32DevId, FALSE);
            }
        }
    }

    return 0;
}

static int _MI_IPU_IMPL_IpuLogStore(const char *buf, int n)
{
    int      i, index = 0, update = 0, ctrlCfgFlag = 0, coreCtrlCfgFlag = 0, locked = 0, ret = 0;
    long int ctrlSize = -1, coreCtrlSize = -1, ctrl = 0, corectrl = 0, coreSelect = -1;
    char     cmd[64];
    MI_PHY   u64MiuAddr;

    while (index < n && buf[index])
    {
        for (i = 0; index < n && buf[index] && buf[index] != ' ' && buf[index] != '\n' && i < sizeof(cmd) - 1; index++, i++)
        {
            cmd[i] = buf[index];
        }
        index++;
        cmd[i] = '\0';
        if (cmd[0] == '\0')
        {
            continue;
        }

        if (!CamOsStrncmp(cmd, IPU_LOG_KEY_CTRL_SIZE, CamOsStrlen(IPU_LOG_KEY_CTRL_SIZE)))
        {
            ctrlSize = CamOsStrtol(cmd + CamOsStrlen(IPU_LOG_KEY_CTRL_SIZE), NULL, 0);
            if (ctrlSize < 0)
            {
                CamOsPrintf("ctrlSize must be a positive number or 0: %s\n", cmd);
                return -EINVAL;
            }
        }
        else if (!CamOsStrncmp(cmd, IPU_LOG_KEY_CORECTRL_SIZE, CamOsStrlen(IPU_LOG_KEY_CORECTRL_SIZE)))
        {
            coreCtrlSize = CamOsStrtol(cmd + CamOsStrlen(IPU_LOG_KEY_CORECTRL_SIZE), NULL, 0);
            if (coreCtrlSize < 0)
            {
                CamOsPrintf("coreCtrlSize must be a positive number or 0: %s\n", cmd);
                return -EINVAL;
            }
        }
        else if (!CamOsStrncmp(cmd, IPU_LOG_KEY_CTRL, CamOsStrlen(IPU_LOG_KEY_CTRL)))
        {
            ctrl = CamOsStrtol(cmd + CamOsStrlen(IPU_LOG_KEY_CTRL), NULL, 0);
            if (ctrl < 0)
            {
                CamOsPrintf("invalid argument: %s\n", cmd);
                return -EINVAL;
            }
            ctrlCfgFlag = 1;
        }
        else if (!CamOsStrncmp(cmd, IPU_LOG_KEY_CORECTRL, CamOsStrlen(IPU_LOG_KEY_CORECTRL)))
        {
            corectrl = CamOsStrtol(cmd + CamOsStrlen(IPU_LOG_KEY_CORECTRL), NULL, 0);
            if (corectrl < 0)
            {
                CamOsPrintf("invalid argument: %s\n", cmd);
                return -EINVAL;
            }
            coreCtrlCfgFlag = 1;
        }
        else if (!CamOsStrncmp(cmd, IPU_LOG_KEY_CORE_SELECT, CamOsStrlen(IPU_LOG_KEY_CORE_SELECT)))
        {
            coreSelect = CamOsStrtol(cmd + CamOsStrlen(IPU_LOG_KEY_CORE_SELECT), NULL, 0);
            if (coreSelect < 0)
            {
                CamOsPrintf("invalid argument: %s\n", cmd);
                return -EINVAL;
            }
        }
        else
        {
            CamOsPrintf("invaild argument: %s\n", cmd);
        }
    }

    if (ctrlSize != -1 || coreCtrlSize != -1)
    {
        ret = _MI_IPU_IMPL_IpuLogLock(coreSelect == -1 ? IPU_ALL_CORE_MASK : coreSelect < IPU_CORE_NUM ? 1 << coreSelect : 0);
        if (ret)
        {
            CamOsPrintf("ipu log buffer is in use\n");
            return ret;
        }
        locked = 1;
    }

    if (ctrlSize != -1)
    {
        for (i = 0; i < IPU_CORE_NUM; i++)
        {
            if ((coreSelect == -1 || coreSelect == i) && ctrlSize >> 4 != g_stDrvStruct.ipu_log_param.addr_param[i].size)
            {
                if (g_stDrvStruct.ipu_log_param.addr_param[i].addr)
                {
                    g_miSysInternalApis.mi_sys_MmaFree((MI_PHY)g_stDrvStruct.ipu_log_param.addr_param[i].addr << 4);
                    g_stDrvStruct.ipu_log_param.addr_param[i].addr = 0;
                    g_stDrvStruct.ipu_log_param.addr_param[i].size = 0;
                }
            }
        }

        if (ctrlSize)
        {
            for (i = 0; i < IPU_CORE_NUM; i++)
            {
                if ((coreSelect == -1 || coreSelect == i) && ctrlSize >> 4 != g_stDrvStruct.ipu_log_param.addr_param[i].size)
                {
                    CamOsSprintf(cmd, "ipu_log_%d", i);
                    if (g_miSysInternalApis.mi_sys_MmaAlloc(NULL, cmd, ctrlSize, &u64MiuAddr))
                    {
                        if (coreSelect == -1 && i)
                        {
                            g_miSysInternalApis.mi_sys_MmaFree((MI_PHY)g_stDrvStruct.ipu_log_param.addr_param[0].addr << 4);
                            g_stDrvStruct.ipu_log_param.addr_param[0].addr = 0;
                            g_stDrvStruct.ipu_log_param.addr_param[0].size = 0;
                        }
                        CamOsPrintf("fail to allocate memory for %s, size=%lu\n", cmd, ctrlSize);
                        ret = -ENOMEM;
                        goto update_param;
                    }
                    g_stDrvStruct.ipu_log_param.addr_param[i].addr = u64MiuAddr >> 4;
                    g_stDrvStruct.ipu_log_param.addr_param[i].size = ctrlSize >> 4;
                }
            }
        }
        update = 1;
    }

    if (coreCtrlSize != -1)
    {
        for (i = 0; i < IPU_CORE_NUM; i++)
        {
            if ((coreSelect == -1 || coreSelect == i) && coreCtrlSize >> 4 != g_stDrvStruct.ipu_log_param.corectrl_log_param[i].size)
            {
                if (g_stDrvStruct.ipu_log_param.corectrl_log_param[i].addr)
                {
                    g_miSysInternalApis.mi_sys_MmaFree((MI_PHY)g_stDrvStruct.ipu_log_param.corectrl_log_param[i].addr << 4);
                    g_stDrvStruct.ipu_log_param.corectrl_log_param[i].addr = 0;
                    g_stDrvStruct.ipu_log_param.corectrl_log_param[i].size = 0;
                }
            }
        }

        if (coreCtrlSize)
        {
            for (i = 0; i < IPU_CORE_NUM; i++)
            {
                if ((coreSelect == -1 || coreSelect == i) && coreCtrlSize >> 4 != g_stDrvStruct.ipu_log_param.corectrl_log_param[i].size)
                {
                    CamOsSprintf(cmd, "ipu_corectrl_log_%d", i);
                    if (g_miSysInternalApis.mi_sys_MmaAlloc(NULL, cmd, coreCtrlSize, &u64MiuAddr))
                    {
                        if (coreSelect == -1 && i)
                        {
                            g_miSysInternalApis.mi_sys_MmaFree((MI_PHY)g_stDrvStruct.ipu_log_param.corectrl_log_param[0].addr << 4);
                            g_stDrvStruct.ipu_log_param.corectrl_log_param[0].addr = 0;
                            g_stDrvStruct.ipu_log_param.corectrl_log_param[0].size = 0;
                        }
                        CamOsPrintf("fail to allocate memory for %s, size=%lu\n", cmd, coreCtrlSize);
                        ret = -ENOMEM;
                        goto update_param;
                    }
                    g_stDrvStruct.ipu_log_param.corectrl_log_param[i].addr = u64MiuAddr >> 4;
                    g_stDrvStruct.ipu_log_param.corectrl_log_param[i].size = coreCtrlSize >> 4;
                }
            }
        }
        update = 1;
    }

update_param:
    if (update || ret)
    {
        g_stDrvStruct.ipu_log_param.u32IpuLogEnable = 0;
        for (i = 0; i < IPU_CORE_NUM; i++)
        {
            if (g_stDrvStruct.ipu_log_param.addr_param[i].size || g_stDrvStruct.ipu_log_param.corectrl_log_param[i].size)
            {
                g_stDrvStruct.ipu_log_param.u32IpuLogEnable = 1;
            }
        }
    }

    if (ctrlCfgFlag && !ret)
    {
        g_stDrvStruct.ipu_log_param.ipu_ctrl_crc_cfg = ctrl;
        update                                       = 1;
    }

    if (coreCtrlCfgFlag && !ret)
    {
        g_stDrvStruct.ipu_log_param.ipu_cctrl_crc_cfg = corectrl;
        update                                        = 1;
    }

    if (update || ret)
    {
        MI_IPU_TASK_UpdateIpuLogParam(&g_stDrvStruct.ipu_log_param);
    }

    if (locked)
    {
        _MI_IPU_IMPL_IpuLogUnlock();
    }

    return ret ? ret : n;
}

static int _MI_IPU_IMPL_IpuStatusShow(CamProcSeqFile_t *buf)
{
    MI_U32 u32DevId, n = 0;
    MI_U64 au64IpuUtil[IPU_CORE_NUM];
    char   temp[256];

    for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
    {
        au64IpuUtil[u32DevId] = MI_IPU_TASK_GetUtil(u32DevId);
    }

    for (u32DevId = 0; u32DevId < IPU_CORE_NUM - 1; u32DevId++)
    {
        n += CamOsSprintf(temp + n, "%llu ", au64IpuUtil[u32DevId]);
    }
    CamOsSprintf(temp + n, "%llu", au64IpuUtil[u32DevId]);

    CamProcSeqPrintf(buf, "%s\n", temp);

    return 0;
}

static int _MI_IPU_IMPL_FreqShow(CamProcSeqFile_t *buf)
{
    int  n = 0, m, ret;
    char temp[512];

    ret = CamOsSprintf(temp + n, "current ipu clock frequency: %uMHz\navailable frequency:\n", g_stDrvStruct.stFreqInfo.ipu_cur_freq);
    n += ret;

    if (!g_stDrvStruct.stFreqInfo.ipu_opp_tb)
    {
        for (m = 0; m < IPU_FREQ_NUM; m++)
        {
            if (g_stIpuFreqTable[m].freq_mhz <= g_stDrvStruct.stFreqInfo.ipu_max_safe_freq || g_freqExpe)
            {
                ret = CamOsSprintf(temp + n, "%uMHz\n", g_stIpuFreqTable[m].freq_mhz);
                n += ret;
            }
        }
    }
    else
    {
        for (m = 0; m < g_stDrvStruct.stFreqInfo.ipu_opp_tb_len; m++)
        {
            ret = CamOsSprintf(temp + n, "%uMHz\n", g_stDrvStruct.stFreqInfo.ipu_opp_tb[m].freq_mhz);
            n += ret;
        }
    }

    CamProcSeqPrintf(buf, "%s", temp);

    return 0;
}

static int _MI_IPU_IMPL_FreqStore(const char *buf, int n)
{
    unsigned long freqMhz;

    freqMhz = CamOsStrtoul(buf, NULL, 0);
    if (!freqMhz)
    {
        return -EINVAL;
    }

    MI_IPU_TASK_DevInUseLock(E_DEV_IN_USE_DEBUG);
    if (g_stDrvStruct.u32IpuAliveStatus)
    {
        if (_MI_IPU_IMPL_ScalingFreq(freqMhz, FALSE, FALSE))
        {
            MI_IPU_TASK_DevInUseUnlock(E_DEV_IN_USE_DEBUG);
            return -EINVAL;
        }
    }
    else
    {
        if (_MI_IPU_IMPL_ScalingFreq(freqMhz, FALSE, TRUE))
        {
            MI_IPU_TASK_DevInUseUnlock(E_DEV_IN_USE_DEBUG);
            return -EINVAL;
        }
    }
    MI_IPU_TASK_DevInUseUnlock(E_DEV_IN_USE_DEBUG);

    return n;
}

static int _MI_IPU_IMPL_VersionShow(CamProcSeqFile_t *buf)
{
    int  n = 0, ret;
    char temp[256];

    if (g_stDrvStruct.stIpuLibVer.lib_ver[0])
    {
        ret = CamOsSprintf(temp + n, "lib version: %s\n", g_stDrvStruct.stIpuLibVer.lib_ver);
        n += ret;
    }

    ret = CamOsSprintf(temp + n, "driver version: %s\n", IPU_DRV_VERSION);
    n += ret;

    if (g_stDrvStruct.lfw_ver[0])
    {
        CamOsSprintf(temp + n, "firmware version: %s\n", g_stDrvStruct.lfw_ver);
    }

    CamProcSeqPrintf(buf, "%s", temp);

    return 0;
}

static int _MI_IPU_IMPL_DebugShow(CamProcSeqFile_t *buf)
{
    CamProcSeqPrintf(buf, "%s\n", g_stDrvStruct.u32Debug ? "on" : "off");

    return 0;
}

static int _MI_IPU_IMPL_DebugStore(const char *buf, int n)
{
    if (!CamOsStrncmp(buf, "on", CamOsStrlen("on")))
    {
        g_stDrvStruct.u32Debug = 1;
    }
    else if (!CamOsStrncmp(buf, "off", CamOsStrlen("off")))
    {
        g_stDrvStruct.u32Debug = 0;
    }
    else
    {
        return -EINVAL;
    }

    return n;
}

static int _MI_IPU_IMPL_TimeStatShow(CamProcSeqFile_t *buf)
{
    int                       chn;
    MI_IPU_CHN_TimeConsume_t *pstTimeConsume;

    if (g_perfMonitor)
    {
        CamOsTsemDown(&g_stDrvStruct.stChnTsem);

        CamProcSeqPrintf(buf, "you can \"echo interval > /sys/dla/time_stat\" to modify statistic interval, default is 1000, unit is "
                              "millisecond\nEach channel time statistic(us):\n");

        for (chn = 0; chn < MI_IPU_MAX_CHN; chn++)
        {
            if (g_stDrvStruct.pastCHN[chn])
            {
                pstTimeConsume = &g_stDrvStruct.pastCHN[chn]->stTimeConsume;
                CamProcSeqPrintf(buf, "[channel%d] avg:%llu min: %llu max: %llu\n", chn, pstTimeConsume->u64Avg, pstTimeConsume->u64Min,
                                 pstTimeConsume->u64Max);
            }
        }

        CamOsTsemUp(&g_stDrvStruct.stChnTsem);
    }
    else
    {
        CamProcSeqPrintf(buf, "time stat function is off, please add g_perfMonitor=1 to mi_ipu driver parameter to open this function\n");
    }

    return 0;
}

static int _MI_IPU_IMPL_TimeStatStore(const char *buf, int n)
{
    unsigned long interval;

    if (g_perfMonitor)
    {
        interval = CamOsStrtoul(buf, NULL, 0);
        if (!interval)
        {
            return -EINVAL;
        }
        _MI_IPU_IMPL_UpdateChnTimeConsumeRange(interval);
    }

    return n;
}

static int _MI_IPU_IMPL_MonitorBusClkShow(CamProcSeqFile_t *buf)
{
    CamProcSeqPrintf(buf, "%s\n", g_stDrvStruct.u32MonitorBusClkEn ? "on" : "off");

    return 0;
}

static int _MI_IPU_IMPL_MonitorBusClkStore(const char *buf, int n)
{
    if (!CamOsStrncmp(buf, "on", CamOsStrlen("on")))
    {
        g_stDrvStruct.u32MonitorBusClkEn = 1;
    }
    else if (!CamOsStrncmp(buf, "off", CamOsStrlen("off")))
    {
        g_stDrvStruct.u32MonitorBusClkEn = 0;
    }
    else
    {
        return -EINVAL;
    }

    return n;
}

static int _MI_IPU_IMPL_PerfTimeoutShow(CamProcSeqFile_t *buf)
{
    CamProcSeqPrintf(buf, "%d\n", g_stDrvStruct.s32PerfTimeout);

    return 0;
}

static int _MI_IPU_IMPL_PerfTimeoutStore(const char *buf, int n)
{
    long int timeout;

    timeout = CamOsStrtol(buf, NULL, 0);
    if (timeout == 0 || timeout < -1)
    {
        return -EINVAL;
    }
    g_stDrvStruct.s32PerfTimeout = timeout;

    return n;
}

static int _MI_IPU_IMPL_EngineTimeoutShow(CamProcSeqFile_t *buf)
{
    CamProcSeqPrintf(buf, "%d\n", g_stDrvStruct.s32EngineTimeout);

    return 0;
}

static int _MI_IPU_IMPL_EngineTimeoutStore(const char *buf, int n)
{
    long int timeout;

    timeout = CamOsStrtol(buf, NULL, 0);
    if (timeout == 0 || timeout < -1)
    {
        return -EINVAL;
    }
    g_stDrvStruct.s32EngineTimeout = timeout;

    return n;
}

void MI_IPU_IMPL_GetPerfEngineTimeoutCnt(MI_U32 *pPerfCnt, MI_U32 *pEngineCnt)
{
    if (g_stDrvStruct.s32PerfTimeout == -1)
    {
        *pPerfCnt = 0;
    }
    else
    {
        *pPerfCnt = g_stDrvStruct.s32PerfTimeout * g_stDrvStruct.stFreqInfo.ipu_cur_freq;
    }

    if (g_stDrvStruct.s32EngineTimeout == -1)
    {
        *pEngineCnt = 0;
    }
    else
    {
        *pEngineCnt = g_stDrvStruct.s32EngineTimeout * g_stDrvStruct.stFreqInfo.ipu_cur_freq;
    }
}

static MI_IPU_Task_t *_MI_IPU_IMPL_TrackFind(pid_t tgid)
{
    MI_IPU_Task_t *task;

    CAM_OS_LIST_FOR_EACH_ENTRY(task, &g_stDrvStruct.stDeviceThread.stThreadListHead, entry)
    {
        if (task->tgid == tgid)
        {
            return task;
        }
    }

    return NULL;
}

static MI_S32 _MI_IPU_IMPL_TrackGetCHN(MI_IPU_CHN channel, pid_t tgid)
{
    MI_IPU_Task_t *    task;
    MI_IPU_CHN_List_t *chnList;

    chnList = CamOsMemAlloc(sizeof(MI_IPU_CHN_List_t));
    if (!chnList)
    {
        CamOsPrintf("no enough memory to allocate channel_list\n");
        return E_IPU_ERR_NOMEM;
    }
    chnList->channel = channel;

    CamOsMutexLock(&g_stDrvStruct.stDeviceThread.stThreadMutex);
    task = _MI_IPU_IMPL_TrackFind(tgid);
    if (task)
    {
        CAM_OS_LIST_ADD_TAIL(&chnList->entry, &task->chn_list_head);
    }
    CamOsMutexUnlock(&g_stDrvStruct.stDeviceThread.stThreadMutex);

    if (!task)
    {
        CamOsMemRelease(chnList);
        CamOsPrintf("no find matched task_list when get channel, pid=%d\n", tgid);
        return E_IPU_ERR_INVALID_CHNID;
    }

    return 0;
}

static MI_S32 _MI_IPU_IMPL_TrackPutCHN(MI_IPU_CHN channel, pid_t tgid)
{
    MI_IPU_Task_t *    task;
    MI_IPU_CHN_List_t *chnList;

    CamOsMutexLock(&g_stDrvStruct.stDeviceThread.stThreadMutex);
    task = _MI_IPU_IMPL_TrackFind(tgid);
    if (!task)
    {
        CamOsMutexUnlock(&g_stDrvStruct.stDeviceThread.stThreadMutex);
        CamOsPrintf("no find matched task_list when put channel, pid=%d\n", tgid);
        return E_IPU_ERR_INVALID_CHNID;
    }

    CAM_OS_LIST_FOR_EACH_ENTRY(chnList, &task->chn_list_head, entry)
    {
        if (chnList->channel == channel)
        {
            CAM_OS_LIST_DEL(&chnList->entry);
            CamOsMutexUnlock(&g_stDrvStruct.stDeviceThread.stThreadMutex);
            CamOsMemRelease(chnList);
            return 0;
        }
    }
    CamOsMutexUnlock(&g_stDrvStruct.stDeviceThread.stThreadMutex);

    CamOsPrintf("no find matched chn_list in task(%d) list\n", tgid);

    return E_IPU_ERR_INVALID_CHNID;
}

MI_S32 MI_IPU_IMPL_TrackThreadInit(pid_t tgid)
{
    MI_S32         s32Ret = 0;
    MI_IPU_Task_t *task;

    CamOsMutexLock(&g_stDrvStruct.stDeviceThread.stThreadMutex);
    if (!g_stDrvStruct.stDeviceThread.s32Threads)
    {
        _MI_IPU_IMPL_Register();
    }
    g_stDrvStruct.stDeviceThread.s32Threads++;

    task = _MI_IPU_IMPL_TrackFind(tgid);
    if (!task)
    {
        task = CamOsMemCalloc(1, sizeof(MI_IPU_Task_t));
        if (task)
        {
            task->tgid = tgid;
            CAM_OS_INIT_LIST_HEAD(&task->chn_list_head);
            CAM_OS_LIST_ADD_TAIL(&task->entry, &g_stDrvStruct.stDeviceThread.stThreadListHead);
        }
    }

    if (task)
    {
        task->u32OpenCnt++;
    }
    else
    {
        CamOsPrintf("no enough memory to allocate track_task\n");
        s32Ret = E_IPU_ERR_NOMEM;
    }
    CamOsMutexUnlock(&g_stDrvStruct.stDeviceThread.stThreadMutex);

    return s32Ret;
}

MI_S32 MI_IPU_IMPL_TrackThreadExit(pid_t tgid)
{
    MI_IPU_Task_t *    task;
    MI_IPU_CHN_List_t *chnList, *tmp;

    CamOsMutexLock(&g_stDrvStruct.stDeviceThread.stThreadMutex);
    task = _MI_IPU_IMPL_TrackFind(tgid);
    if (task && --task->u32OpenCnt)
    {
        g_stDrvStruct.stDeviceThread.s32Threads--;
        CamOsMutexUnlock(&g_stDrvStruct.stDeviceThread.stThreadMutex);
        return 0;
    }
    if (task)
    {
        CAM_OS_LIST_DEL(&task->entry);
    }
    CamOsMutexUnlock(&g_stDrvStruct.stDeviceThread.stThreadMutex);

    MI_IPU_TASK_TrackSuspendQueueProcess(tgid);

    if (task)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(chnList, tmp, &task->chn_list_head, entry)
        {
            CamOsPrintf("collect channel%u's resource\n", chnList->channel);
            _MI_IPU_IMPL_ThreadDestroyCHN(chnList->channel);
            CAM_OS_LIST_DEL(&chnList->entry);
            CamOsMemRelease(chnList);
        }

        if (g_stDrvStruct.stDeviceLock.pid != tgid)
        {
            MI_IPU_IMPL_DeviceLock(tgid);
        }
        _MI_IPU_IMPL_ThreadDestroyDevice(task);
        MI_IPU_IMPL_DeviceUnlock();

        CamOsMemRelease(task);
    }

    CamOsMutexLock(&g_stDrvStruct.stDeviceThread.stThreadMutex);
    g_stDrvStruct.stDeviceThread.s32Threads--;
    if (!g_stDrvStruct.stDeviceThread.s32Threads)
    {
        _MI_IPU_IMPL_UnRegister();
    }
    if (g_stDrvStruct.stDeviceLock.pid == tgid)
    {
        MI_IPU_IMPL_DeviceUnlock();
    }
    CamOsMutexUnlock(&g_stDrvStruct.stDeviceThread.stThreadMutex);

    return 0;
}

void MI_IPU_IMPL_CmdqLockIpu(MI_U32 u32DevId)
{
    if (g_preemptASAI)
    {
        Hal_Ipu_ForceOneshotDlaIrq2Cpu(u32DevId, 2, 2);
        Hal_Ipu_CmdqWaitEvent(u32DevId);
    }
}

static MI_S32 _MI_IPU_IMPL_CheckRingParaForInvoke(MI_U32 u32ChnId, MI_IPU_AiIspRingParam_t *pstRingParam)
{
    MI_S32                  i;
    MI_IPU_Drv_CHN_t *      pstCHN;
    MI_IPU_AiIspRingDesc_t *pstRingDesc;

    if (!pstRingParam)
    {
        CamOsPrintf("Aiisp ring para is NULL\n");
        return -1;
    }

    if (MI_IPU_IMPL_CheckChannel(u32ChnId))
    {
        CamOsPrintf("Channel id%u is invalid\n", u32ChnId);
        return -1;
    }
    pstCHN      = g_stDrvStruct.pastCHN[u32ChnId];
    pstRingDesc = &pstCHN->stRingDesc;

    for (i = 0; i < E_IPU_RINGCHN_NUM; i++)
    {
        if (pstRingParam->abValid[i]
            && (!pstRingDesc->abValid[i] || pstRingDesc->u32RingBufSize[i] > pstRingParam->astRingChnParam[i].u32RingBufferSize
                || pstRingParam->astRingChnParam[i].u32RingBufferStartIdx >= pstRingParam->astRingChnParam[i].u32RingBufferSize))
        {
            CamOsPrintf("Ring channel%d para is wrong:valid %d, size %u, start idx %u\n", i, pstRingDesc->abValid[i],
                        pstRingParam->astRingChnParam[i].u32RingBufferSize, pstRingParam->astRingChnParam[i].u32RingBufferStartIdx);
            return -1;
        }
    }

    if (pstRingParam->abValid[E_IPU_RINGCHN_TX0]
        && (pstRingParam->astRingChnParam[E_IPU_RINGCHN_TX0].u32LineSize != IPU_ALIGN_16(pstCHN->au32Width[E_IPU_RINGCHN_TX0])
            || pstCHN->au32Height[E_IPU_RINGCHN_TX0] != pstRingParam->astRingChnParam[E_IPU_RINGCHN_TX0].u32LineNumber))
    {
        CamOsPrintf("TX0 para is wrong:line size %u, line num %u\n", pstRingParam->astRingChnParam[E_IPU_RINGCHN_TX0].u32LineSize,
                    pstRingParam->astRingChnParam[E_IPU_RINGCHN_TX0].u32LineNumber);
        return -1;
    }

    return 0;
}

static MI_S32 _MI_IPU_IMPL_InputPrefetchConfig(MI_U32 u32DevId, SGS_ASAIInTensorExtraInfo_t *pstInExtraInfo,
                                               MI_IPU_DrvModelInfoExt_t *pstModelInfoExt, IPU_Task_t *pstTask)
{
    MI_S32                       i;
    SGS_PrefetchInfo_t           stPrefetchInfo0;
    SGS_PrefetchInfo_t *         pstPrefetch;
    SGS_ASAIInTensorExtraInfo_t *pstInExtraInfo0 = pstInExtraInfo;
    MI_S32                       s32PrefetchCh;
    MI_U32                       u32Tmp;
    MI_U32                       u32PefetchTrigger = 0;
    MI_U64                       u64EmiAddr;
    MI_U32                       u32ImiBaseAddr = 0;

    for (i = 0; i < pstModelInfoExt->u32InputTensorCount; i++)
    {
        if (pstModelInfoExt->bFirstFrame == TRUE && pstModelInfoExt->s32PrevTensorIndex == i)
        {
            CamOsMemcpy(&stPrefetchInfo0, pstModelInfoExt->u32Direct ? &pstInExtraInfo0->stEvenFrameInfo : &pstInExtraInfo0->stOddFrameInfo,
                        sizeof(SGS_PrefetchInfo_t));
            pstPrefetch                     = pstModelInfoExt->u32Direct ? &pstInExtraInfo->stEvenFrameInfo : &pstInExtraInfo->stOddFrameInfo;
            stPrefetchInfo0.u32ImiStartAddr = pstPrefetch->u32ImiStartAddr;
            pstPrefetch                     = &stPrefetchInfo0;
        }
        else
        {
            pstPrefetch = pstModelInfoExt->u32Direct ? &pstInExtraInfo->stEvenFrameInfo : &pstInExtraInfo->stOddFrameInfo;
        }
        s32PrefetchCh = pstInExtraInfo->stTensorDescInfo.s32ChannelId;
        pstInExtraInfo++;

        if (s32PrefetchCh >= 0)
        {
            u64EmiAddr = (MI_U64)pstTask->stInOutTensor.astArrayTensors[i].u32PhyTensorAddr << 4;
            u32Tmp     = Hal_Ipu_DmaPrefetchConfig(u32DevId, s32PrefetchCh, u64EmiAddr, pstPrefetch, u32ImiBaseAddr);
            u32PefetchTrigger |= u32Tmp << s32PrefetchCh;
        }
    }

    if (u32PefetchTrigger)
    {
        Hal_Ipu_DmaPrefetchTrigger(u32DevId, u32PefetchTrigger);
    }

    return 0;
}

static MI_S32 _MI_IPU_IMPL_PrefetchStrideRecalc(SGS_PrefetchV2Info_t *pstPrefetchV2Info, MI_U32 u32LineSize, MI_U32 u32LineSizeAlign)
{
    MI_S32 s32LineSizeDiff;

    if (u32LineSizeAlign < u32LineSize)
    {
        CamOsPrintf("Wrong line size %u %u for calc prefetch stride\n", u32LineSizeAlign, u32LineSize);
        return -1;
    }

    s32LineSizeDiff = u32LineSizeAlign - u32LineSize;

    pstPrefetchV2Info->s32EmiStride0 += s32LineSizeDiff;
    pstPrefetchV2Info->s32EmiStride1_0 -= pstPrefetchV2Info->u32EmiLength1_0 * s32LineSizeDiff;
    pstPrefetchV2Info->s32EmiStride1_1 -= pstPrefetchV2Info->u32EmiLength1_0 * s32LineSizeDiff;
    pstPrefetchV2Info->s32EmiStride1_2 -= pstPrefetchV2Info->u32EmiLength1_0 * s32LineSizeDiff;
    pstPrefetchV2Info->s32EmiStride1Off_h1_h0 -= (pstPrefetchV2Info->u32EmiLength1_1 - pstPrefetchV2Info->u32EmiLength1_0) * s32LineSizeDiff;
    pstPrefetchV2Info->s32EmiStride1Off_h2_h0 -= (pstPrefetchV2Info->u32EmiLength1_2 - pstPrefetchV2Info->u32EmiLength1_0) * s32LineSizeDiff;
    pstPrefetchV2Info->s32EmiStride2_0 -= (pstPrefetchV2Info->u32Ov_0 - 1) * s32LineSizeDiff;
    pstPrefetchV2Info->s32EmiStride2_1 -= (pstPrefetchV2Info->u32Ov_1T - 1) * s32LineSizeDiff;
    pstPrefetchV2Info->s32EmiStride2_2 -= (pstPrefetchV2Info->u32Ov_1B - 1) * s32LineSizeDiff;

    return 0;
}

static MI_S32 _MI_IPU_IMPL_InputPrefetchConfigV2(MI_U32 u32DevId, MI_BOOL bRingMode, MI_IPU_AiIspRingParam_t *pstRingParam,
                                                 SGS_ASAIInTensorExtraInfoV2_t *pstMultiGraphInExtraInfo,
                                                 MI_IPU_DrvModelInfoExt_t *pstModelInfoExt, IPU_Task_t *pstTask)
{
    MI_S32                i;
    SGS_PrefetchV2Info_t  stPrefetchV2Info0;
    SGS_PrefetchV2Info_t *pstPrefetch = &stPrefetchV2Info0;
    MI_S32                s32PrefetchCh;
    MI_U32                u32Tmp;
    MI_U32                u32PefetchTrigger = 0;
    MI_U64                u64EmiAddr;
    MI_U32                u32ImiBaseAddr = 0;

    for (i = 0; i < pstModelInfoExt->u32InputTensorCount; i++)
    {
        CamOsMemcpy(pstPrefetch,
                    pstModelInfoExt->u32Direct ? &pstMultiGraphInExtraInfo->stEvenFrameInfo : &pstMultiGraphInExtraInfo->stOddFrameInfo,
                    sizeof(SGS_PrefetchV2Info_t));
        s32PrefetchCh = pstMultiGraphInExtraInfo->stTensorDescInfo.s32ChannelId;

        if (bRingMode)
        {
            if (s32PrefetchCh == 0 && pstRingParam->astRingChnParam[E_IPU_RINGCHN_RX0].u32RingBufferSize)
            {
                pstPrefetch->u32RingMode    = 1;
                pstPrefetch->u32IspPipeMode = 1;
                pstPrefetch->u32RingBufSize = pstRingParam->astRingChnParam[E_IPU_RINGCHN_RX0].u32RingBufferSize << 4;
                pstPrefetch->u64EmiStartAddr += pstRingParam->astRingChnParam[E_IPU_RINGCHN_RX0].u32RingBufferStartIdx << 4;
                _MI_IPU_IMPL_PrefetchStrideRecalc(pstPrefetch, pstRingParam->astRingChnParam[E_IPU_RINGCHN_RX0].u32LineSize << 4,
                                                  pstRingParam->astRingChnParam[E_IPU_RINGCHN_RX0].u32MaxLineSize << 4);
            }
            else if (s32PrefetchCh == 1 && pstRingParam->astRingChnParam[E_IPU_RINGCHN_IN_ADDR_RING0].u32RingBufferSize)
            {
                pstPrefetch->u32RingMode    = 1;
                pstPrefetch->u32RingBufSize = pstRingParam->astRingChnParam[E_IPU_RINGCHN_IN_ADDR_RING0].u32RingBufferSize << 4;
                pstPrefetch->u64EmiStartAddr += pstRingParam->astRingChnParam[E_IPU_RINGCHN_IN_ADDR_RING0].u32RingBufferStartIdx << 4;
            }
            else if (s32PrefetchCh == 2 && pstRingParam->astRingChnParam[E_IPU_RINGCHN_RX1].u32RingBufferSize)
            {
                pstPrefetch->u32RingMode    = 1;
                pstPrefetch->u32IspPipeMode = 1;
                pstPrefetch->u32RingBufSize = pstRingParam->astRingChnParam[E_IPU_RINGCHN_RX1].u32RingBufferSize << 4;
                pstPrefetch->u64EmiStartAddr += pstRingParam->astRingChnParam[E_IPU_RINGCHN_RX1].u32RingBufferStartIdx << 4;
                _MI_IPU_IMPL_PrefetchStrideRecalc(pstPrefetch, pstRingParam->astRingChnParam[E_IPU_RINGCHN_RX1].u32LineSize << 4,
                                                  pstRingParam->astRingChnParam[E_IPU_RINGCHN_RX1].u32MaxLineSize << 4);
            }
            else if (s32PrefetchCh == 3 && pstRingParam->astRingChnParam[E_IPU_RINGCHN_IN_ADDR_RING1].u32RingBufferSize)
            {
                pstPrefetch->u32RingMode    = 1;
                pstPrefetch->u32RingBufSize = pstRingParam->astRingChnParam[E_IPU_RINGCHN_IN_ADDR_RING1].u32RingBufferSize << 4;
                pstPrefetch->u64EmiStartAddr += pstRingParam->astRingChnParam[E_IPU_RINGCHN_IN_ADDR_RING1].u32RingBufferStartIdx << 4;
            }
        }
        pstMultiGraphInExtraInfo++;

        if (s32PrefetchCh >= 0)
        {
            u64EmiAddr = (MI_U64)pstTask->stInOutTensor.astArrayTensors[i].u32PhyTensorAddr << 4;
            u32Tmp     = Hal_Ipu_DmaPrefetchConfig(u32DevId, s32PrefetchCh, u64EmiAddr, pstPrefetch, u32ImiBaseAddr);
            u32PefetchTrigger |= u32Tmp << s32PrefetchCh;
        }
    }

    if (u32PefetchTrigger)
    {
        Hal_Ipu_DmaPrefetchTrigger(u32DevId, u32PefetchTrigger);
    }

    return 0;
}

static MI_S32 _MI_IPU_IMPL_OutputLazystoreConfig(MI_U32 u32DevId, SGS_ASAIOutTensorExtraInfo_t *pstOutExtraInfo,
                                                 MI_IPU_DrvModelInfoExt_t *pstModelInfoExt, IPU_Task_t *pstTask)
{
    MI_S32 i;
    void * pstLazyStoreInfo;
    MI_S32 s32LazyStoreCh;
    MI_U32 u32Tmp;
    MI_U32 u32LazyStoreTrigger = 0;
    MI_U64 u64EmiAddr;
    MI_U32 u32ImiBaseAddr = 0;

    for (i = 0; i < pstModelInfoExt->u32OutputTensorCount; i++)
    {
        pstLazyStoreInfo = pstModelInfoExt->u32Direct ? (void *)&pstOutExtraInfo->stEvenFrameInfo : (void *)&pstOutExtraInfo->stOddFrameInfo;
        s32LazyStoreCh   = pstOutExtraInfo->stTensorDescInfo.s32ChannelId;
        pstOutExtraInfo++;

        if (s32LazyStoreCh >= 0)
        {
            u64EmiAddr = (MI_U64)pstTask->stInOutTensor.astArrayTensors[i + pstModelInfoExt->u32InputTensorCount].u32PhyTensorAddr << 4;
            u32Tmp     = Hal_Ipu_DmaLazyStoreConfig(u32DevId, s32LazyStoreCh, u64EmiAddr, pstLazyStoreInfo, u32ImiBaseAddr);
            u32LazyStoreTrigger |= u32Tmp << s32LazyStoreCh;
        }
    }

    if (u32LazyStoreTrigger)
    {
        Hal_Ipu_DmaLazyStoreTrigger(u32DevId, u32LazyStoreTrigger);
    }

    return 0;
}

static MI_S32 _MI_IPU_IMPL_LazystoreStrideRecalc(SGS_LazyStoreV2Info_t *pstLazyStoreInfo, MI_U32 u32LineSize, MI_U32 u32LineSizeAlign)
{
    MI_S32 s32LineSizeDiff;

    if (u32LineSizeAlign < u32LineSize)
    {
        CamOsPrintf("Wrong line size %u %u for calc LazyStore stride\n", u32LineSizeAlign, u32LineSize);
        return -1;
    }

    s32LineSizeDiff = u32LineSizeAlign - u32LineSize;

    pstLazyStoreInfo->s32EmiStride0_0 += s32LineSizeDiff;
    pstLazyStoreInfo->s32EmiStride0_1 += s32LineSizeDiff;
    pstLazyStoreInfo->s32EmiStride1_0 -= pstLazyStoreInfo->u32EmiLength1_E0 * s32LineSizeDiff;
    pstLazyStoreInfo->s32EmiStride1_1 -= pstLazyStoreInfo->u32EmiLength1_E0 * s32LineSizeDiff;
    pstLazyStoreInfo->s32EmiStride1Off_h1_h0 -= (pstLazyStoreInfo->u32EmiLength1_E1 - pstLazyStoreInfo->u32EmiLength1_E0) * s32LineSizeDiff;
    pstLazyStoreInfo->s32EmiStride1Off_h2_h0 -= (pstLazyStoreInfo->u32EmiLength1_E2 - pstLazyStoreInfo->u32EmiLength1_E0) * s32LineSizeDiff;
    pstLazyStoreInfo->s32EmiStride2 += s32LineSizeDiff;

    return 0;
}

static MI_S32 _MI_IPU_IMPL_OutputLazystoreConfigV2(MI_U32 u32DevId, MI_BOOL bRingMode, MI_IPU_AiIspRingParam_t *pstRingParam,
                                                   SGS_ASAIOutTensorExtraInfoV2_t *pstMultiGraphOutExtraInfo,
                                                   MI_IPU_DrvModelInfoExt_t *pstModelInfoExt, IPU_Task_t *pstTask)
{
    MI_S32                i;
    SGS_LazyStoreV2Info_t stLazyStoreInfo;
    void *                pstLazyStoreInfo = &stLazyStoreInfo;
    MI_S32                s32LazyStoreCh;
    MI_U32                u32Tmp;
    MI_U32                u32LazyStoreTrigger = 0;
    MI_U64                u64EmiAddr;
    MI_U32                u32ImiBaseAddr = 0;

    for (i = 0; i < pstModelInfoExt->u32OutputTensorCount; i++)
    {
        CamOsMemcpy(pstLazyStoreInfo,
                    pstModelInfoExt->u32Direct ? &pstMultiGraphOutExtraInfo->stEvenFrameInfo : &pstMultiGraphOutExtraInfo->stOddFrameInfo,
                    sizeof(SGS_LazyStoreV2Info_t));
        s32LazyStoreCh = pstMultiGraphOutExtraInfo->stTensorDescInfo.s32ChannelId;

        if (bRingMode)
        {
            if (s32LazyStoreCh == 0 && pstRingParam->astRingChnParam[E_IPU_RINGCHN_TX0].u32RingBufferSize)
            {
                stLazyStoreInfo.u32RingMode    = 1;
                stLazyStoreInfo.u32IspPipeMode = 1;
                stLazyStoreInfo.u32RingBufSize = pstRingParam->astRingChnParam[E_IPU_RINGCHN_TX0].u32RingBufferSize << 4;
                stLazyStoreInfo.u64EmiStartAddr += pstRingParam->astRingChnParam[E_IPU_RINGCHN_TX0].u32RingBufferStartIdx << 4;
                _MI_IPU_IMPL_LazystoreStrideRecalc(&stLazyStoreInfo, pstRingParam->astRingChnParam[E_IPU_RINGCHN_TX0].u32LineSize << 4,
                                                   pstRingParam->astRingChnParam[E_IPU_RINGCHN_TX0].u32MaxLineSize << 4);
            }
            else if (s32LazyStoreCh == 1 && pstRingParam->astRingChnParam[E_IPU_RINGCHN_OUT_ADDR_RING0].u32RingBufferSize)
            {
                stLazyStoreInfo.u32RingMode    = 1;
                stLazyStoreInfo.u32RingBufSize = pstRingParam->astRingChnParam[E_IPU_RINGCHN_OUT_ADDR_RING0].u32RingBufferSize << 4;
                stLazyStoreInfo.u64EmiStartAddr += pstRingParam->astRingChnParam[E_IPU_RINGCHN_OUT_ADDR_RING0].u32RingBufferStartIdx << 4;
            }
            else if (s32LazyStoreCh == 2 && pstRingParam->astRingChnParam[E_IPU_RINGCHN_OUT_ADDR_RING1].u32RingBufferSize)
            {
                stLazyStoreInfo.u32RingMode    = 1;
                stLazyStoreInfo.u32RingBufSize = pstRingParam->astRingChnParam[E_IPU_RINGCHN_OUT_ADDR_RING1].u32RingBufferSize << 4;
                stLazyStoreInfo.u64EmiStartAddr += pstRingParam->astRingChnParam[E_IPU_RINGCHN_OUT_ADDR_RING1].u32RingBufferStartIdx << 4;
            }
        }
        pstMultiGraphOutExtraInfo++;

        if (s32LazyStoreCh >= 0)
        {
            u64EmiAddr = (MI_U64)pstTask->stInOutTensor.astArrayTensors[i + pstModelInfoExt->u32InputTensorCount].u32PhyTensorAddr << 4;
            u32Tmp     = Hal_Ipu_DmaLazyStoreConfig(u32DevId, s32LazyStoreCh, u64EmiAddr, pstLazyStoreInfo, u32ImiBaseAddr);
            u32LazyStoreTrigger |= u32Tmp << s32LazyStoreCh;
        }
    }

    if (u32LazyStoreTrigger)
    {
        Hal_Ipu_DmaLazyStoreTrigger(u32DevId, u32LazyStoreTrigger);
    }

    return 0;
}

MI_S32 MI_IPU_IMPL_InvokeCmdq(MI_U32 u32ChnId, MI_IPU_TensorAddr_t *pstTensor, MI_U32 u32PipeId, MI_IPU_FRAME_TYPE_e eFrameType,
                              MI_BOOL bRingMode, MI_IPU_AiIspRingParam_t *pstRingParam, void *pCmdqInterface)
{
    MI_S32                       i, s32Ret, u32DevId;
    MI_U32                       u32VariableOwner;
    MI_U32                       u32StackAddr, u32NonStack;
    MI_IPU_DevInfo_t *           pstDrvDevInfo = &g_stDrvStruct.stDevInfo;
    IPU_Dev_Info_t *             pstDevInfo;
    MI_IPU_Drv_CHN_t *           pstCHN;
    MI_IPU_Drv_Model_Info_t *    pstModelInfo;
    MI_IPU_DrvModelInfoExt_t *   pstModelInfoExt;
    IPU_Task_t *                 pstTask;
    MI_IPU_TensorInternal_Lfw_t *pstTaskTensor;
    ipu_dev_param                stIpuDevParam;
    MI_U32                       u32OfflineAddr, u32OfflineCmdIndex = 0;
    SGS_BiasParam_t *            pstBiasParam;
    MI_U32                       u32AIISPBlockNum;
    StaticInstInfo_t             stStaticInfo;
    SGS_ASAIInfo_t *             pstAsaiInfo;
    void *                       pInstInfo = NULL;

    SGS_ASAIInTensorExtraInfo_t * pstInExtraInfo;
    SGS_ASAIOutTensorExtraInfo_t *pstOutExtraInfo;

    SGS_ASAIInfoV2_t *              pstAiIspMultiGraphInfo;
    SGS_ASAIInTensorExtraInfoV2_t * pstMultiGraphInExtraInfo;
    SGS_ASAIOutTensorExtraInfoV2_t *pstMultiGraphOutExtraInfo;
    SGS_IPUInstInfo_t *             pstIpuDynamicInfo;
    SGS_IPUInstInL3Info_t *         pstIpuL3InstInfo;
    OfflineInstInfo_t               stOfflineInstInfo;
    MI_U32                          u32IspFbcdVal;
    MI_U32                          u32PrefetchTagEnable;

    if (!pCmdqInterface)
    {
        return E_IPU_ERR_FAILED;
    }

    Hal_Ipu_UpdateDevPrivateData(pCmdqInterface);

    u32DevId = MI_IPU_TASK_GetDevId4Pipeline();
    if (u32DevId >= IPU_CORE_NUM)
    {
        CamOsPrintf("do not find ipu core for pipeline\n");
        return E_IPU_ERR_NO_AVAILABLE_DEV;
    }

    if (!g_pastLfwDev[u32DevId])
    {
        CamOsPrintf("no available dev %u\n", u32DevId);
        return E_IPU_ERR_NO_AVAILABLE_DEV;
    }

    pstDevInfo = &g_pastLfwDev[u32DevId]->pstTaskStruct->stDevInfo;

    s32Ret = MI_IPU_IMPL_CheckChannel(u32ChnId);
    if (s32Ret)
    {
        return s32Ret;
    }

    pstCHN       = g_stDrvStruct.pastCHN[u32ChnId];
    pstModelInfo = &pstCHN->stModelInfo;

    if (!pstModelInfo->pstModelPrivate)
    {
        CamOsPrintf("channel%u private data is null\n", u32ChnId);
        return E_IPU_ERR_FAILED;
    }

    if (u32PipeId >= IPU_RING_PIPE_NUM)
    {
        CamOsPrintf("Wrong pipe id %u\n", u32PipeId);
        return E_IPU_ERR_FAILED;
    }

    if (bRingMode)
    {
        if (_MI_IPU_IMPL_CheckRingParaForInvoke(u32ChnId, pstRingParam))
        {
            CamOsPrintf("Aiisp Ring para check fail\n");
            return E_IPU_ERR_FAILED;
        }

        if (pstRingParam && pstRingParam->astRingChnParam[E_IPU_RINGCHN_TX0].u32RingBufferSize)
        {
            Hal_Ipu_RingTx0Config(pCmdqInterface, bRingMode, u32PipeId, pstRingParam->astRingChnParam[E_IPU_RINGCHN_TX0].u32FrameIndex,
                                  pstRingParam->astRingChnParam[E_IPU_RINGCHN_TX0].u32RingBufferStartIdx,
                                  pstRingParam->astRingChnParam[E_IPU_RINGCHN_TX0].u32MaxLineSize,
                                  pstRingParam->astRingChnParam[E_IPU_RINGCHN_TX0].u32LineNumber,
                                  pstRingParam->astRingChnParam[E_IPU_RINGCHN_TX0].u32RingBufferSize);
            Hal_Ipu_RingSelfConfig(pCmdqInterface, bRingMode, pstRingParam->abValid[E_IPU_RINGCHN_RX1], u32PipeId,
                                   pstRingParam->astRingChnParam[E_IPU_RINGCHN_TX0].u32FrameIndex);
        }
        else
        {
            CamOsPrintf("Ring mode but pstRingParam ptr is NULL or invalid\n");
            return E_IPU_ERR_FAILED;
        }
    }
    else
    {
        Hal_Ipu_RingTx0Config(pCmdqInterface, bRingMode, u32PipeId, 0, 0, 0, 0, 0);
        Hal_Ipu_RingSelfConfig(pCmdqInterface, bRingMode, FALSE, u32PipeId, 0);
    }

    pstModelInfoExt = pstModelInfo->pstModelPrivate;
    if (pstModelInfo->u32ModelType == IPU_MODEL_TYPE_AIISP)
    {
        pstAsaiInfo      = (SGS_ASAIInfo_t *)(pstModelInfoExt + 1);
        u32AIISPBlockNum = pstAsaiInfo->u32BlockNum;

        pstInExtraInfo  = (SGS_ASAIInTensorExtraInfo_t *)(pstAsaiInfo + 1);
        pstOutExtraInfo = (SGS_ASAIOutTensorExtraInfo_t *)(pstInExtraInfo + pstModelInfoExt->u32InputTensorCount);
        pstBiasParam    = (SGS_BiasParam_t *)(pstOutExtraInfo + pstModelInfoExt->u32OutputTensorCount);
    }
    else if (pstModelInfo->u32ModelType == IPU_MODEL_TYPE_AIISP_MULTI_GRAPH)
    {
        pstAiIspMultiGraphInfo = (SGS_ASAIInfoV2_t *)(pstModelInfoExt + 1);
        pstAsaiInfo            = &pstAiIspMultiGraphInfo->stAsaiInfo;
        u32AIISPBlockNum       = pstAiIspMultiGraphInfo->u32BlockNum_W | ((pstAiIspMultiGraphInfo->u32BlockNum_H << 8) & 0xffff);

        pstMultiGraphInExtraInfo  = (SGS_ASAIInTensorExtraInfoV2_t *)(pstAiIspMultiGraphInfo + 1);
        pstMultiGraphOutExtraInfo = (SGS_ASAIOutTensorExtraInfoV2_t *)(pstMultiGraphInExtraInfo + pstModelInfoExt->u32InputTensorCount);
        pstIpuDynamicInfo         = (SGS_IPUInstInfo_t *)(pstMultiGraphOutExtraInfo + pstModelInfoExt->u32OutputTensorCount);
        pstIpuL3InstInfo          = (SGS_IPUInstInL3Info_t *)(pstIpuDynamicInfo + IPU_SUBGRAPH_NUM);
        pstBiasParam              = (SGS_BiasParam_t *)(pstIpuL3InstInfo + IPU_SUBGRAPH_NUM);
    }
    else
    {
        CamOsPrintf("Model type %d not support\n", pstModelInfo->u32ModelType);
        return E_IPU_ERR_INVALID_CHNID;
    }

    pstTask = CamOsMemCalloc(1, sizeof(IPU_Task_t));
    if (!pstTask)
    {
        CamOsPrintf("fail to allocate memory for ipu task\n");
        return E_IPU_ERR_NOMEM;
    }

    pstTask->u32ChnId       = u32ChnId;
    pstTask->u32NonStackSize = pstModelInfo->pstDrvSubGraph[0].u32NonStackSize;
    pstTask->u32StackSize    = pstModelInfo->pstDrvSubGraph[0].u32StackSize;

    pstTask->stInOutTensor.u32InputTensorCount  = pstModelInfoExt->u32InputTensorCount;
    pstTask->stInOutTensor.u32OutputTensorCount = pstModelInfoExt->u32OutputTensorCount;
    pstTaskTensor                               = pstTask->stInOutTensor.astArrayTensors;
    for (i = 0; i < pstModelInfoExt->u32InputTensorCount + pstModelInfoExt->u32OutputTensorCount; i++)
    {
        pstTaskTensor[i].u32PhyTensorAddr = pstTensor->au64PhyAddr[i] >> 4;
    }

    u32VariableOwner    = CAM_OS_READ_ONCE(pstDrvDevInfo->au32VariableOwner[u32DevId]);
    pstTask->u32VarAddr =
        CAM_OS_READ_ONCE(pstDrvDevInfo->astVariableGroupInfo[u32VariableOwner].astVarInfo[u32DevId].u64VariableAddr) >> 4;

    MI_IPU_TASK_CopyModelInfo(&pstTask->stModelInfo, pstModelInfo, 0, 0);

    stIpuDevParam.work_mode             = IPU_SINGLECORE_MODE;
    stIpuDevParam.dev_id                = u32DevId;
    stIpuDevParam.bSerialMode           = pstDevInfo->u32SerialMode;
    stIpuDevParam.dma_param.mmu_en      = pstModelInfo->pstDrvSubGraph[0].au32MmuCfgSize[0] ? 1 : 0;
    stIpuDevParam.dma_param.l3_cfg_size = pstTask->stModelInfo.u32DataBufL3Size;
    stIpuDevParam.dma_param.imi_cfg_size = pstTask->stModelInfo.u32DataBufL3Size;

    stIpuDevParam.dma_param.remap_cfg          = 0xe;
    stIpuDevParam.dma_param.remap_cfg_mask     = 3;
    stIpuDevParam.dma_param.burst_ost_num_mask = 0x3f;
    stIpuDevParam.dma_param.burst_len_set_mask = 7;
    stIpuDevParam.dma_param.mmu_cfg_addr       = pstModelInfo->pstDrvSubGraph[0].au32MmuCfgAddr[0];
    stIpuDevParam.dma_param.mmu_cfg_size       = pstModelInfo->pstDrvSubGraph[0].au32MmuCfgSize[0];
    stIpuDevParam.dma_param.l2_dma_e_qos_mask  = 0x33;
    stIpuDevParam.dma_param.l2_dma_i_qos_mask  = 0x11;
    stIpuDevParam.dma_param.l3_dma_qos_mask    = 0x33;

    stIpuDevParam.u32DmaLoadSwitch    = 8;
    stIpuDevParam.u32AxiModeForceEn   = 8;
    stIpuDevParam.u32AxiModeForceMode = 0x80;
    stIpuDevParam.u32EmiPortSel       = 0;

    MI_IPU_IMPL_GetPerfEngineTimeoutCnt(&stIpuDevParam.u32PerfTimeoutCnt, &stIpuDevParam.u32EngineTimeoutCnt);

    u32StackAddr = (((MI_PHY)pstTask->u32VarAddr << 4) + pstTask->u32NonStackSize) >> 4;
    if (pstCHN->u32NonStackAlign)
    {
        u32NonStack = IPU_ALIGN_UP((MI_PHY)pstTask->u32VarAddr << 4, pstCHN->u32NonStackAlign) >> 4;
    }
    else
    {
        u32NonStack = pstTask->u32VarAddr;
    }

    MI_IPU_TASK_RestoreDevPower(1 << u32DevId, FALSE);

    HaL_Ipu_PowerOnInternal(&stIpuDevParam);

    if (pstModelInfoExt->bFirstFrame == TRUE || g_preemptASAI)
    {
        MI_IPU_IMPL_ClearPrefetchTag4Chn(pstCHN);
    }

    u32PrefetchTagEnable = Hal_Ipu_GetPrefetchTag4Chn(u32DevId, u32ChnId) ? 1 : 0;

    Hal_Ipu_MonitorBusClkInit(&stIpuDevParam, g_stDrvStruct.u32MonitorBusClkEn);
    Hal_Ipu_WorkModeInit(&stIpuDevParam);
    Hal_Ipu_SetIO(&stIpuDevParam, pstModelInfo->u32ModelPhyAddr, u32NonStack, u32StackAddr, pstTask);

    if (pstDevInfo->ipu_log_param.u32IpuLogEnable && pstDevInfo->ipu_log_param.addr_param[u32DevId].size)
    {
        MI_IPU_TASK_ClearVariableBuffer(pstTask->u32VarAddr, pstTask->u32NonStackSize, pstTask->u32StackSize);
        Hal_Ipu_LogStart(&stIpuDevParam, &pstDevInfo->ipu_log_param);
    }

    u32IspFbcdVal = pstModelInfoExt->u32Direct ? IPU_ISP_FBCD_FIRST : IPU_ISP_FBCD_SECOND;
    Hal_Ipu_SetIspFbcd(stIpuDevParam.dev_id, u32IspFbcdVal);

    Hal_Ipu_SetBlockNum(stIpuDevParam.dev_id, u32AIISPBlockNum);

    Hal_Ipu_Prefetch_Trigger(stIpuDevParam.dev_id, pstModelInfoExt->u64ConstBufOffset, pstAsaiInfo->u32ConstBufOffsetInL3,
                             pstModelInfoExt->u32ConstBufSizeToL3, 0, u32ChnId, u32PrefetchTagEnable);

    Hal_Ipu_DmaClearPrefetchRemapMask(u32DevId);
    Hal_Ipu_DmaClearPrefetchZeroMask(u32DevId);

    if (pstModelInfo->u32ModelType == IPU_MODEL_TYPE_AIISP)
    {
        _MI_IPU_IMPL_InputPrefetchConfig(u32DevId, pstInExtraInfo, pstModelInfoExt, pstTask);
    }
    else if (pstModelInfo->u32ModelType == IPU_MODEL_TYPE_AIISP_MULTI_GRAPH)
    {
        _MI_IPU_IMPL_InputPrefetchConfigV2(u32DevId, bRingMode, pstRingParam, pstMultiGraphInExtraInfo, pstModelInfoExt, pstTask);
    }

    if (pstModelInfo->u32ModelType == IPU_MODEL_TYPE_AIISP)
    {
        _MI_IPU_IMPL_OutputLazystoreConfig(u32DevId, pstOutExtraInfo, pstModelInfoExt, pstTask);
    }
    else if (pstModelInfo->u32ModelType == IPU_MODEL_TYPE_AIISP_MULTI_GRAPH)
    {
        _MI_IPU_IMPL_OutputLazystoreConfigV2(u32DevId, bRingMode, pstRingParam, pstMultiGraphOutExtraInfo, pstModelInfoExt, pstTask);
    }

    stStaticInfo.u32ImiBaseAddr = 0;
    stStaticInfo.u32ImiSize     = pstModelInfo->u32DataBufL3Size;
    stStaticInfo.u32InstAddr    = pstAsaiInfo->u32StaticInstBufOffsetInL3;
    stStaticInfo.u32InstSize    = pstAsaiInfo->u32StaticInstBufSize;
    stStaticInfo.bTrigerStInst  = FALSE;
    if (pstModelInfo->u32ModelType == IPU_MODEL_TYPE_AIISP)
    {
        pInstInfo = &stStaticInfo;
    }
    else if (pstModelInfo->u32ModelType == IPU_MODEL_TYPE_AIISP_MULTI_GRAPH)
    {
        stOfflineInstInfo.pstStaticInfo     = &stStaticInfo;
        stOfflineInstInfo.pstDynamicInfo    = pstIpuDynamicInfo;
        stOfflineInstInfo.bEnableDyInstInL3 = 0;
        for (i = 0; i < IPU_SUBGRAPH_NUM; i++)
        {
            if (pstAiIspMultiGraphInfo->u32IsDyInstInL3[i] == 1)
            {
                stOfflineInstInfo.bEnableDyInstInL3 = 1;
            }
        }
        pInstInfo = &stOfflineInstInfo;
    }

    if (pstAsaiInfo->u32BiasBufSizeToL2)
    {
        Hal_Ipu_DmaLoadBiasToL2(stIpuDevParam.dev_id, pstModelInfoExt->u64BiasParamOffset, pstBiasParam, u32ChnId, u32PrefetchTagEnable);
    }

    if (pstAsaiInfo->u32StaticInstBufSize)
    {
        if (pstModelInfo->u32ModelType == IPU_MODEL_TYPE_AIISP)
        {
            Hal_Ipu_Prefetch_Trigger(stIpuDevParam.dev_id, pstAsaiInfo->u64StaticInstOffset, pstAsaiInfo->u32StaticInstBufOffsetInL3,
                                     pstAsaiInfo->u32StaticInstBufSize, 1, u32ChnId, u32PrefetchTagEnable);
        }
        else if (pstModelInfo->u32ModelType == IPU_MODEL_TYPE_AIISP_MULTI_GRAPH)
        {
            Hal_Ipu_L3DmaPref_Trigger(stIpuDevParam.dev_id, pstIpuL3InstInfo, 1, u32ChnId, u32PrefetchTagEnable);
        }
    }

    u32OfflineAddr = pstTask->stModelInfo.au32OfflineCmdAddr[u32OfflineCmdIndex];
    Hal_Ipu_TimerInit(&stIpuDevParam);

    Hal_Ipu_SetPrefetchTag4Chn(u32DevId, u32ChnId);

    Hal_Ipu_Trigger(stIpuDevParam.dev_id, u32OfflineAddr, pstTask->stModelInfo.au32OfflineCmdSize[u32OfflineCmdIndex], pInstInfo);

    CamOsMemRelease(pstTask);

    pstModelInfoExt->u32Direct   = ~pstModelInfoExt->u32Direct;
    pstModelInfoExt->bFirstFrame = FALSE;

    return 0;
}

MI_S32 MI_IPU_IMPL_WaitDoneCmdq(void *pCmdqInterface)
{
    MI_S32 s32Ret;
    MI_U32 u32DevId;

    if (!pCmdqInterface)
    {
        return E_IPU_ERR_FAILED;
    }

    Hal_Ipu_UpdateDevPrivateData(pCmdqInterface);

    u32DevId = MI_IPU_TASK_GetDevId4Pipeline();
    if (u32DevId >= IPU_CORE_NUM)
    {
        CamOsPrintf("do not find ipu core for pipeline\n");
        return E_IPU_ERR_NO_AVAILABLE_DEV;
    }

    s32Ret = Hal_Ipu_WaitIpuDone(u32DevId);
    Hal_Ipu_ForceOneshotDlaIrq2Cpu(u32DevId, 1, 0);
    if (s32Ret)
    {
        CamOsPrintf("ipu%u is not done in time\n", u32DevId);
        return E_IPU_ERR_IPU_HANG;
    }

    return 0;
}

MI_S32 MI_IPU_IMPL_GetStatus(void)
{
    MI_U32 u32DevId;
    MI_U32 u32Sts;

    u32DevId = MI_IPU_TASK_GetDevId4Pipeline();
    if (u32DevId >= IPU_CORE_NUM)
    {
        CamOsPrintf("do not find ipu core for pipeline\n");
        return E_IPU_ERR_NO_AVAILABLE_DEV;
    }

    if (g_bTimeout == TRUE)
    {
        return IPU_STATUS_TIMEOUT;
    }

    u32Sts = Hal_IPU_GetBusyStatus((unsigned long)g_stDrvStruct.pChipTopSpace, u32DevId) ? IPU_STATUS_BUSY : IPU_STATUS_IDLE;

    return u32Sts;
}

MI_S32 MI_IPU_IMPL_Reset(void)
{
    MI_S32                     i, s32Ret;
    MI_U32                     u32DevId, u32CommonDevId;
    MI_IPU_CancelInvokeParam_t stCancelParam;
    MI_BOOL                    bSkipCancleCore = FALSE;

    u32DevId = MI_IPU_TASK_GetDevId4Pipeline();
    if (u32DevId >= IPU_CORE_NUM)
    {
        CamOsPrintf("do not find ipu core for pipeline\n");
        return E_IPU_ERR_NO_AVAILABLE_DEV;
    }

    CamOsSpinLockIrqSave(&g_stDrvStruct.stRingStatistic.stSpinLock);
    if (g_stDrvStruct.stRingStatistic.eRingErrHandleSt == E_RING_HANDLE_NA)
    {
        g_stDrvStruct.stRingStatistic.eRingErrHandleSt = E_RING_HANDLE_RESET_END_CORE;
    }
    else if (g_stDrvStruct.stRingStatistic.eRingErrHandleSt == E_RING_HANDLE_SKIP_END_CORE)
    {
        g_stDrvStruct.stRingStatistic.eRingErrHandleSt = E_RING_HANDLE_RESET_END_CORE;
        bSkipCancleCore                                = TRUE;
    }
    CamOsSpinUnlockIrqRestore(&g_stDrvStruct.stRingStatistic.stSpinLock);

    if (MI_IPU_IMPL_GetStatus() != IPU_STATUS_IDLE)
    {
        MI_IPU_TASK_RestoreDevPower(1 << u32DevId, TRUE);

        if (!bSkipCancleCore)
        {
            Hal_Ipu_TriggerEndTask(u32DevId);
        }

        s32Ret = CamOsTsemTimedDown(&g_stGlobalVar.astCancelTask.tWaitRiscvDone[u32DevId], 1);
        if (s32Ret)
        {
            u32CommonDevId = MI_IPU_TASK_GetDevId4Common();
            if (u32CommonDevId < IPU_CORE_NUM && g_pastLfwDev[u32CommonDevId])
            {
                stCancelParam.u32ChnId    = g_pastLfwDev[u32CommonDevId]->stCurTask.u32ChnId;
                stCancelParam.u32ThreadId = g_pastLfwDev[u32CommonDevId]->stCurTask.u32ThreadId;
                MI_IPU_TASK_CancelTask(&stCancelParam, IPU_CANCEL_BY_RESET);
            }

            Hal_Ipu_MaskRWReq2Miu(u32DevId, (unsigned long)g_stDrvStruct.pChipTopSpace, 1);
            CamOsUsSleep(1);

            CamOsRwsemDownWrite(&g_stDrvStruct.stDevResetRWsem);
            Hal_Ipu_ChipTopResetDla((unsigned long)g_stDrvStruct.pChipTopSpace);
            Hal_Ipu_ChipTopReleaseDla((unsigned long)g_stDrvStruct.pChipTopSpace);
            Hal_Ipu_ChipTopPowerOn((unsigned long)g_stDrvStruct.pChipTopSpace);
            for (i = 0; i < IPU_CORE_NUM; i++)
            {
                if (g_stDrvStruct.u32IpuAliveStatus & (1 << i))
                {
                    Hal_Ipu_PowerOnByCore(i, (unsigned long)g_stDrvStruct.pChipTopSpace);
                }
            }
            CamOsRwsemUpWrite(&g_stDrvStruct.stDevResetRWsem);

            Hal_Ipu_MaskRWReq2Miu(u32DevId, (unsigned long)g_stDrvStruct.pChipTopSpace, 0);
        }
        else
        {
            g_bTimeout = FALSE;
        }

        Hal_Ipu_ForceOneshotDlaIrq2Cmdq(u32DevId, (unsigned long)g_stDrvStruct.pChipTopSpace);
    }

    Hal_Ipu_RingClkForceOn(TRUE);
    Hal_Ipu_RingEndAllTask();
    s32Ret = Hal_Ipu_RingWaitEndAll();
    Hal_Ipu_RingClkForceOn(FALSE);

    CamOsSpinLockIrqSave(&g_stDrvStruct.stRingStatistic.stSpinLock);
    g_stDrvStruct.stRingStatistic.eRingErrHandleSt = E_RING_HANDLE_NA;
    for (i = 0; i < IPU_RING_PIPE_NUM; i++)
    {
        g_stDrvStruct.stRingStatistic.abLastSkipInfoValid[i] = FALSE;
    }
    CamOsSpinUnlockIrqRestore(&g_stDrvStruct.stRingStatistic.stSpinLock);

    return s32Ret ? E_IPU_ERR_DEV_FAIL_RESET : 0;
}

MI_S32 MI_IPU_IMPL_GetAiIspRingDesc(MI_U32 u32ChnId, MI_IPU_AiIspRingDesc_t *pstDesc)
{
    MI_S32            s32Ret;
    MI_U32            u32DevId;
    MI_IPU_Drv_CHN_t *pstCHN;

    if (!pstDesc)
    {
        CamOsPrintf("pstDesc ptr is NULL\n");
        return E_IPU_ERR_FAILED;
    }

    u32DevId = MI_IPU_TASK_GetDevId4Pipeline();
    if (u32DevId >= IPU_CORE_NUM)
    {
        CamOsPrintf("do not find ipu core for aiisp pipeline\n");
        return E_IPU_ERR_NO_AVAILABLE_DEV;
    }

    s32Ret = MI_IPU_IMPL_CheckChannel(u32ChnId);
    if (s32Ret)
    {
        return s32Ret;
    }

    pstCHN = g_stDrvStruct.pastCHN[u32ChnId];
    CamOsMemcpy(pstDesc, &pstCHN->stRingDesc, sizeof(MI_IPU_AiIspRingDesc_t));

    return 0;
}

MI_S32 MI_IPU_IMPL_AiIspRingRxConfig(MI_U32 u32ChnId, MI_U32 u32PipeId, MI_IPU_RXCHN_e eRxChnId, MI_IPU_AiIspRingChnParam_t *pstRxParam,
                                     void *pCmdqInterface)
{
    MI_IPU_Drv_CHN_t *      pstCHN;
    MI_IPU_AiIspRingDesc_t *pstRingDesc;

    if (!pstRxParam)
    {
        CamOsPrintf("pstRxParam ptr is NULL\n");
        return E_IPU_ERR_FAILED;
    }

    if (u32PipeId >= IPU_RING_PIPE_NUM)
    {
        CamOsPrintf("Wrong pipe id %u\n", u32PipeId);
        return E_IPU_ERR_FAILED;
    }

    if (eRxChnId >= E_IPU_RXCHN_MAX)
    {
        CamOsPrintf("Wrong ring rx id %d\n", eRxChnId);
        return E_IPU_ERR_FAILED;
    }

    if (MI_IPU_IMPL_CheckChannel(u32ChnId))
    {
        CamOsPrintf("Channel id%u is invalid\n", u32ChnId);
        return -1;
    }

    pstCHN      = g_stDrvStruct.pastCHN[u32ChnId];
    pstRingDesc = &pstCHN->stRingDesc;
    if (!pstRingDesc->abValid[eRxChnId] || pstRingDesc->u32RingBufSize[eRxChnId] > pstRxParam->u32RingBufferSize
        || pstRxParam->u32RingBufferStartIdx >= pstRxParam->u32RingBufferSize
        || pstRxParam->u32LineSize != IPU_ALIGN_16(pstCHN->au32Width[eRxChnId]) || pstCHN->au32Height[eRxChnId] != pstRxParam->u32LineNumber)
    {
        CamOsPrintf("RX%d para is wrong:valid %d, size %u, start idx %u, line size %u, line num %u\n", eRxChnId,
                    pstRingDesc->abValid[eRxChnId], pstRxParam->u32RingBufferSize, pstRxParam->u32RingBufferStartIdx, pstRxParam->u32LineSize,
                    pstRxParam->u32LineNumber);
        return -1;
    }

    if (eRxChnId == E_IPU_RXCHN_0)
    {
        Hal_Ipu_RingRx0Config(pCmdqInterface, TRUE, u32PipeId, pstRxParam->u32FrameIndex, pstRxParam->u32RingBufferStartIdx,
                              pstRxParam->u32MaxLineSize, pstRxParam->u32LineNumber, pstRxParam->u32RingBufferSize,
                              pstRxParam->u32RingBufferSize - pstRxParam->u32MaxLineSize * 2);
    }
    else
    {
        Hal_Ipu_RingRx1Config(pCmdqInterface, TRUE, u32PipeId, pstRxParam->u32FrameIndex, pstRxParam->u32RingBufferStartIdx,
                              pstRxParam->u32MaxLineSize, pstRxParam->u32LineNumber, pstRxParam->u32RingBufferSize,
                              pstRxParam->u32RingBufferSize - pstRxParam->u32MaxLineSize * 2);
    }

    return 0;
}

MI_S32 MI_IPU_IMPL_GetSkipFrameInfo(MI_U32 u32ChnId, MI_U32 u32PipeId, MI_IPU_AiIspRingSkipFrameInfo_t *pstSkipFrameInfo)
{
    if (u32PipeId >= IPU_RING_PIPE_NUM)
    {
        CamOsPrintf("Wrong pipe id %u\n", u32PipeId);
        return E_IPU_ERR_FAILED;
    }

    CamOsSpinLockIrqSave(&g_stDrvStruct.stRingStatistic.stSpinLock);
    if (g_stDrvStruct.stRingStatistic.abLastSkipInfoValid[u32PipeId])
    {
        pstSkipFrameInfo->bSkipped         = TRUE;
        pstSkipFrameInfo->u32RxFrameIndex  = g_stDrvStruct.stRingStatistic.au32LastSkipRxFrameIdx[u32PipeId];
        pstSkipFrameInfo->u32IpuFrameIndex = g_stDrvStruct.stRingStatistic.au32LastSkipIpuFrameIdx[u32PipeId];
    }
    else
    {
        pstSkipFrameInfo->bSkipped = FALSE;
    }
    CamOsSpinUnlockIrqRestore(&g_stDrvStruct.stRingStatistic.stSpinLock);

    return 0;
}

MI_S32 MI_IPU_IMPL_ClearSkipFrameInfo(MI_U32 u32ChnId, MI_U32 u32PipeId)
{
    if (u32PipeId >= IPU_RING_PIPE_NUM)
    {
        CamOsPrintf("Wrong pipe id %u\n", u32PipeId);
        return E_IPU_ERR_FAILED;
    }

    CamOsSpinLockIrqSave(&g_stDrvStruct.stRingStatistic.stSpinLock);
    if (g_stDrvStruct.stRingStatistic.abLastSkipInfoValid[u32PipeId])
    {
        g_stDrvStruct.stRingStatistic.au32LastSkipRxFrameIdx[u32PipeId]  = 0;
        g_stDrvStruct.stRingStatistic.au32LastSkipIpuFrameIdx[u32PipeId] = 0;
        g_stDrvStruct.stRingStatistic.abLastSkipInfoValid[u32PipeId]     = FALSE;
    }
    CamOsSpinUnlockIrqRestore(&g_stDrvStruct.stRingStatistic.stSpinLock);

    return 0;
}

MI_S32 MI_IPU_IMPL_ForceFirstFrame(MI_U32 u32ChnId, MI_U32 u32PipeId, MI_U32 u32FrameIndex)
{
    if (u32PipeId >= IPU_RING_PIPE_NUM)
    {
        CamOsPrintf("Wrong pipe id %u\n", u32PipeId);
        return E_IPU_ERR_FAILED;
    }

    Hal_Ipu_ForceFirstFrame(u32PipeId);

    return 0;
}

MI_S32 MI_IPU_IMPL_SetBackPressureBypass(MI_IPU_RINGCHN_e eRingChnId, MI_BOOL bEnableBypass, void *pCmdqInterface, MI_BOOL bUseCmdq)
{
    if (eRingChnId > E_IPU_RINGCHN_TX0)
    {
        CamOsPrintf("Wrong ring channel id %u\n", eRingChnId);
        return E_IPU_ERR_FAILED;
    }

    if (!Hal_Ipu_RingSetBpBypass(eRingChnId, bEnableBypass, pCmdqInterface, bUseCmdq))
    {
        return E_IPU_ERR_FAILED;
    }

    return 0;
}

MI_S32 MI_IPU_IMPL_RegisterOvHandleFunc(IpuOverFlowHandleFunc pOverFlowFunc)
{
    if (!pOverFlowFunc)
    {
        CamOsPrintf("OverFlow callback func is NULL\n");
        return E_IPU_ERR_FAILED;
    }

    g_stDrvStruct.pOvHandleFunc = pOverFlowFunc;

    return 0;
}

MI_S32 MI_IPU_IMPL_GetAiispGeneralTensorInfo(MI_U32 u32ChnId, MI_IPU_AiIspGeneralTensorInfo_t *pstTensorInfo, MI_BOOL bOutTensor,
                                             MI_U32 u32TensorIdx)
{
    MI_S32                    s32Ret;
    MI_U32                    u32DevId;
    MI_IPU_Drv_CHN_t *        pstCHN;
    MI_IPU_DrvModelInfoExt_t *pstModelInfoExt;
    MI_U32                    u32TensorNum, u32TensorIdxBase;

    if (!pstTensorInfo)
    {
        CamOsPrintf("pstTensorInfo ptr is NULL\n");
        return E_IPU_ERR_FAILED;
    }

    u32DevId = MI_IPU_TASK_GetDevId4Pipeline();
    if (u32DevId >= IPU_CORE_NUM)
    {
        CamOsPrintf("do not find ipu core for aiisp pipeline\n");
        return E_IPU_ERR_NO_AVAILABLE_DEV;
    }

    s32Ret = MI_IPU_IMPL_CheckChannel(u32ChnId);
    if (s32Ret)
    {
        return s32Ret;
    }

    pstCHN = g_stDrvStruct.pastCHN[u32ChnId];
    if (!pstCHN->bGeneralAiIspModel)
    {
        CamOsPrintf("This IPU channel%u is not aiisp general model\n", u32ChnId);
        return E_IPU_ERR_FAILED;
    }

    pstModelInfoExt  = pstCHN->stModelInfo.pstModelPrivate;
    if (!bOutTensor)
    {
        u32TensorNum     = pstModelInfoExt->u32InputTensorCount;
        u32TensorIdxBase = 0;
    }
    else
    {
        u32TensorNum     = pstModelInfoExt->u32OutputTensorCount;
        u32TensorIdxBase = pstModelInfoExt->u32InputTensorCount;
    }
    if (u32TensorIdx >= u32TensorNum)
    {
        CamOsPrintf("Wrong tensor index%u for channel%u %s\n", u32TensorIdx, u32ChnId, bOutTensor ? "out" : "in");
        return E_IPU_ERR_FAILED;
    }

    CamOsMemcpy(pstTensorInfo, &pstCHN->pstAsaiTensorGeneralInfo[u32TensorIdxBase + u32TensorIdx], sizeof(MI_IPU_AiIspGeneralTensorInfo_t));

    return 0;
}

static int _MI_IPU_IMPL_LinuxInit(void)
{
    MI_IPU_Common_Callback_t stCommonCallback;

    CamOsMemset(&stCommonCallback, 0, sizeof(stCommonCallback));
    stCommonCallback.scaling_freq = MI_IPU_IMPL_ScalingFreq;

    return MI_IPU_LinuxInit(&stCommonCallback);
}

static void _MI_IPU_IMPL_ProcFsCallbackInit(void)
{
    g_stDrvStruct.stProcFsCallback.serial_mode_show      = _MI_IPU_IMPL_SerialModeShow;
    g_stDrvStruct.stProcFsCallback.serial_mode_store     = _MI_IPU_IMPL_SerialModeStore;
    g_stDrvStruct.stProcFsCallback.auto_reset_show       = _MI_IPU_IMPL_AutoResetShow;
    g_stDrvStruct.stProcFsCallback.auto_reset_store      = _MI_IPU_IMPL_AutoResetStore;
    g_stDrvStruct.stProcFsCallback.ipu_log_show          = _MI_IPU_IMPL_IpuLogShow;
    g_stDrvStruct.stProcFsCallback.ipu_log_store         = _MI_IPU_IMPL_IpuLogStore;
    g_stDrvStruct.stProcFsCallback.ipu_status_show       = _MI_IPU_IMPL_IpuStatusShow;
    g_stDrvStruct.stProcFsCallback.ipu_status_store      = NULL;
    g_stDrvStruct.stProcFsCallback.freq_show             = _MI_IPU_IMPL_FreqShow;
    g_stDrvStruct.stProcFsCallback.freq_store            = _MI_IPU_IMPL_FreqStore;
    g_stDrvStruct.stProcFsCallback.version_show          = _MI_IPU_IMPL_VersionShow;
    g_stDrvStruct.stProcFsCallback.version_store         = NULL;
    g_stDrvStruct.stProcFsCallback.debug_show            = _MI_IPU_IMPL_DebugShow;
    g_stDrvStruct.stProcFsCallback.debug_store           = _MI_IPU_IMPL_DebugStore;
    g_stDrvStruct.stProcFsCallback.time_stat_show        = _MI_IPU_IMPL_TimeStatShow;
    g_stDrvStruct.stProcFsCallback.time_stat_store       = _MI_IPU_IMPL_TimeStatStore;
    g_stDrvStruct.stProcFsCallback.monitor_bus_clk_show  = _MI_IPU_IMPL_MonitorBusClkShow;
    g_stDrvStruct.stProcFsCallback.monitor_bus_clk_store = _MI_IPU_IMPL_MonitorBusClkStore;
    g_stDrvStruct.stProcFsCallback.perf_timeout_show     = _MI_IPU_IMPL_PerfTimeoutShow;
    g_stDrvStruct.stProcFsCallback.perf_timeout_store    = _MI_IPU_IMPL_PerfTimeoutStore;
    g_stDrvStruct.stProcFsCallback.engine_timeout_show   = _MI_IPU_IMPL_EngineTimeoutShow;
    g_stDrvStruct.stProcFsCallback.engine_timeout_store  = _MI_IPU_IMPL_EngineTimeoutStore;

    g_miSysInternalApis.mi_sys_DebugInitMod(E_MI_MODULE_ID_IPU, &g_stDrvStruct.stProcFsCallback);
}

static MI_S32 _MI_IPU_IMPL_RequestCmdqService(void)
{
    MHAL_CMDQ_BufDescript_t    stCmdqBufDesp;
    MHAL_CMDQ_Apis_t *         pstCmdqApi;
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInterface;

    pstCmdqApi                       = MHAL_CMDQ_GetApis();
    stCmdqBufDesp.u32CmdqBufSize      = IPU_CMDQ_BUF_SIZE;
    stCmdqBufDesp.u32CmdqBufSizeAlign = IPU_CMDQ_BUF_ALIGN;
    pstCmdqInterface                 = pstCmdqApi->mhal_cmdq_GetSysCmdqService(0, &stCmdqBufDesp, FALSE);
    if (!pstCmdqInterface)
    {
        CamOsPrintf("fail to get cmdq service\n");
        return -1;
    }

    g_stDrvStruct.pIpuCmdqInterface = pstCmdqInterface;
    Hal_Ipu_UpdateDevPrivateData(pstCmdqInterface);

    return 0;
}

MI_S32 MI_IPU_IMPL_GetCmdqService(void)
{
    void *pCmdqInterface;

    Hal_Ipu_GetDevPrivateData(&pCmdqInterface);
    if (!pCmdqInterface)
    {
        return _MI_IPU_IMPL_RequestCmdqService();
    }

    return 0;
}

void MI_IPU_IMPL_PutCmdqService(void)
{
    if (g_stDrvStruct.pIpuCmdqInterface)
    {
        MHAL_CMDQ_GetApis()->mhal_cmdq_ReleaseSysCmdqService(0);
        Hal_Ipu_UpdateDevPrivateData(NULL);
        g_stDrvStruct.pIpuCmdqInterface = NULL;
    }
    else
    {
        Hal_Ipu_UpdateDevPrivateData(NULL);
    }
}

MI_S32 MI_IPU_IMPL_Init(ipu_dev_t **ppstIpuDev, IPU_Task_Struct_t **ppastTaskStruct, MI_IPU_drv_struct_t **ppstDrvStruct)
{
    int    i;
    int    prio;
    MI_S32 s32DevId;

    CamOsMemset(&g_stDrvStruct, 0, sizeof(g_stDrvStruct));

    CamOsTsemInit(&g_stDrvStruct.stDeviceLock.stDeviceTsem, 1);
    CamOsMutexInit(&g_stDrvStruct.stDeviceThread.stThreadMutex);
    CAM_OS_INIT_LIST_HEAD(&g_stDrvStruct.stDeviceThread.stThreadListHead);
    g_stDrvStruct.u32MonitorBusClkEn = 1;

    _MI_IPU_IMPL_LinuxInit();
    _MI_IPU_IMPL_ProcFsCallbackInit();

    *ppstDrvStruct = &g_stDrvStruct;
    MI_IPU_TASK_MappingChipTopIpuSpace(ppstIpuDev, ppastTaskStruct, &g_stDrvStruct);

    CamOsTsemInit(&g_stDrvStruct.stFreqInfo.freq_scaling_sem, 1);
    g_stDrvStruct.stFreqInfo.ipu_cur_freq      = IPU_DEFAULT_FREQ;
    g_stDrvStruct.stFreqInfo.ipu_max_safe_freq = IPU_MAX_FREQ;
    _MI_IPU_IMPL_ParseFreqVolTable();

    for (prio = 0; prio < TASK_PRIO_NUM; prio++)
    {
        CAM_OS_INIT_LIST_HEAD(&g_stDrvStruct.st_task_rq.astTaskList[prio]);
    }
    g_stDrvStruct.st_task_rq.s32FirstPrio     = TASK_PRIO_MAX;
    g_stDrvStruct.st_task_rq.pstFirstEntity   = NULL;
    g_stDrvStruct.st_task_rq.s32MaxRunningCnt = 0;
    CamOsSpinInit(&g_stDrvStruct.st_task_rq.stSpinlock);

    for (s32DevId = 0; s32DevId < IPU_CORE_NUM; s32DevId++)
    {
        CamOsSpinInit(&g_stDrvStruct.stIpuUtil.astSpinlock[s32DevId]);
    }

    if (g_perfMonitor)
    {
        _MI_IPU_IMPL_UpdateChnTimeConsumeRange(IPU_TIME_RANGE);
        CamOsTsemInit(&g_stDrvStruct.stChnTsem, 1);
    }

    CamOsTsemInit(&g_stDrvStruct.stPowerManage.stTsem, 1);
    CamOsTsemInit(&g_stDrvStruct.stSuspendQueueRecord.stTsem, 1);

    CamOsSpinInit(&gp_stSpinLockForInvokeCnt);

    MI_IPU_TASK_InitGlobalVar();
    CamOsMutexInit(&g_stDrvStruct.stChnIdMutex);
    for (s32DevId = 0; s32DevId < IPU_CORE_NUM; s32DevId++)
    {
        CamOsTsemInit(&g_stDrvStruct.stCoreSem.astVariablesem[s32DevId], 0);
        CamOsTsemInit(&g_stDrvStruct.stCoreSem.astResumeSem[s32DevId], 0);
        CamOsTsemInit(&g_stDrvStruct.stCoreSem.astTaskSem[s32DevId], 0);
    }

    for (i = 0; i < MI_IPU_MAX_CHN; i++)
    {
        CamOsRwsemInit(&g_stDrvStruct.astChnResRWsem[i]);
    }
    CamOsRwsemInit(&g_stDrvStruct.stDevResetRWsem);

    CamOsSpinInit(&g_stDrvStruct.stL3SizeManage.stSpinLock);
    CamOsTsemInit(&g_stDrvStruct.stAiispTestSem, 0);
    CamOsSpinInit(&g_stDrvStruct.stASAILock.stSpinLock);
    CamOsTsemInit(&g_stDrvStruct.stASAILock.stLockRegWMethod, 1);
    CamOsTsemInit(&g_stDrvStruct.stASAILock.stSem, 0);

    CamOsSpinInit(&g_stDrvStruct.stRingStatistic.stSpinLock);

    return 0;
}

MI_S32 MI_IPU_IMPL_Deinit(ipu_dev_t **ppstIpuDev)
{
    int    i;
    MI_S32 s32DevId;

    CamOsTsemDeinit(&g_stDrvStruct.stDeviceLock.stDeviceTsem);
    CamOsMutexDestroy(&g_stDrvStruct.stDeviceThread.stThreadMutex);

    if (g_stDrvStruct.stFreqInfo.ipu_opp_tb)
    {
        CamOsMemRelease(g_stDrvStruct.stFreqInfo.ipu_opp_tb);
        g_stDrvStruct.stFreqInfo.ipu_opp_tb = NULL;
    }

    MI_IPU_TASK_UnmapChipTopIpuSpace(ppstIpuDev, &g_stDrvStruct);

    CamOsTsemDeinit(&g_stDrvStruct.stFreqInfo.freq_scaling_sem);
    CamOsSpinDeinit(&g_stDrvStruct.st_task_rq.stSpinlock);

    for (s32DevId = 0; s32DevId < IPU_CORE_NUM; s32DevId++)
    {
        CamOsSpinDeinit(&g_stDrvStruct.stIpuUtil.astSpinlock[s32DevId]);
    }

    if (g_perfMonitor)
    {
        CamOsTsemDeinit(&g_stDrvStruct.stChnTsem);
    }

    CamOsTsemDeinit(&g_stDrvStruct.stPowerManage.stTsem);
    CamOsTsemDeinit(&g_stDrvStruct.stSuspendQueueRecord.stTsem);

    CamOsSpinDeinit(&gp_stSpinLockForInvokeCnt);

    MI_IPU_TASK_DeinitGlobalVar();
    CamOsMutexDestroy(&g_stDrvStruct.stChnIdMutex);
    for (s32DevId = 0; s32DevId < IPU_CORE_NUM; s32DevId++)
    {
        CamOsTsemDeinit(&g_stDrvStruct.stCoreSem.astVariablesem[s32DevId]);
        CamOsTsemDeinit(&g_stDrvStruct.stCoreSem.astResumeSem[s32DevId]);
        CamOsTsemDeinit(&g_stDrvStruct.stCoreSem.astTaskSem[s32DevId]);
    }

    for (i = 0; i < MI_IPU_MAX_CHN; i++)
    {
        CamOsRwsemDeinit(&g_stDrvStruct.astChnResRWsem[i]);
    }
    CamOsRwsemDeinit(&g_stDrvStruct.stDevResetRWsem);

    CamOsSpinDeinit(&g_stDrvStruct.stL3SizeManage.stSpinLock);
    CamOsTsemDeinit(&g_stDrvStruct.stAiispTestSem);
    CamOsSpinDeinit(&g_stDrvStruct.stASAILock.stSpinLock);
    CamOsTsemDeinit(&g_stDrvStruct.stASAILock.stLockRegWMethod);
    CamOsTsemDeinit(&g_stDrvStruct.stASAILock.stSem);

    CamOsSpinDeinit(&g_stDrvStruct.stRingStatistic.stSpinLock);

    _MI_IPU_IMPL_IpuLogClear();

    return 0;
}
