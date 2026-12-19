#include "cam_os_wrapper.h"
#include "../pub/hal_mipitx_csi_st.h"
#include "../../common/mipitx_csi_debug.h"
#include "../../../drv/inc/drv_mipitx_csi_ctx.h"
#include "../inc/hal_mipitx_csi.h"

typedef struct
{
    HalMipiTxCsiQueryRet_e (*pGetInfoFunc)(void *, void *);
    void (*pSetFunc)(void *, void *);
    short unsigned int u16CfgSize;
} HalMipiTxCsiQueryCallBackFunc_t;

void                   __HalMipiTxCsiIfSetLpllConfig(HalMipiTxCsiHwCtxContain_t *pMipiTxCsiHwCtx, unsigned int u32Dclk);
void                   __HalMipiTxCsiIfSetPolarityConfig(HalMipiTxCsiHwCtxContain_t *pMipiTxCsiHwCtx, HalMipiTxCsiParamConfig_t *pParamCfg);
void                   __HalMipiTxCsiIfSetDphyTimingConfig(DrvMipiTxCsiCtxConfig_t *pMipiTxCsiCtx, HalMipiTxCsiMipiTimingConfig_t *pMipiTimingCfg);
HalMipiTxCsiQueryRet_e _HalMipiTxCsiIfGetInfoParamConfig(void *pCtx, void *pCfg);
void                   _HalMipiTxCsiIfSetParamConfig(void *pCtx, void *pCfg);
HalMipiTxCsiQueryRet_e _HalMipiTxCsiIfGetInfoMipiTimingConfig(void *pCtx, void *pCfg);
void                   _HalMipiTxCsiIfSetMipiTimingConfig(void *pCtx, void *pCfg);
HalMipiTxCsiQueryRet_e _HalMipiTxCsiIfGetInfoProcessConfig(void *pCtx, void *pCfg);
void                   _HalMipiTxCsiIfSetProcessConfig(void *pCtx, void *pCfg);
unsigned char          _HalMipiTxCsiIfGetCallBack(DrvMipiTxCsiCtxConfig_t *pstMipiTxCsiCtx, HalMipiTxCsiQueryConfig_t *pstQueryCfg);
unsigned char          HalMipiTxCsiIfInit(void);
unsigned char          HalMipiTxCsiIfDeInit(void);
unsigned char          HalMipiTxCsiIfQuery(void *pCtx, void *pCfg);

unsigned int                    gu32MipiTxCsiClkRate = 288000000;
unsigned char                   gbMipiTxCsiHwIfInit;
HalMipiTxCsiQueryCallBackFunc_t gpMipiTxCsiCbTbl[E_HAL_MIPITX_CSI_QUERY_MAX];

void __HalMipiTxCsiIfSetLpllConfig(HalMipiTxCsiHwCtxContain_t *pMipiTxCsiHwCtx, unsigned int u32Dclk)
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
    else if (pstLpllCfg->u32DclkKbps > 400000 && pstLpllCfg->u32DclkKbps <= 800000)
    {
        pstLpllCfg->u16LpllLoopDiv = 8;
    }
    else
    {
        pstLpllCfg->u16LpllLoopDiv = 16;
    }

    MIPITX_CSI_DBG(MIPITX_CSI_DBG_LEVEL_HAL, "[MIPITX_CSI_HALIF][%s @%d], DclkKbps:%d, LoopDiv:%d\n", __FUNCTION__, 87,
                   pstLpllCfg->u32DclkKbps, pstLpllCfg->u16LpllLoopDiv);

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

    MIPITX_CSI_DBG(MIPITX_CSI_DBG_LEVEL_HAL, "[MIPITX_CSI_HALIF]%s %d::\n", __FUNCTION__, 107);

    HalMipiTxCsiSetLaneSwap(pstPolarityCfg);
}

void __HalMipiTxCsiIfSetDphyTimingConfig(DrvMipiTxCsiCtxConfig_t *pMipiTxCsiCtx, HalMipiTxCsiMipiTimingConfig_t *pMipiTimingCfg)
{
    HalMipiTxCsiHwDphyTimingConfig_t *pstDphyTimingCfg;

    pstDphyTimingCfg = &pMipiTxCsiCtx->pstHwCtx->stDphyTimingCfg;

    pstDphyTimingCfg->u8Lpx       = pMipiTimingCfg->u8Lpx;
    pstDphyTimingCfg->u8HsTrail   = pMipiTimingCfg->u8HsTrail;
    pstDphyTimingCfg->u8HsPrpr    = pMipiTimingCfg->u8HsPrpr;
    pstDphyTimingCfg->u8HsZero    = pMipiTimingCfg->u8HsZero;
    pstDphyTimingCfg->u8ClkHsPrpr = pMipiTimingCfg->u8ClkHsPrpr;
    pstDphyTimingCfg->u8ClkHsPre  = pMipiTimingCfg->u8ClkHsPre;
    pstDphyTimingCfg->u8ClkTrail  = pMipiTimingCfg->u8ClkTrail;
    pstDphyTimingCfg->u8ClkZero   = pMipiTimingCfg->u8ClkZero;
    pstDphyTimingCfg->u8ClkHsPost = pMipiTimingCfg->u8ClkHsPost;

    MIPITX_CSI_DBG(MIPITX_CSI_DBG_LEVEL_HAL, "[MIPITX_CSI_HALIF]%s %d:: Lpx:%x, (%x %x %x %x %x), (%x %x %x)\n", __FUNCTION__, 128,
                   pstDphyTimingCfg->u8Lpx, pstDphyTimingCfg->u8ClkHsPrpr, pstDphyTimingCfg->u8ClkZero,
                   pstDphyTimingCfg->u8ClkHsPre, pstDphyTimingCfg->u8ClkHsPost, pstDphyTimingCfg->u8ClkTrail,
                   pstDphyTimingCfg->u8HsPrpr, pstDphyTimingCfg->u8HsZero, pstDphyTimingCfg->u8HsTrail);

    HalMipiTxCsiHwSetDphyTiming(pstDphyTimingCfg);
}

static unsigned char _HalMipiTxCsiIfIsDataTypeSupported(HalMipiTxCsiDataType_e enType)
{
    return enType == E_HAL_MIPITX_CSI_DATA_TYPE_YUV422 || enType == E_HAL_MIPITX_CSI_DATA_TYPE_RAW8
           || enType == E_HAL_MIPITX_CSI_DATA_TYPE_RAW10 || enType == E_HAL_MIPITX_CSI_DATA_TYPE_RAW12
           || enType == E_HAL_MIPITX_CSI_DATA_TYPE_RAW14;
}

HalMipiTxCsiQueryRet_e _HalMipiTxCsiIfGetInfoParamConfig(void *pCtx, void *pCfg)
{
    HalMipiTxCsiQueryRet_e     enRet            = E_HAL_MIPITX_CSI_QUERY_RET_OK;
    DrvMipiTxCsiCtxConfig_t *  pMipiTxCsiCtxCfg = (DrvMipiTxCsiCtxConfig_t *)pCtx;
    HalMipiTxCsiParamConfig_t *pParamCfg        = (HalMipiTxCsiParamConfig_t *)pCfg;

    if (!_HalMipiTxCsiIfIsDataTypeSupported(pParamCfg->enOutDataType))
    {
        return E_HAL_MIPITX_CSI_QUERY_RET_NOTSUPPORT;
    }

    memcpy(&pMipiTxCsiCtxCfg->pstHalCtx->stParamCfg, pParamCfg, sizeof(HalMipiTxCsiParamConfig_t));

    MIPITX_CSI_DBG(MIPITX_CSI_DBG_LEVEL_HAL, "[MIPITX_CSI_HALIF][%s @%d], LaneSwap (%d, %d, %d, %d, %d)\n", __FUNCTION__, 151,
                   pParamCfg->eCh0, pParamCfg->eCh1, pParamCfg->eCh2, pParamCfg->eCh3, pParamCfg->eCh4);

    return enRet;
}

void _HalMipiTxCsiIfSetParamConfig(void *pCtx, void *pCfg)
{
    DrvMipiTxCsiCtxConfig_t *   pCtxCfg   = (DrvMipiTxCsiCtxConfig_t *)pCtx;
    HalMipiTxCsiParamConfig_t * pParamCfg = (HalMipiTxCsiParamConfig_t *)pCfg;
    HalMipiTxCsiHwCtxContain_t *pstHwCtx  = pCtxCfg->pstHwCtx;

    __HalMipiTxCsiIfSetLpllConfig(pstHwCtx, pParamCfg->u32Dclk);
    __HalMipiTxCsiIfSetPolarityConfig(pstHwCtx, pParamCfg);
    HalMipiTxCsiHwSetParamConfig(pstHwCtx, pParamCfg);

    MIPITX_CSI_DBG(MIPITX_CSI_DBG_LEVEL_HAL, "[MIPITX_CSI_HALIF][%s @%d]\n", __FUNCTION__, 168);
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
    HalMipiTxCsiMipiTimingConfig_t *pMipiTimingCfg = (HalMipiTxCsiMipiTimingConfig_t *)pCfg;

    HalMipiTxCsiHwPhySetting();
    __HalMipiTxCsiIfSetDphyTimingConfig((DrvMipiTxCsiCtxConfig_t *)pCtx, pMipiTimingCfg);

    MIPITX_CSI_DBG(MIPITX_CSI_DBG_LEVEL_HAL, "[MIPITX_CSI_HALIF][%s @%d]\n", __FUNCTION__, 189);
}

HalMipiTxCsiQueryRet_e _HalMipiTxCsiIfGetInfoProcessConfig(void *pCtx, void *pCfg)
{
    HalMipiTxCsiQueryRet_e        enRet            = E_HAL_MIPITX_CSI_QUERY_RET_OK;
    DrvMipiTxCsiCtxConfig_t *     pMipiTxCsiCtxCfg = (DrvMipiTxCsiCtxConfig_t *)pCtx;
    HalMipiTxCsiInputBufConfig_t *pBufCfg          = (HalMipiTxCsiInputBufConfig_t *)pCfg;

    if (!_HalMipiTxCsiIfIsDataTypeSupported(pBufCfg->enOutDataType))
    {
        return E_HAL_MIPITX_CSI_QUERY_RET_NOTSUPPORT;
    }

    memcpy(&pMipiTxCsiCtxCfg->pstHalCtx->stBufCfg, pBufCfg, sizeof(HalMipiTxCsiInputBufConfig_t));

    MIPITX_CSI_DBG(MIPITX_CSI_DBG_LEVEL_HAL,
                   "[MIPITX_CSI_HALIF][%s @%d], bTrig: %d, DataType: %s, TotalPixel: %d, StartAddr: 0x%lx\n", __FUNCTION__,
                   200, pBufCfg->bEn, PARSING_HAL_DATA_TYPE(pBufCfg->enOutDataType), pBufCfg->u32TotalPixel,
                   pBufCfg->u32PhyStartAddr);

    return enRet;
}

void _HalMipiTxCsiIfSetProcessConfig(void *pCtx, void *pCfg)
{
    HalMipiTxCsiInputBufConfig_t *pBufCfg = (HalMipiTxCsiInputBufConfig_t *)pCfg;

    HalMipiTxCsiHwSetProcess(pBufCfg);

    MIPITX_CSI_DBG(MIPITX_CSI_DBG_LEVEL_HAL, "[MIPITX_CSI_HALIF][%s @%d]\n", __FUNCTION__, 215);
}

unsigned char _HalMipiTxCsiIfGetCallBack(DrvMipiTxCsiCtxConfig_t *pstMipiTxCsiCtx, HalMipiTxCsiQueryConfig_t *pstQueryCfg)
{
    memset(&pstQueryCfg->stOutCfg, 0, sizeof(HalMipiTxCsiQueryOutConfig_t));

    if (pstQueryCfg->stInCfg.u32CfgSize != gpMipiTxCsiCbTbl[pstQueryCfg->stInCfg.enQueryType].u16CfgSize)
    {
        pstQueryCfg->stOutCfg.enQueryRet = E_HAL_MIPITX_CSI_QUERY_RET_CFGERR;
        MIPITX_CSI_ERR("[MIPITX_CSI_HALIF][%s @%d], Size: %d != %d\n", __FUNCTION__, 228, pstQueryCfg->stInCfg.u32CfgSize,
                       gpMipiTxCsiCbTbl[pstQueryCfg->stInCfg.enQueryType].u16CfgSize);
    }
    else
    {
        pstQueryCfg->stOutCfg.pSetFunc = gpMipiTxCsiCbTbl[pstQueryCfg->stInCfg.enQueryType].pSetFunc;

        if (pstQueryCfg->stOutCfg.pSetFunc == NULL)
        {
            pstQueryCfg->stOutCfg.enQueryRet = E_HAL_MIPITX_CSI_QUERY_RET_NOTSUPPORT;
        }
        else
        {
            pstQueryCfg->stOutCfg.enQueryRet =
                gpMipiTxCsiCbTbl[pstQueryCfg->stInCfg.enQueryType].pGetInfoFunc(pstMipiTxCsiCtx, pstQueryCfg->stInCfg.pInCfg);
        }
    }

    return TRUE;
}

unsigned char HalMipiTxCsiIfInit(void)
{
    if (gbMipiTxCsiHwIfInit == 0)
    {
        memset(gpMipiTxCsiCbTbl, 0, sizeof(HalMipiTxCsiQueryCallBackFunc_t) * E_HAL_MIPITX_CSI_QUERY_MAX);

        gpMipiTxCsiCbTbl[E_HAL_MIPITX_CSI_QUERY_PARAM].pSetFunc     = _HalMipiTxCsiIfSetParamConfig;
        gpMipiTxCsiCbTbl[E_HAL_MIPITX_CSI_QUERY_PARAM].pGetInfoFunc = _HalMipiTxCsiIfGetInfoParamConfig;
        gpMipiTxCsiCbTbl[E_HAL_MIPITX_CSI_QUERY_PARAM].u16CfgSize   = sizeof(HalMipiTxCsiParamConfig_t);

        gpMipiTxCsiCbTbl[E_HAL_MIPITX_CSI_QUERY_MIPI_TIMING_CFG].pSetFunc     = _HalMipiTxCsiIfSetMipiTimingConfig;
        gpMipiTxCsiCbTbl[E_HAL_MIPITX_CSI_QUERY_MIPI_TIMING_CFG].pGetInfoFunc = _HalMipiTxCsiIfGetInfoMipiTimingConfig;
        gpMipiTxCsiCbTbl[E_HAL_MIPITX_CSI_QUERY_MIPI_TIMING_CFG].u16CfgSize   = sizeof(HalMipiTxCsiMipiTimingConfig_t);

        gpMipiTxCsiCbTbl[E_HAL_MIPITX_CSI_QUERY_PROCESS].pSetFunc     = _HalMipiTxCsiIfSetProcessConfig;
        gpMipiTxCsiCbTbl[E_HAL_MIPITX_CSI_QUERY_PROCESS].pGetInfoFunc = _HalMipiTxCsiIfGetInfoProcessConfig;
        gpMipiTxCsiCbTbl[E_HAL_MIPITX_CSI_QUERY_PROCESS].u16CfgSize   = sizeof(HalMipiTxCsiInputBufConfig_t);

        HalMipiTxCsiHwInit();
        HalMipiTxCsiSetClk(gu32MipiTxCsiClkRate);
        gbMipiTxCsiHwIfInit = TRUE;
    }

    return TRUE;
}

unsigned char HalMipiTxCsiIfDeInit(void)
{
    if (gbMipiTxCsiHwIfInit == 0)
    {
        MIPITX_CSI_ERR("[MIPITX_CSI_HALIF][%s @%d], HalIf does not initiate\n", __FUNCTION__, 293);
        return FALSE;
    }

    gbMipiTxCsiHwIfInit = FALSE;
    memset(gpMipiTxCsiCbTbl, 0, sizeof(HalMipiTxCsiQueryCallBackFunc_t) * E_HAL_MIPITX_CSI_QUERY_MAX);

    return TRUE;
}

unsigned char HalMipiTxCsiIfQuery(void *pCtx, void *pCfg)
{
    unsigned char bRet;

    if (pCtx == NULL || pCfg == NULL)
    {
        MIPITX_CSI_ERR("[MIPITX_CSI_HALIF][%s @%d], QueryCfg is Empty\n", __FUNCTION__, 309);
        bRet = FALSE;
    }
    else
    {
        bRet = _HalMipiTxCsiIfGetCallBack((DrvMipiTxCsiCtxConfig_t *)pCtx, (HalMipiTxCsiQueryConfig_t *)pCfg);
    }

    return bRet;
}
