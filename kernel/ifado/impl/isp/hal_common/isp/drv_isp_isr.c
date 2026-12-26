#include "cam_os_wrapper.h"
#include "../../../common/hal_common/mhal_common.h"
#include "../drv_ms_isp_general.h"
#include "../ifado/hal_isp.h"
#include "../drv_isp.h"
#include "../drv_isp_private.h"
#include "../drv_isrcb.h"
#include "../isplog.h"
#include "../ifado/hal_interrupt_handler.h"
#include "../drv_isp_work_pool.h"

extern DRV_ISP_HANDLE g_pDrvIspHandle[];

#define ISP_IRQ_WQ_FRAME_START 0x00000001
#define ISP_IRQ_WQ_FRAME_DONE 0x00000002
#define ISP_IRQ_WQ_WDMA0_DONE 0x00000004
#define ISP_IRQ_WQ_WDMA1_DONE 0x00000008
#define ISP_IRQ_WQ_RDMA1_DONE 0x00000020
#define ISP_IRQ_WQ_OUT_DMA_DONE 0x00000040
#define ISP_IRQ_WQ_OUT_DMA_LINE_CNT0_HIT 0x00000080

#define ISP_RESET_TIMEOUT_MS 200

int DRV_ISP_ISR_ForceIpReset(u32 nDevId, DRV_ISP_HANDLE handle, u32 u32ResetFlag);
MS_S32 DRV_ISP_PROXY_IpReset(MS_U32 u32DevId, MS_U32 u32Flag);
int DRV_ISP_ISR_EnableIrq(u32 nDevId, DRV_ISP_HANDLE handle, IspIrqMode_e eMode, u32 u32Enable);
unsigned int DRV_ISP_ISR_GetIrqsCnt(u32 nDevId, unsigned int nId);
u32 DRV_ISP_ISR_GetFrameDoneIrqsCnt(u32 nDevId, u32 nCh);
int DRV_ISP_ISR_Isr(u32 nDevId, void *pParam, IspIrqMode_e eMode, IspIrqStatus_e *eStatus);

int DRV_ISP_ISR_ForceIpReset(u32 nDevId, DRV_ISP_HANDLE handle, u32 u32ResetFlag)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    HAL_ISP_HANDLE hal;
    u64 u64StartMs;
    u32 u32TimeOut = 0;

    if (isp == NULL || isp->hHalIspHnd == NULL || nDevId >= 1)
        return -1;
    hal = isp->hHalIspHnd;

    if (IspLogGetEn() & 0x1)
        CamOsPrintf("ISP Reset, flag = %d\n", u32ResetFlag);

    HalIspSetIrqResetIpFlag(nDevId, u32ResetFlag & 0x7FFF);
    HalIspSetIrqResetIpStatus(nDevId, 0);
    u64StartMs = CamOsGetTimeInMs();
    while (!HalIspGetIrqResetIpStatus(nDevId) && u32TimeOut < ISP_RESET_TIMEOUT_MS)
    {
        CamOsMsSleep(1);
        u32TimeOut = (u32)(CamOsGetTimeInMs() - u64StartMs);
    }

    if (IspLogGetEn() & 0x1)
        CamOsPrintf("[%s] TimeOut = %d, status = %d\n", __FUNCTION__, u32TimeOut, HalIspGetIrqResetIpStatus(nDevId));

    if (!HalIspGetIrqResetIpStatus(nDevId))
        HalIspIrqResetIpByFlag(nDevId, hal, HalIspGetIrqResetIpFlag(nDevId));

    return 0;
}

int DRV_ISP_ISR_EnableIrq(u32 nDevId, DRV_ISP_HANDLE handle, IspIrqMode_e eMode, u32 u32Enable)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    HAL_ISP_HANDLE hal;

    if (isp == NULL)
        return -1;

    hal = isp->hHalIspHnd;
    HalIspEnableIrqMapTable(hal, eMode, u32Enable);
    return 0;
}

unsigned int DRV_ISP_ISR_GetIrqsCnt(u32 nDevId, unsigned int nId)
{
    return HalIspGetIrqsCnt(nDevId, nId);
}

u32 DRV_ISP_ISR_GetFrameDoneIrqsCnt(u32 nDevId, u32 nCh)
{
    return HalIspGetIrqFrameDoneCount(nDevId, nCh);
}

int DRV_ISP_ISR_Isr(u32 nDevId, void *pParam, IspIrqMode_e eMode, IspIrqStatus_e *eStatus)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)pParam;
    HAL_ISP_HANDLE hal = isp->hHalIspHnd;
    u32 nIspIsrStatusWQ;
    long unsigned int u32IspIsrParamWQ = 0;

    nIspIsrStatusWQ = HalIspIsr(nDevId, hal, &u32IspIsrParamWQ, eMode, eStatus);

    if (nIspIsrStatusWQ & ISP_IRQ_WQ_FRAME_START)
    {
        if (DRV_ISP_WORK_ThreadWqAddInIsr(nDevId, isp->stDrvIspCb[E_ISP_CB_TYPE_FRAME_START].fpCB, isp->stDrvIspCb[E_ISP_CB_TYPE_FRAME_START].pData, (void *)u32IspIsrParamWQ) < 0
            && isp->stDrvIspCb[E_ISP_CB_TYPE_FRAME_START].fpCB && isp->stDrvIspCb[E_ISP_CB_TYPE_FRAME_START].pData)
        {
            if (IspLogGetEn() & 0x8)
                CamOsPrintf(KERN_WARNING "[%d]ISP_IRQ_WQ_FRAME_START add WQ error! fpCB=0x%x, pData=0x%x\n", nDevId, isp->stDrvIspCb[E_ISP_CB_TYPE_FRAME_START].fpCB, isp->stDrvIspCb[E_ISP_CB_TYPE_FRAME_START].pData);
        }
    }

    if (nIspIsrStatusWQ & ISP_IRQ_WQ_FRAME_DONE)
    {
        if (DRV_ISP_WORK_ThreadWqAddInIsr(nDevId, isp->stDrvIspCb[E_ISP_CB_TYPE_FRAME_DONE].fpCB, isp->stDrvIspCb[E_ISP_CB_TYPE_FRAME_DONE].pData, (void *)u32IspIsrParamWQ) < 0
            && isp->stDrvIspCb[E_ISP_CB_TYPE_FRAME_DONE].fpCB && isp->stDrvIspCb[E_ISP_CB_TYPE_FRAME_DONE].pData)
        {
            if (IspLogGetEn() & 0x8)
                CamOsPrintf(KERN_WARNING "[%d]ISP_IRQ_WQ_FRAME_DONE add WQ error! fpCB=0x%x, pData=0x%x\n", nDevId, isp->stDrvIspCb[E_ISP_CB_TYPE_FRAME_DONE].fpCB, isp->stDrvIspCb[E_ISP_CB_TYPE_FRAME_DONE].pData);
            if (IspLogGetEn() & 0x8)
                CamOsPrintf(KERN_WARNING "[%d]NumWorks=%d, WorkCounter=%d, FuncCounter=%d, TimeoutCnt=%d\n", nDevId, DRV_ISP_WORK_ThreadWqStatusNumWorks(nDevId), DRV_ISP_WORK_ThreadWqStatusWorkCounter(nDevId), DRV_ISP_WORK_ThreadWqStatusFuncCounter(nDevId), DRV_ISP_WORK_ThreadWqStatusTimeoutCounter(nDevId));
        }
    }

    if (nIspIsrStatusWQ & ISP_IRQ_WQ_WDMA0_DONE)
        DRV_ISP_WORK_ThreadWqAddInIsr(nDevId, isp->stDrvIspCb[E_ISP_CB_TYPE_ISP_WDMA0_DONE].fpCB, isp->stDrvIspCb[E_ISP_CB_TYPE_ISP_WDMA0_DONE].pData, (void *)u32IspIsrParamWQ);
    if (nIspIsrStatusWQ & ISP_IRQ_WQ_WDMA1_DONE)
        DRV_ISP_WORK_ThreadWqAddInIsr(nDevId, isp->stDrvIspCb[E_ISP_CB_TYPE_ISP_WDMA1_DONE].fpCB, isp->stDrvIspCb[E_ISP_CB_TYPE_ISP_WDMA1_DONE].pData, (void *)u32IspIsrParamWQ);
    if (nIspIsrStatusWQ & ISP_IRQ_WQ_RDMA1_DONE)
        DRV_ISP_WORK_ThreadWqAddInIsr(nDevId, isp->stDrvIspCb[E_ISP_CB_TYPE_ISP_RDMA1_DONE].fpCB, isp->stDrvIspCb[E_ISP_CB_TYPE_ISP_RDMA1_DONE].pData, (void *)u32IspIsrParamWQ);
    if (nIspIsrStatusWQ & ISP_IRQ_WQ_OUT_DMA_DONE)
        DRV_ISP_WORK_ThreadWqAddInIsr(nDevId, isp->stDrvIspCb[E_ISP_CB_TYPE_ISP_OUT_DMA_DONE].fpCB, isp->stDrvIspCb[E_ISP_CB_TYPE_ISP_OUT_DMA_DONE].pData, (void *)u32IspIsrParamWQ);
    if (nIspIsrStatusWQ & ISP_IRQ_WQ_OUT_DMA_LINE_CNT0_HIT)
        DRV_ISP_WORK_ThreadWqAddInIsr(nDevId, isp->stDrvIspCb[E_ISP_CB_TYPE_ISP_OUT_DMA_LINE_CNT0_HIT].fpCB, isp->stDrvIspCb[E_ISP_CB_TYPE_ISP_OUT_DMA_LINE_CNT0_HIT].pData, (void *)u32IspIsrParamWQ);

    return 0;
}

MS_S32 DRV_ISP_PROXY_IpReset(MS_U32 u32DevId, MS_U32 u32Flag)
{
    DRV_ISP_ISR_ForceIpReset(u32DevId, g_pDrvIspHandle[u32DevId], u32Flag);
    return 0;
}
