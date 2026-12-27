#include "mi_module_define.h"
#include "ipu_common_datatype.h"
#include "hal_ipu_private.h"
#include "hal_ipu_public.h"
#include "reg_ipu_cctrl.h"
#include "reg_ipu_ctrl.h"
#include "reg_ipu_dma_para.h"
#include "reg_ipu_global_ctrl.h"
#include "reg_ipu_l2mem_ctrl.h"
#include "reg_ipu_sr.h"
#include "reg_ipu_sys_ctrl_reg.h"
#include "ipu_macros.h"

#define IPU_CHIPTOP_REG(base, offset) (*(volatile uint16_t *)((ulong)(base) + (offset)))

#define REG_IPU_CHIPTOP_BANK   0x2A6000
#define REG_IPU0_IRQ_MASK_CPU  0x2A604C
#define REG_IPU1_IRQ_MASK_CPU  0x2A6050
#define REG_IPU0_IRQ_MASK_CMDQ 0x2A60C4
#define REG_IPU1_IRQ_MASK_CMDQ 0x2A60C8
#define REG_IPU_DONE_STATUS    0x2A6054
#define REG_IPU_DONE_CHN       0x2A6008
#define REG_IPU0_ISOLATION     0x2A6060
#define REG_IPU1_ISOLATION     0x2A605C
#define REG_IPU0_CLK           0x2A6118
#define REG_IPU1_CLK           0x2A611C
#define REG_IPU_CLK_GEN        0x207140
#define REG_IPU_MIU_CLK        0x2A6280
#define REG_IPU_RESET          0x203C7C
#define REG_IPU_ISO_EN         0x203DB0
#define REG_MIU_CLIENT_CFG     0x2CA1AC
#define REG_MIU_READ_MASK      0x2CA050
#define REG_MIU_WRITE_MASK     0x2CA110
#define REG_MIU_READ_SEL       0x2CA04C
#define REG_MIU_WRITE_SEL      0x2CA10C

#define CMDQ_REG_IPU_DONE_CHN  0x153004
#define CMDQ_REG_IPU_IRQ_FORCE 0x153026
#define CMDQ_REG_IPU_DONE_MSG  0x15302A
#define CMDQ_REG_IPU_RECORD    0x15316A

#define IPU_CMDQ_IF(pDev) ((MHAL_CMDQ_CmdqInterface_t *)(pDev)->pPrivate)

static ipu_dev _gstDev;
ipu_dev *      _gpstDev = &_gstDev;

void Hal_Ipu_TimerStart(uint32_t u32DevId);
void Hal_Ipu_TurnOnInternalClk(uint32_t u32DevId);
void Hal_Ipu_EnableDecode(uint32_t u32DevId);
void Hal_Ipu_EnableThreadOpMode(uint32_t u32DevId);
void Hal_Ipu_DisableThreadOpMode(uint32_t u32DevId);

void Hal_Ipu_GetDevInstance(ipu_dev **ppstDev)
{
    *ppstDev = _gpstDev;
}

void Hal_Ipu_DmaQosMaskInit(ipu_dev_param *pdev_param) {}

void Hal_Ipu_TimerInit(ipu_dev_param *pdev_param)
{
    int index = pdev_param->dev_id;

    if (pdev_param->work_mode == IPU_MULTICORE_MODE)
    {
        Hal_Ipu_TimerStart(0);
        Hal_Ipu_TimerStart(1);
    }
    else
    {
        Hal_Ipu_TimerStart(index);
    }
}

static void Hal_Ipu_VecCutinCfg(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;
    HAL_IPU_SET(u32DevId, pDev->sys_ctrl_reg, vec_cutin_cfg, vec_cutin_en, 1);
    HAL_IPU_SET(u32DevId, pDev->sys_ctrl_reg, vec_cutin_cfg, vec_cutin_mask, 0);
}

static void Hal_Ipu_ConfigInternalIrq(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;
    uint32_t u32IrqMask, u32IrqMaskCmdq;

    Hal_Ipu_UnmaskIpuDoneIrq(u32DevId);
    Hal_Ipu_UnmaskEndTaskIrq(u32DevId);
    if (u32DevId == 0)
    {
        u32IrqMask     = ~0x6A;
        u32IrqMaskCmdq = ~0x4;
    }
    else
    {
        u32IrqMask     = ~0x2C;
        u32IrqMaskCmdq = ~0x0;
    }
    HAL_IPU_SET(u32DevId, pDev->ipu_global_ctrl[u32DevId], int_irq_mask, int_irq_mask_used, u32IrqMask);
    HAL_IPU_SET(u32DevId, pDev->ipu_global_ctrl[u32DevId], int_irq_mask_cmdq, int_irq_mask_cmdq_used, u32IrqMaskCmdq);
}

void HaL_Ipu_PowerOnInternal(ipu_dev_param *pdev_param)
{
    if (pdev_param->dev_id && pdev_param->u8Exclusive)
    {
        Hal_Ipu_EnableThreadOpMode(pdev_param->dev_id);
    }
    else
    {
        Hal_Ipu_DisableThreadOpMode(pdev_param->dev_id);
    }
    Hal_Ipu_TurnOnInternalClk(pdev_param->dev_id);
    Hal_Ipu_EnableDecode(pdev_param->dev_id);
    Hal_Ipu_ConfigInternalIrq(pdev_param->dev_id);
    Hal_Ipu_EnabePipoArb(pdev_param->dev_id);
}

void Hal_Ipu_WorkModeInit(ipu_dev_param *pdev_param)
{
    if (pdev_param->work_mode == IPU_MULTICORE_MODE)
    {
        pdev_param->dev_id = 0;
    }
    Hal_Ipu_TimerInit(pdev_param);
    Hal_Ipu_CoreCtrlInit(pdev_param);
    Hal_Ipu_CtrlInit(pdev_param);
    Hal_Ipu_DmaParaInit(pdev_param);
    Hal_Ipu_DmaSetMmucfg(pdev_param);
    Hal_Ipu_SrWriteEnable(pdev_param->dev_id, pdev_param->work_mode);
    Hal_Ipu_VecCutinCfg(pdev_param->dev_id);
    Hal_Ipu_ConfigTimeout(pdev_param);
}

void Hal_Ipu_Get_Br(uint32_t u32DevId, uint32_t u32Index, uint64_t *pu64Addr)
{
    ipu_dev *pDev = _gpstDev;

    *pu64Addr = HAL_IPU_GET(u32DevId, pDev->sr[u32DevId], br32_ro[u32Index], br32_ro[u32Index]);
}

static void _updateBr(ipu_dev_param *pdev_param, int offset, uint32_t u32Addr)
{
    int      index;
    ipu_dev *pDev = _gpstDev;

    if (pdev_param->work_mode == IPU_MULTICORE_MODE)
    {
        for (index = 0; index < 2; index++)
        {
            HAL_IPU_SET(index, pDev->sr[index], br32_ro[offset], br32_ro[offset], u32Addr);
        }
    }
    else
    {
        HAL_IPU_SET(pdev_param->dev_id, pDev->sr[pdev_param->dev_id], br32_ro[offset], br32_ro[offset], u32Addr);
    }
}

void Hal_Ipu_SetIO(ipu_dev_param *pdev_param, uint32_t u32OfflineEntry, uint32_t u32VarBuf, uint32_t u32VarBufStack, IPU_Task_t *pstTask)
{
    uint32_t cnt, i, total;
    uint32_t au32SRBits[64];

    _updateBr(pdev_param, 0, u32OfflineEntry);
    _updateBr(pdev_param, 1, u32VarBuf);
    _updateBr(pdev_param, 2, u32VarBufStack);

    total = pstTask->stInOutTensor.u32InputTensorCount + pstTask->stInOutTensor.u32OutputTensorCount;
    cnt = 0;
    for (i = 0; i < total; i++)
    {
        au32SRBits[cnt++] = pstTask->stInOutTensor.astArrayTensors[i].u32PhyTensorAddr;
    }
    for (i = 0; i < cnt; i++)
    {
        _updateBr(pdev_param, i + 4, au32SRBits[i]);
    }
}

void Hal_Ipu_ConfigL3DmaTcmParam(uint32_t u32DevId, L3DmaTcmParam_t *pstTcmParam) {}

void Hal_Ipu_TurnOnInternalClk(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;

    HAL_IPU_SET(u32DevId, pDev->ipu_global_ctrl[u32DevId], clk_en, clk_en, 0xFFFFFFFF);
}

void Hal_Ipu_EnableDecode(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;

    HAL_IPU_SET(u32DevId, pDev->ipu_ctrl[u32DevId], inst_dec0_ctrl, inst_dec0_en, 1);
}

void Hal_Ipu_DisableDecode(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;

    HAL_IPU_SET(u32DevId, pDev->ipu_ctrl[u32DevId], inst_dec0_ctrl, inst_dec0_en, 0);
}

void Hal_Ipu_DisableIpu(uint32_t u32DevId)
{
    int s32Val = Hal_Get_IpuRegMethod(u32DevId);

    Hal_Setup_IpuRegMethod(u32DevId, E_ACCESS_REG_BY_BIT_FIELD);
    Hal_Setup_IpuRegMethod(u32DevId, s32Val);
}

void Hal_Ipu_MaskDlaIrq(uint32_t u32DevId, long unsigned int ulChipTopBase)
{
    if (u32DevId == 0)
    {
        IPU_CHIPTOP_REG(ulChipTopBase, REG_IPU0_IRQ_MASK_CPU)  = 0xF;
        IPU_CHIPTOP_REG(ulChipTopBase, REG_IPU0_IRQ_MASK_CMDQ) = 0xF;
    }
    else if (u32DevId == 1)
    {
        IPU_CHIPTOP_REG(ulChipTopBase, REG_IPU1_IRQ_MASK_CPU)  = 0xF;
        IPU_CHIPTOP_REG(ulChipTopBase, REG_IPU1_IRQ_MASK_CMDQ) = 0xF;
    }
}

void Hal_Ipu_ConfigIrq(uint32_t u32DevId, long unsigned int ulChipTopBase)
{
    if (u32DevId == 0)
    {
        Hal_Ipu_RingRxMaskAllIrq(0);
        Hal_Ipu_RingRxMaskAllIrq(1);
        Hal_Ipu_RingTxMaskAllIrq();
        Hal_Ipu_RingUnMaskSkipFrameIrq(0);
        Hal_Ipu_RingUnMaskSkipFrameIrq(1);
        Hal_Ipu_RingUnMaskWaitFrameIrq(0);
        Hal_Ipu_RingUnMaskWaitFrameIrq(1);
        Hal_Ipu_RingUnMaskOverFlowIrq(0);
        Hal_Ipu_RingUnMaskOverFlowIrq(1);
        IPU_CHIPTOP_REG(ulChipTopBase, REG_IPU0_IRQ_MASK_CPU)  = 0x1008;
        IPU_CHIPTOP_REG(ulChipTopBase, REG_IPU0_IRQ_MASK_CMDQ) = 0x100A;
    }
    else if (u32DevId == 1)
    {
        IPU_CHIPTOP_REG(ulChipTopBase, REG_IPU1_IRQ_MASK_CPU) = 0x100E;
    }
}

void Hal_Ipu_ChipTopReleaseDla(long unsigned int ulChipTopBase)
{
    IPU_CHIPTOP_REG(ulChipTopBase, REG_IPU_RESET) |= 0x100;
}

void Hal_Ipu_ChipTopResetDla(long unsigned int ulChipTopBase)
{
    IPU_CHIPTOP_REG(ulChipTopBase, REG_IPU_RESET) &= ~0x100;
}

void Hal_Ipu_ChipTopPowerOn(long unsigned int ulChipTopBase)
{
    IPU_CHIPTOP_REG(ulChipTopBase, REG_IPU_CLK_GEN) = 0;
    IPU_CHIPTOP_REG(ulChipTopBase, REG_IPU_MIU_CLK) &= ~0x2;
}

void Hal_Ipu_PowerOnByCore(uint32_t u32DevId, long unsigned int ulChipTopBase)
{
    if (u32DevId == 0)
    {
        IPU_CHIPTOP_REG(ulChipTopBase, REG_IPU0_ISOLATION) &= 0;
        IPU_CHIPTOP_REG(ulChipTopBase, REG_IPU0_CLK) = 1;
    }
    else
    {
        IPU_CHIPTOP_REG(ulChipTopBase, REG_IPU1_ISOLATION) &= 0;
        IPU_CHIPTOP_REG(ulChipTopBase, REG_IPU1_CLK) = 1;
    }
    Hal_Ipu_ConfigIrq(u32DevId, ulChipTopBase);
}

void Hal_Ipu_ChipTopPowerOff(long unsigned int ulChipTopBase)
{
    IPU_CHIPTOP_REG(ulChipTopBase, REG_IPU_MIU_CLK) |= 0x2;
    IPU_CHIPTOP_REG(ulChipTopBase, REG_IPU_CLK_GEN) = 0x101;
}

void Hal_Ipu_PowerOffByCore(uint32_t u32DevId, long unsigned int ulChipTopBase, int DestroyDev)
{
    Hal_Ipu_MaskDlaIrq(u32DevId, ulChipTopBase);
    if (u32DevId == 0)
    {
        IPU_CHIPTOP_REG(ulChipTopBase, REG_IPU0_ISOLATION) = 1;
        IPU_CHIPTOP_REG(ulChipTopBase, REG_IPU0_CLK)       = 0;
    }
    else
    {
        IPU_CHIPTOP_REG(ulChipTopBase, REG_IPU1_ISOLATION) &= 1;
        IPU_CHIPTOP_REG(ulChipTopBase, REG_IPU1_CLK) = 0;
    }
}

void Hal_Ipu_TimerStart(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;
    uint32_t u32TimerRst;

    if (u32DevId == 0)
    {
        u32TimerRst = 0xB;
    }
    else
    {
        u32TimerRst = 0x7;
    }
    HAL_IPU_SET(u32DevId, pDev->sys_ctrl_reg, ipu_timer_sw_rstn_core, ipu_timer_sw_rstn_core, u32TimerRst);
    HAL_IPU_SET(u32DevId, pDev->sys_ctrl_reg, ipu_timer_sw_rstn_core, ipu_timer_sw_rstn_core, 0xF);
}

void Hal_Ipu_MtcmosPowerOn(long unsigned int ulChipTopBase) {}

void Hal_Ipu_MtcmosPowerOff(long unsigned int ulChipTopBase) {}

void Hal_Update_CmdqHandle(void *pHandle)
{
    ipu_dev *pDev = _gpstDev;

    pDev->pPrivate = pHandle;
}

void Hal_Ipu_DisableIsoEn(long unsigned int ulChipTopBase)
{
    IPU_CHIPTOP_REG(ulChipTopBase, REG_IPU_ISO_EN) = 0;
}

void Hal_Ipu_CoreClockOn(uint32_t u32DevId, long unsigned int ulChipTopBase)
{
    if (u32DevId == 0)
    {
        IPU_CHIPTOP_REG(ulChipTopBase, REG_IPU0_CLK) = 1;
    }
    else
    {
        IPU_CHIPTOP_REG(ulChipTopBase, REG_IPU1_CLK) = 1;
    }
}

void Hal_Ipu_CoreClockOff(uint32_t u32DevId, long unsigned int ulChipTopBase)
{
    if (u32DevId == 0)
    {
        IPU_CHIPTOP_REG(ulChipTopBase, REG_IPU0_CLK) = 0;
    }
    else
    {
        IPU_CHIPTOP_REG(ulChipTopBase, REG_IPU1_CLK) = 0;
    }
}

void Hal_Ipu_TopClockOn(long unsigned int ulChipTopBase)
{
    IPU_CHIPTOP_REG(ulChipTopBase, REG_IPU_CLK_GEN) = 0;
}

void Hal_Ipu_TopClockOff(long unsigned int ulChipTopBase)
{
    IPU_CHIPTOP_REG(ulChipTopBase, REG_IPU_CLK_GEN) = 0x101;
}

void Hal_Ipu_TriggerEndTask(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;

    pDev->ipu_core_ctrl[u32DevId]->ipu_cctrl_end_task_prot      = 0;
    pDev->ipu_ctrl[u32DevId]->ipu_ctrl_end_task_prot            = 0;
    pDev->ipu_core_ctrl[u32DevId]->ipu_cctrl_end_task_mode      = 0;
    pDev->ipu_core_ctrl[u32DevId]->ipu_cctrl_end_task_trig_used = 1;
}

void Hal_Ipu_FinishEndTask(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;

    pDev->ipu_core_ctrl[u32DevId]->ipu_cctrl_end_task_done_irq_clr = 1;
    pDev->ipu_ctrl[u32DevId]->ipu_ctrl_end_task_done_irq_clr       = 1;
    pDev->l2mem_ctrl[u32DevId]->slot_line_rst                      = 0xFFFFFFFF;
}

int Hal_Ipu_GetEndTaskIrqStat(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;
    int      s32Status;

    s32Status = HAL_IPU_GET(u32DevId, pDev->ipu_core_ctrl[u32DevId], inst_dec0_irq_status, ipu_cctrl_end_task_done_irq_status);
    return s32Status;
}

int Hal_Ipu_GetEndTaskBusy(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;

    return pDev->ipu_core_ctrl[u32DevId]->ipu_cctrl_end_task_trig;
}

void Hal_Ipu_ForceOneshotDlaIrq2Cmdq(uint32_t u32DevId, long unsigned int ulChipTopBase)
{
    int offset = (u32DevId == 0) ? 0x31 : 0x32;

    IPU_CHIPTOP_REG(ulChipTopBase + REG_IPU_CHIPTOP_BANK, offset << 2) |= 0x40;
    IPU_CHIPTOP_REG(ulChipTopBase + REG_IPU_CHIPTOP_BANK, offset << 2) &= ~0x40;
}

void Hal_Ipu_ForceOneshotDlaIrq2Cpu(uint32_t u32DevId, uint8_t u8Msg, uint8_t u8MsgH)
{
    ipu_dev *pDev    = _gpstDev;
    uint16_t u16Mask = 0x40;
    uint16_t u16MsgH = u8MsgH << 8;

    if (u32DevId == 0)
    {
        IPU_CMDQ_IF(pDev)->MHAL_CMDQ_CmdqPollRegBits(pDev->pPrivate, CMDQ_REG_IPU_IRQ_FORCE, 0, u16Mask, 1);
        IPU_CMDQ_IF(pDev)->MHAL_CMDQ_WriteRegCmdq(pDev->pPrivate, CMDQ_REG_IPU_DONE_MSG, u16MsgH);
        IPU_CMDQ_IF(pDev)->MHAL_CMDQ_WriteRegCmdqMask(pDev->pPrivate, CMDQ_REG_IPU_DONE_MSG, u8Msg, 0xFF);
        IPU_CMDQ_IF(pDev)->MHAL_CMDQ_WriteRegCmdqMask(pDev->pPrivate, CMDQ_REG_IPU_IRQ_FORCE, u16Mask, u16Mask);
    }
}

void Hal_Ipu_ClearOneshotDlaIrq2Cpu(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;

    if (u32DevId == 0)
    {
        IPU_CHIPTOP_REG(pDev->pChiptopBase, REG_IPU0_IRQ_MASK_CPU) &= ~0x40;
    }
}

void Hal_Ipu_SetCmdqIpuDoneStatusH(uint8_t u8MsgH)
{
    ipu_dev *pDev    = _gpstDev;
    uint16_t u16MsgH = u8MsgH << 8;

    IPU_CHIPTOP_REG(pDev->pChiptopBase, REG_IPU_DONE_STATUS) = u16MsgH;
}

uint16_t Hal_Ipu_GetCmdqIpuDoneStatus(void)
{
    ipu_dev *pDev = _gpstDev;

    return IPU_CHIPTOP_REG(pDev->pChiptopBase, REG_IPU_DONE_STATUS);
}

void Hal_Ipu_ClearCmdqIpuDoneStatus(void)
{
    ipu_dev *pDev = _gpstDev;

    IPU_CHIPTOP_REG(pDev->pChiptopBase, REG_IPU_DONE_STATUS) = 0;
    IPU_CHIPTOP_REG(pDev->pChiptopBase, REG_IPU_DONE_CHN)    = 0;
}

void Hal_Ipu_StoreCmdqIpuChnId(uint32_t u32DevId, uint16_t u16ChnId)
{
    ipu_dev *pDev = _gpstDev;

    if (u32DevId == 0)
    {
        IPU_CMDQ_IF(pDev)->MHAL_CMDQ_WriteRegCmdq(pDev->pPrivate, CMDQ_REG_IPU_DONE_CHN, u16ChnId);
    }
}

uint16_t Hal_Ipu_GetCmdqIpuIpuChnId(void)
{
    ipu_dev *pDev = _gpstDev;

    return IPU_CHIPTOP_REG(pDev->pChiptopBase, REG_IPU_DONE_CHN);
}

void Hal_Ipu_StoreCmdqIpuRecord(uint32_t u32DevId, uint16_t u16Record)
{
    ipu_dev *pDev = _gpstDev;

    if (u32DevId == 0)
    {
        IPU_CMDQ_IF(pDev)->MHAL_CMDQ_WriteRegCmdq(pDev->pPrivate, CMDQ_REG_IPU_RECORD, u16Record);
    }
}

int Hal_Ipu_MaskRWReq2Miu(uint32_t u32DevId, long unsigned int ulChipTopBase, int mask)
{
    if (u32DevId == 0)
    {
        IPU_CHIPTOP_REG(ulChipTopBase, REG_MIU_CLIENT_CFG) |= 0x200;
        if (mask)
        {
            IPU_CHIPTOP_REG(ulChipTopBase, REG_MIU_READ_MASK) |= 0x4000;
            IPU_CHIPTOP_REG(ulChipTopBase, REG_MIU_WRITE_MASK) |= 0x4000;
        }
        else
        {
            IPU_CHIPTOP_REG(ulChipTopBase, REG_MIU_READ_MASK) &= ~0x4000;
            IPU_CHIPTOP_REG(ulChipTopBase, REG_MIU_WRITE_MASK) &= ~0x4000;
        }
        IPU_CHIPTOP_REG(ulChipTopBase, REG_MIU_READ_SEL)  = 0x17;
        IPU_CHIPTOP_REG(ulChipTopBase, REG_MIU_WRITE_SEL) = 0x17;
        IPU_CHIPTOP_REG(ulChipTopBase, REG_MIU_CLIENT_CFG) &= ~0x200;
    }
    else
    {
        CamOsPrintf("[%s]do not support core%u\n", __func__, u32DevId);
        return -1;
    }
    return 0;
}

void Hal_Ipu_TryResetIpu(uint32_t u32DevId)
{
    ipu_dev *pDev = _gpstDev;

    pDev->ipu_core_ctrl[u32DevId]->sw_reset_used          = 1;
    pDev->ipu_core_ctrl[u32DevId]->sw_reset_used          = 0;
    pDev->ipu_ctrl[u32DevId]->sw_reset_used               = 1;
    pDev->ipu_ctrl[u32DevId]->sw_reset_used               = 0;
    pDev->dma_para[u32DevId]->sw_reset1                   = 1;
    pDev->dma_para[u32DevId]->sw_reset1                   = 0;
    pDev->dma_para[u32DevId]->sw_reset2                   = 1;
    pDev->dma_para[u32DevId]->sw_reset2                   = 0;
    pDev->ipu_global_ctrl[u32DevId]->ipu_peri_log_sw_reset = 1;
    pDev->ipu_global_ctrl[u32DevId]->ipu_peri_log_sw_reset = 0;
    pDev->ipu_global_ctrl[u32DevId]->mmu_sw_reset          = 1;
    pDev->ipu_global_ctrl[u32DevId]->mmu_sw_reset          = 0;
}

static void _Hal_Ipu_ConfigThreadOpMode(uint32_t u32DevId, uint32_t u32Enable)
{
    ipu_dev *pDev = _gpstDev;

    HAL_IPU_SET(u32DevId, pDev->sys_ctrl_reg, ipu_thread_opmode, ipu_thread_opmode_used, u32Enable);
}

void Hal_Ipu_EnableThreadOpMode(uint32_t u32DevId)
{
    _Hal_Ipu_ConfigThreadOpMode(u32DevId, 1);
}

void Hal_Ipu_DisableThreadOpMode(uint32_t u32DevId)
{
    _Hal_Ipu_ConfigThreadOpMode(u32DevId, 0);
}
