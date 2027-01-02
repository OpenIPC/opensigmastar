/**
  src/omx_alsasink_component.c

  OpenMAX ALSA sink component. This component is an audio sink that uses ALSA library.

  Copyright (C) 2007-2009 STMicroelectronics
  Copyright (C) 2007-2009 Nokia Corporation and/or its subsidiary(-ies).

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
#include <stdlib.h>
#include <string.h>
#include "tinyalsa/asoundlib.h"
#include "omxcore.h"
#include "omx_base_audio_port.h"
#include "omx_base_clock_port.h"
#include "omx_alsasink_component.h"
#include "procfs.h"

/** Maximum Number of AlsaSink Instance*/
#define MAX_COMPONENT_ALSASINK 1
#define HW_VOLUME_OFFSET 0x40
#define ALSASINK_BUFFER_SIZE 0x500
#define ALSASINK_ROLE "alsa.alsasink"

/** Number of AlsaSink Instance*/
static OMX_U32 noAlsasinkInstance = 0;

static struct pcm_config playback_config = {
    .channels = 2,
    .rate = 44100,
    .period_size = 4096,
    .period_count = 4,
    .format = PCM_FORMAT_S16_LE,
};

extern const char *OMX_ALSA_version;

OMX_ERRORTYPE omx_alsasink_component_Destructor(OMX_COMPONENTTYPE *openmaxStandComp);
void omx_alsasink_component_BufferMgmtCallback(OMX_COMPONENTTYPE *openmaxStandComp, OMX_BUFFERHEADERTYPE *inputbuffer);
OMX_ERRORTYPE omx_alsasink_component_SetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure);
OMX_ERRORTYPE omx_alsasink_component_GetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure);
OMX_ERRORTYPE omx_alsasink_component_SetConfig(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nIndex, OMX_PTR pComponentConfigStructure);
OMX_ERRORTYPE omx_alsasink_component_GetConfig(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nIndex, OMX_PTR pComponentConfigStructure);
OMX_ERRORTYPE omx_alsasink_component_MessageHandler(OMX_COMPONENTTYPE *openmaxStandComp, internalRequestMessageType *message);
OMX_ERRORTYPE omx_alsasink_component_port_SendBufferFunction(omx_base_PortType *openmaxStandPort, OMX_BUFFERHEADERTYPE *pBuffer);
OMX_BOOL omx_alsasink_component_ClockPortHandleFunction(omx_alsasink_component_PrivateType *omx_alsasink_component_Private, OMX_BUFFERHEADERTYPE *inputbuffer);
OMX_ERRORTYPE omx_alsasink_component_port_FlushProcessingBuffers(omx_base_PortType *openmaxStandPort);

static void InitMmapedProcDeviceData(void *pMappedDevData)
{
    OMX_CONFIG_PROCFS_ALSASINK *pData = pMappedDevData;
    ALSASINK_PROCFS_PORTPARAM *sPortParam = &pData->sSubDevPorts;

    pData->bActive = OMX_TRUE;
    pData->nPeriodSize = playback_config.period_size;
    pData->nPeriodCount = playback_config.period_count;
    pData->nStartThreshold = playback_config.start_threshold;
    pData->nFrameCount = 0;
    pData->nSwVolume = 100;
    pData->nHwVolume = 0;
    pData->bMute = OMX_FALSE;
    sPortParam->nBufferCountActual = 2;
    sPortParam->nBufferSize = 0x2000;
    sPortParam->nChannels = playback_config.channels;
    sPortParam->nSamplingRate = playback_config.rate;
}

OMX_ERRORTYPE FormatAsinkProcDevice(MS_PROC_DEV hProcDev)
{
    OMX_ERRORTYPE err = OMX_ErrorNone;
    void *subDevPorts;

    subDevPorts = OMX_Procfs_CreateSubDevice(hProcDev, "iPort");
    if (subDevPorts == NULL)
    {
        return OMX_ErrorBadParameter;
    }
    OMX_Procfs_CreateAttribute(hProcDev, "Active", offsetof(OMX_CONFIG_PROCFS_ALSASINK, bActive), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hProcDev, "PeriodSize", offsetof(OMX_CONFIG_PROCFS_ALSASINK, nPeriodSize), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hProcDev, "PeriodCount", offsetof(OMX_CONFIG_PROCFS_ALSASINK, nPeriodCount), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hProcDev, "StartThres", offsetof(OMX_CONFIG_PROCFS_ALSASINK, nStartThreshold), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hProcDev, "FrameCount", offsetof(OMX_CONFIG_PROCFS_ALSASINK, nFrameCount), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hProcDev, "SwVolume", offsetof(OMX_CONFIG_PROCFS_ALSASINK, nSwVolume), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hProcDev, "HwVolume", offsetof(OMX_CONFIG_PROCFS_ALSASINK, nHwVolume), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hProcDev, "Mute", offsetof(OMX_CONFIG_PROCFS_ALSASINK, bMute), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(subDevPorts, "BufferCount", offsetof(OMX_CONFIG_PROCFS_ALSASINK, sSubDevPorts.nBufferCountActual), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(subDevPorts, "MinBufferSize", offsetof(OMX_CONFIG_PROCFS_ALSASINK, sSubDevPorts.nBufferSize), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(subDevPorts, "Channels", offsetof(OMX_CONFIG_PROCFS_ALSASINK, sSubDevPorts.nChannels), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(subDevPorts, "SamplingRate", offsetof(OMX_CONFIG_PROCFS_ALSASINK, sSubDevPorts.nSamplingRate), MS_PROC_ATTR_UINT);
    return err;
}

/** The Constructor
 */
OMX_ERRORTYPE omx_alsasink_component_Constructor(OMX_COMPONENTTYPE *openmaxStandComp, OMX_STRING cComponentName)
{
    int omxErr;
    omx_base_audio_PortType *pPort;
    omx_alsasink_component_PrivateType *omx_alsasink_component_Private;

    DEBUG(ASIN_MESSAGES | DEFAULT_MESSAGES, "%s\n", OMX_ALSA_version);

    if (noAlsasinkInstance + 1 > MAX_COMPONENT_ALSASINK)
    {
        return OMX_ErrorInsufficientResources;
    }

    if (!openmaxStandComp->pComponentPrivate)
    {
        openmaxStandComp->pComponentPrivate = calloc(1, sizeof(omx_alsasink_component_PrivateType));
        if (openmaxStandComp->pComponentPrivate == NULL)
        {
            return OMX_ErrorInsufficientResources;
        }
    }

    omx_alsasink_component_Private = openmaxStandComp->pComponentPrivate;
    omx_alsasink_component_Private->ports = NULL;

    omxErr = omx_base_sink_Constructor(openmaxStandComp, cComponentName);
    if (omxErr != OMX_ErrorNone)
    {
        return OMX_ErrorInsufficientResources;
    }

    omx_alsasink_component_Private->sPortTypesParam[OMX_PortDomainAudio].nStartPortNumber = 0;
    omx_alsasink_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts = 1;

    if ((omx_alsasink_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts +
         omx_alsasink_component_Private->sPortTypesParam[OMX_PortDomainOther].nPorts) && !omx_alsasink_component_Private->ports)
    {
        omx_alsasink_component_Private->ports = calloc((omx_alsasink_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts +
            omx_alsasink_component_Private->sPortTypesParam[OMX_PortDomainOther].nPorts), sizeof(omx_base_PortType *));
        if (!omx_alsasink_component_Private->ports)
        {
            return OMX_ErrorInsufficientResources;
        }
        omx_alsasink_component_Private->ports[0] = calloc(1, sizeof(omx_base_audio_PortType));
        if (!omx_alsasink_component_Private->ports[0])
        {
            return OMX_ErrorInsufficientResources;
        }
        base_audio_port_Constructor(openmaxStandComp, &omx_alsasink_component_Private->ports[0], 0, OMX_TRUE);
    }
    else
    {
        return OMX_ErrorInvalidComponent;
    }

    pPort = (omx_base_audio_PortType *)omx_alsasink_component_Private->ports[OMX_BASE_SINK_INPUTPORT_INDEX];

    /** Domain specific section for the ports. */
    pPort->sPortParam.format.audio.eEncoding = OMX_AUDIO_CodingPCM;
    pPort->sPortParam.nBufferSize = ALSASINK_BUFFER_SIZE;

    omx_alsasink_component_Private->BufferMgmtCallback = omx_alsasink_component_BufferMgmtCallback;
    omx_alsasink_component_Private->destructor = omx_alsasink_component_Destructor;
    omx_alsasink_component_Private->messageHandler = omx_alsasink_component_MessageHandler;

    setHeader(&pPort->sAudioParam, sizeof(OMX_AUDIO_PARAM_PORTFORMATTYPE));
    pPort->sAudioParam.nPortIndex = 0;
    pPort->sAudioParam.nIndex = 0;
    pPort->sAudioParam.eEncoding = OMX_AUDIO_CodingPCM;

    /* OMX_AUDIO_PARAM_PCMMODETYPE */
    setHeader(&omx_alsasink_component_Private->sPCMModeParam, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
    omx_alsasink_component_Private->sPCMModeParam.nPortIndex = 0;
    omx_alsasink_component_Private->sPCMModeParam.nChannels = 2;
    omx_alsasink_component_Private->sPCMModeParam.eNumData = OMX_NumericalDataSigned;
    omx_alsasink_component_Private->sPCMModeParam.eEndian = OMX_EndianLittle;
    omx_alsasink_component_Private->sPCMModeParam.bInterleaved = OMX_TRUE;
    omx_alsasink_component_Private->sPCMModeParam.nBitPerSample = 16;
    omx_alsasink_component_Private->sPCMModeParam.nSamplingRate = 44100;
    omx_alsasink_component_Private->sPCMModeParam.ePCMMode = OMX_AUDIO_PCMModeLinear;
    omx_alsasink_component_Private->sPCMModeParam.eChannelMapping[0] = OMX_AUDIO_ChannelLF;
    omx_alsasink_component_Private->sPCMModeParam.eChannelMapping[1] = OMX_AUDIO_ChannelRF;

    noAlsasinkInstance++;

    omx_alsasink_component_Private->mediaTimeBase = 0;
    omx_alsasink_component_Private->mixer = mixer_open(0);
    omx_alsasink_component_Private->main_playback_volume = mixer_get_ctl_by_name(omx_alsasink_component_Private->mixer, "Main Playback Volume");

    openmaxStandComp->SetParameter = omx_alsasink_component_SetParameter;
    openmaxStandComp->GetParameter = omx_alsasink_component_GetParameter;
    openmaxStandComp->SetConfig = omx_alsasink_component_SetConfig;
    openmaxStandComp->GetConfig = omx_alsasink_component_GetConfig;

    /* Write in the default paramenters */
    omx_alsasink_component_Private->AudioPCMConfigured = 0;
    omx_alsasink_component_Private->eState = OMX_TIME_ClockStateStopped;
    omx_alsasink_component_Private->xScale = 1 << 16;
    omx_alsasink_component_Private->masterGain = 100;
    omx_alsasink_component_Private->bMute = OMX_FALSE;

    omx_alsasink_component_Private->pProcfsDevData = OMX_Procfs_Init(openmaxStandComp, sizeof(OMX_CONFIG_PROCFS_ALSASINK), FormatAsinkProcDevice);
    if (omx_alsasink_component_Private->pProcfsDevData)
    {
        InitMmapedProcDeviceData(omx_alsasink_component_Private->pProcfsDevData);
    }

    if (!omx_alsasink_component_Private->AudioPCMConfigured)
    {
        DEBUG(ASIN_MESSAGES | DEB_LEV_SIMPLE_SEQ, "Configuring the PCM interface in the Init function\n");
        omxErr = omx_alsasink_component_SetParameter(openmaxStandComp, OMX_IndexParamAudioPcm, &omx_alsasink_component_Private->sPCMModeParam);
        if (omxErr != OMX_ErrorNone)
        {
            DEBUG(ASIN_MESSAGES | DEB_LEV_ERR, "In %s Error %08x\n", __func__, omxErr);
        }
    }

    return OMX_ErrorNone;
}

/** The Destructor
 */
OMX_ERRORTYPE omx_alsasink_component_Destructor(OMX_COMPONENTTYPE *openmaxStandComp)
{
    omx_alsasink_component_PrivateType *omx_alsasink_component_Private = openmaxStandComp->pComponentPrivate;
    OMX_U32 i;

    DEBUG(ASIN_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    if (omx_alsasink_component_Private->mixer)
    {
        mixer_close(omx_alsasink_component_Private->mixer);
        omx_alsasink_component_Private->mixer = NULL;
    }
    if (omx_alsasink_component_Private->pcm)
    {
        pcm_close(omx_alsasink_component_Private->pcm);
        omx_alsasink_component_Private->pcm = NULL;
    }

    /* frees port/s */
    if (omx_alsasink_component_Private->ports)
    {
        for (i = 0; i < (omx_alsasink_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts +
                         omx_alsasink_component_Private->sPortTypesParam[OMX_PortDomainOther].nPorts); i++)
        {
            if (omx_alsasink_component_Private->ports[i])
            {
                omx_alsasink_component_Private->ports[i]->PortDestructor(omx_alsasink_component_Private->ports[i]);
            }
        }
        free(omx_alsasink_component_Private->ports);
        omx_alsasink_component_Private->ports = NULL;
    }

    noAlsasinkInstance--;

    if (omx_alsasink_component_Private->pProcfsDevData)
    {
        OMX_Procfs_Deinit(openmaxStandComp, omx_alsasink_component_Private->pProcfsDevData);
    }

    return omx_base_sink_Destructor(openmaxStandComp);
}

OMX_ERRORTYPE omx_alsasink_component_port_SendBufferFunction(omx_base_PortType *openmaxStandPort, OMX_BUFFERHEADERTYPE* pBuffer) {

  OMX_ERRORTYPE                   err;
  OMX_U32                         portIndex;
  OMX_COMPONENTTYPE*              omxComponent = openmaxStandPort->standCompContainer;
  omx_base_component_PrivateType* omx_base_component_Private = (omx_base_component_PrivateType*)omxComponent->pComponentPrivate;
  OMX_BOOL                        SendFrame;
  omx_base_clock_PortType*        pClockPort;
  int                             errQue;

  portIndex = (openmaxStandPort->sPortParam.eDir == OMX_DirInput)?pBuffer->nInputPortIndex:pBuffer->nOutputPortIndex;
  DEBUG(ASIN_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s portIndex %lu\n", __func__, portIndex);

  if (portIndex != openmaxStandPort->sPortParam.nPortIndex) {
    DEBUG(ASIN_MESSAGES | DEB_LEV_ERR, "In %s: wrong port for this operation portIndex=%d port->portIndex=%d\n",
           __func__, (int)portIndex, (int)openmaxStandPort->sPortParam.nPortIndex);
    return OMX_ErrorBadPortIndex;
  }

  if(omx_base_component_Private->state == OMX_StateInvalid) {
    DEBUG(ASIN_MESSAGES | DEB_LEV_ERR, "In %s: we are in OMX_StateInvalid\n", __func__);
    return OMX_ErrorInvalidState;
  }

  if(omx_base_component_Private->state != OMX_StateExecuting &&
    omx_base_component_Private->state != OMX_StatePause &&
    omx_base_component_Private->state != OMX_StateIdle) {
    DEBUG(ASIN_MESSAGES | DEB_LEV_ERR, "In %s: we are not in executing/paused/idle state, but in %d\n", __func__, omx_base_component_Private->state);
    return OMX_ErrorIncorrectStateOperation;
  }
  if (!PORT_IS_ENABLED(openmaxStandPort) || (PORT_IS_BEING_DISABLED(openmaxStandPort) && !PORT_IS_TUNNELED_N_BUFFER_SUPPLIER(openmaxStandPort)) ||
      (omx_base_component_Private->transientState == OMX_TransStateExecutingToIdle &&
      (PORT_IS_TUNNELED(openmaxStandPort) && !PORT_IS_BUFFER_SUPPLIER(openmaxStandPort)))) {
    DEBUG(ASIN_MESSAGES | DEB_LEV_ERR, "In %s: Port %d is disabled comp = %s \n", __func__, (int)portIndex,omx_base_component_Private->name);
    return OMX_ErrorIncorrectStateOperation;
  }

  if ((err = checkHeader(pBuffer, sizeof(OMX_BUFFERHEADERTYPE))) != OMX_ErrorNone) {
    DEBUG(ASIN_MESSAGES | DEB_LEV_ERR, "In %s: received wrong buffer header on input port\n", __func__);
    return err;
  }

  pClockPort  = (omx_base_clock_PortType*)omx_base_component_Private->ports[OMX_BASE_SINK_CLOCKPORT_INDEX];
  if(PORT_IS_TUNNELED(pClockPort) && !PORT_IS_BEING_FLUSHED(openmaxStandPort) &&
      (omx_base_component_Private->transientState != OMX_TransStateExecutingToIdle) &&
      ((pBuffer->nFlags & OMX_BUFFERFLAG_EOS) != OMX_BUFFERFLAG_EOS)){
    SendFrame = omx_alsasink_component_ClockPortHandleFunction((omx_alsasink_component_PrivateType*)omx_base_component_Private, pBuffer);
    /* drop the frame */
    if(!SendFrame) pBuffer->nFilledLen=0;
  }

  /* And notify the buffer management thread we have a fresh new buffer to manage */
  if(!PORT_IS_BEING_FLUSHED(openmaxStandPort) && !(PORT_IS_BEING_DISABLED(openmaxStandPort) && PORT_IS_TUNNELED_N_BUFFER_SUPPLIER(openmaxStandPort))){
      errQue = queue(openmaxStandPort->pBufferQueue, pBuffer);
      if (errQue) {
        /* /TODO the queue is full. This can be handled in a fine way with
         * some retrials, or other checking. For the moment this is a critical error
         * and simply causes the failure of this call
         */
        return OMX_ErrorInsufficientResources;
      }
      tsem_up(openmaxStandPort->pBufferSem);
      DEBUG(ASIN_MESSAGES | DEB_LEV_PARAMS, "In %s Signalling bMgmtSem Port Index=%d\n",__func__, (int)portIndex);
      tsem_up(omx_base_component_Private->bMgmtSem);
  }else if(PORT_IS_BUFFER_SUPPLIER(openmaxStandPort)){
      DEBUG(ASIN_MESSAGES | DEB_LEV_FULL_SEQ, "In %s: Comp %s received io:%d buffer\n",
        __func__,omx_base_component_Private->name,(int)openmaxStandPort->sPortParam.nPortIndex);
      errQue = queue(openmaxStandPort->pBufferQueue, pBuffer);
      if (errQue) {
        /* /TODO the queue is full. This can be handled in a fine way with
         * some retrials, or other checking. For the moment this is a critical error
         * and simply causes the failure of this call
         */
        return OMX_ErrorInsufficientResources;
      }
      tsem_up(openmaxStandPort->pBufferSem);
  }
  else { // If port being flushed and not tunneled then return error
    DEBUG(ASIN_MESSAGES | DEB_LEV_FULL_SEQ, "In %s \n", __func__);
    return OMX_ErrorIncorrectStateOperation;
  }
  return OMX_ErrorNone;
}

OMX_BOOL omx_alsasink_component_ClockPortHandleFunction(omx_alsasink_component_PrivateType* omx_alsasink_component_Private, OMX_BUFFERHEADERTYPE* inputbuffer){
  omx_base_clock_PortType*            pClockPort;
  OMX_BUFFERHEADERTYPE*               clockBuffer;
  OMX_TIME_MEDIATIMETYPE*             pMediaTime;
  OMX_HANDLETYPE                      hclkComponent;
  OMX_TIME_CONFIG_TIMESTAMPTYPE       sClientTimeStamp;
  OMX_ERRORTYPE                       err;
  OMX_BOOL                            SendFrame=OMX_TRUE;
  omx_base_audio_PortType             *pAudioPort;

  int static                          count=0; //frame counter

  pClockPort    = (omx_base_clock_PortType*)omx_alsasink_component_Private->ports[OMX_BASE_SINK_CLOCKPORT_INDEX];
  pAudioPort    = (omx_base_audio_PortType *) omx_alsasink_component_Private->ports[OMX_BASE_SINK_INPUTPORT_INDEX];
  hclkComponent = pClockPort->hTunneledComponent;
  setHeader(&pClockPort->sMediaTimeRequest, sizeof(OMX_TIME_CONFIG_MEDIATIMEREQUESTTYPE));

  /* if  first time stamp is received then notify the clock component */
  if((inputbuffer->nFlags & OMX_BUFFERFLAG_STARTTIME) == OMX_BUFFERFLAG_STARTTIME) {
    DEBUG(ASIN_MESSAGES | DEB_LEV_FULL_SEQ,"In %s  first time stamp = %llx \n", __func__,inputbuffer->nTimeStamp);
    inputbuffer->nFlags = 0;
    hclkComponent = pClockPort->hTunneledComponent;
    setHeader(&sClientTimeStamp, sizeof(OMX_TIME_CONFIG_TIMESTAMPTYPE));
    sClientTimeStamp.nPortIndex = pClockPort->nTunneledPort;
    sClientTimeStamp.nTimestamp = inputbuffer->nTimeStamp;
    err = OMX_SetConfig(hclkComponent, OMX_IndexConfigTimeClientStartTime, &sClientTimeStamp);
    if(err!=OMX_ErrorNone) {
      DEBUG(ASIN_MESSAGES | DEB_LEV_ERR,"Error %08x In OMX_SetConfig in func=%s \n",err,__func__);
    }

    if(!PORT_IS_BEING_FLUSHED(pAudioPort) && !PORT_IS_BEING_FLUSHED(pClockPort)) {
      tsem_down(pClockPort->pBufferSem); /* wait for state change notification from clock src*/

      /* update the clock state and clock scale info into the alsa sink private data */
      if(pClockPort->pBufferQueue->nelem > 0) {
        clockBuffer = dequeue(pClockPort->pBufferQueue);
        pMediaTime  = (OMX_TIME_MEDIATIMETYPE*)clockBuffer->pBuffer;
        omx_alsasink_component_Private->eState = pMediaTime->eState;
        omx_alsasink_component_Private->xScale = pMediaTime->xScale;
        pClockPort->ReturnBufferFunction((omx_base_PortType*)pClockPort,clockBuffer);
      }
    }
  }

  /* do not send the data to alsa and return back, if the clock is not running or the scale is anything but 1*/
  if(!(omx_alsasink_component_Private->eState==OMX_TIME_ClockStateRunning  && (omx_alsasink_component_Private->xScale>>16)==1)){
    inputbuffer->nFilledLen=0;
    SendFrame = OMX_FALSE;
    return SendFrame;
  }

  /* check for any scale change information from the clock component */
  if(pClockPort->pBufferSem->semval>0){
    tsem_down(pClockPort->pBufferSem);
    if(pClockPort->pBufferQueue->nelem > 0) {
      clockBuffer = dequeue(pClockPort->pBufferQueue);
      pMediaTime  = (OMX_TIME_MEDIATIMETYPE*)clockBuffer->pBuffer;
      if(pMediaTime->eUpdateType==OMX_TIME_UpdateScaleChanged) {
       if((pMediaTime->xScale>>16)==1){ /* check with Q16 format only */
             /* rebase the clock time base when turning to normal play mode*/
          hclkComponent = pClockPort->hTunneledComponent;
          setHeader(&sClientTimeStamp, sizeof(OMX_TIME_CONFIG_TIMESTAMPTYPE));
          sClientTimeStamp.nPortIndex = pClockPort->nTunneledPort;
          sClientTimeStamp.nTimestamp = inputbuffer->nTimeStamp;
          err = OMX_SetConfig(hclkComponent, OMX_IndexConfigTimeCurrentAudioReference, &sClientTimeStamp);
          if(err!=OMX_ErrorNone) {
            DEBUG(ASIN_MESSAGES | DEB_LEV_ERR,"Error %08x In OMX_SetConfig in func=%s \n",err,__func__);
          }
       }
       omx_alsasink_component_Private->xScale = pMediaTime->xScale;
      }
      pClockPort->ReturnBufferFunction((omx_base_PortType*)pClockPort,clockBuffer);
    }
  }

  count++;
  if(count==15) { //send request for every 15th frame
    count=0;
    /* requesting for the timestamp for the data delivery */
    if(!PORT_IS_BEING_FLUSHED(pAudioPort) && !PORT_IS_BEING_FLUSHED(pClockPort)&&
        omx_alsasink_component_Private->transientState != OMX_TransStateExecutingToIdle) {
      pClockPort->sMediaTimeRequest.nOffset         = 100; /*set the requested offset */
      pClockPort->sMediaTimeRequest.nPortIndex      = pClockPort->nTunneledPort;
      pClockPort->sMediaTimeRequest.pClientPrivate  = NULL; /* fill the appropriate value */
      pClockPort->sMediaTimeRequest.nMediaTimestamp = inputbuffer->nTimeStamp;
      err = OMX_SetConfig(hclkComponent, OMX_IndexConfigTimeMediaTimeRequest, &pClockPort->sMediaTimeRequest);
      if(err!=OMX_ErrorNone) {
       DEBUG(ASIN_MESSAGES | DEB_LEV_ERR,"Error %08x In OMX_SetConfig in func=%s \n",err,__func__);
      }
      if(!PORT_IS_BEING_FLUSHED(pAudioPort) && !PORT_IS_BEING_FLUSHED(pClockPort) &&
        omx_alsasink_component_Private->transientState != OMX_TransStateExecutingToIdle) {
        tsem_down(pClockPort->pBufferSem); /* wait for the request fullfillment */
        if(pClockPort->pBufferQueue->nelem > 0) {
          clockBuffer = dequeue(pClockPort->pBufferQueue);
          pMediaTime  = (OMX_TIME_MEDIATIMETYPE*)clockBuffer->pBuffer;
          if(pMediaTime->eUpdateType==OMX_TIME_UpdateScaleChanged) {
            omx_alsasink_component_Private->xScale = pMediaTime->xScale;
          }
          if(pMediaTime->eUpdateType==OMX_TIME_UpdateRequestFulfillment) {
            if((pMediaTime->nOffset)>0) {
              SendFrame = OMX_TRUE; /* as offset is >0 send the data to the device */
            }
            else {
              SendFrame = OMX_FALSE; /* as offset is <0 do not send the data to the device */
            }
          }
          pClockPort->ReturnBufferFunction((omx_base_PortType*)pClockPort,clockBuffer);
        }
      }
    }
  }

  return(SendFrame);
}

/** @brief Releases buffers under processing.
 * This function must be implemented in the derived classes, for the
 * specific processing
 */
OMX_ERRORTYPE omx_alsasink_component_port_FlushProcessingBuffers(omx_base_PortType *openmaxStandPort) {
  omx_base_component_PrivateType* omx_base_component_Private;
  omx_alsasink_component_PrivateType* omx_alsasink_component_Private;
  OMX_BUFFERHEADERTYPE* pBuffer;
  omx_base_clock_PortType               *pClockPort;
  int errQue;

  DEBUG(ASIN_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);
  omx_base_component_Private        = (omx_base_component_PrivateType*)openmaxStandPort->standCompContainer->pComponentPrivate;
  omx_alsasink_component_Private  = ( omx_alsasink_component_PrivateType*) omx_base_component_Private;

  pClockPort    = (omx_base_clock_PortType*) omx_alsasink_component_Private->ports[OMX_BASE_SINK_CLOCKPORT_INDEX];

  if(openmaxStandPort->sPortParam.eDomain!=OMX_PortDomainOther) { /* clock buffers not used in the clients buffer managment function */
    pthread_mutex_lock(&omx_base_component_Private->flush_mutex);
    openmaxStandPort->bIsPortFlushed=OMX_TRUE;
    /*Signal the buffer management thread of port flush,if it is waiting for buffers*/
    if(omx_base_component_Private->bMgmtSem->semval==0) {
      tsem_up(omx_base_component_Private->bMgmtSem);
    }

    if(omx_base_component_Private->state==OMX_StatePause ) {
      /*Waiting at paused state*/
      tsem_signal(omx_base_component_Private->bStateSem);
    }
    DEBUG(ASIN_MESSAGES | DEB_LEV_FULL_SEQ, "In %s waiting for flush all condition port index =%d\n", __func__,(int)openmaxStandPort->sPortParam.nPortIndex);
    /* Wait until flush is completed */
    pthread_mutex_unlock(&omx_base_component_Private->flush_mutex);

    /*Dummy signal to clock port*/
    if(pClockPort->pBufferSem->semval == 0) {
      tsem_up(pClockPort->pBufferSem);
      tsem_reset(pClockPort->pBufferSem);
    }
    tsem_down(omx_base_component_Private->flush_all_condition);
  }

  tsem_reset(omx_base_component_Private->bMgmtSem);

  /* Flush all the buffers not under processing */
  while (openmaxStandPort->pBufferSem->semval > 0) {
    DEBUG(ASIN_MESSAGES | DEB_LEV_FULL_SEQ, "In %s TFlag=%x Flusing Port=%d,Semval=%d Qelem=%d\n",
    __func__,(int)openmaxStandPort->nTunnelFlags,(int)openmaxStandPort->sPortParam.nPortIndex,
    (int)openmaxStandPort->pBufferSem->semval,(int)openmaxStandPort->pBufferQueue->nelem);

    tsem_down(openmaxStandPort->pBufferSem);
    pBuffer = dequeue(openmaxStandPort->pBufferQueue);
    if (PORT_IS_TUNNELED(openmaxStandPort) && !PORT_IS_BUFFER_SUPPLIER(openmaxStandPort)) {
      DEBUG(ASIN_MESSAGES | DEB_LEV_FULL_SEQ, "In %s: Comp %s is returning io:%d buffer\n",
        __func__,omx_base_component_Private->name,(int)openmaxStandPort->sPortParam.nPortIndex);
      if (openmaxStandPort->sPortParam.eDir == OMX_DirInput) {
        ((OMX_COMPONENTTYPE*)(openmaxStandPort->hTunneledComponent))->FillThisBuffer(openmaxStandPort->hTunneledComponent, pBuffer);
      } else {
        ((OMX_COMPONENTTYPE*)(openmaxStandPort->hTunneledComponent))->EmptyThisBuffer(openmaxStandPort->hTunneledComponent, pBuffer);
      }
    } else if (PORT_IS_TUNNELED_N_BUFFER_SUPPLIER(openmaxStandPort)) {
        errQue = queue(openmaxStandPort->pBufferQueue,pBuffer);
        if (errQue) {
          /* /TODO the queue is full. This can be handled in a fine way with
           * some retrials, or other checking. For the moment this is a critical error
           * and simply causes the failure of this call
           */
          return OMX_ErrorInsufficientResources;
        }
    } else {
      (*(openmaxStandPort->BufferProcessedCallback))(
        openmaxStandPort->standCompContainer,
        omx_base_component_Private->callbackData,
        pBuffer);
    }
  }
  /*Port is tunneled and supplier and didn't received all it's buffer then wait for the buffers*/
  if (PORT_IS_TUNNELED_N_BUFFER_SUPPLIER(openmaxStandPort)) {
    while(openmaxStandPort->pBufferQueue->nelem!= openmaxStandPort->nNumAssignedBuffers){
      tsem_down(openmaxStandPort->pBufferSem);
      DEBUG(ASIN_MESSAGES | DEB_LEV_PARAMS, "In %s Got a buffer qelem=%d\n",__func__,openmaxStandPort->pBufferQueue->nelem);
    }
    tsem_reset(openmaxStandPort->pBufferSem);
  }

  pthread_mutex_lock(&omx_base_component_Private->flush_mutex);
  openmaxStandPort->bIsPortFlushed=OMX_FALSE;
  pthread_mutex_unlock(&omx_base_component_Private->flush_mutex);

  tsem_up(omx_base_component_Private->flush_condition);

  DEBUG(ASIN_MESSAGES | DEB_LEV_FULL_SEQ, "Out %s Port Index=%d bIsPortFlushed=%d Component %s\n", __func__,
    (int)openmaxStandPort->sPortParam.nPortIndex,(int)openmaxStandPort->bIsPortFlushed,omx_base_component_Private->name);

  DEBUG(ASIN_MESSAGES | DEB_LEV_PARAMS, "In %s TFlag=%x Qelem=%d BSem=%d bMgmtsem=%d component=%s\n", __func__,
    (int)openmaxStandPort->nTunnelFlags,
    (int)openmaxStandPort->pBufferQueue->nelem,
    (int)openmaxStandPort->pBufferSem->semval,
    (int)omx_base_component_Private->bMgmtSem->semval,
    omx_base_component_Private->name);

  DEBUG(ASIN_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s Port Index=%d\n", __func__,(int)openmaxStandPort->sPortParam.nPortIndex);

  return OMX_ErrorNone;
}

/**
 * This function plays the input buffer. When fully consumed it returns.
 */
void omx_alsasink_component_BufferMgmtCallback(OMX_COMPONENTTYPE *openmaxStandComp, OMX_BUFFERHEADERTYPE *inputbuffer)
{
    OMX_U32 frameSize;
    omx_alsasink_component_PrivateType *omx_alsasink_component_Private = openmaxStandComp->pComponentPrivate;

    frameSize = (omx_alsasink_component_Private->sPCMModeParam.nChannels * omx_alsasink_component_Private->sPCMModeParam.nBitPerSample) >> 3;
    DEBUG(ASIN_MESSAGES | DEB_LEV_FULL_SEQ, "    AlsaSink Framesize=%u, chl=%d, sRate=%d, Input AllocLen=%d, FilledLen=%d \n",
          (int)frameSize, (int)omx_alsasink_component_Private->sPCMModeParam.nChannels,
          (int)omx_alsasink_component_Private->sPCMModeParam.nSamplingRate, (int)inputbuffer->nAllocLen, (int)inputbuffer->nFilledLen);

    if (inputbuffer->nFilledLen < frameSize)
    {
        DEBUG(ASIN_MESSAGES | DEB_LEV_ERR, "Ouch!! In %s input buffer filled len(%d) less than frame size(%d)\n", __func__, (int)inputbuffer->nFilledLen, (int)frameSize);
        inputbuffer->nFilledLen = 0;
        return;
    }
    if (inputbuffer->nFilledLen % frameSize)
    {
        DEBUG(ASIN_MESSAGES | DEB_LEV_ERR, "Ouch!! In %s input buffer filled len(%d) is not the multiple of frame size(%d)\n", __func__, (int)inputbuffer->nFilledLen, (int)frameSize);
    }

    if (omx_alsasink_component_Private->mediaTimeBase == 0)
    {
        omx_alsasink_component_Private->mediaTimeBase = _OMX_GetSystemTime(1);
        DEBUG(ASIN_MESSAGES | DEFAULT_MESSAGES, "    AlsaSink , new timestamp begining %lld\n", omx_alsasink_component_Private->mediaTimeBase);
    }
    if (pcm_is_xrun(omx_alsasink_component_Private->pcm))
    {
        omx_alsasink_component_Private->mediaTimeBase = _OMX_GetSystemTime(1);
        DEBUG(ASIN_MESSAGES | DEFAULT_MESSAGES, "    AlsaSink , new timestamp begining %lld\n", omx_alsasink_component_Private->mediaTimeBase);
    }

    if (omx_alsasink_component_Private->bMute)
    {
        memset(inputbuffer->pBuffer, 0, inputbuffer->nFilledLen);
    }
    else if (omx_alsasink_component_Private->masterGain != 100 && omx_alsasink_component_Private->sPCMModeParam.nBitPerSample == 16)
    {
        int i;
        int sampleCount = inputbuffer->nFilledLen / 2;

        for (i = 0; i < sampleCount; i++)
        {
            ((OMX_S16 *)inputbuffer->pBuffer)[i] = ((OMX_S16 *)inputbuffer->pBuffer)[i] * (omx_alsasink_component_Private->masterGain / 100);
        }
    }

    if (pcm_write(omx_alsasink_component_Private->pcm, inputbuffer->pBuffer, inputbuffer->nFilledLen))
    {
        DEBUG(ASIN_MESSAGES | DEB_LEV_ERR, "pcm_write(): Error playing sample\n");
        return;
    }

    inputbuffer->nFilledLen = 0;
    if (omx_alsasink_component_Private->pProcfsDevData)
    {
        omx_alsasink_component_Private->pProcfsDevData->nFrameCount++;
    }
    DEBUG(ASIN_MESSAGES | DEB_LEV_FULL_SEQ, "    Data successfully sent to ALSA. Length was %i\n", (int)inputbuffer->nFilledLen);
}

OMX_ERRORTYPE omx_alsasink_component_SetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure)
{
    int omxErr = OMX_ErrorNone;
    OMX_AUDIO_PARAM_PORTFORMATTYPE *pAudioPortFormat;
    OMX_PARAM_COMPONENTROLETYPE *pComponentRole;
    OMX_U32 portIndex;
    OMX_PARAM_PORTDEFINITIONTYPE *pPortDef;
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_alsasink_component_PrivateType *omx_alsasink_component_Private = openmaxStandComp->pComponentPrivate;
    omx_base_audio_PortType *pPort = (omx_base_audio_PortType *)omx_alsasink_component_Private->ports[OMX_BASE_SINK_INPUTPORT_INDEX];

    if (ComponentParameterStructure == NULL)
    {
        return OMX_ErrorBadParameter;
    }

    DEBUG(ASIN_MESSAGES | DEB_LEV_SIMPLE_SEQ, "   Setting parameter %i\n", nParamIndex);

    switch (nParamIndex)
    {
    case OMX_IndexParamPortDefinition:
        pPortDef = ComponentParameterStructure;
        omxErr = omx_base_component_SetParameter(hComponent, nParamIndex, ComponentParameterStructure);
        if (omxErr == OMX_ErrorNone)
        {
            pPort->sPortParam.nBufferSize = pPortDef->nBufferSize;
            if (omx_alsasink_component_Private->pProcfsDevData)
            {
                omx_alsasink_component_Private->pProcfsDevData->sSubDevPorts.nBufferCountActual = pPortDef->nBufferCountActual;
                omx_alsasink_component_Private->pProcfsDevData->sSubDevPorts.nBufferSize = pPortDef->nBufferSize;
            }
        }
        break;
    case OMX_IndexParamAudioPortFormat:
        pAudioPortFormat = ComponentParameterStructure;
        portIndex = pAudioPortFormat->nPortIndex;
        omxErr = omx_base_component_ParameterSanityCheck(hComponent, portIndex, pAudioPortFormat, sizeof(OMX_AUDIO_PARAM_PORTFORMATTYPE));
        if (omxErr != OMX_ErrorNone)
        {
            DEBUG(ASIN_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, omxErr);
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
            DEBUG(ASIN_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, omxErr);
            break;
        }
        omx_alsasink_component_Private->AudioPCMConfigured = 1;
        if (sPCMModeParam->nPortIndex != omx_alsasink_component_Private->sPCMModeParam.nPortIndex)
        {
            DEBUG(ASIN_MESSAGES | DEB_LEV_ERR, "Error setting input pPort index\n");
            omxErr = OMX_ErrorBadParameter;
            break;
        }

        DEBUG(ASIN_MESSAGES | DEB_LEV_PARAMS, "ch=%d, SampeRate=%d, bitPerSample %i, signed=%i, little endian=%i\n",
              (int)sPCMModeParam->nChannels, (int)sPCMModeParam->nSamplingRate, (int)sPCMModeParam->nBitPerSample,
              (int)sPCMModeParam->eNumData == OMX_NumericalDataSigned, (int)sPCMModeParam->eEndian == OMX_EndianLittle);

        switch (sPCMModeParam->nSamplingRate)
        {
        case 8000:
            playback_config.start_threshold = 640;
            playback_config.period_size = 1024;
            break;
        case 16000:
            playback_config.start_threshold = 1280;
            playback_config.period_size = 2048;
            break;
        case 32000:
            playback_config.start_threshold = 2560;
            playback_config.period_size = 4096;
            break;
        case 44100:
            playback_config.start_threshold = 3840;
            playback_config.period_size = 6144;
            break;
        case 48000:
            playback_config.start_threshold = 3840;
            playback_config.period_size = 6144;
            break;
        default:
            DEBUG(ASIN_MESSAGES | DEB_LEV_ERR, "Error setting sink sample rate\n");
            return OMX_ErrorBadParameter;
        }
        playback_config.rate = sPCMModeParam->nSamplingRate;
        if (sPCMModeParam->ePCMMode != OMX_AUDIO_PCMModeLinear)
        {
            DEBUG(ASIN_MESSAGES | DEB_LEV_ERR, "Error setting sink PCM mode\n");
            return OMX_ErrorBadParameter;
        }
        if (sPCMModeParam->nBitPerSample != 16)
        {
            DEBUG(ASIN_MESSAGES | DEB_LEV_ERR, "Error setting sink bit per sample\n");
            return OMX_ErrorBadParameter;
        }
        if (sPCMModeParam->eNumData != OMX_NumericalDataSigned)
        {
            DEBUG(ASIN_MESSAGES | DEB_LEV_ERR, "Error setting sink num data\n");
            return OMX_ErrorBadParameter;
        }
        if (sPCMModeParam->eEndian != OMX_EndianLittle)
        {
            DEBUG(ASIN_MESSAGES | DEB_LEV_ERR, "Error setting sink endia type\n");
            return OMX_ErrorBadParameter;
        }
        switch (sPCMModeParam->nChannels)
        {
        case 1:
        case 2:
            playback_config.channels = sPCMModeParam->nChannels;
            break;
        default:
            DEBUG(ASIN_MESSAGES | DEB_LEV_ERR, "Error setting sink channel num\n");
            return OMX_ErrorBadParameter;
        }
        if (omx_alsasink_component_Private->pProcfsDevData)
        {
            omx_alsasink_component_Private->pProcfsDevData->nPeriodSize = playback_config.period_size;
            omx_alsasink_component_Private->pProcfsDevData->nStartThreshold = playback_config.start_threshold;
            omx_alsasink_component_Private->pProcfsDevData->sSubDevPorts.nSamplingRate = playback_config.rate;
            omx_alsasink_component_Private->pProcfsDevData->sSubDevPorts.nChannels = playback_config.channels;
        }
        memcpy(&omx_alsasink_component_Private->sPCMModeParam, ComponentParameterStructure, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
        break;
    }
    case OMX_IndexParamStandardComponentRole:
        pComponentRole = ComponentParameterStructure;
        if (omx_alsasink_component_Private->state != OMX_StateLoaded && omx_alsasink_component_Private->state != OMX_StateWaitForResources)
        {
            DEBUG(ASIN_MESSAGES | DEB_LEV_ERR, "In %s Incorrect State=%x lineno=%d\n", __func__, omx_alsasink_component_Private->state, __LINE__);
            return OMX_ErrorIncorrectStateOperation;
        }
        if ((omxErr = checkHeader(ComponentParameterStructure, sizeof(OMX_PARAM_COMPONENTROLETYPE))) != OMX_ErrorNone)
        {
            break;
        }
        if (strcmp((char *)pComponentRole->cRole, ALSASINK_ROLE))
        {
            return OMX_ErrorBadParameter;
        }
        break;
    default:
        return omx_base_component_SetParameter(hComponent, nParamIndex, ComponentParameterStructure);
    }
    return omxErr;
}

OMX_ERRORTYPE omx_alsasink_component_GetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure)
{
    OMX_AUDIO_PARAM_PORTFORMATTYPE *pAudioPortFormat;
    OMX_PARAM_COMPONENTROLETYPE *pComponentRole;
    OMX_ERRORTYPE err = OMX_ErrorNone;
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_alsasink_component_PrivateType *omx_alsasink_component_Private = openmaxStandComp->pComponentPrivate;
    omx_base_audio_PortType *pPort = (omx_base_audio_PortType *)omx_alsasink_component_Private->ports[OMX_BASE_SINK_INPUTPORT_INDEX];

    if (ComponentParameterStructure == NULL)
    {
        return OMX_ErrorBadParameter;
    }
    DEBUG(ASIN_MESSAGES | DEB_LEV_SIMPLE_SEQ, "   Getting parameter 0x%x\n", nParamIndex);
    switch (nParamIndex)
    {
    case OMX_IndexParamAudioInit:
        if ((err = checkHeader(ComponentParameterStructure, sizeof(OMX_PORT_PARAM_TYPE))) != OMX_ErrorNone)
        {
            break;
        }
        memcpy(ComponentParameterStructure, &omx_alsasink_component_Private->sPortTypesParam[OMX_PortDomainAudio], sizeof(OMX_PORT_PARAM_TYPE));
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
        if (((OMX_AUDIO_PARAM_PCMMODETYPE *)ComponentParameterStructure)->nPortIndex != omx_alsasink_component_Private->sPCMModeParam.nPortIndex)
        {
            return OMX_ErrorBadParameter;
        }
        if ((err = checkHeader(ComponentParameterStructure, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE))) != OMX_ErrorNone)
        {
            break;
        }
        memcpy(ComponentParameterStructure, &omx_alsasink_component_Private->sPCMModeParam, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
        break;
    case OMX_IndexParamStandardComponentRole:
        pComponentRole = ComponentParameterStructure;
        if ((err = checkHeader(ComponentParameterStructure, sizeof(OMX_PARAM_COMPONENTROLETYPE))) != OMX_ErrorNone)
        {
            break;
        }
        strcpy((char *)pComponentRole->cRole, ALSASINK_ROLE);
        break;
    default:
        return omx_base_component_GetParameter(hComponent, nParamIndex, ComponentParameterStructure);
    }
    return err;
}

OMX_ERRORTYPE omx_alsasink_component_SetConfig(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nIndex, OMX_PTR pComponentConfigStructure)
{
    OMX_AUDIO_CONFIG_VOLUMETYPE *pVolume;
    OMX_AUDIO_CONFIG_MUTETYPE *pMute;
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_alsasink_component_PrivateType *omx_alsasink_component_Private = openmaxStandComp->pComponentPrivate;
    OMX_ERRORTYPE err = OMX_ErrorNone;

    DEBUG(ASIN_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for component %p\n", __func__, hComponent);
    DEBUG(ASIN_MESSAGES | DEB_LEV_SIMPLE_SEQ, "   Setting Config 0x%x\n", nIndex);

    switch (nIndex)
    {
    case OMX_IndexConfigAudioVolume:
        pVolume = pComponentConfigStructure;
        if (pVolume->sVolume.nValue > 100)
        {
            err = OMX_ErrorBadParameter;
            break;
        }
        omx_alsasink_component_Private->masterGain = pVolume->sVolume.nValue;
        if (omx_alsasink_component_Private->pProcfsDevData)
        {
            omx_alsasink_component_Private->pProcfsDevData->nSwVolume = omx_alsasink_component_Private->masterGain;
        }
        break;
    case OMX_IndexConfigAudioMute:
        pMute = pComponentConfigStructure;
        omx_alsasink_component_Private->bMute = pMute->bMute;
        if (omx_alsasink_component_Private->pProcfsDevData)
        {
            omx_alsasink_component_Private->pProcfsDevData->bMute = omx_alsasink_component_Private->bMute ? 1 : 0;
        }
        break;
    case OMX_IndexConfigAudioHWVolume:
        pVolume = pComponentConfigStructure;
        DEBUG(ASIN_MESSAGES | DEB_LEV_SIMPLE_SEQ, "   Setting HW Volume = %ld (db)\n", pVolume->sVolume.nValue);
        if (pVolume->sVolume.nValue + HW_VOLUME_OFFSET > mixer_ctl_get_range_max(omx_alsasink_component_Private->main_playback_volume) ||
            pVolume->sVolume.nValue + HW_VOLUME_OFFSET < mixer_ctl_get_range_min(omx_alsasink_component_Private->main_playback_volume))
        {
            err = OMX_ErrorBadParameter;
            break;
        }
        mixer_ctl_set_value(omx_alsasink_component_Private->main_playback_volume, 0, pVolume->sVolume.nValue + HW_VOLUME_OFFSET);
        if (omx_alsasink_component_Private->pProcfsDevData)
        {
            omx_alsasink_component_Private->pProcfsDevData->nHwVolume = pVolume->sVolume.nValue;
        }
        break;
    default:
        err = omx_base_component_SetConfig(hComponent, nIndex, pComponentConfigStructure);
    }

    DEBUG(ASIN_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s for component %p\n", __func__, hComponent);
    return err;
}

OMX_ERRORTYPE omx_alsasink_component_GetConfig(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nIndex, OMX_PTR pComponentConfigStructure)
{
    OMX_AUDIO_CONFIG_VOLUMETYPE *pVolume;
    OMX_AUDIO_CONFIG_MUTETYPE *pMute;
    OMX_TIME_CONFIG_TIMESTAMPTYPE *sRefTimeStamp;
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_alsasink_component_PrivateType *omx_alsasink_component_Private = openmaxStandComp->pComponentPrivate;
    OMX_ERRORTYPE err = OMX_ErrorNone;

    DEBUG(ASIN_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for component %p\n", __func__, hComponent);
    DEBUG(ASIN_MESSAGES | DEB_LEV_SIMPLE_SEQ, "   Getting Config 0x%x\n", nIndex);

    switch (nIndex)
    {
    case OMX_IndexConfigAudioVolume:
        pVolume = pComponentConfigStructure;
        setHeader(pVolume, sizeof(OMX_AUDIO_CONFIG_VOLUMETYPE));
        pVolume->sVolume.nValue = omx_alsasink_component_Private->masterGain;
        pVolume->sVolume.nMin = 0;
        pVolume->sVolume.nMax = 100;
        pVolume->bLinear = OMX_TRUE;
        break;
    case OMX_IndexConfigAudioMute:
        pMute = pComponentConfigStructure;
        setHeader(pMute, sizeof(OMX_AUDIO_CONFIG_MUTETYPE));
        pMute->bMute = omx_alsasink_component_Private->bMute;
        break;
    case OMX_IndexConfigTimeCurrentAudioReference:
        sRefTimeStamp = pComponentConfigStructure;
        setHeader(sRefTimeStamp, sizeof(OMX_TIME_CONFIG_TIMESTAMPTYPE));
        sRefTimeStamp->nTimestamp = omx_alsasink_component_Private->mediaTimeBase;
        break;
    case OMX_IndexConfigAudioHWVolume:
        pVolume = pComponentConfigStructure;
        setHeader(pVolume, sizeof(OMX_AUDIO_CONFIG_VOLUMETYPE));
        pVolume->sVolume.nValue = mixer_ctl_get_value(omx_alsasink_component_Private->main_playback_volume, 0) - HW_VOLUME_OFFSET;
        pVolume->sVolume.nMin = mixer_ctl_get_range_min(omx_alsasink_component_Private->main_playback_volume) - HW_VOLUME_OFFSET;
        pVolume->sVolume.nMax = mixer_ctl_get_range_max(omx_alsasink_component_Private->main_playback_volume) - HW_VOLUME_OFFSET;
        pVolume->bLinear = OMX_TRUE;
        DEBUG(ASIN_MESSAGES | DEB_LEV_SIMPLE_SEQ, "   Getting HW Volume = %ld <range %ld->%ld> (db)\n", pVolume->sVolume.nValue, pVolume->sVolume.nMin, pVolume->sVolume.nMax);
        break;
    default:
        err = omx_base_component_GetConfig(hComponent, nIndex, pComponentConfigStructure);
    }

    DEBUG(ASIN_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s for component %p\n", __func__, hComponent);
    return err;
}

OMX_ERRORTYPE omx_alsasink_component_MessageHandler(OMX_COMPONENTTYPE *openmaxStandComp, internalRequestMessageType *message)
{
    omx_alsasink_component_PrivateType *omx_alsasink_component_Private = openmaxStandComp->pComponentPrivate;
    omx_base_audio_PortType *pPort = (omx_base_audio_PortType *)omx_alsasink_component_Private->ports[OMX_BASE_SINK_INPUTPORT_INDEX];
    OMX_ERRORTYPE err;
    OMX_STATETYPE oldState = omx_alsasink_component_Private->state;

    DEBUG(ASIN_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    if (message->messageType == OMX_CommandStateSet)
    {
        if (message->messageParam == OMX_StateIdle && oldState == OMX_StateLoaded)
        {
            if (PORT_IS_ENABLED(pPort))
            {
                omx_alsasink_component_Private->pcm = pcm_open(0, 0, PCM_OUT, &playback_config);
                if (!omx_alsasink_component_Private->pcm || !pcm_is_ready(omx_alsasink_component_Private->pcm))
                {
                    DEBUG(ASIN_MESSAGES | DEB_LEV_ERR, "Unable to open PCM device (%s)\n", pcm_get_error(omx_alsasink_component_Private->pcm));
                    return OMX_ErrorHardware;
                }
            }
            if (PORT_IS_TUNNELED(pPort))
            {
                switch (omx_alsasink_component_Private->sPCMModeParam.nSamplingRate)
                {
                case 8000:
                    pPort->sPortParam.nBufferSize = omx_alsasink_component_Private->sPCMModeParam.nChannels * 1280;
                    break;
                case 16000:
                    pPort->sPortParam.nBufferSize = omx_alsasink_component_Private->sPCMModeParam.nChannels * 2560;
                    break;
                case 32000:
                    pPort->sPortParam.nBufferSize = omx_alsasink_component_Private->sPCMModeParam.nChannels * 5120;
                    break;
                case 44100:
                    pPort->sPortParam.nBufferSize = omx_alsasink_component_Private->sPCMModeParam.nChannels * 7680;
                    break;
                case 48000:
                    pPort->sPortParam.nBufferSize = omx_alsasink_component_Private->sPCMModeParam.nChannels * 7680;
                    break;
                default:
                    DEBUG(ASIN_MESSAGES | DEB_LEV_ERR, "Error setting sink sample rate\n");
                    return OMX_ErrorBadParameter;
                }
            }
        }
        else if ((message->messageParam == OMX_StateLoaded && oldState == OMX_StateIdle) || message->messageParam == OMX_StateInvalid)
        {
            if (omx_alsasink_component_Private->pcm)
            {
                pcm_close(omx_alsasink_component_Private->pcm);
                omx_alsasink_component_Private->pcm = NULL;
            }
        }
    }
    else if (message->messageType == OMX_CommandPortEnable)
    {
        omx_alsasink_component_Private->pcm = pcm_open(0, 0, PCM_OUT, &playback_config);
        if (!omx_alsasink_component_Private->pcm || !pcm_is_ready(omx_alsasink_component_Private->pcm))
        {
            DEBUG(ASIN_MESSAGES | DEB_LEV_ERR, "Unable to open PCM device (%s)\n", pcm_get_error(omx_alsasink_component_Private->pcm));
            return OMX_ErrorHardware;
        }
        if (PORT_IS_TUNNELED(pPort))
        {
            switch (omx_alsasink_component_Private->sPCMModeParam.nSamplingRate)
            {
            case 8000:
                pPort->sPortParam.nBufferSize = omx_alsasink_component_Private->sPCMModeParam.nChannels * 1280;
                break;
            case 16000:
                pPort->sPortParam.nBufferSize = omx_alsasink_component_Private->sPCMModeParam.nChannels * 2560;
                break;
            case 32000:
                pPort->sPortParam.nBufferSize = omx_alsasink_component_Private->sPCMModeParam.nChannels * 5120;
                break;
            case 44100:
                pPort->sPortParam.nBufferSize = omx_alsasink_component_Private->sPCMModeParam.nChannels * 7680;
                break;
            case 48000:
                pPort->sPortParam.nBufferSize = omx_alsasink_component_Private->sPCMModeParam.nChannels * 7680;
                break;
            default:
                DEBUG(ASIN_MESSAGES | DEB_LEV_ERR, "Error setting sink sample rate\n");
                return OMX_ErrorBadParameter;
            }
        }
    }

    err = omx_base_component_MessageHandler(openmaxStandComp, message);

    /* Only now: until the port is flushed the buffer thread may be in the PCM functions. */
    if (message->messageType == OMX_CommandPortDisable && omx_alsasink_component_Private->pcm)
    {
        pcm_close(omx_alsasink_component_Private->pcm);
        omx_alsasink_component_Private->pcm = NULL;
    }

    if (message->messageType == OMX_CommandStateSet)
    {
        if (message->messageParam == OMX_StateIdle && oldState == OMX_StateExecuting)
        {
            omx_alsasink_component_Private->mediaTimeBase = 0;
        }
    }
    return err;
}
