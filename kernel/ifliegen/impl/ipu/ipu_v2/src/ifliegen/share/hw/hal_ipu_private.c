#include "mi_module_define.h"
#include "ipu_common_datatype.h"
#include "hal_ipu_private.h"
#include "hal_ipu_public.h"
#include "reg_ipu_cctrl.h"
#include "reg_ipu_ctrl.h"
#include "reg_ipu_dma_para.h"
#include "reg_ipu_global_ctrl.h"
#include "reg_ipu_log.h"
#include "reg_ipu_mmu_ctrl.h"
#include "reg_ipu_sr.h"
#include "ipu_macros.h"

#define IPU_CMDQ_IF(pHandle) ((MHAL_CMDQ_CmdqInterface_t *)(pHandle))

#define IPU_CHIPTOP_REG8(base, offset)  (*(volatile uint8_t *)((ulong)(base) + (offset)))
#define IPU_CHIPTOP_REG16(base, offset) (*(volatile uint16_t *)((ulong)(base) + (offset)))

#define IPU_RING_CPU_BANK  0x2A6400
#define IPU_RING_CMDQ_BANK 0x153200
#define IPU_RING_REG(reg)  IPU_CHIPTOP_REG16(_gpstDev->pChiptopBase, IPU_RING_CPU_BANK + ((reg) << 2))
#define IPU_RING_CMDQ(reg) (IPU_RING_CMDQ_BANK + ((reg) << 1))

#define RING_CMDQ_POLL(pHandle, reg, value, mask)  IPU_CMDQ_IF(pHandle)->MHAL_CMDQ_CmdqPollRegBits(pHandle, IPU_RING_CMDQ(reg), value, mask, 1)
#define RING_CMDQ_WRITE(pHandle, reg, value, mask) IPU_CMDQ_IF(pHandle)->MHAL_CMDQ_WriteRegCmdqMask(pHandle, IPU_RING_CMDQ(reg), value, mask)

#define REG_RING_CLK_FORCE    0x00
#define REG_RING_END_TASK     0x01
#define REG_RING_FIRST_FRAME  0x0C
#define REG_RING_SELF_CFG     0x0D
#define REG_RING_SELF_FRAME   0x0E
#define REG_RING_SELF_TRIG    0x0F
#define REG_RING_RX0          0x10
#define REG_RING_RX1          0x40
#define REG_RING_TX0          0x70
#define REG_RING_SKIP_RX      0x1B
#define REG_RING_SKIP_IPU     0x1C
#define REG_RING_WAIT_RX      0x1F
#define REG_RING_WAIT_IPU     0x20
#define REG_RING_OVERFLOW_IPU 0x29
#define REG_RING_OVERFLOW_RX  0x2A
#define REG_RING_RX_IRQ_CLR   0x2C
#define REG_RING_RX_IRQ_MASK  0x2D
#define REG_RING_RX_IRQ_STS   0x2E
#define REG_RING_TX_IRQ_MASK  0x78
#define RING_RX1_OFFSET       (REG_RING_RX1 - REG_RING_RX0)

#define RING_CFG         0
#define RING_FRAME       1
#define RING_START_L     2
#define RING_LINE_SIZE   3
#define RING_SIZE_L      4
#define RING_LINE_NUM    5
#define RING_BP_L        6
#define RING_BP_H        7
#define RING_RX_TRIG     8
#define RING_TX_TRIG     6

#define RING_IRQ_WAIT_FRAME 0x0004
#define RING_IRQ_SKIP_FRAME 0x0008
#define RING_IRQ_OVERFLOW   0x4000

#define RING_PIPE_MASK   0x7
#define RING_FRAME_MASK  0xFFF8
#define RING_FRAME_SHIFT 3

#define RING_END_TIMEOUT_US 10000

int Hal_Get_IpuRegMethod(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;

    return pDev->access_reg_method[u32DevId];
}

void Hal_Setup_IpuRegMethod(uint32_t u32DevId, e_AccessRegMethod method)
{
    ipu_dev *pDev = _gpstDev;

    pDev->access_reg_method[u32DevId] = method;
}

void Hal_Ipu_DevInit(void *pIpuBase, void *pChiptopBase)
{
    int      i;
    ipu_dev *pDev = _gpstDev;

    pDev->ipu_global_ctrl[0] = (void *)((ulong)pIpuBase + 0x1360000);
    pDev->ipu_ctrl[0] = (void *)((ulong)pIpuBase + 0x1004000);
    pDev->ipu_core_ctrl[0] = (void *)((ulong)pIpuBase + 0x1000000);
    pDev->sr[0] = (void *)((ulong)pIpuBase + 0x1010000);
    pDev->dma_para[0] = (void *)((ulong)pIpuBase + 0x1310000);
    pDev->mmu_ctrl[0] = (void *)((ulong)pIpuBase + 0x1340000);
    pDev->ipu_log[0] = (void *)((ulong)pIpuBase + 0x1370000);
    pDev->reg_vr_entry[0] = (void *)((ulong)pIpuBase + 0x1100000);
    pDev->reg_mr_entry[0] = (void *)((ulong)pIpuBase + 0x1023000);
    pDev->reg_l2mem_ctrl[0] = (void *)((ulong)pIpuBase + 0x1200000);
    pDev->reg_bias_mem[0] = (void *)((ulong)pIpuBase + 0x1130000);
    pDev->table0_raw[0] = (void *)0x1020800;
    pDev->table0_den[0] = (void *)0x1021000;
    pDev->table1_raw[0] = (void *)0x1021800;
    pDev->table1_den[0] = (void *)0x1022000;
    pDev->table0_param[0] = (void *)0x1022800;
    pDev->table1_param[0] = (void *)0x1023000;
    pDev->l2mem_ctrl[0] = (void *)((ulong)pIpuBase + 0x1100000);
    pDev->ipu_debug[0] = (void *)((ulong)pIpuBase + 0x1380000);
    pDev->ipu_global_ctrl[1] = (void *)((ulong)pIpuBase + 0x1B60000);
    pDev->ipu_ctrl[1] = (void *)((ulong)pIpuBase + 0x1804000);
    pDev->ipu_core_ctrl[1] = (void *)((ulong)pIpuBase + 0x1800000);
    pDev->sr[1] = (void *)((ulong)pIpuBase + 0x1810000);
    pDev->dma_para[1] = (void *)((ulong)pIpuBase + 0x1B10000);
    pDev->mmu_ctrl[1] = (void *)((ulong)pIpuBase + 0x1B40000);
    pDev->ipu_log[1] = (void *)((ulong)pIpuBase + 0x1B70000);
    pDev->reg_vr_entry[1] = (void *)((ulong)pIpuBase + 0x1900000);
    pDev->reg_mr_entry[1] = (void *)((ulong)pIpuBase + 0x1823000);
    pDev->reg_l2mem_ctrl[1] = (void *)((ulong)pIpuBase + 0x1A00000);
    pDev->reg_bias_mem[1] = (void *)((ulong)pIpuBase + 0x1930000);
    pDev->table0_raw[1] = (void *)0x1820800;
    pDev->table0_den[1] = (void *)0x1821000;
    pDev->table1_raw[1] = (void *)0x1821800;
    pDev->table1_den[1] = (void *)0x1822000;
    pDev->table0_param[1] = (void *)0x1822800;
    pDev->table1_param[1] = (void *)0x1823000;
    pDev->l2mem_ctrl[1] = (void *)((ulong)pIpuBase + 0x1900000);
    pDev->ipu_debug[1] = (void *)((ulong)pIpuBase + 0x1B80000);
    pDev->imi_peri     = (void *)((ulong)pIpuBase + 0xE00000);
    pDev->sys_ctrl_reg = pIpuBase;
    pDev->pChiptopBase = pChiptopBase;
    pDev->pIpuBase     = pIpuBase;
    pDev->pPrivate     = NULL;
    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        Hal_Setup_IpuRegMethod(i, i ? E_ACCESS_REG_BY_BIT_FIELD : E_ACCESS_REG_BY_CMDQ);
    }
}

long unsigned int Hal_Ipu_GetRegNum(void)
{
    long unsigned int u32Num = 0;

    u32Num += sizeof(reg_ipu_global_ctrl);
    u32Num += sizeof(reg_ipu_ctrl);
    u32Num += sizeof(reg_ipu_sr_region);
    u32Num += sizeof(reg_ipu_dma_para);
    u32Num += sizeof(reg_ipu_mmu_ctrl);
    u32Num += sizeof(reg_ipu_log);
    return u32Num * IPU_CORE_NUM;
}

void Hal_Ipu_DumpReg(void *pDumpMem, long unsigned int *pu32UsedSize)
{
    unsigned int            i, j;
    unsigned char *         pMem = pDumpMem;
    volatile unsigned char *reg;

    *pu32UsedSize = 0;
    for (i = 0; i < IPU_CORE_NUM; i++)
    {
        reg = (volatile unsigned char *)_gpstDev->ipu_global_ctrl[i];
        for (j = 0; j < sizeof(reg_ipu_global_ctrl); j++)
        {
            *pMem++ = *reg++;
        }
        *pu32UsedSize += sizeof(reg_ipu_global_ctrl);
        reg = (volatile unsigned char *)_gpstDev->ipu_ctrl[i];
        for (j = 0; j < sizeof(reg_ipu_ctrl); j++)
        {
            *pMem++ = *reg++;
        }
        *pu32UsedSize += sizeof(reg_ipu_ctrl);
        reg = (volatile unsigned char *)_gpstDev->sr[i];
        for (j = 0; j < sizeof(reg_ipu_sr_region); j++)
        {
            *pMem++ = *reg++;
        }
        *pu32UsedSize += sizeof(reg_ipu_sr_region);
        reg = (volatile unsigned char *)_gpstDev->dma_para[i];
        for (j = 0; j < sizeof(reg_ipu_dma_para); j++)
        {
            *pMem++ = *reg++;
        }
        *pu32UsedSize += sizeof(reg_ipu_dma_para);
        reg = (volatile unsigned char *)_gpstDev->mmu_ctrl[i];
        for (j = 0; j < sizeof(reg_ipu_mmu_ctrl); j++)
        {
            *pMem++ = *reg++;
        }
        *pu32UsedSize += sizeof(reg_ipu_mmu_ctrl);
        reg = (volatile unsigned char *)_gpstDev->ipu_log[i];
        for (j = 0; j < sizeof(reg_ipu_log); j++)
        {
            *pMem++ = *reg++;
        }
        *pu32UsedSize += sizeof(reg_ipu_log);
    }
}

uint32_t Hal_Ipu_IsInstidReached(uint32_t u32DevId, uint32_t u32InstId)
{
    reg_ipu_cctrl *PDevCCtrl = _gpstDev->ipu_core_ctrl[u32DevId];

    return PDevCCtrl->inst_dec0_cur_disp_inst_id >= u32InstId;
}

void Hal_Ipu_ScalingFreq(void *pChipTopBase, IPU_FreqTable_t *pFreqTable)
{
    IPU_CHIPTOP_REG8(pChipTopBase, 0x223624)  = 0;
    IPU_CHIPTOP_REG8(pChipTopBase, 0x206005)  = 0;
    IPU_CHIPTOP_REG8(pChipTopBase, 0x206A48)  = 0x88;
    IPU_CHIPTOP_REG8(pChipTopBase, 0x206A49)  = pFreqTable->outDiv;
    IPU_CHIPTOP_REG8(pChipTopBase, 0x206A60)  = pFreqTable->postDiv;
    IPU_CHIPTOP_REG8(pChipTopBase, 0x206B84)  = pFreqTable->high;
    IPU_CHIPTOP_REG8(pChipTopBase, 0x206B81)  = pFreqTable->mid;
    IPU_CHIPTOP_REG8(pChipTopBase, 0x206B80)  = pFreqTable->low;
    IPU_CHIPTOP_REG16(pChipTopBase, 0x206B88) = 1;
    IPU_CHIPTOP_REG16(pChipTopBase, 0x206A50) = 0;
}

void Hal_Ipu_PowerOnPll(void *pChipTopBase)
{
    IPU_CHIPTOP_REG8(pChipTopBase, 0x206A45) = 0;
}

void Hal_Ipu_PowerOffPll(void *pChipTopBase)
{
    IPU_CHIPTOP_REG8(pChipTopBase, 0x206A45) = 1;
}

void Hal_Ipu_RingClkForceOn(bool bEnable)
{
    if (bEnable)
    {
        IPU_RING_REG(REG_RING_CLK_FORCE) |= 0x1FF;
    }
    else
    {
        IPU_RING_REG(REG_RING_CLK_FORCE) &= ~0x1FF;
    }
}

void Hal_Ipu_ForceFirstFrame(uint32_t u32PipeId)
{
    IPU_RING_REG(REG_RING_FIRST_FRAME) |= 1 << u32PipeId;
}

void Hal_Ipu_RingSelfConfig(void *pCmdqInterface, bool bRingMode, bool bRx1Used, uint32_t u32PipeId, uint32_t u32FrameIdx)
{
    if (bRingMode)
    {
        uint32_t u32PmSetMask = bRx1Used ? 0x7 : 0x5;

        RING_CMDQ_POLL(pCmdqInterface, REG_RING_SELF_TRIG, 0, u32PmSetMask);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_SELF_CFG, 1, 0x1);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_SELF_FRAME, u32PipeId, RING_PIPE_MASK);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_SELF_FRAME, u32FrameIdx << RING_FRAME_SHIFT, RING_FRAME_MASK);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_SELF_TRIG, u32PmSetMask, u32PmSetMask);
    }
    else
    {
        RING_CMDQ_POLL(pCmdqInterface, REG_RING_SELF_TRIG, 0, 0x1);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_SELF_CFG, 0, 0x1);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_SELF_FRAME, u32PipeId, RING_PIPE_MASK);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_SELF_TRIG, 1, 0x1);
    }
}

void Hal_Ipu_RingRx0Config(void *pCmdqInterface, bool bRingMode, uint32_t u32PipeId, uint32_t u32FrameIdx, uint32_t u32StartIdx, uint32_t u32LineSize, uint32_t u32LineNum,
                            uint32_t u32RingSize, uint32_t u32BpThreshold)
{
    if (bRingMode)
    {
        RING_CMDQ_POLL(pCmdqInterface, REG_RING_RX0 + RING_RX_TRIG, 0, 0x1);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX0 + RING_CFG, 1, 0x3);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX0 + RING_FRAME, u32PipeId, RING_PIPE_MASK);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX0 + RING_FRAME, u32FrameIdx << RING_FRAME_SHIFT, RING_FRAME_MASK);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX0 + RING_START_L, u32StartIdx, 0xFFFF);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX0 + RING_LINE_SIZE, u32StartIdx >> 16, 0xF);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX0 + RING_LINE_SIZE, u32LineSize << 4, 0x3FF0);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX0 + RING_SIZE_L, u32RingSize, 0xFFFF);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX0 + RING_LINE_NUM, u32RingSize >> 16, 0xF);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX0 + RING_LINE_NUM, u32LineNum << 4, 0xFFF0);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX0 + RING_BP_L, u32BpThreshold, 0xFFFF);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX0 + RING_BP_H, u32BpThreshold >> 16, 0xF);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX0 + RING_RX_TRIG, 1, 0x1);
    }
    else
    {
        RING_CMDQ_POLL(pCmdqInterface, REG_RING_RX0 + RING_RX_TRIG, 0, 0x1);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX0 + RING_CFG, 0, 0x1);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX0 + RING_FRAME, u32PipeId, RING_PIPE_MASK);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX0 + RING_RX_TRIG, 1, 0x1);
    }
}

void Hal_Ipu_RingRx1Config(void *pCmdqInterface, bool bRingMode, uint32_t u32PipeId, uint32_t u32FrameIdx, uint32_t u32StartIdx, uint32_t u32LineSize, uint32_t u32LineNum,
                            uint32_t u32RingSize, uint32_t u32BpThreshold)
{
    if (bRingMode)
    {
        RING_CMDQ_POLL(pCmdqInterface, REG_RING_RX1 + RING_RX_TRIG, 0, 0x1);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX1 + RING_CFG, 1, 0x3);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX1 + RING_FRAME, u32PipeId, RING_PIPE_MASK);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX1 + RING_FRAME, u32FrameIdx << RING_FRAME_SHIFT, RING_FRAME_MASK);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX1 + RING_START_L, u32StartIdx, 0xFFFF);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX1 + RING_LINE_SIZE, u32StartIdx >> 16, 0xF);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX1 + RING_LINE_SIZE, u32LineSize << 4, 0x3FF0);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX1 + RING_SIZE_L, u32RingSize, 0xFFFF);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX1 + RING_LINE_NUM, u32RingSize >> 16, 0xF);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX1 + RING_LINE_NUM, u32LineNum << 4, 0xFFF0);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX1 + RING_BP_L, u32BpThreshold, 0xFFFF);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX1 + RING_BP_H, u32BpThreshold >> 16, 0xF);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX1 + RING_RX_TRIG, 1, 0x1);
    }
}

void Hal_Ipu_RingTx0Config(void *pCmdqInterface, bool bRingMode, uint32_t u32PipeId, uint32_t u32FrameIdx, uint32_t u32StartIdx, uint32_t u32LineSize, uint32_t u32LineNum,
                            uint32_t u32RingSize)
{
    if (bRingMode)
    {
        RING_CMDQ_POLL(pCmdqInterface, REG_RING_TX0 + RING_TX_TRIG, 0, 0x1);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_TX0 + RING_CFG, 1, 0x1);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_TX0 + RING_FRAME, u32PipeId, RING_PIPE_MASK);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_TX0 + RING_FRAME, u32FrameIdx << RING_FRAME_SHIFT, RING_FRAME_MASK);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_TX0 + RING_START_L, u32StartIdx, 0xFFFF);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_TX0 + RING_LINE_SIZE, u32StartIdx >> 16, 0xF);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_TX0 + RING_LINE_SIZE, u32LineSize << 4, 0x3FF0);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_TX0 + RING_SIZE_L, u32RingSize, 0xFFFF);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_TX0 + RING_LINE_NUM, u32RingSize >> 16, 0xF);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_TX0 + RING_LINE_NUM, u32LineNum << 4, 0xFFF0);
        RING_CMDQ_WRITE(pCmdqInterface, REG_RING_TX0 + RING_TX_TRIG, 1, 0x1);
    }
}

bool Hal_Ipu_RingSetBpBypass(uint32_t u32RingChn, bool bBypass, void *pCmdqInterface, bool bUseCmdq)
{
    if (bUseCmdq && !pCmdqInterface)
    {
        return false;
    }
    switch (u32RingChn)
    {
        case 0:
            if (bBypass)
            {
                if (bUseCmdq)
                {
                    RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX0 + RING_CFG, 0, 0x8);
                }
                else
                {
                    IPU_RING_REG(REG_RING_RX0 + RING_CFG) &= ~0x8;
                }
            }
            else
            {
                if (bUseCmdq)
                {
                    RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX0 + RING_CFG, 0x8, 0x8);
                }
                else
                {
                    IPU_RING_REG(REG_RING_RX0 + RING_CFG) |= 0x8;
                }
            }
            break;
        case 1:
            if (bBypass)
            {
                if (bUseCmdq)
                {
                    RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX1 + RING_CFG, 0, 0x8);
                }
                else
                {
                    IPU_RING_REG(REG_RING_RX1 + RING_CFG) &= ~0x8;
                }
            }
            else
            {
                if (bUseCmdq)
                {
                    RING_CMDQ_WRITE(pCmdqInterface, REG_RING_RX1 + RING_CFG, 0x8, 0x8);
                }
                else
                {
                    IPU_RING_REG(REG_RING_RX1 + RING_CFG) |= 0x8;
                }
            }
            break;
        case 2:
            if (bBypass)
            {
                if (bUseCmdq)
                {
                    RING_CMDQ_WRITE(pCmdqInterface, REG_RING_TX0 + RING_CFG, 0, 0x2);
                }
                else
                {
                    IPU_RING_REG(REG_RING_TX0 + RING_CFG) &= ~0x2;
                }
            }
            else
            {
                if (bUseCmdq)
                {
                    RING_CMDQ_WRITE(pCmdqInterface, REG_RING_TX0 + RING_CFG, 0x2, 0x2);
                }
                else
                {
                    IPU_RING_REG(REG_RING_TX0 + RING_CFG) |= 0x2;
                }
            }
            break;
        default:
            return false;
    }
    return true;
}

void Hal_Ipu_RingEndRxTask(uint32_t u32RxChnId)
{
    if (u32RxChnId)
    {
        IPU_RING_REG(REG_RING_END_TASK) |= 0x4;
    }
    else
    {
        IPU_RING_REG(REG_RING_END_TASK) |= 0x2;
    }
}

int Hal_Ipu_RingGetEndRxBusy(uint32_t u32RxChnId)
{
    int s32Status;

    if (u32RxChnId)
    {
        s32Status = IPU_RING_REG(REG_RING_END_TASK) & 0x4;
    }
    else
    {
        s32Status = IPU_RING_REG(REG_RING_END_TASK) & 0x2;
    }
    return s32Status;
}

void Hal_Ipu_RingEndTxTask(void)
{
    IPU_RING_REG(REG_RING_END_TASK) |= 0x8;
}

int Hal_Ipu_RingGetEndTxBusy(void)
{
    int s32Status;

    s32Status = IPU_RING_REG(REG_RING_END_TASK) & 0x8;
    return s32Status;
}

int Hal_Ipu_RingWaitEndTx(void)
{
    int s32Try = RING_END_TIMEOUT_US;

    while (Hal_Ipu_RingGetEndTxBusy())
    {
        if (!s32Try--)
        {
            CamOsPrintf("ring: end tx task timeout\n");
            return -1;
        }
        CamOsUsDelay(1);
    }
    return 0;
}

void Hal_Ipu_RingEndAllTask(void)
{
    IPU_RING_REG(REG_RING_END_TASK) |= 0x1;
}

int Hal_Ipu_RingGetEndAllBusy(void)
{
    int s32Status;

    s32Status = IPU_RING_REG(REG_RING_END_TASK) & 0x1;
    return s32Status;
}

int Hal_Ipu_RingWaitEndAll(void)
{
    int s32Try = RING_END_TIMEOUT_US;

    while (Hal_Ipu_RingGetEndAllBusy())
    {
        if (!s32Try--)
        {
            CamOsPrintf("ring: end all task timeout\n");
            return -1;
        }
        CamOsUsDelay(1);
    }
    return 0;
}

void Hal_Ipu_RingRxMaskAllIrq(uint32_t u32RxChnId)
{
    if (u32RxChnId)
    {
        IPU_RING_REG(RING_RX1_OFFSET + REG_RING_RX_IRQ_MASK) = 0xFFFF;
    }
    else
    {
        IPU_RING_REG(REG_RING_RX_IRQ_MASK) = 0xFFFF;
    }
}

void Hal_Ipu_RingRxUnMaskAllIrq(uint32_t u32RxChnId)
{
    if (u32RxChnId)
    {
        IPU_RING_REG(RING_RX1_OFFSET + REG_RING_RX_IRQ_MASK) = 0;
    }
    else
    {
        IPU_RING_REG(REG_RING_RX_IRQ_MASK) = 0;
    }
}

void Hal_Ipu_RingTxMaskAllIrq(void)
{
    IPU_RING_REG(REG_RING_TX_IRQ_MASK) = 0xFFFF;
}

void Hal_Ipu_RingTxUnMaskAllIrq(void)
{
    IPU_RING_REG(REG_RING_TX_IRQ_MASK) = 0;
}

void Hal_Ipu_RingUnMaskSkipFrameIrq(uint32_t u32RxChnId)
{
    if (u32RxChnId)
    {
        IPU_RING_REG(RING_RX1_OFFSET + REG_RING_RX_IRQ_MASK) &= ~RING_IRQ_SKIP_FRAME;
    }
    else
    {
        IPU_RING_REG(REG_RING_RX_IRQ_MASK) &= ~RING_IRQ_SKIP_FRAME;
    }
}

void Hal_Ipu_RingMaskSkipFrameIrq(uint32_t u32RxChnId)
{
    if (u32RxChnId)
    {
        IPU_RING_REG(RING_RX1_OFFSET + REG_RING_RX_IRQ_MASK) |= RING_IRQ_SKIP_FRAME;
    }
    else
    {
        IPU_RING_REG(REG_RING_RX_IRQ_MASK) |= RING_IRQ_SKIP_FRAME;
    }
}

int Hal_Ipu_RingGetSkipFrameSts(uint32_t u32RxChnId)
{
    int s32Status;

    if (u32RxChnId)
    {
        s32Status = IPU_RING_REG(RING_RX1_OFFSET + REG_RING_RX_IRQ_STS) & RING_IRQ_SKIP_FRAME;
    }
    else
    {
        s32Status = IPU_RING_REG(REG_RING_RX_IRQ_STS) & RING_IRQ_SKIP_FRAME;
    }
    return s32Status;
}

void Hal_Ipu_RingClearSkipFrameIrq(uint32_t u32RxChnId)
{
    if (u32RxChnId)
    {
        IPU_RING_REG(RING_RX1_OFFSET + REG_RING_RX_IRQ_CLR) |= RING_IRQ_SKIP_FRAME;
    }
    else
    {
        IPU_RING_REG(REG_RING_RX_IRQ_CLR) |= RING_IRQ_SKIP_FRAME;
    }
}

void Hal_Ipu_RingGetSkipFrameInfo(uint32_t u32RxChnId, uint32_t *pu32PipeId, uint32_t *pu32RxFrameIdx, uint32_t *pu32IpuFrameIdx)
{
    uint16_t u16InfoH, u16InfoL;
    uint32_t u32Info;

    if (u32RxChnId)
    {
        u16InfoL = IPU_RING_REG(RING_RX1_OFFSET + REG_RING_SKIP_RX);
        u16InfoH = IPU_RING_REG(RING_RX1_OFFSET + REG_RING_SKIP_IPU);
    }
    else
    {
        u16InfoL = IPU_RING_REG(REG_RING_SKIP_RX);
        u16InfoH = IPU_RING_REG(REG_RING_SKIP_IPU);
    }
    u32Info          = (u16InfoH << 16) | u16InfoL;
    *pu32PipeId      = u32Info & RING_PIPE_MASK;
    *pu32RxFrameIdx  = (u32Info >> RING_FRAME_SHIFT) & 0x1FFF;
    *pu32IpuFrameIdx = u32Info >> (16 + RING_FRAME_SHIFT);
}

void Hal_Ipu_RingUnMaskWaitFrameIrq(uint32_t u32RxChnId)
{
    if (u32RxChnId)
    {
        IPU_RING_REG(RING_RX1_OFFSET + REG_RING_RX_IRQ_MASK) &= ~RING_IRQ_WAIT_FRAME;
    }
    else
    {
        IPU_RING_REG(REG_RING_RX_IRQ_MASK) &= ~RING_IRQ_WAIT_FRAME;
    }
}

void Hal_Ipu_RingMaskWaitFrameIrq(uint32_t u32RxChnId)
{
    if (u32RxChnId)
    {
        IPU_RING_REG(RING_RX1_OFFSET + REG_RING_RX_IRQ_MASK) |= RING_IRQ_WAIT_FRAME;
    }
    else
    {
        IPU_RING_REG(REG_RING_RX_IRQ_MASK) |= RING_IRQ_WAIT_FRAME;
    }
}

int Hal_Ipu_RingGetWaitFrameSts(uint32_t u32RxChnId)
{
    int s32Status;

    if (u32RxChnId)
    {
        s32Status = IPU_RING_REG(RING_RX1_OFFSET + REG_RING_RX_IRQ_STS) & RING_IRQ_WAIT_FRAME;
    }
    else
    {
        s32Status = IPU_RING_REG(REG_RING_RX_IRQ_STS) & RING_IRQ_WAIT_FRAME;
    }
    return s32Status;
}

void Hal_Ipu_RingClearWaitFrameIrq(uint32_t u32RxChnId)
{
    if (u32RxChnId)
    {
        IPU_RING_REG(RING_RX1_OFFSET + REG_RING_RX_IRQ_CLR) |= RING_IRQ_WAIT_FRAME;
    }
    else
    {
        IPU_RING_REG(REG_RING_RX_IRQ_CLR) |= RING_IRQ_WAIT_FRAME;
    }
}

void Hal_Ipu_RingGetWaitFrameInfo(uint32_t u32RxChnId, uint32_t *pu32PipeId, uint32_t *pu32RxFrameIdx, uint32_t *pu32IpuFrameIdx)
{
    uint16_t u16InfoH, u16InfoL;
    uint32_t u32Info;

    if (u32RxChnId)
    {
        u16InfoL = IPU_RING_REG(RING_RX1_OFFSET + REG_RING_WAIT_RX);
        u16InfoH = IPU_RING_REG(RING_RX1_OFFSET + REG_RING_WAIT_IPU);
    }
    else
    {
        u16InfoL = IPU_RING_REG(REG_RING_WAIT_RX);
        u16InfoH = IPU_RING_REG(REG_RING_WAIT_IPU);
    }
    u32Info          = (u16InfoH << 16) | u16InfoL;
    *pu32PipeId      = u32Info & RING_PIPE_MASK;
    *pu32RxFrameIdx  = (u32Info >> RING_FRAME_SHIFT) & 0x1FFF;
    *pu32IpuFrameIdx = u32Info >> (16 + RING_FRAME_SHIFT);
}

void Hal_Ipu_RingUnMaskOverFlowIrq(uint32_t u32RxChnId)
{
    if (u32RxChnId)
    {
        IPU_RING_REG(RING_RX1_OFFSET + REG_RING_RX_IRQ_MASK) &= ~RING_IRQ_OVERFLOW;
    }
    else
    {
        IPU_RING_REG(REG_RING_RX_IRQ_MASK) &= ~RING_IRQ_OVERFLOW;
    }
}

void Hal_Ipu_RingMaskOverFlowIrq(uint32_t u32RxChnId)
{
    if (u32RxChnId)
    {
        IPU_RING_REG(RING_RX1_OFFSET + REG_RING_RX_IRQ_MASK) |= RING_IRQ_OVERFLOW;
    }
    else
    {
        IPU_RING_REG(REG_RING_RX_IRQ_MASK) |= RING_IRQ_OVERFLOW;
    }
}

int Hal_Ipu_RingGetOverFlowSts(uint32_t u32RxChnId)
{
    int s32Status;

    if (u32RxChnId)
    {
        s32Status = IPU_RING_REG(RING_RX1_OFFSET + REG_RING_RX_IRQ_STS) & RING_IRQ_OVERFLOW;
    }
    else
    {
        s32Status = IPU_RING_REG(REG_RING_RX_IRQ_STS) & RING_IRQ_OVERFLOW;
    }
    return s32Status;
}

void Hal_Ipu_RingClearOverFlowIrq(uint32_t u32RxChnId)
{
    if (u32RxChnId)
    {
        IPU_RING_REG(RING_RX1_OFFSET + REG_RING_RX_IRQ_CLR) |= RING_IRQ_OVERFLOW;
    }
    else
    {
        IPU_RING_REG(REG_RING_RX_IRQ_CLR) |= RING_IRQ_OVERFLOW;
    }
}

void Hal_Ipu_RingGetOverFlowInfo(uint32_t u32RxChnId, uint32_t *pu32RxPipeId, uint32_t *pu32IpuPipeId, uint32_t *pu32RxFrameIdx, uint32_t *pu32IpuFrameIdx)
{
    uint16_t u16RxInfo, u16IpuInfo;

    if (u32RxChnId)
    {
        u16IpuInfo = IPU_RING_REG(RING_RX1_OFFSET + REG_RING_OVERFLOW_IPU);
        u16RxInfo  = IPU_RING_REG(RING_RX1_OFFSET + REG_RING_OVERFLOW_RX);
    }
    else
    {
        u16IpuInfo = IPU_RING_REG(REG_RING_OVERFLOW_IPU);
        u16RxInfo  = IPU_RING_REG(REG_RING_OVERFLOW_RX);
    }
    *pu32RxPipeId    = u16RxInfo & RING_PIPE_MASK;
    *pu32IpuPipeId   = u16IpuInfo & RING_PIPE_MASK;
    *pu32RxFrameIdx  = u16RxInfo >> RING_FRAME_SHIFT;
    *pu32IpuFrameIdx = u16IpuInfo >> RING_FRAME_SHIFT;
}

static char *apCompatible[2] = {"sgs,ipu_ss", "sgs,ipu_ff"};

char *Hal_Ipu_GetOppCompatible(void *ulChipTopBase)
{
    uint32_t u32SIDD = IPU_CHIPTOP_REG16(ulChipTopBase, 0x203E28);
    uint32_t u32OSC  = IPU_CHIPTOP_REG16(ulChipTopBase, 0x203E2C);

    if (u32SIDD > 466 && u32OSC > 514)
    {
        return apCompatible[1];
    }
    return apCompatible[0];
}
