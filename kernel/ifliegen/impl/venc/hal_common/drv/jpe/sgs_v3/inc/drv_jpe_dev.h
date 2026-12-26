#ifndef _DRV_JPE_DEV_H_
#define _DRV_JPE_DEV_H_

typedef struct DRV_JPE_DEV_DevMonitor_s DRV_JPE_DEV_DevMonitor_t;
typedef struct DRV_JPE_DEV_IsrInfo_s DRV_JPE_DEV_IsrInfo_t;
typedef struct DRV_JPE_DEV_JpeDev_s DRV_JPE_DEV_JpeDev_t;
typedef struct DRV_JPE_DEV_RegIndex_s DRV_JPE_DEV_RegIndex_t;
typedef struct HAL_JPE_DEFS_EncTask_s HAL_JPE_DEFS_EncTask_t;
typedef struct HAL_JPE_DEFS_RegParams_s HAL_JPE_DEFS_RegParams_t;
typedef struct HAL_VCODEC_COMMON_MMACB_s HAL_VCODEC_COMMON_MMACB_t;

#include "cam_os_wrapper.h"
#include "drv_jpe_ctx.h"
#include "drv_types.h"
#include "hal_jpe_defs.h"
#include "hal_jpe_ios.h"
#include "mhve_def.h"

struct DRV_JPE_DEV_DevMonitor_s
{
    uint32 u32IsrCnt;
    uint32 u32IsrDoneCnt;
    uint32 u32IsrBufFullCnt;
    uint32 u32IsrRingFullCnt;
    uint32 u32IsrTimeoutCnt;
    uint32 u32IsrBspOverflowCnt;
    CamOsTimespec_t stUtilizationCalcEnd;
    CamOsTimespec_t stEncodeStartTime;
    CamOsTimespec_t stIsrEndTime;
    u64 u64EncodeTotalNs;
    u32 u32FrameHwCostMs;
};

typedef struct DRV_JPE_DEV_DevMonitor_s DRV_JPE_DEV_DevMonitor_t;

struct DRV_JPE_DEV_RegIndex_s
{
    int s32Id;
    void *base;
    int size;
};

typedef struct DRV_JPE_DEV_RegIndex_s DRV_JPE_DEV_RegIndex_t;

struct DRV_JPE_DEV_JpeDev_s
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
    HAL_VCODEC_COMMON_MMACB_t *pstJpeMMACB;
    codec_status_e eLastIrqState;
    int iState;
    int iDevUsers;
    HAL_JPE_DEFS_RegParams_t stJpeRegParams;
    u64 *pu64CmdqBuf;
    u32 u32ClkEnableRef;
    DRV_JPE_DEV_DevMonitor_t stJpeDevMonitor;
    uint8 u8SpecCheckNeed;
    u32 u32MaxClk;
    uint8 u8LoadQns;
    uint8 u8JpeTimeOutIrqEnable;
    uint8 u8JpeHwCycleEnable;
    void (*funcIsrCb)(int, void *);
};

typedef struct DRV_JPE_DEV_JpeDev_s DRV_JPE_DEV_JpeDev_t;

struct DRV_JPE_DEV_IsrInfo_s
{
    codec_status_e eIrqSts;
    u64 u64PhyInAddr;
    u64 u64OutputStartAddr;
    u32 u32EncodeBufSize;
    u32 u32CtxId;
};

typedef struct DRV_JPE_DEV_IsrInfo_s DRV_JPE_DEV_IsrInfo_t;

DRV_JPE_DEV_JpeDev_t *DRV_JPE_DEV_Create(u32 u32DevId);

int DRV_JPE_DEV_Destroy(DRV_JPE_DEV_JpeDev_t *pstJpeDev);

int DRV_JPE_DEV_Register(DRV_JPE_DEV_JpeDev_t *pstJpeDev, JpeCtx_t *pstJpeCtx, u32 u32InstId);

int DRV_JPE_DEV_Unregister(DRV_JPE_DEV_JpeDev_t *pstJpeDev, JpeCtx_t *pstJpeCtx);

int DRV_JPE_DEV_Reset(DRV_JPE_DEV_JpeDev_t *pstJpeDev);

int DRV_JPE_DEV_CheckTaskEmpty(DRV_JPE_DEV_JpeDev_t *pstJpeDev);

int DRV_JPE_DEV_PowerOn(DRV_JPE_DEV_JpeDev_t *pstJpeDev, u8 u8On, u8 u8TaskDrop);

int DRV_JPE_DEV_EncDone(DRV_JPE_DEV_JpeDev_t *pstJpeDev, u8 u8Cmdq, u8 u8Droped);

HAL_JPE_DEFS_EncTask_t *DRV_JPE_DEV_GetHwTask(DRV_JPE_DEV_JpeDev_t *pstJpeDev, u32 u32CtxId);

int DRV_JPE_DEV_Isr(DRV_JPE_DEV_JpeDev_t *pstJpeDev, DRV_JPE_DEV_IsrInfo_t *pstJpeIsrInfo);

int DRV_JPE_DEV_AddOutBuff(DRV_JPE_DEV_JpeDev_t *pstJpeDev, u64 u64PhyOutAddr, u32 u32PhyOutSize, u32 *pu32CtxId);

int DRV_JPE_DEV_EncCancel(DRV_JPE_DEV_JpeDev_t *pstJpeDev, u8 u8Cmdq, s32 s32CtxId, u64 u64FrameNum);

int DRV_JPE_DEV_EncFire(DRV_JPE_DEV_JpeDev_t *pstJpeDev, HAL_JPE_DEFS_RegParams_t *pstJpeRegParams, HAL_JPE_DEFS_EncTask_t *pstEncTask);

int DRV_JPE_DEV_SetBank(DRV_JPE_DEV_JpeDev_t *pstJpeDev, DRV_JPE_DEV_RegIndex_t *pstJpeRegIndex);

#endif
