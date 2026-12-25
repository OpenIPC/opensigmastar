#include "../ifado_reg_isp0.h"
#include "../ifado_reg_isp1.h"
#include "../ifado_reg_isp2.h"
#include "../ifado_reg_isp_af1.h"
#include "../ifado_reg_isp_af.h"
#include "../ifado_reg_isp_alsc.h"
#include "../ifado_reg_isp_ci.h"
#include "../ifado_reg_isp_ct_spk.h"
#include "../ifado_reg_isp_decomp.h"
#include "../ifado_reg_isp_dmag_fbc.h"
#include "../ifado_reg_isp_dmag_fbd.h"
#include "../ifado_reg_isp_dmagr.h"
#include "../ifado_reg_isp_dmagw.h"
#include "../ifado_reg_isp_dnr00.h"
#include "../ifado_reg_isp_dnr01.h"
#include "../ifado_reg_isp_dnr02.h"
#include "../ifado_reg_isp_dnr03.h"
#include "../ifado_reg_isp_dobc.h"
#include "../ifado_reg_isp_dpc.h"
#include "../ifado_reg_isp_ee.h"
#include "../ifado_reg_isp_fbcd.h"
#include "../ifado_reg_isp_gain0.h"
#include "../ifado_reg_isp_tnr.h"
#include "../ifado_reg_isp_log.h"
#include "../ifado_reg_isp_lsc.h"
#include "../ifado_reg_isp_mlnr0.h"
#include "../ifado_reg_isp_mlnr1.h"
#include "../ifado_reg_isp_mload.h"
#include "../ifado_reg_isp_patgen.h"
#include "../ifado_reg_isp_pxl0.h"
#include "../ifado_reg_isp_pxl1.h"
#include "../ifado_reg_isp_rot.h"
#include "../ifado_reg_isp_shp0.h"
#include "../ifado_reg_isp_sta.h"
#include "../ifado_reg_isp_vif.h"
#include "../ifado_reg_isp_wdma420.h"
#include "../ifado_reg_isp_wdr0.h"
#include "../ifado_reg_isp_wdr1.h"
#include "../ifado_reg_isp_xnr.h"
#include "../ifado_reg_isp_xvr2.h"
#include "../ifado_reg_isp_xvr.h"
#include "../ifado_reg_isp_yee0.h"
#include "../ifado_reg_isp_yee10.h"
#include "../ifado_reg_isp_yee11.h"
#include "../ifado_reg_isp_yee12.h"
#include "../ifado_reg_isp_yee1.h"
#include "../ifado_reg_isp_yee2.h"
#include "../ifado_reg_isp_yuv0.h"
#include "../ifado_reg_isp_ldc.h"
#include "../ifado_reg_sgrdma.h"
#include "../ifado_reg_sgrgrp.h"
#include "../ifado_reg_sgwdma.h"
#include "../ifado_reg_sgwgrp.h"
#include "../../../../common/hal_common/mhal_common.h"
#include "../../../../sys/hal_common/mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "../hal_isp_af.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "../../../../../interface/include/isp/mhal_vpe_isp.h"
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
#include "../../../../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../../../../interface/include/sys/mi_sys_internal.h"
#include "../../../../sensor/mi/inc/mi_syscfg_sensor_datatype.h"
#include "../../../../../interface/include/sensor/drv_ss_cus_sensor.h"
#include "../../../../sensor/hal/pub/hal_sensor_if_pub.h"
#include "../../../../sensor/hal/chip/ifado/inc/hal_sensor_if.h"
#include "../../../../sensor/drv/inc/sensorif/drv_sensor_if.h"
#include "../../../../../interface/include/sensor/mi_sensor_internal.h"
#include "../../drv_isp.h"
#include "../../isplog.h"
#include "../../libcamera.h"
#include "../../isp_utility.h"
#include "../../../../vif/drv/pub/drv_wdma_isrcb.h"
#include "mi_vif_datatype.h"
#include "../../../../vif/drv/pub/drv_vif_internal.h"
#include "../../../../../interface/include/vif/mi_vif_internal.h"
#include "../../libcamera_private.h"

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

#define ISP_INT_GROUP_MAX 8
#define ISP_INT_FRAME_CH_MAX 32

static volatile u32 g_u32IspIrqMaskDefDisable[7] = {0xAB1F, 0xBBFF, 0x6DF0, 0xF774, 0xFFF6, 0xFFFF, 0xBFFF};

IspIsrStatis_t g_stIspInts[1];

u32 g_u32IspFrameDoneIntCnt[1][ISP_INT_FRAME_CH_MAX];

u32 g_u32IspFrameDonePeriod[1][ISP_INT_FRAME_CH_MAX];

u16 g_u16IspFrameModeEn[1];

u16 g_u16IspChMap[1];

static IspIsrMap_t g_stHalIspIrqMapTable[1] = {{E_ISP_IRQ_WDMA420, 0, 0x0400}};

static u32 g_u32SensorFrameCount[1];

IspIrqTimeStamp_t g_stIspIrqTS[1][ISP_INT_GROUP_MAX];

IspFrameIntervalInfo_t g_stIspFrameIntervalInfo[1][ISP_INT_GROUP_MAX][16];

u32 g_u32IspIrqLineCnt[1][ISP_INT_GROUP_MAX][16];

u32 g_u32IspIrqLineCntStats[1][ISP_INT_GROUP_MAX][16][16];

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
inline void HalIspClearInt(HAL_ISP_HANDLE hnd, volatile u32 *clear, u32 int_num);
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
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_mask = 0xFFFF;
    handle->isp0_cfg->reg_c_irq_mask2 = 0xFFFF;
    handle->isp0_cfg->reg_c_irq_mask3 = 0xFFFF;
    handle->isp0_cfg->reg_c_irq_mask4 = 0xFFFF;
    handle->isp0_cfg->reg_c_irq_mask5 = 0xFFFF;
    handle->isp0_cfg->reg_c_irq_mask6 = 0xFFFF;
    handle->isp0_cfg->reg_c_irq_mask7 = 0xFFFF;
}

void HalIspEnableInt(HAL_ISP_HANDLE hnd)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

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

    handle->isp0_cfg->reg_c_irq_mask = g_u32IspIrqMaskDefDisable[0];
    handle->isp0_cfg->reg_c_irq_mask2 = g_u32IspIrqMaskDefDisable[1];
    handle->isp0_cfg->reg_c_irq_mask3 = g_u32IspIrqMaskDefDisable[2];
    handle->isp0_cfg->reg_c_irq_mask4 = g_u32IspIrqMaskDefDisable[3];
    handle->isp0_cfg->reg_c_irq_mask5 = g_u32IspIrqMaskDefDisable[4];
    handle->isp0_cfg->reg_c_irq_mask6 = g_u32IspIrqMaskDefDisable[5];
    handle->isp0_cfg->reg_c_irq_mask7 = g_u32IspIrqMaskDefDisable[6];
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

inline void HalIspClearInt(HAL_ISP_HANDLE hnd, volatile u32 *clear, u32 int_num)
{
    *clear |= (0x01 << int_num);
}

void HalIspEnableIrq(HAL_ISP_HANDLE hnd, u32 u32GroupId, u32 mask, u32 u32Enable)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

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
    case 5:
        if (u32Enable)
            handle->isp0_cfg->reg_c_irq_mask6 &= ~mask;
        else
            handle->isp0_cfg->reg_c_irq_mask6 |= mask;
        break;
    case 6:
        if (u32Enable)
            handle->isp0_cfg->reg_c_irq_mask7 &= ~mask;
        else
            handle->isp0_cfg->reg_c_irq_mask7 |= mask;
        break;
    default:
        break;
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
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    switch (uIntr)
    {
    case 12:
        return handle->isp_rdma_cfg[0].sgr_chn[0]->reg_revent_status;
    case 15:
        return handle->isp_imgdma_cfg.sgw420_chn[0]->reg_wevent_status;
    default:
        return 0;
    }
}

void HalIspMaskClearSgdmaMisc(HAL_ISP_HANDLE hnd, u32 uIntr, u32 clear)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    switch (uIntr)
    {
    case 12:
        handle->isp_rdma_cfg[0].sgr_chn[0]->reg_revent_clr |= clear;
        break;
    case 15:
        handle->isp_imgdma_cfg.sgw420_chn[0]->reg_wevent_clr |= clear;
        break;
    default:
        break;
    }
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
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;
    u32 i;

    if (hnd == NULL)
        return -1;

    *eStatus = E_ISP_IRQ_NONE;

    for (i = 0; i < sizeof(g_stHalIspIrqMapTable) / sizeof(IspIsrMap_t); i++)
    {
        if (g_stHalIspIrqMapTable[i].u32IrqMode == eMode)
        {
            u32 u32Status = u4ArrayStatus[g_stHalIspIrqMapTable[i].u32IrqGroup];

            if (HalIspIsExtWdma420())
            {
                if (u32Status & g_stHalIspIrqMapTable[i].u32IrqMask)
                    *eStatus |= E_ISP_IRQ_FRAMEDONE;
                else if (u4ArrayStatus[0] & (0x01 << E_INT_P0_ISPIF_VSYNC))
                    *eStatus |= E_ISP_IRQ_VSYNC;
            }

            if (HalIspIsFrameMode(hnd))
            {
                if ((u4ArrayStatus[2] & (0x01 << 12)) && (HalIspGetSgdmaMiscStatus(hnd, 12) & 0x40))
                    *eStatus |= E_ISP_IRQ_CRC_FAIL;
            }

            if (*eStatus & E_ISP_IRQ_ISPIF_VSYNC)
            {
                if (handle->isp0_cfg->reg_en_isp)
                    *eStatus |= E_ISP_IRQ_VSYNC;
            }

            return 0;
        }
    }

    return -1;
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
    CamOsTimespec_t tRes;

    if (nIrqGroup >= ISP_INT_GROUP_MAX || nIrqId >= E_ISP_INT_MAX)
        return -1;

    CamOsGetTimeOfDay(&tRes);
    CamOsMemcpy(&g_stIspIrqTS[nDevId][nIrqGroup].ts[nIrqId], &tRes, sizeof(CamOsTimespec_t));

    return 0;
}

void HalIspIrqUpdateFrameIntervalInfo(u32 nDevId, unsigned int nIrqEndGroup, unsigned int nIrqEndId, unsigned int nIrqStartGroup, unsigned int nIrqStartId)
{
    u32 dt;
    u32 u32TempBaseNanoSec;

    if (nIrqEndGroup >= ISP_INT_GROUP_MAX || nIrqEndId >= E_ISP_INT_MAX || nIrqStartGroup >= ISP_INT_GROUP_MAX || nIrqStartId >= E_ISP_INT_MAX)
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

        if (g_stIspIrqTS[nDevId][nIrqEndGroup].ts[nIrqEndId].nNanoSec == 0)
            g_stIspFrameIntervalInfo[nDevId][nIrqEndGroup][nIrqEndId].u32FrameIntervalNanoSec = 0;
    }

    g_stIspFrameIntervalInfo[nDevId][nIrqEndGroup][nIrqEndId].u32PrevTickNanoSec = g_stIspIrqTS[nDevId][nIrqEndGroup].ts[nIrqEndId].nNanoSec;
}

int HalIspIrqUpdateLineCnt(u32 nDevId, unsigned int nIrqGroup, unsigned int nIrqId, u32 u32LineCnt)
{
    if (nIrqGroup >= ISP_INT_GROUP_MAX || nIrqId >= E_ISP_INT_MAX)
        return -1;

    g_u32IspIrqLineCnt[nDevId][nIrqGroup][nIrqId] = u32LineCnt;

    return 0;
}

int HalIspIrqUpdateLineHitCnt(u32 nDevId, unsigned int nIrqGroup, unsigned int nIrqId, u32 u32LineCnt)
{
    if (nIrqGroup >= ISP_INT_GROUP_MAX || nIrqId >= E_ISP_INT_MAX || u32LineCnt >= 16)
        return -1;

    g_u32IspIrqLineCntStats[nDevId][nIrqGroup][nIrqId][u32LineCnt]++;

    return 0;
}

void HalIspIrqClearCounter(u32 nDevId)
{
    int i;

    for (i = 0; i < E_ISP_INT_MAX; i++)
    {
        g_stIspInts[nDevId].nIspIntCnt[i] = 0;
        CamOsMemset(&g_stIspFrameIntervalInfo[nDevId][0][i], 0, sizeof(IspFrameIntervalInfo_t));
    }

    for (i = 0; i < E_ISP_INT_MAX; i++)
    {
        g_stIspInts[nDevId].nIspInt2Cnt[i] = 0;
        CamOsMemset(&g_stIspFrameIntervalInfo[nDevId][1][i], 0, sizeof(IspFrameIntervalInfo_t));
    }

    for (i = 0; i < E_ISP_INT_MAX; i++)
    {
        g_stIspInts[nDevId].nIspInt3Cnt[i] = 0;
        CamOsMemset(&g_stIspFrameIntervalInfo[nDevId][2][i], 0, sizeof(IspFrameIntervalInfo_t));
    }

    for (i = 0; i < E_ISP_INT_MAX; i++)
    {
        g_stIspInts[nDevId].nIspInt4Cnt[i] = 0;
        CamOsMemset(&g_stIspFrameIntervalInfo[nDevId][3][i], 0, sizeof(IspFrameIntervalInfo_t));
    }

    for (i = 0; i < E_ISP_INT_MAX; i++)
    {
        g_stIspInts[nDevId].nIspInt5Cnt[i] = 0;
        CamOsMemset(&g_stIspFrameIntervalInfo[nDevId][4][i], 0, sizeof(IspFrameIntervalInfo_t));
    }

    for (i = 0; i < E_ISP_INT_MAX; i++)
    {
        g_stIspInts[nDevId].nIspInt6Cnt[i] = 0;
        CamOsMemset(&g_stIspFrameIntervalInfo[nDevId][5][i], 0, sizeof(IspFrameIntervalInfo_t));
    }

    for (i = 0; i < E_ISP_INT_MAX; i++)
    {
        g_stIspInts[nDevId].nIspInt7Cnt[i] = 0;
        CamOsMemset(&g_stIspFrameIntervalInfo[nDevId][6][i], 0, sizeof(IspFrameIntervalInfo_t));
    }

    for (i = 0; i < ISP_INT_FRAME_CH_MAX; i++)
        g_u32IspFrameDoneIntCnt[nDevId][i] = 0;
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
    if (hal == NULL)
        return -1;

    if (*pResetFlag)
    {
        HalIspIrqResetIp(hal, *pResetFlag & ~0x8000);

        if (*pResetFlag & 0x8000)
            *pResetFlag &= ~0x8000;
        else
            *pResetFlag = 0;

        HalIspSetIrqResetIpStatus(nDevId, 1);
    }

    return 0;
}

void HalIspIsrPrintDbgLog(HAL_ISP_HANDLE hal)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hal;

    ISP_INT_LOG("[Isp0][Frm:%d,%d][L:%d]\n", handle->isp0_cfg->reg_isp_frm_init_cnt, handle->isp0_cfg->reg_isp_frm_done_cnt, handle->isp0_cfg->reg_isp_sensor_line_cnt);
    ISP_INT_LOG("[Isp1][L:%d,%d][P:%d,%d]\n", handle->isp2_cfg->reg_isp_out_line_cnt_sync, handle->isp2_cfg->reg_isp_out_line_cnt, handle->isp2_cfg->reg_isp_out_pixel_cnt_sync, handle->isp2_cfg->reg_isp_out_pixel_cnt);
    ISP_INT_LOG("[SCL:0x%x, 0x%x, 0x%x][Vif:0x%x]\n", HalIspReadRegWithBankAddr(0x1215E2), HalIspReadRegWithBankAddr(0x1227BE), HalIspReadRegWithBankAddr(0x1228BE), HalIspVifGetSensorMask(hal));

    if (handle->isp2_cfg->reg_isp_doctor_en)
        HalIspPrintDebugInfo(hal);

    IspHalDbgRegDump(hal, 1);
}

u32 HalIspIsr(u32 nDevId, HAL_ISP_HANDLE hal, long unsigned int *pu32IspIsrParamWQ, IspIrqMode_e eMode, IspIrqStatus_e *eStatus)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hal;
    u32 nIspIsrResultWQ = 0;
    volatile u32 u4Clear[7] = {0};
    volatile u32 u4Status[7];
    u32 u4LineCnt;
    u16 u16Fifo0MaxCnt;
    u16 u16ExtDmaLineCnt;
    u16 u16DebugFence0;
    u16 u16DebugFence1;
    u32 u32RdmaInfo;

    u4Status[0] = HalIspGetIntStatus1(hal);
    u4Status[1] = HalIspGetIntStatus2(hal);
    u4Status[2] = HalIspGetIntStatus3(hal);
    u4Status[3] = HalIspGetIntStatus4(hal);
    u4Status[4] = HalIspGetIntStatus5(hal);
    u4Status[5] = HalIspGetIntStatus6(hal);
    u4Status[6] = HalIspGetIntStatus7(hal);

    u4LineCnt = HalIspGetDbgInputLineCnt(hal);
    u16Fifo0MaxCnt = HalIspGetFifoMaxValid(hal, E_ISP_DMA_PIPE0);
    u16ExtDmaLineCnt = HalIspExtWdmaGetLineCnt(hal);
    u16DebugFence0 = HalIspGetDebugFenceID(hal, 0);
    u16DebugFence1 = HalIspGetDebugFenceID(hal, 1);
    g_u16IspFrameModeEn[nDevId] = HalIspGetDebugFenceID(hal, 6);
    g_u16IspChMap[nDevId] = HalIspGetDebugFenceID(hal, 7);

    HalIspCheckIrqMapTable(nDevId, hal, eMode, eStatus, (u32 *)u4Status);

    if (u4Status[0] & (0x01 << E_INT_P0_ISPIF_VSYNC))
    {
        HalIspClearInt(hal, &u4Clear[0], E_INT_P0_ISPIF_VSYNC);
        g_stIspInts[nDevId].nIspIntCnt[E_INT_P0_ISPIF_VSYNC]++;
        HalIspIrqUpdateTimeStamp(nDevId, 0, E_INT_P0_ISPIF_VSYNC);
        HalIspIrqUpdateFrameIntervalInfo(nDevId, 0, E_INT_P0_ISPIF_VSYNC, 0, E_INT_P0_ISPIF_VSYNC);
        HalIspIrqUpdateLineCnt(nDevId, 0, E_INT_P0_ISPIF_VSYNC, u4LineCnt);
        HalIspIrqUpdateLineHitCnt(nDevId, 0, E_INT_P0_ISPIF_VSYNC, u4LineCnt);
        g_stIspInts[nDevId].nFrameCount++;
        HalIspSetSensorFrameCount(nDevId, g_stIspInts[nDevId].nFrameCount);
        nIspIsrResultWQ |= ISP_IRQ_WQ_FRAME_START;
        ISP_INT_INFO("\nFS(%d)(%d)(%d)\n", u16Fifo0MaxCnt, u16DebugFence0, u16DebugFence1);
        if (IspLogGetEn() & 0x4)
            IspLogPrintTimeStamp("iFS\n");
    }

    if (u4Status[0] & (0x01 << E_INT_P1_ISPIF_VSYNC))
    {
        HalIspClearInt(hal, &u4Clear[0], E_INT_P1_ISPIF_VSYNC);
        g_stIspInts[nDevId].nIspIntCnt[E_INT_P1_ISPIF_VSYNC]++;
    }

    if (u4Status[0] & (0x01 << E_INT_P0_VIF_FS_RISING))
    {
        HalIspClearInt(hal, &u4Clear[0], E_INT_P0_VIF_FS_RISING);
        g_stIspInts[nDevId].nIspIntCnt[E_INT_P0_VIF_FS_RISING]++;
        HalIspIrqUpdateTimeStamp(nDevId, 0, E_INT_P0_VIF_FS_RISING);
        HalIspIrqUpdateFrameIntervalInfo(nDevId, 0, E_INT_P0_VIF_FS_RISING, 0, E_INT_P0_VIF_FS_RISING);
    }

    if (u4Status[0] & (0x01 << E_INT_P0_VIF_FS_FALLING))
    {
        HalIspClearInt(hal, &u4Clear[0], E_INT_P0_VIF_FS_FALLING);
        g_stIspInts[nDevId].nIspIntCnt[E_INT_P0_VIF_FS_FALLING]++;
    }

    if (u4Status[0] & (0x01 << E_INT_P1_VIF_FS_RISING))
    {
        HalIspClearInt(hal, &u4Clear[0], E_INT_P1_VIF_FS_RISING);
        g_stIspInts[nDevId].nIspIntCnt[E_INT_P1_VIF_FS_RISING]++;
    }

    if (u4Status[0] & (0x01 << E_INT_P1_VIF_FS_FALLING))
    {
        HalIspClearInt(hal, &u4Clear[0], E_INT_P1_VIF_FS_FALLING);
        g_stIspInts[nDevId].nIspIntCnt[E_INT_P1_VIF_FS_FALLING]++;
    }

    if (u4Status[0] & (0x01 << E_INT_ISP_BUSY_RISING_EDGE))
    {
        HalIspClearInt(hal, &u4Clear[0], E_INT_ISP_BUSY_RISING_EDGE);
        g_stIspInts[nDevId].nIspIntCnt[E_INT_ISP_BUSY_RISING_EDGE]++;
        HalIspIrqUpdateTimeStamp(nDevId, 0, E_INT_ISP_BUSY_RISING_EDGE);
        HalIspIrqUpdateFrameIntervalInfo(nDevId, 0, E_INT_ISP_BUSY_RISING_EDGE, 0, E_INT_P0_ISPIF_VSYNC);
    }

    if (u4Status[0] & (0x01 << E_INT_ISP_BUSY_FALLING_EDGE))
    {
        g_uRdmaDoneStatus = 0;
        HalIspClearInt(hal, &u4Clear[0], E_INT_ISP_BUSY_FALLING_EDGE);
        if (!g_u16IspFrameModeEn[nDevId])
            HalIspIrqResetIpByFlag(nDevId, hal, &g_nIspResetIpFlag[nDevId]);
        HalIspIrqUpdateTimeStamp(nDevId, 0, E_INT_ISP_BUSY_FALLING_EDGE);
        HalIspIrqUpdateFrameIntervalInfo(nDevId, 0, E_INT_ISP_BUSY_FALLING_EDGE, 0, E_INT_P0_ISPIF_VSYNC);
        g_stIspInts[nDevId].nIspIntCnt[E_INT_ISP_BUSY_FALLING_EDGE]++;
        ISP_INT_INFO("IDLE(%d)(F0 %d)(F1 %d)\n\n", u16Fifo0MaxCnt, u16DebugFence0, u16DebugFence1);
    }

    if (u4Status[0] & (0x01 << E_INT_P0_VSYNC_ERR))
    {
        HalIspClearInt(hal, &u4Clear[0], E_INT_P0_VSYNC_ERR);
        g_stIspInts[nDevId].nIspIntCnt[E_INT_P0_VSYNC_ERR]++;
    }

    if (u4Status[0] & (0x01 << E_INT_P1_VSYNC_ERR))
    {
        HalIspClearInt(hal, &u4Clear[0], E_INT_P1_VSYNC_ERR);
        g_stIspInts[nDevId].nIspIntCnt[E_INT_P1_VSYNC_ERR]++;
    }

    if (u4Status[0] & (0x01 << E_INT_P2_VIF_FS_FALLING))
    {
        HalIspClearInt(hal, &u4Clear[0], E_INT_P2_VIF_FS_FALLING);
        g_stIspInts[nDevId].nIspIntCnt[E_INT_P2_VIF_FS_FALLING]++;
    }

    if (u4Status[2] & (0x01 << 3))
    {
        g_uRdmaDoneStatus = 1;
        HalIspClearInt(hal, &u4Clear[2], 3);
        g_stIspInts[nDevId].nIspInt3Cnt[3]++;
    }

    if (u4Status[2] & (0x01 << 9))
    {
        HalIspClearInt(hal, &u4Clear[2], 9);
        g_stIspInts[nDevId].nIspInt3Cnt[9]++;
    }

    if (u4Status[2] & (0x01 << 12))
    {
        u32 uRdmaMiscStatus;

        HalIspClearInt(hal, &u4Clear[2], 12);
        g_stIspInts[nDevId].nIspInt3Cnt[12]++;
        uRdmaMiscStatus = HalIspGetSgdmaMiscStatus(hal, 12);
        HalIspMaskClearSgdmaMisc(hal, 12, uRdmaMiscStatus);
        ISP_INT_INFO("[RDMA0 MISC]=0x%x.", uRdmaMiscStatus);
    }

    if (u4Status[1] & (0x01 << 0))
    {
        HalIspClearInt(hal, &u4Clear[1], 0);
        g_stIspInts[nDevId].nIspInt2Cnt[0]++;
    }

    if (u4Status[1] & (0x01 << 1))
    {
        HalIspClearInt(hal, &u4Clear[1], 1);
        g_stIspInts[nDevId].nIspInt2Cnt[1]++;
    }

    if (u4Status[1] & (0x01 << 2))
    {
        HalIspClearInt(hal, &u4Clear[1], 2);
        g_stIspInts[nDevId].nIspInt2Cnt[2]++;
    }

    if (u4Status[1] & (0x01 << 13))
    {
        HalIspClearInt(hal, &u4Clear[1], 13);
        g_stIspInts[nDevId].nIspInt2Cnt[13]++;
    }

    if (u4Status[1] & (0x01 << 14))
    {
        u32 nCh;

        HalIspClearInt(hal, &u4Clear[1], 14);
        g_stIspInts[nDevId].nIspInt2Cnt[14]++;
        HalIspIrqUpdateTimeStamp(nDevId, 1, 14);
        HalIspIrqUpdateFrameIntervalInfo(nDevId, 1, 14, 0, E_INT_P0_ISPIF_VSYNC);
        nIspIsrResultWQ |= ISP_IRQ_WQ_FRAME_DONE;

        u32RdmaInfo = HalIspGetRdmaFenceID(hal, E_ISP_DMA_PIPE0);
        nCh = HalIspGetRdmaFenceID(hal, E_ISP_DMA_PIPE1) & (ISP_INT_FRAME_CH_MAX - 1);
        u32RdmaInfo += (nCh << 16);
        u32RdmaInfo += ((g_stIspFrameIntervalInfo[nDevId][1][14].u32FrameIntervalNanoSec / 100000) << 20);
        *pu32IspIsrParamWQ = u32RdmaInfo;

        if (g_u16IspFrameModeEn[nDevId])
        {
            g_u32IspFrameDoneIntCnt[nDevId][nCh]++;
            g_u32IspFrameDonePeriod[nDevId][nCh] = g_stIspFrameIntervalInfo[nDevId][1][14].u32FrameIntervalNanoSec / 1000;
        }

        if (IspLogGetEn() & 0x4)
            IspLogPrintTimeStamp("iFE");
    }

    if (u4Status[3] & (0x01 << 1))
    {
        HalIspClearInt(hal, &u4Clear[3], 1);
        HalIspIrqUpdateLineCnt(nDevId, 3, 1, u4LineCnt);
        g_stIspInts[nDevId].nIspInt4Cnt[1]++;
        HalIspIrqUpdateTimeStamp(nDevId, 3, 1);
        HalIspIrqUpdateFrameIntervalInfo(nDevId, 3, 1, 0, E_INT_P0_ISPIF_VSYNC);
    }

    if (u4Status[3] & (0x01 << 5))
    {
        HalIspClearInt(hal, &u4Clear[3], 5);
        HalIspIrqUpdateLineCnt(nDevId, 3, 5, u4LineCnt);
        g_stIspInts[nDevId].nIspInt4Cnt[5]++;
    }

    if (u4Status[3] & (0x01 << 2))
    {
        HalIspClearInt(hal, &u4Clear[3], 2);
        HalIspIrqUpdateLineCnt(nDevId, 3, 2, u4LineCnt);
        g_stIspInts[nDevId].nIspInt4Cnt[2]++;
    }

    if (u4Status[3] & (0x01 << 0))
    {
        HalIspClearInt(hal, &u4Clear[3], 0);
        g_stIspInts[nDevId].nIspInt4Cnt[0]++;
    }

    if (u4Status[3] & (0x01 << 3))
    {
        HalIspClearInt(hal, &u4Clear[3], 3);
        g_stIspInts[nDevId].nIspInt4Cnt[3]++;
    }

    if (u4Status[3] & (0x01 << 7))
    {
        HalIspClearInt(hal, &u4Clear[3], 7);
        g_stIspInts[nDevId].nIspInt4Cnt[7]++;
    }

    if (u4Status[3] & (0x01 << 11))
    {
        HalIspClearInt(hal, &u4Clear[3], 11);
        g_stIspInts[nDevId].nIspInt4Cnt[11]++;
    }

    if (u4Status[3] & (0x01 << 4))
    {
        HalIspClearInt(hal, &u4Clear[3], 4);
        g_stIspInts[nDevId].nIspInt4Cnt[4]++;
    }

    if (u4Status[4] & (0x01 << 1))
    {
        HalIspClearInt(hal, &u4Clear[4], 1);
        g_stIspInts[nDevId].nIspInt5Cnt[1]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_WDMA0_HIT_LINE_CNT;
    }

    if (u4Status[4] & (0x01 << 4))
    {
        HalIspClearInt(hal, &u4Clear[4], 4);
        g_stIspInts[nDevId].nIspInt5Cnt[4]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_WDMA1_HIT_LINE_CNT;
    }

    if (u4Status[6] & (0x01 << 14))
    {
        HalIspClearInt(hal, &u4Clear[6], 14);
        g_stIspInts[nDevId].nIspInt7Cnt[14]++;
    }

    if (u4Status[6] & (0x01 << 15))
    {
        u32 uWdma420MiscStatus;

        HalIspClearInt(hal, &u4Clear[6], 15);
        g_stIspInts[nDevId].nIspInt7Cnt[15]++;
        uWdma420MiscStatus = HalIspGetSgdmaMiscStatus(hal, 15);
        HalIspMaskClearSgdmaMisc(hal, 15, uWdma420MiscStatus);
        ISP_INT_INFO("[WDMA420 MISC]=0x%x.", uWdma420MiscStatus);
    }

    if (u4Status[4] & (0x01 << 0))
    {
        HalIspClearInt(hal, &u4Clear[4], 0);
        g_stIspInts[nDevId].nIspInt5Cnt[0]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_WDMA0_DONE;
    }

    if (u4Status[4] & (0x01 << 3))
    {
        HalIspClearInt(hal, &u4Clear[4], 3);
        g_stIspInts[nDevId].nIspInt5Cnt[3]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_WDMA1_DONE;
    }

    if (u4Status[0] & (0x01 << E_INT_P0_FIFO_FULL))
    {
        HalIspClearInt(hal, &u4Clear[0], E_INT_P0_FIFO_FULL);
        HalIspIsrPrintDbgLog(hal);

        if (handle->isp1_cfg->reg_srcp0_aff_sel == 0 || (handle->isp0_cfg->reg_isp_hdr_clk_en && handle->isp1_cfg->reg_srcp1_aff_sel == 0))
        {
            if (g_u16IspFrameModeEn[nDevId])
                g_nIspResetIpFlag[nDevId] = 0;
            else
                g_nIspResetIpFlag[nDevId] = handle->isp0_cfg->reg_isp_hdr_clk_en ? 0x113 : 0x101;
        }

        ISP_INT_ERR("[%d]ISP P0 FIFO FULL(%d)(%d),reset_flag:%d\n", nDevId, u4LineCnt, u16ExtDmaLineCnt, g_nIspResetIpFlag[nDevId]);
        HalIspIrqResetIpByFlag(nDevId, hal, &g_nIspResetIpFlag[nDevId]);
        g_stIspInts[nDevId].nIspIntCnt[E_INT_P0_FIFO_FULL]++;
        if (g_u16IspFrameModeEn[nDevId])
            nIspIsrResultWQ |= ISP_IRQ_WQ_P0_FIFO_FULL;
    }

    if (u4Status[0] & (0x01 << E_INT_P1_FIFO_FULL))
    {
        HalIspClearInt(hal, &u4Clear[0], E_INT_P1_FIFO_FULL);
        HalIspIsrPrintDbgLog(hal);

        if (handle->isp1_cfg->reg_srcp0_aff_sel == 1 || (handle->isp0_cfg->reg_isp_hdr_clk_en && handle->isp1_cfg->reg_srcp1_aff_sel == 1))
        {
            if (g_u16IspFrameModeEn[nDevId])
                g_nIspResetIpFlag[nDevId] = 0;
            else
                g_nIspResetIpFlag[nDevId] = handle->isp0_cfg->reg_isp_hdr_clk_en ? 0x213 : 0x202;
        }

        ISP_INT_ERR("[%d]ISP P1 FIFO FULL, reset_flag:%d\n", nDevId, g_nIspResetIpFlag[nDevId]);
        HalIspIrqResetIpByFlag(nDevId, hal, &g_nIspResetIpFlag[nDevId]);
        g_stIspInts[nDevId].nIspIntCnt[E_INT_P1_FIFO_FULL]++;
        if (g_u16IspFrameModeEn[nDevId])
            nIspIsrResultWQ |= ISP_IRQ_WQ_P1_FIFO_FULL;
    }

    if (u4Status[1] & (0x01 << 9))
    {
        HalIspClearInt(hal, &u4Clear[1], 9);
        g_stIspInts[nDevId].nIspInt2Cnt[9]++;
    }

    if (u4Status[2] & (0x01 << 1))
    {
        HalIspClearInt(hal, &u4Clear[2], 1);
        g_stIspInts[nDevId].nIspInt3Cnt[1]++;
    }

    if (u4Status[2] & (0x01 << 2))
    {
        HalIspClearInt(hal, &u4Clear[2], 2);
        g_stIspInts[nDevId].nIspInt3Cnt[2]++;
    }

    if (u4Status[2] & (0x01 << 0))
    {
        HalIspClearInt(hal, &u4Clear[2], 0);
        g_stIspInts[nDevId].nIspInt3Cnt[0]++;
        HalIspIrqUpdateTimeStamp(nDevId, 2, 0);
        HalIspIrqUpdateFrameIntervalInfo(nDevId, 2, 0, 0, E_INT_P0_ISPIF_VSYNC);
    }

    if (u4Status[1] & (0x01 << 10))
    {
        HalIspClearInt(hal, &u4Clear[1], 10);
        g_stIspInts[nDevId].nIspInt2Cnt[10]++;
        HalIspIrqUpdateTimeStamp(nDevId, 1, 10);
        HalIspIrqUpdateFrameIntervalInfo(nDevId, 1, 10, 0, E_INT_P0_ISPIF_VSYNC);
    }

    if (u4Status[1] & (0x01 << 11))
    {
        HalIspClearInt(hal, &u4Clear[1], 11);
        g_nIspResetIpFlag[nDevId] = 0x1;
        HalIspIrqResetIpByFlag(nDevId, hal, &g_nIspResetIpFlag[nDevId]);
        g_stIspInts[nDevId].nIspInt2Cnt[11]++;
        ISP_INT_ERR("[%d]ISP ROT ERROR(%d)\n", nDevId, HalIspRotGetOutputLineCnt(hal));
    }

    if (u4Status[2] & (0x01 << 15))
    {
        HalIspClearInt(hal, &u4Clear[2], 15);
        g_stIspInts[nDevId].nIspInt3Cnt[15]++;
    }

    HalIspMaskClear1(hal, u4Clear[0]);
    HalIspMaskClear2(hal, u4Clear[1]);
    HalIspMaskClear3(hal, u4Clear[2]);
    HalIspMaskClear4(hal, u4Clear[3]);
    HalIspMaskClear5(hal, u4Clear[4]);
    HalIspMaskClear6(hal, u4Clear[5]);
    HalIspMaskClear7(hal, u4Clear[6]);

    return nIspIsrResultWQ;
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
        return g_stIspInts[nDevId].nIspIntCnt[E_INT_P0_ISPIF_VSYNC];
    case 6:
        return g_stIspInts[nDevId].nIspInt2Cnt[14];
    case 7:
        return g_stIspInts[nDevId].nIspInt4Cnt[5];
    case 8:
        return g_stIspInts[nDevId].nIspIntCnt[E_INT_ISP_BUSY_FALLING_EDGE];
    case 9:
        return 1;
    default:
        return 0;
    }
}
