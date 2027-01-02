#include "cam_os_wrapper.h"
#include <linux/stddef.h>

#include "../../../../../include/hal_ipu_common.h"
#include "../../../../../include/hal_ipu_public.h"

#define IPU_INT_IRQ_MASK 0xfffffff3
#define IPU_CLK_ALL      0xffffffbf

static ipu_dev _gstDev;
ipu_dev *_gpstDev = &_gstDev;

void Hal_Ipu_GetDevInstance(ipu_dev **ppstDev)
{
    *ppstDev = _gpstDev;
}

void Hal_Ipu_TimerInit(ipu_dev_param *pdev_param)
{
    uint32_t index = 0;

    if (pdev_param->work_mode != IPU_MULTICORE_MODE)
        index = pdev_param->dev_id;

    Hal_Ipu_TimerStart(index);
}

static void _Hal_Ipu_DmaStatisticsInit(ipu_dev_param *pdev_param)
{
    Hal_Ipu_DmaStatisticsReset(pdev_param);
    Hal_Ipu_DmaStatisticsEnable(pdev_param);
}

void Hal_Ipu_WorkModeInit(ipu_dev_param *pdev_param)
{
    if (pdev_param->work_mode == IPU_MULTICORE_MODE)
        pdev_param->dev_id = 0;
    _Hal_Ipu_DmaStatisticsInit(pdev_param);
    Hal_Ipu_CtrlInit(pdev_param);
    Hal_Ipu_DmaParaInit(pdev_param);
    Hal_Ipu_DmaSetMmucfg(pdev_param);
    Hal_Ipu_SrWriteEnable(pdev_param->dev_id,pdev_param->work_mode);
}

void Hal_Ipu_Get_Br(uint32_t u32DevId, uint32_t u32Index, uint32_t *pu32Addr)
{
    *pu32Addr = _gpstDev->sr[u32DevId]->br32_ro[u32Index];
}

static void _updateBr(ipu_dev_param *pdev_param, int offset, uint32_t u32Addr)
{
    reg_ipu_sr_region *prVar1;

    if (pdev_param->work_mode == IPU_MULTICORE_MODE)
    {
        prVar1 = _gpstDev->sr[0];
    }
    else
        prVar1 = _gpstDev->sr[pdev_param->dev_id];
    prVar1->br32_ro[offset] = u32Addr;
}

void Hal_Ipu_SetIO(ipu_dev_param *pdev_param, uint32_t u32OfflineEntry, uint32_t u32VarBuf, uint32_t u32VarBufStack, IPU_Task_t *pstTask)
{
    uint32_t uVar1;
    uint32_t uVar2;
    int iVar3;
    int iVar4;
    uint32_t au32SRBits[64];

    _updateBr(pdev_param,0,u32OfflineEntry);
    _updateBr(pdev_param,1,u32VarBuf);
    _updateBr(pdev_param,2,u32VarBufStack);
    uVar2 = pstTask->stInOutTensor.u32InputTensorCount;
    uVar1 = pstTask->stInOutTensor.u32OutputTensorCount;
    for (iVar3 = 0; uVar2 + uVar1 != iVar3; iVar3 = iVar3 + 1)
        au32SRBits[iVar3] = pstTask->stInOutTensor.astArrayTensors[iVar3].u32PhyTensorAddr;
    for (iVar4 = 0; iVar4 != iVar3; iVar4 = iVar4 + 1)
        _updateBr(pdev_param,iVar4 + 4,au32SRBits[iVar4]);
}

static uint32_t Hal_Ipu_GetClokCfgByVoltage(void)
{
    return 0x400;
}

static void Hal_Ipu_EnableEmergentClock(uint32_t u32DevId, long unsigned int ulChipTopBase)
{
    u16 uVar1;
    reg_ipu_global_ctrl **pprVar2;
    volatile u16 *puVar3;
    volatile u16 *puVar4;
    volatile u16 *puVar5;

    puVar5 = (volatile u16 *)(ulChipTopBase + 0x204520);
    pprVar2 = _gpstDev->ipu_global_ctrl + u32DevId;
    *(volatile u16 *)(ulChipTopBase + 0x2a6254) = 1;
    puVar4 = (volatile u16 *)(ulChipTopBase + 0x2a60b0);
    *puVar5 = *puVar5 & 0xfff3;
    puVar3 = (volatile u16 *)(ulChipTopBase + 0x2a6280);
    uVar1 = *(volatile u16 *)(ulChipTopBase + 0x2044e4);
    *(volatile u16 *)(ulChipTopBase + 0x2044e4) = 0x20;
    *(volatile u16 *)(ulChipTopBase + 0x2044ec) = 0xe002;
    do
    {
        (*pprVar2)->ipu_top_clkgen_force_on = 0x4000;
        if ((*(volatile u16 *)(ulChipTopBase + 0x204468) & 8) == 0)
        {
            if ((*pprVar2)->ipu_top_clkgen_force_on == 0x4000)
            {
                *(volatile u16 *)(ulChipTopBase + 0x2044e4) = uVar1;
                *puVar5 = *puVar5 | 0xc;
                *puVar4 = *(volatile u16 *)(ulChipTopBase + 0x204468) & 8;
                (*pprVar2)->ipu_mcm_en = 1;
                return;
            }
            if ((int)((u32)*(volatile u16 *)(ulChipTopBase + 0x204468) << 0x1c) < 0)
                goto LAB_60005ccc;
        }
        else
        {
        LAB_60005ccc:
            *(volatile u16 *)(ulChipTopBase + 0x20457c) = *(volatile u16 *)(ulChipTopBase + 0x20457c) | 1;
        }
        *puVar4 = 1;
        *puVar4 = 0;
        *puVar3 = *puVar3 | 2;
        *puVar3 = *puVar3 & 0xfffd;
    } while ( 1 );
}

static void Hal_Ipu_DisableEmergentClock(uint32_t u32DevId, long unsigned int ulChipTopBase)
{
    ipu_dev *piVar1;

    piVar1 = _gpstDev;
    _gpstDev->ipu_global_ctrl[u32DevId]->ipu_mcm_en = 0;
    piVar1->ipu_global_ctrl[u32DevId]->ipu_top_clkgen_force_on = 0;
    *(unsigned short *)(ulChipTopBase + 0x2a6254) = 0;
}

void Hal_Ipu_PowerOn(uint32_t u32DevId, long unsigned int ulChipTopBase)
{
    ipu_dev *piVar1;

    piVar1 = _gpstDev;
    Hal_Ipu_EnableEmergentClock(u32DevId,ulChipTopBase);
    piVar1->ipu_global_ctrl[u32DevId]->clk_en = piVar1->ipu_global_ctrl[u32DevId]->clk_en | 2;
    piVar1->ipu_global_ctrl[u32DevId]->clk_en = piVar1->ipu_global_ctrl[u32DevId]->clk_en | 4;
    piVar1->ipu_global_ctrl[u32DevId]->clk_en = piVar1->ipu_global_ctrl[u32DevId]->clk_en | 8;
    piVar1->ipu_global_ctrl[u32DevId]->clk_en = piVar1->ipu_global_ctrl[u32DevId]->clk_en | 0x10;
    piVar1->ipu_global_ctrl[u32DevId]->clk_en = piVar1->ipu_global_ctrl[u32DevId]->clk_en | 0x20;
    piVar1->ipu_global_ctrl[u32DevId]->clk_en = piVar1->ipu_global_ctrl[u32DevId]->clk_en | 0x40;
    piVar1->ipu_global_ctrl[u32DevId]->clk_en = piVar1->ipu_global_ctrl[u32DevId]->clk_en | 0x100;
    piVar1->ipu_global_ctrl[u32DevId]->clk_en = piVar1->ipu_global_ctrl[u32DevId]->clk_en | 0x200;
    piVar1->ipu_global_ctrl[u32DevId]->clk_en = piVar1->ipu_global_ctrl[u32DevId]->clk_en | 0x400;
    piVar1->ipu_global_ctrl[u32DevId]->clk_en = piVar1->ipu_global_ctrl[u32DevId]->clk_en | 0x800;
    piVar1->ipu_global_ctrl[u32DevId]->clk_en = piVar1->ipu_global_ctrl[u32DevId]->clk_en | 0x1000;
    piVar1->ipu_global_ctrl[u32DevId]->clk_en = piVar1->ipu_global_ctrl[u32DevId]->clk_en | 0x2000;
}

void Hal_Ipu_DisableIpu(uint32_t u32DevId)
{
}

void Hal_Ipu_MaskDlaIrq(uint32_t u32DevId, long unsigned int ulChipTopBase)
{
    *(unsigned short *)(ulChipTopBase + 0x2a604c) = 0xf;
}

void Hal_Ipu_ConfigIrq(uint32_t u32DevId, long unsigned int ulChipTopBase)
{
    ipu_dev *piVar1;

    piVar1 = _gpstDev;
    Hal_Ipu_UnmaskIpuDoneIrq(u32DevId);
    Hal_Ipu_UnmaskEndTaskIrq(u32DevId);
    piVar1->ipu_global_ctrl[u32DevId]->ipu_int_irq_mask = 0xfffffff3;
    *(unsigned short *)(ulChipTopBase + 0x2a604c) = 0x100e;
}

void Hal_Ipu_ChipTopReleaseDla(long unsigned int ulChipTopBase)
{
    *(unsigned short *)(ulChipTopBase + 0x203c7c) = *(unsigned short *)(ulChipTopBase + 0x203c7c) | 0x100;
}

void Hal_Ipu_DisableIsoEn(long unsigned int ulChipTopBase)
{
    *(unsigned short *)(ulChipTopBase + 0x203db0) = 0;
    do
    {
    } while (-1 < (int)((unsigned int)*(unsigned short *)(ulChipTopBase + 0x203db0) << 0x17));
}

void Hal_Ipu_ChipTopPowerOn(long unsigned int ulChipTopBase)
{
    uint32_t uVar1;

    *(volatile u16 *)(ulChipTopBase + 0x2a605c) = *(volatile u16 *)(ulChipTopBase + 0x2a605c) & 0xf0;
    uVar1 = Hal_Ipu_GetClokCfgByVoltage();
    *(volatile short *)(ulChipTopBase + 0x207140) = (short)uVar1;
    *(volatile u16 *)(ulChipTopBase + 0x2a6280) = *(volatile u16 *)(ulChipTopBase + 0x2a6280) & 0xfffd;
}

void Hal_Ipu_PowerOnByCore(uint32_t u32DevId, long unsigned int ulChipTopBase)
{
    Hal_Ipu_PowerOn(u32DevId,ulChipTopBase);
    Hal_Ipu_ConfigIrq(u32DevId,ulChipTopBase);
    Hal_Ipu_EnabePipoArb(u32DevId);
}

void Hal_Ipu_ChipTopPowerOff(long unsigned int ulChipTopBase)
{
    *(unsigned short *)(ulChipTopBase + 0x2a6280) = *(unsigned short *)(ulChipTopBase + 0x2a6280) | 2;
    *(unsigned short *)(ulChipTopBase + 0x207140) = 0x101;
}

void Hal_Ipu_PowerOffByCore(uint32_t u32DevId, long unsigned int ulChipTopBase, int DestroyDev)
{
    Hal_Ipu_MaskDlaIrq(u32DevId, ulChipTopBase);
}

void Hal_Ipu_MtcmosPowerOff(long unsigned int ulChipTopBase)
{
    *(volatile u16 *)(ulChipTopBase + 0x2c220c) = *(volatile u16 *)(ulChipTopBase + 0x2c220c) | 0x300;
    *(volatile u16 *)(ulChipTopBase + 0x203c7c) = *(volatile u16 *)(ulChipTopBase + 0x203c7c) & 0xfeff;
    *(volatile u16 *)(ulChipTopBase + 0x203db0) = 1;
    *(volatile u16 *)(ulChipTopBase + 0x203c7c) = *(volatile u16 *)(ulChipTopBase + 0x203c7c) | 0x100;
    *(volatile u16 *)(ulChipTopBase + 0x2a6254) = 1;
    *(volatile u8 *)(ulChipTopBase + 0x2c6c84) = 1;
    *(volatile u8 *)(ulChipTopBase + 0x226248) = *(volatile u8 *)(ulChipTopBase + 0x226248) | 4;
    *(volatile u16 *)(ulChipTopBase + 0x2a6254) = 0;
    *(volatile u16 *)(ulChipTopBase + 0x203c7c) = *(volatile u16 *)(ulChipTopBase + 0x203c7c) & 0xfeff;
    *(volatile u16 *)(ulChipTopBase + 0x203db0) = 0x11;
    while ((int)((u32)*(volatile u16 *)(ulChipTopBase + 0x203db0) << 0x17) < 0)
        CamOsUsSleep(1);
    *(volatile u16 *)(ulChipTopBase + 0x207140) = 0x101;
    *(volatile u16 *)(ulChipTopBase + 0x2c220c) = *(volatile u16 *)(ulChipTopBase + 0x2c220c) & 0xfcff;
}

void Hal_Ipu_MtcmosPowerOn(long unsigned int ulChipTopBase)
{
    uint32_t uVar1;

    *(volatile u16 *)(ulChipTopBase + 0x2c220c) = *(volatile u16 *)(ulChipTopBase + 0x2c220c) | 0x300;
    uVar1 = Hal_Ipu_GetClokCfgByVoltage();
    *(volatile short *)(ulChipTopBase + 0x207140) = (short)uVar1;
    *(volatile u16 *)(ulChipTopBase + 0x203db0) = 1;
    while (-1 < (int)((u32)*(volatile u16 *)(ulChipTopBase + 0x203db0) << 0x17))
        CamOsUsSleep(1);
    *(volatile u8 *)(ulChipTopBase + 0x206b88) = 1;
    *(volatile u8 *)(ulChipTopBase + 0x206a44) = 0x80;
    *(volatile u16 *)(ulChipTopBase + 0x203c7c) = *(volatile u16 *)(ulChipTopBase + 0x203c7c) | 0x100;
    *(volatile u16 *)(ulChipTopBase + 0x2a6254) = 1;
    *(volatile u8 *)(ulChipTopBase + 0x2c6c84) = 1;
    *(volatile u8 *)(ulChipTopBase + 0x226248) = *(volatile u8 *)(ulChipTopBase + 0x226248) & 0xfb;
    *(volatile u8 *)(ulChipTopBase + 0x2c6c84) = 0;
    *(volatile u16 *)(ulChipTopBase + 0x2a6254) = 0;
    *(volatile u16 *)(ulChipTopBase + 0x203c7c) = *(volatile u16 *)(ulChipTopBase + 0x203c7c) & 0xfeff;
    *(volatile u16 *)(ulChipTopBase + 0x203db0) = 0;
    *(volatile u16 *)(ulChipTopBase + 0x203c7c) = *(volatile u16 *)(ulChipTopBase + 0x203c7c) | 0x100;
    *(volatile u16 *)(ulChipTopBase + 0x2a6000) = 0;
    *(volatile u16 *)(ulChipTopBase + 0x2a6280) = 0;
    *(volatile u16 *)(ulChipTopBase + 0x2c220c) = *(volatile u16 *)(ulChipTopBase + 0x2c220c) & 0xfcff;
}

void Hal_Ipu_TopClockOn(uint32_t u32DevId, long unsigned int ulChipTopBase)
{
    Hal_Ipu_MtcmosPowerOn(ulChipTopBase);
    Hal_Ipu_ChipTopPowerOn(ulChipTopBase);
    Hal_Ipu_PowerOnByCore(u32DevId,ulChipTopBase);
}

void Hal_Ipu_TopClockOff(uint32_t u32DevId, long unsigned int ulChipTopBase)
{
    Hal_Ipu_DisableEmergentClock(u32DevId,ulChipTopBase);
    *(volatile u16 *)(ulChipTopBase + 0x2a605c) = *(volatile u16 *)(ulChipTopBase + 0x2a605c) | 1;
    Hal_Ipu_MtcmosPowerOff(ulChipTopBase);
}

void Hal_Ipu_Memcpy_toio(volatile void *to, const void *from, uint32_t count)
{
    uint32_t i;

    for (i = 0; i < count / 4; i++)
        ((volatile u32 *)to)[i] = ((const u32 *)from)[i];
    for (i = count & 0xfffffffc; i < count; i++)
        ((volatile u8 *)to)[i] = ((const u8 *)from)[i];
}

void Hal_Ipu_Memcpy_fromio(void *to, volatile const void *from, uint32_t count)
{
    uint32_t i;

    for (i = 0; i < count / 4; i++)
        ((u32 *)to)[i] = ((volatile const u32 *)from)[i];
    for (i = count & 0xfffffffc; i < count; i++)
        ((u8 *)to)[i] = ((volatile const u8 *)from)[i];
}

