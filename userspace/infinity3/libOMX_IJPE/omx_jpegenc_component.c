#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include "omx_base_filter.h"
#include "omx_jpegenc_component.h"
#include "omx_jpegenc_component_utility.h"

#define ISP_FIFO_DATA_SIZE sizeof(OMX_CONFIG_JPEGISPDEBUGDATA)

static const struct
{
    OMX_INDEXTYPE index;
    const char *name;
} g_support_table[] =
{
    { OMX_IndexConfigJpegIspDebugMode, "OMX.mstar.index.config.JpegIspDebugMode" },
    { OMX_IndexConfigJpegIspDebugData, "OMX.mstar.index.config.JpegIspDebugData" },
    { OMX_IndexConfigJpegBypassStatus, "OMX.mstar.index.config.JpegBypassStatus" },
    { OMX_IndexConfigVideoMJPGFPS, "OMX.mstar.index.config.JpegMjpgFps" },
    { OMX_IndexConfigJpegNewSeq, "OMX.mstar.index.config.JpegNewSeq" },
};

OMX_ERRORTYPE omx_jpegenc_component_GetExtensionIndex(OMX_HANDLETYPE hComponent, OMX_STRING cParameterName, OMX_INDEXTYPE *pIndexType);
OMX_ERRORTYPE omx_jpegenc_component_SetConfig(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nIndex, OMX_PTR pComponentConfigStructure);
OMX_ERRORTYPE omx_jpegenc_component_GetConfig(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nIndex, OMX_PTR pComponentConfigStructure);
OMX_ERRORTYPE omx_jpegenc_component_MessageHandler(OMX_COMPONENTTYPE *pOmxStandComp, internalRequestMessageType *message);

OMX_ERRORTYPE omx_jpegenc_component_ProcfsUpdateAttr(omx_jpegenc_component_PrivateType *pCompPriv)
{
    JPE_PROCFS_MMAP *pProcData = pCompPriv->pProcfsData;

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    if (pCompPriv->pProcfsData == NULL)
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "Out %s, procfs not initialize\n", __func__);
        return OMX_ErrorBadParameter;
    }
    pProcData->sEncParam.bIspDebugMode = omx_jpegenc_fifo_IsEnabled(&pCompPriv->IspDataFifo);
    pProcData->sEncParam.eBypassStatus = pCompPriv->eBypassStatus;

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s\n", __func__);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE omx_jpegenc_component_Constructor(OMX_COMPONENTTYPE *pOmxStandComp, OMX_STRING cComponentName)
{
    OMX_ERRORTYPE eError = OMX_ErrorNone;
    omx_jpegenc_component_PrivateType *pPrivateComp;

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for component %p\n", __func__, pOmxStandComp);

    if (pOmxStandComp->pComponentPrivate == NULL)
    {
        pOmxStandComp->pComponentPrivate = calloc(1, sizeof(omx_jpegenc_component_PrivateType));
        if (pOmxStandComp->pComponentPrivate == NULL)
        {
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "Out %s: private buffer allocate failed\n", __func__);
            return OMX_ErrorInsufficientResources;
        }
        DEBUG(IJPE_MESSAGES | DEB_LEV_PARAMS, "%s()line-%d calloc: %p, size=%u\n", __func__, __LINE__, pOmxStandComp->pComponentPrivate, sizeof(omx_jpegenc_component_PrivateType));
    }
    pPrivateComp = pOmxStandComp->pComponentPrivate;
    pPrivateComp->ports = NULL;

    eError = omx_base_filter_Constructor(pOmxStandComp, cComponentName);
    if (eError != OMX_ErrorNone)
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "Out %s: base constructor return error 0x%X\n", __func__, eError);
        goto RELEASE_PRIVATE;
    }

    pthread_mutex_init(&pPrivateComp->config_mutex, NULL);

    if (!omx_jpegenc_fifo_Init(&pPrivateComp->IspDataFifo, ISP_FIFO_DATA_SIZE))
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "Out %s: create semaphore failed\n", __func__);
        eError = OMX_ErrorInsufficientResources;
        goto RELEASE_BASE;
    }

    if (!omx_jpegenc_component_utility_EncoderLoad(pOmxStandComp))
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "Out %s: Failed to load encoder\n", __func__);
        eError = OMX_ErrorInsufficientResources;
        goto RELEASE_FIFO;
    }

    pPrivateComp->eBypassStatus = OMX_JPE_BYPASS_MODE_DISABLE;
    pPrivateComp->nInputFrameCount = 0;
    pPrivateComp->nOutputFrameCount = 0;
    pPrivateComp->BufferMgmtCallback = pPrivateComp->pEncoder->pfBufferMgmtCallback;
    pPrivateComp->messageHandler = omx_jpegenc_component_MessageHandler;
    pOmxStandComp->SetConfig = omx_jpegenc_component_SetConfig;
    pOmxStandComp->GetConfig = omx_jpegenc_component_GetConfig;
    pOmxStandComp->GetExtensionIndex = omx_jpegenc_component_GetExtensionIndex;

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s for component %p\n", __func__, pOmxStandComp);
    return OMX_ErrorNone;

RELEASE_FIFO:
    omx_jpegenc_fifo_Destroy(&pPrivateComp->IspDataFifo);
RELEASE_BASE:
    omx_base_filter_Destructor(pOmxStandComp);
RELEASE_PRIVATE:
    if (pOmxStandComp->pComponentPrivate)
    {
        free(pOmxStandComp->pComponentPrivate);
        DEBUG(IJPE_MESSAGES | DEB_LEV_PARAMS, "%s()line-%d free: %p\n", __func__, __LINE__, pOmxStandComp->pComponentPrivate);
        pOmxStandComp->pComponentPrivate = NULL;
    }
    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s for component %p, eError(%d)\n", __func__, pOmxStandComp, eError);
    return eError;
}

OMX_ERRORTYPE omx_jpegenc_component_Destructor(OMX_COMPONENTTYPE *pOmxStandComp)
{
    OMX_ERRORTYPE err;
    omx_jpegenc_component_PrivateType *pPrivateComp = pOmxStandComp->pComponentPrivate;

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for component %p\n", __func__, pOmxStandComp);

    omx_jpegenc_component_utility_EncoderRelease(pOmxStandComp);
    omx_jpegenc_fifo_Destroy(&pPrivateComp->IspDataFifo);
    pthread_mutex_destroy(&pPrivateComp->config_mutex);
    err = omx_base_filter_Destructor(pOmxStandComp);

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s for component %p\n", __func__, pOmxStandComp);
    return err;
}

OMX_ERRORTYPE omx_jpegenc_component_GetExtensionIndex(OMX_HANDLETYPE hComponent, OMX_STRING cParameterName, OMX_INDEXTYPE *pIndexType)
{
    OMX_ERRORTYPE ret = OMX_ErrorBadParameter;
    int i;

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for component %p\n", __func__, hComponent);

    *pIndexType = OMX_IndexMax;
    for (i = 0; i < (int)(sizeof(g_support_table) / sizeof(g_support_table[0])); i++)
    {
        if (!strcmp(cParameterName, g_support_table[i].name))
        {
            *pIndexType = g_support_table[i].index;
            ret = OMX_ErrorNone;
            break;
        }
    }

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s for component %p\n", __func__, hComponent);
    return ret;
}

OMX_ERRORTYPE omx_jpegenc_component_SetConfig(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nIndex, OMX_PTR pComponentConfigStructure)
{
    OMX_ERRORTYPE eError = OMX_ErrorNone;
    OMX_COMPONENTTYPE *pOmxStandComp = hComponent;
    omx_jpegenc_component_PrivateType *pPrivateComp = pOmxStandComp->pComponentPrivate;

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for component %p with 0x%X\n", __func__, hComponent, nIndex);

    if (pComponentConfigStructure == NULL)
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s parameter provided is null! err = %x\n", __func__, eError);
        return OMX_ErrorBadParameter;
    }

    switch (nIndex)
    {
    case OMX_IndexConfigJpegIspDebugMode:
    {
        OMX_CONFIG_BOOLEANTYPE *pBoolType = pComponentConfigStructure;

        eError = checkHeader(pBoolType, sizeof(OMX_CONFIG_BOOLEANTYPE));
        if (eError != OMX_ErrorNone)
        {
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s Config Check Error=%x\n", __func__, eError);
            break;
        }
        if (!omx_jpegenc_fifo_Enable(&pPrivateComp->IspDataFifo, pBoolType->bEnabled))
        {
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s: can't enable ISP data fifo\n", __func__);
            eError = OMX_ErrorResourcesLost;
        }
        break;
    }
    case OMX_IndexConfigJpegIspDebugData:
        eError = checkHeader(pComponentConfigStructure, sizeof(OMX_CONFIG_JPEGISPDEBUGDATA));
        if (eError != OMX_ErrorNone)
        {
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s Config Check Error=%x\n", __func__, eError);
            break;
        }
        if (!omx_jpegenc_fifo_AddData(&pPrivateComp->IspDataFifo, pComponentConfigStructure))
        {
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s: can't add ISP data\n", __func__);
            eError = OMX_ErrorResourcesLost;
        }
        break;
    case OMX_IndexConfigJpegBypassStatus:
    {
        OMX_CONFIG_JPEGBYPASSSTAUTSTYPE *pBypassStatus = pComponentConfigStructure;

        eError = checkHeader(pBypassStatus, sizeof(OMX_CONFIG_JPEGBYPASSSTAUTSTYPE));
        if (eError != OMX_ErrorNone)
        {
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s Config Check Error=%x\n", __func__, eError);
            break;
        }
        pthread_mutex_lock(&pPrivateComp->config_mutex);
        pPrivateComp->eBypassStatus = pBypassStatus->eBypassStatus;
        pthread_mutex_unlock(&pPrivateComp->config_mutex);
        break;
    }
    case OMX_IndexConfigVideoFramerate:
        eError = OMX_ErrorUnsupportedSetting;
        break;
    case OMX_IndexConfigVideoMJPGFPS:
    {
        OMX_CONFIG_MJPG_FPS *pFps = pComponentConfigStructure;
        OMX_U32 nSrcBaseFrmRate, nDstBaseFrmRate;
        OMX_CONFIG_PRECISEFRAMERATETYPE stPreciseFrameRate;

        eError = checkHeader(pFps, sizeof(OMX_CONFIG_MJPG_FPS));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pPrivateComp->sFps.nPortIndex != pFps->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
        }
        if (pFps->sSrcFrmRate.nFmrateDen == 0 || pFps->sDstFrmRate.nFmrateDen == 0)
        {
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s() nFmrateDen is 0\n", __func__);
            eError = OMX_ErrorBadParameter;
            break;
        }
        pthread_mutex_lock(&pPrivateComp->config_mutex);
        pPrivateComp->sFps.sSrcFrmRate.nFmrateNum = pFps->sSrcFrmRate.nFmrateNum;
        pPrivateComp->sFps.sSrcFrmRate.nFmrateDen = pFps->sSrcFrmRate.nFmrateDen;
        pPrivateComp->sFps.sDstFrmRate.nFmrateNum = pFps->sDstFrmRate.nFmrateNum;
        pPrivateComp->sFps.sDstFrmRate.nFmrateDen = pFps->sDstFrmRate.nFmrateDen;
        nSrcBaseFrmRate = pPrivateComp->sFps.sSrcFrmRate.nFmrateNum * 1024.0 / pPrivateComp->sFps.sSrcFrmRate.nFmrateDen;
        nDstBaseFrmRate = pPrivateComp->sFps.sDstFrmRate.nFmrateNum * 1024.0 / pPrivateComp->sFps.sDstFrmRate.nFmrateDen;
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "%s(),nSrcBaseFrmRate-> nDstBaseFrmRate (%lu)->(%lu)\n", __func__, nSrcBaseFrmRate, nDstBaseFrmRate);
        if (nSrcBaseFrmRate < nDstBaseFrmRate)
        {
            pPrivateComp->sNewSeq.sFramerate.nFmrateNum = pPrivateComp->sFps.sSrcFrmRate.nFmrateNum;
            pPrivateComp->sNewSeq.sFramerate.nFmrateDen = pPrivateComp->sFps.sSrcFrmRate.nFmrateDen;
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "%s(), sensor framerate smaller than encoder(%lu<%lu)\n", __func__, nSrcBaseFrmRate, nDstBaseFrmRate);
        }
        else
        {
            pPrivateComp->sNewSeq.sFramerate.nFmrateNum = pPrivateComp->sFps.sDstFrmRate.nFmrateNum;
            pPrivateComp->sNewSeq.sFramerate.nFmrateDen = pPrivateComp->sFps.sDstFrmRate.nFmrateDen;
        }
        SetControlFramerate(&pPrivateComp->sFpsCountCtx, &pPrivateComp->sNewSeq.sFramerate);
        pthread_mutex_unlock(&pPrivateComp->config_mutex);

        setHeader(&stPreciseFrameRate, sizeof(OMX_CONFIG_PRECISEFRAMERATETYPE));
        if (pPrivateComp->ports[0]->hTunneledComponent)
        {
            stPreciseFrameRate.nPortIndex = pPrivateComp->ports[0]->nTunneledPort;
            stPreciseFrameRate.nFmrateNum = pPrivateComp->sFps.sDstFrmRate.nFmrateNum;
            stPreciseFrameRate.nFmrateDen = pPrivateComp->sFps.sDstFrmRate.nFmrateDen;
            eError = OMX_SetConfig(pPrivateComp->ports[0]->hTunneledComponent, OMX_IndexConfigPreciseFramerate, &stPreciseFrameRate);
        }
        pPrivateComp->stTargetFramerate = pPrivateComp->sFps.sDstFrmRate;
        break;
    }
    case OMX_IndexConfigJpegNewSeq:
    {
        omx_base_PortType *pOutPort = pPrivateComp->ports[1];
        OMX_CONFIG_JPEG_NEWSEQ *pNewSeq = pComponentConfigStructure;

        eError = checkHeader(pNewSeq, sizeof(OMX_CONFIG_JPEG_NEWSEQ));
        if (eError != OMX_ErrorNone)
        {
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s Config Check Error=%x\n", __func__, eError);
            break;
        }
        if (pNewSeq->nPortIndex != 1)
        {
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s. pNewSeq->nPortIndex(%lu) is not used for output\n", __func__, pNewSeq->nPortIndex);
            break;
        }
        if (pNewSeq->nWidth * pNewSeq->nHeight > pOutPort->sPortParam.format.video.nFrameWidth * pOutPort->sPortParam.format.video.nFrameHeight)
        {
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s. destination resolution larger than original :From [%luX%lu] to [%luX%lu]\n", __func__,
                  pNewSeq->nWidth, pNewSeq->nHeight, pPrivateComp->nAlignWidth, pPrivateComp->nAlignHeight);
            break;
        }
        pthread_mutex_lock(&pPrivateComp->config_mutex);
        pPrivateComp->sNewSeq.nWidth = pNewSeq->nWidth;
        pPrivateComp->sNewSeq.nHeight = pNewSeq->nHeight;
        pPrivateComp->sNewSeq.sFramerate = pPrivateComp->sFps.sDstFrmRate;
        pPrivateComp->bChangedNewSeq = OMX_TRUE;
        pthread_mutex_unlock(&pPrivateComp->config_mutex);
        break;
    }
    default:
        eError = omx_base_component_SetConfig(hComponent, nIndex, pComponentConfigStructure);
        break;
    }

    if (eError == OMX_ErrorNone)
    {
        omx_jpegenc_component_ProcfsUpdateAttr(pPrivateComp);
    }

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s for component %p\n", __func__, hComponent);
    return eError;
}

OMX_ERRORTYPE omx_jpegenc_component_GetConfig(OMX_HANDLETYPE hComponent, OMX_INDEXTYPE nIndex, OMX_PTR pComponentConfigStructure)
{
    OMX_ERRORTYPE eError = OMX_ErrorNone;
    OMX_COMPONENTTYPE *pOmxStandComp = hComponent;
    omx_jpegenc_component_PrivateType *pPrivateComp = pOmxStandComp->pComponentPrivate;

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for component %p with index 0x%X\n", __func__, hComponent, nIndex);

    if (pComponentConfigStructure == NULL)
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s parameter provided is null! err = %x\n", __func__, eError);
        return OMX_ErrorBadParameter;
    }

    switch (nIndex)
    {
    case OMX_IndexConfigJpegIspDebugMode:
    {
        OMX_CONFIG_BOOLEANTYPE *pBoolType = pComponentConfigStructure;

        eError = checkHeader(pBoolType, sizeof(OMX_CONFIG_BOOLEANTYPE));
        if (eError != OMX_ErrorNone)
        {
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s Config Check Error=%x\n", __func__, eError);
            break;
        }
        pBoolType->bEnabled = omx_jpegenc_fifo_IsEnabled(&pPrivateComp->IspDataFifo);
        break;
    }
    case OMX_IndexConfigJpegIspDebugData:
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s: Can't get ISP data from ISP fifo\n", __func__);
        eError = OMX_ErrorNotImplemented;
        break;
    case OMX_IndexConfigJpegBypassStatus:
    {
        OMX_CONFIG_JPEGBYPASSSTAUTSTYPE *pBypassStatus = pComponentConfigStructure;

        eError = checkHeader(pBypassStatus, sizeof(OMX_CONFIG_JPEGBYPASSSTAUTSTYPE));
        if (eError != OMX_ErrorNone)
        {
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s Config Check Error=%x\n", __func__, eError);
            break;
        }
        pBypassStatus->eBypassStatus = pPrivateComp->eBypassStatus;
        break;
    }
    case OMX_IndexConfigVideoFramerate:
        eError = OMX_ErrorUnsupportedSetting;
        break;
    case OMX_IndexConfigJpegNewSeq:
    {
        OMX_CONFIG_JPEG_NEWSEQ *pNewSeq = pComponentConfigStructure;

        eError = checkHeader(pNewSeq, sizeof(OMX_CONFIG_JPEG_NEWSEQ));
        if (eError != OMX_ErrorNone)
        {
            DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s Config Check Error=%x\n", __func__, eError);
            break;
        }
        pNewSeq->nWidth = pPrivateComp->sNewSeq.nWidth;
        pNewSeq->nHeight = pPrivateComp->sNewSeq.nHeight;
        pNewSeq->sFramerate = pPrivateComp->sNewSeq.sFramerate;
        break;
    }
    case OMX_IndexConfigVideoMJPGFPS:
    {
        OMX_CONFIG_MJPG_FPS *pFps = pComponentConfigStructure;

        eError = checkHeader(pFps, sizeof(OMX_CONFIG_MJPG_FPS));
        if (eError != OMX_ErrorNone)
        {
            break;
        }
        if (pPrivateComp->sFps.nPortIndex != pFps->nPortIndex)
        {
            eError = OMX_ErrorBadParameter;
            break;
        }
        memcpy(pFps, &pPrivateComp->sFps, sizeof(OMX_CONFIG_MJPG_FPS));
        break;
    }
    default:
        eError = omx_base_component_GetConfig(hComponent, nIndex, pComponentConfigStructure);
        break;
    }

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s for component %p\n", __func__, hComponent);
    return eError;
}

OMX_BOOL omx_jpegenc_component_GetIspDebugData(omx_jpegenc_component_PrivateType *pPrivateComp, OMX_PTR *pData, OMX_U32 *pSize)
{
    OMX_CONFIG_JPEGISPDEBUGDATA IspData;

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    if (!omx_jpegenc_fifo_GetData(&pPrivateComp->IspDataFifo, &IspData))
    {
        DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s: Can't get data from ISP fifo\n", __func__);
        *pData = NULL;
        *pSize = 0;
        return OMX_FALSE;
    }

    *pData = IspData.pDataPtr;
    *pSize = IspData.nDataSize;
    omx_jpegenc_fifo_Enable(&pPrivateComp->IspDataFifo, OMX_FALSE);

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s with data %p, size %d\n", __func__, IspData.pDataPtr, (int)IspData.nDataSize);
    return OMX_TRUE;
}

OMX_U32 omx_jpegenc_component_EstimateJpegSize(OMX_U32 nRawSize, OMX_U32 nQScaleBase, OMX_U32 nQSacle)
{
    OMX_U32 nLarge = nRawSize * nQScaleBase / nQSacle;
    OMX_U32 nSmall = nLarge / 8;

    nLarge = nLarge / 3;
    if (nLarge - nSmall < 512 * 1024)
    {
        nLarge += 256 * 1024;
    }
    return (nLarge + 15) & ~15;
}

OMX_ERRORTYPE omx_jpegenc_component_MessageHandler(OMX_COMPONENTTYPE *pOmxStandComp, internalRequestMessageType *message)
{
    omx_jpegenc_component_PrivateType *pPrivateComp = pOmxStandComp->pComponentPrivate;
    OMX_ERRORTYPE err;

    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

    if (message->messageType == OMX_CommandStateSet)
    {
        if (message->messageParam == OMX_StateIdle && pPrivateComp->state == OMX_StateLoaded)
        {
            err = pPrivateComp->pEncoder->pfEnable(pOmxStandComp, OMX_TRUE);
            if (err != OMX_ErrorNone)
            {
                DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s MAD Decoder Init Failed Error=%x\n", __func__, err);
                return err;
            }
        }
        else if (message->messageParam == OMX_StateLoaded && pPrivateComp->state == OMX_StateIdle)
        {
            err = pPrivateComp->pEncoder->pfEnable(pOmxStandComp, OMX_FALSE);
            if (err != OMX_ErrorNone)
            {
                DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s MAD Decoder Deinit Failed Error=%x\n", __func__, err);
                return err;
            }
        }
    }
    else if (message->messageType == OMX_CommandPortEnable && message->messageParam == 0)
    {
        OMX_CONFIG_PRECISEFRAMERATETYPE stPreciseFrameRate;

        setHeader(&stPreciseFrameRate, sizeof(OMX_CONFIG_PRECISEFRAMERATETYPE));
        if (pPrivateComp->ports[0]->hTunneledComponent)
        {
            stPreciseFrameRate.nPortIndex = pPrivateComp->ports[0]->nTunneledPort;
            stPreciseFrameRate.nFmrateNum = pPrivateComp->sFps.sDstFrmRate.nFmrateNum;
            stPreciseFrameRate.nFmrateDen = pPrivateComp->sFps.sDstFrmRate.nFmrateDen;
            OMX_SetConfig(pPrivateComp->ports[0]->hTunneledComponent, OMX_IndexConfigPreciseFramerate, &stPreciseFrameRate);
        }
    }

    err = omx_base_component_MessageHandler(pOmxStandComp, message);
    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s\n", __func__);
    return err;
}
