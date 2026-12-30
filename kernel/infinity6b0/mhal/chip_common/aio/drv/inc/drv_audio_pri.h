#ifndef _MHAL_CHIP_COMMON_AIO_DRV_INC_DRV_AUDIO_PRI_H_
#define _MHAL_CHIP_COMMON_AIO_DRV_INC_DRV_AUDIO_PRI_H_

#include "../../hal/common/hal_audio_common.h"
#include "cam_os_wrapper.h"

typedef long int PcmFrames_t;

typedef enum
{
    PCM_STREAM_PLAYBACK = 0,
    PCM_STREAM_CAPTURE = 1,
} PcmStream_e;

struct AecInfo
{
    long long unsigned int nStartPts;
    long long int nReadPtr;
    long long int nWritePtr;
};

typedef struct AecInfo AecInfo_t;

typedef struct
{
    unsigned char szName[20];
    short unsigned int nChnId;
    unsigned char *pDmaArea;
    unsigned int tDmaAddr;
    unsigned int nBufBytes;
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
    volatile short unsigned int nState;
    unsigned int nRemainCount;
    BOOL bEnableIrq;
    PcmStream_e eStream;
    void *pPrivateData;
    short unsigned int nFrameBits;
    short unsigned int nHwFrameBits;
    short unsigned int nStatus;
    int (*copy)(struct PcmRuntimeData *, unsigned int, unsigned char *, unsigned int, unsigned int, PcmFrames_t);
};

typedef struct PcmRuntimeData PcmRuntimeData_t;

#endif
