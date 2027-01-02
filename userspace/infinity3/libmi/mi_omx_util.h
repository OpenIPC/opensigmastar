#ifndef _MI_OMX_UTIL_H_
#define _MI_OMX_UTIL_H_

#include "mi_common.h"
#include "mi_osd.h"
#include "mi_osd_priv.h"
#include "mi_util_list.h"
#include "OMX_Component.h"
#include "OMX_Core.h"
#include "OMX_Image.h"
#include "OMX_IVCommon.h"
#include "OMX_Types.h"

#define LOG_MI_ERROR(module, err) LOG_ERROR(module, "[%s:%d] err=%d\n", __func__, __LINE__, err)
#define LOG_OMX_ERROR(module, name, err) LOG_ERROR(module, "[%s:%d] %s err=%s\n", __func__, __LINE__, name, OmxErrorToString(err))

extern enum
{
    OMX_PORT_TYPE_GOP = 1,
    OMX_PORT_TYPE_OUTPUT_SIZE = 2,
    OMX_PORT_TYPE_SET_ISPL = 4,
    OMX_PORT_TYPE_UNBIND = 8,
    OMX_PORT_TYPE_RAW = 16,
    OMX_PORT_TYPE_IMAGE = 32,
    OMX_PORT_TYPE__MAX = 33,
} OMX_Port_Type_e;

/* the numbers of g_omx_component_info */
enum
{
    OMX_COMPONENT_VSRC_CAMERA,
    OMX_COMPONENT_VSRC_VJPG,
    OMX_COMPONENT_VSRC_CAMERA_VJPG,
    OMX_COMPONENT_VSRC_IVGA,
    OMX_COMPONENT_VSRC_VCROP,
    OMX_COMPONENT_VSRC_SHRINK,
    OMX_COMPONENT_VSPL_VIDEO,
    OMX_COMPONENT_VSPL_IMAGE,
    OMX_COMPONENT_VSPL_IMAGE_SHRINK,
    OMX_COMPONENT_VENC_H264,
    OMX_COMPONENT_VENC_H265,
    OMX_COMPONENT_VENC_MJPEG,
    OMX_COMPONENT_VENC_JPEG,
    OMX_COMPONENT_MAX,
};

typedef struct OmxEvent_t
{
    OMX_EVENTTYPE eEvent;
    OMX_U32 nData1;
    OMX_U32 nData2;
    OMX_PTR pEventData;
} OmxEvent_t;

typedef struct OmxFrame_t
{
    OMX_BUFFERHEADERTYPE *buffer_info;
    struct OmxComponentBase_t *omx_component;
} OmxFrame_t;

typedef struct OmxFrameQueue_t
{
    OmxFrame_t *array;
    OMX_S32 size;
    OMX_S32 head;
    OMX_S32 tail;
} OmxFrameQueue_t;

typedef struct
{
    struct OmxComponentBase_t *pTunnelCmp;
    OMX_U32 nTunnelPort;
    OMX_U32 channel;
    OMX_U32 org_width;
    OMX_U32 org_height;
    OsdPalette_t *omx_palette;
    U8 omx_colorkey_index;
    U32 omx_clut_size;
    U8 *omx_clut_ptr;
    OMX_BUFFERHEADERTYPE **buffer_head;
    OMX_U32 buffer_num;
    OmxFrameQueue_t *frame_queue;
    OMX_HANDLETYPE omx_buffer_mutex;
    OMX_HANDLETYPE omx_flush_mutex;
    OMX_HANDLETYPE omx_buffer_cond;
    OMX_BOOL omx_buffer_begin;
    OMX_U32 frame_count;
    S32 streamFd[2];
} OmxPortBase_t;

typedef struct
{
    struct list_head list;
    OmxEvent_t event;
} OmxEventList_t;

typedef struct OmxComponentBase_t
{
    OMX_HANDLETYPE omx_handle;
    S32 omx_type;
    S32 omx_type_priv;
    S8 omx_name[128];
    OMX_U32 port_num;
    OmxPortBase_t **omx_port;
    OmxEventList_t *event_list;
    MI_HANDLE omx_event_mutex;
    MI_HANDLE omx_event_cond;
} OmxComponentBase_t;

typedef struct OMX_ComponentInfo_t
{
    S32 omx_compont_type;
    S8 *omx_name;
} OMX_ComponentInfo_t;

const OMX_STRING OmxStateToString(OMX_STATETYPE eState);
const OMX_STRING OmxErrorToString(OMX_ERRORTYPE eError);
OMX_ERRORTYPE OmxComponentFillBufferDone(OmxComponentBase_t *pComponent, OMX_BUFFERHEADERTYPE *pBuffer, S32 *pResult);
OMX_ERRORTYPE OmxComponentEmptyBufferDone(OmxComponentBase_t *pComponent, OMX_BUFFERHEADERTYPE *pBuffer);
OMX_ERRORTYPE OmxComponentDestroy(OmxComponentBase_t *pComponent);
OMX_ERRORTYPE OmxComponentGetState(OmxComponentBase_t *pComponent, OMX_STATETYPE *pState);
OMX_ERRORTYPE OmxComponentSetState(OmxComponentBase_t *component, OMX_STATETYPE state, OMX_BOOL wait);
OMX_ERRORTYPE OmxComponentEventHandler(OmxComponentBase_t *pComponent, OMX_EVENTTYPE event, OMX_U32 data_1, OMX_U32 data_2, OMX_PTR event_data);
OMX_ERRORTYPE OmxComponentWaitCmdDone(OmxComponentBase_t *pComponent, OMX_COMMANDTYPE Cmd, OMX_U32 nParam, OMX_PTR pCmdData);
OMX_ERRORTYPE OmxComponentEmptyBuffer(OmxComponentBase_t *pComponent, OMX_BUFFERHEADERTYPE *pBufHeader);
OMX_ERRORTYPE OmxComponentCreate(OmxComponentBase_t *pComponent, S32 component_type, S32 omx_type_priv, OMX_CALLBACKTYPE *callback);
const OMX_STRING OmxComponentGetName(OmxComponentBase_t *component);
OMX_ERRORTYPE OmxComponentFillBuffer(OmxComponentBase_t *pComponent, OMX_BUFFERHEADERTYPE *pBufHeader);
OMX_ERRORTYPE OmxPortSet(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_COLOR_FORMATTYPE eColorFormat, OMX_IMAGE_CODINGTYPE eCompressionFormat, OMX_U32 nWidth, OMX_U32 nHeight, OMX_U32 nDepth);
OMX_ERRORTYPE OmxPortGetSize(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_U32 *pWidth, OMX_U32 *pHeight);
OMX_ERRORTYPE OmxPortGetOutputSize(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_U32 *pWidth, OMX_U32 *pHeight);
OMX_ERRORTYPE OmxPortSetChannel(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_U32 nChannel);
OMX_ERRORTYPE OmxPortAllocBuffer(OmxComponentBase_t *pComponent, OMX_U32 nPort);
OMX_ERRORTYPE OmxPortStartBuffer(OmxComponentBase_t *pComponent, OMX_U32 nPort);
OMX_ERRORTYPE OmxPortFillBuffers(OmxComponentBase_t *pComponent, OMX_U32 nPort, OMX_U32 *pFillNum);
OMX_ERRORTYPE OmxPortStopBuffer(OmxComponentBase_t *pComponent, OMX_U32 nPort);
OMX_ERRORTYPE OmxPortFreeBuffer(OmxComponentBase_t *pComponent, OMX_U32 nPort, OMX_BOOL bWait);
OMX_ERRORTYPE OmxPortUseBuffer(OmxComponentBase_t *pComponent, OMX_U32 nPort, OMX_BUFFERHEADERTYPE **ppBufferHeader, OMX_U32 nBufferCount);
OMX_ERRORTYPE OmxPortWaitFrame(OmxComponentBase_t *pComponent, OMX_U32 nPort, OMX_S32 milliSec, OMX_U32 count);
OMX_ERRORTYPE OmxPortFlush(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex);
OMX_ERRORTYPE OmxPortWaitBufferBack(OmxComponentBase_t *pComponent, OMX_U32 nPort);
OMX_ERRORTYPE OmxPortAddTunnelBuffer(OmxComponentBase_t *pComponent, OMX_U32 nPort, OMX_BUFFERHEADERTYPE *pBufferHeader);
OMX_ERRORTYPE OmxPortGetDomain(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_PORTDOMAINTYPE *pDomain);
OMX_ERRORTYPE OmxPortDeinitGOP(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex);
OMX_ERRORTYPE OmxPortSetGOPAlphaConfig(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, FbAlphaConfig_t *pAlphaConfig);
OMX_ERRORTYPE OmxPortGetGOPAlphaConfig(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, FbAlphaConfig_t *pAlphaConfig);
OMX_ERRORTYPE OmxPortSetGOPPalette(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OsdPalette_t *pPaletteConfig);
OMX_ERRORTYPE OmxPortGetGOPPalette(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OsdPalette_t **ppPaletteConfig);
OMX_ERRORTYPE OmxPortSetGOPColorKeyConfig(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, U8 index);
OMX_ERRORTYPE OmxPortGetGOPColorKeyConfig(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, U8 *pIndex);
OMX_ERRORTYPE OmxPortSetGOPSize(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_U32 nWidth, OMX_U32 nHeight, OMX_U32 nStretch);
OMX_ERRORTYPE OmxPortGetGOPFrameInfo(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, MI_GOP_INFO_t *pInfo);
OMX_ERRORTYPE OmxPortSetGOPInvertColor(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_U32 nLumThresh, OMX_BOOL bEnable);
OMX_ERRORTYPE OmxPortGetGOPInvertColor(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_U32 *pLumThresh, OMX_BOOL *pEnable);
OMX_ERRORTYPE OmxPortUpdateGOP(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, MI_GOP_INFO_t *pInfo);
OMX_ERRORTYPE OmxPortInitGOP(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_U32 nWidth, OMX_U32 nHeight, OMX_U32 nStretch);
OMX_ERRORTYPE OmxPortGOPInitCheck(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_U32 nStretch);
OMX_ERRORTYPE OmxPortSetBufferCount(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex, OMX_U32 nBufferCount);
OMX_U32 OmxPortGetBufferCount(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex);
OMX_U32 OmxPortGetBufferAddrOffset(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex);
OMX_U32 OmxPortGetChannel(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex);
OMX_S32 OmxPortGetFd(OmxComponentBase_t *pComponent, OMX_U32 nPortIndex);
S32 OmxPortGetType(S32 componentType, S32 port);
OmxFrame_t *OmxPortGetFrame(OmxComponentBase_t *pComponent, OMX_U32 nPort, OMX_S32 milliSec);
OMX_ERRORTYPE OmxPortPutFrame(OmxComponentBase_t *pComponent, OMX_U32 nPort, OmxFrame_t *pFrame);
OMX_ERRORTYPE OmxTunelEstablishPrepare(OmxComponentBase_t *pSrc, OMX_U32 srcPort, OmxComponentBase_t *pDst, OMX_U32 dstPort, OMX_BOOL bReset);
OMX_ERRORTYPE OmxTunelEstablish(OmxComponentBase_t *pSrc, OMX_U32 srcPort, OmxComponentBase_t *pDst, OMX_U32 dstPort);
OMX_ERRORTYPE OmxTunelDeEstablish(OmxComponentBase_t *pSrc, OMX_U32 srcPort, OmxComponentBase_t *pDst, OMX_U32 dstPort);
OMX_ERRORTYPE OmxShareDeEstablish(OmxComponentBase_t *pSrc, OMX_U32 srcPort, OmxComponentBase_t *pDst, OMX_U32 dstPort);
OMX_ERRORTYPE OmxShareEstablishPrepare(OmxComponentBase_t *pSrc, OMX_U32 srcPort, OmxComponentBase_t *pDst, OMX_U32 dstPort);
OMX_BOOL OmxPortIsTuneled(OmxComponentBase_t *pSrc, OMX_U32 nSrcPortIndex);
OmxFrame_t *OmxFrameQueueDequeue(OmxFrameQueue_t *aQueue);
OMX_ERRORTYPE OmxFrameQueueEnqueue(OmxFrameQueue_t *aQueue, OmxFrame_t *frame);
OMX_U32 OmxFrameQueueSize(OmxFrameQueue_t *aQueue);

/* the size and the version 1.1.0.0 at the beginning of every OpenMAX parameter */
static inline void _setHeader(OMX_PTR header, OMX_U32 size)
{
    OMX_VERSIONTYPE *ver = (OMX_VERSIONTYPE *)((OMX_U8 *)header + sizeof(OMX_U32));

    *(OMX_U32 *)header = size;
    ver->s.nVersionMajor = 1;
    ver->s.nVersionMinor = 1;
    ver->s.nRevision = 0;
    ver->s.nStep = 0;
}

#endif
