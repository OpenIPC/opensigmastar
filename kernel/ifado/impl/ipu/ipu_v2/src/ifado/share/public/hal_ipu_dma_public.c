#include <linux/stddef.h>

#include "../../../../../../../interface/include/ipu/hal_ipu_common.h"
#include "../../../../../../../interface/include/ipu/hal_ipu_private.h"
#include "../../../../../../../interface/include/ipu/hal_ipu_public.h"

static void Hal_Ipu_DmaGetOutStandingAndBurst(int32_t *ps32OutStandingLoad, int32_t *ps32OutStandingStore, int32_t *ps32BurstLength)
{
    *ps32OutStandingLoad = 0x3f;
    *ps32OutStandingStore = 0x1f;
    *ps32BurstLength = 5;
}

void Hal_Ipu_DmaParaInit(ipu_dev_param *pdev_param)
{
    ipu_dev *pDev = _gpstDev;
    uint32_t dev_id = pdev_param->dev_id;
    uint8_t burst_len_set_mask = pdev_param->dma_param.burst_len_set_mask;
    int32_t s32OutStandingLoad = 0;
    int32_t s32OutStandingStore = 0;
    int32_t s32BurstLength = 0;

    Hal_Ipu_DmaGetOutStandingAndBurst(&s32OutStandingLoad, &s32OutStandingStore, &s32BurstLength);

    HAL_IPU_REG(pDev->dma_para[dev_id], mmu_en)->mmu_en = pdev_param->dma_param.mmu_en;
    HAL_IPU_REG(pDev->dma_para[dev_id], burst_len_set)->burst_len_set_load = s32BurstLength & burst_len_set_mask;
    HAL_IPU_REG(pDev->dma_para[dev_id], burst_len_set)->burst_len_set_pixel = s32BurstLength & burst_len_set_mask;
}

void Hal_Ipu_DmaSetMmucfg(ipu_dev_param *pdev_param)
{
    ipu_dev *pDev = _gpstDev;
    uint32_t dev_id;

    if (!pdev_param->dma_param.mmu_en)
        return;

    dev_id = pdev_param->dev_id;
    Hal_Ipu_CmodelSetMmuEmiAddr(pdev_param);
    HAL_IPU_REG(pDev->mmu_ctrl[dev_id], dma_mmu_emi_addr)->dma_mmu_emi_addr = pdev_param->dma_param.mmu_cfg_addr;
    HAL_IPU_REG(pDev->mmu_ctrl[dev_id], dma_mmu_emi_len)->dma_mmu_emi_len = pdev_param->dma_param.mmu_cfg_size >> 4;
    HAL_IPU_REG(pDev->mmu_ctrl[dev_id], dmammu_trig_stop)->dma_mmu_trig = 1;
}

void Hal_Ipu_MonitorBusClkInit(ipu_dev_param *pDevParam, uint32_t u32EnableClk)
{
    reg_ipu_global_ctrl *pCtrl = _gpstDev->ipu_global_ctrl[pDevParam->dev_id];

    if (u32EnableClk)
        HAL_IPU_REG(pCtrl, clk_en)->ipu_monitor_clk_en = 1;
    else
        HAL_IPU_REG(pCtrl, clk_en)->ipu_monitor_clk_en = 0;
}

int Hal_Ipu_DmaGetEmiStatisticsByMonitorBus(ipu_dev_param *pDevParam, uint32_t *u32EmiReadInBusWidth, uint32_t *u32EmiWriteInBusWidth)
{
    ipu_dev *pDev = _gpstDev;

    if (pDevParam->work_mode == IPU_SINGLECORE_MODE)
    {
        *u32EmiWriteInBusWidth = HAL_IPU_REG(pDev->ipu_debug, monitor_dbgbus0)->monitor_dbgbus0;
        *u32EmiReadInBusWidth = HAL_IPU_REG(pDev->ipu_debug, monitor_dbgbus3)->monitor_dbgbus3;
        HAL_IPU_REG(pDev->ipu_global_ctrl[pDevParam->dev_id], clk_en)->ipu_monitor_clk_en = 0;
    }

    return 0;
}
