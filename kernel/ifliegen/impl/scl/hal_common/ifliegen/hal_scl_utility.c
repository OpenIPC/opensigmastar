#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_scl_datatype.h"
#include "mi_common_internal.h"
#include "mi_print.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_scl_impl_datatype.h"
#include "hal_scl_irq.h"
#include "hal_scl_utility.h"
#include "scl_macros.h"

#define HAL_SCL_UTILITY_INQUIRE_CNT       1000
#define HAL_SCL_UTILITY_DIRECT_CMDQ_CNT   128
#define HAL_SCL_UTILITY_SRAM_TBL_NUM      3
#define HAL_SCL_UTILITY_SRAM_TBL_CNT      352
#define HAL_SCL_UTILITY_CMDQ_ERR_MASK     0x0300
#define HAL_SCL_UTILITY_CMDQ_POLL_FAIL    0x40000
#define HAL_SCL_UTILITY_POLL_CNT          200

static void _HAL_SCL_UTILITY_W2BMskDirect(HAL_SCL_UTILITY_CmdReg_t *pstCmd)
{
    HAL_SCL_UTILITY_RIU(pstCmd->u32Addr) =
        (HAL_SCL_UTILITY_RIU(pstCmd->u32Addr) & ~pstCmd->u16Mask) | (pstCmd->u16Data & pstCmd->u16Mask);
}

static void _HAL_SCL_UTILITY_GetBufInfo(void **ppvRegBuf, MI_U32 **ppu32RegBufCnt, MI_U32 *pu32MaxCnt,
                                        MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MHalSclDmaPort_e enPortId;

    if (enRegMd == E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF && pstCtx)
    {
        *ppvRegBuf = pstCtx->stHalTopRes.pvInquireTbl;
        *ppu32RegBufCnt = &pstCtx->stHalTopRes.u32TblCnt;
        *pu32MaxCnt = HAL_SCL_UTILITY_INQUIRE_CNT;
    }
    else if (enRegMd >= E_HAL_SCL_UTILITY_REG_MODE_SRAM_TBL_BUF_0 && enRegMd <= E_HAL_SCL_UTILITY_REG_MODE_SRAM_TBL_BUF_8)
    {
        enPortId = enRegMd - E_HAL_SCL_UTILITY_REG_MODE_SRAM_TBL_BUF_0;
        *ppvRegBuf = g_stSclModRes.apvSramTblBuffer[enPortId];
        *ppu32RegBufCnt = &g_stSclModRes.au32SramTblCnt[enPortId];
        *pu32MaxCnt = HAL_SCL_UTILITY_SRAM_TBL_CNT;
    }
    else if (enRegMd == E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF && pstCtx)
    {
        *ppvRegBuf = g_stSclModRes.vDirectCmdqBuf;
        *ppu32RegBufCnt = &g_stSclModRes.u32DirectCmdqBufCnt;
        *pu32MaxCnt = HAL_SCL_UTILITY_DIRECT_CMDQ_CNT;
    }
    else
    {
        *ppvRegBuf = NULL;
        *ppu32RegBufCnt = NULL;
        *pu32MaxCnt = 0;
    }
}

static MI_BOOL _HAL_SCL_UTILITY_FindCmdInBuf(void *pvRegBuf, MI_U32 u32Reg, MI_U32 u32RegBufCnt, MI_U32 *pu32CmdId)
{
    HAL_SCL_UTILITY_CmdReg_t *pstCmd = (HAL_SCL_UTILITY_CmdReg_t *)pvRegBuf;
    MI_BOOL bNew = TRUE;
    MI_U32 u32Id;

    for (u32Id = 0; u32Id < u32RegBufCnt; u32Id++)
    {
        if (pstCmd[u32Id].u32Addr == u32Reg)
        {
            *pu32CmdId = u32Id;
            bNew = FALSE;
            break;
        }
    }

    return bNew;
}

static void _HAL_SCL_UTILITY_ReadCmdqStatus(MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInfo = g_stSclModRes.stDevRes[pstCtx->devId].pstCmdQInf;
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
            DBG_ERR(133, "dev %u chn %u Cmdq Status Error [%x]\n", pstCtx->devId, pstCtx->chnId, u32CmdqState);
            if (u32CmdqState & HAL_SCL_UTILITY_CMDQ_POLL_FAIL)
                HAL_SCL_IRQ_ForceCmdqIrqEn(TRUE, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            else
                pstCmdqInfo->MHAL_CMDQ_CmdqResetEngine(pstCmdqInfo);
            break;
        }
    }
}

static void _HAL_SCL_UTILITY_AddRegToBuf(HAL_SCL_UTILITY_CmdReg_t *pstNewCmd, void *pvRegBuf, MI_U32 *pu32RegBufCnt,
                                         HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    HAL_SCL_UTILITY_CmdReg_t *pstCurCmd = (HAL_SCL_UTILITY_CmdReg_t *)pvRegBuf;
    MI_BOOL bNew;
    MI_U32 u32CmdId = 0;

    if (enRegMd == E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF || enRegMd >= E_HAL_SCL_UTILITY_REG_MODE_SRAM_TBL_BUF_0)
    {
        bNew = TRUE;
        u32CmdId = *pu32RegBufCnt;
    }
    else
    {
        bNew = _HAL_SCL_UTILITY_FindCmdInBuf(pvRegBuf, pstNewCmd->u32Addr, *pu32RegBufCnt, &u32CmdId);
        u32CmdId = bNew ? *pu32RegBufCnt : u32CmdId;
    }

    pstCurCmd = &pstCurCmd[u32CmdId];
    if (bNew)
    {
        CamOsMemcpy(pstCurCmd, pstNewCmd, sizeof(HAL_SCL_UTILITY_CmdReg_t));
        *pu32RegBufCnt = *pu32RegBufCnt + 1;
    }
    else
    {
        pstCurCmd->u16Mask |= pstNewCmd->u16Mask;
        pstCurCmd->u16Data = (pstCurCmd->u16Data & ~pstNewCmd->u16Mask) | pstNewCmd->u16Data;
    }
}

static void _HAL_SCL_UTILITY_PushRegFromBuf(MI_SCL_IMPL_ChnRes_t *pstCtx, void *pvRegBuf, MI_U32 *pu32RegBufCnt,
                                            HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    HAL_SCL_UTILITY_CmdReg_t *pstCmd = (HAL_SCL_UTILITY_CmdReg_t *)pvRegBuf;
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInfo;
    MI_U32 u32Idx = 0;
    MI_S32 s32CmdqRet;

    pstCmdqInfo = pstCtx ? g_stSclModRes.stDevRes[pstCtx->devId].pstCmdQInf : NULL;
    if (pstCmdqInfo)
    {
        s32CmdqRet = pstCmdqInfo->MHAL_CMDQ_CheckBufAvailable(pstCmdqInfo, *pu32RegBufCnt + 10);
        if (!s32CmdqRet)
            DBG_ERR(201, "dev %u chn %u Cmdq is Busy\n", pstCtx->devId, pstCtx->chnId);

        _HAL_SCL_UTILITY_ReadCmdqStatus(pstCtx);
        s32CmdqRet = pstCmdqInfo->MHAL_CMDQ_WriteRegCmdqMaskMulti(pstCmdqInfo, pvRegBuf, *pu32RegBufCnt);
        if (s32CmdqRet < *pu32RegBufCnt)
            DBG_ERR(209, "dev %u chn %u InquireTbl Cmdq Write Multi Fail! Ret [%d] Cnt [%d]\n", pstCtx->devId, pstCtx->chnId,
                    s32CmdqRet, *pu32RegBufCnt);
    }
    else
    {
        for (u32Idx = 0; u32Idx < *pu32RegBufCnt; u32Idx++)
            _HAL_SCL_UTILITY_W2BMskDirect(&pstCmd[u32Idx]);
    }

    if (enRegMd == E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF || enRegMd >= E_HAL_SCL_UTILITY_REG_MODE_SRAM_TBL_BUF_0)
        *pu32RegBufCnt = 0;
}

void HAL_SCL_UTILITY_W2BMsk(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, void *pvCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_SCL_IMPL_ChnRes_t *pstCtx = (MI_SCL_IMPL_ChnRes_t *)pvCtx;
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
            DBG_ERR(247, " Get regBuf fail! enRegMd [%d] pvRegBuf [%px] pu32RegBufCnt [%px]\n", enRegMd, pvRegBuf, pu32RegBufCnt);
        _HAL_SCL_UTILITY_W2BMskDirect(&stCmd);
        return;
    }

    if (*pu32RegBufCnt >= u32MaxCnt)
    {
        DBG_ERR(256, " Cnt [%d] over max [%d] \n", *pu32RegBufCnt, u32MaxCnt);
        return;
    }
    _HAL_SCL_UTILITY_AddRegToBuf(&stCmd, pvRegBuf, pu32RegBufCnt, enRegMd);
}

void HAL_SCL_UTILITY_RegFire(void *pvCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_SCL_IMPL_ChnRes_t *pstCtx = (MI_SCL_IMPL_ChnRes_t *)pvCtx;
    void *pvRegBuf = NULL;
    MI_U32 *pu32RegBufCnt = NULL;
    MI_U32 u32MaxCnt = 0;

    _HAL_SCL_UTILITY_GetBufInfo(&pvRegBuf, &pu32RegBufCnt, &u32MaxCnt, pstCtx, enRegMd);
    if (!pvRegBuf || !pu32RegBufCnt)
    {
        if (enRegMd != E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU)
            DBG_ERR(275, " Get regBuf fail! enRegMd [%d] pvRegBuf [%px] pu32RegBufCnt [%px]\n", enRegMd, pvRegBuf, pu32RegBufCnt);
        return;
    }
    _HAL_SCL_UTILITY_PushRegFromBuf(pstCtx, pvRegBuf, pu32RegBufCnt, enRegMd);
}

MI_BOOL HAL_SCL_UTILITY_PollWait(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, MI_U32 u32MsTime)
{
    MI_U16 u16WaitCnt = HAL_SCL_UTILITY_POLL_CNT;

    while (!(HAL_SCL_UTILITY_RIU(u32Reg) & u16Val & u16Mask))
    {
        if (!u16WaitCnt)
        {
            DBG_ERR(291, "Wait Reg [0x%x] Val [0x%x] Msk [0x%x] Time Out\n", u32Reg, u16Val, u16Mask);
            return FALSE;
        }
        CamOsMsSleep(u32MsTime);
        u16WaitCnt--;
    }

    return TRUE;
}

MI_U64 HAL_SCL_UTILITY_GetTimeStamp(void)
{
    MI_U64 u64TimeStamp;
    CamOsTimespec_t stRes;

    CamOsGetMonotonicTime(&stRes);
    u64TimeStamp = (MI_U64)stRes.nSec * 1000000 + stRes.nNanoSec / 1000;

    return u64TimeStamp;
}

void HAL_SCL_UTILITY_Init(void)
{
    MI_U32 u32Idx;

    for (u32Idx = 0; u32Idx < HAL_SCL_UTILITY_SRAM_TBL_NUM; u32Idx++)
    {
        g_stSclModRes.apvSramTblBuffer[u32Idx] = CamOsMemAlloc(HAL_SCL_UTILITY_SRAM_TBL_CNT * sizeof(HAL_SCL_UTILITY_CmdReg_t));
        g_stSclModRes.au32SramTblCnt[u32Idx] = 0;
        if (!g_stSclModRes.apvSramTblBuffer[u32Idx])
            DBG_ERR(322, "apvSramTblBuffer %d mem alloc failed !\n", u32Idx);
    }

    g_stSclModRes.vDirectCmdqBuf = CamOsMemAlloc(HAL_SCL_UTILITY_DIRECT_CMDQ_CNT * sizeof(HAL_SCL_UTILITY_CmdReg_t));
    g_stSclModRes.u32DirectCmdqBufCnt = 0;
    if (!g_stSclModRes.vDirectCmdqBuf)
        DBG_ERR(331, "vDirectCmdqBuf mem alloc failed !\n");
}

void HAL_SCL_UTILITY_Deinit(void)
{
    MI_U32 u32Idx;

    for (u32Idx = 0; u32Idx < HAL_SCL_UTILITY_SRAM_TBL_NUM; u32Idx++)
    {
        if (g_stSclModRes.apvSramTblBuffer[u32Idx])
        {
            CamOsMemRelease(g_stSclModRes.apvSramTblBuffer[u32Idx]);
            g_stSclModRes.apvSramTblBuffer[u32Idx] = NULL;
        }
    }

    if (g_stSclModRes.vDirectCmdqBuf)
    {
        CamOsMemRelease(g_stSclModRes.vDirectCmdqBuf);
        g_stSclModRes.vDirectCmdqBuf = NULL;
    }
}

MI_S8 HAL_SCL_UTILITY_CmdqDelay(void *pvCtx, MI_U16 u16DelayTimeNs)
{
    MI_SCL_IMPL_ChnRes_t *     pstCtx = pvCtx;
    MHAL_CMDQ_CmdqInterface_t *pstCmdQInf;
    MI_S32                     s32Ret = -1;

    if (pstCtx)
    {
        pstCmdQInf = g_stSclModRes.stDevRes[pstCtx->devId].pstCmdQInf;
        if (pstCmdQInf && pstCmdQInf->MHAL_CMDQ_CmdDelay)
        {
            s32Ret = pstCmdQInf->MHAL_CMDQ_CmdDelay(pstCmdQInf, u16DelayTimeNs);
            if (s32Ret)
            {
                DBG_ERR(369, "[%s @ %d]Cmdq delay failure!\n", __FUNCTION__, 369);
            }
        }
    }
    return s32Ret;
}
