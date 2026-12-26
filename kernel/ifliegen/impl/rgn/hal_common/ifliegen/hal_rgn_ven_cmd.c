#include "hal_rgn_ven_cmd.h"
#include "rgn_debug.h"
#include "cam_os_wrapper.h"
#include "hal_rgn_cmdq.h"
#include "mhal_rgn_internal_datatype.h"
#include "rgn_macros.h"

void HAL_RGN_VEN_CmdMiuW4BMSK(MS_U32 u32Reg, MI_U16 u16Offset, MS_U32 u32Val, MS_U32 u32Mask, void *pCmd)
{
    HAL_RGN_VEN_CmdMiu_t *pstCmdMiu = (HAL_RGN_VEN_CmdMiu_t *)pCmd;
    MHAL_RGN_CmdBuf_t *pstCmdBuf = pstCmdMiu->pstCmdBuf;
    MS_U32 *pu32RegGe = (MS_U32 *)&pstCmdMiu->stRegGe;
    MS_U32 *pu32TempVal = &pu32RegGe[((u32Reg + u16Offset) & 0xfff) >> 2];
    MS_U32 *pu32Addr;

    if (!g_bMask)
    {
        if (pstCmdBuf->u32UsedSize > pstCmdBuf->u32TotalSize)
        {
            RGN_ERR(48, "Cmd buffer full\n");
            return;
        }
        pu32Addr = (MS_U32 *)(pstCmdBuf->virtCmdBuf + pstCmdBuf->u32UsedSize);
        *pu32TempVal = (*pu32TempVal & ~u32Mask) | (u32Val & u32Mask);
        pu32Addr[0] = *pu32TempVal;
        pu32Addr[1] = (u32Reg + u16Offset) & 0xffff;
        pstCmdBuf->u32UsedSize += 8;
    }
    RGN_DBG(RGN_DBG_CMDQ, 56, "0x%08X[%04X]=>%08X|%08X  [%08X]", u32Reg, u16Offset, u32Val, u32Mask, *pu32TempVal);
}

void HAL_RGN_VEN_CmdCmdqW4BMSK(MS_U32 u32Reg, MI_U16 u16Offset, MS_U32 u32Val, MS_U32 u32Mask, void *pCmd)
{
    HAL_RGN_CMDQ_W4BMSK(u32Reg + (u16Offset >> 1), u32Val, u32Mask, (MHAL_RGN_Cmdq_t *)pCmd);
}
