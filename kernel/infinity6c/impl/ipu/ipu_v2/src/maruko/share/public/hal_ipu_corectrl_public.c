#include "../../../../../../../interface/include/ipu/reg_ipu_global_ctrl.h"
#include "../../../../../../../interface/include/ipu/reg_ipu_ctrl.h"
#include "../../../../../../../interface/include/ipu/reg_ipu_cctrl.h"
#include "../../../../../../../interface/include/ipu/reg_ipu_sr.h"
#include "../../../../../../../interface/include/ipu/reg_ipu_dma_para.h"
#include "../../../../../../../interface/include/ipu/reg_ipu_log.h"
#include "../../../../../../../interface/include/ipu/reg_ipu_dma_ctrl.h"
#include "../../../../../../../interface/include/ipu/reg_ipu_mmu_ctrl.h"
#include "../../../../../../../interface/include/ipu/reg_ipu_lut_ctrl.h"
#include "../../../../../../../interface/include/ipu/hal_ipu_datatype.h"
#include "../../../../../../../interface/include/ipu/hal_ipu_common.h"
#include "../../../../../../../interface/include/ipu/hal_ipu_private.h"

void Hal_Ipu_CoreCtrlInit(ipu_dev_param *pstDevParam)
{
    ipu_dev *pDev     = _gpstDev;
    uint32_t u32DevId = pstDevParam->dev_id;

    pDev->ipu_core_ctrl[u32DevId]->inst_dec0_en          = 0;
    pDev->ipu_core_ctrl[u32DevId]->inst_dec0_cmd_wr_prot = 1;
    pDev->ipu_core_ctrl[u32DevId]->inst_dec0_mem_wr_prot = 1;
    if (pstDevParam->bSerialMode)
    {
        pDev->ipu_core_ctrl[u32DevId]->inst_dec0_serial_mode = 1;
    }
    else
    {
        pDev->ipu_core_ctrl[u32DevId]->inst_dec0_serial_mode = 0;
    }
    pDev->ipu_core_ctrl[u32DevId]->inst_dec0_buf_mode = 1;
    pDev->ipu_core_ctrl[u32DevId]->inst_dec0_en       = 1;
}

void Hal_Ipu_Trigger(uint32_t u32DevId, uint64_t u64Address, uint32_t u32Size)
{
    ipu_dev *pDev = _gpstDev;

    pDev->ipu_core_ctrl[u32DevId]->sw_reset = 1;
    pDev->ipu_core_ctrl[u32DevId]->sw_reset = 0;

    pDev->ipu_core_ctrl[u32DevId]->inst_dma_mem_task_len        = 0x10;
    pDev->ipu_core_ctrl[u32DevId]->inst_dma_addr                = (uint32_t)u64Address;
    pDev->ipu_core_ctrl[u32DevId]->inst_dma_len                 = u32Size >> 4;
    pDev->ipu_core_ctrl[u32DevId]->inst_dec0_mem_wr_prot        = 0;
    pDev->ipu_core_ctrl[u32DevId]->huffmantable_online_cfg_en   = 0;
    pDev->ipu_core_ctrl[u32DevId]->dynamic_buf_level_full_depth = 0x100;
    pDev->ipu_core_ctrl[u32DevId]->inst_dma_trig                = 1;

    Hal_Ipu_RunCmodel(u64Address << 4, u32Size);
}

int Hal_Ipu_GetIpuDoneIrqStat(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;

    return pDev->ipu_core_ctrl[u32DevId]->inst_dec0_done_irq_status;
}

void Hal_Ipu_ClearIpuDoneIrq(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;

    pDev->ipu_core_ctrl[u32DevId]->inst_dec0_done_irq_clr = 1;
}

void Hal_Ipu_UnmaskIpuDoneIrq(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;

    pDev->ipu_core_ctrl[u32DevId]->inst_dec0_done_irq_mask = 0;
}

int Hal_Ipu_GetIpuCctrlIrq0Sts(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;

    return pDev->ipu_core_ctrl[u32DevId]->inst_dec0_irq_status;
}

uint64_t Hal_Ipu_GetIpuDoneCycle(uint32_t u32DevId)
{
    uint64_t u64Cycle;
    uint32_t u32Low, u32High;
    ipu_dev *pDev = _gpstDev;

    u32Low   = pDev->ipu_core_ctrl[u32DevId]->ipu_timer_lo_last;
    u32High  = pDev->ipu_core_ctrl[u32DevId]->ipu_timer_hi_last;
    u64Cycle = ((uint64_t)u32High << 32) | u32Low;

    return u64Cycle;
}
