#ifndef _IMPL_ISP_HAL_COMMON_IFADO_HAL_INTERRUPT_HANDLER_H_
#define _IMPL_ISP_HAL_COMMON_IFADO_HAL_INTERRUPT_HANDLER_H_

#include "../drv_ms_isp_general.h"
#include "cam_os_wrapper.h"
#include "hal_isp.h"
#include "ms_platform.h"

#define ISP_INT_GROUP_MAX    8
#define ISP_INT_FRAME_CH_MAX 32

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

void HalIspDisableInt(HAL_ISP_HANDLE hnd);

void HalIspEnableInt(HAL_ISP_HANDLE hnd);

void HalIspMaskIntAll(HAL_ISP_HANDLE hnd);

void HalIspEnableIrqMapTable(HAL_ISP_HANDLE hnd, IspIrqMode_e eMode, u32 u32Enable);

typedef struct
{
    u32 u32FrameIntervalNanoSec;
    u32 u32PrevTickNanoSec;
} IspFrameIntervalInfo_t;

typedef struct
{
    CamOsTimespec_t ts[16];
} IspIrqTimeStamp_t;

u32 HalIspGetIrqFrameDoneCount(u32 nDevId, u32 nCh);

void HalIspIrqClearCounter(u32 nDevId);

int HalIspIrqResetIpByFlag(u32 nDevId, HAL_ISP_HANDLE hal, u32 *pResetFlag);

void HalIspSetIrqResetIpFlag(u32 nDevId, u32 nFlag);

u32 *HalIspGetIrqResetIpFlag(u32 nDevId);

void HalIspSetIrqResetIpStatus(u32 nDevId, u32 nStatus);

u32 HalIspGetIrqResetIpStatus(u32 nDevId);

u32 HalIspIsr(u32 nDevId, HAL_ISP_HANDLE hal, long unsigned int *pu32IspIsrParamWQ, IspIrqMode_e eMode, IspIrqStatus_e *eStatus);

unsigned int HalIspGetIrqsCnt(u32 nDevId, unsigned int nId);

void HalIspMaskInt1(HAL_ISP_HANDLE hnd, u32 mask);

extern IspIsrStatis_t g_stIspInts[1];
extern u32 g_u32IspFrameDoneIntCnt[1][ISP_INT_FRAME_CH_MAX];
extern u32 g_u32IspFrameDonePeriod[1][ISP_INT_FRAME_CH_MAX];
extern u16 g_u16IspFrameModeEn[1];
extern u16 g_u16IspChMap[1];
extern IspIrqTimeStamp_t g_stIspIrqTS[1][ISP_INT_GROUP_MAX];
extern IspFrameIntervalInfo_t g_stIspFrameIntervalInfo[1][ISP_INT_GROUP_MAX][16];
extern u32 g_u32IspIrqLineCnt[1][ISP_INT_GROUP_MAX][16];
extern u32 g_u32IspIrqLineCntStats[1][ISP_INT_GROUP_MAX][16][16];

#endif
