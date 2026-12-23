#include "../pub/Infinity6c_reg_dsc_dec0.h"
#include "../pub/Infinity6c_reg_dsc_dec1.h"
#include "../pub/Infinity6c_reg_dsc_enc0.h"
#include "../pub/Infinity6c_reg_dsc_enc1.h"
#include "../pub/Infinity6c_reg_isp_3dnr00.h"
#include "../pub/Infinity6c_reg_isp_3dnr01.h"
#include "../pub/Infinity6c_reg_isp_3dnr02.h"
#include "../pub/Infinity6c_reg_isp_3dnr03.h"
#include "../pub/Infinity6c_reg_isp_af.h"
#include "../pub/Infinity6c_reg_isp_af1.h"
#include "../pub/Infinity6c_reg_isp_alsc.h"
#include "../pub/Infinity6c_reg_isp_ci.h"
#include "../pub/Infinity6c_reg_isp_ct_spk.h"
#include "../pub/Infinity6c_reg_isp_decomp.h"
#include "../pub/Infinity6c_reg_isp_dmag_fbc.h"
#include "../pub/Infinity6c_reg_isp_dmag_fbd.h"
#include "../pub/Infinity6c_reg_isp_dmagr.h"
#include "../pub/Infinity6c_reg_isp_dmagw.h"
#include "../pub/Infinity6c_reg_isp_dpc.h"
#include "../pub/Infinity6c_reg_isp_ee.h"
#include "../pub/Infinity6c_reg_isp_fbcd.h"
#include "../pub/Infinity6c_reg_isp_fpn.h"
#include "../pub/Infinity6c_reg_isp_gain0.h"
#include "../pub/Infinity6c_reg_isp_gain1.h"
#include "../pub/Infinity6c_reg_isp_hdr.h"
#include "../pub/Infinity6c_reg_isp_hdr1.h"
#include "../pub/Infinity6c_reg_isp_ldc.h"
#include "../pub/Infinity6c_reg_isp_log.h"
#include "../pub/Infinity6c_reg_isp_lsc.h"
#include "../pub/Infinity6c_reg_isp_mlnr0.h"
#include "../pub/Infinity6c_reg_isp_mlnr1.h"
#include "../pub/Infinity6c_reg_isp_mload.h"
#include "../pub/Infinity6c_reg_isp_patgen.h"
#include "../pub/Infinity6c_reg_isp_pxl0.h"
#include "../pub/Infinity6c_reg_isp_pxl1.h"
#include "../pub/Infinity6c_reg_isp_rgbir.h"
#include "../pub/Infinity6c_reg_isp_rot.h"
#include "../pub/Infinity6c_reg_isp_shp.h"
#include "../pub/Infinity6c_reg_isp_sta.h"
#include "../pub/Infinity6c_reg_isp_tnr.h"
#include "../pub/Infinity6c_reg_isp_vif.h"
#include "../pub/Infinity6c_reg_isp_wdr0.h"
#include "../pub/Infinity6c_reg_isp_wdr1.h"
#include "../pub/Infinity6c_reg_isp_wdr2.h"
#include "../pub/Infinity6c_reg_isp_xnr_pfc.h"
#include "../pub/Infinity6c_reg_isp_xvr.h"
#include "../pub/Infinity6c_reg_isp_yee00.h"
#include "../pub/Infinity6c_reg_isp_yee01.h"
#include "../pub/Infinity6c_reg_isp_yee02.h"
#include "../pub/Infinity6c_reg_isp_yee10.h"
#include "../pub/Infinity6c_reg_isp_yee11.h"
#include "../pub/Infinity6c_reg_isp_yee12.h"
#include "../pub/Infinity6c_reg_isp_yuv.h"
#include "../pub/Infinity6c_reg_isp0.h"
#include "../pub/Infinity6c_reg_isp1.h"
#include "../pub/Infinity6c_reg_isp2.h"
#include "../pub/Infinity6c_reg_sc_linux.h"
#include "../pub/Infinity6c_reg_sgdma_grpr.h"
#include "../pub/Infinity6c_reg_sgdma_grpw.h"
#include "../pub/Infinity6c_reg_sgdmar.h"
#include "../pub/Infinity6c_reg_sgdmaw.h"
#include "cam_os_wrapper.h"
#include "../../../../common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../common/drv_ms_isp_general.h"
#include "../../../../common/hal_isp_cmdq_if.h"
#include "../pub/hal_isp.h"
#include "../inc/hal_isp_private.h"
#include "../pub/hal_interrupt_handler.h"
#include "../../../drv/inc/isplog.h"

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
#define ISP_ROT_READ_DBG(val)                                     \
    do                                                            \
    {                                                             \
        val |= handle->isp_rot_cfg->reg_rot_debug_out_1;          \
        val <<= 16;                                               \
        val |= handle->isp_rot_cfg->reg_rot_debug_out;            \
        val |= handle->isp_rot_cfg->reg_frame_id_rd ? 0x8000 : 0; \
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
void HalIspUnMaskInt1(ISP_HAL_HANDLE hnd, u32 mask);
void HalIspUnMaskInt2(ISP_HAL_HANDLE hnd, u32 mask);
void HalIspUnMaskInt3(ISP_HAL_HANDLE hnd, u32 mask);
void HalIspUnMaskInt4(ISP_HAL_HANDLE hnd, u32 mask);
void HalIspUnMaskInt5(ISP_HAL_HANDLE hnd, u32 mask);
void HalIspUnMaskInt6(ISP_HAL_HANDLE hnd, u32 mask);
void HalIspUnMaskInt7(ISP_HAL_HANDLE hnd, u32 mask);
inline void HalIspClearInt(ISP_HAL_HANDLE hnd, volatile u32 *clear, ISP_INT_STATUS_e int_num);
void HalIspClearIntAll(ISP_HAL_HANDLE hnd);
inline void HalIspEnableIrq(ISP_HAL_HANDLE hnd, u32 u32GroupId, u32 mask, u32 u32Enable);
void HalIspCheckIrq(ISP_HAL_HANDLE hnd, u32 u32GroupId, u32 mask, u32 *pStatus);
inline u32 HalIspGetSgdmaMiscStatus(ISP_HAL_HANDLE hnd, u32 uIntr);
inline void HalIspMaskClearSgdmaMisc(ISP_HAL_HANDLE hnd, u32 uIntr, u32 clear);
void HalIspEnableIrqMapTable(ISP_HAL_HANDLE hnd, IspIrqMode_e eMode, u32 u32Enable);
int HalIspCheckIrqMapTable(u32 nDevId, ISP_HAL_HANDLE hnd, IspIrqMode_e eMode, IspIrqStatus_e *eStatus, u32 u32Status1, u32 u32Status2, u32 u32Status3);
inline void HalIspSetSensorFrameCount(u32 nDevId, u32 nFrame);
u32 HalIspGetSensorFrameCount(u32 nDevId);
int HalIspIrqUpdateTimeStamp(u32 nDevId, unsigned int nIrqGroup, unsigned int nIrqId);
inline void HalIspIrqUpdateFrameIntervalInfo(u32 nDevId, unsigned int nIrqEndGroup, unsigned int nIrqEndId, unsigned int nIrqStartGroup, unsigned int nIrqStartId);
inline int HalIspIrqUpdateLineCnt(u32 nDevId, unsigned int nIrqGroup, unsigned int nIrqId, u32 u32LineCnt);
inline int HalIspIrqUpdateLineHitCnt(u32 nDevId, unsigned int nIrqGroup, unsigned int nIrqId, u32 u32LineCnt);
int HalIspIrqRotProcFramePeriod(u32 nDevId, ISP_HAL_HANDLE hnd);
void HalIspIrqClearCounter(u32 nDevId);
u32 HalIspGetIrqFrameDoneCount(u32 nDevId, u32 nCh);
void HalIspSetIrqResetIpFlag(u32 nDevId, u32 nFlag);
u32 *HalIspGetIrqResetIpFlag(u32 nDevId);
inline void HalIspSetIrqResetIpStatus(u32 nDevId, u32 nStatus);
u32 HalIspGetIrqResetIpStatus(u32 nDevId);
int HalIspIrqResetIpByFlag(u32 nDevId, ISP_HAL_HANDLE hal, u32 *pResetFlag);
void HalIspIsrPrintDbgLog(ISP_HAL_HANDLE hal);
u32 HalIspIsr(u32 nDevId, ISP_HAL_HANDLE hal, long unsigned int *pu32IspIsrParamWQ, IspIrqMode_e eMode, IspIrqStatus_e *eStatus);
int HalIspShowInts(u32 nDevId, char *sBuf, u32 nStrLen);
unsigned int HalIspGetIrqsCnt(u32 nDevId, unsigned int nId);

u32 g_u32IspHalIntDbgFlag = 1;

static volatile u32 g_u32IspIrqMaskDefDisable[7] = {0x203A, 0xB27F, 0x8980, 0xF174, 0xF924, 0xFFFF, 0xBFFF};

void HalIspDisableInt(ISP_HAL_HANDLE hnd)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_mask = 0xFFFF;
    handle->isp0_cfg->reg_c_irq_mask2 = 0xFFFF;
    handle->isp0_cfg->reg_c_irq_mask3 = 0xFFFF;
    handle->isp0_cfg->reg_c_irq_mask4 = 0xFFFF;
    handle->isp0_cfg->reg_c_irq_mask5 = 0xFFFF;
    handle->isp0_cfg->reg_c_irq_mask6 = 0xFFFF;
    handle->isp0_cfg->reg_c_irq_mask7 = 0xFFFF;

    HalIspClearIntAll(hnd);
}

void HalIspEnableInt(ISP_HAL_HANDLE hnd)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    HalIspClearIntAll(hnd);

    handle->isp0_cfg->reg_c_irq_mask = g_u32IspIrqMaskDefDisable[0];
    handle->isp0_cfg->reg_c_irq_mask2 = g_u32IspIrqMaskDefDisable[1];
    handle->isp0_cfg->reg_c_irq_mask3 = g_u32IspIrqMaskDefDisable[2];
    handle->isp0_cfg->reg_c_irq_mask4 = g_u32IspIrqMaskDefDisable[3];
    handle->isp0_cfg->reg_c_irq_mask5 = g_u32IspIrqMaskDefDisable[4];
    handle->isp0_cfg->reg_c_irq_mask6 = g_u32IspIrqMaskDefDisable[5];
    handle->isp0_cfg->reg_c_irq_mask7 = g_u32IspIrqMaskDefDisable[6];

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

void HalIspMaskIntAll(ISP_HAL_HANDLE hnd)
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

u32 HalIspGetIntStatus1(ISP_HAL_HANDLE hnd)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    return ~handle->isp0_cfg->reg_c_irq_mask & handle->isp0_cfg->reg_irq_final_status;
}

u32 HalIspGetIntStatus2(ISP_HAL_HANDLE hnd)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    return ~handle->isp0_cfg->reg_c_irq_mask2 & handle->isp0_cfg->reg_irq_final_status2;
}

u32 HalIspGetIntStatus3(ISP_HAL_HANDLE hnd)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    return ~handle->isp0_cfg->reg_c_irq_mask3 & handle->isp0_cfg->reg_irq_final_status3;
}

u32 HalIspGetIntStatus4(ISP_HAL_HANDLE hnd)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    return ~handle->isp0_cfg->reg_c_irq_mask4 & handle->isp0_cfg->reg_irq_final_status4;
}

u32 HalIspGetIntStatus5(ISP_HAL_HANDLE hnd)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    return ~handle->isp0_cfg->reg_c_irq_mask5 & handle->isp0_cfg->reg_irq_final_status5;
}

u32 HalIspGetIntStatus6(ISP_HAL_HANDLE hnd)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    return ~handle->isp0_cfg->reg_c_irq_mask6 & handle->isp0_cfg->reg_irq_final_status6;
}

u32 HalIspGetIntStatus7(ISP_HAL_HANDLE hnd)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    return ~handle->isp0_cfg->reg_c_irq_mask7 & handle->isp0_cfg->reg_irq_final_status7;
}

void HalIspMaskClear1(ISP_HAL_HANDLE hnd, u32 clear)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_force &= ~(u16)clear;
    handle->isp0_cfg->reg_c_irq_clr00 |= (u8)clear;
    handle->isp0_cfg->reg_c_irq_clr01 |= (u8)(clear >> 8);
}

void HalIspMaskClear2(ISP_HAL_HANDLE hnd, u32 clear)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_force2 &= ~(u16)clear;
    handle->isp0_cfg->reg_c_irq_clr20 |= (u8)clear;
    handle->isp0_cfg->reg_c_irq_clr21 |= (u8)(clear >> 8);
}

void HalIspMaskClear3(ISP_HAL_HANDLE hnd, u32 clear)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_force3 &= ~(u16)clear;
    handle->isp0_cfg->reg_c_irq_clr30 |= (u8)clear;
    handle->isp0_cfg->reg_c_irq_clr31 |= (u8)(clear >> 8);
}

void HalIspMaskClear4(ISP_HAL_HANDLE hnd, u32 clear)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_force4 &= ~(u16)clear;
    handle->isp0_cfg->reg_c_irq_clr40 |= (u8)clear;
    handle->isp0_cfg->reg_c_irq_clr41 |= (u8)(clear >> 8);
}

void HalIspMaskClear5(ISP_HAL_HANDLE hnd, u32 clear)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_force5 &= ~(u16)clear;
    handle->isp0_cfg->reg_c_irq_clr50 |= (u8)clear;
    handle->isp0_cfg->reg_c_irq_clr51 |= (u8)(clear >> 8);
}

void HalIspMaskClear6(ISP_HAL_HANDLE hnd, u32 clear)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_force6 &= ~(u16)clear;
    handle->isp0_cfg->reg_c_irq_clr60 |= (u8)clear;
    handle->isp0_cfg->reg_c_irq_clr61 |= (u8)(clear >> 8);
}

void HalIspMaskClear7(ISP_HAL_HANDLE hnd, u32 clear)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_force7 &= ~(u16)clear;
    handle->isp0_cfg->reg_c_irq_clr70 |= (u8)clear;
    handle->isp0_cfg->reg_c_irq_clr71 |= (u8)(clear >> 8);
}

void HalIspMaskInt1(ISP_HAL_HANDLE hnd, u32 mask)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_mask |= (g_u32IspIrqMaskDefDisable[0] | mask);
}

void HalIspMaskInt2(ISP_HAL_HANDLE hnd, u32 mask)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_mask2 |= (g_u32IspIrqMaskDefDisable[1] | mask);
}

void HalIspMaskInt3(ISP_HAL_HANDLE hnd, u32 mask)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_mask3 |= (g_u32IspIrqMaskDefDisable[2] | mask);
}

void HalIspMaskInt4(ISP_HAL_HANDLE hnd, u32 mask)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_mask4 |= (g_u32IspIrqMaskDefDisable[3] | mask);
}

void HalIspMaskInt5(ISP_HAL_HANDLE hnd, u32 mask)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_mask5 |= (g_u32IspIrqMaskDefDisable[4] | mask);
}

void HalIspMaskInt6(ISP_HAL_HANDLE hnd, u32 mask)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_mask6 |= (g_u32IspIrqMaskDefDisable[5] | mask);
}

void HalIspMaskInt7(ISP_HAL_HANDLE hnd, u32 mask)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_mask7 |= (g_u32IspIrqMaskDefDisable[6] | mask);
}

void HalIspUnMaskInt1(ISP_HAL_HANDLE hnd, u32 mask)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_mask &= ~mask;
}

void HalIspUnMaskInt2(ISP_HAL_HANDLE hnd, u32 mask)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_mask2 &= ~mask;
}

void HalIspUnMaskInt3(ISP_HAL_HANDLE hnd, u32 mask)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_mask3 &= ~mask;
}

void HalIspUnMaskInt4(ISP_HAL_HANDLE hnd, u32 mask)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_mask4 &= ~mask;
}

void HalIspUnMaskInt5(ISP_HAL_HANDLE hnd, u32 mask)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_mask5 &= ~mask;
}

void HalIspUnMaskInt6(ISP_HAL_HANDLE hnd, u32 mask)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_mask6 &= ~mask;
}

void HalIspUnMaskInt7(ISP_HAL_HANDLE hnd, u32 mask)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_mask7 &= ~mask;
}

inline void HalIspClearInt(ISP_HAL_HANDLE hnd, volatile u32 *clear, ISP_INT_STATUS_e int_num)
{
    *clear |= (0x01 << int_num);
}

void HalIspClearIntAll(ISP_HAL_HANDLE hnd)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    handle->isp0_cfg->reg_c_irq_clr00 = 0xFF;
    handle->isp0_cfg->reg_c_irq_clr01 = 0xFF;
    handle->isp0_cfg->reg_c_irq_clr20 = 0xBF;
    handle->isp0_cfg->reg_c_irq_clr21 = 0xEF;
    handle->isp0_cfg->reg_c_irq_clr30 = 0x9F;
    handle->isp0_cfg->reg_c_irq_clr31 = 0x7F;
    handle->isp0_cfg->reg_c_irq_clr40 = 0xFF;
    handle->isp0_cfg->reg_c_irq_clr41 = 0x3F;
    handle->isp0_cfg->reg_c_irq_clr50 = 0xDB;
    handle->isp0_cfg->reg_c_irq_clr51 = 0x06;
    handle->isp0_cfg->reg_c_irq_clr60 = 0x00;
    handle->isp0_cfg->reg_c_irq_clr61 = 0x00;
    handle->isp0_cfg->reg_c_irq_clr70 = 0xF8;
    handle->isp0_cfg->reg_c_irq_clr71 = 0xC0;
}

inline void HalIspEnableIrq(ISP_HAL_HANDLE hnd, u32 u32GroupId, u32 mask, u32 u32Enable)
{
    if (u32GroupId >= 7)
        return;

    if (u32Enable)
        g_u32IspIrqMaskDefDisable[u32GroupId] &= ~mask;
    else
        g_u32IspIrqMaskDefDisable[u32GroupId] |= mask;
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

inline u32 HalIspGetSgdmaMiscStatus(ISP_HAL_HANDLE hnd, u32 uIntr)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    switch (uIntr)
    {
    case 12:
        return handle->sgr0_cfg->reg_revent_status;
    case 13:
        return handle->sgr1_cfg->reg_revent_status;
    case 15:
        return handle->sgw420_cfg->reg_wevent_status;
    default:
        return 0;
    }
}

inline void HalIspMaskClearSgdmaMisc(ISP_HAL_HANDLE hnd, u32 uIntr, u32 clear)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hnd;

    switch (uIntr)
    {
    case 12:
        handle->sgr0_cfg->reg_revent_clr |= clear;
        break;
    case 13:
        handle->sgr1_cfg->reg_revent_clr |= clear;
        break;
    case 15:
        handle->sgw420_cfg->reg_wevent_clr |= clear;
        break;
    default:
        break;
    }
}

IspIsrStatis_t g_stIspInts[1];

static u32 g_u32IspFrameDoneIntCnt[1][8];

static u32 g_u32IspFrameDonePeriod[1][8];

static u16 g_u16IspFrameModeEn[1];

static u16 g_u16IspChMap[1];

static IspIsrMap_t g_stHalIspIrqMapTable[1] = {{E_ISP_IRQ_WDMA420, 0, 0x0400}};

void HalIspEnableIrqMapTable(ISP_HAL_HANDLE hnd, IspIrqMode_e eMode, u32 u32Enable)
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

int HalIspCheckIrqMapTable(u32 nDevId, ISP_HAL_HANDLE hnd, IspIrqMode_e eMode, IspIrqStatus_e *eStatus, u32 u32Status1, u32 u32Status2, u32 u32Status3)
{
    u32 i;
    u32 u32Status = 0;
    int sRet = -1;

    *eStatus = E_ISP_IRQ_NONE;

    for (i = 0; i < sizeof(g_stHalIspIrqMapTable) / sizeof(IspIsrMap_t); i++)
    {
        if (g_stHalIspIrqMapTable[i].u32IrqMode == eMode)
        {
            HalIspCheckIrq(hnd, g_stHalIspIrqMapTable[i].u32IrqGroup, g_stHalIspIrqMapTable[i].u32IrqMask, &u32Status);
            if (HalIspIsExtWdma420())
            {
                if (u32Status1 & (0x01 << E_INT_ISP_BUSY_FALLING_EDGE))
                    *eStatus |= E_ISP_IRQ_FRAMEDONE;

                if (u32Status1 & (0x01 << E_INT_P0_ISPIF_VSYNC))
                    *eStatus |= E_ISP_IRQ_VSYNC;

                if (u32Status1 & ((0x01 << E_INT_P0_FIFO_FULL) | (0x01 << E_INT_P1_FIFO_FULL) | (0x01 << E_INT_P2_FIFO_FULL) | (0x01 << E_INT_P3_FIFO_FULL)))
                {
                    if (!g_u16IspFrameModeEn[nDevId])
                        *eStatus |= E_ISP_IRQ_FIFOFULL;
                }

                if (u32Status2 & (0x01 << 11))
                {
                    if (!g_u16IspFrameModeEn[nDevId])
                        *eStatus |= E_ISP_IRQ_FRAMEDROP;
                }

                if (HalIspGetDebugFenceID(hnd, 11) == 0x5A5A)
                    *eStatus |= E_ISP_IRQ_FRAMEDROP;
            }

            if (HalIspIsFrameMode(hnd))
            {
                if (u32Status3 & (0x01 << 12))
                {
                    if (HalIspGetSgdmaMiscStatus(hnd, 12) & 0x40)
                        *eStatus |= E_ISP_IRQ_CRC_FAIL;
                }
            }
            sRet = 0;
            break;
        }
    }

    return sRet;
}

static u32 g_u32SensorFrameCount[1];

inline void HalIspSetSensorFrameCount(u32 nDevId, u32 nFrame)
{
    g_u32SensorFrameCount[nDevId] = nFrame;
}

u32 HalIspGetSensorFrameCount(u32 nDevId)
{
    return g_u32SensorFrameCount[nDevId];
}

IspIrqTimeStamp_t g_stIspIrqTS[1][7];

int HalIspIrqUpdateTimeStamp(u32 nDevId, unsigned int nIrqGroup, unsigned int nIrqId)
{
    CamOsTimespec_t tRes;

    if (nIrqGroup >= 7 || nIrqId >= E_ISP_INT_MAX)
        return -1;

    CamOsGetTimeOfDay(&tRes);
    g_stIspIrqTS[nDevId][nIrqGroup].ts[nIrqId] = tRes;

    return 0;
}

IspFrameIntervalInfo_t g_stIspFrameIntervalInfo[1][7][16];

inline void HalIspIrqUpdateFrameIntervalInfo(u32 nDevId, unsigned int nIrqEndGroup, unsigned int nIrqEndId, unsigned int nIrqStartGroup, unsigned int nIrqStartId)
{
    u32 dt;
    u32 u32TempBaseNanoSec;

    if (nIrqEndGroup >= 7 || nIrqEndId >= E_ISP_INT_MAX || nIrqStartGroup >= 7 || nIrqStartId >= E_ISP_INT_MAX)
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
        g_stIspFrameIntervalInfo[nDevId][nIrqEndGroup][nIrqEndId].u32FrameIntervalNanoSec = dt;

    if (g_stIspIrqTS[nDevId][nIrqEndGroup].ts[nIrqEndId].nNanoSec == 0)
        g_stIspFrameIntervalInfo[nDevId][nIrqEndGroup][nIrqEndId].u32FrameIntervalNanoSec = 0;

    g_stIspFrameIntervalInfo[nDevId][nIrqEndGroup][nIrqEndId].u32PrevTickNanoSec = g_stIspIrqTS[nDevId][nIrqEndGroup].ts[nIrqEndId].nNanoSec;
}

u32 g_u32IspIrqLineCnt[1][7][16];

u32 g_u32IspIrqLineCntStats[1][7][16][16];

inline int HalIspIrqUpdateLineCnt(u32 nDevId, unsigned int nIrqGroup, unsigned int nIrqId, u32 u32LineCnt)
{
    if (nIrqGroup >= 7 || nIrqId >= E_ISP_INT_MAX)
        return -1;

    g_u32IspIrqLineCnt[nDevId][nIrqGroup][nIrqId] = u32LineCnt;

    return 0;
}

inline int HalIspIrqUpdateLineHitCnt(u32 nDevId, unsigned int nIrqGroup, unsigned int nIrqId, u32 u32LineCnt)
{
    if (nIrqGroup >= 7 || nIrqId >= E_ISP_INT_MAX || u32LineCnt >= 16)
        return -1;

    g_u32IspIrqLineCntStats[nDevId][nIrqGroup][nIrqId][u32LineCnt]++;

    return 0;
}

int HalIspIrqRotProcFramePeriod(u32 nDevId, ISP_HAL_HANDLE hnd)
{

    return 0;
}

void HalIspIrqClearCounter(u32 nDevId)
{
    int i;

    for (i = 0; i < E_ISP_INT_MAX; i++)
    {
        g_stIspInts[nDevId].nIspIntCnt[i] = 0;
        g_stIspFrameIntervalInfo[nDevId][0][i].u32FrameIntervalNanoSec = g_stIspFrameIntervalInfo[nDevId][0][i].u32PrevTickNanoSec = 0;
    }

    for (i = 0; i < E_ISP_INT_MAX; i++)
    {
        g_stIspInts[nDevId].nIspInt2Cnt[i] = 0;
        g_stIspFrameIntervalInfo[nDevId][1][i].u32FrameIntervalNanoSec = g_stIspFrameIntervalInfo[nDevId][1][i].u32PrevTickNanoSec = 0;
    }

    for (i = 0; i < E_ISP_INT_MAX; i++)
    {
        g_stIspInts[nDevId].nIspInt3Cnt[i] = 0;
        g_stIspFrameIntervalInfo[nDevId][2][i].u32FrameIntervalNanoSec = g_stIspFrameIntervalInfo[nDevId][2][i].u32PrevTickNanoSec = 0;
    }

    for (i = 0; i < E_ISP_INT_MAX; i++)
    {
        g_stIspInts[nDevId].nIspInt4Cnt[i] = 0;
        g_stIspFrameIntervalInfo[nDevId][3][i].u32FrameIntervalNanoSec = g_stIspFrameIntervalInfo[nDevId][3][i].u32PrevTickNanoSec = 0;
    }

    for (i = 0; i < E_ISP_INT_MAX; i++)
    {
        g_stIspInts[nDevId].nIspInt5Cnt[i] = 0;
        g_stIspFrameIntervalInfo[nDevId][4][i].u32FrameIntervalNanoSec = g_stIspFrameIntervalInfo[nDevId][4][i].u32PrevTickNanoSec = 0;
    }

    for (i = 0; i < E_ISP_INT_MAX; i++)
    {
        g_stIspInts[nDevId].nIspInt6Cnt[i] = 0;
        g_stIspFrameIntervalInfo[nDevId][5][i].u32FrameIntervalNanoSec = g_stIspFrameIntervalInfo[nDevId][5][i].u32PrevTickNanoSec = 0;
    }

    for (i = 0; i < E_ISP_INT_MAX; i++)
    {
        g_stIspInts[nDevId].nIspInt7Cnt[i] = 0;
        g_stIspFrameIntervalInfo[nDevId][6][i].u32FrameIntervalNanoSec = g_stIspFrameIntervalInfo[nDevId][6][i].u32PrevTickNanoSec = 0;
    }

    for (i = 0; i < 8; i++)
        g_u32IspFrameDoneIntCnt[nDevId][i] = 0;
}

u32 HalIspGetIrqFrameDoneCount(u32 nDevId, u32 nCh)
{
    return g_u32IspFrameDoneIntCnt[nDevId][nCh];
}

static u32 g_nIspResetIpFlag[1];

void HalIspSetIrqResetIpFlag(u32 nDevId, u32 nFlag)
{
    g_nIspResetIpFlag[nDevId] = nFlag;
}

u32 *HalIspGetIrqResetIpFlag(u32 nDevId)
{
    return g_nIspResetIpFlag + nDevId;
}

static u32 g_nIsIrqResetedIp[1];

inline void HalIspSetIrqResetIpStatus(u32 nDevId, u32 nStatus)
{
    g_nIsIrqResetedIp[nDevId] = nStatus;
}

u32 HalIspGetIrqResetIpStatus(u32 nDevId)
{
    return g_nIsIrqResetedIp[nDevId];
}

int HalIspIrqResetIpByFlag(u32 nDevId, ISP_HAL_HANDLE hal, u32 *pResetFlag)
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

u8 g_uRdmaDoneStatus;

static MS_BOOL g_bOutputDoneEventFlag;

void HalIspIsrPrintDbgLog(ISP_HAL_HANDLE hal)
{
    IspHalHandle_t *handle = (IspHalHandle_t *)hal;

    ISP_INT_LOG("[Isp1][L:%d,%d][P:%d,%d][M:%d,%d]\n", handle->isp1_cfg->reg_isp_out_line_cnt_sync, handle->isp1_cfg->reg_isp_out_line_cnt, handle->isp1_cfg->reg_isp_out_pixel_cnt_sync, handle->isp1_cfg->reg_isp_out_pixel_cnt, handle->isp0_cfg->reg_isp_p0_mask_status, handle->isp0_cfg->reg_isp_p1_mask_status);
    ISP_INT_LOG("[SCL:0x%x, 0x%x, 0x%x][Vif:0x%x][Ldc:%d]\n", HalIspReadRegWithBankAddr(0x1215E2), HalIspReadRegWithBankAddr(0x1227BE), HalIspReadRegWithBankAddr(0x1228BE), HalIspVifGetSensorMask(hal), handle->isp_ldc_cfg->reg_h_ldc_en);

    if (handle->isp2_cfg->reg_isp_doctor_en)
    {
        ISP_INT_LOG("[d0][0x%x,0x%x,0x%x,0x%x,0x%x,0x%x]\n", handle->isp2_cfg->reg_isp_doctor_port0_status, handle->isp2_cfg->reg_isp_doctor_port1_status, handle->isp2_cfg->reg_isp_doctor_port2_status, handle->isp2_cfg->reg_isp_doctor_port3_status, handle->isp2_cfg->reg_isp_doctor_port4_status, handle->isp2_cfg->reg_isp_doctor_port5_status);
        ISP_INT_LOG("[d1][0x%x,0x%x,0x%x,0x%x,0x%x,0x%x]\n", handle->isp2_cfg->reg_isp_doctor_port6_status, handle->isp2_cfg->reg_isp_doctor_port7_status, handle->isp2_cfg->reg_isp_doctor_port8_status, handle->isp2_cfg->reg_isp_doctor_port9_status, handle->isp2_cfg->reg_isp_doctor_port10_status, handle->isp2_cfg->reg_isp_doctor_port11_status);
    }

    if (handle->isp_rot_cfg->reg_rot_dma_en)
    {
        u32 u32TempIspRotRegDbg0 = 0, u32TempIspRotRegDbg4 = 0;
        u32 u32TempIspRotRegDbg3Buff[7] = {0};
        u32 u32TempIspRotRegDbg1Buff[4] = {0};
        u32 u32TempIspRotRegDbg2Buff[3] = {0};
        int i;

        handle->isp_rot_cfg->reg_rot_debug_out_sel_top = 0;
        ISP_ROT_READ_DBG(u32TempIspRotRegDbg0);
        handle->isp_rot_cfg->reg_rot_debug_out_sel_top = 4;
        ISP_ROT_READ_DBG(u32TempIspRotRegDbg4);

        handle->isp_rot_cfg->reg_rot_debug_out_sel_top = 3;
        for (i = 0; i < 7; i++)
        {
            handle->isp_rot_cfg->reg_rot_debug_out_sel_sub = i;
            ISP_ROT_READ_DBG(u32TempIspRotRegDbg3Buff[i]);
        }

        handle->isp_rot_cfg->reg_rot_debug_out_sel_top = 1;
        for (i = 0; i < 4; i++)
        {
            handle->isp_rot_cfg->reg_rot_debug_out_sel_sub = i;
            ISP_ROT_READ_DBG(u32TempIspRotRegDbg1Buff[i]);
        }

        handle->isp_rot_cfg->reg_rot_debug_out_sel_top = 2;
        for (i = 0; i < 3; i++)
        {
            handle->isp_rot_cfg->reg_rot_debug_out_sel_sub = i;
            ISP_ROT_READ_DBG(u32TempIspRotRegDbg2Buff[i]);
        }

        HalIspDumpReg(0x1310);
        ISP_INT_LOG("[R][0:0x%x][4:0x%x][3:0x%x,0x%x,0x%x,0x%x,0x%x,0x%x,0x%x][1:0x%x,0x%x,0x%x,0x%x][2:0x%x,0x%x,0x%x]\n", u32TempIspRotRegDbg0, u32TempIspRotRegDbg4, u32TempIspRotRegDbg3Buff[0], u32TempIspRotRegDbg3Buff[1], u32TempIspRotRegDbg3Buff[2], u32TempIspRotRegDbg3Buff[3], u32TempIspRotRegDbg3Buff[4], u32TempIspRotRegDbg3Buff[5], u32TempIspRotRegDbg3Buff[6], u32TempIspRotRegDbg1Buff[0], u32TempIspRotRegDbg1Buff[1], u32TempIspRotRegDbg1Buff[2], u32TempIspRotRegDbg1Buff[3], u32TempIspRotRegDbg2Buff[0], u32TempIspRotRegDbg2Buff[1], u32TempIspRotRegDbg2Buff[2]);
    }
}

u32 HalIspIsr(u32 nDevId, ISP_HAL_HANDLE hal, long unsigned int *pu32IspIsrParamWQ, IspIrqMode_e eMode, IspIrqStatus_e *eStatus)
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

    u4LineCnt = HalIspGetDbgInputLineCnt(hal);
    u16Fifo0MaxCnt = HalIspGetFifoMaxValid(hal, E_ISP_DMA_PIPE0);
    u16ExtDmaLineCnt = HalIspExtWdmaGetLineCnt(hal);
    u16DebugFence0 = HalIspGetDebugFenceID(hal, 0);
    u16DebugFence1 = HalIspGetDebugFenceID(hal, 1);
    g_u16IspFrameModeEn[nDevId] = HalIspGetDebugFenceID(hal, 6);
    g_u16IspChMap[nDevId] = HalIspGetDebugFenceID(hal, 7);

    HalIspCheckIrqMapTable(nDevId, hal, eMode, eStatus, u4Status, u4Status2, u4Status3);

    if (u4Status & (0x01 << E_INT_P0_VIF_FS_RISING))
    {
        HalIspClearInt(hal, &u4Clear, E_INT_P0_VIF_FS_RISING);
        g_stIspInts[nDevId].nIspIntCnt[E_INT_P0_VIF_FS_RISING]++;
        HalIspIrqUpdateTimeStamp(nDevId, 0, E_INT_P0_VIF_FS_RISING);
        HalIspIrqUpdateFrameIntervalInfo(nDevId, 0, E_INT_P0_VIF_FS_RISING, 0, E_INT_P0_VIF_FS_RISING);
    }

    if (u4Status & (0x01 << E_INT_P1_VIF_FS_RISING))
    {
        HalIspClearInt(hal, &u4Clear, E_INT_P1_VIF_FS_RISING);
        g_stIspInts[nDevId].nIspIntCnt[E_INT_P1_VIF_FS_RISING]++;
        HalIspIrqUpdateTimeStamp(nDevId, 0, E_INT_P1_VIF_FS_RISING);
        HalIspIrqUpdateFrameIntervalInfo(nDevId, 0, E_INT_P1_VIF_FS_RISING, 0, E_INT_P1_VIF_FS_RISING);
    }

    if (u4Status & (0x01 << E_INT_P0_ISPIF_VSYNC))
    {
        HalIspClearInt(hal, &u4Clear, E_INT_P0_ISPIF_VSYNC);
        g_stIspInts[nDevId].nIspIntCnt[E_INT_P0_ISPIF_VSYNC]++;
        HalIspIrqUpdateTimeStamp(nDevId, 0, E_INT_P0_ISPIF_VSYNC);
        HalIspIrqUpdateFrameIntervalInfo(nDevId, 0, E_INT_P0_ISPIF_VSYNC, 0, E_INT_P0_ISPIF_VSYNC);
        HalIspIrqUpdateLineCnt(nDevId, 0, E_INT_P0_ISPIF_VSYNC, u4LineCnt);
        HalIspIrqUpdateLineHitCnt(nDevId, 0, E_INT_P0_ISPIF_VSYNC, u4LineCnt);
        g_stIspInts[nDevId].nFrameCount++;
        HalIspSetSensorFrameCount(nDevId, g_stIspInts[nDevId].nFrameCount);
        nIspIsrResultWQ |= ISP_IRQ_WQ_FRAME_START;
        if (IspLogGetEn() & 0x4)
            IspLogPrintTimeStamp("iFS\n");
        if ((g_u32IspHalIntDbgFlag & 0x2) && g_stIspInts[nDevId].nIspIntCnt[E_INT_P0_ISPIF_VSYNC] < 4)
            ISP_INT_LOG("[v1st:%d]\n", ((IspHalHandle_t *)hal)->isp_3dnr0_cfg->reg_1st_frame_status);
    }

    if (u4Status & (0x01 << E_INT_ISP_BUSY_RISING_EDGE))
    {
        HalIspClearInt(hal, &u4Clear, E_INT_ISP_BUSY_RISING_EDGE);
        g_stIspInts[nDevId].nIspIntCnt[E_INT_ISP_BUSY_RISING_EDGE]++;
        HalIspIrqUpdateTimeStamp(nDevId, 0, E_INT_ISP_BUSY_RISING_EDGE);
        HalIspIrqUpdateFrameIntervalInfo(nDevId, 0, E_INT_ISP_BUSY_RISING_EDGE, 0, E_INT_P0_ISPIF_VSYNC);
        if ((g_u32IspHalIntDbgFlag & 0x2) && g_stIspInts[nDevId].nIspIntCnt[E_INT_P0_ISPIF_VSYNC] < 4)
            ISP_INT_LOG("[r1st:%d]\n", ((IspHalHandle_t *)hal)->isp_3dnr0_cfg->reg_1st_frame_status);
    }

    if (u4Status2 & (0x01 << 14))
    {
        HalIspClearInt(hal, &u4Clear2, 14);
        g_stIspInts[nDevId].nIspInt2Cnt[14]++;
        HalIspIrqUpdateTimeStamp(nDevId, 1, 14);
        HalIspIrqUpdateFrameIntervalInfo(nDevId, 1, 14, 0, E_INT_P0_ISPIF_VSYNC);
        g_bOutputDoneEventFlag = 1;
        if (IspLogGetEn() & 0x4)
            IspLogPrintTimeStamp("iFE");
    }

    if (u4Status & (0x01 << E_INT_ISP_BUSY_FALLING_EDGE))
    {
        g_uRdmaDoneStatus = 0;
        HalIspClearInt(hal, &u4Clear, E_INT_ISP_BUSY_FALLING_EDGE);
        if (!g_u16IspFrameModeEn[nDevId])
            HalIspIrqResetIpByFlag(nDevId, hal, &g_nIspResetIpFlag[nDevId]);
        HalIspIrqUpdateTimeStamp(nDevId, 0, E_INT_ISP_BUSY_FALLING_EDGE);
        HalIspIrqUpdateFrameIntervalInfo(nDevId, 0, E_INT_ISP_BUSY_FALLING_EDGE, 0, E_INT_P0_ISPIF_VSYNC);
        g_stIspInts[nDevId].nIspIntCnt[E_INT_ISP_BUSY_FALLING_EDGE]++;
        if (g_bOutputDoneEventFlag == 1)
        {
            u32 nCh;

            u32RdmaInfo = HalIspGetRdmaFenceID(hal, E_ISP_DMA_PIPE0);
            nCh = HalIspGetRdmaFenceID(hal, E_ISP_DMA_PIPE1) & 0x7;
            u32RdmaInfo += (nCh << 16);
            u32RdmaInfo += ((g_stIspFrameIntervalInfo[nDevId][0][E_INT_ISP_BUSY_FALLING_EDGE].u32FrameIntervalNanoSec / 100000) << 20);
            nIspIsrResultWQ |= ISP_IRQ_WQ_FRAME_DONE;
            *pu32IspIsrParamWQ = u32RdmaInfo;
            if (g_u16IspFrameModeEn[nDevId])
            {
                g_u32IspFrameDoneIntCnt[nDevId][nCh]++;
                g_u32IspFrameDonePeriod[nDevId][nCh] = g_stIspFrameIntervalInfo[nDevId][0][E_INT_ISP_BUSY_FALLING_EDGE].u32FrameIntervalNanoSec / 1000;
            }
            g_bOutputDoneEventFlag = 0;
        }
        if ((g_u32IspHalIntDbgFlag & 0x2) && g_stIspInts[nDevId].nIspIntCnt[E_INT_P0_ISPIF_VSYNC] < 4)
            ISP_INT_LOG("[f1st:%d]\n", ((IspHalHandle_t *)hal)->isp_3dnr0_cfg->reg_1st_frame_status);
    }

    if (u4Status & (0x01 << E_INT_P0_VSYNC_ERR))
    {
        HalIspClearInt(hal, &u4Clear, E_INT_P0_VSYNC_ERR);
        g_stIspInts[nDevId].nIspIntCnt[E_INT_P0_VSYNC_ERR]++;
    }

    if (u4Status & (0x01 << E_INT_P1_VSYNC_ERR))
    {
        HalIspClearInt(hal, &u4Clear, E_INT_P1_VSYNC_ERR);
        g_stIspInts[nDevId].nIspIntCnt[E_INT_P1_VSYNC_ERR]++;
    }

    if (u4Status3 & (0x01 << 3))
    {
        g_uRdmaDoneStatus = 1;
        HalIspClearInt(hal, &u4Clear3, 3);
        g_stIspInts[nDevId].nIspInt3Cnt[3]++;
    }

    if (u4Status3 & (0x01 << 4))
    {
        HalIspClearInt(hal, &u4Clear3, 4);
        g_stIspInts[nDevId].nIspInt3Cnt[4]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_RDMA1_DONE;
    }

    if (u4Status3 & (0x01 << 12))
    {
        HalIspClearInt(hal, &u4Clear3, 12);
        g_stIspInts[nDevId].nIspInt3Cnt[12]++;
        {
            u32 uRdmaMiscStatus = HalIspGetSgdmaMiscStatus(hal, 12);

            HalIspMaskClearSgdmaMisc(hal, 12, uRdmaMiscStatus);
            if (IspLogGetEn() & 0x8)
                CamOsPrintf(KERN_WARNING "[RDMA0 MISC]=0x%x.", uRdmaMiscStatus);
        }
    }

    if (u4Status3 & (0x01 << 13))
    {
        HalIspClearInt(hal, &u4Clear3, 13);
        g_stIspInts[nDevId].nIspInt3Cnt[13]++;
        {
            u32 uRdmaMiscStatus = HalIspGetSgdmaMiscStatus(hal, 13);

            HalIspMaskClearSgdmaMisc(hal, 13, uRdmaMiscStatus);
            if (IspLogGetEn() & 0x8)
                CamOsPrintf(KERN_WARNING "[RDMA1 MISC]=0x%x.", uRdmaMiscStatus);
        }
    }

    if (u4Status2 & (0x01 << 13))
    {
        HalIspClearInt(hal, &u4Clear2, 13);
        g_stIspInts[nDevId].nIspInt2Cnt[13]++;
    }

    if (u4Status2 & (0x01 << 7))
    {
        HalIspClearInt(hal, &u4Clear2, 7);
        g_stIspInts[nDevId].nIspInt2Cnt[7]++;
    }

    if (u4Status2 & (0x01 << 10))
    {
        HalIspClearInt(hal, &u4Clear2, 10);
        g_stIspInts[nDevId].nIspInt2Cnt[10]++;
        HalIspIrqUpdateTimeStamp(nDevId, 1, 10);
        HalIspIrqUpdateFrameIntervalInfo(nDevId, 1, 10, 0, E_INT_P0_ISPIF_VSYNC);
    }

    if (u4Status2 & (0x01 << 11))
    {
        HalIspClearInt(hal, &u4Clear2, 11);
        if (g_u16IspFrameModeEn[nDevId])
            g_nIspResetIpFlag[nDevId] = 0x1;
        else
            g_nIspResetIpFlag[nDevId] = 0x41;
        HalIspIrqResetIpByFlag(nDevId, hal, &g_nIspResetIpFlag[nDevId]);
        g_stIspInts[nDevId].nIspInt2Cnt[11]++;
        ISP_INT_ERR("[%d]ISP ROT ERROR(%d,%d)\n", nDevId, u4LineCnt, HalIspRotGetOutputLineCnt(hal));
    }

    if (u4Status4 & (0x01 << 1))
    {
        HalIspClearInt(hal, &u4Clear4, 1);
        HalIspIrqUpdateLineCnt(nDevId, 3, 1, u4LineCnt);
        g_stIspInts[nDevId].nIspInt4Cnt[1]++;
        HalIspIrqUpdateTimeStamp(nDevId, 3, 1);
        HalIspIrqUpdateFrameIntervalInfo(nDevId, 3, 1, 0, E_INT_P0_ISPIF_VSYNC);
    }

    if (u4Status4 & (0x01 << 0))
    {
        HalIspClearInt(hal, &u4Clear4, 0);
        g_stIspInts[nDevId].nIspInt4Cnt[0]++;
    }

    if (u4Status4 & (0x01 << 3))
    {
        HalIspClearInt(hal, &u4Clear4, 3);
        g_stIspInts[nDevId].nIspInt4Cnt[3]++;
    }

    if (u4Status4 & (0x01 << 7))
    {
        HalIspClearInt(hal, &u4Clear4, 7);
        g_stIspInts[nDevId].nIspInt4Cnt[7]++;
    }

    if (u4Status4 & (0x01 << 10))
    {
        HalIspClearInt(hal, &u4Clear4, 10);
        g_stIspInts[nDevId].nIspInt4Cnt[10]++;
    }

    if (u4Status4 & (0x01 << 11))
    {
        HalIspClearInt(hal, &u4Clear4, 11);
        g_stIspInts[nDevId].nIspInt4Cnt[11]++;
    }

    if (u4Status5 & (0x01 << 1))
    {
        HalIspClearInt(hal, &u4Clear5, 1);
        g_stIspInts[nDevId].nIspInt5Cnt[1]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_WDMA0_HIT_LINE_CNT;
    }

    if (u4Status5 & (0x01 << 4))
    {
        HalIspClearInt(hal, &u4Clear5, 4);
        g_stIspInts[nDevId].nIspInt5Cnt[4]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_WDMA1_HIT_LINE_CNT;
    }

    if (u4Status5 & (0x01 << 7))
    {
        HalIspClearInt(hal, &u4Clear5, 7);
        g_stIspInts[nDevId].nIspInt5Cnt[7]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_WDMA2_HIT_LINE_CNT;
    }

    if (u4Status5 & (0x01 << 10))
    {
        HalIspClearInt(hal, &u4Clear5, 10);
        g_stIspInts[nDevId].nIspInt5Cnt[10]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_WDMA3_HIT_LINE_CNT;
    }

    if (u4Status5 & (0x01 << 0))
    {
        HalIspClearInt(hal, &u4Clear5, 0);
        g_stIspInts[nDevId].nIspInt5Cnt[0]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_WDMA0_DONE;
    }

    if (u4Status5 & (0x01 << 3))
    {
        HalIspClearInt(hal, &u4Clear5, 3);
        g_stIspInts[nDevId].nIspInt5Cnt[3]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_WDMA1_DONE;
    }

    if (u4Status5 & (0x01 << 6))
    {
        HalIspClearInt(hal, &u4Clear5, 6);
        g_stIspInts[nDevId].nIspInt5Cnt[6]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_WDMA2_DONE;
    }

    if (u4Status5 & (0x01 << 9))
    {
        HalIspClearInt(hal, &u4Clear5, 9);
        g_stIspInts[nDevId].nIspInt5Cnt[9]++;
        nIspIsrResultWQ |= ISP_IRQ_WQ_WDMA3_DONE;
    }

    if (u4Status7 & (0x01 << 14))
    {
        HalIspClearInt(hal, &u4Clear7, 14);
        g_stIspInts[nDevId].nIspInt7Cnt[14]++;
    }

    if (u4Status7 & (0x01 << 15))
    {
        HalIspClearInt(hal, &u4Clear7, 15);
        g_stIspInts[nDevId].nIspInt7Cnt[15]++;
        {
            u32 uWdma420MiscStatus = HalIspGetSgdmaMiscStatus(hal, 15);

            HalIspMaskClearSgdmaMisc(hal, 15, uWdma420MiscStatus);
            if (IspLogGetEn() & 0x8)
                CamOsPrintf(KERN_WARNING "[WDMA420 MISC]=0x%x.", uWdma420MiscStatus);
        }
    }

    if (u4Status & (0x01 << E_INT_P0_FIFO_FULL))
    {
        IspHalHandle_t *handle = (IspHalHandle_t *)hal;

        HalIspClearInt(hal, &u4Clear, E_INT_P0_FIFO_FULL);
        if (g_u32IspHalIntDbgFlag & 0x1)
        {
            HalIspIsrPrintDbgLog(hal);
            HalIspIrqUpdateTimeStamp(nDevId, 0, E_INT_P0_FIFO_FULL);
            HalIspIrqUpdateFrameIntervalInfo(nDevId, 0, E_INT_P0_FIFO_FULL, 0, E_INT_P0_FIFO_FULL);
            ISP_INT_LOG("[p0M:%d,p1M:%d,P0p:%d]\n", handle->isp0_cfg->reg_isp_p0_mask_status, handle->isp0_cfg->reg_isp_p1_mask_status, g_stIspFrameIntervalInfo[nDevId][0][E_INT_P0_FIFO_FULL].u32FrameIntervalNanoSec / 1000);
        }
        if (handle->isp1_cfg->reg_srcp0_aff_sel == 0 || (handle->isp0_cfg->reg_isp_hdr_clk_en && handle->isp1_cfg->reg_srcp1_aff_sel == 0))
        {
            if (g_u16IspFrameModeEn[nDevId])
                g_nIspResetIpFlag[nDevId] = 0;
            else
                g_nIspResetIpFlag[nDevId] = handle->isp_hdr_cfg->reg_hdr_en ? 0x113 : 0x103;
        }
        HalIspIrqResetIpByFlag(nDevId, hal, &g_nIspResetIpFlag[nDevId]);
        g_stIspInts[nDevId].nIspIntCnt[E_INT_P0_FIFO_FULL]++;
        if (g_u16IspFrameModeEn[nDevId])
            nIspIsrResultWQ |= ISP_IRQ_WQ_P0_FIFO_FULL;
        CamOsPrintf("[%d]ISP P0 FIFO FULL(%d)(%d)\n", nDevId, u4LineCnt, u16ExtDmaLineCnt);
    }

    if (u4Status & (0x01 << E_INT_P1_FIFO_FULL))
    {
        IspHalHandle_t *handle = (IspHalHandle_t *)hal;

        HalIspClearInt(hal, &u4Clear, E_INT_P1_FIFO_FULL);
        if ((g_u32IspHalIntDbgFlag & 0x1) && handle->isp_hdr_cfg->reg_hdr_en)
            HalIspIsrPrintDbgLog(hal);
        if (handle->isp1_cfg->reg_srcp0_aff_sel == 1 || (handle->isp0_cfg->reg_isp_hdr_clk_en && handle->isp1_cfg->reg_srcp1_aff_sel == 1))
        {
            if (g_u16IspFrameModeEn[nDevId])
                g_nIspResetIpFlag[nDevId] = 0;
            else
                g_nIspResetIpFlag[nDevId] = handle->isp_hdr_cfg->reg_hdr_en ? 0x213 : 0x203;
        }
        HalIspIrqResetIpByFlag(nDevId, hal, &g_nIspResetIpFlag[nDevId]);
        g_stIspInts[nDevId].nIspIntCnt[E_INT_P1_FIFO_FULL]++;
        if (g_u16IspFrameModeEn[nDevId])
            nIspIsrResultWQ |= ISP_IRQ_WQ_P1_FIFO_FULL;
        CamOsPrintf("[%d]ISP P1 FIFO FULL(%d)(%d)\n", nDevId, u4LineCnt, u16ExtDmaLineCnt);
    }

    if (u4Status & (0x01 << E_INT_P2_FIFO_FULL))
    {
        IspHalHandle_t *handle = (IspHalHandle_t *)hal;

        HalIspClearInt(hal, &u4Clear, E_INT_P2_FIFO_FULL);
        if ((g_u32IspHalIntDbgFlag & 0x1) && handle->isp_hdr_cfg->reg_hdr_en)
        {
            HalIspIsrPrintDbgLog(hal);
            HalIspIrqUpdateTimeStamp(nDevId, 0, E_INT_P2_FIFO_FULL);
            HalIspIrqUpdateFrameIntervalInfo(nDevId, 0, E_INT_P2_FIFO_FULL, 0, E_INT_P2_FIFO_FULL);
            ISP_INT_LOG("[p0M:%d,p1M:%d,P2p:%d]\n", handle->isp0_cfg->reg_isp_p0_mask_status, handle->isp0_cfg->reg_isp_p1_mask_status, g_stIspFrameIntervalInfo[nDevId][0][E_INT_P2_FIFO_FULL].u32FrameIntervalNanoSec / 1000);
        }
        if (handle->isp1_cfg->reg_srcp0_aff_sel == 2 || (handle->isp0_cfg->reg_isp_hdr_clk_en && handle->isp1_cfg->reg_srcp1_aff_sel == 2))
        {
            if (g_u16IspFrameModeEn[nDevId])
                g_nIspResetIpFlag[nDevId] = 0;
            else
                g_nIspResetIpFlag[nDevId] = handle->isp_hdr_cfg->reg_hdr_en ? 0x413 : 0x403;
        }
        HalIspIrqResetIpByFlag(nDevId, hal, &g_nIspResetIpFlag[nDevId]);
        g_stIspInts[nDevId].nIspIntCnt[E_INT_P2_FIFO_FULL]++;
        if (g_u16IspFrameModeEn[nDevId])
            nIspIsrResultWQ |= ISP_IRQ_WQ_P2_FIFO_FULL;
        CamOsPrintf("[%d]ISP P2 FIFO FULL(%d)(%d)\n", nDevId, u4LineCnt, u16ExtDmaLineCnt);
    }

    if (u4Status & (0x01 << E_INT_P3_FIFO_FULL))
    {
        IspHalHandle_t *handle = (IspHalHandle_t *)hal;

        if (handle->isp1_cfg->reg_srcp0_aff_sel == 3 || (handle->isp0_cfg->reg_isp_hdr_clk_en && handle->isp1_cfg->reg_srcp1_aff_sel == 3))
        {
            HalIspClearInt(hal, &u4Clear, E_INT_P3_FIFO_FULL);
            if (g_u16IspFrameModeEn[nDevId])
                g_nIspResetIpFlag[nDevId] = 0;
            else
                g_nIspResetIpFlag[nDevId] = 0x803;
        }
        HalIspIrqResetIpByFlag(nDevId, hal, &g_nIspResetIpFlag[nDevId]);
        g_stIspInts[nDevId].nIspIntCnt[E_INT_P3_FIFO_FULL]++;
        if (g_u16IspFrameModeEn[nDevId])
            nIspIsrResultWQ |= ISP_IRQ_WQ_P3_FIFO_FULL;
        CamOsPrintf("[%d]ISP P3 FIFO FULL\n", nDevId);
    }

    if (u4Status2 & (0x01 << 8))
    {
        HalIspClearInt(hal, &u4Clear2, 8);
        g_stIspInts[nDevId].nIspInt2Cnt[8]++;
    }

    if (u4Status3 & (0x01 << 1))
    {
        HalIspClearInt(hal, &u4Clear3, 1);
        g_stIspInts[nDevId].nIspInt3Cnt[1]++;
    }

    if (u4Status3 & (0x01 << 2))
    {
        HalIspClearInt(hal, &u4Clear3, 2);
        g_stIspInts[nDevId].nIspInt3Cnt[2]++;
    }

    if (u4Status3 & (0x01 << 0))
    {
        HalIspClearInt(hal, &u4Clear3, 0);
        g_stIspInts[nDevId].nIspInt3Cnt[0]++;
        HalIspIrqUpdateTimeStamp(nDevId, 2, 0);
        HalIspIrqUpdateFrameIntervalInfo(nDevId, 2, 0, 0, E_INT_P0_ISPIF_VSYNC);
    }

    if (u4Status3 & (0x01 << 9))
    {
        HalIspClearInt(hal, &u4Clear3, 9);
        g_stIspInts[nDevId].nIspInt3Cnt[9]++;
    }

    if (u4Status3 & (0x01 << 10))
    {
        HalIspClearInt(hal, &u4Clear3, 10);
        g_stIspInts[nDevId].nIspInt3Cnt[10]++;
        {
            IspHalHandle_t *handle = (IspHalHandle_t *)hal;

            handle->isp_tnr_sgr_cfg->reg_revent_clr = 0xFF;
        }
    }

    if (u4Status3 & (0x01 << 14))
    {
        HalIspClearInt(hal, &u4Clear3, 14);
        g_stIspInts[nDevId].nIspInt3Cnt[14]++;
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

int HalIspShowInts(u32 nDevId, char *sBuf, u32 nStrLen)
{
    int iFilled = 0;
    char *sStr = sBuf;
    int i;

    if (nDevId >= sizeof(g_stIspInts) / sizeof(g_stIspInts[0]))
        return 0;

    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, " === ISP Core %d int info ==================================\n", nDevId);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "frame_count", g_stIspInts[nDevId].nFrameCount);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d us\n", "frame interval", g_stIspFrameIntervalInfo[nDevId][0][12].u32FrameIntervalNanoSec / 1000);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d, %d us, %02d.%06u\n", "VIF0 FrameStart", g_stIspInts[nDevId].nIspIntCnt[E_INT_P0_VIF_FS_RISING], g_stIspFrameIntervalInfo[nDevId][0][0].u32FrameIntervalNanoSec / 1000, (u32)g_stIspIrqTS[nDevId][0].ts[0].nSec % 100, (u32)g_stIspIrqTS[nDevId][0].ts[0].nNanoSec / 1000);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d, %d us, %02d.%06u\n", "VIF1 FrameStart", g_stIspInts[nDevId].nIspIntCnt[E_INT_P1_VIF_FS_RISING], g_stIspFrameIntervalInfo[nDevId][0][2].u32FrameIntervalNanoSec / 1000, (u32)g_stIspIrqTS[nDevId][0].ts[2].nSec % 100, (u32)g_stIspIrqTS[nDevId][0].ts[2].nNanoSec / 1000);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "P0_FIFO_FULL", g_stIspInts[nDevId].nIspIntCnt[E_INT_P0_FIFO_FULL]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "P1_FIFO_FULL", g_stIspInts[nDevId].nIspIntCnt[E_INT_P1_FIFO_FULL]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "P2_FIFO_FULL", g_stIspInts[nDevId].nIspIntCnt[E_INT_P2_FIFO_FULL]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "P3_FIFO_FULL", g_stIspInts[nDevId].nIspIntCnt[E_INT_P3_FIFO_FULL]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "P0_VS_ERR", g_stIspInts[nDevId].nIspIntCnt[E_INT_P0_VSYNC_ERR]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "P1_VS_ERR", g_stIspInts[nDevId].nIspIntCnt[E_INT_P1_VSYNC_ERR]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d, %02d.%06u, %u\n", "ISPIF_VSYNC", g_stIspInts[nDevId].nIspIntCnt[E_INT_P0_ISPIF_VSYNC], (u32)g_stIspIrqTS[nDevId][0].ts[12].nSec % 100, (u32)g_stIspIrqTS[nDevId][0].ts[12].nNanoSec / 1000, g_u32IspIrqLineCnt[nDevId][0][12]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d, %02d.%06u, %u\n", "AE_DONE    ", g_stIspInts[nDevId].nIspInt4Cnt[1], (u32)g_stIspIrqTS[nDevId][3].ts[1].nSec % 100, (u32)g_stIspIrqTS[nDevId][3].ts[1].nNanoSec / 1000, g_u32IspIrqLineCnt[nDevId][3][1]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d us\n", "AE_DONE period", g_stIspFrameIntervalInfo[nDevId][3][1].u32FrameIntervalNanoSec / 1000);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "AWB_DONE", g_stIspInts[nDevId].nIspInt4Cnt[3]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t\t: %d\n", "AF_DONE", g_stIspInts[nDevId].nIspInt4Cnt[7]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "AF_DMA_ERR", g_stIspInts[nDevId].nIspInt4Cnt[9]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "MLOAD_DONE", g_stIspInts[nDevId].nIspInt4Cnt[0]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t: %d, %02d.%06u\n", "SW_INT_OUTPUT_DONE    ", g_stIspInts[nDevId].nIspInt2Cnt[14], (u32)g_stIspIrqTS[nDevId][1].ts[14].nSec % 100, (u32)g_stIspIrqTS[nDevId][1].ts[14].nNanoSec / 1000);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t: %d us\n", "OUTPUT_DONE period", g_stIspFrameIntervalInfo[nDevId][1][14].u32FrameIntervalNanoSec / 1000);
    if (g_u16IspFrameModeEn[nDevId])
    {
        for (i = 0; i < 8; i++)
            if ((g_u16IspChMap[nDevId] >> i) & 0x1)
                iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "\t%s%d\t\t\t: %d (%d us)\n", "CH", i, g_u32IspFrameDoneIntCnt[nDevId][i], g_u32IspFrameDonePeriod[nDevId][i]);
    }
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d, %02d.%06u\n", "ISP_IDLE", g_stIspInts[nDevId].nIspIntCnt[E_INT_ISP_BUSY_FALLING_EDGE], (u32)g_stIspIrqTS[nDevId][0].ts[10].nSec % 100, (u32)g_stIspIrqTS[nDevId][0].ts[10].nNanoSec / 1000);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d us\n", "ISP BUSY period", g_stIspFrameIntervalInfo[nDevId][0][10].u32FrameIntervalNanoSec / 1000);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "RDMA0_DONE", g_stIspInts[nDevId].nIspInt3Cnt[3]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "RDMA1_DONE", g_stIspInts[nDevId].nIspInt3Cnt[4]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA0_DONE", g_stIspInts[nDevId].nIspInt5Cnt[0]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA1_DONE", g_stIspInts[nDevId].nIspInt5Cnt[3]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA2_DONE", g_stIspInts[nDevId].nIspInt5Cnt[6]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA3_DONE", g_stIspInts[nDevId].nIspInt5Cnt[9]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "RDMA0_MISC", g_stIspInts[nDevId].nIspInt3Cnt[12]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "RDMA1_MISC", g_stIspInts[nDevId].nIspInt3Cnt[13]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA420_DONE", g_stIspInts[nDevId].nIspInt7Cnt[14]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA0_LINE_HIT", g_stIspInts[nDevId].nIspInt5Cnt[1]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA1_LINE_HIT", g_stIspInts[nDevId].nIspInt5Cnt[4]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA2_LINE_HIT", g_stIspInts[nDevId].nIspInt5Cnt[7]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDMA3_LINE_HIT", g_stIspInts[nDevId].nIspInt5Cnt[10]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t: %d\n", "RGBIR_HISTO_DONE", g_stIspInts[nDevId].nIspInt4Cnt[10]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "WDR_DONE", g_stIspInts[nDevId].nIspInt4Cnt[11]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "HDR_FRAME_DONE", g_stIspInts[nDevId].nIspInt2Cnt[8]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t: %d\n", "3DNR0_WDMA_REF_DONE", g_stIspInts[nDevId].nIspInt3Cnt[1]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t: %d\n", "3DNR0_WDMA_HIST_DONE", g_stIspInts[nDevId].nIspInt3Cnt[2]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t: %d, %02d.%06u\n", "3DNR0_FRAME_DONE", g_stIspInts[nDevId].nIspInt3Cnt[0], (u32)g_stIspIrqTS[nDevId][2].ts[0].nSec % 100, (u32)g_stIspIrqTS[nDevId][2].ts[0].nNanoSec / 1000);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t: %d us\n", "3DNR0_FRAME_DONE period", g_stIspFrameIntervalInfo[nDevId][2][0].u32FrameIntervalNanoSec / 1000);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "TNR_DONE", g_stIspInts[nDevId].nIspInt3Cnt[9]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "TNR_RDMA_MISC", g_stIspInts[nDevId].nIspInt3Cnt[10]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "LDC_DONE", g_stIspInts[nDevId].nIspInt3Cnt[14]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "ROT_WDMA_DONE", g_stIspInts[nDevId].nIspInt2Cnt[7]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "ROT_RDMA_DONE", g_stIspInts[nDevId].nIspInt2Cnt[10]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t: %d us\n", "ROT_FRAME_DONE period", g_stIspFrameIntervalInfo[nDevId][1][10].u32FrameIntervalNanoSec / 1000);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s\t\t\t: %d\n", "ROT_ERR_TRIG", g_stIspInts[nDevId].nIspInt2Cnt[11]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "\n");
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%s", "ISPIF_VSYNC :");
    for (i = 0; i < 16; i++)
        iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "%d, ", g_u32IspIrqLineCntStats[nDevId][0][E_INT_P0_ISPIF_VSYNC][i]);
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, "\n");
    iFilled += CamOsSnprintf(sStr + iFilled, nStrLen - iFilled, " ===========================================================\n");

    return iFilled;
}

unsigned int HalIspGetIrqsCnt(u32 nDevId, unsigned int nId)
{
    unsigned int nCnt = 0;

    switch (nId)
    {
    case 0:
        nCnt = g_stIspInts[nDevId].nIspIntCnt[E_INT_ISP_BUSY_FALLING_EDGE];
        break;
    case 1:
        nCnt = g_stIspInts[nDevId].nIspInt2Cnt[14];
        break;
    case 2:
        nCnt = g_stIspInts[nDevId].nIspInt7Cnt[14];
        break;
    case 3:
        nCnt = g_stIspInts[nDevId].nIspInt2Cnt[7];
        break;
    case 4:
        nCnt = g_stIspInts[nDevId].nIspInt2Cnt[10];
        break;
    default:
        break;
    }

    return nCnt;
}
