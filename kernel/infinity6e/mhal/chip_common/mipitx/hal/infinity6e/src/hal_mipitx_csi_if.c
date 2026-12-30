#include "../pub/hal_mipitx_csi_st.h"
#include "../pub/mipitx_csi_debug.h"
#include "../../../drv/inc/drv_mipitx_csi_ctx.h"
#include "cam_os_wrapper.h"
#include "../inc/hal_mipitx_csi.h"

typedef struct
{
    HalMipiTxCsiQueryRet_e (*pGetInfoFunc)(void *, void *);
    void (*pSetFunc)(void *, void *);
    short unsigned int u16CfgSize;
} HalMipiTxCsiQueryCallBackFunc_t;

void __HalMipiTxCsiIfSetLpllConfig(HalMipiTxCsiHwCtxContain_t *pMipiTxCsiHwCtx, long unsigned int u32Dclk);
void __HalMipiTxCsiIfSetPolarityConfig(HalMipiTxCsiHwCtxContain_t *pMipiTxCsiHwCtx, HalMipiTxCsiParamConfig_t *pParamCfg);
void __HalMipiTxCsiIfSetDphyTimingConfig(DrvMipiTxCsiCtxConfig_t *pMipiTxCsiCtx, HalMipiTxCsiMipiTimingConfig_t *pMipiTimingCfg);
HalMipiTxCsiQueryRet_e _HalMipiTxCsiIfGetInfoParamConfig(void *pCtx, void *pCfg);
void _HalMipiTxCsiIfSetParamConfig(void *pCtx, void *pCfg);
HalMipiTxCsiQueryRet_e _HalMipiTxCsiIfGetInfoMipiTimingConfig(void *pCtx, void *pCfg);
void _HalMipiTxCsiIfSetMipiTimingConfig(void *pCtx, void *pCfg);
HalMipiTxCsiQueryRet_e _HalMipiTxCsiIfGetInfoProcessConfig(void *pCtx, void *pCfg);
void _HalMipiTxCsiIfSetProcessConfig(void *pCtx, void *pCfg);
unsigned char _HalMipiTxCsiIfGetCallBack(DrvMipiTxCsiCtxConfig_t *pstMipiTxCsiCtx, HalMipiTxCsiQueryConfig_t *pstQueryCfg);
unsigned char HalMipiTxCsiIfInit(void);
unsigned char HalMipiTxCsiIfDeInit(void);
unsigned char HalMipiTxCsiIfQuery(void *pCtx, void *pCfg);

unsigned char                   gbMipiTxCsiHwIfInit;
HalMipiTxCsiQueryCallBackFunc_t gpMipiTxCsiCbTbl[E_HAL_MIPITX_CSI_QUERY_MAX];

void __HalMipiTxCsiIfSetLpllConfig(HalMipiTxCsiHwCtxContain_t *pMipiTxCsiHwCtx, long unsigned int u32Dclk)
{
    HalMipiTxCsiHwLpllConfig_t *pstLpllCfg;

    pstLpllCfg = &pMipiTxCsiHwCtx->stLpllConfig;
    pstLpllCfg->u32Dclk     = u32Dclk;
    pstLpllCfg->u32DclkKbps = u32Dclk / 1000;
    if (pstLpllCfg->u32DclkKbps > 100000 && pstLpllCfg->u32DclkKbps <= 200000)
    {
        pstLpllCfg->u16LpllLoopDiv = 2;
    }
    else if (pstLpllCfg->u32DclkKbps > 200000 && pstLpllCfg->u32DclkKbps <= 400000)
    {
        pstLpllCfg->u16LpllLoopDiv = 4;
    }
    else
        pstLpllCfg->u16LpllLoopDiv = (pstLpllCfg->u32DclkKbps > 400000 && pstLpllCfg->u32DclkKbps <= 800000) ? 8 : 16;
    MIPITX_CSI_DBG(MIPITX_CSI_DBG_LEVEL_HAL, "[MIPITX_CSI_HALIF] %s %d:: DclkKbps:%d, LoopDiv:%d\n", __FUNCTION__, 85, pstLpllCfg->u32DclkKbps, pstLpllCfg->u16LpllLoopDiv);
    HalMipiTxCsiHwSetLpllConfig(pstLpllCfg);
}

void __HalMipiTxCsiIfSetPolarityConfig(HalMipiTxCsiHwCtxContain_t *pMipiTxCsiHwCtx, HalMipiTxCsiParamConfig_t *pParamCfg)
{
    HalMipiTxCsiHwPolarityConfig_t *pstPolarityCfg;

    pstPolarityCfg = &pMipiTxCsiHwCtx->stPolarityConfig;
    pstPolarityCfg->enPolCh0 = pParamCfg->eCh0;
    pstPolarityCfg->enPolCh1 = pParamCfg->eCh1;
    pstPolarityCfg->enPolCh2 = pParamCfg->eCh2;
    pstPolarityCfg->enPolCh3 = pParamCfg->eCh3;
    pstPolarityCfg->enPolCh4 = pParamCfg->eCh4;
    MIPITX_CSI_DBG(MIPITX_CSI_DBG_LEVEL_HAL, "[MIPITX_CSI_HALIF]%s %d::\n", __FUNCTION__, 105);
    HalMipiTxCsiSetLaneSwap(pstPolarityCfg);
}

void __HalMipiTxCsiIfSetDphyTimingConfig(DrvMipiTxCsiCtxConfig_t *pMipiTxCsiCtx, HalMipiTxCsiMipiTimingConfig_t *pMipiTimingCfg)
{
    u8 uVar1;
    u8 uVar2;
    u8 uVar3;
    u8 uVar4;
    u8 uVar5;
    u8 uVar6;
    u8 uVar8;
    u8 uVar9;
    HalMipiTxCsiHwCtxContain_t *pstDphyTimingCfg;

    pstDphyTimingCfg = pMipiTxCsiCtx->pstHwCtx;
    uVar1 = pMipiTimingCfg->u8Lpx;
    (pstDphyTimingCfg->stDphyTimingCfg).u8Lpx = uVar1;
    uVar8 = pMipiTimingCfg->u8HsTrail;
    (pstDphyTimingCfg->stDphyTimingCfg).u8HsTrail = uVar8;
    uVar2 = pMipiTimingCfg->u8HsPrpr;
    (pstDphyTimingCfg->stDphyTimingCfg).u8HsPrpr = uVar2;
    uVar9 = pMipiTimingCfg->u8HsZero;
    (pstDphyTimingCfg->stDphyTimingCfg).u8HsZero = uVar9;
    uVar3 = pMipiTimingCfg->u8ClkHsPrpr;
    (pstDphyTimingCfg->stDphyTimingCfg).u8ClkHsPrpr = uVar3;
    uVar4 = pMipiTimingCfg->u8ClkHsPre;
    (pstDphyTimingCfg->stDphyTimingCfg).u8ClkHsPre = uVar4;
    uVar5 = pMipiTimingCfg->u8ClkTrail;
    (pstDphyTimingCfg->stDphyTimingCfg).u8ClkTrail = uVar5;
    uVar6 = pMipiTimingCfg->u8ClkZero;
    (pstDphyTimingCfg->stDphyTimingCfg).u8ClkZero = uVar6;
    (pstDphyTimingCfg->stDphyTimingCfg).u8ClkHsPost = pMipiTimingCfg->u8ClkHsPost;
    if ((_gu32MipiTxCsiDbgLevel & 2) != 0)
        CamOsPrintf("[MIPITX_CSI_HALIF]%s %d:: Lpx:%x, (%x %x %x %x %x), (%x %x %x)\n", __FUNCTION__, 0x7e, uVar1, uVar3, uVar6, uVar4, pMipiTimingCfg->u8ClkHsPost, uVar5, uVar2, uVar9, uVar8);
    HalMipiTxCsiHwSetDphyTiming(&pstDphyTimingCfg->stDphyTimingCfg);
}

HalMipiTxCsiQueryRet_e _HalMipiTxCsiIfGetInfoParamConfig(void *pCtx, void *pCfg)
{
    u32 *puVar1;
    u32 *puVar3;
    u32 *puVar2;

    puVar1 = pCfg;
    puVar3 = *(u32 **)((int)pCtx + 4);
    do
    {
        puVar2 = puVar1 + 1;
        *puVar3 = *puVar1;
        puVar1 = puVar2;
        puVar3 = puVar3 + 1;
    } while (puVar2 != (u32 *)((int)pCfg + 0x40));
    return E_HAL_MIPITX_CSI_QUERY_RET_OK;
}

void _HalMipiTxCsiIfSetParamConfig(void *pCtx, void *pCfg)
{
    HalMipiTxCsiHwCtxContain_t *pMipiTxCsiHwCtx;

    pMipiTxCsiHwCtx = *(HalMipiTxCsiHwCtxContain_t **)((int)pCtx + 8);
    __HalMipiTxCsiIfSetLpllConfig(pMipiTxCsiHwCtx,*(unsigned long *)((int)pCfg + 0x14));
    __HalMipiTxCsiIfSetPolarityConfig(pMipiTxCsiHwCtx,pCfg);
    HalMipiTxCsiHwSetParamConfig(pMipiTxCsiHwCtx,pCfg);
    if (_gu32MipiTxCsiDbgLevel & 0x2)
    {
        CamOsPrintf("[MIPITX_CSI_HALIF] %s %d\n", __FUNCTION__, 0xa1);
        return;
    }
}

HalMipiTxCsiQueryRet_e _HalMipiTxCsiIfGetInfoMipiTimingConfig(void *pCtx, void *pCfg)
{
    HalMipiTxCsiQueryRet_e          enRet            = E_HAL_MIPITX_CSI_QUERY_RET_OK;
    DrvMipiTxCsiCtxConfig_t *       pMipiTxCsiCtxCfg = (DrvMipiTxCsiCtxConfig_t *)pCtx;
    HalMipiTxCsiMipiTimingConfig_t *pMipiTimingCfg   = (HalMipiTxCsiMipiTimingConfig_t *)pCfg;

    memcpy(&pMipiTxCsiCtxCfg->pstHalCtx->stMipiTimingCfg, pMipiTimingCfg, sizeof(HalMipiTxCsiMipiTimingConfig_t));

    return enRet;
}

void _HalMipiTxCsiIfSetMipiTimingConfig(void *pCtx, void *pCfg)
{
    HalMipiTxCsiHwPhySetting();
    __HalMipiTxCsiIfSetDphyTimingConfig(pCtx,pCfg);
    if (_gu32MipiTxCsiDbgLevel & 0x2)
    {
        CamOsPrintf("[MIPITX_CSI_HALIF] %s %d\n", __FUNCTION__, 0xb5);
        return;
    }
}

HalMipiTxCsiQueryRet_e _HalMipiTxCsiIfGetInfoProcessConfig(void *pCtx, void *pCfg)
{
    u32 *puVar1;
    u32 *puVar3;
    u32 *puVar2;

    puVar1 = pCfg;
    puVar3 = (u32 *)(*(int *)((int)pCtx + 4) + 0x4c);
    do
    {
        puVar2 = puVar1 + 1;
        *puVar3 = *puVar1;
        puVar1 = puVar2;
        puVar3 = puVar3 + 1;
    } while (puVar2 != (u32 *)((int)pCfg + 0x10));
    return E_HAL_MIPITX_CSI_QUERY_RET_OK;
}

void _HalMipiTxCsiIfSetProcessConfig(void *pCtx, void *pCfg)
{
    HalMipiTxCsiHwSetProcess(pCfg);
}

unsigned char _HalMipiTxCsiIfGetCallBack(DrvMipiTxCsiCtxConfig_t *pstMipiTxCsiCtx, HalMipiTxCsiQueryConfig_t *pstQueryCfg)
{
    memset(&pstQueryCfg->stOutCfg, 0, sizeof(HalMipiTxCsiQueryOutConfig_t));
    if (pstQueryCfg->stInCfg.u32CfgSize != gpMipiTxCsiCbTbl[pstQueryCfg->stInCfg.enQueryType].u16CfgSize)
    {
        pstQueryCfg->stOutCfg.enQueryRet = E_HAL_MIPITX_CSI_QUERY_RET_CFGERR;
        MIPITX_CSI_ERR("[MIPITX_CSI_HALIF] %s %d, Size %d != %d\n", __FUNCTION__, 212, pstQueryCfg->stInCfg.u32CfgSize, gpMipiTxCsiCbTbl[pstQueryCfg->stInCfg.enQueryType].u16CfgSize);
    }
    else
    {
        pstQueryCfg->stOutCfg.pSetFunc = gpMipiTxCsiCbTbl[pstQueryCfg->stInCfg.enQueryType].pSetFunc;
        if (pstQueryCfg->stOutCfg.pSetFunc == NULL)
        {
            pstQueryCfg->stOutCfg.enQueryRet = E_HAL_MIPITX_CSI_QUERY_RET_NOTSUPPORT;
        }
        else
            pstQueryCfg->stOutCfg.enQueryRet = gpMipiTxCsiCbTbl[pstQueryCfg->stInCfg.enQueryType].pGetInfoFunc(pstMipiTxCsiCtx, pstQueryCfg->stInCfg.pInCfg);
    }
    return TRUE;
}

unsigned char HalMipiTxCsiIfInit(void)
{
    if (gbMipiTxCsiHwIfInit == 0)
    {
        memset(&gpMipiTxCsiCbTbl[0].u16CfgSize,0,0x1c);
        gpMipiTxCsiCbTbl[0].pSetFunc = _HalMipiTxCsiIfSetParamConfig;
        gpMipiTxCsiCbTbl[0].pGetInfoFunc = _HalMipiTxCsiIfGetInfoParamConfig;
        gpMipiTxCsiCbTbl[0].u16CfgSize = 0x40;
        gpMipiTxCsiCbTbl[1].pSetFunc = _HalMipiTxCsiIfSetMipiTimingConfig;
        gpMipiTxCsiCbTbl[1].pGetInfoFunc = _HalMipiTxCsiIfGetInfoMipiTimingConfig;
        gpMipiTxCsiCbTbl[1].u16CfgSize = 9;
        gpMipiTxCsiCbTbl[2].pSetFunc = _HalMipiTxCsiIfSetProcessConfig;
        gpMipiTxCsiCbTbl[2].pGetInfoFunc = _HalMipiTxCsiIfGetInfoProcessConfig;
        gpMipiTxCsiCbTbl[2].u16CfgSize = 0x10;
        HalMipiTxCsiHwInit();
        HalMipiTxCsiSetClk(288000000);
        gbMipiTxCsiHwIfInit = 1;
        return 1;
    }
    return 1;
}

unsigned char HalMipiTxCsiIfDeInit(void)
{
    unsigned char bRet = FALSE;

    if (gbMipiTxCsiHwIfInit)
    {
        gbMipiTxCsiHwIfInit = 0;
        memset(gpMipiTxCsiCbTbl, 0, sizeof(gpMipiTxCsiCbTbl));
        bRet = TRUE;
    }
    else
    {
        MIPITX_CSI_ERR("[MIPITX_CSI_HALIF] %s %d, HalIf does not initiate\n", __FUNCTION__, 277);
    }
    return bRet;
}


unsigned char HalMipiTxCsiIfQuery(void *pCtx, void *pCfg)
{
    if ((pCtx != NULL) && (pCfg != NULL))
        return _HalMipiTxCsiIfGetCallBack(pCtx,pCfg);
    CamOsPrintf("\x1b[1;31m[MIPITX_CSI_HALIF] %s %d, QueryCfg is Empty\n\x1b[m", __FUNCTION__, 0x125);
    return 0;
}
