#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_module_define.h"
#include "mi_ipu_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "hal_ipu_datatype.h"
#include "hal_ipu_public.h"
#include "hal_ipu_private.h"
#include "ipu_common_datatype.h"
#include "ipu_ccif_datatype.h"
#include "ipu_datatype_internal.h"
#include "ipu_debug.h"
#include "ipu_init.h"
#include "ipu_run_queue.h"
#include "mi_ipu_internal_datatype.h"
#include "mi_ipu_task.h"
#include "sgs_img.h"
#include "mi_ipu_impl.h"
#include "swdisp_task_datatype.h"
#include "swdisp_dispatch_offline.h"
#include "ipu_macros.h"

#define IPU_CHIPTOP_BASE        0x1F000000
#define IPU_CHIPTOP_SIZE        0x1000000
#define IPU_REG_BASE            0x18000000
#define IPU_REG_SIZE            0x1C00000
#define IPU_RISCV_IRQ(u32DevId) (0x1360010 + (u32DevId)*0x800000)

#define IPU_VAR_GROUP_NUM  4
#define IPU_BATCH_GRP_NUM  10
#define IPU_SWDISP_MEM_NUM 60
#define IPU_MEM_ALIGN      0x1000
#define IPU_RING_PIPE_NUM  4

#define IPU_VARIABLE_NAME "ipu_variable"
#define IPU_VARIABLE_TRY  4

#define VARIABLE_SEM_DOWN 0
#define VARIABLE_SEM_UP   1

#define IPU_CANCEL_WAKEN 0x400

#define ASAI_OWNER_NONE  0
#define ASAI_OWNER_CPU   1
#define ASAI_OWNER_CMDQ  2
#define ASAI_PENDING_CPU  3
#define ASAI_PENDING_CMDQ 4

MI_S32      MI_IPU_TASK_InvokeDone(Riscv_Msg_t *pstMsg);
static void _MI_IPU_TASK_RecordUtil(MI_U32 u32DevId, MI_U32 u32HeavyTask, MI_U64 u64Cycle, MI_U32 u32ChnId);

extern int g_perfMonitor;
extern int g_opMode;
extern int g_preemptASAI;

static ipu_dev_t         g_stIpuDev;
MI_IPU_LFW_Dev_t *       g_pastLfwDev[IPU_CORE_NUM];
MI_IPU_LFW_Global_Var_t  g_stGlobalVar;
MI_IPU_drv_struct_t *    gp_stDrvStruct;
static MI_IPU_task_rq_t *gp_stTaskRq;

MI_U32 MI_IPU_TASK_GetDevId4Pipeline(void)
{
    MI_U32 u32DevId = 0;

    return u32DevId;
}

MI_U32 MI_IPU_TASK_GetDevId4Common(void)
{
    MI_U32 u32DevId = 1;

    return u32DevId;
}

IPU_DevInfo_t     g_astDevInfo[IPU_CORE_NUM];
static IPU_Task_t g_astTask[IPU_CORE_NUM];

static MI_IPU_SwdispInfo_t *g_apstRunSwdispMem[IPU_CORE_NUM];

static MI_S32 _MI_IPU_TASK_SearchSwdispMem(MI_IPU_SwdispInfo_t *pstSwdispMem, uint64_t phyAddr, uint32_t u32Size, void **pMem, MI_BOOL bSetSkipFlag)
{
    int count;

    if (phyAddr == pstSwdispMem->stVarMem.phyAddr && (!u32Size || pstSwdispMem->stVarMem.u32MemSize == u32Size))
    {
        *pMem = pstSwdispMem->stVarMem.pVirtAddr;
        return 0;
    }

    for (count = 0; count < IPU_SWDISP_MEM_NUM; count++)
    {
        if (phyAddr == pstSwdispMem->stTensorMem[count].phyAddr && (!u32Size || pstSwdispMem->stTensorMem[count].u32MemSize == u32Size))
        {
            *pMem = pstSwdispMem->stTensorMem[count].pVirtAddr;
            if (bSetSkipFlag)
            {
                pstSwdispMem->stTensorMem[count].bIsCurTask = TRUE;
            }
            return 0;
        }
    }

    return -1;
}

static MI_S32 _MI_IPU_TASK_MapSwdispMem(MI_IPU_SwdispInfo_t *pstSwdispMem, uint64_t phyAddr, uint32_t u32Size, MI_BOOL bIsVar)
{
    MI_PHY phyAddrAlign;
    MI_U32 u32FifoWptr;
    MI_U32 u32SwdispMemSize;
    int    count;

    u32FifoWptr = pstSwdispMem->u32FifoWptr + 1;
    if (bIsVar)
    {
        if (pstSwdispMem->stVarMem.pVirtAddrAlign)
        {
            g_miSysInternalApis.mi_sys_UnVmap(pstSwdispMem->stVarMem.pVirtAddrAlign);
            pstSwdispMem->stVarMem.phyAddr        = 0;
            pstSwdispMem->stVarMem.pVirtAddr      = NULL;
            pstSwdispMem->stVarMem.u32MemSize     = 0;
            pstSwdispMem->stVarMem.pVirtAddrAlign = NULL;
        }
        phyAddrAlign                          = phyAddr & ~(MI_PHY)(IPU_MEM_ALIGN - 1);
        u32SwdispMemSize                      = u32Size + phyAddr - phyAddrAlign;
        pstSwdispMem->stVarMem.pVirtAddrAlign = g_miSysInternalApis.mi_sys_Vmap(phyAddrAlign, u32SwdispMemSize, FALSE);
        if (!pstSwdispMem->stVarMem.pVirtAddrAlign)
        {
            CamOsPrintf("Error: fail to map swdisp memory addr 0x%llx size %u\n", phyAddr, u32Size);
            return -1;
        }
        pstSwdispMem->stVarMem.phyAddr    = phyAddr;
        pstSwdispMem->stVarMem.u32MemSize = u32Size;
        pstSwdispMem->stVarMem.pVirtAddr  = pstSwdispMem->stVarMem.pVirtAddrAlign + (phyAddr - phyAddrAlign);
        return 0;
    }

    for (count = 0; count < IPU_SWDISP_MEM_NUM; count++)
    {
        if (u32FifoWptr >= IPU_SWDISP_MEM_NUM)
        {
            u32FifoWptr = 0;
        }
        if (!pstSwdispMem->stTensorMem[u32FifoWptr].pVirtAddrAlign || !pstSwdispMem->stTensorMem[u32FifoWptr].bIsCurTask)
        {
            if (pstSwdispMem->stTensorMem[u32FifoWptr].pVirtAddrAlign)
            {
                g_miSysInternalApis.mi_sys_UnVmap(pstSwdispMem->stTensorMem[u32FifoWptr].pVirtAddrAlign);
                pstSwdispMem->stTensorMem[u32FifoWptr].phyAddr        = 0;
                pstSwdispMem->stTensorMem[u32FifoWptr].u32MemSize     = 0;
                pstSwdispMem->stTensorMem[u32FifoWptr].pVirtAddr      = NULL;
                pstSwdispMem->stTensorMem[u32FifoWptr].pVirtAddrAlign = NULL;
            }
            phyAddrAlign     = phyAddr & ~(MI_PHY)(IPU_MEM_ALIGN - 1);
            u32SwdispMemSize = u32Size + phyAddr - phyAddrAlign;
            pstSwdispMem->stTensorMem[u32FifoWptr].pVirtAddrAlign = g_miSysInternalApis.mi_sys_Vmap(phyAddrAlign, u32SwdispMemSize, FALSE);
            if (!pstSwdispMem->stTensorMem[u32FifoWptr].pVirtAddrAlign)
            {
                CamOsPrintf("Error: fail to map swdisp memory addr 0x%llx size %u\n", phyAddr, u32Size);
                return -1;
            }
            pstSwdispMem->stTensorMem[u32FifoWptr].phyAddr    = phyAddr;
            pstSwdispMem->stTensorMem[u32FifoWptr].u32MemSize = u32Size;
            pstSwdispMem->stTensorMem[u32FifoWptr].pVirtAddr  = pstSwdispMem->stTensorMem[u32FifoWptr].pVirtAddrAlign + (phyAddr - phyAddrAlign);
            pstSwdispMem->u32FifoWptr                         = u32FifoWptr;
            return 0;
        }
        u32FifoWptr++;
    }

    return -1;
}

static void _MI_IPU_TASK_ClearSwdispMemSkipFlag(MI_IPU_SwdispInfo_t *pstSwdispMem)
{
    int count;

    for (count = 0; count < IPU_SWDISP_MEM_NUM; count++)
    {
        if (pstSwdispMem->stTensorMem[count].bIsCurTask)
        {
            pstSwdispMem->stTensorMem[count].bIsCurTask = FALSE;
        }
    }
}

static MI_S32 _MI_IPU_TASK_AddMemForSwdisp(MI_IPU_SwdispInfo_t *pstSwdispMem, IPU_Task_t *pstTask)
{
    MI_U32   u32TensorCount = pstTask->stInOutTensor.u32InputTensorCount;
    uint64_t phyAddr;
    uint32_t u32Size;
    void *   pMem;
    int      count;

    phyAddr = (uint64_t)pstTask->u32VarAddr << 4;
    u32Size = pstTask->u32NonStackSize;
    if (phyAddr && u32Size && _MI_IPU_TASK_SearchSwdispMem(pstSwdispMem, phyAddr, u32Size, &pMem, FALSE))
    {
        _MI_IPU_TASK_MapSwdispMem(pstSwdispMem, phyAddr, u32Size, TRUE);
    }

    for (count = 0; count < u32TensorCount; count++)
    {
        phyAddr = (uint64_t)pstTask->stInOutTensor.astArrayTensors[count].u32PhyTensorAddr << 4;
        u32Size = pstTask->stInOutTensor.astArrayTensors[count].u32TensorSize;
        if (phyAddr && u32Size && _MI_IPU_TASK_SearchSwdispMem(pstSwdispMem, phyAddr, u32Size, &pMem, TRUE))
        {
            _MI_IPU_TASK_MapSwdispMem(pstSwdispMem, phyAddr, u32Size, FALSE);
        }
    }

    _MI_IPU_TASK_ClearSwdispMemSkipFlag(pstSwdispMem);

    return 0;
}

static void _MI_IPU_TASK_GetDmaMemStat(uint32_t u32DevId, IPU_WORK_MODE_TYPE eWorkMode, IPU_DmaStat_t *pstDmaStat)
{
    int           i, j;
    ipu_dev_param stDevParam;
    unsigned int  u32DMAChannel[4][3] = {{0}};
    unsigned int  u32L3DMAChannel[8]  = {0};
    uint32_t      u32BwRead = 0, u32BwWrite = 0;

    stDevParam.work_mode = eWorkMode;
    stDevParam.dev_id    = u32DevId;

    Hal_Ipu_DmaGetMemStatisticsInBytes(&stDevParam, EN_DMA_STASTIC_TYPE_LOAD_E, &u32DMAChannel[0]);
    Hal_Ipu_DmaGetMemStatisticsInBytes(&stDevParam, EN_DMA_STASTIC_TYPE_LOAD_I, &u32DMAChannel[1]);
    Hal_Ipu_DmaGetMemStatisticsInBytes(&stDevParam, EN_DMA_STASTIC_TYPE_STORE_E, &u32DMAChannel[2]);
    Hal_Ipu_DmaGetMemStatisticsInBytes(&stDevParam, EN_DMA_STASTIC_TYPE_STORE_I, &u32DMAChannel[3]);

    for (i = 0; i < 8; i++)
    {
        Hal_Ipu_L3DmaGetMemStatisticsInBytes(&stDevParam, i, &u32L3DMAChannel[i]);
    }

    for (i = 0; i < 4; i++)
    {
        for (j = 0; j < 3; j++)
        {
            pstDmaStat->u32DMAChannel[i][j] = u32DMAChannel[i][j];
        }
    }

    for (i = 0; i < 8; i++)
    {
        pstDmaStat->u32L3DMAChannel[i] = u32L3DMAChannel[i];
    }

    Hal_Ipu_DmaGetEmiStatisticsByMonitorBus(&stDevParam, &u32BwRead, &u32BwWrite);
    pstDmaStat->u32BwRead  = u32BwRead;
    pstDmaStat->u32BwWrite = u32BwWrite;
}

static void _MI_IPU_TASK_InvokeDoneNotifyCpu(uint32_t dev_id)
{
    unsigned int       u32DevId  = dev_id;
    IPU_WORK_MODE_TYPE eWorkMode = IPU_SINGLECORE_MODE;
    Riscv_Msg_t        msg;
    CancelTask_t *     pstCurTask;

    CamOsMemset(&msg, 0, sizeof(msg));
    _MI_IPU_TASK_GetDmaMemStat(u32DevId, eWorkMode, &msg.stDmaStat);

    msg.type             = E_LFW_MSG_TYPE_INVOKE_DONE;
    msg.dev_id           = u32DevId;
    msg.tcm_cycle.u64Val = Hal_Ipu_GetIpuDoneCycle(u32DevId);
    if (g_pastLfwDev[u32DevId])
    {
        pstCurTask            = &g_pastLfwDev[u32DevId]->stCurTask;
        msg.tcm_taskId.u64Val = pstCurTask->u64TaskId;
        MI_IPU_TASK_InvokeDone(&msg);
    }
    else
    {
        CamOsPrintf("ipu is working while device was destroyed\n");
    }
}

void MI_IPU_TASK_StopIpuLog(MI_U32 u32DevId)
{
    IPU_Dev_Info_t *pstDevInfo;

    if (!g_pastLfwDev[u32DevId] || !g_pastLfwDev[u32DevId]->pstTaskStruct)
    {
        return;
    }

    pstDevInfo = &g_pastLfwDev[u32DevId]->pstTaskStruct->stDevInfo;
    if (pstDevInfo->ipu_log_param.u32IpuLogEnable)
    {
        if (pstDevInfo->ipu_log_param.addr_param[u32DevId].size)
        {
            gp_stDrvStruct->ipu_log_param.addr_param[u32DevId].used_size = pstDevInfo->ipu_log_param.addr_param[u32DevId].used_size;
        }
        if (pstDevInfo->ipu_log_param.corectrl_log_param[u32DevId].size)
        {
            gp_stDrvStruct->ipu_log_param.corectrl_log_param[u32DevId].used_size = pstDevInfo->ipu_log_param.corectrl_log_param[u32DevId].used_size;
        }
    }
}

int MI_IPU_TASK_IpuDoneIsrHandle(uint32_t dev_id)
{
    IPU_WORK_MODE_TYPE eWorkMode  = IPU_SINGLECORE_MODE;
    IPU_DevInfo_t *    pstDevInfo = &g_astDevInfo[dev_id];

    Hal_Ipu_ClearIpuDoneIrq(dev_id);
    sgs_swdisp_clearOfflineInfo(dev_id);

    if (pstDevInfo->stDevInfo.ipu_log_param.u32IpuLogEnable && pstDevInfo->stDevInfo.ipu_log_param.addr_param[dev_id].size)
    {
        if (Hal_Ipu_GetLogBufferFullStatus(dev_id))
        {
            CamOsPrintf("ERROR: IPU log buffer is full, please enlarge IPU log size\n");
        }
        Hal_Ipu_LogStop(dev_id, eWorkMode, &pstDevInfo->stDevInfo.ipu_log_param);
    }

    _MI_IPU_TASK_InvokeDoneNotifyCpu(dev_id);

    return 0;
}

static void _MI_IPU_TASK_CmdqLockAsai(MI_U32 u32DevId)
{
    if (!g_preemptASAI)
    {
        return;
    }

    CamOsSpinLockIrqSave(&gp_stDrvStruct->stASAILock.stSpinLock);
    if (gp_stDrvStruct->stASAILock.u32LockOwner != ASAI_OWNER_CPU)
    {
        gp_stDrvStruct->stASAILock.u32PendingReq = 0;
        gp_stDrvStruct->stASAILock.u32LockOwner  = ASAI_OWNER_CMDQ;
        Hal_Ipu_ForceOneshotDlaIrq2Cmdq(u32DevId, (unsigned long)gp_stDrvStruct->pChipTopSpace);
    }
    else
    {
        gp_stDrvStruct->stASAILock.u32PendingReq = ASAI_PENDING_CMDQ;
    }
    CamOsSpinUnlockIrqRestore(&gp_stDrvStruct->stASAILock.stSpinLock);
}

static void _MI_IPU_TASK_CmdqUnlockAsai(MI_U32 u32DevId)
{
    if (!g_preemptASAI)
    {
        return;
    }

    CamOsSpinLockIrqSave(&gp_stDrvStruct->stASAILock.stSpinLock);
    if (gp_stDrvStruct->stASAILock.u32LockOwner == ASAI_OWNER_CMDQ)
    {
        gp_stDrvStruct->stASAILock.u32LockOwner = ASAI_OWNER_NONE;
        if (gp_stDrvStruct->stASAILock.u32PendingReq == ASAI_PENDING_CPU)
        {
            gp_stDrvStruct->stASAILock.u32PendingReq = 0;
            gp_stDrvStruct->stASAILock.u32LockOwner  = ASAI_OWNER_CPU;
            CamOsTsemUp(&gp_stDrvStruct->stASAILock.stSem);
        }
    }
    else
    {
        CamOsPrintf("[cmdq unlock asai]error, ASAI owner is unexpect: %d\n", gp_stDrvStruct->stASAILock.u32LockOwner);
    }
    CamOsSpinUnlockIrqRestore(&gp_stDrvStruct->stASAILock.stSpinLock);
}

static void _MI_IPU_TASK_CpuLockAsai(void)
{
    int s32WaitLock = 0;

    if (!g_preemptASAI)
    {
        return;
    }

    CamOsSpinLockIrqSave(&gp_stDrvStruct->stASAILock.stSpinLock);
    if (gp_stDrvStruct->stASAILock.u32LockOwner != ASAI_OWNER_CMDQ)
    {
        gp_stDrvStruct->stASAILock.u32PendingReq = 0;
        gp_stDrvStruct->stASAILock.u32LockOwner  = ASAI_OWNER_CPU;
    }
    else
    {
        gp_stDrvStruct->stASAILock.u32PendingReq = ASAI_PENDING_CPU;
        s32WaitLock                              = 1;
    }
    CamOsSpinUnlockIrqRestore(&gp_stDrvStruct->stASAILock.stSpinLock);

    if (s32WaitLock)
    {
        CamOsTsemDown(&gp_stDrvStruct->stASAILock.stSem);
    }
}

static void _MI_IPU_TASK_CpuUnlockAsai(void)
{
    if (!g_preemptASAI)
    {
        return;
    }

    CamOsSpinLockIrqSave(&gp_stDrvStruct->stASAILock.stSpinLock);
    if (gp_stDrvStruct->stASAILock.u32LockOwner == ASAI_OWNER_CPU)
    {
        gp_stDrvStruct->stASAILock.u32LockOwner = ASAI_OWNER_NONE;
        if (gp_stDrvStruct->stASAILock.u32PendingReq == ASAI_PENDING_CMDQ)
        {
            gp_stDrvStruct->stASAILock.u32PendingReq = 0;
            gp_stDrvStruct->stASAILock.u32LockOwner  = ASAI_OWNER_CMDQ;
            Hal_Ipu_ForceOneshotDlaIrq2Cmdq(0, (unsigned long)gp_stDrvStruct->pChipTopSpace);
        }
    }
    else
    {
        CamOsPrintf("[cpu unlock asai]error, ASAI owner is unexpect: %d\n", gp_stDrvStruct->stASAILock.u32LockOwner);
    }
    CamOsSpinUnlockIrqRestore(&gp_stDrvStruct->stASAILock.stSpinLock);
}

void MI_IPU_TASK_LockRegWriteMethod(MI_U32 u32DevId)
{
    if (u32DevId == 0 && g_preemptASAI)
    {
        CamOsTsemDown(&gp_stDrvStruct->stASAILock.stLockRegWMethod);
    }
}

void MI_IPU_TASK_UnlockRegWriteMethod(MI_U32 u32DevId)
{
    if (u32DevId == 0 && g_preemptASAI)
    {
        CamOsTsemUp(&gp_stDrvStruct->stASAILock.stLockRegWMethod);
    }
}

int MI_IPU_TASK_CmdqIpuDoneIsrHandle(uint32_t dev_id)
{
    MI_U8  u8MsgH, u8Msg;
    MI_U32 u16Status, u32ChnId;
    MI_U64 u64Cycle;
    void * pCmdqInterface;

    u16Status = Hal_Ipu_GetCmdqIpuDoneStatus();
    u32ChnId  = Hal_Ipu_GetCmdqIpuIpuChnId();
    Hal_Ipu_ClearCmdqIpuDoneStatus();
    Hal_Ipu_ClearOneshotDlaIrq2Cpu(dev_id);
    u8MsgH = u16Status >> 8;
    u8Msg  = u16Status;
    if (u8MsgH == 0)
    {
        u64Cycle                            = Hal_Ipu_GetIpuDoneCycle(dev_id);
        gp_stDrvStruct->stASAILock.u64Cycle = u64Cycle;
        _MI_IPU_TASK_GetDmaMemStat(dev_id, IPU_SINGLECORE_MODE, &gp_stDrvStruct->stASAILock.stDmaStat);
        _MI_IPU_TASK_RecordUtil(dev_id, 0, u64Cycle, u32ChnId);
        _MI_IPU_TASK_CmdqUnlockAsai(dev_id);
        Hal_Ipu_GetDevPrivateData(&pCmdqInterface);
        if (pCmdqInterface)
        {
            CamOsTsemUp(&gp_stDrvStruct->stAiispTestSem);
        }
    }
    else if (u8MsgH == 2 && u8Msg == 2)
    {
        _MI_IPU_TASK_CmdqLockAsai(dev_id);
    }

    return 0;
}

int MI_IPU_TASK_SwdispIsrHandle(uint32_t dev_id)
{
    uint32_t              u32TaskId = 0;
    EN_SWDISP_FUNC_STATUS eFuncRet;

    Hal_Ipu_GetSwdispTask(dev_id, &u32TaskId);
    eFuncRet = sgs_swdisp_dispatchCallbackOffline(dev_id, u32TaskId);
    if (eFuncRet)
    {
        CamOsPrintf("swdisp handle fail return %d\n", eFuncRet);
    }
    Hal_Ipu_ClearSwdispIrq(dev_id);

    return 0;
}

static MI_IPU_MemAlign_t *_MI_IPU_TASK_FindSwdispMem(uint32_t u32DevId, uint64_t PhyAddr)
{
    MI_IPU_SwdispInfo_t *pstSwdispMem = g_apstRunSwdispMem[u32DevId];
    MI_IPU_MemAlign_t *  pstMem       = NULL;
    int                  count;

    if (pstSwdispMem->stVarMem.phyAddr == PhyAddr && pstSwdispMem->stVarMem.pVirtAddr)
    {
        pstMem = &pstSwdispMem->stVarMem;
    }
    for (count = 0; count < IPU_SWDISP_MEM_NUM; count++)
    {
        if (pstSwdispMem->stTensorMem[count].phyAddr == PhyAddr && pstSwdispMem->stTensorMem[count].pVirtAddr
            && (!pstMem || pstSwdispMem->stTensorMem[count].u32MemSize > pstMem->u32MemSize))
        {
            pstMem = &pstSwdispMem->stTensorMem[count];
        }
    }
    if (!pstMem)
    {
        CamOsPrintf("Get Swdisp memory fail dev%u, phyaddr 0x%llx\n", u32DevId, PhyAddr);
    }

    return pstMem;
}

void *MI_IPU_TASK_SwdispPa2Va(uint32_t u32DevId, uint64_t PhyAddr)
{
    MI_IPU_MemAlign_t *pstMem = _MI_IPU_TASK_FindSwdispMem(u32DevId, PhyAddr);

    return pstMem ? pstMem->pVirtAddr : NULL;
}

uint32_t MI_IPU_TASK_SwdispGetSize(uint32_t u32DevId, uint64_t PhyAddr)
{
    MI_IPU_MemAlign_t *pstMem = _MI_IPU_TASK_FindSwdispMem(u32DevId, PhyAddr);

    return pstMem ? pstMem->u32MemSize : 0;
}

void MI_IPU_TASK_InitGlobalVar(void)
{
    int i;

    CamOsMemset(&g_stGlobalVar, 0, sizeof(g_stGlobalVar));

    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        CamOsTsemInit(&g_stGlobalVar.stIpuUnlockTsem[i], 0);
    }

    CamOsTsemInit(&g_stGlobalVar.stGlobalFifoWait.stWaitFifoSem, 0);
    sgs_swdisp_init();

    for (i = 0; i < E_DEV_IN_USE_MAX; i++)
    {
        CamOsTsemInit(&g_stGlobalVar.astDevInUseTsem[i], 1);
    }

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

void MI_IPU_TASK_DeinitGlobalVar(void)
{
    int i;

    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        CamOsTsemDeinit(&g_stGlobalVar.stIpuUnlockTsem[i]);
    }

    CamOsTsemDeinit(&g_stGlobalVar.stGlobalFifoWait.stWaitFifoSem);
    sgs_swdisp_deinit();

    for (i = 0; i < E_DEV_IN_USE_MAX; i++)
    {
        CamOsTsemDeinit(&g_stGlobalVar.astDevInUseTsem[i]);
    }

    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        CamOsSpinDeinit(&g_stGlobalVar.stWaitTaskStruct[i].stWaitTaskDoneLock);
    }

    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        CamOsTsemDeinit(&g_stGlobalVar.astShutdownParam[i].stShutdownTsem);
    }

    CamOsTsemDeinit(&g_stGlobalVar.astCancelTask.tCancelTask);
    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        CamOsTsemDeinit(&g_stGlobalVar.astCancelTask.tWaitRiscvDone[i]);
        CamOsTsemDeinit(&g_stGlobalVar.astCancelTask.tSem[i]);
    }
}

void MI_IPU_TASK_DevInUseLock(DevInUse_Type_e type)
{
    CamOsTsemDown(&g_stGlobalVar.astDevInUseTsem[type]);
}

void MI_IPU_TASK_DevInUseUnlock(DevInUse_Type_e type)
{
    CamOsTsemUp(&g_stGlobalVar.astDevInUseTsem[type]);
}

void MI_IPU_TASK_MappingChipTopIpuSpace(ipu_dev_t **ppstIpuDev, IPU_Task_Struct_t **ppastTaskStruct, MI_IPU_drv_struct_t *pstDrvStruct)
{
    MI_U32 u32DevId;

    pstDrvStruct->pChipTopSpace = CamOsIoremap(IPU_CHIPTOP_BASE, IPU_CHIPTOP_SIZE);
    pstDrvStruct->pIpuSpace     = CamOsIoremap(IPU_REG_BASE, IPU_REG_SIZE);

    for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
    {
        pstDrvStruct->paTaskStruct[u32DevId] = &g_astDevInfo[u32DevId];
    }

    Hal_Ipu_DevInit(pstDrvStruct->pIpuSpace, pstDrvStruct->pChipTopSpace);

    for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
    {
        g_stIpuDev.ccif_ctrl_block[u32DevId].p_ctrl        = NULL;
        g_stIpuDev.ccif_ctrl_block[u32DevId].p_perf_tuning = NULL;
        g_stIpuDev.ipu_riscv_irq[u32DevId].ipu_int_irq     = pstDrvStruct->pIpuSpace + IPU_RISCV_IRQ(u32DevId);
        g_stIpuDev.ipu_riscv_irq[u32DevId].int_irq         = NULL;
        g_stIpuDev.p_riscv_remap_group0[u32DevId]          = NULL;
        g_stIpuDev.p_riscv_remap_group1[u32DevId]          = NULL;
        g_stIpuDev.riscv_reg[u32DevId].riscv_pc_info       = NULL;
    }
    g_stIpuDev.p_ipu_hw_sema   = NULL;
    g_stIpuDev.p_ipu_dummy_reg = NULL;

    *ppstIpuDev = &g_stIpuDev;
    for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
    {
        ppastTaskStruct[u32DevId] = pstDrvStruct->paTaskStruct[u32DevId];
    }
    gp_stDrvStruct = pstDrvStruct;
    gp_stTaskRq    = &pstDrvStruct->st_task_rq;
}

void MI_IPU_TASK_UnmapChipTopIpuSpace(ipu_dev_t **ppstIpuDev, MI_IPU_drv_struct_t *pstDrvStruct)
{
    MI_IPU_Iounmap_Wrapper(pstDrvStruct->pChipTopSpace);
    MI_IPU_Iounmap_Wrapper(pstDrvStruct->pIpuSpace);
    *ppstIpuDev = &g_stIpuDev;
}

static MI_S32 _MI_IPU_TASK_GetTaskBlock(MI_U32 u32DevId, MI_IPU_LFW_Dev_t *pstLfwDev)
{
    pstLfwDev->pstTaskStruct = gp_stDrvStruct->paTaskStruct[u32DevId];

    return 0;
}

static MI_S32 _MI_IPU_TASK_InitIpuCore(MI_U32 u32DevId)
{
    MI_S32 s32Ret = 0;

    if (!gp_stDrvStruct->bIpuTopInit)
    {
        if (!gp_stDrvStruct->u32ReleaseDla)
        {
            gp_stDrvStruct->u32ReleaseDla = 1;
            Hal_Ipu_ChipTopReleaseDla((unsigned long)gp_stDrvStruct->pChipTopSpace);
            CamOsUsDelay(10);
            Hal_Ipu_DisableIsoEn((unsigned long)gp_stDrvStruct->pChipTopSpace);
        }
        Hal_Ipu_ChipTopPowerOn((unsigned long)gp_stDrvStruct->pChipTopSpace);
        gp_stDrvStruct->bIpuTopInit = TRUE;
    }

    if (u32DevId < IPU_CORE_NUM)
    {
        if (!gp_stDrvStruct->bIpuCoreInit[u32DevId])
        {
            Hal_Ipu_PowerOnByCore(u32DevId, (unsigned long)gp_stDrvStruct->pChipTopSpace);
            gp_stDrvStruct->bIpuCoreInit[u32DevId] = TRUE;
        }
    }
    else
    {
        CamOsPrintf("Error: do not support ipu%u\n", u32DevId);
        return E_IPU_ERR_FAILED;
    }

    return s32Ret;
}

static void _MI_IPU_TASK_ShutdownIpuCore(MI_U32 u32DevId, DestroyDev_Type_e type)
{
    Hal_Ipu_DisableIpu(u32DevId);

    if (type == E_DESTROY_DEV_SHUTDOWN)
    {
        Hal_Ipu_PowerOffByCore(u32DevId, (unsigned long)gp_stDrvStruct->pChipTopSpace, 1);
    }
    else
    {
        Hal_Ipu_PowerOffByCore(u32DevId, (unsigned long)gp_stDrvStruct->pChipTopSpace, 0);
    }
}

void MI_IPU_TASK_ShutdownSysTop(void)
{
    Hal_Ipu_ChipTopPowerOff((unsigned long)gp_stDrvStruct->pChipTopSpace);
}

void MI_IPU_TASK_SaveDevPower(MI_U32 u32Mask, MI_BOOL bUnlock)
{
    MI_U32 u32DevId;
    MI_U32 u32PrevOnline;

    if (!u32Mask)
    {
        return;
    }

    CamOsTsemDown(&gp_stDrvStruct->stPowerManage.stTsem);
    gp_stDrvStruct->stPowerManage.aTid[0] = CamOsThreadGetID();
    u32PrevOnline                         = gp_stDrvStruct->stPowerManage.u32Online;

    for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
    {
        if (u32Mask & (1 << u32DevId))
        {
            if (gp_stDrvStruct->stPowerManage.u32Lock & (1 << u32DevId))
            {
                if (bUnlock == TRUE)
                {
                    gp_stDrvStruct->stPowerManage.u32Lock &= ~(1 << u32DevId);
                    if (gp_stDrvStruct->stPowerManage.u32Online & (1 << u32DevId))
                    {
                        gp_stDrvStruct->stPowerManage.u32Online &= ~(1 << u32DevId);
                        Hal_Ipu_CoreClockOff(u32DevId, (unsigned long)gp_stDrvStruct->pChipTopSpace);
                    }
                }
            }
            else if (gp_stDrvStruct->stPowerManage.u32Online & (1 << u32DevId))
            {
                gp_stDrvStruct->stPowerManage.u32Online &= ~(1 << u32DevId);
                Hal_Ipu_CoreClockOff(u32DevId, (unsigned long)gp_stDrvStruct->pChipTopSpace);
            }
        }
    }

    if (u32PrevOnline && !gp_stDrvStruct->stPowerManage.u32Online)
    {
        Hal_Ipu_TopClockOff((unsigned long)gp_stDrvStruct->pChipTopSpace);
    }
    CamOsTsemUp(&gp_stDrvStruct->stPowerManage.stTsem);
}

void MI_IPU_TASK_RestoreDevPower(MI_U32 u32Mask, MI_BOOL bLock)
{
    MI_U32 u32DevId;

    if (!u32Mask)
    {
        return;
    }

    CamOsTsemDown(&gp_stDrvStruct->stPowerManage.stTsem);
    gp_stDrvStruct->stPowerManage.aTid[1] = CamOsThreadGetID();

    if (!gp_stDrvStruct->stPowerManage.u32Online)
    {
        Hal_Ipu_TopClockOn((unsigned long)gp_stDrvStruct->pChipTopSpace);
    }

    for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
    {
        if (!(u32Mask & (1 << u32DevId)))
        {
            continue;
        }

        if (!(gp_stDrvStruct->stPowerManage.u32Online & (1 << u32DevId)))
        {
            gp_stDrvStruct->stPowerManage.u32Online |= 1 << u32DevId;
            Hal_Ipu_CoreClockOn(u32DevId, (unsigned long)gp_stDrvStruct->pChipTopSpace);
        }

        if (bLock == TRUE)
        {
            gp_stDrvStruct->stPowerManage.u32Lock |= 1 << u32DevId;
        }
    }
    CamOsTsemUp(&gp_stDrvStruct->stPowerManage.stTsem);
}

static void _MI_IPU_TASK_CopyIpuLogParam(ipu_log_param *pDest, ipu_log_param *pSrc)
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

void MI_IPU_TASK_UpdateIpuLogParam(ipu_log_param *pIpuLogParam)
{
    MI_S32 s32DevId;

    for (s32DevId = 0; s32DevId < IPU_CORE_NUM; s32DevId++)
    {
        if (g_pastLfwDev[s32DevId])
        {
            _MI_IPU_TASK_CopyIpuLogParam(&g_pastLfwDev[s32DevId]->pstTaskStruct->stDevInfo.ipu_log_param, pIpuLogParam);
        }
    }
}

void MI_IPU_TASK_UpdateSerialMode(MI_U32 u32SerialMode, MI_U32 u32DevId)
{
    if (u32DevId < IPU_CORE_NUM && g_pastLfwDev[u32DevId])
    {
        g_pastLfwDev[u32DevId]->pstTaskStruct->stDevInfo.u32SerialMode = u32SerialMode;
    }
}

static void _MI_IPU_TASK_WaitFreeCore(MI_U32 u32DevId)
{
    MI_IPU_CoreSem_t *pstCoreSem = &gp_stDrvStruct->stCoreSem;

    CamOsTsemDown(&pstCoreSem->astTaskSem[u32DevId]);
}

static void _MI_IPU_TASK_FreeCore(MI_U32 u32DevId)
{
    MI_IPU_CoreSem_t *pstCoreSem = &gp_stDrvStruct->stCoreSem;

    CamOsTsemUp(&pstCoreSem->astTaskSem[u32DevId]);
}

static void _MI_IPU_TASK_EnableIpuTask(MI_U32 u32DevId)
{
    IPU_RUN_QUEUE_UpdateTaskQueue(gp_stTaskRq, u32DevId, 1);
}

static void _MI_IPU_TASK_DisableIpuTask(MI_U32 u32DevId)
{
    MI_S32 s32Ret;

    s32Ret = IPU_RUN_QUEUE_UpdateTaskQueue(gp_stTaskRq, u32DevId, 0);
    if (s32Ret == CORE_STAT_BUSY)
    {
        _MI_IPU_TASK_WaitFreeCore(u32DevId);
    }
}

static void _MI_IPU_TASK_VariableSem(MI_U32 u32DevId, MI_U32 op)
{
    MI_IPU_CoreSem_t *pstCoreSem = &gp_stDrvStruct->stCoreSem;

    if (op == VARIABLE_SEM_DOWN)
    {
        CamOsTsemDown(&pstCoreSem->astVariablesem[u32DevId]);
    }
    else
    {
        CamOsTsemUp(&pstCoreSem->astVariablesem[u32DevId]);
    }
}

static void _MI_IPU_TASK_SuspendUpdateVariable(MI_U32 u32DevId)
{
    _MI_IPU_TASK_VariableSem(u32DevId, VARIABLE_SEM_DOWN);
}

static void _MI_IPU_TASK_WaitUpdateVariable(MI_U32 u32DevId)
{
    _MI_IPU_TASK_VariableSem(u32DevId, VARIABLE_SEM_DOWN);
}

static void _MI_IPU_TASK_FinishUpdateVariable(MI_U32 u32DevId)
{
    _MI_IPU_TASK_VariableSem(u32DevId, VARIABLE_SEM_UP);
}

static MI_BOOL _MI_IPU_TASK_ResumeTaskEntityStatus(MI_U32 u32DevId)
{
    MI_IPU_DevInfo_t *pstDevInfo = &gp_stDrvStruct->stDevInfo;

    return CAM_OS_READ_ONCE(pstDevInfo->abResumeTask[u32DevId]);
}

static void _MI_IPU_TASK_NeedResumeTaskEntity(MI_U32 u32DevId)
{
    MI_IPU_DevInfo_t *pstDevInfo = &gp_stDrvStruct->stDevInfo;

    CAM_OS_WRITE_ONCE(pstDevInfo->abResumeTask[u32DevId], TRUE);
}

static void _MI_IPU_TASK_ResumeTaskEntity(MI_U32 u32DevId)
{
    MI_IPU_DevInfo_t *pstDevInfo = &gp_stDrvStruct->stDevInfo;

    CAM_OS_WRITE_ONCE(pstDevInfo->abResumeTask[u32DevId], FALSE);
    CamOsTsemUp(&gp_stDrvStruct->stCoreSem.astResumeSem[u32DevId]);
}

static void _MI_IPU_TASK_SuspendIpuTask(MI_U32 u32DevId)
{
    MI_S32 s32Ret;

    s32Ret = IPU_RUN_QUEUE_SuspendTaskQueue(gp_stTaskRq, u32DevId);
    if (s32Ret == CORE_STAT_BUSY)
    {
        _MI_IPU_TASK_SuspendUpdateVariable(u32DevId);
    }
}

static void _MI_IPU_TASK_ResumeIpuTask(MI_U32 u32DevId)
{
    IPU_RUN_QUEUE_ResumeTaskQueue(gp_stTaskRq, u32DevId);
    if (_MI_IPU_TASK_ResumeTaskEntityStatus(u32DevId) == TRUE)
    {
        _MI_IPU_TASK_ResumeTaskEntity(u32DevId);
    }
}

static MI_S32 _MI_IPU_TASK_AllocVariableBuffer(MI_U32 u32DevId, MI_U32 u32MaxVariableBufSize, MI_PHY *pu64Phyaddr)
{
    MI_U8  au8Str[32];
    MI_U32 u32Try = IPU_VARIABLE_TRY;
    MI_S32 s32Ret;

    if (!u32MaxVariableBufSize)
    {
        return 0;
    }

    CamOsSnprintf((char *)au8Str, sizeof(au8Str), "%s_%d", IPU_VARIABLE_NAME, u32DevId);
    while (u32Try)
    {
        s32Ret = g_miSysInternalApis.mi_sys_PrivateDevChnHeapAlloc(gp_stDrvStruct->ipuSysDrvHandle, -1, NULL, au8Str, u32MaxVariableBufSize, pu64Phyaddr, TRUE);
        if (!s32Ret)
        {
            return 0;
        }
        CamOsPrintf("try to increase ipu variable\n");
        CamOsMsSleep(100);
        u32Try--;
    }

    return E_IPU_ERR_NOBUF;
}

static MI_S32 _MI_IPU_TASK_IncreaseVariable(MI_IPU_VarParam_t *pstVarParam)
{
    MI_S32            s32Ret                = 0;
    MI_U32            u32DevId              = pstVarParam->u32DevId;
    MI_U32            u32VariableGroup      = pstVarParam->u32VariableGroup;
    MI_U32            u32MaxVariableBufSize = pstVarParam->u32MaxVariableBufSize;
    MI_IPU_DevInfo_t *pstDevInfo            = &gp_stDrvStruct->stDevInfo;
    MI_PHY            u64PhyAddr;
    MI_U32            u32CurrentOwner;
    MI_U32            u32MaxVariableBufSizeTemp = pstDevInfo->au32MaxVariableSize[u32DevId];

    if (u32MaxVariableBufSize > pstDevInfo->au32MaxVariableSize[u32DevId])
    {
        _MI_IPU_TASK_SuspendIpuTask(u32DevId);

        u32CurrentOwner = pstDevInfo->au32VariableOwner[u32DevId];
        u64PhyAddr      = pstDevInfo->astVariableGroupInfo[u32CurrentOwner].astVarInfo[u32DevId].u64VariableAddr;
        if (pstDevInfo->au32MaxVariableSize[u32DevId] != pstDevInfo->astVariableGroupInfo[u32CurrentOwner].astVarInfo[u32DevId].u32MaxVariableBufSize)
        {
            CamOsPrintf("Error: increase variable info is wrong, %u %u\n", pstDevInfo->au32MaxVariableSize[u32DevId],
                        pstDevInfo->astVariableGroupInfo[u32CurrentOwner].astVarInfo[u32DevId].u32MaxVariableBufSize);
        }

        if (u64PhyAddr)
        {
            g_miSysInternalApis.mi_sys_PrivateDevChnHeapFree(gp_stDrvStruct->ipuSysDrvHandle, -1, u64PhyAddr);
            pstDevInfo->astVariableGroupInfo[u32CurrentOwner].astVarInfo[u32DevId].u64VariableAddr = 0;
        }

        s32Ret = _MI_IPU_TASK_AllocVariableBuffer(u32DevId, u32MaxVariableBufSize, &u64PhyAddr);
        if (s32Ret)
        {
            CamOsPrintf("Error: out of memory while expanding variable buffer of core[%u], current size is %u, required size is %u\n", u32DevId, u32MaxVariableBufSizeTemp,
                        u32MaxVariableBufSize);
            s32Ret = _MI_IPU_TASK_AllocVariableBuffer(u32DevId, u32MaxVariableBufSizeTemp, &u64PhyAddr);
            if (s32Ret)
            {
                CamOsPrintf("Error: out of memory while allocating original buffer of core[%u], required size is %u\n", u32DevId, u32MaxVariableBufSizeTemp);
                pstDevInfo->astVariableGroupInfo[u32CurrentOwner].astVarInfo[u32DevId].u32MaxVariableBufSize = 0;
                pstDevInfo->au32MaxVariableSize[u32DevId]                                                    = 0;
            }
            else
            {
                pstDevInfo->astVariableGroupInfo[u32CurrentOwner].astVarInfo[u32DevId].u64VariableAddr = u64PhyAddr;
            }
            _MI_IPU_TASK_ResumeIpuTask(u32DevId);
            return E_IPU_ERR_NOBUF;
        }

        pstDevInfo->au32MaxVariableSize[u32DevId] = u32MaxVariableBufSize;
        if (pstDevInfo->au32VariableOwner[u32DevId] != u32VariableGroup)
        {
            pstDevInfo->au32VariableOwner[u32DevId] = u32VariableGroup;
        }
        pstDevInfo->astVariableGroupInfo[u32VariableGroup].astVarInfo[u32DevId].u32MaxVariableBufSize = u32MaxVariableBufSize;
        pstDevInfo->astVariableGroupInfo[u32VariableGroup].astVarInfo[u32DevId].u64VariableAddr       = u64PhyAddr;

        _MI_IPU_TASK_ResumeIpuTask(u32DevId);
    }
    else if (u32MaxVariableBufSize > pstDevInfo->astVariableGroupInfo[u32VariableGroup].astVarInfo[u32DevId].u32MaxVariableBufSize)
    {
        pstDevInfo->astVariableGroupInfo[u32VariableGroup].astVarInfo[u32DevId].u32MaxVariableBufSize = u32MaxVariableBufSize;
    }

    pstDevInfo->astVariableGroupInfo[u32VariableGroup].as32VariableRefCnt[u32DevId]++;

    return s32Ret;
}

static MI_S32 _MI_IPU_TASK_DecreaseVariable(MI_IPU_VarParam_t *pstVarParam)
{
    MI_S32            i, s32Ret        = 0;
    MI_U32            u32DevId         = pstVarParam->u32DevId;
    MI_U32            u32VariableGroup = pstVarParam->u32VariableGroup;
    MI_IPU_DevInfo_t *pstDevInfo       = &gp_stDrvStruct->stDevInfo;
    MI_PHY            u64PhyAddr;
    MI_U32            u32CurrentOwner = 0;
    MI_U32            u32MaxSize      = 0;

    if (pstDevInfo->astVariableGroupInfo[u32VariableGroup].as32VariableRefCnt[u32DevId] <= 0)
    {
        return 0;
    }

    pstDevInfo->astVariableGroupInfo[u32VariableGroup].as32VariableRefCnt[u32DevId]--;
    if (pstDevInfo->astVariableGroupInfo[u32VariableGroup].as32VariableRefCnt[u32DevId] || pstDevInfo->au32VariableOwner[u32DevId] != u32VariableGroup)
    {
        return 0;
    }

    _MI_IPU_TASK_SuspendIpuTask(u32DevId);

    for (i = 0; i < IPU_VAR_GROUP_NUM; i++)
    {
        if (pstDevInfo->astVariableGroupInfo[i].as32VariableRefCnt[u32DevId])
        {
            if (pstDevInfo->astVariableGroupInfo[i].astVarInfo[u32DevId].u32MaxVariableBufSize > u32MaxSize)
            {
                u32MaxSize      = pstDevInfo->astVariableGroupInfo[i].astVarInfo[u32DevId].u32MaxVariableBufSize;
                u32CurrentOwner = i;
            }
        }
    }

    u64PhyAddr = pstDevInfo->astVariableGroupInfo[u32VariableGroup].astVarInfo[u32DevId].u64VariableAddr;
    if (pstDevInfo->au32MaxVariableSize[u32DevId] != pstDevInfo->astVariableGroupInfo[u32VariableGroup].astVarInfo[u32DevId].u32MaxVariableBufSize)
    {
        CamOsPrintf("Error: decrease variable info is wrong, %u %u\n", pstDevInfo->au32MaxVariableSize[u32DevId],
                    pstDevInfo->astVariableGroupInfo[u32VariableGroup].astVarInfo[u32DevId].u32MaxVariableBufSize);
    }

    if (u64PhyAddr)
    {
        g_miSysInternalApis.mi_sys_PrivateDevChnHeapFree(gp_stDrvStruct->ipuSysDrvHandle, -1, u64PhyAddr);
        pstDevInfo->astVariableGroupInfo[u32VariableGroup].astVarInfo[u32DevId].u64VariableAddr = 0;
        u64PhyAddr                                                                              = 0;
    }
    pstDevInfo->astVariableGroupInfo[u32VariableGroup].astVarInfo[u32DevId].u32MaxVariableBufSize = 0;

    s32Ret = _MI_IPU_TASK_AllocVariableBuffer(u32DevId, u32MaxSize, &u64PhyAddr);
    if (s32Ret)
    {
        CamOsPrintf("Error: out of memory while allocating variable buffer of core[%u], required size is %u\n", u32DevId, u32MaxSize);
        pstDevInfo->astVariableGroupInfo[u32CurrentOwner].astVarInfo[u32DevId].u32MaxVariableBufSize = 0;
        pstDevInfo->au32MaxVariableSize[u32DevId]                                              = 0;
        pstDevInfo->au32VariableOwner[u32DevId]                                                = u32CurrentOwner;
        pstDevInfo->astVariableGroupInfo[u32CurrentOwner].astVarInfo[u32DevId].u64VariableAddr = 0;
        _MI_IPU_TASK_ResumeIpuTask(u32DevId);
        return E_IPU_ERR_NOBUF;
    }

    pstDevInfo->au32MaxVariableSize[u32DevId]                                              = u32MaxSize;
    pstDevInfo->au32VariableOwner[u32DevId]                                                = u32CurrentOwner;
    pstDevInfo->astVariableGroupInfo[u32CurrentOwner].astVarInfo[u32DevId].u64VariableAddr = u64PhyAddr;

    _MI_IPU_TASK_ResumeIpuTask(u32DevId);

    return s32Ret;
}

static MI_S32 _MI_IPU_TASK_ScaleVariable(MI_IPU_VarParam_t *pstVarParam)
{
    MI_S32 s32Ret;

    if (pstVarParam->bCreate == TRUE)
    {
        s32Ret = _MI_IPU_TASK_IncreaseVariable(pstVarParam);
    }
    else
    {
        s32Ret = _MI_IPU_TASK_DecreaseVariable(pstVarParam);
    }

    return s32Ret;
}

static MI_S32 _MI_IPU_TASK_GetVariableRefCnt(MI_U32 u32DevId)
{
    MI_S32            i, s32RefCnt = 0;
    MI_IPU_DevInfo_t *pstDevInfo   = &gp_stDrvStruct->stDevInfo;

    for (i = 0; i < IPU_VAR_GROUP_NUM; i++)
    {
        s32RefCnt += pstDevInfo->astVariableGroupInfo[i].as32VariableRefCnt[u32DevId];
    }

    return s32RefCnt;
}

static void _MI_IPU_TASK_ReleaseDev(MI_U32 u32DevId, DestroyDev_Type_e type)
{
    MI_IPU_LFW_Dev_t *pstLfwDev = g_pastLfwDev[u32DevId];

    _MI_IPU_TASK_DisableIpuTask(u32DevId);
    MI_IPU_TASK_RestoreDevPower(1 << u32DevId, FALSE);
    if (!pstLfwDev->u32Actived && type == E_DESTROY_DEV_SHUTDOWN)
    {
        type = E_DESTROY_DEV_CLEAN;
    }
    Hal_Ipu_LogStop(u32DevId, IPU_SINGLECORE_MODE, &pstLfwDev->pstTaskStruct->stDevInfo.ipu_log_param);
    _MI_IPU_TASK_ShutdownIpuCore(u32DevId, type);

    if (u32DevId == 0)
    {
        MI_IPU_IMPL_Reset();
        MI_IPU_IMPL_PutCmdqService();
    }

    CamOsMemRelease(pstLfwDev);
    g_pastLfwDev[u32DevId] = NULL;

    gp_stDrvStruct->u32IpuAliveStatus &= ~(1 << u32DevId);
    gp_stDrvStruct->stPowerManage.u32Online &= ~(1 << u32DevId);
    gp_stDrvStruct->bIpuCoreInit[u32DevId] = FALSE;
    CamOsPrintf("------shutdown IPU%u------\n", u32DevId);
}

MI_S32 MI_IPU_TASK_CreateDev(MI_U32 u32DevId, MI_IPU_InitParam_t *pstInitParam, MI_U32 u32TaskDepth, MI_U32 u32TaskDepth_RT)
{
    MI_S32            s32Ret;
    MI_IPU_LFW_Dev_t *pstLfwDev;
    MI_IPU_VarParam_t stVarParam;

    CamOsMemset(&stVarParam, 0, sizeof(stVarParam));
    stVarParam.u32VariableGroup      = pstInitParam->u32VariableGroup;
    stVarParam.u32MaxVariableBufSize = pstInitParam->u32MaxVariableBufSize;
    stVarParam.u32DevId              = u32DevId;
    stVarParam.bCreate               = TRUE;

    if (!g_pastLfwDev[u32DevId])
    {
        if (!u32TaskDepth)
        {
            CamOsPrintf("do not allow task depth to be 0\n");
            return -1;
        }

        pstLfwDev = CamOsMemCalloc(1, sizeof(MI_IPU_LFW_Dev_t));
        if (!pstLfwDev)
        {
            CamOsPrintf("fail to allocate memory for ipu channel\n");
            return E_IPU_ERR_NOMEM;
        }

        if (_MI_IPU_TASK_GetTaskBlock(u32DevId, pstLfwDev))
        {
            CamOsPrintf("fail to create task block for device %u\n", u32DevId);
            CamOsMemRelease(pstLfwDev);
            return -1;
        }

        MI_IPU_TASK_RestoreDevPower(1 << u32DevId, FALSE);
        if (u32DevId == 0)
        {
            Hal_Ipu_RingClkForceOn(TRUE);
            Hal_Ipu_RingEndAllTask();
            s32Ret = Hal_Ipu_RingWaitEndAll();
            Hal_Ipu_RingClkForceOn(FALSE);
            if (s32Ret)
            {
                CamOsPrintf("ipu%u does not answer\n", u32DevId);
                CamOsMemRelease(pstLfwDev);
                MI_IPU_TASK_SaveDevPower(1 << u32DevId, FALSE);
                return E_IPU_ERR_IPU_HANG;
            }
        }

        s32Ret = _MI_IPU_TASK_InitIpuCore(u32DevId);
        if (s32Ret)
        {
            CamOsMemRelease(pstLfwDev);
            MI_IPU_TASK_SaveDevPower(1 << u32DevId, FALSE);
            return s32Ret;
        }

        CamOsMemset(&pstLfwDev->pstTaskStruct->stDevInfo, 0, sizeof(IPU_Dev_Info_t));
        pstLfwDev->pstTaskStruct->stDevInfo.u32DevId = u32DevId;
        _MI_IPU_TASK_CopyIpuLogParam(&pstLfwDev->pstTaskStruct->stDevInfo.ipu_log_param, &gp_stDrvStruct->ipu_log_param);
        pstLfwDev->pstTaskStruct->stDevInfo.u32SerialMode = gp_stDrvStruct->u32SerialMode[u32DevId];

        pstLfwDev->u64TaskId             = 0;
        pstLfwDev->u64TaskCnt            = 0;
        pstLfwDev->u64TaskCnt_RT         = 0;
        pstLfwDev->u32FifoDepth          = u32TaskDepth;
        pstLfwDev->u32FifoDepth_RT       = u32TaskDepth_RT;
        pstLfwDev->u32DevId              = u32DevId;
        pstLfwDev->u32Reset              = 0;
        pstLfwDev->stCurTask.u32ThreadId = 0;
        pstLfwDev->stCurTask.u32ChnId    = 0;
        pstLfwDev->stCurTask.u64TaskId   = -1;

        gp_stDrvStruct->u32IpuAliveStatus |= 1 << u32DevId;
        MI_IPU_TASK_SaveDevPower(1 << u32DevId, FALSE);

        g_pastLfwDev[u32DevId] = pstLfwDev;
        _MI_IPU_TASK_EnableIpuTask(u32DevId);
    }

    s32Ret = _MI_IPU_TASK_ScaleVariable(&stVarParam);
    if (s32Ret && !_MI_IPU_TASK_GetVariableRefCnt(u32DevId))
    {
        _MI_IPU_TASK_ReleaseDev(u32DevId, E_DESTROY_DEV_SHUTDOWN);
    }

    return s32Ret;
}

MI_S32 MI_IPU_TASK_DestroyDev(MI_U32 u32DevId, MI_U32 u32VariableGroup, DestroyDev_Type_e type)
{
    MI_IPU_LFW_Dev_t *pstLfwDev = g_pastLfwDev[u32DevId];
    MI_IPU_VarParam_t stVarParam;

    if (pstLfwDev)
    {
        CamOsMemset(&stVarParam, 0, sizeof(stVarParam));
        stVarParam.u32VariableGroup = u32VariableGroup;
        stVarParam.u32DevId         = u32DevId;
        stVarParam.bCreate          = FALSE;
        _MI_IPU_TASK_ScaleVariable(&stVarParam);

        if (_MI_IPU_TASK_GetVariableRefCnt(u32DevId))
        {
            return 0;
        }

        _MI_IPU_TASK_ReleaseDev(u32DevId, type);
    }
    else
    {
        CamOsPrintf("destroy error: ipu%u has been destroyed\n", u32DevId);
        return E_IPU_ERR_DEV_FAIL_SHUTDOWN;
    }

    return 0;
}

MI_S32 MI_IPU_TASK_SuspendDev(MI_U32 u32DevId)
{
    MI_IPU_LFW_Dev_t *pstLfwDev = g_pastLfwDev[u32DevId];

    if (pstLfwDev)
    {
        _MI_IPU_TASK_ShutdownIpuCore(u32DevId, E_DESTROY_DEV_SHUTDOWN);
    }

    return 0;
}

MI_S32 MI_IPU_TASK_ResumeDev(MI_U32 u32DevId)
{
    MI_IPU_LFW_Dev_t *pstLfwDev = g_pastLfwDev[u32DevId];

    if (pstLfwDev)
    {
        _MI_IPU_TASK_InitIpuCore(u32DevId);
    }

    return 0;
}

static void _MI_IPU_TASK_RecordSuspendQueueProcess(MI_U32 u32DevId)
{
    if (u32DevId >= IPU_CORE_NUM)
    {
        CamOsPrintf("u32DevId=%u is wrong when record suspend queue process\n", u32DevId);
        return;
    }

    CamOsTsemDown(&gp_stDrvStruct->stSuspendQueueRecord.stTsem);
    gp_stDrvStruct->stSuspendQueueRecord.atgid[u32DevId] = CamOsThreadGetPID();
    CamOsTsemUp(&gp_stDrvStruct->stSuspendQueueRecord.stTsem);
}

static void _MI_IPU_TASK_EarseSuspendQueueProcess(MI_U32 u32DevId)
{
    CamOsTsemDown(&gp_stDrvStruct->stSuspendQueueRecord.stTsem);
    gp_stDrvStruct->stSuspendQueueRecord.atgid[u32DevId] = 0;
    CamOsTsemUp(&gp_stDrvStruct->stSuspendQueueRecord.stTsem);
}

void MI_IPU_TASK_TrackSuspendQueueProcess(pid_t tgid)
{
    MI_U32 u32DevId;

    CamOsTsemDown(&gp_stDrvStruct->stSuspendQueueRecord.stTsem);
    for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
    {
        if (tgid == gp_stDrvStruct->stSuspendQueueRecord.atgid[u32DevId])
        {
            IPU_RUN_QUEUE_RecoverCoreStat(gp_stTaskRq, u32DevId);
            IPU_RUN_QUEUE_WakeUpFirstTask(gp_stTaskRq, NULL);
            gp_stDrvStruct->stSuspendQueueRecord.atgid[u32DevId] = 0;
            break;
        }
    }
    CamOsTsemUp(&gp_stDrvStruct->stSuspendQueueRecord.stTsem);
}

MI_S32 MI_IPU_TASK_ResetDev(MI_U32 u32ResetIpu)
{
    MI_S32            s32Ret = 0;
    MI_U32            u32DevId;
    MI_IPU_LFW_Dev_t *pstLfwDev;

    MI_IPU_TASK_RestoreDevPower(u32ResetIpu, FALSE);

    for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
    {
        if (u32ResetIpu & (1 << u32DevId))
        {
            pstLfwDev = g_pastLfwDev[u32DevId];
            if (pstLfwDev)
            {
                Hal_Ipu_TryResetIpu(u32DevId);
                gp_stDrvStruct->bIpuCoreInit[u32DevId] = FALSE;
                _MI_IPU_TASK_InitIpuCore(u32DevId);
                pstLfwDev->u32Reset = 1;
                CamOsPrintf("------reset IPU%u------\n", u32DevId);
                s32Ret = 0;
            }
            else
            {
                CamOsPrintf("reset error: ipu%u has been destroyed\n", u32DevId);
                s32Ret = E_IPU_ERR_DEV_FAIL_RESET;
            }
        }
    }

    for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
    {
        if (u32ResetIpu & (1 << u32DevId))
        {
            IPU_RUN_QUEUE_RecoverCoreStat(gp_stTaskRq, u32DevId);
            IPU_RUN_QUEUE_WakeUpFirstTask(gp_stTaskRq, NULL);
            _MI_IPU_TASK_EarseSuspendQueueProcess(u32DevId);
        }
    }

    return s32Ret;
}

MI_S32 MI_IPU_TASK_RecoverDevStat(MI_U32 u32ResetIpu)
{
    MI_U32 u32DevId;

    for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
    {
        if (u32ResetIpu & (1 << u32DevId))
        {
            IPU_RUN_QUEUE_RecoverCoreStat(gp_stTaskRq, u32DevId);
            IPU_RUN_QUEUE_WakeUpFirstTask(gp_stTaskRq, NULL);
            _MI_IPU_TASK_EarseSuspendQueueProcess(u32DevId);
        }
    }

    return 0;
}

void MI_IPU_TASK_ClearVariableBuffer(MI_U32 u32VarAddr, MI_U32 u32NonStackSize, MI_U32 u32StackSize)
{
    MI_PHY u64VarAddr      = (MI_PHY)u32VarAddr << 4;
    MI_PHY u64VarAddrAlign = u64VarAddr & ~(MI_PHY)(IPU_MEM_ALIGN - 1);
    void * pVirtAddrAlign;
    MI_U32 u32VarBufSize, u32RealVarBufSize;
    MI_U32 u32VarAddrOffset;

    if (u32NonStackSize || u32StackSize)
    {
        u32VarBufSize     = u32NonStackSize + u32StackSize;
        u32VarAddrOffset  = u64VarAddr - u64VarAddrAlign;
        u32RealVarBufSize = u32VarBufSize + u32VarAddrOffset;
        pVirtAddrAlign    = g_miSysInternalApis.mi_sys_Vmap(u64VarAddrAlign, u32RealVarBufSize, FALSE);
        if (pVirtAddrAlign)
        {
            CamOsMemset(pVirtAddrAlign + u32VarAddrOffset, 0, u32VarBufSize);
            g_miSysInternalApis.mi_sys_UnVmap(pVirtAddrAlign);
        }
        else
        {
            CamOsPrintf("Error: fail to map varibale buffer 0x%llx size %u\n", u64VarAddr, u32VarBufSize);
        }
    }
}

void MI_IPU_TASK_CopyModelInfo(IPU_Model_Info_t *pDest, MI_IPU_Drv_Model_Info_t *pSrc, MI_U32 u32BatchModeIndex, MI_U32 u32SubGraphId)
{
    pDest->u8ChnId               = pSrc->u8ChnId;
    pDest->u8Valid               = pSrc->u8Valid;
    pDest->u8IpuAffinity         = pSrc->u8IpuAffinity;
    pDest->u8HeavyTask           = pSrc->u8HeavyTask;
    pDest->u8ExclusiveTask       = pSrc->u8ExclusiveTask;
    pDest->u32ModelPhyAddr       = pSrc->u32ModelPhyAddr;
    pDest->u32ModelSize          = pSrc->u32ModelSize;
    pDest->u32IpuFwPhyAddrExt    = pSrc->u32IpuFwPhyAddrExt;
    pDest->u32IpuFwSize          = pSrc->u32IpuFwSize;
    pDest->u32SwdispDataPhyAddr  = pSrc->pstDrvSubGraph[u32SubGraphId].u32SwdispDataPhyAddr;
    pDest->u32SwdispDataSize     = pSrc->pstDrvSubGraph[u32SubGraphId].u32SwdispDataSize;
    pDest->au32OfflineCmdAddr[0] = pSrc->pstDrvSubGraph[u32SubGraphId].au32OfflineCmdAddr[u32BatchModeIndex];
    pDest->au32OfflineCmdSize[0] = pSrc->pstDrvSubGraph[u32SubGraphId].au32OfflineCmdSize[u32BatchModeIndex];
    pDest->au32MmuCfgAddr[0]     = pSrc->pstDrvSubGraph[u32SubGraphId].au32MmuCfgAddr[u32BatchModeIndex];
    pDest->au32MmuCfgSize[0]     = pSrc->pstDrvSubGraph[u32SubGraphId].au32MmuCfgSize[u32BatchModeIndex];
    pDest->u32DataBufL3Size      = pSrc->u32DataBufL3Size;
}

static MI_U64 _MI_IPU_TASK_GetIpuTime(MI_U64 u64Cycle)
{
    MI_U64 u64Rem;
    MI_U64 u64Cnt;
    MI_U32 base = gp_stDrvStruct->stFreqInfo.ipu_cur_freq;

    u64Cnt = CamOsMathDivU64(u64Cycle, base, &u64Rem);
    if (u64Rem > 5)
    {
        u64Cnt++;
    }

    return u64Cnt;
}

static void _MI_IPU_TASK_PrepareTask(MI_IPU_task_entity_t *pstCurrtask, MI_IPU_InOutTensorVector_t *pstVector, MI_IPU_Drv_Model_Info_t *pstModelInfo)
{
    CamOsMemset(pstCurrtask, 0, sizeof(MI_IPU_task_entity_t));
    CamOsTsemInit(&pstCurrtask->stTsem, 0);
    pstCurrtask->u32IpuAffinity = pstVector->u32IpuAffinity;
    pstCurrtask->u32HeavyTask   = pstModelInfo->u8HeavyTask;
    pstCurrtask->s32Weight      = IPU_RUN_QUEUE_CalcTaskWeight(pstVector->s32TaskPrio);
    pstCurrtask->tid            = CamOsThreadGetID();
    pstCurrtask->tgid           = CamOsThreadGetPID();
    pstCurrtask->u32ChnId       = pstModelInfo->u8ChnId;
    CamOsSpinInit(&pstCurrtask->stSpinLock);
}

static MI_S32 _MI_IPU_TASK_PrepareIpuDevParam(MI_U32 u32DevId, IPU_Dev_Info_t *pstDevInfo, MI_IPU_Drv_Model_Info_t *pstModelInfo, IPU_Task_t *pstTask,
                                              ipu_dev_param *pstIpuDevParam, MI_U32 u32SubGraphId)
{
    if (pstModelInfo->u8HeavyTask)
    {
        pstIpuDevParam->work_mode = IPU_MULTICORE_MODE;
    }
    else
    {
        pstIpuDevParam->work_mode = IPU_SINGLECORE_MODE;
    }
    pstIpuDevParam->dev_id      = u32DevId;
    pstIpuDevParam->bSerialMode = pstDevInfo->u32SerialMode;
    pstIpuDevParam->u8Exclusive = pstModelInfo->u8ExclusiveTask;

    if (pstModelInfo->pstDrvSubGraph[u32SubGraphId].au32MmuCfgSize[pstTask->u32BatchModeIndex])
    {
        pstIpuDevParam->dma_param.mmu_en = 1;
    }
    else
    {
        pstIpuDevParam->dma_param.mmu_en = 0;
    }

    pstIpuDevParam->dma_param.l3_cfg_size  = pstTask->stModelInfo.u32DataBufL3Size;
    pstIpuDevParam->dma_param.imi_cfg_size = pstTask->stModelInfo.u32DataBufL3Size;

    if (pstModelInfo->u8HeavyTask)
    {
        pstIpuDevParam->dma_param.remap_cfg = 0xa;
    }
    else
    {
        pstIpuDevParam->dma_param.remap_cfg = 0xe;
    }
    pstIpuDevParam->dma_param.remap_cfg_mask     = 0x3;
    pstIpuDevParam->dma_param.burst_ost_num_mask = 0x3f;
    pstIpuDevParam->dma_param.burst_len_set_mask = 0x7;
    pstIpuDevParam->dma_param.mmu_cfg_addr       = pstTask->stModelInfo.au32MmuCfgAddr[pstTask->u32BatchModeIndex];
    pstIpuDevParam->dma_param.mmu_cfg_size       = pstTask->stModelInfo.au32MmuCfgSize[pstTask->u32BatchModeIndex];
    pstIpuDevParam->dma_param.l2_dma_e_qos_mask  = 0x33;
    pstIpuDevParam->dma_param.l2_dma_i_qos_mask  = 0x11;
    pstIpuDevParam->dma_param.l3_dma_qos_mask    = 0x33;

    if (u32DevId == 0)
    {
        pstIpuDevParam->u32DmaLoadSwitch    = 0x8;
        pstIpuDevParam->u32AxiModeForceEn   = 0x8;
        pstIpuDevParam->u32AxiModeForceMode = 0x80;
        pstIpuDevParam->u32EmiPortSel       = 0;
    }
    else
    {
        if (pstIpuDevParam->u8Exclusive)
        {
            pstIpuDevParam->u32DmaLoadSwitch    = 0xc;
            pstIpuDevParam->u32AxiModeForceEn   = 0xc;
            pstIpuDevParam->u32AxiModeForceMode = 0x90;
        }
        else
        {
            pstIpuDevParam->u32DmaLoadSwitch    = 0;
            pstIpuDevParam->u32AxiModeForceEn   = 0x7;
            pstIpuDevParam->u32AxiModeForceMode = 0x55;
        }
        pstIpuDevParam->u32EmiPortSel = 1;
    }
    pstIpuDevParam->u32PerfTimeoutCnt   = 0;
    pstIpuDevParam->u32EngineTimeoutCnt = 0;

    return 0;
}

static MI_S32 _MI_IPU_TASK_Invoke(IPU_Dev_Info_t *pstDevInfo, MI_IPU_Drv_CHN_t *pstCHN, MI_IPU_Drv_Model_Info_t *pstModelInfo, IPU_Task_t *pstTask,
                                  ipu_dev_param *pstIpuDevParam, MI_U32 u32SubGraphId)
{
    MI_U32                    u32OfflineAddr, u32OfflineSize;
    MI_U32                    u32StackAddr, u32NonStackAddr;
    MI_IPU_DrvModelInfoExt_t *pstModelInfoExt       = pstModelInfo->pstModelPrivate;
    SGS_ASAIInfo_t *          pstAiIspInfo          = (SGS_ASAIInfo_t *)(pstModelInfoExt + 1);
    MI_U32                    u32PrefetchTagEnable = 1;

    HaL_Ipu_PowerOnInternal(pstIpuDevParam);

    if (pstModelInfo->pstDrvSubGraph[u32SubGraphId].u32SwdispDataSize)
    {
        Hal_Ipu_UnmaskSwdispIrq(pstIpuDevParam->dev_id);
    }

    Hal_Ipu_MonitorBusClkInit(pstIpuDevParam, gp_stDrvStruct->u32MonitorBusClkEn);
    Hal_Ipu_WorkModeInit(pstIpuDevParam);

    u32StackAddr = (((MI_PHY)pstTask->u32VarAddr << 4) + pstTask->u32NonStackSize) >> 4;
    if (pstCHN->u32NonStackAlign)
    {
        u32NonStackAddr = IPU_ALIGN_UP((MI_PHY)pstTask->u32VarAddr << 4, pstCHN->u32NonStackAlign) >> 4;
    }
    else
    {
        u32NonStackAddr = pstTask->u32VarAddr;
    }
    Hal_Ipu_SetIO(pstIpuDevParam, pstModelInfo->u32ModelPhyAddr, u32NonStackAddr, u32StackAddr, pstTask);

    if (pstModelInfoExt)
    {
        if (pstModelInfoExt->bFirstFrame == TRUE)
        {
            pstModelInfoExt->bFirstFrame = FALSE;
            u32PrefetchTagEnable         = 0;
        }
        Hal_Ipu_SetBlockNum(pstIpuDevParam->dev_id, pstAiIspInfo->u32BlockNum);
        Hal_Ipu_Prefetch_Trigger(pstIpuDevParam->dev_id, pstModelInfoExt->u64ConstBufOffset, pstAiIspInfo->u32ConstBufOffsetInL3,
                                 pstModelInfoExt->u32ConstBufSizeToL3, 0, pstModelInfo->u8ChnId, u32PrefetchTagEnable);
    }

    if (pstDevInfo->ipu_log_param.u32IpuLogEnable && pstDevInfo->ipu_log_param.addr_param[pstIpuDevParam->dev_id].size)
    {
        MI_IPU_TASK_ClearVariableBuffer(pstTask->u32VarAddr, pstTask->u32NonStackSize, pstTask->u32StackSize);
        Hal_Ipu_LogStart(pstIpuDevParam, &pstDevInfo->ipu_log_param);
    }

    Hal_Ipu_TimerInit(pstIpuDevParam);

    u32OfflineAddr = pstTask->stModelInfo.au32OfflineCmdAddr[pstTask->u32BatchModeIndex];
    u32OfflineSize = pstTask->stModelInfo.au32OfflineCmdSize[pstTask->u32BatchModeIndex];
    Hal_Ipu_Trigger(pstIpuDevParam->dev_id, u32OfflineAddr, u32OfflineSize, NULL);

    return 0;
}

static void _MI_IPU_TASK_GetPerformance(MI_IPU_InOutTensorVector_t *pstVector, MI_IPU_Invoke_t *pstInvokeGrp)
{
    int    index;
    MI_U64 u64BwRead, u64BwWrite;

    pstVector->stRuntimeInfo.u64IpuTime        = 0;
    pstVector->stRuntimeInfo.u64BandWidth      = 0;
    pstVector->stRuntimeInfo.u64BandWidthRead  = 0;
    pstVector->stRuntimeInfo.u64BandWidthWrite = 0;
    for (index = 0; index < pstVector->u32TaskCnt; index++)
    {
        pstVector->stRuntimeInfo.u64IpuTime += pstInvokeGrp[index].u64Cycle;

        u64BwRead = pstInvokeGrp[index].u32BwRead * 16;
        pstVector->stRuntimeInfo.u64BandWidthRead += u64BwRead;

        u64BwWrite = pstInvokeGrp[index].u32BwWrite * 16;
        pstVector->stRuntimeInfo.u64BandWidthWrite += u64BwWrite;
    }

    pstVector->stRuntimeInfo.u64IpuTime   = _MI_IPU_TASK_GetIpuTime(pstVector->stRuntimeInfo.u64IpuTime);
    pstVector->stRuntimeInfo.u64BandWidth = pstVector->stRuntimeInfo.u64BandWidthRead + pstVector->stRuntimeInfo.u64BandWidthWrite;
}

static void _MI_IPU_TASK_CheckIpuLog(IPU_Dev_Info_t *pstDevInfo, MI_IPU_Drv_Model_Info_t *pstModelInfo)
{
    MI_U32 u32DevId;

    if (pstDevInfo && pstDevInfo->ipu_log_param.u32IpuLogEnable)
    {
        if (pstModelInfo->u8HeavyTask)
        {
            for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
            {
                if (pstDevInfo->ipu_log_param.addr_param[u32DevId].size)
                {
                    gp_stDrvStruct->ipu_log_param.addr_param[u32DevId].used_size = pstDevInfo->ipu_log_param.addr_param[u32DevId].used_size;
                }
                if (pstDevInfo->ipu_log_param.corectrl_log_param[u32DevId].size)
                {
                    gp_stDrvStruct->ipu_log_param.corectrl_log_param[u32DevId].used_size = pstDevInfo->ipu_log_param.corectrl_log_param[u32DevId].used_size;
                }
            }
        }
        else
        {
            u32DevId = pstDevInfo->u32DevId;
            if (pstDevInfo->ipu_log_param.addr_param[u32DevId].size)
            {
                gp_stDrvStruct->ipu_log_param.addr_param[u32DevId].used_size = pstDevInfo->ipu_log_param.addr_param[u32DevId].used_size;
            }
            if (pstDevInfo->ipu_log_param.corectrl_log_param[u32DevId].size)
            {
                gp_stDrvStruct->ipu_log_param.corectrl_log_param[u32DevId].used_size = pstDevInfo->ipu_log_param.corectrl_log_param[u32DevId].used_size;
            }
        }
    }
}

MI_S32 MI_IPU_TASK_PostTask(MI_IPU_InOutTensorVector_t *pstVector, void *pInvokeGrp, MI_IPU_Drv_CHN_t *pstCHN)
{
    MI_U32                       u32IpuAffinity;
    MI_S32                       i, s32Ret = 0, s32Temp, s32QueueStatus = 0;
    MI_U32                       u32Total, u32PostCnt, u32WakeupCnt;
    MI_U32                       index, u32DevId = 0, u32Choose;
    MI_U32                       u32AliveCoreStat;
    MI_IPU_Drv_Model_Info_t *    pstModelInfo              = &pstCHN->stModelInfo;
    IPU_Dev_Info_t *             pastDevInfo[IPU_CORE_NUM] = {NULL}, *pstDevInfo = NULL;
    IPU_Task_t *                 pstTask;
    MI_IPU_LFW_Dev_t *           pstLfwDev;
    MI_IPU_Invoke_t *            pstCurInvoke = NULL, *pstInvoke;
    ipu_dev_param                stIpuDevParam;
    MI_IPU_task_entity_t         stCurrTask;
    CamOsTsem_t                  stPublicWaitDoneTsem;
    MI_U32                       u32Ipu, u32BatchGrpIndex, u32NumInBatchGrp;
    MI_IPU_TensorInternal_t *    pstIO;
    MI_IPU_TensorInternal_Lfw_t *pstTaskTensor;
    MI_U32                       u32LockCore, u32LockCoreId, u32CoreMask;
    MI_IPU_Invoke_t *            pstInvokeGrp = pInvokeGrp;
    MI_IPU_MemAlign_t *          pstSwdispData;
    MI_IPU_SwdispInfo_t *        pstSwdispMem;
    MI_S32                       s32Cancel;
    MI_S32                       s32CancelWakened = 0;
    CancelTask_t *               pstCurTask;
    MI_BOOL                      bVariableAvailable;
    MI_IPU_DevInfo_t *           pstDrvDevInfo = &gp_stDrvStruct->stDevInfo;
    MI_U32                       u32VariableOwner, u32VariableBufSize;
    MI_U32                       u32SubGraphId = pstVector->u32SubGraphId;

restart:
    u32LockCore      = 0;
    u32LockCoreId    = 0;
    u32PostCnt       = 0;
    u32BatchGrpIndex = 0;
    u32NumInBatchGrp = pstVector->au32BatchGroup[0];
    pstIO            = pstVector->pstArrayTensors;

    CamOsMemset(&stPublicWaitDoneTsem, 0, sizeof(stPublicWaitDoneTsem));
    CamOsTsemInit(&stPublicWaitDoneTsem, 0);

    _MI_IPU_TASK_PrepareTask(&stCurrTask, pstVector, pstModelInfo);
    s32Cancel          = -1;
    s32CancelWakened   = 0;
    bVariableAvailable = TRUE;

    IPU_RUN_QUEUE_EnqueueTask(gp_stTaskRq, &stCurrTask);

wait_schedule:
    s32Ret = CamOsTsemDownInterruptible(&stCurrTask.stTsem);
    if (s32Ret == CAM_OS_INTERRUPTED)
    {
        IPU_RUN_QUEUE_DequeueTaskPure(gp_stTaskRq, &stCurrTask);
        CamOsTsemDeinit(&stPublicWaitDoneTsem);
        CamOsTsemDeinit(&stCurrTask.stTsem);
        CamOsSpinDeinit(&stCurrTask.stSpinLock);
        return E_IPU_ERR_INVOKE_INTERRUPT;
    }

    MI_IPU_TASK_EnableGlobalResetProtect();

    if (CAM_OS_READ_ONCE(stCurrTask.s32Status) == TASK_STATUS_CANCELED)
    {
        if (u32LockCore)
        {
            IPU_RUN_QUEUE_UpdateCoreStat(gp_stTaskRq, u32LockCoreId, 0);
        }
        IPU_RUN_QUEUE_DequeueTask(gp_stTaskRq, &stCurrTask);
        s32Cancel = 0;
        s32Ret    = E_IPU_ERR_INVOKE_CANCELED;
        goto check_cancel;
    }

    MI_IPU_TASK_DevInUseLock(E_DEV_IN_USE_INVOKE);

    u32AliveCoreStat = 0;
    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        if (g_pastLfwDev[i])
        {
            pastDevInfo[i] = &g_pastLfwDev[i]->pstTaskStruct->stDevInfo;
            u32AliveCoreStat |= 1 << i;
        }
    }

    if (!u32AliveCoreStat)
    {
        MI_IPU_TASK_DevInUseUnlock(E_DEV_IN_USE_INVOKE);
        IPU_RUN_QUEUE_DequeueTask(gp_stTaskRq, &stCurrTask);
        MI_IPU_TASK_DisableGlobalResetProtect();
        CamOsPrintf("all ipu cores were destroyed when task(%d) try to invoke\n", stCurrTask.tid);
        CamOsTsemDeinit(&stPublicWaitDoneTsem);
        CamOsTsemDeinit(&stCurrTask.stTsem);
        CamOsSpinDeinit(&stCurrTask.stSpinLock);
        return E_IPU_ERR_NO_CREATED_IPU_DEVICE;
    }

    u32IpuAffinity = pstVector->u32IpuAffinity;
    if (u32IpuAffinity == (1 << IPU_CORE_NUM) - 1)
    {
        u32IpuAffinity = pstModelInfo->u8IpuAffinity;
    }

    u32CoreMask = u32IpuAffinity & u32AliveCoreStat;
    if (!u32CoreMask)
    {
        MI_IPU_TASK_DevInUseUnlock(E_DEV_IN_USE_INVOKE);
        IPU_RUN_QUEUE_DequeueTask(gp_stTaskRq, &stCurrTask);
        MI_IPU_TASK_DisableGlobalResetProtect();
        CamOsPrintf("no available ipu core when task(%d) try to invoke, affinity=0x%x, max_core=%d, alive_core=0x%x\n", stCurrTask.tid, u32IpuAffinity,
                    IPU_CORE_NUM, u32AliveCoreStat);
        CamOsTsemDeinit(&stPublicWaitDoneTsem);
        CamOsTsemDeinit(&stCurrTask.stTsem);
        CamOsSpinDeinit(&stCurrTask.stSpinLock);
        return E_IPU_ERR_NO_AVAILABLE_DEV;
    }

    for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
    {
        if ((u32AliveCoreStat & (1 << u32DevId)) && (u32IpuAffinity & (1 << u32DevId)))
        {
            if (~IPU_RUN_QUEUE_GetCoreMask(gp_stTaskRq) & (1 << u32DevId))
            {
                u32VariableBufSize = pstModelInfo->pstDrvSubGraph[u32SubGraphId].u32NonStackSize + pstModelInfo->pstDrvSubGraph[u32SubGraphId].u32StackSize;
                if (pstVector->u32VariableSize || u32VariableBufSize <= CAM_OS_READ_ONCE(pstDrvDevInfo->au32MaxVariableSize[u32DevId]))
                {
                    s32QueueStatus = IPU_RUN_QUEUE_UpdateCoreStat(gp_stTaskRq, u32DevId, 1);
                    if (s32QueueStatus & CORE_STAT_SUSPEND)
                    {
                        MI_IPU_TASK_DevInUseUnlock(E_DEV_IN_USE_INVOKE);
                        if (IPU_RUN_QUEUE_WakeUpNextTask(gp_stTaskRq, u32DevId, 0, &stCurrTask))
                        {
                            IPU_RUN_QUEUE_GiveUpTask(gp_stTaskRq, &stCurrTask);
                        }
                        MI_IPU_TASK_DisableGlobalResetProtect();
                        goto wait_schedule;
                    }
                    u32LockCore   = 1 << u32DevId;
                    u32LockCoreId = u32DevId;
                    break;
                }
                bVariableAvailable = FALSE;
            }
        }
    }

    if (u32DevId == IPU_CORE_NUM)
    {
        MI_IPU_TASK_DevInUseUnlock(E_DEV_IN_USE_INVOKE);
        if (!bVariableAvailable)
        {
            IPU_RUN_QUEUE_DequeueTask(gp_stTaskRq, &stCurrTask);
            MI_IPU_TASK_DisableGlobalResetProtect();
            CamOsTsemDeinit(&stPublicWaitDoneTsem);
            CamOsTsemDeinit(&stCurrTask.stTsem);
            CamOsSpinDeinit(&stCurrTask.stSpinLock);
            return E_IPU_ERR_ILLEGAL_TENSOR_BUFFER_SIZE;
        }
        if (IPU_RUN_QUEUE_WakeUpFirstTask(gp_stTaskRq, &stCurrTask))
        {
            IPU_RUN_QUEUE_GiveUpTask(gp_stTaskRq, &stCurrTask);
        }
        MI_IPU_TASK_DisableGlobalResetProtect();
        goto wait_schedule;
    }
    u32Choose = u32DevId;

    MI_IPU_TASK_DevInUseUnlock(E_DEV_IN_USE_INVOKE);

next_task:
    CAM_OS_WRITE_ONCE(u32WakeupCnt, 1);
    CAM_OS_WRITE_ONCE(stCurrTask.u32IpuCore, 0);

    pstDevInfo = pastDevInfo[u32Choose];
    pstLfwDev  = g_pastLfwDev[u32Choose];
    u32DevId   = pstLfwDev->u32DevId;
    pstTask    = &g_astTask[u32Choose];

    pstTask->tcm_u64TaskId.u64Val = pstLfwDev->u64TaskId;
    pstTask->u32ChnId             = pstVector->u32Chn;
    pstTask->u32NonStackSize      = pstModelInfo->pstDrvSubGraph[u32SubGraphId].u32NonStackSize;
    pstTask->u32StackSize         = pstModelInfo->pstDrvSubGraph[u32SubGraphId].u32StackSize;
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
        {
            break;
        }
        u32NumInBatchGrp = pstVector->au32BatchGroup[u32BatchGrpIndex];
    }

    if (u32BatchGrpIndex == IPU_BATCH_GRP_NUM)
    {
        s32QueueStatus = IPU_RUN_QUEUE_UpdateCoreStat(gp_stTaskRq, u32Choose, 0);
        if (s32QueueStatus & CORE_STAT_SUSPEND)
        {
            _MI_IPU_TASK_FinishUpdateVariable(u32Choose);
        }
        if (s32QueueStatus & CORE_STAT_OFFLINE)
        {
            _MI_IPU_TASK_FreeCore(u32Choose);
        }
        IPU_RUN_QUEUE_DequeueTask(gp_stTaskRq, &stCurrTask);

        CamOsPrintf("Error: unexpected error, batch task count: %u, details: ", pstVector->u32TaskCnt);
        for (i = 0; i < IPU_BATCH_GRP_NUM; i++)
        {
            CamOsPrintf("%u ", pstVector->au32BatchGroup[i]);
        }
        CamOsPrintf("\n");
        s32Ret = E_IPU_ERR_FAILED;
        goto exit;
    }
    u32NumInBatchGrp--;

    pstTask->u32BatchModeIndex                  = 0;
    pstTask->stInOutTensor.u32InputTensorCount  = pstVector->au32InputTensorCnt[u32BatchGrpIndex];
    pstTask->stInOutTensor.u32OutputTensorCount = pstVector->au32OutputTensorCnt[u32BatchGrpIndex];
    pstTaskTensor                               = pstTask->stInOutTensor.astArrayTensors;

    u32Total = pstVector->au32InputTensorCnt[u32BatchGrpIndex] + pstVector->au32OutputTensorCnt[u32BatchGrpIndex];
    for (index = 0; index < u32Total; index++)
    {
        pstTaskTensor[index].u32PhyTensorAddr = pstIO[index].u32PhyTensorAddr;
        pstTaskTensor[index].u32TensorSize    = pstIO[index].u32TensorSize;
    }
    pstIO += u32Total;

    MI_IPU_TASK_CopyModelInfo(&pstTask->stModelInfo, pstModelInfo, pstVector->au32BatchModeIndex[u32BatchGrpIndex], u32SubGraphId);

    pstTask->u32ThreadId = stCurrTask.tid;
    pstTask->u32Cancel   = 0;

    pstCurInvoke                  = &pstInvokeGrp[u32PostCnt];
    pstCurInvoke->pstWaitDoneTsem = &stPublicWaitDoneTsem;
    pstCurInvoke->u32DevId        = pstLfwDev->u32DevId;
    pstCurInvoke->u64TaskId       = pstLfwDev->u64TaskId;
    if (stCurrTask.s32Weight >= 0)
    {
        pstLfwDev->u64TaskCnt++;
    }
    else
    {
        pstLfwDev->u64TaskCnt_RT++;
    }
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
    {
        pstLfwDev->u32Actived = 1;
    }
    if (pstLfwDev->u32Reset)
    {
        pstLfwDev->u32Reset = 0;
    }
    u32PostCnt++;

    pstCurTask = &pstLfwDev->stCurTask;
    CamOsTsemDown(&g_stGlobalVar.astCancelTask.tSem[u32DevId]);
    pstCurTask->u32ThreadId = pstTask->u32ThreadId;
    pstCurTask->u32ChnId    = pstTask->u32ChnId;
    pstCurTask->u64TaskId   = pstTask->tcm_u64TaskId.u64Val;
    CamOsTsemUp(&g_stGlobalVar.astCancelTask.tSem[u32DevId]);

    if (u32DevId == 0)
    {
        _MI_IPU_TASK_CpuLockAsai();
    }

    u32Ipu = 1 << u32DevId;
    MI_IPU_TASK_RestoreDevPower(u32Ipu, FALSE);

    sgs_swdisp_clearOfflineInfo(u32DevId);
    if (pstModelInfo->pstDrvSubGraph[u32SubGraphId].u32SwdispDataSize)
    {
        pstSwdispData = &pstCHN->astSwdispMem[u32SubGraphId].stSwdispData;
        pstSwdispMem  = (MI_IPU_SwdispInfo_t *)pstSwdispData->pVirtAddrAlign + u32DevId;
        _MI_IPU_TASK_AddMemForSwdisp(pstSwdispMem, pstTask);
        g_apstRunSwdispMem[u32DevId] = pstSwdispMem;
        sgs_swdisp_setOfflineInfo(u32DevId, pstSwdispData->pVirtAddr + 2 * sizeof(MI_U32), *(MI_U32 *)pstSwdispData->pVirtAddr,
                                  *(MI_U32 *)(pstSwdispData->pVirtAddr + sizeof(MI_U32)));
    }

    _MI_IPU_TASK_PrepareIpuDevParam(u32DevId, pstDevInfo, pstModelInfo, pstTask, &stIpuDevParam, u32SubGraphId);

    MI_IPU_TASK_LockRegWriteMethod(u32DevId);
    if (u32DevId == 0)
    {
        Hal_Setup_IpuRegMethod(u32DevId, E_ACCESS_REG_BY_BIT_FIELD);
    }

    CamOsSpinLock(&stCurrTask.stSpinLock);
    if (stCurrTask.s32Status == TASK_STATUS_CANCELED)
    {
        s32Cancel = 1;
    }
    else
    {
        stCurrTask.s32Status |= TASK_STATUS_IPU_RUNNING;
        stCurrTask.u32IpuCore |= u32Ipu;
        stCurrTask.u64TaskId = pstTask->tcm_u64TaskId.u64Val;
        _MI_IPU_TASK_Invoke(pstDevInfo, pstCHN, pstModelInfo, pstTask, &stIpuDevParam, u32SubGraphId);
    }
    CamOsSpinUnlock(&stCurrTask.stSpinLock);

    MI_IPU_TASK_UnlockRegWriteMethod(u32DevId);

    if (s32Cancel == 1)
    {
        CAM_OS_WRITE_ONCE(s32CancelWakened, 1);
        goto check_cancel;
    }
    CamOsMemoryBarrier();

    s32Ret = CamOsTsemTimedDown(&stPublicWaitDoneTsem, 3000);
    if (s32Ret == CAM_OS_TIMEOUT)
    {
        s32Ret = CamOsTsemTimedDown(&stPublicWaitDoneTsem, 10000);
    }

    if (s32Ret == CAM_OS_TIMEOUT)
    {
        if (pstVector->u32TaskCnt == u32PostCnt)
        {
            CamOsPrintf("[%d]Error: ipu timeout when wait ipu done, timeout ipu:0x%x\n", CamOsThreadGetID(), u32Ipu);
        }
        else
        {
            CamOsPrintf("[%d]Error: ipu timeout when wait previous batch task, timeout ipu:0x%x\n", CamOsThreadGetID(), u32Ipu);
        }

        for (i = 0; i < IPU_CORE_NUM; i++)
        {
            if (u32Ipu & (1 << i))
            {
                if (gp_stDrvStruct->u32Debug)
                {
                    IPU_DEBUG_ShowIpuStatus(i, gp_stDrvStruct->pIpuSpace);
                }
                IPU_DEBUG_CheckIpuTimeout(i, gp_stDrvStruct->pIpuSpace);
            }
        }

        index = (u32Ipu & 0x1) ? 0 : 1;
        if (!g_pastLfwDev[index])
        {
            CamOsPrintf("[%d]core%d has been shutdown\n", CamOsThreadGetID(), index);
        }

        if ((u32DevId == 0 && !g_preemptASAI) || u32DevId == 1)
        {
            MI_IPU_TASK_SaveDevPower(1 << u32DevId, FALSE);
        }

        if (!gp_stDrvStruct->u32AutoReset)
        {
            s32QueueStatus = IPU_RUN_QUEUE_UpdateCoreStat(gp_stTaskRq, u32Choose, 0);
            if (s32QueueStatus & CORE_STAT_SUSPEND)
            {
                _MI_IPU_TASK_FinishUpdateVariable(u32Choose);
            }
            if (s32QueueStatus & CORE_STAT_OFFLINE)
            {
                _MI_IPU_TASK_FreeCore(u32Choose);
            }
            IPU_RUN_QUEUE_DequeueTask(gp_stTaskRq, &stCurrTask);
        }
        else
        {
            IPU_RUN_QUEUE_DequeueTaskPure(gp_stTaskRq, &stCurrTask);
            _MI_IPU_TASK_RecordSuspendQueueProcess(u32DevId);
        }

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

        if (pstCurInvoke->s32Status != -2)
        {
            CamOsPrintf("[%d]Error: do not find invoking info from wait_done list, dev_id=%u, task_id=%llu, status=%d\n", CamOsThreadGetID(),
                        pstCurInvoke->u32DevId, pstCurInvoke->u64TaskId, pstCurInvoke->s32Status);
        }
        if (pstCurInvoke->s32Status < 0)
        {
            CamOsPrintf("[%d]Error: wait ipu invoking timeout, restart, dev_id=%u, task_id=%llu\n", CamOsThreadGetID(), pstCurInvoke->u32DevId,
                        pstCurInvoke->u64TaskId);
        }

        if (gp_stDrvStruct->u32AutoReset)
        {
            if (!u32Ipu)
            {
                CamOsPrintf("[%d]Error: do not find timeout ipu\n", CamOsThreadGetID());
            }
            pstVector->u32ResetIpu = u32Ipu;
        }
        s32Ret = E_IPU_ERR_SYS_TIMEOUT;
    }
    else if (s32Ret)
    {
        if ((u32DevId == 0 && !g_preemptASAI) || u32DevId == 1)
        {
            MI_IPU_TASK_SaveDevPower(1 << u32DevId, FALSE);
        }
        if (u32DevId == 0)
        {
            _MI_IPU_TASK_CpuUnlockAsai();
        }

        s32QueueStatus = IPU_RUN_QUEUE_UpdateCoreStat(gp_stTaskRq, u32Choose, 0);
        if (s32QueueStatus & CORE_STAT_SUSPEND)
        {
            _MI_IPU_TASK_FinishUpdateVariable(u32Choose);
        }
        if (s32QueueStatus & CORE_STAT_OFFLINE)
        {
            _MI_IPU_TASK_FreeCore(u32Choose);
        }
        IPU_RUN_QUEUE_DequeueTask(gp_stTaskRq, &stCurrTask);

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

        if (pstCurInvoke->s32Status != -2)
        {
            CamOsPrintf("[%d]Error: do not find invoking info from wait_done list, dev_id=%u, task_id=%llu, status=%d\n", CamOsThreadGetID(),
                        pstCurInvoke->u32DevId, pstCurInvoke->u64TaskId, pstCurInvoke->s32Status);
        }
        CamOsPrintf("[%d]wait ipu invoking error = %d\n", CamOsThreadGetID(), s32Ret);
    }

check_cancel:
    CamOsSpinLock(&stCurrTask.stSpinLock);
    if (!s32Ret && stCurrTask.s32Status == TASK_STATUS_CANCELED)
    {
        if (s32Cancel != 0 && s32Cancel != 1)
        {
            if (s32CancelWakened != IPU_CANCEL_WAKEN)
            {
                s32CancelWakened = IPU_CANCEL_WAKEN;
            }
        }
    }
    else
    {
        stCurrTask.s32Status = TASK_STATUS_FINISHED;
    }
    CamOsSpinUnlock(&stCurrTask.stSpinLock);

    if (s32CancelWakened)
    {
        if ((u32DevId == 0 && !g_preemptASAI) || u32DevId == 1)
        {
            MI_IPU_TASK_SaveDevPower(1 << u32DevId, FALSE);
        }
        if (u32DevId == 0)
        {
            _MI_IPU_TASK_CpuUnlockAsai();
        }

        if (u32LockCore)
        {
            s32QueueStatus = IPU_RUN_QUEUE_UpdateCoreStat(gp_stTaskRq, u32Choose, 0);
        }
        if (s32QueueStatus & CORE_STAT_SUSPEND)
        {
            _MI_IPU_TASK_FinishUpdateVariable(u32Choose);
        }
        if (s32QueueStatus & CORE_STAT_OFFLINE)
        {
            _MI_IPU_TASK_FreeCore(u32Choose);
        }
        IPU_RUN_QUEUE_DequeueTask(gp_stTaskRq, &stCurrTask);

        s32Cancel = 1;
        s32Ret    = E_IPU_ERR_INVOKE_CANCELED;
        goto exit;
    }

    if (s32Ret)
    {
        goto exit;
    }

    if ((u32DevId == 0 && !g_preemptASAI) || u32DevId == 1)
    {
        MI_IPU_TASK_SaveDevPower(1 << u32DevId, FALSE);
    }
    if (u32DevId == 0)
    {
        _MI_IPU_TASK_CpuUnlockAsai();
    }

    s32QueueStatus = 0;
    if (pstVector->u32TaskCnt == u32PostCnt)
    {
        if (u32LockCore)
        {
            s32QueueStatus = IPU_RUN_QUEUE_UpdateCoreStat(gp_stTaskRq, u32Choose, 0);
        }
        if (s32QueueStatus & CORE_STAT_SUSPEND)
        {
            _MI_IPU_TASK_FinishUpdateVariable(u32Choose);
        }
        if (s32QueueStatus & CORE_STAT_OFFLINE)
        {
            _MI_IPU_TASK_FreeCore(u32Choose);
        }
        IPU_RUN_QUEUE_DequeueTask(gp_stTaskRq, &stCurrTask);
    }

    if (u32PostCnt < pstVector->u32TaskCnt)
    {
        s32QueueStatus = IPU_RUN_QUEUE_CheckCoreStat(gp_stTaskRq, u32Choose);
        if (s32QueueStatus & CORE_STAT_SUSPEND)
        {
            _MI_IPU_TASK_NeedResumeTaskEntity(u32Choose);
            _MI_IPU_TASK_FinishUpdateVariable(u32Choose);
            CamOsTsemDown(&gp_stDrvStruct->stCoreSem.astResumeSem[u32Choose]);
        }
        if (s32QueueStatus & CORE_STAT_OFFLINE)
        {
            _MI_IPU_TASK_FreeCore(u32Choose);
            IPU_RUN_QUEUE_UpdateCoreStat(gp_stTaskRq, u32Choose, 0);
            IPU_RUN_QUEUE_DequeueTask(gp_stTaskRq, &stCurrTask);
            s32Ret = E_IPU_ERR_DEV_SHUTDOWN;
            goto exit;
        }
        goto next_task;
    }

    if (pstVector->u32TaskCnt != 1)
    {
        s32Temp = pstInvokeGrp[0].s32Status;
        for (index = 1; index < pstVector->u32TaskCnt; index++)
        {
            if (pstInvokeGrp[index].s32Status != s32Temp)
            {
                CamOsPrintf("[%d]Error: return status %d %d, taskid=%llu, dev=%u, taskid=%llu, dev=%u\n", CamOsThreadGetID(), s32Temp,
                            pstInvokeGrp[index].s32Status, pstInvokeGrp[0].u64TaskId, pstInvokeGrp[0].u32DevId, pstInvokeGrp[index].u64TaskId,
                            pstInvokeGrp[index].u32DevId);
            }
        }
    }

    if (pstCurInvoke->s32Status == E_LFW_MSG_TYPE_INVOKE_DONE)
    {
        s32Ret = 0;
    }
    else if (pstCurInvoke->s32Status == E_LFW_MSG_TYPE_SHUTDOWN)
    {
        s32Ret = E_IPU_ERR_DEV_SHUTDOWN;
    }
    else if (pstCurInvoke->s32Status == E_LFW_MSG_TYPE_RESET)
    {
        MI_IPU_TASK_DisableGlobalResetProtect();
        goto restart;
    }
    else if (pstCurInvoke->s32Status == E_LFW_MSG_TYPE_IPU_TIMEOUT)
    {
        CamOsPrintf("[%d]drop taskid=%llu due to ipu hang\n", CamOsThreadGetID(), pstCurInvoke->u64TaskId);
        s32Ret = E_IPU_ERR_IPU_HANG;
    }
    else if (pstCurInvoke->s32Status == E_LFW_MSG_TYPE_SWDISP_ERR)
    {
        switch (pstCurInvoke->s32ErrCode)
        {
            case E_SWDISP_FUNC_UNREGISTER:
                s32Ret = E_IPU_ERR_SWDISP_NOT_REGISTER;
                break;
            case E_SWDISP_FUNC_UNFINDTASKID:
                s32Ret = E_IPU_ERR_SWDISP_NOT_FIND_TASKID;
                break;
            case E_SWDISP_FUNC_INVALIDPARAM:
                s32Ret = E_IPU_ERR_SWDISP_INVALID_PARAM;
                break;
            case E_SWDISP_FUNC_UNEXPECTED:
                s32Ret = E_IPU_ERR_SWDISP_UNEXPECTED;
                break;
            default:
                s32Ret = E_IPU_ERR_SWDISP_UNKNOWN;
                break;
        }
        CamOsPrintf("[%d][ipu%u]swdisp error=%d, taskid=%llu\n", CamOsThreadGetID(), pstCurInvoke->u32DevId, s32Ret, pstCurInvoke->u64TaskId);
    }
    else
    {
        CamOsPrintf("[%d]unexpected task status=%d\n", CamOsThreadGetID(), pstCurInvoke->s32Status);
        s32Ret = E_IPU_ERR_FAILED;
    }

    _MI_IPU_TASK_GetPerformance(pstVector, pstInvokeGrp);

exit:
    _MI_IPU_TASK_CheckIpuLog(pstDevInfo, pstModelInfo);

    if (s32CancelWakened != IPU_CANCEL_WAKEN && s32Ret == E_IPU_ERR_INVOKE_CANCELED && s32Cancel == 1)
    {
        pstCurInvoke = &pstInvokeGrp[u32PostCnt - 1];
        if (pstCurInvoke->s32Status < 0)
        {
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
    }

    MI_IPU_TASK_DisableGlobalResetProtect();

    CamOsTsemDeinit(&stPublicWaitDoneTsem);
    CamOsTsemDeinit(&stCurrTask.stTsem);
    CamOsSpinDeinit(&stCurrTask.stSpinLock);

    if (CAM_OS_READ_ONCE(stCurrTask.s32CancelMode) & 0x4)
    {
        goto restart;
    }

    return s32Ret;
}

static MI_S32 _MI_IPU_TASK_StopIpu(MI_U32 u32DevId, MI_U32 u32ThreadId, MI_U32 u32ChnId, MI_U64 u64TaskId)
{
    MI_S32        s32Ret     = 0;
    MI_U32        u32Cond    = 0;
    CancelTask_t *pstCurTask = NULL;

    if (g_pastLfwDev[u32DevId])
    {
        pstCurTask = &g_pastLfwDev[u32DevId]->stCurTask;
    }

    CamOsTsemDown(&g_stGlobalVar.astCancelTask.tSem[u32DevId]);

    if (u64TaskId != (MI_U64)-1)
    {
        u32Cond = pstCurTask && u64TaskId == pstCurTask->u64TaskId;
    }

    if (u32Cond)
    {
        MI_IPU_TASK_RestoreDevPower(1 << u32DevId, TRUE);

        Hal_Ipu_TriggerEndTask(u32DevId);

        s32Ret = CamOsTsemTimedDown(&g_stGlobalVar.astCancelTask.tWaitRiscvDone[u32DevId], 3000);
        if (s32Ret)
        {
            s32Ret = E_IPU_ERR_FAILED;
            CamOsPrintf("[%d]stop task timeout, dev=%u\n", CamOsThreadGetID(), u32DevId);
        }

        if (u32DevId != 0 || !g_preemptASAI)
        {
            MI_IPU_TASK_SaveDevPower(1 << u32DevId, TRUE);
        }
    }

    CamOsTsemUp(&g_stGlobalVar.astCancelTask.tSem[u32DevId]);

    return s32Ret;
}

MI_S32 MI_IPU_TASK_CancelTask(MI_IPU_CancelInvokeParam_t *pstCancelParam, MI_S32 s32Mode)
{
    MI_S32 tgid, s32Ret;
    MI_U32 u32DevId, u32IpuCore = 3;
    MI_U32 u32ThreadId = pstCancelParam->u32ThreadId;
    MI_U32 u32ChnId    = pstCancelParam->u32ChnId;
    MI_U64 u64TaskId   = -1;

    tgid = CamOsThreadGetPID();

    s32Ret = IPU_RUN_QUEUE_CancelTask(gp_stTaskRq, tgid, u32ThreadId, u32ChnId, &u32IpuCore, &u64TaskId, s32Mode);
    if (s32Ret == CANCEL_TASK_NOT_FOUND)
    {
        return E_IPU_ERR_INVOKE_CANCEL_FAIL;
    }

    if (s32Ret == CANCEL_TASK_OK)
    {
        return 0;
    }

    CamOsTsemDown(&g_stGlobalVar.astCancelTask.tCancelTask);
    for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
    {
        if (u32IpuCore & (1 << u32DevId))
        {
            s32Ret = _MI_IPU_TASK_StopIpu(u32DevId, u32ThreadId, u32ChnId, u64TaskId);
            if (s32Ret)
            {
                break;
            }
        }
    }
    CamOsTsemUp(&g_stGlobalVar.astCancelTask.tCancelTask);

    return s32Ret;
}

void MI_IPU_TASK_CancelTaskDone(MI_U32 u32DevId)
{
    Riscv_Msg_t   msg;
    CancelTask_t *pstCurTask;

    CamOsMemset(&msg, 0, sizeof(msg));
    Hal_Ipu_FinishEndTask(u32DevId);

    CamOsSpinLockIrqSave(&gp_stDrvStruct->stRingStatistic.stSpinLock);
    if (u32DevId != 0 || gp_stDrvStruct->stRingStatistic.eRingErrHandleSt != E_RING_HANDLE_SKIP_END_CORE)
    {
        CamOsTsemUp(&g_stGlobalVar.astCancelTask.tWaitRiscvDone[u32DevId]);
    }
    else
    {
        gp_stDrvStruct->stRingStatistic.eRingErrHandleSt = E_RING_HANDLE_SKIP_END_RING;
        Hal_Ipu_RingEndTxTask();
        Hal_Ipu_RingWaitEndTx();
        Hal_Ipu_RingClkForceOn(FALSE);
        gp_stDrvStruct->stRingStatistic.eRingErrHandleSt                                                     = E_RING_HANDLE_NA;
        gp_stDrvStruct->stRingStatistic.abLastSkipInfoValid[gp_stDrvStruct->stRingStatistic.u32SkipPipoId] = TRUE;
        Hal_Ipu_ForceFirstFrame(gp_stDrvStruct->stRingStatistic.u32SkipPipoId);
        Hal_Ipu_ForceOneshotDlaIrq2Cmdq(0, (unsigned long)gp_stDrvStruct->pChipTopSpace);
    }
    CamOsSpinUnlockIrqRestore(&gp_stDrvStruct->stRingStatistic.stSpinLock);

    if (Hal_Get_IpuRegMethod(u32DevId) == E_ACCESS_REG_BY_CMDQ)
    {
        return;
    }

    msg.type   = E_LFW_MSG_TYPE_CANCEL_TASK;
    msg.dev_id = u32DevId;
    if (g_pastLfwDev[u32DevId])
    {
        pstCurTask            = &g_pastLfwDev[u32DevId]->stCurTask;
        msg.tcm_taskId.u64Val = pstCurTask->u64TaskId;
        MI_IPU_TASK_InvokeDone(&msg);
    }
    else
    {
        CamOsPrintf("ipu is canceling while device was destroyed\n");
    }
}

static void _MI_IPU_TASK_UpdateChnTimeConsumeStat(MI_U32 u32ChnId, MI_U64 u64ConsumeUs)
{
    MI_U32                    u32Interval, u32Base;
    MI_U64                    u64Rem;
    MI_IPU_CHN_TimeConsume_t *pstTimeConsume = &gp_stDrvStruct->pastCHN[u32ChnId]->stTimeConsume;
    CamOsTimespec_t           tv;
    MI_U64                    u64Temp;
    MI_S64                    s64TimeConsume, s64TimeTemp;

    CamOsSpinLock(&pstTimeConsume->stSpinlock);
    CamOsGetMonotonicTime(&tv);

    s64TimeConsume = tv.nSec - pstTimeConsume->tv.nSec;
    s64TimeConsume = s64TimeConsume * 1000;
    s64TimeTemp    = tv.nNanoSec - pstTimeConsume->tv.nNanoSec;
    u32Interval    = s64TimeConsume + s64TimeTemp / 1000000;

    if (!pstTimeConsume->u64Total || u32Interval > gp_stDrvStruct->u32ChnTimeConsumeRange)
    {
        pstTimeConsume->u32Cnt   = 1;
        pstTimeConsume->u64Total = u64ConsumeUs;
        pstTimeConsume->u64Avg   = u64ConsumeUs;
        pstTimeConsume->u64Min   = u64ConsumeUs;
        pstTimeConsume->u64Max   = u64ConsumeUs;
        pstTimeConsume->tv       = tv;
    }
    else
    {
        u64Temp                  = pstTimeConsume->u64Total + u64ConsumeUs;
        u32Base                  = ++pstTimeConsume->u32Cnt;
        pstTimeConsume->u64Total = u64Temp;
        pstTimeConsume->u64Avg   = CamOsMathDivU64(u64Temp, u32Base, &u64Rem);
        if (u64ConsumeUs < pstTimeConsume->u64Min)
        {
            pstTimeConsume->u64Min = u64ConsumeUs;
        }
        else if (u64ConsumeUs > pstTimeConsume->u64Max)
        {
            pstTimeConsume->u64Max = u64ConsumeUs;
        }
    }
    CamOsSpinUnlock(&pstTimeConsume->stSpinlock);
}

static void _MI_IPU_TASK_RecordUtil(MI_U32 u32DevId, MI_U32 u32HeavyTask, MI_U64 u64Cycle, MI_U32 u32ChnId)
{
    int    i;
    MI_U64 u64Rem;
    MI_U64 u64Cnt;
    MI_U32 base = gp_stDrvStruct->stFreqInfo.ipu_cur_freq;

    u64Cnt = CamOsMathDivU64(u64Cycle, base, &u64Rem);
    if (u64Rem > 5)
    {
        u64Cnt++;
    }

    if (u32HeavyTask)
    {
        for (i = 0; i < IPU_CORE_NUM; i++)
        {
            CamOsSpinLock(&gp_stDrvStruct->stIpuUtil.astSpinlock[i]);
        }
        for (i = 0; i < IPU_CORE_NUM; i++)
        {
            gp_stDrvStruct->stIpuUtil.au64IpuUtil[i] += u64Cnt;
        }
        for (i = 0; i < IPU_CORE_NUM; i++)
        {
            CamOsSpinUnlock(&gp_stDrvStruct->stIpuUtil.astSpinlock[i]);
        }
    }
    else
    {
        CamOsSpinLock(&gp_stDrvStruct->stIpuUtil.astSpinlock[u32DevId]);
        gp_stDrvStruct->stIpuUtil.au64IpuUtil[u32DevId] += u64Cnt;
        CamOsSpinUnlock(&gp_stDrvStruct->stIpuUtil.astSpinlock[u32DevId]);
    }

    if (g_perfMonitor)
    {
        _MI_IPU_TASK_UpdateChnTimeConsumeStat(u32ChnId, u64Cnt);
    }
}

MI_U64 MI_IPU_TASK_GetUtil(MI_U32 u32DevId)
{
    return gp_stDrvStruct->stIpuUtil.au64IpuUtil[u32DevId];
}

MI_S32 MI_IPU_TASK_InvokeDone(Riscv_Msg_t *pstMsg)
{
    int              i, j;
    MI_S32           s32Ret = 0;
    MI_U32           u32DevId, u32DoneCnt;
    MI_IPU_Invoke_t *pstInvoke;

    if (pstMsg->dev_id >= IPU_CORE_NUM)
    {
        CamOsPrintf("Error: dev_id = %u, task_id = %llu\n", pstMsg->dev_id, pstMsg->tcm_taskId.u64Val);
        return -1;
    }

    u32DevId = pstMsg->dev_id;

    CamOsSpinLockIrqSave(&g_stGlobalVar.stWaitTaskStruct[u32DevId].stWaitTaskDoneLock);
    CAM_OS_LIST_FOR_EACH_ENTRY(pstInvoke, &g_stGlobalVar.stWaitTaskStruct[u32DevId].stWaitTaskDoneList, stEntry)
    {
        if (pstInvoke->u64TaskId == pstMsg->tcm_taskId.u64Val)
        {
            CAM_OS_LIST_DEL(&pstInvoke->stEntry);
            pstInvoke->s32Status = pstMsg->type;
            if (pstInvoke->s32Status == E_LFW_MSG_TYPE_INVOKE_DONE)
            {
                pstInvoke->u64Cycle = pstMsg->tcm_cycle.u64Val;
                _MI_IPU_TASK_RecordUtil(u32DevId, pstInvoke->u32HeavyTask, pstInvoke->u64Cycle, pstInvoke->u32ChnId);
                for (i = 0; i < 4; i++)
                {
                    for (j = 0; j < 3; j++)
                    {
                        pstInvoke->u32DMAChannel[i][j] = pstMsg->stDmaStat.u32DMAChannel[i][j];
                    }
                }
                for (i = 0; i < 8; i++)
                {
                    pstInvoke->u32L3DMAChannel[i] = pstMsg->stDmaStat.u32L3DMAChannel[i];
                }
                pstInvoke->u32BwRead  = pstMsg->stDmaStat.u32BwRead;
                pstInvoke->u32BwWrite = pstMsg->stDmaStat.u32BwWrite;
            }
            else if (pstInvoke->s32Status == E_LFW_MSG_TYPE_SWDISP_ERR)
            {
                pstInvoke->s32ErrCode = pstMsg->data;
                _MI_IPU_TASK_RecordUtil(u32DevId, pstInvoke->u32HeavyTask, pstMsg->tcm_cycle.u64Val, pstInvoke->u32ChnId);
            }
            else if (pstInvoke->s32Status == E_LFW_MSG_TYPE_CANCEL_TASK)
            {
                *pstInvoke->ps32CancelWakened = IPU_CANCEL_WAKEN;
                CamOsTsemUp(pstInvoke->pstWaitDoneTsem);
                break;
            }

            (*pstInvoke->pu32PublicDoneCnt)--;
            u32DoneCnt = *pstInvoke->pu32PublicDoneCnt;
            if (!u32DoneCnt)
            {
                CamOsTsemUp(pstInvoke->pstWaitDoneTsem);
            }
            break;
        }
    }
    CamOsSpinUnlockIrqRestore(&g_stGlobalVar.stWaitTaskStruct[u32DevId].stWaitTaskDoneLock);

    return s32Ret;
}

MI_S32 MI_IPU_TASK_WakeUpPendingTask(Riscv_Msg_t *pstMsg)
{
    CamOsTsemUp(&g_stGlobalVar.stGlobalFifoWait.stWaitFifoSem);

    return 0;
}

void MI_IPU_TASK_GetLfwVersion(IPU_Task_Struct_t *pstTaskStruct)
{
    int i;

    if (!gp_stDrvStruct->lfw_ver[0])
    {
        for (i = 0; i < 15; i++)
        {
            gp_stDrvStruct->lfw_ver[i] = pstTaskStruct->stExtension.version[i];
        }
    }
}

void MI_IPU_TASK_EnableGlobalResetProtect(void)
{
    CamOsRwsemDownRead(&gp_stDrvStruct->stDevResetRWsem);
}

void MI_IPU_TASK_DisableGlobalResetProtect(void)
{
    CamOsRwsemUpRead(&gp_stDrvStruct->stDevResetRWsem);
}

void MI_IPU_TASK_GetRuntimeInfo(uint32_t dev_id, MI_IPU_RuntimeInfo_t *pstRuntimeInfo)
{
    IPU_DmaStat_t *pstDmaStat = &gp_stDrvStruct->stASAILock.stDmaStat;

    pstRuntimeInfo->u64BandWidthRead  = (MI_U64)pstDmaStat->u32BwRead * Hal_Ipu_GetMonitorBusUnit(dev_id);
    pstRuntimeInfo->u64BandWidthWrite = (MI_U64)pstDmaStat->u32BwWrite * Hal_Ipu_GetMonitorBusUnit(dev_id);
    pstRuntimeInfo->u64BandWidth      = pstRuntimeInfo->u64BandWidthRead + pstRuntimeInfo->u64BandWidthWrite;
    pstRuntimeInfo->u64IpuTime        = gp_stDrvStruct->stASAILock.u64Cycle;
    pstRuntimeInfo->u64IpuTime        = _MI_IPU_TASK_GetIpuTime(pstRuntimeInfo->u64IpuTime);
}

int MI_IPU_TASK_RingSkipFrameIrqHandle(uint32_t u32RxChn)
{
    uint32_t u32PipeId, u32RxFrameIdx, u32IpuFrameIdx;
    int      s32Ret = 0;

    Hal_Ipu_RingClkForceOn(TRUE);
    Hal_Ipu_RingClearSkipFrameIrq(u32RxChn);
    Hal_Ipu_RingGetSkipFrameInfo(u32RxChn, &u32PipeId, &u32RxFrameIdx, &u32IpuFrameIdx);

    CamOsSpinLockIrqSave(&gp_stDrvStruct->stRingStatistic.stSpinLock);
    if (u32PipeId >= IPU_RING_PIPE_NUM)
    {
        CamOsPrintf("Wrong rx%u wait frame: pipe %u, rx frame %u, ipu frame %u\n", u32RxChn, u32PipeId, u32RxFrameIdx, u32IpuFrameIdx);
    }
    else
    {
        if ((!gp_stDrvStruct->stRingStatistic.abLastSkipInfoValid[u32PipeId] && gp_stDrvStruct->stRingStatistic.eRingErrHandleSt != E_RING_HANDLE_SKIP_END_CORE)
            || gp_stDrvStruct->stRingStatistic.au32LastSkipRxFrameIdx[u32PipeId] != u32RxFrameIdx || gp_stDrvStruct->stRingStatistic.au32LastSkipIpuFrameIdx[u32PipeId] != u32IpuFrameIdx)
        {
            gp_stDrvStruct->stRingStatistic.au64SkipCnt[u32PipeId]++;
            gp_stDrvStruct->stRingStatistic.au32LastSkipRxFrameIdx[u32PipeId]  = u32RxFrameIdx;
            gp_stDrvStruct->stRingStatistic.au32LastSkipIpuFrameIdx[u32PipeId] = u32IpuFrameIdx;
            gp_stDrvStruct->stRingStatistic.u32SkipPipoId                      = u32PipeId;
            if (gp_stDrvStruct->stRingStatistic.eRingErrHandleSt == E_RING_HANDLE_RESET_END_CORE || gp_stDrvStruct->stRingStatistic.eRingErrHandleSt == E_RING_HANDLE_RESET_END_RING)
            {
                CamOsPrintf("In reset process, do not end task\n");
            }
            else
            {
                gp_stDrvStruct->stRingStatistic.eRingErrHandleSt = E_RING_HANDLE_SKIP_END_CORE;
                if (Hal_IPU_GetBusyStatus((unsigned long)gp_stDrvStruct->pChipTopSpace, 0))
                {
                    Hal_Ipu_TriggerEndTask(0);
                }
                else
                {
                    gp_stDrvStruct->stRingStatistic.eRingErrHandleSt = E_RING_HANDLE_SKIP_END_RING;
                    Hal_Ipu_RingEndTxTask();
                    s32Ret = Hal_Ipu_RingWaitEndTx();
                    gp_stDrvStruct->stRingStatistic.eRingErrHandleSt               = E_RING_HANDLE_NA;
                    gp_stDrvStruct->stRingStatistic.abLastSkipInfoValid[u32PipeId] = TRUE;
                    Hal_Ipu_ForceFirstFrame(u32PipeId);
                    Hal_Ipu_ForceOneshotDlaIrq2Cmdq(0, (unsigned long)gp_stDrvStruct->pChipTopSpace);
                }
            }
        }
    }
    CamOsSpinUnlockIrqRestore(&gp_stDrvStruct->stRingStatistic.stSpinLock);
    Hal_Ipu_RingClkForceOn(FALSE);

    return s32Ret;
}

int MI_IPU_TASK_RingWaitFrameIrqHandle(uint32_t u32RxChn)
{
    uint32_t u32PipeId, u32RxFrameIdx, u32IpuFrameIdx;

    Hal_Ipu_RingClkForceOn(TRUE);
    Hal_Ipu_RingClearWaitFrameIrq(u32RxChn);
    Hal_Ipu_RingGetWaitFrameInfo(u32RxChn, &u32PipeId, &u32RxFrameIdx, &u32IpuFrameIdx);
    if (u32PipeId < IPU_RING_PIPE_NUM)
    {
        gp_stDrvStruct->stRingStatistic.au64WaitCnt[u32PipeId]++;
        gp_stDrvStruct->stRingStatistic.au32LastWaitRxFrameIdx[u32PipeId]  = u32RxFrameIdx;
        gp_stDrvStruct->stRingStatistic.au32LastWaitIpuFrameIdx[u32PipeId] = u32IpuFrameIdx;
    }
    else
    {
        CamOsPrintf("Wrong rx%u wait frame: pipe %u, rx frame %u, ipu frame %u\n", u32RxChn, u32PipeId, u32RxFrameIdx, u32IpuFrameIdx);
    }
    Hal_Ipu_RingClkForceOn(FALSE);

    return 0;
}

int MI_IPU_TASK_RingOverFlowIrqHandle(uint32_t u32RxChn)
{
    MI_IPU_AiIspRingOverFlowInfo_t stOvInfo;

    stOvInfo.eRxChnId = u32RxChn;
    Hal_Ipu_RingClkForceOn(TRUE);
    Hal_Ipu_RingClearOverFlowIrq(u32RxChn);
    Hal_Ipu_RingGetOverFlowInfo(u32RxChn, &stOvInfo.u32RxPipeId, &stOvInfo.u32IpuPipeId, &stOvInfo.u32RxFrameIndex, &stOvInfo.u32IpuFrameIndex);
    Hal_Ipu_RingClkForceOn(FALSE);
    if (gp_stDrvStruct->pOvHandleFunc)
    {
        gp_stDrvStruct->pOvHandleFunc(&stOvInfo);
    }

    return 0;
}
