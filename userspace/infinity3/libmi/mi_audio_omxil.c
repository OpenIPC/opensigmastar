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

OMX_ERRORTYPE MI_OMXIL_AllocateBuffers(ILClientCtxt *pCtxt, OMX_HANDLETYPE hComponent, OMX_PARAM_PORTDEFINITIONTYPE *pPortDef, OMX_U32 iChn);
OMX_ERRORTYPE MI_OMXIL_DeInitBuffer(ILClientCtxt *pCtxt, OMX_HANDLETYPE hComponent, OMX_U32 PortIndex, OMX_U32 DirInOut, OMX_U32 ichn);
OMX_ERRORTYPE MI_OMXIL_EventHandler(OMX_HANDLETYPE hComponent, OMX_PTR pAppData, OMX_EVENTTYPE eEvent, OMX_U32 nData1, OMX_U32 nData2, OMX_PTR pEventData);
OMX_ERRORTYPE MI_OMXIL_FillBufferDone(OMX_HANDLETYPE hComponent, OMX_PTR pAppData, OMX_BUFFERHEADERTYPE *pBuffer);
OMX_ERRORTYPE MI_OMXIL_EmptyBufferDone(OMX_HANDLETYPE hComponent, OMX_PTR pAppData, OMX_BUFFERHEADERTYPE *pBuffer);
OMX_ERRORTYPE MI_OMXIL_Sink_Init(ILClientCtxt *pCtxt);
OMX_ERRORTYPE MI_OMXIL_Source_Init(ILClientCtxt *pCtxt);
OMX_ERRORTYPE MI_OMXIL_ASPL_Disable_chn(ILClientCtxt *pCtxt, OMX_U32 Chn);
OMX_ERRORTYPE MI_OMXIL_ASPL_Enable_chn(ILClientCtxt *pCtxt, OMX_U32 Chn);
OMX_ERRORTYPE MI_OMXIL_AENC_GetHandle_by_Chn(ILClientCtxt *pCtxt, AencChnAttr_t *pstAttr, OMX_U32 Chn);
S32 MI_OMXIL_Audio_WritePipe(Omx_Pipe_e PipeModule, ILClientCtxt *pCtxt, OMX_U32 chn, void *buf, int byte);
OMX_ERRORTYPE MI_OMXIL_ADEC_GetHandle_by_Chn(ILClientCtxt *pCtxt, AdecChnAttr_t *pstAttr, OMX_U32 Chn);
static OMX_U32 _SELCET_PORT(OMX_U32 chn, OMX_BOOL bEnable);
OMX_ERRORTYPE MI_OMXIL_AECHO_Init(ILClientCtxt *pCtxt);
OMX_ERRORTYPE MI_OMXIL_Splitter_Init(ILClientCtxt *pCtxt);
OMX_ERRORTYPE MI_OMX_SetupAudioSinkComp(OMX_HANDLETYPE hAComp, ChannelMode_e mode, OMX_U32 bufferLen, OMX_U32 BitsPerSample, OMX_U32 Channels, OMX_U32 SamplingRate);
OMX_ERRORTYPE MI_OMX_SetupAudioCaptureComp(OMX_HANDLETYPE hAComp, OMX_U32 BitsPerSample, OMX_U32 Channels, OMX_U32 SamplingRate, OMX_BOOL AbsTimeMode);
OMX_ERRORTYPE MI_OMX_SetupAudioEncComp(OMX_HANDLETYPE hAENComp, AencChnAttr_t *attr, OMX_U32 Aechn, OMX_U32 nBufferlen);
OMX_ERRORTYPE MI_OMX_SetupAudioDecComp(OMX_HANDLETYPE hADECComp, AdecChnAttr_t *pstAttr, OMX_U32 nBufferlen, OMX_U32 Chn);
OMX_ERRORTYPE MI_OMX_SetupAudioEchoCanComp(OMX_HANDLETYPE hAEComp, OMX_U32 nChannels, OMX_U32 SampleRate, OMX_U32 bitWidth, ChannelType_e sndchn);
OMX_ERRORTYPE MI_OMX_SetupAudioSplitterComp(OMX_HANDLETYPE hASPLComp, OMX_U32 bufferLen, OMX_U32 nChannels, OMX_U32 SampleRate, OMX_U32 bitWidth);

static pthread_mutex_t g_tAdecMutex;
static pthread_cond_t g_tAdecCdition;
int flag_Send;

#define AUDIO_BUFFER_COUNT 4
#define WAIT_FOREVER 0xffffffff
#define SEND_FRAME_WAIT 1000 /* ms */

/* leave the function with the error of an OMX call */
#define CHECK_OMX(module, err, what) \
    do \
    { \
        if (err != OMX_ErrorNone) \
        { \
            LOG_ERROR(module, what ",ERR = %d,line:%d function:%s\n", err, __LINE__, __func__); \
            return err; \
        } \
    } while (0)

/* leave the function if the component did not answer; what is empty or one of the texts below */
#define CHECK_TIMEOUT(module, bTimeout, what) \
    do \
    { \
        if (bTimeout == TRUE) \
        { \
            LOG_ERROR(module, what "%s,Timeout.%d\n", __func__, __LINE__); \
            return OMX_ErrorTimeout; \
        } \
    } while (0)
#define TO_IDLE "Timeout transitioning component state to IDLE state."
#define TO_EXE "Timeout transitioning component state to EXE state."
#define TO_LOADED "Timeout transitioning component state to LOADED state."

#define CHECK_SET(module, err) \
    do \
    { \
        if (err != OMX_ErrorNone) \
        { \
            LOG_ERROR(module, " %s:%d, error:0x%x\n", __func__, __LINE__, err); \
            return err; \
        } \
    } while (0)

/* the events that MI_OMXIL_EventHandler has to see before it wakes up the caller */
static inline void _ExpectState(ILClientCtxt *pCtxt, OMX_U32 nCondition)
{
    MI_OS_EventReset(pCtxt->hStateSetEvent);
    pCtxt->CurStateCondition = 0;
    pCtxt->ToStateCondition = nCondition;
}

static inline void _ExpectPort(ILClientCtxt *pCtxt, OMX_U32 nCondition)
{
    MI_OS_EventReset(pCtxt->hPortOpEvent);
    pCtxt->CurPortCondition = 0;
    pCtxt->ToPortCondition = nCondition;
}

static inline void _GetPortDef(OMX_HANDLETYPE hComp, OMX_U32 nPortIndex, OMX_PARAM_PORTDEFINITIONTYPE *pPortDef)
{
    _setHeader(pPortDef, sizeof(*pPortDef));
    pPortDef->nPortIndex = nPortIndex;
    OMX_GetParameter(hComp, OMX_IndexParamPortDefinition, pPortDef);
}

static inline OMX_ERRORTYPE _GetPcm(OMX_HANDLETYPE hComp, OMX_U32 nPortIndex, OMX_AUDIO_PARAM_PCMMODETYPE *pPcm)
{
    _setHeader(pPcm, sizeof(*pPcm));
    pPcm->nPortIndex = nPortIndex;
    return OMX_GetParameter(hComp, OMX_IndexParamAudioPcm, pPcm);
}

static inline void _KeepBuffer(mi_queue_t **ppQueue, mi_queue_t *pBufferQueue, OMX_BUFFERHEADERTYPE **ppList, OMX_BUFFERHEADERTYPE *pBufferHdr)
{
    if (*ppQueue == NULL)
        *ppQueue = pBufferQueue;
    *ppList = pBufferHdr;
}

OMX_ERRORTYPE MI_OMXIL_AllocateBuffers(ILClientCtxt *pCtxt, OMX_HANDLETYPE hComponent, OMX_PARAM_PORTDEFINITIONTYPE *pPortDef, OMX_U32 iChn)
{
    OMX_BUFFERHEADERTYPE *pBufferHdr = NULL;
    mi_queue_t *pBufferQueue;
    OMX_ERRORTYPE eError;
    OMX_U32 i;
    int nFiltercount;

    pBufferQueue = malloc(sizeof(*pBufferQueue));
    if (pBufferQueue == NULL)
    {
        LOG_ERROR(DBG_MODULE_SYS, "mi_sys_malloc failed.line:%d\n", __LINE__);
        return 5;
    }
    eError = mi_queue_init(pBufferQueue);
    if (eError != OMX_ErrorNone)
    {
        LOG_DEBUG(DBG_MODULE_SYS, "allocate bufferqueue error:%d line:%d\n", eError, __LINE__);
        return eError;
    }

    for (i = 0; i < pPortDef->nBufferCountActual; i++)
    {
        eError = OMX_AllocateBuffer(hComponent, &pBufferHdr, pPortDef->nPortIndex, 0, pPortDef->nBufferSize);
        if (eError != OMX_ErrorNone)
        {
            LOG_DEBUG(DBG_MODULE_SYS, "Allocate fail eError:0x%x,line:%d\n", eError, __LINE__);
            return eError;
        }
        eError = mi_queue(pBufferQueue, pBufferHdr);
        if (eError == -1)
        {
            LOG_ERROR(DBG_MODULE_SYS, "mi_queue failed,line:%d\n", __LINE__);
            return eError;
        }
        LOG_DEBUG(DBG_MODULE_SYS, "pPortDef->eDir:%d,line:%d\n", pPortDef->eDir, __LINE__);

        if (pPortDef->eDir == OMX_DirInput)
        {
            if (pBufferHdr->nAllocLen != pPortDef->nBufferSize || pBufferHdr->pBuffer == NULL || pBufferHdr->nInputPortIndex != pPortDef->nPortIndex)
                pBufferHdr->nOutputPortIndex = 0xfffffffe;
            LOG_DEBUG(DBG_MODULE_SYS, "OMX_AllocateBuffer OMX_DirInput:%p,line:%d\n", pBufferHdr, __LINE__);
            for (nFiltercount = 0; nFiltercount < 4; nFiltercount++)
            {
                if (pCtxt->ObjFilter[nFiltercount].hFilterComp == hComponent)
                {
                    _KeepBuffer(&pCtxt->ObjFilter[iChn].pInputportQueue, pBufferQueue, &pCtxt->ObjFilter[iChn].pInputBufferHdr[i], pBufferHdr);
                    break;
                }
            }
            if (pCtxt->ObjEcho.hEchoComp == hComponent)
                _KeepBuffer(&pCtxt->ObjEcho.pInputportQueue, pBufferQueue, &pCtxt->ObjEcho.pInputBufferHdr[i], pBufferHdr);
            if (pCtxt->ObjSource.hSourceComp == hComponent)
                _KeepBuffer(&pCtxt->ObjSource.pInputportQueue, pBufferQueue, &pCtxt->ObjSource.pInputBufferHdr[i], pBufferHdr);
            if (pCtxt->ObjDec.hDecComp == hComponent)
                _KeepBuffer(&pCtxt->ObjDec.pInputportQueue, pBufferQueue, &pCtxt->ObjDec.pInputBufferHdr[i], pBufferHdr);
            if (pCtxt->ObjSplit.hSplitComp == hComponent)
                _KeepBuffer(&pCtxt->ObjSplit.pInputportQueue, pBufferQueue, &pCtxt->ObjSplit.pInputBufferHdr[i], pBufferHdr);
            if (pCtxt->ObjSink.hSinkComp == hComponent)
                _KeepBuffer(&pCtxt->ObjSink.pInputportQueue, pBufferQueue, &pCtxt->ObjSink.pInputBufferHdr[i], pBufferHdr);
        }
        else
        {
            if (pBufferHdr->nAllocLen != pPortDef->nBufferSize || pBufferHdr->pBuffer == NULL || pBufferHdr->nOutputPortIndex != pPortDef->nPortIndex)
                pBufferHdr->nInputPortIndex = 0xfffffffe;
            LOG_DEBUG(DBG_MODULE_SYS, "OMX_AllocateBuffer OMX_DirOutput:%p,line:%d\n", pBufferHdr, __LINE__);
            for (nFiltercount = 0; nFiltercount < 4; nFiltercount++)
            {
                if (pCtxt->ObjFilter[nFiltercount].hFilterComp == hComponent)
                {
                    _KeepBuffer(&pCtxt->ObjFilter[iChn].pOutputportQueue, pBufferQueue, &pCtxt->ObjFilter[iChn].pOutputBufferHdr[i], pBufferHdr);
                    pCtxt->nOutBufferCount++;
                    break;
                }
            }
            if (pCtxt->ObjEcho.hEchoComp == hComponent)
            {
                _KeepBuffer(&pCtxt->pAecOutBufferQueue, pBufferQueue, &pCtxt->ObjEcho.pOutputBufferHdr[i], pBufferHdr);
                pCtxt->nAecOutBufferCount++;
            }
            if (pCtxt->ObjSource.hSourceComp == hComponent)
                _KeepBuffer(&pCtxt->ObjSource.pOutputportQueue, pBufferQueue, &pCtxt->ObjSource.pOutputBufferHdr[i], pBufferHdr);
            if (pCtxt->ObjSplit.hSplitComp == hComponent)
            {
                _KeepBuffer(&pCtxt->ObjSplit.pOutputportQueue[iChn], pBufferQueue, &pCtxt->ObjSplit.pOutputBufferHdr[iChn][i], pBufferHdr);
                pCtxt->nSplitOutBufferCount++;
            }
        }
    }
    return OMX_ErrorNone;
}

static OMX_ERRORTYPE _FreePortBuffers(OMX_HANDLETYPE hComponent, OMX_U32 PortIndex, OMX_BUFFERHEADERTYPE **ppBufferHdr, mi_queue_t **ppQueue)
{
    OMX_ERRORTYPE eError = OMX_ErrorNone;
    int iBufferCount;

    for (iBufferCount = 0; iBufferCount < AUDIO_BUFFER_COUNT; iBufferCount++)
    {
        eError = OMX_FreeBuffer(hComponent, PortIndex, ppBufferHdr[iBufferCount]);
        if (eError == OMX_ErrorInvalidState)
        {
            LOG_DEBUG(DBG_MODULE_AENC, "FreeBuffer err:0x%x,line:%d\n", eError, __LINE__);
            eError = OMX_ErrorNone;
        }
    }
    mi_queue_deinit(*ppQueue);
    free(*ppQueue);
    *ppQueue = NULL;
    return eError;
}

OMX_ERRORTYPE MI_OMXIL_DeInitBuffer(ILClientCtxt *pCtxt, OMX_HANDLETYPE hComponent, OMX_U32 PortIndex, OMX_U32 DirInOut, OMX_U32 ichn)
{
    OMX_ERRORTYPE eError = OMX_ErrorNone;

    if (DirInOut == 0)
    {
        if (pCtxt->ObjFilter[ichn].hFilterComp == hComponent)
            eError = _FreePortBuffers(hComponent, PortIndex, pCtxt->ObjFilter[ichn].pInputBufferHdr, &pCtxt->ObjFilter[ichn].pInputportQueue);
        if (pCtxt->ObjDec.hDecComp == hComponent)
            eError = _FreePortBuffers(hComponent, PortIndex, pCtxt->ObjDec.pInputBufferHdr, &pCtxt->ObjDec.pInputportQueue);
        if (pCtxt->ObjSink.hSinkComp == hComponent)
            eError = _FreePortBuffers(hComponent, PortIndex, pCtxt->ObjSink.pInputBufferHdr, &pCtxt->ObjSink.pInputportQueue);
    }
    else if (DirInOut == 1)
    {
        if (pCtxt->ObjFilter[ichn].hFilterComp == hComponent)
        {
            if (pCtxt->nOutBufReadyCount[ichn] != AUDIO_BUFFER_COUNT)
                LOG_INFO(DBG_MODULE_AENC, "%s:%d, not all buffer(%lu) back to queue.\n", __func__, __LINE__, pCtxt->nOutBufReadyCount[ichn]);
            eError = _FreePortBuffers(hComponent, PortIndex, pCtxt->ObjFilter[ichn].pOutputBufferHdr, &pCtxt->ObjFilter[ichn].pOutputportQueue);
        }
        if (pCtxt->ObjSource.hSourceComp == hComponent)
            eError = _FreePortBuffers(hComponent, PortIndex, pCtxt->ObjSource.pOutputBufferHdr, &pCtxt->ObjSource.pOutputportQueue);
        if (pCtxt->ObjSplit.hSplitComp == hComponent)
        {
            if (pCtxt->nSplit2OutBufReadyCount[ichn] != AUDIO_BUFFER_COUNT)
                LOG_INFO(DBG_MODULE_AENC, "%s:%d, not all buffer(%lu) back to queue.\n", __func__, __LINE__, pCtxt->nSplit2OutBufReadyCount[ichn]);
            eError = _FreePortBuffers(hComponent, PortIndex + 1, pCtxt->ObjSplit.pOutputBufferHdr[ichn], &pCtxt->ObjSplit.pOutputportQueue[ichn]);
        }
        if (pCtxt->ObjDec.hDecComp == hComponent)
            eError = _FreePortBuffers(hComponent, PortIndex, pCtxt->ObjDec.pOutputBufferHdr, &pCtxt->ObjDec.pOutputportQueue);
    }
    return eError;
}

OMX_ERRORTYPE MI_OMXIL_EventHandler(OMX_HANDLETYPE hComponent, OMX_PTR pAppData, OMX_EVENTTYPE eEvent, OMX_U32 nData1, OMX_U32 nData2, OMX_PTR pEventData)
{
    ILClientCtxt *pCtxt = pAppData;
    MI_RET err;
    OMX_PARAM_COMPONENTROLETYPE paramRole;
    int i;

    if (pCtxt == NULL)
    {
        LOG_DEBUG(DBG_MODULE_SYS, "MI_OMXIL_EventHandler AppData is NULL,line:%d\n", __LINE__);
        return OMX_ErrorNone;
    }

    switch (eEvent)
    {
    case OMX_EventCmdComplete:
        switch (nData1)
        {
        case OMX_CommandStateSet:
            LOG_DEBUG(DBG_MODULE_SYS, "Component(%p) state %lu OMX_CommandStateSet.line:%d\n", hComponent, nData2, __LINE__);
            if (pCtxt->ObjSource.hSourceComp == hComponent)
            {
                pCtxt->ObjSource.eSourceCompState = nData2;
                LOG_DEBUG(DBG_MODULE_SYS, "Set Done eSourceCompState:%d,line:%d\n", pCtxt->ObjSource.eSourceCompState, __LINE__);
                if (pCtxt->ObjSource.eSourceCompState == OMX_StateLoaded)
                    pCtxt->CurStateCondition |= 0x3;
                else if (pCtxt->ObjSource.eSourceCompState == OMX_StateIdle)
                    pCtxt->CurStateCondition |= 0x1;
                else if (pCtxt->ObjSource.eSourceCompState == OMX_StateExecuting)
                    pCtxt->CurStateCondition |= 0x2;
            }
            for (i = 0; i < 4; i++)
            {
                if (hComponent != NULL && pCtxt->ObjFilter[i].hFilterComp == hComponent)
                {
                    pCtxt->ObjFilter[i].eFilterCompState = nData2;
                    LOG_DEBUG(DBG_MODULE_SYS, "Set Done eFilterCompState[%d]:%d,line:%d\n", i, pCtxt->ObjFilter[i].eFilterCompState, __LINE__);
                    if (pCtxt->ObjFilter[i].eFilterCompState == OMX_StateLoaded)
                        pCtxt->CurStateCondition |= 0x30;
                    else if (pCtxt->ObjFilter[i].eFilterCompState == OMX_StateIdle)
                        pCtxt->CurStateCondition |= 0x10;
                    else if (pCtxt->ObjFilter[i].eFilterCompState == OMX_StateExecuting)
                        pCtxt->CurStateCondition |= 0x20;
                    break;
                }
            }
            if (pCtxt->ObjEcho.hEchoComp == hComponent)
            {
                pCtxt->eEchoCompState = nData2;
                LOG_DEBUG(DBG_MODULE_SYS, "Set Done eEchoCompState:%d,line:%d\n", pCtxt->eEchoCompState, __LINE__);
                if (pCtxt->eEchoCompState == OMX_StateLoaded)
                    pCtxt->CurStateCondition |= 0x300;
                else if (pCtxt->eEchoCompState == OMX_StateIdle)
                    pCtxt->CurStateCondition |= 0x100;
                else if (pCtxt->eEchoCompState == OMX_StateExecuting)
                    pCtxt->CurStateCondition |= 0x200;
            }
            if (pCtxt->ObjDec.hDecComp == hComponent)
            {
                pCtxt->ObjDec.eDecCompState = nData2;
                LOG_DEBUG(DBG_MODULE_SYS, "Set Done hDecCompState:%d,line:%d\n", pCtxt->ObjDec.eDecCompState, __LINE__);
                if (pCtxt->ObjDec.eDecCompState == OMX_StateLoaded)
                    pCtxt->CurStateCondition |= 0x3000;
                else if (pCtxt->ObjDec.eDecCompState == OMX_StateIdle)
                    pCtxt->CurStateCondition |= 0x1000;
                else if (pCtxt->ObjDec.eDecCompState == OMX_StateExecuting)
                    pCtxt->CurStateCondition |= 0x2000;
            }
            if (pCtxt->ObjSink.hSinkComp == hComponent)
            {
                pCtxt->ObjSink.eSinkCompState = nData2;
                LOG_DEBUG(DBG_MODULE_SYS, "Set Done hSinkCompState:%d,line:%d\n", pCtxt->ObjSink.eSinkCompState, __LINE__);
                if (pCtxt->ObjSink.eSinkCompState == OMX_StateLoaded)
                    pCtxt->CurStateCondition |= 0x30000;
                else if (pCtxt->ObjSink.eSinkCompState == OMX_StateIdle)
                    pCtxt->CurStateCondition |= 0x10000;
                else if (pCtxt->ObjSink.eSinkCompState == OMX_StateExecuting)
                    pCtxt->CurStateCondition |= 0x20000;
            }
            if (pCtxt->ObjSplit.hSplitComp == hComponent)
            {
                pCtxt->ObjSplit.eASPLCompState = nData2;
                LOG_DEBUG(DBG_MODULE_SYS, "Set Done hSplitCompState:%d,line:%d\n", pCtxt->ObjSplit.eASPLCompState, __LINE__);
                if (pCtxt->ObjSplit.eASPLCompState == OMX_StateLoaded)
                    pCtxt->CurStateCondition |= 0x300000;
                else if (pCtxt->ObjSplit.eASPLCompState == OMX_StateIdle)
                    pCtxt->CurStateCondition |= 0x100000;
                else if (pCtxt->ObjSplit.eASPLCompState == OMX_StateExecuting)
                    pCtxt->CurStateCondition |= 0x200000;
            }
            if (pCtxt->ToStateCondition == (pCtxt->CurStateCondition & pCtxt->ToStateCondition))
            {
                LOG_DEBUG(DBG_MODULE_SYS, "Set Done pCtxt->CurStateCondition:%lu,line:%d\n", pCtxt->CurStateCondition, __LINE__);
                MI_OS_EventSet(pCtxt->hStateSetEvent);
            }
            break;
        case OMX_CommandFlush:
            LOG_DEBUG(DBG_MODULE_SYS, "Component(%p) port %lu OMX_CommandFlush.line:%d\n", hComponent, nData2, __LINE__);
            for (i = 0; i < 4; i++)
            {
                if (hComponent != NULL && pCtxt->ObjFilter[i].hFilterComp == hComponent)
                {
                    if (nData2 == 0)
                        pCtxt->CurPortCondition |= 0x1;
                    else if (nData2 == 1)
                        pCtxt->CurPortCondition |= 0x2;
                    break;
                }
            }
            if (pCtxt->ObjDec.hDecComp == hComponent)
            {
                if (nData2 == 0)
                    pCtxt->CurPortCondition |= 0x8;
                else if (nData2 == 1)
                    pCtxt->CurPortCondition |= 0x9;
            }
            if (pCtxt->ObjSink.hSinkComp == hComponent)
            {
                if (nData2 == 0)
                    pCtxt->CurPortCondition |= 0xa;
            }
            if (pCtxt->ObjSplit.hSplitComp == hComponent)
            {
                if (nData2 == 0)
                    pCtxt->CurPortCondition |= 0x3;
                else if (nData2 == 1)
                    pCtxt->CurPortCondition |= 0x4;
                else if (nData2 == 2)
                    pCtxt->CurPortCondition |= 0x5;
                else if (nData2 == 3)
                    pCtxt->CurPortCondition |= 0x6;
                else if (nData2 == 4)
                    pCtxt->CurPortCondition |= 0x7;
                printf("pCtxt->CurPortCondition = %lu\n", pCtxt->CurPortCondition);
            }
            if (pCtxt->ToPortCondition == (pCtxt->CurPortCondition & pCtxt->ToPortCondition))
            {
                MI_OS_EventSet(pCtxt->hPortOpEvent);
                LOG_DEBUG(DBG_MODULE_SYS, "port Flush success.\n");
            }
            break;
        case OMX_CommandPortDisable:
            LOG_DEBUG(DBG_MODULE_SYS, "Component(%p) port %lu OMX_CommandPortDisable.line:%d\n", hComponent, nData2, __LINE__);
            if (pCtxt->ObjSource.hSourceComp == hComponent)
            {
                if (nData2 == 0)
                    pCtxt->CurPortCondition |= 0x1;
            }
            for (i = 0; i < 4; i++)
            {
                if (hComponent != NULL && pCtxt->ObjFilter[i].hFilterComp == hComponent)
                {
                    if (nData2 == 0)
                        pCtxt->CurPortCondition |= 0x10;
                    else if (nData2 == 1)
                        pCtxt->CurPortCondition |= 0x30;
                    break;
                }
            }
            if (pCtxt->ObjDec.hDecComp == hComponent)
            {
                if (nData2 == 0)
                    pCtxt->CurPortCondition |= 0x100;
                else if (nData2 == 1)
                    pCtxt->CurPortCondition |= 0x1;
            }
            if (pCtxt->ObjSink.hSinkComp == hComponent)
            {
                if (nData2 == 0)
                    pCtxt->CurPortCondition |= 0x10;
            }
            if (pCtxt->ObjSplit.hSplitComp == hComponent)
            {
                if (nData2 == 0)
                    pCtxt->CurPortCondition |= 0x10;
                else if (nData2 == 1)
                    pCtxt->CurPortCondition |= 0x1;
                else if (nData2 == 2)
                    pCtxt->CurPortCondition |= 0x3;
                else if (nData2 == 3)
                    pCtxt->CurPortCondition |= 0x5;
                else if (nData2 == 4)
                    pCtxt->CurPortCondition |= 0x7;
            }
            if (pCtxt->ToPortCondition == (pCtxt->CurPortCondition & pCtxt->ToPortCondition))
            {
                MI_OS_EventSet(pCtxt->hPortOpEvent);
                LOG_DEBUG(DBG_MODULE_SYS, "port disable success.\n");
            }
            break;
        case OMX_CommandPortEnable:
            LOG_DEBUG(DBG_MODULE_SYS, "Component(%p) port %lu OMX_CommandPortEnable.line:%d\n", hComponent, nData2, __LINE__);
            if (pCtxt->ObjSource.hSourceComp == hComponent)
            {
                if (nData2 == 0)
                    pCtxt->CurPortCondition |= 0x2;
            }
            for (i = 0; i < 4; i++)
            {
                if (hComponent != NULL && pCtxt->ObjFilter[i].hFilterComp == hComponent)
                {
                    if (nData2 == 0)
                        pCtxt->CurPortCondition |= 0x20;
                    else if (nData2 == 1)
                        pCtxt->CurPortCondition |= 0x40;
                    break;
                }
            }
            if (pCtxt->ObjDec.hDecComp == hComponent)
            {
                if (nData2 == 0)
                    pCtxt->CurPortCondition |= 0x200;
                else if (nData2 == 1)
                    pCtxt->CurPortCondition |= 0x2;
            }
            if (pCtxt->ObjSink.hSinkComp == hComponent)
            {
                if (nData2 == 0)
                    pCtxt->CurPortCondition |= 0x20;
            }
            if (pCtxt->ObjSplit.hSplitComp == hComponent)
            {
                if (nData2 == 0)
                    pCtxt->CurPortCondition |= 0x20;
                else if (nData2 == 1)
                    pCtxt->CurPortCondition |= 0x2;
                else if (nData2 == 2)
                    pCtxt->CurPortCondition |= 0x4;
                else if (nData2 == 3)
                    pCtxt->CurPortCondition |= 0x6;
                else if (nData2 == 4)
                    pCtxt->CurPortCondition |= 0x8;
            }
            if (pCtxt->ToPortCondition == (pCtxt->CurPortCondition & pCtxt->ToPortCondition))
            {
                MI_OS_EventSet(pCtxt->hPortOpEvent);
                LOG_DEBUG(DBG_MODULE_SYS, "port enable success.\n");
            }
            break;
        default:
            break;
        }
        break;
    case OMX_EventBufferFlag:
        OMX_GetParameter(hComponent, OMX_IndexParamStandardComponentRole, &paramRole);
        LOG_DEBUG(DBG_MODULE_SYS, "Comp <%p> eEvent <%d> nData1 <%lu> nData2 <%lu>.line:%d\n", hComponent, eEvent, nData1, nData2, __LINE__);
        if (pCtxt->ObjSink.hSinkComp != hComponent)
        {
            err = MI_OS_EventSet(pCtxt->hStopEvent);
            if (err != MI_RET_SUCCESS)
                LOG_ERROR(DBG_MODULE_AI, "Release Stop Event Fail!! line:%d\n", __LINE__);
        }
        break;
    case OMX_EventMstarGetAlsaSinkTime:
    {
        AudioCtxt_t *pAudioCtxt = MI_Audio_GetCtxt();
        OMX_TIME_CONFIG_TIMESTAMPTYPE sRefTimeStamp;
        OMX_AUDIO_CONFIG_ECHOCANCELATIONTYPE sAec;

        _setHeader(&sRefTimeStamp, sizeof(sRefTimeStamp));
        if (pAudioCtxt == NULL || pAudioCtxt->pAIILCtxt == NULL)
            return OMX_ErrorComponentNotFound;
        if (pAudioCtxt->pAOILCtxt == NULL)
        {
            _setHeader(&sAec, sizeof(sAec));
            OMX_GetConfig(pCtxt->ObjEcho.hEchoComp, OMX_IndexConfigAudioEchoCancelation, &sAec);
            sAec.eEchoCancelation = OMX_AUDIO_EchoCanOff;
            OMX_SetConfig(pCtxt->ObjEcho.hEchoComp, OMX_IndexConfigAudioEchoCancelation, &sAec);
            return OMX_ErrorComponentNotFound;
        }
        if (pAudioCtxt->pAOILCtxt->ObjSink.hSinkComp == NULL || pAudioCtxt->pAIILCtxt->ObjEcho.hEchoComp == NULL)
            return OMX_ErrorComponentNotFound;
        OMX_GetConfig(pAudioCtxt->pAOILCtxt->ObjSink.hSinkComp, OMX_IndexConfigTimeCurrentAudioReference, &sRefTimeStamp);
        OMX_SetConfig(pAudioCtxt->pAIILCtxt->ObjEcho.hEchoComp, OMX_IndexConfigTimeCurrentAudioReference, &sRefTimeStamp);
        break;
    }
    case OMX_EventMstarCameraDebugInfoAvailable:
        break;
    default:
        _setHeader(&paramRole, sizeof(paramRole));
        OMX_GetParameter(hComponent, OMX_IndexParamStandardComponentRole, &paramRole);
        LOG_DEBUG(DBG_MODULE_SYS, "Comp <%s> eEvent <0x%x> nData1 <%lu> nData2 <%lu>.line:%d\n", paramRole.cRole, eEvent, nData1, nData2, __LINE__);
        break;
    }
    return OMX_ErrorNone;
}

OMX_ERRORTYPE MI_OMXIL_FillBufferDone(OMX_HANDLETYPE hComponent, OMX_PTR pAppData, OMX_BUFFERHEADERTYPE *pBuffer)
{
    ILClientCtxt *pCtxt = pAppData;
    OMX_U32 iEncodeChn;
    OMX_PARAM_COMPONENTROLETYPE paramRole;
    OMX_U32 outputport = pBuffer->nOutputPortIndex;
    int ichn;

    _setHeader(&paramRole, sizeof(paramRole));
    OMX_GetParameter(hComponent, OMX_IndexParamStandardComponentRole, &paramRole);
    if (pCtxt == NULL)
    {
        LOG_DEBUG(DBG_MODULE_SYS, "FillBufferDone AppData NULL!! line:%d\n", __LINE__);
        return OMX_ErrorNone;
    }

    /* ichn is 4 for the splitter: nOutBufReadyCount[4] is the counter of its first port */
    for (ichn = 0; ichn < 4; ichn++)
    {
        if (pCtxt->ObjFilter[ichn].hFilterComp == hComponent)
            break;
    }
    if ((U32)(&pCtxt->nOutBufReadyCount[0])[ichn] >= 16 && (U32)(&pCtxt->nSplit2OutBufReadyCount[0])[(int)outputport - 1] >= 16)
    {
        pCtxt->nBufDoneCalls++;
        LOG_DEBUG(DBG_MODULE_SYS, "Component returned more output buffers than expected.line:%d\n", __LINE__);
        return OMX_ErrorNone;
    }

    MI_OS_MutexLock(pCtxt->hOutLock);
    if (pCtxt->ObjSplit.hSplitComp == hComponent)
    {
        outputport--;
        pCtxt->nSplit2OutBufReadyCount[outputport]++;
        pCtxt->nBufDoneCalls++;
        if (pCtxt->ObjSplit.pOutputportQueue[outputport] != NULL)
        {
            mi_queue(pCtxt->ObjSplit.pOutputportQueue[outputport], pBuffer);
            MI_OMXIL_Audio_WritePipe(MI_OMXIL_PIPE_AI, pCtxt, outputport, &pBuffer, sizeof(pBuffer));
            MI_OS_EventSet(pCtxt->hFillBufDoneEvent_split[outputport]);
        }
        MI_OS_MutexUnlock(pCtxt->hOutLock);
        return OMX_ErrorNone;
    }

    (&pCtxt->nOutBufReadyCount[0])[ichn]++;
    pCtxt->nBufDoneCalls++;
    for (iEncodeChn = 0; iEncodeChn < 4; iEncodeChn++)
    {
        if (pCtxt->ObjFilter[iEncodeChn].hFilterComp == hComponent)
        {
            if (pCtxt->ObjFilter[iEncodeChn].pOutputportQueue != NULL)
            {
                mi_queue(pCtxt->ObjFilter[iEncodeChn].pOutputportQueue, pBuffer);
                MI_OMXIL_Audio_WritePipe(MI_OMXIL_PIPE_AENC, pCtxt, iEncodeChn, &pBuffer, sizeof(pBuffer));
                MI_OS_EventSet(pCtxt->hFillBufDoneEvent[iEncodeChn]);
            }
            MI_OS_MutexUnlock(pCtxt->hOutLock);
            break;
        }
    }
    return OMX_ErrorNone;
}

OMX_ERRORTYPE MI_OMXIL_EmptyBufferDone(OMX_HANDLETYPE hComponent, OMX_PTR pAppData, OMX_BUFFERHEADERTYPE *pBuffer)
{
    S32 procParam[3];
    ILClientCtxt *pCtxt = pAppData;
    int i;

    if (pCtxt == NULL)
        return OMX_ErrorNone;
    for (i = 0; i < 4; i++)
    {
        if (pCtxt->ObjFilter[i].hFilterComp == hComponent && pCtxt->ObjFilter[i].pInputportQueue != NULL)
        {
            mi_queue(pCtxt->ObjFilter[i].pInputportQueue, pBuffer);
            return OMX_ErrorNone;
        }
    }
    if (pCtxt->pAdecStream == NULL)
        return OMX_ErrorNone;

    if (pCtxt->nAdecStreamReadByte + pBuffer->nAllocLen > pCtxt->nAdecStreamLen)
    {
        if (pCtxt->ObjDec.hDecComp == hComponent)
            pCtxt->ObjDec.pInputportQueue->first->data = pBuffer;
        if (pCtxt->ObjSink.hSinkComp == hComponent)
            pCtxt->ObjSink.pInputportQueue->first->data = pBuffer;
        MI_OS_MutexLock(pCtxt->hSourceInLock);
        pCtxt->nDecInBufCount++;
        MI_OS_MutexUnlock(pCtxt->hSourceInLock);

        if (pCtxt->pAdecDoneCallback != NULL && pCtxt->sBlockAdec == 0)
        {
            pCtxt->pAdecDoneCallback(pCtxt->pCallbackParam);
            if (pCtxt->ObjDec.hDecComp == hComponent)
            {
                procParam[0] = pCtxt->ObjDec.Decport.chnID;
                procParam[1] = 1;
                procParam[2] = 1;
                MI_Procfs_SendCmd(CMD_ADEC_SET_UserGet, (S8 *)procParam, sizeof(procParam));
            }
            if (pCtxt->ObjSink.hSinkComp == hComponent)
            {
                procParam[0] = pCtxt->ObjSink.SINKportcond.chnID;
                procParam[1] = 1;
                procParam[2] = 1;
                MI_Procfs_SendCmd(CMD_AO_SET_UserGet, (S8 *)procParam, sizeof(procParam));
            }
        }
        else
        {
            pthread_mutex_lock(&g_tAdecMutex);
            flag_Send = 1;
            pthread_cond_signal(&g_tAdecCdition);
            pthread_mutex_unlock(&g_tAdecMutex);
        }
        pCtxt->nAecReadyCount = 0;
        return OMX_ErrorNone;
    }

    if (pBuffer->pBuffer == NULL)
    {
        LOG_INFO(DBG_MODULE_ALL, "AO or ADEC ,pbuffer is null.pBuffer = %p,pBuffer->pBuffer = %p\n", pBuffer, pBuffer->pBuffer);
        return OMX_ErrorNone;
    }
    memcpy(pBuffer->pBuffer, pCtxt->pAdecStream + pCtxt->nAdecStreamReadByte, pBuffer->nAllocLen);
    pCtxt->nAdecStreamReadByte += pBuffer->nAllocLen;
    pBuffer->nFilledLen = pBuffer->nAllocLen;
    if (pCtxt->ObjDec.hDecComp == hComponent)
    {
        LOG_DEBUG(DBG_MODULE_SYS, "DEC emptybufferdone.line:%d\n", __LINE__);
        if (pCtxt->ObjDec.StopFlag == TRUE)
            return OMX_ErrorNone;
        OMX_EmptyThisBuffer(pCtxt->ObjDec.hDecComp, pBuffer);
        procParam[0] = pCtxt->ObjDec.Decport.chnID;
        procParam[1] = 1;
        procParam[2] = 1;
        MI_Procfs_SendCmd(CMD_ADEC_SET_SendOmx, (S8 *)procParam, sizeof(procParam));
    }
    if (pCtxt->ObjSink.hSinkComp == hComponent)
    {
        LOG_DEBUG(DBG_MODULE_SYS, "AO emptybufferdone.line:%d\n", __LINE__);
        if (pCtxt->ObjSink.StopFlag == TRUE)
            return OMX_ErrorNone;
        OMX_EmptyThisBuffer(pCtxt->ObjSink.hSinkComp, pBuffer);
        procParam[0] = pCtxt->ObjSink.SINKportcond.chnID;
        procParam[1] = 1;
        procParam[2] = 1;
        MI_Procfs_SendCmd(CMD_AO_SET_SendOmx, (S8 *)procParam, sizeof(procParam));
    }
    return OMX_ErrorNone;
}

void MI_OMXIL_AUDIO_Init(ILClientCtxt *pCtxt)
{
    pCtxt->sCallbacks.EventHandler = MI_OMXIL_EventHandler;
    pCtxt->sCallbacks.EmptyBufferDone = MI_OMXIL_EmptyBufferDone;
    pCtxt->sCallbacks.FillBufferDone = MI_OMXIL_FillBufferDone;
    MI_OS_EventCreate(&pCtxt->hStateSetEvent);
    MI_OS_EventReset(pCtxt->hStateSetEvent);
    MI_OS_EventCreate(&pCtxt->hPortOpEvent);
    MI_OS_EventReset(pCtxt->hPortOpEvent);
    MI_OS_EventCreate(pCtxt->hFillBufDoneEvent);
    MI_OS_EventReset(pCtxt->hFillBufDoneEvent[0]);
    MI_OS_EventCreate(pCtxt->hFillBufDoneEvent + 1);
    MI_OS_EventReset(pCtxt->hFillBufDoneEvent[1]);
    MI_OS_EventCreate(pCtxt->hFillBufDoneEvent + 2);
    MI_OS_EventReset(pCtxt->hFillBufDoneEvent[2]);
    MI_OS_EventCreate(pCtxt->hFillBufDoneEvent + 3);
    MI_OS_EventReset(pCtxt->hFillBufDoneEvent[3]);
    MI_OS_EventCreate(pCtxt->hFillBufDoneEvent_split);
    MI_OS_EventReset(pCtxt->hFillBufDoneEvent_split[0]);
    MI_OS_EventCreate(pCtxt->hFillBufDoneEvent_split + 1);
    MI_OS_EventReset(pCtxt->hFillBufDoneEvent_split[1]);
    MI_OS_EventCreate(pCtxt->hFillBufDoneEvent_split + 2);
    MI_OS_EventReset(pCtxt->hFillBufDoneEvent_split[2]);
    MI_OS_EventCreate(pCtxt->hFillBufDoneEvent_split + 3);
    MI_OS_EventReset(pCtxt->hFillBufDoneEvent_split[3]);
    MI_OS_EventCreate(&pCtxt->hEmptyBufDoneEvent);
    MI_OS_EventReset(pCtxt->hEmptyBufDoneEvent);
    MI_OS_EventCreate(&pCtxt->hStopEvent);
    MI_OS_EventReset(pCtxt->hStopEvent);
    MI_OS_MutexCreate(&pCtxt->hOutLock);
    MI_OS_MutexCreate(&pCtxt->hSourceInLock);
    MI_OS_MutexCreate(&pCtxt->hDecInLock);
    pCtxt->bDecCompIsTunnel = FALSE;
    pCtxt->nOutBufferCount = 0;
    pCtxt->nSplitOutBufferCount = 0;
    pCtxt->nAdecStreamReadByte = 0;
}

void MI_OMXIL_AUDIO_DeInit(ILClientCtxt *pCtxt, AudioInitType_e eInitType)
{
    OMX_ERRORTYPE eError;

    LOG_DEBUG(DBG_MODULE_AI, "MI_OMXIL_AUDIO_DeInit.line:%d\n", __LINE__);
    if (eInitType == AUDIO_INIT_TYPE_AO || eInitType == AUDIO_INIT_TYPE_ALL)
    {
        eError = OMX_Wraper_FreeHandle(pCtxt->ObjSink.hSinkComp);
        if (eError != OMX_ErrorNone)
        {
            LOG_ERROR(DBG_MODULE_AO, "FreeHandle failed,ERR = %d,line:%d function:%s\n", eError, __LINE__, __func__);
            return;
        }
    }
    if (eInitType == AUDIO_INIT_TYPE_AI || eInitType == AUDIO_INIT_TYPE_ALL)
    {
        eError = OMX_Wraper_FreeHandle(pCtxt->ObjSource.hSourceComp);
        if (eError != OMX_ErrorNone)
        {
            LOG_ERROR(DBG_MODULE_AI, "FreeHandle failed,ERR = %d,line:%d function:%s\n", eError, __LINE__, __func__);
            return;
        }
        eError = OMX_Wraper_FreeHandle(pCtxt->ObjSplit.hSplitComp);
        if (eError != OMX_ErrorNone)
        {
            LOG_ERROR(DBG_MODULE_AI, "FreeHandle failed,ERR = %d,line:%d function:%s\n", eError, __LINE__, __func__);
            return;
        }
        eError = OMX_Wraper_FreeHandle(pCtxt->ObjEcho.hEchoComp);
        if (eError != OMX_ErrorNone)
        {
            LOG_ERROR(DBG_MODULE_AI, "FreeHandle failed,ERR = %d,line:%d function:%s\n", eError, __LINE__, __func__);
            return;
        }
    }
    if (pCtxt == NULL)
        return;
    MI_OS_EventDestroy(pCtxt->hStateSetEvent);
    MI_OS_EventDestroy(pCtxt->hFillBufDoneEvent[0]);
    MI_OS_EventDestroy(pCtxt->hFillBufDoneEvent[1]);
    MI_OS_EventDestroy(pCtxt->hFillBufDoneEvent[2]);
    MI_OS_EventDestroy(pCtxt->hFillBufDoneEvent[3]);
    MI_OS_EventDestroy(pCtxt->hFillBufDoneEvent_split[0]);
    MI_OS_EventDestroy(pCtxt->hFillBufDoneEvent_split[1]);
    MI_OS_EventDestroy(pCtxt->hFillBufDoneEvent_split[2]);
    MI_OS_EventDestroy(pCtxt->hFillBufDoneEvent_split[3]);
    MI_OS_EventDestroy(pCtxt->hEmptyBufDoneEvent);
    MI_OS_EventDestroy(pCtxt->hPortOpEvent);
    MI_OS_EventDestroy(pCtxt->hStopEvent);
    MI_OS_MutexDestroy(pCtxt->hOutLock);
    MI_OS_MutexDestroy(pCtxt->hSourceInLock);
    MI_OS_MutexDestroy(pCtxt->hDecInLock);
}

OMX_ERRORTYPE MI_OMXIL_Sink_Init(ILClientCtxt *pCtxt)
{
    AudioCtxt_t *pAudioCtxt = MI_Audio_GetCtxt();
    SinkComp_t *pSink;
    OMX_U32 nChannels;
    OMX_ERRORTYPE eError;
    BOOL bTimeout = FALSE;
    S32 procParam[2];

    eError = OMX_Wraper_GetHandle(&pCtxt->ObjSink.hSinkComp, "OMX.mstar.alsa.alsasink", pCtxt, &pCtxt->sCallbacks);
    if (eError != OMX_ErrorNone)
    {
        LOG_DEBUG(DBG_MODULE_AO, "MI_OMXIL_AO_Enable Cannot get alsasrc handle error:%d,line:%d\n", eError, __LINE__);
        return eError;
    }
    LOG_DEBUG(DBG_MODULE_AO, "MI_OMXIL_AO_Enable in.line:%d\n", __LINE__);
    if (pCtxt->ObjSink.hSinkComp != NULL)
        OMX_GetState(pCtxt->ObjSink.hSinkComp, &pCtxt->ObjSink.eSinkCompState);
    if (pCtxt->ObjSink.eSinkCompState != OMX_StateLoaded)
        LOG_DEBUG(DBG_MODULE_AO, "AudioCapture Component not in loaded state at init.line:%d\n", __LINE__);

    _ExpectPort(pCtxt, 0x10);
    eError = OMX_SendCommand(pCtxt->ObjSink.hSinkComp, OMX_CommandPortDisable, 0, 0);
    CHECK_OMX(DBG_MODULE_AO, eError, "AO OMX_SendCommand PortDisable");
    MI_OS_EventWait(pCtxt->hPortOpEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_AO, bTimeout, "");

    pSink = &pAudioCtxt->pAOILCtxt->ObjSink;
    nChannels = (pSink->AudioAttr.soundMode == AUDIO_SOUND_MODE_MONO) ? 1 : 2;
    eError = MI_OMX_SetupAudioSinkComp(pCtxt->ObjSink.hSinkComp, pSink->SINKportcond.mode, pSink->SINKportcond.bufferLen, pSink->AudioAttr.bitWidth, nChannels, pSink->AudioAttr.SampleRate);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_OMX_SetupAudioSinkComp failed,err:%d,line:%d\n", eError, __LINE__);
        return eError;
    }
    procParam[0] = pAudioCtxt->pAOILCtxt->ObjSink.SINKportcond.chnID;
    procParam[1] = AUDIO_BUFFER_COUNT;
    MI_Procfs_SendCmd(CMD_AO_SET_BufferCount, (S8 *)procParam, sizeof(procParam));
    return eError;
}

OMX_ERRORTYPE MI_OMXIL_AO_Enable(ILClientCtxt *pCtxt, OMX_BOOL bToBeConnect)
{
    OMX_ERRORTYPE eError;
    BOOL bTimeout = FALSE;

    if (pCtxt->AObEnable != TRUE)
    {
        eError = MI_OMXIL_Sink_Init(pCtxt);
        if (eError != OMX_ErrorNone)
        {
            LOG_ERROR(DBG_MODULE_AO, "AO Enable failed,error:%d,line:%d", eError, __LINE__);
            return eError;
        }
        pCtxt->AObEnable = TRUE;
    }
    LOG_DEBUG(DBG_MODULE_AO, "[SWITCH MODE],Start switch .........,line:%d\n", __LINE__);

    _ExpectState(pCtxt, 0x10000);
    eError = OMX_SendCommand(pCtxt->ObjSink.hSinkComp, OMX_CommandStateSet, OMX_StateIdle, 0);
    CHECK_OMX(DBG_MODULE_AO, eError, "AO OMX_SendCommand LOADED---->IDLE");
    MI_OS_EventWait(pCtxt->hStateSetEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_AO, bTimeout, TO_IDLE);

    _ExpectState(pCtxt, 0x20000);
    eError = OMX_SendCommand(pCtxt->ObjSink.hSinkComp, OMX_CommandStateSet, OMX_StateExecuting, 0);
    CHECK_OMX(DBG_MODULE_AO, eError, "AO OMX_SendCommand IDLE---->EXE");
    MI_OS_EventWait(pCtxt->hStateSetEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_AO, bTimeout, TO_EXE);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE MI_OMXIL_AO_Disable(ILClientCtxt *pCtxt)
{
    OMX_ERRORTYPE eError;
    BOOL bTimeout = FALSE;
    OMX_PARAM_PORTDEFINITIONTYPE vparamPort;

    if (pCtxt->ObjSink.hSinkComp == NULL)
        return OMX_ErrorInvalidComponent;
    _GetPortDef(pCtxt->ObjSink.hSinkComp, 0, &vparamPort);
    if (vparamPort.bEnabled != OMX_FALSE)
    {
        LOG_ERROR(DBG_MODULE_AO, "still has port not be closed~~~\n");
        return OMX_ErrorNotReady;
    }
    LOG_DEBUG(DBG_MODULE_AO, "ALL Channel is close,line[%d]!!!\n", __LINE__);

    _ExpectState(pCtxt, 0x10000);
    eError = OMX_SendCommand(pCtxt->ObjSink.hSinkComp, OMX_CommandStateSet, OMX_StateIdle, 0);
    CHECK_OMX(DBG_MODULE_AO, eError, "AO OMX_SendCommand EXE---->IDLE");
    MI_OS_EventWait(pCtxt->hStateSetEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_AO, bTimeout, TO_IDLE);

    _ExpectState(pCtxt, 0x30000);
    eError = OMX_SendCommand(pCtxt->ObjSink.hSinkComp, OMX_CommandStateSet, OMX_StateLoaded, 0);
    CHECK_OMX(DBG_MODULE_AO, eError, "AO OMX_SendCommand IDLE---->LOADED");
    MI_OS_EventWait(pCtxt->hStateSetEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_AO, bTimeout, TO_LOADED);

    LOG_DEBUG(DBG_MODULE_AO, "[USER_MODE]AO Disable done.line:%d\n", __LINE__);
    return OMX_ErrorNone;
}

void MI_OMXIL_AO_SET_DevAttr(ILClientCtxt *pCtxt, AUDIO_DEV AudioDevId, const AioDevAttr_t *pstAttr)
{
    pCtxt->ObjSink.AudioAttr.bufferLen = pstAttr->bufferLen;
    pCtxt->ObjSink.AudioAttr.bitWidth = pstAttr->bitWidth;
    pCtxt->ObjSink.AudioAttr.SampleRate = pstAttr->SampleRate;
    pCtxt->ObjSink.AudioDevId = AudioDevId;
    pCtxt->Bufferlen = pstAttr->bufferLen;
    pCtxt->ObjSink.AudioAttr.soundMode = pstAttr->soundMode;
}

void MI_OMXIL_AO_GET_DevAttr(ILClientCtxt *pCtxt, AUDIO_DEV AudioDevId, AioDevAttr_t *pstAttr)
{
    pstAttr->SampleRate = pCtxt->ObjSink.AudioAttr.SampleRate;
    pstAttr->bitWidth = pCtxt->ObjSink.AudioAttr.bitWidth;
    pstAttr->soundMode = pCtxt->ObjSink.AudioAttr.soundMode;
    pstAttr->bufferLen = pCtxt->ObjSink.AudioAttr.bufferLen;
}

void MI_OMX_AO_SET_Chn_Attr(ILClientCtxt *pCtxt, PortCond_t *tPortCond)
{
    pCtxt->ObjSink.SINKportcond.chnID = tPortCond->chnID;
    pCtxt->ObjSink.SINKportcond.bEnable = tPortCond->bEnable;
    pCtxt->ObjSink.SINKportcond.mode = tPortCond->mode;
    pCtxt->ObjSink.SINKportcond.bufferLen = tPortCond->bufferLen;
}

void MI_OMX_AO_GET_Chn_Attr(ILClientCtxt *pCtxt, PortCond_t *tPortCond)
{
    tPortCond->chnID = pCtxt->ObjSink.SINKportcond.chnID;
    tPortCond->bEnable = pCtxt->ObjSink.SINKportcond.bEnable;
    tPortCond->mode = pCtxt->ObjSink.SINKportcond.mode;
    tPortCond->bufferLen = pCtxt->ObjSink.SINKportcond.bufferLen;
}

static inline OMX_ERRORTYPE _MI_AO_ALLOCATE_BUFFERS(ILClientCtxt *pCtxt)
{
    OMX_PARAM_PORTDEFINITIONTYPE sPortDef;
    OMX_ERRORTYPE eError;

    _GetPortDef(pCtxt->ObjSink.hSinkComp, 0, &sPortDef);
    eError = MI_OMXIL_AllocateBuffers(pCtxt, pCtxt->ObjSink.hSinkComp, &sPortDef, 0);
    if (eError != OMX_ErrorNone)
        LOG_ERROR(DBG_MODULE_AO, "[%s] failed. err:%d,line:%d", __func__, eError, __LINE__);
    return eError;
}

static inline OMX_ERRORTYPE _MI_AO_FREE_BUFFERS(ILClientCtxt *pCtxt)
{
    OMX_ERRORTYPE eError = MI_OMXIL_DeInitBuffer(pCtxt, pCtxt->ObjSink.hSinkComp, 0, 0, 0);

    if (eError != OMX_ErrorNone)
        LOG_ERROR(DBG_MODULE_AO, "[%s] failed. err:%d,line:%d", __func__, eError, __LINE__);
    return eError;
}

OMX_ERRORTYPE MI_OMXIL_AO_Enable_Chn(ILClientCtxt *pCtxt, OMX_U32 Chn)
{
    OMX_ERRORTYPE eError;
    BOOL bTimeout = FALSE;

    LOG_DEBUG(DBG_MODULE_AO, "[%s,%d]\n", __func__, __LINE__);
    if (pCtxt->ObjSink.SINKportcond.mode == USER_MODE)
    {
        if (pCtxt->ObjSink.hSinkComp == NULL)
            return OMX_ErrorInvalidComponent;
        _ExpectPort(pCtxt, 0x20);
        eError = OMX_SendCommand(pCtxt->ObjSink.hSinkComp, OMX_CommandPortEnable, Chn, 0);
        CHECK_OMX(DBG_MODULE_AO, eError, "AO OMX_SendCommand PortEnable");
        eError = _MI_AO_ALLOCATE_BUFFERS(pCtxt);
        if (eError != OMX_ErrorNone)
        {
            LOG_ERROR(DBG_MODULE_AO, "in %s,AO Allocate buffer failed,error[0x%x],line[%d].\n", __func__, eError, __LINE__);
            return eError;
        }
        MI_OS_EventWait(pCtxt->hPortOpEvent, WAIT_FOREVER, &bTimeout);
        CHECK_TIMEOUT(DBG_MODULE_AO, bTimeout, "");
    }
    LOG_DEBUG(DBG_MODULE_AO, "[%s] for AO Component.line:%d\n", __func__, __LINE__);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE MI_OMXIL_AO_Disable_Chn(ILClientCtxt *pCtxt, OMX_U32 Chn)
{
    OMX_ERRORTYPE eError;
    BOOL bTimeout = FALSE;

    LOG_DEBUG(DBG_MODULE_AO, "[%s,%d]\n", __func__, __LINE__);
    if (pCtxt->ObjSink.SINKportcond.mode == USER_MODE)
    {
        if (pCtxt->ObjSink.hSinkComp == NULL)
            return OMX_ErrorInvalidComponent;
        pCtxt->ObjSink.StopFlag = TRUE;
        _ExpectPort(pCtxt, 0xa);
        eError = OMX_SendCommand(pCtxt->ObjSink.hSinkComp, OMX_CommandFlush, Chn, 0);
        CHECK_OMX(DBG_MODULE_AO, eError, "AO OMX_SendCommand PortFlush");
        MI_OS_EventWait(pCtxt->hPortOpEvent, WAIT_FOREVER, &bTimeout);
        CHECK_TIMEOUT(DBG_MODULE_AO, bTimeout, "");

        _ExpectPort(pCtxt, 0x10);
        eError = OMX_SendCommand(pCtxt->ObjSink.hSinkComp, OMX_CommandPortDisable, Chn, 0);
        CHECK_OMX(DBG_MODULE_AO, eError, "AO OMX_SendCommand PortEnable");
        eError = _MI_AO_FREE_BUFFERS(pCtxt);
        if (eError != OMX_ErrorNone)
        {
            LOG_ERROR(DBG_MODULE_AO, "in %s,AO free buffer failed,error[0x%x],line[%d].\n", __func__, eError, __LINE__);
            return eError;
        }
        MI_OS_EventWait(pCtxt->hPortOpEvent, WAIT_FOREVER, &bTimeout);
        CHECK_TIMEOUT(DBG_MODULE_AO, bTimeout, "");
    }
    LOG_DEBUG(DBG_MODULE_AO, "[%s] for AO Component.line:%d\n", __func__, __LINE__);
    return OMX_ErrorNone;
}

static inline void _StartStream(ILClientCtxt *pCtxt, U8 *pStream, U32 nLen, S32 sBlock, AdecCallback_t *pCallback)
{
    pCtxt->pAdecStream = pStream;
    pCtxt->nAdecStreamLen = nLen;
    pCtxt->nAdecStreamReadByte = 0;
    pCtxt->sBlockAdec = sBlock;
    pCtxt->nDecInBufCount = 1;
    pCtxt->nAecReadyCount = 0;
    if (sBlock == 0)
    {
        pCtxt->pAdecDoneCallback = pCallback->pCBFunc;
        pCtxt->pCallbackParam = pCallback->pParam;
    }
}

/* put the first part of the stream into the buffer; MI_OMXIL_EmptyBufferDone sends the rest */
static inline void _FillFirstBuffer(ILClientCtxt *pCtxt, OMX_BUFFERHEADERTYPE *pBufHeader)
{
    U32 nLen = pBufHeader->nAllocLen;

    if (pCtxt->nAdecStreamLen < nLen)
        nLen = pCtxt->nAdecStreamLen;
    memcpy(pBufHeader->pBuffer, pCtxt->pAdecStream + pCtxt->nAdecStreamReadByte, nLen);
    pCtxt->nAdecStreamReadByte += nLen;
    pBufHeader->nFilledLen = nLen;
}

static inline void _WaitStreamDone()
{
    pthread_mutex_lock(&g_tAdecMutex);
    while (flag_Send == 0)
        pthread_cond_wait(&g_tAdecCdition, &g_tAdecMutex);
    flag_Send = 0;
    pthread_mutex_unlock(&g_tAdecMutex);
}

static inline void _AO_SendStream(ILClientCtxt *pCtxt, S32 sBlock)
{
    OMX_BUFFERHEADERTYPE *pBufHeader;
    BOOL bStop;
    S32 procParam[3];

    if (pCtxt->pAdecStream == NULL || pCtxt->ObjSink.hSinkComp == NULL || pCtxt->ObjSink.pInputportQueue == NULL || pCtxt->ObjSink.pInputportQueue->first == NULL)
        return;
    pBufHeader = pCtxt->ObjSink.pInputportQueue->first->data;
    MI_OS_MutexLock(pCtxt->hSourceInLock);
    pCtxt->nDecInBufCount--;
    MI_OS_MutexUnlock(pCtxt->hSourceInLock);
    if (pBufHeader == NULL)
        return;

    /* a short frame looks at the flag of the decoder */
    if (pCtxt->nAdecStreamLen < pBufHeader->nAllocLen)
        bStop = pCtxt->ObjDec.StopFlag;
    else
        bStop = pCtxt->ObjSink.StopFlag;
    _FillFirstBuffer(pCtxt, pBufHeader);
    if (bStop == TRUE)
        return;
    OMX_EmptyThisBuffer(pCtxt->ObjSink.hSinkComp, pBufHeader);
    procParam[0] = pCtxt->ObjSink.SINKportcond.chnID;
    procParam[1] = 1;
    procParam[2] = 1;
    MI_Procfs_SendCmd(CMD_AO_SET_SendOmx, (S8 *)procParam, sizeof(procParam));
    if (sBlock == -1)
        _WaitStreamDone();
}

OMX_ERRORTYPE MI_OMXIL_AO_SendFrame(ILClientCtxt *pCtxt, OMX_U32 Chn, AudioFrame_t *pFrame, S32 sBlock, AdecCallback_t *pCallback)
{
    if (pCtxt == NULL)
    {
        LOG_DEBUG(DBG_MODULE_AO, "OMXIL Context is NULL.line:%d\n", __LINE__);
        return OMX_ErrorBadParameter;
    }
    if (sBlock == 0 && pCallback == NULL)
    {
        LOG_DEBUG(DBG_MODULE_AO, "pCallback = NULL,sBlock = 0.line:%d\n", __LINE__);
        return OMX_ErrorBadParameter;
    }
    if (pFrame == NULL || pFrame->bufAddr == NULL)
    {
        LOG_DEBUG(DBG_MODULE_AO, "pFrame = NULL,or bufAddr = 0.line:%d\n", __LINE__);
        return OMX_ErrorBadParameter;
    }
    if (pCtxt->ObjSink.AudioAttr.soundMode == AUDIO_SOUND_MODE_MONO && pFrame->bufLen % 2 != 0)
    {
        LOG_ERROR(DBG_MODULE_AO, "AO MONO frame lenth should be 2n byte. line:%d\n", __LINE__);
        return OMX_ErrorBadParameter;
    }
    if (pCtxt->ObjSink.AudioAttr.soundMode == AUDIO_SOUND_MODE_STEREO && pFrame->bufLen % 4 != 0)
    {
        LOG_ERROR(DBG_MODULE_AO, "AO STEREO frame lenth should be 4n byte. line:%d\n", __LINE__);
        return OMX_ErrorBadParameter;
    }
    LOG_DEBUG(DBG_MODULE_AO, "[%s,%d]\n", __func__, __LINE__);
    _StartStream(pCtxt, pFrame->bufAddr, pFrame->bufLen, sBlock, pCallback);
    _AO_SendStream(pCtxt, sBlock);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE MI_OMXIL_AI_StartStream(ILClientCtxt *pCtxt, OMX_S32 Aichn)
{
    mi_queue_t *queue;
    U32 i;
    OMX_BUFFERHEADERTYPE *pBufHeader;
    S32 procParam[3];

    LOG_DEBUG(DBG_MODULE_AI, "%s pCtxt:%p,line:%d\n", __func__, pCtxt, __LINE__);
    pBufHeader = NULL;
    for (i = 0; i < 4; i++)
    {
        queue = pCtxt->ObjSplit.pOutputportQueue[Aichn];
        if (queue != NULL)
            pBufHeader = mi_dequeue(queue);
        if (pBufHeader != NULL)
        {
            pBufHeader->nFilledLen = 0;
            LOG_DEBUG(DBG_MODULE_AI, "[AI]!!! fill buffer.line:%d\n", __LINE__);
            OMX_FillThisBuffer(pCtxt->ObjSplit.hSplitComp, pBufHeader);
            procParam[0] = Aichn;
            procParam[1] = 1;
            procParam[2] = 1;
            MI_Procfs_SendCmd(CMD_AI_SET_SendOmx, (S8 *)procParam, 12);
        }
    }
    return OMX_ErrorNone;
}

OMX_ERRORTYPE MI_OMXIL_AI_GetFrame(ILClientCtxt *pCtxt, OMX_U32 Chn, EncStream *pFrame, S32 MilliSec)
{
    BOOL bTimeout = FALSE;
    OMX_BUFFERHEADERTYPE *pBufHeader;
    OMX_STATETYPE eState;

    if (pCtxt == NULL)
    {
        LOG_DEBUG(DBG_MODULE_AI, "pCtxt = NULL.line:%d\n", __LINE__);
        return OMX_ErrorBadParameter;
    }
    if (pCtxt->ObjSplit.hSplitComp != NULL)
        OMX_GetState(pCtxt->ObjSplit.hSplitComp, &eState);
    MI_OS_EventReset(pCtxt->hFillBufDoneEvent_split[Chn]);
    if (pCtxt->nSplit2OutBufReadyCount[Chn] <= 0)
    {
        if (MilliSec == 0)
            return OMX_ErrorNotReady;
        if (MilliSec == -1)
            MI_OS_EventWait(pCtxt->hFillBufDoneEvent_split[Chn], WAIT_FOREVER, &bTimeout);
        else if (MilliSec > 0)
        {
            MI_OS_EventWait(pCtxt->hFillBufDoneEvent_split[Chn], MilliSec, &bTimeout);
            if (bTimeout == TRUE)
                return OMX_ErrorTimeout;
        }
    }

    MI_OS_MutexLock(pCtxt->hOutLock);
    if (pCtxt->ObjSplit.pOutputportQueue[Chn] != NULL)
    {
        pCtxt->nSplit2OutBufReadyCount[Chn]--;
        pBufHeader = mi_dequeue(pCtxt->ObjSplit.pOutputportQueue[Chn]);
        if (pBufHeader != NULL)
        {
            pFrame->pStream = pBufHeader;
            pFrame->BufAddr = pBufHeader->pBuffer;
            pFrame->BufLen = pBufHeader->nFilledLen;
            pFrame->TimeStamp = pBufHeader->nTimeStamp;
            MI_OS_MutexUnlock(pCtxt->hOutLock);
            return OMX_ErrorNone;
        }
    }
    MI_OS_MutexUnlock(pCtxt->hOutLock);
    return OMX_ErrorUndefined;
}

OMX_ERRORTYPE MI_OMXIL_Source_Init(ILClientCtxt *pCtxt)
{
    AudioCtxt_t *pAudioCtxt = MI_Audio_GetCtxt();
    OMX_ERRORTYPE eError;
    OMX_U32 nChannels;
    OMX_U32 nbitWidth;
    OMX_U32 nSampleRate;
    OMX_BOOL abstimemode;

    eError = OMX_Wraper_GetHandle(&pCtxt->ObjSource.hSourceComp, "OMX.mstar.alsa.alsasrc", pCtxt, &pCtxt->sCallbacks);
    if (eError != OMX_ErrorNone)
    {
        LOG_DEBUG(DBG_MODULE_AI, "MI_OMXIL_AI_Enable Cannot get alsasrc handle err:%d,line:%d\n", eError, __LINE__);
        return eError;
    }
    LOG_DEBUG(DBG_MODULE_AI, "[%s,%d]\n", __func__, __LINE__);
    if (pCtxt->ObjSource.hSourceComp != NULL)
        OMX_GetState(pCtxt->ObjSource.hSourceComp, &pCtxt->ObjSource.eSourceCompState);
    if (pCtxt->ObjSource.eSourceCompState != OMX_StateLoaded)
        LOG_DEBUG(DBG_MODULE_AI, "AudioCapture Component not in loaded state at init.line:%d\n", __LINE__);

    nbitWidth = pAudioCtxt->pAIILCtxt->ObjSource.AudioAttr.bitWidth;
    nChannels = (pAudioCtxt->pAIILCtxt->ObjSource.AudioAttr.soundMode == AUDIO_SOUND_MODE_STEREO) ? 2 : 1;
    nSampleRate = pAudioCtxt->pAIILCtxt->ObjSource.AudioAttr.SampleRate;
    abstimemode = pAudioCtxt->pAIILCtxt->ObjSource.AudioAttr.abstimemode;
    LOG_DEBUG(DBG_MODULE_AI, "MI_OMXIL_AI_Enable bitWidth:%lu\n,nChannels:%lu,SampleRate:%lu.line:%d\n", nbitWidth, nChannels, nSampleRate, __LINE__);
    eError = MI_OMX_SetupAudioCaptureComp(pCtxt->ObjSource.hSourceComp, nbitWidth, nChannels, nSampleRate, abstimemode);
    if (eError != OMX_ErrorNone)
        LOG_ERROR(DBG_MODULE_AI, "[%s] err:%d,line:%d\n", __func__, eError, __LINE__);
    return eError;
}

void MI_OMXIL_AI_GET_DevAttr(ILClientCtxt *pCtxt, AUDIO_DEV AudioDevId, AioDevAttr_t *pstAttr)
{
    pstAttr->SampleRate = pCtxt->ObjSource.AudioAttr.SampleRate;
    pstAttr->bitWidth = pCtxt->ObjSource.AudioAttr.bitWidth;
    pstAttr->soundMode = pCtxt->ObjSource.AudioAttr.soundMode;
    pstAttr->bufferLen = pCtxt->ObjSource.AudioAttr.bufferLen;
    pstAttr->sndmode = pCtxt->ObjSource.AudioAttr.sndmode;
    pstAttr->abstimemode = pCtxt->ObjSource.AudioAttr.abstimemode;
}

void MI_OMXIL_AI_SET_DevAttr(ILClientCtxt *pCtxt, AUDIO_DEV AudioDevId, const AioDevAttr_t *pstAttr)
{
    pCtxt->ObjSource.AudioAttr.SampleRate = pstAttr->SampleRate;
    pCtxt->ObjSource.AudioAttr.bitWidth = pstAttr->bitWidth;
    pCtxt->ObjSource.AudioAttr.soundMode = pstAttr->soundMode;
    pCtxt->ObjSource.AudioAttr.bufferLen = pstAttr->bufferLen;
    pCtxt->ObjSource.AudioAttr.sndmode = pstAttr->sndmode;
    pCtxt->ObjSource.AudioAttr.abstimemode = pstAttr->abstimemode;
    pCtxt->ObjSource.AudioDevId = AudioDevId;
    pCtxt->Bufferlen = pstAttr->bufferLen;
}

static inline void _MI_SetTunnel_From_AI_To_ASPL(ILClientCtxt *pCtxt)
{
    LOG_DEBUG(DBG_MODULE_SYS, "<<<<<< AI ->AEC >>>>>>.[%d]\n", __LINE__);
    OMX_Wraper_SetupTunnel(pCtxt->ObjSource.hSourceComp, 0, pCtxt->ObjEcho.hEchoComp, 0);
    LOG_DEBUG(DBG_MODULE_SYS, "<<<<<< AEC ->ASPL >>>>>>.[%d]\n", __LINE__);
    OMX_Wraper_SetupTunnel(pCtxt->ObjEcho.hEchoComp, 1, pCtxt->ObjSplit.hSplitComp, 0);
}

OMX_ERRORTYPE MI_OMXIL_AI_Enable(ILClientCtxt *pCtxt, OMX_BOOL bToBeConnect)
{
    PortCond_t *pPort = pCtxt->ObjSplit.ASPLportcond;
    OMX_ERRORTYPE eError;
    BOOL bTimeout = FALSE;

    if (pCtxt->ASPLbEnable != TRUE)
    {
        MI_OMXIL_Source_Init(pCtxt);
        MI_OMXIL_AECHO_Init(pCtxt);
        MI_OMXIL_Splitter_Init(pCtxt);
        pCtxt->ASPLbEnable = TRUE;
    }
    _MI_SetTunnel_From_AI_To_ASPL(pCtxt);
    if (pPort[0].bEnable != TRUE && pPort[1].bEnable != TRUE && pPort[2].bEnable != TRUE && pPort[3].bEnable != TRUE)
        return OMX_ErrorNone;
    LOG_DEBUG(DBG_MODULE_AI, "[SWITCH MODE],Start switch .........,line:%d\n", __LINE__);

    _ExpectState(pCtxt, 0x100101);
    eError = OMX_SendCommand(pCtxt->ObjSplit.hSplitComp, OMX_CommandStateSet, OMX_StateIdle, 0);
    CHECK_OMX(DBG_MODULE_AI, eError, "ASPL OMX_SendCommand LOADED---->IDLE");
    eError = OMX_SendCommand(pCtxt->ObjEcho.hEchoComp, OMX_CommandStateSet, OMX_StateIdle, 0);
    CHECK_OMX(DBG_MODULE_AI, eError, "AEC OMX_SendCommand LOADED---->IDLE");
    eError = OMX_SendCommand(pCtxt->ObjSource.hSourceComp, OMX_CommandStateSet, OMX_StateIdle, 0);
    CHECK_OMX(DBG_MODULE_AI, eError, "AI OMX_SendCommand LOADED---->IDLE");
    MI_OS_EventWait(pCtxt->hStateSetEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_AI, bTimeout, TO_IDLE);

    _ExpectState(pCtxt, 0x200202);
    eError = OMX_SendCommand(pCtxt->ObjSplit.hSplitComp, OMX_CommandStateSet, OMX_StateExecuting, 0);
    CHECK_OMX(DBG_MODULE_AI, eError, "ASPL OMX_SendCommand IDLE---->EXE");
    eError = OMX_SendCommand(pCtxt->ObjEcho.hEchoComp, OMX_CommandStateSet, OMX_StateExecuting, 0);
    CHECK_OMX(DBG_MODULE_AI, eError, "AEC OMX_SendCommand IDLE---->EXE");
    eError = OMX_SendCommand(pCtxt->ObjSource.hSourceComp, OMX_CommandStateSet, OMX_StateExecuting, 0);
    CHECK_OMX(DBG_MODULE_AI, eError, "AI OMX_SendCommand IDLE---->EXE");
    MI_OS_EventWait(pCtxt->hStateSetEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_AI, bTimeout, TO_EXE);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE MI_OMXIL_AI_Disable(ILClientCtxt *pCtxt)
{
    OMX_ERRORTYPE eError;
    BOOL bTimeout = FALSE;
    OMX_U32 ichn;
    OMX_PARAM_PORTDEFINITIONTYPE vparamPort[4];

    if (pCtxt->ObjSource.hSourceComp == NULL || pCtxt->ObjEcho.hEchoComp == NULL || pCtxt->ObjSplit.hSplitComp == NULL)
        return OMX_ErrorInvalidComponent;
    for (ichn = 0; ichn < 4; ichn++)
    {
        _GetPortDef(pCtxt->ObjSplit.hSplitComp, ichn + 1, &vparamPort[ichn]);
        LOG_INFO(DBG_MODULE_AI, "PORT[%ld] on/off[%u],line:%d.\n", ichn + 1, vparamPort[ichn].bEnabled, __LINE__);
    }
    if (vparamPort[0].bEnabled != OMX_FALSE || vparamPort[1].bEnabled != OMX_FALSE || vparamPort[2].bEnabled != OMX_FALSE || vparamPort[3].bEnabled != OMX_FALSE)
    {
        LOG_ERROR(DBG_MODULE_AI, "still has port not be closed~~~\n");
        return OMX_ErrorNotReady;
    }
    LOG_DEBUG(DBG_MODULE_AI, "ALL Channel is close,line[%d]!!!\n", __LINE__);

    _ExpectState(pCtxt, 0x100101);
    eError = OMX_SendCommand(pCtxt->ObjSource.hSourceComp, OMX_CommandStateSet, OMX_StateIdle, 0);
    CHECK_OMX(DBG_MODULE_AI, eError, "AI OMX_SendCommand EXE---->IDLE");
    eError = OMX_SendCommand(pCtxt->ObjEcho.hEchoComp, OMX_CommandStateSet, OMX_StateIdle, 0);
    CHECK_OMX(DBG_MODULE_AI, eError, "AEC OMX_SendCommand EXE---->IDLE");
    eError = OMX_SendCommand(pCtxt->ObjSplit.hSplitComp, OMX_CommandStateSet, OMX_StateIdle, 0);
    CHECK_OMX(DBG_MODULE_AI, eError, "ASPL OMX_SendCommand EXE---->IDLE");
    MI_OS_EventWait(pCtxt->hStateSetEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_AI, bTimeout, TO_IDLE);
    LOG_DEBUG(DBG_MODULE_AI, "AI Cleanup IDLE.line:%d\n", __LINE__);

    _ExpectState(pCtxt, 0x300303);
    eError = OMX_SendCommand(pCtxt->ObjSource.hSourceComp, OMX_CommandStateSet, OMX_StateLoaded, 0);
    CHECK_OMX(DBG_MODULE_AI, eError, "AI OMX_SendCommand IDLE---->LOADED");
    eError = OMX_SendCommand(pCtxt->ObjEcho.hEchoComp, OMX_CommandStateSet, OMX_StateLoaded, 0);
    CHECK_OMX(DBG_MODULE_AI, eError, "AEC OMX_SendCommand IDLE---->LOADED");
    eError = OMX_SendCommand(pCtxt->ObjSplit.hSplitComp, OMX_CommandStateSet, OMX_StateLoaded, 0);
    CHECK_OMX(DBG_MODULE_AI, eError, "ASPL OMX_SendCommand IDLE---->LOADED");
    MI_OS_EventWait(pCtxt->hStateSetEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_AI, bTimeout, TO_LOADED);
    LOG_DEBUG(DBG_MODULE_AI, "AI Cleanup Loaded.line:%d\n", __LINE__);
    return OMX_ErrorNone;
}

void MI_OMX_AI_GET_Chn_Attr(ILClientCtxt *pCtxt, PortCond_t *tPortCond)
{
    OMX_U32 Chn = tPortCond->chnID;

    tPortCond->bEnable = pCtxt->ObjSplit.ASPLportcond[Chn].bEnable;
    tPortCond->mode = pCtxt->ObjSplit.ASPLportcond[Chn].mode;
    tPortCond->chnID = pCtxt->ObjSplit.ASPLportcond[Chn].chnID;
    tPortCond->bufferLen = pCtxt->ObjSplit.ASPLportcond[Chn].bufferLen;
}

void MI_OMX_AI_SET_Chn_Attr(ILClientCtxt *pCtxt, PortCond_t *tPortCond)
{
    OMX_U32 Chn = tPortCond->chnID;

    pCtxt->ObjSplit.ASPLportcond[Chn].bufferLen = tPortCond->bufferLen;
    pCtxt->ObjSplit.ASPLportcond[Chn].bEnable = tPortCond->bEnable;
    pCtxt->ObjSplit.ASPLportcond[Chn].mode = tPortCond->mode;
    pCtxt->ObjSplit.ASPLportcond[Chn].chnID = tPortCond->chnID;
    pCtxt->Bufferlen = tPortCond->bufferLen;
}

OMX_ERRORTYPE MI_OMXIL_AI_Enable_Chn(ILClientCtxt *pCtxt, OMX_U32 Chn, OMX_BOOL Enable, ChannelMode_e mode)
{
    BOOL bTimeout = FALSE;
    OMX_ERRORTYPE eError;
    OMX_PARAM_PORTDEFINITIONTYPE sPortDef;

    LOG_DEBUG(DBG_MODULE_AI, "AI[%lu] Start Enable.line[%d]\n", Chn, __LINE__);
    if (pCtxt->ObjSplit.hSplitComp == NULL)
        return OMX_ErrorInvalidComponent;
    if (pCtxt->ObjSplit.ASPLportcond[Chn].bEnable == TRUE && pCtxt->ObjSplit.ASPLportcond[Chn].mode == USER_MODE)
    {
        MI_OS_EventReset(pCtxt->hPortOpEvent);
        eError = MI_OMXIL_ASPL_Enable_chn(pCtxt, Chn);
        if (eError != OMX_ErrorNone)
        {
            LOG_ERROR(DBG_MODULE_AI, "ASPL port[%ld] enable failed...\n", Chn + 1);
            return OMX_ErrorNotReady;
        }
        _GetPortDef(pCtxt->ObjSplit.hSplitComp, Chn + 1, &sPortDef);
        LOG_INFO(DBG_MODULE_AI, "AI[%lu] buffercount[%lu],line[%d]\n", sPortDef.nPortIndex - 1, sPortDef.nBufferCountActual, __LINE__);
        eError = MI_OMXIL_AllocateBuffers(pCtxt, pCtxt->ObjSplit.hSplitComp, &sPortDef, Chn);
        if (eError != OMX_ErrorNone)
        {
            LOG_ERROR(DBG_MODULE_AI, "[%s] Allocate buffer failed. err:%d,line:%d.\n", __func__, eError, __LINE__);
            return eError;
        }
        MI_OS_EventWait(pCtxt->hPortOpEvent, WAIT_FOREVER, &bTimeout);
        CHECK_TIMEOUT(DBG_MODULE_AI, bTimeout, "");
    }
    _GetPortDef(pCtxt->ObjSplit.hSplitComp, Chn + 1, &sPortDef);
    LOG_INFO(DBG_MODULE_AI, "PORT[%lu] on/off[%u],line[%d]\n", sPortDef.nPortIndex, sPortDef.bEnabled, __LINE__);
    LOG_DEBUG(DBG_MODULE_AI, "[%s] for AI[%lu] Done.line:%d\n", __func__, Chn, __LINE__);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE MI_OMXIL_ASPL_Disable_chn(ILClientCtxt *pCtxt, OMX_U32 Chn)
{
    OMX_ERRORTYPE eError;

    pCtxt->CurPortCondition = 0;
    pCtxt->ToPortCondition = (Chn < 4) ? 2 * Chn + 1 : 0;
    eError = OMX_SendCommand(pCtxt->ObjSplit.hSplitComp, OMX_CommandPortDisable, Chn + 1, 0);
    CHECK_OMX(DBG_MODULE_AI, eError, "ASPL OMX_SendCommand PortDisable");
    return eError;
}

OMX_ERRORTYPE MI_OMXIL_ASPL_Enable_chn(ILClientCtxt *pCtxt, OMX_U32 Chn)
{
    OMX_ERRORTYPE eError;

    pCtxt->CurPortCondition = 0;
    pCtxt->ToPortCondition = (Chn < 4) ? 2 * Chn + 2 : 0;
    eError = OMX_SendCommand(pCtxt->ObjSplit.hSplitComp, OMX_CommandPortEnable, Chn + 1, 0);
    CHECK_OMX(DBG_MODULE_AI, eError, "ASPL OMX_SendCommand PortEnable");
    return eError;
}

/* the condition for a flushed port of the splitter */
static inline OMX_U32 _MI_OMXIL_AIO_Get_PORT(OMX_U32 Chn)
{
    if (Chn > 4)
    {
        LOG_ERROR(DBG_MODULE_AI, "bad parameter.\n");
        return -1;
    }
    LOG_INFO(DBG_MODULE_AI, "CHN[%lu] start flush.\n", Chn);
    return Chn + 3;
}

OMX_ERRORTYPE MI_OMXIL_AI_Disable_Chn(ILClientCtxt *pCtxt, OMX_U32 Chn, OMX_BOOL Enable, ChannelMode_e mode)
{
    OMX_ERRORTYPE eError;
    BOOL bTimeout = FALSE;
    OMX_PARAM_PORTDEFINITIONTYPE sPortDef;

    LOG_DEBUG(DBG_MODULE_AI, "[%s,%d]\n", __func__, __LINE__);
    if (pCtxt->ObjSplit.hSplitComp == NULL)
        return OMX_ErrorInvalidComponent;
    if (pCtxt->ObjSplit.ASPLportcond[Chn].mode == USER_MODE)
    {
        MI_OS_EventReset(pCtxt->hPortOpEvent);
        pCtxt->CurPortCondition = 0;
        pCtxt->ToPortCondition = _MI_OMXIL_AIO_Get_PORT(Chn + 1);
        eError = OMX_SendCommand(pCtxt->ObjSplit.hSplitComp, OMX_CommandFlush, Chn + 1, 0);
        CHECK_OMX(DBG_MODULE_AI, eError, "AI OMX_SendCommand PortFlush");
        MI_OS_EventWait(pCtxt->hPortOpEvent, WAIT_FOREVER, &bTimeout);
        CHECK_TIMEOUT(DBG_MODULE_AI, bTimeout, "");

        MI_OS_EventReset(pCtxt->hPortOpEvent);
        eError = MI_OMXIL_ASPL_Disable_chn(pCtxt, Chn);
        if (eError != OMX_ErrorNone)
        {
            LOG_ERROR(DBG_MODULE_AI, "ASPL port[%ld] disable failed...\n", Chn + 1);
            return eError;
        }
        eError = MI_OMXIL_DeInitBuffer(pCtxt, pCtxt->ObjSplit.hSplitComp, Chn, 1, Chn);
        if (eError != OMX_ErrorNone)
        {
            LOG_ERROR(DBG_MODULE_AI, "in %s,Chn[%ld] deinitbuffer failed,error[%d].\n", __func__, Chn + 1, __LINE__);
            return eError;
        }
        MI_OS_EventWait(pCtxt->hPortOpEvent, WAIT_FOREVER, &bTimeout);
        CHECK_TIMEOUT(DBG_MODULE_AI, bTimeout, "");
    }
    _GetPortDef(pCtxt->ObjSplit.hSplitComp, Chn + 1, &sPortDef);
    LOG_INFO(DBG_MODULE_AI, "PORT[%lu] on/off[%u],line[%d]\n", sPortDef.nPortIndex, sPortDef.bEnabled, __LINE__);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE MI_OMXIL_AI_EnableAec(ILClientCtxt *pCtxtAI, ILClientCtxt *pCtxtAO, BOOL bEnable)
{
    OMX_ERRORTYPE eError;
    OMX_STATETYPE nEchoState = OMX_StateInvalid;
    OMX_AUDIO_CONFIG_ECHOCANCELATIONTYPE sAec;
    OMX_AUDIO_PARAM_PCMMODETYPE sPCMModeParam;

    if (pCtxtAI->ObjEcho.hEchoComp == NULL)
        return OMX_ErrorInvalidComponent;
    if (pCtxtAI->bEnableAec == FALSE)
    {
        if (pCtxtAO == NULL)
            LOG_DEBUG(DBG_MODULE_AI, "AEC disable not care AO comp,line:%d\n", __LINE__);
        else if (pCtxtAO->ObjSink.hSinkComp == NULL)
        {
            LOG_ERROR(DBG_MODULE_AI, "[%s],AO handle is NULL,Create AO component first.line:%d\n", __func__, __LINE__);
            return OMX_ErrorInvalidComponent;
        }
        else
        {
            memset(&sPCMModeParam, 0, sizeof(sPCMModeParam));
            eError = _GetPcm(pCtxtAO->ObjSink.hSinkComp, 0, &sPCMModeParam);
            if (eError != OMX_ErrorNone)
            {
                LOG_DEBUG(DBG_MODULE_AI, "[%s],Audio AEC, get AO component  parameter Fail <%x>,line:%d\n", __func__, eError, __LINE__);
                return eError;
            }
            eError = OMX_SetParameter(pCtxtAI->ObjEcho.hEchoComp, OMX_IndexParamAudioAecRefPcm, &sPCMModeParam);
            if (eError != OMX_ErrorNone)
            {
                LOG_DEBUG(DBG_MODULE_AI, "[%s],Audio AEC component set parameter Fail <%x>.line:%d\n", __func__, eError, __LINE__);
                return eError;
            }
        }
    }
    pCtxtAI->bEnableAec = bEnable;
    OMX_GetState(pCtxtAI->ObjEcho.hEchoComp, &nEchoState);
    _setHeader(&sAec, sizeof(sAec));
    OMX_GetConfig(pCtxtAI->ObjEcho.hEchoComp, OMX_IndexConfigAudioEchoCancelation, &sAec);
    sAec.eEchoCancelation = bEnable ? OMX_AUDIO_EchoCanNormal : OMX_AUDIO_EchoCanOff;
    OMX_SetConfig(pCtxtAI->ObjEcho.hEchoComp, OMX_IndexConfigAudioEchoCancelation, &sAec);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE MI_OMXIL_AI_EnableANR(ILClientCtxt *pCtxt, BOOL bEnable)
{
    OMX_STATETYPE nEchoState = OMX_StateInvalid;
    OMX_AUDIO_CONFIG_NOISEREDUCTIONTYPE sANR;

    if (pCtxt->ObjEcho.hEchoComp == NULL)
        return OMX_ErrorInvalidComponent;
    pCtxt->bEnableANR = bEnable;
    OMX_GetState(pCtxt->ObjEcho.hEchoComp, &nEchoState);
    _setHeader(&sANR, sizeof(sANR));
    OMX_GetConfig(pCtxt->ObjEcho.hEchoComp, OMX_IndexConfigAudioNoiseReduction, &sANR);
    sANR.bNoiseReduction = bEnable ? OMX_TRUE : OMX_FALSE;
    OMX_SetConfig(pCtxt->ObjEcho.hEchoComp, OMX_IndexConfigAudioNoiseReduction, &sANR);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE MI_OMXIL_AI_EnableAGC(ILClientCtxt *pCtxt, BOOL bEnable)
{
    OMX_STATETYPE nEchoState = OMX_StateInvalid;
    OMX_AUDIO_CONFIG_AGCTYPE sAGC;

    if (pCtxt->ObjEcho.hEchoComp == NULL)
        return OMX_ErrorInvalidComponent;
    pCtxt->bEnableAGC = bEnable;
    OMX_GetState(pCtxt->ObjEcho.hEchoComp, &nEchoState);
    _setHeader(&sAGC, sizeof(sAGC));
    OMX_GetConfig(pCtxt->ObjEcho.hEchoComp, OMX_IndexConfigAudioAutoGainControl, &sAGC);
    sAGC.bAgc = bEnable ? OMX_TRUE : OMX_FALSE;
    OMX_SetConfig(pCtxt->ObjEcho.hEchoComp, OMX_IndexConfigAudioAutoGainControl, &sAGC);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE MI_OMXIL_AI_EnableWNR(ILClientCtxt *pCtxt, BOOL bEnable)
{
    OMX_STATETYPE nEchoState = OMX_StateInvalid;
    OMX_AUDIO_CONFIG_WINDNOISEREDUCTIONTYPE sWNR;

    if (pCtxt->ObjEcho.hEchoComp == NULL)
        return OMX_ErrorInvalidComponent;
    pCtxt->bEnableWNR = bEnable;
    OMX_GetState(pCtxt->ObjEcho.hEchoComp, &nEchoState);
    _setHeader(&sWNR, sizeof(sWNR));
    OMX_GetConfig(pCtxt->ObjEcho.hEchoComp, OMX_IndexConfigAudioWindNoiseReduction, &sWNR);
    sWNR.eWindNoiseReduction = bEnable ? OMX_AUDIO_WNRNormal : OMX_AUDIO_WNROff;
    OMX_SetConfig(pCtxt->ObjEcho.hEchoComp, OMX_IndexConfigAudioWindNoiseReduction, &sWNR);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE MI_OMXIL_AI_EnableEQ(ILClientCtxt *pCtxt, BOOL bEnable)
{
    OMX_STATETYPE nEchoState = OMX_StateInvalid;
    OMX_AUDIO_CONFIG_MSEQUALIZERTYPE sEQ;

    if (pCtxt->ObjEcho.hEchoComp == NULL)
        return OMX_ErrorInvalidComponent;
    pCtxt->bEnableEQ = bEnable;
    OMX_GetState(pCtxt->ObjEcho.hEchoComp, &nEchoState);
    _setHeader(&sEQ, sizeof(sEQ));
    OMX_GetConfig(pCtxt->ObjEcho.hEchoComp, OMX_IndexConfigAudioEqualizer, &sEQ);
    sEQ.bEnable = bEnable ? OMX_TRUE : OMX_FALSE;
    OMX_SetConfig(pCtxt->ObjEcho.hEchoComp, OMX_IndexConfigAudioEqualizer, &sEQ);
    return OMX_ErrorNone;
}

#define CHECK_VQE(err, what) \
    do \
    { \
        if (err != OMX_ErrorNone) \
        { \
            LOG_ERROR(DBG_MODULE_AI, "%s," what " error:%d,line:%d\n", __func__, err, __LINE__); \
            return err; \
        } \
    } while (0)

OMX_ERRORTYPE MI_OMX_AI_SetVqeAttr(ILClientCtxt *pCtxt, AI_VQE_CONFIG *pVqeConfig)
{
    OMX_ERRORTYPE eError;
    OMX_AUDIO_CONFIG_AGCTYPE sAGC;
    OMX_AUDIO_CONFIG_WINDNOISEREDUCTIONTYPE sWNR;
    OMX_AUDIO_CONFIG_NOISEREDUCTIONTYPE sANR;
    OMX_AUDIO_CONFIG_MSEQUALIZERTYPE sEQ;

    if (pCtxt->bEnableAGC == TRUE)
    {
        _setHeader(&sAGC, sizeof(sAGC));
        eError = OMX_GetConfig(pCtxt->ObjEcho.hEchoComp, OMX_IndexConfigAudioAutoGainControl, &sAGC);
        CHECK_VQE(eError, "AGC OMX_GetConfig");
        sAGC.nTargetGain = pVqeConfig->AgcCfg.AgcGain;
        eError = OMX_SetConfig(pCtxt->ObjEcho.hEchoComp, OMX_IndexConfigAudioAutoGainControl, &sAGC);
        CHECK_VQE(eError, "AGC OMX_SetConfig");
    }
    else
        LOG_WARNING(DBG_MODULE_AI, "%s,AGC not enable,line:%d\n", __func__, __LINE__);

    if (pCtxt->bEnableWNR == TRUE)
    {
        _setHeader(&sWNR, sizeof(sWNR));
        eError = OMX_GetConfig(pCtxt->ObjEcho.hEchoComp, OMX_IndexConfigAudioWindNoiseReduction, &sWNR);
        CHECK_VQE(eError, "WNR OMX_GetConfig");
        sWNR.eWindNoiseReduction = OMX_AUDIO_WNRPlusNF;
        eError = OMX_SetConfig(pCtxt->ObjEcho.hEchoComp, OMX_IndexConfigAudioWindNoiseReduction, &sWNR);
        CHECK_VQE(eError, "WNR OMX_SetConfig");
    }
    else
        LOG_WARNING(DBG_MODULE_AI, "%s,WNR not enable ,line:%d\n", __func__, __LINE__);

    if (pCtxt->bEnableANR == TRUE)
    {
        _setHeader(&sANR, sizeof(sANR));
        eError = OMX_GetConfig(pCtxt->ObjEcho.hEchoComp, OMX_IndexConfigAudioNoiseReduction, &sANR);
        CHECK_VQE(eError, "ANR OMX_GetConfig");
        sANR.nLevel = pVqeConfig->AnrCfg.nLevel;
        eError = OMX_SetConfig(pCtxt->ObjEcho.hEchoComp, OMX_IndexConfigAudioNoiseReduction, &sANR);
        CHECK_VQE(eError, "ANR OMX_SetConfig");
    }
    else
        LOG_WARNING(DBG_MODULE_AI, "%s,ANR not enable,line:%d\n", __func__, __LINE__);

    if (pCtxt->bEnableEQ == TRUE)
    {
        _setHeader(&sEQ, sizeof(sEQ));
        eError = OMX_GetConfig(pCtxt->ObjEcho.hEchoComp, OMX_IndexConfigAudioEqualizer, &sEQ);
        CHECK_VQE(eError, "EQ OMX_GetConfig");
        memcpy(sEQ.nEqTable, &pVqeConfig->EqCfg, sizeof(pVqeConfig->EqCfg));
        eError = OMX_SetConfig(pCtxt->ObjEcho.hEchoComp, OMX_IndexConfigAudioEqualizer, &sEQ);
        CHECK_VQE(eError, "EQ OMX_SetConfig");
    }
    else
        LOG_WARNING(DBG_MODULE_AI, "%s,EQ not enable,line:%d\n", __func__, __LINE__);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE MI_OMX_AI_GetVqeAttr(ILClientCtxt *pCtxt, AI_VQE_CONFIG *pVqeConfig)
{
    OMX_ERRORTYPE eError;
    OMX_AUDIO_CONFIG_AGCTYPE sAGC;
    OMX_AUDIO_CONFIG_WINDNOISEREDUCTIONTYPE sWNR;
    OMX_AUDIO_CONFIG_NOISEREDUCTIONTYPE sANR;
    OMX_AUDIO_CONFIG_MSEQUALIZERTYPE sEQ;

    if (pCtxt->ObjEcho.hEchoComp == NULL)
        return OMX_ErrorInvalidComponent;
    _setHeader(&sAGC, sizeof(sAGC));
    eError = OMX_GetConfig(pCtxt->ObjEcho.hEchoComp, OMX_IndexConfigAudioAutoGainControl, &sAGC);
    CHECK_VQE(eError, "AGC OMX_GetConfig");
    _setHeader(&sWNR, sizeof(sWNR));
    eError = OMX_GetConfig(pCtxt->ObjEcho.hEchoComp, OMX_IndexConfigAudioWindNoiseReduction, &sWNR);
    CHECK_VQE(eError, "WNR OMX_GetConfig");
    _setHeader(&sANR, sizeof(sANR));
    eError = OMX_GetConfig(pCtxt->ObjEcho.hEchoComp, OMX_IndexConfigAudioNoiseReduction, &sANR);
    CHECK_VQE(eError, "ANR OMX_GetConfig");
    _setHeader(&sEQ, sizeof(sEQ));
    eError = OMX_GetConfig(pCtxt->ObjEcho.hEchoComp, OMX_IndexConfigAudioEqualizer, &sEQ);
    CHECK_VQE(eError, "EQ OMX_GetConfig");

    pVqeConfig->WnrCfg.WnrType = sWNR.eWindNoiseReduction;
    pVqeConfig->AnrCfg.nLevel = sANR.nLevel;
    pVqeConfig->AgcCfg.AgcGain = sAGC.nTargetGain;
    memcpy(&pVqeConfig->EqCfg, sEQ.nEqTable, sizeof(pVqeConfig->EqCfg));
    LOG_DEBUG(DBG_MODULE_AI, "[AGC],gain:%d,enable:%d\n", sAGC.nTargetGain, sAGC.bAgc);
    LOG_DEBUG(DBG_MODULE_AI, "[WNR],type:%d\n", sWNR.eWindNoiseReduction);
    LOG_DEBUG(DBG_MODULE_AI, "[ANR],level:%d,enable:%d\n", sANR.nLevel, sANR.bNoiseReduction);
    LOG_DEBUG(DBG_MODULE_AI, "[ANR],enable:%d\n", sEQ.bEnable);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE MI_OMX_AI_GetRTVolume(ILClientCtxt *pCtxt, U16 *pRTVolume)
{
    OMX_ERRORTYPE eError;
    OMX_AUDIO_CONFIG_MSVOLUMETYPE stvolume;

    if (pCtxt->ObjEcho.hEchoComp == NULL)
        return OMX_ErrorInvalidComponent;
    _setHeader(&stvolume, sizeof(stvolume));
    stvolume.nPortIndex = 1;
    eError = OMX_GetConfig(pCtxt->ObjEcho.hEchoComp, OMX_IndexConfigAudioRecordingVolume, &stvolume);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s OMX_GetConfig error:%d,line:%d\n", __func__, eError, __LINE__);
        return eError;
    }
    *pRTVolume = stvolume.nVrms;
    return OMX_ErrorNone;
}

OMX_ERRORTYPE MI_OMX_AI_SetADC(ILClientCtxt *pCtxt, AiAdcConfig_t *pAdc)
{
    OMX_ERRORTYPE eError;
    OMX_AUDIO_CONFIG_ADCCONTROLTYPE stADC;

    if (pCtxt->ObjSource.hSourceComp == NULL)
        return OMX_ErrorInvalidComponent;
    _setHeader(&stADC, sizeof(stADC));
    stADC.nPortIndex = 1;
    eError = OMX_GetConfig(pCtxt->ObjSource.hSourceComp, OMX_IndexConfigAudioAdcControl, &stADC);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s OMX_SetConfig error:%d,line:%d\n", __func__, eError, __LINE__);
        return eError;
    }
    stADC.nMode = pAdc->nMode;
    stADC.nGain = pAdc->nGain;
    stADC.nPreGain = pAdc->nPreGain;
    eError = OMX_SetConfig(pCtxt->ObjSource.hSourceComp, OMX_IndexConfigAudioAdcControl, &stADC);
    if (eError != OMX_ErrorNone)
        LOG_ERROR(DBG_MODULE_AI, "%s OMX_SetConfig error:%d,line:%d\n", __func__, eError, __LINE__);
    return eError;
}

OMX_ERRORTYPE MI_OMX_AI_GetADC(ILClientCtxt *pCtxt, AiAdcConfig_t *pAdc)
{
    OMX_ERRORTYPE eError;
    OMX_AUDIO_CONFIG_ADCCONTROLTYPE stADC;

    if (pCtxt->ObjSource.hSourceComp == NULL)
        return OMX_ErrorInvalidComponent;
    memset(&stADC, 0, sizeof(stADC));
    _setHeader(&stADC, sizeof(stADC));
    stADC.nPortIndex = 1;
    eError = OMX_GetConfig(pCtxt->ObjSource.hSourceComp, OMX_IndexConfigAudioAdcControl, &stADC);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s OMX_GetConfig error:%d,line:%d\n", __func__, eError, __LINE__);
        return eError;
    }
    pAdc->nMode = stADC.nMode;
    pAdc->nGain = stADC.nGain;
    pAdc->nPreGain = stADC.nPreGain;
    return OMX_ErrorNone;
}

OMX_ERRORTYPE MI_OMXIL_AI_ReleaseStream(OMX_HANDLETYPE hASPLComp, EncStream *pstFrm)
{
    if (pstFrm != NULL && pstFrm->pStream != NULL)
    {
        OMX_FillThisBuffer(hASPLComp, pstFrm->pStream);
        return OMX_ErrorNone;
    }
    return OMX_ErrorBadParameter;
}

OMX_ERRORTYPE MI_OMXIL_AENC_GetHandle_by_Chn(ILClientCtxt *pCtxt, AencChnAttr_t *pstAttr, OMX_U32 Chn)
{
    FilterComp_t *pFilter = &pCtxt->ObjFilter[Chn];
    OMX_ERRORTYPE eError;
    OMX_STRING cComponentName;

    if (pstAttr->bEnable != TRUE)
        return OMX_ErrorNone;
    switch (pstAttr->aencdevattr.type)
    {
    case MT_G711A:
    case MT_G711U:
        cComponentName = "OMX.mstar.audio_encoder.g711";
        break;
    case MT_AMR:
        cComponentName = "OMX.mstar.audio_encoder.amr";
        break;
    case MT_AAC:
        cComponentName = "OMX.mstar.audio_encoder.aac";
        break;
    case MT_G726:
        cComponentName = "OMX.mstar.audio_encoder.g726";
        break;
    case MT_ADPCM:
        cComponentName = "OMX.mstar.audio_encoder.adpcm";
        break;
    case MT_OPUS:
        cComponentName = "OMX.mstar.audio_encoder.opus";
        break;
    default:
        LOG_ERROR(DBG_MODULE_AENC, "unknow Audio encode type,line:%d\n", __LINE__);
        return OMX_ErrorBadParameter;
    }
    eError = OMX_Wraper_GetHandle(&pFilter->hFilterComp, cComponentName, pCtxt, &pCtxt->sCallbacks);
    if (pstAttr->aencdevattr.type == MT_G711A || pstAttr->aencdevattr.type == MT_G711U)
        pFilter->aencdevattr.type = MT_G711A;
    if (eError != OMX_ErrorNone)
        return eError;
    if (pFilter->hFilterComp != NULL)
        OMX_GetState(pFilter->hFilterComp, &pFilter->eFilterCompState);
    LOG_DEBUG(DBG_MODULE_AENC, "eFilterCompState[%lu]:%d.line:%d\n", Chn, pFilter->eFilterCompState, __LINE__);
    if (pFilter->eFilterCompState != OMX_StateLoaded)
        LOG_WARNING(DBG_MODULE_AENC, "AudioEncoder Component not in loaded state at init.line:%d\n", __LINE__);
    return OMX_ErrorNone;
}

/* close both ports of the encoder */
static inline OMX_ERRORTYPE _AENC_port_control(ILClientCtxt *pCtxt, OMX_U32 Aechn)
{
    BOOL bTimeout = FALSE;
    OMX_ERRORTYPE eError;

    LOG_DEBUG(DBG_MODULE_AENC, "[%s,%d]\n", __func__, __LINE__);
    _ExpectPort(pCtxt, 0x10);
    eError = OMX_SendCommand(pCtxt->ObjFilter[Aechn].hFilterComp, OMX_CommandPortDisable, 0, 0);
    CHECK_OMX(DBG_MODULE_AENC, eError, "AENC OMX_SendCommand PortDisable");
    MI_OS_EventWait(pCtxt->hPortOpEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_AENC, bTimeout, "");

    _ExpectPort(pCtxt, 0x30);
    eError = OMX_SendCommand(pCtxt->ObjFilter[Aechn].hFilterComp, OMX_CommandPortDisable, 1, 0);
    CHECK_OMX(DBG_MODULE_AENC, eError, "AENC OMX_SendCommand PortDisable");
    MI_OS_EventWait(pCtxt->hPortOpEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_AENC, bTimeout, "");
    LOG_DEBUG(DBG_MODULE_AO, "[%s] for AENC Component.line:%d\n", __func__, __LINE__);
    return OMX_ErrorNone;
}

static OMX_ERRORTYPE _AENC_OpenUserPorts(ILClientCtxt *pCtxt, OMX_U32 AeChn);
static OMX_ERRORTYPE _AENC_CloseUserPorts(ILClientCtxt *pCtxt, OMX_U32 AeChn);

OMX_ERRORTYPE MI_OMXIL_AENC_Create_Chn(ILClientCtxt *pCtxt, AencChnAttr_t *pstAttr, OMX_U32 Chn)
{
    FilterComp_t *pFilter = &pCtxt->ObjFilter[Chn];
    OMX_ERRORTYPE eError;
    BOOL bTimeout = FALSE;

    eError = MI_OMXIL_AENC_GetHandle_by_Chn(pCtxt, pstAttr, Chn);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AENC, "[%s] failed,err:0x%x,line:%d\n", __func__, eError, __LINE__);
        return eError;
    }
    if (pFilter->hFilterComp == NULL)
        return OMX_ErrorInvalidComponent;
    LOG_DEBUG(DBG_MODULE_AENC, "AENC[%lu] Start Close Both Port.line[%d].\n", Chn, __LINE__);
    eError = _AENC_port_control(pCtxt, Chn);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AENC, "in %s,disable port of chn[%lu] failed,error[0x%x],line[%d].\n", __func__, Chn, eError, __LINE__);
        return OMX_ErrorNotReady;
    }
    LOG_DEBUG(DBG_MODULE_AENC, "AENC[%lu] Close Both Port Done.line[%d].\n", Chn, __LINE__);

    _ExpectState(pCtxt, 0x10);
    eError = OMX_SendCommand(pFilter->hFilterComp, OMX_CommandStateSet, OMX_StateIdle, 0);
    CHECK_OMX(DBG_MODULE_AENC, eError, "AENC OMX_SendCommand LOADED---->IDLE");
    MI_OS_EventWait(pCtxt->hStateSetEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_AENC, bTimeout, TO_IDLE);

    _ExpectState(pCtxt, 0x20);
    eError = OMX_SendCommand(pFilter->hFilterComp, OMX_CommandStateSet, OMX_StateExecuting, 0);
    CHECK_OMX(DBG_MODULE_AENC, eError, "AENC OMX_SendCommand IDLE---->EXE");
    MI_OS_EventWait(pCtxt->hStateSetEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_AENC, bTimeout, TO_EXE);

    eError = MI_OMX_SetupAudioEncComp(pFilter->hFilterComp, pstAttr, Chn, pCtxt->Bufferlen);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AENC, "in %s,AENC[%lu] Set Component failed,error[0x%x],line[%d]\n", __func__, Chn, eError, __LINE__);
        return OMX_ErrorBadParameter;
    }
    pFilter->FILTERport.bEnable = pstAttr->bEnable;
    pFilter->FILTERport.mode = pstAttr->mode;
    pFilter->FILTERport.chnID = pstAttr->chn.chnID;
    if (pFilter->FILTERport.mode == USER_MODE && pFilter->FILTERport.bEnable == TRUE)
    {
        eError = _AENC_OpenUserPorts(pCtxt, Chn);
        if (eError != OMX_ErrorNone)
        {
            pFilter->FILTERport.chnID = 0xffff;
            return eError;
        }
    }
    return OMX_ErrorNone;
}

OMX_ERRORTYPE MI_OMXIL_AENC_Destroy_Chn(ILClientCtxt *pCtxt, OMX_U32 AeChn)
{
    OMX_ERRORTYPE eError;
    BOOL bTimeout = FALSE;

    if (pCtxt->ObjFilter[AeChn].FILTERport.mode == USER_MODE && pCtxt->ObjFilter[AeChn].FILTERport.bEnable == TRUE)
    {
        eError = _AENC_CloseUserPorts(pCtxt, AeChn);
        if (eError != OMX_ErrorNone)
            return eError;
    }
    _ExpectState(pCtxt, 0x10);
    eError = OMX_SendCommand(pCtxt->ObjFilter[AeChn].hFilterComp, OMX_CommandStateSet, OMX_StateIdle, 0);
    CHECK_OMX(DBG_MODULE_AENC, eError, "AENC OMX_SendCommand EXE---->IDLE");
    MI_OS_EventWait(pCtxt->hStateSetEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_AENC, bTimeout, TO_IDLE);

    _ExpectState(pCtxt, 0x30);
    eError = OMX_SendCommand(pCtxt->ObjFilter[AeChn].hFilterComp, OMX_CommandStateSet, OMX_StateLoaded, 0);
    CHECK_OMX(DBG_MODULE_AENC, eError, "AENC OMX_SendCommand IDLE---->LOADED");
    MI_OS_EventWait(pCtxt->hStateSetEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_AENC, bTimeout, TO_LOADED);
    LOG_DEBUG(DBG_MODULE_AENC, "AENC Cleanup.line:%d\n", __LINE__);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE MI_OMXIL_FREE_HANDLE(ILClientCtxt *pCtxt, OMX_U32 AeChn, ChnType_e type)
{
    OMX_HANDLETYPE hComp;
    OMX_ERRORTYPE eError;

    switch (type)
    {
    case 0:
        break;
    case 2:
        hComp = pCtxt->ObjFilter[AeChn].hFilterComp;
        if (hComp != NULL)
        {
            eError = OMX_Wraper_FreeHandle(hComp);
            if (eError != OMX_ErrorNone)
            {
                LOG_ERROR(DBG_MODULE_AENC, "AENC[%lu] free handle failed,error[0x%x],line[%d].\n", AeChn, eError, 2855);
                return eError;
            }
            pCtxt->ObjFilter[AeChn].hFilterComp = NULL; /* a later encoder can get the same address */
        }
        break;
    case 3:
        hComp = pCtxt->ObjDec.hDecComp;
        if (hComp != NULL)
        {
            eError = OMX_Wraper_FreeHandle(hComp);
            if (eError != OMX_ErrorNone)
            {
                LOG_ERROR(DBG_MODULE_AENC, "ADEC[%lu] free handle failed,error[0x%x],line[%d].\n", AeChn, eError, 2869);
                return eError;
            }
        }
        break;
    default:
        LOG_ERROR(DBG_MODULE_ALL, "undefine channel type.\n");
        return OMX_ErrorBadParameter;
    }
    return OMX_ErrorNone;
}

OMX_ERRORTYPE MI_OMXIL_AENC_GetStream(ILClientCtxt *pCtxt, EncStream *pStream, OMX_S32 MilliSec, OMX_S32 chn)
{
    OMX_BUFFERHEADERTYPE *pBufHeader;
    BOOL bTimeout = FALSE;

    MI_OS_EventReset(pCtxt->hFillBufDoneEvent[chn]);
    if (pCtxt->nOutBufReadyCount[chn] <= 0)
    {
        if (MilliSec == 0)
            return OMX_ErrorNotReady;
        if (MilliSec == -1)
            MI_OS_EventWait(pCtxt->hFillBufDoneEvent[chn], WAIT_FOREVER, &bTimeout);
        else if (MilliSec > 0)
        {
            MI_OS_EventWait(pCtxt->hFillBufDoneEvent[chn], MilliSec, &bTimeout);
            if (bTimeout == TRUE)
                return OMX_ErrorTimeout;
        }
    }

    MI_OS_MutexLock(pCtxt->hOutLock);
    if (pCtxt->ObjFilter[chn].pOutputportQueue != NULL)
    {
        pCtxt->nOutBufReadyCount[chn]--;
        pBufHeader = mi_dequeue(pCtxt->ObjFilter[chn].pOutputportQueue);
        if (pBufHeader != NULL)
        {
            pStream->pStream = pBufHeader;
            pStream->BufAddr = pBufHeader->pBuffer;
            pStream->BufLen = pBufHeader->nFilledLen;
            pStream->TimeStamp = pBufHeader->nTimeStamp;
            MI_OS_MutexUnlock(pCtxt->hOutLock);
            return OMX_ErrorNone;
        }
    }
    MI_OS_MutexUnlock(pCtxt->hOutLock);
    return OMX_ErrorUndefined;
}

OMX_ERRORTYPE MI_OMXIL_AENC_StartStream(ILClientCtxt *pCtxt, OMX_S32 chn)
{
    mi_queue_t *queue;
    OMX_BUFFERHEADERTYPE *pBufHeader;
    U32 i;
    S32 procParam[3];

    if (pCtxt == NULL || pCtxt->ObjFilter[chn].hFilterComp == NULL)
    {
        LOG_ERROR(DBG_MODULE_AENC, "pCtxt = NULL,or hFilterComp = NULL.line:%d\n", __LINE__);
        return OMX_ErrorBadParameter;
    }
    pBufHeader = NULL;
    for (i = 0; i < 4; i++)
    {
        queue = pCtxt->ObjFilter[chn].pOutputportQueue;
        if (queue != NULL)
            pBufHeader = mi_dequeue(queue);
        if (pBufHeader != NULL)
        {
            pBufHeader->nFilledLen = 0;
            LOG_DEBUG(DBG_MODULE_AENC, "[AENC]!!! fill buffer.line:%d\n", __LINE__);
            OMX_FillThisBuffer(pCtxt->ObjFilter[chn].hFilterComp, pBufHeader);
            procParam[0] = chn;
            procParam[1] = 1;
            procParam[2] = 1;
            MI_Procfs_SendCmd(CMD_AENC_SET_SendOmx, (S8 *)procParam, 12);
        }
    }
    return OMX_ErrorNone;
}

S32 MI_OMXIL_AENC_GetFD(ILClientCtxt *pCtxt, OMX_S32 chn)
{
    if (pCtxt == NULL || pCtxt->ObjFilter[chn].hFilterComp == NULL)
    {
        LOG_ERROR(DBG_MODULE_AENC, "pCtxt = NULL,or hFilterComp = NULL.line:%d\n", __LINE__);
        return -1;
    }
    if ((U32)chn < 4)
        return pCtxt->ObjFilter[chn].streamFd[0];
    LOG_ERROR(DBG_MODULE_AENC, "chn is out of range.line:%d\n", __LINE__);
    return -1;
}

S32 MI_OMXIL_AI_GetFD(ILClientCtxt *pCtxt, OMX_S32 chn)
{
    if (pCtxt == NULL || pCtxt->ObjSplit.hSplitComp == NULL)
    {
        LOG_ERROR(DBG_MODULE_AI, "pCtxt = NULL,or hFilterComp = NULL.line:%d\n", __LINE__);
        return -1;
    }
    if ((U32)chn < 4)
        return pCtxt->ObjSplit.streamFd[chn][0];
    LOG_ERROR(DBG_MODULE_AI, "chn is out of range.line:%d\n", __LINE__);
    return -1;
}

static inline S32 *_GetPipeFd(ILClientCtxt *pCtxt, OMX_U32 chn, Omx_Pipe_e PipeModule)
{
    switch (PipeModule)
    {
    case MI_OMXIL_PIPE_AI:
        return pCtxt->ObjSplit.streamFd[chn];
    case MI_OMXIL_PIPE_AENC:
        return pCtxt->ObjFilter[chn].streamFd;
    case MI_OMXIL_PIPE_ADEC:
        return pCtxt->ObjDec.streamFd;
    case MI_OMXIL_PIPE_AO:
        return pCtxt->ObjSink.streamFd;
    default:
        return NULL;
    }
}

S32 MI_OMXIL_CreatePIPE(ILClientCtxt *pCtxt, OMX_U32 chn, Omx_Pipe_e PipeModule)
{
    S32 *pFd = _GetPipeFd(pCtxt, chn, PipeModule);

    if (pFd == NULL)
    {
        LOG_ERROR(DBG_MODULE_ALL, "cannot recognize pipe type:%d\n", PipeModule);
        return 1;
    }
    return MI_OS_CreatePipe(pFd);
}

S32 MI_OMXIL_DestroyPIPE(ILClientCtxt *pCtxt, OMX_U32 chn, Omx_Pipe_e PipeModule)
{
    S32 *pFd = _GetPipeFd(pCtxt, chn, PipeModule);

    if (pFd == NULL)
    {
        LOG_ERROR(DBG_MODULE_ALL, "%s,cannot recognize pipe type:%d\n", __func__, PipeModule);
        return 1;
    }
    return MI_OS_DestroyPipe(pFd);
}

S32 MI_OMXIL_Audio_ReadPipe(Omx_Pipe_e PipeModule, ILClientCtxt *pCtxt, OMX_U32 chn, void *buf, int byte)
{
    S32 *pFd = _GetPipeFd(pCtxt, chn, PipeModule);

    if (pFd == NULL)
    {
        LOG_ERROR(DBG_MODULE_ALL, "%s,cannot recognize pipe type:%d\n", __func__, PipeModule);
        return 1;
    }
    return MI_OS_ReadPipe(pFd, buf, byte);
}

S32 MI_OMXIL_Audio_WritePipe(Omx_Pipe_e PipeModule, ILClientCtxt *pCtxt, OMX_U32 chn, void *buf, int byte)
{
    S32 *pFd = _GetPipeFd(pCtxt, chn, PipeModule);

    if (pFd == NULL)
    {
        LOG_ERROR(DBG_MODULE_ALL, "%s,cannot recognize pipe type:%d\n", __func__, PipeModule);
        return 1;
    }
    return MI_OS_WritePipe(pFd, buf, byte);
}

OMX_ERRORTYPE MI_OMXIL_AENC_ReleaseStream(ILClientCtxt *pCtxt, EncStream *pStream, OMX_S32 chn)
{
    S32 procParam[3];

    if (pStream == NULL || pStream->pStream == NULL)
        return OMX_ErrorBadParameter;
    if (pCtxt != NULL)
    {
        if (pCtxt->ObjFilter[chn].hFilterComp != NULL)
        {
            pStream->pStream->nFilledLen = 0;
            OMX_FillThisBuffer(pCtxt->ObjFilter[chn].hFilterComp, pStream->pStream);
            procParam[0] = chn;
            procParam[1] = 1;
            procParam[2] = 1;
            MI_Procfs_SendCmd(CMD_AENC_SET_SendOmx, (S8 *)procParam, 12);
            return OMX_ErrorNone;
        }
    }
    LOG_ERROR(DBG_MODULE_AENC, "pCtxt = NULL,or hFilterComp = NULL.line:%d\n", __LINE__);
    return OMX_ErrorBadParameter;
}

/* The frame is copied in pieces of the size of the input buffers; the encoder joins them again. */
OMX_ERRORTYPE MI_OMXIL_AENC_SendFrame(ILClientCtxt *pCtxt, AudioFrame_t *pFrame, OMX_U32 Chn)
{
    FilterComp_t *pFilter;
    OMX_BUFFERHEADERTYPE *pBufHeader;
    OMX_ERRORTYPE eError;
    U32 nSent, nLen;
    U32 nWait;

    if (pCtxt == NULL)
    {
        LOG_DEBUG(DBG_MODULE_AENC, "pCtxt = NULL.line:%d\n", __LINE__);
        return OMX_ErrorBadParameter;
    }
    if (pFrame == NULL || pFrame->bufAddr == NULL)
    {
        LOG_DEBUG(DBG_MODULE_AENC, "pFrame = NULL,or bufAddr = 0.line:%d\n", __LINE__);
        return OMX_ErrorBadParameter;
    }
    LOG_DEBUG(DBG_MODULE_AENC, "[%s,%d]\n", __func__, __LINE__);
    pFilter = &pCtxt->ObjFilter[Chn];
    if (pFilter->hFilterComp == NULL)
        return OMX_ErrorInvalidComponent;
    if (pFilter->pInputportQueue == NULL)
    {
        LOG_ERROR(DBG_MODULE_AENC, "AENC[%lu] is not in user mode.line:%d\n", Chn, __LINE__);
        return OMX_ErrorInvalidState;
    }
    for (nSent = 0; nSent < pFrame->bufLen; nSent += nLen)
    {
        nWait = 0;
        while ((pBufHeader = mi_dequeue(pFilter->pInputportQueue)) == NULL)
        {
            if (nWait >= SEND_FRAME_WAIT)
                return OMX_ErrorTimeout;
            usleep(5000);
            nWait += 5;
        }
        nLen = pFrame->bufLen - nSent;
        if (nLen > pBufHeader->nAllocLen)
            nLen = pBufHeader->nAllocLen;
        memcpy(pBufHeader->pBuffer, (U8 *)pFrame->bufAddr + nSent, nLen);
        pBufHeader->nFilledLen = nLen;
        pBufHeader->nTimeStamp = pFrame->timeStamp;
        eError = OMX_EmptyThisBuffer(pFilter->hFilterComp, pBufHeader);
        if (eError != OMX_ErrorNone)
        {
            mi_queue(pFilter->pInputportQueue, pBufHeader);
            return eError;
        }
    }
    return OMX_ErrorNone;
}

OMX_ERRORTYPE MI_OMXIL_ADEC_GetHandle_by_Chn(ILClientCtxt *pCtxt, AdecChnAttr_t *pstAttr, OMX_U32 Chn)
{
    OMX_ERRORTYPE eError;
    OMX_STRING cComponentName = NULL;

    LOG_DEBUG(DBG_MODULE_ADEC, "[%s,%d]\n", __func__, __LINE__);
    switch (pstAttr->adecdevattr.type)
    {
    case MT_G711A:
    case MT_G711U:
        cComponentName = "OMX.mstar.audio_decoder.g711";
        break;
    case MT_AMR:
        cComponentName = "OMX.mstar.audio_decoder.amr";
        break;
    case MT_G726:
        cComponentName = "OMX.mstar.audio_decoder.g726";
        break;
    case MT_ADPCM:
        cComponentName = "OMX.mstar.audio_decoder.adpcm";
        break;
    case MT_OPUS:
        cComponentName = "OMX.mstar.audio_decoder.opus";
        break;
    default:
        break;
    }
    if (cComponentName != NULL)
    {
        eError = OMX_Wraper_GetHandle(&pCtxt->ObjDec.hDecComp, cComponentName, pCtxt, &pCtxt->sCallbacks);
        if (eError != OMX_ErrorNone)
        {
            LOG_ERROR(DBG_MODULE_ADEC, "[%s] Get Handle failed,err:%d,line:%d\n", __func__, eError, __LINE__);
            return eError;
        }
    }
    if (pCtxt->ObjDec.hDecComp != NULL)
        OMX_GetState(pCtxt->ObjDec.hDecComp, &pCtxt->ObjDec.eDecCompState);
    LOG_DEBUG(DBG_MODULE_ADEC, "eDecCompState:%d.line:%d\n", pCtxt->ObjDec.eDecCompState, __LINE__);
    if (pCtxt->ObjDec.eDecCompState != OMX_StateLoaded)
        LOG_DEBUG(DBG_MODULE_ADEC, "AudioDecoder Component not in loaded state at init.line:%d\n", __LINE__);
    return OMX_ErrorNone;
}

/* close both ports of the decoder */
static inline OMX_ERRORTYPE _ADEC_port_control(ILClientCtxt *pCtxt)
{
    BOOL bTimeout = FALSE;
    OMX_ERRORTYPE eError;

    LOG_DEBUG(DBG_MODULE_AENC, "[%s,%d]\n", __func__, __LINE__);
    _ExpectPort(pCtxt, 0x100);
    eError = OMX_SendCommand(pCtxt->ObjDec.hDecComp, OMX_CommandPortDisable, 0, 0);
    CHECK_OMX(DBG_MODULE_ADEC, eError, "ADEC OMX_SendCommand PortDisable");
    MI_OS_EventWait(pCtxt->hPortOpEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_ADEC, bTimeout, "");

    _ExpectPort(pCtxt, 0x1);
    eError = OMX_SendCommand(pCtxt->ObjDec.hDecComp, OMX_CommandPortDisable, 1, 0);
    CHECK_OMX(DBG_MODULE_ADEC, eError, "ADEC OMX_SendCommand PortDisable");
    MI_OS_EventWait(pCtxt->hPortOpEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_ADEC, bTimeout, "");
    LOG_DEBUG(DBG_MODULE_ADEC, "[%s] for ADEC Component.line:%d\n", __func__, __LINE__);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE MI_OMXIL_ADEC_Create_Chn(ILClientCtxt *pCtxt, OMX_U32 Chn, AdecChnAttr_t *pstAttr)
{
    OMX_ERRORTYPE eError;
    BOOL bTimeout = FALSE;

    eError = MI_OMXIL_ADEC_GetHandle_by_Chn(pCtxt, pstAttr, Chn);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_ADEC, "[%s] failed,err:%d,line:%d\n", __func__, eError, __LINE__);
        return eError;
    }
    if (pCtxt->ObjDec.hDecComp == NULL)
        return OMX_ErrorInvalidComponent;
    LOG_DEBUG(DBG_MODULE_AENC, "ADEC[%lu] Start Close Both Port.line[%d].\n", Chn, __LINE__);
    eError = _ADEC_port_control(pCtxt);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_ADEC, "in %s,disable port of chn[%lu] failed,error[0x%x],line[%d].\n", __func__, Chn, eError, __LINE__);
        return OMX_ErrorNotReady;
    }
    LOG_DEBUG(DBG_MODULE_ADEC, "ADEC[%lu] Close Both Port Done.line[%d].\n", Chn, __LINE__);

    _ExpectState(pCtxt, 0x1000);
    eError = OMX_SendCommand(pCtxt->ObjDec.hDecComp, OMX_CommandStateSet, OMX_StateIdle, 0);
    CHECK_OMX(DBG_MODULE_ADEC, eError, "ADEC OMX_SendCommand LOADED---->IDLE");
    MI_OS_EventWait(pCtxt->hStateSetEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_AENC, bTimeout, TO_IDLE);

    _ExpectState(pCtxt, 0x2000);
    eError = OMX_SendCommand(pCtxt->ObjDec.hDecComp, OMX_CommandStateSet, OMX_StateExecuting, 0);
    CHECK_OMX(DBG_MODULE_ADEC, eError, "ADEC OMX_SendCommand IDLE---->EXE");
    MI_OS_EventWait(pCtxt->hStateSetEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_AENC, bTimeout, TO_EXE);

    eError = MI_OMX_SetupAudioDecComp(pCtxt->ObjDec.hDecComp, pstAttr, pCtxt->Bufferlen, Chn);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_ADEC, "in %s,ADEC[%lu] Set Component failed,error[0x%x],line[%d]\n", __func__, Chn, eError, __LINE__);
        return OMX_ErrorBadParameter;
    }
    pCtxt->ObjDec.Decport.bEnable = pstAttr->bEnable;
    pCtxt->ObjDec.Decport.mode = pstAttr->mode;
    pCtxt->ObjDec.Decport.chnID = pstAttr->chn.chnID;
    pCtxt->DecCompTunnelPort = 1;
    pCtxt->nAdecStreamReadByte = 0;
    pCtxt->nAdecStreamLen = 0;
    pCtxt->nDecInBufCount = 1;
    pCtxt->sBlockAdec = 0;
    pCtxt->nAecReadyCount = 0;
    return OMX_ErrorNone;
}

OMX_ERRORTYPE MI_OMXIL_ADEC_Destroy_Chn(ILClientCtxt *pCtxt, OMX_S32 AdChn)
{
    OMX_ERRORTYPE eError;
    BOOL bTimeout = FALSE;

    _ExpectState(pCtxt, 0x1000);
    eError = OMX_SendCommand(pCtxt->ObjDec.hDecComp, OMX_CommandStateSet, OMX_StateIdle, 0);
    CHECK_OMX(DBG_MODULE_ADEC, eError, "ADEC OMX_SendCommand EXE---->IDLE");
    MI_OS_EventWait(pCtxt->hStateSetEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_AENC, bTimeout, TO_IDLE);

    _ExpectState(pCtxt, 0x3000);
    eError = OMX_SendCommand(pCtxt->ObjDec.hDecComp, OMX_CommandStateSet, OMX_StateLoaded, 0);
    CHECK_OMX(DBG_MODULE_ADEC, eError, "ADEC OMX_SendCommand IDLE---->LOADED");
    MI_OS_EventWait(pCtxt->hStateSetEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_AENC, bTimeout, TO_LOADED);
    LOG_DEBUG(DBG_MODULE_AENC, "ADEC Cleanup.line:%d\n", __LINE__);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE MI_OMXIL_ADEC_GetFrame(ILClientCtxt *pCtxt, OMX_U32 Chn, AudioFrame_t *pFrame, S32 MilliSec)
{
    AudioCtxt_t *pAudioCtxt = MI_Audio_GetCtxt();
    BufferList *pList = pCtxt->pDataOutBufferList;
    OMX_BUFFERHEADERTYPE *pBufHeader;
    BOOL bTimeout = FALSE;

    LOG_DEBUG(DBG_MODULE_ADEC, "MI_OMXIL_ADEC_GetFrame nOutBufReadyCount <%ld>.line:%d\n", pCtxt->nOutBufReadyCount[Chn], __LINE__);
    if (pCtxt->bDecCompIsTunnel == TRUE)
    {
        LOG_DEBUG(DBG_MODULE_ADEC, "OMXIL dec component is tunnel, can't get frame.line:%d\n", __LINE__);
        return OMX_ErrorInvalidState;
    }
    if (pCtxt->nOutBufReadyCount[Chn] <= 0)
    {
        if (MilliSec == 0)
            return OMX_ErrorNotReady;
        if (MilliSec == -1)
        {
            MI_OS_EventReset(pCtxt->hFillBufDoneEvent[Chn]);
            MI_OS_EventWait(pCtxt->hFillBufDoneEvent[Chn], WAIT_FOREVER, &bTimeout);
        }
        else if (MilliSec > 0)
        {
            MI_OS_EventReset(pCtxt->hFillBufDoneEvent[Chn]);
            MI_OS_EventWait(pCtxt->hFillBufDoneEvent[Chn], MilliSec, &bTimeout);
            if (bTimeout == TRUE)
                return OMX_ErrorTimeout;
        }
    }
    if (pList == NULL || pList->pBufHdr == NULL)
        return OMX_ErrorNotReady;
    MI_OS_MutexLock(pCtxt->hOutLock);
    pCtxt->nOutBufReadyCount[Chn]--;
    MI_OS_MutexUnlock(pCtxt->hOutLock);

    pBufHeader = pList->pBufHdr;
    pList->pBufHdr = NULL;
    pFrame->bufAddr = pBufHeader->pBuffer;
    pFrame->bufLen = pBufHeader->nFilledLen;
    pFrame->timeStamp = pBufHeader->nTimeStamp;
    pFrame->bitWidth = pAudioCtxt->tAoAttr.bitWidth;
    pFrame->soundMode = pAudioCtxt->tAoAttr.soundMode;
    return OMX_ErrorNone;
}

static inline void _ADEC_SendStream(ILClientCtxt *pCtxt, S32 sBlock)
{
    OMX_BUFFERHEADERTYPE *pBufHeader;
    BOOL bLast;
    S32 procParam[3];

    if (pCtxt->pAdecStream == NULL || pCtxt->ObjDec.hDecComp == NULL || pCtxt->ObjDec.pInputportQueue == NULL || pCtxt->ObjDec.pInputportQueue->first == NULL)
        return;
    pBufHeader = pCtxt->ObjDec.pInputportQueue->first->data;
    MI_OS_MutexLock(pCtxt->hSourceInLock);
    pCtxt->nDecInBufCount--;
    MI_OS_MutexUnlock(pCtxt->hSourceInLock);
    if (pBufHeader == NULL)
        return;

    bLast = pCtxt->nAdecStreamLen < pBufHeader->nAllocLen;
    _FillFirstBuffer(pCtxt, pBufHeader);
    if (pCtxt->ObjDec.StopFlag == TRUE)
        return;
    OMX_EmptyThisBuffer(pCtxt->ObjDec.hDecComp, pBufHeader);
    procParam[0] = pCtxt->ObjDec.Decport.chnID;
    procParam[1] = 1;
    procParam[2] = 1;
    MI_Procfs_SendCmd(CMD_ADEC_SET_SendOmx, (S8 *)procParam, sizeof(procParam));
    if (bLast)
        LOG_DEBUG(DBG_MODULE_ADEC, "Empty buffer into decoder Component<%p>\n", pCtxt->ObjDec.hDecComp);
    if (sBlock == -1)
        _WaitStreamDone();
}

OMX_ERRORTYPE MI_OMXIL_ADEC_SendStream(ILClientCtxt *pCtxt, AudioStream_t *pStream, S32 sBlock, AdecCallback_t *pCallback, OMX_U32 AdChn)
{
    if (pCtxt == NULL)
    {
        LOG_DEBUG(DBG_MODULE_ADEC, "pCtxt = NULL.line:%d\n", __LINE__);
        return OMX_ErrorBadParameter;
    }
    if (sBlock == 0 && pCallback == NULL)
    {
        LOG_DEBUG(DBG_MODULE_ADEC, "pCallback = NULL.sBlock = 0.line:%d\n", __LINE__);
        return OMX_ErrorBadParameter;
    }
    if (pStream == NULL || pStream->stream == NULL)
    {
        LOG_DEBUG(DBG_MODULE_ADEC, "pStream = NULL,or stream = 0.line:%d\n", __LINE__);
        return OMX_ErrorBadParameter;
    }
    LOG_DEBUG(DBG_MODULE_ADEC, "MI_OMXIL_ADEC_SendStream sBlock:%d, nDecInBufCount:%lu pCallback:%p.line:%d\n", sBlock, pCtxt->nDecInBufCount, pCallback, __LINE__);
    _StartStream(pCtxt, pStream->stream, pStream->len, sBlock, pCallback);
    _ADEC_SendStream(pCtxt, sBlock);
    return OMX_ErrorNone;
}

/* the condition for an opened or closed port of the splitter */
static OMX_U32 _SELCET_PORT(OMX_U32 chn, OMX_BOOL bEnable)
{
    if (chn < 4 && bEnable == OMX_TRUE)
        return 2 * chn + 2;
    if (chn < 4 && bEnable == OMX_FALSE)
        return 2 * chn + 1;
    return OMX_ErrorBadParameter;
}

static inline OMX_ERRORTYPE _MI_AENC_ALLOCATE_BUFFERS(ILClientCtxt *pCtxt, OMX_U32 AeChn)
{
    FilterComp_t *pFilter = &pCtxt->ObjFilter[AeChn];
    OMX_PARAM_PORTDEFINITIONTYPE sPortDef;
    OMX_ERRORTYPE eError;

    _GetPortDef(pFilter->hFilterComp, 1, &sPortDef);
    eError = MI_OMXIL_AllocateBuffers(pCtxt, pFilter->hFilterComp, &sPortDef, AeChn);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AENC, "in %s,AENC[%lu] OUTPORT Allocate buffer failed,error[0x%x],line[%d].\n", __func__, AeChn, eError, __LINE__);
        return OMX_ErrorNotReady;
    }
    if (pFilter->FILTERport.mode == USER_MODE && pFilter->FILTERport.bEnable == TRUE)
    {
        sPortDef.nPortIndex = 0;
        OMX_GetParameter(pFilter->hFilterComp, OMX_IndexParamPortDefinition, &sPortDef);
        eError = MI_OMXIL_AllocateBuffers(pCtxt, pFilter->hFilterComp, &sPortDef, AeChn);
        if (eError != OMX_ErrorNone)
        {
            LOG_ERROR(DBG_MODULE_AENC, "in %s,AENC[%lu] INPORT Allocate buffer failed,error[0x%x],line[%d].\n", __func__, AeChn, eError, __LINE__);
            return OMX_ErrorNotReady;
        }
    }
    return OMX_ErrorNone;
}

static inline void _MI_AENC_FREE_BUFFERS(ILClientCtxt *pCtxt, OMX_U32 AeChn)
{
    FilterComp_t *pFilter = &pCtxt->ObjFilter[AeChn];
    OMX_ERRORTYPE eError;

    eError = MI_OMXIL_DeInitBuffer(pCtxt, pFilter->hFilterComp, 1, 1, AeChn);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AENC, "[%s] failed. err:%d,line:%d", __func__, eError, __LINE__);
        return;
    }
    if (pFilter->FILTERport.mode == USER_MODE)
    {
        eError = MI_OMXIL_DeInitBuffer(pCtxt, pFilter->hFilterComp, 0, 0, AeChn);
        if (eError != OMX_ErrorNone)
            LOG_ERROR(DBG_MODULE_AENC, "[%s] failed. err:%d,line:%d", __func__, eError, __LINE__);
    }
}

/* In user mode nothing is bound to the encoder: both ports have buffers of their own while the channel exists. */
static OMX_ERRORTYPE _AENC_OpenUserPorts(ILClientCtxt *pCtxt, OMX_U32 AeChn)
{
    OMX_HANDLETYPE hFilterComp = pCtxt->ObjFilter[AeChn].hFilterComp;
    OMX_ERRORTYPE eError;
    BOOL bTimeout = FALSE;

    pCtxt->nOutBufReadyCount[AeChn] = 0;
    _ExpectPort(pCtxt, 0x60);
    eError = OMX_SendCommand(hFilterComp, OMX_CommandPortEnable, 0, 0);
    CHECK_OMX(DBG_MODULE_AENC, eError, "AENC OMX_SendCommand PortEnable");
    eError = OMX_SendCommand(hFilterComp, OMX_CommandPortEnable, 1, 0);
    CHECK_OMX(DBG_MODULE_AENC, eError, "AENC OMX_SendCommand PortEnable");
    eError = _MI_AENC_ALLOCATE_BUFFERS(pCtxt, AeChn);
    CHECK_OMX(DBG_MODULE_AENC, eError, "AENC ALLOCATE BUFFER FAIL");
    MI_OS_EventWait(pCtxt->hPortOpEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_AENC, bTimeout, "");
    return OMX_ErrorNone;
}

static OMX_ERRORTYPE _AENC_CloseUserPorts(ILClientCtxt *pCtxt, OMX_U32 AeChn)
{
    OMX_HANDLETYPE hFilterComp = pCtxt->ObjFilter[AeChn].hFilterComp;
    OMX_ERRORTYPE eError;
    BOOL bTimeout = FALSE;

    _ExpectPort(pCtxt, 0x3);
    eError = OMX_SendCommand(hFilterComp, OMX_CommandFlush, 0, 0);
    CHECK_OMX(DBG_MODULE_AENC, eError, "AENC OMX_SendCommand PortFlush");
    eError = OMX_SendCommand(hFilterComp, OMX_CommandFlush, 1, 0);
    CHECK_OMX(DBG_MODULE_AENC, eError, "AENC OMX_SendCommand PortFlush");
    MI_OS_EventWait(pCtxt->hPortOpEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_AENC, bTimeout, "");

    _ExpectPort(pCtxt, 0x30);
    eError = OMX_SendCommand(hFilterComp, OMX_CommandPortDisable, 0, 0);
    CHECK_OMX(DBG_MODULE_AENC, eError, "AENC OMX_SendCommand PortDisable");
    eError = OMX_SendCommand(hFilterComp, OMX_CommandPortDisable, 1, 0);
    CHECK_OMX(DBG_MODULE_AENC, eError, "AENC OMX_SendCommand PortDisable");
    _MI_AENC_FREE_BUFFERS(pCtxt, AeChn);
    MI_OS_EventWait(pCtxt->hPortOpEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_AENC, bTimeout, "");
    return OMX_ErrorNone;
}

static inline OMX_ERRORTYPE _MI_ADEC_ALLOCATE_BUFFERS(ILClientCtxt *pCtxt, OMX_U32 AdChn)
{
    OMX_HANDLETYPE hDecComp = pCtxt->ObjDec.hDecComp;
    OMX_PARAM_PORTDEFINITIONTYPE sPortDef;
    OMX_ERRORTYPE eError;

    _GetPortDef(hDecComp, 0, &sPortDef);
    eError = MI_OMXIL_AllocateBuffers(pCtxt, hDecComp, &sPortDef, AdChn);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AENC, "in %s,ADEC[%lu] OUTPORT Allocate buffer failed,error[0x%x],line[%d].\n", __func__, AdChn, eError, __LINE__);
        return OMX_ErrorNotReady;
    }
    if (pCtxt->ObjDec.Decport.mode == USER_MODE && pCtxt->ObjDec.Decport.bEnable == TRUE)
    {
        sPortDef.nPortIndex = 1;
        OMX_GetParameter(hDecComp, OMX_IndexParamPortDefinition, &sPortDef);
        eError = MI_OMXIL_AllocateBuffers(pCtxt, hDecComp, &sPortDef, AdChn);
        if (eError != OMX_ErrorNone)
        {
            LOG_ERROR(DBG_MODULE_AENC, "in %s,ADEC[%lu] OUTPORT Allocate buffer failed,error[0x%x],line[%d].\n", __func__, AdChn, eError, __LINE__);
            return OMX_ErrorNotReady;
        }
    }
    return OMX_ErrorNone;
}

static inline void _MI_ADEC_FREE_BUFFERS(ILClientCtxt *pCtxt)
{
    OMX_ERRORTYPE eError;

    eError = MI_OMXIL_DeInitBuffer(pCtxt, pCtxt->ObjDec.hDecComp, 0, 0, 0);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AENC, "[%s] failed. err:%d,line:%d", __func__, eError, __LINE__);
        return;
    }
    if (pCtxt->ObjDec.Decport.mode == USER_MODE)
    {
        eError = MI_OMXIL_DeInitBuffer(pCtxt, pCtxt->ObjDec.hDecComp, 0, 0, 0);
        if (eError != OMX_ErrorNone)
            LOG_ERROR(DBG_MODULE_AENC, "[%s] failed. err:%d,line:%d", __func__, eError, __LINE__);
    }
}

static inline BOOL _IsTunnel(PortCond_t *pSrc, PortCond_t *pDest)
{
    return pSrc->bEnable == TRUE && pSrc->mode == TUNNEL_MODE && pDest->bEnable == TRUE && pDest->mode == TUNNEL_MODE;
}

static inline OMX_ERRORTYPE _MI_OMXIL_SYS_Connect_AIAENC(ILClientCtxt *pCtxt, OMX_U32 src_chn, OMX_U32 dest_chn)
{
    FilterComp_t *pFilter = &pCtxt->ObjFilter[dest_chn];
    OMX_HANDLETYPE hSplitComp = pCtxt->ObjSplit.hSplitComp;
    OMX_ERRORTYPE eError;
    BOOL bTimeout = FALSE;

    if (!_IsTunnel(&pCtxt->ObjSplit.ASPLportcond[src_chn], &pFilter->FILTERport))
        return OMX_ErrorNone;
    if (hSplitComp == NULL || pFilter->hFilterComp == NULL)
        return OMX_ErrorInvalidComponent;
    LOG_DEBUG(DBG_MODULE_BIND, "[TUNNEL MODE],Start switch .........,line:%d\n", __LINE__);
    LOG_DEBUG(DBG_MODULE_BIND, "AI[%lu]<----->AENC[%lu],line[%d]\n", src_chn, dest_chn, __LINE__);
    OMX_Wraper_SetupTunnel(hSplitComp, src_chn + 1, pFilter->hFilterComp, 0);
    LOG_DEBUG(DBG_MODULE_SYS, "!!! SetupTunnel success!line:%d\n", __LINE__);
    LOG_DEBUG(DBG_MODULE_SYS, "!!! pCtxt->ObjEcho.hEchoComp:0x%p, pCtxt->hSourceComp:%p,pCtxt->hFilterComp:0x%p pCtxt->hSplitterComp:%p.line:%d\n", pCtxt->ObjEcho.hEchoComp, pCtxt->ObjSource.hSourceComp, pFilter->hFilterComp, hSplitComp, __LINE__);

    _ExpectPort(pCtxt, _SELCET_PORT(src_chn, OMX_TRUE) | 0x60);
    eError = OMX_SendCommand(pFilter->hFilterComp, OMX_CommandPortEnable, 0, 0);
    CHECK_OMX(DBG_MODULE_AENC, eError, "AENC OMX_SendCommand PortEnable");
    eError = OMX_SendCommand(hSplitComp, OMX_CommandPortEnable, src_chn + 1, 0);
    CHECK_OMX(DBG_MODULE_AENC, eError, "AI OMX_SendCommand PortEnable");
    eError = OMX_SendCommand(pFilter->hFilterComp, OMX_CommandPortEnable, 1, 0);
    CHECK_OMX(DBG_MODULE_AENC, eError, "AENC OMX_SendCommand PortEnable");
    eError = _MI_AENC_ALLOCATE_BUFFERS(pCtxt, dest_chn);
    CHECK_OMX(DBG_MODULE_AENC, eError, "AENC ALLOCATE BUFFER FAIL");
    MI_OS_EventWait(pCtxt->hPortOpEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_AENC, bTimeout, "");
    return OMX_ErrorNone;
}

static inline OMX_ERRORTYPE _MI_OMXIL_SYS_Connect_ADECAO(ILClientCtxt *pCtxt, OMX_U32 src_chn, OMX_U32 dest_chn)
{
    OMX_HANDLETYPE hDecComp = pCtxt->ObjDec.hDecComp;
    OMX_ERRORTYPE eError;
    BOOL bTimeout = FALSE;

    if (!_IsTunnel(&pCtxt->ObjDec.Decport, &pCtxt->ObjSink.SINKportcond))
        return OMX_ErrorNone;
    if (hDecComp == NULL || pCtxt->ObjSink.hSinkComp == NULL)
        return OMX_ErrorInvalidComponent;
    LOG_DEBUG(DBG_MODULE_BIND, "[TUNNEL MODE],Start switch .........,line:%d\n", __LINE__);
    LOG_DEBUG(DBG_MODULE_BIND, "ADEC[%lu]<----->AO[%lu],line[%d]\n", src_chn, dest_chn, __LINE__);
    OMX_Wraper_SetupTunnel(hDecComp, 1, pCtxt->ObjSink.hSinkComp, 0);
    LOG_DEBUG(DBG_MODULE_SYS, "!!! SetupTunnel success!line:%d\n", __LINE__);

    _ExpectPort(pCtxt, 0x222);
    eError = OMX_SendCommand(pCtxt->ObjSink.hSinkComp, OMX_CommandPortEnable, 0, 0);
    CHECK_OMX(DBG_MODULE_AO, eError, "AO OMX_SendCommand PortEnable");
    eError = OMX_SendCommand(hDecComp, OMX_CommandPortEnable, 1, 0);
    CHECK_OMX(DBG_MODULE_AO, eError, "ADEC OMX_SendCommand PortEnable");
    eError = OMX_SendCommand(hDecComp, OMX_CommandPortEnable, 0, 0);
    CHECK_OMX(DBG_MODULE_AO, eError, "ADEC OMX_SendCommand PortEnable");
    eError = _MI_ADEC_ALLOCATE_BUFFERS(pCtxt, dest_chn);
    CHECK_OMX(DBG_MODULE_AENC, eError, "ADEC ALLOCATE BUFFER FAIL");
    MI_OS_EventWait(pCtxt->hPortOpEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_AENC, bTimeout, "");
    return OMX_ErrorNone;
}

static inline OMX_ERRORTYPE _MI_OMXIL_SYS_DisConnect_AIAENC(ILClientCtxt *pCtxt, OMX_U32 src_chn, OMX_U32 dest_chn)
{
    FilterComp_t *pFilter = &pCtxt->ObjFilter[dest_chn];
    OMX_ERRORTYPE eError;
    BOOL bTimeout = FALSE;

    LOG_DEBUG(DBG_MODULE_BIND, "in %s,line[%d].\n", __func__, __LINE__);
    if (!_IsTunnel(&pCtxt->ObjSplit.ASPLportcond[src_chn], &pFilter->FILTERport))
        return OMX_ErrorNone;

    _ExpectPort(pCtxt, 0x2);
    eError = OMX_SendCommand(pFilter->hFilterComp, OMX_CommandFlush, 1, 0);
    CHECK_OMX(DBG_MODULE_AENC, eError, "AENC OMX_SendCommand PortFlush");
    MI_OS_EventWait(pCtxt->hPortOpEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_AENC, bTimeout, "");

    _ExpectPort(pCtxt, _SELCET_PORT(src_chn, OMX_FALSE) | 0x30);
    eError = OMX_SendCommand(pCtxt->ObjSplit.hSplitComp, OMX_CommandPortDisable, src_chn + 1, 0);
    CHECK_OMX(DBG_MODULE_AI, eError, "AI OMX_SendCommand PortDisable");
    eError = OMX_SendCommand(pFilter->hFilterComp, OMX_CommandPortDisable, 0, 0);
    CHECK_OMX(DBG_MODULE_AI, eError, "AENC OMX_SendCommand PortDisable");
    eError = OMX_SendCommand(pFilter->hFilterComp, OMX_CommandPortDisable, 1, 0);
    CHECK_OMX(DBG_MODULE_AI, eError, "AENC OMX_SendCommand PortDisable");
    _MI_AENC_FREE_BUFFERS(pCtxt, dest_chn);
    MI_OS_EventWait(pCtxt->hPortOpEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_AENC, bTimeout, "");

    eError = OMX_Wraper_SetupTunnel(pCtxt->ObjSplit.hSplitComp, src_chn + 1, NULL, 0);
    CHECK_OMX(DBG_MODULE_AI, eError, "port un-tunnel");
    eError = OMX_Wraper_SetupTunnel(pFilter->hFilterComp, 1, NULL, 0);
    CHECK_OMX(DBG_MODULE_AENC, eError, "port un-tunnel");
    return OMX_ErrorNone;
}

static inline OMX_ERRORTYPE _MI_OMXIL_SYS_DisConnect_ADECAO(ILClientCtxt *pCtxt)
{
    OMX_ERRORTYPE eError;
    BOOL bTimeout = FALSE;

    if (!_IsTunnel(&pCtxt->ObjDec.Decport, &pCtxt->ObjSink.SINKportcond))
        return OMX_ErrorNone;

    pCtxt->ObjDec.StopFlag = TRUE;
    _ExpectPort(pCtxt, 0x8);
    eError = OMX_SendCommand(pCtxt->ObjDec.hDecComp, OMX_CommandFlush, 0, 0);
    CHECK_OMX(DBG_MODULE_ADEC, eError, "ADEC OMX_SendCommand PortFlush");
    MI_OS_EventWait(pCtxt->hPortOpEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_ADEC, bTimeout, "");

    _ExpectPort(pCtxt, 0x111);
    eError = OMX_SendCommand(pCtxt->ObjDec.hDecComp, OMX_CommandPortDisable, 1, 0);
    CHECK_OMX(DBG_MODULE_ADEC, eError, "ADEC OMX_SendCommand PortDisable");
    eError = OMX_SendCommand(pCtxt->ObjSink.hSinkComp, OMX_CommandPortDisable, 0, 0);
    CHECK_OMX(DBG_MODULE_ADEC, eError, "AO OMX_SendCommand PortDisable");
    eError = OMX_SendCommand(pCtxt->ObjDec.hDecComp, OMX_CommandPortDisable, 0, 0);
    CHECK_OMX(DBG_MODULE_ADEC, eError, "ADEC OMX_SendCommand PortDisable");
    _MI_ADEC_FREE_BUFFERS(pCtxt);
    MI_OS_EventWait(pCtxt->hPortOpEvent, WAIT_FOREVER, &bTimeout);
    CHECK_TIMEOUT(DBG_MODULE_ADEC, bTimeout, "");

    eError = OMX_Wraper_SetupTunnel(pCtxt->ObjDec.hDecComp, 1, NULL, 0);
    CHECK_OMX(DBG_MODULE_ADEC, eError, "port un-tunnel");
    eError = OMX_Wraper_SetupTunnel(pCtxt->ObjSink.hSinkComp, 0, NULL, 0);
    CHECK_OMX(DBG_MODULE_AO, eError, "port un-tunnel");
    return OMX_ErrorNone;
}

OMX_ERRORTYPE MI_OMXIL_SYS_Connect(ILClientCtxt *pCtxt, OMX_U32 src_chn, OMX_U32 dest_chn, AudioBindType_e eBindType, OMX_U32 encodercount)
{
    if (pCtxt == NULL)
        return OMX_ErrorBadParameter;
    if (eBindType == AUDIO_BIND_TYPE_AI_AENC)
        return _MI_OMXIL_SYS_Connect_AIAENC(pCtxt, src_chn, dest_chn);
    if (eBindType == AUDIO_BIND_TYPE_ADEC_AO)
        return _MI_OMXIL_SYS_Connect_ADECAO(pCtxt, src_chn, dest_chn);
    return OMX_ErrorBadParameter;
}

OMX_ERRORTYPE MI_OMXIL_SYS_UnConnect(ILClientCtxt *pCtxt, OMX_U32 src_chn, OMX_U32 dest_chn, AudioBindType_e eBindType)
{
    if (pCtxt == NULL)
        return OMX_ErrorBadParameter;
    if (eBindType == AUDIO_BIND_TYPE_AI_AENC)
        return _MI_OMXIL_SYS_DisConnect_AIAENC(pCtxt, src_chn, dest_chn);
    if (eBindType == AUDIO_BIND_TYPE_ADEC_AO)
        return _MI_OMXIL_SYS_DisConnect_ADECAO(pCtxt);
    return OMX_ErrorBadParameter;
}

OMX_ERRORTYPE MI_OMXIL_AECHO_Init(ILClientCtxt *pCtxt)
{
    AioDevAttr_t *pAttr = &pCtxt->ObjSource.AudioAttr;
    OMX_ERRORTYPE eError;
    OMX_STATETYPE nCompState = OMX_StateInvalid;
    OMX_U32 nChannels = (pAttr->soundMode == AUDIO_SOUND_MODE_STEREO) ? 2 : 1;

    LOG_DEBUG(DBG_MODULE_AI, "MI_OMXIL_AECHO_Init,line:%d\n", __LINE__);
    eError = OMX_Wraper_GetHandle(&pCtxt->ObjEcho.hEchoComp, "OMX.mstar.audio.vqe", pCtxt, &pCtxt->sCallbacks);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "AEC Error :0x%x,line:%d\n", eError, __LINE__);
        return eError;
    }
    if (pCtxt->ObjEcho.hEchoComp != NULL)
        OMX_GetState(pCtxt->ObjEcho.hEchoComp, &nCompState);
    LOG_DEBUG(DBG_MODULE_AI, "hEchoCompState:%d,line:%d\n", nCompState, __LINE__);
    if (nCompState != OMX_StateLoaded)
        LOG_ERROR(DBG_MODULE_AI, "AudioEcho cancellation Comp Component not in loaded state at init.line:%d\n", __LINE__);
    eError = MI_OMX_SetupAudioEchoCanComp(pCtxt->ObjEcho.hEchoComp, nChannels, pAttr->SampleRate, pAttr->bitWidth, pAttr->sndmode);
    if (eError != OMX_ErrorNone)
        LOG_ERROR(DBG_MODULE_AI, "MI_OMX_SetupAudioEchoCanComp error:0x%x,line:%d\n", eError, __LINE__);
    return eError;
}

OMX_ERRORTYPE MI_OMXIL_Splitter_Init(ILClientCtxt *pCtxt)
{
    AioDevAttr_t *pAttr = &pCtxt->ObjSource.AudioAttr;
    OMX_ERRORTYPE eError;
    OMX_STATETYPE nCompState = OMX_StateInvalid;
    OMX_PARAM_PORTDEFINITIONTYPE vparamPort;
    BOOL bTimeout = FALSE;
    OMX_U32 uPortNum;
    OMX_U32 nChannels = (pAttr->soundMode == AUDIO_SOUND_MODE_STEREO) ? 2 : 1;

    eError = OMX_Wraper_GetHandle(&pCtxt->ObjSplit.hSplitComp, "OMX.mstar.audio.splitter", pCtxt, &pCtxt->sCallbacks);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "[%s] Get handle failed,err:%d,line:%d\n", __func__, eError, __LINE__);
        return eError;
    }
    if (pCtxt->ObjSplit.hSplitComp != NULL)
        OMX_GetState(pCtxt->ObjSplit.hSplitComp, &nCompState);
    if (nCompState != OMX_StateLoaded)
        LOG_ERROR(DBG_MODULE_AI, "AudioSplitterComp Component not in loaded state at init.%d\n", __LINE__);

    for (uPortNum = 0; uPortNum < 4; uPortNum++)
    {
        MI_OS_EventReset(pCtxt->hPortOpEvent);
        eError = MI_OMXIL_ASPL_Disable_chn(pCtxt, uPortNum);
        if (eError != OMX_ErrorNone)
        {
            LOG_ERROR(DBG_MODULE_AI, "err:%d,line:%d\n", eError, __LINE__);
            return eError;
        }
        MI_OS_EventWait(pCtxt->hPortOpEvent, WAIT_FOREVER, &bTimeout);
        if (bTimeout == TRUE)
        {
            LOG_ERROR(DBG_MODULE_AI, "in %s,AI[%lu] disable chn timeout,line[%d]\n", __func__, uPortNum, __LINE__);
            return OMX_ErrorTimeout;
        }
    }
    for (uPortNum = 1; uPortNum <= 4; uPortNum++)
    {
        _GetPortDef(pCtxt->ObjSplit.hSplitComp, uPortNum, &vparamPort);
        LOG_INFO(DBG_MODULE_AI, "PORT[%ld] on/off[%u],line:%d.\n", uPortNum, vparamPort.bEnabled, __LINE__);
    }
    eError = MI_OMX_SetupAudioSplitterComp(pCtxt->ObjSplit.hSplitComp, pAttr->bufferLen, nChannels, pAttr->SampleRate, pAttr->bitWidth);
    if (eError != OMX_ErrorNone)
        LOG_ERROR(DBG_MODULE_AI, "MI_OMX_SetupAudioSplitterComp error:0x%x,line:%d\n", eError, __LINE__);
    return eError;
}

OMX_ERRORTYPE MI_OMX_SetupAudioSinkComp(OMX_HANDLETYPE hAComp, ChannelMode_e mode, OMX_U32 bufferLen, OMX_U32 BitsPerSample, OMX_U32 Channels, OMX_U32 SamplingRate)
{
    OMX_ERRORTYPE eError;
    OMX_AUDIO_PARAM_PCMMODETYPE sPCMModeParam;
    OMX_PARAM_PORTDEFINITIONTYPE vparamPort;

    if (mode == USER_MODE)
    {
        _GetPortDef(hAComp, 0, &vparamPort);
        vparamPort.nBufferCountActual = AUDIO_BUFFER_COUNT;
        vparamPort.nBufferSize = bufferLen;
        vparamPort.bEnabled = OMX_TRUE;
        eError = OMX_SetParameter(hAComp, OMX_IndexParamPortDefinition, &vparamPort);
        CHECK_SET(DBG_MODULE_AO, eError);
    }
    _GetPcm(hAComp, 0, &sPCMModeParam);
    sPCMModeParam.nPortIndex = 0;
    sPCMModeParam.nChannels = Channels;
    sPCMModeParam.nBitPerSample = BitsPerSample;
    sPCMModeParam.nSamplingRate = SamplingRate;
    eError = OMX_SetParameter(hAComp, OMX_IndexParamAudioPcm, &sPCMModeParam);
    CHECK_SET(DBG_MODULE_AO, eError);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE MI_OMX_SetupAudioCaptureComp(OMX_HANDLETYPE hAComp, OMX_U32 BitsPerSample, OMX_U32 Channels, OMX_U32 SamplingRate, OMX_BOOL AbsTimeMode)
{
    OMX_ERRORTYPE eError;
    OMX_PARAM_PORTDEFINITIONTYPE vparamPort;
    OMX_AUDIO_PARAM_PCMMODETYPE cfg;
    OMX_AUDIO_CONFIG_ABSTIMEMODETYPE stAbsTimeMode;

    _GetPortDef(hAComp, 0, &vparamPort);
    vparamPort.bEnabled = OMX_TRUE;
    vparamPort.nBufferCountActual = AUDIO_BUFFER_COUNT;
    vparamPort.nBufferSize = 160;
    eError = OMX_SetParameter(hAComp, OMX_IndexParamPortDefinition, &vparamPort);
    CHECK_SET(DBG_MODULE_AI, eError);

    _setHeader(&stAbsTimeMode, sizeof(stAbsTimeMode));
    stAbsTimeMode.nPortIndex = 0;
    stAbsTimeMode.bAbsTimeMode = AbsTimeMode;
    eError = OMX_SetParameter(hAComp, OMX_IndexParamAudioAbsTimeMode, &stAbsTimeMode);
    CHECK_SET(DBG_MODULE_AI, eError);

    _GetPcm(hAComp, 0, &cfg);
    cfg.nChannels = 2;
    cfg.nBitPerSample = BitsPerSample;
    cfg.nSamplingRate = SamplingRate;
    cfg.ePCMMode = OMX_AUDIO_PCMModeLinear;
    eError = OMX_SetParameter(hAComp, OMX_IndexParamAudioPcm, &cfg);
    CHECK_SET(DBG_MODULE_AI, eError);
    return OMX_ErrorNone;
}

static inline void _SendParam(int cmd, OMX_U32 Chn, U32 value)
{
    U32 procParam[2];

    procParam[0] = Chn;
    procParam[1] = value;
    MI_Procfs_SendCmd(cmd, (S8 *)procParam, sizeof(procParam));
}

static inline void _SendEncParams(OMX_U32 Aechn, OMX_PARAM_PORTDEFINITIONTYPE *pPort, OMX_U32 nBitWidth, OMX_U32 nChannels, OMX_U32 nSampleRate)
{
    _SendParam(CMD_AENC_SET_BufferCount, Aechn, pPort->nBufferCountActual);
    _SendParam(CMD_AENC_SET_BufferLen, Aechn, pPort->nBufferSize);
    _SendParam(CMD_AENC_SET_oBitWidth, Aechn, nBitWidth);
    _SendParam(CMD_AENC_SET_oSoundMode, Aechn, nChannels);
    _SendParam(CMD_AENC_SET_oSampleRate, Aechn, nSampleRate);
}

static inline OMX_ERRORTYPE _SetEncInput(OMX_HANDLETYPE hAENComp, OMX_U32 nChannels, OMX_U32 nBitWidth, OMX_U32 nSampleRate, OMX_AUDIO_PARAM_PCMMODETYPE *pPcm)
{
    _GetPcm(hAENComp, 0, pPcm);
    pPcm->nChannels = nChannels;
    pPcm->nBitPerSample = nBitWidth;
    pPcm->nSamplingRate = nSampleRate;
    return OMX_SetParameter(hAENComp, OMX_IndexParamAudioPcm, pPcm);
}

OMX_ERRORTYPE MI_OMX_SetupAudioEncComp(OMX_HANDLETYPE hAENComp, AencChnAttr_t *attr, OMX_U32 Aechn, OMX_U32 nBufferlen)
{
    /* rate, bit width and sound mode have the same place for every codec */
    AencAttr_t *pCommon = &attr->aencdevattr.CodecType.g711cfg;
    OMX_U32 nChannels = 0;
    OMX_U32 bitWidth = 0;
    OMX_U32 nSampleRate = 0;
    OMX_ERRORTYPE eError;
    OMX_AUDIO_PARAM_ONEFRAMEMODETYPE oneframemode;
    OMX_AUDIO_PARAM_PORTFORMATTYPE vpxAudioPortFormat;
    OMX_PARAM_PORTDEFINITIONTYPE vparamPort;
    OMX_AUDIO_PARAM_PCMMODETYPE cfg;
    OMX_AUDIO_PARAM_G726TYPE stG726Cfg;
    OMX_AUDIO_PARAM_ADPCMTYPE stAdpcmCfg;
    OMX_AUDIO_PARAM_AMRTYPE stAMRCfg;
    OMX_AUDIO_PARAM_OPUSTYPE stOPUSCfg;
    OMX_AUDIO_PARAM_AACPROFILETYPE sAudioAac;

    _setHeader(&oneframemode, sizeof(oneframemode));
    oneframemode.nPortIndex = 1;
    oneframemode.bOneFrameMode = attr->aencdevattr.oneframemode;
    if (oneframemode.bOneFrameMode == OMX_TRUE)
    {
        eError = OMX_SetParameter(hAENComp, OMX_IndexParamAudioOneFrmaeMode, &oneframemode);
        CHECK_SET(DBG_MODULE_AENC, eError);
    }

    _setHeader(&vpxAudioPortFormat, sizeof(vpxAudioPortFormat));
    vpxAudioPortFormat.nPortIndex = 0;
    OMX_GetParameter(hAENComp, OMX_IndexParamAudioPortFormat, &vpxAudioPortFormat);
    vpxAudioPortFormat.eEncoding = OMX_AUDIO_CodingPCM;
    eError = OMX_SetParameter(hAENComp, OMX_IndexParamAudioPortFormat, &vpxAudioPortFormat);
    CHECK_SET(DBG_MODULE_AENC, eError);
    _GetPcm(hAENComp, 0, &cfg);
    cfg.ePCMMode = OMX_AUDIO_PCMModeLinear;
    eError = OMX_SetParameter(hAENComp, OMX_IndexParamAudioPcm, &cfg);
    CHECK_SET(DBG_MODULE_AENC, eError);

    switch (attr->aencdevattr.type)
    {
    case MT_G711A:
    case MT_G711U:
    case MT_AMR:
    case MT_AAC:
    case MT_G726:
    case MT_ADPCM:
    case MT_OPUS:
        nChannels = (pCommon->soundMode == AUDIO_SOUND_MODE_STEREO) ? 2 : 1;
        bitWidth = pCommon->bitWidth;
        nSampleRate = pCommon->SampleRate;
        break;
    default:
        break;
    }

    switch (attr->aencdevattr.type)
    {
    case MT_G711A:
    case MT_G711U:
        eError = _SetEncInput(hAENComp, nChannels, bitWidth, nSampleRate, &cfg);
        CHECK_SET(DBG_MODULE_AENC, eError);
        _GetPcm(hAENComp, 1, &cfg);
        cfg.ePCMMode = (attr->aencdevattr.type == MT_G711A) ? OMX_AUDIO_PCMModeALaw : OMX_AUDIO_PCMModeMULaw;
        cfg.nChannels = nChannels;
        cfg.nBitPerSample = 8;
        cfg.nSamplingRate = nSampleRate;
        eError = OMX_SetParameter(hAENComp, OMX_IndexParamAudioPcm, &cfg);
        CHECK_SET(DBG_MODULE_AENC, eError);
        break;

    case MT_AMR:
        eError = _SetEncInput(hAENComp, nChannels, bitWidth, nSampleRate, &cfg);
        CHECK_SET(DBG_MODULE_AENC, eError);
        _setHeader(&stAMRCfg, sizeof(stAMRCfg));
        stAMRCfg.nPortIndex = 1;
        OMX_GetParameter(hAENComp, OMX_IndexParamAudioAmr, &stAMRCfg);
        LOG_DEBUG(DBG_MODULE_AENC, "AMR default setting ,nChannels=<%lu> AMRMode=<%u>,line:%d\n", stAMRCfg.nChannels, stAMRCfg.eAMRBandMode, __LINE__);
        stAMRCfg.eAMRBandMode = attr->aencdevattr.CodecType.amrcfg.mode;
        eError = OMX_SetParameter(hAENComp, OMX_IndexParamAudioAmr, &stAMRCfg);
        CHECK_SET(DBG_MODULE_AENC, eError);
        break;

    case MT_AAC:
        eError = _SetEncInput(hAENComp, nChannels, 16, nSampleRate, &cfg);
        CHECK_SET(DBG_MODULE_AENC, eError);
        _setHeader(&sAudioAac, sizeof(sAudioAac));
        sAudioAac.nPortIndex = 1;
        OMX_GetParameter(hAENComp, OMX_IndexParamAudioAac, &sAudioAac);
        sAudioAac.nChannels = nChannels;
        sAudioAac.nSampleRate = nSampleRate;
        eError = OMX_SetParameter(hAENComp, OMX_IndexParamAudioAac, &sAudioAac);
        CHECK_SET(DBG_MODULE_AENC, eError);
        break;

    case MT_G726:
        eError = _SetEncInput(hAENComp, nChannels, 16, nSampleRate, &cfg);
        CHECK_SET(DBG_MODULE_AENC, eError);
        _setHeader(&stG726Cfg, sizeof(stG726Cfg));
        stG726Cfg.nPortIndex = 1;
        OMX_GetParameter(hAENComp, OMX_IndexParamAudioG726, &stG726Cfg);
        LOG_DEBUG(DBG_MODULE_AENC, "G726 default setting ,nChannels=<%lu> eG726Mode=<%u>,line:%d\n", stG726Cfg.nChannels, stG726Cfg.eG726Mode, __LINE__);
        stG726Cfg.nChannels = 1;
        stG726Cfg.eG726Mode = attr->aencdevattr.CodecType.g726cfg.mode;
        eError = OMX_SetParameter(hAENComp, OMX_IndexParamAudioG726, &stG726Cfg);
        CHECK_SET(DBG_MODULE_AENC, eError);
        break;

    case MT_ADPCM:
        eError = _SetEncInput(hAENComp, nChannels, 16, nSampleRate, &cfg);
        CHECK_SET(DBG_MODULE_AENC, eError);
        _setHeader(&stAdpcmCfg, sizeof(stAdpcmCfg));
        stAdpcmCfg.nPortIndex = 1;
        OMX_GetParameter(hAENComp, OMX_IndexParamAudioAdpcm, &stAdpcmCfg);
        LOG_DEBUG(DBG_MODULE_AENC, "ADPCM default setting ,nBitsPerSample=<%ld> nBlockAlign=<%ld> nChannels=<%ld> nSampleRate=<%ld>,line:%d\n", stAdpcmCfg.nBitsPerSample, stAdpcmCfg.nBlockAlign, stAdpcmCfg.nChannels, stAdpcmCfg.nSampleRate, __LINE__);
        stAdpcmCfg.nChannels = nChannels;
        stAdpcmCfg.nBitsPerSample = 4;
        stAdpcmCfg.nSampleRate = nSampleRate;
        stAdpcmCfg.nBlockAlign = 1024;
        eError = OMX_SetParameter(hAENComp, OMX_IndexParamAudioAdpcm, &stAdpcmCfg);
        CHECK_SET(DBG_MODULE_AENC, eError);
        break;

    case MT_OPUS:
        eError = _SetEncInput(hAENComp, nChannels, bitWidth, nSampleRate, &cfg);
        CHECK_SET(DBG_MODULE_AENC, eError);
        _setHeader(&stOPUSCfg, sizeof(stOPUSCfg));
        stOPUSCfg.nPortIndex = 1;
        OMX_GetParameter(hAENComp, OMX_IndexParamAudioOpus, &stOPUSCfg);
        stOPUSCfg.nChannels = nChannels;
        stOPUSCfg.nSampleRate = nSampleRate;
        stOPUSCfg.nBitRate = attr->aencdevattr.CodecType.opuscfg.nBitRate;
        stOPUSCfg.eFrameDuration = attr->aencdevattr.CodecType.opuscfg.eFrameDuration;
        stOPUSCfg.eVbrType = attr->aencdevattr.CodecType.opuscfg.eVbrType;
        stOPUSCfg.nComplexity = _MI_OS_GetProp_U32("mi.aenc.opus.complexity", 0);
        if (stOPUSCfg.nComplexity > 10)
        {
            LOG_WARNING(DBG_MODULE_AENC, "Complecity just support 0~10,line:%d\n", __LINE__);
            stOPUSCfg.nComplexity = 0;
        }
        stOPUSCfg.nPacketLoss = _MI_OS_GetProp_U32("mi.aenc.opus.packetloss", 0);
        if (stOPUSCfg.nPacketLoss > 100)
        {
            LOG_WARNING(DBG_MODULE_AENC, "Packerloss just support 0~100,line:%d\n", __LINE__);
            stOPUSCfg.nPacketLoss = 0;
        }
        eError = OMX_SetParameter(hAENComp, OMX_IndexParamAudioOpus, &stOPUSCfg);
        CHECK_SET(DBG_MODULE_AENC, eError);
        break;

    default:
        break;
    }

    if (nChannels != 0)
    {
        _GetPortDef(hAENComp, 1, &vparamPort);
        vparamPort.nBufferCountActual = AUDIO_BUFFER_COUNT;
        if (attr->aencdevattr.type != MT_AAC && nBufferlen < vparamPort.nBufferSize)
        {
            LOG_ERROR(DBG_MODULE_AENC, "bufferlen is samller than default value%cline:%d\n", (attr->aencdevattr.type == MT_G726 || attr->aencdevattr.type == MT_ADPCM) ? ',' : '.', __LINE__);
            return OMX_ErrorBadParameter;
        }
        vparamPort.nBufferSize = nBufferlen;
        eError = OMX_SetParameter(hAENComp, OMX_IndexParamPortDefinition, &vparamPort);
        CHECK_SET(DBG_MODULE_AENC, eError);
        if (attr->aencdevattr.type == MT_G726)
            _SendEncParams(Aechn, &vparamPort, cfg.nBitPerSample, stG726Cfg.nChannels, cfg.nSamplingRate);
        else if (attr->aencdevattr.type == MT_ADPCM)
            _SendEncParams(Aechn, &vparamPort, stAdpcmCfg.nBitsPerSample, stAdpcmCfg.nChannels, stAdpcmCfg.nSampleRate);
        else
            _SendEncParams(Aechn, &vparamPort, cfg.nBitPerSample, cfg.nChannels, cfg.nSamplingRate);
    }
    if (attr->aencdevattr.type == MT_G711A || attr->aencdevattr.type == MT_G711U)
    {
        LOG_DEBUG(DBG_MODULE_AENC, "Allocate buffers for port %lu, nBufferSize:%lu,line:%d\n", vparamPort.nPortIndex, vparamPort.nBufferSize, __LINE__);
        LOG_DEBUG(DBG_MODULE_AENC, "hAENComp:0x%p nBufferCountActual:%lu,line:%d\n", hAENComp, vparamPort.nBufferCountActual, __LINE__);
    }

    _GetPortDef(hAENComp, 0, &vparamPort);
    vparamPort.nBufferCountActual = AUDIO_BUFFER_COUNT;
    vparamPort.nBufferSize = 960;
    vparamPort.format.audio.eEncoding = OMX_AUDIO_CodingPCM;
    eError = OMX_SetParameter(hAENComp, OMX_IndexParamPortDefinition, &vparamPort);
    CHECK_SET(DBG_MODULE_AENC, eError);
    LOG_DEBUG(DBG_MODULE_AENC, "MI_OMX_SetupAudioEncComp Channels:%lu bitWidth:%lu MediaType:%u,line:%d\n", nChannels, bitWidth, attr->aencdevattr.type, __LINE__);
    return OMX_ErrorNone;
}

static inline void _SendDecParams(OMX_U32 Adchn, OMX_PARAM_PORTDEFINITIONTYPE *pPort, OMX_U32 nBitWidth, OMX_U32 nChannels, OMX_U32 nSampleRate)
{
    _SendParam(CMD_ADEC_SET_BufferCount, Adchn, pPort->nBufferCountActual);
    _SendParam(CMD_ADEC_SET_BufferLen, Adchn, pPort->nBufferSize);
    _SendParam(CMD_ADEC_SET_iBitWidth, Adchn, nBitWidth);
    _SendParam(CMD_ADEC_SET_iSoundMode, Adchn, nChannels);
    _SendParam(CMD_ADEC_SET_iSampleRate, Adchn, nSampleRate);
}

static inline OMX_ERRORTYPE _SetDecOutput(OMX_HANDLETYPE hADECComp, OMX_U32 nChannels, AencAttr_t *pAttr, OMX_AUDIO_PARAM_PCMMODETYPE *pPcm)
{
    _GetPcm(hADECComp, 1, pPcm);
    pPcm->nChannels = nChannels;
    pPcm->nBitPerSample = pAttr->bitWidth;
    pPcm->nSamplingRate = pAttr->SampleRate;
    return OMX_SetParameter(hADECComp, OMX_IndexParamAudioPcm, pPcm);
}

/* leave the function with OMX_ErrorBadParameter */
#define CHECK_DEC(err, fmt, args...) \
    do \
    { \
        if (err) \
        { \
            LOG_ERROR(DBG_MODULE_ADEC, fmt, ##args, __LINE__); \
            return OMX_ErrorBadParameter; \
        } \
    } while (0)

OMX_ERRORTYPE MI_OMX_SetupAudioDecComp(OMX_HANDLETYPE hADECComp, AdecChnAttr_t *pstAttr, OMX_U32 nBufferlen, OMX_U32 Chn)
{
    /* rate, bit width and sound mode have the same place for every codec */
    AencAttr_t *pCommon = &pstAttr->adecdevattr.CodecType.g711cfg;
    OMX_U32 nChannels = (pCommon->soundMode == AUDIO_SOUND_MODE_STEREO) ? 2 : 1;
    OMX_ERRORTYPE eError;
    OMX_PARAM_PORTDEFINITIONTYPE vPort;
    OMX_AUDIO_PARAM_PCMMODETYPE cfg;
    OMX_AUDIO_PARAM_AMRTYPE stAMRCfg;
    OMX_AUDIO_PARAM_G726TYPE stG726Cfg;
    OMX_AUDIO_PARAM_ADPCMTYPE stAdpcmCfg;
    OMX_AUDIO_PARAM_OPUSTYPE stOPUSCfg;

    _GetPortDef(hADECComp, 0, &vPort);
    vPort.nBufferCountActual = AUDIO_BUFFER_COUNT;
    eError = OMX_SetParameter(hADECComp, OMX_IndexParamPortDefinition, &vPort);
    CHECK_SET(DBG_MODULE_ADEC, eError);

    switch (pstAttr->adecdevattr.type)
    {
    case MT_G711A:
    case MT_G711U:
        _GetPortDef(hADECComp, 0, &vPort);
        CHECK_DEC(nBufferlen < vPort.nBufferSize, "bufferlen is samller than default value.line:%d\n");
        vPort.nBufferSize = nBufferlen;
        LOG_DEBUG(DBG_MODULE_ADEC, "nBufferSize:%lu,line:%d\n", vPort.nBufferSize, __LINE__);
        vPort.eDir = OMX_DirInput;
        eError = OMX_SetParameter(hADECComp, OMX_IndexParamPortDefinition, &vPort);
        CHECK_SET(DBG_MODULE_ADEC, eError);

        eError = _GetPcm(hADECComp, 0, &cfg);
        CHECK_DEC(eError, "Err in GetParameter OMX_AUDIO_PARAM_PCMMODETYPE in Decoder. Exiting...[%d]\n");
        cfg.nChannels = nChannels;
        cfg.nSamplingRate = pCommon->SampleRate;
        cfg.ePCMMode = (pstAttr->adecdevattr.type == MT_G711A) ? OMX_AUDIO_PCMModeALaw : OMX_AUDIO_PCMModeMULaw;
        cfg.nBitPerSample = 8;
        eError = OMX_SetParameter(hADECComp, OMX_IndexParamAudioPcm, &cfg);
        CHECK_DEC(eError, "Err in G711 input port,SetParameter OMX_AUDIO_PARAM_PCMMODETYPE in Decoder,error[0x%x] Exiting...[%d]\n", eError);

        eError = _GetPcm(hADECComp, 1, &cfg);
        CHECK_DEC(eError, "Err in G711,GetParameter OMX_AUDIO_PARAM_PCMMODETYPE in Decoder. Exiting...[%d]\n");
        cfg.nChannels = nChannels;
        cfg.nSamplingRate = pCommon->SampleRate;
        cfg.nBitPerSample = 16;
        LOG_DEBUG(DBG_MODULE_ADEC, "!!!ADEC!!!nSamplingRate:%lu,nChannels:%lu,nBitWidth:%lu,line:%d\n", cfg.nSamplingRate, cfg.nChannels, cfg.nBitPerSample, __LINE__);
        eError = OMX_SetParameter(hADECComp, OMX_IndexParamAudioPcm, &cfg);
        CHECK_DEC(eError, "Err in G711 output port,SetParameter OMX_AUDIO_PARAM_PCMMODETYPE in Decoder. Exiting...[%d]\n");
        _SendDecParams(Chn, &vPort, cfg.nBitPerSample, cfg.nChannels, cfg.nSamplingRate);
        break;

    case MT_AMR:
        _setHeader(&stAMRCfg, sizeof(stAMRCfg));
        stAMRCfg.nPortIndex = 0;
        OMX_GetParameter(hADECComp, OMX_IndexParamAudioAmr, &stAMRCfg);
        stAMRCfg.eAMRBandMode = pstAttr->adecdevattr.CodecType.amrcfg.mode;
        eError = OMX_SetParameter(hADECComp, OMX_IndexParamAudioAmr, &stAMRCfg);
        CHECK_SET(DBG_MODULE_ADEC, eError);
        eError = _SetDecOutput(hADECComp, nChannels, pCommon, &cfg);
        CHECK_DEC(eError, "AMR decoder,Set output port parameter err:%x,line:%d\n", eError);

        _GetPortDef(hADECComp, 0, &vPort);
        CHECK_DEC(nBufferlen < vPort.nBufferSize, "bufferlen is samller than default value.line:%d\n");
        vPort.nBufferSize = nBufferlen;
        vPort.eDir = OMX_DirInput;
        eError = OMX_SetParameter(hADECComp, OMX_IndexParamPortDefinition, &vPort);
        CHECK_SET(DBG_MODULE_ADEC, eError);
        _SendDecParams(Chn, &vPort, cfg.nBitPerSample, cfg.nChannels, cfg.nSamplingRate);
        break;

    case MT_G726:
        eError = _SetDecOutput(hADECComp, nChannels, pCommon, &cfg);
        CHECK_DEC(eError, "G726 decode,Set output port parameter err:0x%x,line:%d\n", eError);
        _GetPortDef(hADECComp, 0, &vPort);
        CHECK_DEC(nBufferlen < vPort.nBufferSize, "bufferlen is samller than default value.line:%d\n");
        vPort.nBufferSize = nBufferlen;
        vPort.eDir = OMX_DirInput;
        eError = OMX_SetParameter(hADECComp, OMX_IndexParamPortDefinition, &vPort);
        CHECK_SET(DBG_MODULE_ADEC, eError);

        _setHeader(&stG726Cfg, sizeof(stG726Cfg));
        stG726Cfg.nPortIndex = 0;
        eError = OMX_GetParameter(hADECComp, OMX_IndexParamAudioG726, &stG726Cfg);
        CHECK_DEC(eError, "Err in GetParameter OMX_AUDIO_PARAM_G726TYPE in Decoder,error code:%x\n. Exiting...[%d]\n", eError);
        stG726Cfg.eG726Mode = pstAttr->adecdevattr.CodecType.g726cfg.mode;
        stG726Cfg.nChannels = nChannels;
        eError = OMX_SetParameter(hADECComp, OMX_IndexParamAudioG726, &stG726Cfg);
        CHECK_DEC(eError, "Err in SetParameter OMX_AUDIO_PARAM_G726TYPE in Decoder,error code:%x\n. Exiting...[%d]\n", eError);
        _SendDecParams(Chn, &vPort, cfg.nBitPerSample, stG726Cfg.nChannels, cfg.nSamplingRate);
        break;

    case MT_ADPCM:
        _setHeader(&stAdpcmCfg, sizeof(stAdpcmCfg));
        stAdpcmCfg.nPortIndex = 0;
        eError = OMX_GetParameter(hADECComp, OMX_IndexParamAudioAdpcm, &stAdpcmCfg);
        CHECK_DEC(eError, "Err in GetParameter OMX_IndexParamAudioAdpcm in Decoder. Exiting...[%d]\n");
        stAdpcmCfg.nChannels = nChannels;
        stAdpcmCfg.nBitsPerSample = 4;
        stAdpcmCfg.nSampleRate = pCommon->SampleRate;
        stAdpcmCfg.nBlockAlign = 1024;
        eError = OMX_SetParameter(hADECComp, OMX_IndexParamAudioAdpcm, &stAdpcmCfg);
        CHECK_DEC(eError, "Err in OMX_SetParameter OMX_IndexParamAudioAdpcm in Decoder. Exiting...[%d]\n");
        _setHeader(&stAdpcmCfg, sizeof(stAdpcmCfg));
        stAdpcmCfg.nPortIndex = 0;
        OMX_GetParameter(hADECComp, OMX_IndexParamAudioAdpcm, &stAdpcmCfg);
        eError = _SetDecOutput(hADECComp, nChannels, pCommon, &cfg);
        CHECK_SET(DBG_MODULE_ADEC, eError);

        _GetPortDef(hADECComp, 0, &vPort);
        CHECK_DEC(nBufferlen < vPort.nBufferSize, "bufferlen is samller than default value.line:%d\n");
        vPort.nBufferSize = nBufferlen;
        LOG_DEBUG(DBG_MODULE_ADEC, "nBufferSize:%lu,line:%d\n", vPort.nBufferSize, __LINE__);
        vPort.eDir = OMX_DirInput;
        eError = OMX_SetParameter(hADECComp, OMX_IndexParamPortDefinition, &vPort);
        CHECK_SET(DBG_MODULE_ADEC, eError);
        _SendDecParams(Chn, &vPort, stAdpcmCfg.nBitsPerSample, stAdpcmCfg.nChannels, stAdpcmCfg.nSampleRate);
        break;

    case MT_OPUS:
        _setHeader(&stOPUSCfg, sizeof(stOPUSCfg));
        stOPUSCfg.nPortIndex = 0;
        eError = OMX_GetParameter(hADECComp, OMX_IndexParamAudioOpus, &stOPUSCfg);
        CHECK_DEC(eError, "Err in GetParameter OMX_IndexParamAudioOpus in Decoder. Exiting...[%d]\n");
        stOPUSCfg.nChannels = nChannels;
        eError = OMX_SetParameter(hADECComp, OMX_IndexParamAudioOpus, &stOPUSCfg);
        CHECK_DEC(eError, "Err in OMX_SetParameter OMX_IndexParamAudioOpus in Decoder. Exiting...[%d]\n");
        eError = _SetDecOutput(hADECComp, nChannels, pCommon, &cfg);
        CHECK_SET(DBG_MODULE_ADEC, eError);

        _GetPortDef(hADECComp, 0, &vPort);
        CHECK_DEC(nBufferlen < vPort.nBufferSize, "bufferlen is samller than default value.line:%d\n");
        vPort.nBufferSize = nBufferlen;
        LOG_DEBUG(DBG_MODULE_ADEC, "nBufferSize:%lu,line:%d\n", vPort.nBufferSize, __LINE__);
        vPort.eDir = OMX_DirInput;
        eError = OMX_SetParameter(hADECComp, OMX_IndexParamPortDefinition, &vPort);
        CHECK_SET(DBG_MODULE_ADEC, eError);
        _SendDecParams(Chn, &vPort, cfg.nBitPerSample, stOPUSCfg.nChannels, stOPUSCfg.nSampleRate);
        break;

    default:
        CHECK_DEC(TRUE, "Err eEncoding for SetParameter in Decoder. Exiting...[%d]\n");
    }
    LOG_DEBUG(DBG_MODULE_ADEC, "MI_OMX_SetupAudioDecComp out.line:%d\n", __LINE__);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE MI_OMX_SetupAudioEchoCanComp(OMX_HANDLETYPE hAEComp, OMX_U32 nChannels, OMX_U32 SampleRate, OMX_U32 bitWidth, ChannelType_e sndchn)
{
    OMX_ERRORTYPE eError;
    OMX_U32 nPortIndex;
    OMX_PARAM_PORTDEFINITIONTYPE vparamPort;
    OMX_AUDIO_PARAM_PCMMODETYPE cfg;

    for (nPortIndex = 0; nPortIndex < 2; nPortIndex++)
    {
        _GetPortDef(hAEComp, nPortIndex, &vparamPort);
        vparamPort.nBufferCountActual = AUDIO_BUFFER_COUNT;
        eError = OMX_SetParameter(hAEComp, OMX_IndexParamPortDefinition, &vparamPort);
        CHECK_SET(DBG_MODULE_AI, eError);
    }

    _GetPcm(hAEComp, 0, &cfg);
    cfg.nChannels = 2;
    cfg.nBitPerSample = bitWidth;
    cfg.nSamplingRate = SampleRate;
    cfg.ePCMMode = OMX_AUDIO_PCMModeLinear;
    printf("sndchn = %d\n", sndchn);
    if (sndchn == CHANNEL_RF)
    {
        cfg.eChannelMapping[0] = OMX_AUDIO_ChannelRF;
        cfg.eChannelMapping[1] = OMX_AUDIO_ChannelLF;
    }
    eError = OMX_SetParameter(hAEComp, OMX_IndexParamAudioPcm, &cfg);
    CHECK_SET(DBG_MODULE_AI, eError);

    _GetPcm(hAEComp, 1, &cfg);
    cfg.nChannels = nChannels;
    cfg.nBitPerSample = bitWidth;
    cfg.nSamplingRate = SampleRate;
    cfg.ePCMMode = OMX_AUDIO_PCMModeLinear;
    eError = OMX_SetParameter(hAEComp, OMX_IndexParamAudioPcm, &cfg);
    CHECK_SET(DBG_MODULE_AI, eError);
    return OMX_ErrorNone;
}

OMX_ERRORTYPE MI_OMX_SetupAudioSplitterComp(OMX_HANDLETYPE hASPLComp, OMX_U32 bufferLen, OMX_U32 nChannels, OMX_U32 SampleRate, OMX_U32 bitWidth)
{
    OMX_ERRORTYPE eError;
    OMX_U32 aichn;
    OMX_PARAM_PORTDEFINITIONTYPE vparamPort;
    OMX_AUDIO_PARAM_PCMMODETYPE cfg;

    _GetPortDef(hASPLComp, 0, &vparamPort);
    vparamPort.bEnabled = OMX_TRUE;
    vparamPort.nBufferCountActual = AUDIO_BUFFER_COUNT;
    eError = OMX_SetParameter(hASPLComp, OMX_IndexParamPortDefinition, &vparamPort);
    CHECK_SET(DBG_MODULE_AI, eError);

    _GetPcm(hASPLComp, 0, &cfg);
    cfg.nChannels = nChannels;
    cfg.nBitPerSample = bitWidth;
    cfg.nSamplingRate = SampleRate;
    cfg.ePCMMode = OMX_AUDIO_PCMModeLinear;
    eError = OMX_SetParameter(hASPLComp, OMX_IndexParamAudioPcm, &cfg);
    CHECK_SET(DBG_MODULE_AI, eError);

    for (aichn = 0; aichn < 4; aichn++)
    {
        _GetPortDef(hASPLComp, aichn + 1, &vparamPort);
        vparamPort.eDir = OMX_DirOutput;
        vparamPort.nBufferCountActual = AUDIO_BUFFER_COUNT;
        vparamPort.nBufferSize = bufferLen;
        eError = OMX_SetParameter(hASPLComp, OMX_IndexParamPortDefinition, &vparamPort);
        CHECK_SET(DBG_MODULE_AI, eError);
        _SendParam(CMD_AI_SET_BufferCount, aichn, vparamPort.nBufferCountActual);
    }
    return OMX_ErrorNone;
}
