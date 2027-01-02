#ifndef _MI_AUDIO_OMXIL_H_
#define _MI_AUDIO_OMXIL_H_

#include "mi_audio_type.h"
#include "mi_common.h"
#include "mi_queue.h"
#include "OMX_Core.h"
#include "OMX_Types.h"

typedef struct _BufferList BufferList;

typedef enum _OMX_PIPE_S
{
    MI_OMXIL_UNKNOWN = -1,
    MI_OMXIL_PIPE_AI = 0,
    MI_OMXIL_PIPE_AENC = 1,
    MI_OMXIL_PIPE_ADEC = 2,
    MI_OMXIL_PIPE_AO = 3,
    MI_OMXIL_PIPE_MAX = 255,
} Omx_Pipe_e;

struct _BufferList
{
    OMX_BUFFERHEADERTYPE *pBufHdr;
    OMX_BUFFERHEADERTYPE *pOrigBufHdr;
    BufferList *pNextBuf;
};

typedef enum _AudioInitType_e
{
    AUDIO_INIT_TYPE_AI = 0,
    AUDIO_INIT_TYPE_AO = 1,
    AUDIO_INIT_TYPE_ALL = 2,
} AudioInitType_e;

typedef struct _T_ASPL_PortCond
{
    BOOL bEnable;
    ChannelMode_e mode;
    OMX_U32 chnID;
    OMX_U32 bufferLen;
    BOOL IsInUse;
} PortCond_t;

typedef struct _T_SourceComp
{
    AioDevAttr_t AudioAttr;
    AUDIO_DEV AudioDevId;
    BOOL bEnable;
    ChannelMode_e mode;
    OMX_STATETYPE eSourceCompState;
    OMX_HANDLETYPE hSourceComp;
    mi_queue_t *pInputportQueue;
    mi_queue_t *pOutputportQueue;
    OMX_BUFFERHEADERTYPE *pInputBufferHdr[4];
    OMX_BUFFERHEADERTYPE *pOutputBufferHdr[4];
} SourceComp_t;

typedef struct _T_FilterComp
{
    S32 streamFd[2];
    AencDevAttr_t aencdevattr;
    PortCond_t FILTERport;
    OMX_HANDLETYPE hFilterComp;
    OMX_STATETYPE eFilterCompState;
    mi_queue_t *pInputportQueue;
    mi_queue_t *pOutputportQueue;
    OMX_BUFFERHEADERTYPE *pInputBufferHdr[4];
    OMX_BUFFERHEADERTYPE *pOutputBufferHdr[4];
} FilterComp_t;

typedef struct _T_ASPLComp
{
    S32 streamFd[4][2];
    AioChnAttr_t AudioAttr;
    OMX_HANDLETYPE hSplitComp;
    PortCond_t ASPLportcond[4];
    OMX_STATETYPE eASPLCompState;
    mi_queue_t *pInputportQueue;
    mi_queue_t *pOutputportQueue[4];
    OMX_BUFFERHEADERTYPE *pInputBufferHdr[4];
    OMX_BUFFERHEADERTYPE *pOutputBufferHdr[4][4];
} ASPLComp_t;

typedef struct _T_SinkComp
{
    S32 streamFd[2];
    BOOL StopFlag;
    AioDevAttr_t AudioAttr;
    AUDIO_DEV AudioDevId;
    PortCond_t SINKportcond;
    OMX_HANDLETYPE hSinkComp;
    OMX_STATETYPE eSinkCompState;
    mi_queue_t *pInputportQueue;
    mi_queue_t *pOutputportQueue;
    OMX_BUFFERHEADERTYPE *pInputBufferHdr[4];
    OMX_BUFFERHEADERTYPE *pOutputBufferHdr[4];
} SinkComp_t;

typedef struct _T_DecComp
{
    S32 streamFd[2];
    BOOL StopFlag;
    AencDevAttr_t aencdevattr;
    PortCond_t Decport;
    OMX_HANDLETYPE hDecComp;
    OMX_STATETYPE eDecCompState;
    mi_queue_t *pInputportQueue;
    mi_queue_t *pOutputportQueue;
    OMX_BUFFERHEADERTYPE *pInputBufferHdr[4];
    OMX_BUFFERHEADERTYPE *pOutputBufferHdr[4];
} DecComp_t;

typedef struct _T_EchoComp
{
    OMX_HANDLETYPE hEchoComp;
    OMX_STATETYPE eEchoCompState;
    mi_queue_t *pInputportQueue;
    mi_queue_t *pOutputportQueue;
    OMX_BUFFERHEADERTYPE *pInputBufferHdr[4];
    OMX_BUFFERHEADERTYPE *pOutputBufferHdr[4];
} EchoComp_t;

typedef struct _ILClientCtxt
{
    SourceComp_t ObjSource;
    EchoComp_t ObjEcho;
    ASPLComp_t ObjSplit;
    FilterComp_t ObjFilter[4];
    DecComp_t ObjDec;
    SinkComp_t ObjSink;
    BOOL ASPLbEnable;
    BOOL AObEnable;
    OMX_S32 nOutBufReadyCount[4];
    OMX_S32 nSplit2OutBufReadyCount[4];
    OMX_U32 nBufDoneCalls;
    OMX_U32 nOutBufferCount;
    OMX_U32 nAecOutBufferCount;
    OMX_U32 nSplitOutBufferCount;
    OMX_U32 nSourceInBufCount;
    OMX_U32 nDecInBufCount;
    OMX_U32 AItoASPLTunnelflag;
    OMX_U32 AItoASPLIdleflag;
    OMX_U32 Bufferlen;
    OMX_BOOL bEOS;
    OMX_STATETYPE eEchoCompState;
    OMX_STATETYPE eDecCompState;
    OMX_STATETYPE eSinkCompState;
    MI_HANDLE hStateSetEvent;
    MI_HANDLE hPortOpEvent;
    MI_HANDLE hStopEvent;
    MI_HANDLE hFillBufDoneEvent[4];
    MI_HANDLE hEmptyBufDoneEvent;
    MI_HANDLE hFillBufDoneEvent_split[4];
    BOOL bDecCompIsTunnel;
    MI_HANDLE hOutLock;
    MI_HANDLE hSourceInLock;
    MI_HANDLE hDecInLock;
    BufferList *pDecOutBufferList;
    BufferList *pSinkInBufferList;
    BufferList *pDataOutBufferList;
    mi_queue_t *pDataOutBufferQueue;
    mi_queue_t *pAecInBufferQueue;
    mi_queue_t *pAecOutBufferQueue;
    mi_queue_t *pDecInBufferQueue;
    mi_queue_t *pDecOutBufferQueue;
    mi_queue_t *pSinkInBufferQueue;
    mi_queue_t *pSinkOutBufferQueue;
    OMX_U32 ToStateCondition;
    OMX_U32 CurStateCondition;
    OMX_U32 ToPortCondition;
    OMX_U32 CurPortCondition;
    OMX_U32 DecCompTunnelPort;
    OMX_U32 SinkCompTunnelPort;
    OMX_CALLBACKTYPE sCallbacks;
    U32 nAdecStreamReadByte;
    U32 nAdecStreamLen;
    U8 *pAdecStream;
    pfnAdecStreamDoneCB pAdecDoneCallback;
    void *pCallbackParam;
    S32 sBlockAdec;
    U32 nAecReadyCount;
    BOOL bEnableAec;
    BOOL bEnableANR;
    BOOL bEnableAGC;
    BOOL bEnableWNR;
    BOOL bEnableEQ;
    BOOL bNeedSyncAV;
} ILClientCtxt;

typedef struct ENC_STREAM_S
{
    OMX_BUFFERHEADERTYPE *pStream;
    OMX_U8 *BufAddr;
    OMX_U32 BufLen;
    OMX_TICKS TimeStamp;
    OMX_U32 seq;
} EncStream;

typedef enum _AudioBindType_e
{
    AUDIO_BIND_TYPE_NONE = 0,
    AUDIO_BIND_TYPE_AI_AENC = 1,
    AUDIO_BIND_TYPE_ADEC_AO = 2,
    AUDIO_BIND_TYPE_NUM = 3,
} AudioBindType_e;

void MI_OMXIL_AUDIO_DeInit(ILClientCtxt *pCtxt, AudioInitType_e eInitType);
void MI_OMXIL_AUDIO_Init(ILClientCtxt *pCtxt);
void MI_OMX_AO_SET_Chn_Attr(ILClientCtxt *pCtxt, PortCond_t *tPortCond);
void MI_OMX_AO_GET_Chn_Attr(ILClientCtxt *pCtxt, PortCond_t *tPortCond);
void MI_OMXIL_AO_GET_DevAttr(ILClientCtxt *pCtxt, AUDIO_DEV AudioDevId, AioDevAttr_t *pstAttr);
void MI_OMXIL_AO_SET_DevAttr(ILClientCtxt *pCtxt, AUDIO_DEV AudioDevId, const AioDevAttr_t *pstAttr);
void MI_OMXIL_AI_SET_DevAttr(ILClientCtxt *pCtxt, AUDIO_DEV AudioDevId, const AioDevAttr_t *pstAttr);
void MI_OMXIL_AI_GET_DevAttr(ILClientCtxt *pCtxt, AUDIO_DEV AudioDevId, AioDevAttr_t *pstAttr);
void MI_OMX_AI_SET_Chn_Attr(ILClientCtxt *pCtxt, PortCond_t *tPortCond);
void MI_OMX_AI_GET_Chn_Attr(ILClientCtxt *pCtxt, PortCond_t *tPortCond);
OMX_ERRORTYPE MI_OMXIL_AO_Enable(ILClientCtxt *pCtxt, OMX_BOOL bToBeConnect);
OMX_ERRORTYPE MI_OMXIL_AO_Disable(ILClientCtxt *pCtxt);
OMX_ERRORTYPE MI_OMXIL_AO_Enable_Chn(ILClientCtxt *pCtxt, OMX_U32 Chn);
OMX_ERRORTYPE MI_OMXIL_AO_Disable_Chn(ILClientCtxt *pCtxt, OMX_U32 Chn);
OMX_ERRORTYPE MI_OMXIL_AO_SendFrame(ILClientCtxt *pCtxt, OMX_U32 Chn, AudioFrame_t *pFrame, S32 sBlock, AdecCallback_t *pCallback);
OMX_ERRORTYPE MI_OMXIL_AI_GetFrame(ILClientCtxt *pCtxt, OMX_U32 Chn, EncStream *pFrame, S32 MilliSec);
OMX_ERRORTYPE MI_OMXIL_AI_Enable(ILClientCtxt *pCtxt, OMX_BOOL bToBeConnect);
OMX_ERRORTYPE MI_OMXIL_AI_Disable(ILClientCtxt *pCtxt);
OMX_ERRORTYPE MI_OMXIL_AI_Enable_Chn(ILClientCtxt *pCtxt, OMX_U32 Chn, OMX_BOOL Enable, ChannelMode_e mode);
OMX_ERRORTYPE MI_OMXIL_AI_Disable_Chn(ILClientCtxt *pCtxt, OMX_U32 Chn, OMX_BOOL Enable, ChannelMode_e mode);
OMX_ERRORTYPE MI_OMXIL_AENC_Create_Chn(ILClientCtxt *pCtxt, AencChnAttr_t *pstAttr, OMX_U32 Chn);
OMX_ERRORTYPE MI_OMXIL_AENC_Destroy_Chn(ILClientCtxt *pCtxt, OMX_U32 AeChn);
OMX_ERRORTYPE MI_OMXIL_FREE_HANDLE(ILClientCtxt *pCtxt, OMX_U32 AeChn, ChnType_e type);
OMX_ERRORTYPE MI_OMXIL_AENC_GetStream(ILClientCtxt *pCtxt, EncStream *pStream, OMX_S32 MilliSec, OMX_S32 chn);
OMX_ERRORTYPE MI_OMXIL_AENC_ReleaseStream(ILClientCtxt *pCtxt, EncStream *pStream, OMX_S32 chn);
OMX_ERRORTYPE MI_OMXIL_AENC_SendFrame(ILClientCtxt *pCtxt, AudioFrame_t *pFrame, OMX_U32 Chn);
OMX_ERRORTYPE MI_OMXIL_ADEC_Create_Chn(ILClientCtxt *pCtxt, OMX_U32 Chn, AdecChnAttr_t *pstAttr);
OMX_ERRORTYPE MI_OMXIL_ADEC_Destroy_Chn(ILClientCtxt *pCtxt, OMX_S32 AdChn);
OMX_ERRORTYPE MI_OMXIL_ADEC_GetFrame(ILClientCtxt *pCtxt, OMX_U32 Chn, AudioFrame_t *pFrame, S32 MilliSec);
OMX_ERRORTYPE MI_OMXIL_ADEC_SendStream(ILClientCtxt *pCtxt, AudioStream_t *pStream, S32 sBlock, AdecCallback_t *pCallback, OMX_U32 AdChn);
OMX_ERRORTYPE MI_OMXIL_SYS_Connect(ILClientCtxt *pCtxt, OMX_U32 src_chn, OMX_U32 dest_chn, AudioBindType_e eBindType, OMX_U32 encodercount);
OMX_ERRORTYPE MI_OMXIL_SYS_UnConnect(ILClientCtxt *pCtxt, OMX_U32 src_chn, OMX_U32 dest_chn, AudioBindType_e eBindType);
OMX_ERRORTYPE MI_OMXIL_AENC_StartStream(ILClientCtxt *pCtxt, OMX_S32 chn);
OMX_ERRORTYPE MI_OMXIL_AI_EnableAec(ILClientCtxt *pCtxtAI, ILClientCtxt *pCtxtAO, BOOL bEnable);
OMX_ERRORTYPE MI_OMXIL_AI_ReleaseStream(OMX_HANDLETYPE hASPLComp, EncStream *pstFrm);
OMX_ERRORTYPE MI_OMXIL_AI_StartStream(ILClientCtxt *pCtxt, OMX_S32 Aichn);
OMX_ERRORTYPE MI_OMXIL_AI_EnableANR(ILClientCtxt *pCtxt, BOOL bEnable);
OMX_ERRORTYPE MI_OMXIL_AI_EnableAGC(ILClientCtxt *pCtxt, BOOL bEnable);
OMX_ERRORTYPE MI_OMXIL_AI_EnableWNR(ILClientCtxt *pCtxt, BOOL bEnable);
OMX_ERRORTYPE MI_OMXIL_AI_EnableEQ(ILClientCtxt *pCtxt, BOOL bEnable);
OMX_ERRORTYPE MI_OMX_AI_SetVqeAttr(ILClientCtxt *pCtxt, AI_VQE_CONFIG *pVqeConfig);
OMX_ERRORTYPE MI_OMX_AI_GetVqeAttr(ILClientCtxt *pCtxt, AI_VQE_CONFIG *pVqeConfig);
OMX_ERRORTYPE MI_OMX_AI_GetRTVolume(ILClientCtxt *pCtxt, U16 *pRTVolume);
OMX_ERRORTYPE MI_OMX_AI_SetADC(ILClientCtxt *pCtxt, AiAdcConfig_t *pAdc);
OMX_ERRORTYPE MI_OMX_AI_GetADC(ILClientCtxt *pCtxt, AiAdcConfig_t *pAdc);
S32 MI_OMXIL_AI_GetFD(ILClientCtxt *pCtxt, OMX_S32 chn);
S32 MI_OMXIL_AENC_GetFD(ILClientCtxt *pCtxt, OMX_S32 chn);
S32 MI_OMXIL_CreatePIPE(ILClientCtxt *pCtxt, OMX_U32 chn, Omx_Pipe_e PipeModule);
S32 MI_OMXIL_DestroyPIPE(ILClientCtxt *pCtxt, OMX_U32 chn, Omx_Pipe_e PipeModule);
S32 MI_OMXIL_Audio_ReadPipe(Omx_Pipe_e PipeModule, ILClientCtxt *pCtxt, OMX_U32 chn, void *buf, int byte);

#endif
