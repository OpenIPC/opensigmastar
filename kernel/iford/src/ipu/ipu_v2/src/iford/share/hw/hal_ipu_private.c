#include <linux/stddef.h>
#include "cam_os_wrapper.h"

#include "../../../../../include/hal_ipu_common.h"
#include "../../../../../include/hal_ipu_private.h"

static void _Hal_Ipu_MemsetSram(volatile void *dst, unsigned int count);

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

void Hal_Ipu_DevInit(void *pIpuBase)
{
    ipu_dev *piVar1;

    piVar1 = _gpstDev;
    _gpstDev->ipu_global_ctrl[0] = (reg_ipu_global_ctrl *)((int)pIpuBase + 0x1360000);
    piVar1->ipu_log[0] = (reg_ipu_log *)((int)pIpuBase + 0x1370000);
    piVar1->reg_vr_entry[0] = (void *)((int)pIpuBase + 0x1100000);
    piVar1->reg_mr_entry[0] = (void *)((int)pIpuBase + 0x1023000);
    piVar1->reg_l2mem_ctrl[0] = (void *)((int)pIpuBase + 0x1200000);
    piVar1->ipu_ctrl[0] = (reg_ipu_ctrl *)((int)pIpuBase + 0x1000000);
    piVar1->reg_bias_mem[0] = (void *)((int)pIpuBase + 0x1130000);
    piVar1->table0_raw[0] = (u32 *)0x1020000;
    piVar1->table0_den[0] = (u32 *)0x1020800;
    piVar1->table1_raw[0] = (u32 *)0x1021000;
    piVar1->table1_den[0] = (u32 *)0x1021800;
    piVar1->sr[0] = (reg_ipu_sr_region *)((int)pIpuBase + 0x1010000);
    piVar1->table0_param[0] = (reg_ipu_lut_ctrl *)0x1022000;
    piVar1->dma_ctrl[0] = (reg_ipu_dma_ctrl *)((int)pIpuBase + 0x1300000);
    piVar1->table1_param[0] = (reg_ipu_lut_ctrl *)0x1022800;
    piVar1->dma_para[0] = (reg_ipu_dma_para *)((int)pIpuBase + 0x1310000);
    piVar1->mmu_ctrl[0] = (reg_ipu_mmu_ctrl *)((int)pIpuBase + 0x1340000);
    piVar1->ipu_debug = (reg_ipu_debug *)((int)pIpuBase + 0x1380000);
}

void Hal_Ipu_ClearL2Mem(uint32_t u32DevId)
{
    _Hal_Ipu_MemsetSram(_gpstDev->reg_l2mem_ctrl[u32DevId],0x38000);
}

void Hal_Ipu_ClearBiasMem(uint32_t u32DevId)
{
    _Hal_Ipu_MemsetSram(_gpstDev->reg_bias_mem[u32DevId],0x2800);
}

void Hal_Ipu_ScalingFreq(void *pChipTopBase, IPU_FreqTable_t *pFreqTable)
{
    *(volatile u8 *)((int)pChipTopBase + 0x223624) = 0;
    *(volatile u8 *)((int)pChipTopBase + 0x206005) = 0;
    *(volatile u8 *)((int)pChipTopBase + 0x206a48) = 0x88;
    *(volatile u8 *)((int)pChipTopBase + 0x206a49) = pFreqTable->outDiv;
    *(volatile u8 *)((int)pChipTopBase + 0x206a60) = pFreqTable->postDiv;
    *(volatile u8 *)((int)pChipTopBase + 0x206b84) = pFreqTable->high;
    *(volatile u8 *)((int)pChipTopBase + 0x206b81) = pFreqTable->mid;
    *(volatile u8 *)((int)pChipTopBase + 0x206b80) = pFreqTable->low;
    *(volatile u16 *)((int)pChipTopBase + 0x206b88) = 1;
    *(volatile u16 *)((int)pChipTopBase + 0x206a50) = 0;
}

void Hal_Ipu_ChipTopPowerOnPrivate(long unsigned int ulChipTopBase)
{
    *(volatile u8 *)(ulChipTopBase + 0x2a605c) = *(volatile u8 *)(ulChipTopBase + 0x2a605c) & 0xf0;
}

void Hal_Ipu_PowerOnPll(void *pChipTopBase)
{
    *(volatile u16 *)((int)pChipTopBase + 0x206a44) = 0x80;
}

void Hal_Ipu_PowerOffPll(void *pChipTopBase)
{
    *(volatile u8 *)((int)pChipTopBase + 0x206a45) = 1;
}

static void _Hal_Ipu_MemsetSram(volatile void *dst, unsigned int count)
{
    volatile u8 *puVar1;
    volatile u8 *puVar2;
    volatile u32 *puVar3;
    volatile u32 *puVar4;

    puVar3 = dst;
    do
    {
        puVar4 = puVar3 + 1;
        *puVar3 = 0;
        puVar3 = puVar4;
    } while (3 < (int)dst + (count - (int)puVar4));
    puVar1 = (volatile u8 *)((int)dst + ((count - 4) & 0xfffffffc) + 4);
    puVar2 = puVar1 + (count & 3);
    for (; puVar2 != puVar1; puVar1 = puVar1 + 1)
        *puVar1 = 0;
}

