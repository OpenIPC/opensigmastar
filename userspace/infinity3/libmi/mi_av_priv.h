#ifndef _MI_AV_PRIV_H_
#define _MI_AV_PRIV_H_

#include "mi_audio_omxil.h"
#include "mi_audio_type.h"
#include "mi_common.h"
#include "mi_omx_util.h"
#include "mi_venc_type.h"
#include "mi_vi_type.h"
#include "mi_video_type.h"
#include "OMX_Core.h"
#include "OMX_IVCommon.h"
#include "OMX_Types.h"

typedef enum _MI_State_s
{
    MI_STATE_NONE = 0,
    MI_STATE_INITING = 1,
    MI_STATE_READY = 2,
    MI_STATE_STARTING = 3,
    MI_STATE_RUNING = 4,
    MI_STATE_STOPING = 5,
    MI_STATE_DEINITING = 6,
} MI_State_e;

typedef struct _VencComponent_s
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
} VENC_Component_t;

typedef struct _VencChannelContext_t
{
    VencChnAttr_t attr;
    VENC_Component_t component;
    MI_State_e state;
    S32 chn;
    BOOL ignoreErr;
    S8 *jpegDebugData;
    S32 debugDataLen;
    BOOL debugEnable;
    S32 streamFd[2];
} VENC_ChannelContext_t;

typedef struct _VencContext_t
{
    VENC_ChannelContext_t chnContext[10];
} VENC_Context_t;

typedef struct _VI_VideoSrc_s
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
    S32 imageSplitPortIndex;
    S8 *jpegDebugData;
    U32 debugDataLen;
    BOOL canSetDebugData;
} VI_VideoSrc_t;

typedef struct _VI_VideoSplit_s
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
    BOOL bBufferReuse;
} VI_VideoSplit_t;

typedef struct _VI_ImageSplit_s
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
} VI_ImageSplit_t;

typedef struct _VI_Channel_s
{
    ViChnAttr_t attr;
    Rect_t cropRect;
    BOOL enable;
    U8 *jpegDebugData;
    S32 debugDataLen;
    bufferAvailableCallBack callback;
    void *callbackData;
    S32 shareGetFlag;
    BOOL bGetFrame;
    U32 depth;
} VI_Channel_t;

typedef struct VI_ChnPathNodeInfo_t
{
    U32 component_type;
    S32 port_type;
} VI_ChnPathNodeInfo_t;

typedef struct VI_ChnPathInfo_t
{
    VI_ChnPathNodeInfo_t chnNode[3];
} VI_ChnPathInfo_t;

typedef void (*_MI_VI_YuvHook)(int, PixelFormat_e, unsigned char *, unsigned char *, unsigned int, unsigned int);
typedef struct _VI_Context_s
{
    ViDevAtrr_t devAttr;
    VI_VideoSrc_t videoSrc;
    VI_VideoSplit_t videoSplit1;
    VI_ImageSplit_t imageSplit;
    U32 chnNum;
    VI_Channel_t *pChn;
    VI_ChnPathInfo_t *pChnPath;
    BOOL bShrinkMem;
    MI_State_e viState;
    void *ispYuvHookLibHandle;
    _MI_VI_YuvHook ispYuvHook;
} VI_Context_t;

typedef struct _VencRatioCal_t
{
    U32 minSize;
    U32 maxSize;
    char *pProp;
} VencRatioCal_t;

MI_RET _MI_VI_Init();
MI_RET _MI_VI_Deinit();
MI_RET _MI_VI_RegistBufCB(S32 ViChn, bufferAvailableCallBack callback, void *userData);
MI_RET _MI_VI_UnregistBufCB(S32 ViChn);
MI_RET _MI_VI_SetResolution(S32 ViChn, U32 nWidth, U32 nHeight);
OMX_HANDLETYPE _MI_Private_GetViComponent();
BOOL _MI_VI_ChnIsEnable(S32 ViChn);
MI_RET _MI_VI_GetLastComponentAndPortByChannel(S32 ViChn, OmxComponentBase_t **ppComponent, S32 *pPortIndex);
MI_RET _MI_VI_GetIspData(S8 **pData, S32 *len);
BOOL _MI_VI_isIspDebugValid();
U32 _MI_VI_ChnGetNum();
void _MI_VI_SetShareFlag(S32 ViChn, BOOL bGetFrame, S32 shareGetFlag);
BOOL _MI_VI_GetMemShrink();
MI_RET _MI_VI_VEN_GetJpegFrameDo(S32 ViChn, BOOL bPre);
MI_RET _MI_VI_ResetChnCrop(S32 ViChn);
MI_RET _MI_VI_DealWithNotTunnel(S32 ViChn, S32 VeChn);
S32 _MI_VI_GetIspBufSize(OMX_COLOR_FORMATTYPE eColorFormat);
MI_RET _MI_VI_ResolutionChange(S32 ViChn);
MI_RET _MI_VI_ResolutionChangePre(S32 ViChn);
MI_RET _MI_VENC_Init();
MI_RET _MI_VENC_RestoreResolution(S32 VeChn);
MI_RET _MI_VENC_GetComponentByChannel(U32 VeChn, OmxComponentBase_t **ppComponent);
MI_RET _MI_VENC_SensorFrameRateChange();
MI_RET _MI_VENC_Deinit();
MI_RET _MI_VENC_UseBuffer(S32 VeChn, OMX_BUFFERHEADERTYPE **ppBufferHeader, U32 nBufferCount);
MI_RET _MI_VENC_SendBuffer(S32 VeChn, OMX_BUFFERHEADERTYPE *pBufferHeader, S32 mSec);
MI_RET _MI_VENC_ResetResolution(S32 VeChn);
OMX_COLOR_FORMATTYPE _MI_ColorFormatToOmx(PixelFormat_e format);
U32 _MI_LimitFrameRate(U32 width, U32 height, U32 frameRate);
void _MI_OSD_Lock(S32 viChn, S32 lock_type);
void _MI_OSD_Unlock(S32 viChn, S32 lock_type);
MI_RET _MI_OSD_Init_Prop(S32 eSourceType);
S32 _MI_VM_GetBind(S32 channel, S32 type);
BOOL _MI_SYS_IsIspDebug_Enable();
BOOL _MI_SYS_IsBypass();
MI_RET _MI_SYS_SyncAVPts();
typedef enum _DIR_TYPE_
{
    Port_Dir_Input = 0,
    Port_Dir_Output = 1,
    Port_Dir_both = 2,
} Dir_type;

typedef struct _AudioCtxt_t
{
    ILClientCtxt *pAOILCtxt;
    ILClientCtxt *pAIILCtxt;
    U32 call_count;
    AdecChnAttr_t tAdecChnAttr;
    BOOL aiReSample;
    U32 aiOutSampleRate;
    BOOL aoReSample;
    U32 aoOutSampleRate;
    AioDevAttr_t tAoAttr;
    BOOL bStop;
    U32 ai_bind_encoder_count;
} AudioCtxt_t;
AudioCtxt_t *MI_Audio_GetCtxt();
MI_RET MI_AM_Bind(Chn_t *pSrcChn, Chn_t *pDestChn);
MI_RET MI_AM_UnBind(Chn_t *pSrcChn, Chn_t *pDestChn);
MI_RET MI_VM_Bind(S32 ViChn, S32 VeChn);
MI_RET MI_VM_UnBind(S32 ViChn, S32 VeChn);

#endif
