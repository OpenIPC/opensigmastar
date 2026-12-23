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
#include "../../../../../../../interface/include/ipu/ipu_datatype_internal.h"
#include "../../../../../../../interface/include/ipu/ipu_common_datatype.h"
#include "../../../../../../../interface/include/ipu/hal_ipu_public.h"

#define CHIPTOP_REG16(base, offset) (*(volatile uint16_t *)((base) + (offset)))

void Hal_Ipu_PowerOn(uint32_t u32DevId);

static ipu_dev _gstDev;
ipu_dev *_gpstDev = &_gstDev;

void Hal_Ipu_GetDevInstance(ipu_dev **ppstDev)
{
    *ppstDev = _gpstDev;
}

void Hal_Ipu_TimerInit(ipu_dev_param *pdev_param)
{
    int index = 0;

    if (pdev_param->work_mode != IPU_MULTICORE_MODE)
    {
        index = pdev_param->dev_id;
    }

    Hal_Ipu_TimerStart(index);
}

static inline void _Hal_Ipu_DmaStatisticsInit(ipu_dev_param *pdev_param)
{
    Hal_Ipu_DmaStatisticsEnable(pdev_param, 1);
    Hal_Ipu_DmaStatisticsClear(pdev_param);
}

void Hal_Ipu_WorkModeInit(ipu_dev_param *pdev_param)
{
    if (pdev_param->work_mode == IPU_MULTICORE_MODE)
    {
        pdev_param->dev_id = 0;
    }

    Hal_Ipu_CoreCtrlInit(pdev_param);
    Hal_Ipu_CtrlInit(pdev_param);
    Hal_Ipu_DmaParaInit(pdev_param);
    Hal_Ipu_DmaSetMmucfg(pdev_param);
    Hal_Ipu_SrWriteEnable(pdev_param->dev_id, pdev_param->work_mode);
    _Hal_Ipu_DmaStatisticsInit(pdev_param);
}

void Hal_Ipu_Get_Br(uint32_t u32DevId, uint32_t u32Index, uint32_t *pu32Addr)
{
    ipu_dev *pDev = _gpstDev;

    *pu32Addr = pDev->sr[u32DevId]->br32_ro[u32Index] << 4;
}

static void _updateBr(ipu_dev_param *pdev_param, int offset, uint32_t u32Addr)
{
    int      index = 0;
    ipu_dev *pDev  = _gpstDev;

    if (pdev_param->work_mode != IPU_MULTICORE_MODE)
    {
        index = pdev_param->dev_id;
    }

    pDev->sr[index]->br32_ro[offset] = u32Addr;
}

void Hal_Ipu_SetIO(ipu_dev_param *pdev_param, uint32_t u32OfflineEntry, uint32_t u32VarBuf, uint32_t u32VarBufStack, IPU_Task_t *pstTask)
{
    uint32_t cnt, i, total;
    uint32_t au32SRBits[64];

    _updateBr(pdev_param, 0, u32OfflineEntry);
    _updateBr(pdev_param, 1, u32VarBuf);
    _updateBr(pdev_param, 2, u32VarBufStack);

    total = pstTask->stInOutTensor.u32InputTensorCount;
    total += pstTask->stInOutTensor.u32OutputTensorCount;
    for (cnt = 0; cnt != total; cnt++)
    {
        au32SRBits[cnt] = pstTask->stInOutTensor.astArrayTensors[cnt].u32PhyTensorAddr;
    }

    for (i = 0; i != cnt; i++)
    {
        _updateBr(pdev_param, i + 4, au32SRBits[i]);
    }
}

void Hal_Ipu_ConfigL3DmaTcmParam(uint32_t u32DevId, L3DmaTcmParam_t *pstTcmParam)
{
}

void Hal_Ipu_PowerOn(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;

    pDev->ipu_global_ctrl[u32DevId]->ipu_core_clk_en       = 1;
    pDev->ipu_global_ctrl[u32DevId]->ipu_mmu_clk_en        = 1;
    pDev->ipu_global_ctrl[u32DevId]->ipu_dma_clk_en        = 1;
    pDev->ipu_global_ctrl[u32DevId]->ipu_l2mem_clk_en      = 1;
    pDev->ipu_global_ctrl[u32DevId]->ipu_peri_log_clk_en   = 1;
    pDev->ipu_global_ctrl[u32DevId]->ipu_peri_debug_clk_en = 1;
    pDev->ipu_global_ctrl[u32DevId]->ipu_monitor_clk_en    = 1;
}

void Hal_Ipu_ChipTopReleaseDla(long unsigned int ulChipTopBase)
{
    CHIPTOP_REG16(ulChipTopBase, 0x203c7c) |= 0x100;
}

void Hal_Ipu_DisableIsoEn(long unsigned int ulChipTopBase)
{
    CHIPTOP_REG16(ulChipTopBase, 0x203db0) = 0;
}

void Hal_Ipu_ChipTopPowerOn(long unsigned int ulChipTopBase)
{
    CHIPTOP_REG16(ulChipTopBase, 0x2a605c) &= 0xf0;
    CHIPTOP_REG16(ulChipTopBase, 0x207140) = 0;
    CHIPTOP_REG16(ulChipTopBase, 0x2a6280) &= ~0x2;
}

void Hal_Ipu_MaskDlaIrq(uint32_t u32DevId, long unsigned int ulChipTopBase)
{
    CHIPTOP_REG16(ulChipTopBase, 0x2a604c) = 0xf;
}

static inline void Hal_Ipu_ConfigIrq(uint32_t u32DevId, long unsigned int ulChipTopBase)
{
    ipu_dev *pDev = _gpstDev;

    pDev->ipu_global_ctrl[u32DevId]->ipu_int_irq_mask = 0xfffffff3;
    CHIPTOP_REG16(ulChipTopBase, 0x2a604c)            = 0x100e;
}

void Hal_Ipu_PowerOnByCore(uint32_t u32DevId, long unsigned int ulChipTopBase)
{
    Hal_Ipu_PowerOn(u32DevId);
    Hal_Ipu_UnmaskIpuDoneIrq(u32DevId);
    Hal_Ipu_ConfigIrq(u32DevId, ulChipTopBase);
}

void Hal_Ipu_ChipTopPowerOff(long unsigned int ulChipTopBase)
{
    CHIPTOP_REG16(ulChipTopBase, 0x2a6280) |= 0x2;
    CHIPTOP_REG16(ulChipTopBase, 0x207140) = 0x101;
}

void Hal_Ipu_TopClockOn(long unsigned int ulChipTopBase)
{
    CHIPTOP_REG16(ulChipTopBase, 0x207140) = 0;
}

void Hal_Ipu_TopClockOff(long unsigned int ulChipTopBase)
{
    CHIPTOP_REG16(ulChipTopBase, 0x207140) = 0x101;
}
