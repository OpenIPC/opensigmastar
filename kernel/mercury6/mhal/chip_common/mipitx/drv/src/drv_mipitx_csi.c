#include "cam_os_wrapper.h"
#include "../../../common/mhal_common.h"
#include "../pub/mhal_mipitx_csi.h"
#include "../../hal/mercury6/pub/hal_mipitx_csi_st.h"
#include "../../hal/common/mipitx_csi_debug.h"
#include "../inc/drv_mipitx_csi_ctx.h"
#include "../../hal/mercury6/pub/hal_mipitx_csi_irq.h"
#include "../inc/linux/drv_mipitx_csi_os.h"
#include "../../hal/mercury6/pub/hal_mipitx_csi_if.h"

void _DrvMipiTxCsiIfTransTimingConfigToHal(MhalMipiTxCsiMipiTimingConfig_t *pstMhalCfg, HalMipiTxCsiMipiTimingConfig_t *pstHalCfg);
void _DrvMipiTxCsiIfTransTimingConfigToMHal(MhalMipiTxCsiMipiTimingConfig_t *pstMhalCfg, HalMipiTxCsiMipiTimingConfig_t *pstHalCfg);
void _DrvMipiTxCsiIfTransParamToHal(MhalMipiTxCsiParamConfig_t *pstMhalCfg, HalMipiTxCsiParamConfig_t *pstHalCfg);
void _DrvMipiTxCsiIfTransParamToMhal(MhalMipiTxCsiParamConfig_t *pstMhalCfg, HalMipiTxCsiParamConfig_t *pstHalCfg);
void _DrvMipiTxCsiIfTransBufConfigToHal(MhalMipiTxCsiInputBufConfig_t *pstMhalCfg, HalMipiTxCsiInputBufConfig_t *pstHalCfg);
unsigned char _DrvMipiTxCsiIfExecuteQuery(void *pCtx, HalMipiTxCsiQueryConfig_t *pstQueryCfg);
void _DrvMipiTxCsiIrqEnableIrq(short unsigned int u16IRQ);
void _DrvMipiTxCsiIrqDisableIrq(short unsigned int u16IRQ);
unsigned char DrvMipiTxCsiIfCreateInstance(void **pCtx);
unsigned char DrvMipiTxCsiIfDestroyInstance(void *pCtx);
unsigned char DrvMipiTxCsiIfSetParamConfig(void *pCtx, MhalMipiTxCsiParamConfig_t *pParamCfg);
unsigned char DrvMipiTxCsiIfGetParamConfig(void *pCtx, MhalMipiTxCsiParamConfig_t *pParamCfg);
unsigned char DrvMipiTxCsiIfSetMipiTimingConfig(void *pCtx, MhalMipiTxCsiMipiTimingConfig_t *pstMipiTimingCfg);
unsigned char DrvMipiTxCsiIfGetMipiTimingConfig(void *pCtx, MhalMipiTxCsiMipiTimingConfig_t *pstMipiTimingCfg);
unsigned char DrvMipiTxCsiIfProcess(void *pCtx, MhalMipiTxCsiInputBufConfig_t *pBufCfg);
long long unsigned int DrvMipiTxCsiIfGetSystemTimeStamp(void);
unsigned char DrvMipiTxCsiIfGetIrqNum(unsigned int *pu32IrqNum);
unsigned char DrvMipiTxCsiIfEnableIrq(unsigned char bEn);
MHalMipiTxCsiIrqStatus_e DrvMipiTxCsiIfCheckIrq(void);
unsigned char DrvMipiTxCsiIfSetDbgLevel(void *pDbgLevel);

unsigned int _gu32MipiTxCsiDbgLevel;

void _DrvMipiTxCsiIfTransTimingConfigToHal(MhalMipiTxCsiMipiTimingConfig_t *pstMhalCfg, HalMipiTxCsiMipiTimingConfig_t *pstHalCfg)
{
    pstHalCfg->u8Lpx       = pstMhalCfg->u8Lpx;
    pstHalCfg->u8ClkHsPrpr = pstMhalCfg->u8ClkHsPrpr;
    pstHalCfg->u8ClkZero   = pstMhalCfg->u8ClkZero;
    pstHalCfg->u8ClkHsPre  = pstMhalCfg->u8ClkHsPre;
    pstHalCfg->u8ClkHsPost = pstMhalCfg->u8ClkHsPost;
    pstHalCfg->u8ClkTrail  = pstMhalCfg->u8ClkTrail;
    pstHalCfg->u8HsPrpr    = pstMhalCfg->u8HsPrpr;
    pstHalCfg->u8HsZero    = pstMhalCfg->u8HsZero;
    pstHalCfg->u8HsTrail   = pstMhalCfg->u8HsTrail;
}

void _DrvMipiTxCsiIfTransTimingConfigToMHal(MhalMipiTxCsiMipiTimingConfig_t *pstMhalCfg, HalMipiTxCsiMipiTimingConfig_t *pstHalCfg)
{
    pstMhalCfg->u8Lpx       = pstHalCfg->u8Lpx;
    pstMhalCfg->u8HsPrpr    = pstHalCfg->u8HsPrpr;
    pstMhalCfg->u8HsZero    = pstHalCfg->u8HsZero;
    pstMhalCfg->u8HsTrail   = pstHalCfg->u8HsTrail;
    pstMhalCfg->u8ClkHsPrpr = pstHalCfg->u8ClkHsPrpr;
    pstMhalCfg->u8ClkZero   = pstHalCfg->u8ClkZero;
    pstMhalCfg->u8ClkHsPre  = pstHalCfg->u8ClkHsPre;
    pstMhalCfg->u8ClkHsPost = pstHalCfg->u8ClkHsPost;
    pstMhalCfg->u8ClkTrail  = pstHalCfg->u8ClkTrail;
}

void _DrvMipiTxCsiIfTransParamToHal(MhalMipiTxCsiParamConfig_t *pstMhalCfg, HalMipiTxCsiParamConfig_t *pstHalCfg)
{
    pstHalCfg->u32Width      = pstMhalCfg->u32Width;
    pstHalCfg->u32Height     = pstMhalCfg->u32Height;
    pstHalCfg->enOutDataType = (HalMipiTxCsiDataType_e)pstMhalCfg->enOutDataType;
    pstHalCfg->enLaneNum     = pstMhalCfg->enLaneNum == E_MHAL_MIPITX_CSI_LANE_NUM_1   ? E_HAL_MIPITX_CSI_LANE_NUM_1
                               : pstMhalCfg->enLaneNum == E_MHAL_MIPITX_CSI_LANE_NUM_2 ? E_HAL_MIPITX_CSI_LANE_NUM_2
                               : pstMhalCfg->enLaneNum == E_MHAL_MIPITX_CSI_LANE_NUM_3 ? E_HAL_MIPITX_CSI_LANE_NUM_3
                               : pstMhalCfg->enLaneNum == E_MHAL_MIPITX_CSI_LANE_NUM_4 ? E_HAL_MIPITX_CSI_LANE_NUM_4
                                                                                       : E_HAL_MIPITX_CSI_LANE_NUM_NONE;
    pstHalCfg->u8DCLKDelay = pstMhalCfg->u8DCLKDelay;
    pstHalCfg->u32Dclk     = pstMhalCfg->u32Dclk;

    pstHalCfg->eCh0 = pstMhalCfg->eCh0 == E_MHAL_MIPITX_CSI_CH_SWAP_0   ? E_HAL_MIPITX_CSI_CH_SWAP_0
                      : pstMhalCfg->eCh0 == E_MHAL_MIPITX_CSI_CH_SWAP_1 ? E_HAL_MIPITX_CSI_CH_SWAP_1
                      : pstMhalCfg->eCh0 == E_MHAL_MIPITX_CSI_CH_SWAP_2 ? E_HAL_MIPITX_CSI_CH_SWAP_2
                      : pstMhalCfg->eCh0 == E_MHAL_MIPITX_CSI_CH_SWAP_3 ? E_HAL_MIPITX_CSI_CH_SWAP_3
                                                                        : E_HAL_MIPITX_CSI_CH_SWAP_4;

    pstHalCfg->eCh1 = pstMhalCfg->eCh1 == E_MHAL_MIPITX_CSI_CH_SWAP_0   ? E_HAL_MIPITX_CSI_CH_SWAP_0
                      : pstMhalCfg->eCh1 == E_MHAL_MIPITX_CSI_CH_SWAP_1 ? E_HAL_MIPITX_CSI_CH_SWAP_1
                      : pstMhalCfg->eCh1 == E_MHAL_MIPITX_CSI_CH_SWAP_2 ? E_HAL_MIPITX_CSI_CH_SWAP_2
                      : pstMhalCfg->eCh1 == E_MHAL_MIPITX_CSI_CH_SWAP_3 ? E_HAL_MIPITX_CSI_CH_SWAP_3
                                                                        : E_HAL_MIPITX_CSI_CH_SWAP_4;

    pstHalCfg->eCh2 = pstMhalCfg->eCh2 == E_MHAL_MIPITX_CSI_CH_SWAP_0   ? E_HAL_MIPITX_CSI_CH_SWAP_0
                      : pstMhalCfg->eCh2 == E_MHAL_MIPITX_CSI_CH_SWAP_1 ? E_HAL_MIPITX_CSI_CH_SWAP_1
                      : pstMhalCfg->eCh2 == E_MHAL_MIPITX_CSI_CH_SWAP_2 ? E_HAL_MIPITX_CSI_CH_SWAP_2
                      : pstMhalCfg->eCh2 == E_MHAL_MIPITX_CSI_CH_SWAP_3 ? E_HAL_MIPITX_CSI_CH_SWAP_3
                                                                        : E_HAL_MIPITX_CSI_CH_SWAP_4;

    pstHalCfg->eCh3 = pstMhalCfg->eCh3 == E_MHAL_MIPITX_CSI_CH_SWAP_0   ? E_HAL_MIPITX_CSI_CH_SWAP_0
                      : pstMhalCfg->eCh3 == E_MHAL_MIPITX_CSI_CH_SWAP_1 ? E_HAL_MIPITX_CSI_CH_SWAP_1
                      : pstMhalCfg->eCh3 == E_MHAL_MIPITX_CSI_CH_SWAP_2 ? E_HAL_MIPITX_CSI_CH_SWAP_2
                      : pstMhalCfg->eCh3 == E_MHAL_MIPITX_CSI_CH_SWAP_3 ? E_HAL_MIPITX_CSI_CH_SWAP_3
                                                                        : E_HAL_MIPITX_CSI_CH_SWAP_4;

    pstHalCfg->eCh4 = pstMhalCfg->eCh4 == E_MHAL_MIPITX_CSI_CH_SWAP_0   ? E_HAL_MIPITX_CSI_CH_SWAP_0
                      : pstMhalCfg->eCh4 == E_MHAL_MIPITX_CSI_CH_SWAP_1 ? E_HAL_MIPITX_CSI_CH_SWAP_1
                      : pstMhalCfg->eCh4 == E_MHAL_MIPITX_CSI_CH_SWAP_2 ? E_HAL_MIPITX_CSI_CH_SWAP_2
                      : pstMhalCfg->eCh4 == E_MHAL_MIPITX_CSI_CH_SWAP_3 ? E_HAL_MIPITX_CSI_CH_SWAP_3
                                                                        : E_HAL_MIPITX_CSI_CH_SWAP_4;
}

void _DrvMipiTxCsiIfTransParamToMhal(MhalMipiTxCsiParamConfig_t *pstMhalCfg, HalMipiTxCsiParamConfig_t *pstHalCfg)
{
    pstMhalCfg->u32Width      = pstHalCfg->u32Width;
    pstMhalCfg->u32Height     = pstHalCfg->u32Height;
    pstMhalCfg->enOutDataType = (MhalMipiTxCsiDataType_e)pstHalCfg->enOutDataType;
    pstMhalCfg->enLaneNum     = pstHalCfg->enLaneNum == E_HAL_MIPITX_CSI_LANE_NUM_1   ? E_MHAL_MIPITX_CSI_LANE_NUM_1
                                : pstHalCfg->enLaneNum == E_HAL_MIPITX_CSI_LANE_NUM_2 ? E_MHAL_MIPITX_CSI_LANE_NUM_2
                                : pstHalCfg->enLaneNum == E_HAL_MIPITX_CSI_LANE_NUM_3 ? E_MHAL_MIPITX_CSI_LANE_NUM_3
                                : pstHalCfg->enLaneNum == E_HAL_MIPITX_CSI_LANE_NUM_4 ? E_MHAL_MIPITX_CSI_LANE_NUM_4
                                                                                      : E_MHAL_MIPITX_CSI_LANE_NUM_NONE;
    pstMhalCfg->u8DCLKDelay = pstHalCfg->u8DCLKDelay;
    pstMhalCfg->u32Dclk     = pstHalCfg->u32Dclk;

    pstMhalCfg->eCh0 = pstHalCfg->eCh0 == E_HAL_MIPITX_CSI_CH_SWAP_0   ? E_MHAL_MIPITX_CSI_CH_SWAP_0
                       : pstHalCfg->eCh0 == E_HAL_MIPITX_CSI_CH_SWAP_1 ? E_MHAL_MIPITX_CSI_CH_SWAP_1
                       : pstHalCfg->eCh0 == E_HAL_MIPITX_CSI_CH_SWAP_2 ? E_MHAL_MIPITX_CSI_CH_SWAP_2
                       : pstHalCfg->eCh0 == E_HAL_MIPITX_CSI_CH_SWAP_3 ? E_MHAL_MIPITX_CSI_CH_SWAP_3
                                                                       : E_MHAL_MIPITX_CSI_CH_SWAP_4;

    pstMhalCfg->eCh1 = pstHalCfg->eCh1 == E_HAL_MIPITX_CSI_CH_SWAP_0   ? E_MHAL_MIPITX_CSI_CH_SWAP_0
                       : pstHalCfg->eCh1 == E_HAL_MIPITX_CSI_CH_SWAP_1 ? E_MHAL_MIPITX_CSI_CH_SWAP_1
                       : pstHalCfg->eCh1 == E_HAL_MIPITX_CSI_CH_SWAP_2 ? E_MHAL_MIPITX_CSI_CH_SWAP_2
                       : pstHalCfg->eCh1 == E_HAL_MIPITX_CSI_CH_SWAP_3 ? E_MHAL_MIPITX_CSI_CH_SWAP_3
                                                                       : E_MHAL_MIPITX_CSI_CH_SWAP_4;

    pstMhalCfg->eCh2 = pstHalCfg->eCh2 == E_HAL_MIPITX_CSI_CH_SWAP_0   ? E_MHAL_MIPITX_CSI_CH_SWAP_0
                       : pstHalCfg->eCh2 == E_HAL_MIPITX_CSI_CH_SWAP_1 ? E_MHAL_MIPITX_CSI_CH_SWAP_1
                       : pstHalCfg->eCh2 == E_HAL_MIPITX_CSI_CH_SWAP_2 ? E_MHAL_MIPITX_CSI_CH_SWAP_2
                       : pstHalCfg->eCh2 == E_HAL_MIPITX_CSI_CH_SWAP_3 ? E_MHAL_MIPITX_CSI_CH_SWAP_3
                                                                       : E_MHAL_MIPITX_CSI_CH_SWAP_4;

    pstMhalCfg->eCh3 = pstHalCfg->eCh3 == E_HAL_MIPITX_CSI_CH_SWAP_0   ? E_MHAL_MIPITX_CSI_CH_SWAP_0
                       : pstHalCfg->eCh3 == E_HAL_MIPITX_CSI_CH_SWAP_1 ? E_MHAL_MIPITX_CSI_CH_SWAP_1
                       : pstHalCfg->eCh3 == E_HAL_MIPITX_CSI_CH_SWAP_2 ? E_MHAL_MIPITX_CSI_CH_SWAP_2
                       : pstHalCfg->eCh3 == E_HAL_MIPITX_CSI_CH_SWAP_3 ? E_MHAL_MIPITX_CSI_CH_SWAP_3
                                                                       : E_MHAL_MIPITX_CSI_CH_SWAP_4;

    pstMhalCfg->eCh4 = pstHalCfg->eCh4 == E_HAL_MIPITX_CSI_CH_SWAP_0   ? E_MHAL_MIPITX_CSI_CH_SWAP_0
                       : pstHalCfg->eCh4 == E_HAL_MIPITX_CSI_CH_SWAP_1 ? E_MHAL_MIPITX_CSI_CH_SWAP_1
                       : pstHalCfg->eCh4 == E_HAL_MIPITX_CSI_CH_SWAP_2 ? E_MHAL_MIPITX_CSI_CH_SWAP_2
                       : pstHalCfg->eCh4 == E_HAL_MIPITX_CSI_CH_SWAP_3 ? E_MHAL_MIPITX_CSI_CH_SWAP_3
                                                                       : E_MHAL_MIPITX_CSI_CH_SWAP_4;
}

void _DrvMipiTxCsiIfTransBufConfigToHal(MhalMipiTxCsiInputBufConfig_t *pstMhalCfg, HalMipiTxCsiInputBufConfig_t *pstHalCfg)
{
    pstHalCfg->bEn             = pstMhalCfg->bEn;
    pstHalCfg->u32TotalPixel   = pstMhalCfg->u32TotalPixel;
    pstHalCfg->u32PhyStartAddr = pstMhalCfg->u32PhyStartAddr;
    pstHalCfg->enOutDataType   = (HalMipiTxCsiDataType_e)pstMhalCfg->enOutDataType;
}

unsigned char _DrvMipiTxCsiIfExecuteQuery(void *pCtx, HalMipiTxCsiQueryConfig_t *pstQueryCfg)
{
    unsigned char bRet = TRUE;

    if (HalMipiTxCsiIfQuery(pCtx, pstQueryCfg))
    {
        if (pstQueryCfg->stOutCfg.enQueryRet == E_HAL_MIPITX_CSI_QUERY_RET_OK
            || pstQueryCfg->stOutCfg.enQueryRet == E_HAL_MIPITX_CSI_QUERY_RET_NONEED)
        {
            if (pstQueryCfg->stOutCfg.pSetFunc)
            {
                pstQueryCfg->stOutCfg.pSetFunc(pCtx, pstQueryCfg->stInCfg.pInCfg);
            }
        }
        else
        {
            bRet = FALSE;
            MIPITX_CSI_ERR("[MIPITX_CSI] %s %d, Query:%s, Ret:%s\n", __FUNCTION__, 183,
                           PARSING_HAL_QUERY_TYPE(pstQueryCfg->stInCfg.enQueryType),
                           PARSING_HAL_QUERY_RET(pstQueryCfg->stOutCfg.enQueryRet));
        }
    }
    else
    {
        bRet = FALSE;
        MIPITX_CSI_ERR("[MIPITX_CSI] %s %d, Query Fail\n", __FUNCTION__, 192);
    }

    return bRet;
}

void _DrvMipiTxCsiIrqEnableIrq(short unsigned int u16IRQ)
{
    short unsigned int u16EnableIrq = u16IRQ << 1;

    if (u16EnableIrq)
    {
        HalMipiTxCsiIrqSetMask(u16EnableIrq, FALSE);
        HalMipiTxCsiIrqSetClear(u16EnableIrq, FALSE);
    }
    else
    {
        MIPITX_CSI_ERR("[MIPITX_CSI_IRQ] %s %d, Enable IRQ Fail\n", __FUNCTION__, 208);
    }
}

void _DrvMipiTxCsiIrqDisableIrq(short unsigned int u16IRQ)
{
    short unsigned int u16DisableIrq = u16IRQ << 1;

    if (u16DisableIrq)
    {
        HalMipiTxCsiIrqSetMask(u16DisableIrq, TRUE);
        HalMipiTxCsiIrqSetClear(u16DisableIrq, TRUE);
        HalMipiTxCsiIrqSetClear(u16DisableIrq, FALSE);
    }
    else
    {
        MIPITX_CSI_ERR("[MIPITX_CSI_IRQ] %s %d, Disable IRQ Fail\n", __FUNCTION__, 224);
    }
}

unsigned char DrvMipiTxCsiIfCreateInstance(void **pCtx)
{
    DrvMipiTxCsiCtxConfig_t *pMipiTxCsiCtxCfg = NULL;
    unsigned char            bRet;

    DrvMipiTxCsiCtxInit();
    HalMipiTxCsiIfInit();

    if (DrvMipiTxCsiCtxAllocate(&pMipiTxCsiCtxCfg))
    {
        *pCtx = (void *)pMipiTxCsiCtxCfg;
        bRet  = TRUE;
    }
    else
    {
        *pCtx = NULL;
        bRet  = FALSE;
        MIPITX_CSI_ERR("[MIPITX_CSI] %s %d, CreateInstance Ctx Fail\n", __FUNCTION__, 249);
    }

    return bRet;
}

unsigned char DrvMipiTxCsiIfDestroyInstance(void *pCtx)
{
    unsigned char            bRet             = TRUE;
    DrvMipiTxCsiCtxConfig_t *pMipiTxCsiCtxCfg = (DrvMipiTxCsiCtxConfig_t *)pCtx;

    if (DrvMipiTxCsiCtxFree(pMipiTxCsiCtxCfg) == FALSE)
    {
        bRet = FALSE;
        MIPITX_CSI_ERR("[MIPITX_CSI] %s %d, DestroyInstance Fail\n", __FUNCTION__, 262);
    }

    if (DrvMipiTxCsiCtxIsAllFree())
    {
        DrvMipiTxCsiCtxDeInit();
        HalMipiTxCsiIfDeInit();
    }

    return bRet;
}

unsigned char DrvMipiTxCsiIfSetParamConfig(void *pCtx, MhalMipiTxCsiParamConfig_t *pParamCfg)
{
    unsigned char             bRet;
    HalMipiTxCsiQueryConfig_t stQueryCfg;
    HalMipiTxCsiParamConfig_t stHalParamCfg;

    memset(&stQueryCfg, 0, sizeof(HalMipiTxCsiQueryConfig_t));

    stQueryCfg.stInCfg.enQueryType = E_HAL_MIPITX_CSI_QUERY_PARAM;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalMipiTxCsiParamConfig_t);
    stQueryCfg.stInCfg.pInCfg      = &stHalParamCfg;

    _DrvMipiTxCsiIfTransParamToHal(pParamCfg, (HalMipiTxCsiParamConfig_t *)stQueryCfg.stInCfg.pInCfg);
    bRet = _DrvMipiTxCsiIfExecuteQuery(pCtx, &stQueryCfg);

    return bRet;
}

unsigned char DrvMipiTxCsiIfGetParamConfig(void *pCtx, MhalMipiTxCsiParamConfig_t *pParamCfg)
{
    unsigned char            bRet            = TRUE;
    DrvMipiTxCsiCtxConfig_t *pstMipiTxCsiCtx = (DrvMipiTxCsiCtxConfig_t *)pCtx;

    _DrvMipiTxCsiIfTransParamToMhal(pParamCfg, &pstMipiTxCsiCtx->pstHalCtx->stParamCfg);

    return bRet;
}

unsigned char DrvMipiTxCsiIfSetMipiTimingConfig(void *pCtx, MhalMipiTxCsiMipiTimingConfig_t *pstMipiTimingCfg)
{
    unsigned char                  bRet;
    HalMipiTxCsiQueryConfig_t      stQueryCfg;
    HalMipiTxCsiMipiTimingConfig_t stHalTimingCfg;

    memset(&stQueryCfg.stOutCfg, 0, sizeof(HalMipiTxCsiQueryOutConfig_t));

    stQueryCfg.stInCfg.enQueryType = E_HAL_MIPITX_CSI_QUERY_MIPI_TIMING_CFG;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalMipiTxCsiMipiTimingConfig_t);
    stQueryCfg.stInCfg.pInCfg      = &stHalTimingCfg;

    _DrvMipiTxCsiIfTransTimingConfigToHal(pstMipiTimingCfg, (HalMipiTxCsiMipiTimingConfig_t *)stQueryCfg.stInCfg.pInCfg);

    bRet = _DrvMipiTxCsiIfExecuteQuery(pCtx, &stQueryCfg);

    return bRet;
}

unsigned char DrvMipiTxCsiIfGetMipiTimingConfig(void *pCtx, MhalMipiTxCsiMipiTimingConfig_t *pstMipiTimingCfg)
{
    unsigned char            bRet            = TRUE;
    DrvMipiTxCsiCtxConfig_t *pstMipiTxCsiCtx = (DrvMipiTxCsiCtxConfig_t *)pCtx;

    _DrvMipiTxCsiIfTransTimingConfigToMHal(pstMipiTimingCfg, &pstMipiTxCsiCtx->pstHalCtx->stMipiTimingCfg);

    return bRet;
}

unsigned char DrvMipiTxCsiIfProcess(void *pCtx, MhalMipiTxCsiInputBufConfig_t *pBufCfg)
{
    unsigned char                bRet;
    HalMipiTxCsiQueryConfig_t    stQueryCfg;
    HalMipiTxCsiInputBufConfig_t stHalBufCfg;

    memset(&stQueryCfg.stOutCfg, 0, sizeof(HalMipiTxCsiQueryOutConfig_t));

    stQueryCfg.stInCfg.enQueryType = E_HAL_MIPITX_CSI_QUERY_PROCESS;
    stQueryCfg.stInCfg.u32CfgSize  = sizeof(HalMipiTxCsiInputBufConfig_t);
    stQueryCfg.stInCfg.pInCfg      = &stHalBufCfg;

    _DrvMipiTxCsiIfTransBufConfigToHal(pBufCfg, (HalMipiTxCsiInputBufConfig_t *)stQueryCfg.stInCfg.pInCfg);

    bRet = _DrvMipiTxCsiIfExecuteQuery(pCtx, &stQueryCfg);

    return bRet;
}

long long unsigned int DrvMipiTxCsiIfGetSystemTimeStamp(void)
{
    long long unsigned int u64TimeStamp;

    CamOsTimespec_t stRes;

    CamOsGetMonotonicTime(&stRes);
    u64TimeStamp = (long long unsigned int)stRes.nSec * 1000000 + stRes.nNanoSec / 1000;

    return u64TimeStamp;
}

unsigned char DrvMipiTxCsiIfGetIrqNum(unsigned int *pu32IrqNum)
{
    unsigned char bRet;

    if (pu32IrqNum)
    {
        *pu32IrqNum = DrvMipiTxCsiOsGetIrqID();
        bRet        = TRUE;
    }
    else
    {
        bRet = FALSE;
    }

    return bRet;
}

unsigned char DrvMipiTxCsiIfEnableIrq(unsigned char bEn)
{
    if (bEn)
    {
        _DrvMipiTxCsiIrqEnableIrq(E_MHAL_MIPITX_CSI_IRQ_FRAMEDONE);
    }
    else
    {
        _DrvMipiTxCsiIrqDisableIrq(E_MHAL_MIPITX_CSI_IRQ_FRAMEDONE);
    }

    return TRUE;
}

MHalMipiTxCsiIrqStatus_e DrvMipiTxCsiIfCheckIrq(void)
{
    MHalMipiTxCsiIrqStatus_e eMhalIrqStat;
    short unsigned int       u16IsrRet;
    long long unsigned int   u64Time;

    u64Time = DrvMipiTxCsiIfGetSystemTimeStamp();

    u16IsrRet = HalMipiTxCsiIrqIsr(u64Time);

    eMhalIrqStat = (u16IsrRet & E_MHAL_MIPITX_CSI_IRQ_FRAMEDONE) ? E_MHAL_MIPITX_CSI_IRQ_FRAMEDONE : E_MHAL_MIPITX_CSI_IRQ_NONE;

    return eMhalIrqStat;
}

unsigned char DrvMipiTxCsiIfSetDbgLevel(void *pDbgLevel)
{
    _gu32MipiTxCsiDbgLevel = *(unsigned int *)pDbgLevel;

    return TRUE;
}
