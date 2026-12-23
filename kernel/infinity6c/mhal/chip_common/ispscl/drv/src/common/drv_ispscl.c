#include "cam_os_wrapper.h"
#include "../../inc/ispscl_log.h"
#include "../../../common/drv_ispscl_general.h"
#include "../../pub/drv_ispscl.h"
#include "../../../hal/infinity6c/pub/hal_ispscl.h"
#include "../../inc/drv_ispscl_private.h"
#include "../../../hal/infinity6c/pub/hal_ispscl_interrupt.h"
#include "../../../ispscl_isrcb/drv/pub/drv_ispscl_isrcb.h"

#define ISPSCL_LOG_ERR  0x02
#define ISPSCL_LOG_FLOW 0x08

#define ISPSCL_LOG(lv, fmt, args...)    \
    do                                  \
    {                                   \
        if (IspSclLogGetEn() & (lv))    \
            CamOsPrintf(fmt, ##args);   \
    } while (0)

#define ISP_DEV_MAX 1

inline ISPSCL_DRV_HANDLE DrvIspScl_GetHnd(u32 nDevId);
int DrvIspScl_YuvPipe_Settle(u32 nDevId, ISPSCL_DRV_HANDLE pIspSclDrvHnd, int nInWidth, int nInHeight, unsigned char bEn);
int DrvIspScl_Yuv2B_SetRunningMode(u32 nDevId, ISPSCL_DRV_HANDLE pIspSclDrvHnd, IspSclDmaId_e eIspSclDmaId, IspSclRuningMode_e eRunningMode);
s32 DrvIspScl_Isr(u32 nDevId, ISPSCL_DRV_HANDLE pIspSclDrvHnd, u32 *pu32IspSclIsrParamWQ, ISPSCL_Int_Result_t *pstIspSclIntResultWQ);

static IspScl_Drv_Handle_t g_stIspSclDrvHandler[ISP_DEV_MAX];

ISPSCL_DRV_HANDLE DrvIspScl_Open(u32 nDevId)
{
    if (nDevId >= ISP_DEV_MAX)
    {
        ISPSCL_LOG(ISPSCL_LOG_ERR, "[%s] nDevId %d over ISP_DEV_MAX %d\n", __FUNCTION__, nDevId, ISP_DEV_MAX);
        return g_stIspSclDrvHandler;
    }

    memset(&g_stIspSclDrvHandler[nDevId], 0, sizeof(IspScl_Drv_Handle_t));

    if (HalIspSclInit(nDevId, &g_stIspSclDrvHandler[nDevId].pHalHnd) == 0)
        DrvIspScl_Init(nDevId);

    return &g_stIspSclDrvHandler[nDevId];
}

void DrvIspScl_Close(u32 nDevId, ISPSCL_DRV_HANDLE pIspSclDrvHnd)
{
    IspScl_Drv_Handle_t *pIspSclDrvHandle = pIspSclDrvHnd ? (IspScl_Drv_Handle_t *)pIspSclDrvHnd : &g_stIspSclDrvHandler[nDevId];

    HalIspSclDeinit(nDevId, pIspSclDrvHandle->pHalHnd);
    pIspSclDrvHandle->pHalHnd = NULL;
}

int DrvIspScl_Init(u32 nDevId)
{
    if (g_stIspSclDrvHandler[nDevId].pHalHnd == NULL)
        return -1;

    HalIspSclInitReg(g_stIspSclDrvHandler[nDevId].pHalHnd);
    HalIspSclEnableInt(g_stIspSclDrvHandler[nDevId].pHalHnd);

    return 0;
}

inline ISPSCL_DRV_HANDLE DrvIspScl_GetHnd(u32 nDevId)
{
    return &g_stIspSclDrvHandler[nDevId];
}

int DrvIspScl_YuvPipe_Settle(u32 nDevId, ISPSCL_DRV_HANDLE pIspSclDrvHnd, int nInWidth, int nInHeight, unsigned char bEn)
{
    IspScl_Drv_Handle_t *pIspSclDrvHandle = pIspSclDrvHnd ? (IspScl_Drv_Handle_t *)pIspSclDrvHnd : &g_stIspSclDrvHandler[nDevId];
    ISPSCL_HAL_HANDLE pIspSclHalHnd = pIspSclDrvHandle->pHalHnd;
    int nRet = 0;

    if (pIspSclHalHnd == NULL)
        return -1;

    ISPSCL_LOG(ISPSCL_LOG_FLOW, "[%s] W=%d, H=%d, En=%d\n", __FUNCTION__, nInWidth, nInHeight, bEn);

    if (bEn)
    {
        HalIspSclYuvPipeInterfaceClkEnable(pIspSclHalHnd, 1);
        HalIspSclYuvPipeInputImageResolution(pIspSclHalHnd, nInWidth, nInHeight);
        HalIspSclYuvPipeSetIspOutputLineCountInt(pIspSclHalHnd, nInHeight);
        HalIspSclYuvPipeIsp2SclEnable(pIspSclHalHnd, 1);
        HalIspSclYuvPipeIcpAsync(pIspSclHalHnd, 0);
    }
    else
    {
        HalIspSclYuvPipeIcpAsync(pIspSclHalHnd, 1);
        HalIspSclYuvPipeIsp2SclEnable(pIspSclHalHnd, 0);
        HalIspSclYuvPipeInterfaceClkEnable(pIspSclHalHnd, 0);
    }

    return nRet;
}
EXPORT_SYMBOL(DrvIspScl_YuvPipe_Settle);

int DrvIspScl_Yuv2B_SetRunningMode(u32 nDevId, ISPSCL_DRV_HANDLE pIspSclDrvHnd, IspSclDmaId_e eIspSclDmaId, IspSclRuningMode_e eRunningMode)
{
    return -2;
}
EXPORT_SYMBOL(DrvIspScl_Yuv2B_SetRunningMode);

s32 DrvIspScl_Isr(u32 nDevId, ISPSCL_DRV_HANDLE pIspSclDrvHnd, u32 *pu32IspSclIsrParamWQ, ISPSCL_Int_Result_t *pstIspSclIntResultWQ)
{
    IspScl_Drv_Handle_t *pIspSclDrvHandle = pIspSclDrvHnd ? (IspScl_Drv_Handle_t *)pIspSclDrvHnd : &g_stIspSclDrvHandler[nDevId];
    ISPSCL_HAL_HANDLE pIspSclHalHnd = pIspSclDrvHandle->pHalHnd;

    if (pIspSclHalHnd == NULL)
        return 0;

    return HalIspSclIsr(nDevId, pIspSclHalHnd, pu32IspSclIsrParamWQ, pstIspSclIntResultWQ);
}
EXPORT_SYMBOL(DrvIspScl_Isr);

int DrvIspScl_Isr_Entry(u32 nDevId)
{
    u32 u32IspSclIsrParamWQ = 0;
    ISPSCL_Int_Result_t stIspSclIntResultWQ = {0};

    DrvIspScl_Isr(nDevId, NULL, &u32IspSclIsrParamWQ, &stIspSclIntResultWQ);

    if (stIspSclIntResultWQ.u64IspSclIntResultWQ & (1ULL << 0))
        ISPSCL_ISRCB_Proc(nDevId, eISRCB_ID_ISPSCL_WDMA0_DONE);
    if (stIspSclIntResultWQ.u64IspSclIntResultWQ & (1ULL << 1))
        ISPSCL_ISRCB_Proc(nDevId, eISRCB_ID_ISPSCL_WDMA1_DONE);
    if (stIspSclIntResultWQ.u64IspSclIntResultWQ & (1ULL << 2))
        ISPSCL_ISRCB_Proc(nDevId, eISRCB_ID_ISPSCL_WDMA2_DONE);
    if (stIspSclIntResultWQ.u64IspSclIntResultWQ & (1ULL << 3))
        ISPSCL_ISRCB_Proc(nDevId, eISRCB_ID_ISPSCL_WDMA3_DONE);

    if (stIspSclIntResultWQ.u64IspSclIntResultWQ & (1ULL << 48))
        ISPSCL_ISRCB_Proc(nDevId, eISRCB_ID_ISPSCL_P0_FIFO_FULL);
    if (stIspSclIntResultWQ.u64IspSclIntResultWQ & (1ULL << 49))
        ISPSCL_ISRCB_Proc(nDevId, eISRCB_ID_ISPSCL_P1_FIFO_FULL);
    if (stIspSclIntResultWQ.u64IspSclIntResultWQ & (1ULL << 50))
        ISPSCL_ISRCB_Proc(nDevId, eISRCB_ID_ISPSCL_P2_FIFO_FULL);
    if (stIspSclIntResultWQ.u64IspSclIntResultWQ & (1ULL << 51))
        ISPSCL_ISRCB_Proc(nDevId, eISRCB_ID_ISPSCL_P3_FIFO_FULL);

    if (stIspSclIntResultWQ.u64IspSclIntResultWQ & (1ULL << 32))
        ISPSCL_ISRCB_Proc(nDevId, eISRCB_ID_ISPSCL_WDMA0_HIT_LINE_CNT);
    if (stIspSclIntResultWQ.u64IspSclIntResultWQ & (1ULL << 33))
        ISPSCL_ISRCB_Proc(nDevId, eISRCB_ID_ISPSCL_WDMA1_HIT_LINE_CNT);
    if (stIspSclIntResultWQ.u64IspSclIntResultWQ & (1ULL << 34))
        ISPSCL_ISRCB_Proc(nDevId, eISRCB_ID_ISPSCL_WDMA2_HIT_LINE_CNT);
    if (stIspSclIntResultWQ.u64IspSclIntResultWQ & (1ULL << 35))
        ISPSCL_ISRCB_Proc(nDevId, eISRCB_ID_ISPSCL_WDMA3_HIT_LINE_CNT);

    if (stIspSclIntResultWQ.u64IspSclIntResultWQ1 & (1ULL << 0))
        ISPSCL_ISRCB_Proc(nDevId, eISRCB_ID_ISPSCL_WDMA0_FRAME_START);
    if (stIspSclIntResultWQ.u64IspSclIntResultWQ1 & (1ULL << 1))
        ISPSCL_ISRCB_Proc(nDevId, eISRCB_ID_ISPSCL_WDMA1_FRAME_START);
    if (stIspSclIntResultWQ.u64IspSclIntResultWQ1 & (1ULL << 2))
        ISPSCL_ISRCB_Proc(nDevId, eISRCB_ID_ISPSCL_WDMA2_FRAME_START);
    if (stIspSclIntResultWQ.u64IspSclIntResultWQ1 & (1ULL << 3))
        ISPSCL_ISRCB_Proc(nDevId, eISRCB_ID_ISPSCL_WDMA3_FRAME_START);

    return 0;
}
