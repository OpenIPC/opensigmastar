#include "mi_sys.h"
#include "mi_aio.h"
#include "mi_acodec.h"
#include "mi_venc.h"
#include "mi_vi.h"
#include "mi_osd.h"
#include "mi_av_priv.h"
#include "mi_audio_omxil.h"
#include "mi_omx_util.h"
#include "mi_os.h"
#include "mi_osd_priv.h"
#include "mi_procfs.h"
#include "omx_wraper.h"
#include "isp_wraper.h"
#include "omx_videosrc_component.h"
#include "omx_mst_private.h"
#include "omx_videosplitter_component.h"
#include <dlfcn.h>

void _MI_VI_UpdateSubVideo(void);
MI_RET _MI_VI_GetVsrcPort(U32 portIndx);
static MI_RET _MI_VI_GetSensorFrameRate(S32 *pFrameRate);
static MI_RET _MI_VI_SetSensorFrameRate(S32 frameRate);
S32 _MI_VI_GetVideoSrcPortByChannel(S32 ViChn);
MI_RET _MI_VI_WaitState(OMX_STATETYPE state);
MI_RET _MI_VI_SetState(OMX_STATETYPE state);
static MI_RET _MI_VI_SplitterInit(OmxComponentBase_t *pComponent, BOOL eReuse);
MI_RET _MI_VI_DealWithBufferAvailable(S32 ViChn, void *buffer);
static OMX_ERRORTYPE _MI_VI_EventHandler(OMX_HANDLETYPE hComponent, OMX_PTR pAppData, OMX_EVENTTYPE eEvent, OMX_U32 nData1, OMX_U32 nData2, OMX_PTR pEventData);
static OMX_ERRORTYPE _MI_VI_FillBufferDone(OMX_HANDLETYPE hComponent, OMX_PTR pAppData, OMX_BUFFERHEADERTYPE *pBuffer);
MI_RET _MI_VI_InitAllComponent(void);
static MI_RET _MI_VI_GetFrameTimeOut(S32 ViChn, VideoFrameInfo_t *pstFrameInfo, S32 milliSec);
MI_RET _MI_VI_ReleaseFrame(S32 ViChn, VideoFrameInfo_t *pstFrameInfo);
MI_RET _MI_VI_AddExtFrameInfo(S32 ViChn, VideoFrameInfoEx_t *pstFrameInfo);
MI_RET _MI_VI_GetChnResolution(S32 ViChn, Size_t *size);
MI_RET _MI_VI_SetTS(OMX_TICKS *pTimeStamp);
MI_RET _MI_VI_DealWithShare(S32 ViChn, OMX_BUFFERHEADERTYPE *pBufferHeader);
MI_RET _MI_VI_DealWithNotTunnel(S32 ViChn, S32 VeChn);
U32 _MI_VI_GetChnVideoOffset(S32 ViChn);
MI_RET _MI_VI_SetCrop(ViCrop_t *pCrop);
static MI_RET _MI_VI_ImageSpl_Add(void);
static MI_RET _MI_VI_ImageSpl_Remove(void);
BOOL _MI_VI_CheckBuffer(S32 ViChn, VideoFrameInfo_t *pstFrameInfo);
MI_RET MI_VI_SetDropFrameCount(U32 nFrameCnt);
MI_RET _MI_VI_SetChnCrop(S32 ViChn, Rect_t *pRect);

static U32 vsrc_vgaport_width = 704;
static U32 vsrc_vgaport_height = 576;
static pthread_mutex_t vi_mutex;
static pthread_mutex_t vi_chn_mutex[9];
static VI_Context_t *_astViCtx;
static OMX_CALLBACKTYPE vi_component_callback = { .EventHandler = _MI_VI_EventHandler, .EmptyBufferDone = NULL, .FillBufferDone = _MI_VI_FillBufferDone };
U32 g_vi_frame_num[9];
U32 g_vi_frame_size[9];

U32 _MI_VI_ChnGetNum()
{
    if (_astViCtx == NULL)
        return 0;
    return _astViCtx->chnNum;
}

void _MI_VI_UpdateSubVideo(void)
{
    MI_RET mi_err;
    S32 rotation = 0;
    U32 tmp;

    vsrc_vgaport_width = _MI_OS_GetProp_S32("mi.vi.sub.width", vsrc_vgaport_width);
    vsrc_vgaport_height = _MI_OS_GetProp_S32("mi.vi.sub.height", vsrc_vgaport_height);
    mi_err = MI_ISP_Init();
    if (mi_err != MI_RET_SUCCESS)
        LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
    mi_err = MI_ISP_GetRotate(0, &rotation);
    if (mi_err != MI_RET_SUCCESS)
        LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
    if ((rotation == 90 || rotation == 270) && vsrc_vgaport_width > vsrc_vgaport_height)
    {
        tmp = vsrc_vgaport_width;
        vsrc_vgaport_width = vsrc_vgaport_height;
        vsrc_vgaport_height = tmp;
    }
}

MI_RET _MI_VI_GetVsrcPort(U32 portIndx)
{
    S32 eSourceType;

    CHECK_PARAM_BIG(portIndx, 0, 4, MI_RET_BAD_PARAMETER);
    eSourceType = _MI_OS_GetProp_S32("mi.vi.src", 0);
    if (portIndx == 2)
    {
        if (eSourceType == 4)
            return MI_RET_NOT_SUPPORT;
        return MI_RET_NOT_CONFIG;
    }
    if (portIndx != 3)
        return (U32)(portIndx == 1);
    if (eSourceType == 4)
        return MI_RET_MEMORY_OUT;
    return MI_RET_NOT_SUPPORT;
}

static MI_RET _MI_VI_GetSensorFrameRate(S32 *pFrameRate)
{
    OMX_ERRORTYPE eError;
    OMX_CONFIG_FRAMERATETYPE stConfigFrameRate;

    CHECK_HANDLE(_MI_Private_GetViComponent(), MI_RET_INVALID_STATE);
    memset(&stConfigFrameRate, 0, sizeof(stConfigFrameRate));
    _setHeader(&stConfigFrameRate, sizeof(stConfigFrameRate));
    eError = OMX_GetConfig(_astViCtx->videoSrc.omx_handle, OMX_IndexConfigVideoFramerate, &stConfigFrameRate);
    if (eError != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VI, "OMX_SetConfig", eError);
    *pFrameRate = stConfigFrameRate.xEncodeFramerate >> 16;
    return MI_RET_SUCCESS;
}

static MI_RET _MI_VI_SetSensorFrameRate(S32 frameRate)
{
    OMX_ERRORTYPE eError;
    OMX_CONFIG_FRAMERATETYPE stConfigFrameRate;

    CHECK_HANDLE(_MI_Private_GetViComponent(), MI_RET_INVALID_STATE);
    memset(&stConfigFrameRate, 0, sizeof(stConfigFrameRate));
    _setHeader(&stConfigFrameRate, sizeof(stConfigFrameRate));
    stConfigFrameRate.xEncodeFramerate = frameRate << 16;
    LOG_INFO(DBG_MODULE_VI, "[%s:%d] pFrameRate =%d, xEncodeFramerate = %lu\n", __func__, __LINE__, frameRate, stConfigFrameRate.xEncodeFramerate);
    eError = OMX_SetConfig(_astViCtx->videoSrc.omx_handle, OMX_IndexConfigVideoFramerate, &stConfigFrameRate);
    if (eError != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VI, "OMX_SetConfig", eError);
        return MI_RET_SUCCESS;
    }
    return MI_RET_SUCCESS;
}

S32 _MI_VI_GetVideoSrcPortByChannel(S32 ViChn)
{
    return _astViCtx->pChnPath[ViChn].chnNode[0].port_type;
}

MI_RET _MI_VI_GetLastComponentAndPortByChannel(S32 ViChn, OmxComponentBase_t **ppComponent, S32 *pPortIndex)
{
    S32 eComponent = -1;
    S32 port_index = -1;
    const VI_ChnPathNodeInfo_t *node;

    CHECK_HANDLE(_astViCtx, MI_RET_INVALID_STATE);
    if (ViChn < 0)
        return MI_RET_NOT_SUPPORT;
    /* a channel without a path gets the one of the channel before it */
    for (node = &_astViCtx->pChnPath[ViChn].chnNode[2]; node >= &_astViCtx->pChnPath[0].chnNode[0]; node--)
    {
        if (node->component_type != -1)
        {
            eComponent = node->component_type;
            port_index = node->port_type;
            break;
        }
    }
    if (port_index == -1)
    {
        LOG_ERROR(DBG_MODULE_VI, " %s: err component\n", __func__);
        return MI_RET_FAIL;
    }
    if (ppComponent != NULL)
    {
        switch (eComponent)
        {
        case 0:
            *ppComponent = (OmxComponentBase_t *)&_astViCtx->videoSrc;
            break;
        case 1:
            *ppComponent = (OmxComponentBase_t *)&_astViCtx->videoSplit1;
            break;
        case 2:
            *ppComponent = (OmxComponentBase_t *)&_astViCtx->imageSplit;
            break;
        default:
            *ppComponent = NULL;
            return MI_RET_FAIL;
        }
    }
    if (pPortIndex != NULL)
        *pPortIndex = port_index;
    return MI_RET_SUCCESS;
}

BOOL _MI_VI_isIspDebugValid()
{
    return _astViCtx != NULL && _astViCtx->videoSrc.canSetDebugData;
}

MI_RET _MI_VI_WaitState(OMX_STATETYPE state)
{
    OMX_ERRORTYPE omx_err;

    CHECK_HANDLE(_MI_Private_GetViComponent(), MI_RET_INVALID_STATE);
    omx_err = OmxComponentWaitCmdDone ((OmxComponentBase_t *)&_astViCtx->videoSrc, OMX_CommandStateSet, state, NULL);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VI, "OmxComponentWaitCmdDone", omx_err);
    if (_astViCtx->videoSplit1.omx_handle != NULL)
    {
        omx_err = OmxComponentWaitCmdDone ((OmxComponentBase_t *)&_astViCtx->videoSplit1, OMX_CommandStateSet, state, NULL);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VI, "OmxComponentWaitCmdDone", omx_err);
    }
    if (_astViCtx->imageSplit.omx_handle != NULL)
    {
        omx_err = OmxComponentWaitCmdDone ((OmxComponentBase_t *)&_astViCtx->imageSplit, OMX_CommandStateSet, state, NULL);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_VI, "OmxComponentWaitCmdDone", omx_err);
            return MI_RET_SUCCESS;
        }
    }
    return MI_RET_SUCCESS;
}

MI_RET _MI_VI_SetState(OMX_STATETYPE state)
{
    OMX_ERRORTYPE omx_err;

    omx_err = OmxComponentSetState((OmxComponentBase_t *)&_astViCtx->videoSrc, state, OMX_FALSE);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VI, "OmxComponentSetState", omx_err);
    if (_astViCtx->videoSplit1.omx_handle != NULL)
    {
        omx_err = OmxComponentSetState((OmxComponentBase_t *)&_astViCtx->videoSplit1, state, OMX_FALSE);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VI, "OmxComponentSetState", omx_err);
    }
    if (_astViCtx->imageSplit.omx_handle != NULL)
    {
        omx_err = OmxComponentSetState((OmxComponentBase_t *)&_astViCtx->imageSplit, state, OMX_FALSE);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_VI, "OmxComponentSetState", omx_err);
            return MI_RET_SUCCESS;
        }
    }
    return MI_RET_SUCCESS;
}

static MI_RET _MI_VI_SplitterInit(OmxComponentBase_t *pComponent, BOOL eReuse)
{
    OMX_ERRORTYPE omx_err;
    OMX_HANDLETYPE omx_handle = pComponent->omx_handle;
    OMX_CONFIG_BOOLEANTYPE stConfigReuseType;
    OMX_CONFIG_VSPL_PORTCAP sConfigPortCap;
    OMX_PARAM_PORTDEFINITIONTYPE port_param;
    U32 port_index;

    memset(&stConfigReuseType, 0, sizeof(stConfigReuseType));
    _setHeader(&stConfigReuseType, sizeof(stConfigReuseType));
    stConfigReuseType.bEnabled = eReuse;
    omx_err = OMX_SetConfig(omx_handle, OMX_IndexConfigVSPLReuseType, &stConfigReuseType);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VI, "OMX_SetConfig", omx_err);

    for (port_index = 1; port_index < 4; port_index++)
    {
        memset(&sConfigPortCap, 0, sizeof(sConfigPortCap));
        _setHeader(&sConfigPortCap, sizeof(sConfigPortCap));
        sConfigPortCap.nPortIndex = port_index;
        omx_err = OMX_GetConfig(omx_handle, OMX_IndexConfigVSPLCapability, &sConfigPortCap);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VI, "OMX_GetConfig", omx_err);
        sConfigPortCap.ePortCap = OMX_VSPL_PORTCAP_NONE;
        omx_err = OMX_SetConfig(omx_handle, OMX_IndexConfigVSPLCapability, &sConfigPortCap);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VI, "OMX_SetConfig", omx_err);
    }

    /* the input takes the size of the port of the video source that feeds it */
    if (pComponent->omx_type == OMX_COMPONENT_VSPL_VIDEO)
    {
        memset(&port_param, 0, sizeof(port_param));
        _setHeader(&port_param, sizeof(port_param));
        port_param.nPortIndex = 1;
        omx_err = OMX_GetParameter(_astViCtx->videoSrc.omx_handle, OMX_IndexParamPortDefinition, &port_param);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VI, "OMX_GetParameter", omx_err);
        omx_err = OmxPortSet(pComponent, 0, port_param.format.video.eColorFormat, OMX_IMAGE_CodingUnused, port_param.format.video.nFrameWidth, port_param.format.video.nFrameHeight, 0);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VI, "OmxPortSet", omx_err);
    }
    else if (pComponent->omx_type == OMX_COMPONENT_VSPL_IMAGE)
    {
        memset(&port_param, 0, sizeof(port_param));
        _setHeader(&port_param, sizeof(port_param));
        port_param.nPortIndex = _astViCtx->videoSrc.imageSplitPortIndex;
        omx_err = OMX_GetParameter(_astViCtx->videoSrc.omx_handle, OMX_IndexParamPortDefinition, &port_param);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VI, "OMX_GetParameter", omx_err);
        omx_err = OmxPortSet(pComponent, 0, port_param.format.image.eColorFormat, OMX_IMAGE_CodingUnused, port_param.format.image.nFrameWidth, port_param.format.image.nFrameHeight, 0);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VI, "OmxPortSet", omx_err);
    }
    LOG_DEBUG(DBG_MODULE_VI, "-----------------------------------------%s Init Done-----------------------------------------\n", OmxComponentGetName(pComponent));
    return MI_RET_SUCCESS;
}

MI_RET _MI_VI_DealWithBufferAvailable(S32 ViChn, void *buffer)
{
    OMX_BUFFERHEADERTYPE *pbuffer = buffer;
    VI_Channel_t *chnCxt = &_astViCtx->pChn[ViChn];
    OmxComponentBase_t *pComponent = NULL;
    OMX_U32 nWidth;
    OMX_U32 nHeight;
    S32 port_index = -1;
    MI_RET mi_err;
    OMX_ERRORTYPE omx_err;
    MST_KMA *pKma;
    MS_DMA_LAYOUT_INFO *pAddrInfo;
    U8 *yBuffer;
    U8 *uvBuffer;
    Size_t chnRes;

    if (pbuffer->nFilledLen < chnCxt->attr.destSize.width * chnCxt->attr.destSize.height * 3 / 2)
    {
        LOG_WARNING(DBG_MODULE_VI, "%s: Out length not enough(%d, %d*%d)!\n", __func__, (int)pbuffer->nFilledLen, chnCxt->attr.destSize.width, chnCxt->attr.destSize.height);
        return MI_RET_FAIL;
    }
    mi_err = _MI_VI_GetLastComponentAndPortByChannel(ViChn, &pComponent, &port_index);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
        return mi_err;
    }
    omx_err = OmxPortGetOutputSize(pComponent, port_index, &nWidth, &nHeight);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VI, "OmxPortGetOutputSize", omx_err);

    /* the addresses in the header are physical */
    pKma = pbuffer->pAppPrivate;
    pAddrInfo = &pKma->stDMALayoutInfo;
    yBuffer = pbuffer->pBuffer + ((U32)pAddrInfo->pLuma - (U32)pKma->pPhys);
    uvBuffer = pbuffer->pBuffer + ((U32)pAddrInfo->pChroma - (U32)pKma->pPhys);
    if (ViChn == 0)
    {
        _MI_VI_GetChnResolution(0, &chnRes);
        nWidth = chnRes.width;
        nHeight = chnRes.height;
    }
    if (_astViCtx->ispYuvHook != NULL)
        _astViCtx->ispYuvHook(ViChn, chnCxt->attr.pixFormat, yBuffer, uvBuffer, nWidth, nHeight);
    if (chnCxt->callback != NULL)
        chnCxt->callback(chnCxt->attr.pixFormat, yBuffer, uvBuffer, nWidth, nHeight, chnCxt->callbackData);
    return MI_RET_SUCCESS;
}

static OMX_ERRORTYPE _MI_VI_EventHandler(OMX_HANDLETYPE hComponent, OMX_PTR pAppData, OMX_EVENTTYPE eEvent, OMX_U32 nData1, OMX_U32 nData2, OMX_PTR pEventData)
{
    OMX_ERRORTYPE omx_err;
    OMX_U32 ViChn;
    MI_RET mi_err;

    if (pAppData == NULL)
    {
        printf("[%s %d] err Invalid handle!\n", __func__, __LINE__);
        return 1;
    }
    if (eEvent != OMX_EventMstarVideoBufferAvailable)
    {
        if (eEvent != OMX_EventMstarCameraDebugInfoAvailable)
            return OmxComponentEventHandler(pAppData, eEvent, nData1, nData2, pEventData);
        omx_err = OMX_ErrorNone;
        _astViCtx->videoSrc.canSetDebugData = TRUE;
        return omx_err;
    }
    ViChn = OmxPortGetChannel(pAppData, nData1);
    if (ViChn != 0xffffffff)
    {
        CHECK_PARAM_BIG((S32)ViChn, 0, _MI_VI_ChnGetNum(), OMX_ErrorBadParameter);
        mi_err = _MI_VI_DealWithBufferAvailable(ViChn, pEventData);
        if (mi_err != MI_RET_SUCCESS)
            LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
        mi_err = _MI_VI_DealWithShare(ViChn, pEventData);
        if (mi_err != MI_RET_SUCCESS)
            LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
    }
    return OMX_ErrorNone;
}

static OMX_ERRORTYPE _MI_VI_FillBufferDone(OMX_HANDLETYPE hComponent, OMX_PTR pAppData, OMX_BUFFERHEADERTYPE *pBuffer)
{
    OmxComponentBase_t *pComponent = pAppData;
    OMX_ERRORTYPE ret;
    S32 result = 0;
    S32 procParam[5];
    U8 index;

    if (_MI_SYS_IsBypass())
    {
        pBuffer->nFilledLen = 0;
        OMX_FillThisBuffer(hComponent, pBuffer);
        return OMX_ErrorNone;
    }
    if (pBuffer == NULL || pComponent == NULL || hComponent == NULL || pComponent->omx_port == NULL || pBuffer->nOutputPortIndex >= pComponent->port_num || pComponent->omx_port[pBuffer->nOutputPortIndex] == NULL)
    {
        LOG_WARNING(DBG_MODULE_VENC, " %s: pBuffer == %p, pAppData = %p, hComponent = %p, pComponent->omx_port = %p, \t\t\tpBuffer->nOutputPortInde = %lu\n", __func__, pBuffer, pAppData, hComponent, pComponent ? pComponent->omx_port : NULL, pBuffer ? pBuffer->nOutputPortIndex : 0);
        return OMX_ErrorBadParameter;
    }

    for (index = 0; index < pComponent->omx_port[pBuffer->nOutputPortIndex]->buffer_num; index++)
    {
        if (pComponent->omx_port[pBuffer->nOutputPortIndex]->buffer_head == NULL || pComponent->omx_port[pBuffer->nOutputPortIndex]->buffer_head[index] == NULL)
        {
            LOG_WARNING(DBG_MODULE_VENC, " %s: index == %d, pBuffer->nOutputPortInde = %lu, buffer_head = %p\n", __func__, index, pBuffer->nOutputPortIndex, pComponent->omx_port[pBuffer->nOutputPortIndex]->buffer_head);
            return OMX_ErrorBadParameter;
        }
        if (pBuffer->pBuffer == pComponent->omx_port[pBuffer->nOutputPortIndex]->buffer_head[index]->pBuffer)
            break;
    }
    procParam[0] = OmxPortGetChannel(pComponent, pBuffer->nOutputPortIndex);
    procParam[1] = index;
    procParam[2] = pComponent->omx_port[pBuffer->nOutputPortIndex]->buffer_num;
    procParam[3] = 0;
    procParam[4] = MI_OS_GetTime();
    MI_Procfs_SendCmd(CMD_VI_SET_TIMEINFO, (S8 *)procParam, sizeof(procParam));

    ret = OmxComponentFillBufferDone(pComponent, pBuffer, &result);
    procParam[0] = OmxPortGetChannel(pComponent, pBuffer->nOutputPortIndex);
    procParam[1] = 1;
    procParam[2] = 1;
    MI_Procfs_SendCmd(CMD_VI_SET_OMXFILLED, (S8 *)procParam, sizeof(procParam));
    if (result == 0)
        MI_Procfs_SendCmd(CMD_VI_SET_LEFTFRM, (S8 *)procParam, sizeof(procParam));
    else if (result == 1)
        MI_Procfs_SendCmd(CMD_VI_SET_OMXRLS, (S8 *)procParam, sizeof(procParam));
    return ret;
}

MI_RET _MI_VI_Deinit(void)
{
    OMX_ERRORTYPE omx_err;
    MI_RET mi_err;
    S32 viChn;

    if (_astViCtx == NULL)
    {
        printf("[%s %d] %s\n", __func__, __LINE__, "already deinit");
        return MI_RET_SUCCESS;
    }
    if (_astViCtx->viState == MI_STATE_NONE)
    {
        printf("[%s %d] %s\n", __func__, __LINE__, "already deinit");
        return MI_RET_SUCCESS;
    }

    if (_astViCtx->viState != MI_STATE_INITING)
    {
        if (_astViCtx->viState != MI_STATE_RUNING)
        {
            printf("[%s %d] err Invalid param!\n", __func__, __LINE__);
            return MI_RET_INVALID_STATE;
        }
        _astViCtx->viState = MI_STATE_DEINITING;
        for (viChn = 0; viChn < _MI_VI_ChnGetNum(); viChn++)
            MI_VI_DisableChn(viChn);

        if (_astViCtx->videoSrc.jpegDebugData != NULL)
        {
            free(_astViCtx->videoSrc.jpegDebugData);
            _astViCtx->videoSrc.jpegDebugData = NULL;
            _astViCtx->videoSrc.debugDataLen = 0;
        }

        if (_astViCtx->imageSplit.omx_handle != NULL)
        {
            omx_err = OmxTunelDeEstablish((OmxComponentBase_t *)&_astViCtx->videoSrc, _astViCtx->videoSrc.imageSplitPortIndex, (OmxComponentBase_t *)&_astViCtx->imageSplit, 0);
            if (omx_err != OMX_ErrorNone)
                LOG_OMX_ERROR(DBG_MODULE_VI, "OmxTunelDeEstablish", omx_err);
        }
        if (_astViCtx->videoSplit1.omx_handle != NULL)
        {
            omx_err = OmxTunelDeEstablish((OmxComponentBase_t *)&_astViCtx->videoSrc, 1, (OmxComponentBase_t *)&_astViCtx->videoSplit1, 0);
            if (omx_err != OMX_ErrorNone)
                LOG_OMX_ERROR(DBG_MODULE_VI, "OmxTunelDeEstablish", omx_err);
        }

        mi_err = _MI_VI_SetState(OMX_StateIdle);
        if (mi_err != MI_RET_SUCCESS)
            LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
        mi_err = _MI_VI_WaitState(OMX_StateIdle);
        if (mi_err != MI_RET_SUCCESS)
        {
            LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
            return mi_err;
        }
        mi_err = _MI_VI_SetState(OMX_StateLoaded);
        if (mi_err != MI_RET_SUCCESS)
            LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
        mi_err = _MI_VI_WaitState(OMX_StateLoaded);
        if (mi_err != MI_RET_SUCCESS)
        {
            LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
            return mi_err;
        }
    }

    if (_astViCtx->videoSplit1.omx_handle != NULL)
    {
        omx_err = OmxComponentDestroy((OmxComponentBase_t *)&_astViCtx->videoSplit1);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VI, "OmxComponentDestroy", omx_err);
    }
    if (_astViCtx->imageSplit.omx_handle != NULL)
    {
        omx_err = OmxComponentDestroy((OmxComponentBase_t *)&_astViCtx->imageSplit);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VI, "OmxComponentDestroy", omx_err);
    }
    if (_astViCtx->videoSrc.omx_handle != NULL)
    {
        omx_err = OmxComponentDestroy((OmxComponentBase_t *)&_astViCtx->videoSrc);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VI, "OmxComponentDestroy", omx_err);
    }

    _astViCtx->viState = MI_STATE_NONE;
    if (_astViCtx->ispYuvHookLibHandle != NULL)
    {
        dlclose(_astViCtx->ispYuvHookLibHandle);
        _astViCtx->ispYuvHookLibHandle = NULL;
        _astViCtx->ispYuvHook = NULL;
    }
    free(_astViCtx->pChn);
    free(_astViCtx->pChnPath);
    memset(_astViCtx, 0, sizeof(VI_Context_t));
    free(_astViCtx);
    _astViCtx = NULL;
    LOG_INFO(DBG_MODULE_VI, "%s Exit\n", __func__);
    return MI_RET_SUCCESS;
}

static inline MI_RET _MI_VI_InitISPDebugInfo(void)
{
    VI_VideoSrc_t *pVideoSrc = &_astViCtx->videoSrc;
    OMX_VIDEOSRC_CAMERA_DEBUGINFO_CONFIG stCamInfoConfig;
    OMX_VIDEOSRC_CAMERA_DEBUGINFO_SIZE stCamInfoSize;
    OMX_CONFIG_BOOLEANTYPE stCamCaptureCtrl;
    OMX_ERRORTYPE omx_err;

    memset(&stCamInfoConfig, 0, sizeof(stCamInfoConfig));
    memset(&stCamInfoSize, 0, sizeof(stCamInfoSize));
    _setHeader(&stCamInfoSize, sizeof(stCamInfoSize));
    omx_err = OMX_GetParameter(pVideoSrc->omx_handle, OMX_IndexParamCameraDebugInfoSize, &stCamInfoSize);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VI, "OMX_GetParameter", omx_err);

    pVideoSrc->jpegDebugData = malloc(stCamInfoSize.nDebugInfoSize);
    if (pVideoSrc->jpegDebugData == NULL)
    {
        printf("[%s %d] err Invalid handle!\n", __func__, __LINE__);
        return MI_RET_MEMORY_OUT;
    }
    pVideoSrc->debugDataLen = stCamInfoSize.nDebugInfoSize;
    memset(pVideoSrc->jpegDebugData, 0, stCamInfoSize.nDebugInfoSize);

    memset(&stCamInfoConfig, 0, sizeof(stCamInfoConfig));
    _setHeader(&stCamInfoConfig, sizeof(stCamInfoConfig));
    stCamInfoConfig.pvInfoBufStart = pVideoSrc->jpegDebugData;
    stCamInfoConfig.nInfoBufSize = pVideoSrc->debugDataLen;
    omx_err = OMX_SetParameter(pVideoSrc->omx_handle, OMX_IndexParamCameraDebugInfoConfig, &stCamInfoConfig);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VI, "OMX_SetParameter", omx_err);

    memset(&stCamCaptureCtrl, 0, sizeof(stCamCaptureCtrl));
    _setHeader(&stCamCaptureCtrl, sizeof(stCamCaptureCtrl));
    stCamCaptureCtrl.bEnabled = OMX_TRUE;
    omx_err = OMX_SetConfig(pVideoSrc->omx_handle, OMX_IndexConfigCapturing, &stCamCaptureCtrl);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VI, "OMX_SetConfig", omx_err);

    LOG_DEBUG(DBG_MODULE_VI, "%s: init\n", __func__);
    return MI_RET_SUCCESS;
}

static inline OMX_ERRORTYPE _MI_VI_GetSensorInfo(U32 *pWidth, U32 *pHeight)
{
    OMX_PARAM_SENSORMODETYPE stSensorMode;
    OMX_ERRORTYPE omx_err;
    MI_RET mi_err;
    S32 rotation = 0;

    memset(&stSensorMode, 0, sizeof(stSensorMode));
    _setHeader(&stSensorMode, sizeof(stSensorMode));
    omx_err = OMX_GetParameter(_astViCtx->videoSrc.omx_handle, OMX_IndexParamCommonSensorMode, &stSensorMode);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VI, "OMX_GetParameter", omx_err);
    mi_err = MI_ISP_GetRotate(0, &rotation);
    if (mi_err != MI_RET_SUCCESS)
        LOG_MI_ERROR(DBG_MODULE_VI, mi_err);

    if (rotation == 90 || rotation == 270)
    {
        *pWidth = stSensorMode.sFrameSize.nHeight;
        *pHeight = stSensorMode.sFrameSize.nWidth;
    }
    else
    {
        *pWidth = stSensorMode.sFrameSize.nWidth;
        *pHeight = stSensorMode.sFrameSize.nHeight;
    }
    return omx_err;
}

static inline MI_RET _MI_VI_VideoSourceInit(void)
{
    OMX_ERRORTYPE omx_err;
    MI_RET mi_err;
    OMX_U32 nWidth;
    OMX_U32 nHeight;
    OMX_COLOR_FORMATTYPE eColorFormat;
    OmxComponentBase_t *pComponent = (OmxComponentBase_t *)&_astViCtx->videoSrc;
    S32 procParam[1];
    F32 fpsBase;
    U32 nSensorWidth;
    U32 nSensorHeight;

    fpsBase = (_MI_OS_GetProp_S32("mi.vi.sensor.fpsbase", 1) != 1) ? 1.0f : 1000.0f;

    if (_astViCtx->pChn[0].attr.destSize.width == 0 || _astViCtx->pChn[0].attr.destSize.height == 0)
    {
        _MI_VI_GetSensorInfo(&nSensorWidth, &nSensorHeight);
        _astViCtx->pChn[0].attr.destSize.width = (nSensorWidth + 15) & ~15;
        _astViCtx->pChn[0].attr.destSize.height = nSensorHeight;
    }
    if (_astViCtx->pChn[0].attr.pixFormat == COLOR_FormatUnused)
        _astViCtx->pChn[0].attr.pixFormat = COLOR_FormatYUV420SemiPlanar;
    if (_astViCtx->pChn[2].attr.pixFormat == COLOR_FormatUnused)
        _astViCtx->pChn[2].attr.pixFormat = COLOR_FormatYUV420SemiPlanar;
    _MI_VI_UpdateSubVideo();

    eColorFormat = _MI_ColorFormatToOmx(_astViCtx->pChn[0].attr.pixFormat);
    nWidth = _astViCtx->pChn[0].attr.destSize.width;
    nHeight = _astViCtx->pChn[0].attr.destSize.height;
    if (_MI_OS_GetProp_S32("mi.video.height.force.aligned32", 0) == 1)
        nHeight = (nHeight + 31) & ~31;
    omx_err = OmxPortSet(pComponent, 0, eColorFormat, OMX_IMAGE_CodingUnused, nWidth, nHeight, 0);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VI, "OmxPortSet", omx_err);

    nWidth = vsrc_vgaport_width;
    nHeight = vsrc_vgaport_height;
    omx_err = OmxPortSet(pComponent, 1, OMX_COLOR_FormatYUV420SemiPlanar, OMX_IMAGE_CodingUnused, nWidth, nHeight, 0);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VI, "OmxPortSet", omx_err);

    nWidth = vsrc_vgaport_width;
    nHeight = vsrc_vgaport_height;
    LOG_INFO(DBG_MODULE_VI, "%s VGA_HYBRID port = %d\n", __func__, _MI_VI_GetVsrcPort(2));
    omx_err = OmxPortSet(pComponent, _MI_VI_GetVsrcPort(2), OMX_COLOR_FormatYUV420SemiPlanar, OMX_IMAGE_CodingUnused, nWidth, nHeight, 0);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VI, "OmxPortSet", omx_err);

    nWidth = _astViCtx->pChn[0].attr.destSize.width;
    nHeight = _astViCtx->pChn[0].attr.destSize.height;
    if (_MI_OS_GetProp_S32("mi.video.height.force.aligned32", 0) == 1)
        nHeight = (nHeight + 31) & ~31;
    LOG_INFO(DBG_MODULE_VI, "%s JPG port = %d\n", __func__, _MI_VI_GetVsrcPort(3));
    omx_err = OmxPortSet(pComponent, _MI_VI_GetVsrcPort(3), OMX_COLOR_FormatYUV420SemiPlanar, OMX_IMAGE_CodingUnused, nWidth, nHeight, 0);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VI, "OmxPortSet", omx_err);

    mi_err = _MI_VI_SetSensorFrameRate(_astViCtx->devAttr.sensorFrameRate * fpsBase);
    if (mi_err != MI_RET_SUCCESS)
        LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
    procParam[0] = _astViCtx->devAttr.sensorFrameRate;
    MI_Procfs_SendCmd(CMD_VIDEV_SET_SENSOR_FPS, (S8 *)procParam, sizeof(procParam));

    if (_MI_SYS_IsIspDebug_Enable())
    {
        mi_err = _MI_VI_InitISPDebugInfo();
        if (mi_err != MI_RET_SUCCESS)
            LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
    }
    LOG_DEBUG(DBG_MODULE_VI, "------------------------------------%s Init Done-----------------------------------------\n", OmxComponentGetName(pComponent));
    return mi_err;
}

MI_RET _MI_VI_InitAllComponent(void)
{
    MI_RET mi_err;

    mi_err = _MI_VI_VideoSourceInit();
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
        return mi_err;
    }
    if (_astViCtx->videoSplit1.omx_handle != NULL)
    {
        mi_err = _MI_VI_SplitterInit((OmxComponentBase_t *)&_astViCtx->videoSplit1, _astViCtx->videoSplit1.bBufferReuse);
        if (mi_err != MI_RET_SUCCESS)
        {
            LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
            return mi_err;
        }
    }
    if (_astViCtx->imageSplit.omx_handle != NULL)
    {
        mi_err = _MI_VI_SplitterInit((OmxComponentBase_t *)&_astViCtx->imageSplit, FALSE);
        if (mi_err != MI_RET_SUCCESS)
        {
            LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
            return mi_err;
        }
    }
    return MI_RET_SUCCESS;
}

/* the component of a step on the way of a channel */
#define PATH_SRC 0
#define PATH_VIDEO_SPLIT 1
#define PATH_IMAGE_SPLIT 2
#define PATH_END {-1, -1}
#define PATH_NONE {{PATH_END, PATH_END, PATH_END}}

MI_RET _MI_VI_Init(void)
{
    OMX_ERRORTYPE omx_err;
    MI_RET mi_err;
    S32 eSourceType;
    S32 eVcropJpegPort;
    S32 isplType;
    U32 chn_num;
    S8 ispPath[92];

    LOG_DEBUG(DBG_MODULE_VI, "%s %d Enter\n", __func__, __LINE__);
    if (_astViCtx != NULL)
    {
        LOG_ERROR(DBG_MODULE_VI, " %s: vi has inited\n", __func__);
        return MI_RET_FAIL;
    }

    _astViCtx = malloc(sizeof(VI_Context_t));
    if (_astViCtx == NULL)
    {
        LOG_ERROR(DBG_MODULE_VI, " %s: MI_SYS_Malloc ViContext failed\n", __func__);
        goto err;
    }
    memset(_astViCtx, 0, sizeof(VI_Context_t));
    _astViCtx->viState = MI_STATE_INITING;
    _astViCtx->bShrinkMem = _MI_OS_GetProp_S32("mi.sys.shrink_mem", 0);
    LOG_INFO(DBG_MODULE_VI, "bShrinkMem:%d\n", _astViCtx->bShrinkMem);

    eSourceType = _MI_OS_GetProp_S32("mi.vi.src", 0);
    mi_err = _MI_OSD_Init_Prop(eSourceType);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
        goto err;
    }
    eVcropJpegPort = _MI_OS_GetProp_S32("mi.vi.vcrop.jpeg.port", 4);
    omx_err = OmxComponentCreate((OmxComponentBase_t *)&_astViCtx->videoSrc, eSourceType, 0, &vi_component_callback);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VI, "OmxComponentCreate", omx_err);
        goto err;
    }
    if (_MI_OS_GetProp_S32("mi.vi.img.sub", 1))
    {
        isplType = (eSourceType > 4) ? OMX_COMPONENT_VSPL_IMAGE_SHRINK : OMX_COMPONENT_VSPL_IMAGE;
        omx_err = OmxComponentCreate((OmxComponentBase_t *)&_astViCtx->imageSplit, isplType, 0, &vi_component_callback);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_VI, "OmxComponentCreate", omx_err);
            goto err;
        }
    }
    if (_MI_OS_GetProp_S32("mi.vi.video.sub", 1))
    {
        omx_err = OmxComponentCreate((OmxComponentBase_t *)&_astViCtx->videoSplit1, OMX_COMPONENT_VSPL_VIDEO, 0, &vi_component_callback);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_VI, "OmxComponentCreate", omx_err);
            goto err;
        }
        _astViCtx->videoSplit1.bBufferReuse = _MI_OS_GetProp_S32("mi.vi.sub.reuse", 0);
    }

    memset(ispPath, 0, sizeof(ispPath));
    _MI_property_get("mi.vi.yuvmon.pat", ispPath, NULL);
    strcat(ispPath, "/libyuvmon.so");
    _astViCtx->ispYuvHookLibHandle = dlopen(ispPath, RTLD_NOW);
    if (_astViCtx->ispYuvHookLibHandle != NULL)
    {
        _astViCtx->ispYuvHook = (_MI_VI_YuvHook)dlsym(_astViCtx->ispYuvHookLibHandle, "yuvmon");
        LOG_DEBUG(DBG_MODULE_VI, "ispYuvHook:%p\n", _astViCtx->ispYuvHook);
    }

    if (eSourceType == 3 || eSourceType == 0)
        _astViCtx->videoSrc.imageSplitPortIndex = 3;
    else if (eSourceType == 5)
        _astViCtx->videoSrc.imageSplitPortIndex = 4;

    _astViCtx->pChnPath = malloc(9 * sizeof(VI_ChnPathInfo_t));
    if (eSourceType == 3 || eSourceType == 0)
    {
        VI_ChnPathInfo_t channel_path_cam[9] = {
            {{{PATH_SRC, 0}, PATH_END, PATH_END}},
            {{{PATH_SRC, 2}, PATH_END, PATH_END}},
            {{{PATH_SRC, _astViCtx->videoSrc.imageSplitPortIndex}, PATH_END, PATH_END}},
            {{{PATH_SRC, 1}, PATH_END, PATH_END}},
            PATH_NONE, PATH_NONE, PATH_NONE, PATH_NONE, PATH_NONE
        };

        _astViCtx->chnNum = 5;
        memcpy(_astViCtx->pChnPath, channel_path_cam, _MI_VI_ChnGetNum() * sizeof(VI_ChnPathInfo_t));
    }
    else if (eSourceType == 2)
    {
        VI_ChnPathInfo_t channel_path[9] = {
            {{{PATH_SRC, 3}, PATH_END, PATH_END}},
            {{{PATH_SRC, 2}, PATH_END, PATH_END}},
            {{{PATH_SRC, 0}, PATH_END, PATH_END}},
            {{{PATH_SRC, 1}, PATH_END, PATH_END}},
            PATH_NONE, PATH_NONE, PATH_NONE, PATH_NONE, PATH_NONE
        };

        _astViCtx->chnNum = 5;
        memcpy(_astViCtx->pChnPath, channel_path, _MI_VI_ChnGetNum() * sizeof(VI_ChnPathInfo_t));
    }
    else if (eSourceType == 4)
    {
        VI_ChnPathInfo_t channel_path_cam_vcrop[9] = {
            {{{PATH_SRC, 0}, PATH_END, PATH_END}},
            {{{PATH_SRC, 2}, PATH_END, PATH_END}},
            {{{PATH_SRC, eVcropJpegPort}, PATH_END, PATH_END}},
            {{{PATH_SRC, 1}, PATH_END, PATH_END}},
            PATH_NONE, PATH_NONE, PATH_NONE, PATH_NONE, PATH_NONE
        };

        _astViCtx->chnNum = 5;
        memcpy(_astViCtx->pChnPath, channel_path_cam_vcrop, _MI_VI_ChnGetNum() * sizeof(VI_ChnPathInfo_t));
    }

    if (_astViCtx->imageSplit.omx_handle != NULL)
    {
        if (_astViCtx->videoSrc.omx_type == OMX_COMPONENT_VSRC_CAMERA)
        {
            VI_ChnPathInfo_t channel_path_img = {{{PATH_SRC, _astViCtx->videoSrc.imageSplitPortIndex}, {PATH_IMAGE_SPLIT, 0}, {PATH_IMAGE_SPLIT, 1}}};

            _astViCtx->pChnPath[2] = channel_path_img;
        }
        else if (_astViCtx->videoSrc.omx_type == OMX_COMPONENT_VSRC_IVGA)
        {
            VI_ChnPathInfo_t channel_path_img = {{{PATH_SRC, 2}, {PATH_IMAGE_SPLIT, 0}, {PATH_IMAGE_SPLIT, 1}}};

            _astViCtx->pChnPath[1] = channel_path_img;
            _astViCtx->videoSrc.imageSplitPortIndex = 2;
        }
        else if (_astViCtx->videoSrc.omx_type == OMX_COMPONENT_VSRC_VCROP)
        {
            VI_ChnPathInfo_t channel_path_img = {{{PATH_SRC, eVcropJpegPort}, {PATH_IMAGE_SPLIT, 0}, {PATH_IMAGE_SPLIT, 1}}};

            _astViCtx->pChnPath[2] = channel_path_img;
            _astViCtx->videoSrc.imageSplitPortIndex = eVcropJpegPort;
        }
    }
    if (_astViCtx->videoSplit1.omx_handle != NULL)
    {
        VI_ChnPathInfo_t channel_path_vid[4] = {
            {{{PATH_SRC, 1}, {PATH_VIDEO_SPLIT, 0}, {PATH_VIDEO_SPLIT, 1}}},
            {{{PATH_SRC, 1}, {PATH_VIDEO_SPLIT, 0}, {PATH_VIDEO_SPLIT, 2}}},
            {{{PATH_SRC, 1}, {PATH_VIDEO_SPLIT, 0}, {PATH_VIDEO_SPLIT, 3}}},
            {{{PATH_SRC, 1}, {PATH_VIDEO_SPLIT, 0}, {PATH_VIDEO_SPLIT, 4}}}
        };

        _astViCtx->chnNum = 7;
        memcpy(&_astViCtx->pChnPath[3], channel_path_vid, sizeof(channel_path_vid));
    }
    if (_astViCtx->imageSplit.omx_handle != NULL)
    {
        chn_num = _MI_VI_ChnGetNum();
        if (_astViCtx->videoSrc.omx_type == OMX_COMPONENT_VSRC_CAMERA)
        {
            VI_ChnPathInfo_t channel_path_img[2] = {
                {{{PATH_SRC, 3}, {PATH_IMAGE_SPLIT, 0}, {PATH_IMAGE_SPLIT, 2}}},
                {{{PATH_SRC, 3}, {PATH_IMAGE_SPLIT, 0}, {PATH_IMAGE_SPLIT, 3}}}
            };

            memcpy(&_astViCtx->pChnPath[chn_num], channel_path_img, sizeof(channel_path_img));
        }
        else if (_astViCtx->videoSrc.omx_type == OMX_COMPONENT_VSRC_IVGA)
        {
            VI_ChnPathInfo_t channel_path_img[2] = {
                {{{PATH_SRC, 2}, {PATH_IMAGE_SPLIT, 0}, {PATH_IMAGE_SPLIT, 2}}},
                {{{PATH_SRC, 2}, {PATH_IMAGE_SPLIT, 0}, {PATH_IMAGE_SPLIT, 3}}}
            };

            memcpy(&_astViCtx->pChnPath[chn_num], channel_path_img, sizeof(channel_path_img));
        }
        _astViCtx->chnNum = chn_num + 2;
    }

    _astViCtx->pChn = malloc(_MI_VI_ChnGetNum() * sizeof(VI_Channel_t));
    memset(_astViCtx->pChn, 0, _MI_VI_ChnGetNum() * sizeof(VI_Channel_t));
    _MI_VI_UpdateSubVideo();
    LOG_INFO(DBG_MODULE_VI, "chnNum:%u\n", _MI_VI_ChnGetNum());
    return MI_RET_SUCCESS;

err:
    mi_err = _MI_VI_Deinit();
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
        return mi_err;
    }
    LOG_ERROR(DBG_MODULE_VI, " %s: init failed\n", __func__);
    return MI_RET_FAIL;
}

BOOL _MI_VI_ChnIsEnable(S32 ViChn)
{
    return _astViCtx != NULL && _astViCtx->pChn[ViChn].enable;
}

/* an image port gives one picture for each trigger */
static inline MI_RET _MI_VI_SnapshotToggle(S32 ViChn, const char *func)
{
    OmxComponentBase_t *pComponent = NULL;
    S32 port_index = -1;
    MI_RET mi_err;
    OMX_ERRORTYPE omx_err;
    OMX_CONFIG_SNAPSHOT_TRIGGER stSnapshotTrigger;

    memset(&stSnapshotTrigger, 0, sizeof(stSnapshotTrigger));
    _setHeader(&stSnapshotTrigger, sizeof(stSnapshotTrigger));
    if (_astViCtx->videoSrc.omx_type < 5)
    {
        stSnapshotTrigger.nPortIndex = _MI_VI_GetVideoSrcPortByChannel(ViChn);
        omx_err = OMX_SetConfig(_astViCtx->videoSrc.omx_handle, OMX_IndexConfigSnapshotToggle, &stSnapshotTrigger);
        if (omx_err != OMX_ErrorNone)
            LOG_ERROR(DBG_MODULE_VI, "[%s:%d] %s err=%s\n", func, __LINE__, "OmxPortGetDomain", OmxErrorToString(omx_err));
    }
    else
    {
        mi_err = _MI_VI_GetLastComponentAndPortByChannel(ViChn, &pComponent, &port_index);
        if (mi_err != MI_RET_SUCCESS)
        {
            LOG_ERROR(DBG_MODULE_VI, "[%s:%d] err=%d\n", func, __LINE__, mi_err);
            return mi_err;
        }
        stSnapshotTrigger.nPortIndex = port_index;
        omx_err = OMX_SetConfig(pComponent->omx_handle, OMX_IndexConfigSnapshotToggle, &stSnapshotTrigger);
        if (omx_err != OMX_ErrorNone)
            LOG_ERROR(DBG_MODULE_VI, "[%s:%d] %s err=%s\n", func, __LINE__, "OmxPortGetDomain", OmxErrorToString(omx_err));
    }
    LOG_DEBUG(DBG_MODULE_VI, "%s: ViChn:%d SnapshotToggle:%lu\n", func, ViChn, stSnapshotTrigger.nPortIndex);
    return MI_RET_SUCCESS;
}

#define VI_WAIT_STEP_MS 20

/*
 * Called with the mutex of the channel. While it waits it gives the mutex away after each step, so that other threads
 * can release frames or disable the channel.
 */
static MI_RET _MI_VI_GetFrameTimeOut(S32 ViChn, VideoFrameInfo_t *pstFrameInfo, S32 milliSec)
{
    OmxComponentBase_t *pComponent = NULL;
    OmxPortBase_t *omx_port;
    S32 port_index = -1;
    OmxFrame_t *omx_frame;
    MI_RET mi_err;
    OMX_ERRORTYPE omx_err;
    OMX_PORTDOMAINTYPE eDomain = OMX_PortDomainOther;
    S32 procParam[5];
    S32 left = milliSec;
    S32 step;
    U8 index;

    mi_err = _MI_VI_GetLastComponentAndPortByChannel(ViChn, &pComponent, &port_index);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
        return mi_err;
    }
    omx_err = OmxPortGetDomain(pComponent, port_index, &eDomain);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VI, "OmxPortGetDomain", omx_err);
    if (eDomain == OMX_PortDomainImage)
    {
        mi_err = _MI_VI_SnapshotToggle(ViChn, __func__);
        if (mi_err != MI_RET_SUCCESS)
            return mi_err;
    }

    omx_port = pComponent->omx_port[port_index];
    MI_OS_MutexLock(omx_port->omx_buffer_mutex);
    while ((omx_frame = OmxFrameQueueDequeue(omx_port->frame_queue)) == NULL && left != 0 && omx_port->frame_queue != NULL)
    {
        step = (left < 0 || left > VI_WAIT_STEP_MS) ? VI_WAIT_STEP_MS : left;
        mi_err = MI_OS_CondTimedwait(omx_port->omx_buffer_cond, omx_port->omx_buffer_mutex, step);
        if (mi_err == MI_RET_SUCCESS)
            continue;
        if (mi_err != MI_RET_TIMEOUT)
            break;
        if (left > 0)
            left -= step;
        MI_OS_MutexUnlock(omx_port->omx_buffer_mutex);
        pthread_mutex_unlock(&vi_chn_mutex[ViChn]);
        usleep(1000); /* a waiting thread gets the mutex */
        pthread_mutex_lock(&vi_chn_mutex[ViChn]);
        if (!_MI_VI_ChnIsEnable(ViChn) || _MI_VI_GetLastComponentAndPortByChannel(ViChn, &pComponent, &port_index) != MI_RET_SUCCESS)
        {
            pstFrameInfo->vFrame.data1 = 0;
            pstFrameInfo->vFrame.data2 = 0;
            return MI_RET_FAIL;
        }
        omx_port = pComponent->omx_port[port_index];
        MI_OS_MutexLock(omx_port->omx_buffer_mutex);
    }
    if (omx_frame == NULL)
    {
        pstFrameInfo->vFrame.data1 = 0;
        pstFrameInfo->vFrame.data2 = 0;
        MI_OS_MutexUnlock(omx_port->omx_buffer_mutex);
        LOG_WARNING(DBG_MODULE_VI, "ViChn:%d can't get buffer,milliSec = %d\n", ViChn, milliSec);
        return MI_RET_FAIL;
    }
    pstFrameInfo->vFrame.bufAddr = omx_frame->buffer_info->pBuffer;
    pstFrameInfo->vFrame.bufLen = omx_frame->buffer_info->nFilledLen;
    pstFrameInfo->vFrame.pts = omx_frame->buffer_info->nTimeStamp;
    pstFrameInfo->vFrame.data1 = (U32)omx_frame->omx_component;
    pstFrameInfo->vFrame.data2 = (U32)omx_frame->buffer_info;
    MI_OS_MutexUnlock(omx_port->omx_buffer_mutex);

    procParam[0] = ViChn;
    procParam[1] = 1;
    procParam[2] = 1;
    MI_Procfs_SendCmd(CMD_VI_SET_USERGET, (S8 *)procParam, sizeof(procParam));
    MI_Procfs_SendCmd(CMD_VI_SET_USERCNT, (S8 *)procParam, sizeof(procParam));
    procParam[1] = 2;
    MI_Procfs_SendCmd(CMD_VI_SET_LEFTFRM, (S8 *)procParam, sizeof(procParam));

    for (index = 0; index < pComponent->omx_port[port_index]->buffer_num; index++)
    {
        if (omx_frame->buffer_info->pBuffer == pComponent->omx_port[port_index]->buffer_head[index]->pBuffer)
            break;
    }
    procParam[0] = ViChn;
    procParam[1] = index;
    procParam[2] = pComponent->omx_port[port_index]->buffer_num;
    procParam[3] = 1;
    procParam[4] = MI_OS_GetTime();
    MI_Procfs_SendCmd(CMD_VI_SET_TIMEINFO, (S8 *)procParam, sizeof(procParam));

    g_vi_frame_num[ViChn]++;
    g_vi_frame_size[ViChn] += pstFrameInfo->vFrame.bufLen;
    if (g_vi_frame_num[ViChn] % 30 == 0)
    {
        procParam[0] = ViChn;
        procParam[1] = g_vi_frame_num[ViChn];
        procParam[2] = MI_OS_GetTime();
        procParam[3] = g_vi_frame_size[ViChn];
        MI_Procfs_SendCmd(CMD_VI_GET_FRAMERATE, (S8 *)procParam, 16);
        g_vi_frame_num[ViChn] = 0;
        g_vi_frame_size[ViChn] = 0;
    }
    return MI_RET_SUCCESS;
}

MI_RET _MI_VI_ReleaseFrame(S32 ViChn, VideoFrameInfo_t *pstFrameInfo)
{
    OmxComponentBase_t *pComponent = (OmxComponentBase_t *)pstFrameInfo->vFrame.data1;
    OMX_BUFFERHEADERTYPE *pBuffer = (OMX_BUFFERHEADERTYPE *)pstFrameInfo->vFrame.data2;
    OMX_ERRORTYPE omx_err;
    MI_RET mi_err = MI_RET_SUCCESS;
    S32 procParam[5];
    U8 index;

    omx_err = OmxComponentFillBuffer(pComponent, pBuffer);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VI, "OmxComponentFillBuffer", omx_err);
        return MI_RET_FAIL;
    }
    procParam[0] = ViChn;
    procParam[1] = 1;
    procParam[2] = 1;
    MI_Procfs_SendCmd(CMD_VI_SET_OMXRLS, (S8 *)procParam, sizeof(procParam));
    MI_Procfs_SendCmd(CMD_VI_SET_USERRLS, (S8 *)procParam, sizeof(procParam));
    procParam[1] = 2;
    MI_Procfs_SendCmd(CMD_VI_SET_USERCNT, (S8 *)procParam, sizeof(procParam));

    for (index = 0; index < pComponent->omx_port[pBuffer->nOutputPortIndex]->buffer_num; index++)
    {
        if (pBuffer->pBuffer == pComponent->omx_port[pBuffer->nOutputPortIndex]->buffer_head[index]->pBuffer)
            break;
    }
    procParam[0] = ViChn;
    procParam[1] = index;
    procParam[2] = 0;
    procParam[3] = 2;
    procParam[4] = MI_OS_GetTime();
    MI_Procfs_SendCmd(CMD_VI_SET_TIMEINFO, (S8 *)procParam, sizeof(procParam));
    return mi_err;
}

MI_RET _MI_VI_AddExtFrameInfo(S32 ViChn, VideoFrameInfoEx_t *pstFrameInfo)
{
    OMX_BUFFERHEADERTYPE *pBuffer;
    MST_KMA *pKma;
    MS_DMA_LAYOUT_INFO *pAddrInfo;
    OmxComponentBase_t *pComponent = NULL;
    S32 port_index = -1;
    U32 width = 0;
    U32 height = 0;
    OMX_ERRORTYPE omx_err;
    MI_RET mi_err;

    CHECK_HANDLE(_astViCtx, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(pstFrameInfo, MI_RET_BAD_PARAMETER);
    CHECK_PARAM(ViChn, 0, _MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    pBuffer = (OMX_BUFFERHEADERTYPE *)pstFrameInfo->basicInfo.vFrame.data2;
    CHECK_HANDLE(pBuffer, MI_RET_BAD_PARAMETER);
    mi_err = _MI_VI_GetLastComponentAndPortByChannel(ViChn, &pComponent, &port_index);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
        return mi_err;
    }
    omx_err = OmxPortGetOutputSize(pComponent, port_index, (OMX_U32 *)&width, (OMX_U32 *)&height);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_WARNING(DBG_MODULE_VI, " %s OmxPortGetOutputSize omx_err = %d\n", __func__, omx_err);
        return MI_RET_FAIL;
    }
    pKma = pBuffer->pAppPrivate;
    pAddrInfo = &pKma->stDMALayoutInfo;
    pstFrameInfo->extInfo.yOffset = (U32)pAddrInfo->pLuma - (U32)pKma->pPhys;
    pstFrameInfo->extInfo.uvOffset = (U32)pAddrInfo->pChroma - (U32)pKma->pPhys;
    pstFrameInfo->extInfo.pixFormat = _astViCtx->pChn[ViChn].attr.pixFormat;
    pstFrameInfo->extInfo.width = width;
    pstFrameInfo->extInfo.height = height;
    pstFrameInfo->extInfo.pitch = (width + 15) & ~15;
    pstFrameInfo->extInfo.seqNum = 0;
    return MI_RET_SUCCESS;
}

MI_RET MI_VI_GetFrameEx(VI_CHN ViChn, VideoFrameInfoEx_t *pstFrameInfo)
{
    return MI_VI_GetFrameTimeOutEx(ViChn, pstFrameInfo, 0xffffffff);
}

MI_RET MI_VI_GetFrameTimeOutEx(VI_CHN ViChn, VideoFrameInfoEx_t *pstFrameInfo, U32 u32MilliSec)
{
    MI_RET mi_err;

    mi_err = MI_VI_GetFrameTimeOut(ViChn, &pstFrameInfo->basicInfo, u32MilliSec);
    if (mi_err != MI_RET_SUCCESS)
        return mi_err;
    mi_err = _MI_VI_AddExtFrameInfo(ViChn, pstFrameInfo);
    if (mi_err != MI_RET_SUCCESS)
        MI_VI_ReleaseFrame(ViChn, &pstFrameInfo->basicInfo);
    return mi_err;
}

MI_RET MI_VI_ReleaseFrameEx(VI_CHN ViChn, VideoFrameInfoEx_t *pstFrameInfo)
{
    if (pstFrameInfo == NULL)
    {
        printf("[%s %d] err Invalid handle!\n", __func__, __LINE__);
        return MI_RET_BAD_PARAMETER;
    }
    return MI_VI_ReleaseFrame(ViChn, &pstFrameInfo->basicInfo);
}

MI_RET MI_VI_ReleaseMutiFrame(VI_CHN ViChn, VideoFrameInfo_t *pstFrameInfo, U32 restFrameNum)
{
    OmxComponentBase_t *pComponent = NULL;
    MI_RET mi_err;
    OmxPortBase_t *omx_port;
    S32 port_index = -1;
    S32 i;
    U32 viFrameNum;
    VideoFrameInfo_t restFrame;

    mi_err = _MI_VI_GetLastComponentAndPortByChannel(ViChn, &pComponent, &port_index);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
        return mi_err;
    }
    CHECK_TYPE((U32)pComponent == pstFrameInfo->vFrame.data1, MI_RET_BAD_PARAMETER);
    mi_err = _MI_VI_ReleaseFrame(ViChn, pstFrameInfo);
    omx_port = pComponent->omx_port[port_index];
    MI_OS_MutexLock(omx_port->omx_buffer_mutex);
    viFrameNum = OmxFrameQueueSize(omx_port->frame_queue);
    MI_OS_MutexUnlock(omx_port->omx_buffer_mutex);
    for (i = 0; i < (S32)(viFrameNum - restFrameNum); i++)
    {
        mi_err = _MI_VI_GetFrameTimeOut(ViChn, &restFrame, 0);
        if (mi_err == MI_RET_SUCCESS)
            mi_err = _MI_VI_ReleaseFrame(ViChn, &restFrame);
    }
    return mi_err;
}

MI_RET _MI_VI_RegistBufCB(S32 ViChn, bufferAvailableCallBack callback, void *userData)
{
    CHECK_PARAM(ViChn, 0, _MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(callback, MI_RET_BAD_PARAMETER);
    pthread_mutex_lock(&vi_chn_mutex[ViChn]);
    _astViCtx->pChn[ViChn].callback = callback;
    _astViCtx->pChn[ViChn].callbackData = userData;
    pthread_mutex_unlock(&vi_chn_mutex[ViChn]);
    return MI_RET_SUCCESS;
}

MI_RET _MI_VI_UnregistBufCB(S32 ViChn)
{
    CHECK_PARAM(ViChn, 0, _MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    pthread_mutex_lock((vi_chn_mutex + ViChn));
    _astViCtx->pChn[ViChn].callback = (bufferAvailableCallBack)0;
    _astViCtx->pChn[ViChn].callbackData = NULL;
    pthread_mutex_unlock((vi_chn_mutex + ViChn));
    return MI_RET_SUCCESS;
}

MI_RET _MI_VI_GetIspData(S8 **pData, S32 *len)
{
    CHECK_HANDLE(_astViCtx, MI_RET_INVALID_STATE);
    *pData = _astViCtx->videoSrc.jpegDebugData;
    *len = _astViCtx->videoSrc.debugDataLen;
    LOG_DEBUG(DBG_MODULE_VI, "%s:%d pData:%p len:%d\n", __func__, __LINE__, *pData, *len);
    return MI_RET_SUCCESS;
}

OMX_HANDLETYPE _MI_Private_GetViComponent()
{
    if (_astViCtx == NULL)
        return NULL;
    return _astViCtx->videoSrc.omx_handle;
}

MI_RET _MI_VI_SetResolution(S32 ViChn, U32 nWidth, U32 nHeight)
{
    MI_RET mi_err;
    OmxComponentBase_t *pComponent = NULL;
    S32 port_index = -1;
    OMX_PARAM_PORTDEFINITIONTYPE port_param;
    OMX_ERRORTYPE omx_err;
    S32 portType;
    OMX_FRAMESIZETYPE stFrameSize;
    int procParam[3];
    BOOL bResetGop = FALSE;
    S32 nUnbind;

    nUnbind = _MI_OS_GetProp_S32("mi.vi.mian.stream.unbind", 0);
    LOG_DEBUG(DBG_MODULE_VI, "[%s] chn:%d nWidth = %u nHeight = %u\n", __func__, ViChn, nWidth, nHeight);
    mi_err = _MI_VI_GetLastComponentAndPortByChannel(ViChn, &pComponent, &port_index);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
        return mi_err;
    }

    portType = OmxPortGetType(pComponent->omx_type, port_index);
    if ((portType & 3) == 3 && nUnbind == 0)
    {
        if (port_index != 0)
        {
            LOG_ERROR(DBG_MODULE_VI, "%s port_index = %u\n", __func__, port_index);
            mi_err = MI_RET_NOT_SUPPORT;
            goto exit;
        }
        _MI_OSD_BeforeChangeCanvasSize(ViChn, nWidth, nHeight, &bResetGop);
        memset(&stFrameSize, 0, sizeof(stFrameSize));
        _setHeader(&stFrameSize, sizeof(stFrameSize));
        stFrameSize.nPortIndex = port_index;
        stFrameSize.nWidth = nWidth;
        stFrameSize.nHeight = nHeight;
        omx_err = OMX_SetConfig(pComponent->omx_handle, OMX_IndexConfigCommonOutputSize, &stFrameSize);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VI, "OMX_SetConfig", omx_err);
        else
        {
            memset(&port_param, 0, sizeof(port_param));
            _setHeader(&port_param, sizeof(port_param));
            port_param.nPortIndex = port_index;
            omx_err = OMX_GetParameter(pComponent->omx_handle, OMX_IndexParamPortDefinition, &port_param);
            if (omx_err != OMX_ErrorNone)
                LOG_OMX_ERROR(DBG_MODULE_VI, "OMX_GetParameter", omx_err);
        }
        _MI_OSD_AfterChangeCanvasSize(ViChn, nWidth, nHeight, bResetGop);

        if (port_param.format.video.nFrameWidth != nWidth || port_param.format.video.nFrameHeight != nHeight)
        {
            LOG_ERROR(DBG_MODULE_VI, "[%s %d] vFrameWidth = %lu width = %u\n", __func__, __LINE__, port_param.format.video.nFrameWidth, nWidth);
            LOG_ERROR(DBG_MODULE_VI, "[%s %d] vFrameHeight = %lu height = %u\n", __func__, __LINE__, port_param.format.video.nFrameHeight, nHeight);
            mi_err = MI_RET_FAIL;
            goto exit;
        }
        LOG_INFO(DBG_MODULE_VI, "set vi chn:%d (%ux%u)->(%lux%lu)\n", ViChn, _astViCtx->pChn[ViChn].attr.destSize.width, _astViCtx->pChn[ViChn].attr.destSize.height, port_param.format.video.nFrameWidth, port_param.format.video.nFrameHeight);
        _astViCtx->pChn[ViChn].attr.destSize.width = port_param.format.video.nFrameWidth;
        _astViCtx->pChn[ViChn].attr.destSize.height = port_param.format.video.nFrameHeight;

        if (_astViCtx->imageSplit.omx_handle != NULL && (portType & 4))
        {
            OMX_U32 src_width;
            OMX_U32 src_height;
            OMX_CONFIG_RECTTYPE dstRect;

            omx_err = OmxPortGetSize((OmxComponentBase_t *)&_astViCtx->videoSrc, _astViCtx->videoSrc.imageSplitPortIndex, &src_width, &src_height);
            if (omx_err != OMX_ErrorNone)
                LOG_OMX_ERROR(DBG_MODULE_VI, "OmxPortGetSize", omx_err);
            memset(&dstRect, 0, sizeof(dstRect));
            _setHeader(&dstRect, sizeof(dstRect));
            dstRect.nWidth = src_width;
            dstRect.nHeight = src_height;
            omx_err = OMX_GetConfig(_astViCtx->imageSplit.omx_handle, OMX_IndexConfigCommonInputCrop, &dstRect);
            if (omx_err != OMX_ErrorNone)
                LOG_OMX_ERROR(DBG_MODULE_VI, "OMX_SetConfig", omx_err);
            LOG_WARNING(DBG_MODULE_VI, " %s reset imagesplit input (%lux%lu)->(%lux%lu)!!\n", __func__, dstRect.nWidth, dstRect.nHeight, src_width, src_height);
            if (dstRect.nWidth != src_width || dstRect.nHeight != src_height)
            {
                OMX_CONFIG_RECTTYPE srcRect;

                memset(&srcRect, 0, sizeof(srcRect));
                _setHeader(&srcRect, sizeof(srcRect));
                srcRect.nWidth = src_width;
                srcRect.nHeight = src_height;
                omx_err = OMX_SetConfig(_astViCtx->imageSplit.omx_handle, OMX_IndexConfigCommonInputCrop, &srcRect);
                if (omx_err != OMX_ErrorNone)
                    LOG_OMX_ERROR(DBG_MODULE_VI, "OMX_SetConfig", omx_err);
                LOG_INFO(DBG_MODULE_VI, "set imagesplit input (%lux%lu)->(%lux%lu)!!\n", dstRect.nWidth, dstRect.nHeight, src_width, src_height);
            }
        }
    }
    else if ((portType & 3) != 3 && (portType & 2) && nUnbind == 0)
    {
        if (port_index != 3)
        {
            LOG_ERROR(DBG_MODULE_VI, "%s port_index = %u\n", __func__, port_index);
            mi_err = MI_RET_NOT_SUPPORT;
            goto exit;
        }
        memset(&stFrameSize, 0, sizeof(stFrameSize));
        _setHeader(&stFrameSize, sizeof(stFrameSize));
        stFrameSize.nPortIndex = port_index;
        stFrameSize.nWidth = nWidth;
        stFrameSize.nHeight = nHeight;
        omx_err = OMX_SetConfig(pComponent->omx_handle, OMX_IndexConfigCommonOutputSize, &stFrameSize);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VI, "OMX_SetConfig", omx_err);
        memset(&port_param, 0, sizeof(port_param));
        _setHeader(&port_param, sizeof(port_param));
        port_param.nPortIndex = port_index;
        omx_err = OMX_GetParameter(pComponent->omx_handle, OMX_IndexParamPortDefinition, &port_param);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VI, "OMX_GetParameter", omx_err);

        if (port_param.format.video.nFrameWidth != nWidth || port_param.format.video.nFrameHeight != nHeight)
        {
            LOG_ERROR(DBG_MODULE_VI, "[%s %d] vFrameWidth = %lu width = %u\n", __func__, __LINE__, port_param.format.video.nFrameWidth, nWidth);
            LOG_ERROR(DBG_MODULE_VI, "[%s %d] vFrameHeight = %lu height = %u\n", __func__, __LINE__, port_param.format.video.nFrameHeight, nHeight);
            mi_err = MI_RET_FAIL;
            goto exit;
        }
        if (nWidth != _astViCtx->pChn[ViChn].attr.destSize.width || nHeight != _astViCtx->pChn[ViChn].attr.destSize.height)
        {
            LOG_INFO(DBG_MODULE_VI, "set vi chn:%d (%ux%u)->(%lux%lu)\n", ViChn, _astViCtx->pChn[ViChn].attr.destSize.width, _astViCtx->pChn[ViChn].attr.destSize.height, port_param.format.video.nFrameWidth, port_param.format.video.nFrameHeight);
            _astViCtx->pChn[ViChn].attr.destSize.width = port_param.format.video.nFrameWidth;
            _astViCtx->pChn[ViChn].attr.destSize.height = port_param.format.video.nFrameHeight;
        }
    }
    else if (nUnbind || (portType & 8))
    {
        mi_err = MI_VI_DisableChn(ViChn);
        if (mi_err != MI_RET_SUCCESS)
            LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
        _astViCtx->pChn[ViChn].attr.destSize.width = nWidth;
        _astViCtx->pChn[ViChn].attr.destSize.height = nHeight;
        mi_err = MI_VI_SetChnAttr(ViChn, &_astViCtx->pChn[ViChn].attr);
        if (mi_err != MI_RET_SUCCESS)
            LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
        mi_err = MI_VI_EnableChn(ViChn);
        if (mi_err != MI_RET_SUCCESS)
            LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
        LOG_INFO(DBG_MODULE_VI, "ViChn:%d %s Exit\n", ViChn, __func__);
        goto exit;
    }
    else
    {
        LOG_ERROR(DBG_MODULE_VI, "ViChn:%d not support %s\n", ViChn, __func__);
        mi_err = MI_RET_NOT_SUPPORT;
        goto exit;
    }

    procParam[0] = ViChn;
    procParam[1] = nWidth;
    procParam[2] = nHeight;
    MI_Procfs_SendCmd(CMD_VI_SET_RESOLUTION, (S8 *)procParam, sizeof(procParam));

exit:
    _MI_OSD_Unlock(ViChn, 3);
    return mi_err;
}

MI_RET _MI_VI_GetChnResolution(S32 ViChn, Size_t *size)
{
    CHECK_HANDLE(_astViCtx, MI_RET_INVALID_STATE);
    size->width = _astViCtx->pChn[ViChn].attr.destSize.width;
    size->height = _astViCtx->pChn[ViChn].attr.destSize.height;
    return MI_RET_SUCCESS;
}

MI_RET _MI_VI_SetTS(OMX_TICKS *pTimeStamp)
{
    OMX_ERRORTYPE omx_err;
    OMX_TIME_CONFIG_TIMESTAMPTYPE sRefTimeStamp;

    CHECK_HANDLE(_astViCtx, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(_astViCtx->videoSrc.omx_handle, MI_RET_BAD_PARAMETER);
    memset(&sRefTimeStamp, 0, sizeof(sRefTimeStamp));
    _setHeader(&sRefTimeStamp, sizeof(sRefTimeStamp));
    sRefTimeStamp.nTimestamp = *pTimeStamp;
    omx_err = OMX_SetConfig(_astViCtx->videoSrc.omx_handle, OMX_IndexConfigTimeCurrentVideoReference, &sRefTimeStamp);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VI, "OMX_SetConfig", omx_err);
    return MI_RET_SUCCESS;
}

MI_RET _MI_VI_DealWithShare(S32 ViChn, OMX_BUFFERHEADERTYPE *pBufferHeader)
{
    OmxComponentBase_t *pComponent = NULL;
    S32 nPort = -1;
    MI_RET mi_err;
    OMX_ERRORTYPE omx_err;
    S32 VeChn;
    OmxPortBase_t *omx_port;

    VeChn = _MI_VM_GetBind(ViChn, 2);
    if (VeChn < 0)
        return MI_RET_SUCCESS;
    mi_err = _MI_VI_GetLastComponentAndPortByChannel(ViChn, &pComponent, &nPort);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
        return mi_err;
    }
    omx_port = pComponent->omx_port[nPort];
    omx_err = OmxPortAddTunnelBuffer(pComponent, nPort, pBufferHeader);
    if (omx_err == OMX_ErrorNotReady)
        return MI_RET_SUCCESS;
    if (omx_err == OMX_ErrorNone)
    {
        mi_err = _MI_VENC_UseBuffer(VeChn, omx_port->buffer_head, omx_port->buffer_num);
        if (mi_err != MI_RET_SUCCESS)
            LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
    }
    if (_astViCtx->pChn[ViChn].bGetFrame == TRUE)
    {
        if (pBufferHeader->nFilledLen == 0)
            return MI_RET_SUCCESS;
        mi_err = _MI_VENC_SendBuffer(VeChn, pBufferHeader, _astViCtx->pChn[ViChn].shareGetFlag);
        if (mi_err != MI_RET_SUCCESS)
            LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
        _astViCtx->pChn[ViChn].bGetFrame = FALSE;
    }
    return mi_err;
}

MI_RET _MI_VI_DealWithNotTunnel(S32 ViChn, S32 VeChn)
{
    OmxComponentBase_t *pComponent = NULL;
    S32 nPort = -1;
    MI_RET mi_err;
    OmxPortBase_t *omx_port;

    if (ViChn < 0 || VeChn < 0)
        return MI_RET_FAIL;
    mi_err = _MI_VI_GetLastComponentAndPortByChannel(ViChn, &pComponent, &nPort);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
        return mi_err;
    }
    CHECK_HANDLE(pComponent->omx_port, MI_RET_INVALID_STATE);
    omx_port = pComponent->omx_port[nPort];
    mi_err = _MI_VENC_UseBuffer(VeChn, omx_port->buffer_head, omx_port->buffer_num);
    if (mi_err != MI_RET_SUCCESS)
        LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
    return mi_err;
}

void _MI_VI_SetShareFlag(S32 ViChn, BOOL bGetFrame, S32 shareGetFlag)
{
    _astViCtx->pChn[ViChn].bGetFrame = bGetFrame;
    _astViCtx->pChn[ViChn].shareGetFlag = shareGetFlag;
}

BOOL _MI_VI_GetMemShrink()
{
    return _astViCtx->bShrinkMem;
}

U32 _MI_VI_GetChnVideoOffset(S32 ViChn)
{
    S32 port_index = -1;
    MI_RET mi_err;
    OmxComponentBase_t *pComponent = NULL;

    mi_err = _MI_VI_GetLastComponentAndPortByChannel(ViChn, &pComponent, &port_index);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
        return mi_err;
    }
    return OmxPortGetBufferAddrOffset(pComponent, port_index);
}

static inline BOOL _MI_VI_SensorFrameRateIsSupport(F32 frameRate)
{
    return frameRate >= 1.0f && frameRate <= 240.0f;
}

MI_RET MI_VI_SetSensorFrameRate(F32 frameRate)
{
    MI_RET mi_err;
    S32 oldFrameRate = 0;
    S32 S32NewFps;
    S32 procParam[1];
    F32 fpsBase;

    /* the driver counts in 1/1000 of a frame per second */
    fpsBase = (_MI_OS_GetProp_S32("mi.vi.sensor.fpsbase", 1) != 1) ? 1.0f : 1000.0f;
    if (!_MI_VI_SensorFrameRateIsSupport(frameRate))
    {
        LOG_ERROR(DBG_MODULE_VI, " %s: parameter error sensorFrameRate, frameRate = %f\n", __func__, frameRate);
        return MI_RET_FAIL;
    }
    pthread_mutex_lock(&vi_mutex);
    mi_err = _MI_VI_GetSensorFrameRate(&oldFrameRate);
    if (mi_err != MI_RET_SUCCESS)
        LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
    S32NewFps = frameRate * fpsBase;
    if (S32NewFps == oldFrameRate)
    {
        LOG_WARNING(DBG_MODULE_VI, " %s: frame rate not change %f\n", __func__, frameRate);
        pthread_mutex_unlock(&vi_mutex);
        return mi_err;
    }
    mi_err = _MI_VI_SetSensorFrameRate(S32NewFps);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
        pthread_mutex_unlock(&vi_mutex);
        return mi_err;
    }
    _astViCtx->devAttr.sensorFrameRate = frameRate;
    mi_err = _MI_VENC_SensorFrameRateChange();
    if (mi_err != MI_RET_SUCCESS)
        LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
    else
    {
        procParam[0] = _astViCtx->devAttr.sensorFrameRate;
        MI_Procfs_SendCmd(CMD_VIDEV_SET_SENSOR_FPS, (S8 *)procParam, sizeof(procParam));
        LOG_DEBUG(DBG_MODULE_VI, "%s frameRate:%f\n", __func__, frameRate);
    }
    pthread_mutex_unlock(&vi_mutex);
    return mi_err;
}

MI_RET MI_VI_GetSensorFrameRate(F32 *frameRate)
{
    S32 fps = 0;
    MI_RET mi_err;
    F32 fpsBase;

    CHECK_HANDLE(frameRate, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(_astViCtx, MI_RET_BAD_PARAMETER);
    fpsBase = (_MI_OS_GetProp_S32("mi.vi.sensor.fpsbase", 1) != 1) ? 1.0f : 1000.0f;
    mi_err = _MI_VI_GetSensorFrameRate(&fps);
    *frameRate = fps / fpsBase;
    if (*frameRate != _astViCtx->devAttr.sensorFrameRate)
        LOG_ERROR(DBG_MODULE_VI, "%s frame rate not match *frameRate:%f , sensorFrameRate:%f\n", __func__, *frameRate, _astViCtx->devAttr.sensorFrameRate);
    return mi_err;
}

static inline void _MI_VI_ProcfsSetCrop(const char *func)
{
    S32 procParam[4];

    if (_astViCtx->devAttr.crop.enable)
    {
        procParam[0] = _astViCtx->devAttr.crop.x;
        procParam[1] = _astViCtx->devAttr.crop.y;
        procParam[2] = _astViCtx->devAttr.crop.w;
        procParam[3] = _astViCtx->devAttr.crop.h;
    }
    else
        memset(procParam, 0, sizeof(procParam));
    MI_Procfs_SendCmd(CMD_VIDEV_SET_CROP, (S8 *)procParam, sizeof(procParam));
    LOG_INFO(DBG_MODULE_VI, " %s: enable = %d, x = %d, y = %d, w = %d, h = %d\n", func, _astViCtx->devAttr.crop.enable, _astViCtx->devAttr.crop.x, _astViCtx->devAttr.crop.y, _astViCtx->devAttr.crop.w, _astViCtx->devAttr.crop.h);
}

MI_RET _MI_VI_SetCrop(ViCrop_t *pCrop)
{
    CHECK_HANDLE(pCrop, MI_RET_BAD_PARAMETER);
    pthread_mutex_lock(&vi_mutex);
    memcpy(&_astViCtx->devAttr.crop, pCrop, sizeof(ViCrop_t));
    _MI_VI_ProcfsSetCrop(__func__);
    pthread_mutex_unlock(&vi_mutex);
    return MI_RET_SUCCESS;
}

MI_RET MI_VI_SetDevAttr(const ViDevAtrr_t *pstAttr)
{
    U32 viChn;
    S32 procParam[4];

    CHECK_HANDLE(_astViCtx, MI_RET_BAD_PARAMETER);
    CHECK_TYPE(_astViCtx->viState == MI_STATE_INITING, MI_RET_INVALID_STATE);
    CHECK_HANDLE(pstAttr, MI_RET_BAD_PARAMETER);
    CHECK_PARAM_BIG(pstAttr->scaSrcType, 0, 14, MI_RET_NOT_SUPPORT);
    pthread_mutex_lock(&vi_mutex);
    if (!_MI_VI_SensorFrameRateIsSupport(pstAttr->sensorFrameRate))
    {
        LOG_ERROR(DBG_MODULE_VI, " %s: parameter error sensorFrameRate, frameRate = %f\n", __func__, pstAttr->sensorFrameRate);
        pthread_mutex_unlock(&vi_mutex);
        return MI_RET_FAIL;
    }
    for (viChn = 0; viChn < _MI_VI_ChnGetNum(); viChn++)
    {
        if (_MI_VI_ChnIsEnable(viChn))
        {
            LOG_ERROR(DBG_MODULE_VI, " %s: chn %d already enable, set dev attr failed\n", __func__, viChn);
            pthread_mutex_unlock(&vi_mutex);
            return MI_RET_FAIL;
        }
    }
    memcpy(&_astViCtx->devAttr, pstAttr, sizeof(ViDevAtrr_t));
    procParam[0] = _astViCtx->devAttr.scaSrcType;
    MI_Procfs_SendCmd(CMD_VIDEV_SET_DEVID, (S8 *)procParam, 4);
    _MI_VI_ProcfsSetCrop(__func__);
    pthread_mutex_unlock(&vi_mutex);
    return MI_RET_SUCCESS;
}

MI_RET MI_VI_GetDevAttr(ViDevAtrr_t *pstAttr)
{
    CHECK_HANDLE(_astViCtx, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(pstAttr, MI_RET_BAD_PARAMETER);
    memcpy(pstAttr, &_astViCtx->devAttr, sizeof(ViDevAtrr_t));
    return MI_RET_SUCCESS;
}

MI_RET MI_VI_SetChnAttr(VI_CHN ViChn, const ViChnAttr_t *pstAttr)
{
    MI_RET mi_err;
    OmxComponentBase_t *pComponent = NULL;
    S32 port_index = -1;
    S32 nRotation = 0;
    U32 nWidth;
    U32 maxSubWidth;
    U32 maxSubHeight;

    if (pstAttr != NULL)
        LOG_INFO(DBG_MODULE_VI, "%s chn:%d width = %u ,height = %u , format = %d, mode = %d\n", __func__, ViChn, pstAttr->destSize.width, pstAttr->destSize.height, pstAttr->pixFormat, pstAttr->mode);
    CHECK_HANDLE(_astViCtx, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(pstAttr, MI_RET_BAD_PARAMETER);
    CHECK_PARAM(ViChn, 0, _MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    if (_MI_VI_ChnIsEnable(ViChn))
    {
        LOG_WARNING(DBG_MODULE_VI, "%s chn:%d is enable!!!\n", __func__, ViChn);
        return MI_RET_INVALID_STATE;
    }
    mi_err = _MI_VI_GetLastComponentAndPortByChannel(ViChn, &pComponent, &port_index);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
        return mi_err;
    }
    if (pComponent->omx_type == OMX_COMPONENT_VSPL_VIDEO)
    {
        maxSubWidth = _MI_OS_GetProp_U32("mi.vi.sub.max.out.width", 1920);
        maxSubHeight = _MI_OS_GetProp_U32("mi.vi.sub.max.out.height", 1920);
        if (pstAttr->destSize.width > maxSubWidth || pstAttr->destSize.height > maxSubHeight)
        {
            LOG_WARNING(DBG_MODULE_VI, "%s chn:%d width = %u ,height = %u , resolution not support\n", __func__, ViChn, pstAttr->destSize.width, pstAttr->destSize.height);
            return MI_RET_BAD_PARAMETER;
        }
    }
    mi_err = MI_ISP_GetRotate(ViChn, &nRotation);
    if (mi_err != MI_RET_SUCCESS)
        LOG_MI_ERROR(DBG_MODULE_VI, mi_err);

    pthread_mutex_lock(&vi_chn_mutex[ViChn]);
    memcpy(&_astViCtx->pChn[ViChn].attr, pstAttr, sizeof(ViChnAttr_t));
    if ((nRotation == 90 || nRotation == 270) && (pstAttr->destSize.width & 15))
    {
        nWidth = (pstAttr->destSize.width + 15) & ~15;
        LOG_WARNING(DBG_MODULE_VI, "%s chn:%d width %u change to %u\n", __func__, ViChn, pstAttr->destSize.width, nWidth);
        _astViCtx->pChn[ViChn].attr.destSize.width = nWidth;
    }
    pthread_mutex_unlock(&vi_chn_mutex[ViChn]);
    return mi_err;
}

MI_RET MI_VI_GetChnAttr(VI_CHN ViChn, ViChnAttr_t *pstAttr)
{
    CHECK_HANDLE(_astViCtx, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(pstAttr, MI_RET_BAD_PARAMETER);
    CHECK_PARAM(ViChn, 0, _MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    memcpy(pstAttr, &_astViCtx->pChn[ViChn].attr, sizeof(ViChnAttr_t));
    return MI_RET_SUCCESS;
}

static MI_RET _MI_VI_ImageSpl_Add(void)
{
    OMX_ERRORTYPE omx_err;
    OMX_COLOR_FORMATTYPE eColorFormat;
    OMX_U32 nWidth;
    OMX_U32 nHeight;
    VI_ChnPathInfo_t channel_path_img[1] = {{{{0, 3}, {2, 0}, {2, 1}}}};

    if (OmxPortIsTuneled((OmxComponentBase_t *)&_astViCtx->imageSplit, 0) == OMX_TRUE)
        return MI_RET_SUCCESS;
    omx_err = OmxPortGetSize((OmxComponentBase_t *)&_astViCtx->videoSrc, 0, &nWidth, &nHeight);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VI, "OmxPortGetSize", omx_err);
    eColorFormat = _MI_ColorFormatToOmx(_astViCtx->pChn[2].attr.pixFormat);
    omx_err = OmxPortSet((OmxComponentBase_t *)&_astViCtx->videoSrc, 3, eColorFormat, OMX_IMAGE_CodingUnused, nWidth, nHeight, 0);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VI, "OmxPortSetI", omx_err);
    omx_err = OmxPortSet((OmxComponentBase_t *)&_astViCtx->imageSplit, 0, eColorFormat, OMX_IMAGE_CodingUnused, nWidth, nHeight, 0);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VI, "OmxPortSetI", omx_err);
    omx_err = OmxTunelEstablish((OmxComponentBase_t *)&_astViCtx->videoSrc, 3, (OmxComponentBase_t *)&_astViCtx->imageSplit, 0);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VI, "OmxTunelEstablish", omx_err);
    memcpy(&_astViCtx->pChnPath[2], channel_path_img, sizeof(channel_path_img));
    return MI_RET_SUCCESS;
}

static MI_RET _MI_VI_ImageSpl_Remove(void)
{
    OMX_ERRORTYPE omx_err;
    VI_ChnPathInfo_t channel_path_no_isplit[1] = {{{{0, 3}, {-1, -1}, {-1, -1}}}};

    if (OmxPortIsTuneled((OmxComponentBase_t *)&_astViCtx->imageSplit, 0) == OMX_FALSE)
        return MI_RET_SUCCESS;
    omx_err = OmxTunelDeEstablish((OmxComponentBase_t *)&_astViCtx->videoSrc, 3, (OmxComponentBase_t *)&_astViCtx->imageSplit, 0);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VI, "OmxTunelDeEstablish", omx_err);
    memcpy(&_astViCtx->pChnPath[2], channel_path_no_isplit, sizeof(channel_path_no_isplit));
    return MI_RET_SUCCESS;
}

MI_RET _MI_VI_ResolutionChangePre(S32 ViChn)
{
    MI_RET mi_err;
    OmxComponentBase_t *pComponent = NULL;
    S32 port_index = -1;
    S32 component_type;

    if (ViChn != 0 || _MI_OS_GetProp_S32("mi.vi.mian.stream.unbind", 0) != 1)
        return MI_RET_SUCCESS;
    mi_err = _MI_VI_GetLastComponentAndPortByChannel(0, &pComponent, &port_index);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
        return mi_err;
    }
    component_type = pComponent->omx_type;
    LOG_INFO(DBG_MODULE_VI, "%s %d\n", __func__, __LINE__);
    if ((component_type == 0 || component_type == 4) && port_index == 0 && _astViCtx->imageSplit.omx_handle != NULL)
        return _MI_VI_ImageSpl_Remove();
    return MI_RET_SUCCESS;
}

MI_RET _MI_VI_ResolutionChange(S32 ViChn)
{
    MI_RET mi_err;
    OmxComponentBase_t *pComponent = NULL;
    S32 port_index = -1;
    OMX_ERRORTYPE omx_err;
    S32 component_type;
    OMX_U32 src_width;
    OMX_U32 src_height;
    OMX_U32 nWidth;
    OMX_U32 nHeight;

    if (ViChn != 0 || _MI_OS_GetProp_S32("mi.vi.mian.stream.unbind", 0) != 1)
        return MI_RET_SUCCESS;
    mi_err = _MI_VI_GetLastComponentAndPortByChannel(0, &pComponent, &port_index);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
        return mi_err;
    }
    component_type = pComponent->omx_type;
    LOG_INFO(DBG_MODULE_VI, "%s %d\n", __func__, __LINE__);
    if ((component_type == 3 || component_type == 0 || component_type == 4) && port_index == 0)
    {
        omx_err = OmxPortGetSize((OmxComponentBase_t *)&_astViCtx->videoSrc, 0, &nWidth, &nHeight);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VI, "OmxPortGetOutputSize", omx_err);
        omx_err = OmxPortGetOutputSize((OmxComponentBase_t *)&_astViCtx->videoSrc, 0, &src_width, &src_height);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VI, "OmxPortGetOutputSize", omx_err);
        if (_astViCtx->imageSplit.omx_handle != NULL && (component_type == 0 || component_type == 4))
            _MI_VI_ImageSpl_Add();
    }
    else if (port_index == 3 && component_type == 2)
    {
        omx_err = OmxPortGetSize((OmxComponentBase_t *)&_astViCtx->videoSrc, 3, &nWidth, &nHeight);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VI, "OmxPortGetOutputSize", omx_err);
        omx_err = OmxPortGetOutputSize((OmxComponentBase_t *)&_astViCtx->videoSrc, port_index, &src_width, &src_height);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VI, "OmxPortGetOutputSize", omx_err);
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_VI_EnableChn(VI_CHN ViChn)
{
    MI_RET mi_err;
    OMX_ERRORTYPE omx_err;
    OmxComponentBase_t *pComponent = NULL;
    S32 port_index = -1;
    S32 procParam[3];
    U32 fillNum = 0;
    U32 depth;
    U32 width;
    U32 height;

    if (_astViCtx == NULL)
    {
        printf("[%s %d] err Invalid handle!\n", __func__, __LINE__);
        return MI_RET_BAD_PARAMETER;
    }
    CHECK_PARAM(ViChn, 0, _MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    LOG_INFO(DBG_MODULE_VI, "%s:%d\n", __func__, ViChn);
    if (_MI_VI_ChnIsEnable(ViChn))
    {
        LOG_ERROR(DBG_MODULE_VI, " %s: channel %d is already enable\n", __func__, ViChn);
        return MI_RET_FAIL;
    }

    pthread_mutex_lock(&vi_chn_mutex[ViChn]);
    pthread_mutex_lock(&vi_mutex);
    if (_astViCtx->viState == MI_STATE_INITING)
    {
        mi_err = _MI_VI_InitAllComponent();
        if (mi_err != MI_RET_SUCCESS)
        {
            LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
            goto failed;
        }
        mi_err = _MI_VI_SetState(OMX_StateIdle);
        if (mi_err != MI_RET_SUCCESS)
        {
            LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
            goto failed;
        }
        mi_err = _MI_VI_WaitState(OMX_StateIdle);
        if (mi_err != MI_RET_SUCCESS)
        {
            LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
            goto failed;
        }
        mi_err = _MI_VI_SetState(OMX_StateExecuting);
        if (mi_err != MI_RET_SUCCESS)
        {
            LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
            goto failed;
        }
        mi_err = _MI_VI_WaitState(OMX_StateExecuting);
        if (mi_err != MI_RET_SUCCESS)
        {
            LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
            goto failed;
        }

        if (_MI_OS_GetProp_S32("mi.vi.video.sub", 1))
        {
            omx_err = OmxTunelEstablish((OmxComponentBase_t *)&_astViCtx->videoSrc, 1, (OmxComponentBase_t *)&_astViCtx->videoSplit1, 0);
            if (omx_err != OMX_ErrorNone)
                LOG_OMX_ERROR(DBG_MODULE_VI, "OmxTunelEstablish", omx_err);
        }
        if (_astViCtx->imageSplit.omx_handle != NULL)
        {
            omx_err = OmxTunelEstablish((OmxComponentBase_t *)&_astViCtx->videoSrc, _astViCtx->videoSrc.imageSplitPortIndex, (OmxComponentBase_t *)&_astViCtx->imageSplit, 0);
            if (omx_err != OMX_ErrorNone)
                LOG_OMX_ERROR(DBG_MODULE_VI, "OmxTunelEstablish", omx_err);
        }
        _MI_SYS_SyncAVPts();
        _astViCtx->viState = MI_STATE_RUNING;
        LOG_INFO(DBG_MODULE_VI, "-----------------------------------------vi setup Done-----------------------------------------\n");
    }

    mi_err = _MI_VI_GetLastComponentAndPortByChannel(ViChn, &pComponent, &port_index);
    if (mi_err != MI_RET_SUCCESS)
        LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
    if (pComponent == NULL)
    {
        pthread_mutex_unlock(&vi_mutex);
        pthread_mutex_unlock(&vi_chn_mutex[ViChn]);
        return mi_err;
    }
    if ((OmxPortGetType(pComponent->omx_type, port_index) & 0x10) && _astViCtx->imageSplit.omx_handle != NULL && ViChn == 2)
    {
        if (_astViCtx->pChn[ViChn].attr.pixFormat < COLOR_FormatMstarSensor16bitRaw || _astViCtx->pChn[ViChn].attr.pixFormat > COLOR_FormatMstarSensor16bitRaw + 2)
            mi_err = _MI_VI_ImageSpl_Add();
        else if (pComponent->omx_type == OMX_COMPONENT_VSPL_IMAGE && port_index == 1)
            mi_err = _MI_VI_ImageSpl_Remove();
        if (mi_err != MI_RET_SUCCESS)
            LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
    }
    pthread_mutex_unlock(&vi_mutex);

    mi_err = _MI_VI_GetLastComponentAndPortByChannel(ViChn, &pComponent, &port_index);
    if (mi_err != MI_RET_SUCCESS)
        LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
    width = _astViCtx->pChn[ViChn].attr.destSize.width;
    height = _astViCtx->pChn[ViChn].attr.destSize.height;
    if (_astViCtx->pChn[ViChn].attr.mode == USER_MODE)
        depth = _astViCtx->pChn[ViChn].depth;
    else
        depth = 0;
    if (ViChn == 0 && _MI_OS_GetProp_S32("mi.video.height.force.aligned32", 0) == 1)
        height = (_astViCtx->pChn[ViChn].attr.destSize.height + 31) & ~31;
    omx_err = OmxPortSet(pComponent, port_index, _MI_ColorFormatToOmx(_astViCtx->pChn[ViChn].attr.pixFormat), OMX_IMAGE_CodingUnused, width, height, depth);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VI, "OmxPortSet", omx_err);
    procParam[0] = ViChn;
    procParam[1] = 0;
    procParam[2] = OmxPortGetBufferCount(pComponent, port_index);
    MI_Procfs_SendCmd(CMD_VI_SET_DEPTH, (S8 *)procParam, sizeof(procParam));
    omx_err = OmxPortSetChannel(pComponent, port_index, ViChn);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VI, "OmxPortSetChannel", omx_err);

    if (_astViCtx->pChn[ViChn].attr.mode == USER_MODE)
    {
        omx_err = OmxPortAllocBuffer(pComponent, port_index);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VI, "OmxPortAllocBuffer", omx_err);
        _MI_VI_SetChnCrop(ViChn, &_astViCtx->pChn[ViChn].cropRect);
        omx_err = OmxPortStartBuffer(pComponent, port_index);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VI, "OmxPortStartBuffer", omx_err);
        omx_err = OmxPortFillBuffers(pComponent, port_index, (OMX_U32 *)&fillNum);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VI, "OmxPortFillBuffers", omx_err);
        else
        {
            procParam[0] = ViChn;
            procParam[1] = 1;
            procParam[2] = fillNum;
            MI_Procfs_SendCmd(CMD_VI_SET_OMXRLS, (S8 *)procParam, sizeof(procParam));
        }
        mi_err = _MI_VI_ResolutionChange(ViChn);
        if (mi_err != MI_RET_SUCCESS)
            LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
    }
    _MI_SYS_SyncAVPts();
    _astViCtx->pChn[ViChn].enable = TRUE;
    LOG_DEBUG(DBG_MODULE_VI, "-----------------------------------------MI_VI_EnableChn chn:%d success-----------------------------------------\n", ViChn);

    procParam[0] = ViChn;
    procParam[1] = (S32)&_astViCtx->pChn[ViChn].attr;
    MI_Procfs_SendCmd(CMD_VI_SET_ATTR, (S8 *)procParam, 8);
    procParam[0] = ViChn;
    procParam[1] = _astViCtx->pChn[ViChn].enable;
    MI_Procfs_SendCmd(CMD_VI_SET_ENABLE, (S8 *)procParam, 8);
    procParam[0] = ViChn;
    procParam[1] = _astViCtx->pChn[ViChn].attr.mode;
    procParam[2] = -1;
    MI_Procfs_SendCmd(CMD_VI_SET_BIND, (S8 *)procParam, sizeof(procParam));
    pthread_mutex_unlock(&vi_chn_mutex[ViChn]);
    return mi_err;

failed:
    pthread_mutex_unlock(&vi_mutex);
    pthread_mutex_unlock(&vi_chn_mutex[ViChn]);
    return mi_err;
}

static inline MI_RET _MI_VI_DisableChn(S32 ViChn)
{
    MI_RET mi_err;
    OMX_ERRORTYPE omx_err;
    OmxComponentBase_t *pComponent = NULL;
    S32 port_index = -1;
    S32 procParam[2];

    _astViCtx->pChn[ViChn].enable = FALSE;
    procParam[0] = ViChn;
    procParam[1] = 0;
    MI_Procfs_SendCmd(CMD_VI_SET_ENABLE, (S8 *)procParam, sizeof(procParam));
    mi_err = _MI_VI_GetLastComponentAndPortByChannel(ViChn, &pComponent, &port_index);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
        return mi_err;
    }
    if (_astViCtx->pChn[ViChn].attr.mode == USER_MODE)
    {
        omx_err = OmxPortStopBuffer(pComponent, port_index);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VI, "OmxPortStopBuffer", omx_err);
        omx_err = OmxPortWaitBufferBack(pComponent, port_index);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VI, "OmxPortStopBuffer", omx_err);
        omx_err = OmxPortFreeBuffer(pComponent, port_index, OMX_TRUE);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VI, "OmxPortFreeBuffer", omx_err);
        _astViCtx->videoSrc.canSetDebugData = FALSE;
    }
    return mi_err;
}

MI_RET MI_VI_DisableChn(VI_CHN ViChn)
{
    MI_RET mi_err;

    CHECK_HANDLE(_astViCtx, MI_RET_BAD_PARAMETER);
    CHECK_PARAM(ViChn, 0, _MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    pthread_mutex_lock(&vi_chn_mutex[ViChn]);
    if (!_MI_VI_ChnIsEnable(ViChn))
    {
        LOG_WARNING(DBG_MODULE_VI, " %s: channel %d is already disable\n", __func__, ViChn);
        pthread_mutex_unlock(&vi_chn_mutex[ViChn]);
        return MI_RET_FAIL;
    }
    mi_err = _MI_VI_DisableChn(ViChn);
    pthread_mutex_unlock(&vi_chn_mutex[ViChn]);
    return mi_err;
}

MI_RET MI_VI_GetFrameTimeOut(VI_CHN ViChn, VideoFrameInfo_t *pstFrameInfo, U32 u32MilliSec)
{
    MI_RET mi_err;
    S32 procParam[3];

    if (pstFrameInfo == NULL)
    {
        printf("[%s %d] err Invalid handle!\n", __func__, __LINE__);
        return MI_RET_BAD_PARAMETER;
    }
    CHECK_PARAM(ViChn, 0, _MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    if (_astViCtx->viState != MI_STATE_RUNING)
    {
        printf("[%s %d] err Invalid param!\n", __func__, __LINE__);
        return MI_RET_INVALID_STATE;
    }
    if (_astViCtx->pChn[ViChn].attr.mode == TUNNEL_MODE)
    {
        LOG_ERROR(DBG_MODULE_VI, " %s: is tunnel mode\n", __func__);
        return MI_RET_FAIL;
    }
    procParam[0] = ViChn;
    procParam[1] = 1;
    procParam[2] = 1;
    MI_Procfs_SendCmd(CMD_VI_SET_GETTIMES, (S8 *)procParam, 12);
    if (!_MI_VI_ChnIsEnable(ViChn))
    {
        LOG_ERROR(DBG_MODULE_VI, " %s: channel %d is disable\n", __func__, ViChn);
        return MI_RET_FAIL;
    }
    pthread_mutex_lock((vi_chn_mutex + ViChn));
    mi_err = _MI_VI_GetFrameTimeOut(ViChn, pstFrameInfo, u32MilliSec);
    pthread_mutex_unlock((vi_chn_mutex + ViChn));
    return mi_err;
}

MI_RET MI_VI_GetFrame(VI_CHN ViChn, VideoFrameInfo_t *pstFrameInfo)
{
    return MI_VI_GetFrameTimeOut(ViChn, pstFrameInfo, 0xffffffff);
}

BOOL _MI_VI_CheckBuffer(S32 ViChn, VideoFrameInfo_t *pstFrameInfo)
{
    S32 port_index = -1;
    U32 i;
    MI_RET mi_err;
    OmxComponentBase_t *pComponent = NULL;
    OMX_BUFFERHEADERTYPE *pBuffer;

    mi_err = _MI_VI_GetLastComponentAndPortByChannel(ViChn, &pComponent, &port_index);
    CHECK_TYPE(mi_err == MI_RET_SUCCESS, FALSE);
    CHECK_TYPE((U32)pComponent == pstFrameInfo->vFrame.data1, FALSE);
    pBuffer = (OMX_BUFFERHEADERTYPE *)pstFrameInfo->vFrame.data2;
    CHECK_HANDLE(pBuffer, FALSE);
    CHECK_HANDLE(pComponent->omx_port[port_index], FALSE);
    for (i = 0; i < pComponent->omx_port[port_index]->buffer_num; i++)
    {
        if (pComponent->omx_port[port_index]->buffer_head[i] == pBuffer)
            return TRUE;
    }
    return FALSE;
}

MI_RET MI_VI_ReleaseFrame(VI_CHN ViChn, VideoFrameInfo_t *pstFrameInfo)
{
    MI_RET mi_err;

    CHECK_PARAM(ViChn, 0, _MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(pstFrameInfo, MI_RET_BAD_PARAMETER);
    CHECK_TYPE(_astViCtx->viState == MI_STATE_RUNING, MI_RET_INVALID_STATE);
    if (!_MI_VI_ChnIsEnable(ViChn))
    {
        LOG_ERROR(DBG_MODULE_VI, " %s: channel %d is not enable\n", __func__, ViChn);
        return MI_RET_FAIL;
    }
    if (_astViCtx->pChn[ViChn].attr.mode == TUNNEL_MODE)
    {
        LOG_ERROR(DBG_MODULE_VI, " %s: is tunnel mode\n", __func__);
        return MI_RET_FAIL;
    }
    pthread_mutex_lock(&vi_chn_mutex[ViChn]);
    if (!_MI_VI_CheckBuffer(ViChn, pstFrameInfo))
    {
        LOG_WARNING(DBG_MODULE_VI, " %s: _MI_VI_CheckBuffer = FALSE\n", __func__);
        pthread_mutex_unlock(&vi_chn_mutex[ViChn]);
        return MI_RET_FAIL;
    }
    mi_err = _MI_VI_ReleaseFrame(ViChn, pstFrameInfo);
    pthread_mutex_unlock(&vi_chn_mutex[ViChn]);
    return mi_err;
}

MI_RET MI_VI_SetDropFrameCount(U32 nFrameCnt)
{
    OMX_ERRORTYPE eError;
    OMX_CONFIG_DROPFRAME stConfigDropFrame;

    CHECK_HANDLE(_MI_Private_GetViComponent(), MI_RET_INVALID_STATE);
    memset(&stConfigDropFrame, 0, sizeof(stConfigDropFrame));
    _setHeader(&stConfigDropFrame, sizeof(stConfigDropFrame));
    stConfigDropFrame.nDropFrameCount = nFrameCnt;
    eError = OMX_SetConfig(_astViCtx->videoSrc.omx_handle, OMX_IndexConfigVideoDropFrameCount, &stConfigDropFrame);
    if (eError != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VI, "OMX_SetConfig", eError);
        return MI_RET_SUCCESS;
    }
    return MI_RET_SUCCESS;
}

MI_RET _MI_VI_VEN_GetJpegFrameDo(S32 ViChn, BOOL bPre)
{
    MI_RET mi_err;
    OMX_ERRORTYPE omx_err;
    OmxComponentBase_t *pComponent = NULL;
    S32 port_index = -1;

    if (_MI_OS_GetProp_S32("mi.vi.img.submode", 0) == 1)
    {
        mi_err = _MI_VI_GetLastComponentAndPortByChannel(ViChn, &pComponent, &port_index);
        if (mi_err != MI_RET_SUCCESS)
        {
            LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
            return mi_err;
        }
        CHECK_HANDLE(pComponent->omx_port, MI_RET_INVALID_STATE);
        if (pComponent->omx_type == OMX_COMPONENT_VSPL_IMAGE && port_index == 1)
        {
            if (bPre)
            {
                if (OmxPortIsTuneled((OmxComponentBase_t *)&_astViCtx->imageSplit, 0) == OMX_TRUE)
                    return MI_RET_SUCCESS;
                omx_err = OmxTunelEstablish((OmxComponentBase_t *)&_astViCtx->videoSrc, _astViCtx->videoSrc.imageSplitPortIndex, (OmxComponentBase_t *)&_astViCtx->imageSplit, 0);
                if (omx_err != OMX_ErrorNone)
                    LOG_OMX_ERROR(DBG_MODULE_VI, "OmxTunelEstablish", omx_err);
            }
            else
            {
                if (OmxPortIsTuneled((OmxComponentBase_t *)&_astViCtx->imageSplit, 0) == OMX_FALSE)
                    return MI_RET_SUCCESS;
                omx_err = OmxTunelDeEstablish((OmxComponentBase_t *)&_astViCtx->videoSrc, _astViCtx->videoSrc.imageSplitPortIndex, (OmxComponentBase_t *)&_astViCtx->imageSplit, 0);
                if (omx_err != OMX_ErrorNone)
                    LOG_OMX_ERROR(DBG_MODULE_VI, "OmxTunelDeEstablish", omx_err);
            }
        }
    }
    if (bPre == TRUE && _MI_OS_GetProp_U32("mi.vi.img.autoflash", 1) != 0)
        return _MI_VI_SnapshotToggle(ViChn, __func__);
    return MI_RET_SUCCESS;
}

MI_RET MI_VI_FlashTrigger(VI_CHN ViChn)
{
    U32 value;
    OMX_ERRORTYPE omx_err;
    MI_RET mi_err;
    OMX_STATETYPE omx_state;
    OmxComponentBase_t *pComponent;
    S32 port_index;
    OMX_CONFIG_SNAPSHOT_TRIGGER stSnapshotTrigger;

    pComponent = NULL;
    port_index = -1;
    CHECK_HANDLE(_MI_Private_GetViComponent(), MI_RET_INVALID_STATE);
    omx_err = OmxComponentGetState((OmxComponentBase_t *)&_astViCtx->videoSrc, &omx_state);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VI, "OmxComponentGetState", omx_err);
    if (omx_state != OMX_StateExecuting)
    {
        LOG_ERROR(DBG_MODULE_VI, " %s: current state is not OMX_StateExecuting\n", __func__);
        return MI_RET_FAIL;
    }
    value = _MI_OS_GetProp_U32("mi.vi.img.autoflash", 1);
    if (value != 0)
        return MI_RET_SUCCESS;
    memset(&stSnapshotTrigger, 0, sizeof(stSnapshotTrigger));
    _setHeader(&stSnapshotTrigger, sizeof(stSnapshotTrigger));
    if (_astViCtx->videoSrc.omx_type < 5)
    {
        stSnapshotTrigger.nPortIndex = _MI_VI_GetVideoSrcPortByChannel(ViChn);
        omx_err = OMX_SetConfig(_astViCtx->videoSrc.omx_handle, OMX_IndexConfigSnapshotToggle, &stSnapshotTrigger);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VI, "OmxPortGetDomain", omx_err);
    }
    else
    {
        mi_err = _MI_VI_GetLastComponentAndPortByChannel(ViChn, &pComponent, &port_index);
        if (mi_err != MI_RET_SUCCESS)
        {
            LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
            return mi_err;
        }
        stSnapshotTrigger.nPortIndex = port_index;
        omx_err = OMX_SetConfig(pComponent->omx_handle, OMX_IndexConfigSnapshotToggle, &stSnapshotTrigger);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VI, "OmxPortGetDomain", omx_err);
    }
    LOG_DEBUG(DBG_MODULE_VI, "%s: ViChn:%d SnapshotToggle:%lu\n", __func__, ViChn, stSnapshotTrigger.nPortIndex);
    return MI_RET_SUCCESS;
}

MI_RET MI_VI_SetFrameDepth(VI_CHN ViChn, U32 depth)
{
    CHECK_HANDLE(_astViCtx, MI_RET_BAD_PARAMETER);
    CHECK_PARAM(ViChn, 0, _MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    if (_MI_VI_ChnIsEnable(ViChn) == TRUE)
    {
        LOG_WARNING(DBG_MODULE_VI, " %s: channel %d is enable, can not set depth\n", __func__, ViChn);
        return MI_RET_FAIL;
    }
    _astViCtx->pChn[ViChn].depth = depth;
    LOG_INFO(DBG_MODULE_VI, " %s: depth = %u\n", __func__, depth);
    return MI_RET_SUCCESS;
}

MI_RET MI_VI_GetFrameDepth(VI_CHN ViChn, U32 *pDepth)
{
    CHECK_HANDLE(_astViCtx, MI_RET_BAD_PARAMETER);
    CHECK_PARAM(ViChn, 0, _MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(pDepth, MI_RET_BAD_PARAMETER);
    *pDepth = _astViCtx->pChn[ViChn].depth;
    LOG_INFO(DBG_MODULE_VI, " %s: depth = %u\n", __func__, *pDepth);
    return MI_RET_SUCCESS;
}

MI_RET _MI_VI_ResetChnCrop(S32 ViChn)
{
    S32 eSourceType = _MI_OS_GetProp_S32("mi.vi.src", 0);

    if (eSourceType != 4 || ViChn != 1)
    {
        LOG_WARNING(DBG_MODULE_VI, "%s  ViChn %d not support\n", __func__, ViChn);
        return MI_RET_NOT_SUPPORT;
    }
    if (_astViCtx->pChn[ViChn].cropRect.width != _astViCtx->pChn[ViChn].attr.destSize.width)
    {
        LOG_WARNING(DBG_MODULE_VI, "%s  ViChn %d cropW != width || cropH != height\n", __func__, ViChn);
        return MI_RET_NOT_SUPPORT;
    }
    LOG_INFO(DBG_MODULE_VI, "%s ViChn %d x:%d y:%d w:%d h:%d\n", __func__, ViChn, _astViCtx->pChn[ViChn].cropRect.x, _astViCtx->pChn[ViChn].cropRect.y, _astViCtx->pChn[ViChn].cropRect.width, _astViCtx->pChn[ViChn].cropRect.height);
    return _MI_VI_SetChnCrop(ViChn, &_astViCtx->pChn[ViChn].cropRect);
}

MI_RET _MI_VI_SetChnCrop(S32 ViChn, Rect_t *pRect)
{
    OMX_ERRORTYPE omx_err;
    MI_RET mi_err;
    OMX_CONFIG_RECTTYPE tRect;
    OmxComponentBase_t *pComponent = NULL;
    S32 port_index = -1;

    CHECK_PARAM(pRect->width, 32, _astViCtx->pChn[ViChn].attr.destSize.width + 1, MI_RET_BAD_PARAMETER);
    CHECK_PARAM(pRect->height, 32, _astViCtx->pChn[ViChn].attr.destSize.height + 1, MI_RET_BAD_PARAMETER);
    LOG_INFO(DBG_MODULE_VI, "%s ViChn %d in\n", __func__, ViChn);
    mi_err = _MI_VI_GetLastComponentAndPortByChannel(ViChn, &pComponent, &port_index);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
        return mi_err;
    }
    memset(&tRect, 0, sizeof(tRect));
    _setHeader(&tRect, sizeof(tRect));
    tRect.nPortIndex = port_index;
    tRect.nLeft = (pRect->x + 1) / 2 * 2;
    tRect.nTop = (pRect->y + 1) / 2 * 2;
    tRect.nWidth = (pRect->width + 1) / 2 * 2;
    tRect.nHeight = (pRect->height + 1) / 2 * 2;
    omx_err = OMX_SetConfig(pComponent->omx_handle, OMX_IndexConfigCommonInputCrop, &tRect);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_VI, "%s error:%d \n", __func__, omx_err);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_VI_SetChnCrop(VI_CHN ViChn, Rect_t *pRect)
{
    S32 eSourceType;

    CHECK_HANDLE(_astViCtx, MI_RET_BAD_PARAMETER);
    CHECK_PARAM(ViChn, 0, _MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    eSourceType = _MI_OS_GetProp_S32("mi.vi.src", 0);
    if (eSourceType != 4 || ViChn != 1)
    {
        LOG_WARNING(DBG_MODULE_VI, "%s  ViChn %d not support\n", __func__, ViChn);
        return MI_RET_NOT_SUPPORT;
    }
    LOG_INFO(DBG_MODULE_VI, "%s ViChn %d x:%d y:%d w:%d h:%d\n", __func__, ViChn, pRect->x, pRect->y, pRect->width, pRect->height);
    if (!_MI_VI_ChnIsEnable(ViChn) || (_astViCtx->pChn[ViChn].attr.mode == TUNNEL_MODE && _MI_VM_GetBind(ViChn, 0) == -1))
    {
        /* MI_VI_EnableChn() or the bind sets it */
        memcpy(&_astViCtx->pChn[ViChn].cropRect, pRect, sizeof(Rect_t));
        return MI_RET_SUCCESS;
    }
    return _MI_VI_SetChnCrop(ViChn, pRect);
}

S32 _MI_VI_GetIspBufSize(OMX_COLOR_FORMATTYPE eColorFormat)
{
    OMX_ERRORTYPE omx_err;
    OMX_CONFIG_SENSORRAWSIZE sSensorRawSize;

    CHECK_HANDLE(_astViCtx, -1);
    CHECK_HANDLE(_astViCtx->videoSrc.omx_handle, -1);
    if (eColorFormat != OMX_COLOR_FormatMstarSensor16bitYC && eColorFormat != OMX_COLOR_FormatMstarSensor16bitRaw)
        return -1;
    memset(&sSensorRawSize, 0, sizeof(sSensorRawSize));
    _setHeader(&sSensorRawSize, sizeof(sSensorRawSize));
    sSensorRawSize.eColorFormat = eColorFormat;
    omx_err = OMX_GetConfig(_astViCtx->videoSrc.omx_handle, OMX_IndexConfigCommonSensorRawSize, &sSensorRawSize);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_WARNING(DBG_MODULE_VI, "%s OMX_IndexConfigCommonSensorRawSize error = %d\n", __func__, omx_err);
        return -1;
    }
    LOG_INFO(DBG_MODULE_VI, "%s sSensorRawSize.sFrameSize.nSize = %lu\n", __func__, sSensorRawSize.sFrameSize.nSize);
    return sSensorRawSize.sFrameSize.nSize;
}

MI_RET MI_VI_SetRotate(S32 Rotation)
{
    OMX_ERRORTYPE omx_err;
    MI_RET mi_err;
    OMX_CONFIG_ROTATIONTYPE sRotation;

    CHECK_HANDLE(_astViCtx, MI_RET_FAIL);
    CHECK_HANDLE(_astViCtx->videoSrc.omx_handle, MI_RET_FAIL);
    if (Rotation != 0 && Rotation != 90 && Rotation != 180 && Rotation != 270)
    {
        LOG_INFO(DBG_MODULE_VI, "%s not support Rotation = %d\n", __func__, Rotation);
        return MI_RET_BAD_PARAMETER;
    }
    LOG_INFO(DBG_MODULE_VI, "%s Rotation = %d\n", __func__, Rotation);
    mi_err = MI_ISP_SetRotate(0, Rotation);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VI, mi_err);
        return mi_err;
    }
    memset(&sRotation, 0, sizeof(sRotation));
    _setHeader(&sRotation, sizeof(sRotation));
    sRotation.nPortIndex = 0;
    sRotation.nRotation = Rotation;
    omx_err = OMX_SetConfig(_astViCtx->videoSrc.omx_handle, OMX_IndexConfigCommonRotate, &sRotation);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VI, "OMX_IndexConfigCommonRotate", omx_err);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetInputCrop(U32 nChannel, Rect_t CropRect)
{
    OMX_ERRORTYPE eError;
    OMX_CONFIG_RECTTYPE tRect = {0};
    ViCrop_t crop;

    LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_SetInputCrop.\n");
    CHECK_HANDLE(_MI_Private_GetViComponent(), MI_RET_INVALID_STATE);
    _setHeader(&tRect, sizeof(tRect));
    tRect.nLeft = CropRect.x;
    tRect.nTop = CropRect.y;
    tRect.nWidth = CropRect.width;
    tRect.nHeight = CropRect.height;
    eError = OMX_SetConfig(_MI_Private_GetViComponent(), OMX_IndexConfigCommonInputCrop, &tRect);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_ISP, "MI_ISP_SetInputCrop error:%d \n", eError);
        return MI_RET_FAIL;
    }
    if (tRect.nWidth == 0 || tRect.nHeight == 0)
        crop.enable = FALSE;
    else
        crop.enable = TRUE;
    crop.x = tRect.nLeft;
    crop.y = tRect.nTop;
    crop.w = tRect.nWidth;
    crop.h = tRect.nHeight;
    _MI_VI_SetCrop(&crop);
    return MI_RET_SUCCESS;
}

MI_RET MI_ISP_GetInputCrop(U32 nChannel, Rect_t *pCropRect)
{
    OMX_ERRORTYPE eError;
    OMX_CONFIG_RECTTYPE tRect = {0};

    CHECK_HANDLE(pCropRect, MI_RET_BAD_PARAMETER);
    LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_GetInputCrop.\n");
    CHECK_HANDLE(_MI_Private_GetViComponent(), MI_RET_INVALID_STATE);
    _setHeader(&tRect, sizeof(tRect));
    eError = OMX_GetConfig(_MI_Private_GetViComponent(), OMX_IndexConfigCommonInputCrop, &tRect);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_ISP, "MI_ISP_GetInputCrop error:%d \n", eError);
        return MI_RET_FAIL;
    }
    pCropRect->x = tRect.nLeft;
    pCropRect->y = tRect.nTop;
    pCropRect->width = tRect.nWidth;
    pCropRect->height = tRect.nHeight;
    return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetDigitalZoom(U32 nChannel, S32 Width, S32 Height)
{
    OMX_ERRORTYPE eError;
    OMX_CONFIG_RECTTYPE stCropWindow;

    LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_SetDigitalZoom.\n");
    CHECK_HANDLE(_MI_Private_GetViComponent(), MI_RET_INVALID_STATE);
    memset(&stCropWindow, 0, sizeof(stCropWindow));
    _setHeader(&stCropWindow, sizeof(stCropWindow));
    stCropWindow.nWidth = Width;
    stCropWindow.nHeight = Height;
    eError = OMX_SetConfig(_MI_Private_GetViComponent(), OMX_IndexConfigCommonDigitalZoom, &stCropWindow);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_ISP, "MI_ISP_SetDigitalZoom error:%d \n", eError);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_ISP_GetDigitalZoom(U32 nChannel, S32 *pWidth, S32 *pHeight)
{
    OMX_ERRORTYPE eError;
    OMX_CONFIG_RECTTYPE tZoom = {0};

    CHECK_HANDLE(pWidth, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(pHeight, MI_RET_BAD_PARAMETER);
    LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_GetDigitalZoom.\n");
    CHECK_HANDLE(_MI_Private_GetViComponent(), MI_RET_INVALID_STATE);
    _setHeader(&tZoom, sizeof(tZoom));
    eError = OMX_GetConfig(_MI_Private_GetViComponent(), OMX_IndexConfigCommonDigitalZoom, &tZoom);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_ISP, "MI_ISP_GetDigitalZoom error:%d \n", eError);
        return MI_RET_FAIL;
    }
    *pWidth = tZoom.nWidth;
    *pHeight = tZoom.nHeight;
    return MI_RET_SUCCESS;
}

MI_RET MI_ISP_SetExclusionRect(U32 nChannel, Rect_t ExclusionRect)
{
    OMX_ERRORTYPE eError;
    OMX_CONFIG_RECTTYPE stCropWindow;

    LOG_DEBUG(DBG_MODULE_ISP, "MI_ISP_SetExclusionRect.\n");
    CHECK_HANDLE(_MI_Private_GetViComponent(), MI_RET_INVALID_STATE);
    /* the position is not used */
    memset(&stCropWindow, 0, sizeof(stCropWindow));
    _setHeader(&stCropWindow, sizeof(stCropWindow));
    stCropWindow.nWidth = ExclusionRect.width;
    stCropWindow.nHeight = ExclusionRect.height;
    eError = OMX_SetConfig(_MI_Private_GetViComponent(), OMX_IndexConfigCommonDigitalZoom, &stCropWindow);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_ISP, "MI_ISP_SetExclusionRect error:%d \n", eError);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_ISP_GetExclusionRect(U32 nChannel, Rect_t *pExclusionRect)
{
    OMX_ERRORTYPE eError;
    OMX_CONFIG_RECTTYPE tRect = {0};

    CHECK_HANDLE(pExclusionRect, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(_MI_Private_GetViComponent(), MI_RET_INVALID_STATE);
    _setHeader(&tRect, sizeof(tRect));
    eError = OMX_GetConfig(_MI_Private_GetViComponent(), OMX_IndexConfigCommonExclusionRect, &tRect);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_ISP, "MI_ISP_GetExclusionRect error:%d \n", eError);
        return MI_RET_FAIL;
    }
    pExclusionRect->x = tRect.nLeft;
    pExclusionRect->y = tRect.nTop;
    pExclusionRect->width = tRect.nWidth;
    pExclusionRect->height = tRect.nHeight;
    return MI_RET_SUCCESS;
}
