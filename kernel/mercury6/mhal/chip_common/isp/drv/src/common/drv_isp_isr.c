#include "cam_os_wrapper.h"
#include "../../../common/drv_ms_isp_general.h"
#include "../../../hal/mercury6/pub/hal_isp.h"
#include "../../pub/drv_isp.h"
#include "../../inc/drv_isp_private.h"
#include "../../../isrcb/drv/pub/drv_isrcb.h"
#include "../../inc/isplog.h"
#include "../../../hal/mercury6/pub/hal_interrupt_handler.h"

int DrvIsp_IrqRotProcFramePeriod(ISP_DRV_HANDLE handle);
int DrvIsp_ForceIpReset(ISP_DRV_HANDLE handle, u32 u32ResetFlag);
int DrvIsp_EnableIrq(ISP_DRV_HANDLE handle, IspIrqMode_e eMode, u32 u32Enable);
int DrvIsp_CheckIrq(ISP_DRV_HANDLE handle, IspIrqMode_e eMode, IspIrqStatus_e *eStatus);
unsigned int DrvIsp_GetIrqsCnt(unsigned int nId);
u32 DrvIsp_GetFrameDoneIrqsCnt(u32 nCh);
int DrvIspISR(void *pParam);

extern u32 g_nIspResetIpFlag;

int IspDriverThreadWqAddInISR(DrvIspCallback fpCB, void *pData, void *pParam);
int IspDriverThreadWqStatusNumWorks(void);
int IspDriverThreadWqStatusWorkCounter(void);
int IspDriverThreadWqStatusFuncCounter(void);
int IspDriverThreadWqStatusTimeoutCounter(void);

int DrvIsp_IrqRotProcFramePeriod(ISP_DRV_HANDLE handle)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;

    ISP_IrqRotProcFramePeriod(hal);
    return 0;
}
EXPORT_SYMBOL(DrvIsp_IrqRotProcFramePeriod);

int DrvIsp_ForceIpReset(ISP_DRV_HANDLE handle, u32 u32ResetFlag)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal = isp->hal;
    u32 u32TimeOut = 0;

    if (isp == NULL || hal == NULL)
        return -1;

    if (IspLogGetEn() & 0x1)
        CamOsPrintf("ISP Reset, flag = %d\n", u32ResetFlag);

    g_nIspResetIpFlag = u32ResetFlag & 0x7FFF;
    ISP_SetIrqResetIpStatus(0);
    do
    {
        u32TimeOut++;
        if (ISP_GetIrqResetIpStatus())
            break;
    } while (u32TimeOut != 1000000000);

    if (IspLogGetEn() & 0x1)
        CamOsPrintf("[%s] TimeOut = %d, status = %d\n", __FUNCTION__, u32TimeOut, ISP_GetIrqResetIpStatus());

    if (u32TimeOut == 1000000000)
        ISP_IrqResetIpFlag(hal, &g_nIspResetIpFlag);

    return 0;
}

int DrvIsp_EnableIrq(ISP_DRV_HANDLE handle, IspIrqMode_e eMode, u32 u32Enable)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal;

    if (isp == NULL)
        return -1;

    hal = isp->hal;
    HalIspEnableIrqMapTable(hal, eMode, u32Enable);
    return 0;
}
EXPORT_SYMBOL(DrvIsp_EnableIrq);

int DrvIsp_CheckIrq(ISP_DRV_HANDLE handle, IspIrqMode_e eMode, IspIrqStatus_e *eStatus)
{
    drv_isp_handle *isp = (drv_isp_handle *)handle;
    ISP_HAL_HANDLE hal;
    int sRet;

    if (isp == NULL)
        return -1;

    hal = isp->hal;
    *eStatus = E_ISP_IRQ_NONE;
    sRet = HalIspCheckIrqMapTable(hal, eMode, eStatus);
    DrvIspISR(isp);
    return sRet;
}
EXPORT_SYMBOL(DrvIsp_CheckIrq);

unsigned int DrvIsp_GetIrqsCnt(unsigned int nId)
{
    return HalIsp_GetIrqsCnt(nId);
}
EXPORT_SYMBOL(DrvIsp_GetIrqsCnt);

u32 DrvIsp_GetFrameDoneIrqsCnt(u32 nCh)
{
    return ISP_GetIrqFrameDoneCount(nCh);
}
EXPORT_SYMBOL(DrvIsp_GetFrameDoneIrqsCnt);

int DrvIspISR(void *pParam)
{
    drv_isp_handle *isp = (drv_isp_handle *)pParam;
    ISP_HAL_HANDLE hal = isp->hal;
    u32 nIspIsrStatusWQ;
    u32 u32IspIsrParamWQ = 0;

    nIspIsrStatusWQ = HalIspIsr(hal, &u32IspIsrParamWQ);

    if (nIspIsrStatusWQ & ISP_IRQ_WQ_FRAME_START)
    {
        if (IspDriverThreadWqAddInISR(isp->fpISRCB[eISP_CB_TYPE_FRAME_START].fpCB, isp->fpISRCB[eISP_CB_TYPE_FRAME_START].pData, (void *)u32IspIsrParamWQ) < 0
            && isp->fpISRCB[eISP_CB_TYPE_FRAME_START].fpCB && isp->fpISRCB[eISP_CB_TYPE_FRAME_START].pData)
        {
            if (IspLogGetEn() & 0x2)
                CamOsPrintf("ISP_IRQ_WQ_FRAME_START add WQ error! fpCB=0x%x, pData=0x%x\n", isp->fpISRCB[eISP_CB_TYPE_FRAME_START].fpCB, isp->fpISRCB[eISP_CB_TYPE_FRAME_START].pData);
        }
    }

    if (nIspIsrStatusWQ & ISP_IRQ_WQ_FRAME_DONE)
    {
        if (IspDriverThreadWqAddInISR(isp->fpISRCB[eISP_CB_TYPE_FRAME_DONE].fpCB, isp->fpISRCB[eISP_CB_TYPE_FRAME_DONE].pData, (void *)u32IspIsrParamWQ) < 0
            && isp->fpISRCB[eISP_CB_TYPE_FRAME_DONE].fpCB && isp->fpISRCB[eISP_CB_TYPE_FRAME_DONE].pData)
        {
            if (IspLogGetEn() & 0x2)
                CamOsPrintf("ISP_IRQ_WQ_FRAME_DONE add WQ error! fpCB=0x%x, pData=0x%x\n", isp->fpISRCB[eISP_CB_TYPE_FRAME_DONE].fpCB, isp->fpISRCB[eISP_CB_TYPE_FRAME_DONE].pData);
            if (IspLogGetEn() & 0x2)
                CamOsPrintf("NumWorks=%d, WorkCounter=%d, FuncCounter=%d, TimeoutCnt=%d\n", IspDriverThreadWqStatusNumWorks(), IspDriverThreadWqStatusWorkCounter(), IspDriverThreadWqStatusFuncCounter(), IspDriverThreadWqStatusTimeoutCounter());
        }
    }

    if (nIspIsrStatusWQ & ISP_IRQ_WQ_WDMA0_DONE)
        IspDriverThreadWqAddInISR(isp->fpISRCB[eISP_CB_TYPE_ISP_WDMA0_DONE].fpCB, isp->fpISRCB[eISP_CB_TYPE_ISP_WDMA0_DONE].pData, (void *)u32IspIsrParamWQ);
    if (nIspIsrStatusWQ & ISP_IRQ_WQ_WDMA1_DONE)
        IspDriverThreadWqAddInISR(isp->fpISRCB[eISP_CB_TYPE_ISP_WDMA1_DONE].fpCB, isp->fpISRCB[eISP_CB_TYPE_ISP_WDMA1_DONE].pData, (void *)u32IspIsrParamWQ);
    if (nIspIsrStatusWQ & ISP_IRQ_WQ_RDMA1_DONE)
        IspDriverThreadWqAddInISR(isp->fpISRCB[eISP_CB_TYPE_ISP_RDMA1_DONE].fpCB, isp->fpISRCB[eISP_CB_TYPE_ISP_RDMA1_DONE].pData, (void *)u32IspIsrParamWQ);
    if (nIspIsrStatusWQ & ISP_IRQ_WQ_OUT_DMA_DONE)
        IspDriverThreadWqAddInISR(isp->fpISRCB[eISP_CB_TYPE_ISP_OUT_DMA_DONE].fpCB, isp->fpISRCB[eISP_CB_TYPE_ISP_OUT_DMA_DONE].pData, (void *)u32IspIsrParamWQ);
    if (nIspIsrStatusWQ & ISP_IRQ_WQ_OUT_DMA_LINE_CNT0_HIT)
        IspDriverThreadWqAddInISR(isp->fpISRCB[eISP_CB_TYPE_ISP_OUT_DMA_LINE_CNT0_HIT].fpCB, isp->fpISRCB[eISP_CB_TYPE_ISP_OUT_DMA_LINE_CNT0_HIT].pData, (void *)u32IspIsrParamWQ);

    if (nIspIsrStatusWQ & ISP_IRQ_WQ_WDMA0_HIT_LINE_CNT)
        ISRCB_Proc(eISRCB_ID_ISP_WDMA0_HIT_LINE_CNT);
    if (nIspIsrStatusWQ & ISP_IRQ_WQ_WDMA1_HIT_LINE_CNT)
        ISRCB_Proc(eISRCB_ID_ISP_WDMA1_HIT_LINE_CNT);
    if (nIspIsrStatusWQ & ISP_IRQ_WQ_WDMA2_HIT_LINE_CNT)
        ISRCB_Proc(eISRCB_ID_ISP_WDMA2_HIT_LINE_CNT);
    if (nIspIsrStatusWQ & ISP_IRQ_WQ_WDMA3_HIT_LINE_CNT)
        ISRCB_Proc(eISRCB_ID_ISP_WDMA3_HIT_LINE_CNT);
    if (nIspIsrStatusWQ & ISP_IRQ_WQ_WDMA4_HIT_LINE_CNT)
        ISRCB_Proc(eISRCB_ID_ISP_WDMA4_HIT_LINE_CNT);
    if (nIspIsrStatusWQ & ISP_IRQ_WQ_WDMA5_HIT_LINE_CNT)
        ISRCB_Proc(eISRCB_ID_ISP_WDMA5_HIT_LINE_CNT);
    if (nIspIsrStatusWQ & ISP_IRQ_WQ_WDMA6_HIT_LINE_CNT)
        ISRCB_Proc(eISRCB_ID_ISP_WDMA6_HIT_LINE_CNT);
    if (nIspIsrStatusWQ & ISP_IRQ_WQ_WDMA7_HIT_LINE_CNT)
        ISRCB_Proc(eISRCB_ID_ISP_WDMA7_HIT_LINE_CNT);
    if (nIspIsrStatusWQ & ISP_IRQ_WQ_WDMA2_DONE)
        ISRCB_Proc(eISRCB_ID_ISP_WDMA2_DONE);
    if (nIspIsrStatusWQ & ISP_IRQ_WQ_WDMA3_DONE)
        ISRCB_Proc(eISRCB_ID_ISP_WDMA3_DONE);
    if (nIspIsrStatusWQ & ISP_IRQ_WQ_WDMA4_DONE)
        ISRCB_Proc(eISRCB_ID_ISP_WDMA4_DONE);
    if (nIspIsrStatusWQ & ISP_IRQ_WQ_WDMA5_DONE)
        ISRCB_Proc(eISRCB_ID_ISP_WDMA5_DONE);
    if (nIspIsrStatusWQ & ISP_IRQ_WQ_WDMA6_DONE)
        ISRCB_Proc(eISRCB_ID_ISP_WDMA6_DONE);
    if (nIspIsrStatusWQ & ISP_IRQ_WQ_WDMA7_DONE)
        ISRCB_Proc(eISRCB_ID_ISP_WDMA7_DONE);
    if (nIspIsrStatusWQ & ISP_IRQ_WQ_P0_FIFO_FULL)
        ISRCB_Proc(eISRCB_ID_ISP_P0_FIFO_FULL);
    if (nIspIsrStatusWQ & ISP_IRQ_WQ_P1_FIFO_FULL)
        ISRCB_Proc(eISRCB_ID_ISP_P1_FIFO_FULL);
    if (nIspIsrStatusWQ & ISP_IRQ_WQ_P2_FIFO_FULL)
        ISRCB_Proc(eISRCB_ID_ISP_P2_FIFO_FULL);

    return 0;
}
