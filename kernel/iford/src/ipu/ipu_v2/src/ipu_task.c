#include "../../include/swdisp_dispatch_offline.h"
#include <linux/string.h>
#include "MsTypes.h"
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "mi_ipu_datatype.h"
#include "mi_sys_datatype.h"
#include "../../include/hal_ipu_private.h"
#include "../../include/hal_ipu_public.h"
#include "../../include/ipu_debug.h"
#include "../../include/ipu_run_queue.h"
#include "../../include/ipu_task.h"
#include "sys/mi_sys_internal.h"

static void _MI_IPU_ResumeTaskEntity(MI_U32 u32DevId);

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
static IPU_DevInfo_t gastDevInfo[1];
static ipu_dev_t              gstIpuDev;
static MI_IPU_LFW_Dev_t *g_pstLfwDev[1];
static IPU_Task_t gastTask[1];

static MI_S32 _MI_IPU_SearchSwdispMem(MI_IPU_SwdispInfo_t *pstSwdispMem, uint64_t phyAddr, uint32_t u32Size, void **pMem, MI_BOOL bSetSkipFlag)
{
    MI_S32 MVar1;
    MI_IPU_SwdispInfo_t *pMVar2;
    int iVar3;

    if ((phyAddr == pstSwdispMem->stVarMem.phyAddr) && ((u32Size == 0 || (pstSwdispMem->stVarMem.u32MemSize == u32Size))))
    {
        *pMem = pstSwdispMem->stVarMem.pVirtAddr;
    LAB_60002380:
        MVar1 = 0;
    }
    else
    {
        iVar3 = 0;
        pMVar2 = pstSwdispMem;
        do
        {
            if ((phyAddr == pMVar2->stTensorMem[0].phyAddr) && ((u32Size == 0 || (pMVar2->stTensorMem[0].u32MemSize == u32Size))))
            {
                *pMem = pstSwdispMem->stTensorMem[iVar3].pVirtAddr;
                if (bSetSkipFlag == 0)
                    return 0;
                pstSwdispMem->stTensorMem[iVar3].bIsCurTask = 1;
                goto LAB_60002380;
            }
            iVar3 = iVar3 + 1;
            pMVar2 = (MI_IPU_SwdispInfo_t *)&pMVar2->stVarMem;
        } while (iVar3 != 0x3c);
        MVar1 = -1;
    }
    return MVar1;
}

static MI_S32 _MI_IPU_MapSwdispMem(MI_IPU_SwdispInfo_t *pstSwdispMem, uint64_t phyAddr, uint32_t u32Size, MI_BOOL bIsVar)
{
    void *pvVar1;
    u32 uVar2;
    int iVar3;
    MI_U32 MVar4;

    uVar2 = (u32)phyAddr;
    if (bIsVar == 0)
    {
        MVar4 = pstSwdispMem->u32FifoWptr;
        iVar3 = 0x3c;
        do
        {
            MVar4 = MVar4 + 1;
            if (0x3b < MVar4)
                MVar4 = 0;
            pvVar1 = pstSwdispMem->stTensorMem[MVar4].pVirtAddrAlign;
            if (pvVar1 == NULL)
            {
            LAB_60002528:
                pvVar1 = g_mi_sys_internal_apis.mi_sys_Vmap (phyAddr & 0xfffffffffffff000,(uVar2 + u32Size) - (uVar2 & 0xfffff000), 0);
                pstSwdispMem->stTensorMem[MVar4].pVirtAddrAlign = pvVar1;
                if (pvVar1 != NULL)
                {
                    pvVar1 = pstSwdispMem->stTensorMem[MVar4].pVirtAddrAlign;
                    pstSwdispMem->stTensorMem[MVar4].phyAddr = phyAddr;
                    pstSwdispMem->stTensorMem[MVar4].u32MemSize = u32Size;
                    pstSwdispMem->stTensorMem[MVar4].pVirtAddr = (void *)((int)pvVar1 + (uVar2 - (uVar2 & 0xfffff000)));
                    pstSwdispMem->u32FifoWptr = MVar4;
                    return 0;
                }
                goto LAB_600024c6;
            }
            if (pstSwdispMem->stTensorMem[MVar4].bIsCurTask == 0)
            {
                g_mi_sys_internal_apis.mi_sys_UnVmap(pvVar1);
                pstSwdispMem->stTensorMem[MVar4].u32MemSize = 0;
                pstSwdispMem->stTensorMem[MVar4].pVirtAddr = NULL;
                pstSwdispMem->stTensorMem[MVar4].phyAddr = 0;
                pstSwdispMem->stTensorMem[MVar4].pVirtAddrAlign = NULL;
                goto LAB_60002528;
            }
            iVar3 = iVar3 + -1;
        } while (iVar3 != 0);
    }
    else
    {
        pvVar1 = pstSwdispMem->stVarMem.pVirtAddrAlign;
        if (pvVar1 != NULL)
        {
            g_mi_sys_internal_apis.mi_sys_UnVmap(pvVar1);
            pstSwdispMem->stVarMem.phyAddr = 0;
            pstSwdispMem->stVarMem.u32MemSize = 0;
            pstSwdispMem->stVarMem.pVirtAddr = NULL;
            pstSwdispMem->stVarMem.pVirtAddrAlign = NULL;
        }
        pvVar1 = g_mi_sys_internal_apis.mi_sys_Vmap (phyAddr & 0xfffffffffffff000,(uVar2 + u32Size) - (uVar2 & 0xfffff000),0);
        pstSwdispMem->stVarMem.pVirtAddrAlign = pvVar1;
        if (pvVar1 != NULL)
        {
            pstSwdispMem->stVarMem.phyAddr = phyAddr;
            pstSwdispMem->stVarMem.u32MemSize = u32Size;
            pstSwdispMem->stVarMem.pVirtAddr = (void *)((int)pvVar1 + (uVar2 - (uVar2 & 0xfffff000)));
            return 0;
        }
    LAB_600024c6:
        CamOsPrintf("Error: fail to map swdisp memory addr 0x%llx size %u\n", phyAddr, u32Size);
    }
    return -1;
}

static void _MI_IPU_ClearSwdispMemSkipFlag(MI_IPU_SwdispInfo_t *pstSwdispMem)
{
    MI_IPU_MemAlign_t *pMVar1;

    pMVar1 = pstSwdispMem->stTensorMem;
    do
    {
        if (pstSwdispMem->stTensorMem[0].bIsCurTask != 0)
            pstSwdispMem->stTensorMem[0].bIsCurTask = 0;
        pstSwdispMem = (MI_IPU_SwdispInfo_t *)&pstSwdispMem->stVarMem;
    } while (pstSwdispMem != (MI_IPU_SwdispInfo_t *)(pMVar1 + 0x3a));
}

static MI_S32 _MI_IPU_AddMemForSwdisp(MI_IPU_SwdispInfo_t *pstSwdispMem, IPU_Task_t *pstTask)
{
    MI_S32 MVar1;
    uint32_t u32Size;
    uint32_t uVar2;
    int iVar3;
    u32 uVar4;
    u32 uVar5;
    uint32_t uVar6;
    void *pMem;

    uVar2 = pstTask->stInOutTensor.u32InputTensorCount;
    uVar6 = pstTask->u32NonStackSize;
    uVar4 = pstTask->u32VarAddr >> 0x1c;
    iVar3 = pstTask->u32VarAddr << 4;
    pMem = NULL;
    if ((iVar3 != 0 || uVar4 != 0) && (uVar6 != 0))
    {
        MVar1 = _MI_IPU_SearchSwdispMem(pstSwdispMem,(((u64)(u32)(uVar4) << 32) | (u32)(iVar3)),uVar6,&pMem,0);
        if (MVar1 != 0)
            _MI_IPU_MapSwdispMem(pstSwdispMem,(((u64)(u32)(uVar4) << 32) | (u32)(iVar3)),uVar6,1);
    }
    for (uVar6 = 0; uVar6 != uVar2; uVar6 = uVar6 + 1)
    {
        uVar4 = pstTask->stInOutTensor.astArrayTensors[uVar6].u32PhyTensorAddr;
        u32Size = pstTask->stInOutTensor.astArrayTensors[uVar6].u32TensorSize;
        uVar5 = uVar4 >> 0x1c;
        iVar3 = uVar4 << 4;
        if ((iVar3 != 0 || uVar5 != 0) && (u32Size != 0))
        {
            MVar1 = _MI_IPU_SearchSwdispMem(pstSwdispMem,(((u64)(u32)(uVar5) << 32) | (u32)(iVar3)),u32Size,&pMem,1);
            if (MVar1 != 0)
                _MI_IPU_MapSwdispMem(pstSwdispMem,(((u64)(u32)(uVar5) << 32) | (u32)(iVar3)),u32Size,0);
        }
    }
    _MI_IPU_ClearSwdispMemSkipFlag(pstSwdispMem);
    return 0;
}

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
    pgstDrvStruct->stDevInfo.abResumeTask[u32DevId] = 1;
}

static void _MI_IPU_CopyModelInfo(IPU_Model_Info_t *pDest, MI_IPU_Drv_Model_Info_t *pSrc, MI_U32 u32BatchModeIndex)
{
    pDest->u8ChnId = pSrc->u8ChnId;
    pDest->u8Valid = pSrc->u8Valid;
    pDest->u8IpuAffinity = pSrc->u8IpuAffinity;
    pDest->u8HeavyTask = pSrc->u8HeavyTask;
    pDest->u32ModelPhyAddr = pSrc->u32ModelPhyAddr;
    pDest->u32ModelSize = pSrc->u32ModelSize;
    pDest->u32IpuFwPhyAddrExt = pSrc->u32IpuFwPhyAddrExt;
    pDest->u32IpuFwSize = pSrc->u32IpuFwSize;
    pDest->u32SwdispDataPhyAddr = pSrc->u32SwdispDataPhyAddr;
    pDest->u32SwdispDataSize = pSrc->u32SwdispDataSize;
    pDest->au32OfflineCmdAddr[0] = pSrc->au32OfflineCmdAddr[u32BatchModeIndex];
    pDest->au32OfflineCmdSize[0] = pSrc->au32OfflineCmdSize[u32BatchModeIndex];
    pDest->au32MmuCfgAddr[0] = pSrc->au32MmuCfgAddr[u32BatchModeIndex];
    pDest->au32MmuCfgSize[0] = pSrc->au32MmuCfgSize[u32BatchModeIndex];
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
    CamOsTsemDown(pgstDrvStruct->stCoreSem.astTaskSem + u32DevId);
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

static void _MI_IPU_Finish_UpdateVariable(MI_U32 u32DevId)
{
    __MI_IPU_VariableSem(u32DevId,1);
}

static void _MI_IPU_Wait_UpdateVariable(MI_U32 u32DevId)
{
    __MI_IPU_VariableSem(u32DevId,0);
}

static void _MI_IPU_FreeCore(MI_U32 u32DevId)
{
    CamOsTsemUp(pgstDrvStruct->stCoreSem.astTaskSem + u32DevId);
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
    MI_IPU_drv_struct *pMVar1;
    MI_S32 MVar2;
    u32 v0;
    u32 v1;
    MI_U32 u32DevId;
    u32 v1_00;
    MI_U32 MVar3;
    MI_U32 MVar4;
    int iVar5;
    MI_PHY u64PhyAddr;
    MI_U8 au8Str[32];

    pMVar1 = pgstDrvStruct;
    u32DevId = pstVarParam->u32DevId;
    MVar4 = pstVarParam->u32VariableGroup;
    v1_00 = pstVarParam->u32MaxVariableBufSize;
    if (pgstDrvStruct->stDevInfo.au32MaxVariableSize[u32DevId] < v1_00)
    {
        _MI_IPU_Suspend_IpuTask(u32DevId);
        MVar3 = pMVar1->stDevInfo.au32VariableOwner[u32DevId];
        v0 = pMVar1->stDevInfo.au32MaxVariableSize[u32DevId];
        *(u32 *)&u64PhyAddr = (int)pMVar1->stDevInfo.astVariableGroupInfo[MVar3].astVarInfo[u32DevId].u64VariableAddr;
        *(u32 *)((char *)&u64PhyAddr + 4) = *(int *)((int)&pMVar1->stDevInfo.astVariableGroupInfo[MVar3].astVarInfo[u32DevId]. u64VariableAddr + 4);
        v1 = pMVar1->stDevInfo.astVariableGroupInfo[MVar3].astVarInfo[u32DevId].u32MaxVariableBufSize;
        if (v0 != v1)
            CamOsPrintf("Error: increase variable info is wrong, %u %u\n",v0,v1);
        if (u64PhyAddr != 0)
        {
            g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapFree (pgstDrvStruct->ipuSysDrvHandle,-1,u64PhyAddr);
            *(u32 *) &pMVar1->stDevInfo.astVariableGroupInfo[MVar3].astVarInfo[u32DevId].u64VariableAddr = 0;
            *(u32 *) ((int)&pMVar1->stDevInfo.astVariableGroupInfo[MVar3].astVarInfo[u32DevId].u64VariableAddr + 4) = 0;
        }
        iVar5 = 4;
        CamOsSnprintf((char *)au8Str,0x20,"%s_%d","ipu_variable",u32DevId);
        do
        {
            MVar2 = g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapAlloc (pgstDrvStruct->ipuSysDrvHandle,-1,NULL,au8Str,v1_00,&u64PhyAddr, 1);
            if (MVar2 == 0)
            {
                pMVar1->stDevInfo.au32MaxVariableSize[u32DevId] = v1_00;
                if (pMVar1->stDevInfo.au32VariableOwner[u32DevId] != MVar4)
                    pMVar1->stDevInfo.au32VariableOwner[u32DevId] = MVar4;
                pMVar1->stDevInfo.astVariableGroupInfo[MVar4].astVarInfo[u32DevId].u32MaxVariableBufSize = v1_00;
                *(int *)&pMVar1->stDevInfo.astVariableGroupInfo[MVar4].astVarInfo[u32DevId]. u64VariableAddr = (int)u64PhyAddr;
                *(int *)((int)&pMVar1->stDevInfo.astVariableGroupInfo[MVar4].astVarInfo[u32DevId]. u64VariableAddr + 4) = *(u32 *)((char *)&u64PhyAddr + 4);
                _MI_IPU_Resume_IpuTask(u32DevId);
                goto LAB_60002942;
            }
            CamOsPrintf("try to increase ipu variable\n");
            CamOsMsSleep(100);
            iVar5 = iVar5 + -1;
        } while (iVar5 != 0);
        CamOsPrintf("Error: out of memory when increase variable, size %u %u\n", pMVar1->stDevInfo.au32MaxVariableSize[u32DevId],v1_00);
        MVar2 = 5;
    }
    else
    {
        if (pgstDrvStruct->stDevInfo.astVariableGroupInfo[MVar4].astVarInfo[u32DevId]. u32MaxVariableBufSize < v1_00)
            pgstDrvStruct->stDevInfo.astVariableGroupInfo[MVar4].astVarInfo[u32DevId]. u32MaxVariableBufSize = v1_00;
    LAB_60002942:
        MVar2 = 0;
        pMVar1->stDevInfo.astVariableGroupInfo[MVar4].as32VariableRefCnt[u32DevId] = pMVar1->stDevInfo.astVariableGroupInfo[MVar4].as32VariableRefCnt[u32DevId] + 1;
    }
    return MVar2;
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
    Hal_Ipu_PowerOffByCore(u32DevId,(unsigned long)pgstDrvStruct->pChipTopSpace,(u32)(type == E_DestroyDev_Shutdown));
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
    MI_IPU_drv_struct *pMVar1;
    CamOsSpinlock_t *p0;
    MI_U64 u64ConsumeUs;
    MI_U64 u64Rem;

    u64ConsumeUs = CamOsMathDivU64(u64Cycle,(u64)pgstDrvStruct->stFreqInfo.ipu_cur_freq, &u64Rem);
    if (*(u32 *)((char *)&u64Rem + 4) != 0 || 5 < (u32)u64Rem)
        u64ConsumeUs = u64ConsumeUs + 1;
    if (u32HeavyTask == 0)
    {
        CamOsSpinLock(pgstDrvStruct->stIpuUtil.astSpinlock + u32DevId);
        p0 = pgstDrvStruct->stIpuUtil.astSpinlock + u32DevId;
        pgstDrvStruct->stIpuUtil.au64IpuUtil[u32DevId] = u64ConsumeUs + pgstDrvStruct->stIpuUtil.au64IpuUtil[u32DevId];
    }
    else
    {
        CamOsSpinLock(pgstDrvStruct->stIpuUtil.astSpinlock);
        pMVar1 = pgstDrvStruct;
        pgstDrvStruct->stIpuUtil.au64IpuUtil[0] = u64ConsumeUs + pgstDrvStruct->stIpuUtil.au64IpuUtil[0];
        p0 = pMVar1->stIpuUtil.astSpinlock;
    }
    CamOsSpinUnlock(p0);
    if (perfMonitor != 0)
        _MI_IPU_UpdateChnTimeConsumeStat(u32ChnId,u64ConsumeUs);
}

static void _MI_IPU_Earse_SuspendQueue_Process(void)
{
    CamOsTsemDown(&pgstDrvStruct->stSuspendQueueRecord.stTsem);
    pgstDrvStruct->stSuspendQueueRecord.atgid[0] = 0;
    CamOsTsemUp(&pgstDrvStruct->stSuspendQueueRecord.stTsem);
}

static void get_dma_mem_stat(uint32_t u32DevId, IPU_DmaStat_t *pstDmaStat)
{
    int iVar1;
    int iVar2;

    u32(*pauVar3) [3];
    EN_DMA_STASTIC_TYPE_e dma_stastic_type;
    EN_DMA_STASTIC_TYPE_e EVar4;
    u32 *puVar5;
    uint32_t u32BwRead;
    uint32_t u32BwWrite;
    ipu_dev_param stDevParam;
    u32 u32L3DMAChannel [8];
    u32 u32DMAChannel [4] [3];
    memset(u32DMAChannel,0,0x30);
    memset(u32L3DMAChannel,0,0x20);
    u32BwRead = 0;
    u32BwWrite = 0;
    stDevParam.work_mode = IPU_SINGLECORE_MODE;
    stDevParam.dev_id = u32DevId;
    Hal_Ipu_DmaGetMemStatisticsInBytes(&stDevParam,EN_DMA_STASTIC_TYPE_LOAD_E,u32DMAChannel);
    Hal_Ipu_DmaGetMemStatisticsInBytes(&stDevParam,EN_DMA_STASTIC_TYPE_LOAD_I,u32DMAChannel + 1);
    Hal_Ipu_DmaGetMemStatisticsInBytes(&stDevParam,EN_DMA_STASTIC_TYPE_STORE_E,u32DMAChannel + 2);
    Hal_Ipu_DmaGetMemStatisticsInBytes(&stDevParam,EN_DMA_STASTIC_TYPE_STORE_I,u32DMAChannel + 3);
    dma_stastic_type = EN_DMA_STASTIC_TYPE_LOAD_E;
    puVar5 = u32L3DMAChannel;
    do
    {
        EVar4 = dma_stastic_type + EN_DMA_STASTIC_TYPE_LOAD_I;
        Hal_Ipu_L3DmaGetMemStatisticsInBytes(&stDevParam,dma_stastic_type,puVar5);
        puVar5 = puVar5 + 1;
        dma_stastic_type = EVar4;
    } while (EVar4 != 8);
    iVar1 = 0;
    pauVar3 = u32DMAChannel;
    do
    {
        iVar2 = iVar1 + 1;
        pstDmaStat->u32DMAChannel[iVar1][0] = (*pauVar3)[0];
        pstDmaStat->u32DMAChannel[iVar1][1] = (*pauVar3)[1];
        pstDmaStat->u32DMAChannel[iVar1][2] = (*pauVar3)[2];
        iVar1 = iVar2;
        pauVar3 = pauVar3 + 1;
    } while (iVar2 != 4);
    iVar1 = 0;
    puVar5 = u32L3DMAChannel;
    do
    {
        iVar2 = iVar1 + 1;
        pstDmaStat->u32L3DMAChannel[iVar1] = *puVar5;
        iVar1 = iVar2;
        puVar5 = puVar5 + 1;
    } while (iVar2 != 8);
    Hal_Ipu_DmaGetEmiStatisticsByMonitorBus(&stDevParam,&u32BwRead,&u32BwWrite);
    pstDmaStat->u32BwRead = u32BwRead;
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

void MI_IPU_Shutdown_SysTop(void)
{
    Hal_Ipu_ChipTopPowerOff((unsigned long)pgstDrvStruct->pChipTopSpace);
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
    MI_IPU_drv_struct *pMVar1;
    MI_S32 MVar2;
    MI_IPU_LFW_Dev_t *pstLfwDev;
    u32 u32Mask;
    MI_IPU_VarParam_t stVarParam;

    CamOsMemset(&stVarParam,0,0x10);
    stVarParam.u32VariableGroup = pstInitParam->u32VariableGroup;
    stVarParam.bCreate = 1;
    stVarParam.u32MaxVariableBufSize = pstInitParam->u32MaxVariableBufSize;
    stVarParam.u32DevId = u32DevId;
    if (g_pstLfwDev[u32DevId] == NULL)
    {
        if (u32TaskDepth == 0)
        {
            CamOsPrintf("do not allow task depth to be 0\n");
        }
        else
        {
            pstLfwDev = CamOsMemCalloc(1,0x90);
            if (pstLfwDev == NULL)
            {
                CamOsPrintf("fail to allocate memory for ipu channel\n");
                return 4;
            }
            MVar2 = _MI_IPU_Get_TaskBlock(u32DevId,pstLfwDev);
            if (MVar2 == 0)
            {
                _MI_IPU_Init_IpuCore(u32DevId);
                CamOsMemset(pstLfwDev->pstTaskStruct,0,0x30);
                pMVar1 = pgstDrvStruct;
                pstLfwDev->pstTaskStruct->stDevInfo.u32DevId = u32DevId;
                _MI_IPU_Copy_IpuLog_Param(&pstLfwDev->pstTaskStruct->stDevInfo.ipu_log_param,&pMVar1->ipu_log_param);
                pstLfwDev->pstTaskStruct->stDevInfo.u32SerialMode = pMVar1->u32SerialMode;
                pstLfwDev->u32FifoDepth = u32TaskDepth;
                pstLfwDev->u32FifoDepth_RT = u32TaskDepth_RT;
                pstLfwDev->u64TaskId = 0;
                pstLfwDev->u32DevId = u32DevId;
                pstLfwDev->u64TaskCnt = 0;
                pstLfwDev->u32Reset = 0;
                pstLfwDev->u64TaskCnt_RT = 0;
                pstLfwDev->stCurTask.u32ThreadId = 0;
                pstLfwDev->stCurTask.u32ChnId = 0;
                pstLfwDev->stCurTask.u32CancelTaskCnt = 0xffffffff;
                *(u32 *)((int)&pstLfwDev->stCurTask.u32CancelTaskCnt + 4) = 0xffffffff;
                u32Mask = 1 << (u32DevId & 0xff);
                pMVar1->u32IpuAliveStatus = pMVar1->u32IpuAliveStatus | u32Mask;
                pMVar1->stPowerManage.u32Online = pMVar1->stPowerManage.u32Online | u32Mask;
                MI_IPU_SaveDevPower(u32Mask,0);
                g_pstLfwDev[u32DevId] = pstLfwDev;
                _MI_IPU_Enable_IpuTask(u32DevId);
                goto LAB_60003394;
            }
            CamOsPrintf("fail to create task block for device %u\n",u32DevId);
            CamOsMemRelease(pstLfwDev);
        }
        MVar2 = -1;
    }
    else
    {
    LAB_60003394:
        MVar2 = _MI_IPU_ScaleVariable(&stVarParam);
    }
    return MVar2;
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
    if (g_pstLfwDev[u32DevId] != NULL)
        _MI_IPU_Shutdown_IpuCore(u32DevId,E_DestroyDev_Shutdown);
    return 0;
}

MI_S32 MI_IPU_Resume_Dev(MI_U32 u32DevId)
{
    if (g_pstLfwDev[u32DevId] != NULL)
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
    MI_IPU_drv_struct *pMVar1;
    MI_IPU_LFW_Dev_t *apMVar2[1];
    MI_S32 MVar3;

    MI_IPU_RestoreDevPower(u32ResetIpu,0);
    apMVar2[0] = g_pstLfwDev[0];
    if (g_pstLfwDev[0] == NULL)
    {
        CamOsPrintf("reset error: ipu%u has been destroyed\n",0);
        MVar3 = 0x21;
    }
    else
    {
        _MI_IPU_Shutdown_IpuCore(0,E_DestroyDev_Reset);
        MVar3 = 0;
        pMVar1 = pgstDrvStruct;
        pMVar1->bIpuTopInit = 0;
        pMVar1->bIpuCoreInit[0] = 0;
        MI_IPU_Shutdown_SysTop();
        _MI_IPU_Init_IpuCore(0);
        apMVar2[0]->u32Reset = 1;
        CamOsPrintf("------reset IPU%u------\n",0);
    }
    MI_IPU_SaveDevPower(u32ResetIpu,0);
    if ((int)(u32ResetIpu << 0x1f) < 0)
    {
        recover_core_stat_of_queue(pst_task_rq,0);
        wake_up_first_task(pst_task_rq,NULL);
        _MI_IPU_Earse_SuspendQueue_Process();
    }
    return MVar3;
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
            _MI_IPU_Earse_SuspendQueue_Process();
        }
    }

    return 0;
}

MI_S32 MI_IPU_CancelTask(MI_IPU_CancelInvokeParam_t *pstCancelParam)
{
    u32 tgid;
    int iVar1;
    MI_U32 tid;
    u32 u32ChnId;
    MI_U32 u32IpuCore;
    MI_U64 u64TaskId;

    tid = pstCancelParam->u32ThreadId;
    u32ChnId = pstCancelParam->u32ChnId;
    u32IpuCore = 1;
    *(u32 *)&u64TaskId = 0xffffffff;
    *(u32 *)((char *)&u64TaskId + 4) = 0xffffffff;
    tgid = CamOsThreadGetPID();
    iVar1 = cancel_task(pst_task_rq,tgid,tid,u32ChnId,&u32IpuCore,&u64TaskId);
    if (iVar1 == -1)
    {
        iVar1 = 0x38;
    }
    else if (iVar1 != 0)
    {
        CamOsTsemDown((void **)&g_stGlobalVar.astCancelTask);
        if ((u32IpuCore & 1) != 0)
            iVar1 = _MI_IPU_Stop_Ipu(u64TaskId);
        CamOsTsemUp((void **)&g_stGlobalVar.astCancelTask);
    }
    return iVar1;
}

MI_U64 MI_IPU_Get_Util(MI_U32 u32DevId)
{
    return pgstDrvStruct->stIpuUtil.au64IpuUtil[u32DevId];
}

MI_S32 MI_IPU_Invoke_Done(Riscv_Msg_t *pstMsg)
{
    MI_U64 u64Cycle;
    int iVar1;
    int iVar2;
    struct CamOsListHead_t *pCVar3;
    struct CamOsListHead_t *pCVar4;
    struct CamOsListHead_t *pEntry;
    MI_U32 u32DevId;

    if (pstMsg->dev_id != 0)
    {
        CamOsPrintf("Error: dev_id = %u, task_id = %llu\n",pstMsg->dev_id,pstMsg->tcm_taskId.u64Val);
        return -1;
    }
    u32DevId = pstMsg->dev_id;
    CamOsSpinLockIrqSave((void **)(g_stGlobalVar.stWaitTaskStruct + u32DevId));
    pEntry = g_stGlobalVar.stWaitTaskStruct[u32DevId].stWaitTaskDoneList.pNext;
    while ( 1 )
    {
        if (pEntry == &g_stGlobalVar.stWaitTaskStruct[u32DevId].stWaitTaskDoneList)
            goto LAB_60004434;
        if (pEntry[2].pPrev == (struct CamOsListHead_t *)pstMsg->tcm_taskId.u32High && pEntry[2].pNext == (struct CamOsListHead_t *)pstMsg->tcm_taskId.u32Low)
            break;
        pEntry = pEntry->pNext;
    }
    CAM_OS_LIST_DEL(pEntry);
    pCVar3 = (struct CamOsListHead_t *)pstMsg->type;
    pEntry[5].pNext = pCVar3;
    if (pCVar3 != (struct CamOsListHead_t *)0x3)
    {
        if (pCVar3 == (struct CamOsListHead_t *)0xf)
        {
            pEntry[5].pPrev = (struct CamOsListHead_t *)pstMsg->data;
            _MI_IPU_Record_Util(u32DevId,(MI_U32)pEntry[0x12].pNext,pstMsg->tcm_cycle.u64Val, (MI_U32)pEntry[0x12].pPrev);
            goto LAB_600044b8;
        }
        if (pCVar3 != (struct CamOsListHead_t *)0x10)
            goto LAB_600044b8;
        (pEntry[0x13].pNext)->pNext = (struct CamOsListHead_t *)0x400;
        goto LAB_600044f6;
    }
    pCVar4 = (struct CamOsListHead_t *)pstMsg->tcm_cycle.u32High;
    u64Cycle = pstMsg->tcm_cycle.u64Val;
    pCVar3 = pEntry[0x12].pPrev;
    pEntry[6].pNext = (struct CamOsListHead_t *)pstMsg->tcm_cycle.u32Low;
    pEntry[6].pPrev = pCVar4;
    _MI_IPU_Record_Util(u32DevId,(MI_U32)pEntry[0x12].pNext,u64Cycle,(MI_U32)pCVar3);
    iVar1 = 0;
    pCVar3 = pEntry;
    do
    {
        iVar2 = iVar1 + 1;
        pCVar3[7].pNext = (struct CamOsListHead_t *)pstMsg->stDmaStat.u32DMAChannel[iVar1][0];
        pCVar3[7].pPrev = (struct CamOsListHead_t *)pstMsg->stDmaStat.u32DMAChannel[iVar1][1];
        pCVar3[8].pNext = (struct CamOsListHead_t *)pstMsg->stDmaStat.u32DMAChannel[iVar1][2];
        iVar1 = iVar2;
        pCVar3 = (struct CamOsListHead_t *)&pCVar3[1].pPrev;
    } while (iVar2 != 4);
    pCVar3 = pEntry + 0xd;
    iVar1 = 0;
    do
    {
        iVar2 = iVar1 + 1;
        pCVar3->pNext = (struct CamOsListHead_t *)pstMsg->stDmaStat.u32L3DMAChannel[iVar1];
        pCVar3 = (struct CamOsListHead_t *)&pCVar3->pPrev;
        iVar1 = iVar2;
    } while (iVar2 != 8);
    pEntry[0x11].pNext = (struct CamOsListHead_t *)pstMsg->stDmaStat.u32BwRead;
    pEntry[0x11].pPrev = (struct CamOsListHead_t *)pstMsg->stDmaStat.u32BwWrite;
LAB_600044b8:
    pCVar3 = (struct CamOsListHead_t *)((int)&(pEntry[4].pNext)->pNext[-1].pPrev + 3);
    (pEntry[4].pNext)->pNext = pCVar3;
    if (pCVar3 == NULL)
    {
    LAB_600044f6:
        CamOsTsemUp((void **)pEntry[4].pPrev);
    }
LAB_60004434:
    CamOsSpinUnlockIrqRestore((void **)(g_stGlobalVar.stWaitTaskStruct + u32DevId));
    return 0;
}

void invoke_done_notify_cpu(uint32_t dev_id)
{
    MI_IPU_LFW_Dev_t *pMVar1;
    Riscv_Msg_t msg;

    get_dma_mem_stat(dev_id,&msg.stDmaStat);
    msg.type = 3;
    msg.dev_id = dev_id;
    msg.tcm_cycle.u64Val = Hal_Ipu_GetIpuDoneCycle(dev_id);
    pMVar1 = g_pstLfwDev[dev_id];
    if (pMVar1 == NULL)
    {
        CamOsPrintf("ipu is working while device was destroyed\n");
    }
    else
    {
        msg.tcm_taskId.u32Low = pMVar1->stCurTask.u32CancelTaskCnt;
        msg.tcm_taskId.u32High = *(uint32_t *)((int)&pMVar1->stCurTask.u32CancelTaskCnt + 4);
        MI_IPU_Invoke_Done(&msg);
    }
}

int hal_ipudone_to_riscv_isr(uint32_t dev_id)
{
    Hal_Ipu_ClearIpuDoneIrq(dev_id);
    sgs_swdisp_deinitOfflineInfo();
    if (gastDevInfo[dev_id].stDevInfo.ipu_log_param.u32IpuLogEnable)
    {
        if (Hal_Ipu_GetLogBufferFullStatus(dev_id))
            CamOsPrintf("ERROR: IPU log buffer is full, please enlarge IPU log size\n");
        Hal_Ipu_LogStop(dev_id, IPU_SINGLECORE_MODE, &gastDevInfo[dev_id].stDevInfo.ipu_log_param);
    }
    invoke_done_notify_cpu(dev_id);
    return 0;
}

int hal_swdisp_isr_handle(uint32_t dev_id)
{
    EN_SWDISP_FUNC_STATUS v0;
    uint32_t u32TaskId;

    u32TaskId = dev_id;
    Hal_Ipu_GetSwdispTask(dev_id,&u32TaskId);
    v0 = sgs_swdisp_dispatchCallbackOffline((SGS_U8)dev_id,u32TaskId);
    if (v0 != E_SWDISP_FUNC_SUCCESS)
        CamOsPrintf("swdisp handle fail return %d\n",v0);
    Hal_Ipu_ClearSwdispIrq(dev_id);
    return 0;
}

void *Swdisp_Pa2Va(uint32_t u32DevId, uint64_t PhyAddr)
{
    void *pvVar1;
    MI_S32 MVar2;
    struct CamOsListHead_t *pCVar3;
    void *pMem;

    pMem = NULL;
    CamOsSpinLockIrqSave((void **)(g_stGlobalVar.stWaitTaskStruct + u32DevId));
    pCVar3 = g_stGlobalVar.stWaitTaskStruct[u32DevId].stWaitTaskDoneList.pNext;
    CamOsSpinUnlockIrqRestore((void **)(g_stGlobalVar.stWaitTaskStruct + u32DevId));
    if (pCVar3 == &g_stGlobalVar.stWaitTaskStruct[u32DevId].stWaitTaskDoneList)
    {
        CamOsPrintf("error: dev%u, not find invoke task\n",u32DevId);
    }
    else
    {
        MVar2 = _MI_IPU_SearchSwdispMem(&pgstDrvStruct->pastCHN[(int)pCVar3[0x12].pPrev]->stSwdispMem,PhyAddr,0,&pMem ,0);
        pvVar1 = pMem;
        if (MVar2 == 0)
            goto LAB_60002f6c;
        CamOsPrintf("Get Swdisp memory fail dev%u, phyaddr 0x%llx\n",u32DevId,PhyAddr);
    }
    pvVar1 = NULL;
LAB_60002f6c:
    return pvVar1;
}

void MI_IPU_Mapping_Riu_ChipTop_IPU_Space(ipu_dev_t **ppstIpuDev, IPU_Task_Struct_t **ppastTaskStruct, MI_IPU_drv_struct *pstDrvStruct)
{
    void *pvVar1;

    pvVar1 = CamOsIoremap(0x1f000000,0x1000000);
    pstDrvStruct->pChipTopSpace = pvVar1;
    pvVar1 = CamOsIoremap(0x19000000,0x390000);
    pstDrvStruct->paTaskStruct[0] = gastDevInfo;
    pstDrvStruct->pIpuSpace = (void *)((int)pvVar1 + -0x1000000);
    Hal_Ipu_DevInit((void *)((int)pvVar1 + -0x1000000));
    gstIpuDev.ccif_ctrl_block[0].p_ctrl = NULL;
    gstIpuDev.ccif_ctrl_block[0].p_perf_tuning = NULL;
    gstIpuDev.p_riscv_remap_group0[0] = NULL;
    gstIpuDev.p_riscv_remap_group1[0] = NULL;
    gstIpuDev.riscv_reg[0].riscv_pc_info = NULL;
    gstIpuDev.ipu_riscv_irq[0].ipu_int_irq = (void *)((int)pstDrvStruct->pIpuSpace + 0x1360010);
    gstIpuDev.p_ipu_hw_sema = NULL;
    gstIpuDev.p_ipu_dummy_reg = NULL;
    gstIpuDev.ipu_riscv_irq[0].int_irq = NULL;
    *ppstIpuDev = &gstIpuDev;
    pst_task_rq = &pstDrvStruct->st_task_rq;
    pgstDrvStruct = pstDrvStruct;
    *ppastTaskStruct = pstDrvStruct->paTaskStruct[0];
}

void MI_IPU_Unmap_ChipTop_IPU_Space(ipu_dev_t **ppstIpuDev, MI_IPU_drv_struct *pstDrvStruct)
{
    MI_IPU_Iounmap_Wrapper(pstDrvStruct->pChipTopSpace);
    pstDrvStruct->pIpuSpace = (void *)((int)pstDrvStruct->pIpuSpace + 0x1000000);
    MI_IPU_Iounmap_Wrapper(pstDrvStruct->pIpuSpace);
    *ppstIpuDev = &gstIpuDev;
}

void MI_IPU_SaveDevPower(MI_U32 u32Mask, MI_BOOL bUnlock)
{
    MI_IPU_drv_struct *pMVar1;
    u32 uVar2;
    u32 uVar3;

    if (u32Mask == 0)
        return;
    CamOsTsemDown(&pgstDrvStruct->stPowerManage.stTsem);
    uVar2 = CamOsThreadGetID();
    pMVar1 = pgstDrvStruct;
    pgstDrvStruct->stPowerManage.aTid[0] = uVar2;
    uVar2 = pMVar1->stPowerManage.u32Online;
    if ((int)(u32Mask << 0x1f) < 0)
    {
        uVar3 = pMVar1->stPowerManage.u32Lock;
        if ((int)(uVar3 << 0x1f) < 0)
        {
            if (bUnlock != 1)
                goto LAB_600031ee;
            pMVar1->stPowerManage.u32Online = uVar2 & 0xfffffffe;
            pMVar1->stPowerManage.u32Lock = uVar3 & 0xfffffffe;
        }
        else
            pMVar1->stPowerManage.u32Online = uVar2 & 0xfffffffe;
        if ((uVar2 != 0) && (pMVar1->stPowerManage.u32Online == 0))
            Hal_Ipu_TopClockOff(0,(unsigned long)pMVar1->pChipTopSpace);
    }
LAB_600031ee:
    CamOsTsemUp(&pgstDrvStruct->stPowerManage.stTsem);
}

void MI_IPU_RestoreDevPower(MI_U32 u32Mask, MI_BOOL bLock)
{
    MI_IPU_drv_struct *pMVar1;
    u32 uVar2;

    if (u32Mask == 0)
        return;
    CamOsTsemDown(&pgstDrvStruct->stPowerManage.stTsem);
    uVar2 = CamOsThreadGetID();
    pMVar1 = pgstDrvStruct;
    pgstDrvStruct->stPowerManage.aTid[1] = uVar2;
    if (pMVar1->stPowerManage.u32Online == 0)
        Hal_Ipu_TopClockOn(0,(unsigned long)pMVar1->pChipTopSpace);
    pMVar1 = pgstDrvStruct;
    if (((int)(u32Mask << 0x1f) < 0) && (pgstDrvStruct->stPowerManage.u32Online = pgstDrvStruct->stPowerManage.u32Online | 1, bLock == 1))
        pMVar1->stPowerManage.u32Lock = pMVar1->stPowerManage.u32Lock | 1;
    CamOsTsemUp(&pMVar1->stPowerManage.stTsem);
}

static int _MI_IPU_CheckClockStatus(void)
{
    return 0;
}

void _MI_IPU_Memset_DTCM(volatile void *dst, int c, unsigned int count)
{
    u8 *puVar1;
    u8 *puVar2;
    u32 uVar3;
    u32 uVar4;

    uVar3 = (c & 0xffU) | (c & 0xffU) << 8;
    for (uVar4 = count; 3 < uVar4; uVar4 = uVar4 - 4)
        *(u32 *)((int)dst + (count - uVar4)) = uVar3 | uVar3 << 0x10;
    puVar1 = (u8 *)((int)dst + (count & 0xfffffffc));
    puVar2 = puVar1 + (count >> 2) * -4 + count;
    for (; puVar1 != puVar2; puVar1 = puVar1 + 1)
        *puVar1 = (s8)c;
}

static void _MI_IPU_ResumeTaskEntity(MI_U32 u32DevId)
{
    pgstDrvStruct->stDevInfo.abResumeTask[u32DevId] = 0;
    _MI_IPU_Resume_UpdateVariable(u32DevId);
}

MI_S32 MI_IPU_PostTask(MI_IPU_InOutTensorVector_t *pstVector, void *pInvokeGrp, MI_IPU_Drv_CHN_t *pstCHN)
{
    MI_U64 *pMVar1;
    uint8_t uVar2;
    MI_BOOL bVar3;
    MI_IPU_drv_struct *pMVar4;
    MI_IPU_LFW_Dev_t *apMVar5[1];
    uint32_t uVar6;
    u32 uVar7;
    int iVar8;
    uint32_t uVar9;
    IPU_Task_t *pIVar10;
    SGS_U32 *pSVar11;
    u32 uVar12;
    char *p0;
    MI_U32 MVar13;
    IPU_Task_Struct_t *pIVar14;
    u32 uVar15;
    MI_IPU_Invoke_t *pMVar16;
    MI_U32 *pMVar17;
    MI_IPU_Invoke_t *pMVar19;
    u32 uVar20;
    u32 uVar21;
    int iVar22;
    CamOsTsem_t *p0_00;
    u32 uVar23;
    MI_U64 MVar24;
    u32 local_11c;
    IPU_Task_Struct_t *local_118;
    u32 local_114;
    u32 local_10c;
    u32 local_108;
    u32 local_104;
    MI_U32 local_fc;
    MI_IPU_TensorInternal_t *local_f8;
    MI_U32 u32WakeupCnt;
    CamOsTsem_t stPublicWaitDoneTsem;
    MI_S32 s32CancelWakened;
    ipu_dev_param ipu_dev_param;
    MI_IPU_task_entity stCurrTask;
    MI_U32 *pMVar18;
    MI_IPU_Invoke_t *pstInvokeGrp = pInvokeGrp;

    pMVar4 = pgstDrvStruct;
    pMVar19 = NULL;
    uVar23 = 0;
    s32CancelWakened = 0;
    local_11c = 0;
    local_118 = NULL;
    local_114 = 0xffffffff;
    do
    {
        local_fc = pstVector->au32BatchGroup[0];
        local_f8 = pstVector->pstArrayTensors;
        CamOsMemset(&stPublicWaitDoneTsem,0,4);
        CamOsTsemInit(&stPublicWaitDoneTsem,0);
        CamOsMemset(&stCurrTask,0,0x40);
        CamOsTsemInit(&stCurrTask.stTsem,0);
        stCurrTask.u32IpuAffinity = pstVector->u32IpuAffinity;
        stCurrTask.u32HeavyTask = (MI_U32)pstCHN->stModelInfo.u8HeavyTask;
        stCurrTask.s32Weight = MI_IPU_Calc_Task_Weight(pstVector->s32TaskPrio);
        stCurrTask.tid = CamOsThreadGetID();
        stCurrTask.tgid = CamOsThreadGetPID();
        stCurrTask.u32ChnId = (MI_U32)pstCHN->stModelInfo.u8ChnId;
        CamOsSpinInit(&stCurrTask.stSpinLock);
        enqueue_task(pst_task_rq,&stCurrTask);
        local_108 = 0;
        local_104 = 0;
    LAB_60003730:
        uVar7 = CamOsTsemDownInterruptible(&stCurrTask.stTsem);
        if (uVar7 == 0xfffffffa)
        {
            dequeue_task_pure(pst_task_rq,&stCurrTask);
            CamOsTsemDeinit(&stPublicWaitDoneTsem);
            CamOsTsemDeinit(&stCurrTask.stTsem);
            CamOsSpinDeinit(&stCurrTask.stSpinLock);
            return 0x3a;
        }
        if (stCurrTask.s32Status != 8)
        {
            local_11c = 0;
            goto LAB_60003802;
        }
        uVar7 = 0x37;
        dequeue_task(pst_task_rq,&stCurrTask);
        local_114 = 0;
        local_10c = 0;
        uVar21 = s32CancelWakened;
    LAB_60003782:
        s32CancelWakened = uVar21;
        CamOsSpinLock(&stCurrTask.stSpinLock);
        if ((uVar7 == 0) && (stCurrTask.s32Status == 8))
        {
            if ((1 < local_114) && (s32CancelWakened != 0x400))
                s32CancelWakened = 0x400;
        }
        else
            stCurrTask.s32Status = 0x100;
        CamOsSpinUnlock(&stCurrTask.stSpinLock);
        if (s32CancelWakened != 0)
        {
            MI_IPU_SaveDevPower(1 << (local_11c & 0xff),0);
            if (local_10c != 0)
                uVar23 = update_core_stat_of_queue(pst_task_rq,0,0);
            if ((uVar23 & 1) != 0)
                _MI_IPU_Finish_UpdateVariable(0);
            if ((uVar23 & 4) != 0)
                _MI_IPU_FreeCore(0);
            dequeue_task(pst_task_rq,&stCurrTask);
            uVar7 = 0x37;
            local_114 = 1;
            goto LAB_600039da;
        }
        if (uVar7 != 0)
        {
            if (local_118 != NULL)
                goto LAB_600039e2;
            goto LAB_600042ae;
        }
        MI_IPU_SaveDevPower(1 << (local_11c & 0xff),0);
        if (pstVector->u32TaskCnt == local_108)
        {
            if (local_10c == 0)
            {
                uVar23 = 0;
            }
            else
            {
                uVar23 = update_core_stat_of_queue(pst_task_rq,0,0);
                if ((uVar23 & 1) != 0)
                    _MI_IPU_Finish_UpdateVariable(0);
            }
            if ((uVar23 & 4) != 0)
                _MI_IPU_FreeCore(0);
            dequeue_task(pst_task_rq,&stCurrTask);
        }
        else
            uVar23 = 0;
        if (local_108 < pstVector->u32TaskCnt)
        {
            uVar23 = check_core_stat_of_queue(pst_task_rq,0);
            if ((uVar23 & 1) != 0)
            {
                _MI_IPU_Need_ResumeTaskEntity(0);
                _MI_IPU_Finish_UpdateVariable(0);
                _MI_IPU_Wait_UpdateVariable(0);
            }
            if ((uVar23 & 4) != 0)
            {
                uVar7 = 0x20;
                _MI_IPU_FreeCore(0);
                update_core_stat_of_queue(pst_task_rq,0,0);
                dequeue_task(pst_task_rq,&stCurrTask);
                goto LAB_600039da;
            }
            local_11c = local_10c;
            uVar7 = 0;
        LAB_60003802:
            u32WakeupCnt = 1;
            stCurrTask.u32IpuCore = 0;
            MI_IPU_DevInUse_Lock(E_DevInUse_Invoke);
            if (g_pstLfwDev[0] == NULL)
            {
                MI_IPU_DevInUse_Unlock(E_DevInUse_Invoke);
                dequeue_task(pst_task_rq,&stCurrTask);
                CamOsPrintf("all ipu cores were destroyed when task(%d) try to invoke\n",stCurrTask.tid);
                CamOsTsemDeinit(&stPublicWaitDoneTsem);
                CamOsTsemDeinit(&stCurrTask.stTsem);
                CamOsSpinDeinit(&stCurrTask.stSpinLock);
                return 0x15;
            }
            uVar21 = pstVector->u32IpuAffinity;
            pIVar14 = g_pstLfwDev[0]->pstTaskStruct;
            if (uVar21 == 1)
                uVar21 = (u32)pstCHN->stModelInfo.u8IpuAffinity;
            local_10c = uVar21 & 1;
            if (local_10c == 0)
            {
                MI_IPU_DevInUse_Unlock(E_DevInUse_Invoke);
                dequeue_task(pst_task_rq,&stCurrTask);
                CamOsPrintf("no available ipu core when task(%d) try to invoke, affinity=0x%x, max_core=%d, alive_core=0x%x\n" ,stCurrTask.tid,uVar21,1,1);
                CamOsTsemDeinit(&stPublicWaitDoneTsem);
                CamOsTsemDeinit(&stCurrTask.stTsem);
                CamOsSpinDeinit(&stCurrTask.stSpinLock);
                return 0x23;
            }
            if (local_11c != 0)
            {
            LAB_60003938:
                MI_IPU_DevInUse_Unlock(E_DevInUse_Invoke);
                apMVar5[0] = g_pstLfwDev[0];
                local_11c = g_pstLfwDev[0]->u32DevId;
                *(u32 *)&gastTask[0].tcm_u64TaskId = (u32)g_pstLfwDev[0]->u64TaskId;
                *(u32 *)((char *)&gastTask[0].tcm_u64TaskId + 4) = *(uint32_t *)((int)&g_pstLfwDev[0]->u64TaskId + 4);
                gastTask[0].u32ChnId = pstVector->u32Chn;
                gastTask[0].u32NonStackSize = pstCHN->u32NonStackSize;
                gastTask[0].u32StackSize = pstCHN->u32StackSize;
                if (pstVector->u32VariableSize == 0)
                {
                    MVar13 = pMVar4->stDevInfo.au32VariableOwner[local_11c];
                    gastTask[0].u32VarAddr = (u32)pMVar4->stDevInfo.astVariableGroupInfo[MVar13].astVarInfo[local_11c]. u64VariableAddr >> 4 | *(int *)((int)&pMVar4->stDevInfo.astVariableGroupInfo[MVar13].astVarInfo[local_11c] .u64VariableAddr + 4) << 0x1c;
                }
                else
                    gastTask[0].u32VarAddr = pstVector->u32VariableAddr;
                while ((uVar21 = local_104, local_fc == 0 && (uVar21 = local_104 + 1, uVar21 < 10)))
                {
                    local_fc = pstVector->au32BatchGroup[local_104 + 1];
                    local_104 = uVar21;
                }
                local_104 = uVar21;
                local_118 = pIVar14;
                if (local_104 == 10)
                {
                    iVar8 = update_core_stat_of_queue(pst_task_rq,0,0);
                    if (iVar8 << 0x1f < 0)
                        _MI_IPU_Finish_UpdateVariable(0);
                    if (iVar8 << 0x1d < 0)
                        _MI_IPU_FreeCore(0);
                    dequeue_task(pst_task_rq,&stCurrTask);
                    CamOsPrintf("Error: unexpected error, batch task count: %u, details: ", pstVector->u32TaskCnt);
                    pMVar17 = pstVector->au32BatchGroup;
                    do
                    {
                        pMVar18 = pMVar17 + 1;
                        CamOsPrintf("%u ",*pMVar17);
                        pMVar17 = pMVar18;
                    } while (pMVar18 != pstVector->au32BatchModeIndex);
                    uVar7 = 0x19;
                    CamOsPrintf("\n");
                    goto LAB_600039da;
                }
                local_fc = local_fc - 1;
                gastTask[0].stInOutTensor.u32InputTensorCount = pstVector->au32InputTensorCnt[local_104];
                gastTask[0].stInOutTensor.u32OutputTensorCount = pstVector->au32OutputTensorCnt[local_104];
                gastTask[0].u32BatchModeIndex = 0;
                iVar22 = pstVector->au32InputTensorCnt[local_104] + gastTask[0].stInOutTensor.u32OutputTensorCount;
                pIVar10 = gastTask;
                for (iVar8 = 0; iVar8 != iVar22; iVar8 = iVar8 + 1)
                {
                    pIVar10->stInOutTensor.astArrayTensors[0].u32PhyTensorAddr = local_f8[iVar8].u32PhyTensorAddr;
                    pIVar10->stInOutTensor.astArrayTensors[0].u32TensorSize = local_f8[iVar8].u32TensorSize;
                    pIVar10 = (IPU_Task_t *)&pIVar10->u32ChnId;
                }
                local_f8 = local_f8 + iVar8;
                _MI_IPU_CopyModelInfo(&gastTask[0].stModelInfo,&pstCHN->stModelInfo, pstVector->au32BatchModeIndex[local_104]);
                gastTask[0].u32ThreadId = stCurrTask.tid;
                gastTask[0].u32Cancel = 0;
                pMVar19 = pstInvokeGrp + local_108;
                pMVar19->pstWaitDoneTsem = &stPublicWaitDoneTsem;
                pMVar19->u32DevId = apMVar5[0]->u32DevId;
                uVar15 = *(u32 *)((int)&apMVar5[0]->u64TaskId + 4);
                *(int *)&pMVar19->u64TaskId = (int)apMVar5[0]->u64TaskId;
                *(u32 *)((int)&pMVar19->u64TaskId + 4) = uVar15;
                if (stCurrTask.s32Weight < 0)
                {
                    uVar21 = (u32)apMVar5[0]->u64TaskCnt_RT;
                    iVar8 = *(int *)((int)&apMVar5[0]->u64TaskCnt_RT + 4);
                    *(u32 *)&apMVar5[0]->u64TaskCnt_RT = uVar21 + 1;
                    *(u32 *)((int)&apMVar5[0]->u64TaskCnt_RT + 4) = iVar8 + (u32)(0xfffffffe < uVar21);
                }
                else
                {
                    uVar21 = (u32)apMVar5[0]->u64TaskCnt;
                    iVar8 = *(int *)((int)&apMVar5[0]->u64TaskCnt + 4);
                    *(u32 *)&apMVar5[0]->u64TaskCnt = uVar21 + 1;
                    *(u32 *)((int)&apMVar5[0]->u64TaskCnt + 4) = iVar8 + (u32)(0xfffffffe < uVar21);
                }
                *(u32 *)&pMVar19->u64TaskIdInGrp = uVar21;
                *(int *)((int)&pMVar19->u64TaskIdInGrp + 4) = iVar8;
                pMVar19->pu32PublicDoneCnt = &u32WakeupCnt;
                pMVar19->s32Status = -1;
                pMVar19->u32HeavyTask = (u32)pstCHN->stModelInfo.u8HeavyTask;
                pMVar19->u32ChnId = (u32)pstCHN->stModelInfo.u8ChnId;
                pMVar19->ps32CancelWakened = &s32CancelWakened;
                CamOsSpinLockIrqSave((void **)(g_stGlobalVar.stWaitTaskStruct + local_11c));
                CAM_OS_LIST_ADD_TAIL(&pMVar19->stEntry,&g_stGlobalVar.stWaitTaskStruct[local_11c].stWaitTaskDoneList);
                CamOsSpinUnlockIrqRestore((void **)(g_stGlobalVar.stWaitTaskStruct + local_11c));
                uVar21 = (u32)apMVar5[0]->u64TaskId;
                iVar8 = *(int *)((int)&apMVar5[0]->u64TaskId + 4);
                *(u32 *)&apMVar5[0]->u64TaskId = uVar21 + 1;
                *(u32 *)((int)&apMVar5[0]->u64TaskId + 4) = iVar8 + (u32)(0xfffffffe < uVar21);
                if (apMVar5[0]->u32Actived == 0)
                    apMVar5[0]->u32Actived = 1;
                if (apMVar5[0]->u32Reset != 0)
                    apMVar5[0]->u32Reset = 0;
                local_108 = local_108 + 1;
                p0_00 = g_stGlobalVar.astCancelTask.tSem + local_11c;
                CamOsTsemDown(p0_00);
                apMVar5[0]->stCurTask.u32ThreadId = gastTask[0].u32ThreadId;
                apMVar5[0]->stCurTask.u32ChnId = gastTask[0].u32ChnId;
                uVar15 = gastTask[0].tcm_u64TaskId.u32High;
                apMVar5[0]->stCurTask.u32CancelTaskCnt = gastTask[0].tcm_u64TaskId.u32Low;
                *(u32 *)((int)&apMVar5[0]->stCurTask.u32CancelTaskCnt + 4) = uVar15;
                CamOsTsemUp(p0_00);
                uVar20 = 1 << (local_11c & 0xff);
                MI_IPU_RestoreDevPower(uVar20,0);
                if (pstCHN->stModelInfo.u32SwdispDataSize == 0)
                {
                    sgs_swdisp_deinitOfflineInfo();
                }
                else
                {
                    pSVar11 = (pgstDrvStruct->pastCHN[gastTask[0].u32ChnId]->stSwdispMem).stSwdispData. pVirtAddr;
                    sgs_swdisp_initOfflineInfo(pSVar11 + 2,*pSVar11,pSVar11[1]);
                    Hal_Ipu_UnmaskSwdispIrq(local_11c);
                    _MI_IPU_AddMemForSwdisp(&pgstDrvStruct->pastCHN[gastTask[0].u32ChnId]->stSwdispMem,gastTask);
                }
                uVar6 = gastTask[0].u32VarAddr;
                uVar9 = gastTask[0].u32NonStackSize;
                uVar2 = pstCHN->stModelInfo.u8HeavyTask;
                ipu_dev_param.work_mode = (IPU_WORK_MODE_TYPE)(uVar2 == 0);
                ipu_dev_param.bSerialMode = pIVar14->stDevInfo.u32SerialMode;
                ipu_dev_param.dma_param.mmu_en = (uint32_t)(pstCHN->stModelInfo.au32MmuCfgSize[gastTask[0].u32BatchModeIndex] != 0);
                ipu_dev_param.dma_param.l3_cfg_size = 0;
                if (uVar2 == 0)
                {
                    ipu_dev_param.dma_param.remap_cfg = 0xe;
                }
                else
                    ipu_dev_param.dma_param.remap_cfg = 10;
                ipu_dev_param.dma_param.remap_cfg_mask = 3;
                ipu_dev_param.dma_param.burst_ost_num_mask = 0x3f;
                ipu_dev_param.dma_param.burst_len_set_mask = 7;
                uVar12 = pstCHN->u32NonStackAlign;
                *(u32 *)&ipu_dev_param.dma_param.mmu_cfg_addr = gastTask[0].stModelInfo.au32MmuCfgAddr[gastTask[0].u32BatchModeIndex];
                *(u32 *)((char *)&ipu_dev_param.dma_param.mmu_cfg_addr + 4) = 0;
                ipu_dev_param.dma_param.mmu_cfg_size = gastTask[0].stModelInfo.au32MmuCfgSize[gastTask[0].u32BatchModeIndex];
                ipu_dev_param.dma_param.l2_dma_e_qos_mask = 0x33;
                ipu_dev_param.dma_param.l2_dma_i_qos_mask = 0x11;
                ipu_dev_param.dma_param.l3_dma_qos_mask = 0x33;
                uVar21 = gastTask[0].u32VarAddr;
                if (uVar12 != 0)
                {
                    uVar21 = gastTask[0].u32VarAddr * 0x10 - 1;
                    uVar21 = ((uVar21 + uVar12) & -uVar12) >> 4 | ((((gastTask[0].u32VarAddr >> 0x1c) - 1) + (u32)(gastTask[0].u32VarAddr * 0x10 != 0) + (u32)((u32)(uVar21) + (u32)(uVar12) < (u32)(uVar21))) & -(u32)(uVar12 != 0)) << 0x1c;
                }
                ipu_dev_param.dev_id = local_11c;
                CamOsSpinLock(&stCurrTask.stSpinLock);
                if (stCurrTask.s32Status == 8)
                {
                    local_114 = 1;
                }
                else
                {
                    stCurrTask.s32Status = stCurrTask.s32Status | 0x20;
                    stCurrTask.u32IpuCore = stCurrTask.u32IpuCore | uVar20;
                    *(u32 *)&stCurrTask.u64TaskId = gastTask[0].tcm_u64TaskId.u32Low;
                    *(u32 *)((char *)&stCurrTask.u64TaskId + 4) = gastTask[0].tcm_u64TaskId.u32High;
                    Hal_Ipu_MonitorBusClkInit(&ipu_dev_param,pgstDrvStruct->u32MonitorBusClkEn);
                    Hal_Ipu_WorkModeInit(&ipu_dev_param);
                    uVar12 = uVar6 * 0x10;
                    Hal_Ipu_SetIO(&ipu_dev_param,pstCHN->stModelInfo.u32ModelPhyAddr,uVar21, (uVar12 + uVar9) >> 4 | ((uVar6 >> 0x1c) + (u32)((u32)(uVar12) + (u32)(uVar9) < (u32)(uVar12))) * 0x10000000,gastTask);
                    if (pIVar14->stDevInfo.ipu_log_param.u32IpuLogEnable != 0)
                    {
                        _MI_IPU_ClearVariableBuffer(gastTask[0].u32VarAddr,gastTask[0].u32NonStackSize,gastTask[0].u32StackSize);
                        Hal_Ipu_LogStart(&ipu_dev_param,&pIVar14->stDevInfo.ipu_log_param);
                    }
                    uVar21 = gastTask[0].stModelInfo.au32OfflineCmdAddr[gastTask[0].u32BatchModeIndex];
                    Hal_Ipu_TimerInit(&ipu_dev_param);
                    Hal_Ipu_Trigger(ipu_dev_param.dev_id,(u64)uVar21, gastTask[0].stModelInfo.au32OfflineCmdSize[gastTask[0].u32BatchModeIndex]) ;
                }
                CamOsSpinUnlock(&stCurrTask.stSpinLock);
                uVar21 = local_114;
                if (local_114 != 1)
                {
                    CamOsMemoryBarrier();
                    uVar7 = CamOsTsemTimedDown(&stPublicWaitDoneTsem,3000);
                    uVar21 = s32CancelWakened;
                    if (uVar7 != 0)
                    {
                        if (uVar7 == 0xfffffffc)
                        {
                            uVar7 = CamOsTsemTimedDown(&stPublicWaitDoneTsem,20000);
                            uVar21 = s32CancelWakened;
                            if (uVar7 == 0)
                                goto LAB_60003782;
                            if (uVar7 == 0xfffffffc)
                            {
                                if (pstVector->u32TaskCnt == local_108)
                                {
                                    uVar7 = CamOsThreadGetID();
                                    p0 = "[%d]Error: ipu timeout when wait ipu done, timeout ipu:0x%x\n";
                                }
                                else
                                {
                                    uVar7 = CamOsThreadGetID();
                                    p0 = "[%d]Error: ipu timeout when wait previous batch task, timeout ipu:0x%x\n";
                                }
                                CamOsPrintf(p0,uVar7,uVar20);
                                MI_IPU_DevInUse_Lock(E_DevInUse_ProcessErr);
                                if ((uVar20 & 1) != 0)
                                {
                                    iVar8 = _MI_IPU_CheckClockStatus();
                                    if (iVar8 == 0)
                                    {
                                        if (pgstDrvStruct->u32Debug != 0)
                                            MI_IPU_ShowIpuStatus(0,pgstDrvStruct->pIpuSpace);
                                        MI_IPU_CheckIpuTimeout(0,pgstDrvStruct->pIpuSpace);
                                    }
                                    if (g_pstLfwDev[0] == NULL)
                                    {
                                        uVar7 = CamOsThreadGetID();
                                        CamOsPrintf("[%d]core%d has been shutdown\n",uVar7,0);
                                    }
                                }
                                MI_IPU_DevInUse_Unlock(E_DevInUse_ProcessErr);
                                MI_IPU_SaveDevPower(uVar20,0);
                                if (pgstDrvStruct->u32AutoReset == 0)
                                {
                                    uVar23 = update_core_stat_of_queue(pst_task_rq,0,0);
                                    if ((uVar23 & 1) != 0)
                                        _MI_IPU_Finish_UpdateVariable(0);
                                    if ((uVar23 & 4) != 0)
                                        _MI_IPU_FreeCore(0);
                                    dequeue_task(pst_task_rq,&stCurrTask);
                                }
                                else
                                {
                                    dequeue_task_pure(pst_task_rq,&stCurrTask);
                                    _MI_IPU_Record_SuspendQueue_Process(local_11c);
                                }
                                CamOsSpinLockIrqSave((void **)(g_stGlobalVar.stWaitTaskStruct + pMVar19->u32DevId));
                                for (pMVar16 = (MI_IPU_Invoke_t *) g_stGlobalVar.stWaitTaskStruct[pMVar19->u32DevId].stWaitTaskDoneList. pNext; pMVar16 != (MI_IPU_Invoke_t *) &g_stGlobalVar.stWaitTaskStruct[pMVar19->u32DevId].stWaitTaskDoneList; pMVar16 = (MI_IPU_Invoke_t *)pMVar16->stEntry.pNext)
                                {
                                    if (pMVar16 == pMVar19)
                                    {
                                        pMVar19->s32Status = -2;
                                        CAM_OS_LIST_DEL(&pMVar19->stEntry);
                                        break;
                                    }
                                }
                                CamOsSpinUnlockIrqRestore((void **)(g_stGlobalVar.stWaitTaskStruct + pMVar19->u32DevId));
                                if (pMVar19->s32Status == -2)
                                {
                                LAB_60003f08:
                                    uVar7 = CamOsThreadGetID();
                                    CamOsPrintf("[%d]Error: wait ipu invoking timeout, restart, dev_id=%u, task_id=%llu\n", uVar7, pMVar19->u32DevId, pMVar19->u64TaskId);
                                }
                                else
                                {
                                    uVar7 = CamOsThreadGetID();
                                    CamOsPrintf("[%d]Error: do not find invoking info from wait_done list, dev_id=%u, task_id=%llu, status=%d\n", uVar7, pMVar19->u32DevId, pMVar19->u64TaskId, pMVar19->s32Status);
                                    if (pMVar19->s32Status < 0)
                                        goto LAB_60003f08;
                                }
                                uVar7 = 7;
                                uVar21 = s32CancelWakened;
                                if (pgstDrvStruct->u32AutoReset != 0)
                                {
                                    if (uVar20 == 0)
                                    {
                                        uVar7 = CamOsThreadGetID();
                                        CamOsPrintf("[%d]Error: do not find timeout ipu\n",uVar7);
                                    }
                                    uVar7 = 7;
                                    pstVector->u32ResetIpu = uVar20;
                                    uVar21 = s32CancelWakened;
                                }
                                goto LAB_60003782;
                            }
                        }
                        MI_IPU_SaveDevPower(uVar20,0);
                        uVar23 = update_core_stat_of_queue(pst_task_rq,0,0);
                        if ((uVar23 & 1) != 0)
                            _MI_IPU_Finish_UpdateVariable(0);
                        if ((uVar23 & 4) != 0)
                            _MI_IPU_FreeCore(0);
                        dequeue_task(pst_task_rq,&stCurrTask);
                        CamOsSpinLockIrqSave((void **)(g_stGlobalVar.stWaitTaskStruct + pMVar19->u32DevId));
                        for (pMVar16 = (MI_IPU_Invoke_t *) g_stGlobalVar.stWaitTaskStruct[pMVar19->u32DevId].stWaitTaskDoneList. pNext; pMVar16 != (MI_IPU_Invoke_t *) &g_stGlobalVar.stWaitTaskStruct[pMVar19->u32DevId].stWaitTaskDoneList; pMVar16 = (MI_IPU_Invoke_t *)pMVar16->stEntry.pNext)
                        {
                            if (pMVar16 == pMVar19)
                            {
                                pMVar19->s32Status = -2;
                                CAM_OS_LIST_DEL(&pMVar19->stEntry);
                                break;
                            }
                        }
                        CamOsSpinUnlockIrqRestore((void **)(g_stGlobalVar.stWaitTaskStruct + pMVar19->u32DevId));
                        if (pMVar19->s32Status != -2)
                        {
                            uVar21 = CamOsThreadGetID();
                            CamOsPrintf("[%d]Error: do not find invoking info from wait_done list, dev_id=%u, task_id=%llu, status=%d\n", uVar21, pMVar19->u32DevId, pMVar19->u64TaskId, pMVar19->s32Status);
                        }
                        uVar21 = CamOsThreadGetID();
                        CamOsPrintf("[%d]wait ipu invoking error = %d\n",uVar21,uVar7);
                        uVar21 = s32CancelWakened;
                    }
                }
                goto LAB_60003782;
            }
            uVar21 = get_core_mask_of_queue(pst_task_rq);
            if ((int)(uVar21 << 0x1f) < 0)
            {
                bVar3 = 1;
            LAB_60004254:
                MI_IPU_DevInUse_Unlock(E_DevInUse_Invoke);
                if (!bVar3)
                {
                    dequeue_task(pst_task_rq,&stCurrTask);
                    CamOsTsemDeinit(&stPublicWaitDoneTsem);
                    CamOsTsemDeinit(&stCurrTask.stTsem);
                    CamOsSpinDeinit(&stCurrTask.stSpinLock);
                    return 9;
                }
                iVar8 = wake_up_first_task(pst_task_rq,&stCurrTask);
                local_11c = local_10c;
                if (iVar8 != 0)
                    give_up_task(pst_task_rq,&stCurrTask);
                goto LAB_60003730;
            }
            if ((pstVector->u32VariableSize == 0) && (pMVar4->stDevInfo.au32MaxVariableSize[0] < pstCHN->u32NonStackSize + pstCHN->u32StackSize))
            {
                bVar3 = 0;
                goto LAB_60004254;
            }
            uVar23 = update_core_stat_of_queue(pst_task_rq,0,1);
            if ((uVar23 & 1) == 0)
                goto LAB_60003938;
            MI_IPU_DevInUse_Unlock(E_DevInUse_Invoke);
            iVar8 = wake_up_next_task(pst_task_rq,0,0,&stCurrTask);
            if (iVar8 != 0)
                give_up_task(pst_task_rq,&stCurrTask);
            goto LAB_60003730;
        }
        if (pstVector->u32TaskCnt != 1)
        {
            iVar8 = pstInvokeGrp->s32Status;
            pMVar16 = pstInvokeGrp;
            for (uVar21 = 1; uVar21 < pstVector->u32TaskCnt; uVar21 = uVar21 + 1)
            {
                if (pMVar16[1].s32Status != iVar8)
                {
                    uVar20 = CamOsThreadGetID();
                    CamOsPrintf("[%d]Error: return status %d %d, taskid=%llu, dev=%u, taskid=%llu, dev=%u\n", uVar20, iVar8, pMVar16[1].s32Status, pstInvokeGrp->u64TaskId, pstInvokeGrp->u32DevId, pMVar16[1].u64TaskId, pMVar16[1].u32DevId);
                }
                pMVar16 = pMVar16 + 1;
            }
        }
        iVar8 = pMVar19->s32Status;
        if (iVar8 == 3)
            goto LAB_6000413e;
        if (iVar8 == 7)
        {
            uVar7 = 0x20;
            goto LAB_6000413e;
        }
    } while (iVar8 == 8);
    if (iVar8 == 0xc)
    {
        uVar23 = CamOsThreadGetID();
        uVar7 = 0x29;
        CamOsPrintf("[%d]drop taskid=%llu due to ipu hang\n",uVar23,pMVar19->u64TaskId);
    }
    else if (iVar8 == 0xf)
    {
        static const s8 as8SwdispErr[] = {0x2f, 0x30, 0x31, 0x33, 0x33, 0x33, 0x33, 0x32};

        if (pMVar19->s32ErrCode - 1U < 8)
        {
            uVar7 = as8SwdispErr[pMVar19->s32ErrCode - 1];
        }
        else
            uVar7 = 0x33;
        uVar23 = CamOsThreadGetID();
        CamOsPrintf("[%d][ipu%u]swdisp error=%d, taskid=%llu\n",uVar23,pMVar19->u32DevId,uVar7, pMVar19->u64TaskId);
    }
    else
    {
        uVar23 = CamOsThreadGetID();
        uVar7 = 0x19;
        CamOsPrintf("[%d]unexpected task status=%d\n",uVar23,pMVar19->s32Status);
    }
LAB_6000413e:
    MVar13 = pstVector->u32TaskCnt;
    pstVector->stRuntimeInfo.u64IpuTime = 0;
    pstVector->stRuntimeInfo.u64BandWidth = 0;
    pstVector->stRuntimeInfo.u64BandWidthRead = 0;
    pstVector->stRuntimeInfo.u64BandWidthWrite = 0;
    pMVar19 = pstInvokeGrp;
    while ( 1 )
    {
        pMVar1 = &pstVector->stRuntimeInfo.u64IpuTime;
        uVar23 = (u32)*pMVar1;
        iVar8 = *(int *)((int)&pstVector->stRuntimeInfo.u64IpuTime + 4);
        if (pMVar19 == pstInvokeGrp + MVar13)
            break;
        uVar21 = (u32)pMVar19->u64Cycle;
        iVar22 = *(int *)((int)&pMVar19->u64Cycle + 4);
        *(u32 *)&pstVector->stRuntimeInfo.u64IpuTime = uVar21 + uVar23;
        *(u32 *)((int)&pstVector->stRuntimeInfo.u64IpuTime + 4) = iVar22 + iVar8 + (u32)((u32)(uVar21) + (u32)(uVar23) < (u32)(uVar21));
        pstVector->stRuntimeInfo.u64BandWidthRead = (u64)pMVar19->u32BwRead * 0x10 + pstVector->stRuntimeInfo.u64BandWidthRead;
        pstVector->stRuntimeInfo.u64BandWidthWrite = (u64)pMVar19->u32BwWrite * 0x10 + pstVector->stRuntimeInfo.u64BandWidthWrite;
        pMVar19 = pMVar19 + 1;
    }
    MVar24 = _MI_IPU_Get_IpuTime(*pMVar1);
    uVar21 = (u32)pstVector->stRuntimeInfo.u64BandWidthRead;
    iVar22 = *(int *)((int)&pstVector->stRuntimeInfo.u64BandWidthRead + 4);
    pstVector->stRuntimeInfo.u64IpuTime = MVar24;
    uVar23 = (u32)pstVector->stRuntimeInfo.u64BandWidthWrite;
    iVar8 = *(int *)((int)&pstVector->stRuntimeInfo.u64BandWidthWrite + 4);
    *(u32 *)&pstVector->stRuntimeInfo.u64BandWidth = uVar21 + uVar23;
    *(u32 *)((int)&pstVector->stRuntimeInfo.u64BandWidth + 4) = iVar8 + iVar22 + (u32)((u32)(uVar21) + (u32)(uVar23) < (u32)(uVar21));
LAB_600039da:
    if (local_118 != NULL)
    {
    LAB_600039e2:
        pMVar4 = pgstDrvStruct;
        if (local_118->stDevInfo.ipu_log_param.u32IpuLogEnable != 0)
        {
            if (pstCHN->stModelInfo.u8HeavyTask == 0)
            {
                pgstDrvStruct->ipu_log_param.addr_param[0].used_size = 0;
                pMVar4->ipu_log_param.corectrl_log_param[0].used_size = 0;
                uVar9 = local_118->stDevInfo.u32DevId;
                if (local_118->stDevInfo.ipu_log_param.addr_param[uVar9].size != 0)
                    pMVar4->ipu_log_param.addr_param[uVar9].used_size = local_118->stDevInfo.ipu_log_param.addr_param[uVar9].used_size;
                if (local_118->stDevInfo.ipu_log_param.corectrl_log_param[uVar9].size != 0)
                    pMVar4->ipu_log_param.corectrl_log_param[uVar9].used_size = local_118->stDevInfo.ipu_log_param.corectrl_log_param[uVar9].used_size;
            }
            else
            {
                if (local_118->stDevInfo.ipu_log_param.addr_param[0].size != 0)
                    pgstDrvStruct->ipu_log_param.addr_param[0].used_size = local_118->stDevInfo.ipu_log_param.addr_param[0].used_size;
                if (local_118->stDevInfo.ipu_log_param.corectrl_log_param[0].size != 0)
                    pgstDrvStruct->ipu_log_param.corectrl_log_param[0].used_size = local_118->stDevInfo.ipu_log_param.corectrl_log_param[0].used_size;
            }
        }
    }
    if (s32CancelWakened != 0x400)
    {
    LAB_600042ae:
        if (((uVar7 == 0x37) && (local_114 == 1)) && (pMVar19 = pstInvokeGrp + (local_108 - 1), pMVar19->s32Status < 0))
        {
            CamOsSpinLockIrqSave((void **)(g_stGlobalVar.stWaitTaskStruct + pMVar19->u32DevId));
            for (pMVar16 = (MI_IPU_Invoke_t *) g_stGlobalVar.stWaitTaskStruct[pMVar19->u32DevId].stWaitTaskDoneList.pNext; pMVar16 != (MI_IPU_Invoke_t *)&g_stGlobalVar.stWaitTaskStruct[pMVar19->u32DevId].stWaitTaskDoneList; pMVar16 = (MI_IPU_Invoke_t *)pMVar16->stEntry.pNext)
            {
                if (pMVar19 == pMVar16)
                {
                    pMVar19->s32Status = -2;
                    CAM_OS_LIST_DEL(&pMVar19->stEntry);
                    break;
                }
            }
            CamOsSpinUnlockIrqRestore((void **)(g_stGlobalVar.stWaitTaskStruct + pMVar19->u32DevId));
        }
    }
    CamOsTsemDeinit(&stPublicWaitDoneTsem);
    CamOsTsemDeinit(&stCurrTask.stTsem);
    CamOsSpinDeinit(&stCurrTask.stSpinLock);
    return uVar7;
}

void MI_IPU_CancelTaskDone(MI_U32 u32DevId)
{
    MI_IPU_LFW_Dev_t *pMVar1;
    Riscv_Msg_t msg;

    Hal_Ipu_FinishEndTask(u32DevId);
    CamOsTsemUp(g_stGlobalVar.astCancelTask.tWaitRiscvDone + u32DevId);
    msg.type = 0x10;
    pMVar1 = g_pstLfwDev[u32DevId];
    msg.dev_id = u32DevId;
    if (pMVar1 == NULL)
    {
        CamOsPrintf("ipu is canceling while device was destroyed\n");
    }
    else
    {
        msg.tcm_taskId.u32Low = pMVar1->stCurTask.u32CancelTaskCnt;
        msg.tcm_taskId.u32High = *(uint32_t *)((int)&pMVar1->stCurTask.u32CancelTaskCnt + 4);
        MI_IPU_Invoke_Done(&msg);
    }
}

MI_S32 MI_IPU_WakeUp_Pending_Task(Riscv_Msg_t *pstMsg)
{
    CamOsTsemUp((void **)&g_stGlobalVar.stGlobalFifoWait);
    return 0;
}
