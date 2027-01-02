/*
  OpenMAX audio encoder component on top of FFmpeg.
  Based on Bellagio's ffmpeg-dist/src/omx_audioenc_component.c

  Copyright (C) 2007-2011 STMicroelectronics
  Copyright (C) 2007-2011 Nokia Corporation and/or its subsidiary(-ies).

  Changed for SigmaStar infinity3

  This library is free software; you can redistribute it and/or modify it under
  the terms of the GNU Lesser General Public License as published by the Free
  Software Foundation; either version 2.1 of the License, or (at your option)
  any later version.

  This library is distributed in the hope that it will be useful, but WITHOUT
  ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
  FOR A PARTICULAR PURPOSE.  See the GNU Lesser General Public License for more
  details.

  You should have received a copy of the GNU Lesser General Public License
  along with this library; if not, write to the Free Software Foundation, Inc.,
  51 Franklin St, Fifth Floor, Boston, MA
  02110-1301  USA

*/

#include <dlfcn.h>
#include <stdlib.h>
#include <string.h>
#include "omxcore.h"
#include "ffmpeg_lib.h"
#include "omx_base_audio_port.h"
#include "omx_audioenc_component.h"
#include "procfs.h"

#define FFMPEG_LIB "/lib/libffmpeg.so"
#define MAX_COMPONENT_AUDIOENC 4
#define PORT_BUFFER_SIZE 0x400
#define DEFAULT_RATE 48000

#define OUTPUT_FRAME_SIZE 2048
#define TEMP_BUFFER_SIZE 0x10000
#define MAX_INPUT_SIZE 0x8000

/** Number of Audio Encoder Component Instance */
static OMX_U32 noaudioencInstance = 0;

/* AAC sampling rates */
static const OMX_U32 AacSampleRate[] = { 8000, 11025, 12000, 16000, 22050, 24000, 32000, 44100, 48000 };

extern const char *OMX_ACODEC_version;

AVCodec *(*ff_avcodec_find_encoder)(enum AVCodecID id);
int (*ff_avcodec_fill_audio_frame)(AVFrame *frame, int nb_channels, enum AVSampleFormat sample_fmt, const uint8_t *buf, int buf_size, int align);
int (*ff_avcodec_encode_audio2)(AVCodecContext *avctx, AVPacket *avpkt, const AVFrame *frame, int *got_packet_ptr);
int (*ff_av_sample_fmt_is_planar)(enum AVSampleFormat sample_fmt);
int (*ff_av_get_bytes_per_sample)(enum AVSampleFormat sample_fmt);
enum AVSampleFormat (*ff_av_get_packed_sample_fmt)(enum AVSampleFormat sample_fmt);
void (*ff_av_dict_free)(AVDictionary **m);
int (*ff_av_dict_set)(AVDictionary **pm, const char *key, const char *value, int flags);
AVDictionaryEntry *(*ff_av_dict_get)(AVDictionary *m, const char *key, const AVDictionaryEntry *prev, int flags);

OMX_ERRORTYPE omx_audioenc_component_Destructor(OMX_COMPONENTTYPE *openmaxStandComp);
OMX_ERRORTYPE omx_audioenc_component_MessageHandler(OMX_COMPONENTTYPE *openmaxStandComp, internalRequestMessageType *message);
OMX_ERRORTYPE omx_audioenc_component_SetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure);
OMX_ERRORTYPE omx_audioenc_component_GetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure);
OMX_ERRORTYPE omx_audioenc_component_ComponentRoleEnum(OMX_HANDLETYPE hComponent, OMX_U8 *cRole, OMX_U32 nIndex);
void omx_audioenc_component_SetInternalParameters(OMX_COMPONENTTYPE *openmaxStandComp);
void omx_audioenc_component_BufferMgmtCallback(OMX_COMPONENTTYPE *openmaxStandComp, OMX_BUFFERHEADERTYPE *pInputBuffer, OMX_BUFFERHEADERTYPE *pOutputBuffer);
void *omx_audioenc_component_BufferMgmtFunction(void *param);

#define LOAD_SYMBOL(func, sym) \
    do \
    { \
        func = dlsym(omx_audioenc_component_Private->hFfmpeg, sym); \
        if (func == NULL) \
        { \
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "the library %s not found " sym "- %s\n", FFMPEG_LIB, dlerror()); \
            return OMX_ErrorUndefined; \
        } \
    } while (0)

static void OpenDefaultLib(omx_audioenc_component_PrivateType *omx_audioenc_component_Private)
{
    omx_audioenc_component_Private->hFfmpeg = dlopen(FFMPEG_LIB, RTLD_NOW);
    if (omx_audioenc_component_Private->hFfmpeg == NULL)
    {
        DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "could not load %s: %s\n", FFMPEG_LIB, dlerror());
    }
    else
    {
        DEBUG(AENC_MESSAGES | DEFAULT_MESSAGES, "load %s success\n", FFMPEG_LIB);
    }
}

OMX_ERRORTYPE OMX_ffmpegEncLibLoad(OMX_COMPONENTTYPE *openmaxStandComp)
{
    omx_audioenc_component_PrivateType *omx_audioenc_component_Private = openmaxStandComp->pComponentPrivate;
    char flib[100];
    char *path;

    omx_audioenc_component_Private->hFfmpeg = NULL;
    path = getenv("FFMPEG_LIB");
    if (path == NULL)
    {
        OpenDefaultLib(omx_audioenc_component_Private);
    }
    else
    {
        if (strlen(path) < sizeof(flib) - sizeof("/libffmpeg.so"))
        {
            sprintf(flib, "%s/libffmpeg.so", path);
            omx_audioenc_component_Private->hFfmpeg = dlopen(flib, RTLD_NOW);
            if (omx_audioenc_component_Private->hFfmpeg == NULL)
            {
                DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "could not load %s: %s\n", flib, dlerror());
            }
            else
            {
                DEBUG(AENC_MESSAGES | DEFAULT_MESSAGES, "load %s success\n", flib);
            }
        }
        else
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "%s input path is too long!!\n", path);
        }
        if (omx_audioenc_component_Private->hFfmpeg == NULL)
            OpenDefaultLib(omx_audioenc_component_Private);
    }
    if (omx_audioenc_component_Private->hFfmpeg == NULL)
        return OMX_ErrorUndefined;

    LOAD_SYMBOL(ff_avcodec_register_all, "MsIpcmAvcodecRegisterAll");
    LOAD_SYMBOL(ff_avcodec_find_encoder, "MsIpcmAvcodecFindEncoder");
    LOAD_SYMBOL(ff_avcodec_alloc_context3, "MsIpcmAvcodecAllocContext3");
    LOAD_SYMBOL(ff_avcodec_open2, "MsIpcmAvcodecOpen2");
    LOAD_SYMBOL(ff_avcodec_close, "MsIpcmAvcodecClose");
    LOAD_SYMBOL(ff_avcodec_get_frame_defaults, "MsIpcmAvcodecGetFrameDefaults");
    LOAD_SYMBOL(ff_avcodec_fill_audio_frame, "MsIpcmAvcodecFillAudioFrame");
    LOAD_SYMBOL(ff_avcodec_encode_audio2, "MsIpcmAvcodecEncodeAudio2");
    LOAD_SYMBOL(ff_av_init_packet, "MsIpcmAvInitPacket");
    LOAD_SYMBOL(ff_av_sample_fmt_is_planar, "MsIpcmAvSampleFmtIsPlanar");
    LOAD_SYMBOL(ff_av_samples_get_buffer_size, "MsIpcmAvSamplesGetBufferSize");
    LOAD_SYMBOL(ff_av_get_bytes_per_sample, "MsIpcmAvGetBytesPerSample");
    LOAD_SYMBOL(ff_av_get_packed_sample_fmt, "MsIpcmAvGetPackedSampleFmt");
    LOAD_SYMBOL(ff_av_get_default_channel_layout, "MsIpcmAvGetDefaultChannelLayout");
    LOAD_SYMBOL(ff_av_free, "MsIpcmAvFree");
    LOAD_SYMBOL(ff_av_dict_free, "MsIpcmAvDictFree");
    LOAD_SYMBOL(ff_av_dict_set, "MsIpcmAvDictSet");
    LOAD_SYMBOL(ff_av_dict_get, "MsIpcmAvDictGet");
    LOAD_SYMBOL(ff_av_register_all, "MsIpcmAvRegisterAll");
    LOAD_SYMBOL(ff_swr_free, "MsIpcmSwrFree");
    LOAD_SYMBOL(ff_swr_alloc_set_opts, "MsIpcmSwrAllocSetOpts");
    LOAD_SYMBOL(ff_swr_init, "MsIpcmSwrInit");
    LOAD_SYMBOL(ff_swr_convert, "MsIpcmSwrConvert");
    LOAD_SYMBOL(ff_version_print, "MsIpcmFFmpegVersion");

    ff_version_print();
    DEBUG(AENC_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s\n", __func__);

    return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_ffmpegEncLibUnload(OMX_COMPONENTTYPE *openmaxStandComp)
{
    omx_audioenc_component_PrivateType *omx_audioenc_component_Private = openmaxStandComp->pComponentPrivate;

    if (omx_audioenc_component_Private->hFfmpeg != NULL)
    {
        if (dlclose(omx_audioenc_component_Private->hFfmpeg) != 0)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "could not unload ffmpeg lib: %s\n", dlerror());
            return OMX_ErrorUndefined;
        }
        omx_audioenc_component_Private->hFfmpeg = NULL;
    }

    return OMX_ErrorNone;
}

static void ff_av_freep(void *arg)
{
    void **ptr = arg;

    ff_av_free(*ptr);
    *ptr = NULL;
}

static OMX_ERRORTYPE FormatAencProcDevice(MS_PROC_DEV hProcDev)
{
    MS_PROC_DEV hInPort, hOutPort;

    hInPort = OMX_Procfs_CreateSubDevice(hProcDev, "iPort");
    if (!hInPort)
        return OMX_ErrorBadParameter;
    hOutPort = OMX_Procfs_CreateSubDevice(hProcDev, "oPort");
    if (!hOutPort)
        return OMX_ErrorBadParameter;

    OMX_Procfs_CreateAttribute(hProcDev, "Active", offsetof(OMX_CONFIG_PROCFS_AENC, bActive), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hProcDev, "Codec", offsetof(OMX_CONFIG_PROCFS_AENC, sRole), MS_PROC_ATTR_STRING);

    OMX_Procfs_CreateAttribute(hInPort, "BufferCount", offsetof(OMX_CONFIG_PROCFS_AENC, sSubDevPorts[0].nBufferCountActual), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hInPort, "MinBufferSize", offsetof(OMX_CONFIG_PROCFS_AENC, sSubDevPorts[0].nBufferSize), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hInPort, "BufferInQueue", offsetof(OMX_CONFIG_PROCFS_AENC, sSubDevPorts[0].nBufferQueue), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hInPort, "Channels", offsetof(OMX_CONFIG_PROCFS_AENC, sSubDevPorts[0].nChannels), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hInPort, "SamplingRate", offsetof(OMX_CONFIG_PROCFS_AENC, sSubDevPorts[0].nSamplingRate), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hInPort, "TimeStamp", offsetof(OMX_CONFIG_PROCFS_AENC, sSubDevPorts[0].nTimeStamp), MS_PROC_ATTR_ULLONG);

    OMX_Procfs_CreateAttribute(hOutPort, "BufferCount", offsetof(OMX_CONFIG_PROCFS_AENC, sSubDevPorts[1].nBufferCountActual), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hOutPort, "MinBufferSize", offsetof(OMX_CONFIG_PROCFS_AENC, sSubDevPorts[1].nBufferSize), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hOutPort, "BufferInQueue", offsetof(OMX_CONFIG_PROCFS_AENC, sSubDevPorts[1].nBufferQueue), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hOutPort, "Channels", offsetof(OMX_CONFIG_PROCFS_AENC, sSubDevPorts[1].nChannels), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hOutPort, "SamplingRate", offsetof(OMX_CONFIG_PROCFS_AENC, sSubDevPorts[1].nSamplingRate), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hOutPort, "TimeStamp", offsetof(OMX_CONFIG_PROCFS_AENC, sSubDevPorts[1].nTimeStamp), MS_PROC_ATTR_ULLONG);
    OMX_Procfs_CreateAttribute(hOutPort, "Param", offsetof(OMX_CONFIG_PROCFS_AENC, sSubDevPorts[1].sParam), MS_PROC_ATTR_STRING);

    return OMX_ErrorNone;
}

static void InitMmapedProcDeviceData(OMX_COMPONENTTYPE *openmaxStandComp, OMX_CONFIG_PROCFS_AENC *pData)
{
    omx_audioenc_component_PrivateType *omx_audioenc_component_Private = openmaxStandComp->pComponentPrivate;

    pData->bActive = OMX_TRUE;
    strcpy((char *)pData->sRole, "None");
    pData->sSubDevPorts[0].nBufferCountActual = 2;
    pData->sSubDevPorts[0].nBufferSize = omx_audioenc_component_Private->ports[0]->sPortParam.nBufferSize;
    pData->sSubDevPorts[0].nBufferQueue = 0;
    pData->sSubDevPorts[0].nChannels = 2;
    pData->sSubDevPorts[0].nSamplingRate = DEFAULT_RATE;
    pData->sSubDevPorts[0].nTimeStamp = 0;
    pData->sSubDevPorts[1].nBufferCountActual = 2;
    pData->sSubDevPorts[1].nBufferSize = omx_audioenc_component_Private->ports[1]->sPortParam.nBufferSize;
    pData->sSubDevPorts[1].nBufferQueue = 0;
    pData->sSubDevPorts[1].nChannels = 0;
    pData->sSubDevPorts[1].nSamplingRate = 0;
    pData->sSubDevPorts[1].nTimeStamp = 0;
    strcpy((char *)pData->sSubDevPorts[1].sParam, "None");
}

/** The Constructor
 */
OMX_ERRORTYPE omx_audioenc_component_Constructor(OMX_COMPONENTTYPE *openmaxStandComp, OMX_STRING cComponentName)
{
    OMX_ERRORTYPE err;
    omx_audioenc_component_PrivateType *omx_audioenc_component_Private;
    omx_base_audio_PortType *pInPort, *pOutPort;
    OMX_U32 i;

    DEBUG(AENC_MESSAGES | DEFAULT_MESSAGES, "%s\n", OMX_ACODEC_version);
    DEBUG(AENC_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    if (noaudioencInstance + 1 > MAX_COMPONENT_AUDIOENC)
        return OMX_ErrorInsufficientResources;

    if (!openmaxStandComp->pComponentPrivate)
    {
        DEBUG(AENC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s, allocating component\n", __func__);
        openmaxStandComp->pComponentPrivate = calloc(1, sizeof(omx_audioenc_component_PrivateType));
        if (openmaxStandComp->pComponentPrivate == NULL)
            return OMX_ErrorInsufficientResources;
    }
    else
    {
        DEBUG(AENC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s, Error Component Already Allocated\n", __func__);
    }

    omx_audioenc_component_Private = openmaxStandComp->pComponentPrivate;
    omx_audioenc_component_Private->ports = NULL;

    err = omx_base_filter_Constructor(openmaxStandComp, cComponentName);
    if (err != OMX_ErrorNone)
        return OMX_ErrorInsufficientResources;

    omx_audioenc_component_Private->sPortTypesParam[OMX_PortDomainAudio].nStartPortNumber = 0;
    omx_audioenc_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts = 2;
    omx_audioenc_component_Private->destructor = omx_audioenc_component_Destructor;
    omx_audioenc_component_Private->messageHandler = omx_audioenc_component_MessageHandler;
    openmaxStandComp->SetParameter = omx_audioenc_component_SetParameter;
    openmaxStandComp->GetParameter = omx_audioenc_component_GetParameter;
    openmaxStandComp->ComponentRoleEnum = omx_audioenc_component_ComponentRoleEnum;
    noaudioencInstance++;

    /** Allocate Ports and call port constructor. */
    if (omx_audioenc_component_Private->ports != NULL)
        return OMX_ErrorInvalidComponent;
    omx_audioenc_component_Private->ports = calloc(omx_audioenc_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts, sizeof(omx_base_PortType *));
    if (!omx_audioenc_component_Private->ports)
        return OMX_ErrorUndefined;
    for (i = 0; i < omx_audioenc_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts; i++)
    {
        omx_audioenc_component_Private->ports[i] = calloc(1, sizeof(omx_base_audio_PortType));
        if (!omx_audioenc_component_Private->ports[i])
            return OMX_ErrorUndefined;
    }
    base_audio_port_Constructor(openmaxStandComp, &omx_audioenc_component_Private->ports[0], 0, OMX_TRUE);
    base_audio_port_Constructor(openmaxStandComp, &omx_audioenc_component_Private->ports[1], 1, OMX_FALSE);

    pInPort = (omx_base_audio_PortType *)omx_audioenc_component_Private->ports[OMX_BASE_FILTER_INPUTPORT_INDEX];
    pOutPort = (omx_base_audio_PortType *)omx_audioenc_component_Private->ports[OMX_BASE_FILTER_OUTPUTPORT_INDEX];
    pInPort->sAudioParam.nIndex = OMX_IndexParamAudioPcm;
    pInPort->sAudioParam.eEncoding = OMX_AUDIO_CodingPCM;
    pInPort->sPortParam.format.audio.eEncoding = OMX_AUDIO_CodingPCM;
    pInPort->sPortParam.nBufferSize = PORT_BUFFER_SIZE;
    pOutPort->sPortParam.nBufferSize = PORT_BUFFER_SIZE;

    if (!strcmp(cComponentName, "OMX.mstar.audio_encoder.amr"))
    {
        omx_audioenc_component_Private->audio_coding_type = OMX_AUDIO_CodingAMR;
        pInPort->sPortParam.nBufferSize = 320;
        pOutPort->sPortParam.nBufferSize = 32;
    }
    else if (!strcmp(cComponentName, "OMX.mstar.audio_encoder.aac"))
    {
        omx_audioenc_component_Private->audio_coding_type = OMX_AUDIO_CodingAAC;
        pInPort->sPortParam.nBufferSize = 4096;
        pOutPort->sPortParam.nBufferSize = 1536;
    }
    else if (!strcmp(cComponentName, "OMX.mstar.audio_encoder.adpcm"))
    {
        omx_audioenc_component_Private->audio_coding_type = OMX_AUDIO_CodingADPCM;
    }
    else if (!strcmp(cComponentName, "OMX.mstar.audio_encoder.g726"))
    {
        omx_audioenc_component_Private->audio_coding_type = OMX_AUDIO_CodingG726;
        pInPort->sPortParam.nBufferSize = 320;
        pOutPort->sPortParam.nBufferSize = 160;
    }
    else if (!strcmp(cComponentName, "OMX.mstar.audio_encoder.g711"))
    {
        omx_audioenc_component_Private->audio_coding_type = OMX_AUDIO_CodingG711;
        pInPort->sPortParam.nBufferSize = 320;
        pOutPort->sPortParam.nBufferSize = 160;
    }
    else if (!strcmp(cComponentName, "OMX.mstar.audio_encoder.opus"))
    {
        omx_audioenc_component_Private->audio_coding_type = OMX_AUDIO_CodingOPUS;
        pInPort->sPortParam.nBufferSize = 1280;
        pOutPort->sPortParam.nBufferSize = 720;
    }
    else if (!strcmp(cComponentName, "OMX.mstar.audio_encoder"))
    {
        omx_audioenc_component_Private->audio_coding_type = OMX_AUDIO_CodingUnused;
    }
    else
    {
        return OMX_ErrorInvalidComponentName;
    }
    omx_audioenc_component_SetInternalParameters(openmaxStandComp);

    setHeader(&omx_audioenc_component_Private->pAudioPcmMode, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
    omx_audioenc_component_Private->pAudioPcmMode.nPortIndex = 0;
    omx_audioenc_component_Private->pAudioPcmMode.nChannels = 2;
    omx_audioenc_component_Private->pAudioPcmMode.eNumData = OMX_NumericalDataSigned;
    omx_audioenc_component_Private->pAudioPcmMode.eEndian = OMX_EndianLittle;
    omx_audioenc_component_Private->pAudioPcmMode.bInterleaved = OMX_TRUE;
    omx_audioenc_component_Private->pAudioPcmMode.nBitPerSample = 16;
    omx_audioenc_component_Private->pAudioPcmMode.nSamplingRate = DEFAULT_RATE;
    omx_audioenc_component_Private->pAudioPcmMode.ePCMMode = OMX_AUDIO_PCMModeLinear;
    omx_audioenc_component_Private->pAudioPcmMode.eChannelMapping[0] = OMX_AUDIO_ChannelLF;
    omx_audioenc_component_Private->pAudioPcmMode.eChannelMapping[1] = OMX_AUDIO_ChannelRF;

    omx_audioenc_component_Private->avCodec = NULL;
    omx_audioenc_component_Private->avCodecContext = NULL;
    omx_audioenc_component_Private->swrContext = NULL;
    omx_audioenc_component_Private->avcodecReady = OMX_FALSE;
    omx_audioenc_component_Private->bOneFrameMode = OMX_FALSE;
    omx_audioenc_component_Private->data = NULL;
    omx_audioenc_component_Private->BufferMgmtCallback = omx_audioenc_component_BufferMgmtCallback;
    omx_audioenc_component_Private->BufferMgmtFunction = omx_audioenc_component_BufferMgmtFunction;

    err = OMX_ffmpegEncLibLoad(openmaxStandComp);
    if (err != OMX_ErrorNone)
        return err;

    ff_avcodec_register_all();
    ff_av_register_all();

    switch (omx_audioenc_component_Private->audio_coding_type)
    {
    case OMX_AUDIO_CodingUnused:
        break;
    case OMX_AUDIO_CodingADPCM:
        if (ff_avcodec_find_encoder(AV_CODEC_ID_ADPCM_IMA_WAV) == NULL)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "Codec ID not found\n");
            return OMX_ErrorComponentNotFound;
        }
        break;
    case OMX_AUDIO_CodingG726:
        if (ff_avcodec_find_encoder(AV_CODEC_ID_ADPCM_G726) == NULL)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "Codec ID not found\n");
            return OMX_ErrorComponentNotFound;
        }
        break;
    case OMX_AUDIO_CodingG711:
        if (ff_avcodec_find_encoder(AV_CODEC_ID_PCM_ALAW) == NULL || ff_avcodec_find_encoder(AV_CODEC_ID_PCM_MULAW) == NULL)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "Codec ID not found\n");
            return OMX_ErrorComponentNotFound;
        }
        break;
    case OMX_AUDIO_CodingAMR:
        if (ff_avcodec_find_encoder(AV_CODEC_ID_AMR_NB) == NULL)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "Codec ID not found\n");
            return OMX_ErrorComponentNotFound;
        }
        break;
    case OMX_AUDIO_CodingAAC:
        if (ff_avcodec_find_encoder(AV_CODEC_ID_AAC) == NULL)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "Codec ID not found\n");
            return OMX_ErrorComponentNotFound;
        }
        break;
    case OMX_AUDIO_CodingOPUS:
        if (ff_avcodec_find_encoder(AV_CODEC_ID_OPUS) == NULL)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "Codec ID not found\n");
            return OMX_ErrorComponentNotFound;
        }
        break;
    default:
        return OMX_ErrorComponentNotFound;
    }

    omx_audioenc_component_Private->pProcfsDevData = OMX_Procfs_Init(openmaxStandComp, sizeof(OMX_CONFIG_PROCFS_AENC), FormatAencProcDevice);
    if (omx_audioenc_component_Private->pProcfsDevData)
        InitMmapedProcDeviceData(openmaxStandComp, omx_audioenc_component_Private->pProcfsDevData);

    return OMX_ErrorNone;
}

/** The destructor
 */
OMX_ERRORTYPE omx_audioenc_component_Destructor(OMX_COMPONENTTYPE *openmaxStandComp)
{
    omx_audioenc_component_PrivateType *omx_audioenc_component_Private = openmaxStandComp->pComponentPrivate;
    OMX_ERRORTYPE err;
    OMX_U32 i;

    DEBUG(AENC_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    if (omx_audioenc_component_Private->pProcfsDevData)
        OMX_Procfs_Deinit(openmaxStandComp, omx_audioenc_component_Private->pProcfsDevData);

    omx_base_filter_Destructor(openmaxStandComp);

    /* frees port/s */
    if (omx_audioenc_component_Private->ports)
    {
        for (i = 0; i < omx_audioenc_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts; i++)
        {
            if (omx_audioenc_component_Private->ports[i])
                omx_audioenc_component_Private->ports[i]->PortDestructor(omx_audioenc_component_Private->ports[i]);
        }
        free(omx_audioenc_component_Private->ports);
        omx_audioenc_component_Private->ports = NULL;
    }

    err = OMX_ffmpegEncLibUnload(openmaxStandComp);

    DEBUG(AENC_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s\n", __func__);
    noaudioencInstance--;

    return err;
}

/** It initializates the FFmpeg framework, and opens an FFmpeg audio encoder of type specified by IL client
 */
OMX_ERRORTYPE omx_audioenc_component_ffmpegLibInit(omx_audioenc_component_PrivateType *omx_audioenc_component_Private)
{
    OMX_CONFIG_PROCFS_AENC *pProcData = omx_audioenc_component_Private->pProcfsDevData;
    AVCodecContext *ctx;
    AVDictionary *avDict = NULL;
    enum AVCodecID target_codecID;
    float frame_duration;
    char arr[5];
    int ret;

    DEBUG(AENC_MESSAGES | DEB_LEV_FUNCTION_NAME, "FFMpeg Library/codec iniited\n");

    switch (omx_audioenc_component_Private->audio_coding_type)
    {
    case OMX_AUDIO_CodingAMR:
        if (omx_audioenc_component_Private->pAudioAmr.eAMRBandMode <= OMX_AUDIO_AMRBandModeNB7)
        {
            target_codecID = AV_CODEC_ID_AMR_NB;
            if (pProcData)
                strcpy((char *)pProcData->sRole, "AMRNB");
        }
        else if (omx_audioenc_component_Private->pAudioAmr.eAMRBandMode <= OMX_AUDIO_AMRBandModeWB8)
        {
            if (pProcData)
                strcpy((char *)pProcData->sRole, "AMRWB");
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "Codec ID not support\n");
            return OMX_ErrorComponentNotFound;
        }
        else
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "Codec ID not found\n");
            return OMX_ErrorBadParameter;
        }
        break;
    case OMX_AUDIO_CodingAAC:
        target_codecID = AV_CODEC_ID_AAC;
        if (pProcData)
            strcpy((char *)pProcData->sRole, "AAC");
        break;
    case OMX_AUDIO_CodingADPCM:
        target_codecID = AV_CODEC_ID_ADPCM_IMA_WAV;
        if (pProcData)
            strcpy((char *)pProcData->sRole, "ADPCM");
        break;
    case OMX_AUDIO_CodingG726:
        target_codecID = AV_CODEC_ID_ADPCM_G726;
        if (pProcData)
            strcpy((char *)pProcData->sRole, "G726");
        break;
    case OMX_AUDIO_CodingG711:
        if (omx_audioenc_component_Private->pAudioG711.ePCMMode == OMX_AUDIO_PCMModeALaw)
        {
            target_codecID = AV_CODEC_ID_PCM_ALAW;
            if (pProcData)
                strcpy((char *)pProcData->sRole, "G711A");
        }
        else if (omx_audioenc_component_Private->pAudioG711.ePCMMode == OMX_AUDIO_PCMModeMULaw)
        {
            target_codecID = AV_CODEC_ID_PCM_MULAW;
            if (pProcData)
                strcpy((char *)pProcData->sRole, "G711U");
        }
        else
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "Codec ID not found\n");
            return OMX_ErrorBadParameter;
        }
        break;
    case OMX_AUDIO_CodingOPUS:
        target_codecID = AV_CODEC_ID_OPUS;
        if (pProcData)
            strcpy((char *)pProcData->sRole, "OPUS");
        break;
    default:
        DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "Audio format not supported\nCodec not found\n");
        return OMX_ErrorComponentNotFound;
    }

    omx_audioenc_component_Private->avCodec = ff_avcodec_find_encoder(target_codecID);
    if (omx_audioenc_component_Private->avCodec == NULL)
    {
        DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "Codec %x Not found \n", target_codecID);
        return OMX_ErrorInsufficientResources;
    }
    omx_audioenc_component_Private->avCodecContext = ff_avcodec_alloc_context3(omx_audioenc_component_Private->avCodec);
    ctx = omx_audioenc_component_Private->avCodecContext;

    switch (omx_audioenc_component_Private->audio_coding_type)
    {
    case OMX_AUDIO_CodingAMR:
        ctx->channels = 1;
        ctx->sample_fmt = AV_SAMPLE_FMT_S16;
        ctx->bit_rate = omx_audioenc_component_Private->pAudioAmr.nBitRate;
        ctx->sample_rate = target_codecID == AV_CODEC_ID_AMR_NB ? 8000 : 16000;
        if (pProcData)
        {
            pProcData->sSubDevPorts[1].nChannels = ctx->channels;
            pProcData->sSubDevPorts[1].nSamplingRate = ctx->sample_rate;
            sprintf((char *)pProcData->sSubDevPorts[1].sParam, "mode:%d", omx_audioenc_component_Private->pAudioAmr.eAMRBandMode);
        }
        break;
    case OMX_AUDIO_CodingAAC:
        ctx->channels = omx_audioenc_component_Private->pAudioAac.nChannels;
        ctx->sample_rate = omx_audioenc_component_Private->pAudioAac.nSampleRate;
        ctx->sample_fmt = AV_SAMPLE_FMT_S16;
        if (omx_audioenc_component_Private->pAudioAac.eAACStreamFormat == OMX_AUDIO_AACStreamFormatRAW)
            ctx->flags |= CODEC_FLAG_GLOBAL_HEADER;
        else
            ctx->flags &= ~CODEC_FLAG_GLOBAL_HEADER;
        if (pProcData)
        {
            pProcData->sSubDevPorts[1].nChannels = omx_audioenc_component_Private->pAudioAac.nChannels;
            pProcData->sSubDevPorts[1].nSamplingRate = omx_audioenc_component_Private->pAudioAac.nSampleRate;
            sprintf((char *)pProcData->sSubDevPorts[1].sParam, "format:%s", omx_audioenc_component_Private->pAudioAac.eAACStreamFormat == OMX_AUDIO_AACStreamFormatRAW ? "raw" : "adts");
        }
        break;
    case OMX_AUDIO_CodingADPCM:
        ctx->channels = omx_audioenc_component_Private->pAudioAdpcm.nChannels;
        ctx->sample_rate = omx_audioenc_component_Private->pAudioAdpcm.nSampleRate;
        ctx->bits_per_coded_sample = omx_audioenc_component_Private->pAudioAdpcm.nBitsPerSample;
        ctx->sample_fmt = AV_SAMPLE_FMT_S16P;
        if (pProcData)
        {
            pProcData->sSubDevPorts[1].nChannels = omx_audioenc_component_Private->pAudioAdpcm.nChannels;
            pProcData->sSubDevPorts[1].nSamplingRate = omx_audioenc_component_Private->pAudioAdpcm.nSampleRate;
            strcpy((char *)pProcData->sSubDevPorts[1].sParam, "BlockAlign:1024, BitsPerSample:4");
        }
        break;
    case OMX_AUDIO_CodingG726:
        ctx->channels = omx_audioenc_component_Private->pAudioG726.nChannels;
        ctx->sample_rate = 8000;
        ctx->sample_fmt = AV_SAMPLE_FMT_S16;
        ctx->strict_std_compliance = FF_COMPLIANCE_STRICT;
        switch (omx_audioenc_component_Private->pAudioG726.eG726Mode)
        {
        case OMX_AUDIO_G726Mode24:
            ctx->bit_rate = 24000;
            break;
        case OMX_AUDIO_G726Mode32:
            ctx->bit_rate = 32000;
            break;
        case OMX_AUDIO_G726Mode40:
            ctx->bit_rate = 40000;
            break;
        default:
            ctx->bit_rate = 16000;
            break;
        }
        if (pProcData)
        {
            pProcData->sSubDevPorts[1].nChannels = ctx->channels;
            pProcData->sSubDevPorts[1].nSamplingRate = ctx->sample_rate;
            sprintf((char *)pProcData->sSubDevPorts[1].sParam, "mode:%d", omx_audioenc_component_Private->pAudioG726.eG726Mode);
        }
        break;
    case OMX_AUDIO_CodingG711:
        ctx->channels = omx_audioenc_component_Private->pAudioG711.nChannels;
        ctx->sample_rate = omx_audioenc_component_Private->pAudioG711.nSamplingRate;
        ctx->bit_rate = omx_audioenc_component_Private->pAudioG711.nChannels * omx_audioenc_component_Private->pAudioG711.nSamplingRate * omx_audioenc_component_Private->pAudioG711.nBitPerSample;
        ctx->sample_fmt = AV_SAMPLE_FMT_S16;
        if (pProcData)
        {
            pProcData->sSubDevPorts[1].nChannels = omx_audioenc_component_Private->pAudioG711.nChannels;
            pProcData->sSubDevPorts[1].nSamplingRate = omx_audioenc_component_Private->pAudioG711.nSamplingRate;
        }
        break;
    case OMX_AUDIO_CodingOPUS:
        switch (omx_audioenc_component_Private->pAudioOpus.eBandWidth)
        {
        case OMX_AUDIO_OPUSBandwidthNarrowBand:
            ctx->cutoff = 4000;
            break;
        case OMX_AUDIO_OPUSBandwidthMediumBand:
            ctx->cutoff = 6000;
            break;
        case OMX_AUDIO_OPUSBandwidthSuperWideBand:
            ctx->cutoff = 12000;
            break;
        case OMX_AUDIO_OPUSBandwidthFullBand:
            ctx->cutoff = 20000;
            break;
        default:
            ctx->cutoff = 8000;
            break;
        }
        ctx->channels = omx_audioenc_component_Private->pAudioOpus.nChannels;
        ctx->sample_rate = omx_audioenc_component_Private->pAudioOpus.nSampleRate;
        ctx->bit_rate = omx_audioenc_component_Private->pAudioOpus.nBitRate;
        ctx->compression_level = omx_audioenc_component_Private->pAudioOpus.nComplexity;
        ctx->sample_fmt = AV_SAMPLE_FMT_S16;

        switch (omx_audioenc_component_Private->pAudioOpus.eApplicationType)
        {
        case OMX_AUDIO_OPUSApplicationVoip:
            ret = ff_av_dict_set(&avDict, "application", "voip", 0);
            break;
        case OMX_AUDIO_OPUSApplicationRestrictedLowDelay:
            ret = ff_av_dict_set(&avDict, "application", "lowdelay", 0);
            break;
        default:
            ret = ff_av_dict_set(&avDict, "application", "audio", 0);
            break;
        }
        if (ret < 0)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "set application type failed\n");
        }

        switch (omx_audioenc_component_Private->pAudioOpus.eVbrType)
        {
        case OMX_AUDIO_OPUSVbrOff:
            ret = ff_av_dict_set(&avDict, "vbr", "off", 0);
            break;
        case OMX_AUDIO_OPUSVbrConstrained:
            ret = ff_av_dict_set(&avDict, "vbr", "constrained", 0);
            break;
        default:
            ret = ff_av_dict_set(&avDict, "vbr", "on", 0);
            break;
        }
        if (ret < 0)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "set VBR type failed\n");
        }

        switch (omx_audioenc_component_Private->pAudioOpus.eFrameDuration)
        {
        case OMX_AUDIO_OPUSFrameDur2_5_MS:
            ret = ff_av_dict_set(&avDict, "frame_duration", "2.5", 0);
            frame_duration = 2.5;
            break;
        case OMX_AUDIO_OPUSFrameDur5_MS:
            ret = ff_av_dict_set(&avDict, "frame_duration", "5", 0);
            frame_duration = 5;
            break;
        case OMX_AUDIO_OPUSFrameDur10_MS:
            ret = ff_av_dict_set(&avDict, "frame_duration", "10", 0);
            frame_duration = 10;
            break;
        case OMX_AUDIO_OPUSFrameDur40_MS:
            ret = ff_av_dict_set(&avDict, "frame_duration", "40", 0);
            frame_duration = 40;
            break;
        case OMX_AUDIO_OPUSFrameDur60_MS:
            ret = ff_av_dict_set(&avDict, "frame_duration", "60", 0);
            frame_duration = 60;
            break;
        default:
            ret = ff_av_dict_set(&avDict, "frame_duration", "20", 0);
            frame_duration = 20;
            break;
        }
        if (ret < 0)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "set frame duration failed\n");
        }

        sprintf(arr, "%d", (int)omx_audioenc_component_Private->pAudioOpus.nPacketLoss);
        ret = ff_av_dict_set(&avDict, "packet_loss", arr, 0);
        if (ret < 0)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "set packet loss failed\n");
        }

        if (pProcData)
        {
            ctx = omx_audioenc_component_Private->avCodecContext;
            pProcData->sSubDevPorts[1].nChannels = ctx->channels;
            pProcData->sSubDevPorts[1].nSamplingRate = ctx->sample_rate;
            sprintf((char *)pProcData->sSubDevPorts[1].sParam, "bitrate:%d, BW:%d, frame duration:%f, vbr:%d", ctx->bit_rate, ctx->cutoff, frame_duration, omx_audioenc_component_Private->pAudioOpus.eVbrType);
        }
        break;
    default:
        DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "Audio format other than not G711/ADPCM/AAC/G726/AMR/OPUS is supported\n");
        break;
    }

    DEBUG(AENC_MESSAGES | DEB_LEV_PARAMS, "In %s Coding Type=%x target id=%x\n", __func__, (int)omx_audioenc_component_Private->audio_coding_type, target_codecID);

    if (ff_avcodec_open2(omx_audioenc_component_Private->avCodecContext, omx_audioenc_component_Private->avCodec, &avDict) < 0)
    {
        DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "Could not open codec\n");
        return OMX_ErrorInsufficientResources;
    }
    if (avDict != NULL)
        ff_av_dict_free(&avDict);

    ctx = omx_audioenc_component_Private->avCodecContext;
    /* apply flags */
    ctx->workaround_bugs |= FF_BUG_AUTODETECT;
    if (ctx->frame_size == 0 || omx_audioenc_component_Private->audio_coding_type == OMX_AUDIO_CodingG726)
        ctx->frame_size = 80;

    omx_audioenc_component_Private->frame_length = ff_av_samples_get_buffer_size(NULL, ctx->channels, ctx->frame_size, ctx->sample_fmt, 1);
    omx_audioenc_component_Private->frame_interval = (int64_t)omx_audioenc_component_Private->avCodecContext->frame_size * 1000000 / omx_audioenc_component_Private->avCodecContext->sample_rate;

    if (ff_av_sample_fmt_is_planar(omx_audioenc_component_Private->avCodecContext->sample_fmt))
        omx_audioenc_component_Private->encInBuffer = malloc(omx_audioenc_component_Private->frame_length);

    return OMX_ErrorNone;
}

/** It Deinitializates the FFmpeg framework, and close the FFmpeg encoder
 */
void omx_audioenc_component_ffmpegLibDeInit(omx_audioenc_component_PrivateType *omx_audioenc_component_Private)
{
    DEBUG(AENC_MESSAGES | DEB_LEV_FUNCTION_NAME, "FFMpeg Library/codec deiniited\n");
    if (ff_av_sample_fmt_is_planar(omx_audioenc_component_Private->avCodecContext->sample_fmt))
        free(omx_audioenc_component_Private->encInBuffer);
    ff_avcodec_close(omx_audioenc_component_Private->avCodecContext);
    ff_av_free(omx_audioenc_component_Private->avCodecContext);
    if (omx_audioenc_component_Private->swrContext != NULL)
        ff_swr_free(&omx_audioenc_component_Private->swrContext);
}

/** Internal function to set decoder parameters on initialization
 */
void omx_audioenc_component_SetInternalParameters(OMX_COMPONENTTYPE *openmaxStandComp)
{
    omx_audioenc_component_PrivateType *omx_audioenc_component_Private = openmaxStandComp->pComponentPrivate;
    omx_base_audio_PortType *pPort = (omx_base_audio_PortType *)omx_audioenc_component_Private->ports[OMX_BASE_FILTER_OUTPUTPORT_INDEX];

    DEBUG(AENC_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    switch (omx_audioenc_component_Private->audio_coding_type)
    {
    case OMX_AUDIO_CodingAAC:
        strcpy(pPort->sPortParam.format.audio.cMIMEType, "audio/aac");
        pPort->sPortParam.format.audio.eEncoding = OMX_AUDIO_CodingAAC;
        pPort->sAudioParam.nIndex = OMX_IndexParamAudioAac;
        pPort->sAudioParam.eEncoding = OMX_AUDIO_CodingAAC;

        setHeader(&omx_audioenc_component_Private->pAudioAac, sizeof(OMX_AUDIO_PARAM_AACPROFILETYPE));
        omx_audioenc_component_Private->pAudioAac.nPortIndex = 1;
        omx_audioenc_component_Private->pAudioAac.nChannels = 2;
        omx_audioenc_component_Private->pAudioAac.nBitRate = 128000;
        omx_audioenc_component_Private->pAudioAac.nSampleRate = DEFAULT_RATE;
        omx_audioenc_component_Private->pAudioAac.nAudioBandWidth = 0;
        omx_audioenc_component_Private->pAudioAac.eChannelMode = OMX_AUDIO_ChannelModeStereo;
        omx_audioenc_component_Private->pAudioAac.nFrameLength = 0;
        omx_audioenc_component_Private->pAudioAac.eAACProfile = OMX_AUDIO_AACObjectLC;
        omx_audioenc_component_Private->pAudioAac.eAACStreamFormat = OMX_AUDIO_AACStreamFormatMP4ADTS;
        break;
    case OMX_AUDIO_CodingADPCM:
        strcpy(pPort->sPortParam.format.audio.cMIMEType, "audio/adpcm");
        pPort->sPortParam.format.audio.eEncoding = OMX_AUDIO_CodingADPCM;
        pPort->sAudioParam.nIndex = OMX_IndexParamAudioAdpcm;
        pPort->sAudioParam.eEncoding = OMX_AUDIO_CodingADPCM;

        setHeader(&omx_audioenc_component_Private->pAudioAdpcm, sizeof(OMX_AUDIO_PARAM_ADPCMTYPE));
        omx_audioenc_component_Private->pAudioAdpcm.nPortIndex = 1;
        omx_audioenc_component_Private->pAudioAdpcm.nChannels = 2;
        omx_audioenc_component_Private->pAudioAdpcm.nBitsPerSample = 4;
        omx_audioenc_component_Private->pAudioAdpcm.nSampleRate = DEFAULT_RATE;
        omx_audioenc_component_Private->pAudioAdpcm.nBlockAlign = 1024;
        break;
    case OMX_AUDIO_CodingG726:
        strcpy(pPort->sPortParam.format.audio.cMIMEType, "audio/g726");
        pPort->sPortParam.format.audio.eEncoding = OMX_AUDIO_CodingG726;
        pPort->sAudioParam.nIndex = OMX_IndexParamAudioG726;
        pPort->sAudioParam.eEncoding = OMX_AUDIO_CodingG726;

        setHeader(&omx_audioenc_component_Private->pAudioG726, sizeof(OMX_AUDIO_PARAM_G726TYPE));
        omx_audioenc_component_Private->pAudioG726.nPortIndex = 1;
        omx_audioenc_component_Private->pAudioG726.nChannels = 1;
        omx_audioenc_component_Private->pAudioG726.eG726Mode = OMX_AUDIO_G726Mode32;
        break;
    case OMX_AUDIO_CodingG711:
        strcpy(pPort->sPortParam.format.audio.cMIMEType, "audio/g711");
        pPort->sPortParam.format.audio.eEncoding = OMX_AUDIO_CodingG711;
        pPort->sAudioParam.nIndex = OMX_IndexParamAudioPcm;
        pPort->sAudioParam.eEncoding = OMX_AUDIO_CodingG711;

        setHeader(&omx_audioenc_component_Private->pAudioG711, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
        omx_audioenc_component_Private->pAudioG711.nPortIndex = 1;
        omx_audioenc_component_Private->pAudioG711.nChannels = 2;
        omx_audioenc_component_Private->pAudioG711.eNumData = OMX_NumericalDataSigned;
        omx_audioenc_component_Private->pAudioG711.eEndian = OMX_EndianLittle;
        omx_audioenc_component_Private->pAudioG711.bInterleaved = OMX_TRUE;
        omx_audioenc_component_Private->pAudioG711.nBitPerSample = 8;
        omx_audioenc_component_Private->pAudioG711.nSamplingRate = DEFAULT_RATE;
        omx_audioenc_component_Private->pAudioG711.ePCMMode = OMX_AUDIO_PCMModeALaw;
        omx_audioenc_component_Private->pAudioG711.eChannelMapping[0] = OMX_AUDIO_ChannelLF;
        omx_audioenc_component_Private->pAudioG711.eChannelMapping[1] = OMX_AUDIO_ChannelRF;
        break;
    case OMX_AUDIO_CodingAMR:
        strcpy(pPort->sPortParam.format.audio.cMIMEType, "audio/amr");
        pPort->sPortParam.format.audio.eEncoding = OMX_AUDIO_CodingAMR;
        pPort->sAudioParam.nIndex = OMX_IndexParamAudioAmr;
        pPort->sAudioParam.eEncoding = OMX_AUDIO_CodingAMR;

        setHeader(&omx_audioenc_component_Private->pAudioAmr, sizeof(OMX_AUDIO_PARAM_AMRTYPE));
        omx_audioenc_component_Private->pAudioAmr.nPortIndex = 1;
        omx_audioenc_component_Private->pAudioAmr.nChannels = 1;
        omx_audioenc_component_Private->pAudioAmr.nBitRate = 12200;
        omx_audioenc_component_Private->pAudioAmr.eAMRBandMode = OMX_AUDIO_AMRBandModeNB7;
        omx_audioenc_component_Private->pAudioAmr.eAMRDTXMode = OMX_AUDIO_AMRDTXModeOff;
        omx_audioenc_component_Private->pAudioAmr.eAMRFrameFormat = OMX_AUDIO_AMRFrameFormatConformance;
        break;
    case OMX_AUDIO_CodingOPUS:
        strcpy(pPort->sPortParam.format.audio.cMIMEType, "audio/opus");
        pPort->sPortParam.format.audio.eEncoding = OMX_AUDIO_CodingOPUS;
        pPort->sAudioParam.nIndex = OMX_IndexParamAudioOpus;
        pPort->sAudioParam.eEncoding = OMX_AUDIO_CodingOPUS;

        setHeader(&omx_audioenc_component_Private->pAudioOpus, sizeof(OMX_AUDIO_PARAM_OPUSTYPE));
        omx_audioenc_component_Private->pAudioOpus.nPortIndex = 1;
        omx_audioenc_component_Private->pAudioOpus.nChannels = 2;
        omx_audioenc_component_Private->pAudioOpus.nSampleRate = 16000;
        omx_audioenc_component_Private->pAudioOpus.nBitRate = 16000;
        omx_audioenc_component_Private->pAudioOpus.nComplexity = 10;
        omx_audioenc_component_Private->pAudioOpus.nPacketLoss = 0;
        omx_audioenc_component_Private->pAudioOpus.eFrameDuration = OMX_AUDIO_OPUSFrameDur20_MS;
        omx_audioenc_component_Private->pAudioOpus.eBandWidth = OMX_AUDIO_OPUSBandwidthWideBand;
        omx_audioenc_component_Private->pAudioOpus.eVbrType = OMX_AUDIO_OPUSVbrOff;
        omx_audioenc_component_Private->pAudioOpus.eApplicationType = OMX_AUDIO_OPUSApplicationVoip;
        break;
    }
}

/** The Initialization function of the audio encoder
 */
OMX_ERRORTYPE omx_audioenc_component_Init(OMX_COMPONENTTYPE *openmaxStandComp)
{
    omx_audioenc_component_PrivateType *omx_audioenc_component_Private = openmaxStandComp->pComponentPrivate;

    DEBUG(AENC_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    omx_audioenc_component_Private->internalOutputBuffer = calloc(1, OUTPUT_FRAME_SIZE);
    if (omx_audioenc_component_Private->internalOutputBuffer == NULL)
        return OMX_ErrorInsufficientResources;
    omx_audioenc_component_Private->isFirstBuffer = 1;
    omx_audioenc_component_Private->positionInOutBuf = 0;
    omx_audioenc_component_Private->isNewBuffer = 1;

    omx_audioenc_component_Private->temp_buffer = malloc(TEMP_BUFFER_SIZE);
    if (omx_audioenc_component_Private->temp_buffer == NULL)
        return OMX_ErrorInsufficientResources;
    omx_audioenc_component_Private->temp_buffer_filledlen = 0;

    omx_audioenc_component_Private->temp_outbuffer = malloc(OUTPUT_FRAME_SIZE);
    if (omx_audioenc_component_Private->temp_outbuffer == NULL)
        return OMX_ErrorInsufficientResources;
    omx_audioenc_component_Private->temp_outbuffer_offset = 0;
    omx_audioenc_component_Private->temp_outbuffer_filledlen = 0;

    omx_audioenc_component_Private->input_buffer = NULL;
    omx_audioenc_component_Private->input_buffer_filledlen = 0;
    omx_audioenc_component_Private->input_buffer_alloclen = 0;
    omx_audioenc_component_Private->frame_interval = 0;
    omx_audioenc_component_Private->nTimeBase = -1;

    return OMX_ErrorNone;
}

/** The Deinitialization function of the audio encoder
 */
OMX_ERRORTYPE omx_audioenc_component_Deinit(OMX_COMPONENTTYPE *openmaxStandComp)
{
    omx_audioenc_component_PrivateType *omx_audioenc_component_Private = openmaxStandComp->pComponentPrivate;

    DEBUG(AENC_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    if (omx_audioenc_component_Private->internalOutputBuffer)
    {
        free(omx_audioenc_component_Private->internalOutputBuffer);
        omx_audioenc_component_Private->internalOutputBuffer = NULL;
    }
    if (omx_audioenc_component_Private->temp_buffer)
    {
        free(omx_audioenc_component_Private->temp_buffer);
        omx_audioenc_component_Private->temp_buffer = NULL;
    }
    if (omx_audioenc_component_Private->temp_outbuffer)
    {
        free(omx_audioenc_component_Private->temp_outbuffer);
        omx_audioenc_component_Private->temp_outbuffer = NULL;
    }
    if (omx_audioenc_component_Private->input_buffer_alloclen)
    {
        free(omx_audioenc_component_Private->input_buffer);
        omx_audioenc_component_Private->input_buffer = NULL;
        omx_audioenc_component_Private->input_buffer_filledlen = 0;
        omx_audioenc_component_Private->input_buffer_alloclen = 0;
    }

    return OMX_ErrorNone;
}

/** Interleaved samples to one plane for each channel
 */
OMX_ERRORTYPE omx_planar_sample_cvt(OMX_U8 *inBuf, OMX_U8 *outBuf, int length, int align, int channel)
{
    int plane_size, samples, i, j, k;

    if (inBuf == NULL || outBuf == NULL || length <= 0 || align < 1 || align > 4 || channel <= 0)
        return OMX_ErrorBadParameter;

    plane_size = length / channel;
    samples = length / (align * channel);
    for (i = 0; i < samples; i++)
    {
        for (j = 0; j < channel; j++)
        {
            for (k = 0; k < align; k++)
                outBuf[i * align + j * plane_size + k] = inBuf[(i * channel + j) * align + k];
        }
    }

    return OMX_ErrorNone;
}

/** This function is used to process the input buffer and provide one output buffer
 */
void omx_audioenc_component_BufferMgmtCallback(OMX_COMPONENTTYPE *openmaxStandComp, OMX_BUFFERHEADERTYPE *pInputBuffer, OMX_BUFFERHEADERTYPE *pOutputBuffer)
{
    omx_audioenc_component_PrivateType *omx_audioenc_component_Private = openmaxStandComp->pComponentPrivate;
    OMX_CONFIG_PROCFS_AENC *pProcData = omx_audioenc_component_Private->pProcfsDevData;
    AVPacket pkt;
    AVFrame frame0;
    int got_packet, ret, nLen, cvtSize, nOutputFilled;

    memset(&frame0, 0, sizeof(frame0));

    if (pOutputBuffer->nOffset == 0)
    {
        pOutputBuffer->nFilledLen = 0;
        if (omx_audioenc_component_Private->nTimeBase != -1)
        {
            pOutputBuffer->nTimeStamp = omx_audioenc_component_Private->nTimeBase;
            if (pProcData)
                pProcData->sSubDevPorts[1].nTimeStamp = pOutputBuffer->nTimeStamp;
        }
    }

    if (omx_audioenc_component_Private->isFirstBuffer)
    {
        if (!omx_audioenc_component_Private->avcodecReady)
        {
            if (omx_audioenc_component_ffmpegLibInit(omx_audioenc_component_Private) != OMX_ErrorNone)
            {
                DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "In %s omx_audioenc_component_Private Failed\n", __func__);
                return;
            }
            omx_audioenc_component_Private->avcodecReady = OMX_TRUE;
        }

        if (omx_audioenc_component_Private->avCodecContext->sample_rate != omx_audioenc_component_Private->pAudioPcmMode.nSamplingRate ||
            omx_audioenc_component_Private->avCodecContext->channels != omx_audioenc_component_Private->pAudioPcmMode.nChannels ||
            ff_av_get_packed_sample_fmt(omx_audioenc_component_Private->avCodecContext->sample_fmt) != AV_SAMPLE_FMT_S16)
        {
            ff_swr_free(&omx_audioenc_component_Private->swrContext);
            omx_audioenc_component_Private->swrContext = ff_swr_alloc_set_opts(NULL, ff_av_get_default_channel_layout(omx_audioenc_component_Private->avCodecContext->channels), ff_av_get_packed_sample_fmt(omx_audioenc_component_Private->avCodecContext->sample_fmt), omx_audioenc_component_Private->avCodecContext->sample_rate,
                                                    ff_av_get_default_channel_layout(omx_audioenc_component_Private->pAudioPcmMode.nChannels), AV_SAMPLE_FMT_S16, omx_audioenc_component_Private->pAudioPcmMode.nSamplingRate, 0, NULL);
            if (!omx_audioenc_component_Private->swrContext || ff_swr_init(omx_audioenc_component_Private->swrContext) < 0)
            {
                DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "swr_init: Failed to initialize the resampling context");
                return;
            }
            if (omx_audioenc_component_Private->swrContext)
            {
                cvtSize = (omx_audioenc_component_Private->avCodecContext->channels * omx_audioenc_component_Private->avCodecContext->sample_rate /
                           (omx_audioenc_component_Private->pAudioPcmMode.nChannels * omx_audioenc_component_Private->pAudioPcmMode.nSamplingRate) + 1) * MAX_INPUT_SIZE;
                omx_audioenc_component_Private->input_buffer = malloc(cvtSize);
                omx_audioenc_component_Private->input_buffer_filledlen = 0;
                omx_audioenc_component_Private->input_buffer_alloclen = cvtSize;
            }
        }
        omx_audioenc_component_Private->isFirstBuffer = 0;
    }

    /* the frame the last output buffer had no room for */
    if (omx_audioenc_component_Private->temp_outbuffer_filledlen)
    {
        if (pOutputBuffer->nOffset + omx_audioenc_component_Private->temp_outbuffer_filledlen > pOutputBuffer->nAllocLen)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "Output buffer size should not be smaller than the output frame size!!!\n");
            return;
        }
        memcpy(pOutputBuffer->pBuffer + pOutputBuffer->nOffset, omx_audioenc_component_Private->temp_outbuffer + omx_audioenc_component_Private->temp_outbuffer_offset, omx_audioenc_component_Private->temp_outbuffer_filledlen);
        pOutputBuffer->nOffset += omx_audioenc_component_Private->temp_outbuffer_filledlen;
        omx_audioenc_component_Private->nTimeBase += omx_audioenc_component_Private->frame_interval;
        omx_audioenc_component_Private->temp_outbuffer_offset = 0;
        omx_audioenc_component_Private->temp_outbuffer_filledlen = 0;
        if (pOutputBuffer->nOffset == pOutputBuffer->nAllocLen)
        {
            pOutputBuffer->nFilledLen = pOutputBuffer->nOffset;
            pOutputBuffer->nOffset = 0;
            return;
        }
    }

    if (omx_audioenc_component_Private->isNewBuffer)
    {
        if (pProcData)
            pProcData->sSubDevPorts[0].nTimeStamp = pInputBuffer->nTimeStamp;

        if (omx_audioenc_component_Private->nTimeBase == -1)
        {
            omx_audioenc_component_Private->nTimeBase = pInputBuffer->nTimeStamp;
            if (pOutputBuffer->nOffset == 0)
            {
                pOutputBuffer->nTimeStamp = omx_audioenc_component_Private->nTimeBase;
                if (pProcData)
                    pProcData->sSubDevPorts[1].nTimeStamp = pOutputBuffer->nTimeStamp;
            }
        }
        else if (omx_audioenc_component_Private->nTimeBase + omx_audioenc_component_Private->frame_interval < pInputBuffer->nTimeStamp)
        {
            /* a gap in the input */
            if (omx_audioenc_component_Private->temp_buffer_filledlen != 0)
                omx_audioenc_component_Private->temp_buffer_filledlen = 0;
            omx_audioenc_component_Private->nTimeBase = pInputBuffer->nTimeStamp;
            if (pOutputBuffer->nOffset != 0)
            {
                pOutputBuffer->nFilledLen = pOutputBuffer->nOffset;
                pOutputBuffer->nOffset = 0;
                return;
            }
            pOutputBuffer->nTimeStamp = omx_audioenc_component_Private->nTimeBase;
            if (pProcData)
                pProcData->sSubDevPorts[1].nTimeStamp = pOutputBuffer->nTimeStamp;
        }
    }

    ff_avcodec_get_frame_defaults(&frame0);
    ff_av_init_packet(&pkt);
    pkt.data = omx_audioenc_component_Private->internalOutputBuffer;
    pkt.size = OUTPUT_FRAME_SIZE;
    frame0.nb_samples = omx_audioenc_component_Private->avCodecContext->frame_size;
    frame0.format = omx_audioenc_component_Private->avCodecContext->sample_fmt;
    frame0.channel_layout = omx_audioenc_component_Private->avCodecContext->channel_layout;

    if (omx_audioenc_component_Private->swrContext)
    {
        if (omx_audioenc_component_Private->input_buffer_filledlen == 0)
        {
            ret = ff_swr_convert(omx_audioenc_component_Private->swrContext, &omx_audioenc_component_Private->input_buffer, omx_audioenc_component_Private->input_buffer_alloclen / (omx_audioenc_component_Private->avCodecContext->channels * 2),
                                 (const uint8_t **)&pInputBuffer->pBuffer, pInputBuffer->nFilledLen / (omx_audioenc_component_Private->pAudioPcmMode.nChannels * 2));
            if (ret < 0)
            {
                DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "swr_convert resampling failed!!!\n");
            }
            else
            {
                omx_audioenc_component_Private->input_buffer_filledlen = ret * omx_audioenc_component_Private->avCodecContext->channels * ff_av_get_bytes_per_sample(omx_audioenc_component_Private->avCodecContext->sample_fmt);
                pInputBuffer->nFilledLen = 0;
            }
        }
    }
    else
    {
        omx_audioenc_component_Private->input_buffer = pInputBuffer->pBuffer;
        omx_audioenc_component_Private->input_buffer_filledlen = pInputBuffer->nFilledLen;
    }

    /* not enough for a frame: keep it */
    if (omx_audioenc_component_Private->input_buffer_filledlen > 0 && omx_audioenc_component_Private->temp_buffer_filledlen + omx_audioenc_component_Private->input_buffer_filledlen < omx_audioenc_component_Private->frame_length)
    {
        DEBUG(AENC_MESSAGES | DEB_LEV_FULL_SEQ, "In %s Copying to Temp buffer frame_length=%d,pInputBuffer->nFilledLen=%d\n", __func__, (int)omx_audioenc_component_Private->frame_length, (int)omx_audioenc_component_Private->input_buffer_filledlen);
        memcpy(omx_audioenc_component_Private->temp_buffer + omx_audioenc_component_Private->temp_buffer_filledlen, omx_audioenc_component_Private->input_buffer, omx_audioenc_component_Private->input_buffer_filledlen);
        omx_audioenc_component_Private->temp_buffer_filledlen += omx_audioenc_component_Private->input_buffer_filledlen;
        omx_audioenc_component_Private->input_buffer_filledlen = 0;
        pInputBuffer->nFilledLen = 0;
        omx_audioenc_component_Private->isNewBuffer = 1;
        return;
    }

    if (omx_audioenc_component_Private->temp_buffer_filledlen > 0 && omx_audioenc_component_Private->isNewBuffer)
    {
        /* complete the frame begun with the last buffer */
        nLen = omx_audioenc_component_Private->frame_length - omx_audioenc_component_Private->temp_buffer_filledlen;
        DEBUG(AENC_MESSAGES | DEB_LEV_FULL_SEQ, "In %s copying residue buffer %d\n", __func__, nLen);
        memcpy(omx_audioenc_component_Private->temp_buffer + omx_audioenc_component_Private->temp_buffer_filledlen, omx_audioenc_component_Private->input_buffer, nLen);
        omx_audioenc_component_Private->isNewBuffer = 0;
        omx_audioenc_component_Private->temp_buffer_filledlen = 0;
        omx_audioenc_component_Private->data = omx_audioenc_component_Private->input_buffer + nLen;
        omx_audioenc_component_Private->input_buffer_filledlen -= nLen;

        DEBUG(AENC_MESSAGES | DEB_LEV_FULL_SEQ, "In %s Using Temp buffer frame_length=%d,pInputBuffer->nFilledLen=%d temp_buffer_filledlen=%d\n", __func__,
              (int)omx_audioenc_component_Private->frame_length, (int)pInputBuffer->nFilledLen, (int)omx_audioenc_component_Private->temp_buffer_filledlen);

        if (ff_av_sample_fmt_is_planar(omx_audioenc_component_Private->avCodecContext->sample_fmt))
            omx_planar_sample_cvt(omx_audioenc_component_Private->temp_buffer, omx_audioenc_component_Private->encInBuffer, omx_audioenc_component_Private->frame_length, ff_av_get_bytes_per_sample(omx_audioenc_component_Private->avCodecContext->sample_fmt), omx_audioenc_component_Private->avCodecContext->channels);
        else
            omx_audioenc_component_Private->encInBuffer = omx_audioenc_component_Private->temp_buffer;

        ret = ff_avcodec_fill_audio_frame(&frame0, omx_audioenc_component_Private->avCodecContext->channels, omx_audioenc_component_Private->avCodecContext->sample_fmt, omx_audioenc_component_Private->encInBuffer, omx_audioenc_component_Private->frame_length, 1);
        if (ret < 0)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "Could not setup audio frame0\n");
            return;
        }

        omx_audioenc_component_Private->avCodecContext->frame_number++;
        ret = ff_avcodec_encode_audio2(omx_audioenc_component_Private->avCodecContext, &pkt, &frame0, &got_packet);
        if (ret < 0)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "----> A general error or simply frame not encoded?\n");
        }
        if (ret == 0 && got_packet && omx_audioenc_component_Private->avCodecContext->coded_frame)
        {
            omx_audioenc_component_Private->avCodecContext->coded_frame->pts = pkt.pts;
            omx_audioenc_component_Private->avCodecContext->coded_frame->key_frame = !!(pkt.flags & AV_PKT_FLAG_KEY);
        }
        if (frame0.extended_data != frame0.data)
            ff_av_freep(&frame0.extended_data);

        DEBUG(AENC_MESSAGES | DEB_LEV_FULL_SEQ, "In %s Consumed frame_length=%d,pInputBuffer->nFilledLen=%d nLen=%d\n", __func__, (int)omx_audioenc_component_Private->frame_length, (int)pInputBuffer->nFilledLen, nLen);

        if (ret == 0)
        {
            if (pOutputBuffer->nOffset + pkt.size > pOutputBuffer->nAllocLen)
            {
                omx_audioenc_component_Private->temp_outbuffer_filledlen = pkt.size;
                memcpy(omx_audioenc_component_Private->temp_outbuffer, omx_audioenc_component_Private->internalOutputBuffer, pkt.size);
                pOutputBuffer->nFilledLen = pOutputBuffer->nOffset;
                pOutputBuffer->nOffset = 0;
            }
            else
            {
                memcpy(pOutputBuffer->pBuffer + pOutputBuffer->nOffset, omx_audioenc_component_Private->internalOutputBuffer, pkt.size);
                pOutputBuffer->nOffset += pkt.size;
                omx_audioenc_component_Private->nTimeBase += omx_audioenc_component_Private->frame_interval;
                if (omx_audioenc_component_Private->bOneFrameMode || pOutputBuffer->nOffset == pOutputBuffer->nAllocLen)
                {
                    pOutputBuffer->nFilledLen = pOutputBuffer->nOffset;
                    pOutputBuffer->nOffset = 0;
                }
            }
        }

        if (omx_audioenc_component_Private->input_buffer_filledlen > 0 && omx_audioenc_component_Private->input_buffer_filledlen < omx_audioenc_component_Private->frame_length)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_FULL_SEQ, "In %s Copying to Temp buffer frame_length=%d,pInputBuffer->nFilledLen=%d\n", __func__, (int)omx_audioenc_component_Private->frame_length, (int)omx_audioenc_component_Private->input_buffer_filledlen);
            memcpy(omx_audioenc_component_Private->temp_buffer, omx_audioenc_component_Private->data, omx_audioenc_component_Private->input_buffer_filledlen);
            omx_audioenc_component_Private->temp_buffer_filledlen = omx_audioenc_component_Private->input_buffer_filledlen;
            omx_audioenc_component_Private->input_buffer_filledlen = 0;
            omx_audioenc_component_Private->isNewBuffer = 1;
        }
    }
    else
    {
        if (omx_audioenc_component_Private->temp_buffer_filledlen <= 0 && omx_audioenc_component_Private->isNewBuffer)
        {
            omx_audioenc_component_Private->isNewBuffer = 0;
            omx_audioenc_component_Private->data = omx_audioenc_component_Private->input_buffer;
            if (omx_audioenc_component_Private->data == NULL)
            {
                DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "NULL Buffer!!!!\n");
            }
        }

        DEBUG(AENC_MESSAGES | DEB_LEV_FULL_SEQ, "In %s frame_length=%d,pInputBuffer->nFilledLen=%d temp_buffer_filledlen=%d\n", __func__,
              (int)omx_audioenc_component_Private->frame_length, (int)pInputBuffer->nFilledLen, (int)omx_audioenc_component_Private->temp_buffer_filledlen);

        do
        {
            nOutputFilled = 0;
            omx_audioenc_component_Private->avCodecContext->frame_number++;

            if (ff_av_sample_fmt_is_planar(omx_audioenc_component_Private->avCodecContext->sample_fmt))
                omx_planar_sample_cvt(omx_audioenc_component_Private->data, omx_audioenc_component_Private->encInBuffer, omx_audioenc_component_Private->frame_length, ff_av_get_bytes_per_sample(omx_audioenc_component_Private->avCodecContext->sample_fmt), omx_audioenc_component_Private->avCodecContext->channels);
            else
                omx_audioenc_component_Private->encInBuffer = omx_audioenc_component_Private->data;

            ret = ff_avcodec_fill_audio_frame(&frame0, omx_audioenc_component_Private->avCodecContext->channels, omx_audioenc_component_Private->avCodecContext->sample_fmt, omx_audioenc_component_Private->encInBuffer, omx_audioenc_component_Private->frame_length, 1);
            if (ret < 0)
            {
                DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "Could not setup audio frame1 %d\n", ret);
                return;
            }

            ret = ff_avcodec_encode_audio2(omx_audioenc_component_Private->avCodecContext, &pkt, &frame0, &got_packet);
            if (ret < 0)
            {
                DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "----> A general error or simply frame not encoded?\n");
            }

            omx_audioenc_component_Private->input_buffer_filledlen -= omx_audioenc_component_Private->frame_length;
            if (ret == 0 && got_packet)
            {
                if (pOutputBuffer->nOffset + pkt.size > pOutputBuffer->nAllocLen)
                {
                    omx_audioenc_component_Private->temp_outbuffer_filledlen = pkt.size;
                    memcpy(omx_audioenc_component_Private->temp_outbuffer, omx_audioenc_component_Private->internalOutputBuffer, pkt.size);
                    pOutputBuffer->nFilledLen = pOutputBuffer->nOffset;
                    pOutputBuffer->nOffset = 0;
                    nOutputFilled = 1;
                }
                else
                {
                    memcpy(pOutputBuffer->pBuffer + pOutputBuffer->nOffset, omx_audioenc_component_Private->internalOutputBuffer, pkt.size);
                    pOutputBuffer->nOffset += pkt.size;
                    omx_audioenc_component_Private->nTimeBase += omx_audioenc_component_Private->frame_interval;
                    if (omx_audioenc_component_Private->bOneFrameMode || pOutputBuffer->nOffset == pOutputBuffer->nAllocLen)
                    {
                        pOutputBuffer->nFilledLen = pOutputBuffer->nOffset;
                        pOutputBuffer->nOffset = 0;
                        nOutputFilled = 1;
                    }
                    else
                    {
                        pkt.data = omx_audioenc_component_Private->internalOutputBuffer;
                        pkt.size = OUTPUT_FRAME_SIZE;
                    }
                }
            }

            if (omx_audioenc_component_Private->input_buffer_filledlen < omx_audioenc_component_Private->frame_length)
                nOutputFilled = 1;
            if (omx_audioenc_component_Private->input_buffer_filledlen != 0)
                omx_audioenc_component_Private->data += omx_audioenc_component_Private->frame_length;
        } while (!nOutputFilled);

        if (omx_audioenc_component_Private->input_buffer_filledlen > 0 && omx_audioenc_component_Private->input_buffer_filledlen < omx_audioenc_component_Private->frame_length)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_FULL_SEQ, "In %s Copying to Temp buffer frame_length=%d,pInputBuffer->nFilledLen=%d\n", __func__, (int)omx_audioenc_component_Private->frame_length, (int)omx_audioenc_component_Private->input_buffer_filledlen);
            memcpy(omx_audioenc_component_Private->temp_buffer, omx_audioenc_component_Private->data, omx_audioenc_component_Private->input_buffer_filledlen);
            omx_audioenc_component_Private->temp_buffer_filledlen = omx_audioenc_component_Private->input_buffer_filledlen;
            omx_audioenc_component_Private->input_buffer_filledlen = 0;
            omx_audioenc_component_Private->isNewBuffer = 1;
        }
        else if (omx_audioenc_component_Private->input_buffer_filledlen == 0)
        {
            omx_audioenc_component_Private->isNewBuffer = 1;
        }

        if (frame0.extended_data != frame0.data)
            ff_av_freep(&frame0.extended_data);
    }

    if (!omx_audioenc_component_Private->swrContext)
        pInputBuffer->nFilledLen = omx_audioenc_component_Private->input_buffer_filledlen;
}

/** this function sets the parameter values regarding audio format & index
 */
OMX_ERRORTYPE omx_audioenc_component_SetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure)
{
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_audioenc_component_PrivateType *omx_audioenc_component_Private = openmaxStandComp->pComponentPrivate;
    OMX_CONFIG_PROCFS_AENC *pProcData;
    OMX_PARAM_PORTDEFINITIONTYPE *pPortDef;
    OMX_AUDIO_PARAM_PORTFORMATTYPE *pAudioPortFormat;
    OMX_AUDIO_PARAM_PCMMODETYPE *pAudioPcmMode;
    OMX_AUDIO_PARAM_AACPROFILETYPE *pAudioAac;
    OMX_AUDIO_PARAM_ADPCMTYPE *pAudioAdpcm;
    OMX_AUDIO_PARAM_G726TYPE *pAudioG726;
    OMX_AUDIO_PARAM_AMRTYPE *pAudioAmr;
    OMX_AUDIO_PARAM_OPUSTYPE *pAudioOpus;
    OMX_PARAM_COMPONENTROLETYPE *pComponentRole;
    omx_base_audio_PortType *port;
    OMX_ERRORTYPE err;
    OMX_U32 portIndex, i;

    if (ComponentParameterStructure == NULL)
        return OMX_ErrorBadParameter;

    DEBUG(AENC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "   Setting parameter %i\n", nParamIndex);

    switch (nParamIndex)
    {
    case OMX_IndexParamPortDefinition:
        pPortDef = ComponentParameterStructure;
        portIndex = pPortDef->nPortIndex;
        if (portIndex > 1)
            return OMX_ErrorBadPortIndex;
        port = (omx_base_audio_PortType *)omx_audioenc_component_Private->ports[portIndex];
        err = omx_base_component_SetParameter(hComponent, nParamIndex, ComponentParameterStructure);
        if (err != OMX_ErrorNone)
            return err;
        if (portIndex == 1)
            port->sPortParam.nBufferSize = pPortDef->nBufferSize;
        pProcData = omx_audioenc_component_Private->pProcfsDevData;
        if (pProcData)
        {
            pProcData->sSubDevPorts[portIndex].nBufferCountActual = pPortDef->nBufferCountActual;
            pProcData->sSubDevPorts[portIndex].nBufferSize = pPortDef->nBufferSize;
        }
        break;
    case OMX_IndexParamAudioPortFormat:
        pAudioPortFormat = ComponentParameterStructure;
        portIndex = pAudioPortFormat->nPortIndex;
        /* Check Structure Header and verify component state */
        err = omx_base_component_ParameterSanityCheck(hComponent, portIndex, pAudioPortFormat, sizeof(OMX_AUDIO_PARAM_PORTFORMATTYPE));
        if (err != OMX_ErrorNone)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, err);
            return err;
        }
        if (portIndex > 1)
            return OMX_ErrorBadPortIndex;
        port = (omx_base_audio_PortType *)omx_audioenc_component_Private->ports[portIndex];
        memcpy(&port->sAudioParam, pAudioPortFormat, sizeof(OMX_AUDIO_PARAM_PORTFORMATTYPE));
        break;
    case OMX_IndexParamAudioPcm:
        pAudioPcmMode = ComponentParameterStructure;
        portIndex = pAudioPcmMode->nPortIndex;
        err = omx_base_component_ParameterSanityCheck(hComponent, portIndex, pAudioPcmMode, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
        if (err != OMX_ErrorNone)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, err);
            return err;
        }
        if (pAudioPcmMode->eEndian != OMX_EndianLittle || pAudioPcmMode->bInterleaved != OMX_TRUE)
        {
            return OMX_ErrorBadParameter;
        }
        if (pAudioPcmMode->nChannels != 1 && pAudioPcmMode->nChannels != 2)
        {
            return OMX_ErrorBadParameter;
        }
        if (portIndex == 0)
        {
            if (pAudioPcmMode->ePCMMode != OMX_AUDIO_PCMModeLinear)
            {
                return OMX_ErrorBadParameter;
            }
            if (pAudioPcmMode->nBitPerSample != 16)
                return OMX_ErrorBadParameter;
            memcpy(&omx_audioenc_component_Private->pAudioPcmMode, pAudioPcmMode, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
            pProcData = omx_audioenc_component_Private->pProcfsDevData;
            if (pProcData)
            {
                pProcData->sSubDevPorts[portIndex].nChannels = pAudioPcmMode->nChannels;
                pProcData->sSubDevPorts[portIndex].nSamplingRate = pAudioPcmMode->nSamplingRate;
            }
        }
        else if (portIndex == 1)
        {
            if (pAudioPcmMode->ePCMMode != OMX_AUDIO_PCMModeALaw && pAudioPcmMode->ePCMMode != OMX_AUDIO_PCMModeMULaw)
            {
                return OMX_ErrorBadParameter;
            }
            if (pAudioPcmMode->nBitPerSample != 8)
                return OMX_ErrorBadParameter;
            memcpy(&omx_audioenc_component_Private->pAudioG711, pAudioPcmMode, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
        }
        else
        {
            return OMX_ErrorBadPortIndex;
        }
        break;
    case OMX_IndexParamAudioAmr:
        pAudioAmr = ComponentParameterStructure;
        portIndex = pAudioAmr->nPortIndex;
        err = omx_base_component_ParameterSanityCheck(hComponent, portIndex, pAudioAmr, sizeof(OMX_AUDIO_PARAM_AMRTYPE));
        if (err != OMX_ErrorNone)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, err);
            return err;
        }
        if (pAudioAmr->nPortIndex != 1)
            return OMX_ErrorBadPortIndex;
        if (pAudioAmr->nChannels != 1)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "AMR-NB/WB Support only Mono\n");
            return OMX_ErrorBadParameter;
        }
        if (pAudioAmr->eAMRBandMode > OMX_AUDIO_AMRBandModeNB7 ||
            (pAudioAmr->eAMRDTXMode != OMX_AUDIO_AMRDTXModeOff && pAudioAmr->eAMRFrameFormat != OMX_AUDIO_AMRFrameFormatConformance))
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "only Support AMR-NB\n");
            return OMX_ErrorBadParameter;
        }
        switch (pAudioAmr->eAMRBandMode)
        {
        case OMX_AUDIO_AMRBandModeNB0:
            pAudioAmr->nBitRate = 4750;
            break;
        case OMX_AUDIO_AMRBandModeNB1:
            pAudioAmr->nBitRate = 5150;
            break;
        case OMX_AUDIO_AMRBandModeNB2:
            pAudioAmr->nBitRate = 5900;
            break;
        case OMX_AUDIO_AMRBandModeNB3:
            pAudioAmr->nBitRate = 6700;
            break;
        case OMX_AUDIO_AMRBandModeNB4:
            pAudioAmr->nBitRate = 7400;
            break;
        case OMX_AUDIO_AMRBandModeNB5:
            pAudioAmr->nBitRate = 7950;
            break;
        case OMX_AUDIO_AMRBandModeNB6:
            pAudioAmr->nBitRate = 10200;
            break;
        case OMX_AUDIO_AMRBandModeNB7:
            pAudioAmr->nBitRate = 12200;
            break;
        default:
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "In %s AMR Band Mode %x Not Supported\n", __func__, pAudioAmr->eAMRBandMode);
            return OMX_ErrorBadParameter;
        }
        memcpy(&omx_audioenc_component_Private->pAudioAmr, pAudioAmr, sizeof(OMX_AUDIO_PARAM_AMRTYPE));
        break;
    case OMX_IndexParamAudioAac:
        pAudioAac = ComponentParameterStructure;
        portIndex = pAudioAac->nPortIndex;
        err = omx_base_component_ParameterSanityCheck(hComponent, portIndex, pAudioAac, sizeof(OMX_AUDIO_PARAM_AACPROFILETYPE));
        if (err != OMX_ErrorNone)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, err);
            return err;
        }
        if (pAudioAac->nChannels != 1 && pAudioAac->nChannels != 2)
            return OMX_ErrorBadParameter;
        if (pAudioAac->eAACStreamFormat != OMX_AUDIO_AACStreamFormatRAW && pAudioAac->eAACStreamFormat != OMX_AUDIO_AACStreamFormatMP4ADTS)
            return OMX_ErrorBadParameter;
        if (pAudioAac->eAACProfile != OMX_AUDIO_AACObjectLC)
            return OMX_ErrorBadParameter;
        for (i = 0; i < sizeof(AacSampleRate) / sizeof(AacSampleRate[0]); i++)
        {
            if (AacSampleRate[i] == pAudioAac->nSampleRate)
                break;
        }
        if (i == sizeof(AacSampleRate) / sizeof(AacSampleRate[0]))
            return OMX_ErrorBadParameter;
        if (portIndex != 1)
            return OMX_ErrorBadPortIndex;
        memcpy(&omx_audioenc_component_Private->pAudioAac, pAudioAac, sizeof(OMX_AUDIO_PARAM_AACPROFILETYPE));
        break;
    case OMX_IndexParamAudioAdpcm:
        pAudioAdpcm = ComponentParameterStructure;
        portIndex = pAudioAdpcm->nPortIndex;
        err = omx_base_component_ParameterSanityCheck(hComponent, portIndex, pAudioAdpcm, sizeof(OMX_AUDIO_PARAM_ADPCMTYPE));
        if (err != OMX_ErrorNone)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, err);
            return err;
        }
        if (pAudioAdpcm->nBitsPerSample != 4 || pAudioAdpcm->nBlockAlign != 1024)
            return OMX_ErrorBadParameter;
        if (pAudioAdpcm->nChannels != 1 && pAudioAdpcm->nChannels != 2)
            return OMX_ErrorBadParameter;
        if (portIndex != 1)
            return OMX_ErrorBadPortIndex;
        memcpy(&omx_audioenc_component_Private->pAudioAdpcm, pAudioAdpcm, sizeof(OMX_AUDIO_PARAM_ADPCMTYPE));
        break;
    case OMX_IndexParamAudioG726:
        pAudioG726 = ComponentParameterStructure;
        portIndex = pAudioG726->nPortIndex;
        err = omx_base_component_ParameterSanityCheck(hComponent, portIndex, pAudioG726, sizeof(OMX_AUDIO_PARAM_G726TYPE));
        if (err != OMX_ErrorNone)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, err);
            return err;
        }
        if (pAudioG726->nChannels != 1)
            return OMX_ErrorBadParameter;
        if (portIndex != 1)
            return OMX_ErrorBadPortIndex;
        memcpy(&omx_audioenc_component_Private->pAudioG726, pAudioG726, sizeof(OMX_AUDIO_PARAM_G726TYPE));
        break;
    case OMX_IndexParamAudioOpus:
        pAudioOpus = ComponentParameterStructure;
        portIndex = pAudioOpus->nPortIndex;
        err = omx_base_component_ParameterSanityCheck(hComponent, portIndex, pAudioOpus, sizeof(OMX_AUDIO_PARAM_OPUSTYPE));
        if (err != OMX_ErrorNone)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, err);
            return err;
        }
        if (pAudioOpus->nChannels != 1 && pAudioOpus->nChannels != 2)
            return OMX_ErrorBadParameter;
        if (pAudioOpus->nSampleRate != 8000 && pAudioOpus->nSampleRate != 12000 && pAudioOpus->nSampleRate != 16000 &&
            pAudioOpus->nSampleRate != 24000 && pAudioOpus->nSampleRate != 48000)
            return OMX_ErrorBadParameter;
        if (pAudioOpus->nComplexity > 10 || pAudioOpus->nPacketLoss > 100)
            return OMX_ErrorBadParameter;
        if (pAudioOpus->eFrameDuration > OMX_AUDIO_OPUSFrameDur60_MS || pAudioOpus->eBandWidth > OMX_AUDIO_OPUSBandwidthFullBand ||
            pAudioOpus->eVbrType > OMX_AUDIO_OPUSVbrConstrained || pAudioOpus->eApplicationType > OMX_AUDIO_OPUSApplicationRestrictedLowDelay)
            return OMX_ErrorBadParameter;
        /* the bandwidth follows from the sampling rate */
        switch (pAudioOpus->nSampleRate)
        {
        case 8000:
            pAudioOpus->eBandWidth = OMX_AUDIO_OPUSBandwidthNarrowBand;
            break;
        case 12000:
            pAudioOpus->eBandWidth = OMX_AUDIO_OPUSBandwidthMediumBand;
            break;
        case 16000:
            pAudioOpus->eBandWidth = OMX_AUDIO_OPUSBandwidthWideBand;
            break;
        case 24000:
            pAudioOpus->eBandWidth = OMX_AUDIO_OPUSBandwidthSuperWideBand;
            break;
        case 48000:
            pAudioOpus->eBandWidth = OMX_AUDIO_OPUSBandwidthFullBand;
            break;
        }
        if (portIndex != 1)
            return OMX_ErrorBadPortIndex;
        memcpy(&omx_audioenc_component_Private->pAudioOpus, pAudioOpus, sizeof(OMX_AUDIO_PARAM_OPUSTYPE));
        break;
    case OMX_IndexParamStandardComponentRole:
        pComponentRole = ComponentParameterStructure;
        if (omx_audioenc_component_Private->state != OMX_StateLoaded && omx_audioenc_component_Private->state != OMX_StateWaitForResources)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "In %s Incorrect State=%x lineno=%d\n", __func__, omx_audioenc_component_Private->state, __LINE__);
            return OMX_ErrorIncorrectStateOperation;
        }
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_PARAM_COMPONENTROLETYPE));
        if (err != OMX_ErrorNone)
            return err;

        if (!strcmp((char *)pComponentRole->cRole, "audio_encoder.adpcm"))
        {
            if (ff_avcodec_find_encoder(AV_CODEC_ID_ADPCM_IMA_WAV) == NULL)
            {
                DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "Codec ID not found\n");
                return OMX_ErrorComponentNotFound;
            }
            omx_audioenc_component_Private->audio_coding_type = OMX_AUDIO_CodingADPCM;
        }
        else if (!strcmp((char *)pComponentRole->cRole, "audio_encoder.g726"))
        {
            if (ff_avcodec_find_encoder(AV_CODEC_ID_ADPCM_G726) == NULL)
            {
                DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "Codec ID not found\n");
                return OMX_ErrorComponentNotFound;
            }
            omx_audioenc_component_Private->audio_coding_type = OMX_AUDIO_CodingG726;
        }
        else if (!strcmp((char *)pComponentRole->cRole, "audio_encoder.g711"))
        {
            if (ff_avcodec_find_encoder(AV_CODEC_ID_PCM_ALAW) == NULL || ff_avcodec_find_encoder(AV_CODEC_ID_PCM_MULAW) == NULL)
            {
                DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "Codec ID not found\n");
                return OMX_ErrorComponentNotFound;
            }
            omx_audioenc_component_Private->audio_coding_type = OMX_AUDIO_CodingG711;
        }
        else if (!strcmp((char *)pComponentRole->cRole, "audio_encoder.amr"))
        {
            if (ff_avcodec_find_encoder(AV_CODEC_ID_AMR_NB) == NULL)
            {
                DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "Codec ID not found\n");
                return OMX_ErrorComponentNotFound;
            }
            omx_audioenc_component_Private->audio_coding_type = OMX_AUDIO_CodingAMR;
        }
        else if (!strcmp((char *)pComponentRole->cRole, "audio_encoder.aac"))
        {
            if (ff_avcodec_find_encoder(AV_CODEC_ID_AAC) == NULL)
            {
                DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "Codec ID not found\n");
                return OMX_ErrorComponentNotFound;
            }
            omx_audioenc_component_Private->audio_coding_type = OMX_AUDIO_CodingAAC;
        }
        else if (!strcmp((char *)pComponentRole->cRole, "audio_encoder.opus"))
        {
            if (ff_avcodec_find_encoder(AV_CODEC_ID_OPUS) == NULL)
            {
                DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "Codec ID not found\n");
                return OMX_ErrorComponentNotFound;
            }
            omx_audioenc_component_Private->audio_coding_type = OMX_AUDIO_CodingOPUS;
        }
        else
        {
            return OMX_ErrorBadParameter;
        }
        omx_audioenc_component_SetInternalParameters(openmaxStandComp);
        break;
    case OMX_IndexParamAudioOneFrmaeMode:
        if (omx_audioenc_component_Private->state != OMX_StateLoaded && omx_audioenc_component_Private->state != OMX_StateWaitForResources &&
            ((PORT_IS_ENABLED(omx_audioenc_component_Private->ports[0]) && !omx_audioenc_component_Private->ports[0]->bIsTransientToEnabled) ||
             (PORT_IS_ENABLED(omx_audioenc_component_Private->ports[1]) && !omx_audioenc_component_Private->ports[1]->bIsTransientToEnabled)))
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "In %s Incorrect State=%x lineno=%d\n", __func__, omx_audioenc_component_Private->state, __LINE__);
            return OMX_ErrorIncorrectStateOperation;
        }
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_AUDIO_PARAM_ONEFRAMEMODETYPE));
        if (err != OMX_ErrorNone)
            return err;
        omx_audioenc_component_Private->bOneFrameMode = ((OMX_AUDIO_PARAM_ONEFRAMEMODETYPE *)ComponentParameterStructure)->bOneFrameMode;
        break;
    default: /* Call the base component function */
        return omx_base_component_SetParameter(hComponent, nParamIndex, ComponentParameterStructure);
    }

    return OMX_ErrorNone;
}

/** this function gets the parameters regarding audio formats and index
 */
OMX_ERRORTYPE omx_audioenc_component_GetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure)
{
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_audioenc_component_PrivateType *omx_audioenc_component_Private = openmaxStandComp->pComponentPrivate;
    OMX_AUDIO_PARAM_PORTFORMATTYPE *pAudioPortFormat;
    OMX_AUDIO_PARAM_PCMMODETYPE *pAudioPcmMode;
    OMX_PARAM_COMPONENTROLETYPE *pComponentRole;
    omx_base_audio_PortType *port;
    OMX_ERRORTYPE err;

    if (ComponentParameterStructure == NULL)
        return OMX_ErrorBadParameter;

    DEBUG(AENC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "   Getting parameter %i\n", nParamIndex);

    /* Check which structure we are being fed and fill its header */
    switch (nParamIndex)
    {
    case OMX_IndexParamAudioInit:
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_PORT_PARAM_TYPE));
        if (err != OMX_ErrorNone)
            break;
        memcpy(ComponentParameterStructure, &omx_audioenc_component_Private->sPortTypesParam[OMX_PortDomainAudio], sizeof(OMX_PORT_PARAM_TYPE));
        break;
    case OMX_IndexParamAudioPortFormat:
        pAudioPortFormat = ComponentParameterStructure;
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_AUDIO_PARAM_PORTFORMATTYPE));
        if (err != OMX_ErrorNone)
            break;
        if (pAudioPortFormat->nPortIndex > 1)
        {
            err = OMX_ErrorBadPortIndex;
            break;
        }
        port = (omx_base_audio_PortType *)omx_audioenc_component_Private->ports[pAudioPortFormat->nPortIndex];
        memcpy(pAudioPortFormat, &port->sAudioParam, sizeof(OMX_AUDIO_PARAM_PORTFORMATTYPE));
        break;
    case OMX_IndexParamAudioPcm:
        pAudioPcmMode = ComponentParameterStructure;
        if (pAudioPcmMode->nPortIndex > 1)
        {
            err = OMX_ErrorBadPortIndex;
            break;
        }
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
        if (err != OMX_ErrorNone)
            break;
        if (pAudioPcmMode->nPortIndex == 0)
            memcpy(pAudioPcmMode, &omx_audioenc_component_Private->pAudioPcmMode, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
        else
            memcpy(pAudioPcmMode, &omx_audioenc_component_Private->pAudioG711, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
        break;
    case OMX_IndexParamAudioAac:
        if (((OMX_AUDIO_PARAM_AACPROFILETYPE *)ComponentParameterStructure)->nPortIndex != 1)
        {
            err = OMX_ErrorBadPortIndex;
            break;
        }
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_AUDIO_PARAM_AACPROFILETYPE));
        if (err != OMX_ErrorNone)
            break;
        memcpy(ComponentParameterStructure, &omx_audioenc_component_Private->pAudioAac, sizeof(OMX_AUDIO_PARAM_AACPROFILETYPE));
        break;
    case OMX_IndexParamAudioAdpcm:
        if (((OMX_AUDIO_PARAM_ADPCMTYPE *)ComponentParameterStructure)->nPortIndex != 1)
        {
            err = OMX_ErrorBadPortIndex;
            break;
        }
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_AUDIO_PARAM_ADPCMTYPE));
        if (err != OMX_ErrorNone)
            break;
        memcpy(ComponentParameterStructure, &omx_audioenc_component_Private->pAudioAdpcm, sizeof(OMX_AUDIO_PARAM_ADPCMTYPE));
        break;
    case OMX_IndexParamAudioG726:
        if (((OMX_AUDIO_PARAM_G726TYPE *)ComponentParameterStructure)->nPortIndex != 1)
        {
            err = OMX_ErrorBadPortIndex;
            break;
        }
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_AUDIO_PARAM_G726TYPE));
        if (err != OMX_ErrorNone)
            break;
        memcpy(ComponentParameterStructure, &omx_audioenc_component_Private->pAudioG726, sizeof(OMX_AUDIO_PARAM_G726TYPE));
        break;
    case OMX_IndexParamAudioAmr:
        if (((OMX_AUDIO_PARAM_AMRTYPE *)ComponentParameterStructure)->nPortIndex != 1)
        {
            err = OMX_ErrorBadPortIndex;
            break;
        }
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_AUDIO_PARAM_AMRTYPE));
        if (err != OMX_ErrorNone)
            break;
        memcpy(ComponentParameterStructure, &omx_audioenc_component_Private->pAudioAmr, sizeof(OMX_AUDIO_PARAM_AMRTYPE));
        break;
    case OMX_IndexParamAudioOpus:
        if (((OMX_AUDIO_PARAM_OPUSTYPE *)ComponentParameterStructure)->nPortIndex != 1)
        {
            err = OMX_ErrorBadPortIndex;
            break;
        }
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_AUDIO_PARAM_OPUSTYPE));
        if (err != OMX_ErrorNone)
            break;
        memcpy(ComponentParameterStructure, &omx_audioenc_component_Private->pAudioOpus, sizeof(OMX_AUDIO_PARAM_OPUSTYPE));
        break;
    case OMX_IndexParamStandardComponentRole:
        pComponentRole = ComponentParameterStructure;
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_PARAM_COMPONENTROLETYPE));
        if (err != OMX_ErrorNone)
            break;
        switch (omx_audioenc_component_Private->audio_coding_type)
        {
        case OMX_AUDIO_CodingADPCM:
            strcpy((char *)pComponentRole->cRole, "audio_encoder.adpcm");
            break;
        case OMX_AUDIO_CodingG726:
            strcpy((char *)pComponentRole->cRole, "audio_encoder.g726");
            break;
        case OMX_AUDIO_CodingG711:
            strcpy((char *)pComponentRole->cRole, "audio_encoder.g711");
            break;
        case OMX_AUDIO_CodingAAC:
            strcpy((char *)pComponentRole->cRole, "audio_encoder.aac");
            break;
        case OMX_AUDIO_CodingAMR:
            strcpy((char *)pComponentRole->cRole, "audio_encoder.amr");
            break;
        case OMX_AUDIO_CodingOPUS:
            strcpy((char *)pComponentRole->cRole, "audio_encoder.opus");
            break;
        default:
            strcpy((char *)pComponentRole->cRole, "");
            break;
        }
        break;
    case OMX_IndexParamAudioOneFrmaeMode:
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_AUDIO_PARAM_ONEFRAMEMODETYPE));
        if (err != OMX_ErrorNone)
            break;
        ((OMX_AUDIO_PARAM_ONEFRAMEMODETYPE *)ComponentParameterStructure)->bOneFrameMode = omx_audioenc_component_Private->bOneFrameMode;
        break;
    default: /* Call the base component function */
        err = omx_base_component_GetParameter(hComponent, nParamIndex, ComponentParameterStructure);
        break;
    }

    return err;
}

/** message handling of audio encoder component
 */
OMX_ERRORTYPE omx_audioenc_component_MessageHandler(OMX_COMPONENTTYPE *openmaxStandComp, internalRequestMessageType *message)
{
    omx_audioenc_component_PrivateType *omx_audioenc_component_Private = openmaxStandComp->pComponentPrivate;
    OMX_STATETYPE eCurrentState = omx_audioenc_component_Private->state;
    OMX_BOOL bInEnabled = PORT_IS_ENABLED(omx_audioenc_component_Private->ports[0]);
    OMX_BOOL bOutEnabled = PORT_IS_ENABLED(omx_audioenc_component_Private->ports[1]);
    OMX_BOOL bInit = OMX_FALSE;
    OMX_ERRORTYPE err;

    DEBUG(AENC_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    if (message->messageType == OMX_CommandStateSet)
    {
        if (message->messageParam == OMX_StateIdle && omx_audioenc_component_Private->state == OMX_StateLoaded)
        {
            /* component starts to run when both ports are there */
            bInit = bInEnabled && bOutEnabled;
        }
        else if (message->messageParam == OMX_StateLoaded && omx_audioenc_component_Private->state == OMX_StateIdle && (bInEnabled || bOutEnabled))
        {
            err = omx_audioenc_component_Deinit(openmaxStandComp);
            if (err != OMX_ErrorNone)
            {
                DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "In %s Audio Encoder Deinit Failed Error=%x\n", __func__, err);
                return err;
            }
        }
    }
    else if (message->messageType == OMX_CommandPortEnable)
    {
        if (message->messageParam == -1)
            bInit = !(bInEnabled && bOutEnabled);
        else if (message->messageParam == 0)
            bInit = !bInEnabled && bOutEnabled;
        else if (message->messageParam == 1)
            bInit = bInEnabled && !bOutEnabled;
    }

    if (bInit)
    {
        err = omx_audioenc_component_Init(openmaxStandComp);
        if (err != OMX_ErrorNone)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "In %s Audio Encoder Init Failed Error=%x\n", __func__, err);
            return err;
        }
        if (!omx_audioenc_component_Private->avcodecReady)
        {
            err = omx_audioenc_component_ffmpegLibInit(omx_audioenc_component_Private);
            if (err != OMX_ErrorNone)
            {
                DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "In %s omx_audioenc_component_Private Failed\n", __func__);
                return err;
            }
            omx_audioenc_component_Private->avcodecReady = OMX_TRUE;
        }
    }

    /** Execute the base message handling */
    err = omx_base_component_MessageHandler(openmaxStandComp, message);

    if (message->messageType == OMX_CommandStateSet)
    {
        if (message->messageParam == OMX_StateIdle && eCurrentState == OMX_StateExecuting && omx_audioenc_component_Private->avcodecReady)
        {
            omx_audioenc_component_ffmpegLibDeInit(omx_audioenc_component_Private);
            omx_audioenc_component_Private->avcodecReady = OMX_FALSE;
        }
    }
    else if (message->messageType == OMX_CommandPortDisable)
    {
        if (omx_audioenc_component_Private->avcodecReady && bInEnabled && (message->messageParam == 0 || message->messageParam == -1))
        {
            omx_audioenc_component_ffmpegLibDeInit(omx_audioenc_component_Private);
            omx_audioenc_component_Private->avcodecReady = OMX_FALSE;
        }
        if (bInEnabled && bOutEnabled)
        {
            err = omx_audioenc_component_Deinit(openmaxStandComp);
            if (err != OMX_ErrorNone)
            {
                DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "In %s Audio Encoder Deinit Failed Error=%x\n", __func__, err);
            }
        }
    }

    return err;
}

OMX_ERRORTYPE omx_audioenc_component_ComponentRoleEnum(OMX_HANDLETYPE hComponent, OMX_U8 *cRole, OMX_U32 nIndex)
{
    DEBUG(AENC_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    switch (nIndex)
    {
    case 0:
        strcpy((char *)cRole, "audio_encoder.adpcm");
        break;
    case 1:
        strcpy((char *)cRole, "audio_encoder.g726");
        break;
    case 2:
        strcpy((char *)cRole, "audio_encoder.g711");
        break;
    case 3:
        strcpy((char *)cRole, "audio_encoder.aac");
        break;
    case 4:
        strcpy((char *)cRole, "audio_encoder.amr");
        break;
    case 5:
        strcpy((char *)cRole, "audio_encoder.opus");
        break;
    default:
        return OMX_ErrorUnsupportedIndex;
    }

    return OMX_ErrorNone;
}

void *omx_audioenc_component_BufferMgmtFunction(void *param)
{
    OMX_COMPONENTTYPE *openmaxStandComp = param;
    omx_audioenc_component_PrivateType *omx_audioenc_component_Private = openmaxStandComp->pComponentPrivate;
    omx_base_PortType *pInPort = omx_audioenc_component_Private->ports[OMX_BASE_FILTER_INPUTPORT_INDEX];
    omx_base_PortType *pOutPort = omx_audioenc_component_Private->ports[OMX_BASE_FILTER_OUTPUTPORT_INDEX];
    tsem_t *pInputSem = pInPort->pBufferSem;
    tsem_t *pOutputSem = pOutPort->pBufferSem;
    queue_t *pInputQueue = pInPort->pBufferQueue;
    queue_t *pOutputQueue = pOutPort->pBufferQueue;
    OMX_BUFFERHEADERTYPE *pOutputBuffer = NULL;
    OMX_BUFFERHEADERTYPE *pInputBuffer = NULL;
    OMX_BOOL isInputBufferNeeded = OMX_TRUE, isOutputBufferNeeded = OMX_TRUE;
    int inBufExchanged = 0, outBufExchanged = 0;

    omx_audioenc_component_Private->bellagioThreads->nThreadBufferMngtID = (long int)syscall(__NR_gettid);
    DEBUG(AENC_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s of component %p\n", __func__, openmaxStandComp);
    DEBUG(AENC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s the thread ID is %i\n", __func__, (int)omx_audioenc_component_Private->bellagioThreads->nThreadBufferMngtID);

    /* checks if the component is in a state able to receive buffers */
    while (omx_audioenc_component_Private->state == OMX_StateIdle || omx_audioenc_component_Private->state == OMX_StateExecuting || omx_audioenc_component_Private->state == OMX_StatePause ||
           omx_audioenc_component_Private->transientState == OMX_TransStateLoadedToIdle)
    {
        /* Wait till the ports are being flushed */
        pthread_mutex_lock(&omx_audioenc_component_Private->flush_mutex);
        while (PORT_IS_BEING_FLUSHED(pInPort) || PORT_IS_BEING_FLUSHED(pOutPort))
        {
            pthread_mutex_unlock(&omx_audioenc_component_Private->flush_mutex);

            DEBUG(AENC_MESSAGES | DEB_LEV_FULL_SEQ, "In %s 1 signaling flush all cond iE=%d,iF=%d,oE=%d,oF=%d iSemVal=%d,oSemval=%d\n",
                  __func__, inBufExchanged, isInputBufferNeeded, outBufExchanged, isOutputBufferNeeded, pInputSem->semval, pOutputSem->semval);

            if (isOutputBufferNeeded == OMX_FALSE && PORT_IS_BEING_FLUSHED(pOutPort))
            {
                if (pOutputBuffer->nOffset != 0)
                {
                    pOutputBuffer->nFilledLen = pOutputBuffer->nOffset;
                    pOutputBuffer->nOffset = 0;
                }
                pOutPort->ReturnBufferFunction(pOutPort, pOutputBuffer);
                outBufExchanged--;
                pOutputBuffer = NULL;
                isOutputBufferNeeded = OMX_TRUE;
                DEBUG(AENC_MESSAGES | DEB_LEV_FULL_SEQ, "Ports are flushing,so returning output buffer\n");
            }

            if (isInputBufferNeeded == OMX_FALSE && PORT_IS_BEING_FLUSHED(pInPort))
            {
                pInPort->ReturnBufferFunction(pInPort, pInputBuffer);
                inBufExchanged--;
                pInputBuffer = NULL;
                isInputBufferNeeded = OMX_TRUE;
                DEBUG(AENC_MESSAGES | DEB_LEV_FULL_SEQ, "Ports are flushing,so returning input buffer\n");
            }

            DEBUG(AENC_MESSAGES | DEB_LEV_FULL_SEQ, "In %s 2 signaling flush all cond iE=%d,iF=%d,oE=%d,oF=%d iSemVal=%d,oSemval=%d\n",
                  __func__, inBufExchanged, isInputBufferNeeded, outBufExchanged, isOutputBufferNeeded, pInputSem->semval, pOutputSem->semval);

            tsem_up(omx_audioenc_component_Private->flush_all_condition);
            tsem_down(omx_audioenc_component_Private->flush_condition);
            pthread_mutex_lock(&omx_audioenc_component_Private->flush_mutex);
        }
        pthread_mutex_unlock(&omx_audioenc_component_Private->flush_mutex);

        if (omx_audioenc_component_Private->pProcfsDevData)
        {
            omx_audioenc_component_Private->pProcfsDevData->sSubDevPorts[0].nBufferQueue = pInputSem->semval;
            omx_audioenc_component_Private->pProcfsDevData->sSubDevPorts[1].nBufferQueue = pOutputSem->semval;
        }

        /* No buffer to process. So wait here */
        if ((isInputBufferNeeded == OMX_TRUE && pInputSem->semval == 0) &&
            (omx_audioenc_component_Private->state != OMX_StateLoaded && omx_audioenc_component_Private->state != OMX_StateInvalid))
        {
            /* Signalled from EmptyThisBuffer or FillThisBuffer or some thing else */
            DEBUG(AENC_MESSAGES | DEB_LEV_FULL_SEQ, "In %s Waiting for next input buffer\n", __func__);
            tsem_down(omx_audioenc_component_Private->bMgmtSem);
        }
        if (omx_audioenc_component_Private->state == OMX_StateLoaded || omx_audioenc_component_Private->state == OMX_StateInvalid)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s Buffer Management Thread is exiting\n", __func__);
            break;
        }
        if ((isOutputBufferNeeded == OMX_TRUE && pOutputSem->semval == 0) &&
            (omx_audioenc_component_Private->state != OMX_StateLoaded && omx_audioenc_component_Private->state != OMX_StateInvalid) &&
            !(PORT_IS_BEING_FLUSHED(pInPort) || PORT_IS_BEING_FLUSHED(pOutPort)))
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_FULL_SEQ, "In %s Waiting for next output buffer\n", __func__);
            tsem_down(omx_audioenc_component_Private->bMgmtSem);
        }
        if (omx_audioenc_component_Private->state == OMX_StateLoaded || omx_audioenc_component_Private->state == OMX_StateInvalid)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s Buffer Management Thread is exiting\n", __func__);
            break;
        }

        if (pInputSem->semval > 0 && isInputBufferNeeded == OMX_TRUE)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_FULL_SEQ, "Waiting for input buffer semval=%d in %s\n", pInputSem->semval, __func__);
            tsem_down(pInputSem);
            if (pInputQueue->nelem > 0)
            {
                inBufExchanged++;
                isInputBufferNeeded = OMX_FALSE;
                pInputBuffer = dequeue(pInputQueue);
                if (pInputBuffer == NULL)
                {
                    DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "Had NULL input buffer!!\n");
                    break;
                }
                DEBUG(AENC_MESSAGES | DEB_LEV_FULL_SEQ, "In TimeStamp %lld, buf size %ld\n", pInputBuffer->nTimeStamp, pInputBuffer->nFilledLen);
            }
        }
        /* When we have input buffer to process then get one output buffer */
        if (pOutputSem->semval > 0 && isOutputBufferNeeded == OMX_TRUE)
        {
            tsem_down(pOutputSem);
            if (pOutputQueue->nelem > 0)
            {
                outBufExchanged++;
                isOutputBufferNeeded = OMX_FALSE;
                pOutputBuffer = dequeue(pOutputQueue);
                if (pOutputBuffer == NULL)
                {
                    DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "Had NULL output buffer!! op is=%d,iq=%d\n", pOutputSem->semval, pOutputQueue->nelem);
                    break;
                }
            }
        }

        if (isInputBufferNeeded == OMX_FALSE)
        {
            if (pInputBuffer->hMarkTargetComponent != NULL)
            {
                if ((OMX_COMPONENTTYPE *)pInputBuffer->hMarkTargetComponent == openmaxStandComp)
                {
                    /* Clear the mark and generate an event */
                    omx_audioenc_component_Private->callbacks->EventHandler(openmaxStandComp, omx_audioenc_component_Private->callbackData, OMX_EventMark, 1, 0, pInputBuffer->pMarkData);
                }
                else
                {
                    /* If this is not the target component then pass the mark */
                    omx_audioenc_component_Private->pMark.hMarkTargetComponent = pInputBuffer->hMarkTargetComponent;
                    omx_audioenc_component_Private->pMark.pMarkData = pInputBuffer->pMarkData;
                }
                pInputBuffer->hMarkTargetComponent = NULL;
            }
        }

        if (isInputBufferNeeded == OMX_FALSE && isOutputBufferNeeded == OMX_FALSE)
        {
            if (omx_audioenc_component_Private->pMark.hMarkTargetComponent != NULL)
            {
                pOutputBuffer->hMarkTargetComponent = omx_audioenc_component_Private->pMark.hMarkTargetComponent;
                pOutputBuffer->pMarkData = omx_audioenc_component_Private->pMark.pMarkData;
                omx_audioenc_component_Private->pMark.hMarkTargetComponent = NULL;
                omx_audioenc_component_Private->pMark.pMarkData = NULL;
            }

            if ((pInputBuffer->nFlags & OMX_BUFFERFLAG_STARTTIME) == OMX_BUFFERFLAG_STARTTIME)
            {
                DEBUG(AENC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "Detected  START TIME flag in the input buffer filled len=%d\n", (int)pInputBuffer->nFilledLen);
                pOutputBuffer->nFlags = pInputBuffer->nFlags;
                pInputBuffer->nFlags = 0;
            }

            if (omx_audioenc_component_Private->state == OMX_StateExecuting)
            {
                if (omx_audioenc_component_Private->BufferMgmtCallback && pInputBuffer->nFilledLen > 0)
                {
                    omx_audioenc_component_Private->BufferMgmtCallback(openmaxStandComp, pInputBuffer, pOutputBuffer);
                }
                else
                {
                    /* It no buffer management call back the explicitly consume input buffer */
                    pInputBuffer->nFilledLen = 0;
                }
            }
            else if (!(PORT_IS_BEING_FLUSHED(pInPort) || PORT_IS_BEING_FLUSHED(pOutPort)))
            {
                DEBUG(AENC_MESSAGES | DEB_LEV_ERR, "In %s Received Buffer in non-Executing State(%x)\n", __func__, (int)omx_audioenc_component_Private->state);
            }
            else
            {
                pInputBuffer->nFilledLen = 0;
            }

            if ((pInputBuffer->nFlags & OMX_BUFFERFLAG_EOS) == OMX_BUFFERFLAG_EOS && pInputBuffer->nFilledLen == 0)
            {
                DEBUG(AENC_MESSAGES | DEB_LEV_FULL_SEQ, "Detected EOS flags in input buffer filled len=%d\n", (int)pInputBuffer->nFilledLen);
                pOutputBuffer->nFlags = pInputBuffer->nFlags;
                pInputBuffer->nFlags = 0;
                omx_audioenc_component_Private->callbacks->EventHandler(openmaxStandComp, omx_audioenc_component_Private->callbackData, OMX_EventBufferFlag, 1, pOutputBuffer->nFlags, NULL);
                omx_audioenc_component_Private->bIsEOSReached = OMX_TRUE;
            }
            if (omx_audioenc_component_Private->state == OMX_StatePause && !(PORT_IS_BEING_FLUSHED(pInPort) || PORT_IS_BEING_FLUSHED(pOutPort)))
            {
                /* Waiting at paused state */
                tsem_wait(omx_audioenc_component_Private->bStateSem);
            }

            /* If EOS and Input buffer Filled Len Zero then Return output buffer immediately */
            if (pOutputBuffer->nFilledLen != 0 || (pOutputBuffer->nFlags & OMX_BUFFERFLAG_EOS) == OMX_BUFFERFLAG_EOS ||
                omx_audioenc_component_Private->bIsEOSReached == OMX_TRUE)
            {
                if (pOutputBuffer->nOffset != 0)
                {
                    pOutputBuffer->nFilledLen = pOutputBuffer->nOffset;
                    pOutputBuffer->nOffset = 0;
                }
                DEBUG(AENC_MESSAGES | DEB_LEV_FULL_SEQ, "Out TimeStamp %lld\n", pOutputBuffer->nTimeStamp);
                DEBUG(AENC_MESSAGES | DEB_LEV_FULL_SEQ, "In %s return output buffer\n", __func__);
                pOutPort->ReturnBufferFunction(pOutPort, pOutputBuffer);
                outBufExchanged--;
                pOutputBuffer = NULL;
                isOutputBufferNeeded = OMX_TRUE;
            }
        }

        if (omx_audioenc_component_Private->state == OMX_StatePause && !(PORT_IS_BEING_FLUSHED(pInPort) || PORT_IS_BEING_FLUSHED(pOutPort)))
        {
            /* Waiting at paused state */
            tsem_wait(omx_audioenc_component_Private->bStateSem);
        }

        /* Input Buffer has been completely consumed. So, return input buffer */
        if (isInputBufferNeeded == OMX_FALSE && pInputBuffer->nFilledLen == 0)
        {
            DEBUG(AENC_MESSAGES | DEB_LEV_FULL_SEQ, "In %s return input buffer\n", __func__);
            pInPort->ReturnBufferFunction(pInPort, pInputBuffer);
            inBufExchanged--;
            pInputBuffer = NULL;
            isInputBufferNeeded = OMX_TRUE;
        }
    }
    DEBUG(AENC_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s of component %p\n", __func__, openmaxStandComp);

    return NULL;
}
