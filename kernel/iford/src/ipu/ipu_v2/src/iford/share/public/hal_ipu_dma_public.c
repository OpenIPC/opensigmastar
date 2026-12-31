#include <linux/stddef.h>

#include "../../../../../include/hal_ipu_common.h"
#include "../../../../../include/hal_ipu_private.h"
#include "../../../../../include/hal_ipu_public.h"

static void Hal_Ipu_DmaGetOutStandingAndBurst(int32_t *ps32OutStandingLoad, int32_t *ps32OutStandingStore, int32_t *ps32BurstLength)
{
    *ps32OutStandingLoad = 0x3f;
    *ps32OutStandingStore = 0x1f;
    *ps32BurstLength = 5;
}

void Hal_Ipu_DmaParaInit(ipu_dev_param *pdev_param)
{
    ipu_dev *piVar1;
    unsigned int uVar2;
    unsigned int uVar3;
    uint32_t uVar4;
    int32_t s32OutStandingLoad;
    int32_t s32OutStandingStore;
    int32_t s32BurstLength;

    piVar1 = _gpstDev;
    uVar4 = pdev_param->dev_id;
    s32OutStandingLoad = 0;
    s32OutStandingStore = 0;
    s32BurstLength = 0;
    uVar2 = pdev_param->dma_param.burst_ost_num_mask;
    uVar3 = pdev_param->dma_param.burst_len_set_mask;
    Hal_Ipu_DmaGetOutStandingAndBurst(&s32OutStandingLoad,&s32OutStandingStore,&s32BurstLength);
    piVar1->dma_para[uVar4]->mmu_en = (__typeof__(((struct _reg_ipu_dma_para_ *)0)->mmu_en))pdev_param->dma_param.mmu_en;
    uVar2 = uVar2 & 0xff;
    piVar1->dma_para[uVar4]->ost_set = (piVar1->dma_para[uVar4]->ost_set & 0xffffffc0) | (s32OutStandingLoad & uVar2 & 0x3f);
    if (s32OutStandingStore < 0x20)
        uVar2 = uVar2 & s32OutStandingStore;
    if (s32OutStandingStore < 0x20)
    {
        uVar2 = uVar2 & 0x3f;
    }
    else
        uVar2 = 0x1f;
    piVar1->dma_para[uVar4]->ost_set = (piVar1->dma_para[uVar4]->ost_set & 0xffffc0ff) | uVar2 << 8;
    uVar2 = s32BurstLength & uVar3 & 7;
    piVar1->dma_para[uVar4]->burst_len_set = (piVar1->dma_para[uVar4]->burst_len_set & 0xfffffff8) | uVar2;
    piVar1->dma_para[uVar4]->burst_len_set = (piVar1->dma_para[uVar4]->burst_len_set & 0xfffff8ff) | uVar2 << 8;
    return;
}

int Hal_Ipu_DmaStatisticsEnable(ipu_dev_param *pdev_param)
{
    if (pdev_param->work_mode == IPU_SINGLECORE_MODE)
    {
        _gpstDev->ipu_global_ctrl[pdev_param->dev_id]->sw_reset = _gpstDev->ipu_global_ctrl[pdev_param->dev_id]->sw_reset & 0xffffffbf;
    }
    else if (pdev_param->work_mode == IPU_MULTICORE_MODE)
        _gpstDev->ipu_global_ctrl[0]->sw_reset = _gpstDev->ipu_global_ctrl[0]->sw_reset & 0xffffffbf;
    return 0;
}

int Hal_Ipu_DmaStatisticsReset(ipu_dev_param *pdev_param)
{
    reg_ipu_global_ctrl *prVar1;

    if (pdev_param->work_mode == IPU_SINGLECORE_MODE)
    {
        prVar1 = _gpstDev->ipu_global_ctrl[pdev_param->dev_id];
    }
    else
    {
        if (pdev_param->work_mode != IPU_MULTICORE_MODE)
            return 0;
        prVar1 = _gpstDev->ipu_global_ctrl[0];
    }
    prVar1->sw_reset = prVar1->sw_reset | 0x40;
    return 0;
}

int Hal_Ipu_DmaGetMemStatisticsInBytes(ipu_dev_param *pdev_param, EN_DMA_STASTIC_TYPE_e dma_stastic_type, unsigned int (*access_inbytes_ptr)[3])
{
    return 0;
}

int Hal_Ipu_L3DmaGetMemStatisticsInBytes(ipu_dev_param *pDevParam, EN_L3DMA_STASTIC_TYPE_e dma_stastic_type, unsigned int *access_inbytes_ptr)
{
    return Hal_Ipu_DmaGetMemStatisticsInBytes(pDevParam, dma_stastic_type, (unsigned int (*)[3])access_inbytes_ptr);
}


void Hal_Ipu_DmaSetMmucfg(ipu_dev_param *pdev_param)
{
    ipu_dev *piVar1;
    uint32_t uVar2;

    piVar1 = _gpstDev;
    if (pdev_param->dma_param.mmu_en != 0)
    {
        uVar2 = pdev_param->dev_id;
        Hal_Ipu_CmodelSetMmuEmiAddr(pdev_param);
        piVar1->mmu_ctrl[uVar2]->dma_mmu_emi_addr = *(__typeof__(((struct _reg_ipu_mmu_ctrl_ *)0)->dma_mmu_emi_addr) *)&pdev_param->dma_param.mmu_cfg_addr;
        piVar1->mmu_ctrl[uVar2]->dma_mmu_emi_len = pdev_param->dma_param.mmu_cfg_size >> 4;
        piVar1->mmu_ctrl[uVar2]->dmammu_trig_stop = piVar1->mmu_ctrl[uVar2]->dmammu_trig_stop | 1;
    }
}

void Hal_Ipu_MonitorBusClkInit(ipu_dev_param *pDevParam, uint32_t u32EnableClk)
{
    unsigned int uVar1;

    uVar1 = _gpstDev->ipu_global_ctrl[pDevParam->dev_id]->clk_en;
    if (u32EnableClk == 0)
    {
        uVar1 = uVar1 & 0xffffffbf;
    }
    else
        uVar1 = uVar1 | 0x40;
    _gpstDev->ipu_global_ctrl[pDevParam->dev_id]->clk_en = uVar1;
}

int Hal_Ipu_DmaGetEmiStatisticsByMonitorBus(ipu_dev_param *pDevParam, uint32_t *u32EmiReadInBusWidth, uint32_t *u32EmiWriteInBusWidth)
{
    ipu_dev *piVar1;
    reg_ipu_global_ctrl *prVar2;

    piVar1 = _gpstDev;
    if (pDevParam->work_mode == IPU_SINGLECORE_MODE)
    {
        *u32EmiWriteInBusWidth = (uint32_t)_gpstDev->ipu_debug->monitor_dbgbus1;
        *u32EmiReadInBusWidth = (uint32_t)piVar1->ipu_debug->monitor_dbgbus6;
        prVar2 = piVar1->ipu_global_ctrl[pDevParam->dev_id];
        prVar2->clk_en = prVar2->clk_en & 0xffffffbf;
    }
    return 0;
}
