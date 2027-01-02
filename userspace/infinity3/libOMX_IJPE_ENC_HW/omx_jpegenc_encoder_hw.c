#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include "omx_base_component.h"
#include "omx_mst_private.h"
#include "omx_jpegenc_component.h"
#include "omx_jpegenc_marker.h"
#include "mdrv_jpe_io.h"
#include "mdrv_jpe_io_st.h"

#define JPE_DEVICE "/dev/mstar_jpe0"
#define JPE_POLL_TIMEOUT 20
#define JPE_POLL_COUNT 3

typedef struct
{
    OMX_COLOR_FORMATTYPE eOmxColorFormat;
    JpeRawFormat_e eJpeRawFormat;
    OMX_U32 nBitsPerPixel;
} IJPE_RAW_SPPORT_INFO;

static const IJPE_RAW_SPPORT_INFO g_RawSupportTable[] =
{
    { OMX_COLOR_FormatYCbYCr, JPE_RAW_YUYV, 16 },
    { OMX_COLOR_FormatMstarSensor16bitYC, JPE_RAW_YUYV, 16 },
    { OMX_COLOR_FormatYCrYCb, JPE_RAW_YVYU, 16 },
    { OMX_COLOR_FormatYUV420SemiPlanar, JPE_RAW_NV12, 12 },
    { OMX_COLOR_FormatYVU420SemiPlanar, JPE_RAW_NV21, 12 },
};

static const IJPE_RAW_SPPORT_INFO *omx_jpegenc_encoder_HwGetRawSupport(OMX_COLOR_FORMATTYPE eOmxColorFormat)
{
    int i;

    for (i = 0; i < (int)(sizeof(g_RawSupportTable) / sizeof(g_RawSupportTable[0])); i++)
        if (g_RawSupportTable[i].eOmxColorFormat == eOmxColorFormat)
            return &g_RawSupportTable[i];
    return NULL;
}

static OMX_BOOL omx_jpegenc_ecnoder_HWGetDimension(omx_jpegenc_component_PrivateType *pPrivateComp,
                                                  OMX_U32 *width, OMX_U32 *height,
                                                  OMX_U32 *align_width, OMX_U32 *align_height,
                                                  OMX_COLOR_FORMATTYPE *format)
{
    omx_base_PortType *pInport = pPrivateComp->ports[0];

    switch (pInport->sPortParam.eDomain)
    {
    case OMX_PortDomainVideo:
        *width = pInport->sPortParam.format.video.nFrameWidth;
        *height = pInport->sPortParam.format.video.nFrameHeight;
        *align_width = pPrivateComp->nAlignWidth;
        *align_height = pPrivateComp->nAlignHeight;
        *format = pInport->sPortParam.format.video.eColorFormat;
        break;
    case OMX_PortDomainImage:
        *width = pInport->sPortParam.format.image.nFrameWidth;
        *height = pInport->sPortParam.format.image.nFrameHeight;
        *align_width = pPrivateComp->nAlignWidth;
        *align_height = pPrivateComp->nAlignHeight;
        *format = pInport->sPortParam.format.image.eColorFormat;
        break;
    default:
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s: Unsupported port domain %d\n", __func__, pInport->sPortParam.eDomain);
        return OMX_FALSE;
    }
    return OMX_TRUE;
}

static OMX_BOOL omx_jpegenc_encoder_HwJpegMarkerInit(OMX_BUFFERHEADERTYPE *pOutputBuffer, JpeCfg_t *pCInfo)
{
    struct list_head head;
    OMX_U32 size;
    OMX_PTR data;
    OMX_BOOL yuv422;

    switch (pCInfo->eRawFormat)
    {
    case JPE_RAW_YUYV:
    case JPE_RAW_YVYU:
        yuv422 = OMX_TRUE;
        break;
    case JPE_RAW_NV12:
    case JPE_RAW_NV21:
        yuv422 = OMX_FALSE;
        break;
    default:
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "Unknown RAW format\n");
        return OMX_FALSE;
    }

    omx_jpegenc_marker_init(&head);
    omx_jpegenc_marker_create_baseline(&head, yuv422, pCInfo->nWidth, pCInfo->nHeight, pCInfo->YQTable, pCInfo->CQTable, pCInfo->nQScale);

    /* an APP15 marker of zeros makes the header end on a 16-byte address */
    size = 16 - ((OMX_U32)(pOutputBuffer->pBuffer + pOutputBuffer->nOffset + pOutputBuffer->nFilledLen + omx_jpegenc_marker_size(&head)) & 0xf);
    if (size < 4)
        size += 16;
    size -= 4;
    DEBUG(IJPE_MESSAGES | DEB_LEV_FULL_SEQ, "In %s() Dummy app 15 size is %ld\n", __func__, size);
    data = omx_jpegenc_marker_create_app_n(&head, JPEG_MARKER_APP15, size);
    memset(data, 0, size);

    if (omx_jpegenc_marker_size(&head) + pOutputBuffer->nFilledLen + pOutputBuffer->nOffset > pOutputBuffer->nAllocLen)
        return OMX_FALSE;

    size = omx_jpegenc_marker_dump(&head, pOutputBuffer->pBuffer + pOutputBuffer->nFilledLen + pOutputBuffer->nOffset);
    pOutputBuffer->nFilledLen += size;
    omx_jpegenc_marker_release(&head);
    DEBUG(IJPE_MESSAGES | DEB_LEV_FULL_SEQ, "Out %s() Total header size is %ld\n", __func__, size);
    return OMX_TRUE;
}

static OMX_BOOL omx_jpegenc_encoder_HwParamInit(omx_jpegenc_component_PrivateType *pPrivateComp,
                                               OMX_BUFFERHEADERTYPE *pInputBuffer, JpeCfg_t *pCInfo)
{
    const IJPE_RAW_SPPORT_INFO *pRawSupport;
    OMX_COLOR_FORMATTYPE eColorFormat;
    OMX_U32 nFrameWidth, nFrameHeight;
    OMX_U32 i;
    OMX_U32 nAlignWidth, nAlignHeight;
    omx_base_PortType *pInport = pPrivateComp->ports[0];
    MST_KMA *pKMAInput;

    if (pPrivateComp->pProcfsData)
    {
        pPrivateComp->pProcfsData->sPortParam[0].nOffset = pInputBuffer->nOffset;
        pPrivateComp->pProcfsData->sPortParam[0].nBufferAlignment = pInport->sPortParam.nBufferAlignment;
        pPrivateComp->pProcfsData->sPortParam[0].nBufferAddrOffset = pInport->sPortParam.nBufferAddrOffset;
    }

    pKMAInput = pInputBuffer->pAppPrivate;
    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s(), addr: virtual-%p, phy-%p\n", __func__, pKMAInput->pUser, pKMAInput->pPhys);
    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s(), size<%lu>, offset<%lu>\n", __func__, pKMAInput->mem_size, pKMAInput->offset);
    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s(), luma: addr-%p, size<%lu>; chroma addr-%p, size<%lu>\n", __func__,
          pKMAInput->stDMALayoutInfo.pLuma, pKMAInput->stDMALayoutInfo.nLumaSize,
          pKMAInput->stDMALayoutInfo.pChroma, pKMAInput->stDMALayoutInfo.nChromaSize);

    if ((OMX_U32)pInputBuffer->pBuffer & 0xff)
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "Allocated address %p is no aligned to 0x100\n", pInputBuffer->pBuffer);
        return OMX_FALSE;
    }

    if (!omx_jpegenc_ecnoder_HWGetDimension(pPrivateComp, &nFrameWidth, &nFrameHeight, &nAlignWidth, &nAlignHeight, &eColorFormat))
        return OMX_FALSE;

    if (pPrivateComp->bChangedNewSeq == OMX_TRUE)
    {
        OMX_U32 align;

        nFrameWidth = pPrivateComp->sNewSeq.nWidth;
        nFrameHeight = pPrivateComp->sNewSeq.nHeight;
        align = (eColorFormat == OMX_COLOR_FormatYUV420SemiPlanar || eColorFormat == OMX_COLOR_FormatYVU420SemiPlanar) ? 16 : 8;
        nAlignWidth = (nFrameWidth + align - 1) & ~(align - 1);
        nAlignHeight = (nFrameHeight + align - 1) & ~(align - 1);
    }

    pRawSupport = omx_jpegenc_encoder_HwGetRawSupport(eColorFormat);
    if (!pRawSupport)
        return OMX_FALSE;

    pCInfo->eInBufMode = JPE_IBUF_FRAME_MODE;
    pCInfo->eRawFormat = pRawSupport->eJpeRawFormat;
    pCInfo->eCodecFormat = JPE_CODEC_JPEG;
    pCInfo->nWidth = nFrameWidth;
    pCInfo->nHeight = nFrameHeight;

    if (pKMAInput->stDMALayoutInfo.pLuma)
    {
        if (eColorFormat == OMX_COLOR_FormatYUV420SemiPlanar || eColorFormat == OMX_COLOR_FormatYVU420SemiPlanar)
        {
            pCInfo->InBuf[0].nAddr = (OMX_U32)pKMAInput->stDMALayoutInfo.pLuma;
            pCInfo->InBuf[0].nSize = pKMAInput->stDMALayoutInfo.nLumaSize;
            pCInfo->InBuf[1].nAddr = (OMX_U32)pKMAInput->stDMALayoutInfo.pChroma;
            pCInfo->InBuf[1].nSize = pKMAInput->stDMALayoutInfo.nChromaSize;
        }
        else
        {
            pCInfo->InBuf[0].nAddr = (OMX_U32)pKMAInput->stDMALayoutInfo.pLuma;
            pCInfo->InBuf[0].nSize = pKMAInput->stDMALayoutInfo.nChromaSize;
        }
        DEBUG(IJPE_MESSAGES | DEB_LEV_FULL_SEQ, "In%s(), y_size:%lu, uv_size:%lu\n", __func__,
              pKMAInput->stDMALayoutInfo.nLumaSize, pKMAInput->stDMALayoutInfo.nChromaSize);
    }
    else
    {
        pCInfo->InBuf[0].nAddr = (OMX_U32)pKMAInput->pPhys + pInputBuffer->nOffset;
        if (eColorFormat == OMX_COLOR_FormatYCbYCr || eColorFormat == OMX_COLOR_FormatYCrYCb)
        {
            pCInfo->InBuf[0].nSize = nAlignWidth * nAlignHeight * 2;
        }
        else if (eColorFormat == OMX_COLOR_FormatYUV420SemiPlanar || eColorFormat == OMX_COLOR_FormatYVU420SemiPlanar)
        {
            pCInfo->InBuf[0].nSize = nAlignWidth * nAlignHeight;
            pCInfo->InBuf[1].nAddr = pCInfo->InBuf[0].nAddr + nFrameWidth * nFrameHeight + pInputBuffer->nOffset / 2;
            pCInfo->InBuf[1].nSize = pCInfo->InBuf[0].nSize / 2;
        }
        DEBUG(IJPE_MESSAGES | DEB_LEV_FULL_SEQ, "In %s(), luma size:%lu, chroma size:%lu\n", __func__, pCInfo->InBuf[0].nSize, pCInfo->InBuf[1].nSize);
    }

    pCInfo->OutBuf.nAddr = 0;
    pCInfo->OutBuf.nSize = 0;
    pCInfo->nJpeOutBitOffset = 0;
    for (i = 0; i < 64; i++)
    {
        pCInfo->YQTable[i] = pPrivateComp->pbyQTable[0][i];
        pCInfo->CQTable[i] = pPrivateComp->pbyQTable[1][i];
    }
    pCInfo->nQScale = pPrivateComp->nQFactor;
    return OMX_TRUE;
}

static OMX_BOOL omx_jpegenc_encoder_HwEncodeFrame(IJPE_HW_ENC_PRIVATE_DATA *pPrivateData,
                                                 OMX_BUFFERHEADERTYPE *pInputBuffer,
                                                 OMX_BUFFERHEADERTYPE *pOutputBuffer, OMX_BOOL IsStartOfFrame)
{
    int nMaxPollCount = JPE_POLL_COUNT;
    JpeBufInfo_t OutputBuf;
    JpeBitstreamInfo_t OutputInfo;
    struct pollfd pfd;
    int ret;
    MST_KMA *pKMAOutput = pOutputBuffer->pAppPrivate;

    if (pOutputBuffer->nFilledLen + pOutputBuffer->nOffset >= pOutputBuffer->nAllocLen)
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "%s() can't handle full output buffer %p, size is %ld but fill %ld\n", __func__,
              pOutputBuffer->pBuffer, pOutputBuffer->nAllocLen, pOutputBuffer->nFilledLen + pOutputBuffer->nOffset);
        return OMX_FALSE;
    }

    OutputBuf.nAddr = (OMX_U32)pKMAOutput->pPhys + pOutputBuffer->nFilledLen + pOutputBuffer->nOffset;
    OutputBuf.nSize = pOutputBuffer->nAllocLen - pOutputBuffer->nOffset - pOutputBuffer->nFilledLen;
    if ((OutputBuf.nAddr & 0xf) || !OutputBuf.nSize)
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "%s() can't handle non 16-aligned address 0x%lx or empty buffer size\n", __func__, OutputBuf.nAddr);
        return OMX_FALSE;
    }

    ret = ioctl(pPrivateData->dev, JPE_IOC_SET_OUTBUF, &OutputBuf);
    if (ret)
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "Can't execute command JPE_IOC_SET_OUTBUF, err %d\n", ret);

    if (IsStartOfFrame)
    {
        ret = ioctl(pPrivateData->dev, JPE_IOC_ENCODE_FRAME, NULL);
        if (ret)
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "Can't execute command JPE_IOC_ENCODE_FRAME, err %d\n", ret);
    }

    while (1)
    {
        pfd.fd = pPrivateData->dev;
        pfd.events = POLLIN | POLLRDNORM;
        ret = poll(&pfd, 1, JPE_POLL_TIMEOUT);
        if (ret == -1)
        {
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "Polling error!!\n");
            return OMX_FALSE;
        }
        if (ret == 0)
        {
            usleep(5000);
            if (nMaxPollCount-- <= 0)
            {
                DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "Polling timeout!! Already try %d times\n", JPE_POLL_COUNT);
                break;
            }
            continue;
        }
        if (pfd.revents & (POLLIN | POLLRDNORM))
        {
            DEBUG(IJPE_MESSAGES | DEB_LEV_FULL_SEQ, "Data Generated!!\n");
            break;
        }
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "Unexpected result!!\n");
        return OMX_FALSE;
    }

    ret = ioctl(pPrivateData->dev, JPE_IOC_GETBITS, &OutputInfo);
    if (ret)
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "%s: JPE_IOC_GETBITS error(%d)\n", __func__, ret);

    if (OutputInfo.eState == JPE_FRAME_DONE_STATE)
    {
        pOutputBuffer->nFilledLen += OutputInfo.nOutputSize;
        pInputBuffer->nFilledLen = 0;
        if (pPrivateData->dev)
        {
            close(pPrivateData->dev);
            pPrivateData->dev = 0;
        }
        pPrivateData->state = JPE_ENC_IDLE_STATE;
    }
    else if (OutputInfo.eState == JPE_OUTBUF_FULL_STATE)
    {
        pOutputBuffer->nFilledLen += OutputInfo.nOutputSize;
        pPrivateData->state = JPE_ENC_OUTBUF_FULL_STATE;
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "%s: JPE_ENC_OUTBUF_FULL_STATE\n", __func__);
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "%s(), HW generated data size %ld (nFilledLen = %ld)\n", __func__, OutputInfo.nOutputSize, pOutputBuffer->nFilledLen);
    }
    else
    {
        if (pPrivateData->dev)
        {
            close(pPrivateData->dev);
            pPrivateData->dev = 0;
        }
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "%s(), unexpected error %d\n", __func__, OutputInfo.eState);
        return OMX_FALSE;
    }
    DEBUG(IJPE_MESSAGES | DEB_LEV_FULL_SEQ, "in %s(), HW generated data size %ld (nFilledLen = %ld)\n", __func__, OutputInfo.nOutputSize, pOutputBuffer->nFilledLen);
    return OMX_TRUE;
}

static OMX_BOOL omx_jpegenc_encoder_HwEncodeNewFrame(omx_jpegenc_component_PrivateType *pPrivateComp,
                                                    OMX_BUFFERHEADERTYPE *pInputBuffer, OMX_BUFFERHEADERTYPE *pOutputBuffer)
{
    IJPE_HW_ENC_PRIVATE_DATA *pPrivateData = pPrivateComp->pEncoderPrivate;
    JpeCfg_t CInfo;
    JPE_IOC_RET_STATUS_e ret;
    OMX_U32 align;

    memset(&CInfo, 0, sizeof(CInfo));
    pPrivateData->dev = open(JPE_DEVICE, O_RDWR);
    if (pPrivateData->dev <= 0)
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "Can't open device %s return=%d errno=%d\n", JPE_DEVICE, pPrivateData->dev, errno);
        goto error;
    }

    if (!omx_jpegenc_encoder_HwParamInit(pPrivateComp, pInputBuffer, &CInfo))
        goto error;
    if (!omx_jpegenc_encoder_HwJpegMarkerInit(pOutputBuffer, &CInfo))
        goto error;

    align = (CInfo.eRawFormat == JPE_RAW_NV12 || CInfo.eRawFormat == JPE_RAW_NV21) ? 16 : 8;
    CInfo.nWidth = (CInfo.nWidth + align - 1) & ~(align - 1);
    CInfo.nHeight = (CInfo.nHeight + align - 1) & ~(align - 1);

    ret = ioctl(pPrivateData->dev, JPE_IOC_INIT, &CInfo);
    if (ret != JPE_IOC_RET_SUCCESS)
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "Can't execute command JPE_IOC_INIT with handle(%d), err=%d, errno=%d\n", pPrivateData->dev, ret, errno);
        goto error;
    }

    if (!omx_jpegenc_encoder_HwEncodeFrame(pPrivateData, pInputBuffer, pOutputBuffer, OMX_TRUE))
        goto error;
    return OMX_TRUE;

error:
    if (pPrivateData->dev > 0)
    {
        close(pPrivateData->dev);
        pPrivateData->dev = 0;
    }
    return OMX_FALSE;
}

static void omx_jpegenc_encoder_HwBufferMgmtCallback(OMX_COMPONENTTYPE *pOmxStandComp,
                                                    OMX_BUFFERHEADERTYPE *pInputBuffer, OMX_BUFFERHEADERTYPE *pOutputBuffer)
{
    omx_jpegenc_component_PrivateType *pPrivateComp = pOmxStandComp->pComponentPrivate;
    omx_base_PortType *pInport = pPrivateComp->ports[0];
    IJPE_HW_ENC_PRIVATE_DATA *pPrivateData = pPrivateComp->pEncoderPrivate;
    OMX_U32 size;
    JPE_PROCFS_MMAP *pProcData = pPrivateComp->pProcfsData;

    DEBUG(IJPE_MESSAGES | DEB_LEV_FULL_SEQ, "In %s: input %p (size %ld, remain %ld), output %p (size %ld), state = %d\n", __func__,
          pInputBuffer->pBuffer, pInputBuffer->nAllocLen, pInputBuffer->nAllocLen - pInputBuffer->nOffset - pInputBuffer->nFilledLen,
          pOutputBuffer->pBuffer - (pOutputBuffer->nOffset + pOutputBuffer->nFilledLen), pOutputBuffer->nAllocLen, pPrivateData->state);

    pthread_mutex_lock(&pPrivateData->mutex);
    pPrivateComp->nInputFrameCount++;
    if (pProcData)
        pProcData->sPortParam[0].nFrameCount = pPrivateComp->nInputFrameCount;

    if (pPrivateComp->eBypassStatus == OMX_JPE_BYPASS_MODE_ENABLE)
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_FULL_SEQ, "Bypass encoder\n");
        pInputBuffer->nFilledLen = 0;
        pOutputBuffer->nFilledLen = 0;
        goto out;
    }

    if (!pPrivateData->enable)
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "Encoder not enable\n");
        pInputBuffer->nFilledLen = 0;
        pOutputBuffer->nFilledLen = 0;
        goto out;
    }

    switch (pPrivateData->state)
    {
    case JPE_ENC_IDLE_STATE:
        if (!omx_jpegenc_encoder_HwEncodeNewFrame(pPrivateComp, pInputBuffer, pOutputBuffer))
        {
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "Failed to start a HW encode, return buffer back\n");
            pInputBuffer->nFilledLen = 0;
            pOutputBuffer->nFilledLen = 0;
            pPrivateComp->callbacks->EventHandler(pOmxStandComp, pPrivateComp->callbackData, OMX_EventError, OMX_ErrorHardware, 0, NULL);
            goto out;
        }
        break;
    case JPE_ENC_OUTBUF_FULL_STATE:
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "JPE_ENC_OUTBUF_FULL_STATE!! Please enlarge buffer size\n");
        pInputBuffer->nFilledLen = 0;
        pOutputBuffer->nFilledLen = 0;
        pPrivateComp->callbacks->EventHandler(pOmxStandComp, pPrivateComp->callbackData, OMX_EventError, OMX_ErrorHardware, JPE_ENC_OUTBUF_FULL_STATE, NULL);
        goto out;
    default:
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "%s, unexpected state %d\n", __func__, pPrivateData->state);
        break;
    }

    switch (pPrivateData->state)
    {
    case JPE_ENC_IDLE_STATE:
        if (omx_jpegenc_component_GetIspDebugData(pPrivateComp, &pPrivateData->pIspData, &pPrivateData->nIspSize))
        {
            pPrivateData->state = JPE_ENC_OUTBUF_ISP_FULL_STATE;
            break;
        }
        pOutputBuffer->nFlags |= OMX_BUFFERFLAG_ENDOFFRAME;
        if (pInport->sPortParam.eDomain == OMX_PortDomainVideo)
            AddNewFrame(&pPrivateComp->sFpsCountCtx, 1, pInputBuffer->nTimeStamp);
        pPrivateComp->nOutputFrameCount++;
        if (pProcData)
            pProcData->sPortParam[1].nFrameCount = pPrivateComp->nOutputFrameCount;
        if (pPrivateComp->eBypassStatus == OMX_JPE_BYPASS_MODE_SNAPSHOT)
        {
            pthread_mutex_lock(&pPrivateComp->config_mutex);
            pPrivateComp->eBypassStatus = OMX_JPE_BYPASS_MODE_ENABLE;
            DEBUG(IJPE_MESSAGES | DEB_LEV_FULL_SEQ, "Snapshot done, toggle to bypass mode\n");
            pthread_mutex_unlock(&pPrivateComp->config_mutex);
        }
        goto out;
    case JPE_ENC_OUTBUF_FULL_STATE:
        goto out;
    default:
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "%s, unexpected state %d\n", __func__, pPrivateData->state);
        break;
    }

    if (pPrivateData->state == JPE_ENC_OUTBUF_ISP_FULL_STATE)
    {
        if (pOutputBuffer->nFilledLen + pOutputBuffer->nOffset >= pOutputBuffer->nAllocLen)
        {
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "%s: Buffer is full\n", __func__);
            goto out;
        }
        size = pOutputBuffer->nAllocLen - (pOutputBuffer->nFilledLen + pOutputBuffer->nOffset);
        if (size > pPrivateData->nIspSize)
            size = pPrivateData->nIspSize;
        DEBUG(IJPE_MESSAGES | DEB_LEV_FULL_SEQ, "%s: Copy ISP Data, size = %ld\n", __func__, size);
        memcpy(pOutputBuffer->pBuffer + pOutputBuffer->nFilledLen + pOutputBuffer->nOffset, pPrivateData->pIspData, size);
        pOutputBuffer->nFilledLen += size;
        pPrivateData->pIspData = (OMX_U8 *)pPrivateData->pIspData + size;
        pPrivateData->nIspSize -= size;
        if (pPrivateData->nIspSize == 0)
        {
            pPrivateData->pIspData = NULL;
            pPrivateData->state = JPE_ENC_IDLE_STATE;
            pOutputBuffer->nFlags |= OMX_BUFFERFLAG_ENDOFFRAME;
            if (pInport->sPortParam.eDomain == OMX_PortDomainVideo)
                AddNewFrame(&pPrivateComp->sFpsCountCtx, 1, pInputBuffer->nTimeStamp);
            pPrivateComp->nOutputFrameCount++;
            if (pProcData)
                pProcData->sPortParam[1].nFrameCount = pPrivateComp->nOutputFrameCount;
            if (pPrivateComp->eBypassStatus == OMX_JPE_BYPASS_MODE_SNAPSHOT)
            {
                pthread_mutex_lock(&pPrivateComp->config_mutex);
                pPrivateComp->eBypassStatus = OMX_JPE_BYPASS_MODE_ENABLE;
                DEBUG(IJPE_MESSAGES | DEB_LEV_FULL_SEQ, "Snapshot done, toggle to bypass mode\n");
                pthread_mutex_unlock(&pPrivateComp->config_mutex);
            }
        }
    }

out:
    pthread_mutex_unlock(&pPrivateData->mutex);
    DEBUG(IJPE_MESSAGES | DEB_LEV_FULL_SEQ, "Out %s: input %p, output %p\n", __func__, pInputBuffer->pBuffer, pOutputBuffer->pBuffer);
}

static OMX_ERRORTYPE omx_jpegenc_encoder_HwEnable(OMX_COMPONENTTYPE *pOmxStandComp, OMX_BOOL bEnable)
{
    omx_jpegenc_component_PrivateType *pPrivateComp = pOmxStandComp->pComponentPrivate;
    IJPE_HW_ENC_PRIVATE_DATA *pPrivateData = pPrivateComp->pEncoderPrivate;

    DEBUG(IJPE_MESSAGES | DEB_LEV_FULL_SEQ, "In %s: component %p, bEnable = %d\n", __func__, pOmxStandComp, bEnable);
    pthread_mutex_lock(&pPrivateData->mutex);
    pPrivateData->enable = bEnable;
    if (!bEnable && pPrivateData->dev)
    {
        close(pPrivateData->dev);
        pPrivateData->dev = 0;
        pPrivateData->state = JPE_ENC_IDLE_STATE;
        pPrivateData->pIspData = NULL;
        pPrivateData->nIspSize = 0;
    }
    pthread_mutex_unlock(&pPrivateData->mutex);
    DEBUG(IJPE_MESSAGES | DEB_LEV_FULL_SEQ, "Out %s: component %p\n", __func__, pOmxStandComp);
    return OMX_ErrorNone;
}

static OMX_ERRORTYPE omx_jpegenc_encoder_HwInit(OMX_COMPONENTTYPE *pOmxStandComp)
{
    omx_jpegenc_component_PrivateType *pPrivateComp = pOmxStandComp->pComponentPrivate;
    IJPE_HW_ENC_PRIVATE_DATA *pPrivateData;

    pPrivateData = calloc(1, sizeof(IJPE_HW_ENC_PRIVATE_DATA));
    if (!pPrivateData)
        return OMX_ErrorInsufficientResources;
    DEBUG(IJPE_MESSAGES | DEB_LEV_PARAMS, "%s()line-%d calloc: %p, size=%u\n", __func__, __LINE__, pPrivateData, sizeof(IJPE_HW_ENC_PRIVATE_DATA));

    if (pthread_mutex_init(&pPrivateData->mutex, NULL))
    {
        free(pPrivateData);
        DEBUG(IJPE_MESSAGES | DEB_LEV_PARAMS, "%s()line-%d free: %p\n", __func__, __LINE__, pPrivateData);
        return OMX_ErrorInsufficientResources;
    }
    pPrivateComp->pEncoderPrivate = pPrivateData;
    return OMX_ErrorNone;
}

static OMX_ERRORTYPE omx_jpegenc_encoder_HwDeinit(OMX_COMPONENTTYPE *pOmxStandComp)
{
    omx_jpegenc_component_PrivateType *pPrivateComp = pOmxStandComp->pComponentPrivate;
    IJPE_HW_ENC_PRIVATE_DATA *pPrivateData = pPrivateComp->pEncoderPrivate;

    omx_jpegenc_encoder_HwEnable(pOmxStandComp, OMX_FALSE);
    if (pPrivateData->dev)
    {
        close(pPrivateData->dev);
        pPrivateData->dev = 0;
    }
    pthread_mutex_destroy(&pPrivateData->mutex);
    free(pPrivateData);
    DEBUG(IJPE_MESSAGES | DEB_LEV_PARAMS, "%s()line-%d free: %p\n", __func__, __LINE__, pPrivateData);
    return OMX_ErrorNone;
}

static OMX_BOOL omx_jpegenc_encoder_IsHwSupportedFormat(OMX_COLOR_FORMATTYPE eFormat)
{
    if (omx_jpegenc_encoder_HwGetRawSupport(eFormat))
        return OMX_TRUE;
    return OMX_FALSE;
}

static OMX_U32 omx_jpegenc_encoder_HwCalculateRawSize(OMX_COLOR_FORMATTYPE eFormat, OMX_U32 nWidth, OMX_U32 nHeight)
{
    const IJPE_RAW_SPPORT_INFO *pRawSupport = omx_jpegenc_encoder_HwGetRawSupport(eFormat);

    if (!pRawSupport)
        return -1;
    return nWidth * nHeight * pRawSupport->nBitsPerPixel / 8;
}

OMX_JPEGENCODERTYPE *omx_jpeg_encoder_Load(void)
{
    OMX_JPEGENCODERTYPE *pEncoder = calloc(1, sizeof(OMX_JPEGENCODERTYPE));

    if (!pEncoder)
        return NULL;
    DEBUG(IJPE_MESSAGES | DEB_LEV_PARAMS, "In %s() calloc: %p, size=%u\n", __func__, pEncoder, sizeof(OMX_JPEGENCODERTYPE));
    pEncoder->pfInit = omx_jpegenc_encoder_HwInit;
    pEncoder->pfDeinit = omx_jpegenc_encoder_HwDeinit;
    pEncoder->pfEnable = omx_jpegenc_encoder_HwEnable;
    pEncoder->pfBufferMgmtCallback = omx_jpegenc_encoder_HwBufferMgmtCallback;
    pEncoder->pfIsSupportedFormat = omx_jpegenc_encoder_IsHwSupportedFormat;
    pEncoder->pCalculateRawSize = omx_jpegenc_encoder_HwCalculateRawSize;
    return pEncoder;
}

void omx_jpeg_encoder_Release(OMX_JPEGENCODERTYPE *pEncoder)
{
    DEBUG(IJPE_MESSAGES | DEB_LEV_PARAMS, "In %s() free: %p\n", __func__, pEncoder);
    free(pEncoder);
    DEBUG(IJPE_MESSAGES | DEB_LEV_PARAMS, "%s()line-%d free: %p\n", __func__, __LINE__, pEncoder);
}
