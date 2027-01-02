#ifndef _IMPL_VENC_HAL_COMMON_DRV_JPE_SSTAR_V3_INC_DRV_JPE_DEV_H_
#define _IMPL_VENC_HAL_COMMON_DRV_JPE_SSTAR_V3_INC_DRV_JPE_DEV_H_

#include "../../../../hal/common/inc/hal_vcodec_common.h"
#include "../../../../hal/common/inc/mhve_def.h"
#include "../../../../hal/iford/jpe/inc/hal_jpe_defs.h"
#include "../../../../hal/iford/jpe/inc/hal_jpe_ios.h"
#include "cam_os_wrapper.h"
#include "drv_jpe_ctx.h"

enum CODEC_CLK_e
{
    CODEC_CLKGEN_27MHZ = 27000000,
    CODEC_CLKGEN_36MHZ = 36000000,
    CODEC_CLKGEN_72MHZ = 72000000,
    CODEC_CLKGEN_108MHZ = 108000000,
    CODEC_CLKGEN_120MHZ = 120000000,
    CODEC_CLKGEN_123MHZ = 123000000,
    CODEC_CLKGEN_123P4MHZ = 123400000,
    CODEC_CLKGEN_144MHZ = 144000000,
    CODEC_CLKGEN_160MHZ = 160000000,
    CODEC_CLKGEN_168MHZ = 168000000,
    CODEC_CLKGEN_172MHZ = 172000000,
    CODEC_CLKGEN_172P8MHZ = 172800000,
    CODEC_CLKGEN_216MHZ = 216000000,
    CODEC_CLKGEN_192MHZ = 192000000,
    CODEC_CLKGEN_240MHZ = 240000000,
    CODEC_CLKGEN_261MHZ = 261000000,
    CODEC_CLKGEN_288MHZ = 288000000,
    CODEC_CLKGEN_300MHZ = 300000000,
    CODEC_CLKGEN_312MHZ = 312000000,
    CODEC_CLKGEN_320MHZ = 320000000,
    CODEC_CLKGEN_324MHZ = 324000000,
    CODEC_CLKGEN_336MHZ = 336000000,
    CODEC_CLKGEN_345MHZ = 345000000,
    CODEC_CLKGEN_348MHZ = 348000000,
    CODEC_CLKGEN_380MHZ = 380000000,
    CODEC_CLKGEN_384MHZ = 384000000,
    CODEC_CLKGEN_408MHZ = 408000000,
    CODEC_CLKGEN_420MHZ = 420000000,
    CODEC_CLKGEN_432MHZ = 432000000,
    CODEC_CLKGEN_456MHZ = 456000000,
    CODEC_CLKGEN_466MHZ = 466000000,
    CODEC_CLKGEN_468MHZ = 468000000,
    CODEC_CLKGEN_480MHZ = 480000000,
    CODEC_CLKGEN_504MHZ = 504000000,
    CODEC_CLKGEN_533MHZ = 533000000,
    CODEC_CLKGEN_540MHZ = 540000000,
    CODEC_CLKGEN_552MHZ = 552000000,
    CODEC_CLKGEN_576MHZ = 576000000,
    CODEC_CLKGEN_600MHZ = 600000000,
    CODEC_CLKGEN_636MHZ = 636000000,
    CODEC_CLKGEN_672MHZ = 672000000,
    CODEC_CLKGEN_708MHZ = 708000000,
    CODEC_CLKGEN_720MHZ = 720000000,
    CODEC_CLKGEN_864MHZ = 864000000,
    CODEC_CLKGEN_INVALID = -1,
};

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
    void *pClock;
    u32 u32DevId;
    u32 u32ClockRate;
    u32 u32ClockCycle[2];
    u32 u32DfsClock[8];
    u32 u32TotalClock[16];
    u32 u32DfsClockNum;
    u32 u32TotalClockNum;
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
    ST_JpeRegParams stJpeRegParams;
    u64 *pu64CmdqBuf;
    u32 u32ClkEnableRef;
    ST_JpeDevMonitor stJpeDevMonitor;
    uint8 u8SpecCheckNeed;
    u32 u32MaxClk;
    uint8 u8LoadQns;
    uint8 u8JpeTimeOutIrqEnable;
    uint8 u8JpeHwCycleEnable;
    void (*funcIsrCb)(int, void *);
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

uint32 DrvJpeGetBestClkRate(JpeDev_t *pstJpeDev, uint32 u32Rate);

uint32 DrvJpeClkGetClock(uint32 u32DevId);

void DrvJpeClkSetClock(uint32 u32DevId, uint32 u32Clk);

int DrvJpeClkSetCycle(JpeDev_t *pstJpeDev, uint32 u32Rate);

int DrvJpeSetDefaultClkAttribute(JpeDev_t *pstJpeDev, uint32 u32DevId);

int DrvJpeClkGetResourceMem(uint32 u32DevId, void **ppBase, int *ps32Size);

int DrvJpeClkGetResourceIrq(uint32 u32DevId, int *ps32Irq);

int DrvJpeClkEnableClock(JpeDev_t *pstJpeDev, int s32On);

int DrvJpeClkInit(JpeDev_t *pstJpeDev, uint32 u32DevId);

int DrvJpeClkDeinit(JpeDev_t *pstJpeDev);

JpeDev_t *DrvJpeGetDeviceHandle(uint32 u32DevId);

int DrvJpeSetSStarClkRate(JpeDev_t *pstJpeDev, uint32 u32Rate);

JpeDev_t *DrvJpeDevCreate(u32 u32DevId);

int DrvJpeDevDestroy(JpeDev_t *pstJpeDev);

int DrvJpeDevRegister(JpeDev_t *pstJpeDev, JpeCtx_t *pstJpeCtx, u32 u32InstId);

int DrvJpeDevUnregister(JpeDev_t *pstJpeDev, JpeCtx_t *pstJpeCtx);

int DrvJpeDevReset(JpeDev_t *pstJpeDev);

int DrvJpeDevCheckTaskUsed(JpeDev_t *pstJpeDev);

int DrvJpeDevPowerOn(JpeDev_t *pstJpeDev, u8 u8On, u8 u8TaskDrop);

int DrvJpeDevEncDone(JpeDev_t *pstJpeDev, u8 u8Cmdq, u8 u8Droped);

int DrvJpeDevIsr(JpeDev_t *pstJpeDev, ST_JpeDevIsrInfo *pstJpeIsrInfo);

ST_JpeEncTask *DrvJpeDevGetHwTask(JpeDev_t *pstJpeDev, u32 u32CtxId);
int DrvJpeDevIsr(JpeDev_t *pstJpeDev, ST_JpeDevIsrInfo *pstJpeIsrInfo);

int DrvJpeDevAddOutBuff(JpeDev_t *pstJpeDev, u64 u64PhyOutAddr, u32 u32PhyOutSize, u32 *pu32CtxId);

int DrvJpeDevEncCancel(JpeDev_t *pstJpeDev, u8 u8Cmdq, s32 s32CtxId, u64 u64FrameNum);

int DrvJpeDevEncFire(JpeDev_t *pstJpeDev, ST_JpeRegParams *pstJpeRegParams, ST_JpeEncTask *pstEncTask);

int DrvJpeDevSetBank(JpeDev_t *pstJpeDev, JpeRegIndex_t *pstJpeRegIndex);

int DrvJpeDevClkForceSetBit(u8 u8On);

void DrvJpeDevDebugDump(JpeDev_t *pstJpeDev);

#endif
