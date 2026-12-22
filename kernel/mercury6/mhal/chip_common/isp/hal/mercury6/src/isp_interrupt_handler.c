#include "../pub/Mercury6_reg_isp_3dnr0.h"
#include "../pub/Mercury6_reg_isp_3dnr1.h"
#include "../pub/Mercury6_reg_isp_3dnr2.h"
#include "../pub/Mercury6_reg_isp_3dnr3.h"
#include "../pub/Mercury6_reg_isp_3dnr4.h"
#include "../pub/Mercury6_reg_isp_3dnr5.h"
#include "../pub/Mercury6_reg_isp_af.h"
#include "../pub/Mercury6_reg_isp_af1.h"
#include "../pub/Mercury6_reg_isp_alsc.h"
#include "../pub/Mercury6_reg_isp_bnr.h"
#include "../pub/Mercury6_reg_isp_bpfc.h"
#include "../pub/Mercury6_reg_isp_ci.h"
#include "../pub/Mercury6_reg_isp_ct_spk.h"
#include "../pub/Mercury6_reg_isp_decomp.h"
#include "../pub/Mercury6_reg_isp_dma_fbc.h"
#include "../pub/Mercury6_reg_isp_dma0.h"
#include "../pub/Mercury6_reg_isp_dma1.h"
#include "../pub/Mercury6_reg_isp_dma420.h"
#include "../pub/Mercury6_reg_isp_dpc.h"
#include "../pub/Mercury6_reg_isp_fbcd.h"
#include "../pub/Mercury6_reg_isp_gain0.h"
#include "../pub/Mercury6_reg_isp_gain1.h"
#include "../pub/Mercury6_reg_isp_hdr.h"
#include "../pub/Mercury6_reg_isp_log.h"
#include "../pub/Mercury6_reg_isp_lsc.h"
#include "../pub/Mercury6_reg_isp_mlnr0.h"
#include "../pub/Mercury6_reg_isp_mlnr1.h"
#include "../pub/Mercury6_reg_isp_mload.h"
#include "../pub/Mercury6_reg_isp_pxl0.h"
#include "../pub/Mercury6_reg_isp_pxl1.h"
#include "../pub/Mercury6_reg_isp_rgbir.h"
#include "../pub/Mercury6_reg_isp_rot.h"
#include "../pub/Mercury6_reg_isp_shp.h"
#include "../pub/Mercury6_reg_isp_sta.h"
#include "../pub/Mercury6_reg_isp_wdr0.h"
#include "../pub/Mercury6_reg_isp_wdr1.h"
#include "../pub/Mercury6_reg_isp_xnr.h"
#include "../pub/Mercury6_reg_isp_xvr.h"
#include "../pub/Mercury6_reg_isp_yee0.h"
#include "../pub/Mercury6_reg_isp_yee1.h"
#include "../pub/Mercury6_reg_isp_yee2.h"
#include "../pub/Mercury6_reg_isp_yuv.h"
#include "../pub/Mercury6_reg_isp0.h"
#include "../pub/Mercury6_reg_isp1.h"
#include "../pub/Mercury6_reg_isp_scl.h"
#include "../pub/Mercury6_reg_isp_yuv2bay.h"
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
u32 HalIspGetIntStatus1(ISP_HAL_HANDLE hnd);
u32 HalIspGetIntStatus2(ISP_HAL_HANDLE hnd);
u32 HalIspGetIntStatus3(ISP_HAL_HANDLE hnd);
u32 HalIspGetIntStatus4(ISP_HAL_HANDLE hnd);
u32 HalIspGetIntStatus5(ISP_HAL_HANDLE hnd);
u32 HalIspGetIntStatus6(ISP_HAL_HANDLE hnd);
u32 HalIspGetIntStatus7(ISP_HAL_HANDLE hnd);
void HalIspMaskClear1(ISP_HAL_HANDLE hnd, u32 clear);
void HalIspMaskClear2(ISP_HAL_HANDLE hnd, u32 clear);
void HalIspMaskClear3(ISP_HAL_HANDLE hnd, u32 clear);
void HalIspMaskClear4(ISP_HAL_HANDLE hnd, u32 clear);
void HalIspMaskClear5(ISP_HAL_HANDLE hnd, u32 clear);
void HalIspMaskClear6(ISP_HAL_HANDLE hnd, u32 clear);
void HalIspMaskClear7(ISP_HAL_HANDLE hnd, u32 clear);
void HalIspMaskInt1(ISP_HAL_HANDLE hnd, u32 mask);
void HalIspMaskInt2(ISP_HAL_HANDLE hnd, u32 mask);
void HalIspMaskInt3(ISP_HAL_HANDLE hnd, u32 mask);
void HalIspMaskInt4(ISP_HAL_HANDLE hnd, u32 mask);
void HalIspMaskInt5(ISP_HAL_HANDLE hnd, u32 mask);
void HalIspMaskInt6(ISP_HAL_HANDLE hnd, u32 mask);
void HalIspMaskInt7(ISP_HAL_HANDLE hnd, u32 mask);
inline void HalIspClearInt(ISP_HAL_HANDLE hnd, volatile u32 *clear, ISP_INT_STATUS int_num);
void HalIspClearIntAll(ISP_HAL_HANDLE hnd);
void HalIspEnableIrq(ISP_HAL_HANDLE hnd, u32 u32GroupId, u32 mask, u32 u32Enable);
void HalIspCheckIrq(ISP_HAL_HANDLE hnd, u32 u32GroupId, u32 mask, u32 *pStatus);
void HalIspEnableIrqMapTable(ISP_HAL_HANDLE hnd, IspIrqMode_e eMode, u32 u32Enable);
int HalIspCheckIrqMapTable(ISP_HAL_HANDLE hnd, IspIrqMode_e eMode, IspIrqStatus_e *eStatus);
inline void HalIsp_SetSensorFrameCount(u32 nFrame);
u32 HalIsp_GetSensorFrameCount(void);
int ISP_IrqUpdateTimeStamp(unsigned int nIrqGroup, unsigned int nIrqId);
inline void ISP_IrqUpdateFrameIntervalInfo(unsigned int nIrqEndGroup, unsigned int nIrqEndId, unsigned int nIrqStartGroup, unsigned int nIrqStartId);
inline int ISP_IrqUpdateLineCnt(unsigned int nIrqGroup, unsigned int nIrqId, u32 u32LineCnt);
int ISP_IrqUpdateLineHitCnt(unsigned int nIrqGroup, unsigned int nIrqId, u32 u32LineCnt);
int ISP_IrqRotProcFramePeriod(ISP_HAL_HANDLE hnd);
void ISP_IrqClearCounter(void);
u32 ISP_GetIrqFrameDoneCount(u32 nCh);
inline void ISP_SetIrqResetIpStatus(u32 nStatus);
u32 ISP_GetIrqResetIpStatus(void);
int ISP_IrqResetIpFlag(ISP_HAL_HANDLE hal, u32 *pResetFlag);
u32 HalIspIsr(ISP_HAL_HANDLE hal, u32 *pu32IspIsrParamWQ);
int HalIsp_ShowInts(char *sBuf, u32 nStrLen);
unsigned int HalIsp_GetIrqsCnt(unsigned int nId);

static volatile u32 u4DefDisable[7] = {0x2A3F, 0xA2FF, 0xFF06, 0xF074, 0xFB64, 0xFB6D, 0xFF87};

void HalIspDisableInt(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    handle->isp0_cfg->reg_c_irq_mask = 0xFFFF;
    handle->isp0_cfg->reg_c_irq_mask2 = 0xFFFF;
    handle->isp0_cfg->reg_c_irq_mask3 = 0x07FF;
    handle->isp0_cfg->reg_c_irq_mask4 = 0x0FFF;
    handle->isp0_cfg->reg_c_irq_mask5 = 0xFFFF;
    handle->isp0_cfg->reg_c_irq_mask6 = 0x0FFF;
    handle->isp0_cfg->reg_c_irq_mask7 = 0x7F;
}

void HalIspEnableInt(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    handle->isp0_cfg->reg_c_irq_mask = u4DefDisable[0];
    handle->isp0_cfg->reg_c_irq_mask2 = u4DefDisable[1];
    handle->isp0_cfg->reg_c_irq_mask3 = u4DefDisable[2];
    handle->isp0_cfg->reg_c_irq_mask4 = u4DefDisable[3];
    handle->isp0_cfg->reg_c_irq_mask5 = u4DefDisable[4];
    handle->isp0_cfg->reg_c_irq_mask6 = u4DefDisable[5];
    handle->isp0_cfg->reg_c_irq_mask7 = u4DefDisable[6];

    handle->isp0_cfg->reg_c_irq_clr = ~u4DefDisable[0];
    handle->isp0_cfg->reg_c_irq_clr2 = ~u4DefDisable[1];
    handle->isp0_cfg->reg_c_irq_clr3 = ~u4DefDisable[2];
    handle->isp0_cfg->reg_c_irq_clr4 = ~u4DefDisable[3];
    handle->isp0_cfg->reg_c_irq_clr5 = ~u4DefDisable[4];
    handle->isp0_cfg->reg_c_irq_clr6 = ~u4DefDisable[5];
    handle->isp0_cfg->reg_c_irq_clr7 = ~u4DefDisable[6];
}

void HalIspMaskIntAll(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    handle->isp0_cfg->reg_c_irq_mask = 0xFFFF;
    handle->isp0_cfg->reg_c_irq_mask2 = 0xFFFF;
    handle->isp0_cfg->reg_c_irq_mask3 = 0x07FF;
    handle->isp0_cfg->reg_c_irq_mask4 = 0x0FFF;
    handle->isp0_cfg->reg_c_irq_mask5 = 0xFFFF;
    handle->isp0_cfg->reg_c_irq_mask6 = 0x0FFF;
    handle->isp0_cfg->reg_c_irq_mask7 = 0x7F;

    handle->isp0_cfg->reg_c_irq_clr = ~u4DefDisable[0];
    handle->isp0_cfg->reg_c_irq_clr2 = ~u4DefDisable[1];
    handle->isp0_cfg->reg_c_irq_clr3 = ~u4DefDisable[2];
    handle->isp0_cfg->reg_c_irq_clr4 = ~u4DefDisable[3];
    handle->isp0_cfg->reg_c_irq_clr5 = ~u4DefDisable[4];
    handle->isp0_cfg->reg_c_irq_clr6 = ~u4DefDisable[5];
    handle->isp0_cfg->reg_c_irq_clr7 = ~u4DefDisable[6];
}

u32 HalIspGetIntStatus1(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    return handle->isp0_cfg->reg_irq_final_status & ~handle->isp0_cfg->reg_c_irq_mask;
}

u32 HalIspGetIntStatus2(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    return handle->isp0_cfg->reg_irq_final_status2 & ~handle->isp0_cfg->reg_c_irq_mask2;
}

u32 HalIspGetIntStatus3(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    return handle->isp0_cfg->reg_irq_final_status3 & ~handle->isp0_cfg->reg_c_irq_mask3;
}

u32 HalIspGetIntStatus4(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    return handle->isp0_cfg->reg_irq_final_status4 & ~handle->isp0_cfg->reg_c_irq_mask4;
}

u32 HalIspGetIntStatus5(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    return handle->isp0_cfg->reg_irq_final_status5 & ~handle->isp0_cfg->reg_c_irq_mask5;
}

u32 HalIspGetIntStatus6(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    return handle->isp0_cfg->reg_irq_final_status6 & ~handle->isp0_cfg->reg_c_irq_mask6;
}

u32 HalIspGetIntStatus7(ISP_HAL_HANDLE hnd)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    return handle->isp0_cfg->reg_irq_final_status7 & ~handle->isp0_cfg->reg_c_irq_mask7;
}

void HalIspMaskClear1(ISP_HAL_HANDLE hnd, u32 clear)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    handle->isp0_cfg->reg_c_irq_force &= ~(u16)clear;
    handle->isp0_cfg->reg_c_irq_clr |= (u16)clear;
}

void HalIspMaskClear2(ISP_HAL_HANDLE hnd, u32 clear)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    handle->isp0_cfg->reg_c_irq_force2 &= ~(u16)clear;
    handle->isp0_cfg->reg_c_irq_clr2 |= (u16)clear;
}

void HalIspMaskClear3(ISP_HAL_HANDLE hnd, u32 clear)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    handle->isp0_cfg->reg_c_irq_force3 &= ~(u16)clear;
    handle->isp0_cfg->reg_c_irq_clr3 |= (u16)clear;
}

void HalIspMaskClear4(ISP_HAL_HANDLE hnd, u32 clear)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    handle->isp0_cfg->reg_c_irq_force4 &= ~(u16)clear;
    handle->isp0_cfg->reg_c_irq_clr4 |= (u16)clear;
}

void HalIspMaskClear5(ISP_HAL_HANDLE hnd, u32 clear)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    handle->isp0_cfg->reg_c_irq_force5 &= ~(u16)clear;
    handle->isp0_cfg->reg_c_irq_clr5 |= (u16)clear;
}

void HalIspMaskClear6(ISP_HAL_HANDLE hnd, u32 clear)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    handle->isp0_cfg->reg_c_irq_force6 &= ~(u16)clear;
    handle->isp0_cfg->reg_c_irq_clr6 |= (u16)clear;
}

void HalIspMaskClear7(ISP_HAL_HANDLE hnd, u32 clear)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    handle->isp0_cfg->reg_c_irq_force7 &= ~(u16)clear;
    handle->isp0_cfg->reg_c_irq_clr7 |= (u16)clear;
}

void HalIspMaskInt1(ISP_HAL_HANDLE hnd, u32 mask)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    handle->isp0_cfg->reg_c_irq_mask |= (u4DefDisable[0] | mask);
}

void HalIspMaskInt2(ISP_HAL_HANDLE hnd, u32 mask)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    handle->isp0_cfg->reg_c_irq_mask2 |= (u4DefDisable[1] | mask);
}

void HalIspMaskInt3(ISP_HAL_HANDLE hnd, u32 mask)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    handle->isp0_cfg->reg_c_irq_mask3 |= (u4DefDisable[2] | mask);
}

void HalIspMaskInt4(ISP_HAL_HANDLE hnd, u32 mask)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    handle->isp0_cfg->reg_c_irq_mask4 |= (u4DefDisable[3] | mask);
}

void HalIspMaskInt5(ISP_HAL_HANDLE hnd, u32 mask)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    handle->isp0_cfg->reg_c_irq_mask5 |= (u4DefDisable[4] | mask);
}

void HalIspMaskInt6(ISP_HAL_HANDLE hnd, u32 mask)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    handle->isp0_cfg->reg_c_irq_mask6 |= (u4DefDisable[5] | mask);
}

void HalIspMaskInt7(ISP_HAL_HANDLE hnd, u32 mask)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;
    handle->isp0_cfg->reg_c_irq_mask7 |= (u4DefDisable[6] | mask);
}

inline void HalIspClearInt(ISP_HAL_HANDLE hnd, volatile u32 *clear, ISP_INT_STATUS int_num)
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
    handle->isp0_cfg->reg_c_irq_mask5 = handle->isp0_cfg->reg_c_irq_clr5;
    handle->isp0_cfg->reg_c_irq_clr5 = 0;
    handle->isp0_cfg->reg_c_irq_mask6 = handle->isp0_cfg->reg_c_irq_clr6;
    handle->isp0_cfg->reg_c_irq_clr6 = 0;
    handle->isp0_cfg->reg_c_irq_mask7 = handle->isp0_cfg->reg_c_irq_clr7;
    handle->isp0_cfg->reg_c_irq_clr7 = 0;
}

void HalIspEnableIrq(ISP_HAL_HANDLE hnd, u32 u32GroupId, u32 mask, u32 u32Enable)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    switch (u32GroupId)
    {
        case 0:
            if (u32Enable)
                handle->isp0_cfg->reg_c_irq_mask &= ~(u16)mask;
            else
                handle->isp0_cfg->reg_c_irq_mask |= (u16)mask;
            break;
        case 1:
            if (u32Enable)
                handle->isp0_cfg->reg_c_irq_mask2 &= ~(u16)mask;
            else
                handle->isp0_cfg->reg_c_irq_mask2 |= (u16)mask;
            break;
        case 2:
            if (u32Enable)
                handle->isp0_cfg->reg_c_irq_mask3 &= ~(u16)mask;
            else
                handle->isp0_cfg->reg_c_irq_mask3 |= (u16)mask;
            break;
        case 3:
            if (u32Enable)
                handle->isp0_cfg->reg_c_irq_mask4 &= ~(u16)mask;
            else
                handle->isp0_cfg->reg_c_irq_mask4 |= (u16)mask;
            break;
        case 4:
            if (u32Enable)
                handle->isp0_cfg->reg_c_irq_mask5 &= ~(u16)mask;
            else
                handle->isp0_cfg->reg_c_irq_mask5 |= (u16)mask;
            break;
        case 5:
            if (u32Enable)
                handle->isp0_cfg->reg_c_irq_mask6 &= ~(u16)mask;
            else
                handle->isp0_cfg->reg_c_irq_mask6 |= (u16)mask;
            break;
        case 6:
            if (u32Enable)
                handle->isp0_cfg->reg_c_irq_mask7 &= ~(u8)mask;
            else
                handle->isp0_cfg->reg_c_irq_mask7 |= (u8)mask;
            break;
        default:
            break;
    }
}

void HalIspCheckIrq(ISP_HAL_HANDLE hnd, u32 u32GroupId, u32 mask, u32 *pStatus)
{
    switch (u32GroupId)
    {
        case 0:
            *pStatus = HalIspGetIntStatus1(hnd) & mask;
            break;
        case 1:
            *pStatus = HalIspGetIntStatus2(hnd) & mask;
            break;
        case 2:
            *pStatus = HalIspGetIntStatus3(hnd) & mask;
            break;
        case 3:
            *pStatus = HalIspGetIntStatus4(hnd) & mask;
            break;
        case 4:
            *pStatus = HalIspGetIntStatus5(hnd) & mask;
            break;
        case 5:
            *pStatus = HalIspGetIntStatus6(hnd) & mask;
            break;
        case 6:
            *pStatus = HalIspGetIntStatus7(hnd) & mask;
            break;
        default:
            *pStatus = 0;
            break;
    }
}

IspIsrStatis_t gIspInts;
static u32 nIspFrameDoneIntCnt[32];
static u32 nIspFrameDonePeriod[32];
static u16 nIspFrameModeEn;
static u16 nIspChMap;

static IspIsrMap_t tHalIspIrqMapTable[] =
{
    {E_ISP_IRQ_WDMA420, 0, 0x0400},
};

void HalIspEnableIrqMapTable(ISP_HAL_HANDLE hnd, IspIrqMode_e eMode, u32 u32Enable)
{
    u32 i;

    if (hnd == NULL)
        return;

    for (i = 0; i < sizeof(tHalIspIrqMapTable) / sizeof(IspIsrMap_t); i++)
    {
        if (tHalIspIrqMapTable[i].u32IrqMode == eMode)
        {
            HalIspEnableIrq(hnd, tHalIspIrqMapTable[i].u32IrqGroup, tHalIspIrqMapTable[i].u32IrqMask, u32Enable);
            break;
        }
    }
}

int HalIspCheckIrqMapTable(ISP_HAL_HANDLE hnd, IspIrqMode_e eMode, IspIrqStatus_e *eStatus)
{
    u32 i;
    u32 u32Status = 0;
    int sRet = -1;

    if (hnd == NULL)
        return sRet;

    *eStatus = E_ISP_IRQ_NONE;

    for (i = 0; i < sizeof(tHalIspIrqMapTable) / sizeof(IspIsrMap_t); i++)
    {
        if (tHalIspIrqMapTable[i].u32IrqMode == eMode)
        {
            HalIspCheckIrq(hnd, tHalIspIrqMapTable[i].u32IrqGroup, tHalIspIrqMapTable[i].u32IrqMask, &u32Status);
            if (u32Status)
            {
                *eStatus = E_ISP_IRQ_VSYNC;
            }

            if (ISP_IsExtWdam420())
            {
                u32 u32Status1, u32Status2;

                u32Status1 = HalIspGetIntStatus1(hnd);
                u32Status2 = HalIspGetIntStatus2(hnd);

                if (u32Status)
                {
                    *eStatus = E_ISP_IRQ_FRAMEDONE;
                }

                if (u32Status1 & (0x01 << INT_P0_ISPIF_VSYNC))
                {
                    *eStatus = E_ISP_IRQ_VSYNC;
                }

                if ((u32Status1 & ((0x01 << INT_P0_FIFO_FULL) | (0x01 << INT_P1_FIFO_FULL))) || (u32Status2 & (0x01 << 11)))
                {
                    if (!nIspFrameModeEn)
                    {
                        *eStatus = E_ISP_IRQ_FRAMEDROP;
                    }
                }

                if (ISP_GetDebugFenceID(hnd, 11) == 0x5A5A)
                {
                    ((isp_hal_handle *)hnd)->isp0_cfg->reg_isp_sw_used11 = 0;
                    *eStatus = E_ISP_IRQ_FRAMEDROP;
                }
            }
            sRet = 0;
            break;
        }
    }

    return sRet;
}

static u32 gnSensorFrameCount;
inline void HalIsp_SetSensorFrameCount(u32 nFrame)
{
    gnSensorFrameCount = nFrame;
}

u32 HalIsp_GetSensorFrameCount(void)
{
    return gnSensorFrameCount;
}

ISP_IRQ_TIME_STAMP_T gtIspIrqTS[7];

int ISP_IrqUpdateTimeStamp(unsigned int nIrqGroup, unsigned int nIrqId)
{
    CamOsTimespec_t tRes;

    if (nIrqGroup >= 7 || nIrqId >= ISP_INT_MAX)
        return -1;

    CamOsGetTimeOfDay(&tRes);
    gtIspIrqTS[nIrqGroup].ts[nIrqId] = tRes;

    return 0;
}

ISP_FRAME_INTERVAL_INFO_T gtIspFrameIntervalInfo[7][16];

inline void ISP_IrqUpdateFrameIntervalInfo(unsigned int nIrqEndGroup, unsigned int nIrqEndId, unsigned int nIrqStartGroup, unsigned int nIrqStartId)
{
    u32 dt;
    u32 u32TempBaseNanoSec;

    if (nIrqEndGroup >= 7 || nIrqEndId >= ISP_INT_MAX || nIrqStartGroup >= 7 || nIrqStartId >= ISP_INT_MAX)
        return;

    if (nIrqEndGroup == nIrqStartGroup && nIrqEndId == nIrqStartId)
    {
        u32TempBaseNanoSec = gtIspFrameIntervalInfo[nIrqEndGroup][nIrqEndId].u32PrevTickNanoSec;
    }
    else
    {
        u32TempBaseNanoSec = gtIspIrqTS[nIrqStartGroup].ts[nIrqStartId].nNanoSec;
    }

    if (gtIspIrqTS[nIrqEndGroup].ts[nIrqEndId].nNanoSec > u32TempBaseNanoSec)
    {
        dt = gtIspIrqTS[nIrqEndGroup].ts[nIrqEndId].nNanoSec - u32TempBaseNanoSec;
    }
    else
    {
        dt = 1000000000 + gtIspIrqTS[nIrqEndGroup].ts[nIrqEndId].nNanoSec - u32TempBaseNanoSec;
    }

    if (dt < 500000000)
        gtIspFrameIntervalInfo[nIrqEndGroup][nIrqEndId].u32FrameIntervalNanoSec = dt;

    if (gtIspIrqTS[nIrqEndGroup].ts[nIrqEndId].nNanoSec == 0)
        gtIspFrameIntervalInfo[nIrqEndGroup][nIrqEndId].u32FrameIntervalNanoSec = 0;

    gtIspFrameIntervalInfo[nIrqEndGroup][nIrqEndId].u32PrevTickNanoSec = gtIspIrqTS[nIrqEndGroup].ts[nIrqEndId].nNanoSec;
}

u32 gIspIrqLineCnt[7][16];
u32 gIspIrqLineCntStats[7][16][16];

inline int ISP_IrqUpdateLineCnt(unsigned int nIrqGroup, unsigned int nIrqId, u32 u32LineCnt)
{
    if (nIrqGroup >= 7 || nIrqId >= ISP_INT_MAX)
        return -1;

    gIspIrqLineCnt[nIrqGroup][nIrqId] = u32LineCnt;
    return 0;
}

int ISP_IrqUpdateLineHitCnt(unsigned int nIrqGroup, unsigned int nIrqId, u32 u32LineCnt)
{
    if (nIrqGroup >= 7 || nIrqId >= ISP_INT_MAX || u32LineCnt >= 16)
        return -1;

    gIspIrqLineCntStats[nIrqGroup][nIrqId][u32LineCnt]++;
    return 0;
}

int ISP_IrqRotProcFramePeriod(ISP_HAL_HANDLE hnd)
{
    ISP_HAL_HANDLE hal = hnd;
    s32 s32Diff;
    u32 u32Time3DNR0, u32TimeRotFrame;
    MS_BOOL bUpdate = FALSE;

    u32Time3DNR0 = gtIspFrameIntervalInfo[2][0].u32FrameIntervalNanoSec / 1000;
    u32TimeRotFrame = gtIspFrameIntervalInfo[1][10].u32FrameIntervalNanoSec / 1000;

    if (u32Time3DNR0 == 0 || u32TimeRotFrame == 0)
        return 0;

    s32Diff = u32Time3DNR0 - u32TimeRotFrame;
    if (s32Diff < 0)
    {
        bUpdate = TRUE;
    }
    else if (s32Diff > (u32Time3DNR0 >> 3))
    {
        bUpdate = TRUE;
    }

    if (bUpdate && u32Time3DNR0 > 15000 && u32Time3DNR0 < 40000)
    {
        u32 u32NewFramePeriod;
        u16 u16InWidth = 0, u16InHeight = 0;

        u32NewFramePeriod = u32Time3DNR0 * 9 / 10;

        ISP_ROTGetInputImageResolution(hal, &u16InWidth, &u16InHeight);
        ISP_ROTSetFramePeriod(hal, u32NewFramePeriod, u16InWidth, u16InHeight);
    }

    return 0;
}

void ISP_IrqClearCounter(void)
{
    int i;

    for (i = 0; i < ISP_INT_MAX; i++)
    {
        gIspInts.nIspIntCnt[i] = 0;
        gtIspFrameIntervalInfo[0][i].u32FrameIntervalNanoSec = gtIspFrameIntervalInfo[0][i].u32PrevTickNanoSec = 0;
    }

    for (i = 0; i < ISP_INT_MAX; i++)
    {
        gIspInts.nIspInt2Cnt[i] = 0;
        gtIspFrameIntervalInfo[1][i].u32FrameIntervalNanoSec = gtIspFrameIntervalInfo[1][i].u32PrevTickNanoSec = 0;
    }

    for (i = 0; i < ISP_INT_MAX; i++)
    {
        gIspInts.nIspInt3Cnt[i] = 0;
        gtIspFrameIntervalInfo[2][i].u32FrameIntervalNanoSec = gtIspFrameIntervalInfo[2][i].u32PrevTickNanoSec = 0;
    }

    for (i = 0; i < ISP_INT_MAX; i++)
    {
        gIspInts.nIspInt4Cnt[i] = 0;
        gtIspFrameIntervalInfo[3][i].u32FrameIntervalNanoSec = gtIspFrameIntervalInfo[3][i].u32PrevTickNanoSec = 0;
    }

    for (i = 0; i < ISP_INT_MAX; i++)
    {
        gIspInts.nIspInt5Cnt[i] = 0;
        gtIspFrameIntervalInfo[4][i].u32FrameIntervalNanoSec = gtIspFrameIntervalInfo[4][i].u32PrevTickNanoSec = 0;
    }

    for (i = 0; i < ISP_INT_MAX; i++)
    {
        gIspInts.nIspInt6Cnt[i] = 0;
        gtIspFrameIntervalInfo[5][i].u32FrameIntervalNanoSec = gtIspFrameIntervalInfo[5][i].u32PrevTickNanoSec = 0;
    }

    for (i = 0; i < ISP_INT_MAX; i++)
    {
        gIspInts.nIspInt7Cnt[i] = 0;
        gtIspFrameIntervalInfo[6][i].u32FrameIntervalNanoSec = gtIspFrameIntervalInfo[6][i].u32PrevTickNanoSec = 0;
    }

    for (i = 0; i < 32; i++)
    {
        nIspFrameDoneIntCnt[i] = 0;
    }
}

u32 ISP_GetIrqFrameDoneCount(u32 nCh)
{
    return nIspFrameDoneIntCnt[nCh];
}

u32 g_nIspResetIpFlag;
static u32 g_nIsIrqResetedIp;

inline void ISP_SetIrqResetIpStatus(u32 nStatus)
{
    g_nIsIrqResetedIp = nStatus;
}

u32 ISP_GetIrqResetIpStatus(void)
{
    return g_nIsIrqResetedIp;
}

int ISP_IrqResetIpFlag(ISP_HAL_HANDLE hal, u32 *pResetFlag)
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

u8 g_uRdmaDoneStatus;

u32 HalIspIsr(ISP_HAL_HANDLE hal, u32 *pu32IspIsrParamWQ)
{
    u32 nIspIsrResultWQ = 0;
    volatile u32 u4Clear = 0;
    volatile u32 u4Clear2 = 0;
    volatile u32 u4Clear3 = 0;
    volatile u32 u4Clear4 = 0;
    volatile u32 u4Clear5 = 0;
    volatile u32 u4Clear6 = 0;
    volatile u32 u4Clear7 = 0;
    volatile u32 u4Status;
    volatile u32 u4Status2;
    volatile u32 u4Status3;
    volatile u32 u4Status4;
    volatile u32 u4Status5;
    volatile u32 u4Status6;
    volatile u32 u4Status7;
    u32 u4LineCnt;
    u16 u16Fifo0MaxCnt;
    u16 u16ExtDmaLineCnt;
    u16 u16DebugFence0;
    u16 u16DebugFence1;
    volatile u32 u32RdmaInfo;

    u4Status = HalIspGetIntStatus1(hal);
    u4Status2 = HalIspGetIntStatus2(hal);
    u4Status3 = HalIspGetIntStatus3(hal);
    u4Status4 = HalIspGetIntStatus4(hal);
    u4Status5 = HalIspGetIntStatus5(hal);
    u4Status6 = HalIspGetIntStatus6(hal);
    u4Status7 = HalIspGetIntStatus7(hal);

    u4LineCnt = ISP_GetDbgInputLineCnt(hal);
    u16Fifo0MaxCnt = ISP_GetFifoMaxValid(hal, ISP_DMA_PIPE0);
    u16ExtDmaLineCnt = HalIsp_ExtWdmaGetLineCnt(hal);
    u16DebugFence0 = ISP_GetDebugFenceID(hal, 0);
    u16DebugFence1 = ISP_GetDebugFenceID(hal, 1);
    nIspFrameModeEn = ISP_GetDebugFenceID(hal, 6);
    nIspChMap = ISP_GetDebugFenceID(hal, 7);

    if (u4Status & (0x01 << INT_P0_ISPIF_VSYNC))
    {
        HalIspClearInt(hal, &u4Clear, INT_P0_ISPIF_VSYNC);
        gIspInts.nIspIntCnt[INT_P0_ISPIF_VSYNC]++;
        ISP_IrqUpdateTimeStamp(0, INT_P0_ISPIF_VSYNC);
        ISP_IrqUpdateFrameIntervalInfo(0, INT_P0_ISPIF_VSYNC, 0, INT_P0_ISPIF_VSYNC);
        ISP_IrqUpdateLineCnt(0, INT_P0_ISPIF_VSYNC, u4LineCnt);
        ISP_IrqUpdateLineHitCnt(0, INT_P0_ISPIF_VSYNC, u4LineCnt);
        gIspInts.nFrameCount++;
        HalIsp_SetSensorFrameCount(gIspInts.nFrameCount);
        nIspIsrResultWQ |= ISP_IRQ_WQ_FRAME_START;
        if (IspLogGetEn() & 0x8)
            CamOsPrintf("\nFS(%d)(%d)(%d)\n", u16Fifo0MaxCnt, u16DebugFence0, u16DebugFence1);
        if (IspLogGetEn() & 0x4)
            IspLogPrintTimeStamp("iFS\n");
    }

    if (u4Status & (0x01 << INT_P1_ISPIF_VSYNC))
    {
        HalIspClearInt(hal, &u4Clear, INT_P1_ISPIF_VSYNC);
        gIspInts.nIspIntCnt[INT_P1_ISPIF_VSYNC]++;
    }

    if (u4Status & (0x01 << INT_P0_VIF_FS_RISING))
    {
        HalIspClearInt(hal, &u4Clear, INT_P0_VIF_FS_RISING);
        gIspInts.nIspIntCnt[INT_P0_VIF_FS_RISING]++;
        ISP_IrqUpdateTimeStamp(0, INT_P0_VIF_FS_RISING);
        ISP_IrqUpdateFrameIntervalInfo(0, INT_P0_VIF_FS_RISING, 0, INT_P0_VIF_FS_RISING);
    }

    if (u4Status & (0x01 << INT_P0_VIF_FS_FALLING))
    {
        HalIspClearInt(hal, &u4Clear, INT_P0_VIF_FS_FALLING);
        gIspInts.nIspIntCnt[INT_P0_VIF_FS_FALLING]++;
    }

    if (u4Status & (0x01 << INT_P1_VIF_FS_RISING))
    {
        HalIspClearInt(hal, &u4Clear, INT_P1_VIF_FS_RISING);
        gIspInts.nIspIntCnt[INT_P1_VIF_FS_RISING]++;
    }

    if (u4Status & (0x01 << INT_P1_VIF_FS_FALLING))
    {
        HalIspClearInt(hal, &u4Clear, INT_P1_VIF_FS_FALLING);
        gIspInts.nIspIntCnt[INT_P1_VIF_FS_FALLING]++;
    }

    if (u4Status & (0x01 << INT_P2_VIF_FS_RISING))
    {
        HalIspClearInt(hal, &u4Clear, INT_P2_VIF_FS_RISING);
        gIspInts.nIspIntCnt[INT_P2_VIF_FS_RISING]++;
    }

    if (u4Status & (0x01 << INT_P2_VIF_FS_FALLING))
    {
        HalIspClearInt(hal, &u4Clear, INT_P2_VIF_FS_FALLING);
        gIspInts.nIspIntCnt[INT_P2_VIF_FS_FALLING]++;
    }

    if (u4Status & (0x01 << INT_ISP_BUSY_RISING_EDGE))
    {
        HalIspClearInt(hal, &u4Clear, INT_ISP_BUSY_RISING_EDGE);
        gIspInts.nIspIntCnt[INT_ISP_BUSY_RISING_EDGE]++;
        ISP_IrqUpdateTimeStamp(0, INT_ISP_BUSY_RISING_EDGE);
        ISP_IrqUpdateFrameIntervalInfo(0, INT_ISP_BUSY_RISING_EDGE, 0, INT_P0_ISPIF_VSYNC);
    }

    if (u4Status & (0x01 << INT_ISP_BUSY_FALLING_EDGE))
    {
        g_uRdmaDoneStatus = 0;
        HalIspClearInt(hal, &u4Clear, INT_ISP_BUSY_FALLING_EDGE);
        if (!nIspFrameModeEn)
            ISP_IrqResetIpFlag(hal, &g_nIspResetIpFlag);
        ISP_IrqUpdateTimeStamp(0, INT_ISP_BUSY_FALLING_EDGE);
        ISP_IrqUpdateFrameIntervalInfo(0, INT_ISP_BUSY_FALLING_EDGE, 0, INT_P0_ISPIF_VSYNC);
        gIspInts.nIspIntCnt[INT_ISP_BUSY_FALLING_EDGE]++;
        if (IspLogGetEn() & 0x8)
            CamOsPrintf("IDLE(%d)(F0 %d)(F1 %d)\n\n", u16Fifo0MaxCnt, u16DebugFence0, u16DebugFence1);
    }

    if (u4Status & (0x01 << INT_P0_VSYNC_ERR))
    {
        HalIspClearInt(hal, &u4Clear, INT_P0_VSYNC_ERR);
        gIspInts.nIspIntCnt[INT_P0_VSYNC_ERR]++;
    }

    if (u4Status & (0x01 << INT_P1_VSYNC_ERR))
    {
        HalIspClearInt(hal, &u4Clear, INT_P1_VSYNC_ERR);
        gIspInts.nIspIntCnt[INT_P1_VSYNC_ERR]++;
    }

    if (u4Status3 & (0x01 << 3))
    {
        g_uRdmaDoneStatus = 1;
        HalIspClearInt(hal, &u4Clear3, 3);
        gIspInts.nIspInt3Cnt[3]++;
    }

    if (u4Status2 & (0x01 << 0))
    {
        HalIspClearInt(hal, &u4Clear2, 0);
        gIspInts.nIspInt2Cnt[0]++;
    }

    if (u4Status2 & (0x01 << 1))
    {
        HalIspClearInt(hal, &u4Clear2, 1);
        gIspInts.nIspInt2Cnt[1]++;
    }

    if (u4Status2 & (0x01 << 2))
    {
        HalIspClearInt(hal, &u4Clear2, 2);
        gIspInts.nIspInt2Cnt[2]++;
    }

    if (u4Status2 & (0x01 << 3))
    {
        HalIspClearInt(hal, &u4Clear2, 3);
        gIspInts.nIspInt2Cnt[3]++;
    }

    if (u4Status2 & (0x01 << 4))
    {
        HalIspClearInt(hal, &u4Clear2, 4);
        gIspInts.nIspInt2Cnt[4]++;
    }

    if (u4Status2 & (0x01 << 5))
    {
        HalIspClearInt(hal, &u4Clear2, 5);
        gIspInts.nIspInt2Cnt[5]++;
    }

    if (u4Status2 & (0x01 << 13))
    {
        HalIspClearInt(hal, &u4Clear2, 13);
        gIspInts.nIspInt2Cnt[13]++;
    }

    if (u4Status2 & (0x01 << 14))
    {
        u32 nCh;

        HalIspClearInt(hal, &u4Clear2, 14);
        gIspInts.nIspInt2Cnt[14]++;
        ISP_IrqUpdateTimeStamp(1, 14);
        ISP_IrqUpdateFrameIntervalInfo(1, 14, 0, INT_P0_ISPIF_VSYNC);
        u32RdmaInfo = ISP_GetRdmaFenceID(hal, ISP_DMA_PIPE0);
        nCh = ISP_GetRdmaFenceID(hal, ISP_DMA_PIPE1) & 0x1F;
        u32RdmaInfo += (nCh << 16);
        u32RdmaInfo += ((gtIspFrameIntervalInfo[1][14].u32FrameIntervalNanoSec / 100000) << 20);
        nIspIsrResultWQ |= ISP_IRQ_WQ_FRAME_DONE;
        *pu32IspIsrParamWQ = u32RdmaInfo;
        if (nIspFrameModeEn)
        {
            nIspFrameDoneIntCnt[nCh]++;
            nIspFrameDonePeriod[nCh] = gtIspFrameIntervalInfo[1][14].u32FrameIntervalNanoSec / 1000;
            if (g_uRdmaDoneStatus && !(HalIspGetIntStatus1(hal) & (0x01 << INT_ISP_BUSY_FALLING_EDGE)))
            {
                if (!((isp_hal_handle *)hal)->isp0_cfg->reg_isp_rot_clk_en)
                {
                    if (IspLogGetEn() & 0x1)
                        CamOsPrintf("\n[ISP_MISC:0x%x]", ISP_GetDbgMiscDone(hal));
                }
            }
        }
        if (IspLogGetEn() & 0x4)
            IspLogPrintTimeStamp("iFE");
    }

    if (u4Status4 & (0x01 << 1))
    {
        HalIspClearInt(hal, &u4Clear4, 1);
        ISP_IrqUpdateLineCnt(3, 1, u4LineCnt);
        gIspInts.nIspInt4Cnt[1]++;
        ISP_IrqUpdateTimeStamp(3, 1);
        ISP_IrqUpdateFrameIntervalInfo(3, 1, 0, INT_P0_ISPIF_VSYNC);
    }

    if (u4Status4 & (0x01 << 5))
    {
        HalIspClearInt(hal, &u4Clear4, 5);
        ISP_IrqUpdateLineCnt(3, 5, u4LineCnt);
        gIspInts.nIspInt4Cnt[5]++;
    }

    if (u4Status4 & (0x01 << 2))
    {
        HalIspClearInt(hal, &u4Clear4, 2);
        ISP_IrqUpdateLineCnt(3, 2, u4LineCnt);
        gIspInts.nIspInt4Cnt[2]++;
    }

    if (u4Status4 & (0x01 << 0))
    {
        HalIspClearInt(hal, &u4Clear4, 0);
        gIspInts.nIspInt4Cnt[0]++;
    }

    if (u4Status4 & (0x01 << 3))
    {
        HalIspClearInt(hal, &u4Clear4, 3);
        gIspInts.nIspInt4Cnt[3]++;
    }

    if (u4Status4 & (0x01 << 7))
    {
        HalIspClearInt(hal, &u4Clear4, 7);
        gIspInts.nIspInt4Cnt[7]++;
    }

    if (u4Status4 & (0x01 << 8))
    {
        HalIspClearInt(hal, &u4Clear4, 8);
        gIspInts.nIspInt4Cnt[8]++;
    }

    if (u4Status4 & (0x01 << 10))
    {
        HalIspClearInt(hal, &u4Clear4, 10);
        gIspInts.nIspInt4Cnt[10]++;
    }

    if (u4Status4 & (0x01 << 11))
    {
        HalIspClearInt(hal, &u4Clear4, 11);
        gIspInts.nIspInt4Cnt[11]++;
    }

    if (u4Status4 & (0x01 << 4))
    {
        HalIspClearInt(hal, &u4Clear4, 4);
        gIspInts.nIspInt4Cnt[4]++;
    }

    if (u4Status5 & (0x01 << 1))
    {
        HalIspClearInt(hal, &u4Clear5, 1);
        gIspInts.nIspInt5Cnt[1]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_WDMA0_HIT_LINE_CNT;
    }

    if (u4Status5 & (0x01 << 4))
    {
        HalIspClearInt(hal, &u4Clear5, 4);
        gIspInts.nIspInt5Cnt[4]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_WDMA1_HIT_LINE_CNT;
    }

    if (u4Status5 & (0x01 << 7))
    {
        HalIspClearInt(hal, &u4Clear5, 7);
        gIspInts.nIspInt5Cnt[7]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_WDMA2_HIT_LINE_CNT;
    }

    if (u4Status5 & (0x01 << 10))
    {
        HalIspClearInt(hal, &u4Clear5, 10);
        gIspInts.nIspInt5Cnt[10]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_WDMA3_HIT_LINE_CNT;
    }

    if (u4Status6 & (0x01 << 1))
    {
        HalIspClearInt(hal, &u4Clear6, 1);
        gIspInts.nIspInt6Cnt[1]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_WDMA4_HIT_LINE_CNT;
    }

    if (u4Status6 & (0x01 << 4))
    {
        HalIspClearInt(hal, &u4Clear6, 4);
        gIspInts.nIspInt6Cnt[4]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_WDMA5_HIT_LINE_CNT;
    }

    if (u4Status6 & (0x01 << 7))
    {
        HalIspClearInt(hal, &u4Clear6, 7);
        gIspInts.nIspInt6Cnt[7]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_WDMA6_HIT_LINE_CNT;
    }

    if (u4Status6 & (0x01 << 10))
    {
        HalIspClearInt(hal, &u4Clear6, 10);
        gIspInts.nIspInt6Cnt[10]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_WDMA7_HIT_LINE_CNT;
    }

    if (u4Status3 & (0x01 << 6))
    {
        HalIspClearInt(hal, &u4Clear3, 6);
        gIspInts.nIspInt3Cnt[6]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_OUT_DMA_LINE_CNT0_HIT;
    }

    if (u4Status3 & (0x01 << 7))
    {
        HalIspClearInt(hal, &u4Clear3, 7);
        gIspInts.nIspInt3Cnt[7]++;
    }

    if (u4Status3 & (0x01 << 5))
    {
        HalIspClearInt(hal, &u4Clear3, 5);
        gIspInts.nIspInt3Cnt[5]++;
    }

    if (u4Status5 & (0x01 << 0))
    {
        HalIspClearInt(hal, &u4Clear5, 0);
        gIspInts.nIspInt5Cnt[0]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_WDMA0_DONE;
    }

    if (u4Status5 & (0x01 << 3))
    {
        HalIspClearInt(hal, &u4Clear5, 3);
        gIspInts.nIspInt5Cnt[3]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_WDMA1_DONE;
    }

    if (u4Status5 & (0x01 << 6))
    {
        HalIspClearInt(hal, &u4Clear5, 6);
        gIspInts.nIspInt5Cnt[6]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_WDMA2_DONE;
    }

    if (u4Status5 & (0x01 << 9))
    {
        HalIspClearInt(hal, &u4Clear5, 9);
        gIspInts.nIspInt5Cnt[9]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_WDMA3_DONE;
    }

    if (u4Status3 & (0x01 << 4))
    {
        HalIspClearInt(hal, &u4Clear3, 4);
        gIspInts.nIspInt3Cnt[4]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_RDMA1_DONE;
    }

    if (u4Status & (0x01 << INT_P0_FIFO_FULL))
    {
        HalIspClearInt(hal, &u4Clear, INT_P0_FIFO_FULL);
        if (nIspFrameModeEn)
            g_nIspResetIpFlag = 0x180;
        else
            g_nIspResetIpFlag = 0x101;
        ISP_IrqResetIpFlag(hal, &g_nIspResetIpFlag);
        gIspInts.nIspIntCnt[INT_P0_FIFO_FULL]++;
        if (nIspFrameModeEn)
            nIspIsrResultWQ |= ISP_IRQ_WQ_P0_FIFO_FULL;
        if (IspLogGetEn() & 0x2)
            CamOsPrintf("ISP P0 FIFO FULL(%d)(%d)\n", u4LineCnt, u16ExtDmaLineCnt);
    }

    if (u4Status & (0x01 << INT_P1_FIFO_FULL))
    {
        HalIspClearInt(hal, &u4Clear, INT_P1_FIFO_FULL);
        if (nIspFrameModeEn)
            g_nIspResetIpFlag = 0x280;
        else
            g_nIspResetIpFlag = 0x212;
        ISP_IrqResetIpFlag(hal, &g_nIspResetIpFlag);
        gIspInts.nIspIntCnt[INT_P1_FIFO_FULL]++;
        if (nIspFrameModeEn)
            nIspIsrResultWQ |= ISP_IRQ_WQ_P1_FIFO_FULL;
        if (IspLogGetEn() & 0x2)
            CamOsPrintf("ISP P1 FIFO FULL\n");
    }

    if (u4Status & (0x01 << INT_P2_FIFO_FULL))
    {
        HalIspClearInt(hal, &u4Clear, INT_P2_FIFO_FULL);
        if (nIspFrameModeEn)
            g_nIspResetIpFlag = 0x480;
        else
            g_nIspResetIpFlag = 0x400;
        ISP_IrqResetIpFlag(hal, &g_nIspResetIpFlag);
        gIspInts.nIspIntCnt[INT_P2_FIFO_FULL]++;
        if (nIspFrameModeEn)
            nIspIsrResultWQ |= ISP_IRQ_WQ_P2_FIFO_FULL;
        if (IspLogGetEn() & 0x2)
            CamOsPrintf("ISP P2 FIFO FULL\n");
    }

    if (u4Status7 & (0x01 << 2))
    {
        HalIspClearInt(hal, &u4Clear7, 2);
        if (nIspFrameModeEn)
            g_nIspResetIpFlag = 0x880;
        else
            g_nIspResetIpFlag = 0x800;
        ISP_IrqResetIpFlag(hal, &g_nIspResetIpFlag);
        gIspInts.nIspInt7Cnt[2]++;
        if (nIspFrameModeEn)
            nIspIsrResultWQ |= ISP_IRQ_WQ_P3_FIFO_FULL;
        if (IspLogGetEn() & 0x2)
            CamOsPrintf("ISP P3 FIFO FULL\n");
    }

    if (u4Status2 & (0x01 << 6))
    {
        HalIspClearInt(hal, &u4Clear2, 6);
        gIspInts.nIspInt2Cnt[6]++;
    }

    if (u4Status2 & (0x01 << 7))
    {
        HalIspClearInt(hal, &u4Clear2, 7);
        gIspInts.nIspInt2Cnt[7]++;
    }

    if (u4Status2 & (0x01 << 8))
    {
        HalIspClearInt(hal, &u4Clear2, 8);
        gIspInts.nIspInt2Cnt[8]++;
    }

    if (u4Status3 & (0x01 << 1))
    {
        HalIspClearInt(hal, &u4Clear3, 1);
        gIspInts.nIspInt3Cnt[1]++;
    }

    if (u4Status3 & (0x01 << 2))
    {
        HalIspClearInt(hal, &u4Clear3, 2);
        gIspInts.nIspInt3Cnt[2]++;
    }

    if (u4Status3 & (0x01 << 0))
    {
        HalIspClearInt(hal, &u4Clear3, 0);
        gIspInts.nIspInt3Cnt[0]++;
        ISP_IrqUpdateTimeStamp(2, 0);
        ISP_IrqUpdateFrameIntervalInfo(2, 0, 0, INT_P0_ISPIF_VSYNC);
    }

    if (u4Status2 & (0x01 << 10))
    {
        HalIspClearInt(hal, &u4Clear2, 10);
        gIspInts.nIspInt2Cnt[10]++;
        ISP_IrqUpdateTimeStamp(1, 10);
        ISP_IrqUpdateFrameIntervalInfo(1, 10, 0, INT_P0_ISPIF_VSYNC);
    }

    if (u4Status2 & (0x01 << 12))
    {
        HalIspClearInt(hal, &u4Clear2, 12);
        gIspInts.nIspInt2Cnt[12]++;
    }

    if (u4Status2 & (0x01 << 11))
    {
        HalIspClearInt(hal, &u4Clear2, 11);
        g_nIspResetIpFlag = 0x1;
        ISP_IrqResetIpFlag(hal, &g_nIspResetIpFlag);
        gIspInts.nIspInt2Cnt[11]++;
        if (IspLogGetEn() & 0x2)
            CamOsPrintf("ISP ROT ERROR(%d)\n", ISP_ROTGetOutputLineCnt(hal));
    }

    if (u4Status4 & (0x01 << 9))
    {
        HalIspClearInt(hal, &u4Clear4, 9);
        gIspInts.nIspInt4Cnt[9]++;
        if (IspLogGetEn() & 0x2)
            CamOsPrintf("ISP AF DMA ERROR\n");
    }

    if (u4Status7 & (0x01 << 3))
    {
        HalIspClearInt(hal, &u4Clear7, 3);
        gIspInts.nIspInt7Cnt[3]++;
    }

    if (u4Status7 & (0x01 << 4))
    {
        HalIspClearInt(hal, &u4Clear7, 4);
        gIspInts.nIspInt7Cnt[4]++;
    }

    if (u4Status7 & (0x01 << 5))
    {
        HalIspClearInt(hal, &u4Clear7, 5);
        gIspInts.nIspInt7Cnt[5]++;
    }

    if (u4Status7 & (0x01 << 6))
    {
        HalIspClearInt(hal, &u4Clear7, 6);
        gIspInts.nIspInt7Cnt[6]++;
    }

    if (u4Status6 & (0x01 << 0))
    {
        HalIspClearInt(hal, &u4Clear6, 0);
        gIspInts.nIspInt6Cnt[0]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_WDMA4_DONE;
    }

    if (u4Status6 & (0x01 << 3))
    {
        HalIspClearInt(hal, &u4Clear6, 3);
        gIspInts.nIspInt6Cnt[3]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_WDMA5_DONE;
    }

    if (u4Status6 & (0x01 << 6))
    {
        HalIspClearInt(hal, &u4Clear6, 6);
        gIspInts.nIspInt6Cnt[6]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_WDMA6_DONE;
    }

    if (u4Status6 & (0x01 << 9))
    {
        HalIspClearInt(hal, &u4Clear6, 9);
        gIspInts.nIspInt6Cnt[9]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_WDMA7_DONE;
    }

    HalIspMaskClear1(hal, u4Clear);
    HalIspMaskClear2(hal, u4Clear2);
    HalIspMaskClear3(hal, u4Clear3);
    HalIspMaskClear4(hal, u4Clear4);
    HalIspMaskClear5(hal, u4Clear5);
    HalIspMaskClear6(hal, u4Clear6);
    HalIspMaskClear7(hal, u4Clear7);

    return nIspIsrResultWQ;
}

int HalIsp_ShowInts(char *sBuf, u32 nStrLen)
{
    int iFilled = 0;
    char *sStr = sBuf;
    int i;

    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "frame_count", gIspInts.nFrameCount);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d us\n", "frame interval", gtIspFrameIntervalInfo[0][INT_P0_ISPIF_VSYNC].u32FrameIntervalNanoSec / 1000);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "P0 VIF FS Rising", gIspInts.nIspIntCnt[INT_P0_VIF_FS_RISING]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "P0_FIFO_FULL", gIspInts.nIspIntCnt[INT_P0_FIFO_FULL]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "P1_FIFO_FULL", gIspInts.nIspIntCnt[INT_P1_FIFO_FULL]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "P2_FIFO_FULL", gIspInts.nIspIntCnt[INT_P2_FIFO_FULL]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "P0_VS_ERR", gIspInts.nIspIntCnt[INT_P0_VSYNC_ERR]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "P1_VS_ERR", gIspInts.nIspIntCnt[INT_P1_VSYNC_ERR]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "ISP1_START", gIspInts.nIspInt7Cnt[3]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "ISP1_DONE", gIspInts.nIspInt7Cnt[4]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "ISP1_IN_HIT", gIspInts.nIspInt7Cnt[5]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "ISP1_OUT_HIT", gIspInts.nIspInt7Cnt[6]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d, %02d.%06u, %u\n", "ISPIF_VSYNC", gIspInts.nIspIntCnt[INT_P0_ISPIF_VSYNC], gtIspIrqTS[0].ts[INT_P0_ISPIF_VSYNC].nSec % 100, gtIspIrqTS[0].ts[INT_P0_ISPIF_VSYNC].nNanoSec / 1000, gIspIrqLineCnt[0][INT_P0_ISPIF_VSYNC]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d, %02d.%06u, %u\n", "AE_DONE    ", gIspInts.nIspInt4Cnt[1], gtIspIrqTS[3].ts[1].nSec % 100, gtIspIrqTS[3].ts[1].nNanoSec / 1000, gIspIrqLineCnt[3][1]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d us\n", "AE_DONE period", gtIspFrameIntervalInfo[3][1].u32FrameIntervalNanoSec / 1000);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "AWB_DONE", gIspInts.nIspInt4Cnt[3]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t\t: %d\n", "AF_DONE", gIspInts.nIspInt4Cnt[7]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "AF_DMA_ERR", gIspInts.nIspInt4Cnt[9]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t\t: %d\n", "AF_ROW_DONE", gIspInts.nIspInt4Cnt[8]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "MLOAD_DONE", gIspInts.nIspInt4Cnt[0]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t: %d, %02d.%06u\n", "SW_INT_OUTPUT_DONE    ", gIspInts.nIspInt2Cnt[14], gtIspIrqTS[1].ts[14].nSec % 100, gtIspIrqTS[1].ts[14].nNanoSec / 1000);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t: %d us\n", "OUTPUT_DONE period", gtIspFrameIntervalInfo[1][14].u32FrameIntervalNanoSec / 1000);
    if (nIspFrameModeEn)
    {
        for (i = 0; i < 32; i++)
        {
            if ((nIspChMap >> i) & 0x1)
                iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "\t%s%d\t\t\t: %d (%d us)\n", "CH", i, nIspFrameDoneIntCnt[i], nIspFrameDonePeriod[i]);
        }
    }
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d, %02d.%06u\n", "ISP_IDLE", gIspInts.nIspIntCnt[INT_ISP_BUSY_FALLING_EDGE], gtIspIrqTS[0].ts[INT_ISP_BUSY_FALLING_EDGE].nSec % 100, gtIspIrqTS[0].ts[INT_ISP_BUSY_FALLING_EDGE].nNanoSec / 1000);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d us\n", "ISP BUSY period", gtIspFrameIntervalInfo[0][INT_ISP_BUSY_FALLING_EDGE].u32FrameIntervalNanoSec / 1000);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "RDMA0_DONE", gIspInts.nIspInt3Cnt[3]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "RDMA1_DONE", gIspInts.nIspInt3Cnt[4]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA0_DONE", gIspInts.nIspInt5Cnt[0]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA1_DONE", gIspInts.nIspInt5Cnt[3]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA2_DONE", gIspInts.nIspInt5Cnt[6]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA3_DONE", gIspInts.nIspInt5Cnt[9]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA4_DONE", gIspInts.nIspInt6Cnt[0]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA5_DONE", gIspInts.nIspInt6Cnt[3]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA6_DONE", gIspInts.nIspInt6Cnt[6]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA7_DONE", gIspInts.nIspInt6Cnt[9]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA0_LINE_HIT", gIspInts.nIspInt5Cnt[1]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA1_LINE_HIT", gIspInts.nIspInt5Cnt[4]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA2_LINE_HIT", gIspInts.nIspInt5Cnt[7]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA3_LINE_HIT", gIspInts.nIspInt5Cnt[10]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t: %d\n", "WDMA420_LINE_HIT", gIspInts.nIspInt3Cnt[6]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t: %d\n", "WDMA420_DONE_HIT", gIspInts.nIspInt3Cnt[7]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA420_DONE", gIspInts.nIspInt3Cnt[5]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t: %d\n", "RGBIR_HISTO_DONE", gIspInts.nIspInt4Cnt[10]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "AWB_ROW_DONE", gIspInts.nIspInt4Cnt[4]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t: %d\n", "WDR_DONE", gIspInts.nIspInt4Cnt[11]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "HDR_FRAME_DONE", gIspInts.nIspInt2Cnt[8]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t: %d, %02d.%06u\n", "3DNR0_FRAME_DONE", gIspInts.nIspInt3Cnt[0], gtIspIrqTS[2].ts[0].nSec % 100, gtIspIrqTS[2].ts[0].nNanoSec / 1000);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t: %d us\n", "3DNR0_FRAME_DONE period", gtIspFrameIntervalInfo[2][0].u32FrameIntervalNanoSec / 1000);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "ROT_FRAME_DONE", gIspInts.nIspInt2Cnt[10]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "NE_DONE", gIspInts.nIspInt2Cnt[12]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t: %d us\n", "ROT_FRAME_DONE period", gtIspFrameIntervalInfo[1][10].u32FrameIntervalNanoSec / 1000);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "ROT_ERR_TRIG", gIspInts.nIspInt2Cnt[11]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "\n");
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s", "ISPIF_VSYNC :");
    for (i = 0; i < 16; i++)
        iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%d, ", gIspIrqLineCntStats[0][INT_P0_ISPIF_VSYNC][i]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "\n");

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
