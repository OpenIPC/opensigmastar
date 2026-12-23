#include "cam_os_wrapper.h"
#include "../../../common/drv_ms_isp_general.h"
#include "../../../hal/infinity6c/pub/hal_isp.h"
#include "../../pub/drv_isp.h"
#include "../../inc/drv_isp_private.h"
#include "../../inc/isplog.h"
#include "../../../hal/infinity6c/pub/hal_interrupt_handler.h"

int DrvIspIrqRotProcFramePeriod(u32 nDevId, ISP_DRV_HANDLE handle);
int DrvIspForceIpReset(u32 nDevId, ISP_DRV_HANDLE handle, u32 u32ResetFlag);
int DrvIspEnableIrq(u32 nDevId, ISP_DRV_HANDLE handle, IspIrqMode_e eMode, u32 u32Enable);
int DrvIspCheckIrq(u32 nDevId, ISP_DRV_HANDLE handle, IspIrqMode_e eMode, IspIrqStatus_e *eStatus);
unsigned int DrvIspGetIrqsCnt(u32 nDevId, unsigned int nId);
u32 DrvIspGetFrameDoneIrqsCnt(u32 nDevId, u32 nCh);
int DrvIspISR(u32 nDevId, void *pParam, IspIrqMode_e eMode, IspIrqStatus_e *eStatus);

int IspDriverThreadWqAddInISR(u32 nDevId, DrvIspCallback fpCB, void *pData, void *pParam);
int IspDriverThreadWqStatusNumWorks(u32 nDevId);
int IspDriverThreadWqStatusWorkCounter(u32 nDevId);
int IspDriverThreadWqStatusFuncCounter(u32 nDevId);
int IspDriverThreadWqStatusTimeoutCounter(u32 nDevId);

#define ISP_IRQ_WQ_FRAME_START 0x00000001
#define ISP_IRQ_WQ_FRAME_DONE 0x00000002
#define ISP_IRQ_WQ_WDMA0_DONE 0x00000004
#define ISP_IRQ_WQ_WDMA1_DONE 0x00000008
#define ISP_IRQ_WQ_RDMA1_DONE 0x00000020
#define ISP_IRQ_WQ_OUT_DMA_DONE 0x00000040
#define ISP_IRQ_WQ_OUT_DMA_LINE_CNT0_HIT 0x00000080
#define ISP_IRQ_WQ_EXT0_WDMA_DONE 0x10000000
#define ISP_IRQ_WQ_EXT1_WDMA_DONE 0x20000000
#define ISP_IRQ_WQ_EXT2_WDMA_DONE 0x40000000
#define ISP_IRQ_WQ_HDROUT_WDMA_DONE 0x80000000

#define ISP_RESET_TIMEOUT 1000000000

int DrvIspIrqRotProcFramePeriod(u32 nDevId, ISP_DRV_HANDLE handle)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    HalIspIrqRotProcFramePeriod(nDevId, hal);
    return 0;
}
EXPORT_SYMBOL(DrvIspIrqRotProcFramePeriod);

int DrvIspForceIpReset(u32 nDevId, ISP_DRV_HANDLE handle, u32 u32ResetFlag)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal;
    u32 u32TimeOut = 0;

    if (isp == NULL || isp->hal == NULL || nDevId >= 1)
        return -1;
    hal = isp->hal;

    if (IspLogGetEn() & 0x1)
        CamOsPrintf("ISP Reset, flag = %d\n", u32ResetFlag);

    HalIspSetIrqResetIpFlag(nDevId, u32ResetFlag & 0x7FFF);
    HalIspSetIrqResetIpStatus(nDevId, 0);
    do
    {
        u32TimeOut++;
        if (HalIspGetIrqResetIpStatus(nDevId))
            break;
    } while (u32TimeOut != ISP_RESET_TIMEOUT);

    if (IspLogGetEn() & 0x1)
        CamOsPrintf("[%s] TimeOut = %d, status = %d\n", __FUNCTION__, u32TimeOut, HalIspGetIrqResetIpStatus(nDevId));

    if (u32TimeOut == ISP_RESET_TIMEOUT)
        HalIspIrqResetIpByFlag(nDevId, hal, HalIspGetIrqResetIpFlag(nDevId));

    return 0;
}

int DrvIspEnableIrq(u32 nDevId, ISP_DRV_HANDLE handle, IspIrqMode_e eMode, u32 u32Enable)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    ISP_HAL_HANDLE hal;

    if (isp == NULL)
        return -1;

    hal = isp->hal;
    HalIspEnableIrqMapTable(hal, eMode, u32Enable);
    return 0;
}
EXPORT_SYMBOL(DrvIspEnableIrq);

int DrvIspCheckIrq(u32 nDevId, ISP_DRV_HANDLE handle, IspIrqMode_e eMode, IspIrqStatus_e *eStatus)
{
    DrvIspISR(nDevId, handle, eMode, eStatus);
    return 0;
}
EXPORT_SYMBOL(DrvIspCheckIrq);

unsigned int DrvIspGetIrqsCnt(u32 nDevId, unsigned int nId)
{
    return HalIspGetIrqsCnt(nDevId, nId);
}
EXPORT_SYMBOL(DrvIspGetIrqsCnt);

u32 DrvIspGetFrameDoneIrqsCnt(u32 nDevId, u32 nCh)
{
    return HalIspGetIrqFrameDoneCount(nDevId, nCh);
}
EXPORT_SYMBOL(DrvIspGetFrameDoneIrqsCnt);

int DrvIspISR(u32 nDevId, void *pParam, IspIrqMode_e eMode, IspIrqStatus_e *eStatus)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)pParam;
    ISP_HAL_HANDLE hal = isp->hal;
    u32 nIspIsrStatusWQ;
    long unsigned int u32IspIsrParamWQ = 0;

    nIspIsrStatusWQ = HalIspIsr(nDevId, hal, &u32IspIsrParamWQ, eMode, eStatus);

    if (nIspIsrStatusWQ & ISP_IRQ_WQ_FRAME_START)
    {
        if (IspDriverThreadWqAddInISR(nDevId, isp->fpISRCB[E_ISP_CB_TYPE_FRAME_START].fpCB, isp->fpISRCB[E_ISP_CB_TYPE_FRAME_START].pData, (void *)u32IspIsrParamWQ) < 0
            && isp->fpISRCB[E_ISP_CB_TYPE_FRAME_START].fpCB && isp->fpISRCB[E_ISP_CB_TYPE_FRAME_START].pData)
        {
            if (IspLogGetEn() & 0x8)
                CamOsPrintf(KERN_WARNING "[%d]ISP_IRQ_WQ_FRAME_START add WQ error! fpCB=0x%x, pData=0x%x\n", nDevId, isp->fpISRCB[E_ISP_CB_TYPE_FRAME_START].fpCB, isp->fpISRCB[E_ISP_CB_TYPE_FRAME_START].pData);
        }
    }

    if (nIspIsrStatusWQ & ISP_IRQ_WQ_FRAME_DONE)
    {
        if (IspDriverThreadWqAddInISR(nDevId, isp->fpISRCB[E_ISP_CB_TYPE_FRAME_DONE].fpCB, isp->fpISRCB[E_ISP_CB_TYPE_FRAME_DONE].pData, (void *)u32IspIsrParamWQ) < 0
            && isp->fpISRCB[E_ISP_CB_TYPE_FRAME_DONE].fpCB && isp->fpISRCB[E_ISP_CB_TYPE_FRAME_DONE].pData)
        {
            if (IspLogGetEn() & 0x8)
                CamOsPrintf(KERN_WARNING "[%d]ISP_IRQ_WQ_FRAME_DONE add WQ error! fpCB=0x%x, pData=0x%x\n", nDevId, isp->fpISRCB[E_ISP_CB_TYPE_FRAME_DONE].fpCB, isp->fpISRCB[E_ISP_CB_TYPE_FRAME_DONE].pData);
            if (IspLogGetEn() & 0x8)
                CamOsPrintf(KERN_WARNING "[%d]NumWorks=%d, WorkCounter=%d, FuncCounter=%d, TimeoutCnt=%d\n", nDevId, IspDriverThreadWqStatusNumWorks(nDevId), IspDriverThreadWqStatusWorkCounter(nDevId), IspDriverThreadWqStatusFuncCounter(nDevId), IspDriverThreadWqStatusTimeoutCounter(nDevId));
        }
    }

    if (nIspIsrStatusWQ & ISP_IRQ_WQ_WDMA0_DONE)
        IspDriverThreadWqAddInISR(nDevId, isp->fpISRCB[E_ISP_CB_TYPE_ISP_WDMA0_DONE].fpCB, isp->fpISRCB[E_ISP_CB_TYPE_ISP_WDMA0_DONE].pData, (void *)u32IspIsrParamWQ);
    if (nIspIsrStatusWQ & ISP_IRQ_WQ_WDMA1_DONE)
        IspDriverThreadWqAddInISR(nDevId, isp->fpISRCB[E_ISP_CB_TYPE_ISP_WDMA1_DONE].fpCB, isp->fpISRCB[E_ISP_CB_TYPE_ISP_WDMA1_DONE].pData, (void *)u32IspIsrParamWQ);
    if (nIspIsrStatusWQ & ISP_IRQ_WQ_RDMA1_DONE)
        IspDriverThreadWqAddInISR(nDevId, isp->fpISRCB[E_ISP_CB_TYPE_ISP_RDMA1_DONE].fpCB, isp->fpISRCB[E_ISP_CB_TYPE_ISP_RDMA1_DONE].pData, (void *)u32IspIsrParamWQ);
    if (nIspIsrStatusWQ & ISP_IRQ_WQ_OUT_DMA_DONE)
        IspDriverThreadWqAddInISR(nDevId, isp->fpISRCB[E_ISP_CB_TYPE_ISP_OUT_DMA_DONE].fpCB, isp->fpISRCB[E_ISP_CB_TYPE_ISP_OUT_DMA_DONE].pData, (void *)u32IspIsrParamWQ);
    if (nIspIsrStatusWQ & ISP_IRQ_WQ_OUT_DMA_LINE_CNT0_HIT)
        IspDriverThreadWqAddInISR(nDevId, isp->fpISRCB[E_ISP_CB_TYPE_ISP_OUT_DMA_LINE_CNT0_HIT].fpCB, isp->fpISRCB[E_ISP_CB_TYPE_ISP_OUT_DMA_LINE_CNT0_HIT].pData, (void *)u32IspIsrParamWQ);

    if (nIspIsrStatusWQ & ISP_IRQ_WQ_EXT0_WDMA_DONE)
    {
        if (IspDriverThreadWqAddInISR(nDevId, isp->fpISRCB[E_ISP_CB_TYPE_ISP_EXT0_WDMA_DONE].fpCB, isp->fpISRCB[E_ISP_CB_TYPE_ISP_EXT0_WDMA_DONE].pData, (void *)u32IspIsrParamWQ) < 0
            && isp->fpISRCB[E_ISP_CB_TYPE_ISP_EXT0_WDMA_DONE].fpCB && isp->fpISRCB[E_ISP_CB_TYPE_ISP_EXT0_WDMA_DONE].pData)
        {
            if (IspLogGetEn() & 0x8)
                CamOsPrintf(KERN_WARNING "[%d][ISP_EXT0_WDMA_DONE] NumWorks=%d, WorkCnt=%d, FuncCnt=%d, TimeoutCnt=%d\n", nDevId, IspDriverThreadWqStatusNumWorks(nDevId), IspDriverThreadWqStatusWorkCounter(nDevId), IspDriverThreadWqStatusFuncCounter(nDevId), IspDriverThreadWqStatusTimeoutCounter(nDevId));
        }
    }

    if (nIspIsrStatusWQ & ISP_IRQ_WQ_EXT1_WDMA_DONE)
    {
        if (IspDriverThreadWqAddInISR(nDevId, isp->fpISRCB[E_ISP_CB_TYPE_ISP_EXT1_WDMA_DONE].fpCB, isp->fpISRCB[E_ISP_CB_TYPE_ISP_EXT1_WDMA_DONE].pData, (void *)u32IspIsrParamWQ) < 0
            && isp->fpISRCB[E_ISP_CB_TYPE_ISP_EXT1_WDMA_DONE].fpCB && isp->fpISRCB[E_ISP_CB_TYPE_ISP_EXT1_WDMA_DONE].pData)
        {
            if (IspLogGetEn() & 0x8)
                CamOsPrintf(KERN_WARNING "[%d][ISP_EXT1_WDMA_DONE] NumWorks=%d, WorkCnt=%d, FuncCnt=%d, TimeoutCnt=%d\n", nDevId, IspDriverThreadWqStatusNumWorks(nDevId), IspDriverThreadWqStatusWorkCounter(nDevId), IspDriverThreadWqStatusFuncCounter(nDevId), IspDriverThreadWqStatusTimeoutCounter(nDevId));
        }
    }

    if (nIspIsrStatusWQ & ISP_IRQ_WQ_EXT2_WDMA_DONE)
    {
        if (IspDriverThreadWqAddInISR(nDevId, isp->fpISRCB[E_ISP_CB_TYPE_ISP_EXT2_WDMA_DONE].fpCB, isp->fpISRCB[E_ISP_CB_TYPE_ISP_EXT2_WDMA_DONE].pData, (void *)u32IspIsrParamWQ) < 0
            && isp->fpISRCB[E_ISP_CB_TYPE_ISP_EXT2_WDMA_DONE].fpCB && isp->fpISRCB[E_ISP_CB_TYPE_ISP_EXT2_WDMA_DONE].pData)
        {
            if (IspLogGetEn() & 0x8)
                CamOsPrintf(KERN_WARNING "[%d][ISP_EXT2_WDMA_DONE]NumWorks=%d, WorkCnt=%d, FuncCnt=%d, TimeoutCnt=%d\n", nDevId, IspDriverThreadWqStatusNumWorks(nDevId), IspDriverThreadWqStatusWorkCounter(nDevId), IspDriverThreadWqStatusFuncCounter(nDevId), IspDriverThreadWqStatusTimeoutCounter(nDevId));
        }
    }

    if (nIspIsrStatusWQ & ISP_IRQ_WQ_HDROUT_WDMA_DONE)
    {
        if (IspDriverThreadWqAddInISR(nDevId, isp->fpISRCB[E_ISP_CB_TYPE_ISP_HDROUT_WDMA_DONE].fpCB, isp->fpISRCB[E_ISP_CB_TYPE_ISP_HDROUT_WDMA_DONE].pData, (void *)u32IspIsrParamWQ) < 0
            && isp->fpISRCB[E_ISP_CB_TYPE_ISP_HDROUT_WDMA_DONE].fpCB && isp->fpISRCB[E_ISP_CB_TYPE_ISP_HDROUT_WDMA_DONE].pData)
        {
            if (IspLogGetEn() & 0x8)
                CamOsPrintf(KERN_WARNING "[%d][ISP_HDROUT_WDMA_DONE] NumWorks=%d, WorkCnt=%d, FuncCnt=%d, TimeoutCnt=%d\n", nDevId, IspDriverThreadWqStatusNumWorks(nDevId), IspDriverThreadWqStatusWorkCounter(nDevId), IspDriverThreadWqStatusFuncCounter(nDevId), IspDriverThreadWqStatusTimeoutCounter(nDevId));
        }
    }

    return 0;
}
