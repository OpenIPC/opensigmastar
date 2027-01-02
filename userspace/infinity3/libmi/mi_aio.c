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

U32 _OS_GetProp_U32(char *key, U32 default_val);
S32 _OS_GetProp_S32(char *key, S32 default_val);
MI_RET MI_AO_EnableReSmp(AUDIO_DEV AudioDevId, AIO_CHN AoChn, AudioSampleRate_e enInSampleRate);
MI_RET MI_AO_DisableReSmp(AUDIO_DEV AudioDevId, AIO_CHN AoChn);
MI_RET MI_AO_SetTrackMode(AUDIO_DEV AudioDevId, AudioSoundMode_e enTrackMode);
MI_RET MI_AO_GetTrackMode(AUDIO_DEV AudioDevId, AudioSoundMode_e *penTrackMode);
MI_RET MI_AO_PauseChn(AUDIO_DEV AudioDevId, AIO_CHN AoChn);
MI_RET MI_AO_ResumeChn(AUDIO_DEV AudioDevId, AIO_CHN AoChn);
MI_RET _MI_AI_GetTS(OMX_TICKS *pTimeStamp);
static void _MI_Audio_Init(AudioInitType_e eInitType);
static void _MI_Audio_DeInit(AudioInitType_e eInitType);

static AudioCtxt_t *gs_pAudioCtxt;
static pthread_mutex_t ai_mutex;
static pthread_mutex_t ao_mutex;
static pthread_mutex_t ai_chn_mutex[4];
static pthread_mutex_t ao_chn_mutex[1];
static pthread_mutex_t sys_mutex;

#define PROP_LOG_LEVEL "mi.debug.level"
#define PROP_LOG_MODULE "mi.debug.module"
#define DEFAULT_LOG_LEVEL 2
#define DEFAULT_LOG_MODULE 0xffff00
#define INVALID_ID 0xffff
#define AI_CHN_COUNT 4
#define AO_CHN_COUNT 1
#define AO_CHN_MUTEX (&ao_chn_mutex[0])
#define PORT_CMD_TIMEOUT 20000

#define UNLOCK_RETURN(mutex, ret)                                                                              \
    do                                                                                                         \
    {                                                                                                          \
        pthread_mutex_unlock(mutex);                                                                           \
        return ret;                                                                                            \
    } while (0)

#define UNLOCK_RETURN_OMX(mutex, eError)                                                                       \
    do                                                                                                         \
    {                                                                                                          \
        pthread_mutex_unlock(mutex);                                                                           \
        MI_RETURN(eError)                                                                                      \
    } while (0)

static BOOL _IsAoReady(void)
{
    return gs_pAudioCtxt != NULL && gs_pAudioCtxt->pAOILCtxt != NULL;
}

static BOOL _IsAiReady(void)
{
    return gs_pAudioCtxt != NULL && gs_pAudioCtxt->pAIILCtxt != NULL;
}

static void _SendParam(ProcfsCmdId cmdId, S32 value)
{
    MI_Procfs_SendCmd(cmdId, (S8 *)&value, sizeof(value));
}

static void _SendChnParam(ProcfsCmdId cmdId, S32 chn, S32 value)
{
    S32 procParam[2] = { chn, value };

    MI_Procfs_SendCmd(cmdId, (S8 *)procParam, sizeof(procParam));
}

static void _AddChnCount(ProcfsCmdId cmdId, S32 chn)
{
    S32 procParam[3] = { chn, 1, 1 };

    MI_Procfs_SendCmd(cmdId, (S8 *)procParam, sizeof(procParam));
}

static OMX_ERRORTYPE _SetVolume(OMX_HANDLETYPE hComp, S32 sVolume)
{
    OMX_AUDIO_CONFIG_VOLUMETYPE tOMXVolume;

    if (hComp == NULL)
        return OMX_ErrorInvalidComponent;
    memset(&tOMXVolume, 0, sizeof(tOMXVolume));
    _setHeader(&tOMXVolume, sizeof(tOMXVolume));
    tOMXVolume.sVolume.nValue = sVolume;
    return OMX_SetConfig(hComp, OMX_IndexConfigAudioHWVolume, &tOMXVolume);
}

static OMX_ERRORTYPE _GetVolume(OMX_HANDLETYPE hComp, S32 *sVolume)
{
    OMX_ERRORTYPE eError;
    OMX_AUDIO_CONFIG_VOLUMETYPE tOMXVolume;

    if (hComp == NULL)
        return OMX_ErrorInvalidComponent;
    memset(&tOMXVolume, 0, sizeof(tOMXVolume));
    _setHeader(&tOMXVolume, sizeof(tOMXVolume));
    eError = OMX_GetConfig(hComp, OMX_IndexConfigAudioHWVolume, &tOMXVolume);
    if (eError == OMX_ErrorNone)
        *sVolume = tOMXVolume.sVolume.nValue;
    return eError;
}

static OMX_ERRORTYPE _GetMute(OMX_HANDLETYPE hComp, OMX_AUDIO_CONFIG_MUTETYPE *pOMXMute)
{
    if (hComp == NULL)
        return OMX_ErrorInvalidComponent;
    memset(pOMXMute, 0, sizeof(*pOMXMute));
    _setHeader(pOMXMute, sizeof(*pOMXMute));
    return OMX_GetConfig(hComp, OMX_IndexConfigAudioMute, pOMXMute);
}

static OMX_ERRORTYPE _GetPcm(OMX_HANDLETYPE hComp, OMX_U32 nPortIndex, OMX_AUDIO_PARAM_PCMMODETYPE *pCfg)
{
    if (hComp == NULL)
        return OMX_ErrorInvalidComponent;
    _setHeader(pCfg, sizeof(*pCfg));
    pCfg->nPortIndex = nPortIndex;
    return OMX_GetParameter(hComp, OMX_IndexParamAudioPcm, pCfg);
}

#define CHECK_RATE(name)                                                                                       \
    do                                                                                                         \
    {                                                                                                          \
        if (eError != OMX_ErrorNone)                                                                           \
        {                                                                                                      \
            LOG_ERROR(DBG_MODULE_AI, "%s " name " error:%s,line:%d.\n", func, OmxErrorToString(eError), __LINE__); \
            return eError;                                                                                     \
        }                                                                                                      \
    } while (0)

/* bEncoded: also choose A-law or mu-law for G.711 */
static OMX_ERRORTYPE _SetFilterRate(FilterComp_t *pFilter, U32 nRate, BOOL bEncoded, const char *func)
{
    OMX_ERRORTYPE eError;
    OMX_AUDIO_PARAM_PCMMODETYPE g711cfg;
    OMX_AUDIO_PARAM_ADPCMTYPE stAdpcmCfg;
    OMX_AUDIO_PARAM_AACPROFILETYPE sAudioAac;

    switch (pFilter->aencdevattr.type)
    {
    case MT_G711A:
    case MT_G711U:
        eError = _GetPcm(pFilter->hFilterComp, 1, &g711cfg);
        CHECK_RATE("MT_G711");
        if (bEncoded)
            g711cfg.ePCMMode = pFilter->aencdevattr.type == MT_G711A ? OMX_AUDIO_PCMModeALaw : OMX_AUDIO_PCMModeMULaw;
        g711cfg.nSamplingRate = nRate;
        eError = OMX_SetParameter(pFilter->hFilterComp, OMX_IndexParamAudioPcm, &g711cfg);
        CHECK_RATE("MT_G711");
        break;
    case MT_AAC:
        _setHeader(&sAudioAac, sizeof(sAudioAac));
        sAudioAac.nPortIndex = 1;
        eError = OMX_GetParameter(pFilter->hFilterComp, OMX_IndexParamAudioAac, &sAudioAac);
        CHECK_RATE("MT_AAC");
        sAudioAac.nSampleRate = nRate;
        eError = OMX_SetParameter(pFilter->hFilterComp, OMX_IndexParamAudioAac, &sAudioAac);
        CHECK_RATE("MT_AAC");
        break;
    case MT_G726:
        LOG_ERROR(DBG_MODULE_AI, "%s do not support G726.\n", func);
        break;
    case MT_ADPCM:
        _setHeader(&stAdpcmCfg, sizeof(stAdpcmCfg));
        stAdpcmCfg.nPortIndex = 1;
        eError = OMX_GetParameter(pFilter->hFilterComp, OMX_IndexParamAudioAdpcm, &stAdpcmCfg);
        CHECK_RATE("MT_ADPCM");
        stAdpcmCfg.nSampleRate = nRate;
        eError = OMX_SetParameter(pFilter->hFilterComp, OMX_IndexParamAudioAdpcm, &stAdpcmCfg);
        CHECK_RATE("MT_ADPCM");
        break;
    default:
        break;
    }
    return OMX_ErrorNone;
}

static MI_RET _ChangeFilterPort(AIO_CHN AoChn, OMX_COMMANDTYPE eCmd, OMX_U32 condition)
{
    ILClientCtxt *pCtxt = gs_pAudioCtxt->pAOILCtxt;
    BOOL bTimeout = FALSE;

    if (pCtxt->ObjFilter[AoChn].hFilterComp == NULL)
        return MI_RET_INVALID_STATE;
    MI_OS_EventReset(pCtxt->hPortOpEvent);
    pCtxt->ToPortCondition = condition;
    pCtxt->CurPortCondition = 0;
    OMX_SendCommand(pCtxt->ObjFilter[AoChn].hFilterComp, eCmd, 0, 0);
    MI_OS_EventWait(pCtxt->hPortOpEvent, PORT_CMD_TIMEOUT, &bTimeout);
    return bTimeout == TRUE ? MI_RET_TIMEOUT : MI_RET_SUCCESS;
}

U32 _OS_GetProp_U32(char *key, U32 default_val)
{
    S8 strProp[92];
    S8 strDefault[92];

    sprintf(strDefault, "%d", default_val);
    _MI_property_get(key, strProp, strDefault);
    return strtol(strProp, NULL, 10);
}

S32 _OS_GetProp_S32(char *key, S32 default_val)
{
    S8 strProp[92];
    S8 strDefault[92];

    sprintf(strDefault, "%d", default_val);
    _MI_property_get(key, strProp, strDefault);
    return strtol(strProp, NULL, 10);
}

MI_RET MI_Audio_Exit()
{
    OMX_ERRORTYPE eError;

    pthread_mutex_lock(&sys_mutex);
    MI_Procfs_DeinitClassAndDeviceList();
    eError = OMX_Wraper_Deinit();
    if (eError != OMX_ErrorNone)
    {
        pthread_mutex_unlock(&sys_mutex);
        MI_RETURN(eError)
    }
    LOG_DEBUG(DBG_MODULE_SYS, " %s: OMX_Wraper_Deinit MI_RETURN is %s\n", __func__, OmxErrorToString(OMX_ErrorNone));
    Wraper_Deinit();
    _MI_OS_DeinitProp();
    pthread_mutex_unlock(&sys_mutex);
    return MI_RET_SUCCESS;
}

MI_RET MI_Audio_Init()
{
    OMX_ERRORTYPE eError;

    pthread_mutex_lock(&sys_mutex);
    printf("[MI_SYS_Init]MI version:%s\n", "MVX2####g8790473MI##########[BR:I3/sz1109]#XVM");
    g_uDbgLogLevel = _OS_GetProp_U32(PROP_LOG_LEVEL, DEFAULT_LOG_LEVEL);
    printf("[MI_SYS_Init]MI log level:%d\n", DEFAULT_LOG_LEVEL);
    g_uDbgLogModule = _OS_GetProp_U32(PROP_LOG_MODULE, 0xffffffff);
    printf("[MI_SYS_Init]MI log module:0x%x\n", DEFAULT_LOG_MODULE);
    eError = OMX_Wraper_Init();
    if (eError != OMX_ErrorNone)
        UNLOCK_RETURN_OMX(&sys_mutex, eError);
    MI_Procfs_InitClassAndDeviceList();
    UNLOCK_RETURN(&sys_mutex, MI_RET_SUCCESS);
}

MI_RET MI_AO_SetChnAttr(AIO_CHN AoChn, const AioChnAttr_t *pstChnParam)
{
    ILClientCtxt *pCtxt;
    PortCond_t tPortCond = { 0 };
    AioDevAttr_t pstAttr;

    CHECK_PARAM(AoChn, 0, AO_CHN_COUNT, MI_RET_BAD_PARAMETER);
    pthread_mutex_lock(AO_CHN_MUTEX);
    if (!_IsAoReady())
        _MI_Audio_Init(AUDIO_INIT_TYPE_AO);
    if (pstChnParam == NULL)
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_SetChnAttr failed, pstAttr is NULL.\n");
        UNLOCK_RETURN(AO_CHN_MUTEX, MI_RET_BAD_PARAMETER);
    }
    pCtxt = gs_pAudioCtxt->pAOILCtxt;
    if (pCtxt->AObEnable == TRUE && pCtxt->ObjSink.SINKportcond.IsInUse == TRUE)
    {
        LOG_INFO(DBG_MODULE_AO, "AO is running,AoChn%d is right now using.line[%d]\n", AoChn, __LINE__);
        UNLOCK_RETURN(AO_CHN_MUTEX, MI_RET_BUSY);
    }
    LOG_DEBUG(DBG_MODULE_AO, "MI_AO_SetChnAttr. \n");
    tPortCond.chnID = pstChnParam->chn.chnID;
    tPortCond.bEnable = pstChnParam->bEnable;
    tPortCond.mode = pstChnParam->mode;
    MI_OMXIL_AO_GET_DevAttr(pCtxt, 0, &pstAttr);
    tPortCond.bufferLen = pstAttr.bufferLen;
    MI_OMX_AO_SET_Chn_Attr(pCtxt, &tPortCond);
    _SendChnParam(CMD_AO_SET_ENABLE, tPortCond.chnID, tPortCond.bEnable);
    _SendChnParam(CMD_AO_SET_Mode, tPortCond.chnID, tPortCond.mode);
    UNLOCK_RETURN(AO_CHN_MUTEX, MI_RET_SUCCESS);
}

MI_RET MI_AO_GetChnAttr(AIO_CHN AoChn, AioChnAttr_t *pstChnParam)
{
    ILClientCtxt *pCtxt;
    PortCond_t tPortCond;

    tPortCond.bEnable = FALSE;
    tPortCond.mode = TUNNEL_MODE;
    tPortCond.chnID = 0;
    tPortCond.bufferLen = 0;
    tPortCond.IsInUse = FALSE;
    CHECK_PARAM(AoChn, 0, 1, MI_RET_BAD_PARAMETER);
    pthread_mutex_lock(ao_chn_mutex);
    if (gs_pAudioCtxt == NULL || gs_pAudioCtxt->pAOILCtxt == NULL)
    {
        LOG_ERROR(DBG_MODULE_AO, "AO is not exsit.line:[%d]\n", __LINE__);
        pthread_mutex_unlock(ao_chn_mutex);
        return MI_RET_DEVICE_NOT_EXIST;
    }
    pCtxt = gs_pAudioCtxt->pAOILCtxt;
    if (pstChnParam == NULL)
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_GetChnAttr failed, pstAttr is NULL.\n");
        pthread_mutex_unlock(ao_chn_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    LOG_DEBUG(DBG_MODULE_AO, "MI_AO_GetChnAttr. \n");
    pCtxt = gs_pAudioCtxt->pAOILCtxt;
    tPortCond.chnID = 0;
    MI_OMX_AO_GET_Chn_Attr(pCtxt, &tPortCond);
    pstChnParam->mode = tPortCond.mode;
    pstChnParam->bEnable = tPortCond.bEnable;
    pthread_mutex_unlock(ao_chn_mutex);
    return MI_RET_SUCCESS;
}

MI_RET MI_AO_SetDevAttr(AUDIO_DEV AudioDevId, const AioDevAttr_t *pstAttr)
{
    ILClientCtxt *pCtxt;

    pthread_mutex_lock(&ao_mutex);
    if (!_IsAoReady())
        _MI_Audio_Init(AUDIO_INIT_TYPE_AO);
    if (pstAttr == NULL || AudioDevId != 0)
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_SetDevAttr failed, pstAttr is NULL or DevId:%d error.\n", AudioDevId);
        UNLOCK_RETURN(&ao_mutex, MI_RET_FAIL);
    }
    pCtxt = gs_pAudioCtxt->pAOILCtxt;
    if (pCtxt->AObEnable == TRUE)
    {
        LOG_INFO(DBG_MODULE_AO, "AO is running,not support set dev attr.line[%d]\n", __LINE__);
        UNLOCK_RETURN(&ao_mutex, MI_RET_BUSY);
    }
    MI_OMXIL_AO_SET_DevAttr(pCtxt, AudioDevId, pstAttr);
    _SendParam(CMD_AODEV_SET_DEVID, AudioDevId);
    _SendParam(CMD_AODEV_SET_iSampleRate, pCtxt->ObjSink.AudioAttr.SampleRate);
    _SendParam(CMD_AODEV_SET_iBitWidth, pCtxt->ObjSink.AudioAttr.bitWidth);
    _SendParam(CMD_AODEV_SET_iSoundMode, pCtxt->ObjSink.AudioAttr.soundMode);
    _SendParam(CMD_AODEV_SET_BufferLen, pCtxt->ObjSink.AudioAttr.bufferLen);
    UNLOCK_RETURN(&ao_mutex, MI_RET_SUCCESS);
}

MI_RET MI_AO_GetDevAttr(AUDIO_DEV AudioDevId, AioDevAttr_t *pstAttr)
{
    pthread_mutex_lock(&ao_mutex);
    if (gs_pAudioCtxt == NULL || gs_pAudioCtxt->pAOILCtxt == NULL)
    {
        LOG_ERROR(DBG_MODULE_AO, "AO is not ready.line:[%d]\n", __LINE__);
        pthread_mutex_unlock(&ao_mutex);
        return MI_RET_NOT_READY;
    }
    if (pstAttr == NULL || AudioDevId != 0)
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_GetDevAttr failed, pstAttr is NULL or DevId:%d error.\n", AudioDevId);
        pthread_mutex_unlock(&ao_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    MI_OMXIL_AO_GET_DevAttr(gs_pAudioCtxt->pAOILCtxt, 0, pstAttr);
    pthread_mutex_unlock(&ao_mutex);
    return MI_RET_SUCCESS;
}

MI_RET MI_AO_Enable(AUDIO_DEV AudioDevId)
{
    ILClientCtxt *pCtxt;
    OMX_ERRORTYPE eError;

    pthread_mutex_lock(&ao_mutex);
    if (gs_pAudioCtxt == NULL || gs_pAudioCtxt->pAOILCtxt == NULL)
        _MI_Audio_Init(AUDIO_INIT_TYPE_AO);
    LOG_DEBUG(DBG_MODULE_AO, "MI_AO_Enable.\n");
    pCtxt = gs_pAudioCtxt->pAOILCtxt;
    if (pCtxt->AObEnable == TRUE)
    {
        LOG_INFO(DBG_MODULE_AO, "AO is already been Enable!!\n");
        pthread_mutex_unlock(&ao_mutex);
        return MI_RET_FAIL;
    }
    if (pCtxt->ObjSink.AudioDevId != AudioDevId || AudioDevId != 0)
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_Enable failed, Invalid DevId. AudioDevId:%d", AudioDevId);
        pthread_mutex_unlock(&ao_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    eError = MI_OMXIL_AO_Enable(pCtxt, OMX_TRUE);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_Enable failed, OMXIL error:%s.\n", OmxErrorToString(eError));
        pthread_mutex_unlock(&ao_mutex);
        MI_RETURN(eError)
    }
    pthread_mutex_unlock(&ao_mutex);
    return MI_RET_SUCCESS;
}

MI_RET MI_AO_Disable(AUDIO_DEV AudioDevId)
{
    ILClientCtxt *pCtxt;
    OMX_ERRORTYPE eError;

    pthread_mutex_lock(&ao_mutex);
    if (gs_pAudioCtxt == NULL || gs_pAudioCtxt->pAOILCtxt == NULL)
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_Disable failed, AI context NULL.\n");
        pthread_mutex_unlock(&ao_mutex);
        return MI_RET_DEVICE_NOT_EXIST;
    }
    pCtxt = gs_pAudioCtxt->pAOILCtxt;
    LOG_DEBUG(DBG_MODULE_AO, "%s\n", __func__);
    pCtxt = gs_pAudioCtxt->pAOILCtxt;
    if (pCtxt->ObjSink.AudioDevId != AudioDevId || AudioDevId != 0)
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_Disable failed,AudioDevId:%d\n", AudioDevId);
        pthread_mutex_unlock(&ao_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    eError = MI_OMXIL_AO_Disable(pCtxt);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_Disable failed, OMXIL error:%s.\n", OmxErrorToString(eError));
        pthread_mutex_unlock(&ao_mutex);
        MI_RETURN(eError)
    }
    gs_pAudioCtxt->pAOILCtxt->AObEnable = FALSE;
    _MI_Audio_DeInit(AUDIO_INIT_TYPE_AO);
    pthread_mutex_unlock(&ao_mutex);
    return MI_RET_SUCCESS;
}

MI_RET MI_AO_SendFrame(AUDIO_DEV AudioDevId, AIO_CHN AoChn, AudioFrame_t *pFrame, S32 sBlock, AdecCallback_t *pAoCB)
{
    OMX_ERRORTYPE eError;
    ILClientCtxt *pCtxt;

    pthread_mutex_lock(&ao_mutex);
    if (!_IsAoReady())
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_SendFrame failed, AO context NULL.\n");
        UNLOCK_RETURN(&ao_mutex, MI_RET_DEVICE_NOT_EXIST);
    }
    pCtxt = gs_pAudioCtxt->pAOILCtxt;
    if (pCtxt->ObjSink.SINKportcond.chnID != AoChn)
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_SendFrame failed, channel not enabled. AoChn:%d\n", AoChn);
        UNLOCK_RETURN(&ao_mutex, MI_RET_FAIL);
    }
    if (pCtxt->ObjSink.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_SendFrame failed, AudioDevId:%d\n", AudioDevId);
        UNLOCK_RETURN(&ao_mutex, MI_RET_BAD_PARAMETER);
    }
    if (pFrame == NULL || pFrame->bufAddr == NULL || pFrame->bufLen == 0)
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_SendFrame failed, frame not available.\n");
        UNLOCK_RETURN(&ao_mutex, MI_RET_BAD_PARAMETER);
    }
    _SendChnParam(CMD_AO_SET_IsUsed, AoChn, TRUE);
    _AddChnCount(CMD_AO_SET_UserGet, AoChn);
    eError = MI_OMXIL_AO_SendFrame(pCtxt, AoChn, pFrame, sBlock, pAoCB);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_SendFrame failed, OMXIL error:%s.\n", OmxErrorToString(eError));
        UNLOCK_RETURN_OMX(&ao_mutex, eError);
    }
    UNLOCK_RETURN(&ao_mutex, MI_RET_SUCCESS);
}

MI_RET MI_AO_EnableChn(AUDIO_DEV AudioDevId, AIO_CHN AoChn)
{
    ILClientCtxt *pCtxt;
    OMX_ERRORTYPE eError;

    CHECK_PARAM(AoChn, 0, AO_CHN_COUNT, MI_RET_BAD_PARAMETER);
    CHECK_PARAM(AudioDevId, 0, 1, MI_RET_BAD_PARAMETER);
    pthread_mutex_lock(AO_CHN_MUTEX);
    if (!_IsAoReady())
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_EnableChn failed, AO context NULL.\n");
        UNLOCK_RETURN(AO_CHN_MUTEX, MI_RET_DEVICE_NOT_EXIST);
    }
    pCtxt = gs_pAudioCtxt->pAOILCtxt;
    if (pCtxt->ObjSink.SINKportcond.IsInUse == TRUE)
    {
        LOG_INFO(DBG_MODULE_AO, "Aochn%d is using.line:%d\n", AoChn, __LINE__);
        UNLOCK_RETURN(AO_CHN_MUTEX, MI_RET_BUSY);
    }
    if (pCtxt->ObjSink.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_EnableChn failed, device not enabled. AudioDevId:%d\n", AudioDevId);
        UNLOCK_RETURN(AO_CHN_MUTEX, MI_RET_BAD_PARAMETER);
    }
    if (pCtxt->ObjSink.SINKportcond.mode == USER_MODE)
    {
        eError = MI_OMXIL_AO_Enable_Chn(pCtxt, AoChn);
        if (eError != OMX_ErrorNone)
        {
            LOG_ERROR(DBG_MODULE_AI, "in %s,Enable chn[%d] failed,error:%s!....\n", __func__, AoChn, OmxErrorToString(eError));
            UNLOCK_RETURN_OMX(AO_CHN_MUTEX, eError);
        }
    }
    pCtxt->ObjSink.SINKportcond.IsInUse = TRUE;
    UNLOCK_RETURN(AO_CHN_MUTEX, MI_RET_SUCCESS);
}

MI_RET MI_AO_DisableChn(AUDIO_DEV AudioDevId, AIO_CHN AoChn)
{
    ILClientCtxt *pCtxt;
    OMX_ERRORTYPE eError;

    CHECK_PARAM(AoChn, 0, AO_CHN_COUNT, MI_RET_BAD_PARAMETER);
    CHECK_PARAM(AudioDevId, 0, 1, MI_RET_BAD_PARAMETER);
    pthread_mutex_lock(AO_CHN_MUTEX);
    if (!_IsAoReady())
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_DisableChn failed, AO context NULL.\n");
        UNLOCK_RETURN(AO_CHN_MUTEX, MI_RET_DEVICE_NOT_EXIST);
    }
    pCtxt = gs_pAudioCtxt->pAOILCtxt;
    if (pCtxt->ObjSink.SINKportcond.chnID != AoChn)
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_DisableChn failed, channel not enabled. AiChn: %lu\n", pCtxt->ObjSink.SINKportcond.chnID);
        UNLOCK_RETURN(AO_CHN_MUTEX, MI_RET_BAD_PARAMETER);
    }
    if (pCtxt->ObjSink.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_DisableChn failed, device not enabled. AudioDevId:%d\n", AudioDevId);
        UNLOCK_RETURN(AO_CHN_MUTEX, MI_RET_BAD_PARAMETER);
    }
    eError = MI_OMXIL_AO_Disable_Chn(pCtxt, AoChn);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_DisableChn failed, OMXIL error:%s.\n", OmxErrorToString(eError));
        UNLOCK_RETURN_OMX(AO_CHN_MUTEX, eError);
    }
    pCtxt->ObjSink.SINKportcond.IsInUse = FALSE;
    UNLOCK_RETURN(AO_CHN_MUTEX, MI_RET_SUCCESS);
}

MI_RET MI_AO_EnableReSmp(AUDIO_DEV AudioDevId, AIO_CHN AoChn, AudioSampleRate_e enInSampleRate)
{
    ILClientCtxt *pCtxt;
    OMX_ERRORTYPE eError;
    OMX_AUDIO_PARAM_PCMMODETYPE cfg;

    if (!_IsAoReady())
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_EnableReSmp failed, AO context NULL.\n");
        return MI_RET_DEVICE_NOT_EXIST;
    }
    pCtxt = gs_pAudioCtxt->pAOILCtxt;
    if (pCtxt->ObjSink.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_EnableReSmp failed, device not enabled. AudioDevId: %d\n", pCtxt->ObjSink.AudioDevId);
        return MI_RET_BAD_PARAMETER;
    }
    if (pCtxt->ObjSink.SINKportcond.chnID != AoChn)
    {
        LOG_ERROR(DBG_MODULE_AO, "Donot have this chn\n");
        return MI_RET_BAD_PARAMETER;
    }
    LOG_DEBUG(DBG_MODULE_AO, "MI_AO_EnableReSmp AoChn:%d\n", AoChn);
    gs_pAudioCtxt->aoOutSampleRate = enInSampleRate;
    gs_pAudioCtxt->aoReSample = TRUE;
    eError = _GetPcm(pCtxt->ObjDec.hDecComp, 1, &cfg);
    if (eError != OMX_ErrorNone)
        MI_RETURN(eError)
    cfg.nSamplingRate = enInSampleRate;
    cfg.ePCMMode = OMX_AUDIO_PCMModeLinear;
    eError = OMX_SetParameter(pCtxt->ObjDec.hDecComp, OMX_IndexParamAudioPcm, &cfg);
    MI_RETURN(eError)
}

MI_RET MI_AO_DisableReSmp(AUDIO_DEV AudioDevId, AIO_CHN AoChn)
{
    OMX_ERRORTYPE eError;
    ILClientCtxt *pCtxt;
    ILClientCtxt *pRateCtxt;
    OMX_AUDIO_PARAM_PCMMODETYPE cfg;

    if (!_IsAoReady())
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_DisableReSmp failed, AO context NULL.\n");
        return MI_RET_DEVICE_NOT_EXIST;
    }
    pCtxt = gs_pAudioCtxt->pAOILCtxt;
    if (pCtxt->ObjSink.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_DisableReSmp failed, device not enabled. AudioDevId:%d\n", AudioDevId);
        return MI_RET_BAD_PARAMETER;
    }
    if (pCtxt->ObjSink.SINKportcond.chnID != AoChn)
    {
        LOG_ERROR(DBG_MODULE_AO, "Donot have this chn\n");
        return MI_RET_BAD_PARAMETER;
    }
    LOG_DEBUG(DBG_MODULE_AO, "MI_AO_DisableReSmp AoChn:%d\n", AoChn);
    eError = _GetPcm(pCtxt->ObjDec.hDecComp, 1, &cfg);
    if (eError != OMX_ErrorNone)
        MI_RETURN(eError)
    switch (pCtxt->ObjDec.aencdevattr.type)
    {
    case MT_G711A:
    case MT_G711U:
    case MT_AAC:
    case MT_G726:
    case MT_ADPCM:
        /* the rate is read from the input side whenever that exists */
        pRateCtxt = gs_pAudioCtxt->pAIILCtxt != NULL ? gs_pAudioCtxt->pAIILCtxt : pCtxt;
        cfg.nSamplingRate = pRateCtxt->ObjDec.aencdevattr.CodecType.g711cfg.SampleRate;
        break;
    default:
        break;
    }
    cfg.ePCMMode = OMX_AUDIO_PCMModeLinear;
    eError = OMX_SetParameter(pCtxt->ObjDec.hDecComp, OMX_IndexParamAudioPcm, &cfg);
    if (eError != OMX_ErrorNone)
        MI_RETURN(eError)
    gs_pAudioCtxt->aoReSample = FALSE;
    return MI_RET_SUCCESS;
}

MI_RET MI_AO_SetTrackMode(AUDIO_DEV AudioDevId, AudioSoundMode_e enTrackMode)
{
    ILClientCtxt *pCtxt;
    OMX_ERRORTYPE eError;
    OMX_AUDIO_PARAM_PCMMODETYPE cfg;

    if (!_IsAoReady())
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_SetTrackMode failed, AO context NULL.\n");
        return MI_RET_DEVICE_NOT_EXIST;
    }
    pCtxt = gs_pAudioCtxt->pAOILCtxt;
    if (pCtxt->ObjSink.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_SetTrackMode failed, device not enabled. AudioDevId:%d\n", AudioDevId);
        return MI_RET_BAD_PARAMETER;
    }
    LOG_DEBUG(DBG_MODULE_AO, "MI_AO_SetTrackMode. \n");
    eError = _GetPcm(pCtxt->ObjSink.hSinkComp, 0, &cfg);
    if (eError != OMX_ErrorNone)
        MI_RETURN(eError)
    cfg.nChannels = enTrackMode == AUDIO_SOUND_MODE_MONO ? 1 : 2;
    eError = OMX_SetParameter(pCtxt->ObjSink.hSinkComp, OMX_IndexParamAudioPcm, &cfg);
    MI_RETURN(eError)
}

MI_RET MI_AO_GetTrackMode(AUDIO_DEV AudioDevId, AudioSoundMode_e *penTrackMode)
{
    ILClientCtxt *pCtxt;
    OMX_ERRORTYPE eError;
    OMX_AUDIO_PARAM_PCMMODETYPE cfg;

    if (!_IsAoReady())
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_GetTrackMode failed, AO context NULL.\n");
        return MI_RET_DEVICE_NOT_EXIST;
    }
    pCtxt = gs_pAudioCtxt->pAOILCtxt;
    if (pCtxt->ObjSink.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_GetTrackMode failed, device not enabled. AudioDevId:%d\n", AudioDevId);
        return MI_RET_BAD_PARAMETER;
    }
    if (penTrackMode == NULL)
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_GetTrackMode failed, penTrackMode is NULL.\n");
        return MI_RET_BAD_PARAMETER;
    }
    LOG_DEBUG(DBG_MODULE_AO, "MI_AO_GetTrackMode. \n");
    eError = _GetPcm(pCtxt->ObjSink.hSinkComp, 0, &cfg);
    if (eError != OMX_ErrorNone)
        MI_RETURN(eError)
    if (cfg.nChannels == 1)
        *penTrackMode = AUDIO_SOUND_MODE_MONO;
    else if (cfg.nChannels == 2)
        *penTrackMode = AUDIO_SOUND_MODE_STEREO;
    return MI_RET_SUCCESS;
}

MI_RET MI_AO_SetVolume(AUDIO_DEV AudioDevId, S32 sVolume)
{
    OMX_ERRORTYPE eError;
    ILClientCtxt *pCtxt;

    pthread_mutex_lock(&ao_mutex);
    if (!_IsAoReady())
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_SetVolume failed, AO context NULL.\n");
        UNLOCK_RETURN(&ao_mutex, MI_RET_DEVICE_NOT_EXIST);
    }
    pCtxt = gs_pAudioCtxt->pAOILCtxt;
    if (pCtxt->ObjSink.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_SetVolume check ID failed.AudioDevId:%d\n", AudioDevId);
        UNLOCK_RETURN(&ao_mutex, MI_RET_BAD_PARAMETER);
    }
    LOG_DEBUG(DBG_MODULE_AO, "%s.\n", __func__);
    eError = _SetVolume(pCtxt->ObjSink.hSinkComp, sVolume);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_SetVolume failed, OMXIL error:%s.\n", OmxErrorToString(eError));
        UNLOCK_RETURN_OMX(&ao_mutex, eError);
    }
    UNLOCK_RETURN(&ao_mutex, MI_RET_SUCCESS);
}

MI_RET MI_AO_GetVolume(AUDIO_DEV AudioDevId, S32 *sVolume)
{
    OMX_ERRORTYPE eError;
    ILClientCtxt *pCtxt;

    pthread_mutex_lock(&ao_mutex);
    if (!_IsAoReady())
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_GetVolume failed, AO context NULL.\n");
        UNLOCK_RETURN(&ao_mutex, MI_RET_DEVICE_NOT_EXIST);
    }
    pCtxt = gs_pAudioCtxt->pAOILCtxt;
    if (pCtxt->ObjSink.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AO, "%s check failed.AudioDevId:%d\n", __func__, AudioDevId);
        UNLOCK_RETURN(&ao_mutex, MI_RET_BAD_PARAMETER);
    }
    if (sVolume == NULL)
    {
        LOG_ERROR(DBG_MODULE_AO, "%s failed, sVolume is NULL.\n", __func__);
        UNLOCK_RETURN(&ao_mutex, MI_RET_BAD_PARAMETER);
    }
    LOG_DEBUG(DBG_MODULE_AO, "%s.\n", __func__);
    eError = _GetVolume(pCtxt->ObjSink.hSinkComp, sVolume);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AO, "%s failed, OMXIL error:%s.\n", __func__, OmxErrorToString(eError));
        UNLOCK_RETURN(&ao_mutex, MI_RET_FAIL);
    }
    UNLOCK_RETURN(&ao_mutex, MI_RET_SUCCESS);
}

MI_RET MI_AO_SetMute(AUDIO_DEV AudioDevId, AudioMute_t *ptMute)
{
    ILClientCtxt *pCtxt;
    OMX_ERRORTYPE eError;
    OMX_AUDIO_CONFIG_MUTETYPE tOMXMute;

    pthread_mutex_lock(&ao_mutex);
    if (!_IsAoReady())
    {
        LOG_ERROR(DBG_MODULE_AO, "%s failed, AO context NULL.\n", __func__);
        UNLOCK_RETURN(&ao_mutex, MI_RET_DEVICE_NOT_EXIST);
    }
    pCtxt = gs_pAudioCtxt->pAOILCtxt;
    if (pCtxt->ObjSink.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AO, "%s check ID failed. AudioDevId:%d\n", __func__, AudioDevId);
        UNLOCK_RETURN(&ao_mutex, MI_RET_BAD_PARAMETER);
    }
    if (ptMute == NULL)
    {
        LOG_ERROR(DBG_MODULE_AO, "%s failed, ptMute is NULL.\n", __func__);
        UNLOCK_RETURN(&ao_mutex, MI_RET_BAD_PARAMETER);
    }
    LOG_DEBUG(DBG_MODULE_AO, "%s.\n", __func__);
    eError = _GetMute(pCtxt->ObjSink.hSinkComp, &tOMXMute);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AO, "%s omx failed %s.\n", __func__, OmxErrorToString(eError));
        UNLOCK_RETURN_OMX(&ao_mutex, eError);
    }
    tOMXMute.bMute = ptMute->mute;
    eError = OMX_SetConfig(pCtxt->ObjSink.hSinkComp, OMX_IndexConfigAudioMute, &tOMXMute);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AO, "%s failed, OMXIL error:%s.\n", __func__, OmxErrorToString(eError));
        UNLOCK_RETURN_OMX(&ao_mutex, eError);
    }
    UNLOCK_RETURN(&ao_mutex, MI_RET_SUCCESS);
}

MI_RET MI_AO_GetMute(AUDIO_DEV AudioDevId, AudioMute_t *ptMute)
{
    OMX_ERRORTYPE eError;
    ILClientCtxt *pCtxt;
    OMX_AUDIO_CONFIG_MUTETYPE tOMXMute;

    pthread_mutex_lock(&ao_mutex);
    if (!_IsAoReady())
    {
        LOG_ERROR(DBG_MODULE_AO, "%s failed, AO context NULL.\n", __func__);
        UNLOCK_RETURN(&ao_mutex, MI_RET_DEVICE_NOT_EXIST);
    }
    pCtxt = gs_pAudioCtxt->pAOILCtxt;
    if (pCtxt->ObjSink.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AO, "%s failed, device not enabled. AudioDevId:%d\n", __func__, AudioDevId);
        UNLOCK_RETURN(&ao_mutex, MI_RET_BAD_PARAMETER);
    }
    if (ptMute == NULL)
    {
        LOG_ERROR(DBG_MODULE_AO, "%s failed,ptMute is NULL.\n", __func__);
        UNLOCK_RETURN(&ao_mutex, MI_RET_BAD_PARAMETER);
    }
    LOG_DEBUG(DBG_MODULE_AO, "%s.\n", __func__);
    eError = _GetMute(pCtxt->ObjSink.hSinkComp, &tOMXMute);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AO, "%s failed, OMXIL error:%s.\n", __func__, OmxErrorToString(eError));
        UNLOCK_RETURN(&ao_mutex, MI_RET_FAIL);
    }
    ptMute->mute = tOMXMute.bMute;
    UNLOCK_RETURN(&ao_mutex, MI_RET_SUCCESS);
}

MI_RET MI_AO_PauseChn(AUDIO_DEV AudioDevId, AIO_CHN AoChn)
{
    ILClientCtxt *pCtxt;

    if (!_IsAoReady())
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_PauseChn failed, AO context NULL.\n");
        return MI_RET_DEVICE_NOT_EXIST;
    }
    pCtxt = gs_pAudioCtxt->pAOILCtxt;
    if (pCtxt->ObjSink.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_PauseChn failed, device not enabled. AudioDevId:%d\n", AudioDevId);
        return MI_RET_BAD_PARAMETER;
    }
    if (pCtxt->ObjSink.SINKportcond.chnID != AoChn)
    {
        LOG_ERROR(DBG_MODULE_AO, "Donot have this chn\n");
        return MI_RET_BAD_PARAMETER;
    }
    LOG_DEBUG(DBG_MODULE_AO, "MI_AO_PauseChn AoChn:%d\n", AoChn);
    if (_ChangeFilterPort(AoChn, OMX_CommandPortDisable, 16) != MI_RET_SUCCESS)
    {
        LOG_DEBUG(DBG_MODULE_AO, "MI_AO_PauseChn failed, timeout. \n");
        return MI_RET_TIMEOUT;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_AO_ResumeChn(AUDIO_DEV AudioDevId, AIO_CHN AoChn)
{
    ILClientCtxt *pCtxt;

    if (!_IsAoReady())
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_ResumeChn failed, AO context NULL.\n");
        return MI_RET_DEVICE_NOT_EXIST;
    }
    pCtxt = gs_pAudioCtxt->pAOILCtxt;
    if (pCtxt->ObjSink.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AO, "MI_AO_ResumeChn failed, device not enabled. AudioDevId:%d\n", AudioDevId);
        return MI_RET_BAD_PARAMETER;
    }
    if (pCtxt->ObjSink.SINKportcond.chnID != AoChn)
    {
        LOG_ERROR(DBG_MODULE_AO, "Donot have this chn\n");
        return MI_RET_BAD_PARAMETER;
    }
    LOG_DEBUG(DBG_MODULE_AO, "MI_AO_ResumeChn AoChn:%d\n", AoChn);
    if (_ChangeFilterPort(AoChn, OMX_CommandPortEnable, 32) != MI_RET_SUCCESS)
    {
        LOG_DEBUG(DBG_MODULE_AO, "MI_AO_ResumeChn failed, timeout. \n");
        return MI_RET_TIMEOUT;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_AI_SetChnAttr(AIO_CHN AiChn, const AioChnAttr_t *pstChnParam)
{
    ILClientCtxt *pCtxt;
    PortCond_t tPortCond = { 0 };
    AioDevAttr_t pstAttr;

    CHECK_PARAM(AiChn, 0, AI_CHN_COUNT, MI_RET_BAD_PARAMETER);
    pthread_mutex_lock(&ai_chn_mutex[AiChn]);
    if (!_IsAiReady())
        _MI_Audio_Init(AUDIO_INIT_TYPE_AI);
    if (pstChnParam == NULL)
    {
        LOG_ERROR(DBG_MODULE_AI, "MI_AI_SetChnAttr failed, pstAttr is NULL.\n");
        UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_BAD_PARAMETER);
    }
    if (pstChnParam->chn.chnID < 0 || pstChnParam->chn.chnID >= AI_CHN_COUNT)
    {
        LOG_ERROR(DBG_MODULE_AI, "MI_AI_SetChnAttr failed, bad channel %d.\n", pstChnParam->chn.chnID);
        UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_BAD_PARAMETER);
    }
    pCtxt = gs_pAudioCtxt->pAIILCtxt;
    if (pCtxt->ASPLbEnable == TRUE && pCtxt->ObjSplit.ASPLportcond[AiChn].IsInUse == TRUE)
    {
        LOG_INFO(DBG_MODULE_AI, "AI is running.AiChn%d is right using.line[%d]\n", AiChn, __LINE__);
        UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_BUSY);
    }
    LOG_DEBUG(DBG_MODULE_AI, "MI_AI_SetChnAttr. \n");
    tPortCond.chnID = pstChnParam->chn.chnID;
    tPortCond.mode = pstChnParam->mode;
    tPortCond.bEnable = pstChnParam->bEnable;
    MI_OMXIL_AI_GET_DevAttr(pCtxt, 0, &pstAttr);
    tPortCond.bufferLen = pstAttr.bufferLen;
    MI_OMX_AI_SET_Chn_Attr(pCtxt, &tPortCond);
    _SendChnParam(CMD_AI_SET_ENABLE, tPortCond.chnID, tPortCond.bEnable);
    _SendChnParam(CMD_AI_SET_Mode, tPortCond.chnID, tPortCond.mode);
    UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_SUCCESS);
}

MI_RET MI_AI_GetChnAttr(AIO_CHN AiChn, AioChnAttr_t *pstChnParam)
{
    ILClientCtxt *pCtxt;
    PortCond_t tPortCond;

    tPortCond.bEnable = FALSE;
    tPortCond.mode = TUNNEL_MODE;
    tPortCond.chnID = 0;
    tPortCond.bufferLen = 0;
    tPortCond.IsInUse = FALSE;
    CHECK_PARAM(AiChn, 0, 4, MI_RET_BAD_PARAMETER);
    pthread_mutex_lock(&ai_chn_mutex[AiChn]);
    if (gs_pAudioCtxt == NULL || gs_pAudioCtxt->pAIILCtxt == NULL)
    {
        LOG_ERROR(DBG_MODULE_AI, "AI is not ready.line:[%d]\n", __LINE__);
        pthread_mutex_unlock(&ai_chn_mutex[AiChn]);
        return MI_RET_NOT_READY;
    }
    pCtxt = gs_pAudioCtxt->pAIILCtxt;
    if (pstChnParam == NULL)
    {
        LOG_ERROR(DBG_MODULE_AI, "MI_AI_GetChnAttr failed, pstAttr is NULL.\n");
        pthread_mutex_unlock(&ai_chn_mutex[AiChn]);
        return MI_RET_BAD_PARAMETER;
    }
    LOG_DEBUG(DBG_MODULE_AI, "MI_AI_GetChnAttr. \n");
    pCtxt = gs_pAudioCtxt->pAIILCtxt;
    tPortCond.chnID = AiChn;
    MI_OMX_AI_GET_Chn_Attr(pCtxt, &tPortCond);
    pstChnParam->mode = tPortCond.mode;
    pstChnParam->bEnable = tPortCond.bEnable;
    pthread_mutex_unlock(&ai_chn_mutex[AiChn]);
    return MI_RET_SUCCESS;
}

MI_RET MI_AI_SetDevAttr(AUDIO_DEV AudioDevId, const AioDevAttr_t *pstAttr)
{
    ILClientCtxt *pCtxt;

    pthread_mutex_lock(&ai_mutex);
    if (!_IsAiReady())
        _MI_Audio_Init(AUDIO_INIT_TYPE_AI);
    if (pstAttr == NULL || AudioDevId != 0)
    {
        LOG_ERROR(DBG_MODULE_AI, "MI_AI_SetDevAttr failed, pstAttr is NULL.\n");
        UNLOCK_RETURN(&ai_mutex, MI_RET_BAD_PARAMETER);
    }
    pCtxt = gs_pAudioCtxt->pAIILCtxt;
    if (pCtxt->ASPLbEnable == TRUE)
    {
        LOG_INFO(DBG_MODULE_AI, "AI is running,not support set dev attr.line[%d]\n", __LINE__);
        UNLOCK_RETURN(&ai_mutex, MI_RET_BUSY);
    }
    LOG_DEBUG(DBG_MODULE_AI, "MI_AI_SetDevAttr. \n");
    MI_OMXIL_AI_SET_DevAttr(pCtxt, AudioDevId, pstAttr);
    _SendParam(CMD_AIDEV_SET_DEVID, AudioDevId);
    _SendParam(CMD_AIDEV_SET_oSampleRate, pCtxt->ObjSource.AudioAttr.SampleRate);
    _SendParam(CMD_AIDEV_SET_oBitWidth, pCtxt->ObjSource.AudioAttr.bitWidth);
    _SendParam(CMD_AIDEV_SET_oSoundMode, pCtxt->ObjSource.AudioAttr.soundMode);
    _SendParam(CMD_AIDEV_SET_BufferLen, pCtxt->ObjSource.AudioAttr.bufferLen);
    UNLOCK_RETURN(&ai_mutex, MI_RET_SUCCESS);
}

MI_RET MI_AI_GetDevAttr(AUDIO_DEV AudioDevId, AioDevAttr_t *pstAttr)
{
    pthread_mutex_lock(&ai_mutex);
    if (!_IsAiReady())
    {
        LOG_ERROR(DBG_MODULE_AI, "AI is not ready.line:[%d]\n", __LINE__);
        UNLOCK_RETURN(&ai_mutex, MI_RET_DEVICE_NOT_EXIST);
    }
    if (pstAttr == NULL || AudioDevId != 0)
    {
        LOG_ERROR(DBG_MODULE_AI, "MI_AI_GetDevAttr failed, pstAttr is NULL or DevID:%d error.\n", AudioDevId);
        UNLOCK_RETURN(&ai_mutex, MI_RET_BAD_PARAMETER);
    }
    LOG_DEBUG(DBG_MODULE_AI, "MI_AI_GetDevAttr.\n");
    MI_OMXIL_AI_GET_DevAttr(gs_pAudioCtxt->pAIILCtxt, AudioDevId, pstAttr);
    UNLOCK_RETURN(&ai_mutex, MI_RET_SUCCESS);
}

MI_RET MI_AI_Enable(AUDIO_DEV AudioDevId)
{
    OMX_ERRORTYPE eError;
    MI_RET nRet;

    pthread_mutex_lock(&ai_mutex);
    if (!_IsAiReady())
        _MI_Audio_Init(AUDIO_INIT_TYPE_AI);
    LOG_DEBUG(DBG_MODULE_AI, "MI_AI_Enable. \n");
    if (gs_pAudioCtxt->pAIILCtxt->ASPLbEnable == TRUE)
    {
        LOG_INFO(DBG_MODULE_AI, "AI is already been Enable!!\n");
        gs_pAudioCtxt->call_count++;
        UNLOCK_RETURN(&ai_mutex, MI_RET_FAIL);
    }
    eError = MI_OMXIL_AI_Enable(gs_pAudioCtxt->pAIILCtxt, OMX_TRUE);
    if (eError != OMX_ErrorNone)
    {
        LOG_DEBUG(DBG_MODULE_AI, "MI_AI_Enable failed, OMXIL error:%s.\n", OmxErrorToString(eError));
        UNLOCK_RETURN_OMX(&ai_mutex, eError);
    }
    nRet = _MI_SYS_SyncAVPts();
    if (nRet != MI_RET_SUCCESS)
    {
        LOG_ERROR(DBG_MODULE_AI, "AVPts failed %d.line:%d\n", nRet, __LINE__);
        UNLOCK_RETURN_OMX(&ai_mutex, nRet);
    }
    gs_pAudioCtxt->pAIILCtxt->ObjSource.AudioDevId = AudioDevId;
    gs_pAudioCtxt->call_count = 1;
    UNLOCK_RETURN(&ai_mutex, MI_RET_SUCCESS);
}

MI_RET MI_AI_Disable(AUDIO_DEV AudioDevId)
{
    ILClientCtxt *pCtxt;
    OMX_ERRORTYPE eError;

    pthread_mutex_lock(&ai_mutex);
    if (!_IsAiReady())
    {
        LOG_ERROR(DBG_MODULE_AI, "MI_AI_Disable failed, AI context NULL.\n");
        UNLOCK_RETURN(&ai_mutex, MI_RET_DEVICE_NOT_EXIST);
    }
    gs_pAudioCtxt->call_count--;
    if (gs_pAudioCtxt->call_count != 0)
    {
        LOG_INFO(DBG_MODULE_AI, "audio still has working Channel:%d!!\n", gs_pAudioCtxt->call_count);
        UNLOCK_RETURN(&ai_mutex, MI_RET_SUCCESS);
    }
    pCtxt = gs_pAudioCtxt->pAIILCtxt;
    if (pCtxt->ObjSource.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AI, "MI_AI_Disable failed, device not enabled. AudioDevId:%d\n", AudioDevId);
        UNLOCK_RETURN(&ai_mutex, MI_RET_BAD_PARAMETER);
    }
    LOG_DEBUG(DBG_MODULE_AI, "MI_AI_Disable. gs_pAudioCtxt:%p, pAIILCtxt:%p \n", gs_pAudioCtxt, pCtxt);
    gs_pAudioCtxt->bStop = TRUE;
    eError = MI_OMXIL_AI_Disable(pCtxt);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "MI_AI_Disable failed, OMXIL error:%s.\n", OmxErrorToString(eError));
        UNLOCK_RETURN(&ai_mutex, MI_RET_FAIL);
    }
    pCtxt->ASPLbEnable = FALSE;
    _MI_Audio_DeInit(AUDIO_INIT_TYPE_AI);
    UNLOCK_RETURN(&ai_mutex, MI_RET_SUCCESS);
}

MI_RET MI_AI_EnableChn(AUDIO_DEV AudioDevId, AIO_CHN AiChn)
{
    OMX_ERRORTYPE eError;
    ILClientCtxt *pCtxt;
    PortCond_t *pPort;

    CHECK_PARAM(AiChn, 0, AI_CHN_COUNT, MI_RET_BAD_PARAMETER);
    CHECK_PARAM(AudioDevId, 0, 1, MI_RET_BAD_PARAMETER);
    pthread_mutex_lock(&ai_chn_mutex[AiChn]);
    if (!_IsAiReady())
    {
        LOG_ERROR(DBG_MODULE_AI, "MI_AI_EnableChn failed, AI context NULL.\n");
        UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_DEVICE_NOT_EXIST);
    }
    pCtxt = gs_pAudioCtxt->pAIILCtxt;
    pPort = &pCtxt->ObjSplit.ASPLportcond[AiChn];
    if (pPort->IsInUse == TRUE)
    {
        LOG_INFO(DBG_MODULE_AI, "Aichn%d is using.line:%d\n", AiChn, __LINE__);
        UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_BUSY);
    }
    if (pCtxt->ObjSource.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AI, "MI_AI_EnableChn failed, device not enabled. AudioDevId:%d\n", AudioDevId);
        UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_BAD_PARAMETER);
    }
    if (pPort->mode == USER_MODE)
    {
        eError = MI_OMXIL_AI_Enable_Chn(pCtxt, AiChn, pPort->bEnable, USER_MODE);
        if (eError != OMX_ErrorNone)
        {
            LOG_ERROR(DBG_MODULE_AI, "in %s,Enable chn[%d] failed,error:[%s],line[%d]....\n", __func__, AiChn, OmxErrorToString(eError), __LINE__);
            UNLOCK_RETURN_OMX(&ai_chn_mutex[AiChn], eError);
        }
    }
    pPort->IsInUse = TRUE;
    eError = MI_OMXIL_CreatePIPE(pCtxt, AiChn, MI_OMXIL_PIPE_AI);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "AI,MI_OMXIL_CreatePIPE failed,error:%s.\n", OmxErrorToString(eError));
        UNLOCK_RETURN_OMX(&ai_chn_mutex[AiChn], eError);
    }
    UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_SUCCESS);
}

MI_RET MI_AI_DisableChn(AUDIO_DEV AudioDevId, AIO_CHN AiChn)
{
    ILClientCtxt *pCtxt;
    PortCond_t *pPort;
    OMX_ERRORTYPE eError;

    CHECK_PARAM(AiChn, 0, AI_CHN_COUNT, MI_RET_BAD_PARAMETER);
    CHECK_PARAM(AudioDevId, 0, 1, MI_RET_BAD_PARAMETER);
    pthread_mutex_lock(&ai_chn_mutex[AiChn]);
    if (!_IsAiReady())
    {
        LOG_ERROR(DBG_MODULE_AI, "gs_pAudioCtxt or gs_pAudioCtxt->pAIILCtxt is null.line:%d\n", __LINE__);
        UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_DEVICE_NOT_EXIST);
    }
    pCtxt = gs_pAudioCtxt->pAIILCtxt;
    pPort = &pCtxt->ObjSplit.ASPLportcond[AiChn];
    if (pCtxt->ObjSource.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AI, "MI_AI_DisableChn failed, device not enabled. AudioDevId:%d\n", AudioDevId);
        UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_BAD_PARAMETER);
    }
    if (pPort->chnID != AiChn)
    {
        LOG_ERROR(DBG_MODULE_AI, "MI_AI_DisableChn failed, chnID not enabled. chnID:%d\n", AiChn);
        UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_BAD_PARAMETER);
    }
    eError = MI_OMXIL_AI_Disable_Chn(pCtxt, AiChn, OMX_FALSE, USER_MODE);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "MI_AI_DisableChn failed, OMXIL error:%s.\n", OmxErrorToString(eError));
        UNLOCK_RETURN_OMX(&ai_chn_mutex[AiChn], eError);
    }
    eError = MI_OMXIL_DestroyPIPE(pCtxt, AiChn, MI_OMXIL_PIPE_AI);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "AI,MI_OMXIL_DestroyPIPE failed,error:%d.\n", eError);
        UNLOCK_RETURN_OMX(&ai_chn_mutex[AiChn], eError);
    }
    pPort->chnID = INVALID_ID;
    pPort->mode = INVALID_MODE;
    pPort->bEnable = FALSE;
    pPort->IsInUse = FALSE;
    UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_SUCCESS);
}

MI_RET MI_AI_EnableReSmp(AUDIO_DEV AudioDevId, AIO_CHN AiChn, AudioSampleRate_e enOutSampleRate)
{
    OMX_ERRORTYPE eError;
    ILClientCtxt *pCtxt;

    CHECK_PARAM(AiChn, 0, AI_CHN_COUNT, MI_RET_BAD_PARAMETER);
    pthread_mutex_lock(&ai_chn_mutex[AiChn]);
    if (!_IsAiReady())
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, AI context NULL.\n", __func__);
        UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_DEVICE_NOT_EXIST);
    }
    pCtxt = gs_pAudioCtxt->pAIILCtxt;
    if (pCtxt->ObjSource.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s check ID failed. AudioDevId:%d\n", __func__, AudioDevId);
        UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_BAD_PARAMETER);
    }
    if (AiChn != pCtxt->ObjSplit.ASPLportcond[AiChn].chnID)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s Do not have this chn:%d\n", __func__, AiChn);
        UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_BAD_PARAMETER);
    }
    LOG_DEBUG(DBG_MODULE_AI, "MI_AI_EnableReSmp AiChn:%d\n", AiChn);
    gs_pAudioCtxt->aiOutSampleRate = enOutSampleRate;
    gs_pAudioCtxt->aiReSample = TRUE;
    eError = _SetFilterRate(&pCtxt->ObjFilter[AiChn], enOutSampleRate, TRUE, __func__);
    UNLOCK_RETURN_OMX(&ai_chn_mutex[AiChn], eError);
}

MI_RET MI_AI_DisableReSmp(AUDIO_DEV AudioDevId, AIO_CHN AiChn)
{
    OMX_ERRORTYPE eError;
    ILClientCtxt *pCtxt;
    FilterComp_t *pFilter;

    CHECK_PARAM(AiChn, 0, AI_CHN_COUNT, MI_RET_BAD_PARAMETER);
    pthread_mutex_lock(&ai_chn_mutex[AiChn]);
    if (!_IsAiReady())
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, AI context NULL.\n", __func__);
        UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_DEVICE_NOT_EXIST);
    }
    pCtxt = gs_pAudioCtxt->pAIILCtxt;
    if (pCtxt->ObjSource.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, device not enabled. AudioDevId:%d\n", __func__, AudioDevId);
        UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_BAD_PARAMETER);
    }
    if (AiChn != pCtxt->ObjSplit.ASPLportcond[AiChn].chnID)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s Donot have this chn:%d\n", __func__, AiChn);
        UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_BAD_PARAMETER);
    }
    LOG_DEBUG(DBG_MODULE_AI, "%s AiChn:%d\n", __func__, AiChn);
    pFilter = &pCtxt->ObjFilter[AiChn];
    /* the rate is the first member of the settings of every codec */
    eError = _SetFilterRate(pFilter, pFilter->aencdevattr.CodecType.g711cfg.SampleRate, FALSE, __func__);
    if (eError != OMX_ErrorNone)
        UNLOCK_RETURN_OMX(&ai_chn_mutex[AiChn], eError);
    gs_pAudioCtxt->aiReSample = FALSE;
    UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_SUCCESS);
}

MI_RET MI_AI_SetVolume(AUDIO_DEV AudioDevId, S32 sVolume)
{
    OMX_ERRORTYPE eError;
    ILClientCtxt *pCtxt;

    pthread_mutex_lock(&ai_mutex);
    if (!_IsAiReady())
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, AO context NULL.\n", __func__);
        UNLOCK_RETURN(&ai_mutex, MI_RET_DEVICE_NOT_EXIST);
    }
    pCtxt = gs_pAudioCtxt->pAIILCtxt;
    if (pCtxt->ObjSource.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, device not enabled. AudioDevId:%d\n", __func__, AudioDevId);
        UNLOCK_RETURN(&ai_mutex, MI_RET_BAD_PARAMETER);
    }
    LOG_DEBUG(DBG_MODULE_AI, "%s.\n", __func__);
    eError = _SetVolume(pCtxt->ObjSource.hSourceComp, sVolume);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, OMXIL error:%s.\n", __func__, OmxErrorToString(eError));
        UNLOCK_RETURN_OMX(&ai_mutex, eError);
    }
    UNLOCK_RETURN(&ai_mutex, MI_RET_SUCCESS);
}

MI_RET MI_AI_GetVolume(AUDIO_DEV AudioDevId, S32 *sVolume)
{
    OMX_ERRORTYPE eError;
    ILClientCtxt *pCtxt;

    pthread_mutex_lock(&ai_mutex);
    if (!_IsAiReady())
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, AO context NULL.\n", __func__);
        UNLOCK_RETURN(&ai_mutex, MI_RET_DEVICE_NOT_EXIST);
    }
    pCtxt = gs_pAudioCtxt->pAIILCtxt;
    if (pCtxt->ObjSource.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, device not enabled. AudioDevId:%d\n", __func__, AudioDevId);
        UNLOCK_RETURN(&ai_mutex, MI_RET_BAD_PARAMETER);
    }
    if (sVolume == NULL)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, sVolume is NULL.\n", __func__);
        UNLOCK_RETURN(&ai_mutex, MI_RET_BAD_PARAMETER);
    }
    LOG_DEBUG(DBG_MODULE_AI, "%s.\n", __func__);
    eError = _GetVolume(pCtxt->ObjSource.hSourceComp, sVolume);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, OMXIL error:%d.\n", __func__, eError);
        UNLOCK_RETURN_OMX(&ai_mutex, eError);
    }
    UNLOCK_RETURN(&ai_mutex, MI_RET_SUCCESS);
}

MI_RET MI_AI_SetMute(AUDIO_DEV AudioDevId, AudioMute_t *ptMute)
{
    ILClientCtxt *pCtxt;
    OMX_ERRORTYPE eError;
    OMX_AUDIO_CONFIG_MUTETYPE tOMXMute;

    pthread_mutex_lock(&ai_mutex);
    if (!_IsAiReady())
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, AI context NULL.\n", __func__);
        UNLOCK_RETURN(&ai_mutex, MI_RET_DEVICE_NOT_EXIST);
    }
    pCtxt = gs_pAudioCtxt->pAIILCtxt;
    if (pCtxt->ObjSource.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s check ID failed. AudioDevId:%d\n", __func__, AudioDevId);
        UNLOCK_RETURN(&ai_mutex, MI_RET_BAD_PARAMETER);
    }
    if (ptMute == NULL)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, ptMute is NULL.\n", __func__);
        UNLOCK_RETURN(&ai_mutex, MI_RET_BAD_PARAMETER);
    }
    LOG_DEBUG(DBG_MODULE_AI, "%s.\n", __func__);
    eError = _GetMute(pCtxt->ObjSource.hSourceComp, &tOMXMute);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s omx failed %s.\n", __func__, OmxErrorToString(eError));
        UNLOCK_RETURN_OMX(&ai_mutex, eError);
    }
    tOMXMute.bMute = ptMute->mute;
    eError = OMX_SetConfig(pCtxt->ObjSource.hSourceComp, OMX_IndexConfigAudioMute, &tOMXMute);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, OMXIL error:%s.\n", __func__, OmxErrorToString(eError));
        UNLOCK_RETURN_OMX(&ai_mutex, eError);
    }
    UNLOCK_RETURN(&ai_mutex, MI_RET_SUCCESS);
}

MI_RET MI_AI_GetMute(AUDIO_DEV AudioDevId, AudioMute_t *ptMute)
{
    OMX_ERRORTYPE eError;
    ILClientCtxt *pCtxt;
    OMX_AUDIO_CONFIG_MUTETYPE tOMXMute;

    pthread_mutex_lock(&ai_mutex);
    if (!_IsAiReady())
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, AI context NULL.\n", __func__);
        UNLOCK_RETURN(&ai_mutex, MI_RET_DEVICE_NOT_EXIST);
    }
    pCtxt = gs_pAudioCtxt->pAIILCtxt;
    if (pCtxt->ObjSource.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s check ID failed. AudioDevId:%d\n", __func__, AudioDevId);
        UNLOCK_RETURN(&ai_mutex, MI_RET_BAD_PARAMETER);
    }
    if (ptMute == NULL)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, ptMute is NULL.\n", __func__);
        UNLOCK_RETURN(&ai_mutex, MI_RET_BAD_PARAMETER);
    }
    LOG_DEBUG(DBG_MODULE_AI, "%s.\n", __func__);
    eError = _GetMute(pCtxt->ObjSource.hSourceComp, &tOMXMute);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s omx failed %s.\n", __func__, OmxErrorToString(eError));
        UNLOCK_RETURN_OMX(&ai_mutex, eError);
    }
    ptMute->mute = tOMXMute.bMute;
    UNLOCK_RETURN(&ai_mutex, MI_RET_SUCCESS);
}

MI_RET MI_AI_GetFd(AIO_CHN AiChn)
{
    S32 fd;

    CHECK_PARAM(AiChn, 0, 4, MI_RET_BAD_PARAMETER);
    pthread_mutex_lock(&ai_mutex);
    if (gs_pAudioCtxt == NULL || gs_pAudioCtxt->pAIILCtxt == NULL)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, AI context NULL.\n", __func__);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_DEVICE_NOT_EXIST;
    }
    fd = MI_OMXIL_AI_GetFD(gs_pAudioCtxt->pAIILCtxt, AiChn);
    if (fd == MI_RET_FAIL)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed.\n", __func__);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_FAIL;
    }
    pthread_mutex_unlock(&ai_mutex);
    return fd;
}

MI_RET MI_AI_StartFrame(AUDIO_DEV AudioDevId, AIO_CHN AiChn)
{
    ILClientCtxt *pCtxt;
    OMX_ERRORTYPE eError;

    CHECK_PARAM(AiChn, 0, AI_CHN_COUNT, MI_RET_BAD_PARAMETER);
    pthread_mutex_lock(&ai_chn_mutex[AiChn]);
    if (!_IsAiReady())
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, AI context NULL.\n", __func__);
        UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_DEVICE_NOT_EXIST);
    }
    pCtxt = gs_pAudioCtxt->pAIILCtxt;
    if (pCtxt->ObjSplit.ASPLportcond[AiChn].chnID != AiChn)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s check chn failed. AiChn:%d\n", __func__, AiChn);
        UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_BAD_PARAMETER);
    }
    if (pCtxt->ObjSource.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s check ID failed. AudioDevId:%d\n", __func__, AudioDevId);
        UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_BAD_PARAMETER);
    }
    eError = MI_OMXIL_AI_StartStream(pCtxt, AiChn);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, OMXIL error:%s.\n", __func__, OmxErrorToString(eError));
        UNLOCK_RETURN_OMX(&ai_chn_mutex[AiChn], eError);
    }
    _SendChnParam(CMD_AI_SET_IsUsed, AiChn, TRUE);
    UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_SUCCESS);
}

/* after success the channel stays locked until MI_AI_ReleaseFrame */
MI_RET MI_AI_GetFrame(AUDIO_DEV AudioDevId, AIO_CHN AiChn, AudioFrame_t *pFrame, S32 sMilliSec)
{
    OMX_ERRORTYPE eError;
    ILClientCtxt *pCtxt;
    S32 i;
    S32 pipeChar = 0;
    EncStream tPcmframe;

    memset(&tPcmframe, 0, sizeof(tPcmframe));
    CHECK_PARAM(AiChn, 0, AI_CHN_COUNT, MI_RET_BAD_PARAMETER);
    pthread_mutex_lock(&ai_chn_mutex[AiChn]);
    if (!_IsAiReady())
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, AI context NULL.\n", __func__);
        UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_DEVICE_NOT_EXIST);
    }
    pCtxt = gs_pAudioCtxt->pAIILCtxt;
    if (pCtxt->ObjSplit.ASPLportcond[AiChn].chnID != AiChn)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, channel not enabled. AiChn:%d\n", __func__, AiChn);
        UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_BAD_PARAMETER);
    }
    if (pCtxt->ObjSource.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AI, "MI_AI_GetFrame failed, device not enabled. AudioDevId:%d\n", AudioDevId);
        UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_BAD_PARAMETER);
    }
    if (pFrame == NULL)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s pFrame is null.\n", __func__);
        UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_BAD_PARAMETER);
    }
    memset(pFrame, 0, sizeof(*pFrame));
    eError = MI_OMXIL_AI_GetFrame(pCtxt, AiChn, &tPcmframe, sMilliSec);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed,error:%s.line[%d].\n", __func__, OmxErrorToString(eError), __LINE__);
        UNLOCK_RETURN_OMX(&ai_chn_mutex[AiChn], eError);
    }
    pFrame->soundMode = pCtxt->ObjSource.AudioAttr.soundMode;
    pFrame->bitWidth = pCtxt->ObjSource.AudioAttr.bitWidth;
    pFrame->bufAddr = tPcmframe.pStream->pBuffer;
    pFrame->privateData = tPcmframe.pStream;
    pFrame->bufLen = tPcmframe.BufLen;
    pFrame->timeStamp = tPcmframe.TimeStamp;
    for (i = 0; i < 3; i++)
    {
        MI_OMXIL_Audio_ReadPipe(MI_OMXIL_PIPE_AI, pCtxt, AiChn, &pipeChar, sizeof(pipeChar));
        if (tPcmframe.pStream == (OMX_BUFFERHEADERTYPE *)pipeChar)
            break;
        usleep(5000);
    }
    _AddChnCount(CMD_AI_SET_UserGet, AiChn);
    return MI_RET_SUCCESS;
}

MI_RET MI_AI_ReleaseFrame(AUDIO_DEV AudioDevId, AIO_CHN AiChn, AudioFrame_t *pstFrm)
{
    OMX_ERRORTYPE eError;
    OMX_BUFFERHEADERTYPE *pStream;
    ILClientCtxt *pCtxt;
    EncStream tPcmStream;

    memset(&tPcmStream, 0, sizeof(tPcmStream));
    if (AiChn < 0 || AiChn >= AI_CHN_COUNT)
    {
        LOG_ERROR(DBG_MODULE_AI, "in %s,Aichn[%d] bad parameter.", __func__, AiChn);
        return MI_RET_BAD_PARAMETER;
    }
    if (!_IsAiReady())
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, AI context NULL.\n", __func__);
        UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_DEVICE_NOT_EXIST);
    }
    pCtxt = gs_pAudioCtxt->pAIILCtxt;
    if (AiChn != pCtxt->ObjSplit.ASPLportcond[AiChn].chnID)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, channel not enabled. AiChn:%d\n", __func__, AiChn);
        UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_BAD_PARAMETER);
    }
    if (pCtxt->ObjSource.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, device not enabled. AudioDevId:%d\n", __func__, AudioDevId);
        UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_BAD_PARAMETER);
    }
    if (pstFrm == NULL || pstFrm->privateData == NULL)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s NULL == pstFrm\n", __func__);
        UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_BAD_PARAMETER);
    }
    pStream = pstFrm->privateData;
    pStream->nFilledLen = 0;
    pStream->pBuffer = pstFrm->bufAddr;
    tPcmStream.pStream = pStream;
    tPcmStream.TimeStamp = pstFrm->timeStamp;
    tPcmStream.BufLen = pstFrm->bufLen;
    eError = MI_OMXIL_AI_ReleaseStream(pCtxt->ObjSplit.hSplitComp, &tPcmStream);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s error:%s,line:%d.\n", __func__, OmxErrorToString(eError), __LINE__);
        UNLOCK_RETURN_OMX(&ai_chn_mutex[AiChn], eError);
    }
    _AddChnCount(CMD_AI_SET_UserRls, AiChn);
    _AddChnCount(CMD_AI_SET_SendOmx, AiChn);
    UNLOCK_RETURN(&ai_chn_mutex[AiChn], MI_RET_SUCCESS);
}

MI_RET MI_AI_EnableAEC(AUDIO_DEV AudioDevId)
{
    ILClientCtxt *pCtxtAI;
    OMX_ERRORTYPE eError;

    pthread_mutex_lock(&ai_mutex);
    if (gs_pAudioCtxt == NULL || gs_pAudioCtxt->pAIILCtxt == NULL)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, AI context NULL.\n", __func__);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_DEVICE_NOT_EXIST;
    }
    pCtxtAI = gs_pAudioCtxt->pAIILCtxt;
    if (pCtxtAI->ObjSource.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, device not enabled. AudioDevId:%d\n", __func__, AudioDevId);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    if (pCtxtAI->ObjSource.AudioAttr.SampleRate != AUDIO_SAMPLE_RATE_16000 && pCtxtAI->ObjSource.AudioAttr.SampleRate != AUDIO_SAMPLE_RATE_8000)
    {
        LOG_ERROR(DBG_MODULE_AI, "MI_AI_EnableAEC failed,AEC only support 8/16khz\n");
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    eError = MI_OMXIL_AI_EnableAec(pCtxtAI, gs_pAudioCtxt->pAOILCtxt, TRUE);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, OMXIL error:%d.\n", __func__, eError);
        pthread_mutex_unlock(&ai_mutex);
        MI_RETURN(eError)
    }
    pthread_mutex_unlock(&ai_mutex);
    return MI_RET_SUCCESS;
}

MI_RET MI_AI_DisableAEC(AUDIO_DEV AudioDevId)
{
    ILClientCtxt *pCtxtAI;
    OMX_ERRORTYPE eError;

    pthread_mutex_lock(&ai_mutex);
    if (gs_pAudioCtxt == NULL || gs_pAudioCtxt->pAIILCtxt == NULL)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, AI context NULL.\n", __func__);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_DEVICE_NOT_EXIST;
    }
    pCtxtAI = gs_pAudioCtxt->pAIILCtxt;
    if (pCtxtAI->ObjSource.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s check ID failed.AudioDevId:%d\n", __func__, AudioDevId);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    eError = MI_OMXIL_AI_EnableAec(pCtxtAI, NULL, FALSE);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, OMXIL error:%s.\n", __func__, OmxErrorToString(eError));
        pthread_mutex_unlock(&ai_mutex);
        MI_RETURN(eError)
    }
    pthread_mutex_unlock(&ai_mutex);
    return MI_RET_SUCCESS;
}

MI_RET MI_AI_EnableANR(AUDIO_DEV AudioDevId)
{
    ILClientCtxt *pCtxt;
    OMX_ERRORTYPE eError;

    pthread_mutex_lock(&ai_mutex);
    if (gs_pAudioCtxt == NULL || gs_pAudioCtxt->pAIILCtxt == NULL)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, AI context NULL.\n", __func__);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_DEVICE_NOT_EXIST;
    }
    pCtxt = gs_pAudioCtxt->pAIILCtxt;
    if (pCtxt->ObjSource.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s check ID failed. AudioDevId:%d\n", __func__, AudioDevId);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    if (pCtxt->ObjSource.AudioAttr.SampleRate != AUDIO_SAMPLE_RATE_16000 && pCtxt->ObjSource.AudioAttr.SampleRate != AUDIO_SAMPLE_RATE_8000)
    {
        LOG_ERROR(DBG_MODULE_AI, "MI_AI_EnableANR failed,ANR only support 8/16khz\n");
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    eError = MI_OMXIL_AI_EnableANR(pCtxt, TRUE);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, OMXIL error:%s.\n", __func__, OmxErrorToString(eError));
        pthread_mutex_unlock(&ai_mutex);
        MI_RETURN(eError)
    }
    pthread_mutex_unlock(&ai_mutex);
    return MI_RET_SUCCESS;
}

MI_RET MI_AI_DisableANR(AUDIO_DEV AudioDevId)
{
    ILClientCtxt *pCtxt;
    OMX_ERRORTYPE eError;

    pthread_mutex_lock(&ai_mutex);
    if (gs_pAudioCtxt == NULL || gs_pAudioCtxt->pAIILCtxt == NULL)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, AI context NULL.\n", __func__);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_DEVICE_NOT_EXIST;
    }
    pCtxt = gs_pAudioCtxt->pAIILCtxt;
    if (pCtxt->ObjSource.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s check ID failed. AudioDevId:%d\n", __func__, AudioDevId);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    eError = MI_OMXIL_AI_EnableANR(pCtxt, FALSE);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, OMXIL error:%s.\n", __func__, OmxErrorToString(eError));
        pthread_mutex_unlock(&ai_mutex);
        MI_RETURN(eError)
    }
    pthread_mutex_unlock(&ai_mutex);
    return MI_RET_SUCCESS;
}

MI_RET MI_AI_EnableAGC(AUDIO_DEV AudioDevId)
{
    ILClientCtxt *pCtxt;
    OMX_ERRORTYPE eError;

    pthread_mutex_lock(&ai_mutex);
    if (gs_pAudioCtxt == NULL || gs_pAudioCtxt->pAIILCtxt == NULL)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, AI context NULL.\n", __func__);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_DEVICE_NOT_EXIST;
    }
    pCtxt = gs_pAudioCtxt->pAIILCtxt;
    if (pCtxt->ObjSource.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s check ID failed. AudioDevId:%d\n", __func__, AudioDevId);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    if (pCtxt->ObjSource.AudioAttr.SampleRate != AUDIO_SAMPLE_RATE_16000 && pCtxt->ObjSource.AudioAttr.SampleRate != AUDIO_SAMPLE_RATE_8000)
    {
        LOG_ERROR(DBG_MODULE_AI, "MI_AI_EnableAGC failed,AGC only support 8/16khz\n");
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    eError = MI_OMXIL_AI_EnableAGC(pCtxt, TRUE);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, OMXIL error:%s.\n", __func__, OmxErrorToString(eError));
        pthread_mutex_unlock(&ai_mutex);
        MI_RETURN(eError)
    }
    pthread_mutex_unlock(&ai_mutex);
    return MI_RET_SUCCESS;
}

MI_RET MI_AI_DisableAGC(AUDIO_DEV AudioDevId)
{
    ILClientCtxt *pCtxt;
    OMX_ERRORTYPE eError;

    pthread_mutex_lock(&ai_mutex);
    if (gs_pAudioCtxt == NULL || gs_pAudioCtxt->pAIILCtxt == NULL)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, AI context NULL.\n", __func__);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_DEVICE_NOT_EXIST;
    }
    pCtxt = gs_pAudioCtxt->pAIILCtxt;
    if (pCtxt->ObjSource.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s check ID failed. AudioDevId:%d\n", __func__, AudioDevId);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    eError = MI_OMXIL_AI_EnableAGC(pCtxt, FALSE);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, OMXIL error:%s.\n", __func__, OmxErrorToString(eError));
        pthread_mutex_unlock(&ai_mutex);
        MI_RETURN(eError)
    }
    pthread_mutex_unlock(&ai_mutex);
    return MI_RET_SUCCESS;
}

MI_RET MI_AI_EnableWNR(AUDIO_DEV AudioDevId)
{
    ILClientCtxt *pCtxt;
    OMX_ERRORTYPE eError;

    pthread_mutex_lock(&ai_mutex);
    if (gs_pAudioCtxt == NULL || gs_pAudioCtxt->pAIILCtxt == NULL)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, AI context NULL.\n", __func__);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_DEVICE_NOT_EXIST;
    }
    pCtxt = gs_pAudioCtxt->pAIILCtxt;
    if (pCtxt->ObjSource.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s check ID failed. AudioDevId:%d\n", __func__, AudioDevId);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    if (pCtxt->ObjSource.AudioAttr.SampleRate != AUDIO_SAMPLE_RATE_16000 && pCtxt->ObjSource.AudioAttr.SampleRate != AUDIO_SAMPLE_RATE_8000)
    {
        LOG_ERROR(DBG_MODULE_AI, "MI_AI_EnableWNR failed,WNR only support 8/16khz\n");
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    eError = MI_OMXIL_AI_EnableWNR(pCtxt, TRUE);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, OMXIL error:%s.\n", __func__, OmxErrorToString(eError));
        pthread_mutex_unlock(&ai_mutex);
        MI_RETURN(eError)
    }
    pthread_mutex_unlock(&ai_mutex);
    return MI_RET_SUCCESS;
}

MI_RET MI_AI_DisableWNR(AUDIO_DEV AudioDevId)
{
    ILClientCtxt *pCtxt;
    OMX_ERRORTYPE eError;

    pthread_mutex_lock(&ai_mutex);
    if (gs_pAudioCtxt == NULL || gs_pAudioCtxt->pAIILCtxt == NULL)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, AI context NULL.\n", __func__);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_DEVICE_NOT_EXIST;
    }
    pCtxt = gs_pAudioCtxt->pAIILCtxt;
    if (pCtxt->ObjSource.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s check ID failed. AudioDevId:%d\n", __func__, AudioDevId);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    eError = MI_OMXIL_AI_EnableWNR(pCtxt, FALSE);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, OMXIL error:%s.\n", __func__, OmxErrorToString(eError));
        pthread_mutex_unlock(&ai_mutex);
        MI_RETURN(eError)
    }
    pthread_mutex_unlock(&ai_mutex);
    return MI_RET_SUCCESS;
}

MI_RET MI_AI_EnableEQ(AUDIO_DEV AudioDevId)
{
    ILClientCtxt *pCtxt;
    OMX_ERRORTYPE eError;

    pthread_mutex_lock(&ai_mutex);
    if (gs_pAudioCtxt == NULL || gs_pAudioCtxt->pAIILCtxt == NULL)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, AI context NULL.\n", __func__);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_DEVICE_NOT_EXIST;
    }
    pCtxt = gs_pAudioCtxt->pAIILCtxt;
    if (pCtxt->ObjSource.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s check ID failed. AudioDevId:%d\n", __func__, AudioDevId);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    if (pCtxt->ObjSource.AudioAttr.SampleRate != AUDIO_SAMPLE_RATE_16000 && pCtxt->ObjSource.AudioAttr.SampleRate != AUDIO_SAMPLE_RATE_8000)
    {
        LOG_ERROR(DBG_MODULE_AI, "MI_AI_EnableEQ failed,WNR only support 8/16khz\n");
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    eError = MI_OMXIL_AI_EnableEQ(pCtxt, TRUE);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, OMXIL error:%s.\n", __func__, OmxErrorToString(eError));
        pthread_mutex_unlock(&ai_mutex);
        MI_RETURN(eError)
    }
    pthread_mutex_unlock(&ai_mutex);
    return MI_RET_SUCCESS;
}

MI_RET MI_AI_DisableEQ(AUDIO_DEV AudioDevId)
{
    ILClientCtxt *pCtxt;
    OMX_ERRORTYPE eError;

    pthread_mutex_lock(&ai_mutex);
    if (gs_pAudioCtxt == NULL || gs_pAudioCtxt->pAIILCtxt == NULL)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, AI context NULL.\n", __func__);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_DEVICE_NOT_EXIST;
    }
    pCtxt = gs_pAudioCtxt->pAIILCtxt;
    if (pCtxt->ObjSource.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s check ID failed. AudioDevId:%d\n", __func__, AudioDevId);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    eError = MI_OMXIL_AI_EnableEQ(pCtxt, FALSE);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, OMXIL error:%s.\n", __func__, OmxErrorToString(eError));
        pthread_mutex_unlock(&ai_mutex);
        MI_RETURN(eError)
    }
    pthread_mutex_unlock(&ai_mutex);
    return MI_RET_SUCCESS;
}

MI_RET MI_AI_SetVqeAttr(AUDIO_DEV AudioDevId, AI_VQE_CONFIG *pVqeConfig)
{
    ILClientCtxt *pCtxt;
    OMX_ERRORTYPE eError;

    pthread_mutex_lock(&ai_mutex);
    if (pVqeConfig == NULL)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s,pointer NULL.", __func__);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    if (gs_pAudioCtxt == NULL || gs_pAudioCtxt->pAIILCtxt == NULL)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, AI context NULL.\n", __func__);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_DEVICE_NOT_EXIST;
    }
    pCtxt = gs_pAudioCtxt->pAIILCtxt;
    if (pCtxt->ObjSource.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s check ID failed. AudioDevId:%d\n", __func__, AudioDevId);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    if ((U16)(pVqeConfig->AgcCfg.AgcGain + 0x50U) >= 81)
    {
        LOG_ERROR(DBG_MODULE_AI, "AGC gain is out of range.support [-80 ~ 0].\n");
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    if (pVqeConfig->AnrCfg.nLevel >= 31)
    {
        LOG_ERROR(DBG_MODULE_AI, "ANR Level is out of range.support [0 ~ 30].\n");
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    eError = MI_OMX_AI_SetVqeAttr(pCtxt, pVqeConfig);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, OMXIL error:%s.\n", __func__, OmxErrorToString(eError));
        pthread_mutex_unlock(&ai_mutex);
        MI_RETURN(eError)
    }
    pthread_mutex_unlock(&ai_mutex);
    return MI_RET_SUCCESS;
}

MI_RET MI_AI_GetVqeAttr(AUDIO_DEV AudioDevId, AI_VQE_CONFIG *pVqeConfig)
{
    ILClientCtxt *pCtxt;
    OMX_ERRORTYPE eError;

    pthread_mutex_lock(&ai_mutex);
    if (pVqeConfig == NULL)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s,pointer NULL.", __func__);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    if (gs_pAudioCtxt == NULL || gs_pAudioCtxt->pAIILCtxt == NULL)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, AI context NULL.\n", __func__);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_DEVICE_NOT_EXIST;
    }
    pCtxt = gs_pAudioCtxt->pAIILCtxt;
    if (pCtxt->ObjSource.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s check ID failed. AudioDevId:%d\n", __func__, AudioDevId);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    eError = MI_OMX_AI_GetVqeAttr(pCtxt, pVqeConfig);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, OMXIL error:%s.\n", __func__, OmxErrorToString(eError));
        pthread_mutex_unlock(&ai_mutex);
        MI_RETURN(eError)
    }
    pthread_mutex_unlock(&ai_mutex);
    return MI_RET_SUCCESS;
}

MI_RET MI_AI_GetRTVolume(AUDIO_DEV AudioDevId, U16 *pRtVolume)
{
    ILClientCtxt *pCtxt;
    OMX_ERRORTYPE eError;

    pthread_mutex_lock(&ai_mutex);
    if (pRtVolume == NULL)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s,pointer NULL.", __func__);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    if (gs_pAudioCtxt == NULL || gs_pAudioCtxt->pAIILCtxt == NULL)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, AI context NULL.\n", __func__);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_DEVICE_NOT_EXIST;
    }
    pCtxt = gs_pAudioCtxt->pAIILCtxt;
    if (pCtxt->ObjSource.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s check ID failed. AudioDevId:%d\n", __func__, AudioDevId);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    eError = MI_OMX_AI_GetRTVolume(pCtxt, pRtVolume);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, OMXIL error:%s.\n", __func__, OmxErrorToString(eError));
        pthread_mutex_unlock(&ai_mutex);
        MI_RETURN(eError)
    }
    pthread_mutex_unlock(&ai_mutex);
    return MI_RET_SUCCESS;
}

MI_RET MI_AI_SetADC(AUDIO_DEV AudioDevId, AiAdcConfig_t *pAdc)
{
    ILClientCtxt *pCtxt;
    OMX_ERRORTYPE eError;

    pthread_mutex_lock(&ai_mutex);
    if (pAdc == NULL)
    {
        LOG_ERROR(DBG_MODULE_AI, "pointer NULL.");
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    if (gs_pAudioCtxt == NULL || gs_pAudioCtxt->pAIILCtxt == NULL)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, AI context NULL.\n", __func__);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_DEVICE_NOT_EXIST;
    }
    pCtxt = gs_pAudioCtxt->pAIILCtxt;
    if (pCtxt->ObjSource.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s check ID failed. AudioDevId:%d\n", __func__, AudioDevId);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    eError = MI_OMX_AI_SetADC(pCtxt, pAdc);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, OMXIL error:%s.\n", __func__, OmxErrorToString(eError));
        pthread_mutex_unlock(&ai_mutex);
        MI_RETURN(eError)
    }
    pthread_mutex_unlock(&ai_mutex);
    return MI_RET_SUCCESS;
}

MI_RET MI_AI_GetADC(AUDIO_DEV AudioDevId, AiAdcConfig_t *pAdc)
{
    ILClientCtxt *pCtxt;
    OMX_ERRORTYPE eError;

    pthread_mutex_lock(&ai_mutex);
    if (pAdc == NULL)
    {
        LOG_ERROR(DBG_MODULE_AI, "pointer NULL.");
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    if (gs_pAudioCtxt == NULL || (pCtxt = gs_pAudioCtxt->pAIILCtxt, pCtxt == NULL))
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, AI context NULL.\n", __func__);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    if (pCtxt->ObjSource.AudioDevId != AudioDevId)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s check ID failed. AudioDevId:%d\n", __func__, AudioDevId);
        pthread_mutex_unlock(&ai_mutex);
        return MI_RET_BAD_PARAMETER;
    }
    eError = MI_OMX_AI_GetADC(pCtxt, pAdc);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_AI, "%s failed, OMXIL error:%s.\n", __func__, OmxErrorToString(eError));
        pthread_mutex_unlock(&ai_mutex);
        MI_RETURN(eError)
    }
    pthread_mutex_unlock(&ai_mutex);
    return MI_RET_SUCCESS;
}

MI_RET _MI_AI_GetTS(OMX_TICKS *pTimeStamp)
{
    OMX_HANDLETYPE hComp;
    OMX_ERRORTYPE eError;
    OMX_TIME_CONFIG_TIMESTAMPTYPE sRefTimeStamp;

    if (gs_pAudioCtxt == NULL || gs_pAudioCtxt->pAIILCtxt == NULL || gs_pAudioCtxt->pAIILCtxt->ObjSource.hSourceComp == NULL)
    {
        LOG_WARNING(DBG_MODULE_AI, "MI_AI_GetTS failed, AI context NULL.\n");
        return MI_RET_DEVICE_NOT_EXIST;
    }
    hComp = gs_pAudioCtxt->pAIILCtxt->ObjSource.hSourceComp;
    _setHeader(&sRefTimeStamp, sizeof(sRefTimeStamp));
    sRefTimeStamp.nTimestamp = 0;
    eError = OMX_GetConfig(hComp, OMX_IndexConfigTimeCurrentAudioReference, &sRefTimeStamp);
    if (eError != OMX_ErrorNone)
    {
        LOG_WARNING(DBG_MODULE_AI, "MI_AI_GetTS failed, OMXIL OMX_IndexConfigTimeCurrentAudioReference error:%d.\n", eError);
        MI_RETURN(eError)
    }
    *pTimeStamp = sRefTimeStamp.nTimestamp;
    return MI_RET_SUCCESS;
}

static void _ResetPort(PortCond_t *pPort, ChannelMode_e mode)
{
    pPort->chnID = INVALID_ID;
    pPort->mode = mode;
    pPort->bEnable = FALSE;
    pPort->bufferLen = 0;
}

static void _MI_Audio_Init(AudioInitType_e eInitType)
{
    ILClientCtxt *pAOILCtxt = NULL;
    ILClientCtxt *pAIILCtxt = NULL;
    BOOL bInitRet = TRUE;
    int ichn;

    if (gs_pAudioCtxt == NULL)
    {
        gs_pAudioCtxt = calloc(1, sizeof(*gs_pAudioCtxt));
        bInitRet = gs_pAudioCtxt != NULL;
    }
    if (bInitRet && (eInitType == AUDIO_INIT_TYPE_AO || eInitType == AUDIO_INIT_TYPE_ALL))
    {
        if (gs_pAudioCtxt->pAOILCtxt != NULL)
            LOG_ERROR(DBG_MODULE_SYS, "AO has been inited.\n");
        else if ((pAOILCtxt = calloc(1, sizeof(*pAOILCtxt))) == NULL)
            bInitRet = FALSE;
        else
        {
            LOG_DEBUG(DBG_MODULE_SYS, "MI_OMXIL_AUDIO_Init    pAOILCtxt \n");
            MI_OMXIL_AUDIO_Init(pAOILCtxt);
            gs_pAudioCtxt->pAOILCtxt = pAOILCtxt;
            pAOILCtxt->ObjSink.AudioAttr.SampleRate = AUDIO_SAMPLE_RATE_16000;
            pAOILCtxt->ObjSink.AudioAttr.bitWidth = AUDIO_BITWIDTH_16;
            pAOILCtxt->ObjSink.AudioAttr.soundMode = AUDIO_SOUND_MODE_STEREO;
            pAOILCtxt->ObjSink.AudioAttr.bufferLen = 0;
            _ResetPort(&pAOILCtxt->ObjSink.SINKportcond, TUNNEL_MODE);
            _ResetPort(&pAOILCtxt->ObjDec.Decport, USER_MODE);
            pAOILCtxt->AObEnable = FALSE;
            LOG_DEBUG(DBG_MODULE_SYS, "MI_OMXIL_AUDIO_Init    pAOILCtxt  out \n");
        }
    }
    if (bInitRet && (eInitType == AUDIO_INIT_TYPE_AI || eInitType == AUDIO_INIT_TYPE_ALL))
    {
        if (gs_pAudioCtxt->pAIILCtxt != NULL)
            LOG_ERROR(DBG_MODULE_SYS, "AI has been inited.\n");
        else if ((pAIILCtxt = calloc(1, sizeof(*pAIILCtxt))) == NULL)
            bInitRet = FALSE;
        else
        {
            MI_OMXIL_AUDIO_Init(pAIILCtxt);
            gs_pAudioCtxt->pAIILCtxt = pAIILCtxt;
            pAIILCtxt->ObjSource.AudioAttr.SampleRate = AUDIO_SAMPLE_RATE_16000;
            pAIILCtxt->ObjSource.AudioAttr.bitWidth = AUDIO_BITWIDTH_16;
            pAIILCtxt->ObjSource.AudioAttr.soundMode = AUDIO_SOUND_MODE_STEREO;
            pAIILCtxt->ObjSource.AudioAttr.bufferLen = 0;
            pAIILCtxt->ObjSource.AudioDevId = INVALID_ID;
            pAIILCtxt->ASPLbEnable = FALSE;
            for (ichn = 0; ichn < AI_CHN_COUNT; ichn++)
            {
                _ResetPort(&pAIILCtxt->ObjSplit.ASPLportcond[ichn], USER_MODE);
                _ResetPort(&pAIILCtxt->ObjFilter[ichn].FILTERport, USER_MODE);
            }
        }
    }
    if (!bInitRet)
    {
        LOG_ERROR(DBG_MODULE_SYS, "MI Audio init failed.\n");
        free(pAOILCtxt);
        free(gs_pAudioCtxt);
        gs_pAudioCtxt = NULL;
        return;
    }
    gs_pAudioCtxt->bStop = FALSE;
    LOG_DEBUG(DBG_MODULE_SYS, "MI Audio init success. \n");
}

static void _MI_Audio_DeInit(AudioInitType_e eInitType)
{
    ILClientCtxt *pCtxt;
    int ichn;

    LOG_DEBUG(DBG_MODULE_SYS, "_MI_Audio_DeInit eInitType:%d\n", eInitType);
    if (eInitType == AUDIO_INIT_TYPE_AO || eInitType == AUDIO_INIT_TYPE_ALL)
    {
        pCtxt = gs_pAudioCtxt->pAOILCtxt;
        if (pCtxt == NULL)
            LOG_ERROR(DBG_MODULE_SYS, "AO has been deinited.\n");
        else
        {
            MI_OMXIL_AUDIO_DeInit(pCtxt, eInitType);
            pCtxt->ObjSink.AudioDevId = INVALID_ID;
            pCtxt->ObjSink.SINKportcond.chnID = INVALID_ID;
            pCtxt->ObjSink.SINKportcond.mode = INVALID_MODE;
            pCtxt->ObjSink.SINKportcond.bEnable = FALSE;
            pCtxt->ObjSink.SINKportcond.IsInUse = FALSE;
            free(pCtxt);
            gs_pAudioCtxt->pAOILCtxt = NULL;
        }
    }
    if (eInitType == AUDIO_INIT_TYPE_AI || eInitType == AUDIO_INIT_TYPE_ALL)
    {
        pCtxt = gs_pAudioCtxt->pAIILCtxt;
        if (pCtxt == NULL)
            LOG_ERROR(DBG_MODULE_SYS, "AI has been deinited.\n");
        else
        {
            MI_OMXIL_AUDIO_DeInit(pCtxt, eInitType);
            pCtxt->ObjSource.AudioDevId = INVALID_ID;
            for (ichn = 0; ichn < AI_CHN_COUNT; ichn++)
            {
                pCtxt->ObjSplit.ASPLportcond[ichn].chnID = INVALID_ID;
                pCtxt->ObjSplit.ASPLportcond[ichn].mode = INVALID_MODE;
                pCtxt->ObjSplit.ASPLportcond[ichn].bEnable = FALSE;
                pCtxt->ObjSplit.ASPLportcond[ichn].IsInUse = FALSE;
            }
            free(pCtxt);
            gs_pAudioCtxt->pAIILCtxt = NULL;
        }
    }
    if (gs_pAudioCtxt->pAIILCtxt == NULL && gs_pAudioCtxt->pAOILCtxt == NULL)
    {
        gs_pAudioCtxt->bStop = TRUE;
        free(gs_pAudioCtxt);
        gs_pAudioCtxt = NULL;
    }
}

AudioCtxt_t *MI_Audio_GetCtxt()
{
    return gs_pAudioCtxt;
}
