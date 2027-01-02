/*
  OpenMAX audio decoder component on top of FFmpeg.
  Based on Bellagio's ffmpeg-dist/src/omx_audiodec_component.c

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
#include "omx_audiodec_component.h"
#include "procfs.h"

#define FFMPEG_LIB "/lib/libffmpeg.so"
#define MAX_COMPONENT_AUDIODEC 4
#define PORT_BUFFER_SIZE 0x400
#define DEFAULT_RATE 48000

/** Number of Audio Decoder Component Instance */
static OMX_U32 noAudioDecInstance = 0;

extern const char *OMX_ACODEC_version;

void (*ff_avcodec_register_all)(void);
AVCodec *(*ff_avcodec_find_decoder)(enum AVCodecID id);
AVCodecContext *(*ff_avcodec_alloc_context3)(const AVCodec *codec);
int (*ff_avcodec_open2)(AVCodecContext *avctx, const AVCodec *codec, AVDictionary **options);
int (*ff_avcodec_close)(AVCodecContext *avctx);
void (*ff_avcodec_get_frame_defaults)(AVFrame *frame);
int (*ff_avcodec_decode_audio4)(AVCodecContext *avctx, AVFrame *frame, int *got_frame_ptr, const AVPacket *avpkt);
void (*ff_av_init_packet)(AVPacket *pkt);
int (*ff_av_samples_get_buffer_size)(int *linesize, int nb_channels, int nb_samples, enum AVSampleFormat sample_fmt, int align);
int64_t (*ff_av_get_default_channel_layout)(int nb_channels);
void (*ff_av_free)(void *ptr);
void (*ff_av_register_all)(void);
void (*ff_swr_free)(SwrContext **s);
SwrContext *(*ff_swr_alloc_set_opts)(SwrContext *s, int64_t out_ch_layout, enum AVSampleFormat out_sample_fmt, int out_sample_rate, int64_t in_ch_layout, enum AVSampleFormat in_sample_fmt, int in_sample_rate, int log_offset, void *log_ctx);
int (*ff_swr_init)(SwrContext *s);
int (*ff_swr_convert)(SwrContext *s, uint8_t **out, int out_count, const uint8_t **in, int in_count);
void (*ff_version_print)(void);

OMX_ERRORTYPE omx_audiodec_component_Destructor(OMX_COMPONENTTYPE *openmaxStandComp);
OMX_ERRORTYPE omx_audiodec_component_MessageHandler(OMX_COMPONENTTYPE *openmaxStandComp, internalRequestMessageType *message);
OMX_ERRORTYPE omx_audiodec_component_SetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure);
OMX_ERRORTYPE omx_audiodec_component_GetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure);
OMX_ERRORTYPE omx_audiodec_component_ComponentRoleEnum(OMX_HANDLETYPE hComponent, OMX_U8 *cRole, OMX_U32 nIndex);
void omx_audiodec_component_SetInternalParameters(OMX_COMPONENTTYPE *openmaxStandComp);
void omx_audiodec_component_BufferMgmtCallback(OMX_COMPONENTTYPE *openmaxStandComp, OMX_BUFFERHEADERTYPE *pInputBuffer, OMX_BUFFERHEADERTYPE *pOutputBuffer);
void *omx_audiodec_component_BufferMgmtFunction(void *param);

#define LOAD_SYMBOL(func, sym) \
    do \
    { \
        func = dlsym(omx_audiodec_component_Private->hFfmpeg, sym); \
        if (func == NULL) \
        { \
            DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "the library %s not found " sym "- %s\n", FFMPEG_LIB, dlerror()); \
            return OMX_ErrorUndefined; \
        } \
    } while (0)

static void OpenDefaultLib(omx_audiodec_component_PrivateType *omx_audiodec_component_Private)
{
    omx_audiodec_component_Private->hFfmpeg = dlopen(FFMPEG_LIB, RTLD_NOW);
    if (omx_audiodec_component_Private->hFfmpeg == NULL)
    {
        DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "could not load %s: %s\n", FFMPEG_LIB, dlerror());
    }
    else
    {
        DEBUG(ADEC_MESSAGES | DEFAULT_MESSAGES, "load %s success\n", FFMPEG_LIB);
    }
}

OMX_ERRORTYPE OMX_ffmpegDecLibLoad(OMX_COMPONENTTYPE *openmaxStandComp)
{
    omx_audiodec_component_PrivateType *omx_audiodec_component_Private = openmaxStandComp->pComponentPrivate;
    char flib[100];
    char *path;

    omx_audiodec_component_Private->hFfmpeg = NULL;
    path = getenv("FFMPEG_LIB");
    if (path == NULL)
    {
        OpenDefaultLib(omx_audiodec_component_Private);
    }
    else
    {
        if (strlen(path) < sizeof(flib) - sizeof("/libffmpeg.so"))
        {
            sprintf(flib, "%s/libffmpeg.so", path);
            omx_audiodec_component_Private->hFfmpeg = dlopen(flib, RTLD_NOW);
            if (omx_audiodec_component_Private->hFfmpeg == NULL)
            {
                DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "could not load %s: %s\n", flib, dlerror());
            }
            else
            {
                DEBUG(ADEC_MESSAGES | DEFAULT_MESSAGES, "load %s success\n", flib);
            }
        }
        else
        {
            DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "%s input path is too long!!\n", path);
        }
        if (omx_audiodec_component_Private->hFfmpeg == NULL)
            OpenDefaultLib(omx_audiodec_component_Private);
    }
    if (omx_audiodec_component_Private->hFfmpeg == NULL)
        return OMX_ErrorUndefined;

    LOAD_SYMBOL(ff_avcodec_register_all, "MsIpcmAvcodecRegisterAll");
    LOAD_SYMBOL(ff_avcodec_find_decoder, "MsIpcmAvcodecFindDecoder");
    LOAD_SYMBOL(ff_avcodec_alloc_context3, "MsIpcmAvcodecAllocContext3");
    LOAD_SYMBOL(ff_avcodec_open2, "MsIpcmAvcodecOpen2");
    LOAD_SYMBOL(ff_avcodec_close, "MsIpcmAvcodecClose");
    LOAD_SYMBOL(ff_avcodec_get_frame_defaults, "MsIpcmAvcodecGetFrameDefaults");
    LOAD_SYMBOL(ff_avcodec_decode_audio4, "MsIpcmAvcodecDecodeAudio4");
    LOAD_SYMBOL(ff_av_init_packet, "MsIpcmAvInitPacket");
    LOAD_SYMBOL(ff_av_samples_get_buffer_size, "MsIpcmAvSamplesGetBufferSize");
    LOAD_SYMBOL(ff_av_get_default_channel_layout, "MsIpcmAvGetDefaultChannelLayout");
    LOAD_SYMBOL(ff_av_free, "MsIpcmAvFree");
    LOAD_SYMBOL(ff_av_register_all, "MsIpcmAvRegisterAll");
    LOAD_SYMBOL(ff_swr_free, "MsIpcmSwrFree");
    LOAD_SYMBOL(ff_swr_alloc_set_opts, "MsIpcmSwrAllocSetOpts");
    LOAD_SYMBOL(ff_swr_init, "MsIpcmSwrInit");
    LOAD_SYMBOL(ff_swr_convert, "MsIpcmSwrConvert");
    LOAD_SYMBOL(ff_version_print, "MsIpcmFFmpegVersion");

    ff_version_print();

    return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_ffmpegDecLibUnload(OMX_COMPONENTTYPE *openmaxStandComp)
{
    omx_audiodec_component_PrivateType *omx_audiodec_component_Private = openmaxStandComp->pComponentPrivate;

    if (omx_audiodec_component_Private->hFfmpeg != NULL)
    {
        if (dlclose(omx_audiodec_component_Private->hFfmpeg) != 0)
        {
            DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "could not unload ffmpeg lib: %s\n", dlerror());
            return OMX_ErrorUndefined;
        }
        omx_audiodec_component_Private->hFfmpeg = NULL;
    }

    return OMX_ErrorNone;
}

static OMX_ERRORTYPE FormatAdecProcDevice(MS_PROC_DEV hProcDev)
{
    MS_PROC_DEV hInPort, hOutPort;

    hInPort = OMX_Procfs_CreateSubDevice(hProcDev, "iPort");
    if (!hInPort)
        return OMX_ErrorBadParameter;
    hOutPort = OMX_Procfs_CreateSubDevice(hProcDev, "oPort");
    if (!hOutPort)
        return OMX_ErrorBadParameter;

    OMX_Procfs_CreateAttribute(hProcDev, "Active", offsetof(OMX_CONFIG_PROCFS_ADEC, bActive), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hProcDev, "Codec", offsetof(OMX_CONFIG_PROCFS_ADEC, sRole), MS_PROC_ATTR_STRING);

    OMX_Procfs_CreateAttribute(hInPort, "BufferCount", offsetof(OMX_CONFIG_PROCFS_ADEC, sSubDevPorts[0].nBufferCountActual), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hInPort, "MinBufferSize", offsetof(OMX_CONFIG_PROCFS_ADEC, sSubDevPorts[0].nBufferSize), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hInPort, "Channels", offsetof(OMX_CONFIG_PROCFS_ADEC, sSubDevPorts[0].nChannels), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hInPort, "SamplingRate", offsetof(OMX_CONFIG_PROCFS_ADEC, sSubDevPorts[0].nSamplingRate), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hInPort, "TimeStamp", offsetof(OMX_CONFIG_PROCFS_ADEC, sSubDevPorts[0].nTimeStamp), MS_PROC_ATTR_ULLONG);
    OMX_Procfs_CreateAttribute(hInPort, "Param", offsetof(OMX_CONFIG_PROCFS_ADEC, sSubDevPorts[0].sParam), MS_PROC_ATTR_STRING);

    OMX_Procfs_CreateAttribute(hOutPort, "BufferCount", offsetof(OMX_CONFIG_PROCFS_ADEC, sSubDevPorts[1].nBufferCountActual), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hOutPort, "MinBufferSize", offsetof(OMX_CONFIG_PROCFS_ADEC, sSubDevPorts[1].nBufferSize), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hOutPort, "Channels", offsetof(OMX_CONFIG_PROCFS_ADEC, sSubDevPorts[1].nChannels), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hOutPort, "SamplingRate", offsetof(OMX_CONFIG_PROCFS_ADEC, sSubDevPorts[1].nSamplingRate), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hOutPort, "TimeStamp", offsetof(OMX_CONFIG_PROCFS_ADEC, sSubDevPorts[1].nTimeStamp), MS_PROC_ATTR_ULLONG);

    return OMX_ErrorNone;
}

static void InitMmapedProcDeviceData(OMX_CONFIG_PROCFS_ADEC *pData)
{
    pData->bActive = OMX_TRUE;
    strcpy((char *)pData->sRole, "None");
    pData->sSubDevPorts[0].nBufferCountActual = 2;
    pData->sSubDevPorts[0].nBufferSize = PORT_BUFFER_SIZE;
    pData->sSubDevPorts[0].nChannels = 0;
    pData->sSubDevPorts[0].nSamplingRate = 0;
    pData->sSubDevPorts[0].nTimeStamp = 0;
    strcpy((char *)pData->sSubDevPorts[0].sParam, "None");
    pData->sSubDevPorts[1].nBufferCountActual = 2;
    pData->sSubDevPorts[1].nBufferSize = PORT_BUFFER_SIZE;
    pData->sSubDevPorts[1].nChannels = 2;
    pData->sSubDevPorts[1].nSamplingRate = DEFAULT_RATE;
    pData->sSubDevPorts[1].nTimeStamp = 0;
}

/** The Constructor
 */
OMX_ERRORTYPE omx_audiodec_component_Constructor(OMX_COMPONENTTYPE *openmaxStandComp, OMX_STRING cComponentName)
{
    OMX_ERRORTYPE err;
    omx_audiodec_component_PrivateType *omx_audiodec_component_Private;
    omx_base_audio_PortType *pInPort, *pOutPort;
    OMX_U32 i;

    DEBUG(ADEC_MESSAGES | DEFAULT_MESSAGES, "%s\n", OMX_ACODEC_version);
    DEBUG(ADEC_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    if (noAudioDecInstance + 1 > MAX_COMPONENT_AUDIODEC)
        return OMX_ErrorInsufficientResources;

    if (!openmaxStandComp->pComponentPrivate)
    {
        DEBUG(ADEC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s, allocating component\n", __func__);
        openmaxStandComp->pComponentPrivate = calloc(1, sizeof(omx_audiodec_component_PrivateType));
        if (openmaxStandComp->pComponentPrivate == NULL)
            return OMX_ErrorInsufficientResources;
    }
    else
    {
        DEBUG(ADEC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s, Error Component %x Already Allocated\n", __func__, (int)openmaxStandComp->pComponentPrivate);
    }

    omx_audiodec_component_Private = openmaxStandComp->pComponentPrivate;
    omx_audiodec_component_Private->ports = NULL;

    err = omx_base_filter_Constructor(openmaxStandComp, cComponentName);
    if (err != OMX_ErrorNone)
        return OMX_ErrorInsufficientResources;

    omx_audiodec_component_Private->sPortTypesParam[OMX_PortDomainAudio].nStartPortNumber = 0;
    omx_audiodec_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts = 2;
    omx_audiodec_component_Private->destructor = omx_audiodec_component_Destructor;
    omx_audiodec_component_Private->messageHandler = omx_audiodec_component_MessageHandler;
    openmaxStandComp->SetParameter = omx_audiodec_component_SetParameter;
    openmaxStandComp->GetParameter = omx_audiodec_component_GetParameter;
    openmaxStandComp->ComponentRoleEnum = omx_audiodec_component_ComponentRoleEnum;
    noAudioDecInstance++;

    /** Allocate Ports and call port constructor. */
    if (omx_audiodec_component_Private->ports != NULL)
        return OMX_ErrorInvalidComponent;
    omx_audiodec_component_Private->ports = calloc(omx_audiodec_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts, sizeof(omx_base_PortType *));
    if (!omx_audiodec_component_Private->ports)
        return OMX_ErrorUndefined;
    for (i = 0; i < omx_audiodec_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts; i++)
    {
        omx_audiodec_component_Private->ports[i] = calloc(1, sizeof(omx_base_audio_PortType));
        if (!omx_audiodec_component_Private->ports[i])
            return OMX_ErrorUndefined;
    }
    base_audio_port_Constructor(openmaxStandComp, &omx_audiodec_component_Private->ports[0], 0, OMX_TRUE);
    base_audio_port_Constructor(openmaxStandComp, &omx_audiodec_component_Private->ports[1], 1, OMX_FALSE);

    pInPort = (omx_base_audio_PortType *)omx_audiodec_component_Private->ports[OMX_BASE_FILTER_INPUTPORT_INDEX];
    pOutPort = (omx_base_audio_PortType *)omx_audiodec_component_Private->ports[OMX_BASE_FILTER_OUTPUTPORT_INDEX];
    pInPort->sPortParam.nBufferSize = PORT_BUFFER_SIZE;
    pOutPort->sPortParam.nBufferSize = PORT_BUFFER_SIZE;
    pOutPort->sAudioParam.nIndex = OMX_IndexParamAudioPcm;
    pOutPort->sAudioParam.eEncoding = OMX_AUDIO_CodingPCM;
    pOutPort->sPortParam.format.audio.eEncoding = OMX_AUDIO_CodingPCM;

    setHeader(&omx_audiodec_component_Private->pAudioPcmMode, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
    omx_audiodec_component_Private->pAudioPcmMode.nPortIndex = 1;
    omx_audiodec_component_Private->pAudioPcmMode.nChannels = 2;
    omx_audiodec_component_Private->pAudioPcmMode.eNumData = OMX_NumericalDataSigned;
    omx_audiodec_component_Private->pAudioPcmMode.eEndian = OMX_EndianLittle;
    omx_audiodec_component_Private->pAudioPcmMode.bInterleaved = OMX_TRUE;
    omx_audiodec_component_Private->pAudioPcmMode.nBitPerSample = 16;
    omx_audiodec_component_Private->pAudioPcmMode.nSamplingRate = DEFAULT_RATE;
    omx_audiodec_component_Private->pAudioPcmMode.ePCMMode = OMX_AUDIO_PCMModeLinear;
    omx_audiodec_component_Private->pAudioPcmMode.eChannelMapping[0] = OMX_AUDIO_ChannelLF;
    omx_audiodec_component_Private->pAudioPcmMode.eChannelMapping[1] = OMX_AUDIO_ChannelRF;

    if (!strcmp(cComponentName, "OMX.mstar.audio_decoder.amr"))
        omx_audiodec_component_Private->audio_coding_type = OMX_AUDIO_CodingAMR;
    else if (!strcmp(cComponentName, "OMX.mstar.audio_decoder.adpcm"))
        omx_audiodec_component_Private->audio_coding_type = OMX_AUDIO_CodingADPCM;
    else if (!strcmp(cComponentName, "OMX.mstar.audio_decoder.g726"))
        omx_audiodec_component_Private->audio_coding_type = OMX_AUDIO_CodingG726;
    else if (!strcmp(cComponentName, "OMX.mstar.audio_decoder.g711"))
        omx_audiodec_component_Private->audio_coding_type = OMX_AUDIO_CodingG711;
    else if (!strcmp(cComponentName, "OMX.mstar.audio_decoder.opus"))
        omx_audiodec_component_Private->audio_coding_type = OMX_AUDIO_CodingOPUS;
    else if (!strcmp(cComponentName, "OMX.mstar.audio_decoder"))
        omx_audiodec_component_Private->audio_coding_type = OMX_AUDIO_CodingUnused;
    else
        return OMX_ErrorInvalidComponentName;

    omx_audiodec_component_SetInternalParameters(openmaxStandComp);

    omx_audiodec_component_Private->avCodec = NULL;
    omx_audiodec_component_Private->avCodecContext = NULL;
    omx_audiodec_component_Private->swrContext = NULL;
    omx_audiodec_component_Private->avcodecReady = OMX_FALSE;
    omx_audiodec_component_Private->extradata = NULL;
    omx_audiodec_component_Private->extradata_size = 0;
    omx_audiodec_component_Private->isFirstBuffer = 1;
    omx_audiodec_component_Private->bufCorrupt = 0;
    omx_audiodec_component_Private->nOldTimeStamp = 0;
    omx_audiodec_component_Private->BufferMgmtCallback = omx_audiodec_component_BufferMgmtCallback;
    omx_audiodec_component_Private->BufferMgmtFunction = omx_audiodec_component_BufferMgmtFunction;

    err = OMX_ffmpegDecLibLoad(openmaxStandComp);
    if (err != OMX_ErrorNone)
        return err;

    ff_avcodec_register_all();
    ff_av_register_all();

    switch (omx_audiodec_component_Private->audio_coding_type)
    {
    case OMX_AUDIO_CodingUnused:
        break;
    case OMX_AUDIO_CodingADPCM:
        if (ff_avcodec_find_decoder(AV_CODEC_ID_ADPCM_IMA_WAV) == NULL)
        {
            DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "Codec ID not found\n");
            return OMX_ErrorComponentNotFound;
        }
        break;
    case OMX_AUDIO_CodingG726:
        if (ff_avcodec_find_decoder(AV_CODEC_ID_ADPCM_G726) == NULL)
        {
            DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "Codec ID not found\n");
            return OMX_ErrorComponentNotFound;
        }
        break;
    case OMX_AUDIO_CodingG711:
        if (ff_avcodec_find_decoder(AV_CODEC_ID_PCM_ALAW) == NULL || ff_avcodec_find_decoder(AV_CODEC_ID_PCM_MULAW) == NULL)
        {
            DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "Codec ID not found\n");
            return OMX_ErrorComponentNotFound;
        }
        break;
    case OMX_AUDIO_CodingAMR:
        if (ff_avcodec_find_decoder(AV_CODEC_ID_AMR_NB) == NULL)
        {
            DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "Codec ID not found\n");
            return OMX_ErrorComponentNotFound;
        }
        break;
    case OMX_AUDIO_CodingOPUS:
        if (ff_avcodec_find_decoder(AV_CODEC_ID_OPUS) == NULL)
        {
            DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "Codec ID not found\n");
            return OMX_ErrorComponentNotFound;
        }
        break;
    default:
        return OMX_ErrorComponentNotFound;
    }

    omx_audiodec_component_Private->pProcfsDevData = OMX_Procfs_Init(openmaxStandComp, sizeof(OMX_CONFIG_PROCFS_ADEC), FormatAdecProcDevice);
    if (omx_audiodec_component_Private->pProcfsDevData)
        InitMmapedProcDeviceData(omx_audiodec_component_Private->pProcfsDevData);

    DEBUG(ADEC_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s\n", __func__);

    return OMX_ErrorNone;
}

/** The destructor
 */
OMX_ERRORTYPE omx_audiodec_component_Destructor(OMX_COMPONENTTYPE *openmaxStandComp)
{
    omx_audiodec_component_PrivateType *omx_audiodec_component_Private = openmaxStandComp->pComponentPrivate;
    OMX_ERRORTYPE err;
    OMX_U32 i;

    DEBUG(ADEC_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    if (omx_audiodec_component_Private->pProcfsDevData)
        OMX_Procfs_Deinit(openmaxStandComp, omx_audiodec_component_Private->pProcfsDevData);

    omx_base_filter_Destructor(openmaxStandComp);

    if (omx_audiodec_component_Private->extradata)
        free(omx_audiodec_component_Private->extradata);

    /* frees port/s */
    if (omx_audiodec_component_Private->ports)
    {
        for (i = 0; i < omx_audiodec_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts; i++)
        {
            if (omx_audiodec_component_Private->ports[i])
                omx_audiodec_component_Private->ports[i]->PortDestructor(omx_audiodec_component_Private->ports[i]);
        }
        free(omx_audiodec_component_Private->ports);
        omx_audiodec_component_Private->ports = NULL;
    }

    err = OMX_ffmpegDecLibUnload(openmaxStandComp);

    DEBUG(ADEC_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s\n", __func__);
    noAudioDecInstance--;

    return err;
}

/** It initializates the FFmpeg framework, and opens an FFmpeg audio decoder of type specified by IL client
 */
OMX_ERRORTYPE omx_audiodec_component_ffmpegLibInit(omx_audiodec_component_PrivateType *omx_audiodec_component_Private)
{
    OMX_CONFIG_PROCFS_ADEC *pProcData = omx_audiodec_component_Private->pProcfsDevData;
    AVCodecContext *ctx;
    enum AVCodecID target_codecID;

    DEBUG(ADEC_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    switch (omx_audiodec_component_Private->audio_coding_type)
    {
    case OMX_AUDIO_CodingAMR:
        if (omx_audiodec_component_Private->pAudioAmr.eAMRBandMode <= OMX_AUDIO_AMRBandModeNB7)
        {
            target_codecID = AV_CODEC_ID_AMR_NB;
            if (pProcData)
                strcpy((char *)pProcData->sRole, "AMRNB");
        }
        else if (omx_audiodec_component_Private->pAudioAmr.eAMRBandMode <= OMX_AUDIO_AMRBandModeWB8)
        {
            if (pProcData)
                strcpy((char *)pProcData->sRole, "AMRWB");
            DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "Codec ID not support\n");
            return OMX_ErrorComponentNotFound;
        }
        else
        {
            target_codecID = AV_CODEC_ID_AMR_NB;
        }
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
        if (omx_audiodec_component_Private->pAudioG711.ePCMMode == OMX_AUDIO_PCMModeALaw)
        {
            target_codecID = AV_CODEC_ID_PCM_ALAW;
            if (pProcData)
                strcpy((char *)pProcData->sRole, "G711A");
        }
        else if (omx_audiodec_component_Private->pAudioG711.ePCMMode == OMX_AUDIO_PCMModeMULaw)
        {
            target_codecID = AV_CODEC_ID_PCM_MULAW;
            if (pProcData)
                strcpy((char *)pProcData->sRole, "G711U");
        }
        else
        {
            DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "Codec ID not found\n");
            return OMX_ErrorBadParameter;
        }
        break;
    case OMX_AUDIO_CodingOPUS:
        target_codecID = AV_CODEC_ID_OPUS;
        if (pProcData)
            strcpy((char *)pProcData->sRole, "OPUS");
        break;
    default:
        DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "Audio format other than not supported\nCodec not found\n");
        return OMX_ErrorComponentNotFound;
    }

    omx_audiodec_component_Private->avCodec = ff_avcodec_find_decoder(target_codecID);
    if (omx_audiodec_component_Private->avCodec == NULL)
    {
        DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "Codec %x Not found\n", target_codecID);
        return OMX_ErrorInsufficientResources;
    }
    omx_audiodec_component_Private->avCodecContext = ff_avcodec_alloc_context3(omx_audiodec_component_Private->avCodec);
    ctx = omx_audiodec_component_Private->avCodecContext;
    ctx->extradata = omx_audiodec_component_Private->extradata;
    ctx->extradata_size = omx_audiodec_component_Private->extradata_size;
    ctx->channels = 2;

    switch (omx_audiodec_component_Private->audio_coding_type)
    {
    case OMX_AUDIO_CodingG726:
        ctx->channels = 1;
        ctx->sample_rate = 8000;
        switch (omx_audiodec_component_Private->pAudioG726.eG726Mode)
        {
        case OMX_AUDIO_G726Mode16:
            ctx->bit_rate = 16000;
            ctx->bits_per_coded_sample = 2;
            break;
        case OMX_AUDIO_G726Mode24:
            ctx->bit_rate = 24000;
            ctx->bits_per_coded_sample = 3;
            break;
        case OMX_AUDIO_G726Mode32:
            ctx->bit_rate = 32000;
            ctx->bits_per_coded_sample = 4;
            break;
        case OMX_AUDIO_G726Mode40:
            ctx->bit_rate = 40000;
            ctx->bits_per_coded_sample = 5;
            break;
        default:
            ctx->bit_rate = 16000;
            ctx->bits_per_coded_sample = 2;
            break;
        }
        if (pProcData)
        {
            pProcData->sSubDevPorts[0].nChannels = ctx->channels;
            pProcData->sSubDevPorts[0].nSamplingRate = ctx->sample_rate;
            sprintf((char *)pProcData->sSubDevPorts[0].sParam, "mode:%d", omx_audiodec_component_Private->pAudioG726.eG726Mode);
        }
        break;
    case OMX_AUDIO_CodingADPCM:
        ctx->channels = omx_audiodec_component_Private->pAudioAdpcm.nChannels;
        ctx->sample_rate = omx_audiodec_component_Private->pAudioAdpcm.nSampleRate;
        ctx->bits_per_coded_sample = omx_audiodec_component_Private->pAudioAdpcm.nBitsPerSample;
        ctx->block_align = omx_audiodec_component_Private->pAudioAdpcm.nBlockAlign;
        if (pProcData)
        {
            pProcData->sSubDevPorts[0].nChannels = omx_audiodec_component_Private->pAudioAdpcm.nChannels;
            pProcData->sSubDevPorts[0].nSamplingRate = omx_audiodec_component_Private->pAudioAdpcm.nSampleRate;
            sprintf((char *)pProcData->sSubDevPorts[0].sParam, "BlockAlign:%d, BitsPerSample:%d", (int)omx_audiodec_component_Private->pAudioAdpcm.nBlockAlign, (int)omx_audiodec_component_Private->pAudioAdpcm.nBitsPerSample);
        }
        break;
    case OMX_AUDIO_CodingG711:
        ctx->channels = omx_audiodec_component_Private->pAudioG711.nChannels;
        ctx->sample_rate = omx_audiodec_component_Private->pAudioG711.nSamplingRate;
        if (pProcData)
        {
            pProcData->sSubDevPorts[0].nChannels = omx_audiodec_component_Private->pAudioG711.nChannels;
            pProcData->sSubDevPorts[0].nSamplingRate = omx_audiodec_component_Private->pAudioG711.nSamplingRate;
        }
        break;
    case OMX_AUDIO_CodingAMR:
        ctx->channels = 1;
        ctx->sample_rate = 8000;
        ctx->bit_rate = omx_audiodec_component_Private->pAudioAmr.nBitRate;
        if (pProcData)
        {
            pProcData->sSubDevPorts[0].nChannels = ctx->channels;
            pProcData->sSubDevPorts[0].nSamplingRate = ctx->sample_rate;
            sprintf((char *)pProcData->sSubDevPorts[0].sParam, "mode:%d", omx_audiodec_component_Private->pAudioAmr.eAMRBandMode);
        }
        break;
    case OMX_AUDIO_CodingOPUS:
        ctx->channels = omx_audiodec_component_Private->pAudioOpus.nChannels;
        ctx->request_sample_fmt = AV_SAMPLE_FMT_S16;
        if (pProcData)
        {
            pProcData->sSubDevPorts[0].nChannels = omx_audiodec_component_Private->pAudioOpus.nChannels;
            pProcData->sSubDevPorts[0].nSamplingRate = DEFAULT_RATE;
        }
        break;
    }

    if (ff_avcodec_open2(omx_audiodec_component_Private->avCodecContext, omx_audiodec_component_Private->avCodec, NULL) < 0)
    {
        DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "Could not open codec\n");
        return OMX_ErrorInsufficientResources;
    }

    /* apply flags */
    omx_audiodec_component_Private->avCodecContext->flags |= CODEC_FLAG_EMU_EDGE;
    omx_audiodec_component_Private->avCodecContext->workaround_bugs |= FF_BUG_AUTODETECT;

    DEBUG(ADEC_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s\n", __func__);

    return OMX_ErrorNone;
}

/** It Deinitializates the FFmpeg framework, and close the FFmpeg decoder
 */
void omx_audiodec_component_ffmpegLibDeInit(omx_audiodec_component_PrivateType *omx_audiodec_component_Private)
{
    DEBUG(ADEC_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);
    ff_avcodec_close(omx_audiodec_component_Private->avCodecContext);
    ff_av_free(omx_audiodec_component_Private->avCodecContext);
    if (omx_audiodec_component_Private->swrContext != NULL)
        ff_swr_free(&omx_audiodec_component_Private->swrContext);
    omx_audiodec_component_Private->extradata_size = 0;
}

/** Internal function to set decoder parameters on initialization
 */
void omx_audiodec_component_SetInternalParameters(OMX_COMPONENTTYPE *openmaxStandComp)
{
    omx_audiodec_component_PrivateType *omx_audiodec_component_Private = openmaxStandComp->pComponentPrivate;
    omx_base_audio_PortType *pPort = (omx_base_audio_PortType *)omx_audiodec_component_Private->ports[OMX_BASE_FILTER_INPUTPORT_INDEX];

    DEBUG(ADEC_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    switch (omx_audiodec_component_Private->audio_coding_type)
    {
    case OMX_AUDIO_CodingADPCM:
        strcpy(pPort->sPortParam.format.audio.cMIMEType, "audio/adpcm");
        pPort->sPortParam.format.audio.eEncoding = OMX_AUDIO_CodingADPCM;
        pPort->sAudioParam.nIndex = OMX_IndexParamAudioAdpcm;
        pPort->sAudioParam.eEncoding = OMX_AUDIO_CodingADPCM;

        setHeader(&omx_audiodec_component_Private->pAudioAdpcm, sizeof(OMX_AUDIO_PARAM_ADPCMTYPE));
        omx_audiodec_component_Private->pAudioAdpcm.nPortIndex = 0;
        omx_audiodec_component_Private->pAudioAdpcm.nChannels = 2;
        omx_audiodec_component_Private->pAudioAdpcm.nBitsPerSample = 4;
        omx_audiodec_component_Private->pAudioAdpcm.nSampleRate = DEFAULT_RATE;
        omx_audiodec_component_Private->pAudioAdpcm.nBlockAlign = 2048;
        break;
    case OMX_AUDIO_CodingG726:
        strcpy(pPort->sPortParam.format.audio.cMIMEType, "audio/g726");
        pPort->sPortParam.format.audio.eEncoding = OMX_AUDIO_CodingG726;
        pPort->sAudioParam.nIndex = OMX_IndexParamAudioG726;
        pPort->sAudioParam.eEncoding = OMX_AUDIO_CodingG726;

        setHeader(&omx_audiodec_component_Private->pAudioG726, sizeof(OMX_AUDIO_PARAM_G726TYPE));
        omx_audiodec_component_Private->pAudioG726.nPortIndex = 0;
        omx_audiodec_component_Private->pAudioG726.nChannels = 1;
        omx_audiodec_component_Private->pAudioG726.eG726Mode = OMX_AUDIO_G726Mode32;
        break;
    case OMX_AUDIO_CodingG711:
        strcpy(pPort->sPortParam.format.audio.cMIMEType, "audio/g711");
        pPort->sPortParam.format.audio.eEncoding = OMX_AUDIO_CodingG711;
        pPort->sAudioParam.nIndex = OMX_IndexParamAudioPcm;
        pPort->sAudioParam.eEncoding = OMX_AUDIO_CodingG711;

        setHeader(&omx_audiodec_component_Private->pAudioG711, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
        omx_audiodec_component_Private->pAudioG711.nPortIndex = 0;
        omx_audiodec_component_Private->pAudioG711.nChannels = 2;
        omx_audiodec_component_Private->pAudioG711.eNumData = OMX_NumericalDataSigned;
        omx_audiodec_component_Private->pAudioG711.eEndian = OMX_EndianLittle;
        omx_audiodec_component_Private->pAudioG711.bInterleaved = OMX_TRUE;
        omx_audiodec_component_Private->pAudioG711.nBitPerSample = 8;
        omx_audiodec_component_Private->pAudioG711.nSamplingRate = 44100;
        omx_audiodec_component_Private->pAudioG711.ePCMMode = OMX_AUDIO_PCMModeMULaw;
        omx_audiodec_component_Private->pAudioG711.eChannelMapping[0] = OMX_AUDIO_ChannelLF;
        omx_audiodec_component_Private->pAudioG711.eChannelMapping[1] = OMX_AUDIO_ChannelRF;
        break;
    case OMX_AUDIO_CodingAMR:
        strcpy(pPort->sPortParam.format.audio.cMIMEType, "audio/amr");
        pPort->sPortParam.format.audio.eEncoding = OMX_AUDIO_CodingAMR;
        pPort->sAudioParam.nIndex = OMX_IndexParamAudioAmr;
        pPort->sAudioParam.eEncoding = OMX_AUDIO_CodingAMR;

        setHeader(&omx_audiodec_component_Private->pAudioAmr, sizeof(OMX_AUDIO_PARAM_AMRTYPE));
        omx_audiodec_component_Private->pAudioAmr.nPortIndex = 0;
        omx_audiodec_component_Private->pAudioAmr.nChannels = 1;
        omx_audiodec_component_Private->pAudioAmr.nBitRate = 12200;
        omx_audiodec_component_Private->pAudioAmr.eAMRBandMode = OMX_AUDIO_AMRBandModeNB7;
        omx_audiodec_component_Private->pAudioAmr.eAMRDTXMode = OMX_AUDIO_AMRDTXModeOff;
        omx_audiodec_component_Private->pAudioAmr.eAMRFrameFormat = OMX_AUDIO_AMRFrameFormatConformance;
        break;
    case OMX_AUDIO_CodingOPUS:
        strcpy(pPort->sPortParam.format.audio.cMIMEType, "audio/opus");
        pPort->sPortParam.format.audio.eEncoding = OMX_AUDIO_CodingOPUS;
        pPort->sAudioParam.nIndex = OMX_IndexParamAudioOpus;
        pPort->sAudioParam.eEncoding = OMX_AUDIO_CodingOPUS;

        setHeader(&omx_audiodec_component_Private->pAudioOpus, sizeof(OMX_AUDIO_PARAM_OPUSTYPE));
        omx_audiodec_component_Private->pAudioOpus.nPortIndex = 0;
        omx_audiodec_component_Private->pAudioOpus.nChannels = 2;
        omx_audiodec_component_Private->pAudioOpus.nSampleRate = DEFAULT_RATE;
        break;
    default:
        return;
    }

    DEBUG(ADEC_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s\n", __func__);
}

/** The Initialization function of the audio decoder
 */
OMX_ERRORTYPE omx_audiodec_component_Init(OMX_COMPONENTTYPE *openmaxStandComp)
{
    omx_audiodec_component_PrivateType *omx_audiodec_component_Private = openmaxStandComp->pComponentPrivate;

    DEBUG(ADEC_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    omx_audiodec_component_Private->internalOutputBuffer = calloc(1, 10 * PORT_BUFFER_SIZE);
    if (omx_audiodec_component_Private->internalOutputBuffer == NULL)
        return OMX_ErrorInsufficientResources;
    omx_audiodec_component_Private->internalOutputBufferSize = 10 * PORT_BUFFER_SIZE;
    omx_audiodec_component_Private->internalOutputBufferFilledSize = 0;
    omx_audiodec_component_Private->positionInOutBuf = 0;
    omx_audiodec_component_Private->isNewBuffer = 1;

    DEBUG(ADEC_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s\n", __func__);

    return OMX_ErrorNone;
}

/** The Deinitialization function of the audio decoder
 */
OMX_ERRORTYPE omx_audiodec_component_Deinit(OMX_COMPONENTTYPE *openmaxStandComp)
{
    omx_audiodec_component_PrivateType *omx_audiodec_component_Private = openmaxStandComp->pComponentPrivate;

    DEBUG(ADEC_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    if (omx_audiodec_component_Private->avcodecReady)
    {
        omx_audiodec_component_ffmpegLibDeInit(omx_audiodec_component_Private);
        omx_audiodec_component_Private->avcodecReady = OMX_FALSE;
    }
    if (omx_audiodec_component_Private->internalOutputBuffer)
    {
        free(omx_audiodec_component_Private->internalOutputBuffer);
        omx_audiodec_component_Private->internalOutputBuffer = NULL;
    }

    DEBUG(ADEC_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s\n", __func__);

    return OMX_ErrorNone;
}

/** This function is used to process the input buffer and provide one output buffer
 */
void omx_audiodec_component_BufferMgmtCallback(OMX_COMPONENTTYPE *openmaxStandComp, OMX_BUFFERHEADERTYPE *pInputBuffer, OMX_BUFFERHEADERTYPE *pOutputBuffer)
{
    omx_audiodec_component_PrivateType *omx_audiodec_component_Private = openmaxStandComp->pComponentPrivate;
    OMX_CONFIG_PROCFS_ADEC *pProcData;
    AVPacket avpkt;
    OMX_U8 *pOutBuf, *pTmpBuf;
    OMX_U32 data_size = 0, nCopy, nLeft, nSize;
    int got_frame = 0, len, ret, outputfull;

    ff_av_init_packet(&avpkt);

    if (omx_audiodec_component_Private->isFirstBuffer == 1)
    {
        omx_audiodec_component_Private->isFirstBuffer = 0;

        if ((pInputBuffer->nFlags & OMX_BUFFERFLAG_CODECCONFIG) == OMX_BUFFERFLAG_CODECCONFIG)
        {
            omx_audiodec_component_Private->extradata_size = pInputBuffer->nFilledLen;
            if (omx_audiodec_component_Private->extradata_size > 0)
            {
                if (omx_audiodec_component_Private->extradata)
                    free(omx_audiodec_component_Private->extradata);
                omx_audiodec_component_Private->extradata = malloc(pInputBuffer->nFilledLen);
                memcpy(omx_audiodec_component_Private->extradata, pInputBuffer->pBuffer, pInputBuffer->nFilledLen);
            }
            DEBUG(ADEC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s Received First Buffer Extra Data Size=%d\n", __func__, (int)pInputBuffer->nFilledLen);
            pInputBuffer->nFlags = 0;
            pInputBuffer->nFilledLen = 0;
        }

        if (!omx_audiodec_component_Private->avcodecReady)
        {
            if (omx_audiodec_component_ffmpegLibInit(omx_audiodec_component_Private) != OMX_ErrorNone)
            {
                DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "In %s omx_audiodec_component_ffmpegLibInit Failed\n", __func__);
                return;
            }
            omx_audiodec_component_Private->avcodecReady = OMX_TRUE;
        }

        if (pInputBuffer->nFilledLen == 0)
            return;
    }

    if (omx_audiodec_component_Private->avcodecReady == OMX_FALSE)
    {
        DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "In %s avcodec Not Ready \n", __func__);
        return;
    }

    pProcData = omx_audiodec_component_Private->pProcfsDevData;
    if (omx_audiodec_component_Private->bufCorrupt)
    {
        omx_audiodec_component_Private->bufCorrupt = 0;
        pOutputBuffer->nFlags |= OMX_BUFFERFLAG_DATACORRUPT;
        pOutputBuffer->nFilledLen = 0;
        pOutputBuffer->nTimeStamp = pInputBuffer->nTimeStamp;
        if (pProcData)
            pProcData->sSubDevPorts[1].nTimeStamp = pOutputBuffer->nTimeStamp;
        return;
    }

    if (pOutputBuffer->nOffset == 0)
    {
        if (omx_audiodec_component_Private->nOldTimeStamp != 0)
        {
            pOutputBuffer->nTimeStamp = omx_audiodec_component_Private->nOldTimeStamp;
            if (pProcData)
                pProcData->sSubDevPorts[1].nTimeStamp = pOutputBuffer->nTimeStamp;
        }
        else if (omx_audiodec_component_Private->isNewBuffer)
        {
            pOutputBuffer->nTimeStamp = pInputBuffer->nTimeStamp;
            if (pProcData)
                pProcData->sSubDevPorts[1].nTimeStamp = pOutputBuffer->nTimeStamp;
        }
    }

    /* what the last output buffer had no room for */
    if (omx_audiodec_component_Private->internalOutputBufferFilledSize)
    {
        if (omx_audiodec_component_Private->internalOutputBufferFilledSize > pOutputBuffer->nAllocLen)
        {
            memcpy(pOutputBuffer->pBuffer, omx_audiodec_component_Private->internalOutputBuffer + omx_audiodec_component_Private->positionInOutBuf, pOutputBuffer->nAllocLen);
            pOutputBuffer->nFilledLen = pOutputBuffer->nAllocLen;
            omx_audiodec_component_Private->positionInOutBuf += pOutputBuffer->nAllocLen;
            omx_audiodec_component_Private->internalOutputBufferFilledSize -= pOutputBuffer->nAllocLen;
            return;
        }
        memcpy(pOutputBuffer->pBuffer, omx_audiodec_component_Private->internalOutputBuffer + omx_audiodec_component_Private->positionInOutBuf, omx_audiodec_component_Private->internalOutputBufferFilledSize);
        pOutputBuffer->nOffset = omx_audiodec_component_Private->internalOutputBufferFilledSize;
        omx_audiodec_component_Private->positionInOutBuf += omx_audiodec_component_Private->internalOutputBufferFilledSize;
        omx_audiodec_component_Private->internalOutputBufferFilledSize = 0;
        omx_audiodec_component_Private->nOldTimeStamp = 0;
    }

    if (omx_audiodec_component_Private->isNewBuffer)
    {
        pInputBuffer->nOffset = 0;
        omx_audiodec_component_Private->isNewBuffer = 0;
        if (pProcData)
            pProcData->sSubDevPorts[0].nTimeStamp = pInputBuffer->nTimeStamp;
    }

    avpkt.size = pInputBuffer->nFilledLen;
    avpkt.data = pInputBuffer->pBuffer + pInputBuffer->nOffset;

    do
    {
        ff_avcodec_get_frame_defaults(&omx_audiodec_component_Private->avFrame);
        len = ff_avcodec_decode_audio4(omx_audiodec_component_Private->avCodecContext, &omx_audiodec_component_Private->avFrame, &got_frame, &avpkt);
        if (got_frame)
        {
            data_size = ff_av_samples_get_buffer_size(NULL, omx_audiodec_component_Private->avCodecContext->channels, omx_audiodec_component_Private->avFrame.nb_samples, omx_audiodec_component_Private->avCodecContext->sample_fmt, 1);

            if (omx_audiodec_component_Private->swrContext == NULL &&
                (omx_audiodec_component_Private->pAudioPcmMode.nSamplingRate != omx_audiodec_component_Private->avCodecContext->sample_rate ||
                 omx_audiodec_component_Private->pAudioPcmMode.nChannels != omx_audiodec_component_Private->avCodecContext->channels ||
                 omx_audiodec_component_Private->avCodecContext->sample_fmt != AV_SAMPLE_FMT_S16))
            {
                DEBUG(ADEC_MESSAGES | DEB_LEV_FULL_SEQ, "In %s chl=%d sRate=%d \n", __func__, (int)omx_audiodec_component_Private->pAudioPcmMode.nChannels, (int)omx_audiodec_component_Private->pAudioPcmMode.nSamplingRate);

                switch (omx_audiodec_component_Private->audio_coding_type)
                {
                case OMX_AUDIO_CodingADPCM:
                    omx_audiodec_component_Private->pAudioAdpcm.nChannels = omx_audiodec_component_Private->avCodecContext->channels;
                    break;
                case OMX_AUDIO_CodingG726:
                    omx_audiodec_component_Private->pAudioG726.nChannels = omx_audiodec_component_Private->avCodecContext->channels;
                    break;
                case OMX_AUDIO_CodingG711:
                    omx_audiodec_component_Private->pAudioG711.nChannels = omx_audiodec_component_Private->avCodecContext->channels;
                    break;
                case OMX_AUDIO_CodingAMR:
                    omx_audiodec_component_Private->pAudioAmr.nChannels = omx_audiodec_component_Private->avCodecContext->channels;
                    omx_audiodec_component_Private->pAudioAmr.nBitRate = omx_audiodec_component_Private->avCodecContext->bit_rate;
                    break;
                case OMX_AUDIO_CodingOPUS:
                    omx_audiodec_component_Private->pAudioOpus.nChannels = omx_audiodec_component_Private->avCodecContext->channels;
                    break;
                default:
                    DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "Audio format not supported\nCodec type %lu not found\n", omx_audiodec_component_Private->audio_coding_type);
                    break;
                }

                DEBUG(ADEC_MESSAGES | DEB_LEV_PARAMS, "channel_layout %lld\n", (long long)ff_av_get_default_channel_layout(omx_audiodec_component_Private->avCodecContext->channels));
                DEBUG(ADEC_MESSAGES | DEB_LEV_PARAMS, "sample_fmt %d\n", omx_audiodec_component_Private->avCodecContext->sample_fmt);
                DEBUG(ADEC_MESSAGES | DEB_LEV_PARAMS, "sample_rate %d\n", omx_audiodec_component_Private->avCodecContext->sample_rate);
                DEBUG(ADEC_MESSAGES | DEB_LEV_PARAMS, "outchannel_layout %lld\n", (long long)ff_av_get_default_channel_layout(omx_audiodec_component_Private->pAudioPcmMode.nChannels));
                DEBUG(ADEC_MESSAGES | DEB_LEV_PARAMS, "outchannels %ld\n", omx_audiodec_component_Private->pAudioPcmMode.nChannels);
                DEBUG(ADEC_MESSAGES | DEB_LEV_PARAMS, "outsample_rate %ld\n", omx_audiodec_component_Private->pAudioPcmMode.nSamplingRate);

                omx_audiodec_component_Private->swrContext = ff_swr_alloc_set_opts(NULL, ff_av_get_default_channel_layout(omx_audiodec_component_Private->pAudioPcmMode.nChannels), AV_SAMPLE_FMT_S16, omx_audiodec_component_Private->pAudioPcmMode.nSamplingRate,
                                                        ff_av_get_default_channel_layout(omx_audiodec_component_Private->avCodecContext->channels), omx_audiodec_component_Private->avCodecContext->sample_fmt, omx_audiodec_component_Private->avCodecContext->sample_rate, 0, NULL);
                if (!omx_audiodec_component_Private->swrContext || ff_swr_init(omx_audiodec_component_Private->swrContext) < 0)
                {
                    DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "swr_init: Failed to initialize the resampling context");
                    return;
                }

                nSize = data_size * (OMX_U16)(omx_audiodec_component_Private->pAudioPcmMode.nChannels * omx_audiodec_component_Private->pAudioPcmMode.nSamplingRate /
                                              (omx_audiodec_component_Private->avCodecContext->channels * omx_audiodec_component_Private->avCodecContext->sample_rate) + 1);
                if (nSize > omx_audiodec_component_Private->internalOutputBufferSize)
                {
                    omx_audiodec_component_Private->internalOutputBuffer = realloc(omx_audiodec_component_Private->internalOutputBuffer, nSize);
                    if (omx_audiodec_component_Private->internalOutputBuffer == NULL)
                    {
                        DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "In %s, Relloc memory failed!!", __func__);
                        return;
                    }
                    omx_audiodec_component_Private->internalOutputBufferSize = nSize;
                }
            }
        }

        if (len < 0)
        {
            DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "error in packet decoding in audio decoder 0x%x\n", len);
            pInputBuffer->nFilledLen = 0;
            omx_audiodec_component_Private->isNewBuffer = 1;
            omx_audiodec_component_Private->bufCorrupt = 1;
            pOutputBuffer->nFilledLen = pOutputBuffer->nOffset;
            pOutputBuffer->nOffset = 0;
            return;
        }

        pInputBuffer->nFilledLen -= len;
        pInputBuffer->nOffset += len;

        if (omx_audiodec_component_Private->swrContext)
        {
            pTmpBuf = omx_audiodec_component_Private->internalOutputBuffer;
            ret = ff_swr_convert(omx_audiodec_component_Private->swrContext, &pTmpBuf, omx_audiodec_component_Private->internalOutputBufferSize / (omx_audiodec_component_Private->pAudioPcmMode.nChannels * 2),
                                 (const uint8_t **)omx_audiodec_component_Private->avFrame.extended_data, omx_audiodec_component_Private->avFrame.nb_samples);
            if (ret < 0)
            {
                DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "swr_convert: Error while converting %d", ret);
                return;
            }
            data_size = ret * omx_audiodec_component_Private->pAudioPcmMode.nChannels * 2;
            pOutBuf = omx_audiodec_component_Private->internalOutputBuffer;
        }
        else
        {
            pOutBuf = omx_audiodec_component_Private->avFrame.data[0];
        }

        if (pOutputBuffer->nOffset + data_size > pOutputBuffer->nAllocLen)
        {
            nCopy = pOutputBuffer->nAllocLen - pOutputBuffer->nOffset;
            nLeft = data_size - nCopy;
            if (nLeft > omx_audiodec_component_Private->internalOutputBufferSize)
            {
                DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "Internal output buffer is too small, Realloc!!\n");
                omx_audiodec_component_Private->internalOutputBuffer = realloc(omx_audiodec_component_Private->internalOutputBuffer, data_size);
                if (omx_audiodec_component_Private->internalOutputBuffer == NULL)
                {
                    DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "In %s, Relloc memory failed!!", __func__);
                    return;
                }
                omx_audiodec_component_Private->internalOutputBufferSize = data_size;
            }
            omx_audiodec_component_Private->internalOutputBufferFilledSize = nLeft;
            if (omx_audiodec_component_Private->swrContext)
            {
                omx_audiodec_component_Private->positionInOutBuf = nCopy;
            }
            else
            {
                memcpy(omx_audiodec_component_Private->internalOutputBuffer, pOutBuf + nCopy, nLeft);
                omx_audiodec_component_Private->positionInOutBuf = 0;
            }
            memcpy(pOutputBuffer->pBuffer + pOutputBuffer->nOffset, pOutBuf, nCopy);
            pOutputBuffer->nFilledLen = pOutputBuffer->nOffset + nCopy;
            pOutputBuffer->nOffset = 0;
            omx_audiodec_component_Private->nOldTimeStamp = pOutputBuffer->nTimeStamp +
                                 (OMX_TICKS)pOutputBuffer->nFilledLen / (omx_audiodec_component_Private->pAudioPcmMode.nChannels * 2) * 1000000 / omx_audiodec_component_Private->pAudioPcmMode.nSamplingRate;
            outputfull = 1;
        }
        else
        {
            memcpy(pOutputBuffer->pBuffer + pOutputBuffer->nOffset, pOutBuf, data_size);
            pOutputBuffer->nOffset += data_size;
            outputfull = 0;
            if (pOutputBuffer->nOffset == pOutputBuffer->nAllocLen)
            {
                pOutputBuffer->nFilledLen = pOutputBuffer->nOffset;
                pOutputBuffer->nOffset = 0;
                outputfull = 1;
            }
        }

        avpkt.size = pInputBuffer->nFilledLen;
        if (avpkt.size == 0)
        {
            omx_audiodec_component_Private->isNewBuffer = 1;
            return;
        }
        avpkt.data = pInputBuffer->pBuffer + pInputBuffer->nOffset;
    } while (!outputfull);
}

/** this function sets the parameter values regarding audio format & index
 */
OMX_ERRORTYPE omx_audiodec_component_SetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure)
{
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_audiodec_component_PrivateType *omx_audiodec_component_Private = openmaxStandComp->pComponentPrivate;
    OMX_CONFIG_PROCFS_ADEC *pProcData;
    OMX_PARAM_PORTDEFINITIONTYPE *pPortDef;
    OMX_AUDIO_PARAM_PORTFORMATTYPE *pAudioPortFormat;
    OMX_AUDIO_PARAM_PCMMODETYPE *pAudioPcmMode;
    OMX_AUDIO_PARAM_ADPCMTYPE *pAudioAdpcm;
    OMX_AUDIO_PARAM_G726TYPE *pAudioG726;
    OMX_AUDIO_PARAM_AMRTYPE *pAudioAmr;
    OMX_AUDIO_PARAM_OPUSTYPE *pAudioOpus;
    OMX_PARAM_COMPONENTROLETYPE *pComponentRole;
    omx_base_audio_PortType *port;
    OMX_ERRORTYPE err;
    OMX_U32 portIndex;

    DEBUG(ADEC_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    if (ComponentParameterStructure == NULL)
        return OMX_ErrorBadParameter;

    DEBUG(ADEC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "   Setting parameter %i\n", nParamIndex);

    switch (nParamIndex)
    {
    case OMX_IndexParamPortDefinition:
        pPortDef = ComponentParameterStructure;
        portIndex = pPortDef->nPortIndex;
        if (portIndex > 1)
            return OMX_ErrorBadPortIndex;
        port = (omx_base_audio_PortType *)omx_audiodec_component_Private->ports[portIndex];
        err = omx_base_component_SetParameter(hComponent, nParamIndex, ComponentParameterStructure);
        if (err != OMX_ErrorNone)
            return err;
        port->sPortParam.nBufferSize = pPortDef->nBufferSize;
        pProcData = omx_audiodec_component_Private->pProcfsDevData;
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
            DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, err);
            return err;
        }
        if (portIndex > 1)
            return OMX_ErrorBadPortIndex;
        port = (omx_base_audio_PortType *)omx_audiodec_component_Private->ports[portIndex];
        memcpy(&port->sAudioParam, pAudioPortFormat, sizeof(OMX_AUDIO_PARAM_PORTFORMATTYPE));
        break;
    case OMX_IndexParamAudioPcm:
        pAudioPcmMode = ComponentParameterStructure;
        portIndex = pAudioPcmMode->nPortIndex;
        err = omx_base_component_ParameterSanityCheck(hComponent, portIndex, pAudioPcmMode, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
        if (err != OMX_ErrorNone)
        {
            DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, err);
            return err;
        }
        if (pAudioPcmMode->eEndian != OMX_EndianLittle || pAudioPcmMode->bInterleaved != OMX_TRUE)
        {
            DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "eEndian %d,interleave %d\n", pAudioPcmMode->eEndian, pAudioPcmMode->bInterleaved);
            return OMX_ErrorBadParameter;
        }
        if (pAudioPcmMode->nChannels != 1 && pAudioPcmMode->nChannels != 2)
        {
            DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "nChannels %ld\n", pAudioPcmMode->nChannels);
            return OMX_ErrorBadParameter;
        }
        if (portIndex == 1)
        {
            if (pAudioPcmMode->ePCMMode != OMX_AUDIO_PCMModeLinear)
            {
                DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "ePCMMode %d\n", pAudioPcmMode->ePCMMode);
                return OMX_ErrorBadParameter;
            }
            if (pAudioPcmMode->nBitPerSample != 16)
                return OMX_ErrorBadParameter;
            memcpy(&omx_audiodec_component_Private->pAudioPcmMode, pAudioPcmMode, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
            pProcData = omx_audiodec_component_Private->pProcfsDevData;
            if (pProcData)
            {
                pProcData->sSubDevPorts[1].nChannels = pAudioPcmMode->nChannels;
                pProcData->sSubDevPorts[1].nSamplingRate = pAudioPcmMode->nSamplingRate;
            }
        }
        else if (portIndex == 0)
        {
            if (pAudioPcmMode->ePCMMode != OMX_AUDIO_PCMModeALaw && pAudioPcmMode->ePCMMode != OMX_AUDIO_PCMModeMULaw)
            {
                DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "ePCMMode %d\n", pAudioPcmMode->ePCMMode);
                return OMX_ErrorBadParameter;
            }
            if (pAudioPcmMode->nBitPerSample != 8)
                return OMX_ErrorBadParameter;
            memcpy(&omx_audiodec_component_Private->pAudioG711, pAudioPcmMode, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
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
            DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, err);
            return err;
        }
        if (pAudioAmr->nPortIndex != 0)
            return OMX_ErrorBadPortIndex;
        if (pAudioAmr->nChannels != 1)
        {
            DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "AMR-NB/WB Support only Mono\n");
            return OMX_ErrorBadParameter;
        }
        if (pAudioAmr->eAMRBandMode > OMX_AUDIO_AMRBandModeNB7 ||
            (pAudioAmr->eAMRDTXMode != OMX_AUDIO_AMRDTXModeOff && pAudioAmr->eAMRFrameFormat != OMX_AUDIO_AMRFrameFormatConformance))
        {
            DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "only Support AMR-NB\n");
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
            DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "In %s AMR Band Mode %x Not Supported\n", __func__, pAudioAmr->eAMRBandMode);
            return OMX_ErrorBadParameter;
        }
        memcpy(&omx_audiodec_component_Private->pAudioAmr, pAudioAmr, sizeof(OMX_AUDIO_PARAM_AMRTYPE));
        break;
    case OMX_IndexParamAudioAdpcm:
        pAudioAdpcm = ComponentParameterStructure;
        portIndex = pAudioAdpcm->nPortIndex;
        err = omx_base_component_ParameterSanityCheck(hComponent, portIndex, pAudioAdpcm, sizeof(OMX_AUDIO_PARAM_ADPCMTYPE));
        if (err != OMX_ErrorNone)
        {
            DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, err);
            return err;
        }
        if (pAudioAdpcm->nChannels != 1 && pAudioAdpcm->nChannels != 2)
            return OMX_ErrorBadParameter;
        if (portIndex != 0)
            return OMX_ErrorBadPortIndex;
        memcpy(&omx_audiodec_component_Private->pAudioAdpcm, pAudioAdpcm, sizeof(OMX_AUDIO_PARAM_ADPCMTYPE));
        break;
    case OMX_IndexParamAudioG726:
        pAudioG726 = ComponentParameterStructure;
        portIndex = pAudioG726->nPortIndex;
        err = omx_base_component_ParameterSanityCheck(hComponent, portIndex, pAudioG726, sizeof(OMX_AUDIO_PARAM_G726TYPE));
        if (err != OMX_ErrorNone)
        {
            DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, err);
            return err;
        }
        if (pAudioG726->nChannels != 1)
            return OMX_ErrorBadParameter;
        if (portIndex != 0)
            return OMX_ErrorBadPortIndex;
        memcpy(&omx_audiodec_component_Private->pAudioG726, pAudioG726, sizeof(OMX_AUDIO_PARAM_G726TYPE));
        break;
    case OMX_IndexParamAudioOpus:
        pAudioOpus = ComponentParameterStructure;
        portIndex = pAudioOpus->nPortIndex;
        err = omx_base_component_ParameterSanityCheck(hComponent, portIndex, pAudioOpus, sizeof(OMX_AUDIO_PARAM_OPUSTYPE));
        if (err != OMX_ErrorNone)
        {
            DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, err);
            return err;
        }
        if (pAudioOpus->nChannels != 1 && pAudioOpus->nChannels != 2)
            return OMX_ErrorBadParameter;
        if (portIndex != 0)
            return OMX_ErrorBadPortIndex;
        memcpy(&omx_audiodec_component_Private->pAudioOpus, pAudioOpus, sizeof(OMX_AUDIO_PARAM_OPUSTYPE));
        break;
    case OMX_IndexParamStandardComponentRole:
        pComponentRole = ComponentParameterStructure;
        if (omx_audiodec_component_Private->state != OMX_StateLoaded && omx_audiodec_component_Private->state != OMX_StateWaitForResources)
        {
            DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "In %s Incorrect State=%x lineno=%d\n", __func__, omx_audiodec_component_Private->state, __LINE__);
            return OMX_ErrorIncorrectStateOperation;
        }
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_PARAM_COMPONENTROLETYPE));
        if (err != OMX_ErrorNone)
            return err;

        if (!strcmp((char *)pComponentRole->cRole, "audio_decoder.adpcm"))
        {
            if (ff_avcodec_find_decoder(AV_CODEC_ID_ADPCM_IMA_WAV) == NULL)
            {
                DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "Codec ID not found\n");
                return OMX_ErrorComponentNotFound;
            }
            omx_audiodec_component_Private->audio_coding_type = OMX_AUDIO_CodingADPCM;
        }
        else if (!strcmp((char *)pComponentRole->cRole, "audio_decoder.g726"))
        {
            if (ff_avcodec_find_decoder(AV_CODEC_ID_ADPCM_G726) == NULL)
            {
                DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "Codec ID not found\n");
                return OMX_ErrorComponentNotFound;
            }
            omx_audiodec_component_Private->audio_coding_type = OMX_AUDIO_CodingG726;
        }
        else if (!strcmp((char *)pComponentRole->cRole, "audio_decoder.g711"))
        {
            if (ff_avcodec_find_decoder(AV_CODEC_ID_PCM_ALAW) == NULL || ff_avcodec_find_decoder(AV_CODEC_ID_PCM_MULAW) == NULL)
            {
                DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "Codec ID not found\n");
                return OMX_ErrorComponentNotFound;
            }
            omx_audiodec_component_Private->audio_coding_type = OMX_AUDIO_CodingG711;
        }
        else if (!strcmp((char *)pComponentRole->cRole, "audio_decoder.amr"))
        {
            if (ff_avcodec_find_decoder(AV_CODEC_ID_AMR_NB) == NULL)
            {
                DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "Codec ID not found\n");
                return OMX_ErrorComponentNotFound;
            }
            omx_audiodec_component_Private->audio_coding_type = OMX_AUDIO_CodingAMR;
        }
        else if (!strcmp((char *)pComponentRole->cRole, "audio_decoder.opus"))
        {
            if (ff_avcodec_find_decoder(AV_CODEC_ID_OPUS) == NULL)
            {
                DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "Codec ID not found\n");
                return OMX_ErrorComponentNotFound;
            }
            omx_audiodec_component_Private->audio_coding_type = OMX_AUDIO_CodingOPUS;
        }
        else
        {
            return OMX_ErrorBadParameter;
        }
        omx_audiodec_component_SetInternalParameters(openmaxStandComp);
        break;
    default: /* Call the base component function */
        return omx_base_component_SetParameter(hComponent, nParamIndex, ComponentParameterStructure);
    }

    return OMX_ErrorNone;
}

/** this function gets the parameters regarding audio formats and index
 */
OMX_ERRORTYPE omx_audiodec_component_GetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure)
{
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_audiodec_component_PrivateType *omx_audiodec_component_Private = openmaxStandComp->pComponentPrivate;
    OMX_AUDIO_PARAM_PORTFORMATTYPE *pAudioPortFormat;
    OMX_AUDIO_PARAM_PCMMODETYPE *pAudioPcmMode;
    OMX_PARAM_COMPONENTROLETYPE *pComponentRole;
    omx_base_audio_PortType *port;
    OMX_ERRORTYPE err;

    DEBUG(ADEC_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    if (ComponentParameterStructure == NULL)
        return OMX_ErrorBadParameter;

    DEBUG(ADEC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "   Getting parameter %i\n", nParamIndex);

    /* Check which structure we are being fed and fill its header */
    switch (nParamIndex)
    {
    case OMX_IndexParamAudioInit:
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_PORT_PARAM_TYPE));
        if (err != OMX_ErrorNone)
            break;
        memcpy(ComponentParameterStructure, &omx_audiodec_component_Private->sPortTypesParam[OMX_PortDomainAudio], sizeof(OMX_PORT_PARAM_TYPE));
        break;
    case OMX_IndexParamAudioPortFormat:
        pAudioPortFormat = ComponentParameterStructure;
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_AUDIO_PARAM_PORTFORMATTYPE));
        if (err != OMX_ErrorNone)
            break;
        if (pAudioPortFormat->nPortIndex > 1)
            return OMX_ErrorBadPortIndex;
        port = (omx_base_audio_PortType *)omx_audiodec_component_Private->ports[pAudioPortFormat->nPortIndex];
        memcpy(pAudioPortFormat, &port->sAudioParam, sizeof(OMX_AUDIO_PARAM_PORTFORMATTYPE));
        break;
    case OMX_IndexParamAudioPcm:
        pAudioPcmMode = ComponentParameterStructure;
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
        if (err != OMX_ErrorNone)
            break;
        if (pAudioPcmMode->nPortIndex == 1)
            memcpy(pAudioPcmMode, &omx_audiodec_component_Private->pAudioPcmMode, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
        else
            memcpy(pAudioPcmMode, &omx_audiodec_component_Private->pAudioG711, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
        break;
    case OMX_IndexParamAudioAdpcm:
        if (((OMX_AUDIO_PARAM_ADPCMTYPE *)ComponentParameterStructure)->nPortIndex != 0)
            return OMX_ErrorBadPortIndex;
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_AUDIO_PARAM_ADPCMTYPE));
        if (err != OMX_ErrorNone)
            break;
        memcpy(ComponentParameterStructure, &omx_audiodec_component_Private->pAudioAdpcm, sizeof(OMX_AUDIO_PARAM_ADPCMTYPE));
        break;
    case OMX_IndexParamAudioG726:
        if (((OMX_AUDIO_PARAM_G726TYPE *)ComponentParameterStructure)->nPortIndex != 0)
            return OMX_ErrorBadPortIndex;
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_AUDIO_PARAM_G726TYPE));
        if (err != OMX_ErrorNone)
            break;
        memcpy(ComponentParameterStructure, &omx_audiodec_component_Private->pAudioG726, sizeof(OMX_AUDIO_PARAM_G726TYPE));
        break;
    case OMX_IndexParamAudioAmr:
        if (((OMX_AUDIO_PARAM_AMRTYPE *)ComponentParameterStructure)->nPortIndex != 0)
            return OMX_ErrorBadPortIndex;
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_AUDIO_PARAM_AMRTYPE));
        if (err != OMX_ErrorNone)
            break;
        memcpy(ComponentParameterStructure, &omx_audiodec_component_Private->pAudioAmr, sizeof(OMX_AUDIO_PARAM_AMRTYPE));
        break;
    case OMX_IndexParamAudioOpus:
        if (((OMX_AUDIO_PARAM_OPUSTYPE *)ComponentParameterStructure)->nPortIndex != 0)
            return OMX_ErrorBadPortIndex;
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_AUDIO_PARAM_OPUSTYPE));
        if (err != OMX_ErrorNone)
            break;
        memcpy(ComponentParameterStructure, &omx_audiodec_component_Private->pAudioOpus, sizeof(OMX_AUDIO_PARAM_OPUSTYPE));
        break;
    case OMX_IndexParamStandardComponentRole:
        pComponentRole = ComponentParameterStructure;
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_PARAM_COMPONENTROLETYPE));
        if (err != OMX_ErrorNone)
            break;
        switch (omx_audiodec_component_Private->audio_coding_type)
        {
        case OMX_AUDIO_CodingADPCM:
            strcpy((char *)pComponentRole->cRole, "audio_decoder.adpcm");
            break;
        case OMX_AUDIO_CodingG726:
            strcpy((char *)pComponentRole->cRole, "audio_decoder.g726");
            break;
        case OMX_AUDIO_CodingG711:
            strcpy((char *)pComponentRole->cRole, "audio_decoder.g711");
            break;
        case OMX_AUDIO_CodingAMR:
            strcpy((char *)pComponentRole->cRole, "audio_decoder.amr");
            break;
        case OMX_AUDIO_CodingOPUS:
            strcpy((char *)pComponentRole->cRole, "audio_decoder.opus");
            break;
        default:
            strcpy((char *)pComponentRole->cRole, "");
            break;
        }
        break;
    default: /* Call the base component function */
        return omx_base_component_GetParameter(hComponent, nParamIndex, ComponentParameterStructure);
    }

    DEBUG(ADEC_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s\n", __func__);

    return err;
}

/** message handling of audio decoder component
 */
OMX_ERRORTYPE omx_audiodec_component_MessageHandler(OMX_COMPONENTTYPE *openmaxStandComp, internalRequestMessageType *message)
{
    omx_audiodec_component_PrivateType *omx_audiodec_component_Private = openmaxStandComp->pComponentPrivate;
    OMX_STATETYPE eCurrentState = omx_audiodec_component_Private->state;
    OMX_ERRORTYPE err;

    DEBUG(ADEC_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    if (message->messageType == OMX_CommandStateSet)
    {
        if (message->messageParam == OMX_StateExecuting && omx_audiodec_component_Private->state == OMX_StateIdle)
        {
            omx_audiodec_component_Private->isFirstBuffer = 1;
        }
        else if (message->messageParam == OMX_StateIdle && omx_audiodec_component_Private->state == OMX_StateLoaded)
        {
            if (PORT_IS_TUNNELED(omx_audiodec_component_Private->ports[1]) && PORT_IS_ENABLED(omx_audiodec_component_Private->ports[1]))
            {
                omx_audiodec_component_Private->ports[1]->sPortParam.nBufferSize = PORT_BUFFER_SIZE;
                if (omx_audiodec_component_Private->pProcfsDevData)
                    omx_audiodec_component_Private->pProcfsDevData->sSubDevPorts[1].nBufferSize = PORT_BUFFER_SIZE;
            }
            err = omx_audiodec_component_Init(openmaxStandComp);
            if (err != OMX_ErrorNone)
            {
                DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "In %s Audio Decoder Init Failed Error=%x\n", __func__, err);
                return err;
            }
        }
        else if (message->messageParam == OMX_StateLoaded && omx_audiodec_component_Private->state == OMX_StateIdle)
        {
            err = omx_audiodec_component_Deinit(openmaxStandComp);
            if (err != OMX_ErrorNone)
            {
                DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "In %s Audio Decoder Deinit Failed Error=%x\n", __func__, err);
                return err;
            }
        }
    }
    else if (message->messageType == OMX_CommandPortEnable)
    {
        if (message->messageParam == 1 && PORT_IS_TUNNELED(omx_audiodec_component_Private->ports[1]))
        {
            omx_audiodec_component_Private->ports[1]->sPortParam.nBufferSize = PORT_BUFFER_SIZE;
            if (omx_audiodec_component_Private->pProcfsDevData)
                omx_audiodec_component_Private->pProcfsDevData->sSubDevPorts[1].nBufferSize = PORT_BUFFER_SIZE;
        }
    }

    /** Execute the base message handling */
    err = omx_base_component_MessageHandler(openmaxStandComp, message);

    if (message->messageType == OMX_CommandStateSet && message->messageParam == OMX_StateIdle &&
        eCurrentState == OMX_StateExecuting && omx_audiodec_component_Private->avcodecReady)
    {
        omx_audiodec_component_ffmpegLibDeInit(omx_audiodec_component_Private);
        omx_audiodec_component_Private->avcodecReady = OMX_FALSE;
    }

    DEBUG(ADEC_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s\n", __func__);

    return err;
}

OMX_ERRORTYPE omx_audiodec_component_ComponentRoleEnum(OMX_HANDLETYPE hComponent, OMX_U8 *cRole, OMX_U32 nIndex)
{
    DEBUG(ADEC_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    switch (nIndex)
    {
    case 0:
        strcpy((char *)cRole, "audio_decoder.adpcm");
        break;
    case 1:
        strcpy((char *)cRole, "audio_decoder.g726");
        break;
    case 2:
        strcpy((char *)cRole, "audio_decoder.g711");
        break;
    case 3:
        strcpy((char *)cRole, "audio_decoder.amr");
        break;
    case 4:
        strcpy((char *)cRole, "audio_decoder.opus");
        break;
    default:
        return OMX_ErrorUnsupportedIndex;
    }

    return OMX_ErrorNone;
}

void *omx_audiodec_component_BufferMgmtFunction(void *param)
{
    OMX_COMPONENTTYPE *openmaxStandComp = param;
    omx_audiodec_component_PrivateType *omx_audiodec_component_Private = openmaxStandComp->pComponentPrivate;
    omx_base_PortType *pInPort = omx_audiodec_component_Private->ports[OMX_BASE_FILTER_INPUTPORT_INDEX];
    omx_base_PortType *pOutPort = omx_audiodec_component_Private->ports[OMX_BASE_FILTER_OUTPUTPORT_INDEX];
    tsem_t *pInputSem = pInPort->pBufferSem;
    tsem_t *pOutputSem = pOutPort->pBufferSem;
    queue_t *pInputQueue = pInPort->pBufferQueue;
    queue_t *pOutputQueue = pOutPort->pBufferQueue;
    OMX_BUFFERHEADERTYPE *pOutputBuffer = NULL;
    OMX_BUFFERHEADERTYPE *pInputBuffer = NULL;
    OMX_BOOL isInputBufferNeeded = OMX_TRUE, isOutputBufferNeeded = OMX_TRUE;
    int inBufExchanged = 0, outBufExchanged = 0;

    omx_audiodec_component_Private->bellagioThreads->nThreadBufferMngtID = (long int)syscall(__NR_gettid);
    DEBUG(ADEC_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s of component %p\n", __func__, openmaxStandComp);
    DEBUG(ADEC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s the thread ID is %i\n", __func__, (int)omx_audiodec_component_Private->bellagioThreads->nThreadBufferMngtID);

    /* checks if the component is in a state able to receive buffers */
    while (omx_audiodec_component_Private->state == OMX_StateIdle || omx_audiodec_component_Private->state == OMX_StateExecuting || omx_audiodec_component_Private->state == OMX_StatePause ||
           omx_audiodec_component_Private->transientState == OMX_TransStateLoadedToIdle)
    {
        /* Wait till the ports are being flushed */
        pthread_mutex_lock(&omx_audiodec_component_Private->flush_mutex);
        while (PORT_IS_BEING_FLUSHED(pInPort) || PORT_IS_BEING_FLUSHED(pOutPort))
        {
            pthread_mutex_unlock(&omx_audiodec_component_Private->flush_mutex);

            DEBUG(ADEC_MESSAGES | DEB_LEV_FULL_SEQ, "In %s signaling flush all cond iE=%d,iF=%d,oE=%d,oF=%d iSemVal=%d,oSemval=%d\n",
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
                DEBUG(ADEC_MESSAGES | DEB_LEV_FULL_SEQ, "Ports are flushing,so returning output buffer\n");
            }

            if (isInputBufferNeeded == OMX_FALSE && PORT_IS_BEING_FLUSHED(pInPort))
            {
                pInPort->ReturnBufferFunction(pInPort, pInputBuffer);
                inBufExchanged--;
                pInputBuffer = NULL;
                isInputBufferNeeded = OMX_TRUE;
                DEBUG(ADEC_MESSAGES | DEB_LEV_FULL_SEQ, "Ports are flushing,so returning input buffer\n");
            }

            DEBUG(ADEC_MESSAGES | DEB_LEV_FULL_SEQ, "In %s signaling flush all cond iE=%d,iF=%d,oE=%d,oF=%d iSemVal=%d,oSemval=%d\n",
                  __func__, inBufExchanged, isInputBufferNeeded, outBufExchanged, isOutputBufferNeeded, pInputSem->semval, pOutputSem->semval);

            tsem_up(omx_audiodec_component_Private->flush_all_condition);
            tsem_down(omx_audiodec_component_Private->flush_condition);
            pthread_mutex_lock(&omx_audiodec_component_Private->flush_mutex);
        }
        pthread_mutex_unlock(&omx_audiodec_component_Private->flush_mutex);

        /* No buffer to process. So wait here */
        if ((isInputBufferNeeded == OMX_TRUE && pInputSem->semval == 0) &&
            (omx_audiodec_component_Private->state != OMX_StateLoaded && omx_audiodec_component_Private->state != OMX_StateInvalid))
        {
            /* Signalled from EmptyThisBuffer or FillThisBuffer or some thing else */
            DEBUG(ADEC_MESSAGES | DEB_LEV_FULL_SEQ, "In %s Waiting for next input buffer\n", __func__);
            tsem_down(omx_audiodec_component_Private->bMgmtSem);
        }
        if (omx_audiodec_component_Private->state == OMX_StateLoaded || omx_audiodec_component_Private->state == OMX_StateInvalid)
        {
            DEBUG(ADEC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s Buffer Management Thread is exiting\n", __func__);
            break;
        }
        if ((isOutputBufferNeeded == OMX_TRUE && pOutputSem->semval == 0) &&
            (omx_audiodec_component_Private->state != OMX_StateLoaded && omx_audiodec_component_Private->state != OMX_StateInvalid) &&
            !(PORT_IS_BEING_FLUSHED(pInPort) || PORT_IS_BEING_FLUSHED(pOutPort)))
        {
            DEBUG(ADEC_MESSAGES | DEB_LEV_FULL_SEQ, "In %s Waiting for next output buffer\n", __func__);
            tsem_down(omx_audiodec_component_Private->bMgmtSem);
        }
        if (omx_audiodec_component_Private->state == OMX_StateLoaded || omx_audiodec_component_Private->state == OMX_StateInvalid)
        {
            DEBUG(ADEC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s Buffer Management Thread is exiting\n", __func__);
            break;
        }

        if (pInputSem->semval > 0 && isInputBufferNeeded == OMX_TRUE)
        {
            DEBUG(ADEC_MESSAGES | DEB_LEV_FULL_SEQ, "Waiting for input buffer semval=%d in %s\n", pInputSem->semval, __func__);
            tsem_down(pInputSem);
            if (pInputQueue->nelem > 0)
            {
                inBufExchanged++;
                isInputBufferNeeded = OMX_FALSE;
                pInputBuffer = dequeue(pInputQueue);
                if (pInputBuffer == NULL)
                {
                    DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "Had NULL input buffer!!\n");
                    break;
                }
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
                    DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "Had NULL output buffer!! op is=%d,iq=%d\n", pOutputSem->semval, pOutputQueue->nelem);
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
                    omx_audiodec_component_Private->callbacks->EventHandler(openmaxStandComp, omx_audiodec_component_Private->callbackData, OMX_EventMark, 1, 0, pInputBuffer->pMarkData);
                }
                else
                {
                    /* If this is not the target component then pass the mark */
                    omx_audiodec_component_Private->pMark.hMarkTargetComponent = pInputBuffer->hMarkTargetComponent;
                    omx_audiodec_component_Private->pMark.pMarkData = pInputBuffer->pMarkData;
                }
                pInputBuffer->hMarkTargetComponent = NULL;
            }
        }

        if (isInputBufferNeeded == OMX_FALSE && isOutputBufferNeeded == OMX_FALSE)
        {
            if (omx_audiodec_component_Private->pMark.hMarkTargetComponent != NULL)
            {
                pOutputBuffer->hMarkTargetComponent = omx_audiodec_component_Private->pMark.hMarkTargetComponent;
                pOutputBuffer->pMarkData = omx_audiodec_component_Private->pMark.pMarkData;
                omx_audiodec_component_Private->pMark.hMarkTargetComponent = NULL;
                omx_audiodec_component_Private->pMark.pMarkData = NULL;
            }

            if ((pInputBuffer->nFlags & OMX_BUFFERFLAG_STARTTIME) == OMX_BUFFERFLAG_STARTTIME)
            {
                DEBUG(ADEC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "Detected  START TIME flag in the input buffer filled len=%d\n", (int)pInputBuffer->nFilledLen);
                pOutputBuffer->nFlags = pInputBuffer->nFlags;
                pInputBuffer->nFlags = 0;
            }

            if (omx_audiodec_component_Private->state == OMX_StateExecuting)
            {
                if (omx_audiodec_component_Private->BufferMgmtCallback && pInputBuffer->nFilledLen > 0)
                {
                    omx_audiodec_component_Private->BufferMgmtCallback(openmaxStandComp, pInputBuffer, pOutputBuffer);
                }
                else
                {
                    /* It no buffer management call back the explicitly consume input buffer */
                    pInputBuffer->nFilledLen = 0;
                }
            }
            else if (!(PORT_IS_BEING_FLUSHED(pInPort) || PORT_IS_BEING_FLUSHED(pOutPort)))
            {
                DEBUG(ADEC_MESSAGES | DEB_LEV_ERR, "In %s Received Buffer in non-Executing State(%x)\n", __func__, (int)omx_audiodec_component_Private->state);
            }
            else
            {
                pInputBuffer->nFilledLen = 0;
            }

            if ((pInputBuffer->nFlags & OMX_BUFFERFLAG_EOS) == OMX_BUFFERFLAG_EOS && pInputBuffer->nFilledLen == 0)
            {
                DEBUG(ADEC_MESSAGES | DEB_LEV_FULL_SEQ, "Detected EOS flags in input buffer filled len=%d\n", (int)pInputBuffer->nFilledLen);
                pOutputBuffer->nFlags = pInputBuffer->nFlags;
                pInputBuffer->nFlags = 0;
                omx_audiodec_component_Private->callbacks->EventHandler(openmaxStandComp, omx_audiodec_component_Private->callbackData, OMX_EventBufferFlag, 1, pOutputBuffer->nFlags, NULL);
                omx_audiodec_component_Private->bIsEOSReached = OMX_TRUE;
            }
            if (omx_audiodec_component_Private->state == OMX_StatePause && !(PORT_IS_BEING_FLUSHED(pInPort) || PORT_IS_BEING_FLUSHED(pOutPort)))
            {
                /* Waiting at paused state */
                tsem_wait(omx_audiodec_component_Private->bStateSem);
            }

            /* If EOS and Input buffer Filled Len Zero then Return output buffer immediately */
            if (pOutputBuffer->nFilledLen != 0 || (pOutputBuffer->nFlags & OMX_BUFFERFLAG_EOS) == OMX_BUFFERFLAG_EOS ||
                omx_audiodec_component_Private->bIsEOSReached == OMX_TRUE || (pOutputBuffer->nFlags & OMX_BUFFERFLAG_DATACORRUPT))
            {
                if (pOutputBuffer->nOffset != 0)
                {
                    pOutputBuffer->nFilledLen = pOutputBuffer->nOffset;
                    pOutputBuffer->nOffset = 0;
                }
                DEBUG(ADEC_MESSAGES | DEB_LEV_FULL_SEQ, "In %s return output buffer\n", __func__);
                pOutPort->ReturnBufferFunction(pOutPort, pOutputBuffer);
                outBufExchanged--;
                pOutputBuffer = NULL;
                isOutputBufferNeeded = OMX_TRUE;
            }
        }

        if (omx_audiodec_component_Private->state == OMX_StatePause && !(PORT_IS_BEING_FLUSHED(pInPort) || PORT_IS_BEING_FLUSHED(pOutPort)))
        {
            /* Waiting at paused state */
            tsem_wait(omx_audiodec_component_Private->bStateSem);
        }

        /* Input Buffer has been completely consumed. So, return input buffer */
        if (isInputBufferNeeded == OMX_FALSE && pInputBuffer->nFilledLen == 0)
        {
            DEBUG(ADEC_MESSAGES | DEB_LEV_FULL_SEQ, "In %s return input buffer\n", __func__);
            pInPort->ReturnBufferFunction(pInPort, pInputBuffer);
            inBufExchanged--;
            pInputBuffer = NULL;
            isInputBufferNeeded = OMX_TRUE;
        }
    }
    DEBUG(ADEC_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s of component %p\n", __func__, openmaxStandComp);

    return NULL;
}
