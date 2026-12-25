#include <linux/stddef.h>

#include "../../../../../../../interface/include/ipu/hal_ipu_common.h"
#include "../../../../../../../interface/include/ipu/hal_ipu_public.h"

#define IPU_CTRL_SET(dev, reg, field, value) HAL_IPU_SET(_gpstDev->ipu_ctrl[dev], reg, field, value)
#define IPU_CTRL_GET(dev, reg, field)        HAL_IPU_GET(_gpstDev->ipu_ctrl[dev], reg, field)

void Hal_Ipu_CtrlInit(ipu_dev_param *pstDevParam)
{
    uint32_t u32DevId = pstDevParam->dev_id;

    IPU_CTRL_SET(u32DevId, inst_dec0_ctrl, inst_dec0_en, 0);
    IPU_CTRL_SET(u32DevId, inst_dec0_ctrl, inst_dec0_cmd_wr_prot, 1);
    IPU_CTRL_SET(u32DevId, inst_dec0_ctrl, inst_dec0_mem_wr_prot, 0);
    if (pstDevParam->bSerialMode)
    {
        IPU_CTRL_SET(u32DevId, inst_dec0_ctrl, inst_dec0_serial_mode_ext, 1);
        IPU_CTRL_SET(u32DevId, inst_dec0_ctrl, inst_dec0_serial_mode, 1);
    }
    else
    {
        IPU_CTRL_SET(u32DevId, inst_dec0_ctrl, inst_dec0_serial_mode_ext, 0);
        IPU_CTRL_SET(u32DevId, inst_dec0_ctrl, inst_dec0_serial_mode, 0);
    }
    IPU_CTRL_SET(u32DevId, inst_mem0_cfg, inst_dec0_buf_mode, 1);
    IPU_CTRL_SET(u32DevId, inst_dec0_ctrl, inst_dec0_en, 1);
    IPU_CTRL_SET(u32DevId, inst_dec_misc_ctrl, inst_dec_misc_reserved, 2);
}

void Hal_Ipu_Trigger(uint32_t u32DevId, uint64_t u64Address, uint32_t u32Size)
{
    IPU_CTRL_SET(u32DevId, sw_reset, sw_reset, 1);
    IPU_CTRL_SET(u32DevId, sw_reset, sw_reset, 0);
    IPU_CTRL_SET(u32DevId, inst_dma_mem_cfg, inst_dma_mem_task_len, 0x10);
    IPU_CTRL_SET(u32DevId, inst_dma_addr, inst_dma_addr, u64Address);
    IPU_CTRL_SET(u32DevId, inst_dma_len, inst_dma_len, u32Size >> 4);
    IPU_CTRL_SET(u32DevId, inst_dec0_ctrl, inst_dec0_mem_wr_prot, 0);
    IPU_CTRL_SET(u32DevId, huffmantable_online_cfg, huffmantable_online_cfg_en, 0);
    IPU_CTRL_SET(u32DevId, inst_mem_level_depth, dynamic_buf_level_full_depth, 0x40);
    IPU_CTRL_SET(u32DevId, inst_dma_trig_stop, inst_dma_trig, 1);
}

int Hal_Ipu_GetIpuDoneIrqStat(uint32_t u32DevId)
{
    return IPU_CTRL_GET(u32DevId, inst_dec0_irq_status, inst_dec0_done_irq_status);
}

void Hal_Ipu_ClearIpuDoneIrq(uint32_t u32DevId)
{
    IPU_CTRL_SET(u32DevId, inst_dec0_irq_clr, inst_dec0_done_irq_clr, 1);
}

void Hal_Ipu_UnmaskIpuDoneIrq(uint32_t u32DevId)
{
    IPU_CTRL_SET(u32DevId, inst_dec0_irq_mask, inst_dec0_done_irq_mask, 0);
}

int Hal_Ipu_GetEndTaskIrqStat(uint32_t u32DevId)
{
    return IPU_CTRL_GET(u32DevId, inst_dec0_irq_status, ipu_ctrl_end_task_done_irq_status);
}

void Hal_Ipu_TriggerEndTask(uint32_t u32DevId)
{
    IPU_CTRL_SET(u32DevId, inst_dec0_ctrl, ipu_ctrl_end_task_prot, 0);
    IPU_CTRL_SET(u32DevId, ipu_ctrl_end_task_trig, ipu_ctrl_end_task_trig, 1);
}

void Hal_Ipu_FinishEndTask(uint32_t u32DevId)
{
    IPU_CTRL_SET(u32DevId, inst_dec0_irq_clr, ipu_ctrl_end_task_done_irq_clr, 1);
}

void Hal_Ipu_UnmaskEndTaskIrq(uint32_t u32DevId)
{
    IPU_CTRL_SET(u32DevId, inst_dec0_irq_mask, ipu_ctrl_end_task_done_irq_mask, 0);
}

uint64_t Hal_Ipu_GetIpuDoneCycle(uint32_t u32DevId)
{
    uint32_t u32Low = IPU_CTRL_GET(u32DevId, ipu_timer_lo_last, ipu_timer_lo_last);
    uint32_t u32High = IPU_CTRL_GET(u32DevId, ipu_timer_hi_last, ipu_timer_hi_last);

    return ((uint64_t)u32High << 32) | u32Low;
}
