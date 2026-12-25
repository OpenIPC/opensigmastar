#include "cam_os_wrapper.h"
#include "hal_cmdq_reg.h"
#include "hal_cmdq.h"
#include "../../common/hal_common/mhal_common.h"
#include "mhal_cmdq.h"
#include "hal_cmdq_dbg.h"
#include "hal_cmdq_misc.h"
#include "drvcmdq_stat.h"

#define HAL_CMDQ_CTRL(ip)       g_tCmdqDbgParam.g_cmdqCtrl[ip]
#define HAL_CMDQ_GROUP_CTRL(ip) g_tCmdqDbgParam.g_cmdqCtrl[((ip) / HAL_CMDQ_IP_PER_GROUP) * HAL_CMDQ_IP_PER_GROUP]

CmdqDynamicTriggerEvent_t g_stCmdqDynamicTrigEvt[HAL_CMDQ_GROUP_MAX][HAL_CMDQ_TRIG_BUS_MAX];

u32 CmdqReg32R(Reg32_t *reg)
{
    u32 value;

    value = reg->H << 16;
    value |= reg->L;
    return value;
}

void Hal_cmdq_GetBank(halCmdqIpSupport eIpNum, u32 *pu32BankAddr)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    *pu32BankAddr = g_halRegCmdCtlBase[eIpNum] >> 8;
}

void Hal_cmdq_Enable(halCmdqIpSupport eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqEnable, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqEnable) | 0x10000);
    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqToutBaseAmount, g_noJumpTimeout);
}

void Hal_cmdq_EnableTriggerBusSample(halCmdqIpSupport eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqWaitTrig, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqWaitTrig) | 0x40000);
}

void Hal_cmdq_Stop(halCmdqIpSupport eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqEnable, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqEnable) & ~0x10000);
}

void Hal_cmdq_Reset(halCmdqIpSupport eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqEnClkMiu, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqEnClkMiu) & ~0x10000);
    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqEnClkMiu, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqEnClkMiu) | 0x10000);
}

void Hal_cmdq_ResetAll(void)
{
    REG32_W(&HAL_CMDQ_CTRL(0)->cmdqEnable, CmdqReg32R(&HAL_CMDQ_CTRL(0)->cmdqEnable) & ~0x100);
    REG32_W(&HAL_CMDQ_CTRL(0)->cmdqEnable, CmdqReg32R(&HAL_CMDQ_CTRL(0)->cmdqEnable) | 0x100);
}

u8 Hal_cmdq_SetEngineNumber(u32 nCmdqNum)
{
    if (nCmdqNum > HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s CMDQ engine number error(%d)\n", __FUNCTION__, nCmdqNum);
        return 0;
    }

    if (Hal_cmdq_GetEngineNumber() < HAL_CMDQ_IP_MAX)
    {
        REG32_W(&HAL_CMDQ_CTRL(0)->cmdqEnable, CmdqReg32R(&HAL_CMDQ_CTRL(0)->cmdqEnable) | 0x2);
        REG32_W(&HAL_CMDQ_CTRL(0)->cmdqLengthReadMode, CmdqReg32R(&HAL_CMDQ_CTRL(0)->cmdqLengthReadMode) | 0x190D0000);
        REG32_W(&HAL_CMDQ_CTRL(0)->cmdqMaskSetting, CmdqReg32R(&HAL_CMDQ_CTRL(0)->cmdqMaskSetting) | 0x80);
    }
    return 1;
}

u8 Hal_cmdq_GetEngineNumber(void)
{
    return CmdqReg32R(&HAL_CMDQ_CTRL(0)->cmdqEnable) & 0x3;
}

u8 Hal_cmdq_SetMode(halCmdqIpSupport eIpNum, u32 ModeSel)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqTrigMode, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqTrigMode) & ~0x6);
    if (ModeSel == 1)
    {
        CMDQ_DBG(208, CMDQ_DBG_LVL_CMD, "[CMDQ%d] Direct mode\n", eIpNum);
        REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqTrigMode, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqTrigMode));
    }
    else if (ModeSel == 0)
    {
        CMDQ_DBG(215, CMDQ_DBG_LVL_CMD, "[CMDQ%d] Increment mode\n", eIpNum);
        REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqTrigMode, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqTrigMode) | 0x2);
    }
    else if (ModeSel == 4)
    {
        CMDQ_DBG(222, CMDQ_DBG_LVL_CMD, "[CMDQ%d] Ring buffer mode\n", eIpNum);
        REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqTrigMode, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqTrigMode) | 0x4);
    }
    else
    {
        CamOsPrintf("\033[35mHAL_CMDQ_Set_Mode ERROR!! Unknown mode, ModeSel = %d\033[m\n", ModeSel);
        return 0;
    }
    return 1;
}

void Hal_cmdq_SetStartPointer(halCmdqIpSupport eIpNum, u32 StartAddr)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqCmdStPtr, StartAddr);
    CMDQ_DBG(239, CMDQ_DBG_LVL_CMD, "\033[35mset SATRT_ADDR: 0x%x\033[m\n", StartAddr);
}

void Hal_cmdq_SetEndPointer(halCmdqIpSupport eIpNum, u32 EndAddr)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqCmdEndPtr, EndAddr);
    CMDQ_DBG(250, CMDQ_DBG_LVL_CMD, "\033[35mset END_ADDR: 0x%x\033[m\n", EndAddr);
}

void Hal_cmdq_SetTimer(halCmdqIpSupport eIpNum, u32 time)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqPollRatioWaitTime, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqPollRatioWaitTime) | time);
    CMDQ_DBG(262, CMDQ_DBG_LVL_CMD, "\033[35mSet Timer: 0x%X\033[m\n", time);
}

void Hal_cmdq_SetRatio(halCmdqIpSupport eIpNum, u32 Ratio)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqPollRatioWaitTime, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqPollRatioWaitTime) | ((Ratio & 0xFF) << 16));
    CMDQ_DBG(273, CMDQ_DBG_LVL_CMD, "\033[35mSet Ratio: 0x%X\033[m\n", Ratio);
}

void Hal_cmdq_SetTimeout(halCmdqIpSupport eIpNum, u32 nToutAmount, u32 nToutBaseAmount)
{
    u32 nAmount;
    u32 nBaseAmount;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    nAmount = nToutAmount << 24;
    nBaseAmount = nToutBaseAmount & 0xFFFFF;
    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqToutBaseAmount, (CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqToutBaseAmount) & 0xF00000) | nAmount | nBaseAmount);
    CMDQ_DBG(296, CMDQ_DBG_LVL_CMD, "\033[35mSet nToutAmount: 0x%X nToutBaseAmount: 0x%X\033[m\n", nToutAmount, nToutBaseAmount);
}

void Hal_cmdq_SetIsrMsk(halCmdqIpSupport eIpNum, u32 nMakVal)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqIrqMaskIrqForce, (CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqIrqMaskIrqForce) & 0xFFFF) | (nMakVal << 16));
}

u16 Hal_cmdq_GetIsrMsk(halCmdqIpSupport eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    return CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqIrqMaskIrqForce) >> 16;
}

void Hal_cmdq_SetIsrMsk2(halCmdqIpSupport eIpNum, u32 nMakVal)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqIrqMaskIrqForce2, (CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqIrqMaskIrqForce2) & 0xFFFF) | (nMakVal << 16));
}

void Hal_cmdq_ResetSoftInterrupt(halCmdqIpSupport eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqSwTrigCapSelIrqClr, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqSwTrigCapSelIrqClr) | 0xFFFF);
}

u8 Hal_cmdq_ReadIdleDone(halCmdqIpSupport eIpNum)
{
    u32 nIrqStat;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    nIrqStat = CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqRawIrqFinalIrq);
    return (nIrqStat & 0x18000000) ? 1 : 0;
}

s32 Hal_cmdq_EnableIdleNotify(halCmdqIpSupport eIpNum, u8 enable)
{
    u32 nMakVal;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return -1;
    }

    nMakVal = enable ? 0xF7FF : 0xFFFF;
    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqIrqMaskIrqForce2, (CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqIrqMaskIrqForce2) & 0xFFFF) | (nMakVal << 16));
    return 0;
}

s32 Hal_cmdq_ReadFinalIrq2(halCmdqIpSupport eIpNum, u16 *pValue)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return -1;
    }

    *pValue = CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqRawIrqFinalIrq2) & 0xFFFF;
    return 0;
}

s32 Hal_cmdq_ByIdClrGroupIrq2(halCmdqIpSupport eIpNum)
{
    u32 i;
    u32 nGroup;
    u32 value;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return -1;
    }

    nGroup = eIpNum / HAL_CMDQ_IP_PER_GROUP;
    for (i = nGroup * HAL_CMDQ_IP_PER_GROUP; i < (nGroup + 1) * HAL_CMDQ_IP_PER_GROUP; i++)
    {
        value = CmdqReg32R(&HAL_CMDQ_CTRL(i)->cmdqSwTrigCapSelIrqClr2);
        value = (value & 0xFFFF0000) | 0x800;
        REG32_W(&HAL_CMDQ_CTRL(i)->cmdqSwTrigCapSelIrqClr2, value);
    }
    return 0;
}

void Hal_cmdq_ClearIrqByFlag(halCmdqIpSupport eIpNum, u16 u16IRQ)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    if (u16IRQ & 0x200)
    {
        REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqFrom0x15To0x14, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqFrom0x15To0x14) | 0x1);
    }
    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqSwTrigCapSelIrqClr, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqSwTrigCapSelIrqClr) | u16IRQ);
}

u32 Hal_cmdq_ReadIrqStatus(halCmdqIpSupport eIpNum)
{
    u32 nIrqStat;
    u32 nRtnStatus;
    u32 nErrCmd;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    nIrqStat = CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqRawIrqFinalIrq);
    nRtnStatus = nIrqStat >> 16;
    if (nRtnStatus & 0x100)
    {
        nErrCmd = (CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqToutIrqCmd) >> 16) & 0xFF;
        if (nErrCmd == 0xB0)
        {
            nRtnStatus |= 0x10000;
        }
        else if (nErrCmd == 0x30)
        {
            nRtnStatus |= 0x20000;
        }
        else if (nErrCmd == 0x20)
        {
            nRtnStatus |= 0x40000;
        }
        else if (nErrCmd == 0x10)
        {
            nRtnStatus |= 0x80000;
        }
    }
    else if (nRtnStatus & 0x200)
    {
        nErrCmd = (CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqFrom0x1fTo0x12[0]) >> 16) & 0x3;
        if (nErrCmd == 1)
        {
            nRtnStatus |= 0x100000;
        }
        else if (nErrCmd == 2)
        {
            nRtnStatus |= 0x200000;
        }
        else if (nErrCmd == 3)
        {
            nRtnStatus |= 0x300000;
        }
    }
    return nRtnStatus;
}

u32 Hal_cmdq_ReadFinalIrqStatus(halCmdqIpSupport eIpNum)
{
    u32 nIrqStat;
    u32 nRtnStatus;
    u32 nErrCmd;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    nIrqStat = CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqRawIrqFinalIrq);
    nRtnStatus = nIrqStat & 0xFFFF;
    if (nRtnStatus & 0x100)
    {
        nErrCmd = (CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqToutIrqCmd) >> 16) & 0xFF;
        if (nErrCmd == 0xB0)
        {
            nRtnStatus |= 0x10000;
        }
        else if (nErrCmd == 0x30)
        {
            nRtnStatus |= 0x20000;
        }
        else if (nErrCmd == 0x20)
        {
            nRtnStatus |= 0x40000;
        }
        else if (nErrCmd == 0x10)
        {
            nRtnStatus |= 0x80000;
        }
    }
    else if (nRtnStatus & 0x200)
    {
        nErrCmd = (CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqFrom0x1fTo0x12[0]) >> 16) & 0x3;
        if (nErrCmd == 1)
        {
            nRtnStatus |= 0x100000;
        }
        else if (nErrCmd == 2)
        {
            nRtnStatus |= 0x200000;
        }
        else if (nErrCmd == 3)
        {
            nRtnStatus |= 0x300000;
        }
    }
    return nRtnStatus;
}

void Hal_cmdq_Start(halCmdqIpSupport eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqTrigMode, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqTrigMode) | 0x20000);
}

void Hal_cmdq_PrintAll(halCmdqIpSupport eIpNum)
{
    CamOsPrintf("*************************************************************\n");
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqEnable, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqEnable));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqTrigMode, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqTrigMode));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqCmdStPtr, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqCmdStPtr));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqCmdEndPtr, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqCmdEndPtr));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqSwWrMiWadr, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqSwWrMiWadr));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqRdMiRadr, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqRdMiRadr));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqBufRadrWadr, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqBufRadrWadr));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqFrom0x0fTo0x0e, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqFrom0x0fTo0x0e));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqLengthReadMode, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqLengthReadMode));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqMaskSetting, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqMaskSetting));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqWaitTrig, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqWaitTrig));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqForceSkip, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqForceSkip));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqToutBaseAmount, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqToutBaseAmount));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqCmdModeEnable, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqCmdModeEnable));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqOneStepTrig, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqOneStepTrig));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqCmdReplaceDat2and3, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqCmdReplaceDat2and3));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqEnClkMiu, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqEnClkMiu));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqDebugSel, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqDebugSel));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqDmaStateRbCmd, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqDmaStateRbCmd));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqCmdSelDecodeState, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqCmdSelDecodeState));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqRawIrqFinalIrq, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqRawIrqFinalIrq));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqIrqMaskIrqForce, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqIrqMaskIrqForce));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqSwTrigCapSelIrqClr, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqSwTrigCapSelIrqClr));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqPollRatioWaitTime, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqPollRatioWaitTime));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqCmdPtrVld, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqCmdPtrVld));
    CamOsPrintf("tb final irq = 0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqRoundRobinWeight01, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqRoundRobinWeight01));
    CamOsPrintf("tb irq force = 0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqRoundRobinWeight23, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqRoundRobinWeight23));
    CamOsPrintf("tb irq clr = 0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqPtsCounter, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqPtsCounter));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqHwDummy, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqHwDummy));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqDummy, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqDummy));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&HAL_CMDQ_CTRL(eIpNum)->cmdqDummy, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqDummy));
}

u32 Hal_cmdq_ReadDummyRegister(halCmdqIpSupport eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    return CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqDummy) & 0xFFFF;
}

s32 Hal_cmdq_WriteDummyRegister(halCmdqIpSupport eIpNum, u32 DummyValue)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return -1;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqDummy, (CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqDummy) & 0x0) | DummyValue);
    return 0;
}

s32 Hal_cmdq_ClearHwDummyRegister(halCmdqIpSupport eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return -1;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqHwDummy, 0);
    return 0;
}

u32 Hal_cmdq_GetDummyRegisterRiuAddr(halCmdqIpSupport eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    return g_halRegCmdCtlBase[eIpNum] | 0xF0;
}

u32 Hal_cmdq_GetDummy2RegisterRiuAddr(halCmdqIpSupport eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    return g_halRegCmdCtlBase[eIpNum] | 0xEE;
}

u32 Hal_cmdq_GetCmdqRiuAddr(halCmdqIpSupport eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    return g_halRegCmdCtlBase[eIpNum];
}

u32 Hal_cmdq_ErrorCommand(halCmdqIpSupport eIpNum, u32 select_bit)
{
    u32 regValue;
    u32 nIndex;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    nIndex = eIpNum % HAL_CMDQ_IP_PER_GROUP;
    REG32_W(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqFrom0x15To0x14, CmdqReg32R(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqFrom0x15To0x14) | 0x10000);
    REG32_W(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqFrom0x3fTo0x3e, nIndex);
    REG32_W(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqFrom0x3fTo0x3e, nIndex | 0x10000);
    REG32_W(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqCmdSelDecodeState, select_bit);
    regValue = CmdqReg32R(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqDmaStateRbCmd) & 0xFFFF;
    REG32_W(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqFrom0x15To0x14, CmdqReg32R(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqFrom0x15To0x14) & ~0x10000);
    return regValue;
}

void Hal_cmdq_WritePointer(halCmdqIpSupport eIpNum, u32 Write_value)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqSwWrMiWadr, Write_value);
}

u32 Hal_cmdq_ReadPointer(halCmdqIpSupport eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqTrigMode, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqTrigMode) | 0x1000000);
    return CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqRdMiRadr);
}

u32 Hal_cmdq_BuffReadPointer(halCmdqIpSupport eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    return CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqBufRadrWadr);
}

void Hal_cmdq_SetSkipInvalidCmd(halCmdqIpSupport eIpNum, u8 bEn)
{
    u32 value;
    u16 reg_H;
    u16 reg_L;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    value = CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqFrom0x15To0x14);
    reg_H = value >> 16;
    reg_L = value & 0xFFFF;
    if (bEn)
    {
        reg_H |= 0x100;
    }
    else
    {
        reg_H &= ~0x100;
    }
    HAL_CMDQ_CTRL(eIpNum)->cmdqFrom0x15To0x14.H = reg_H;
    HAL_CMDQ_CTRL(eIpNum)->cmdqFrom0x15To0x14.L = reg_L;
}

void Hal_cmdq_Reset2(halCmdqIpSupport eIpNum, u8 high)
{
    u32 value;
    u16 reg_H;
    u16 reg_L;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    value = CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqEnClkMiu);
    reg_H = value >> 16;
    reg_L = value & 0xFFFF;
    if (high)
    {
        reg_H |= 0x1;
    }
    else
    {
        reg_H &= ~0x1;
    }
    HAL_CMDQ_CTRL(eIpNum)->cmdqEnClkMiu.H = reg_H;
    HAL_CMDQ_CTRL(eIpNum)->cmdqEnClkMiu.L = reg_L;
}

u32 Hal_cmdq_GetHWDummyRegAddr(halCmdqIpSupport eIpNum)
{
    return g_halRegCmdCtlBase[eIpNum] + 0xEE;
}

u32 Hal_cmdq_GetSWDummyRegAddr(halCmdqIpSupport eIpNum)
{
    return g_halRegCmdCtlBase[eIpNum] + 0xF0;
}

u8 Hal_cmdq_GetRegBridge(halCmdqIpSupport eIpNum, u8 bOneByteMode, u32 *nRegAddr, u16 *nRegVal)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    *nRegAddr = g_halRegCmdCtlBase[eIpNum] | 0x40;
    if (bOneByteMode)
    {
        *nRegVal = 0xC7;
    }
    else
    {
        *nRegVal = 0xFF;
    }
    return 1;
}

void Hal_cmdq_SetWeight(halCmdqIpSupport eIpNum, u32 nWeight)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    if (!(CmdqReg32R(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight01) & 0x1))
    {
        REG32_W(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight01, CmdqReg32R(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight01) | 0x1);
    }

    switch (eIpNum % HAL_CMDQ_IP_PER_GROUP)
    {
        case 0:
            REG32_W(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight01, CmdqReg32R(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight01) | ((nWeight & 0xF) << 16));
            break;
        case 1:
            REG32_W(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight01, CmdqReg32R(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight01) | ((nWeight & 0xF) << 24));
            break;
        case 2:
            REG32_W(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight23, CmdqReg32R(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight23) | (nWeight & 0xF));
            break;
        case 3:
            REG32_W(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight23, CmdqReg32R(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight23) | ((nWeight & 0xF) << 8));
            break;
    }
}

s32 Hal_cmdq_ReleaseTrigBus(halCmdqIpSupport eIpNum)
{
    int i;
    int group = (int)eIpNum / HAL_CMDQ_IP_PER_GROUP;

    for (i = 0; i < HAL_CMDQ_TRIG_BUS_MAX; i++)
    {
        if (g_stCmdqDynamicTrigEvt[group][i].nDyTrigCmdqId == eIpNum && g_stCmdqDynamicTrigEvt[group][i].bDyTrigUsed)
        {
            g_stCmdqDynamicTrigEvt[group][i].bDyTrigUsed = 0;
        }
    }
    return 0;
}

u8 *Hal_cmdq_GetTrigEventStr(halCmdqIpSupport eIpNum, u32 u32TrigBit)
{
    static u8 aErrStr[16] = "Unknown ERR !";
    int i;
    int group;

    if (u32TrigBit >= HAL_CMDQ_TRIG_BUS_MAX)
    {
        CamOsPrintf("%s TrigBit Para is error ! eIpNum=%d, u32TrigBit=%d\n", __FUNCTION__, eIpNum, u32TrigBit);
        return aErrStr;
    }
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s nCmdqId is error ! eIpNum=%d\n", __FUNCTION__, eIpNum);
        return aErrStr;
    }

    group = (int)eIpNum / HAL_CMDQ_IP_PER_GROUP;
    if (!g_stCmdqDynamicTrigEvt[group][u32TrigBit].bDyTrigUsed)
    {
        CamOsPrintf("%s bDyTrigUsed is not used ! eIpNum=%d, bDyTrigUsed=%d\n", __FUNCTION__, eIpNum,
                    g_stCmdqDynamicTrigEvt[group][u32TrigBit].bDyTrigUsed);
        return aErrStr;
    }
    if (g_stCmdqDynamicTrigEvt[group][u32TrigBit].nDyTrigCmdqId != eIpNum)
    {
        CamOsPrintf("%s eIpNum != nDyTrigCmdqId, eIpNum=%d, nDyTrigCmdqId=%d\n", __FUNCTION__, eIpNum,
                    g_stCmdqDynamicTrigEvt[group][u32TrigBit].nDyTrigCmdqId);
        return aErrStr;
    }

    for (i = 0; i < HAL_CMDQ_TRIG_EVT_MAX; i++)
    {
        if (g_stCmdMappingTrigEvt[i].eMapTrigEvnt == g_stCmdqDynamicTrigEvt[group][u32TrigBit].eDyTrigEvnt)
        {
            return (u8 *)g_stCmdMappingTrigEvt[i].nMapStr;
        }
    }
    CamOsPrintf("%s Can't find eMapTrigEvnt, eIpNum=%d, eDyTrigEvnt=%d\n", __FUNCTION__, eIpNum,
                g_stCmdqDynamicTrigEvt[group][u32TrigBit].eDyTrigEvnt);
    return aErrStr;
}

void Hal_cmdq_PrintfTrigEvent(void)
{
    int i;
    int group;

    CamOsPrintf("\n");
    for (group = 0; group < HAL_CMDQ_GROUP_MAX; group++)
    {
        CamOsPrintf("--- GROUP %d\n", group);
        for (i = 0; i < HAL_CMDQ_TRIG_BUS_MAX; i++)
        {
            CamOsPrintf("[%d]\t id = %d\t used = %d\t evt = %d\t bitmask = %d\t\n", i,
                        g_stCmdqDynamicTrigEvt[group][i].nDyTrigCmdqId, g_stCmdqDynamicTrigEvt[group][i].bDyTrigUsed,
                        g_stCmdqDynamicTrigEvt[group][i].eDyTrigEvnt, g_stCmdqDynamicTrigEvt[group][i].nDyTrigBitMask);
        }
    }
}

int Hal_cmdq_GetDyTrigEventUsedNum(int group)
{
    int i;
    int num = 0;

    if (group >= HAL_CMDQ_GROUP_MAX)
    {
        CamOsPrintf("%s error, group = %d\n", __FUNCTION__, group);
        return -1;
    }
    for (i = 0; i < HAL_CMDQ_TRIG_BUS_MAX; i++)
    {
        if (g_stCmdqDynamicTrigEvt[group][i].bDyTrigUsed)
        {
            num++;
        }
    }
    return num;
}

int Hal_cmdq_GetPhyTrigEvnt(halCmdqIpSupport eIpNum, u8 EnumTrigEvnt)
{
    int i;
    int j;
    int group;
    int trigBusSelBankIpNum;
    int trigBusRegIdx;
    int trigBusRegShift;
    u32 hwTrigEvent;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    group = eIpNum / HAL_CMDQ_IP_PER_GROUP;
    if (Hal_cmdq_GetDyTrigEventUsedNum(group) != HAL_CMDQ_TRIG_EVT_MAX)
    {
        for (i = 0; i < HAL_CMDQ_TRIG_EVT_MAX; i++)
        {
            g_stCmdqDynamicTrigEvt[group][i].nDyTrigCmdqId = eIpNum;
            g_stCmdqDynamicTrigEvt[group][i].bDyTrigUsed = 1;
            g_stCmdqDynamicTrigEvt[group][i].eDyTrigEvnt = g_stCmdMappingTrigEvt[i].eMapTrigEvnt;
            g_stCmdqDynamicTrigEvt[group][i].nDyTrigBitMask = 1 << i;
        }
    }

    for (i = 0; i < HAL_CMDQ_TRIG_BUS_MAX; i++)
    {
        if (g_stCmdqDynamicTrigEvt[group][i].eDyTrigEvnt == EnumTrigEvnt && g_stCmdqDynamicTrigEvt[group][i].bDyTrigUsed)
        {
            g_stCmdqDynamicTrigEvt[group][i].nDyTrigCmdqId = eIpNum;
            return g_stCmdqDynamicTrigEvt[group][i].nDyTrigBitMask;
        }
    }

    for (i = 0; i < HAL_CMDQ_TRIG_BUS_MAX; i++)
    {
        if (!g_stCmdqDynamicTrigEvt[group][i].bDyTrigUsed)
        {
            for (j = 0; j < HAL_CMDQ_TRIG_EVT_MAX; j++)
            {
                if (g_stCmdMappingTrigEvt[j].eMapTrigEvnt == EnumTrigEvnt)
                {
                    hwTrigEvent = j;
                    trigBusSelBankIpNum = group * HAL_CMDQ_IP_PER_GROUP;
                    trigBusRegIdx = i / 4;
                    trigBusRegShift = (i % 4) * 8;
                    REG32_W(&HAL_CMDQ_CTRL(trigBusSelBankIpNum)->cmdqTrigBusSel[trigBusRegIdx],
                            CmdqReg32R(&HAL_CMDQ_CTRL(trigBusSelBankIpNum)->cmdqTrigBusSel[trigBusRegIdx])
                                & ~(0x3F << trigBusRegShift));
                    REG32_W(&HAL_CMDQ_CTRL(trigBusSelBankIpNum)->cmdqTrigBusSel[trigBusRegIdx],
                            CmdqReg32R(&HAL_CMDQ_CTRL(trigBusSelBankIpNum)->cmdqTrigBusSel[trigBusRegIdx])
                                | (hwTrigEvent << trigBusRegShift));
                    g_stCmdqDynamicTrigEvt[group][i].nDyTrigCmdqId = eIpNum;
                    g_stCmdqDynamicTrigEvt[group][i].bDyTrigUsed = 1;
                    g_stCmdqDynamicTrigEvt[group][i].eDyTrigEvnt = EnumTrigEvnt;
                    g_stCmdqDynamicTrigEvt[group][i].nDyTrigBitMask = 1 << i;
                    return g_stCmdqDynamicTrigEvt[group][i].nDyTrigBitMask;
                }
            }
            CamOsPrintf("%s Trig Event is not supported ! eIpNum=%d, EnumTrigEvnt=%d\n", __FUNCTION__, eIpNum,
                        EnumTrigEvnt);
            return -1;
        }
    }
    CamOsPrintf("%s Trig bus is not available ! eIpNum=%d, EnumTrigEvnt=%d\n", __FUNCTION__, eIpNum, EnumTrigEvnt);
    return -1;
}

int Hal_cmdq_EnableRunCmdInt(halCmdqIpSupport eIpNum, u8 bEn)
{
    u32 nMakVal;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return -1;
    }

    nMakVal = bEn ? 0 : (0xF0 << 16);
    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqIrqMaskIrqForce,
            (CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqIrqMaskIrqForce) & ~(0xF0 << 16)) | nMakVal);
    return 0;
}

s32 Hal_cmdq_SetImiMode(halCmdqIpSupport eIpNum, u8 bEn)
{
    if (eIpNum != 0)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return -1;
    }

    if (bEn)
    {
        REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqLengthReadMode, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqLengthReadMode) | 0x10);
    }
    else
    {
        REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqLengthReadMode, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqLengthReadMode) & ~0x10);
    }
    return 0;
}

void Hal_cmdq_ResetPtsFifo(halCmdqIpSupport eIpNum)
{
    u32 value;
    u16 reg_H;
    u16 reg_L;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    value = CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqPtsFifoCtrl);
    reg_H = value >> 16;
    reg_L = value & 0xFFFF;
    reg_L |= 0x1;
    HAL_CMDQ_CTRL(eIpNum)->cmdqPtsFifoCtrl.H = reg_H;
    HAL_CMDQ_CTRL(eIpNum)->cmdqPtsFifoCtrl.L = reg_L;
}

void Hal_cmdq_EnablePtsCounter(halCmdqIpSupport eIpNum)
{
    REG32_W(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight23, CmdqReg32R(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight23) | 0x10000);
}

u32 Hal_cmdq_GetPtsCounterVal(halCmdqIpSupport eIpNum)
{
    REG32_W(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight23, CmdqReg32R(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight23) | 0x1000000);
    return CmdqReg32R(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqPtsCounter);
}

s32 Hal_cmdq_GetPtsFifoItem(halCmdqIpSupport eIpNum, u32 *pu32Pts, u8 *pu8FrameIdx)
{
    u32 value;
    u32 bEmpty;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return -1;
    }

    value = CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqPtsFifoCtrl);
    bEmpty = value & 0x10000;
    if (!bEmpty)
    {
        *pu8FrameIdx = value >> 24;
        *pu32Pts = CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqPtsFifoValue);
    }
    return !bEmpty;
}

s32 Hal_cmdq_PopPtsFifoItem(halCmdqIpSupport eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return -1;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqPtsFifoCtrl, CmdqReg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqPtsFifoCtrl) | 0x100);
    return 0;
}

u32 Hal_cmdq_GetFrameIdxRegisterRiuAddr(halCmdqIpSupport eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    return g_halRegCmdCtlBase[eIpNum] | 0xB4;
}
