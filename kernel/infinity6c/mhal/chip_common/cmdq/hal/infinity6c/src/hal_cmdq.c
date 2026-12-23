#include "cam_os_wrapper.h"
#include "../inc/hal_cmdq_dbg.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../inc/hal_cmdq_reg.h"
#include "../inc/hal_cmdq.h"

#define HAL_CMDQ_IP_MAX          12
#define HAL_CMDQ_GROUP_MAX       3
#define HAL_CMDQ_IP_PER_GROUP    4
#define HAL_CMDQ_TRIG_BUS_MAX    16

#define HAL_CMDQ_DBG_LVL_CMD     0x1

#define HAL_CMDQ_GROUP_CTRL(group) g_cmdqCtrl[(group)*HAL_CMDQ_IP_PER_GROUP]

#define HAL_CMDQ_RIU16(base, reg) (*(volatile u16 *)((base) + ((reg) << 1)))
#define HAL_CMDQ_RIU32(base, reg) (*(volatile u32 *)((base) + ((reg) << 1)))

#define HAL_CMDQ_DBG(fmt, args...)                 \
    do                                             \
    {                                              \
        if (g_cmdqDbgLvl & HAL_CMDQ_DBG_LVL_CMD)   \
        {                                          \
            CamOsPrintf(fmt, ##args);              \
        }                                          \
    } while (0)

inline u32 CmdqReg32R(Reg32_t *reg);
inline void REG32_W(Reg32_t *reg, u32 value);
bool HalCmdqSetEngineNumber(u32 nCmdqNum);
u8 HalCmdqGetEngineNumber(void);
s32 HalCmdqClearHwDummyRegister(halCmdqIpSupport eIpNum);

u32 g_halRegCmdCtlBase[HAL_CMDQ_IP_MAX] = {0x112000, 0x112300, 0x112400, 0x112500, 0x112600, 0x112700,
                                           0x112800, 0x112900, 0x136000, 0x136100, 0x136200, 0x136300};

CmdqDynamicTriggerEvent_t g_stCmdqDynamicTrigEvt[HAL_CMDQ_GROUP_MAX][HAL_CMDQ_TRIG_BUS_MAX];

const CmdqMappingTriggerEven_t g_stCmdMappingTrigEvt[] = {
    {E_MHAL_CMDQEVE_ISP_CMDQ_DONE, "ISP_CMDQ_DONE"},
    {E_MHAL_CMDQEVE_ISP0_GP_INT0, "ISP0_GP_INT0"},
    {E_MHAL_CMDQEVE_ISP0_GP_INT1, "ISP0_GP_INT1"},
    {E_MHAL_CMDQEVE_ISP0_GP_INT2, "ISP0_GP_INT2"},
    {E_MHAL_CMDQEVE_ISP0_GP_INT3, "ISP0_GP_INT3"},
    {E_MHAL_CMDQEVE_ISP0_GP_INT4, "ISP0_GP_INT4"},
    {E_MHAL_CMDQEVE_CMDQ_ISP0_INT2, "CMDQ_ISP0_INT2"},
    {E_MHAL_CMDQEVE_SC_LV_TRIG0, "SC_LV_TRIG0"},
    {E_MHAL_CMDQEVE_SC_LV_TRIG1, "SC_LV_TRIG1"},
    {E_MHAL_CMDQEVE_SC_LV_TRIG2, "SC_LV_TRIG2"},
    {E_MHAL_CMDQEVE_SC_LV_TRIG3, "SC_LV_TRIG3"},
    {E_MHAL_CMDQEVE_DISP_0_INT, "DISP_0_INT"},
    {E_MHAL_CMDQEVE_JPE0_TRIG, "JPE0_TRIG"},
    {E_MHAL_CMDQEVE_IVE_TRIG, "IVE_TRIG"},
    {E_MHAL_CMDQEVE_CODEC_INT, "CODEC_INT"},
    {E_MHAL_CMDQEVE_CMDQ_0_INT2, "CMDQ_0_INT2"},
    {E_MHAL_CMDQEVE_CMDQ_1_INT2, "CMDQ_1_INT2"},
    {E_MHAL_CMDQEVE_LDC_FEYE_TRIG0, "LDC_FEYE_TRIG0"},
};

static unsigned long g_u32RiuBase[HAL_CMDQ_IP_MAX];
RegCmdqCtrl_t *g_cmdqCtrl[HAL_CMDQ_IP_MAX];

inline u32 CmdqReg32R(Reg32_t *reg)
{
    u32 value;

    value = reg->H << 16;
    value |= reg->L;
    return value;
}

inline void REG32_W(Reg32_t *reg, u32 value)
{
    reg->H = value >> 16;
    reg->L = value & 0xFFFF;
}

void HalCmdqSetBank(halCmdqIpSupport eIpNum, unsigned long u32BankAddr)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    g_u32RiuBase[eIpNum] = u32BankAddr;
    g_cmdqCtrl[eIpNum] = (RegCmdqCtrl_t *)(g_u32RiuBase[eIpNum] + (g_halRegCmdCtlBase[eIpNum] << 1));
    HAL_CMDQ_DBG(" first cmdq ip(%d) is 0x%08lx-0x%x\n", eIpNum, (unsigned long)g_cmdqCtrl[eIpNum],
                 HAL_CMDQ_RIU32(g_u32RiuBase[eIpNum], 0x123902));
    HAL_CMDQ_RIU16(g_u32RiuBase[eIpNum], 0x10012E) |= 0x1;
    HAL_CMDQ_RIU16(g_u32RiuBase[eIpNum], 0x12012E) |= 0x1;
    HAL_CMDQ_RIU16(g_u32RiuBase[eIpNum], 0x16782E) |= 0x1;
    HAL_CMDQ_RIU16(g_u32RiuBase[eIpNum], 0x167F2E) |= 0x1;
    HAL_CMDQ_RIU16(g_u32RiuBase[eIpNum], 0x16812E) |= 0x1;
    HAL_CMDQ_RIU16(g_u32RiuBase[eIpNum], 0x16602E) |= 0x1;
    HAL_CMDQ_RIU16(g_u32RiuBase[eIpNum], 0x00012E) |= 0x1;
    HAL_CMDQ_DBG("cmdq ip(%d) is 0x%08lx-0x%x\n", eIpNum, (unsigned long)g_cmdqCtrl[eIpNum],
                 HAL_CMDQ_RIU32(g_u32RiuBase[eIpNum], 0x123902));
}

void HalCmdqGetBank(halCmdqIpSupport eIpNum, u32 *pu32BankAddr)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    *pu32BankAddr = g_halRegCmdCtlBase[eIpNum] >> 8;
}

void HalCmdqEnable(halCmdqIpSupport eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&g_cmdqCtrl[eIpNum]->cmdqEnable, CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqEnable) | 0x10000);
    REG32_W(&g_cmdqCtrl[eIpNum]->cmdqLengthReadMode, CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqLengthReadMode) | 0x190D0000);
    REG32_W(&g_cmdqCtrl[eIpNum]->cmdqMaskSetting, CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqMaskSetting) | 0x80);
    REG32_W(&g_cmdqCtrl[eIpNum]->cmdqToutBaseAmount, 0xFF070000);
}

void HalCmdqStop(halCmdqIpSupport eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&g_cmdqCtrl[eIpNum]->cmdqEnable, CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqEnable) & ~0x10000);
}

void HalCmdqReset(halCmdqIpSupport eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&g_cmdqCtrl[eIpNum]->cmdqEnClkMiu, CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqEnClkMiu) & ~0x10000);
    REG32_W(&g_cmdqCtrl[eIpNum]->cmdqEnClkMiu, CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqEnClkMiu) | 0x10000);
}

void HalCmdqResetAll(void)
{
    int group;

    for (group = 0; group < HAL_CMDQ_GROUP_MAX; group++)
    {
        REG32_W(&HAL_CMDQ_GROUP_CTRL(group)->cmdqEnable, CmdqReg32R(&HAL_CMDQ_GROUP_CTRL(group)->cmdqEnable) & ~0x100);
        REG32_W(&HAL_CMDQ_GROUP_CTRL(group)->cmdqEnable, CmdqReg32R(&HAL_CMDQ_GROUP_CTRL(group)->cmdqEnable) | 0x100);
    }
}

bool HalCmdqSetEngineNumber(u32 nCmdqNum)
{
    int group;

    if (nCmdqNum > HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s CMDQ engine number error(%d)\n", __FUNCTION__, nCmdqNum);
        return false;
    }

    if (HalCmdqGetEngineNumber() < HAL_CMDQ_IP_MAX)
    {
        for (group = 0; group < HAL_CMDQ_GROUP_MAX; group++)
        {
            REG32_W(&HAL_CMDQ_GROUP_CTRL(group)->cmdqEnable, CmdqReg32R(&HAL_CMDQ_GROUP_CTRL(group)->cmdqEnable) | 0x2);
        }
        for (group = 0; group < HAL_CMDQ_GROUP_MAX; group++)
        {
            REG32_W(&HAL_CMDQ_GROUP_CTRL(group)->cmdqLengthReadMode,
                    CmdqReg32R(&HAL_CMDQ_GROUP_CTRL(group)->cmdqLengthReadMode) | 0x090D0000);
        }
    }
    return true;
}

u8 HalCmdqGetEngineNumber(void)
{
    return (CmdqReg32R(&g_cmdqCtrl[0]->cmdqEnable) & 0x3) + (CmdqReg32R(&g_cmdqCtrl[4]->cmdqEnable) & 0x3)
           + (CmdqReg32R(&g_cmdqCtrl[8]->cmdqEnable) & 0x3);
}

bool HalCmdqSetMode(halCmdqIpSupport eIpNum, u32 ModeSel)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return false;
    }

    REG32_W(&g_cmdqCtrl[eIpNum]->cmdqTrigMode, CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqTrigMode) & ~0x6);
    if (ModeSel == 1)
    {
        HAL_CMDQ_DBG("[CMDQ%d] Direct mode\n", eIpNum);
        REG32_W(&g_cmdqCtrl[eIpNum]->cmdqTrigMode, CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqTrigMode));
    }
    else if (ModeSel == 0)
    {
        HAL_CMDQ_DBG("[CMDQ%d] Increment mode\n", eIpNum);
        REG32_W(&g_cmdqCtrl[eIpNum]->cmdqTrigMode, CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqTrigMode) | 0x2);
    }
    else if (ModeSel == 4)
    {
        HAL_CMDQ_DBG("[CMDQ%d] Ring buffer mode\n", eIpNum);
        REG32_W(&g_cmdqCtrl[eIpNum]->cmdqTrigMode, CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqTrigMode) | 0x4);
    }
    else
    {
        CamOsPrintf("\033[35mHAL_CMDQ_Set_Mode ERROR!! Unknown mode, ModeSel = %d\033[m\n", ModeSel);
        return false;
    }
    return true;
}

void HalCmdqSetStartPointer(halCmdqIpSupport eIpNum, u32 StartAddr)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&g_cmdqCtrl[eIpNum]->cmdqCmdStPtr, StartAddr);
    HAL_CMDQ_DBG("\033[35mset SATRT_ADDR: 0x%x\033[m\n", StartAddr);
}

void HalCmdqSetEndPointer(halCmdqIpSupport eIpNum, u32 EndAddr)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&g_cmdqCtrl[eIpNum]->cmdqCmdEndPtr, EndAddr);
    HAL_CMDQ_DBG("\033[35mset END_ADDR: 0x%x\033[m\n", EndAddr);
}

void HalCmdqSetTimer(halCmdqIpSupport eIpNum, u32 time)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&g_cmdqCtrl[eIpNum]->cmdqPollRatioWaitTime, CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqPollRatioWaitTime) | time);
    HAL_CMDQ_DBG("\033[35mSet Timer: 0x%X\033[m\n", time);
}

void HalCmdqSetRatio(halCmdqIpSupport eIpNum, u32 Ratio)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&g_cmdqCtrl[eIpNum]->cmdqPollRatioWaitTime, CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqPollRatioWaitTime) | ((Ratio & 0xFF) << 16));
    HAL_CMDQ_DBG("\033[35mSet Ratio: 0x%X\033[m\n", Ratio);
}

void HalCmdqSetTimeout(halCmdqIpSupport eIpNum, u32 nToutAmount, u32 nToutBaseAmount)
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
    REG32_W(&g_cmdqCtrl[eIpNum]->cmdqToutBaseAmount,
            ((g_cmdqCtrl[eIpNum]->cmdqToutBaseAmount.H << 16) & 0xF00000) | nAmount | nBaseAmount);
    HAL_CMDQ_DBG("\033[35mSet nToutAmount: 0x%X nToutBaseAmount: 0x%X\033[m\n", nToutAmount, nToutBaseAmount);
}

void HalCmdqSetIsrMsk(halCmdqIpSupport eIpNum, u32 nMakVal)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&g_cmdqCtrl[eIpNum]->cmdqIrqMaskIrqForce,
            (CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqIrqMaskIrqForce) & 0xFFFF) | (nMakVal << 16));
}

u16 HalCmdqGetIsrMsk(halCmdqIpSupport eIpNum)
{
    u16 nRetVal;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    nRetVal = CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqIrqMaskIrqForce) >> 16;
    return nRetVal;
}

void HalCmdqSetIsrMsk2(halCmdqIpSupport eIpNum, u32 nMakVal)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&g_cmdqCtrl[eIpNum]->cmdqIrqMaskIrqForce2,
            (CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqIrqMaskIrqForce2) & 0xFFFF) | (nMakVal << 16));
}

void HalCmdqResetSoftInterrupt(halCmdqIpSupport eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&g_cmdqCtrl[eIpNum]->cmdqSwTrigCapSelIrqClr, CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqSwTrigCapSelIrqClr) | 0xFFFF);
}

bool HalCmdqReadIdleDone(halCmdqIpSupport eIpNum)
{
    u32 nIrqStat;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return false;
    }

    nIrqStat = CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqRawIrqFinalIrq);
    return (nIrqStat >> 27) & 0x1;
}

void HalCmdqClearIrqByFlag(halCmdqIpSupport eIpNum, u16 u16IRQ)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    if (u16IRQ & 0x1700)
    {
        u16IRQ |= 0x1700;
    }
    REG32_W(&g_cmdqCtrl[eIpNum]->cmdqSwTrigCapSelIrqClr, CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqSwTrigCapSelIrqClr) | u16IRQ);
}

u16 HalCmdqReadIrqStatus(halCmdqIpSupport eIpNum)
{
    u32 nIrqStat;
    u16 nRtnStatus;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    nIrqStat = CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqRawIrqFinalIrq);
    nRtnStatus = nIrqStat >> 16;
    if (nRtnStatus & 0x100)
    {
        u32 timeoutCmd = (CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqToutIrqCmd) >> 16) & 0xFF;

        nRtnStatus &= ~0x100;
        if (timeoutCmd == 0xB0)
        {
            nRtnStatus |= 0x100;
        }
        else if (timeoutCmd == 0x30)
        {
            nRtnStatus |= 0x200;
        }
        else if (timeoutCmd == 0x20)
        {
            nRtnStatus |= 0x400;
        }
        else if (timeoutCmd == 0x10)
        {
            nRtnStatus |= 0x1000;
        }
    }
    return nRtnStatus;
}

u16 HalCmdqReadFinalIrqStatus(halCmdqIpSupport eIpNum)
{
    u32 nIrqStat;
    u16 nRtnStatus;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    nIrqStat = CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqRawIrqFinalIrq);
    nRtnStatus = nIrqStat & 0xFFFF;
    if (nRtnStatus & 0x100)
    {
        u32 timeoutCmd = (CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqToutIrqCmd) >> 16) & 0xFF;

        nRtnStatus &= ~0x100;
        if (timeoutCmd == 0xB0)
        {
            nRtnStatus |= 0x100;
        }
        else if (timeoutCmd == 0x30)
        {
            nRtnStatus |= 0x200;
        }
        else if (timeoutCmd == 0x20)
        {
            nRtnStatus |= 0x400;
        }
        else if (timeoutCmd == 0x10)
        {
            nRtnStatus |= 0x1000;
        }
    }
    return nRtnStatus;
}

void HalCmdqStart(halCmdqIpSupport eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&g_cmdqCtrl[eIpNum]->cmdqTrigMode, CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqTrigMode) | 0x20000);
}

void HalCmdqPrintAll(halCmdqIpSupport eIpNum)
{
    CamOsPrintf("*************************************************************\n");
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqEnable,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqEnable));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqTrigMode,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqTrigMode));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqCmdStPtr,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqCmdStPtr));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqCmdEndPtr,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqCmdEndPtr));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqSwWrMiWadr,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqSwWrMiWadr));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqRdMiRadr,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqRdMiRadr));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqBufRadrWadr,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqBufRadrWadr));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqFrom0x0fTo0x0e,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqFrom0x0fTo0x0e));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqLengthReadMode,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqLengthReadMode));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqMaskSetting,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqMaskSetting));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqWaitTrig,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqWaitTrig));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqForceSkip,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqForceSkip));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqToutBaseAmount,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqToutBaseAmount));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqCmdModeEnable,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqCmdModeEnable));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqOneStepTrig,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqOneStepTrig));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqCmdReplaceDat2and3,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqCmdReplaceDat2and3));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqEnClkMiu,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqEnClkMiu));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqDebugSel,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqDebugSel));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqDmaStateRbCmd,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqDmaStateRbCmd));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqCmdSelDecodeState,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqCmdSelDecodeState));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqRawIrqFinalIrq,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqRawIrqFinalIrq));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqIrqMaskIrqForce,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqIrqMaskIrqForce));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqSwTrigCapSelIrqClr,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqSwTrigCapSelIrqClr));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqPollRatioWaitTime,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqPollRatioWaitTime));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqCmdPtrVld,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqCmdPtrVld));
    CamOsPrintf("tb final irq = 0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqRoundRobinWeight01,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqRoundRobinWeight01));
    CamOsPrintf("tb irq force = 0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqRoundRobinWeight23,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqRoundRobinWeight23));
    CamOsPrintf("tb irq clr = 0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqTrigBusIrqClr,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqTrigBusIrqClr));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqHwDummy,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqHwDummy));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqDummy,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqDummy));
    CamOsPrintf("0x%08lx-0x%08x\n", (unsigned long)&g_cmdqCtrl[eIpNum]->cmdqDummy,
                CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqDummy));
}

u32 HalCmdqReadDummyRegister(halCmdqIpSupport eIpNum)
{
    u32 regValue;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    regValue = CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqDummy) & 0xFFFF;
    return regValue;
}

s32 HalCmdqWriteDummyRegister(halCmdqIpSupport eIpNum, u32 DummyValue)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return -1;
    }

    REG32_W(&g_cmdqCtrl[eIpNum]->cmdqDummy, (CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqDummy) & 0x0) | DummyValue);
    return 0;
}

s32 HalCmdqClearHwDummyRegister(halCmdqIpSupport eIpNum)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return -1;
    }

    REG32_W(&g_cmdqCtrl[eIpNum]->cmdqHwDummy, 0);
    return 0;
}

u32 HalCmdqGetDummyRegisterRiuAddr(halCmdqIpSupport eIpNum)
{
    u32 nRetAdr;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    nRetAdr = g_halRegCmdCtlBase[eIpNum] | 0xF0;
    return nRetAdr;
}

u32 HalCmdqGetDummy2RegisterRiuAddr(halCmdqIpSupport eIpNum)
{
    u32 nRetAdr;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    nRetAdr = g_halRegCmdCtlBase[eIpNum] | 0xEE;
    return nRetAdr;
}

u32 HalCmdqGetCmdqRiuAddr(halCmdqIpSupport eIpNum)
{
    u32 nRetAdr;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    nRetAdr = g_halRegCmdCtlBase[eIpNum];
    return nRetAdr;
}

u32 HalCmdqErrorCommand(halCmdqIpSupport eIpNum, u32 select_bit)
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
    REG32_W(&HAL_CMDQ_GROUP_CTRL(nGroup)->cmdqFrom0x3fTo0x3e, nIndex);
    REG32_W(&HAL_CMDQ_GROUP_CTRL(nGroup)->cmdqFrom0x3fTo0x3e, nIndex | 0x10000);
    REG32_W(&HAL_CMDQ_GROUP_CTRL(nGroup)->cmdqCmdSelDecodeState, select_bit);
    regValue = CmdqReg32R(&HAL_CMDQ_GROUP_CTRL(nGroup)->cmdqDmaStateRbCmd) & 0xFFFF;
    return regValue;
}

void HalCmdqWritePointer(halCmdqIpSupport eIpNum, u32 Write_value)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    REG32_W(&g_cmdqCtrl[eIpNum]->cmdqSwWrMiWadr, Write_value);
}

u32 HalCmdqReadPointer(halCmdqIpSupport eIpNum)
{
    u32 regValue;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    REG32_W(&g_cmdqCtrl[eIpNum]->cmdqTrigMode, CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqTrigMode) | 0x1000000);
    regValue = CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqRdMiRadr);
    return regValue;
}

u32 HalCmdqBuffReadPointer(halCmdqIpSupport eIpNum)
{
    u32 regValue;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return 0;
    }

    regValue = CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqBufRadrWadr);
    return regValue;
}

void HalCmdqReset2(halCmdqIpSupport eIpNum, bool high)
{
    u32 v;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    v = CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqEnClkMiu);
    if (high)
    {
        v |= 0x10000;
    }
    else
    {
        v &= ~0x10000;
    }
    REG32_W(&g_cmdqCtrl[eIpNum]->cmdqEnClkMiu, v);
}

u32 HalCmdqGetHWDummyRegAddr(halCmdqIpSupport eIpNum)
{
    return g_halRegCmdCtlBase[eIpNum] + 0xEE;
}

u32 HalCmdqGetSWDummyRegAddr(halCmdqIpSupport eIpNum)
{
    return g_halRegCmdCtlBase[eIpNum] + 0xF0;
}

bool HalCmdqGetRegBridge(halCmdqIpSupport eIpNum, bool bOneByteMode, u32 *nRegAddr, u16 *nRegVal)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return false;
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
    return true;
}

int HalCmdqGetPhyTrigEvnt(halCmdqIpSupport eIpNum, u8 EnumTrigEvnt)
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
            break;
        }
    }
    if (i == HAL_CMDQ_TRIG_BUS_MAX)
    {
        CamOsPrintf("%s Trig bus is not available ! eIpNum=%d, EnumTrigEvnt=%d\n", __FUNCTION__, eIpNum, EnumTrigEvnt);
        return -1;
    }

    for (j = 0; j < ARRAY_SIZE(g_stCmdMappingTrigEvt); j++)
    {
        if (g_stCmdMappingTrigEvt[j].eMapTrigEvnt == EnumTrigEvnt)
        {
            break;
        }
    }
    if (j == ARRAY_SIZE(g_stCmdMappingTrigEvt))
    {
        CamOsPrintf("%s Trig Event is not supported ! eIpNum=%d, EnumTrigEvnt=%d\n", __FUNCTION__, eIpNum,
                    EnumTrigEvnt);
        return -1;
    }

    hwTrigEvent = j;
    trigBusSelBankIpNum = group * HAL_CMDQ_IP_PER_GROUP;
    trigBusRegIdx = i / 4;
    trigBusRegShift = (i % 4) * 8;
    REG32_W(&g_cmdqCtrl[trigBusSelBankIpNum]->cmdqTrigBusSel[trigBusRegIdx],
            CmdqReg32R(&g_cmdqCtrl[trigBusSelBankIpNum]->cmdqTrigBusSel[trigBusRegIdx]) & ~(0x3F << trigBusRegShift));
    REG32_W(&g_cmdqCtrl[trigBusSelBankIpNum]->cmdqTrigBusSel[trigBusRegIdx],
            CmdqReg32R(&g_cmdqCtrl[trigBusSelBankIpNum]->cmdqTrigBusSel[trigBusRegIdx])
                | (hwTrigEvent << trigBusRegShift));
    g_stCmdqDynamicTrigEvt[group][i].nDyTrigCmdqId = eIpNum;
    g_stCmdqDynamicTrigEvt[group][i].bDyTrigUsed = true;
    g_stCmdqDynamicTrigEvt[group][i].eDyTrigEvnt = EnumTrigEvnt;
    g_stCmdqDynamicTrigEvt[group][i].nDyTrigBitMask = 1 << i;
    return 1 << i;
}

s32 HalCmdqGetBridgeGroup(MHAL_CMDQ_BridgeIP_e bridgeIp)
{
    int ret;

    switch (bridgeIp)
    {
        case E_MHAL_CMDQ_ISP0:
            ret = 2;
            break;
        default:
            ret = -1;
            break;
    }
    return ret;
}

s32 HalCmdqReleaseTrigBus(halCmdqIpSupport eIpNum)
{
    int i;
    int group = (int)eIpNum / HAL_CMDQ_IP_PER_GROUP;

    for (i = 0; i < HAL_CMDQ_TRIG_BUS_MAX; i++)
    {
        if (g_stCmdqDynamicTrigEvt[group][i].nDyTrigCmdqId == eIpNum && g_stCmdqDynamicTrigEvt[group][i].bDyTrigUsed)
        {
            g_stCmdqDynamicTrigEvt[group][i].bDyTrigUsed = false;
        }
    }
    return 0;
}

u8 *HalCmdqGetTrigEventStr(halCmdqIpSupport eIpNum, u32 u32TrigBit)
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

    for (i = 0; i < ARRAY_SIZE(g_stCmdMappingTrigEvt); i++)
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

void HalCmdqPrintfTrigEvent(void)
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

int HalCmdqGetDyTrigEventUsedNum(int group)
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

int HalCmdqEnableRunCmdInt(halCmdqIpSupport eIpNum, bool bEn)
{
    u32 nMakVal;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return -1;
    }

    nMakVal = bEn ? 0 : 0xF0;
    REG32_W(&g_cmdqCtrl[eIpNum]->cmdqIrqMaskIrqForce,
            (CmdqReg32R(&g_cmdqCtrl[eIpNum]->cmdqIrqMaskIrqForce) & ~(0xF0 << 16)) | (nMakVal << 16));
    return 0;
}
