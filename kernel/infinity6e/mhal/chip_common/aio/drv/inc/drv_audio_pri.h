#ifndef _CHIP_COMMON_AIO_DRV_INC_DRV_AUDIO_PRI_H_
#define _CHIP_COMMON_AIO_DRV_INC_DRV_AUDIO_PRI_H_

#include "../../hal/common/hal_audio_common.h"
#include "cam_os_wrapper.h"
#include <linux/types.h>

typedef long int PcmFrames_t;

typedef enum
{
    PCM_STREAM_PLAYBACK = 0,
    PCM_STREAM_CAPTURE = 1,
} PcmStream_e;

struct AecInfo
{
    u64 nStartPts;
    s64 nReadPtr;
    s64 nWritePtr;
};

typedef struct AecInfo AecInfo_t;

typedef struct
{
    u8 szName[20];
    u16 nChnId;
    u8 *pDmaArea;
    dma_addr_t tDmaAddr;
    u32 nBufBytes;
    PcmFrames_t tBufSize;
    PcmFrames_t tPeriodSize;
    PcmFrames_t tApplPtr;
    CamOsSpinlock_t tLock;
    AecInfo_t tAecInfo;
} PcmDmaData_t;

struct PcmRuntimeData
{
    CamOsSpinlock_t tPcmLock;
    CamOsTsem_t tSleep;
    volatile u16 nState;
    u32 nRemainCount;
    BOOL bEnableIrq;
    PcmStream_e eStream;
    void *pPrivateData;
    u16 nFrameBits;
    u16 nHwFrameBits;
    u16 nStatus;
    s32 (*copy)(struct PcmRuntimeData *, u32, u8 *, u32, u32, PcmFrames_t);
};

typedef struct PcmRuntimeData PcmRuntimeData_t;

#endif
