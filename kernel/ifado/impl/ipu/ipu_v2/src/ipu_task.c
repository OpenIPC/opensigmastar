#include "MsTypes.h"
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "mi_ipu_datatype.h"
#include "mi_sys_datatype.h"
#include "../../../../interface/include/ipu/hal_ipu_private.h"
#include "../../../../interface/include/ipu/hal_ipu_public.h"
#include "../../../../interface/include/ipu/ipu_debug.h"
#include "../../../../interface/include/ipu/ipu_run_queue.h"
#include "../../../../interface/include/ipu/ipu_task.h"
#include "../../../../interface/include/sys/mi_sys_internal.h"

#define IPU_CHIPTOP_BASE 0x1F000000
#define IPU_CHIPTOP_SIZE 0x300000
#define IPU_REG_BASE     0x18000000
#define IPU_RISCV_IRQ    0x1360010

#define IPU_CORE_NUM      1
#define IPU_VAR_GROUP_NUM 4
#define IPU_BATCH_GRP_NUM 10

#define IPU_VARIABLE_NAME "ipu_variable"
#define IPU_VARIABLE_TRY  4
#define IPU_CANCEL_WAKEN  0x400
#define IPU_TASK_DEQUEUED 0x100

#define VARIABLE_SEM_DOWN 0
#define VARIABLE_SEM_UP   1

#define CANCEL_STAGE_NONE   -1
#define CANCEL_STAGE_WAIT   0
#define CANCEL_STAGE_POSTED 1

#define E_IPU_ERR_NO_MEMORY        4
#define E_IPU_ERR_VARIABLE_MEMORY  5
#define E_IPU_ERR_TIMEOUT          7
#define E_IPU_ERR_VARIABLE_SIZE    9
#define E_IPU_ERR_DEV_NOT_LOCKED   21
#define E_IPU_ERR_FAILED           25
#define E_IPU_ERR_DEV_SHUTDOWN     32
#define E_IPU_ERR_RESET_DESTROYED  33
#define E_IPU_ERR_HAS_DESTROYED    34
#define E_IPU_ERR_NO_AVAILABLE_IPU 35
#define E_IPU_ERR_HANG             41
#define E_IPU_ERR_INTERRUPTED      55
#define E_IPU_ERR_CANCELED         56
#define E_IPU_ERR_CANCEL_NOT_FOUND 57

extern int perfMonitor;

MI_S32 MI_IPU_Invoke_Done(Riscv_Msg_t *pstMsg);
void   invoke_done_notify_cpu(uint32_t dev_id);
int    hal_ipudone_to_riscv_isr(uint32_t dev_id);

static MI_IPU_drv_struct *    pgstDrvStruct;
static MI_IPU_task_rq *       pst_task_rq;
static MI_IPU_LFW_Global_Var_t g_stGlobalVar;
static IPU_DevInfo_t          gastDevInfo[IPU_CORE_NUM];
static ipu_dev_t              gstIpuDev;
static MI_IPU_LFW_Dev_t *     g_pstLfwDev[IPU_CORE_NUM];
static IPU_Task_t             gastTask[IPU_CORE_NUM];

static MI_S32 _MI_IPU_Get_TaskBlock(MI_U32 u32DevId, MI_IPU_LFW_Dev_t *pstLfwDev)
{
    pstLfwDev->pstTaskStruct = pgstDrvStruct->paTaskStruct[u32DevId];
    return 0;
}

static void _MI_IPU_Copy_IpuLog_Param(ipu_log_param *pDest, ipu_log_param *pSrc)
{
    int i;

    pDest->u32IpuLogEnable   = pSrc->u32IpuLogEnable;
    pDest->ipu_ctrl_crc_cfg  = pSrc->ipu_ctrl_crc_cfg;
    pDest->ipu_cctrl_crc_cfg = pSrc->ipu_cctrl_crc_cfg;
    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        pDest->addr_param[i].addr              = pSrc->addr_param[i].addr;
        pDest->addr_param[i].size              = pSrc->addr_param[i].size;
        pDest->addr_param[i].used_size         = pSrc->addr_param[i].used_size;
        pDest->corectrl_log_param[i].addr      = pSrc->corectrl_log_param[i].addr;
        pDest->corectrl_log_param[i].size      = pSrc->corectrl_log_param[i].size;
        pDest->corectrl_log_param[i].used_size = pSrc->corectrl_log_param[i].used_size;
    }
}

static MI_BOOL _MI_IPU_ResumeTaskEntity_Status(MI_U32 u32DevId)
{
    return CAM_OS_READ_ONCE(pgstDrvStruct->stDevInfo.abResumeTask[u32DevId]);
}

static void _MI_IPU_Need_ResumeTaskEntity(MI_U32 u32DevId)
{
    CAM_OS_WRITE_ONCE(pgstDrvStruct->stDevInfo.abResumeTask[u32DevId], TRUE);
}

static void _MI_IPU_CopyModelInfo(IPU_Model_Info_t *pDest, MI_IPU_Drv_Model_Info_t *pSrc, MI_U32 u32BatchModeIndex)
{
    pDest->u8ChnId               = pSrc->u8ChnId;
    pDest->u8Valid               = pSrc->u8Valid;
    pDest->u8IpuAffinity         = pSrc->u8IpuAffinity;
    pDest->u8HeavyTask           = pSrc->u8HeavyTask;
    pDest->u32ModelPhyAddr       = pSrc->u32ModelPhyAddr;
    pDest->u32ModelSize          = pSrc->u32ModelSize;
    pDest->u32IpuFwPhyAddrExt    = pSrc->u32IpuFwPhyAddrExt;
    pDest->u32IpuFwSize          = pSrc->u32IpuFwSize;
    pDest->u32SwdispDataPhyAddr  = pSrc->u32SwdispDataPhyAddr;
    pDest->u32SwdispDataSize     = pSrc->u32SwdispDataSize;
    pDest->au32OfflineCmdAddr[0] = pSrc->au32OfflineCmdAddr[u32BatchModeIndex];
    pDest->au32OfflineCmdSize[0] = pSrc->au32OfflineCmdSize[u32BatchModeIndex];
    pDest->au32MmuCfgAddr[0]     = pSrc->au32MmuCfgAddr[u32BatchModeIndex];
    pDest->au32MmuCfgSize[0]     = pSrc->au32MmuCfgSize[u32BatchModeIndex];
}

static void _MI_IPU_ClearVariableBuffer(MI_U32 u32VarAddr, MI_U32 u32NonStackSize, MI_U32 u32StackSize)
{
    MI_PHY u64VarAddr      = (MI_PHY)u32VarAddr << 4;
    MI_PHY u64VarAddrAlign = u64VarAddr & ~(MI_PHY)0xfff;
    void * pVirtAddrAlign;

    if (u32NonStackSize || u32StackSize)
    {
        pVirtAddrAlign = g_mi_sys_internal_apis.mi_sys_Vmap(u64VarAddrAlign, u32NonStackSize + u32StackSize + (u64VarAddr - u64VarAddrAlign), FALSE);
        if (!pVirtAddrAlign)
        {
            CamOsPrintf("Error: fail to map varibale buffer 0x%llx size %u\n", u64VarAddr, u32NonStackSize + u32StackSize);
            return;
        }
        CamOsMemset(pVirtAddrAlign + (u64VarAddr - u64VarAddrAlign), 0, u32NonStackSize + u32StackSize);
        g_mi_sys_internal_apis.mi_sys_UnVmap(pVirtAddrAlign);
    }
}

static void _MI_IPU_Wait_FreeCore(MI_U32 u32DevId)
{
    CamOsTsemDown(&pgstDrvStruct->stCoreSem.astTaskSem[u32DevId]);
}

static void __MI_IPU_VariableSem(MI_U32 u32DevId, MI_U32 op)
{
    if (op == VARIABLE_SEM_DOWN)
        CamOsTsemDown(&pgstDrvStruct->stCoreSem.astVariablesem[u32DevId]);
    else
        CamOsTsemUp(&pgstDrvStruct->stCoreSem.astVariablesem[u32DevId]);
}

static void _MI_IPU_Suspend_UpdateVariable(MI_U32 u32DevId)
{
    __MI_IPU_VariableSem(u32DevId, VARIABLE_SEM_DOWN);
}

static void _MI_IPU_Resume_UpdateVariable(MI_U32 u32DevId)
{
    __MI_IPU_VariableSem(u32DevId, VARIABLE_SEM_UP);
}

static void _MI_IPU_ResumeTaskEntity(MI_U32 u32DevId)
{
    CAM_OS_WRITE_ONCE(pgstDrvStruct->stDevInfo.abResumeTask[u32DevId], FALSE);
    _MI_IPU_Resume_UpdateVariable(u32DevId);
}

static void _MI_IPU_FreeCore(MI_U32 u32DevId)
{
    CamOsTsemUp(&pgstDrvStruct->stCoreSem.astTaskSem[u32DevId]);
}

static MI_S32 _MI_IPU_Init_IpuCore(MI_U32 u32DevId)
{
    if (!pgstDrvStruct->bIpuTopInit)
    {
        if (!pgstDrvStruct->u32ReleaseDla)
        {
            pgstDrvStruct->u32ReleaseDla = 1;
            Hal_Ipu_ChipTopReleaseDla((unsigned long)pgstDrvStruct->pChipTopSpace);
            CamOsUsDelay(10);
            Hal_Ipu_DisableIsoEn((unsigned long)pgstDrvStruct->pChipTopSpace);
        }
        Hal_Ipu_ChipTopPowerOn((unsigned long)pgstDrvStruct->pChipTopSpace);
        pgstDrvStruct->bIpuTopInit = TRUE;
    }

    if (u32DevId != 0)
    {
        CamOsPrintf("Error: do not support ipu%u\n", u32DevId);
        return E_IPU_ERR_FAILED;
    }

    if (!pgstDrvStruct->bIpuCoreInit[0])
    {
        Hal_Ipu_PowerOnByCore(u32DevId, (unsigned long)pgstDrvStruct->pChipTopSpace);
        pgstDrvStruct->bIpuCoreInit[0] = TRUE;
    }

    return 0;
}

static void _MI_IPU_Enable_IpuTask(MI_U32 u32DevId)
{
    update_task_queue(pst_task_rq, u32DevId, 1);
}

static void _MI_IPU_Disable_IpuTask(MI_U32 u32DevId)
{
    if (update_task_queue(pst_task_rq, u32DevId, 0) == 2)
        _MI_IPU_Wait_FreeCore(u32DevId);
}

static void _MI_IPU_Suspend_IpuTask(MI_U32 u32DevId)
{
    if (suspend_task_queue(pst_task_rq, u32DevId) == 2)
        _MI_IPU_Suspend_UpdateVariable(u32DevId);
}

static void _MI_IPU_Resume_IpuTask(MI_U32 u32DevId)
{
    resume_task_queue(pst_task_rq, u32DevId);
    if (_MI_IPU_ResumeTaskEntity_Status(u32DevId) == TRUE)
        _MI_IPU_ResumeTaskEntity(u32DevId);
}

static MI_S32 _MI_IPU_IncreaseVariable(MI_IPU_VarParam_t *pstVarParam)
{
    MI_U32            u32DevId              = pstVarParam->u32DevId;
    MI_U32            u32VariableGroup      = pstVarParam->u32VariableGroup;
    MI_U32            u32MaxVariableBufSize = pstVarParam->u32MaxVariableBufSize;
    MI_IPU_DevInfo_t *pstDevInfo            = &pgstDrvStruct->stDevInfo;
    MI_U32            u32CurrentOwner;
    MI_PHY            u64PhyAddr;
    MI_U8             au8Str[32];
    MI_U32            u32Try = IPU_VARIABLE_TRY;

    if (u32MaxVariableBufSize > pstDevInfo->au32MaxVariableSize[u32DevId])
    {
        _MI_IPU_Suspend_IpuTask(u32DevId);

        u32CurrentOwner = pstDevInfo->au32VariableOwner[u32DevId];
        u64PhyAddr      = pstDevInfo->astVariableGroupInfo[u32CurrentOwner].astVarInfo[u32DevId].u64VariableAddr;
        if (pstDevInfo->au32MaxVariableSize[u32DevId]
            != pstDevInfo->astVariableGroupInfo[u32CurrentOwner].astVarInfo[u32DevId].u32MaxVariableBufSize)
            CamOsPrintf("Error: increase variable info is wrong, %u %u\n", pstDevInfo->au32MaxVariableSize[u32DevId],
                        pstDevInfo->astVariableGroupInfo[u32CurrentOwner].astVarInfo[u32DevId].u32MaxVariableBufSize);

        if (u64PhyAddr)
        {
            g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapFree(pgstDrvStruct->ipuSysDrvHandle, -1, u64PhyAddr);
            pstDevInfo->astVariableGroupInfo[u32CurrentOwner].astVarInfo[u32DevId].u64VariableAddr = 0;
        }

        CamOsSnprintf((char *)au8Str, sizeof(au8Str), "%s_%d", IPU_VARIABLE_NAME, u32DevId);
        while (u32Try)
        {
            if (!g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapAlloc(pgstDrvStruct->ipuSysDrvHandle, -1, NULL, au8Str,
                                                                      u32MaxVariableBufSize, &u64PhyAddr, TRUE))
                break;
            CamOsPrintf("try to increase ipu variable\n");
            CamOsMsSleep(100);
            u32Try--;
        }

        if (!u32Try)
        {
            CamOsPrintf("Error: out of memory when increase variable, size %u %u\n", pstDevInfo->au32MaxVariableSize[u32DevId],
                        u32MaxVariableBufSize);
            u64PhyAddr = 0;
            if (pstDevInfo->au32MaxVariableSize[u32DevId]
                && g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapAlloc(pgstDrvStruct->ipuSysDrvHandle, -1, NULL, au8Str,
                                                                        pstDevInfo->au32MaxVariableSize[u32DevId], &u64PhyAddr, TRUE))
            {
                u64PhyAddr                                = 0;
                pstDevInfo->au32MaxVariableSize[u32DevId] = 0;
            }
            pstDevInfo->astVariableGroupInfo[u32CurrentOwner].astVarInfo[u32DevId].u64VariableAddr       = u64PhyAddr;
            pstDevInfo->astVariableGroupInfo[u32CurrentOwner].astVarInfo[u32DevId].u32MaxVariableBufSize = pstDevInfo->au32MaxVariableSize[u32DevId];
            _MI_IPU_Resume_IpuTask(u32DevId);
            return E_IPU_ERR_VARIABLE_MEMORY;
        }

        pstDevInfo->au32MaxVariableSize[u32DevId] = u32MaxVariableBufSize;
        if (pstDevInfo->au32VariableOwner[u32DevId] != u32VariableGroup)
            pstDevInfo->au32VariableOwner[u32DevId] = u32VariableGroup;
        pstDevInfo->astVariableGroupInfo[u32VariableGroup].astVarInfo[u32DevId].u32MaxVariableBufSize = u32MaxVariableBufSize;
        pstDevInfo->astVariableGroupInfo[u32VariableGroup].astVarInfo[u32DevId].u64VariableAddr       = u64PhyAddr;

        _MI_IPU_Resume_IpuTask(u32DevId);
    }
    else if (u32MaxVariableBufSize > pstDevInfo->astVariableGroupInfo[u32VariableGroup].astVarInfo[u32DevId].u32MaxVariableBufSize)
    {
        pstDevInfo->astVariableGroupInfo[u32VariableGroup].astVarInfo[u32DevId].u32MaxVariableBufSize = u32MaxVariableBufSize;
    }

    pstDevInfo->astVariableGroupInfo[u32VariableGroup].as32VariableRefCnt[u32DevId]++;

    return 0;
}

static MI_S32 _MI_IPU_DecreaseVariable(MI_IPU_VarParam_t *pstVarParam)
{
    MI_U32            u32DevId         = pstVarParam->u32DevId;
    MI_U32            u32VariableGroup = pstVarParam->u32VariableGroup;
    MI_IPU_DevInfo_t *pstDevInfo       = &pgstDrvStruct->stDevInfo;
    MI_U32            u32CurrentOwner  = 0;
    MI_U32            u32MaxSize       = 0;
    MI_PHY            u64PhyAddr;
    MI_U8             au8Str[32];
    MI_U32            u32Try = IPU_VARIABLE_TRY;
    int               i;

    if (pstDevInfo->astVariableGroupInfo[u32VariableGroup].as32VariableRefCnt[u32DevId] <= 0)
        return 0;

    pstDevInfo->astVariableGroupInfo[u32VariableGroup].as32VariableRefCnt[u32DevId]--;
    if (pstDevInfo->astVariableGroupInfo[u32VariableGroup].as32VariableRefCnt[u32DevId]
        || pstDevInfo->au32VariableOwner[u32DevId] != u32VariableGroup)
        return 0;

    _MI_IPU_Suspend_IpuTask(u32DevId);

    for (i = 0; i < IPU_VAR_GROUP_NUM; i++)
    {
        if (pstDevInfo->astVariableGroupInfo[i].as32VariableRefCnt[u32DevId]
            && pstDevInfo->astVariableGroupInfo[i].astVarInfo[u32DevId].u32MaxVariableBufSize > u32MaxSize)
        {
            u32MaxSize      = pstDevInfo->astVariableGroupInfo[i].astVarInfo[u32DevId].u32MaxVariableBufSize;
            u32CurrentOwner = i;
        }
    }

    u64PhyAddr = pstDevInfo->astVariableGroupInfo[u32VariableGroup].astVarInfo[u32DevId].u64VariableAddr;
    if (pstDevInfo->au32MaxVariableSize[u32DevId]
        != pstDevInfo->astVariableGroupInfo[u32VariableGroup].astVarInfo[u32DevId].u32MaxVariableBufSize)
        CamOsPrintf("Error: decrease variable info is wrong, %u %u\n", pstDevInfo->au32MaxVariableSize[u32DevId],
                    pstDevInfo->astVariableGroupInfo[u32VariableGroup].astVarInfo[u32DevId].u32MaxVariableBufSize);

    if (u64PhyAddr)
    {
        g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapFree(pgstDrvStruct->ipuSysDrvHandle, -1, u64PhyAddr);
        u64PhyAddr                                                                              = 0;
        pstDevInfo->astVariableGroupInfo[u32VariableGroup].astVarInfo[u32DevId].u64VariableAddr = 0;
    }
    pstDevInfo->astVariableGroupInfo[u32VariableGroup].astVarInfo[u32DevId].u32MaxVariableBufSize = 0;

    if (u32MaxSize)
    {
        CamOsSnprintf((char *)au8Str, sizeof(au8Str), "%s_%d", IPU_VARIABLE_NAME, u32DevId);
        while (u32Try)
        {
            if (!g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapAlloc(pgstDrvStruct->ipuSysDrvHandle, -1, NULL, au8Str, u32MaxSize,
                                                                      &u64PhyAddr, TRUE))
                break;
            CamOsPrintf("try to decrease ipu variable\n");
            CamOsMsSleep(100);
            u32Try--;
        }

        if (!u32Try)
        {
            CamOsPrintf("Error: out of memory when decrease variable, size %u %u\n", pstDevInfo->au32MaxVariableSize[u32DevId], u32MaxSize);
            pstDevInfo->au32MaxVariableSize[u32DevId] = 0;
            pstDevInfo->au32VariableOwner[u32DevId]   = u32VariableGroup;
            _MI_IPU_Resume_IpuTask(u32DevId);
            return E_IPU_ERR_VARIABLE_MEMORY;
        }
    }

    pstDevInfo->au32MaxVariableSize[u32DevId]                                              = u32MaxSize;
    pstDevInfo->au32VariableOwner[u32DevId]                                                = u32CurrentOwner;
    pstDevInfo->astVariableGroupInfo[u32CurrentOwner].astVarInfo[u32DevId].u64VariableAddr = u64PhyAddr;

    _MI_IPU_Resume_IpuTask(u32DevId);

    return 0;
}

static MI_S32 _MI_IPU_ScaleVariable(MI_IPU_VarParam_t *pstVarParam)
{
    if (pstVarParam->bCreate == TRUE)
        return _MI_IPU_IncreaseVariable(pstVarParam);

    return _MI_IPU_DecreaseVariable(pstVarParam);
}

static void _MI_IPU_Shutdown_IpuCore(MI_U32 u32DevId, E_DestroyDev_Type type)
{
    Hal_Ipu_DisableIpu(u32DevId);
    Hal_Ipu_PowerOffByCore(u32DevId, (unsigned long)pgstDrvStruct->pChipTopSpace, type == E_DestroyDev_Shutdown);
}

static void _MI_IPU_Record_SuspendQueue_Process(MI_U32 u32DevId)
{
    if (u32DevId >= IPU_CORE_NUM)
    {
        CamOsPrintf("u32DevId=%u is wrong when record suspend queue process\n", u32DevId);
        return;
    }

    CamOsTsemDown(&pgstDrvStruct->stSuspendQueueRecord.stTsem);
    pgstDrvStruct->stSuspendQueueRecord.atgid[u32DevId] = CamOsThreadGetPID();
    CamOsTsemUp(&pgstDrvStruct->stSuspendQueueRecord.stTsem);
}

static MI_U64 _MI_IPU_Get_IpuTime(MI_U64 u64Cycle)
{
    MI_U64 u64Rem;
    MI_U64 u64Time;

    u64Time = CamOsMathDivU64(u64Cycle, pgstDrvStruct->stFreqInfo.ipu_cur_freq, &u64Rem);
    if (u64Rem > 5)
        u64Time++;

    return u64Time;
}

static void _MI_IPU_UpdateChnTimeConsumeStat(MI_U32 u32ChnId, MI_U64 u64ConsumeUs)
{
    MI_IPU_CHN_TimeConsume_t *pstTimeConsume = &pgstDrvStruct->pastCHN[u32ChnId]->stTimeConsume;
    CamOsTimespec_t           tv;
    MI_U32                    u32Interval = 0;
    MI_U64                    u64Rem;

    CamOsSpinLock(&pstTimeConsume->stSpinlock);
    CamOsGetMonotonicTime(&tv);

    if (pstTimeConsume->u64Total)
        u32Interval = (tv.nSec - pstTimeConsume->tv.nSec) * 1000 + (tv.nNanoSec - pstTimeConsume->tv.nNanoSec) / 1000000;

    if (!pstTimeConsume->u64Total || u32Interval > pgstDrvStruct->u32ChnTimeConsumeRange)
    {
        pstTimeConsume->u64Total = u64ConsumeUs;
        pstTimeConsume->u32Cnt   = 1;
        pstTimeConsume->u64Avg   = u64ConsumeUs;
        pstTimeConsume->u64Min   = u64ConsumeUs;
        pstTimeConsume->u64Max   = u64ConsumeUs;
        pstTimeConsume->tv       = tv;
    }
    else
    {
        pstTimeConsume->u64Total += u64ConsumeUs;
        pstTimeConsume->u32Cnt++;
        pstTimeConsume->u64Avg = CamOsMathDivU64(pstTimeConsume->u64Total, pstTimeConsume->u32Cnt, &u64Rem);
        if (u64ConsumeUs < pstTimeConsume->u64Min)
            pstTimeConsume->u64Min = u64ConsumeUs;
        else if (u64ConsumeUs > pstTimeConsume->u64Max)
            pstTimeConsume->u64Max = u64ConsumeUs;
    }
    CamOsSpinUnlock(&pstTimeConsume->stSpinlock);
}

static void _MI_IPU_Record_Util(MI_U32 u32DevId, MI_U32 u32HeavyTask, MI_U64 u64Cycle, MI_U32 u32ChnId)
{
    MI_U64 u64ConsumeUs = _MI_IPU_Get_IpuTime(u64Cycle);
    int    i;

    if (u32HeavyTask)
    {
        for (i = 0; i < IPU_CORE_NUM; i++)
        {
            CamOsSpinLock(&pgstDrvStruct->stIpuUtil.astSpinlock[i]);
            pgstDrvStruct->stIpuUtil.au64IpuUtil[i] += u64ConsumeUs;
            CamOsSpinUnlock(&pgstDrvStruct->stIpuUtil.astSpinlock[i]);
        }
    }
    else
    {
        CamOsSpinLock(&pgstDrvStruct->stIpuUtil.astSpinlock[u32DevId]);
        pgstDrvStruct->stIpuUtil.au64IpuUtil[u32DevId] += u64ConsumeUs;
        CamOsSpinUnlock(&pgstDrvStruct->stIpuUtil.astSpinlock[u32DevId]);
    }

    if (perfMonitor)
        _MI_IPU_UpdateChnTimeConsumeStat(u32ChnId, u64ConsumeUs);
}

static void _MI_IPU_Earse_SuspendQueue_Process(MI_U32 u32DevId)
{
    CamOsTsemDown(&pgstDrvStruct->stSuspendQueueRecord.stTsem);
    pgstDrvStruct->stSuspendQueueRecord.atgid[0] = 0;
    CamOsTsemUp(&pgstDrvStruct->stSuspendQueueRecord.stTsem);
}

static void get_dma_mem_stat(uint32_t u32DevId, IPU_WORK_MODE_TYPE eWorkMode, IPU_DmaStat_t *pstDmaStat)
{
    ipu_dev_param stDevParam;
    uint32_t      u32BwRead  = 0;
    uint32_t      u32BwWrite = 0;

    stDevParam.work_mode = eWorkMode;
    stDevParam.dev_id    = u32DevId;
    Hal_Ipu_DmaGetEmiStatisticsByMonitorBus(&stDevParam, &u32BwRead, &u32BwWrite);
    pstDmaStat->u32BwRead  = u32BwRead;
    pstDmaStat->u32BwWrite = u32BwWrite;
}

void MI_IPU_Init_GlobalVar(void)
{
    int i;

    CamOsMemset(&g_stGlobalVar, 0, sizeof(g_stGlobalVar));

    for (i = 0; i < IPU_CORE_NUM; i++)
        CamOsTsemInit(&g_stGlobalVar.stIpuUnlockTsem[i], 0);

    CamOsTsemInit(&g_stGlobalVar.stGlobalFifoWait.stWaitFifoSem, 0);

    for (i = 0; i < E_DevInUse_Max; i++)
        CamOsTsemInit(&g_stGlobalVar.astDevInUseTsem[i], 1);

    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        CamOsSpinInit(&g_stGlobalVar.stWaitTaskStruct[i].stWaitTaskDoneLock);
        CAM_OS_INIT_LIST_HEAD(&g_stGlobalVar.stWaitTaskStruct[i].stWaitTaskDoneList);
    }

    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        CamOsTsemInit(&g_stGlobalVar.astShutdownParam[i].stShutdownTsem, 0);
        g_stGlobalVar.astShutdownParam[i].flag = 0;
    }

    CamOsTsemInit(&g_stGlobalVar.astCancelTask.tCancelTask, 1);
    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        CamOsTsemInit(&g_stGlobalVar.astCancelTask.tWaitRiscvDone[i], 0);
        CamOsTsemInit(&g_stGlobalVar.astCancelTask.tSem[i], 1);
    }
}

void MI_IPU_Deinit_GlobalVar(void)
{
    int i;

    for (i = 0; i < IPU_CORE_NUM; i++)
        CamOsTsemDeinit(&g_stGlobalVar.stIpuUnlockTsem[i]);

    CamOsTsemDeinit(&g_stGlobalVar.stGlobalFifoWait.stWaitFifoSem);

    for (i = 0; i < E_DevInUse_Max; i++)
        CamOsTsemDeinit(&g_stGlobalVar.astDevInUseTsem[i]);

    for (i = 0; i < IPU_CORE_NUM; i++)
        CamOsSpinDeinit(&g_stGlobalVar.stWaitTaskStruct[i].stWaitTaskDoneLock);

    for (i = 0; i < IPU_CORE_NUM; i++)
        CamOsTsemDeinit(&g_stGlobalVar.astShutdownParam[i].stShutdownTsem);

    CamOsTsemDeinit(&g_stGlobalVar.astCancelTask.tCancelTask);
    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        CamOsTsemDeinit(&g_stGlobalVar.astCancelTask.tWaitRiscvDone[i]);
        CamOsTsemDeinit(&g_stGlobalVar.astCancelTask.tSem[i]);
    }
}

void MI_IPU_DevInUse_Lock(E_DevInUse_Type type)
{
    CamOsTsemDown(&g_stGlobalVar.astDevInUseTsem[type]);
}

void MI_IPU_DevInUse_Unlock(E_DevInUse_Type type)
{
    CamOsTsemUp(&g_stGlobalVar.astDevInUseTsem[type]);
}

void MI_IPU_Mapping_Riu_ChipTop_IPU_Space(ipu_dev_t **ppstIpuDev, IPU_Task_Struct_t **ppastTaskStruct, MI_IPU_drv_struct *pstDrvStruct)
{
    int i;

    pstDrvStruct->pChipTopSpace = CamOsIoremap(IPU_CHIPTOP_BASE, IPU_CHIPTOP_SIZE);
    pstDrvStruct->pIpuSpace     = (void *)IPU_REG_BASE;

    for (i = 0; i < IPU_CORE_NUM; i++)
        pstDrvStruct->paTaskStruct[i] = &gastDevInfo[i];

    Hal_Ipu_DevInit(pstDrvStruct->pIpuSpace, pstDrvStruct->pChipTopSpace);

    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        gstIpuDev.ccif_ctrl_block[i].p_ctrl        = NULL;
        gstIpuDev.ccif_ctrl_block[i].p_perf_tuning = NULL;
        gstIpuDev.p_riscv_remap_group0[i]          = NULL;
        gstIpuDev.p_riscv_remap_group1[i]          = NULL;
        gstIpuDev.riscv_reg[i].riscv_pc_info       = NULL;
        gstIpuDev.ipu_riscv_irq[i].ipu_int_irq     = pstDrvStruct->pIpuSpace + IPU_RISCV_IRQ;
        gstIpuDev.ipu_riscv_irq[i].int_irq         = NULL;
    }
    gstIpuDev.p_ipu_hw_sema   = NULL;
    gstIpuDev.p_ipu_dummy_reg = NULL;

    *ppstIpuDev      = &gstIpuDev;
    pgstDrvStruct    = pstDrvStruct;
    pst_task_rq      = &pstDrvStruct->st_task_rq;
    *ppastTaskStruct = pstDrvStruct->paTaskStruct[0];
}

void MI_IPU_Unmap_ChipTop_IPU_Space(ipu_dev_t **ppstIpuDev, MI_IPU_drv_struct *pstDrvStruct)
{
    Hal_Ipu_DevDeinit();
    MI_IPU_Iounmap_Wrapper(pstDrvStruct->pChipTopSpace);
    *ppstIpuDev = &gstIpuDev;
}

void MI_IPU_Shutdown_SysTop(void)
{
    Hal_Ipu_ChipTopPowerOff((unsigned long)pgstDrvStruct->pChipTopSpace);
}

void MI_IPU_SaveDevPower(MI_U32 u32Mask, MI_BOOL bUnlock)
{
    MI_IPU_PowerManage_t *pstPowerManage;
    MI_U32                u32Online;
    int                   i;

    if (!u32Mask)
        return;

    CamOsTsemDown(&pgstDrvStruct->stPowerManage.stTsem);
    pstPowerManage          = &pgstDrvStruct->stPowerManage;
    pstPowerManage->aTid[0] = CamOsThreadGetID();
    u32Online               = pstPowerManage->u32Online;

    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        if (!(u32Mask & (1 << i)))
            continue;

        if (pstPowerManage->u32Lock & (1 << i))
        {
            if (bUnlock != TRUE)
                continue;
            pstPowerManage->u32Lock &= ~(1 << i);
        }
        pstPowerManage->u32Online &= ~(1 << i);
    }

    if (u32Online && !pstPowerManage->u32Online)
        Hal_Ipu_TopClockOff((unsigned long)pgstDrvStruct->pChipTopSpace);
    CamOsTsemUp(&pgstDrvStruct->stPowerManage.stTsem);
}

void MI_IPU_RestoreDevPower(MI_U32 u32Mask, MI_BOOL bLock)
{
    MI_IPU_PowerManage_t *pstPowerManage;
    int                   i;

    if (!u32Mask)
        return;

    CamOsTsemDown(&pgstDrvStruct->stPowerManage.stTsem);
    pstPowerManage          = &pgstDrvStruct->stPowerManage;
    pstPowerManage->aTid[1] = CamOsThreadGetID();

    if (!pstPowerManage->u32Online)
        Hal_Ipu_TopClockOn((unsigned long)pgstDrvStruct->pChipTopSpace);

    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        if (!(u32Mask & (1 << i)))
            continue;

        pstPowerManage->u32Online |= 1 << i;
        if (bLock == TRUE)
            pstPowerManage->u32Lock |= 1 << i;
    }
    CamOsTsemUp(&pgstDrvStruct->stPowerManage.stTsem);
}

static MI_S32 _MI_IPU_Stop_Ipu(MI_U64 u64TaskId)
{
    CancelTask_t *pstCurTask = g_pstLfwDev[0] ? &g_pstLfwDev[0]->stCurTask : NULL;
    MI_S32        s32Ret     = 0;

    CamOsTsemDown(&g_stGlobalVar.astCancelTask.tSem[0]);
    if (u64TaskId != (MI_U64)-1 && pstCurTask && u64TaskId == pstCurTask->u64TaskId)
    {
        MI_IPU_RestoreDevPower(1, TRUE);
        Hal_Ipu_TriggerEndTask(0);
        if (CamOsTsemTimedDown(&g_stGlobalVar.astCancelTask.tWaitRiscvDone[0], 3000))
        {
            CamOsPrintf("[%d]stop task timeout\n", CamOsThreadGetID());
            s32Ret = E_IPU_ERR_FAILED;
        }
        MI_IPU_SaveDevPower(1, TRUE);
    }
    CamOsTsemUp(&g_stGlobalVar.astCancelTask.tSem[0]);

    return s32Ret;
}

void MI_IPU_Update_IpuLog_Param(ipu_log_param *pIpuLogParam)
{
    int i;

    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        if (g_pstLfwDev[i])
            _MI_IPU_Copy_IpuLog_Param(&g_pstLfwDev[i]->pstTaskStruct->stDevInfo.ipu_log_param, pIpuLogParam);
    }
}

void MI_IPU_Update_SerialMode(MI_U32 u32SerialMode)
{
    int i;

    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        if (g_pstLfwDev[i])
            g_pstLfwDev[i]->pstTaskStruct->stDevInfo.u32SerialMode = u32SerialMode;
    }
}

MI_S32 MI_IPU_Create_Dev(MI_U32 u32DevId, MI_IPU_InitParam_t *pstInitParam, MI_U32 u32TaskDepth, MI_U32 u32TaskDepth_RT)
{
    MI_IPU_LFW_Dev_t *pstLfwDev = g_pstLfwDev[u32DevId];
    MI_IPU_VarParam_t stVarParam;
    MI_S32            s32Ret;

    CamOsMemset(&stVarParam, 0, sizeof(stVarParam));
    stVarParam.u32VariableGroup      = pstInitParam->u32VariableGroup;
    stVarParam.u32MaxVariableBufSize = pstInitParam->u32MaxVariableBufSize;
    stVarParam.u32DevId              = u32DevId;
    stVarParam.bCreate               = TRUE;

    if (pstLfwDev)
        return _MI_IPU_ScaleVariable(&stVarParam);

    if (!u32TaskDepth)
    {
        CamOsPrintf("do not allow task depth to be 0\n");
        return -1;
    }

    pstLfwDev = CamOsMemCalloc(1, sizeof(MI_IPU_LFW_Dev_t));
    if (!pstLfwDev)
    {
        CamOsPrintf("fail to allocate memory for ipu channel\n");
        return E_IPU_ERR_NO_MEMORY;
    }

    if (_MI_IPU_Get_TaskBlock(u32DevId, pstLfwDev))
    {
        CamOsPrintf("fail to create task block for device %u\n", u32DevId);
        CamOsMemRelease(pstLfwDev);
        return -1;
    }
    _MI_IPU_Init_IpuCore(u32DevId);

    CamOsMemset(&pstLfwDev->pstTaskStruct->stDevInfo, 0, sizeof(IPU_Dev_Info_t));
    pstLfwDev->pstTaskStruct->stDevInfo.u32DevId = u32DevId;
    _MI_IPU_Copy_IpuLog_Param(&pstLfwDev->pstTaskStruct->stDevInfo.ipu_log_param, &pgstDrvStruct->ipu_log_param);
    pstLfwDev->pstTaskStruct->stDevInfo.u32SerialMode = pgstDrvStruct->u32SerialMode;

    pstLfwDev->u32FifoDepth          = u32TaskDepth;
    pstLfwDev->u32FifoDepth_RT       = u32TaskDepth_RT;
    pstLfwDev->u64TaskId             = 0;
    pstLfwDev->u32DevId              = u32DevId;
    pstLfwDev->u64TaskCnt            = 0;
    pstLfwDev->u32Reset              = 0;
    pstLfwDev->u64TaskCnt_RT         = 0;
    pstLfwDev->stCurTask.u32ThreadId = 0;
    pstLfwDev->stCurTask.u32ChnId    = 0;
    pstLfwDev->stCurTask.u64TaskId   = -1;

    pgstDrvStruct->u32IpuAliveStatus |= 1 << u32DevId;
    pgstDrvStruct->stPowerManage.u32Online |= 1 << u32DevId;
    MI_IPU_SaveDevPower(1 << u32DevId, FALSE);

    g_pstLfwDev[u32DevId] = pstLfwDev;
    _MI_IPU_Enable_IpuTask(u32DevId);

    s32Ret = _MI_IPU_ScaleVariable(&stVarParam);
    if (s32Ret)
        MI_IPU_Destroy_Dev(u32DevId, pstInitParam->u32VariableGroup, E_DestroyDev_Shutdown);

    return s32Ret;
}

MI_S32 MI_IPU_Destroy_Dev(MI_U32 u32DevId, MI_U32 u32VariableGroup, E_DestroyDev_Type type)
{
    MI_IPU_LFW_Dev_t *pstLfwDev  = g_pstLfwDev[u32DevId];
    MI_IPU_DevInfo_t *pstDevInfo = &pgstDrvStruct->stDevInfo;
    MI_IPU_VarParam_t stVarParam;
    MI_S32            s32RefCnt = 0;
    int               i;

    if (!pstLfwDev)
    {
        CamOsPrintf("destroy error: ipu%u has been destroyed\n", u32DevId);
        return E_IPU_ERR_HAS_DESTROYED;
    }

    CamOsMemset(&stVarParam, 0, sizeof(stVarParam));
    stVarParam.u32VariableGroup = u32VariableGroup;
    stVarParam.u32DevId         = u32DevId;
    stVarParam.bCreate          = FALSE;
    _MI_IPU_ScaleVariable(&stVarParam);

    for (i = 0; i < IPU_VAR_GROUP_NUM; i++)
        s32RefCnt += pstDevInfo->astVariableGroupInfo[i].as32VariableRefCnt[u32DevId];

    if (s32RefCnt)
        return 0;

    _MI_IPU_Disable_IpuTask(u32DevId);
    MI_IPU_RestoreDevPower(1 << u32DevId, FALSE);
    if (!pstLfwDev->u32Actived && type == E_DestroyDev_Shutdown)
        type = E_DestroyDev_Clean;
    _MI_IPU_Shutdown_IpuCore(u32DevId, type);

    CamOsMemRelease(pstLfwDev);
    g_pstLfwDev[u32DevId] = NULL;

    pgstDrvStruct->u32IpuAliveStatus &= ~(1 << u32DevId);
    pgstDrvStruct->stPowerManage.u32Online &= ~(1 << u32DevId);
    pgstDrvStruct->bIpuCoreInit[u32DevId] = FALSE;
    CamOsPrintf("------shutdown IPU%u------\n", u32DevId);

    return 0;
}

MI_S32 MI_IPU_Suspend_Dev(MI_U32 u32DevId)
{
    if (g_pstLfwDev[u32DevId])
        _MI_IPU_Shutdown_IpuCore(u32DevId, E_DestroyDev_Shutdown);
    return 0;
}

MI_S32 MI_IPU_Resume_Dev(MI_U32 u32DevId)
{
    if (g_pstLfwDev[u32DevId])
        _MI_IPU_Init_IpuCore(u32DevId);
    return 0;
}

void MI_IPU_Track_SuspendQueue_Process(pid_t tgid)
{
    int i;

    CamOsTsemDown(&pgstDrvStruct->stSuspendQueueRecord.stTsem);
    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        if (tgid == pgstDrvStruct->stSuspendQueueRecord.atgid[i])
        {
            recover_core_stat_of_queue(pst_task_rq, i);
            wake_up_first_task(pst_task_rq, NULL);
            pgstDrvStruct->stSuspendQueueRecord.atgid[i] = 0;
        }
    }
    CamOsTsemUp(&pgstDrvStruct->stSuspendQueueRecord.stTsem);
}

MI_S32 MI_IPU_Reset_Dev(MI_U32 u32ResetIpu)
{
    MI_IPU_LFW_Dev_t *pstLfwDev;
    MI_S32            s32Ret = 0;
    int               i;

    MI_IPU_RestoreDevPower(u32ResetIpu, FALSE);

    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        pstLfwDev = g_pstLfwDev[i];
        if (!pstLfwDev)
        {
            CamOsPrintf("reset error: ipu%u has been destroyed\n", i);
            s32Ret = E_IPU_ERR_RESET_DESTROYED;
            continue;
        }

        _MI_IPU_Shutdown_IpuCore(i, E_DestroyDev_Reset);
        pgstDrvStruct->bIpuTopInit     = FALSE;
        pgstDrvStruct->bIpuCoreInit[i] = FALSE;
        MI_IPU_Shutdown_SysTop();
        _MI_IPU_Init_IpuCore(i);
        pstLfwDev->u32Reset = 1;
        CamOsPrintf("------reset IPU%u------\n", i);
    }

    MI_IPU_SaveDevPower(u32ResetIpu, FALSE);

    MI_IPU_Recover_DevStat(u32ResetIpu);

    return s32Ret;
}

MI_S32 MI_IPU_Recover_DevStat(MI_U32 u32ResetIpu)
{
    int i;

    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        if (u32ResetIpu & (1 << i))
        {
            recover_core_stat_of_queue(pst_task_rq, i);
            wake_up_first_task(pst_task_rq, NULL);
            _MI_IPU_Earse_SuspendQueue_Process(i);
        }
    }

    return 0;
}

static __always_inline MI_S32 _MI_IPU_ReleaseCore(MI_U32 u32DevId)
{
    MI_S32 s32QueueStatus = update_core_stat_of_queue(pst_task_rq, u32DevId, 0);

    if (s32QueueStatus & CORE_STAT_SUSPEND)
        _MI_IPU_Resume_UpdateVariable(u32DevId);
    if (s32QueueStatus & CORE_STAT_OFFLINE)
        _MI_IPU_FreeCore(u32DevId);

    return s32QueueStatus;
}

static __always_inline void _MI_IPU_DropInvoke(MI_IPU_Invoke_t *pstCurInvoke)
{
    MI_IPU_Invoke_t *pstInvoke;

    CamOsSpinLockIrqSave(&g_stGlobalVar.stWaitTaskStruct[pstCurInvoke->u32DevId].stWaitTaskDoneLock);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstInvoke, &g_stGlobalVar.stWaitTaskStruct[pstCurInvoke->u32DevId].stWaitTaskDoneList, stEntry)
    {
        if (pstInvoke == pstCurInvoke)
        {
            pstCurInvoke->s32Status = -2;
            CAM_OS_LIST_DEL(&pstCurInvoke->stEntry);
            break;
        }
    }
    CamOsSpinUnlockIrqRestore(&g_stGlobalVar.stWaitTaskStruct[pstCurInvoke->u32DevId].stWaitTaskDoneLock);
}

MI_S32 MI_IPU_PostTask(MI_IPU_InOutTensorVector_t *pstVector, void *pInvokeGrp, MI_IPU_Drv_CHN_t *pstCHN)
{
    MI_IPU_Drv_Model_Info_t *pstModelInfo   = &pstCHN->stModelInfo;
    MI_IPU_DevInfo_t *       pstDrvDevInfo  = &pgstDrvStruct->stDevInfo;
    MI_IPU_Invoke_t *        pstInvokeGrp   = pInvokeGrp;
    MI_IPU_Invoke_t *        pstCurInvoke   = NULL;
    IPU_Dev_Info_t *         pstDevInfo     = NULL;
    MI_S32                   s32CancelStage = CANCEL_STAGE_NONE;
    MI_S32                   s32CancelWakened = 0;
    MI_S32                   s32QueueStatus = 0;
    MI_U32                   u32DevId       = 0;
    MI_U32                   u32Choose      = 0;
    IPU_Task_t *             pstTask;
    IPU_Dev_Info_t *         pastDevInfo[IPU_CORE_NUM];
    MI_IPU_LFW_Dev_t *       pstLfwDev;
    MI_IPU_TensorInternal_t *pstIO;
    MI_IPU_task_entity       stCurrTask;
    CamOsTsem_t              stPublicWaitDoneTsem;
    ipu_dev_param            ipu_dev_param;
    MI_U32                   u32WakeupCnt;
    MI_U32                   u32PostCnt;
    MI_U32                   u32BatchGrpIndex;
    MI_U32                   u32NumInBatchGrp;
    MI_U32                   u32IpuAffinity;
    MI_U32                   u32CoreMask;
    MI_U32                   u32AliveCore;
    MI_U32                   u32BusyCore;
    MI_U32                   u32LockCore;
    MI_U32                   u32VariableOwner;
    MI_U32                   u32VarAddr;
    MI_U32                   u32StackAddr;
    MI_U32                   u32OfflineAddr;
    MI_U32                   u32Total;
    MI_U32                   u32Ipu;
    MI_BOOL                  bVariableAvailable;
    MI_S32                   s32Ret;
    MI_S32                   s32Temp;
    MI_U32                   i;

restart:
    u32NumInBatchGrp = pstVector->au32BatchGroup[0];
    pstIO            = pstVector->pstArrayTensors;

    CamOsMemset(&stPublicWaitDoneTsem, 0, sizeof(stPublicWaitDoneTsem));
    CamOsTsemInit(&stPublicWaitDoneTsem, 0);

    CamOsMemset(&stCurrTask, 0, sizeof(stCurrTask));
    CamOsTsemInit(&stCurrTask.stTsem, 0);
    stCurrTask.u32IpuAffinity = pstVector->u32IpuAffinity;
    stCurrTask.u32HeavyTask   = pstModelInfo->u8HeavyTask;
    stCurrTask.s32Weight      = MI_IPU_Calc_Task_Weight(pstVector->s32TaskPrio);
    stCurrTask.tid            = CamOsThreadGetID();
    stCurrTask.tgid           = CamOsThreadGetPID();
    stCurrTask.u32ChnId       = pstModelInfo->u8ChnId;
    CamOsSpinInit(&stCurrTask.stSpinLock);
    enqueue_task(pst_task_rq, &stCurrTask);

    u32PostCnt       = 0;
    u32BatchGrpIndex = 0;

wait_schedule:
    s32Ret = CamOsTsemDownInterruptible(&stCurrTask.stTsem);
    if (s32Ret == CAM_OS_INTERRUPTED)
    {
        dequeue_task_pure(pst_task_rq, &stCurrTask);
        s32Ret = E_IPU_ERR_INTERRUPTED;
        goto free;
    }

    u32CoreMask = 0;
    if (stCurrTask.s32Status == TASK_STATUS_CANCELED)
    {
        dequeue_task(pst_task_rq, &stCurrTask);
        s32Ret         = E_IPU_ERR_CANCELED;
        s32CancelStage = CANCEL_STAGE_WAIT;
        goto check_cancel;
    }
    u32LockCore = 0;

next_task:
    u32WakeupCnt          = 1;
    stCurrTask.u32IpuCore = 0;

    MI_IPU_DevInUse_Lock(E_DevInUse_Invoke);

    u32AliveCore = 0;
    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        if (g_pstLfwDev[i])
        {
            u32AliveCore |= 1 << i;
            pastDevInfo[i] = &g_pstLfwDev[i]->pstTaskStruct->stDevInfo;
        }
    }
    if (!u32AliveCore)
    {
        MI_IPU_DevInUse_Unlock(E_DevInUse_Invoke);
        dequeue_task(pst_task_rq, &stCurrTask);
        CamOsPrintf("all ipu cores were destroyed when task(%d) try to invoke\n", stCurrTask.tid);
        s32Ret = E_IPU_ERR_DEV_NOT_LOCKED;
        goto free;
    }

    u32IpuAffinity = pstVector->u32IpuAffinity;
    if (u32IpuAffinity == 1)
        u32IpuAffinity = pstModelInfo->u8IpuAffinity;

    u32CoreMask = u32IpuAffinity & u32AliveCore;
    if (!u32CoreMask)
    {
        MI_IPU_DevInUse_Unlock(E_DevInUse_Invoke);
        dequeue_task(pst_task_rq, &stCurrTask);
        CamOsPrintf("no available ipu core when task(%d) try to invoke, affinity=0x%x, max_core=%d, alive_core=0x%x\n", stCurrTask.tid,
                    u32IpuAffinity, IPU_CORE_NUM, u32AliveCore);
        s32Ret = E_IPU_ERR_NO_AVAILABLE_IPU;
        goto free;
    }

    if (u32LockCore)
    {
        for (u32Choose = 0; u32Choose < IPU_CORE_NUM; u32Choose++)
        {
            if (u32LockCore & (1 << u32Choose))
                break;
        }
    }
    else
    {
        bVariableAvailable = FALSE;
        u32BusyCore        = get_core_mask_of_queue(pst_task_rq);
        for (u32Choose = 0; u32Choose < IPU_CORE_NUM; u32Choose++)
        {
            if (!(u32CoreMask & (1 << u32Choose)))
                continue;
            if (u32BusyCore & (1 << u32Choose))
            {
                bVariableAvailable = TRUE;
                continue;
            }
            if (pstVector->u32VariableSize || pstDrvDevInfo->au32MaxVariableSize[u32Choose] >= pstCHN->u32NonStackSize + pstCHN->u32StackSize)
                break;
        }

        if (u32Choose == IPU_CORE_NUM)
        {
            MI_IPU_DevInUse_Unlock(E_DevInUse_Invoke);
            if (!bVariableAvailable)
            {
                dequeue_task(pst_task_rq, &stCurrTask);
                s32Ret = E_IPU_ERR_VARIABLE_SIZE;
                goto free;
            }
            if (wake_up_first_task(pst_task_rq, &stCurrTask))
                give_up_task(pst_task_rq, &stCurrTask);
            goto wait_schedule;
        }

        s32QueueStatus = update_core_stat_of_queue(pst_task_rq, u32Choose, 1);
        if (s32QueueStatus & CORE_STAT_SUSPEND)
        {
            MI_IPU_DevInUse_Unlock(E_DevInUse_Invoke);
            if (wake_up_next_task(pst_task_rq, u32Choose, 0, &stCurrTask))
                give_up_task(pst_task_rq, &stCurrTask);
            goto wait_schedule;
        }
    }

    MI_IPU_DevInUse_Unlock(E_DevInUse_Invoke);

    pstDevInfo = pastDevInfo[u32Choose];
    pstLfwDev  = g_pstLfwDev[u32Choose];
    u32DevId   = pstLfwDev->u32DevId;

    pstTask                       = &gastTask[u32Choose];
    pstTask->tcm_u64TaskId.u64Val = pstLfwDev->u64TaskId;
    pstTask->u32ChnId             = pstVector->u32Chn;
    pstTask->u32NonStackSize      = pstCHN->u32NonStackSize;
    pstTask->u32StackSize         = pstCHN->u32StackSize;
    if (pstVector->u32VariableSize)
    {
        pstTask->u32VarAddr = pstVector->u32VariableAddr;
    }
    else
    {
        u32VariableOwner    = CAM_OS_READ_ONCE(pstDrvDevInfo->au32VariableOwner[u32DevId]);
        pstTask->u32VarAddr = CAM_OS_READ_ONCE(pstDrvDevInfo->astVariableGroupInfo[u32VariableOwner].astVarInfo[u32DevId].u64VariableAddr) >> 4;
    }

    while (!u32NumInBatchGrp)
    {
        u32BatchGrpIndex++;
        if (u32BatchGrpIndex >= IPU_BATCH_GRP_NUM)
            break;
        u32NumInBatchGrp = pstVector->au32BatchGroup[u32BatchGrpIndex];
    }

    if (u32BatchGrpIndex == IPU_BATCH_GRP_NUM)
    {
        _MI_IPU_ReleaseCore(u32Choose);
        dequeue_task(pst_task_rq, &stCurrTask);
        CamOsPrintf("Error: unexpected error, batch task count: %u, details: ", pstVector->u32TaskCnt);
        for (i = 0; i < IPU_BATCH_GRP_NUM; i++)
            CamOsPrintf("%u ", pstVector->au32BatchGroup[i]);
        CamOsPrintf("\n");
        s32Ret = E_IPU_ERR_FAILED;
        goto exit;
    }
    u32NumInBatchGrp--;

    pstTask->u32BatchModeIndex                  = 0;
    pstTask->stInOutTensor.u32InputTensorCount  = pstVector->au32InputTensorCnt[u32BatchGrpIndex];
    pstTask->stInOutTensor.u32OutputTensorCount = pstVector->au32OutputTensorCnt[u32BatchGrpIndex];
    u32Total = pstVector->au32InputTensorCnt[u32BatchGrpIndex] + pstVector->au32OutputTensorCnt[u32BatchGrpIndex];
    for (i = 0; i < u32Total; i++)
    {
        pstTask->stInOutTensor.astArrayTensors[i].u32PhyTensorAddr = pstIO[i].u32PhyTensorAddr;
        pstTask->stInOutTensor.astArrayTensors[i].u32TensorSize    = pstIO[i].u32TensorSize;
    }
    pstIO += u32Total;

    _MI_IPU_CopyModelInfo(&pstTask->stModelInfo, pstModelInfo, pstVector->au32BatchModeIndex[u32BatchGrpIndex]);
    pstTask->u32ThreadId = stCurrTask.tid;
    pstTask->u32Cancel   = 0;

    pstCurInvoke                  = &pstInvokeGrp[u32PostCnt];
    pstCurInvoke->pstWaitDoneTsem = &stPublicWaitDoneTsem;
    pstCurInvoke->u32DevId        = pstLfwDev->u32DevId;
    pstCurInvoke->u64TaskId       = pstLfwDev->u64TaskId;
    if (stCurrTask.s32Weight < 0)
        pstCurInvoke->u64TaskIdInGrp = pstLfwDev->u64TaskCnt_RT++;
    else
        pstCurInvoke->u64TaskIdInGrp = pstLfwDev->u64TaskCnt++;
    pstCurInvoke->pu32PublicDoneCnt = &u32WakeupCnt;
    pstCurInvoke->s32Status         = -1;
    pstCurInvoke->u32HeavyTask      = pstModelInfo->u8HeavyTask;
    pstCurInvoke->u32ChnId          = pstModelInfo->u8ChnId;
    pstCurInvoke->ps32CancelWakened = &s32CancelWakened;

    CamOsSpinLockIrqSave(&g_stGlobalVar.stWaitTaskStruct[u32DevId].stWaitTaskDoneLock);
    CAM_OS_LIST_ADD_TAIL(&pstCurInvoke->stEntry, &g_stGlobalVar.stWaitTaskStruct[u32DevId].stWaitTaskDoneList);
    CamOsSpinUnlockIrqRestore(&g_stGlobalVar.stWaitTaskStruct[u32DevId].stWaitTaskDoneLock);

    pstLfwDev->u64TaskId++;
    if (!pstLfwDev->u32Actived)
        pstLfwDev->u32Actived = 1;
    if (pstLfwDev->u32Reset)
        pstLfwDev->u32Reset = 0;
    u32PostCnt++;

    CamOsTsemDown(&g_stGlobalVar.astCancelTask.tSem[u32DevId]);
    pstLfwDev->stCurTask.u32ThreadId = pstTask->u32ThreadId;
    pstLfwDev->stCurTask.u32ChnId    = pstTask->u32ChnId;
    pstLfwDev->stCurTask.u64TaskId   = pstTask->tcm_u64TaskId.u64Val;
    CamOsTsemUp(&g_stGlobalVar.astCancelTask.tSem[u32DevId]);

    u32Ipu = 1 << u32DevId;
    MI_IPU_RestoreDevPower(u32Ipu, FALSE);

    ipu_dev_param.work_mode                    = pstModelInfo->u8HeavyTask ? IPU_MULTICORE_MODE : IPU_SINGLECORE_MODE;
    ipu_dev_param.dev_id                       = u32DevId;
    ipu_dev_param.bSerialMode                  = pastDevInfo[u32Choose]->u32SerialMode;
    ipu_dev_param.dma_param.mmu_en             = pstModelInfo->au32MmuCfgSize[pstTask->u32BatchModeIndex] ? 1 : 0;
    ipu_dev_param.dma_param.l3_cfg_size        = 0;
    ipu_dev_param.dma_param.remap_cfg          = pstModelInfo->u8HeavyTask ? 0xa : 0xe;
    ipu_dev_param.dma_param.remap_cfg_mask     = 0x3;
    ipu_dev_param.dma_param.burst_ost_num_mask = 0x3f;
    ipu_dev_param.dma_param.burst_len_set_mask = 0x7;
    ipu_dev_param.dma_param.mmu_cfg_addr       = pstTask->stModelInfo.au32MmuCfgAddr[pstTask->u32BatchModeIndex];
    ipu_dev_param.dma_param.mmu_cfg_size       = pstTask->stModelInfo.au32MmuCfgSize[pstTask->u32BatchModeIndex];
    ipu_dev_param.dma_param.l2_dma_e_qos_mask  = 0x33;
    ipu_dev_param.dma_param.l2_dma_i_qos_mask  = 0x11;
    ipu_dev_param.dma_param.l3_dma_qos_mask    = 0x33;

    u32StackAddr = (((MI_PHY)pstTask->u32VarAddr << 4) + pstTask->u32NonStackSize) >> 4;
    if (pstCHN->u32NonStackAlign)
        u32VarAddr = ((((MI_PHY)pstTask->u32VarAddr << 4) - 1 + pstCHN->u32NonStackAlign) & -(MI_PHY)pstCHN->u32NonStackAlign) >> 4;
    else
        u32VarAddr = pstTask->u32VarAddr;

    CamOsSpinLock(&stCurrTask.stSpinLock);
    if (stCurrTask.s32Status == TASK_STATUS_CANCELED)
    {
        s32CancelStage = CANCEL_STAGE_POSTED;
    }
    else
    {
        stCurrTask.s32Status |= TASK_STATUS_IPU_RUNNING;
        stCurrTask.u64TaskId = pstTask->tcm_u64TaskId.u64Val;
        stCurrTask.u32IpuCore |= u32Ipu;

        Hal_Ipu_MiuMonitorInit((unsigned long)pgstDrvStruct->pChipTopSpace);
        Hal_Ipu_MonitorBusClkInit(&ipu_dev_param, pgstDrvStruct->u32MonitorBusClkEn);
        Hal_Ipu_WorkModeInit(&ipu_dev_param);
        Hal_Ipu_SetIO(&ipu_dev_param, pstModelInfo->u32ModelPhyAddr, u32VarAddr, u32StackAddr, pstTask);

        if (pastDevInfo[u32Choose]->ipu_log_param.u32IpuLogEnable)
        {
            _MI_IPU_ClearVariableBuffer(pstTask->u32VarAddr, pstTask->u32NonStackSize, pstTask->u32StackSize);
            Hal_Ipu_LogStart(&ipu_dev_param, &pastDevInfo[u32Choose]->ipu_log_param);
        }

        u32OfflineAddr = pstTask->stModelInfo.au32OfflineCmdAddr[pstTask->u32BatchModeIndex];
        Hal_Ipu_TimerInit(&ipu_dev_param);
        Hal_Ipu_Trigger(ipu_dev_param.dev_id, u32OfflineAddr, pstTask->stModelInfo.au32OfflineCmdSize[pstTask->u32BatchModeIndex]);
    }
    CamOsSpinUnlock(&stCurrTask.stSpinLock);

    if (s32CancelStage == CANCEL_STAGE_POSTED)
    {
        s32CancelWakened = 1;
        goto check_cancel;
    }

    CamOsMemoryBarrier();

    s32Ret = CamOsTsemTimedDown(&stPublicWaitDoneTsem, 3000);
    if (s32Ret == CAM_OS_TIMEOUT)
        s32Ret = CamOsTsemTimedDown(&stPublicWaitDoneTsem, 10000);

    if (s32Ret == CAM_OS_TIMEOUT)
    {
        if (pstVector->u32TaskCnt == u32PostCnt)
            CamOsPrintf("[%d]Error: ipu timeout when wait ipu done, timeout ipu:0x%x\n", CamOsThreadGetID(), u32Ipu);
        else
            CamOsPrintf("[%d]Error: ipu timeout when wait previous batch task, timeout ipu:0x%x\n", CamOsThreadGetID(), u32Ipu);

        MI_IPU_DevInUse_Lock(E_DevInUse_ProcessErr);
        for (i = 0; i < IPU_CORE_NUM; i++)
        {
            if (!(u32Ipu & (1 << i)))
                continue;
            if (pgstDrvStruct->u32Debug)
                MI_IPU_ShowIpuStatus(i, pgstDrvStruct->pIpuSpace);
            MI_IPU_CheckIpuTimeout(i, pgstDrvStruct->pIpuSpace);
            if (!g_pstLfwDev[i])
                CamOsPrintf("[%d]core%d has been shutdown\n", CamOsThreadGetID(), i);
        }
        MI_IPU_DevInUse_Unlock(E_DevInUse_ProcessErr);

        MI_IPU_SaveDevPower(u32Ipu, FALSE);

        if (!pgstDrvStruct->u32AutoReset)
        {
            s32QueueStatus = _MI_IPU_ReleaseCore(u32Choose);
            dequeue_task(pst_task_rq, &stCurrTask);
        }
        else
        {
            dequeue_task_pure(pst_task_rq, &stCurrTask);
            _MI_IPU_Record_SuspendQueue_Process(u32DevId);
        }

        _MI_IPU_DropInvoke(pstCurInvoke);
        if (pstCurInvoke->s32Status != -2)
            CamOsPrintf("[%d]Error: do not find invoking info from wait_done list, dev_id=%u, task_id=%llu, status=%d\n", CamOsThreadGetID(),
                        pstCurInvoke->u32DevId, pstCurInvoke->u64TaskId, pstCurInvoke->s32Status);
        if (pstCurInvoke->s32Status < 0)
            CamOsPrintf("[%d]Error: wait ipu invoking timeout, restart, dev_id=%u, task_id=%llu\n", CamOsThreadGetID(), pstCurInvoke->u32DevId,
                        pstCurInvoke->u64TaskId);

        if (pgstDrvStruct->u32AutoReset)
        {
            if (!u32Ipu)
                CamOsPrintf("[%d]Error: do not find timeout ipu\n", CamOsThreadGetID());
            pstVector->u32ResetIpu = u32Ipu;
        }
        s32Ret = E_IPU_ERR_TIMEOUT;
    }
    else if (s32Ret)
    {
        MI_IPU_SaveDevPower(u32Ipu, FALSE);
        s32QueueStatus = _MI_IPU_ReleaseCore(u32Choose);
        dequeue_task(pst_task_rq, &stCurrTask);

        _MI_IPU_DropInvoke(pstCurInvoke);
        if (pstCurInvoke->s32Status != -2)
            CamOsPrintf("[%d]Error: do not find invoking info from wait_done list, dev_id=%u, task_id=%llu, status=%d\n", CamOsThreadGetID(),
                        pstCurInvoke->u32DevId, pstCurInvoke->u64TaskId, pstCurInvoke->s32Status);
        CamOsPrintf("[%d]wait ipu invoking error = %d\n", CamOsThreadGetID(), s32Ret);
    }

check_cancel:
    CamOsSpinLock(&stCurrTask.stSpinLock);
    if (!s32Ret && stCurrTask.s32Status == TASK_STATUS_CANCELED)
    {
        if (s32CancelStage == CANCEL_STAGE_NONE && s32CancelWakened != IPU_CANCEL_WAKEN)
            s32CancelWakened = IPU_CANCEL_WAKEN;
    }
    else
    {
        stCurrTask.s32Status = IPU_TASK_DEQUEUED;
    }
    CamOsSpinUnlock(&stCurrTask.stSpinLock);

    if (s32CancelWakened)
    {
        MI_IPU_SaveDevPower(1 << u32DevId, FALSE);
        if (u32CoreMask)
            s32QueueStatus = update_core_stat_of_queue(pst_task_rq, u32Choose, 0);
        if (s32QueueStatus & CORE_STAT_SUSPEND)
            _MI_IPU_Resume_UpdateVariable(u32Choose);
        if (s32QueueStatus & CORE_STAT_OFFLINE)
            _MI_IPU_FreeCore(u32Choose);
        dequeue_task(pst_task_rq, &stCurrTask);
        s32Ret         = E_IPU_ERR_CANCELED;
        s32CancelStage = CANCEL_STAGE_POSTED;
        goto exit;
    }

    if (s32Ret)
        goto exit;

    MI_IPU_SaveDevPower(1 << u32DevId, FALSE);

    s32QueueStatus = 0;
    if (pstVector->u32TaskCnt == u32PostCnt)
    {
        if (u32CoreMask)
        {
            s32QueueStatus = update_core_stat_of_queue(pst_task_rq, u32Choose, 0);
            if (s32QueueStatus & CORE_STAT_SUSPEND)
                _MI_IPU_Resume_UpdateVariable(u32Choose);
        }
        if (s32QueueStatus & CORE_STAT_OFFLINE)
            _MI_IPU_FreeCore(u32Choose);
        dequeue_task(pst_task_rq, &stCurrTask);
    }

    if (u32PostCnt < pstVector->u32TaskCnt)
    {
        s32QueueStatus = check_core_stat_of_queue(pst_task_rq, u32Choose);
        if (s32QueueStatus & CORE_STAT_SUSPEND)
        {
            _MI_IPU_Need_ResumeTaskEntity(u32Choose);
            _MI_IPU_Resume_UpdateVariable(u32Choose);
            _MI_IPU_Suspend_UpdateVariable(u32Choose);
        }
        if (s32QueueStatus & CORE_STAT_OFFLINE)
        {
            _MI_IPU_FreeCore(u32Choose);
            update_core_stat_of_queue(pst_task_rq, u32Choose, 0);
            dequeue_task(pst_task_rq, &stCurrTask);
            s32Ret = E_IPU_ERR_DEV_SHUTDOWN;
            goto exit;
        }
        u32LockCore = u32CoreMask;
        goto next_task;
    }

    if (pstVector->u32TaskCnt != 1)
    {
        s32Temp = pstInvokeGrp[0].s32Status;
        for (i = 1; i < pstVector->u32TaskCnt; i++)
        {
            if (pstInvokeGrp[i].s32Status != s32Temp)
                CamOsPrintf("[%d]Error: return status %d %d, taskid=%llu, dev=%u, taskid=%llu, dev=%u\n", CamOsThreadGetID(), s32Temp,
                            pstInvokeGrp[i].s32Status, pstInvokeGrp[0].u64TaskId, pstInvokeGrp[0].u32DevId, pstInvokeGrp[i].u64TaskId,
                            pstInvokeGrp[i].u32DevId);
        }
    }

    switch (pstCurInvoke->s32Status)
    {
        case E_LFW_MSG_TYPE_INVOKE_DONE:
            break;
        case E_LFW_MSG_TYPE_SHUTDOWN:
            s32Ret = E_IPU_ERR_DEV_SHUTDOWN;
            break;
        case E_LFW_MSG_TYPE_RESET:
            goto restart;
        case E_LFW_MSG_TYPE_IPU_TIMEOUT:
            CamOsPrintf("[%d]drop taskid=%llu due to ipu hang\n", CamOsThreadGetID(), pstCurInvoke->u64TaskId);
            s32Ret = E_IPU_ERR_HANG;
            break;
        default:
            CamOsPrintf("[%d]unexpected task status=%d\n", CamOsThreadGetID(), pstCurInvoke->s32Status);
            s32Ret = E_IPU_ERR_FAILED;
            break;
    }

    pstVector->stRuntimeInfo.u64IpuTime        = 0;
    pstVector->stRuntimeInfo.u64BandWidth      = 0;
    pstVector->stRuntimeInfo.u64BandWidthRead  = 0;
    pstVector->stRuntimeInfo.u64BandWidthWrite = 0;
    for (i = 0; i < pstVector->u32TaskCnt; i++)
    {
        pstVector->stRuntimeInfo.u64IpuTime += pstInvokeGrp[i].u64Cycle;
        pstVector->stRuntimeInfo.u64BandWidthRead += (MI_U64)pstInvokeGrp[i].u32BwRead * 16;
        pstVector->stRuntimeInfo.u64BandWidthWrite += (MI_U64)pstInvokeGrp[i].u32BwWrite * 16;
    }
    pstVector->stRuntimeInfo.u64IpuTime   = _MI_IPU_Get_IpuTime(pstVector->stRuntimeInfo.u64IpuTime);
    pstVector->stRuntimeInfo.u64BandWidth = pstVector->stRuntimeInfo.u64BandWidthRead + pstVector->stRuntimeInfo.u64BandWidthWrite;

exit:
    if (pstDevInfo && pstDevInfo->ipu_log_param.u32IpuLogEnable)
    {
        if (pstModelInfo->u8HeavyTask)
        {
            i = 0;
        }
        else
        {
            for (i = 0; i < IPU_CORE_NUM; i++)
            {
                pgstDrvStruct->ipu_log_param.addr_param[i].used_size         = 0;
                pgstDrvStruct->ipu_log_param.corectrl_log_param[i].used_size = 0;
            }
            i = pstDevInfo->u32DevId;
        }
        if (pstDevInfo->ipu_log_param.addr_param[i].size)
            pgstDrvStruct->ipu_log_param.addr_param[i].used_size = pstDevInfo->ipu_log_param.addr_param[i].used_size;
        if (pstDevInfo->ipu_log_param.corectrl_log_param[i].size)
            pgstDrvStruct->ipu_log_param.corectrl_log_param[i].used_size = pstDevInfo->ipu_log_param.corectrl_log_param[i].used_size;
    }

    if (s32CancelWakened != IPU_CANCEL_WAKEN && s32Ret == E_IPU_ERR_CANCELED && s32CancelStage == CANCEL_STAGE_POSTED)
    {
        pstCurInvoke = &pstInvokeGrp[u32PostCnt - 1];
        if (pstCurInvoke->s32Status < 0)
            _MI_IPU_DropInvoke(pstCurInvoke);
    }

free:
    CamOsTsemDeinit(&stPublicWaitDoneTsem);
    CamOsTsemDeinit(&stCurrTask.stTsem);
    CamOsSpinDeinit(&stCurrTask.stSpinLock);

    return s32Ret;
}

MI_S32 MI_IPU_CancelTask(MI_IPU_CancelInvokeParam_t *pstCancelParam)
{
    MI_U32 u32IpuCore = 1;
    MI_U64 u64TaskId  = -1;
    MI_S32 s32Ret;

    s32Ret = cancel_task(pst_task_rq, CamOsThreadGetPID(), pstCancelParam->u32ThreadId, pstCancelParam->u32ChnId, &u32IpuCore, &u64TaskId);
    if (s32Ret == CANCEL_TASK_NOT_FOUND)
        return E_IPU_ERR_CANCEL_NOT_FOUND;

    if (s32Ret)
    {
        CamOsTsemDown(&g_stGlobalVar.astCancelTask.tCancelTask);
        if (u32IpuCore & 1)
            s32Ret = _MI_IPU_Stop_Ipu(u64TaskId);
        CamOsTsemUp(&g_stGlobalVar.astCancelTask.tCancelTask);
    }

    return s32Ret;
}

MI_U64 MI_IPU_Get_Util(MI_U32 u32DevId)
{
    return pgstDrvStruct->stIpuUtil.au64IpuUtil[u32DevId];
}

MI_S32 MI_IPU_Invoke_Done(Riscv_Msg_t *pstMsg)
{
    MI_IPU_Invoke_t *pstInvoke;
    MI_U32           u32DevId;
    int              i;
    int              j;

    if (pstMsg->dev_id >= IPU_CORE_NUM)
    {
        CamOsPrintf("Error: dev_id = %u, task_id = %llu\n", pstMsg->dev_id, pstMsg->tcm_taskId.u64Val);
        return -1;
    }

    u32DevId = pstMsg->dev_id;

    CamOsSpinLockIrqSave(&g_stGlobalVar.stWaitTaskStruct[u32DevId].stWaitTaskDoneLock);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstInvoke, &g_stGlobalVar.stWaitTaskStruct[u32DevId].stWaitTaskDoneList, stEntry)
    {
        if (pstInvoke->u64TaskId != pstMsg->tcm_taskId.u64Val)
            continue;

        CAM_OS_LIST_DEL(&pstInvoke->stEntry);
        pstInvoke->s32Status = pstMsg->type;
        if (pstInvoke->s32Status == E_LFW_MSG_TYPE_INVOKE_DONE)
        {
            pstInvoke->u64Cycle = pstMsg->tcm_cycle.u64Val;
            _MI_IPU_Record_Util(u32DevId, pstInvoke->u32HeavyTask, pstInvoke->u64Cycle, pstInvoke->u32ChnId);
            for (i = 0; i < 4; i++)
            {
                for (j = 0; j < 3; j++)
                    pstInvoke->u32DMAChannel[i][j] = pstMsg->stDmaStat.u32DMAChannel[i][j];
            }
            for (i = 0; i < 8; i++)
                pstInvoke->u32L3DMAChannel[i] = pstMsg->stDmaStat.u32L3DMAChannel[i];
            pstInvoke->u32BwRead  = pstMsg->stDmaStat.u32BwRead;
            pstInvoke->u32BwWrite = pstMsg->stDmaStat.u32BwWrite;
        }
        else if (pstInvoke->s32Status == E_LFW_MSG_TYPE_SWDISP_ERR)
        {
            pstInvoke->s32ErrCode = pstMsg->data;
            _MI_IPU_Record_Util(u32DevId, pstInvoke->u32HeavyTask, pstMsg->tcm_cycle.u64Val, pstInvoke->u32ChnId);
        }
        else if (pstInvoke->s32Status == E_LFW_MSG_TYPE_CANCEL_TASK)
        {
            *pstInvoke->ps32CancelWakened = IPU_CANCEL_WAKEN;
            CamOsTsemUp(pstInvoke->pstWaitDoneTsem);
            break;
        }

        (*pstInvoke->pu32PublicDoneCnt)--;
        if (!*pstInvoke->pu32PublicDoneCnt)
            CamOsTsemUp(pstInvoke->pstWaitDoneTsem);
        break;
    }
    CamOsSpinUnlockIrqRestore(&g_stGlobalVar.stWaitTaskStruct[u32DevId].stWaitTaskDoneLock);

    return 0;
}

void invoke_done_notify_cpu(uint32_t dev_id)
{
    Riscv_Msg_t msg;

    CamOsMemset(&msg, 0, sizeof(msg));
    get_dma_mem_stat(dev_id, IPU_SINGLECORE_MODE, &msg.stDmaStat);

    msg.type             = E_LFW_MSG_TYPE_INVOKE_DONE;
    msg.dev_id           = dev_id;
    msg.tcm_cycle.u64Val = Hal_Ipu_GetIpuDoneCycle(dev_id);
    if (!g_pstLfwDev[dev_id])
    {
        CamOsPrintf("ipu is working while device was destroyed\n");
        return;
    }
    msg.tcm_taskId.u64Val = g_pstLfwDev[dev_id]->stCurTask.u64TaskId;
    MI_IPU_Invoke_Done(&msg);
}

int hal_ipudone_to_riscv_isr(uint32_t dev_id)
{
    Hal_Ipu_ClearIpuDoneIrq(dev_id);

    if (gastDevInfo[dev_id].stDevInfo.ipu_log_param.u32IpuLogEnable)
    {
        if (Hal_Ipu_GetLogBufferFullStatus(dev_id))
            CamOsPrintf("ERROR: IPU log buffer is full, please enlarge IPU log size\n");
        Hal_Ipu_LogStop(dev_id, IPU_SINGLECORE_MODE, &gastDevInfo[dev_id].stDevInfo.ipu_log_param);
    }

    invoke_done_notify_cpu(dev_id);

    return 0;
}

void MI_IPU_CancelTaskDone(MI_U32 u32DevId)
{
    Riscv_Msg_t msg;

    CamOsMemset(&msg, 0, sizeof(msg));
    Hal_Ipu_FinishEndTask(u32DevId);
    CamOsTsemUp(&g_stGlobalVar.astCancelTask.tWaitRiscvDone[u32DevId]);

    msg.type   = E_LFW_MSG_TYPE_CANCEL_TASK;
    msg.dev_id = u32DevId;
    if (!g_pstLfwDev[u32DevId])
    {
        CamOsPrintf("ipu is canceling while device was destroyed\n");
        return;
    }
    msg.tcm_taskId.u64Val = g_pstLfwDev[u32DevId]->stCurTask.u64TaskId;
    MI_IPU_Invoke_Done(&msg);
}
