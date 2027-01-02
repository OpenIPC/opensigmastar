#include <linux/string.h>
#include "../iford_reg_isp0.h"
#include "../iford_reg_isp1.h"
#include "../iford_reg_isp2.h"
#include "../iford_reg_isp_af1.h"
#include "../iford_reg_isp_af.h"
#include "../iford_reg_isp_alsc.h"
#include "../iford_reg_isp_ci.h"
#include "../iford_reg_isp_ct_spk.h"
#include "../iford_reg_isp_decomp.h"
#include "../iford_reg_isp_dmag_fbc.h"
#include "../iford_reg_isp_dmag_fbd.h"
#include "../iford_reg_isp_dmagr.h"
#include "../iford_reg_isp_dmagw.h"
#include "../iford_reg_isp_dnr00.h"
#include "../iford_reg_isp_dnr01.h"
#include "../iford_reg_isp_dnr02.h"
#include "../iford_reg_isp_dnr03.h"
#include "../iford_reg_isp_dobc.h"
#include "../iford_reg_isp_dpc.h"
#include "../iford_reg_isp_ee.h"
#include "../iford_reg_isp_fbcd.h"
#include "../iford_reg_isp_gain0.h"
#include "../iford_reg_isp_tnr.h"
#include "../iford_reg_isp_log.h"
#include "../iford_reg_isp_lsc.h"
#include "../iford_reg_isp_mlnr0.h"
#include "../iford_reg_isp_mlnr1.h"
#include "../iford_reg_isp_mload.h"
#include "../iford_reg_isp_patgen.h"
#include "../iford_reg_isp_pxl0.h"
#include "../iford_reg_isp_pxl1.h"
#include "../iford_reg_isp_rot.h"
#include "../iford_reg_isp_shp0.h"
#include "../iford_reg_isp_sta.h"
#include "../iford_reg_isp_vif.h"
#include "../iford_reg_isp_wdma420.h"
#include "../iford_reg_isp_wdr0.h"
#include "../iford_reg_isp_wdr1.h"
#include "../iford_reg_isp_xnr.h"
#include "../iford_reg_isp_xvr2.h"
#include "../iford_reg_isp_xvr.h"
#include "../iford_reg_isp_yee0.h"
#include "../iford_reg_isp_yee10.h"
#include "../iford_reg_isp_yee11.h"
#include "../iford_reg_isp_yee12.h"
#include "../iford_reg_isp_yee1.h"
#include "../iford_reg_isp_yee2.h"
#include "../iford_reg_isp_yuv0.h"
#include "../iford_reg_isp_ldc.h"
#include "../iford_reg_sgrdma.h"
#include "../iford_reg_sgrgrp.h"
#include "../iford_reg_sgwdma.h"
#include "../iford_reg_sgwgrp.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "../hal_isp_af.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "isp/mhal_vpe_isp.h"
#include "../../drv_ms_isp_general.h"
#include "../../../../common/hal_common/hal_isp_cmdq_if.h"
#include "../hal_isp.h"
#include "../hal_isp_private.h"
#include "../hal_interrupt_handler.h"
#include "../../drv_ms_rwcfg.h"
#include "../hal_isp_shadow.h"
#include "../hal_mload.h"
#include "../../mdrv_mload.h"
#include "../../drv_isp_shadow.h"
#include "mi_isp_iq_datatype.h"
#include "mi_isp_hw_dep_datatype.h"
#include "../iq_apiset.h"
#include "mi_isp_ae_datatype.h"
#include "../../isp_3a_if.h"
#include "mi_sensor_datatype.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "../../../../sensor/mi/inc/mi_syscfg_sensor_datatype.h"
#include "sensor/drv_ss_cus_sensor.h"
#include "../../../../sensor/hal/pub/hal_sensor_if_pub.h"
#include "../../../../sensor/hal/chip/iford/inc/hal_sensor_if.h"
#include "../../../../sensor/drv/inc/sensorif/drv_sensor_if.h"
#include "sensor/mi_sensor_internal.h"
#include "../../drv_isp.h"
#include "../../isplog.h"
#include "../../libcamera.h"
#include "../../isp_utility.h"
#include "../../../../vif/drv/pub/drv_wdma_isrcb.h"
#include "mi_vif_datatype.h"
#include "../../../../vif/drv/pub/drv_vif_internal.h"
#include "vif/mi_vif_internal.h"
#include "../../libcamera_private.h"

#define ISP_INT_GROUP_MAX    7

void HalIspClearIntAll(HAL_ISP_HANDLE hnd);

#define ISP_INT_LOG(fmt, ...)                \
    do                                       \
    {                                        \
        if (IspLogGetEn() & 0x1)             \
            CamOsPrintf(fmt, ##__VA_ARGS__); \
    } while (0)
#define ISP_INT_ERR(fmt, ...)                \
    do                                       \
    {                                        \
        if (IspLogGetEn() & 0x2)             \
            CamOsPrintf(fmt, ##__VA_ARGS__); \
    } while (0)
#define ISP_INT_INFO(fmt, ...)                              \
    do                                                     \
    {                                                      \
        if (IspLogGetEn() & 0x8)                           \
            CamOsPrintf(KERN_WARNING fmt, ##__VA_ARGS__);  \
    } while (0)
#define ISP_IRQ_WQ_FRAME_START (0x1 << 0)
#define ISP_IRQ_WQ_FRAME_DONE (0x1 << 1)
#define ISP_IRQ_WQ_WDMA0_DONE (0x1 << 2)
#define ISP_IRQ_WQ_WDMA1_DONE (0x1 << 3)
#define ISP_IRQ_WQ_RDMA1_DONE (0x1 << 5)
#define ISP_IRQ_WQ_WDMA0_HIT_LINE_CNT (0x1 << 8)
#define ISP_IRQ_WQ_WDMA1_HIT_LINE_CNT (0x1 << 9)
#define ISP_IRQ_WQ_WDMA2_HIT_LINE_CNT (0x1 << 10)
#define ISP_IRQ_WQ_WDMA2_DONE (0x1 << 11)
#define ISP_IRQ_WQ_WDMA3_DONE (0x1 << 12)
#define ISP_IRQ_WQ_WDMA3_HIT_LINE_CNT (0x1 << 13)
#define ISP_IRQ_WQ_P0_FIFO_FULL (0x1 << 24)
#define ISP_IRQ_WQ_P1_FIFO_FULL (0x1 << 25)
#define ISP_IRQ_WQ_P2_FIFO_FULL (0x1 << 26)
#define ISP_IRQ_WQ_P3_FIFO_FULL (0x1 << 27)

static volatile u32 g_u32IspIrqMaskDefDisable[7] = {0x223f, 0xb27f, 0xc9e0, 0xf17e, 0xfff6, 0xfffe, 0x8fff};

IspIsrStatis_t g_stIspInts[1];

u32 g_u32IspFrameDoneIntCnt[1][4];

u32 g_u32IspFrameDonePeriod[1][4];

u16 g_u16IspFrameModeEn[1];

u16 g_u16IspChMap[1];

static IspIsrMap_t g_stHalIspIrqMapTable[1] = {{E_ISP_IRQ_WDMA420, 0, 0x0400}};

static u32 g_u32SensorFrameCount[1];

IspIrqTimeStamp_t g_stIspIrqTS[1][7];

IspFrameIntervalInfo_t g_stIspFrameIntervalInfo[1][7][16];

u32 g_u32IspIrqLineCnt[1][7][16];

u32 g_u32IspIrqLineCntStats[1][7][16][16];

static u32 g_nIspResetIpFlag[1];

static u32 g_nIsIrqResetedIp[1];

u8 g_uRdmaDoneStatus;

void HalIspDisableInt(HAL_ISP_HANDLE hnd);
void HalIspEnableInt(HAL_ISP_HANDLE hnd);
void HalIspMaskIntAll(HAL_ISP_HANDLE hnd);
u32 HalIspGetIntStatus1(HAL_ISP_HANDLE hnd);
u32 HalIspGetIntStatus2(HAL_ISP_HANDLE hnd);
u32 HalIspGetIntStatus3(HAL_ISP_HANDLE hnd);
u32 HalIspGetIntStatus4(HAL_ISP_HANDLE hnd);
u32 HalIspGetIntStatus5(HAL_ISP_HANDLE hnd);
u32 HalIspGetIntStatus6(HAL_ISP_HANDLE hnd);
u32 HalIspGetIntStatus7(HAL_ISP_HANDLE hnd);
void HalIspMaskClear1(HAL_ISP_HANDLE hnd, u32 clear);
void HalIspMaskClear2(HAL_ISP_HANDLE hnd, u32 clear);
void HalIspMaskClear3(HAL_ISP_HANDLE hnd, u32 clear);
void HalIspMaskClear4(HAL_ISP_HANDLE hnd, u32 clear);
void HalIspMaskClear5(HAL_ISP_HANDLE hnd, u32 clear);
void HalIspMaskClear6(HAL_ISP_HANDLE hnd, u32 clear);
void HalIspMaskClear7(HAL_ISP_HANDLE hnd, u32 clear);
void HalIspMaskInt1(HAL_ISP_HANDLE hnd, u32 mask);
void HalIspClearInt(HAL_ISP_HANDLE hnd, volatile u32 *clear, u32 int_num);
void HalIspEnableIrq(HAL_ISP_HANDLE hnd, u32 u32GroupId, u32 mask, u32 u32Enable);
void HalIspCheckIrq(HAL_ISP_HANDLE hnd, u32 u32GroupId, u32 mask, u32 *pStatus);
u32 HalIspGetSgdmaMiscStatus(HAL_ISP_HANDLE hnd, u32 uIntr);
void HalIspMaskClearSgdmaMisc(HAL_ISP_HANDLE hnd, u32 uIntr, u32 clear);
void HalIspEnableIrqMapTable(HAL_ISP_HANDLE hnd, IspIrqMode_e eMode, u32 u32Enable);
int HalIspCheckIrqMapTable(u32 nDevId, HAL_ISP_HANDLE hnd, IspIrqMode_e eMode, IspIrqStatus_e *eStatus, u32 *u4ArrayStatus);
void HalIspSetSensorFrameCount(u32 nDevId, u32 nFrame);
u32 HalIspGetSensorFrameCount(u32 nDevId);
int HalIspIrqUpdateTimeStamp(u32 nDevId, unsigned int nIrqGroup, unsigned int nIrqId);
void HalIspIrqUpdateFrameIntervalInfo(u32 nDevId, unsigned int nIrqEndGroup, unsigned int nIrqEndId, unsigned int nIrqStartGroup, unsigned int nIrqStartId);
int HalIspIrqUpdateLineCnt(u32 nDevId, unsigned int nIrqGroup, unsigned int nIrqId, u32 u32LineCnt);
int HalIspIrqUpdateLineHitCnt(u32 nDevId, unsigned int nIrqGroup, unsigned int nIrqId, u32 u32LineCnt);
void HalIspIrqClearCounter(u32 nDevId);
u32 HalIspGetIrqFrameDoneCount(u32 nDevId, u32 nCh);
void HalIspSetIrqResetIpFlag(u32 nDevId, u32 nFlag);
u32 *HalIspGetIrqResetIpFlag(u32 nDevId);
void HalIspSetIrqResetIpStatus(u32 nDevId, u32 nStatus);
u32 HalIspGetIrqResetIpStatus(u32 nDevId);
int HalIspIrqResetIpByFlag(u32 nDevId, HAL_ISP_HANDLE hal, u32 *pResetFlag);
void HalIspIsrPrintDbgLog(HAL_ISP_HANDLE hal);
u32 HalIspIsr(u32 nDevId, HAL_ISP_HANDLE hal, long unsigned int *pu32IspIsrParamWQ, IspIrqMode_e eMode, IspIrqStatus_e *eStatus);
unsigned int HalIspGetIrqsCnt(u32 nDevId, unsigned int nId);

void HalIspDisableInt(HAL_ISP_HANDLE hnd)
{
    IspHalHandle_t *handle = (void *)hnd;

    handle->isp0_cfg->reg_c_irq_mask = 0xffff;
    handle->isp0_cfg->reg_c_irq_mask2 = 0xffff;
    handle->isp0_cfg->reg_c_irq_mask3 = 0xffff;
    handle->isp0_cfg->reg_c_irq_mask4 = 0xffff;
    handle->isp0_cfg->reg_c_irq_mask5 = 0xffff;
    handle->isp0_cfg->reg_c_irq_mask6 = 0xffff;
    handle->isp0_cfg->reg_c_irq_mask7 = 0xffff;
    HalIspClearIntAll(handle);
}

void HalIspEnableInt(HAL_ISP_HANDLE hnd)
{
    IspHalHandle_t *handle = (void *)hnd;

    HalIspClearIntAll(handle);
    handle->isp0_cfg->reg_c_irq_mask = (u16)g_u32IspIrqMaskDefDisable[0];
    handle->isp0_cfg->reg_c_irq_mask2 = (u16)g_u32IspIrqMaskDefDisable[1];
    handle->isp0_cfg->reg_c_irq_mask3 = (u16)g_u32IspIrqMaskDefDisable[2];
    handle->isp0_cfg->reg_c_irq_mask4 = (u16)g_u32IspIrqMaskDefDisable[3];
    handle->isp0_cfg->reg_c_irq_mask5 = (u16)g_u32IspIrqMaskDefDisable[4];
    handle->isp0_cfg->reg_c_irq_mask6 = (u16)g_u32IspIrqMaskDefDisable[5];
    handle->isp0_cfg->reg_c_irq_mask7 = (u16)g_u32IspIrqMaskDefDisable[6];
    handle->isp0_cfg->reg_c_irq_clr00 = ~(u8)g_u32IspIrqMaskDefDisable[0];
    handle->isp0_cfg->reg_c_irq_clr01 = ~(u8)(g_u32IspIrqMaskDefDisable[0] >> 8);
    handle->isp0_cfg->reg_c_irq_clr20 = ~(u8)g_u32IspIrqMaskDefDisable[1];
    handle->isp0_cfg->reg_c_irq_clr21 = ~(u8)(g_u32IspIrqMaskDefDisable[1] >> 8);
    handle->isp0_cfg->reg_c_irq_clr30 = ~(u8)g_u32IspIrqMaskDefDisable[2];
    handle->isp0_cfg->reg_c_irq_clr31 = ~(u8)(g_u32IspIrqMaskDefDisable[2] >> 8);
    handle->isp0_cfg->reg_c_irq_clr40 = ~(u8)g_u32IspIrqMaskDefDisable[3];
    handle->isp0_cfg->reg_c_irq_clr41 = ~(u8)(g_u32IspIrqMaskDefDisable[3] >> 8);
    handle->isp0_cfg->reg_c_irq_clr50 = ~(u8)g_u32IspIrqMaskDefDisable[4];
    handle->isp0_cfg->reg_c_irq_clr51 = ~(u8)(g_u32IspIrqMaskDefDisable[4] >> 8);
    handle->isp0_cfg->reg_c_irq_clr60 = ~(u8)g_u32IspIrqMaskDefDisable[5];
    handle->isp0_cfg->reg_c_irq_clr61 = ~(u8)(g_u32IspIrqMaskDefDisable[5] >> 8);
    handle->isp0_cfg->reg_c_irq_clr70 = ~(u8)g_u32IspIrqMaskDefDisable[6];
    handle->isp0_cfg->reg_c_irq_clr71 = ~(u8)(g_u32IspIrqMaskDefDisable[6] >> 8);
}

void HalIspMaskIntAll(HAL_ISP_HANDLE hnd)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_mask = 0xFFFF;
    handle->isp0_cfg->reg_c_irq_mask2 = 0xFFFF;
    handle->isp0_cfg->reg_c_irq_mask3 = 0xFFFF;
    handle->isp0_cfg->reg_c_irq_mask4 = 0x0FFF;
    handle->isp0_cfg->reg_c_irq_mask5 = 0xFFFF;
    handle->isp0_cfg->reg_c_irq_mask6 = 0x0FFF;
    handle->isp0_cfg->reg_c_irq_mask7 = 0xFFFF;

    handle->isp0_cfg->reg_c_irq_clr00 = ~g_u32IspIrqMaskDefDisable[0];
    handle->isp0_cfg->reg_c_irq_clr01 = ~(g_u32IspIrqMaskDefDisable[0] >> 8);
    handle->isp0_cfg->reg_c_irq_clr20 = ~g_u32IspIrqMaskDefDisable[1];
    handle->isp0_cfg->reg_c_irq_clr21 = ~(g_u32IspIrqMaskDefDisable[1] >> 8);
    handle->isp0_cfg->reg_c_irq_clr30 = ~g_u32IspIrqMaskDefDisable[2];
    handle->isp0_cfg->reg_c_irq_clr31 = ~(g_u32IspIrqMaskDefDisable[2] >> 8);
    handle->isp0_cfg->reg_c_irq_clr40 = ~g_u32IspIrqMaskDefDisable[3];
    handle->isp0_cfg->reg_c_irq_clr41 = ~(g_u32IspIrqMaskDefDisable[3] >> 8);
    handle->isp0_cfg->reg_c_irq_clr50 = ~g_u32IspIrqMaskDefDisable[4];
    handle->isp0_cfg->reg_c_irq_clr51 = ~(g_u32IspIrqMaskDefDisable[4] >> 8);
    handle->isp0_cfg->reg_c_irq_clr60 = ~g_u32IspIrqMaskDefDisable[5];
    handle->isp0_cfg->reg_c_irq_clr61 = ~(g_u32IspIrqMaskDefDisable[5] >> 8);
    handle->isp0_cfg->reg_c_irq_clr70 = ~g_u32IspIrqMaskDefDisable[6];
    handle->isp0_cfg->reg_c_irq_clr71 = ~(g_u32IspIrqMaskDefDisable[6] >> 8);
}

u32 HalIspGetIntStatus1(HAL_ISP_HANDLE hnd)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    return ~handle->isp0_cfg->reg_c_irq_mask & handle->isp0_cfg->reg_irq_final_status;
}

u32 HalIspGetIntStatus2(HAL_ISP_HANDLE hnd)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    return ~handle->isp0_cfg->reg_c_irq_mask2 & handle->isp0_cfg->reg_irq_final_status2;
}

u32 HalIspGetIntStatus3(HAL_ISP_HANDLE hnd)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    return ~handle->isp0_cfg->reg_c_irq_mask3 & handle->isp0_cfg->reg_irq_final_status3;
}

u32 HalIspGetIntStatus4(HAL_ISP_HANDLE hnd)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    return ~handle->isp0_cfg->reg_c_irq_mask4 & handle->isp0_cfg->reg_irq_final_status4;
}

u32 HalIspGetIntStatus5(HAL_ISP_HANDLE hnd)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    return ~handle->isp0_cfg->reg_c_irq_mask5 & handle->isp0_cfg->reg_irq_final_status5;
}

u32 HalIspGetIntStatus6(HAL_ISP_HANDLE hnd)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    return ~handle->isp0_cfg->reg_c_irq_mask6 & handle->isp0_cfg->reg_irq_final_status6;
}

u32 HalIspGetIntStatus7(HAL_ISP_HANDLE hnd)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    return ~handle->isp0_cfg->reg_c_irq_mask7 & handle->isp0_cfg->reg_irq_final_status7;
}

void HalIspMaskClear1(HAL_ISP_HANDLE hnd, u32 clear)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_force &= ~(u16)clear;
    handle->isp0_cfg->reg_c_irq_clr00 |= (u8)clear;
    handle->isp0_cfg->reg_c_irq_clr01 |= (u8)(clear >> 8);
}

void HalIspMaskClear2(HAL_ISP_HANDLE hnd, u32 clear)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_force2 &= ~(u16)clear;
    handle->isp0_cfg->reg_c_irq_clr20 |= (u8)clear;
    handle->isp0_cfg->reg_c_irq_clr21 |= (u8)(clear >> 8);
}

void HalIspMaskClear3(HAL_ISP_HANDLE hnd, u32 clear)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_force3 &= ~(u16)clear;
    handle->isp0_cfg->reg_c_irq_clr30 |= (u8)clear;
    handle->isp0_cfg->reg_c_irq_clr31 |= (u8)(clear >> 8);
}

void HalIspMaskClear4(HAL_ISP_HANDLE hnd, u32 clear)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_force4 &= ~(u16)clear;
    handle->isp0_cfg->reg_c_irq_clr40 |= (u8)clear;
    handle->isp0_cfg->reg_c_irq_clr41 |= (u8)(clear >> 8);
}

void HalIspMaskClear5(HAL_ISP_HANDLE hnd, u32 clear)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_force5 &= ~(u16)clear;
    handle->isp0_cfg->reg_c_irq_clr50 |= (u8)clear;
    handle->isp0_cfg->reg_c_irq_clr51 |= (u8)(clear >> 8);
}

void HalIspMaskClear6(HAL_ISP_HANDLE hnd, u32 clear)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_force6 &= ~(u16)clear;
    handle->isp0_cfg->reg_c_irq_clr60 |= (u8)clear;
    handle->isp0_cfg->reg_c_irq_clr61 |= (u8)(clear >> 8);
}

void HalIspMaskClear7(HAL_ISP_HANDLE hnd, u32 clear)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_force7 &= ~(u16)clear;
    handle->isp0_cfg->reg_c_irq_clr70 |= (u8)clear;
    handle->isp0_cfg->reg_c_irq_clr71 |= (u8)(clear >> 8);
}

void HalIspMaskInt1(HAL_ISP_HANDLE hnd, u32 mask)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_mask |= (g_u32IspIrqMaskDefDisable[0] | mask);
}

void HalIspMaskInt2(HAL_ISP_HANDLE hnd, u32 mask)
{
    IspHalHandle_t *handle = (void *)hnd;

    *(volatile u16 *)((volatile u8 *)handle->isp0_cfg + 0xb0) = *(volatile u16 *)((volatile u8 *)handle->isp0_cfg + 0xb0) | (u16)g_u32IspIrqMaskDefDisable[1] | (u16)mask;
}

void HalIspMaskInt3(HAL_ISP_HANDLE hnd, u32 mask)
{
    IspHalHandle_t *handle = (void *)hnd;

    *(volatile u16 *)((volatile u8 *)handle->isp0_cfg + 0xc0) = *(volatile u16 *)((volatile u8 *)handle->isp0_cfg + 0xc0) | (u16)g_u32IspIrqMaskDefDisable[2] | (u16)mask;
}

void HalIspMaskInt4(HAL_ISP_HANDLE hnd, u32 mask)
{
    IspHalHandle_t *handle = (void *)hnd;

    *(volatile u16 *)((volatile u8 *)handle->isp0_cfg + 0xd0) = *(volatile u16 *)((volatile u8 *)handle->isp0_cfg + 0xd0) | (u16)g_u32IspIrqMaskDefDisable[3] | (u16)mask;
}

void HalIspMaskInt5(HAL_ISP_HANDLE hnd, u32 mask)
{
    IspHalHandle_t *handle = (void *)hnd;

    *(volatile u16 *)((volatile u8 *)handle->isp0_cfg + 0xe0) = *(volatile u16 *)((volatile u8 *)handle->isp0_cfg + 0xe0) | (u16)g_u32IspIrqMaskDefDisable[4] | (u16)mask;
}

void HalIspMaskInt6(HAL_ISP_HANDLE hnd, u32 mask)
{
    IspHalHandle_t *handle = (void *)hnd;

    *(volatile u16 *)((volatile u8 *)handle->isp0_cfg + 0xf0) = *(volatile u16 *)((volatile u8 *)handle->isp0_cfg + 0xf0) | (u16)g_u32IspIrqMaskDefDisable[5] | (u16)mask;
}

void HalIspMaskInt7(HAL_ISP_HANDLE hnd, u32 mask)
{
    IspHalHandle_t *handle = (void *)hnd;

    *(volatile u16 *)((volatile u8 *)handle->isp0_cfg + 0x100) = *(volatile u16 *)((volatile u8 *)handle->isp0_cfg + 0x100) | (u16)g_u32IspIrqMaskDefDisable[6] | (u16)mask;
}

void HalIspUnMaskInt1(HAL_ISP_HANDLE hnd, u32 mask)
{
    IspHalHandle_t *handle = (void *)hnd;

    *(volatile u16 *)((volatile u8 *)handle->isp0_cfg + 0xa0) = *(volatile u16 *)((volatile u8 *)handle->isp0_cfg + 0xa0) & ~(u16)mask;
}

void HalIspUnMaskInt2(HAL_ISP_HANDLE hnd, u32 mask)
{
    IspHalHandle_t *handle = (void *)hnd;

    *(volatile u16 *)((volatile u8 *)handle->isp0_cfg + 0xb0) = *(volatile u16 *)((volatile u8 *)handle->isp0_cfg + 0xb0) & ~(u16)mask;
}

void HalIspUnMaskInt3(HAL_ISP_HANDLE hnd, u32 mask)
{
    IspHalHandle_t *handle = (void *)hnd;

    *(volatile u16 *)((volatile u8 *)handle->isp0_cfg + 0xc0) = *(volatile u16 *)((volatile u8 *)handle->isp0_cfg + 0xc0) & ~(u16)mask;
}

void HalIspUnMaskInt4(HAL_ISP_HANDLE hnd, u32 mask)
{
    IspHalHandle_t *handle = (void *)hnd;

    *(volatile u16 *)((volatile u8 *)handle->isp0_cfg + 0xd0) = *(volatile u16 *)((volatile u8 *)handle->isp0_cfg + 0xd0) & ~(u16)mask;
}

void HalIspUnMaskInt5(HAL_ISP_HANDLE hnd, u32 mask)
{
    IspHalHandle_t *handle = (void *)hnd;

    *(volatile u16 *)((volatile u8 *)handle->isp0_cfg + 0xe0) = *(volatile u16 *)((volatile u8 *)handle->isp0_cfg + 0xe0) & ~(u16)mask;
}

void HalIspUnMaskInt6(HAL_ISP_HANDLE hnd, u32 mask)
{
    IspHalHandle_t *handle = (void *)hnd;

    *(volatile u16 *)((volatile u8 *)handle->isp0_cfg + 0xf0) = *(volatile u16 *)((volatile u8 *)handle->isp0_cfg + 0xf0) & ~(u16)mask;
}

void HalIspUnMaskInt7(HAL_ISP_HANDLE hnd, u32 mask)
{
    IspHalHandle_t *handle = (void *)hnd;

    *(volatile u16 *)((volatile u8 *)handle->isp0_cfg + 0x100) = *(volatile u16 *)((volatile u8 *)handle->isp0_cfg + 0x100) & ~(u16)mask;
}

inline void HalIspClearInt(HAL_ISP_HANDLE hnd, volatile u32 *clear, u32 int_num)
{
    *clear |= (0x01 << int_num);
}

void HalIspClearIntAll(HAL_ISP_HANDLE hnd)
{
    IspHalHandle_t *handle = (void *)hnd;

    handle->isp0_cfg->reg_c_irq_clr00 = 0xff;
    handle->isp0_cfg->reg_c_irq_clr01 = 0xff;
    handle->isp0_cfg->reg_c_irq_clr20 = 0xbf;
    handle->isp0_cfg->reg_c_irq_clr21 = 0xef;
    handle->isp0_cfg->reg_c_irq_clr30 = 0x9f;
    handle->isp0_cfg->reg_c_irq_clr31 = 0x7f;
    handle->isp0_cfg->reg_c_irq_clr40 = 0xff;
    handle->isp0_cfg->reg_c_irq_clr41 = 0x3f;
    handle->isp0_cfg->reg_c_irq_clr50 = 0xdb;
    handle->isp0_cfg->reg_c_irq_clr51 = 0x6;
    handle->isp0_cfg->reg_c_irq_clr60 = 0;
    handle->isp0_cfg->reg_c_irq_clr61 = 0;
    handle->isp0_cfg->reg_c_irq_clr70 = 0xf8;
    handle->isp0_cfg->reg_c_irq_clr71 = 0xc0;
}

void HalIspEnableIrq(HAL_ISP_HANDLE hnd, u32 u32GroupId, u32 mask, u32 u32Enable)
{
    u32 uVar1;

    if (u32GroupId < 7)
    {
        if (u32Enable == 0)
        {
            uVar1 = mask | g_u32IspIrqMaskDefDisable[u32GroupId];
        }
        else
            uVar1 = g_u32IspIrqMaskDefDisable[u32GroupId] & ~mask;
        g_u32IspIrqMaskDefDisable[u32GroupId] = uVar1;
    }
}

void HalIspCheckIrq(HAL_ISP_HANDLE hnd, u32 u32GroupId, u32 mask, u32 *pStatus)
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

u32 HalIspGetSgdmaMiscStatus(HAL_ISP_HANDLE hnd, u32 uIntr)
{
    volatile iford_reg_sgwdma *piVar1;
    IspHalHandle_t *handle = (void *)hnd;

    if (uIntr == 0xc)
    {
        piVar1 = (iford_reg_sgwdma *)handle->isp_rdma_cfg[0].sgr_chn[0];
    }
    else if (uIntr == 0xd)
    {
        piVar1 = (iford_reg_sgwdma *)handle->isp_rdma_cfg[0].sgr_chn[1];
    }
    else
    {
        if (uIntr != 0xf)
            return 0;
        piVar1 = handle->isp_imgdma_cfg.sgw420_chn[0];
    }
    return (u32)piVar1->reg_wevent_status;
}

void HalIspMaskClearSgdmaMisc(HAL_ISP_HANDLE hnd, u32 uIntr, u32 clear)
{
    int iVar1;
    volatile u8 *pClr;

    if (uIntr == 0xc)
    {
        iVar1 = *(int *)((int)hnd + 0x1b0);
    }
    else if (uIntr == 0xd)
    {
        iVar1 = *(int *)((int)hnd + 0x1b4);
    }
    else
    {
        if (uIntr != 0xf)
            return;
        iVar1 = *(int *)((int)hnd + 0x134);
    }
    pClr = (volatile u8 *)(iVar1 + 0x40);
    clear |= *pClr;
    *pClr = (*pClr & 0) | (u8)clear;
}

u32 HalIspGetSgdmaMiscInfo(HAL_ISP_HANDLE hnd, u32 uIntr)
{
    volatile iford_reg_sgrdma *piVar1;
    volatile iford_reg_sgwdma *piVar2;
    u32 uVar3;
    IspHalHandle_t *handle = (void *)hnd;

    if (uIntr == 0xc)
    {
        piVar1 = handle->isp_rdma_cfg[0].sgr_chn[0];
        piVar1->reg_rinfo_sel = 0x11;
        uVar3 = (u32)handle->isp_rdma_cfg[0].sgr_chn[0]->reg_rinfo_0;
        piVar2 = (iford_reg_sgwdma *)handle->isp_rdma_cfg[0].sgr_chn[0];
    }
    else if (uIntr == 0xd)
    {
        piVar1 = handle->isp_rdma_cfg[0].sgr_chn[1];
        piVar1->reg_rinfo_sel = 0x11;
        uVar3 = (u32)handle->isp_rdma_cfg[0].sgr_chn[1]->reg_rinfo_0;
        piVar2 = (iford_reg_sgwdma *)handle->isp_rdma_cfg[0].sgr_chn[1];
    }
    else
    {
        if (uIntr != 0xf)
            return 0;
        piVar2 = handle->isp_imgdma_cfg.sgw420_chn[0];
        piVar2->reg_winfo_sel = 0x11;
        uVar3 = (u32)handle->isp_imgdma_cfg.sgw420_chn[0]->reg_winfo_0;
        piVar2 = handle->isp_imgdma_cfg.sgw420_chn[0];
    }
    return uVar3 | (u32)piVar2->reg_winfo_1 << 0x10;
}

void HalIspEnableIrqMapTable(HAL_ISP_HANDLE hnd, IspIrqMode_e eMode, u32 u32Enable)
{
    u32 i;

    if (hnd == NULL)
        return;

    for (i = 0; i < sizeof(g_stHalIspIrqMapTable) / sizeof(IspIsrMap_t); i++)
    {
        if (g_stHalIspIrqMapTable[i].u32IrqMode == eMode)
        {
            HalIspEnableIrq(hnd, g_stHalIspIrqMapTable[i].u32IrqGroup, g_stHalIspIrqMapTable[i].u32IrqMask, u32Enable);
            break;
        }
    }
}

int HalIspCheckIrqMapTable(u32 nDevId, HAL_ISP_HANDLE hnd, IspIrqMode_e eMode, IspIrqStatus_e *eStatus, u32 *u4ArrayStatus)
{
    IspHalHandle_t *handle = (void *)hnd;
    MS_BOOL MVar1;
    int iVar2;
    u32 uVar3;
    u32 uVar4;
    IspIrqStatus_e IVar5;
    u32 uVar6;

    if ((hnd == (HAL_ISP_HANDLE)0x0) || (*eStatus = E_ISP_IRQ_NONE, eMode != E_ISP_IRQ_WDMA420))
        return -1;
    uVar6 = *u4ArrayStatus;
    iVar2 = HalIspIsExtWdma420();
    if (iVar2 != 0)
    {
        if ((int)(uVar6 << 0x15) < 0)
        {
            IVar5 = *eStatus | E_ISP_IRQ_FRAMEDONE;
        }
        else
        {
            if (-1 < (int)(*u4ArrayStatus << 0x13))
                goto LAB_60026d06;
            IVar5 = *eStatus | E_ISP_IRQ_VSYNC;
        }
        *eStatus = IVar5;
    }
LAB_60026d06:
    MVar1 = HalIspIsFrameMode(hnd);
    if (MVar1 != 0)
    {
        uVar6 = u4ArrayStatus[2];
        if (((int)(uVar6 << 0x13) < 0) && (uVar3 = HalIspGetSgdmaMiscStatus(hnd,0xc), (int)(uVar3 << 0x19) < 0))
            *eStatus = *eStatus | E_ISP_IRQ_CRC_FAIL;
        if (((int)(uVar6 << 0x12) < 0) && (uVar6 = HalIspGetSgdmaMiscStatus(hnd,0xd), (int)(uVar6 << 0x19) < 0))
            *eStatus = *eStatus | E_ISP_IRQ_CRC_FAIL;
    }
    uVar4 = 0;
    if (((*eStatus & E_ISP_IRQ_ISPIF_VSYNC) != E_ISP_IRQ_NONE) && (uVar4 = *(volatile u8 *)handle->isp0_cfg & 1, (*(volatile u8 *)handle->isp0_cfg & 1) != 0))
    {
        *eStatus = *eStatus | E_ISP_IRQ_VSYNC;
        uVar4 = 0;
    }
    return uVar4;
}

void HalIspSetSensorFrameCount(u32 nDevId, u32 nFrame)
{
    g_u32SensorFrameCount[nDevId] = nFrame;
}

u32 HalIspGetSensorFrameCount(u32 nDevId)
{
    return g_u32SensorFrameCount[nDevId];
}

int HalIspIrqUpdateTimeStamp(u32 nDevId, unsigned int nIrqGroup, unsigned int nIrqId)
{
    int iVar1;
    CamOsTimespec_t tRes;

    if ((nIrqGroup < 7) && (nIrqId < 0x10))
    {
        CamOsGetTimeOfDay(&tRes);
        CamOsMemcpy(g_stIspIrqTS[nDevId][nIrqGroup].ts + nIrqId,&tRes,0x10);
        iVar1 = 0;
    }
    else
        iVar1 = -1;
    return iVar1;
}

void HalIspIrqUpdateFrameIntervalInfo(u32 nDevId, unsigned int nIrqEndGroup, unsigned int nIrqEndId, unsigned int nIrqStartGroup, unsigned int nIrqStartId)
{
    u32 dt;
    u32 u32TempBaseNanoSec;

    if (nIrqEndGroup >= ISP_INT_GROUP_MAX || nIrqEndId >= 16 || nIrqStartGroup >= ISP_INT_GROUP_MAX || nIrqStartId >= 16)
        return;

    if (nIrqEndGroup == nIrqStartGroup && nIrqEndId == nIrqStartId)
        u32TempBaseNanoSec = g_stIspFrameIntervalInfo[nDevId][nIrqEndGroup][nIrqEndId].u32PrevTickNanoSec;
    else
        u32TempBaseNanoSec = g_stIspIrqTS[nDevId][nIrqStartGroup].ts[nIrqStartId].nNanoSec;

    if (g_stIspIrqTS[nDevId][nIrqEndGroup].ts[nIrqEndId].nNanoSec > u32TempBaseNanoSec)
        dt = g_stIspIrqTS[nDevId][nIrqEndGroup].ts[nIrqEndId].nNanoSec - u32TempBaseNanoSec;
    else
        dt = 1000000000 + g_stIspIrqTS[nDevId][nIrqEndGroup].ts[nIrqEndId].nNanoSec - u32TempBaseNanoSec;

    if (dt < 500000000)
    {
        g_stIspFrameIntervalInfo[nDevId][nIrqEndGroup][nIrqEndId].u32FrameIntervalNanoSec = dt;
    }

    if (g_stIspIrqTS[nDevId][nIrqEndGroup].ts[nIrqEndId].nNanoSec == 0)
    {
        g_stIspFrameIntervalInfo[nDevId][nIrqEndGroup][nIrqEndId].u32FrameIntervalNanoSec = 0;
    }

    g_stIspFrameIntervalInfo[nDevId][nIrqEndGroup][nIrqEndId].u32PrevTickNanoSec = g_stIspIrqTS[nDevId][nIrqEndGroup].ts[nIrqEndId].nNanoSec;
}

int HalIspIrqUpdateLineCnt(u32 nDevId, unsigned int nIrqGroup, unsigned int nIrqId, u32 u32LineCnt)
{
    if ((nIrqGroup < 7) && (nIrqId < 0x10))
    {
        g_u32IspIrqLineCnt[nDevId][nIrqGroup][nIrqId] = u32LineCnt;
        return 0;
    }
    return -1;
}

int HalIspIrqUpdateLineHitCnt(u32 nDevId, unsigned int nIrqGroup, unsigned int nIrqId, u32 u32LineCnt)
{
    int iVar1;

    if (((nIrqGroup < 7) && (nIrqId < 0x10)) && (u32LineCnt < 0x10))
    {
        iVar1 = 0;
        g_u32IspIrqLineCntStats[nDevId][nIrqGroup][nIrqId][u32LineCnt] = g_u32IspIrqLineCntStats[nDevId][nIrqGroup][nIrqId][u32LineCnt] + 1;
    }
    else
        iVar1 = -1;
    return iVar1;
}

void HalIspIrqClearCounter(u32 nDevId)
{
    IspFrameIntervalInfo_t *pIVar1;
    u32 *puVar2;
    int iVar3;
    IspIsrStatis_t *pIVar4;

    iVar3 = 0;
    pIVar1 = (IspFrameIntervalInfo_t *)(g_stIspFrameIntervalInfo + nDevId);
    pIVar4 = g_stIspInts + nDevId;
    do
    {
        pIVar4->nIspIntCnt[0] = 0;
        iVar3 = iVar3 + 1;
        CamOsMemset(pIVar1,0,8);
        pIVar1 = pIVar1 + 1;
        pIVar4 = (IspIsrStatis_t *)(pIVar4->nIspIntCnt + 1);
    } while (iVar3 != 0x10);
    iVar3 = 0;
    pIVar1 = g_stIspFrameIntervalInfo[nDevId][1];
    puVar2 = g_stIspInts[nDevId].nIspInt2Cnt;
    do
    {
        *puVar2 = 0;
        iVar3 = iVar3 + 1;
        CamOsMemset(pIVar1,0,8);
        pIVar1 = pIVar1 + 1;
        puVar2 = puVar2 + 1;
    } while (iVar3 != 0x10);
    iVar3 = 0;
    pIVar1 = g_stIspFrameIntervalInfo[nDevId][2];
    puVar2 = g_stIspInts[nDevId].nIspInt3Cnt;
    do
    {
        *puVar2 = 0;
        iVar3 = iVar3 + 1;
        CamOsMemset(pIVar1,0,8);
        pIVar1 = pIVar1 + 1;
        puVar2 = puVar2 + 1;
    } while (iVar3 != 0x10);
    iVar3 = 0;
    pIVar1 = g_stIspFrameIntervalInfo[nDevId][3];
    puVar2 = g_stIspInts[nDevId].nIspInt4Cnt;
    do
    {
        *puVar2 = 0;
        iVar3 = iVar3 + 1;
        CamOsMemset(pIVar1,0,8);
        pIVar1 = pIVar1 + 1;
        puVar2 = puVar2 + 1;
    } while (iVar3 != 0x10);
    iVar3 = 0;
    pIVar1 = g_stIspFrameIntervalInfo[nDevId][4];
    puVar2 = g_stIspInts[nDevId].nIspInt5Cnt;
    do
    {
        *puVar2 = 0;
        iVar3 = iVar3 + 1;
        CamOsMemset(pIVar1,0,8);
        pIVar1 = pIVar1 + 1;
        puVar2 = puVar2 + 1;
    } while (iVar3 != 0x10);
    iVar3 = 0;
    pIVar1 = g_stIspFrameIntervalInfo[nDevId][5];
    puVar2 = g_stIspInts[nDevId].nIspInt6Cnt;
    do
    {
        *puVar2 = 0;
        iVar3 = iVar3 + 1;
        CamOsMemset(pIVar1,0,8);
        pIVar1 = pIVar1 + 1;
        puVar2 = puVar2 + 1;
    } while (iVar3 != 0x10);
    iVar3 = 0;
    pIVar1 = g_stIspFrameIntervalInfo[nDevId][6];
    puVar2 = g_stIspInts[nDevId].nIspInt7Cnt;
    do
    {
        iVar3 = iVar3 + 1;
        *puVar2 = 0;
        CamOsMemset(pIVar1,0,8);
        pIVar1 = pIVar1 + 1;
        puVar2 = puVar2 + 1;
    } while (iVar3 != 0x10);
    g_u32IspFrameDoneIntCnt[nDevId][0] = 0;
    g_u32IspFrameDoneIntCnt[nDevId][1] = 0;
    g_u32IspFrameDoneIntCnt[nDevId][2] = 0;
    g_u32IspFrameDoneIntCnt[nDevId][3] = 0;
}

u32 HalIspGetIrqFrameDoneCount(u32 nDevId, u32 nCh)
{
    return g_u32IspFrameDoneIntCnt[nDevId][nCh];
}

void HalIspSetIrqResetIpFlag(u32 nDevId, u32 nFlag)
{
    g_nIspResetIpFlag[nDevId] = nFlag;
}

u32 *HalIspGetIrqResetIpFlag(u32 nDevId)
{
    return g_nIspResetIpFlag + nDevId;
}

void HalIspSetIrqResetIpStatus(u32 nDevId, u32 nStatus)
{
    g_nIsIrqResetedIp[nDevId] = nStatus;
}

u32 HalIspGetIrqResetIpStatus(u32 nDevId)
{
    return g_nIsIrqResetedIp[nDevId];
}

int HalIspIrqResetIpByFlag(u32 nDevId, HAL_ISP_HANDLE hal, u32 *pResetFlag)
{
    u32 uVar1;
    u32 uVar2;

    if (hal == (HAL_ISP_HANDLE)0x0)
    {
        uVar2 = 0xffffffff;
    }
    else if ((*pResetFlag == 0) || (uVar2 = (g_nIspDbgSkipFuncFlag & 0xfffff) >> 0x13, (int)(g_nIspDbgSkipFuncFlag << 0xc) < 0))
    {
        uVar2 = 0;
    }
    else
    {
        HalIspIrqResetIp(hal,*pResetFlag & 0xffff7fff);
        uVar1 = 0;
        if ((*pResetFlag & 0x8000) != 0)
            uVar1 = *pResetFlag & 0xffff7fff;
        *pResetFlag = uVar1;
        HalIspSetIrqResetIpStatus(nDevId,1);
    }
    return uVar2;
}

void HalIspIsrPrintDbgLog(HAL_ISP_HANDLE hal)
{
    u16 uVar1;
    u16 uVar2;
    u16 uVar3;
    u32 uVar4;
    volatile iford_reg_isp0 *piVar5;
    volatile iford_reg_isp2 *piVar6;
    IspHalHandle_t *handle = (void *)hal;

    uVar4 = IspLogGetEn();
    if ((int)(uVar4 << 0x1f) < 0)
    {
        piVar5 = handle->isp0_cfg;
        CamOsPrintf("[Isp0][Frm:%d,%d][L:%d]\n",piVar5->reg_isp_frm_init_cnt, piVar5->reg_isp_frm_done_cnt, *((volatile u8 *)piVar5 + 0x90) | (*((volatile u8 *)piVar5 + 0x91) & 0x1f) << 8);
    }
    uVar4 = IspLogGetEn();
    if ((int)(uVar4 << 0x1f) < 0)
    {
        piVar6 = handle->isp2_cfg;
        CamOsPrintf("[Isp1][L:%d,%d][P:%d,%d]\n", *((volatile u8 *)piVar6 + 0xa0) | (*((volatile u8 *)piVar6 + 0xa1) & 0x1f) << 8, *((volatile u8 *)piVar6 + 0xa8) | (*((volatile u8 *)piVar6 + 0xa9) & 0x1f) << 8, *((volatile u8 *)piVar6 + 0xa4) | (*((volatile u8 *)piVar6 + 0xa5) & 0x1f) << 8, *((volatile u8 *)piVar6 + 0xac) | (*((volatile u8 *)piVar6 + 0xad) & 0x1f) << 8);
    }
    uVar4 = IspLogGetEn();
    if ((int)(uVar4 << 0x1f) < 0)
    {
        uVar1 = HalIspReadRegWithBankAddr(0x1215e2);
        uVar2 = HalIspReadRegWithBankAddr(0x1227be);
        uVar3 = HalIspReadRegWithBankAddr(0x1228be);
        uVar4 = HalIspVifGetSensorMask(handle);
        CamOsPrintf("[SCL:0x%x, 0x%x, 0x%x][Vif:0x%x]\n",(u32)uVar1,(u32)uVar2,(u32)uVar3,uVar4);
    }
    if ((int)(handle->isp2_cfg->reg_isp_doctor_en << 0x1f) < 0)
    {
        uVar4 = IspLogGetEn();
        if ((int)(uVar4 << 0x1f) < 0)
        {
            piVar6 = handle->isp2_cfg;
            CamOsPrintf("[d0][0x%x,0x%x,0x%x,0x%x,0x%x,0x%x]\n",(u32)piVar6->reg_isp_doctor_port0_status, (u32)piVar6->reg_isp_doctor_port1_status, (u32)piVar6->reg_isp_doctor_port2_status, (u32)piVar6->reg_isp_doctor_port3_status, (u32)piVar6->reg_isp_doctor_port4_status, (u32)piVar6->reg_isp_doctor_port5_status);
        }
        uVar4 = IspLogGetEn();
        if ((int)(uVar4 << 0x1f) < 0)
        {
            piVar6 = handle->isp2_cfg;
            CamOsPrintf("[d1][0x%x,0x%x,0x%x,0x%x,0x%x,0x%x]\n",(u32)piVar6->reg_isp_doctor_port6_status, (u32)piVar6->reg_isp_doctor_port7_status, (u32)piVar6->reg_isp_doctor_port8_status, (u32)piVar6->reg_isp_doctor_port9_status, (u32)piVar6->reg_isp_doctor_port10_status, (u32)piVar6->reg_isp_doctor_port11_status);
        }
    }
}

u32 HalIspIsr(u32 nDevId, HAL_ISP_HANDLE hal, long unsigned int *pu32IspIsrParamWQ, IspIrqMode_e eMode, IspIrqStatus_e *eStatus)
{
    u8 bVar1;
    u16 uVar2;
    u16 uVar3;
    u16 uVar4;
    u16 uVar5;
    u32 u32LineCnt;
    u32 uVar6;
    u32 uVar7;
    u32 uVar8;
    u32 uVar9;
    u32 uVar10;
    u32 u4Clear[7];
    u32 u4Status[7];
    IspHalHandle_t *handle = (void *)hal;

    memset(u4Clear,0,0x1c);
    u4Status[0] = HalIspGetIntStatus1(handle);
    u4Status[1] = HalIspGetIntStatus2(handle);
    u4Status[2] = HalIspGetIntStatus3(handle);
    u4Status[3] = HalIspGetIntStatus4(handle);
    u4Status[4] = HalIspGetIntStatus5(handle);
    u4Status[5] = HalIspGetIntStatus6(handle);
    u4Status[6] = HalIspGetIntStatus7(handle);
    u32LineCnt = HalIspGetDbgInputLineCnt(handle);
    uVar2 = HalIspGetFifoMaxValid(handle,E_ISP_DMA_PIPE0);
    uVar3 = HalIspExtWdmaGetLineCnt(handle);
    uVar8 = (u32)uVar3;
    uVar3 = HalIspGetDebugFenceID(handle,0);
    uVar4 = HalIspGetDebugFenceID(handle,1);
    bVar1 = HalIspIsFrameMode(handle);
    g_u16IspFrameModeEn[nDevId] = (u16)bVar1;
    uVar5 = HalIspGetDebugFenceID(handle,7);
    g_u16IspChMap[nDevId] = uVar5;
    HalIspCheckIrqMapTable(nDevId,handle,eMode,eStatus,u4Status);
    uVar6 = 0;
    if ((u4Status[0] & 0x1000) != 0)
    {
        HalIspClearInt(0, u4Clear, 0xc);
        g_stIspInts[nDevId].nIspIntCnt[0xc] = g_stIspInts[nDevId].nIspIntCnt[0xc] + 1;
        HalIspIrqUpdateTimeStamp(nDevId,0,0xc);
        HalIspIrqUpdateFrameIntervalInfo(nDevId,0,0xc,0,0xc);
        HalIspIrqUpdateLineCnt(nDevId,0,0xc,u32LineCnt);
        HalIspIrqUpdateLineHitCnt(nDevId,0,0xc,u32LineCnt);
        uVar9 = g_stIspInts[nDevId].nFrameCount + 1;
        g_stIspInts[nDevId].nFrameCount = uVar9;
        HalIspSetSensorFrameCount(nDevId,uVar9);
        uVar6 = IspLogGetEn();
        if ((int)(uVar6 << 0x1c) < 0)
            CamOsPrintf("\0014\nFS(%d)(%d)(%d)\n",(u32)uVar2,(u32)uVar3,(u32)uVar4);
        uVar6 = IspLogGetEn();
        if ((int)(uVar6 << 0x1d) < 0)
            IspLogPrintTimeStamp("iFS\n");
        uVar6 = 1;
    }
    if ((int)(u4Status[0] << 0x12) < 0)
    {
        HalIspClearInt(0, u4Clear, 0xd);
        g_stIspInts[nDevId].nIspIntCnt[0xd] = g_stIspInts[nDevId].nIspIntCnt[0xd] + 1;
    }
    if ((int)(u4Status[0] << 0x1f) < 0)
    {
        HalIspClearInt(0, u4Clear, 0);
        g_stIspInts[nDevId].nIspIntCnt[0] = g_stIspInts[nDevId].nIspIntCnt[0] + 1;
        HalIspIrqUpdateTimeStamp(nDevId,0,0);
        HalIspIrqUpdateFrameIntervalInfo(nDevId,0,0,0,0);
    }
    if ((int)(u4Status[0] << 0x1e) < 0)
    {
        HalIspClearInt(0, u4Clear, 1);
        g_stIspInts[nDevId].nIspIntCnt[1] = g_stIspInts[nDevId].nIspIntCnt[1] + 1;
    }
    if ((int)(u4Status[0] << 0x1d) < 0)
    {
        HalIspClearInt(0, u4Clear, 2);
        g_stIspInts[nDevId].nIspIntCnt[2] = g_stIspInts[nDevId].nIspIntCnt[2] + 1;
    }
    if ((int)(u4Status[0] << 0x1c) < 0)
    {
        HalIspClearInt(0, u4Clear, 3);
        g_stIspInts[nDevId].nIspIntCnt[3] = g_stIspInts[nDevId].nIspIntCnt[3] + 1;
    }
    if ((int)(u4Status[0] << 0x16) < 0)
    {
        HalIspClearInt(0, u4Clear, 9);
        g_stIspInts[nDevId].nIspIntCnt[9] = g_stIspInts[nDevId].nIspIntCnt[9] + 1;
        HalIspIrqUpdateTimeStamp(nDevId,0,9);
        HalIspIrqUpdateFrameIntervalInfo(nDevId,0,9,0,0xc);
    }
    if ((int)(u4Status[0] << 0x15) < 0)
    {
        g_uRdmaDoneStatus = 0;
        HalIspClearInt(0, u4Clear, 10);
        if (g_u16IspFrameModeEn[nDevId] == 0)
            HalIspIrqResetIpByFlag(nDevId,handle,g_nIspResetIpFlag + nDevId);
        HalIspIrqUpdateTimeStamp(nDevId,0,10);
        HalIspIrqUpdateFrameIntervalInfo(nDevId,0,10,0,0xc);
        g_stIspInts[nDevId].nIspIntCnt[10] = g_stIspInts[nDevId].nIspIntCnt[10] + 1;
        uVar7 = IspLogGetEn();
        if ((int)(uVar7 << 0x1c) < 0)
            CamOsPrintf("\0014IDLE(%d)(F0 %d)(F1 %d)\n\n",(u32)uVar2,(u32)uVar3,(u32)uVar4);
    }
    if ((int)(u4Status[0] << 0x11) < 0)
    {
        HalIspClearInt(0, u4Clear, 0xe);
        g_stIspInts[nDevId].nIspIntCnt[0xe] = g_stIspInts[nDevId].nIspIntCnt[0xe] + 1;
    }
    if ((int)(u4Status[0] << 0x10) < 0)
    {
        HalIspClearInt(0, u4Clear, 0xf);
        g_stIspInts[nDevId].nIspIntCnt[0xf] = g_stIspInts[nDevId].nIspIntCnt[0xf] + 1;
    }
    if ((int)(u4Status[2] << 0x1c) < 0)
    {
        g_uRdmaDoneStatus = 1;
        HalIspClearInt(0, u4Clear + 2, 3);
        g_stIspInts[nDevId].nIspInt3Cnt[3] = g_stIspInts[nDevId].nIspInt3Cnt[3] + 1;
    }
    if ((int)(u4Status[2] << 0x13) < 0)
    {
        HalIspClearInt(0, u4Clear + 2, 0xc);
        g_stIspInts[nDevId].nIspInt3Cnt[0xc] = g_stIspInts[nDevId].nIspInt3Cnt[0xc] + 1;
        uVar9 = HalIspGetSgdmaMiscStatus(handle,0xc);
        HalIspMaskClearSgdmaMisc(handle,0xc,uVar9);
        uVar7 = IspLogGetEn();
        if ((int)(uVar7 << 0x1c) < 0)
            CamOsPrintf("\0014[RDMA0 MISC]=0x%x.",uVar9);
    }
    if ((int)(u4Status[2] << 0x12) < 0)
    {
        HalIspClearInt(0, u4Clear + 2, 0xd);
        g_stIspInts[nDevId].nIspInt3Cnt[0xd] = g_stIspInts[nDevId].nIspInt3Cnt[0xd] + 1;
        uVar9 = HalIspGetSgdmaMiscStatus(handle,0xd);
        HalIspMaskClearSgdmaMisc(handle,0xd,uVar9);
        uVar7 = IspLogGetEn();
        if ((int)(uVar7 << 0x1c) < 0)
            CamOsPrintf("\0014[RDMA1 MISC]=0x%x.",uVar9);
    }
    if ((int)(u4Status[1] << 0x1f) < 0)
    {
        HalIspClearInt(0, u4Clear + 1, 0);
        g_stIspInts[nDevId].nIspInt2Cnt[0] = g_stIspInts[nDevId].nIspInt2Cnt[0] + 1;
    }
    if ((int)(u4Status[1] << 0x1e) < 0)
    {
        HalIspClearInt(0, u4Clear + 1, 1);
        g_stIspInts[nDevId].nIspInt2Cnt[1] = g_stIspInts[nDevId].nIspInt2Cnt[1] + 1;
    }
    if ((int)(u4Status[1] << 0x1d) < 0)
    {
        HalIspClearInt(0, u4Clear + 1, 2);
        g_stIspInts[nDevId].nIspInt2Cnt[2] = g_stIspInts[nDevId].nIspInt2Cnt[2] + 1;
    }
    if ((int)(u4Status[1] << 0x1c) < 0)
    {
        HalIspClearInt(0, u4Clear + 1, 3);
        g_stIspInts[nDevId].nIspInt2Cnt[3] = g_stIspInts[nDevId].nIspInt2Cnt[3] + 1;
    }
    if ((int)(u4Status[1] << 0x1b) < 0)
    {
        HalIspClearInt(0, u4Clear + 1, 4);
        g_stIspInts[nDevId].nIspInt2Cnt[4] = g_stIspInts[nDevId].nIspInt2Cnt[4] + 1;
    }
    if ((int)(u4Status[1] << 0x1a) < 0)
    {
        HalIspClearInt(0, u4Clear + 1, 5);
        g_stIspInts[nDevId].nIspInt2Cnt[5] = g_stIspInts[nDevId].nIspInt2Cnt[5] + 1;
    }
    if ((int)(u4Status[1] << 0x12) < 0)
    {
        HalIspClearInt(0, u4Clear + 1, 0xd);
        g_stIspInts[nDevId].nIspInt2Cnt[0xd] = g_stIspInts[nDevId].nIspInt2Cnt[0xd] + 1;
    }
    if ((int)(u4Status[1] << 0x11) < 0)
    {
        uVar6 = uVar6 | 2;
        HalIspClearInt(0, u4Clear + 1, 0xe);
        g_stIspInts[nDevId].nIspInt2Cnt[0xe] = g_stIspInts[nDevId].nIspInt2Cnt[0xe] + 1;
        HalIspIrqUpdateTimeStamp(nDevId,1,0xe);
        HalIspIrqUpdateFrameIntervalInfo(nDevId,1,0xe,0,0xc);
        uVar2 = HalIspGetRdmaFenceID(handle,E_ISP_DMA_PIPE0);
        uVar3 = HalIspGetRdmaFenceID(handle,E_ISP_DMA_PIPE1);
        uVar7 = uVar3 & 3;
        *pu32IspIsrParamWQ = (u32)uVar2 + uVar7 * 0x10000 + (g_stIspFrameIntervalInfo[nDevId][1][0xe].u32FrameIntervalNanoSec / 100000) * 0x100000;
        if (g_u16IspFrameModeEn[nDevId] != 0)
        {
            uVar10 = g_stIspFrameIntervalInfo[nDevId][1][0xe].u32FrameIntervalNanoSec;
            g_u32IspFrameDoneIntCnt[nDevId][uVar7] = g_u32IspFrameDoneIntCnt[nDevId][uVar7] + 1;
            g_u32IspFrameDonePeriod[nDevId][uVar7] = uVar10 / 1000;
        }
        uVar7 = IspLogGetEn();
        if ((int)(uVar7 << 0x1d) < 0)
            IspLogPrintTimeStamp("iFE");
    }
    if ((int)(u4Status[3] << 0x1e) < 0)
    {
        handle->isp0_cfg->reg_c_irq_mask4 = handle->isp0_cfg->reg_c_irq_mask4 | 2;
        HalIspClearInt(0, u4Clear + 3, 1);
        HalIspIrqUpdateLineCnt(nDevId,3,1,u32LineCnt);
        g_stIspInts[nDevId].nIspInt4Cnt[1] = g_stIspInts[nDevId].nIspInt4Cnt[1] + 1;
        HalIspIrqUpdateTimeStamp(nDevId,3,1);
        HalIspIrqUpdateFrameIntervalInfo(nDevId,3,1,0,0xc);
    }
    if ((int)(u4Status[3] << 0x1a) < 0)
    {
        HalIspClearInt(0, u4Clear + 3, 5);
        HalIspIrqUpdateLineCnt(nDevId,3,5,u32LineCnt);
        g_stIspInts[nDevId].nIspInt4Cnt[5] = g_stIspInts[nDevId].nIspInt4Cnt[5] + 1;
    }
    if ((int)(u4Status[3] << 0x1d) < 0)
    {
        HalIspClearInt(0, u4Clear + 3, 2);
        HalIspIrqUpdateLineCnt(nDevId,3,2,u32LineCnt);
        g_stIspInts[nDevId].nIspInt4Cnt[2] = g_stIspInts[nDevId].nIspInt4Cnt[2] + 1;
    }
    if ((int)(u4Status[3] << 0x1f) < 0)
    {
        HalIspClearInt(0, u4Clear + 3, 0);
        g_stIspInts[nDevId].nIspInt4Cnt[0] = g_stIspInts[nDevId].nIspInt4Cnt[0] + 1;
    }
    if ((int)(u4Status[3] << 0x1c) < 0)
    {
        uVar6 = uVar6 | 0x4000;
        handle->isp0_cfg->reg_c_irq_mask4 = handle->isp0_cfg->reg_c_irq_mask4 | 8;
        HalIspClearInt(0, u4Clear + 3, 3);
        g_stIspInts[nDevId].nIspInt4Cnt[3] = g_stIspInts[nDevId].nIspInt4Cnt[3] + 1;
    }
    if ((int)(u4Status[3] << 0x18) < 0)
    {
        HalIspClearInt(0, u4Clear + 3, 7);
        g_stIspInts[nDevId].nIspInt4Cnt[7] = g_stIspInts[nDevId].nIspInt4Cnt[7] + 1;
    }
    if ((int)(u4Status[3] << 0x15) < 0)
    {
        HalIspClearInt(0, u4Clear + 3, 10);
        g_stIspInts[nDevId].nIspInt4Cnt[10] = g_stIspInts[nDevId].nIspInt4Cnt[10] + 1;
    }
    if ((int)(u4Status[3] << 0x14) < 0)
    {
        HalIspClearInt(0, u4Clear + 3, 0xb);
        g_stIspInts[nDevId].nIspInt4Cnt[0xb] = g_stIspInts[nDevId].nIspInt4Cnt[0xb] + 1;
    }
    if ((int)(u4Status[3] << 0x1b) < 0)
    {
        HalIspClearInt(0, u4Clear + 3, 4);
        g_stIspInts[nDevId].nIspInt4Cnt[4] = g_stIspInts[nDevId].nIspInt4Cnt[4] + 1;
    }
    if ((int)(u4Status[4] << 0x1e) < 0)
    {
        HalIspClearInt(0, u4Clear + 4, 1);
        uVar6 = uVar6 | 0x100;
        g_stIspInts[nDevId].nIspInt5Cnt[1] = g_stIspInts[nDevId].nIspInt5Cnt[1] + 1;
    }
    if ((int)(u4Status[4] << 0x1b) < 0)
    {
        HalIspClearInt(0, u4Clear + 4, 4);
        uVar6 = uVar6 | 0x200;
        g_stIspInts[nDevId].nIspInt5Cnt[4] = g_stIspInts[nDevId].nIspInt5Cnt[4] + 1;
    }
    if ((int)(u4Status[4] << 0x18) < 0)
    {
        HalIspClearInt(0, u4Clear + 4, 7);
        uVar6 = uVar6 | 0x400;
        g_stIspInts[nDevId].nIspInt5Cnt[7] = g_stIspInts[nDevId].nIspInt5Cnt[7] + 1;
    }
    if ((int)(u4Status[6] << 0x11) < 0)
    {
        HalIspClearInt(0, u4Clear + 6, 0xe);
        g_stIspInts[nDevId].nIspInt7Cnt[0xe] = g_stIspInts[nDevId].nIspInt7Cnt[0xe] + 1;
    }
    if ((int)(u4Status[6] << 0x10) < 0)
    {
        HalIspClearInt(0, u4Clear + 6, 0xf);
        g_stIspInts[nDevId].nIspInt7Cnt[0xf] = g_stIspInts[nDevId].nIspInt7Cnt[0xf] + 1;
        uVar9 = HalIspGetSgdmaMiscStatus(handle,0xf);
        HalIspMaskClearSgdmaMisc(handle,0xf,uVar9);
        uVar7 = IspLogGetEn();
        if ((int)(uVar7 << 0x1c) < 0)
            CamOsPrintf("\0014[WDMA420 MISC]=0x%x.",uVar9);
    }
    if ((int)(u4Status[4] << 0x1f) < 0)
    {
        HalIspClearInt(0, u4Clear + 4, 0);
        uVar6 = uVar6 | 4;
        g_stIspInts[nDevId].nIspInt5Cnt[0] = g_stIspInts[nDevId].nIspInt5Cnt[0] + 1;
    }
    if ((int)(u4Status[4] << 0x1c) < 0)
    {
        HalIspClearInt(0, u4Clear + 4, 3);
        uVar6 = uVar6 | 8;
        g_stIspInts[nDevId].nIspInt5Cnt[3] = g_stIspInts[nDevId].nIspInt5Cnt[3] + 1;
    }
    if ((int)(u4Status[4] << 0x19) < 0)
    {
        HalIspClearInt(0, u4Clear + 4, 6);
        uVar6 = uVar6 | 0x800;
        g_stIspInts[nDevId].nIspInt5Cnt[6] = g_stIspInts[nDevId].nIspInt5Cnt[6] + 1;
    }
    if ((int)(u4Status[5] << 0x1f) < 0)
    {
        HalIspClearInt(0, u4Clear + 5, 0);
        uVar6 = uVar6 | 0x10000;
        g_stIspInts[nDevId].nIspInt6Cnt[0] = g_stIspInts[nDevId].nIspInt6Cnt[0] + 1;
    }
    if ((int)(u4Status[2] << 0x1b) < 0)
    {
        HalIspClearInt(0, u4Clear + 2, 4);
        uVar6 = uVar6 | 0x20;
        g_stIspInts[nDevId].nIspInt3Cnt[4] = g_stIspInts[nDevId].nIspInt3Cnt[4] + 1;
    }
    if ((int)(u4Status[0] << 0x19) < 0)
    {
        HalIspClearInt(0, u4Clear, 6);
        HalIspIsrPrintDbgLog(handle);
        if ((handle->isp1_cfg->reg_srcp0_aff_sel == 0) || (((int)(handle->isp0_cfg->reg_isp_hdr_clk_en << 0x1f) < 0 && (handle->isp1_cfg->reg_srcp1_aff_sel == 0))))
        {
            if (g_u16IspFrameModeEn[nDevId] == 0)
            {
                if (handle->isp_hdr_cfg->reg_hdr_en == 0)
                {
                    uVar9 = 0x103;
                }
                else
                    uVar9 = 0x113;
            }
            else
                uVar9 = 0;
            g_nIspResetIpFlag[nDevId] = uVar9;
        }
        HalIspIrqResetIpByFlag(nDevId,handle,g_nIspResetIpFlag + nDevId);
        g_stIspInts[nDevId].nIspIntCnt[6] = g_stIspInts[nDevId].nIspIntCnt[6] + 1;
        if (g_u16IspFrameModeEn[nDevId] != 0)
            uVar6 = uVar6 | 0x1000000;
        uVar7 = IspLogGetEn();
        if ((int)(uVar7 << 0x1e) < 0)
            CamOsPrintf("[%d]ISP P0 FIFO FULL(%d)(%d)\n",nDevId,u32LineCnt,uVar8);
    }
    if ((int)(u4Status[0] << 0x18) < 0)
    {
        HalIspClearInt(0, u4Clear, 7);
        HalIspIsrPrintDbgLog(handle);
        if ((handle->isp1_cfg->reg_srcp0_aff_sel == 1) || (((int)(handle->isp0_cfg->reg_isp_hdr_clk_en << 0x1f) < 0 && (handle->isp1_cfg->reg_srcp1_aff_sel == 1))))
        {
            if (g_u16IspFrameModeEn[nDevId] == 0)
            {
                if (handle->isp_hdr_cfg->reg_hdr_en == 0)
                {
                    uVar9 = 0x203;
                }
                else
                    uVar9 = 0x213;
            }
            else
                uVar9 = 0;
            g_nIspResetIpFlag[nDevId] = uVar9;
        }
        HalIspIrqResetIpByFlag(nDevId,handle,g_nIspResetIpFlag + nDevId);
        g_stIspInts[nDevId].nIspIntCnt[7] = g_stIspInts[nDevId].nIspIntCnt[7] + 1;
        if (g_u16IspFrameModeEn[nDevId] != 0)
            uVar6 = uVar6 | 0x2000000;
        uVar7 = IspLogGetEn();
        if ((int)(uVar7 << 0x1e) < 0)
            CamOsPrintf("[%d]ISP P1 FIFO FULL(%d)(%d)\n",nDevId,u32LineCnt,uVar8);
    }
    if ((int)(u4Status[0] << 0x17) < 0)
    {
        HalIspClearInt(0, u4Clear, 8);
        HalIspIsrPrintDbgLog(handle);
        if ((handle->isp1_cfg->reg_srcp0_aff_sel == 2) || (((int)(handle->isp0_cfg->reg_isp_hdr_clk_en << 0x1f) < 0 && (handle->isp1_cfg->reg_srcp1_aff_sel == 2))))
        {
            if (g_u16IspFrameModeEn[nDevId] == 0)
            {
                if (handle->isp_hdr_cfg->reg_hdr_en == 0)
                {
                    uVar9 = 0x403;
                }
                else
                    uVar9 = 0x413;
            }
            else
                uVar9 = 0;
            g_nIspResetIpFlag[nDevId] = uVar9;
        }
        HalIspIrqResetIpByFlag(nDevId,handle,g_nIspResetIpFlag + nDevId);
        g_stIspInts[nDevId].nIspIntCnt[8] = g_stIspInts[nDevId].nIspIntCnt[8] + 1;
        if (g_u16IspFrameModeEn[nDevId] != 0)
            uVar6 = uVar6 | 0x4000000;
        uVar7 = IspLogGetEn();
        if ((int)(uVar7 << 0x1e) < 0)
            CamOsPrintf("[%d]ISP P2 FIFO FULL(%d)(%d)\n",nDevId,u32LineCnt,uVar8);
    }
    if ((int)(u4Status[0] << 0x14) < 0)
    {
        HalIspClearInt(0, u4Clear, 0xb);
        if ((handle->isp1_cfg->reg_srcp0_aff_sel == 3) || (((int)(handle->isp0_cfg->reg_isp_hdr_clk_en << 0x1f) < 0 && (handle->isp1_cfg->reg_srcp1_aff_sel == 3))))
        {
            if (g_u16IspFrameModeEn[nDevId] == 0)
            {
                if (handle->isp_hdr_cfg->reg_hdr_en == 0)
                {
                    uVar9 = 0x803;
                }
                else
                    uVar9 = 0x813;
            }
            else
                uVar9 = 0;
            g_nIspResetIpFlag[nDevId] = uVar9;
        }
        HalIspIrqResetIpByFlag(nDevId,handle,g_nIspResetIpFlag + nDevId);
        g_stIspInts[nDevId].nIspIntCnt[0xb] = g_stIspInts[nDevId].nIspIntCnt[0xb] + 1;
        if (g_u16IspFrameModeEn[nDevId] != 0)
            uVar6 = uVar6 | 0x8000000;
        uVar7 = IspLogGetEn();
        if ((int)(uVar7 << 0x1e) < 0)
            CamOsPrintf("[%d]ISP P3 FIFO FULL(%d)(%d)\n",nDevId,u32LineCnt,uVar8);
    }
    if ((int)(u4Status[1] << 0x17) < 0)
    {
        HalIspClearInt(0, u4Clear + 1, 8);
        g_stIspInts[nDevId].nIspInt2Cnt[8] = g_stIspInts[nDevId].nIspInt2Cnt[8] + 1;
    }
    if ((int)(u4Status[1] << 0x16) < 0)
    {
        HalIspClearInt(0, u4Clear + 1, 9);
        g_stIspInts[nDevId].nIspInt2Cnt[9] = g_stIspInts[nDevId].nIspInt2Cnt[9] + 1;
    }
    if ((int)(u4Status[2] << 0x1e) < 0)
    {
        HalIspClearInt(0, u4Clear + 2, 1);
        g_stIspInts[nDevId].nIspInt3Cnt[1] = g_stIspInts[nDevId].nIspInt3Cnt[1] + 1;
    }
    if ((int)(u4Status[2] << 0x1d) < 0)
    {
        HalIspClearInt(0, u4Clear + 2, 2);
        g_stIspInts[nDevId].nIspInt3Cnt[2] = g_stIspInts[nDevId].nIspInt3Cnt[2] + 1;
    }
    if ((int)(u4Status[2] << 0x1f) < 0)
    {
        HalIspClearInt(0, u4Clear + 2, 0);
        g_stIspInts[nDevId].nIspInt3Cnt[0] = g_stIspInts[nDevId].nIspInt3Cnt[0] + 1;
        HalIspIrqUpdateTimeStamp(nDevId,2,0);
        HalIspIrqUpdateFrameIntervalInfo(nDevId,2,0,0,0xc);
    }
    if ((int)(u4Status[2] << 0x18) < 0)
    {
        HalIspClearInt(0, u4Clear + 2, 7);
        g_stIspInts[nDevId].nIspInt3Cnt[7] = g_stIspInts[nDevId].nIspInt3Cnt[7] + 1;
    }
    if ((int)(u4Status[2] << 0x16) < 0)
    {
        HalIspClearInt(0, u4Clear + 2, 9);
        g_stIspInts[nDevId].nIspInt3Cnt[9] = g_stIspInts[nDevId].nIspInt3Cnt[9] + 1;
    }
    if ((int)(u4Status[2] << 0x15) < 0)
    {
        HalIspClearInt(0, u4Clear + 2, 10);
        g_stIspInts[nDevId].nIspInt3Cnt[10] = g_stIspInts[nDevId].nIspInt3Cnt[10] + 1;
        uVar8 = IspLogGetEn();
        if ((int)(uVar8 << 0x1e) < 0)
            CamOsPrintf("[tnr rdma crc fail:%d(0x%x)]\n",g_stIspInts[nDevId].nIspInt3Cnt[10], (u32)handle->isp_tnr_dma_cfg.sgr_chn[0]->reg_revent_status);
        handle->isp_tnr_dma_cfg.sgr_chn[0]->reg_revent_clr = 0xff;
    }
    if ((int)(u4Status[1] << 0x18) < 0)
    {
        HalIspClearInt(0, u4Clear + 1, 7);
        g_stIspInts[nDevId].nIspInt2Cnt[7] = g_stIspInts[nDevId].nIspInt2Cnt[7] + 1;
    }
    if ((int)(u4Status[1] << 0x15) < 0)
    {
        HalIspClearInt(0, u4Clear + 1, 10);
        g_stIspInts[nDevId].nIspInt2Cnt[10] = g_stIspInts[nDevId].nIspInt2Cnt[10] + 1;
        HalIspIrqUpdateTimeStamp(nDevId,1,10);
        HalIspIrqUpdateFrameIntervalInfo(nDevId,1,10,0,0xc);
    }
    if ((int)(u4Status[1] << 0x14) < 0)
    {
        HalIspClearInt(0, u4Clear + 1, 0xb);
        g_nIspResetIpFlag[nDevId] = 1;
        HalIspIrqResetIpByFlag(nDevId,handle,g_nIspResetIpFlag + nDevId);
        g_stIspInts[nDevId].nIspInt2Cnt[0xb] = g_stIspInts[nDevId].nIspInt2Cnt[0xb] + 1;
        uVar8 = IspLogGetEn();
        if ((int)(uVar8 << 0x1e) < 0)
        {
            uVar2 = HalIspRotGetOutputLineCnt(handle);
            CamOsPrintf("[%d]ISP ROT ERROR(%d)\n",nDevId,(u32)uVar2);
        }
    }
    if ((int)(u4Status[1] << 0x13) < 0)
    {
        HalIspClearInt(0, u4Clear + 1, 0xc);
        g_stIspInts[nDevId].nIspInt2Cnt[0xc] = g_stIspInts[nDevId].nIspInt2Cnt[0xc] + 1;
    }
    if ((int)(u4Status[6] << 0x1c) < 0)
    {
        HalIspClearInt(0, u4Clear + 6, 3);
        g_stIspInts[nDevId].nIspInt7Cnt[3] = g_stIspInts[nDevId].nIspInt7Cnt[3] + 1;
    }
    if ((int)(u4Status[6] << 0x1b) < 0)
    {
        HalIspClearInt(0, u4Clear + 6, 4);
        g_stIspInts[nDevId].nIspInt7Cnt[4] = g_stIspInts[nDevId].nIspInt7Cnt[4] + 1;
    }
    if ((int)(u4Status[6] << 0x1a) < 0)
    {
        HalIspClearInt(0, u4Clear + 6, 5);
        g_stIspInts[nDevId].nIspInt7Cnt[5] = g_stIspInts[nDevId].nIspInt7Cnt[5] + 1;
    }
    if ((int)(u4Status[6] << 0x19) < 0)
    {
        HalIspClearInt(0, u4Clear + 6, 6);
        g_stIspInts[nDevId].nIspInt7Cnt[6] = g_stIspInts[nDevId].nIspInt7Cnt[6] + 1;
    }
    HalIspMaskClear1(handle,u4Clear[0]);
    HalIspMaskClear2(handle,u4Clear[1]);
    HalIspMaskClear3(handle,u4Clear[2]);
    HalIspMaskClear4(handle,u4Clear[3]);
    HalIspMaskClear5(handle,u4Clear[4]);
    HalIspMaskClear6(handle,u4Clear[5]);
    HalIspMaskClear7(handle,u4Clear[6]);
    return uVar6;
}

unsigned int HalIspGetIrqsCnt(u32 nDevId, unsigned int nId)
{
    switch (nId)
    {
        case 0:
            return g_stIspInts[nDevId].nIspInt4Cnt[1];
        case 1:
            return g_stIspInts[nDevId].nIspInt4Cnt[3];
        case 2:
            return g_stIspInts[nDevId].nIspInt4Cnt[4];
        case 3:
            return g_stIspInts[nDevId].nIspInt4Cnt[7];
        case 4:
            return g_stIspInts[nDevId].nIspInt4Cnt[0];
        case 5:
            return g_stIspInts[nDevId].nIspIntCnt[0xc];
        case 6:
            return g_stIspInts[nDevId].nIspInt2Cnt[0xe];
        case 7:
            return g_stIspInts[nDevId].nIspInt4Cnt[5];
        case 8:
            return g_stIspInts[nDevId].nIspIntCnt[10];
        case 9:
            return 1;
        default:
            return 0;
    }
}
