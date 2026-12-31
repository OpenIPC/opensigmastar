#ifndef _OMX_AUDIODEC_COMPONENT_H_
#define _OMX_AUDIODEC_COMPONENT_H_

#include <pthread.h>
#include "tsemaphore.h"
#include "queue.h"
#include "omx_base_port.h"
#include "omx_base_filter.h"
#include "extension_struct.h"
#include "ffmpeg_api.h"
#include "OMX_Types.h"
#include "OMX_Core.h"
#include "OMX_Component.h"
#include "OMX_Audio.h"

struct ADEC_PROCFS_PORTPARAM
{
    OMX_U32 nBufferCountActual;
    OMX_U32 nBufferSize;
    OMX_U32 nChannels;
    OMX_U32 nSamplingRate;
    OMX_TICKS nTimeStamp;
    OMX_S8 sParam[100];
};

typedef struct ADEC_PROCFS_PORTPARAM ADEC_PROCFS_PORTPARAM;

struct OMX_CONFIG_PROCFS_ADEC
{
    OMX_U32 bActive;
    OMX_S8 sRole[8];
    ADEC_PROCFS_PORTPARAM sSubDevPorts[2];
};

typedef struct OMX_CONFIG_PROCFS_ADEC OMX_CONFIG_PROCFS_ADEC;

struct omx_audiodec_component_PrivateType
{
    omx_base_filter_PrivateType_FIELDS
    AVCodec *avCodec;
    AVCodecContext *avCodecContext;
    AVFrame avFrame;
    SwrContext *swrContext;
    OMX_AUDIO_PARAM_ADPCMTYPE pAudioAdpcm;
    OMX_AUDIO_PARAM_G726TYPE pAudioG726;
    OMX_AUDIO_PARAM_PCMMODETYPE pAudioG711;
    OMX_AUDIO_PARAM_AMRTYPE pAudioAmr;
    OMX_AUDIO_PARAM_OPUSTYPE pAudioOpus;
    OMX_AUDIO_PARAM_PCMMODETYPE pAudioPcmMode;
    OMX_BOOL avcodecReady;
    OMX_U16 minBufferLength;
    OMX_U8 *internalOutputBuffer;
    OMX_U32 internalOutputBufferSize;
    OMX_U32 internalOutputBufferFilledSize;
    OMX_S32 isFirstBuffer;
    OMX_S32 positionInOutBuf;
    OMX_S32 isNewBuffer;
    OMX_U32 audio_coding_type;
    OMX_U8 *extradata;
    OMX_U32 extradata_size;
    void *hFfmpeg;
    OMX_CONFIG_PROCFS_ADEC *pProcfsDevData;
    OMX_U32 bufCorrupt;
    OMX_TICKS nOldTimeStamp;
};

typedef struct omx_audiodec_component_PrivateType omx_audiodec_component_PrivateType;

#endif
