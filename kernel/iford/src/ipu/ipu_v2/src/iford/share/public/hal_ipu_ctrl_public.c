#include <linux/stddef.h>

#include "../../../../../include/hal_ipu_common.h"
#include "../../../../../include/hal_ipu_public.h"

#define IPU_CTRL_SET(dev, reg, field, value) HAL_IPU_SET(_gpstDev->ipu_ctrl[dev], reg, field, value)
#define IPU_CTRL_GET(dev, reg, field)        HAL_IPU_GET(_gpstDev->ipu_ctrl[dev], reg, field)

void Hal_Ipu_CtrlInit(ipu_dev_param *pstDevParam)
{
    ipu_dev *piVar1;
    unsigned int uVar2;
    uint32_t uVar3;

    piVar1 = _gpstDev;
    uVar3 = pstDevParam->dev_id;
    _gpstDev->ipu_ctrl[uVar3]->inst_dec0_ctrl = _gpstDev->ipu_ctrl[uVar3]->inst_dec0_ctrl & 0xfffffffe;
    piVar1->ipu_ctrl[uVar3]->inst_dec0_ctrl = piVar1->ipu_ctrl[uVar3]->inst_dec0_ctrl | 2;
    piVar1->ipu_ctrl[uVar3]->inst_dec0_ctrl = piVar1->ipu_ctrl[uVar3]->inst_dec0_ctrl & 0xfffffffb;
    uVar2 = piVar1->ipu_ctrl[uVar3]->inst_dec0_ctrl;
    if (pstDevParam->bSerialMode == 0)
    {
        uVar2 = uVar2 & 0xffffffef;
    }
    else
        uVar2 = uVar2 | 0x10;
    piVar1->ipu_ctrl[uVar3]->inst_dec0_ctrl = uVar2;
    piVar1->ipu_ctrl[uVar3]->inst_mem0_cfg = piVar1->ipu_ctrl[uVar3]->inst_mem0_cfg | 0x200;
    piVar1->ipu_ctrl[uVar3]->inst_dec0_ctrl = piVar1->ipu_ctrl[uVar3]->inst_dec0_ctrl | 1;
    piVar1->ipu_ctrl[uVar3]->inst_dec_misc_ctrl = (piVar1->ipu_ctrl[uVar3]->inst_dec_misc_ctrl & 0xffffff07) | 0x10;
}

void Hal_Ipu_ClearSwdispIrq(int core)
{
    if (core < 1)
        _gpstDev->ipu_ctrl[core]->inst_dec0_swdisp_irq_clr = 1;
}

int Hal_Ipu_GetSwdispIrqStatus(int core)
{
    return _gpstDev->ipu_ctrl[core]->inst_dec0_swdisp_irq_status & 1;
}

void Hal_Ipu_UnmaskSwdispIrq(int core)
{
    if (core < 1)
        _gpstDev->ipu_ctrl[core]->inst_dec0_swdisp_irq_mask = _gpstDev->ipu_ctrl[core]->inst_dec0_swdisp_irq_mask & 0xfffffffe;
}

void Hal_Ipu_MaskSwdispIrq(int core)
{
    if (core < 1)
        _gpstDev->ipu_ctrl[core]->inst_dec0_swdisp_irq_mask = _gpstDev->ipu_ctrl[core]->inst_dec0_swdisp_irq_mask | 1;
}

int Hal_Ipu_GetSwdispTask(int core, uint32_t *pu32Task)
{
    int iVar1;

    if (core < 1)
    {
        iVar1 = 0;
        *pu32Task = (uint32_t)_gpstDev->ipu_ctrl[core]->inst_dec0_swdisp_task;
    }
    else
        iVar1 = -1;
    return iVar1;
}

void Hal_Ipu_Trigger(uint32_t u32DevId, uint64_t u64Address, uint32_t u32Size)
{
    ipu_dev *piVar1;

    piVar1 = _gpstDev;
    _gpstDev->ipu_ctrl[u32DevId]->sw_reset = 1;
    piVar1->ipu_ctrl[u32DevId]->sw_reset = 0;
    piVar1->ipu_ctrl[u32DevId]->inst_dma_mem_cfg = (piVar1->ipu_ctrl[u32DevId]->inst_dma_mem_cfg & 0xffffff00) | 0x10;
    piVar1->ipu_ctrl[u32DevId]->inst_dma_addr = (uint32_t)u64Address;
    piVar1->ipu_ctrl[u32DevId]->inst_dma_len = u32Size >> 4;
    piVar1->ipu_ctrl[u32DevId]->inst_dec0_ctrl = piVar1->ipu_ctrl[u32DevId]->inst_dec0_ctrl & 0xfffffffb;
    piVar1->ipu_ctrl[u32DevId]->huffmantable_online_cfg = piVar1->ipu_ctrl[u32DevId]->huffmantable_online_cfg & 0xfffffffe;
    piVar1->ipu_ctrl[u32DevId]->inst_mem_level_depth = (piVar1->ipu_ctrl[u32DevId]->inst_mem_level_depth & 0xfffff800) | 0x100;
    piVar1->ipu_ctrl[u32DevId]->inst_dma_trig_stop = piVar1->ipu_ctrl[u32DevId]->inst_dma_trig_stop | 1;
}

int Hal_Ipu_GetIpuDoneIrqStat(uint32_t u32DevId)
{
    return _gpstDev->ipu_ctrl[u32DevId]->inst_dec0_irq_status & 1;
}

void Hal_Ipu_ClearIpuDoneIrq(uint32_t u32DevId)
{
    _gpstDev->ipu_ctrl[u32DevId]->inst_dec0_irq_clr = _gpstDev->ipu_ctrl[u32DevId]->inst_dec0_irq_clr | 1;
}

void Hal_Ipu_UnmaskIpuDoneIrq(uint32_t u32DevId)
{
    _gpstDev->ipu_ctrl[u32DevId]->inst_dec0_irq_mask = _gpstDev->ipu_ctrl[u32DevId]->inst_dec0_irq_mask & 0xfffffffe;
}

int Hal_Ipu_GetEndTaskIrqStat(uint32_t u32DevId)
{
    return (_gpstDev->ipu_ctrl[u32DevId]->inst_dec0_irq_status & 0x7f) >> 6;
}

void Hal_Ipu_TriggerEndTask(uint32_t u32DevId)
{
    ipu_dev *piVar1;

    piVar1 = _gpstDev;
    _gpstDev->ipu_ctrl[u32DevId]->inst_dec0_ctrl = _gpstDev->ipu_ctrl[u32DevId]->inst_dec0_ctrl & 0xffffff7f;
    piVar1->ipu_ctrl[u32DevId]->ipu_ctrl_end_task_trig = 1;
}

void Hal_Ipu_FinishEndTask(uint32_t u32DevId)
{
    _gpstDev->ipu_ctrl[u32DevId]->inst_dec0_irq_clr = _gpstDev->ipu_ctrl[u32DevId]->inst_dec0_irq_clr | 0x40;
}

void Hal_Ipu_UnmaskEndTaskIrq(uint32_t u32DevId)
{
    _gpstDev->ipu_ctrl[u32DevId]->inst_dec0_irq_mask = _gpstDev->ipu_ctrl[u32DevId]->inst_dec0_irq_mask & 0xffffffbf;
}

uint64_t Hal_Ipu_GetIpuDoneCycle(uint32_t u32DevId)
{
    uint64_t uVar1;

    *(unsigned int *)&uVar1 = _gpstDev->ipu_ctrl[u32DevId]->ipu_timer_lo_last;
    *(unsigned int *)((char *)&uVar1 + 4) = _gpstDev->ipu_ctrl[u32DevId]->ipu_timer_hi_last;
    return uVar1;
}

void Hal_Ipu_EnabePipoArb(int32_t u32DevId)
{
    _gpstDev->ipu_ctrl[u32DevId]->inst_dec0_pingpong_pass_en = _gpstDev->ipu_ctrl[u32DevId]->inst_dec0_pingpong_pass_en | 0x100000;
}
