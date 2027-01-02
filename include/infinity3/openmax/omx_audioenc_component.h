#ifndef _OMX_AUDIOENC_COMPONENT_H_
#define _OMX_AUDIOENC_COMPONENT_H_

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

struct AENC_PROCFS_PORTPARAM
{
    OMX_U32 nBufferCountActual;
    OMX_U32 nBufferSize;
    OMX_U32 nBufferQueue;
    OMX_U32 nChannels;
    OMX_U32 nSamplingRate;
    OMX_TICKS nTimeStamp;
    OMX_S8 sParam[100];
};

typedef struct AENC_PROCFS_PORTPARAM AENC_PROCFS_PORTPARAM;

struct OMX_CONFIG_PROCFS_AENC
{
    OMX_U32 bActive;
    OMX_S8 sRole[8];
    AENC_PROCFS_PORTPARAM sSubDevPorts[2];
};

typedef struct OMX_CONFIG_PROCFS_AENC OMX_CONFIG_PROCFS_AENC;

struct omx_audioenc_component_PrivateType
{
    omx_base_filter_PrivateType_FIELDS
    AVCodec *avCodec;
    AVCodecContext *avCodecContext;
    SwrContext *swrContext;
    OMX_AUDIO_PARAM_ADPCMTYPE pAudioAdpcm;
    OMX_AUDIO_PARAM_G726TYPE pAudioG726;
    OMX_AUDIO_PARAM_PCMMODETYPE pAudioG711;
    OMX_AUDIO_PARAM_AACPROFILETYPE pAudioAac;
    OMX_AUDIO_PARAM_AMRTYPE pAudioAmr;
    OMX_AUDIO_PARAM_OPUSTYPE pAudioOpus;
    OMX_AUDIO_PARAM_PCMMODETYPE pAudioPcmMode;
    OMX_BOOL avcodecReady;
    OMX_U16 minBufferLength;
    OMX_U8 *internalOutputBuffer;
    OMX_S32 isFirstBuffer;
    OMX_S32 positionInOutBuf;
    OMX_S32 isNewBuffer;
    OMX_U32 audio_coding_type;
    OMX_U8 *temp_buffer;
    OMX_S32 temp_buffer_filledlen;
    OMX_U8 *temp_outbuffer;
    OMX_U8 temp_outbuffer_offset;
    OMX_S32 temp_outbuffer_filledlen;
    OMX_U8 *input_buffer;
    OMX_S32 input_buffer_filledlen;
    OMX_S32 input_buffer_alloclen;
    OMX_U8 *encInBuffer;
    OMX_S32 frame_length;
    OMX_U32 frame_interval;
    OMX_TICKS nTimeBase;
    void *hFfmpeg;
    OMX_BOOL bOneFrameMode;
    OMX_CONFIG_PROCFS_AENC *pProcfsDevData;
    OMX_U8 *data;
};

typedef struct omx_audioenc_component_PrivateType omx_audioenc_component_PrivateType;

#endif
