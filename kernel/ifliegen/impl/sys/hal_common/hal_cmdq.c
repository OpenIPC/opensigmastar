#include "cam_os_wrapper.h"
#include "hal_cmdq_reg.h"
#include "hal_cmdq.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "hal_cmdq_dbg.h"
#include "hal_cmdq_misc.h"
#include "drv_cmdq_stat.h"
#include "hal_cmdq_platform.h"
#include "sys_macros.h"

extern unsigned int g_noJumpTimeout;

u8 HAL_CMDQ_GetEngineNumber(void);

#define HAL_CMDQ_CTRL(ip)       g_tCmdqDbgParam.pastCmdqCtrl[ip]
#define HAL_CMDQ_GROUP_CTRL(ip) g_tCmdqDbgParam.pastCmdqCtrl[((ip) / HAL_CMDQ_IP_PER_GROUP) * HAL_CMDQ_IP_PER_GROUP]

HAL_CMDQ_DynamicTriggerEvent_t g_stCmdqDynamicTrigEvt[HAL_CMDQ_GROUP_MAX][HAL_CMDQ_TRIG_BUS_MAX];

u32 HAL_CMDQ_Reg32R(Reg32_t *reg)
{
    u32 value;

    value = reg->H << 16;
    value |= reg->L;
    return value;
}

void HAL_CMDQ_GetBank(HAL_CMDQ_IP_SUPPORT eIpNum, u32 *pu32BankAddr)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    *pu32BankAddr = g_halRegCmdCtlBase[eIpNum] >> 8;
}

void HAL_CMDQ_Enable(HAL_CMDQ_IP_SUPPORT eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqEnable, HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqEnable) | 0x10000);
    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqToutBaseAmount, g_noJumpTimeout);
}

void HAL_CMDQ_Stop(HAL_CMDQ_IP_SUPPORT eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqEnable, HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqEnable) & ~0x10000);
}

void HAL_CMDQ_Reset(HAL_CMDQ_IP_SUPPORT eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqEnClkMiu, HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqEnClkMiu) & ~0x10000);
    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqEnClkMiu, HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqEnClkMiu) | 0x10000);
    HAL_CMDQ_PLATFORM_WaitClkReady(eIpNum, g_tCmdqDbgParam.astDrvCmdPriv[eIpNum].nCmdqRiuBase);
}

void HAL_CMDQ_ResetAll(void)
{
    int i;
    u32 u32GroupMainChn;

    for (i = 0; i < HAL_CMDQ_GROUP_MAX; i++)
    {
        u32GroupMainChn = i * HAL_CMDQ_IP_PER_GROUP;
        REG32_W(&HAL_CMDQ_CTRL(u32GroupMainChn)->cmdqEnable, HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(u32GroupMainChn)->cmdqEnable) & ~0x100);
        REG32_W(&HAL_CMDQ_CTRL(u32GroupMainChn)->cmdqEnable, HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(u32GroupMainChn)->cmdqEnable) | 0x100);
    }
}

u8 HAL_CMDQ_SetEngineNumber(u32 nCmdqNum)
{
    int i;
    u32 u32GroupMainChn;

    if (nCmdqNum > HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s CMDQ engine number error(%d)\n", __FUNCTION__, nCmdqNum);
        return 0;
    }

    if (HAL_CMDQ_GetEngineNumber() < HAL_CMDQ_IP_MAX)
    {
        for (i = 0; i < HAL_CMDQ_GROUP_MAX; i++)
        {
            u32GroupMainChn = i * HAL_CMDQ_IP_PER_GROUP;
            REG32_W(&HAL_CMDQ_CTRL(u32GroupMainChn)->cmdqEnable, HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(u32GroupMainChn)->cmdqEnable) | 0x2);
            REG32_W(&HAL_CMDQ_CTRL(u32GroupMainChn)->cmdqLengthReadMode, HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(u32GroupMainChn)->cmdqLengthReadMode) | 0x190D0000);
            REG32_W(&HAL_CMDQ_CTRL(u32GroupMainChn)->cmdqMaskSetting, HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(u32GroupMainChn)->cmdqMaskSetting) | 0x80);
        }
    }
    return 1;
}

u8 HAL_CMDQ_GetEngineNumber(void)
{
    int i;
    u8 u8EngineNum = 0;
    u32 u32GroupMainChn;

    for (i = 0; i < HAL_CMDQ_GROUP_MAX; i++)
    {
        u32GroupMainChn = i * HAL_CMDQ_IP_PER_GROUP;
        u8EngineNum += HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(u32GroupMainChn)->cmdqEnable) & 0x3;
    }
    return u8EngineNum;
}

u8 HAL_CMDQ_SetMode(HAL_CMDQ_IP_SUPPORT eIpNum, u32 ModeSel)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqTrigMode, HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqTrigMode) & ~0x6);
    if (ModeSel == 1)
    {
        CMDQ_DBG(276, CMDQ_DBG_LVL_CMD, "[CMDQ%d] Direct mode\n", eIpNum);
        REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqTrigMode, HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqTrigMode));
    }
    else if (ModeSel == 0)
    {
        CMDQ_DBG(284, CMDQ_DBG_LVL_CMD, "[CMDQ%d] Increment mode\n", eIpNum);
        REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqTrigMode, HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqTrigMode) | 0x2);
    }
    else if (ModeSel == 4)
    {
        CMDQ_DBG(292, CMDQ_DBG_LVL_CMD, "[CMDQ%d] Ring buffer mode\n", eIpNum);
        REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqTrigMode, HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqTrigMode) | 0x4);
    }
    else
    {
        CamOsPrintf("\033[35mHAL_CMDQ_Set_Mode ERROR!! Unknown mode, ModeSel = %d\033[m\n", ModeSel);
        return 0;
    }
    return 1;
}

void HAL_CMDQ_SetStartPointer(HAL_CMDQ_IP_SUPPORT eIpNum, u32 StartAddr)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqCmdStPtr, StartAddr);
    CMDQ_DBG(310, CMDQ_DBG_LVL_CMD, "\033[35mset SATRT_ADDR: 0x%x\033[m\n", StartAddr);
}

void HAL_CMDQ_SetEndPointer(HAL_CMDQ_IP_SUPPORT eIpNum, u32 EndAddr)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqCmdEndPtr, EndAddr);
    CMDQ_DBG(321, CMDQ_DBG_LVL_CMD, "\033[35mset END_ADDR: 0x%x\033[m\n", EndAddr);
}

void HAL_CMDQ_SetTimer(HAL_CMDQ_IP_SUPPORT eIpNum, u32 time)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqPollRatioWaitTime, HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqPollRatioWaitTime) | time);
    CMDQ_DBG(334, CMDQ_DBG_LVL_CMD, "\033[35mSet Timer: 0x%X\033[m\n", time);
}

void HAL_CMDQ_SetRatio(HAL_CMDQ_IP_SUPPORT eIpNum, u32 Ratio)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqPollRatioWaitTime, HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqPollRatioWaitTime) | ((Ratio & 0xFF) << 16));
    CMDQ_DBG(346, CMDQ_DBG_LVL_CMD, "\033[35mSet Ratio: 0x%X\033[m\n", Ratio);
}

void HAL_CMDQ_SetTimeout(HAL_CMDQ_IP_SUPPORT eIpNum, u32 nToutAmount, u32 nToutBaseAmount)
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
    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqToutBaseAmount, (HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqToutBaseAmount) & 0xF00000) | nAmount | nBaseAmount);
    CMDQ_DBG(371, CMDQ_DBG_LVL_CMD, "\033[35mSet nToutAmount: 0x%X nToutBaseAmount: 0x%X\033[m\n", nToutAmount, nToutBaseAmount);
}

void HAL_CMDQ_SetIsrMsk(HAL_CMDQ_IP_SUPPORT eIpNum, u32 nMakVal)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqIrqMaskIrqForce, (HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqIrqMaskIrqForce) & 0xFFFF) | (nMakVal << 16));
}

u16 HAL_CMDQ_GetIsrMsk(HAL_CMDQ_IP_SUPPORT eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    return HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqIrqMaskIrqForce) >> 16;
}

void HAL_CMDQ_SetIsrMsk2(HAL_CMDQ_IP_SUPPORT eIpNum, u32 nMakVal)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqIrqMaskIrqForce2, (HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqIrqMaskIrqForce2) & 0xFFFF) | (nMakVal << 16));
}

void HAL_CMDQ_ResetSoftInterrupt(HAL_CMDQ_IP_SUPPORT eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqSwTrigCapSelIrqClr, HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqSwTrigCapSelIrqClr) | 0xFFFF);
}

u8 HAL_CMDQ_ReadIdleDone(HAL_CMDQ_IP_SUPPORT eIpNum)
{
    u32 nIrqStat;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    nIrqStat = HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqRawIrqFinalIrq);
    return (nIrqStat & 0x18000000) ? 1 : 0;
}

s32 HAL_CMDQ_EnableIdleNotify(HAL_CMDQ_IP_SUPPORT eIpNum, u8 enable)
{
    u32 nMakVal;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return -1;
    }

    nMakVal = enable ? 0xF7FF : 0xFFFF;
    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqIrqMaskIrqForce2, (HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqIrqMaskIrqForce2) & 0xFFFF) | (nMakVal << 16));
    return 0;
}

s32 HAL_CMDQ_ReadFinalIrq2(HAL_CMDQ_IP_SUPPORT eIpNum, u16 *pValue)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return -1;
    }

    *pValue = HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqRawIrqFinalIrq2) & 0xFFFF;
    return 0;
}

s32 HAL_CMDQ_ByIdClrGroupIrq2(HAL_CMDQ_IP_SUPPORT eIpNum)
{
    u32 value;
    int i, startId;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return -1;
    }

    startId = eIpNum / HAL_CMDQ_IP_PER_GROUP * HAL_CMDQ_IP_PER_GROUP;
    for (i = startId; i < startId + HAL_CMDQ_IP_PER_GROUP; i++)
    {
        value = HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(i)->cmdqSwTrigCapSelIrqClr2);
        value = (value & 0xFFFF0000) | 0x800;
        REG32_W(&HAL_CMDQ_CTRL(i)->cmdqSwTrigCapSelIrqClr2, value);
    }
    return 0;
}

void HAL_CMDQ_ClearIrqByFlag(HAL_CMDQ_IP_SUPPORT eIpNum, u16 u16IRQ)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    if (u16IRQ & 0x200)
    {
        REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqInvalidCmdIntClr, HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqInvalidCmdIntClr) | 0x1);
    }
    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqSwTrigCapSelIrqClr, HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqSwTrigCapSelIrqClr) | u16IRQ);
}

u32 HAL_CMDQ_ReadIrqStatus(HAL_CMDQ_IP_SUPPORT eIpNum)
{
    u32 nIrqStat;
    u32 nRtnStatus;
    u32 nErrCmd;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    nIrqStat = HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqRawIrqFinalIrq);
    nRtnStatus = nIrqStat >> 16;
    if (nRtnStatus & 0x100)
    {
        nErrCmd = (HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqToutIrqCmd) >> 16) & 0xFF;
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
        nErrCmd = (HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqVldRiuAdr) >> 16) & 0x3;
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

u32 HAL_CMDQ_ReadFinalIrqStatus(HAL_CMDQ_IP_SUPPORT eIpNum)
{
    u32 nIrqStat;
    u32 nRtnStatus;
    u32 nErrCmd;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    nIrqStat = HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqRawIrqFinalIrq);
    nRtnStatus = nIrqStat & 0xFFFF;
    if (nRtnStatus & 0x100)
    {
        nErrCmd = (HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqToutIrqCmd) >> 16) & 0xFF;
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
        nErrCmd = (HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqVldRiuAdr) >> 16) & 0x3;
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

void HAL_CMDQ_Start(HAL_CMDQ_IP_SUPPORT eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqTrigMode, HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqTrigMode) | 0x20000);
}

u32 HAL_CMDQ_ReadDummyRegister(HAL_CMDQ_IP_SUPPORT eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    return HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqDummy) & 0xFFFF;
}

s32 HAL_CMDQ_WriteDummyRegister(HAL_CMDQ_IP_SUPPORT eIpNum, u32 DummyValue)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return -1;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqDummy, (HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqDummy) & 0x0) | DummyValue);
    return 0;
}

u32 HAL_CMDQ_GetDummyRegisterRiuAddr(HAL_CMDQ_IP_SUPPORT eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    return g_halRegCmdCtlBase[eIpNum] | 0xF0;
}

u32 HAL_CMDQ_GetDummy2RegisterRiuAddr(HAL_CMDQ_IP_SUPPORT eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    return g_halRegCmdCtlBase[eIpNum] | 0xEE;
}

u32 HAL_CMDQ_GetCmdqRiuAddr(HAL_CMDQ_IP_SUPPORT eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    return g_halRegCmdCtlBase[eIpNum];
}

u32 HAL_CMDQ_ErrorCommand(HAL_CMDQ_IP_SUPPORT eIpNum, u32 select_bit)
{
    u32 regValue;
    u32 nGroup;
    u32 nIndex;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    nGroup = eIpNum / HAL_CMDQ_IP_PER_GROUP;
    nIndex = eIpNum % HAL_CMDQ_IP_PER_GROUP;
    REG32_W(&HAL_CMDQ_CTRL(nGroup)->cmdqInvalidCmdIntClr, HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(nGroup)->cmdqInvalidCmdIntClr) | 0x10000);
    REG32_W(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqFrom0x3fTo0x3e, nIndex);
    REG32_W(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqFrom0x3fTo0x3e, nIndex | 0x10000);
    REG32_W(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqCmdSelDecodeState, select_bit);
    regValue = HAL_CMDQ_Reg32R(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqDmaStateRbCmd) & 0xFFFF;
    REG32_W(&HAL_CMDQ_CTRL(nGroup)->cmdqInvalidCmdIntClr, HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(nGroup)->cmdqInvalidCmdIntClr) & ~0x10000);
    return regValue;
}

void HAL_CMDQ_WritePointer(HAL_CMDQ_IP_SUPPORT eIpNum, u32 Write_value)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqSwWrMiWadr, Write_value);
}

u32 HAL_CMDQ_ReadPointer(HAL_CMDQ_IP_SUPPORT eIpNum)
{
    u32 regValue;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqTrigMode, HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqTrigMode) | 0x1000000);
    HAL_CMDQ_PLATFORM_WaitRdMiRadrReady(eIpNum);
    regValue = HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqRdMiRadr);
    return regValue;
}

u32 HAL_CMDQ_BuffReadPointer(HAL_CMDQ_IP_SUPPORT eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    return HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqBufRadrWadr);
}

void HAL_CMDQ_SetSkipInvalidCmd(HAL_CMDQ_IP_SUPPORT eIpNum, int enable)
{
    u32 v;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    v = HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqInvalidCmdIntClr);
    if (enable)
    {
        REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqInvalidCmdIntClr, v | 0x1000000);
    }
    else
    {
        REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqInvalidCmdIntClr, v & ~0x1000000);
    }
}

void HAL_CMDQ_Reset2(HAL_CMDQ_IP_SUPPORT eIpNum, u8 high)
{
    u32 v;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    v = HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqEnClkMiu);
    if (high)
    {
        REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqEnClkMiu, v | 0x10000);
        HAL_CMDQ_PLATFORM_WaitClkReady(eIpNum, g_tCmdqDbgParam.astDrvCmdPriv[eIpNum].nCmdqRiuBase);
    }
    else
    {
        REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqEnClkMiu, v & ~0x10000);
    }
}

u32 HAL_CMDQ_GetHWDummyRegAddr(HAL_CMDQ_IP_SUPPORT eIpNum)
{
    return g_halRegCmdCtlBase[eIpNum] + 0xEE;
}

u32 HAL_CMDQ_GetSWDummyRegAddr(HAL_CMDQ_IP_SUPPORT eIpNum)
{
    return g_halRegCmdCtlBase[eIpNum] + 0xF0;
}

u8 HAL_CMDQ_GetRegBridge(HAL_CMDQ_IP_SUPPORT eIpNum, u8 bOneByteMode, u32 *nRegAddr, u16 *nRegVal)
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

void HAL_CMDQ_SetWeight(HAL_CMDQ_IP_SUPPORT eIpNum, u32 nWeight)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    if (!(HAL_CMDQ_Reg32R(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight01) & 0x1))
    {
        REG32_W(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight01, HAL_CMDQ_Reg32R(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight01) | 0x1);
    }

    switch (eIpNum % HAL_CMDQ_IP_PER_GROUP)
    {
        case 0:
            REG32_W(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight01, HAL_CMDQ_Reg32R(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight01) | ((nWeight & 0xF) << 16));
            break;
        case 1:
            REG32_W(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight01, HAL_CMDQ_Reg32R(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight01) | ((nWeight & 0xF) << 24));
            break;
        case 2:
            REG32_W(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight23, HAL_CMDQ_Reg32R(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight23) | (nWeight & 0xF));
            break;
        case 3:
            REG32_W(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight23, HAL_CMDQ_Reg32R(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight23) | ((nWeight & 0xF) << 8));
            break;
    }
}

s32 HAL_CMDQ_ReleaseTrigBus(HAL_CMDQ_IP_SUPPORT eIpNum)
{
    unsigned int i, group;

    group = eIpNum / HAL_CMDQ_IP_PER_GROUP;

    for (i = 0; i < HAL_CMDQ_TRIG_BUS_MAX; i++)
    {
        if (g_stCmdqDynamicTrigEvt[group][i].nDyTrigCmdqId == eIpNum && g_stCmdqDynamicTrigEvt[group][i].bDyTrigUsed)
        {
            g_stCmdqDynamicTrigEvt[group][i].bDyTrigUsed = 0;
        }
    }
    return 0;
}

u8 *HAL_CMDQ_GetTrigEventStr(HAL_CMDQ_IP_SUPPORT eIpNum, u32 u32TrigBit)
{
    static u8 s_aErrStr[16] = "Unknown ERR !";
    unsigned int i, group;

    if (u32TrigBit >= HAL_CMDQ_TRIG_BUS_MAX)
    {
        CamOsPrintf("%s TrigBit Para is error ! eIpNum=%d, u32TrigBit=%d\n", __FUNCTION__, eIpNum, u32TrigBit);
        return s_aErrStr;
    }
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s nCmdqId is error ! eIpNum=%d\n", __FUNCTION__, eIpNum);
        return s_aErrStr;
    }

    group = eIpNum / HAL_CMDQ_IP_PER_GROUP;
    if (!g_stCmdqDynamicTrigEvt[group][u32TrigBit].bDyTrigUsed)
    {
        CamOsPrintf("%s bDyTrigUsed is not used ! eIpNum=%d, bDyTrigUsed=%d\n", __FUNCTION__, eIpNum,
                    g_stCmdqDynamicTrigEvt[group][u32TrigBit].bDyTrigUsed);
        return s_aErrStr;
    }
    if (g_stCmdqDynamicTrigEvt[group][u32TrigBit].nDyTrigCmdqId != eIpNum)
    {
        CamOsPrintf("%s eIpNum != nDyTrigCmdqId, eIpNum=%d, nDyTrigCmdqId=%d\n", __FUNCTION__, eIpNum,
                    g_stCmdqDynamicTrigEvt[group][u32TrigBit].nDyTrigCmdqId);
        return s_aErrStr;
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
    return s_aErrStr;
}

void HAL_CMDQ_PrintfTrigEvent(void)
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

int HAL_CMDQ_GetDyTrigEventUsedNum(int group)
{
    int i;
    int num = 0;

    if ((u32)group >= HAL_CMDQ_GROUP_MAX)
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

int HAL_CMDQ_GetPhyTrigEvnt(HAL_CMDQ_IP_SUPPORT eIpNum, u8 EnumTrigEvnt)
{
    unsigned int i;
    unsigned int j;
    unsigned int group, trigBusSelBankIpNum, trigBusRegIdx, trigBusRegShift;
    u32 hwTrigEvent;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    group = eIpNum / HAL_CMDQ_IP_PER_GROUP;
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
                    break;
                }
            }
            if (j == HAL_CMDQ_TRIG_EVT_MAX)
            {
                CamOsPrintf("%s Trig Event is not supported ! eIpNum=%d, EnumTrigEvnt=%d\n", __FUNCTION__, eIpNum,
                            EnumTrigEvnt);
                return -1;
            }
            hwTrigEvent = j;
            trigBusSelBankIpNum = group * HAL_CMDQ_IP_PER_GROUP;
            trigBusRegIdx = i / 4;
            trigBusRegShift = (i % 4) * 8;
            g_stCmdqDynamicTrigEvt[group][i].nDyTrigBitMask = 1 << i;
            g_stCmdqDynamicTrigEvt[group][i].nDyTrigCmdqId = eIpNum;
            g_stCmdqDynamicTrigEvt[group][i].eDyTrigEvnt = EnumTrigEvnt;
            g_stCmdqDynamicTrigEvt[group][i].bDyTrigUsed = 1;
            REG32_W(&HAL_CMDQ_CTRL(trigBusSelBankIpNum)->cmdqTrigBusSel[trigBusRegIdx],
                    HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(trigBusSelBankIpNum)->cmdqTrigBusSel[trigBusRegIdx])
                        & ~(0x3F << trigBusRegShift));
            REG32_W(&HAL_CMDQ_CTRL(trigBusSelBankIpNum)->cmdqTrigBusSel[trigBusRegIdx],
                    HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(trigBusSelBankIpNum)->cmdqTrigBusSel[trigBusRegIdx])
                        | (hwTrigEvent << trigBusRegShift));
            return g_stCmdqDynamicTrigEvt[group][i].nDyTrigBitMask;
        }
    }
    CamOsPrintf("%s Trig bus is not available ! eIpNum=%d, EnumTrigEvnt=%d\n", __FUNCTION__, eIpNum, EnumTrigEvnt);
    return -1;
}

int HAL_CMDQ_EnableRunCmdInt(HAL_CMDQ_IP_SUPPORT eIpNum, u8 bEn)
{
    u32 nMakVal;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return -1;
    }

    nMakVal = bEn ? 0 : (0xF0 << 16);
    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqIrqMaskIrqForce,
            (HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqIrqMaskIrqForce) & ~(0xF0 << 16)) | nMakVal);
    return 0;
}

s32 HAL_CMDQ_SetImiMode(HAL_CMDQ_IP_SUPPORT eIpNum, u8 bEn)
{
    if (eIpNum != 0)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return -1;
    }

    if (bEn)
    {
        REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqLengthReadMode, HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqLengthReadMode) | 0x10);
    }
    else
    {
        REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqLengthReadMode, HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqLengthReadMode) & ~0x10);
    }
    return 0;
}

void HAL_CMDQ_ResetPtsFifo(HAL_CMDQ_IP_SUPPORT eIpNum)
{
    u32 value;
    u16 reg_H;
    u16 reg_L;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    value = HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqPtsFifoConfig);
    reg_H = value >> 16;
    reg_L = value & 0xFFFF;
    reg_L |= 0x1;
    HAL_CMDQ_CTRL(eIpNum)->cmdqPtsFifoConfig.H = reg_H;
    HAL_CMDQ_CTRL(eIpNum)->cmdqPtsFifoConfig.L = reg_L;
}

void HAL_CMDQ_EnablePtsCounter(HAL_CMDQ_IP_SUPPORT eIpNum)
{
    REG32_W(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight23, HAL_CMDQ_Reg32R(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight23) | 0x10000);
}

u32 HAL_CMDQ_GetPtsCounterVal(HAL_CMDQ_IP_SUPPORT eIpNum)
{
    REG32_W(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight23, HAL_CMDQ_Reg32R(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqRoundRobinWeight23) | 0x1000000);
    return HAL_CMDQ_Reg32R(&HAL_CMDQ_GROUP_CTRL(eIpNum)->cmdqTrigBusIrqClr);
}

s32 HAL_CMDQ_GetPtsFifoItem(HAL_CMDQ_IP_SUPPORT eIpNum, u32 *pu32Pts, u8 *pu8FrameIdx)
{
    u32 value;
    u32 bEmpty;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return -1;
    }

    value = HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqPtsFifoConfig);
    bEmpty = value & 0x10000;
    if (!bEmpty)
    {
        *pu8FrameIdx = value >> 24;
        *pu32Pts = HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqPtsFifoCount);
    }
    return !bEmpty;
}

s32 HAL_CMDQ_PopPtsFifoItem(HAL_CMDQ_IP_SUPPORT eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return -1;
    }

    REG32_W(&HAL_CMDQ_CTRL(eIpNum)->cmdqPtsFifoConfig, HAL_CMDQ_Reg32R(&HAL_CMDQ_CTRL(eIpNum)->cmdqPtsFifoConfig) | 0x100);
    return 0;
}

u32 HAL_CMDQ_GetFrameIdxRegisterRiuAddr(HAL_CMDQ_IP_SUPPORT eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    return g_halRegCmdCtlBase[eIpNum] | 0xB4;
}
