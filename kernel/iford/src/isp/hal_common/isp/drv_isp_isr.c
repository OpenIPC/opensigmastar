#include "cam_os_wrapper.h"
#include "mhal_common.h"
#include "../drv_ms_isp_general.h"
#include "../iford/hal_isp.h"
#include "../drv_isp.h"
#include "../drv_isp_private.h"
#include "../drv_isrcb.h"
#include "../isplog.h"
#include "../iford/hal_interrupt_handler.h"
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
    u32 uVar1;
    u32 uVar2;
    int iVar3;
    u32 *pResetFlag;
    int v1;
    HAL_ISP_HANDLE hal;
    DrvIspHandle_t *isp = (void *)handle;

    hal = isp->hHalIspHnd;
    if (((isp == NULL) || (hal == (HAL_ISP_HANDLE)0x0)) || (nDevId != 0))
    {
        iVar3 = -1;
    }
    else
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1f) < 0)
            CamOsPrintf("ISP Reset, flag = %d\n",u32ResetFlag);
        HalIspSetIrqResetIpFlag(0,u32ResetFlag & 0x7fff);
        HalIspSetIrqResetIpStatus(0,0);
        v1 = 0;
        do
        {
            v1 = v1 + 1;
            uVar2 = HalIspGetIrqResetIpStatus(0);
            if (uVar2 != 0)
                break;
        } while (v1 != 1000000000);
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1f) < 0)
        {
            uVar2 = HalIspGetIrqResetIpStatus(0);
            CamOsPrintf("[%s] TimeOut = %d, status = %d\n","DRV_ISP_ISR_ForceIpReset",v1,uVar2);
        }
        iVar3 = 0;
        if (v1 == 1000000000)
        {
            pResetFlag = HalIspGetIrqResetIpFlag(0);
            HalIspIrqResetIpByFlag(0,hal,pResetFlag);
            iVar3 = 0;
        }
    }
    return iVar3;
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
    u32 uVar1;
    int iVar2;
    u32 uVar3;
    int iVar4;
    int iVar5;
    int iVar6;
    unsigned long u32IspIsrParamWQ;

    u32IspIsrParamWQ = 0;
    uVar1 = HalIspIsr(nDevId,*(HAL_ISP_HANDLE *)pParam,&u32IspIsrParamWQ,eMode,eStatus);
    if (((((int)(uVar1 << 0x1f) < 0) && (iVar2 = DRV_ISP_WORK_ThreadWqAddInIsr (nDevId,*(DrvIspCallback *)((int)pParam + 0x20), *(void **)((int)pParam + 0x24),(void *)u32IspIsrParamWQ), iVar2 < 0)) && (*(int *)((int)pParam + 0x20) != 0)) && ((*(int *)((int)pParam + 0x24) != 0 && (uVar3 = IspLogGetEn(), (int)(uVar3 << 0x1c) < 0))))
        CamOsPrintf("\0014[%d]ISP_IRQ_WQ_FRAME_START add WQ error! fpCB=0x%x, pData=0x%x\n",nDevId, *(u32 *)((int)pParam + 0x20),*(u32 *)((int)pParam + 0x24));
    if ((((int)(uVar1 << 0x1e) < 0) && (iVar2 = DRV_ISP_WORK_ThreadWqAddInIsr (nDevId,*(DrvIspCallback *)((int)pParam + 0x18), *(void **)((int)pParam + 0x1c),(void *)u32IspIsrParamWQ), iVar2 < 0)) && ((*(int *)((int)pParam + 0x18) != 0 && (*(int *)((int)pParam + 0x1c) != 0))))
    {
        uVar3 = IspLogGetEn();
        if ((int)(uVar3 << 0x1c) < 0)
            CamOsPrintf("\0014[%d]ISP_IRQ_WQ_FRAME_DONE add WQ error! fpCB=0x%x, pData=0x%x\n",nDevId, *(u32 *)((int)pParam + 0x18),*(u32 *)((int)pParam + 0x1c));
        uVar3 = IspLogGetEn();
        if ((int)(uVar3 << 0x1c) < 0)
        {
            iVar2 = DRV_ISP_WORK_ThreadWqStatusNumWorks(nDevId);
            iVar4 = DRV_ISP_WORK_ThreadWqStatusWorkCounter(nDevId);
            iVar5 = DRV_ISP_WORK_ThreadWqStatusFuncCounter(nDevId);
            iVar6 = DRV_ISP_WORK_ThreadWqStatusTimeoutCounter(nDevId);
            CamOsPrintf("\0014[%d]NumWorks=%d, WorkCounter=%d, FuncCounter=%d, TimeoutCnt=%d\n",nDevId, iVar2,iVar4,iVar5,iVar6);
        }
    }
    if ((int)(uVar1 << 0x1d) < 0)
        DRV_ISP_WORK_ThreadWqAddInIsr(nDevId,*(DrvIspCallback *)((int)pParam + 0x40),*(void **)((int)pParam + 0x44), (void *)u32IspIsrParamWQ);
    if ((int)(uVar1 << 0x1c) < 0)
        DRV_ISP_WORK_ThreadWqAddInIsr(nDevId,*(DrvIspCallback *)((int)pParam + 0x48),*(void **)((int)pParam + 0x4c), (void *)u32IspIsrParamWQ);
    if ((int)(uVar1 << 0x1a) < 0)
        DRV_ISP_WORK_ThreadWqAddInIsr(nDevId,*(DrvIspCallback *)((int)pParam + 0x30),*(void **)((int)pParam + 0x34), (void *)u32IspIsrParamWQ);
    if ((int)(uVar1 << 0x19) < 0)
        DRV_ISP_WORK_ThreadWqAddInIsr(nDevId,*(DrvIspCallback *)((int)pParam + 0x28),*(void **)((int)pParam + 0x2c), (void *)u32IspIsrParamWQ);
    if ((int)(uVar1 << 0x18) < 0)
        DRV_ISP_WORK_ThreadWqAddInIsr(nDevId,*(DrvIspCallback *)((int)pParam + 0x38),*(void **)((int)pParam + 0x3c), (void *)u32IspIsrParamWQ);
    if ((int)(uVar1 << 0x17) < 0)
        DRV_ISRCB_Proc(nDevId,eISRCB_ID_ISP_WDMA0_HIT_LINE_CNT);
    if ((int)(uVar1 << 0x16) < 0)
        DRV_ISRCB_Proc(nDevId,eISRCB_ID_ISP_WDMA1_HIT_LINE_CNT);
    if ((int)(uVar1 << 0x15) < 0)
        DRV_ISRCB_Proc(nDevId,eISRCB_ID_ISP_WDMA2_HIT_LINE_CNT);
    if ((int)(uVar1 << 0x12) < 0)
        DRV_ISRCB_Proc(nDevId,eISRCB_ID_ISP_WDMA3_HIT_LINE_CNT);
    if ((int)(uVar1 << 0xb) < 0)
        DRV_ISRCB_Proc(nDevId,eISRCB_ID_ISP_WDMA4_HIT_LINE_CNT);
    if ((int)(uVar1 << 10) < 0)
        DRV_ISRCB_Proc(nDevId,eISRCB_ID_ISP_WDMA5_HIT_LINE_CNT);
    if ((int)(uVar1 << 9) < 0)
        DRV_ISRCB_Proc(nDevId,eISRCB_ID_ISP_WDMA6_HIT_LINE_CNT);
    if ((int)(uVar1 << 8) < 0)
        DRV_ISRCB_Proc(nDevId,eISRCB_ID_ISP_WDMA7_HIT_LINE_CNT);
    if ((int)(uVar1 << 0x14) < 0)
        DRV_ISRCB_Proc(nDevId,eISRCB_ID_ISP_WDMA2_DONE);
    if ((int)(uVar1 << 0x13) < 0)
        DRV_ISRCB_Proc(nDevId,eISRCB_ID_ISP_WDMA3_DONE);
    if ((int)(uVar1 << 0xf) < 0)
        DRV_ISRCB_Proc(nDevId,eISRCB_ID_ISP_WDMA4_DONE);
    if ((int)(uVar1 << 0xe) < 0)
        DRV_ISRCB_Proc(nDevId,eISRCB_ID_ISP_WDMA5_DONE);
    if ((int)(uVar1 << 0xd) < 0)
        DRV_ISP_WORK_ThreadWqAddInIsr(nDevId,*(DrvIspCallback *)((int)pParam + 0x70),*(void **)((int)pParam + 0x74), (void *)u32IspIsrParamWQ);
    if ((int)(uVar1 << 0xc) < 0)
        DRV_ISRCB_Proc(nDevId,eISRCB_ID_ISP_WDMA7_DONE);
    if ((int)(uVar1 << 7) < 0)
        DRV_ISRCB_Proc(nDevId,eISRCB_ID_ISP_P0_FIFO_FULL);
    if ((int)(uVar1 << 6) < 0)
        DRV_ISRCB_Proc(nDevId,eISRCB_ID_ISP_P1_FIFO_FULL);
    if ((int)(uVar1 << 5) < 0)
        DRV_ISRCB_Proc(nDevId,eISRCB_ID_ISP_P2_FIFO_FULL);
    if ((int)(uVar1 << 4) < 0)
        DRV_ISRCB_Proc(nDevId,eISRCB_ID_ISP_P3_FIFO_FULL);
    if ((int)(uVar1 << 0x11) < 0)
        DRV_ISP_WORK_ThreadWqAddInIsr(nDevId,*(DrvIspCallback *)((int)pParam + 0x78),*(void **)((int)pParam + 0x7c), (void *)u32IspIsrParamWQ);
    return 0;
}

MS_S32 DRV_ISP_PROXY_IpReset(MS_U32 u32DevId, MS_U32 u32Flag)
{
    DRV_ISP_ISR_ForceIpReset(u32DevId, g_pDrvIspHandle[u32DevId], u32Flag);
    return 0;
}
