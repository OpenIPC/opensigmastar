/**
  src/omx_alsasrc_component.c

  OpenMAX ALSA source component. This component is an audio source that uses ALSA library.

  Copyright (C) 2007-2009 STMicroelectronics
  Copyright (C) 2007-2009 Nokia Corporation and/or its subsidiary(-ies)

  Changed for SigmaStar infinity3: tinyalsa, mixer controls, procfs entries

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

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tinyalsa/asoundlib.h"
#include "omxcore.h"
#include "omx_base_audio_port.h"
#include "omx_alsasrc_component.h"
#include "procfs.h"

/** Maximum Number of AlsaSrc Instance*/
#define MAX_COMPONENT_ALSASRC 1
#define HW_VOLUME_OFFSET 0x40
#define ALSASRC_BUFFER_SIZE 0x800
#define ALSASRC_ROLE "alsa.alsasrc"
#define MIC_CONFIG_FILE "/data/audio/mstar_mic.cfg"
#define ADC_LINE_IN 0
#define ADC_MIC 1
#define MAX_GAIN 7
#define MAX_PREGAIN 3
#define MUTE_COUNT 15

/** Number of AlsaSrc Instance*/
static OMX_U32 noAlsasrcInstance = 0;

static struct pcm_config capture_config = {
    .channels = 2,
    .rate = 16000,
    .period_size = 320,
    .period_count = 16,
    .format = PCM_FORMAT_S16_LE,
};

/* the first buffers after opening the device are silenced */
static int newPcm = 0;
static int muteCount = 0;

extern const char *OMX_ALSA_version;

OMX_ERRORTYPE omx_alsasrc_component_Destructor(OMX_COMPONENTTYPE *openmaxStandComp);
void omx_alsasrc_component_BufferMgmtCallback(OMX_COMPONENTTYPE *openmaxStandComp, OMX_BUFFERHEADERTYPE *outputbuffer);
OMX_ERRORTYPE omx_alsasrc_component_SetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure);
OMX_ERRORTYPE omx_alsasrc_component_GetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure);
OMX_ERRORTYPE omx_alsasrc_component_SetConfig(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nIndex, OMX_PTR pComponentConfigStructure);
OMX_ERRORTYPE omx_alsasrc_component_GetConfig(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nIndex, OMX_PTR pComponentConfigStructure);
OMX_ERRORTYPE omx_alsasrc_component_MessageHandler(OMX_COMPONENTTYPE *openmaxStandComp, internalRequestMessageType *message);

static void InitMmapedProcDeviceData(void *pMappedDevData)
{
    OMX_CONFIG_PROCFS_ALSASRC *pData = pMappedDevData;
    ALSASRC_PROCFS_PORTPARAM *sPortParam = &pData->sSubDevPorts;

    pData->bActive = OMX_TRUE;
    pData->nPeriodSize = capture_config.period_size;
    pData->nPeriodCount = capture_config.period_count;
    pData->bAbsTimeMode = OMX_FALSE;
    pData->nTimeBase = 0;
    pData->nTimeStamp = 0;
    pData->nSwVolume = 100;
    pData->nHwVolume = 0;
    pData->bMute = OMX_FALSE;
    sPortParam->nBufferCountActual = 2;
    sPortParam->nBufferSize = ALSASRC_BUFFER_SIZE;
    sPortParam->nChannels = capture_config.channels;
    sPortParam->nSamplingRate = capture_config.rate;
}

OMX_ERRORTYPE FormatAsrcProcDevice(MS_PROC_DEV hProcDev)
{
    OMX_ERRORTYPE err = OMX_ErrorNone;
    void *subDevPorts;

    subDevPorts = OMX_Procfs_CreateSubDevice(hProcDev, "oPort");
    if (subDevPorts == NULL)
    {
        return OMX_ErrorBadParameter;
    }
    OMX_Procfs_CreateAttribute(hProcDev, "Active", offsetof(OMX_CONFIG_PROCFS_ALSASRC, bActive), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hProcDev, "PeriodSize", offsetof(OMX_CONFIG_PROCFS_ALSASRC, nPeriodSize), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hProcDev, "PeriodCount", offsetof(OMX_CONFIG_PROCFS_ALSASRC, nPeriodCount), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hProcDev, "AbsTimeMode", offsetof(OMX_CONFIG_PROCFS_ALSASRC, bAbsTimeMode), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hProcDev, "TimeBase", offsetof(OMX_CONFIG_PROCFS_ALSASRC, nTimeBase), MS_PROC_ATTR_ULLONG);
    OMX_Procfs_CreateAttribute(hProcDev, "TimeStamp", offsetof(OMX_CONFIG_PROCFS_ALSASRC, nTimeStamp), MS_PROC_ATTR_ULLONG);
    OMX_Procfs_CreateAttribute(hProcDev, "SwVolume", offsetof(OMX_CONFIG_PROCFS_ALSASRC, nSwVolume), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hProcDev, "HwVolume", offsetof(OMX_CONFIG_PROCFS_ALSASRC, nHwVolume), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hProcDev, "Mute", offsetof(OMX_CONFIG_PROCFS_ALSASRC, bMute), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(subDevPorts, "BufferCount", offsetof(OMX_CONFIG_PROCFS_ALSASRC, sSubDevPorts.nBufferCountActual), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(subDevPorts, "MinBufferSize", offsetof(OMX_CONFIG_PROCFS_ALSASRC, sSubDevPorts.nBufferSize), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(subDevPorts, "Channels", offsetof(OMX_CONFIG_PROCFS_ALSASRC, sSubDevPorts.nChannels), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(subDevPorts, "SamplingRate", offsetof(OMX_CONFIG_PROCFS_ALSASRC, sSubDevPorts.nSamplingRate), MS_PROC_ATTR_UINT);
    return err;
}

/** The Constructor
 */
OMX_ERRORTYPE omx_alsasrc_component_Constructor(OMX_COMPONENTTYPE *openmaxStandComp, OMX_STRING cComponentName)
{
    int omxErr;
    omx_base_audio_PortType *pPort;
    omx_alsasrc_component_PrivateType *omx_alsasrc_component_Private;
    OMX_U32 i;
    FILE *fd;
    char cStr[50];
    char *pCh;
    OMX_U16 nADC;
    OMX_U16 nGain;

    DEBUG(ASRC_MESSAGES | DEFAULT_MESSAGES, "%s\n", OMX_ALSA_version);

    if (noAlsasrcInstance + 1 > MAX_COMPONENT_ALSASRC)
    {
        return OMX_ErrorInsufficientResources;
    }

    if (!openmaxStandComp->pComponentPrivate)
    {
        openmaxStandComp->pComponentPrivate = calloc(1, sizeof(omx_alsasrc_component_PrivateType));
        if (openmaxStandComp->pComponentPrivate == NULL)
        {
            return OMX_ErrorInsufficientResources;
        }
    }

    omx_alsasrc_component_Private = openmaxStandComp->pComponentPrivate;
    omx_alsasrc_component_Private->ports = NULL;

    omxErr = omx_base_source_Constructor(openmaxStandComp, cComponentName);
    if (omxErr != OMX_ErrorNone)
    {
        return OMX_ErrorInsufficientResources;
    }

    omx_alsasrc_component_Private->sPortTypesParam[OMX_PortDomainAudio].nStartPortNumber = 0;
    omx_alsasrc_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts = 1;

    /** Allocate Ports and call port constructor. */
    if (omx_alsasrc_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts && !omx_alsasrc_component_Private->ports)
    {
        omx_alsasrc_component_Private->ports = calloc(omx_alsasrc_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts, sizeof(omx_base_PortType *));
        if (!omx_alsasrc_component_Private->ports)
        {
            return OMX_ErrorInsufficientResources;
        }
        for (i = 0; i < omx_alsasrc_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts; i++)
        {
            omx_alsasrc_component_Private->ports[i] = calloc(1, sizeof(omx_base_audio_PortType));
            if (!omx_alsasrc_component_Private->ports[i])
            {
                return OMX_ErrorInsufficientResources;
            }
        }
    }
    else
    {
        return OMX_ErrorInvalidComponent;
    }

    base_audio_port_Constructor(openmaxStandComp, &omx_alsasrc_component_Private->ports[0], 0, OMX_FALSE);

    pPort = (omx_base_audio_PortType *)omx_alsasrc_component_Private->ports[OMX_BASE_SOURCE_OUTPUTPORT_INDEX];

    /** Domain specific section for the ports. */
    pPort->sPortParam.format.audio.eEncoding = OMX_AUDIO_CodingPCM;
    pPort->sPortParam.nBufferSize = ALSASRC_BUFFER_SIZE;

    omx_alsasrc_component_Private->BufferMgmtCallback = omx_alsasrc_component_BufferMgmtCallback;
    omx_alsasrc_component_Private->destructor = omx_alsasrc_component_Destructor;
    omx_alsasrc_component_Private->messageHandler = omx_alsasrc_component_MessageHandler;

    setHeader(&pPort->sAudioParam, sizeof(OMX_AUDIO_PARAM_PORTFORMATTYPE));
    pPort->sAudioParam.nPortIndex = 0;
    pPort->sAudioParam.nIndex = 0;
    pPort->sAudioParam.eEncoding = OMX_AUDIO_CodingPCM;

    /* OMX_AUDIO_PARAM_PCMMODETYPE */
    setHeader(&omx_alsasrc_component_Private->sPCMModeParam, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
    omx_alsasrc_component_Private->sPCMModeParam.nPortIndex = 0;
    omx_alsasrc_component_Private->sPCMModeParam.nChannels = 2;
    omx_alsasrc_component_Private->sPCMModeParam.eNumData = OMX_NumericalDataSigned;
    omx_alsasrc_component_Private->sPCMModeParam.eEndian = OMX_EndianLittle;
    omx_alsasrc_component_Private->sPCMModeParam.bInterleaved = OMX_TRUE;
    omx_alsasrc_component_Private->sPCMModeParam.nBitPerSample = 16;
    omx_alsasrc_component_Private->sPCMModeParam.nSamplingRate = 16000;
    omx_alsasrc_component_Private->sPCMModeParam.ePCMMode = OMX_AUDIO_PCMModeLinear;
    omx_alsasrc_component_Private->sPCMModeParam.eChannelMapping[0] = OMX_AUDIO_ChannelLF;
    omx_alsasrc_component_Private->sPCMModeParam.eChannelMapping[1] = OMX_AUDIO_ChannelRF;

    noAlsasrcInstance++;

    omx_alsasrc_component_Private->mixer = mixer_open(0);
    omx_alsasrc_component_Private->main_capture_mux = mixer_get_ctl_by_name(omx_alsasrc_component_Private->mixer, "Main Capture Mux");
    omx_alsasrc_component_Private->main_capture_volume = mixer_get_ctl_by_name(omx_alsasrc_component_Private->mixer, "Main Capture Volume");
    omx_alsasrc_component_Private->adc_mode = mixer_get_ctl_by_name(omx_alsasrc_component_Private->mixer, "ADC Mux");
    if (!omx_alsasrc_component_Private->adc_mode)
    {
        DEBUG(ASRC_MESSAGES | DEB_LEV_ERR, "mixer for ADC mode not found\n");
    }
    omx_alsasrc_component_Private->adc_gain = mixer_get_ctl_by_name(omx_alsasrc_component_Private->mixer, "LineIn Gain Level");
    if (!omx_alsasrc_component_Private->adc_gain)
    {
        DEBUG(ASRC_MESSAGES | DEB_LEV_ERR, "mixer for line-in gain not found\n");
    }
    omx_alsasrc_component_Private->mic_gain = mixer_get_ctl_by_name(omx_alsasrc_component_Private->mixer, "Mic Gain Level");
    if (!omx_alsasrc_component_Private->mic_gain)
    {
        DEBUG(ASRC_MESSAGES | DEB_LEV_ERR, "mixer for mic gain not found\n");
    }
    omx_alsasrc_component_Private->mic_pregain = mixer_get_ctl_by_name(omx_alsasrc_component_Private->mixer, "Mic PreGain Level");
    if (!omx_alsasrc_component_Private->mic_pregain)
    {
        DEBUG(ASRC_MESSAGES | DEB_LEV_ERR, "mixer for mic pregain not found\n");
    }

    fd = fopen(MIC_CONFIG_FILE, "rb");
    if (fd)
    {
        if (fgets(cStr, sizeof(cStr), fd))
        {
            pCh = strstr(cStr, "ADCMUX=");
            if (pCh)
            {
                nADC = atoi(pCh + strlen("ADCMUX="));
                if (nADC == ADC_LINE_IN || nADC == ADC_MIC)
                {
                    mixer_ctl_set_value(omx_alsasrc_component_Private->adc_mode, 0, nADC);
                    while (fgets(cStr, sizeof(cStr), fd))
                    {
                        pCh = strstr(cStr, "PREGAIN=");
                        if (pCh)
                        {
                            nGain = atoi(pCh + strlen("PREGAIN="));
                            if (nADC == ADC_MIC)
                            {
                                if (nGain <= MAX_PREGAIN)
                                {
                                    mixer_ctl_set_value(omx_alsasrc_component_Private->mic_pregain, 0, nGain);
                                }
                                else
                                {
                                    DEBUG(ASRC_MESSAGES | DEB_LEV_ERR, "PreGain %d not support\n", nGain);
                                }
                            }
                        }
                        else
                        {
                            pCh = strstr(cStr, "GAIN=");
                            if (pCh)
                            {
                                nGain = atoi(pCh + strlen("GAIN="));
                                if (nADC == ADC_LINE_IN)
                                {
                                    if (nGain <= MAX_GAIN)
                                    {
                                        mixer_ctl_set_value(omx_alsasrc_component_Private->adc_gain, 0, nGain);
                                    }
                                    else
                                    {
                                        DEBUG(ASRC_MESSAGES | DEB_LEV_ERR, "Gain %d not support\n", nGain);
                                    }
                                }
                                else if (nADC == ADC_MIC)
                                {
                                    if (nGain <= MAX_GAIN)
                                    {
                                        mixer_ctl_set_value(omx_alsasrc_component_Private->mic_gain, 0, nGain);
                                    }
                                    else
                                    {
                                        DEBUG(ASRC_MESSAGES | DEB_LEV_ERR, "Gain %d not support\n", nGain);
                                    }
                                }
                            }
                        }
                    }
                }
                else
                {
                    DEBUG(ASRC_MESSAGES | DEB_LEV_ERR, "ADC input %d not support\n", nADC);
                }
            }
        }
        fclose(fd);
    }

    openmaxStandComp->SetParameter = omx_alsasrc_component_SetParameter;
    openmaxStandComp->GetParameter = omx_alsasrc_component_GetParameter;
    openmaxStandComp->SetConfig = omx_alsasrc_component_SetConfig;
    openmaxStandComp->GetConfig = omx_alsasrc_component_GetConfig;

    /* Write in the default paramenters */
    omx_alsasrc_component_Private->AudioPCMConfigured = 0;
    omx_alsasrc_component_Private->mediaTimeBase = 0;
    omx_alsasrc_component_Private->mediaTimeOffset = 0;
    omx_alsasrc_component_Private->bAbsTimeMode = OMX_FALSE;
    omx_alsasrc_component_Private->masterGain = 100;
    omx_alsasrc_component_Private->bMute = OMX_FALSE;

    omx_alsasrc_component_Private->pProcfsDevData = OMX_Procfs_Init(openmaxStandComp, sizeof(OMX_CONFIG_PROCFS_ALSASRC), FormatAsrcProcDevice);
    if (omx_alsasrc_component_Private->pProcfsDevData)
    {
        InitMmapedProcDeviceData(omx_alsasrc_component_Private->pProcfsDevData);
    }

    if (!omx_alsasrc_component_Private->AudioPCMConfigured)
    {
        DEBUG(ASRC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "Configuring the PCM interface in the Init function\n");
        omxErr = omx_alsasrc_component_SetParameter(openmaxStandComp, OMX_IndexParamAudioPcm, &omx_alsasrc_component_Private->sPCMModeParam);
        if (omxErr != OMX_ErrorNone)
        {
            DEBUG(ASRC_MESSAGES | DEB_LEV_ERR, "In %s Error %08x\n", __func__, omxErr);
        }
    }

    return OMX_ErrorNone;
}

/** The Destructor
 */
OMX_ERRORTYPE omx_alsasrc_component_Destructor(OMX_COMPONENTTYPE *openmaxStandComp)
{
    omx_alsasrc_component_PrivateType *omx_alsasrc_component_Private = openmaxStandComp->pComponentPrivate;
    OMX_U32 i;

    if (omx_alsasrc_component_Private->mixer)
    {
        mixer_close(omx_alsasrc_component_Private->mixer);
        omx_alsasrc_component_Private->mixer = NULL;
    }
    if (omx_alsasrc_component_Private->pcm)
    {
        pcm_close(omx_alsasrc_component_Private->pcm);
        omx_alsasrc_component_Private->pcm = NULL;
    }

    /* frees port/s */
    if (omx_alsasrc_component_Private->ports)
    {
        for (i = 0; i < omx_alsasrc_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts; i++)
        {
            if (omx_alsasrc_component_Private->ports[i])
            {
                omx_alsasrc_component_Private->ports[i]->PortDestructor(omx_alsasrc_component_Private->ports[i]);
            }
        }
        free(omx_alsasrc_component_Private->ports);
        omx_alsasrc_component_Private->ports = NULL;
    }

    noAlsasrcInstance--;

    if (omx_alsasrc_component_Private->pProcfsDevData)
    {
        OMX_Procfs_Deinit(openmaxStandComp, omx_alsasrc_component_Private->pProcfsDevData);
    }

    return omx_base_source_Destructor(openmaxStandComp);
}

/**
 * This function captures one output buffer.
 */
void omx_alsasrc_component_BufferMgmtCallback(OMX_COMPONENTTYPE *openmaxStandComp, OMX_BUFFERHEADERTYPE *outputbuffer)
{
    OMX_U32 frameSize;
    OMX_U64 nTimeOffset;
    omx_alsasrc_component_PrivateType *omx_alsasrc_component_Private = openmaxStandComp->pComponentPrivate;

    frameSize = (omx_alsasrc_component_Private->sPCMModeParam.nChannels * omx_alsasrc_component_Private->sPCMModeParam.nBitPerSample) >> 3;
    DEBUG(ASRC_MESSAGES | DEB_LEV_FULL_SEQ, "    AlsaSrc Framesize=%u, chl=%d, sRate=%d, Output AllocLen=%d, FilledLen=%d \n",
          (int)frameSize, (int)omx_alsasrc_component_Private->sPCMModeParam.nChannels,
          (int)omx_alsasrc_component_Private->sPCMModeParam.nSamplingRate, (int)outputbuffer->nAllocLen, (int)outputbuffer->nFilledLen);

    if (outputbuffer->nAllocLen < frameSize)
    {
        DEBUG(ASRC_MESSAGES | DEB_LEV_ERR, "Ouch!! In %s input buffer filled len(%d) less than frame size(%d)\n", __func__, (int)outputbuffer->nFilledLen, (int)frameSize);
        return;
    }

    if (omx_alsasrc_component_Private->mediaTimeBase == 0)
    {
        omx_alsasrc_component_Private->mediaTimeBase = _OMX_GetSystemTime(1);
        omx_alsasrc_component_Private->mediaTimeOffset = 0;
        if (omx_alsasrc_component_Private->bAbsTimeMode)
        {
            omx_alsasrc_component_Private->mediaTimeOffset = omx_alsasrc_component_Private->mediaTimeBase;
        }
        if (omx_alsasrc_component_Private->pProcfsDevData)
        {
            omx_alsasrc_component_Private->pProcfsDevData->nTimeBase = omx_alsasrc_component_Private->mediaTimeBase;
        }
    }

    if (pcm_is_xrun(omx_alsasrc_component_Private->pcm))
    {
        if (omx_alsasrc_component_Private->bAbsTimeMode)
        {
            nTimeOffset = _OMX_GetSystemTime(1);
        }
        else
        {
            nTimeOffset = _OMX_GetSystemTime(1) - omx_alsasrc_component_Private->mediaTimeBase;
        }
        DEBUG(ASRC_MESSAGES | DEFAULT_MESSAGES, "    AlsaSrc overrun, timestamp recaculate from %lld to %lld\n", omx_alsasrc_component_Private->mediaTimeOffset, nTimeOffset);
        omx_alsasrc_component_Private->mediaTimeOffset = nTimeOffset;
    }

    outputbuffer->nTimeStamp = omx_alsasrc_component_Private->mediaTimeOffset;
    if (omx_alsasrc_component_Private->pProcfsDevData)
    {
        omx_alsasrc_component_Private->pProcfsDevData->nTimeStamp = omx_alsasrc_component_Private->mediaTimeOffset;
    }

    if (pcm_read(omx_alsasrc_component_Private->pcm, outputbuffer->pBuffer, outputbuffer->nAllocLen))
    {
        DEBUG(ASRC_MESSAGES | DEB_LEV_ERR, "pcm_read(): Error capturing sample\n");
        return;
    }

    if (omx_alsasrc_component_Private->bMute || newPcm == 1)
    {
        memset(outputbuffer->pBuffer, 0, outputbuffer->nAllocLen);
        muteCount++;
        if (muteCount >= MUTE_COUNT)
        {
            newPcm = 0;
        }
    }
    else if (omx_alsasrc_component_Private->masterGain != 100 && omx_alsasrc_component_Private->sPCMModeParam.nBitPerSample == 16)
    {
        int i;
        int sampleCount = outputbuffer->nAllocLen / 2;

        for (i = 0; i < sampleCount; i++)
        {
            ((OMX_S16 *)outputbuffer->pBuffer)[i] = ((OMX_S16 *)outputbuffer->pBuffer)[i] * (omx_alsasrc_component_Private->masterGain / 100);
        }
    }

    outputbuffer->nFilledLen = outputbuffer->nAllocLen;
    omx_alsasrc_component_Private->mediaTimeOffset += (OMX_U64)outputbuffer->nFilledLen * 1000000 / (omx_alsasrc_component_Private->sPCMModeParam.nSamplingRate * frameSize);
    DEBUG(ASRC_MESSAGES | DEB_LEV_FULL_SEQ, "    Data successfully got from ALSA. Length was %i, time %lld\n", (int)outputbuffer->nFilledLen, outputbuffer->nTimeStamp);
}

OMX_ERRORTYPE omx_alsasrc_component_SetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure)
{
    int omxErr = OMX_ErrorNone;
    OMX_AUDIO_PARAM_PORTFORMATTYPE *pAudioPortFormat;
    OMX_PARAM_COMPONENTROLETYPE *pComponentRole;
    OMX_AUDIO_CONFIG_ABSTIMEMODETYPE *pAbsTimeMode;
    OMX_U32 portIndex;
    OMX_PARAM_PORTDEFINITIONTYPE *pPortDef;
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_alsasrc_component_PrivateType *omx_alsasrc_component_Private = openmaxStandComp->pComponentPrivate;
    omx_base_audio_PortType *pPort = (omx_base_audio_PortType *)omx_alsasrc_component_Private->ports[OMX_BASE_SOURCE_OUTPUTPORT_INDEX];

    if (ComponentParameterStructure == NULL)
    {
        return OMX_ErrorBadParameter;
    }

    DEBUG(ASRC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "   Setting parameter %i\n", nParamIndex);

    switch (nParamIndex)
    {
    case OMX_IndexParamPortDefinition:
        pPortDef = ComponentParameterStructure;
        omxErr = omx_base_component_SetParameter(hComponent, nParamIndex, ComponentParameterStructure);
        if (omxErr == OMX_ErrorNone)
        {
            if (omx_alsasrc_component_Private->pProcfsDevData)
            {
                omx_alsasrc_component_Private->pProcfsDevData->sSubDevPorts.nBufferCountActual = pPortDef->nBufferCountActual;
                omx_alsasrc_component_Private->pProcfsDevData->sSubDevPorts.nBufferSize = pPortDef->nBufferSize;
            }
        }
        break;
    case OMX_IndexParamAudioPortFormat:
        pAudioPortFormat = ComponentParameterStructure;
        portIndex = pAudioPortFormat->nPortIndex;
        omxErr = omx_base_component_ParameterSanityCheck(hComponent, portIndex, pAudioPortFormat, sizeof(OMX_AUDIO_PARAM_PORTFORMATTYPE));
        if (omxErr != OMX_ErrorNone)
        {
            DEBUG(ASRC_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, omxErr);
            break;
        }
        if (portIndex < 1)
        {
            memcpy(&pPort->sAudioParam, pAudioPortFormat, sizeof(OMX_AUDIO_PARAM_PORTFORMATTYPE));
        }
        else
        {
            return OMX_ErrorBadPortIndex;
        }
        break;
    case OMX_IndexParamAudioPcm:
    {
        OMX_AUDIO_PARAM_PCMMODETYPE *sPCMModeParam = ComponentParameterStructure;

        portIndex = sPCMModeParam->nPortIndex;
        omxErr = omx_base_component_ParameterSanityCheck(hComponent, portIndex, sPCMModeParam, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
        if (omxErr != OMX_ErrorNone)
        {
            DEBUG(ASRC_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, omxErr);
            break;
        }
        omx_alsasrc_component_Private->AudioPCMConfigured = 1;
        if (sPCMModeParam->nPortIndex != omx_alsasrc_component_Private->sPCMModeParam.nPortIndex)
        {
            DEBUG(ASRC_MESSAGES | DEB_LEV_ERR, "Error setting input pPort index\n");
            omxErr = OMX_ErrorBadParameter;
            break;
        }

        DEBUG(ASRC_MESSAGES | DEB_LEV_PARAMS, "Debug: nCh=%d, sRate=%d, bIL=%x,ePCMMode=%x,bps=%d\n",
              (int)sPCMModeParam->nChannels, (int)sPCMModeParam->nSamplingRate, sPCMModeParam->bInterleaved,
              sPCMModeParam->ePCMMode, (int)sPCMModeParam->nBitPerSample);

        switch (sPCMModeParam->nSamplingRate)
        {
        case 8000:
            mixer_ctl_set_value(omx_alsasrc_component_Private->main_capture_mux, 0, 0);
            capture_config.period_size = 320;
            pPort->sPortParam.nBufferSize = sPCMModeParam->nChannels * 512;
            break;
        case 16000:
            mixer_ctl_set_value(omx_alsasrc_component_Private->main_capture_mux, 0, 1);
            capture_config.period_size = 640;
            pPort->sPortParam.nBufferSize = sPCMModeParam->nChannels * 1024;
            break;
        case 32000:
            mixer_ctl_set_value(omx_alsasrc_component_Private->main_capture_mux, 0, 2);
            capture_config.period_size = 1280;
            pPort->sPortParam.nBufferSize = sPCMModeParam->nChannels * 2048;
            break;
        default:
            DEBUG(ASRC_MESSAGES | DEB_LEV_ERR, "Error setting src sample rate\n");
            return OMX_ErrorBadParameter;
        }
        capture_config.rate = sPCMModeParam->nSamplingRate;
        switch (sPCMModeParam->nChannels)
        {
        case 1:
        case 2:
            capture_config.channels = sPCMModeParam->nChannels;
            break;
        default:
            DEBUG(ASRC_MESSAGES | DEB_LEV_ERR, "Error setting src channel count\n");
            return OMX_ErrorBadParameter;
        }
        if (sPCMModeParam->ePCMMode != OMX_AUDIO_PCMModeLinear)
        {
            DEBUG(ASRC_MESSAGES | DEB_LEV_ERR, "Error setting src PCM mode\n");
            return OMX_ErrorBadParameter;
        }
        if (sPCMModeParam->nBitPerSample != 16)
        {
            DEBUG(ASRC_MESSAGES | DEB_LEV_ERR, "Error setting src bit per sample\n");
            return OMX_ErrorBadParameter;
        }
        if (sPCMModeParam->eNumData != OMX_NumericalDataSigned)
        {
            DEBUG(ASRC_MESSAGES | DEB_LEV_ERR, "Error setting src num data\n");
            return OMX_ErrorBadParameter;
        }
        if (sPCMModeParam->eEndian != OMX_EndianLittle)
        {
            DEBUG(ASRC_MESSAGES | DEB_LEV_ERR, "Error setting src endia type\n");
            return OMX_ErrorBadParameter;
        }
        memcpy(&omx_alsasrc_component_Private->sPCMModeParam, ComponentParameterStructure, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
        if (omx_alsasrc_component_Private->pProcfsDevData)
        {
            omx_alsasrc_component_Private->pProcfsDevData->nPeriodSize = capture_config.period_size;
            omx_alsasrc_component_Private->pProcfsDevData->sSubDevPorts.nBufferSize = pPort->sPortParam.nBufferSize;
            omx_alsasrc_component_Private->pProcfsDevData->sSubDevPorts.nSamplingRate = capture_config.rate;
            omx_alsasrc_component_Private->pProcfsDevData->sSubDevPorts.nChannels = capture_config.channels;
        }
        break;
    }
    case OMX_IndexParamStandardComponentRole:
        pComponentRole = ComponentParameterStructure;
        if (omx_alsasrc_component_Private->state != OMX_StateLoaded && omx_alsasrc_component_Private->state != OMX_StateWaitForResources)
        {
            DEBUG(ASRC_MESSAGES | DEB_LEV_ERR, "In %s Incorrect State=%x lineno=%d\n", __func__, omx_alsasrc_component_Private->state, __LINE__);
            return OMX_ErrorIncorrectStateOperation;
        }
        if ((omxErr = checkHeader(ComponentParameterStructure, sizeof(OMX_PARAM_COMPONENTROLETYPE))) != OMX_ErrorNone)
        {
            break;
        }
        if (strcmp((char *)pComponentRole->cRole, ALSASRC_ROLE))
        {
            return OMX_ErrorBadParameter;
        }
        break;
    case OMX_IndexParamAudioAbsTimeMode:
        pAbsTimeMode = ComponentParameterStructure;
        if (omx_alsasrc_component_Private->state != OMX_StateLoaded && omx_alsasrc_component_Private->state != OMX_StateWaitForResources)
        {
            DEBUG(ASRC_MESSAGES | DEB_LEV_ERR, "In %s Incorrect State=%x lineno=%d\n", __func__, omx_alsasrc_component_Private->state, __LINE__);
            return OMX_ErrorIncorrectStateOperation;
        }
        if ((omxErr = checkHeader(ComponentParameterStructure, sizeof(OMX_AUDIO_CONFIG_ABSTIMEMODETYPE))) != OMX_ErrorNone)
        {
            break;
        }
        omx_alsasrc_component_Private->bAbsTimeMode = pAbsTimeMode->bAbsTimeMode;
        if (omx_alsasrc_component_Private->pProcfsDevData)
        {
            omx_alsasrc_component_Private->pProcfsDevData->bAbsTimeMode = omx_alsasrc_component_Private->bAbsTimeMode ? 1 : 0;
        }
        break;
    default:
        return omx_base_component_SetParameter(hComponent, nParamIndex, ComponentParameterStructure);
    }
    return omxErr;
}

OMX_ERRORTYPE omx_alsasrc_component_GetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure)
{
    OMX_AUDIO_PARAM_PORTFORMATTYPE *pAudioPortFormat;
    OMX_PARAM_COMPONENTROLETYPE *pComponentRole;
    OMX_AUDIO_CONFIG_ABSTIMEMODETYPE *pAbsTimeMode;
    OMX_ERRORTYPE err = OMX_ErrorNone;
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_alsasrc_component_PrivateType *omx_alsasrc_component_Private = openmaxStandComp->pComponentPrivate;
    omx_base_audio_PortType *pPort = (omx_base_audio_PortType *)omx_alsasrc_component_Private->ports[OMX_BASE_SOURCE_OUTPUTPORT_INDEX];

    if (ComponentParameterStructure == NULL)
    {
        return OMX_ErrorBadParameter;
    }
    DEBUG(ASRC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "   Getting parameter %i\n", nParamIndex);
    switch (nParamIndex)
    {
    case OMX_IndexParamAudioInit:
        if ((err = checkHeader(ComponentParameterStructure, sizeof(OMX_PORT_PARAM_TYPE))) != OMX_ErrorNone)
        {
            break;
        }
        memcpy(ComponentParameterStructure, &omx_alsasrc_component_Private->sPortTypesParam[OMX_PortDomainAudio], sizeof(OMX_PORT_PARAM_TYPE));
        break;
    case OMX_IndexParamAudioPortFormat:
        pAudioPortFormat = ComponentParameterStructure;
        if ((err = checkHeader(ComponentParameterStructure, sizeof(OMX_AUDIO_PARAM_PORTFORMATTYPE))) != OMX_ErrorNone)
        {
            break;
        }
        if (pAudioPortFormat->nPortIndex < 1)
        {
            memcpy(pAudioPortFormat, &pPort->sAudioParam, sizeof(OMX_AUDIO_PARAM_PORTFORMATTYPE));
        }
        else
        {
            return OMX_ErrorBadPortIndex;
        }
        break;
    case OMX_IndexParamAudioPcm:
        if (((OMX_AUDIO_PARAM_PCMMODETYPE *)ComponentParameterStructure)->nPortIndex != omx_alsasrc_component_Private->sPCMModeParam.nPortIndex)
        {
            return OMX_ErrorBadParameter;
        }
        if ((err = checkHeader(ComponentParameterStructure, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE))) != OMX_ErrorNone)
        {
            break;
        }
        memcpy(ComponentParameterStructure, &omx_alsasrc_component_Private->sPCMModeParam, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
        break;
    case OMX_IndexParamStandardComponentRole:
        pComponentRole = ComponentParameterStructure;
        if ((err = checkHeader(ComponentParameterStructure, sizeof(OMX_PARAM_COMPONENTROLETYPE))) != OMX_ErrorNone)
        {
            break;
        }
        strcpy((char *)pComponentRole->cRole, ALSASRC_ROLE);
        break;
    case OMX_IndexParamAudioAbsTimeMode:
        pAbsTimeMode = ComponentParameterStructure;
        if ((err = checkHeader(ComponentParameterStructure, sizeof(OMX_AUDIO_CONFIG_ABSTIMEMODETYPE))) != OMX_ErrorNone)
        {
            break;
        }
        pAbsTimeMode->bAbsTimeMode = omx_alsasrc_component_Private->bAbsTimeMode;
        break;
    default:
        return omx_base_component_GetParameter(hComponent, nParamIndex, ComponentParameterStructure);
    }
    return err;
}

OMX_ERRORTYPE omx_alsasrc_component_SetConfig(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nIndex, OMX_PTR pComponentConfigStructure)
{
    OMX_AUDIO_CONFIG_VOLUMETYPE *pVolume;
    OMX_AUDIO_CONFIG_MUTETYPE *pMute;
    OMX_AUDIO_CONFIG_ADCCONTROLTYPE *pAdc;
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_alsasrc_component_PrivateType *omx_alsasrc_component_Private = openmaxStandComp->pComponentPrivate;
    OMX_ERRORTYPE err = OMX_ErrorNone;

    DEBUG(ASRC_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for component %p\n", __func__, hComponent);
    DEBUG(ASRC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "   Setting Config 0x%x\n", nIndex);

    switch (nIndex)
    {
    case OMX_IndexConfigAudioVolume:
        pVolume = pComponentConfigStructure;
        if (pVolume->sVolume.nValue > 100)
        {
            err = OMX_ErrorBadParameter;
            break;
        }
        omx_alsasrc_component_Private->masterGain = pVolume->sVolume.nValue;
        if (omx_alsasrc_component_Private->pProcfsDevData)
        {
            omx_alsasrc_component_Private->pProcfsDevData->nSwVolume = omx_alsasrc_component_Private->masterGain;
        }
        break;
    case OMX_IndexConfigAudioMute:
        pMute = pComponentConfigStructure;
        omx_alsasrc_component_Private->bMute = pMute->bMute;
        if (omx_alsasrc_component_Private->pProcfsDevData)
        {
            omx_alsasrc_component_Private->pProcfsDevData->bMute = omx_alsasrc_component_Private->bMute ? 1 : 0;
        }
        break;
    case OMX_IndexConfigAudioHWVolume:
        pVolume = pComponentConfigStructure;
        DEBUG(ASRC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "   Setting HW Volume = %ld (db)\n", pVolume->sVolume.nValue);
        if (pVolume->sVolume.nValue + HW_VOLUME_OFFSET > mixer_ctl_get_range_max(omx_alsasrc_component_Private->main_capture_volume) ||
            pVolume->sVolume.nValue + HW_VOLUME_OFFSET < mixer_ctl_get_range_min(omx_alsasrc_component_Private->main_capture_volume))
        {
            err = OMX_ErrorBadParameter;
            break;
        }
        mixer_ctl_set_value(omx_alsasrc_component_Private->main_capture_volume, 0, pVolume->sVolume.nValue + HW_VOLUME_OFFSET);
        if (omx_alsasrc_component_Private->pProcfsDevData)
        {
            omx_alsasrc_component_Private->pProcfsDevData->nHwVolume = pVolume->sVolume.nValue;
        }
        break;
    case OMX_IndexConfigAudioAdcControl:
        pAdc = pComponentConfigStructure;
        if (pAdc->nMode == ADC_LINE_IN)
        {
            if (pAdc->nGain > MAX_GAIN)
            {
                DEBUG(ASRC_MESSAGES | DEB_LEV_ERR, "Gain %d not support\n", pAdc->nGain);
                return OMX_ErrorBadParameter;
            }
            mixer_ctl_set_value(omx_alsasrc_component_Private->adc_mode, 0, pAdc->nMode);
            mixer_ctl_set_value(omx_alsasrc_component_Private->adc_gain, 0, pAdc->nGain);
        }
        else if (pAdc->nMode == ADC_MIC)
        {
            if (pAdc->nPreGain > MAX_PREGAIN || pAdc->nGain > MAX_GAIN)
            {
                DEBUG(ASRC_MESSAGES | DEB_LEV_ERR, "PreGain %d or Gain %d not support\n", pAdc->nPreGain, pAdc->nGain);
                return OMX_ErrorBadParameter;
            }
            mixer_ctl_set_value(omx_alsasrc_component_Private->mic_pregain, 0, pAdc->nPreGain);
            mixer_ctl_set_value(omx_alsasrc_component_Private->adc_mode, 0, pAdc->nMode);
            mixer_ctl_set_value(omx_alsasrc_component_Private->mic_gain, 0, pAdc->nGain);
        }
        else
        {
            return OMX_ErrorBadParameter;
        }
        break;
    default:
        err = omx_base_component_SetConfig(hComponent, nIndex, pComponentConfigStructure);
    }

    DEBUG(ASRC_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s for component %p\n", __func__, hComponent);
    return err;
}

OMX_ERRORTYPE omx_alsasrc_component_GetConfig(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nIndex, OMX_PTR pComponentConfigStructure)
{
    OMX_AUDIO_CONFIG_VOLUMETYPE *pVolume;
    OMX_AUDIO_CONFIG_MUTETYPE *pMute;
    OMX_TIME_CONFIG_TIMESTAMPTYPE *sRefTimeStamp;
    OMX_AUDIO_CONFIG_ADCCONTROLTYPE *pAdc;
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_alsasrc_component_PrivateType *omx_alsasrc_component_Private = openmaxStandComp->pComponentPrivate;
    OMX_ERRORTYPE err = OMX_ErrorNone;

    DEBUG(ASRC_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for component %p\n", __func__, hComponent);
    DEBUG(ASRC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "   Getting Config 0x%x\n", nIndex);

    switch (nIndex)
    {
    case OMX_IndexConfigAudioVolume:
        pVolume = pComponentConfigStructure;
        setHeader(pVolume, sizeof(OMX_AUDIO_CONFIG_VOLUMETYPE));
        pVolume->sVolume.nValue = omx_alsasrc_component_Private->masterGain;
        pVolume->sVolume.nMin = 0;
        pVolume->sVolume.nMax = 100;
        pVolume->bLinear = OMX_TRUE;
        break;
    case OMX_IndexConfigAudioMute:
        pMute = pComponentConfigStructure;
        setHeader(pMute, sizeof(OMX_AUDIO_CONFIG_MUTETYPE));
        pMute->bMute = omx_alsasrc_component_Private->bMute;
        break;
    case OMX_IndexConfigTimeCurrentAudioReference:
        sRefTimeStamp = pComponentConfigStructure;
        setHeader(sRefTimeStamp, sizeof(OMX_TIME_CONFIG_TIMESTAMPTYPE));
        sRefTimeStamp->nTimestamp = omx_alsasrc_component_Private->mediaTimeBase;
        break;
    case OMX_IndexConfigAudioHWVolume:
        pVolume = pComponentConfigStructure;
        setHeader(pVolume, sizeof(OMX_AUDIO_CONFIG_VOLUMETYPE));
        pVolume->sVolume.nValue = mixer_ctl_get_value(omx_alsasrc_component_Private->main_capture_volume, 0) - HW_VOLUME_OFFSET;
        pVolume->sVolume.nMin = mixer_ctl_get_range_min(omx_alsasrc_component_Private->main_capture_volume) - HW_VOLUME_OFFSET;
        pVolume->sVolume.nMax = mixer_ctl_get_range_max(omx_alsasrc_component_Private->main_capture_volume) - HW_VOLUME_OFFSET;
        pVolume->bLinear = OMX_TRUE;
        DEBUG(ASRC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "   Getting HW Volume = %ld <range %ld->%ld> (db)\n", pVolume->sVolume.nValue, pVolume->sVolume.nMin, pVolume->sVolume.nMax);
        break;
    case OMX_IndexConfigAudioAdcControl:
        pAdc = pComponentConfigStructure;
        setHeader(pAdc, sizeof(OMX_AUDIO_CONFIG_ADCCONTROLTYPE));
        pAdc->nMode = mixer_ctl_get_value(omx_alsasrc_component_Private->adc_mode, 0);
        if (pAdc->nMode == ADC_LINE_IN)
        {
            pAdc->nGain = mixer_ctl_get_value(omx_alsasrc_component_Private->adc_gain, 0);
        }
        else
        {
            pAdc->nPreGain = mixer_ctl_get_value(omx_alsasrc_component_Private->mic_pregain, 0);
            pAdc->nGain = mixer_ctl_get_value(omx_alsasrc_component_Private->mic_gain, 0);
        }
        DEBUG(ASRC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "   Getting Mic configuration mode = %d, gain %d\n", pAdc->nMode, pAdc->nGain);
        break;
    default:
        err = omx_base_component_GetConfig(hComponent, nIndex, pComponentConfigStructure);
    }

    DEBUG(ASRC_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s for component %p\n", __func__, hComponent);
    return err;
}

OMX_ERRORTYPE omx_alsasrc_component_MessageHandler(OMX_COMPONENTTYPE *openmaxStandComp, internalRequestMessageType *message)
{
    omx_alsasrc_component_PrivateType *omx_alsasrc_component_Private = openmaxStandComp->pComponentPrivate;
    OMX_ERRORTYPE err;
    OMX_STATETYPE oldState = omx_alsasrc_component_Private->state;

    DEBUG(ASRC_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    if (message->messageType == OMX_CommandStateSet)
    {
        if (message->messageParam == OMX_StateIdle && oldState == OMX_StateLoaded)
        {
            if (PORT_IS_ENABLED(omx_alsasrc_component_Private->ports[OMX_BASE_SOURCE_OUTPUTPORT_INDEX]))
            {
                omx_alsasrc_component_Private->pcm = pcm_open(0, 0, PCM_IN, &capture_config);
                if (!omx_alsasrc_component_Private->pcm || !pcm_is_ready(omx_alsasrc_component_Private->pcm))
                {
                    DEBUG(ASRC_MESSAGES | DEB_LEV_ERR, "Unable to open PCM device (%s)\n", pcm_get_error(omx_alsasrc_component_Private->pcm));
                    return OMX_ErrorHardware;
                }
                newPcm = 1;
                muteCount = 0;
            }
        }
        else if ((message->messageParam == OMX_StateLoaded && oldState == OMX_StateIdle) || message->messageParam == OMX_StateInvalid)
        {
            if (omx_alsasrc_component_Private->pcm)
            {
                pcm_close(omx_alsasrc_component_Private->pcm);
                omx_alsasrc_component_Private->pcm = NULL;
            }
        }
    }
    else if (message->messageType == OMX_CommandPortEnable)
    {
        omx_alsasrc_component_Private->pcm = pcm_open(0, 0, PCM_IN, &capture_config);
        if (!omx_alsasrc_component_Private->pcm || !pcm_is_ready(omx_alsasrc_component_Private->pcm))
        {
            DEBUG(ASRC_MESSAGES | DEB_LEV_ERR, "Unable to open PCM device (%s)\n", pcm_get_error(omx_alsasrc_component_Private->pcm));
            return OMX_ErrorHardware;
        }
        newPcm = 1;
        muteCount = 0;
    }

    err = omx_base_component_MessageHandler(openmaxStandComp, message);

    /* Only now: until the port is flushed the buffer thread may be in the PCM functions. */
    if (message->messageType == OMX_CommandPortDisable && omx_alsasrc_component_Private->pcm)
    {
        pcm_close(omx_alsasrc_component_Private->pcm);
        omx_alsasrc_component_Private->pcm = NULL;
    }

    if (message->messageType == OMX_CommandStateSet)
    {
        if (message->messageParam == OMX_StateIdle && oldState == OMX_StateExecuting)
        {
            omx_alsasrc_component_Private->mediaTimeBase = 0;
            omx_alsasrc_component_Private->mediaTimeOffset = 0;
        }
    }
    return err;
}
