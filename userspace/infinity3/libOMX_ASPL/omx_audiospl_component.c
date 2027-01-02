/*
  Audio splitter component: one input, up to four outputs. The thread follows
  Bellagio's filter component.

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
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "omxcore.h"
#include "omx_base_audio_port.h"
#include "omx_audiospl_component.h"
#include "procfs.h"

#define MAX_COMPONENT_AUDIOSPL 4
#define ASPL_PORT_NUM 5
#define ASPL_OUT_PORT_NUM 4
#define ASPL_BUFFER_SIZE 0x100
#define ASPL_QUEUE_SIZE (320 * 16 * 2)
#define AUDIO_SPL_ROLE "audio.splitter"

static OMX_U32 noAudioSplInstance = 0;
extern const char *OMX_ASPL_version;

OMX_ERRORTYPE omx_audiospl_component_Destructor(OMX_COMPONENTTYPE *openmaxStandComp);
OMX_ERRORTYPE omx_audiospl_component_SetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure);
OMX_ERRORTYPE omx_audiospl_component_GetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure);
OMX_ERRORTYPE omx_audiospl_component_MessageHandler(OMX_COMPONENTTYPE *openmaxStandComp, internalRequestMessageType *message);
void omx_audiospl_component_BufferMgmtCallback(OMX_COMPONENTTYPE *openmaxStandComp, OMX_BUFFERHEADERTYPE *pInBuffer, OMX_BUFFERHEADERTYPE *pOutBuffer);
void *omx_audiospl_BufferMgmtFunction(void *param);

static void InitMmapedProcDeviceData(void *pMappedDevData)
{
    OMX_CONFIG_PROCFS_ASPL *pData = pMappedDevData;
    ASPL_PROCFS_INPORTPARAM *sInPortParam = &pData->sSubDevInPorts;
    ASPL_PROCFS_OUTPORTPARAM *sOutPortParam;
    int i;

    pData->bActive = OMX_TRUE;
    pData->nChannels = 2;
    pData->nSamplingRate = 16000;
    pData->nBufQueueSize = ASPL_QUEUE_SIZE;
    sInPortParam->nBufferCountActual = 2;
    sInPortParam->nBufferSize = ASPL_BUFFER_SIZE;
    sInPortParam->nTimeStamp = 0;
    for (i = 0; i < ASPL_OUT_PORT_NUM; i++)
    {
        sOutPortParam = &pData->sSubDevOutPorts[i];
        sOutPortParam->bEnable = OMX_TRUE;
        sOutPortParam->nBufferCountActual = 2;
        sOutPortParam->nBufferSize = ASPL_BUFFER_SIZE;
        sOutPortParam->nAllocSize = 0;
        sOutPortParam->nTimeStamp = 0;
    }
}

#define OUT_PORT_OFFSET(n, m) (offsetof(OMX_CONFIG_PROCFS_ASPL, sSubDevOutPorts) + (n) * sizeof(ASPL_PROCFS_OUTPORTPARAM) + offsetof(ASPL_PROCFS_OUTPORTPARAM, m))

#define CREATE_OUT_PORT_ATTRIBUTES(n) \
    do { \
        OMX_Procfs_CreateAttribute(subDevOutPorts[n], "Enable", OUT_PORT_OFFSET(n, bEnable), MS_PROC_ATTR_UINT); \
        OMX_Procfs_CreateAttribute(subDevOutPorts[n], "BufferCount", OUT_PORT_OFFSET(n, nBufferCountActual), MS_PROC_ATTR_UINT); \
        OMX_Procfs_CreateAttribute(subDevOutPorts[n], "MinBufferSize", OUT_PORT_OFFSET(n, nBufferSize), MS_PROC_ATTR_UINT); \
        OMX_Procfs_CreateAttribute(subDevOutPorts[n], "BufferInQueue", OUT_PORT_OFFSET(n, nBufferQueue), MS_PROC_ATTR_UINT); \
        OMX_Procfs_CreateAttribute(subDevOutPorts[n], "AllocBufLen", OUT_PORT_OFFSET(n, nAllocSize), MS_PROC_ATTR_UINT); \
        OMX_Procfs_CreateAttribute(subDevOutPorts[n], "TimeStamp", OUT_PORT_OFFSET(n, nTimeStamp), MS_PROC_ATTR_ULLONG); \
    } while (0)

OMX_ERRORTYPE FormatAsplProcDevice(MS_PROC_DEV hProcDev)
{
    OMX_ERRORTYPE err = OMX_ErrorNone;
    void *subDevInPorts;
    void *subDevOutPorts[ASPL_OUT_PORT_NUM];

    subDevInPorts = OMX_Procfs_CreateSubDevice(hProcDev, "iPort");
    if (!subDevInPorts)
        return OMX_ErrorBadParameter;
    subDevOutPorts[0] = OMX_Procfs_CreateSubDevice(hProcDev, "oPort0");
    if (!subDevOutPorts[0])
        return OMX_ErrorBadParameter;
    subDevOutPorts[1] = OMX_Procfs_CreateSubDevice(hProcDev, "oPort1");
    if (!subDevOutPorts[1])
        return OMX_ErrorBadParameter;
    subDevOutPorts[2] = OMX_Procfs_CreateSubDevice(hProcDev, "oPort2");
    if (!subDevOutPorts[2])
        return OMX_ErrorBadParameter;
    subDevOutPorts[3] = OMX_Procfs_CreateSubDevice(hProcDev, "oPort3");
    if (!subDevOutPorts[3])
        return OMX_ErrorBadParameter;

    OMX_Procfs_CreateAttribute(hProcDev, "Active", offsetof(OMX_CONFIG_PROCFS_ASPL, bActive), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hProcDev, "SamplingRate", offsetof(OMX_CONFIG_PROCFS_ASPL, nSamplingRate), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hProcDev, "Channels", offsetof(OMX_CONFIG_PROCFS_ASPL, nChannels), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hProcDev, "QueueSize", offsetof(OMX_CONFIG_PROCFS_ASPL, nBufQueueSize), MS_PROC_ATTR_UINT);

    OMX_Procfs_CreateAttribute(subDevInPorts, "BufferCount", offsetof(OMX_CONFIG_PROCFS_ASPL, sSubDevInPorts.nBufferCountActual), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(subDevInPorts, "MinBufferSize", offsetof(OMX_CONFIG_PROCFS_ASPL, sSubDevInPorts.nBufferSize), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(subDevInPorts, "BufferInQueue", offsetof(OMX_CONFIG_PROCFS_ASPL, sSubDevInPorts.nBufferQueue), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(subDevInPorts, "TimeStamp", offsetof(OMX_CONFIG_PROCFS_ASPL, sSubDevInPorts.nTimeStamp), MS_PROC_ATTR_ULLONG);

    CREATE_OUT_PORT_ATTRIBUTES(0);
    CREATE_OUT_PORT_ATTRIBUTES(1);
    CREATE_OUT_PORT_ATTRIBUTES(2);
    CREATE_OUT_PORT_ATTRIBUTES(3);
    return err;
}

OMX_ERRORTYPE omx_audiospl_component_Constructor(OMX_COMPONENTTYPE *openmaxStandComp, OMX_STRING cComponentName)
{
    OMX_ERRORTYPE err = OMX_ErrorNone;
    omx_audiospl_component_PrivateType *omx_audiospl_component_Private;
    omx_audiospl_component_PortType *pPort;
    OMX_U32 i;

    DEBUG(DEFAULT_MESSAGES, "%s\n", OMX_ASPL_version);
    DEBUG(ASPL_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s \n", __func__);
    if (noAudioSplInstance + 1 > MAX_COMPONENT_AUDIOSPL)
        return OMX_ErrorInsufficientResources;

    if (!openmaxStandComp->pComponentPrivate)
    {
        DEBUG(ASPL_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s, allocating component\n", __func__);
        openmaxStandComp->pComponentPrivate = calloc(1, sizeof(omx_audiospl_component_PrivateType));
        if (openmaxStandComp->pComponentPrivate == NULL)
            return OMX_ErrorInsufficientResources;
    }
    else
    {
        DEBUG(ASPL_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s, Error Component %p Already Allocated\n", __func__, openmaxStandComp->pComponentPrivate);
    }

    omx_audiospl_component_Private = openmaxStandComp->pComponentPrivate;
    omx_audiospl_component_Private->ports = NULL;
    err = omx_base_filter_Constructor(openmaxStandComp, cComponentName);

    omx_audiospl_component_Private->sPortTypesParam[OMX_PortDomainAudio].nStartPortNumber = 0;
    omx_audiospl_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts = ASPL_PORT_NUM;

    if (omx_audiospl_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts && !omx_audiospl_component_Private->ports)
    {
        DEBUG(ASPL_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s, allocating ports\n", __func__);
        omx_audiospl_component_Private->ports = calloc(omx_audiospl_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts, sizeof(omx_base_PortType *));
        if (!omx_audiospl_component_Private->ports)
        {
            noAudioSplInstance++;
            omx_audiospl_component_Destructor(openmaxStandComp);
            return OMX_ErrorInsufficientResources;
        }
        for (i = 0; i < omx_audiospl_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts; i++)
        {
            DEBUG(ASPL_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s, allocating ports[%ld]\n", __func__, i);
            omx_audiospl_component_Private->ports[i] = calloc(1, sizeof(omx_audiospl_component_PortType));
            if (!omx_audiospl_component_Private->ports[i])
            {
                noAudioSplInstance++;
                omx_audiospl_component_Destructor(openmaxStandComp);
                return OMX_ErrorInsufficientResources;
            }
        }
        omx_audiospl_component_Private->nBufQueueSize = ASPL_QUEUE_SIZE;
        if (omx_audiospl_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts)
            base_audio_port_Constructor(openmaxStandComp, &omx_audiospl_component_Private->ports[0], 0, OMX_TRUE);
        for (i = 1; i < omx_audiospl_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts; i++)
            base_audio_port_Constructor(openmaxStandComp, &omx_audiospl_component_Private->ports[i], i, OMX_FALSE);
    }

    for (i = 0; i < omx_audiospl_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts; i++)
    {
        pPort = (omx_audiospl_component_PortType *)omx_audiospl_component_Private->ports[i];
        pPort->sPortParam.nBufferSize = ASPL_BUFFER_SIZE;
        pPort->nRdPtr = 0;
        pPort->nWrPtr = 0;
        omx_audiospl_component_Private->isMarkBuf[i] = OMX_FALSE;
        omx_audiospl_component_Private->nTimeOffset[i] = -1;
    }

    omx_audiospl_component_Private->destructor = omx_audiospl_component_Destructor;
    openmaxStandComp->SetParameter = omx_audiospl_component_SetParameter;
    openmaxStandComp->GetParameter = omx_audiospl_component_GetParameter;
    omx_audiospl_component_Private->messageHandler = omx_audiospl_component_MessageHandler;
    omx_audiospl_component_Private->BufferMgmtCallback = omx_audiospl_component_BufferMgmtCallback;
    omx_audiospl_component_Private->BufferMgmtFunction = omx_audiospl_BufferMgmtFunction;
    omx_audiospl_component_Private->nEosFlags = 0;

    setHeader(&omx_audiospl_component_Private->pAudioPcmMode, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
    omx_audiospl_component_Private->pAudioPcmMode.nPortIndex = 0;
    omx_audiospl_component_Private->pAudioPcmMode.nChannels = 2;
    omx_audiospl_component_Private->pAudioPcmMode.eNumData = OMX_NumericalDataSigned;
    omx_audiospl_component_Private->pAudioPcmMode.eEndian = OMX_EndianLittle;
    omx_audiospl_component_Private->pAudioPcmMode.bInterleaved = OMX_TRUE;
    omx_audiospl_component_Private->pAudioPcmMode.nBitPerSample = 16;
    omx_audiospl_component_Private->pAudioPcmMode.nSamplingRate = 16000;
    omx_audiospl_component_Private->pAudioPcmMode.ePCMMode = OMX_AUDIO_PCMModeLinear;
    omx_audiospl_component_Private->pAudioPcmMode.eChannelMapping[0] = OMX_AUDIO_ChannelLF;
    omx_audiospl_component_Private->pAudioPcmMode.eChannelMapping[1] = OMX_AUDIO_ChannelRF;
    noAudioSplInstance++;

    omx_audiospl_component_Private->pProcfsDevData = OMX_Procfs_Init(openmaxStandComp, sizeof(OMX_CONFIG_PROCFS_ASPL), FormatAsplProcDevice);
    if (omx_audiospl_component_Private->pProcfsDevData)
        InitMmapedProcDeviceData(omx_audiospl_component_Private->pProcfsDevData);
    return err;
}

OMX_ERRORTYPE omx_audiospl_component_Destructor(OMX_COMPONENTTYPE *openmaxStandComp)
{
    omx_audiospl_component_PrivateType *omx_audiospl_component_Private = openmaxStandComp->pComponentPrivate;
    OMX_U32 i;

    DEBUG(ASPL_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);
    if (omx_audiospl_component_Private->pProcfsDevData)
        OMX_Procfs_Deinit(openmaxStandComp, omx_audiospl_component_Private->pProcfsDevData);
    omx_base_filter_Destructor(openmaxStandComp);

    if (omx_audiospl_component_Private->ports)
    {
        for (i = 0; i < omx_audiospl_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts; i++)
        {
            if (omx_audiospl_component_Private->ports[i])
                omx_audiospl_component_Private->ports[i]->PortDestructor(omx_audiospl_component_Private->ports[i]);
        }
        free(omx_audiospl_component_Private->ports);
        omx_audiospl_component_Private->ports = NULL;
    }
    if (omx_audiospl_component_Private->pBufQueue)
        free(omx_audiospl_component_Private->pBufQueue);
    noAudioSplInstance--;
    DEBUG(ASPL_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s\n", __func__);
    return OMX_ErrorNone;
}

/* moves the read pointer of the input port when the new data would overwrite unread data */
static OMX_BOOL updateInRdPtr(OMX_COMPONENTTYPE *openmaxStandComp, OMX_U32 nInBufferLen)
{
    omx_audiospl_component_PrivateType *omx_audiospl_component_Private = openmaxStandComp->pComponentPrivate;
    omx_audiospl_component_PortType *pInPort = (omx_audiospl_component_PortType *)omx_audiospl_component_Private->ports[0];
    OMX_S32 nTmpPtr;
    OMX_S32 nCnt;
    OMX_U32 nSampleRate = omx_audiospl_component_Private->pAudioPcmMode.nSamplingRate;
    OMX_U32 nChannels = omx_audiospl_component_Private->pAudioPcmMode.nChannels;

    DEBUG(ASPL_MESSAGES | DEB_LEV_FUNCTION_NAME, "%s !!\n", __FUNCTION__);
    nTmpPtr = pInPort->nWrPtr;
    if (nTmpPtr - pInPort->nRdPtr < 0)
        nTmpPtr += omx_audiospl_component_Private->nBufQueueSize * 2;
    nTmpPtr = nTmpPtr - omx_audiospl_component_Private->nBufQueueSize + nInBufferLen;
    if (nTmpPtr <= pInPort->nRdPtr)
        return OMX_FALSE;

    nCnt = nTmpPtr - pInPort->nRdPtr;
    omx_audiospl_component_Private->nTimeOffset[0] += (OMX_U64)nCnt / (nChannels * 2) * 1000000 / nSampleRate;
    pInPort->nRdPtr = nTmpPtr;
    if (pInPort->nRdPtr >= omx_audiospl_component_Private->nBufQueueSize * 2)
        pInPort->nRdPtr -= omx_audiospl_component_Private->nBufQueueSize * 2;
    return OMX_TRUE;
}

static OMX_BOOL updateOutRdPtr(OMX_COMPONENTTYPE *openmaxStandComp, OMX_U32 nInBufferLen, OMX_U32 nPortIndex)
{
    omx_audiospl_component_PrivateType *omx_audiospl_component_Private = openmaxStandComp->pComponentPrivate;
    omx_audiospl_component_PortType *pInPort = (omx_audiospl_component_PortType *)omx_audiospl_component_Private->ports[0];
    omx_audiospl_component_PortType *pOutPort = (omx_audiospl_component_PortType *)omx_audiospl_component_Private->ports[nPortIndex];
    OMX_S32 nTmpPtr;
    OMX_S32 nCnt;
    OMX_U32 nSampleRate = omx_audiospl_component_Private->pAudioPcmMode.nSamplingRate;
    OMX_U32 nChannels = omx_audiospl_component_Private->pAudioPcmMode.nChannels;

    DEBUG(ASPL_MESSAGES | DEB_LEV_FUNCTION_NAME, "%s !!\n", __FUNCTION__);
    nTmpPtr = pInPort->nWrPtr;
    if (nTmpPtr - pOutPort->nRdPtr < 0)
        nTmpPtr += omx_audiospl_component_Private->nBufQueueSize * 2;
    nTmpPtr = nTmpPtr - omx_audiospl_component_Private->nBufQueueSize + nInBufferLen;
    if (nTmpPtr <= pOutPort->nRdPtr)
        return OMX_FALSE;

    nCnt = nTmpPtr - pOutPort->nRdPtr;
    if (omx_audiospl_component_Private->nTimeOffset[nPortIndex] == -1)
        omx_audiospl_component_Private->nTimeOffset[nPortIndex] = 0;
    omx_audiospl_component_Private->nTimeOffset[nPortIndex] += (OMX_U64)nCnt / (nChannels * 2) * 1000000 / nSampleRate;
    pOutPort->nRdPtr = nTmpPtr;
    if (pOutPort->nRdPtr >= omx_audiospl_component_Private->nBufQueueSize * 2)
        pOutPort->nRdPtr -= omx_audiospl_component_Private->nBufQueueSize * 2;
    return OMX_TRUE;
}

/* The pointers run over twice the queue's size, so that equal pointers mean an empty queue.
   With an input buffer the data goes into the queue, with an output buffer it comes out of it. */
void omx_audiospl_component_BufferMgmtCallback(OMX_COMPONENTTYPE *openmaxStandComp, OMX_BUFFERHEADERTYPE *pInBuffer, OMX_BUFFERHEADERTYPE *pOutBuffer)
{
    OMX_S32 nProcSize;
    OMX_S32 nCnt;
    OMX_S32 i;
    omx_audiospl_component_PrivateType *omx_audiospl_component_Private = openmaxStandComp->pComponentPrivate;
    omx_audiospl_component_PortType *pInPort = (omx_audiospl_component_PortType *)omx_audiospl_component_Private->ports[0];
    omx_audiospl_component_PortType *pOutPort;
    OMX_S8 *pBufQueue = omx_audiospl_component_Private->pBufQueue;
    OMX_U32 nSampleRate = omx_audiospl_component_Private->pAudioPcmMode.nSamplingRate;
    OMX_U32 nChannels = omx_audiospl_component_Private->pAudioPcmMode.nChannels;
    OMX_U32 nPortIndex;

    if (!pInBuffer)
    {
        if (pInPort->nRdPtr == pInPort->nWrPtr)
            return;
        nPortIndex = pOutBuffer->nOutputPortIndex;
        pOutPort = (omx_audiospl_component_PortType *)omx_audiospl_component_Private->ports[nPortIndex];

        if (omx_audiospl_component_Private->nTimeOffset[nPortIndex] == -1 && pOutPort->nRdPtr == 0)
        {
            nCnt = pInPort->nWrPtr - pInPort->nRdPtr;
            if (nCnt < 0)
                nCnt += omx_audiospl_component_Private->nBufQueueSize * 2;
            if (nCnt == omx_audiospl_component_Private->nBufQueueSize)
            {
                pOutPort->nRdPtr = pInPort->nWrPtr;
                omx_audiospl_component_Private->nTimeOffset[nPortIndex] = omx_audiospl_component_Private->nTimeOffset[0] + (OMX_U64)(nCnt / (nChannels * 2)) * 1000000 / nSampleRate;
            }
            else
            {
                pOutPort->nRdPtr = pInPort->nRdPtr;
                omx_audiospl_component_Private->nTimeOffset[nPortIndex] = omx_audiospl_component_Private->nTimeOffset[0];
            }
        }

        if (pOutBuffer->nOffset == 0)
            pOutBuffer->nTimeStamp = omx_audiospl_component_Private->nTimeOffset[nPortIndex];

        nCnt = pInPort->nWrPtr - pOutPort->nRdPtr;
        if (nCnt == 0)
            return;
        if (nCnt < 0)
            nCnt += omx_audiospl_component_Private->nBufQueueSize * 2;

        nProcSize = nCnt > pOutBuffer->nAllocLen - pOutBuffer->nOffset ? pOutBuffer->nAllocLen - pOutBuffer->nOffset : nCnt;
        i = omx_audiospl_component_Private->nBufQueueSize - pOutPort->nRdPtr % omx_audiospl_component_Private->nBufQueueSize;
        if (i <= nProcSize)
        {
            memcpy(pOutBuffer->pBuffer + pOutBuffer->nOffset, pBufQueue + pOutPort->nRdPtr % omx_audiospl_component_Private->nBufQueueSize, i);
            pOutPort->nRdPtr += i;
            pOutBuffer->nOffset += i;
            nProcSize -= i;
            if (pOutPort->nRdPtr >= omx_audiospl_component_Private->nBufQueueSize * 2)
                pOutPort->nRdPtr -= omx_audiospl_component_Private->nBufQueueSize * 2;
        }
        if (nProcSize)
        {
            memcpy(pOutBuffer->pBuffer + pOutBuffer->nOffset, pBufQueue + pOutPort->nRdPtr % omx_audiospl_component_Private->nBufQueueSize, nProcSize);
            pOutPort->nRdPtr += nProcSize;
            pOutBuffer->nOffset += nProcSize;
        }
        if (pOutBuffer->nOffset == pOutBuffer->nAllocLen)
        {
            pOutBuffer->nFilledLen = pOutBuffer->nAllocLen;
            pOutBuffer->nOffset = 0;
            omx_audiospl_component_Private->nTimeOffset[pOutBuffer->nOutputPortIndex] += (OMX_U64)(pOutBuffer->nFilledLen / (nChannels * 2)) * 1000000 / nSampleRate;
        }
    }
    else if (!pOutBuffer)
    {
        if (pInBuffer->nOffset == 0)
        {
            nCnt = pInPort->nWrPtr - pInPort->nRdPtr;
            if (nCnt < 0)
                nCnt += omx_audiospl_component_Private->nBufQueueSize * 2;
            else if (nCnt == 0 && omx_audiospl_component_Private->nTimeOffset[0] == -1)
                omx_audiospl_component_Private->nTimeOffset[0] = pInBuffer->nTimeStamp;

            if (omx_audiospl_component_Private->nTimeOffset[0] + (OMX_U64)nCnt / (nChannels * 2) * 1000000 / nSampleRate != pInBuffer->nTimeStamp)
            {
                DEBUG(ASPL_MESSAGES | DEB_LEV_FULL_SEQ, "discontinous %lld - %lld\n",
                      omx_audiospl_component_Private->nTimeOffset[0] + (OMX_U64)nCnt / (nChannels * 2) * 1000000 / nSampleRate, pInBuffer->nTimeStamp);
                pInPort->nRdPtr = 0;
                pInPort->nWrPtr = 0;
                omx_audiospl_component_Private->nTimeOffset[0] = pInBuffer->nTimeStamp;
                for (i = 1; i < omx_audiospl_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts; i++)
                {
                    pOutPort = (omx_audiospl_component_PortType *)omx_audiospl_component_Private->ports[i];
                    pOutPort->nRdPtr = 0;
                    omx_audiospl_component_Private->nTimeOffset[i] = -1;
                }
            }
        }

        nProcSize = pInBuffer->nFilledLen;
        i = omx_audiospl_component_Private->nBufQueueSize - pInPort->nWrPtr % omx_audiospl_component_Private->nBufQueueSize;
        if (i <= nProcSize)
        {
            memcpy(pBufQueue + pInPort->nWrPtr % omx_audiospl_component_Private->nBufQueueSize, pInBuffer->pBuffer + pInBuffer->nOffset, i);
            pInPort->nWrPtr += i;
            pInBuffer->nOffset += i;
            nProcSize -= i;
            if (pInPort->nWrPtr >= omx_audiospl_component_Private->nBufQueueSize * 2)
                pInPort->nWrPtr -= omx_audiospl_component_Private->nBufQueueSize * 2;
        }
        if (nProcSize)
        {
            memcpy(pBufQueue + pInPort->nWrPtr % omx_audiospl_component_Private->nBufQueueSize, pInBuffer->pBuffer + pInBuffer->nOffset, nProcSize);
            pInPort->nWrPtr += nProcSize;
            pInBuffer->nOffset += nProcSize;
        }
        pInBuffer->nFilledLen -= pInBuffer->nOffset;
        if (pInBuffer->nFilledLen == 0)
            pInBuffer->nOffset = 0;
    }
}

OMX_ERRORTYPE omx_audiospl_component_SetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure)
{
    OMX_ERRORTYPE err = OMX_ErrorNone;
    OMX_AUDIO_PARAM_PORTFORMATTYPE *pAudioPortFormat;
    OMX_PARAM_COMPONENTROLETYPE *pComponentRole;
    OMX_U32 portIndex;
    omx_base_audio_PortType *pPort;
    OMX_PARAM_PORTDEFINITIONTYPE *pPortDef;
    OMX_AUDIO_PARAM_PCMMODETYPE *pAudioPcmMode;
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_audiospl_component_PrivateType *omx_audiospl_component_Private = openmaxStandComp->pComponentPrivate;

    if (ComponentParameterStructure == NULL)
        return OMX_ErrorBadParameter;

    DEBUG(ASPL_MESSAGES | DEB_LEV_SIMPLE_SEQ, "   Setting parameter %i\n", nParamIndex);
    switch (nParamIndex)
    {
    case OMX_IndexParamPortDefinition:
        pPortDef = ComponentParameterStructure;
        portIndex = pPortDef->nPortIndex;
        if (portIndex >= ASPL_PORT_NUM)
            return OMX_ErrorBadPortIndex;
        pPort = (omx_base_audio_PortType *)omx_audiospl_component_Private->ports[portIndex];
        err = omx_base_component_SetParameter(hComponent, OMX_IndexParamPortDefinition, ComponentParameterStructure);
        if (err != OMX_ErrorNone)
            return err;
        if (portIndex == 0)
        {
            if (omx_audiospl_component_Private->pProcfsDevData)
            {
                omx_audiospl_component_Private->pProcfsDevData->sSubDevInPorts.nBufferCountActual = pPortDef->nBufferCountActual;
                omx_audiospl_component_Private->pProcfsDevData->sSubDevInPorts.nBufferSize = pPortDef->nBufferSize;
            }
        }
        else
        {
            pPort->sPortParam.nBufferSize = pPortDef->nBufferSize;
            if (omx_audiospl_component_Private->pProcfsDevData)
            {
                omx_audiospl_component_Private->pProcfsDevData->sSubDevOutPorts[portIndex - 1].nBufferCountActual = pPortDef->nBufferCountActual;
                omx_audiospl_component_Private->pProcfsDevData->sSubDevOutPorts[portIndex - 1].nBufferSize = pPortDef->nBufferSize;
            }
        }
        break;
    case OMX_IndexParamAudioPortFormat:
        pAudioPortFormat = ComponentParameterStructure;
        portIndex = pAudioPortFormat->nPortIndex;
        err = omx_base_component_ParameterSanityCheck(hComponent, portIndex, pAudioPortFormat, sizeof(OMX_AUDIO_PARAM_PORTFORMATTYPE));
        if (err != OMX_ErrorNone)
        {
            DEBUG(ASPL_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, err);
            break;
        }
        if (portIndex < omx_audiospl_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts)
        {
            pPort = (omx_base_audio_PortType *)omx_audiospl_component_Private->ports[portIndex];
            memcpy(&pPort->sAudioParam, pAudioPortFormat, sizeof(OMX_AUDIO_PARAM_PORTFORMATTYPE));
        }
        else
        {
            return OMX_ErrorBadPortIndex;
        }
        break;
    case OMX_IndexParamStandardComponentRole:
        pComponentRole = ComponentParameterStructure;
        if (omx_audiospl_component_Private->state != OMX_StateLoaded && omx_audiospl_component_Private->state != OMX_StateWaitForResources)
        {
            DEBUG(ASPL_MESSAGES | DEB_LEV_ERR, "In %s Incorrect State=%x lineno=%d\n", __func__, omx_audiospl_component_Private->state, __LINE__);
            return OMX_ErrorIncorrectStateOperation;
        }
        if ((err = checkHeader(ComponentParameterStructure, sizeof(OMX_PARAM_COMPONENTROLETYPE))) != OMX_ErrorNone)
            break;
        if (strcmp((char *)pComponentRole->cRole, AUDIO_SPL_ROLE))
            return OMX_ErrorBadParameter;
        break;
    case OMX_IndexParamAudioPcm:
        pAudioPcmMode = ComponentParameterStructure;
        err = omx_base_component_ParameterSanityCheck(hComponent, pAudioPcmMode->nPortIndex, pAudioPcmMode, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
        if (err != OMX_ErrorNone)
        {
            DEBUG(ASPL_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, err);
            break;
        }
        if (pAudioPcmMode->eEndian != OMX_EndianLittle || pAudioPcmMode->bInterleaved != OMX_TRUE
            || (pAudioPcmMode->nChannels != 1 && pAudioPcmMode->nChannels != 2)
            || pAudioPcmMode->nBitPerSample != 16 || pAudioPcmMode->ePCMMode != OMX_AUDIO_PCMModeLinear)
            return OMX_ErrorBadParameter;
        if (pAudioPcmMode->nPortIndex != 0)
            return OMX_ErrorBadPortIndex;
        switch (pAudioPcmMode->nSamplingRate)
        {
        case 8000:
            omx_audiospl_component_Private->nBufQueueSize = pAudioPcmMode->nChannels * 0xa00;
            break;
        case 16000:
            omx_audiospl_component_Private->nBufQueueSize = pAudioPcmMode->nChannels * 0x1400;
            break;
        case 32000:
            omx_audiospl_component_Private->nBufQueueSize = pAudioPcmMode->nChannels * 0x2800;
            break;
        case 48000:
            omx_audiospl_component_Private->nBufQueueSize = pAudioPcmMode->nChannels * 0x3c00;
            break;
        default:
            return OMX_ErrorBadParameter;
        }
        if (omx_audiospl_component_Private->pBufQueue)
            free(omx_audiospl_component_Private->pBufQueue);
        omx_audiospl_component_Private->pBufQueue = malloc(omx_audiospl_component_Private->nBufQueueSize);
        if (!omx_audiospl_component_Private->pBufQueue)
        {
            DEBUG(ASPL_MESSAGES | DEB_LEV_ERR, "allocate buffer failed\n");
            return OMX_ErrorInsufficientResources;
        }
        memcpy(&omx_audiospl_component_Private->pAudioPcmMode, pAudioPcmMode, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
        if (omx_audiospl_component_Private->pProcfsDevData)
        {
            omx_audiospl_component_Private->pProcfsDevData->nChannels = pAudioPcmMode->nChannels;
            omx_audiospl_component_Private->pProcfsDevData->nSamplingRate = pAudioPcmMode->nSamplingRate;
            omx_audiospl_component_Private->pProcfsDevData->nBufQueueSize = omx_audiospl_component_Private->nBufQueueSize;
        }
        break;
    default:
        return omx_base_component_SetParameter(hComponent, nParamIndex, ComponentParameterStructure);
    }
    return err;
}

OMX_ERRORTYPE omx_audiospl_component_GetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure)
{
    OMX_AUDIO_PARAM_PORTFORMATTYPE *pAudioPortFormat;
    OMX_AUDIO_PARAM_PCMMODETYPE *pAudioPcmMode;
    OMX_PARAM_COMPONENTROLETYPE *pComponentRole;
    OMX_ERRORTYPE err = OMX_ErrorNone;
    omx_base_audio_PortType *port;
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_audiospl_component_PrivateType *omx_audiospl_component_Private = openmaxStandComp->pComponentPrivate;

    if (ComponentParameterStructure == NULL)
        return OMX_ErrorBadParameter;

    DEBUG(ASPL_MESSAGES | DEB_LEV_SIMPLE_SEQ, "   Getting parameter %i\n", nParamIndex);
    switch (nParamIndex)
    {
    case OMX_IndexParamAudioInit:
        if ((err = checkHeader(ComponentParameterStructure, sizeof(OMX_PORT_PARAM_TYPE))) != OMX_ErrorNone)
            break;
        memcpy(ComponentParameterStructure, &omx_audiospl_component_Private->sPortTypesParam[OMX_PortDomainAudio], sizeof(OMX_PORT_PARAM_TYPE));
        break;
    case OMX_IndexParamAudioPortFormat:
        pAudioPortFormat = ComponentParameterStructure;
        if ((err = checkHeader(ComponentParameterStructure, sizeof(OMX_AUDIO_PARAM_PORTFORMATTYPE))) != OMX_ErrorNone)
            break;
        if (pAudioPortFormat->nPortIndex < omx_audiospl_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts)
        {
            port = (omx_base_audio_PortType *)omx_audiospl_component_Private->ports[pAudioPortFormat->nPortIndex];
            memcpy(pAudioPortFormat, &port->sAudioParam, sizeof(OMX_AUDIO_PARAM_PORTFORMATTYPE));
        }
        else
        {
            return OMX_ErrorBadPortIndex;
        }
        break;
    case OMX_IndexParamAudioPcm:
        pAudioPcmMode = ComponentParameterStructure;
        if ((err = checkHeader(ComponentParameterStructure, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE))) != OMX_ErrorNone)
            break;
        if (pAudioPcmMode->nPortIndex >= ASPL_PORT_NUM)
            return OMX_ErrorBadPortIndex;
        memcpy(pAudioPcmMode, &omx_audiospl_component_Private->pAudioPcmMode, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
        break;
    case OMX_IndexParamStandardComponentRole:
        pComponentRole = ComponentParameterStructure;
        if ((err = checkHeader(ComponentParameterStructure, sizeof(OMX_PARAM_COMPONENTROLETYPE))) != OMX_ErrorNone)
            break;
        strcpy((char *)pComponentRole->cRole, AUDIO_SPL_ROLE);
        break;
    default:
        return omx_base_component_GetParameter(hComponent, nParamIndex, ComponentParameterStructure);
    }
    return err;
}

int checkAnyPortBeingFlushed(omx_audiospl_component_PrivateType *omx_audiospl_component_Private)
{
    omx_base_PortType *pPort;
    int ret = OMX_FALSE;
    int i;

    if (omx_audiospl_component_Private->state == OMX_StateLoaded || omx_audiospl_component_Private->state == OMX_StateInvalid)
        return OMX_FALSE;

    pthread_mutex_lock(&omx_audiospl_component_Private->flush_mutex);
    for (i = 0; i < omx_audiospl_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts; i++)
    {
        pPort = omx_audiospl_component_Private->ports[i];
        if (PORT_IS_BEING_FLUSHED(pPort))
        {
            ret = OMX_TRUE;
            break;
        }
    }
    pthread_mutex_unlock(&omx_audiospl_component_Private->flush_mutex);
    return ret;
}

int checkAnyOutPortBeingEnabled(omx_audiospl_component_PrivateType *omx_audiospl_component_Private)
{
    omx_base_PortType *pPort;
    int ret = OMX_FALSE;
    int i;

    if (omx_audiospl_component_Private->state == OMX_StateLoaded || omx_audiospl_component_Private->state == OMX_StateInvalid)
        return OMX_FALSE;

    pthread_mutex_lock(&omx_audiospl_component_Private->flush_mutex);
    for (i = 1; i < omx_audiospl_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts; i++)
    {
        pPort = omx_audiospl_component_Private->ports[i];
        if (PORT_IS_ENABLED(pPort))
        {
            ret = OMX_TRUE;
            break;
        }
    }
    pthread_mutex_unlock(&omx_audiospl_component_Private->flush_mutex);
    return ret;
}

void *omx_audiospl_BufferMgmtFunction(void *param)
{
    OMX_COMPONENTTYPE *openmaxStandComp = param;
    omx_audiospl_component_PrivateType *omx_audiospl_component_Private = openmaxStandComp->pComponentPrivate;
    omx_base_PortType *pPort[ASPL_PORT_NUM];
    tsem_t *pSem[ASPL_PORT_NUM];
    queue_t *pQueue[ASPL_PORT_NUM];
    OMX_BUFFERHEADERTYPE *pBuffer[ASPL_PORT_NUM];
    OMX_BOOL isBufferNeeded[ASPL_PORT_NUM];
    OMX_U32 nInputPortIndex = 0;
    OMX_U32 i;

    for (i = 0; i < omx_audiospl_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts; i++)
    {
        pPort[i] = omx_audiospl_component_Private->ports[i];
        pSem[i] = pPort[i]->pBufferSem;
        pQueue[i] = pPort[i]->pBufferQueue;
        pBuffer[i] = NULL;
        isBufferNeeded[i] = OMX_TRUE;
    }

    DEBUG(ASPL_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);
    while (omx_audiospl_component_Private->state == OMX_StateIdle || omx_audiospl_component_Private->state == OMX_StateExecuting || omx_audiospl_component_Private->state == OMX_StatePause ||
           omx_audiospl_component_Private->transientState == OMX_TransStateLoadedToIdle)
    {
        while (checkAnyPortBeingFlushed(omx_audiospl_component_Private))
        {
            DEBUG(ASPL_MESSAGES | DEB_LEV_FULL_SEQ, "In %s 1 signalling flush all cond iF=%d,oF=%d iSemVal=%d,oSemval=%d\n",
                  __func__, isBufferNeeded[0], isBufferNeeded[1], pSem[0]->semval, pSem[1]->semval);
            for (i = 0; i < omx_audiospl_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts; i++)
            {
                if (isBufferNeeded[i] == OMX_FALSE && PORT_IS_BEING_FLUSHED(pPort[i]))
                {
                    pPort[i]->ReturnBufferFunction(pPort[i], pBuffer[i]);
                    pBuffer[i] = NULL;
                    isBufferNeeded[i] = OMX_TRUE;
                    DEBUG(ASPL_MESSAGES | DEB_LEV_FULL_SEQ, "Ports are flushing,so returning buffer %i\n", (int)i);
                }
            }
            DEBUG(ASPL_MESSAGES | DEB_LEV_FULL_SEQ, "In %s 2 signalling flush all cond iF=%d,oF=%d iSemVal=%d,oSemval=%d\n",
                  __func__, isBufferNeeded[0], isBufferNeeded[1], pSem[0]->semval, pSem[1]->semval);
            tsem_up(omx_audiospl_component_Private->flush_all_condition);
            tsem_down(omx_audiospl_component_Private->flush_condition);
        }

        if (omx_audiospl_component_Private->state == OMX_StateLoaded || omx_audiospl_component_Private->state == OMX_StateInvalid)
        {
            DEBUG(ASPL_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s Buffer Management Thread is exiting\n", __func__);
            break;
        }

        if (omx_audiospl_component_Private->pProcfsDevData)
        {
            omx_audiospl_component_Private->pProcfsDevData->sSubDevInPorts.nBufferQueue = pSem[0]->semval;
            omx_audiospl_component_Private->pProcfsDevData->sSubDevOutPorts[0].nBufferQueue = pSem[1]->semval;
            omx_audiospl_component_Private->pProcfsDevData->sSubDevOutPorts[1].nBufferQueue = pSem[2]->semval;
            omx_audiospl_component_Private->pProcfsDevData->sSubDevOutPorts[2].nBufferQueue = pSem[3]->semval;
            omx_audiospl_component_Private->pProcfsDevData->sSubDevOutPorts[3].nBufferQueue = pSem[4]->semval;
        }

        for (i = 0; i < omx_audiospl_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts; i++)
        {
            if (isBufferNeeded[i] == OMX_TRUE && pSem[i]->semval > 0 && PORT_IS_ENABLED(pPort[i]))
                break;
        }

        /* no buffer to be processed */
        if (i == omx_audiospl_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts)
        {
            for (i = 0; i < omx_audiospl_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts; i++)
            {
                if (isBufferNeeded[i] == OMX_TRUE && pSem[i]->semval == 0 &&
                    omx_audiospl_component_Private->state != OMX_StateLoaded && omx_audiospl_component_Private->state != OMX_StateInvalid)
                {
                    if (!checkAnyPortBeingFlushed(omx_audiospl_component_Private))
                    {
                        DEBUG(ASPL_MESSAGES | DEB_LEV_FULL_SEQ, "Waiting for next input/output buffer %ld\n", i);
                        tsem_down(omx_audiospl_component_Private->bMgmtSem);
                        break;
                    }
                }
            }
        }

        for (i = 0; i < omx_audiospl_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts; i++)
        {
            if (pSem[i]->semval > 0 && isBufferNeeded[i] == OMX_TRUE && PORT_IS_ENABLED(pPort[i]))
            {
                DEBUG(ASPL_MESSAGES | DEB_LEV_FULL_SEQ, "Waiting for buffer %i semval=%d \n", (int)i, pSem[i]->semval);
                tsem_down(pSem[i]);
                if (pQueue[i]->nelem > 0)
                {
                    pBuffer[i] = dequeue(pQueue[i]);
                    if (pBuffer[i] == NULL)
                    {
                        if (i == nInputPortIndex)
                            DEBUG(ASPL_MESSAGES | DEB_LEV_ERR, "Had NULL input buffer!!\n");
                        else
                            DEBUG(ASPL_MESSAGES | DEB_LEV_ERR, "Had NULL output buffer!!\n");
                        break;
                    }
                    if (i == nInputPortIndex)
                    {
                        if (!checkAnyOutPortBeingEnabled(omx_audiospl_component_Private))
                            break;
                        omx_audiospl_component_Private->pMark.hMarkTargetComponent = NULL;
                        omx_audiospl_component_Private->pMark.pMarkData = NULL;
                        if (omx_audiospl_component_Private->pProcfsDevData)
                            omx_audiospl_component_Private->pProcfsDevData->sSubDevInPorts.nTimeStamp = pBuffer[0]->nTimeStamp;
                    }
                    else if (omx_audiospl_component_Private->pProcfsDevData)
                    {
                        omx_audiospl_component_Private->pProcfsDevData->sSubDevOutPorts[i - 1].nAllocSize = pBuffer[i]->nAllocLen;
                    }
                    isBufferNeeded[i] = OMX_FALSE;
                    pBuffer[i]->nOffset = 0;
                }
            }
        }

        if (isBufferNeeded[nInputPortIndex] == OMX_FALSE)
        {
            if (pBuffer[nInputPortIndex]->hMarkTargetComponent != NULL)
            {
                if ((OMX_COMPONENTTYPE *)pBuffer[nInputPortIndex]->hMarkTargetComponent == openmaxStandComp)
                {
                    /* the mark reached its target */
                    (*(omx_audiospl_component_Private->callbacks->EventHandler))
                        (openmaxStandComp, omx_audiospl_component_Private->callbackData, OMX_EventMark, 1, 0, pBuffer[nInputPortIndex]->pMarkData);
                }
                else
                {
                    omx_audiospl_component_Private->pMark.hMarkTargetComponent = pBuffer[nInputPortIndex]->hMarkTargetComponent;
                    omx_audiospl_component_Private->pMark.pMarkData = pBuffer[nInputPortIndex]->pMarkData;
                }
                for (i = 1; i < omx_audiospl_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts; i++)
                    omx_audiospl_component_Private->isMarkBuf[i] = OMX_TRUE;
                pBuffer[nInputPortIndex]->hMarkTargetComponent = NULL;
            }

            for (i = 1; i < omx_audiospl_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts; i++)
            {
                if (isBufferNeeded[i] == OMX_FALSE && omx_audiospl_component_Private->pMark.hMarkTargetComponent != NULL && omx_audiospl_component_Private->isMarkBuf[i])
                {
                    pBuffer[i]->hMarkTargetComponent = omx_audiospl_component_Private->pMark.hMarkTargetComponent;
                    pBuffer[i]->pMarkData = omx_audiospl_component_Private->pMark.pMarkData;
                    omx_audiospl_component_Private->isMarkBuf[i] = OMX_FALSE;
                }
            }

            if ((pBuffer[nInputPortIndex]->nFlags & OMX_BUFFERFLAG_EOS) == OMX_BUFFERFLAG_EOS && pBuffer[nInputPortIndex]->nFilledLen == 0)
            {
                DEBUG(ASPL_MESSAGES | DEB_LEV_FULL_SEQ, "Detected EOS flags in input buffer %p filled len=%d\n", pBuffer[nInputPortIndex], (int)pBuffer[nInputPortIndex]->nFilledLen);
                omx_audiospl_component_Private->bIsEOSReached = OMX_TRUE;
                pBuffer[nInputPortIndex]->nFlags = 0;
            }
        }

        if (omx_audiospl_component_Private->bIsEOSReached == OMX_TRUE)
        {
            for (i = 1; i < omx_audiospl_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts; i++)
            {
                if (pBuffer[i])
                {
                    pBuffer[i]->nFlags = omx_audiospl_component_Private->nEosFlags;
                    (*(omx_audiospl_component_Private->callbacks->EventHandler))
                        (openmaxStandComp, omx_audiospl_component_Private->callbackData, OMX_EventBufferFlag, i, pBuffer[i]->nFlags, NULL);
                    DEBUG(ASPL_MESSAGES | DEB_LEV_FULL_SEQ, "Returning output buffer [%d]\n", (int)i);
                    pPort[i]->ReturnBufferFunction(pPort[i], pBuffer[i]);
                    pBuffer[i] = NULL;
                    isBufferNeeded[i] = OMX_TRUE;
                }
            }
        }
        else if (omx_audiospl_component_Private->state == OMX_StateExecuting)
        {
            if (omx_audiospl_component_Private->BufferMgmtCallback)
            {
                for (i = 1; i < omx_audiospl_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts; i++)
                {
                    if (isBufferNeeded[i] == OMX_FALSE && PORT_IS_ENABLED(pPort[i]))
                    {
                        (*(omx_audiospl_component_Private->BufferMgmtCallback))(openmaxStandComp, NULL, pBuffer[i]);
                        if (pBuffer[i]->nFilledLen != 0 || (pBuffer[i]->nFlags & OMX_BUFFERFLAG_EOS) == OMX_BUFFERFLAG_EOS)
                        {
                            DEBUG(ASPL_MESSAGES | DEB_LEV_FULL_SEQ, "Returning output buffer[%d]\n", (int)i);
                            pPort[i]->ReturnBufferFunction(pPort[i], pBuffer[i]);
                            pBuffer[i] = NULL;
                            isBufferNeeded[i] = OMX_TRUE;
                        }
                    }
                }

                if (isBufferNeeded[nInputPortIndex] == OMX_FALSE && PORT_IS_ENABLED(pPort[nInputPortIndex]) && pBuffer[nInputPortIndex]->nFilledLen != 0)
                {
                    if (pBuffer[nInputPortIndex]->nOffset == 0 && updateInRdPtr(openmaxStandComp, pBuffer[nInputPortIndex]->nFilledLen))
                    {
                        for (i = 1; i < omx_audiospl_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts; i++)
                        {
                            if (PORT_IS_ENABLED(pPort[i]) && updateOutRdPtr(openmaxStandComp, pBuffer[nInputPortIndex]->nFilledLen, i)
                                && isBufferNeeded[i] == OMX_FALSE && pBuffer[i]->nFilledLen != 0)
                            {
                                DEBUG(ASPL_MESSAGES | DEB_LEV_FULL_SEQ, "Returning output buffer[%d]\n", (int)i);
                                pPort[i]->ReturnBufferFunction(pPort[i], pBuffer[i]);
                                pBuffer[i] = NULL;
                                isBufferNeeded[i] = OMX_TRUE;
                            }
                        }
                    }

                    (*(omx_audiospl_component_Private->BufferMgmtCallback))(openmaxStandComp, pBuffer[nInputPortIndex], NULL);

                    for (i = 1; i < omx_audiospl_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts; i++)
                    {
                        if (isBufferNeeded[i] == OMX_FALSE)
                        {
                            if (omx_audiospl_component_Private->nTimeOffset[i] == -1 && pBuffer[i]->nOffset != 0)
                            {
                                /* the time stamps jumped: what is there goes out */
                                pBuffer[i]->nFilledLen = pBuffer[i]->nOffset;
                                pPort[i]->ReturnBufferFunction(pPort[i], pBuffer[i]);
                                pBuffer[i] = NULL;
                                isBufferNeeded[i] = OMX_TRUE;
                            }
                            else if (PORT_IS_ENABLED(pPort[i]))
                            {
                                (*(omx_audiospl_component_Private->BufferMgmtCallback))(openmaxStandComp, NULL, pBuffer[i]);
                                if (pBuffer[i]->nFilledLen != 0 || (pBuffer[i]->nFlags & OMX_BUFFERFLAG_EOS) == OMX_BUFFERFLAG_EOS)
                                {
                                    DEBUG(ASPL_MESSAGES | DEB_LEV_FULL_SEQ, "Returning output buffer[%d]\n", (int)i);
                                    pPort[i]->ReturnBufferFunction(pPort[i], pBuffer[i]);
                                    pBuffer[i] = NULL;
                                    isBufferNeeded[i] = OMX_TRUE;
                                }
                            }
                        }
                    }
                }
            }
            else
            {
                if (pBuffer[nInputPortIndex]->nFilledLen != 0)
                    pBuffer[nInputPortIndex]->nFilledLen = 0;
            }
        }
        else
        {
            DEBUG(ASPL_MESSAGES | DEB_LEV_ERR, "In %s Received Buffer in non-Executing State(%x)\n", __func__, (int)omx_audiospl_component_Private->state);
            if (omx_audiospl_component_Private->transientState == OMX_TransStateExecutingToIdle || omx_audiospl_component_Private->transientState == OMX_TransStatePauseToIdle)
            {
                if (pBuffer[nInputPortIndex]->nFilledLen != 0)
                    pBuffer[nInputPortIndex]->nFilledLen = 0;
            }
        }

        if (isBufferNeeded[nInputPortIndex] == OMX_FALSE && pBuffer[nInputPortIndex]->nFilledLen == 0)
            isBufferNeeded[nInputPortIndex] = OMX_TRUE;

        if (omx_audiospl_component_Private->state == OMX_StatePause && !checkAnyPortBeingFlushed(omx_audiospl_component_Private))
        {
            /* waiting at paused state */
            tsem_wait(omx_audiospl_component_Private->bStateSem);
        }

        if (isBufferNeeded[nInputPortIndex] == OMX_TRUE && pBuffer[nInputPortIndex] != NULL && PORT_IS_ENABLED(pPort[nInputPortIndex]))
        {
            DEBUG(ASPL_MESSAGES | DEB_LEV_FULL_SEQ, "Input buffer returned\n");
            pPort[nInputPortIndex]->ReturnBufferFunction(pPort[nInputPortIndex], pBuffer[nInputPortIndex]);
            pBuffer[nInputPortIndex] = NULL;
        }
    }
    DEBUG(ASPL_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s,Exiting Buffer Management Thread\n", __func__);
    return NULL;
}

OMX_ERRORTYPE omx_audiospl_component_MessageHandler(OMX_COMPONENTTYPE *openmaxStandComp, internalRequestMessageType *message)
{
    omx_audiospl_component_PrivateType *omx_audiospl_component_Private = openmaxStandComp->pComponentPrivate;
    omx_base_audio_PortType *pPort;
    omx_audiospl_component_PortType *pAsplPort;
    OMX_U16 i;
    OMX_STATETYPE oldState = omx_audiospl_component_Private->state;

    DEBUG(ASPL_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);
    if (message->messageType == OMX_CommandStateSet)
    {
        if (message->messageParam == OMX_StateIdle && oldState == OMX_StateLoaded)
        {
            for (i = 0; i < omx_audiospl_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts; i++)
            {
                pPort = (omx_base_audio_PortType *)omx_audiospl_component_Private->ports[i];
                if (PORT_IS_TUNNELED(pPort) && PORT_IS_ENABLED(pPort))
                {
                    pPort->sPortParam.nBufferSize = omx_audiospl_component_Private->pAudioPcmMode.nSamplingRate / 8000 * omx_audiospl_component_Private->pAudioPcmMode.nChannels * ASPL_BUFFER_SIZE;
                    if (i == 0)
                    {
                        if (omx_audiospl_component_Private->pProcfsDevData)
                            omx_audiospl_component_Private->pProcfsDevData->sSubDevInPorts.nBufferSize = pPort->sPortParam.nBufferSize;
                    }
                    else if (omx_audiospl_component_Private->pProcfsDevData)
                    {
                        omx_audiospl_component_Private->pProcfsDevData->sSubDevOutPorts[i - 1].nBufferSize = pPort->sPortParam.nBufferSize;
                    }
                }
            }
        }
    }
    else if (message->messageType == OMX_CommandPortDisable)
    {
        if (message->messageParam > 0 && omx_audiospl_component_Private->pProcfsDevData)
            omx_audiospl_component_Private->pProcfsDevData->sSubDevOutPorts[message->messageParam - 1].bEnable = OMX_FALSE;
        pAsplPort = (omx_audiospl_component_PortType *)omx_audiospl_component_Private->ports[message->messageParam];
        pAsplPort->nRdPtr = 0;
        pAsplPort->nWrPtr = 0;
        omx_audiospl_component_Private->isMarkBuf[message->messageParam] = OMX_FALSE;
        omx_audiospl_component_Private->nTimeOffset[message->messageParam] = -1;
    }
    else if (message->messageType == OMX_CommandPortEnable)
    {
        if (message->messageParam > 0)
        {
            pPort = (omx_base_audio_PortType *)omx_audiospl_component_Private->ports[message->messageParam];
            if (PORT_IS_TUNNELED(pPort))
            {
                pPort->sPortParam.nBufferSize = omx_audiospl_component_Private->pAudioPcmMode.nSamplingRate / 8000 * omx_audiospl_component_Private->pAudioPcmMode.nChannels * ASPL_BUFFER_SIZE;
                if (omx_audiospl_component_Private->pProcfsDevData)
                    omx_audiospl_component_Private->pProcfsDevData->sSubDevOutPorts[message->messageParam - 1].nBufferSize = pPort->sPortParam.nBufferSize;
            }
            if (omx_audiospl_component_Private->pProcfsDevData)
                omx_audiospl_component_Private->pProcfsDevData->sSubDevOutPorts[message->messageParam - 1].bEnable = OMX_TRUE;
        }
    }
    return omx_base_component_MessageHandler(openmaxStandComp, message);
}
