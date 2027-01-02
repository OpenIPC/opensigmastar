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
#include "mi_vat.h"

static OMX_ERRORTYPE _MI_VENC_EventHandler(OMX_HANDLETYPE hComponent, OMX_PTR pAppData, OMX_EVENTTYPE eEvent, OMX_U32 nData1, OMX_U32 nData2, OMX_PTR pEventData);
void _MI_VENC_RecoderOneFrame(OMX_HANDLETYPE hComponent, OMX_PTR pAppData, OMX_BUFFERHEADERTYPE *pBuffer);
static OMX_ERRORTYPE _MI_VENC_FillBufferDone(OMX_HANDLETYPE hComponent, OMX_PTR pAppData, OMX_BUFFERHEADERTYPE *pBuffer);
static OMX_ERRORTYPE _MI_VENC_EmptyBufferDone(OMX_HANDLETYPE hComponent, OMX_PTR pAppData, OMX_BUFFERHEADERTYPE *pBuffer);
int _MI_VI_JpegQuality2Scaling(int quality);
int _MI_VI_JpegScaling2Quality(int scaling);
static MI_RET _MI_SetEncAttr(VENC_ChannelContext_t *chnCxt, const VencChnAttr_t *pstAttr);
MI_RET _MI_VENC_Stop(OmxComponentBase_t *pComponent, ChannelMode_e mode, BOOL bWaitBuffer);
MI_RET _MI_VENC_StopRecvPic(S32 VeChn, BOOL bWait);
MI_RET _MI_VENC_GetFrameTimeOut(S32 VeChn, VencStream_t *pstStream, S32 milliSec, struct timeval *fillTime);
MI_RET _MI_VENC_SetFrameRate(S32 VeChn, VencFramerate_t *frameRate);
MI_RET _MI_VENC_SetResolution(S32 VeChn, OMX_U32 nWidth, OMX_U32 nHeight);
MI_RET _MI_VENC_SetOldH264Gop(S32 VeChn, VencGop_t *h264Gop);
MI_RET _MI_VENC_GetOldH264Gop(S32 VeChn, VencGop_t *h264Gop);
MI_RET _MI_VENC_SetOldH265Gop(S32 VeChn, VencGop_t *gop);
MI_RET _MI_VENC_GetOldH265Gop(S32 VeChn, VencGop_t *gop);
MI_RET _MI_VENC_SetCbr(S32 VeChn, const VencParamCbr_t *cbrParam);
MI_RET _MI_VENC_SetVbr(S32 VeChn, const VencParamVbr_t *vbrParam);
MI_RET _MI_VENC_SetFixQp(S32 VeChn, const VencParamFixQp *fixQpParam);
MI_RET _MI_VENC_SetRcParamEx(S32 VeChn, const VencRcParamEx_t *rcParam);
MI_RET _MI_VENC_GetRcParamEx(S32 VeChn, VencRcParamEx_t *rcParam);
MI_RET _MI_VENC_GetH264BitrateControl(S32 VeChn, VencH264BitrateControl_t *h264RC);
MI_RET _MI_VENC_GetH265BitrateControl(S32 VeChn, VencH265BitrateControl_t *h265RC);
MI_RET _MI_VENC_OldGetRcParam(S32 VeChn, VencRcParam_t *rcParam);
MI_RET _MI_VENC_SetJpegParam(VENC_ChannelContext_t *chnCtxt, const VencParamJpeg_t *jpegParam);
MI_RET _MI_VENC_GetJpegParam(VENC_ChannelContext_t *chnCtxt, VencParamJpeg_t *jpegParam);
MI_RET _MI_VENC_SetMjpegParam(VENC_ChannelContext_t *chnCtxt, const VencParamJpeg_t *jpegParam);
MI_RET _MI_VENC_GetMjegParam(VENC_ChannelContext_t *chnCtxt, VencParamJpeg_t *jpegParam);
MI_RET MI_VENC_SetLtrParam(S32 VeChn, VencParamLtr_t *param);
MI_RET MI_VENC_GetLtrParam(S32 VeChn, VencParamLtr_t *param);
MI_RET _MI_VENC_ConvertRC2BitrateCtrl(VencRcParamEx_t *rcParam, VencH264BitrateControl_t *ctrl);
MI_RET _MI_VENC_SetGop2RcParam(VencRcParamEx_t *rcParam, U32 gop);
MI_RET _MI_VENC_GetGopFromRcParam(VencRcParamEx_t *rcParam, U32 *pGop);
BOOL _MI_VENC_IsOldBitrateControl(S32 VeChn, VideoPlayLoadType_e enType);
BOOL _MI_VENC_GetFlushStatus(S32 VeChn);

static VENC_Context_t g_VencContext;
static OMX_CALLBACKTYPE venc_component_callback = { .EventHandler = _MI_VENC_EventHandler, .EmptyBufferDone = _MI_VENC_EmptyBufferDone, .FillBufferDone = _MI_VENC_FillBufferDone };
U8 g_venc_frame_num[10];
unsigned int g_venc_frame_size[10];

static OMX_ERRORTYPE _MI_VENC_EventHandler(OMX_HANDLETYPE hComponent, OMX_PTR pAppData, OMX_EVENTTYPE eEvent, OMX_U32 nData1, OMX_U32 nData2, OMX_PTR pEventData)
{
    if (pAppData == NULL)
    {
        printf("[%s %d] err Invalid handle!\n", __func__, __LINE__);
        return 1;
    }
    return OmxComponentEventHandler(pAppData, eEvent, nData1, nData2, pEventData);
}

void _MI_VENC_RecoderOneFrame(OMX_HANDLETYPE hComponent, OMX_PTR pAppData, OMX_BUFFERHEADERTYPE *pBuffer)
{
    S32 VeChn;
    FILE *pfile;
    struct timeval timestamp;
    char filename[100];

    VeChn = OmxPortGetChannel(pAppData, pBuffer->nOutputPortIndex);
    gettimeofday(&timestamp, NULL);
    sprintf(filename, "%s_%d_%s_%lu_%08d.raw", "overflow", VeChn, (pBuffer->nFlags & OMX_BUFFERFLAG_SYNCFRAME) ? "I" : "P", pBuffer->nAllocLen, (int)timestamp.tv_sec);
    pfile = fopen(filename, "wb");
    if (pfile == NULL)
    {
        LOG_ERROR(DBG_MODULE_VENC, "open file %s failed \n", filename);
        return;
    }
    fchmod(fileno(pfile), 0647);
    fwrite(pBuffer->pBuffer, 1, pBuffer->nFilledLen, pfile);
    fflush(pfile);
    fclose(pfile);
}

static OMX_ERRORTYPE _MI_VENC_FillBufferDone(OMX_HANDLETYPE hComponent, OMX_PTR pAppData, OMX_BUFFERHEADERTYPE *pBuffer)
{
    OmxComponentBase_t *pComponent = pAppData;
    S32 result = 0;
    OMX_ERRORTYPE ret;
    S32 VeChn;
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
    if (pBuffer->nFilledLen > pBuffer->nAllocLen)
    {
        if (_MI_OS_GetProp_S32("mi.venc.recoder.overflow", 0))
            _MI_VENC_RecoderOneFrame(hComponent, pAppData, pBuffer);
        LOG_ERROR(DBG_MODULE_VENC, " %s: frame too large nFilledLen = %lu, nAllocLen = %lu\n", __func__, pBuffer->nFilledLen, pBuffer->nAllocLen);
    }

    VeChn = OmxPortGetChannel(pComponent, pBuffer->nOutputPortIndex);
    procParam[0] = VeChn;
    procParam[1] = 1;
    procParam[2] = 1;
    MI_Procfs_SendCmd(CMD_VENC_SET_OMXFILLED, (S8 *)procParam, 12);

    for (index = 0; index < pComponent->omx_port[1]->buffer_num; index++)
    {
        if (pComponent->omx_port[pBuffer->nOutputPortIndex]->buffer_head == NULL || pComponent->omx_port[pBuffer->nOutputPortIndex]->buffer_head[index] == NULL)
        {
            LOG_WARNING(DBG_MODULE_VENC, " %s: index == %d, pBuffer->nOutputPortInde = %lu, buffer_head = %p\n", __func__, index, pBuffer->nOutputPortIndex, pComponent->omx_port[pBuffer->nOutputPortIndex]->buffer_head);
            return OMX_ErrorBadParameter;
        }
        if (pBuffer->pBuffer == pComponent->omx_port[1]->buffer_head[index]->pBuffer)
            break;
    }
    procParam[0] = VeChn;
    procParam[1] = index;
    procParam[2] = pComponent->omx_port[1]->buffer_num;
    procParam[3] = 0;
    procParam[4] = MI_OS_GetTime();
    MI_Procfs_SendCmd(CMD_VENC_SET_TIMEINFO, (S8 *)procParam, sizeof(procParam));

    ret = OmxComponentFillBufferDone(pComponent, pBuffer, &result);
    if (result == 0)
    {
        MI_Procfs_SendCmd(CMD_VENC_SET_LEFTFRM, (S8 *)procParam, 12);
        procParam[0] = VeChn;
        procParam[1] = (S32)&pBuffer->nTimeStamp;
        MI_Procfs_SendCmd(CMD_VENC_SET_TIMEREF, (S8 *)procParam, 8);
    }
    else if (result == 1)
        MI_Procfs_SendCmd(CMD_VENC_SET_OMXRLS, (S8 *)procParam, 12);
    return ret;
}

static OMX_ERRORTYPE _MI_VENC_EmptyBufferDone(OMX_HANDLETYPE hComponent, OMX_PTR pAppData, OMX_BUFFERHEADERTYPE *pBuffer)
{
    OmxComponentBase_t *pComponent = pAppData;

    LOG_DEBUG(DBG_MODULE_VENC, "%s %p, %p, %lu, %lld\n", __func__, pBuffer, pBuffer->pBuffer, pBuffer->nFilledLen, pBuffer->nTimeStamp);
    if (pBuffer == NULL || pComponent == NULL || hComponent == NULL)
        return OMX_ErrorNone;
    return OmxComponentEmptyBufferDone(pComponent, pBuffer);
}

MI_RET _MI_VENC_Init()
{
    memset(&g_VencContext, 0, 2880);
    return MI_RET_SUCCESS;
}

int _MI_VI_JpegQuality2Scaling(int quality)
{
    int scaling;

    if (quality < 50)
        scaling = 5000 / quality;
    else
        scaling = (100 - quality) * 2;
    return scaling;
}

int _MI_VI_JpegScaling2Quality(int scaling)
{
    int quality;

    if (scaling > 100)
        quality = 5000 / scaling;
    else
        quality = (200 - scaling) >> 1;
    return quality;
}

static MI_RET _MI_SetEncAttr(VENC_ChannelContext_t *chnCxt, const VencChnAttr_t *pstAttr)
{
    OMX_U32 FrameWidth = pstAttr->veAttr.sourceWidth;
    OMX_U32 FrameHeight = pstAttr->veAttr.sourceHeight;
    VideoPlayLoadType_e enType = pstAttr->veAttr.enType;
    OmxComponentBase_t *pComponent = (OmxComponentBase_t *)&chnCxt->component;
    OMX_VIDEO_CODINGTYPE eCompressionFormat;
    OMX_ERRORTYPE omx_err;
    VencFramerate_t frameRate;
    VencVui_t vui;
    S32 procParam[3];

    memset(&frameRate, 0, sizeof(frameRate));
    omx_err = OmxPortSet(pComponent, 0, _MI_ColorFormatToOmx(pstAttr->veAttr.srcPixFormat), OMX_VIDEO_CodingUnused, FrameWidth, FrameHeight, 0);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxPortSet", omx_err);
        return MI_RET_FAIL;
    }
    omx_err = OmxPortSetChannel(pComponent, 0, chnCxt->chn);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxPortSetChannel", omx_err);
    omx_err = OmxPortSetChannel(pComponent, 1, chnCxt->chn);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxPortSetChannel", omx_err);

    if (pstAttr->veAttr.enType == VIDEO_PLAYLOAD_JPEG)
        eCompressionFormat = OMX_IMAGE_CodingJPEG;
    else if (pstAttr->veAttr.enType == VIDEO_PLAYLOAD_MJPEG)
        eCompressionFormat = OMX_VIDEO_CodingMJPEG;
    else
        eCompressionFormat = OMX_VIDEO_CodingAVC;
    omx_err = OmxPortSet(pComponent, 1, OMX_COLOR_FormatUnused, eCompressionFormat, FrameWidth, FrameHeight, 0);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxPortSet", omx_err);
        return MI_RET_FAIL;
    }

    procParam[0] = chnCxt->chn;
    procParam[1] = OmxPortGetBufferCount(pComponent, 1);
    MI_Procfs_SendCmd(CMD_VENC_SET_DEPTH, (S8 *)procParam, 8);
    memcpy(&chnCxt->attr, pstAttr, sizeof(VencChnAttr_t));
    procParam[0] = chnCxt->chn;
    procParam[1] = (S32)&chnCxt->attr;
    MI_Procfs_SendCmd(CMD_VENC_SET_ATTR, (S8 *)procParam, 8);
    procParam[0] = chnCxt->chn;
    procParam[1] = chnCxt->attr.veAttr.sourceWidth;
    procParam[2] = chnCxt->attr.veAttr.sourceHeight;
    MI_Procfs_SendCmd(CMD_VENC_SET_RESOLUTION, (S8 *)procParam, 12);
    procParam[0] = chnCxt->chn;
    procParam[1] = 1;
    MI_Procfs_SendCmd(CMD_VENC_SET_CREATE, (S8 *)procParam, 8);
    procParam[0] = chnCxt->chn;
    procParam[1] = 1500;
    MI_Procfs_SendCmd(CMD_VENC_SET_TIMEOUT, (S8 *)procParam, 8);
    procParam[0] = chnCxt->chn;
    procParam[1] = pstAttr->veAttr.mode;
    procParam[2] = -1;
    MI_Procfs_SendCmd(CMD_VENC_SET_BIND, (S8 *)procParam, 12);

    if (enType <= VIDEO_PLAYLOAD_H265)
    {
        frameRate.dstFrmRate = pstAttr->veAttr.dstFrmRate;
        chnCxt->attr.veAttr.mode = pstAttr->veAttr.mode;
        MI_VENC_SetFrameRate(chnCxt->chn, &frameRate);
        _MI_VENC_SetRcParamEx(chnCxt->chn, &pstAttr->rcAttr);
        vui.vuiPresentFlag = TRUE;
        vui.videoFormat = 5;
        vui.videoFullRangeFlag = TRUE;
        vui.timingInfoPresFlag = FALSE;
        MI_VENC_SetVui(chnCxt->chn, &vui);
    }
    else if (enType == VIDEO_PLAYLOAD_JPEG)
    {
        OMX_IMAGE_PARAM_QFACTORTYPE sQTableFactor;

        CHECK_PARAM(pstAttr->veAttr.attrJpeg.qfactor, 1, 101, MI_RET_BAD_PARAMETER);
        memset(&sQTableFactor, 0, sizeof(sQTableFactor));
        _setHeader(&sQTableFactor, sizeof(sQTableFactor));
        sQTableFactor.nPortIndex = 1;
        sQTableFactor.nQFactor = _MI_VI_JpegQuality2Scaling(pstAttr->veAttr.attrJpeg.qfactor);
        omx_err = OMX_SetParameter(chnCxt->component.omx_handle, OMX_IndexParamQFactor, &sQTableFactor);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetParameter", omx_err);
        procParam[0] = chnCxt->chn;
        procParam[1] = sQTableFactor.nQFactor;
        MI_Procfs_SendCmd(CMD_VENC_SET_QFACTOR, (S8 *)procParam, sizeof(procParam));
        return MI_RET_SUCCESS;
    }
    else if (enType == VIDEO_PLAYLOAD_MJPEG)
    {
        OMX_VIDEO_PARAM_QUANTIZATIONTYPE sVideoQTableFactor;

        CHECK_PARAM(pstAttr->veAttr.attrMjpeg.qfactor, 1, 101, MI_RET_BAD_PARAMETER);
        memset(&sVideoQTableFactor, 0, sizeof(sVideoQTableFactor));
        _setHeader(&sVideoQTableFactor, sizeof(sVideoQTableFactor));
        sVideoQTableFactor.nPortIndex = 1;
        sVideoQTableFactor.nQpI = _MI_VI_JpegQuality2Scaling(pstAttr->veAttr.attrMjpeg.qfactor);
        omx_err = OMX_SetParameter(chnCxt->component.omx_handle, OMX_IndexParamVideoQuantization, &sVideoQTableFactor);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetParameter", omx_err);
        procParam[0] = chnCxt->chn;
        procParam[1] = sVideoQTableFactor.nQpI;
        MI_Procfs_SendCmd(CMD_VENC_SET_QFACTOR, (S8 *)procParam, sizeof(procParam));
        frameRate.dstFrmRate = pstAttr->veAttr.dstFrmRate;
        MI_VENC_SetFrameRate(chnCxt->chn, &frameRate);
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_CreateChn(VENC_CHN VeChn, const VencChnAttr_t *pstAttr)
{
    OMX_ERRORTYPE omx_err;
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    S32 component_type;
    MI_RET mi_err;
    S32 procParam[1];

    CHECK_HANDLE(pstAttr, MI_RET_BAD_PARAMETER);
    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_TYPE(chnCtxt->state == MI_STATE_NONE, MI_RET_BAD_PARAMETER);
    chnCtxt->state = MI_STATE_INITING;
    memset(chnCtxt, 0, sizeof(VENC_ChannelContext_t));
    procParam[0] = VeChn;
    MI_Procfs_SendCmd(CMD_VENC_RESET, (S8 *)procParam, sizeof(procParam));
    chnCtxt->chn = VeChn;
    switch (pstAttr->veAttr.enType)
    {
    case VIDEO_PLAYLOAD_H264:
        component_type = 9;
        break;
    case VIDEO_PLAYLOAD_H265:
        component_type = 10;
        break;
    case VIDEO_PLAYLOAD_MJPEG:
        component_type = 11;
        break;
    case VIDEO_PLAYLOAD_JPEG:
        component_type = 12;
        break;
    default:
        component_type = -1;
        break;
    }
    omx_err = OmxComponentCreate((OmxComponentBase_t *)&chnCtxt->component, component_type, VeChn, &venc_component_callback);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxComponentCreate", omx_err);
    mi_err = _MI_SetEncAttr(chnCtxt, pstAttr);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        return mi_err;
    }
    chnCtxt->state = MI_STATE_READY;
    LOG_DEBUG(DBG_MODULE_VENC, " %s: create ven = %s\n", __func__, OmxComponentGetName((OmxComponentBase_t *)&chnCtxt->component));
    return mi_err;
}

MI_RET MI_VENC_DestroyChn(VENC_CHN VeChn)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    S32 procParam[2];

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_TYPE(chnCtxt->state == MI_STATE_READY, MI_RET_INVALID_STATE);
    chnCtxt->state = MI_STATE_DEINITING;
    omx_err = OmxComponentDestroy((OmxComponentBase_t *)&chnCtxt->component);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxComponentDestroy", omx_err);
        return MI_RET_FAIL;
    }
    if (chnCtxt->jpegDebugData != NULL)
    {
        chnCtxt->jpegDebugData = NULL;
        chnCtxt->debugDataLen = 0;
        chnCtxt->debugEnable = FALSE;
    }
    procParam[0] = VeChn;
    procParam[1] = 0;
    MI_Procfs_SendCmd(CMD_VENC_SET_CREATE, (S8 *)procParam, sizeof(procParam));
    memset(chnCtxt, 0, sizeof(VENC_ChannelContext_t));
    return MI_RET_SUCCESS;
}

/* all of the buffers of the input port are free at the start */
static inline MI_RET _MI_VENC_StartUserMode(OmxComponentBase_t *pComponent, OMX_STATETYPE omx_state, OMX_U32 *pFillNum, const char *func)
{
    OMX_ERRORTYPE omx_err;
    OmxFrame_t omx_frame;
    OMX_U32 buffer_index;
    OmxPortBase_t *omx_port;

    if (omx_state != OMX_StateLoaded)
    {
        printf("[%s %d] err Invalid param!\n", func, __LINE__);
        return MI_RET_BAD_PARAMETER;
    }
    omx_err = OmxComponentSetState(pComponent, OMX_StateIdle, OMX_TRUE);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_VENC, "[%s:%d] %s err=%s\n", func, __LINE__, "OmxComponentSetState", OmxErrorToString(omx_err));
        return MI_RET_FAIL;
    }
    omx_err = OmxComponentSetState(pComponent, OMX_StateExecuting, OMX_TRUE);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_VENC, "[%s:%d] %s err=%s\n", func, __LINE__, "OmxComponentSetState", OmxErrorToString(omx_err));
        return MI_RET_FAIL;
    }
    omx_err = OmxPortAllocBuffer(pComponent, 0);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_VENC, "[%s:%d] %s err=%s\n", func, __LINE__, "OmxPortAllocBuffer", OmxErrorToString(omx_err));
        return MI_RET_FAIL;
    }
    omx_err = OmxPortAllocBuffer(pComponent, 1);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_VENC, "[%s:%d] %s err=%s\n", func, __LINE__, "OmxPortAllocBuffer", OmxErrorToString(omx_err));
        return MI_RET_FAIL;
    }
    omx_port = pComponent->omx_port[0];
    for (buffer_index = 0; buffer_index < omx_port->buffer_num; buffer_index++)
    {
        omx_frame.omx_component = pComponent;
        omx_frame.buffer_info = omx_port->buffer_head[buffer_index];
        omx_err = OmxFrameQueueEnqueue(omx_port->frame_queue, &omx_frame);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_ERROR(DBG_MODULE_VENC, "[%s:%d] %s err=%s\n", func, __LINE__, "OmxFrameQueueEnqueue", OmxErrorToString(omx_err));
            return MI_RET_FAIL;
        }
    }
    omx_err = OmxPortStartBuffer(pComponent, 0);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_VENC, "[%s:%d] %s err=%s\n", func, __LINE__, "OmxPortStartBuffer", OmxErrorToString(omx_err));
        return MI_RET_FAIL;
    }
    omx_err = OmxPortStartBuffer(pComponent, 1);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_VENC, "[%s:%d] %s err=%s\n", func, __LINE__, "OmxPortStartBuffer", OmxErrorToString(omx_err));
        return MI_RET_FAIL;
    }
    omx_err = OmxPortFillBuffers(pComponent, 1, pFillNum);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_VENC, "[%s:%d] %s err=%s\n", func, __LINE__, "OmxPortFillBuffers", OmxErrorToString(omx_err));
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

static inline MI_RET _MI_VENC_StartBindMode(OmxComponentBase_t *pComponent, OMX_STATETYPE omx_state, S32 VeChn, OMX_U32 *pFillNum, const char *func)
{
    OMX_ERRORTYPE omx_err;

    if (omx_state != OMX_StateExecuting)
    {
        printf("[%s %d] err Invalid param!\n", func, __LINE__);
        return MI_RET_BAD_PARAMETER;
    }
    _MI_VI_ResetChnCrop(_MI_VM_GetBind(VeChn, 0));
    omx_err = OmxPortAllocBuffer(pComponent, 1);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_VENC, "[%s:%d] %s err=%s\n", func, __LINE__, "OmxPortAllocBuffer", OmxErrorToString(omx_err));
        return MI_RET_FAIL;
    }
    if (_MI_VM_GetBind(VeChn, 3) != -1 || _MI_VM_GetBind(VeChn, 5) != -1)
    {
        omx_err = OmxPortStartBuffer(pComponent, 0);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_ERROR(DBG_MODULE_VENC, "[%s:%d] %s err=%s\n", func, __LINE__, "OmxPortStartBuffer", OmxErrorToString(omx_err));
            return MI_RET_FAIL;
        }
    }
    omx_err = OmxPortStartBuffer(pComponent, 1);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_VENC, "[%s:%d] %s err=%s\n", func, __LINE__, "OmxPortStartBuffer", OmxErrorToString(omx_err));
        return MI_RET_FAIL;
    }
    omx_err = OmxPortFillBuffers(pComponent, 1, pFillNum);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_VENC, "[%s:%d] %s err=%s\n", func, __LINE__, "OmxPortFillBuffers", OmxErrorToString(omx_err));
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_StartRecvPic(VENC_CHN VeChn)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OmxComponentBase_t *pComponent = NULL;
    OMX_ERRORTYPE omx_err;
    OMX_STATETYPE omx_state;
    MI_RET mi_err;
    S32 procParam[3];
    OMX_U32 fillNum = 0;
    F32 fps = 0;
    VencFramerate_t frmRate;
    VencRcParamEx_t rcParam;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    LOG_INFO(DBG_MODULE_VENC, " %s: VeChn = %d\n", __func__, VeChn);
    mi_err = _MI_VENC_GetComponentByChannel(VeChn, &pComponent);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        return mi_err;
    }
    CHECK_HANDLE(pComponent, MI_RET_BAD_PARAMETER);
    if (chnCtxt->state == MI_STATE_RUNING)
    {
        printf("[%s %d] %s\n", __func__, __LINE__, "alread start");
        return MI_RET_SUCCESS;
    }
    CHECK_TYPE(chnCtxt->state == MI_STATE_READY, MI_RET_BAD_PARAMETER);
    chnCtxt->state = MI_STATE_STARTING;
    omx_err = OmxComponentGetState(pComponent, &omx_state);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxComponentGetState", omx_err);
        return MI_RET_FAIL;
    }
    if (chnCtxt->attr.veAttr.mode == USER_MODE)
        mi_err = _MI_VENC_StartUserMode(pComponent, omx_state, &fillNum, __func__);
    else
        mi_err = _MI_VENC_StartBindMode(pComponent, omx_state, VeChn, &fillNum, __func__);
    if (mi_err != MI_RET_SUCCESS)
        return mi_err;

    chnCtxt->state = MI_STATE_RUNING;
    if (chnCtxt->attr.veAttr.enType <= VIDEO_PLAYLOAD_H265)
    {
        mi_err = MI_VENC_GetFrameRate(VeChn, &frmRate);
        if (mi_err != MI_RET_SUCCESS)
        {
            LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
            return mi_err;
        }
        mi_err = MI_VI_GetSensorFrameRate(&fps);
        if (mi_err != MI_RET_SUCCESS)
            LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        frmRate.srcFrmRate = (S32)fps;
        mi_err = _MI_VENC_SetFrameRate(VeChn, &frmRate);
        if (mi_err != MI_RET_SUCCESS)
            LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        if (!_MI_VENC_IsOldBitrateControl(VeChn, chnCtxt->attr.veAttr.enType))
        {
            MI_VENC_GetRcParamEx(VeChn, &rcParam);
            MI_VENC_SetRcParamEx(VeChn, &rcParam);
        }
    }
    _MI_SYS_SyncAVPts();
    procParam[0] = VeChn;
    procParam[1] = 1;
    MI_Procfs_SendCmd(CMD_VENC_SET_START, (S8 *)procParam, 8);
    procParam[0] = VeChn;
    procParam[1] = 1;
    procParam[2] = fillNum;
    MI_Procfs_SendCmd(CMD_VENC_SET_OMXRLS, (S8 *)procParam, 12);
    return MI_RET_SUCCESS;
}

MI_RET _MI_VENC_RestoreResolution(S32 VeChn)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    Size_t size = {0};
    OMX_U32 nWidth;
    OMX_U32 nHeight;
    OmxComponentBase_t *pComponent = NULL;
    MI_RET mi_err;
    OMX_ERRORTYPE omx_err;
    S32 vichn;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    if (_MI_OS_GetProp_S32("mi.venc.restore.res.unbind", 1) == 0)
        return MI_RET_SUCCESS;
    if (chnCtxt->attr.veAttr.enType > VIDEO_PLAYLOAD_MJPEG)
        return MI_RET_SUCCESS;
    mi_err = MI_VENC_GetResolution(VeChn, &size);
    if (mi_err == MI_RET_NOT_SUPPORT)
        return MI_RET_SUCCESS;
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        return mi_err;
    }
    mi_err = _MI_VENC_GetComponentByChannel(VeChn, &pComponent);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        return mi_err;
    }
    omx_err = OmxPortGetSize(pComponent, 1, &nWidth, &nHeight);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxPortGetSize", omx_err);
        return MI_RET_FAIL;
    }
    if (size.width == nWidth && size.height == nHeight)
        return MI_RET_SUCCESS;

    LOG_WARNING(DBG_MODULE_VENC, "[%s %d] (%dx%d)->(%lux%lu) need restore\n", __func__, __LINE__, size.width, size.height, nWidth, nHeight);
    mi_err = _MI_VENC_SetResolution(VeChn, nWidth, nHeight);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        return mi_err;
    }
    vichn = _MI_VM_GetBind(VeChn, 1);
    mi_err = _MI_VI_SetResolution(vichn, nWidth, nHeight);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        return mi_err;
    }
    LOG_INFO(DBG_MODULE_VENC, "[%s %d] Exit", __func__, __LINE__);
    return mi_err;
}

MI_RET _MI_VENC_Stop(OmxComponentBase_t *pComponent, ChannelMode_e mode, BOOL bWaitBuffer)
{
    OMX_ERRORTYPE omx_err;
    S32 tmpData[10];
    S32 readLen;

    if (mode == USER_MODE)
    {
        omx_err = OmxPortStopBuffer(pComponent, 0);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxPortStopBuffer", omx_err);
        omx_err = OmxPortStopBuffer(pComponent, 1);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxPortStopBuffer", omx_err);
        omx_err = OmxPortFreeBuffer(pComponent, 0, OMX_TRUE);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxPortFreeBuffer", omx_err);
        omx_err = OmxPortFreeBuffer(pComponent, 1, OMX_TRUE);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxPortFreeBuffer", omx_err);
        omx_err = OmxComponentSetState(pComponent, OMX_StateIdle, OMX_TRUE);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxComponentSetState", omx_err);
        omx_err = OmxComponentSetState(pComponent, OMX_StateLoaded, OMX_TRUE);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxComponentSetState", omx_err);
    }
    else
    {
        omx_err = OmxPortStopBuffer(pComponent, 0);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxPortStartBuffer", omx_err);
            return MI_RET_FAIL;
        }
        omx_err = OmxPortStopBuffer(pComponent, 1);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxPortStopBuffer", omx_err);
        if (!bWaitBuffer)
        {
            LOG_INFO(DBG_MODULE_VENC, "%s %s flush port %d\n", __func__, OmxComponentGetName(pComponent), 1);
            OmxPortFlush(pComponent, 1);
        }
        omx_err = OmxPortFreeBuffer(pComponent, 1, OMX_TRUE);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxPortFreeBuffer", omx_err);
    }
    readLen = MI_OS_ReadPipe(pComponent->omx_port[1]->streamFd, tmpData, sizeof(tmpData));
    LOG_INFO(DBG_MODULE_VENC, "%s readLen = %d\n", __func__, readLen);
    return MI_RET_SUCCESS;
}

MI_RET _MI_VENC_StopRecvPic(S32 VeChn, BOOL bWait)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    MI_RET mi_err;
    OmxComponentBase_t *pComponent = NULL;
    S32 procParam[2];

    if (chnCtxt->state == MI_STATE_READY)
    {
        printf("[%s %d] %s\n", __func__, __LINE__, "alread stop");
        return MI_RET_SUCCESS;
    }
    if (chnCtxt->state != MI_STATE_RUNING)
    {
        LOG_WARNING(DBG_MODULE_VENC, "%s Chn %d: not runing\n", __func__, VeChn);
        return MI_RET_INVALID_STATE;
    }
    chnCtxt->state = MI_STATE_STOPING;
    mi_err = _MI_VENC_GetComponentByChannel(VeChn, &pComponent);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        return mi_err;
    }
    mi_err = _MI_VENC_Stop(pComponent, chnCtxt->attr.veAttr.mode, bWait);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        return mi_err;
    }
    chnCtxt->state = MI_STATE_READY;
    procParam[0] = VeChn;
    procParam[1] = 0;
    MI_Procfs_SendCmd(CMD_VENC_SET_START, (S8 *)procParam, sizeof(procParam));
    return mi_err;
}

MI_RET MI_VENC_StopRecvPic(VENC_CHN VeChn)
{
    MI_RET mi_err;
    BOOL bWait;
    U32 waitProp;

    LOG_INFO(DBG_MODULE_VENC, " %s: VeChn = %d\n", __func__, VeChn);
    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    waitProp = _MI_OS_GetProp_U32("mi.venc.stop.flush", 0);
    if (waitProp)
        bWait = FALSE;
    else
        bWait = _MI_VENC_GetFlushStatus(VeChn);
    mi_err = _MI_VENC_StopRecvPic(VeChn, bWait);
    if (mi_err != MI_RET_SUCCESS)
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
    return mi_err;
}

static inline MI_RET _MI_VENC_SetISPDebugInfo(VENC_ChannelContext_t *chnCtxt, BOOL enable)
{
    OMX_CONFIG_BOOLEANTYPE sEnable;
    OMX_CONFIG_JPEGISPDEBUGDATA sDebugData;
    OMX_ERRORTYPE omx_err;

    if (!_MI_VI_isIspDebugValid())
    {
        LOG_WARNING(DBG_MODULE_VENC, " %s: _MI_VI_isIspDebugValid return false\n", __func__);
        return MI_RET_FAIL;
    }
    memset(&sEnable, 0, sizeof(sEnable));
    _setHeader(&sEnable, sizeof(sEnable));
    sEnable.bEnabled = enable;
    omx_err = OMX_SetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigJpegIspDebugMode, &sEnable);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetConfig", omx_err);

    memset(&sDebugData, 0, sizeof(sDebugData));
    _setHeader(&sDebugData, sizeof(sDebugData));
    sDebugData.nPortIndex = 1;
    sDebugData.pDataPtr = (OMX_PTR)chnCtxt->jpegDebugData;
    sDebugData.nDataSize = chnCtxt->debugDataLen;
    omx_err = OMX_SetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigJpegIspDebugData, &sDebugData);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetConfig", omx_err);
    return MI_RET_SUCCESS;
}

/* a checksum of two bytes of the picture as user data of the next frame; start is the first byte of the start code */
static inline void _MI_VENC_InsertCheckData(S32 VeChn, const U8 *start)
{
    U8 checkData[2];
    U32 value;

    value = 0x7356 - ((U32)*(const U16 *)(start + 24) << 16) % 0x7356;
    checkData[0] = value >> 8;
    checkData[1] = value;
    MI_VENC_InsertUserData(VeChn, checkData, sizeof(checkData));
}

MI_RET _MI_VENC_GetFrameTimeOut(S32 VeChn, VencStream_t *pstStream, S32 milliSec, struct timeval *fillTime)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OmxComponentBase_t *pComponent = NULL;
    MI_RET mi_err;
    OmxFrame_t *omx_frame;
    OMX_BUFFERHEADERTYPE *pBuffer;
    S32 procParam[5];
    S32 pipeChar = 0;
    S32 i;
    S32 vichn = 0;
    U8 insertData[44] = {0};
    U8 index;
    U8 *p;

    procParam[0] = VeChn;
    procParam[1] = 1;
    procParam[2] = 1;
    MI_Procfs_SendCmd(CMD_VENC_SET_GETTIMES, (S8 *)procParam, 12);
    if (chnCtxt->state != MI_STATE_RUNING)
    {
        if (!chnCtxt->ignoreErr)
            LOG_ERROR(DBG_MODULE_VENC, "%s %d: state:%d\n", __func__, __LINE__, chnCtxt->state);
        return MI_RET_INVALID_STATE;
    }

    if (chnCtxt->attr.veAttr.mode == TUNNEL_MODE)
    {
        vichn = _MI_VM_GetBind(VeChn, 1);
        if (vichn == -1)
        {
            LOG_ERROR(DBG_MODULE_VENC, "%s: VeChn = %d not bind to any vi\n", __func__, VeChn);
            return MI_RET_FAIL;
        }
    }
    else if (chnCtxt->attr.veAttr.mode == SHARE_MODE)
    {
        vichn = _MI_VM_GetBind(VeChn, 3);
        if (vichn == -1)
        {
            LOG_ERROR(DBG_MODULE_VENC, "%s: VeChn = %d not bind to any vi\n", __func__, VeChn);
            return MI_RET_FAIL;
        }
        _MI_VI_SetShareFlag(vichn, TRUE, milliSec);
    }

    mi_err = _MI_VENC_GetComponentByChannel(VeChn, &pComponent);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        return mi_err;
    }
    if (chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_JPEG && chnCtxt->attr.veAttr.mode == TUNNEL_MODE)
    {
        mi_err = _MI_VI_VEN_GetJpegFrameDo(vichn, TRUE);
        if (mi_err != MI_RET_SUCCESS)
        {
            LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
            return mi_err;
        }
        if (chnCtxt->debugEnable == TRUE && _MI_SYS_IsIspDebug_Enable())
        {
            mi_err = _MI_VENC_SetISPDebugInfo(chnCtxt, TRUE);
            if (mi_err != MI_RET_SUCCESS)
                LOG_WARNING(DBG_MODULE_VENC, " %s: IspDebug info not ready\n", __func__);
        }
    }

    omx_frame = OmxPortGetFrame(pComponent, 1, milliSec);
    if (omx_frame == NULL || chnCtxt->state != MI_STATE_RUNING)
    {
        VencFramerate_t frmRate = {0};
        F32 fps;

        /* the channel is being stopped, which waits until all buffers are in the queue */
        if (omx_frame != NULL)
            OmxPortPutFrame(pComponent, 1, omx_frame);
        mi_err = MI_VENC_GetFrameRate(VeChn, &frmRate);
        if (mi_err == MI_RET_SUCCESS)
        {
            /* a rate below 2 or no wait: an empty queue is not worth a message */
            fps = (F32)(S32)(frmRate.dstFrmRate & 0xffff) / ((frmRate.dstFrmRate >> 16) ? (F32)(frmRate.dstFrmRate >> 16) : 1.0f);
            if (fps < 2.0f || milliSec == 0)
                return MI_RET_FAIL;
        }
        LOG_INFO(DBG_MODULE_VENC, "%u venc channel %d get buffer err\n", MI_OS_GetTime(), VeChn);
        return MI_RET_FAIL;
    }

    pBuffer = omx_frame->buffer_info;
    pstStream->pack.addr = pBuffer->pBuffer;
    pstStream->pack.len = (pBuffer->nFilledLen > pBuffer->nAllocLen) ? pBuffer->nAllocLen : pBuffer->nFilledLen;
    pstStream->pack.pts = pBuffer->nTimeStamp;
    pstStream->pack.offset = pBuffer->nOffset;
    pstStream->data1 = (U32)pComponent;
    pstStream->data2 = (U32)pBuffer;
    pstStream->enType = chnCtxt->attr.veAttr.enType;

    if (pstStream->enType == VIDEO_PLAYLOAD_H264)
    {
        if (pBuffer->nFlags & OMX_BUFFERFLAG_SYNCFRAME)
        {
            pstStream->pack.h264FrameType = H264_FRAME_TYPE_I;
            if (_MI_OS_GetProp_U32("mi.venc.disable.dec.sei", 0) == 0)
            {
                p = pstStream->pack.addr;
                for (i = 1; i < 52; i++)
                {
                    if (p[i] == 0 && p[i + 1] == 0 && p[i + 2] == 0 && p[i + 3] == 1 && p[i + 4] == 0x65)
                        break;
                }
                if (i < 50)
                    _MI_VENC_InsertCheckData(VeChn, p + i);
            }
        }
        else if (pBuffer->nFlags & 0x20000)
            pstStream->pack.h264FrameType = H264_FRAME_TYPE_LTR_P;
        else
            pstStream->pack.h264FrameType = H264_FRAME_TYPE_P;
    }
    else if (pstStream->enType == VIDEO_PLAYLOAD_H265)
    {
        if (pBuffer->nFlags & OMX_BUFFERFLAG_SYNCFRAME)
        {
            pstStream->pack.h264FrameType = H264_FRAME_TYPE_I;
            if (_MI_OS_GetProp_U32("mi.venc.disable.dec.sei", 0) == 0)
            {
                p = pstStream->pack.addr;
                for (i = 1; i < 121; i++)
                {
                    if (p[i] == 0 && p[i + 1] == 0 && p[i + 2] == 0 && p[i + 3] == 1 && p[i + 4] == 0x26)
                        break;
                }
                if (i < 120)
                    _MI_VENC_InsertCheckData(VeChn, p + i);
            }
        }
        else if (pBuffer->nFlags & 0x20000)
            pstStream->pack.h264FrameType = H264_FRAME_TYPE_LTR_P;
        else
            pstStream->pack.h264FrameType = H264_FRAME_TYPE_P;
    }
    pstStream->disposeFlag = (omx_frame->buffer_info->nFlags & 0x100) ? TRUE : FALSE;

    if (MI_VAT_CheckCustomID())
    {
        p = pstStream->pack.addr;
        for (i = 0; i < 200; i++)
        {
            if (p[i] == 0 && p[i + 1] == 0 && p[i + 2] == 0 && p[i + 3] == 1 && (p[i + 4] == 0x65 || p[i + 4] == 0x41 || p[i + 4] == 0x26 || p[i + 4] == 0x02))
            {
                MI_VAT_GetAntiTamperBytes(p + i, pstStream->pack.len - i, insertData);
                MI_VENC_InsertUserData(VeChn, insertData, sizeof(insertData));
                break;
            }
        }
    }

    for (i = 0; i < 3; i++)
    {
        MI_OS_ReadPipe(pComponent->omx_port[1]->streamFd, &pipeChar, 4);
        if (omx_frame->buffer_info == (OMX_BUFFERHEADERTYPE *)pipeChar)
            break;
        LOG_WARNING(DBG_MODULE_VENC, "%s: vechn = %d, pipe = %d, pBuffer = %d\n", __func__, VeChn, pipeChar, (S32)omx_frame->buffer_info);
        usleep(5000);
    }

    if (chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_JPEG && chnCtxt->attr.veAttr.mode == TUNNEL_MODE)
    {
        mi_err = _MI_VI_VEN_GetJpegFrameDo(vichn, FALSE);
        if (mi_err != MI_RET_SUCCESS)
        {
            LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
            return mi_err;
        }
        LOG_DEBUG(DBG_MODULE_VENC, "%u %s %d Success!\n", MI_OS_GetTime(), __func__, VeChn);
    }

    procParam[0] = VeChn;
    procParam[1] = 1;
    procParam[2] = 1;
    MI_Procfs_SendCmd(CMD_VENC_SET_USERGET, (S8 *)procParam, 12);
    MI_Procfs_SendCmd(CMD_VENC_SET_USERCNT, (S8 *)procParam, 12);
    procParam[1] = 2;
    MI_Procfs_SendCmd(CMD_VENC_SET_LEFTFRM, (S8 *)procParam, 12);

    for (index = 0; index < pComponent->omx_port[1]->buffer_num; index++)
    {
        if (omx_frame->buffer_info->pBuffer == pComponent->omx_port[1]->buffer_head[index]->pBuffer)
            break;
    }
    procParam[0] = VeChn;
    procParam[1] = index;
    procParam[2] = pComponent->omx_port[1]->buffer_num;
    procParam[3] = 1;
    procParam[4] = MI_OS_GetTime();
    MI_Procfs_SendCmd(CMD_VENC_SET_TIMEINFO, (S8 *)procParam, 20);

    g_venc_frame_num[VeChn]++;
    g_venc_frame_size[VeChn] += pstStream->pack.len;
    switch (chnCtxt->attr.veAttr.enType)
    {
    case VIDEO_PLAYLOAD_H264:
    case VIDEO_PLAYLOAD_H265:
        if (pstStream->pack.h264FrameType != H264_FRAME_TYPE_I)
            return MI_RET_SUCCESS;
        break;
    case VIDEO_PLAYLOAD_MJPEG:
        if (g_venc_frame_num[VeChn] % 30 != 0)
            return MI_RET_SUCCESS;
        break;
    case VIDEO_PLAYLOAD_JPEG:
        break;
    default:
        return MI_RET_SUCCESS;
    }
    procParam[0] = VeChn;
    procParam[1] = g_venc_frame_num[VeChn];
    procParam[2] = MI_OS_GetTime();
    procParam[3] = g_venc_frame_size[VeChn];
    MI_Procfs_SendCmd(CMD_VENC_GET_FRAMERATE, (S8 *)procParam, 16);
    g_venc_frame_num[VeChn] = 0;
    g_venc_frame_size[VeChn] = 0;
    return MI_RET_SUCCESS;
}

S32 MI_VENC_GetFd(VENC_CHN VeChn)
{
    MI_RET mi_err;
    OmxComponentBase_t *pComponent;

    pComponent = NULL;
    CHECK_PARAM(VeChn, 0, 10, -1);
    mi_err = _MI_VENC_GetComponentByChannel(VeChn, &pComponent);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        return -1;
    }
    return OmxPortGetFd(pComponent, 1);
}

MI_RET MI_VENC_GetStream(VENC_CHN VeChn, VencStream_t *pstStream, BOOL bBlockFlag)
{
    S32 milliSec;
    struct timeval fillTime;

    fillTime.tv_sec = 0;
    fillTime.tv_usec = 0;
    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    if (pstStream == NULL)
    {
        printf("[%s %d] err Invalid handle!\n", __func__, __LINE__);
        return MI_RET_BAD_PARAMETER;
    }
    if (bBlockFlag == FALSE)
        milliSec = 1500;
    else
        milliSec = -1;
    return _MI_VENC_GetFrameTimeOut(VeChn, pstStream, milliSec, &fillTime);
}

MI_RET MI_VENC_GetStreamTimeOut(VENC_CHN VeChn, VencStream_t *pstStream, S32 milliSec)
{
    struct timeval fillTime;

    fillTime.tv_sec = 0;
    fillTime.tv_usec = 0;
    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    if (pstStream == NULL)
    {
        printf("[%s %d] err Invalid handle!\n", __func__, __LINE__);
        return MI_RET_BAD_PARAMETER;
    }
    return _MI_VENC_GetFrameTimeOut(VeChn, pstStream, milliSec, &fillTime);
}

MI_RET MI_VENC_ReleaseStream(VENC_CHN VeChn, VencStream_t *pstStream)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OmxComponentBase_t *pComponent;
    OMX_BUFFERHEADERTYPE *pBuffer;
    S32 vichn;
    S32 procParam[5];
    U8 index;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(pstStream, MI_RET_BAD_PARAMETER);
    pComponent = (OmxComponentBase_t *)pstStream->data1;
    pBuffer = (OMX_BUFFERHEADERTYPE *)pstStream->data2;
    if (pComponent == NULL || pBuffer == NULL)
        return MI_RET_SUCCESS;
    if (chnCtxt->state != MI_STATE_RUNING)
    {
        if (!chnCtxt->ignoreErr)
            LOG_ERROR(DBG_MODULE_VENC, "%s %d: state:%d\n", __func__, __LINE__, chnCtxt->state);
        return MI_RET_INVALID_STATE;
    }
    if (chnCtxt->attr.veAttr.mode == TUNNEL_MODE)
    {
        vichn = _MI_VM_GetBind(VeChn, 1);
        if (vichn == -1)
        {
            LOG_ERROR(DBG_MODULE_VENC, "%s: VeChn = %d not bind to any vi\n", __func__, VeChn);
            return MI_RET_FAIL;
        }
    }
    omx_err = OmxComponentFillBuffer(pComponent, pBuffer);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxComponentFillThisBuffer", omx_err);
        return MI_RET_FAIL;
    }
    procParam[0] = VeChn;
    procParam[1] = 1;
    procParam[2] = 1;
    MI_Procfs_SendCmd(CMD_VENC_SET_OMXRLS, (S8 *)procParam, 12);
    MI_Procfs_SendCmd(CMD_VENC_SET_USERRLS, (S8 *)procParam, 12);
    procParam[1] = 2;
    MI_Procfs_SendCmd(CMD_VENC_SET_USERCNT, (S8 *)procParam, 12);

    for (index = 0; index < pComponent->omx_port[1]->buffer_num; index++)
    {
        if (pBuffer->pBuffer == pComponent->omx_port[1]->buffer_head[index]->pBuffer)
            break;
    }
    procParam[0] = VeChn;
    procParam[1] = index;
    procParam[2] = pComponent->omx_port[1]->buffer_num;
    procParam[3] = 2;
    procParam[4] = MI_OS_GetTime();
    MI_Procfs_SendCmd(CMD_VENC_SET_TIMEINFO, (S8 *)procParam, sizeof(procParam));
    return MI_RET_SUCCESS;
}

MI_RET _MI_VENC_UseBuffer(S32 VeChn, OMX_BUFFERHEADERTYPE **ppBufferHeader, U32 nBufferCount)
{
    MI_RET mi_err;
    OMX_ERRORTYPE eError;
    OmxComponentBase_t *pComponent;

    pComponent = NULL;
    mi_err = _MI_VENC_GetComponentByChannel(VeChn, &pComponent);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        return mi_err;
    }
    eError = OmxPortUseBuffer(pComponent, 0, ppBufferHeader, nBufferCount);
    mi_err = MI_RET_SUCCESS;
    if (eError != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxPortUseBuffer", eError);
        return MI_RET_FAIL;
    }
    return mi_err;
}

MI_RET _MI_VENC_SendBuffer(S32 VeChn, OMX_BUFFERHEADERTYPE *pBufferHeader, S32 mSec)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OmxComponentBase_t *pComponent = NULL;
    MI_RET mi_err;
    OMX_ERRORTYPE omx_err;
    OMX_U32 nBufferCountActual;
    OMX_U32 i;
    OmxFrame_t *pFrame = NULL;
    OmxPortBase_t *pPort;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    if (chnCtxt->state != MI_STATE_RUNING)
    {
        if (!chnCtxt->ignoreErr)
            LOG_ERROR(DBG_MODULE_VENC, "%s %d: state:%d\n", __func__, __LINE__, chnCtxt->state);
        return MI_RET_INVALID_STATE;
    }
    mi_err = _MI_VENC_GetComponentByChannel(VeChn, &pComponent);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        return mi_err;
    }
    pPort = pComponent->omx_port[0];
    if (pPort->omx_buffer_begin == OMX_FALSE)
        return MI_RET_INVALID_STATE;

    nBufferCountActual = OmxPortGetBufferCount(pComponent, 0);
    for (i = 0; i < pPort->buffer_num; i++)
    {
        pFrame = OmxPortGetFrame(pComponent, 0, mSec);
        if (pFrame == NULL)
        {
            fprintf(stderr, "Enter %s line: %d\n", __func__, __LINE__);
            return MI_RET_TIMEOUT;
        }
        LOG_DEBUG(DBG_MODULE_VENC, "%s %d: %p\n", __func__, __LINE__, pFrame->buffer_info->pBuffer);
        if (pFrame->buffer_info->pBuffer == pBufferHeader->pBuffer)
            break;
        omx_err = OmxPortPutFrame(pComponent, 0, pFrame);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxFrameQueueEnqueue", omx_err);
    }
    if (i == nBufferCountActual)
    {
        LOG_WARNING(DBG_MODULE_VENC, "%s %d: i=%lu nBufferCountActual=%lu\n", __func__, __LINE__, i, nBufferCountActual);
        LOG_WARNING(DBG_MODULE_VENC, "%s %d: can not find input frame %p\n", __func__, __LINE__, pBufferHeader->pBuffer);
        return MI_RET_TIMEOUT;
    }
    pFrame->buffer_info->nFilledLen = pBufferHeader->nFilledLen;
    pFrame->buffer_info->nOffset = pBufferHeader->nOffset;
    LOG_DEBUG(DBG_MODULE_VENC, "%s:%d %p %lu %lu\n", __func__, __LINE__, pBufferHeader->pBuffer, pBufferHeader->nAllocLen, pBufferHeader->nFilledLen);
    omx_err = OmxComponentEmptyBuffer(pComponent, pFrame->buffer_info);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxComponentEmptyBuffer", omx_err);
    omx_err = OmxPortWaitFrame(pComponent, 0, mSec, nBufferCountActual);
    if (omx_err == OMX_ErrorTimeout)
        return MI_RET_TIMEOUT;
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_SendFrame(VENC_CHN VeChn, VideoFrameInfo_t *pFrame, S32 mSec)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OmxComponentBase_t *pComponent = NULL;
    MI_RET mi_err;
    OMX_ERRORTYPE omx_err;
    OmxFrame_t *omx_frame = NULL;
    OMX_BUFFERHEADERTYPE *pBufferHeader;
    VencChnAttr_t vencAttr;
    OmxPortBase_t *pPort;
    OMX_U32 nBufferCountActual;
    OMX_U32 i;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(pFrame, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(pFrame->vFrame.bufAddr, MI_RET_BAD_PARAMETER);
    if (chnCtxt->state != MI_STATE_RUNING)
    {
        if (!chnCtxt->ignoreErr)
            LOG_ERROR(DBG_MODULE_VENC, "%s %d: state:%d\n", __func__, __LINE__, chnCtxt->state);
        return MI_RET_INVALID_STATE;
    }
    mi_err = MI_VENC_GetChnAttr(VeChn, &vencAttr);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        return mi_err;
    }
    mi_err = _MI_VENC_GetComponentByChannel(VeChn, &pComponent);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        return mi_err;
    }

    if (vencAttr.veAttr.mode == USER_MODE)
    {
        omx_frame = OmxPortGetFrame(pComponent, 0, mSec);
        if (omx_frame == NULL)
            return MI_RET_TIMEOUT;
        if (chnCtxt->state != MI_STATE_RUNING)
            return MI_RET_INVALID_STATE;
        pBufferHeader = omx_frame->buffer_info;
        if (pBufferHeader == NULL)
            return MI_RET_MEMORY_OUT;
        if (pFrame->vFrame.bufLen > pBufferHeader->nAllocLen)
        {
            LOG_ERROR(DBG_MODULE_VENC, " %s: buffer too larg, nAllocLen = %lu, bufLen = %u\n", __func__, pBufferHeader->nAllocLen, pFrame->vFrame.bufLen);
            pBufferHeader->nFilledLen = 0;
            OMX_EmptyThisBuffer(chnCtxt->component.omx_handle, pBufferHeader);
            return MI_RET_MEMORY_OUT;
        }
        memcpy(pBufferHeader->pBuffer, pFrame->vFrame.bufAddr, pFrame->vFrame.bufLen);
        pBufferHeader->nFilledLen = pFrame->vFrame.bufLen;
        pBufferHeader->nTimeStamp = pFrame->vFrame.pts;
        omx_err = OmxComponentEmptyBuffer(pComponent, pBufferHeader);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxComponentEmptyBuffer", omx_err);
    }
    else if (vencAttr.veAttr.mode == NOT_TUNNEL_MODE)
    {
        pPort = pComponent->omx_port[0];
        if (pPort->omx_buffer_begin == OMX_FALSE)
            return MI_RET_INVALID_STATE;
        nBufferCountActual = OmxPortGetBufferCount(pComponent, 0);
        for (i = 0; i < pPort->buffer_num; i++)
        {
            omx_frame = OmxPortGetFrame(pComponent, 0, mSec);
            if (omx_frame == NULL)
            {
                fprintf(stderr, "Enter %s line: %d\n", __func__, __LINE__);
                return MI_RET_TIMEOUT;
            }
            if (omx_frame->buffer_info != NULL && omx_frame->buffer_info->pBuffer == pFrame->vFrame.bufAddr)
                break;
            omx_err = OmxPortPutFrame(pComponent, 0, omx_frame);
            if (omx_err != OMX_ErrorNone)
                LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxFrameQueueEnqueue", omx_err);
        }
        if (i == pPort->buffer_num)
        {
            LOG_WARNING(DBG_MODULE_VENC, "%s %d: i=%lu nBufferCountActual=%lu\n", __func__, __LINE__, i, nBufferCountActual);
            LOG_WARNING(DBG_MODULE_VENC, "%s %d: can not find input frame %p\n", __func__, __LINE__, pFrame->vFrame.bufAddr);
            return MI_RET_TIMEOUT;
        }
        pBufferHeader = omx_frame->buffer_info;
        pBufferHeader->nFilledLen = pFrame->vFrame.bufLen;
        pBufferHeader->nTimeStamp = pFrame->vFrame.pts;
        omx_err = OmxComponentEmptyBuffer(pComponent, pBufferHeader);
        omx_err = OmxPortWaitFrame(pComponent, 0, -1, nBufferCountActual);
        if (omx_err == OMX_ErrorTimeout)
            return MI_RET_TIMEOUT;
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxComponentEmptyBuffer", omx_err);
    }
    return mi_err;
}

MI_RET MI_VENC_SendFrameEx(VENC_CHN VeChn, VideoFrameInfoEx_t *pFrame, S32 mSec)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OmxComponentBase_t *pComponent = NULL;
    MI_RET mi_err;
    OMX_ERRORTYPE omx_err;
    OmxFrame_t *omx_frame;
    OMX_BUFFERHEADERTYPE *pBufferHeader;
    U32 yuvLen;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(pFrame, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(pFrame->basicInfo.vFrame.bufAddr, MI_RET_BAD_PARAMETER);
    if (chnCtxt->state != MI_STATE_RUNING)
    {
        if (!chnCtxt->ignoreErr)
            LOG_ERROR(DBG_MODULE_VENC, "%s %d: state:%d\n", __func__, __LINE__, chnCtxt->state);
        return MI_RET_INVALID_STATE;
    }
    if (pFrame->extInfo.pixFormat == COLOR_FormatYUV420SemiPlanar)
        yuvLen = pFrame->extInfo.pitch * pFrame->extInfo.height * 3 / 2;
    else if (pFrame->extInfo.pixFormat == COLOR_FormatYCbYCr)
        yuvLen = pFrame->extInfo.pitch * pFrame->extInfo.height * 2;
    else
        return MI_RET_BAD_PARAMETER;
    mi_err = _MI_VENC_GetComponentByChannel(VeChn, &pComponent);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        return mi_err;
    }

    omx_frame = OmxPortGetFrame(pComponent, 0, mSec);
    if (omx_frame == NULL)
        return MI_RET_TIMEOUT;
    if (chnCtxt->state != MI_STATE_RUNING)
        return MI_RET_INVALID_STATE;
    pBufferHeader = omx_frame->buffer_info;
    if (yuvLen > pBufferHeader->nAllocLen || pFrame->extInfo.width != chnCtxt->attr.veAttr.sourceWidth || pFrame->extInfo.height != chnCtxt->attr.veAttr.sourceHeight)
    {
        LOG_ERROR(DBG_MODULE_VENC, " %s: buffer not match, nAllocLen = %lu, bufLen = %u\n", __func__, pBufferHeader->nAllocLen, yuvLen);
        pBufferHeader->nFilledLen = 0;
        OMX_EmptyThisBuffer(chnCtxt->component.omx_handle, pBufferHeader);
        return MI_RET_MEMORY_OUT;
    }
    if (pFrame->extInfo.pixFormat == COLOR_FormatYUV420SemiPlanar)
    {
        yuvLen = pFrame->extInfo.pitch * chnCtxt->attr.veAttr.sourceHeight;
        memcpy(pBufferHeader->pBuffer, pFrame->basicInfo.vFrame.bufAddr + pFrame->extInfo.yOffset, yuvLen);
        yuvLen = yuvLen * 3 / 2;
        memcpy(pBufferHeader->pBuffer + pFrame->extInfo.pitch * pFrame->extInfo.height, pFrame->basicInfo.vFrame.bufAddr + pFrame->extInfo.uvOffset, pFrame->extInfo.pitch * pFrame->extInfo.height / 2);
    }
    else if (pFrame->extInfo.pixFormat == COLOR_FormatYCbYCr)
    {
        memcpy(pBufferHeader->pBuffer, pFrame->basicInfo.vFrame.bufAddr + pFrame->extInfo.yOffset, pFrame->extInfo.pitch * chnCtxt->attr.veAttr.sourceHeight);
        memcpy(pBufferHeader->pBuffer + pFrame->extInfo.pitch * pFrame->extInfo.height, pFrame->basicInfo.vFrame.bufAddr + pFrame->extInfo.uvOffset, pFrame->extInfo.pitch * pFrame->extInfo.height);
    }
    pBufferHeader->nFilledLen = yuvLen;
    pBufferHeader->nTimeStamp = pFrame->basicInfo.vFrame.pts;
    omx_err = OmxComponentEmptyBuffer(pComponent, pBufferHeader);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxComponentEmptyBuffer", omx_err);
    return mi_err;
}

MI_RET MI_VENC_SetChnAttr(VENC_CHN VeChn, const VencChnAttr_t *pstAttr)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_STATETYPE omx_state = OMX_StateLoaded;
    OMX_ERRORTYPE omx_err;

    CHECK_HANDLE(pstAttr, MI_RET_BAD_PARAMETER);
    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    LOG_DEBUG(DBG_MODULE_VENC, "%s:chn:%d\n", __func__, VeChn);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    omx_err = OmxComponentGetState((OmxComponentBase_t *)&chnCtxt->component, &omx_state);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxComponentGetState", omx_err);
        return MI_RET_FAIL;
    }
    if (omx_state != OMX_StateLoaded)
    {
        LOG_ERROR(DBG_MODULE_VENC, " %s Component not in loaded state at init\n", __func__);
        return MI_RET_FAIL;
    }
    if (_MI_SetEncAttr(chnCtxt, pstAttr) != MI_RET_SUCCESS)
    {
        LOG_ERROR(DBG_MODULE_VENC, " %s: _MI_SetH264Attr error\n", __func__);
        return MI_RET_FAIL;
    }
    if (chnCtxt->attr.veAttr.mode != USER_MODE)
        chnCtxt->attr.veAttr.mode = TUNNEL_MODE;
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_GetChnAttr(VENC_CHN VeChn, VencChnAttr_t *pstAttr)
{
    if (pstAttr == NULL)
    {
        printf("[%s %d] err Invalid handle!\n", __func__, __LINE__);
        return MI_RET_BAD_PARAMETER;
    }
    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    memcpy(pstAttr, g_VencContext.chnContext + VeChn, 96);
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_RequestIDR(VENC_CHN VeChn)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_CONFIG_INTRAREFRESHVOPTYPE vparamIdr;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    if (chnCtxt->attr.veAttr.enType > VIDEO_PLAYLOAD_H265)
    {
        LOG_ERROR(DBG_MODULE_VENC, "VeChn = %d ,enType = %d ,unSupport %s\n", VeChn, chnCtxt->attr.veAttr.enType, __func__);
        return MI_RET_FAIL;
    }
    memset(&vparamIdr, 0, sizeof(vparamIdr));
    _setHeader(&vparamIdr, sizeof(vparamIdr));
    vparamIdr.nPortIndex = 1;
    vparamIdr.IntraRefreshVOP = OMX_TRUE;
    omx_err = OMX_SetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoIntraVOPRefresh, &vparamIdr);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetConfig", omx_err);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_SetRoiCfg(VENC_CHN VeChn, const VencRoi_t *vencRoiCfg)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_H264_ROI sH264VideoROI;
    OMX_VIDEO_PARAM_H265_ROI sH265VideoROI;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(vencRoiCfg, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    if (chnCtxt->attr.veAttr.enType > VIDEO_PLAYLOAD_H265)
    {
        LOG_ERROR(DBG_MODULE_VENC, "VeChn = %d ,enType = %d ,unSupport %s\n", VeChn, chnCtxt->attr.veAttr.enType, __func__);
        return MI_RET_FAIL;
    }
    if (chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264)
    {
        memset(&sH264VideoROI, 0, sizeof(sH264VideoROI));
        _setHeader(&sH264VideoROI, sizeof(sH264VideoROI));
        sH264VideoROI.nPortIndex = 1;
        omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH264ROICfg, &sH264VideoROI);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
            return MI_RET_FAIL;
        }
        sH264VideoROI.nIdx = vencRoiCfg->idx;
        sH264VideoROI.bEnable = vencRoiCfg->enable;
        sH264VideoROI.nDqp = vencRoiCfg->dqp;
        sH264VideoROI.nMbX = vencRoiCfg->mbX;
        sH264VideoROI.nMbY = vencRoiCfg->mbY;
        sH264VideoROI.nMbW = vencRoiCfg->mbW;
        sH264VideoROI.nMbH = vencRoiCfg->mbH;
        sH264VideoROI.nPortIndex = 1;
        LOG_INFO(DBG_MODULE_VENC, "%s: idx = %lu, enable = %d, dqp = %ld, x = %lu, y = %lu, w = %lu, h = %lu\n", __func__, sH264VideoROI.nIdx, sH264VideoROI.bEnable, sH264VideoROI.nDqp, sH264VideoROI.nMbX, sH264VideoROI.nMbY, sH264VideoROI.nMbW, sH264VideoROI.nMbH);
        omx_err = OMX_SetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH264ROICfg, &sH264VideoROI);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetConfig", omx_err);
            return MI_RET_FAIL;
        }
    }
    else
    {
        memset(&sH265VideoROI, 0, sizeof(sH265VideoROI));
        _setHeader(&sH265VideoROI, sizeof(sH265VideoROI));
        sH265VideoROI.nPortIndex = 1;
        omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH265ROICfg, &sH265VideoROI);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
            return MI_RET_FAIL;
        }
        sH265VideoROI.nIdx = vencRoiCfg->idx;
        sH265VideoROI.bEnable = vencRoiCfg->enable;
        sH265VideoROI.nDqp = vencRoiCfg->dqp;
        sH265VideoROI.nCbX = vencRoiCfg->mbX;
        sH265VideoROI.nCbY = vencRoiCfg->mbY;
        sH265VideoROI.nCbW = vencRoiCfg->mbW;
        sH265VideoROI.nCbH = vencRoiCfg->mbH;
        sH265VideoROI.nPortIndex = 1;
        LOG_INFO(DBG_MODULE_VENC, "%s: idx = %lu, enable = %d, dqp = %ld, x = %lu, y = %lu, w = %lu, h = %lu\n", __func__, sH265VideoROI.nIdx, sH265VideoROI.bEnable, sH265VideoROI.nDqp, sH265VideoROI.nCbX, sH265VideoROI.nCbY, sH265VideoROI.nCbW, sH265VideoROI.nCbH);
        omx_err = OMX_SetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH265ROICfg, &sH265VideoROI);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetConfig", omx_err);
            return MI_RET_FAIL;
        }
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_GetRoiCfg(VENC_CHN VeChn, U32 index, VencRoi_t *vencRoiCfg)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_H264_ROI sH264VideoROI;
    OMX_VIDEO_PARAM_H265_ROI sH265VideoROI;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(vencRoiCfg, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    if (chnCtxt->attr.veAttr.enType > VIDEO_PLAYLOAD_H265)
    {
        LOG_ERROR(DBG_MODULE_VENC, "VeChn = %d ,enType = %d ,unSupport %s\n", VeChn, chnCtxt->attr.veAttr.enType, __func__);
        return MI_RET_FAIL;
    }
    if (chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264)
    {
        memset(&sH264VideoROI, 0, sizeof(sH264VideoROI));
        _setHeader(&sH264VideoROI, sizeof(sH264VideoROI));
        sH264VideoROI.nIdx = index;
        sH264VideoROI.nPortIndex = 1;
        omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH264ROICfg, &sH264VideoROI);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
            return MI_RET_FAIL;
        }
        vencRoiCfg->idx = sH264VideoROI.nIdx;
        vencRoiCfg->enable = sH264VideoROI.bEnable;
        vencRoiCfg->dqp = sH264VideoROI.nDqp;
        vencRoiCfg->mbX = sH264VideoROI.nMbX;
        vencRoiCfg->mbY = sH264VideoROI.nMbY;
        vencRoiCfg->mbW = sH264VideoROI.nMbW;
        vencRoiCfg->mbH = sH264VideoROI.nMbH;
    }
    else
    {
        memset(&sH265VideoROI, 0, sizeof(sH265VideoROI));
        _setHeader(&sH265VideoROI, sizeof(sH265VideoROI));
        sH265VideoROI.nIdx = index;
        sH265VideoROI.nPortIndex = 1;
        omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH265ROICfg, &sH265VideoROI);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
            return MI_RET_FAIL;
        }
        vencRoiCfg->idx = sH265VideoROI.nIdx;
        vencRoiCfg->enable = sH265VideoROI.bEnable;
        vencRoiCfg->dqp = sH265VideoROI.nDqp;
        vencRoiCfg->mbX = sH265VideoROI.nCbX;
        vencRoiCfg->mbY = sH265VideoROI.nCbY;
        vencRoiCfg->mbW = sH265VideoROI.nCbW;
        vencRoiCfg->mbH = sH265VideoROI.nCbH;
    }
    return MI_RET_SUCCESS;
}

/* the low half of a frame rate is the numerator, the high half the denominator, 0 for 1 */
static inline void _MI_VENC_ToOmxFrameRate(const VencFramerate_t *frameRate, FrameRate *pSrc, FrameRate *pDst)
{
    pSrc->nFmrateNum = frameRate->srcFrmRate << 10;
    pSrc->nFmrateDen = 1024;
    pDst->nFmrateNum = frameRate->dstFrmRate & 0xffff;
    pDst->nFmrateDen = frameRate->dstFrmRate >> 16;
    if (pDst->nFmrateDen == 0)
        pDst->nFmrateDen = 1;
}

MI_RET _MI_VENC_SetFrameRate(S32 VeChn, VencFramerate_t *frameRate)
{
    OMX_ERRORTYPE omx_err;
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_CONFIG_H264_FPS vH264Fps;
    OMX_CONFIG_H265_FPS vH265Fps;
    OMX_CONFIG_MJPG_FPS vMjpegFps;
    S32 procParam[3];

    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    switch (chnCtxt->attr.veAttr.enType)
    {
    case VIDEO_PLAYLOAD_H264:
        memset(&vH264Fps, 0, sizeof(vH264Fps));
        _setHeader(&vH264Fps, sizeof(vH264Fps));
        vH264Fps.nPortIndex = 1;
        omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH264FPS, &vH264Fps);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
            return MI_RET_FAIL;
        }
        _MI_VENC_ToOmxFrameRate(frameRate, &vH264Fps.sSrcFrmRate, &vH264Fps.sDstFrmRate);
        LOG_WARNING(DBG_MODULE_VENC, "%s: nFmrateNum = %lu, nFmrateDen = %lu\n", __func__, vH264Fps.sDstFrmRate.nFmrateNum, vH264Fps.sDstFrmRate.nFmrateDen);
        vH264Fps.nPortIndex = 1;
        omx_err = OMX_SetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH264FPS, &vH264Fps);
        break;
    case VIDEO_PLAYLOAD_H265:
        memset(&vH265Fps, 0, sizeof(vH265Fps));
        _setHeader(&vH265Fps, sizeof(vH265Fps));
        vH265Fps.nPortIndex = 1;
        omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH265FPS, &vH265Fps);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
            return MI_RET_FAIL;
        }
        _MI_VENC_ToOmxFrameRate(frameRate, &vH265Fps.sSrcFrmRate, &vH265Fps.sDstFrmRate);
        vH265Fps.nPortIndex = 1;
        omx_err = OMX_SetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH265FPS, &vH265Fps);
        break;
    case VIDEO_PLAYLOAD_MJPEG:
        memset(&vMjpegFps, 0, sizeof(vMjpegFps));
        _setHeader(&vMjpegFps, sizeof(vMjpegFps));
        vMjpegFps.nPortIndex = 1;
        omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoMJPGFPS, &vMjpegFps);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
            return MI_RET_FAIL;
        }
        _MI_VENC_ToOmxFrameRate(frameRate, &vMjpegFps.sSrcFrmRate, &vMjpegFps.sDstFrmRate);
        vMjpegFps.nPortIndex = 1;
        omx_err = OMX_SetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoMJPGFPS, &vMjpegFps);
        break;
    default:
        LOG_WARNING(DBG_MODULE_VENC, "VeChn = %d ,enType = %d ,unSupport %s\n", VeChn, chnCtxt->attr.veAttr.enType, __func__);
        return MI_RET_FAIL;
    }
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetConfig", omx_err);
        return MI_RET_FAIL;
    }
    procParam[0] = VeChn;
    procParam[1] = frameRate->srcFrmRate;
    procParam[2] = frameRate->dstFrmRate;
    MI_Procfs_SendCmd(CMD_VENC_SET_FRAMERATE, (S8 *)procParam, sizeof(procParam));
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_SetFrameRate(VENC_CHN VeChn, const VencFramerate_t *frameRate)
{
    MI_RET mi_err;
    VencFramerate_t frmRate;
    F32 fps = 0;
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];

    LOG_DEBUG(DBG_MODULE_VENC, "%s: VeChn = %d, framerate = %d\n", __func__, VeChn, frameRate ? frameRate->dstFrmRate : 0);
    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(frameRate, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    if (chnCtxt->attr.veAttr.enType > VIDEO_PLAYLOAD_MJPEG)
    {
        LOG_WARNING(DBG_MODULE_VENC, "VeChn = %d ,enType = %d ,unSupport %s\n", VeChn, chnCtxt->attr.veAttr.enType, __func__);
        return MI_RET_FAIL;
    }
    mi_err = MI_VENC_GetFrameRate(VeChn, &frmRate);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        return mi_err;
    }
    if (_MI_LimitFrameRate(chnCtxt->attr.veAttr.sourceWidth, chnCtxt->attr.veAttr.sourceHeight, frameRate->dstFrmRate) == frmRate.dstFrmRate)
    {
        LOG_DEBUG(DBG_MODULE_VENC, "%s: VeChn = %d, frame rate are the same\n", __func__, VeChn);
        return mi_err;
    }
    mi_err = MI_VI_GetSensorFrameRate(&fps);
    if (mi_err != MI_RET_SUCCESS)
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
    frmRate.srcFrmRate = (S32)fps;
    frmRate.dstFrmRate = _MI_LimitFrameRate(chnCtxt->attr.veAttr.sourceWidth, chnCtxt->attr.veAttr.sourceHeight, frameRate->dstFrmRate);
    mi_err = _MI_VENC_SetFrameRate(VeChn, &frmRate);
    if (mi_err != MI_RET_SUCCESS)
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
    mi_err = MI_VENC_GetFrameRate(VeChn, &frmRate);
    if (mi_err != MI_RET_SUCCESS)
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
    else
        chnCtxt->attr.veAttr.dstFrmRate = frmRate.dstFrmRate;
    return mi_err;
}

MI_RET _MI_VENC_SensorFrameRateChange()
{
    S32 chn;
    F32 fps = 0;
    VencFramerate_t frmRate;
    VencFramerate_t orgFrmRate;
    OmxComponentBase_t *pComponent = NULL;
    MI_RET mi_err;

    memset(&orgFrmRate, 0, sizeof(orgFrmRate));
    mi_err = MI_VI_GetSensorFrameRate(&fps);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        return mi_err;
    }
    frmRate.srcFrmRate = (S32)fps;
    for (chn = 0; chn < 10; chn++)
    {
        _MI_VENC_GetComponentByChannel(chn, &pComponent);
        if (pComponent == NULL)
            continue;
        mi_err = MI_VENC_GetFrameRate(chn, &orgFrmRate);
        if (mi_err != MI_RET_SUCCESS)
            LOG_WARNING(DBG_MODULE_VENC, "[%s:%d] err=%d\n", __func__, __LINE__, mi_err);
        frmRate.dstFrmRate = orgFrmRate.dstFrmRate;
        mi_err = _MI_VENC_SetFrameRate(chn, &frmRate);
        if (mi_err != MI_RET_SUCCESS)
            LOG_WARNING(DBG_MODULE_VENC, "[%s:%d] err=%d\n", __func__, __LINE__, mi_err);
    }
    return MI_RET_SUCCESS;
}

static inline void _MI_VENC_FromOmxFrameRate(VencFramerate_t *frameRate, const FrameRate *pSrc, const FrameRate *pDst)
{
    U32 num = pDst->nFmrateNum;
    U32 den = pDst->nFmrateDen;

    frameRate->srcFrmRate = (double)pSrc->nFmrateNum / (double)pSrc->nFmrateDen;
    if (num % den == 0 && den != 0)
    {
        num = num / den;
        den = den / den;
    }
    if (den == 1)
        den = 0;
    frameRate->dstFrmRate = num | (den << 16);
}

MI_RET MI_VENC_GetFrameRate(VENC_CHN VeChn, VencFramerate_t *frameRate)
{
    OMX_ERRORTYPE omx_err;
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_CONFIG_H264_FPS vH264Fps;
    OMX_CONFIG_H265_FPS vH265Fps;
    OMX_CONFIG_MJPG_FPS vMjpegFps;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(frameRate, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    if (chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264)
    {
        memset(&vH264Fps, 0, sizeof(vH264Fps));
        _setHeader(&vH264Fps, sizeof(vH264Fps));
        vH264Fps.nPortIndex = 1;
        omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH264FPS, &vH264Fps);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
            return MI_RET_FAIL;
        }
        _MI_VENC_FromOmxFrameRate(frameRate, &vH264Fps.sSrcFrmRate, &vH264Fps.sDstFrmRate);
    }
    else if (chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H265)
    {
        memset(&vH265Fps, 0, sizeof(vH265Fps));
        _setHeader(&vH265Fps, sizeof(vH265Fps));
        vH265Fps.nPortIndex = 1;
        omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH265FPS, &vH265Fps);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
            return MI_RET_FAIL;
        }
        _MI_VENC_FromOmxFrameRate(frameRate, &vH265Fps.sSrcFrmRate, &vH265Fps.sDstFrmRate);
    }
    else if (chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_MJPEG)
    {
        memset(&vMjpegFps, 0, sizeof(vMjpegFps));
        _setHeader(&vMjpegFps, sizeof(vMjpegFps));
        vMjpegFps.nPortIndex = 1;
        omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoMJPGFPS, &vMjpegFps);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
            return MI_RET_FAIL;
        }
        _MI_VENC_FromOmxFrameRate(frameRate, &vMjpegFps.sSrcFrmRate, &vMjpegFps.sDstFrmRate);
    }
    return MI_RET_SUCCESS;
}

MI_RET _MI_VENC_SetResolution(S32 VeChn, OMX_U32 nWidth, OMX_U32 nHeight)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_CONFIG_H264_NEWSEQ vH264NewSeq;
    OMX_CONFIG_H265_NEWSEQ vH265NewSeq;
    OMX_CONFIG_JPEG_NEWSEQ vJPEGNewSeq;
    OMX_ERRORTYPE omx_err;
    MI_RET mi_err;
    VencFramerate_t frameRate;

    memset(&frameRate, 0, sizeof(frameRate));
    mi_err = MI_VENC_GetFrameRate(VeChn, &frameRate);
    if (mi_err != MI_RET_SUCCESS)
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
    if (chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264)
    {
        memset(&vH264NewSeq, 0, sizeof(vH264NewSeq));
        _setHeader(&vH264NewSeq, sizeof(vH264NewSeq));
        vH264NewSeq.nPortIndex = 1;
        omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH264NewSeq, &vH264NewSeq);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
        vH264NewSeq.nPortIndex = 1;
        vH264NewSeq.nWidth = nWidth;
        vH264NewSeq.nHeight = nHeight;
        vH264NewSeq.sFramerate.nFmrateNum = frameRate.dstFrmRate & 0xffff;
        vH264NewSeq.sFramerate.nFmrateDen = frameRate.dstFrmRate >> 16;
        if (vH264NewSeq.sFramerate.nFmrateDen == 0)
            vH264NewSeq.sFramerate.nFmrateDen = 1;
        omx_err = OMX_SetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH264NewSeq, &vH264NewSeq);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetConfig", omx_err);
        LOG_INFO(DBG_MODULE_VENC, "venc channel %d (h264) NewSeq %lux%lu\n", VeChn, nWidth, nHeight);
    }
    else if (chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_MJPEG)
    {
        memset(&vJPEGNewSeq, 0, sizeof(vJPEGNewSeq));
        _setHeader(&vJPEGNewSeq, sizeof(vJPEGNewSeq));
        vJPEGNewSeq.nPortIndex = 1;
        omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigJpegNewSeq, &vJPEGNewSeq);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
        vJPEGNewSeq.nPortIndex = 1;
        vJPEGNewSeq.nWidth = nWidth;
        vJPEGNewSeq.nHeight = nHeight;
        omx_err = OMX_SetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigJpegNewSeq, &vJPEGNewSeq);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetConfig", omx_err);
        /* SigmaStar gives 4 as module, so DBG_MODULE_ALL does not turn it on */
        LOG_INFO(4, "venc channel %d (jpeg) NewSeq %lux%lu\n", VeChn, nWidth, nHeight);
    }
    else
    {
        memset(&vH265NewSeq, 0, sizeof(vH265NewSeq));
        _setHeader(&vH265NewSeq, sizeof(vH265NewSeq));
        vH265NewSeq.nPortIndex = 1;
        omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH265NewSeq, &vH265NewSeq);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
        vH265NewSeq.nPortIndex = 1;
        vH265NewSeq.nWidth = nWidth;
        vH265NewSeq.nHeight = nHeight;
        vH265NewSeq.sFramerate.nFmrateNum = frameRate.dstFrmRate & 0xffff;
        vH265NewSeq.sFramerate.nFmrateDen = frameRate.dstFrmRate >> 16;
        if (vH265NewSeq.sFramerate.nFmrateDen == 0)
            vH265NewSeq.sFramerate.nFmrateDen = 1;
        omx_err = OMX_SetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH265NewSeq, &vH265NewSeq);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetConfig", omx_err);
        LOG_INFO(DBG_MODULE_VENC, "venc channel %d (h265) NewSeq %lux%lu\n", VeChn, nWidth, nHeight);
    }
    return mi_err;
}

static inline MI_RET MI_VENC_IgnoreError(S32 VeChn, BOOL bIgnore)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OmxComponentBase_t *pComponent = NULL;
    MI_RET mi_err;

    chnCtxt->ignoreErr = bIgnore;
    mi_err = _MI_VENC_GetComponentByChannel(VeChn, &pComponent);
    if (mi_err != MI_RET_SUCCESS)
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
    return mi_err;
}

MI_RET MI_VENC_SetResolution(VENC_CHN VeChn, const Size_t *size)
{
    MI_RET mi_err;
    S32 ViChn;
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OmxComponentBase_t *pComponent = NULL;
    OMX_U32 nWidth;
    OMX_U32 nHeight;
    Size_t oldSize = {0};
    S32 procParam[3];
    VencFramerate_t frameRate;
    S32 nUnbind;

    CHECK_HANDLE(size, MI_RET_BAD_PARAMETER);
    nWidth = size->width;
    nHeight = size->height;
    nUnbind = _MI_OS_GetProp_S32("mi.vi.mian.stream.unbind", 0);
    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    mi_err = _MI_VENC_GetComponentByChannel(VeChn, &pComponent);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        return mi_err;
    }
    CHECK_HANDLE(pComponent, MI_RET_BAD_PARAMETER);
    if (chnCtxt->attr.veAttr.enType > VIDEO_PLAYLOAD_MJPEG)
    {
        LOG_ERROR(DBG_MODULE_VENC, "VeChn = %d ,enType = %d ,unSupport %s\n", VeChn, chnCtxt->attr.veAttr.enType, __func__);
        return MI_RET_FAIL;
    }
    if (size->width == 0 || size->height == 0)
    {
        LOG_WARNING(DBG_MODULE_VENC, "%s: VeChn = %d resolution invalid width = %d, height = %d\n", __func__, VeChn, size->width, size->height);
        return MI_RET_BAD_PARAMETER;
    }
    mi_err = MI_VENC_GetResolution(VeChn, &oldSize);
    if (mi_err != MI_RET_SUCCESS)
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
    nWidth = (nWidth + 15) & ~15;
    ViChn = _MI_VM_GetBind(VeChn, 1);
    if (ViChn != 0)
    {
        if (oldSize.width == nWidth && oldSize.height == nHeight)
        {
            LOG_WARNING(DBG_MODULE_VENC, "%s: VeChn = %d resolution is the same\n", __func__, VeChn);
            return MI_RET_SUCCESS;
        }
        if (ViChn == -1)
        {
            LOG_ERROR(DBG_MODULE_VENC, "%s: VeChn = %d not bind to any vi\n", __func__, VeChn);
            return MI_RET_FAIL;
        }
    }
    if (_MI_VM_GetBind(ViChn, 2) != -1)
    {
        LOG_ERROR(DBG_MODULE_VENC, "%s: ViChn = %d have share bind,please disconnect share bind first\n", __func__, ViChn);
        return MI_RET_FAIL;
    }

    if (ViChn == 0 && nUnbind == 0)
    {
        chnCtxt->attr.veAttr.sourceWidth = nWidth;
        chnCtxt->attr.veAttr.sourceHeight = nHeight;
        mi_err = _MI_VENC_SetResolution(VeChn, nWidth, nHeight);
        if (mi_err != MI_RET_SUCCESS)
            LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        mi_err = _MI_VI_SetResolution(ViChn, nWidth, nHeight);
        if (mi_err != MI_RET_SUCCESS)
            LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        LOG_DEBUG(DBG_MODULE_VENC, "%s %d Exit\n", __func__, __LINE__);
    }
    else
    {
        mi_err = MI_VENC_IgnoreError(VeChn, TRUE);
        if (mi_err != MI_RET_SUCCESS)
            return mi_err;
        fprintf(stderr, "Enter %s line: %d\n", __func__, __LINE__);
        mi_err = _MI_VENC_StopRecvPic(VeChn, FALSE);
        if (mi_err != MI_RET_SUCCESS)
            LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        mi_err = MI_VM_UnBind(ViChn, VeChn);
        if (mi_err != MI_RET_SUCCESS)
            LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        chnCtxt->attr.veAttr.sourceWidth = nWidth;
        chnCtxt->attr.veAttr.sourceHeight = nHeight;
        mi_err = MI_VENC_SetChnAttr(VeChn, &chnCtxt->attr);
        if (mi_err != MI_RET_SUCCESS)
            LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        mi_err = _MI_VI_SetResolution(ViChn, nWidth, nHeight);
        if (mi_err != MI_RET_SUCCESS)
            LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        mi_err = MI_VM_Bind(ViChn, VeChn);
        if (mi_err != MI_RET_SUCCESS)
            LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        mi_err = MI_VENC_StartRecvPic(VeChn);
        if (mi_err != MI_RET_SUCCESS)
            LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        chnCtxt->ignoreErr = FALSE;
        LOG_DEBUG(DBG_MODULE_VENC, "%s %d Exit\n", __func__, __LINE__);
    }
    MI_VENC_GetFrameRate(VeChn, &frameRate);
    MI_VENC_SetFrameRate(VeChn, &frameRate);
    procParam[0] = VeChn;
    procParam[1] = nWidth;
    procParam[2] = nHeight;
    MI_Procfs_SendCmd(CMD_VENC_SET_RESOLUTION, (S8 *)procParam, sizeof(procParam));
    return mi_err;
}

MI_RET _MI_VENC_ResetResolution(S32 VeChn)
{
    Size_t size;

    if (g_VencContext.chnContext[VeChn].component.omx_handle != NULL)
    {
        size.width = g_VencContext.chnContext[VeChn].attr.veAttr.sourceWidth;
        size.height = g_VencContext.chnContext[VeChn].attr.veAttr.sourceHeight;
        return MI_VENC_SetResolution(VeChn, &size);
    }
    printf("[%s %d] err Invalid handle!\n", __func__, __LINE__);
    return MI_RET_INVALID_STATE;
}

MI_RET MI_VENC_GetResolution(VENC_CHN VeChn, Size_t *size)
{
    OMX_ERRORTYPE omx_err;
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_CONFIG_H264_NEWSEQ vH264NewSeq;
    OMX_CONFIG_H265_NEWSEQ vH265NewSeq;
    OMX_CONFIG_JPEG_NEWSEQ vJPEGNewSeq;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(size, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    if (chnCtxt->attr.veAttr.enType > VIDEO_PLAYLOAD_MJPEG)
    {
        size->width = chnCtxt->attr.veAttr.sourceWidth;
        size->height = chnCtxt->attr.veAttr.sourceHeight;
        return MI_RET_SUCCESS;
    }
    if (chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264)
    {
        memset(&vH264NewSeq, 0, sizeof(vH264NewSeq));
        _setHeader(&vH264NewSeq, sizeof(vH264NewSeq));
        vH264NewSeq.nPortIndex = 1;
        omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH264NewSeq, &vH264NewSeq);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
            return MI_RET_FAIL;
        }
        size->width = vH264NewSeq.nWidth;
        size->height = vH264NewSeq.nHeight;
    }
    else if (chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_MJPEG)
    {
        memset(&vJPEGNewSeq, 0, sizeof(vJPEGNewSeq));
        _setHeader(&vJPEGNewSeq, sizeof(vJPEGNewSeq));
        vJPEGNewSeq.nPortIndex = 1;
        omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigJpegNewSeq, &vJPEGNewSeq);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
            return MI_RET_FAIL;
        }
        size->width = vJPEGNewSeq.nWidth;
        size->height = vJPEGNewSeq.nHeight;
    }
    else
    {
        memset(&vH265NewSeq, 0, sizeof(vH265NewSeq));
        _setHeader(&vH265NewSeq, sizeof(vH265NewSeq));
        vH265NewSeq.nPortIndex = 1;
        omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH265NewSeq, &vH265NewSeq);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
            return MI_RET_FAIL;
        }
        size->width = vH265NewSeq.nWidth;
        size->height = vH265NewSeq.nHeight;
    }
    if (size->height != chnCtxt->attr.veAttr.sourceHeight || size->width != chnCtxt->attr.veAttr.sourceWidth)
    {
        LOG_WARNING(DBG_MODULE_VENC, " %s warning: sourceHeight = %u height = %u\n", __func__, chnCtxt->attr.veAttr.sourceHeight, size->height);
        LOG_WARNING(DBG_MODULE_VENC, " %s warning: sourceWidth = %u width = %u\n", __func__, chnCtxt->attr.veAttr.sourceWidth, size->width);
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_SetH264SliceSplit(VENC_CHN VeChn, const VencH264SliceSplit_t *sliceSplit)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_H264_MSLICE sVideoSliceSplit;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(sliceSplit, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264, MI_RET_BAD_PARAMETER);
    memset(&sVideoSliceSplit, 0, sizeof(sVideoSliceSplit));
    _setHeader(&sVideoSliceSplit, sizeof(sVideoSliceSplit));
    sVideoSliceSplit.nPortIndex = 1;
    omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH264SliceSplit, &sVideoSliceSplit);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
        return MI_RET_FAIL;
    }
    sVideoSliceSplit.nRows = sliceSplit->rows;
    sVideoSliceSplit.nBits = sliceSplit->bits;
    sVideoSliceSplit.nPortIndex = 1;
    omx_err = OMX_SetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH264SliceSplit, &sVideoSliceSplit);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetConfig", omx_err);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_GetH264SliceSplit(VENC_CHN VeChn, VencH264SliceSplit_t *sliceSplit)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_H264_MSLICE sVideoSliceSplit;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(sliceSplit, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264, MI_RET_BAD_PARAMETER);
    memset(&sVideoSliceSplit, 0, sizeof(sVideoSliceSplit));
    _setHeader(&sVideoSliceSplit, sizeof(sVideoSliceSplit));
    sVideoSliceSplit.nPortIndex = 1;
    omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH264SliceSplit, &sVideoSliceSplit);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
        return MI_RET_FAIL;
    }
    sliceSplit->rows = sVideoSliceSplit.nRows;
    sliceSplit->bits = sVideoSliceSplit.nBits;
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_SetH264InterPred(VENC_CHN VeChn, const VencH264InterPred_t *interPred)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_H264_INTER_PRED sVideoInterpred;
    OMX_STATETYPE omx_state;

    memset(&sVideoInterpred, 0, sizeof(sVideoInterpred));
    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(interPred, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    omx_err = OmxComponentGetState((OmxComponentBase_t *)&chnCtxt->component, &omx_state);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxComponentGetState", omx_err);
        return MI_RET_FAIL;
    }
    CHECK_TYPE(omx_state == OMX_StateLoaded, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264, MI_RET_BAD_PARAMETER);
    memset(&sVideoInterpred, 0, sizeof(sVideoInterpred));
    _setHeader(&sVideoInterpred, sizeof(sVideoInterpred));
    sVideoInterpred.nPortIndex = 1;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH264InterPred, &sVideoInterpred);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetParameter", omx_err);
        return MI_RET_FAIL;
    }
    sVideoInterpred.nDmv_X = interPred->dmvX;
    sVideoInterpred.nDmv_Y = interPred->dmvY;
    sVideoInterpred.nSubpel = interPred->subpel;
    sVideoInterpred.bInter4x4PredEn = interPred->inter4x4PredEn;
    sVideoInterpred.bInter8x4PredEn = interPred->inter8x4PredEn;
    sVideoInterpred.bInter4x8PredEn = interPred->inter4x8PredEn;
    sVideoInterpred.bInter8x8PredEn = interPred->inter8x8PredEn;
    sVideoInterpred.bInter16x8PredEn = interPred->inter16x8PredEn;
    sVideoInterpred.bInter8x16PredEn = interPred->inter8x16PredEn;
    sVideoInterpred.bInter16x16PredEn = interPred->inter16x16PredEn;
    sVideoInterpred.bInterSKIPPredEn = interPred->interSKIPPredEn;
    sVideoInterpred.nPortIndex = 1;
    omx_err = OMX_SetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH264InterPred, &sVideoInterpred);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetParameter", omx_err);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_GetH264InterPred(VENC_CHN VeChn, VencH264InterPred_t *interPred)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_H264_INTER_PRED sVideoInterpred;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(interPred, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264, MI_RET_BAD_PARAMETER);
    memset(&sVideoInterpred, 0, sizeof(sVideoInterpred));
    _setHeader(&sVideoInterpred, sizeof(sVideoInterpred));
    sVideoInterpred.nPortIndex = 1;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH264InterPred, &sVideoInterpred);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetParameter", omx_err);
        return MI_RET_FAIL;
    }
    interPred->dmvX = sVideoInterpred.nDmv_X;
    interPred->dmvY = sVideoInterpred.nDmv_Y;
    interPred->subpel = sVideoInterpred.nSubpel;
    interPred->inter4x4PredEn = sVideoInterpred.bInter4x4PredEn;
    interPred->inter8x4PredEn = sVideoInterpred.bInter8x4PredEn;
    interPred->inter4x8PredEn = sVideoInterpred.bInter4x8PredEn;
    interPred->inter8x8PredEn = sVideoInterpred.bInter8x8PredEn;
    interPred->inter16x8PredEn = sVideoInterpred.bInter16x8PredEn;
    interPred->inter8x16PredEn = sVideoInterpred.bInter8x16PredEn;
    interPred->inter16x16PredEn = sVideoInterpred.bInter16x16PredEn;
    interPred->interSKIPPredEn = sVideoInterpred.bInterSKIPPredEn;
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_SetH264IntraPred(VENC_CHN VeChn, const VencH264IntraPred_t *intraPred)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_AVCTYPE sVideoAvcParam;
    OMX_STATETYPE omx_state;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(intraPred, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    omx_err = OmxComponentGetState((OmxComponentBase_t *)&chnCtxt->component, &omx_state);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxComponentGetState", omx_err);
        return MI_RET_FAIL;
    }
    CHECK_TYPE(omx_state == OMX_StateLoaded, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264, MI_RET_BAD_PARAMETER);
    memset(&sVideoAvcParam, 0, sizeof(sVideoAvcParam));
    _setHeader(&sVideoAvcParam, sizeof(sVideoAvcParam));
    sVideoAvcParam.nPortIndex = 1;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH264IntraPred, &sVideoAvcParam);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetParameter", omx_err);
        return MI_RET_FAIL;
    }
    sVideoAvcParam.bconstIpred = intraPred->constIpred;
    sVideoAvcParam.nPortIndex = 1;
    omx_err = OMX_SetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH264IntraPred, &sVideoAvcParam);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetParameter", omx_err);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_GetH264IntraPred(VENC_CHN VeChn, VencH264IntraPred_t *intraPred)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_AVCTYPE sVideoAvcParam;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(intraPred, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264, MI_RET_BAD_PARAMETER);
    memset(&sVideoAvcParam, 0, sizeof(sVideoAvcParam));
    _setHeader(&sVideoAvcParam, sizeof(sVideoAvcParam));
    sVideoAvcParam.nPortIndex = 1;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH264IntraPred, &sVideoAvcParam);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetParameter", omx_err);
        return MI_RET_FAIL;
    }
    intraPred->constIpred = sVideoAvcParam.bconstIpred;
    return MI_RET_SUCCESS;
}

MI_RET _MI_VENC_SetOldH264Gop(S32 VeChn, VencGop_t *h264Gop)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_BITRATETYPE sVideoBitrate;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(h264Gop, MI_RET_BAD_PARAMETER);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264, MI_RET_BAD_PARAMETER);
    memset(&sVideoBitrate, 0, sizeof(sVideoBitrate));
    _setHeader(&sVideoBitrate, sizeof(sVideoBitrate));
    sVideoBitrate.nPortIndex = 1;
    omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH264Bitrate, &sVideoBitrate);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
        return MI_RET_FAIL;
    }
    sVideoBitrate.nGop = h264Gop->nPFrames;
    sVideoBitrate.nPortIndex = 1;
    LOG_DEBUG(DBG_MODULE_VENC, " %s: VencH264BitrateControl_t nPFrames = %d\n", __func__, h264Gop->nPFrames);
    LOG_DEBUG(DBG_MODULE_VENC, " %s: OMX_VIDEO_PARAM_BITRATETYPE controlRate = %d, targetBitrate = %ld, refQp = %ld, nGop = %ld\n", __func__, sVideoBitrate.eControlRate, sVideoBitrate.nTargetBitrate, sVideoBitrate.nRefQp, sVideoBitrate.nGop);
    omx_err = OMX_SetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH264Bitrate, &sVideoBitrate);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetConfig", omx_err);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET _MI_VENC_GetOldH264Gop(S32 VeChn, VencGop_t *h264Gop)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_BITRATETYPE sVideoBitrate;

    memset(&sVideoBitrate, 0, sizeof(sVideoBitrate));
    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(h264Gop, MI_RET_BAD_PARAMETER);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264, MI_RET_BAD_PARAMETER);
    memset(&sVideoBitrate, 0, sizeof(sVideoBitrate));
    _setHeader(&sVideoBitrate, sizeof(sVideoBitrate));
    sVideoBitrate.nPortIndex = 1;
    omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH264Bitrate, &sVideoBitrate);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
        return MI_RET_FAIL;
    }
    h264Gop->nPFrames = sVideoBitrate.nGop;
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_SetH264Gop(VENC_CHN VeChn, const VencGop_t *h264Gop)
{
    MI_RET mi_err;
    VencRcParamEx_t rcParam;
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(h264Gop, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264, MI_RET_BAD_PARAMETER);
    if (_MI_VENC_IsOldBitrateControl(VeChn, chnCtxt->attr.veAttr.enType))
        return _MI_VENC_SetOldH264Gop(VeChn, (VencGop_t *)h264Gop);
    mi_err = _MI_VENC_GetRcParamEx(VeChn, &rcParam);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        return mi_err;
    }
    mi_err = _MI_VENC_SetGop2RcParam(&rcParam, h264Gop->nPFrames);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        return mi_err;
    }
    mi_err = _MI_VENC_SetRcParamEx(VeChn, &rcParam);
    if (mi_err != MI_RET_SUCCESS)
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
    return mi_err;
}

MI_RET MI_VENC_GetH264Gop(VENC_CHN VeChn, VencGop_t *h264Gop)
{
    MI_RET mi_err;
    VencRcParamEx_t rcParam;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    if (h264Gop == NULL)
    {
        printf("[%s %d] err Invalid handle!\n", __func__, __LINE__);
        return MI_RET_BAD_PARAMETER;
    }
    if (g_VencContext.chnContext[VeChn].component.omx_handle == NULL)
    {
        printf("[%s %d] err Invalid handle!\n", __func__, __LINE__);
        return MI_RET_INVALID_STATE;
    }
    if (g_VencContext.chnContext[VeChn].attr.veAttr.enType != VIDEO_PLAYLOAD_H264)
    {
        printf("[%s %d] err Invalid param!\n", __func__, __LINE__);
        return MI_RET_BAD_PARAMETER;
    }
    if (_MI_VENC_IsOldBitrateControl(VeChn, VIDEO_PLAYLOAD_H264))
        return _MI_VENC_GetOldH264Gop(VeChn, h264Gop);
    mi_err = _MI_VENC_GetRcParamEx(VeChn, &rcParam);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        return mi_err;
    }
    mi_err = _MI_VENC_GetGopFromRcParam(&rcParam, &h264Gop->nPFrames);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        return mi_err;
    }
    LOG_DEBUG(DBG_MODULE_VENC, "%s: h264Gop->nPFrames = %u\n", __func__, h264Gop->nPFrames);
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_SetH264Entropy(VENC_CHN VeChn, const VencH264Entropy_t *h264Entropy)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_AVCTYPE sVideoEntropy;
    OMX_STATETYPE omx_state;

    memset(&sVideoEntropy, 0, sizeof(sVideoEntropy));
    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(h264Entropy, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    omx_err = OmxComponentGetState((OmxComponentBase_t *)&chnCtxt->component, &omx_state);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxComponentGetState", omx_err);
        return MI_RET_FAIL;
    }
    CHECK_TYPE(omx_state == OMX_StateLoaded, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264, MI_RET_BAD_PARAMETER);
    memset(&sVideoEntropy, 0, sizeof(sVideoEntropy));
    _setHeader(&sVideoEntropy, sizeof(sVideoEntropy));
    sVideoEntropy.nPortIndex = 1;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH264Entropy, &sVideoEntropy);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetParameter", omx_err);
        return MI_RET_FAIL;
    }
    sVideoEntropy.bEntropyCodingCABAC = h264Entropy->entropyCodingCabac;
    sVideoEntropy.nPortIndex = 1;
    omx_err = OMX_SetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH264Entropy, &sVideoEntropy);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetParameter", omx_err);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_GetH264Entropy(VENC_CHN VeChn, VencH264Entropy_t *h264Entropy)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_AVCTYPE sVideoEntropy;

    memset(&sVideoEntropy, 0, sizeof(sVideoEntropy));
    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(h264Entropy, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264, MI_RET_BAD_PARAMETER);
    memset(&sVideoEntropy, 0, sizeof(sVideoEntropy));
    _setHeader(&sVideoEntropy, sizeof(sVideoEntropy));
    sVideoEntropy.nPortIndex = 1;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH264Entropy, &sVideoEntropy);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetParameter", omx_err);
        return MI_RET_FAIL;
    }
    h264Entropy->entropyCodingCabac = sVideoEntropy.bEntropyCodingCABAC;
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_SetH264Poc(VENC_CHN VeChn, const VencH264Poc_t *h264Poc)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_AVCTYPE sVideoAvcParam;
    OMX_STATETYPE omx_state;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(h264Poc, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    omx_err = OmxComponentGetState((OmxComponentBase_t *)&chnCtxt->component, &omx_state);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxComponentGetState", omx_err);
        return MI_RET_FAIL;
    }
    CHECK_TYPE(omx_state == OMX_StateLoaded, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264, MI_RET_BAD_PARAMETER);
    memset(&sVideoAvcParam, 0, sizeof(sVideoAvcParam));
    _setHeader(&sVideoAvcParam, sizeof(sVideoAvcParam));
    sVideoAvcParam.nPortIndex = 1;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH264Poc, &sVideoAvcParam);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetParameter", omx_err);
        return MI_RET_FAIL;
    }
    sVideoAvcParam.nPocType = h264Poc->pocType;
    sVideoAvcParam.nPortIndex = 1;
    omx_err = OMX_SetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH264Poc, &sVideoAvcParam);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetParameter", omx_err);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_GetH264Poc(VENC_CHN VeChn, VencH264Poc_t *h264Poc)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_AVCTYPE sVideoAvcParam;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(h264Poc, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264, MI_RET_BAD_PARAMETER);
    memset(&sVideoAvcParam, 0, sizeof(sVideoAvcParam));
    _setHeader(&sVideoAvcParam, sizeof(sVideoAvcParam));
    sVideoAvcParam.nPortIndex = 1;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH264Poc, &sVideoAvcParam);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetParameter", omx_err);
        return MI_RET_FAIL;
    }
    h264Poc->pocType = sVideoAvcParam.nPocType;
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_SetH264Dblk(VENC_CHN VeChn, const VencH264Dblk_t *h264Dblk)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_H264_DBLOCKING sVideoDblcoking;
    OMX_STATETYPE omx_state;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(h264Dblk, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    OmxComponentGetState((OmxComponentBase_t *)&chnCtxt->component, &omx_state);
    CHECK_TYPE(omx_state == OMX_StateLoaded, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264, MI_RET_BAD_PARAMETER);
    memset(&sVideoDblcoking, 0, sizeof(sVideoDblcoking));
    _setHeader(&sVideoDblcoking, sizeof(sVideoDblcoking));
    sVideoDblcoking.nPortIndex = 1;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH264Dblk, &sVideoDblcoking);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetParameter", omx_err);
        return MI_RET_FAIL;
    }
    sVideoDblcoking.deblock_filter_control = h264Dblk->deblockFiterControl;
    sVideoDblcoking.disable_deblocking_filter_idc = h264Dblk->disableDeblockingFilterIdc;
    sVideoDblcoking.slice_alpha_c0_offset = h264Dblk->sliceAlphaC0Offset;
    sVideoDblcoking.slice_beta_offset = h264Dblk->sliceBetaOffset;
    sVideoDblcoking.nPortIndex = 1;
    omx_err = OMX_SetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH264Dblk, &sVideoDblcoking);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetParameter", omx_err);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_GetH264Dblk(VENC_CHN VeChn, VencH264Dblk_t *h264Dblk)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_H264_DBLOCKING sVideoDblcoking;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(h264Dblk, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264, MI_RET_BAD_PARAMETER);
    memset(&sVideoDblcoking, 0, sizeof(sVideoDblcoking));
    _setHeader(&sVideoDblcoking, sizeof(sVideoDblcoking));
    sVideoDblcoking.nPortIndex = 1;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH264Dblk, &sVideoDblcoking);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetParameter", omx_err);
        return MI_RET_FAIL;
    }
    h264Dblk->deblockFiterControl = sVideoDblcoking.deblock_filter_control;
    h264Dblk->disableDeblockingFilterIdc = sVideoDblcoking.disable_deblocking_filter_idc;
    h264Dblk->sliceAlphaC0Offset = sVideoDblcoking.slice_alpha_c0_offset;
    h264Dblk->sliceBetaOffset = sVideoDblcoking.slice_beta_offset;
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_SetH264Disposable(VENC_CHN VeChn, const VencDisposable_t *h264Disposable)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_H264_DISPOSABLE sVideoDisposable;
    OMX_STATETYPE omx_state;
    S32 procParam[2];

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(h264Disposable, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    OmxComponentGetState((OmxComponentBase_t *)&chnCtxt->component, &omx_state);
    CHECK_TYPE(omx_state == OMX_StateLoaded, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264, MI_RET_BAD_PARAMETER);
    memset(&sVideoDisposable, 0, sizeof(sVideoDisposable));
    _setHeader(&sVideoDisposable, sizeof(sVideoDisposable));
    sVideoDisposable.nPortIndex = 1;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH264Disposable, &sVideoDisposable);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetParameter", omx_err);
        return MI_RET_FAIL;
    }
    sVideoDisposable.bDisposable = h264Disposable->disposable;
    sVideoDisposable.nPortIndex = 1;
    omx_err = OMX_SetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH264Disposable, &sVideoDisposable);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetParameter", omx_err);
        return MI_RET_FAIL;
    }
    procParam[0] = VeChn;
    procParam[1] = sVideoDisposable.bDisposable;
    MI_Procfs_SendCmd(CMD_VENC_SET_DISPOSE, (S8 *)procParam, sizeof(procParam));
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_GetH264Disposable(VENC_CHN VeChn, VencDisposable_t *h264Disposable)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_H264_DISPOSABLE sVideoDisposable;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(h264Disposable, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264, MI_RET_BAD_PARAMETER);
    memset(&sVideoDisposable, 0, sizeof(sVideoDisposable));
    _setHeader(&sVideoDisposable, sizeof(sVideoDisposable));
    sVideoDisposable.nPortIndex = 1;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH264Disposable, &sVideoDisposable);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetParameter", omx_err);
        return MI_RET_FAIL;
    }
    h264Disposable->disposable = sVideoDisposable.bDisposable;
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_InsertUserData(VENC_CHN VeChn, U8 *pData, U32 len)
{
    OMX_ERRORTYPE omx_err;
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    U8 *pSeiPacket;
    U8 *pEbsp;
    U16 esp_len;
    S32 offset;
    S32 restLen;
    OMX_CONFIG_H264_SEI sH264VideoSEI = {0};
    OMX_CONFIG_H265_SEI sH265VideoSEI = {0};

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(pData, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(len, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    if (chnCtxt->attr.veAttr.enType > VIDEO_PLAYLOAD_H265)
    {
        LOG_ERROR(DBG_MODULE_VENC, "VeChn = %d ,enType = %d ,unSupport %s\n", VeChn, chnCtxt->attr.veAttr.enType, __func__);
        return MI_RET_FAIL;
    }
    if (len > 1024)
    {
        LOG_ERROR(DBG_MODULE_VENC, " %s: user data too large = %d\n", __func__, len);
        return MI_RET_FAIL;
    }
    /* a zero can need an escape byte for every two bytes of the data */
    pSeiPacket = malloc(1024 * 3 / 2 + 13);
    CHECK_HANDLE(pSeiPacket, MI_RET_BAD_PARAMETER);
    pEbsp = malloc(1024 * 3 / 2);
    CHECK_HANDLE(pEbsp, MI_RET_BAD_PARAMETER);
    esp_len = MI_VAT_RBSPtoEBSP(pEbsp, pData, len);
    restLen = len;

    offset = 0;
    pSeiPacket[offset++] = 0;
    pSeiPacket[offset++] = 0;
    pSeiPacket[offset++] = 0;
    pSeiPacket[offset++] = 1;
    if (chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264)
        pSeiPacket[offset++] = 0x06;
    else
    {
        pSeiPacket[offset++] = 0x4e;
        pSeiPacket[offset++] = 0x01;
    }
    pSeiPacket[offset++] = 240;
    while (restLen >= 255)
    {
        pSeiPacket[offset++] = 255;
        restLen -= 255;
    }
    pSeiPacket[offset++] = restLen;
    memcpy(pSeiPacket + offset, pEbsp, esp_len);
    offset += esp_len;
    pSeiPacket[offset++] = 0x80;

    if (chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264)
    {
        memset(&sH264VideoSEI, 0, sizeof(sH264VideoSEI));
        _setHeader(&sH264VideoSEI, sizeof(sH264VideoSEI));
        sH264VideoSEI.nPortIndex = 1;
        sH264VideoSEI.pU8data = pSeiPacket;
        sH264VideoSEI.u32Len = offset;
        omx_err = OMX_SetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH264InsertUserData, &sH264VideoSEI);
    }
    else
    {
        memset(&sH265VideoSEI, 0, sizeof(sH265VideoSEI));
        _setHeader(&sH265VideoSEI, sizeof(sH265VideoSEI));
        sH265VideoSEI.nPortIndex = 1;
        sH265VideoSEI.pU8data = pSeiPacket;
        sH265VideoSEI.u32Len = offset;
        omx_err = OMX_SetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH265InsertUserData, &sH265VideoSEI);
    }
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetConfig", omx_err);
    free(pSeiPacket);
    free(pEbsp);
    return omx_err == OMX_ErrorNone ? MI_RET_SUCCESS : MI_RET_FAIL;
}

MI_RET MI_VENC_SetH265SliceSplit(VENC_CHN VeChn, const VencH265SliceSplit_t *sliceSplit)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_H265_MSLICE sVideoSliceSplit;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(sliceSplit, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H265, MI_RET_BAD_PARAMETER);
    memset(&sVideoSliceSplit, 0, sizeof(sVideoSliceSplit));
    _setHeader(&sVideoSliceSplit, sizeof(sVideoSliceSplit));
    sVideoSliceSplit.nPortIndex = 1;
    omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH265SliceSplit, &sVideoSliceSplit);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
        return MI_RET_FAIL;
    }
    sVideoSliceSplit.nRows = sliceSplit->rows;
    sVideoSliceSplit.nBits = sliceSplit->bits;
    sVideoSliceSplit.nPortIndex = 1;
    omx_err = OMX_SetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH265SliceSplit, &sVideoSliceSplit);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetConfig", omx_err);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_GetH265SliceSplit(VENC_CHN VeChn, VencH265SliceSplit_t *sliceSplit)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_H265_MSLICE sVideoSliceSplit;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(sliceSplit, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H265, MI_RET_BAD_PARAMETER);
    memset(&sVideoSliceSplit, 0, sizeof(sVideoSliceSplit));
    _setHeader(&sVideoSliceSplit, sizeof(sVideoSliceSplit));
    sVideoSliceSplit.nPortIndex = 1;
    omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH265SliceSplit, &sVideoSliceSplit);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
        return MI_RET_FAIL;
    }
    sliceSplit->rows = sVideoSliceSplit.nRows;
    sliceSplit->bits = sVideoSliceSplit.nBits;
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_SetH265PredUnit(VENC_CHN VeChn, const VencH265PredUnit_t *predUnit)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_H265_PU sVideoPredUnit;
    OMX_STATETYPE omx_state;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(predUnit, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H265, MI_RET_BAD_PARAMETER);
    OmxComponentGetState((OmxComponentBase_t *)&chnCtxt->component, &omx_state);
    CHECK_TYPE(omx_state == OMX_StateLoaded, MI_RET_INVALID_STATE);
    memset(&sVideoPredUnit, 0, sizeof(sVideoPredUnit));
    _setHeader(&sVideoPredUnit, sizeof(sVideoPredUnit));
    sVideoPredUnit.nPortIndex = 1;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH265PredUnit, &sVideoPredUnit);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetParameter", omx_err);
        return MI_RET_FAIL;
    }
    sVideoPredUnit.constrained_intra_pred_flag = predUnit->constrainedIntraPredFlag;
    sVideoPredUnit.strong_intra_smoothing_enabled_flag = predUnit->strongIntraSmoothingEnabledFlag;
    sVideoPredUnit.nPortIndex = 1;
    omx_err = OMX_SetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH265PredUnit, &sVideoPredUnit);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetParameter", omx_err);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_GetH265PredUnit(VENC_CHN VeChn, VencH265PredUnit_t *predUnit)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_H265_PU sVideoPredUnit;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(predUnit, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H265, MI_RET_BAD_PARAMETER);
    memset(&sVideoPredUnit, 0, sizeof(sVideoPredUnit));
    _setHeader(&sVideoPredUnit, sizeof(sVideoPredUnit));
    sVideoPredUnit.nPortIndex = 1;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH265PredUnit, &sVideoPredUnit);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetParameter", omx_err);
        return MI_RET_FAIL;
    }
    predUnit->constrainedIntraPredFlag = sVideoPredUnit.constrained_intra_pred_flag;
    predUnit->strongIntraSmoothingEnabledFlag = sVideoPredUnit.strong_intra_smoothing_enabled_flag;
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_SetH265Trans(VENC_CHN VeChn, const VencH265Trans_t *trans)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_H265_TRANS sVideoTrans;
    OMX_STATETYPE omx_state;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(trans, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H265, MI_RET_BAD_PARAMETER);
    OmxComponentGetState((OmxComponentBase_t *)&chnCtxt->component, &omx_state);
    CHECK_TYPE(omx_state == OMX_StateLoaded, MI_RET_INVALID_STATE);
    memset(&sVideoTrans, 0, sizeof(sVideoTrans));
    _setHeader(&sVideoTrans, sizeof(sVideoTrans));
    sVideoTrans.nPortIndex = 1;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH265Trans, &sVideoTrans);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetParameter", omx_err);
        return MI_RET_FAIL;
    }
    sVideoTrans.cqp_offset = trans->cQpOffset;
    sVideoTrans.nPortIndex = 1;
    omx_err = OMX_SetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH265Trans, &sVideoTrans);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetParameter", omx_err);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_GetH265Trans(VENC_CHN VeChn, VencH265Trans_t *trans)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_H265_TRANS sVideoTrans;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(trans, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H265, MI_RET_BAD_PARAMETER);
    memset(&sVideoTrans, 0, sizeof(sVideoTrans));
    _setHeader(&sVideoTrans, sizeof(sVideoTrans));
    sVideoTrans.nPortIndex = 1;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH265Trans, &sVideoTrans);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetParameter", omx_err);
        return MI_RET_FAIL;
    }
    trans->cQpOffset = sVideoTrans.cqp_offset;
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_SetH265Entropy(VENC_CHN VeChn, const VencH265Entropy_t *entropy)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_H265_ENTROPY sVideoEntropy;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(entropy, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H265, MI_RET_BAD_PARAMETER);
    memset(&sVideoEntropy, 0, sizeof(sVideoEntropy));
    _setHeader(&sVideoEntropy, sizeof(sVideoEntropy));
    sVideoEntropy.nPortIndex = 1;
    omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH265Entropy, &sVideoEntropy);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
        return MI_RET_FAIL;
    }
    sVideoEntropy.cabac_init_flag = entropy->cabacInitFlag;
    sVideoEntropy.nPortIndex = 1;
    omx_err = OMX_SetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH265Entropy, &sVideoEntropy);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetConfig", omx_err);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_GetH265Entropy(VENC_CHN VeChn, VencH265Entropy_t *entropy)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_H265_ENTROPY sVideoEntropy;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(entropy, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H265, MI_RET_BAD_PARAMETER);
    memset(&sVideoEntropy, 0, sizeof(sVideoEntropy));
    _setHeader(&sVideoEntropy, sizeof(sVideoEntropy));
    sVideoEntropy.nPortIndex = 1;
    omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH265Entropy, &sVideoEntropy);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
        return MI_RET_FAIL;
    }
    entropy->cabacInitFlag = sVideoEntropy.cabac_init_flag;
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_SetH265Dblk(VENC_CHN VeChn, const VencH265Dblk_t *h265Dblk)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_CONFIG_H265_DBLOCKING sVideoDblcoking;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(h265Dblk, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H265, MI_RET_BAD_PARAMETER);
    memset(&sVideoDblcoking, 0, sizeof(sVideoDblcoking));
    _setHeader(&sVideoDblcoking, sizeof(sVideoDblcoking));
    sVideoDblcoking.nPortIndex = 1;
    omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH265Dblk, &sVideoDblcoking);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
        return MI_RET_FAIL;
    }
    sVideoDblcoking.deblocking_filter_override_flag = h265Dblk->deblockingOverrideEnable;
    sVideoDblcoking.slice_deblocking_filter_disabled_flag = h265Dblk->sliceDeblockingFilterDisabledFlag;
    sVideoDblcoking.slice_tc_offset_div2 = h265Dblk->sliceTcOffsetDiv2;
    sVideoDblcoking.slice_beta_offset_div2 = h265Dblk->sliceBetaOffsetDiv2;
    sVideoDblcoking.nPortIndex = 1;
    omx_err = OMX_SetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH265Dblk, &sVideoDblcoking);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetConfig", omx_err);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_GetH265Dblk(VENC_CHN VeChn, VencH265Dblk_t *h265Dblk)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_CONFIG_H265_DBLOCKING sVideoDblcoking;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(h265Dblk, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H265, MI_RET_BAD_PARAMETER);
    memset(&sVideoDblcoking, 0, sizeof(sVideoDblcoking));
    _setHeader(&sVideoDblcoking, sizeof(sVideoDblcoking));
    sVideoDblcoking.nPortIndex = 1;
    omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH265Dblk, &sVideoDblcoking);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
        return MI_RET_FAIL;
    }
    h265Dblk->deblockingOverrideEnable = sVideoDblcoking.deblocking_filter_override_flag;
    h265Dblk->sliceDeblockingFilterDisabledFlag = sVideoDblcoking.slice_deblocking_filter_disabled_flag;
    h265Dblk->sliceTcOffsetDiv2 = sVideoDblcoking.slice_tc_offset_div2;
    h265Dblk->sliceBetaOffsetDiv2 = sVideoDblcoking.slice_beta_offset_div2;
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_SetH265Sao(VENC_CHN VeChn, const VencH265Sao_t *sao)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_H265_SAO sVideoSao;
    OMX_STATETYPE omx_state;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(sao, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    OmxComponentGetState((OmxComponentBase_t *)&chnCtxt->component, &omx_state);
    CHECK_TYPE(omx_state == OMX_StateLoaded, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H265, MI_RET_BAD_PARAMETER);
    memset(&sVideoSao, 0, sizeof(sVideoSao));
    _setHeader(&sVideoSao, sizeof(sVideoSao));
    sVideoSao.nPortIndex = 1;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH265Sao, &sVideoSao);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetParameter", omx_err);
        return MI_RET_FAIL;
    }
    sVideoSao.b_sao_enable = sao->saoEnable;
    sVideoSao.nPortIndex = 1;
    omx_err = OMX_SetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH265Sao, &sVideoSao);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetParameter", omx_err);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_GetH265Sao(VENC_CHN VeChn, VencH265Sao_t *sao)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_H265_SAO sVideoSao;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(sao, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H265, MI_RET_BAD_PARAMETER);
    memset(&sVideoSao, 0, sizeof(sVideoSao));
    _setHeader(&sVideoSao, sizeof(sVideoSao));
    sVideoSao.nPortIndex = 1;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH265Sao, &sVideoSao);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetParameter", omx_err);
        return MI_RET_FAIL;
    }
    sao->saoEnable = sVideoSao.b_sao_enable;
    return MI_RET_SUCCESS;
}

MI_RET _MI_VENC_SetOldH265Gop(S32 VeChn, VencGop_t *gop)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_BITRATETYPE sVideoBitrate;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(gop, MI_RET_BAD_PARAMETER);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H265, MI_RET_BAD_PARAMETER);
    memset(&sVideoBitrate, 0, sizeof(sVideoBitrate));
    _setHeader(&sVideoBitrate, sizeof(sVideoBitrate));
    sVideoBitrate.nPortIndex = 1;
    omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH265Bitrate, &sVideoBitrate);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
        return MI_RET_FAIL;
    }
    sVideoBitrate.nGop = gop->nPFrames;
    sVideoBitrate.nPortIndex = 1;
    LOG_DEBUG(DBG_MODULE_VENC, " %s: nPFrames = %u\n", __func__, gop->nPFrames);
    omx_err = OMX_SetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH265Bitrate, &sVideoBitrate);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetConfig", omx_err);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET _MI_VENC_GetOldH265Gop(S32 VeChn, VencGop_t *gop)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_BITRATETYPE sVideoBitrate;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(gop, MI_RET_BAD_PARAMETER);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H265, MI_RET_BAD_PARAMETER);
    memset(&sVideoBitrate, 0, sizeof(sVideoBitrate));
    _setHeader(&sVideoBitrate, sizeof(sVideoBitrate));
    sVideoBitrate.nPortIndex = 1;
    omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH265Bitrate, &sVideoBitrate);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
        return MI_RET_FAIL;
    }
    gop->nPFrames = sVideoBitrate.nGop;
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_SetH265Gop(VENC_CHN VeChn, const VencGop_t *gop)
{
    MI_RET mi_err;
    VencRcParamEx_t rcParam;
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(gop, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    if (_MI_VENC_IsOldBitrateControl(VeChn, chnCtxt->attr.veAttr.enType))
        return _MI_VENC_SetOldH265Gop(VeChn, (VencGop_t *)gop);
    mi_err = _MI_VENC_GetRcParamEx(VeChn, &rcParam);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        return mi_err;
    }
    mi_err = _MI_VENC_SetGop2RcParam(&rcParam, gop->nPFrames);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        return mi_err;
    }
    mi_err = _MI_VENC_SetRcParamEx(VeChn, &rcParam);
    if (mi_err != MI_RET_SUCCESS)
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
    return mi_err;
}

MI_RET MI_VENC_GetH265Gop(VENC_CHN VeChn, VencGop_t *gop)
{
    MI_RET mi_err;
    VencRcParamEx_t rcParam;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    if (gop == NULL)
    {
        printf("[%s %d] err Invalid handle!\n", __func__, __LINE__);
        return MI_RET_BAD_PARAMETER;
    }
    if (g_VencContext.chnContext[VeChn].component.omx_handle == NULL)
    {
        printf("[%s %d] err Invalid handle!\n", __func__, __LINE__);
        return MI_RET_INVALID_STATE;
    }
    if (_MI_VENC_IsOldBitrateControl(VeChn, g_VencContext.chnContext[VeChn].attr.veAttr.enType))
        return _MI_VENC_GetOldH265Gop(VeChn, gop);
    mi_err = _MI_VENC_GetRcParamEx(VeChn, &rcParam);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        return mi_err;
    }
    mi_err = _MI_VENC_GetGopFromRcParam(&rcParam, &gop->nPFrames);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        return mi_err;
    }
    LOG_DEBUG(DBG_MODULE_VENC, "%s: gop->nPFrames = %u\n", __func__, gop->nPFrames);
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_SetH265Disposable(VENC_CHN VeChn, const VencDisposable_t *h265Disposable)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_H265_DISPOSABLE sVideoDisposable;
    OMX_STATETYPE omx_state;
    S32 procParam[2];

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(h265Disposable, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    OmxComponentGetState((OmxComponentBase_t *)&chnCtxt->component, &omx_state);
    CHECK_TYPE(omx_state == OMX_StateLoaded, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H265, MI_RET_BAD_PARAMETER);
    memset(&sVideoDisposable, 0, sizeof(sVideoDisposable));
    _setHeader(&sVideoDisposable, sizeof(sVideoDisposable));
    sVideoDisposable.nPortIndex = 1;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH265Disposable, &sVideoDisposable);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetParameter", omx_err);
        return MI_RET_FAIL;
    }
    sVideoDisposable.bDisposable = h265Disposable->disposable;
    sVideoDisposable.nPortIndex = 1;
    omx_err = OMX_SetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH265Disposable, &sVideoDisposable);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetParameter", omx_err);
        return MI_RET_FAIL;
    }
    procParam[0] = VeChn;
    procParam[1] = sVideoDisposable.bDisposable;
    MI_Procfs_SendCmd(CMD_VENC_SET_DISPOSE, (S8 *)procParam, sizeof(procParam));
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_GetH265Disposable(VENC_CHN VeChn, VencDisposable_t *h265Disposable)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_H265_DISPOSABLE sVideoDisposable;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(h265Disposable, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H265, MI_RET_BAD_PARAMETER);
    memset(&sVideoDisposable, 0, sizeof(sVideoDisposable));
    _setHeader(&sVideoDisposable, sizeof(sVideoDisposable));
    sVideoDisposable.nPortIndex = 1;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoH265Disposable, &sVideoDisposable);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetParameter", omx_err);
        return MI_RET_FAIL;
    }
    h265Disposable->disposable = sVideoDisposable.bDisposable;
    return MI_RET_SUCCESS;
}

MI_RET _MI_VENC_SetCbr(S32 VeChn, const VencParamCbr_t *cbrParam)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_CONFIG_VIDEO_Advanced_RC pVideoRc;
    S32 procParam[16];

    if (chnCtxt->attr.veAttr.enType > VIDEO_PLAYLOAD_H265)
    {
        LOG_ERROR(DBG_MODULE_VENC, "VeChn = %d ,enType = %d ,not support bitrate control %s\n", VeChn, chnCtxt->attr.veAttr.enType, __func__);
        return MI_RET_BAD_PARAMETER;
    }
    memset(&pVideoRc, 0, sizeof(pVideoRc));
    _setHeader(&pVideoRc, sizeof(pVideoRc));
    pVideoRc.nPortIndex = 1;
    LOG_DEBUG(DBG_MODULE_VENC, "%s: VeChn = %d, 1 size = %ld\n", __func__, VeChn, pVideoRc.nSize);
    omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoAdvancedRC, &pVideoRc);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
        return MI_RET_FAIL;
    }
    memset(&pVideoRc, 0, sizeof(pVideoRc));
    _setHeader(&pVideoRc, sizeof(pVideoRc));
    pVideoRc.nPortIndex = 1;
    pVideoRc.eControlMethod = OMX_Video_ControlRateConstant;
    if (chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264)
    {
        pVideoRc.type.stH264Cbr.nGop = cbrParam->gop;
        pVideoRc.type.stH264Cbr.nBitrate = cbrParam->bitrate;
        pVideoRc.type.stH264Cbr.nFluctuateLevel = cbrParam->fluctuateLevel;
        pVideoRc.type.stH264Cbr.nMaxIQp = cbrParam->maxIQp;
        pVideoRc.type.stH264Cbr.nMinIQp = cbrParam->minIQp;
        pVideoRc.type.stH264Cbr.nIPQPDelta = cbrParam->IPQPDelta;
        pVideoRc.type.stH264Cbr.nStatTime = cbrParam->statTime;
        LOG_INFO(DBG_MODULE_VENC, "%s: VeChn = %d, gop = %lu, bitrate = %lu, maxIQp = %lu ,minIQp = %lu ,IPQPDelta = %ld\n", __func__, VeChn, pVideoRc.type.stH264Cbr.nGop, pVideoRc.type.stH264Cbr.nBitrate, pVideoRc.type.stH264Cbr.nMaxIQp, pVideoRc.type.stH264Cbr.nMinIQp, pVideoRc.type.stH264Cbr.nIPQPDelta);
    }
    else
    {
        pVideoRc.type.stH265Cbr.nGop = cbrParam->gop;
        pVideoRc.type.stH265Cbr.nBitrate = cbrParam->bitrate;
        pVideoRc.type.stH265Cbr.nFluctuateLevel = cbrParam->fluctuateLevel;
        pVideoRc.type.stH265Cbr.nMaxIQp = cbrParam->maxIQp;
        pVideoRc.type.stH265Cbr.nMinIQp = cbrParam->minIQp;
        pVideoRc.type.stH265Cbr.nIPQPDelta = cbrParam->IPQPDelta;
        pVideoRc.type.stH265Cbr.nStatTime = cbrParam->statTime;
        LOG_INFO(DBG_MODULE_VENC, "%s: VeChn = %d, gop = %lu, bitrate = %lu, maxIQp = %lu ,minIQp = %lu ,IPQPDelta = %ld\n", __func__, VeChn, pVideoRc.type.stH265Cbr.nGop, pVideoRc.type.stH265Cbr.nBitrate, pVideoRc.type.stH265Cbr.nMaxIQp, pVideoRc.type.stH265Cbr.nMinIQp, pVideoRc.type.stH265Cbr.nIPQPDelta);
    }
    LOG_DEBUG(DBG_MODULE_VENC, "%s: VeChn = %d, 2 size = %ld\n", __func__, VeChn, pVideoRc.nSize);
    omx_err = OMX_SetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoAdvancedRC, &pVideoRc);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetConfig", omx_err);
        return MI_RET_FAIL;
    }
    memset(procParam, 0, sizeof(procParam));
    procParam[0] = VeChn;
    procParam[1] = Video_ControlRateConstant;
    procParam[2] = cbrParam->bitrate;
    procParam[3] = cbrParam->maxIQp;
    procParam[4] = cbrParam->minIQp;
    procParam[5] = cbrParam->IPQPDelta;
    procParam[15] = cbrParam->gop;
    MI_Procfs_SendCmd(CMD_VENC_SET_RC, (S8 *)procParam, sizeof(procParam));
    return MI_RET_SUCCESS;
}

MI_RET _MI_VENC_SetVbr(S32 VeChn, const VencParamVbr_t *vbrParam)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_CONFIG_VIDEO_Advanced_RC pVideoRc;
    S32 procParam[16];

    if (chnCtxt->attr.veAttr.enType > VIDEO_PLAYLOAD_H265)
    {
        LOG_ERROR(DBG_MODULE_VENC, "VeChn = %d ,enType = %d ,not support bitrate control %s\n", VeChn, chnCtxt->attr.veAttr.enType, __func__);
        return MI_RET_BAD_PARAMETER;
    }
    memset(&pVideoRc, 0, sizeof(pVideoRc));
    _setHeader(&pVideoRc, sizeof(pVideoRc));
    pVideoRc.nPortIndex = 1;
    omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoAdvancedRC, &pVideoRc);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
        return MI_RET_FAIL;
    }
    memset(&pVideoRc, 0, sizeof(pVideoRc));
    _setHeader(&pVideoRc, sizeof(pVideoRc));
    pVideoRc.nPortIndex = 1;
    pVideoRc.eControlMethod = OMX_Video_ControlRateVariable;
    if (chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264)
    {
        pVideoRc.type.stH264Vbr.nGop = vbrParam->gop;
        pVideoRc.type.stH264Vbr.nMaxBitrate = vbrParam->maxBitrate;
        pVideoRc.type.stH264Vbr.nMaxIQp = vbrParam->maxIQp;
        pVideoRc.type.stH264Vbr.nMinIQp = vbrParam->minIQp;
        pVideoRc.type.stH264Vbr.nMaxPQp = vbrParam->maxPQp;
        pVideoRc.type.stH264Vbr.nMinPQp = vbrParam->minPQp;
        pVideoRc.type.stH264Vbr.nIPQPDelta = vbrParam->IPQPDelta;
        pVideoRc.type.stH264Vbr.nChangePos = vbrParam->changePos;
        pVideoRc.type.stH264Vbr.nStatTime = vbrParam->statTime;
        LOG_INFO(DBG_MODULE_VENC, "%s: VeChn = %d, gop = %lu, maxIQp = %lu, minIQp = %lu, maxPQp = %lu, minPQp = %lu , nIPQPDelta = %ld , changePos = %ld\n", __func__, VeChn, pVideoRc.type.stH264Vbr.nGop, pVideoRc.type.stH264Vbr.nMaxIQp, pVideoRc.type.stH264Vbr.nMinIQp, pVideoRc.type.stH264Vbr.nMaxPQp, pVideoRc.type.stH264Vbr.nMinPQp, pVideoRc.type.stH264Vbr.nIPQPDelta, pVideoRc.type.stH264Vbr.nChangePos);
    }
    else
    {
        pVideoRc.type.stH265Vbr.nGop = vbrParam->gop;
        pVideoRc.type.stH265Vbr.nMaxBitrate = vbrParam->maxBitrate;
        pVideoRc.type.stH265Vbr.nMaxIQp = vbrParam->maxIQp;
        pVideoRc.type.stH265Vbr.nMinIQp = vbrParam->minIQp;
        pVideoRc.type.stH265Vbr.nMaxPQp = vbrParam->maxPQp;
        pVideoRc.type.stH265Vbr.nMinPQp = vbrParam->minPQp;
        pVideoRc.type.stH265Vbr.nIPQPDelta = vbrParam->IPQPDelta;
        pVideoRc.type.stH265Vbr.nChangePos = vbrParam->changePos;
        pVideoRc.type.stH265Vbr.nStatTime = vbrParam->statTime;
        LOG_INFO(DBG_MODULE_VENC, "%s: VeChn = %d, gop = %lu, maxIQp = %lu, minIQp = %lu, maxPQp = %lu, minPQp = %lu, IPQPDelta = %ld , changePos = %ld\n", __func__, VeChn, pVideoRc.type.stH265Vbr.nGop, pVideoRc.type.stH265Vbr.nMaxIQp, pVideoRc.type.stH265Vbr.nMinIQp, pVideoRc.type.stH265Vbr.nMaxPQp, pVideoRc.type.stH265Vbr.nMinPQp, pVideoRc.type.stH265Vbr.nIPQPDelta, pVideoRc.type.stH265Vbr.nChangePos);
    }
    omx_err = OMX_SetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoAdvancedRC, &pVideoRc);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetConfig", omx_err);
        return MI_RET_FAIL;
    }
    memset(procParam, 0, sizeof(procParam));
    procParam[0] = VeChn;
    procParam[1] = Video_ControlRateVariable;
    procParam[6] = vbrParam->maxBitrate;
    procParam[7] = vbrParam->maxIQp;
    procParam[8] = vbrParam->minIQp;
    procParam[9] = vbrParam->maxPQp;
    procParam[10] = vbrParam->minPQp;
    procParam[11] = vbrParam->IPQPDelta;
    procParam[12] = vbrParam->changePos;
    procParam[15] = vbrParam->gop;
    MI_Procfs_SendCmd(CMD_VENC_SET_RC, (S8 *)procParam, sizeof(procParam));
    return MI_RET_SUCCESS;
}

MI_RET _MI_VENC_SetFixQp(S32 VeChn, const VencParamFixQp *fixQpParam)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_CONFIG_VIDEO_Advanced_RC pVideoRc;
    S32 procParam[16];

    if (chnCtxt->attr.veAttr.enType > VIDEO_PLAYLOAD_H265)
    {
        LOG_ERROR(DBG_MODULE_VENC, "VeChn = %d ,enType = %d ,not support bitrate control %s\n", VeChn, chnCtxt->attr.veAttr.enType, __func__);
        return MI_RET_BAD_PARAMETER;
    }
    memset(&pVideoRc, 0, sizeof(pVideoRc));
    _setHeader(&pVideoRc, sizeof(pVideoRc));
    pVideoRc.nPortIndex = 1;
    omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoAdvancedRC, &pVideoRc);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
        return MI_RET_FAIL;
    }
    memset(&pVideoRc, 0, sizeof(pVideoRc));
    _setHeader(&pVideoRc, sizeof(pVideoRc));
    pVideoRc.nPortIndex = 1;
    pVideoRc.eControlMethod = OMX_Video_ControlRateConstantQP;
    if (chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264)
    {
        pVideoRc.type.stH264FixQp.nGop = fixQpParam->gop;
        pVideoRc.type.stH264FixQp.nIQp = fixQpParam->IQp;
        pVideoRc.type.stH264FixQp.nPQp = fixQpParam->PQp;
        LOG_INFO(DBG_MODULE_VENC, "%s: VeChn = %d, gop = %lu, IQp = %lu, PQp = %lu\n", __func__, VeChn, pVideoRc.type.stH264FixQp.nGop, pVideoRc.type.stH264FixQp.nIQp, pVideoRc.type.stH264FixQp.nPQp);
    }
    else
    {
        pVideoRc.type.stH265FixQp.nGop = fixQpParam->gop;
        pVideoRc.type.stH265FixQp.nIQp = fixQpParam->IQp;
        pVideoRc.type.stH265FixQp.nPQp = fixQpParam->PQp;
        LOG_INFO(DBG_MODULE_VENC, "%s: VeChn = %d, gop = %lu, IQp = %lu, PQp = %lu\n", __func__, VeChn, pVideoRc.type.stH265FixQp.nGop, pVideoRc.type.stH265FixQp.nIQp, pVideoRc.type.stH265FixQp.nPQp);
    }
    omx_err = OMX_SetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoAdvancedRC, &pVideoRc);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetConfig", omx_err);
        return MI_RET_FAIL;
    }
    memset(procParam, 0, sizeof(procParam));
    procParam[0] = VeChn;
    procParam[1] = Video_ControlRateConstantQP;
    procParam[13] = fixQpParam->IQp;
    procParam[14] = fixQpParam->PQp;
    procParam[15] = fixQpParam->gop;
    MI_Procfs_SendCmd(CMD_VENC_SET_RC, (S8 *)procParam, sizeof(procParam));
    return MI_RET_SUCCESS;
}

MI_RET _MI_VENC_SetRcParamEx(S32 VeChn, const VencRcParamEx_t *rcParam)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    MI_RET mi_err = MI_RET_SUCCESS;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(rcParam, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    if (chnCtxt->attr.veAttr.enType > VIDEO_PLAYLOAD_H265)
    {
        LOG_ERROR(DBG_MODULE_VENC, "VeChn = %d ,enType = %d ,not support bitrate control %s\n", VeChn, chnCtxt->attr.veAttr.enType, __func__);
        return MI_RET_FAIL;
    }
    if (rcParam->controlRate == Video_ControlRateConstant)
        mi_err = _MI_VENC_SetCbr(VeChn, &rcParam->type.h264Cbr);
    else if (rcParam->controlRate == Video_ControlRateVariable)
        mi_err = _MI_VENC_SetVbr(VeChn, &rcParam->type.h264Vbr);
    else if (rcParam->controlRate == Video_ControlRateConstantQP)
        mi_err = _MI_VENC_SetFixQp(VeChn, &rcParam->type.h264FixQp);
    if (mi_err != MI_RET_SUCCESS)
        return mi_err;
    memcpy(&chnCtxt->attr.rcAttr, rcParam, sizeof(VencRcParamEx_t));
    return mi_err;
}

MI_RET MI_VENC_SetRcParamEx(VENC_CHN VeChn, const VencRcParamEx_t *rcParam)
{
    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(rcParam, MI_RET_BAD_PARAMETER);
    if (rcParam->rcVersion != 0)
    {
        LOG_ERROR(DBG_MODULE_VENC, "%s api is change,please memset VencRcParamEx_t\n", __func__);
        return MI_RET_VERSION_MISMATCH;
    }
    return _MI_VENC_SetRcParamEx(VeChn, rcParam);
}

static inline VideoControlRateType _MI_VENC_ConvertToMiControlType(OMX_VIDEO_CONTROLRATETYPE eControlRate)
{
    switch (eControlRate)
    {
    case OMX_Video_ControlRateVariable:
        return Video_ControlRateVariable;
    case OMX_Video_ControlRateConstant:
        return Video_ControlRateConstant;
    case OMX_Video_ControlRateConstantQP:
        return Video_ControlRateConstantQP;
    default:
        return Video_ControlRateDisable;
    }
}

MI_RET _MI_VENC_GetRcParamEx(S32 VeChn, VencRcParamEx_t *rcParam)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_CONFIG_VIDEO_Advanced_RC pVideoRc;

    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    if (chnCtxt->attr.veAttr.enType > VIDEO_PLAYLOAD_H265)
    {
        LOG_ERROR(DBG_MODULE_VENC, "VeChn = %d ,enType = %d ,not support bitrate control %s\n", VeChn, chnCtxt->attr.veAttr.enType, __func__);
        return MI_RET_BAD_PARAMETER;
    }
    memset(&pVideoRc, 0, sizeof(pVideoRc));
    _setHeader(&pVideoRc, sizeof(pVideoRc));
    pVideoRc.nPortIndex = 1;
    omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoAdvancedRC, &pVideoRc);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
        return MI_RET_FAIL;
    }
    rcParam->controlRate = _MI_VENC_ConvertToMiControlType(pVideoRc.eControlMethod);
    switch (rcParam->controlRate)
    {
    case Video_ControlRateVariable:
        rcParam->type.h264Vbr.gop = pVideoRc.type.stH264Vbr.nGop;
        rcParam->type.h264Vbr.statTime = pVideoRc.type.stH264Vbr.nStatTime;
        rcParam->type.h264Vbr.maxBitrate = pVideoRc.type.stH264Vbr.nMaxBitrate;
        rcParam->type.h264Vbr.maxIQp = pVideoRc.type.stH264Vbr.nMaxIQp;
        rcParam->type.h264Vbr.minIQp = pVideoRc.type.stH264Vbr.nMinIQp;
        rcParam->type.h264Vbr.maxPQp = pVideoRc.type.stH264Vbr.nMaxPQp;
        rcParam->type.h264Vbr.minPQp = pVideoRc.type.stH264Vbr.nMinPQp;
        rcParam->type.h264Vbr.IPQPDelta = pVideoRc.type.stH264Vbr.nIPQPDelta;
        rcParam->type.h264Vbr.changePos = pVideoRc.type.stH264Vbr.nChangePos;
        break;
    case Video_ControlRateConstant:
        rcParam->type.h264Cbr.gop = pVideoRc.type.stH264Cbr.nGop;
        rcParam->type.h264Cbr.statTime = pVideoRc.type.stH264Cbr.nStatTime;
        rcParam->type.h264Cbr.bitrate = pVideoRc.type.stH264Cbr.nBitrate;
        rcParam->type.h264Cbr.fluctuateLevel = pVideoRc.type.stH264Cbr.nFluctuateLevel;
        rcParam->type.h264Cbr.maxIQp = pVideoRc.type.stH264Cbr.nMaxIQp;
        rcParam->type.h264Cbr.minIQp = pVideoRc.type.stH264Cbr.nMinIQp;
        rcParam->type.h264Cbr.IPQPDelta = pVideoRc.type.stH264Cbr.nIPQPDelta;
        break;
    case Video_ControlRateConstantQP:
        rcParam->type.h264FixQp.gop = pVideoRc.type.stH264FixQp.nGop;
        rcParam->type.h264FixQp.IQp = pVideoRc.type.stH264FixQp.nIQp;
        rcParam->type.h264FixQp.PQp = pVideoRc.type.stH264FixQp.nPQp;
        break;
    default:
        break;
    }
    rcParam->rcVersion = 0;
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_GetRcParamEx(VENC_CHN VeChn, VencRcParamEx_t *rcParam)
{
    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(rcParam, MI_RET_BAD_PARAMETER);
    return _MI_VENC_GetRcParamEx(VeChn, rcParam);
}

MI_RET _MI_VENC_GetH264BitrateControl(S32 VeChn, VencH264BitrateControl_t *h264RC)
{
    OMX_ERRORTYPE omx_err;
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_VIDEO_PARAM_BITRATETYPE sVideoBitrate;

    LOG_DEBUG(DBG_MODULE_VENC, "%s:chn:%d\n", __func__, VeChn);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    memset(&sVideoBitrate, 0, sizeof(sVideoBitrate));
    _setHeader(&sVideoBitrate, sizeof(sVideoBitrate));
    sVideoBitrate.nPortIndex = 1;
    omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH264Bitrate, &sVideoBitrate);
    if (omx_err == OMX_ErrorUnsupportedSetting)
        return MI_RET_NOT_SUPPORT;
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
        return MI_RET_FAIL;
    }
    h264RC->controlRate = _MI_VENC_ConvertToMiControlType(sVideoBitrate.eControlRate);
    h264RC->targetBitrate = sVideoBitrate.nTargetBitrate;
    h264RC->refQp = sVideoBitrate.nRefQp;
    return MI_RET_SUCCESS;
}

MI_RET _MI_VENC_GetH265BitrateControl(S32 VeChn, VencH265BitrateControl_t *h265RC)
{
    OMX_ERRORTYPE omx_err;
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_VIDEO_PARAM_BITRATETYPE sVideoBitrate;

    memset(&sVideoBitrate, 0, sizeof(sVideoBitrate));
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    LOG_DEBUG(DBG_MODULE_VENC, "%s:chn:%d\n", __func__, VeChn);
    memset(&sVideoBitrate, 0, sizeof(sVideoBitrate));
    _setHeader(&sVideoBitrate, sizeof(sVideoBitrate));
    sVideoBitrate.nPortIndex = 1;
    omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH265Bitrate, &sVideoBitrate);
    if (omx_err == OMX_ErrorUnsupportedSetting)
        return MI_RET_NOT_SUPPORT;
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
        return MI_RET_FAIL;
    }
    h265RC->controlRate = _MI_VENC_ConvertToMiControlType(sVideoBitrate.eControlRate);
    h265RC->targetBitrate = sVideoBitrate.nTargetBitrate;
    h265RC->refQp = sVideoBitrate.nRefQp;
    return MI_RET_SUCCESS;
}

MI_RET _MI_VENC_OldGetRcParam(S32 VeChn, VencRcParam_t *rcParam)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    VencH264BitrateControl_t h264RC;
    VencH265BitrateControl_t h265RC;
    MI_RET mi_err;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(rcParam, MI_RET_BAD_PARAMETER);
    if (chnCtxt->attr.veAttr.enType > VIDEO_PLAYLOAD_H265)
    {
        LOG_ERROR(DBG_MODULE_VENC, "VeChn = %d ,enType = %d ,not support bitrate control %s\n", VeChn, chnCtxt->attr.veAttr.enType, __func__);
        return MI_RET_FAIL;
    }
    if (chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264)
    {
        mi_err = _MI_VENC_GetH264BitrateControl(VeChn, &h264RC);
        if (mi_err != MI_RET_SUCCESS)
            LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        rcParam->attrH264RC.controlRate = h264RC.controlRate;
        rcParam->attrH264RC.targetBitrate = h264RC.targetBitrate;
        rcParam->attrH264RC.refQp = h264RC.refQp;
    }
    else
    {
        mi_err = _MI_VENC_GetH265BitrateControl(VeChn, &h265RC);
        if (mi_err != MI_RET_SUCCESS)
            LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        rcParam->attrH265RC.controlRate = h265RC.controlRate;
        rcParam->attrH265RC.targetBitrate = h265RC.targetBitrate;
        rcParam->attrH265RC.refQp = h265RC.refQp;
    }
    return mi_err;
}

MI_RET MI_VENC_SetMaxStreamCnt(VENC_CHN VeChn, U32 u32MaxStrmCnt)
{
    OMX_ERRORTYPE omx_err;
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_PARAM_PORTDEFINITIONTYPE vparamPort;
    OMX_STATETYPE omx_state;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_PARAM_BIG(u32MaxStrmCnt, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    OmxComponentGetState((OmxComponentBase_t *)&chnCtxt->component, &omx_state);
    CHECK_TYPE(omx_state == OMX_StateLoaded, MI_RET_INVALID_STATE);
    memset(&vparamPort, 0, sizeof(vparamPort));
    _setHeader(&vparamPort, sizeof(vparamPort));
    vparamPort.nPortIndex = 1;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamPortDefinition, &vparamPort);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetParameter", omx_err);
        return MI_RET_FAIL;
    }
    vparamPort.nBufferCountActual = u32MaxStrmCnt;
    vparamPort.nPortIndex = 1;
    omx_err = OMX_SetParameter(chnCtxt->component.omx_handle, OMX_IndexParamPortDefinition, &vparamPort);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetParameter", omx_err);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_GetMaxStreamCnt(VENC_CHN VeChn, U32 *pu32MaxStrmCnt)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_PARAM_PORTDEFINITIONTYPE vparamPort;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(pu32MaxStrmCnt, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    memset(&vparamPort, 0, sizeof(vparamPort));
    _setHeader(&vparamPort, sizeof(vparamPort));
    vparamPort.nPortIndex = 1;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamPortDefinition, &vparamPort);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetParameter", omx_err);
        return MI_RET_FAIL;
    }
    *pu32MaxStrmCnt = vparamPort.nBufferCountActual;
    return MI_RET_SUCCESS;
}

MI_RET _MI_VENC_SetJpegParam(VENC_ChannelContext_t *chnCtxt, const VencParamJpeg_t *jpegParam)
{
    OMX_ERRORTYPE omx_err;
    OMX_IMAGE_PARAM_QFACTORTYPE sQTableFactor;
    OMX_IMAGE_PARAM_QUANTIZATIONTABLETYPE sQTableParam;
    OMX_STATETYPE omx_state;

    CHECK_PARAM(jpegParam->qfactor, 1, 101, MI_RET_BAD_PARAMETER);
    OmxComponentGetState((OmxComponentBase_t *)&chnCtxt->component, &omx_state);
    CHECK_TYPE(omx_state == OMX_StateLoaded, MI_RET_INVALID_STATE);
    memset(&sQTableFactor, 0, sizeof(sQTableFactor));
    _setHeader(&sQTableFactor, sizeof(sQTableFactor));
    sQTableFactor.nPortIndex = 1;
    sQTableFactor.nQFactor = _MI_VI_JpegQuality2Scaling(jpegParam->qfactor);
    omx_err = OMX_SetParameter(chnCtxt->component.omx_handle, OMX_IndexParamQFactor, &sQTableFactor);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetParameter", omx_err);
        return MI_RET_FAIL;
    }
    memset(&sQTableParam, 0, sizeof(sQTableParam));
    _setHeader(&sQTableParam, sizeof(sQTableParam));
    sQTableParam.nPortIndex = 1;
    sQTableParam.eQuantizationTable = OMX_IMAGE_QuantizationTableLuma;
    memcpy(sQTableParam.nQuantizationMatrix, jpegParam->YQt, sizeof(jpegParam->YQt));
    omx_err = OMX_SetParameter(chnCtxt->component.omx_handle, OMX_IndexParamQuantizationTable, &sQTableParam);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetParameter", omx_err);
        return MI_RET_FAIL;
    }
    memset(&sQTableParam, 0, sizeof(sQTableParam));
    _setHeader(&sQTableParam, sizeof(sQTableParam));
    sQTableParam.nPortIndex = 1;
    sQTableParam.eQuantizationTable = OMX_IMAGE_QuantizationTableChroma;
    memcpy(sQTableParam.nQuantizationMatrix, jpegParam->CQt, sizeof(jpegParam->CQt));
    omx_err = OMX_SetParameter(chnCtxt->component.omx_handle, OMX_IndexParamQuantizationTable, &sQTableParam);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetParameter", omx_err);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_SetJpegParam(VENC_CHN VeChn, const VencParamJpeg_t *jpegParam)
{
    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    if (jpegParam == NULL)
    {
        printf("[%s %d] err Invalid handle!\n", __func__, __LINE__);
        return MI_RET_BAD_PARAMETER;
    }
    if (g_VencContext.chnContext[VeChn].component.omx_handle == NULL)
    {
        printf("[%s %d] err Invalid handle!\n", __func__, __LINE__);
        return MI_RET_INVALID_STATE;
    }
    if (g_VencContext.chnContext[VeChn].attr.veAttr.enType == VIDEO_PLAYLOAD_JPEG)
        return _MI_VENC_SetJpegParam(g_VencContext.chnContext + VeChn, jpegParam);
    printf("[%s %d] err Invalid param!\n", __func__, __LINE__);
    return MI_RET_BAD_PARAMETER;
}

MI_RET _MI_VENC_GetJpegParam(VENC_ChannelContext_t *chnCtxt, VencParamJpeg_t *jpegParam)
{
    OMX_ERRORTYPE omx_err;
    OMX_IMAGE_PARAM_QFACTORTYPE sQTableFactor;
    OMX_IMAGE_PARAM_QUANTIZATIONTABLETYPE sQTableParam;

    memset(&sQTableFactor, 0, sizeof(sQTableFactor));
    _setHeader(&sQTableFactor, sizeof(sQTableFactor));
    sQTableFactor.nPortIndex = 1;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamQFactor, &sQTableFactor);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetParameter", omx_err);
        return MI_RET_FAIL;
    }
    jpegParam->qfactor = _MI_VI_JpegScaling2Quality(sQTableFactor.nQFactor);

    memset(&sQTableParam, 0, sizeof(sQTableParam));
    _setHeader(&sQTableParam, sizeof(sQTableParam));
    sQTableParam.nPortIndex = 1;
    sQTableParam.eQuantizationTable = OMX_IMAGE_QuantizationTableLuma;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamQuantizationTable, &sQTableParam);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetParameter", omx_err);
        return MI_RET_FAIL;
    }
    memcpy(jpegParam->YQt, sQTableParam.nQuantizationMatrix, sizeof(jpegParam->YQt));

    memset(&sQTableParam, 0, sizeof(sQTableParam));
    _setHeader(&sQTableParam, sizeof(sQTableParam));
    sQTableParam.nPortIndex = 1;
    sQTableParam.eQuantizationTable = OMX_IMAGE_QuantizationTableChroma;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamQuantizationTable, &sQTableParam);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetParameter", omx_err);
        return MI_RET_FAIL;
    }
    memcpy(jpegParam->CQt, sQTableParam.nQuantizationMatrix, sizeof(jpegParam->CQt));
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_GetJpegParam(VENC_CHN VeChn, VencParamJpeg_t *jpegParam)
{
    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    if (jpegParam == NULL)
    {
        printf("[%s %d] err Invalid handle!\n", __func__, __LINE__);
        return MI_RET_BAD_PARAMETER;
    }
    if (g_VencContext.chnContext[VeChn].component.omx_handle == NULL)
    {
        printf("[%s %d] err Invalid handle!\n", __func__, __LINE__);
        return MI_RET_INVALID_STATE;
    }
    if (g_VencContext.chnContext[VeChn].attr.veAttr.enType == VIDEO_PLAYLOAD_JPEG)
        return _MI_VENC_GetJpegParam(g_VencContext.chnContext + VeChn, jpegParam);
    printf("[%s %d] err Invalid param!\n", __func__, __LINE__);
    return MI_RET_BAD_PARAMETER;
}

MI_RET _MI_VENC_SetMjpegParam(VENC_ChannelContext_t *chnCtxt, const VencParamJpeg_t *jpegParam)
{
    OMX_ERRORTYPE omx_err;
    S32 procParam[3];
    OMX_VIDEO_PARAM_QUANTIZATIONTYPE sVideoQTableFactor;
    OMX_STATETYPE omx_state;

    CHECK_PARAM(jpegParam->qfactor, 1, 101, MI_RET_BAD_PARAMETER);
    OmxComponentGetState((OmxComponentBase_t *)&chnCtxt->component, &omx_state);
    CHECK_TYPE(omx_state == OMX_StateLoaded, MI_RET_INVALID_STATE);
    memset(&sVideoQTableFactor, 0, sizeof(sVideoQTableFactor));
    _setHeader(&sVideoQTableFactor, sizeof(sVideoQTableFactor));
    sVideoQTableFactor.nPortIndex = 1;
    sVideoQTableFactor.nQpI = _MI_VI_JpegQuality2Scaling(jpegParam->qfactor);
    omx_err = OMX_SetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoQuantization, &sVideoQTableFactor);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetParameter", omx_err);
        return MI_RET_FAIL;
    }
    procParam[0] = chnCtxt->chn;
    procParam[1] = sVideoQTableFactor.nQpI;
    MI_Procfs_SendCmd(CMD_VENC_SET_QFACTOR, (S8 *)procParam, 8);
    return MI_RET_SUCCESS;
}

MI_RET _MI_VENC_GetMjegParam(VENC_ChannelContext_t *chnCtxt, VencParamJpeg_t *jpegParam)
{
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_QUANTIZATIONTYPE sVideoQTableFactor;

    memset(&sVideoQTableFactor, 0, sizeof(sVideoQTableFactor));
    _setHeader(&sVideoQTableFactor, sizeof(sVideoQTableFactor));
    sVideoQTableFactor.nPortIndex = 1;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoQuantization, &sVideoQTableFactor);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetParameter", omx_err);
        return MI_RET_FAIL;
    }
    jpegParam->qfactor = _MI_VI_JpegScaling2Quality(sVideoQTableFactor.nQpI);
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_SetMjpegParam(VENC_CHN VeChn, const VencParamJpeg_t *jpegParam)
{
    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    if (jpegParam == NULL)
    {
        printf("[%s %d] err Invalid handle!\n", __func__, __LINE__);
        return MI_RET_BAD_PARAMETER;
    }
    if (g_VencContext.chnContext[VeChn].component.omx_handle == NULL)
    {
        printf("[%s %d] err Invalid handle!\n", __func__, __LINE__);
        return MI_RET_INVALID_STATE;
    }
    if (g_VencContext.chnContext[VeChn].attr.veAttr.enType == VIDEO_PLAYLOAD_MJPEG)
        return _MI_VENC_SetMjpegParam(g_VencContext.chnContext + VeChn, jpegParam);
    printf("[%s %d] err Invalid param!\n", __func__, __LINE__);
    return MI_RET_BAD_PARAMETER;
}

MI_RET MI_VENC_GetMjpegParam(VENC_CHN VeChn, VencParamJpeg_t *jpegParam)
{
    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    if (jpegParam == NULL)
    {
        printf("[%s %d] err Invalid handle!\n", __func__, __LINE__);
        return MI_RET_BAD_PARAMETER;
    }
    if (g_VencContext.chnContext[VeChn].component.omx_handle == NULL)
    {
        printf("[%s %d] err Invalid handle!\n", __func__, __LINE__);
        return MI_RET_INVALID_STATE;
    }
    if (g_VencContext.chnContext[VeChn].attr.veAttr.enType == VIDEO_PLAYLOAD_MJPEG)
        return _MI_VENC_GetMjegParam(g_VencContext.chnContext + VeChn, jpegParam);
    printf("[%s %d] err Invalid param!\n", __func__, __LINE__);
    return MI_RET_BAD_PARAMETER;
}

MI_RET MI_VENC_SetMjpegBypassStatus(VENC_CHN VeChn, MI_JPE_BYPASS_MODE eBypassStatus)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_CONFIG_JPEGBYPASSSTAUTSTYPE stJPEGMode;
    OMX_ERRORTYPE omx_err;
    OMX_STATETYPE omx_state;
    OmxComponentBase_t *pComponent;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_MJPEG, MI_RET_BAD_PARAMETER);
    pComponent = (OmxComponentBase_t *)&chnCtxt->component;
    omx_err = OmxComponentGetState(pComponent, &omx_state);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxComponentGetState", omx_err);
        return MI_RET_FAIL;
    }
    if (omx_state == OMX_StateLoaded)
    {
        chnCtxt->attr.veAttr.attrMjpeg.bSnap = TRUE;
        omx_err = OmxPortSetBufferCount(pComponent, 0, 1);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxComponentGetState", omx_err);
        omx_err = OmxPortSetBufferCount(pComponent, 1, 1);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OmxComponentGetState", omx_err);
    }
    memset(&stJPEGMode, 0, sizeof(stJPEGMode));
    _setHeader(&stJPEGMode, sizeof(stJPEGMode));
    stJPEGMode.eBypassStatus = eBypassStatus;
    omx_err = OMX_SetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigJpegBypassStatus, &stJPEGMode);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetConfig", omx_err);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_SetColor2Grey(VENC_CHN VeChn, const VencColor2Grey_t *color2Grey)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_CONFIG_H264_COLOR2GREY sH264Color2Grey;
    OMX_CONFIG_H265_COLOR2GREY sH265Color2Grey;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(color2Grey, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    if (chnCtxt->attr.veAttr.enType > VIDEO_PLAYLOAD_H265)
    {
        LOG_ERROR(DBG_MODULE_VENC, "VeChn = %d ,enType = %d ,unSupport %s\n", VeChn, chnCtxt->attr.veAttr.enType, __func__);
        return MI_RET_FAIL;
    }
    if (chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264)
    {
        memset(&sH264Color2Grey, 0, sizeof(sH264Color2Grey));
        _setHeader(&sH264Color2Grey, sizeof(sH264Color2Grey));
        sH264Color2Grey.nPortIndex = 1;
        omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH264Color2Grey, &sH264Color2Grey);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
            return MI_RET_FAIL;
        }
        sH264Color2Grey.bColor2Grey = color2Grey->color2Grey;
        sH264Color2Grey.nPortIndex = 1;
        omx_err = OMX_SetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH264Color2Grey, &sH264Color2Grey);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetConfig", omx_err);
            return MI_RET_FAIL;
        }
    }
    else
    {
        memset(&sH265Color2Grey, 0, sizeof(sH265Color2Grey));
        _setHeader(&sH265Color2Grey, sizeof(sH265Color2Grey));
        sH265Color2Grey.nPortIndex = 1;
        omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH265Color2Grey, &sH265Color2Grey);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
            return MI_RET_FAIL;
        }
        sH265Color2Grey.bColor2Grey = color2Grey->color2Grey;
        sH265Color2Grey.nPortIndex = 1;
        omx_err = OMX_SetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH265Color2Grey, &sH265Color2Grey);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetConfig", omx_err);
            return MI_RET_FAIL;
        }
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_GetColor2Grey(VENC_CHN VeChn, VencColor2Grey_t *color2Grey)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_CONFIG_H264_COLOR2GREY sH264Color2Grey;
    OMX_CONFIG_H265_COLOR2GREY sH265Color2Grey;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(color2Grey, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    if (chnCtxt->attr.veAttr.enType > VIDEO_PLAYLOAD_H265)
    {
        LOG_ERROR(DBG_MODULE_VENC, "VeChn = %d ,enType = %d ,unSupport %s\n", VeChn, chnCtxt->attr.veAttr.enType, __func__);
        return MI_RET_FAIL;
    }
    if (chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_H264)
    {
        memset(&sH264Color2Grey, 0, sizeof(sH264Color2Grey));
        _setHeader(&sH264Color2Grey, sizeof(sH264Color2Grey));
        sH264Color2Grey.nPortIndex = 1;
        omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH264Color2Grey, &sH264Color2Grey);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
            return MI_RET_FAIL;
        }
        color2Grey->color2Grey = sH264Color2Grey.bColor2Grey;
    }
    else
    {
        memset(&sH265Color2Grey, 0, sizeof(sH265Color2Grey));
        _setHeader(&sH265Color2Grey, sizeof(sH265Color2Grey));
        sH265Color2Grey.nPortIndex = 1;
        omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoH265Color2Grey, &sH265Color2Grey);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
            return MI_RET_FAIL;
        }
        color2Grey->color2Grey = sH265Color2Grey.bColor2Grey;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_SetVui(VENC_CHN VeChn, const VencVui_t *vui)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_VUI sVideoVUI;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(vui, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    if (chnCtxt->attr.veAttr.enType > VIDEO_PLAYLOAD_H265)
    {
        LOG_ERROR(DBG_MODULE_VENC, "VeChn = %d ,enType = %d ,unSupport %s\n", VeChn, chnCtxt->attr.veAttr.enType, __func__);
        return MI_RET_BAD_PARAMETER;
    }
    memset(&sVideoVUI, 0, sizeof(sVideoVUI));
    _setHeader(&sVideoVUI, sizeof(sVideoVUI));
    sVideoVUI.nPortIndex = 1;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoVui, &sVideoVUI);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
        return MI_RET_FAIL;
    }
    sVideoVUI.vui_present_flag = vui->vuiPresentFlag;
    sVideoVUI.video_format = vui->videoFormat;
    sVideoVUI.video_full_range_flag = vui->videoFullRangeFlag;
    sVideoVUI.timing_info_pres_flag = vui->timingInfoPresFlag;
    sVideoVUI.nPortIndex = 1;
    omx_err = OMX_SetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoVui, &sVideoVUI);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetConfig", omx_err);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_GetVui(VENC_CHN VeChn, VencVui_t *vui)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_VUI sVideoVUI;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(vui, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    if (chnCtxt->attr.veAttr.enType > VIDEO_PLAYLOAD_H265)
    {
        LOG_ERROR(DBG_MODULE_VENC, "VeChn = %d ,enType = %d ,unSupport %s\n", VeChn, chnCtxt->attr.veAttr.enType, __func__);
        return MI_RET_BAD_PARAMETER;
    }
    memset(&sVideoVUI, 0, sizeof(sVideoVUI));
    _setHeader(&sVideoVUI, sizeof(sVideoVUI));
    sVideoVUI.nPortIndex = 1;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoVui, &sVideoVUI);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
        return MI_RET_FAIL;
    }
    vui->vuiPresentFlag = sVideoVUI.vui_present_flag;
    vui->videoFormat = sVideoVUI.video_format;
    vui->videoFullRangeFlag = sVideoVUI.video_full_range_flag;
    vui->timingInfoPresFlag = sVideoVUI.timing_info_pres_flag;
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_SetRefParamEx(VENC_CHN VeChn, const VencParamRefEx_t *param)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_REFERENCETYPE sVideoRefrenceType;
    OMX_STATETYPE omx_state;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(param, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    OmxComponentGetState((OmxComponentBase_t *)&chnCtxt->component, &omx_state);
    CHECK_TYPE(omx_state == OMX_StateLoaded, MI_RET_INVALID_STATE);
    if (chnCtxt->attr.veAttr.enType > VIDEO_PLAYLOAD_H265)
    {
        LOG_ERROR(DBG_MODULE_VENC, "VeChn = %d ,enType = %d ,unSupport %s\n", VeChn, chnCtxt->attr.veAttr.enType, __func__);
        return MI_RET_FAIL;
    }
    LOG_INFO(DBG_MODULE_VENC, "%s: vechn = %d \n base = %u\n enhance = %u\n enablePred = %d\n virtualIEnable = %d\n virtualIInterval = %u\n virtualIQpDelta = %d\n", __func__, VeChn, param->base, param->enhance, param->enablePred, param->virtualIEnable, param->virtualIInterval, param->virtualIQpDelta);
    memset(&sVideoRefrenceType, 0, sizeof(sVideoRefrenceType));
    _setHeader(&sVideoRefrenceType, sizeof(sVideoRefrenceType));
    sVideoRefrenceType.nPortIndex = 1;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoReference, &sVideoRefrenceType);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetParameter", omx_err);
        return MI_RET_FAIL;
    }
    sVideoRefrenceType.nBase = param->base;
    sVideoRefrenceType.nEnhance = param->enhance;
    sVideoRefrenceType.bEnablePred = param->enablePred;
    sVideoRefrenceType.bVirtualIEnable = param->virtualIEnable;
    sVideoRefrenceType.n32VirtualIInterval = param->virtualIInterval;
    sVideoRefrenceType.n32VirtualIQpDelta = param->virtualIQpDelta;
    sVideoRefrenceType.nPortIndex = 1;
    omx_err = OMX_SetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoReference, &sVideoRefrenceType);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetParameter", omx_err);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_GetRefParamEx(VENC_CHN VeChn, VencParamRefEx_t *param)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_PARAM_REFERENCETYPE sVideoRefrenceType;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(param, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    if (chnCtxt->attr.veAttr.enType > VIDEO_PLAYLOAD_H265)
    {
        LOG_ERROR(DBG_MODULE_VENC, "VeChn = %d ,enType = %d ,unSupport %s\n", VeChn, chnCtxt->attr.veAttr.enType, __func__);
        return MI_RET_FAIL;
    }
    memset(&sVideoRefrenceType, 0, sizeof(sVideoRefrenceType));
    _setHeader(&sVideoRefrenceType, sizeof(sVideoRefrenceType));
    sVideoRefrenceType.nPortIndex = 1;
    omx_err = OMX_GetParameter(chnCtxt->component.omx_handle, OMX_IndexParamVideoReference, &sVideoRefrenceType);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetParameter", omx_err);
        return MI_RET_FAIL;
    }
    param->base = sVideoRefrenceType.nBase;
    param->enhance = sVideoRefrenceType.nEnhance;
    param->enablePred = sVideoRefrenceType.bEnablePred;
    param->virtualIEnable = sVideoRefrenceType.bVirtualIEnable;
    param->virtualIInterval = sVideoRefrenceType.n32VirtualIInterval;
    param->virtualIQpDelta = sVideoRefrenceType.n32VirtualIQpDelta;
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_SetRefParam(VENC_CHN VeChn, const VencParamRef_t *param)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_CONFIG_REFERENCETYPE sVideoRefrenceType;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(param, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    if (chnCtxt->attr.veAttr.enType > VIDEO_PLAYLOAD_H265)
    {
        LOG_ERROR(DBG_MODULE_VENC, "VeChn = %d ,enType = %d ,unSupport %s\n", VeChn, chnCtxt->attr.veAttr.enType, __func__);
        return MI_RET_FAIL;
    }
    LOG_INFO(DBG_MODULE_VENC, "%s: vechn = %d \n base = %u\n enhance = %u\n virtualIInterval = %u\n virtualIQpDelta = %d\n", __func__, VeChn, param->base, param->enhance, param->virtualIInterval, param->virtualIQpDelta);
    memset(&sVideoRefrenceType, 0, sizeof(sVideoRefrenceType));
    _setHeader(&sVideoRefrenceType, sizeof(sVideoRefrenceType));
    sVideoRefrenceType.nPortIndex = 1;
    omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoReference, &sVideoRefrenceType);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
        return MI_RET_FAIL;
    }
    sVideoRefrenceType.n32VirtualIInterval = param->virtualIInterval;
    sVideoRefrenceType.nPortIndex = 1;
    omx_err = OMX_SetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoReference, &sVideoRefrenceType);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetConfig", omx_err);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_GetRefParam(VENC_CHN VeChn, VencParamRef_t *param)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_CONFIG_REFERENCETYPE sVideoRefrenceType;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(param, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    if (chnCtxt->attr.veAttr.enType > VIDEO_PLAYLOAD_H265)
    {
        LOG_ERROR(DBG_MODULE_VENC, "VeChn = %d ,enType = %d ,unSupport %s\n", VeChn, chnCtxt->attr.veAttr.enType, __func__);
        return MI_RET_FAIL;
    }
    memset(&sVideoRefrenceType, 0, sizeof(sVideoRefrenceType));
    _setHeader(&sVideoRefrenceType, sizeof(sVideoRefrenceType));
    sVideoRefrenceType.nPortIndex = 1;
    omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoReference, &sVideoRefrenceType);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
        return MI_RET_FAIL;
    }
    param->base = sVideoRefrenceType.nBase;
    param->enhance = sVideoRefrenceType.nEnhance;
    param->virtualIInterval = sVideoRefrenceType.n32VirtualIInterval;
    param->virtualIQpDelta = sVideoRefrenceType.n32VirtualIQpDelta;
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_SetLtrParam(S32 VeChn, VencParamLtr_t *param)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_CONFIG_REFERENCETYPE sVideoRefrenceType;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(param, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    if (chnCtxt->attr.veAttr.enType > VIDEO_PLAYLOAD_H265)
    {
        LOG_ERROR(DBG_MODULE_VENC, "VeChn = %d ,enType = %d ,unSupport %s\n", VeChn, chnCtxt->attr.veAttr.enType, __func__);
        return MI_RET_FAIL;
    }
    LOG_INFO(DBG_MODULE_VENC, "%s: vechn = %d \n base = %u\n enhance = %u\n virtualIInterval = %u\n virtualIQpDelta = %d\n", __func__, VeChn, param->base, param->enhance, param->virtualIInterval, param->virtualIQpDelta);
    memset(&sVideoRefrenceType, 0, sizeof(sVideoRefrenceType));
    _setHeader(&sVideoRefrenceType, sizeof(sVideoRefrenceType));
    sVideoRefrenceType.nPortIndex = 1;
    omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoReference, &sVideoRefrenceType);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
        return MI_RET_FAIL;
    }
    sVideoRefrenceType.nBase = param->base;
    sVideoRefrenceType.nEnhance = param->enhance;
    sVideoRefrenceType.bVirtualIEnable = param->virtualIEnable;
    sVideoRefrenceType.n32VirtualIInterval = param->virtualIInterval;
    sVideoRefrenceType.n32VirtualIQpDelta = param->virtualIQpDelta;
    sVideoRefrenceType.nPortIndex = 1;
    omx_err = OMX_SetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoReference, &sVideoRefrenceType);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_SetConfig", omx_err);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_GetLtrParam(S32 VeChn, VencParamLtr_t *param)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    OMX_ERRORTYPE omx_err;
    OMX_VIDEO_CONFIG_REFERENCETYPE sVideoRefrenceType;

    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(param, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->component.omx_handle, MI_RET_INVALID_STATE);
    if (chnCtxt->attr.veAttr.enType > VIDEO_PLAYLOAD_H265)
    {
        LOG_ERROR(DBG_MODULE_VENC, "VeChn = %d ,enType = %d ,unSupport %s\n", VeChn, chnCtxt->attr.veAttr.enType, __func__);
        return MI_RET_FAIL;
    }
    memset(&sVideoRefrenceType, 0, sizeof(sVideoRefrenceType));
    _setHeader(&sVideoRefrenceType, sizeof(sVideoRefrenceType));
    sVideoRefrenceType.nPortIndex = 1;
    omx_err = OMX_GetConfig(chnCtxt->component.omx_handle, OMX_IndexConfigVideoReference, &sVideoRefrenceType);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_VENC, "OMX_GetConfig", omx_err);
        return MI_RET_FAIL;
    }
    param->base = sVideoRefrenceType.nBase;
    param->enhance = sVideoRefrenceType.nEnhance;
    param->virtualIEnable = sVideoRefrenceType.bVirtualIEnable;
    param->virtualIInterval = sVideoRefrenceType.n32VirtualIInterval;
    param->virtualIQpDelta = sVideoRefrenceType.n32VirtualIQpDelta;
    return MI_RET_SUCCESS;
}

MI_RET MI_VENC_SetISPDebugInfo(VENC_CHN VeChn)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    MI_RET mi_err;

    if (!_MI_SYS_IsIspDebug_Enable())
        return MI_RET_SUCCESS;
    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    CHECK_TYPE(chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_JPEG, MI_RET_BAD_PARAMETER);
    mi_err = _MI_VI_GetIspData(&chnCtxt->jpegDebugData, &chnCtxt->debugDataLen);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_VENC, mi_err);
        return mi_err;
    }
    CHECK_HANDLE(chnCtxt->jpegDebugData, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(chnCtxt->debugDataLen, MI_RET_BAD_PARAMETER);
    chnCtxt->debugEnable = TRUE;
    return mi_err;
}

MI_RET _MI_VENC_GetComponentByChannel(U32 VeChn, OmxComponentBase_t **ppComponent)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];
    MI_RET ret;

    CHECK_PARAM_BIG(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    if (chnCtxt->component.omx_handle == NULL)
    {
        *ppComponent = NULL;
        ret = MI_RET_NOT_READY;
    }
    else
    {
        *ppComponent = (OmxComponentBase_t *)&chnCtxt->component;
        ret = MI_RET_SUCCESS;
    }
    return ret;
}

MI_RET _MI_VENC_ConvertRC2BitrateCtrl(VencRcParamEx_t *rcParam, VencH264BitrateControl_t *ctrl)
{
    CHECK_HANDLE(rcParam, MI_RET_BAD_PARAMETER);
    CHECK_HANDLE(ctrl, MI_RET_BAD_PARAMETER);
    ctrl->controlRate = rcParam->controlRate;
    switch (rcParam->controlRate)
    {
    case Video_ControlRateVariable:
        ctrl->targetBitrate = rcParam->type.h264Vbr.maxBitrate;
        ctrl->refQp = rcParam->type.h264Vbr.maxIQp;
        break;
    case Video_ControlRateConstant:
        ctrl->targetBitrate = rcParam->type.h264Cbr.bitrate;
        ctrl->refQp = 26;
        break;
    case Video_ControlRateConstantQP:
        ctrl->refQp = rcParam->type.h264FixQp.IQp;
        break;
    default:
        break;
    }
    return MI_RET_SUCCESS;
}

MI_RET _MI_VENC_SetGop2RcParam(VencRcParamEx_t *rcParam, U32 gop)
{
    MI_RET mi_err = MI_RET_SUCCESS;

    CHECK_HANDLE(rcParam, MI_RET_BAD_PARAMETER);
    switch (rcParam->controlRate)
    {
    case Video_ControlRateVariable:
        rcParam->type.h264Vbr.gop = gop;
        break;
    case Video_ControlRateConstant:
        rcParam->type.h264Cbr.gop = gop;
        break;
    case Video_ControlRateConstantQP:
        rcParam->type.h264FixQp.gop = gop;
        break;
    default:
        mi_err = MI_RET_BAD_PARAMETER;
        break;
    }
    return mi_err;
}

MI_RET _MI_VENC_GetGopFromRcParam(VencRcParamEx_t *rcParam, U32 *pGop)
{
    MI_RET mi_err = MI_RET_SUCCESS;

    CHECK_HANDLE(rcParam, MI_RET_BAD_PARAMETER);
    switch (rcParam->controlRate)
    {
    case Video_ControlRateVariable:
        *pGop = rcParam->type.h264Vbr.gop;
        break;
    case Video_ControlRateConstant:
        *pGop = rcParam->type.h264Cbr.gop;
        break;
    case Video_ControlRateConstantQP:
        *pGop = rcParam->type.h264FixQp.gop;
        break;
    default:
        mi_err = MI_RET_BAD_PARAMETER;
        break;
    }
    return mi_err;
}

BOOL _MI_VENC_IsOldBitrateControl(S32 VeChn, VideoPlayLoadType_e enType)
{
    VencH264BitrateControl_t bitRateCtl264;
    VencH265BitrateControl_t bitRateCtl265;

    CHECK_PARAM(VeChn, 0, 10, FALSE);
    CHECK_PARAM_BIG(enType, 0, 2, FALSE);
    if (enType == VIDEO_PLAYLOAD_H264)
        return _MI_VENC_GetH264BitrateControl(VeChn, &bitRateCtl264) != MI_RET_NOT_SUPPORT;
    return _MI_VENC_GetH265BitrateControl(VeChn, &bitRateCtl265) != MI_RET_NOT_SUPPORT;
}

MI_RET _MI_VENC_Deinit()
{
    MI_RET mi_err;
    S32 ViChn;
    U32 VeChn;
    OmxComponentBase_t *pComponent;

    VeChn = 0;
    pComponent = NULL;
    do
    {
        mi_err = _MI_VENC_GetComponentByChannel(VeChn, &pComponent);
        if (mi_err == MI_RET_SUCCESS && pComponent != NULL)
        {
            LOG_INFO(DBG_MODULE_VENC, "%s: veChn = %d\n", __func__, VeChn);
            ViChn = _MI_VM_GetBind(VeChn, 1);
            mi_err = MI_VENC_StopRecvPic(VeChn);
            if (mi_err != MI_RET_SUCCESS)
                LOG_WARNING(DBG_MODULE_VENC, "[%s:%d] ret=%d\n", __func__, __LINE__, mi_err);
            if (ViChn >= 0)
            {
                mi_err = MI_VM_UnBind(ViChn, VeChn);
                if (mi_err != MI_RET_SUCCESS)
                    LOG_WARNING(DBG_MODULE_VENC, "[%s:%d] ret=%d\n", __func__, __LINE__, mi_err);
            }
            mi_err = MI_VENC_DestroyChn(VeChn);
            if (mi_err != MI_RET_SUCCESS)
                LOG_WARNING(DBG_MODULE_VENC, "[%s:%d] ret=%d\n", __func__, __LINE__, mi_err);
            mi_err = MI_VI_DisableChn(ViChn);
            if (mi_err != MI_RET_SUCCESS)
            {
                mi_err = mi_err;
                if (1)
                    LOG_WARNING(DBG_MODULE_VENC, "[%s:%d] ret=%d\n", __func__, __LINE__, mi_err);
            }
        }
        VeChn++;
    } while (VeChn != 10);
    return mi_err;
}

BOOL _MI_VENC_GetFlushStatus(S32 VeChn)
{
    VENC_ChannelContext_t *chnCtxt = &g_VencContext.chnContext[VeChn];

    if (chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_JPEG)
        return FALSE;
    if (chnCtxt->attr.veAttr.enType == VIDEO_PLAYLOAD_MJPEG && chnCtxt->attr.veAttr.attrMjpeg.bSnap == TRUE)
        return FALSE;
    return TRUE;
}
