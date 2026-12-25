#ifndef _IMPL_AIO_HAL_COMMON_DRV_AUDIO_PRI_H_
#define _IMPL_AIO_HAL_COMMON_DRV_AUDIO_PRI_H_

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"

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

struct PcmRuntimeData_s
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
    MI_S32 (*copy)(struct PcmRuntimeData_s *, MI_U32, MI_U8 *, MI_U32, MI_U32, PcmFrames_t);
    void (*DmaThdCb)(void *);
    void (*DmaXrunCb)(void *);
    void *pDmaThdPar;
    void *pDmaXrunPar;
    MI_U16 nOriginalThdValue;
};

typedef struct PcmRuntimeData_s PcmRuntimeData_t;

#endif
