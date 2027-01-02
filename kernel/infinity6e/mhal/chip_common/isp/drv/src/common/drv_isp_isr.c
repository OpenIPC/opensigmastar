#include "cam_os_wrapper.h"
#include "../../../common/drv_ms_isp_general.h"
#include "../../../hal/infinity6e/pub/hal_isp.h"
#include "../../pub/drv_isp.h"
#include "../../inc/drv_isp_private.h"
#include "../../../isrcb/drv/pub/drv_isrcb.h"
#include "../../inc/isplog.h"
#include "../../../hal/infinity6e/pub/hal_interrupt_handler.h"

int DrvIsp_IrqRotProcFramePeriod(ISP_DRV_HANDLE handle);
int DrvIsp_ForceIpReset(ISP_DRV_HANDLE handle, u32 u32ResetFlag);
int DrvIsp_EnableIrq(ISP_DRV_HANDLE handle, IspIrqMode_e eMode, u32 u32Enable);
int DrvIsp_CheckIrq(ISP_DRV_HANDLE handle, IspIrqMode_e eMode, IspIrqStatus_e *eStatus);
unsigned int DrvIsp_GetIrqsCnt(unsigned int nId);
u32 DrvIsp_GetFrameDoneIrqsCnt(u32 nCh);
int DrvIspISR(void *pParam, IspIrqMode_e eMode, IspIrqStatus_e *eStatus);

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

int DrvIsp_CheckIrq(ISP_DRV_HANDLE handle, IspIrqMode_e eMode, IspIrqStatus_e *eStatus)
{
    DrvIspISR(handle, eMode, eStatus);
    return 0;
}

unsigned int DrvIsp_GetIrqsCnt(unsigned int nId)
{
    return HalIsp_GetIrqsCnt(nId);
}

u32 DrvIsp_GetFrameDoneIrqsCnt(u32 nCh)
{
    return ISP_GetIrqFrameDoneCount(nCh);
}

int DrvIspISR(void *pParam, IspIrqMode_e eMode, IspIrqStatus_e *eStatus)
{
    u32 uVar1;
    int iVar2;
    u32 uVar3;
    void *pvVar4;
    void *local_14[2];

    local_14[0] = NULL;
    pvVar4 = pParam;
    uVar1 = HalIspIsr(*(ISP_HAL_HANDLE *)pParam, (u32 *)local_14, eMode, eStatus);
    if ((((uVar1 & 0x1) != 0) && (iVar2 = IspDriverThreadWqAddInISR (*(DrvIspCallback *)((int)pParam + 0x14),*(void **)((int)pParam + 0x18), local_14[0]), iVar2 < 0)) && (uVar3 = IspLogGetEn(), (uVar3 & 0x2) != 0))
        CamOsPrintf("ISP_IRQ_WQ_FRAME_START add WQ error! fpCB=0x%x, pData=0x%x\n", *(u32 *)((int)pParam + 0x14),*(u32 *)((int)pParam + 0x18));
    if (((uVar1 & 0x2) != 0) && (iVar2 = IspDriverThreadWqAddInISR (*(DrvIspCallback *)((int)pParam + 0xc),*(void **)((int)pParam + 0x10), local_14[0]), iVar2 < 0))
    {
        uVar3 = IspLogGetEn();
        if (uVar3 & 0x2)
            CamOsPrintf("ISP_IRQ_WQ_FRAME_DONE add WQ error! fpCB=0x%x, pData=0x%x\n", *(u32 *)((int)pParam + 0xc),*(u32 *)((int)pParam + 0x10));
    }
    if (uVar1 & 0x4)
    {
        IspDriverThreadWqAddInISR (*(DrvIspCallback *)((int)pParam + 0x34),*(void **)((int)pParam + 0x38),local_14[0]);
        ISRCB_Proc(eISRCB_ID_ISP_WDMA0_DONE);
    }
    if (uVar1 & 0x8)
    {
        IspDriverThreadWqAddInISR (*(DrvIspCallback *)((int)pParam + 0x3c),*(void **)((int)pParam + 0x40),local_14[0]);
        ISRCB_Proc(eISRCB_ID_ISP_WDMA1_DONE);
    }
    if (uVar1 & 0x20)
        IspDriverThreadWqAddInISR (*(DrvIspCallback *)((int)pParam + 0x24),*(void **)((int)pParam + 0x28),local_14[0]);
    if (uVar1 & 0x40)
        IspDriverThreadWqAddInISR (*(DrvIspCallback *)((int)pParam + 0x1c),*(void **)((int)pParam + 0x20),local_14[0]);
    if (uVar1 & 0x80)
        IspDriverThreadWqAddInISR (*(DrvIspCallback *)((int)pParam + 0x2c),*(void **)((int)pParam + 0x30),local_14[0]);
    if (uVar1 & 0x100)
        ISRCB_Proc(eISRCB_ID_ISP_WDMA0_HIT_LINE_CNT);
    if (uVar1 & 0x200)
        ISRCB_Proc(eISRCB_ID_ISP_WDMA1_HIT_LINE_CNT);
    if (uVar1 & 0x400)
        ISRCB_Proc(eISRCB_ID_ISP_WDMA2_HIT_LINE_CNT);
    if (uVar1 & 0x800)
        ISRCB_Proc(eISRCB_ID_ISP_WDMA2_DONE);
    if (uVar1 & 0x1000)
        ISRCB_Proc(eISRCB_ID_ISP_WDMA3_DONE);
    if (uVar1 & 0x10000)
        ISRCB_Proc(eISRCB_ID_ISP_WDMA4_DONE);
    if (uVar1 & 0x20000)
        ISRCB_Proc(eISRCB_ID_ISP_WDMA5_DONE);
    if (uVar1 & 0x40000)
        ISRCB_Proc(eISRCB_ID_ISP_WDMA6_DONE);
    if (uVar1 & 0x80000)
        ISRCB_Proc(eISRCB_ID_ISP_WDMA7_DONE);
    if (uVar1 & 0x1000000)
        ISRCB_Proc(eISRCB_ID_ISP_P0_FIFO_FULL);
    if (uVar1 & 0x2000000)
        ISRCB_Proc(eISRCB_ID_ISP_P1_FIFO_FULL);
    if (uVar1 & 0x4000000)
        ISRCB_Proc(eISRCB_ID_ISP_P2_FIFO_FULL);
    if (uVar1 & 0x10000000)
        ISRCB_Proc(eISRCB_ID_ISP_AF_DONE);
    return 0;
}
