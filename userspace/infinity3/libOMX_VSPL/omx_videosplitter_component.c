/*
  OpenMAX video splitter component; ports and buffer management follow Bellagio's base classes.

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
#include <poll.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include "omxcore.h"
#include "omx_base_video_port.h"
#include "omx_base_image_port.h"
#include "omx_videosplitter_component.h"
#include "omx_gop.h"
#include "omx_mst_private.h"
#include "procfs.h"
#include "mdrv_hvsp_io_i3.h"
#include "mdrv_hvsp_io_i3_st.h"
#include "mdrv_msys_io.h"
#include "mdrv_scldma_io_i3.h"

#define MAX_COMPONENT_VIDEOSPLITTER 4
#define VSPL_PORT_NUM 5
#define VSPL_BUFFER_NUM 10

#define VSPL_VIDEO_NAME "OMX.mstar.video.splitter.video"
#define VSPL_IMAGE_NAME "OMX.mstar.video.splitter.image"
#define VSPL_IMAGE_SHRINK_NAME "OMX.mstar.video.splitter.image_shrink"
#define VSPL_VIDEO_ROLE "video.splitter.video"
#define VSPL_IMAGE_ROLE "video.splitter.image"
#define VSPL_FB_DEVICE "/dev/graphics/fb2"

#define VSPL_VIDEO_DEVICE_ID 0x11
#define VSPL_IMAGE_DEVICE_ID 0x10

#define VSPL_PORT_FPS_CONTROL 0x1
#define VSPL_PORT_SNAPSHOT 0x2

#define VSPL_BUFFERFLAG_REUSE_INPUT 0x2000
#define VSPL_BUFFERFLAG_REUSE_OUTPUT 0x4000

#define VERCHK_MAGIC 0x4d530000

#define ALIGN_UP(n, a) (((n) + (a) - 1) & ~((a) - 1))
#define COMP_SHORT_NAME(p) (rindex((p)->name, '.') + 1)
#define VSPL_IS_IMAGE(p) ((p)->sPortTypesParam[OMX_PortDomainImage].nPorts)
#define VSPL_PORTS(p) ((p)->sPortTypesParam[OMX_PortDomainVideo].nPorts + (p)->sPortTypesParam[OMX_PortDomainImage].nPorts)

typedef enum {
    E_DRV_ID_HVSP1,
    E_DRV_ID_HVSP2,
    E_DRV_ID_HVSP3,
    E_DRV_ID_SCLDMA1,
    E_DRV_ID_SCLDMA2,
    E_DRV_ID_SCLDMA3,
    E_DRV_ID_SCLDMA4,
    E_DRV_ID_VIP,
    E_DRV_ID_PNL,
    E_DRV_ID_MSYS,
    E_DRV_ID_MEM,
    E_DRV_ID_NUM,
} EN_DRV_ID_TYPE;

typedef struct {
    OMX_BOOL bCapturing;
    OMX_PTR pvInfoBufStart;
    OMX_U32 nInfoBufSize;
    OMX_BOOL bInfoBufAvailable;
} CAMERA_ONESHOT_CTRL;

typedef struct {
    OMX_COMPONENTTYPE *openmaxStandComp;
    OMX_EVENTTYPE eEvent;
    OMX_U32 nData1;
    OMX_U32 nData2;
    OMX_PTR pEventData;
} CALLBACK_EVENTINFO;

int g_FD[E_DRV_ID_NUM] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
OMX_BOOL bInstanceIsCreated[MAX_COMPONENT_VIDEOSPLITTER];

static OMX_U32 numVSPLInstance = 0;
static OMX_GOP_INFO GopInfo;
static CAMERA_ONESHOT_CTRL stCameraCtrl;

void *omx_videosplitter_BufferMgmtFunction(void *param);
void omx_videosplitter_BufferMgmtCallback(OMX_COMPONENTTYPE *openmaxStandComp, OMX_BUFFERHEADERTYPE *pInputbuffer, OMX_BUFFERHEADERTYPE *pOutputbuffer, OMX_BOOL bDummyMode);
OMX_ERRORTYPE omx_videosplitter_component_Destructor(OMX_COMPONENTTYPE *openmaxStandComp);
OMX_ERRORTYPE omx_videosplitter_component_MessageHandler(OMX_COMPONENTTYPE *openmaxStandComp, internalRequestMessageType *message);
OMX_ERRORTYPE omx_videosplitter_component_GetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure);
OMX_ERRORTYPE omx_videosplitter_component_SetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure);
OMX_ERRORTYPE omx_videosplitter_component_GetConfig(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nIndex, OMX_PTR pComponentConfigStructure);
OMX_ERRORTYPE omx_videosplitter_component_SetConfig(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nIndex, OMX_PTR pComponentConfigStructure);
OMX_ERRORTYPE videosplitter_port_UseBuffer(omx_base_PortType *openmaxStandPort, OMX_BUFFERHEADERTYPE **ppBufferHdr, OMX_U32 nPortIndex, OMX_PTR pAppPrivate, OMX_U32 nSizeBytes, OMX_U8 *pBuffer);
OMX_ERRORTYPE videosplitter_port_AllocateBuffer(omx_base_PortType *openmaxStandPort, OMX_BUFFERHEADERTYPE **pBuffer, OMX_U32 nPortIndex, OMX_PTR pAppPrivate, OMX_U32 nSizeBytes);
OMX_ERRORTYPE videosplitter_port_FreeBuffer(omx_base_PortType *openmaxStandPort, OMX_U32 nPortIndex, OMX_BUFFERHEADERTYPE *pBuffer);
OMX_ERRORTYPE videosplitter_port_AllocateTunnelBuffer(omx_base_PortType *openmaxStandPort, OMX_U32 nPortIndex);
OMX_ERRORTYPE videosplitter_port_FreeTunnelBuffer(omx_base_PortType *openmaxStandPort, OMX_U32 nPortIndex);
OMX_ERRORTYPE videosplitter_port_SendBufferFunction(omx_base_PortType *openmaxStandPort, OMX_BUFFERHEADERTYPE *pBuffer);
EN_IOCTL_SCLDMA_COLOR_TYPE ConvertOMXColorFmt2SCLDMA(OMX_COLOR_FORMATTYPE eOmxColorFormat);
OMX_U32 CalculateBufferSize(OMX_U32 nWidth, OMX_U32 nHeight, OMX_COLOR_FORMATTYPE eOmxColorFormat);
OMX_BOOL IsPortIndexValid(OMX_U32 nPortIndex);

int Open_Device(EN_DRV_ID_TYPE enDrvID)
{
    char device_name[E_DRV_ID_NUM][50] = {
        "/dev/mhvsp1", "/dev/mhvsp2", "/dev/mhvsp3",
        "/dev/mscldma1", "/dev/mscldma2", "/dev/mscldma3", "/dev/mscldma4",
        "/dev/mvip", "/dev/mpnl", "/dev/msys", "/dev/mem",
    };

    if (enDrvID >= E_DRV_ID_NUM)
    {
        printf("ID is not correct\n");
        return 0;
    }

    if (g_FD[enDrvID] == -1)
    {
        g_FD[enDrvID] = open(device_name[enDrvID], O_RDWR, S_IRUSR | S_IWUSR);
        if (g_FD[enDrvID] == -1)
        {
            printf("open %s fail\n", device_name[enDrvID]);
            return 0;
        }
        printf("[open]open %s  %d sucess\n", device_name[enDrvID], g_FD[enDrvID]);
    }
    return 1;
}

static int GetPrivateIdSCLDMA(int SCLDMA3fd)
{
    ST_IOCTL_SCLDMA_PRIVATE_ID_CONFIG stPrivateIdConfig = { 0 };

    if (ioctl(SCLDMA3fd, IOCTL_SCLDMA_GET_PRIVATE_ID_CONFIG, &stPrivateIdConfig) != 0)
    {
        DEBUG(DEFAULT_MESSAGES, "<VSPL> %s ioctl failed !!! \r\n", __func__);
        return -1;
    }
    return stPrivateIdConfig.s32Id;
}

static int GetPrivateIdHvsp(int hvsp3fd)
{
    ST_IOCTL_HVSP_PRIVATE_ID_CONFIG stPrivateIdConfig = { 0 };

    if (ioctl(hvsp3fd, IOCTL_HVSP_GET_PRIVATE_ID_CONFIG, &stPrivateIdConfig) != 0)
    {
        DEBUG(DEFAULT_MESSAGES, "<VSPL> %s ioctl failed !!! \r\n", __func__);
        return -1;
    }
    return stPrivateIdConfig.s32Id;
}

static OMX_ERRORTYPE MultiInstance_TryLock(int SCLDMA3fd, ST_IOCTL_SCLDMA_LOCK_CONFIG *pPrivateLockConfig)
{
    pPrivateLockConfig->VerChk_Version = VERCHK_MAGIC | IOCTL_SCLDMA_VERSION;
    pPrivateLockConfig->VerChk_Size = sizeof(ST_IOCTL_SCLDMA_LOCK_CONFIG);
    if (ioctl(SCLDMA3fd, IOCTL_SCLDMA_SET_LOCK_CONFIG, pPrivateLockConfig) != 0)
    {
        DEBUG(DEFAULT_MESSAGES, "<VSPL> %s ioctl failed !!! \r\n", __func__);
        return OMX_ErrorHardware;
    }
    return OMX_ErrorNone;
}

static OMX_ERRORTYPE MultiInstance_UnLock(int SCLDMA3fd, ST_IOCTL_SCLDMA_LOCK_CONFIG *pPrivateLockConfig)
{
    pPrivateLockConfig->VerChk_Version = VERCHK_MAGIC | IOCTL_SCLDMA_VERSION;
    pPrivateLockConfig->VerChk_Size = sizeof(ST_IOCTL_SCLDMA_LOCK_CONFIG);
    if (ioctl(SCLDMA3fd, IOCTL_SCLDMA_SET_UNLOCK_CONFIG, pPrivateLockConfig) != 0)
    {
        DEBUG(DEFAULT_MESSAGES, "<VSPL> %s ioctl failed !!! \r\n", __func__);
        return OMX_ErrorHardware;
    }
    return OMX_ErrorNone;
}

static OMX_ERRORTYPE FormatSubDeviceAndAttribute(MS_PROC_DEV hProcDev)
{
    char subDeviceName[16] = { 0 };
    MS_PROC_DEV subDevPorts[VSPL_PORT_NUM];
    OMX_U8 i;

    for (i = 0; i < VSPL_PORT_NUM; i++)
    {
        snprintf(subDeviceName, sizeof(subDeviceName), i == 0 ? "iPort%02d" : "oPort%02d", i);
        subDevPorts[i] = OMX_Procfs_CreateSubDevice(hProcDev, subDeviceName);
        if (subDevPorts[i] == NULL)
            return OMX_ErrorBadParameter;
    }

    OMX_Procfs_CreateAttribute(hProcDev, "randomnum", offsetof(OMX_CONFIG_PROCFS_VSPL, nBuffMgmtnum), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hProcDev, "inactive", offsetof(OMX_CONFIG_PROCFS_VSPL, nCompInactive), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hProcDev, "deviceid", offsetof(OMX_CONFIG_PROCFS_VSPL, nDeviceID), MS_PROC_ATTR_UINT);

    for (i = 0; i < VSPL_PORT_NUM; i++)
    {
        OMX_Procfs_CreateAttribute(subDevPorts[i], "buffersize", offsetof(OMX_CONFIG_PROCFS_VSPL, sSubDevPorts[i].nBufferSize), MS_PROC_ATTR_UINT);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "buffercount", offsetof(OMX_CONFIG_PROCFS_VSPL, sSubDevPorts[i].nBufferCount), MS_PROC_ATTR_UINT);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "framewidth", offsetof(OMX_CONFIG_PROCFS_VSPL, sSubDevPorts[i].nFrameWidth), MS_PROC_ATTR_UINT);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "frameheight", offsetof(OMX_CONFIG_PROCFS_VSPL, sSubDevPorts[i].nFrameHeight), MS_PROC_ATTR_UINT);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "framecolor", offsetof(OMX_CONFIG_PROCFS_VSPL, sSubDevPorts[i].nFrameColor), MS_PROC_ATTR_XINT);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "FrameBaseY", offsetof(OMX_CONFIG_PROCFS_VSPL, sSubDevPorts[i].nFrameBaseY), MS_PROC_ATTR_XINT);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "FrameBaseC", offsetof(OMX_CONFIG_PROCFS_VSPL, sSubDevPorts[i].nFrameBaseC), MS_PROC_ATTR_XINT);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "timestamp", offsetof(OMX_CONFIG_PROCFS_VSPL, sSubDevPorts[i].nTimeStamp), MS_PROC_ATTR_ULLONG);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "callback_max", offsetof(OMX_CONFIG_PROCFS_VSPL, sSubDevPorts[i].nCallbackTimeMax), MS_PROC_ATTR_ULLONG);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "callback_avg", offsetof(OMX_CONFIG_PROCFS_VSPL, sSubDevPorts[i].szCallbackTimeAvg), MS_PROC_ATTR_STRING);
    }
    return OMX_ErrorNone;
}

static void _layoutPortBuffer2SCLDMA(omx_videosplitter_PrivateType *openmaxComp, OMX_U32 nPortIndex)
{
    omx_videosplitter_PortType *omx_videosplitter_Port = (omx_videosplitter_PortType *)openmaxComp->ports[nPortIndex];
    OMX_BUFFERHEADERTYPE *pBuffer;
    MST_KMA *pKMAInfo;
    OMX_U32 nBufIndex, normstart;

    omx_videosplitter_Port->stDmaOutBufCfg.u16BufNum = 0;
    omx_videosplitter_Port->stDmaOutBufCfg.stMemPair = calloc(omx_videosplitter_Port->sPortParam.nBufferCountActual, sizeof(OMX_SCLDMA_BASEYC));
    if (omx_videosplitter_Port->stDmaOutBufCfg.stMemPair == NULL)
    {
        DEBUG(VSPL_MESSAGES | DEB_LEV_ERR, "<%s SPL_ERR>[%ld] _OMX_Calloc(OMX_SCLDMA_BASEYC) err!", index(openmaxComp->name, '.') + 1, nPortIndex);
        return;
    }

    for (nBufIndex = 0; nBufIndex < omx_videosplitter_Port->sPortParam.nBufferCountActual; nBufIndex++)
    {
        pBuffer = omx_videosplitter_Port->pInternalBufferStorage[nBufIndex];
        pKMAInfo = pBuffer->pAppPrivate;
        normstart = (OMX_U32)pKMAInfo->pPhys + pKMAInfo->offset;

        omx_videosplitter_Port->stDmaOutBufCfg.stMemPair[nBufIndex].u32Base_Y = normstart;
        if (omx_videosplitter_Port->stDmaOutBufCfg.eColor == OMX_COLOR_FormatYCbYCr || omx_videosplitter_Port->stDmaOutBufCfg.eColor == OMX_COLOR_FormatYCrYCb)
            omx_videosplitter_Port->stDmaOutBufCfg.stMemPair[nBufIndex].u32Base_C = normstart + 16;
        else
            omx_videosplitter_Port->stDmaOutBufCfg.stMemPair[nBufIndex].u32Base_C = normstart + ALIGN_UP(omx_videosplitter_Port->stDmaOutBufCfg.u16Width, 32) * ALIGN_UP(omx_videosplitter_Port->stDmaOutBufCfg.u16Height, 32) + (pKMAInfo->offset >> 1);
        omx_videosplitter_Port->stDmaOutBufCfg.u16BufNum++;

        DEBUG(VSPL_MESSAGES | DEB_LEV_ERR, "<%s SPL>[%ld] DMA<%ld> pBuffer<%p> physical<%p> Y_BASE<0x%lx> C_BASE<0x%lx> offset<0x%lx>\r\n", COMP_SHORT_NAME(openmaxComp), nPortIndex, nBufIndex,
            pBuffer->pBuffer, pKMAInfo->pPhys, omx_videosplitter_Port->stDmaOutBufCfg.stMemPair[nBufIndex].u32Base_Y, omx_videosplitter_Port->stDmaOutBufCfg.stMemPair[nBufIndex].u32Base_C, pKMAInfo->offset);
    }
}

OMX_U32 omx_get_output_buffer_index(OMX_VIDEOSPILTTER_SCLDMA_BUFF_TYPE *pstSourceCfg, MST_KMA *pKmaInfo)
{
    OMX_U32 nBufIndex;

    for (nBufIndex = 0; nBufIndex < pstSourceCfg->u16BufNum; nBufIndex++)
    {
        if (pstSourceCfg->stMemPair[nBufIndex].u32Base_Y == (OMX_U32)pKmaInfo->pPhys + pKmaInfo->offset)
            break;
    }
    return nBufIndex;
}

static int omx_videosplitter_do_scaling(omx_videosplitter_PrivateType *omx_videosplitter_Private, OMX_BUFFERHEADERTYPE *pInputbuffer, OMX_BUFFERHEADERTYPE *pOutputbuffer, OMX_BOOL bDummyMode)
{
    ST_IOCTL_HVSP_INPUT_CONFIG stHvspInCfg;
    ST_IOCTL_HVSP_SCALING_CONFIG stHvspScaleCfg;
    ST_IOCTL_SCLDMA_BUFFER_CONFIG stSCLDMACfg;
    ST_IOCTL_SCLDMA_TRIGGER_CONFIG stSCLDMATrigCfg;
    omx_videosplitter_PortType *omx_videosplitter_inPort = (omx_videosplitter_PortType *)omx_videosplitter_Private->ports[pInputbuffer->nInputPortIndex];
    omx_videosplitter_PortType *omx_videosplitter_outPort = (omx_videosplitter_PortType *)omx_videosplitter_Private->ports[pOutputbuffer->nOutputPortIndex];
    MST_KMA *pInputKMA = pInputbuffer->pAppPrivate;
    MST_KMA *pOutputKMA = pOutputbuffer->pAppPrivate;
    OMX_U16 nInputWidth, nInputHeight, nOutputWidth, nOutputHeight;
    OMX_U32 nBufIndex;

    if (bDummyMode == OMX_TRUE)
    {
        nInputWidth = 32;
        nInputHeight = 32;
        nOutputWidth = 32;
        nOutputHeight = 32;
    }
    else
    {
        nInputWidth = omx_videosplitter_inPort->stDmaOutBufCfg.u16Width;
        nInputHeight = omx_videosplitter_inPort->stDmaOutBufCfg.u16Height;
        nOutputWidth = omx_videosplitter_outPort->stDmaOutBufCfg.u16Width;
        nOutputHeight = omx_videosplitter_outPort->stDmaOutBufCfg.u16Height;
    }

    memset(&stHvspInCfg, 0, sizeof(stHvspInCfg));
    stHvspInCfg.enSrcType = E_IOCTL_HVSP_SRC_DRAM;
    stHvspInCfg.enColor = (EN_IOCTL_HVSP_COLOR_TYPE)ConvertOMXColorFmt2SCLDMA(omx_videosplitter_inPort->stDmaOutBufCfg.eColor);
    stHvspInCfg.VerChk_Version = VERCHK_MAGIC | IOCTL_HVSP_VERSION;
    stHvspInCfg.VerChk_Size = sizeof(stHvspInCfg);
    if (ioctl(omx_videosplitter_Private->hvsp3fd, IOCTL_HVSP_SET_IN_CONFIG, &stHvspInCfg) < 0)
    {
        DEBUG(DEB_LEV_FUNCTION_NAME, "IOCTL_HVSP_SET_IN_CONFIG failed fd=%d,err=%s\n", omx_videosplitter_Private->hvsp3fd, strerror(errno));
        return -1;
    }

    memset(&stHvspScaleCfg, 0, sizeof(stHvspScaleCfg));
    stHvspScaleCfg.u16Src_Width = nInputWidth;
    stHvspScaleCfg.u16Src_Height = nInputHeight;
    stHvspScaleCfg.u16Dsp_Width = nOutputWidth;
    stHvspScaleCfg.u16Dsp_Height = nOutputHeight;
    stHvspScaleCfg.bCropEn = 0;
    stHvspScaleCfg.stCropWin.u16X = 0;
    stHvspScaleCfg.stCropWin.u16Y = 0;
    stHvspScaleCfg.stCropWin.u16Width = nInputWidth;
    stHvspScaleCfg.stCropWin.u16Height = nInputHeight;
    stHvspScaleCfg.VerChk_Version = VERCHK_MAGIC | IOCTL_HVSP_VERSION;
    stHvspScaleCfg.VerChk_Size = sizeof(stHvspScaleCfg);
    if (ioctl(omx_videosplitter_Private->hvsp3fd, IOCTL_HVSP_SET_SCALING_CONFIG, &stHvspScaleCfg) < 0)
    {
        DEBUG(DEB_LEV_FUNCTION_NAME, "IOCTL_HVSP_SET_SCALING_CONFIG failed fd=%d,err=%s\n", omx_videosplitter_Private->hvsp3fd, strerror(errno));
        return -1;
    }

    memset(&stSCLDMACfg, 0, sizeof(stSCLDMACfg));
    stSCLDMACfg.enColorType = ConvertOMXColorFmt2SCLDMA(omx_videosplitter_inPort->stDmaOutBufCfg.eColor);
    stSCLDMACfg.enBufMDType = E_IOCTL_SCLDMA_BUFFER_MD_SINGLE;
    stSCLDMACfg.enMemType = E_IOCTL_SCLDMA_MEM_FRM;
    stSCLDMACfg.u16BufNum = 1;
    stSCLDMACfg.bvFlag.btsBase_0 = 1;
    stSCLDMACfg.u32Base_Y[0] = (OMX_U32)pInputKMA->stDMALayoutInfo.pLuma;
    stSCLDMACfg.u32Base_C[0] = (OMX_U32)pInputKMA->stDMALayoutInfo.pChroma;
    stSCLDMACfg.u16Width = nInputWidth;
    stSCLDMACfg.u16Height = nInputHeight;
    stSCLDMACfg.VerChk_Version = VERCHK_MAGIC | IOCTL_SCLDMA_VERSION;
    stSCLDMACfg.VerChk_Size = sizeof(stSCLDMACfg);
    if (ioctl(omx_videosplitter_Private->SCLDMA3fd, IOCTL_SCLDMA_SET_IN_BUFFER_CONFIG, &stSCLDMACfg) < 0)
    {
        DEBUG(DEB_LEV_FUNCTION_NAME, "IOCTL_SCLDMA_SET_IN_BUFFER_CONFIG failed fd=%d,err=%s\n", omx_videosplitter_Private->SCLDMA3fd, strerror(errno));
        return -1;
    }

    memset(&stSCLDMACfg, 0, sizeof(stSCLDMACfg));
    stSCLDMACfg.enColorType = ConvertOMXColorFmt2SCLDMA(omx_videosplitter_outPort->stDmaOutBufCfg.eColor);
    stSCLDMACfg.enBufMDType = E_IOCTL_SCLDMA_BUFFER_MD_SINGLE;
    stSCLDMACfg.enMemType = E_IOCTL_SCLDMA_MEM_FRM;
    stSCLDMACfg.u16BufNum = 1;
    stSCLDMACfg.bvFlag.btsBase_0 = 1;
    stSCLDMACfg.u16Width = nOutputWidth;
    stSCLDMACfg.u16Height = nOutputHeight;
    nBufIndex = omx_get_output_buffer_index(&omx_videosplitter_outPort->stDmaOutBufCfg, pOutputKMA);
    stSCLDMACfg.u32Base_Y[0] = omx_videosplitter_outPort->stDmaOutBufCfg.stMemPair[nBufIndex].u32Base_Y;
    stSCLDMACfg.u32Base_C[0] = omx_videosplitter_outPort->stDmaOutBufCfg.stMemPair[nBufIndex].u32Base_C;
    stSCLDMACfg.VerChk_Version = VERCHK_MAGIC | IOCTL_SCLDMA_VERSION;
    stSCLDMACfg.VerChk_Size = sizeof(stSCLDMACfg);
    if (ioctl(omx_videosplitter_Private->SCLDMA3fd, IOCTL_SCLDMA_SET_OUT_BUFFER_CONFIG, &stSCLDMACfg) < 0)
        DEBUG(DEB_LEV_FUNCTION_NAME, "IOCTL_SCLDMA_SET_OUT_BUFFER_CONFIG failed fd=%d,err=%s\n", omx_videosplitter_Private->SCLDMA3fd, strerror(errno));

    stSCLDMATrigCfg.bEn = 1;
    stSCLDMATrigCfg.enMemType = E_IOCTL_SCLDMA_MEM_FRM;
    stSCLDMATrigCfg.VerChk_Version = VERCHK_MAGIC | IOCTL_SCLDMA_VERSION;
    stSCLDMATrigCfg.VerChk_Size = sizeof(stSCLDMATrigCfg);
    if (ioctl(omx_videosplitter_Private->SCLDMA3fd, IOCTL_SCLDMA_SET_IN_TRIGGER_CONFIG, &stSCLDMATrigCfg) < 0)
        DEBUG(DEB_LEV_FUNCTION_NAME, "IOCTL_SCLDMA_SET_IN_TRIGGER_CONFIG failed fd=%d,err=%s\n", omx_videosplitter_Private->SCLDMA3fd, strerror(errno));
    if (ioctl(omx_videosplitter_Private->SCLDMA3fd, IOCTL_SCLDMA_SET_OUT_TRIGGER_CONFIG, &stSCLDMATrigCfg) < 0)
        DEBUG(DEB_LEV_FUNCTION_NAME, "IOCTL_SCLDMA_SET_OUT_TRIGGER_CONFIG failed fd=%d,err=%s\n", omx_videosplitter_Private->SCLDMA3fd, strerror(errno));

    pOutputKMA->stDMALayoutInfo.pLuma = (void *)omx_videosplitter_outPort->stDmaOutBufCfg.stMemPair[nBufIndex].u32Base_Y;
    pOutputKMA->stDMALayoutInfo.pChroma = (void *)omx_videosplitter_outPort->stDmaOutBufCfg.stMemPair[nBufIndex].u32Base_C;
    return 0;
}

void *OMX_GOP_FBPatternGen(void *param)
{
    OMX_COMPONENTTYPE *openmaxStandComp = param;
    omx_videosplitter_PrivateType *pCompPriv = openmaxStandComp->pComponentPrivate;
    struct fb_var_screeninfo VScreenInfo;
    OMX_CONFIG_GOP GopConfig;
    OMX_U8 *NowFrameBufferAddr;
    OMX_U32 FrameCount = 0;
    OMX_U32 BlockSize = 32;
    OMX_U32 MaxXres, MaxYres, XresOffset, YresOffset, PixelOffset;

    DEBUG(VSPL_MESSAGES | DEFAULT_MESSAGES, "%s: Update FB thread start working\n", __func__);

    memset(&GopConfig, 0, sizeof(GopConfig));
    setHeader(&GopConfig, sizeof(GopConfig));
    GopConfig.nPortIndex = 1;
    GopConfig.hVScreenInfo = &VScreenInfo;

    while (pCompPriv->bUpdateFBThreadStart)
    {
        usleep(1000);
        GopConfig.nPortIndex++;
        if (GopConfig.nPortIndex >= VSPL_PORT_NUM)
            GopConfig.nPortIndex = 1;
        if (!PORT_IS_ENABLED(pCompPriv->ports[GopConfig.nPortIndex]))
            continue;

        openmaxStandComp->GetConfig(openmaxStandComp, OMX_IndexConfigGopVScreenInfo, &GopConfig);
        MaxXres = GopConfig.hVScreenInfo->xres;
        MaxYres = GopConfig.hVScreenInfo->yres;
        DEBUG(VSPL_MESSAGES | DEB_LEV_PARAMS, "%s: GopConfig nPortIndex = %lu, WxH = %lux%lu, FrameCount = %lu\n", __func__, GopConfig.nPortIndex, MaxXres, MaxYres, FrameCount);
        FrameCount++;

        openmaxStandComp->GetConfig(openmaxStandComp, OMX_IndexConfigGopFrameBuffer, &GopConfig);
        NowFrameBufferAddr = GopConfig.hFrameBufferInfo->Addr;
        for (YresOffset = 0; YresOffset < MaxYres; YresOffset++)
        {
            for (XresOffset = 0; XresOffset < MaxXres; XresOffset++)
            {
                PixelOffset = YresOffset * MaxXres + XresOffset;
                NowFrameBufferAddr[PixelOffset] = FrameCount + YresOffset / BlockSize + XresOffset / BlockSize;
                DEBUG(VSPL_MESSAGES | DEB_LEV_PARAMS, "%s: XresOffset = %lu, YresOffset = %lu, PixelOffset = %lu, I8_index = %d\n", __func__, XresOffset, YresOffset, PixelOffset, NowFrameBufferAddr[PixelOffset]);
            }
        }
        openmaxStandComp->SetConfig(openmaxStandComp, OMX_IndexConfigGopFrameBuffer, &GopConfig);
    }

    DEBUG(VSPL_MESSAGES | DEFAULT_MESSAGES, "%s: Update FB thread is exiting\n", __func__);
    return NULL;
}

OMX_U32 GetFreeInstanceIndex(void)
{
    OMX_U32 InstanceIndex;

    for (InstanceIndex = 0; InstanceIndex < MAX_COMPONENT_VIDEOSPLITTER; InstanceIndex++)
    {
        if (!bInstanceIsCreated[InstanceIndex])
        {
            bInstanceIsCreated[InstanceIndex] = OMX_TRUE;
            DEBUG(VSPL_MESSAGES | DEFAULT_MESSAGES, "%s: Set InstanceIndex %lu to READY\n", __func__, InstanceIndex);
            return InstanceIndex;
        }
    }
    DEBUG(VSPL_MESSAGES | DEB_LEV_ERR, "%s: ERROR!! Cannot found FREE InstanceIndex\n", __func__);
    return OMX_VSPL_NULLPORT_INDEX;
}

OMX_U32 ReleaseInstanceIndex(OMX_U32 InstanceIndex)
{
    if (InstanceIndex >= MAX_COMPONENT_VIDEOSPLITTER || !bInstanceIsCreated[InstanceIndex])
    {
        DEBUG(VSPL_MESSAGES | DEB_LEV_ERR, "%s: ERROR!! InstanceIndex %lu is invalid\n", __func__, InstanceIndex);
        return OMX_VSPL_NULLPORT_INDEX;
    }
    bInstanceIsCreated[InstanceIndex] = OMX_FALSE;
    DEBUG(VSPL_MESSAGES | DEFAULT_MESSAGES, "%s: Set InstanceIndex %lu to FREE\n", __func__, InstanceIndex);
    return 0;
}

static void PortEnabled(omx_videosplitter_PrivateType *omx_videosplitter_Private, OMX_U32 nPortIndex)
{
    omx_videosplitter_PortType *omx_videosplitter_Port = (omx_videosplitter_PortType *)omx_videosplitter_Private->ports[nPortIndex];

    if ((omx_videosplitter_Port->nProperty & VSPL_PORT_FPS_CONTROL) && omx_videosplitter_Port->pstFrameRateCountCtx == NULL)
    {
        omx_videosplitter_Port->pstFrameRateCountCtx = calloc(1, sizeof(FramerateCounterCtx));
        if (omx_videosplitter_Port->pstFrameRateCountCtx)
        {
            InitFpsCounter(omx_videosplitter_Port->pstFrameRateCountCtx, &omx_videosplitter_Port->stTargetFramerate);
            sprintf(omx_videosplitter_Port->pstFrameRateCountCtx->portName, "<video SPL>[%ld]", nPortIndex);
        }
    }
    if (omx_videosplitter_Port->hTunneledComponent == NULL && omx_videosplitter_Port->pstFrameRateCountCtx)
    {
        DeInitFpsCounter(omx_videosplitter_Port->pstFrameRateCountCtx);
        free(omx_videosplitter_Port->pstFrameRateCountCtx);
        omx_videosplitter_Port->pstFrameRateCountCtx = NULL;
    }
    DEBUG(VSPL_MESSAGES | DEB_LEV_ERR, "<%s SPL>[%ld] Port has been enabled\r\n", COMP_SHORT_NAME(omx_videosplitter_Private), nPortIndex);
}

static void PortDisabled(omx_videosplitter_PrivateType *omx_videosplitter_Private, OMX_U32 nPortIndex)
{
    omx_videosplitter_PortType *omx_videosplitter_Port = (omx_videosplitter_PortType *)omx_videosplitter_Private->ports[nPortIndex];

    if (omx_videosplitter_Port && omx_videosplitter_Port->stDmaOutBufCfg.stMemPair)
    {
        free(omx_videosplitter_Port->stDmaOutBufCfg.stMemPair);
        omx_videosplitter_Port->stDmaOutBufCfg.stMemPair = NULL;
    }
}

OMX_ERRORTYPE omx_videosplitter_component_MessageHandler(OMX_COMPONENTTYPE *openmaxStandComp, internalRequestMessageType *message)
{
    omx_videosplitter_PrivateType *omx_videosplitter_Private = openmaxStandComp->pComponentPrivate;
    OMX_STATETYPE lastState = omx_videosplitter_Private->state;
    OMX_U32 nPortsCount = VSPL_PORTS(omx_videosplitter_Private);
    OMX_U32 nPortIndex;
    OMX_ERRORTYPE err;

    err = omx_base_component_MessageHandler(openmaxStandComp, message);
    if (err != OMX_ErrorNone)
        return err;

    if (message->messageType == OMX_CommandStateSet)
    {
        if (omx_videosplitter_Private->state == OMX_StateIdle && lastState == OMX_StateLoaded && !GopInfo.bEnableGOP)
        {
            MultiInstance_TryLock(omx_videosplitter_Private->SCLDMA3fd, &omx_videosplitter_Private->sPrivateLockConfig);
            OMX_GOP_Reset(&GopInfo, VSPL_FB_DEVICE, MAX_NUM_OF_FB);
            MultiInstance_UnLock(omx_videosplitter_Private->SCLDMA3fd, &omx_videosplitter_Private->sPrivateLockConfig);
        }
        if (omx_videosplitter_Private->state < OMX_StateIdle)
        {
            MultiInstance_TryLock(omx_videosplitter_Private->SCLDMA3fd, &omx_videosplitter_Private->sPrivateLockConfig);
            OMX_GOP_Deinit(&GopInfo);
            MultiInstance_UnLock(omx_videosplitter_Private->SCLDMA3fd, &omx_videosplitter_Private->sPrivateLockConfig);
        }
    }
    else if (message->messageType == OMX_CommandPortEnable)
    {
        if (message->messageParam == -1)
        {
            for (nPortIndex = 0; nPortIndex < nPortsCount; nPortIndex++)
                PortEnabled(omx_videosplitter_Private, nPortIndex);
        }
        else
            PortEnabled(omx_videosplitter_Private, message->messageParam);
    }
    else if (message->messageType == OMX_CommandPortDisable)
    {
        if (message->messageParam == -1)
        {
            for (nPortIndex = 0; nPortIndex < nPortsCount; nPortIndex++)
                PortDisabled(omx_videosplitter_Private, nPortIndex);
        }
        else
        {
            nPortIndex = message->messageParam;
            if (IsPortIndexValid(nPortIndex))
                PortDisabled(omx_videosplitter_Private, nPortIndex);
        }
        DEBUG(VSPL_MESSAGES | DEB_LEV_ERR, "<%s SPL>[%ld] Port has been disabled\r\n", COMP_SHORT_NAME(omx_videosplitter_Private), nPortIndex);
    }
    return err;
}

static inline void PerfLog_Reset(OMX_PERFLOG_VSPL *pPerfLog)
{
    if (pPerfLog)
    {
        pPerfLog->nCount = 0;
        pPerfLog->nTickMax = 0;
        pPerfLog->nTickStart = 0;
        pPerfLog->nTickOverall = 0;
    }
}

OMX_ERRORTYPE omx_videosplitter_component_Constructor(OMX_COMPONENTTYPE *openmaxStandComp, OMX_STRING cComponentName)
{
    omx_videosplitter_PrivateType *omx_videosplitter_Private;
    omx_videosplitter_PortType *omx_videosplitter_Port;
    OMX_U32 i, nPortIndex, nBuffIdx, nPortsCount;

    if (numVSPLInstance >= MAX_COMPONENT_VIDEOSPLITTER)
        return OMX_ErrorInsufficientResources;
    numVSPLInstance++;

    if (openmaxStandComp->pComponentPrivate == NULL)
    {
        openmaxStandComp->pComponentPrivate = calloc(1, sizeof(omx_videosplitter_PrivateType));
        if (openmaxStandComp->pComponentPrivate == NULL)
            return OMX_ErrorInsufficientResources;
    }

    omx_videosplitter_Private = openmaxStandComp->pComponentPrivate;
    omx_videosplitter_Private->nReusePortIndex = OMX_VSPL_NULLPORT_INDEX;
    omx_videosplitter_Private->bReuseEnabled = OMX_FALSE;
    omx_videosplitter_Private->nInstanceIndex = GetFreeInstanceIndex();
    omx_videosplitter_Private->ports = NULL;
    omx_videosplitter_Private->isLastPort = OMX_FALSE;
    omx_videosplitter_Private->sysfd = open("/dev/msys", O_RDWR | O_SYNC);
    omx_videosplitter_Private->memfd = open("/dev/mem", O_RDWR | O_SYNC);
    omx_videosplitter_Private->hvsp3fd = open("/dev/mhvsp3", O_RDWR, S_IRUSR | S_IWUSR);
    omx_videosplitter_Private->SCLDMA3fd = open("/dev/mscldma3", O_RDWR, S_IRUSR | S_IWUSR);

    omx_videosplitter_Private->sPrivateLockConfig.u8BufSize = 2;
    omx_videosplitter_Private->sPrivateLockConfig.ps32IdBuf = malloc(2 * sizeof(signed long));
    if (omx_videosplitter_Private->sPrivateLockConfig.ps32IdBuf == NULL)
    {
        DEBUG(VSPL_MESSAGES | DEFAULT_MESSAGES, "<VSPL> %s malloc failed \r\n", __func__);
        return OMX_ErrorInsufficientResources;
    }
    omx_videosplitter_Private->sPrivateLockConfig.ps32IdBuf[OMX_VSPL_PRIVATE_ID_SCLDMA] = GetPrivateIdSCLDMA(omx_videosplitter_Private->SCLDMA3fd);
    omx_videosplitter_Private->sPrivateLockConfig.ps32IdBuf[OMX_VSPL_PRIVATE_ID_HVSP] = GetPrivateIdHvsp(omx_videosplitter_Private->hvsp3fd);

    if (omx_base_component_Constructor(openmaxStandComp, cComponentName) != OMX_ErrorNone)
        return OMX_ErrorInsufficientResources;

    if (!strcmp(cComponentName, VSPL_VIDEO_NAME))
    {
        omx_videosplitter_Private->sPortTypesParam[OMX_PortDomainVideo].nStartPortNumber = 0;
        omx_videosplitter_Private->sPortTypesParam[OMX_PortDomainVideo].nPorts = VSPL_PORT_NUM;
    }
    else if (!strcmp(cComponentName, VSPL_IMAGE_NAME) || !strcmp(cComponentName, VSPL_IMAGE_SHRINK_NAME))
    {
        omx_videosplitter_Private->sPortTypesParam[OMX_PortDomainImage].nStartPortNumber = 0;
        omx_videosplitter_Private->sPortTypesParam[OMX_PortDomainImage].nPorts = VSPL_PORT_NUM;
    }

    nPortsCount = VSPL_PORTS(omx_videosplitter_Private);
    omx_videosplitter_Private->ports = calloc(nPortsCount, sizeof(omx_base_PortType *));
    if (omx_videosplitter_Private->ports == NULL)
        return OMX_ErrorInsufficientResources;

    for (i = 0; i < nPortsCount; i++)
    {
        omx_videosplitter_Private->ports[i] = calloc(1, sizeof(omx_videosplitter_PortType));
        if (omx_videosplitter_Private->ports[i] == NULL)
            break;
        if (base_port_Constructor(openmaxStandComp, &omx_videosplitter_Private->ports[i], i, i == 0) != OMX_ErrorNone)
            break;

        omx_videosplitter_Port = (omx_videosplitter_PortType *)omx_videosplitter_Private->ports[i];
        omx_videosplitter_Port->stTargetFramerate.nFmrateNum = 0;
        omx_videosplitter_Port->stTargetFramerate.nFmrateDen = 1;

        if (!strcmp(cComponentName, VSPL_VIDEO_NAME))
        {
            omx_videosplitter_Port->sPortParam.eDomain = OMX_PortDomainVideo;
            omx_videosplitter_Port->nProperty = i == 0 ? 0 : VSPL_PORT_FPS_CONTROL;
            omx_videosplitter_Port->sPortParam.format.video.cMIMEType = malloc(OMX_MAX_STRINGNAME_SIZE);
            strcpy(omx_videosplitter_Port->sPortParam.format.video.cMIMEType, "raw/video");
            omx_videosplitter_Port->sPortParam.format.video.pNativeRender = 0;
            omx_videosplitter_Port->sPortParam.format.video.bFlagErrorConcealment = OMX_FALSE;
            omx_videosplitter_Port->sPortParam.format.video.eCompressionFormat = OMX_VIDEO_CodingUnused;
            omx_videosplitter_Port->sPortParam.format.video.nFrameWidth = 0;
            omx_videosplitter_Port->sPortParam.format.video.nFrameHeight = 0;
            omx_videosplitter_Port->sPortParam.format.video.nStride = 0;
            omx_videosplitter_Port->sPortParam.format.video.nSliceHeight = 0;
            omx_videosplitter_Port->sPortParam.format.video.nBitrate = 0;
            omx_videosplitter_Port->sPortParam.format.video.xFramerate = 15;
            omx_videosplitter_Port->sPortParam.format.video.eColorFormat = OMX_COLOR_FormatUnused;
            omx_videosplitter_Port->sPortParam.format.video.pNativeWindow = NULL;
            omx_videosplitter_Port->sPortParam.nBufferCountMin = 1;
            omx_videosplitter_Port->sPortParam.nBufferCountActual = 1;
            omx_videosplitter_Port->sPortParam.nBufferSize = 0;
        }
        else if (!strcmp(cComponentName, VSPL_IMAGE_NAME))
        {
            omx_videosplitter_Port->sPortParam.eDomain = OMX_PortDomainImage;
            omx_videosplitter_Port->sPortParam.format.image.cMIMEType = malloc(OMX_MAX_STRINGNAME_SIZE);
            strcpy(omx_videosplitter_Port->sPortParam.format.image.cMIMEType, "raw/image");
            omx_videosplitter_Port->sPortParam.format.image.pNativeRender = 0;
            omx_videosplitter_Port->sPortParam.format.image.bFlagErrorConcealment = OMX_FALSE;
            omx_videosplitter_Port->sPortParam.format.image.eCompressionFormat = OMX_IMAGE_CodingUnused;
            omx_videosplitter_Port->sPortParam.nBufferCountMin = 1;
            omx_videosplitter_Port->sPortParam.nBufferCountActual = 1;
            omx_videosplitter_Port->sPortParam.nBufferSize = 0;
            if (!strcmp(cComponentName, VSPL_IMAGE_SHRINK_NAME))
            {
                omx_videosplitter_Port->nProperty = i == 0 ? 0 : VSPL_PORT_SNAPSHOT;
                omx_videosplitter_Port->sPortParam.nBufferCountMin = 0;
                omx_videosplitter_Port->sPortParam.nBufferCountActual = 0;
            }
        }

        if (omx_videosplitter_Port->nProperty & VSPL_PORT_FPS_CONTROL)
        {
            omx_videosplitter_Port->pstFrameRateCountCtx = calloc(1, sizeof(FramerateCounterCtx));
            if (omx_videosplitter_Port->pstFrameRateCountCtx == NULL)
                break;
            InitFpsCounter(omx_videosplitter_Port->pstFrameRateCountCtx, &omx_videosplitter_Port->stTargetFramerate);
            sprintf(omx_videosplitter_Port->pstFrameRateCountCtx->portName, "<video SPL>[%ld]", i);
        }
    }
    if (i != nPortsCount)
        return OMX_ErrorInsufficientResources;

    for (nPortIndex = 0; nPortIndex < VSPL_PORT_NUM; nPortIndex++)
    {
        omx_videosplitter_Private->ePortCapability[nPortIndex] = OMX_VSPL_PORTCAP_BIND2GROUP;
        omx_videosplitter_Private->uMemSize[nPortIndex] = 0;
        for (nBuffIdx = 0; nBuffIdx < VSPL_BUFFER_NUM; nBuffIdx++)
        {
            memset(&omx_videosplitter_Private->sMsysMem[nPortIndex][nBuffIdx], 0, sizeof(MSYS_DMEM_INFO));
            omx_videosplitter_Private->pMmapPtr[nPortIndex][nBuffIdx] = NULL;
        }
    }

    omx_videosplitter_Private->destructor = omx_videosplitter_component_Destructor;
    omx_videosplitter_Private->messageHandler = omx_videosplitter_component_MessageHandler;
    omx_videosplitter_Private->BufferMgmtFunction = omx_videosplitter_BufferMgmtFunction;
    omx_videosplitter_Private->BufferMgmtCallback = omx_videosplitter_BufferMgmtCallback;
    openmaxStandComp->SetParameter = omx_videosplitter_component_SetParameter;
    openmaxStandComp->GetParameter = omx_videosplitter_component_GetParameter;
    openmaxStandComp->SetConfig = omx_videosplitter_component_SetConfig;
    openmaxStandComp->GetConfig = omx_videosplitter_component_GetConfig;

    for (nPortIndex = 0; nPortIndex < VSPL_PORT_NUM; nPortIndex++)
    {
        omx_videosplitter_Private->ports[nPortIndex]->Port_AllocateBuffer = videosplitter_port_AllocateBuffer;
        omx_videosplitter_Private->ports[nPortIndex]->Port_FreeBuffer = videosplitter_port_FreeBuffer;
        omx_videosplitter_Private->ports[nPortIndex]->Port_AllocateTunnelBuffer = videosplitter_port_AllocateTunnelBuffer;
        omx_videosplitter_Private->ports[nPortIndex]->Port_FreeTunnelBuffer = videosplitter_port_FreeTunnelBuffer;
        omx_videosplitter_Private->ports[nPortIndex]->Port_UseBuffer = videosplitter_port_UseBuffer;
        omx_videosplitter_Private->ports[nPortIndex]->Port_SendBufferFunction = videosplitter_port_SendBufferFunction;

        omx_videosplitter_Private->pProcfsDevData = OMX_Procfs_Init(openmaxStandComp, sizeof(OMX_CONFIG_PROCFS_VSPL), FormatSubDeviceAndAttribute);
        if (omx_videosplitter_Private->pProcfsDevData)
        {
            for (i = 0; i < VSPL_PORT_NUM; i++)
                memset(&omx_videosplitter_Private->pProcfsDevData->sSubDevPorts[i], 0, sizeof(PROCFS_PORT_ATTR_LITE));
            omx_videosplitter_Private->pProcfsDevData->nBuffMgmtnum = 0;
            omx_videosplitter_Private->pProcfsDevData->nCompInactive = 0;
            omx_videosplitter_Private->pProcfsDevData->nDeviceID = !strcmp(cComponentName, VSPL_VIDEO_NAME) ? VSPL_VIDEO_DEVICE_ID : VSPL_IMAGE_DEVICE_ID;
        }
    }

    for (i = 0; i < VSPL_PORT_NUM; i++)
        PerfLog_Reset(&omx_videosplitter_Private->sPerformanceLog[i]);

    return OMX_ErrorNone;
}

OMX_ERRORTYPE omx_videosplitter_component_Destructor(OMX_COMPONENTTYPE *openmaxStandComp)
{
    omx_videosplitter_PrivateType *omx_videosplitter_Private = openmaxStandComp->pComponentPrivate;
    omx_videosplitter_PortType *omx_videosplitter_Port;
    ST_IOCTL_SCLDMA_TRIGGER_CONFIG stSCLDMATrigCfg;
    OMX_U32 nPortsCount = VSPL_PORTS(omx_videosplitter_Private);
    OMX_U32 i;

    stSCLDMATrigCfg.bEn = 0;
    stSCLDMATrigCfg.enMemType = E_IOCTL_SCLDMA_MEM_FRM;
    stSCLDMATrigCfg.VerChk_Version = VERCHK_MAGIC | IOCTL_SCLDMA_VERSION;
    stSCLDMATrigCfg.VerChk_Size = sizeof(stSCLDMATrigCfg);
    if (ioctl(omx_videosplitter_Private->SCLDMA3fd, IOCTL_SCLDMA_SET_IN_TRIGGER_CONFIG, &stSCLDMATrigCfg) < 0)
        DEBUG(DEB_LEV_FUNCTION_NAME, "IOCTL_SCLDMA_SET_IN_TRIGGER_CONFIG failed fd=%d,err=%s\n", omx_videosplitter_Private->SCLDMA3fd, strerror(errno));

    stSCLDMATrigCfg.bEn = 0;
    stSCLDMATrigCfg.enMemType = E_IOCTL_SCLDMA_MEM_FRM;
    stSCLDMATrigCfg.VerChk_Version = VERCHK_MAGIC | IOCTL_SCLDMA_VERSION;
    stSCLDMATrigCfg.VerChk_Size = sizeof(stSCLDMATrigCfg);
    if (ioctl(omx_videosplitter_Private->SCLDMA3fd, IOCTL_SCLDMA_SET_OUT_TRIGGER_CONFIG, &stSCLDMATrigCfg) < 0)
        DEBUG(DEB_LEV_FUNCTION_NAME, "IOCTL_SCLDMA_SET_OUT_TRIGGER_CONFIG failed fd=%d,err=%s\n", omx_videosplitter_Private->SCLDMA3fd, strerror(errno));

    close(omx_videosplitter_Private->sysfd);
    close(omx_videosplitter_Private->memfd);
    close(omx_videosplitter_Private->hvsp3fd);
    close(omx_videosplitter_Private->SCLDMA3fd);

    if (omx_videosplitter_Private->sPrivateLockConfig.ps32IdBuf)
        free(omx_videosplitter_Private->sPrivateLockConfig.ps32IdBuf);
    omx_videosplitter_Private->sPrivateLockConfig.ps32IdBuf = NULL;
    omx_videosplitter_Private->sPrivateLockConfig.u8BufSize = 0;

    omx_base_component_Destructor(openmaxStandComp);

    if (omx_videosplitter_Private->ports)
    {
        if (omx_videosplitter_Private->pProcfsDevData)
        {
            omx_videosplitter_Private->pProcfsDevData->nCompInactive = 1;
            OMX_Procfs_Deinit(openmaxStandComp, omx_videosplitter_Private->pProcfsDevData);
        }
        for (i = 0; i < nPortsCount; i++)
        {
            omx_videosplitter_Port = (omx_videosplitter_PortType *)omx_videosplitter_Private->ports[i];
            if (omx_videosplitter_Port)
            {
                if (omx_videosplitter_Port->sPortParam.format.video.cMIMEType)
                {
                    free(omx_videosplitter_Port->sPortParam.format.video.cMIMEType);
                    omx_videosplitter_Port->sPortParam.format.video.cMIMEType = NULL;
                }
                if (omx_videosplitter_Port->stDmaOutBufCfg.stMemPair)
                {
                    free(omx_videosplitter_Port->stDmaOutBufCfg.stMemPair);
                    omx_videosplitter_Port->stDmaOutBufCfg.stMemPair = NULL;
                }
                if (omx_videosplitter_Port->pstFrameRateCountCtx)
                {
                    DeInitFpsCounter(omx_videosplitter_Port->pstFrameRateCountCtx);
                    free(omx_videosplitter_Port->pstFrameRateCountCtx);
                    omx_videosplitter_Port->pstFrameRateCountCtx = NULL;
                }
                omx_videosplitter_Private->ports[i]->PortDestructor(omx_videosplitter_Private->ports[i]);
            }
        }
        free(omx_videosplitter_Private->ports);
        omx_videosplitter_Private->ports = NULL;
    }

    ReleaseInstanceIndex(omx_videosplitter_Private->nInstanceIndex);
    numVSPLInstance--;
    return OMX_ErrorNone;
}

OMX_ERRORTYPE omx_videosplitter_component_Init(OMX_COMPONENTTYPE *openmaxStandComp)
{
    omx_videosplitter_PrivateType *omx_videosplitter_Private = openmaxStandComp->pComponentPrivate;

    omx_videosplitter_Private->isFirstBuffer = 1;
    omx_videosplitter_Private->isNewBuffer = 1;
    return OMX_ErrorNone;
}

OMX_ERRORTYPE omx_videosplitter_component_Deinit(OMX_COMPONENTTYPE *openmaxStandComp)
{
    return OMX_ErrorNone;
}

OMX_ERRORTYPE videosplitter_port_UseBuffer(omx_base_PortType *openmaxStandPort, OMX_BUFFERHEADERTYPE **ppBufferHdr, OMX_U32 nPortIndex, OMX_PTR pAppPrivate, OMX_U32 nSizeBytes, OMX_U8 *pBuffer)
{
    OMX_COMPONENTTYPE *omxComponent = openmaxStandPort->standCompContainer;
    omx_videosplitter_PrivateType *omx_videosplitter_Private = omxComponent->pComponentPrivate;
    OMX_ERRORTYPE err;

    err = base_port_UseDmemBuffer(openmaxStandPort, ppBufferHdr, nPortIndex, pAppPrivate, nSizeBytes, pBuffer);
    if (err == OMX_ErrorNone && openmaxStandPort->sPortParam.nBufferCountActual == openmaxStandPort->nNumAssignedBuffers)
        _layoutPortBuffer2SCLDMA(omx_videosplitter_Private, nPortIndex);
    return err;
}

OMX_BOOL isPortsBeingFlushed(omx_videosplitter_PrivateType *omx_videosplitter_Private)
{
    OMX_U32 nPortsCount = VSPL_PORTS(omx_videosplitter_Private);
    OMX_BOOL ret;
    OMX_U32 i;

    pthread_mutex_lock(&omx_videosplitter_Private->flush_mutex);
    for (i = 0; i < nPortsCount; i++)
    {
        if (PORT_IS_BEING_FLUSHED(omx_videosplitter_Private->ports[i]))
            break;
    }
    ret = i != nPortsCount;
    pthread_mutex_unlock(&omx_videosplitter_Private->flush_mutex);
    return ret;
}

OMX_BOOL isPortsEnabled(omx_videosplitter_PrivateType *omx_videosplitter_Private)
{
    OMX_U32 nPortsCount = VSPL_PORTS(omx_videosplitter_Private);
    OMX_U32 i;

    for (i = 0; i < nPortsCount; i++)
    {
        if (PORT_IS_ENABLED(omx_videosplitter_Private->ports[i]))
            break;
    }
    return i != nPortsCount;
}

OMX_ERRORTYPE SetReusePort(OMX_COMPONENTTYPE *openmaxStandComp, OMX_U32 nTargetReusePortIndex, OMX_BOOL bCheckCondition)
{
    omx_videosplitter_PrivateType *pCompPriv = openmaxStandComp->pComponentPrivate;
    OMX_U32 nNowReusePortIndex = pCompPriv->nReusePortIndex;
    omx_base_PortType *pInPort, *pPort;

    DEBUG(VSPL_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: Target ReusePortIndex = %lu, now ReusePortIndex = %lu\n", __func__, __LINE__, nTargetReusePortIndex, nNowReusePortIndex);

    if (nTargetReusePortIndex == 0 ||
        (nTargetReusePortIndex < VSPL_PORT_NUM && nNowReusePortIndex < VSPL_PORT_NUM) ||
        (nTargetReusePortIndex >= VSPL_PORT_NUM && nTargetReusePortIndex != OMX_VSPL_NULLPORT_INDEX) ||
        (nTargetReusePortIndex == OMX_VSPL_NULLPORT_INDEX && nNowReusePortIndex == OMX_VSPL_NULLPORT_INDEX))
    {
        DEBUG(VSPL_MESSAGES | DEB_LEV_ERR, "%s LINE %d: Set reuse port failed since target port index %lu invalid!!\n", __func__, __LINE__, nTargetReusePortIndex);
        return OMX_ErrorBadPortIndex;
    }

    if (nNowReusePortIndex != OMX_VSPL_NULLPORT_INDEX && nTargetReusePortIndex == OMX_VSPL_NULLPORT_INDEX)
    {
        pPort = pCompPriv->ports[nNowReusePortIndex];
        if (bCheckCondition == OMX_TRUE &&
            ((PORT_IS_ENABLED(pPort) && pCompPriv->state != OMX_StateLoaded) || !PORT_IS_TUNNELED_N_BUFFER_SUPPLIER(pPort)))
        {
            DEBUG(VSPL_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: VSPL States = %d, now ReusePortIndex %lu, TunnelFlags = %lu, PORT_IS_ENABLED = %d\n", __func__, __LINE__,
                pCompPriv->state, nNowReusePortIndex, pCompPriv->ports[nNowReusePortIndex]->nTunnelFlags, PORT_IS_ENABLED(pCompPriv->ports[nNowReusePortIndex]));
            DEBUG(VSPL_MESSAGES | DEB_LEV_ERR, "%s LINE %d: Disable reuse port failed since now reuse port %lu condition incorrent!!\n", __func__, __LINE__, nNowReusePortIndex);
            return OMX_ErrorBadPortIndex;
        }
        pCompPriv->nReusePortIndex = OMX_VSPL_NULLPORT_INDEX;
        pCompPriv->bReuseEnabled = OMX_FALSE;
        DEBUG(VSPL_MESSAGES | DEFAULT_MESSAGES, "%s LINE %d: Disable reuse port successful, now ReusePortIndex = %lu\n", __func__, __LINE__, pCompPriv->nReusePortIndex);
        return OMX_ErrorNone;
    }

    pInPort = pCompPriv->ports[0];
    pPort = pCompPriv->ports[nTargetReusePortIndex];
    if (bCheckCondition == OMX_TRUE &&
        ((PORT_IS_ENABLED(pPort) && pCompPriv->state != OMX_StateLoaded) || !PORT_IS_TUNNELED_N_BUFFER_SUPPLIER(pPort)))
    {
        DEBUG(VSPL_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: VSPL States = %d, target ReusePortIndex, %lu TunnelFlags = %lu, PORT_IS_ENABLED = %d\n", __func__, __LINE__,
            pCompPriv->state, nTargetReusePortIndex, pCompPriv->ports[nTargetReusePortIndex]->nTunnelFlags, PORT_IS_ENABLED(pCompPriv->ports[nTargetReusePortIndex]));
        DEBUG(VSPL_MESSAGES | DEB_LEV_ERR, "%s LINE %d: Enable reuse port failed since target reuse port %lu condition incorrent!!\n", __func__, __LINE__, nTargetReusePortIndex);
        return OMX_ErrorBadPortIndex;
    }

    if (pInPort->sPortParam.format.video.nFrameWidth != pPort->sPortParam.format.video.nFrameWidth ||
        pInPort->sPortParam.format.video.nFrameHeight != pPort->sPortParam.format.video.nFrameHeight ||
        pInPort->sPortParam.format.video.eColorFormat != pPort->sPortParam.format.video.eColorFormat ||
        pInPort->sPortParam.nBufferCountActual != pPort->sPortParam.nBufferCountActual)
    {
        DEBUG(VSPL_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: Input Port %lu WxH = %lux%lu, ColorFormat = %d, BufferCountActual = %lu\n", __func__, __LINE__, 0UL,
            pInPort->sPortParam.format.video.nFrameWidth, pInPort->sPortParam.format.video.nFrameHeight, pInPort->sPortParam.format.video.eColorFormat, pInPort->sPortParam.nBufferCountActual);
        DEBUG(VSPL_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: Output Port %lu WxH = %lux%lu, ColorFormat = %d, BufferCountActual = %lu\n", __func__, __LINE__, nTargetReusePortIndex,
            pPort->sPortParam.format.video.nFrameWidth, pPort->sPortParam.format.video.nFrameHeight, pPort->sPortParam.format.video.eColorFormat, pPort->sPortParam.nBufferCountActual);
        DEBUG(VSPL_MESSAGES | DEB_LEV_ERR, "%s LINE %d: Enable reuse port failed since target reuse port %lu definition not match!!\n", __func__, __LINE__, nTargetReusePortIndex);
        return OMX_ErrorBadPortIndex;
    }

    pCompPriv->nReusePortIndex = nTargetReusePortIndex;
    pCompPriv->bReuseEnabled = OMX_TRUE;
    DEBUG(VSPL_MESSAGES | DEFAULT_MESSAGES, "%s LINE %d: Enable reuse port successful, now ReusePortIndex = %lu\n", __func__, __LINE__, pCompPriv->nReusePortIndex);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE post_callback_event(CALLBACK_EVENTINFO *pCallbackEvtInfo)
{
    omx_videosplitter_PrivateType *omx_videosplitter_Private = pCallbackEvtInfo->openmaxStandComp->pComponentPrivate;

    if (omx_videosplitter_Private->callbacks->EventHandler == NULL)
        return OMX_ErrorBadParameter;
    omx_videosplitter_Private->callbacks->EventHandler(pCallbackEvtInfo->openmaxStandComp, omx_videosplitter_Private->callbackData,
        pCallbackEvtInfo->eEvent, pCallbackEvtInfo->nData1, pCallbackEvtInfo->nData2, pCallbackEvtInfo->pEventData);
    return OMX_ErrorNone;
}

static inline void PerfLog_Start(omx_videosplitter_PrivateType *omx_videosplitter_Private, OMX_U8 nIndex)
{
    if (nIndex < 4)
        omx_videosplitter_Private->sPerformanceLog[nIndex].nTickStart = _OMX_GetSystemTime(OMX_SYSTIME_MS);
}

static inline void PerfLog_Stop(omx_videosplitter_PrivateType *omx_videosplitter_Private, OMX_U8 nIndex)
{
    OMX_PERFLOG_VSPL *pPerfLog = &omx_videosplitter_Private->sPerformanceLog[nIndex];

    if (nIndex < 4 && pPerfLog->nTickStart)
    {
        pPerfLog->nCount++;
        pPerfLog->nTickStart = _OMX_GetSystemTime(OMX_SYSTIME_MS) - pPerfLog->nTickStart;
        pPerfLog->nTickOverall += pPerfLog->nTickStart;
        if (pPerfLog->nTickMax < pPerfLog->nTickStart)
            pPerfLog->nTickMax = pPerfLog->nTickStart;
        pPerfLog->nTickStart = 0;
    }
}

void omx_videosplitter_DrawSWOSD(OMX_COMPONENTTYPE *openmaxStandComp, OMX_BUFFERHEADERTYPE **pBuffer, OMX_U32 nPortIndex)
{
    omx_videosplitter_PrivateType *omx_videosplitter_Private = openmaxStandComp->pComponentPrivate;
    OMX_PERFLOG_VSPL *pPerfLog = &omx_videosplitter_Private->sPerformanceLog[nPortIndex];
    PROCFS_PORT_ATTR_LITE *pAttr;
    CALLBACK_EVENTINFO sCallbackEvtInfo;

    if (VSPL_IS_IMAGE(omx_videosplitter_Private) && stCameraCtrl.bCapturing && stCameraCtrl.bInfoBufAvailable)
    {
        stCameraCtrl.bCapturing = OMX_FALSE;
        stCameraCtrl.bInfoBufAvailable = OMX_FALSE;
        sCallbackEvtInfo.openmaxStandComp = openmaxStandComp;
        sCallbackEvtInfo.eEvent = OMX_EventMstarCameraDebugInfoAvailable;
        sCallbackEvtInfo.nData1 = 0;
        sCallbackEvtInfo.nData2 = 0;
        sCallbackEvtInfo.pEventData = NULL;
        post_callback_event(&sCallbackEvtInfo);
    }

    PerfLog_Start(omx_videosplitter_Private, nPortIndex);
    sCallbackEvtInfo.openmaxStandComp = openmaxStandComp;
    sCallbackEvtInfo.eEvent = OMX_EventMstarVideoBufferAvailable;
    sCallbackEvtInfo.nData1 = nPortIndex;
    sCallbackEvtInfo.nData2 = 0;
    sCallbackEvtInfo.pEventData = pBuffer[nPortIndex];
    post_callback_event(&sCallbackEvtInfo);
    PerfLog_Stop(omx_videosplitter_Private, nPortIndex);

    if (pPerfLog->nCount % 100 == 0)
    {
        if (omx_videosplitter_Private->pProcfsDevData)
        {
            pAttr = &omx_videosplitter_Private->pProcfsDevData->sSubDevPorts[nPortIndex];
            pAttr->nCallbackTimeMax = pPerfLog->nTickMax;
            sprintf(pAttr->szCallbackTimeAvg, "%.2f", (double)pPerfLog->nTickOverall / (double)pPerfLog->nCount);
        }
        PerfLog_Reset(pPerfLog);
    }
}

static inline OMX_U32 GopSocketIndex(omx_videosplitter_PrivateType *omx_videosplitter_Private, OMX_U32 nPortIndex)
{
    return !strcmp(omx_videosplitter_Private->name, VSPL_IMAGE_NAME) ? nPortIndex + 3 : nPortIndex - 1;
}

void omx_videosplitter_SetupHWOSD(OMX_COMPONENTTYPE *openmaxStandComp, OMX_BUFFERHEADERTYPE **pBuffer, OMX_U32 nPortIndex)
{
    omx_videosplitter_PrivateType *omx_videosplitter_Private = openmaxStandComp->pComponentPrivate;
    omx_videosplitter_PortType *omx_videosplitter_Port = (omx_videosplitter_PortType *)omx_videosplitter_Private->ports[nPortIndex];
    MST_KMA *pInputKMA = pBuffer[0]->pAppPrivate;
    OMX_GOP_FB_INFO *hFrameBufferInfo;
    FB_GOP_GWIN_CONFIG GWinConfig;
    FB_GOP_ALPHA_CONFIG AlphaConfig;
    FB_GOP_SW_INV_TABLE AEInfo;

    AEInfo.invTable = (unsigned char *)&pInputKMA->ae_data;
    AEInfo.size = pInputKMA->ae_size;

    hFrameBufferInfo = GopInfo.hLatestFrameBufferInfoOfPort[GopSocketIndex(omx_videosplitter_Private, nPortIndex)];
    if (hFrameBufferInfo)
    {
        if (GopInfo.bEnableInvColor == OMX_TRUE)
        {
            GopInfo.SCLConfig.bScalingEn = 1;
            GopInfo.SCLConfig.u32ScalerWidth = omx_videosplitter_Port->stDmaOutBufCfg.u16Width;
            GopInfo.SCLConfig.u32ScalerHeight = omx_videosplitter_Port->stDmaOutBufCfg.u16Height;
            if (GopInfo.SCLConfig.u32ScalerWidth > GopInfo.VScreenInfo.xres)
                GopInfo.SCLConfig.u32ScalerWidth = GopInfo.VScreenInfo.xres;
            if (GopInfo.SCLConfig.u32ScalerHeight > GopInfo.VScreenInfo.yres)
                GopInfo.SCLConfig.u32ScalerHeight = GopInfo.VScreenInfo.yres;
            OMX_GOP_SetSCLConfig(&GopInfo, &GopInfo.SCLConfig);
            OMX_GOP_SetAEInfo(&GopInfo, &AEInfo, nPortIndex);
        }
        GWinConfig.u18HStart = 0;
        GWinConfig.u18VStart = 0;
        GWinConfig.u18HEnd = omx_videosplitter_Port->stDmaOutBufCfg.u16Width < GopInfo.VScreenInfo.xres ? omx_videosplitter_Port->stDmaOutBufCfg.u16Width : GopInfo.VScreenInfo.xres;
        GWinConfig.u18VEnd = omx_videosplitter_Port->stDmaOutBufCfg.u16Height < GopInfo.VScreenInfo.yres ? omx_videosplitter_Port->stDmaOutBufCfg.u16Height : GopInfo.VScreenInfo.yres;
        OMX_GOP_SetGWin(&GopInfo, &GWinConfig);
        OMX_GOP_SetAlpha(&GopInfo, &GopInfo.AlphaConfig);
        if (ioctl(omx_videosplitter_Private->sysfd, IOCTL_MSYS_FLUSH_MEMORY, 1) != 0)
            DEBUG(VSPL_MESSAGES | DEB_LEV_ERR, "%s LINE %d: IOCTL_SYS_FLUSH_MEMORY failed\n", __func__, __LINE__);
        OMX_GOP_PanDisplay(&GopInfo, hFrameBufferInfo);
    }
    else
    {
        GWinConfig.u18HStart = 0;
        GWinConfig.u18HEnd = 1;
        GWinConfig.u18VStart = 0;
        GWinConfig.u18VEnd = 1;
        OMX_GOP_SetGWin(&GopInfo, &GWinConfig);
        AlphaConfig.bEn = 1;
        AlphaConfig.enAlphaType = CONST_ALPHA;
        AlphaConfig.u8Alpha = 0;
        OMX_GOP_SetAlpha(&GopInfo, &AlphaConfig);
    }
    omx_videosplitter_Private->BufferMgmtCallback(openmaxStandComp, pBuffer[0], pBuffer[nPortIndex], OMX_TRUE);
}

void omx_videosplitter_BufferMgmtCallback(OMX_COMPONENTTYPE *openmaxStandComp, OMX_BUFFERHEADERTYPE *pInputbuffer, OMX_BUFFERHEADERTYPE *pOutputbuffer, OMX_BOOL bDummyMode)
{
    omx_videosplitter_PrivateType *omx_videosplitter_Private;
    omx_videosplitter_PortType *omx_videosplitter_inPort, *omx_videosplitter_outPort;
    PROCFS_PORT_ATTR_LITE *pInAttr, *pOutAttr;
    MST_KMA *pInputKMA, *pOutputKMA;
    OMX_U32 nInputIndex, nOutputIndex;
    struct pollfd stPoll_SCLDMA3_W;
    int ret;

    if (openmaxStandComp == NULL)
        return;
    omx_videosplitter_Private = openmaxStandComp->pComponentPrivate;
    if (omx_videosplitter_Private == NULL || pInputbuffer == NULL || pOutputbuffer == NULL)
        return;

    nInputIndex = pInputbuffer->nInputPortIndex;
    nOutputIndex = pOutputbuffer->nOutputPortIndex;
    pInputKMA = pInputbuffer->pAppPrivate;
    pOutputKMA = pOutputbuffer->pAppPrivate;
    omx_videosplitter_inPort = (omx_videosplitter_PortType *)omx_videosplitter_Private->ports[nInputIndex];
    omx_videosplitter_outPort = (omx_videosplitter_PortType *)omx_videosplitter_Private->ports[nOutputIndex];

    pOutputbuffer->nTimeStamp = pInputbuffer->nTimeStamp;
    if (omx_videosplitter_Private->nReusePortIndex == nOutputIndex)
        memcpy(pOutputKMA, pInputKMA, sizeof(MST_KMA));
    else
    {
        MultiInstance_TryLock(omx_videosplitter_Private->SCLDMA3fd, &omx_videosplitter_Private->sPrivateLockConfig);
        if (VSPL_IS_IMAGE(omx_videosplitter_Private))
            DEBUG(VSPL_MESSAGES | DEB_LEV_SIMPLE_SEQ, "<ISPL> MultiInstance_TryLock \r\n");
        else
            DEBUG(VSPL_MESSAGES | DEB_LEV_SIMPLE_SEQ, "<VSPL> MultiInstance_TryLock \r\n");

        stPoll_SCLDMA3_W.fd = omx_videosplitter_Private->SCLDMA3fd;
        stPoll_SCLDMA3_W.events = POLLIN;
        stPoll_SCLDMA3_W.revents = 0;
        if (omx_videosplitter_do_scaling(omx_videosplitter_Private, pInputbuffer, pOutputbuffer, bDummyMode) < 0)
        {
            DEBUG(VSPL_MESSAGES | DEFAULT_MESSAGES, "<VSPL>[%ld] do_SC3 failed!!\n", nOutputIndex);
            MultiInstance_UnLock(omx_videosplitter_Private->SCLDMA3fd, &omx_videosplitter_Private->sPrivateLockConfig);
            return;
        }
        ret = poll(&stPoll_SCLDMA3_W, 1, 100);
        if (ret > 0)
        {
            if (stPoll_SCLDMA3_W.revents & POLLIN)
                DEBUG(VSPL_MESSAGES | DEB_LEV_PARAMS, "<VSPL>[%ld] Polling SCL success, ret<0x%x> revent<0x%x> @ %llu\n", nOutputIndex, ret, stPoll_SCLDMA3_W.revents, _OMX_GetSystemTime(OMX_SYSTIME_MS));
        }
        else
            DEBUG(VSPL_MESSAGES | DEB_LEV_ERR, "<VSPL>[%ld] Polling SCL failed!! ret<0x%x> @ %llu\n", nOutputIndex, ret, _OMX_GetSystemTime(OMX_SYSTIME_MS));

        if (VSPL_IS_IMAGE(omx_videosplitter_Private))
            DEBUG(VSPL_MESSAGES | DEB_LEV_SIMPLE_SEQ, " <ISPL> MultiInstance_UnLock \r\n");
        else
            DEBUG(VSPL_MESSAGES | DEB_LEV_SIMPLE_SEQ, " <VSPL> MultiInstance_UnLock \r\n");
        MultiInstance_UnLock(omx_videosplitter_Private->SCLDMA3fd, &omx_videosplitter_Private->sPrivateLockConfig);
        if (ret <= 0)
            return;
    }

    pOutputbuffer->nFilledLen = CalculateBufferSize(omx_videosplitter_outPort->stDmaOutBufCfg.u16Width, omx_videosplitter_outPort->stDmaOutBufCfg.u16Height, omx_videosplitter_outPort->stDmaOutBufCfg.eColor);
    if (omx_videosplitter_outPort->stDmaOutBufCfg.eColor == OMX_COLOR_FormatYCbYCr)
    {
        pOutputKMA->stDMALayoutInfo.nLumaSize = pOutputbuffer->nFilledLen / 2;
        pOutputKMA->stDMALayoutInfo.nChromaSize = pOutputbuffer->nFilledLen / 2;
    }
    else
    {
        pOutputKMA->stDMALayoutInfo.nLumaSize = pOutputbuffer->nFilledLen * 2 / 3;
        pOutputKMA->stDMALayoutInfo.nChromaSize = pOutputbuffer->nFilledLen * 2 / 6;
    }
    DEBUG(VSRC_MESSAGES | DEB_LEV_PARAMS, "<%s SPL>[%ld] Luma<%p> nLumaSize<%ld> Chroma<%p> nChromaSize<%ld> bDummyMode<%d>\r\n", COMP_SHORT_NAME(omx_videosplitter_Private), nOutputIndex,
        pOutputKMA->stDMALayoutInfo.pLuma, pOutputKMA->stDMALayoutInfo.nLumaSize, pOutputKMA->stDMALayoutInfo.pChroma, pOutputKMA->stDMALayoutInfo.nChromaSize, bDummyMode);

    if (omx_videosplitter_Private->pProcfsDevData)
    {
        pInAttr = &omx_videosplitter_Private->pProcfsDevData->sSubDevPorts[nInputIndex];
        pOutAttr = &omx_videosplitter_Private->pProcfsDevData->sSubDevPorts[nOutputIndex];
        pInAttr->nFrameWidth = omx_videosplitter_inPort->stDmaOutBufCfg.u16Width;
        pInAttr->nFrameHeight = omx_videosplitter_inPort->stDmaOutBufCfg.u16Height;
        pInAttr->nFrameColor = omx_videosplitter_inPort->stDmaOutBufCfg.eColor;
        pInAttr->nFrameBaseY = (OMX_U32)pInputKMA->stDMALayoutInfo.pLuma;
        pInAttr->nFrameBaseC = (OMX_U32)pInputKMA->stDMALayoutInfo.pChroma;
        pInAttr->nTimeStamp = pOutputbuffer->nTimeStamp;
        pOutAttr->nFrameWidth = omx_videosplitter_outPort->stDmaOutBufCfg.u16Width;
        pOutAttr->nFrameHeight = omx_videosplitter_outPort->stDmaOutBufCfg.u16Height;
        pOutAttr->nFrameColor = omx_videosplitter_outPort->stDmaOutBufCfg.eColor;
        pOutAttr->nFrameBaseY = (OMX_U32)pOutputKMA->stDMALayoutInfo.pLuma;
        pOutAttr->nFrameBaseC = (OMX_U32)pOutputKMA->stDMALayoutInfo.pChroma;
        pOutAttr->nTimeStamp = pOutputbuffer->nTimeStamp;
    }
}

void *omx_videosplitter_BufferMgmtFunction(void *param)
{
    OMX_COMPONENTTYPE *openmaxStandComp = param;
    omx_videosplitter_PrivateType *omx_videosplitter_Private = openmaxStandComp->pComponentPrivate;
    omx_base_PortType *pPort[VSPL_PORT_NUM];
    tsem_t *pBufferSem[VSPL_PORT_NUM];
    queue_t *pBufferQueue[VSPL_PORT_NUM];
    OMX_BUFFERHEADERTYPE *pBuffer[VSPL_PORT_NUM];
    OMX_BOOL isBufferNeeded[VSPL_PORT_NUM];
    omx_videosplitter_PortType *omx_videosplitter_inPort, *omx_videosplitter_Port;
    omx_base_PortType *pReusingInputPort = omx_videosplitter_Private->ports[0];
    queue_t *pReusingInputBufferQueue = pReusingInputPort->pProcessedBufferQueue;
    tsem_t *pReusingInputBufferSem = pReusingInputPort->pProcessedBufferSem;
    OMX_BUFFERHEADERTYPE *pReusingInputBuffer;
    OMX_U32 nPortsCount = VSPL_PORTS(omx_videosplitter_Private);
    OMX_U32 nReusePortIndex = OMX_VSPL_NULLPORT_INDEX;
    OMX_U32 nPortIndex, nFps;
    MST_KMA *pInputKMA, *pOutputKMA;
    FrameRate stDestFrameRate;
    int timeout;

    DEBUG(DEB_LEV_SIMPLE_SEQ, "In %s\n", __func__);

    for (nPortIndex = 0; nPortIndex < nPortsCount; nPortIndex++)
    {
        pPort[nPortIndex] = omx_videosplitter_Private->ports[nPortIndex];
        pBufferSem[nPortIndex] = pPort[nPortIndex]->pBufferSem;
        pBufferQueue[nPortIndex] = pPort[nPortIndex]->pBufferQueue;
        pBuffer[nPortIndex] = NULL;
        isBufferNeeded[nPortIndex] = OMX_TRUE;
    }
    omx_videosplitter_inPort = (omx_videosplitter_PortType *)pPort[0];

    if (!strcmp(omx_videosplitter_Private->name, VSPL_VIDEO_NAME))
    {
        char Key[32] = "mstar.omx.vspl.dbg.fbgen";
        char Value[32] = { 0 };

        _OMX_PropertyGet(Key, Value, "0");
        if (!strcmp(Value, "1"))
        {
            omx_videosplitter_Private->bUpdateFBThreadStart = OMX_TRUE;
            pthread_create(&omx_videosplitter_Private->UpdateFBThread, NULL, OMX_GOP_FBPatternGen, openmaxStandComp);
        }
    }

    while (omx_videosplitter_Private->state == OMX_StateIdle || omx_videosplitter_Private->state == OMX_StateExecuting || omx_videosplitter_Private->state == OMX_StatePause ||
           omx_videosplitter_Private->transientState == OMX_TransStateLoadedToIdle)
    {
        if (nReusePortIndex != omx_videosplitter_Private->nReusePortIndex)
        {
            nReusePortIndex = omx_videosplitter_Private->nReusePortIndex;
            DEBUG(VSPL_MESSAGES | DEFAULT_MESSAGES, "%s LINE %d: Now ReusePortIndex = %lu\n", __func__, __LINE__, nReusePortIndex);
        }

        while (isPortsBeingFlushed(omx_videosplitter_Private))
        {
            DEBUG(VSPL_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s 1 signalling flush all cond iF=%d,oF=%d iSemVal=%d,oSemval=%d\n", __func__,
                isBufferNeeded[0], isBufferNeeded[1], pBufferSem[0]->semval, pBufferSem[1]->semval);

            for (nPortIndex = 0; nPortIndex < nPortsCount; nPortIndex++)
            {
                if (isBufferNeeded[nPortIndex] == OMX_FALSE && PORT_IS_BEING_FLUSHED(pPort[nPortIndex]))
                {
                    pPort[nPortIndex]->ReturnBufferFunction(pPort[nPortIndex], pBuffer[nPortIndex]);
                    pBuffer[nPortIndex] = NULL;
                    isBufferNeeded[nPortIndex] = OMX_TRUE;
                    DEBUG(VSPL_MESSAGES | DEB_LEV_SIMPLE_SEQ, "Ports %lu are flushing, so returning buffer\n", nPortIndex);
                }
            }

            if (nReusePortIndex != OMX_VSPL_NULLPORT_INDEX && PORT_IS_BEING_FLUSHED(pPort[nReusePortIndex]) && getquenelem(pReusingInputBufferQueue) != 0)
            {
                DEBUG(VSPL_MESSAGES | DEFAULT_MESSAGES, "%s LINE %d: Clean ReusingInputBuffer Queue since it isn't empty when reuse port is flushing.\n", __func__, __LINE__);
                DEBUG(VSPL_MESSAGES | DEFAULT_MESSAGES, "%s LINE %d: Dequeue ReusingInputBuffer Queue, semval = %d, nelem = %d\n", __func__, __LINE__, pReusingInputBufferSem->semval, getquenelem(pReusingInputBufferQueue));
                while (getquenelem(pReusingInputBufferQueue) > 0)
                {
                    tsem_down(pReusingInputBufferSem);
                    pReusingInputBuffer = dequeue(pReusingInputBufferQueue);
                    if (pReusingInputBuffer == NULL)
                    {
                        DEBUG(VSPL_MESSAGES | DEB_LEV_ERR, "%s LINE %d: Dequeue ReusingInputBuffer Queue failed, semval = %d, nelem = %d\n", __func__, __LINE__, pReusingInputBufferSem->semval, getquenelem(pReusingInputBufferQueue));
                        break;
                    }
                    DEBUG(VSPL_MESSAGES | DEFAULT_MESSAGES, "%s LINE %d: Return ReusingInputBuffer Handler = %p, Addr = %p, Flag = 0x%lx, TS = %lld, FilledLen = %lu\n", __func__, __LINE__,
                        pReusingInputBuffer, pReusingInputBuffer->pBuffer, pReusingInputBuffer->nFlags, pReusingInputBuffer->nTimeStamp, pReusingInputBuffer->nFilledLen);
                    pReusingInputPort->ReturnBufferFunction(pReusingInputPort, pReusingInputBuffer);
                }
            }

            DEBUG(VSPL_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s 2 signalling flush all cond iF=%d,oF=%d iSemVal=%d,oSemval=%d\n", __func__,
                isBufferNeeded[0], isBufferNeeded[1], pBufferSem[0]->semval, pBufferSem[1]->semval);
            tsem_up(omx_videosplitter_Private->flush_all_condition);
            tsem_down(omx_videosplitter_Private->flush_condition);
        }

        while (omx_videosplitter_Private->state >= OMX_StateIdle && !isPortsBeingFlushed(omx_videosplitter_Private) &&
               isBufferNeeded[0] == OMX_TRUE && pBufferSem[0]->semval == 0)
        {
            while (1)
            {
                timeout = 0;
                if (omx_videosplitter_Private->state == OMX_StateExecuting && !strcmp(omx_videosplitter_Private->name, VSPL_VIDEO_NAME))
                {
                    nFps = omx_videosplitter_inPort->stTargetFramerate.nFmrateNum / omx_videosplitter_inPort->stTargetFramerate.nFmrateDen;
                    if (nFps)
                        timeout = 4000 / (int)(nFps * 2);
                }
                if (tsem_timed_down(omx_videosplitter_Private->bMgmtSem, timeout) == 0)
                    break;
                DEBUG(VSPL_MESSAGES | DEB_LEV_ERR, "<%s SPL>[0] have no buffer for %d ms\n", COMP_SHORT_NAME(omx_videosplitter_Private), timeout);
            }
        }

        if (omx_videosplitter_Private->state < OMX_StateIdle)
        {
            DEBUG(VSPL_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s Buffer Management Thread is exiting\n", __func__);
            break;
        }

        for (nPortIndex = 0; nPortIndex < nPortsCount; nPortIndex++)
        {
            DEBUG(VSPL_MESSAGES | DEB_LEV_SIMPLE_SEQ, "Get buffer handler for port %lu semval=%d\n", nPortIndex, pBufferSem[nPortIndex]->semval);
            if (PORT_IS_ENABLED(pPort[nPortIndex]) && pBufferSem[nPortIndex]->semval != 0 && isBufferNeeded[nPortIndex] == OMX_TRUE)
            {
                tsem_down(pBufferSem[nPortIndex]);
                if (getquenelem(pBufferQueue[nPortIndex]) > 0)
                {
                    isBufferNeeded[nPortIndex] = OMX_FALSE;
                    pBuffer[nPortIndex] = dequeue(pBufferQueue[nPortIndex]);
                    if (pBuffer[nPortIndex] == NULL)
                    {
                        DEBUG(VSPL_MESSAGES | DEB_LEV_ERR, "Had NULL input buffer!!\n");
                        break;
                    }
                }
            }
        }

        if (omx_videosplitter_Private->pProcfsDevData)
            omx_videosplitter_Private->pProcfsDevData->nBuffMgmtnum++;

        if (isBufferNeeded[0] == OMX_FALSE)
        {
            if (pBuffer[0]->hMarkTargetComponent != NULL)
            {
                if ((OMX_COMPONENTTYPE *)pBuffer[0]->hMarkTargetComponent == openmaxStandComp)
                    omx_videosplitter_Private->callbacks->EventHandler(openmaxStandComp, omx_videosplitter_Private->callbackData, OMX_EventMark, 1, 0, pBuffer[0]->pMarkData);
                else
                {
                    omx_videosplitter_Private->pMark.hMarkTargetComponent = pBuffer[0]->hMarkTargetComponent;
                    omx_videosplitter_Private->pMark.pMarkData = pBuffer[0]->pMarkData;
                }
                pBuffer[0]->hMarkTargetComponent = NULL;
            }

            for (nPortIndex = 0; nPortIndex < nPortsCount; nPortIndex++)
            {
                if (isBufferNeeded[nPortIndex] == OMX_FALSE && omx_videosplitter_Private->pMark.hMarkTargetComponent != NULL)
                {
                    pBuffer[nPortIndex]->hMarkTargetComponent = omx_videosplitter_Private->pMark.hMarkTargetComponent;
                    pBuffer[nPortIndex]->pMarkData = omx_videosplitter_Private->pMark.pMarkData;
                }
            }
            omx_videosplitter_Private->pMark.hMarkTargetComponent = NULL;
            omx_videosplitter_Private->pMark.pMarkData = NULL;

            if ((pBuffer[0]->nFlags & OMX_BUFFERFLAG_EOS) && pBuffer[0]->nFilledLen == 0)
            {
                for (nPortIndex = 1; nPortIndex < nPortsCount; nPortIndex++)
                {
                    if (pBuffer[nPortIndex])
                    {
                        DEBUG(DEB_LEV_FULL_SEQ, "Detected EOS flags in input port %lu, buffer %p, FilledLen = %lu\n", nPortIndex, pBuffer[nPortIndex], pBuffer[nPortIndex]->nFilledLen);
                        pBuffer[nPortIndex]->nFlags = pBuffer[0]->nFlags;
                        omx_videosplitter_Private->callbacks->EventHandler(openmaxStandComp, omx_videosplitter_Private->callbackData, OMX_EventBufferFlag, nPortIndex, pBuffer[nPortIndex]->nFlags, NULL);
                        pPort[nPortIndex]->ReturnBufferFunction(pPort[nPortIndex], pBuffer[nPortIndex]);
                        pBuffer[nPortIndex] = NULL;
                        isBufferNeeded[nPortIndex] = OMX_TRUE;
                    }
                }
                pBuffer[0]->nFlags = 0;
            }
            else if (omx_videosplitter_Private->state == OMX_StateExecuting)
            {
                if (pBuffer[0]->nFilledLen != 0)
                {
                    pInputKMA = pBuffer[0]->pAppPrivate;
                    omx_videosplitter_inPort->stTargetFramerate = pInputKMA->stSourcePreciseFrameRate;

                    for (nPortIndex = 1; nPortIndex < nPortsCount; nPortIndex++)
                    {
                        if (pBuffer[nPortIndex] == NULL)
                            continue;
                        if (nPortIndex == nReusePortIndex && pBuffer[nPortIndex]->pBuffer != pBuffer[0]->pBuffer)
                        {
                            DEBUG(VSPL_MESSAGES | DEFAULT_MESSAGES, "%s LINE %d: Skip port %lu since reuse output buffer %p doesn't sync with input buffer %p\n", __func__, __LINE__,
                                nReusePortIndex, pBuffer[nReusePortIndex]->pBuffer, pBuffer[0]->pBuffer);
                            continue;
                        }

                        omx_videosplitter_Port = (omx_videosplitter_PortType *)pPort[nPortIndex];
                        pOutputKMA = pBuffer[nPortIndex]->pAppPrivate;
                        stDestFrameRate = omx_videosplitter_Port->stTargetFramerate;
                        if (omx_videosplitter_Port->pstFrameRateCountCtx)
                        {
                            if (pInputKMA->stSourcePreciseFrameRate.nFmrateNum / pInputKMA->stSourcePreciseFrameRate.nFmrateDen < stDestFrameRate.nFmrateNum / stDestFrameRate.nFmrateDen)
                                stDestFrameRate = pInputKMA->stSourcePreciseFrameRate;
                            if (FramerateNeedToSkip(omx_videosplitter_Port->pstFrameRateCountCtx, &stDestFrameRate, &pBuffer[0]->nTimeStamp))
                            {
                                AddNewFrame(omx_videosplitter_Port->pstFrameRateCountCtx, OMX_FALSE, pBuffer[0]->nTimeStamp);
                                continue;
                            }
                            AddNewFrame(omx_videosplitter_Port->pstFrameRateCountCtx, OMX_TRUE, pBuffer[0]->nTimeStamp);
                        }
                        pOutputKMA->stSourcePreciseFrameRate = stDestFrameRate;

                        if (GopInfo.bInitGOP)
                        {
                            pthread_mutex_lock(&GopInfo.mutex);
                            omx_videosplitter_SetupHWOSD(openmaxStandComp, pBuffer, nPortIndex);
                            omx_videosplitter_Private->BufferMgmtCallback(openmaxStandComp, pBuffer[0], pBuffer[nPortIndex], OMX_FALSE);
                            pthread_mutex_unlock(&GopInfo.mutex);
                        }
                        else
                            omx_videosplitter_Private->BufferMgmtCallback(openmaxStandComp, pBuffer[0], pBuffer[nPortIndex], OMX_FALSE);

                        DEBUG(VSPL_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: Now Buffer[%lu] Handler = %p, Addr = %p, Flag = 0x%lx, TS = %lld, FilledLen = %lu\n", __func__, __LINE__, nPortIndex,
                            pBuffer[nPortIndex], pBuffer[nPortIndex]->pBuffer, pBuffer[nPortIndex]->nFlags, pBuffer[nPortIndex]->nTimeStamp, pBuffer[nPortIndex]->nFilledLen);

                        if (pBuffer[nPortIndex]->nFilledLen != 0 || (pBuffer[nPortIndex]->nFlags & OMX_BUFFERFLAG_EOS))
                        {
                            if (nPortIndex == nReusePortIndex)
                            {
                                pBuffer[0]->nFlags |= VSPL_BUFFERFLAG_REUSE_INPUT;
                                pBuffer[nPortIndex]->nFlags |= VSPL_BUFFERFLAG_REUSE_OUTPUT;
                            }
                            else
                            {
                                DEBUG(VSPL_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: Return Buffer[%lu] Handler = %p, Addr = %p, Flag = 0x%lx, TS = %lld, FilledLen = %lu\n", __func__, __LINE__, nPortIndex,
                                    pBuffer[nPortIndex], pBuffer[nPortIndex]->pBuffer, pBuffer[nPortIndex]->nFlags, pBuffer[nPortIndex]->nTimeStamp, pBuffer[nPortIndex]->nFilledLen);
                                omx_videosplitter_DrawSWOSD(openmaxStandComp, pBuffer, nPortIndex);
                                pPort[nPortIndex]->ReturnBufferFunction(pPort[nPortIndex], pBuffer[nPortIndex]);
                                pBuffer[nPortIndex] = NULL;
                                isBufferNeeded[nPortIndex] = OMX_TRUE;
                            }
                        }
                    }
                    pBuffer[0]->nFilledLen = 0;
                }
                else
                    isBufferNeeded[0] = OMX_TRUE;
            }
            else
            {
                DEBUG(DEB_LEV_ERR, "In %s Received Buffer in non-Executing State(%x)\n", __func__, (int)omx_videosplitter_Private->state);
                if (omx_videosplitter_Private->transientState == OMX_TransStateExecutingToIdle || omx_videosplitter_Private->transientState == OMX_TransStatePauseToIdle)
                    pBuffer[0]->nFilledLen = 0;
                else if (pBuffer[0] == NULL)
                    isBufferNeeded[0] = OMX_TRUE;
            }

            if (omx_videosplitter_Private->state == OMX_StatePause && !isPortsBeingFlushed(omx_videosplitter_Private))
            {
                DEBUG(VSPL_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s Waiting at paused state \r\n", __func__);
                tsem_wait(omx_videosplitter_Private->bStateSem);
            }
        }

        if (omx_videosplitter_Private->state == OMX_StatePause && !isPortsBeingFlushed(omx_videosplitter_Private))
        {
            DEBUG(VSPL_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s Waiting at paused state \r\n", __func__);
            tsem_wait(omx_videosplitter_Private->bStateSem);
        }

        if (pBuffer[0])
        {
            if (pBuffer[0]->nFlags & VSPL_BUFFERFLAG_REUSE_INPUT)
            {
                pBuffer[0]->nFlags &= ~VSPL_BUFFERFLAG_REUSE_INPUT;
                DEBUG(VSPL_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: Return Buffer[%lu] Handler = %p, Addr = %p, Flag = 0x%lx, TS = %lld, FilledLen = %lu\n", __func__, __LINE__, nReusePortIndex,
                    pBuffer[nReusePortIndex], pBuffer[nReusePortIndex]->pBuffer, pBuffer[nReusePortIndex]->nFlags, pBuffer[nReusePortIndex]->nTimeStamp, pBuffer[nReusePortIndex]->nFilledLen);
                omx_videosplitter_DrawSWOSD(openmaxStandComp, pBuffer, nReusePortIndex);
                pPort[nReusePortIndex]->ReturnBufferFunction(pPort[nReusePortIndex], pBuffer[nReusePortIndex]);
                pBuffer[nReusePortIndex] = NULL;
                isBufferNeeded[nReusePortIndex] = OMX_TRUE;

                DEBUG(VSPL_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: Cache ReusingInputBuffer Handler = %p, Addr = %p, Flag = 0x%lx, TS = %lld, FilledLen = %lu\n", __func__, __LINE__,
                    pBuffer[0], pBuffer[0]->pBuffer, pBuffer[0]->nFlags, pBuffer[0]->nTimeStamp, pBuffer[0]->nFilledLen);
                DEBUG(VSPL_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: Queue ReusingInputBuffer Queue, semval = %d, nelem = %d\n", __func__, __LINE__, pReusingInputBufferSem->semval, getquenelem(pReusingInputBufferQueue));
                if (queue(pReusingInputBufferQueue, pBuffer[0]) != 0)
                {
                    DEBUG(VSPL_MESSAGES | DEB_LEV_ERR, "%s LINE %d: Queue ReusingInputBuffer Queue failed, semval = %d, nelem = %d\n", __func__, __LINE__, pReusingInputBufferSem->semval, getquenelem(pReusingInputBufferQueue));
                    break;
                }
                tsem_up(pReusingInputBufferSem);
                pBuffer[0] = NULL;
            }
            else if (isBufferNeeded[0] == OMX_TRUE && PORT_IS_ENABLED(pPort[0]))
            {
                pPort[0]->ReturnBufferFunction(pPort[0], pBuffer[0]);
                pBuffer[0] = NULL;
            }
        }
    }

    if (!strcmp(omx_videosplitter_Private->name, VSPL_VIDEO_NAME) && omx_videosplitter_Private->bUpdateFBThreadStart == OMX_TRUE)
    {
        omx_videosplitter_Private->bUpdateFBThreadStart = OMX_FALSE;
        pthread_join(omx_videosplitter_Private->UpdateFBThread, NULL);
    }
    DEBUG(VSPL_MESSAGES | DEB_LEV_SIMPLE_SEQ, "Exiting Buffer Management Thread\n");
    return NULL;
}

OMX_ERRORTYPE omx_videosplitter_component_SetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure)
{
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_videosplitter_PrivateType *omx_videosplitter_Private = openmaxStandComp->pComponentPrivate;
    omx_videosplitter_PortType *omx_videosplitter_Port;
    OMX_PARAM_PORTDEFINITIONTYPE *pPortDef;
    OMX_PARAM_COMPONENTROLETYPE *pComponentRole;
    PROCFS_PORT_ATTR_LITE *pAttr;
    OMX_U32 nPortIndex;

    if (ComponentParameterStructure == NULL)
        return OMX_ErrorBadParameter;

    DEBUG(DEB_LEV_SIMPLE_SEQ, "   Setting parameter %x\n", nParamIndex);

    switch ((int)nParamIndex)
    {
    case OMX_IndexParamPortDefinition:
        pPortDef = ComponentParameterStructure;
        nPortIndex = pPortDef->nPortIndex;
        if (nPortIndex == omx_videosplitter_Private->nReusePortIndex || (nPortIndex == 0 && omx_videosplitter_Private->nReusePortIndex != OMX_VSPL_NULLPORT_INDEX))
        {
            DEBUG(VSPL_MESSAGES | DEB_LEV_ERR, "%s LINE %d: Cannot change port %lu's definition since port %lu is reuse port!!\n", __func__, __LINE__, nPortIndex, omx_videosplitter_Private->nReusePortIndex);
            return OMX_ErrorBadPortIndex;
        }
        if (nPortIndex >= VSPL_PORT_NUM)
            return OMX_ErrorBadPortIndex;

        omx_videosplitter_Port = (omx_videosplitter_PortType *)omx_videosplitter_Private->ports[nPortIndex];
        omx_base_component_SetParameter(hComponent, OMX_IndexParamPortDefinition, ComponentParameterStructure);
        if (omx_base_component_SetParameter(hComponent, OMX_IndexParamPortDefinition, ComponentParameterStructure) != OMX_ErrorNone)
            break;

        if (pPortDef->eDomain == OMX_PortDomainVideo)
        {
            omx_videosplitter_Port->stDmaOutBufCfg.eColor = pPortDef->format.video.eColorFormat;
            omx_videosplitter_Port->stDmaOutBufCfg.u16Width = pPortDef->format.video.nFrameWidth;
            omx_videosplitter_Port->stDmaOutBufCfg.u16Height = pPortDef->format.video.nFrameHeight;
        }
        else if (pPortDef->eDomain == OMX_PortDomainImage)
        {
            omx_videosplitter_Port->stDmaOutBufCfg.eColor = pPortDef->format.image.eColorFormat;
            omx_videosplitter_Port->stDmaOutBufCfg.u16Width = pPortDef->format.image.nFrameWidth;
            omx_videosplitter_Port->stDmaOutBufCfg.u16Height = pPortDef->format.image.nFrameHeight;
        }
        omx_videosplitter_Port->sPortParam.nBufferSize = CalculateBufferSize(ALIGN_UP(omx_videosplitter_Port->stDmaOutBufCfg.u16Width, 32), ALIGN_UP(omx_videosplitter_Port->stDmaOutBufCfg.u16Height, 32), omx_videosplitter_Port->stDmaOutBufCfg.eColor);
        DEBUG(VSPL_MESSAGES | DEB_LEV_ERR, "<%s SPL>[%ld] eColorFormat<0x%x> nFrameWidth<%d> nFrameHeight<%d> nBufferSize<%ld>\r\n", COMP_SHORT_NAME(omx_videosplitter_Private), nPortIndex,
            omx_videosplitter_Port->stDmaOutBufCfg.eColor, omx_videosplitter_Port->stDmaOutBufCfg.u16Width, omx_videosplitter_Port->stDmaOutBufCfg.u16Height, omx_videosplitter_Port->sPortParam.nBufferSize);

        if (omx_videosplitter_Private->pProcfsDevData)
        {
            pAttr = &omx_videosplitter_Private->pProcfsDevData->sSubDevPorts[nPortIndex];
            pAttr->nBufferSize = pPortDef->nBufferSize;
            pAttr->nBufferCount = pPortDef->nBufferCountActual;
            pAttr->nFrameWidth = omx_videosplitter_Port->stDmaOutBufCfg.u16Width;
            pAttr->nFrameHeight = omx_videosplitter_Port->stDmaOutBufCfg.u16Height;
            pAttr->nFrameColor = omx_videosplitter_Port->stDmaOutBufCfg.eColor;
        }
        break;

    case OMX_IndexParamStandardComponentRole:
        pComponentRole = ComponentParameterStructure;
        if (omx_videosplitter_Private->state > OMX_StateLoaded)
        {
            DEBUG(VSPL_MESSAGES | DEB_LEV_ERR, "In %s Incorrect State=%x lineno=%d\n", __func__, omx_videosplitter_Private->state, __LINE__);
            return OMX_ErrorIncorrectStateOperation;
        }
        if (checkHeader(ComponentParameterStructure, sizeof(OMX_PARAM_COMPONENTROLETYPE)) != OMX_ErrorNone)
            break;
        if (omx_videosplitter_Private->sPortTypesParam[OMX_PortDomainVideo].nPorts)
        {
            if (strcmp((char *)pComponentRole->cRole, VSPL_VIDEO_ROLE))
                return OMX_ErrorBadParameter;
        }
        else if (VSPL_IS_IMAGE(omx_videosplitter_Private))
        {
            if (strcmp((char *)pComponentRole->cRole, VSPL_IMAGE_ROLE))
                return OMX_ErrorBadParameter;
        }
        break;

    default:
        return omx_base_component_SetParameter(hComponent, nParamIndex, ComponentParameterStructure);
    }
    return OMX_ErrorNone;
}

OMX_ERRORTYPE omx_videosplitter_component_GetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure)
{
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_videosplitter_PrivateType *omx_videosplitter_Private = openmaxStandComp->pComponentPrivate;
    OMX_PARAM_COMPONENTROLETYPE *pComponentRole;
    OMX_PORT_PARAM_TYPE *pParamType;

    if (ComponentParameterStructure == NULL)
        return OMX_ErrorBadParameter;

    DEBUG(DEB_LEV_SIMPLE_SEQ, "   Getting parameter %x\n", nParamIndex);

    switch ((int)nParamIndex)
    {
    case OMX_IndexParamVideoInit:
        if (checkHeader(ComponentParameterStructure, sizeof(OMX_PORT_PARAM_TYPE)) != OMX_ErrorNone)
            break;
        pParamType = ComponentParameterStructure;
        memcpy(pParamType, &omx_videosplitter_Private->sPortTypesParam[OMX_PortDomainVideo], sizeof(OMX_PORT_PARAM_TYPE));
        DEBUG(VSPL_MESSAGES | DEB_LEV_ERR, "<%s SPL> nPorts<%ld> nStartPortNumber<%ld>\r\n", COMP_SHORT_NAME(omx_videosplitter_Private), pParamType->nPorts, pParamType->nStartPortNumber);
        break;

    case OMX_IndexParamImageInit:
        if (checkHeader(ComponentParameterStructure, sizeof(OMX_PORT_PARAM_TYPE)) != OMX_ErrorNone)
            break;
        pParamType = ComponentParameterStructure;
        memcpy(pParamType, &omx_videosplitter_Private->sPortTypesParam[OMX_PortDomainImage], sizeof(OMX_PORT_PARAM_TYPE));
        DEBUG(VSPL_MESSAGES | DEB_LEV_ERR, "<%s SPL> nPorts<%ld> nStartPortNumber<%ld>\r\n", COMP_SHORT_NAME(omx_videosplitter_Private), pParamType->nPorts, pParamType->nStartPortNumber);
        break;

    case OMX_IndexParamStandardComponentRole:
        if (checkHeader(ComponentParameterStructure, sizeof(OMX_PARAM_COMPONENTROLETYPE)) != OMX_ErrorNone)
            break;
        pComponentRole = ComponentParameterStructure;
        if (omx_videosplitter_Private->sPortTypesParam[OMX_PortDomainVideo].nPorts)
            strcpy((char *)pComponentRole->cRole, VSPL_VIDEO_ROLE);
        else if (VSPL_IS_IMAGE(omx_videosplitter_Private))
            strcpy((char *)pComponentRole->cRole, VSPL_IMAGE_ROLE);
        break;

    default:
        return omx_base_component_GetParameter(hComponent, nParamIndex, ComponentParameterStructure);
    }
    return OMX_ErrorNone;
}

OMX_ERRORTYPE omx_videosplitter_component_SetConfig(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nIndex, OMX_PTR pComponentConfigStructure)
{
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_videosplitter_PrivateType *omx_videosplitter_Private = openmaxStandComp->pComponentPrivate;
    omx_videosplitter_PortType *omx_videosplitter_Port;
    OMX_CONFIG_PRECISEFRAMERATETYPE *pstPreciseFrameRate;
    OMX_CONFIG_VSPL_REUSE_SRC_BUF *pReuseConfig;
    OMX_CONFIG_VSPL_PORTCAP *pPortCap;
    OMX_CONFIG_BOOLEANTYPE *pstbool;
    OMX_FRAMESIZETYPE *pstFrameSize;
    OMX_CONFIG_RECTTYPE *pstRect;
    OMX_CONFIG_GOP *hGopConfig;
    OMX_BUFFERHEADERTYPE *pBuffer;
    OMX_ERRORTYPE err = OMX_ErrorNone;
    OMX_U32 nPortIndex;

    DEBUG(VSPL_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for component %s(%p) with Config %x\n", __func__, omx_videosplitter_Private->name, openmaxStandComp, nIndex);

    switch ((int)nIndex)
    {
    case OMX_IndexConfigSnapshotToggle:
        err = checkHeader(pComponentConfigStructure, sizeof(OMX_CONFIG_BOOLEANTYPE));
        if (err != OMX_ErrorNone)
        {
            DEBUG(VSPL_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR> Config Check Error(0x%x)\n", err);
            break;
        }
        nPortIndex = ((OMX_CONFIG_BOOLEANTYPE *)pComponentConfigStructure)->bEnabled;
        omx_videosplitter_Port = (omx_videosplitter_PortType *)omx_videosplitter_Private->ports[nPortIndex];
        if (omx_videosplitter_Port->nProperty & VSPL_PORT_SNAPSHOT)
        {
            tsem_down(omx_videosplitter_Port->pProcessedBufferSem);
            pBuffer = dequeue(omx_videosplitter_Port->pProcessedBufferQueue);
            queue(omx_videosplitter_Port->pBufferQueue, pBuffer);
            tsem_up(omx_videosplitter_Port->pBufferSem);
            tsem_up(omx_videosplitter_Private->bMgmtSem);
        }
        break;

    case OMX_IndexConfigCommonOutputSize:
        err = checkHeader(pComponentConfigStructure, sizeof(OMX_FRAMESIZETYPE));
        if (err != OMX_ErrorNone)
            break;
        pstFrameSize = pComponentConfigStructure;
        nPortIndex = pstFrameSize->nPortIndex;
        if (nPortIndex < 1 || nPortIndex > 4)
            return OMX_ErrorBadPortIndex;
        MultiInstance_TryLock(omx_videosplitter_Private->SCLDMA3fd, &omx_videosplitter_Private->sPrivateLockConfig);
        omx_videosplitter_Port = (omx_videosplitter_PortType *)omx_videosplitter_Private->ports[nPortIndex];
        omx_videosplitter_Port->stDmaOutBufCfg.u16Width = pstFrameSize->nWidth;
        omx_videosplitter_Port->stDmaOutBufCfg.u16Height = pstFrameSize->nHeight;
        MultiInstance_UnLock(omx_videosplitter_Private->SCLDMA3fd, &omx_videosplitter_Private->sPrivateLockConfig);
        break;

    case OMX_IndexConfigCommonInputCrop:
        err = checkHeader(pComponentConfigStructure, sizeof(OMX_CONFIG_RECTTYPE));
        if (err != OMX_ErrorNone)
            break;
        pstRect = pComponentConfigStructure;
        nPortIndex = pstRect->nPortIndex;
        if (nPortIndex != 0)
            return OMX_ErrorBadPortIndex;
        MultiInstance_TryLock(omx_videosplitter_Private->SCLDMA3fd, &omx_videosplitter_Private->sPrivateLockConfig);
        omx_videosplitter_Port = (omx_videosplitter_PortType *)omx_videosplitter_Private->ports[nPortIndex];
        omx_videosplitter_Port->stDmaOutBufCfg.u16Width = pstRect->nWidth;
        omx_videosplitter_Port->stDmaOutBufCfg.u16Height = pstRect->nHeight;
        MultiInstance_UnLock(omx_videosplitter_Private->SCLDMA3fd, &omx_videosplitter_Private->sPrivateLockConfig);
        break;

    case OMX_IndexConfigPreciseFramerate:
        err = checkHeader(pComponentConfigStructure, sizeof(OMX_CONFIG_PRECISEFRAMERATETYPE));
        if (err != OMX_ErrorNone)
        {
            DEBUG(DEB_LEV_ERR, "In %s Config Check Error<0x%x>\n", __func__, err);
            break;
        }
        pstPreciseFrameRate = pComponentConfigStructure;
        nPortIndex = pstPreciseFrameRate->nPortIndex;
        omx_videosplitter_Port = (omx_videosplitter_PortType *)omx_videosplitter_Private->ports[nPortIndex];
        omx_videosplitter_Port->stTargetFramerate.nFmrateNum = pstPreciseFrameRate->nFmrateNum;
        omx_videosplitter_Port->stTargetFramerate.nFmrateDen = pstPreciseFrameRate->nFmrateDen;
        if (omx_videosplitter_Port->pstFrameRateCountCtx)
        {
            SetControlFramerate(omx_videosplitter_Port->pstFrameRateCountCtx, &omx_videosplitter_Port->stTargetFramerate);
            DEBUG(DEB_LEV_ERR, "<%s SPL>[%ld] nFmrateNum<%ld> nFmrateDen<%ld>\n", COMP_SHORT_NAME(omx_videosplitter_Private), nPortIndex,
                omx_videosplitter_Port->stTargetFramerate.nFmrateNum, omx_videosplitter_Port->stTargetFramerate.nFmrateDen);
        }
        break;

    case OMX_IndexConfigCapturing:
        pstbool = pComponentConfigStructure;
        stCameraCtrl.bCapturing = pstbool->bEnabled;
        stCameraCtrl.bInfoBufAvailable = OMX_FALSE;
        break;

    case OMX_IndexConfigVSPLReuseType:
        pstbool = pComponentConfigStructure;
        omx_videosplitter_Private->bReuseEnabled = pstbool->bEnabled;
        DEBUG(VSPL_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: Set ReuseEnabled = %d\n", __func__, __LINE__, omx_videosplitter_Private->bReuseEnabled);
        break;

    case OMX_IndexConfigVSPLReuseSrcBuf:
        pReuseConfig = pComponentConfigStructure;
        return SetReusePort(openmaxStandComp, pReuseConfig->nReusePortIndex, OMX_TRUE);

    case OMX_IndexConfigVSPLCapability:
        pPortCap = pComponentConfigStructure;
        if (!IsPortIndexValid(pPortCap->nPortIndex))
            return OMX_ErrorBadPortIndex;
        omx_videosplitter_Private->ePortCapability[pPortCap->nPortIndex] = pPortCap->ePortCap;
        DEBUG(DEB_LEV_ERR, "<VSPL>(line %d) nPort<%ld> ePortCap<0x%x> \r\n", __LINE__, pPortCap->nPortIndex, pPortCap->ePortCap);
        break;

    case OMX_IndexConfigGopInit:
        hGopConfig = pComponentConfigStructure;
        if (!IsPortIndexValid(hGopConfig->nPortIndex) || hGopConfig->nPortIndex == 0)
        {
            DEBUG(VSPL_MESSAGES | DEB_LEV_ERR, "<%s SPL>[%ld] (%d) Don't support GOP\n", COMP_SHORT_NAME(omx_videosplitter_Private), hGopConfig->nPortIndex, nIndex);
            return OMX_ErrorBadPortIndex;
        }
        omx_videosplitter_Port = (omx_videosplitter_PortType *)omx_videosplitter_Private->ports[0];
        err = OMX_GOP_Init(&GopInfo, VSPL_FB_DEVICE, MAX_NUM_OF_FB, ALIGN_UP(omx_videosplitter_Port->stDmaOutBufCfg.u16Width, 32), ALIGN_UP(omx_videosplitter_Port->stDmaOutBufCfg.u16Height, 32));
        if (err == OMX_ErrorNone)
            OMX_GOP_SetConfig(&GopInfo, hGopConfig);
        break;

    case OMX_IndexConfigGopDeinit:
    case OMX_IndexConfigGopFrameBuffer:
    case OMX_IndexConfigGopAlpha:
    case OMX_IndexConfigGopColorKeyIndex:
    case OMX_IndexConfigGopPalette:
    case OMX_IndexConfigGopEnableInvColor:
    case OMX_IndexConfigGopInvColorThreshold:
    case OMX_IndexConfigGopSCLConfig:
        hGopConfig = pComponentConfigStructure;
        if (!IsPortIndexValid(hGopConfig->nPortIndex) || hGopConfig->nPortIndex == 0)
        {
            DEBUG(VSPL_MESSAGES | DEB_LEV_ERR, "<%s SPL>[%ld] (%d) Don't support GOP\n", COMP_SHORT_NAME(omx_videosplitter_Private), hGopConfig->nPortIndex, nIndex);
            return OMX_ErrorBadPortIndex;
        }
        if (nIndex == OMX_IndexConfigGopDeinit)
            return OMX_GOP_Deinit(&GopInfo);
        if (GopInfo.bInitGOP != OMX_TRUE || GopInfo.bEnableGOP != OMX_TRUE)
            return OMX_ErrorUndefined;

        switch ((int)nIndex)
        {
        case OMX_IndexConfigGopFrameBuffer:
            err = OMX_GOP_SetFBforPort(&GopInfo, hGopConfig->hFrameBufferInfo, GopSocketIndex(omx_videosplitter_Private, hGopConfig->nPortIndex));
            break;
        case OMX_IndexConfigGopAlpha:
            err = OMX_GOP_SetAlpha(&GopInfo, hGopConfig->hAlphaConfig);
            OMX_GOP_GetAlpha(&GopInfo, &GopInfo.AlphaConfig);
            break;
        case OMX_IndexConfigGopPalette:
            err = OMX_GOP_SetPaletteEntry(&GopInfo, hGopConfig->hPaletteEntry);
            break;
        case OMX_IndexConfigGopSCLConfig:
            GopInfo.SCLConfig.bCropEn = hGopConfig->hSCLConfig->bCropEn;
            GopInfo.SCLConfig.u32CropXstart = hGopConfig->hSCLConfig->u32CropXstart;
            GopInfo.SCLConfig.u32CropXend = hGopConfig->hSCLConfig->u32CropXend;
            GopInfo.SCLConfig.u32CropYstart = hGopConfig->hSCLConfig->u32CropYstart;
            GopInfo.SCLConfig.u32CropYend = hGopConfig->hSCLConfig->u32CropYend;
            err = OMX_GOP_SetSCLConfig(&GopInfo, &GopInfo.SCLConfig);
            break;
        case OMX_IndexConfigGopEnableInvColor:
            err = OMX_GOP_SetEnableInvColor(&GopInfo, hGopConfig->bEnableInvColor);
            break;
        case OMX_IndexConfigGopInvColorThreshold:
            err = OMX_GOP_SetInvColorLevel(&GopInfo, hGopConfig->InvColorThreshold);
            break;
        default:
            err = OMX_ErrorUnsupportedIndex;
            break;
        }
        break;

    default:
        return omx_base_component_SetConfig(hComponent, nIndex, pComponentConfigStructure);
    }
    return err;
}

OMX_ERRORTYPE omx_videosplitter_component_GetConfig(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nIndex, OMX_PTR pComponentConfigStructure)
{
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_videosplitter_PrivateType *omx_videosplitter_Private = openmaxStandComp->pComponentPrivate;
    omx_videosplitter_PortType *omx_videosplitter_Port;
    OMX_CONFIG_VSPL_REUSE_SRC_BUF *pReuseConfig;
    OMX_CONFIG_VSPL_PORTCAP *pPortCap;
    OMX_CONFIG_BOOLEANTYPE *pstbool;
    OMX_FRAMESIZETYPE *pstFrameSize;
    OMX_CONFIG_RECTTYPE *pstRect;
    OMX_CONFIG_GOP *hGopConfig;
    OMX_ERRORTYPE err = OMX_ErrorNone;
    OMX_U32 nPortIndex;

    DEBUG(VSPL_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for component %s(%p) with Config %x\n", __func__, omx_videosplitter_Private->name, openmaxStandComp, nIndex);

    switch ((int)nIndex)
    {
    case OMX_IndexConfigCommonInputCrop:
        err = checkHeader(pComponentConfigStructure, sizeof(OMX_CONFIG_RECTTYPE));
        if (err != OMX_ErrorNone)
            break;
        pstRect = pComponentConfigStructure;
        nPortIndex = pstRect->nPortIndex;
        MultiInstance_TryLock(omx_videosplitter_Private->SCLDMA3fd, &omx_videosplitter_Private->sPrivateLockConfig);
        omx_videosplitter_Port = (omx_videosplitter_PortType *)omx_videosplitter_Private->ports[nPortIndex];
        pstRect->nLeft = 0;
        pstRect->nTop = 0;
        pstRect->nWidth = omx_videosplitter_Port->stDmaOutBufCfg.u16Width;
        pstRect->nHeight = omx_videosplitter_Port->stDmaOutBufCfg.u16Height;
        MultiInstance_UnLock(omx_videosplitter_Private->SCLDMA3fd, &omx_videosplitter_Private->sPrivateLockConfig);
        DEBUG(VSPL_MESSAGES | DEB_LEV_ERR, "<%s SPL>[%ld] InputCrop Width<%ld> Height<%ld>\r\n", COMP_SHORT_NAME(omx_videosplitter_Private), nPortIndex, pstRect->nWidth, pstRect->nHeight);
        break;

    case OMX_IndexConfigCommonOutputSize:
        err = checkHeader(pComponentConfigStructure, sizeof(OMX_FRAMESIZETYPE));
        if (err != OMX_ErrorNone)
            break;
        pstFrameSize = pComponentConfigStructure;
        nPortIndex = pstFrameSize->nPortIndex;
        if (nPortIndex < 1 || nPortIndex > 4)
            return OMX_ErrorBadPortIndex;
        omx_videosplitter_Port = (omx_videosplitter_PortType *)omx_videosplitter_Private->ports[nPortIndex];
        pstFrameSize->nWidth = omx_videosplitter_Port->stDmaOutBufCfg.u16Width;
        pstFrameSize->nHeight = omx_videosplitter_Port->stDmaOutBufCfg.u16Height;
        break;

    case OMX_IndexConfigCapturing:
        pstbool = pComponentConfigStructure;
        pstbool->bEnabled = stCameraCtrl.bCapturing;
        break;

    case OMX_IndexConfigVSPLReuseType:
        pstbool = pComponentConfigStructure;
        pstbool->bEnabled = omx_videosplitter_Private->bReuseEnabled;
        DEBUG(VSPL_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: Get ReuseEnabled = %d\n", __func__, __LINE__, omx_videosplitter_Private->bReuseEnabled);
        break;

    case OMX_IndexConfigVSPLReuseSrcBuf:
        pReuseConfig = pComponentConfigStructure;
        pReuseConfig->nReusePortIndex = omx_videosplitter_Private->nReusePortIndex;
        DEBUG(VSPL_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: Get ReusePortIndex = %lu\n", __func__, __LINE__, omx_videosplitter_Private->nReusePortIndex);
        break;

    case OMX_IndexConfigVSPLCapability:
        pPortCap = pComponentConfigStructure;
        if (!IsPortIndexValid(pPortCap->nPortIndex))
            return OMX_ErrorBadPortIndex;
        pPortCap->ePortCap = omx_videosplitter_Private->ePortCapability[pPortCap->nPortIndex];
        DEBUG(DEB_LEV_ERR, "<VSPL>(line %d) nPort<%ld> ePortCap<0x%x> \r\n", __LINE__, pPortCap->nPortIndex, pPortCap->ePortCap);
        break;

    case OMX_IndexConfigGopInit:
    case OMX_IndexConfigGopVScreenInfo:
    case OMX_IndexConfigGopFrameBuffer:
    case OMX_IndexConfigGopAlpha:
    case OMX_IndexConfigGopColorKeyIndex:
    case OMX_IndexConfigGopPalette:
    case OMX_IndexConfigGopEnableInvColor:
        hGopConfig = pComponentConfigStructure;
        if (!IsPortIndexValid(hGopConfig->nPortIndex) || hGopConfig->nPortIndex == 0)
        {
            DEBUG(VSPL_MESSAGES | DEB_LEV_ERR, "<%s SPL>[%ld] (%d) Don't support GOP\n", COMP_SHORT_NAME(omx_videosplitter_Private), hGopConfig->nPortIndex, nIndex);
            return OMX_ErrorBadPortIndex;
        }
        if (nIndex == OMX_IndexConfigGopInit)
        {
            hGopConfig->bInitGOP = GopInfo.bInitGOP;
            break;
        }
        DEBUG(VSPL_MESSAGES | DEB_LEV_SIMPLE_SEQ, "<%s SPL>[%ld] (%d) hGopInfo<%p> bInitGOP<0x%x> bEnableGOP<0x%x>\n", COMP_SHORT_NAME(omx_videosplitter_Private), hGopConfig->nPortIndex, nIndex,
            &GopInfo, GopInfo.bInitGOP, GopInfo.bEnableGOP);
        if (GopInfo.bInitGOP != OMX_TRUE || GopInfo.bEnableGOP != OMX_TRUE)
            return OMX_ErrorUndefined;

        switch ((int)nIndex)
        {
        case OMX_IndexConfigGopVScreenInfo:
            err = OMX_GOP_GetVScreenInfo(&GopInfo, hGopConfig->hVScreenInfo);
            if (err != OMX_ErrorNone)
                break;
            omx_videosplitter_Port = (omx_videosplitter_PortType *)omx_videosplitter_Private->ports[hGopConfig->nPortIndex];
            hGopConfig->hVScreenInfo->xres = omx_videosplitter_Port->stDmaOutBufCfg.u16Width < GopInfo.VScreenInfo.xres ? omx_videosplitter_Port->stDmaOutBufCfg.u16Width : GopInfo.VScreenInfo.xres;
            hGopConfig->hVScreenInfo->yres = omx_videosplitter_Port->stDmaOutBufCfg.u16Height < GopInfo.VScreenInfo.yres ? omx_videosplitter_Port->stDmaOutBufCfg.u16Height : GopInfo.VScreenInfo.yres;
            hGopConfig->nFrameBufferPitch = GopInfo.VScreenInfo.xres;
            DEBUG(VSPL_MESSAGES | DEB_LEV_PARAMS, "<%s SPL>[%ld] VScreenInfo (%d x %d @ %ld)\r\n", COMP_SHORT_NAME(omx_videosplitter_Private), hGopConfig->nPortIndex,
                hGopConfig->hVScreenInfo->xres, hGopConfig->hVScreenInfo->yres, hGopConfig->nFrameBufferPitch);
            break;
        case OMX_IndexConfigGopFrameBuffer:
            err = OMX_GOP_GetFBforPort(&GopInfo, &hGopConfig->hFrameBufferInfo, hGopConfig->nPortIndex);
            break;
        case OMX_IndexConfigGopAlpha:
            err = OMX_GOP_GetAlpha(&GopInfo, hGopConfig->hAlphaConfig);
            break;
        case OMX_IndexConfigGopColorKeyIndex:
            err = OMX_GOP_GetColorKeyIndex(&GopInfo, hGopConfig->hColorKeyIndexConfig);
            break;
        case OMX_IndexConfigGopPalette:
            err = OMX_GOP_GetPaletteEntry(&GopInfo, &hGopConfig->hPaletteEntry);
            break;
        case OMX_IndexConfigGopEnableInvColor:
            hGopConfig->bEnableInvColor = GopInfo.bEnableInvColor;
            break;
        default:
            err = OMX_ErrorUnsupportedIndex;
            break;
        }
        break;

    default:
        return omx_base_component_GetConfig(hComponent, nIndex, pComponentConfigStructure);
    }
    return err;
}


static inline void FreeCameraStat(MST_KMA *pKMA)
{
    int ite;

    for (ite = 0; ite < NUM_MST_CAMINFO; ite++)
    {
        if (pKMA->sCameraStat[ite].pData)
            free(pKMA->sCameraStat[ite].pData);
    }
}

#define DEBUG_KMA(nPortIndex, pKMA) \
    DEBUG(VSPL_MESSAGES | DEFAULT_MESSAGES, "%s LINE %d: Port %lu pKMA = %p, BufAddr = %p, PhyAddr = %p, size = %lu, offset = %lu, Cam.Motion = %p\n", __func__, __LINE__, \
        nPortIndex, pKMA, (pKMA)->pUser, (pKMA)->pPhys, (pKMA)->mem_size, (pKMA)->offset, (pKMA)->sCameraStat[MST_CAMINFO_INDEX_MOTION].pData)

static OMX_ERRORTYPE AllocatePortMemory(omx_videosplitter_PrivateType *pCompPriv, OMX_U32 nPortIndex, OMX_U32 i, OMX_U32 nBufferSize, const char *func, int line)
{
    MSYS_DMEM_INFO *pInfo = &pCompPriv->sMsysMem[nPortIndex][i];

    pCompPriv->uMemSize[nPortIndex] = nBufferSize;
    pInfo->length = nBufferSize;
    if (VSPL_IS_IMAGE(pCompPriv))
        sprintf(pInfo->name, "ISPL-I%luP%luB%lu", pCompPriv->nInstanceIndex, nPortIndex, i);
    else
        sprintf(pInfo->name, "VSPL-I%luP%luB%lu", pCompPriv->nInstanceIndex, nPortIndex, i);
    return _OMX_Alloc_DMEM(pInfo->name, pInfo->length, (void **)&pCompPriv->pMmapPtr[nPortIndex][i], (void **)&pInfo->phys, func, line);
}

OMX_ERRORTYPE videosplitter_port_AllocateBuffer(omx_base_PortType *openmaxStandPort, OMX_BUFFERHEADERTYPE **pBuffer, OMX_U32 nPortIndex, OMX_PTR pAppPrivate, OMX_U32 nSizeBytes)
{
    OMX_COMPONENTTYPE *omxComponent = openmaxStandPort->standCompContainer;
    omx_videosplitter_PrivateType *pCompPriv = omxComponent->pComponentPrivate;
    OMX_BUFFERHEADERTYPE *pHeader;
    MST_KMA *pKMA;
    OMX_U32 i;

    if (nPortIndex != openmaxStandPort->sPortParam.nPortIndex)
        return OMX_ErrorBadPortIndex;
    if (PORT_IS_TUNNELED_N_BUFFER_SUPPLIER(openmaxStandPort))
        return OMX_ErrorBadPortIndex;
    if (pCompPriv->transientState != OMX_TransStateLoadedToIdle && !openmaxStandPort->bIsTransientToEnabled)
        return OMX_ErrorIncorrectStateTransition;
    if (nSizeBytes < openmaxStandPort->sPortParam.nBufferSize)
        return OMX_ErrorIncorrectStateTransition;

    if (pCompPriv->pMmapPtr[nPortIndex][0] == NULL)
    {
        for (i = 0; i < openmaxStandPort->sPortParam.nBufferCountActual; i++)
        {
            if (AllocatePortMemory(pCompPriv, nPortIndex, i, nSizeBytes, __func__, __LINE__) != OMX_ErrorNone)
            {
                DEBUG(VSPL_MESSAGES | DEFAULT_MESSAGES, "In %s: OMX_Alloc_DMEM error \r\n", __func__);
                return OMX_ErrorInsufficientResources;
            }
        }
    }

    for (i = 0; i < openmaxStandPort->sPortParam.nBufferCountActual; i++)
    {
        if (openmaxStandPort->bBufferStateAllocated[i] != BUFFER_FREE)
            continue;

        pKMA = calloc(1, sizeof(MST_KMA));
        openmaxStandPort->pInternalBufferStorage[i] = calloc(1, sizeof(OMX_BUFFERHEADERTYPE));
        if (openmaxStandPort->pInternalBufferStorage[i] == NULL || pKMA == NULL)
        {
            if (pKMA)
                free(pKMA);
            if (openmaxStandPort->pInternalBufferStorage[i])
            {
                free(openmaxStandPort->pInternalBufferStorage[i]);
                openmaxStandPort->pInternalBufferStorage[i] = NULL;
            }
            return OMX_ErrorInsufficientResources;
        }
        pHeader = openmaxStandPort->pInternalBufferStorage[i];

        pKMA->sCameraStat[MST_CAMINFO_INDEX_MOTION].pData = calloc(1, sizeof(OMX_CAM_MOTION_STAT));
        if (pKMA->sCameraStat[MST_CAMINFO_INDEX_MOTION].pData == NULL)
        {
            free(pKMA);
            return OMX_ErrorInsufficientResources;
        }
        pKMA->sCameraStat[MST_CAMINFO_INDEX_MOTION].nLength = sizeof(OMX_CAM_MOTION_STAT);
        pKMA->sCameraStat[MST_CAMINFO_INDEX_EDGE].pData = calloc(1, sizeof(OMX_CAM_AF_STAT));
        if (pKMA->sCameraStat[MST_CAMINFO_INDEX_EDGE].pData == NULL)
        {
            free(pKMA->sCameraStat[MST_CAMINFO_INDEX_MOTION].pData);
            free(pKMA);
            return OMX_ErrorInsufficientResources;
        }
        pKMA->sCameraStat[MST_CAMINFO_INDEX_EDGE].nLength = sizeof(OMX_CAM_AF_STAT);

        setHeader(pHeader, sizeof(OMX_BUFFERHEADERTYPE));
        pHeader->pBuffer = pCompPriv->pMmapPtr[nPortIndex][i];
        pKMA->pUser = pCompPriv->pMmapPtr[nPortIndex][i];
        pKMA->pPhys = (void *)(unsigned long)pCompPriv->sMsysMem[nPortIndex][i].phys;
        pKMA->mem_size = nSizeBytes;
        pKMA->offset = openmaxStandPort->sPortParam.nBufferAddrOffset;
        DEBUG_KMA(nPortIndex, pKMA);

        pHeader->nAllocLen = nSizeBytes;
        pHeader->pPlatformPrivate = openmaxStandPort;
        pHeader->pAppPrivate = pKMA;
        *pBuffer = pHeader;
        openmaxStandPort->bBufferStateAllocated[i] = BUFFER_ALLOCATED | HEADER_ALLOCATED;
        if (openmaxStandPort->sPortParam.eDir == OMX_DirInput)
            pHeader->nInputPortIndex = openmaxStandPort->sPortParam.nPortIndex;
        else
            pHeader->nOutputPortIndex = openmaxStandPort->sPortParam.nPortIndex;

        openmaxStandPort->nNumAssignedBuffers++;
        if (openmaxStandPort->nNumAssignedBuffers == openmaxStandPort->sPortParam.nBufferCountActual)
        {
            openmaxStandPort->sPortParam.bPopulated = OMX_TRUE;
            openmaxStandPort->bIsFullOfBuffers = OMX_TRUE;
            tsem_up(openmaxStandPort->pAllocSem);
            if (nPortIndex != 0)
                _layoutPortBuffer2SCLDMA(pCompPriv, nPortIndex);
        }
        return OMX_ErrorNone;
    }
    return OMX_ErrorInsufficientResources;
}

static inline void DebugEnter(omx_videosplitter_PrivateType *pCompPriv, const char *func)
{
    if (VSPL_IS_IMAGE(pCompPriv))
        DEBUG(VSPL_MESSAGES | DEB_LEV_FUNCTION_NAME, "[+][I] %s\n", func);
    else
        DEBUG(VSPL_MESSAGES | DEB_LEV_FUNCTION_NAME, "[+][V] %s\n", func);
}

static inline void DebugLeave(omx_videosplitter_PrivateType *pCompPriv, const char *func)
{
    if (VSPL_IS_IMAGE(pCompPriv))
        DEBUG(VSPL_MESSAGES | DEB_LEV_FUNCTION_NAME, "[-][I] %s\n", func);
    else
        DEBUG(VSPL_MESSAGES | DEB_LEV_FUNCTION_NAME, "[-][V] %s\n", func);
}

OMX_ERRORTYPE videosplitter_port_FreeBuffer(omx_base_PortType *openmaxStandPort, OMX_U32 nPortIndex, OMX_BUFFERHEADERTYPE *pBuffer)
{
    OMX_COMPONENTTYPE *omxComponent = openmaxStandPort->standCompContainer;
    omx_videosplitter_PrivateType *pCompPriv = omxComponent->pComponentPrivate;
    MST_KMA *pKMA;
    OMX_U32 i;

    DebugEnter(pCompPriv, __func__);

    if (nPortIndex != openmaxStandPort->sPortParam.nPortIndex)
        return OMX_ErrorBadPortIndex;
    if (PORT_IS_TUNNELED_N_BUFFER_SUPPLIER(openmaxStandPort))
        return OMX_ErrorBadPortIndex;
    if (pCompPriv->transientState != OMX_TransStateIdleToLoaded && !openmaxStandPort->bIsTransientToDisabled)
    {
        DEBUG(VSPL_MESSAGES | DEB_LEV_ERR, "In %s: %s port %ld is enabled and not allowed to free the buffers.\n", __func__, pCompPriv->name, nPortIndex);
        pCompPriv->callbacks->EventHandler(omxComponent, pCompPriv->callbackData, OMX_EventError, OMX_ErrorPortUnpopulated, nPortIndex, NULL);
        return OMX_ErrorIncorrectStateTransition;
    }

    for (i = 0; i < openmaxStandPort->sPortParam.nBufferCountActual; i++)
    {
        if (!(openmaxStandPort->bBufferStateAllocated[i] & (BUFFER_ASSIGNED | BUFFER_ALLOCATED)))
            continue;

        openmaxStandPort->bIsFullOfBuffers = OMX_FALSE;
        if (openmaxStandPort->bBufferStateAllocated[i] & BUFFER_ALLOCATED)
        {
            pKMA = openmaxStandPort->pInternalBufferStorage[i]->pAppPrivate;
            if (pKMA)
            {
                DEBUG_KMA(nPortIndex, pKMA);
                FreeCameraStat(pKMA);
                free(pKMA);
            }
            if (openmaxStandPort->pInternalBufferStorage[i]->pBuffer)
            {
                DEBUG(VSPL_MESSAGES | DEFAULT_MESSAGES, "In %s freeing %i pBuffer=%x\n", __func__, (int)i, (int)openmaxStandPort->pInternalBufferStorage[i]->pBuffer);
                openmaxStandPort->pInternalBufferStorage[i]->pBuffer = NULL;
            }
        }
        else if (openmaxStandPort->bBufferStateAllocated[i] & BUFFER_ASSIGNED)
            free(pBuffer);
        if (openmaxStandPort->bBufferStateAllocated[i] & HEADER_ALLOCATED)
        {
            free(openmaxStandPort->pInternalBufferStorage[i]);
            openmaxStandPort->pInternalBufferStorage[i] = NULL;
        }
        openmaxStandPort->bBufferStateAllocated[i] = BUFFER_FREE;

        openmaxStandPort->nNumAssignedBuffers--;
        if (openmaxStandPort->nNumAssignedBuffers == 0)
        {
            openmaxStandPort->sPortParam.bPopulated = OMX_FALSE;
            openmaxStandPort->bIsEmptyOfBuffers = OMX_TRUE;
            tsem_up(openmaxStandPort->pAllocSem);
        }

        if (pCompPriv->pMmapPtr[nPortIndex][i])
        {
            if (OMX_Release_DMEM(pCompPriv->pMmapPtr[nPortIndex][i], pCompPriv->uMemSize[nPortIndex]) != OMX_ErrorNone)
                DEBUG(VSPL_MESSAGES | DEFAULT_MESSAGES, "In %s: OMX_Release_DMEM failed! \r\n", __func__);
            pCompPriv->sMsysMem[nPortIndex][i].length = 0;
            pCompPriv->pMmapPtr[nPortIndex][i] = NULL;
        }
        if (i == openmaxStandPort->sPortParam.nBufferCountActual - 1)
            pCompPriv->uMemSize[nPortIndex] = 0;

        DebugLeave(pCompPriv, __func__);
        return OMX_ErrorNone;
    }
    return OMX_ErrorInsufficientResources;
}

OMX_ERRORTYPE videosplitter_port_AllocateTunnelBuffer(omx_base_PortType *openmaxStandPort, OMX_U32 nPortIndex)
{
    OMX_COMPONENTTYPE *omxComponent = openmaxStandPort->standCompContainer;
    omx_videosplitter_PrivateType *pCompPriv = omxComponent->pComponentPrivate;
    OMX_PARAM_PORTDEFINITIONTYPE sPortDef;
    OMX_U32 numRetry = 0;
    OMX_ERRORTYPE eError;
    OMX_U32 nBufferSize;
    MST_KMA *pKMA;
    OMX_U32 i;

    DebugEnter(pCompPriv, __func__);

    if (nPortIndex != openmaxStandPort->sPortParam.nPortIndex)
        return OMX_ErrorBadPortIndex;
    if (!PORT_IS_TUNNELED_N_BUFFER_SUPPLIER(openmaxStandPort))
        return OMX_ErrorBadPortIndex;
    if (pCompPriv->transientState != OMX_TransStateLoadedToIdle && !openmaxStandPort->bIsTransientToEnabled)
        return OMX_ErrorIncorrectStateTransition;

    setHeader(&sPortDef, sizeof(OMX_PARAM_PORTDEFINITIONTYPE));
    sPortDef.nPortIndex = openmaxStandPort->nTunneledPort;
    eError = OMX_GetParameter(openmaxStandPort->hTunneledComponent, OMX_IndexParamPortDefinition, &sPortDef);
    if (eError != OMX_ErrorNone)
        return OMX_ErrorPortsNotCompatible;
    if (sPortDef.format.video.nFrameWidth != openmaxStandPort->sPortParam.format.video.nFrameWidth ||
        sPortDef.format.video.nFrameHeight != openmaxStandPort->sPortParam.format.video.nFrameHeight)
        return OMX_ErrorPortsNotCompatible;

    nBufferSize = sPortDef.nBufferSize > openmaxStandPort->sPortParam.nBufferSize ? sPortDef.nBufferSize : openmaxStandPort->sPortParam.nBufferSize;
    if (openmaxStandPort->sPortParam.nBufferCountActual < sPortDef.nBufferCountActual)
        openmaxStandPort->sPortParam.nBufferCountActual = sPortDef.nBufferCountActual;
    else if (openmaxStandPort->sPortParam.nBufferCountActual > sPortDef.nBufferCountActual)
    {
        sPortDef.nBufferCountActual = openmaxStandPort->sPortParam.nBufferCountActual;
        eError = OMX_SetParameter(openmaxStandPort->hTunneledComponent, OMX_IndexParamPortDefinition, &sPortDef);
        if (eError != OMX_ErrorNone)
            return OMX_ErrorPortsNotCompatible;
    }

    if (openmaxStandPort->sPortParam.nBufferCountActual == 0)
    {
        openmaxStandPort->sPortParam.bPopulated = OMX_TRUE;
        openmaxStandPort->bIsFullOfBuffers = OMX_TRUE;
        return OMX_ErrorNone;
    }

    if (nPortIndex != 0 && pCompPriv->bReuseEnabled == OMX_TRUE && pCompPriv->nReusePortIndex == OMX_VSPL_NULLPORT_INDEX)
        SetReusePort(omxComponent, nPortIndex, OMX_FALSE);

    if (nPortIndex != pCompPriv->nReusePortIndex)
    {
        for (i = 0; i < openmaxStandPort->sPortParam.nBufferCountActual; i++)
        {
            if (AllocatePortMemory(pCompPriv, nPortIndex, i, nBufferSize, __func__, __LINE__) != OMX_ErrorNone)
            {
                DEBUG(VSPL_MESSAGES | DEFAULT_MESSAGES, "In %s: OMX_Alloc_DMEM error \r\n", __func__);
                return OMX_ErrorInsufficientResources;
            }
        }
    }

    for (i = 0; i < openmaxStandPort->sPortParam.nBufferCountActual; i++)
    {
        if (openmaxStandPort->bBufferStateAllocated[i] != BUFFER_FREE)
            continue;

        pKMA = calloc(1, sizeof(MST_KMA));
        if (pKMA == NULL)
            return OMX_ErrorInsufficientResources;
        pKMA->sCameraStat[MST_CAMINFO_INDEX_MOTION].pData = calloc(1, sizeof(OMX_CAM_MOTION_STAT));
        if (pKMA->sCameraStat[MST_CAMINFO_INDEX_MOTION].pData == NULL)
        {
            free(pKMA);
            return OMX_ErrorInsufficientResources;
        }
        pKMA->sCameraStat[MST_CAMINFO_INDEX_MOTION].nLength = sizeof(OMX_CAM_MOTION_STAT);
        pKMA->sCameraStat[MST_CAMINFO_INDEX_EDGE].pData = calloc(1, sizeof(OMX_CAM_AF_STAT));
        if (pKMA->sCameraStat[MST_CAMINFO_INDEX_EDGE].pData == NULL)
        {
            free(pKMA->sCameraStat[MST_CAMINFO_INDEX_MOTION].pData);
            free(pKMA);
            return OMX_ErrorInsufficientResources;
        }
        pKMA->sCameraStat[MST_CAMINFO_INDEX_EDGE].nLength = sizeof(OMX_CAM_AF_STAT);

        if (nPortIndex == pCompPriv->nReusePortIndex)
            memcpy(pKMA, pCompPriv->ports[0]->pInternalBufferStorage[i]->pAppPrivate, sizeof(MST_KMA));
        else
        {
            pKMA->pUser = pCompPriv->pMmapPtr[nPortIndex][i];
            pKMA->pPhys = (void *)(unsigned long)pCompPriv->sMsysMem[nPortIndex][i].phys;
            pKMA->mem_size = nBufferSize;
            pKMA->offset = openmaxStandPort->sPortParam.nBufferAddrOffset;
        }
        DEBUG_KMA(nPortIndex, pKMA);

        while (numRetry < TUNNEL_USE_BUFFER_RETRY)
        {
            eError = OMX_UseBuffer(openmaxStandPort->hTunneledComponent, &openmaxStandPort->pInternalBufferStorage[i], openmaxStandPort->nTunneledPort, pKMA, nBufferSize, pKMA->pUser);
            if (eError == OMX_ErrorNone)
            {
                if (openmaxStandPort->sPortParam.eDir == OMX_DirInput)
                {
                    openmaxStandPort->pInternalBufferStorage[i]->nInputPortIndex = openmaxStandPort->sPortParam.nPortIndex;
                    openmaxStandPort->pInternalBufferStorage[i]->nOutputPortIndex = openmaxStandPort->nTunneledPort;
                }
                else
                {
                    openmaxStandPort->pInternalBufferStorage[i]->nInputPortIndex = openmaxStandPort->nTunneledPort;
                    openmaxStandPort->pInternalBufferStorage[i]->nOutputPortIndex = openmaxStandPort->sPortParam.nPortIndex;
                }
                break;
            }
            if (eError == OMX_ErrorIncorrectStateTransition)
            {
                numRetry++;
                usleep(TUNNEL_USE_BUFFER_RETRY_USLEEP_TIME);
                if (numRetry < TUNNEL_USE_BUFFER_RETRY)
                    continue;
            }
            FreeCameraStat(pKMA);
            free(pKMA);
            return eError;
        }

        openmaxStandPort->bBufferStateAllocated[i] = BUFFER_ALLOCATED;
        openmaxStandPort->nNumAssignedBuffers++;
        if (openmaxStandPort->nNumAssignedBuffers == openmaxStandPort->sPortParam.nBufferCountActual)
        {
            openmaxStandPort->sPortParam.bPopulated = OMX_TRUE;
            openmaxStandPort->bIsFullOfBuffers = OMX_TRUE;
            if (nPortIndex != 0)
                _layoutPortBuffer2SCLDMA(pCompPriv, nPortIndex);
        }
        if (queue(openmaxStandPort->pBufferQueue, openmaxStandPort->pInternalBufferStorage[i]) != 0)
            return OMX_ErrorInsufficientResources;
    }

    DebugLeave(pCompPriv, __func__);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE videosplitter_port_FreeTunnelBuffer(omx_base_PortType *openmaxStandPort, OMX_U32 nPortIndex)
{
    OMX_COMPONENTTYPE *omxComponent = openmaxStandPort->standCompContainer;
    omx_videosplitter_PrivateType *pCompPriv = omxComponent->pComponentPrivate;
    OMX_U32 numRetry = 0;
    OMX_ERRORTYPE eError;
    MST_KMA *pKMA;
    OMX_U32 i;

    DebugEnter(pCompPriv, __func__);

    if (nPortIndex != openmaxStandPort->sPortParam.nPortIndex)
        return OMX_ErrorBadPortIndex;
    if (!PORT_IS_TUNNELED_N_BUFFER_SUPPLIER(openmaxStandPort))
        return OMX_ErrorBadPortIndex;
    if (pCompPriv->transientState != OMX_TransStateIdleToLoaded && !openmaxStandPort->bIsTransientToDisabled)
    {
        DEBUG(VSPL_MESSAGES | DEB_LEV_ERR, "In %s: %s port %ld is enabled and not allowed to free the buffers.\n", __func__, pCompPriv->name, nPortIndex);
        pCompPriv->callbacks->EventHandler(omxComponent, pCompPriv->callbackData, OMX_EventError, OMX_ErrorPortUnpopulated, nPortIndex, NULL);
        return OMX_ErrorIncorrectStateTransition;
    }

    if (nPortIndex == pCompPriv->nReusePortIndex)
        SetReusePort(omxComponent, OMX_VSPL_NULLPORT_INDEX, OMX_FALSE);

    for (i = 0; i < openmaxStandPort->sPortParam.nBufferCountActual; i++)
    {
        if (pCompPriv->pMmapPtr[nPortIndex][i])
        {
            if (OMX_Release_DMEM(pCompPriv->pMmapPtr[nPortIndex][i], pCompPriv->uMemSize[nPortIndex]) != OMX_ErrorNone)
                DEBUG(VSPL_MESSAGES | DEFAULT_MESSAGES, "In %s: OMX_Release_DMEM failed! \r\n", __func__);
            pCompPriv->pMmapPtr[nPortIndex][i] = NULL;
        }
        if (i == openmaxStandPort->sPortParam.nBufferCountActual - 1)
            pCompPriv->uMemSize[nPortIndex] = 0;
    }

    for (i = 0; i < openmaxStandPort->sPortParam.nBufferCountActual; i++)
    {
        if (!(openmaxStandPort->bBufferStateAllocated[i] & (BUFFER_ASSIGNED | BUFFER_ALLOCATED)))
            continue;

        openmaxStandPort->bIsFullOfBuffers = OMX_FALSE;
        if (openmaxStandPort->bBufferStateAllocated[i] & BUFFER_ALLOCATED)
        {
            if (openmaxStandPort->pInternalBufferStorage[i]->pBuffer)
                DEBUG(VSPL_MESSAGES | DEFAULT_MESSAGES, "<VSPL> FreeTunnel: Port<%lu> pBuffer<%p> \n", nPortIndex, openmaxStandPort->pInternalBufferStorage[i]->pBuffer);
            openmaxStandPort->pInternalBufferStorage[i]->pBuffer = NULL;
        }

        pKMA = openmaxStandPort->pInternalBufferStorage[i]->pAppPrivate;
        openmaxStandPort->pInternalBufferStorage[i]->pAppPrivate = NULL;
        while (numRetry < TUNNEL_USE_BUFFER_RETRY)
        {
            eError = OMX_FreeBuffer(openmaxStandPort->hTunneledComponent, openmaxStandPort->nTunneledPort, openmaxStandPort->pInternalBufferStorage[i]);
            if (eError == OMX_ErrorNone)
                break;
            if (eError != OMX_ErrorIncorrectStateTransition)
                return eError;
            numRetry++;
            usleep(TUNNEL_USE_BUFFER_RETRY_USLEEP_TIME);
        }
        openmaxStandPort->bBufferStateAllocated[i] = BUFFER_FREE;
        openmaxStandPort->nNumAssignedBuffers--;

        DEBUG_KMA(nPortIndex, pKMA);
        FreeCameraStat(pKMA);
        free(pKMA);

        if (openmaxStandPort->nNumAssignedBuffers == 0)
        {
            openmaxStandPort->sPortParam.bPopulated = OMX_FALSE;
            openmaxStandPort->bIsEmptyOfBuffers = OMX_TRUE;
        }
    }

    DebugLeave(pCompPriv, __func__);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE videosplitter_port_SendBufferFunction(omx_base_PortType *openmaxStandPort, OMX_BUFFERHEADERTYPE *pBuffer)
{
    OMX_COMPONENTTYPE *omxComponent = openmaxStandPort->standCompContainer;
    omx_videosplitter_PrivateType *pCompPriv = omxComponent->pComponentPrivate;
    omx_videosplitter_PortType *omx_videosplitter_Port = (omx_videosplitter_PortType *)openmaxStandPort;
    omx_base_PortType *pReusingInputPort = pCompPriv->ports[0];
    queue_t *pReusingInputBufferQueue = pReusingInputPort->pProcessedBufferQueue;
    tsem_t *pReusingInputBufferSem = pReusingInputPort->pProcessedBufferSem;
    OMX_BUFFERHEADERTYPE *pReusingInputBuffer;

    DEBUG(VSPL_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for port %p\n", __func__, openmaxStandPort);
    DEBUG(VSPL_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: Comp = %s(%p), Port = %ld, Flag = %ld, Dir = %d\n", __func__, __LINE__, pCompPriv->name, pCompPriv,
        openmaxStandPort->sPortParam.nPortIndex, openmaxStandPort->nTunnelFlags, openmaxStandPort->sPortParam.eDir);
    DEBUG(VSPL_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: Returned Buffer Handler = %p, Addr = %p, Flag = 0x%lx, TS = %lld, FilledLen = %lu\n", __func__, __LINE__,
        pBuffer, pBuffer->pBuffer, pBuffer->nFlags, pBuffer->nTimeStamp, pBuffer->nFilledLen);

    if (omx_videosplitter_Port->nProperty & VSPL_PORT_SNAPSHOT)
    {
        queue(openmaxStandPort->pProcessedBufferQueue, pBuffer);
        tsem_up(openmaxStandPort->pProcessedBufferSem);
        return OMX_ErrorNone;
    }

    if (pBuffer->nFlags & VSPL_BUFFERFLAG_REUSE_OUTPUT)
    {
        pBuffer->nFlags &= ~VSPL_BUFFERFLAG_REUSE_OUTPUT;
        if (PORT_IS_BEING_FLUSHED(openmaxStandPort))
        {
            DEBUG(VSPL_MESSAGES | DEFAULT_MESSAGES, "Out of %s for port %p since it is flushing\n", __func__, openmaxStandPort);
            return OMX_ErrorNone;
        }

        DEBUG(VSPL_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: Dequeue ReusingInputBuffer Queue, semval= %d, nelem = %d\n", __func__, __LINE__, pReusingInputBufferSem->semval, getquenelem(pReusingInputBufferQueue));
        if (getquenelem(pReusingInputBufferQueue) == 0)
            DEBUG(VSPL_MESSAGES | DEB_LEV_FULL_SEQ, "%s LINE %d: Waiting ReusingInputBuffer Queue since it is empty.\n", __func__, __LINE__);
        tsem_down(pReusingInputBufferSem);
        pReusingInputBuffer = dequeue(pReusingInputBufferQueue);
        if (pReusingInputBuffer == NULL)
        {
            DEBUG(VSPL_MESSAGES | DEB_LEV_ERR, "%s LINE %d: Dequeue ReusingInputBuffer Queue failed, semval = %d, nelem = %d\n", __func__, __LINE__, pReusingInputBufferSem->semval, getquenelem(pReusingInputBufferQueue));
            return OMX_ErrorInsufficientResources;
        }
        if (pReusingInputBuffer->pBuffer != pBuffer->pBuffer)
            DEBUG(VSPL_MESSAGES | DEB_LEV_FULL_SEQ, "%s LINE %d: Returned output buffer %p doesn't sync with reusing input buffer %p\n", __func__, __LINE__, pBuffer->pBuffer, pReusingInputBuffer->pBuffer);
        DEBUG(VSPL_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: Return ReusingInputBuffer Handler = %p, Addr = %p, Flag = 0x%lx, TS = %lld, FilledLen = %lu\n", __func__, __LINE__,
            pReusingInputBuffer, pReusingInputBuffer->pBuffer, pReusingInputBuffer->nFlags, pReusingInputBuffer->nTimeStamp, pReusingInputBuffer->nFilledLen);
        pReusingInputPort->ReturnBufferFunction(pReusingInputPort, pReusingInputBuffer);
    }

    DEBUG(VSPL_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s for port %p\n", __func__, openmaxStandPort);
    return base_port_SendBufferFunction(openmaxStandPort, pBuffer);
}

EN_IOCTL_SCLDMA_COLOR_TYPE ConvertOMXColorFmt2SCLDMA(OMX_COLOR_FORMATTYPE eOmxColorFormat)
{
    switch ((int)eOmxColorFormat)
    {
    case OMX_COLOR_FormatYCbYCr:
    case OMX_COLOR_FormatMstarSensor16bitYC:
        return E_IOCTL_SCLDMA_COLOR_YUV422;
    case OMX_COLOR_FormatYUV420SemiPlanar:
        return E_IOCTL_SCLDMA_COLOR_YUV420;
    default:
        return E_IOCTL_SCLDMA_COLOR_NUM;
    }
}

OMX_U32 CalculateBufferSize(OMX_U32 nWidth, OMX_U32 nHeight, OMX_COLOR_FORMATTYPE eOmxColorFormat)
{
    switch ((int)eOmxColorFormat)
    {
    case OMX_COLOR_FormatYCbYCr:
        return nWidth * nHeight * 2;
    case OMX_COLOR_FormatYUV420SemiPlanar:
        return nWidth * nHeight * 3 / 2;
    default:
        return 0;
    }
}

OMX_BOOL IsPortIndexValid(OMX_U32 nPortIndex)
{
    return nPortIndex < VSPL_PORT_NUM;
}

OMX_BOOL IsGroupPortBufferReady(omx_videosplitter_PrivateType *pCompPriv, omx_base_PortType **pPorts, OMX_BUFFERHEADERTYPE **pBuffer, OMX_BOOL *pIsBufferNeeded)
{
    OMX_U32 nReusePortIndex = pCompPriv->nReusePortIndex;
    OMX_U32 i;

    for (i = 1; i < VSPL_PORT_NUM; i++)
    {
        if (!PORT_IS_ENABLED(pPorts[i]) || !(pCompPriv->ePortCapability[i] & OMX_VSPL_PORTCAP_BIND2GROUP))
            continue;
        if (pIsBufferNeeded[i] == OMX_TRUE)
            return OMX_FALSE;
        if (i == nReusePortIndex && pBuffer[i]->pBuffer != pBuffer[0]->pBuffer)
        {
            DEBUG(VSPL_MESSAGES | DEFAULT_MESSAGES, "%s LINE %d: Skip all group port since reuse output buffer %p doesn't sync with input buffer %p\n", __func__, __LINE__, pBuffer[i]->pBuffer, pBuffer[0]->pBuffer);
            return OMX_FALSE;
        }
    }
    return OMX_TRUE;
}

OMX_BOOL ShouldSleepNeeded(OMX_BOOL *pbPortSleep, OMX_U8 nPortCount)
{
    OMX_BOOL bRet = OMX_TRUE;
    OMX_U8 index;

    for (index = 0; index < nPortCount; index++)
    {
        if (pbPortSleep[index] == OMX_FALSE && index == 0)
        {
            bRet = OMX_FALSE;
            break;
        }
    }
    return bRet;
}
