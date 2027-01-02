#ifndef _OMX_AVQE_A_COMPONENT_H_
#define _OMX_AVQE_A_COMPONENT_H_

#include <pthread.h>
#include "tsemaphore.h"
#include "queue.h"
#include "omx_base_port.h"
#include "omx_base_filter.h"
#include "extension_struct.h"
#include "OMX_Types.h"
#include "OMX_Core.h"
#include "OMX_Component.h"
#include "OMX_Audio.h"
#include "AudioWnrProcess.h"
#include "AudioSRCProcess.h"
#include "AudioProcess.h"
#include "AudioAecProcess.h"

struct AVQE_PROCFS_PORTPARAM
{
    OMX_U32 nBufferCountActual;
    OMX_U32 nBufferSize;
    OMX_U32 nChannels;
    OMX_U32 nSamplingRate;
    OMX_TICKS nTimeStamp;
};

typedef struct AVQE_PROCFS_PORTPARAM AVQE_PROCFS_PORTPARAM;

struct AVQE_PROCFS_REFPARAM
{
    OMX_U32 nChannels;
    OMX_U32 nSamplingRate;
};

typedef struct AVQE_PROCFS_REFPARAM AVQE_PROCFS_REFPARAM;

struct AVQE_PROCFS_ATTRPARAM
{
    OMX_U32 bAec;
    OMX_U32 bNr;
    OMX_U32 nNrLevel;
    OMX_U32 bAgc;
    OMX_S32 nAgcLevel;
    OMX_U32 nWnrMode;
    OMX_U32 bEq;
    OMX_S8 sEqTable[1054];
};

typedef struct AVQE_PROCFS_ATTRPARAM AVQE_PROCFS_ATTRPARAM;

struct OMX_CONFIG_PROCFS_AVQE
{
    OMX_U32 bActive;
    AVQE_PROCFS_PORTPARAM sSubDevPorts[2];
    AVQE_PROCFS_REFPARAM sSubDevRef;
    AVQE_PROCFS_ATTRPARAM sSubDevAttr;
};

typedef struct OMX_CONFIG_PROCFS_AVQE OMX_CONFIG_PROCFS_AVQE;

struct omx_avqe_component_PortType
{
    omx_base_PortType_FIELDS
    OMX_AUDIO_PARAM_PORTFORMATTYPE sAudioParam;
    OMX_AUDIO_PARAM_PCMMODETYPE pAudioPcmMode;
};

typedef struct omx_avqe_component_PortType omx_avqe_component_PortType;

struct omx_avqe_component_PrivateType
{
    omx_base_filter_PrivateType_FIELDS
    AudioAecProcessStruct ap_aec_struct;
    AudioProcessStruct ap_struct;
    SRCStructProcess src_struct;
    SRC_HANDLE src_handle;
    WnrParams wnr_params;
    char *aecWorkingBuffer;
    char *apcWorkingBuffer;
    char *srcWorkingBuffer;
    char *wnrWorkingBuffer;
    OMX_S16 AecUlBuf[256];
    OMX_S16 AecDlBuf[256];
    OMX_S16 AecRefBuf[256];
    OMX_S16 aecDelayDlBuf[3840];
    OMX_S16 nDelayBufWrPos;
    OMX_S16 nDelayBufRdPos;
    OMX_U8 *intOutBuf;
    OMX_U8 *tmpOutBuf;
    OMX_U32 nIntOutBufWrPos;
    OMX_U32 nIntOutBufRdPos;
    OMX_U32 nIntOutBufFilledLen;
    OMX_U32 nTmpOutBufWrPos;
    OMX_U32 nTmpOutBufRdPos;
    OMX_U32 nTmpOutBufFilledLen;
    OMX_U32 nTmpOutBufLen;
    OMX_TICKS nIntOutTimeBase;
    OMX_S16 tmpUlBuf[256];
    OMX_S16 tmpUlBufLen;
    OMX_TICKS nTimeBase;
    OMX_TICKS nTimeInterval;
    OMX_TICKS nSinkTimeBase;
    OMX_TICKS nSrcTimeBase;
    OMX_TICKS nSrcTimeStamp;
    OMX_BOOL bUpdatePtr;
    int dmaFd;
    OMX_AUDIO_CONFIG_ECHOCANCELATIONTYPE pAec;
    OMX_AUDIO_CONFIG_NOISEREDUCTIONTYPE pNr;
    OMX_AUDIO_CONFIG_AGCTYPE pAgc;
    OMX_AUDIO_CONFIG_WINDNOISEREDUCTIONTYPE pWnr;
    OMX_AUDIO_CONFIG_MSEQUALIZERTYPE pEq;
    OMX_BOOL bAbsTimeMode;
    OMX_AUDIO_PARAM_PCMMODETYPE pAudioRefPcmMode;
    OMX_CONFIG_PROCFS_AVQE *pProcfsDevData;
    OMX_S16 curOutBuf[512];
    pthread_mutex_t buf_mutex;
    OMX_BOOL bAecInit;
    OMX_BOOL bApcInit;
    OMX_BOOL bWnrInit;
    OMX_BOOL bSrcInit;
};

typedef struct omx_avqe_component_PrivateType omx_avqe_component_PrivateType;

#endif
