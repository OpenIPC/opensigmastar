#include <linux/kernel.h>
#include "../../../../../include/common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "mi_common_datatype.h"
#include "../../../drv/pub/mhal_vpe_common.h"
#include "../../../drv/pub/mhal_vpe.h"
#include "../../../drv/inc/hal_scl_common.h"
#include "../../../drv/inc/hal_scl_ctx.h"
#include "cam_os_wrapper.h"
#include "../../../drv/inc/hal_scl_debug.h"
#include "../inc/hal_scl_utility.h"
#include "../inc/hal_scl_irq.h"

#define HAL_SCL_UTILITY_INQUIRE_CNT     1000
#define HAL_SCL_UTILITY_DIRECT_CMDQ_CNT 128
#define HAL_SCL_UTILITY_SRAM_PORT_MAX   4
#define HAL_SCL_UTILITY_CMDQ_ERR_MASK   0x1700
#define HAL_SCL_UTILITY_CMDQ_POLL_FAIL  0x0400
#define HAL_SCL_UTILITY_POLL_CNT        200

void *g_pvDirectCmdqBuf = NULL;
MI_U32 g_u32DirectCmdqBufCnt = 0;
void *g_pvInquireBuf = NULL;
MI_U32 g_u32InquireBufCnt = 0;
void *g_apvSramTblBuffer[E_MHAL_SCL_PORT_MAX] = {NULL};
MI_U32 g_au32SramTblCnt[E_MHAL_SCL_PORT_MAX] = {0};

static void _HAL_SCL_UTILITY_W2BMskDirect(HAL_SCL_UTILITY_CmdReg_t *pstCmd)
{
    HAL_SCL_COMMON_RIU(pstCmd->u32Addr) =
        (HAL_SCL_COMMON_RIU(pstCmd->u32Addr) & ~pstCmd->u16Mask) | (pstCmd->u16Data & pstCmd->u16Mask);
}

static inline void _HAL_SCL_UTILITY_GetBufInfo(void **ppvRegBuf, MI_U32 **ppu32RegBufCnt, MI_U32 *pu32MaxCnt,
                                               HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MHalVpeDmaPort_e enPortId;

    if (enRegMd == E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF)
    {
        *ppvRegBuf = pstCtx ? pstCtx->pvInquireTbl : g_pvInquireBuf;
        *ppu32RegBufCnt = pstCtx ? &pstCtx->u32TblCnt : &g_u32InquireBufCnt;
        *pu32MaxCnt = HAL_SCL_UTILITY_INQUIRE_CNT;
    }
    else if (enRegMd >= E_HAL_SCL_UTILITY_REG_MODE_SRAM_TBL_BUF_0 && enRegMd <= E_HAL_SCL_UTILITY_REG_MODE_SRAM_TBL_BUF_3)
    {
        enPortId = enRegMd - E_HAL_SCL_UTILITY_REG_MODE_SRAM_TBL_BUF_0;
        *ppvRegBuf = pstCtx ? pstCtx->apvSramTbl[enPortId] : g_apvSramTblBuffer[enPortId];
        *ppu32RegBufCnt = pstCtx ? &pstCtx->au32SramTblCnt[enPortId] : &g_au32SramTblCnt[enPortId];
        *pu32MaxCnt = pstCtx ? HAL_SCL_CTX_SRAM_TBL_CNT : HAL_SCL_UTILITY_INQUIRE_CNT;
    }
    else if (enRegMd == E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF && pstCtx)
    {
        *ppvRegBuf = g_pvDirectCmdqBuf;
        *ppu32RegBufCnt = &g_u32DirectCmdqBufCnt;
        *pu32MaxCnt = HAL_SCL_UTILITY_DIRECT_CMDQ_CNT;
    }
    else
    {
        *ppvRegBuf = NULL;
        *ppu32RegBufCnt = NULL;
        *pu32MaxCnt = 0;
    }
}

static inline MI_BOOL _HAL_SCL_UTILITY_FindCmdInBuf(void *pvRegBuf, MI_U32 u32Reg, MI_U32 u32RegBufCnt, MI_U32 *pu32CmdId)
{
    MI_BOOL bNew = true;
    MI_U32 u32Id;
    HAL_SCL_UTILITY_CmdReg_t *pstCmd = (HAL_SCL_UTILITY_CmdReg_t *)pvRegBuf;

    *pu32CmdId = u32RegBufCnt;
    for (u32Id = 0; u32Id < u32RegBufCnt; u32Id++)
    {
        if (pstCmd[u32Id].u32Addr == u32Reg)
        {
            *pu32CmdId = u32Id;
            bNew = false;
            break;
        }
    }

    return bNew;
}

static inline void _HAL_SCL_UTILITY_ReadCmdqStatus(HAL_SCL_CTX_Config_t *pstCtx)
{
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInfo = (MHAL_CMDQ_CmdqInterface_t *)pstCtx->pvCmdqHandler;
    MI_U32 u32CmdqState = 0;
    MI_U32 u32Cnt = 0;

    pstCmdqInfo->MHAL_CMDQ_ReadStatusCmdq(pstCmdqInfo, &u32CmdqState);
    while (u32CmdqState & HAL_SCL_UTILITY_CMDQ_ERR_MASK)
    {
        u32Cnt++;
        CamOsMsSleep(100);
        pstCmdqInfo->MHAL_CMDQ_ReadStatusCmdq(pstCmdqInfo, &u32CmdqState);
        if ((u32CmdqState & HAL_SCL_UTILITY_CMDQ_ERR_MASK) && u32Cnt > 10)
        {
            HAL_SCL_ERR("[%s @ %d] Inst [%d] Cmdq Status Error [%x]\n", __FUNCTION__, 139, pstCtx->u16InstId, u32CmdqState);
            if (u32CmdqState & HAL_SCL_UTILITY_CMDQ_POLL_FAIL)
            {
                HAL_SCL_IRQ_ForceCmdqIrqEn(true, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            }
            else
            {
                pstCmdqInfo->MHAL_CMDQ_CmdqResetEngine(pstCmdqInfo);
            }
            break;
        }
    }
}

static inline void _HAL_SCL_UTILITY_AddRegToBuf(HAL_SCL_UTILITY_CmdReg_t *pstNewCmd, HAL_SCL_CTX_Config_t *pstCtx,
                                                void *pvRegBuf, MI_U32 *pu32RegBufCnt, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    HAL_SCL_UTILITY_CmdReg_t *pstCurCmd = (HAL_SCL_UTILITY_CmdReg_t *)pvRegBuf;
    MI_BOOL bNew;
    MI_U32 u32CmdId;

    if (enRegMd == E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF || enRegMd >= E_HAL_SCL_UTILITY_REG_MODE_SRAM_TBL_BUF_0)
    {
        bNew = true;
        u32CmdId = *pu32RegBufCnt;
    }
    else
    {
        bNew = _HAL_SCL_UTILITY_FindCmdInBuf(pvRegBuf, pstNewCmd->u32Addr, *pu32RegBufCnt, &u32CmdId);
    }

    if (bNew)
    {
        pstCurCmd[u32CmdId] = *pstNewCmd;
        (*pu32RegBufCnt)++;
    }
    else
    {
        pstCurCmd[u32CmdId].u16Mask |= pstNewCmd->u16Mask;
        pstCurCmd[u32CmdId].u16Data = (pstCurCmd[u32CmdId].u16Data & ~pstNewCmd->u16Mask) | pstNewCmd->u16Data;
    }
}

static inline void _HAL_SCL_UTILITY_PushRegFromBuf(HAL_SCL_CTX_Config_t *pstCtx, void *pvRegBuf, MI_U32 *pu32RegBufCnt,
                                                   HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    HAL_SCL_UTILITY_CmdReg_t *pstCmd = (HAL_SCL_UTILITY_CmdReg_t *)pvRegBuf;
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInfo = pstCtx ? (MHAL_CMDQ_CmdqInterface_t *)pstCtx->pvCmdqHandler : NULL;
    MI_U32 u32Idx;
    MI_S32 s32CmdqRet;

    if (pstCmdqInfo)
    {
        s32CmdqRet = pstCmdqInfo->MHAL_CMDQ_CheckBufAvailable(pstCmdqInfo, *pu32RegBufCnt + 10);
        if (!s32CmdqRet)
        {
            HAL_SCL_ERR("[%s @ %d] Inst [%d] Cmdq is Busy\n", __FUNCTION__, 199, pstCtx->u16InstId);
        }
        _HAL_SCL_UTILITY_ReadCmdqStatus(pstCtx);

        s32CmdqRet = pstCmdqInfo->MHAL_CMDQ_WriteRegCmdqMaskMulti(
            pstCmdqInfo, (MHAL_CMDQ_MultiCmdBufMask_t *)pvRegBuf, *pu32RegBufCnt);
        if (s32CmdqRet < *pu32RegBufCnt)
        {
            HAL_SCL_ERR("[%s @ %d] Inst [%d] InquireTbl Cmdq Write Multi Fail! Ret [%d] Cnt [%d]\n", __FUNCTION__, 206,
                        pstCtx->u16InstId, s32CmdqRet, *pu32RegBufCnt);
        }
    }
    else
    {
        for (u32Idx = 0; u32Idx < *pu32RegBufCnt; u32Idx++)
        {
            _HAL_SCL_UTILITY_W2BMskDirect(&pstCmd[u32Idx]);
        }
    }

    if (enRegMd == E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF || enRegMd >= E_HAL_SCL_UTILITY_REG_MODE_SRAM_TBL_BUF_0)
    {
        *pu32RegBufCnt = 0;
    }
}

void HAL_SCL_UTILITY_W2BMsk(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, void *pvCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    HAL_SCL_CTX_Config_t *pstCtx = (HAL_SCL_CTX_Config_t *)pvCtx;
    void *pvRegBuf = NULL;
    MI_U32 *pu32RegBufCnt = NULL;
    MI_U32 u32MaxCnt = 0;
    HAL_SCL_UTILITY_CmdReg_t stCmd;

    stCmd.u32Addr = u32Reg;
    stCmd.u16Data = u16Val;
    stCmd.u16Mask = u16Mask;

    _HAL_SCL_UTILITY_GetBufInfo(&pvRegBuf, &pu32RegBufCnt, &u32MaxCnt, pstCtx, enRegMd);
    if (!pvRegBuf || !pu32RegBufCnt)
    {
        if (enRegMd != E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU)
        {
            HAL_SCL_ERR("[%s @ %d] Get regBuf fail! enRegMd [%d] pvRegBuf [%px] pu32RegBufCnt [%px]\n", __FUNCTION__, 250,
                        enRegMd, pvRegBuf, pu32RegBufCnt);
        }
        _HAL_SCL_UTILITY_W2BMskDirect(&stCmd);
        return;
    }

    if (*pu32RegBufCnt >= u32MaxCnt)
    {
        HAL_SCL_ERR("[%s @ %d] Cnt [%d] over max [%d] \n", __FUNCTION__, 259, *pu32RegBufCnt, u32MaxCnt);
        return;
    }
    _HAL_SCL_UTILITY_AddRegToBuf(&stCmd, pstCtx, pvRegBuf, pu32RegBufCnt, enRegMd);
}

void HAL_SCL_UTILITY_RegFire(void *pvCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    HAL_SCL_CTX_Config_t *pstCtx = (HAL_SCL_CTX_Config_t *)pvCtx;
    void *pvRegBuf = NULL;
    MI_U32 *pu32RegBufCnt = NULL;
    MI_U32 u32MaxCnt = 0;

    _HAL_SCL_UTILITY_GetBufInfo(&pvRegBuf, &pu32RegBufCnt, &u32MaxCnt, pstCtx, enRegMd);
    if (!pvRegBuf || !pu32RegBufCnt)
    {
        if (enRegMd != E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU)
        {
            HAL_SCL_ERR("[%s @ %d] Get regBuf fail! enRegMd [%d] pvRegBuf [%px] pu32RegBufCnt [%px]\n", __FUNCTION__, 278,
                        enRegMd, pvRegBuf, pu32RegBufCnt);
        }
        return;
    }
    _HAL_SCL_UTILITY_PushRegFromBuf(pstCtx, pvRegBuf, pu32RegBufCnt, enRegMd);
}

MI_BOOL HAL_SCL_UTILITY_PollWait(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, MI_U32 u32MsTime)
{
    MI_U16 u16WaitCnt = HAL_SCL_UTILITY_POLL_CNT;

    while (!(HAL_SCL_COMMON_RIU(u32Reg) & u16Val & u16Mask))
    {
        if (!u16WaitCnt)
        {
            HAL_SCL_ERR("[%s @ %d] Wait Reg [0x%x] Val [0x%x] Msk [0x%x] Time Out\n", __FUNCTION__, 294, u32Reg, u16Val,
                        u16Mask);
            return false;
        }
        CamOsMsSleep(u32MsTime);
        u16WaitCnt--;
    }

    return true;
}

MI_U64 HAL_SCL_UTILITY_GetTimeStamp(void)
{
    MI_U64 u64TimeStamp;
    CamOsTimespec_t stRes;

    CamOsGetMonotonicTime(&stRes);
    u64TimeStamp = stRes.nSec * 1000000 + stRes.nNanoSec / 1000;

    return u64TimeStamp;
}

void HAL_SCL_UTILITY_Init(void)
{
    MHalVpeDmaPort_e enPortId;

    g_pvInquireBuf = CamOsMemAlloc(HAL_SCL_UTILITY_INQUIRE_CNT * sizeof(HAL_SCL_UTILITY_CmdReg_t));
    g_u32InquireBufCnt = 0;
    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < HAL_SCL_UTILITY_SRAM_PORT_MAX; enPortId++)
    {
        g_apvSramTblBuffer[enPortId] = CamOsMemAlloc(HAL_SCL_UTILITY_INQUIRE_CNT * sizeof(HAL_SCL_UTILITY_CmdReg_t));
        g_au32SramTblCnt[enPortId] = 0;
    }
    g_pvDirectCmdqBuf = CamOsMemAlloc(HAL_SCL_UTILITY_DIRECT_CMDQ_CNT * sizeof(HAL_SCL_UTILITY_CmdReg_t));
    g_u32DirectCmdqBufCnt = 0;
}

void HAL_SCL_UTILITY_Deinit(void)
{
    MHalVpeDmaPort_e enPortId;

    CamOsMemRelease(g_pvInquireBuf);
    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < HAL_SCL_UTILITY_SRAM_PORT_MAX; enPortId++)
    {
        CamOsMemRelease(g_apvSramTblBuffer[enPortId]);
    }
    CamOsMemRelease(g_pvDirectCmdqBuf);
}
