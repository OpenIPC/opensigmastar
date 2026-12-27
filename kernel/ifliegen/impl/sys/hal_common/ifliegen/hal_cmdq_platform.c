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

#define HAL_CMDQ_RIU16(base, reg) (*(volatile u16 *)((base) + ((reg) << 1)))
#define HAL_CMDQ_RIU32(base, reg) (*(volatile u32 *)((base) + ((reg) << 1)))

u32 g_halRegCmdCtlBase[HAL_CMDQ_IP_MAX] = {0x112000, 0x112300, 0x112400, 0x112500, 0x112600, 0x112700, 0x112800, 0x112900};

const HAL_CMDQ_MappingTriggerEven_t g_stCmdMappingTrigEvt[HAL_CMDQ_TRIG_EVT_MAX] = {
    {E_MHAL_CMDQEVE_CMDQ_0_INT2, "CMDQ_0_INT2"},
    {E_MHAL_CMDQEVE_CMDQ_1_INT2, "CMDQ_1_INT2"},
    {E_MHAL_CMDQEVE_ISP0_GP_INT0, "ISP0_GP_INT0"},
    {E_MHAL_CMDQEVE_ISP0_GP_INT1, "ISP0_GP_INT1"},
    {E_MHAL_CMDQEVE_ISP0_GP_INT2, "ISP0_GP_INT2"},
    {E_MHAL_CMDQEVE_ISP0_GP_INT3, "ISP0_GP_INT3"},
    {E_MHAL_CMDQEVE_ISP0_GP_INT4, "ISP0_GP_INT4"},
    {E_MHAL_CMDQEVE_SC_LV_TRIG0, "SC_LV_TRIG0"},
    {E_MHAL_CMDQEVE_SC_LV_TRIG1, "SC_LV_TRIG1"},
    {E_MHAL_CMDQEVE_SC_LV_TRIG4, "SC_LV_TRIG4"},
    {E_MHAL_CMDQEVE_JPE0_TRIG, "JPE_TRIG"},
    {E_MHAL_CMDQEVE_DISP0_INT, "DISP_0_INT0"},
    {E_MHAL_CMDQEVE_IPU_TRIG0, "IPU_TRIG0"},
    {E_MHAL_CMDQEVE_IPU_TRIG1, "IPU_TRIG1"},
};

void HAL_CMDQ_PLATFORM_SetBank(HAL_CMDQ_IP_SUPPORT eIpNum, unsigned long u32BankAddr)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    g_tCmdqDbgParam.pastCmdqCtrl[eIpNum] = (RegCmdqCtrl_t *)(u32BankAddr + (g_halRegCmdCtlBase[eIpNum] << 1));
    CMDQ_DBG(53, CMDQ_DBG_LVL_CMD, " first cmdq ip(%d) is 0x%08lx-0x%x\n", eIpNum,
             (unsigned long)g_tCmdqDbgParam.pastCmdqCtrl[eIpNum], HAL_CMDQ_RIU32(u32BankAddr, 0x123902));
    HAL_CMDQ_RIU16(u32BankAddr, 0x10012E) |= 0x1;
    HAL_CMDQ_RIU16(u32BankAddr, 0x12012E) |= 0x1;
    HAL_CMDQ_RIU16(u32BankAddr, 0x16782E) |= 0x1;
    HAL_CMDQ_RIU16(u32BankAddr, 0x16702E) |= 0x1;
    HAL_CMDQ_RIU16(u32BankAddr, 0x167E2E) |= 0x1;
    HAL_CMDQ_RIU16(u32BankAddr, 0x00012E) |= 0x1;
    HAL_CMDQ_RIU16(u32BankAddr, 0x113200) = (HAL_CMDQ_RIU16(u32BankAddr, 0x113200) & ~0xF0) & 0xFFF;
    CMDQ_DBG(74, CMDQ_DBG_LVL_CMD, "cmdq ip(%d) is 0x%08lx-0x%x\n", eIpNum,
             (unsigned long)g_tCmdqDbgParam.pastCmdqCtrl[eIpNum], HAL_CMDQ_RIU32(u32BankAddr, 0x123902));
}

s32 HAL_CMDQ_PLATFORM_GetBridgeGroup(MHAL_CMDQ_BridgeIP_e bridgeIp)
{
    s32 ret;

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

void HAL_CMDQ_PLATFORM_ResetXiuPipe(HAL_CMDQ_IP_SUPPORT eIpNum)
{
}

void HAL_CMDQ_PLATFORM_WaitClkReady(HAL_CMDQ_IP_SUPPORT eIpNum, unsigned long u32RiuBaseAddr)
{
    u64 u64StartJiffies = CamOsGetJiffies();
    u32 regClkUpdate, regClkReady;
    MS_BOOL bIsClkReady = 0;

    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __func__, eIpNum);
        return;
    }
    regClkUpdate = g_halRegCmdCtlBase[eIpNum] + 0xB4;
    regClkReady = g_halRegCmdCtlBase[eIpNum] + 0xB6;
    do
    {
        u16 u16RegValue;

        HAL_CMDQ_RIU16(u32RiuBaseAddr, regClkUpdate) |= 0x100;
        u16RegValue = HAL_CMDQ_RIU16(u32RiuBaseAddr, regClkReady);
        bIsClkReady = (u16RegValue == 0xFFFF);
        if (CamOsJiffiesDiff(u64StartJiffies, CamOsGetJiffies()) >= 2 * CamOsGetHz())
        {
            CamOsPrintf("\x1b[1;31m CMDQ%d Reset timeout\x1b[0m\n", eIpNum);
            CamOsPrintf("regClkReady = 0x%x\n", HAL_CMDQ_RIU16(0xFD000000, regClkReady));
            return;
        }
    } while (!bIsClkReady);
}

void HAL_CMDQ_PLATFORM_WaitRdMiRadrReady(HAL_CMDQ_IP_SUPPORT eIpNum)
{
    HAL_CMDQ_RIU16(0xFD000000, g_halRegCmdCtlBase[eIpNum] | 0xF0);
    HAL_CMDQ_RIU16(0xFD000000, g_halRegCmdCtlBase[eIpNum] | 0xF0);
}
