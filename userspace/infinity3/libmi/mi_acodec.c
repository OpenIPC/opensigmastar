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

MI_RET MI_AENC_SendFrame(S32 AeChn, AudioFrame_t *pFrame);
MI_RET MI_ADEC_GetFrame(S32 AdChn, AudioFrame_t *pFrame, S32 sMilliSec);

static AudioCtxt_t *gs_pACodecCtxt;
static pthread_mutex_t aenc_chn_mutex[4];
static pthread_mutex_t adec_chn_mutex[1];

/* the context goes away and comes back with the audio devices */
static BOOL _IsReady(BOOL bDecoder)
{
    if (gs_pACodecCtxt != NULL)
        gs_pACodecCtxt = MI_Audio_GetCtxt();
    if (gs_pACodecCtxt == NULL)
        return FALSE;
    return (bDecoder ? gs_pACodecCtxt->pAOILCtxt : gs_pACodecCtxt->pAIILCtxt) != NULL;
}

MI_RET MI_AENC_CreateChn(AENC_CHN AeChn, AencChnAttr_t *pstAttr)
{
    OMX_ERRORTYPE eError;
    MI_RET nRet;
    S32 procParam[3];

    CHECK_PARAM(AeChn, 0, 4, MI_RET_BAD_PARAMETER);
    pthread_mutex_lock(&aenc_chn_mutex[AeChn]);
    gs_pACodecCtxt = MI_Audio_GetCtxt();
    if (gs_pACodecCtxt == NULL || gs_pACodecCtxt->pAIILCtxt == NULL)
    {
        LOG_ERROR(DBG_MODULE_AENC, "%s failed, context is NULL.\n", __func__);
        pthread_mutex_unlock(&aenc_chn_mutex[AeChn]);
        return MI_RET_DEVICE_NOT_EXIST;
    }
    if (gs_pACodecCtxt->pAIILCtxt->ObjFilter[AeChn].FILTERport.chnID != 0xffff)
    {
        LOG_ERROR(DBG_MODULE_AENC, "%s failed, AeChn:%ld already created.", __func__, (long)AeChn);
        pthread_mutex_unlock(&aenc_chn_mutex[AeChn]);
        return MI_RET_FAIL;
    }
    if (pstAttr == NULL)
    {
        LOG_ERROR(DBG_MODULE_AENC, "%s failed, pstAttr is NULL.\n", __func__);
        pthread_mutex_unlock(&aenc_chn_mutex[AeChn]);
        return MI_RET_BAD_PARAMETER;
    }
    eError = MI_OMXIL_AENC_Create_Chn(gs_pACodecCtxt->pAIILCtxt, pstAttr, AeChn);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AENC, "%s failed,error:%s.line[%d]\n", __func__, OmxErrorToString(eError), __LINE__);
        if (eError == OMX_ErrorComponentNotFound)
        {
            LOG_ERROR(DBG_MODULE_AENC, "ComponentNotFound !Not sopport this ENCODER!\n");
            pthread_mutex_unlock(&aenc_chn_mutex[AeChn]);
            return MI_RET_RESOURCE_LIMITED;
        }
        pthread_mutex_unlock(&aenc_chn_mutex[AeChn]);
        MI_RETURN(eError)
    }
    nRet = MI_OMXIL_CreatePIPE(gs_pACodecCtxt->pAIILCtxt, AeChn, MI_OMXIL_PIPE_AENC);
    if (nRet != 0)
    {
        LOG_ERROR(DBG_MODULE_AENC, "AENC,MI_OMXIL_CreatePIPE failed,error:%d.\n", nRet);
        pthread_mutex_unlock(&aenc_chn_mutex[AeChn]);
        return MI_RET_FAIL;
    }
    procParam[1] = pstAttr->bEnable;
    gs_pACodecCtxt->pAIILCtxt->ObjFilter[AeChn].aencdevattr.type = pstAttr->aencdevattr.type;
    procParam[0] = AeChn;
    MI_Procfs_SendCmd(CMD_AENC_SET_ENABLE, (S8 *)procParam, 8);
    procParam[1] = pstAttr->mode;
    MI_Procfs_SendCmd(CMD_AENC_SET_Mode, (S8 *)procParam, 8);
    pthread_mutex_unlock(&aenc_chn_mutex[AeChn]);
    return MI_RET_SUCCESS;
}

MI_RET MI_AENC_DestroyChn(AENC_CHN AeChn)
{
    OMX_ERRORTYPE eError;
    ILClientCtxt *pCtxt;
    OMX_U32 chnID;

    CHECK_PARAM(AeChn, 0, 4, MI_RET_BAD_PARAMETER);
    pthread_mutex_lock(&aenc_chn_mutex[AeChn]);
    if (!_IsReady(FALSE))
    {
        LOG_WARNING(DBG_MODULE_AENC, "%s failed, context is NULL.\n", __func__);
        pthread_mutex_unlock(&aenc_chn_mutex[AeChn]);
        return MI_RET_DEVICE_NOT_EXIST;
    }
    chnID = gs_pACodecCtxt->pAIILCtxt->ObjFilter[AeChn].FILTERport.chnID;
    if (chnID != AeChn)
    {
        LOG_ERROR(DBG_MODULE_AENC, "%s failed, aeChn:%d didn't been created", __func__, AeChn);
        pthread_mutex_unlock(&aenc_chn_mutex[AeChn]);
        return MI_RET_FAIL;
    }
    eError = MI_OMXIL_AENC_Destroy_Chn(gs_pACodecCtxt->pAIILCtxt, chnID);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AENC, "%s failed, OMXIL error:%d.\n", __func__, eError);
        pthread_mutex_unlock(&aenc_chn_mutex[AeChn]);
        MI_RETURN(eError)
    }
    if (MI_OMXIL_DestroyPIPE(gs_pACodecCtxt->pAIILCtxt, chnID, MI_OMXIL_PIPE_AENC) != 0)
    {
        LOG_ERROR(DBG_MODULE_AI, "AENC,MI_OMXIL_DestroyPIPE failed,error:%d.\n", MI_RET_FAIL);
        pthread_mutex_unlock(&aenc_chn_mutex[AeChn]);
        return MI_RET_FAIL;
    }
    pCtxt = gs_pACodecCtxt->pAIILCtxt;
    pCtxt->ObjFilter[AeChn].FILTERport.bEnable = FALSE;
    pCtxt->ObjFilter[AeChn].FILTERport.chnID = 0xffff;
    pCtxt->ObjFilter[AeChn].FILTERport.mode = INVALID_MODE;
    eError = MI_OMXIL_FREE_HANDLE(pCtxt, chnID, AENC_CHANNEL);
    if (eError == OMX_ErrorNone)
    {
        pthread_mutex_unlock(&aenc_chn_mutex[AeChn]);
        return MI_RET_SUCCESS;
    }
    LOG_ERROR(DBG_MODULE_AENC, "AENC MI_OMXIL_FREE_HANDLE FAILED,err[0x%x],line[%d].\n", eError, __LINE__);
    if (eError != OMX_ErrorBadParameter)
    {
        pthread_mutex_unlock(&aenc_chn_mutex[AeChn]);
        return MI_RET_FAIL;
    }
    pthread_mutex_unlock(&aenc_chn_mutex[AeChn]);
    return MI_RET_BAD_PARAMETER;
}

MI_RET MI_AENC_SendFrame(S32 AeChn, AudioFrame_t *pFrame)
{
    OMX_ERRORTYPE eError;
    OMX_U32 chnID;

    if (!_IsReady(FALSE))
    {
        LOG_ERROR(DBG_MODULE_AENC, "MI_AENC_SendFrame failed, context is NULL.\n");
        return MI_RET_FAIL;
    }
    if (pFrame == NULL)
    {
        LOG_ERROR(DBG_MODULE_AENC, "MI_AENC_SendFrame failed, pFrame is NULL. \n");
        return MI_RET_BAD_PARAMETER;
    }
    CHECK_PARAM(AeChn, 0, 4, MI_RET_BAD_PARAMETER);
    chnID = gs_pACodecCtxt->pAIILCtxt->ObjFilter[AeChn].FILTERport.chnID;
    if (chnID != AeChn)
    {
        LOG_ERROR(DBG_MODULE_AENC, "MI_AENC_SendFrame failed, aeChn:%ld didn't been created", chnID);
        return MI_RET_FAIL;
    }
    eError = MI_OMXIL_AENC_SendFrame(gs_pACodecCtxt->pAIILCtxt, pFrame, AeChn);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AENC, "MI_OMXIL_AENC_SendFrame failed, OMXIL error:%d.\n", eError);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_AENC_GetStream(AENC_CHN AeChn, AudioStream_t *pStream, S32 sMilliSec)
{
    ILClientCtxt *pCtxt;
    OMX_ERRORTYPE eError;
    S32 i;
    OMX_U32 chn;
    S32 pipeChar;
    S32 procParam[3];
    EncStream tEncStream;

    memset(&tEncStream, 0, sizeof(tEncStream));
    pipeChar = 0;
    CHECK_PARAM(AeChn, 0, 4, MI_RET_BAD_PARAMETER);
    pthread_mutex_lock(&aenc_chn_mutex[AeChn]);
    if (!_IsReady(FALSE))
    {
        LOG_ERROR(DBG_MODULE_AENC, "%s failed, context is NULL.line:[%d]\n", __func__, __LINE__);
        pthread_mutex_unlock(&aenc_chn_mutex[AeChn]);
        return MI_RET_DEVICE_NOT_EXIST;
    }
    pCtxt = gs_pACodecCtxt->pAIILCtxt;
    if (gs_pACodecCtxt->bStop == TRUE)
    {
        LOG_DEBUG(DBG_MODULE_AENC, "%s,AENC is stoped.line:[%d]\n", __func__, __LINE__);
        pthread_mutex_unlock(&aenc_chn_mutex[AeChn]);
        return MI_RET_FAIL;
    }
    if (pStream == NULL)
    {
        LOG_ERROR(DBG_MODULE_AENC, "%s failed, pStream is NULL.line:[%d]\n", __func__, __LINE__);
        pthread_mutex_unlock(&aenc_chn_mutex[AeChn]);
        return MI_RET_BAD_PARAMETER;
    }
    chn = pCtxt->ObjFilter[AeChn].FILTERport.chnID;
    if (chn != AeChn)
    {
        LOG_ERROR(DBG_MODULE_AENC, "%s failed,aeChn:%d didn't been created,line:[%d]", __func__, AeChn, __LINE__);
        pthread_mutex_unlock(&aenc_chn_mutex[AeChn]);
        return MI_RET_BAD_PARAMETER;
    }
    if (sMilliSec == 0)
    {
        LOG_ERROR(DBG_MODULE_AENC, "%s failed. sMillSec should > 0,line:[%d]\n", __func__, __LINE__);
        pthread_mutex_unlock(&aenc_chn_mutex[AeChn]);
        return MI_RET_BAD_PARAMETER;
    }
    eError = MI_OMXIL_AENC_GetStream(pCtxt, &tEncStream, sMilliSec, chn);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AENC, "%s failed,error:%s.line:[%d]\n", __func__, OmxErrorToString(eError), __LINE__);
        pthread_mutex_unlock(&aenc_chn_mutex[AeChn]);
        MI_RETURN(eError)
    }
    pStream->phyAddr = (U32)tEncStream.pStream;
    pStream->stream = tEncStream.pStream->pBuffer;
    pStream->len = tEncStream.BufLen;
    pStream->timeStamp = tEncStream.TimeStamp;
    for (i = 0; i < 3; i++)
    {
        MI_OMXIL_Audio_ReadPipe(MI_OMXIL_PIPE_AENC, gs_pACodecCtxt->pAIILCtxt, chn, &pipeChar, 4);
        if (tEncStream.pStream == (OMX_BUFFERHEADERTYPE *)pipeChar)
            break;
        LOG_WARNING(DBG_MODULE_AENC, "%s: Aechn = %d, pipe = %d, pBuffer = %d\n", __func__, AeChn, pipeChar, (S32)tEncStream.pStream);
        usleep(5000);
    }
    procParam[0] = AeChn;
    procParam[1] = 1;
    procParam[2] = 1;
    MI_Procfs_SendCmd(CMD_AENC_SET_UserGet, (S8 *)procParam, 12);
    pthread_mutex_unlock(&aenc_chn_mutex[AeChn]);
    return MI_RET_SUCCESS;
}

MI_RET MI_AENC_ReleaseStream(AENC_CHN AeChn, AudioStream_t *pStream)
{
    ILClientCtxt *pCtxt;
    OMX_ERRORTYPE eError;
    OMX_U32 chnID;
    S32 procParam[3];
    EncStream tEncStream;

    memset(&tEncStream, 0, sizeof(tEncStream));
    CHECK_PARAM(AeChn, 0, 4, MI_RET_BAD_PARAMETER);
    if (!_IsReady(FALSE))
    {
        LOG_ERROR(DBG_MODULE_AENC, "%s failed,context is NULL.line:[%d]\n", __func__, __LINE__);
        pthread_mutex_unlock((&aenc_chn_mutex[AeChn]));
        return MI_RET_DEVICE_NOT_EXIST;
    }
    pCtxt = gs_pACodecCtxt->pAIILCtxt;
    if (gs_pACodecCtxt->bStop == TRUE)
    {
        LOG_DEBUG(DBG_MODULE_AENC, "%s,AENC is stoped.line:%d\n", __func__, __LINE__);
        pthread_mutex_unlock((&aenc_chn_mutex[AeChn]));
        return MI_RET_FAIL;
    }
    if (pStream == NULL)
    {
        LOG_ERROR(DBG_MODULE_AENC, "%s failed, pStream is NULL.line:[%d]\n", __func__, __LINE__);
        pthread_mutex_unlock((&aenc_chn_mutex[AeChn]));
        return MI_RET_BAD_PARAMETER;
    }
    chnID = pCtxt->ObjFilter[AeChn].FILTERport.chnID;
    if (chnID != AeChn)
    {
        LOG_ERROR(DBG_MODULE_AENC, "%s failed, aeChn:%d didn't been created,line:[%d]", __func__, AeChn, __LINE__);
        pthread_mutex_unlock((&aenc_chn_mutex[AeChn]));
        return MI_RET_FAIL;
    }
    tEncStream.pStream = (OMX_BUFFERHEADERTYPE *)pStream->phyAddr;
    tEncStream.TimeStamp = pStream->timeStamp;
    tEncStream.BufLen = pStream->len;
    eError = MI_OMXIL_AENC_ReleaseStream(pCtxt, &tEncStream, AeChn);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AENC, "%s failed, OMXIL error:%s.line:[%d]\n", __func__, OmxErrorToString(eError), __LINE__);
        pthread_mutex_unlock((&aenc_chn_mutex[AeChn]));
        MI_RETURN(eError)
    }
    procParam[0] = chnID;
    procParam[1] = 1;
    procParam[2] = 1;
    MI_Procfs_SendCmd(CMD_AENC_SET_UserRls, (S8 *)procParam, 12);
    pthread_mutex_unlock((&aenc_chn_mutex[chnID]));
    return MI_RET_SUCCESS;
}

MI_RET MI_AENC_StartStream(AENC_CHN AeChn)
{
    OMX_ERRORTYPE eError;
    S32 procParam[3];

    CHECK_PARAM(AeChn, 0, 4, MI_RET_BAD_PARAMETER);
    pthread_mutex_lock(&aenc_chn_mutex[AeChn]);
    if (!_IsReady(FALSE))
    {
        LOG_ERROR(DBG_MODULE_AENC, "MI_AENC_StartStream failed, context is NULL.\n");
        pthread_mutex_unlock(&aenc_chn_mutex[AeChn]);
        return MI_RET_DEVICE_NOT_EXIST;
    }
    eError = MI_OMXIL_AENC_StartStream(gs_pACodecCtxt->pAIILCtxt, AeChn);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AENC, "MI_AENC_StartStream failed, OMXIL error:%s.\n", OmxErrorToString(eError));
        pthread_mutex_unlock(&aenc_chn_mutex[AeChn]);
        MI_RETURN(eError)
    }
    _MI_SYS_SyncAVPts();
    procParam[0] = AeChn;
    procParam[1] = 1;
    MI_Procfs_SendCmd(CMD_AENC_SET_IsUsed, (S8 *)procParam, 12);
    pthread_mutex_unlock(&aenc_chn_mutex[AeChn]);
    return MI_RET_SUCCESS;
}

S32 MI_AENC_GetFd(AENC_CHN AeChn)
{
    S32 nRet;

    CHECK_PARAM(AeChn, 0, 4, 1);
    pthread_mutex_lock(&aenc_chn_mutex[AeChn]);
    if (!_IsReady(FALSE))
    {
        LOG_ERROR(DBG_MODULE_AENC, "MI_AENC_StartStream failed, context is NULL.\n");
        pthread_mutex_unlock(&aenc_chn_mutex[AeChn]);
        return 14;
    }
    nRet = MI_OMXIL_AENC_GetFD(gs_pACodecCtxt->pAIILCtxt, AeChn);
    if (nRet == -1)
    {
        LOG_ERROR(DBG_MODULE_AENC, "%s failed nRet = %d,line:[%d]", __func__, nRet, __LINE__);
        pthread_mutex_unlock(&aenc_chn_mutex[AeChn]);
        return -1;
    }
    pthread_mutex_unlock(&aenc_chn_mutex[AeChn]);
    return nRet;
}

MI_RET MI_ADEC_CreateChn(ADEC_CHN AdChn, AdecChnAttr_t *pstAttr)
{
    OMX_ERRORTYPE eError;
    OMX_U32 chnID;
    S32 procParam[3];

    CHECK_PARAM(AdChn, 0, 1, MI_RET_BAD_PARAMETER);
    pthread_mutex_lock(&adec_chn_mutex[AdChn]);
    gs_pACodecCtxt = MI_Audio_GetCtxt();
    if (gs_pACodecCtxt == NULL || gs_pACodecCtxt->pAOILCtxt == NULL)
    {
        LOG_ERROR(DBG_MODULE_ADEC, "%s failed, context is NULL.\n", __func__);
        pthread_mutex_unlock(&adec_chn_mutex[AdChn]);
        return MI_RET_DEVICE_NOT_EXIST;
    }
    if (pstAttr == NULL)
    {
        LOG_ERROR(DBG_MODULE_ADEC, "%s failed, pstAttr is NULL.line:[%d]\n", __func__, __LINE__);
        pthread_mutex_unlock(&adec_chn_mutex[AdChn]);
        return MI_RET_BAD_PARAMETER;
    }
    LOG_DEBUG(DBG_MODULE_ADEC, "%s gs_pACodecCtxt:0x%x,line:[%d].\n", __func__, (U32)gs_pACodecCtxt, __LINE__);
    chnID = gs_pACodecCtxt->pAOILCtxt->ObjDec.Decport.chnID;
    if (chnID != 0xffff)
    {
        LOG_ERROR(DBG_MODULE_ADEC, "%s failed, adChn:%lu already created.line:[%d]\n", __func__, chnID, __LINE__);
        pthread_mutex_unlock(&adec_chn_mutex[AdChn]);
        return MI_RET_FAIL;
    }
    eError = MI_OMXIL_ADEC_Create_Chn(gs_pACodecCtxt->pAOILCtxt, 0, pstAttr);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_ADEC, "%s failed,error:%s,line:[%d].\n", __func__, OmxErrorToString(eError), __LINE__);
        pthread_mutex_unlock(&adec_chn_mutex[AdChn]);
        return MI_RET_BAD_PARAMETER;
    }
    procParam[0] = AdChn;
    procParam[1] = pstAttr->bEnable;
    gs_pACodecCtxt->pAOILCtxt->ObjDec.aencdevattr.type = pstAttr->adecdevattr.type;
    MI_Procfs_SendCmd(CMD_ADEC_SET_ENABLE, (S8 *)procParam, 8);
    procParam[1] = pstAttr->mode;
    MI_Procfs_SendCmd(CMD_ADEC_SET_Mode, (S8 *)procParam, 8);
    pthread_mutex_unlock(&adec_chn_mutex[AdChn]);
    return MI_RET_SUCCESS;
}

MI_RET MI_ADEC_DestroyChn(ADEC_CHN AdChn)
{
    OMX_ERRORTYPE eError;
    ILClientCtxt *pCtxt;

    CHECK_PARAM(AdChn, 0, 1, MI_RET_BAD_PARAMETER);
    pthread_mutex_lock(&adec_chn_mutex[AdChn]);
    if (!_IsReady(TRUE))
    {
        LOG_WARNING(DBG_MODULE_ADEC, "%s failed, context is NULL.line:[%d].\n", __func__, __LINE__);
        pthread_mutex_unlock(&adec_chn_mutex[AdChn]);
        return MI_RET_DEVICE_NOT_EXIST;
    }
    if (gs_pACodecCtxt->pAOILCtxt->ObjDec.Decport.chnID != 0)
    {
        LOG_ERROR(DBG_MODULE_ADEC, "%s failed, aeChn:%d didn't been created,line:[%d]", __func__, AdChn, __LINE__);
        pthread_mutex_unlock(&adec_chn_mutex[AdChn]);
        return MI_RET_BAD_PARAMETER;
    }
    eError = MI_OMXIL_ADEC_Destroy_Chn(gs_pACodecCtxt->pAOILCtxt, 0);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_ADEC, "%s failed, OMXIL error:%d.line:[%d]\n", __func__, eError, __LINE__);
        pthread_mutex_unlock(&adec_chn_mutex[AdChn]);
        return MI_RET_BAD_PARAMETER;
    }
    pCtxt = gs_pACodecCtxt->pAOILCtxt;
    pCtxt->ObjDec.Decport.bEnable = FALSE;
    pCtxt->ObjDec.Decport.chnID = 0xffff;
    eError = MI_OMXIL_FREE_HANDLE(pCtxt, 0xffffffff, ADEC_CHANNEL);
    if (eError == OMX_ErrorNone)
    {
        pthread_mutex_unlock(&adec_chn_mutex[AdChn]);
        return MI_RET_SUCCESS;
    }
    LOG_ERROR(DBG_MODULE_ADEC, "ADEC MI_OMXIL_FREE_HANDLE FAILED,err[%s],line[%d].\n", OmxErrorToString(eError), __LINE__);
    if (eError != OMX_ErrorBadParameter)
    {
        pthread_mutex_unlock(&adec_chn_mutex[AdChn]);
        return MI_RET_FAIL;
    }
    pthread_mutex_unlock(&adec_chn_mutex[AdChn]);
    return MI_RET_BAD_PARAMETER;
}

MI_RET MI_ADEC_GetFrame(S32 AdChn, AudioFrame_t *pFrame, S32 sMilliSec)
{
    OMX_ERRORTYPE eError;
    OMX_U32 chnID;

    CHECK_PARAM(AdChn, 0, 1, MI_RET_BAD_PARAMETER);
    if (!_IsReady(TRUE))
    {
        LOG_ERROR(DBG_MODULE_ADEC, "%s failed, context is NULL.line:[%d]\n", __func__, __LINE__);
        return MI_RET_FAIL;
    }
    if (pFrame == NULL)
    {
        LOG_ERROR(DBG_MODULE_ADEC, "%s failed, pFrame is NULL.line:[%d]\n", __func__, __LINE__);
        return MI_RET_BAD_PARAMETER;
    }
    chnID = gs_pACodecCtxt->pAOILCtxt->ObjDec.Decport.chnID;
    if (chnID != 0)
    {
        LOG_ERROR(DBG_MODULE_ADEC, "%s failed, adChn:%lu didn't been created,line:[%d]", __func__, chnID, __LINE__);
        return MI_RET_FAIL;
    }
    eError = MI_OMXIL_ADEC_GetFrame(gs_pACodecCtxt->pAOILCtxt, 0, pFrame, sMilliSec);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_ADEC, "MI_ADEC_GetFrame failed, OMXIL error:%d.\n", eError);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_ADEC_SendStream(ADEC_CHN AdChn, AudioStream_t *pStream, S32 sBlock, AdecCallback_t *pAdecCB)
{
    OMX_ERRORTYPE eError;
    OMX_U32 chnID;
    S32 procParam[3];

    CHECK_PARAM(AdChn, 0, 1, MI_RET_BAD_PARAMETER);
    pthread_mutex_lock(&adec_chn_mutex[AdChn]);
    if (!_IsReady(TRUE))
    {
        LOG_ERROR(DBG_MODULE_ADEC, "%s failed, context is NULL.line:[%d]\n", __func__, __LINE__);
        pthread_mutex_unlock(&adec_chn_mutex[AdChn]);
        return MI_RET_DEVICE_NOT_EXIST;
    }
    chnID = gs_pACodecCtxt->pAOILCtxt->ObjDec.Decport.chnID;
    if (chnID != 0)
    {
        LOG_ERROR(DBG_MODULE_ADEC, "%s failed, aeChn:%d didn't been created,line:[%d]", __func__, AdChn, __LINE__);
        pthread_mutex_unlock(&adec_chn_mutex[AdChn]);
        return MI_RET_BAD_PARAMETER;
    }
    if (pStream == NULL || pStream->stream == NULL || pStream->len == 0)
    {
        LOG_ERROR(DBG_MODULE_ADEC, "%s failed, stream not available.line:[%d]\n", __func__, __LINE__);
        pthread_mutex_unlock(&adec_chn_mutex[AdChn]);
        return MI_RET_BAD_PARAMETER;
    }
    procParam[0] = chnID;
    procParam[1] = 1;
    MI_Procfs_SendCmd(CMD_ADEC_SET_IsUsed, (S8 *)procParam, 8);
    procParam[0] = chnID;
    procParam[1] = 1;
    procParam[2] = 1;
    MI_Procfs_SendCmd(CMD_ADEC_SET_UserGet, (S8 *)procParam, 12);
    eError = MI_OMXIL_ADEC_SendStream(gs_pACodecCtxt->pAOILCtxt, pStream, sBlock, pAdecCB, 0);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_ADEC, "%s failed,error:0x%x.line:[%d]\n", __func__, eError, __LINE__);
        pthread_mutex_unlock(&adec_chn_mutex[AdChn]);
        return MI_RET_BAD_PARAMETER;
    }
    pthread_mutex_unlock(&adec_chn_mutex[AdChn]);
    return MI_RET_SUCCESS;
}
