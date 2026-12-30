#include "../pub/infinity6e_reg_isp_3dnr0.h"
#include "../pub/infinity6e_reg_isp_3dnr2.h"
#include "../pub/infinity6e_reg_isp_3dnr3.h"
#include "../pub/infinity6e_reg_isp_3dnr4.h"
#include "../pub/infinity6e_reg_isp_3dnr5.h"
#include "../pub/infinity6e_reg_isp_af.h"
#include "../pub/infinity6e_reg_isp_af1.h"
#include "../pub/infinity6e_reg_isp_alsc.h"
#include "../pub/infinity6e_reg_isp_bnr.h"
#include "../pub/infinity6e_reg_isp_bpfc.h"
#include "../pub/infinity6e_reg_isp_ci.h"
#include "../pub/infinity6e_reg_isp_ct_spk.h"
#include "../pub/infinity6e_reg_isp_decomp.h"
#include "../pub/infinity6e_reg_isp_dma_fbc.h"
#include "../pub/infinity6e_reg_isp_dma0.h"
#include "../pub/infinity6e_reg_isp_dma1.h"
#include "../pub/infinity6e_reg_isp_dma420.h"
#include "../pub/infinity6e_reg_isp_dpc.h"
#include "../pub/infinity6e_reg_isp_gain0.h"
#include "../pub/infinity6e_reg_isp_gain1.h"
#include "../pub/infinity6e_reg_isp_gnr0.h"
#include "../pub/infinity6e_reg_isp_gnr1.h"
#include "../pub/infinity6e_reg_isp_hdr.h"
#include "../pub/infinity6e_reg_isp_log.h"
#include "../pub/infinity6e_reg_isp_lsc.h"
#include "../pub/infinity6e_reg_isp_mload.h"
#include "../pub/infinity6e_reg_isp_pxl0.h"
#include "../pub/infinity6e_reg_isp_pxl1.h"
#include "../pub/infinity6e_reg_isp_rgbir.h"
#include "../pub/infinity6e_reg_isp_rot.h"
#include "../pub/infinity6e_reg_isp_shp.h"
#include "../pub/infinity6e_reg_isp_sta.h"
#include "../pub/infinity6e_reg_isp_wdr0.h"
#include "../pub/infinity6e_reg_isp_wdr1.h"
#include "../pub/infinity6e_reg_isp_yee0.h"
#include "../pub/infinity6e_reg_isp_yee1.h"
#include "../pub/infinity6e_reg_isp_yee2.h"
#include "../pub/infinity6e_reg_isp_yuv.h"
#include "../pub/infinity6e_reg_isp0.h"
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
void HalIspMaskClear1(ISP_HAL_HANDLE hnd, u32 clear);
void HalIspMaskClear2(ISP_HAL_HANDLE hnd, u32 clear);
void HalIspMaskClear3(ISP_HAL_HANDLE hnd, u32 clear);
void HalIspMaskClear4(ISP_HAL_HANDLE hnd, u32 clear);
void HalIspMaskClear5(ISP_HAL_HANDLE hnd, u32 clear);
void HalIspMaskInt1(ISP_HAL_HANDLE hnd, u32 mask);
void HalIspMaskInt2(ISP_HAL_HANDLE hnd, u32 mask);
void HalIspMaskInt3(ISP_HAL_HANDLE hnd, u32 mask);
void HalIspMaskInt4(ISP_HAL_HANDLE hnd, u32 mask);
void HalIspMaskInt5(ISP_HAL_HANDLE hnd, u32 mask);
void HalIspClearInt(ISP_HAL_HANDLE hnd, volatile u32 *clear, ISP_INT_STATUS int_num);
void HalIspClearIntAll(ISP_HAL_HANDLE hnd);
void HalIspEnableIrq(ISP_HAL_HANDLE hnd, u32 u32GroupId, u32 mask, u32 u32Enable);
void HalIspCheckIrq(ISP_HAL_HANDLE hnd, u32 u32GroupId, u32 mask, u32 *pStatus);
void HalIspEnableIrqMapTable(ISP_HAL_HANDLE hnd, IspIrqMode_e eMode, u32 u32Enable);
int HalIspCheckIrqMapTable(ISP_HAL_HANDLE hnd, IspIrqMode_e eMode, IspIrqStatus_e *eStatus, u32 u32Status1, u32 u32Status2);
void HalIsp_SetSensorFrameCount(u32 nFrame);
u32 HalIsp_GetSensorFrameCount(void);
int ISP_IrqUpdateTimeStamp(unsigned int nIrqGroup, unsigned int nIrqId);
void ISP_IrqUpdateFrameIntervalInfo(unsigned int nIrqEndGroup, unsigned int nIrqEndId, unsigned int nIrqStartGroup, unsigned int nIrqStartId);
int ISP_IrqUpdateLineCnt(unsigned int nIrqGroup, unsigned int nIrqId, u32 u32LineCnt);
int ISP_IrqUpdateLineHitCnt(unsigned int nIrqGroup, unsigned int nIrqId, u32 u32LineCnt);
int ISP_IrqRotProcFramePeriod(ISP_HAL_HANDLE hnd);
void ISP_IrqClearCounter(void);
u32 ISP_GetIrqFrameDoneCount(u32 nCh);
void ISP_SetIrqResetIpStatus(u32 nStatus);
u32 ISP_GetIrqResetIpStatus(void);
int ISP_IrqResetIpFlag(ISP_HAL_HANDLE hal, u32 *pResetFlag);
u32 HalIspIsr(ISP_HAL_HANDLE hal, u32 *pu32IspIsrParamWQ, IspIrqMode_e eMode, IspIrqStatus_e *eStatus);
int HalIsp_ShowInts(char *sBuf, u32 nStrLen);
unsigned int HalIsp_GetIrqsCnt(unsigned int nId);

static volatile volatile u32 u4DefDisable[5] = {0x2A3F, 0xB2FF, 0xFE86, 0xF974, 0xFF24};

void HalIspDisableInt(ISP_HAL_HANDLE hnd)
{
    int iVar1;

    iVar1 = *(volatile int *)hnd;
    *(volatile u8 *)(iVar1 + 0xa0) |= 0xff;
    *(volatile u8 *)(iVar1 + 0xa1) |= 0xff;
    iVar1 = *(volatile int *)hnd;
    *(volatile u8 *)(iVar1 + 0xb0) |= 0xff;
    *(volatile u8 *)(iVar1 + 0xb1) |= 0xff;
    iVar1 = *(volatile int *)hnd;
    *(volatile u8 *)(iVar1 + 0xc0) |= 0xff;
    *(volatile u8 *)(iVar1 + 0xc1) = *(volatile u8 *)(iVar1 + 0xc1) | 7;
    iVar1 = *(volatile int *)hnd;
    *(volatile u8 *)(iVar1 + 0xd0) |= 0xff;
    *(volatile u8 *)(iVar1 + 0xd1) = *(volatile u8 *)(iVar1 + 0xd1) | 0xf;
    iVar1 = *(volatile int *)hnd;
    *(volatile u8 *)(iVar1 + 0xe0) |= 0xff;
    *(volatile u8 *)(iVar1 + 0xe1) = *(volatile u8 *)(iVar1 + 0xe1) | 1;
}

void HalIspEnableInt(ISP_HAL_HANDLE hnd)
{
    u32 uVar1;
    int iVar2;
    u32 uVar3;

    *(volatile short *)(*(volatile int *)hnd + 0xa0) = (short)u4DefDisable[0];
    *(volatile short *)(*(volatile int *)hnd + 0xb0) = (short)u4DefDisable[1];
    uVar1 = u4DefDisable[2];
    iVar2 = *(volatile int *)hnd;
    *(volatile s8 *)(iVar2 + 0xc0) = (s8)u4DefDisable[2];
    *(volatile u8 *)(iVar2 + 0xc1) = *(volatile u8 *)(iVar2 + 0xc1) & 0xf8 | (u8)((uVar1 << 0x15) >> 0x1d);
    uVar1 = u4DefDisable[3];
    iVar2 = *(volatile int *)hnd;
    *(volatile s8 *)(iVar2 + 0xd0) = (s8)u4DefDisable[3];
    *(volatile u8 *)(iVar2 + 0xd1) = *(volatile u8 *)(iVar2 + 0xd1) & 0xf0 | (u8)((uVar1 << 0x14) >> 0x1c);
    uVar1 = u4DefDisable[4];
    iVar2 = *(volatile int *)hnd;
    *(volatile s8 *)(iVar2 + 0xe0) = (s8)u4DefDisable[4];
    *(volatile u8 *)(iVar2 + 0xe1) = *(volatile u8 *)(iVar2 + 0xe1) & 0xfe | (u8)((uVar1 << 0x17) >> 0x1f);
    *(volatile u16 *)(*(volatile int *)hnd + 0xa8) = ~(u16)u4DefDisable[0];
    *(volatile u16 *)(*(volatile int *)hnd + 0xb8) = ~(u16)u4DefDisable[1];
    iVar2 = *(volatile int *)hnd;
    uVar3 = ~u4DefDisable[2];
    *(volatile s8 *)(iVar2 + 200) = (s8)uVar3;
    *(volatile u8 *)(iVar2 + 0xc9) = (u8)((uVar3 << 0x15) >> 0x1d) | *(volatile u8 *)(iVar2 + 0xc9) & 0xf8;
    iVar2 = *(volatile int *)hnd;
    uVar3 = ~u4DefDisable[3];
    *(volatile s8 *)(iVar2 + 0xd8) = (s8)uVar3;
    *(volatile u8 *)(iVar2 + 0xd9) = (u8)((uVar3 << 0x14) >> 0x1c) | *(volatile u8 *)(iVar2 + 0xd9) & 0xf0;
    iVar2 = *(volatile int *)hnd;
    uVar3 = ~u4DefDisable[4];
    *(volatile s8 *)(iVar2 + 0xe8) = (s8)uVar3;
    *(volatile u8 *)(iVar2 + 0xe9) = (u8)((uVar3 << 0x17) >> 0x1f) | *(volatile u8 *)(iVar2 + 0xe9) & 0xfe;
}

void HalIspMaskIntAll(ISP_HAL_HANDLE hnd)
{
    int iVar1;
    u32 uVar2;

    iVar1 = *(volatile int *)hnd;
    *(volatile u8 *)(iVar1 + 0xa0) |= 0xff;
    *(volatile u8 *)(iVar1 + 0xa1) |= 0xff;
    iVar1 = *(volatile int *)hnd;
    *(volatile u8 *)(iVar1 + 0xb0) |= 0xff;
    *(volatile u8 *)(iVar1 + 0xb1) |= 0xff;
    iVar1 = *(volatile int *)hnd;
    *(volatile u8 *)(iVar1 + 0xc0) |= 0xff;
    *(volatile u8 *)(iVar1 + 0xc1) = *(volatile u8 *)(iVar1 + 0xc1) | 7;
    iVar1 = *(volatile int *)hnd;
    *(volatile u8 *)(iVar1 + 0xd0) |= 0xff;
    *(volatile u8 *)(iVar1 + 0xd1) = *(volatile u8 *)(iVar1 + 0xd1) | 0xf;
    iVar1 = *(volatile int *)hnd;
    *(volatile u8 *)(iVar1 + 0xe0) |= 0xff;
    *(volatile u8 *)(iVar1 + 0xe1) = *(volatile u8 *)(iVar1 + 0xe1) | 1;
    *(volatile u16 *)(*(volatile int *)hnd + 0xa8) = ~(u16)u4DefDisable[0];
    *(volatile u16 *)(*(volatile int *)hnd + 0xb8) = ~(u16)u4DefDisable[1];
    iVar1 = *(volatile int *)hnd;
    uVar2 = ~u4DefDisable[2];
    *(volatile s8 *)(iVar1 + 200) = (s8)uVar2;
    *(volatile u8 *)(iVar1 + 0xc9) = (u8)((uVar2 << 0x15) >> 0x1d) | *(volatile u8 *)(iVar1 + 0xc9) & 0xf8;
    iVar1 = *(volatile int *)hnd;
    uVar2 = ~u4DefDisable[3];
    *(volatile s8 *)(iVar1 + 0xd8) = (s8)uVar2;
    *(volatile u8 *)(iVar1 + 0xd9) = (u8)((uVar2 << 0x14) >> 0x1c) | *(volatile u8 *)(iVar1 + 0xd9) & 0xf0;
    iVar1 = *(volatile int *)hnd;
    uVar2 = ~u4DefDisable[4];
    *(volatile s8 *)(iVar1 + 0xe8) = (s8)uVar2;
    *(volatile u8 *)(iVar1 + 0xe9) = (u8)((uVar2 << 0x17) >> 0x1f) | *(volatile u8 *)(iVar1 + 0xe9) & 0xfe;
}

u32 HalIspGetIntStatus1(ISP_HAL_HANDLE hnd)
{
    return (u32)*(volatile u16 *)(*(volatile int *)hnd + 0xac) & ~(u32)*(volatile u16 *)(*(volatile int *)hnd + 0xa0);
}

u32 HalIspGetIntStatus2(ISP_HAL_HANDLE hnd)
{
    return (u32)*(volatile u16 *)(*(volatile int *)hnd + 0xbc) & ~(u32)*(volatile u16 *)(*(volatile int *)hnd + 0xb0);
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

void HalIspMaskClear1(ISP_HAL_HANDLE hnd, u32 clear)
{
    *(volatile u16 *)(*(volatile int *)hnd + 0xa8) = *(volatile u16 *)(*(volatile int *)hnd + 0xa8) | (u16)clear;
}

void HalIspMaskClear2(ISP_HAL_HANDLE hnd, u32 clear)
{
    *(volatile u16 *)(*(volatile int *)hnd + 0xb8) = *(volatile u16 *)(*(volatile int *)hnd + 0xb8) | (u16)clear;
}

void HalIspMaskClear3(ISP_HAL_HANDLE hnd, u32 clear)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    handle->isp0_cfg->reg_c_irq_clr3 |= (u16)clear;
}

void HalIspMaskClear4(ISP_HAL_HANDLE hnd, u32 clear)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    handle->isp0_cfg->reg_c_irq_clr4 |= (u16)clear;
}

void HalIspMaskClear5(ISP_HAL_HANDLE hnd, u32 clear)
{
    isp_hal_handle *handle = (isp_hal_handle *)hnd;

    handle->isp0_cfg->reg_c_irq_clr5 |= (u16)clear;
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

void HalIspClearInt(ISP_HAL_HANDLE hnd, volatile u32 *clear, ISP_INT_STATUS int_num)
{
    *clear |= (0x01 << int_num);
}

void HalIspClearIntAll(ISP_HAL_HANDLE hnd)
{
    int iVar1;

    *(volatile u16 *)(*(volatile int *)hnd + 0xa0) = *(volatile u16 *)(*(volatile int *)hnd + 0xa8);
    iVar1 = *(volatile int *)hnd;
    *(volatile u8 *)(iVar1 + 0xa8) = 0;
    *(volatile u8 *)(iVar1 + 0xa9) = 0;
    *(volatile u16 *)(*(volatile int *)hnd + 0xb0) = *(volatile u16 *)(*(volatile int *)hnd + 0xb8);
    iVar1 = *(volatile int *)hnd;
    *(volatile u8 *)(iVar1 + 0xb8) = 0;
    *(volatile u8 *)(iVar1 + 0xb9) = 0;
    iVar1 = *(volatile int *)hnd;
    *(volatile u8 *)(iVar1 + 0xc0) = *(volatile u8 *)(iVar1 + 200);
    *(volatile u8 *)(iVar1 + 0xc1) = *(volatile u8 *)(iVar1 + 0xc1) & 0xf8 | *(volatile u8 *)(iVar1 + 0xc9) & 7;
    iVar1 = *(volatile int *)hnd;
    *(volatile u8 *)(iVar1 + 200) = 0;
    *(volatile u8 *)(iVar1 + 0xc9) = *(volatile u8 *)(iVar1 + 0xc9) & 0xf8;
    iVar1 = *(volatile int *)hnd;
    *(volatile u8 *)(iVar1 + 0xd0) = *(volatile u8 *)(iVar1 + 0xd8);
    *(volatile u8 *)(iVar1 + 0xd1) = *(volatile u8 *)(iVar1 + 0xd1) & 0xf0 | *(volatile u8 *)(iVar1 + 0xd9) & 0xf;
    iVar1 = *(volatile int *)hnd;
    *(volatile u8 *)(iVar1 + 0xd8) = 0;
    *(volatile u8 *)(iVar1 + 0xd9) = *(volatile u8 *)(iVar1 + 0xd9) & 0xf0;
}

void HalIspEnableIrq(ISP_HAL_HANDLE hnd, u32 u32GroupId, u32 mask, u32 u32Enable)
{
    int iVar1;
    u8 bVar2;
    u16 uVar3;
    u32 uVar4;

    uVar3 = mask;
    switch (u32GroupId)
    {
        case 0:
            iVar1 = *(volatile int *)hnd;
            if (u32Enable != 0)
            {
                uVar3 = *(volatile u16 *)(iVar1 + 0xa0) & ~uVar3;
            }
            else
                uVar3 = uVar3 | *(volatile u16 *)(iVar1 + 0xa0);
            *(volatile u16 *)(iVar1 + 0xa0) = uVar3;
            return;
        case 1:
            iVar1 = *(volatile int *)hnd;
            if (u32Enable == 0)
            {
                uVar3 = uVar3 | *(volatile u16 *)(iVar1 + 0xb0);
            }
            else
                uVar3 = *(volatile u16 *)(iVar1 + 0xb0) & ~uVar3;
            *(volatile u16 *)(iVar1 + 0xb0) = uVar3;
            return;
        case 2:
            iVar1 = *(volatile int *)hnd;
            if (u32Enable == 0)
            {
                uVar4 = mask & 0xffff | (u32)*(volatile u8 *)(iVar1 + 0xc0) | (*(volatile u8 *)(iVar1 + 0xc1) & 7) << 8;
                *(volatile s8 *)(iVar1 + 0xc0) = (s8)uVar4;
                bVar2 = (u8)((uVar4 << 0x15) >> 0x1d) | *(volatile u8 *)(iVar1 + 0xc1) & 0xf8;
            }
            else
            {
                uVar4 = ((u32)*(volatile u8 *)(iVar1 + 0xc0) | (*(volatile u8 *)(iVar1 + 0xc1) & 7) << 8) & ~(mask & 0xffff);
                *(volatile s8 *)(iVar1 + 0xc0) = (s8)uVar4;
                bVar2 = *(volatile u8 *)(iVar1 + 0xc1) & 0xf8 | (u8)(uVar4 >> 8);
            }
            *(volatile u8 *)(iVar1 + 0xc1) = bVar2;
            return;
        case 3:
            iVar1 = *(volatile int *)hnd;
            if (u32Enable == 0)
            {
                uVar4 = mask & 0xffff | (u32)*(volatile u8 *)(iVar1 + 0xd0) | (*(volatile u8 *)(iVar1 + 0xd1) & 0xf) << 8;
                *(volatile s8 *)(iVar1 + 0xd0) = (s8)uVar4;
                bVar2 = (u8)((uVar4 << 0x14) >> 0x1c) | *(volatile u8 *)(iVar1 + 0xd1) & 0xf0;
            }
            else
            {
                uVar4 = ((u32)*(volatile u8 *)(iVar1 + 0xd0) | (*(volatile u8 *)(iVar1 + 0xd1) & 0xf) << 8) & ~(mask & 0xffff);
                *(volatile s8 *)(iVar1 + 0xd0) = (s8)uVar4;
                bVar2 = *(volatile u8 *)(iVar1 + 0xd1) & 0xf0 | (u8)(uVar4 >> 8);
            }
            *(volatile u8 *)(iVar1 + 0xd1) = bVar2;
            return;
        case 4:
            iVar1 = *(volatile int *)hnd;
            if (u32Enable == 0)
            {
                uVar4 = mask & 0xffff | (u32)*(volatile u8 *)(iVar1 + 0xe0) | (*(volatile u8 *)(iVar1 + 0xe1) & 1) << 8;
                *(volatile s8 *)(iVar1 + 0xe0) = (s8)uVar4;
                bVar2 = (u8)((uVar4 << 0x17) >> 0x1f) | *(volatile u8 *)(iVar1 + 0xe1) & 0xfe;
            }
            else
            {
                uVar4 = ((u32)*(volatile u8 *)(iVar1 + 0xe0) | (*(volatile u8 *)(iVar1 + 0xe1) & 1) << 8) & ~(mask & 0xffff);
                *(volatile s8 *)(iVar1 + 0xe0) = (s8)uVar4;
                bVar2 = *(volatile u8 *)(iVar1 + 0xe1) & 0xfe | (u8)(uVar4 >> 8);
            }
            *(volatile u8 *)(iVar1 + 0xe1) = bVar2;
    }
}

void HalIspCheckIrq(ISP_HAL_HANDLE hnd, u32 u32GroupId, u32 mask, u32 *pStatus)
{
    u32 uVar1;

    switch (u32GroupId)
    {
        case 0:
            uVar1 = HalIspGetIntStatus1(hnd);
            break;
        case 1:
            uVar1 = HalIspGetIntStatus2(hnd);
            break;
        case 2:
            uVar1 = HalIspGetIntStatus3(hnd);
            break;
        case 3:
            uVar1 = HalIspGetIntStatus4(hnd);
            break;
        case 4:
            uVar1 = HalIspGetIntStatus5(hnd);
            break;
        default:
            *pStatus = 0;
            return;
    }
    *pStatus = mask & uVar1;
}

IspIsrStatis_t gIspInts;
static u32 nIspFrameDoneIntCnt[4];
static u32 nIspFrameDonePeriod[4];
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

int HalIspCheckIrqMapTable(ISP_HAL_HANDLE hnd, IspIrqMode_e eMode, IspIrqStatus_e *eStatus, u32 u32Status1, u32 u32Status2)
{
    u32 u32Status = 0;
    u32 i;

    *eStatus = E_ISP_IRQ_NONE;
    for (i = 0; i < sizeof(tHalIspIrqMapTable) / sizeof(IspIsrMap_t); i++)
    {
        if (tHalIspIrqMapTable[i].u32IrqMode == eMode)
        {
            HalIspCheckIrq(hnd, tHalIspIrqMapTable[i].u32IrqGroup, tHalIspIrqMapTable[i].u32IrqMask, &u32Status);
            if (u32Status1 & tHalIspIrqMapTable[i].u32IrqMask)
                *eStatus |= E_ISP_IRQ_FRAMEDONE;
            if (u32Status1 & (0x01 << INT_P0_ISPIF_VSYNC))
                *eStatus |= E_ISP_IRQ_VSYNC;
            if ((u32Status1 & ((0x01 << INT_P0_FIFO_FULL) | (0x01 << INT_P1_FIFO_FULL))) || (u32Status2 & (0x01 << 11)))
            {
                if (!nIspFrameModeEn)
                    *eStatus |= E_ISP_IRQ_FRAMEDROP;
            }
            return 0;
        }
    }
    return -1;
}


static u32 gnSensorFrameCount;
void HalIsp_SetSensorFrameCount(u32 nFrame)
{
    gnSensorFrameCount = nFrame;
}

u32 HalIsp_GetSensorFrameCount(void)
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

u32 gIspIrqLineCnt[5][16];
u32 gIspIrqLineCntStats[5][16][16];

int ISP_IrqUpdateLineCnt(unsigned int nIrqGroup, unsigned int nIrqId, u32 u32LineCnt)
{
    if (nIrqGroup < 5 && nIrqId < ISP_INT_MAX)
    {
        gIspIrqLineCnt[nIrqGroup][nIrqId] = u32LineCnt;
        return 0;
    }
    return -1;
}

int ISP_IrqUpdateLineHitCnt(unsigned int nIrqGroup, unsigned int nIrqId, u32 u32LineCnt)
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

    ISP_FRAME_INTERVAL_INFO_T (*paIVar3) [16];
    volatile u32 *puVar4;
    IspIsrStatis_t *pIVar5;
    paIVar3 = gtIspFrameIntervalInfo;
    pIVar5 = &gIspInts;
    for (iVar1 = 0; iVar1 < 0x10; iVar1++)
    {
        ((ISP_FRAME_INTERVAL_INFO_T *)&(*paIVar3)[0].u32FrameIntervalNanoSec)->u32FrameIntervalNanoSec = 0;
        (*paIVar3)[0].u32PrevTickNanoSec = 0;
        paIVar3 = (ISP_FRAME_INTERVAL_INFO_T (*) [16])((int)paIVar3 + 8);
        pIVar5->nIspIntCnt[0] = 0;
        pIVar5 = (IspIsrStatis_t *)(pIVar5->nIspIntCnt + 1);
    }
    puVar4 = gIspInts.nIspInt2Cnt;
    for (iVar1 = 0; iVar1 < 0x80; iVar1 += 8)
    {
        *(volatile u32 *)((int)&gtIspFrameIntervalInfo[1][0].u32FrameIntervalNanoSec + iVar1) = 0;
        *puVar4 = 0;
        *(volatile u32 *)((int)&gtIspFrameIntervalInfo[1][0].u32PrevTickNanoSec + iVar1) = 0;
        puVar4 = puVar4 + 1;
    }
    puVar4 = gIspInts.nIspInt3Cnt;
    for (iVar1 = 0; iVar1 < 0x80; iVar1 += 8)
    {
        *(volatile u32 *)((int)&gtIspFrameIntervalInfo[2][0].u32FrameIntervalNanoSec + iVar1) = 0;
        *puVar4 = 0;
        *(volatile u32 *)((int)&gtIspFrameIntervalInfo[2][0].u32PrevTickNanoSec + iVar1) = 0;
        puVar4 = puVar4 + 1;
    }
    puVar4 = gIspInts.nIspInt4Cnt;
    for (iVar1 = 0; iVar1 < 0x80; iVar1 += 8)
    {
        *(volatile u32 *)((int)&gtIspFrameIntervalInfo[3][0].u32FrameIntervalNanoSec + iVar1) = 0;
        *puVar4 = 0;
        *(volatile u32 *)((int)&gtIspFrameIntervalInfo[3][0].u32PrevTickNanoSec + iVar1) = 0;
        puVar4 = puVar4 + 1;
    }
    puVar4 = gIspInts.nIspInt5Cnt;
    for (iVar1 = 0; iVar1 < 0x80; iVar1 += 8)
    {
        *(volatile u32 *)((int)&gtIspFrameIntervalInfo[4][0].u32FrameIntervalNanoSec + iVar1) = 0;
        *puVar4 = 0;
        *(volatile u32 *)((int)&gtIspFrameIntervalInfo[4][0].u32PrevTickNanoSec + iVar1) = 0;
        puVar4 = puVar4 + 1;
    }
    nIspFrameDoneIntCnt[0] = 0;
    nIspFrameDoneIntCnt[1] = 0;
    nIspFrameDoneIntCnt[2] = 0;
    nIspFrameDoneIntCnt[3] = 0;
}

u32 ISP_GetIrqFrameDoneCount(u32 nCh)
{
    return nIspFrameDoneIntCnt[nCh];
}

u32 g_nIspResetIpFlag;
static u32 g_nIsIrqResetedIp;

void ISP_SetIrqResetIpStatus(u32 nStatus)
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


u32 HalIspIsr(ISP_HAL_HANDLE hal, u32 *pu32IspIsrParamWQ, IspIrqMode_e eMode, IspIrqStatus_e *eStatus)
{
    u32 uVar1;
    u16 uVar2;
    u16 uVar3;
    u16 uVar4;
    u16 uVar5;
    u32 uVar6;
    u32 uVar7;
    u32 uVar8;
    u32 uVar9;
    u32 uVar10;
    u32 u32LineCnt;
    u32 uVar11;
    u32 uVar12;
    bool bVar13;
    u32 local_54;
    u32 local_50;
    u32 local_4c;
    u32 local_48;
    u32 local_44;

    local_54 = 0;
    local_4c = 0;
    local_48 = 0;
    local_44 = 0;
    uVar6 = HalIspGetIntStatus1(hal);
    uVar7 = HalIspGetIntStatus2(hal);
    uVar8 = HalIspGetIntStatus3(hal);
    uVar9 = HalIspGetIntStatus4(hal);
    uVar10 = HalIspGetIntStatus5(hal);
    u32LineCnt = ISP_GetDbgInputLineCnt(hal);
    uVar2 = ISP_GetFifoMaxValid(hal,ISP_DMA_PIPE0);
    uVar3 = HalIsp_ExtWdmaGetLineCnt(hal);
    uVar4 = ISP_GetDebugFenceID(hal,0);
    uVar5 = ISP_GetDebugFenceID(hal,1);
    nIspFrameModeEn = ISP_GetDebugFenceID(hal,6);
    nIspChMap = ISP_GetDebugFenceID(hal,7);
    HalIspCheckIrqMapTable(hal, eMode, eStatus, uVar6, uVar7);
    uVar11 = 0;
    if (uVar6 & 0x1000)
    {
        local_54 = 0x1000;
        gIspInts.nIspIntCnt[0xc] = gIspInts.nIspIntCnt[0xc] + 1;
        ISP_IrqUpdateTimeStamp(0,0xc);
        ISP_IrqUpdateFrameIntervalInfo(0,0xc,0,0xc);
        gIspIrqLineCnt[0][0xc] = u32LineCnt;
        ISP_IrqUpdateLineHitCnt(0,0xc,u32LineCnt);
        gnSensorFrameCount = gIspInts.nFrameCount + 1;
        gIspInts.nFrameCount = gnSensorFrameCount;
        uVar11 = IspLogGetEn();
        if (uVar11 & 0x8)
            CamOsPrintf("\nFS(%d)(%d)(%d)\n",uVar2,uVar4,uVar5);
        uVar11 = IspLogGetEn();
        if (uVar11 & 0x4)
            IspLogPrintTimeStamp("iFS\n");
        uVar11 = 1;
    }
    if (uVar6 & 0x2000)
    {
        local_54 = local_54 | 0x2000;
        gIspInts.nIspIntCnt[0xd] = gIspInts.nIspIntCnt[0xd] + 1;
    }
    if (uVar6 & 0x1)
    {
        local_54 = local_54 | 1;
        gIspInts.nIspIntCnt[0] = gIspInts.nIspIntCnt[0] + 1;
        ISP_IrqUpdateTimeStamp(0,0);
        ISP_IrqUpdateFrameIntervalInfo(0,0,0,0);
    }
    if (uVar6 & 0x2)
    {
        local_54 = local_54 | 2;
        gIspInts.nIspIntCnt[1] = gIspInts.nIspIntCnt[1] + 1;
    }
    if (uVar6 & 0x4)
    {
        local_54 = local_54 | 4;
        gIspInts.nIspIntCnt[2] = gIspInts.nIspIntCnt[2] + 1;
    }
    if (uVar6 & 0x8)
    {
        local_54 = local_54 | 8;
        gIspInts.nIspIntCnt[3] = gIspInts.nIspIntCnt[3] + 1;
    }
    if (uVar6 & 0x10)
    {
        local_54 = local_54 | 0x10;
        gIspInts.nIspIntCnt[4] = gIspInts.nIspIntCnt[4] + 1;
    }
    if (uVar6 & 0x20)
    {
        local_54 = local_54 | 0x20;
        gIspInts.nIspIntCnt[5] = gIspInts.nIspIntCnt[5] + 1;
    }
    if (uVar6 & 0x200)
    {
        local_54 = local_54 | 0x200;
        gIspInts.nIspIntCnt[9] = gIspInts.nIspIntCnt[9] + 1;
        ISP_IrqUpdateTimeStamp(0,9);
        ISP_IrqUpdateFrameIntervalInfo(0,9,0,0xc);
    }
    if (uVar6 & 0x400)
    {
        local_54 = local_54 | 0x400;
        gIspInts.nIspIntCnt[10] = gIspInts.nIspIntCnt[10] + 1;
        ISP_IrqUpdateTimeStamp(0,10);
        ISP_IrqUpdateFrameIntervalInfo(0,10,0,0xc);
        if (nIspFrameModeEn == 0)
            ISP_IrqResetIpFlag(hal,&g_nIspResetIpFlag);
        uVar12 = IspLogGetEn();
        if (uVar12 & 0x8)
            CamOsPrintf("IDLE(%d)(F0 %d)(F1 %d)\n\n",uVar2,uVar4,uVar5);
    }
    if (uVar6 & 0x4000)
    {
        local_54 = local_54 | 0x4000;
        gIspInts.nIspIntCnt[0xe] = gIspInts.nIspIntCnt[0xe] + 1;
    }
    if (uVar6 & 0x8000)
    {
        local_54 = local_54 | 0x8000;
        gIspInts.nIspIntCnt[0xf] = gIspInts.nIspIntCnt[0xf] + 1;
    }
    bVar13 = (uVar7 & 0x1) != 0;
    if (bVar13)
        gIspInts.nIspInt2Cnt[0] = gIspInts.nIspInt2Cnt[0] + 1;
    local_50 = (u32)bVar13;
    if (uVar7 & 0x2)
    {
        local_50 = local_50 | 2;
        gIspInts.nIspInt2Cnt[1] = gIspInts.nIspInt2Cnt[1] + 1;
    }
    if (uVar7 & 0x4)
    {
        local_50 = local_50 | 4;
        gIspInts.nIspInt2Cnt[2] = gIspInts.nIspInt2Cnt[2] + 1;
    }
    if (uVar7 & 0x8)
    {
        local_50 = local_50 | 8;
        gIspInts.nIspInt2Cnt[3] = gIspInts.nIspInt2Cnt[3] + 1;
    }
    if (uVar7 & 0x10)
    {
        local_50 = local_50 | 0x10;
        gIspInts.nIspInt2Cnt[4] = gIspInts.nIspInt2Cnt[4] + 1;
    }
    if (uVar7 & 0x20)
    {
        local_50 = local_50 | 0x20;
        gIspInts.nIspInt2Cnt[5] = gIspInts.nIspInt2Cnt[5] + 1;
    }
    if (uVar7 & 0x2000)
    {
        local_50 = local_50 | 0x2000;
        gIspInts.nIspInt2Cnt[0xd] = gIspInts.nIspInt2Cnt[0xd] + 1;
    }
    if (uVar7 & 0x4000)
    {
        uVar11 = uVar11 | 2;
        local_50 = local_50 | 0x4000;
        gIspInts.nIspInt2Cnt[0xe] = gIspInts.nIspInt2Cnt[0xe] + 1;
        ISP_IrqUpdateTimeStamp(1,0xe);
        ISP_IrqUpdateFrameIntervalInfo(1,0xe,0,0xc);
        uVar2 = ISP_GetRdmaFenceID(hal,ISP_DMA_PIPE0);
        uVar4 = ISP_GetRdmaFenceID(hal,ISP_DMA_PIPE1);
        uVar12 = uVar4 & 3;
        *pu32IspIsrParamWQ = (u32)uVar2 + uVar12 * 0x10000 + (gtIspFrameIntervalInfo[1][0xe].u32FrameIntervalNanoSec / 100000) * 0x100000;
        uVar1 = gtIspFrameIntervalInfo[1][0xe].u32FrameIntervalNanoSec;
        if (nIspFrameModeEn != 0)
        {
            nIspFrameDoneIntCnt[uVar12] = nIspFrameDoneIntCnt[uVar12] + 1;
            nIspFrameDonePeriod[uVar12] = uVar1 / 1000;
        }
        uVar12 = IspLogGetEn();
        if (uVar12 & 0x4)
            IspLogPrintTimeStamp("iFE");
    }
    if (uVar9 & 0x2)
    {
        local_48 = 2;
        gIspInts.nIspInt4Cnt[1] = gIspInts.nIspInt4Cnt[1] + 1;
        gIspIrqLineCnt[3][1] = u32LineCnt;
        ISP_IrqUpdateTimeStamp(3,1);
        ISP_IrqUpdateFrameIntervalInfo(3,1,0,0xc);
    }
    if (uVar9 & 0x20)
    {
        local_48 = local_48 | 0x20;
        gIspInts.nIspInt4Cnt[5] = gIspInts.nIspInt4Cnt[5] + 1;
        gIspIrqLineCnt[3][5] = u32LineCnt;
    }
    if (uVar9 & 0x4)
    {
        local_48 = local_48 | 4;
        gIspInts.nIspInt4Cnt[2] = gIspInts.nIspInt4Cnt[2] + 1;
        gIspIrqLineCnt[3][2] = u32LineCnt;
    }
    if (uVar9 & 0x1)
    {
        local_48 = local_48 | 1;
        gIspInts.nIspInt4Cnt[0] = gIspInts.nIspInt4Cnt[0] + 1;
    }
    if (uVar9 & 0x8)
    {
        local_48 = local_48 | 8;
        gIspInts.nIspInt4Cnt[3] = gIspInts.nIspInt4Cnt[3] + 1;
    }
    if (uVar9 & 0x80)
    {
        uVar11 = uVar11 | 0x10000000;
        local_48 = local_48 | 0x80;
        gIspInts.nIspInt4Cnt[7] = gIspInts.nIspInt4Cnt[7] + 1;
    }
    if (uVar9 & 0x400)
    {
        local_48 = local_48 | 0x400;
        gIspInts.nIspInt4Cnt[10] = gIspInts.nIspInt4Cnt[10] + 1;
    }
    if (uVar9 & 0x10)
    {
        local_48 = local_48 | 0x10;
        gIspInts.nIspInt4Cnt[4] = gIspInts.nIspInt4Cnt[4] + 1;
    }
    if (uVar10 & 0x2)
    {
        uVar11 = uVar11 | 0x100;
        local_44 = 2;
        gIspInts.nIspInt5Cnt[1] = gIspInts.nIspInt5Cnt[1] + 1;
    }
    if (uVar10 & 0x10)
    {
        uVar11 = uVar11 | 0x200;
        local_44 = local_44 | 0x10;
        gIspInts.nIspInt5Cnt[4] = gIspInts.nIspInt5Cnt[4] + 1;
    }
    if (uVar10 & 0x80)
    {
        uVar11 = uVar11 | 0x400;
        local_44 = local_44 | 0x80;
        gIspInts.nIspInt5Cnt[7] = gIspInts.nIspInt5Cnt[7] + 1;
    }
    if (uVar8 & 0x40)
    {
        uVar11 = uVar11 | 0x80;
        local_4c = 0x40;
        gIspInts.nIspInt3Cnt[6] = gIspInts.nIspInt3Cnt[6] + 1;
    }
    if (uVar8 & 0x20)
    {
        local_4c = local_4c | 0x20;
        gIspInts.nIspInt3Cnt[5] = gIspInts.nIspInt3Cnt[5] + 1;
    }
    if (uVar10 & 0x1)
    {
        local_44 = local_44 | 1;
        gIspInts.nIspInt5Cnt[0] = gIspInts.nIspInt5Cnt[0] + 1;
        if ((nIspFrameModeEn != 0) && ((g_nIspResetIpFlag & 0x180) != 0))
            ISP_IrqResetIpFlag(hal,&g_nIspResetIpFlag);
        uVar11 = uVar11 | 4;
    }
    if (uVar10 & 0x8)
    {
        local_44 = local_44 | 8;
        gIspInts.nIspInt5Cnt[3] = gIspInts.nIspInt5Cnt[3] + 1;
        if ((nIspFrameModeEn != 0) && ((g_nIspResetIpFlag & 0x280) != 0))
            ISP_IrqResetIpFlag(hal,&g_nIspResetIpFlag);
        uVar11 = uVar11 | 8;
    }
    if (uVar10 & 0x40)
    {
        local_44 = local_44 | 0x40;
        gIspInts.nIspInt5Cnt[6] = gIspInts.nIspInt5Cnt[6] + 1;
        if ((nIspFrameModeEn != 0) && ((g_nIspResetIpFlag & 0x480) != 0))
            ISP_IrqResetIpFlag(hal,&g_nIspResetIpFlag);
        uVar11 = uVar11 | 0x840;
    }
    if (uVar8 & 0x100)
    {
        uVar11 = uVar11 | 0x40;
        local_4c = local_4c | 0x100;
        gIspInts.nIspInt3Cnt[8] = gIspInts.nIspInt3Cnt[8] + 1;
    }
    if (uVar8 & 0x8)
    {
        local_4c = local_4c | 8;
        gIspInts.nIspInt3Cnt[3] = gIspInts.nIspInt3Cnt[3] + 1;
    }
    if (uVar8 & 0x10)
    {
        uVar11 = uVar11 | 0x20;
        local_4c = local_4c | 0x10;
        gIspInts.nIspInt3Cnt[4] = gIspInts.nIspInt3Cnt[4] + 1;
    }
    if (uVar6 & 0x40)
    {
        local_54 = local_54 | 0x40;
        g_nIspResetIpFlag = (u32)(nIspFrameModeEn == 0);
        ISP_IrqResetIpFlag(hal,&g_nIspResetIpFlag);
        gIspInts.nIspIntCnt[6] = gIspInts.nIspIntCnt[6] + 1;
        if (nIspFrameModeEn != 0)
            uVar11 = uVar11 | 0x1000000;
        uVar12 = IspLogGetEn();
        if (uVar12 & 0x2)
            CamOsPrintf("ISP P0 FIFO FULL(%d)(%d)\n",u32LineCnt,uVar3);
    }
    if (uVar6 & 0x80)
    {
        local_54 = local_54 | 0x80;
        if (nIspFrameModeEn == 0)
        {
            g_nIspResetIpFlag = 0x12;
        }
        else
            g_nIspResetIpFlag = 0;
        ISP_IrqResetIpFlag(hal,&g_nIspResetIpFlag);
        gIspInts.nIspIntCnt[7] = gIspInts.nIspIntCnt[7] + 1;
        if (nIspFrameModeEn != 0)
            uVar11 = uVar11 | 0x2000000;
        uVar12 = IspLogGetEn();
        if (uVar12 & 0x2)
            CamOsPrintf("ISP P1 FIFO FULL\n");
    }
    if (uVar6 & 0x100)
    {
        local_54 = local_54 | 0x100;
        if (nIspFrameModeEn != 0)
        {
            uVar11 = uVar11 | 0x4000000;
            g_nIspResetIpFlag = 0;
        }
        gIspInts.nIspIntCnt[8] = gIspInts.nIspIntCnt[8] + 1;
        uVar12 = IspLogGetEn();
        if (uVar12 & 0x8)
            CamOsPrintf("ISP P2 FIFO FULL\n");
    }
    if (uVar7 & 0x40)
    {
        local_50 = local_50 | 0x40;
        gIspInts.nIspInt2Cnt[6] = gIspInts.nIspInt2Cnt[6] + 1;
    }
    if (uVar7 & 0x80)
    {
        local_50 = local_50 | 0x80;
        gIspInts.nIspInt2Cnt[7] = gIspInts.nIspInt2Cnt[7] + 1;
    }
    if (uVar7 & 0x100)
    {
        local_50 = local_50 | 0x100;
        gIspInts.nIspInt2Cnt[8] = gIspInts.nIspInt2Cnt[8] + 1;
    }
    if (uVar8 & 0x2)
    {
        local_4c = local_4c | 2;
        gIspInts.nIspInt3Cnt[1] = gIspInts.nIspInt3Cnt[1] + 1;
    }
    if (uVar8 & 0x4)
    {
        local_4c = local_4c | 4;
        gIspInts.nIspInt3Cnt[2] = gIspInts.nIspInt3Cnt[2] + 1;
    }
    if (uVar8 & 0x1)
    {
        local_4c = local_4c | 1;
        gIspInts.nIspInt3Cnt[0] = gIspInts.nIspInt3Cnt[0] + 1;
        ISP_IrqUpdateTimeStamp(2,0);
        ISP_IrqUpdateFrameIntervalInfo(2,0,0,0xc);
    }
    if (uVar7 & 0x400)
    {
        local_50 = local_50 | 0x400;
        gIspInts.nIspInt2Cnt[10] = gIspInts.nIspInt2Cnt[10] + 1;
        ISP_IrqUpdateTimeStamp(1,10);
        ISP_IrqUpdateFrameIntervalInfo(1,10,0,0xc);
    }
    if (uVar7 & 0x800)
    {
        local_50 = local_50 | 0x800;
        gIspInts.nIspInt2Cnt[0xb] = gIspInts.nIspInt2Cnt[0xb] + 1;
        uVar12 = IspLogGetEn();
        if (uVar12 & 0x2)
        {
            uVar2 = ISP_ROTGetOutputLineCnt(hal);
            CamOsPrintf("ISP ROT ERROR(%d)\n",uVar2);
        }
        g_nIspResetIpFlag = 1;
        ISP_IrqResetIpFlag(hal,&g_nIspResetIpFlag);
    }
    if (uVar9 & 0x200)
    {
        local_48 = local_48 | 0x200;
        gIspInts.nIspInt4Cnt[9] = gIspInts.nIspInt4Cnt[9] + 1;
        uVar12 = IspLogGetEn();
        if (uVar12 & 0x2)
            CamOsPrintf("ISP AF DMA ERROR\n");
    }
    HalIspMaskClear1(hal,local_54);
    HalIspMaskClear2(hal,local_50);
    HalIspMaskClear3(hal,local_4c);
    HalIspMaskClear4(hal,local_48);
    HalIspMaskClear5(hal,local_44);
    return uVar11;
}

int HalIsp_ShowInts(char *sBuf, u32 nStrLen)
{
    volatile u32 *puVar1;
    int iVar2;
    int iVar3;
    u32 uVar4;

    u32 (*pauVar5) [16];
    u64 uVar6;
    u32 uVar7;
    iVar2 = CamOsSnprintf(sBuf, nStrLen, "%s\t\t\t: %d\n", "frame_count", gIspInts.nFrameCount);
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t\t: %d us\n", "frame interval", gtIspFrameIntervalInfo[0][0xc].u32FrameIntervalNanoSec / 1000);
    iVar2 = iVar2 + iVar3;
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t\t: %d\n", "P0_FIFO_FULL", gIspInts.nIspIntCnt[6]);
    iVar2 = iVar2 + iVar3;
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t\t: %d\n", "P1_FIFO_FULL", gIspInts.nIspIntCnt[7]);
    iVar2 = iVar2 + iVar3;
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t\t: %d\n", "P0_VS_ERR", gIspInts.nIspIntCnt[0xe]);
    iVar2 = iVar2 + iVar3;
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t\t: %d\n", "P1_VS_ERR", gIspInts.nIspIntCnt[0xf]);
    iVar2 = iVar2 + iVar3;
    uVar4 = gtIspIrqTS[0].ts[0xc].nNanoSec / 1000;
    uVar7 = gIspIrqLineCnt[0][0xc];
    uVar6 = (((u64)((u32)(gtIspIrqTS[0].ts[0xc].nSec) % (u32)(100)) << 32) | ((u32)(gtIspIrqTS[0].ts[0xc].nSec) / (u32)(100)));
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t\t: %d, %02d.%06u, %u\n", "ISPIF_VSYNC", gIspInts.nIspIntCnt[0xc], (int)(uVar6 >> 0x20), uVar4, uVar7);
    iVar2 = iVar2 + iVar3;
    uVar4 = gtIspIrqTS[3].ts[1].nNanoSec / 1000;
    uVar7 = gIspIrqLineCnt[3][1];
    uVar6 = (((u64)((u32)(gtIspIrqTS[3].ts[1].nSec) % (u32)(100)) << 32) | ((u32)(gtIspIrqTS[3].ts[1].nSec) / (u32)(100)));
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t\t: %d, %02d.%06u, %u\n", "AE_DONE    ", gIspInts.nIspInt4Cnt[1], (int)(uVar6 >> 0x20), uVar4, uVar7);
    iVar2 = iVar2 + iVar3;
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t\t: %d us\n", "AE_DONE period", gtIspFrameIntervalInfo[3][1].u32FrameIntervalNanoSec / 1000);
    iVar2 = iVar2 + iVar3;
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t\t: %d\n", "AWB_DONE", gIspInts.nIspInt4Cnt[3]);
    iVar2 = iVar2 + iVar3;
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t\t\t: %d\n", "AF_DONE", gIspInts.nIspInt4Cnt[7]);
    iVar2 = iVar2 + iVar3;
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t\t: %d\n", "AF_DMA_ERR", gIspInts.nIspInt4Cnt[9]);
    iVar2 = iVar2 + iVar3;
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t\t: %d\n", "MLOAD_DONE", gIspInts.nIspInt4Cnt[0]);
    iVar2 = iVar2 + iVar3;
    uVar4 = gtIspIrqTS[1].ts[0xe].nNanoSec / 1000;
    uVar6 = (((u64)((u32)(gtIspIrqTS[1].ts[0xe].nSec) % (u32)(100)) << 32) | ((u32)(gtIspIrqTS[1].ts[0xe].nSec) / (u32)(100)));
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t: %d, %02d.%06u\n", "SW_INT_OUTPUT_DONE    ", gIspInts.nIspInt2Cnt[0xe], (int)(uVar6 >> 0x20), uVar4);
    iVar2 = iVar2 + iVar3;
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t: %d us\n", "OUTPUT_DONE period", gtIspFrameIntervalInfo[1][0xe].u32FrameIntervalNanoSec / 1000);
    iVar2 = iVar2 + iVar3;
    if (nIspFrameModeEn != 0)
    {
        for (uVar4 = 0; uVar4 < 4; uVar4++)
        {
            if ((nIspChMap >> (uVar4 & 0xff)) << 0x1f < 0)
            {
                iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "\t%s%d\t\t\t: %d (%d us)\n", "CH", uVar4, nIspFrameDoneIntCnt[uVar4], nIspFrameDonePeriod[uVar4]);
                iVar2 = iVar2 + iVar3;
            }
        }
    }
    uVar4 = gtIspIrqTS[0].ts[10].nNanoSec / 1000;
    uVar6 = (((u64)((u32)(gtIspIrqTS[0].ts[10].nSec) % (u32)(100)) << 32) | ((u32)(gtIspIrqTS[0].ts[10].nSec) / (u32)(100)));
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t\t: %d, %02d.%06u\n", "ISP_IDLE", gIspInts.nIspIntCnt[10], (int)(uVar6 >> 0x20), uVar4);
    iVar2 = iVar2 + iVar3;
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t\t: %d us\n", "ISP BUSY period", gtIspFrameIntervalInfo[0][10].u32FrameIntervalNanoSec / 1000);
    iVar2 = iVar2 + iVar3;
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t\t: %d\n", "RDMA0_DONE", gIspInts.nIspInt3Cnt[3]);
    iVar2 = iVar2 + iVar3;
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t\t: %d\n", "RDMA1_DONE", gIspInts.nIspInt3Cnt[4]);
    iVar2 = iVar2 + iVar3;
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t\t: %d\n", "WDMA0_DONE", gIspInts.nIspInt5Cnt[0]);
    iVar2 = iVar2 + iVar3;
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t\t: %d\n", "WDMA1_DONE", gIspInts.nIspInt5Cnt[3]);
    iVar2 = iVar2 + iVar3;
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t\t: %d\n", "WDMA2_DONE", gIspInts.nIspInt5Cnt[6]);
    iVar2 = iVar2 + iVar3;
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t\t: %d\n", "WDMA3_DONE", gIspInts.nIspInt3Cnt[8]);
    iVar2 = iVar2 + iVar3;
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t\t: %d\n", "WDMA0_LINE_HIT", gIspInts.nIspInt5Cnt[1]);
    iVar2 = iVar2 + iVar3;
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t\t: %d\n", "WDMA1_LINE_HIT", gIspInts.nIspInt5Cnt[4]);
    iVar2 = iVar2 + iVar3;
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t\t: %d\n", "WDMA2_LINE_HIT", gIspInts.nIspInt5Cnt[7]);
    iVar2 = iVar2 + iVar3;
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t: %d\n", "WDMA420_LINE_HIT", gIspInts.nIspInt3Cnt[6]);
    iVar2 = iVar2 + iVar3;
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t\t: %d\n", "WDMA420_DONE", gIspInts.nIspInt3Cnt[5]);
    iVar2 = iVar2 + iVar3;
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t: %d\n", "RGBIR_HISTO_DONE", gIspInts.nIspInt4Cnt[10]);
    iVar2 = iVar2 + iVar3;
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t\t: %d\n", "HDR_FRAME_DONE", gIspInts.nIspInt2Cnt[8]);
    iVar2 = iVar2 + iVar3;
    uVar4 = gtIspIrqTS[2].ts[0].nNanoSec / 1000;
    uVar6 = (((u64)((u32)(gtIspIrqTS[2].ts[0].nSec) % (u32)(100)) << 32) | ((u32)(gtIspIrqTS[2].ts[0].nSec) / (u32)(100)));
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t: %d, %02d.%06u\n", "3DNR0_FRAME_DONE", gIspInts.nIspInt3Cnt[0], (int)(uVar6 >> 0x20), uVar4);
    iVar2 = iVar2 + iVar3;
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t: %d us\n", "3DNR0_FRAME_DONE period", gtIspFrameIntervalInfo[2][0].u32FrameIntervalNanoSec / 1000);
    iVar2 = iVar2 + iVar3;
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t\t: %d\n", "ROT_FRAME_DONE", gIspInts.nIspInt2Cnt[10]);
    iVar2 = iVar2 + iVar3;
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t: %d us\n", "ROT_FRAME_DONE period", gtIspFrameIntervalInfo[1][10].u32FrameIntervalNanoSec / 1000);
    iVar2 = iVar2 + iVar3;
    uVar7 = gIspInts.nIspInt2Cnt[0xb];
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s\t\t\t: %d\n", "ROT_ERR_TRIG", gIspInts.nIspInt2Cnt[0xb]);
    iVar2 = iVar2 + iVar3;
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "\n");
    iVar2 = iVar2 + iVar3;
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%s", "ISPIF_VSYNC :");
    iVar2 = iVar2 + iVar3;
    pauVar5 = gIspIrqLineCntStats[0] + 0xc;
    do
    {
        puVar1 = *pauVar5;
        iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "%d, ", (*pauVar5)[0]);
        iVar2 = iVar2 + iVar3;
        pauVar5 = (u32 (*) [16])(puVar1 + 1);
    } while ((u32 (*) [16])(puVar1 + 1) != gIspIrqLineCntStats[0] + 0xd);
    iVar3 = CamOsSnprintf(sBuf + iVar2, nStrLen - iVar2, "\n");
    return iVar3 + iVar2;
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
