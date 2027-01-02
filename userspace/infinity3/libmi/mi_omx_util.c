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
#include "omx_reference_resource_manager.h"

/* objects that the library exports without using them */
__typeof__(OMX_Port_Type_e) OMX_Port_Type_e;
struct OsdRectWidget_t OsdRectWidget_t;
int globalIndex;
NameIndexType *listOfcomponentRegistered;
ComponentListType **globalComponentList;
ComponentListType **globalWaitingComponentList;

struct OMX_STATELOOKUPTYPE
{
    OMX_STATETYPE eState;
    OMX_STRING sName;
};

typedef struct OMX_STATELOOKUPTYPE OMX_STATELOOKUPTYPE;

struct OMX_COMMANDLOOKUPTYPE
{
    OMX_COMMANDTYPE eCommand;
    OMX_STRING sName;
};

typedef struct OMX_COMMANDLOOKUPTYPE OMX_COMMANDLOOKUPTYPE;

struct OMX_EVENTLOOKUPTYPE
{
    OMX_EVENTTYPE eEvent;
    OMX_STRING sName;
};

typedef struct OMX_EVENTLOOKUPTYPE OMX_EVENTLOOKUPTYPE;

struct OMX_ERRORLOOKUPTYPE
{
    OMX_ERRORTYPE eError;
    OMX_STRING sName;
};

typedef struct OMX_ERRORLOOKUPTYPE OMX_ERRORLOOKUPTYPE;

OMX_STRING OmxCommandToString(OMX_COMMANDTYPE eCommand);
OMX_STRING OmxEventToString(OMX_EVENTTYPE eEvent);
OMX_STRING OmxColorFormatToString(OMX_COLOR_FORMATTYPE eColorFormat);
OMX_U32 OmxNeedResetForRotate(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex);
OMX_STRING OmxCodingTypeToString(S32 eCompressionFormat);
OMX_STRING OmxDomainToString(OMX_PORTDOMAINTYPE domain);
void OmxEventPrint(OmxComponentBase_t *pComponent, OMX_EVENTTYPE event, OMX_U32 data_1, OMX_U32 data_2, OMX_PTR event_data);
void OmxBufferHeaderPrint(OMX_BUFFERHEADERTYPE *pBuffer);
void OmxFrameQueuePrinf(OmxFrameQueue_t *aQueue);
OMX_ERRORTYPE OmxFrameQueueInit(OmxFrameQueue_t *aQueue);
OMX_ERRORTYPE OmxFrameQueueDeInit(OmxFrameQueue_t *aQueue);
void OmxComponentPrintInfo(OmxComponentBase_t *pComponent);
OMX_ERRORTYPE OmxComponentSendCmd(OmxComponentBase_t *pComponent, OMX_COMMANDTYPE Cmd, OMX_U32 nParam, OMX_PTR pCmdData);
OMX_ERRORTYPE OmxComponentDisableAllPort(OmxComponentBase_t *pComponent);
OMX_U32 OmxComponentGetportNum(OmxComponentBase_t *component, OMX_DIRTYPE dirtype);
OMX_ERRORTYPE OmxComponentGetVersion(OmxComponentBase_t *component, OMX_STRING pComponentName, OMX_VERSIONTYPE *pComponentVersion, OMX_VERSIONTYPE *pSpecVersion, OMX_UUIDTYPE *pComponentUUID);
OMX_BOOL OmxPortIsEnable(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex);
OMX_ERRORTYPE OmxPortSetOutputSize(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_U32 nWidth, OMX_U32 nHeight);
OMX_ERRORTYPE OmxPortSetSize(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_U32 width, OMX_U32 height);
OMX_ERRORTYPE OmxPortGetOrgSize(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_U32 *pWidth, OMX_U32 *pHeight );
OMX_U32 OmxPortGetDefaultBufferCount(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex);
OMX_U32 OmxPortGetBufferSize(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex);
OMX_COLOR_FORMATTYPE OmxPortGetColorFormat(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex);
OMX_U32 OmxPortGetBufferRatio(OMX_PORTDOMAINTYPE domain, OMX_COLOR_FORMATTYPE eColorFormat, OMX_S32 eCompressionFormat, U32 size);
OMX_U32 OmxCalculateBufSize(OMX_U32 nWidth, OMX_U32 nHeight, OMX_COLOR_FORMATTYPE eColorFormat, OMX_VIDEO_CODINGTYPE eCompressionFormat, OMX_U32 nBufferRatio, OMX_U32 nOffset, OMX_U32 n32Alined);
OMX_ERRORTYPE OmxPortSetBuffer(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_U32 nOffset, OMX_U32 nBufferCount);
OMX_ERRORTYPE OmxPortGenGOPClut(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OsdPalette_t *pPaletteConfig);
OMX_ERRORTYPE OmxPortGetTunel(OmxComponentBase_t *pSrc, OMX_U32 nSrcPortIndex, OmxComponentBase_t **ppDst, OMX_U32 *pDstPortIndex);
static OMX_ERRORTYPE OmxTunelEnablePort(OmxComponentBase_t *pFirst, OMX_U32 firstPort, OmxComponentBase_t *pSecond, OMX_U32 secondPort, OMX_BOOL enable);

static const OMX_ComponentInfo_t g_omx_component_info[15] = {
    { .omx_compont_type = -1, .omx_name = NULL },
    { .omx_compont_type = 0, .omx_name = "OMX.mstar.video_src.camera" },
    { .omx_compont_type = 1, .omx_name = "OMX.mstar.video_src.vjpg" },
    { .omx_compont_type = 2, .omx_name = "OMX.mstar.video_src.camera.vjpg" },
    { .omx_compont_type = 3, .omx_name = "OMX.mstar.video_src.camera.ivga" },
    { .omx_compont_type = 4, .omx_name = "OMX.mstar.video_src.camera.vcrop" },
    { .omx_compont_type = 5, .omx_name = "OMX.mstar.video_src.camera.shrink" },
    { .omx_compont_type = 6, .omx_name = "OMX.mstar.video.splitter.video" },
    { .omx_compont_type = 7, .omx_name = "OMX.mstar.video.splitter.image" },
    { .omx_compont_type = 8, .omx_name = "OMX.mstar.video.splitter.image_shrink" },
    { .omx_compont_type = 9, .omx_name = "OMX.mstar.mfe.h264" },
    { .omx_compont_type = 10, .omx_name = "OMX.mstar.vhe.h265" },
    { .omx_compont_type = 11, .omx_name = "OMX.mstar.video_encoder.mjpeg" },
    { .omx_compont_type = 12, .omx_name = "OMX.mstar.image_encoder.jpeg" },
    { .omx_compont_type = 13, .omx_name = NULL },
};
OMX_STATELOOKUPTYPE OMX_StateLookupTable[7] = {
    { .eState = OMX_StateInvalid, .sName = "StateInvalid" },
    { .eState = OMX_StateLoaded, .sName = "StateLoaded" },
    { .eState = OMX_StateIdle, .sName = "StateIdle" },
    { .eState = OMX_StateExecuting, .sName = "StateExecuting" },
    { .eState = OMX_StatePause, .sName = "StatePause" },
    { .eState = OMX_StateWaitForResources, .sName = "StateWaitForResources" },
    { .eState = OMX_StateMax, .sName = "StateMax" },
};
OMX_COMMANDLOOKUPTYPE OMX_CommandLookupTable[6] = {
    { .eCommand = OMX_CommandStateSet, .sName = "OMX_CommandStateSet" },
    { .eCommand = OMX_CommandFlush, .sName = "OMX_CommandFlush" },
    { .eCommand = OMX_CommandPortDisable, .sName = "OMX_CommandPortDisable" },
    { .eCommand = OMX_CommandPortEnable, .sName = "OMX_CommandPortEnable" },
    { .eCommand = OMX_CommandMarkBuffer, .sName = "OMX_CommandMarkBuffer" },
    { .eCommand = OMX_CommandMax, .sName = "OMX_CommandMax" },
};
OMX_EVENTLOOKUPTYPE OMX_EventLookupTable[6] = {
    { .eEvent = OMX_EventCmdComplete, .sName = "EventCmdComplete" },
    { .eEvent = OMX_EventError, .sName = "EventError" },
    { .eEvent = OMX_EventMark, .sName = "EventMark" },
    { .eEvent = OMX_EventPortSettingsChanged, .sName = "EventPortSettingsChanged" },
    { .eEvent = OMX_EventBufferFlag, .sName = "EventBufferFlag" },
    { .eEvent = OMX_EventMax, .sName = "EventMax" },
};
OMX_ERRORLOOKUPTYPE OMX_ErrorLookupTable[43] = {
    { .eError = OMX_ErrorNone, .sName = "ErrorNone" },
    { .eError = OMX_ErrorInsufficientResources, .sName = "ErrorInsufficientResources" },
    { .eError = OMX_ErrorUndefined, .sName = "ErrorUndefined" },
    { .eError = OMX_ErrorInvalidComponentName, .sName = "ErrorInvalidComponentName" },
    { .eError = OMX_ErrorComponentNotFound, .sName = "ErrorComponentNotFound" },
    { .eError = OMX_ErrorInvalidComponent, .sName = "ErrorInvalidComponent" },
    { .eError = OMX_ErrorBadParameter, .sName = "ErrorBadParameter" },
    { .eError = OMX_ErrorNotImplemented, .sName = "ErrorNotImplemented" },
    { .eError = OMX_ErrorUnderflow, .sName = "ErrorUnderflow" },
    { .eError = OMX_ErrorOverflow, .sName = "ErrorOverflow" },
    { .eError = OMX_ErrorHardware, .sName = "ErrorHardware" },
    { .eError = OMX_ErrorInvalidState, .sName = "ErrorInvalidState" },
    { .eError = OMX_ErrorStreamCorrupt, .sName = "ErrorStreamCorrupt" },
    { .eError = OMX_ErrorPortsNotCompatible, .sName = "ErrorPortsNotCompatible" },
    { .eError = OMX_ErrorResourcesLost, .sName = "ErrorResourcesLost" },
    { .eError = OMX_ErrorNoMore, .sName = "ErrorNoMore" },
    { .eError = OMX_ErrorVersionMismatch, .sName = "ErrorVersionMismatch" },
    { .eError = OMX_ErrorNotReady, .sName = "ErrorNotReady" },
    { .eError = OMX_ErrorTimeout, .sName = "ErrorTimeout" },
    { .eError = OMX_ErrorSameState, .sName = "ErrorSameState" },
    { .eError = OMX_ErrorResourcesPreempted, .sName = "ErrorResourcesPreempted" },
    { .eError = OMX_ErrorPortUnresponsiveDuringAllocation, .sName = "ErrorPortUnresponsiveDuringAllocation" },
    { .eError = OMX_ErrorPortUnresponsiveDuringDeallocation, .sName = "ErrorPortUnresponsiveDuringDeallocation" },
    { .eError = OMX_ErrorPortUnresponsiveDuringStop, .sName = "ErrorPortUnresponsiveDuringStop" },
    { .eError = OMX_ErrorIncorrectStateTransition, .sName = "ErrorIncorrectStateTransition" },
    { .eError = OMX_ErrorIncorrectStateOperation, .sName = "ErrorIncorrectStateOperation" },
    { .eError = OMX_ErrorUnsupportedSetting, .sName = "ErrorUnsupportedSetting" },
    { .eError = OMX_ErrorUnsupportedIndex, .sName = "ErrorUnsupportedIndex" },
    { .eError = OMX_ErrorBadPortIndex, .sName = "ErrorBadPortIndex" },
    { .eError = OMX_ErrorPortUnpopulated, .sName = "ErrorPortUnpopulated" },
    { .eError = OMX_ErrorComponentSuspended, .sName = "ErrorComponentSuspended" },
    { .eError = OMX_ErrorDynamicResourcesUnavailable, .sName = "ErrorDynamicResourcesUnavailable" },
    { .eError = OMX_ErrorMbErrorsInFrame, .sName = "ErrorMbErrorsInFrame" },
    { .eError = OMX_ErrorFormatNotDetected, .sName = "ErrorFormatNotDetected" },
    { .eError = OMX_ErrorContentPipeOpenFailed, .sName = "ErrorContentPipeOpenFailed" },
    { .eError = OMX_ErrorContentPipeCreationFailed, .sName = "ErrorContentPipeCreationFailed" },
    { .eError = OMX_ErrorSeperateTablesUsed, .sName = "ErrorSeperateTablesUsed" },
    { .eError = OMX_ErrorTunnelingUnsupported, .sName = "ErrorTunnelingUnsupported" },
    { .eError = OMX_ErrorKhronosExtensions, .sName = "ErrorKhronosExtensions" },
    { .eError = OMX_ErrorVendorStartUnused, .sName = "ErrorVendorStartUnused" },
    { .eError = OMX_ErrorReadPropertyFailed, .sName = "ErrorReadPropertyFailed" },
    { .eError = OMX_ErrorWritePropertyFailed, .sName = "ErrorWritePropertyFailed" },
    { .eError = OMX_ErrorMax, .sName = "ErrorMax" },
};
VencRatioCal_t g_vencRatio[6] = {
    { .minSize = 1, .maxSize = 0x4b001, .pProp = "mi.venc.bufratiovga" },
    { .minSize = 0x4b001, .maxSize = 0x68101, .pProp = "mi.venc.bufratiod1" },
    { .minSize = 0x68101, .maxSize = 0xe1001, .pProp = "mi.venc.bufratiohd" },
    { .minSize = 0xe1001, .maxSize = 0x12c001, .pProp = "mi.venc.bufratio960p" },
    { .minSize = 0x12c001, .maxSize = 0x1fe411, .pProp = "mi.venc.bufratiofhd" },
    { .minSize = 0x1fe411, .maxSize = 0x300001, .pProp = "mi.venc.bufratio3m" }
};

#define LOG_OMX_CALL(name, err) LOG_ERROR(DBG_MODULE_OMX, " %s:%d %s error:%s\n", __func__, __LINE__, name, OmxErrorToString(err))

#define FRAME_QUEUE_LEN 15
#define COLORKEY_INDEX 239
#define ALIGN_UP(x, a) (((x) + (a) - 1) & ~((a) - 1))
/* room for the picture and the data for the ISP tuning in one buffer */
#define ISP_DEBUG_SIZE 1400000

const OMX_STRING OmxStateToString(OMX_STATETYPE eState)
{
    OMX_U32 i;

    for (i = 0; i < sizeof(OMX_StateLookupTable) / sizeof(OMX_StateLookupTable[0]); i++)
        if (OMX_StateLookupTable[i].eState == eState)
            return OMX_StateLookupTable[i].sName;
    return NULL;
}

OMX_STRING OmxCommandToString(OMX_COMMANDTYPE eCommand)
{
    OMX_U32 i;

    for (i = 0; i < sizeof(OMX_CommandLookupTable) / sizeof(OMX_CommandLookupTable[0]); i++)
        if (OMX_CommandLookupTable[i].eCommand == eCommand)
            return OMX_CommandLookupTable[i].sName;
    return NULL;
}

OMX_STRING OmxEventToString(OMX_EVENTTYPE eEvent)
{
    OMX_U32 i;

    for (i = 0; i < sizeof(OMX_EventLookupTable) / sizeof(OMX_EventLookupTable[0]); i++)
        if (OMX_EventLookupTable[i].eEvent == eEvent)
            return OMX_EventLookupTable[i].sName;
    return NULL;
}

const OMX_STRING OmxErrorToString(OMX_ERRORTYPE eError)
{
    OMX_U32 i;

    for (i = 0; i < sizeof(OMX_ErrorLookupTable) / sizeof(OMX_ErrorLookupTable[0]); i++)
        if (OMX_ErrorLookupTable[i].eError == eError)
            return OMX_ErrorLookupTable[i].sName;
    return NULL;
}

OMX_STRING OmxColorFormatToString(OMX_COLOR_FORMATTYPE eColorFormat)
{
    switch ((U32)eColorFormat)
    {
    case OMX_COLOR_FormatYUV420SemiPlanar:
        return "YUV420SemiPlanar";
    case OMX_COLOR_FormatYUV420Planar:
        return "YUV420Planar";
    case OMX_COLOR_FormatYCbYCr:
        return "YCbYCr";
    case OMX_COLOR_FormatMstarSensor16bitRaw:
        return "16bitRaw";
    case OMX_COLOR_FormatMstarSensor16bitYC:
        return "16bitYC";
    default:
        return "";
    }
}

OMX_U32 OmxNeedResetForRotate(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex)
{
    if (pComponent->omx_type - 9U >= 4)
        return 0;
    return (U32)(nPortIndex == 1);
}

OMX_STRING OmxCodingTypeToString(S32 eCompressionFormat)
{
    if (eCompressionFormat == 7)
        return "AVC";
    if (eCompressionFormat == 8)
        return "MJPEG";
    if (eCompressionFormat != 2)
        return "";
    return "JPEG";
}

OMX_STRING OmxDomainToString(OMX_PORTDOMAINTYPE domain)
{
    if (domain == OMX_PortDomainAudio)
        return "audio";
    if (domain == OMX_PortDomainVideo)
        return "video";
    if (domain != OMX_PortDomainImage)
        return "unknown";
    return "image";
}

void OmxEventPrint(OmxComponentBase_t *pComponent, OMX_EVENTTYPE event, OMX_U32 data_1, OMX_U32 data_2, OMX_PTR event_data)
{
    OMX_STRING omx_name = OmxComponentGetName(pComponent);

    if (event == OMX_EventCmdComplete)
    {
        if (data_1 == OMX_CommandStateSet)
            LOG_DEBUG(DBG_MODULE_OMX, "%s (%s, %s, %s)\n", omx_name, OmxEventToString(event), OmxCommandToString(data_1), OmxStateToString(data_2));
        else
            LOG_DEBUG(DBG_MODULE_OMX, "%s (%s, %s, %u)\n", omx_name, OmxEventToString(event), OmxCommandToString(data_1), (U32)data_2);
    }
    else if (event == OMX_EventError)
        LOG_ERROR(DBG_MODULE_OMX, "%s (%s, %s, %u, %s)\n", omx_name, OmxEventToString(event), OmxErrorToString(data_1), (U32)data_2, (char *)event_data);
    else
        LOG_WARNING(DBG_MODULE_OMX, "%s (%s, %u, %u)\n", omx_name, OmxEventToString(event), (U32)data_1, (U32)data_2);
}

void OmxBufferHeaderPrint(OMX_BUFFERHEADERTYPE *pBuffer)
{
    char buffer[1024];

    memset(buffer, 0, sizeof(buffer));
    sprintf(buffer,
            "     + pBuffer              : 0x%08x\n"
            "     + nAllocLen            : 0x%08x\n"
            "     + nFilledLen           : 0x%08x\n"
            "     + nOffset              : 0x%08x\n"
            "     + pAppPrivate          : 0x%08x\n"
            "     + pPlatformPrivate     : 0x%08x\n"
            "     + pInputPortPrivate    : 0x%08x\n"
            "     + pOutputPortPrivate   : 0x%08x\n"
            "     + hMarkTargetComponent : 0x%08x\n"
            "     + pMarkData            : 0x%08x\n"
            "     + nTickCount           : 0x%08x\n"
            "     + nTimeStamp           : 0x%016llx\n"
            "     + nFlags               : 0x%08x\n"
            "     + nOutputPortIndex     : %d\n"
            "     + nInputPortIndex      : %d\n",
            (U32)pBuffer->pBuffer, (U32)pBuffer->nAllocLen, (U32)pBuffer->nFilledLen, (U32)pBuffer->nOffset, (U32)pBuffer->pAppPrivate, (U32)pBuffer->pPlatformPrivate,
            (U32)pBuffer->pInputPortPrivate, (U32)pBuffer->pOutputPortPrivate, (U32)pBuffer->hMarkTargetComponent, (U32)pBuffer->pMarkData, (U32)pBuffer->nTickCount,
            pBuffer->nTimeStamp, (U32)pBuffer->nFlags, (int)pBuffer->nOutputPortIndex, (int)pBuffer->nInputPortIndex);
    LOG_DEBUG(DBG_MODULE_OMX, "%s\n", buffer);
}

void OmxFrameQueuePrinf(OmxFrameQueue_t *aQueue)
{
    U32 i;

    LOG_INFO(DBG_MODULE_OMX, "FrameQueue size:%ld\n", aQueue->size);
    for (i = aQueue->size; i > 0; i--)
    {
        OmxFrame_t *b = &aQueue->array[(aQueue->head + i - 1) % FRAME_QUEUE_LEN];

        LOG_INFO(DBG_MODULE_OMX, "%u buffer_info:%p InQueue\n", i, b->buffer_info);
    }
}

OMX_ERRORTYPE OmxFrameQueueInit(OmxFrameQueue_t *aQueue)
{
    OmxFrame_t *array;

    aQueue->size = 0;
    aQueue->head = 0;
    aQueue->tail = 0;
    array = malloc(0x78);
    aQueue->array = array;
    if (array == NULL)
        return OMX_ErrorInsufficientResources;
    memset(array, 0, 120);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE OmxFrameQueueDeInit(OmxFrameQueue_t *aQueue)
{
    free(aQueue->array);
    aQueue->array = NULL;
    aQueue->size = 0;
    return OMX_ErrorNone;
}

OMX_ERRORTYPE OmxFrameQueueEnqueue(OmxFrameQueue_t *aQueue, OmxFrame_t *frame)
{
    if (aQueue == NULL)
        return OMX_ErrorBadParameter;
    if (aQueue->size == FRAME_QUEUE_LEN)
    {
        LOG_ERROR(DBG_MODULE_OMX, "frame: %p , buffer: %p\n", frame, frame->buffer_info);
        OmxFrameQueuePrinf(aQueue);
        return OMX_ErrorInsufficientResources;
    }
    aQueue->array[aQueue->tail].buffer_info = frame->buffer_info;
    aQueue->array[aQueue->tail].omx_component = frame->omx_component;
    aQueue->tail = (aQueue->tail + 1) % FRAME_QUEUE_LEN;
    aQueue->size++;
    return OMX_ErrorNone;
}

OmxFrame_t *OmxFrameQueueDequeue(OmxFrameQueue_t *aQueue)
{
    OmxFrame_t *b;

    if (aQueue == NULL || aQueue->size == 0)
        return NULL;
    b = &aQueue->array[aQueue->head];
    aQueue->head = (aQueue->head + 1) % FRAME_QUEUE_LEN;
    aQueue->size--;
    return b;
}

OMX_U32 OmxFrameQueueSize(OmxFrameQueue_t *aQueue)
{
    return aQueue != NULL ? aQueue->size : 0;
}

void OmxComponentPrintInfo(OmxComponentBase_t *pComponent)
{
    OMX_ERRORTYPE eError;
    OMX_STATETYPE state;

    state = OMX_StateInvalid;
    eError = OmxComponentGetState(pComponent, &state);
    if (eError != OMX_ErrorNone)
        LOG_ERROR(DBG_MODULE_OMX, " %s:%d %s error:%s\n", __func__, __LINE__, "OmxComponentGetState", OmxErrorToString(eError));
    LOG_DEBUG(DBG_MODULE_OMX, "%s %s\n", OmxComponentGetName(pComponent), OmxStateToString(state));
}

const OMX_STRING OmxComponentGetName(OmxComponentBase_t *component)
{
    return (OMX_STRING)(component->omx_name + 10);
}

OMX_ERRORTYPE OmxComponentSendCmd(OmxComponentBase_t *pComponent, OMX_COMMANDTYPE Cmd, OMX_U32 nParam, OMX_PTR pCmdData)
{
    OMX_ERRORTYPE omx_err;

    omx_err = OMX_SendCommand(pComponent->omx_handle, Cmd, nParam, pCmdData);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OMX_SendCommand", omx_err);
    return omx_err;
}

OMX_ERRORTYPE OmxComponentDisableAllPort(OmxComponentBase_t *pComponent)
{
    OMX_U32 port_index;
    OMX_U32 type_index;
    OMX_ERRORTYPE omx_err;
    OMX_PORT_PARAM_TYPE sPortPara;
    OMX_HANDLETYPE omx_handle = pComponent->omx_handle;
    OMX_PARAM_PORTDEFINITIONTYPE omx_port_param;
    OMX_INDEXTYPE idxTypes[4] = {OMX_IndexParamAudioInit, OMX_IndexParamVideoInit, OMX_IndexParamImageInit, OMX_IndexParamOtherInit};

    for (type_index = 0; type_index < 4; type_index++)
    {
        memset(&sPortPara, 0, sizeof(sPortPara));
        _setHeader(&sPortPara, sizeof(sPortPara));
        omx_err = OMX_GetParameter(omx_handle, idxTypes[type_index], &sPortPara);
        if (omx_err != OMX_ErrorNone)
            continue;

        for (port_index = 0; port_index < sPortPara.nPorts; port_index++)
        {
            memset(&omx_port_param, 0, sizeof(omx_port_param));
            _setHeader(&omx_port_param, sizeof(omx_port_param));
            omx_port_param.nPortIndex = sPortPara.nStartPortNumber + port_index;
            omx_err = OMX_GetParameter(omx_handle, OMX_IndexParamPortDefinition, &omx_port_param);
            if (omx_err != OMX_ErrorNone && !omx_port_param.bEnabled)
                continue;

            LOG_DEBUG(DBG_MODULE_OMX, "disable port %lu on component %s\n", sPortPara.nStartPortNumber + port_index, OmxComponentGetName(pComponent));
            omx_err = OmxComponentSendCmd(pComponent, OMX_CommandPortDisable, sPortPara.nStartPortNumber + port_index, NULL);
            if (omx_err != OMX_ErrorNone)
                LOG_ERROR(DBG_MODULE_OMX, "disable port %lu on component %s %s\n", sPortPara.nStartPortNumber + port_index, OmxComponentGetName(pComponent), OmxErrorToString(omx_err));
            omx_err = OmxComponentWaitCmdDone(pComponent, OMX_CommandPortDisable, sPortPara.nStartPortNumber + port_index, NULL);
            if (omx_err != OMX_ErrorNone && omx_err != OMX_ErrorSameState)
                return omx_err;
        }
    }
    return omx_err;
}

OMX_U32 OmxComponentGetportNum(OmxComponentBase_t *component, OMX_DIRTYPE dirtype)
{
    OMX_HANDLETYPE omx_handle = component->omx_handle;
    OMX_PORT_PARAM_TYPE sPortPara;
    OMX_PARAM_PORTDEFINITIONTYPE omx_port_param;
    OMX_U32 aPorts;
    OMX_U32 vPorts;
    OMX_U32 iPorts;
    OMX_U32 oPorts;
    OMX_U32 Ports;
    OMX_U32 specPorts;
    OMX_ERRORTYPE omx_err;
    U32 port_index;

    memset(&sPortPara, 0, sizeof(sPortPara));
    _setHeader(&sPortPara, sizeof(sPortPara));
    omx_err = OMX_GetParameter(omx_handle, OMX_IndexParamAudioInit, &sPortPara);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OMX_GetParameter", omx_err);
    aPorts = sPortPara.nPorts;
    omx_err = OMX_GetParameter(omx_handle, OMX_IndexParamVideoInit, &sPortPara);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OMX_GetParameter", omx_err);
    vPorts = sPortPara.nPorts;
    omx_err = OMX_GetParameter(omx_handle, OMX_IndexParamImageInit, &sPortPara);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OMX_GetParameter", omx_err);
    iPorts = sPortPara.nPorts;
    omx_err = OMX_GetParameter(omx_handle, OMX_IndexParamOtherInit, &sPortPara);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OMX_GetParameter", omx_err);
    oPorts = sPortPara.nPorts;
    Ports = aPorts + vPorts + iPorts + oPorts;
    if (Ports == 0 || dirtype == OMX_DirMax)
        return Ports;

    specPorts = 0;
    for (port_index = 0; port_index < Ports; port_index++)
    {
        memset(&omx_port_param, 0, sizeof(omx_port_param));
        _setHeader(&omx_port_param, sizeof(omx_port_param));
        omx_port_param.nPortIndex = port_index;
        omx_err = OMX_GetParameter(omx_handle, OMX_IndexParamPortDefinition, &omx_port_param);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_CALL("OMX_GetParameter", omx_err);
            return omx_err;
        }
        if (omx_port_param.eDir == dirtype)
            specPorts++;
    }
    return specPorts;
}

OMX_ERRORTYPE OmxComponentCreate(OmxComponentBase_t *pComponent, S32 component_type, S32 omx_type_priv, OMX_CALLBACKTYPE *callback)
{
    OMX_HANDLETYPE omx_handle = NULL;
    OMX_ERRORTYPE omx_err;
    OMX_STATETYPE state = OMX_StateInvalid;
    OMX_U32 port_index;
    OmxPortBase_t *omx_port;
    OMX_U32 component_index;
    OMX_STRING omx_name = NULL;

    CHECK_PARAM(component_type, 0, OMX_COMPONENT_MAX, OMX_ErrorBadParameter);
    for (component_index = 0; component_index < sizeof(g_omx_component_info) / sizeof(g_omx_component_info[0]); component_index++)
    {
        if (g_omx_component_info[component_index].omx_compont_type == component_type)
        {
            omx_name = g_omx_component_info[component_index].omx_name;
            break;
        }
    }
    CHECK_HANDLE(omx_name, OMX_ErrorInvalidComponentName);
    LOG_INFO(DBG_MODULE_OMX, "%s: name = %s\n", __func__, omx_name);
    omx_err = OMX_Wraper_GetHandle(&omx_handle, omx_name, pComponent, callback);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_Wraper_GetHandle", omx_err);
        return omx_err;
    }
    omx_err = omx_handle ? OMX_GetState(omx_handle, &state) : OMX_ErrorInvalidComponent;
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OMX_GetState", omx_err);
    CHECK_TYPE(state == OMX_StateLoaded, OMX_ErrorInvalidState);

    pComponent->omx_handle = omx_handle;
    pComponent->omx_type = component_type == OMX_COMPONENT_VSPL_IMAGE_SHRINK ? OMX_COMPONENT_VSPL_IMAGE : component_type;
    pComponent->omx_type_priv = omx_type_priv;
    if (omx_type_priv != 0)
        sprintf(pComponent->omx_name, "%s_%d", omx_name, omx_type_priv);
    else
        strcpy(pComponent->omx_name, omx_name);
    pComponent->event_list = malloc(sizeof(OmxEventList_t));
    INIT_LIST_HEAD(&pComponent->event_list->list);
    MI_OS_MutexCreate(&pComponent->omx_event_mutex);
    MI_OS_CondCreate(&pComponent->omx_event_cond);

    omx_err = OmxComponentDisableAllPort(pComponent);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OmxComponentDisableAllPort", omx_err);
        return omx_err;
    }
    pComponent->port_num = OmxComponentGetportNum(pComponent, OMX_DirMax);
    if (pComponent->port_num > 0)
    {
        pComponent->omx_port = malloc(pComponent->port_num * sizeof(OmxPortBase_t *));
        memset(pComponent->omx_port, 0, pComponent->port_num * sizeof(OmxPortBase_t *));
        for (port_index = 0; port_index < pComponent->port_num; port_index++)
        {
            omx_port = malloc(sizeof(OmxPortBase_t));
            memset(omx_port, 0, sizeof(OmxPortBase_t));
            MI_OS_CondCreate(&omx_port->omx_buffer_cond);
            MI_OS_MutexCreate(&omx_port->omx_buffer_mutex);
            MI_OS_MutexCreate(&omx_port->omx_flush_mutex);
            pComponent->omx_port[port_index] = omx_port;
            pComponent->omx_port[port_index]->channel = -1;
            pComponent->omx_port[port_index]->frame_count = 0;
            pComponent->omx_port[port_index]->omx_buffer_begin = OMX_FALSE;
        }
    }
    if (pComponent->port_num < 2)
        return OMX_ErrorInvalidComponent;
    MI_OS_CreatePipe(pComponent->omx_port[1]->streamFd);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE OmxComponentDestroy(OmxComponentBase_t *pComponent)
{
    OMX_HANDLETYPE omx_handle = pComponent->omx_handle;
    OMX_STATETYPE state = OMX_StateInvalid;
    OMX_ERRORTYPE omx_err;
    OMX_U32 port_index;
    OmxPortBase_t *omx_port;
    OmxEventList_t *event_list = pComponent->event_list;
    OmxEventList_t *tmp;
    OmxEventList_t *q;

    omx_err = OmxComponentGetState(pComponent, &state);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OmxComponentGetState", omx_err);
        return omx_err;
    }
    CHECK_TYPE(state == OMX_StateLoaded, OMX_ErrorInvalidState);

    /* not there when OmxComponentCreate failed */
    if (pComponent->omx_port != NULL && pComponent->port_num > 1)
        MI_OS_DestroyPipe(pComponent->omx_port[1]->streamFd);
    for (port_index = 0; port_index < pComponent->port_num; port_index++)
    {
        omx_port = pComponent->omx_port[port_index];
        free(omx_port->omx_clut_ptr);
        omx_port->omx_clut_ptr = NULL;
        MI_OS_MutexDestroy(omx_port->omx_buffer_mutex);
        omx_port->omx_buffer_mutex = NULL;
        MI_OS_CondDestroy(omx_port->omx_buffer_cond);
        omx_port->omx_buffer_cond = NULL;
        MI_OS_MutexDestroy(omx_port->omx_flush_mutex);
        omx_port->omx_flush_mutex = NULL;
        free(omx_port);
    }
    free(pComponent->omx_port);
    pComponent->omx_port = NULL;
    pComponent->port_num = 0;
    MI_OS_CondDestroy(pComponent->omx_event_cond);
    MI_OS_MutexDestroy(pComponent->omx_event_mutex);
    list_for_each_entry_safe(tmp, q, &event_list->list, list)
    {
        OmxEventPrint(pComponent, tmp->event.eEvent, tmp->event.nData1, tmp->event.nData2, tmp->event.pEventData);
        LOG_ERROR(DBG_MODULE_OMX, "not handle\n");
        list_del(&tmp->list);
        free(tmp);
    }
    free(pComponent->event_list);
    pComponent->event_list = NULL;
    memset(pComponent->omx_name, 0, sizeof(pComponent->omx_name));
    omx_err = OMX_Wraper_FreeHandle(omx_handle);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OMX_Wraper_FreeHandle", omx_err);
    return omx_err;
}

OMX_ERRORTYPE OmxComponentGetVersion(OmxComponentBase_t *component, OMX_STRING pComponentName, OMX_VERSIONTYPE *pComponentVersion, OMX_VERSIONTYPE *pSpecVersion, OMX_UUIDTYPE *pComponentUUID)
{
    OMX_S8 omx_name[128];
    OMX_VERSIONTYPE omx_version;
    OMX_VERSIONTYPE omx_spec;
    OMX_UUIDTYPE omx_uuid;

    OMX_GetComponentVersion(component->omx_handle, (OMX_STRING)omx_name, &omx_version, &omx_spec, &omx_uuid);
    if (pComponentName != NULL)
        strncpy(pComponentName, (OMX_STRING)omx_name, OMX_MAX_STRINGNAME_SIZE);
    if (pComponentVersion != NULL)
        memcpy(pComponentVersion, &omx_version, sizeof(OMX_VERSIONTYPE));
    if (pSpecVersion != NULL)
        memcpy(pSpecVersion, &omx_spec, sizeof(OMX_VERSIONTYPE));
    if (pComponentUUID != NULL)
        memcpy(pComponentUUID, &omx_uuid, sizeof(OMX_UUIDTYPE));
    return OMX_ErrorNone;
}

OMX_ERRORTYPE OmxComponentSetState(OmxComponentBase_t *component, OMX_STATETYPE state, OMX_BOOL wait)
{
    OMX_ERRORTYPE omx_err;

    LOG_DEBUG(DBG_MODULE_OMX, "%s %s %s\n", OmxComponentGetName(component), __func__, OmxStateToString(state));
    omx_err = OmxComponentSendCmd(component, OMX_CommandStateSet, state, NULL);
    if (omx_err == OMX_ErrorSameState)
        LOG_WARNING(DBG_MODULE_OMX, " %s: component state needn't change\n", __func__);
    else if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_SendCommand", omx_err);
        return omx_err;
    }
    if (wait)
    {
        omx_err = OmxComponentWaitCmdDone(component, OMX_CommandStateSet, state, NULL);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_CALL("OmxComponentWaitCmdDone", omx_err);
            return omx_err;
        }
    }
    return OMX_ErrorNone;
}

OMX_ERRORTYPE OmxComponentGetState(OmxComponentBase_t *pComponent, OMX_STATETYPE *pState)
{
    OMX_ERRORTYPE omx_err;
    OMX_STATETYPE state = OMX_StateInvalid;

    omx_err = pComponent->omx_handle ? OMX_GetState(pComponent->omx_handle, &state) : OMX_ErrorInvalidComponent;
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_GetState", omx_err);
        return omx_err;
    }
    *pState = state;
    return OMX_ErrorNone;
}

OMX_ERRORTYPE OmxComponentEmptyBufferDone(OmxComponentBase_t *pComponent, OMX_BUFFERHEADERTYPE *pBuffer)
{
    OmxPortBase_t *omx_port = pComponent->omx_port[pBuffer->nInputPortIndex];
    OMX_ERRORTYPE omx_err;
    OmxFrame_t omx_frame;

    if (omx_port->frame_queue == NULL)
    {
        LOG_WARNING(DBG_MODULE_OMX, "%s frame_queue is NULL\n", __func__);
        return OMX_ErrorBadParameter;
    }
    MI_OS_MutexLock(omx_port->omx_buffer_mutex);
    omx_frame.buffer_info = pBuffer;
    omx_frame.omx_component = pComponent;
    omx_err = OmxFrameQueueEnqueue(omx_port->frame_queue, &omx_frame);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OmxFrameQueueEnqueue", omx_err);
    MI_OS_CondSignal(omx_port->omx_buffer_cond);
    MI_OS_MutexUnlock(omx_port->omx_buffer_mutex);
    return omx_err;
}

OMX_ERRORTYPE OmxComponentFillBufferDone(OmxComponentBase_t *pComponent, OMX_BUFFERHEADERTYPE *pBuffer, S32 *pResult)
{
    OmxPortBase_t *omx_port = pComponent->omx_port[pBuffer->nOutputPortIndex];
    OMX_ERRORTYPE omx_err = OMX_ErrorNone;
    OmxFrame_t omx_frame;

    if (pBuffer->nFilledLen == 0 && omx_port->omx_buffer_begin == OMX_TRUE)
    {
        MI_OS_MutexLock(omx_port->omx_flush_mutex);
        if (omx_port->buffer_head != NULL)
        {
            omx_err = OMX_FillThisBuffer(pComponent->omx_handle, pBuffer);
            LOG_WARNING(DBG_MODULE_OMX, "%s OMX_FillThisBuffer pBuffer = %p\n", __func__, pBuffer);
        }
        MI_OS_MutexUnlock(omx_port->omx_flush_mutex);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_CALL("OMX_FillThisBuffer", omx_err);
            *pResult = -1;
            return omx_err;
        }
        *pResult = 1;
        return OMX_ErrorNone;
    }

    if (omx_port->frame_queue == NULL)
    {
        LOG_WARNING(DBG_MODULE_OMX, "%s frame_queue is NULL\n", __func__);
        *pResult = -1;
        return OMX_ErrorBadParameter;
    }
    omx_port->frame_count++;
    if (omx_port->frame_count % 32 == 0)
        LOG_DEBUG(DBG_MODULE_OMX, "chn:%lu frame:%lu\n", omx_port->channel, omx_port->frame_count);
    MI_OS_MutexLock(omx_port->omx_buffer_mutex);
    omx_frame.buffer_info = pBuffer;
    omx_frame.omx_component = pComponent;
    omx_err = OmxFrameQueueEnqueue(omx_port->frame_queue, &omx_frame);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OmxFrameQueueEnqueue", omx_err);
    else
        MI_OS_WritePipe(omx_port->streamFd, &pBuffer, sizeof(pBuffer));
    MI_OS_CondBroadcast(omx_port->omx_buffer_cond);
    MI_OS_MutexUnlock(omx_port->omx_buffer_mutex);
    *pResult = 0;
    return omx_err;
}

OMX_ERRORTYPE OmxComponentEventHandler(OmxComponentBase_t *pComponent, OMX_EVENTTYPE event, OMX_U32 data_1, OMX_U32 data_2, OMX_PTR event_data)
{
    OmxEventList_t *omx_event;

    OmxEventPrint(pComponent, event, data_1, data_2, event_data);
    if (event == OMX_EventCmdComplete || event == OMX_EventError)
    {
        MI_OS_MutexLock(pComponent->omx_event_mutex);
        omx_event = malloc(sizeof(OmxEventList_t));
        omx_event->event.eEvent = event;
        omx_event->event.nData1 = data_1;
        omx_event->event.nData2 = data_2;
        omx_event->event.pEventData = event_data;
        list_add_tail(&omx_event->list, &pComponent->event_list->list);
        MI_OS_CondSignal(pComponent->omx_event_cond);
        MI_OS_MutexUnlock(pComponent->omx_event_mutex);
    }
    return OMX_ErrorNone;
}

OMX_ERRORTYPE OmxComponentWaitCmdDone(OmxComponentBase_t *pComponent, OMX_COMMANDTYPE Cmd, OMX_U32 nParam, OMX_PTR pCmdData)
{
    OmxEventList_t *event_list = pComponent->event_list;
    OMX_ERRORTYPE omx_err;
    MI_RET mi_err;
    OmxEventList_t *tmp;
    OmxEventList_t *q;
    OMX_U32 nData1;

    MI_OS_MutexLock(pComponent->omx_event_mutex);
    while (1)
    {
        list_for_each_entry_safe(tmp, q, &event_list->list, list)
        {
            if (tmp->event.eEvent == OMX_EventError)
            {
                nData1 = tmp->event.nData1;
                if (nData1 == OMX_ErrorSameState)
                {
                    omx_err = tmp->event.nData2 == 1 ? OMX_ErrorNone : OMX_ErrorTimeout;
                    list_del(&tmp->list);
                    free(tmp);
                }
                else
                {
                    list_del(&tmp->list);
                    free(tmp);
                    if (nData1 == OMX_ErrorPortUnpopulated)
                    {
                        LOG_INFO(DBG_MODULE_OMX, "%s Ignore ErrorPortUnpopulated\n", OmxComponentGetName(pComponent));
                        continue;
                    }
                    omx_err = OMX_ErrorTimeout;
                }
                LOG_ERROR(DBG_MODULE_OMX, "%s WaitForCommand error remove %s %s nParam %d\n", OmxComponentGetName(pComponent), OmxEventToString(OMX_EventError), OmxCommandToString(Cmd), (int)nParam);
                MI_OS_MutexUnlock(pComponent->omx_event_mutex);
                return omx_err;
            }
            if (tmp->event.eEvent == OMX_EventCmdComplete && tmp->event.nData1 == Cmd && tmp->event.nData2 == nParam)
            {
                list_del(&tmp->list);
                free(tmp);
                if (Cmd == OMX_CommandStateSet)
                    LOG_DEBUG(DBG_MODULE_OMX, "%s WaitForCommand success %s %s %s\n", OmxComponentGetName(pComponent), OmxEventToString(OMX_EventCmdComplete), OmxCommandToString(Cmd), OmxStateToString(nParam));
                else
                    LOG_DEBUG(DBG_MODULE_OMX, "%s WaitForCommand success %s %s nParam %d\n", OmxComponentGetName(pComponent), OmxEventToString(OMX_EventCmdComplete), OmxCommandToString(Cmd), (int)nParam);
                MI_OS_MutexUnlock(pComponent->omx_event_mutex);
                return OMX_ErrorNone;
            }
        }
        LOG_DEBUG(DBG_MODULE_OMX, "%s WaitForCommand can not find %s %s nParam %d, wait!!\n", OmxComponentGetName(pComponent), OmxEventToString(OMX_EventCmdComplete), OmxCommandToString(Cmd), (int)nParam);
        mi_err = MI_OS_CondTimedwait(pComponent->omx_event_cond, pComponent->omx_event_mutex, 10000);
        if (mi_err != MI_RET_SUCCESS)
        {
            if (Cmd == OMX_CommandStateSet)
                LOG_ERROR(DBG_MODULE_OMX, "%s WaitForCommand error remove %s %s %s\n", OmxComponentGetName(pComponent), OmxEventToString(OMX_EventCmdComplete), OmxCommandToString(Cmd), OmxStateToString(nParam));
            else
                LOG_ERROR(DBG_MODULE_OMX, "%s WaitForCommand error remove %s %s nParam %d\n", OmxComponentGetName(pComponent), OmxEventToString(OMX_EventCmdComplete), OmxCommandToString(Cmd), (int)nParam);
            MI_OS_MutexUnlock(pComponent->omx_event_mutex);
            return OMX_ErrorTimeout;
        }
        LOG_DEBUG(DBG_MODULE_OMX, "%s MI_OS_CondTimedwait success %s %s %s\n", OmxComponentGetName(pComponent), OmxEventToString(OMX_EventCmdComplete), OmxCommandToString(Cmd), OmxStateToString(nParam));
    }
}

OMX_ERRORTYPE OmxComponentEmptyBuffer(OmxComponentBase_t *pComponent, OMX_BUFFERHEADERTYPE *pBufHeader)
{
    OMX_ERRORTYPE omx_err;
    OmxPortBase_t *omx_port = pComponent->omx_port[pBufHeader->nInputPortIndex];

    if (!omx_port->omx_buffer_begin)
        return OMX_ErrorInvalidState;
    omx_err = OMX_EmptyThisBuffer(pComponent->omx_handle, pBufHeader);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OMX_EmptyThisBuffer", omx_err);
    return omx_err;
}

OMX_ERRORTYPE OmxComponentFillBuffer(OmxComponentBase_t *pComponent, OMX_BUFFERHEADERTYPE *pBufHeader)
{
    OMX_ERRORTYPE omx_err = OMX_ErrorNone;
    MI_RET mi_err;
    OmxPortBase_t *omx_port = pComponent->omx_port[pBufHeader->nOutputPortIndex];

    mi_err = MI_OS_MutexLock(omx_port->omx_flush_mutex);
    if (mi_err == MI_RET_SUCCESS)
    {
        if (!omx_port->omx_buffer_begin || omx_port->buffer_head == NULL)
        {
            LOG_WARNING(DBG_MODULE_OMX, "omx_buffer_begin = %d, buffer_head = %p\n", omx_port->omx_buffer_begin, omx_port->buffer_head);
            MI_OS_MutexUnlock(omx_port->omx_flush_mutex);
            return OMX_ErrorInvalidState;
        }
        pBufHeader->nFilledLen = 0;
        omx_err = OMX_FillThisBuffer(pComponent->omx_handle, pBufHeader);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_CALL("OMX_FillThisBuffer", omx_err);
        MI_OS_MutexUnlock(omx_port->omx_flush_mutex);
    }
    else
        LOG_WARNING(DBG_MODULE_OMX, "%s: try lock flush error = %d\n", __func__, mi_err);
    MI_OS_MutexUnlock(omx_port->omx_flush_mutex);
    return omx_err;
}

OMX_BOOL OmxPortIsEnable(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex)
{
    OMX_PARAM_PORTDEFINITIONTYPE omx_port_param;
    OMX_HANDLETYPE omx_handle = pComponent->omx_handle;
    OMX_ERRORTYPE omx_err;

    memset(&omx_port_param, 0, sizeof(omx_port_param));
    _setHeader(&omx_port_param, sizeof(omx_port_param));
    omx_port_param.nPortIndex = nPortIndex;
    omx_err = OMX_GetParameter(omx_handle, OMX_IndexParamPortDefinition, &omx_port_param);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OMX_GetParameter", omx_err);
    return omx_port_param.bEnabled;
}

OMX_ERRORTYPE OmxPortFlush(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex)
{
    OMX_ERRORTYPE omx_err;
    OmxPortBase_t *omx_port = pComponent->omx_port[nPortIndex];

    MI_OS_MutexLock(omx_port->omx_flush_mutex);
    omx_err = OmxComponentSendCmd(pComponent, OMX_CommandFlush, nPortIndex, NULL);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OmxComponentSendCmd", omx_err);
    omx_err = OmxComponentWaitCmdDone(pComponent, OMX_CommandFlush, nPortIndex, NULL);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OmxComponentWaitCmdDone", omx_err);
    MI_OS_MutexUnlock(omx_port->omx_flush_mutex);
    return omx_err;
}

OMX_ERRORTYPE OmxPortGetSize(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_U32 *pWidth, OMX_U32 *pHeight)
{
    OMX_PARAM_PORTDEFINITIONTYPE port_param;
    OMX_HANDLETYPE omx_handle = pComponent->omx_handle;
    OMX_ERRORTYPE omx_err;

    memset(&port_param, 0, sizeof(port_param));
    _setHeader(&port_param, sizeof(port_param));
    port_param.nPortIndex = nPortIndex;
    omx_err = OMX_GetParameter(omx_handle, OMX_IndexParamPortDefinition, &port_param);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_GetParameter", omx_err);
        return omx_err;
    }
    if (port_param.eDomain == OMX_PortDomainVideo)
    {
        *pWidth = port_param.format.video.nFrameWidth;
        *pHeight = port_param.format.video.nFrameHeight;
    }
    else if (port_param.eDomain == OMX_PortDomainImage)
    {
        *pWidth = port_param.format.image.nFrameWidth;
        *pHeight = port_param.format.image.nFrameHeight;
    }
    else
    {
        *pWidth = 0;
        *pHeight = 0;
    }
    return OMX_ErrorNone;
}

OMX_ERRORTYPE OmxPortGetOutputSize(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_U32 *pWidth, OMX_U32 *pHeight)
{
    OMX_FRAMESIZETYPE port_param;
    OMX_HANDLETYPE omx_handle = pComponent->omx_handle;
    OMX_ERRORTYPE omx_err;

    memset(&port_param, 0, sizeof(port_param));
    _setHeader(&port_param, sizeof(port_param));
    port_param.nPortIndex = nPortIndex;
    omx_err = OMX_GetConfig(omx_handle, OMX_IndexConfigCommonOutputSize, &port_param);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_GetConfig", omx_err);
        return omx_err;
    }
    *pWidth = port_param.nWidth;
    *pHeight = port_param.nHeight;
    return OMX_ErrorNone;
}

OMX_ERRORTYPE OmxPortSetOutputSize(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_U32 nWidth, OMX_U32 nHeight)
{
    OMX_ERRORTYPE eError;
    OMX_FRAMESIZETYPE port_param;

    memset(&port_param, 0, sizeof(port_param));
    _setHeader(&port_param, sizeof(port_param));
    port_param.nPortIndex = nPortIndex;
    port_param.nWidth = nWidth;
    port_param.nHeight = nHeight;
    eError = OMX_SetConfig(pComponent->omx_handle, OMX_IndexConfigCommonOutputSize, &port_param);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_OMX, " %s:%d %s error:%s\n", __func__, __LINE__, "OMX_SetConfig", OmxErrorToString(eError));
        return eError;
    }
    return eError;
}

OMX_ERRORTYPE OmxPortSetSize(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_U32 width, OMX_U32 height)
{
    OMX_PARAM_PORTDEFINITIONTYPE port_param;
    OMX_HANDLETYPE omx_handle = pComponent->omx_handle;
    OMX_ERRORTYPE omx_err;
    OMX_COLOR_FORMATTYPE eColorFormat;
    OMX_IMAGE_CODINGTYPE eCompressionFormat;

    memset(&port_param, 0, sizeof(port_param));
    _setHeader(&port_param, sizeof(port_param));
    port_param.nPortIndex = nPortIndex;
    omx_err = OMX_GetParameter(omx_handle, OMX_IndexParamPortDefinition, &port_param);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_GetParameter", omx_err);
        return omx_err;
    }
    if (port_param.eDomain == OMX_PortDomainVideo)
    {
        eColorFormat = port_param.format.video.eColorFormat;
        eCompressionFormat = (OMX_IMAGE_CODINGTYPE)port_param.format.video.eCompressionFormat;
    }
    else if (port_param.eDomain == OMX_PortDomainImage)
    {
        eColorFormat = port_param.format.image.eColorFormat;
        eCompressionFormat = port_param.format.image.eCompressionFormat;
    }
    else
    {
        eColorFormat = OMX_COLOR_FormatUnused;
        eCompressionFormat = OMX_IMAGE_CodingUnused;
    }
    omx_err = OmxPortSet(pComponent, nPortIndex, eColorFormat, eCompressionFormat, width, height, 0);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OmxPortSet", omx_err);
    return omx_err;
}

OMX_ERRORTYPE OmxPortGetOrgSize(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_U32 *pWidth, OMX_U32 *pHeight )
{
    *pWidth = pComponent->omx_port[nPortIndex]->org_width;
    *pHeight = pComponent->omx_port[nPortIndex]->org_height;
    return OMX_ErrorNone;
}

S32 OmxPortGetType(S32 componentType, S32 port)
{
    S32 type = 0;

    switch (port)
    {
    case 0:
        switch (componentType)
        {
        case OMX_COMPONENT_VSRC_CAMERA:
        case OMX_COMPONENT_VSRC_VCROP:
        case OMX_COMPONENT_VSRC_SHRINK:
            type = OMX_PORT_TYPE_GOP | OMX_PORT_TYPE_OUTPUT_SIZE | OMX_PORT_TYPE_SET_ISPL;
            break;
        case OMX_COMPONENT_VSRC_IVGA:
            type = OMX_PORT_TYPE_GOP | OMX_PORT_TYPE_OUTPUT_SIZE;
            break;
        }
        break;
    case 2:
        if (componentType == OMX_COMPONENT_VSRC_IVGA)
            type = OMX_PORT_TYPE_UNBIND | OMX_PORT_TYPE_IMAGE;
        else if (componentType == OMX_COMPONENT_VSRC_VCROP)
            type = OMX_PORT_TYPE_UNBIND;
        break;
    case 3:
        switch (componentType)
        {
        case OMX_COMPONENT_VSRC_CAMERA:
        case OMX_COMPONENT_VSRC_IVGA:
        case OMX_COMPONENT_VSRC_VCROP:
        case OMX_COMPONENT_VSRC_SHRINK:
            type = OMX_PORT_TYPE_RAW | OMX_PORT_TYPE_IMAGE;
            break;
        case OMX_COMPONENT_VSRC_VJPG:
        case OMX_COMPONENT_VSRC_CAMERA_VJPG:
            type = OMX_PORT_TYPE_OUTPUT_SIZE;
            break;
        }
        break;
    case 4:
        if (componentType == OMX_COMPONENT_VSRC_VCROP)
            type = OMX_PORT_TYPE_RAW | OMX_PORT_TYPE_IMAGE;
        else if (componentType == OMX_COMPONENT_VSRC_SHRINK)
            type = OMX_PORT_TYPE_IMAGE;
        break;
    }
    if (componentType == OMX_COMPONENT_VENC_JPEG || componentType == OMX_COMPONENT_VSPL_IMAGE)
        type |= OMX_PORT_TYPE_IMAGE;
    if (componentType == OMX_COMPONENT_VSPL_VIDEO || componentType == OMX_COMPONENT_VSPL_IMAGE)
        type |= OMX_PORT_TYPE_UNBIND;
    return type;
}

OMX_ERRORTYPE OmxPortGetDomain(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_PORTDOMAINTYPE *pDomain)
{
    if (OmxPortGetType(pComponent->omx_type, nPortIndex) & OMX_PORT_TYPE_IMAGE)
        *pDomain = OMX_PortDomainImage;
    else
        *pDomain = OMX_PortDomainVideo;
    return OMX_ErrorNone;
}

OMX_U32 OmxPortGetDefaultBufferCount(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex)
{
    OMX_U32 nBufferCount;
    S32 comType = OmxPortGetType(pComponent->omx_type, nPortIndex);

    if (comType & OMX_PORT_TYPE_IMAGE)
        nBufferCount = 1;
    else if (comType & OMX_PORT_TYPE_OUTPUT_SIZE)
        nBufferCount = _MI_OS_GetProp_U32("mi.vi.bufcnt", 3);
    else
        nBufferCount = _MI_OS_GetProp_U32("mi.vi.sub.bufcnt", 3);
    if (pComponent->omx_type == OMX_COMPONENT_VENC_H264 || pComponent->omx_type == OMX_COMPONENT_VENC_H265 || pComponent->omx_type == OMX_COMPONENT_VENC_MJPEG)
        nBufferCount = _MI_OS_GetProp_U32("mi.venc.bufcnt", 3);
    LOG_DEBUG(DBG_MODULE_OMX, "%s port %lu set BufferCount %lu\n", OmxComponentGetName(pComponent), nPortIndex, nBufferCount);
    return nBufferCount;
}

OMX_ERRORTYPE OmxPortSetBufferCount(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_U32 nBufferCount)
{
    OMX_PARAM_PORTDEFINITIONTYPE port_param;
    OMX_HANDLETYPE omx_handle = pComponent->omx_handle;
    OMX_ERRORTYPE omx_err;

    memset(&port_param, 0, sizeof(port_param));
    _setHeader(&port_param, sizeof(port_param));
    port_param.nPortIndex = nPortIndex;
    omx_err = OMX_GetParameter(omx_handle, OMX_IndexParamPortDefinition, &port_param);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_GetParameter", omx_err);
        return omx_err;
    }
    if (nBufferCount >= port_param.nBufferCountMin)
        port_param.nBufferCountActual = nBufferCount;
    else
    {
        port_param.nBufferCountActual = port_param.nBufferCountMin;
        LOG_ERROR(DBG_MODULE_OMX, "Set PortIndex <%d> OutputBufCount <%d> fail,replace of nBufferCountMin <%d>\n", (int)nPortIndex, (int)nBufferCount, (int)port_param.nBufferCountMin);
    }
    omx_err = OMX_SetParameter(omx_handle, OMX_IndexParamPortDefinition, &port_param);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OMX_GetParameter", omx_err);
    return omx_err;
}

OMX_U32 OmxPortGetBufferCount(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex)
{
    OMX_PARAM_PORTDEFINITIONTYPE port_param;
    OMX_HANDLETYPE omx_handle = pComponent->omx_handle;
    OMX_ERRORTYPE omx_err;

    memset(&port_param, 0, sizeof(port_param));
    _setHeader(&port_param, sizeof(port_param));
    port_param.nPortIndex = nPortIndex;
    omx_err = OMX_GetParameter(omx_handle, OMX_IndexParamPortDefinition, &port_param);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_GetParameter", omx_err);
        return omx_err;
    }
    return port_param.nBufferCountActual;
}

OMX_U32 OmxPortGetBufferSize(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex)
{
    OMX_PARAM_PORTDEFINITIONTYPE port_param;
    OMX_HANDLETYPE omx_handle = pComponent->omx_handle;
    OMX_ERRORTYPE omx_err;

    memset(&port_param, 0, sizeof(port_param));
    _setHeader(&port_param, sizeof(port_param));
    port_param.nPortIndex = nPortIndex;
    omx_err = OMX_GetParameter(omx_handle, OMX_IndexParamPortDefinition, &port_param);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_GetParameter", omx_err);
        return omx_err;
    }
    return port_param.nBufferSize;
}

OMX_COLOR_FORMATTYPE OmxPortGetColorFormat(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex)
{
    OMX_PARAM_PORTDEFINITIONTYPE port_param;
    OMX_HANDLETYPE omx_handle = pComponent->omx_handle;
    OMX_ERRORTYPE omx_err;

    memset(&port_param, 0, sizeof(port_param));
    _setHeader(&port_param, sizeof(port_param));
    port_param.nPortIndex = nPortIndex;
    omx_err = OMX_GetParameter(omx_handle, OMX_IndexParamPortDefinition, &port_param);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_GetParameter", omx_err);
        return (OMX_COLOR_FORMATTYPE)omx_err;
    }
    if (port_param.eDomain == OMX_PortDomainVideo)
        return port_param.format.video.eColorFormat;
    if (port_param.eDomain == OMX_PortDomainImage)
        return port_param.format.image.eColorFormat;
    return OMX_COLOR_FormatUnused;
}

OMX_U32 OmxPortGetBufferAddrOffset(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex)
{
    OMX_PARAM_PORTDEFINITIONTYPE port_param;
    OMX_HANDLETYPE omx_handle = pComponent->omx_handle;
    OMX_ERRORTYPE omx_err;

    memset(&port_param, 0, sizeof(port_param));
    _setHeader(&port_param, sizeof(port_param));
    port_param.nPortIndex = nPortIndex;
    omx_err = OMX_GetParameter(omx_handle, OMX_IndexParamPortDefinition, &port_param);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_GetParameter", omx_err);
        return omx_err;
    }
    if (port_param.eDomain == OMX_PortDomainVideo || port_param.eDomain == OMX_PortDomainImage)
        return port_param.nBufferAddrOffset / pComponent->omx_port[nPortIndex]->org_width;
    return 0;
}

OMX_ERRORTYPE OmxPortSetChannel(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_U32 nChannel)
{
    pComponent->omx_port[nPortIndex]->channel = nChannel;
    return OMX_ErrorNone;
}

OMX_U32 OmxPortGetChannel(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex)
{
    return pComponent->omx_port[nPortIndex]->channel;
}

OMX_ERRORTYPE OmxPortStartBuffer(OmxComponentBase_t *pComponent, OMX_U32 nPort)
{
    pComponent->omx_port[nPort]->omx_buffer_begin = OMX_TRUE;
    return OMX_ErrorNone;
}

OMX_ERRORTYPE OmxPortStopBuffer(OmxComponentBase_t *pComponent, OMX_U32 nPort)
{
    pComponent->omx_port[nPort]->omx_buffer_begin = OMX_FALSE;
    return OMX_ErrorNone;
}

OMX_ERRORTYPE OmxPortWaitBufferBack(OmxComponentBase_t *pComponent, OMX_U32 nPort)
{
    OMX_PARAM_PORTDEFINITIONTYPE omx_port_param;
    OMX_ERRORTYPE omx_err;
    OmxFrame_t *omx_frame;
    OmxPortBase_t *omx_port;
    OMX_U32 wait_count;

    memset(&omx_port_param, 0, sizeof(omx_port_param));
    _setHeader(&omx_port_param, sizeof(omx_port_param));
    omx_port_param.nPortIndex = nPort;
    omx_err = OMX_GetParameter(pComponent->omx_handle, OMX_IndexParamPortDefinition, &omx_port_param);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_GetParameter", omx_err);
        return omx_err;
    }
    omx_port = pComponent->omx_port[nPort];
    if (omx_port_param.eDir == OMX_DirInput)
    {
        while ((omx_frame = OmxFrameQueueDequeue(omx_port->frame_queue)) != NULL)
        {
            omx_frame->buffer_info->nFilledLen = 0;
            omx_err = OMX_EmptyThisBuffer(omx_frame->omx_component->omx_handle, omx_frame->buffer_info);
            if (omx_err != OMX_ErrorNone)
                LOG_OMX_CALL("OMX_EmptyThisBuffer", omx_err);
            LOG_INFO(DBG_MODULE_OMX, "%s EmptyBuffer[%p] for nPort:%lu \n", OmxComponentGetName(pComponent), omx_frame->buffer_info, nPort);
        }
    }
    else
    {
        for (wait_count = 25; wait_count > 0; wait_count--)
        {
            if (omx_port->buffer_num <= OmxFrameQueueSize(omx_port->frame_queue))
            {
                LOG_INFO(DBG_MODULE_OMX, "%s nPort:%lu %s Success\n", OmxComponentGetName(pComponent), nPort, __func__);
                break;
            }
            LOG_INFO(DBG_MODULE_OMX, "%s: port[%lu] wait all buffer back [%lu](%lu)\n", OmxComponentGetName(pComponent), nPort, omx_port->buffer_num, OmxFrameQueueSize(omx_port->frame_queue));
            usleep(40000);
        }
        if (omx_port->buffer_num > OmxFrameQueueSize(omx_port->frame_queue))
            OmxFrameQueuePrinf(omx_port->frame_queue);
    }
    return omx_err;
}

OMX_ERRORTYPE OmxPortFreeBuffer(OmxComponentBase_t *pComponent, OMX_U32 nPort, OMX_BOOL bWait)
{
    OMX_HANDLETYPE omx_handle = pComponent->omx_handle;
    OMX_ERRORTYPE omx_err;
    OMX_U32 buffer_index;
    OmxPortBase_t *port = pComponent->omx_port[nPort];
    OMX_BUFFERHEADERTYPE *pLast = NULL;

    LOG_INFO(DBG_MODULE_OMX, "%s %s for nPort:%lu buffer_num:%lu\n", OmxComponentGetName(pComponent), __func__, nPort, port->buffer_num);
    if (port->frame_queue == NULL || port->buffer_head == NULL)
    {
        LOG_INFO(DBG_MODULE_OMX, "%s nPort:%lu frame_queue or buffer_head is NULL\n", OmxComponentGetName(pComponent), nPort);
        return OMX_ErrorBadParameter;
    }
    omx_err = OmxComponentSendCmd(pComponent, OMX_CommandPortDisable, nPort, NULL);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OMX_SendCommand", omx_err);
    omx_err = OmxPortWaitBufferBack(pComponent, nPort);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OmxPortWaitBufferBack", omx_err);
    MI_OS_MutexLock(port->omx_buffer_mutex);
    MI_OS_CondSignal(port->omx_buffer_cond);
    MI_OS_MutexLock(port->omx_flush_mutex);
    for (buffer_index = 0; buffer_index < port->buffer_num; buffer_index++)
    {
        /* after a failed allocation the header before is in the list again */
        if (buffer_index == 0 || port->buffer_head[buffer_index] != pLast)
        {
            pLast = port->buffer_head[buffer_index];
            omx_err = OMX_FreeBuffer(omx_handle, nPort, pLast);
            if (omx_err != OMX_ErrorNone)
                LOG_OMX_CALL("OMX_FreeBuffer", omx_err);
        }
        port->buffer_head[buffer_index] = NULL;
    }
    free(port->buffer_head);
    port->buffer_head = NULL;
    MI_OS_MutexUnlock(port->omx_flush_mutex);
    OmxFrameQueueDeInit(port->frame_queue);
    free(port->frame_queue);
    port->frame_queue = NULL;
    MI_OS_MutexUnlock(port->omx_buffer_mutex);
    omx_err = OmxComponentWaitCmdDone(pComponent, OMX_CommandPortDisable, nPort, NULL);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OmxComponentWaitCmdDone", omx_err);
    LOG_INFO(DBG_MODULE_OMX, "%s %s for nPort:%lu done!\n", OmxComponentGetName(pComponent), __func__, nPort);
    return omx_err;
}

/* the list of buffers and the frame queue of a port: both or none */
static OMX_ERRORTYPE _AllocPortLists(OMX_U32 nBufferCount, OMX_BUFFERHEADERTYPE ***ppHead, OmxFrameQueue_t **ppQueue)
{
    *ppHead = calloc(nBufferCount, sizeof(OMX_BUFFERHEADERTYPE *));
    *ppQueue = calloc(1, sizeof(OmxFrameQueue_t));
    if (*ppHead != NULL && *ppQueue != NULL && OmxFrameQueueInit(*ppQueue) == OMX_ErrorNone)
        return OMX_ErrorNone;
    free(*ppHead);
    free(*ppQueue);
    return OMX_ErrorInsufficientResources;
}

OMX_ERRORTYPE OmxPortAllocBuffer(OmxComponentBase_t *pComponent, OMX_U32 nPort)
{
    OMX_BUFFERHEADERTYPE **pHead;
    OmxFrameQueue_t *pQueue;
    OMX_HANDLETYPE omx_handle = pComponent->omx_handle;
    OMX_BUFFERHEADERTYPE *pBufferHdr = NULL;
    OMX_ERRORTYPE omx_err;
    OMX_U32 buffer_index;
    OMX_PARAM_PORTDEFINITIONTYPE pPortDef;
    OmxPortBase_t *port = pComponent->omx_port[nPort];

    LOG_DEBUG(DBG_MODULE_OMX, "%s %s for nPort:%lu\n", OmxComponentGetName(pComponent), __func__, nPort);
    memset(&pPortDef, 0, sizeof(pPortDef));
    _setHeader(&pPortDef, sizeof(pPortDef));
    pPortDef.nPortIndex = nPort;
    omx_err = OMX_GetParameter(omx_handle, OMX_IndexParamPortDefinition, &pPortDef);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_GetParameter", omx_err);
        return omx_err;
    }
    CHECK_TYPE(port->frame_queue == NULL, OMX_ErrorBadParameter);
    omx_err = _AllocPortLists(pPortDef.nBufferCountActual, &pHead, &pQueue);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("_AllocPortLists", omx_err);
        return omx_err;
    }
    omx_err = OmxComponentSendCmd(pComponent, OMX_CommandPortEnable, nPort, NULL);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OMX_SendCommand", omx_err);
    MI_OS_MutexLock(port->omx_buffer_mutex);
    port->buffer_num = pPortDef.nBufferCountActual;
    port->buffer_head = pHead;
    for (buffer_index = 0; buffer_index < port->buffer_num; buffer_index++)
    {
        omx_err = OMX_AllocateBuffer(omx_handle, &pBufferHdr, pPortDef.nPortIndex, NULL, pPortDef.nBufferSize);
        LOG_INFO(DBG_MODULE_OMX, "%s port:%lu OMX_AllocateBuffer: pBufferHdr[%lu]:%p, nBufferSize:0x%lx\n", OmxComponentGetName(pComponent), nPort, buffer_index, pBufferHdr, pPortDef.nBufferSize);
        port->buffer_head[buffer_index] = pBufferHdr;
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_CALL("OMX_AllocateBuffer", omx_err);
    }
    port->frame_queue = pQueue;
    MI_OS_MutexUnlock(port->omx_buffer_mutex);
    omx_err = OmxComponentWaitCmdDone(pComponent, OMX_CommandPortEnable, nPort, NULL);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OmxComponentWaitCmdDone", omx_err);
    return omx_err;
}

OMX_ERRORTYPE OmxPortAddTunnelBuffer(OmxComponentBase_t *pComponent, OMX_U32 nPort, OMX_BUFFERHEADERTYPE *pBufferHeader)
{
    OmxPortBase_t *omx_port = pComponent->omx_port[nPort];
    OMX_U32 nBufferCountActual = OmxPortGetBufferCount(pComponent, nPort);

    if (omx_port->buffer_head == NULL && omx_port->buffer_num == 0)
    {
        omx_port->buffer_head = malloc(nBufferCountActual * sizeof(OMX_BUFFERHEADERTYPE *));
        memset(omx_port->buffer_head, 0, nBufferCountActual * sizeof(OMX_BUFFERHEADERTYPE *));
    }
    if (omx_port->buffer_num >= nBufferCountActual)
        return OMX_ErrorOverflow;
    omx_port->buffer_head[omx_port->buffer_num++] = pBufferHeader;
    return omx_port->buffer_num == nBufferCountActual ? OMX_ErrorNone : OMX_ErrorNotReady;
}

OMX_ERRORTYPE OmxPortUseBuffer(OmxComponentBase_t *pComponent, OMX_U32 nPort, OMX_BUFFERHEADERTYPE **ppBufferHeader, OMX_U32 nBufferCount)
{
    OMX_ERRORTYPE omx_err;
    OMX_U32 buffer_index;
    OMX_BUFFERHEADERTYPE *pBufferHeader;
    OMX_BUFFERHEADERTYPE *pNewBufferHeader = NULL;
    OMX_BUFFERHEADERTYPE **pHead;
    OmxFrameQueue_t *pQueue;
    OmxPortBase_t *omx_port = pComponent->omx_port[nPort];
    OmxFrame_t omx_frame;

    LOG_DEBUG(DBG_MODULE_OMX, "%s:%d %s port:%lu count:%lu\n", __func__, __LINE__, OmxComponentGetName(pComponent), nPort, nBufferCount);
    if (OmxPortIsEnable(pComponent, nPort) == OMX_TRUE)
    {
        LOG_INFO(DBG_MODULE_OMX, "%s:%d %s port:%lu is enable,cann't tunnel in executing state\n", __func__, __LINE__, OmxComponentGetName(pComponent), nPort);
        return OMX_ErrorInvalidState;
    }
    CHECK_TYPE(omx_port->frame_queue == NULL, OMX_ErrorBadParameter);
    omx_err = _AllocPortLists(nBufferCount, &pHead, &pQueue);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("_AllocPortLists", omx_err);
        return omx_err;
    }
    MI_OS_MutexLock(omx_port->omx_buffer_mutex);
    omx_port->buffer_num = nBufferCount;
    omx_port->buffer_head = pHead;
    omx_port->frame_queue = pQueue;
    omx_err = OmxComponentSendCmd(pComponent, OMX_CommandPortEnable, nPort, NULL);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OMX_SendCommand", omx_err);
    for (buffer_index = 0; buffer_index < nBufferCount; buffer_index++)
    {
        pBufferHeader = ppBufferHeader[buffer_index];
        LOG_INFO(DBG_MODULE_OMX, "%s:%d %p %lu %lu\n", __func__, __LINE__, pBufferHeader->pBuffer, pBufferHeader->nAllocLen, pBufferHeader->nFilledLen);
        omx_err = OMX_UseBuffer(pComponent->omx_handle, &pNewBufferHeader, 0, pBufferHeader->pAppPrivate, pBufferHeader->nAllocLen, pBufferHeader->pBuffer);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_CALL("OMX_UseBuffer", omx_err);
            if (pNewBufferHeader == NULL)
                continue;
        }
        omx_port->buffer_head[buffer_index] = pNewBufferHeader;
        omx_frame.buffer_info = pNewBufferHeader;
        omx_frame.omx_component = pComponent;
        omx_err = OmxFrameQueueEnqueue(omx_port->frame_queue, &omx_frame);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_CALL("OmxFrameQueueEnqueue", omx_err);
        LOG_DEBUG(DBG_MODULE_OMX, "%s:%d pNewBufferHeader = %p pNewBuffer = %p\n", __func__, __LINE__, pNewBufferHeader, pNewBufferHeader->pBuffer);
    }
    MI_OS_MutexUnlock(omx_port->omx_buffer_mutex);
    omx_err = OmxComponentWaitCmdDone(pComponent, OMX_CommandPortEnable, nPort, NULL);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OmxComponentWaitCmdDone", omx_err);
    return omx_err;
}

OMX_ERRORTYPE OmxPortFillBuffers(OmxComponentBase_t *pComponent, OMX_U32 nPort, OMX_U32 *pFillNum)
{
    OMX_ERRORTYPE omx_err = OMX_ErrorNone;
    OMX_U32 buffer_index;
    OMX_HANDLETYPE omx_handle = pComponent->omx_handle;
    OmxPortBase_t *port = pComponent->omx_port[nPort];

    for (buffer_index = 0; buffer_index < port->buffer_num; buffer_index++)
    {
        if (port->buffer_head == NULL || port->buffer_head[buffer_index] == NULL)
            break;
        LOG_DEBUG(DBG_MODULE_OMX, "%s port:%lu OMX_FillThisBuffer: pBufferHdr[%lu]:%p\n", OmxComponentGetName(pComponent), nPort, buffer_index, port->buffer_head[buffer_index]);
        port->buffer_head[buffer_index]->nFilledLen = 0;
        omx_err = OMX_FillThisBuffer(omx_handle, port->buffer_head[buffer_index]);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_CALL("OMX_FillThisBuffer", omx_err);
            break;
        }
    }
    *pFillNum = port->buffer_num;
    return omx_err;
}

OMX_ERRORTYPE OmxPortWaitFrame(OmxComponentBase_t *pComponent, OMX_U32 nPort, OMX_S32 milliSec, OMX_U32 count)
{
    OmxPortBase_t *omx_port = pComponent->omx_port[nPort];
    MI_RET mi_err;

    MI_OS_MutexLock(omx_port->omx_buffer_mutex);
    while (OmxFrameQueueSize(omx_port->frame_queue) < count)
    {
        if (milliSec == 0)
            break;
        mi_err = MI_OS_CondTimedwait(omx_port->omx_buffer_cond, omx_port->omx_buffer_mutex, milliSec);
        if (mi_err != MI_RET_SUCCESS || omx_port->frame_queue == NULL)
        {
            milliSec = 0;
            break;
        }
    }
    if (milliSec == 0)
    {
        MI_OS_MutexUnlock(omx_port->omx_buffer_mutex);
        return OMX_ErrorTimeout;
    }
    MI_OS_MutexUnlock(omx_port->omx_buffer_mutex);
    return OMX_ErrorNone;
}

OmxFrame_t *OmxPortGetFrame(OmxComponentBase_t *pComponent, OMX_U32 nPort, OMX_S32 milliSec)
{
    OmxFrame_t *omx_frame;
    OmxPortBase_t *omx_port = pComponent->omx_port[nPort];
    MI_RET mi_err;

    MI_OS_MutexLock(omx_port->omx_buffer_mutex);
    while ((omx_frame = OmxFrameQueueDequeue(omx_port->frame_queue)) == NULL && milliSec != 0)
    {
        mi_err = MI_OS_CondTimedwait(omx_port->omx_buffer_cond, omx_port->omx_buffer_mutex, milliSec);
        if (mi_err != MI_RET_SUCCESS || omx_port->frame_queue == NULL)
            break;
    }
    MI_OS_MutexUnlock(omx_port->omx_buffer_mutex);
    return omx_frame;
}

OMX_ERRORTYPE OmxPortPutFrame(OmxComponentBase_t *pComponent, OMX_U32 nPort, OmxFrame_t *pFrame)
{
    OMX_ERRORTYPE omx_err;
    OmxPortBase_t *omx_port = pComponent->omx_port[nPort];

    MI_OS_MutexLock(omx_port->omx_buffer_mutex);
    omx_err = OmxFrameQueueEnqueue(omx_port->frame_queue, pFrame);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OmxFrameQueueEnqueue", omx_err);
    MI_OS_MutexUnlock(omx_port->omx_buffer_mutex);
    return omx_err;
}

OMX_S32 OmxPortGetFd(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex)
{
    if (pComponent != NULL && pComponent->omx_port[nPortIndex] != NULL)
        return pComponent->omx_port[nPortIndex]->streamFd[0];
    return -1;
}

/* buffer size in percent of the pixels */
OMX_U32 OmxPortGetBufferRatio(OMX_PORTDOMAINTYPE domain, OMX_COLOR_FORMATTYPE eColorFormat, OMX_S32 eCompressionFormat, U32 size)
{
    OMX_U32 nBufferRatio;
    S32 i;

    if (domain != OMX_PortDomainVideo && domain != OMX_PortDomainImage)
        return 0;
    if (eCompressionFormat == OMX_VIDEO_CodingUnused)
        return eColorFormat == OMX_COLOR_FormatYUV420SemiPlanar ? 150 : 200;
    if (domain == OMX_PortDomainImage || eCompressionFormat == OMX_VIDEO_CodingMJPEG)
        return _MI_OS_GetProp_U32("mi.venc.img.bufratio", 50);
    for (i = 0; i < 6; i++)
    {
        if (size >= g_vencRatio[i].minSize && size < g_vencRatio[i].maxSize)
        {
            nBufferRatio = _MI_OS_GetProp_U32(g_vencRatio[i].pProp, 0);
            if (nBufferRatio != 0)
                return nBufferRatio;
            break;
        }
    }
    return _MI_OS_GetProp_U32("mi.venc.bufratio", 50);
}

OMX_U32 OmxCalculateBufSize(OMX_U32 nWidth, OMX_U32 nHeight, OMX_COLOR_FORMATTYPE eColorFormat, OMX_VIDEO_CODINGTYPE eCompressionFormat, OMX_U32 nBufferRatio, OMX_U32 nOffset, OMX_U32 n32Alined)
{
    OMX_U32 bufSize;
    OMX_U32 vgaBufSize;
    OMX_U32 width = nWidth;
    OMX_U32 height = nHeight;

    if (eColorFormat == OMX_COLOR_FormatMstarSensor16bitRaw || eColorFormat == OMX_COLOR_FormatMstarSensor16bitYC)
        return _MI_VI_GetIspBufSize(eColorFormat);
    if (n32Alined)
    {
        width = ALIGN_UP(nWidth, 32);
        height = ALIGN_UP(nHeight, 32);
    }
    /* a small stream gets 75%, but not more than a VGA stream has */
    if (eCompressionFormat != OMX_VIDEO_CodingUnused && eCompressionFormat != OMX_VIDEO_CodingMJPEG && nWidth * nHeight < 640 * 480 && nBufferRatio < 75)
    {
        vgaBufSize = ALIGN_UP(640 * (480 + nOffset) * nBufferRatio / 100, 256);
        bufSize = ALIGN_UP(width * (height + nOffset) * 75 / 100, 256);
        return bufSize < vgaBufSize ? bufSize : vgaBufSize;
    }
    return ALIGN_UP(width * (height + nOffset) * nBufferRatio / 100, 256);
}

OMX_ERRORTYPE OmxPortSet(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_COLOR_FORMATTYPE eColorFormat, OMX_IMAGE_CODINGTYPE eCompressionFormat, OMX_U32 nWidth, OMX_U32 nHeight, OMX_U32 nDepth)
{
    OMX_PORTDOMAINTYPE eDomain = OMX_PortDomainOther;
    OMX_ERRORTYPE omx_err;
    OMX_PARAM_PORTDEFINITIONTYPE port_param;
    OMX_U32 nBufferRatio;
    OMX_U32 nBufferCount;

    LOG_DEBUG(DBG_MODULE_OMX, "%s %25s port:%lu In\n", __func__, OmxComponentGetName(pComponent), nPortIndex);
    if (pComponent->omx_port == NULL || nPortIndex >= pComponent->port_num)
        return OMX_ErrorInvalidComponent;
    omx_err = OmxPortGetDomain(pComponent, nPortIndex, &eDomain);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OmxPortGetDomain", omx_err);
    memset(&port_param, 0, sizeof(port_param));
    _setHeader(&port_param, sizeof(port_param));
    port_param.nPortIndex = nPortIndex;
    port_param.eDomain = eDomain;
    if (eDomain == OMX_PortDomainVideo)
    {
        port_param.format.video.nFrameWidth = nWidth;
        port_param.format.video.nFrameHeight = nHeight;
        port_param.format.video.eColorFormat = eColorFormat;
    }
    else if (eDomain == OMX_PortDomainImage)
    {
        port_param.format.image.nFrameWidth = nWidth;
        port_param.format.image.nFrameHeight = nHeight;
        port_param.format.image.eColorFormat = eColorFormat;
    }
    else
    {
        fprintf(stderr, "Enter %s line: %d\n", __func__, __LINE__);
        return OMX_ErrorBadParameter;
    }
    omx_err = OMX_GetParameter(pComponent->omx_handle, OMX_IndexParamPortDefinition, &port_param);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OMX_GetParameter", omx_err);
    port_param.nPortIndex = nPortIndex;
    port_param.eDomain = eDomain;
    if (eDomain == OMX_PortDomainVideo)
    {
        port_param.format.video.nFrameWidth = nWidth;
        port_param.format.video.nFrameHeight = nHeight;
        port_param.format.video.eCompressionFormat = (OMX_VIDEO_CODINGTYPE)eCompressionFormat;
        port_param.format.video.eColorFormat = eColorFormat;
    }
    else if (eDomain == OMX_PortDomainImage)
    {
        port_param.format.image.nFrameWidth = nWidth;
        port_param.format.image.nFrameHeight = nHeight;
        port_param.format.image.eCompressionFormat = eCompressionFormat;
        port_param.format.image.eColorFormat = eColorFormat;
    }
    port_param.nBufferAlignment = 0;
    port_param.nBufferAddrOffset = 0;
    nBufferCount = nDepth ? nDepth : OmxPortGetDefaultBufferCount(pComponent, nPortIndex);
    LOG_DEBUG(DBG_MODULE_OMX, "OmxPortGetDefaultBufferCount <%u>, pComponent->omx_type <%d>, nPortIndex <%u>\n", (U32)nBufferCount, pComponent->omx_type, (U32)nPortIndex);
    if (nBufferCount >= port_param.nBufferCountMin)
        port_param.nBufferCountActual = nBufferCount;
    else
    {
        port_param.nBufferCountActual = port_param.nBufferCountMin;
        LOG_WARNING(DBG_MODULE_OMX, "Set PortIndex <%d> OutputBufCount <%d> fail,replace of nBufferCountMin <%d>\n", (int)nPortIndex, (int)nBufferCount, (int)port_param.nBufferCountMin);
    }
    nBufferRatio = OmxPortGetBufferRatio(port_param.eDomain, eColorFormat, eCompressionFormat, nWidth * nHeight);
    port_param.nBufferSize = OmxCalculateBufSize(nWidth, nHeight, eColorFormat, (OMX_VIDEO_CODINGTYPE)eCompressionFormat, nBufferRatio, 0, 1);
    if (pComponent->omx_type == OMX_COMPONENT_VENC_JPEG && nPortIndex == 1 && _MI_SYS_IsIspDebug_Enable())
        port_param.nBufferSize += ISP_DEBUG_SIZE;
    LOG_INFO(DBG_MODULE_OMX, "%25s port:%lu %s %4lux%4lu %16s %5s count:%lu size:0x%06lx\n", OmxComponentGetName(pComponent), port_param.nPortIndex, OmxDomainToString(port_param.eDomain), nWidth, nHeight, OmxColorFormatToString(eColorFormat), OmxCodingTypeToString(eCompressionFormat), port_param.nBufferCountActual, port_param.nBufferSize);
    pComponent->omx_port[nPortIndex]->org_width = nWidth;
    pComponent->omx_port[nPortIndex]->org_height = nHeight;
    omx_err = OMX_SetParameter(pComponent->omx_handle, OMX_IndexParamPortDefinition, &port_param);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OMX_SetParameter", omx_err);
    return omx_err;
}

OMX_ERRORTYPE OmxPortSetBuffer(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_U32 nOffset, OMX_U32 nBufferCount)
{
    OMX_HANDLETYPE omx_handle = pComponent->omx_handle;
    OMX_PARAM_PORTDEFINITIONTYPE port_param;
    OMX_ERRORTYPE omx_err;
    OMX_U32 nWidth = 0;
    OMX_U32 nHeight = 0;
    OMX_U32 nBufferAddrOffset = 0;
    OMX_COLOR_FORMATTYPE eColorFormat = OMX_COLOR_FormatUnused;
    OMX_S32 eCompressionFormat = 0;
    OMX_U32 nBufferRatio;

    LOG_DEBUG(DBG_MODULE_OMX, "%s %s %lu nOffset:%lu nBufferCount:%lu\n", __func__, OmxComponentGetName(pComponent), nPortIndex, nOffset, nBufferCount);
    memset(&port_param, 0, sizeof(port_param));
    _setHeader(&port_param, sizeof(port_param));
    port_param.nPortIndex = nPortIndex;
    omx_err = OMX_GetParameter(omx_handle, OMX_IndexParamPortDefinition, &port_param);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_GetParameter", omx_err);
        return omx_err;
    }
    if (port_param.eDomain == OMX_PortDomainVideo)
    {
        nWidth = port_param.format.video.nFrameWidth;
        nHeight = port_param.format.video.nFrameHeight;
        eColorFormat = port_param.format.video.eColorFormat;
        eCompressionFormat = port_param.format.video.eCompressionFormat;
        nBufferAddrOffset = ALIGN_UP(nWidth * nOffset, 256);
    }
    else if (port_param.eDomain == OMX_PortDomainImage)
    {
        nWidth = port_param.format.image.nFrameWidth;
        nHeight = port_param.format.image.nFrameHeight;
        eColorFormat = port_param.format.image.eColorFormat;
        eCompressionFormat = port_param.format.image.eCompressionFormat;
        nBufferAddrOffset = ALIGN_UP(nWidth * nOffset, 256);
    }
    nBufferRatio = OmxPortGetBufferRatio(port_param.eDomain, eColorFormat, eCompressionFormat, nWidth * nHeight);
    if (nBufferCount == 0)
        nBufferCount = port_param.nBufferCountActual;
    if (nBufferCount >= port_param.nBufferCountMin)
        port_param.nBufferCountActual = nBufferCount;
    else
    {
        LOG_ERROR(DBG_MODULE_OMX, "Set PortIndex <%d> OutputBufCount <%d> fail,replace of nBufferCountMin <%d>\n", (int)nPortIndex, (int)nBufferCount, (int)port_param.nBufferCountMin);
        port_param.nBufferCountActual = port_param.nBufferCountMin;
    }
    port_param.nBufferAddrOffset = nBufferAddrOffset;
    port_param.nBufferSize = OmxCalculateBufSize(nWidth, nHeight, eColorFormat, eCompressionFormat, nBufferRatio, nOffset, 1);
    if (port_param.eDomain == OMX_PortDomainImage && eCompressionFormat == OMX_IMAGE_CodingJPEG && _MI_SYS_IsIspDebug_Enable())
        port_param.nBufferSize += ISP_DEBUG_SIZE;
    omx_err = OMX_SetParameter(omx_handle, OMX_IndexParamPortDefinition, &port_param);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_SetParameter", omx_err);
        return omx_err;
    }
    if (port_param.eDomain == OMX_PortDomainVideo)
        LOG_INFO(DBG_MODULE_OMX, "%25s port:%lu %s %4lux%4lu %16s %5s bitrate:%8lu count:%lu size:0x%06lx offset:%3lu\n", OmxComponentGetName(pComponent), nPortIndex, OmxDomainToString(port_param.eDomain), nWidth, nHeight, OmxColorFormatToString(eColorFormat), OmxCodingTypeToString(eCompressionFormat), port_param.format.video.nBitrate, port_param.nBufferCountActual, port_param.nBufferSize, port_param.nBufferAddrOffset / nWidth);
    else if (port_param.eDomain == OMX_PortDomainImage)
        LOG_INFO(DBG_MODULE_OMX, "%25s port:%lu %s %4lux%4lu %16s %5s count:%lu size:0x%06lx offset:%3lu\n", OmxComponentGetName(pComponent), nPortIndex, OmxDomainToString(port_param.eDomain), nWidth, nHeight, OmxColorFormatToString(eColorFormat), OmxCodingTypeToString(eCompressionFormat), port_param.nBufferCountActual, port_param.nBufferSize, port_param.nBufferAddrOffset / nWidth);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE OmxPortInitGOP(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_U32 nWidth, OMX_U32 nHeight, OMX_U32 nStretch)
{
    OMX_ERRORTYPE omx_err;
    OMX_CONFIG_GOP omxGopConfig;
    struct fb_var_screeninfo VScreenInfo;
    FB_GOP_COLORKEY_INDEX_CONFIG gopColorKeyIndexConfig;
    FB_GOP_RESOLUTION_STRETCH_H_CONFIG gopStretchConfig;
    U8 index;

    LOG_INFO(DBG_MODULE_OMX, "%s %lu %s nWidth:%lu nHeight:%lu\n", OmxComponentGetName(pComponent), nPortIndex, __func__, nWidth, nHeight);
    memset(&omxGopConfig, 0, sizeof(omxGopConfig));
    _setHeader(&omxGopConfig, sizeof(omxGopConfig));
    omxGopConfig.nPortIndex = nPortIndex;
    VScreenInfo.xres = nWidth;
    VScreenInfo.yres = nHeight;
    omxGopConfig.hVScreenInfo = &VScreenInfo;
    gopColorKeyIndexConfig.bEn = OMX_TRUE;
    gopColorKeyIndexConfig.ColorKeyIndex = COLORKEY_INDEX;
    omxGopConfig.hColorKeyIndexConfig = &gopColorKeyIndexConfig;
    omxGopConfig.InvColorThreshold = 128;
    if (nStretch != 0)
    {
        gopStretchConfig.enStretchH_Ratio = nStretch;
        gopStretchConfig.enBufferNum = FB_SINGLE_BUFFER;
        gopStretchConfig.u32Width = nWidth / nStretch;
        gopStretchConfig.u32Height = nHeight;
        gopStretchConfig.u32DisplayWidth = nWidth;
        gopStretchConfig.u32DisplayHeight = nHeight;
        omxGopConfig.bStretchMode = OMX_TRUE;
        omxGopConfig.hStretchConfig = &gopStretchConfig;
        LOG_INFO(DBG_MODULE_OMX, "%s %lu %s nWidth:%lu nHeight:%lu enStretchH_Ratio:%u enBufferNum:%u\n", OmxComponentGetName(pComponent), nPortIndex, __func__, (OMX_U32)gopStretchConfig.u32Width, (OMX_U32)gopStretchConfig.u32Height, gopStretchConfig.enStretchH_Ratio, gopStretchConfig.enBufferNum);
    }
    omx_err = OMX_SetConfig(pComponent->omx_handle, OMX_IndexConfigGopInit, &omxGopConfig);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_SetConfig", omx_err);
        return omx_err;
    }
    omx_err = OmxPortGetGOPColorKeyConfig(pComponent, nPortIndex, &index);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OmxPortGetGOPColorKeyConfig", omx_err);
    if (index != COLORKEY_INDEX)
        LOG_ERROR(DBG_MODULE_OMX, "%s %s %lu set colorkey err %d !\n", __func__, OmxComponentGetName(pComponent), nPortIndex, index);
    return omx_err;
}

OMX_ERRORTYPE OmxPortDeinitGOP(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex)
{
    OMX_ERRORTYPE omx_err;
    OMX_CONFIG_GOP omxGopConfig;

    memset(&omxGopConfig, 0, sizeof(omxGopConfig));
    _setHeader(&omxGopConfig, sizeof(omxGopConfig));
    omxGopConfig.nPortIndex = nPortIndex;
    omx_err = OMX_SetConfig(pComponent->omx_handle, OMX_IndexConfigGopDeinit, &omxGopConfig);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_SetConfig", omx_err);
        return omx_err;
    }
    LOG_INFO(DBG_MODULE_OSD, "%s %d\n", __func__, __LINE__);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE OmxPortGOPInitCheck(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_U32 nStretch)
{
    OMX_ERRORTYPE omx_err;
    OMX_CONFIG_GOP omxGopConfig;
    OMX_U32 nWidth;
    OMX_U32 nHeight;

    if ((pComponent->omx_type == OMX_COMPONENT_VSRC_CAMERA || pComponent->omx_type == OMX_COMPONENT_VSRC_IVGA || pComponent->omx_type == OMX_COMPONENT_VSRC_VCROP) && nPortIndex == 3)
        return OMX_ErrorUnsupportedSetting;
    if (pComponent->omx_type == OMX_COMPONENT_VSRC_CAMERA_VJPG && nPortIndex != 3)
        return OMX_ErrorUnsupportedSetting;

    memset(&omxGopConfig, 0, sizeof(omxGopConfig));
    _setHeader(&omxGopConfig, sizeof(omxGopConfig));
    omxGopConfig.nPortIndex = nPortIndex;
    omx_err = OMX_GetConfig(pComponent->omx_handle, OMX_IndexConfigGopInit, &omxGopConfig);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_GetConfig", omx_err);
        return omx_err;
    }
    LOG_DEBUG(DBG_MODULE_OMX, "%s %lu %s bInitGOP = %d\n", OmxComponentGetName(pComponent), nPortIndex, __func__, omxGopConfig.bInitGOP);
    if (omxGopConfig.bInitGOP)
        return OMX_ErrorNone;

    if (pComponent->omx_type == OMX_COMPONENT_VSPL_VIDEO)
    {
        omx_err = OmxPortGetSize(pComponent, 0, &nWidth, &nHeight);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_CALL("OmxPortGetSize", omx_err);
            return omx_err;
        }
        omx_err = OmxPortInitGOP(pComponent, 1, nWidth, nHeight, nStretch);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_CALL("OmxPortInitGOP", omx_err);
            return omx_err;
        }
    }
    else if (pComponent->omx_type == OMX_COMPONENT_VSPL_IMAGE)
    {
        omx_err = OmxPortGetSize(pComponent, 0, &nWidth, &nHeight);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_CALL("OmxPortGetSize", omx_err);
            return omx_err;
        }
        omx_err = OmxPortInitGOP(pComponent, 1, nWidth, nHeight, nStretch);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_CALL("OmxPortInitGOP", omx_err);
            return omx_err;
        }
    }
    else
    {
        omx_err = OmxPortGetSize(pComponent, nPortIndex, &nWidth, &nHeight);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_CALL("OmxPortGetSize", omx_err);
            return omx_err;
        }
        omx_err = OmxPortInitGOP(pComponent, nPortIndex, nWidth, nHeight, nStretch);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_CALL("OmxPortInitGOP", omx_err);
            return omx_err;
        }
    }
    return OMX_ErrorNone;
}

OMX_ERRORTYPE OmxPortSetGOPAlphaConfig(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, FbAlphaConfig_t *pAlphaConfig)
{
    OMX_ERRORTYPE eError;
    OMX_CONFIG_GOP omxGopConfig;

    memset(&omxGopConfig, 0, sizeof(omxGopConfig));
    _setHeader(&omxGopConfig, sizeof(omxGopConfig));
    omxGopConfig.nPortIndex = nPortIndex;
    omxGopConfig.hAlphaConfig = (FB_GOP_ALPHA_CONFIG *)pAlphaConfig;
    LOG_INFO(DBG_MODULE_OMX, "%s %lu %s %p bEn:%d enAlphaType:%d u8Alpha:%d\n", OmxComponentGetName(pComponent), nPortIndex, __func__, omxGopConfig.hAlphaConfig, (U32)omxGopConfig.hAlphaConfig->bEn, omxGopConfig.hAlphaConfig->enAlphaType, (U32)omxGopConfig.hAlphaConfig->u8Alpha);
    eError = OMX_SetConfig(pComponent->omx_handle, OMX_IndexConfigGopAlpha, &omxGopConfig);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_OMX, " %s:%d %s error:%s\n", __func__, __LINE__, "OMX_SetConfig", OmxErrorToString(eError));
        return eError;
    }
    return eError;
}

OMX_ERRORTYPE OmxPortGetGOPAlphaConfig(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, FbAlphaConfig_t *pAlphaConfig)
{
    OMX_ERRORTYPE omx_err;
    OMX_CONFIG_GOP omxGopConfig;

    memset(&omxGopConfig, 0, sizeof(omxGopConfig));
    _setHeader(&omxGopConfig, sizeof(omxGopConfig));
    omxGopConfig.nPortIndex = nPortIndex;
    omxGopConfig.hAlphaConfig = (FB_GOP_ALPHA_CONFIG *)pAlphaConfig;
    omx_err = OMX_GetConfig(pComponent->omx_handle, OMX_IndexConfigGopAlpha, &omxGopConfig);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_GetConfig", omx_err);
        return omx_err;
    }
    return OMX_ErrorNone;
}

/* the nearest colour of the palette for each of the 4096 RGB444 colours */
OMX_ERRORTYPE OmxPortGenGOPClut(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OsdPalette_t *pPaletteConfig)
{
    OMX_S32 i;
    OMX_S32 j;
    OMX_U32 error1;
    OMX_U32 error2;
    OMX_U32 best_color_index = 0;
    OmxPortBase_t *omx_port = pComponent->omx_port[nPortIndex];

    if (omx_port->omx_clut_ptr == NULL)
        omx_port->omx_clut_ptr = malloc(4096);
    for (i = 0; i < 4096; i++)
    {
        error1 = 255 * 255 * 255;
        for (j = 0; j < 256; j++)
        {
            error2 = abs(((i & 0x00f) << 4) - pPaletteConfig->entry[j].u8R) + abs((i & 0x0f0) - pPaletteConfig->entry[j].u8G) + abs(((i & 0xf00) >> 4) - pPaletteConfig->entry[j].u8B);
            if (error2 < error1)
            {
                error1 = error2;
                best_color_index = j;
            }
        }
        omx_port->omx_clut_ptr[i] = best_color_index;
    }
    return OMX_ErrorNone;
}

OMX_ERRORTYPE OmxPortSetGOPPalette(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OsdPalette_t *pPaletteConfig)
{
    OMX_ERRORTYPE omx_err;
    OMX_CONFIG_GOP omxGopConfig;

    memset(&omxGopConfig, 0, sizeof(omxGopConfig));
    _setHeader(&omxGopConfig, sizeof(omxGopConfig));
    omxGopConfig.nPortIndex = nPortIndex;
    omxGopConfig.hPaletteEntry = (FB_GOP_PaletteEntry *)pPaletteConfig;
    omx_err = OMX_SetConfig(pComponent->omx_handle, OMX_IndexConfigGopPalette, &omxGopConfig);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_SetConfig", omx_err);
        return omx_err;
    }
    omx_err = OmxPortGenGOPClut(pComponent, nPortIndex, pPaletteConfig);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OmxPortGenGOPClut", omx_err);
    return omx_err;
}

OMX_ERRORTYPE OmxPortGetGOPPalette(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OsdPalette_t **ppPaletteConfig)
{
    OMX_ERRORTYPE omx_err;
    OMX_CONFIG_GOP omxGopConfig;

    memset(&omxGopConfig, 0, sizeof(omxGopConfig));
    _setHeader(&omxGopConfig, sizeof(omxGopConfig));
    omxGopConfig.nPortIndex = nPortIndex;
    omx_err = OMX_GetConfig(pComponent->omx_handle, OMX_IndexConfigGopPalette, &omxGopConfig);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_GetConfig", omx_err);
        return omx_err;
    }
    *ppPaletteConfig = (OsdPalette_t *)omxGopConfig.hPaletteEntry;
    return OMX_ErrorNone;
}

OMX_ERRORTYPE OmxPortSetGOPColorKeyConfig(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, U8 index)
{
    OMX_ERRORTYPE omx_err;
    OMX_CONFIG_GOP omxGopConfig;
    FB_GOP_COLORKEY_INDEX_CONFIG gopColorKeyIndexConfig;

    memset(&omxGopConfig, 0, sizeof(omxGopConfig));
    _setHeader(&omxGopConfig, sizeof(omxGopConfig));
    omxGopConfig.nPortIndex = nPortIndex;
    omxGopConfig.hColorKeyIndexConfig = &gopColorKeyIndexConfig;
    gopColorKeyIndexConfig.bEn = OMX_TRUE;
    gopColorKeyIndexConfig.ColorKeyIndex = index;
    omx_err = OMX_SetConfig(pComponent->omx_handle, OMX_IndexConfigGopColorKeyIndex, &omxGopConfig);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_SetConfig", omx_err);
        return omx_err;
    }
    return OMX_ErrorNone;
}

OMX_ERRORTYPE OmxPortGetGOPColorKeyConfig(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, U8 *pIndex)
{
    OMX_ERRORTYPE eError;
    FB_GOP_COLORKEY_INDEX_CONFIG gopColorKeyIndexConfig;
    OMX_CONFIG_GOP omxGopConfig;

    memset(&omxGopConfig, 0, sizeof(omxGopConfig));
    _setHeader(&omxGopConfig, sizeof(omxGopConfig));
    omxGopConfig.hColorKeyIndexConfig = &gopColorKeyIndexConfig;
    omxGopConfig.nPortIndex = nPortIndex;
    eError = OMX_GetConfig(pComponent->omx_handle, OMX_IndexConfigGopColorKeyIndex, &omxGopConfig);
    if (eError != OMX_ErrorNone)
        LOG_ERROR(DBG_MODULE_OMX, " %s:%d %s error:%s\n", __func__, __LINE__, "OMX_GetConfig", OmxErrorToString(eError));
    LOG_DEBUG(DBG_MODULE_OMX, "%s %s %lu index = %d\n", __func__, OmxComponentGetName(pComponent), nPortIndex, (U32)gopColorKeyIndexConfig.ColorKeyIndex);
    *pIndex = gopColorKeyIndexConfig.ColorKeyIndex;
    return eError;
}

OMX_ERRORTYPE OmxPortSetGOPSize(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_U32 nWidth, OMX_U32 nHeight, OMX_U32 nStretch)
{
    OMX_ERRORTYPE omx_err;
    OMX_CONFIG_GOP omxGopConfig;
    struct fb_var_screeninfo screenInfo;
    OMX_U32 nLumThresh;
    OMX_BOOL bInvertEnable;
    FbAlphaConfig_t AlphaConfig;
    U8 colorKeyIndex;

    memset(&omxGopConfig, 0, sizeof(omxGopConfig));
    _setHeader(&omxGopConfig, sizeof(omxGopConfig));
    omxGopConfig.nPortIndex = nPortIndex;
    omxGopConfig.hVScreenInfo = &screenInfo;
    omx_err = OMX_GetConfig(pComponent->omx_handle, OMX_IndexConfigGopVScreenInfo, &omxGopConfig);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_GetConfig", omx_err);
        return omx_err;
    }
    LOG_INFO(DBG_MODULE_OSD, "%s %d\n", __func__, __LINE__);
    if (screenInfo.xres == nWidth && screenInfo.yres == nHeight)
        return OMX_ErrorNone;
    LOG_INFO(DBG_MODULE_OSD, "%s %d\n", __func__, __LINE__);
    omx_err = OmxPortGetGOPAlphaConfig(pComponent, nPortIndex, &AlphaConfig);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OmxPortGetGOPAlphaConfig", omx_err);
        return omx_err;
    }
    omx_err = OmxPortGetGOPColorKeyConfig(pComponent, nPortIndex, &colorKeyIndex);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OmxPortGetGOPColorKeyConfig", omx_err);
        return omx_err;
    }
    omx_err = OmxPortGetGOPInvertColor(pComponent, nPortIndex, &nLumThresh, &bInvertEnable);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OmxPortGetGOPInvertColor", omx_err);
        return omx_err;
    }
    omx_err = OmxPortDeinitGOP(pComponent, nPortIndex);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OmxPortDeinitGOP", omx_err);
        return omx_err;
    }
    omx_err = OmxPortInitGOP(pComponent, nPortIndex, nWidth, nHeight, nStretch);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OmxPortInitGOP", omx_err);
        return omx_err;
    }
    omx_err = OmxPortSetGOPAlphaConfig(pComponent, nPortIndex, &AlphaConfig);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OmxPortGetGOPAlphaConfig", omx_err);
        return omx_err;
    }
    omx_err = OmxPortSetGOPColorKeyConfig(pComponent, nPortIndex, colorKeyIndex);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OmxPortSetGOPColorKeyConfig", omx_err);
        return omx_err;
    }
    omx_err = OmxPortSetGOPInvertColor(pComponent, nPortIndex, nLumThresh, bInvertEnable);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OmxPortSetGOPInvertColor", omx_err);
    return omx_err;
}

OMX_ERRORTYPE OmxPortGetGOPFrameInfo(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, MI_GOP_INFO_t *pInfo)
{
    OMX_ERRORTYPE omx_err;
    OMX_CONFIG_GOP omxGopConfig;
    struct fb_var_screeninfo screen_info;
    OmxPortBase_t *omx_port = pComponent->omx_port[nPortIndex];
    OsdPalette_t *pPaletteConfig;

    LOG_DEBUG(DBG_MODULE_OSD, "%s %s %lu\n", __func__, OmxComponentGetName(pComponent), nPortIndex);
    memset(&omxGopConfig, 0, sizeof(omxGopConfig));
    _setHeader(&omxGopConfig, sizeof(omxGopConfig));
    omxGopConfig.nPortIndex = nPortIndex;
    omx_err = OMX_GetConfig(pComponent->omx_handle, OMX_IndexConfigGopFrameBuffer, &omxGopConfig);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_GetConfig", omx_err);
        return omx_err;
    }
    pInfo->pFrameBufferInfo = omxGopConfig.hFrameBufferInfo;
    pInfo->addr = omxGopConfig.hFrameBufferInfo->Addr;

    memset(&omxGopConfig, 0, sizeof(omxGopConfig));
    _setHeader(&omxGopConfig, sizeof(omxGopConfig));
    omxGopConfig.nPortIndex = nPortIndex;
    omxGopConfig.hVScreenInfo = &screen_info;
    omx_err = OMX_GetConfig(pComponent->omx_handle, OMX_IndexConfigGopVScreenInfo, &omxGopConfig);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_GetConfig", omx_err);
        return omx_err;
    }
    pInfo->stride = omxGopConfig.nFrameBufferPitch;
    omx_err = OmxPortGetGOPColorKeyConfig(pComponent, nPortIndex, &pInfo->colorkey_index);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_OSD, "OmxPortGetGOPColorKeyConfig", omx_err);
    if (omx_port->omx_clut_ptr == NULL)
    {
        omx_err = OmxPortGetGOPPalette(pComponent, nPortIndex, &pPaletteConfig);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_OSD, "OmxPortGetGOPPalette", omx_err);
            return -1;
        }
        omx_err = OmxPortGenGOPClut(pComponent, nPortIndex, pPaletteConfig);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_OSD, "OmxPortGenGOPClut", omx_err);
            return -1;
        }
    }
    pInfo->clut_ptr = omx_port->omx_clut_ptr;
    omx_err = OmxPortGetSize(pComponent, nPortIndex, (OMX_U32 *)&pInfo->width, (OMX_U32 *)&pInfo->height);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_OSD, "OmxPortGetSize", omx_err);
        return -1;
    }
    if (pInfo->width != screen_info.xres)
        pInfo->width = screen_info.xres;
    if (pInfo->height != screen_info.yres)
        pInfo->height = screen_info.yres;

    memset(&omxGopConfig, 0, sizeof(omxGopConfig));
    _setHeader(&omxGopConfig, sizeof(omxGopConfig));
    omxGopConfig.nPortIndex = nPortIndex;
    omx_err = OMX_GetConfig(pComponent->omx_handle, OMX_IndexConfigGopEnableInvColor, &omxGopConfig);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_GetConfig", omx_err);
        return omx_err;
    }
    pInfo->bInvertColor = omxGopConfig.bEnableInvColor;
    LOG_DEBUG(DBG_MODULE_OSD, "addr:%p w:%d h:%d stride:%d\n", pInfo->addr, (int)pInfo->width, (int)pInfo->height, (int)pInfo->stride);
    LOG_DEBUG(DBG_MODULE_OSD, "clut_ptr:%p colorkey_index:%d pFrameBufferInfo:%p bEnableInvColor:%d\n", pInfo->clut_ptr, pInfo->colorkey_index, pInfo->pFrameBufferInfo, pInfo->bInvertColor);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE OmxPortSetGOPInvertColor(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_U32 nLumThresh, OMX_BOOL bEnable)
{
    OMX_ERRORTYPE omx_err;
    OMX_CONFIG_GOP omxGopConfig;

    LOG_INFO(DBG_MODULE_OMX, "%s %lu %s bEnable:%d\n", OmxComponentGetName(pComponent), nPortIndex, __func__, bEnable);
    memset(&omxGopConfig, 0, sizeof(omxGopConfig));
    _setHeader(&omxGopConfig, sizeof(omxGopConfig));
    omxGopConfig.nPortIndex = nPortIndex;
    omxGopConfig.InvColorThreshold = nLumThresh;
    omx_err = OMX_SetConfig(pComponent->omx_handle, OMX_IndexConfigGopInvColorThreshold, &omxGopConfig);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_SetConfig", omx_err);
        return omx_err;
    }
    memset(&omxGopConfig, 0, sizeof(omxGopConfig));
    _setHeader(&omxGopConfig, sizeof(omxGopConfig));
    omxGopConfig.nPortIndex = nPortIndex;
    omxGopConfig.bEnableInvColor = bEnable;
    omx_err = OMX_SetConfig(pComponent->omx_handle, OMX_IndexConfigGopEnableInvColor, &omxGopConfig);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_GetConfig", omx_err);
        return omx_err;
    }
    memset(&omxGopConfig, 0, sizeof(omxGopConfig));
    _setHeader(&omxGopConfig, sizeof(omxGopConfig));
    omxGopConfig.nPortIndex = nPortIndex;
    omx_err = OMX_GetConfig(pComponent->omx_handle, OMX_IndexConfigGopEnableInvColor, &omxGopConfig);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_GetConfig", omx_err);
        return omx_err;
    }
    if (omxGopConfig.bEnableInvColor != bEnable)
        LOG_ERROR(DBG_MODULE_OMX, "%s %s %lu err\n", __func__, OmxComponentGetName(pComponent), nPortIndex);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE OmxPortGetGOPInvertColor(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_U32 *pLumThresh, OMX_BOOL *pEnable)
{
    OMX_ERRORTYPE omx_err;
    OMX_CONFIG_GOP omxGopConfig;

    memset(&omxGopConfig, 0, sizeof(omxGopConfig));
    _setHeader(&omxGopConfig, sizeof(omxGopConfig));
    omxGopConfig.nPortIndex = nPortIndex;
    omx_err = OMX_GetConfig(pComponent->omx_handle, OMX_IndexConfigGopInvColorThreshold, &omxGopConfig);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_GetConfig", omx_err);
        return omx_err;
    }
    *pLumThresh = omxGopConfig.InvColorThreshold;
    memset(&omxGopConfig, 0, sizeof(omxGopConfig));
    _setHeader(&omxGopConfig, sizeof(omxGopConfig));
    omxGopConfig.nPortIndex = nPortIndex;
    omx_err = OMX_GetConfig(pComponent->omx_handle, OMX_IndexConfigGopEnableInvColor, &omxGopConfig);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_GetConfig", omx_err);
        return omx_err;
    }
    *pEnable = omxGopConfig.bEnableInvColor;
    return OMX_ErrorNone;
}

OMX_ERRORTYPE OmxPortUpdateGOP(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, MI_GOP_INFO_t *pInfo)
{
    OMX_ERRORTYPE eError;
    OMX_CONFIG_GOP omxGopConfig;

    memset(&omxGopConfig, 0, sizeof(omxGopConfig));
    omxGopConfig.hFrameBufferInfo = pInfo->pFrameBufferInfo;
    _setHeader(&omxGopConfig, sizeof(omxGopConfig));
    omxGopConfig.nPortIndex = nPortIndex;
    LOG_DEBUG(DBG_MODULE_OSD, "%s %s %lu\n", __func__, OmxComponentGetName(pComponent), nPortIndex);
    LOG_DEBUG(DBG_MODULE_OSD, "addr:%p w:%d h:%d stride:%d\n", pInfo->addr, pInfo->width, pInfo->height, pInfo->stride);
    eError = OMX_SetConfig(pComponent->omx_handle, OMX_IndexConfigGopFrameBuffer, &omxGopConfig);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_OMX, " %s:%d %s error:%s\n", __func__, __LINE__, "OMX_SetConfig", OmxErrorToString(eError));
        return eError;
    }
    return eError;
}

OMX_ERRORTYPE OmxPortGetTunel(OmxComponentBase_t *pSrc, OMX_U32 nSrcPortIndex, OmxComponentBase_t **ppDst, OMX_U32 *pDstPortIndex)
{
    OmxPortBase_t *pSrcPort = pSrc->omx_port[nSrcPortIndex];

    *ppDst = pSrcPort->pTunnelCmp;
    *pDstPortIndex = pSrcPort->nTunnelPort;
    return OMX_ErrorNone;
}

OMX_BOOL OmxPortIsTuneled(OmxComponentBase_t *pSrc, OMX_U32 nSrcPortIndex)
{
    return (U32)(pSrc->omx_port[nSrcPortIndex]->pTunnelCmp != NULL);
}

static OMX_ERRORTYPE OmxTunelEnablePort(OmxComponentBase_t *pFirst, OMX_U32 firstPort, OmxComponentBase_t *pSecond, OMX_U32 secondPort, OMX_BOOL enable)
{
    OMX_ERRORTYPE omx_err;
    OMX_COMMANDTYPE omx_cmd;

    if (enable == OMX_TRUE)
    {
        LOG_DEBUG(DBG_MODULE_OMX, "OmxEnablePort %s port:%lu\n", OmxComponentGetName(pFirst), firstPort);
        LOG_DEBUG(DBG_MODULE_OMX, "OmxEnablePort %s port:%lu\n", OmxComponentGetName(pSecond), secondPort);
        omx_cmd = OMX_CommandPortEnable;
    }
    else
    {
        LOG_DEBUG(DBG_MODULE_OMX, "OmxDisablePort %s port:%lu\n", OmxComponentGetName(pFirst), firstPort);
        LOG_DEBUG(DBG_MODULE_OMX, "OmxDisablePort %s port:%lu\n", OmxComponentGetName(pSecond), secondPort);
        omx_cmd = OMX_CommandPortDisable;
    }
    omx_err = OmxComponentSendCmd(pFirst, omx_cmd, firstPort, NULL);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OMX_SendCommand", omx_err);
    omx_err = OmxComponentSendCmd(pSecond, omx_cmd, secondPort, NULL);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OMX_SendCommand", omx_err);
    omx_err = OmxComponentWaitCmdDone(pFirst, omx_cmd, firstPort, NULL);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OmxComponentWaitCmdDone", omx_err);
        return omx_err;
    }
    LOG_DEBUG(DBG_MODULE_OMX, "OmxTunelEnablePort %s port:%lu Done\n", OmxComponentGetName(pFirst), firstPort);
    omx_err = OmxComponentWaitCmdDone(pSecond, omx_cmd, secondPort, NULL);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OmxComponentWaitCmdDone", omx_err);
        return omx_err;
    }
    LOG_DEBUG(DBG_MODULE_OMX, "OmxTunelEnablePort %s port:%lu Done\n", OmxComponentGetName(pSecond), secondPort);
    return omx_err;
}

OMX_ERRORTYPE OmxShareEstablishPrepare(OmxComponentBase_t *pSrc, OMX_U32 srcPort, OmxComponentBase_t *pDst, OMX_U32 dstPort)
{
    OMX_U32 nOffset;
    OMX_U32 nBufferCount;
    OMX_ERRORTYPE eError;

    nOffset = OmxPortGetBufferAddrOffset(pSrc, srcPort);
    nBufferCount = OmxPortGetBufferCount(pSrc, srcPort);
    eError = OmxPortSetBuffer(pDst, 0, nOffset, nBufferCount);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_OMX, " %s:%d %s error:%s\n", __func__, __LINE__, "OmxPortSetBuffer", OmxErrorToString(eError));
        return eError;
    }
    return eError;
}

OMX_ERRORTYPE OmxShareDeEstablish(OmxComponentBase_t *pSrc, OMX_U32 srcPort, OmxComponentBase_t *pDst, OMX_U32 dstPort)
{
    OMX_ERRORTYPE omx_err;

    LOG_DEBUG(DBG_MODULE_OMX, "-----------------------------------------DeEstablish Begin-----------------------------------------\n");
    LOG_INFO(DBG_MODULE_OMX, "De Share :%s port:%lu enable:%d ,%22s port:%lu enable:%d\n\n", OmxComponentGetName(pSrc), srcPort, OmxPortIsEnable(pSrc, srcPort), OmxComponentGetName(pDst), dstPort, OmxPortIsEnable(pDst, dstPort));
    omx_err = OmxPortFreeBuffer(pDst, 0, OMX_TRUE);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OmxPortFreeBuffer", omx_err);
    return omx_err;
}

OMX_ERRORTYPE OmxTunelDeEstablish(OmxComponentBase_t *pSrc, OMX_U32 srcPort, OmxComponentBase_t *pDst, OMX_U32 dstPort)
{
    OMX_ERRORTYPE omx_err;
    OMX_PARAM_BUFFERSUPPLIERTYPE sSupplier;
    OmxPortBase_t *pSrcPort = pSrc->omx_port[srcPort];
    OmxPortBase_t *pDstPort = pDst->omx_port[dstPort];

    LOG_INFO(DBG_MODULE_OMX, "DeEstablish :%s port:%lu enable:%d ,%22s port:%lu enable:%d\n\n", OmxComponentGetName(pSrc), srcPort, OmxPortIsEnable(pSrc, srcPort), OmxComponentGetName(pDst), dstPort, OmxPortIsEnable(pDst, dstPort));
    if (pSrcPort->pTunnelCmp == NULL || pDstPort->pTunnelCmp == NULL)
    {
        LOG_WARNING(DBG_MODULE_OMX, "%s No Need!\n", __func__);
        return OMX_ErrorNone;
    }
    memset(&sSupplier, 0, sizeof(sSupplier));
    _setHeader(&sSupplier, sizeof(sSupplier));
    sSupplier.nPortIndex = srcPort;
    sSupplier.eBufferSupplier = OMX_BufferSupplyUnspecified;
    omx_err = OMX_GetParameter(pSrc->omx_handle, OMX_IndexParamCompBufferSupplier, &sSupplier);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OMX_GetParameter", omx_err);
    if (sSupplier.eBufferSupplier == OMX_BufferSupplyOutput)
    {
        omx_err = OmxTunelEnablePort(pSrc, srcPort, pDst, dstPort, OMX_FALSE);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_CALL("OmxTunelEnablePort", omx_err);
            return omx_err;
        }
    }
    else
    {
        omx_err = OmxTunelEnablePort(pDst, dstPort, pSrc, srcPort, OMX_FALSE);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_CALL("OmxTunelEnablePort", omx_err);
            return omx_err;
        }
    }
    omx_err = OMX_Wraper_SetupTunnel(pSrc->omx_handle, srcPort, NULL, 0);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_Wraper_SetupTunnel", omx_err);
        return omx_err;
    }
    omx_err = OMX_Wraper_SetupTunnel(pDst->omx_handle, dstPort, NULL, 0);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_Wraper_SetupTunnel", omx_err);
        return omx_err;
    }
    pSrcPort->pTunnelCmp = NULL;
    pSrcPort->nTunnelPort = -1;
    pDstPort->pTunnelCmp = NULL;
    pDstPort->nTunnelPort = -1;
    LOG_INFO(DBG_MODULE_OMX, "-----------------------------------------DeEstablish Done-----------------------------------------\n");
    return OMX_ErrorNone;
}

OMX_ERRORTYPE OmxTunelEstablishPrepare(OmxComponentBase_t *pSrc, OMX_U32 srcPort, OmxComponentBase_t *pDst, OMX_U32 dstPort, OMX_BOOL bReset)
{
    OMX_U32 nOffset = 0;
    OMX_U32 nSrcBufferCount;
    OMX_U32 nDstInBufferCount;
    OMX_U32 nDstOutBufferCount;
    OMX_ERRORTYPE omx_err;
    OMX_U32 nWidth = 0;
    OMX_U32 nHeight = 0;
    BOOL bSnap = FALSE;

    if (_MI_VI_GetMemShrink() && ((pSrc->omx_type == OMX_COMPONENT_VSRC_CAMERA_VJPG && srcPort == 3) || (pSrc->omx_type == OMX_COMPONENT_VSRC_VCROP && srcPort == 0)) && (pDst->omx_type == OMX_COMPONENT_VENC_H264 || pDst->omx_type == OMX_COMPONENT_VENC_H265))
    {
        OMX_VIDEO_PARAM_MemShrink vVideoMemShrink;

        memset(&vVideoMemShrink, 0, sizeof(vVideoMemShrink));
        _setHeader(&vVideoMemShrink, sizeof(vVideoMemShrink));
        vVideoMemShrink.nPortIndex = 1;
        vVideoMemShrink.bShrink = OMX_TRUE;
        LOG_INFO(DBG_MODULE_OMX, "[%s %d] %s set EncoderMemShrink\n", __func__, __LINE__, OmxComponentGetName(pDst));
        omx_err = OMX_SetParameter(pDst->omx_handle, OMX_IndexParamVideoEncoderMemShrink, &vVideoMemShrink);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_CALL("OMX_SetParameter", omx_err);
        nOffset = 128;
    }
    nSrcBufferCount = OmxPortGetBufferCount(pSrc, srcPort);
    if (pDst->omx_type == OMX_COMPONENT_VENC_MJPEG)
    {
        VencChnAttr_t stAttr;

        MI_VENC_GetChnAttr(pDst->omx_type_priv, &stAttr);
        if (stAttr.veAttr.attrMjpeg.bSnap == TRUE)
        {
            nSrcBufferCount = 1;
            bSnap = TRUE;
        }
    }
    nDstInBufferCount = nSrcBufferCount;
    if (bReset)
    {
        omx_err = OmxPortGetSize(pSrc, srcPort, &nWidth, &nHeight);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_CALL("OmxPortGetSize", omx_err);
        omx_err = OmxPortSetSize(pDst, 0, nWidth, nHeight);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_CALL("OmxPortSetSize", omx_err);
        omx_err = OmxPortSetSize(pDst, 1, nWidth, nHeight);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_CALL("OmxPortSetSize", omx_err);
    }
    omx_err = OmxPortSetBuffer(pSrc, srcPort, nOffset, nSrcBufferCount);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OmxComponentSetPortOffset", omx_err);
    omx_err = OmxPortSetBuffer(pDst, 0, nOffset, nDstInBufferCount);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_CALL("OmxComponentSetPortOffset", omx_err);
    if ((pDst->omx_type == OMX_COMPONENT_VENC_H264 || pDst->omx_type == OMX_COMPONENT_VENC_H265 || pDst->omx_type == OMX_COMPONENT_VENC_MJPEG) && pSrc->omx_type == OMX_COMPONENT_VSPL_VIDEO && !bSnap)
    {
        nDstOutBufferCount = _MI_OS_GetProp_U32("mi.venc.sub.bufcnt", 3);
        omx_err = OmxPortSetBuffer(pDst, 1, 0, nDstOutBufferCount);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_CALL("OmxComponentSetPortOffset", omx_err);
    }
    return omx_err;
}

OMX_ERRORTYPE OmxTunelEstablish(OmxComponentBase_t *pSrc, OMX_U32 srcPort, OmxComponentBase_t *pDst, OMX_U32 dstPort)
{
    OMX_ERRORTYPE omx_err;
    OMX_STATETYPE src_state;
    OMX_STATETYPE dst_state;
    OMX_PARAM_BUFFERSUPPLIERTYPE sSupplier;
    OmxPortBase_t *pSrcPort = pSrc->omx_port[srcPort];
    OmxPortBase_t *pDstPort = pDst->omx_port[dstPort];

    CHECK_TYPE(pSrcPort->pTunnelCmp == NULL, OMX_ErrorSameState);
    CHECK_TYPE(pDstPort->pTunnelCmp == NULL, OMX_ErrorSameState);
    LOG_INFO(DBG_MODULE_OMX, "Establish: %s port:%lu enable:%d ,%22s port:%lu enable:%d\n\n", OmxComponentGetName(pSrc), srcPort, OmxPortIsEnable(pSrc, srcPort), OmxComponentGetName(pDst), dstPort, OmxPortIsEnable(pDst, dstPort));
    omx_err = OmxComponentGetState(pSrc, &src_state);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OmxComponentGetState", omx_err);
        return omx_err;
    }
    if (src_state != OMX_StateExecuting)
    {
        LOG_ERROR(DBG_MODULE_OMX, "%s:%d %s %s\n", __func__, __LINE__, OmxComponentGetName(pSrc), OmxStateToString(src_state));
        return OMX_ErrorInvalidState;
    }
    omx_err = OmxComponentGetState(pDst, &dst_state);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OmxComponentGetState", omx_err);
        return omx_err;
    }
    if (dst_state != OMX_StateExecuting)
    {
        LOG_ERROR(DBG_MODULE_OMX, "%s:%d %s %s\n", __func__, __LINE__, OmxComponentGetName(pDst), OmxStateToString(dst_state));
        return OMX_ErrorInvalidState;
    }
    if (OmxPortIsEnable(pSrc, srcPort) == OMX_TRUE)
    {
        LOG_INFO(DBG_MODULE_OMX, "%s:%d %s port:%lu is enable,cann't tunnel in executing state\n", __func__, __LINE__, OmxComponentGetName(pSrc), srcPort);
        return OMX_ErrorTunnelingUnsupported;
    }
    if (OmxPortIsEnable(pDst, dstPort) == OMX_TRUE)
    {
        LOG_INFO(DBG_MODULE_OMX, "%s:%d %s port:%lu is enable,cann't tunnel in executing state\n", __func__, __LINE__, OmxComponentGetName(pDst), dstPort);
        return OMX_ErrorTunnelingUnsupported;
    }
    omx_err = OMX_Wraper_SetupTunnel(pSrc->omx_handle, srcPort, pDst->omx_handle, dstPort);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_CALL("OMX_Wraper_SetupTunnel", omx_err);
        return omx_err;
    }

    /* the splitter gives the buffers itself, for the others the encoder does */
    if (pSrc->omx_type == OMX_COMPONENT_VSPL_VIDEO)
    {
        memset(&sSupplier, 0, sizeof(sSupplier));
        _setHeader(&sSupplier, sizeof(sSupplier));
        sSupplier.nPortIndex = srcPort;
        omx_err = OMX_GetParameter(pSrc->omx_handle, OMX_IndexParamCompBufferSupplier, &sSupplier);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_CALL("OMX_GetParameter", omx_err);
            goto undo;
        }
        sSupplier.nPortIndex = srcPort;
        sSupplier.eBufferSupplier = OMX_BufferSupplyOutput;
        omx_err = OMX_SetParameter(pSrc->omx_handle, OMX_IndexParamCompBufferSupplier, &sSupplier);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_CALL("OMX_SetParameter", omx_err);
            goto undo;
        }
        omx_err = OmxTunelEnablePort(pDst, dstPort, pSrc, srcPort, OMX_TRUE);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_CALL("OmxTunelEnablePort", omx_err);
            OmxTunelEnablePort(pSrc, srcPort, pDst, dstPort, OMX_FALSE);
            goto undo;
        }
    }
    else
    {
        memset(&sSupplier, 0, sizeof(sSupplier));
        _setHeader(&sSupplier, sizeof(sSupplier));
        sSupplier.nPortIndex = dstPort;
        omx_err = OMX_GetParameter(pDst->omx_handle, OMX_IndexParamCompBufferSupplier, &sSupplier);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_CALL("OMX_GetParameter", omx_err);
            goto undo;
        }
        sSupplier.nPortIndex = dstPort;
        sSupplier.eBufferSupplier = OMX_BufferSupplyInput;
        omx_err = OMX_SetParameter(pDst->omx_handle, OMX_IndexParamCompBufferSupplier, &sSupplier);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_CALL("OMX_SetParameter", omx_err);
            goto undo;
        }
        omx_err = OmxTunelEnablePort(pSrc, srcPort, pDst, dstPort, OMX_TRUE);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_CALL("OmxTunelEnablePort", omx_err);
            OmxTunelEnablePort(pSrc, srcPort, pDst, dstPort, OMX_FALSE);
            goto undo;
        }
    }
    pSrcPort->pTunnelCmp = pDst;
    pSrcPort->nTunnelPort = dstPort;
    pDstPort->pTunnelCmp = pSrc;
    pDstPort->nTunnelPort = srcPort;
    LOG_INFO(DBG_MODULE_OMX, "-----------------------------------------Establish Done-----------------------------------------\n");
    return OMX_ErrorNone;

undo:
    OMX_Wraper_SetupTunnel(pSrc->omx_handle, srcPort, NULL, 0);
    OMX_Wraper_SetupTunnel(pDst->omx_handle, dstPort, NULL, 0);
    return omx_err;
}
