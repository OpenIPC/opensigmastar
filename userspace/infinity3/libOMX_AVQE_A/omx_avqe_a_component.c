/*
  Voice quality component: echo cancelling, noise reduction, gain control, wind
  noise reduction and equalizer between one input and one output port. The echo
  canceller gets what is being played from the sound driver.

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
#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include "omxcore.h"
#include "omx_base_audio_port.h"
#include "omx_avqe_a_component.h"
#include "procfs.h"

#define MAX_COMPONENT_AVQE 1
#define AVQE_ROLE "audio.vqe"
#define AVQE_PORT_NUM 2
#define FRAME_SAMPLES 256
#define FRAME_BYTES (FRAME_SAMPLES * 2)
#define DELAY_BUF_SAMPLES 3840
#define INT_OUT_BUF_SIZE 32000
#define SRC_FRAME_BYTES 2048
#define MAX_AEC_MODE 15
#define EQ_POINTS 257

#define DMA_DEV "/dev/snd/dmaC0D0p"
#define DMA_IOCTL_GET_TIME _IOR('S', 0, unsigned long long)

static OMX_U32 noAVqeInstance = 0;
static OMX_U16 bEnableDebug = 0;
static OMX_U16 nAecMode = 0;
static OMX_U16 nAecGain = 1;

int globalIndex;
NameIndexType *listOfcomponentRegistered;
ComponentListType **globalComponentList;
ComponentListType **globalWaitingComponentList;

#define X4(x) x, x, x, x
#define X16(x) X4(x), X4(x), X4(x), X4(x)
#define X64(x) X16(x), X16(x), X16(x), X16(x)
OMX_S16 weight_x256[EQ_POINTS] = { X64(256), X64(256), X64(256), X64(256), 256 };

FILE *dmpfile;
FILE *dmpfile1;
FILE *dmpfile2;
FILE *dmpfile3;

extern const char *OMX_AVQE_A_version;

OMX_ERRORTYPE omx_avqe_component_Destructor(OMX_COMPONENTTYPE *openmaxStandComp);
OMX_ERRORTYPE omx_avqe_component_SetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure);
OMX_ERRORTYPE omx_avqe_component_GetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure);
OMX_ERRORTYPE omx_avqe_component_SetConfig(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nIndex, OMX_PTR pComponentConfigStructure);
OMX_ERRORTYPE omx_avqe_component_GetConfig(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nIndex, OMX_PTR pComponentConfigStructure);
void omx_avqe_component_BufferMgmtCallback(OMX_COMPONENTTYPE *openmaxStandComp, OMX_BUFFERHEADERTYPE *pInputBuffer, OMX_BUFFERHEADERTYPE *pOutputBuffer);
void omx_avqe_component_BufferMgmtCpCallback(OMX_COMPONENTTYPE *openmaxStandComp, OMX_BUFFERHEADERTYPE *pInputBuffer, OMX_BUFFERHEADERTYPE *pOutputBuffer);

void IaaAec_Printf(int x, char *y)
{
    DEBUG(AVQE_MESSAGES | DEB_LEV_FULL_SEQ, "%s \n", y);
}

/* ten values in a line; what does not fit is left out */
static void FormatEqTable(char *sTable, size_t nSize, const OMX_S16 *nEqTable)
{
    char tmp[16];
    size_t nLen = 0;
    int i, n;

    sTable[0] = '\0';
    for (i = 0; i < EQ_POINTS; i++)
    {
        n = snprintf(tmp, sizeof(tmp), "%s%d%s", i && i < EQ_POINTS - 1 && i % 10 == 0 ? "\n" : "", nEqTable[i], i < EQ_POINTS - 1 ? "," : "");
        if (nLen + n >= nSize)
            return;
        memcpy(sTable + nLen, tmp, n + 1);
        nLen += n;
    }
}

static void InitMmapedProcDeviceData(void *pMappedDevData)
{
    AVQE_PROCFS_PORTPARAM *sPortParam = ((OMX_CONFIG_PROCFS_AVQE *)pMappedDevData)->sSubDevPorts;
    AVQE_PROCFS_REFPARAM *sRefParam = &((OMX_CONFIG_PROCFS_AVQE *)pMappedDevData)->sSubDevRef;
    AVQE_PROCFS_ATTRPARAM *sAttrParam = &((OMX_CONFIG_PROCFS_AVQE *)pMappedDevData)->sSubDevAttr;

    sPortParam[0].nBufferCountActual = 2;
    sPortParam[0].nBufferSize = FRAME_BYTES * 2;
    sPortParam[0].nChannels = 2;
    sPortParam[0].nSamplingRate = 16000;
    sPortParam[0].nTimeStamp = 0;

    sPortParam[1].nBufferCountActual = 2;
    sPortParam[1].nBufferSize = FRAME_BYTES;
    sPortParam[1].nChannels = 1;
    sPortParam[1].nSamplingRate = 16000;
    sPortParam[1].nTimeStamp = 0;

    sRefParam->nChannels = 2;
    sRefParam->nSamplingRate = 16000;

    sAttrParam->bAec = 0;
    sAttrParam->bNr = 0;
    sAttrParam->nNrLevel = 2;
    sAttrParam->bAgc = 0;
    sAttrParam->nAgcLevel = -12;
    sAttrParam->nWnrMode = 0;
    sAttrParam->bEq = 0;
    FormatEqTable((char *)sAttrParam->sEqTable, sizeof(sAttrParam->sEqTable), weight_x256);
    ((OMX_CONFIG_PROCFS_AVQE *)pMappedDevData)->bActive = OMX_TRUE;
}

#define PORT_OFFSET(n, m) (offsetof(OMX_CONFIG_PROCFS_AVQE, sSubDevPorts) + (n) * sizeof(AVQE_PROCFS_PORTPARAM) + offsetof(AVQE_PROCFS_PORTPARAM, m))
#define REF_OFFSET(m) offsetof(OMX_CONFIG_PROCFS_AVQE, sSubDevRef.m)
#define ATTR_OFFSET(m) offsetof(OMX_CONFIG_PROCFS_AVQE, sSubDevAttr.m)

OMX_ERRORTYPE FormatAvqeProcDevice(MS_PROC_DEV hProcDev)
{
    OMX_ERRORTYPE err = OMX_ErrorNone;
    void *subDevPorts[2];
    void *subDevRef;
    void *subDevAttr;

    subDevPorts[0] = OMX_Procfs_CreateSubDevice(hProcDev, "iPort");
    if (!subDevPorts[0])
        return OMX_ErrorBadParameter;
    subDevPorts[1] = OMX_Procfs_CreateSubDevice(hProcDev, "oPort");
    if (!subDevPorts[1])
        return OMX_ErrorBadParameter;
    subDevRef = OMX_Procfs_CreateSubDevice(hProcDev, "reference");
    if (!subDevRef)
        return OMX_ErrorBadParameter;
    subDevAttr = OMX_Procfs_CreateSubDevice(hProcDev, "attribute");
    if (!subDevAttr)
        return OMX_ErrorBadParameter;

    OMX_Procfs_CreateAttribute(hProcDev, "Active", offsetof(OMX_CONFIG_PROCFS_AVQE, bActive), MS_PROC_ATTR_UINT);

    OMX_Procfs_CreateAttribute(subDevPorts[0], "BufferCount", PORT_OFFSET(0, nBufferCountActual), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(subDevPorts[0], "MinBufferSize", PORT_OFFSET(0, nBufferSize), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(subDevPorts[0], "Channels", PORT_OFFSET(0, nChannels), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(subDevPorts[0], "SamplingRate", PORT_OFFSET(0, nSamplingRate), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(subDevPorts[0], "TimeStamp", PORT_OFFSET(0, nTimeStamp), MS_PROC_ATTR_ULLONG);

    OMX_Procfs_CreateAttribute(subDevPorts[1], "BufferCount", PORT_OFFSET(1, nBufferCountActual), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(subDevPorts[1], "MinBufferSize", PORT_OFFSET(1, nBufferSize), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(subDevPorts[1], "Channels", PORT_OFFSET(1, nChannels), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(subDevPorts[1], "SamplingRate", PORT_OFFSET(1, nSamplingRate), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(subDevPorts[1], "TimeStamp", PORT_OFFSET(1, nTimeStamp), MS_PROC_ATTR_ULLONG);

    OMX_Procfs_CreateAttribute(subDevRef, "Channels", REF_OFFSET(nChannels), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(subDevRef, "SamplingRate", REF_OFFSET(nSamplingRate), MS_PROC_ATTR_UINT);

    OMX_Procfs_CreateAttribute(subDevAttr, "AecEnable", ATTR_OFFSET(bAec), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(subDevAttr, "NrEnable", ATTR_OFFSET(bNr), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(subDevAttr, "NrLevel", ATTR_OFFSET(nNrLevel), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(subDevAttr, "AgcEnable", ATTR_OFFSET(bAgc), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(subDevAttr, "AgcLevel", ATTR_OFFSET(nAgcLevel), MS_PROC_ATTR_INT);
    OMX_Procfs_CreateAttribute(subDevAttr, "WnrMode", ATTR_OFFSET(nWnrMode), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(subDevAttr, "EqEnable", ATTR_OFFSET(bEq), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(subDevAttr, "EqTable", ATTR_OFFSET(sEqTable), MS_PROC_ATTR_STRING);
    return err;
}

OMX_ERRORTYPE omx_avqe_component_sphenhLibInit(omx_avqe_component_PrivateType *omx_avqe_component_Private)
{
    OMX_U16 aec_ver_year, aec_ver_date, aec_ver_time;
    OMX_U32 buf_size;
    OMX_S16 err;

    DEBUG(AVQE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    IaaAec_GetLibVersion(&aec_ver_year, &aec_ver_date, &aec_ver_time);
    DEBUG(DEFAULT_MESSAGES | AVQE_MESSAGES, "AEC Version %x.%x.%x \n", aec_ver_year, aec_ver_date, aec_ver_time);
    IaaApc_GetLibVersion(&aec_ver_year, &aec_ver_date, &aec_ver_time);
    DEBUG(DEFAULT_MESSAGES | AVQE_MESSAGES, "APC Version %x.%x.%x \n", aec_ver_year, aec_ver_date, aec_ver_time);

    omx_avqe_component_Private->ap_aec_struct.point_number = FRAME_SAMPLES;
    omx_avqe_component_Private->ap_aec_struct.nearend_channel = 1;
    omx_avqe_component_Private->ap_aec_struct.farend_channel = 1;
    buf_size = IaaAec_GetBufferSize();
    if (buf_size == 0)
    {
        omx_avqe_component_Private->aecWorkingBuffer = NULL;
    }
    else
    {
        omx_avqe_component_Private->aecWorkingBuffer = malloc(buf_size);
        if (omx_avqe_component_Private->aecWorkingBuffer == NULL)
        {
            DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "%s allocate AEC buffer fail\n", __func__);
            return OMX_ErrorInsufficientResources;
        }
    }
    err = IaaAec_Init(omx_avqe_component_Private->aecWorkingBuffer, &omx_avqe_component_Private->ap_aec_struct);
    if (err == -1)
    {
        DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "AEC Lib init failed!!\n");
        return OMX_ErrorUndefined;
    }
    IaaAec_SetGenDRInputBufEn(0);
    IaaAec_SetDRInputBufAddress(NULL, 0);
    omx_avqe_component_Private->bAecInit = OMX_TRUE;

    omx_avqe_component_Private->ap_struct.point_number = FRAME_SAMPLES;
    omx_avqe_component_Private->ap_struct.channel = 1;
    omx_avqe_component_Private->ap_struct.beamforming_en = 1;
    buf_size = IaaApc_GetBufferSize();
    if (buf_size == 0)
    {
        omx_avqe_component_Private->apcWorkingBuffer = NULL;
    }
    else
    {
        omx_avqe_component_Private->apcWorkingBuffer = malloc(buf_size);
        if (omx_avqe_component_Private->apcWorkingBuffer == NULL)
        {
            DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "%s allocate APC buffer fail\n", __func__);
            return OMX_ErrorInsufficientResources;
        }
    }
    err = IaaApc_Init(omx_avqe_component_Private->apcWorkingBuffer, &omx_avqe_component_Private->ap_struct);
    if (err == -1)
    {
        DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "APC Lib init failed!!\n");
        return OMX_ErrorUndefined;
    }
    omx_avqe_component_Private->bApcInit = OMX_TRUE;
    IaaApc_SetDereverbMode(AP_DR_IN_FROM_INSIDE);
    IaaApc_SetNrEnable(0);
    IaaApc_SetNrSmoothLevel(10);
    IaaApc_SetAgcTargetPowerIndB(-12);
    IaaApc_SetAgcEnable(0);
    omx_avqe_component_Private->pAgc.nTargetGain = -12;
    omx_avqe_component_Private->pNr.nLevel = 20;

    omx_avqe_component_Private->src_struct.WaveIn_srate = SRATE_16K;
    omx_avqe_component_Private->src_struct.channel = 2;

    omx_avqe_component_Private->wnr_params.point_number = FRAME_SAMPLES;
    omx_avqe_component_Private->wnr_params.channel = 1;
    omx_avqe_component_Private->wnr_params.beamforming_en = 0;
    omx_avqe_component_Private->wnr_params.fs = 16000;
    omx_avqe_component_Private->wnr_params.fc = 800;
    omx_avqe_component_Private->wnr_params.nf_degree = 100;
    buf_size = IaaWnr_GetBufferSize();
    if (buf_size == 0)
    {
        omx_avqe_component_Private->wnrWorkingBuffer = NULL;
    }
    else
    {
        omx_avqe_component_Private->wnrWorkingBuffer = malloc(buf_size);
        if (omx_avqe_component_Private->wnrWorkingBuffer == NULL)
        {
            DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "%s allocate WNR buffer fail\n", __func__);
            return OMX_ErrorInsufficientResources;
        }
    }

    memset(omx_avqe_component_Private->AecDlBuf, 0, sizeof(omx_avqe_component_Private->AecDlBuf));
    memset(omx_avqe_component_Private->AecUlBuf, 0, sizeof(omx_avqe_component_Private->AecUlBuf));
    memset(omx_avqe_component_Private->AecRefBuf, 0, sizeof(omx_avqe_component_Private->AecRefBuf));

    DEBUG(AVQE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s\n", __func__);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE omx_avqe_component_Constructor(OMX_COMPONENTTYPE *openmaxStandComp, OMX_STRING cComponentName)
{
    OMX_ERRORTYPE err = OMX_ErrorNone;
    omx_avqe_component_PrivateType *omx_avqe_component_Private;
    omx_avqe_component_PortType *pPort;
    OMX_U32 i;
    char strProp[32];
    char *pPath;
    char dbgPath[35] = ".";
    char filename[50];

    DEBUG(DEFAULT_MESSAGES | AVQE_MESSAGES, "%s\n", OMX_AVQE_A_version);
    DEBUG(AVQE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);
    if (noAVqeInstance + 1 > MAX_COMPONENT_AVQE)
        return OMX_ErrorInsufficientResources;

    if (!openmaxStandComp->pComponentPrivate)
    {
        DEBUG(AVQE_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s, allocating component\n", __func__);
        openmaxStandComp->pComponentPrivate = calloc(1, sizeof(omx_avqe_component_PrivateType));
        if (openmaxStandComp->pComponentPrivate == NULL)
            return OMX_ErrorInsufficientResources;
    }
    else
    {
        DEBUG(AVQE_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s, Error Component %p Already Allocated\n", __func__, openmaxStandComp->pComponentPrivate);
    }

    omx_avqe_component_Private = openmaxStandComp->pComponentPrivate;
    omx_avqe_component_Private->ports = NULL;
    err = omx_base_filter_Constructor(openmaxStandComp, cComponentName);

    omx_avqe_component_Private->sPortTypesParam[OMX_PortDomainAudio].nStartPortNumber = 0;
    omx_avqe_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts = AVQE_PORT_NUM;

    if (omx_avqe_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts && !omx_avqe_component_Private->ports)
    {
        omx_avqe_component_Private->ports = calloc(omx_avqe_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts, sizeof(omx_base_PortType *));
        if (!omx_avqe_component_Private->ports)
            return OMX_ErrorInsufficientResources;
        for (i = 0; i < omx_avqe_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts; i++)
        {
            omx_avqe_component_Private->ports[i] = calloc(1, sizeof(omx_avqe_component_PortType));
            if (!omx_avqe_component_Private->ports[i])
                return OMX_ErrorInsufficientResources;
        }
    }
    else
    {
        return OMX_ErrorInvalidComponent;
    }

    base_audio_port_Constructor(openmaxStandComp, &omx_avqe_component_Private->ports[0], 0, OMX_TRUE);
    base_audio_port_Constructor(openmaxStandComp, &omx_avqe_component_Private->ports[1], 1, OMX_FALSE);

    for (i = 0; i < omx_avqe_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts; i++)
    {
        pPort = (omx_avqe_component_PortType *)omx_avqe_component_Private->ports[i];
        setHeader(&pPort->pAudioPcmMode, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
        pPort->pAudioPcmMode.nPortIndex = i;
        pPort->pAudioPcmMode.eNumData = OMX_NumericalDataSigned;
        pPort->pAudioPcmMode.eEndian = OMX_EndianLittle;
        pPort->pAudioPcmMode.bInterleaved = OMX_TRUE;
        pPort->pAudioPcmMode.nBitPerSample = 16;
        pPort->pAudioPcmMode.nSamplingRate = 16000;
        pPort->pAudioPcmMode.ePCMMode = OMX_AUDIO_PCMModeLinear;
        if (i == omx_avqe_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts - 1)
        {
            pPort->pAudioPcmMode.nChannels = 1;
            pPort->pAudioPcmMode.eChannelMapping[0] = OMX_AUDIO_ChannelCF;
            pPort->sPortParam.nBufferSize = FRAME_BYTES;
        }
        else
        {
            pPort->pAudioPcmMode.nChannels = 2;
            pPort->pAudioPcmMode.eChannelMapping[0] = OMX_AUDIO_ChannelLF;
            pPort->pAudioPcmMode.eChannelMapping[1] = OMX_AUDIO_ChannelRF;
            pPort->sPortParam.nBufferSize = FRAME_BYTES * 2;
        }
    }

    omx_avqe_component_Private->destructor = omx_avqe_component_Destructor;
    openmaxStandComp->SetParameter = omx_avqe_component_SetParameter;
    openmaxStandComp->GetParameter = omx_avqe_component_GetParameter;
    openmaxStandComp->GetConfig = omx_avqe_component_GetConfig;
    openmaxStandComp->SetConfig = omx_avqe_component_SetConfig;
    omx_avqe_component_Private->BufferMgmtCallback = omx_avqe_component_BufferMgmtCallback;

    memset(omx_avqe_component_Private->aecDelayDlBuf, 0, sizeof(omx_avqe_component_Private->aecDelayDlBuf));
    omx_avqe_component_Private->nDelayBufWrPos = 0;
    omx_avqe_component_Private->nDelayBufRdPos = 0;
    omx_avqe_component_Private->tmpUlBufLen = 0;

    omx_avqe_component_Private->intOutBuf = malloc(INT_OUT_BUF_SIZE);
    if (omx_avqe_component_Private->intOutBuf == NULL)
    {
        DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "%s allocate internal buffer fail\n", __func__);
        return OMX_ErrorInsufficientResources;
    }
    memset(omx_avqe_component_Private->intOutBuf, 0, INT_OUT_BUF_SIZE);
    omx_avqe_component_Private->nIntOutBufWrPos = 0;
    omx_avqe_component_Private->nIntOutBufRdPos = 0;
    omx_avqe_component_Private->nIntOutBufFilledLen = 0;
    omx_avqe_component_Private->tmpOutBuf = NULL;
    omx_avqe_component_Private->nTmpOutBufLen = 0;
    omx_avqe_component_Private->nTmpOutBufWrPos = 0;
    omx_avqe_component_Private->nTmpOutBufRdPos = 0;
    omx_avqe_component_Private->nTmpOutBufFilledLen = 0;
    omx_avqe_component_Private->nIntOutTimeBase = 0;
    omx_avqe_component_Private->nTimeBase = 0;
    omx_avqe_component_Private->dmaFd = 0;
    omx_avqe_component_Private->nSinkTimeBase = 0;
    omx_avqe_component_Private->nSrcTimeBase = 0;
    omx_avqe_component_Private->nSrcTimeStamp = 0;

    setHeader(&omx_avqe_component_Private->pAec, sizeof(OMX_AUDIO_CONFIG_ECHOCANCELATIONTYPE));
    setHeader(&omx_avqe_component_Private->pNr, sizeof(OMX_AUDIO_CONFIG_NOISEREDUCTIONTYPE));
    setHeader(&omx_avqe_component_Private->pAgc, sizeof(OMX_AUDIO_CONFIG_AGCTYPE));
    setHeader(&omx_avqe_component_Private->pWnr, sizeof(OMX_AUDIO_CONFIG_WINDNOISEREDUCTIONTYPE));
    setHeader(&omx_avqe_component_Private->pEq, sizeof(OMX_AUDIO_CONFIG_MSEQUALIZERTYPE));
    omx_avqe_component_Private->pAec.eEchoCancelation = OMX_AUDIO_EchoCanOff;
    omx_avqe_component_Private->pNr.bNoiseReduction = OMX_FALSE;
    omx_avqe_component_Private->pAgc.bAgc = OMX_FALSE;
    omx_avqe_component_Private->pWnr.eWindNoiseReduction = OMX_AUDIO_WNROff;
    omx_avqe_component_Private->pEq.bEnable = OMX_FALSE;
    memcpy(omx_avqe_component_Private->pEq.nEqTable, weight_x256, sizeof(weight_x256));

    omx_avqe_component_Private->bUpdatePtr = OMX_FALSE;
    omx_avqe_component_Private->bAecInit = OMX_FALSE;
    omx_avqe_component_Private->bApcInit = OMX_FALSE;
    omx_avqe_component_Private->bWnrInit = OMX_FALSE;
    omx_avqe_component_Private->bSrcInit = OMX_FALSE;

    err = omx_avqe_component_sphenhLibInit(omx_avqe_component_Private);
    if (err != OMX_ErrorNone)
    {
        DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "Speech enhancement library init failed\n");
        return err;
    }

    pPort = (omx_avqe_component_PortType *)omx_avqe_component_Private->ports[0];
    memcpy(&omx_avqe_component_Private->pAudioRefPcmMode, &pPort->pAudioPcmMode, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));

    omx_avqe_component_Private->pProcfsDevData = OMX_Procfs_Init(openmaxStandComp, sizeof(OMX_CONFIG_PROCFS_AVQE), FormatAvqeProcDevice);
    if (omx_avqe_component_Private->pProcfsDevData)
        InitMmapedProcDeviceData(omx_avqe_component_Private->pProcfsDevData);

    _OMX_PropertyGet("mstar.omx.avqe.aecmode", strProp, "4");
    nAecMode = strtol(strProp, NULL, 10);
    if (nAecMode > MAX_AEC_MODE)
    {
        DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "mode %d out of range!\n", nAecMode);
        nAecMode = MAX_AEC_MODE;
    }
    _OMX_PropertyGet("mstar.omx.avqe.aecgain", strProp, "1");
    nAecGain = strtol(strProp, NULL, 10);
    DEBUG(DEFAULT_MESSAGES | AVQE_MESSAGES, "AEC SW Gain %d\n", nAecGain);

    _OMX_PropertyGet("mstar.omx.avqe.dbg.enable", strProp, "0");
    bEnableDebug = strtol(strProp, NULL, 10);
    DEBUG(DEFAULT_MESSAGES | AVQE_MESSAGES, "Debug Enable %d!!!!\n", bEnableDebug);

    pPath = getenv("AVQE_DBG_PATH");
    if (pPath != NULL)
    {
        if (strlen(pPath) >= sizeof(dbgPath))
            DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "%s input path is too long!!\n", pPath);
        else if (strlen(pPath) > 0)
            strcpy(dbgPath, pPath);
    }

    if (bEnableDebug)
    {
        sprintf(filename, "%s/NearEnd.pcm", dbgPath);
        dmpfile = fopen(filename, "wb");
        if (dmpfile == NULL)
            DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "Open dumpfile fail\n");
        sprintf(filename, "%s/FarEnd.pcm", dbgPath);
        dmpfile1 = fopen(filename, "wb");
        if (dmpfile1 == NULL)
            DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "Open dumpfile fail\n");
        sprintf(filename, "%s/RefFarEnd.pcm", dbgPath);
        dmpfile2 = fopen(filename, "wb");
        if (dmpfile2 == NULL)
            DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "Open dumpfile fail\n");
        sprintf(filename, "%s/AecOut.pcm", dbgPath);
        dmpfile3 = fopen(filename, "wb");
        if (dmpfile3 == NULL)
            DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "Open dumpfile fail\n");
    }
    pthread_mutex_init(&omx_avqe_component_Private->buf_mutex, NULL);
    noAVqeInstance++;

    DEBUG(AVQE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s\n", __func__);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE omx_avqe_component_Destructor(OMX_COMPONENTTYPE *openmaxStandComp)
{
    omx_avqe_component_PrivateType *omx_avqe_component_Private = openmaxStandComp->pComponentPrivate;
    OMX_U32 i;

    DEBUG(AVQE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);
    if (omx_avqe_component_Private->pProcfsDevData)
        OMX_Procfs_Deinit(openmaxStandComp, omx_avqe_component_Private->pProcfsDevData);
    omx_base_filter_Destructor(openmaxStandComp);

    if (omx_avqe_component_Private->ports)
    {
        for (i = 0; i < omx_avqe_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts; i++)
        {
            if (omx_avqe_component_Private->ports[i])
                omx_avqe_component_Private->ports[i]->PortDestructor(omx_avqe_component_Private->ports[i]);
        }
        free(omx_avqe_component_Private->ports);
        omx_avqe_component_Private->ports = NULL;
    }

    if (omx_avqe_component_Private->bAecInit)
        IaaAec_Free();
    if (omx_avqe_component_Private->bApcInit)
        IaaApc_Free();
    if (omx_avqe_component_Private->bSrcInit)
        IaaSrc_Release(omx_avqe_component_Private->src_handle);
    if (omx_avqe_component_Private->bWnrInit)
        IaaWnr_Release();

    if (omx_avqe_component_Private->aecWorkingBuffer)
        free(omx_avqe_component_Private->aecWorkingBuffer);
    if (omx_avqe_component_Private->apcWorkingBuffer)
        free(omx_avqe_component_Private->apcWorkingBuffer);
    if (omx_avqe_component_Private->srcWorkingBuffer)
        free(omx_avqe_component_Private->srcWorkingBuffer);
    if (omx_avqe_component_Private->wnrWorkingBuffer)
        free(omx_avqe_component_Private->wnrWorkingBuffer);
    if (omx_avqe_component_Private->intOutBuf)
        free(omx_avqe_component_Private->intOutBuf);
    if (omx_avqe_component_Private->tmpOutBuf)
        free(omx_avqe_component_Private->tmpOutBuf);

    if (bEnableDebug)
    {
        if (dmpfile)
            fclose(dmpfile);
        if (dmpfile1)
            fclose(dmpfile1);
        if (dmpfile2)
            fclose(dmpfile2);
        if (dmpfile3)
            fclose(dmpfile3);
    }
    pthread_mutex_destroy(&omx_avqe_component_Private->buf_mutex);
    noAVqeInstance--;
    DEBUG(AVQE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s\n", __func__);
    return OMX_ErrorNone;
}

/* num is in bytes of the source */
void chn_memcpy16(void *destination, const void *source, size_t num, int inCh, int outCh, OMX_AUDIO_CHANNELTYPE *eChannelMapping)
{
    int i;
    short int *dst = destination;
    short int *src = (short int *)source;
    int chsel;

    if (inCh == 2 && outCh == 1)
    {
        chsel = eChannelMapping[0] == OMX_AUDIO_ChannelLF ? 0 : 1;
        for (i = 0; i < num / 4; i++)
            dst[i] = src[2 * i + chsel];
    }
    else if (inCh == 1 && outCh == 2)
    {
        for (i = 0; i < num / 2; i++)
            dst[2 * i] = dst[2 * i + 1] = src[i];
    }
    else
    {
        memcpy(destination, source, num);
    }
}

void ReInitParam(OMX_COMPONENTTYPE *openmaxStandComp)
{
    omx_avqe_component_PrivateType *omx_avqe_component_Private;

    DEBUG(AVQE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);
    omx_avqe_component_Private = openmaxStandComp->pComponentPrivate;
    omx_avqe_component_Private->nDelayBufWrPos = 0;
    omx_avqe_component_Private->nDelayBufRdPos = 0;
    omx_avqe_component_Private->nIntOutBufWrPos = 0;
    omx_avqe_component_Private->nIntOutBufRdPos = 0;
    omx_avqe_component_Private->nIntOutBufFilledLen = 0;
    omx_avqe_component_Private->nTmpOutBufWrPos = 0;
    omx_avqe_component_Private->nTmpOutBufRdPos = 0;
    omx_avqe_component_Private->nTmpOutBufFilledLen = 0;
    omx_avqe_component_Private->nIntOutTimeBase = 0;
    DEBUG(AVQE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s\n", __func__);
}

void OpenDmaDev(OMX_COMPONENTTYPE *openmaxStandComp)
{
    omx_avqe_component_PrivateType *omx_avqe_component_Private = openmaxStandComp->pComponentPrivate;

    DEBUG(AVQE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);
    if (omx_avqe_component_Private->dmaFd <= 0)
    {
        omx_avqe_component_Private->dmaFd = open(DMA_DEV, O_RDONLY);
        if (omx_avqe_component_Private->dmaFd <= 0)
            DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "Open Dma Dev failed\n");
        else
            omx_avqe_component_Private->bUpdatePtr = OMX_TRUE;
    }
    DEBUG(AVQE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s\n", __func__);
}

void CloseDmaDev(OMX_COMPONENTTYPE *openmaxStandComp)
{
    omx_avqe_component_PrivateType *omx_avqe_component_Private = openmaxStandComp->pComponentPrivate;

    DEBUG(AVQE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);
    if (omx_avqe_component_Private->dmaFd)
        close(omx_avqe_component_Private->dmaFd);
    omx_avqe_component_Private->dmaFd = 0;
    ReInitParam(openmaxStandComp);
    DEBUG(AVQE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s\n", __func__);
}

#define WRAP_POS(n) ((n) >= INT_OUT_BUF_SIZE ? (n) - INT_OUT_BUF_SIZE : (n))

/* resamples the played sound from tmpOutBuf into intOutBuf */
void SrcProcess(OMX_COMPONENTTYPE *openmaxStandComp)
{
    OMX_S16 inSrcBuf[1024];
    OMX_S16 outSrcBuf[2048];
    omx_avqe_component_PrivateType *omx_avqe_component_Private = openmaxStandComp->pComponentPrivate;
    OMX_U32 nTmpRdPos = omx_avqe_component_Private->nTmpOutBufRdPos;
    OMX_U32 nWrPos = WRAP_POS(omx_avqe_component_Private->nIntOutBufWrPos);
    OMX_U16 nRefChNum = omx_avqe_component_Private->pAudioRefPcmMode.nChannels;
    OMX_U32 nRefSr = omx_avqe_component_Private->pAudioRefPcmMode.nSamplingRate;
    omx_avqe_component_PortType *pInPort = (omx_avqe_component_PortType *)omx_avqe_component_Private->ports[0];
    OMX_U32 nInSr = pInPort->pAudioPcmMode.nSamplingRate;
    OMX_U32 nOutFrameSize = SRC_FRAME_BYTES * nInSr / nRefSr + 1;
    OMX_S32 nLen;
    OMX_S32 nRetFrameSize;

    if (omx_avqe_component_Private->nIntOutBufFilledLen + nOutFrameSize > INT_OUT_BUF_SIZE)
        return;

    while (omx_avqe_component_Private->nTmpOutBufFilledLen > SRC_FRAME_BYTES &&
           omx_avqe_component_Private->nIntOutBufFilledLen + nOutFrameSize <= INT_OUT_BUF_SIZE)
    {
        nLen = omx_avqe_component_Private->nTmpOutBufLen - nTmpRdPos;
        if (nTmpRdPos + SRC_FRAME_BYTES > omx_avqe_component_Private->nTmpOutBufLen)
        {
            memcpy(inSrcBuf, omx_avqe_component_Private->tmpOutBuf + nTmpRdPos, nLen);
            nTmpRdPos = SRC_FRAME_BYTES - nLen;
            memcpy(inSrcBuf + nLen / 2, omx_avqe_component_Private->tmpOutBuf, nTmpRdPos);
        }
        else
        {
            memcpy(inSrcBuf, omx_avqe_component_Private->tmpOutBuf + nTmpRdPos, SRC_FRAME_BYTES);
            nTmpRdPos += SRC_FRAME_BYTES;
            if (nTmpRdPos == omx_avqe_component_Private->nTmpOutBufLen)
                nTmpRdPos = 0;
        }
        omx_avqe_component_Private->nTmpOutBufFilledLen -= SRC_FRAME_BYTES;

        nRetFrameSize = IaaSrc_Run(omx_avqe_component_Private->src_handle, inSrcBuf, outSrcBuf, SRC_FRAME_BYTES / 2 / nRefChNum) * 2;
        nLen = INT_OUT_BUF_SIZE - nWrPos;
        if (nWrPos + nRetFrameSize > INT_OUT_BUF_SIZE)
        {
            memcpy(omx_avqe_component_Private->intOutBuf + nWrPos, outSrcBuf, nLen);
            nWrPos = nRetFrameSize - nLen;
            memcpy(omx_avqe_component_Private->intOutBuf, outSrcBuf + nLen / 2, nOutFrameSize - nLen);
        }
        else
        {
            memcpy(omx_avqe_component_Private->intOutBuf + nWrPos, outSrcBuf, nRetFrameSize);
            nWrPos += nRetFrameSize;
            if (nWrPos == INT_OUT_BUF_SIZE)
                nWrPos = 0;
        }
        omx_avqe_component_Private->nIntOutBufFilledLen += nRetFrameSize;
    }
    omx_avqe_component_Private->nTmpOutBufRdPos = nTmpRdPos;
    omx_avqe_component_Private->nIntOutBufWrPos = nWrPos;
}

/* takes what the sound driver plays into the ring buffer */
void WriteIntOutBuf(OMX_COMPONENTTYPE *openmaxStandComp, OMX_TICKS nCurTimeBase)
{
    OMX_S64 nShift;
    OMX_S32 count;
    OMX_U32 nWrPos;
    OMX_U32 nCurPos;
    OMX_S32 nLen;
    omx_avqe_component_PrivateType *omx_avqe_component_Private = openmaxStandComp->pComponentPrivate;
    omx_avqe_component_PortType *pInPort = (omx_avqe_component_PortType *)omx_avqe_component_Private->ports[0];
    OMX_U16 nRefChNum = omx_avqe_component_Private->pAudioRefPcmMode.nChannels;
    OMX_U32 nRefSr = omx_avqe_component_Private->pAudioRefPcmMode.nSamplingRate;
    OMX_U32 nInSr = pInPort->pAudioPcmMode.nSamplingRate;
    OMX_U32 nBufSize;
    OMX_U8 *pOutBuf;
    OMX_U32 nFilledLen;
    OMX_U32 nFrameSize;

    if (omx_avqe_component_Private->bUpdatePtr)
    {
        nShift = (nCurTimeBase - omx_avqe_component_Private->nSinkTimeBase) * nRefSr * nRefChNum / 500000;
        nShift += omx_avqe_component_Private->nIntOutBufFilledLen * nRefSr / nInSr;
        if (nRefSr != nInSr)
            nShift += omx_avqe_component_Private->nTmpOutBufFilledLen;
        nShift = nShift >> nRefChNum << nRefChNum;
        if (nShift < 0)
            return;
        if (lseek(omx_avqe_component_Private->dmaFd, nShift, SEEK_SET) < 0)
        {
            DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "lseek err=0x%x\n", errno);
            CloseDmaDev(openmaxStandComp);
        }
        omx_avqe_component_Private->bUpdatePtr = OMX_FALSE;
    }

    if (nRefSr == nInSr)
    {
        nBufSize = INT_OUT_BUF_SIZE;
        pOutBuf = omx_avqe_component_Private->intOutBuf;
        nWrPos = omx_avqe_component_Private->nIntOutBufWrPos;
        nFilledLen = omx_avqe_component_Private->nIntOutBufFilledLen;
        nFrameSize = nRefChNum * FRAME_BYTES;
    }
    else
    {
        nBufSize = omx_avqe_component_Private->nTmpOutBufLen;
        pOutBuf = omx_avqe_component_Private->tmpOutBuf;
        nWrPos = omx_avqe_component_Private->nTmpOutBufWrPos;
        nFilledLen = omx_avqe_component_Private->nTmpOutBufFilledLen;
        nFrameSize = SRC_FRAME_BYTES;
    }

    nLen = nBufSize - nFilledLen;
    if (omx_avqe_component_Private->dmaFd > 0 && nLen > 0)
    {
        nCurPos = nWrPos >= nBufSize ? nWrPos - nBufSize : nWrPos;
        if (nCurPos + nLen > nBufSize)
        {
            count = read(omx_avqe_component_Private->dmaFd, pOutBuf + nCurPos, nBufSize - nCurPos);
            if (count == nBufSize - nCurPos)
            {
                nWrPos += count;
                nFilledLen += count;
                nLen -= count;
                count = read(omx_avqe_component_Private->dmaFd, pOutBuf, nLen);
            }
        }
        else
        {
            count = read(omx_avqe_component_Private->dmaFd, pOutBuf + nCurPos, nLen);
        }

        while (count < 0)
        {
            if (errno == EOVERFLOW)
            {
                DEBUG(AVQE_MESSAGES | DEB_LEV_FULL_SEQ, "errno==EOVERFLOW\n");
                nCurPos = nWrPos >= nBufSize ? nWrPos - nBufSize : nWrPos;
                nLen = nFrameSize;
                if (nCurPos + nLen > nBufSize)
                {
                    memset(pOutBuf + nCurPos, 0, nBufSize - nCurPos);
                    nLen = nCurPos + nLen - nBufSize;
                    nCurPos = 0;
                }
                memset(pOutBuf + nCurPos, 0, nLen);
                nFilledLen += nFrameSize;
                count = lseek(omx_avqe_component_Private->dmaFd, nFrameSize, SEEK_CUR);
                nWrPos += nFrameSize;
                if (nFilledLen + nFrameSize > nBufSize)
                {
                    count = 0;
                    break;
                }
                if (count < 0)
                {
                    DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "lseek err=0x%x\n", errno);
                    CloseDmaDev(openmaxStandComp);
                    count = 0;
                    break;
                }
                nLen = nBufSize - nFilledLen;
                nCurPos = nWrPos >= nBufSize ? nWrPos - nBufSize : nWrPos;
                if (nCurPos + nLen > nBufSize)
                {
                    count = read(omx_avqe_component_Private->dmaFd, pOutBuf + nCurPos, nBufSize - nCurPos);
                    if (count == nBufSize - nCurPos)
                    {
                        nWrPos += count;
                        nFilledLen += count;
                        nLen -= count;
                        count = read(omx_avqe_component_Private->dmaFd, pOutBuf, nLen);
                    }
                }
                else
                {
                    count = read(omx_avqe_component_Private->dmaFd, pOutBuf + nCurPos, nLen);
                }
            }
            else
            {
                DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "read err=0x%x\n", errno);
                CloseDmaDev(openmaxStandComp);
                count = 0;
                break;
            }
        }
        nWrPos += count;
        nFilledLen += count;
    }

    if (nRefSr == nInSr)
    {
        omx_avqe_component_Private->nIntOutBufWrPos = nWrPos >= nBufSize ? nWrPos - nBufSize : nWrPos;
        omx_avqe_component_Private->nIntOutBufFilledLen = nFilledLen;
    }
    else
    {
        omx_avqe_component_Private->nTmpOutBufWrPos = nWrPos >= nBufSize ? nWrPos - nBufSize : nWrPos;
        omx_avqe_component_Private->nTmpOutBufFilledLen = nFilledLen;
        SrcProcess(openmaxStandComp);
    }
}

/* keeps at least one frame of played sound in the ring buffer, silence when there is none */
void UpdateIntOutBuf(OMX_COMPONENTTYPE *openmaxStandComp)
{
    OMX_ERRORTYPE err;
    OMX_TICKS nCurTimeBase;
    OMX_TICKS nTimeOffset = 0;
    OMX_U32 nWrPos;
    OMX_U32 nCurPos;
    OMX_S32 nLen;
    omx_avqe_component_PrivateType *omx_avqe_component_Private = openmaxStandComp->pComponentPrivate;
    OMX_U16 nRefChNum = omx_avqe_component_Private->pAudioRefPcmMode.nChannels;
    unsigned long long nTime;

    if (omx_avqe_component_Private->nIntOutBufFilledLen == INT_OUT_BUF_SIZE ||
        omx_avqe_component_Private->nIntOutBufFilledLen + nRefChNum * FRAME_BYTES > INT_OUT_BUF_SIZE)
        return;

    if (omx_avqe_component_Private->bAbsTimeMode)
        nCurTimeBase = omx_avqe_component_Private->nTimeBase;
    else
        nCurTimeBase = omx_avqe_component_Private->nTimeBase + omx_avqe_component_Private->nSrcTimeBase;

    if (omx_avqe_component_Private->nIntOutBufFilledLen)
        nTimeOffset = (OMX_TICKS)omx_avqe_component_Private->nIntOutBufFilledLen / (nRefChNum * 2) * 1000000 / 16000;

    if (omx_avqe_component_Private->dmaFd <= 0)
        OpenDmaDev(openmaxStandComp);
    if (omx_avqe_component_Private->dmaFd > 0)
    {
        err = ioctl(omx_avqe_component_Private->dmaFd, DMA_IOCTL_GET_TIME, &nTime);
        if (err != 0)
        {
            DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "Get Time Failed errno=0x%x\n", errno);
        }
        else
        {
            if (nTime == 0)
                CloseDmaDev(openmaxStandComp);
            omx_avqe_component_Private->nSinkTimeBase = nTime;
        }
    }

    nWrPos = omx_avqe_component_Private->nIntOutBufWrPos;
    if (omx_avqe_component_Private->nIntOutTimeBase == 0 && omx_avqe_component_Private->nSinkTimeBase != 0)
    {
        DEBUG(DEFAULT_MESSAGES | AVQE_MESSAGES, "AEC nSinkTimeBase %lld\n", omx_avqe_component_Private->nSinkTimeBase);
        omx_avqe_component_Private->nIntOutTimeBase = omx_avqe_component_Private->nSinkTimeBase;
    }
    else if (omx_avqe_component_Private->nIntOutTimeBase != omx_avqe_component_Private->nSinkTimeBase)
    {
        DEBUG(AVQE_MESSAGES | DEB_LEV_SIMPLE_SEQ, "nSinkTimeBase %lld,nIntOutTimeBase %lld\n", omx_avqe_component_Private->nSinkTimeBase, omx_avqe_component_Private->nIntOutTimeBase);
        if (nCurTimeBase + nTimeOffset < omx_avqe_component_Private->nSinkTimeBase)
        {
            nCurPos = WRAP_POS(nWrPos);
            nLen = (omx_avqe_component_Private->nSinkTimeBase - (nCurTimeBase + nTimeOffset)) * 32000 * nRefChNum / 1000000;
            nLen = nLen >> nRefChNum << nRefChNum;
            if (nLen >= INT_OUT_BUF_SIZE - omx_avqe_component_Private->nIntOutBufFilledLen)
            {
                if (nLen == INT_OUT_BUF_SIZE - omx_avqe_component_Private->nIntOutBufFilledLen)
                    omx_avqe_component_Private->nIntOutTimeBase = omx_avqe_component_Private->nSinkTimeBase;
                nLen = INT_OUT_BUF_SIZE - omx_avqe_component_Private->nIntOutBufFilledLen;
                if (nCurPos + nLen > INT_OUT_BUF_SIZE)
                {
                    memset(omx_avqe_component_Private->intOutBuf + nCurPos, 0, INT_OUT_BUF_SIZE - nCurPos);
                    nLen = nCurPos + nLen - INT_OUT_BUF_SIZE;
                    nCurPos = 0;
                }
                memset(omx_avqe_component_Private->intOutBuf + nCurPos, 0, nLen);
                nWrPos += nLen;
                omx_avqe_component_Private->nIntOutBufFilledLen += nLen;
                omx_avqe_component_Private->nIntOutBufWrPos = WRAP_POS(nWrPos);
                DEBUG(AVQE_MESSAGES | DEB_LEV_FULL_SEQ, "Out of %s\n", __func__);
                return;
            }
            if (nCurPos + nLen > INT_OUT_BUF_SIZE)
            {
                memset(omx_avqe_component_Private->intOutBuf + nCurPos, 0, INT_OUT_BUF_SIZE - nCurPos);
                nLen = nCurPos + nLen - INT_OUT_BUF_SIZE;
                nCurPos = 0;
            }
            memset(omx_avqe_component_Private->intOutBuf + nCurPos, 0, nLen);
            nWrPos += nLen;
            omx_avqe_component_Private->nIntOutBufFilledLen += nLen;
            omx_avqe_component_Private->nIntOutTimeBase = omx_avqe_component_Private->nSinkTimeBase;
            omx_avqe_component_Private->bUpdatePtr = OMX_TRUE;
            omx_avqe_component_Private->nIntOutBufWrPos = nWrPos;
        }
    }

    if (omx_avqe_component_Private->dmaFd == 0 && omx_avqe_component_Private->nIntOutTimeBase != 0)
        OpenDmaDev(openmaxStandComp);
    if (omx_avqe_component_Private->dmaFd != 0)
    {
        WriteIntOutBuf(openmaxStandComp, nCurTimeBase);
        nWrPos = omx_avqe_component_Private->nIntOutBufWrPos;
    }

    if (omx_avqe_component_Private->nIntOutBufFilledLen < nRefChNum * FRAME_BYTES)
    {
        nCurPos = WRAP_POS(nWrPos);
        nLen = nRefChNum * FRAME_BYTES - omx_avqe_component_Private->nIntOutBufFilledLen;
        DEBUG(AVQE_MESSAGES | DEB_LEV_FULL_SEQ, "zero padding %ld\n", nLen);
        if (nCurPos + nLen > INT_OUT_BUF_SIZE)
        {
            memset(omx_avqe_component_Private->intOutBuf + nCurPos, 0, INT_OUT_BUF_SIZE - nCurPos);
            nLen = nCurPos + nLen - INT_OUT_BUF_SIZE;
            nCurPos = 0;
        }
        memset(omx_avqe_component_Private->intOutBuf + nCurPos, 0, nLen);
        nLen = nRefChNum * FRAME_BYTES - omx_avqe_component_Private->nIntOutBufFilledLen;
        nWrPos += nLen;
        if (omx_avqe_component_Private->dmaFd > 0)
        {
            if (lseek(omx_avqe_component_Private->dmaFd, nLen, SEEK_CUR) < 0)
            {
                DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "lseek err=0x%x\n", errno);
                CloseDmaDev(openmaxStandComp);
            }
        }
        omx_avqe_component_Private->nIntOutBufFilledLen = nRefChNum * FRAME_BYTES;
    }
    omx_avqe_component_Private->nIntOutBufWrPos = WRAP_POS(nWrPos);
}

void GetRefBuf(OMX_COMPONENTTYPE *openmaxStandComp, OMX_S16 *pOutBuf)
{
    omx_avqe_component_PrivateType *omx_avqe_component_Private = openmaxStandComp->pComponentPrivate;
    OMX_AUDIO_CHANNELTYPE eChannelMapping[2];
    OMX_U16 nRefChNum = omx_avqe_component_Private->pAudioRefPcmMode.nChannels;
    OMX_S32 nLen = 0;

    eChannelMapping[0] = OMX_AUDIO_ChannelLF;
    eChannelMapping[1] = OMX_AUDIO_ChannelRF;
    if (INT_OUT_BUF_SIZE - omx_avqe_component_Private->nIntOutBufRdPos < nRefChNum * FRAME_BYTES)
    {
        nLen = INT_OUT_BUF_SIZE - omx_avqe_component_Private->nIntOutBufRdPos;
        chn_memcpy16(pOutBuf, omx_avqe_component_Private->intOutBuf + omx_avqe_component_Private->nIntOutBufRdPos, nLen, nRefChNum, 1, eChannelMapping);
        omx_avqe_component_Private->nIntOutBufRdPos = 0;
    }
    chn_memcpy16(pOutBuf + nLen / (nRefChNum * 2), omx_avqe_component_Private->intOutBuf + omx_avqe_component_Private->nIntOutBufRdPos,
                 nRefChNum * FRAME_BYTES - nLen, nRefChNum, 1, eChannelMapping);
    omx_avqe_component_Private->nIntOutBufRdPos += nRefChNum * FRAME_BYTES - nLen;
    if (omx_avqe_component_Private->nIntOutBufRdPos == INT_OUT_BUF_SIZE)
        omx_avqe_component_Private->nIntOutBufRdPos = 0;
    omx_avqe_component_Private->nIntOutBufFilledLen -= nRefChNum * FRAME_BYTES;
}

/* the recorded sound jumped forward by tDiff us: moves the delay line and the played sound */
void SyncPos(OMX_COMPONENTTYPE *openmaxStandComp, OMX_TICKS tDiff)
{
    omx_avqe_component_PrivateType *omx_avqe_component_Private = openmaxStandComp->pComponentPrivate;
    OMX_TICKS nDiffTime = tDiff;
    OMX_U16 nWrPos = omx_avqe_component_Private->nDelayBufWrPos;
    OMX_U32 nRdPos;
    OMX_S64 nShift;
    OMX_U16 nRefChNum = omx_avqe_component_Private->pAudioRefPcmMode.nChannels;

    DEBUG(AVQE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);
    omx_avqe_component_Private->tmpUlBufLen = 0;

    if (nDiffTime >= 240000)
    {
        memset(omx_avqe_component_Private->aecDelayDlBuf, 0, sizeof(omx_avqe_component_Private->aecDelayDlBuf));
        omx_avqe_component_Private->nDelayBufWrPos = 0;
        omx_avqe_component_Private->nDelayBufRdPos = 0;
    }
    else
    {
        nShift = nDiffTime * 16000 / 1000000;
        if (nWrPos + nShift > DELAY_BUF_SAMPLES)
        {
            memset(omx_avqe_component_Private->aecDelayDlBuf + nWrPos, 0, (DELAY_BUF_SAMPLES - nWrPos) * 2);
            nShift -= DELAY_BUF_SAMPLES - nWrPos;
            nWrPos = 0;
        }
        memset(omx_avqe_component_Private->aecDelayDlBuf + nWrPos, 0, nShift * 2);
        omx_avqe_component_Private->nDelayBufWrPos = nWrPos + nShift;
        omx_avqe_component_Private->nDelayBufRdPos = omx_avqe_component_Private->nDelayBufWrPos;
        if (omx_avqe_component_Private->nDelayBufRdPos < 0)
            omx_avqe_component_Private->nDelayBufRdPos += DELAY_BUF_SAMPLES;
    }

    nRdPos = omx_avqe_component_Private->nIntOutBufRdPos;
    if (nDiffTime >= (OMX_TICKS)omx_avqe_component_Private->nIntOutBufFilledLen * 1000000 / (nRefChNum * 32000))
    {
        omx_avqe_component_Private->nIntOutBufWrPos = 0;
        omx_avqe_component_Private->nIntOutBufRdPos = 0;
        omx_avqe_component_Private->nIntOutBufFilledLen = 0;
        omx_avqe_component_Private->nTmpOutBufWrPos = 0;
        omx_avqe_component_Private->nTmpOutBufRdPos = 0;
        omx_avqe_component_Private->nTmpOutBufFilledLen = 0;
        omx_avqe_component_Private->nIntOutTimeBase = 0;
    }
    else
    {
        nShift = nDiffTime * 32000 * nRefChNum / 1000000;
        nShift = nShift >> nRefChNum << nRefChNum;
        nRdPos += nShift;
        omx_avqe_component_Private->nIntOutBufFilledLen -= nShift;
        omx_avqe_component_Private->nIntOutBufRdPos = WRAP_POS(nRdPos);
    }
    DEBUG(AVQE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s\n", __func__);
}

static void DumpFrame(FILE *file, const OMX_S16 *pBuffer)
{
    if (file)
        fwrite(pBuffer, 1, FRAME_BYTES, file);
}

void omx_avqe_component_BufferMgmtCallback(OMX_COMPONENTTYPE *openmaxStandComp, OMX_BUFFERHEADERTYPE *pInputBuffer, OMX_BUFFERHEADERTYPE *pOutputBuffer)
{
    omx_avqe_component_PrivateType *omx_avqe_component_Private = openmaxStandComp->pComponentPrivate;
    OMX_U16 needLen;
    omx_avqe_component_PortType *pUlPort;
    omx_avqe_component_PortType *pOutPort;
    OMX_U16 nUlChNum;
    OMX_U16 nOutChNum;
    OMX_TICKS nTimeOffset;
    OMX_S16 ret;
    OMX_BOOL bAgc, bNr, bWnr, bAec;
    OMX_TIME_CONFIG_TIMESTAMPTYPE sRefTimeStamp;
    OMX_AUDIO_CONFIG_ABSTIMEMODETYPE sAbsTimeMode;
    OMX_U16 i;
    OMX_S32 nTmpValue;

    bAec = omx_avqe_component_Private->pAec.eEchoCancelation == OMX_AUDIO_EchoCanOff ? OMX_FALSE : OMX_TRUE;
    bNr = omx_avqe_component_Private->pNr.bNoiseReduction;
    bAgc = omx_avqe_component_Private->pAgc.bAgc;
    bWnr = omx_avqe_component_Private->pWnr.eWindNoiseReduction == OMX_AUDIO_WNROff ? OMX_FALSE : OMX_TRUE;

    pUlPort = (omx_avqe_component_PortType *)omx_avqe_component_Private->ports[0];
    pOutPort = (omx_avqe_component_PortType *)omx_avqe_component_Private->ports[1];
    nUlChNum = pUlPort->pAudioPcmMode.nChannels;
    nOutChNum = pOutPort->pAudioPcmMode.nChannels;

    if (pOutputBuffer->nAllocLen < nOutChNum * FRAME_BYTES)
    {
        DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "Output buffer too small!!!\r\n");
        return;
    }

    if (omx_avqe_component_Private->nSrcTimeBase == 0 && pUlPort->hTunneledComponent != NULL)
    {
        setHeader(&sAbsTimeMode, sizeof(OMX_AUDIO_CONFIG_ABSTIMEMODETYPE));
        OMX_GetParameter(pUlPort->hTunneledComponent, OMX_IndexParamAudioAbsTimeMode, &sAbsTimeMode);
        omx_avqe_component_Private->bAbsTimeMode = sAbsTimeMode.bAbsTimeMode;
        OMX_GetConfig(pUlPort->hTunneledComponent, OMX_IndexConfigTimeCurrentAudioReference, &sRefTimeStamp);
        omx_avqe_component_Private->nSrcTimeBase = sRefTimeStamp.nTimestamp;
        DEBUG(AVQE_MESSAGES | DEB_LEV_FULL_SEQ, "Src Base %lld\n", omx_avqe_component_Private->nSrcTimeBase);
    }

    if (omx_avqe_component_Private->nTimeBase == 0)
    {
        omx_avqe_component_Private->nTimeBase = pInputBuffer->nTimeStamp;
        omx_avqe_component_Private->nSrcTimeStamp = pInputBuffer->nTimeStamp;
    }
    else if (pInputBuffer->nOffset == 0)
    {
        if (pInputBuffer->nTimeStamp < omx_avqe_component_Private->nSrcTimeStamp)
        {
            DEBUG(AVQE_MESSAGES | DEB_LEV_SIMPLE_SEQ, "Recaculate ms0 %lld to %lld\n", omx_avqe_component_Private->nTimeBase, pInputBuffer->nTimeStamp);
            if (pUlPort->hTunneledComponent != NULL)
            {
                OMX_GetConfig(pUlPort->hTunneledComponent, OMX_IndexConfigTimeCurrentAudioReference, &sRefTimeStamp);
                omx_avqe_component_Private->nSrcTimeBase = sRefTimeStamp.nTimestamp;
            }
            else
            {
                omx_avqe_component_Private->nSrcTimeBase = 0;
            }
            omx_avqe_component_Private->nTimeBase = pInputBuffer->nTimeStamp;
            if (bAec)
            {
                ReInitParam(openmaxStandComp);
                omx_avqe_component_Private->bUpdatePtr = OMX_TRUE;
            }
        }
        else
        {
            nTimeOffset = (OMX_TICKS)(OMX_S16)(omx_avqe_component_Private->tmpUlBufLen / 2) * 1000000 / pUlPort->pAudioPcmMode.nSamplingRate;
            if (omx_avqe_component_Private->nTimeBase + nTimeOffset < pInputBuffer->nTimeStamp)
            {
                DEBUG(AVQE_MESSAGES | DEB_LEV_SIMPLE_SEQ, "Recaculate ms1 %lld to %lld\n", omx_avqe_component_Private->nTimeBase, pInputBuffer->nTimeStamp);
                nTimeOffset = pInputBuffer->nTimeStamp - (omx_avqe_component_Private->nTimeBase + nTimeOffset);
                omx_avqe_component_Private->nTimeBase = pInputBuffer->nTimeStamp;
                if (bAec)
                {
                    SyncPos(openmaxStandComp, nTimeOffset);
                    omx_avqe_component_Private->bUpdatePtr = OMX_TRUE;
                }
            }
        }
        omx_avqe_component_Private->nSrcTimeStamp = pInputBuffer->nTimeStamp;
        if (omx_avqe_component_Private->pProcfsDevData)
            omx_avqe_component_Private->pProcfsDevData->sSubDevPorts[0].nTimeStamp = pInputBuffer->nTimeStamp;
    }

    pOutputBuffer->nTimeStamp = omx_avqe_component_Private->nTimeBase;
    if (omx_avqe_component_Private->pProcfsDevData)
        omx_avqe_component_Private->pProcfsDevData->sSubDevPorts[1].nTimeStamp = pOutputBuffer->nTimeStamp;

    if (bAec)
        UpdateIntOutBuf(openmaxStandComp);

    /* a frame of the recorded sound, one channel; an incomplete one waits in tmpUlBuf */
    if (omx_avqe_component_Private->tmpUlBufLen)
    {
        if (omx_avqe_component_Private->tmpUlBufLen + pInputBuffer->nFilledLen / nUlChNum < FRAME_BYTES)
        {
            needLen = pInputBuffer->nFilledLen;
            chn_memcpy16(omx_avqe_component_Private->tmpUlBuf + omx_avqe_component_Private->tmpUlBufLen / 2, pInputBuffer->pBuffer + pInputBuffer->nOffset,
                         needLen, nUlChNum, 1, pUlPort->pAudioPcmMode.eChannelMapping);
            pInputBuffer->nFilledLen = 0;
            pInputBuffer->nOffset = 0;
            omx_avqe_component_Private->tmpUlBufLen += needLen / nUlChNum;
            return;
        }
        needLen = (FRAME_BYTES - omx_avqe_component_Private->tmpUlBufLen) * nUlChNum;
        memcpy(omx_avqe_component_Private->AecUlBuf, omx_avqe_component_Private->tmpUlBuf, omx_avqe_component_Private->tmpUlBufLen);
        chn_memcpy16(omx_avqe_component_Private->AecUlBuf + omx_avqe_component_Private->tmpUlBufLen / 2, pInputBuffer->pBuffer + pInputBuffer->nOffset,
                     needLen, nUlChNum, 1, pUlPort->pAudioPcmMode.eChannelMapping);
        omx_avqe_component_Private->tmpUlBufLen = 0;
        pInputBuffer->nOffset += needLen;
        pInputBuffer->nFilledLen -= needLen;
    }
    else
    {
        if (pInputBuffer->nFilledLen < nUlChNum * FRAME_BYTES)
        {
            needLen = pInputBuffer->nFilledLen;
            chn_memcpy16(omx_avqe_component_Private->tmpUlBuf, pInputBuffer->pBuffer + pInputBuffer->nOffset, needLen, nUlChNum, 1, pUlPort->pAudioPcmMode.eChannelMapping);
            pInputBuffer->nOffset = 0;
            pInputBuffer->nFilledLen = 0;
            omx_avqe_component_Private->tmpUlBufLen = needLen / nUlChNum;
            return;
        }
        chn_memcpy16(omx_avqe_component_Private->AecUlBuf, pInputBuffer->pBuffer + pInputBuffer->nOffset, nUlChNum * FRAME_BYTES, nUlChNum, 1, pUlPort->pAudioPcmMode.eChannelMapping);
        pInputBuffer->nOffset += nUlChNum * FRAME_BYTES;
        pInputBuffer->nFilledLen -= nUlChNum * FRAME_BYTES;
    }

    if (bAec)
    {
        GetRefBuf(openmaxStandComp, omx_avqe_component_Private->AecDlBuf);

        if (omx_avqe_component_Private->nDelayBufWrPos + FRAME_SAMPLES > DELAY_BUF_SAMPLES)
        {
            needLen = DELAY_BUF_SAMPLES - omx_avqe_component_Private->nDelayBufWrPos;
            memcpy(omx_avqe_component_Private->aecDelayDlBuf + omx_avqe_component_Private->nDelayBufWrPos, omx_avqe_component_Private->AecDlBuf, needLen * 2);
            omx_avqe_component_Private->nDelayBufWrPos = FRAME_SAMPLES - needLen;
            memcpy(omx_avqe_component_Private->aecDelayDlBuf, omx_avqe_component_Private->AecDlBuf + needLen, (OMX_U16)omx_avqe_component_Private->nDelayBufWrPos * 2);
        }
        else
        {
            memcpy(omx_avqe_component_Private->aecDelayDlBuf + omx_avqe_component_Private->nDelayBufWrPos, omx_avqe_component_Private->AecDlBuf, FRAME_BYTES);
            omx_avqe_component_Private->nDelayBufWrPos += FRAME_SAMPLES;
        }
        if (omx_avqe_component_Private->nDelayBufRdPos + FRAME_SAMPLES > DELAY_BUF_SAMPLES)
        {
            needLen = DELAY_BUF_SAMPLES - omx_avqe_component_Private->nDelayBufRdPos;
            memcpy(omx_avqe_component_Private->AecRefBuf, omx_avqe_component_Private->aecDelayDlBuf + omx_avqe_component_Private->nDelayBufRdPos, needLen * 2);
            memcpy(omx_avqe_component_Private->AecRefBuf + needLen, omx_avqe_component_Private->aecDelayDlBuf, (FRAME_SAMPLES - needLen) * 2);
            omx_avqe_component_Private->nDelayBufRdPos = FRAME_SAMPLES - needLen;
        }
        else
        {
            memcpy(omx_avqe_component_Private->AecRefBuf, omx_avqe_component_Private->aecDelayDlBuf + omx_avqe_component_Private->nDelayBufRdPos, FRAME_BYTES);
            omx_avqe_component_Private->nDelayBufRdPos += FRAME_SAMPLES;
        }
    }

    if (bEnableDebug && (bAec || bNr || bAgc || bWnr))
        DumpFrame(dmpfile, omx_avqe_component_Private->AecUlBuf);
    if (bEnableDebug && bAec)
    {
        DumpFrame(dmpfile1, omx_avqe_component_Private->AecDlBuf);
        DumpFrame(dmpfile2, omx_avqe_component_Private->AecRefBuf);
    }

    ret = IaaApc_AgcRun(omx_avqe_component_Private->AecUlBuf);
    if (ret < 0)
        DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "Agc failed ret = %d\n", ret);
    if (bAec)
    {
        ret = IaaAec_Run(omx_avqe_component_Private->AecUlBuf, omx_avqe_component_Private->AecRefBuf);
        if (ret < 0)
            DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "Aec failed ret = %d\n", ret);
    }
    if (nAecGain != 1)
    {
        for (i = 0; i < FRAME_SAMPLES; i++)
        {
            nTmpValue = omx_avqe_component_Private->AecUlBuf[i] * nAecGain;
            if (nTmpValue < -32768)
                nTmpValue = -32768;
            if (nTmpValue > 32767)
                nTmpValue = 32767;
            omx_avqe_component_Private->AecUlBuf[i] = nTmpValue;
        }
    }
    ret = IaaWnr_Run(omx_avqe_component_Private->AecUlBuf);
    if (ret < 0)
        DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "Wnr failed ret = %d\n", ret);
    ret = IaaApc_Run(omx_avqe_component_Private->AecUlBuf);
    if (ret < 0)
        DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "Apc failed ret = %d\n", ret);

    if (bEnableDebug && (bAec || bNr || bAgc || bWnr))
        DumpFrame(dmpfile3, omx_avqe_component_Private->AecUlBuf);

    chn_memcpy16(pOutputBuffer->pBuffer, omx_avqe_component_Private->AecUlBuf, FRAME_BYTES, 1, nOutChNum, NULL);
    pOutputBuffer->nFilledLen = nOutChNum * FRAME_BYTES;
    pthread_mutex_lock(&omx_avqe_component_Private->buf_mutex);
    memcpy(omx_avqe_component_Private->curOutBuf, pOutputBuffer->pBuffer, pOutputBuffer->nFilledLen);
    pthread_mutex_unlock(&omx_avqe_component_Private->buf_mutex);
    omx_avqe_component_Private->nTimeBase += omx_avqe_component_Private->nTimeInterval;

    if (pInputBuffer->nFilledLen == 0)
        pInputBuffer->nOffset = 0;
}

/* other sampling rates than 8 and 16 kHz: only copies */
void omx_avqe_component_BufferMgmtCpCallback(OMX_COMPONENTTYPE *openmaxStandComp, OMX_BUFFERHEADERTYPE *pInputBuffer, OMX_BUFFERHEADERTYPE *pOutputBuffer)
{
    omx_avqe_component_PrivateType *omx_avqe_component_Private = openmaxStandComp->pComponentPrivate;
    OMX_U32 sampleSize;
    omx_avqe_component_PortType *pInPort = (omx_avqe_component_PortType *)omx_avqe_component_Private->ports[0];
    omx_avqe_component_PortType *pOutPort = (omx_avqe_component_PortType *)omx_avqe_component_Private->ports[1];
    OMX_U16 nInChNum = pInPort->pAudioPcmMode.nChannels;
    OMX_U16 nOutChNum = pOutPort->pAudioPcmMode.nChannels;
    OMX_TICKS nTimeOffset;

    nTimeOffset = pInputBuffer->nOffset / (pInPort->pAudioPcmMode.nChannels * 2) * 1000000 / pInPort->pAudioPcmMode.nSamplingRate;
    if (pOutputBuffer->nOffset == 0)
        pOutputBuffer->nTimeStamp = pInputBuffer->nTimeStamp + nTimeOffset;
    if (omx_avqe_component_Private->pProcfsDevData)
    {
        omx_avqe_component_Private->pProcfsDevData->sSubDevPorts[0].nTimeStamp = pInputBuffer->nTimeStamp;
        omx_avqe_component_Private->pProcfsDevData->sSubDevPorts[1].nTimeStamp = pOutputBuffer->nTimeStamp;
    }

    sampleSize = pInputBuffer->nFilledLen;
    if (sampleSize / nInChNum * nOutChNum >= nOutChNum * FRAME_BYTES - pOutputBuffer->nOffset)
        sampleSize = (nOutChNum * FRAME_BYTES - pOutputBuffer->nOffset) * nInChNum / nOutChNum;

    chn_memcpy16(pOutputBuffer->pBuffer + pOutputBuffer->nOffset, pInputBuffer->pBuffer + pInputBuffer->nOffset, sampleSize, nInChNum, nOutChNum, pInPort->pAudioPcmMode.eChannelMapping);
    pInputBuffer->nFilledLen -= sampleSize;
    if (pInputBuffer->nFilledLen == 0)
        pInputBuffer->nOffset = 0;
    else
        pInputBuffer->nOffset += sampleSize;
    pOutputBuffer->nOffset += sampleSize / nInChNum * nOutChNum;
    if (pOutputBuffer->nOffset == nOutChNum * FRAME_BYTES)
    {
        pOutputBuffer->nFilledLen = nOutChNum * FRAME_BYTES;
        pOutputBuffer->nOffset = 0;
        pthread_mutex_lock(&omx_avqe_component_Private->buf_mutex);
        memcpy(omx_avqe_component_Private->curOutBuf, pOutputBuffer->pBuffer, pOutputBuffer->nFilledLen);
        pthread_mutex_unlock(&omx_avqe_component_Private->buf_mutex);
    }
}

#define CHECK_SAMPLE_RATES() \
    do { \
        if (iPort->pAudioPcmMode.nSamplingRate != 8000 && iPort->pAudioPcmMode.nSamplingRate != 16000) \
        { \
            DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "Input sample rate not support!!\n"); \
            return OMX_ErrorUndefined; \
        } \
        if (oPort->pAudioPcmMode.nSamplingRate != 8000 && oPort->pAudioPcmMode.nSamplingRate != 16000) \
        { \
            DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "Output sample rate not support!!\n"); \
            return OMX_ErrorUndefined; \
        } \
        if (iPort->pAudioPcmMode.nSamplingRate != oPort->pAudioPcmMode.nSamplingRate) \
        { \
            DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "Sample rate mismatch!!\n"); \
            return OMX_ErrorUndefined; \
        } \
    } while (0)

OMX_ERRORTYPE omx_avqe_component_SetConfig(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nIndex, OMX_PTR pComponentConfigStructure)
{
    OMX_AUDIO_CONFIG_ECHOCANCELATIONTYPE *pAec;
    OMX_AUDIO_CONFIG_NOISEREDUCTIONTYPE *pNr;
    OMX_AUDIO_CONFIG_AGCTYPE *pAgc;
    OMX_AUDIO_CONFIG_WINDNOISEREDUCTIONTYPE *pWnr;
    OMX_AUDIO_CONFIG_MSEQUALIZERTYPE *pEq;
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_avqe_component_PrivateType *omx_avqe_component_Private = openmaxStandComp->pComponentPrivate;
    OMX_TIME_CONFIG_TIMESTAMPTYPE *sRefTimeStamp;
    OMX_ERRORTYPE err = OMX_ErrorNone;
    omx_avqe_component_PortType *iPort;
    omx_avqe_component_PortType *oPort;
    AVQE_PROCFS_ATTRPARAM *sAttrParam = NULL;

    if (omx_avqe_component_Private->pProcfsDevData)
        sAttrParam = &omx_avqe_component_Private->pProcfsDevData->sSubDevAttr;

    DEBUG(AVQE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);
    switch (nIndex)
    {
    case OMX_IndexConfigAudioEchoCancelation:
        iPort = (omx_avqe_component_PortType *)omx_avqe_component_Private->ports[0];
        oPort = (omx_avqe_component_PortType *)omx_avqe_component_Private->ports[1];
        CHECK_SAMPLE_RATES();
        pAec = pComponentConfigStructure;
        if (pAec->eEchoCancelation == OMX_AUDIO_EchoCanOff)
        {
            DEBUG(AVQE_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s OMX_AUDIO_EchoCanOff\n", __func__);
            if (sAttrParam)
                sAttrParam->bAec = 0;
        }
        else if (pAec->eEchoCancelation == OMX_AUDIO_EchoCanNormal)
        {
            DEBUG(AVQE_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s OMX_AUDIO_EchoCanNormal\n", __func__);
            if (omx_avqe_component_Private->bAecInit)
            {
                if (sAttrParam)
                    sAttrParam->bAec = 1;
                IaaAec_Reset(omx_avqe_component_Private->aecWorkingBuffer, &omx_avqe_component_Private->ap_aec_struct);
                IaaAec_SetGenDRInputBufEn(0);
                IaaAec_SetDRInputBufAddress(NULL, 0);
                IaaAec_SetMode(nAecMode);
                DEBUG(DEFAULT_MESSAGES | AVQE_MESSAGES, "AEC mode %d!!\n", nAecMode);
                ReInitParam(openmaxStandComp);
                omx_avqe_component_Private->bUpdatePtr = OMX_TRUE;
            }
        }
        else
        {
            return OMX_ErrorBadParameter;
        }
        memcpy(&omx_avqe_component_Private->pAec, pAec, sizeof(OMX_AUDIO_CONFIG_ECHOCANCELATIONTYPE));
        break;

    case OMX_IndexConfigAudioNoiseReduction:
        iPort = (omx_avqe_component_PortType *)omx_avqe_component_Private->ports[0];
        oPort = (omx_avqe_component_PortType *)omx_avqe_component_Private->ports[1];
        CHECK_SAMPLE_RATES();
        pNr = pComponentConfigStructure;
        if (pNr->bNoiseReduction == OMX_FALSE)
        {
            DEBUG(AVQE_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s NR OFF\n", __func__);
            IaaApc_SetNrEnable(0);
            if (sAttrParam)
                sAttrParam->bNr = 0;
        }
        else if (pNr->bNoiseReduction == OMX_TRUE)
        {
            DEBUG(AVQE_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s NR ON\n", __func__);
            IaaApc_SetNrEnable(1);
            if (sAttrParam)
                sAttrParam->bNr = 1;
        }
        else
        {
            return OMX_ErrorBadParameter;
        }
        if (pNr->nLevel <= 30)
        {
            DEBUG(AVQE_MESSAGES | DEB_LEV_SIMPLE_SEQ, "NR level %d!!\n", pNr->nLevel);
            IaaApc_SetNrMode(pNr->nLevel);
            if (sAttrParam)
                sAttrParam->nNrLevel = pNr->nLevel;
        }
        else
        {
            DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "Support NR level from 0~30!!\n");
            return OMX_ErrorBadParameter;
        }
        memcpy(&omx_avqe_component_Private->pNr, pNr, sizeof(OMX_AUDIO_CONFIG_NOISEREDUCTIONTYPE));
        break;

    case OMX_IndexConfigAudioAutoGainControl:
        iPort = (omx_avqe_component_PortType *)omx_avqe_component_Private->ports[0];
        oPort = (omx_avqe_component_PortType *)omx_avqe_component_Private->ports[1];
        CHECK_SAMPLE_RATES();
        pAgc = pComponentConfigStructure;
        if (pAgc->bAgc == OMX_FALSE)
        {
            DEBUG(AVQE_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s AGC OFF\n", __func__);
            IaaApc_SetAgcEnable(0);
            if (sAttrParam)
                sAttrParam->bAgc = 0;
        }
        else if (pAgc->bAgc == OMX_TRUE)
        {
            DEBUG(AVQE_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s AGC ON\n", __func__);
            IaaApc_SetAgcEnable(1);
            if (sAttrParam)
                sAttrParam->bAgc = 1;
        }
        else
        {
            return OMX_ErrorBadParameter;
        }
        if (pAgc->nTargetGain <= 0 && pAgc->nTargetGain >= -80)
        {
            DEBUG(AVQE_MESSAGES | DEB_LEV_SIMPLE_SEQ, "AGC gain %d!!\n", pAgc->nTargetGain);
            IaaApc_SetAgcTargetPowerIndB(pAgc->nTargetGain);
            if (sAttrParam)
                sAttrParam->nAgcLevel = pAgc->nTargetGain;
        }
        else
        {
            DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "Support AGC gain from 0~-80!!\n");
            return OMX_ErrorBadParameter;
        }
        memcpy(&omx_avqe_component_Private->pAgc, pAgc, sizeof(OMX_AUDIO_CONFIG_AGCTYPE));
        break;

    case OMX_IndexConfigTimeCurrentAudioReference:
        sRefTimeStamp = pComponentConfigStructure;
        omx_avqe_component_Private->nSinkTimeBase = sRefTimeStamp->nTimestamp;
        break;

    case OMX_IndexConfigAudioWindNoiseReduction:
        iPort = (omx_avqe_component_PortType *)omx_avqe_component_Private->ports[0];
        oPort = (omx_avqe_component_PortType *)omx_avqe_component_Private->ports[1];
        CHECK_SAMPLE_RATES();
        pWnr = pComponentConfigStructure;
        switch (pWnr->eWindNoiseReduction)
        {
        case OMX_AUDIO_WNROff:
            DEBUG(AVQE_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s WNR OFF\n", __func__);
            IaaWnr_SetWnrEnable(0);
            break;
        case OMX_AUDIO_WNRNormal:
            DEBUG(AVQE_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s WNR Normal\n", __func__);
            IaaWnr_SetWnrEnable(1);
            IaaWnr_SetNoiseFilterEnable(0);
            IaaWnr_SetHpfEnable(1);
            break;
        case OMX_AUDIO_WNRPlusNF:
            DEBUG(AVQE_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s WNR Plus NF\n", __func__);
            IaaWnr_SetWnrEnable(1);
            IaaWnr_SetHpfEnable(1);
            IaaWnr_SetNoiseFilterEnable(1);
            break;
        default:
            return OMX_ErrorBadParameter;
        }
        if (sAttrParam)
            sAttrParam->nWnrMode = pWnr->eWindNoiseReduction;
        memcpy(&omx_avqe_component_Private->pWnr, pWnr, sizeof(OMX_AUDIO_CONFIG_WINDNOISEREDUCTIONTYPE));
        break;

    case OMX_IndexConfigAudioEqualizer:
        iPort = (omx_avqe_component_PortType *)omx_avqe_component_Private->ports[0];
        oPort = (omx_avqe_component_PortType *)omx_avqe_component_Private->ports[1];
        if (iPort->pAudioPcmMode.nSamplingRate != oPort->pAudioPcmMode.nSamplingRate)
        {
            DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "Sample rate mismatch!!\n");
            return OMX_ErrorUndefined;
        }
        pEq = pComponentConfigStructure;
        if (IaaApc_SetEqEnable(pEq->bEnable, pEq->nEqTable))
        {
            DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "Error in Eq Setting!!\n");
            return OMX_ErrorBadParameter;
        }
        if (sAttrParam)
        {
            sAttrParam->bEq = pEq->bEnable ? 1 : 0;
            FormatEqTable((char *)sAttrParam->sEqTable, sizeof(sAttrParam->sEqTable), pEq->nEqTable);
        }
        memcpy(&omx_avqe_component_Private->pEq, pEq, sizeof(OMX_AUDIO_CONFIG_MSEQUALIZERTYPE));
        break;

    default:
        return omx_base_component_SetConfig(hComponent, nIndex, pComponentConfigStructure);
    }
    return err;
}

OMX_U16 GetVrms(OMX_S16 *pBuffer, OMX_U16 nChannel)
{
    OMX_U16 i;
    OMX_U64 nTotal = 0;

    if (nChannel == 2)
    {
        for (i = 0; i < FRAME_SAMPLES; i++)
            nTotal += pBuffer[2 * i] * pBuffer[2 * i];
    }
    else
    {
        for (i = 0; i < FRAME_SAMPLES; i++)
            nTotal += pBuffer[i] * pBuffer[i];
    }
    return sqrt(nTotal / FRAME_SAMPLES);
}

OMX_ERRORTYPE omx_avqe_component_GetConfig(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nIndex, OMX_PTR pComponentConfigStructure)
{
    OMX_AUDIO_CONFIG_ECHOCANCELATIONTYPE *pAec;
    OMX_AUDIO_CONFIG_NOISEREDUCTIONTYPE *pNr;
    OMX_AUDIO_CONFIG_AGCTYPE *pAgc;
    OMX_AUDIO_CONFIG_WINDNOISEREDUCTIONTYPE *pWnr;
    OMX_AUDIO_CONFIG_MSEQUALIZERTYPE *pEq;
    OMX_AUDIO_CONFIG_MSVOLUMETYPE *pVolume;
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_avqe_component_PrivateType *omx_avqe_component_Private = openmaxStandComp->pComponentPrivate;
    OMX_ERRORTYPE err = OMX_ErrorNone;

    DEBUG(AVQE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);
    switch (nIndex)
    {
    case OMX_IndexConfigAudioEchoCancelation:
        pAec = pComponentConfigStructure;
        memcpy(pAec, &omx_avqe_component_Private->pAec, sizeof(OMX_AUDIO_CONFIG_ECHOCANCELATIONTYPE));
        break;
    case OMX_IndexConfigAudioNoiseReduction:
        pNr = pComponentConfigStructure;
        memcpy(pNr, &omx_avqe_component_Private->pNr, sizeof(OMX_AUDIO_CONFIG_NOISEREDUCTIONTYPE));
        break;
    case OMX_IndexConfigAudioAutoGainControl:
        pAgc = pComponentConfigStructure;
        memcpy(pAgc, &omx_avqe_component_Private->pAgc, sizeof(OMX_AUDIO_CONFIG_AGCTYPE));
        break;
    case OMX_IndexConfigAudioWindNoiseReduction:
        pWnr = pComponentConfigStructure;
        memcpy(pWnr, &omx_avqe_component_Private->pWnr, sizeof(OMX_AUDIO_CONFIG_WINDNOISEREDUCTIONTYPE));
        break;
    case OMX_IndexConfigAudioEqualizer:
        pEq = pComponentConfigStructure;
        memcpy(pEq, &omx_avqe_component_Private->pEq, sizeof(OMX_AUDIO_CONFIG_MSEQUALIZERTYPE));
        break;
    case OMX_IndexConfigAudioRecordingVolume:
        pVolume = pComponentConfigStructure;
        if (pVolume->nPortIndex != 1)
            return OMX_ErrorBadPortIndex;
        pthread_mutex_lock(&omx_avqe_component_Private->buf_mutex);
        pVolume->nVrms = GetVrms(omx_avqe_component_Private->curOutBuf, ((omx_avqe_component_PortType *)omx_avqe_component_Private->ports[1])->pAudioPcmMode.nChannels);
        pthread_mutex_unlock(&omx_avqe_component_Private->buf_mutex);
        break;
    default:
        return omx_base_component_GetConfig(hComponent, nIndex, pComponentConfigStructure);
    }
    return err;
}

OMX_ERRORTYPE omx_avqe_component_SetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure)
{
    OMX_ERRORTYPE err = OMX_ErrorNone;
    OMX_AUDIO_PARAM_PORTFORMATTYPE *pAudioPortFormat;
    OMX_PARAM_COMPONENTROLETYPE *pComponentRole;
    OMX_AUDIO_PARAM_PCMMODETYPE *pAudioPcmMode;
    OMX_U32 portIndex;
    omx_avqe_component_PortType *port;
    OMX_PARAM_PORTDEFINITIONTYPE *pPortDef;
    OMX_U32 buf_size;
    OMX_U32 nOldTmpBufLen;
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_avqe_component_PrivateType *omx_avqe_component_Private;

    DEBUG(AVQE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);
    omx_avqe_component_Private = openmaxStandComp->pComponentPrivate;
    if (ComponentParameterStructure == NULL)
        return OMX_ErrorBadParameter;
    DEBUG(AVQE_MESSAGES | DEB_LEV_SIMPLE_SEQ, "   Setting parameter %i\n", nParamIndex);

    switch (nParamIndex)
    {
    case OMX_IndexParamPortDefinition:
        pPortDef = ComponentParameterStructure;
        portIndex = pPortDef->nPortIndex;
        if (portIndex > 1)
            return OMX_ErrorBadPortIndex;
        err = omx_base_component_SetParameter(hComponent, nParamIndex, ComponentParameterStructure);
        if (err != OMX_ErrorNone)
            return err;
        if (omx_avqe_component_Private->pProcfsDevData)
        {
            omx_avqe_component_Private->pProcfsDevData->sSubDevPorts[portIndex].nBufferSize = pPortDef->nBufferSize;
            omx_avqe_component_Private->pProcfsDevData->sSubDevPorts[portIndex].nBufferCountActual = pPortDef->nBufferCountActual;
        }
        break;

    case OMX_IndexParamAudioPortFormat:
        pAudioPortFormat = ComponentParameterStructure;
        portIndex = pAudioPortFormat->nPortIndex;
        err = omx_base_component_ParameterSanityCheck(hComponent, portIndex, pAudioPortFormat, sizeof(OMX_AUDIO_PARAM_PORTFORMATTYPE));
        if (err != OMX_ErrorNone)
        {
            DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, err);
            break;
        }
        if (portIndex < omx_avqe_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts)
        {
            port = (omx_avqe_component_PortType *)omx_avqe_component_Private->ports[portIndex];
            memcpy(&port->sAudioParam, pAudioPortFormat, sizeof(OMX_AUDIO_PARAM_PORTFORMATTYPE));
        }
        else
        {
            return OMX_ErrorBadPortIndex;
        }
        break;

    case OMX_IndexParamStandardComponentRole:
        pComponentRole = ComponentParameterStructure;
        if (omx_avqe_component_Private->state != OMX_StateLoaded && omx_avqe_component_Private->state != OMX_StateWaitForResources)
        {
            DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "In %s Incorrect State=%x lineno=%d\n", __func__, omx_avqe_component_Private->state, __LINE__);
            return OMX_ErrorIncorrectStateOperation;
        }
        if ((err = checkHeader(ComponentParameterStructure, sizeof(OMX_PARAM_COMPONENTROLETYPE))) != OMX_ErrorNone)
            break;
        if (strcmp((char *)pComponentRole->cRole, AVQE_ROLE))
            return OMX_ErrorBadParameter;
        break;

    case OMX_IndexParamAudioPcm:
        pAudioPcmMode = ComponentParameterStructure;
        portIndex = pAudioPcmMode->nPortIndex;
        err = omx_base_component_ParameterSanityCheck(hComponent, portIndex, pAudioPcmMode, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
        if (err != OMX_ErrorNone)
        {
            DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, err);
            break;
        }
        if (pAudioPcmMode->nBitPerSample != 16 || pAudioPcmMode->eEndian != OMX_EndianLittle || pAudioPcmMode->bInterleaved != OMX_TRUE ||
            pAudioPcmMode->eNumData != OMX_NumericalDataSigned || pAudioPcmMode->ePCMMode != OMX_AUDIO_PCMModeLinear ||
            (pAudioPcmMode->nChannels != 1 && pAudioPcmMode->nChannels != 2))
            return OMX_ErrorBadParameter;
        if (portIndex < omx_avqe_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts)
        {
            port = (omx_avqe_component_PortType *)omx_avqe_component_Private->ports[portIndex];
            port->sPortParam.nBufferSize = pAudioPcmMode->nChannels * FRAME_BYTES;
            memcpy(&port->pAudioPcmMode, pAudioPcmMode, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
            if (omx_avqe_component_Private->pProcfsDevData)
            {
                omx_avqe_component_Private->pProcfsDevData->sSubDevPorts[portIndex].nSamplingRate = pAudioPcmMode->nSamplingRate;
                omx_avqe_component_Private->pProcfsDevData->sSubDevPorts[portIndex].nChannels = pAudioPcmMode->nChannels;
                omx_avqe_component_Private->pProcfsDevData->sSubDevPorts[portIndex].nBufferSize = port->sPortParam.nBufferSize;
            }
            if (portIndex == 0)
            {
                if (pAudioPcmMode->nSamplingRate == 8000 || pAudioPcmMode->nSamplingRate == 16000)
                {
                    omx_avqe_component_Private->wnr_params.fs = pAudioPcmMode->nSamplingRate;
                    err = IaaWnr_Init(omx_avqe_component_Private->wnrWorkingBuffer, &omx_avqe_component_Private->wnr_params);
                    if (err == -1)
                    {
                        DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "WNR Lib init failed!!\n");
                        return OMX_ErrorUndefined;
                    }
                    omx_avqe_component_Private->bWnrInit = OMX_TRUE;
                    IaaWnr_SetWnrEnable(0);
                    IaaWnr_SetEqEnable(0, weight_x256);
                    IaaWnr_SetBypassRightChannelEnable(0);
                }
                else
                {
                    omx_avqe_component_Private->BufferMgmtCallback = omx_avqe_component_BufferMgmtCpCallback;
                }
                omx_avqe_component_Private->nTimeInterval = (OMX_TICKS)FRAME_SAMPLES * 1000000 / pAudioPcmMode->nSamplingRate;
            }
        }
        else
        {
            return OMX_ErrorBadPortIndex;
        }
        break;

    case OMX_IndexParamAudioAecRefPcm:
        if (omx_avqe_component_Private->pAec.eEchoCancelation != OMX_AUDIO_EchoCanOff)
        {
            DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "In %s, AEC is ON \n", __func__);
            return OMX_ErrorIncorrectStateOperation;
        }
        pAudioPcmMode = ComponentParameterStructure;
        nOldTmpBufLen = omx_avqe_component_Private->nTmpOutBufLen;
        if (pAudioPcmMode->nBitPerSample != 16 || pAudioPcmMode->eEndian != OMX_EndianLittle || pAudioPcmMode->bInterleaved != OMX_TRUE ||
            pAudioPcmMode->eNumData != OMX_NumericalDataSigned || pAudioPcmMode->ePCMMode != OMX_AUDIO_PCMModeLinear ||
            (pAudioPcmMode->nChannels != 1 && pAudioPcmMode->nChannels != 2))
            return OMX_ErrorBadParameter;

        port = (omx_avqe_component_PortType *)omx_avqe_component_Private->ports[0];
        omx_avqe_component_Private->src_struct.channel = pAudioPcmMode->nChannels;
        omx_avqe_component_Private->src_struct.point_number = 1024;
        if (port->pAudioPcmMode.nSamplingRate == 16000)
        {
            switch (pAudioPcmMode->nSamplingRate)
            {
            case 8000:
                omx_avqe_component_Private->src_struct.WaveIn_srate = SRATE_8K;
                omx_avqe_component_Private->src_struct.mode = SRC_8k_to_16k;
                omx_avqe_component_Private->nTmpOutBufLen = 16000;
                break;
            case 16000:
                omx_avqe_component_Private->src_struct.WaveIn_srate = SRATE_16K;
                memcpy(&omx_avqe_component_Private->pAudioRefPcmMode, pAudioPcmMode, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
                if (omx_avqe_component_Private->pProcfsDevData)
                    omx_avqe_component_Private->pProcfsDevData->sSubDevRef.nChannels = pAudioPcmMode->nChannels;
                return OMX_ErrorNone;
            case 32000:
                omx_avqe_component_Private->src_struct.WaveIn_srate = SRATE_32K;
                omx_avqe_component_Private->src_struct.mode = SRC_32k_to_16k;
                omx_avqe_component_Private->nTmpOutBufLen = 64000;
                break;
            case 48000:
                omx_avqe_component_Private->src_struct.WaveIn_srate = SRATE_48K;
                omx_avqe_component_Private->src_struct.mode = SRC_48k_to_16k;
                omx_avqe_component_Private->nTmpOutBufLen = 96000;
                break;
            default:
                return OMX_ErrorBadParameter;
            }
        }
        else if (port->pAudioPcmMode.nSamplingRate == 8000)
        {
            switch (pAudioPcmMode->nSamplingRate)
            {
            case 8000:
                omx_avqe_component_Private->src_struct.WaveIn_srate = SRATE_8K;
                memcpy(&omx_avqe_component_Private->pAudioRefPcmMode, pAudioPcmMode, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
                if (omx_avqe_component_Private->pProcfsDevData)
                    omx_avqe_component_Private->pProcfsDevData->sSubDevRef.nChannels = pAudioPcmMode->nChannels;
                return OMX_ErrorNone;
            case 16000:
                omx_avqe_component_Private->src_struct.WaveIn_srate = SRATE_16K;
                omx_avqe_component_Private->src_struct.mode = SRC_16k_to_8k;
                omx_avqe_component_Private->nTmpOutBufLen = 32000;
                break;
            case 32000:
                omx_avqe_component_Private->src_struct.WaveIn_srate = SRATE_32K;
                omx_avqe_component_Private->src_struct.mode = SRC_32k_to_8k;
                omx_avqe_component_Private->nTmpOutBufLen = 64000;
                break;
            case 48000:
                omx_avqe_component_Private->src_struct.WaveIn_srate = SRATE_48K;
                omx_avqe_component_Private->src_struct.mode = SRC_48k_to_8k;
                omx_avqe_component_Private->nTmpOutBufLen = 96000;
                break;
            default:
                return OMX_ErrorBadParameter;
            }
        }
        else
        {
            memcpy(&omx_avqe_component_Private->pAudioRefPcmMode, pAudioPcmMode, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
            return OMX_ErrorNone;
        }

        if (omx_avqe_component_Private->srcWorkingBuffer)
            free(omx_avqe_component_Private->srcWorkingBuffer);
        buf_size = IaaSrc_GetBufferSize(omx_avqe_component_Private->src_struct.mode);
        if (buf_size == 0)
        {
            omx_avqe_component_Private->srcWorkingBuffer = NULL;
        }
        else
        {
            omx_avqe_component_Private->srcWorkingBuffer = malloc(buf_size);
            if (omx_avqe_component_Private->srcWorkingBuffer == NULL)
            {
                DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "%s allocate SRC buffer fail\n", __func__);
                return OMX_ErrorInsufficientResources;
            }
        }
        if (omx_avqe_component_Private->nTmpOutBufLen != nOldTmpBufLen && omx_avqe_component_Private->tmpOutBuf)
        {
            free(omx_avqe_component_Private->tmpOutBuf);
            omx_avqe_component_Private->tmpOutBuf = NULL;
        }
        if (omx_avqe_component_Private->tmpOutBuf == NULL)
            omx_avqe_component_Private->tmpOutBuf = malloc(omx_avqe_component_Private->nTmpOutBufLen);
        if (omx_avqe_component_Private->tmpOutBuf == NULL)
            return OMX_ErrorInsufficientResources;
        omx_avqe_component_Private->nTmpOutBufWrPos = 0;
        omx_avqe_component_Private->nTmpOutBufRdPos = 0;
        omx_avqe_component_Private->nTmpOutBufFilledLen = 0;
        omx_avqe_component_Private->src_handle = IaaSrc_Init(omx_avqe_component_Private->srcWorkingBuffer, &omx_avqe_component_Private->src_struct);
        if (omx_avqe_component_Private->src_handle == NULL)
        {
            DEBUG(AVQE_MESSAGES | DEB_LEV_ERR, "SRC Lib init failed!!\n");
            return OMX_ErrorUndefined;
        }
        omx_avqe_component_Private->bSrcInit = OMX_TRUE;
        if (omx_avqe_component_Private->pProcfsDevData)
        {
            omx_avqe_component_Private->pProcfsDevData->sSubDevRef.nSamplingRate = pAudioPcmMode->nSamplingRate;
            omx_avqe_component_Private->pProcfsDevData->sSubDevRef.nChannels = pAudioPcmMode->nChannels;
        }
        memcpy(&omx_avqe_component_Private->pAudioRefPcmMode, pAudioPcmMode, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
        break;

    default:
        return omx_base_component_SetParameter(hComponent, nParamIndex, ComponentParameterStructure);
    }
    return err;
}

OMX_ERRORTYPE omx_avqe_component_GetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure)
{
    OMX_AUDIO_PARAM_PORTFORMATTYPE *pAudioPortFormat;
    OMX_AUDIO_PARAM_PCMMODETYPE *pAudioPcmMode;
    OMX_PARAM_COMPONENTROLETYPE *pComponentRole;
    OMX_ERRORTYPE err = OMX_ErrorNone;
    omx_avqe_component_PortType *port;
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_avqe_component_PrivateType *omx_avqe_component_Private = openmaxStandComp->pComponentPrivate;

    DEBUG(AVQE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);
    if (ComponentParameterStructure == NULL)
        return OMX_ErrorBadParameter;
    DEBUG(AVQE_MESSAGES | DEB_LEV_SIMPLE_SEQ, "   Getting parameter %i\n", nParamIndex);

    switch (nParamIndex)
    {
    case OMX_IndexParamAudioInit:
        if ((err = checkHeader(ComponentParameterStructure, sizeof(OMX_PORT_PARAM_TYPE))) != OMX_ErrorNone)
            break;
        memcpy(ComponentParameterStructure, &omx_avqe_component_Private->sPortTypesParam[OMX_PortDomainAudio], sizeof(OMX_PORT_PARAM_TYPE));
        break;
    case OMX_IndexParamAudioPortFormat:
        pAudioPortFormat = ComponentParameterStructure;
        if ((err = checkHeader(ComponentParameterStructure, sizeof(OMX_AUDIO_PARAM_PORTFORMATTYPE))) != OMX_ErrorNone)
            break;
        if (pAudioPortFormat->nPortIndex < omx_avqe_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts)
        {
            port = (omx_avqe_component_PortType *)omx_avqe_component_Private->ports[pAudioPortFormat->nPortIndex];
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
        if (pAudioPcmMode->nPortIndex < omx_avqe_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts)
        {
            port = (omx_avqe_component_PortType *)omx_avqe_component_Private->ports[pAudioPcmMode->nPortIndex];
            memcpy(pAudioPcmMode, &port->pAudioPcmMode, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
        }
        else
        {
            return OMX_ErrorBadPortIndex;
        }
        break;
    case OMX_IndexParamStandardComponentRole:
        pComponentRole = ComponentParameterStructure;
        if ((err = checkHeader(ComponentParameterStructure, sizeof(OMX_PARAM_COMPONENTROLETYPE))) != OMX_ErrorNone)
            break;
        strcpy((char *)pComponentRole->cRole, AVQE_ROLE);
        break;
    case OMX_IndexParamAudioAecRefPcm:
        memcpy(ComponentParameterStructure, &omx_avqe_component_Private->pAudioRefPcmMode, sizeof(OMX_AUDIO_PARAM_PCMMODETYPE));
        break;
    default:
        return omx_base_component_GetParameter(hComponent, nParamIndex, ComponentParameterStructure);
    }
    return err;
}

int checkAnyPortBeingFlushed(omx_avqe_component_PrivateType *omx_avqe_component_Private)
{
    omx_base_PortType *pPort;
    int ret = OMX_FALSE;
    int i;

    if (omx_avqe_component_Private->state < OMX_StateIdle)
        return OMX_FALSE;
    pthread_mutex_lock(&omx_avqe_component_Private->flush_mutex);
    for (i = 0; i < omx_avqe_component_Private->sPortTypesParam[OMX_PortDomainAudio].nPorts; i++)
    {
        pPort = omx_avqe_component_Private->ports[i];
        if (pPort->bIsPortFlushed == OMX_TRUE)
        {
            ret = OMX_TRUE;
            break;
        }
    }
    pthread_mutex_unlock(&omx_avqe_component_Private->flush_mutex);
    return ret;
}
