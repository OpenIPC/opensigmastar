#include "cam_os_wrapper.h"
#include "../../inc/ispscl_log.h"
#include "../../../common/drv_ispscl_general.h"
#include "../../pub/drv_ispscl.h"
#include "../../../hal/mercury6/pub/hal_ispscl.h"
#include "../../inc/drv_ispscl_private.h"
#include "../../../hal/mercury6/pub/hal_ispscl_interrupt.h"
#include "../../../../isp/isrcb/drv/pub/drv_isrcb.h"

static IspScl_Drv_Handle_t _s_tIspSclDrvHandler;

ISPSCL_DRV_HANDLE DrvIspScl_Open(void)
{
    ISPSCL_LOG(ISPSCL_LOG_FLOW, "[%s] Start >>>\n", __FUNCTION__);

    memset(&_s_tIspSclDrvHandler, 0, sizeof(IspScl_Drv_Handle_t));

    if (HalIspScl_Init(&_s_tIspSclDrvHandler.pHalHnd) == 0)
    {
        if (DrvIspScl_Init() == 0)
            ISPSCL_LOG(ISPSCL_LOG_FLOW, "[%s] Done <<<\n", __FUNCTION__);
    }

    return &_s_tIspSclDrvHandler;
}

void DrvIspScl_Close(ISPSCL_DRV_HANDLE pIspSclDrvHnd)
{
    IspScl_Drv_Handle_t *pIspSclDrvHandle = pIspSclDrvHnd ? (IspScl_Drv_Handle_t *)pIspSclDrvHnd : &_s_tIspSclDrvHandler;

    HalIspScl_Deinit(pIspSclDrvHandle->pHalHnd);
    pIspSclDrvHandle->pHalHnd = NULL;
}

int DrvIspScl_Init(void)
{
    if (_s_tIspSclDrvHandler.pHalHnd == NULL)
        return -1;

    HalIspScl_InitReg(_s_tIspSclDrvHandler.pHalHnd);

    HalIspScl_EnableInt(_s_tIspSclDrvHandler.pHalHnd);

    ISPSCL_LOG(ISPSCL_LOG_FLOW, "[%s] Done +++\n", __FUNCTION__);

    return 0;
}

inline ISPSCL_DRV_HANDLE DrvIspScl_GetHnd(void)
{
    return &_s_tIspSclDrvHandler;
}

int DrvIspScl_Yuv2B_Settle(ISPSCL_DRV_HANDLE pIspSclDrvHnd, IspSclDmaId_e eIspSclDmaId, ISPSCL_CONFIG_t *ptIspSclCfg, unsigned char bEn)
{
    IspScl_Drv_Handle_t *pIspSclDrvHandle = pIspSclDrvHnd ? (IspScl_Drv_Handle_t *)pIspSclDrvHnd : &_s_tIspSclDrvHandler;
    ISPSCL_HAL_HANDLE pIspSclHalHnd = pIspSclDrvHandle->pHalHnd;
    int nRet = 0;

    if (ptIspSclCfg == NULL || pIspSclHalHnd == NULL)
        return -1;

    ISPSCL_LOG(ISPSCL_LOG_FLOW, "[%s] Id=%d, En=%d, W=%d, H=%d, Bayer=%d\n", __FUNCTION__, eIspSclDmaId, bEn,
               ptIspSclCfg->nInWidth, ptIspSclCfg->nInHeight, ptIspSclCfg->eBayerId);
    ISPSCL_LOG(ISPSCL_LOG_FLOW, "InCropW=%d, InCropH=%d, OutW=%d, OutH=%d\n", ptIspSclCfg->tInCropWin.width,
               ptIspSclCfg->tInCropWin.height, ptIspSclCfg->nOutWidth, ptIspSclCfg->nOutHeight);

    if (eIspSclDmaId >= ISPSCL_DMA_PIPE0 && eIspSclDmaId <= ISPSCL_DMA_PIPE7)
    {
        if (bEn)
        {
            HalIspScl_Yuv2BayerEnable(pIspSclHalHnd, eIspSclDmaId, 1);
            HalIspScl_Yuv2BayerSetYuvSwap(pIspSclHalHnd, eIspSclDmaId, ptIspSclCfg->bYC_Swap, ptIspSclCfg->bUV_Swap);
            HalIspScl_Yuv2BayerSetBayerFmt(pIspSclHalHnd, eIspSclDmaId, ptIspSclCfg->eBayerId);
            HalIspScl_Yuv2BayerSetWidth(pIspSclHalHnd, eIspSclDmaId, ptIspSclCfg->nInWidth);
        }
        HalIspScl_Yuv2BayerEnable(pIspSclHalHnd, eIspSclDmaId, bEn ? 1 : 0);
    }
    else if (eIspSclDmaId >= ISPSCL_DMA_PIPE8 && eIspSclDmaId <= ISPSCL_DMA_PIPE15)
    {
        if (bEn)
        {
            HalIspScl_IspSclEnable(pIspSclHalHnd, eIspSclDmaId, 1);
            HalIspScl_IspSclSetYuvSwap(pIspSclHalHnd, eIspSclDmaId, ptIspSclCfg->bYC_Swap, ptIspSclCfg->bUV_Swap);
            HalIspScl_IspSclSetBayerFmt(pIspSclHalHnd, eIspSclDmaId, ptIspSclCfg->eBayerId);
            HalIspScl_IspSclSetInOutSize(pIspSclHalHnd, eIspSclDmaId, ptIspSclCfg->nInWidth, ptIspSclCfg->nInHeight,
                                         ptIspSclCfg->tInCropWin, ptIspSclCfg->nOutWidth, ptIspSclCfg->nOutHeight);
        }
        HalIspScl_IspSclEnable(pIspSclHalHnd, eIspSclDmaId, bEn ? 1 : 0);
    }
    else
    {
        nRet = -1;
    }

    return nRet;
}

int DrvIspScl_Yuv2B_Config(ISPSCL_DRV_HANDLE pIspSclDrvHnd, IspSclDmaId_e eIspSclDmaId, ISPSCL_CONFIG_t *ptIspSclCfg)
{
    IspScl_Drv_Handle_t *pIspSclDrvHandle = pIspSclDrvHnd ? (IspScl_Drv_Handle_t *)pIspSclDrvHnd : &_s_tIspSclDrvHandler;
    ISPSCL_HAL_HANDLE pIspSclHalHnd = pIspSclDrvHandle->pHalHnd;
    int nRet = 0;

    if (ptIspSclCfg == NULL || pIspSclHalHnd == NULL)
        return -1;

    ISPSCL_LOG(ISPSCL_LOG_FLOW, "[%s] Id=%d, W=%d, H=%d, Bayer=%d\n", __FUNCTION__, eIspSclDmaId,
               ptIspSclCfg->nInWidth, ptIspSclCfg->nInHeight, ptIspSclCfg->eBayerId);
    ISPSCL_LOG(ISPSCL_LOG_FLOW, "InCropW=%d, InCropH=%d, OutW=%d, OutH=%d\n", ptIspSclCfg->tInCropWin.width,
               ptIspSclCfg->tInCropWin.height, ptIspSclCfg->nOutWidth, ptIspSclCfg->nOutHeight);

    if (eIspSclDmaId >= ISPSCL_DMA_PIPE0 && eIspSclDmaId < ISPSCL_DMA_MAX)
        pIspSclDrvHandle->tIspSclDrvCfg[eIspSclDmaId] = *ptIspSclCfg;
    else
        nRet = -1;

    return nRet;
}

int DrvIspScl_Yuv2B_Enable(ISPSCL_DRV_HANDLE pIspSclDrvHnd, IspSclDmaId_e eIspSclDmaId, unsigned char bEn)
{
    IspScl_Drv_Handle_t *pIspSclDrvHandle = pIspSclDrvHnd ? (IspScl_Drv_Handle_t *)pIspSclDrvHnd : &_s_tIspSclDrvHandler;
    ISPSCL_HAL_HANDLE pIspSclHalHnd = pIspSclDrvHandle->pHalHnd;
    int nRet;

    if (pIspSclHalHnd == NULL)
        return -1;

    if (eIspSclDmaId < ISPSCL_DMA_PIPE0 || eIspSclDmaId >= ISPSCL_DMA_MAX)
        return -1;

    if (pIspSclDrvHandle->tIspSclDrvCfg[eIspSclDmaId].nInWidth == 0 || pIspSclDrvHandle->tIspSclDrvCfg[eIspSclDmaId].nInHeight == 0)
        return -1;

    nRet = DrvIspScl_Yuv2B_Settle(pIspSclDrvHandle, eIspSclDmaId, &pIspSclDrvHandle->tIspSclDrvCfg[eIspSclDmaId], bEn);

    return nRet;
}

int DrvIspScl_Yuv2B_H_DN(ISPSCL_DRV_HANDLE pIspSclDrvHnd, IspSclDmaId_e eIspSclDmaId, unsigned char bEn, unsigned char bSwap)
{
    IspScl_Drv_Handle_t *pIspSclDrvHandle = pIspSclDrvHnd ? (IspScl_Drv_Handle_t *)pIspSclDrvHnd : &_s_tIspSclDrvHandler;
    ISPSCL_HAL_HANDLE pIspSclHalHnd = pIspSclDrvHandle->pHalHnd;
    int nRet = 0;

    if (pIspSclHalHnd == NULL)
        return -1;

    if (bEn)
        ISPSCL_LOG(ISPSCL_LOG_FLOW, "[%s] Remind: InWidth must be a multiple of 4", __FUNCTION__);

    nRet |= HalIspScl_Yuv2Bayer_DownSampleSwapYC(pIspSclHalHnd, eIspSclDmaId, bSwap);
    nRet |= HalIspScl_Yuv2BayerDownSampleEnable(pIspSclHalHnd, eIspSclDmaId, bEn);

    return nRet;
}

int DrvIspScl_Yuv2B_H_DN_Status(ISPSCL_DRV_HANDLE pIspSclDrvHnd, IspSclDmaId_e eIspSclDmaId)
{
    IspScl_Drv_Handle_t *pIspSclDrvHandle = pIspSclDrvHnd ? (IspScl_Drv_Handle_t *)pIspSclDrvHnd : &_s_tIspSclDrvHandler;
    ISPSCL_HAL_HANDLE pIspSclHalHnd = pIspSclDrvHandle->pHalHnd;

    if (pIspSclHalHnd == NULL)
        return -1;

    return HalIspScl_Yuv2BayerDownSampleStatus(pIspSclHalHnd, eIspSclDmaId);
}

int DrvIspScl_Yuv2B_SetRunningMode(ISPSCL_DRV_HANDLE pIspSclDrvHnd, IspSclDmaId_e eIspSclDmaId, IspSclRuningMode_e eRunningMode)
{
    IspScl_Drv_Handle_t *pIspSclDrvHandle = pIspSclDrvHnd ? (IspScl_Drv_Handle_t *)pIspSclDrvHnd : &_s_tIspSclDrvHandler;
    ISPSCL_HAL_HANDLE pIspSclHalHnd = pIspSclDrvHandle->pHalHnd;
    int nRet;

    if (pIspSclHalHnd == NULL)
        return -1;

    if (eIspSclDmaId < ISPSCL_DMA_PIPE0 || eIspSclDmaId >= ISPSCL_DMA_MAX)
        return -1;

    nRet = HalIspScl_Yuv2BayerSetPipeGuardCycle(pIspSclHalHnd, eIspSclDmaId, pIspSclDrvHandle->tIspSclDrvCfg[eIspSclDmaId].nInWidth, eRunningMode);

    return nRet;
}

int DrvIspScl_YuvPipe_Settle(ISPSCL_DRV_HANDLE pIspSclDrvHnd, int nInWidth, int nInHeight, unsigned char bEn)
{
    IspScl_Drv_Handle_t *pIspSclDrvHandle = pIspSclDrvHnd ? (IspScl_Drv_Handle_t *)pIspSclDrvHnd : &_s_tIspSclDrvHandler;
    ISPSCL_HAL_HANDLE pIspSclHalHnd = pIspSclDrvHandle->pHalHnd;
    int nRet = 0;

    if (pIspSclHalHnd == NULL)
        return -1;

    ISPSCL_LOG(ISPSCL_LOG_FLOW, "[%s] W=%d, H=%d, En=%d\n", __FUNCTION__, nInWidth, nInHeight, bEn);

    if (bEn)
    {
        HalIspScl_YuvPipe_InterfaceClkEnable(pIspSclHalHnd, 1);
        HalIspScl_YuvPipe_InputImageResolution(pIspSclHalHnd, nInWidth, nInHeight);
        HalIspScl_YuvPipe_SetIspOutputLineCountInt(pIspSclHalHnd, nInHeight);
        HalIspScl_YuvPipe_Isp2SclEnable(pIspSclHalHnd, 1);
        HalIspScl_YuvPipe_ICPASync(pIspSclHalHnd, 0);
    }
    else
    {
        HalIspScl_YuvPipe_ICPASync(pIspSclHalHnd, 1);
        HalIspScl_YuvPipe_Isp2SclEnable(pIspSclHalHnd, 0);
        HalIspScl_YuvPipe_InterfaceClkEnable(pIspSclHalHnd, 0);
    }

    return nRet;
}

u32 DrvIspScl_Isr(ISPSCL_DRV_HANDLE pIspSclDrvHnd, u32 *pu32IspSclIsrParamWQ)
{
    IspScl_Drv_Handle_t *pIspSclDrvHandle = pIspSclDrvHnd ? (IspScl_Drv_Handle_t *)pIspSclDrvHnd : &_s_tIspSclDrvHandler;
    ISPSCL_HAL_HANDLE pIspSclHalHnd = pIspSclDrvHandle->pHalHnd;

    if (pIspSclHalHnd == NULL)
        return 0;

    return HalIspScl_Isr(pIspSclHalHnd, pu32IspSclIsrParamWQ);
}

int DrvIspScl_Isr_Entry(void)
{
    u32 nIspSclIsrStatusWQ;
    u32 u32IspSclIsrParamWQ = 0;

    nIspSclIsrStatusWQ = DrvIspScl_Isr(NULL, &u32IspSclIsrParamWQ);
    if (nIspSclIsrStatusWQ & (1 << ISPSCL_INT_WDMA0_DONE))
        ISRCB_Proc(eISRCB_ID_ISP_WDMA0_DONE);
    if (nIspSclIsrStatusWQ & (1 << ISPSCL_INT_WDMA1_DONE))
        ISRCB_Proc(eISRCB_ID_ISP_WDMA1_DONE);
    if (nIspSclIsrStatusWQ & (1 << ISPSCL_INT_WDMA2_DONE))
        ISRCB_Proc(eISRCB_ID_ISP_WDMA2_DONE);
    if (nIspSclIsrStatusWQ & (1 << ISPSCL_INT_WDMA3_DONE))
        ISRCB_Proc(eISRCB_ID_ISP_WDMA3_DONE);
    if (nIspSclIsrStatusWQ & (1 << ISPSCL_INT_WDMA4_DONE))
        ISRCB_Proc(eISRCB_ID_ISP_WDMA4_DONE);
    if (nIspSclIsrStatusWQ & (1 << ISPSCL_INT_WDMA5_DONE))
        ISRCB_Proc(eISRCB_ID_ISP_WDMA5_DONE);
    if (nIspSclIsrStatusWQ & (1 << ISPSCL_INT_WDMA6_DONE))
        ISRCB_Proc(eISRCB_ID_ISP_WDMA6_DONE);
    if (nIspSclIsrStatusWQ & (1 << ISPSCL_INT_WDMA7_DONE))
        ISRCB_Proc(eISRCB_ID_ISP_WDMA7_DONE);
    if (nIspSclIsrStatusWQ & (1 << ISPSCL_INT_WDMA8_DONE))
        ISRCB_Proc(eISRCB_ID_ISP_WDMA8_DONE);
    if (nIspSclIsrStatusWQ & (1 << ISPSCL_INT_WDMA9_DONE))
        ISRCB_Proc(eISRCB_ID_ISP_WDMA9_DONE);
    if (nIspSclIsrStatusWQ & (1 << ISPSCL_INT_WDMA10_DONE))
        ISRCB_Proc(eISRCB_ID_ISP_WDMA10_DONE);
    if (nIspSclIsrStatusWQ & (1 << ISPSCL_INT_WDMA11_DONE))
        ISRCB_Proc(eISRCB_ID_ISP_WDMA11_DONE);
    if (nIspSclIsrStatusWQ & (1 << ISPSCL_INT_WDMA12_DONE))
        ISRCB_Proc(eISRCB_ID_ISP_WDMA12_DONE);
    if (nIspSclIsrStatusWQ & (1 << ISPSCL_INT_WDMA13_DONE))
        ISRCB_Proc(eISRCB_ID_ISP_WDMA13_DONE);
    if (nIspSclIsrStatusWQ & (1 << ISPSCL_INT_WDMA14_DONE))
        ISRCB_Proc(eISRCB_ID_ISP_WDMA14_DONE);
    if (nIspSclIsrStatusWQ & (1 << ISPSCL_INT_WDMA15_DONE))
        ISRCB_Proc(eISRCB_ID_ISP_WDMA15_DONE);

    return 0;
}

EXPORT_SYMBOL(DrvIspScl_Yuv2B_Settle);
EXPORT_SYMBOL(DrvIspScl_Yuv2B_Config);
EXPORT_SYMBOL(DrvIspScl_Yuv2B_Enable);
EXPORT_SYMBOL(DrvIspScl_Yuv2B_H_DN);
EXPORT_SYMBOL(DrvIspScl_Yuv2B_H_DN_Status);
EXPORT_SYMBOL(DrvIspScl_Yuv2B_SetRunningMode);
EXPORT_SYMBOL(DrvIspScl_YuvPipe_Settle);
EXPORT_SYMBOL(DrvIspScl_Isr);
