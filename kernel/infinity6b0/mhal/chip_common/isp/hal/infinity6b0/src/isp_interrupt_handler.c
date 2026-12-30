#include "../pub/iNfinity6b0_reg_isp_3dnr0.h"
#include "../pub/iNfinity6b0_reg_isp_3dnr2.h"
#include "../pub/iNfinity6b0_reg_isp_3dnr3.h"
#include "../pub/iNfinity6b0_reg_isp_3dnr4.h"
#include "../pub/iNfinity6b0_reg_isp_3dnr5.h"
#include "../pub/iNfinity6b0_reg_isp_af.h"
#include "../pub/iNfinity6b0_reg_isp_af1.h"
#include "../pub/iNfinity6b0_reg_isp_alsc.h"
#include "../pub/iNfinity6b0_reg_isp_bnr.h"
#include "../pub/iNfinity6b0_reg_isp_bpfc.h"
#include "../pub/iNfinity6b0_reg_isp_ci.h"
#include "../pub/iNfinity6b0_reg_isp_ct_spk.h"
#include "../pub/iNfinity6b0_reg_isp_decomp.h"
#include "../pub/iNfinity6b0_reg_isp_dma_fbc.h"
#include "../pub/iNfinity6b0_reg_isp_dma0.h"
#include "../pub/iNfinity6b0_reg_isp_dma1.h"
#include "../pub/iNfinity6b0_reg_isp_dpc.h"
#include "../pub/iNfinity6b0_reg_isp_gain0.h"
#include "../pub/iNfinity6b0_reg_isp_gain1.h"
#include "../pub/iNfinity6b0_reg_isp_gnr0.h"
#include "../pub/iNfinity6b0_reg_isp_gnr1.h"
#include "../pub/iNfinity6b0_reg_isp_hdr.h"
#include "../pub/iNfinity6b0_reg_isp_log.h"
#include "../pub/iNfinity6b0_reg_isp_lsc.h"
#include "../pub/iNfinity6b0_reg_isp_mload.h"
#include "../pub/iNfinity6b0_reg_isp_pxl0.h"
#include "../pub/iNfinity6b0_reg_isp_pxl1.h"
#include "../pub/iNfinity6b0_reg_isp_rgbir.h"
#include "../pub/iNfinity6b0_reg_isp_rot.h"
#include "../pub/iNfinity6b0_reg_isp_shp.h"
#include "../pub/iNfinity6b0_reg_isp_sta.h"
#include "../pub/iNfinity6b0_reg_isp_wdr0.h"
#include "../pub/iNfinity6b0_reg_isp_wdr1.h"
#include "../pub/iNfinity6b0_reg_isp_yee0.h"
#include "../pub/iNfinity6b0_reg_isp_yee1.h"
#include "../pub/iNfinity6b0_reg_isp_yee2.h"
#include "../pub/iNfinity6b0_reg_isp_yuv.h"
#include "../pub/iNfinity6b0_reg_isp0.h"
#include "cam_os_wrapper.h"
#include "../../../../common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../common/drv_ms_isp_general.h"
#include "../../../../common/hal_isp_cmdq_if.h"
#include "../pub/hal_isp.h"
#include "../inc/hal_isp_private.h"
#include "../pub/hal_interrupt_handler.h"
#include "../../../drv/inc/isplog.h"

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

void HalIspDisableInt(ISP_HAL_HANDLE hnd);
void HalIspEnableInt(ISP_HAL_HANDLE hnd);
void HalIspMaskIntAll(ISP_HAL_HANDLE hnd);
unsigned int HalIspGetIntStatus1(ISP_HAL_HANDLE hnd);
unsigned int HalIspGetIntStatus2(ISP_HAL_HANDLE hnd);
unsigned int HalIspGetIntStatus3(ISP_HAL_HANDLE hnd);
unsigned int HalIspGetIntStatus4(ISP_HAL_HANDLE hnd);
unsigned int HalIspGetIntStatus5(ISP_HAL_HANDLE hnd);
void HalIspMaskClear1(ISP_HAL_HANDLE hnd, unsigned int clear);
void HalIspMaskClear2(ISP_HAL_HANDLE hnd, unsigned int clear);
void HalIspMaskClear3(ISP_HAL_HANDLE hnd, unsigned int clear);
void HalIspMaskClear4(ISP_HAL_HANDLE hnd, unsigned int clear);
void HalIspMaskClear5(ISP_HAL_HANDLE hnd, unsigned int clear);
void HalIspMaskInt1(ISP_HAL_HANDLE hnd, unsigned int mask);
void HalIspMaskInt2(ISP_HAL_HANDLE hnd, unsigned int mask);
void HalIspMaskInt3(ISP_HAL_HANDLE hnd, unsigned int mask);
void HalIspMaskInt4(ISP_HAL_HANDLE hnd, unsigned int mask);
void HalIspMaskInt5(ISP_HAL_HANDLE hnd, unsigned int mask);
inline void HalIspClearInt(ISP_HAL_HANDLE hnd, volatile unsigned int *clear, ISP_INT_STATUS int_num);
void HalIspClearIntAll(ISP_HAL_HANDLE hnd);
void HalIspEnableIrq(ISP_HAL_HANDLE hnd, unsigned int u32GroupId, unsigned int mask, unsigned int u32Enable);
void HalIspCheckIrq(ISP_HAL_HANDLE hnd, unsigned int u32GroupId, unsigned int mask, unsigned int *pStatus);
void HalIspEnableIrqMapTable(ISP_HAL_HANDLE hnd, IspIrqMode_e eMode, unsigned int u32Enable);
int HalIspCheckIrqMapTable(ISP_HAL_HANDLE hnd, IspIrqMode_e eMode, IspIrqStatus_e *eStatus);
inline void HalIsp_SetSensorFrameCount(unsigned int nFrame);
unsigned int HalIsp_GetSensorFrameCount(void);
int ISP_IrqUpdateTimeStamp(unsigned int nIrqGroup, unsigned int nIrqId);
void ISP_IrqUpdateFrameIntervalInfo(unsigned int nIrqEndGroup, unsigned int nIrqEndId, unsigned int nIrqStartGroup, unsigned int nIrqStartId);
inline int ISP_IrqUpdateLineCnt(unsigned int nIrqGroup, unsigned int nIrqId, unsigned int u32LineCnt);
int ISP_IrqUpdateLineHitCnt(unsigned int nIrqGroup, unsigned int nIrqId, unsigned int u32LineCnt);
int ISP_IrqRotProcFramePeriod(ISP_HAL_HANDLE hnd);
void ISP_IrqClearCounter(void);
unsigned int ISP_GetIrqFrameDoneCount(unsigned int nCh);
inline void ISP_SetIrqResetIpStatus(unsigned int nStatus);
unsigned int ISP_GetIrqResetIpStatus(void);
int ISP_IrqResetIpFlag(ISP_HAL_HANDLE hal, unsigned int *pResetFlag);
unsigned int HalIspIsr(ISP_HAL_HANDLE hal, unsigned int *pu32IspIsrParamWQ);
int HalIsp_ShowInts(char *sBuf, unsigned int nStrLen);
unsigned int HalIsp_GetIrqsCnt(unsigned int nId);

int HalIsp_ExtWdmaGetBaseAddr(ISP_HAL_HANDLE hnd, unsigned int *u32AddrY, unsigned int *u32AddrC, unsigned int *u32AddrV);

static volatile unsigned int u4DefDisable[5] = {0x2A3D, 0xB2FF, 0xFF86, 0xF944, 0xFF24};

void HalIspDisableInt(ISP_HAL_HANDLE hnd)
{
    *(volatile u32 *)(*(int *)hnd + 0xa0) = *(volatile u32 *)(*(int *)hnd + 0xa0) | 0xffff;
    *(volatile u32 *)(*(int *)hnd + 0xb0) = *(volatile u32 *)(*(int *)hnd + 0xb0) | 0xffff;
    *(volatile u32 *)(*(int *)hnd + 0xc0) = ~(~(*(volatile u32 *)(*(int *)hnd + 0xc0) >> 0xb) << 0xb);
    *(volatile u32 *)(*(int *)hnd + 0xd0) = ~(~(*(volatile u32 *)(*(int *)hnd + 0xd0) >> 0xc) << 0xc);
    *(volatile u32 *)(*(int *)hnd + 0xe0) = ~(~(*(volatile u32 *)(*(int *)hnd + 0xe0) >> 9) << 9);
}

void HalIspEnableInt(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    handle->isp0_cfg->reg_c_irq_mask = u4DefDisable[0];
    handle->isp0_cfg->reg_c_irq_mask2 = u4DefDisable[1];
    handle->isp0_cfg->reg_c_irq_mask3 = u4DefDisable[2];
    handle->isp0_cfg->reg_c_irq_mask4 = u4DefDisable[3];
    handle->isp0_cfg->reg_c_irq_mask5 = u4DefDisable[4];
    handle->isp0_cfg->reg_c_irq_clr = ~u4DefDisable[0];
    handle->isp0_cfg->reg_c_irq_clr2 = ~u4DefDisable[1];
    handle->isp0_cfg->reg_c_irq_clr3 = ~u4DefDisable[2];
    handle->isp0_cfg->reg_c_irq_clr4 = ~u4DefDisable[3];
    handle->isp0_cfg->reg_c_irq_clr5 = ~u4DefDisable[4];
}

void HalIspMaskIntAll(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    handle->isp0_cfg->reg_c_irq_mask = 0xffff;
    handle->isp0_cfg->reg_c_irq_mask2 = 0xffff;
    handle->isp0_cfg->reg_c_irq_mask3 = 0x7ff;
    handle->isp0_cfg->reg_c_irq_mask4 = 0xfff;
    handle->isp0_cfg->reg_c_irq_mask5 = 0x1ff;
    handle->isp0_cfg->reg_c_irq_clr = ~u4DefDisable[0];
    handle->isp0_cfg->reg_c_irq_clr2 = ~u4DefDisable[1];
    handle->isp0_cfg->reg_c_irq_clr3 = ~u4DefDisable[2];
    handle->isp0_cfg->reg_c_irq_clr4 = ~u4DefDisable[3];
    handle->isp0_cfg->reg_c_irq_clr5 = ~u4DefDisable[4];
}

unsigned int HalIspGetIntStatus1(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    return handle->isp0_cfg->reg_irq_final_status & ~handle->isp0_cfg->reg_c_irq_mask;
}

unsigned int HalIspGetIntStatus2(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    return handle->isp0_cfg->reg_irq_final_status2 & ~handle->isp0_cfg->reg_c_irq_mask2;
}

unsigned int HalIspGetIntStatus3(ISP_HAL_HANDLE hnd)
{
    return *(volatile u32 *)(*(int *)hnd + 0xcc) & 0x7ff & ~(*(volatile u32 *)(*(int *)hnd + 0xc0) & 0x7ff);
}

unsigned int HalIspGetIntStatus4(ISP_HAL_HANDLE hnd)
{
    return *(volatile u32 *)(*(int *)hnd + 0xdc) & 0xfff & ~(*(volatile u32 *)(*(int *)hnd + 0xd0) & 0xfff);
}

unsigned int HalIspGetIntStatus5(ISP_HAL_HANDLE hnd)
{
    return *(volatile u32 *)(*(int *)hnd + 0xec) & 0x1ff & ~(*(volatile u32 *)(*(int *)hnd + 0xe0) & 0x1ff);
}

void HalIspMaskClear1(ISP_HAL_HANDLE hnd, unsigned int clear)
{
    int iVar1;

    iVar1 = *(int *)hnd;
    *(volatile u32 *)(iVar1 + 0xa8) = *(volatile u32 *)(iVar1 + 0xa8) & 0xffff0000 | (clear | *(volatile u32 *)(iVar1 + 0xa8)) & 0xffff;
}

void HalIspMaskClear2(ISP_HAL_HANDLE hnd, unsigned int clear)
{
    int iVar1;

    iVar1 = *(int *)hnd;
    *(volatile u32 *)(iVar1 + 0xb8) = *(volatile u32 *)(iVar1 + 0xb8) & 0xffff0000 | (clear | *(volatile u32 *)(iVar1 + 0xb8)) & 0xffff;
}

void HalIspMaskClear3(ISP_HAL_HANDLE hnd, unsigned int clear)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    handle->isp0_cfg->reg_c_irq_clr3 |= (u16)clear;
}

void HalIspMaskClear4(ISP_HAL_HANDLE hnd, unsigned int clear)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    handle->isp0_cfg->reg_c_irq_clr4 |= (u16)clear;
}

void HalIspMaskClear5(ISP_HAL_HANDLE hnd, unsigned int clear)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    handle->isp0_cfg->reg_c_irq_clr5 |= (u16)clear;
}

void HalIspMaskInt1(ISP_HAL_HANDLE hnd, unsigned int mask)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    handle->isp0_cfg->reg_c_irq_mask |= (u4DefDisable[0] | mask);
}

void HalIspMaskInt2(ISP_HAL_HANDLE hnd, unsigned int mask)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    handle->isp0_cfg->reg_c_irq_mask2 |= (u4DefDisable[1] | mask);
}

void HalIspMaskInt3(ISP_HAL_HANDLE hnd, unsigned int mask)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    handle->isp0_cfg->reg_c_irq_mask3 |= (u4DefDisable[2] | mask);
}

void HalIspMaskInt4(ISP_HAL_HANDLE hnd, unsigned int mask)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    handle->isp0_cfg->reg_c_irq_mask4 |= (u4DefDisable[3] | mask);
}

void HalIspMaskInt5(ISP_HAL_HANDLE hnd, unsigned int mask)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    handle->isp0_cfg->reg_c_irq_mask5 |= (u4DefDisable[4] | mask);
}

inline void HalIspClearInt(ISP_HAL_HANDLE hnd, volatile unsigned int *clear, ISP_INT_STATUS int_num)
{
    *clear |= (0x01 << int_num);
}

void HalIspClearIntAll(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    handle->isp0_cfg->reg_c_irq_mask = handle->isp0_cfg->reg_c_irq_clr;
    handle->isp0_cfg->reg_c_irq_clr = 0;
    handle->isp0_cfg->reg_c_irq_mask2 = handle->isp0_cfg->reg_c_irq_clr2;
    handle->isp0_cfg->reg_c_irq_clr2 = 0;
    handle->isp0_cfg->reg_c_irq_mask3 = handle->isp0_cfg->reg_c_irq_clr3;
    handle->isp0_cfg->reg_c_irq_clr3 = 0;
    handle->isp0_cfg->reg_c_irq_mask4 = handle->isp0_cfg->reg_c_irq_clr4;
    handle->isp0_cfg->reg_c_irq_clr4 = 0;
}

void HalIspEnableIrq(ISP_HAL_HANDLE hnd, unsigned int u32GroupId, unsigned int mask, unsigned int u32Enable)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    switch (u32GroupId)
    {
        case 0:
            if (u32Enable)
                handle->isp0_cfg->reg_c_irq_mask &= ~mask;
            else
                handle->isp0_cfg->reg_c_irq_mask |= mask;
            break;
        case 1:
            if (u32Enable)
                handle->isp0_cfg->reg_c_irq_mask2 &= ~mask;
            else
                handle->isp0_cfg->reg_c_irq_mask2 |= mask;
            break;
        case 2:
            if (u32Enable)
                handle->isp0_cfg->reg_c_irq_mask3 &= ~mask;
            else
                handle->isp0_cfg->reg_c_irq_mask3 |= mask;
            break;
        case 3:
            if (u32Enable)
                handle->isp0_cfg->reg_c_irq_mask4 &= ~mask;
            else
                handle->isp0_cfg->reg_c_irq_mask4 |= mask;
            break;
        case 4:
            if (u32Enable)
                handle->isp0_cfg->reg_c_irq_mask5 &= ~mask;
            else
                handle->isp0_cfg->reg_c_irq_mask5 |= mask;
            break;
    }
}

void HalIspCheckIrq(ISP_HAL_HANDLE hnd, unsigned int u32GroupId, unsigned int mask, unsigned int *pStatus)
{
    u32 uVar1;

    switch(u32GroupId)
    {
        case 0:
        uVar1 = HalIspGetIntStatus1(hnd);
        *pStatus = uVar1 & mask;
        HalIspMaskClear1(hnd,mask);
        return;
        case 1:
        uVar1 = HalIspGetIntStatus2(hnd);
        *pStatus = uVar1 & mask;
        HalIspMaskClear2(hnd,mask);
        return;
        case 2:
        uVar1 = HalIspGetIntStatus3(hnd);
        *pStatus = uVar1 & mask;
        HalIspMaskClear3(hnd,mask);
        return;
        case 3:
        uVar1 = HalIspGetIntStatus4(hnd);
        *pStatus = uVar1 & mask;
        HalIspMaskClear4(hnd,mask);
        return;
        case 4:
        uVar1 = HalIspGetIntStatus5(hnd);
        *pStatus = uVar1 & mask;
        HalIspMaskClear5(hnd,mask);
        return;
        default:
        *pStatus = 0;
        return;
    }
}

IspIsrStatis_t gIspInts;
static unsigned int nIspFrameDoneIntCnt[16];
static unsigned int nIspFrameDonePeriod[16];
static short unsigned int nIspFrameModeEn;
static short unsigned int nIspChMap;

static IspIsrMap_t tHalIspIrqMapTable[] =
{
    {E_ISP_IRQ_WDMA420, 0, 0x0400},
};

void HalIspEnableIrqMapTable(ISP_HAL_HANDLE hnd, IspIrqMode_e eMode, unsigned int u32Enable)
{
    if ((hnd != (ISP_HAL_HANDLE)0x0) && (eMode == E_ISP_IRQ_BUSY_FALLING))
    {
        HalIspEnableIrq(hnd,0,2,u32Enable);
        return;
    }
}

int HalIspCheckIrqMapTable(ISP_HAL_HANDLE hnd, IspIrqMode_e eMode, IspIrqStatus_e *eStatus)
{
    int iVar1;
    u32 local_14;
    IspIrqStatus_e *pIStack_10;

    local_14 = 0;
    if ((hnd == (ISP_HAL_HANDLE)0x0) || (*eStatus = E_ISP_IRQ_NONE, eMode != E_ISP_IRQ_BUSY_FALLING))
    {
        iVar1 = -1;
    }
    else
    {
        pIStack_10 = eStatus;
        HalIspCheckIrq(hnd,0,2,&local_14);
        if (local_14 == 0)
        {
            iVar1 = 0;
        }
        else
        {
            iVar1 = 0;
            *eStatus = E_ISP_IRQ_VSYNC;
        }
    }
    return iVar1;
}

static unsigned int gnSensorFrameCount;
inline void HalIsp_SetSensorFrameCount(unsigned int nFrame)
{
    gnSensorFrameCount = nFrame;
}

unsigned int HalIsp_GetSensorFrameCount(void)
{
    return gnSensorFrameCount;
}

ISP_IRQ_TIME_STAMP_T gtIspIrqTS[5];

int ISP_IrqUpdateTimeStamp(unsigned int nIrqGroup, unsigned int nIrqId)
{
    CamOsTimespec_t tRes;

    if (nIrqGroup < 5 && nIrqId < 0x10)
    {
        tRes.nSec = nIrqGroup;
        tRes.nNanoSec = nIrqId;
        CamOsGetTimeOfDay(&tRes);
        gtIspIrqTS[nIrqGroup].ts[nIrqId].nSec = tRes.nSec;
        gtIspIrqTS[nIrqGroup].ts[nIrqId].nNanoSec = tRes.nNanoSec;
        return 0;
    }
    return -1;
}

ISP_FRAME_INTERVAL_INFO_T gtIspFrameIntervalInfo[5][16];

void ISP_IrqUpdateFrameIntervalInfo(unsigned int nIrqEndGroup, unsigned int nIrqEndId, unsigned int nIrqStartGroup, unsigned int nIrqStartId)
{
    u32 dt;
    u32 u32TempBaseNanoSec;

    if (nIrqEndGroup >= 5 || nIrqEndId >= ISP_INT_MAX || nIrqStartGroup >= 5 || nIrqStartId >= ISP_INT_MAX)
        return;
    u32TempBaseNanoSec = (nIrqEndGroup == nIrqStartGroup && nIrqEndId == nIrqStartId) ? gtIspFrameIntervalInfo[nIrqEndGroup][nIrqEndId].u32PrevTickNanoSec : gtIspIrqTS[nIrqStartGroup].ts[nIrqStartId].nNanoSec;
    dt = (gtIspIrqTS[nIrqEndGroup].ts[nIrqEndId].nNanoSec > u32TempBaseNanoSec) ? gtIspIrqTS[nIrqEndGroup].ts[nIrqEndId].nNanoSec - u32TempBaseNanoSec : 1000000000 + gtIspIrqTS[nIrqEndGroup].ts[nIrqEndId].nNanoSec - u32TempBaseNanoSec;
    if (dt < 500000000)
        gtIspFrameIntervalInfo[nIrqEndGroup][nIrqEndId].u32FrameIntervalNanoSec = dt;
    if (gtIspIrqTS[nIrqEndGroup].ts[nIrqEndId].nNanoSec == 0)
        gtIspFrameIntervalInfo[nIrqEndGroup][nIrqEndId].u32FrameIntervalNanoSec = 0;
    gtIspFrameIntervalInfo[nIrqEndGroup][nIrqEndId].u32PrevTickNanoSec = gtIspIrqTS[nIrqEndGroup].ts[nIrqEndId].nNanoSec;
}

unsigned int gIspIrqLineCnt[5][16];
unsigned int gIspIrqLineCntStats[5][16][16];

inline int ISP_IrqUpdateLineCnt(unsigned int nIrqGroup, unsigned int nIrqId, unsigned int u32LineCnt)
{
    if (nIrqGroup < 5 && nIrqId < ISP_INT_MAX)
    {
        gIspIrqLineCnt[nIrqGroup][nIrqId] = u32LineCnt;
        return 0;
    }
    return -1;
}

int ISP_IrqUpdateLineHitCnt(unsigned int nIrqGroup, unsigned int nIrqId, unsigned int u32LineCnt)
{
    int iVar1;

    if (((nIrqGroup < 5) && (nIrqId < 0x10)) && (u32LineCnt < 0x10))
    {
        iVar1 = 0;
        gIspIrqLineCntStats[nIrqGroup][nIrqId][u32LineCnt] = gIspIrqLineCntStats[nIrqGroup][nIrqId][u32LineCnt] + 1;
    }
    else
    {
        iVar1 = -1;
    }
    return iVar1;
}

int ISP_IrqRotProcFramePeriod(ISP_HAL_HANDLE hnd)
{
    ISP_HAL_HANDLE hal = hnd;
    s32 s32Diff;
    u32 u32Time3DNR0, u32TimeRotFrame;
    MS_BOOL bUpdate = FALSE;

    u32Time3DNR0 = gtIspFrameIntervalInfo[2][0].u32FrameIntervalNanoSec / 1000;
    u32TimeRotFrame = gtIspFrameIntervalInfo[1][10].u32FrameIntervalNanoSec / 1000;
    if (u32Time3DNR0 != 0 && u32TimeRotFrame != 0)
    {
        s32Diff = u32Time3DNR0 - u32TimeRotFrame;
        if (s32Diff < 0)
        {
            bUpdate = TRUE;
        }
        else if (s32Diff > (u32Time3DNR0 >> 3))
            bUpdate = TRUE;
        if (bUpdate)
        {
            if (u32Time3DNR0 > 15000  &&  u32Time3DNR0 < 40000)
            {
                u32 u32NewFramePeriod;
                u16 u16InWidth = 0, u16InHeight = 0;
                u32NewFramePeriod = u32Time3DNR0 * 9 / 10;
                ISP_ROTGetInputImageResolution(hal, &u16InWidth, &u16InHeight);
                ISP_ROTSetFramePeriod(hal, u32NewFramePeriod, u16InWidth, u16InHeight);
                return 0;
            }
        }
        return 0;
    }
    return 0;
}

void ISP_IrqClearCounter(void)
{
    int iVar1;
    int iVar2;

    for (iVar2 = 0; iVar2 < 0x10; iVar2++)
    {
        iVar1 = 0;
        gIspInts.nIspIntCnt[iVar2] = 0;
        __memzero(gtIspFrameIntervalInfo[0] + iVar2,8);
    }
    do
    {
        iVar2 = iVar1 + 4;
        *(u32 *)((int)gIspInts.nIspInt2Cnt + iVar1) = 0;
        __memzero((void *)((int)&gtIspFrameIntervalInfo[1][0].u32FrameIntervalNanoSec + iVar1 * 2),8);
        iVar1 = iVar2;
    } while (iVar2 != 0x40);
    for (iVar2 = 0; iVar2 < 0x40; iVar2 += 4)
    {
        *(u32 *)((int)gIspInts.nIspInt3Cnt + iVar2) = 0;
        __memzero((void *)((int)&gtIspFrameIntervalInfo[2][0].u32FrameIntervalNanoSec + iVar2 * 2),8);
    }
    for (iVar2 = 0; iVar2 < 0x40; iVar2 += 4)
    {
        *(u32 *)((int)gIspInts.nIspInt4Cnt + iVar2) = 0;
        __memzero((void *)((int)&gtIspFrameIntervalInfo[3][0].u32FrameIntervalNanoSec + iVar2 * 2),8);
    }
    for (iVar2 = 0; iVar2 < 0x40; iVar2 += 4)
    {
        *(u32 *)((int)gIspInts.nIspInt5Cnt + iVar2) = 0;
        __memzero((void *)((int)&gtIspFrameIntervalInfo[4][0].u32FrameIntervalNanoSec + iVar2 * 2),8);
    }
    for (iVar2 = 0; iVar2 < 0x10; iVar2++)
        nIspFrameDoneIntCnt[iVar2] = 0;
}

unsigned int ISP_GetIrqFrameDoneCount(unsigned int nCh)
{
    return nIspFrameDoneIntCnt[nCh];
}

unsigned int g_nIspResetIpFlag;
static unsigned int g_nIsIrqResetedIp;

inline void ISP_SetIrqResetIpStatus(unsigned int nStatus)
{
    g_nIsIrqResetedIp = nStatus;
}

unsigned int ISP_GetIrqResetIpStatus(void)
{
    return g_nIsIrqResetedIp;
}

int ISP_IrqResetIpFlag(ISP_HAL_HANDLE hal, unsigned int *pResetFlag)
{
    if (hal == NULL)
        return -1;

    if (*pResetFlag)
    {
        ISP_IrqResetIp(hal, *pResetFlag & ~0x8000);

        if (*pResetFlag & 0x8000)
            *pResetFlag &= ~0x8000;
        else
            *pResetFlag = 0;

        ISP_SetIrqResetIpStatus(1);
    }

    return 0;
}

unsigned int HalIspIsr(ISP_HAL_HANDLE hal, unsigned int *pu32IspIsrParamWQ)
{
    u32 nIspIsrResultWQ = 0;
    volatile u32 u4Clear = 0, u4Clear2 = 0, u4Clear3 = 0, u4Clear4 = 0, u4Clear5 = 0;
    volatile u32 u4Status, u4Status2, u4Status3, u4Status4, u4Status5;
    u32 u4LineCnt;
    u16 u16Fifo0MaxCnt, u16ExtDmaLineCnt, u16DebugFence0, u16DebugFence1;
    volatile u32 u32RdmaInfo;
    u32 nCh;

    u4Status = HalIspGetIntStatus1(hal);
    u4Status2 = HalIspGetIntStatus2(hal);
    u4Status3 = HalIspGetIntStatus3(hal);
    u4Status4 = HalIspGetIntStatus4(hal);
    u4Status5 = HalIspGetIntStatus5(hal);
    u4LineCnt = ISP_GetDbgInputLineCnt(hal);
    u16Fifo0MaxCnt = ISP_GetFifoMaxValid(hal,ISP_DMA_PIPE0);
    u16ExtDmaLineCnt = HalIsp_ExtWdmaGetLineCnt(hal);
    u16DebugFence0 = ISP_GetDebugFenceID(hal,0);
    u16DebugFence1 = ISP_GetDebugFenceID(hal,1);
    nIspFrameModeEn = ISP_GetDebugFenceID(hal,6);
    nIspChMap = ISP_GetDebugFenceID(hal,7);
    if (u4Status & 0x1000)
    {
        u4Clear |= 0x1000;
        gIspInts.nIspIntCnt[0xc]++;
        ISP_IrqUpdateTimeStamp(0,0xc);
        ISP_IrqUpdateFrameIntervalInfo(0,0xc,0,0xc);
        gIspIrqLineCnt[0][0xc] = u4LineCnt;
        ISP_IrqUpdateLineHitCnt(0,0xc,u4LineCnt);
        gIspInts.nFrameCount++;
        gnSensorFrameCount = gIspInts.nFrameCount;
        if (IspLogGetEn() & 0x8)
        {
            CamOsPrintf("\nFS(%d)(%d)(%d)\n",u16Fifo0MaxCnt,u16DebugFence0,u16DebugFence1);
        }
        if (IspLogGetEn() & 0x4)
        {
            IspLogPrintTimeStamp("iFS\n");
        }
        nIspIsrResultWQ |= 1;
    }
    if (u4Status & 0x2000)
    {
        u4Clear |= 0x2000;
        gIspInts.nIspIntCnt[0xd]++;
    }
    if (u4Status & 0x1)
    {
        u4Clear |= 1;
        gIspInts.nIspIntCnt[0]++;
        ISP_IrqUpdateTimeStamp(0,0);
        ISP_IrqUpdateFrameIntervalInfo(0,0,0,0);
    }
    if (u4Status & 0x2)
    {
        u4Clear |= 2;
        gIspInts.nIspIntCnt[1]++;
    }
    if (u4Status & 0x4)
    {
        u4Clear |= 4;
        gIspInts.nIspIntCnt[2]++;
    }
    if (u4Status & 0x8)
    {
        u4Clear |= 8;
        gIspInts.nIspIntCnt[3]++;
    }
    if (u4Status & 0x10)
    {
        u4Clear |= 0x10;
        gIspInts.nIspIntCnt[4]++;
    }
    if (u4Status & 0x20)
    {
        u4Clear |= 0x20;
        gIspInts.nIspIntCnt[5]++;
    }
    if (u4Status & 0x200)
    {
        u4Clear |= 0x200;
        gIspInts.nIspIntCnt[9]++;
        ISP_IrqUpdateTimeStamp(0,9);
        ISP_IrqUpdateFrameIntervalInfo(0,9,0,0xc);
    }
    if (u4Status & 0x400)
    {
        u4Clear |= 0x400;
        gIspInts.nIspIntCnt[10]++;
        ISP_IrqUpdateTimeStamp(0,10);
        ISP_IrqUpdateFrameIntervalInfo(0,10,0,0xc);
        if (nIspFrameModeEn == 0)
        {
            ISP_IrqResetIpFlag(hal,&g_nIspResetIpFlag);
        }
        if (IspLogGetEn() & 0x8)
        {
            CamOsPrintf("IDLE(%d)(F0 %d)(F1 %d)\n\n",u16Fifo0MaxCnt,u16DebugFence0,u16DebugFence1);
        }
    }
    if (u4Status & 0x4000)
    {
        u4Clear |= 0x4000;
        gIspInts.nIspIntCnt[0xe]++;
    }
    if (u4Status & 0x8000)
    {
        u4Clear |= 0x8000;
        gIspInts.nIspIntCnt[0xf]++;
    }
    if (u4Status2 & 0x1)
    {
        u4Clear2 |= 1;
        gIspInts.nIspInt2Cnt[0]++;
    }
    if (u4Status2 & 0x2)
    {
        u4Clear2 |= 2;
        gIspInts.nIspInt2Cnt[1]++;
    }
    if (u4Status2 & 0x4)
    {
        u4Clear2 |= 4;
        gIspInts.nIspInt2Cnt[2]++;
    }
    if (u4Status2 & 0x8)
    {
        u4Clear2 |= 8;
        gIspInts.nIspInt2Cnt[3]++;
    }
    if (u4Status2 & 0x10)
    {
        u4Clear2 |= 0x10;
        gIspInts.nIspInt2Cnt[4]++;
    }
    if (u4Status2 & 0x20)
    {
        u4Clear2 |= 0x20;
        gIspInts.nIspInt2Cnt[5]++;
    }
    if (u4Status2 & 0x2000)
    {
        u4Clear2 |= 0x2000;
        gIspInts.nIspInt2Cnt[0xd]++;
    }
    if (u4Status2 & 0x4000)
    {
        nIspIsrResultWQ |= 2;
        u4Clear2 |= 0x4000;
        gIspInts.nIspInt2Cnt[0xe]++;
        ISP_IrqUpdateTimeStamp(1,0xe);
        ISP_IrqUpdateFrameIntervalInfo(1,0xe,0,0xc);
        u32RdmaInfo = ISP_GetRdmaFenceID(hal, ISP_DMA_PIPE0);
        nCh = ISP_GetRdmaFenceID(hal, ISP_DMA_PIPE1);
        u32RdmaInfo += (nCh & 0xf) << 16;
        u32RdmaInfo += (gtIspFrameIntervalInfo[1][0xe].u32FrameIntervalNanoSec / 100000) << 20;
        *pu32IspIsrParamWQ = u32RdmaInfo;
        if (nIspFrameModeEn)
        {
            nIspFrameDoneIntCnt[nCh]++;
            nIspFrameDonePeriod[nCh] = gtIspFrameIntervalInfo[1][0xe].u32FrameIntervalNanoSec / 1000;
        }
        if (IspLogGetEn() & 0x4)
        {
            IspLogPrintTimeStamp("iFE");
        }
    }
    if (u4Status4 & 0x2)
    {
        nIspIsrResultWQ |= 0x8000;
        u4Clear4 |= 2;
        gIspInts.nIspInt4Cnt[1]++;
        gIspIrqLineCnt[3][1] = u4LineCnt;
        ISP_IrqUpdateTimeStamp(3,1);
        ISP_IrqUpdateFrameIntervalInfo(3,1,0,0xc);
    }
    if (u4Status4 & 0x20)
    {
        u4Clear4 |= 0x20;
        gIspInts.nIspInt4Cnt[5]++;
        gIspIrqLineCnt[3][5] = u4LineCnt;
    }
    if (u4Status4 & 0x4)
    {
        u4Clear4 |= 4;
        gIspInts.nIspInt4Cnt[2]++;
        gIspIrqLineCnt[3][2] = u4LineCnt;
    }
    if (u4Status4 & 0x1)
    {
        u4Clear4 |= 1;
        gIspInts.nIspInt4Cnt[0]++;
    }
    if (u4Status4 & 0x8)
    {
        u4Clear4 |= 8;
        gIspInts.nIspInt4Cnt[3]++;
    }
    if (u4Status4 & 0x80)
    {
        u4Clear4 |= 0x80;
        gIspInts.nIspInt4Cnt[7]++;
    }
    if (u4Status4 & 0x400)
    {
        u4Clear4 |= 0x400;
        gIspInts.nIspInt4Cnt[10]++;
    }
    if (u4Status4 & 0x10)
    {
        u4Clear4 |= 0x10;
        gIspInts.nIspInt4Cnt[4]++;
    }
    if (u4Status5 & 0x2)
    {
        nIspIsrResultWQ |= 0x100;
        u4Clear5 |= 2;
        gIspInts.nIspInt5Cnt[1]++;
    }
    if (u4Status5 & 0x10)
    {
        nIspIsrResultWQ |= 0x200;
        u4Clear5 |= 0x10;
        gIspInts.nIspInt5Cnt[4]++;
    }
    if (u4Status5 & 0x80)
    {
        nIspIsrResultWQ |= 0x400;
        u4Clear5 |= 0x80;
        gIspInts.nIspInt5Cnt[7]++;
    }
    if (u4Status3 & 0x40)
    {
        nIspIsrResultWQ |= 0x80;
        u4Clear3 |= 0x40;
        gIspInts.nIspInt3Cnt[6]++;
    }
    if (u4Status3 & 0x20)
    {
        u4Clear3 |= 0x20;
        gIspInts.nIspInt3Cnt[5]++;
    }
    if (u4Status5 & 0x1)
    {
        u4Clear5 |= 1;
        gIspInts.nIspInt5Cnt[0]++;
        if ((nIspFrameModeEn != 0) && ((g_nIspResetIpFlag & 0x180) != 0))
        {
            ISP_IrqResetIpFlag(hal,&g_nIspResetIpFlag);
        }
        nIspIsrResultWQ |= 4;
    }
    if (u4Status5 & 0x8)
    {
        u4Clear5 |= 8;
        gIspInts.nIspInt5Cnt[3]++;
        if ((nIspFrameModeEn != 0) && ((g_nIspResetIpFlag & 0x280) != 0))
        {
            ISP_IrqResetIpFlag(hal,&g_nIspResetIpFlag);
        }
        nIspIsrResultWQ |= 8;
    }
    if (u4Status5 & 0x40)
    {
        u4Clear5 |= 0x40;
        gIspInts.nIspInt5Cnt[6]++;
        if ((nIspFrameModeEn != 0) && ((g_nIspResetIpFlag & 0x480) != 0))
        {
            ISP_IrqResetIpFlag(hal,&g_nIspResetIpFlag);
        }
        nIspIsrResultWQ |= 0x840;
    }
    if (u4Status3 & 0x100)
    {
        nIspIsrResultWQ |= 0x40;
        u4Clear3 |= 0x100;
        gIspInts.nIspInt3Cnt[8]++;
    }
    if (u4Status3 & 0x8)
    {
        u4Clear3 |= 8;
        gIspInts.nIspInt3Cnt[3]++;
    }
    if (u4Status3 & 0x10)
    {
        nIspIsrResultWQ |= 0x20;
        u4Clear3 |= 0x10;
        gIspInts.nIspInt3Cnt[4]++;
    }
    if (u4Status & 0x40)
    {
        u4Clear |= 0x40;
        if (nIspFrameModeEn == 0)
        {
            g_nIspResetIpFlag = 1;
        }
        else
        {
            g_nIspResetIpFlag = 0x100;
        }
        ISP_IrqResetIpFlag(hal,&g_nIspResetIpFlag);
        gIspInts.nIspIntCnt[6]++;
        if (nIspFrameModeEn != 0)
        {
            nIspIsrResultWQ |= 0x1000000;
        }
        if (IspLogGetEn() & 0x2)
        {
            CamOsPrintf("ISP P0 FIFO FULL(%d)(%d)\n",u4LineCnt,u16ExtDmaLineCnt);
        }
    }
    if (u4Status & 0x80)
    {
        u4Clear |= 0x80;
        if (nIspFrameModeEn == 0)
        {
            g_nIspResetIpFlag = 0x12;
        }
        else
        {
            g_nIspResetIpFlag = 0x200;
        }
        ISP_IrqResetIpFlag(hal,&g_nIspResetIpFlag);
        gIspInts.nIspIntCnt[7]++;
        if (nIspFrameModeEn != 0)
        {
            nIspIsrResultWQ |= 0x2000000;
        }
        if (IspLogGetEn() & 0x2)
        {
            CamOsPrintf("ISP P1 FIFO FULL\n");
        }
    }
    if (u4Status & 0x100)
    {
        u4Clear |= 0x100;
        if (nIspFrameModeEn != 0)
        {
            g_nIspResetIpFlag = 0x400;
            ISP_IrqResetIpFlag(hal,&g_nIspResetIpFlag);
            nIspIsrResultWQ |= 0x4000000;
        }
        gIspInts.nIspIntCnt[8]++;
        if (IspLogGetEn() & 0x8)
        {
            CamOsPrintf("ISP P2 FIFO FULL\n");
        }
    }
    if (u4Status2 & 0x40)
    {
        u4Clear2 |= 0x40;
        gIspInts.nIspInt2Cnt[6]++;
    }
    if (u4Status2 & 0x80)
    {
        u4Clear2 |= 0x80;
        gIspInts.nIspInt2Cnt[7]++;
    }
    if (u4Status2 & 0x100)
    {
        u4Clear2 |= 0x100;
        gIspInts.nIspInt2Cnt[8]++;
    }
    if (u4Status3 & 0x2)
    {
        u4Clear3 |= 2;
        gIspInts.nIspInt3Cnt[1]++;
    }
    if (u4Status3 & 0x4)
    {
        u4Clear3 |= 4;
        gIspInts.nIspInt3Cnt[2]++;
    }
    if (u4Status3 & 0x1)
    {
        u4Clear3 |= 1;
        gIspInts.nIspInt3Cnt[0]++;
        ISP_IrqUpdateTimeStamp(2,0);
        ISP_IrqUpdateFrameIntervalInfo(2,0,0,0xc);
    }
    if (u4Status2 & 0x400)
    {
        u4Clear2 |= 0x400;
        gIspInts.nIspInt2Cnt[10]++;
        ISP_IrqUpdateTimeStamp(1,10);
        ISP_IrqUpdateFrameIntervalInfo(1,10,0,0xc);
    }
    if (u4Status2 & 0x800)
    {
        u4Clear2 |= 0x800;
        gIspInts.nIspInt2Cnt[0xb]++;
        if (IspLogGetEn() & 0x2)
        {
            CamOsPrintf("ISP ROT ERROR(%d)\n",ISP_ROTGetOutputLineCnt(hal));
        }
        g_nIspResetIpFlag = 1;
        ISP_IrqResetIpFlag(hal,&g_nIspResetIpFlag);
    }
    if (u4Status4 & 0x200)
    {
        u4Clear4 |= 0x200;
        gIspInts.nIspInt4Cnt[9]++;
        if (IspLogGetEn() & 0x2)
        {
            CamOsPrintf("ISP AF DMA ERROR\n");
        }
    }
    HalIspMaskClear1(hal,u4Clear);
    HalIspMaskClear2(hal,u4Clear2);
    HalIspMaskClear3(hal,u4Clear3);
    HalIspMaskClear4(hal,u4Clear4);
    HalIspMaskClear5(hal,u4Clear5);
    return nIspIsrResultWQ;
}

int HalIsp_ShowInts(char *sBuf, unsigned int nStrLen)
{
    int iFilled;
    int i;

    iFilled = CamOsSnprintf(sBuf, nStrLen, "%s\t\t\t: %d\n", "frame_count", gIspInts.nFrameCount);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d us\n", "frame interval", gtIspFrameIntervalInfo[0][0xc].u32FrameIntervalNanoSec / 1000);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "P0_FIFO_FULL", gIspInts.nIspIntCnt[6]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "P1_FIFO_FULL", gIspInts.nIspIntCnt[7]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "P0_VS_ERR", gIspInts.nIspIntCnt[0xe]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "P1_VS_ERR", gIspInts.nIspIntCnt[0xf]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d, %02d.%06u, %u\n", "ISPIF_VSYNC", gIspInts.nIspIntCnt[0xc], gtIspIrqTS[0].ts[0xc].nSec % 100, gtIspIrqTS[0].ts[0xc].nNanoSec / 1000, gIspIrqLineCnt[0][0xc]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d, %02d.%06u, %u\n", "AE_DONE    ", gIspInts.nIspInt4Cnt[1], gtIspIrqTS[3].ts[1].nSec % 100, gtIspIrqTS[3].ts[1].nNanoSec / 1000, gIspIrqLineCnt[3][1]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d us\n", "AE_DONE period", gtIspFrameIntervalInfo[3][1].u32FrameIntervalNanoSec / 1000);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "AWB_DONE", gIspInts.nIspInt4Cnt[3]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t\t: %d\n", "AF_DONE", gIspInts.nIspInt4Cnt[7]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "AF_DMA_ERR", gIspInts.nIspInt4Cnt[9]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "MLOAD_DONE", gIspInts.nIspInt4Cnt[0]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t: %d, %02d.%06u\n", "SW_INT_OUTPUT_DONE    ", gIspInts.nIspInt2Cnt[0xe], gtIspIrqTS[1].ts[0xe].nSec % 100, gtIspIrqTS[1].ts[0xe].nNanoSec / 1000);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t: %d us\n", "OUTPUT_DONE period", gtIspFrameIntervalInfo[1][0xe].u32FrameIntervalNanoSec / 1000);
    if (nIspFrameModeEn != 0)
    {
        for (i = 0; i < 16; i++)
        {
            if (nIspChMap & (1 << i))
            {
                iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "\t%s%d\t\t\t: %d (%d us)\n", "CH", i, nIspFrameDoneIntCnt[i], nIspFrameDonePeriod[i]);
            }
        }
    }
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d, %02d.%06u\n", "ISP_IDLE", gIspInts.nIspIntCnt[10], gtIspIrqTS[0].ts[10].nSec % 100, gtIspIrqTS[0].ts[10].nNanoSec / 1000);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d us\n", "ISP BUSY period", gtIspFrameIntervalInfo[0][10].u32FrameIntervalNanoSec / 1000);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "RDMA0_DONE", gIspInts.nIspInt3Cnt[3]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "RDMA1_DONE", gIspInts.nIspInt3Cnt[4]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA0_DONE", gIspInts.nIspInt5Cnt[0]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA1_DONE", gIspInts.nIspInt5Cnt[3]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA2_DONE", gIspInts.nIspInt5Cnt[6]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA3_DONE", gIspInts.nIspInt3Cnt[8]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA0_LINE_HIT", gIspInts.nIspInt5Cnt[1]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA1_LINE_HIT", gIspInts.nIspInt5Cnt[4]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA2_LINE_HIT", gIspInts.nIspInt5Cnt[7]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t: %d\n", "WDMA420_LINE_HIT", gIspInts.nIspInt3Cnt[6]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA420_DONE", gIspInts.nIspInt3Cnt[5]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t: %d\n", "RGBIR_HISTO_DONE", gIspInts.nIspInt4Cnt[10]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "HDR_FRAME_DONE", gIspInts.nIspInt2Cnt[8]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t: %d, %02d.%06u\n", "3DNR0_FRAME_DONE", gIspInts.nIspInt3Cnt[0], gtIspIrqTS[2].ts[0].nSec % 100, gtIspIrqTS[2].ts[0].nNanoSec / 1000);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t: %d us\n", "3DNR0_FRAME_DONE period", gtIspFrameIntervalInfo[2][0].u32FrameIntervalNanoSec / 1000);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "ROT_FRAME_DONE", gIspInts.nIspInt2Cnt[10]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t: %d us\n", "ROT_FRAME_DONE period", gtIspFrameIntervalInfo[1][10].u32FrameIntervalNanoSec / 1000);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "ROT_ERR_TRIG", gIspInts.nIspInt2Cnt[0xb]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "\n");
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%s", "ISPIF_VSYNC :");
    for (i = 0; i < 16; i++)
        iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "%d, ", gIspIrqLineCntStats[0][0xc][i]);
    iFilled += CamOsSnprintf(sBuf + iFilled, nStrLen - iFilled, "\n");
    return iFilled;
}

unsigned int HalIsp_GetIrqsCnt(unsigned int nId)
{
    unsigned int nCnt = 0;

    switch (nId)
    {
        case 0:
            nCnt = gIspInts.nIspInt4Cnt[1];
            break;
        case 1:
            nCnt = gIspInts.nIspInt4Cnt[3];
            break;
        case 2:
            nCnt = gIspInts.nIspInt4Cnt[4];
            break;
        case 3:
            nCnt = gIspInts.nIspInt4Cnt[7];
            break;
        case 4:
            nCnt = gIspInts.nIspInt4Cnt[0];
            break;
        case 5:
            nCnt = gIspInts.nIspIntCnt[INT_P0_ISPIF_VSYNC];
            break;
        case 6:
            nCnt = gIspInts.nIspInt2Cnt[14];
            break;
        case 7:
            nCnt = gIspInts.nIspInt4Cnt[5];
            break;
        case 8:
            nCnt = gIspInts.nIspIntCnt[INT_ISP_BUSY_FALLING_EDGE];
            break;
        case 9:
            nCnt = 1;
            break;
        default:
            break;
    }

    return nCnt;
}
