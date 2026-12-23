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

#define IPU_CORE_NUM 1

#define IPU_CCTRL_OFFSET       0x1000000
#define IPU_CTRL_OFFSET        0x1004000
#define IPU_SR_OFFSET          0x1010000
#define IPU_TABLE0_RAW_OFFSET  0x1020000
#define IPU_TABLE0_DEN_OFFSET  0x1020800
#define IPU_TABLE1_RAW_OFFSET  0x1021000
#define IPU_TABLE1_DEN_OFFSET  0x1021800
#define IPU_TABLE0_PARA_OFFSET 0x1022000
#define IPU_TABLE1_PARA_OFFSET 0x1023000
#define IPU_VR_OFFSET          0x1100000
#define IPU_MR_OFFSET          0x1101100
#define IPU_BIAS_MEM_OFFSET    0x1130000
#define IPU_L2MEM_OFFSET       0x1200000
#define IPU_DMA_CTRL_OFFSET    0x1300000
#define IPU_DMA_PARA_OFFSET    0x1310000
#define IPU_MMU_CTRL_OFFSET    0x1340000
#define IPU_GLOBAL_CTRL_OFFSET 0x1360000
#define IPU_LOG_OFFSET         0x1370000

#define IPU_L2MEM_SIZE    0x38000
#define IPU_BIAS_MEM_SIZE 0x2800

#define CHIPTOP_REG8(base, offset) (*(volatile uint8_t *)((unsigned long)(base) + (offset)))

void Hal_Ipu_DevInit(void *pIpuBase)
{
    int      i;
    ipu_dev *pDev = _gpstDev;

    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        pDev->ipu_ctrl[i]        = (reg_ipu_ctrl *)(pIpuBase + IPU_CTRL_OFFSET);
        pDev->ipu_core_ctrl[i]   = (reg_ipu_cctrl *)(pIpuBase + IPU_CCTRL_OFFSET);
        pDev->sr[i]              = (reg_ipu_sr_region *)(pIpuBase + IPU_SR_OFFSET);
        pDev->dma_ctrl[i]        = (reg_ipu_dma_ctrl *)(pIpuBase + IPU_DMA_CTRL_OFFSET);
        pDev->dma_para[i]        = (reg_ipu_dma_para *)(pIpuBase + IPU_DMA_PARA_OFFSET);
        pDev->mmu_ctrl[i]        = (reg_ipu_mmu_ctrl *)(pIpuBase + IPU_MMU_CTRL_OFFSET);
        pDev->reg_vr_entry[i]    = pIpuBase + IPU_VR_OFFSET;
        pDev->reg_mr_entry[i]    = pIpuBase + IPU_MR_OFFSET;
        pDev->reg_l2mem_ctrl[i]  = pIpuBase + IPU_L2MEM_OFFSET;
        pDev->table0_raw[i]      = (unsigned int *)IPU_TABLE0_RAW_OFFSET;
        pDev->table0_den[i]      = (unsigned int *)IPU_TABLE0_DEN_OFFSET;
        pDev->table1_raw[i]      = (unsigned int *)IPU_TABLE1_RAW_OFFSET;
        pDev->table1_den[i]      = (unsigned int *)IPU_TABLE1_DEN_OFFSET;
        pDev->table0_param[i]    = (reg_ipu_lut_ctrl *)IPU_TABLE0_PARA_OFFSET;
        pDev->table1_param[i]    = (reg_ipu_lut_ctrl *)IPU_TABLE1_PARA_OFFSET;
        pDev->ipu_global_ctrl[i] = (reg_ipu_global_ctrl *)(pIpuBase + IPU_GLOBAL_CTRL_OFFSET);
        pDev->ipu_log[i]         = (reg_ipu_log *)(pIpuBase + IPU_LOG_OFFSET);
        pDev->reg_bias_mem[i]    = pIpuBase + IPU_BIAS_MEM_OFFSET;
    }
}

void Hal_Ipu_ScalingFreq(void *pChipTopBase, IPU_FreqTable_t *pFreqTable)
{
    CHIPTOP_REG8(pChipTopBase, 0x206a48) = 0x88;
    CHIPTOP_REG8(pChipTopBase, 0x206a49) = 0x00;
    CHIPTOP_REG8(pChipTopBase, 0x206b84) = pFreqTable->high;
    CHIPTOP_REG8(pChipTopBase, 0x206b81) = pFreqTable->mid;
    CHIPTOP_REG8(pChipTopBase, 0x206b80) = pFreqTable->low;
    CHIPTOP_REG8(pChipTopBase, 0x206b88) = 0x01;
}

void Hal_Ipu_ChipTopPowerOnPrivate(long unsigned int ulChipTopBase)
{
    CHIPTOP_REG8(ulChipTopBase, 0x2a605c) &= 0xf0;
}

void Hal_Ipu_PowerOnPll(void *pChipTopBase)
{
    CHIPTOP_REG8(pChipTopBase, 0x206a45) = 0x00;
}

static inline void _Hal_Ipu_MemsetSram(volatile void *dst, int c, unsigned int count)
{
    unsigned int u32Val = (c & 0xff) | ((c & 0xff) << 8) | ((c & 0xff) << 16) | ((c & 0xff) << 24);

    while (count)
    {
        *(volatile unsigned int *)dst = u32Val;
        dst += 4;
        count -= 4;
    }
}

void Hal_Ipu_ClearL2Mem(uint32_t u32DevId)
{
    _Hal_Ipu_MemsetSram(_gpstDev->reg_l2mem_ctrl[u32DevId], 0, IPU_L2MEM_SIZE);
}

void Hal_Ipu_ClearBiasMem(uint32_t u32DevId)
{
    _Hal_Ipu_MemsetSram(_gpstDev->reg_bias_mem[u32DevId], 0, IPU_BIAS_MEM_SIZE);
}
