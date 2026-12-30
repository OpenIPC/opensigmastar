#ifndef _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6B0_PUB_HAL_INTERRUPT_HANDLER_H_
#define _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6B0_PUB_HAL_INTERRUPT_HANDLER_H_

#include "../../../common/drv_ms_isp_general.h"
#include "cam_os_wrapper.h"
#include "hal_isp.h"

#define ISP_IRQ_WQ_FRAME_START             (0x1 << 0)
#define ISP_IRQ_WQ_FRAME_DONE              (0x1 << 1)
#define ISP_IRQ_WQ_WDMA0_DONE              (0x1 << 2)
#define ISP_IRQ_WQ_WDMA1_DONE              (0x1 << 3)
#define ISP_IRQ_WQ_RDMA1_DONE              (0x1 << 5)
#define ISP_IRQ_WQ_OUT_DMA_DONE            (0x1 << 6)
#define ISP_IRQ_WQ_OUT_DMA_LINE_CNT0_HIT   (0x1 << 7)
#define ISP_IRQ_WQ_WDMA0_HIT_LINE_CNT      (0x1 << 8)
#define ISP_IRQ_WQ_WDMA1_HIT_LINE_CNT      (0x1 << 9)
#define ISP_IRQ_WQ_WDMA2_HIT_LINE_CNT      (0x1 << 10)
#define ISP_IRQ_WQ_WDMA2_DONE              (0x1 << 11)
#define ISP_IRQ_WQ_WDMA3_DONE              (0x1 << 12)
#define ISP_IRQ_WQ_WDMA3_HIT_LINE_CNT      (0x1 << 13)
#define ISP_IRQ_WQ_WDMA4_DONE              (0x1 << 16)
#define ISP_IRQ_WQ_WDMA5_DONE              (0x1 << 17)
#define ISP_IRQ_WQ_WDMA6_DONE              (0x1 << 18)
#define ISP_IRQ_WQ_WDMA7_DONE              (0x1 << 19)
#define ISP_IRQ_WQ_WDMA4_HIT_LINE_CNT      (0x1 << 20)
#define ISP_IRQ_WQ_WDMA5_HIT_LINE_CNT      (0x1 << 21)
#define ISP_IRQ_WQ_WDMA6_HIT_LINE_CNT      (0x1 << 22)
#define ISP_IRQ_WQ_WDMA7_HIT_LINE_CNT      (0x1 << 23)
#define ISP_IRQ_WQ_P0_FIFO_FULL            (0x1 << 24)
#define ISP_IRQ_WQ_P1_FIFO_FULL            (0x1 << 25)
#define ISP_IRQ_WQ_P2_FIFO_FULL            (0x1 << 26)
#define ISP_IRQ_WQ_P3_FIFO_FULL            (0x1 << 27)

typedef enum
{
    INT_P0_VIF_FS_RISING = 0,
    INT_P0_VIF_FS_FALLING = 1,
    INT_P1_VIF_FS_RISING = 2,
    INT_P1_VIF_FS_FALLING = 3,
    INT_P2_VIF_FS_RISING = 4,
    INT_P2_VIF_FS_FALLING = 5,
    INT_P0_FIFO_FULL = 6,
    INT_P1_FIFO_FULL = 7,
    INT_P2_FIFO_FULL = 8,
    INT_ISP_BUSY_RISING_EDGE = 9,
    INT_ISP_BUSY_FALLING_EDGE = 10,
    INT_DB_UPDATE_DONE = 11,
    INT_P0_ISPIF_VSYNC = 12,
    INT_P1_ISPIF_VSYNC = 13,
    INT_P0_VSYNC_ERR = 14,
    INT_P1_VSYNC_ERR = 15,
    ISP_INT_MAX = 16,
} ISP_INT_STATUS;

typedef struct
{
    unsigned int nIspIntCnt[16];
    unsigned int nIspInt2Cnt[16];
    unsigned int nIspInt3Cnt[16];
    unsigned int nIspInt4Cnt[16];
    unsigned int nIspInt5Cnt[16];
    unsigned int nFrameCount;
} IspIsrStatis_t;

typedef struct
{
    unsigned int u32IrqMode;
    unsigned int u32IrqGroup;
    unsigned int u32IrqMask;
} IspIsrMap_t;

void HalIspEnableInt(ISP_HAL_HANDLE hnd);

void HalIspEnableIrqMapTable(ISP_HAL_HANDLE hnd, IspIrqMode_e eMode, unsigned int u32Enable);

int HalIspCheckIrqMapTable(ISP_HAL_HANDLE hnd, IspIrqMode_e eMode, IspIrqStatus_e *eStatus);

typedef struct
{
    unsigned int u32FrameIntervalNanoSec;
    unsigned int u32PrevTickNanoSec;
} ISP_FRAME_INTERVAL_INFO_T;

typedef struct
{
    CamOsTimespec_t ts[16];
} ISP_IRQ_TIME_STAMP_T;

unsigned int HalIsp_GetSensorFrameCount(void);

int ISP_IrqRotProcFramePeriod(ISP_HAL_HANDLE hnd);

unsigned int ISP_GetIrqFrameDoneCount(unsigned int nCh);

void ISP_IrqClearCounter(void);

int ISP_IrqResetIpFlag(ISP_HAL_HANDLE hal, unsigned int *pResetFlag);

void ISP_SetIrqResetIpStatus(unsigned int nStatus);

unsigned int ISP_GetIrqResetIpStatus(void);

unsigned int HalIspIsr(ISP_HAL_HANDLE hal, unsigned int *pu32IspIsrParamWQ);

int HalIsp_ShowInts(char *sBuf, unsigned int nStrLen);

unsigned int HalIsp_GetIrqsCnt(unsigned int nId);

#endif
