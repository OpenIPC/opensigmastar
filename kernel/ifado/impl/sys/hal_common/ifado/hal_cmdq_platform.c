#include "cam_os_wrapper.h"
#include "../hal_cmdq_reg.h"
#include "../hal_cmdq.h"
#include "../../../common/hal_common/mhal_common.h"
#include "../mhal_cmdq.h"
#include "../hal_cmdq_dbg.h"
#include "../hal_cmdq_misc.h"
#include "../drvcmdq_stat.h"
#include "hal_cmdq_platform.h"

#define HAL_CMDQ_RIU16(base, reg) (*(volatile u16 *)((base) + ((reg) << 1)))
#define HAL_CMDQ_RIU32(base, reg) (*(volatile u32 *)((base) + ((reg) << 1)))

u32 g_halRegCmdCtlBase[HAL_CMDQ_IP_MAX] = {0x112000, 0x112300, 0x112400, 0x112500};

const CmdqMappingTriggerEven_t g_stCmdMappingTrigEvt[HAL_CMDQ_TRIG_EVT_MAX] = {
    {E_MHAL_CMDQEVE_ISP_CMDQ_DONE, "ISP_CMDQ_DONE"},
    {E_MHAL_CMDQEVE_ISP0_GP_INT0, "ISP0_GP_INT0"},
    {E_MHAL_CMDQEVE_ISP0_GP_INT1, "ISP0_GP_INT1"},
    {E_MHAL_CMDQEVE_ISP0_GP_INT2, "ISP0_GP_INT2"},
    {E_MHAL_CMDQEVE_ISP0_GP_INT3, "ISP0_GP_INT3"},
    {E_MHAL_CMDQEVE_ISP0_GP_INT4, "ISP0_GP_INT4"},
    {E_MHAL_CMDQEVE_SC_LV_TRIG0, "SC_LV_TRIG0"},
    {E_MHAL_CMDQEVE_DIP_TRIG, "DIP_TRIG"},
    {E_MHAL_CMDQEVE_JPE0_TRIG, "JPE0_TRIG"},
    {E_MHAL_CMDQEVE_CODEC_INT, "CODEC_INT"},
    {E_MHAL_CMDQEVE_CMDQ_0_INT2, "CMDQ_0_INT2"},
};

void Hal_cmdq_SetBank(halCmdqIpSupport eIpNum, unsigned long u32BankAddr)
{
    if (eIpNum >= HAL_CMDQ_IP_MAX)
    {
        CamOsPrintf("%s no support CMDQ IP(%d)\n", __FUNCTION__, eIpNum);
        return;
    }

    g_tCmdqDbgParam.g_cmdqCtrl[eIpNum] = (RegCmdqCtrl_t *)(u32BankAddr + (g_halRegCmdCtlBase[eIpNum] << 1));
    CMDQ_DBG(54, CMDQ_DBG_LVL_CMD, " first cmdq ip(%d) is 0x%08lx-0x%x\n", eIpNum,
             (unsigned long)g_tCmdqDbgParam.g_cmdqCtrl[eIpNum], HAL_CMDQ_RIU32(u32BankAddr, 0x123902));
    HAL_CMDQ_RIU16(u32BankAddr, 0x10012E) |= 0x1;
    HAL_CMDQ_RIU16(u32BankAddr, 0x12012E) |= 0x1;
    HAL_CMDQ_RIU16(u32BankAddr, 0x16782E) |= 0x1;
    HAL_CMDQ_RIU16(u32BankAddr, 0x167F2E) |= 0x1;
    HAL_CMDQ_RIU16(u32BankAddr, 0x16812E) |= 0x1;
    HAL_CMDQ_RIU16(u32BankAddr, 0x16602E) |= 0x1;
    HAL_CMDQ_RIU16(u32BankAddr, 0x00012E) |= 0x1;
    CMDQ_DBG(71, CMDQ_DBG_LVL_CMD, "cmdq ip(%d) is 0x%08lx-0x%x\n", eIpNum,
             (unsigned long)g_tCmdqDbgParam.g_cmdqCtrl[eIpNum], HAL_CMDQ_RIU32(u32BankAddr, 0x123902));
}

s32 Hal_cmdq_GetBridgeGroup(MHAL_CMDQ_BridgeIP_e bridgeIp)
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

void Hal_cmdq_ResetXiuPipe(halCmdqIpSupport eIpNum)
{
}
