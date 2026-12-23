#include <linux/kernel.h>
#include "ms_platform.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../common/rgn_debug.h"
#include "../../common/hal_rgn_st.h"
#include "../../../drv/inc/drv_rgn_ctx.h"
#include "../inc/hal_rgn_util.h"

#define RGN_RIU_BASE              0xFD000000
#define RGN_REG(u32Reg)           (*(volatile u16 *)(RGN_RIU_BASE + ((u32Reg) << 1)))

void HalRgnUtilUpdateRegByCmdq(DrvRgnCtxCmdqContain_t *ptCmdqContain)
{
    u32                          i;
    MHAL_CMDQ_MultiCmdBufMask_t *ptCmdqMultiCmdqBuf = ptCmdqContain->pvCmdqBuf;

    if (ptCmdqContain->pstCmdqInf && ptCmdqContain->pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti)
    {
        ptCmdqContain->pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti(ptCmdqContain->pstCmdqInf, ptCmdqMultiCmdqBuf,
                                                                   ptCmdqContain->u32CmdqCnt);
    }
    else
    {
        for (i = 0; i < ptCmdqContain->u32CmdqCnt; i++)
        {
            HalRgnUtilWrite2ByteMskDirect(ptCmdqMultiCmdqBuf[i].u32RegAddr, ptCmdqMultiCmdqBuf[i].u16RegValue,
                                          ptCmdqMultiCmdqBuf[i].u16Mask);
        }
    }
    ptCmdqContain->u32CmdqCnt = 0;
}

void HalRgnUtilUpdatRegByMemCmdq(DrvRgnCtxCmdqContain_t *ptCmdqContain)
{
    u32                          i;
    MHAL_CMDQ_MultiCmdBufMask_t *ptMemCmdqMultiCmdqBuf = ptCmdqContain->pvCmdqBuf;

    if (ptCmdqContain->pstCmdqInf && ptCmdqContain->pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti)
    {
        ptCmdqContain->pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti(ptCmdqContain->pstCmdqInf, ptMemCmdqMultiCmdqBuf,
                                                                   ptCmdqContain->u32CmdqCnt);
    }
    else
    {
        for (i = 0; i < ptCmdqContain->u32CmdqCnt; i++)
        {
            HalRgnUtilWrite2ByteMskDirect(ptMemCmdqMultiCmdqBuf[i].u32RegAddr, ptMemCmdqMultiCmdqBuf[i].u16RegValue,
                                          ptMemCmdqMultiCmdqBuf[i].u16Mask);
        }
    }
    ptCmdqContain->u32CmdqCnt = 0;
}

void HalRgnUtilFillRegInCmdqBuf(DrvRgnCtxCmdqContain_t *ptCmdqContain, u32 u32Reg, u16 u16Val, u16 u16Msk)
{
    MHAL_CMDQ_MultiCmdBufMask_t *ptCmdqMultiCmdqBuf = ptCmdqContain->pvCmdqBuf;

    ptCmdqMultiCmdqBuf[ptCmdqContain->u32CmdqCnt].u16Mask     = u16Msk;
    ptCmdqMultiCmdqBuf[ptCmdqContain->u32CmdqCnt].u16RegValue = u16Val;
    ptCmdqMultiCmdqBuf[ptCmdqContain->u32CmdqCnt].u32RegAddr  = u32Reg;
    ptCmdqContain->u32CmdqCnt++;
}

void HalRgnUtilFillRegInMemCmdqBuf(DrvRgnCtxCmdqContain_t *ptCmdqContain, u32 u32Reg, u16 u16Val, u16 u16Msk)
{
    MHAL_CMDQ_MultiCmdBufMask_t *ptMemCmdqMultiCmdqBuf = ptCmdqContain->pvCmdqBuf;

    ptMemCmdqMultiCmdqBuf[ptCmdqContain->u32CmdqCnt].u16Mask     = u16Msk;
    ptMemCmdqMultiCmdqBuf[ptCmdqContain->u32CmdqCnt].u16RegValue = u16Val;
    ptMemCmdqMultiCmdqBuf[ptCmdqContain->u32CmdqCnt].u32RegAddr  = u32Reg;
    ptCmdqContain->u32CmdqCnt++;
}

void HalRgnUtilWrite2Byte(u32 u32Reg, u16 u16Val, void *pCtx)
{
    DrvRgnCtxCmdqContain_t *ptCmdqContain = pCtx;

    if (ptCmdqContain && ptCmdqContain->pvCmdqBuf)
    {
        HalRgnUtilFillRegInCmdqBuf(ptCmdqContain, u32Reg, u16Val, 0xFFFF);
    }
}

u16 HalRgnUtilRead2Byte(u32 u32Reg)
{
    return RGN_REG(u32Reg);
}

void HalRgnUtilWrite2ByteMsk(u32 u32Reg, u16 u16Val, u16 u16Mask, void *pCtx)
{
    DrvRgnCtxCmdqContain_t *ptCmdqContain = pCtx;

    if (ptCmdqContain && ptCmdqContain->pvCmdqBuf)
    {
        HalRgnUtilFillRegInCmdqBuf(ptCmdqContain, u32Reg, u16Val, u16Mask);
    }
}

void HalRgnUtilWrite2ByteMskDirect(u32 u32Reg, u16 u16Val, u16 u16Mask)
{
    RGN_REG(u32Reg) = (RGN_REG(u32Reg) & ~u16Mask) | (u16Val & u16Mask);
}

void HalRgnUtilRegisterUpdate(void *pCtx)
{
    DrvRgnCtxCmdqContain_t *ptCmdqContain = pCtx;

    if (ptCmdqContain && ptCmdqContain->u32CmdqCnt)
    {
        HalRgnUtilUpdateRegByCmdq(ptCmdqContain);
    }
}
