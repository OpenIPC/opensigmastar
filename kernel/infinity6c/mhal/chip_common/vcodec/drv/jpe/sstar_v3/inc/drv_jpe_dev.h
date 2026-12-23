#ifndef _MHAL_CHIP_COMMON_VCODEC_DRV_JPE_SSTAR_V3_INC_DRV_JPE_DEV_H_
#define _MHAL_CHIP_COMMON_VCODEC_DRV_JPE_SSTAR_V3_INC_DRV_JPE_DEV_H_

#include "../../../../hal/common/inc/hal_vcodec_common.h"
#include "../../../../hal/common/inc/mhve_def.h"
#include "../../../../hal/i6c/jpe/inc/hal_jpe_defs.h"
#include "../../../../hal/i6c/jpe/inc/hal_jpe_ios.h"
#include "cam_os_wrapper.h"
#include "drv_jpe_ctx.h"
#include <linux/types.h>

typedef struct
{
    uint32 u32IsrCnt;
    uint32 u32IsrDoneCnt;
    uint32 u32IsrBufFullCnt;
    uint32 u32IsrRingFullCnt;
    uint32 u32IsrTimeoutCnt;
    CamOsTimespec_t stUtilizationCalcEnd;
    CamOsTimespec_t stEncodeStartTime;
    CamOsTimespec_t stIsrEndTime;
    u64 u64EncodeTotalNs;
    u32 u32FrameHwCostMs;
} ST_JpeDevMonitor;

struct JpeRegIndex_t
{
    int s32Id;
    void *base;
    int size;
};

typedef struct JpeRegIndex_t JpeRegIndex_t;

struct JpeDev_t
{
    int s32MagicNum;
    struct clk *pClock[6];
    u32 u32DevId;
    int nClockIdx;
    u32 u32ClockRate;
    u32 u32ClockCycle[2];
    int nRefCount;
    unsigned int uIrqNum;
    unsigned int uClkEnabled;
    CamOsMutex_t stJpeDevMutex;
    CamOsMutex_t stStreamMutex;
    s32 s32StreamMutexRef;
    JpeIos_t *pstJpeIos;
    JpeCtx_t *pJpeCtx[64];
    EncMMACB *pstJpeMMACB;
    codec_status_e eLastIrqState;
    int iState;
    int iDevUsers;
    u64 *pu64CmdqBuf;
    u32 u32ClkEnableRef;
    ST_JpeDevMonitor stJpeDevMonitor;
    uint8 u8SpecCheckNeed;
    int32 s32MaxClk;
    uint8 u8JpeTimeOutIrqEnable;
    uint8 u8JpeHwCycleEnable;
};

typedef struct JpeDev_t JpeDev_t;

typedef struct
{
    codec_status_e eIrqSts;
    u64 u64PhyInAddr;
    u64 u64OutputStartAddr;
    u32 u32EncodeBufSize;
    u32 u32CtxId;
} ST_JpeDevIsrInfo;

int DrvJpeClkEnableClock(JpeDev_t *pstJpeDev, int s32On);

int DrvJpeClkInit(JpeDev_t *pstJpeDev, uint32 u32DevId);

int DrvJpeClkDeinit(JpeDev_t *pstJpeDev);

JpeDev_t *DrvJpeGetDeviceHandle(u32 u32DevId);

void DrvJpeSetDeviceHandle(u32 u32DevId, JpeDev_t *pstJpeDev);

uint32 DrvJpeClkGetClock(uint32 u32DevId);

void DrvJpeClkSetClock(uint32 u32DevId, uint32 u32Clk);

int DrvJpeClkSetCycle(JpeDev_t *pstJpeDev, uint32 u32Rate);

JpeDev_t *DrvJpeDevCreate(u32 u32DevId);

int DrvJpeDevDestroy(JpeDev_t *pstJpeDev);

int DrvJpeDevRegister(JpeDev_t *pstJpeDev, JpeCtx_t *pstJpeCtx);

int DrvJpeDevUnregister(JpeDev_t *pstJpeDev, JpeCtx_t *pstJpeCtx);

int DrvJpeDevReset(JpeDev_t *pstJpeDev);

int DrvJpeDevEncDone(JpeDev_t *pstJpeDev, u8 u8Cmdq, u8 u8Droped);

int DrvJpeDevIsr(JpeDev_t *pstJpeDev, ST_JpeDevIsrInfo *pstJpeIsrInfo);

int DrvJpeDevAddOutBuff(JpeDev_t *pstJpeDev, u64 u64PhyOutAddr, u32 u32PhyOutSize, u32 *pu32CtxId);

int DrvJpeDevEncCancel(JpeDev_t *pstJpeDev, u8 u8Cmdq);

int DrvJpeDevEncFire(JpeDev_t *pstJpeDev, ST_JpeRegParams *pstJpeRegParams, ST_JpeEncTask *pstEncTask);

int DrvJpeDevSetBank(JpeDev_t *pstJpeDev, JpeRegIndex_t *pstJpeRegIndex);

#endif
