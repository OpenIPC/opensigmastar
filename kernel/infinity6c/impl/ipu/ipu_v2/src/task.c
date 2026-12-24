#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../../../interface/include/ipu/hal_ipu_datatype.h"
#include "mi_ipu_datatype.h"
#include "../../../../interface/include/ipu/ipu_datatype_internal.h"
#include "../../../../interface/include/ipu/ipu_common_datatype.h"
#include "../../../../interface/include/ipu/ipu_ccif_datatype.h"
#include "../../../../interface/include/ipu/mi_ipu_internal_datatype.h"
#include "../../../../interface/include/ipu/run_queue.h"
#include "../../../../interface/include/ipu/ipu_task.h"
#include "../../../../interface/include/ipu/swdisp_task_datatype.h"
#include "../../../../interface/include/ipu/swdisp_dispatch_offline.h"
#include "../../../../interface/include/ipu/hal_ipu_public.h"
#include "../../../../interface/include/ipu/debug.h"
#include "../../../../interface/include/sys/mi_sys_internal.h"
#include "../../../../interface/include/ipu/hal_ipu_private.h"

#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/math64.h>
#include <linux/sched.h>
#include <linux/string.h>
#include "cam_os_util_list.h"

#define IPU_CHIPTOP_BASE 0x1F000000
#define IPU_CHIPTOP_SIZE 0x300000
#define IPU_REG_BASE     0x19000000
#define IPU_REG_SIZE     0x390000
#define IPU_REG_OFFSET   0x1000000
#define IPU_RISCV_IRQ    0x1360010

#define IPU_CORE_NUM       1
#define IPU_VAR_GROUP_NUM  4
#define IPU_BATCH_GRP_NUM  10
#define IPU_SWDISP_MEM_NUM 20

#define IPU_VARIABLE_NAME "ipu_variable"
#define IPU_VARIABLE_TRY  4

#define CORE_STAT_SUSPEND 0x1
#define CORE_STAT_OFFLINE 0x4

#define VARIABLE_SEM_DOWN 0
#define VARIABLE_SEM_UP   1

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
#define E_IPU_ERR_SWDISP_UNREG     47
#define E_IPU_ERR_SWDISP_TASKID    48
#define E_IPU_ERR_SWDISP_PARAM     49
#define E_IPU_ERR_SWDISP_UNEXPECT  50
#define E_IPU_ERR_SWDISP_OTHER     51

extern int perfMonitor;

void   sgs_swdisp_deinitOfflineInfo(void);
void   MI_IPU_SaveDevPower(MI_U32 u32Mask);
void   MI_IPU_RestoreDevPower(MI_U32 u32Mask);
MI_S32 MI_IPU_Invoke_Done(Riscv_Msg_t *pstMsg);

static ipu_dev_t gstIpuDev;
static ipu_dev_t *pgstIpuDev __maybe_unused;
static MI_IPU_LFW_Dev_t *g_pstLfwDev[1];
static MI_IPU_LFW_Global_Var_t g_stGlobalVar;
static MI_IPU_drv_struct *pgstDrvStruct;
static MI_IPU_task_rq *pst_task_rq;
static IPU_DevInfo_t gastDevInfo[1];

static MI_S32 _MI_IPU_SearchSwdispMem(MI_IPU_SwdispInfo_t *pstSwdispMem, uint64_t phyAddr, uint32_t u32Size, void **pMem)
{
    int count;

    if (phyAddr == pstSwdispMem->stVarMem.phyAddr && (!u32Size || pstSwdispMem->stVarMem.u32MemSize == u32Size))
    {
        *pMem = pstSwdispMem->stVarMem.pVirtAddr;
        return 0;
    }

    for (count = 0; count < IPU_SWDISP_MEM_NUM; count++)
    {
        if (phyAddr == pstSwdispMem->stTensorMem[count].phyAddr
            && (!u32Size || pstSwdispMem->stTensorMem[count].u32MemSize == u32Size))
        {
            *pMem = pstSwdispMem->stTensorMem[count].pVirtAddr;
            return 0;
        }
    }

    return -1;
}

static inline MI_S32 _MI_IPU_MapSwdispMem(MI_IPU_SwdispInfo_t *pstSwdispMem, uint64_t phyAddr, uint32_t u32Size, bool bIsVar)
{
    MI_PHY phyAddrAlign = phyAddr & ~(MI_PHY)(PAGE_SIZE - 1);
    MI_U32 u32FifoWptr;

    if (bIsVar)
    {
        if (pstSwdispMem->stVarMem.pVirtAddrAlign)
        {
            mi_sys_UnVmap(pstSwdispMem->stVarMem.pVirtAddrAlign);
            pstSwdispMem->stVarMem.phyAddr        = 0;
            pstSwdispMem->stVarMem.u32MemSize     = 0;
            pstSwdispMem->stVarMem.pVirtAddr      = NULL;
            pstSwdispMem->stVarMem.pVirtAddrAlign = NULL;
        }

        pstSwdispMem->stVarMem.pVirtAddrAlign = mi_sys_Vmap(phyAddrAlign, u32Size + (phyAddr - phyAddrAlign), FALSE);
        if (!pstSwdispMem->stVarMem.pVirtAddrAlign)
        {
            CamOsPrintf("Error: fail to map swdisp memory addr 0x%llx size %u\n", phyAddr, u32Size);
            return -1;
        }
        pstSwdispMem->stVarMem.phyAddr    = phyAddr;
        pstSwdispMem->stVarMem.u32MemSize = u32Size;
        pstSwdispMem->stVarMem.pVirtAddr  = pstSwdispMem->stVarMem.pVirtAddrAlign + (phyAddr - phyAddrAlign);
    }
    else
    {
        u32FifoWptr = pstSwdispMem->u32FifoWptr + 1;
        if (u32FifoWptr >= IPU_SWDISP_MEM_NUM)
        {
            u32FifoWptr = 0;
        }

        if (pstSwdispMem->stTensorMem[u32FifoWptr].pVirtAddrAlign)
        {
            mi_sys_UnVmap(pstSwdispMem->stTensorMem[u32FifoWptr].pVirtAddrAlign);
            pstSwdispMem->stTensorMem[u32FifoWptr].phyAddr        = 0;
            pstSwdispMem->stTensorMem[u32FifoWptr].u32MemSize     = 0;
            pstSwdispMem->stTensorMem[u32FifoWptr].pVirtAddr      = NULL;
            pstSwdispMem->stTensorMem[u32FifoWptr].pVirtAddrAlign = NULL;
        }

        pstSwdispMem->stTensorMem[u32FifoWptr].pVirtAddrAlign =
            mi_sys_Vmap(phyAddrAlign, u32Size + (phyAddr - phyAddrAlign), FALSE);
        if (!pstSwdispMem->stTensorMem[u32FifoWptr].pVirtAddrAlign)
        {
            CamOsPrintf("Error: fail to map swdisp memory addr 0x%llx size %u\n", phyAddr, u32Size);
            return -1;
        }
        pstSwdispMem->stTensorMem[u32FifoWptr].phyAddr    = phyAddr;
        pstSwdispMem->stTensorMem[u32FifoWptr].u32MemSize = u32Size;
        pstSwdispMem->stTensorMem[u32FifoWptr].pVirtAddr =
            pstSwdispMem->stTensorMem[u32FifoWptr].pVirtAddrAlign + (phyAddr - phyAddrAlign);
        pstSwdispMem->u32FifoWptr = u32FifoWptr;
    }

    return 0;
}

static inline MI_S32 _MI_IPU_AddMemForSwdisp(MI_IPU_SwdispInfo_t *pstSwdispMem, IPU_Task_t *pstTask)
{
    MI_U32   u32TensorCount = pstTask->stInOutTensor.u32InputTensorCount;
    uint64_t phyAddr        = (uint64_t)pstTask->u32VarAddr << 4;
    uint32_t u32Size        = pstTask->u32NonStackSize;
    void *   pMem           = NULL;
    int      count;

    if (phyAddr && u32Size)
    {
        if (_MI_IPU_SearchSwdispMem(pstSwdispMem, phyAddr, u32Size, &pMem))
        {
            _MI_IPU_MapSwdispMem(pstSwdispMem, phyAddr, u32Size, true);
        }
    }

    for (count = 0; count < u32TensorCount; count++)
    {
        phyAddr = (uint64_t)pstTask->stInOutTensor.astArrayTensors[count].u32PhyTensorAddr << 4;
        u32Size = pstTask->stInOutTensor.astArrayTensors[count].u32TensorSize;
        if (phyAddr && u32Size)
        {
            if (_MI_IPU_SearchSwdispMem(pstSwdispMem, phyAddr, u32Size, &pMem))
            {
                _MI_IPU_MapSwdispMem(pstSwdispMem, phyAddr, u32Size, false);
            }
        }
    }

    return 0;
}

static inline void get_dma_mem_stat(uint32_t u32DevId, IPU_WORK_MODE_TYPE eWorkMode, IPU_DmaStat_t *pstDmaStat)
{
    int           i;
    int           j;
    ipu_dev_param stDevParam;
    unsigned int  u32DMAChannel[4][3] = {{0}};
    unsigned int  u32L3DMAChannel[8]  = {0};

    stDevParam.work_mode = eWorkMode;
    stDevParam.dev_id    = u32DevId;

    Hal_Ipu_DmaGetMemStatisticsInBytes(&stDevParam, EN_DMA_STASTIC_TYPE_LOAD_E, &u32DMAChannel[0]);
    Hal_Ipu_DmaGetMemStatisticsInBytes(&stDevParam, EN_DMA_STASTIC_TYPE_LOAD_I, &u32DMAChannel[1]);
    Hal_Ipu_DmaGetMemStatisticsInBytes(&stDevParam, EN_DMA_STASTIC_TYPE_STORE_E, &u32DMAChannel[2]);
    Hal_Ipu_DmaGetMemStatisticsInBytes(&stDevParam, EN_DMA_STASTIC_TYPE_STORE_I, &u32DMAChannel[3]);

    for (i = 0; i < EN_L3DMA_STASTIC_TYPE_MAX; i++)
    {
        Hal_Ipu_L3DmaGetMemStatisticsInBytes(&stDevParam, i, &u32L3DMAChannel[i]);
    }

    for (i = 0; i < EN_DMA_STASTIC_TYPE_MAX; i++)
    {
        for (j = 0; j < 3; j++)
        {
            pstDmaStat->u32DMAChannel[i][j] = u32DMAChannel[i][j];
        }
    }

    for (i = 0; i < EN_L3DMA_STASTIC_TYPE_MAX; i++)
    {
        pstDmaStat->u32L3DMAChannel[i] = u32L3DMAChannel[i];
    }
}

void invoke_done_notify_cpu(uint32_t dev_id)
{
    unsigned int       u32DevId  = dev_id;
    IPU_WORK_MODE_TYPE work_mode = IPU_SINGLECORE_MODE;
    Riscv_Msg_t        msg;

    get_dma_mem_stat(u32DevId, work_mode, &msg.stDmaStat);

    msg.type             = E_LFW_MSG_TYPE_INVOKE_DONE;
    msg.dev_id           = u32DevId;
    msg.tcm_cycle.u64Val = Hal_Ipu_GetIpuDoneCycle(u32DevId);
    MI_IPU_Invoke_Done(&msg);
}

int hal_ipudone_to_riscv_isr(uint32_t dev_id)
{
    IPU_WORK_MODE_TYPE work_mode  = IPU_SINGLECORE_MODE;
    IPU_DevInfo_t *    pstDevInfo = &gastDevInfo[dev_id];

    Hal_Ipu_ClearIpuDoneIrq(dev_id);
    sgs_swdisp_deinitOfflineInfo();

    if (pstDevInfo->stDevInfo.ipu_log_param.u32IpuLogEnable)
    {
        Hal_Ipu_LogStop(dev_id, work_mode, &pstDevInfo->stDevInfo.ipu_log_param);
    }

    invoke_done_notify_cpu(dev_id);

    return 0;
}

int hal_swdisp_isr_handle(uint32_t dev_id)
{
    uint32_t u32TaskId;

    if (Hal_Ipu_GetSwdispTask(dev_id, &u32TaskId) == 0)
    {
        CamOsPrintf("swdisp handle %d, %d\n", dev_id, u32TaskId);
        sgs_swdisp_dispatchCallbackOffline(dev_id, u32TaskId);
    }
    Hal_Ipu_ClearSwdispIrq(dev_id);

    return 0;
}

void *Swdisp_Pa2Va(uint32_t u32DevId, uint64_t PhyAddr)
{
    MI_IPU_SwdispInfo_t *pstSwdispMem;
    void *               pMem = NULL;
    MI_IPU_Invoke_t *    pstInvoke;

    CamOsSpinLockIrqSave(&g_stGlobalVar.stWaitTaskStruct[u32DevId].stWaitTaskDoneLock);
    pstInvoke = CAM_OS_LIST_FIRST_ENTRY(&g_stGlobalVar.stWaitTaskStruct[u32DevId].stWaitTaskDoneList, MI_IPU_Invoke_t,
                                        stEntry);
    CamOsSpinUnlockIrqRestore(&g_stGlobalVar.stWaitTaskStruct[u32DevId].stWaitTaskDoneLock);

    if (&pstInvoke->stEntry == &g_stGlobalVar.stWaitTaskStruct[u32DevId].stWaitTaskDoneList)
    {
        CamOsPrintf("error: dev%u, not find invoke task\n", u32DevId);
        return NULL;
    }

    pstSwdispMem = &pgstDrvStruct->pastCHN[pstInvoke->u32ChnId]->stSwdispMem;
    if (_MI_IPU_SearchSwdispMem(pstSwdispMem, PhyAddr, 0, &pMem))
    {
        CamOsPrintf("Get Swdisp memory fail dev%u, phyaddr 0x%llx\n", u32DevId, PhyAddr);
        return NULL;
    }

    return pMem;
}

void MI_IPU_Init_GlobalVar(void)
{
    int i;

    memset(&g_stGlobalVar, 0, sizeof(g_stGlobalVar));

    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        CamOsTsemInit(&g_stGlobalVar.stIpuUnlockTsem[i], 0);
    }

    CamOsTsemInit(&g_stGlobalVar.stGlobalFifoWait.stWaitFifoSem, 0);

    for (i = 0; i < E_DevInUse_Max; i++)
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
}

inline void MI_IPU_DevInUse_Lock(E_DevInUse_Type type)
{
    CamOsTsemDown(&g_stGlobalVar.astDevInUseTsem[type]);
}

inline void MI_IPU_DevInUse_Unlock(E_DevInUse_Type type)
{
    CamOsTsemUp(&g_stGlobalVar.astDevInUseTsem[type]);
}

void MI_IPU_Mapping_Riu_ChipTop_IPU_Space(ipu_dev_t **ppstIpuDev, IPU_Task_Struct_t **ppastTaskStruct, MI_IPU_drv_struct *pstDrvStruct)
{
    MI_U32 u32DevId;

    pstDrvStruct->pChipTopSpace = ioremap(IPU_CHIPTOP_BASE, IPU_CHIPTOP_SIZE);
    pstDrvStruct->pIpuSpace     = ioremap(IPU_REG_BASE, IPU_REG_SIZE) - IPU_REG_OFFSET;

    for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
    {
        pstDrvStruct->paTaskStruct[u32DevId] = &gastDevInfo[u32DevId];
    }

    Hal_Ipu_DevInit(pstDrvStruct->pIpuSpace);

    for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
    {
        gstIpuDev.ccif_ctrl_block[u32DevId].p_ctrl        = NULL;
        gstIpuDev.ccif_ctrl_block[u32DevId].p_perf_tuning = NULL;
        gstIpuDev.p_riscv_remap_group0[u32DevId]          = NULL;
        gstIpuDev.p_riscv_remap_group1[u32DevId]          = NULL;
        gstIpuDev.riscv_reg[u32DevId].riscv_pc_info       = NULL;
        gstIpuDev.ipu_riscv_irq[u32DevId].ipu_int_irq     = pstDrvStruct->pIpuSpace + IPU_RISCV_IRQ;
        gstIpuDev.ipu_riscv_irq[u32DevId].int_irq         = NULL;
    }
    gstIpuDev.p_ipu_hw_sema   = NULL;
    gstIpuDev.p_ipu_dummy_reg = NULL;

    *ppstIpuDev      = &gstIpuDev;
    pgstDrvStruct    = pstDrvStruct;
    pst_task_rq      = &pstDrvStruct->st_task_rq;
    *ppastTaskStruct = pstDrvStruct->paTaskStruct[0];
}

void MI_IPU_Unmapping_Riu_ChipTop_IPU_Space(MI_IPU_drv_struct *pstDrvStruct)
{
    if (pstDrvStruct->pChipTopSpace)
    {
        iounmap(pstDrvStruct->pChipTopSpace);
        pstDrvStruct->pChipTopSpace = NULL;
    }
    if (pstDrvStruct->pIpuSpace)
    {
        iounmap(pstDrvStruct->pIpuSpace + IPU_REG_OFFSET);
        pstDrvStruct->pIpuSpace = NULL;
    }
}

static inline MI_S32 _MI_IPU_Get_TaskBlock(MI_U32 u32DevId, MI_IPU_LFW_Dev_t *pstLfwDev)
{
    pstLfwDev->pstTaskStruct = pgstDrvStruct->paTaskStruct[u32DevId];

    return 0;
}

static MI_S32 _MI_IPU_Init_IpuCore(MI_U32 u32DevId)
{
    if (!pgstDrvStruct->bIpuTopInit)
    {
        if (!pgstDrvStruct->u32ReleaseDla)
        {
            pgstDrvStruct->u32ReleaseDla = 1;
            Hal_Ipu_ChipTopReleaseDla((unsigned long)pgstDrvStruct->pChipTopSpace);
            CamOsMsSleep(1);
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

static inline void _MI_IPU_Shutdown_IpuCore(MI_U32 u32DevId, E_DestroyDev_Type type)
{
    Hal_Ipu_MaskDlaIrq(u32DevId, (unsigned long)pgstDrvStruct->pChipTopSpace);
}

void MI_IPU_Shutdown_SysTop(void)
{
    Hal_Ipu_ChipTopPowerOff((unsigned long)pgstDrvStruct->pChipTopSpace);
}

inline void MI_IPU_SaveDevPower(MI_U32 u32Mask)
{
    MI_U32 u32DevId;

    if (!u32Mask)
    {
        return;
    }

    CamOsTsemDown(&pgstDrvStruct->stPowerManage.stTsem);
    for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
    {
        if (u32Mask & (1 << u32DevId))
        {
            pgstDrvStruct->stPowerManage.u32Online &= ~(1 << u32DevId);
        }
    }
    if (!pgstDrvStruct->stPowerManage.u32Online)
    {
        Hal_Ipu_TopClockOff((unsigned long)pgstDrvStruct->pChipTopSpace);
    }
    CamOsTsemUp(&pgstDrvStruct->stPowerManage.stTsem);
}

inline void MI_IPU_RestoreDevPower(MI_U32 u32Mask)
{
    MI_U32 u32DevId;

    if (!u32Mask)
    {
        return;
    }

    CamOsTsemDown(&pgstDrvStruct->stPowerManage.stTsem);
    if (!pgstDrvStruct->stPowerManage.u32Online)
    {
        Hal_Ipu_TopClockOn((unsigned long)pgstDrvStruct->pChipTopSpace);
    }
    for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
    {
        if (u32Mask & (1 << u32DevId))
        {
            pgstDrvStruct->stPowerManage.u32Online |= 1 << u32DevId;
        }
    }
    CamOsTsemUp(&pgstDrvStruct->stPowerManage.stTsem);
}

static inline void _MI_IPU_Copy_IpuLog_Param(ipu_log_param *pDest, ipu_log_param *pSrc)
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

void MI_IPU_Update_IpuLog_Param(ipu_log_param *pIpuLogParam)
{
    MI_S32 s32DevId;

    for (s32DevId = 0; s32DevId < IPU_CORE_NUM; s32DevId++)
    {
        if (g_pstLfwDev[s32DevId])
        {
            _MI_IPU_Copy_IpuLog_Param(&g_pstLfwDev[s32DevId]->pstTaskStruct->stDevInfo.ipu_log_param, pIpuLogParam);
        }
    }
}

void MI_IPU_Update_SerialMode(MI_U32 u32SerialMode)
{
    MI_S32 s32DevId;

    for (s32DevId = 0; s32DevId < IPU_CORE_NUM; s32DevId++)
    {
        if (g_pstLfwDev[s32DevId])
        {
            g_pstLfwDev[s32DevId]->pstTaskStruct->stDevInfo.u32SerialMode = u32SerialMode;
        }
    }
}

void _MI_IPU_Memset_DTCM(volatile void *dst, int c, unsigned int count)
{
    unsigned int u32Val;

    c &= 0xff;
    u32Val = c | (c << 8);
    u32Val |= u32Val << 16;

    while (count >= 4)
    {
        *(volatile unsigned int *)dst = u32Val;
        dst += 4;
        count -= 4;
    }

    while (count--)
    {
        *(volatile unsigned char *)dst = c;
        dst++;
    }
}

static inline void _MI_IPU_Wait_FreeCore(MI_U32 u32DevId)
{
    MI_IPU_CoreSem_t *pstCoreSem = &pgstDrvStruct->stCoreSem;

    CamOsTsemDown(&pstCoreSem->astTaskSem[u32DevId]);
}

static inline void _MI_IPU_FreeCore(MI_U32 u32DevId)
{
    MI_IPU_CoreSem_t *pstCoreSem = &pgstDrvStruct->stCoreSem;

    CamOsTsemUp(&pstCoreSem->astTaskSem[u32DevId]);
}

static inline void _MI_IPU_Enable_IpuTask(MI_U32 u32DevId)
{
    update_task_queue(pst_task_rq, u32DevId, 1);
}

static inline void _MI_IPU_Disable_IpuTask(MI_U32 u32DevId)
{
    MI_S32 s32Ret;

    s32Ret = update_task_queue(pst_task_rq, u32DevId, 0);
    if (s32Ret == 2)
    {
        _MI_IPU_Wait_FreeCore(u32DevId);
    }
}

static inline void __MI_IPU_VariableSem(MI_U32 u32DevId, MI_U32 op)
{
    MI_IPU_CoreSem_t *pstCoreSem = &pgstDrvStruct->stCoreSem;

    if (op == VARIABLE_SEM_DOWN)
    {
        CamOsTsemDown(&pstCoreSem->astVariablesem[u32DevId]);
    }
    else
    {
        CamOsTsemUp(&pstCoreSem->astVariablesem[u32DevId]);
    }
}

static inline void _MI_IPU_Suspend_UpdateVariable(MI_U32 u32DevId)
{
    __MI_IPU_VariableSem(u32DevId, VARIABLE_SEM_DOWN);
}

static inline void _MI_IPU_Resume_UpdateVariable(MI_U32 u32DevId)
{
    __MI_IPU_VariableSem(u32DevId, VARIABLE_SEM_UP);
}

static inline MI_BOOL _MI_IPU_ResumeTaskEntity_Status(MI_U32 u32DevId)
{
    MI_IPU_DevInfo_t *pstDevInfo = &pgstDrvStruct->stDevInfo;

    return CAM_OS_READ_ONCE(pstDevInfo->abResumeTask[u32DevId]);
}

static inline void _MI_IPU_Need_ResumeTaskEntity(MI_U32 u32DevId)
{
    MI_IPU_DevInfo_t *pstDevInfo = &pgstDrvStruct->stDevInfo;

    CAM_OS_WRITE_ONCE(pstDevInfo->abResumeTask[u32DevId], TRUE);
}

static inline void _MI_IPU_ResumeTaskEntity(MI_U32 u32DevId)
{
    MI_IPU_DevInfo_t *pstDevInfo = &pgstDrvStruct->stDevInfo;

    CAM_OS_WRITE_ONCE(pstDevInfo->abResumeTask[u32DevId], FALSE);
    _MI_IPU_Resume_UpdateVariable(u32DevId);
}

static void _MI_IPU_Suspend_IpuTask(MI_U32 u32DevId)
{
    MI_S32 s32Ret;

    s32Ret = suspend_task_queue(pst_task_rq, u32DevId);
    if (s32Ret == 2)
    {
        _MI_IPU_Suspend_UpdateVariable(u32DevId);
    }
}

static void _MI_IPU_Resume_IpuTask(MI_U32 u32DevId)
{
    resume_task_queue(pst_task_rq, u32DevId);
    if (_MI_IPU_ResumeTaskEntity_Status(u32DevId) == TRUE)
    {
        _MI_IPU_ResumeTaskEntity(u32DevId);
    }
}

static inline MI_S32 _MI_IPU_IncreaseVariable(MI_IPU_VarParam_t *pstVarParam)
{
    MI_S32            s32Ret;
    MI_U32            u32DevId              = pstVarParam->u32DevId;
    MI_U32            u32VariableGroup      = pstVarParam->u32VariableGroup;
    MI_U32            u32MaxVariableBufSize = pstVarParam->u32MaxVariableBufSize;
    MI_IPU_DevInfo_t *pstDevInfo            = &pgstDrvStruct->stDevInfo;
    MI_PHY            u64PhyAddr;
    MI_U32            u32CurrentOwner;
    MI_U8             au8Str[32];
    MI_U32            u32Try = IPU_VARIABLE_TRY;

    if (u32MaxVariableBufSize > pstDevInfo->au32MaxVariableSize[u32DevId])
    {
        _MI_IPU_Suspend_IpuTask(u32DevId);

        u32CurrentOwner = pstDevInfo->au32VariableOwner[u32DevId];
        u64PhyAddr      = pstDevInfo->astVariableGroupInfo[u32CurrentOwner].astVarInfo[u32DevId].u64VariableAddr;
        if (pstDevInfo->au32MaxVariableSize[u32DevId]
            != pstDevInfo->astVariableGroupInfo[u32CurrentOwner].astVarInfo[u32DevId].u32MaxVariableBufSize)
        {
            CamOsPrintf("Error: increase variable info is wrong, %u %u\n", pstDevInfo->au32MaxVariableSize[u32DevId],
                        pstDevInfo->astVariableGroupInfo[u32CurrentOwner].astVarInfo[u32DevId].u32MaxVariableBufSize);
        }

        if (u64PhyAddr)
        {
            mi_sys_PrivateDevChnHeapFree(pgstDrvStruct->ipuSysDrvHandle, -1, u64PhyAddr);
            pstDevInfo->astVariableGroupInfo[u32CurrentOwner].astVarInfo[u32DevId].u64VariableAddr = 0;
        }

        snprintf((char *)au8Str, sizeof(au8Str), "%s_%d", IPU_VARIABLE_NAME, u32DevId);
        while (u32Try)
        {
            s32Ret = mi_sys_PrivateDevChnHeapAlloc(pgstDrvStruct->ipuSysDrvHandle, -1, NULL, au8Str,
                                                   u32MaxVariableBufSize, &u64PhyAddr, TRUE);
            if (!s32Ret)
            {
                break;
            }
            CamOsPrintf("try to increase ipu variable\n");
            CamOsMsSleep(100);
            u32Try--;
        }

        if (!u32Try)
        {
            CamOsPrintf("Error: out of memory when increase variable, size %u %u\n",
                        pstDevInfo->au32MaxVariableSize[u32DevId], u32MaxVariableBufSize);
            if (pstDevInfo->au32MaxVariableSize[u32DevId]
                && !mi_sys_PrivateDevChnHeapAlloc(pgstDrvStruct->ipuSysDrvHandle, -1, NULL, au8Str,
                                                  pstDevInfo->au32MaxVariableSize[u32DevId], &u64PhyAddr, TRUE))
            {
                pstDevInfo->astVariableGroupInfo[u32CurrentOwner].astVarInfo[u32DevId].u64VariableAddr = u64PhyAddr;
            }
            else
            {
                pstDevInfo->au32MaxVariableSize[u32DevId] = 0;
            }
            _MI_IPU_Resume_IpuTask(u32DevId);
            return E_IPU_ERR_VARIABLE_MEMORY;
        }

        pstDevInfo->au32MaxVariableSize[u32DevId] = u32MaxVariableBufSize;
        if (pstDevInfo->au32VariableOwner[u32DevId] != u32VariableGroup)
        {
            pstDevInfo->au32VariableOwner[u32DevId] = u32VariableGroup;
        }
        pstDevInfo->astVariableGroupInfo[u32VariableGroup].astVarInfo[u32DevId].u32MaxVariableBufSize =
            u32MaxVariableBufSize;
        pstDevInfo->astVariableGroupInfo[u32VariableGroup].astVarInfo[u32DevId].u64VariableAddr = u64PhyAddr;

        _MI_IPU_Resume_IpuTask(u32DevId);
    }
    else if (u32MaxVariableBufSize
             > pstDevInfo->astVariableGroupInfo[u32VariableGroup].astVarInfo[u32DevId].u32MaxVariableBufSize)
    {
        pstDevInfo->astVariableGroupInfo[u32VariableGroup].astVarInfo[u32DevId].u32MaxVariableBufSize =
            u32MaxVariableBufSize;
    }

    pstDevInfo->astVariableGroupInfo[u32VariableGroup].as32VariableRefCnt[u32DevId]++;

    return 0;
}

static inline MI_S32 _MI_IPU_DecreaseVariable(MI_IPU_VarParam_t *pstVarParam)
{
    MI_S32            i;
    MI_S32            s32Ret;
    MI_U32            u32DevId         = pstVarParam->u32DevId;
    MI_U32            u32VariableGroup = pstVarParam->u32VariableGroup;
    MI_IPU_DevInfo_t *pstDevInfo       = &pgstDrvStruct->stDevInfo;
    MI_PHY            u64PhyAddr;
    MI_U32            u32CurrentOwner = 0;
    MI_U8             au8Str[32];
    MI_U32            u32Try     = IPU_VARIABLE_TRY;
    MI_U32            u32MaxSize = 0;

    if (pstDevInfo->astVariableGroupInfo[u32VariableGroup].as32VariableRefCnt[u32DevId] <= 0)
    {
        return 0;
    }

    pstDevInfo->astVariableGroupInfo[u32VariableGroup].as32VariableRefCnt[u32DevId]--;
    if (pstDevInfo->astVariableGroupInfo[u32VariableGroup].as32VariableRefCnt[u32DevId]
        || pstDevInfo->au32VariableOwner[u32DevId] != u32VariableGroup)
    {
        return 0;
    }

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
    {
        CamOsPrintf("Error: decrease variable info is wrong, %u %u\n", pstDevInfo->au32MaxVariableSize[u32DevId],
                    pstDevInfo->astVariableGroupInfo[u32VariableGroup].astVarInfo[u32DevId].u32MaxVariableBufSize);
    }

    if (u64PhyAddr)
    {
        mi_sys_PrivateDevChnHeapFree(pgstDrvStruct->ipuSysDrvHandle, -1, u64PhyAddr);
        pstDevInfo->astVariableGroupInfo[u32VariableGroup].astVarInfo[u32DevId].u64VariableAddr = 0;
        u64PhyAddr                                                                              = 0;
    }
    pstDevInfo->astVariableGroupInfo[u32VariableGroup].astVarInfo[u32DevId].u32MaxVariableBufSize = 0;

    if (u32MaxSize)
    {
        snprintf((char *)au8Str, sizeof(au8Str), "%s_%d", IPU_VARIABLE_NAME, u32DevId);
        while (u32Try)
        {
            s32Ret = mi_sys_PrivateDevChnHeapAlloc(pgstDrvStruct->ipuSysDrvHandle, -1, NULL, au8Str, u32MaxSize,
                                                   &u64PhyAddr, TRUE);
            if (!s32Ret)
            {
                break;
            }
            CamOsPrintf("try to decrease ipu variable\n");
            CamOsMsSleep(100);
            u32Try--;
        }

        if (!u32Try)
        {
            CamOsPrintf("Error: out of memory when decrease variable, size %u %u\n",
                        pstDevInfo->au32MaxVariableSize[u32DevId], u32MaxSize);
            pstDevInfo->au32MaxVariableSize[u32DevId] = 0;
            pstDevInfo->au32VariableOwner[u32DevId]   = u32CurrentOwner;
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
    {
        return _MI_IPU_IncreaseVariable(pstVarParam);
    }

    return _MI_IPU_DecreaseVariable(pstVarParam);
}

MI_S32 MI_IPU_Create_Dev(MI_U32 u32DevId, MI_IPU_InitParam_t *pstInitParam, MI_U32 u32TaskDepth, MI_U32 u32TaskDepth_RT)
{
    MI_IPU_LFW_Dev_t * pstLfwDev  = g_pstLfwDev[u32DevId];
    MI_IPU_VarParam_t  stVarParam = {
        .u32VariableGroup      = pstInitParam->u32VariableGroup,
        .u32MaxVariableBufSize = pstInitParam->u32MaxVariableBufSize,
        .u32DevId              = u32DevId,
        .bCreate               = TRUE,
    };

    if (pstLfwDev)
    {
        return _MI_IPU_ScaleVariable(&stVarParam);
    }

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

    _MI_IPU_Get_TaskBlock(u32DevId, pstLfwDev);
    _MI_IPU_Init_IpuCore(u32DevId);

    memset(&pstLfwDev->pstTaskStruct->stDevInfo, 0, sizeof(IPU_Dev_Info_t));
    pstLfwDev->pstTaskStruct->stDevInfo.u32DevId = u32DevId;
    _MI_IPU_Copy_IpuLog_Param(&pstLfwDev->pstTaskStruct->stDevInfo.ipu_log_param, &pgstDrvStruct->ipu_log_param);
    pstLfwDev->pstTaskStruct->stDevInfo.u32SerialMode = pgstDrvStruct->u32SerialMode;

    pstLfwDev->u32FifoDepth    = u32TaskDepth;
    pstLfwDev->u32FifoDepth_RT = u32TaskDepth_RT;
    pstLfwDev->u64TaskId       = 0;
    pstLfwDev->u32DevId        = u32DevId;
    pstLfwDev->u64TaskCnt      = 0;
    pstLfwDev->u32Reset        = 0;
    pstLfwDev->u64TaskCnt_RT   = 0;

    pgstDrvStruct->u32IpuAliveStatus |= 1 << u32DevId;
    pgstDrvStruct->stPowerManage.u32Online |= 1 << u32DevId;
    MI_IPU_SaveDevPower(1 << u32DevId);

    g_pstLfwDev[u32DevId] = pstLfwDev;
    _MI_IPU_Enable_IpuTask(u32DevId);

    return _MI_IPU_ScaleVariable(&stVarParam);
}

MI_S32 MI_IPU_Destroy_Dev(MI_U32 u32DevId, MI_U32 u32VariableGroup, E_DestroyDev_Type type)
{
    MI_S32            i;
    MI_S32            s32RefCnt  = 0;
    MI_IPU_LFW_Dev_t *pstLfwDev  = g_pstLfwDev[u32DevId];
    MI_IPU_DevInfo_t *pstDevInfo = &pgstDrvStruct->stDevInfo;
    MI_IPU_VarParam_t stVarParam;

    if (!pstLfwDev)
    {
        CamOsPrintf("destroy error: ipu%u has been destroyed\n", u32DevId);
        return E_IPU_ERR_HAS_DESTROYED;
    }

    memset(&stVarParam, 0, sizeof(stVarParam));
    stVarParam.u32VariableGroup = u32VariableGroup;
    stVarParam.u32DevId         = u32DevId;
    stVarParam.bCreate          = FALSE;
    _MI_IPU_ScaleVariable(&stVarParam);

    for (i = 0; i < IPU_VAR_GROUP_NUM; i++)
    {
        s32RefCnt += pstDevInfo->astVariableGroupInfo[i].as32VariableRefCnt[u32DevId];
    }

    if (s32RefCnt)
    {
        return 0;
    }

    _MI_IPU_Disable_IpuTask(u32DevId);
    MI_IPU_RestoreDevPower(1 << u32DevId);
    _MI_IPU_Shutdown_IpuCore(u32DevId, type);

    CamOsMemRelease(pstLfwDev);
    g_pstLfwDev[u32DevId] = NULL;

    pgstDrvStruct->u32IpuAliveStatus &= ~(1 << u32DevId);
    pgstDrvStruct->stPowerManage.u32Online &= ~(1 << u32DevId);
    pgstDrvStruct->bIpuCoreInit[u32DevId] = FALSE;
    CamOsPrintf("------shutdown IPU%u------\n", u32DevId);

    return 0;
}

static inline void _MI_IPU_Record_SuspendQueue_Process(MI_U32 u32DevId)
{
    if (u32DevId >= IPU_CORE_NUM)
    {
        CamOsPrintf("u32DevId=%u is wrong when record suspend queue process\n", u32DevId);
        return;
    }

    CamOsTsemDown(&pgstDrvStruct->stSuspendQueueRecord.stTsem);
    pgstDrvStruct->stSuspendQueueRecord.atgid[u32DevId] = current->tgid;
    CamOsTsemUp(&pgstDrvStruct->stSuspendQueueRecord.stTsem);
}

static inline void _MI_IPU_Earse_SuspendQueue_Process(MI_U32 u32DevId)
{
    CamOsTsemDown(&pgstDrvStruct->stSuspendQueueRecord.stTsem);
    pgstDrvStruct->stSuspendQueueRecord.atgid[u32DevId] = 0;
    CamOsTsemUp(&pgstDrvStruct->stSuspendQueueRecord.stTsem);
}

void MI_IPU_Track_SuspendQueue_Process(pid_t tgid)
{
    MI_U32 u32DevId;

    CamOsTsemDown(&pgstDrvStruct->stSuspendQueueRecord.stTsem);
    for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
    {
        if (tgid == pgstDrvStruct->stSuspendQueueRecord.atgid[u32DevId])
        {
            recover_core_stat_of_queue(pst_task_rq, u32DevId);
            wake_up_first_task(pst_task_rq, NULL);
            pgstDrvStruct->stSuspendQueueRecord.atgid[u32DevId] = 0;
        }
    }
    CamOsTsemUp(&pgstDrvStruct->stSuspendQueueRecord.stTsem);
}

MI_S32 MI_IPU_Reset_Dev(MI_U32 u32ResetIpu)
{
    MI_S32            s32Ret = 0;
    MI_U32            u32DevId;
    MI_IPU_LFW_Dev_t *pstLfwDev;

    MI_IPU_RestoreDevPower(u32ResetIpu);

    for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
    {
        pstLfwDev = g_pstLfwDev[u32DevId];
        if (!pstLfwDev)
        {
            CamOsPrintf("reset error: ipu%u has been destroyed\n", u32DevId);
            s32Ret = E_IPU_ERR_RESET_DESTROYED;
            continue;
        }

        _MI_IPU_Shutdown_IpuCore(u32DevId, E_DestroyDev_Reset);
        pgstDrvStruct->bIpuTopInit            = FALSE;
        pgstDrvStruct->bIpuCoreInit[u32DevId] = FALSE;
        MI_IPU_Shutdown_SysTop();
        _MI_IPU_Init_IpuCore(u32DevId);
        pstLfwDev->u32Reset = 1;
        CamOsPrintf("------reset IPU%u------\n", u32DevId);
    }

    MI_IPU_SaveDevPower(u32ResetIpu);

    for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
    {
        if (u32ResetIpu & (1 << u32DevId))
        {
            recover_core_stat_of_queue(pst_task_rq, u32DevId);
            wake_up_first_task(pst_task_rq, NULL);
            _MI_IPU_Earse_SuspendQueue_Process(u32DevId);
        }
    }

    return s32Ret;
}

MI_S32 MI_IPU_Recover_DevStat(MI_U32 u32ResetIpu)
{
    MI_U32 u32DevId;

    for (u32DevId = 0; u32DevId < IPU_CORE_NUM; u32DevId++)
    {
        if (u32ResetIpu & (1 << u32DevId))
        {
            recover_core_stat_of_queue(pst_task_rq, u32DevId);
            wake_up_first_task(pst_task_rq, NULL);
            _MI_IPU_Earse_SuspendQueue_Process(u32DevId);
        }
    }

    return 0;
}

static inline MI_U64 _MI_IPU_Get_DMA_Load_Amount(MI_IPU_Invoke_t *pstInvoke)
{
    MI_U64 u64Total = 0;

    u64Total += pstInvoke->u32DMAChannel[EN_DMA_STASTIC_TYPE_LOAD_E][0];
    u64Total += pstInvoke->u32DMAChannel[EN_DMA_STASTIC_TYPE_LOAD_I][0];
    u64Total += pstInvoke->u32L3DMAChannel[EN_L3DMA_STASTIC_TYPE_LOAD_QID0];
    u64Total += pstInvoke->u32L3DMAChannel[EN_L3DMA_STASTIC_TYPE_LOAD_QID1];

    return u64Total;
}

static inline MI_U64 _MI_IPU_Get_DMA_Store_Amount(MI_IPU_Invoke_t *pstInvoke)
{
    MI_U64 u64Total = 0;

    u64Total += pstInvoke->u32DMAChannel[EN_DMA_STASTIC_TYPE_STORE_E][0];
    u64Total += pstInvoke->u32DMAChannel[EN_DMA_STASTIC_TYPE_STORE_I][0];
    u64Total += pstInvoke->u32L3DMAChannel[EN_L3DMA_STASTIC_TYPE_STORE_QID0];
    u64Total += pstInvoke->u32L3DMAChannel[EN_L3DMA_STASTIC_TYPE_STORE_QID1];
    u64Total -= pstInvoke->u32L3DMAChannel[EN_L3DMA_STASTIC_TYPE_MOVE];

    return u64Total;
}

static inline MI_U64 _MI_IPU_Get_DMA_Total_Amount(MI_IPU_Invoke_t *pstInvoke)
{
    MI_U64 u64Total = 0;

    u64Total += pstInvoke->u32DMAChannel[EN_DMA_STASTIC_TYPE_LOAD_E][0];
    u64Total += pstInvoke->u32DMAChannel[EN_DMA_STASTIC_TYPE_LOAD_I][0];
    u64Total += pstInvoke->u32DMAChannel[EN_DMA_STASTIC_TYPE_STORE_E][0];
    u64Total += pstInvoke->u32DMAChannel[EN_DMA_STASTIC_TYPE_STORE_I][0];
    u64Total += pstInvoke->u32L3DMAChannel[EN_L3DMA_STASTIC_TYPE_LOAD_QID0];
    u64Total += pstInvoke->u32L3DMAChannel[EN_L3DMA_STASTIC_TYPE_LOAD_QID1];
    u64Total += pstInvoke->u32L3DMAChannel[EN_L3DMA_STASTIC_TYPE_STORE_QID0];
    u64Total += pstInvoke->u32L3DMAChannel[EN_L3DMA_STASTIC_TYPE_STORE_QID1];
    u64Total -= pstInvoke->u32L3DMAChannel[EN_L3DMA_STASTIC_TYPE_MOVE];

    return u64Total;
}

static inline void _MI_IPU_ClearVariableBuffer(MI_U32 u32VarAddr, MI_U32 u32NonStackSize, MI_U32 u32StackSize)
{
    MI_PHY u64VarAddr      = (MI_PHY)u32VarAddr << 4;
    MI_PHY u64VarAddrAlign = u64VarAddr & ~(MI_PHY)(PAGE_SIZE - 1);
    void * pVirtAddrAlign;

    if (u32NonStackSize || u32StackSize)
    {
        pVirtAddrAlign =
            mi_sys_Vmap(u64VarAddrAlign, u32NonStackSize + u32StackSize + (u64VarAddr - u64VarAddrAlign), FALSE);
        if (!pVirtAddrAlign)
        {
            CamOsPrintf("Error: fail to map varibale buffer 0x%llx size %u\n", u64VarAddr,
                        u32NonStackSize + u32StackSize);
            return;
        }
        memset(pVirtAddrAlign + (u64VarAddr - u64VarAddrAlign), 0, u32NonStackSize + u32StackSize);
        mi_sys_UnVmap(pVirtAddrAlign);
    }
}

static inline void _MI_IPU_CopyModelInfo(IPU_Model_Info_t *pDest, MI_IPU_Drv_Model_Info_t *pSrc, MI_U32 u32BatchModeIndex)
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

static inline MI_U64 _MI_IPU_Get_IpuTime(MI_U64 u64Cycle)
{
    MI_U32 u32Rem;
    MI_U64 u64Cnt;

    u64Cnt = div_u64_rem(u64Cycle, pgstDrvStruct->stFreqInfo.ipu_cur_freq, &u32Rem);
    if (u32Rem > 5)
    {
        u64Cnt++;
    }

    return u64Cnt;
}

MI_S32 MI_IPU_PostTask(MI_IPU_InOutTensorVector_t *pstVector, void *pInvokeGrp, MI_IPU_Drv_CHN_t *pstCHN)
{
    MI_U32                       u32IpuAffinity;
    MI_S32                       i;
    MI_S32                       s32Ret;
    MI_S32                       s32Temp;
    MI_S32                       s32QueueStatus;
    MI_U32                       u32Total;
    MI_U32                       u32PostCnt;
    MI_U32                       u32WakeupCnt;
    MI_U32                       u32DevId;
    MI_U32                       u32Choose;
    MI_U32                       u32SwdispDataSize;
    MI_U32                       u32AliveCoreStat;
    MI_IPU_Drv_Model_Info_t *    pstModelInfo = &pstCHN->stModelInfo;
    IPU_Dev_Info_t *             pastDevInfo[IPU_CORE_NUM];
    IPU_Dev_Info_t *             pstDevInfo;
    IPU_Task_t                   stTask;
    IPU_Task_t *                 pstTask = &stTask;
    MI_IPU_LFW_Dev_t *           pstLfwDev;
    MI_IPU_Invoke_t *            pstCurInvoke;
    MI_IPU_Invoke_t *            pstInvoke;
    ipu_dev_param                ipu_dev_param;
    L3DmaTcmParam_t              stTcmParam;
    MI_IPU_task_entity           stCurrTask;
    CamOsTsem_t                  stPublicWaitDoneTsem;
    MI_U32                       u32Ipu;
    MI_U32                       u32BatchGrpIndex;
    MI_U32                       u32NumInBatchGrp;
    MI_IPU_TensorInternal_t *    pstIO;
    MI_IPU_TensorInternal_Lfw_t *pstTaskTensor;
    MI_U32                       u32StackAddr;
    MI_U32                       u32LockCore;
    MI_U32                       u32CoreMask;
    MI_U32                       u32OfflineAddr;
    MI_IPU_Invoke_t *            pstInvokeGrp = pInvokeGrp;
    void *                       pSwdispData;
    MI_BOOL                      bVariableAvailable;
    MI_IPU_DevInfo_t *           pstDrvDevInfo = &pgstDrvStruct->stDevInfo;
    MI_U32                       u32VariableOwner;

restart:
    u32BatchGrpIndex = 0;
    u32PostCnt       = 0;
    u32NumInBatchGrp = pstVector->au32BatchGroup[0];
    pstIO            = pstVector->pstArrayTensors;

    memset(&stPublicWaitDoneTsem, 0, sizeof(stPublicWaitDoneTsem));
    CamOsTsemInit(&stPublicWaitDoneTsem, 0);

    memset(&stCurrTask, 0, sizeof(stCurrTask));
    CamOsTsemInit(&stCurrTask.stTsem, 0);
    stCurrTask.u32IpuAffinity = pstVector->u32IpuAffinity;
    stCurrTask.u32HeavyTask   = pstModelInfo->u8HeavyTask;
    stCurrTask.s32Weight      = MI_IPU_Calc_Task_Weight(pstVector->s32TaskPrio);
    stCurrTask.tid            = current->pid;
    enqueue_task(pst_task_rq, &stCurrTask);

wait_schedule:
    CamOsTsemDown(&stCurrTask.stTsem);
    pstCurInvoke = &pstInvokeGrp[u32PostCnt];
    u32LockCore  = 0;

next_task:
    CAM_OS_WRITE_ONCE(u32WakeupCnt, 1);

    MI_IPU_DevInUse_Lock(E_DevInUse_Invoke);

    u32AliveCoreStat = 0;
    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        if (g_pstLfwDev[i])
        {
            u32AliveCoreStat |= 1 << i;
            pastDevInfo[i] = &g_pstLfwDev[i]->pstTaskStruct->stDevInfo;
        }
    }

    if (!u32AliveCoreStat)
    {
        MI_IPU_DevInUse_Unlock(E_DevInUse_Invoke);
        dequeue_task(pst_task_rq, &stCurrTask);
        CamOsPrintf("all ipu cores were destroyed when task(%d) try to invoke\n", stCurrTask.tid);
        return E_IPU_ERR_DEV_NOT_LOCKED;
    }

    u32IpuAffinity = pstVector->u32IpuAffinity;
    if (u32IpuAffinity == 1)
    {
        u32IpuAffinity = pstModelInfo->u8IpuAffinity;
    }

    u32CoreMask = u32IpuAffinity & u32AliveCoreStat;
    if (!u32CoreMask)
    {
        MI_IPU_DevInUse_Unlock(E_DevInUse_Invoke);
        dequeue_task(pst_task_rq, &stCurrTask);
        CamOsPrintf(
            "no available ipu core when task(%d) try to invoke, affinity=0x%x, max_core=%d, alive_core=0x%x\n",
            stCurrTask.tid, u32IpuAffinity, IPU_CORE_NUM, u32AliveCoreStat);
        return E_IPU_ERR_NO_AVAILABLE_IPU;
    }

    u32Choose = 0;
    if (!u32LockCore)
    {
        bVariableAvailable = TRUE;
        if (get_core_mask_of_queue(pst_task_rq) & u32CoreMask)
        {
            u32Choose = IPU_CORE_NUM;
        }
        else if (!pstVector->u32VariableSize
                 && pstDrvDevInfo->au32MaxVariableSize[0] < pstCHN->u32NonStackSize + pstCHN->u32StackSize)
        {
            u32Choose          = IPU_CORE_NUM;
            bVariableAvailable = FALSE;
        }

        if (u32Choose == IPU_CORE_NUM)
        {
            MI_IPU_DevInUse_Unlock(E_DevInUse_Invoke);
            if (!bVariableAvailable)
            {
                dequeue_task(pst_task_rq, &stCurrTask);
                return E_IPU_ERR_VARIABLE_SIZE;
            }

            if (wake_up_first_task(pst_task_rq, &stCurrTask))
            {
                give_up_task(pst_task_rq, &stCurrTask);
            }
            goto wait_schedule;
        }

        s32QueueStatus = update_core_stat_of_queue(pst_task_rq, u32Choose, 1);
        if (s32QueueStatus & CORE_STAT_SUSPEND)
        {
            MI_IPU_DevInUse_Unlock(E_DevInUse_Invoke);
            if (wake_up_next_task(pst_task_rq, u32Choose, 0, &stCurrTask))
            {
                give_up_task(pst_task_rq, &stCurrTask);
            }
            goto wait_schedule;
        }
    }

    MI_IPU_DevInUse_Unlock(E_DevInUse_Invoke);

    pstLfwDev  = g_pstLfwDev[u32Choose];
    pstDevInfo = pastDevInfo[u32Choose];
    u32DevId   = pstLfwDev->u32DevId;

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
        u32VariableOwner = CAM_OS_READ_ONCE(pstDrvDevInfo->au32VariableOwner[u32DevId]);
        pstTask->u32VarAddr =
            CAM_OS_READ_ONCE(pstDrvDevInfo->astVariableGroupInfo[u32VariableOwner].astVarInfo[u32DevId].u64VariableAddr)
            >> 4;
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
        s32QueueStatus = update_core_stat_of_queue(pst_task_rq, u32Choose, 0);
        if (s32QueueStatus & CORE_STAT_SUSPEND)
        {
            _MI_IPU_Resume_UpdateVariable(u32Choose);
        }
        if (s32QueueStatus & CORE_STAT_OFFLINE)
        {
            _MI_IPU_FreeCore(u32Choose);
        }
        dequeue_task(pst_task_rq, &stCurrTask);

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

    pstTask->u32BatchModeIndex                   = 0;
    pstTask->stInOutTensor.u32InputTensorCount  = pstVector->au32InputTensorCnt[u32BatchGrpIndex];
    pstTask->stInOutTensor.u32OutputTensorCount = pstVector->au32OutputTensorCnt[u32BatchGrpIndex];
    u32Total = pstVector->au32InputTensorCnt[u32BatchGrpIndex] + pstVector->au32OutputTensorCnt[u32BatchGrpIndex];
    pstTaskTensor = pstTask->stInOutTensor.astArrayTensors;
    for (i = 0; i < u32Total; i++)
    {
        pstTaskTensor[i].u32PhyTensorAddr = pstIO[i].u32PhyTensorAddr;
        pstTaskTensor[i].u32TensorSize    = pstIO[i].u32TensorSize;
    }
    pstIO += u32Total;

    _MI_IPU_CopyModelInfo(&pstTask->stModelInfo, pstModelInfo, pstVector->au32BatchModeIndex[u32BatchGrpIndex]);

    memset(pstCurInvoke, 0, sizeof(MI_IPU_Invoke_t));
    pstCurInvoke->pstWaitDoneTsem = &stPublicWaitDoneTsem;
    pstCurInvoke->u32DevId        = pstLfwDev->u32DevId;
    pstCurInvoke->u64TaskId       = pstLfwDev->u64TaskId;
    if (stCurrTask.s32Weight < 0)
    {
        pstCurInvoke->u64TaskIdInGrp = pstLfwDev->u64TaskCnt_RT++;
    }
    else
    {
        pstCurInvoke->u64TaskIdInGrp = pstLfwDev->u64TaskCnt++;
    }
    pstCurInvoke->pu32PublicDoneCnt = &u32WakeupCnt;
    pstCurInvoke->s32Status         = -1;
    pstCurInvoke->u32HeavyTask      = pstModelInfo->u8HeavyTask;
    pstCurInvoke->u32ChnId          = pstModelInfo->u8ChnId;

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

    if (pstModelInfo->u32SwdispDataSize)
    {
        pSwdispData = pgstDrvStruct->pastCHN[pstTask->u32ChnId]->stSwdispMem.stSwdispData.pVirtAddr;
        sgs_swdisp_initOfflineInfo(pSwdispData + 8, *(MI_U32 *)pSwdispData, *(MI_U32 *)(pSwdispData + 4));
        Hal_Ipu_UnmaskSwdispIrq(u32DevId);
        _MI_IPU_AddMemForSwdisp(&pgstDrvStruct->pastCHN[pstTask->u32ChnId]->stSwdispMem, pstTask);
    }
    else
    {
        sgs_swdisp_deinitOfflineInfo();
    }

    u32Ipu = 1 << u32DevId;
    MI_IPU_RestoreDevPower(u32Ipu);

    if (pstModelInfo->u8HeavyTask)
    {
        ipu_dev_param.work_mode           = IPU_MULTICORE_MODE;
        ipu_dev_param.dma_param.remap_cfg = 0xa;
    }
    else
    {
        ipu_dev_param.work_mode           = IPU_SINGLECORE_MODE;
        ipu_dev_param.dma_param.remap_cfg = 0xe;
    }
    ipu_dev_param.dev_id                       = u32DevId;
    ipu_dev_param.bSerialMode                  = pstDevInfo->u32SerialMode;
    ipu_dev_param.dma_param.mmu_en             = 1;
    ipu_dev_param.dma_param.l3_cfg_size        = 0;
    ipu_dev_param.dma_param.remap_cfg_mask     = 0x3;
    ipu_dev_param.dma_param.burst_ost_num_mask = 0x3f;
    ipu_dev_param.dma_param.burst_len_set_mask = 0x7;
    ipu_dev_param.dma_param.mmu_cfg_addr       = pstTask->stModelInfo.au32MmuCfgAddr[pstTask->u32BatchModeIndex];
    ipu_dev_param.dma_param.mmu_cfg_size       = pstTask->stModelInfo.au32MmuCfgSize[pstTask->u32BatchModeIndex];
    ipu_dev_param.dma_param.l2_dma_e_qos_mask  = 0x33;
    ipu_dev_param.dma_param.l2_dma_i_qos_mask  = 0x11;
    ipu_dev_param.dma_param.l3_dma_qos_mask    = 0x33;

    u32StackAddr = (((MI_PHY)pstTask->u32VarAddr << 4) + pstTask->u32NonStackSize) >> 4;
    Hal_Ipu_WorkModeInit(&ipu_dev_param);
    Hal_Ipu_SetIO(&ipu_dev_param, pstModelInfo->u32ModelPhyAddr, pstTask->u32VarAddr, u32StackAddr, pstTask);

    u32SwdispDataSize = pstModelInfo->u32SwdispDataSize;
    if (u32SwdispDataSize > 1024)
    {
        u32SwdispDataSize = 0;
    }
    stTcmParam.u32TcmEmiAddr    = pstModelInfo->u32IpuFwPhyAddrExt >> 1;
    stTcmParam.u32TcmOffsetAddr = 0x10000000;
    stTcmParam.u32TcmRiscvAddr  = 0;
    stTcmParam.u32TcmLen        = ((u32SwdispDataSize + pstModelInfo->u32IpuFwSize) >> 5) - 1;
    stTcmParam.u32TcmPri        = 0;
    Hal_Ipu_ConfigL3DmaTcmParam(ipu_dev_param.dev_id, &stTcmParam);

    if (pstDevInfo->ipu_log_param.u32IpuLogEnable)
    {
        _MI_IPU_ClearVariableBuffer(pstTask->u32VarAddr, pstTask->u32NonStackSize, pstTask->u32StackSize);
        Hal_Ipu_LogStart(&ipu_dev_param, &pstDevInfo->ipu_log_param);
    }

    u32OfflineAddr = pstTask->stModelInfo.au32OfflineCmdAddr[pstTask->u32BatchModeIndex];
    Hal_Ipu_TimerInit(&ipu_dev_param);
    Hal_Ipu_Trigger(ipu_dev_param.dev_id, u32OfflineAddr,
                    pstTask->stModelInfo.au32OfflineCmdSize[pstTask->u32BatchModeIndex]);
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
            CamOsPrintf("Error: ipu timeout when wait ipu done, timeout ipu:0x%x ", u32Ipu);
        }
        else
        {
            CamOsPrintf("Error: ipu timeout when wait previous batch task, timeout ipu:0x%x ", u32Ipu);
        }

        MI_IPU_DevInUse_Lock(E_DevInUse_ProcessErr);
        for (i = 0; i < IPU_CORE_NUM; i++)
        {
            if (u32Ipu & (1 << i))
            {
                if (pgstDrvStruct->u32Debug)
                {
                    MI_IPU_ShowIpuStatus(i, pgstDrvStruct->pIpuSpace);
                }
                MI_IPU_CheckIpuTimeout(i, pgstDrvStruct->pIpuSpace);
                if (!g_pstLfwDev[i])
                {
                    CamOsPrintf("core%d has been shutdown\n", i);
                }
            }
        }
        MI_IPU_DevInUse_Unlock(E_DevInUse_ProcessErr);

        MI_IPU_SaveDevPower(u32Ipu);

        if (!pgstDrvStruct->u32AutoReset)
        {
            s32QueueStatus = update_core_stat_of_queue(pst_task_rq, u32Choose, 0);
            if (s32QueueStatus & CORE_STAT_SUSPEND)
            {
                _MI_IPU_Resume_UpdateVariable(u32Choose);
            }
            if (s32QueueStatus & CORE_STAT_OFFLINE)
            {
                _MI_IPU_FreeCore(u32Choose);
            }
            dequeue_task(pst_task_rq, &stCurrTask);
        }
        else
        {
            dequeue_task_pure(pst_task_rq, &stCurrTask);
            _MI_IPU_Record_SuspendQueue_Process(u32DevId);
        }

        CamOsSpinLockIrqSave(&g_stGlobalVar.stWaitTaskStruct[pstCurInvoke->u32DevId].stWaitTaskDoneLock);
        CAM_OS_LIST_FOR_EACH_ENTRY(pstInvoke, &g_stGlobalVar.stWaitTaskStruct[pstCurInvoke->u32DevId].stWaitTaskDoneList,
                                   stEntry)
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
            CamOsPrintf("Error: do not find invoking info from wait_done list, dev_id=%u, task_id=%llu, status=%d\n",
                        pstCurInvoke->u32DevId, pstCurInvoke->u64TaskId, pstCurInvoke->s32Status);
        }
        if (pstCurInvoke->s32Status < 0)
        {
            CamOsPrintf("Error: wait ipu invoking timeout, restart, dev_id=%u, task_id=%llu\n", pstCurInvoke->u32DevId,
                        pstCurInvoke->u64TaskId);
        }

        if (pgstDrvStruct->u32AutoReset)
        {
            if (!u32Ipu)
            {
                CamOsPrintf("Error: do not find timeout ipu\n");
            }
            pstVector->u32ResetIpu = u32Ipu;
        }
        s32Ret = E_IPU_ERR_TIMEOUT;
        goto exit;
    }
    else if (s32Ret)
    {
        MI_IPU_SaveDevPower(u32Ipu);

        s32QueueStatus = update_core_stat_of_queue(pst_task_rq, u32Choose, 0);
        if (s32QueueStatus & CORE_STAT_SUSPEND)
        {
            _MI_IPU_Resume_UpdateVariable(u32Choose);
        }
        if (s32QueueStatus & CORE_STAT_OFFLINE)
        {
            _MI_IPU_FreeCore(u32Choose);
        }
        dequeue_task(pst_task_rq, &stCurrTask);

        CamOsSpinLockIrqSave(&g_stGlobalVar.stWaitTaskStruct[pstCurInvoke->u32DevId].stWaitTaskDoneLock);
        CAM_OS_LIST_FOR_EACH_ENTRY(pstInvoke, &g_stGlobalVar.stWaitTaskStruct[pstCurInvoke->u32DevId].stWaitTaskDoneList,
                                   stEntry)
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
            CamOsPrintf("Error: do not find invoking info from wait_done list, dev_id=%u, task_id=%llu, status=%d\n",
                        pstCurInvoke->u32DevId, pstCurInvoke->u64TaskId, pstCurInvoke->s32Status);
        }
        CamOsPrintf("wait ipu invoking error = %d\n", s32Ret);
        goto exit;
    }

    MI_IPU_SaveDevPower(u32Ipu);

    if (pstVector->u32TaskCnt == u32PostCnt)
    {
        s32QueueStatus = update_core_stat_of_queue(pst_task_rq, u32Choose, 0);
        if (s32QueueStatus & CORE_STAT_SUSPEND)
        {
            _MI_IPU_Resume_UpdateVariable(u32Choose);
        }
        if (s32QueueStatus & CORE_STAT_OFFLINE)
        {
            _MI_IPU_FreeCore(u32Choose);
        }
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

        pstCurInvoke++;
        u32LockCore = u32CoreMask;
        goto next_task;
    }

    if (pstVector->u32TaskCnt != 1)
    {
        s32Temp = pstInvokeGrp[0].s32Status;
        for (i = 1; i < pstVector->u32TaskCnt; i++)
        {
            if (pstInvokeGrp[i].s32Status != s32Temp)
            {
                CamOsPrintf("Error: return status %d %d, taskid=%llu, dev=%u, taskid=%llu, dev=%u\n", s32Temp,
                            pstInvokeGrp[i].s32Status, pstInvokeGrp[0].u64TaskId, pstInvokeGrp[0].u32DevId,
                            pstInvokeGrp[i].u64TaskId, pstInvokeGrp[i].u32DevId);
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
        goto restart;
    }
    else if (pstCurInvoke->s32Status == E_LFW_MSG_TYPE_IPU_TIMEOUT)
    {
        CamOsPrintf("drop taskid=%llu due to ipu hang\n", pstCurInvoke->u64TaskId);
        s32Ret = E_IPU_ERR_HANG;
    }
    else if (pstCurInvoke->s32Status == E_LFW_MSG_TYPE_SWDISP_ERR)
    {
        switch (pstCurInvoke->s32ErrCode)
        {
            case E_SWDISP_FUNC_UNREGISTER:
                s32Ret = E_IPU_ERR_SWDISP_UNREG;
                break;
            case E_SWDISP_FUNC_UNFINDTASKID:
                s32Ret = E_IPU_ERR_SWDISP_TASKID;
                break;
            case E_SWDISP_FUNC_INVALIDPARAM:
                s32Ret = E_IPU_ERR_SWDISP_PARAM;
                break;
            case E_SWDISP_FUNC_UNEXPECTED:
                s32Ret = E_IPU_ERR_SWDISP_UNEXPECT;
                break;
            default:
                s32Ret = E_IPU_ERR_SWDISP_OTHER;
                break;
        }
        CamOsPrintf("[ipu%u]swdisp error=%d, taskid=%llu\n", pstCurInvoke->u32DevId, s32Ret, pstCurInvoke->u64TaskId);
    }
    else
    {
        CamOsPrintf("unexpected task status=%d\n", pstCurInvoke->s32Status);
        s32Ret = E_IPU_ERR_FAILED;
    }

    pstVector->stRuntimeInfo.u64IpuTime        = 0;
    pstVector->stRuntimeInfo.u64BandWidth      = 0;
    pstVector->stRuntimeInfo.u64BandWidthRead  = 0;
    pstVector->stRuntimeInfo.u64BandWidthWrite = 0;
    for (i = 0; i < pstVector->u32TaskCnt; i++)
    {
        pstVector->stRuntimeInfo.u64IpuTime += pstInvokeGrp[i].u64Cycle;
        pstVector->stRuntimeInfo.u64BandWidthRead += _MI_IPU_Get_DMA_Load_Amount(&pstInvokeGrp[i]);
        pstVector->stRuntimeInfo.u64BandWidthWrite += _MI_IPU_Get_DMA_Store_Amount(&pstInvokeGrp[i]);
        pstVector->stRuntimeInfo.u64BandWidth += _MI_IPU_Get_DMA_Total_Amount(&pstInvokeGrp[i]);
    }
    pstVector->stRuntimeInfo.u64IpuTime = _MI_IPU_Get_IpuTime(pstVector->stRuntimeInfo.u64IpuTime);

exit:
    if (pstDevInfo->ipu_log_param.u32IpuLogEnable)
    {
        if (pstModelInfo->u8HeavyTask)
        {
            for (i = 0; i < IPU_CORE_NUM; i++)
            {
                if (pstDevInfo->ipu_log_param.addr_param[i].size)
                {
                    pgstDrvStruct->ipu_log_param.addr_param[i].used_size =
                        pstDevInfo->ipu_log_param.addr_param[i].used_size;
                }
                if (pstDevInfo->ipu_log_param.corectrl_log_param[i].size)
                {
                    pgstDrvStruct->ipu_log_param.corectrl_log_param[i].used_size =
                        pstDevInfo->ipu_log_param.corectrl_log_param[i].used_size;
                }
            }
        }
        else
        {
            for (i = 0; i < IPU_CORE_NUM; i++)
            {
                pgstDrvStruct->ipu_log_param.addr_param[i].used_size         = 0;
                pgstDrvStruct->ipu_log_param.corectrl_log_param[i].used_size = 0;
            }
            if (pstDevInfo->ipu_log_param.addr_param[pstDevInfo->u32DevId].size)
            {
                pgstDrvStruct->ipu_log_param.addr_param[pstDevInfo->u32DevId].used_size =
                    pstDevInfo->ipu_log_param.addr_param[pstDevInfo->u32DevId].used_size;
            }
            if (pstDevInfo->ipu_log_param.corectrl_log_param[pstDevInfo->u32DevId].size)
            {
                pgstDrvStruct->ipu_log_param.corectrl_log_param[pstDevInfo->u32DevId].used_size =
                    pstDevInfo->ipu_log_param.corectrl_log_param[pstDevInfo->u32DevId].used_size;
            }
        }
    }

    return s32Ret;
}

static inline void _MI_IPU_UpdateChnTimeConsumeStat(MI_U32 u32ChnId, MI_U64 u64ConsumeUs)
{
    MI_U32                    u32Interval;
    MI_U32                    u32Rem;
    MI_IPU_CHN_TimeConsume_t *pstTimeConsume = &pgstDrvStruct->pastCHN[u32ChnId]->stTimeConsume;
    CamOsTimespec_t           tv;
    MI_U64                    u64Temp;

    CamOsSpinLock(&pstTimeConsume->stSpinlock);
    CamOsGetMonotonicTime(&tv);

    u64Temp = pstTimeConsume->u64Total;
    if (u64Temp)
    {
        u32Interval = (tv.nSec - pstTimeConsume->tv.nSec) * 1000
                      + (tv.nNanoSec - pstTimeConsume->tv.nNanoSec) / 1000000;
    }

    if (!u64Temp || u32Interval > pgstDrvStruct->u32ChnTimeConsumeRange)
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
        pstTimeConsume->u32Cnt++;
        pstTimeConsume->u64Total = u64ConsumeUs + u64Temp;
        pstTimeConsume->u64Avg   = div_u64_rem(pstTimeConsume->u64Total, pstTimeConsume->u32Cnt, &u32Rem);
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

static void _MI_IPU_Record_Util(MI_U32 u32DevId, MI_U32 u32HeavyTask, MI_U64 u64Cycle, MI_U32 u32ChnId)
{
    int    i;
    MI_U32 u32Rem;
    MI_U64 u64Cnt;

    u64Cnt = div_u64_rem(u64Cycle, pgstDrvStruct->stFreqInfo.ipu_cur_freq, &u32Rem);
    if (u32Rem > 5)
    {
        u64Cnt++;
    }

    if (u32HeavyTask)
    {
        for (i = 0; i < IPU_CORE_NUM; i++)
        {
            CamOsSpinLock(&pgstDrvStruct->stIpuUtil.astSpinlock[i]);
            pgstDrvStruct->stIpuUtil.au64IpuUtil[i] += u64Cnt;
            CamOsSpinUnlock(&pgstDrvStruct->stIpuUtil.astSpinlock[i]);
        }
    }
    else
    {
        CamOsSpinLock(&pgstDrvStruct->stIpuUtil.astSpinlock[u32DevId]);
        pgstDrvStruct->stIpuUtil.au64IpuUtil[u32DevId] += u64Cnt;
        CamOsSpinUnlock(&pgstDrvStruct->stIpuUtil.astSpinlock[u32DevId]);
    }

    if (perfMonitor)
    {
        _MI_IPU_UpdateChnTimeConsumeStat(u32ChnId, u64Cnt);
    }
}

MI_U64 MI_IPU_Get_Util(MI_U32 u32DevId)
{
    return pgstDrvStruct->stIpuUtil.au64IpuUtil[u32DevId];
}

MI_S32 MI_IPU_Invoke_Done(Riscv_Msg_t *pstMsg)
{
    int              i;
    int              j;
    MI_U32           u32DevId;
    MI_U32           u32DoneCnt;
    MI_IPU_Invoke_t *pstInvoke;

    if (pstMsg->dev_id >= IPU_CORE_NUM)
    {
        CamOsPrintf("Error: dev_id = %u\n", pstMsg->dev_id);
        return -1;
    }

    u32DevId = pstMsg->dev_id;

    CamOsSpinLockIrqSave(&g_stGlobalVar.stWaitTaskStruct[u32DevId].stWaitTaskDoneLock);
    pstInvoke = CAM_OS_LIST_FIRST_ENTRY(&g_stGlobalVar.stWaitTaskStruct[u32DevId].stWaitTaskDoneList, MI_IPU_Invoke_t,
                                        stEntry);
    if (&pstInvoke->stEntry != &g_stGlobalVar.stWaitTaskStruct[u32DevId].stWaitTaskDoneList)
    {
        CAM_OS_LIST_DEL(&pstInvoke->stEntry);
    }
    CamOsSpinUnlockIrqRestore(&g_stGlobalVar.stWaitTaskStruct[u32DevId].stWaitTaskDoneLock);

    if (&pstInvoke->stEntry == &g_stGlobalVar.stWaitTaskStruct[u32DevId].stWaitTaskDoneList)
    {
        CamOsPrintf("Error: do not find invoke task, dev_id = %u\n", pstMsg->dev_id);
        return -1;
    }

    pstInvoke->s32Status = pstMsg->type;
    if (pstInvoke->s32Status == E_LFW_MSG_TYPE_INVOKE_DONE)
    {
        pstInvoke->u64Cycle = pstMsg->tcm_cycle.u64Val;
        _MI_IPU_Record_Util(u32DevId, pstInvoke->u32HeavyTask, pstInvoke->u64Cycle, pstInvoke->u32ChnId);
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
    }
    else if (pstInvoke->s32Status == E_LFW_MSG_TYPE_SWDISP_ERR)
    {
        pstInvoke->s32ErrCode = pstMsg->data;
        _MI_IPU_Record_Util(u32DevId, pstInvoke->u32HeavyTask, pstMsg->tcm_cycle.u64Val, pstInvoke->u32ChnId);
    }

    u32DoneCnt = CAM_OS_READ_ONCE(*pstInvoke->pu32PublicDoneCnt);
    u32DoneCnt--;
    CAM_OS_WRITE_ONCE(*pstInvoke->pu32PublicDoneCnt, u32DoneCnt);
    if (!u32DoneCnt)
    {
        CamOsTsemUp(pstInvoke->pstWaitDoneTsem);
    }

    return 0;
}

MI_S32 MI_IPU_WakeUp_Pending_Task(Riscv_Msg_t *pstMsg)
{
    CamOsTsemUp(&g_stGlobalVar.stGlobalFifoWait.stWaitFifoSem);

    return 0;
}

void MI_IPU_Get_Lfw_Version(IPU_Task_Struct_t *pstTaskStruct)
{
    int i;

    if (!pgstDrvStruct->lfw_ver[0])
    {
        for (i = 0; i < sizeof(pgstDrvStruct->lfw_ver) - 1; i++)
        {
            pgstDrvStruct->lfw_ver[i] = pstTaskStruct->stExtension.version[i];
        }
    }
}
