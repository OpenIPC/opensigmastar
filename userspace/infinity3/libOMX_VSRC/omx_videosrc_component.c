/*
  OpenMAX video source component; the camera, its two scalers and their output DMAs behind five ports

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

#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/utsname.h>
#include <unistd.h>
#include "omxcore.h"
#include "omx_base_video_port.h"
#include "omx_base_image_port.h"
#include "omx_comp_debug_levels.h"
#include "omx_gop.h"
#include "omx_mst_private.h"
#include "omx_videosrc_camera.h"
#include "omx_videosrc_component.h"
#include "omx_videosrc_hvsp.h"
#include "procfs.h"
#include "mdrv_hvsp_io_i3.h"
#include "mdrv_msys_io.h"
#include "mdrv_scldma_io_i3.h"

#define MAX_COMPONENT_VIDEOSRC 1
#define VSRC_PORT_NUM 5
#define VSRC_HVSP_NUM 2
#define VSRC_PERFLOG_NUM 8
#define VSRC_PERFLOG_FRAMES 100
#define VSRC_BUFFER_COUNT_MAX 4

#define VSRC_CAMERA_NAME "OMX.mstar.video_src.camera"
#define VSRC_ROLE "video_src"

#define VSRC_DEFAULT_WIDTH 720
#define VSRC_DEFAULT_HEIGHT 480
#define VSRC_DEFAULT_DISP_WIDTH 800

#define VSRC_PORT_BUFFER_LOG 0x1
#define VSRC_POLL_IDLE_MS 200
#define VSRC_PORT_SCALER 0x2
#define VSRC_PORT_SLAVE 0x4
#define VSRC_PORT_COPY 0x8
#define VSRC_PORT_FPS_CONTROL 0x10
#define VSRC_PORT_HAS_NEXT 0x20
#define VSRC_PORT_SHRINK 0x40

#define VSRC_PORT_FLAG_DMA_STOP 0x1
#define VSRC_PORT_FLAG_RESIZING 0x2

#define VSRC_EXT_BLACKBAR 0x1
#define VSRC_EXT_SCALERINFO 0x2
#define VSRC_EXT_TIMEDIFF 0x4
#define VSRC_EXT_PERFLOG 0x8

#define BUFFMD_NONE 2
#define BUFFMD_SINGLE 0x78
#define BUFFMD_RING 0xab

#define ACTIVE_INDEX_MASK 0xf
#define ACTIVE_INDEX_DMA_STOP 0x20
#define ACTIVE_INDEX_FRM_FULL 0x40

#define ALIGN_UP(n, a) (((n) + (a) - 1) & ~((a) - 1))
#define VSRC_PORTS(p) ((p)->sPortTypesParam[OMX_PortDomainVideo].nPorts + (p)->sPortTypesParam[OMX_PortDomainImage].nPorts)
#define VSRC_PORT(p, i) ((omx_videosrc_PortType *)(p)->ports[i])
#define VSRC_IS_COPY_PORT(port) (((port)->nProperty & VSRC_PORT_COPY) && !((port)->nProperty & VSRC_PORT_SHRINK))
/* what stands behind the size, the version and the port number of a config structure */
#define CONFIG_DATA(p) ((void *)((OMX_U32 *)(p) + 3))

typedef struct
{
    OMX_BOOL bCapturing;
    OMX_PTR pvInfoBufStart;
    OMX_U32 nInfoBufSize;
    OMX_BOOL bInfoBufAvailable;
} CAMERA_ONESHOT_CTRL;

typedef struct
{
    OMX_U16 VerID;
    char DEV_DIP_NAME[VSRC_HVSP_NUM][32];
    OMX_U32 IOC_DIP_SET_IN_BUFFER;
    OMX_U32 IOC_DIP_SET_IN_TRIGGER;
    OMX_U32 IOC_DIP_SET_OUT_BUFFER;
    OMX_U32 IOC_DIP_SET_OUT_TRIGGER;
    char DEV_SCA_NAME[VSRC_HVSP_NUM][32];
    OMX_U32 IOC_SCA_SET_IN_CONFIG;
    OMX_U32 IOC_SCA_SET_OUT_CONFIG;
    OMX_U32 IOC_SCA_SET_SCALING_CONFIG;
    OMX_U32 IOC_SCA_SET_REQ_MEM;
    OMX_U32 IOC_SCA_SET_MISC_CONFIG;
    char DEV_SYS_NAME[32];
} DRV_IOC_CONFIG;

DRV_IOC_CONFIG kernel_3_18 = {
    0x318,
    {"/dev/mscldma1", "/dev/mscldma2"},
    0x3200, 0x3201, 0x3202, 0x3203,
    {"/dev/mhvsp1", "/dev/mhvsp2"},
    0x3100, 0x3101, 0x3102, 0x3103, 0x3104,
    "/dev/msys",
};
DRV_IOC_CONFIG *mstar_drv;
OMX_BOOL bEnableChecksum;

static OMX_U32 noViderSrcInstance;
static CAMERA_ONESHOT_CTRL stCameraCtrl;

extern const char *OMX_VSRC_version;

void omx_camera_notify_callback(void *pCallbackData, unsigned int nFilledLen);

void *omx_videosrc_component_BufferMgmtFunction(void *param);
void *omx_videosrc_poll_BufferMgmtFunction(void *param);
void omx_videosrc_component_BufferMgmtCallback(OMX_COMPONENTTYPE *openmaxStandComp, OMX_BUFFERHEADERTYPE *pOutputBuffer);
OMX_ERRORTYPE omx_videosrc_component_Destructor(OMX_COMPONENTTYPE *openmaxStandComp);
OMX_ERRORTYPE omx_videosrc_component_MessageHandler(OMX_COMPONENTTYPE *openmaxStandComp, internalRequestMessageType *message);
OMX_ERRORTYPE omx_videosrc_component_SetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure);
OMX_ERRORTYPE omx_videosrc_component_GetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure);
OMX_ERRORTYPE omx_videosrc_component_SetConfig(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nIndex, OMX_PTR pComponentConfigStructure);
OMX_ERRORTYPE omx_videosrc_component_GetConfig(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nIndex, OMX_PTR pComponentConfigStructure);
OMX_ERRORTYPE videosrc_port_SendBufferFunction(omx_base_PortType *openmaxStandPort, OMX_BUFFERHEADERTYPE *pBuffer);
OMX_ERRORTYPE videosrc_port_AllocateBuffer(omx_base_PortType *openmaxStandPort, OMX_BUFFERHEADERTYPE **pBuffer, OMX_U32 nPortIndex, OMX_PTR pAppPrivate, OMX_U32 nSizeBytes);
OMX_ERRORTYPE videosrc_port_UseBuffer(omx_base_PortType *openmaxStandPort, OMX_BUFFERHEADERTYPE **ppBufferHdr, OMX_U32 nPortIndex, OMX_PTR pAppPrivate, OMX_U32 nSizeBytes, OMX_U8 *pBuffer);
static int init_device(omx_videosrc_component_PrivateType *omx_videosrc_Private);
OMX_BOOL isPortAttemptingDisabled(omx_base_PortType *port);
OMX_BOOL isPortsBeingFlushed(omx_videosrc_component_PrivateType *openmaxComp, OMX_U32 nPortsCount);
OMX_ERRORTYPE StatQueueElementLevel(OMX_U8 *pQMax, OMX_U8 *pQMin, OMX_U32 *pQTotal, OMX_U32 *pQCount, OMX_U32 *pQTimes, OMX_U8 nQElement);
OMX_ERRORTYPE get_camera_debuginfo_data(omx_videosrc_PortType *omx_videosrc_port, CAMERA_ONESHOT_CTRL *pstCamOneshot);
OMX_ERRORTYPE omx_proc_config_privacymask(omx_videosrc_component_PrivateType *pComponent, const OMX_CONFIG_PRIVACYMASK *pstPrivacyMask);
OMX_ERRORTYPE omx_proc_config_digitalzoom(omx_videosrc_component_PrivateType *pComponent, OMX_U16 nPortIndex, const OMX_CONFIG_RECTTYPE *pstCropRect);
OMX_ERRORTYPE omx_config_outputsize(omx_videosrc_component_PrivateType *openmaxComp, OMX_U16 nPortIndex, OMX_U16 nOutputWidth, OMX_U16 nOutputHeight);
static void display_info_hvsp(OMX_U32 nPortIndex, OMX_VIDEOSRC_HVSP_SCALE_TYPE *pstHvsp);
static void display_info_dma(OMX_U32 nPortIndex, OMX_VIDEOSRC_SCLDMA_BUFF_TYPE *pstDMA);
static OMX_ERRORTYPE ConvertOmxHvspScaleToProcfsDevData(omx_videosrc_component_PrivateType *pComponent, OMX_U16 nPortIndex);
static OMX_ERRORTYPE _formatSubDeviceAndAttribute(MS_PROC_DEV hProcDev);

OMX_ERRORTYPE CheckCropCapWidth(OMX_VIDEOSRC_HVSP_SCALE_TYPE *pstCropCfg, const OMX_VIDEOSRC_HVSP_INPUT_TYPE *pstRefInput)
{
    if (pstCropCfg->u16CapWidth == 0 && pstRefInput->stCaptureWin.u16Width == 0)
        return OMX_ErrorBadParameter;

    return OMX_ErrorNone;
}

OMX_ERRORTYPE CheckCropCapHeight(OMX_VIDEOSRC_HVSP_SCALE_TYPE *pstCropCfg, const OMX_VIDEOSRC_HVSP_INPUT_TYPE *pstRefInput)
{
    if (pstCropCfg->u16CapHeight == 0 && pstRefInput->stCaptureWin.u16Height == 0)
        return OMX_ErrorBadParameter;

    return OMX_ErrorNone;
}

OMX_ERRORTYPE CheckCropDispWidth(OMX_VIDEOSRC_HVSP_SCALE_TYPE *pstCropCfg, const OMX_VIDEOSRC_HVSP_OUTPUT_TYPE *pstRefOutput)
{
    if (pstCropCfg->u16DispWidth == 0 && pstRefOutput->stDisplayWin.u16Width == 0)
        return OMX_ErrorBadParameter;

    return OMX_ErrorNone;
}

OMX_ERRORTYPE CheckCropDispHeight(OMX_VIDEOSRC_HVSP_SCALE_TYPE *pstCropCfg, const OMX_VIDEOSRC_HVSP_OUTPUT_TYPE *pstRefOutput)
{
    if (pstCropCfg->u16DispHeight == 0 && pstRefOutput->stDisplayWin.u16Height == 0)
        return OMX_ErrorBadParameter;

    return OMX_ErrorNone;
}

OMX_U16 _get_luma_bpp(OMX_COLOR_FORMATTYPE eOmxColor)
{
    switch (eOmxColor)
    {
    case OMX_COLOR_FormatYUV420SemiPlanar:
    case OMX_COLOR_FormatYCbYCr:
    case OMX_COLOR_FormatYCrYCb:
        return 1;
    default:
        DEBUG(DEB_LEV_ERR, "Ouch! invalid format, color:%u \r\n", (OMX_U16)eOmxColor);
        return 0;
    }
}

static void init_sensor_mode(OMX_PARAM_SENSORMODETYPE *target, OMX_U16 size)
{
    memset(target, 0, size);
}

static void init_capture_mode(OMX_CONFIG_CAPTUREMODETYPE *target, OMX_U16 size)
{
    memset(target, 0, size);
}

static void disableDMA(omx_videosrc_component_PrivateType *omx_videosrc_Private, OMX_U32 nPortIndex)
{
    omx_videosrc_PortType *omx_videosrc_port = (omx_videosrc_PortType *)omx_videosrc_Private->ports[nPortIndex];
    int fd;

    if (omx_videosrc_port && omx_videosrc_port->sPortParam.bEnabled == OMX_TRUE)
    {
        fd = omx_videosrc_Private->hDevDip[omx_videosrc_port->stDmaOutBufCfg.u32DeviceId];
        if (fd > 0 && omx_videosrc_port->stDmaOutBufCfg.u16BufMd == BUFFMD_RING)
            omx_set_scldma_trig(fd, OMX_FALSE, omx_videosrc_port->stDmaOutBufCfg.eMemType);
    }
}

static void set_var_frame_drop_count(omx_videosrc_component_PrivateType *openmaxComp, OMX_U32 nPortIndex, OMX_U16 nSkippedFrames)
{
    omx_videosrc_PortType *omx_videosrc_port = VSRC_PORT(openmaxComp, nPortIndex);

    pthread_mutex_lock(&omx_videosrc_port->data_mutex);
    omx_videosrc_port->nDropFrameCount = nSkippedFrames;
    pthread_mutex_unlock(&omx_videosrc_port->data_mutex);
}

static void decr_var_frame_drop_count(omx_videosrc_component_PrivateType *openmaxComp, OMX_U32 nPortIndex)
{
    omx_videosrc_PortType *omx_videosrc_port = VSRC_PORT(openmaxComp, nPortIndex);

    pthread_mutex_lock(&omx_videosrc_port->data_mutex);
    if (omx_videosrc_port->nDropFrameCount)
        omx_videosrc_port->nDropFrameCount--;
    pthread_mutex_unlock(&omx_videosrc_port->data_mutex);
}

static void videosrc_layoutBuffer2SCLDMA(omx_videosrc_component_PrivateType *openmaxComp, OMX_U32 nPortIndex)
{
    omx_videosrc_PortType *omx_videosrc_port = VSRC_PORT(openmaxComp, nPortIndex);
    OMX_VIDEOSRC_SCLDMA_BUFF_TYPE *pstDma = &omx_videosrc_port->stDmaOutBufCfg;
    PROCFS_PORT_ATTR *pstAttr;
    MST_KMA *pKMAInfo;
    OMX_U32 nBufIndex, normstart;
    OMX_U32 nWidthAligned, nheightAligned;
    OMX_U8 nBytePerPixel;

    if (openmaxComp->pProcfsDevData)
    {
        pstAttr = &openmaxComp->pProcfsDevData->sSubDevOutPort[nPortIndex];
        for (nBufIndex = 0; nBufIndex < 4; nBufIndex++)
        {
            pstAttr->nFrameBaseY[nBufIndex] = 0;
            pstAttr->nFrameBaseC[nBufIndex] = 0;
        }
        pstAttr->nBufferCount = 0;
        pstAttr->nBufferSize = 0;
        pstAttr->nFrameWidth = 0;
        pstAttr->nFrameHeight = 0;
    }

    pstDma->u16BufNum = 0;
    nBytePerPixel = _get_luma_bpp(pstDma->eColor);
    if (nBytePerPixel == 0)
    {
        DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR>[%ld] Invalid color format<0x%x>\r\n", nPortIndex, pstDma->eColor);
        return;
    }

    for (nBufIndex = 0; nBufIndex < omx_videosrc_port->sPortParam.nBufferCountActual; nBufIndex++)
    {
        pKMAInfo = omx_videosrc_port->pInternalBufferStorage[nBufIndex]->pAppPrivate;
        normstart = (OMX_U32)pKMAInfo->pPhys + pKMAInfo->offset;
        pstDma->stMemPair[nBufIndex].u32Base_Y = normstart;
        if (pstDma->eColor == OMX_COLOR_FormatYCbYCr || pstDma->eColor == OMX_COLOR_FormatYCrYCb)
            pstDma->stMemPair[nBufIndex].u32Base_C = normstart + 16;
        else
        {
            nWidthAligned = ALIGN_UP(pstDma->u16Width, 32);
            nheightAligned = ALIGN_UP(pstDma->u16Height, 32);
            pstDma->stMemPair[nBufIndex].u32Base_C = normstart + nWidthAligned * nheightAligned + (pKMAInfo->offset >> 1);
        }

        if (openmaxComp->pProcfsDevData)
        {
            pstAttr = &openmaxComp->pProcfsDevData->sSubDevOutPort[nPortIndex];
            pstAttr->nFrameBaseY[nBufIndex] = pstDma->stMemPair[nBufIndex].u32Base_Y;
            pstAttr->nFrameBaseC[nBufIndex] = pstDma->stMemPair[nBufIndex].u32Base_C;
        }
        pstDma->u16BufNum++;
        DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC>[%ld] DMA<%ld> pBuffer<%p> physical<%p> Y_BASE<0x%lx> C_BASE<0x%lx> offset<0x%lx>\r\n",
            nPortIndex, nBufIndex, omx_videosrc_port->pInternalBufferStorage[nBufIndex]->pBuffer, pKMAInfo->pPhys,
            pstDma->stMemPair[nBufIndex].u32Base_Y, pstDma->stMemPair[nBufIndex].u32Base_C, pKMAInfo->offset);
    }

    if (openmaxComp->pProcfsDevData)
    {
        pstAttr = &openmaxComp->pProcfsDevData->sSubDevOutPort[nPortIndex];
        pstAttr->nBufferSize = omx_videosrc_port->sPortParam.nBufferSize;
        pstAttr->nBufferCount = omx_videosrc_port->sPortParam.nBufferCountActual;
        pstAttr->nFrameWidth = pstDma->u16Width;
        pstAttr->nFrameHeight = pstDma->u16Height;
        pstAttr->nFrameColor = pstDma->eColor;
    }
}

OMX_ERRORTYPE videosrc_return2PortBufferQueue(omx_videosrc_component_PrivateType *openmaxComp, OMX_BUFFERHEADERTYPE *pBuffer, OMX_U32 nPortIndex)
{
    omx_videosrc_PortType *omx_videosrc_port = VSRC_PORT(openmaxComp, nPortIndex);

    queue(omx_videosrc_port->pBufferQueue, pBuffer);
    tsem_up(omx_videosrc_port->pBufferSem);
    DEBUG(VSRC_MESSAGES | DEB_LEV_PARAMS, "<VSRC>[%ld] Signalling bMgmtSem @ nFramDoneTimestamp<%llu>\n", nPortIndex, pBuffer->nTimeStamp);
    tsem_up(openmaxComp->bMgmtSem);

    return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_GOP_UpdateSCLConfig(OMX_COMPONENTTYPE *openmaxStandComp)
{
    omx_videosrc_component_PrivateType *pCompPriv = openmaxStandComp->pComponentPrivate;
    OMX_VIDEOSRC_HVSP_SCALE_TYPE *hOmxHvspScale1 = &pCompPriv->stOmxHvspScale[0];
    OMX_VIDEOSRC_HVSP_SCALE_TYPE *hOmxHvspScale2 = &pCompPriv->stOmxHvspScale[1];
    OMX_GOP_INFO *hGopInfo1 = &pCompPriv->stOmxGopInfo[0];
    OMX_GOP_INFO *hGopInfo2 = &pCompPriv->stOmxGopInfo[1];

    DEBUG(VSRC_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    if (hGopInfo1->bEnableInvColor == OMX_TRUE)
    {
        hGopInfo1->SCLConfig.bCropEn = hOmxHvspScale1->bCropEn;
        hGopInfo1->SCLConfig.bScalingEn = 1;
        hGopInfo1->SCLConfig.u32CropXstart = hOmxHvspScale1->stCropWin.u16X;
        hGopInfo1->SCLConfig.u32CropXend = hOmxHvspScale1->stCropWin.u16X + hOmxHvspScale1->stCropWin.u16Width - 1;
        hGopInfo1->SCLConfig.u32CropYstart = hOmxHvspScale1->stCropWin.u16Y;
        hGopInfo1->SCLConfig.u32CropYend = hOmxHvspScale1->stCropWin.u16Y + hOmxHvspScale1->stCropWin.u16Height - 1;
        hGopInfo1->SCLConfig.u32ScalerWidth = hOmxHvspScale1->u16DispWidth;
        hGopInfo1->SCLConfig.u32ScalerHeight = hOmxHvspScale1->u16DispHeight;
        DEBUG(VSRC_MESSAGES | DEFAULT_MESSAGES, "In %s: Update SCLConfig to SC1 GOP\n", __func__);
        OMX_GOP_SetSCLConfig(hGopInfo1, &hGopInfo1->SCLConfig);
    }

    if (hGopInfo2->bEnableInvColor == OMX_TRUE)
    {
        hGopInfo2->SCLConfig.bCropEn = hOmxHvspScale1->bCropEn;
        hGopInfo2->SCLConfig.bScalingEn = 1;
        hGopInfo2->SCLConfig.u32CropXstart = hOmxHvspScale1->stCropWin.u16X;
        hGopInfo2->SCLConfig.u32CropXend = hOmxHvspScale1->stCropWin.u16X + hOmxHvspScale1->stCropWin.u16Width - 1;
        hGopInfo2->SCLConfig.u32CropYstart = hOmxHvspScale1->stCropWin.u16X;
        hGopInfo2->SCLConfig.u32CropYend = hOmxHvspScale1->stCropWin.u16Y + hOmxHvspScale1->stCropWin.u16Height - 1;
        hGopInfo2->SCLConfig.u32ScalerWidth = hOmxHvspScale2->u16DispWidth;
        hGopInfo2->SCLConfig.u32ScalerHeight = hOmxHvspScale2->u16DispHeight;
        DEBUG(VSRC_MESSAGES | DEFAULT_MESSAGES, "In %s: Update SCLConfig to SC2 GOP\n", __func__);
        OMX_GOP_SetSCLConfig(hGopInfo2, &hGopInfo2->SCLConfig);
    }

    if (pCompPriv->ports[2]->hTunneledComponent)
    {
        FB_GOP_INVCOLOR_SCALER_CONFIG SCLConfig = { 0 };
        OMX_CONFIG_GOP GopConfig;

        SCLConfig.bCropEn = hOmxHvspScale1->bCropEn;
        SCLConfig.u32CropXstart = hOmxHvspScale1->stCropWin.u16X;
        SCLConfig.u32CropXend = hOmxHvspScale1->stCropWin.u16X + hOmxHvspScale1->stCropWin.u16Width - 1;
        SCLConfig.u32CropYstart = hOmxHvspScale1->stCropWin.u16Y;
        SCLConfig.u32CropYend = hOmxHvspScale1->stCropWin.u16Y + hOmxHvspScale1->stCropWin.u16Height - 1;

        setHeader(&GopConfig, sizeof(GopConfig));
        GopConfig.nPortIndex = 1;
        GopConfig.hSCLConfig = &SCLConfig;
        DEBUG(VSRC_MESSAGES | DEFAULT_MESSAGES, "In %s: Update SCLConfig to SC3 GOP\n", __func__);
        OMX_SetConfig(pCompPriv->ports[2]->hTunneledComponent, OMX_IndexConfigGopSCLConfig, &GopConfig);
    }

    DEBUG(VSRC_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s\n", __func__);
    return OMX_ErrorNone;
}

void *OMX_GOP_FBPatternGen(void *param)
{
    OMX_COMPONENTTYPE *openmaxStandComp = param;
    omx_videosrc_component_PrivateType *pCompPriv = openmaxStandComp->pComponentPrivate;
    struct fb_var_screeninfo VScreenInfo;
    OMX_CONFIG_GOP GopConfig;
    OMX_U8 *NowFrameBufferAddr;
    OMX_U32 FrameCount = 0;
    OMX_U32 BlockSize = 32;
    OMX_U32 MaxXres, MaxYres, XresOffset, YresOffset, PixelOffset;

    DEBUG(VSRC_MESSAGES | DEFAULT_MESSAGES, "%s: Update FB thread start working\n", __func__);

    memset(&GopConfig, 0, sizeof(GopConfig));
    setHeader(&GopConfig, sizeof(GopConfig));
    GopConfig.nPortIndex = 0;
    GopConfig.hVScreenInfo = &VScreenInfo;

    while (pCompPriv->bUpdateFBThreadStart)
    {
        usleep(1000);
        if (GopConfig.nPortIndex == 0)
            GopConfig.nPortIndex = 2;
        else
            GopConfig.nPortIndex = 0;
        if (!PORT_IS_ENABLED(pCompPriv->ports[GopConfig.nPortIndex]))
            continue;

        openmaxStandComp->GetConfig(openmaxStandComp, OMX_IndexConfigGopVScreenInfo, &GopConfig);
        MaxXres = GopConfig.hVScreenInfo->xres;
        MaxYres = GopConfig.hVScreenInfo->yres;
        DEBUG(VSRC_MESSAGES | DEB_LEV_PARAMS, "%s: GopConfig nPortIndex = %lu, WxH = %lux%lu, FrameCount = %lu\n", __func__, GopConfig.nPortIndex, MaxXres, MaxYres, FrameCount);
        FrameCount++;

        openmaxStandComp->GetConfig(openmaxStandComp, OMX_IndexConfigGopFrameBuffer, &GopConfig);
        NowFrameBufferAddr = GopConfig.hFrameBufferInfo->Addr;
        for (YresOffset = 0; YresOffset < MaxYres; YresOffset++)
        {
            for (XresOffset = 0; XresOffset < MaxXres; XresOffset++)
            {
                PixelOffset = YresOffset * MaxXres + XresOffset;
                NowFrameBufferAddr[PixelOffset] = FrameCount + YresOffset / BlockSize + XresOffset / BlockSize;
                DEBUG(VSRC_MESSAGES | DEB_LEV_PARAMS, "%s: XresOffset = %lu, YresOffset = %lu, PixelOffset = %lu, I8_index = %d\n", __func__, XresOffset, YresOffset, PixelOffset, NowFrameBufferAddr[PixelOffset]);
            }
        }
        openmaxStandComp->SetConfig(openmaxStandComp, OMX_IndexConfigGopFrameBuffer, &GopConfig);
    }

    DEBUG(VSRC_MESSAGES | DEFAULT_MESSAGES, "%s: Update FB thread is exiting\n", __func__);
    return NULL;
}

OMX_ERRORTYPE videosrc_port_Destructor(omx_base_PortType *openmaxStandPort)
{
    omx_videosrc_PortType *omx_videosrc_port = (omx_videosrc_PortType *)openmaxStandPort;
    OMX_ERRORTYPE err;

    DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s of port %p\n", __func__, openmaxStandPort);

    if (omx_videosrc_port->pDipTrigSem)
    {
        tsem_deinit(omx_videosrc_port->pDipTrigSem);
        free(omx_videosrc_port->pDipTrigSem);
        omx_videosrc_port->pDipTrigSem = NULL;
    }
    if (openmaxStandPort->sPortParam.format.video.cMIMEType)
    {
        free(openmaxStandPort->sPortParam.format.video.cMIMEType);
        openmaxStandPort->sPortParam.format.video.cMIMEType = NULL;
    }

    err = base_port_Destructor(openmaxStandPort);
    if (err != OMX_ErrorNone)
    {
        DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s base port destructor failed\n", __func__);
        return err;
    }

    DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s of port %p\n", __func__, openmaxStandPort);
    return OMX_ErrorNone;
}

/* always copies at least 64 bytes, and whole blocks of 64 */
void memcpy_neon_pld(void *dest, const void *src, size_t len)
{
    asm volatile("1:\n\t"
                 "pld [%1, #0xc0]\n\t"
                 "vldmia %1!, {d0-d7}\n\t"
                 "vstmia %0!, {d0-d7}\n\t"
                 "subs %2, %2, #0x40\n\t"
                 "bgt 1b\n\t"
                 : "+r"(dest), "+r"(src), "+r"(len)
                 :
                 : "d0", "d1", "d2", "d3", "d4", "d5", "d6", "d7", "cc", "memory");
}

OMX_ERRORTYPE videosrc_do_trigger_SCLDMA(omx_videosrc_component_PrivateType *omx_videosrc_Private, OMX_BUFFERHEADERTYPE *pBuffer)
{
    OMX_VIDEOSRC_SCLDMA_BUFF_TYPE stDMAOutCfg;
    omx_videosrc_PortType *omx_videosrc_port;
    MST_KMA *pKMAInfo;
    OMX_U32 nBufIndex;
    OMX_ERRORTYPE err;

    if (omx_videosrc_Private == NULL || pBuffer == NULL)
        return OMX_ErrorBadParameter;

    omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, pBuffer->nOutputPortIndex);
    pKMAInfo = pBuffer->pAppPrivate;
    nBufIndex = omx_get_scldma_output_buffer_index(&omx_videosrc_port->stDmaOutBufCfg, pKMAInfo);
    if (nBufIndex > omx_videosrc_port->stDmaOutBufCfg.u16BufNum)
    {
        DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR>[%ld] no match nBufIndex<0x%lx>\r\n", pBuffer->nOutputPortIndex, nBufIndex);
        return OMX_ErrorBadParameter;
    }

    memset(&stDMAOutCfg, 0, sizeof(stDMAOutCfg));
    pthread_mutex_lock(&omx_videosrc_port->data_mutex);
    memcpy(&stDMAOutCfg, &omx_videosrc_port->stDmaOutBufCfg, sizeof(stDMAOutCfg));
    stDMAOutCfg.u16BufNum = 1;
    stDMAOutCfg.stMemPair[0].u32Base_Y = omx_videosrc_port->stDmaOutBufCfg.stMemPair[nBufIndex].u32Base_Y;
    stDMAOutCfg.stMemPair[0].u32Base_C = omx_videosrc_port->stDmaOutBufCfg.stMemPair[nBufIndex].u32Base_C;
    pthread_mutex_unlock(&omx_videosrc_port->data_mutex);

    err = omx_set_scldma_output(omx_videosrc_Private->hDevDip[omx_videosrc_port->stDmaOutBufCfg.u32DeviceId], &stDMAOutCfg);
    if (err != OMX_ErrorNone)
    {
        DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR>[%ld] set SCLDMA output buffer[0x%lx]<%p> faild!(<%d x %d> Y<0x%lx> C<0x%lx>)\r\n",
            pBuffer->nOutputPortIndex, nBufIndex, pBuffer->pBuffer, stDMAOutCfg.u16Width, stDMAOutCfg.u16Height,
            stDMAOutCfg.stMemPair[0].u32Base_Y, stDMAOutCfg.stMemPair[0].u32Base_C);
        return err;
    }

    err = omx_set_scldma_trig(omx_videosrc_Private->hDevDip[omx_videosrc_port->stDmaOutBufCfg.u32DeviceId], OMX_TRUE, stDMAOutCfg.eMemType);
    if (err != OMX_ErrorNone)
    {
        DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR>[%ld] trigger SCLDMA_%ld[0x%lx] faild!\r\n",
            pBuffer->nOutputPortIndex, omx_videosrc_port->stDmaOutBufCfg.u32DeviceId, nBufIndex);
        return err;
    }

    if (omx_videosrc_port->nProperty & VSRC_PORT_BUFFER_LOG)
        DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC>[%ld] BUFFMD_SINGLE pbuffer[0x%lx]<%p> start<%p> Base_Y<0x%lx> Base_C<0x%lx>\r\n",
            pBuffer->nOutputPortIndex, nBufIndex, pBuffer->pBuffer, pKMAInfo->pPhys, stDMAOutCfg.stMemPair[0].u32Base_Y, stDMAOutCfg.stMemPair[0].u32Base_C);
    return err;
}

OMX_ERRORTYPE videosrc_do_activate_SCLDMA(omx_videosrc_component_PrivateType *omx_videosrc_Private, OMX_U32 nPortIndex)
{
    omx_videosrc_PortType *omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, nPortIndex);
    OMX_U32 nDeviceId = omx_videosrc_port->stDmaOutBufCfg.u32DeviceId;
    OMX_ERRORTYPE err;

    err = omx_set_scldma_output(omx_videosrc_Private->hDevDip[nDeviceId], &omx_videosrc_port->stDmaOutBufCfg);
    if (err != OMX_ErrorNone)
    {
        DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR>[%ld] Set SCLDMA<%ld> output buffer config faild!\r\n", nPortIndex, nDeviceId);
        return err;
    }

    err = omx_set_scldma_trig(omx_videosrc_Private->hDevDip[nPortIndex], OMX_TRUE, omx_videosrc_port->stDmaOutBufCfg.eMemType);
    if (err != OMX_ErrorNone)
        DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR>[%ld] Trigger SCLDMA<%ld>(BUFFMD_RING) faild!\r\n", nPortIndex, nDeviceId);

    return err;
}

static void videosrc_copy_line(void *dest, const void *src, OMX_U32 nCropWidth)
{
    int len, padding, residue = nCropWidth;

    if (((OMX_U32)dest & 3) == 0 && ((OMX_U32)src & 3) == 0)
    {
        padding = ALIGN_UP((OMX_U32)dest, 64) - (OMX_U32)dest;
        len = (nCropWidth - padding) & ~63;
        residue = nCropWidth - padding - len;
        memcpy(dest, src, padding);
        dest += padding;
        src += padding;
        memcpy_neon_pld(dest, src, len);
        dest += len;
        src += len;
    }
    memcpy(dest, src, residue);
}

void videosrc_port_CopyRect(OMX_COMPONENTTYPE *openmaxStandComp, OMX_BUFFERHEADERTYPE *outputbuffer, OMX_BUFFERHEADERTYPE *inputbuffer)
{
    omx_videosrc_component_PrivateType *omx_videosrc_Private = openmaxStandComp->pComponentPrivate;
    omx_videosrc_PortType *src_omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, inputbuffer->nOutputPortIndex);
    omx_videosrc_PortType *dest_omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, outputbuffer->nOutputPortIndex);
    MST_KMA *pSrcKMAInfo = inputbuffer->pAppPrivate;
    MST_KMA *pDestKMAInfo = outputbuffer->pAppPrivate;
    OMX_U32 nRawPitch, nRawHeight, nCropWidth, nCropHeight, nCropXOffset, nCropYOffset, nDestHeight;
    OMX_U32 nBufIndex, nIndex;
    void *src_y_plane, *src_uv_plane, *dest_y_plane, *dest_uv_plane;

    if (src_omx_videosrc_port->sPortParam.eDomain != dest_omx_videosrc_port->sPortParam.eDomain)
        return;

    pthread_mutex_lock(&src_omx_videosrc_port->data_mutex);
    nRawPitch = src_omx_videosrc_port->stDmaOutBufCfg.u16Width;
    nRawHeight = src_omx_videosrc_port->stDmaOutBufCfg.u16Height;
    src_y_plane = pSrcKMAInfo->pUser + pSrcKMAInfo->offset;
    src_uv_plane = pSrcKMAInfo->pUser + (pSrcKMAInfo->stDMALayoutInfo.pChroma - pSrcKMAInfo->pPhys);
    pthread_mutex_unlock(&src_omx_videosrc_port->data_mutex);

    pthread_mutex_lock(&dest_omx_videosrc_port->data_mutex);
    if (dest_omx_videosrc_port->sPortParam.bEnabled == OMX_TRUE && dest_omx_videosrc_port->bIsTransientToDisabled != OMX_TRUE)
    {
        nCropXOffset = dest_omx_videosrc_port->stDmaOutBufCfg.u16X;
        nCropYOffset = dest_omx_videosrc_port->stDmaOutBufCfg.u16Y;
        nCropWidth = dest_omx_videosrc_port->stDmaOutBufCfg.u16Width;
        nCropHeight = dest_omx_videosrc_port->stDmaOutBufCfg.u16Height;
        nDestHeight = nCropYOffset + nCropHeight;

        nBufIndex = omx_get_scldma_output_buffer_index(&dest_omx_videosrc_port->stDmaOutBufCfg, pDestKMAInfo);
        dest_y_plane = pDestKMAInfo->pUser + pDestKMAInfo->offset;
        nBufIndex = omx_get_scldma_output_buffer_index(&dest_omx_videosrc_port->stDmaOutBufCfg, pDestKMAInfo);
        dest_uv_plane = pDestKMAInfo->pUser + (dest_omx_videosrc_port->stDmaOutBufCfg.stMemPair[nBufIndex].u32Base_C - (OMX_U32)pDestKMAInfo->pPhys);

        if (nCropWidth * nCropHeight > nRawPitch * nRawHeight)
        {
            DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR>[%ld] input crop size overflow!\r\n", outputbuffer->nOutputPortIndex);
        }
        else if (nCropXOffset + nCropWidth > nRawPitch)
        {
            DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR>[%ld] input crop width overflow!\r\n", outputbuffer->nOutputPortIndex);
        }
        else if (nDestHeight > nRawHeight)
        {
            DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR>[%ld] input crop height overflow!\r\n", outputbuffer->nOutputPortIndex);
        }
        else
        {
            DEBUG(VSRC_MESSAGES | DEB_LEV_PARAMS, "VSRC[%ld] dest_y_plane<%p><%ld x %ld> src_y_plane<%p><%ld x %ld>\n",
                outputbuffer->nOutputPortIndex, dest_y_plane, nCropWidth, nCropHeight, src_y_plane, nRawPitch, nRawHeight);

            src_y_plane += nRawPitch * nCropYOffset + nCropXOffset;
            for (nIndex = nCropYOffset; nIndex < nDestHeight; nIndex++)
            {
                videosrc_copy_line(dest_y_plane, src_y_plane, nCropWidth);
                dest_y_plane += nCropWidth;
                src_y_plane += nRawPitch;
            }

            DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "VSRC[%ld] y_plane<%p> [%ld] Base_Y<0x%lx>, uv_plane<%p> [%ld] Base_C<0x%lx>\n",
                outputbuffer->nOutputPortIndex, dest_y_plane, nBufIndex, dest_omx_videosrc_port->stDmaOutBufCfg.stMemPair[nBufIndex].u32Base_Y,
                dest_uv_plane, nBufIndex, dest_omx_videosrc_port->stDmaOutBufCfg.stMemPair[nBufIndex].u32Base_C);

            src_uv_plane += nRawPitch * (nCropYOffset >> 1) + nCropXOffset;
            for (nIndex = nCropYOffset >> 1; nIndex < nDestHeight >> 1; nIndex++)
            {
                videosrc_copy_line(dest_uv_plane, src_uv_plane, nCropWidth);
                dest_uv_plane += nCropWidth;
                src_uv_plane += nRawPitch;
            }
        }
    }
    pthread_mutex_unlock(&dest_omx_videosrc_port->data_mutex);
}

OMX_ERRORTYPE videosrc_component_port_init(OMX_COMPONENTTYPE *openmaxStandComp, OMX_STRING cComponentName)
{
    omx_videosrc_component_PrivateType *omx_videosrc_Private = openmaxStandComp->pComponentPrivate;
    OMX_PORT_PARAM_TYPE *pstVideo = &omx_videosrc_Private->sPortTypesParam[OMX_PortDomainVideo];
    OMX_PORT_PARAM_TYPE *pstImage = &omx_videosrc_Private->sPortTypesParam[OMX_PortDomainImage];

    if (strstr(cComponentName, "vjpg"))
    {
        pstVideo->nStartPortNumber = 0;
        pstVideo->nPorts = 4;
        pstImage->nStartPortNumber = 0;
        pstImage->nPorts = 0;
    }
    else if (strstr(cComponentName, "vjpg_shrink"))
    {
        pstVideo->nStartPortNumber = 0;
        pstVideo->nPorts = 4;
        pstImage->nStartPortNumber = 4;
        pstImage->nPorts = 1;
    }
    else if (strstr(cComponentName, "ivga"))
    {
        pstVideo->nStartPortNumber = 0;
        pstVideo->nPorts = 2;
        pstImage->nStartPortNumber = 2;
        pstImage->nPorts = 2;
    }
    else if (strstr(cComponentName, "ivga_shrink"))
    {
        pstVideo->nStartPortNumber = 0;
        pstVideo->nPorts = 2;
        pstImage->nStartPortNumber = 2;
        pstImage->nPorts = 3;
    }
    else if (strstr(cComponentName, "vcrop"))
    {
        pstVideo->nStartPortNumber = 0;
        pstVideo->nPorts = 3;
        pstImage->nStartPortNumber = 3;
        pstImage->nPorts = 2;
    }
    else if (strstr(cComponentName, "vcrop_shrink"))
    {
        pstVideo->nStartPortNumber = 0;
        pstVideo->nPorts = 3;
        pstImage->nStartPortNumber = 3;
        pstImage->nPorts = 3;
    }
    else if (strstr(cComponentName, "shrink"))
    {
        pstVideo->nStartPortNumber = 0;
        pstVideo->nPorts = 3;
        pstImage->nStartPortNumber = 3;
        pstImage->nPorts = 2;
    }
    else
    {
        pstVideo->nStartPortNumber = 0;
        pstVideo->nPorts = 3;
        pstImage->nStartPortNumber = 3;
        pstImage->nPorts = 1;
    }

    return OMX_ErrorNone;
}

static void videosrc_port_set_dma(omx_videosrc_component_PrivateType *omx_videosrc_Private, omx_videosrc_PortType *omx_videosrc_port,
    OMX_U32 nProperty, OMX_U32 nDeviceId, OMX_U32 nEvents, OMX_U16 nBufMd, OMX_VIDEOSRC_SCLDMA_MEMTYPE eMemType)
{
    omx_videosrc_port->nProperty = nProperty;
    omx_videosrc_port->pstOmxHvspInput = &omx_videosrc_Private->stOmxHvspInput[nDeviceId];
    omx_videosrc_port->pstOmxHvspOutput = &omx_videosrc_Private->stOmxHvspOutput[nDeviceId];
    omx_videosrc_port->pstOmxHvspScale = &omx_videosrc_Private->stOmxHvspScale[nDeviceId];
    omx_videosrc_port->stDmaOutBufCfg.u32DeviceId = nDeviceId;
    omx_videosrc_port->stDmaOutBufCfg.u32Events = nEvents;
    omx_videosrc_port->stDmaOutBufCfg.eColor = OMX_COLOR_FormatYUV420SemiPlanar;
    omx_videosrc_port->stDmaOutBufCfg.u16BufMd = nBufMd;
    omx_videosrc_port->stDmaOutBufCfg.eMemType = eMemType;
}

static void videosrc_port_set_no_dma(omx_videosrc_PortType *omx_videosrc_port, OMX_U32 nProperty)
{
    omx_videosrc_port->nProperty = nProperty;
    omx_videosrc_port->pstOmxHvspInput = NULL;
    omx_videosrc_port->pstOmxHvspOutput = NULL;
    omx_videosrc_port->pstOmxHvspScale = NULL;
    omx_videosrc_port->stDmaOutBufCfg.u32DeviceId = 0;
    omx_videosrc_port->stDmaOutBufCfg.u32Events = 0;
    omx_videosrc_port->stDmaOutBufCfg.eColor = OMX_COLOR_FormatUnused;
    omx_videosrc_port->stDmaOutBufCfg.u16BufMd = BUFFMD_NONE;
    omx_videosrc_port->stDmaOutBufCfg.eMemType = OMX_VIDEOSRC_SCLDMA_MEM_NUM;
}

/* the first scaler's stream, in the frame memory; the port of the pictures is its slave */
static void videosrc_port_set_main(omx_videosrc_component_PrivateType *omx_videosrc_Private, omx_videosrc_PortType *omx_videosrc_port,
    OMX_U32 nProperty, OMX_U32 nSlavePort, OMX_U16 nBufMd)
{
    videosrc_port_set_dma(omx_videosrc_Private, omx_videosrc_port, VSRC_PORT_SCALER | VSRC_PORT_FPS_CONTROL | nProperty, 0, POLLIN, nBufMd, OMX_VIDEOSRC_SCLDMA_MEM_FRM);
    omx_videosrc_port->pSlavePort = VSRC_PORT(omx_videosrc_Private, nSlavePort);
    if (nProperty & VSRC_PORT_HAS_NEXT)
        omx_videosrc_port->pNextPort = VSRC_PORT(omx_videosrc_Private, nSlavePort + 1);
}

/* the second scaler's stream */
static void videosrc_port_set_sub(omx_videosrc_component_PrivateType *omx_videosrc_Private, omx_videosrc_PortType *omx_videosrc_port,
    OMX_U32 nProperty, OMX_U32 nSlavePort)
{
    videosrc_port_set_dma(omx_videosrc_Private, omx_videosrc_port, VSRC_PORT_SCALER | nProperty, 1, POLLPRI, BUFFMD_RING, OMX_VIDEOSRC_SCLDMA_MEM_FRM2);
    omx_videosrc_port->pSlavePort = VSRC_PORT(omx_videosrc_Private, nSlavePort);
}

/* the second scaler's single frames */
static void videosrc_port_set_sub_slave(omx_videosrc_component_PrivateType *omx_videosrc_Private, omx_videosrc_PortType *omx_videosrc_port)
{
    videosrc_port_set_dma(omx_videosrc_Private, omx_videosrc_port, VSRC_PORT_SLAVE, 1, POLLIN, BUFFMD_SINGLE, OMX_VIDEOSRC_SCLDMA_MEM_FRM);
    omx_videosrc_port->pSlavePort = NULL;
}

/* the first scaler's pictures */
static void videosrc_port_set_snapshot(omx_videosrc_component_PrivateType *omx_videosrc_Private, omx_videosrc_PortType *omx_videosrc_port)
{
    videosrc_port_set_dma(omx_videosrc_Private, omx_videosrc_port, VSRC_PORT_SLAVE, 0, POLLPRI, BUFFMD_SINGLE, OMX_VIDEOSRC_SCLDMA_MEM_SNP);
    omx_videosrc_port->pSlavePort = NULL;
}

/* the same pictures as a second stream */
static void videosrc_port_set_snapshot_stream(omx_videosrc_component_PrivateType *omx_videosrc_Private, omx_videosrc_PortType *omx_videosrc_port)
{
    videosrc_port_set_dma(omx_videosrc_Private, omx_videosrc_port, VSRC_PORT_SCALER | VSRC_PORT_FPS_CONTROL, 0, POLLPRI, BUFFMD_SINGLE, OMX_VIDEOSRC_SCLDMA_MEM_SNP);
    omx_videosrc_port->pSlavePort = VSRC_PORT(omx_videosrc_Private, 0);
}

/* part of the first stream's picture, copied by the processor */
static void videosrc_port_set_crop(omx_videosrc_PortType *omx_videosrc_port)
{
    videosrc_port_set_no_dma(omx_videosrc_port, VSRC_PORT_COPY | VSRC_PORT_FPS_CONTROL);
    omx_videosrc_port->pSlavePort = NULL;
    omx_videosrc_port->BufferAppCallback = videosrc_port_CopyRect;
}

/* no buffers of its own, passes on those of the first stream */
static void videosrc_port_set_shrink(omx_videosrc_component_PrivateType *omx_videosrc_Private, omx_videosrc_PortType *omx_videosrc_port)
{
    videosrc_port_set_no_dma(omx_videosrc_port, VSRC_PORT_COPY | VSRC_PORT_SHRINK);
    omx_videosrc_port->pNextPort = VSRC_PORT(omx_videosrc_Private, 0);
    omx_videosrc_port->sPortParam.nBufferCountMin = 0;
    omx_videosrc_port->sPortParam.nBufferCountActual = 0;
}

OMX_ERRORTYPE videosrc_component_setup_usecase(OMX_COMPONENTTYPE *openmaxStandComp, OMX_STRING cComponentName)
{
    omx_videosrc_component_PrivateType *omx_videosrc_Private = openmaxStandComp->pComponentPrivate;
    OMX_U32 nPortsCount = VSRC_PORTS(omx_videosrc_Private);
    omx_videosrc_PortType *omx_videosrc_port;
    OMX_U32 nPortIndex;

    for (nPortIndex = 0; nPortIndex < nPortsCount; nPortIndex++)
    {
        omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, nPortIndex);
        memset(&omx_videosrc_port->stDmaOutBufCfg, 0, sizeof(omx_videosrc_port->stDmaOutBufCfg));

        if (strstr(cComponentName, "vjpg"))
        {
            switch (nPortIndex)
            {
            case 0:
                videosrc_port_set_main(omx_videosrc_Private, omx_videosrc_port, 0, 3, BUFFMD_SINGLE);
                break;
            case 1:
                videosrc_port_set_sub(omx_videosrc_Private, omx_videosrc_port, 0, 2);
                break;
            case 2:
                videosrc_port_set_sub_slave(omx_videosrc_Private, omx_videosrc_port);
                break;
            case 3:
                videosrc_port_set_snapshot_stream(omx_videosrc_Private, omx_videosrc_port);
                break;
            }
        }
        else if (strstr(cComponentName, "vjpg_shrink"))
        {
            switch (nPortIndex)
            {
            case 0:
                videosrc_port_set_main(omx_videosrc_Private, omx_videosrc_port, VSRC_PORT_HAS_NEXT, 3, BUFFMD_SINGLE);
                break;
            case 1:
                videosrc_port_set_sub(omx_videosrc_Private, omx_videosrc_port, omx_videosrc_port->nProperty, 2);
                break;
            case 2:
                videosrc_port_set_sub_slave(omx_videosrc_Private, omx_videosrc_port);
                break;
            case 3:
                videosrc_port_set_snapshot_stream(omx_videosrc_Private, omx_videosrc_port);
                break;
            case 4:
                videosrc_port_set_shrink(omx_videosrc_Private, omx_videosrc_port);
                break;
            }
        }
        else if (strstr(cComponentName, "ivga"))
        {
            switch (nPortIndex)
            {
            case 0:
                videosrc_port_set_main(omx_videosrc_Private, omx_videosrc_port, 0, 3, BUFFMD_RING);
                break;
            case 1:
                videosrc_port_set_sub(omx_videosrc_Private, omx_videosrc_port, 0, 2);
                break;
            case 2:
                videosrc_port_set_sub_slave(omx_videosrc_Private, omx_videosrc_port);
                break;
            case 3:
                videosrc_port_set_snapshot(omx_videosrc_Private, omx_videosrc_port);
                break;
            }
        }
        else if (strstr(cComponentName, "ivga_shrink"))
        {
            switch (nPortIndex)
            {
            case 0:
                videosrc_port_set_main(omx_videosrc_Private, omx_videosrc_port, VSRC_PORT_HAS_NEXT, 3, BUFFMD_RING);
                break;
            case 1:
                videosrc_port_set_sub(omx_videosrc_Private, omx_videosrc_port, 0, 2);
                break;
            case 2:
                videosrc_port_set_sub_slave(omx_videosrc_Private, omx_videosrc_port);
                break;
            case 3:
                videosrc_port_set_snapshot(omx_videosrc_Private, omx_videosrc_port);
                break;
            case 4:
                videosrc_port_set_shrink(omx_videosrc_Private, omx_videosrc_port);
                omx_videosrc_port->pSlavePort = NULL;
                break;
            }
        }
        else if (strstr(cComponentName, "vcrop"))
        {
            switch (nPortIndex)
            {
            case 0:
                videosrc_port_set_main(omx_videosrc_Private, omx_videosrc_port, 0, 4, BUFFMD_SINGLE);
                omx_videosrc_port->pPortDetached = VSRC_PORT(omx_videosrc_Private, 2);
                break;
            case 1:
                videosrc_port_set_sub(omx_videosrc_Private, omx_videosrc_port, 0, 3);
                break;
            case 2:
                videosrc_port_set_crop(omx_videosrc_port);
                break;
            case 3:
                videosrc_port_set_sub_slave(omx_videosrc_Private, omx_videosrc_port);
                break;
            case 4:
                videosrc_port_set_snapshot(omx_videosrc_Private, omx_videosrc_port);
                break;
            }
        }
        else if (strstr(cComponentName, "vcrop_shrink"))
        {
            switch (nPortIndex)
            {
            case 0:
                videosrc_port_set_main(omx_videosrc_Private, omx_videosrc_port, VSRC_PORT_HAS_NEXT, 4, BUFFMD_SINGLE);
                omx_videosrc_port->pPortDetached = VSRC_PORT(omx_videosrc_Private, 2);
                break;
            case 1:
                videosrc_port_set_sub(omx_videosrc_Private, omx_videosrc_port, 0, 3);
                break;
            case 2:
                videosrc_port_set_crop(omx_videosrc_port);
                break;
            case 3:
                videosrc_port_set_sub_slave(omx_videosrc_Private, omx_videosrc_port);
                break;
            case 4:
                videosrc_port_set_snapshot(omx_videosrc_Private, omx_videosrc_port);
                break;
            case 5:
                videosrc_port_set_shrink(omx_videosrc_Private, omx_videosrc_port);
                omx_videosrc_port->pSlavePort = NULL;
                break;
            }
        }
        else if (strstr(cComponentName, "shrink"))
        {
            switch (nPortIndex)
            {
            case 0:
                videosrc_port_set_main(omx_videosrc_Private, omx_videosrc_port, VSRC_PORT_HAS_NEXT, 3, BUFFMD_RING);
                break;
            case 1:
                videosrc_port_set_sub(omx_videosrc_Private, omx_videosrc_port, 0, 2);
                break;
            case 2:
                videosrc_port_set_sub_slave(omx_videosrc_Private, omx_videosrc_port);
                break;
            case 3:
                videosrc_port_set_snapshot(omx_videosrc_Private, omx_videosrc_port);
                break;
            case 4:
                videosrc_port_set_shrink(omx_videosrc_Private, omx_videosrc_port);
                omx_videosrc_port->pSlavePort = NULL;
                break;
            }
        }
        else
        {
            switch (nPortIndex)
            {
            case 0:
                videosrc_port_set_main(omx_videosrc_Private, omx_videosrc_port, 0, 3, BUFFMD_RING);
                break;
            case 1:
                videosrc_port_set_sub(omx_videosrc_Private, omx_videosrc_port, 0, 2);
                break;
            case 2:
                videosrc_port_set_sub_slave(omx_videosrc_Private, omx_videosrc_port);
                break;
            case 3:
                videosrc_port_set_snapshot(omx_videosrc_Private, omx_videosrc_port);
                break;
            }
        }
    }

    return OMX_ErrorNone;
}

static OMX_U32 get_extension_option(const char *strName, OMX_U32 nOption)
{
    char strProp[32] = {0};

    _OMX_PropertyGet(strName, strProp, "0");
    return strtol(strProp, NULL, 10) ? nOption : 0;
}

static OMX_U32 getportnum_opt(void)
{
    char strProp[32] = {0};
    OMX_U32 nPortNum;

    _OMX_PropertyGet("mstar.omx.vsrc.dbg.portnum", strProp, "0");
    nPortNum = strtol(strProp, NULL, 10);
    return nPortNum >= 1 && nPortNum <= 3 ? nPortNum : 0;
}

static void INIT_PERFLOG_ITEM(OMX_PERFLOG_ITEM *psPerfLog)
{
    if (psPerfLog == NULL)
        return;

    psPerfLog->nCount = 0;
    psPerfLog->nTickMax = 0;
    psPerfLog->nTickStart = 0;
    psPerfLog->nTickOverall = 0;
}

static void INIT_PERFLOG_ALL(OMX_PERFLOG_ITEM *psPerfLog, OMX_U8 nNumOfItems)
{
    OMX_U8 i;

    for (i = 0; i < nNumOfItems; i++)
        INIT_PERFLOG_ITEM(&psPerfLog[i]);
}

static void GET_PERFLOG_START(OMX_PERFLOG_ITEM *psPerfLog, OMX_U8 nItemNo, OMX_U32 nOptions)
{
    if (nItemNo < 4 || (nOptions & VSRC_EXT_PERFLOG))
        psPerfLog[nItemNo].nTickStart = _OMX_GetSystemTime(OMX_SYSTIME_MS);
}

static void GET_PERFLOG_DIFF(OMX_PERFLOG_ITEM *psPerfLog, OMX_U8 nItemNo, OMX_U32 nOptions)
{
    if (nItemNo >= VSRC_PERFLOG_NUM || (nItemNo >= 3 && !(nOptions & VSRC_EXT_PERFLOG)))
        return;

    psPerfLog += nItemNo;
    if (psPerfLog->nTickStart == 0)
        return;

    psPerfLog->nCount++;
    psPerfLog->nTickStart = _OMX_GetSystemTime(OMX_SYSTIME_MS) - psPerfLog->nTickStart;
    psPerfLog->nTickOverall += psPerfLog->nTickStart;
    if (psPerfLog->nTickStart > psPerfLog->nTickMax)
        psPerfLog->nTickMax = psPerfLog->nTickStart;
    psPerfLog->nTickStart = 0;
    if ((nOptions & VSRC_EXT_PERFLOG) && nItemNo == 0)
        DEBUG(VSRC_MESSAGES | DEFAULT_MESSAGES, "[PERF] count<%3ld> max<%8llu> overall<%8llu>\r\n", psPerfLog->nCount, psPerfLog->nTickMax, psPerfLog->nTickOverall);
}

OMX_ERRORTYPE omx_videosrc_component_Constructor(OMX_COMPONENTTYPE *openmaxStandComp, OMX_STRING cComponentName)
{
    omx_videosrc_component_PrivateType *omx_videosrc_Private;
    omx_videosrc_PortType *omx_videosrc_port;
    OMX_CONFIG_PROCFS *pProcfsDevData;
    OMX_ERRORTYPE err;
    OMX_U32 nIndex, nPortsCount;
    char strValue[32] = { 0 };

    DEBUG(VSRC_MESSAGES | DEFAULT_MESSAGES, "%s\n", OMX_VSRC_version);
    DEBUG(VSRC_MESSAGES | DEB_LEV_FUNCTION_NAME, "[+] %s \r\n", __func__);

    _OMX_PropertyGet("mstar.omx.vsrc.checksum.enabled", strValue, "0");
    if (strtol(strValue, NULL, 10) == 1)
        bEnableChecksum = OMX_TRUE;

    if (noViderSrcInstance + 1 > MAX_COMPONENT_VIDEOSRC)
        return OMX_ErrorInsufficientResources;

    omx_videosrc_Private = calloc(1, sizeof(*omx_videosrc_Private));
    openmaxStandComp->pComponentPrivate = omx_videosrc_Private;
    if (omx_videosrc_Private == NULL)
        return OMX_ErrorInsufficientResources;

    omx_videosrc_Private->ports = NULL;
    omx_base_component_Constructor(openmaxStandComp, cComponentName);
    omx_videosrc_Private->pollBufferMgmtThreadID = -1;
    videosrc_component_port_init(openmaxStandComp, cComponentName);

    nPortsCount = VSRC_PORTS(omx_videosrc_Private);
    if (nPortsCount && !omx_videosrc_Private->ports)
    {
        omx_videosrc_Private->ports = calloc(nPortsCount, sizeof(omx_base_PortType *));
        if (omx_videosrc_Private->ports == NULL)
            return OMX_ErrorInsufficientResources;

        for (nIndex = 0; nIndex < nPortsCount; nIndex++)
        {
            omx_videosrc_Private->ports[nIndex] = calloc(1, sizeof(omx_videosrc_PortType));
            if (omx_videosrc_Private->ports[nIndex] == NULL)
                return OMX_ErrorInsufficientResources;

            omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, nIndex);
            if (base_port_Constructor(openmaxStandComp, &omx_videosrc_Private->ports[nIndex], nIndex, OMX_FALSE) != 0)
                break;

            omx_videosrc_port->stTargetFramerate.nFmrateNum = 0;
            omx_videosrc_port->stTargetFramerate.nFmrateDen = 1;

            if (nIndex < omx_videosrc_Private->sPortTypesParam[OMX_PortDomainVideo].nPorts)
            {
                omx_videosrc_port->sPortParam.eDomain = OMX_PortDomainVideo;
                omx_videosrc_port->sPortParam.format.video.cMIMEType = malloc(DEFAULT_MIME_STRING_LENGTH);
                strcpy(omx_videosrc_port->sPortParam.format.video.cMIMEType, "raw/video");
                omx_videosrc_port->sPortParam.format.video.pNativeRender = 0;
                omx_videosrc_port->sPortParam.format.video.bFlagErrorConcealment = OMX_FALSE;
                omx_videosrc_port->sPortParam.format.video.eCompressionFormat = OMX_VIDEO_CodingUnused;
                omx_videosrc_port->sPortParam.format.video.nFrameWidth = 0;
                omx_videosrc_port->sPortParam.format.video.nFrameHeight = 0;
                omx_videosrc_port->sPortParam.format.video.nStride = 0;
                omx_videosrc_port->sPortParam.format.video.nSliceHeight = 0;
                omx_videosrc_port->sPortParam.format.video.nBitrate = 0;
                omx_videosrc_port->sPortParam.format.video.xFramerate = 15;
                omx_videosrc_port->sPortParam.format.video.eColorFormat = OMX_COLOR_FormatUnused;
                omx_videosrc_port->sPortParam.format.video.pNativeWindow = NULL;
                omx_videosrc_port->sPortParam.nBufferCountMin = 2;
                omx_videosrc_port->sPortParam.nBufferCountActual = 2;
                omx_videosrc_port->sPortParam.nBufferSize = 0;
            }
            else if (nIndex >= omx_videosrc_Private->sPortTypesParam[OMX_PortDomainImage].nStartPortNumber)
            {
                omx_videosrc_port->sPortParam.eDomain = OMX_PortDomainImage;
                omx_videosrc_port->sPortParam.format.image.cMIMEType = malloc(DEFAULT_MIME_STRING_LENGTH);
                strcpy(omx_videosrc_port->sPortParam.format.image.cMIMEType, "raw/image");
                omx_videosrc_port->sPortParam.format.image.pNativeRender = 0;
                omx_videosrc_port->sPortParam.format.image.bFlagErrorConcealment = OMX_FALSE;
                omx_videosrc_port->sPortParam.format.image.eCompressionFormat = OMX_IMAGE_CodingUnused;
                omx_videosrc_port->sPortParam.nBufferCountMin = 1;
                omx_videosrc_port->sPortParam.nBufferCountActual = 1;
                omx_videosrc_port->sPortParam.nBufferSize = 0;
            }

            omx_videosrc_port->Port_SendBufferFunction = videosrc_port_SendBufferFunction;
            omx_videosrc_port->Port_AllocateBuffer = videosrc_port_AllocateBuffer;
            omx_videosrc_port->Port_UseBuffer = videosrc_port_UseBuffer;
            omx_videosrc_port->Port_FreeBuffer = base_port_FreeDmemBuffer;
            omx_videosrc_port->Port_FreeTunnelBuffer = base_port_FreeTunnelDmemBuffer;
            omx_videosrc_port->PortDestructor = videosrc_port_Destructor;

            if (pthread_mutex_init(&omx_videosrc_port->data_mutex, NULL) != 0)
            {
                DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "In %s, mutex create failed! \n", __func__);
                return OMX_ErrorBadParameter;
            }
            omx_videosrc_port->pDipTrigSem = calloc(1, sizeof(tsem_t));
            if (omx_videosrc_port->pDipTrigSem == NULL)
                break;
            tsem_init(omx_videosrc_port->pDipTrigSem, 0);
        }

        if (nIndex != nPortsCount)
            return OMX_ErrorInsufficientResources;
    }

    videosrc_component_setup_usecase(openmaxStandComp, cComponentName);

    for (nIndex = 0; nIndex < VSRC_HVSP_NUM; nIndex++)
    {
        OMX_VIDEOSRC_HVSP_INPUT_TYPE *pstInput = &omx_videosrc_Private->stOmxHvspInput[nIndex];
        OMX_VIDEOSRC_HVSP_OUTPUT_TYPE *pstOutput = &omx_videosrc_Private->stOmxHvspOutput[nIndex];
        OMX_VIDEOSRC_HVSP_SCALE_TYPE *pstScale = &omx_videosrc_Private->stOmxHvspScale[nIndex];

        omx_videosrc_Private->hDevScaler[nIndex] = -1;
        omx_videosrc_Private->hDevDip[nIndex] = -1;
        memset(pstInput, 0, sizeof(*pstInput));
        memset(pstOutput, 0, sizeof(*pstOutput));
        memset(pstScale, 0, sizeof(*pstScale));

        pstInput->eOmxVideoInput = OMX_VIDEO_SOURCE_HVSP;
        if (nIndex == 0 && strncmp(cComponentName, VSRC_CAMERA_NAME, strlen(VSRC_CAMERA_NAME)) == 0)
            pstInput->eOmxVideoInput = OMX_VIDEO_SOURCE_ISP;
        pstInput->eOmxVideoColor = OMX_COLOR_FormatYUV420SemiPlanar;
        pstInput->stVideoTiming.bInterlaced = 0;
        pstInput->stVideoTiming.u16Htotal = VSRC_DEFAULT_WIDTH;
        pstInput->stVideoTiming.u16Vtotal = VSRC_DEFAULT_HEIGHT;
        pstInput->stVideoTiming.u16Vfrequency = 300;
        pstInput->stCaptureWin.u16X = 0;
        pstInput->stCaptureWin.u16Y = 0;
        pstInput->stCaptureWin.u16Width = VSRC_DEFAULT_WIDTH;
        pstInput->stCaptureWin.u16Height = VSRC_DEFAULT_HEIGHT;

        pstOutput->eOmxVideoColor = OMX_COLOR_FormatYUV420SemiPlanar;
        pstOutput->stVideoTiming.bInterlaced = 0;
        pstOutput->stVideoTiming.u16Htotal = 80;
        pstOutput->stVideoTiming.u16Vtotal = VSRC_DEFAULT_HEIGHT;
        pstOutput->stVideoTiming.u16Vfrequency = 300;
        pstOutput->stDisplayWin.u16X = 0;
        pstOutput->stDisplayWin.u16Y = 0;
        pstOutput->stDisplayWin.u16Width = VSRC_DEFAULT_DISP_WIDTH;
        pstOutput->stDisplayWin.u16Height = VSRC_DEFAULT_HEIGHT;

        pstScale->u16CapWidth = VSRC_DEFAULT_WIDTH;
        pstScale->u16CapHeight = VSRC_DEFAULT_HEIGHT;
        pstScale->u16DispWidth = VSRC_DEFAULT_DISP_WIDTH;
        pstScale->u16DispHeight = VSRC_DEFAULT_HEIGHT;
        pstScale->bCropEn = 0;
        pstScale->stCropWin.u16Width = VSRC_DEFAULT_WIDTH;
        pstScale->stCropWin.u16Height = VSRC_DEFAULT_HEIGHT;
    }

    omx_videosrc_Private->bIsCameraReady = OMX_FALSE;
    omx_videosrc_Private->destructor = omx_videosrc_component_Destructor;
    omx_videosrc_Private->messageHandler = omx_videosrc_component_MessageHandler;
    omx_videosrc_Private->BufferMgmtCallback = omx_videosrc_component_BufferMgmtCallback;
    omx_videosrc_Private->BufferMgmtFunction = omx_videosrc_component_BufferMgmtFunction;

    for (nIndex = 0; nIndex < nPortsCount; nIndex++)
    {
        omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, nIndex);
        omx_videosrc_port->nQueueLevelMAX = 0;
        omx_videosrc_port->nQueueLevelMin = 0;
        omx_videosrc_port->nQueueLevelTotal = 0;
        omx_videosrc_port->nQueueLevelTimes = 0;
        omx_videosrc_port->nQueueLevelCount = 0;
        omx_videosrc_port->nQueueContEmptyCount = 0;
        omx_videosrc_port->nDropFrameCount = 0;
        omx_videosrc_port->nTimeStampPrevious = 0;
        omx_videosrc_port->nPropPrevTimeStamp = 0;
        omx_videosrc_port->nPropDiffCount = 0;

        if (nIndex < omx_videosrc_Private->sPortTypesParam[OMX_PortDomainVideo].nPorts)
        {
            omx_videosrc_port->sPortParam.format.video.nFrameWidth = VSRC_DEFAULT_WIDTH;
            omx_videosrc_port->sPortParam.format.video.nFrameHeight = VSRC_DEFAULT_HEIGHT;
            omx_videosrc_port->sPortParam.format.video.xFramerate = 30 << 16;
            omx_videosrc_port->sPortParam.format.video.eColorFormat = omx_videosrc_port->stDmaOutBufCfg.eColor;
            omx_videosrc_port->sPortParam.nBufferSize = CalculateBufferSize(VSRC_DEFAULT_WIDTH, VSRC_DEFAULT_HEIGHT, omx_videosrc_port->stDmaOutBufCfg.eColor);
            if (omx_videosrc_port->stDmaOutBufCfg.u16BufMd == BUFFMD_SINGLE)
            {
                omx_videosrc_port->sPortParam.nBufferCountMin = 1;
                omx_videosrc_port->sPortParam.nBufferCountActual = 1;
            }
        }
        else if (nIndex <= omx_videosrc_Private->sPortTypesParam[OMX_PortDomainImage].nStartPortNumber)
        {
            omx_videosrc_port->sPortParam.format.image.nFrameWidth = VSRC_DEFAULT_WIDTH;
            omx_videosrc_port->sPortParam.format.image.nFrameHeight = VSRC_DEFAULT_HEIGHT;
            omx_videosrc_port->sPortParam.format.image.eColorFormat = omx_videosrc_port->stDmaOutBufCfg.eColor;
            omx_videosrc_port->sPortParam.nBufferSize = CalculateBufferSize(VSRC_DEFAULT_WIDTH, VSRC_DEFAULT_HEIGHT, omx_videosrc_port->stDmaOutBufCfg.eColor);
            omx_videosrc_port->sPortParam.nBufferCountMin = 1;
            omx_videosrc_port->sPortParam.nBufferCountActual = 1;
        }

        if (omx_videosrc_port->nProperty & VSRC_PORT_FPS_CONTROL)
        {
            omx_videosrc_port->pstFrameRateCountCtx = calloc(1, sizeof(FramerateCounterCtx));
            if (omx_videosrc_port->pstFrameRateCountCtx == NULL)
                break;
            InitFpsCounter(omx_videosrc_port->pstFrameRateCountCtx, &omx_videosrc_port->stTargetFramerate);
            sprintf(omx_videosrc_port->pstFrameRateCountCtx->portName, "<VSRC>[%ld]", nIndex);
        }
    }

    init_sensor_mode(&omx_videosrc_Private->sCamSensorMode, sizeof(omx_videosrc_Private->sCamSensorMode));
    init_capture_mode(&omx_videosrc_Private->sCamCaptureMode, sizeof(omx_videosrc_Private->sCamCaptureMode));

    noViderSrcInstance++;
    openmaxStandComp->SetParameter = omx_videosrc_component_SetParameter;
    openmaxStandComp->GetParameter = omx_videosrc_component_GetParameter;
    openmaxStandComp->SetConfig = omx_videosrc_component_SetConfig;
    openmaxStandComp->GetConfig = omx_videosrc_component_GetConfig;

    INIT_PERFLOG_ALL(omx_videosrc_Private->sPerformanceLog, VSRC_PERFLOG_NUM);

    omx_videosrc_Private->nRotationDegree = 0;
    omx_videosrc_Private->nExtensionProperty = 0;
    omx_videosrc_Private->nExtensionProperty |= get_extension_option("mstar.omx.vsrc.dbg.blackbar", VSRC_EXT_BLACKBAR);
    omx_videosrc_Private->nExtensionProperty |= get_extension_option("mstar.omx.vsrc.dbg.param", VSRC_EXT_SCALERINFO);
    omx_videosrc_Private->nExtensionProperty |= get_extension_option("mstar.omx.vsrc.dbg.timediff", VSRC_EXT_TIMEDIFF);
    omx_videosrc_Private->nExtensionProperty |= get_extension_option("mstar.omx.vsrc.dbg.perflog", VSRC_EXT_PERFLOG);
    omx_videosrc_Private->nPropPortIndex = getportnum_opt();

    if (omx_videosrc_Private->stOmxHvspInput[0].eOmxVideoInput == OMX_VIDEO_SOURCE_ISP)
    {
        OMX_PARAM_SENSORMODETYPE *pstMode = &omx_videosrc_Private->sCamSensorMode;

        DEBUG(VSRC_MESSAGES | DEFAULT_MESSAGES, "<VSRC> Open camera in advance\r\n");
        err = omx_camera_open(&omx_videosrc_Private->bIsCameraReady, pstMode->nFrameRate);
        if (err != OMX_ErrorNone)
        {
            DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR> open camera failed with err<0x%x>\r\n", err);
            omx_camera_close(&omx_videosrc_Private->bIsCameraReady);
            return err;
        }
        if (pstMode->nFrameRate)
        {
            err = omx_camera_set_fps(pstMode->nFrameRate);
            if (err != OMX_ErrorNone)
            {
                DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR> config camera fps failed with err<0x%x> \r\n", err);
                omx_camera_close(&omx_videosrc_Private->bIsCameraReady);
                return err;
            }
        }
        if (pstMode->sFrameSize.nWidth * pstMode->sFrameSize.nHeight == 0)
        {
            err = omx_camera_get_resolution(0, &pstMode->sFrameSize.nWidth, &pstMode->sFrameSize.nHeight, (OMX_U16 *)&pstMode->nFrameRate);
            if (err != OMX_ErrorNone)
            {
                DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR> retrieve camera resolution failed with err<0x%x> \r\n", err);
                omx_camera_close(&omx_videosrc_Private->bIsCameraReady);
                return err;
            }
        }
        DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC> Camera had been opened with resolution(%ld x %ld @ %ld)\n", pstMode->sFrameSize.nWidth, pstMode->sFrameSize.nHeight, pstMode->nFrameRate);
    }

    pProcfsDevData = OMX_Procfs_Init(openmaxStandComp, sizeof(OMX_CONFIG_PROCFS), _formatSubDeviceAndAttribute);
    omx_videosrc_Private->pProcfsDevData = pProcfsDevData;
    if (pProcfsDevData)
    {
        for (nIndex = 0; nIndex < VSRC_PORT_NUM; nIndex++)
            memset(&pProcfsDevData->sSubDevOutPort[nIndex], 0, sizeof(PROCFS_PORT_ATTR));
        pProcfsDevData->nBuffMgmtnum = 0;
        pProcfsDevData->nCompInactive = 0;
        pProcfsDevData->nDeviceID = 1;
    }

    err = init_device(omx_videosrc_Private);
    DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "[-] %s \r\n", __func__);
    return err;
}

OMX_ERRORTYPE omx_videosrc_component_Destructor(OMX_COMPONENTTYPE *openmaxStandComp)
{
    omx_videosrc_component_PrivateType *omx_videosrc_Private = openmaxStandComp->pComponentPrivate;
    OMX_U32 nPortsCount = VSRC_PORTS(omx_videosrc_Private);
    omx_videosrc_PortType *omx_videosrc_port;
    OMX_U32 nPortIndex;

    DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC> [+] %s \r\n", __func__);

    if (strncmp(omx_videosrc_Private->name, VSRC_CAMERA_NAME, strlen(VSRC_CAMERA_NAME)) == 0 && omx_videosrc_Private->bIsCameraReady == OMX_TRUE)
    {
        omx_camera_close(&omx_videosrc_Private->bIsCameraReady);
        DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC> omx_camera_close\r\n");
    }

    for (nPortIndex = 0; nPortIndex < nPortsCount; nPortIndex++)
    {
        omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, nPortIndex);
        DEBUG(DEB_LEV_ERR, "VSRC Port<%ld> Buffer Count: <%ld> \n", nPortIndex, omx_videosrc_port->sPortParam.nBufferCountActual);
        DEBUG(DEB_LEV_ERR, "MAX: <%d> MIN: <%d> AVG <%.2f> Qtimes <%ld>\n", omx_videosrc_port->nQueueLevelMAX, omx_videosrc_port->nQueueLevelMin,
            (double)omx_videosrc_port->nQueueLevelTotal / omx_videosrc_port->nQueueLevelTimes, omx_videosrc_port->nQueueLevelTimes);
        omx_videosrc_port->nQueueLevelMAX = 0;
        omx_videosrc_port->nQueueLevelMin = 0;
        omx_videosrc_port->nQueueLevelTotal = 0;
        omx_videosrc_port->nQueueLevelTimes = 0;
        omx_videosrc_port->nQueueLevelCount = 0;
        omx_videosrc_port->nQueueContEmptyCount = 0;
        pthread_mutex_destroy(&omx_videosrc_port->data_mutex);
        if (omx_videosrc_port->pstFrameRateCountCtx)
        {
            DeInitFpsCounter(omx_videosrc_port->pstFrameRateCountCtx);
            free(omx_videosrc_port->pstFrameRateCountCtx);
            omx_videosrc_port->pstFrameRateCountCtx = NULL;
        }
    }

    init_sensor_mode(&omx_videosrc_Private->sCamSensorMode, sizeof(omx_videosrc_Private->sCamSensorMode));
    init_capture_mode(&omx_videosrc_Private->sCamCaptureMode, sizeof(omx_videosrc_Private->sCamCaptureMode));

    for (nPortIndex = 0; nPortIndex < VSRC_HVSP_NUM; nPortIndex++)
    {
        if (omx_videosrc_Private->hDevScaler[nPortIndex] > 0)
        {
            if (close(omx_videosrc_Private->hDevScaler[nPortIndex]) == -1)
                DEBUG(DEB_LEV_ERR, "In %s Closing video HVSP device %ld failed \n", __func__, nPortIndex);
        }
        omx_videosrc_Private->hDevScaler[nPortIndex] = -1;

        if (omx_videosrc_Private->hDevDip[nPortIndex] > 0)
        {
            if (close(omx_videosrc_Private->hDevDip[nPortIndex]) == -1)
                DEBUG(DEB_LEV_ERR, "In %s Closing video SCL_DMA device %ld failed \n", __func__, nPortIndex);
        }
        omx_videosrc_Private->hDevDip[nPortIndex] = -1;
    }
    if (omx_videosrc_Private->hDevMsys > 0)
        close(omx_videosrc_Private->hDevMsys);

    if (omx_videosrc_Private->pProcfsDevData)
    {
        omx_videosrc_Private->pProcfsDevData->nCompInactive = 1;
        OMX_Procfs_Deinit(openmaxStandComp, omx_videosrc_Private->pProcfsDevData);
    }

    if (omx_videosrc_Private->ports)
    {
        for (nPortIndex = 0; nPortIndex < nPortsCount; nPortIndex++)
        {
            if (omx_videosrc_Private->ports[nPortIndex])
                omx_videosrc_Private->ports[nPortIndex]->PortDestructor(omx_videosrc_Private->ports[nPortIndex]);
        }
        free(omx_videosrc_Private->ports);
        omx_videosrc_Private->ports = NULL;
    }

    omx_set_privacy_mask(omx_videosrc_Private->hDevScaler[0], NULL);
    noViderSrcInstance--;
    DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC> [-] %s \r\n", __func__);

    return omx_base_component_Destructor(openmaxStandComp);
}

OMX_ERRORTYPE omx_videosrc_component_Init(OMX_COMPONENTTYPE *openmaxStandComp)
{
    omx_videosrc_component_PrivateType *omx_videosrc_Private = openmaxStandComp->pComponentPrivate;
    OMX_U32 nPortsCount = VSRC_PORTS(omx_videosrc_Private);
    OMX_VIDEOSRC_HVSP_INPUT_TYPE *pstInput;
    OMX_VIDEOSRC_HVSP_OUTPUT_TYPE *pstOutput;
    OMX_VIDEOSRC_HVSP_SCALE_TYPE *pstScale;
    omx_videosrc_PortType *omx_videosrc_port;
    OMX_ERRORTYPE err;
    OMX_U32 nIndex;

    DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC> \x14In %s\r\n", __func__);

    for (nIndex = 0; nIndex < VSRC_HVSP_NUM; nIndex++)
    {
        pstInput = &omx_videosrc_Private->stOmxHvspInput[nIndex];
        pstScale = &omx_videosrc_Private->stOmxHvspScale[nIndex];
        if (pstInput->eOmxVideoInput == OMX_VIDEO_SOURCE_ISP)
        {
            pstInput->stCaptureWin.u16Width = omx_videosrc_Private->sCamSensorMode.sFrameSize.nWidth;
            pstInput->stCaptureWin.u16Height = omx_videosrc_Private->sCamSensorMode.sFrameSize.nHeight;
        }
        else if (pstInput->eOmxVideoInput == OMX_VIDEO_SOURCE_HVSP)
        {
            pstInput->stCaptureWin.u16Width = omx_videosrc_Private->stOmxHvspOutput[0].stDisplayWin.u16Width;
            pstInput->stCaptureWin.u16Height = omx_videosrc_Private->stOmxHvspOutput[0].stDisplayWin.u16Height;
        }

        pstScale->u16CapWidth = pstInput->stCaptureWin.u16Width;
        pstScale->u16CapHeight = pstInput->stCaptureWin.u16Height;
        pstScale->stCropWin.u16Width = pstInput->stCaptureWin.u16Width;
        pstScale->stCropWin.u16Height = pstInput->stCaptureWin.u16Height;

        if (pstScale->u16DispWidth * pstScale->u16DispHeight == 0 || pstScale->u16CapWidth * pstScale->u16CapHeight == 0)
        {
            DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR> HVSP[%ld] Invalid scaling factors\n", nIndex);
            err = OMX_ErrorBadParameter;
            goto out;
        }
        if (pstScale->stCropWin.u16Width * pstScale->stCropWin.u16Height == 0)
        {
            DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR> HVSP[%ld] Invalid cropping factor\n", nIndex);
            err = OMX_ErrorBadParameter;
            goto out;
        }
    }

    err = omx_req_hvsp_mem(omx_videosrc_Private->hDevScaler[0], omx_videosrc_Private->stOmxHvspScale[0].u16CapWidth, omx_videosrc_Private->stOmxHvspScale[0].u16CapHeight);
    if (err != OMX_ErrorNone)
        goto out;
    DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC> request hvsp mem(%d x %d)\n", omx_videosrc_Private->stOmxHvspScale[0].u16CapWidth, omx_videosrc_Private->stOmxHvspScale[0].u16CapHeight);

    switch (omx_videosrc_Private->stOmxHvspInput[0].eOmxVideoInput)
    {
    case OMX_VIDEO_SOURCE_ISP:
        err = omx_set_scldma_trig(omx_videosrc_Private->hDevDip[0], OMX_TRUE, OMX_VIDEOSRC_SCLDMA_MEM_IMI);
        DEBUG(VSRC_MESSAGES | DEB_LEV_FULL_SEQ, " [Patch] enable SCLDMA1_IMI err<0x%x> \r\n", err);
        break;
    case OMX_VIDEO_SOURCE_BT656:
        break;
    case OMX_VIDEO_SOURCE_DBGPAT:
        err = omx_set_scldma_trig(omx_videosrc_Private->hDevDip[0], OMX_TRUE, OMX_VIDEOSRC_SCLDMA_MEM_IMI);
        DEBUG(VSRC_MESSAGES | DEB_LEV_FULL_SEQ, " [Patch] enable SCLDMA1_IMI err<0x%x> \r\n", err);
        omx_set_input_tgen(omx_videosrc_Private->hDevScaler[0], OMX_TRUE);
        break;
    default:
        DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "%s (line %d): Input type not implemented. Force to OMX_VIDEO_SOURCE_HVSP \r\n", __func__, __LINE__);
        omx_videosrc_Private->stOmxHvspInput[0].eOmxVideoInput = OMX_VIDEO_SOURCE_DBGPAT;
        omx_set_input_tgen(omx_videosrc_Private->hDevScaler[0], OMX_TRUE);
        break;
    }
    DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC> trigger SCLDMA1(SCLDMA_MEM_IMI)\n");

    for (nIndex = 0; nIndex < VSRC_HVSP_NUM; nIndex++)
    {
        pstInput = &omx_videosrc_Private->stOmxHvspInput[nIndex];
        pstOutput = &omx_videosrc_Private->stOmxHvspOutput[nIndex];
        pstScale = &omx_videosrc_Private->stOmxHvspScale[nIndex];
        omx_set_hvsp_input(omx_videosrc_Private->hDevScaler[nIndex], pstInput);
        DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC> HVSP[%ld] input(%d x %d)\n", nIndex, pstInput->stCaptureWin.u16Width, pstInput->stCaptureWin.u16Height);
        omx_set_hvsp_output(omx_videosrc_Private->hDevScaler[nIndex], pstOutput);
        DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC> HVSP[%ld] output(%d x %d)\n", nIndex, pstOutput->stDisplayWin.u16Width, pstOutput->stDisplayWin.u16Height);
        omx_init_hvsp_scale(omx_videosrc_Private->hDevScaler[nIndex], pstScale);
        DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC> HVSP[%ld] cropWin(%d x %d) scale(%d x %d -> %d x %d)\n", nIndex,
            pstScale->stCropWin.u16Width, pstScale->stCropWin.u16Height, pstScale->u16CapWidth, pstScale->u16CapHeight, pstScale->u16DispWidth, pstScale->u16DispHeight);
    }

    for (nIndex = 0; nIndex < nPortsCount; nIndex++)
    {
        omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, nIndex);
        if (omx_videosrc_port->sPortParam.bEnabled == OMX_TRUE && omx_videosrc_port->bIsTransientToDisabled != OMX_TRUE &&
            omx_videosrc_port->bIsFullOfBuffers == OMX_TRUE)
        {
            videosrc_layoutBuffer2SCLDMA(omx_videosrc_Private, nIndex);
            if (omx_camera_is_sensor_debugging_image(omx_videosrc_port->stDmaOutBufCfg.eColor) == OMX_FALSE &&
                !(omx_videosrc_port->nProperty & VSRC_PORT_COPY) && omx_videosrc_port->stDmaOutBufCfg.u16BufMd == BUFFMD_RING)
            {
                if (videosrc_do_activate_SCLDMA(omx_videosrc_Private, nIndex) != OMX_ErrorNone)
                    break;
            }
        }
    }

    if (err == OMX_ErrorNone)
    {
        if (omx_videosrc_Private->stOmxHvspInput[0].eOmxVideoInput == OMX_VIDEO_SOURCE_ISP)
        {
            err = omx_camera_start_preview(&omx_videosrc_Private->bIsCameraReady);
            DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC> omx_camera_start_preview() done\n");
            omx_videosrc_Private->ports[0]->sPortParam.format.video.xFramerate = omx_videosrc_Private->sCamSensorMode.nFrameRate << 16;
            omx_videosrc_Private->ports[1]->sPortParam.format.video.xFramerate = omx_videosrc_Private->sCamSensorMode.nFrameRate << 16;
            if (err != OMX_ErrorNone)
                goto out;
        }

        if (omx_videosrc_Private->nExtensionProperty & VSRC_EXT_SCALERINFO)
        {
            display_info_hvsp(0, &omx_videosrc_Private->stOmxHvspScale[0]);
            display_info_hvsp(1, &omx_videosrc_Private->stOmxHvspScale[1]);
            for (nIndex = 0; nIndex < nPortsCount; nIndex++)
                display_info_dma(nIndex, &VSRC_PORT(omx_videosrc_Private, nIndex)->stDmaOutBufCfg);
        }
    }

out:
    DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC> Out %s with error<0x%x>\r\n", __func__, err);
    return err;
}

OMX_ERRORTYPE omx_videosrc_component_Deinit(OMX_COMPONENTTYPE *openmaxStandComp)
{
    omx_videosrc_component_PrivateType *omx_videosrc_Private = openmaxStandComp->pComponentPrivate;
    OMX_U32 nIndex, nPortsCount;

    DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC> [+] %s\r\n", __func__);

    switch (omx_videosrc_Private->stOmxHvspInput[0].eOmxVideoInput)
    {
    case OMX_VIDEO_SOURCE_ISP:
        if (omx_videosrc_Private->bIsCameraReady == OMX_TRUE)
        {
            omx_camera_stop_preview(&omx_videosrc_Private->bIsCameraReady);
            DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC> omx_camera_stop_preview\r\n");
            omx_camera_close(&omx_videosrc_Private->bIsCameraReady);
            DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC> omx_camera_close\r\n");
        }
        omx_set_scldma_trig(omx_videosrc_Private->hDevDip[0], OMX_FALSE, OMX_VIDEOSRC_SCLDMA_MEM_IMI);
        break;
    case OMX_VIDEO_SOURCE_BT656:
        break;
    default:
        omx_set_input_tgen(omx_videosrc_Private->hDevScaler[0], OMX_FALSE);
        omx_set_scldma_trig(omx_videosrc_Private->hDevDip[0], OMX_FALSE, OMX_VIDEOSRC_SCLDMA_MEM_IMI);
        break;
    }

    nPortsCount = VSRC_PORTS(omx_videosrc_Private);
    for (nIndex = 0; nIndex < nPortsCount; nIndex++)
        disableDMA(omx_videosrc_Private, nIndex);
    DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC> disableDMA\r\n");

    DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC> [-] %s\r\n", __func__);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE omx_videosrc_component_SetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure)
{
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_videosrc_component_PrivateType *omx_videosrc_Private = openmaxStandComp->pComponentPrivate;
    OMX_PARAM_PORTDEFINITIONTYPE *pPortDef;
    OMX_PARAM_COMPONENTROLETYPE *pComponentRole;
    OMX_VIDEOSRC_CAMERA_DEBUGINFO_CONFIG *pCamDebugInfoCfg;
    omx_videosrc_PortType *omx_videosrc_port;
    OMX_COLOR_FORMATTYPE eColorFormat;
    OMX_U32 nPortIndex, nPortsCount, nFrameWidth, nFrameHeight;
    OMX_ERRORTYPE err = OMX_ErrorNone;

    if (ComponentParameterStructure == NULL)
        return OMX_ErrorBadParameter;

    DEBUG(DEB_LEV_FULL_SEQ, "   Setting parameter %i\n", nParamIndex);

    switch ((int)nParamIndex)
    {
    case OMX_IndexParamPortDefinition:
        pPortDef = ComponentParameterStructure;
        nPortIndex = pPortDef->nPortIndex;
        nPortsCount = VSRC_PORTS(omx_videosrc_Private);
        if (nPortIndex >= nPortsCount)
            return OMX_ErrorBadPortIndex;
        omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, nPortIndex);

        if (pPortDef->eDomain == OMX_PortDomainVideo)
        {
            nFrameWidth = pPortDef->format.video.nFrameWidth;
            nFrameHeight = pPortDef->format.video.nFrameHeight;
            eColorFormat = pPortDef->format.video.eColorFormat;
        }
        else
        {
            nFrameWidth = pPortDef->format.image.nFrameWidth;
            nFrameHeight = pPortDef->format.image.nFrameHeight;
            eColorFormat = pPortDef->format.image.eColorFormat;
        }

        err = CheckSupportedColorFormat(eColorFormat);
        if (err != OMX_ErrorNone)
        {
            DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR>[%ld] Unsupported Color Format(%d)\n", nPortIndex, eColorFormat);
            return err;
        }

        if (omx_camera_is_sensor_debugging_image(eColorFormat))
        {
            if (pPortDef->eDomain != OMX_PortDomainImage)
                return OMX_ErrorBadParameter;
            if (pPortDef->nBufferCountMin == 0)
            {
                DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR>[%ld] Too small min. buffer count!\n", nPortIndex);
                return OMX_ErrorBadParameter;
            }
            if (pPortDef->nBufferCountMin > pPortDef->nBufferCountActual)
            {
                DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR>[%ld] Minimal buffer count(%lu) > actual(%lu)!\n", nPortIndex, pPortDef->nBufferCountMin, pPortDef->nBufferCountActual);
                return OMX_ErrorBadParameter;
            }
        }
        else
        {
            err = CheckSupportedFramesize(nFrameWidth * nFrameHeight);
            if (err != OMX_ErrorNone)
            {
                DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR>[%ld] Supported Frame Size Check failed!(%ld  x%ld)\n", nPortIndex, nFrameWidth, nFrameHeight);
                return err;
            }
            if (pPortDef->nBufferCountActual > VSRC_BUFFER_COUNT_MAX)
            {
                DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR>[%ld] Too big actual buffer count !\n", nPortIndex);
                return OMX_ErrorBadParameter;
            }
            if (pPortDef->nBufferCountMin < (omx_videosrc_port->stDmaOutBufCfg.u16BufMd == BUFFMD_SINGLE ? 1 : 2))
            {
                DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR>[%ld] Too small min. buffer count!\n", nPortIndex);
                return OMX_ErrorBadParameter;
            }
        }

        err = omx_base_component_SetParameter(hComponent, OMX_IndexParamPortDefinition, ComponentParameterStructure);
        if (err != OMX_ErrorNone)
        {
            DEBUG(DEB_LEV_ERR, "%s (line %d): Call base SetParameter failed!\n", __func__, __LINE__);
            return err;
        }

        omx_videosrc_port->sPortParam.nBufferSize = pPortDef->nBufferSize;
        omx_videosrc_port->stDmaOutBufCfg.eColor = eColorFormat;
        omx_videosrc_port->stDmaOutBufCfg.u16Width = nFrameWidth;
        omx_videosrc_port->stDmaOutBufCfg.u16Height = nFrameHeight;
        if (omx_camera_is_sensor_debugging_image(eColorFormat) == OMX_FALSE)
        {
            nFrameWidth = ALIGN_UP(nFrameWidth, 32);
            nFrameHeight = ALIGN_UP(nFrameHeight, 32);
            omx_videosrc_port->sPortParam.nBufferSize = CalculateBufferSize(nFrameWidth, nFrameHeight, eColorFormat);
            if (omx_videosrc_port->stDmaOutBufCfg.u16BufMd == BUFFMD_SINGLE)
                omx_videosrc_port->sPortParam.nBufferSize += 1024;

            if (omx_videosrc_port->nProperty & VSRC_PORT_SCALER)
            {
                omx_videosrc_port->pstOmxHvspOutput->eOmxVideoColor = omx_videosrc_port->stDmaOutBufCfg.eColor;
                omx_videosrc_port->pstOmxHvspOutput->stDisplayWin.u16Width = omx_videosrc_port->stDmaOutBufCfg.u16Width;
                omx_videosrc_port->pstOmxHvspOutput->stDisplayWin.u16Height = omx_videosrc_port->stDmaOutBufCfg.u16Height;
                omx_videosrc_port->pstOmxHvspScale->u16DispWidth = omx_videosrc_port->stDmaOutBufCfg.u16Width;
                omx_videosrc_port->pstOmxHvspScale->u16DispHeight = omx_videosrc_port->stDmaOutBufCfg.u16Height;
                DEBUG(DEB_LEV_ERR, "<VSRC>[%ld] (%d x %d) ColorFormat<0x%x> BufferSize<%ld> HvspOutput(%d x %d) ScaleDisp(%d x %d)\n", nPortIndex,
                    omx_videosrc_port->stDmaOutBufCfg.u16Width, omx_videosrc_port->stDmaOutBufCfg.u16Height, eColorFormat, omx_videosrc_port->sPortParam.nBufferSize,
                    omx_videosrc_port->pstOmxHvspOutput->stDisplayWin.u16Width, omx_videosrc_port->pstOmxHvspOutput->stDisplayWin.u16Height,
                    omx_videosrc_port->pstOmxHvspScale->u16DispWidth, omx_videosrc_port->pstOmxHvspScale->u16DispHeight);
            }
            else
            {
                DEBUG(DEB_LEV_ERR, "<VSRC>[%ld] (%d x %d) ColorFormat <0x%x> BufferSize<%ld>\n", nPortIndex,
                    omx_videosrc_port->stDmaOutBufCfg.u16Width, omx_videosrc_port->stDmaOutBufCfg.u16Height, eColorFormat, omx_videosrc_port->sPortParam.nBufferSize);
            }
        }

        if (omx_videosrc_Private->pProcfsDevData)
        {
            PROCFS_PORT_ATTR *pstAttr = &omx_videosrc_Private->pProcfsDevData->sSubDevOutPort[nPortIndex];

            pstAttr->nBufferSize = omx_videosrc_port->sPortParam.nBufferSize;
            pstAttr->nBufferCount = omx_videosrc_port->sPortParam.nBufferCountActual;
            pstAttr->nFrameWidth = nFrameWidth;
            pstAttr->nFrameHeight = nFrameHeight;
            pstAttr->nFrameColor = eColorFormat;
        }
        break;

    case OMX_IndexParamStandardComponentRole:
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_PARAM_COMPONENTROLETYPE));
        if (err != OMX_ErrorNone)
        {
            DEBUG(DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, err);
            break;
        }
        pComponentRole = ComponentParameterStructure;
        if (omx_videosrc_Private->state != OMX_StateLoaded && omx_videosrc_Private->state != OMX_StateWaitForResources)
        {
            DEBUG(DEB_LEV_ERR, "In %s Incorrect State=%x lineno=%d\n", __func__, omx_videosrc_Private->state, __LINE__);
            return OMX_ErrorIncorrectStateOperation;
        }
        DEBUG(DEB_LEV_ERR, "In %s role=%s\n", __func__, (char *)pComponentRole->cRole);
        if (strcmp((char *)pComponentRole->cRole, VSRC_ROLE) != 0)
            return OMX_ErrorBadParameter;
        break;

    case OMX_IndexParamCommonSensorMode:
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_PARAM_SENSORMODETYPE));
        if (err != OMX_ErrorNone)
        {
            DEBUG(DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, err);
            break;
        }
        return OMX_ErrorUndefined;

    case OMX_IndexParamCameraDebugInfoSize:
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_VIDEOSRC_CAMERA_DEBUGINFO_SIZE));
        if (err != OMX_ErrorNone)
            break;
        return OMX_ErrorUndefined;

    case OMX_IndexParamCameraDebugInfoConfig:
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_VIDEOSRC_CAMERA_DEBUGINFO_CONFIG));
        if (err != OMX_ErrorNone)
        {
            DEBUG(DEB_LEV_ERR, "In %s Parameter Check Error=%x\n", __func__, err);
            break;
        }
        pCamDebugInfoCfg = ComponentParameterStructure;
        if (pCamDebugInfoCfg->pvInfoBufStart == NULL)
            return OMX_ErrorBadParameter;
        omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, 3);
        pthread_mutex_lock(&omx_videosrc_port->data_mutex);
        stCameraCtrl.pvInfoBufStart = pCamDebugInfoCfg->pvInfoBufStart;
        stCameraCtrl.nInfoBufSize = pCamDebugInfoCfg->nInfoBufSize;
        pthread_mutex_unlock(&omx_videosrc_port->data_mutex);
        break;

    default:
        return omx_base_component_SetParameter(hComponent, nParamIndex, ComponentParameterStructure);
    }

    return err;
}

OMX_ERRORTYPE omx_videosrc_component_GetParameter(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nParamIndex, OMX_PTR ComponentParameterStructure)
{
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_videosrc_component_PrivateType *omx_videosrc_Private = openmaxStandComp->pComponentPrivate;
    OMX_U32 nPortsCount = VSRC_PORTS(omx_videosrc_Private);
    OMX_PARAM_PORTDEFINITIONTYPE *pCompPortDef;
    OMX_PARAM_COMPONENTROLETYPE *pComponentRole;
    OMX_PARAM_SENSORMODETYPE *pstCameraSensorMode;
    OMX_VIDEOSRC_CAMERA_DEBUGINFO_SIZE *pCamDebugInfoSize;
    omx_videosrc_PortType *omx_videosrc_port;
    OMX_COLOR_FORMATTYPE eColorFormat;
    OMX_U32 nPortIndex, nFrameWidth, nFrameHeight;
    OMX_ERRORTYPE err;

    if (ComponentParameterStructure == NULL)
        return OMX_ErrorBadParameter;

    DEBUG(DEB_LEV_FUNCTION_NAME, "In %s Getting parameter %08x\n", __func__, nParamIndex);

    switch ((int)nParamIndex)
    {
    case OMX_IndexParamVideoInit:
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_PORT_PARAM_TYPE));
        if (err != OMX_ErrorNone)
            break;
        memcpy(ComponentParameterStructure, &omx_videosrc_Private->sPortTypesParam[OMX_PortDomainVideo], sizeof(OMX_PORT_PARAM_TYPE));
        break;

    case OMX_IndexParamImageInit:
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_PORT_PARAM_TYPE));
        if (err != OMX_ErrorNone)
            break;
        memcpy(ComponentParameterStructure, &omx_videosrc_Private->sPortTypesParam[OMX_PortDomainImage], sizeof(OMX_PORT_PARAM_TYPE));
        break;

    case OMX_IndexParamStandardComponentRole:
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_PARAM_COMPONENTROLETYPE));
        if (err != OMX_ErrorNone)
            break;
        pComponentRole = ComponentParameterStructure;
        strcpy((char *)pComponentRole->cRole, VSRC_ROLE);
        break;

    case OMX_IndexParamCommonSensorMode:
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_PARAM_SENSORMODETYPE));
        if (err != OMX_ErrorNone)
            break;
        pstCameraSensorMode = ComponentParameterStructure;
        if (pstCameraSensorMode->nPortIndex >= VSRC_PORT_NUM)
            return OMX_ErrorBadPortIndex;
        if (omx_videosrc_Private->sCamSensorMode.sFrameSize.nWidth == 0 || omx_videosrc_Private->sCamSensorMode.sFrameSize.nHeight == 0)
        {
            err = omx_camera_open(&omx_videosrc_Private->bIsCameraReady, omx_videosrc_Private->sCamSensorMode.nFrameRate);
            if (err != OMX_ErrorNone)
            {
                DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "omx_camera_open failed ! err 0x%x \r\n", err);
                return err;
            }
            err = omx_camera_get_resolution(0, &omx_videosrc_Private->sCamSensorMode.sFrameSize.nWidth, &omx_videosrc_Private->sCamSensorMode.sFrameSize.nHeight,
                (OMX_U16 *)&omx_videosrc_Private->sCamSensorMode.nFrameRate);
            if (err != OMX_ErrorNone)
            {
                DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "omx_camera_get_resolution failed ! err 0x%x \r\n", err);
                return err;
            }
        }
        pstCameraSensorMode->sFrameSize.nWidth = omx_videosrc_Private->sCamSensorMode.sFrameSize.nWidth;
        pstCameraSensorMode->sFrameSize.nHeight = omx_videosrc_Private->sCamSensorMode.sFrameSize.nHeight;
        pstCameraSensorMode->nFrameRate = omx_videosrc_Private->sCamSensorMode.nFrameRate;
        break;

    case OMX_IndexParamPortDefinition:
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_PARAM_PORTDEFINITIONTYPE));
        if (err != OMX_ErrorNone)
            break;
        pCompPortDef = ComponentParameterStructure;
        nPortIndex = pCompPortDef->nPortIndex;
        if (nPortIndex >= nPortsCount)
            return OMX_ErrorBadPortIndex;
        err = omx_base_component_GetParameter(hComponent, OMX_IndexParamPortDefinition, ComponentParameterStructure);
        if (err != OMX_ErrorNone)
            break;

        omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, nPortIndex);
        if (pCompPortDef->eDomain == OMX_PortDomainVideo)
        {
            nFrameWidth = pCompPortDef->format.video.nFrameWidth;
            nFrameHeight = pCompPortDef->format.video.nFrameHeight;
            eColorFormat = pCompPortDef->format.video.eColorFormat;
        }
        else
        {
            nFrameWidth = pCompPortDef->format.image.nFrameWidth;
            nFrameHeight = pCompPortDef->format.image.nFrameHeight;
            eColorFormat = pCompPortDef->format.image.eColorFormat;
        }
        if (omx_camera_is_sensor_debugging_image(eColorFormat) == OMX_FALSE)
        {
            nFrameWidth = omx_videosrc_port->stDmaOutBufCfg.u16Width;
            nFrameHeight = omx_videosrc_port->stDmaOutBufCfg.u16Height;
            pCompPortDef->format.video.nFrameWidth = nFrameWidth;
            pCompPortDef->format.video.nFrameHeight = nFrameHeight;
        }
        DEBUG(VSRC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "<VSRC>[%ld] (%ld x %ld) ColorFormat<0x%d> nBufferSize<%ld>\n", nPortIndex,
            nFrameWidth, nFrameHeight, eColorFormat, omx_videosrc_port->sPortParam.nBufferSize);
        break;

    case OMX_IndexParamCameraDebugInfoSize:
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_VIDEOSRC_CAMERA_DEBUGINFO_SIZE));
        if (err != OMX_ErrorNone)
            break;
        pCamDebugInfoSize = ComponentParameterStructure;
        err = omx_camera_get_debuginfo_size(&pCamDebugInfoSize->nDebugInfoSize);
        break;

    case OMX_IndexParamCameraDebugInfoConfig:
        err = checkHeader(ComponentParameterStructure, sizeof(OMX_VIDEOSRC_CAMERA_DEBUGINFO_CONFIG));
        if (err != OMX_ErrorNone)
            break;
        return OMX_ErrorNotImplemented;

    default:
        return omx_base_component_GetParameter(hComponent, nParamIndex, ComponentParameterStructure);
    }

    return err;
}

static OMX_GOP_INFO *videosrc_get_gop(omx_videosrc_component_PrivateType *omx_videosrc_Private, OMX_U32 nDeviceId, OMX_STRING *pstrDevice)
{
    switch (nDeviceId)
    {
    case 0:
        *pstrDevice = "/dev/graphics/fb0";
        return &omx_videosrc_Private->stOmxGopInfo[0];
    case 1:
        *pstrDevice = "/dev/graphics/fb1";
        return &omx_videosrc_Private->stOmxGopInfo[1];
    default:
        *pstrDevice = "";
        return NULL;
    }
}

static void videosrc_set_gwin(OMX_GOP_INFO *hGopInfo, omx_videosrc_PortType *omx_videosrc_port)
{
    FB_GOP_GWIN_CONFIG GWinConfig;

    GWinConfig.u18HStart = 0;
    GWinConfig.u18HEnd = omx_videosrc_port->stDmaOutBufCfg.u16Width;
    GWinConfig.u18VStart = 0;
    GWinConfig.u18VEnd = omx_videosrc_port->stDmaOutBufCfg.u16Height;
    OMX_GOP_SetGWin(hGopInfo, &GWinConfig);
}

OMX_ERRORTYPE omx_videosrc_component_SetConfig(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nIndex, OMX_PTR pComponentConfigStructure)
{
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_videosrc_component_PrivateType *omx_videosrc_Private = openmaxStandComp->pComponentPrivate;
    OMX_U32 nPortsCount = VSRC_PORTS(omx_videosrc_Private);
    omx_videosrc_PortType *omx_videosrc_port;
    OMX_CONFIG_GOP *pstGop;
    OMX_GOP_INFO *hGopInfo;
    OMX_STRING strDevice;
    OMX_U32 nPortIndex;
    OMX_ERRORTYPE err = OMX_ErrorNone;

    if (pComponentConfigStructure == NULL)
        return OMX_ErrorBadParameter;

    DEBUG(DEB_LEV_FUNCTION_NAME, "In %s for component %p\n", __func__, hComponent);

    switch ((int)nIndex)
    {
    case OMX_IndexConfigMaskScaler:
    {
        OMX_CONFIG_BOOLEANTYPE *pstbool = pComponentConfigStructure;

        err = omx_set_mask_scaler(omx_videosrc_Private->hDevDip[0], pstbool->bEnabled);
        break;
    }

    case OMX_IndexConfigSnapshotToggle:
    {
        OMX_CONFIG_BOOLEANTYPE *pstToggle = pComponentConfigStructure;
        OMX_BUFFERHEADERTYPE *pBuffer;
        MST_KMA *pKmaInfo;

        err = checkHeader(pComponentConfigStructure, sizeof(OMX_CONFIG_BOOLEANTYPE));
        if (err != OMX_ErrorNone)
        {
            DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR> Config Check Error(0x%x)\n", err);
            break;
        }
        nPortIndex = pstToggle->bEnabled;
        omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, nPortIndex);
        if (omx_videosrc_port->sPortParam.bEnabled != OMX_TRUE || omx_videosrc_port->bIsTransientToDisabled == OMX_TRUE)
        {
            err = OMX_ErrorUnderflow;
            DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR>[%ld] Port isn\'t enabled!(0x%x)\r\n", nPortIndex, err);
            break;
        }
        if (omx_videosrc_port->sPortParam.eDomain != OMX_PortDomainImage)
        {
            err = OMX_ErrorUnderflow;
            DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR>[%ld] Port isn\'t image port!(0x%x)\r\n", nPortIndex, err);
            break;
        }
        if (getquenelem(omx_videosrc_port->pProcessedBufferQueue) == 0)
            break;
        if (tsem_semval(omx_videosrc_port->pDipTrigSem) == 0 || tsem_timed_down(omx_videosrc_port->pDipTrigSem, 1) != 0)
            break;

        pBuffer = omx_videosrc_port->pProcessedBufferQueue->first->data;
        if (omx_camera_is_sensor_debugging_image(omx_videosrc_port->stDmaOutBufCfg.eColor) == OMX_TRUE)
        {
            pKmaInfo = pBuffer->pAppPrivate;
            err = omx_camera_get_rawdata_async(omx_videosrc_port->stDmaOutBufCfg.eColor, (unsigned long)pKmaInfo->pPhys, pKmaInfo->mem_size,
                omx_camera_notify_callback, omx_videosrc_port);
            if (err != OMX_ErrorNone)
                DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC>[%ld] omx_camera_get_rawdata_async err!\r\n", nPortIndex);
            else
                DEBUG(VSRC_MESSAGES | DEB_LEV_PARAMS, "<VSRC>[%ld] exec omx_camera_get_rawdata_async\r\n", nPortIndex);
        }
        else
            err = videosrc_do_trigger_SCLDMA(omx_videosrc_Private, pBuffer);
        if (err != OMX_ErrorNone)
            tsem_up(omx_videosrc_port->pDipTrigSem);
        break;
    }

    case OMX_IndexConfigPrivacyMask:
        err = checkHeader(pComponentConfigStructure, sizeof(OMX_CONFIG_PRIVACYMASK));
        if (err != OMX_ErrorNone)
        {
            DEBUG(DEB_LEV_ERR, "In %s Config Check Error<0x%x>\n", __func__, err);
            break;
        }
        omx_proc_config_privacymask(omx_videosrc_Private, pComponentConfigStructure);
        break;

    case OMX_IndexConfigVideoDropFrameCount:
    {
        OMX_CONFIG_DROPFRAME *pstDropFrame = pComponentConfigStructure;
        OMX_U8 i;

        if (pstDropFrame->nPortIndex == OMX_ALL)
        {
            for (i = 0; i < nPortsCount; i++)
                set_var_frame_drop_count(omx_videosrc_Private, i, pstDropFrame->nDropFrameCount);
        }
        else
            set_var_frame_drop_count(omx_videosrc_Private, pstDropFrame->nPortIndex, pstDropFrame->nDropFrameCount);
        break;
    }

    case OMX_IndexConfigVideoFramerate:
    {
        OMX_CONFIG_FRAMERATETYPE *pstFramerate = pComponentConfigStructure;
        OMX_U32 nFrameRate = pstFramerate->xEncodeFramerate >> 16;

        /* up to 1000 it is frames per second, above that thousandths */
        if (nFrameRate <= 1000)
        {
            if (nFrameRate > 30)
                return OMX_ErrorUnsupportedSetting;
            nFrameRate *= 1000;
        }
        omx_videosrc_Private->sCamSensorMode.nFrameRate = nFrameRate;
        err = omx_camera_set_fps(nFrameRate);
        if (omx_videosrc_Private->stOmxHvspInput[0].eOmxVideoInput == OMX_VIDEO_SOURCE_ISP)
        {
            omx_videosrc_Private->ports[0]->sPortParam.format.video.xFramerate = pstFramerate->xEncodeFramerate;
            omx_videosrc_Private->ports[1]->sPortParam.format.video.xFramerate = pstFramerate->xEncodeFramerate;
            omx_videosrc_Private->stOmxHvspInput[0].stVideoTiming.u16Vfrequency = omx_videosrc_Private->sCamSensorMode.nFrameRate * 10;
            omx_videosrc_Private->stOmxHvspInput[1].stVideoTiming.u16Vfrequency = omx_videosrc_Private->sCamSensorMode.nFrameRate * 10;
        }
        break;
    }

    case OMX_IndexConfigPreciseFramerate:
    {
        OMX_CONFIG_PRECISEFRAMERATETYPE *pstPreciseFrameRate = pComponentConfigStructure;

        err = checkHeader(pComponentConfigStructure, sizeof(OMX_CONFIG_PRECISEFRAMERATETYPE));
        if (err != OMX_ErrorNone)
        {
            DEBUG(DEB_LEV_ERR, "In %s Config Check Error<0x%x>\n", __func__, err);
            break;
        }
        omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, pstPreciseFrameRate->nPortIndex);
        omx_videosrc_port->stTargetFramerate.nFmrateNum = pstPreciseFrameRate->nFmrateNum;
        omx_videosrc_port->stTargetFramerate.nFmrateDen = pstPreciseFrameRate->nFmrateDen;
        DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC>[%ld] nFmrateNum<%ld> nFmrateDen<%ld>\n", pstPreciseFrameRate->nPortIndex,
            omx_videosrc_port->stTargetFramerate.nFmrateNum, omx_videosrc_port->stTargetFramerate.nFmrateDen);
        if (omx_videosrc_port->pstFrameRateCountCtx)
            SetControlFramerate(omx_videosrc_port->pstFrameRateCountCtx, &omx_videosrc_port->stTargetFramerate);
        break;
    }

    case OMX_IndexConfigCapturing:
    {
        OMX_CONFIG_BOOLEANTYPE *pstbool = pComponentConfigStructure;

        omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, 3);
        pthread_mutex_lock(&omx_videosrc_port->data_mutex);
        stCameraCtrl.bCapturing = pstbool->bEnabled;
        stCameraCtrl.bInfoBufAvailable = OMX_FALSE;
        pthread_mutex_unlock(&omx_videosrc_port->data_mutex);
        break;
    }

    case OMX_IndexConfigCommonScale:
    case OMX_IndexConfigCommonOutputSize:
    {
        OMX_FRAMESIZETYPE *pstFrameSize = pComponentConfigStructure;

        err = checkHeader(pComponentConfigStructure, sizeof(OMX_FRAMESIZETYPE));
        if (err != OMX_ErrorNone)
        {
            DEBUG(DEB_LEV_ERR, "In %s Config Check Error<0x%x>\n", __func__, err);
            break;
        }
        nPortIndex = pstFrameSize->nPortIndex;
        omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, nPortIndex);
        if (!(omx_videosrc_port->nProperty & VSRC_PORT_SCALER))
        {
            err = OMX_ErrorBadParameter;
            DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR>[%ld] Not correct nPortIndex\r\n", nPortIndex);
            break;
        }
        if (pstFrameSize->nWidth * pstFrameSize->nHeight >
            omx_videosrc_port->sPortParam.format.video.nFrameWidth * omx_videosrc_port->sPortParam.format.video.nFrameHeight)
        {
            err = OMX_ErrorBadParameter;
            DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR>[%ld] outputsize (%ld x %ld) -> (%ld x %ld)\r\n", nPortIndex,
                omx_videosrc_port->sPortParam.format.video.nFrameWidth, omx_videosrc_port->sPortParam.format.video.nFrameHeight, pstFrameSize->nWidth, pstFrameSize->nHeight);
            break;
        }
        DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC>[%ld] outputsize (%d x %d) -> (%ld x %ld)\r\n", nPortIndex,
            omx_videosrc_port->stDmaOutBufCfg.u16Width, omx_videosrc_port->stDmaOutBufCfg.u16Height, pstFrameSize->nWidth, pstFrameSize->nHeight);
        err = omx_config_outputsize(omx_videosrc_Private, nPortIndex, pstFrameSize->nWidth, pstFrameSize->nHeight);
        if (err != OMX_ErrorNone)
            break;

        OMX_GOP_UpdateSCLConfig(openmaxStandComp);
        hGopInfo = &omx_videosrc_Private->stOmxGopInfo[omx_videosrc_port->stDmaOutBufCfg.u32DeviceId];
        if (hGopInfo->bInitGOP == OMX_TRUE && hGopInfo->bEnableGOP == OMX_TRUE)
        {
            videosrc_set_gwin(hGopInfo, omx_videosrc_port);
            DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC>[%ld] GWin (%d x %d)\r\n", nPortIndex, omx_videosrc_port->stDmaOutBufCfg.u16Width, omx_videosrc_port->stDmaOutBufCfg.u16Height);
        }
        break;
    }

    case OMX_IndexConfigCommonInputCrop:
    case OMX_IndexConfigCommonDigitalZoom:
    case OMX_IndexConfigCommonExclusionRect:
    {
        OMX_CONFIG_RECTTYPE *pstRect = pComponentConfigStructure;
        OMX_U8 i;

        err = checkHeader(pComponentConfigStructure, sizeof(OMX_CONFIG_RECTTYPE));
        if (err != OMX_ErrorNone)
        {
            DEBUG(DEB_LEV_ERR, "In %s Config Check Error<0x%x>\n", __func__, err);
            break;
        }
        nPortIndex = pstRect->nPortIndex;
        omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, nPortIndex);
        DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC>[%ld] nLeft<%ld> nTop<%ld> nWidth<%ld> nHeight<%ld>\r\n", nPortIndex, pstRect->nLeft, pstRect->nTop, pstRect->nWidth, pstRect->nHeight);
        if (!(omx_videosrc_port->nProperty & (VSRC_PORT_SCALER | VSRC_PORT_COPY)))
            break;

        if (omx_videosrc_port->nProperty & VSRC_PORT_COPY)
        {
            if (omx_videosrc_port->nProperty & VSRC_PORT_SHRINK)
                break;
            if (pstRect->nWidth * pstRect->nHeight > omx_videosrc_port->sPortParam.format.video.nFrameWidth * omx_videosrc_port->sPortParam.format.video.nFrameHeight)
                return OMX_ErrorBadPortIndex;
            pthread_mutex_lock(&omx_videosrc_port->data_mutex);
            omx_videosrc_port->stDmaOutBufCfg.u16X = pstRect->nLeft;
            omx_videosrc_port->stDmaOutBufCfg.u16Y = pstRect->nTop;
            omx_videosrc_port->stDmaOutBufCfg.u16Width = pstRect->nWidth;
            omx_videosrc_port->stDmaOutBufCfg.u16Height = pstRect->nHeight;
            pthread_mutex_unlock(&omx_videosrc_port->data_mutex);
            break;
        }

        if (omx_videosrc_port->stDmaOutBufCfg.u32DeviceId != 0)
        {
            err = OMX_ErrorBadPortIndex;
            DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "%s (line %d) invalid port index <%ld> \r\n", __func__, __LINE__, nPortIndex);
            break;
        }
        err = CheckSupportedInputCropWindow(pstRect, omx_videosrc_port->pstOmxHvspScale);
        if (err != OMX_ErrorNone)
        {
            DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "%s (line %d) CheckSupportedInputCropWindow failed! \r\n", __func__, __LINE__);
            break;
        }
        for (i = 0; i < nPortsCount; i++)
        {
            if (isPortAttemptingDisabled(omx_videosrc_Private->ports[i]) == OMX_FALSE)
                set_var_frame_drop_count(omx_videosrc_Private, i, 0);
        }
        err = omx_proc_config_digitalzoom(omx_videosrc_Private, nPortIndex, pstRect);
        OMX_GOP_UpdateSCLConfig(openmaxStandComp);
        break;
    }

    case OMX_IndexConfigCommonRotate:
    {
        OMX_CONFIG_ROTATIONTYPE *pstRotateType = pComponentConfigStructure;
        OMX_FRAMESIZETYPE *pstSensorSize = &omx_videosrc_Private->sCamSensorMode.sFrameSize;
        OMX_VIDEOSRC_HVSP_INPUT_TYPE *pstInput = &omx_videosrc_Private->stOmxHvspInput[0];
        OMX_VIDEOSRC_HVSP_SCALE_TYPE *pstScale = &omx_videosrc_Private->stOmxHvspScale[0];

        omx_videosrc_Private->nRotationDegree = pstRotateType->nRotation;
        if (pstInput->eOmxVideoInput != OMX_VIDEO_SOURCE_ISP || omx_videosrc_Private->bIsCameraReady != OMX_TRUE)
            break;
        err = omx_camera_get_resolution(0, &pstSensorSize->nWidth, &pstSensorSize->nHeight, NULL);
        if (err != OMX_ErrorNone)
        {
            DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR> retrieve camera resolution failed with err<0x%x> \r\n", err);
            break;
        }
        DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC>[%ld] rotate<%ld> ISP output(%ld x %ld)\n", pstRotateType->nPortIndex,
            omx_videosrc_Private->nRotationDegree, pstSensorSize->nWidth, pstSensorSize->nHeight);
        pstInput->stCaptureWin.u16Width = pstSensorSize->nWidth;
        pstInput->stCaptureWin.u16Height = pstSensorSize->nHeight;
        pstScale->u16CapWidth = pstInput->stCaptureWin.u16Width;
        pstScale->u16CapHeight = pstInput->stCaptureWin.u16Height;
        if (pstScale->bCropEn == 0)
        {
            pstScale->stCropWin.u16Width = pstInput->stCaptureWin.u16Width;
            pstScale->stCropWin.u16Height = pstInput->stCaptureWin.u16Height;
        }
        DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC> HVSP[0] cropWin(%d x %d) scale(%d x %d -> %d x %d)\n", pstScale->stCropWin.u16Width, pstScale->stCropWin.u16Height,
            pstScale->u16CapWidth, pstScale->u16CapHeight, pstScale->u16DispWidth, pstScale->u16DispHeight);
        if (omx_videosrc_Private->state == OMX_StateExecuting)
            err = omx_set_hvsp_scale(omx_videosrc_Private->hDevScaler[0], pstScale);
        break;
    }

    case OMX_IndexConfigCommonColorFormatConversion:
        return MS_CAM_SetColorFormatConversion(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonColorEnhancement:
        return MS_CAM_SetColorEnhancement((void *)&((OMX_CONFIG_COLORENHANCEMENTTYPE *)pComponentConfigStructure)->nCustomizedU);
    case OMX_IndexConfigCommonFrameStabilisation:
        return MS_CAM_SetFrameStabilisation(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonMirror:
        return MS_CAM_SetMirror(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonWhiteBalance:
        return MS_CAM_SetWhiteBalance(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonExposure:
        return MS_CAM_SetExposure(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonExposureValue:
    {
        OMX_CONFIG_EXPOSUREVALUETYPE *pstExposureValueType = pComponentConfigStructure;
        MS_CAM_EXPOSUREVALUETYPE stExposureValue;

        stExposureValue.nAeMode = pstExposureValueType->nAeMode;
        stExposureValue.eMetering = (MS_METERINGTYPE)pstExposureValueType->eMetering;
        stExposureValue.xEVCompensation = pstExposureValueType->xEVCompensation;
        stExposureValue.nApertureFNumber = pstExposureValueType->nApertureFNumber;
        stExposureValue.nShutterSpeedUsec = pstExposureValueType->nShutterSpeedUsec;
        stExposureValue.nSensitivity = pstExposureValueType->nSensitivity;
        return MS_CAM_SetExposureValue(&stExposureValue);
    }
    case OMX_IndexConfigCommonContrast:
        return MS_CAM_SetContrast(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonBrightness:
        return MS_CAM_SetBrightness(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonGamma:
        return MS_CAM_SetGamma(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonGammaLUT:
        return MS_CAM_SetGammaLUT(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonSaturation:
        return MS_CAM_SetSaturation(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonLightness:
        return MS_CAM_SetLightness(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonDithering:
        return MS_CAM_SetDithering(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonFocusRegion:
        return MS_CAM_SetFocusRegion(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonFocusStatus:
        return MS_CAM_SetFocusStatus(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonSharpness:
        return MS_CAM_SetSharpness(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonAWBAttr:
        return MS_CAM_SetAwbAttr(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonMWBAttr:
        return MS_CAM_SetMwbAttr(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonFlicker:
        return MS_CAM_SetFlicker(*(MS_FLICKER_TYPE *)CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonColorTone:
        return MS_SetColorTone(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonRGBMatrix:
        return MS_SetRGBmatrix(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonFalseColor:
        return MS_SetFalseColor(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonCrossTalk:
        return MS_SetCrossTalk(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonDynamicDP:
        return MS_SetDynamicDP(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonOBC:
        return MS_SetOBC(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonDeFog:
        return MS_CAM_SetDefog(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonWBAttr:
        return MS_CAM_ISP_SetWBAttr(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonAWBexAttr:
        return MS_CAM_ISP_SetWBAttrEx(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonExpAttr:
        return MS_CAM_ISP_SetExposureAttr(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonDRC:
        return MS_CAM_SetDRC(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommon3DNR:
        return MS_SetNR3D(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommon2DNR:
        return MS_SetNR2D(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonCSA:
        return MS_SetCSA(CONFIG_DATA(pComponentConfigStructure));

    case OMX_IndexConfigCameraTuningCommand:
    {
        OMX_VIDEOSRC_CAMERA_TUNING_CONFIG *pstCameraTuning = pComponentConfigStructure;

        pstCameraTuning->nCmdError = cameraCommandDispatcher(pstCameraTuning->nCommand, pstCameraTuning->pvCmdBuffer, pstCameraTuning->pu32Length);
        DEBUG(DEB_LEV_ERR, " Cmd 0x%lx  len %ld  error 0x%lx \r\n", pstCameraTuning->nCommand, *pstCameraTuning->pu32Length, pstCameraTuning->nCmdError);
        break;
    }

    case OMX_IndexConfigGopInit:
    {
        OMX_U32 nWidth, nHeight;

        pstGop = pComponentConfigStructure;
        omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, pstGop->nPortIndex);
        hGopInfo = videosrc_get_gop(omx_videosrc_Private, omx_videosrc_port->stDmaOutBufCfg.u32DeviceId, &strDevice);
        nWidth = ALIGN_UP(omx_videosrc_port->sPortParam.format.video.nFrameWidth, 32);
        nHeight = ALIGN_UP(omx_videosrc_port->sPortParam.format.video.nFrameHeight, 32);
        if (nWidth < omx_videosrc_port->stDmaOutBufCfg.u16Width || nHeight < omx_videosrc_port->stDmaOutBufCfg.u16Height)
        {
            nWidth = ALIGN_UP(omx_videosrc_port->stDmaOutBufCfg.u16Width, 32);
            nHeight = ALIGN_UP(omx_videosrc_port->stDmaOutBufCfg.u16Height, 32);
        }
        err = OMX_GOP_Init(hGopInfo, strDevice, 2, nWidth, nHeight);
        if (err != OMX_ErrorNone)
            break;
        OMX_GOP_SetConfig(hGopInfo, pstGop);
        OMX_GOP_UpdateSCLConfig(openmaxStandComp);
        videosrc_set_gwin(hGopInfo, omx_videosrc_port);
        DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC>[%ld] GWin (%d x %d)\r\n", pstGop->nPortIndex, omx_videosrc_port->stDmaOutBufCfg.u16Width, omx_videosrc_port->stDmaOutBufCfg.u16Height);
        break;
    }

    case OMX_IndexConfigGopDeinit:
    case OMX_IndexConfigGopFrameBuffer:
    case OMX_IndexConfigGopAlpha:
    case OMX_IndexConfigGopColorKeyIndex:
    case OMX_IndexConfigGopPalette:
    case OMX_IndexConfigGopEnableInvColor:
    case OMX_IndexConfigGopInvColorThreshold:
        pstGop = pComponentConfigStructure;
        omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, pstGop->nPortIndex);
        hGopInfo = videosrc_get_gop(omx_videosrc_Private, omx_videosrc_port->stDmaOutBufCfg.u32DeviceId, &strDevice);
        if ((int)nIndex == OMX_IndexConfigGopDeinit)
        {
            err = OMX_GOP_Deinit(hGopInfo);
            break;
        }
        if (hGopInfo->bInitGOP != OMX_TRUE || hGopInfo->bEnableGOP != OMX_TRUE)
            return OMX_ErrorUndefined;

        switch ((int)nIndex)
        {
        case OMX_IndexConfigGopFrameBuffer:
            err = OMX_GOP_SetFBforPort(hGopInfo, pstGop->hFrameBufferInfo, pstGop->nPortIndex);
            if (err != OMX_ErrorNone)
                break;
            if (ioctl(omx_videosrc_Private->hDevMsys, IOCTL_MSYS_FLUSH_MEMORY, 1) != 0)
                DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR>[%ld] IOCTL_SYS_FLUSH_MEMORY failed\n", pstGop->nPortIndex);
            err = OMX_GOP_PanDisplay(hGopInfo, pstGop->hFrameBufferInfo);
            break;
        case OMX_IndexConfigGopAlpha:
            err = OMX_GOP_SetAlpha(hGopInfo, pstGop->hAlphaConfig);
            break;
        case OMX_IndexConfigGopColorKeyIndex:
            break;
        case OMX_IndexConfigGopPalette:
            OMX_GOP_SetPaletteEntry(hGopInfo, pstGop->hPaletteEntry);
            /* fall through */
        case OMX_IndexConfigGopEnableInvColor:
            err = OMX_GOP_SetEnableInvColor(hGopInfo, pstGop->bEnableInvColor);
            OMX_GOP_UpdateSCLConfig(openmaxStandComp);
            break;
        case OMX_IndexConfigGopInvColorThreshold:
            err = OMX_GOP_SetInvColorLevel(hGopInfo, pstGop->InvColorThreshold);
            break;
        default:
            err = OMX_ErrorUnsupportedIndex;
            break;
        }
        break;

    default:
        return omx_base_component_SetConfig(hComponent, nIndex, pComponentConfigStructure);
    }

    DEBUG(VSRC_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s for component %p\n", __func__, hComponent);
    return err;
}

OMX_ERRORTYPE omx_videosrc_component_GetConfig(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nIndex, OMX_PTR pComponentConfigStructure)
{
    OMX_COMPONENTTYPE *openmaxStandComp = hComponent;
    omx_videosrc_component_PrivateType *omx_videosrc_Private = openmaxStandComp->pComponentPrivate;
    OMX_PARAM_SENSORMODETYPE *pstSensorMode = &omx_videosrc_Private->sCamSensorMode;
    omx_videosrc_PortType *omx_videosrc_port;
    OMX_CONFIG_GOP *pstGop;
    OMX_GOP_INFO *hGopInfo;
    OMX_STRING strDevice;
    OMX_ERRORTYPE err = OMX_ErrorNone;

    if (pComponentConfigStructure == NULL)
        return OMX_ErrorBadParameter;

    DEBUG(DEB_LEV_FUNCTION_NAME, "In %s for component %p\n", __func__, hComponent);
    DEBUG(DEB_LEV_FULL_SEQ, "   Getting Config %i\n", nIndex);

    switch ((int)nIndex)
    {
    case OMX_IndexConfigVideoFramerate:
    {
        OMX_CONFIG_FRAMERATETYPE *pstFramerate = pComponentConfigStructure;

        if (pstSensorMode->nFrameRate == 0)
        {
            err = omx_camera_open(&omx_videosrc_Private->bIsCameraReady, 0);
            if (err != OMX_ErrorNone)
            {
                DEBUG(DEB_LEV_ERR, "omx_camera_open failed ! err 0x%x \r\n", err);
                break;
            }
            err = omx_camera_get_resolution(0, &pstSensorMode->sFrameSize.nWidth, &pstSensorMode->sFrameSize.nHeight, (OMX_U16 *)&pstSensorMode->nFrameRate);
            if (err != OMX_ErrorNone)
            {
                DEBUG(DEB_LEV_ERR, "omx_camera_get_resolution failed ! err 0x%x \r\n", err);
                break;
            }
        }
        pstFramerate->xEncodeFramerate = pstSensorMode->nFrameRate << 16;
        break;
    }

    case OMX_IndexConfigCapturing:
    {
        OMX_CONFIG_BOOLEANTYPE *pstbool = pComponentConfigStructure;

        omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, 3);
        pthread_mutex_lock(&omx_videosrc_port->data_mutex);
        pstbool->bEnabled = stCameraCtrl.bCapturing;
        pthread_mutex_unlock(&omx_videosrc_port->data_mutex);
        break;
    }

    case OMX_IndexConfigCommonSensorRawSize:
    {
        OMX_CONFIG_SENSORRAWSIZE *pstRawSize = pComponentConfigStructure;
        OMX_U32 nRawSize = 0;

        if (pstSensorMode->sFrameSize.nWidth * pstSensorMode->sFrameSize.nHeight == 0)
        {
            err = omx_camera_open(&omx_videosrc_Private->bIsCameraReady, pstSensorMode->nFrameRate);
            if (err != OMX_ErrorNone)
            {
                DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "omx_camera_open failed ! err 0x%x \r\n", err);
                break;
            }
            err = omx_camera_get_resolution(0, &pstSensorMode->sFrameSize.nWidth, &pstSensorMode->sFrameSize.nHeight, NULL);
            if (err != OMX_ErrorNone)
            {
                DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "omx_camera_get_resolution failed ! err 0x%x \r\n", err);
                break;
            }
        }
        err = omx_camera_get_rawsize(pstRawSize->eColorFormat, &nRawSize);
        if (err != OMX_ErrorNone)
        {
            DEBUG(DEB_LEV_ERR, "omx_camera_get_rawsize failed ! err 0x%x \r\n", err);
            break;
        }
        DEBUG(DEB_LEV_PARAMS, "<VSRC> nRawSize<%ld> (%ld x %ld) \r\n", nRawSize, pstSensorMode->sFrameSize.nWidth, pstSensorMode->sFrameSize.nHeight);
        memset(&pstRawSize->sFrameSize, 0, sizeof(pstRawSize->sFrameSize));
        setHeader(&pstRawSize->sFrameSize, sizeof(pstRawSize->sFrameSize));
        pstRawSize->sFrameSize.nWidth = pstSensorMode->sFrameSize.nWidth;
        pstRawSize->sFrameSize.nHeight = pstSensorMode->sFrameSize.nHeight;
        pstRawSize->sFrameSize.nSize = nRawSize;
        break;
    }

    case OMX_IndexConfigVideoDropFrameCount:
    {
        OMX_CONFIG_DROPFRAME *pstDropFrame = pComponentConfigStructure;

        pstDropFrame->nDropFrameCount = VSRC_PORT(omx_videosrc_Private, pstDropFrame->nPortIndex)->nDropFrameCount;
        break;
    }

    case OMX_IndexConfigCameraTuningCommand:
    {
        OMX_VIDEOSRC_CAMERA_TUNING_CONFIG *pstCameraTuning = pComponentConfigStructure;

        pstCameraTuning->nCmdError = cameraCommandDispatcher(pstCameraTuning->nCommand, pstCameraTuning->pvCmdBuffer, pstCameraTuning->pu32Length);
        break;
    }

    case OMX_IndexConfigCommonScale:
    case OMX_IndexConfigCommonOutputSize:
    {
        OMX_FRAMESIZETYPE *pstFrameSize = pComponentConfigStructure;

        omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, pstFrameSize->nPortIndex);
        pstFrameSize->nWidth = omx_videosrc_port->stDmaOutBufCfg.u16Width;
        pstFrameSize->nHeight = omx_videosrc_port->stDmaOutBufCfg.u16Height;
        break;
    }

    case OMX_IndexConfigCommonInputCrop:
    case OMX_IndexConfigCommonDigitalZoom:
    case OMX_IndexConfigCommonExclusionRect:
    {
        OMX_CONFIG_RECTTYPE *pstRect = pComponentConfigStructure;

        if (pstRect->nPortIndex != 0)
            return OMX_ErrorBadPortIndex;
        pstRect->nLeft = omx_videosrc_Private->stOmxHvspScale[0].stCropWin.u16X;
        pstRect->nTop = omx_videosrc_Private->stOmxHvspScale[0].stCropWin.u16Y;
        pstRect->nWidth = omx_videosrc_Private->stOmxHvspScale[0].stCropWin.u16Width;
        pstRect->nHeight = omx_videosrc_Private->stOmxHvspScale[0].stCropWin.u16Height;
        break;
    }

    case OMX_IndexConfigCommonRotate:
        ((OMX_CONFIG_ROTATIONTYPE *)pComponentConfigStructure)->nRotation = omx_videosrc_Private->nRotationDegree;
        break;

    case OMX_IndexConfigCommonColorFormatConversion:
        return MS_CAM_GetColorFormatConversion(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonColorEnhancement:
        return MS_CAM_GetColorEnhancement((void *)&((OMX_CONFIG_COLORENHANCEMENTTYPE *)pComponentConfigStructure)->nCustomizedU);
    case OMX_IndexConfigCommonFrameStabilisation:
        return MS_CAM_GetFrameStabilisation(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonMirror:
        return MS_CAM_GetMirror(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonWhiteBalance:
        return MS_CAM_GetWhiteBalance(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonExposure:
        return MS_CAM_GetExposure(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonExposureValue:
    {
        OMX_CONFIG_EXPOSUREVALUETYPE *pstExposureValueType = pComponentConfigStructure;
        MS_CAM_EXPOSUREVALUETYPE stExposureValue = { 0 };

        err = MS_CAM_GetExposureValue(&stExposureValue);
        pstExposureValueType->nAeMode = stExposureValue.nAeMode;
        pstExposureValueType->eMetering = (OMX_METERINGTYPE)stExposureValue.eMetering;
        pstExposureValueType->xEVCompensation = stExposureValue.xEVCompensation;
        pstExposureValueType->nApertureFNumber = stExposureValue.nApertureFNumber;
        pstExposureValueType->nShutterSpeedUsec = stExposureValue.nShutterSpeedUsec;
        pstExposureValueType->nSensitivity = stExposureValue.nSensitivity;
        return err;
    }
    case OMX_IndexConfigCommonContrast:
        return MS_CAM_GetContrast(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonBrightness:
        return MS_CAM_GetBrightness(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonGamma:
        return MS_CAM_GetGamma(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonGammaLUT:
        return MS_CAM_GetGammaLUT(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonSaturation:
        return MS_CAM_GetSaturation(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonLightness:
        return MS_CAM_GetLightness(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonDithering:
        return MS_CAM_GetDithering(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonFocusRegion:
        return MS_CAM_GetFocusRegion(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonFocusStatus:
        return MS_CAM_GetFocusStatus(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonSharpness:
        return MS_CAM_GetSharpness(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonAWBAttr:
        return MS_CAM_GetAwbAttr(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonMWBAttr:
        return MS_CAM_GetMwbAttr(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonFlicker:
        return MS_CAM_GetFlicker(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonColorTone:
        return MS_GetColorTone(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonRGBMatrix:
        return MS_GetRGBmatrix(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonFalseColor:
        return MS_GetFalseColor(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonCrossTalk:
        return MS_GetCrossTalk(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonDynamicDP:
        return MS_GetDynamicDP(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonOBC:
        return MS_GetOBC(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonDeFog:
        return MS_CAM_GetDefog(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonSensorID:
        return MS_CAM_GetSensorID(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonWBAttr:
        return MS_CAM_ISP_GetWBAttr(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonAWBexAttr:
        return MS_CAM_ISP_GetWBAttrEx(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonQueryAWBAttr:
        return MS_CAM_ISP_QueryWBInfo(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonExpAttr:
        return MS_CAM_ISP_GetExposureAttr(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonQueryExpAttr:
        return MS_CAM_ISP_QueryExposureInfo(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonDRC:
        return MS_CAM_GetDRC(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommon3DNR:
        return MS_GetNR3D(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommon2DNR:
        return MS_GetNR2D(CONFIG_DATA(pComponentConfigStructure));
    case OMX_IndexConfigCommonCSA:
        return MS_GetCSA(CONFIG_DATA(pComponentConfigStructure));

    case OMX_IndexConfigGopInit:
    case OMX_IndexConfigGopVScreenInfo:
    case OMX_IndexConfigGopFrameBuffer:
    case OMX_IndexConfigGopAlpha:
    case OMX_IndexConfigGopColorKeyIndex:
    case OMX_IndexConfigGopPalette:
    case OMX_IndexConfigGopEnableInvColor:
    case OMX_IndexConfigGopSCLConfig:
        pstGop = pComponentConfigStructure;
        omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, pstGop->nPortIndex);
        hGopInfo = videosrc_get_gop(omx_videosrc_Private, omx_videosrc_port->stDmaOutBufCfg.u32DeviceId, &strDevice);
        if ((int)nIndex == OMX_IndexConfigGopInit)
        {
            pstGop->bInitGOP = hGopInfo->bInitGOP;
            break;
        }
        if (hGopInfo->bInitGOP != OMX_TRUE)
            break;

        switch ((int)nIndex)
        {
        case OMX_IndexConfigGopVScreenInfo:
            err = OMX_GOP_GetVScreenInfo(hGopInfo, pstGop->hVScreenInfo);
            if (err != OMX_ErrorNone)
                break;
            pstGop->hVScreenInfo->xres = omx_videosrc_port->stDmaOutBufCfg.u16Width;
            pstGop->hVScreenInfo->yres = omx_videosrc_port->stDmaOutBufCfg.u16Height;
            pstGop->nFrameBufferPitch = hGopInfo->VScreenInfo.xres;
            DEBUG(VSRC_MESSAGES | DEB_LEV_PARAMS, "<VSRC>[%ld] VScreenInfo (%d x %d @ %ld)\r\n", pstGop->nPortIndex,
                pstGop->hVScreenInfo->xres, pstGop->hVScreenInfo->yres, pstGop->nFrameBufferPitch);
            break;
        case OMX_IndexConfigGopFrameBuffer:
            err = OMX_GOP_GetFBforPort(hGopInfo, &pstGop->hFrameBufferInfo, pstGop->nPortIndex);
            break;
        case OMX_IndexConfigGopAlpha:
            err = OMX_GOP_GetAlpha(hGopInfo, pstGop->hAlphaConfig);
            break;
        case OMX_IndexConfigGopColorKeyIndex:
            err = OMX_GOP_GetColorKeyIndex(hGopInfo, pstGop->hColorKeyIndexConfig);
            break;
        case OMX_IndexConfigGopPalette:
            err = OMX_GOP_GetPaletteEntry(hGopInfo, &pstGop->hPaletteEntry);
            break;
        case OMX_IndexConfigGopEnableInvColor:
            pstGop->bEnableInvColor = hGopInfo->bEnableInvColor;
            break;
        case OMX_IndexConfigGopSCLConfig:
        {
            OMX_VIDEOSRC_HVSP_SCALE_TYPE *pstScale = &omx_videosrc_Private->stOmxHvspScale[0];

            pstGop->hSCLConfig->bCropEn = pstScale->bCropEn;
            pstGop->hSCLConfig->u32CropXstart = pstScale->stCropWin.u16X;
            pstGop->hSCLConfig->u32CropXend = pstScale->stCropWin.u16X + pstScale->stCropWin.u16Width;
            pstGop->hSCLConfig->u32CropYstart = pstScale->stCropWin.u16Y;
            pstGop->hSCLConfig->u32CropYend = pstScale->stCropWin.u16Y + pstScale->stCropWin.u16Height;
            break;
        }
        default:
            err = OMX_ErrorUnsupportedIndex;
            break;
        }
        break;

    default:
        return omx_base_component_GetConfig(hComponent, nIndex, pComponentConfigStructure);
    }

    DEBUG(DEB_LEV_FUNCTION_NAME, "Out of %s for component %p\n", __func__, hComponent);
    return err;
}

static void videosrc_port_reset_timestamps(omx_videosrc_PortType *omx_videosrc_port)
{
    omx_videosrc_port->nTimeStampPrevious = 0;
    omx_videosrc_port->nPropPrevTimeStamp = 0;
    omx_videosrc_port->nPropDiffCount = 0;
}

static void videosrc_port_stop(omx_videosrc_component_PrivateType *omx_videosrc_Private, omx_videosrc_PortType *omx_videosrc_port)
{
    tsem_reset(omx_videosrc_port->pDipTrigSem);
    if (omx_videosrc_port->sPortParam.bEnabled == OMX_TRUE &&
        omx_camera_is_sensor_debugging_image(omx_videosrc_port->stDmaOutBufCfg.eColor) == OMX_FALSE &&
        !(omx_videosrc_port->nProperty & VSRC_PORT_COPY))
        omx_set_scldma_trig(omx_videosrc_Private->hDevDip[omx_videosrc_port->stDmaOutBufCfg.u32DeviceId], OMX_FALSE, omx_videosrc_port->stDmaOutBufCfg.eMemType);

    if (VSRC_IS_COPY_PORT(omx_videosrc_port))
        pthread_mutex_lock(&omx_videosrc_port->data_mutex);
}

static void videosrc_port_prepare(omx_videosrc_component_PrivateType *omx_videosrc_Private, omx_videosrc_PortType *omx_videosrc_port, OMX_U32 nPortIndex)
{
    if ((omx_videosrc_port->nProperty & VSRC_PORT_FPS_CONTROL) && omx_videosrc_port->pstFrameRateCountCtx == NULL)
    {
        omx_videosrc_port->pstFrameRateCountCtx = calloc(1, sizeof(FramerateCounterCtx));
        if (omx_videosrc_port->pstFrameRateCountCtx)
        {
            InitFpsCounter(omx_videosrc_port->pstFrameRateCountCtx, &omx_videosrc_port->stTargetFramerate);
            sprintf(omx_videosrc_port->pstFrameRateCountCtx->portName, "<VSRC>[%ld]", nPortIndex);
        }
    }

    if (omx_videosrc_port->hTunneledComponent == NULL && omx_videosrc_port->pstFrameRateCountCtx)
    {
        DeInitFpsCounter(omx_videosrc_port->pstFrameRateCountCtx);
        free(omx_videosrc_port->pstFrameRateCountCtx);
        omx_videosrc_port->pstFrameRateCountCtx = NULL;
    }
}

/* Buffers that came before the port was ready: nothing else starts the DMA for these. Who
   takes the semaphore starts it, so a buffer that comes now does not start it twice. */
static void videosrc_port_start_queued(omx_videosrc_component_PrivateType *omx_videosrc_Private, omx_videosrc_PortType *omx_videosrc_port)
{
    if (omx_videosrc_port->sPortParam.eDomain == OMX_PortDomainVideo && omx_videosrc_port->stDmaOutBufCfg.u16BufMd == BUFFMD_SINGLE &&
        getquenelem(omx_videosrc_port->pProcessedBufferQueue) > 0 && tsem_semval(omx_videosrc_port->pDipTrigSem) != 0 &&
        tsem_timed_down(omx_videosrc_port->pDipTrigSem, 1) == 0)
        videosrc_do_trigger_SCLDMA(omx_videosrc_Private, omx_videosrc_port->pProcessedBufferQueue->first->data);
}

OMX_ERRORTYPE omx_videosrc_component_MessageHandler(OMX_COMPONENTTYPE *openmaxStandComp, internalRequestMessageType *message)
{
    omx_videosrc_component_PrivateType *omx_videosrc_Private = openmaxStandComp->pComponentPrivate;
    OMX_U32 nPortsCount = VSRC_PORTS(omx_videosrc_Private);
    OMX_STATETYPE lastState = omx_videosrc_Private->state;
    OMX_VIDEOSRC_HVSP_SCALE_TYPE *pstScale;
    omx_videosrc_PortType *omx_videosrc_port = NULL;
    OMX_U32 nPortIndex;
    OMX_ERRORTYPE err;

    DEBUG(DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    if (message->messageType == OMX_CommandStateSet)
    {
        if (message->messageParam == OMX_StateExecuting && omx_videosrc_Private->state == OMX_StateIdle)
        {
            err = omx_videosrc_component_Init(openmaxStandComp);
            if (err != OMX_ErrorNone)
            {
                DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR> Video Source Init Failed with Error<0x%x>\n", err);
                return err;
            }
        }
        else if ((OMX_U32)message->messageParam <= OMX_StateIdle && omx_videosrc_Private->state == OMX_StateExecuting)
        {
            err = omx_videosrc_component_Deinit(openmaxStandComp);
            if (err != OMX_ErrorNone)
            {
                DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR> Video Source DeInit Failed with Error<0x%x>\n", err);
                return err;
            }
        }
    }
    else if (message->messageType == OMX_CommandPortEnable)
    {
        nPortIndex = message->messageParam;
        if (nPortIndex < VSRC_PORT_NUM)
        {
            omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, nPortIndex);
            videosrc_port_prepare(omx_videosrc_Private, omx_videosrc_port, nPortIndex);
            if (omx_videosrc_port->nProperty & VSRC_PORT_SCALER)
            {
                pstScale = omx_videosrc_port->pstOmxHvspScale;
                DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC>[%ld] hvsp cropWin(%d x %d) scale(%d x %d -> %d x %d)\n", nPortIndex, pstScale->stCropWin.u16Width, pstScale->stCropWin.u16Height,
                    pstScale->u16CapWidth, pstScale->u16CapHeight, pstScale->u16DispWidth, pstScale->u16DispHeight);
                omx_init_hvsp_scale(omx_videosrc_Private->hDevScaler[omx_videosrc_port->stDmaOutBufCfg.u32DeviceId], pstScale);
                if (omx_videosrc_port->stDmaOutBufCfg.u32DeviceId == 0)
                {
                    pstScale = &omx_videosrc_Private->stOmxHvspScale[1];
                    omx_videosrc_Private->stOmxHvspInput[1].stCaptureWin.u16Width = omx_videosrc_Private->stOmxHvspOutput[0].stDisplayWin.u16Width;
                    omx_videosrc_Private->stOmxHvspInput[1].stCaptureWin.u16Height = omx_videosrc_Private->stOmxHvspOutput[0].stDisplayWin.u16Height;
                    pstScale->u16CapWidth = omx_videosrc_Private->stOmxHvspInput[1].stCaptureWin.u16Width;
                    pstScale->u16CapHeight = omx_videosrc_Private->stOmxHvspInput[1].stCaptureWin.u16Height;
                    pstScale->stCropWin.u16Width = pstScale->u16CapWidth;
                    pstScale->stCropWin.u16Height = pstScale->u16CapHeight;
                    DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC> HVSP[1] cropWin(%d x %d) scale(%d x %d -> %d x %d)\n", pstScale->stCropWin.u16Width, pstScale->stCropWin.u16Height,
                        pstScale->u16CapWidth, pstScale->u16CapHeight, pstScale->u16DispWidth, pstScale->u16DispHeight);
                    omx_init_hvsp_scale(omx_videosrc_Private->hDevScaler[1], pstScale);
                }
            }
        }
        else
        {
            for (nPortIndex = 0; nPortIndex < nPortsCount; nPortIndex++)
            {
                omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, nPortIndex);
                videosrc_port_prepare(omx_videosrc_Private, omx_videosrc_port, nPortIndex);
                if (omx_videosrc_port->nProperty & VSRC_PORT_SCALER)
                {
                    pstScale = omx_videosrc_port->pstOmxHvspScale;
                    DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC>[%ld] hvsp cropWin(%d x %d) scale(%d x %d -> %d x %d)\n", nPortIndex, pstScale->stCropWin.u16Width, pstScale->stCropWin.u16Height,
                        pstScale->u16CapWidth, pstScale->u16CapHeight, pstScale->u16DispWidth, pstScale->u16DispHeight);
                    omx_init_hvsp_scale(omx_videosrc_Private->hDevScaler[omx_videosrc_port->stDmaOutBufCfg.u32DeviceId], pstScale);
                    if (omx_videosrc_port->stDmaOutBufCfg.u32DeviceId == 0)
                    {
                        pstScale = &omx_videosrc_Private->stOmxHvspScale[1];
                        omx_videosrc_Private->stOmxHvspInput[1].stCaptureWin.u16Width = omx_videosrc_Private->stOmxHvspOutput[0].stDisplayWin.u16Width;
                        omx_videosrc_Private->stOmxHvspInput[1].stCaptureWin.u16Height = omx_videosrc_Private->stOmxHvspOutput[0].stDisplayWin.u16Height;
                        pstScale->u16CapWidth = omx_videosrc_Private->stOmxHvspInput[1].stCaptureWin.u16Width;
                        pstScale->u16CapHeight = omx_videosrc_Private->stOmxHvspInput[1].stCaptureWin.u16Width;
                        DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC> HVSP[1] cropWin(%d x %d) scale(%d x %d -> %d x %d)\n", pstScale->stCropWin.u16Width, pstScale->stCropWin.u16Height,
                            pstScale->u16CapWidth, pstScale->u16CapHeight, pstScale->u16DispWidth, pstScale->u16DispHeight);
                        omx_init_hvsp_scale(omx_videosrc_Private->hDevScaler[1], pstScale);
                    }
                }
            }
        }
    }
    else if (message->messageType == OMX_CommandPortDisable && omx_videosrc_Private->state == OMX_StateExecuting)
    {
        nPortIndex = message->messageParam;
        if (nPortIndex < VSRC_PORT_NUM)
        {
            omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, nPortIndex);
            videosrc_port_stop(omx_videosrc_Private, omx_videosrc_port);
        }
        else if (nPortIndex == OMX_ALL)
        {
            for (nPortIndex = 0; nPortIndex < nPortsCount; nPortIndex++)
            {
                omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, nPortIndex);
                videosrc_port_stop(omx_videosrc_Private, omx_videosrc_port);
            }
        }
    }

    err = omx_base_component_MessageHandler(openmaxStandComp, message);

    if (message->messageType == OMX_CommandStateSet)
    {
        if (err == OMX_ErrorNone)
        {
            if (omx_videosrc_Private->state == OMX_StateIdle && lastState == OMX_StateLoaded)
            {
                OMX_GOP_Reset(&omx_videosrc_Private->stOmxGopInfo[0], "/dev/graphics/fb0", 2);
                OMX_GOP_Reset(&omx_videosrc_Private->stOmxGopInfo[1], "/dev/graphics/fb1", 2);
                omx_videosrc_Private->pollBufferMgmtThreadID = pthread_create(&omx_videosrc_Private->pollBufferMgmtThread, NULL, omx_videosrc_poll_BufferMgmtFunction, openmaxStandComp);
                if (omx_videosrc_Private->pollBufferMgmtThreadID < 0)
                    DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "[VSRC_ERR] create thread omx_videosrc_poll_BufferMgmtFunction faild! @%llu \n", _OMX_GetSystemTime(OMX_SYSTIME_MS));
                else if (omx_videosrc_Private->pollBufferMgmtThreadID == 0)
                    pthread_setname_np(omx_videosrc_Private->pollBufferMgmtThread, "VSRC_POLL_BUF");
            }
            if (omx_videosrc_Private->state < OMX_StateIdle)
            {
                if (omx_videosrc_Private->pollBufferMgmtThreadID == 0)
                {
                    DEBUG(VSRC_MESSAGES | DEB_LEV_PARAMS, "[VSRC] Signal poll Buffer Management thread to exit+\n");
                    pthread_join(omx_videosrc_Private->pollBufferMgmtThread, NULL);
                    omx_videosrc_Private->pollBufferMgmtThreadID = -1;
                    DEBUG(VSRC_MESSAGES | DEB_LEV_PARAMS, "[VSRC] Signal poll Buffer Management thread to exit-\n");
                }
                OMX_GOP_Deinit(&omx_videosrc_Private->stOmxGopInfo[0]);
                OMX_GOP_Deinit(&omx_videosrc_Private->stOmxGopInfo[1]);
            }
        }
        else
        {
            if (message->messageParam != OMX_StateExecuting || omx_videosrc_Private->state != OMX_StateIdle)
            {
                DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR> DoSetState Failed with Error<0x%x>\n", err);
                return err;
            }
            DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR> DoSetState from IDLE to EXECUTING Failed Error<0x%x>\n", err);
            err = omx_videosrc_component_Deinit(openmaxStandComp);
            if (err != OMX_ErrorNone)
            {
                DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC_ERR> Video Source Deinit Failed with Error<0x%x>\n", err);
                return err;
            }
        }
    }
    else if (err != OMX_ErrorNone)
        return err;

    if (message->messageType == OMX_CommandPortEnable)
    {
        if (message->messageParam == OMX_ALL)
        {
            for (nPortIndex = 0; nPortIndex < nPortsCount; nPortIndex++)
            {
                omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, nPortIndex);
                videosrc_port_reset_timestamps(omx_videosrc_port);
                tsem_up(omx_videosrc_port->pDipTrigSem);
                videosrc_port_start_queued(omx_videosrc_Private, omx_videosrc_port);
                if (omx_camera_is_sensor_debugging_image(omx_videosrc_port->stDmaOutBufCfg.eColor) == OMX_FALSE &&
                    omx_videosrc_port->stDmaOutBufCfg.u16BufMd != BUFFMD_SINGLE)
                {
                    if (!(omx_videosrc_port->nProperty & VSRC_PORT_COPY))
                        videosrc_layoutBuffer2SCLDMA(omx_videosrc_Private, nPortIndex);
                    if (omx_videosrc_port->stDmaOutBufCfg.u16BufMd == BUFFMD_RING && videosrc_do_activate_SCLDMA(omx_videosrc_Private, nPortIndex) != OMX_ErrorNone)
                        return OMX_ErrorNone;
                }
                DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC>[%ld] Port has been enabled.\r\n", nPortIndex);
            }
        }
        else if (message->messageParam < VSRC_PORT_NUM)
        {
            nPortIndex = message->messageParam;
            omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, nPortIndex);
            videosrc_port_reset_timestamps(omx_videosrc_port);
            tsem_up(omx_videosrc_port->pDipTrigSem);
            videosrc_port_start_queued(omx_videosrc_Private, omx_videosrc_port);
            if (omx_camera_is_sensor_debugging_image(omx_videosrc_port->stDmaOutBufCfg.eColor) == OMX_FALSE)
            {
                if (omx_videosrc_port->stDmaOutBufCfg.u16BufMd != BUFFMD_SINGLE)
                {
                    if (!(omx_videosrc_port->nProperty & VSRC_PORT_COPY))
                        videosrc_layoutBuffer2SCLDMA(omx_videosrc_Private, nPortIndex);
                    if (omx_videosrc_port->stDmaOutBufCfg.u16BufMd == BUFFMD_RING && videosrc_do_activate_SCLDMA(omx_videosrc_Private, nPortIndex) != OMX_ErrorNone)
                        return OMX_ErrorNone;
                }
                if (!(omx_videosrc_port->nProperty & VSRC_PORT_COPY) && (omx_videosrc_Private->nExtensionProperty & VSRC_EXT_SCALERINFO))
                {
                    display_info_hvsp(nPortIndex, &omx_videosrc_Private->stOmxHvspScale[omx_videosrc_port->stDmaOutBufCfg.u32DeviceId]);
                    display_info_dma(nPortIndex, &omx_videosrc_port->stDmaOutBufCfg);
                }
            }
            DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC>[%ld] Port has been enabled.\r\n", nPortIndex);
        }
    }
    else if (message->messageType == OMX_CommandPortDisable && omx_videosrc_Private->state == OMX_StateExecuting)
    {
        nPortIndex = message->messageParam;
        if (nPortIndex < VSRC_PORT_NUM)
        {
            if (VSRC_IS_COPY_PORT(omx_videosrc_port))
                pthread_mutex_unlock(&omx_videosrc_port->data_mutex);
            DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC>[%ld] Port has been disabled.\r\n", nPortIndex);
        }
        else if (nPortIndex == OMX_ALL)
        {
            for (nPortIndex = 0; nPortIndex < nPortsCount; nPortIndex++)
            {
                if (VSRC_IS_COPY_PORT(omx_videosrc_port))
                    pthread_mutex_unlock(&omx_videosrc_port->data_mutex);
                DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC>[%ld] Port has been disabled.\r\n", nPortIndex);
            }
        }
    }

    return OMX_ErrorNone;
}

/* a black bar across the picture, one more for every buffer of the ring */
static void videosrc_draw_blackbar(OMX_BUFFERHEADERTYPE *pOutputBuffer, int nLumaStart, int nChromaStart, int nWidth)
{
    OMX_U32 i;

    for (i = nLumaStart; i < nLumaStart + nWidth * 2; i++)
        pOutputBuffer->pBuffer[i] = 0;
    for (i = nChromaStart; i < nChromaStart + nWidth; i++)
        pOutputBuffer->pBuffer[i] = 0x80;
}

void omx_videosrc_component_BufferMgmtCallback(OMX_COMPONENTTYPE *openmaxStandComp, OMX_BUFFERHEADERTYPE *pOutputBuffer)
{
    omx_videosrc_component_PrivateType *omx_videosrc_Private = openmaxStandComp->pComponentPrivate;
    omx_videosrc_PortType *omx_videosrc_port;
    OMX_BUFFERHEADERTYPE *pBufferAttached;
    OMX_VIDEOSRC_SCLDMA_BUFF_TYPE *pstDma;
    OMX_PERFLOG_ITEM *psPerfLog;
    MST_KMA *pKmaInfo;
    FrameRate stDestFrameRate = { 0, 1 };
    OMX_U32 nPortIndex, nBufIndex, nSensorFps, nSize;

    DEBUG(VSRC_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    if (omx_videosrc_Private->state != OMX_StateExecuting)
        goto exit;

    nPortIndex = pOutputBuffer->nOutputPortIndex;
    pKmaInfo = pOutputBuffer->pAppPrivate;
    omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, nPortIndex);
    if (isPortAttemptingDisabled((omx_base_PortType *)omx_videosrc_port))
        goto exit;

    pstDma = &omx_videosrc_port->stDmaOutBufCfg;
    psPerfLog = &omx_videosrc_Private->sPerformanceLog[nPortIndex];
    pOutputBuffer->nOffset = 0;
    pOutputBuffer->nFilledLen = 0;

    nSensorFps = omx_videosrc_Private->sCamSensorMode.nFrameRate;
    if (nSensorFps >= 100)
        nSensorFps /= 1000;
    stDestFrameRate.nFmrateNum = nSensorFps * 1000;
    stDestFrameRate.nFmrateDen = 1000;

    if ((omx_videosrc_port->nFlags & (VSRC_PORT_FLAG_DMA_STOP | VSRC_PORT_FLAG_RESIZING)) || pOutputBuffer->nTimeStamp <= 0)
        goto out;

    if (omx_videosrc_port->pstFrameRateCountCtx)
    {
        stDestFrameRate = omx_videosrc_port->stTargetFramerate;
        if (nSensorFps < stDestFrameRate.nFmrateNum / stDestFrameRate.nFmrateDen)
        {
            stDestFrameRate.nFmrateNum = nSensorFps * 1000;
            stDestFrameRate.nFmrateDen = 1000;
        }
        if (FramerateNeedToSkip(omx_videosrc_port->pstFrameRateCountCtx, &stDestFrameRate, &pOutputBuffer->nTimeStamp))
        {
            AddNewFrame(omx_videosrc_port->pstFrameRateCountCtx, OMX_FALSE, pOutputBuffer->nTimeStamp);
            goto exit;
        }
        AddNewFrame(omx_videosrc_port->pstFrameRateCountCtx, OMX_TRUE, pOutputBuffer->nTimeStamp);
    }

    if (omx_videosrc_port->nDropFrameCount == 0)
    {
        pOutputBuffer->nOffset = pKmaInfo->offset;
        pOutputBuffer->nFilledLen = pKmaInfo->mem_size;
    }
    decr_var_frame_drop_count(omx_videosrc_Private, nPortIndex);
    omx_videosrc_port->nTimeStampPrevious = pOutputBuffer->nTimeStamp;
    if (pOutputBuffer->nFilledLen == 0)
        goto out;

    nBufIndex = omx_get_scldma_output_buffer_index(pstDma, pKmaInfo);
    if (omx_videosrc_port->sPortParam.eDomain == OMX_PortDomainVideo)
    {
        if ((omx_videosrc_Private->nExtensionProperty & VSRC_EXT_BLACKBAR) && pstDma->eColor == OMX_COLOR_FormatYUV420SemiPlanar)
        {
            videosrc_draw_blackbar(pOutputBuffer, pstDma->u16Width * pstDma->u16Height / 4, pstDma->u16Width * pstDma->u16Height * 9 / 8, pstDma->u16Width);
            if (nBufIndex >= 1)
                videosrc_draw_blackbar(pOutputBuffer, pstDma->u16Width * pstDma->u16Height / 2, pstDma->u16Width * pstDma->u16Height * 5 / 4, pstDma->u16Width);
            if (nBufIndex >= 2)
                videosrc_draw_blackbar(pOutputBuffer, pstDma->u16Width * pstDma->u16Height * 3 / 4, pstDma->u16Width * pstDma->u16Height * 11 / 8, pstDma->u16Width);
        }
    }
    else if (stCameraCtrl.bCapturing == OMX_TRUE && stCameraCtrl.bInfoBufAvailable == OMX_TRUE)
    {
        pthread_mutex_lock(&omx_videosrc_port->data_mutex);
        stCameraCtrl.bCapturing = OMX_FALSE;
        stCameraCtrl.bInfoBufAvailable = OMX_FALSE;
        pthread_mutex_unlock(&omx_videosrc_port->data_mutex);
        omx_videosrc_Private->callbacks->EventHandler(openmaxStandComp, omx_videosrc_Private->callbackData, OMX_EventMstarCameraDebugInfoAvailable, stCameraCtrl.bCapturing, 0, NULL);
    }

    if (omx_videosrc_Private->pProcfsDevData)
        omx_videosrc_Private->pProcfsDevData->sSubDevOutPort[nPortIndex].nTimeStamp = pOutputBuffer->nTimeStamp;

    pKmaInfo->stDMALayoutInfo.nLumaSize = pstDma->u16Width * pstDma->u16Height;
    if (pstDma->eColor == OMX_COLOR_FormatYCbYCr || pstDma->eColor == OMX_COLOR_FormatYCrYCb)
        pKmaInfo->stDMALayoutInfo.nChromaSize = pKmaInfo->stDMALayoutInfo.nLumaSize;
    else
        pKmaInfo->stDMALayoutInfo.nChromaSize = pKmaInfo->stDMALayoutInfo.nLumaSize >> 1;
    pKmaInfo->stDMALayoutInfo.pLuma = (void *)pstDma->stMemPair[nBufIndex].u32Base_Y;
    pKmaInfo->stDMALayoutInfo.pChroma = (void *)pstDma->stMemPair[nBufIndex].u32Base_C;
    pKmaInfo->stSourcePreciseFrameRate = stDestFrameRate;
    DEBUG(VSRC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "<VSRC>[%ld] BufIndex<%ld> Luma<%p> LumaSize<%ld>, Chroma<%p> ChromaSize<%ld> FrameRate<%ld/%ld>\r\n", nPortIndex, nBufIndex,
        pKmaInfo->stDMALayoutInfo.pLuma, pKmaInfo->stDMALayoutInfo.nLumaSize, pKmaInfo->stDMALayoutInfo.pChroma, pKmaInfo->stDMALayoutInfo.nChromaSize,
        pKmaInfo->stSourcePreciseFrameRate.nFmrateNum, pKmaInfo->stSourcePreciseFrameRate.nFmrateDen);

    if (omx_videosrc_port->pPortDetached && getquenelem(omx_videosrc_port->pPortDetached->pProcessedBufferQueue) > 0)
    {
        pBufferAttached = dequeue(omx_videosrc_port->pPortDetached->pProcessedBufferQueue);
        omx_videosrc_port->pPortDetached->BufferAppCallback(openmaxStandComp, pBufferAttached, pOutputBuffer);
        pBufferAttached->nTimeStamp = pOutputBuffer->nTimeStamp;
        omx_videosrc_port->pPortDetached->stTargetFramerate = omx_videosrc_port->stTargetFramerate;
        videosrc_return2PortBufferQueue(omx_videosrc_Private, pBufferAttached, pBufferAttached->nOutputPortIndex);
    }

    if (bEnableChecksum == OMX_TRUE && nPortIndex == 0)
    {
        OMX_U32 *pData = (OMX_U32 *)(pOutputBuffer->pBuffer + pOutputBuffer->nOffset);
        OMX_U32 checksum = 0, i;

        for (i = 0; i < pKmaInfo->stDMALayoutInfo.nLumaSize / 4; i++)
            checksum += pData[i];
        for (i = 0; i < pKmaInfo->stDMALayoutInfo.nChromaSize / 4; i++)
            checksum += pData[i];
        DEBUG(ALL_MESS_SHOW, "%s:%d, [%ld][%ld] checksum = 0x%08lx\n", __func__, __LINE__, nPortIndex, nBufIndex, checksum);
    }

    GET_PERFLOG_START(omx_videosrc_Private->sPerformanceLog, nPortIndex, omx_videosrc_Private->nExtensionProperty);
    omx_videosrc_Private->callbacks->EventHandler(openmaxStandComp, omx_videosrc_Private->callbackData, OMX_EventMstarVideoBufferAvailable, nPortIndex, 0, pOutputBuffer);
    GET_PERFLOG_DIFF(omx_videosrc_Private->sPerformanceLog, nPortIndex, omx_videosrc_Private->nExtensionProperty);

    nSize = sizeof(pKmaInfo->ae_data);
    pKmaInfo->ae_size = nSize;
    omx_camera_get_stat_ae(&pKmaInfo->ae_data, nSize);

out:
    if (psPerfLog->nCount >= VSRC_PERFLOG_FRAMES)
    {
        if (omx_videosrc_Private->pProcfsDevData)
        {
            omx_videosrc_Private->pProcfsDevData->sSubDevOutPort[nPortIndex].nCallbackTimeMax = psPerfLog->nTickMax;
            sprintf(omx_videosrc_Private->pProcfsDevData->sSubDevOutPort[nPortIndex].szCallbackTimeAvg, "%.2f", (double)psPerfLog->nTickOverall / psPerfLog->nCount);
        }
        INIT_PERFLOG_ITEM(psPerfLog);
    }

exit:
    DEBUG(VSRC_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s\n", __func__);
}

static void display_time_diff(omx_videosrc_component_PrivateType *openmaxComp, OMX_U32 nPortIndex, OMX_BUFFERHEADERTYPE *pOutputBuffer)
{
    omx_videosrc_PortType *omx_videosrc_port = VSRC_PORT(openmaxComp, nPortIndex);
    unsigned char u8ReadDoneIdx;

    if (omx_videosrc_port->nPropDiffCount >= 20 || pOutputBuffer->nFilledLen == 0 || nPortIndex != openmaxComp->nPropPortIndex)
        return;

    u8ReadDoneIdx = omx_get_scldma_output_buffer_index(&omx_videosrc_port->stDmaOutBufCfg, pOutputBuffer->pAppPrivate);
    if (omx_videosrc_port->nPropPrevTimeStamp == 0)
        omx_videosrc_port->nPropPrevTimeStamp = pOutputBuffer->nTimeStamp;
    else
    {
        DEBUG(VSRC_MESSAGES | DEFAULT_MESSAGES, "diff<%3lld>ms <%d> \r\n", pOutputBuffer->nTimeStamp - omx_videosrc_port->nPropPrevTimeStamp, u8ReadDoneIdx);
        omx_videosrc_port->nPropDiffCount++;
    }
    omx_videosrc_port->nPropPrevTimeStamp = pOutputBuffer->nTimeStamp;
}

static void display_time_diff_flush(omx_videosrc_component_PrivateType *openmaxComp, OMX_U32 nPortIndex, OMX_BUFFERHEADERTYPE *pOutputBuffer)
{
    omx_videosrc_PortType *omx_videosrc_port = VSRC_PORT(openmaxComp, nPortIndex);
    unsigned char u8ReadDoneIdx;

    if (pOutputBuffer->nFilledLen == 0)
        return;

    if (nPortIndex == openmaxComp->nPropPortIndex)
    {
        u8ReadDoneIdx = omx_get_scldma_output_buffer_index(&omx_videosrc_port->stDmaOutBufCfg, pOutputBuffer->pAppPrivate);
        DEBUG(VSRC_MESSAGES | DEFAULT_MESSAGES, "diff<%3lld>ms <%d> <f>\r\n", pOutputBuffer->nTimeStamp - omx_videosrc_port->nPropPrevTimeStamp, u8ReadDoneIdx);
    }
    omx_videosrc_port->nPropPrevTimeStamp = pOutputBuffer->nTimeStamp;
}

void *omx_videosrc_component_BufferMgmtFunction(void *param)
{
    OMX_COMPONENTTYPE *openmaxStandComp = param;
    omx_videosrc_component_PrivateType *omx_videosrc_Private = openmaxStandComp->pComponentPrivate;
    omx_base_PortType *pOutputPort[VSRC_PORT_NUM];
    tsem_t *pOutputSem[VSRC_PORT_NUM];
    queue_t *pOutputQueue[VSRC_PORT_NUM];
    OMX_BUFFERHEADERTYPE *pOutputBuffer[VSRC_PORT_NUM];
    OMX_BOOL isOutputBufferNeeded[VSRC_PORT_NUM];
    OMX_U32 outBufExchanged[VSRC_PORT_NUM];
    OMX_U32 nPortsCount = VSRC_PORTS(omx_videosrc_Private);
    OMX_BUFFERHEADERTYPE *pBuffer = NULL;
    omx_videosrc_PortType *omx_videosrc_port;
    OMX_U32 nPortIndex, nFrameRate;
    int nTimeout, err;

    DEBUG(VSRC_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    for (nPortIndex = 0; nPortIndex < nPortsCount; nPortIndex++)
    {
        pOutputPort[nPortIndex] = omx_videosrc_Private->ports[nPortIndex];
        pOutputSem[nPortIndex] = pOutputPort[nPortIndex]->pBufferSem;
        pOutputQueue[nPortIndex] = pOutputPort[nPortIndex]->pBufferQueue;
        pOutputBuffer[nPortIndex] = NULL;
        isOutputBufferNeeded[nPortIndex] = OMX_TRUE;
        outBufExchanged[nPortIndex] = 0;
    }

    if (omx_videosrc_Private->bUpdateFBThreadStart == OMX_FALSE)
    {
        char Key[32] = "mstar.omx.vsrc.dbg.fbgen";
        char Value[32] = { 0 };

        _OMX_PropertyGet(Key, Value, "0");
        if (strcmp(Value, "1") == 0)
        {
            omx_videosrc_Private->bUpdateFBThreadStart = OMX_TRUE;
            pthread_create(&omx_videosrc_Private->UpdateFBThread, NULL, OMX_GOP_FBPatternGen, openmaxStandComp);
        }
    }

    while (omx_videosrc_Private->state == OMX_StateIdle || omx_videosrc_Private->state == OMX_StateExecuting || omx_videosrc_Private->state == OMX_StatePause ||
           omx_videosrc_Private->transientState == OMX_TransStateLoadedToIdle)
    {
        while (isPortsBeingFlushed(omx_videosrc_Private, nPortsCount))
        {
            for (nPortIndex = 0; nPortIndex < nPortsCount; nPortIndex++)
            {
                omx_videosrc_port = (omx_videosrc_PortType *)pOutputPort[nPortIndex];
                DEBUG(VSRC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s 1 signalling flush all cond oE=%ld, oF=%d, oSemval=%d\n", __func__,
                    outBufExchanged[nPortIndex], isOutputBufferNeeded[nPortIndex], pOutputSem[nPortIndex]->semval);

                if (PORT_IS_BEING_FLUSHED(pOutputPort[nPortIndex]))
                {
                    if (isOutputBufferNeeded[nPortIndex] == OMX_FALSE)
                    {
                        if (omx_videosrc_port->nProperty & VSRC_PORT_SHRINK)
                            videosrc_return2PortBufferQueue(omx_videosrc_Private, pBuffer, omx_videosrc_port->pNextPort->sPortParam.nPortIndex);
                        else
                        {
                            if (omx_videosrc_Private->nExtensionProperty & VSRC_EXT_TIMEDIFF)
                                display_time_diff_flush(omx_videosrc_Private, nPortIndex, pOutputBuffer[nPortIndex]);
                            pOutputPort[nPortIndex]->ReturnBufferFunction(pOutputPort[nPortIndex], pOutputBuffer[nPortIndex]);
                            outBufExchanged[nPortIndex]--;
                            pOutputBuffer[nPortIndex] = NULL;
                            isOutputBufferNeeded[nPortIndex] = OMX_TRUE;
                            DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "Ports are flushing,so returning output %ld buffer \n", nPortIndex);
                        }
                    }

                    while (getquenelem(pOutputPort[nPortIndex]->pProcessedBufferQueue) > 0)
                    {
                        pBuffer = dequeue(pOutputPort[nPortIndex]->pProcessedBufferQueue);
                        if (pBuffer)
                        {
                            pOutputPort[nPortIndex]->ReturnBufferFunction(pOutputPort[nPortIndex], pBuffer);
                            DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC>[%ld] Ports in pProcessedBufferQueue are flushing,so returning output buffer \n", nPortIndex);
                        }
                    }
                }

                DEBUG(VSRC_MESSAGES | DEB_LEV_FULL_SEQ, "In %s 2 signalling flush all cond oE=%ld, oF=%d, oSemval=%d\n", __func__,
                    outBufExchanged[nPortIndex], isOutputBufferNeeded[nPortIndex], pOutputSem[nPortIndex]->semval);
            }

            tsem_up(omx_videosrc_Private->flush_all_condition);
            tsem_down(omx_videosrc_Private->flush_condition);
        }

        while (omx_videosrc_Private->state >= OMX_StateIdle)
        {
            DEBUG(VSRC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "Waiting for next output buffer @ %llu \n", _OMX_GetSystemTime(OMX_SYSTIME_MS));
            if (isPortsBeingFlushed(omx_videosrc_Private, nPortsCount))
                break;

            for (nPortIndex = 0; nPortIndex < nPortsCount; nPortIndex++)
            {
                if (isOutputBufferNeeded[nPortIndex] == OMX_FALSE || pOutputSem[nPortIndex]->semval != 0)
                    break;
            }
            if (nPortIndex < nPortsCount)
                break;

            do
            {
                nTimeout = 0;
                if (omx_videosrc_Private->state == OMX_StateExecuting)
                {
                    nFrameRate = omx_videosrc_Private->sCamSensorMode.nFrameRate;
                    if (nFrameRate >= 100)
                        nFrameRate /= 1000;
                    if (nFrameRate)
                        nTimeout = 3000 / (int)(nFrameRate * 2);
                }
                err = tsem_timed_down(omx_videosrc_Private->bMgmtSem, nTimeout);
                if (err)
                    DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC> have no buffer for %d ms\n", nTimeout);
            } while (err);
        }

        if (omx_videosrc_Private->state < OMX_StateIdle)
        {
            DEBUG(VSRC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s Buffer Management Thread is exiting\n", __func__);
            break;
        }

        if (omx_videosrc_Private->pProcfsDevData)
            omx_videosrc_Private->pProcfsDevData->nBuffMgmtnum++;

        for (nPortIndex = 0; nPortIndex < nPortsCount; nPortIndex++)
        {
            if (pOutputSem[nPortIndex]->semval != 0 && isOutputBufferNeeded[nPortIndex] == OMX_TRUE)
            {
                tsem_down(pOutputSem[nPortIndex]);
                isOutputBufferNeeded[nPortIndex] = OMX_FALSE;
                outBufExchanged[nPortIndex]++;
                pOutputBuffer[nPortIndex] = dequeue(pOutputQueue[nPortIndex]);
                if (pOutputBuffer[nPortIndex] == NULL)
                {
                    DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "Had NULL output buffer!! op is=%d,iq=%d\n", pOutputSem[nPortIndex]->semval, pOutputQueue[nPortIndex]->nelem);
                    goto exit;
                }
                DEBUG(VSRC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "<VSRC>[%ld] get pBuffer<%p>\n", nPortIndex, pOutputBuffer[nPortIndex]->pBuffer);
            }
        }

        for (nPortIndex = 0; nPortIndex < nPortsCount; nPortIndex++)
        {
            OMX_BUFFERHEADERTYPE *pOutBuffer;

            if (isOutputBufferNeeded[nPortIndex] != OMX_FALSE)
                continue;

            pOutBuffer = pOutputBuffer[nPortIndex];
            omx_videosrc_port = (omx_videosrc_PortType *)pOutputPort[nPortIndex];

            if (omx_videosrc_Private->pMark.hMarkTargetComponent)
            {
                pOutBuffer->hMarkTargetComponent = omx_videosrc_Private->pMark.hMarkTargetComponent;
                pOutBuffer->pMarkData = omx_videosrc_Private->pMark.pMarkData;
            }
            if (pOutBuffer->hMarkTargetComponent == openmaxStandComp)
                omx_videosrc_Private->callbacks->EventHandler(openmaxStandComp, omx_videosrc_Private->callbackData, OMX_EventMark, 1, nPortIndex, pOutBuffer->pMarkData);
            else if (pOutBuffer->hMarkTargetComponent)
                DEBUG(VSRC_MESSAGES | DEB_LEV_FULL_SEQ, "Pass Mark. This is a Source!!\n");

            if (omx_videosrc_Private->state == OMX_StateExecuting)
            {
                if (omx_videosrc_Private->BufferMgmtCallback && pOutBuffer->nFilledLen == 0)
                    omx_videosrc_Private->BufferMgmtCallback(openmaxStandComp, pOutBuffer);
                else
                    pOutBuffer->nFilledLen = 0;
            }
            else
                DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "In %s Received Buffer in non-Executing State(%x)\n", __func__, omx_videosrc_Private->state);

            if ((pOutBuffer->nFlags & OMX_BUFFERFLAG_EOS) && pOutBuffer->nFilledLen == 0)
            {
                DEBUG(VSRC_MESSAGES | DEB_LEV_FULL_SEQ, "Detected EOS flags in input buffer filled len=%ld\n", pOutBuffer->nFilledLen);
                omx_videosrc_Private->callbacks->EventHandler(openmaxStandComp, omx_videosrc_Private->callbackData, OMX_EventBufferFlag, nPortIndex, pOutBuffer->nFlags, NULL);
            }
            if (omx_videosrc_Private->state == OMX_StatePause && !isPortsBeingFlushed(omx_videosrc_Private, nPortsCount))
                tsem_wait(omx_videosrc_Private->bStateSem);

            if (omx_videosrc_Private->nExtensionProperty & VSRC_EXT_TIMEDIFF)
                display_time_diff(omx_videosrc_Private, nPortIndex, pOutBuffer);

            if (pOutBuffer->nFilledLen == 0 && omx_videosrc_port->sPortParam.eDomain == OMX_PortDomainVideo &&
                omx_videosrc_port->stDmaOutBufCfg.u16BufMd == BUFFMD_SINGLE)
            {
                queue(omx_videosrc_port->pProcessedBufferQueue, pOutBuffer);
                pOutputBuffer[nPortIndex] = NULL;
                pOutBuffer = NULL;
                if (tsem_semval(omx_videosrc_port->pDipTrigSem) != 0 && tsem_timed_down(omx_videosrc_port->pDipTrigSem, 1) == 0)
                    videosrc_do_trigger_SCLDMA(omx_videosrc_Private, omx_videosrc_port->pProcessedBufferQueue->first->data);
            }
            else
                pOutputPort[nPortIndex]->ReturnBufferFunction(pOutputPort[nPortIndex], pOutBuffer);
            if (omx_videosrc_port->nProperty & VSRC_PORT_BUFFER_LOG)
                DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC>[%ld] ReturnBufferFunction pBuffer[0x%lx]<%p>\n", nPortIndex,
                    omx_get_scldma_output_buffer_index(&omx_videosrc_port->stDmaOutBufCfg, pOutBuffer->pAppPrivate), pOutBuffer->pBuffer);
            outBufExchanged[nPortIndex]--;
            pOutputBuffer[nPortIndex] = NULL;
            isOutputBufferNeeded[nPortIndex] = OMX_TRUE;
        }

        if (omx_videosrc_Private->pMark.hMarkTargetComponent)
        {
            omx_videosrc_Private->pMark.hMarkTargetComponent = NULL;
            omx_videosrc_Private->pMark.pMarkData = NULL;
        }
    }

exit:
    if (omx_videosrc_Private->bUpdateFBThreadStart == OMX_TRUE)
    {
        omx_videosrc_Private->bUpdateFBThreadStart = OMX_FALSE;
        pthread_join(omx_videosrc_Private->UpdateFBThread, NULL);
    }
    DEBUG(VSRC_MESSAGES | DEB_LEV_FUNCTION_NAME, "[VSRC] Exiting Buffer Management Thread\n");
    return NULL;
}

OMX_ERRORTYPE videosrc_port_AllocateBuffer(omx_base_PortType *openmaxStandPort, OMX_BUFFERHEADERTYPE **pBuffer, OMX_U32 nPortIndex, OMX_PTR pAppPrivate, OMX_U32 nSizeBytes)
{
    omx_videosrc_component_PrivateType *omx_videosrc_Private = openmaxStandPort->standCompContainer->pComponentPrivate;
    omx_videosrc_PortType *omx_videosrc_port = (omx_videosrc_PortType *)openmaxStandPort;
    OMX_ERRORTYPE err;

    err = base_port_AllocateDmemBuffer(openmaxStandPort, pBuffer, nPortIndex, pAppPrivate, nSizeBytes);
    if (err != OMX_ErrorNone)
        return err;

    if (openmaxStandPort->sPortParam.nBufferCountActual == openmaxStandPort->nNumAssignedBuffers &&
        omx_camera_is_sensor_debugging_image(omx_videosrc_port->stDmaOutBufCfg.eColor) == OMX_FALSE)
    {
        if (omx_videosrc_port->stDmaOutBufCfg.u16BufMd == BUFFMD_SINGLE)
            videosrc_layoutBuffer2SCLDMA(omx_videosrc_Private, nPortIndex);
        if (VSRC_IS_COPY_PORT(omx_videosrc_port))
            videosrc_layoutBuffer2SCLDMA(omx_videosrc_Private, nPortIndex);
    }

    return err;
}

OMX_ERRORTYPE videosrc_port_UseBuffer(omx_base_PortType *openmaxStandPort, OMX_BUFFERHEADERTYPE **ppBufferHdr, OMX_U32 nPortIndex, OMX_PTR pAppPrivate, OMX_U32 nSizeBytes, OMX_U8 *pBuffer)
{
    omx_videosrc_component_PrivateType *omx_videosrc_Private = openmaxStandPort->standCompContainer->pComponentPrivate;
    omx_videosrc_PortType *omx_videosrc_port = (omx_videosrc_PortType *)openmaxStandPort;
    OMX_ERRORTYPE err;

    err = base_port_UseDmemBuffer(openmaxStandPort, ppBufferHdr, nPortIndex, pAppPrivate, nSizeBytes, pBuffer);
    if (err != OMX_ErrorNone)
        return err;

    if (openmaxStandPort->sPortParam.nBufferCountActual == openmaxStandPort->nNumAssignedBuffers &&
        omx_camera_is_sensor_debugging_image(omx_videosrc_port->stDmaOutBufCfg.eColor) == OMX_FALSE)
    {
        if (omx_videosrc_port->stDmaOutBufCfg.u16BufMd == BUFFMD_SINGLE)
            videosrc_layoutBuffer2SCLDMA(omx_videosrc_Private, nPortIndex);
        if (VSRC_IS_COPY_PORT(omx_videosrc_port))
            videosrc_layoutBuffer2SCLDMA(omx_videosrc_Private, nPortIndex);
    }

    return err;
}

OMX_ERRORTYPE videosrc_port_SendBufferFunction(omx_base_PortType *openmaxStandPort, OMX_BUFFERHEADERTYPE *pBuffer)
{
    omx_videosrc_component_PrivateType *omx_videosrc_Private = openmaxStandPort->standCompContainer->pComponentPrivate;
    omx_videosrc_PortType *omx_videosrc_port = (omx_videosrc_PortType *)openmaxStandPort;
    OMX_U32 nPortIndex, nBuffIdx = 0;

    if (openmaxStandPort->sPortParam.eDir == OMX_DirInput)
        nPortIndex = pBuffer->nInputPortIndex;
    else
        nPortIndex = pBuffer->nOutputPortIndex;
    DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s nPortIndex %lu\n", __func__, nPortIndex);

    if (nPortIndex != openmaxStandPort->sPortParam.nPortIndex)
    {
        DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "In %s: wrong port for this operation nPortIndex=%ld port->nPortIndex=%ld\n", __func__, nPortIndex, openmaxStandPort->sPortParam.nPortIndex);
        goto base;
    }
    if (omx_videosrc_Private->state == OMX_StateInvalid)
    {
        DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "In %s: we are in OMX_StateInvalid\n", __func__);
        goto base;
    }
    if (omx_videosrc_Private->state != OMX_StateExecuting && omx_videosrc_Private->state != OMX_StatePause && omx_videosrc_Private->state != OMX_StateIdle)
    {
        DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "In %s: we are not in executing/paused/idle state, but in %d\n", __func__, omx_videosrc_Private->state);
        goto base;
    }
    if (!PORT_IS_ENABLED(openmaxStandPort) || (PORT_IS_BEING_DISABLED(openmaxStandPort) && !PORT_IS_TUNNELED_N_BUFFER_SUPPLIER(openmaxStandPort)) ||
        ((omx_videosrc_Private->transientState == OMX_TransStateExecutingToIdle || omx_videosrc_Private->transientState == OMX_TransStatePauseToIdle) &&
            (PORT_IS_TUNNELED(openmaxStandPort) && !PORT_IS_BUFFER_SUPPLIER(openmaxStandPort))))
    {
        DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC>[%ld] Port is disabled comp = %s \n", nPortIndex, omx_videosrc_Private->name);
        goto base;
    }

    if (omx_videosrc_port->nProperty & VSRC_PORT_SHRINK)
    {
        if (base_port_SendBufferFunction((omx_base_PortType *)omx_videosrc_port->pNextPort, pBuffer) != OMX_ErrorNone)
            videosrc_return2PortBufferQueue(omx_videosrc_Private, pBuffer, omx_videosrc_port->pNextPort->sPortParam.nPortIndex);
        return OMX_ErrorNone;
    }

    if (queue(openmaxStandPort->pProcessedBufferQueue, pBuffer) != 0)
        goto base;

    if (openmaxStandPort->sPortParam.eDomain == OMX_PortDomainVideo)
    {
        nBuffIdx = omx_get_scldma_output_buffer_index(&omx_videosrc_port->stDmaOutBufCfg, pBuffer->pAppPrivate);
        if (omx_videosrc_port->stDmaOutBufCfg.u16BufMd == BUFFMD_SINGLE)
        {
            if (tsem_semval(omx_videosrc_port->pDipTrigSem) != 0 && tsem_timed_down(omx_videosrc_port->pDipTrigSem, 1) == 0)
                videosrc_do_trigger_SCLDMA(omx_videosrc_Private, openmaxStandPort->pProcessedBufferQueue->first->data);
        }
        else if (omx_videosrc_port->stDmaOutBufCfg.u16BufMd == BUFFMD_RING)
        {
            omx_exchange_scldma_active_buffer_index(omx_videosrc_Private->hDevDip[omx_videosrc_port->stDmaOutBufCfg.u32DeviceId], omx_videosrc_port->stDmaOutBufCfg.eMemType, nBuffIdx);
        }
    }
    if (omx_videosrc_port->nProperty & VSRC_PORT_BUFFER_LOG)
        DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC>[%ld] nBuffIdx<0x%lx> pbuffer<%p>\r\n", nPortIndex, nBuffIdx, pBuffer->pBuffer);
    return OMX_ErrorNone;

base:
    return base_port_SendBufferFunction(openmaxStandPort, pBuffer);
}

static int init_device(omx_videosrc_component_PrivateType *omx_videosrc_Private)
{
    struct utsname buffer;
    OMX_U16 nIndex;

    errno = 0;
    if (uname(&buffer) != 0)
    {
        perror("uname");
        DEBUG(DEB_LEV_ERR, "In %s uname failed ! \n", __func__);
        return OMX_ErrorHardware;
    }
    DEBUG(DEB_LEV_FULL_SEQ, "system name = %s\n", buffer.sysname);
    DEBUG(DEB_LEV_FULL_SEQ, "release     = %s\n", buffer.release);
    DEBUG(DEB_LEV_FULL_SEQ, "version     = %s\n", buffer.version);
    DEBUG(DEB_LEV_FULL_SEQ, "machine     = %s\n", buffer.machine);

    if (mstar_drv == NULL)
        mstar_drv = &kernel_3_18;
    DEBUG(DEB_LEV_ERR, "driver ver. = 0x%x \r\n", mstar_drv->VerID);

    for (nIndex = 0; nIndex < VSRC_HVSP_NUM; nIndex++)
    {
        omx_videosrc_Private->hDevScaler[nIndex] = open(mstar_drv->DEV_SCA_NAME[nIndex], O_RDWR, S_IRUSR | S_IWUSR);
        if (omx_videosrc_Private->hDevScaler[nIndex] == -1)
        {
            DEBUG(DEB_LEV_ERR, "In %s Unable to open video scaler device %s! \n", __func__, mstar_drv->DEV_SCA_NAME[nIndex]);
            return OMX_ErrorHardware;
        }
        DEBUG(DEB_LEV_PARAMS, "In %s dev %s, fd %d \n", __func__, mstar_drv->DEV_SCA_NAME[nIndex], omx_videosrc_Private->hDevScaler[nIndex]);

        omx_videosrc_Private->hDevDip[nIndex] = open(mstar_drv->DEV_DIP_NAME[nIndex], O_RDWR, S_IRUSR | S_IWUSR);
        if (omx_videosrc_Private->hDevDip[nIndex] == -1)
        {
            DEBUG(DEB_LEV_ERR, "In %s Unable to open video dip device %s! \n", __func__, mstar_drv->DEV_DIP_NAME[nIndex]);
            return OMX_ErrorHardware;
        }
        DEBUG(DEB_LEV_PARAMS, "In %s dev %s, fd %d \n", __func__, mstar_drv->DEV_DIP_NAME[nIndex], omx_videosrc_Private->hDevDip[nIndex]);
    }

    omx_videosrc_Private->hDevMsys = open(mstar_drv->DEV_SYS_NAME, O_RDWR, S_IRUSR | S_IWUSR);
    if (omx_videosrc_Private->hDevMsys < 0)
    {
        DEBUG(DEB_LEV_ERR, "In %s Unable to open msys device %s! \n", __func__, mstar_drv->DEV_SYS_NAME);
        return OMX_ErrorHardware;
    }

    return OMX_ErrorNone;
}

void *omx_videosrc_poll_BufferMgmtFunction(void *param)
{
    OMX_COMPONENTTYPE *openmaxStandComp = param;
    omx_videosrc_component_PrivateType *omx_videosrc_Private = openmaxStandComp->pComponentPrivate;
    OMX_U32 nPortsCount = VSRC_PORTS(omx_videosrc_Private);
    omx_videosrc_PortType *omx_videosrc_port;
    OMX_BUFFERHEADERTYPE *pBuffer;
    struct pollfd stDipSets[VSRC_HVSP_NUM];
    OMX_U64 nFramDoneTimestamp = 0;
    OMX_U32 nPortIndex, nFrameRate, nDevId;
    OMX_U8 nFrameCount = 0;
    OMX_U8 nActiveIndex;
    int nTimeout, retval, fd, i, nElmsCount;
    short revents;

    stDipSets[0].fd = omx_videosrc_Private->hDevDip[0];
    stDipSets[0].events = POLLIN | POLLPRI | POLLERR;
    stDipSets[1].fd = omx_videosrc_Private->hDevDip[1];
    stDipSets[1].events = POLLIN | POLLPRI | POLLERR;

    while (omx_videosrc_Private->state == OMX_StateIdle || omx_videosrc_Private->state == OMX_StateExecuting || omx_videosrc_Private->state == OMX_StatePause ||
           omx_videosrc_Private->transientState == OMX_TransStateLoadedToIdle)
    {
        nTimeout = VSRC_POLL_IDLE_MS; /* not without limit: without frames nothing else ends the poll */
        if (omx_videosrc_Private->state == OMX_StateExecuting)
        {
            nFrameRate = omx_videosrc_Private->sCamSensorMode.nFrameRate;
            if (nFrameRate >= 100)
                nFrameRate /= 1000;
            if (nFrameRate)
                nTimeout = 3000 / (int)(nFrameRate * 2);
        }

        retval = poll(stDipSets, VSRC_HVSP_NUM, nTimeout);
        if (omx_videosrc_Private->state < OMX_StateIdle)
        {
            DEBUG(VSRC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "[VSRC] Poll Buffer Management Thread is exiting\n");
            break;
        }

        if (retval == 0)
        {
            DEBUG(VSRC_MESSAGES | DEB_LEV_SIMPLE_SEQ, "[VSRC] Poll Buffer Management Thread timeout!@state<0%x>\n", omx_videosrc_Private->state);
            if (omx_videosrc_Private->state != OMX_StateExecuting)
                continue;
        }
        else if (retval > 0)
        {
            for (nPortIndex = 0; nPortIndex < nPortsCount && omx_videosrc_Private->state >= OMX_StateIdle; nPortIndex++)
            {
                omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, nPortIndex);
                if (!PORT_IS_ENABLED(omx_videosrc_port) || PORT_IS_BEING_DISABLED(omx_videosrc_port) || PORT_IS_BEING_FLUSHED(omx_videosrc_port))
                    continue;

                nDevId = omx_videosrc_port->stDmaOutBufCfg.u32DeviceId;
                fd = omx_videosrc_Private->hDevDip[nDevId];
                revents = stDipSets[nDevId].revents;
                nFramDoneTimestamp = 0;
                pBuffer = NULL;
                if (!(revents & (omx_videosrc_port->stDmaOutBufCfg.u32Events | POLLERR)))
                    continue;

                if (omx_videosrc_port->stDmaOutBufCfg.u16BufMd == BUFFMD_RING)
                {
                    nActiveIndex = omx_get_scldma_active_buffer_index_with_timestamp(fd, omx_videosrc_port->stDmaOutBufCfg.eMemType, &nFrameCount, &nFramDoneTimestamp);
                    if (revents & POLLERR)
                        DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "VSRC_ERR<%ld> Got POLLERR<0x%x> bIsDMAStop<%d> bIsDMAFrmFull<%d> nActiveBufIndex<%d> nElmsCount<0x%d>\r\n", nPortIndex, revents,
                            (nActiveIndex & ACTIVE_INDEX_DMA_STOP) >> 5, (nActiveIndex & ACTIVE_INDEX_FRM_FULL) >> 6, nActiveIndex & ACTIVE_INDEX_MASK,
                            getquenelem(omx_videosrc_port->pProcessedBufferQueue));

                    if ((nActiveIndex & ACTIVE_INDEX_MASK) < omx_videosrc_port->stDmaOutBufCfg.u16BufNum)
                    {
                        nElmsCount = getquenelem(omx_videosrc_port->pProcessedBufferQueue);
                        for (i = 0; i < nElmsCount; i++)
                        {
                            pBuffer = dequeue(omx_videosrc_port->pProcessedBufferQueue);
                            if (pBuffer && omx_get_scldma_output_buffer_index(&omx_videosrc_port->stDmaOutBufCfg, pBuffer->pAppPrivate) == (nActiveIndex & ACTIVE_INDEX_MASK))
                                break;
                            queue(omx_videosrc_port->pProcessedBufferQueue, pBuffer);
                            pBuffer = NULL;
                        }
                    }
                    if (((nActiveIndex & ACTIVE_INDEX_DMA_STOP) && (nActiveIndex & ACTIVE_INDEX_FRM_FULL)) || (revents & POLLERR))
                        omx_videosrc_port->nFlags |= VSRC_PORT_FLAG_DMA_STOP;
                    else
                        omx_videosrc_port->nFlags &= ~VSRC_PORT_FLAG_DMA_STOP;
                }
                else if (omx_videosrc_port->stDmaOutBufCfg.u16BufMd == BUFFMD_SINGLE && (revents & omx_videosrc_port->stDmaOutBufCfg.u32Events))
                {
                    if (getquenelem(omx_videosrc_port->pProcessedBufferQueue) > 0)
                    {
                        nFramDoneTimestamp = omx_get_scldma_active_buffer_timestamp(fd, omx_videosrc_port->stDmaOutBufCfg.eMemType, &nFrameCount);
                        pBuffer = dequeue(omx_videosrc_port->pProcessedBufferQueue);
                    }
                    tsem_up(omx_videosrc_port->pDipTrigSem);
                }
                else
                    continue;

                if (pBuffer == NULL)
                    continue;

                if (omx_videosrc_port->sPortParam.eDomain == OMX_PortDomainImage)
                    get_camera_debuginfo_data(omx_videosrc_port, &stCameraCtrl);
                pBuffer->nTimeStamp = nFramDoneTimestamp;
                if ((omx_videosrc_port->nProperty & VSRC_PORT_HAS_NEXT) && PORT_IS_ENABLED(omx_videosrc_port->pNextPort) && !PORT_IS_BEING_DISABLED(omx_videosrc_port->pNextPort))
                    nPortIndex = omx_videosrc_port->pNextPort->sPortParam.nPortIndex;
                videosrc_return2PortBufferQueue(omx_videosrc_Private, pBuffer, nPortIndex);

                if (omx_videosrc_port->sPortParam.eDomain == OMX_PortDomainVideo && omx_videosrc_port->stDmaOutBufCfg.u16BufMd == BUFFMD_SINGLE &&
                    getquenelem(omx_videosrc_port->pProcessedBufferQueue) > 0 && tsem_semval(omx_videosrc_port->pDipTrigSem) != 0 &&
                    tsem_timed_down(omx_videosrc_port->pDipTrigSem, 1) == 0)
                    videosrc_do_trigger_SCLDMA(omx_videosrc_Private, omx_videosrc_port->pProcessedBufferQueue->first->data);
            }
        }

        for (nPortIndex = 0; nPortIndex < nPortsCount; nPortIndex++)
        {
            OMX_U32 nQueueLevel;

            omx_videosrc_port = VSRC_PORT(omx_videosrc_Private, nPortIndex);
            if (!PORT_IS_ENABLED(omx_videosrc_port) || PORT_IS_BEING_DISABLED(omx_videosrc_port) || PORT_IS_BEING_FLUSHED(omx_videosrc_port) ||
                omx_videosrc_port->stDmaOutBufCfg.u16BufMd != BUFFMD_RING)
                continue;

            nQueueLevel = getquenelem(omx_videosrc_port->pProcessedBufferQueue) + getquenelem(omx_videosrc_port->pBufferQueue);
            StatQueueElementLevel(&omx_videosrc_port->nQueueLevelMAX, &omx_videosrc_port->nQueueLevelMin, &omx_videosrc_port->nQueueLevelTotal,
                &omx_videosrc_port->nQueueLevelCount, &omx_videosrc_port->nQueueLevelTimes, nQueueLevel);
            if (nQueueLevel == 0)
            {
                omx_videosrc_port->nQueueContEmptyCount++;
                if (omx_videosrc_port->nQueueContEmptyCount >= 10 && omx_videosrc_port->nQueueContEmptyCount % 10 == 0)
                    DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "VSRC_ERR<%ld> Empty queue @ %llu \r\n", nPortIndex, _OMX_GetSystemTime(OMX_SYSTIME_MS));
            }
            else
                omx_videosrc_port->nQueueContEmptyCount = 0;

            if (omx_videosrc_Private->pProcfsDevData)
            {
                omx_videosrc_Private->pProcfsDevData->sSubDevOutPort[nPortIndex].nQueueLevel_cur = nQueueLevel;
                sprintf(omx_videosrc_Private->pProcfsDevData->sSubDevOutPort[nPortIndex].szQueueLevelAvg, "%.2f",
                    (double)omx_videosrc_port->nQueueLevelTotal / omx_videosrc_port->nQueueLevelTimes);
                omx_videosrc_Private->pProcfsDevData->sSubDevOutPort[nPortIndex].nQueueContEmptyCount = omx_videosrc_port->nQueueContEmptyCount;
            }
        }
    }

    DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "[VSRC] Poll Buffer Management Thread exit\n");
    return NULL;
}

OMX_ERRORTYPE omx_proc_config_privacymask(omx_videosrc_component_PrivateType *pComponent, const OMX_CONFIG_PRIVACYMASK *pstPrivacyMask)
{
    OMX_ERRORTYPE err = omx_set_privacy_mask(pComponent->hDevScaler[0], pstPrivacyMask);

    if (err != OMX_ErrorNone)
        DEBUG(DEB_LEV_ERR, "%s (%d) Set privacy mask failed! \r\n", __func__, __LINE__);

    return err;
}

OMX_ERRORTYPE omx_proc_config_digitalzoom(omx_videosrc_component_PrivateType *pComponent, OMX_U16 nPortIndex, const OMX_CONFIG_RECTTYPE *pstCropRect)
{
    omx_videosrc_PortType *omx_videosrc_port = VSRC_PORT(pComponent, nPortIndex);
    OMX_ERRORTYPE err;

    if (omx_videosrc_port->stDmaOutBufCfg.u32DeviceId != 0)
    {
        DEBUG(DEB_LEV_ERR, "%s (line %d) invalid port index <%d> \r\n", __func__, __LINE__, nPortIndex);
        return OMX_ErrorBadPortIndex;
    }

    omx_videosrc_port->pstOmxHvspScale->bCropEn = 1;
    omx_videosrc_port->pstOmxHvspScale->stCropWin.u16X = pstCropRect->nLeft;
    omx_videosrc_port->pstOmxHvspScale->stCropWin.u16Y = pstCropRect->nTop;
    omx_videosrc_port->pstOmxHvspScale->stCropWin.u16Width = pstCropRect->nWidth;
    omx_videosrc_port->pstOmxHvspScale->stCropWin.u16Height = pstCropRect->nHeight;
    err = omx_set_hvsp_scale(pComponent->hDevScaler[omx_videosrc_port->stDmaOutBufCfg.u32DeviceId], omx_videosrc_port->pstOmxHvspScale);
    if (err != OMX_ErrorNone)
        DEBUG(DEB_LEV_ERR, "%s (line %d) Change hvsp scaling factor failed! \r\n", __func__, __LINE__);
    ConvertOmxHvspScaleToProcfsDevData(pComponent, nPortIndex);

    return err;
}

static void videosrc_port_set_size(omx_videosrc_PortType *omx_videosrc_port, OMX_U16 nOutputWidth, OMX_U16 nOutputHeight)
{
    pthread_mutex_lock(&omx_videosrc_port->data_mutex);
    omx_videosrc_port->stDmaOutBufCfg.u16Width = nOutputWidth;
    omx_videosrc_port->stDmaOutBufCfg.u16Height = nOutputHeight;
    pthread_mutex_unlock(&omx_videosrc_port->data_mutex);
}

OMX_ERRORTYPE omx_config_outputsize(omx_videosrc_component_PrivateType *openmaxComp, OMX_U16 nPortIndex, OMX_U16 nOutputWidth, OMX_U16 nOutputHeight)
{
    omx_videosrc_PortType *pri_omx_videosrc_port = VSRC_PORT(openmaxComp, nPortIndex);
    omx_videosrc_PortType *slave_omx_videosrc_port = pri_omx_videosrc_port->pSlavePort;
    OMX_VIDEOSRC_HVSP_SCALE_TYPE *pstScale = pri_omx_videosrc_port->pstOmxHvspScale;
    OMX_U32 nDeviceId = pri_omx_videosrc_port->stDmaOutBufCfg.u32DeviceId;
    int fd = openmaxComp->hDevScaler[nDeviceId];
    omx_videosrc_PortType *omx_videosrc_port;
    OMX_U32 nIndex, nPortsCount;
    OMX_ERRORTYPE err;

    pstScale->u16DispWidth = nOutputWidth;
    pstScale->u16DispHeight = nOutputHeight;
    pri_omx_videosrc_port->pstOmxHvspOutput->stDisplayWin.u16Width = nOutputWidth;
    pri_omx_videosrc_port->pstOmxHvspOutput->stDisplayWin.u16Height = nOutputHeight;

    pri_omx_videosrc_port->nFlags |= VSRC_PORT_FLAG_RESIZING;
    slave_omx_videosrc_port->nFlags |= VSRC_PORT_FLAG_RESIZING;

    err = omx_set_hvsp_scale(fd, pstScale);
    if (err != OMX_ErrorNone)
        DEBUG(DEB_LEV_ERR, "<VSRC_ERR>[%d] Change hvsp<%ld> scaling factor failed! \r\n", nPortIndex, nDeviceId);
    DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC>[%d] hvsp cropWin(%d x %d) scale(%d x %d -> %d x %d)\n", nPortIndex, pstScale->stCropWin.u16Width, pstScale->stCropWin.u16Height,
        pstScale->u16CapWidth, pstScale->u16CapHeight, pstScale->u16DispWidth, pstScale->u16DispHeight);
    if (err == OMX_ErrorNone)
    {
        videosrc_port_set_size(pri_omx_videosrc_port, nOutputWidth, nOutputHeight);
        if (slave_omx_videosrc_port->sPortParam.bEnabled == OMX_TRUE)
        {
            ConvertOmxHvspScaleToProcfsDevData(openmaxComp, slave_omx_videosrc_port->sPortParam.nPortIndex);
            videosrc_port_set_size(slave_omx_videosrc_port, nOutputWidth, nOutputHeight);
        }
        ConvertOmxHvspScaleToProcfsDevData(openmaxComp, nPortIndex);

        /* the second scaler gets its picture from the first */
        if (pri_omx_videosrc_port->stDmaOutBufCfg.u32DeviceId == 0)
        {
            nPortsCount = VSRC_PORTS(openmaxComp);
            pstScale = &openmaxComp->stOmxHvspScale[1];
            openmaxComp->stOmxHvspInput[1].stCaptureWin.u16Width = nOutputWidth;
            openmaxComp->stOmxHvspInput[1].stCaptureWin.u16Height = nOutputHeight;
            pstScale->u16CapWidth = nOutputWidth;
            pstScale->u16CapHeight = nOutputHeight;
            pstScale->stCropWin.u16Width = nOutputWidth;
            pstScale->stCropWin.u16Height = nOutputHeight;

            for (nIndex = 0; nIndex < nPortsCount; nIndex++)
            {
                omx_videosrc_port = VSRC_PORT(openmaxComp, nIndex);
                if (omx_videosrc_port->sPortParam.bEnabled == OMX_TRUE && omx_videosrc_port->stDmaOutBufCfg.u32DeviceId == 1)
                    omx_videosrc_port->nFlags |= VSRC_PORT_FLAG_RESIZING;
            }

            err = omx_set_hvsp_scale(openmaxComp->hDevScaler[1], pstScale);
            if (err != OMX_ErrorNone)
                DEBUG(DEB_LEV_ERR, "<VSRC_ERR>[%d] Change hvsp<%ld> scaling factor failed! \r\n", nPortIndex, nDeviceId);
            DEBUG(VSRC_MESSAGES | DEB_LEV_ERR, "<VSRC> HVSP[1] cropWin(%d x %d) scale(%d x %d -> %d x %d)\n", pstScale->stCropWin.u16Width, pstScale->stCropWin.u16Height,
                pstScale->u16CapWidth, pstScale->u16CapHeight, pstScale->u16DispWidth, pstScale->u16DispHeight);

            for (nIndex = 0; nIndex < nPortsCount; nIndex++)
            {
                omx_videosrc_port = VSRC_PORT(openmaxComp, nIndex);
                if (omx_videosrc_port->sPortParam.bEnabled == OMX_TRUE && omx_videosrc_port->stDmaOutBufCfg.u32DeviceId == 1)
                {
                    ConvertOmxHvspScaleToProcfsDevData(openmaxComp, nIndex);
                    omx_videosrc_port->nFlags &= ~VSRC_PORT_FLAG_RESIZING;
                }
            }
        }
    }

    if (pri_omx_videosrc_port->pPortDetached)
        set_var_frame_drop_count(openmaxComp, 2, 3);
    pri_omx_videosrc_port->nFlags &= ~VSRC_PORT_FLAG_RESIZING;
    slave_omx_videosrc_port->nFlags &= ~VSRC_PORT_FLAG_RESIZING;

    return err;
}

OMX_BOOL isPortAttemptingDisabled(omx_base_PortType *port)
{
    if (port == NULL)
        return OMX_FALSE;
    if (!PORT_IS_ENABLED(port) || PORT_IS_BEING_DISABLED(port))
        return OMX_TRUE;

    return OMX_FALSE;
}

OMX_BOOL isPortsBeingFlushed(omx_videosrc_component_PrivateType *openmaxComp, OMX_U32 nPortsCount)
{
    OMX_U32 nPortIndex;

    if (openmaxComp == NULL)
        return OMX_FALSE;

    pthread_mutex_lock(&openmaxComp->flush_mutex);
    for (nPortIndex = 0; nPortIndex < nPortsCount; nPortIndex++)
    {
        if (PORT_IS_BEING_FLUSHED(openmaxComp->ports[nPortIndex]))
            break;
    }
    pthread_mutex_unlock(&openmaxComp->flush_mutex);

    return nPortIndex != nPortsCount;
}

OMX_ERRORTYPE StatQueueElementLevel(OMX_U8 *pQMax, OMX_U8 *pQMin, OMX_U32 *pQTotal, OMX_U32 *pQCount, OMX_U32 *pQTimes, OMX_U8 nQElement)
{
    if (pQMax == NULL || pQMin == NULL || pQTotal == NULL || pQCount == NULL)
        return OMX_ErrorBadParameter;

    if (*pQTimes == 0)
    {
        *pQMax = nQElement;
        *pQMin = nQElement;
        *pQTotal = nQElement;
        *pQCount = nQElement;
        (*pQTimes)++;
    }
    else if (nQElement != *pQCount)
    {
        if (nQElement > *pQMax)
            *pQMax = nQElement;
        if (nQElement < *pQMin)
            *pQMin = nQElement;
        *pQTotal += nQElement;
        (*pQTimes)++;
        *pQCount = nQElement;
    }

    return OMX_ErrorNone;
}

OMX_ERRORTYPE get_camera_debuginfo_data(omx_videosrc_PortType *omx_videosrc_port, CAMERA_ONESHOT_CTRL *pstCamOneshot)
{
    OMX_ERRORTYPE omx_err;

    if (stCameraCtrl.bCapturing == OMX_FALSE || stCameraCtrl.bInfoBufAvailable != OMX_FALSE)
        return OMX_ErrorBadParameter;

    omx_err = omx_camera_get_debuginfo_data(0, stCameraCtrl.pvInfoBufStart, stCameraCtrl.nInfoBufSize);
    pthread_mutex_lock(&omx_videosrc_port->data_mutex);
    stCameraCtrl.bInfoBufAvailable = OMX_TRUE;
    pthread_mutex_unlock(&omx_videosrc_port->data_mutex);

    return omx_err;
}

static void display_info_hvsp(OMX_U32 nPortIndex, OMX_VIDEOSRC_HVSP_SCALE_TYPE *pstHvsp)
{
    DEBUG(VSRC_MESSAGES | DEFAULT_MESSAGES, "============================================\r\n");
    DEBUG(VSRC_MESSAGES | DEFAULT_MESSAGES, "HVSP<%ld>\r\n", nPortIndex);
    DEBUG(VSRC_MESSAGES | DEFAULT_MESSAGES, "============================================\r\n");
    DEBUG(VSRC_MESSAGES | DEFAULT_MESSAGES, "CapWin <%d, %d> \r\n", pstHvsp->u16CapWidth, pstHvsp->u16CapHeight);
    DEBUG(VSRC_MESSAGES | DEFAULT_MESSAGES, "DispWin<%d, %d> \r\n", pstHvsp->u16DispWidth, pstHvsp->u16DispHeight);
    DEBUG(VSRC_MESSAGES | DEFAULT_MESSAGES, "CropWin bEn<%d>\r\n", pstHvsp->bCropEn);
    DEBUG(VSRC_MESSAGES | DEFAULT_MESSAGES, "CropWin<%d, %d, %d, %d> \r\n", pstHvsp->stCropWin.u16X, pstHvsp->stCropWin.u16Y, pstHvsp->stCropWin.u16Width, pstHvsp->stCropWin.u16Height);
    DEBUG(VSRC_MESSAGES | DEFAULT_MESSAGES, "============================================\r\n\r\n");
}

static void display_info_dma(OMX_U32 nPortIndex, OMX_VIDEOSRC_SCLDMA_BUFF_TYPE *pstDMA)
{
    int i;

    DEBUG(VSRC_MESSAGES | DEFAULT_MESSAGES, "============================================\r\n");
    DEBUG(VSRC_MESSAGES | DEFAULT_MESSAGES, "SCLDMA<%ld>\r\n", nPortIndex);
    DEBUG(VSRC_MESSAGES | DEFAULT_MESSAGES, "============================================\r\n");
    DEBUG(VSRC_MESSAGES | DEFAULT_MESSAGES, "Rect  <%d, %d>\r\n", pstDMA->u16Width, pstDMA->u16Height);
    DEBUG(VSRC_MESSAGES | DEFAULT_MESSAGES, "Color <0x%x> \r\n", pstDMA->eColor);
    for (i = 0; i < pstDMA->u16BufNum; i++)
        DEBUG(VSRC_MESSAGES | DEFAULT_MESSAGES, "Y_base<%d><0x%lx> \r\n", i, pstDMA->stMemPair[i].u32Base_Y);
    DEBUG(VSRC_MESSAGES | DEFAULT_MESSAGES, "============================================\r\n\r\n");
}

static OMX_ERRORTYPE ConvertOmxHvspScaleToProcfsDevData(omx_videosrc_component_PrivateType *pComponent, OMX_U16 nPortIndex)
{
    OMX_VIDEOSRC_HVSP_SCALE_TYPE *pstScale;
    PROCFS_PORT_ATTR *pstAttr;

    if (pComponent == NULL || pComponent->pProcfsDevData == NULL || nPortIndex >= VSRC_PORT_NUM)
        return OMX_ErrorBadParameter;

    pstScale = VSRC_PORT(pComponent, nPortIndex)->pstOmxHvspScale;
    pstAttr = &pComponent->pProcfsDevData->sSubDevOutPort[nPortIndex];
    pstAttr->nDispWidth = pstScale->u16DispWidth;
    pstAttr->nDispHeight = pstScale->u16DispHeight;
    pstAttr->nCropEn = pstScale->bCropEn;
    pstAttr->nCropWidth = pstScale->stCropWin.u16Width;
    pstAttr->nCropHeight = pstScale->stCropWin.u16Height;
    pstAttr->nCropX = pstScale->stCropWin.u16X;
    pstAttr->nCropY = pstScale->stCropWin.u16Y;

    return OMX_ErrorNone;
}

#define PORT_ATTR_OFFSET(i, m) (offsetof(OMX_CONFIG_PROCFS, sSubDevOutPort) + (i) * sizeof(PROCFS_PORT_ATTR) + offsetof(PROCFS_PORT_ATTR, m))

static OMX_ERRORTYPE _formatSubDeviceAndAttribute(MS_PROC_DEV hProcDev)
{
    char subDevicesName[16] = { 0 };
    void *subDevPorts[VSRC_PORT_NUM] = { 0 };
    OMX_U8 i;

    for (i = 0; i < VSRC_PORT_NUM; i++)
    {
        snprintf(subDevicesName, sizeof(subDevicesName), "oPort%02d", i);
        subDevPorts[i] = OMX_Procfs_CreateSubDevice(hProcDev, subDevicesName);
        if (subDevPorts[i] == NULL)
            return OMX_ErrorBadParameter;
    }

    OMX_Procfs_CreateAttribute(hProcDev, "randomnum", offsetof(OMX_CONFIG_PROCFS, nBuffMgmtnum), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hProcDev, "inactive", offsetof(OMX_CONFIG_PROCFS, nCompInactive), MS_PROC_ATTR_UINT);
    OMX_Procfs_CreateAttribute(hProcDev, "deviceid", offsetof(OMX_CONFIG_PROCFS, nDeviceID), MS_PROC_ATTR_UINT);

    for (i = 0; i < VSRC_PORT_NUM; i++)
    {
        OMX_Procfs_CreateAttribute(subDevPorts[i], "buffersize", PORT_ATTR_OFFSET(i, nBufferSize), MS_PROC_ATTR_UINT);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "buffercount", PORT_ATTR_OFFSET(i, nBufferCount), MS_PROC_ATTR_UINT);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "framewidth", PORT_ATTR_OFFSET(i, nFrameWidth), MS_PROC_ATTR_UINT);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "frameheight", PORT_ATTR_OFFSET(i, nFrameHeight), MS_PROC_ATTR_UINT);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "framecolor", PORT_ATTR_OFFSET(i, nFrameColor), MS_PROC_ATTR_XINT);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "FrameBaseY[0]", PORT_ATTR_OFFSET(i, nFrameBaseY[0]), MS_PROC_ATTR_XINT);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "FrameBaseC[0]", PORT_ATTR_OFFSET(i, nFrameBaseC[0]), MS_PROC_ATTR_XINT);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "FrameBaseY[1]", PORT_ATTR_OFFSET(i, nFrameBaseY[1]), MS_PROC_ATTR_XINT);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "FrameBaseC[1]", PORT_ATTR_OFFSET(i, nFrameBaseC[1]), MS_PROC_ATTR_XINT);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "FrameBaseY[2]", PORT_ATTR_OFFSET(i, nFrameBaseY[2]), MS_PROC_ATTR_XINT);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "FrameBaseC[2]", PORT_ATTR_OFFSET(i, nFrameBaseC[2]), MS_PROC_ATTR_XINT);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "FrameBaseY[3]", PORT_ATTR_OFFSET(i, nFrameBaseY[3]), MS_PROC_ATTR_XINT);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "FrameBaseC[3]", PORT_ATTR_OFFSET(i, nFrameBaseC[3]), MS_PROC_ATTR_XINT);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "QLevelCUR", PORT_ATTR_OFFSET(i, nQueueLevel_cur), MS_PROC_ATTR_UINT);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "QLevelAVG", PORT_ATTR_OFFSET(i, szQueueLevelAvg), MS_PROC_ATTR_STRING);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "QContEmpty", PORT_ATTR_OFFSET(i, nQueueContEmptyCount), MS_PROC_ATTR_UINT);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "abnorm_ts", PORT_ATTR_OFFSET(i, szLastAbnormTimeEntry), MS_PROC_ATTR_STRING);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "timestamp", PORT_ATTR_OFFSET(i, nTimeStamp), MS_PROC_ATTR_ULLONG);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "DispWidth", PORT_ATTR_OFFSET(i, nDispWidth), MS_PROC_ATTR_UINT);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "DispHeight", PORT_ATTR_OFFSET(i, nDispHeight), MS_PROC_ATTR_UINT);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "CropEn", PORT_ATTR_OFFSET(i, nCropEn), MS_PROC_ATTR_UINT);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "CropX", PORT_ATTR_OFFSET(i, nCropX), MS_PROC_ATTR_UINT);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "CropY", PORT_ATTR_OFFSET(i, nCropY), MS_PROC_ATTR_UINT);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "CropWidth", PORT_ATTR_OFFSET(i, nCropWidth), MS_PROC_ATTR_UINT);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "CropHeight", PORT_ATTR_OFFSET(i, nCropHeight), MS_PROC_ATTR_UINT);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "callback_max", PORT_ATTR_OFFSET(i, nCallbackTimeMax), MS_PROC_ATTR_ULLONG);
        OMX_Procfs_CreateAttribute(subDevPorts[i], "callback_avg", PORT_ATTR_OFFSET(i, szCallbackTimeAvg), MS_PROC_ATTR_STRING);
    }

    return OMX_ErrorNone;
}
