#include <linux/stddef.h>
#include "cam_os_wrapper.h"

#include "../../../../../../../interface/include/ipu/hal_ipu_common.h"
#include "../../../../../../../interface/include/ipu/hal_ipu_private.h"

#define IPU_REG_SPACE        0x18000000
#define IPU_REG_START        0x19000000
#define IPU_REG_SIZE         0x390000
#define IPU_REG_WINDOW       0x366000
#define IPU_REG_WINDOW_MASK  0x1fc
#define IPU_REG_WINDOW_SHIFT 9
#define IPU_REG_BANK         0x2a60b4

#define IPU_CTRL_OFFSET        0x1000000
#define IPU_SR_OFFSET          0x1010000
#define IPU_BIAS_MEM_OFFSET    0x1130000
#define IPU_L2MEM_OFFSET       0x1200000
#define IPU_DMA_CTRL_OFFSET    0x1300000
#define IPU_DMA_PARA_OFFSET    0x1310000
#define IPU_MMU_CTRL_OFFSET    0x1340000
#define IPU_GLOBAL_CTRL_OFFSET 0x1360000
#define IPU_LOG_OFFSET         0x1370000
#define IPU_DEBUG_OFFSET       0x1380000

#define IPU_L2MEM_SIZE    0x38000
#define IPU_BIAS_MEM_SIZE 0x2800

typedef void (*reg_write_fn)(volatile void *pReg, uint32_t u32Value, int s32Width);

static void *_gpChipTopBase;
static CamOsSpinlock_t _stRegLock;

static void _reg_copy_by_width(volatile void *pReg, uint32_t u32Value, int s32Width)
{
    switch (s32Width)
    {
        case HAL_IPU_REG_8BIT:
            *(volatile uint8_t *)pReg = u32Value;
            break;
        case HAL_IPU_REG_16BIT:
            *(volatile uint16_t *)pReg = u32Value;
            break;
        case HAL_IPU_REG_32BIT:
            *(volatile uint32_t *)pReg = u32Value;
            break;
    }
}

static void _reg_and_by_width(volatile void *pReg, uint32_t u32Value, int s32Width)
{
    switch (s32Width)
    {
        case HAL_IPU_REG_8BIT:
            *(volatile uint8_t *)pReg &= u32Value;
            break;
        case HAL_IPU_REG_16BIT:
            *(volatile uint16_t *)pReg &= u32Value;
            break;
        case HAL_IPU_REG_32BIT:
            *(volatile uint32_t *)pReg &= u32Value;
            break;
    }
}

static void _reg_or_by_width(volatile void *pReg, uint32_t u32Value, int s32Width)
{
    switch (s32Width)
    {
        case HAL_IPU_REG_8BIT:
            *(volatile uint8_t *)pReg |= u32Value;
            break;
        case HAL_IPU_REG_16BIT:
            *(volatile uint16_t *)pReg |= u32Value;
            break;
        case HAL_IPU_REG_32BIT:
            *(volatile uint32_t *)pReg |= u32Value;
            break;
    }
}

static const reg_write_fn _gafnRegWrite[] = {
    [HAL_IPU_REG_COPY] = _reg_copy_by_width,
    [HAL_IPU_REG_AND]  = _reg_and_by_width,
    [HAL_IPU_REG_OR]   = _reg_or_by_width,
};

void *Hal_Ipu_LockReg(volatile void *pReg)
{
    unsigned long ulAddr = (unsigned long)pReg;

    CamOsSpinLockIrqSave(&_stRegLock);

    if (ulAddr - IPU_REG_START < IPU_REG_SIZE)
    {
        *(volatile uint16_t *)(_gpChipTopBase + IPU_REG_BANK) = (ulAddr - IPU_REG_SPACE) >> IPU_REG_WINDOW_SHIFT;
        ulAddr = (unsigned long)_gpChipTopBase + IPU_REG_WINDOW + (ulAddr & IPU_REG_WINDOW_MASK);
    }

    return (void *)ulAddr;
}

void Hal_Ipu_UnlockReg(void)
{
    CamOsSpinUnlockIrqRestore(&_stRegLock);
}

void Hal_Ipu_WriteReg(volatile void *pReg, uint32_t u32Value, int s32Op, int s32Width)
{
    _gafnRegWrite[s32Op](Hal_Ipu_LockReg(pReg), u32Value, s32Width);
    Hal_Ipu_UnlockReg();
}

static void _Hal_Ipu_ClearSram(volatile void *dst, unsigned int count)
{
    volatile void *end = dst + count;

    do
    {
        Hal_Ipu_WriteReg(dst, 0, HAL_IPU_REG_COPY, HAL_IPU_REG_32BIT);
        dst += 4;
    } while (end - dst > 3);

    for (; dst != end; dst++)
        Hal_Ipu_WriteReg(dst, 0, HAL_IPU_REG_COPY, HAL_IPU_REG_8BIT);
}

uint32_t Hal_Ipu_ReadReg32(volatile void *pReg)
{
    uint32_t u32Value = *(volatile uint32_t *)Hal_Ipu_LockReg(pReg);

    Hal_Ipu_UnlockReg();
    return u32Value;
}

void Hal_Ipu_DevInit(void *pIpuBase, void *pChipTopBase)
{
    ipu_dev *pDev = _gpstDev;

    pDev->ipu_global_ctrl[0] = pIpuBase + IPU_GLOBAL_CTRL_OFFSET;
    pDev->ipu_ctrl[0] = pIpuBase + IPU_CTRL_OFFSET;
    pDev->ipu_log[0] = pIpuBase + IPU_LOG_OFFSET;
    pDev->sr[0] = pIpuBase + IPU_SR_OFFSET;
    pDev->reg_l2mem_ctrl[0] = pIpuBase + IPU_L2MEM_OFFSET;
    pDev->dma_ctrl[0] = pIpuBase + IPU_DMA_CTRL_OFFSET;
    pDev->reg_bias_mem[0] = pIpuBase + IPU_BIAS_MEM_OFFSET;
    pDev->dma_para[0] = pIpuBase + IPU_DMA_PARA_OFFSET;
    pDev->mmu_ctrl[0] = pIpuBase + IPU_MMU_CTRL_OFFSET;
    pDev->ipu_debug = pIpuBase + IPU_DEBUG_OFFSET;
    _gpChipTopBase = pChipTopBase;
    CamOsSpinInit(&_stRegLock);
}

void Hal_Ipu_DevDeinit(void)
{
    CamOsSpinDeinit(&_stRegLock);
}

void Hal_Ipu_ClearL2Mem(uint32_t u32DevId)
{
    _Hal_Ipu_ClearSram(_gpstDev->reg_l2mem_ctrl[u32DevId], IPU_L2MEM_SIZE);
}

void Hal_Ipu_ClearBiasMem(uint32_t u32DevId)
{
    _Hal_Ipu_ClearSram(_gpstDev->reg_bias_mem[u32DevId], IPU_BIAS_MEM_SIZE);
}

void Hal_Ipu_ScalingFreq(void *pChipTopBase, IPU_FreqTable_t *pFreqTable)
{
    Hal_Ipu_WriteReg(HAL_IPU_CHIPTOP(pChipTopBase, 0x206a48), 0x88, HAL_IPU_REG_COPY, HAL_IPU_REG_8BIT);
    *(volatile uint8_t *)HAL_IPU_CHIPTOP(pChipTopBase, 0x206a49) = pFreqTable->outDiv;
    *(volatile uint8_t *)HAL_IPU_CHIPTOP(pChipTopBase, 0x206a64) = pFreqTable->postDiv;
    Hal_Ipu_WriteReg(HAL_IPU_CHIPTOP(pChipTopBase, 0x206b84), pFreqTable->high, HAL_IPU_REG_COPY, HAL_IPU_REG_8BIT);
    Hal_Ipu_WriteReg(HAL_IPU_CHIPTOP(pChipTopBase, 0x206b81), pFreqTable->mid, HAL_IPU_REG_COPY, HAL_IPU_REG_8BIT);
    Hal_Ipu_WriteReg(HAL_IPU_CHIPTOP(pChipTopBase, 0x206b80), pFreqTable->low, HAL_IPU_REG_COPY, HAL_IPU_REG_8BIT);
    Hal_Ipu_WriteReg(HAL_IPU_CHIPTOP(pChipTopBase, 0x206b88), 1, HAL_IPU_REG_COPY, HAL_IPU_REG_8BIT);
}

void Hal_Ipu_PowerOnPll(void *pChipTopBase)
{
    Hal_Ipu_WriteReg(HAL_IPU_CHIPTOP(pChipTopBase, 0x206a45), 0, HAL_IPU_REG_COPY, HAL_IPU_REG_8BIT);
}

void Hal_Ipu_PowerOffPll(void *pChipTopBase)
{
    Hal_Ipu_WriteReg(HAL_IPU_CHIPTOP(pChipTopBase, 0x206a45), 1, HAL_IPU_REG_COPY, HAL_IPU_REG_8BIT);
}

void Hal_Ipu_GetDefaultFreqByChip(uint32_t u32ChipId, uint32_t *pu32FreqMhz, uint32_t *pu32MaxFreqMhz)
{
    *pu32FreqMhz = 600;
    *pu32MaxFreqMhz = 800;
}
