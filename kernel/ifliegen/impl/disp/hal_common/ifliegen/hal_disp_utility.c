#include "hal_disp_utility.h"
#include "disp_debug.h"
#include "disp_macros.h"
#include "drv_disp_os.h"
#include "mhal_cmdq.h"

#define HAL_DISP_UTILITY_NUM            1
#define HAL_DISP_UTILITY_CMDQ_MAX_CNT   384
#define HAL_DISP_UTILITY_CMDQ_CMD_CNT   32
#define HAL_DISP_UTILITY_CMDQ_DELAY     0xFFFF02
#define HAL_DISP_UTILITY_CMDQ_WAIT_DONE 0xFFFF04

#define HAL_DISP_UTILITY_RIU_BASE 0xFD000000

#define RIU_READ_2BYTE(addr)       (*(volatile MI_U16 *)(HAL_DISP_UTILITY_RIU_BASE + (addr)))
#define RIU_READ_4BYTE(addr)       (*(volatile MI_U32 *)(HAL_DISP_UTILITY_RIU_BASE + (addr)))
#define RIU_WRITE_BYTE(addr, val)  (*(volatile MI_U8 *)(HAL_DISP_UTILITY_RIU_BASE + (addr)) = (val))
#define RIU_READ_BYTE(addr)        (*(volatile MI_U8 *)(HAL_DISP_UTILITY_RIU_BASE + (addr)))
#define RIU_WRITE_2BYTE(addr, val) (*(volatile MI_U16 *)(HAL_DISP_UTILITY_RIU_BASE + (addr)) = (val))

#define R2BYTE(u32Reg)         RIU_READ_2BYTE((u32Reg) << 1)
#define R4BYTE(u32Reg)         RIU_READ_4BYTE((u32Reg) << 1)
#define W2BYTE(u32Reg, u16Val) RIU_WRITE_2BYTE((u32Reg) << 1, u16Val)
#define WBYTEMSK(u32Reg, u8Val, u8Mask)                    \
    RIU_WRITE_BYTE((((u32Reg) << 1) - ((u32Reg)&1)),       \
                   (RIU_READ_BYTE((((u32Reg) << 1) - ((u32Reg)&1))) & ~(u8Mask)) | ((u8Val) & (u8Mask)))
#define W2BYTEMSK(u32Reg, u16Val, u16Mask) \
    RIU_WRITE_2BYTE((u32Reg) << 1, (RIU_READ_2BYTE((u32Reg) << 1) & ~(u16Mask)) | ((u16Val) & (u16Mask)))

#define DISP_DBG_REG(lv, u32Reg, u16Val, u16Mask)                                              \
    DRV_DISP_OS_Printf(lv, "\001" "7wriu -w 0x%04x%02x 0x%04hx \n", (u32Reg) >> 8, (u32Reg)&0xFF, \
                       (MI_U16)(HAL_DISP_UTILITY_R2BYTEMaskDirect(u32Reg, ~(u16Mask)) | ((u16Val) & (u16Mask))))

DRV_DISP_OS_MutexConfig_t g_stDispUtilityMutexCfg;
MI_U32 g_u32DispUtilityCmdqInitFlag = 0;
HAL_DISP_UTILITY_CmdqContext_t g_stDispUtilityCmdqCtx[HAL_DISP_UTILITY_NUM];
HAL_DISP_UTILITY_RegAccessMode_e g_eDispRegAccessMode[HAL_DISP_UTILITY_NUM] = {E_DISP_UTILITY_REG_ACCESS_CMDQ};

static void _HAL_DISP_UTILITY_SetInitFlagByIdx(MI_U32 u32CtxId, MI_U8 bEnable)
{
    if (bEnable)
    {
        g_u32DispUtilityCmdqInitFlag |= 1 << u32CtxId;
    }
    else
    {
        g_u32DispUtilityCmdqInitFlag &= ~(1 << u32CtxId);
    }
}

static MI_U8 _HAL_DISP_UTILITY_GetInitFlagByIdx(MI_U32 u32CtxId)
{
    return g_u32DispUtilityCmdqInitFlag & (1 << u32CtxId) ? 1 : 0;
}

static MI_U32 _HAL_DISP_UTILITY_GetInitFlag(void)
{
    return g_u32DispUtilityCmdqInitFlag;
}

static void *_HAL_DISP_UTILITY_GetDirectCmdqBuffer(HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx)
{
    return pstCmdqCtx->pvDirectCmdqBuffer;
}

static void *_HAL_DISP_UTILITY_GetDirectCmdqCnt(HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx)
{
    return &pstCmdqCtx->u32DirectCmdqCnt;
}

static void *_HAL_DISP_UTILITY_GetCmdqCmdBuffer(HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx)
{
    return pstCmdqCtx->pvCmdqCmdBuffer;
}

static void *_HAL_DISP_UTILITY_GetCmdqCmdCnt(HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx)
{
    return &pstCmdqCtx->u32CmdqCmdCnt;
}

static MI_U8 _HAL_DISP_UTILITY_AddWriteRegCmdqMaskMulti(MHAL_CMDQ_CmdqInterface_t *pstCmdqInf, void *pvCmdqBuffer,
                                                        MI_U32 u32CmdqCmdCnt)
{
    MI_U8 bRet = 0;
    MI_S32 s32CmdqRet;
    MI_U32 u32CmdqState = 0;
    MI_U32 i;
    HAL_DISP_UTILITY_CmdReg_t *pstCmdReg;

    if (pstCmdqInf && pstCmdqInf->MHAL_CMDQ_ReadStatusCmdq && pvCmdqBuffer && u32CmdqCmdCnt)
    {
        DISP_DBG(100, DISP_DBG_LEVEL_CMDQ, ", Cnt:%d, Buff:%px\n", u32CmdqCmdCnt, pvCmdqBuffer);
        pstCmdReg = (HAL_DISP_UTILITY_CmdReg_t *)pvCmdqBuffer;
        for (i = 0; i < u32CmdqCmdCnt; i++)
        {
            DISP_DBG(106, DISP_DBG_LEVEL_CMDQ, ", Addr [0x%04x%02x] Val [0x%04x] Mask [0x%04x]\n",
                     (pstCmdReg->u32Addr & 0x00FFFFFF) >> 8, (pstCmdReg->u32Addr & 0xFF) >> 1, pstCmdReg->u16Data,
                     pstCmdReg->u16Mask);
            DISP_DBG_REG(DISP_DBG_LEVEL_CMDQ_REG, pstCmdReg->u32Addr, pstCmdReg->u16Data, pstCmdReg->u16Mask);
            pstCmdReg++;
        }
        while (pstCmdqInf->MHAL_CMDQ_CheckBufAvailable(pstCmdqInf, u32CmdqCmdCnt + 10) == 0)
        {
            pstCmdqInf->MHAL_CMDQ_ReadStatusCmdq(pstCmdqInf, &u32CmdqState);
            if (u32CmdqState & 0x300)
            {
                DISP_ERR(125, ", Cmdq Status Error\n");
                pstCmdqInf->MHAL_CMDQ_CmdqResetEngine(pstCmdqInf);
            }
        }
        s32CmdqRet = pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti(pstCmdqInf, (MHAL_CMDQ_MultiCmdBufMask_t *)pvCmdqBuffer,
                                                                 u32CmdqCmdCnt);
        if (s32CmdqRet < u32CmdqCmdCnt)
        {
            DISP_ERR(134, ", DirectCmdqTbl Cmdq Write Multi Fail, Ret [%d] Cnt [%d]\n", s32CmdqRet, u32CmdqCmdCnt);
        }
        bRet = 1;
    }
    else
    {
        DISP_ERR(141, ", pstCmdqInf:%px, CmdqCnt:%d, Buffer:%px\n", pstCmdqInf, u32CmdqCmdCnt, pvCmdqBuffer);
    }
    return bRet;
}

static void _HAL_DISP_UTILITY_DirectCmdqWriteWithCmdqCmd(void *pvCtxIn)
{
    MI_U32 i;
    HAL_DISP_UTILITY_CmdqCmd_t *pstCmdqCmdPre = NULL;
    HAL_DISP_UTILITY_CmdqCmd_t *pstCmdqCmdCur = NULL;
    HAL_DISP_UTILITY_CmdReg_t *pvCmdqBuffer = NULL;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = (HAL_DISP_UTILITY_CmdqContext_t *)pvCtxIn;
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf = pstCmdqCtx->pvCmdqInf;
    MI_U32 *pu32DirectCmdqCnt = _HAL_DISP_UTILITY_GetDirectCmdqCnt(pstCmdqCtx);
    void *pvDirctCmdqBuffer = _HAL_DISP_UTILITY_GetDirectCmdqBuffer(pstCmdqCtx);
    MI_U32 *pu32CmdqCmdCnt = _HAL_DISP_UTILITY_GetCmdqCmdCnt(pstCmdqCtx);
    void *pvCmdqCmdBuffer = _HAL_DISP_UTILITY_GetCmdqCmdBuffer(pstCmdqCtx);
    MI_U32 u32CmdqBufferCnt;

    DISP_DBG(170, DISP_DBG_LEVEL_CMDQ, ", CmdqCmdCnt:%d, DirectCmdqCnt:%d\n", *pu32CmdqCmdCnt, *pu32DirectCmdqCnt);
    for (i = 0; i < *pu32CmdqCmdCnt; i++)
    {
        pstCmdqCmdCur = (HAL_DISP_UTILITY_CmdqCmd_t *)pvCmdqCmdBuffer + i;
        if (i)
        {
            pstCmdqCmdPre = (HAL_DISP_UTILITY_CmdqCmd_t *)pvCmdqCmdBuffer + (i - 1);
        }
        else
        {
            pstCmdqCmdPre = NULL;
        }
        if (pstCmdqCmdPre)
        {
            pvCmdqBuffer = (HAL_DISP_UTILITY_CmdReg_t *)pvDirctCmdqBuffer + pstCmdqCmdPre->u32CmdqBufIdx;
            u32CmdqBufferCnt = pstCmdqCmdCur->u32CmdqBufIdx - pstCmdqCmdPre->u32CmdqBufIdx;
        }
        else
        {
            pvCmdqBuffer = pvDirctCmdqBuffer;
            u32CmdqBufferCnt = pstCmdqCmdCur->u32CmdqBufIdx;
        }
        if (u32CmdqBufferCnt)
        {
            _HAL_DISP_UTILITY_AddWriteRegCmdqMaskMulti(pstCmdqInf, pvCmdqBuffer, u32CmdqBufferCnt);
        }
        if (pstCmdqCmdCur->u32Addr == HAL_DISP_UTILITY_CMDQ_DELAY)
        {
            DISP_DBG(201, DISP_DBG_LEVEL_CMDQ, ", DelayCmd Time [%d]\n", pstCmdqCmdCur->u32Time);
            HAL_DISP_UTILITY_AddDelayCmd(pstCmdqCtx, pstCmdqCmdCur->u32Time);
        }
        else if (pstCmdqCmdCur->u32Addr == HAL_DISP_UTILITY_CMDQ_WAIT_DONE)
        {
            DISP_DBG(207, DISP_DBG_LEVEL_CMDQ, ", WaitDone\n");
            HAL_DISP_UTILITY_AddWaitCmd(pstCmdqCtx);
        }
        else
        {
            DISP_DBG(212, DISP_DBG_LEVEL_CMDQ, ", PollCmd [0x%04x%02x] Val [0x%04x] Mask [0x%04x] Time [%x]\n",
                     (pstCmdqCmdCur->u32Addr & 0x00FFFFFF) >> 8, (pstCmdqCmdCur->u32Addr & 0xFF) >> 1,
                     pstCmdqCmdCur->u16Data, pstCmdqCmdCur->u16Mask, pstCmdqCmdCur->u32Time);
            HAL_DISP_UTILITY_PollWait(pstCmdqInf, pstCmdqCmdCur->u32Addr, pstCmdqCmdCur->u16Data,
                                      pstCmdqCmdCur->u16Mask, pstCmdqCmdCur->u32Time, pstCmdqCmdCur->bPollEq);
        }
    }
    u32CmdqBufferCnt = *pu32DirectCmdqCnt - pstCmdqCmdCur->u32CmdqBufIdx;
    if (u32CmdqBufferCnt)
    {
        pvCmdqBuffer = (HAL_DISP_UTILITY_CmdReg_t *)pvDirctCmdqBuffer + pstCmdqCmdCur->u32CmdqBufIdx;
        _HAL_DISP_UTILITY_AddWriteRegCmdqMaskMulti(pstCmdqInf, pvCmdqBuffer, u32CmdqBufferCnt);
    }
}

MI_U8 HAL_DISP_UTILITY_Init(MI_U32 u32UtilityId)
{
    MI_U8 bRet = 1;

    if (u32UtilityId >= HAL_DISP_UTILITY_NUM)
    {
        DISP_ERR(241, ", UtiId(%d) is bigger than CMDQ NUM (%d)\n", u32UtilityId, HAL_DISP_UTILITY_NUM);
        return 0;
    }
    if (!_HAL_DISP_UTILITY_GetInitFlagByIdx(u32UtilityId))
    {
        if (g_u32DispUtilityCmdqInitFlag == 0)
        {
            if (DRV_DISP_OS_CreateMutex(&g_stDispUtilityMutexCfg) == 0)
            {
                DISP_ERR(254, ", Create Mutex Fail\n");
                return 0;
            }
        }
        g_stDispUtilityCmdqCtx[u32UtilityId].s32UtilityId = u32UtilityId;
        g_stDispUtilityCmdqCtx[u32UtilityId].u16RegFlipCnt = 0;
        g_stDispUtilityCmdqCtx[u32UtilityId].u16WaitDoneCnt = 0;
        g_stDispUtilityCmdqCtx[u32UtilityId].u32DirectCmdqCnt = 0;
        g_stDispUtilityCmdqCtx[u32UtilityId].pvDirectCmdqBuffer =
            CamOsMemAlloc(sizeof(HAL_DISP_UTILITY_CmdReg_t) * HAL_DISP_UTILITY_CMDQ_MAX_CNT);
        if (g_stDispUtilityCmdqCtx[u32UtilityId].pvDirectCmdqBuffer == NULL)
        {
            bRet = 0;
            DISP_ERR(271, ", Cmdq:%d, DirectCmdqBUffer Memallc Failn", u32UtilityId);
        }
        if (DRV_DISP_OS_CreateMutex(&g_stDispUtilityCmdqCtx[u32UtilityId].stMutxCfg) == 0)
        {
            bRet = 0;
            DISP_ERR(277, ", CreateMutex Fail\n");
        }
        g_stDispUtilityCmdqCtx[u32UtilityId].u32CmdqCmdCnt = 0;
        g_stDispUtilityCmdqCtx[u32UtilityId].pvCmdqCmdBuffer =
            CamOsMemAlloc(sizeof(HAL_DISP_UTILITY_CmdqCmd_t) * HAL_DISP_UTILITY_CMDQ_CMD_CNT);
        if (g_stDispUtilityCmdqCtx[u32UtilityId].pvCmdqCmdBuffer == NULL)
        {
            bRet = 0;
            DISP_ERR(287, ", Cmdq:%d, PollCmdq Buffer Memallc Failn", u32UtilityId);
        }
        _HAL_DISP_UTILITY_SetInitFlagByIdx(u32UtilityId, 1);
    }
    else
    {
        DISP_DBG(294, DISP_DBG_LEVEL_UTILITY, ", CmdqCtx (%d) already Init\n", u32UtilityId);
    }
    return bRet;
}

MI_U8 HAL_DISP_UTILITY_DeInit(MI_U32 u32CtxId)
{
    if (_HAL_DISP_UTILITY_GetInitFlagByIdx(u32CtxId))
    {
        g_stDispUtilityCmdqCtx[u32CtxId].s32UtilityId = -1;
        g_stDispUtilityCmdqCtx[u32CtxId].pvCmdqInf = NULL;
        g_stDispUtilityCmdqCtx[u32CtxId].u16RegFlipCnt = 0;
        g_stDispUtilityCmdqCtx[u32CtxId].u16WaitDoneCnt = 0;
        g_stDispUtilityCmdqCtx[u32CtxId].u32CmdqCmdCnt = 0;
        CamOsMemRelease(g_stDispUtilityCmdqCtx[u32CtxId].pvCmdqCmdBuffer);
        g_stDispUtilityCmdqCtx[u32CtxId].u32DirectCmdqCnt = 0;
        CamOsMemRelease(g_stDispUtilityCmdqCtx[u32CtxId].pvDirectCmdqBuffer);
        _HAL_DISP_UTILITY_SetInitFlagByIdx(u32CtxId, 0);
        DRV_DISP_OS_DestroyMutex(&g_stDispUtilityCmdqCtx[u32CtxId].stMutxCfg);
    }
    if (_HAL_DISP_UTILITY_GetInitFlag() == 0)
    {
        DRV_DISP_OS_DestroyMutex(&g_stDispUtilityMutexCfg);
    }
    return 1;
}

MI_U8 HAL_DISP_UTILITY_GetCmdqContext(void **pvCtx, MI_U32 u32CtxId)
{
    MI_U8 bRet = 1;

    if (g_u32DispUtilityCmdqInitFlag)
    {
        *pvCtx = &g_stDispUtilityCmdqCtx[u32CtxId];
    }
    else
    {
        bRet = 0;
        *pvCtx = NULL;
        DISP_ERR(340, ", No Disp Utility Init\n");
    }
    return bRet;
}

void HAL_DISP_UTILITY_SetCmdqInf(void *pCmdqInf, MI_U32 u32CtxId)
{
    g_stDispUtilityCmdqCtx[u32CtxId].pvCmdqInf = pCmdqInf;
}

MI_U16 HAL_DISP_UTILITY_R2BYTEDirect(MI_U32 u32Reg)
{
    MI_U16 u16RetVal;

    u16RetVal = R2BYTE(u32Reg);
    return u16RetVal;
}

MI_U16 HAL_DISP_UTILITY_R2BYTEMaskDirect(MI_U32 u32Reg, MI_U16 u16Mask)
{
    MI_U16 u16RetVal;

    u16RetVal = R2BYTE(u32Reg) & u16Mask;
    return u16RetVal;
}

MI_U32 HAL_DISP_UTILITY_R4BYTEDirect(MI_U32 u32Reg)
{
    MI_U32 u32RetVal;

    u32RetVal = R4BYTE(u32Reg);
    return u32RetVal;
}

void HAL_DISP_UTILITY_WBYTEMSKDirect(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, void *pvCtxIn)
{
    WBYTEMSK(u32Reg, u16Val, u16Mask);
}

void HAL_DISP_UTILITY_WBYTEMSK(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, void *pvCtxIn)
{
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = (HAL_DISP_UTILITY_CmdqContext_t *)pvCtxIn;

    if (pstCmdqCtx && HAL_DISP_UTILITY_GetRegAccessMode(pstCmdqCtx->s32UtilityId) == E_DISP_UTILITY_REG_ACCESS_CMDQ)
    {
        if (u32Reg & 1)
        {
            u32Reg = u32Reg & ~1;
            u16Val = u16Val << 8;
            u16Mask = u16Mask << 8;
        }
        HAL_DISP_UTILITY_W2BYTEMSKDirectCmdq(pvCtxIn, u32Reg, u16Val, u16Mask);
    }
    else
    {
        HAL_DISP_UTILITY_WBYTEMSKDirect(u32Reg, u16Val, u16Mask, pvCtxIn);
    }
}

void HAL_DISP_UTILITY_W2BYTEDirect(MI_U32 u32Reg, MI_U16 u16Val, void *pvCtxIn)
{
    W2BYTE(u32Reg, u16Val);
}

void HAL_DISP_UTILITY_W2BYTE(MI_U32 u32Reg, MI_U16 u16Val, void *pvCtxIn)
{
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = (HAL_DISP_UTILITY_CmdqContext_t *)pvCtxIn;

    if (pstCmdqCtx && HAL_DISP_UTILITY_GetRegAccessMode(pstCmdqCtx->s32UtilityId) == E_DISP_UTILITY_REG_ACCESS_CMDQ)
    {
        HAL_DISP_UTILITY_W2BYTEMSKDirectCmdq(pvCtxIn, u32Reg, u16Val, 0xFFFF);
    }
    else
    {
        HAL_DISP_UTILITY_W2BYTEDirect(u32Reg, u16Val, pvCtxIn);
    }
}

void HAL_DISP_UTILITY_W2BYTEMSKByType(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, void *pCmdqCtx,
                                      HAL_DISP_UTILITY_RegAccessMode_e enRiuMode)
{
    if (enRiuMode == E_DISP_UTILITY_REG_ACCESS_CPU)
    {
        HAL_DISP_UTILITY_W2BYTEMSKDirectAndNoshadow(u32Reg, u16Val, u16Mask);
    }
    else if (enRiuMode == E_DISP_UTILITY_REG_ACCESS_CMDQ_DIRECT)
    {
        HAL_DISP_UTILITY_W2BYTEMSKCmdq(u32Reg, u16Val, u16Mask, pCmdqCtx);
    }
    else
    {
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg, u16Val, u16Mask, pCmdqCtx);
    }
}

void HAL_DISP_UTILITY_W2BYTEMSKDirect(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, void *pvCtxIn)
{
    W2BYTEMSK(u32Reg, u16Val, u16Mask);
    DISP_DBG_REG(DISP_DBG_LEVEL_RIU_REG, u32Reg, u16Val, u16Mask);
}

void HAL_DISP_UTILITY_W2BYTEMSK(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, void *pvCtxIn)
{
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = (HAL_DISP_UTILITY_CmdqContext_t *)pvCtxIn;

    if (pstCmdqCtx && HAL_DISP_UTILITY_GetRegAccessMode(pstCmdqCtx->s32UtilityId) == E_DISP_UTILITY_REG_ACCESS_CMDQ)
    {
        HAL_DISP_UTILITY_W2BYTEMSKDirectCmdq(pvCtxIn, u32Reg, u16Val, u16Mask);
    }
    else
    {
        HAL_DISP_UTILITY_W2BYTEMSKDirect(u32Reg, u16Val, u16Mask, pvCtxIn);
    }
}

void HAL_DISP_UTILITY_W2BYTEMSKCmdq(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, void *pvCtxIn)
{
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = (HAL_DISP_UTILITY_CmdqContext_t *)pvCtxIn;
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf;

    if (pstCmdqCtx && HAL_DISP_UTILITY_GetRegAccessMode(pstCmdqCtx->s32UtilityId) == E_DISP_UTILITY_REG_ACCESS_CMDQ)
    {
        pstCmdqInf = pstCmdqCtx->pvCmdqInf;
        if (pstCmdqInf && pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMask)
        {
            pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMask(pstCmdqInf, u32Reg, u16Val, u16Mask);
        }
    }
}

void HAL_DISP_UTILITY_AddW2BYTEMSK(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, void *pvCtxIn)
{
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = (HAL_DISP_UTILITY_CmdqContext_t *)pvCtxIn;
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf = pstCmdqCtx ? pstCmdqCtx->pvCmdqInf : NULL;
    HAL_DISP_UTILITY_CmdReg_t stCmdReg;

    stCmdReg.u32Addr = u32Reg;
    stCmdReg.u16Data = u16Val;
    stCmdReg.u16Mask = u16Mask;
    DISP_DBG(490, DISP_DBG_LEVEL_CMDQ, ", Addr [0x%04x%02x] Val [0x%04x] Mask [0x%04x]\n", (u32Reg & 0x00FFFFFF) >> 8,
             (u32Reg & 0xFF) >> 1, u16Val, u16Mask);
    if (pstCmdqInf && pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti)
    {
        _HAL_DISP_UTILITY_AddWriteRegCmdqMaskMulti(pstCmdqInf, &stCmdReg, 1);
    }
    else
    {
        W2BYTEMSK(u32Reg, u16Val, u16Mask);
    }
}

void HAL_DISP_UTILITY_W2BYTEMSKDirectCmdq(void *pvCtxIn, MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask)
{
    HAL_DISP_UTILITY_CmdReg_t *pstCmdReg;
    MI_U32 *pu32TblCnt;
    void *pvTblBuffer;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = (HAL_DISP_UTILITY_CmdqContext_t *)pvCtxIn;

    if (HAL_DISP_UTILITY_GetRegAccessMode(pstCmdqCtx->s32UtilityId) == E_DISP_UTILITY_REG_ACCESS_CMDQ)
    {
        DRV_DISP_OS_ObtainMutex(&pstCmdqCtx->stMutxCfg);
        pvTblBuffer = _HAL_DISP_UTILITY_GetDirectCmdqBuffer(pstCmdqCtx);
        pu32TblCnt = _HAL_DISP_UTILITY_GetDirectCmdqCnt(pstCmdqCtx);
        if (*pu32TblCnt >= HAL_DISP_UTILITY_CMDQ_MAX_CNT)
        {
            DISP_ERR(520, ", Cnt [%d] over max [%d] \n", *pu32TblCnt, HAL_DISP_UTILITY_CMDQ_MAX_CNT);
        }
        else
        {
            pstCmdReg = (HAL_DISP_UTILITY_CmdReg_t *)pvTblBuffer + *pu32TblCnt;
            pstCmdReg->u32Addr = u32Reg;
            pstCmdReg->u16Mask = u16Mask;
            pstCmdReg->u16Data = u16Val;
            (*pu32TblCnt)++;
        }
        DRV_DISP_OS_ReleaseMutex(&pstCmdqCtx->stMutxCfg);
    }
    else
    {
        W2BYTEMSK(u32Reg, u16Val, u16Mask);
    }
}

void HAL_DISP_UTILITY_KickoffCmdq(void *pvCtxIn)
{
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = (HAL_DISP_UTILITY_CmdqContext_t *)pvCtxIn;

    pstCmdqInf = pstCmdqCtx->pvCmdqInf;
    if (pstCmdqInf && pstCmdqInf->MHAL_CMDQ_KickOffCmdq)
    {
        pstCmdqInf->MHAL_CMDQ_KickOffCmdq(pstCmdqInf);
    }
}

void HAL_DISP_UTILITY_W2BYTEMSKDirectCmdqWrite(void *pvCtxIn)
{
    MI_U32 i;
    MI_U32 j;
    HAL_DISP_UTILITY_CmdReg_t *pstCmdReg;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = (HAL_DISP_UTILITY_CmdqContext_t *)pvCtxIn;
    HAL_DISP_UTILITY_CmdqCmd_t *pstCmdqCmdCur = NULL;
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf = pstCmdqCtx ? pstCmdqCtx->pvCmdqInf : NULL;
    MI_U32 *pu32DirectCmdqCnt = NULL;
    void *pvDirctCmdqBuffer = NULL;
    MI_U32 *pu32CmdqCmdCnt = NULL;
    void *pvCmdqCmdBuffer = NULL;

    DRV_DISP_OS_ObtainMutex(&pstCmdqCtx->stMutxCfg);
    pvDirctCmdqBuffer = _HAL_DISP_UTILITY_GetDirectCmdqBuffer(pstCmdqCtx);
    pu32DirectCmdqCnt = _HAL_DISP_UTILITY_GetDirectCmdqCnt(pstCmdqCtx);
    if (pvDirctCmdqBuffer && *pu32DirectCmdqCnt)
    {
        pvCmdqCmdBuffer = _HAL_DISP_UTILITY_GetCmdqCmdBuffer(pstCmdqCtx);
        pu32CmdqCmdCnt = _HAL_DISP_UTILITY_GetCmdqCmdCnt(pstCmdqCtx);
        if (pstCmdqInf && pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti)
        {
            DISP_DBG(581, DISP_DBG_LEVEL_CMDQ, ", Use Cmdq_%d \n", pstCmdqCtx->s32UtilityId);
            if (pvCmdqCmdBuffer && *pu32CmdqCmdCnt)
            {
                _HAL_DISP_UTILITY_DirectCmdqWriteWithCmdqCmd(pstCmdqCtx);
            }
            else
            {
                _HAL_DISP_UTILITY_AddWriteRegCmdqMaskMulti(pstCmdqInf, pvDirctCmdqBuffer, *pu32DirectCmdqCnt);
            }
        }
        else
        {
            DISP_DBG(595, DISP_DBG_LEVEL_CMDQ, ", Use RIU\n");
            j = 0;
            for (i = 0; i < *pu32DirectCmdqCnt; i++)
            {
                pstCmdReg = (HAL_DISP_UTILITY_CmdReg_t *)pvDirctCmdqBuffer + i;
                if (*pu32CmdqCmdCnt)
                {
                    pstCmdqCmdCur = (HAL_DISP_UTILITY_CmdqCmd_t *)pvCmdqCmdBuffer + j;
                    if (pstCmdqCmdCur->u32CmdqBufIdx == i)
                    {
                        if (pstCmdqCmdCur->u32Addr == HAL_DISP_UTILITY_CMDQ_DELAY)
                        {
                            DISP_DBG(608, DISP_DBG_LEVEL_CMDQ, ", DelayCmd [%d]\n", pstCmdqCmdCur->u32Time);
                            HAL_DISP_UTILITY_AddDelayCmd(pstCmdqCtx, pstCmdqCmdCur->u32Time);
                        }
                        else if (pstCmdqCmdCur->u32Addr == HAL_DISP_UTILITY_CMDQ_WAIT_DONE)
                        {
                            DISP_DBG(614, DISP_DBG_LEVEL_CMDQ, ", WaitDone\n");
                            HAL_DISP_UTILITY_AddWaitCmd(pstCmdqCtx);
                        }
                        else
                        {
                            DISP_DBG(619, DISP_DBG_LEVEL_CMDQ, ", Poll [0x%04x%02x] Val [0x%04x] Mask [0x%04x]\n",
                                     (pstCmdqCmdCur->u32Addr & 0x00FFFFFF) >> 8, (pstCmdqCmdCur->u32Addr & 0xFF) >> 1,
                                     pstCmdqCmdCur->u16Data, pstCmdqCmdCur->u16Mask);
                            HAL_DISP_UTILITY_PollWait(pstCmdqInf, pstCmdqCmdCur->u32Addr, pstCmdqCmdCur->u16Data,
                                                      pstCmdqCmdCur->u16Mask, pstCmdqCmdCur->u32Time,
                                                      pstCmdqCmdCur->bPollEq);
                        }
                        j++;
                    }
                }
                DISP_DBG(633, DISP_DBG_LEVEL_CMDQ, ", Addr [0x%04x%02x] Val [0x%04x] Mask [0x%04x]\n",
                         (pstCmdReg->u32Addr & 0x00FFFFFF) >> 8, (pstCmdReg->u32Addr & 0xFF) >> 1, pstCmdReg->u16Data,
                         pstCmdReg->u16Mask);
                DISP_DBG_REG(DISP_DBG_LEVEL_CMDQ_REG, pstCmdReg->u32Addr, pstCmdReg->u16Data, pstCmdReg->u16Mask);
                W2BYTEMSK(pstCmdReg->u32Addr, pstCmdReg->u16Data, pstCmdReg->u16Mask);
            }
        }
        *pu32DirectCmdqCnt = 0;
        *pu32CmdqCmdCnt = 0;
    }
    DRV_DISP_OS_ReleaseMutex(&pstCmdqCtx->stMutxCfg);
}

void HAL_DISP_UTILITY_W2BYTEMSKDirectAndNoshadow(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask)
{
    W2BYTEMSK(u32Reg, u16Val, u16Mask);
}

MI_U8 HAL_DISP_UTILITY_WritePollCmdByType(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, MI_U32 u32PollTime,
                                          MI_U8 bPollEq, void *pvCtxIn, HAL_DISP_UTILITY_RegAccessMode_e enRiuMode)
{
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = (HAL_DISP_UTILITY_CmdqContext_t *)pvCtxIn;
    MI_U8 u8Ret = 0;

    if (enRiuMode == E_DISP_UTILITY_REG_ACCESS_CPU)
    {
        u8Ret = HAL_DISP_UTILITY_PollWait(NULL, u32Reg, u16Val, u16Mask, u32PollTime, bPollEq);
    }
    else if (enRiuMode == E_DISP_UTILITY_REG_ACCESS_CMDQ_DIRECT)
    {
        u8Ret = HAL_DISP_UTILITY_PollWait(pstCmdqCtx->pvCmdqInf, u32Reg, u16Val, u16Mask, u32PollTime, bPollEq);
    }
    else
    {
        HAL_DISP_UTILITY_WritePollCmd(u32Reg, u16Val, u16Mask, u32PollTime, bPollEq, pvCtxIn);
    }
    return u8Ret;
}

void HAL_DISP_UTILITY_WritePollCmd(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, MI_U32 u32PollTime, MI_U8 bPollEq,
                                   void *pvCtxIn)
{
    HAL_DISP_UTILITY_CmdqCmd_t *pstCmdqCmd;
    MI_U32 *pu32DirectCmdqCnt;
    MI_U32 *pu32CmdqCmdCnt;
    void *pvTblBuffer;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = (HAL_DISP_UTILITY_CmdqContext_t *)pvCtxIn;

    pvTblBuffer = _HAL_DISP_UTILITY_GetCmdqCmdBuffer(pstCmdqCtx);
    pu32CmdqCmdCnt = _HAL_DISP_UTILITY_GetCmdqCmdCnt(pstCmdqCtx);
    pu32DirectCmdqCnt = _HAL_DISP_UTILITY_GetDirectCmdqCnt(pstCmdqCtx);
    if (HAL_DISP_UTILITY_GetRegAccessMode(pstCmdqCtx->s32UtilityId) == E_DISP_UTILITY_REG_ACCESS_CMDQ)
    {
        if (*pu32CmdqCmdCnt >= HAL_DISP_UTILITY_CMDQ_CMD_CNT)
        {
            DISP_ERR(694, ", CmdqPollCmd Cnt [%d] over max [%d] \n", *pu32CmdqCmdCnt, HAL_DISP_UTILITY_CMDQ_CMD_CNT);
        }
        else
        {
            pstCmdqCmd = (HAL_DISP_UTILITY_CmdqCmd_t *)pvTblBuffer + *pu32CmdqCmdCnt;
            pstCmdqCmd->u32CmdqBufIdx = *pu32DirectCmdqCnt;
            pstCmdqCmd->u32Addr = u32Reg;
            pstCmdqCmd->u16Mask = u16Mask;
            pstCmdqCmd->u16Data = u16Val;
            pstCmdqCmd->u32Time = u32PollTime;
            pstCmdqCmd->bPollEq = bPollEq;
            (*pu32CmdqCmdCnt)++;
        }
    }
    else
    {
        HAL_DISP_UTILITY_PollWait(NULL, u32Reg, u16Val, u16Mask, u32PollTime, bPollEq);
    }
}

void HAL_DISP_UTILITY_WriteDelayCmd(MI_U32 u32PollingTime, void *pvCtxIn)
{
    HAL_DISP_UTILITY_CmdqCmd_t *pstCmdqCmd;
    MI_U32 *pu32DirectCmdqCnt;
    MI_U32 *pu32CmdqCmdCnt;
    void *pvTblBuffer;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = (HAL_DISP_UTILITY_CmdqContext_t *)pvCtxIn;

    pvTblBuffer = _HAL_DISP_UTILITY_GetCmdqCmdBuffer(pstCmdqCtx);
    pu32CmdqCmdCnt = _HAL_DISP_UTILITY_GetCmdqCmdCnt(pstCmdqCtx);
    pu32DirectCmdqCnt = _HAL_DISP_UTILITY_GetDirectCmdqCnt(pstCmdqCtx);
    if (HAL_DISP_UTILITY_GetRegAccessMode(pstCmdqCtx->s32UtilityId) == E_DISP_UTILITY_REG_ACCESS_CMDQ)
    {
        if (*pu32CmdqCmdCnt >= HAL_DISP_UTILITY_CMDQ_CMD_CNT)
        {
            DISP_ERR(732, ", CmdqPollCmd Cnt [%d] over max [%d] \n", *pu32CmdqCmdCnt, HAL_DISP_UTILITY_CMDQ_CMD_CNT);
        }
        else
        {
            pstCmdqCmd = (HAL_DISP_UTILITY_CmdqCmd_t *)pvTblBuffer + *pu32CmdqCmdCnt;
            pstCmdqCmd->u32CmdqBufIdx = *pu32DirectCmdqCnt;
            pstCmdqCmd->u32Addr = HAL_DISP_UTILITY_CMDQ_DELAY;
            pstCmdqCmd->u16Data = 0xFFFF;
            pstCmdqCmd->u16Mask = 0xFFFF;
            pstCmdqCmd->u32Time = u32PollingTime;
            pstCmdqCmd->bPollEq = 0;
            (*pu32CmdqCmdCnt)++;
        }
    }
}

void HAL_DISP_UTILITY_WriteWaitDoneCmd(void *pvCtxIn)
{
    HAL_DISP_UTILITY_CmdqCmd_t *pstCmdqCmd;
    MI_U32 *pu32DirectCmdqCnt;
    MI_U32 *pu32CmdqCmdCnt;
    void *pvTblBuffer;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = (HAL_DISP_UTILITY_CmdqContext_t *)pvCtxIn;

    pvTblBuffer = _HAL_DISP_UTILITY_GetCmdqCmdBuffer(pstCmdqCtx);
    pu32CmdqCmdCnt = _HAL_DISP_UTILITY_GetCmdqCmdCnt(pstCmdqCtx);
    pu32DirectCmdqCnt = _HAL_DISP_UTILITY_GetDirectCmdqCnt(pstCmdqCtx);
    if (HAL_DISP_UTILITY_GetRegAccessMode(pstCmdqCtx->s32UtilityId) == E_DISP_UTILITY_REG_ACCESS_CMDQ)
    {
        if (*pu32CmdqCmdCnt >= HAL_DISP_UTILITY_CMDQ_CMD_CNT)
        {
            DISP_ERR(766, ", CmdqPollCmd Cnt [%d] over max [%d] \n", *pu32CmdqCmdCnt, HAL_DISP_UTILITY_CMDQ_CMD_CNT);
        }
        else
        {
            pstCmdqCmd = (HAL_DISP_UTILITY_CmdqCmd_t *)pvTblBuffer + *pu32CmdqCmdCnt;
            pstCmdqCmd->u32CmdqBufIdx = *pu32DirectCmdqCnt;
            pstCmdqCmd->u32Addr = HAL_DISP_UTILITY_CMDQ_WAIT_DONE;
            pstCmdqCmd->u16Data = 0xFFFF;
            pstCmdqCmd->u16Mask = 0xFFFF;
            pstCmdqCmd->u32Time = 0xFFFF;
            pstCmdqCmd->bPollEq = 0;
            (*pu32CmdqCmdCnt)++;
        }
    }
}

MI_U8 HAL_DISP_UTILITY_PollWait(void *pvCmdqInf, MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, MI_U32 u32PollTime,
                                MI_U8 bPollEq)
{
#define POLL_WAIT_CNT 2000
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf = (MHAL_CMDQ_CmdqInterface_t *)pvCmdqInf;
    MI_S32 s32CmdqRet;
    MI_U32 u32WaitCnt = 0;
    MI_U8 bRet = 1;

    DISP_DBG(793, DISP_DBG_LEVEL_CMDQ, ", Poll [0x%04x%02x] Val [0x%04x] Mask [0x%04x] Time:%d, PollEq:%d\n",
             (u32Reg & 0x00FFFFFF) >> 8, (u32Reg & 0xFF) >> 1, u16Val, u16Mask, u32PollTime, bPollEq);
    if (pstCmdqInf == NULL || pstCmdqInf->MHAL_CMDQ_CmdqPollRegBits == NULL)
    {
        while ((bPollEq && HAL_DISP_UTILITY_R2BYTEMaskDirect(u32Reg, u16Mask) != u16Val)
               || (!bPollEq && HAL_DISP_UTILITY_R2BYTEMaskDirect(u32Reg, u16Mask) == u16Val))
        {
            if (u32WaitCnt++ >= POLL_WAIT_CNT)
            {
                break;
            }
            CamOsUsSleep((u32PollTime / 1000 / POLL_WAIT_CNT) ? (u32PollTime / 1000 / POLL_WAIT_CNT) : 1);
        }
    }
    else
    {
        if (u32PollTime)
        {
            s32CmdqRet =
                pstCmdqInf->MHAL_CMDQ_CmdqPollRegBits_ByTime(pstCmdqInf, u32Reg, u16Val, u16Mask, bPollEq, u32PollTime);
            if (s32CmdqRet)
            {
                bRet = 0;
                DISP_ERR(818, ", CmdqPollRegBits_ByTime [%u] Fail\n", u32PollTime);
            }
        }
        else
        {
            s32CmdqRet = pstCmdqInf->MHAL_CMDQ_CmdqPollRegBits(pstCmdqInf, u32Reg, u16Val, u16Mask, bPollEq);
            if (s32CmdqRet)
            {
                bRet = 0;
                DISP_ERR(827, ", MHAL_CMDQ_CmdqPollRegBits Fail\n");
            }
        }
    }
    return bRet;
}

MI_U8 HAL_DISP_UTILITY_AddWaitCmd(void *pvCtxIn)
{
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = (HAL_DISP_UTILITY_CmdqContext_t *)pvCtxIn;
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf;
    MHAL_CMDQ_EventId_e enCmdqEvent;
    MI_S32 s32CmdqRet;
    MI_U8 bRet = 1;

    if (pstCmdqCtx)
    {
        if (HAL_DISP_UTILITY_GetRegAccessMode(pstCmdqCtx->s32UtilityId) == E_DISP_UTILITY_REG_ACCESS_CMDQ)
        {
            pstCmdqInf = pstCmdqCtx->pvCmdqInf;
            if (pstCmdqInf && pstCmdqInf->MHAL_CMDQ_CmdqAddWaitEventCmd)
            {
                enCmdqEvent = E_MHAL_CMDQEVE_DISP0_INT;
                s32CmdqRet = pstCmdqInf->MHAL_CMDQ_CmdqAddWaitEventCmd(pstCmdqInf, enCmdqEvent);
                if (s32CmdqRet)
                {
                    bRet = 0;
                    DISP_ERR(854, ", CmdqAddWaitEventCmd Fail\n");
                }
                else
                {
                    DISP_DBG(858, DISP_DBG_LEVEL_CMDQ, "\n");
                }
            }
            else
            {
                DISP_DBG(863, DISP_DBG_LEVEL_CMDQ, ", NULL CmdqInf\n");
            }
        }
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 HAL_DISP_UTILITY_AddLcdWaitCmd(void *pvCtxIn)
{
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = (HAL_DISP_UTILITY_CmdqContext_t *)pvCtxIn;
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf;
    MHAL_CMDQ_EventId_e enCmdqEvent;
    MI_S32 s32CmdqRet;
    MI_U8 bRet = 1;

    if (pstCmdqCtx)
    {
        if (HAL_DISP_UTILITY_GetRegAccessMode(pstCmdqCtx->s32UtilityId) == E_DISP_UTILITY_REG_ACCESS_CMDQ)
        {
            pstCmdqInf = pstCmdqCtx->pvCmdqInf;
            if (pstCmdqInf && pstCmdqInf->MHAL_CMDQ_CmdqAddWaitEventCmd)
            {
                enCmdqEvent = E_MHAL_CMDQEVE_LCD_INT;
                s32CmdqRet = pstCmdqInf->MHAL_CMDQ_CmdqAddWaitEventCmd(pstCmdqInf, enCmdqEvent);
                if (s32CmdqRet)
                {
                    bRet = 0;
                    DISP_ERR(895, ", CmdqAddWaitEventCmd Fail\n");
                }
                else
                {
                    DISP_DBG(899, DISP_DBG_LEVEL_CMDQ, "\n");
                }
            }
            else
            {
                DISP_DBG(904, DISP_DBG_LEVEL_CMDQ, ", NULL CmdqInf\n");
            }
        }
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 HAL_DISP_UTILITY_AddDelayCmd(void *pvCtxIn, MI_U32 u32PollingTime)
{
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = (HAL_DISP_UTILITY_CmdqContext_t *)pvCtxIn;
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf = pstCmdqCtx ? pstCmdqCtx->pvCmdqInf : NULL;
    MI_S32 s32CmdqRet;
    MI_U8 bRet = 1;

    if (pstCmdqInf && pstCmdqInf->MHAL_CMDQ_CmdDelay)
    {
        s32CmdqRet = pstCmdqInf->MHAL_CMDQ_CmdDelay(pstCmdqInf, u32PollingTime * 1000);
        if (s32CmdqRet)
        {
            bRet = 0;
            DISP_ERR(934, ", CmdDelay Fail\r\n");
        }
    }
    else
    {
        if (u32PollingTime > 500)
        {
            CamOsUsDelay(u32PollingTime);
        }
    }
    return bRet;
}

MI_U8 HAL_DISP_UTILITY_CheckCmdqIdle(void *pCfg)
{
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf = (MHAL_CMDQ_CmdqInterface_t *)pCfg;
    MI_U8 u8CmdqIdle = 0;

    if (pstCmdqInf && pstCmdqInf->MHAL_CMDQ_IsCmdqEmptyIdle)
    {
        pstCmdqInf->MHAL_CMDQ_IsCmdqEmptyIdle(pstCmdqInf, &u8CmdqIdle);
    }
    return u8CmdqIdle;
}

void HAL_DISP_UTILITY_SetRegAccessMode(MI_U32 u32Id, MI_U32 u32Mode)
{
    g_eDispRegAccessMode[u32Id] = u32Mode;
}

MI_U32 HAL_DISP_UTILITY_GetRegAccessMode(MI_U32 u32Id)
{
    return g_eDispRegAccessMode[u32Id];
}
