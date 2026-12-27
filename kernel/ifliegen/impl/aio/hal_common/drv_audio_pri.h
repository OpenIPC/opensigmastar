#ifndef _DRV_AUDIO_PRI_H_
#define _DRV_AUDIO_PRI_H_

typedef struct DRV_AUDIO_PcmRuntimeData_s PcmRuntimeData_t;

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"

#define PCM_STATUS_INIT     0x01
#define PCM_STATUS_SETUP    0x02
#define PCM_STATUS_OPEN     0x04
#define PCM_STATUS_PREPARED 0x08
#define PCM_STATUS_RUNNING  0x10
#define PCM_STATUS_XRUN     0x20
#define PCM_STATUS_PAUSED   0x40

#define DMA_EMPTY    0
#define DMA_UNDERRUN 1
#define DMA_FULL     2
#define DMA_OVERRUN  3
#define DMA_NORMAL   4
#define DMA_INIT     5

typedef long int PcmFrames_t;

typedef enum
{
    E_PCM_STREAM_PLAYBACK = 0,
    E_PCM_STREAM_CAPTURE = 1,
} PcmStream_e;

typedef struct
{
    MI_U8 szName[20];
    MI_U16 nChnId;
    void *pDmaArea;
    MI_PHY tDmaAddr;
    MI_U32 nBufBytes;
    PcmFrames_t tBufSize;
    PcmFrames_t tPeriodSize;
    PcmFrames_t tApplPtr;
    CamOsSpinlock_t tLock;
} PcmDmaData_t;

struct DRV_AUDIO_PcmRuntimeData_s
{
    CamOsSpinlock_t tPcmLock;
    CamOsTsem_t tSleep;
    volatile MI_U16 nState;
    MI_U32 nRemainCount;
    MI_BOOL bEnableIrq;
    PcmStream_e eStream;
    void *pPrivateData;
    MI_U16 nFrameBits;
    MI_U16 nHwFrameBits;
    MI_U16 nStatus;
    MI_U32 u32LocalFifoCnt;
    MI_U32 u32XrunIrqCnt;
    MI_U32 u32PeriodIrqCnt;
    MI_U16 nOriginalThdValue;
    MI_S32 (*copy)(struct DRV_AUDIO_PcmRuntimeData_s *, MI_U32, MI_U8 *, MI_U32, MI_U32, PcmFrames_t);
    void (*dmaThdCb)(void *);
    void (*dmaXrunCb)(void *);
    void *pDmaThdPar;
    void *pDmaXrunPar;
};

typedef struct DRV_AUDIO_PcmRuntimeData_s PcmRuntimeData_t;

#endif
