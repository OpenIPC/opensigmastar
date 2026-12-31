
#define HAL_DISP_DEVICE_MAX    1
#define DISP_DBG_LEVEL_CLK          0x00000100
#ifdef HAL_DISP_C

typedef struct
{
    MI_U32 u32Reg;
    MI_U16 u16Mak;
    MI_U16 u16shift;
} HAL_DISP_CLK_SetReg_t;

MI_U32 g_u32DispClkNum = 3;


MI_U32 g_u32DispClkDispPllId = 2;


HAL_DISP_CLK_GpCtrlConfig_t g_stDispClkGpCtrlCfg[1];

static void _HAL_DISP_CLK_FillRegStruct(HAL_DISP_CLK_SetReg_t *pCfg, MI_U32 u32Reg, MI_U16 u16Mak, MI_U16 u16shift)
{
    pCfg->u32Reg = u32Reg;
    pCfg->u16shift = u16shift;
    pCfg->u16Mak = u16Mak;
}

static void _HAL_DISP_CLK_GetVal(MI_U16 u16Val, MI_U8 *pbEn, MI_U32 *pu32ClkRate)
{
    *pbEn = ~(u8)u16Val & 1;
    *pu32ClkRate = (u32)(u16Val >> 2);
}

static MI_U16 _HAL_DISP_CLK_SetVal(MI_U8 bEn, MI_U32 u32ClkRate, MI_U16 u16shift)
{
    MI_U16 u16Val;

    u16Val = bEn ? 0 : 1 << u16shift;
    u16Val |= u32ClkRate << (u16shift + 2);
    return u16Val;
}

static MI_U8 HalDispClkSetOdclk(HAL_DISP_CLK_GpCtrlType_e eDevTypeEn, HAL_DISP_CLK_GpCtrlType_e *eDevType, MI_U8 *u8bEn)
{
    MI_U16 u16Val;

    if ((int)(eDevTypeEn << 0x1e) < 0)
    {
        HAL_DISP_UTILITY_W2BYTEMSKDirect(0x113348,(u16)(*u8bEn == 0),0xf00);
        HAL_DISP_UTILITY_W2BYTEMSKDirect(0x113348,u16Val,0xf000);
    }
    return 1;
}

MI_U8 HAL_DISP_CLK_GetClkMuxAttr(MI_U32 u32Idx)
{
    return u32Idx != 2;
}

void HAL_DISP_CLK_GetClkDispPixel0(MI_U32 u32Dev, MI_U8 *pbEn, MI_U32 *pu32ClkRate)
{
    MI_U16 u16Val = 0;

    if (u32Dev == 0)
    {
        u16Val = HAL_DISP_UTILITY_R2BYTEDirect(0x103892) & 0x3F;
    }
    _HAL_DISP_CLK_GetVal(u16Val, pbEn, pu32ClkRate);
}

void HAL_DISP_CLK_SetClkDispPixel0(MI_U32 u32Dev, MI_U8 bEn, MI_U32 u32ClkRate)
{
    MI_U16 u16Val;
    HAL_DISP_CLK_SetReg_t stCfg;

    if (u32Dev == 0)
    {
        _HAL_DISP_CLK_FillRegStruct(&stCfg,0x103892,0x3f,0);
        u16Val = _HAL_DISP_CLK_SetVal(bEn,u32ClkRate,stCfg.u16shift);
        HAL_DISP_UTILITY_W2BYTEMSKDirect(stCfg.u32Reg,u16Val,stCfg.u16Mak);
    }
}

MI_U32 HAL_DISP_CLK_MapBasicClkgenToIdx(HAL_DISP_CLK_Type_e enClkType, MI_U32 u32ClkRate)
{
    MI_U32 u32ClkIdx = 0;

    switch (enClkType)
    {
        case E_HAL_DISP_CLK_FCLK:
            u32ClkIdx = 0;
            break;
        case E_HAL_DISP_CLK_DISP_PIXEL_0:
            u32ClkIdx = 9;
            break;
        case E_HAL_DISP_CLK_DISPPLL_CLK:
            u32ClkIdx = 0;
            break;
        default:
            break;
    }
    return u32ClkIdx;
}

MI_U32 HAL_DISP_CLK_MapBasicClkgenToRate(HAL_DISP_CLK_Type_e enClkType, MI_U32 u32ClkRateIdx)
{
    MI_U32 MVar1;

    if (enClkType == E_HAL_DISP_CLK_DISP_PIXEL_0)
    {
        if (u32ClkRateIdx == 0)
            return 72000000;
        if (u32ClkRateIdx != 1)
        {
            MVar1 = 50000000;
            if (u32ClkRateIdx == 2)
                MVar1 = 100000000;
            return MVar1;
        }
        return 54000000;
    }
    if (enClkType == E_HAL_DISP_CLK_DISPPLL_CLK)
        return 0x8d9ee20;
    if (enClkType != E_HAL_DISP_CLK_FCLK)
        return 0;
    if (u32ClkRateIdx == 0)
        return 288000000;
    if (u32ClkRateIdx == 1)
        return 192000000;
    if (u32ClkRateIdx == 2)
        return 144000000;
    if (u32ClkRateIdx != 3)
    {
        MVar1 = 216000000;
        if (u32ClkRateIdx == 4)
            MVar1 = 240000000;
        return MVar1;
    }
    return 320000000;
}

void HAL_DISP_CLK_GetBasicClkgen(HAL_DISP_CLK_Type_e enClkType, MI_U8 *pbEn, MI_U32 *pu32ClkRate)
{
    MI_U16 MVar1;
    MI_U32 u32Reg;
    MI_U16 u16shift;
    HAL_DISP_CLK_SetReg_t stCfg;

    if (enClkType == E_HAL_DISP_CLK_DISP_PIXEL_0)
    {
        u32Reg = 0x103892;
        u16shift = 0;
        MVar1 = 0x3f;
    }
    else if (enClkType == E_HAL_DISP_CLK_DISPPLL_CLK)
    {
        u32Reg = 0x103780;
        u16shift = 0xf;
        MVar1 = 0x8000;
    }
    else
    {
        if (enClkType != E_HAL_DISP_CLK_FCLK)
            return;
        u32Reg = 0x1038c8;
        MVar1 = 0x1f;
        u16shift = 0;
    }
    _HAL_DISP_CLK_FillRegStruct(&stCfg,u32Reg,MVar1,u16shift);
    MVar1 = HAL_DISP_UTILITY_R2BYTEDirect(stCfg.u32Reg);
    _HAL_DISP_CLK_GetVal((MI_U16)((int)(u32)(MVar1 & stCfg.u16Mak) >> (stCfg.u16shift & 0xff)),pbEn,pu32ClkRate );
}

void HAL_DISP_CLK_SetBasicClkgen(HAL_DISP_CLK_Type_e enClkType, MI_U8 bEn, MI_U32 u32ClkRate)
{
    MI_U16 MVar1;
    MI_U32 u32Reg;
    MI_U16 u16shift;
    HAL_DISP_CLK_SetReg_t stCfg;

    if (enClkType == E_HAL_DISP_CLK_DISP_PIXEL_0)
    {
        u32Reg = 0x103892;
        u16shift = 0;
        MVar1 = 0x3f;
    }
    else if (enClkType == E_HAL_DISP_CLK_DISPPLL_CLK)
    {
        u32Reg = 0x103780;
        u16shift = 0xf;
        MVar1 = 0x8000;
    }
    else
    {
        if (enClkType != E_HAL_DISP_CLK_FCLK)
            return;
        u32Reg = 0x1038c8;
        MVar1 = 0x1f;
        u16shift = 0;
    }
    _HAL_DISP_CLK_FillRegStruct(&stCfg,u32Reg,MVar1,u16shift);
    MVar1 = _HAL_DISP_CLK_SetVal(bEn,u32ClkRate,stCfg.u16shift);
    HAL_DISP_UTILITY_W2BYTEMSKDirect(stCfg.u32Reg,MVar1,stCfg.u16Mak);
}

void HAL_DISP_CLK_InitGpCtrlCfg(void *pCtx)
{
    DRV_DISP_CTX_DeviceContain_t *pDVar1;
    HAL_DISP_HwContain_t *pHVar2;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = pCtx;

    pHVar2 = pstDispCtxCfg->pstCtxContain->pstHalHwContain;
    pDVar1 = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    if (pHVar2->bClkGpCtrl[pDVar1->u32DevId] == 0)
    {
        CamOsMemset(g_stDispClkGpCtrlCfg,0,8);
        pstDispCtxCfg->pstCtxContain->pstHalHwContain->pvClkGpCtrl[pDVar1->u32DevId] = g_stDispClkGpCtrlCfg + pDVar1->u32DevId;
        pHVar2->bClkGpCtrl[pDVar1->u32DevId] = 1;
    }
}

void HAL_DISP_CLK_DeInitGpCtrlCfg(void *pCtx)
{
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain =
        pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    HAL_DISP_HwContain_t *pstHalHwContain = pstDispCtxCfg->pstCtxContain->pstHalHwContain;

    if (pstHalHwContain->bClkGpCtrl[pstDevContain->u32DevId] == 1)
    {
        pstHalHwContain->pvClkGpCtrl[pstDevContain->u32DevId] = NULL;
        pstHalHwContain->bClkGpCtrl[pstDevContain->u32DevId] = 0;
    }
}

void HAL_DISP_CLK_SetGpCtrlCfg(void *pCtx)
{
    HAL_DISP_CLK_GpCtrlType_e eDevTypeEn;
    HAL_DISP_CLK_GpCtrlConfig_t *pHVar1;
    HAL_DISP_CLK_GpCtrlConfig_t stFameClkGpCtrlCfg = {0};
    HAL_DISP_CLK_GpCtrlType_e eDevType[1];
    MI_U8 u8bEn[1];
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = pCtx;

    stFameClkGpCtrlCfg.eType = E_HAL_DISP_CLK_GP_CTRL_NONE;
    pHVar1 = pstDispCtxCfg->pstCtxContain->pstHalHwContain->pvClkGpCtrl[0];
    if (pHVar1 == NULL)
        pHVar1 = &stFameClkGpCtrlCfg;
    eDevTypeEn = pHVar1->eType;
    eDevType[0] = eDevTypeEn;
    u8bEn[0] = pHVar1->bEn;
    if (u8bEn[0] == 0)
        eDevTypeEn = E_HAL_DISP_CLK_GP_CTRL_NONE;
    HalDispClkSetOdclk(eDevTypeEn,eDevType,u8bEn);
}

void HAL_DISP_CLK_Init(MI_U8 bEn)
{
}

#endif
