#include <linux/stddef.h>

#include "../../../../../../../interface/include/ipu/hal_ipu_common.h"
#include "../../../../../../../interface/include/ipu/hal_ipu_public.h"

#define IPU_INT_IRQ_MASK 0xfffffff3
#define IPU_CLK_ALL      0xffffffbf

static ipu_dev _gstDev;
ipu_dev *_gpstDev = &_gstDev;

void Hal_Ipu_TimerInit(ipu_dev_param *pdev_param)
{
    uint32_t index = 0;

    if (pdev_param->work_mode != IPU_MULTICORE_MODE)
        index = pdev_param->dev_id;

    Hal_Ipu_TimerStart(index);
}

void Hal_Ipu_WorkModeInit(ipu_dev_param *pdev_param)
{
    if (pdev_param->work_mode == IPU_MULTICORE_MODE)
        pdev_param->dev_id = 0;

    Hal_Ipu_CtrlInit(pdev_param);
    Hal_Ipu_DmaParaInit(pdev_param);
    Hal_Ipu_DmaSetMmucfg(pdev_param);
    Hal_Ipu_SrWriteEnable(pdev_param->dev_id, pdev_param->work_mode);
}

void Hal_Ipu_Get_Br(uint32_t u32DevId, uint32_t u32Index, uint64_t *pu64Addr)
{
    *pu64Addr = Hal_Ipu_ReadReg32(&_gpstDev->sr[u32DevId]->sr32_rw[u32Index]);
}

static void _updateBr(ipu_dev_param *pdev_param, int offset, uint32_t u32Addr)
{
    uint32_t index = 0;

    if (pdev_param->work_mode != IPU_MULTICORE_MODE)
        index = pdev_param->dev_id;

    Hal_Ipu_WriteReg(&_gpstDev->sr[index]->sr32_rw[offset], u32Addr, HAL_IPU_REG_COPY, HAL_IPU_REG_32BIT);
}

void Hal_Ipu_SetIO(ipu_dev_param *pdev_param, uint32_t u32OfflineEntry, uint32_t u32VarBuf, uint32_t u32VarBufStack, IPU_Task_t *pstTask)
{
    uint32_t au32SRBits[32];
    uint32_t total;
    int cnt, i;

    _updateBr(pdev_param, 0, u32OfflineEntry);
    _updateBr(pdev_param, 1, u32VarBuf);
    _updateBr(pdev_param, 2, u32VarBufStack);

    total = pstTask->stInOutTensor.u32InputTensorCount;
    total += pstTask->stInOutTensor.u32OutputTensorCount;
    for (cnt = 0; cnt != total; cnt++)
        au32SRBits[cnt] = pstTask->stInOutTensor.astArrayTensors[cnt].u32PhyTensorAddr;

    for (i = 0; i != cnt; i++)
        _updateBr(pdev_param, i + 4, au32SRBits[i]);
}

void Hal_Ipu_MiuMonitorInit(unsigned long ulChipTopBase)
{
    volatile void *pReg = HAL_IPU_CHIPTOP(ulChipTopBase, 0x2a6280);

    Hal_Ipu_WriteReg(pReg, 0x100, HAL_IPU_REG_OR, HAL_IPU_REG_16BIT);
    Hal_Ipu_WriteReg(pReg, ~0x100, HAL_IPU_REG_AND, HAL_IPU_REG_16BIT);
}

static void Hal_Ipu_TurnOnInternalClk(uint32_t u32DevId)
{
    HAL_IPU_REG(_gpstDev->ipu_global_ctrl[u32DevId], clk_en)->clk_en = IPU_CLK_ALL;
}

static void Hal_Ipu_EnableDecode(uint32_t u32DevId)
{
    HAL_IPU_REG(_gpstDev->ipu_ctrl[u32DevId], inst_dec0_ctrl)->inst_dec0_en = 1;
}

static void Hal_Ipu_DisableDecode(uint32_t u32DevId)
{
    HAL_IPU_REG(_gpstDev->ipu_ctrl[u32DevId], inst_dec0_ctrl)->inst_dec0_en = 0;
}

void Hal_Ipu_DisableIpu(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;

    Hal_Ipu_DisableDecode(u32DevId);
    HAL_IPU_REG(pDev->ipu_ctrl[u32DevId], sw_reset)->sw_reset_used = 1;
    HAL_IPU_REG(pDev->ipu_ctrl[u32DevId], sw_reset)->sw_reset_used = 0;
}

void Hal_Ipu_MaskDlaIrq(uint32_t u32DevId, long unsigned int ulChipTopBase)
{
    Hal_Ipu_WriteReg(HAL_IPU_CHIPTOP(ulChipTopBase, 0x2a604c), 0xf, HAL_IPU_REG_COPY, HAL_IPU_REG_16BIT);
}

static void Hal_Ipu_ConfigIrq(uint32_t u32DevId, long unsigned int ulChipTopBase)
{
    ipu_dev *pDev = _gpstDev;

    Hal_Ipu_UnmaskIpuDoneIrq(u32DevId);
    Hal_Ipu_UnmaskEndTaskIrq(u32DevId);
    HAL_IPU_REG(pDev->ipu_global_ctrl[u32DevId], ipu_int_irq_mask)->ipu_int_irq_mask = IPU_INT_IRQ_MASK;
    Hal_Ipu_WriteReg(HAL_IPU_CHIPTOP(ulChipTopBase, 0x2a604c), 0x100e, HAL_IPU_REG_COPY, HAL_IPU_REG_16BIT);
}

void Hal_Ipu_ChipTopReleaseDla(long unsigned int ulChipTopBase)
{
    Hal_Ipu_WriteReg(HAL_IPU_CHIPTOP(ulChipTopBase, 0x203c7c), 0x100, HAL_IPU_REG_OR, HAL_IPU_REG_16BIT);
}

void Hal_Ipu_DisableIsoEn(long unsigned int ulChipTopBase)
{
    Hal_Ipu_WriteReg(HAL_IPU_CHIPTOP(ulChipTopBase, 0x203db0), 0, HAL_IPU_REG_COPY, HAL_IPU_REG_16BIT);
}

void Hal_Ipu_ChipTopPowerOn(long unsigned int ulChipTopBase)
{
    Hal_Ipu_WriteReg(HAL_IPU_CHIPTOP(ulChipTopBase, 0x2a605c), 0xf0, HAL_IPU_REG_AND, HAL_IPU_REG_16BIT);
    Hal_Ipu_WriteReg(HAL_IPU_CHIPTOP(ulChipTopBase, 0x207140), 0, HAL_IPU_REG_COPY, HAL_IPU_REG_16BIT);
    Hal_Ipu_WriteReg(HAL_IPU_CHIPTOP(ulChipTopBase, 0x2a6280), ~0x2, HAL_IPU_REG_AND, HAL_IPU_REG_16BIT);
}

void Hal_Ipu_PowerOnByCore(uint32_t u32DevId, long unsigned int ulChipTopBase)
{
    Hal_Ipu_TurnOnInternalClk(u32DevId);
    Hal_Ipu_EnableDecode(u32DevId);
    Hal_Ipu_ConfigIrq(u32DevId, ulChipTopBase);
}

void Hal_Ipu_ChipTopPowerOff(long unsigned int ulChipTopBase)
{
    Hal_Ipu_WriteReg(HAL_IPU_CHIPTOP(ulChipTopBase, 0x2a6280), 0x2, HAL_IPU_REG_OR, HAL_IPU_REG_16BIT);
    Hal_Ipu_WriteReg(HAL_IPU_CHIPTOP(ulChipTopBase, 0x207140), 0x101, HAL_IPU_REG_COPY, HAL_IPU_REG_16BIT);
}

void Hal_Ipu_PowerOffByCore(uint32_t u32DevId, long unsigned int ulChipTopBase, int DestroyDev)
{
    Hal_Ipu_MaskDlaIrq(u32DevId, ulChipTopBase);
}

void Hal_Ipu_TopClockOn(long unsigned int ulChipTopBase)
{
    Hal_Ipu_WriteReg(HAL_IPU_CHIPTOP(ulChipTopBase, 0x207140), 0, HAL_IPU_REG_COPY, HAL_IPU_REG_16BIT);
}

void Hal_Ipu_TopClockOff(long unsigned int ulChipTopBase)
{
    Hal_Ipu_WriteReg(HAL_IPU_CHIPTOP(ulChipTopBase, 0x207140), 0x101, HAL_IPU_REG_COPY, HAL_IPU_REG_16BIT);
}
