
#define HAL_DISP_UTILITY_RIU_BASE 0xFD000000
#define RIU_READ_2BYTE(addr)       (*(volatile MI_U16 *)(HAL_DISP_UTILITY_RIU_BASE + (addr)))
#define RIU_WRITE_2BYTE(addr, val) (*(volatile MI_U16 *)(HAL_DISP_UTILITY_RIU_BASE + (addr)) = (val))
#define W2BYTEMSK(u32Reg, u16Val, u16Mask) \
    RIU_WRITE_2BYTE((u32Reg) << 1, (RIU_READ_2BYTE((u32Reg) << 1) & ~(u16Mask)) | ((u16Val) & (u16Mask)))

#define DISP_DBG_LEVEL_CMDQ_REG     0x00100000
#define DISP_DBG_LEVEL_CMDQ         0x00000400
#define HAL_DISP_UTILITY_CMDQ_WAIT_DONE 0xFFFF04
#define HAL_DISP_UTILITY_CMDQ_DELAY     0xFFFF02
#ifdef HAL_DISP_C

MI_U32 g_u32DispUtilityCmdqInitFlag;


HAL_DISP_UTILITY_CmdqContext_t g_stDispUtilityCmdqCtx[1];


MI_DISP_IMPL_MhalRegAccessType_e g_eDispRegAccessMode[1] = {E_MI_DISP_REG_ACCESS_CMDQ};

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
    return (1 << (u32CtxId & 0xff) & g_u32DispUtilityCmdqInitFlag) != 0;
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

static MI_U8 _HAL_DISP_UTILITY_AddWriteRegCmdqMaskMulti(MHAL_CMDQ_CmdqInterface_t *pstCmdqInf, void *pvCmdqBuffer, MI_U32 u32CmdqCmdCnt)
{
    MI_U8 MVar1;
    MS_S32 MVar2;
    MI_U32 u32CmdqState;

    u32CmdqState = 0;
    MVar1 = 0;
    if ((pstCmdqInf != NULL) && (MVar1 = 0, pstCmdqInf->MHAL_CMDQ_ReadStatusCmdq != NULL))
    {
        if (pvCmdqBuffer == NULL)
        {
            MVar1 = 0;
        }
        else if (u32CmdqCmdCnt == 0)
        {
            MVar1 = 0;
        }
        else
        {
            while (MVar2 = (*pstCmdqInf->MHAL_CMDQ_CheckBufAvailable)(pstCmdqInf,u32CmdqCmdCnt + 10), MVar2 == 0)
            {
                (*pstCmdqInf->MHAL_CMDQ_ReadStatusCmdq)(pstCmdqInf,&u32CmdqState);
                if ((u32CmdqState & 0x300) != 0)
                    (*pstCmdqInf->MHAL_CMDQ_CmdqResetEngine)(pstCmdqInf);
            }
            (*pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti)(pstCmdqInf,pvCmdqBuffer,(MS_U16)u32CmdqCmdCnt);
            MVar1 = 1;
        }
    }
    return MVar1;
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
            HAL_DISP_UTILITY_AddDelayCmd(pstCmdqCtx, pstCmdqCmdCur->u32Time);
        }
        else if (pstCmdqCmdCur->u32Addr == HAL_DISP_UTILITY_CMDQ_WAIT_DONE)
        {
            HAL_DISP_UTILITY_AddWaitCmd(pstCmdqCtx);
        }
        else
        {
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
    u8 bVar1;
    MI_U8 MVar2;
    void *pvVar4;
    MI_U8 MVar5;
    u32 uVar3;

    if (u32UtilityId == 0)
    {
        bVar1 = _HAL_DISP_UTILITY_GetInitFlagByIdx(0);
        uVar3 = (u32)bVar1;
        if (uVar3 == 0)
        {
            g_stDispUtilityCmdqCtx[0].s32UtilityId = uVar3;
            g_stDispUtilityCmdqCtx[0].u32DirectCmdqCnt = uVar3;
            *(u32 *)((char *)&g_stDispUtilityCmdqCtx[0] + 24) = uVar3;
            pvVar4 = CamOsMemAlloc(0xc00);
            g_stDispUtilityCmdqCtx[0].pvDirectCmdqBuffer = pvVar4;
            MVar2 = DRV_DISP_OS_CreateMutex(&g_stDispUtilityCmdqCtx[0].stMutxCfg);
            MVar5 = 0;
            if ((MVar2 != 0) && (MVar5 = 0, pvVar4 != NULL))
                MVar5 = 1;
            g_stDispUtilityCmdqCtx[0].u32CmdqCmdCnt = 0;
            g_stDispUtilityCmdqCtx[0].pvCmdqCmdBuffer = CamOsMemAlloc(0x280);
            if (g_stDispUtilityCmdqCtx[0].pvCmdqCmdBuffer == NULL)
                MVar5 = 0;
            _HAL_DISP_UTILITY_SetInitFlagByIdx(0,1);
        }
        else
            MVar5 = 1;
    }
    else
        MVar5 = 0;
    return MVar5;
}

MI_U8 HAL_DISP_UTILITY_DeInit(MI_U32 u32CtxId)
{
    MI_U8 MVar1;
    void *pvVar2;

    MVar1 = _HAL_DISP_UTILITY_GetInitFlagByIdx(u32CtxId);
    if (MVar1 != 0)
    {
        g_stDispUtilityCmdqCtx[u32CtxId].s32UtilityId = -1;
        pvVar2 = g_stDispUtilityCmdqCtx[u32CtxId].pvCmdqCmdBuffer;
        g_stDispUtilityCmdqCtx[u32CtxId].pvCmdqInf = NULL;
        g_stDispUtilityCmdqCtx[u32CtxId].u16RegFlipCnt = 0;
        g_stDispUtilityCmdqCtx[u32CtxId].u16WaitDoneCnt = 0;
        g_stDispUtilityCmdqCtx[u32CtxId].u32CmdqCmdCnt = 0;
        CamOsMemRelease(pvVar2);
        pvVar2 = g_stDispUtilityCmdqCtx[u32CtxId].pvDirectCmdqBuffer;
        g_stDispUtilityCmdqCtx[u32CtxId].u32DirectCmdqCnt = 0;
        CamOsMemRelease(pvVar2);
        _HAL_DISP_UTILITY_SetInitFlagByIdx(u32CtxId,0);
        DRV_DISP_OS_DestroyMutex(&g_stDispUtilityCmdqCtx[u32CtxId].stMutxCfg);
    }
    return 1;
}

MI_U8 HAL_DISP_UTILITY_GetCmdqContext(void **pvCtx, MI_U32 u32CtxId)
{
    MI_BOOL bVar1;
    HAL_DISP_UTILITY_CmdqContext_t *pHVar2;

    bVar1 = g_u32DispUtilityCmdqInitFlag == 0;
    if (bVar1)
    {
        pHVar2 = NULL;
    }
    else
        pHVar2 = g_stDispUtilityCmdqCtx + u32CtxId;
    *pvCtx = pHVar2;
    return !bVar1;
}

void HAL_DISP_UTILITY_SetCmdqInf(void *pCmdqInf, MI_U32 u32CtxId)
{
    g_stDispUtilityCmdqCtx[u32CtxId].pvCmdqInf = pCmdqInf;
}

MI_U16 HAL_DISP_UTILITY_R2BYTEDirect(MI_U32 u32Reg)
{
    return *(MI_U16 *)(u32Reg * 2 + -0x3000000);
}

MI_U16 HAL_DISP_UTILITY_R2BYTEMaskDirect(MI_U32 u32Reg, MI_U16 u16Mask)
{
    return *(u16 *)(u32Reg * 2 + -0x3000000) & u16Mask;
}

void HAL_DISP_UTILITY_W2BYTEDirect(MI_U32 u32Reg, MI_U16 u16Val)
{
    *(MI_U16 *)(u32Reg * 2 + -0x3000000) = u16Val;
}

void HAL_DISP_UTILITY_W2BYTE(MI_U32 u32Reg, MI_U16 u16Val, void *pvCtxIn)
{
    MI_U32 MVar1;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = pvCtxIn;

    if ((pstCmdqCtx != NULL) && (MVar1 = HAL_DISP_UTILITY_GetRegAccessMode(pstCmdqCtx->s32UtilityId), MVar1 == 1))
    {
        HAL_DISP_UTILITY_W2BYTEMSKDirectCmdq(pstCmdqCtx,u32Reg,u16Val,0xffff);
        return;
    }
    HAL_DISP_UTILITY_W2BYTEDirect(u32Reg,u16Val);
}

void HAL_DISP_UTILITY_W2BYTEMSKDirect(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask)
{
    u16 *puVar1;

    puVar1 = (u16 *)(u32Reg * 2 + -0x3000000);
    *puVar1 = (u16Mask & u16Val) | (*puVar1 & ~u16Mask);
}

void HAL_DISP_UTILITY_W2BYTEMSK(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, void *pvCtxIn)
{
    MI_U32 MVar1;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = pvCtxIn;

    if ((pstCmdqCtx != NULL) && (MVar1 = HAL_DISP_UTILITY_GetRegAccessMode(pstCmdqCtx->s32UtilityId), MVar1 == 1))
    {
        HAL_DISP_UTILITY_W2BYTEMSKDirectCmdq(pstCmdqCtx,u32Reg,u16Val,u16Mask);
        return;
    }
    HAL_DISP_UTILITY_W2BYTEMSKDirect(u32Reg,u16Val,u16Mask);
}

void HAL_DISP_UTILITY_W2BYTEMSKByType(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, void *pCmdqCtx, MI_DISP_IMPL_MhalRegAccessType_e enRegType)
{
    if (enRegType == E_MI_DISP_REG_ACCESS_CPU)
    {
        HAL_DISP_UTILITY_W2BYTEMSKDirect(u32Reg,u16Val,u16Mask);
        return;
    }
    if (enRegType == E_MI_DISP_REG_ACCESS_CMDQ_DIRECT)
    {
        HAL_DISP_UTILITY_W2BYTEMSKDirectCmdq(pCmdqCtx,u32Reg,u16Val,u16Mask);
        return;
    }
    HAL_DISP_UTILITY_W2BYTEMSK(u32Reg,u16Val,u16Mask,pCmdqCtx);
}

void HAL_DISP_UTILITY_AddW2BYTEMSK(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, void *pvCtxIn)
{
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = (HAL_DISP_UTILITY_CmdqContext_t *)pvCtxIn;
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf = pstCmdqCtx ? pstCmdqCtx->pvCmdqInf : NULL;
    HAL_DISP_UTILITY_CmdReg_t stCmdReg;

    stCmdReg.u32Addr = u32Reg;
    stCmdReg.u16Data = u16Val;
    stCmdReg.u16Mask = u16Mask;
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
    MI_U32 MVar1;
    u32 *puVar2;
    void *pvVar3;
    u32 uVar4;
    u16 *puVar5;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = pvCtxIn;

    MVar1 = HAL_DISP_UTILITY_GetRegAccessMode(pstCmdqCtx->s32UtilityId);
    if (MVar1 == 1)
    {
        DRV_DISP_OS_ObtainMutex(&pstCmdqCtx->stMutxCfg);
        puVar2 = _HAL_DISP_UTILITY_GetDirectCmdqCnt(pstCmdqCtx);
        uVar4 = *puVar2;
        if (uVar4 < 0x180)
        {
            pvVar3 = _HAL_DISP_UTILITY_GetDirectCmdqBuffer(pstCmdqCtx);
            *(MI_U32 *)((int)pvVar3 + uVar4 * 8) = u32Reg;
            *(MI_U16 *)((int)pvVar3 + uVar4 * 8 + 6) = u16Mask;
            *(MI_U16 *)((int)pvVar3 + uVar4 * 8 + 4) = u16Val;
            *puVar2 = *puVar2 + 1;
        }
        DRV_DISP_OS_ReleaseMutex(&pstCmdqCtx->stMutxCfg);
        return;
    }
    puVar5 = (u16 *)(u32Reg * 2 + -0x3000000);
    *puVar5 = (u16Mask & u16Val) | (*puVar5 & ~u16Mask);
}

void HAL_DISP_UTILITY_KickoffCmdq(void *pvCtxIn)
{
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = pvCtxIn;
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf = pstCmdqCtx->pvCmdqInf;

    if (pstCmdqInf != NULL && pstCmdqInf->MHAL_CMDQ_KickOffCmdq != NULL)
        pstCmdqInf->MHAL_CMDQ_KickOffCmdq(pstCmdqInf);
}

void HAL_DISP_UTILITY_W2BYTEMSKDirectCmdqWrite(void *pvCtxIn)
{
    int *pvCmdqBuffer;
    MI_U32 *pMVar1;
    void *pvVar2;
    int *piVar3;
    MI_U32 MVar4;
    int iVar5;
    u16 *puVar6;
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf;
    u32 uVar7;
    int iVar8;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = pvCtxIn;

    if (pstCmdqCtx == NULL)
    {
        pstCmdqInf = NULL;
    }
    else
        pstCmdqInf = pstCmdqCtx->pvCmdqInf;
    DRV_DISP_OS_ObtainMutex(&pstCmdqCtx->stMutxCfg);
    pvCmdqBuffer = _HAL_DISP_UTILITY_GetDirectCmdqBuffer(pstCmdqCtx);
    if (pvCmdqBuffer != NULL)
    {
        pMVar1 = _HAL_DISP_UTILITY_GetDirectCmdqCnt(pstCmdqCtx);
        MVar4 = *pMVar1;
        if (MVar4 != 0)
        {
            pvVar2 = _HAL_DISP_UTILITY_GetCmdqCmdBuffer(pstCmdqCtx);
            piVar3 = _HAL_DISP_UTILITY_GetCmdqCmdCnt(pstCmdqCtx);
            if ((pstCmdqInf == NULL) || (pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti == NULL))
            {
                iVar8 = 0;
                for (uVar7 = 0; uVar7 < *pMVar1; uVar7 = uVar7 + 1)
                {
                    if ((*piVar3 != 0) && (iVar5 = iVar8 * 0x14, *(u32 *)((int)pvVar2 + iVar5) == uVar7))
                    {
                        MVar4 = *(MI_U32 *)((int)pvVar2 + iVar5 + 4);
                        if (MVar4 == 0xffff02)
                        {
                            HAL_DISP_UTILITY_AddDelayCmd(pstCmdqCtx,*(MI_U32 *)((int)pvVar2 + iVar5 + 0xc));
                        }
                        else if (MVar4 == 0xffff04)
                        {
                            HAL_DISP_UTILITY_AddWaitCmd(pstCmdqCtx);
                        }
                        else
                            HAL_DISP_UTILITY_PollWait(pstCmdqInf,MVar4,*(MI_U16 *)((int)pvVar2 + iVar5 + 8), *(MI_U16 *)((int)pvVar2 + iVar5 + 10), *(MI_U32 *)((int)pvVar2 + iVar5 + 0xc), *(MI_U8 *)((int)pvVar2 + iVar5 + 0x10));
                        iVar8 = iVar8 + 1;
                    }
                    puVar6 = (u16 *)(*pvCmdqBuffer * 2 + -0x3000000);
                    *puVar6 = (*puVar6 & ~*(u16 *)((int)pvCmdqBuffer + 6)) | (*(u16 *)((int)pvCmdqBuffer + 6) & *(u16 *)(pvCmdqBuffer + 1));
                    pvCmdqBuffer = pvCmdqBuffer + 2;
                }
            }
            else if ((pvVar2 == NULL) || (*piVar3 == 0))
            {
                _HAL_DISP_UTILITY_AddWriteRegCmdqMaskMulti(pstCmdqInf,pvCmdqBuffer,MVar4);
            }
            else
                _HAL_DISP_UTILITY_DirectCmdqWriteWithCmdqCmd(pstCmdqCtx);
            *pMVar1 = 0;
            *piVar3 = 0;
        }
    }
    DRV_DISP_OS_ReleaseMutex(&pstCmdqCtx->stMutxCfg);
}

void HAL_DISP_UTILITY_WritePollCmd(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, MI_U32 u32PollTime, MI_U8 bPollEq, void *pvCtxIn)
{
    MI_U32 MVar1;
    u32 *puVar2;
    void *pvVar3;
    u32 *puVar4;
    u32 uVar5;
    int iVar6;

    if (pvCtxIn != NULL)
    {
        MVar1 = HAL_DISP_UTILITY_GetRegAccessMode(*(MI_U32 *)pvCtxIn);
        puVar2 = _HAL_DISP_UTILITY_GetCmdqCmdCnt(pvCtxIn);
        if (MVar1 == 1)
        {
            uVar5 = *puVar2;
            if (uVar5 < 0x20)
            {
                pvVar3 = _HAL_DISP_UTILITY_GetDirectCmdqBuffer(pvCtxIn);
                iVar6 = uVar5 * 0x14;
                puVar4 = _HAL_DISP_UTILITY_GetDirectCmdqCnt(pvCtxIn);
                *(u32 *)((int)pvVar3 + iVar6) = *puVar4;
                *(MI_U32 *)((int)pvVar3 + iVar6 + 4) = u32Reg;
                *(MI_U16 *)((int)pvVar3 + iVar6 + 10) = u16Mask;
                *(MI_U16 *)((int)pvVar3 + iVar6 + 8) = u16Val;
                *(MI_U32 *)((int)pvVar3 + iVar6 + 0xc) = u32PollTime;
                *(MI_U8 *)((int)pvVar3 + iVar6 + 0x10) = bPollEq;
                *puVar2 = *puVar2 + 1;
            }
            return;
        }
    }
    HAL_DISP_UTILITY_PollWait(NULL,u32Reg,u16Val,u16Mask,u32PollTime,bPollEq);
}

MI_U8 HAL_DISP_UTILITY_WritePollCmdByType(MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, MI_U32 u32PollTime, MI_U8 bPollEq, void *pvCtxIn, MI_DISP_IMPL_MhalRegAccessType_e enRegType)
{
    MI_U8 MVar1;
    MHAL_CMDQ_CmdqInterface_t *pvCmdqInf;

    if (enRegType == E_MI_DISP_REG_ACCESS_CPU)
    {
        pvCmdqInf = NULL;
    }
    else
    {
        if (enRegType != E_MI_DISP_REG_ACCESS_CMDQ_DIRECT)
        {
            HAL_DISP_UTILITY_WritePollCmd(u32Reg,u16Val,u16Mask,u32PollTime,bPollEq,pvCtxIn);
            return 0;
        }
        pvCmdqInf = *(MHAL_CMDQ_CmdqInterface_t **)((int)pvCtxIn + 0x14);
    }
    MVar1 = HAL_DISP_UTILITY_PollWait(pvCmdqInf,u32Reg,u16Val,u16Mask,u32PollTime,bPollEq);
    return MVar1;
}

void HAL_DISP_UTILITY_WriteDelayCmd(MI_U32 u32PollingTime, void *pvCtxIn)
{
    MI_U32 MVar1;
    u32 *puVar2;
    void *pvVar3;
    u32 *puVar4;
    u32 uVar5;
    int iVar6;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = pvCtxIn;

    MVar1 = HAL_DISP_UTILITY_GetRegAccessMode(pstCmdqCtx->s32UtilityId);
    if (MVar1 == 1)
    {
        puVar2 = _HAL_DISP_UTILITY_GetCmdqCmdCnt(pstCmdqCtx);
        uVar5 = *puVar2;
        if (uVar5 < 0x20)
        {
            pvVar3 = _HAL_DISP_UTILITY_GetCmdqCmdBuffer(pstCmdqCtx);
            iVar6 = uVar5 * 0x14;
            puVar4 = _HAL_DISP_UTILITY_GetDirectCmdqCnt(pstCmdqCtx);
            *(u32 *)((int)pvVar3 + iVar6) = *puVar4;
            *(MI_U32 *)((int)pvVar3 + iVar6 + 0xc) = u32PollingTime;
            *(u32 *)((int)pvVar3 + iVar6 + 4) = 0xffff02;
            *(u32 *)((int)pvVar3 + iVar6 + 8) = 0xffffffff;
            *(u8 *)((int)pvVar3 + iVar6 + 0x10) = 0;
            *puVar2 = *puVar2 + 1;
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
            }
        }
        else
        {
            s32CmdqRet = pstCmdqInf->MHAL_CMDQ_CmdqPollRegBits(pstCmdqInf, u32Reg, u16Val, u16Mask, bPollEq);
            if (s32CmdqRet)
            {
                bRet = 0;
            }
        }
    }
    return bRet;
}

MI_U8 HAL_DISP_UTILITY_AddWaitCmd(void *pvCtxIn)
{
    MI_BOOL bVar1;
    MI_U32 MVar2;
    int iVar3;
    MHAL_CMDQ_CmdqInterface_t *pvVar4;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = pvCtxIn;

    MVar2 = HAL_DISP_UTILITY_GetRegAccessMode(pstCmdqCtx->s32UtilityId);
    if (MVar2 == 1)
    {
        bVar1 = 1;
        if (((pstCmdqCtx != NULL) && (pvVar4 = pstCmdqCtx->pvCmdqInf, pvVar4 != NULL)) && (pvVar4->MHAL_CMDQ_CmdqAddWaitEventCmd != NULL))
        {
            iVar3 = pvVar4->MHAL_CMDQ_CmdqAddWaitEventCmd(pvVar4,0x25);
            bVar1 = iVar3 == 0;
        }
    }
    else
        bVar1 = 1;
    return bVar1;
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
    MI_U8 u8CmdqIdle = 0;
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf = pCfg;

    if ((pstCmdqInf != NULL) && (pstCmdqInf->MHAL_CMDQ_IsCmdqEmptyIdle != NULL))
        (*pstCmdqInf->MHAL_CMDQ_IsCmdqEmptyIdle)(pstCmdqInf,&u8CmdqIdle);
    return u8CmdqIdle;
}

void HAL_DISP_UTILITY_ReadBankCpyToBuffer(MI_U32 u32Bank, void *pBuf)
{
    if (g_u32DispUtilityCmdqInitFlag != 0)
    {
        CamOsMemcpy(pBuf,(void *)(u32Bank << 1),0x200);
        return;
    }
}

void HAL_DISP_UTILITY_SetRegAccessMode(MI_U32 u32Id, MI_U32 u32Mode)
{
    g_eDispRegAccessMode[u32Id] = u32Mode;
}

MI_U32 HAL_DISP_UTILITY_GetRegAccessMode(MI_U32 u32Id)
{
    return g_eDispRegAccessMode[u32Id];
}

#endif
