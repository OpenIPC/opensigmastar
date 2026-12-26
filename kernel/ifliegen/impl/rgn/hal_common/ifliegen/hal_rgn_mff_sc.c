#include "hal_rgn_mff.h"
#include "hal_rgn_mff_sc.h"
#include "rgn_debug.h"
#include "cam_os_wrapper.h"
#include "hal_rgn_cmdq.h"
#include "rgn_macros.h"

static void _HAL_RGN_MFF_SclSetWin(const HAL_RGN_MFF_Dev_t *pstMffDev, const MHAL_RGN_MffWindowConfig_t *pstWin, MS_U32 u32Index)
{
    MHAL_RGN_Cmdq_t *pstRgnCmdq = pstMffDev->stMffDev.stRgnDev.pstRgnCmdq;
    MS_U16 u16XStart = pstWin->stRect.u32X;
    MS_U16 u16YStart = pstWin->stRect.u32Y;
    MS_U16 u16XEnd = u16XStart + pstWin->stRect.u32Width;
    MS_U16 u16YEnd = u16YStart + pstWin->stRect.u32Height;
    MS_U16 u16Offset = u32Index << 4;

    HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x40 + u16Offset, pstWin->bEn ? 1 : 0, 0x1, pstRgnCmdq);
    if (pstWin->eColorMode == E_MHAL_RGN_MFF_COLOR_MODE_YUV)
    {
        MS_U8 u8V = pstWin->u32Color & 0xff;
        MS_U8 u8Y = (pstWin->u32Color >> 16) & 0xff;
        MS_U8 u8U = (pstWin->u32Color >> 8) & 0xff;

        HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x42 + u16Offset, u16XStart, 0xffff, pstRgnCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x44 + u16Offset, u16XEnd, 0xffff, pstRgnCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x46 + u16Offset, u16YStart, 0xffff, pstRgnCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x48 + u16Offset, u16YEnd, 0xffff, pstRgnCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x4a + u16Offset, u8Y | (u8U << 8), 0xffff, pstRgnCmdq);
        HAL_RGN_CMDQ_W2BMSK(pstMffDev->u32CoverRegBase + 0x4c + u16Offset, u8V, 0xff, pstRgnCmdq);
    }
}

void HAL_RGN_MFF_ScProcess(HAL_RGN_MFF_Dev_t *pstMffDev)
{
    MS_S32 i;

    for (i = 0; i < pstMffDev->stCoverWinDev.u32WinNum; i++)
    {
        _HAL_RGN_MFF_SclSetWin(pstMffDev, &pstMffDev->stCoverWinDev.pastWin[i], i);
    }
}
