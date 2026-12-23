#ifndef _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6C_PUB_HAL_INTERRUPT_HANDLER_H_
#define _MHAL_CHIP_COMMON_ISP_HAL_INFINITY6C_PUB_HAL_INTERRUPT_HANDLER_H_

#include "../../../common/drv_ms_isp_general.h"
#include "cam_os_wrapper.h"
#include "hal_isp.h"
#include <linux/types.h>

typedef enum
{
    E_INT_P0_VIF_FS_RISING = 0,
    E_INT_P0_VIF_FS_FALLING = 1,
    E_INT_P1_VIF_FS_RISING = 2,
    E_INT_P1_VIF_FS_FALLING = 3,
    E_INT_P2_VIF_FS_RISING = 4,
    E_INT_P2_VIF_FS_FALLING = 5,
    E_INT_P0_FIFO_FULL = 6,
    E_INT_P1_FIFO_FULL = 7,
    E_INT_P2_FIFO_FULL = 8,
    E_INT_ISP_BUSY_RISING_EDGE = 9,
    E_INT_ISP_BUSY_FALLING_EDGE = 10,
    E_INT_P3_FIFO_FULL = 11,
    E_INT_P0_ISPIF_VSYNC = 12,
    E_INT_P1_ISPIF_VSYNC = 13,
    E_INT_P0_VSYNC_ERR = 14,
    E_INT_P1_VSYNC_ERR = 15,
    E_ISP_INT_MAX = 16,
} ISP_INT_STATUS_e;

typedef struct
{
    u32 nIspIntCnt[16];
    u32 nIspInt2Cnt[16];
    u32 nIspInt3Cnt[16];
    u32 nIspInt4Cnt[16];
    u32 nIspInt5Cnt[16];
    u32 nIspInt6Cnt[16];
    u32 nIspInt7Cnt[16];
    u32 nFrameCount;
} IspIsrStatis_t;

typedef struct
{
    u32 u32IrqMode;
    u32 u32IrqGroup;
    u32 u32IrqMask;
} IspIsrMap_t;

void HalIspDisableInt(ISP_HAL_HANDLE hnd);

void HalIspEnableInt(ISP_HAL_HANDLE hnd);

void HalIspMaskIntAll(ISP_HAL_HANDLE hnd);

void HalIspEnableIrqMapTable(ISP_HAL_HANDLE hnd, IspIrqMode_e eMode, u32 u32Enable);

typedef struct
{
    u32 u32FrameIntervalNanoSec;
    u32 u32PrevTickNanoSec;
} IspFrameIntervalInfo_t;

typedef struct
{
    CamOsTimespec_t ts[16];
} IspIrqTimeStamp_t;

u32 HalIspGetSensorFrameCount(u32 nDevId);

int HalIspIrqRotProcFramePeriod(u32 nDevId, ISP_HAL_HANDLE hnd);

u32 HalIspGetIrqFrameDoneCount(u32 nDevId, u32 nCh);

void HalIspIrqClearCounter(u32 nDevId);

int HalIspIrqResetIpByFlag(u32 nDevId, ISP_HAL_HANDLE hal, u32 *pResetFlag);

void HalIspSetIrqResetIpFlag(u32 nDevId, u32 nFlag);

u32 *HalIspGetIrqResetIpFlag(u32 nDevId);

void HalIspSetIrqResetIpStatus(u32 nDevId, u32 nStatus);

u32 HalIspGetIrqResetIpStatus(u32 nDevId);

u32 HalIspIsr(u32 nDevId, ISP_HAL_HANDLE hal, long unsigned int *pu32IspIsrParamWQ, IspIrqMode_e eMode, IspIrqStatus_e *eStatus);

int HalIspShowInts(u32 nDevId, char *sBuf, u32 nStrLen);

unsigned int HalIspGetIrqsCnt(u32 nDevId, unsigned int nId);

#endif
