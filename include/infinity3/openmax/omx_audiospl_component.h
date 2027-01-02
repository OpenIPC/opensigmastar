#ifndef _OMX_AUDIOSPL_COMPONENT_H_
#define _OMX_AUDIOSPL_COMPONENT_H_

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

struct ASPL_PROCFS_INPORTPARAM
{
    OMX_U32 nBufferCountActual;
    OMX_U32 nBufferSize;
    OMX_U32 nBufferQueue;
    OMX_TICKS nTimeStamp;
};

typedef struct ASPL_PROCFS_INPORTPARAM ASPL_PROCFS_INPORTPARAM;

struct ASPL_PROCFS_OUTPORTPARAM
{
    OMX_U32 bEnable;
    OMX_U32 nBufferCountActual;
    OMX_U32 nBufferSize;
    OMX_U32 nBufferQueue;
    OMX_U32 nAllocSize;
    OMX_TICKS nTimeStamp;
};

typedef struct ASPL_PROCFS_OUTPORTPARAM ASPL_PROCFS_OUTPORTPARAM;

struct OMX_CONFIG_PROCFS_ASPL
{
    OMX_U32 bActive;
    OMX_U32 nChannels;
    OMX_U32 nSamplingRate;
    OMX_U32 nBufQueueSize;
    ASPL_PROCFS_INPORTPARAM sSubDevInPorts;
    ASPL_PROCFS_OUTPORTPARAM sSubDevOutPorts[4];
};

typedef struct OMX_CONFIG_PROCFS_ASPL OMX_CONFIG_PROCFS_ASPL;

struct omx_audiospl_component_PortType
{
    omx_base_PortType_FIELDS
    OMX_AUDIO_PARAM_PORTFORMATTYPE sAudioParam;
    OMX_S32 nRdPtr;
    OMX_S32 nWrPtr;
};

typedef struct omx_audiospl_component_PortType omx_audiospl_component_PortType;

struct omx_audiospl_component_PrivateType
{
    omx_base_filter_PrivateType_FIELDS
    OMX_BOOL isMarkBuf[5];
    OMX_U32 nEosFlags;
    OMX_S8 *pBufQueue;
    OMX_U32 nBufQueueSize;
    OMX_U64 nTimeOffset[5];
    OMX_AUDIO_PARAM_PCMMODETYPE pAudioPcmMode;
    OMX_CONFIG_PROCFS_ASPL *pProcfsDevData;
};

typedef struct omx_audiospl_component_PrivateType omx_audiospl_component_PrivateType;

#endif
