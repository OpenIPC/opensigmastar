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

void Hal_Ipu_DmaParaInit(ipu_dev_param *pdev_param)
{
    int      dev_id             = pdev_param->dev_id;
    uint32_t burst_ost_num_mask = pdev_param->dma_param.burst_ost_num_mask;
    uint32_t burst_len_set_mask = pdev_param->dma_param.burst_len_set_mask;
    int32_t  s32OutStandingLoad;
    int32_t  s32OutStandingStore;
    int32_t  s32BurstLength;
    ipu_dev *pDev = _gpstDev;

    s32OutStandingLoad  = burst_ost_num_mask & 0x3f;
    s32OutStandingStore = burst_ost_num_mask & 0x1f;
    s32BurstLength      = burst_len_set_mask & 0x5;

    pDev->dma_para[dev_id]->mmu_en              = pdev_param->dma_param.mmu_en;
    pDev->dma_para[dev_id]->burst_ost_num_load  = s32OutStandingLoad;
    pDev->dma_para[dev_id]->burst_ost_num_store = s32OutStandingStore;
    pDev->dma_para[dev_id]->burst_len_set_load  = s32BurstLength;
    pDev->dma_para[dev_id]->burst_len_set_store = s32BurstLength;
}

int Hal_Ipu_DmaStatisticsEnable(ipu_dev_param *pdev_param, uint8_t enable)
{
    ipu_dev *          pDev = _gpstDev;
    int                core_index;
    IPU_WORK_MODE_TYPE g_eIPUWorkMode = pdev_param->work_mode;

    if (g_eIPUWorkMode == IPU_SINGLECORE_MODE)
    {
        core_index                                = pdev_param->dev_id;
        pDev->dma_ctrl[core_index]->count_enable = enable;
    }
    else if (g_eIPUWorkMode == IPU_MULTICORE_MODE)
    {
        pDev->dma_ctrl[0]->count_enable = enable;
    }

    return 0;
}

int Hal_Ipu_DmaStatisticsClear(ipu_dev_param *pdev_param)
{
    ipu_dev *          pDev = _gpstDev;
    int                core_index;
    IPU_WORK_MODE_TYPE g_eIPUWorkMode = pdev_param->work_mode;

    if (g_eIPUWorkMode == IPU_SINGLECORE_MODE)
    {
        core_index                               = pdev_param->dev_id;
        pDev->dma_ctrl[core_index]->count_clear = 1;
    }
    else if (g_eIPUWorkMode == IPU_MULTICORE_MODE)
    {
        pDev->dma_ctrl[0]->count_clear = 1;
    }

    return 0;
}

int Hal_Ipu_DmaGetMemStatisticsInBytes(ipu_dev_param *pdev_param, EN_DMA_STASTIC_TYPE_e dma_stastic_type, unsigned int (*access_inbytes_ptr)[3])
{
    ipu_dev *pDev       = _gpstDev;
    int      core_index = pdev_param->dev_id;

    if (dma_stastic_type == EN_DMA_STASTIC_TYPE_LOAD_E)
    {
        (*access_inbytes_ptr)[0] = pDev->dma_ctrl[core_index]->total_count_load_emi << 4;
        (*access_inbytes_ptr)[1] = pDev->dma_ctrl[core_index]->total_count_load_l2 << 4;
        (*access_inbytes_ptr)[2] = pDev->dma_ctrl[core_index]->total_count_load_l3 << 4;
    }
    else if (dma_stastic_type == EN_DMA_STASTIC_TYPE_STORE_E)
    {
        (*access_inbytes_ptr)[0] = pDev->dma_ctrl[core_index]->total_count_store_emi << 4;
        (*access_inbytes_ptr)[1] = pDev->dma_ctrl[core_index]->total_count_store_l2 << 4;
        (*access_inbytes_ptr)[2] = pDev->dma_ctrl[core_index]->total_count_store_l3 << 4;
    }
    else
    {
        (*access_inbytes_ptr)[0] = 0;
        (*access_inbytes_ptr)[1] = 0;
        (*access_inbytes_ptr)[2] = 0;
    }

    return 0;
}

int Hal_Ipu_L3DmaGetMemStatisticsInBytes(ipu_dev_param *pDevParam, EN_L3DMA_STASTIC_TYPE_e dma_stastic_type, unsigned int *access_inbytes_ptr)
{
    return 0;
}

void Hal_Ipu_DmaSetMmucfg(ipu_dev_param *pdev_param)
{
    int      dev_id = pdev_param->dev_id;
    ipu_dev *pDev   = _gpstDev;

    if (pdev_param->dma_param.mmu_en)
    {
        Hal_Ipu_CmodelSetMmuEmiAddr(pdev_param);
        pDev->mmu_ctrl[dev_id]->dma_mmu_emi_addr = (uint32_t)pdev_param->dma_param.mmu_cfg_addr;
        pDev->mmu_ctrl[dev_id]->dma_mmu_emi_len  = pdev_param->dma_param.mmu_cfg_size >> 4;
        pDev->mmu_ctrl[dev_id]->dma_mmu_trig     = 1;
    }
}
