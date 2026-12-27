#include "mi_module_define.h"
#include "ipu_common_datatype.h"
#include "hal_ipu_private.h"
#include "hal_ipu_public.h"
#include "reg_ipu_cctrl.h"
#include "reg_ipu_ctrl.h"
#include "reg_ipu_dma_para.h"
#include "reg_ipu_global_ctrl.h"
#include "sgs_img.h"
#include "ipu_macros.h"

#define IPU_DEC0_IDLE         1
#define IPU_DEC0_TIMEOUT      10000
#define IPU_IMI_ADDR_MASK     0x7FFFFF
#define IPU_CMDQ_DONE_MSG     0x123
#define CMDQ_REG_IPU_DONE_MSG 0x15302A

#define IPU_CMDQ_IF(pDev)                ((MHAL_CMDQ_CmdqInterface_t *)(pDev)->pPrivate)
#define IPU_CHIPTOP_REG(base, offset)    (*(volatile uint16_t *)((ulong)(base) + (offset)))
#define REG_IPU_CHIPTOP_BANK             0x2A6000
#define IPU_INST_DMA_ADDR(pstInst)       ((pstInst)->u32L3Addr ? (pstInst)->u32L3Addr : (pstInst)->u64InstAddr)

void Hal_Ipu_CoreCtrlInit(ipu_dev_param *pstDevParam)
{
    ipu_dev *pDev          = _gpstDev;
    uint32_t u32DevId      = pstDevParam->dev_id;
    uint32_t u32SerialMode = pstDevParam->bSerialMode ? 1 : 0;

    HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_dec0_ctrl, inst_dec0_en, 0);
    HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_dec0_ctrl, inst_dec0_cmd_wr_prot, 1);
    HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_dec0_ctrl, inst_dec0_mem_wr_prot, 1);
    HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_dec0_ctrl, inst_dec0_serial_mode, u32SerialMode);
    HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_mem0_cfg, inst_dec0_buf_mode, 1);
    HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_dec0_ctrl, inst_dec0_en, 1);
    if (u32DevId == 0)
    {
        HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], ipu_cctrl_dma_inst_thread_pri, ipu_cctrl_dma_inst_thread_pri_used, 1);
        HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], ipu_cctrl_dma_inst_thread_pri, ipu_cctrl_mmu_thread_pri, 1);
        HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], ipu_cctrl_dma_inst_thread_pri, ipu_cctrl_log_thread_pri, 1);
    }
    HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_dec0_fetch_inst_id_sel_all, inst_dec0_fetch_inst_id_sel_all_used, 1);
}

int Hal_Ipu_CoreCtrlDec0Sync(uint32_t u32DevId, void *pInst, uint32_t u32Size)
{
    uint32_t i;
    ipu_dev *pDev = _gpstDev;

    Hal_Ipu_CreateCmdqEntry(pInst, u32Size);
    for (i = 0; i < u32Size; i++)
    {
        HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_mem0_cmd, inst_mem0_cmd_data, ((uint32_t *)pInst)[i]);
    }
    return 0;
}

int Hal_Ipu_CoreCtrlDec0Int(uint32_t u32DevId, void *pInst, uint32_t u32Size)
{
    ipu_dev *pDev = _gpstDev;
    uint32_t u32DoneInt;
    uint32_t i, u32Timeout = IPU_DEC0_TIMEOUT;

    Hal_Ipu_CreateCmdqEntry(pInst, u32Size);
    for (i = 0; i < u32Size; i++)
    {
        HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_mem0_cmd, inst_mem0_cmd_data, ((uint32_t *)pInst)[i]);
    }
    do
    {
        u32DoneInt = HAL_IPU_GET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_dec0_status, inst_dec0_fsm);
        if (u32DoneInt == IPU_DEC0_IDLE)
        {
            return 0;
        }
    } while (--u32Timeout);
    return -1;
}

void Hal_Ipu_Trigger(uint32_t u32DevId, uint64_t u64Address, uint32_t u32Size, void *pExtraInfo)
{
    ipu_dev *          pDev               = _gpstDev;
    uint64_t           u64AddrForHW       = 0;
    uint64_t           u64AddrForCmodel   = 0;
    uint32_t           u32SizeForCmodel   = u32Size;
    uint32_t           bEnableDyInstInL3  = 0;
    StaticInstInfo_t * pstStaticInstInfo  = NULL;
    SGS_IPUInstInfo_t *pstDynamicInstInfo = NULL;
    uint32_t           u32InstImiBase     = 0;
    uint32_t           u32InstImiSize     = 0;
    uint32_t           u32InstDmaAddrSt   = 0;
    uint32_t           u32InstDmaLenSt    = 0;
    uint32_t           u32InstDmaTrig     = 0;
    uint32_t           u32InstDmaAddrDy;
    uint32_t           u32InstDmaLenDy;

    HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], sw_reset, sw_reset, 1);
    HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], sw_reset, sw_reset, 0);
    HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_dma_mem_cfg, inst_dma_mem_task_len, 0x10);

    if (pExtraInfo)
    {
        OfflineInstInfo_t *pstOfflineInstInfo = pExtraInfo;

        pstStaticInstInfo  = pstOfflineInstInfo->pstStaticInfo;
        pstDynamicInstInfo = pstOfflineInstInfo->pstDynamicInfo;
        bEnableDyInstInL3  = pstOfflineInstInfo->bEnableDyInstInL3;
    }
    u64AddrForHW     = u64Address << 4;
    u64AddrForCmodel = u64AddrForHW;
    if (pstStaticInstInfo && pstStaticInstInfo->u32InstSize)
    {
        u64AddrForHW += pstStaticInstInfo->u32ImiSize;
        u32InstImiBase   = pstStaticInstInfo->u32ImiBaseAddr & IPU_IMI_ADDR_MASK;
        u32InstImiSize   = pstStaticInstInfo->u32ImiSize & IPU_IMI_ADDR_MASK;
        u32InstDmaAddrSt = pstStaticInstInfo->u32InstAddr >> 4;
        u32InstDmaLenSt  = pstStaticInstInfo->u32InstSize >> 4;
        u32InstDmaTrig   = pstStaticInstInfo->bTrigerStInst ? 1 : 0;
    }
    HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], l3dma_inst_imi_base_addr, inst_imi_base_addr, u32InstImiBase);
    HAL_IPU_SET(u32DevId, pDev->dma_para[u32DevId], l3dma_inst_imi_cfg_size, inst_imi_cfg_size, u32InstImiSize);
    HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_dma_addr_st, inst_dma_emi_addr_st, u32InstDmaAddrSt);
    HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_dma_len_st, inst_dma_len_st, u32InstDmaLenSt);
    HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_dma_trig_stop_st, inst_dma_trig_st, u32InstDmaTrig);

    if (pstDynamicInstInfo)
    {
        u64AddrForHW     = IPU_INST_DMA_ADDR(&pstDynamicInstInfo[0]);
        u32InstDmaAddrDy = u64AddrForHW >> 4;
        u32InstDmaLenDy  = pstDynamicInstInfo[0].u32InstSize >> 4;
        u64AddrForHW = IPU_INST_DMA_ADDR(&pstDynamicInstInfo[1]);
        HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_dma_addr_middle, inst_dma_emi_addr_middle, u64AddrForHW >> 4);
        HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_dma_len_middle, inst_dma_len_middle, pstDynamicInstInfo[1].u32InstSize >> 4);
        u64AddrForHW = IPU_INST_DMA_ADDR(&pstDynamicInstInfo[2]);
        HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_dma_addr_bottom, inst_dma_emi_addr_bottom, u64AddrForHW >> 4);
        HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_dma_len_bottom, inst_dma_len_bottom, pstDynamicInstInfo[2].u32InstSize >> 4);
        u32SizeForCmodel = pstDynamicInstInfo[2].u64InstAddr + pstDynamicInstInfo[2].u32InstSize - pstDynamicInstInfo[0].u64InstAddr;
        HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_dma_trig_stop, inst_dma_dy_inst_in_l3, bEnableDyInstInL3);
    }
    else
    {
        u32InstDmaAddrDy = u64AddrForHW >> 4;
        u32InstDmaLenDy  = u32Size >> 4;
    }
    HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_dma_addr, inst_dma_emi_addr, u32InstDmaAddrDy);
    HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_dma_len, inst_dma_len, u32InstDmaLenDy);
    HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_dec0_ctrl, inst_dec0_mem_wr_prot, 0);
    HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], huffmantable_online_cfg, huffmantable_online_cfg_en, 0);
    HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_mem_level_depth, dynamic_buf_level_full_depth, 0x100);
    HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_dma_trig_stop, inst_dma_trig, 1);
    Hal_Ipu_RunCmodel(u64AddrForCmodel, u32SizeForCmodel);
}

int Hal_Ipu_GetIpuDoneIrqStat(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;
    uint32_t u32Status;

    u32Status = HAL_IPU_GET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_dec0_irq_status, inst_dec0_done_irq_status);
    return u32Status;
}

void Hal_Ipu_ClearIpuDoneIrq(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;

    pDev->ipu_core_ctrl[u32DevId]->inst_dec0_done_irq_clr = 1;
}

void Hal_Ipu_UnmaskIpuDoneIrq(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;

    HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_dec0_irq_mask, inst_dec0_done_irq_mask, 0);
    HAL_IPU_SET(u32DevId, pDev->ipu_ctrl[u32DevId], inst_dec0_irq_mask, inst_dec0_done_irq_mask, 1);
}

uint32_t Hal_Ipu_GetIpuIrqSts(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;

    return HAL_IPU_GET(u32DevId, pDev->ipu_global_ctrl[u32DevId], int_irq_sts, int_irq_sts);
}

void Hal_Ipu_UnmaskEndTaskIrq(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;

    HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_dec0_irq_mask, ipu_cctrl_end_task_done_irq_mask, 0);
}

int Hal_Ipu_GetIpuCctrlIrq0Sts(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;
    int      s32Status;

    s32Status = HAL_IPU_GET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_dec0_irq_status, inst_dec0_irq_status);
    return s32Status;
}

uint64_t Hal_Ipu_GetCurIpuCycle(uint32_t u32DevId)
{
    uint64_t u64Cycle;
    uint32_t u32Low, u32High;
    ipu_dev *pDev = _gpstDev;

    u32Low   = HAL_IPU_GET(u32DevId, pDev->ipu_core_ctrl[u32DevId], ipu_timer_lo_cur, ipu_timer_lo_cur);
    u32High  = HAL_IPU_GET(u32DevId, pDev->ipu_core_ctrl[u32DevId], ipu_timer_hi_cur, ipu_timer_hi_cur);
    u64Cycle = u32High;
    u64Cycle = (u64Cycle << 32) | u32Low;
    return u64Cycle;
}

uint64_t Hal_Ipu_GetIpuDoneCycle(uint32_t u32DevId)
{
    uint64_t u64Cycle;
    uint32_t u32Low, u32High;
    ipu_dev *pDev = _gpstDev;

    u32Low   = HAL_IPU_GET(u32DevId, pDev->ipu_core_ctrl[u32DevId], ipu_timer_lo_last, ipu_timer_lo_last);
    u32High  = HAL_IPU_GET(u32DevId, pDev->ipu_core_ctrl[u32DevId], ipu_timer_hi_last, ipu_timer_hi_last);
    u64Cycle = u32High;
    u64Cycle = (u64Cycle << 32) | u32Low;
    return u64Cycle;
}

int Hal_Ipu_GetCurInst(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;
    int      s32InstId;

    s32InstId = HAL_IPU_GET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_dec0_cur_disp_inst_id, inst_dec0_cur_disp_inst_id);
    return s32InstId;
}

int Hal_Ipu_PollIpuDone(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;
    int      s32Ret;

    s32Ret = HAL_IPU_POLL(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_dec0_irq_status, inst_dec0_done_irq_status, 1);
    IPU_CMDQ_IF(pDev)->MHAL_CMDQ_WriteRegCmdq(pDev->pPrivate, CMDQ_REG_IPU_DONE_MSG, IPU_CMDQ_DONE_MSG);
    HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_dec0_irq_clr, inst_dec0_done_irq_clr, 1);
    return s32Ret;
}

void Hal_Ipu_KickOffCmdq(void)
{
    ipu_dev *pDev = _gpstDev;

    IPU_CMDQ_IF(pDev)->MHAL_CMDQ_KickOffCmdq(pDev->pPrivate);
}

int Hal_Ipu_WaitIpuDone(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;
    int      s32Ret;

    IPU_CMDQ_IF(pDev)->MHAL_CMDQ_CmdqAddWaitEventCmd(pDev->pPrivate, E_MHAL_CMDQEVE_IPU_TRIG0);
    s32Ret = HAL_IPU_POLL(u32DevId, pDev->dma_para[u32DevId], lazystore_trig, lazystore_trig, 0);
    Hal_Ipu_ConfigFrameTimeoutIrq(u32DevId, 1);
    IPU_CMDQ_IF(pDev)->MHAL_CMDQ_WriteRegCmdq(pDev->pPrivate, CMDQ_REG_IPU_DONE_MSG, IPU_CMDQ_DONE_MSG);
    HAL_IPU_SET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_dec0_irq_clr, inst_dec0_done_irq_clr, 1);
    return s32Ret;
}

void Hal_Ipu_CmdqWaitEvent(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;

    IPU_CMDQ_IF(pDev)->MHAL_CMDQ_CmdqAddWaitEventCmd(pDev->pPrivate, E_MHAL_CMDQEVE_IPU_TRIG0);
}

void Hal_Ipu_UpdateDevPrivateData(void *private)
{
    ipu_dev *pDev = _gpstDev;

    pDev->pPrivate = private;
}

void Hal_Ipu_GetDevPrivateData(void **pprivate)
{
    ipu_dev *pDev = _gpstDev;

    *pprivate = pDev->pPrivate;
}

int Hal_IPU_GetBusyStatus(long unsigned int ulChiptopBase, uint32_t u32DevId)
{
    int offset = (u32DevId == 0) ? 0x41 : 0x42;

    return IPU_CHIPTOP_REG(ulChiptopBase + REG_IPU_CHIPTOP_BANK, offset << 2) & 0x1;
}
