#include "cam_os_wrapper.h"
#include "../../pub/mhal_vif_datatype.h"
#include "../../../hal/infinity6c/pub/vif_datatype.h"
#include "../../../../ispscl/ispscl_isrcb/drv/pub/drv_ispscl_isrcb.h"
#include "../../../hal/infinity6c/pub/hal_isp_vif.h"
#include "../../inc/vif_common.h"
#include "../../inc/drv_vif.h"
#include "../../inc/vif_log.h"
#include "../../pub/drv_isp_vif.h"
#include "../../../hal/infinity6c/pub/hal_vif.h"

void DrvVifFrameSavePtsValue(u32 u32Pipe);
u64 DrvVifFrameGetPtsValue(u32 u32Pipe);
s32 DrvVifFrameHandlerInit(void);
s32 DrvVifFrameStartHandler(u32 u32Pipe);
s32 DrvVifFrameGetValidCnt(u32 u32Pipe, u8 *u8ValidCnt);
s32 DrvVifFrameGetCurWriteAddr(u32 u32Pipe, u32 *u32CurrentWrite);
s32 DrvVifFrameGetDoneBase(u32 u32Pipe, u32 *u32DoneBase);
s32 DrvVifFrameGetFinishTime(u32 u32Pipe, u32 *u32FinishTime);
s32 DrvVifFrameGetWdmaInactive(u32 u32Pipe, u8 *u8WdmaInactive);
s32 DrvVifFrameHdrInsertCheck(u32 u32Pipe, u32 u32Height);
void DrvVifWdmaFrameStartCb(void *data, void *pDevId);
void DrvVifWdmaLineCntCb(void *data, void *pDevId);
void DrvVifWdmaPrintRingBuf(u32 u32Ch);
void DrvVifWdmaDoneCb(void *data, void *pDevId);

u64 g_au64SensorCnt[4];

u64 g_au64Pts[4];

void *g_pFuncGetPts;

void DrvVifFrameSavePtsValue(u32 u32Pipe)
{
    u64 u64Pts = 0;

    if (g_pFuncGetPts != NULL)
    {
        MHal_VIF_GetPts_fp cb = g_pFuncGetPts;

        cb(&u64Pts);
    }
    else
    {
        CamOsTimespec_t tTime;

        CamOsGetMonotonicTime(&tTime);
        u64Pts = (u64)tTime.nSec * 1000000 + tTime.nNanoSec / 1000;
    }

    if (u32Pipe < 4)
    {
        g_au64Pts[u32Pipe] = u64Pts;
    }
}

u64 DrvVifFrameGetPtsValue(u32 u32Pipe)
{
    return g_au64Pts[u32Pipe];
}

s32 DrvVifFrameHandlerInit(void)
{
    return 0;
}

s32 DrvVifFrameStartHandler(u32 u32Pipe)
{
    u32 nDevID;
    u32 nChnID;

    if (DrvVifGetFifoFullDrop(u32Pipe) && DrvVifGetWdmaResetDone(u32Pipe))
    {
        DrvVifSetFifoFullDrop(u32Pipe, 0);
    }

    DrvVifGetPhyChnByPipe(u32Pipe, &nChnID);
    HalVifChnID2DevId(nChnID, &nDevID);
    if (DrvVifGetWorkMode(nDevID) == E_MHAL_VIF_WORK_MODE_REALTIME)
    {
        g_au64SensorCnt[u32Pipe] = (g_au64SensorCnt[u32Pipe] + 1) & 0xFFFFFFFFFFFFULL;
        DrvVifSetMetaDataCnt(u32Pipe, g_au64SensorCnt[u32Pipe]);
    }

    return 0;
}

s32 DrvVifFrameGetValidCnt(u32 u32Pipe, u8 *u8ValidCnt)
{
    IspDmaInfo_u uWdmaInfo;

    DrvVifIspWdmaGetInfo(DrvVifIspGetHandle(), u32Pipe, 3, &uWdmaInfo);
    *u8ValidCnt = uWdmaInfo.valid_cnt;

    return 0;
}

s32 DrvVifFrameGetCurWriteAddr(u32 u32Pipe, u32 *u32CurrentWrite)
{
    IspDmaInfo_u uWdmaInfo;

    DrvVifIspWdmaGetInfo(DrvVifIspGetHandle(), u32Pipe, 9, &uWdmaInfo);
    *u32CurrentWrite = uWdmaInfo.q_addr;

    return 0;
}

s32 DrvVifFrameGetDoneBase(u32 u32Pipe, u32 *u32DoneBase)
{
    IspDmaInfo_u uWdmaInfo;

    DrvVifIspWdmaGetInfo(DrvVifIspGetHandle(), u32Pipe, 0, &uWdmaInfo);
    *u32DoneBase = uWdmaInfo.wdma_done_base;

    return 0;
}

s32 DrvVifFrameGetFinishTime(u32 u32Pipe, u32 *u32FinishTime)
{
    IspDmaInfo_u uWdmaInfo;

    DrvVifIspWdmaGetInfo(DrvVifIspGetHandle(), u32Pipe, 2, &uWdmaInfo);
    *u32FinishTime = uWdmaInfo.wdma_finish_time;

    return 0;
}

s32 DrvVifFrameGetWdmaInactive(u32 u32Pipe, u8 *u8WdmaInactive)
{
    IspDmaInfo_u uWdmaInfo;

    DrvVifIspWdmaGetInfo(DrvVifIspGetHandle(), u32Pipe, 7, &uWdmaInfo);
    *u8WdmaInactive = uWdmaInfo.a_skip;

    return 0;
}

s32 DrvVifFrameHdrInsertCheck(u32 u32Pipe, u32 u32Height)
{
    return 0;
}

void DrvVifWdmaFrameStartCb(void *data, void *pDevId)
{
    u32 u32Pipe = *(u8 *)data;
    u8 u8Event;
    u32 nVifChn;

    DrvVifFrameSavePtsValue(u32Pipe);
    DrvVifRunFrameEventCb(u32Pipe, 0, E_VIF_FRAME_EVENT_WDMA_FRAME_START_CB);
    DrvVifIspWdmaGetEvent(DrvVifIspGetHandle(), u32Pipe, &u8Event);

    if (u8Event & E_VIF_ISP_WDMA_EVENT_OVER_SIZE)
    {
        HalVifInfo_t pHalInfo;
        u32 u32ImaW, u32ImaH;

        DrvVifIspWdmaEventClr(DrvVifIspGetHandle(), u32Pipe, E_VIF_ISP_WDMA_EVENT_OVER_SIZE);
        DrvVifGetPhyChnByPipe(u32Pipe, &nVifChn);
        DrvVifGetInfo(nVifChn, &pHalInfo);
        DrvVifGetChnImageInfo(nVifChn, &u32ImaW, &u32ImaH);
        if (pHalInfo.nRecvTotalH - u32ImaH > 6)
        {
            DrvVifRunFrameEventCb(u32Pipe, 0, E_VIF_FRAME_EVENT_WDMA_INPUT_OVER_SIZE_CB);
        }
    }

    if (HalVifGetSwWdmaDoneStatus(u32Pipe))
    {
        HalVifClearSwWdmaDoneStatus(u32Pipe);
    }

    if (u8Event & E_VIF_ISP_WDMA_EVENT_DOUBLE_VSYNC)
    {
        DrvVifIspWdmaEventClr(DrvVifIspGetHandle(), u32Pipe, E_VIF_ISP_WDMA_EVENT_DOUBLE_VSYNC);
        DrvVifRunFrameEventCb(u32Pipe, 0, E_VIF_FRAME_EVENT_WDMA_DOUBLE_VSYNC_CB);
    }

    if (u8Event & (E_VIF_ISP_WDMA_EVENT_INITERROR_AXI | E_VIF_ISP_WDMA_EVENT_INITERROR_ENG))
    {
        ISPSCL_ISRCB_Proc(0, eISRCB_ID_ISPSCL_ONECH_FIFO0_FULL + u32Pipe);
        if (u8Event & E_VIF_ISP_WDMA_EVENT_INITERROR_AXI)
        {
            DrvVifIspWdmaEventClr(DrvVifIspGetHandle(), u32Pipe, E_VIF_ISP_WDMA_EVENT_INITERROR_AXI);
        }
        if (u8Event & E_VIF_ISP_WDMA_EVENT_INITERROR_ENG)
        {
            DrvVifIspWdmaEventClr(DrvVifIspGetHandle(), u32Pipe, E_VIF_ISP_WDMA_EVENT_INITERROR_ENG);
        }
    }
}

void DrvVifWdmaLineCntCb(void *data, void *pDevId)
{
}

void DrvVifWdmaPrintRingBuf(u32 u32Ch)
{
}
EXPORT_SYMBOL(DrvVifWdmaPrintRingBuf);

void DrvVifWdmaDoneCb(void *data, void *pDevId)
{
    u32 u32Pipe = *(u8 *)data;

    g_au64SensorCnt[u32Pipe] = (g_au64SensorCnt[u32Pipe] + 1) & 0xFFFFFFFFFFFFULL;
    DrvVifSetMetaDataCnt(u32Pipe, g_au64SensorCnt[u32Pipe]);
    DrvVifRunFrameEventCb(u32Pipe, 0, E_VIF_FRAME_EVENT_WDMA_DONE_CB);

    VIFPipeDbgGetEn(u32Pipe);
}
