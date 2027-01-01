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

typedef struct
{
    S32 ViChn;
    S32 VeChn;
} vm_bind_status_t;

#define VM_BIND_MAX 10

#define VM_UNBOUND { [0 ... VM_BIND_MAX - 1] = { -1, -1 } }

void _MI_PrintBindStatus(void);
MI_RET _MI_VM_ResetBindStatus(S32 ViChn, S32 VeChn, ChannelMode_e mode);
MI_RET _MI_VM_SetBindStatus(S32 ViChn, S32 VeChn, ChannelMode_e mode);

static vm_bind_status_t g_vm_bind[VM_BIND_MAX] = VM_UNBOUND;
static vm_bind_status_t g_vm_share_bind[VM_BIND_MAX] = VM_UNBOUND;
static vm_bind_status_t g_vm_not_tunnel_bind[VM_BIND_MAX] = VM_UNBOUND;

MI_RET MI_AM_Bind(Chn_t *pSrcChn, Chn_t *pDestChn)
{
    AudioCtxt_t *pAudioCtxt;
    OMX_ERRORTYPE eError;
    ChnType_e eSrcType;
    OMX_U32 dest_chn;
    OMX_U32 src_chn;
    AudioBindType_e eBindType;
    ILClientCtxt *pCtxt;

    pAudioCtxt = MI_Audio_GetCtxt();
    LOG_DEBUG(DBG_MODULE_BIND, "MI_AM_Bind.\n");
    if (pAudioCtxt == NULL)
    {
        LOG_ERROR(DBG_MODULE_BIND, "Audio didnot init.\n");
        return MI_RET_FAIL;
    }
    if (pSrcChn == NULL || pDestChn == NULL)
    {
        LOG_ERROR(DBG_MODULE_BIND, "MI_AM_Bind failed, Chn is NULL. \n");
        return MI_RET_BAD_PARAMETER;
    }
    eSrcType = pSrcChn->chnType;
    if (eSrcType != AI_CHANNEL && eSrcType != ADEC_CHANNEL)
    {
        LOG_ERROR(DBG_MODULE_BIND, "Src channel not allow.");
        return MI_RET_FAIL;
    }
    src_chn = pSrcChn->chnID;
    if (eSrcType != AI_CHANNEL)
    {
        eBindType = AUDIO_BIND_TYPE_NONE;
        pCtxt = NULL;
        if (eSrcType == ADEC_CHANNEL)
        {
            pCtxt = pAudioCtxt->pAOILCtxt;
            eBindType = AUDIO_BIND_TYPE_ADEC_AO;
        }
    }
    else
    {
        eBindType = AUDIO_BIND_TYPE_AI_AENC;
        pCtxt = pAudioCtxt->pAIILCtxt;
        pAudioCtxt->ai_bind_encoder_count++;
    }
    if (pDestChn->chnType - AO_CHANNEL >= 2)
    {
        LOG_ERROR(DBG_MODULE_BIND, "Dest channel not allow.");
        return MI_RET_FAIL;
    }
    dest_chn = pDestChn->chnID;
    LOG_DEBUG(DBG_MODULE_BIND, "pILCtxt:0x%x,nSrcChn:%ld,nDestChn:%ld, MI_AM_Bind.\n", (U32)pCtxt, src_chn, dest_chn);
    eError = MI_OMXIL_SYS_Connect(pCtxt, src_chn, dest_chn, eBindType, pAudioCtxt->ai_bind_encoder_count);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_BIND, "Bind failed. OMXIL error:%d\n", eError);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_AM_UnBind(Chn_t *pSrcChn, Chn_t *pDestChn)
{
    AudioCtxt_t *pAudioCtxt;
    ILClientCtxt *pCtxt;
    OMX_ERRORTYPE eError;
    OMX_U32 src_chn;
    ChnType_e eSrcType;
    AudioBindType_e eBindType;

    pAudioCtxt = MI_Audio_GetCtxt();
    LOG_DEBUG(DBG_MODULE_BIND, "MI_AM_UnBind.\n");
    if (pAudioCtxt == NULL)
    {
        LOG_ERROR(DBG_MODULE_BIND, "Audio didnot init.\n");
        return MI_RET_FAIL;
    }
    if (pSrcChn == NULL || pDestChn == NULL)
    {
        LOG_ERROR(DBG_MODULE_BIND, "MI_AM_Bind failed, Chn is NULL. \n");
        return MI_RET_BAD_PARAMETER;
    }
    eSrcType = pSrcChn->chnType;
    if (eSrcType != AI_CHANNEL && eSrcType != ADEC_CHANNEL)
    {
        LOG_ERROR(DBG_MODULE_BIND, "Src channel not allow.");
        return MI_RET_FAIL;
    }
    src_chn = pSrcChn->chnID;
    if (eSrcType == AI_CHANNEL)
    {
        eBindType = AUDIO_BIND_TYPE_AI_AENC;
        pCtxt = pAudioCtxt->pAIILCtxt;
        pAudioCtxt->ai_bind_encoder_count -= 1;
    }
    else
    {
        pCtxt = NULL;
        eBindType = AUDIO_BIND_TYPE_NONE;
        if (eSrcType == ADEC_CHANNEL)
        {
            pCtxt = pAudioCtxt->pAOILCtxt;
            eBindType = AUDIO_BIND_TYPE_ADEC_AO;
        }
    }
    if (pDestChn->chnType - AO_CHANNEL >= 2)
    {
        LOG_ERROR(DBG_MODULE_BIND, "Dest channel not allow.");
        return MI_RET_FAIL;
    }
    eError = MI_OMXIL_SYS_UnConnect(pCtxt, src_chn, pDestChn->chnID, eBindType);
    if (eError != OMX_ErrorNone)
    {
        LOG_ERROR(DBG_MODULE_BIND, "UnBind failed. OMXIL error:%d\n", eError);
        return MI_RET_FAIL;
    }
    return MI_RET_SUCCESS;
}

void _MI_PrintBindStatus(void)
{
    S32 bind_index;

    for (bind_index = 0; bind_index < VM_BIND_MAX; bind_index++)
        LOG_DEBUG(DBG_MODULE_BIND, " %s: vi:%d bind to %d\n", __func__, g_vm_bind[bind_index].ViChn, g_vm_bind[bind_index].VeChn);
    for (bind_index = 0; bind_index < VM_BIND_MAX; bind_index++)
        LOG_DEBUG(DBG_MODULE_BIND, " %s: vi:%d share bind to %d\n", __func__, g_vm_share_bind[bind_index].ViChn, g_vm_share_bind[bind_index].VeChn);
    for (bind_index = 0; bind_index < VM_BIND_MAX; bind_index++)
        LOG_DEBUG(DBG_MODULE_BIND, " %s: vi:%d not tunnel bind to %d\n", __func__, g_vm_not_tunnel_bind[bind_index].ViChn, g_vm_not_tunnel_bind[bind_index].VeChn);
}

S32 _MI_VM_GetBind(S32 channel, S32 type)
{
    S32 bind_index;

    for (bind_index = 0; bind_index < VM_BIND_MAX; bind_index++)
    {
        if (type == 0)
        {
            if (g_vm_bind[bind_index].ViChn == channel)
                return g_vm_bind[bind_index].VeChn;
        }
        else if (type == 1)
        {
            if (g_vm_bind[bind_index].VeChn == channel)
                return g_vm_bind[bind_index].ViChn;
        }
        else if (type == 2)
        {
            if (g_vm_share_bind[bind_index].ViChn == channel)
                return g_vm_share_bind[bind_index].VeChn;
        }
        else if (type == 3)
        {
            if (g_vm_share_bind[bind_index].VeChn == channel)
                return g_vm_share_bind[bind_index].ViChn;
        }
        else if (type == 4)
        {
            if (g_vm_not_tunnel_bind[bind_index].ViChn == channel)
                return g_vm_not_tunnel_bind[bind_index].VeChn;
        }
        else if (type == 5)
        {
            if (g_vm_not_tunnel_bind[bind_index].VeChn == channel)
                return g_vm_not_tunnel_bind[bind_index].ViChn;
        }
    }
    return -1;
}

MI_RET _MI_VM_ResetBindStatus(S32 ViChn, S32 VeChn, ChannelMode_e mode)
{
    S32 bind_index = 0;
    S32 procParam[3];

    if (mode == TUNNEL_MODE)
    {
        for (bind_index = 0; bind_index < VM_BIND_MAX; bind_index++)
        {
            if (g_vm_bind[bind_index].ViChn == ViChn && g_vm_bind[bind_index].VeChn == VeChn)
            {
                g_vm_bind[bind_index].ViChn = -1;
                g_vm_bind[bind_index].VeChn = -1;
                break;
            }
        }
    }
    else if (mode == SHARE_MODE)
    {
        for (bind_index = 0; bind_index < VM_BIND_MAX; bind_index++)
        {
            if (g_vm_share_bind[bind_index].ViChn == ViChn && g_vm_share_bind[bind_index].VeChn == VeChn)
            {
                g_vm_share_bind[bind_index].ViChn = -1;
                g_vm_share_bind[bind_index].VeChn = -1;
                break;
            }
        }
    }
    else if (mode == NOT_TUNNEL_MODE)
    {
        for (bind_index = 0; bind_index < VM_BIND_MAX; bind_index++)
        {
            if (g_vm_not_tunnel_bind[bind_index].ViChn == ViChn && g_vm_not_tunnel_bind[bind_index].VeChn == VeChn)
            {
                g_vm_not_tunnel_bind[bind_index].ViChn = -1;
                g_vm_not_tunnel_bind[bind_index].VeChn = -1;
                break;
            }
        }
    }
    if (bind_index == VM_BIND_MAX)
    {
        LOG_ERROR(DBG_MODULE_BIND, " %s: cann't find binder vi:%d venc:%d\n", __func__, ViChn, VeChn);
        return MI_RET_FAIL;
    }

    procParam[0] = ViChn;
    procParam[1] = 0;
    procParam[2] = -1;
    MI_Procfs_SendCmd(CMD_VI_SET_BIND, (S8 *)procParam, 12);
    procParam[0] = VeChn;
    procParam[1] = 0;
    procParam[2] = -1;
    MI_Procfs_SendCmd(CMD_VENC_SET_BIND, (S8 *)procParam, 12);
    return MI_RET_SUCCESS;
}

MI_RET _MI_VM_SetBindStatus(S32 ViChn, S32 VeChn, ChannelMode_e mode)
{
    S32 bind_index = 0;
    S32 procParam[3];

    if (mode == TUNNEL_MODE)
    {
        for (bind_index = 0; bind_index < VM_BIND_MAX; bind_index++)
        {
            if (g_vm_bind[bind_index].ViChn == -1 && g_vm_bind[bind_index].VeChn == -1)
            {
                g_vm_bind[bind_index].ViChn = ViChn;
                g_vm_bind[bind_index].VeChn = VeChn;
                break;
            }
        }
    }
    else if (mode == SHARE_MODE)
    {
        for (bind_index = 0; bind_index < VM_BIND_MAX; bind_index++)
        {
            if (g_vm_share_bind[bind_index].ViChn == -1 && g_vm_share_bind[bind_index].VeChn == -1)
            {
                g_vm_share_bind[bind_index].ViChn = ViChn;
                g_vm_share_bind[bind_index].VeChn = VeChn;
                break;
            }
        }
    }
    else if (mode == NOT_TUNNEL_MODE)
    {
        for (bind_index = 0; bind_index < VM_BIND_MAX; bind_index++)
        {
            if (g_vm_not_tunnel_bind[bind_index].ViChn == -1 && g_vm_not_tunnel_bind[bind_index].VeChn == -1)
            {
                g_vm_not_tunnel_bind[bind_index].ViChn = ViChn;
                g_vm_not_tunnel_bind[bind_index].VeChn = VeChn;
                break;
            }
        }
    }
    if (bind_index == VM_BIND_MAX)
    {
        LOG_ERROR(DBG_MODULE_BIND, " %s: all enc binded\n", __func__);
        return MI_RET_FAIL;
    }

    procParam[0] = ViChn;
    procParam[1] = 0;
    procParam[2] = VeChn;
    MI_Procfs_SendCmd(CMD_VI_SET_BIND, (S8 *)procParam, 12);
    procParam[0] = VeChn;
    procParam[1] = 0;
    procParam[2] = ViChn;
    MI_Procfs_SendCmd(CMD_VENC_SET_BIND, (S8 *)procParam, 12);
    return MI_RET_SUCCESS;
}

MI_RET MI_VM_Bind(S32 ViChn, S32 VeChn)
{
    MI_RET mi_err;
    S32 viBind;
    S32 vencBind;
    OMX_ERRORTYPE omx_err;
    OMX_BOOL bReset = OMX_FALSE;
    OmxComponentBase_t *pSrcComponent;
    OmxComponentBase_t *pDstComponent;
    S32 srcPortIndex = 0;
    OMX_STATETYPE srcState;
    OMX_STATETYPE dstState;
    ViChnAttr_t stViAttr;
    VencChnAttr_t stVencAttr;

    LOG_DEBUG(DBG_MODULE_BIND, "--------------------------------------%s Begin ViChn:%d <-->VeChn:%d------------------------------------\n", __func__, ViChn, VeChn);
    CHECK_PARAM(ViChn, 0, _MI_VI_ChnGetNum(), MI_RET_BAD_PARAMETER);
    CHECK_PARAM(VeChn, 0, 10, MI_RET_BAD_PARAMETER);
    mi_err = MI_VI_GetChnAttr(ViChn, &stViAttr);
    if (mi_err != MI_RET_SUCCESS)
        LOG_MI_ERROR(DBG_MODULE_BIND, mi_err);
    mi_err = MI_VENC_GetChnAttr(VeChn, &stVencAttr);
    if (mi_err != MI_RET_SUCCESS)
        LOG_MI_ERROR(DBG_MODULE_BIND, mi_err);

    if (stVencAttr.veAttr.mode == USER_MODE)
    {
        LOG_ERROR(DBG_MODULE_BIND, " %s: venc channel:%d is user mode\n", __func__, VeChn);
        return MI_RET_FAIL;
    }
    if (stViAttr.mode != TUNNEL_MODE && stViAttr.mode != USER_MODE)
    {
        LOG_ERROR(DBG_MODULE_BIND, " %s: vi channel:%d isn't tunnel mode or user mode\n", __func__, ViChn);
        return MI_RET_FAIL;
    }
    if (stViAttr.mode == TUNNEL_MODE && stVencAttr.veAttr.mode == NOT_TUNNEL_MODE)
    {
        LOG_ERROR(DBG_MODULE_BIND, " %s: vi channel:%d is tunnel mode, can not bind with venc channel:%d which is not tunnel mode\n", __func__, ViChn, VeChn);
        return MI_RET_FAIL;
    }
    if (stViAttr.mode == USER_MODE && stVencAttr.veAttr.mode != NOT_TUNNEL_MODE)
    {
        LOG_ERROR(DBG_MODULE_BIND, " %s: vi channel:%d is user mode, only can bind with venc channel:%d which is not tunnel mode\n", __func__, ViChn, VeChn);
        return MI_RET_FAIL;
    }

    LOG_DEBUG(DBG_MODULE_BIND, "%s vi_mode : %d    venc_mode : %d\n", __func__, stViAttr.mode, stVencAttr.veAttr.mode);
    if (!_MI_VI_ChnIsEnable(ViChn))
    {
        LOG_ERROR(DBG_MODULE_BIND, " %s: please enable  ViChn = %d first\n", __func__, ViChn);
        return MI_RET_FAIL;
    }
    if (stVencAttr.veAttr.mode == TUNNEL_MODE)
    {
        viBind = _MI_VM_GetBind(ViChn, 4);
        vencBind = _MI_VM_GetBind(VeChn, 5);
        if (viBind != -1 || vencBind != -1)
        {
            LOG_ERROR(DBG_MODULE_BIND, " %s: viChn:%d or veChn:%d already bind\n", __func__, ViChn, VeChn);
            return MI_RET_FAIL;
        }
        if (_MI_VM_GetBind(VeChn, 3) != -1)
        {
            LOG_ERROR(DBG_MODULE_BIND, " %s: veChn:%d already bind\n", __func__, VeChn);
            return MI_RET_FAIL;
        }
        viBind = _MI_VM_GetBind(ViChn, 0);
        vencBind = _MI_VM_GetBind(VeChn, 1);
        if (viBind != -1 || vencBind != -1)
        {
            if (viBind == vencBind)
            {
                LOG_ERROR(DBG_MODULE_BIND, " %s: already bind\n", __func__);
                return MI_RET_SUCCESS;
            }
            LOG_ERROR(DBG_MODULE_BIND, " %s: already bind\n", __func__);
            return MI_RET_FAIL;
        }
    }
    else if (stVencAttr.veAttr.mode == SHARE_MODE)
    {
        if (_MI_VM_GetBind(ViChn, 0) == -1)
            return MI_RET_FAIL;
        if (_MI_VM_GetBind(VeChn, 1) != -1)
            return MI_RET_FAIL;
        if (_MI_VM_GetBind(ViChn, 2) != -1)
            return MI_RET_FAIL;
        if (_MI_VM_GetBind(VeChn, 3) != -1)
            return MI_RET_FAIL;
        if (_MI_VM_GetBind(ViChn, 4) != -1)
            return MI_RET_FAIL;
        if (_MI_VM_GetBind(VeChn, 5) != -1)
            return MI_RET_FAIL;
    }
    else if (stVencAttr.veAttr.mode == NOT_TUNNEL_MODE)
    {
        if (_MI_VM_GetBind(ViChn, 0) != -1)
            return MI_RET_FAIL;
        if (_MI_VM_GetBind(VeChn, 1) != -1)
            return MI_RET_FAIL;
        if (_MI_VM_GetBind(ViChn, 2) != -1)
            return MI_RET_FAIL;
        if (_MI_VM_GetBind(VeChn, 3) != -1)
            return MI_RET_FAIL;
        if (_MI_VM_GetBind(VeChn, 5) != -1)
            return MI_RET_FAIL;
    }

    if (stViAttr.destSize.height != stVencAttr.veAttr.sourceHeight || stViAttr.destSize.width != stVencAttr.veAttr.sourceWidth || stViAttr.pixFormat != stVencAttr.veAttr.srcPixFormat)
    {
        LOG_ERROR(DBG_MODULE_BIND, "FAKE_BINDER %s ViChn:%d  w:%d h:%u  format:%d\n", __func__, ViChn, stViAttr.destSize.width, stViAttr.destSize.height, stViAttr.pixFormat);
        LOG_ERROR(DBG_MODULE_BIND, "FAKE_BINDER %s VeChn:%d  w:%d h:%u  format:%d\n", __func__, VeChn, stVencAttr.veAttr.sourceWidth, stVencAttr.veAttr.sourceHeight, stVencAttr.veAttr.srcPixFormat);
        return MI_RET_FAIL;
    }
    mi_err = _MI_VI_GetLastComponentAndPortByChannel(ViChn, &pSrcComponent, &srcPortIndex);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_BIND, mi_err);
        return mi_err;
    }
    omx_err = OmxComponentGetState(pSrcComponent, &srcState);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_BIND, "OmxComponentGetState", omx_err);
        return MI_RET_FAIL;
    }
    if (srcState != OMX_StateExecuting)
    {
        LOG_ERROR(DBG_MODULE_BIND, " %s: Vi err state %s\n", __func__, OmxStateToString(dstState));
        return MI_RET_FAIL;
    }
    mi_err = _MI_VENC_GetComponentByChannel(VeChn, &pDstComponent);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_BIND, mi_err);
        return mi_err;
    }
    omx_err = OmxComponentGetState(pDstComponent, &dstState);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_BIND, "OmxComponentGetState", omx_err);
        return MI_RET_FAIL;
    }
    if (dstState != OMX_StateLoaded)
    {
        LOG_ERROR(DBG_MODULE_BIND, " %s: Venc err state %s\n", __func__, OmxStateToString(dstState));
        return MI_RET_FAIL;
    }
    omx_err = OmxComponentSetState(pDstComponent, OMX_StateIdle, OMX_TRUE);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_BIND, "OmxComponentSetState", omx_err);
        return MI_RET_FAIL;
    }
    omx_err = OmxComponentSetState(pDstComponent, OMX_StateExecuting, OMX_TRUE);
    if (omx_err != OMX_ErrorNone)
    {
        LOG_OMX_ERROR(DBG_MODULE_BIND, "OmxComponentSetState", omx_err);
        goto failed;
    }
    if (stVencAttr.veAttr.mode == TUNNEL_MODE)
    {
        if (ViChn == 0 && _MI_OS_GetProp_S32("mi.video.height.force.aligned32", 0) == 1)
            bReset = OMX_TRUE;
        mi_err = _MI_VI_ResolutionChangePre(ViChn);
        if (mi_err != MI_RET_SUCCESS)
            LOG_MI_ERROR(DBG_MODULE_BIND, mi_err);
        omx_err = OmxTunelEstablishPrepare(pSrcComponent, srcPortIndex, pDstComponent, 0, bReset);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_BIND, "OmxTunelEstablishPrepare", omx_err);
            _MI_VI_ResolutionChange(ViChn);
            goto failed;
        }
        omx_err = OmxTunelEstablish(pSrcComponent, srcPortIndex, pDstComponent, 0);
        if (omx_err != OMX_ErrorNone)
        {
            LOG_OMX_ERROR(DBG_MODULE_BIND, "OmxTunelEstablish", omx_err);
            _MI_VI_ResolutionChange(ViChn);
            goto failed;
        }
        mi_err = _MI_VI_ResolutionChange(ViChn);
        if (mi_err != MI_RET_SUCCESS)
            LOG_MI_ERROR(DBG_MODULE_BIND, mi_err);
        mi_err = _MI_VM_SetBindStatus(ViChn, VeChn, stVencAttr.veAttr.mode);
        if (mi_err != MI_RET_SUCCESS)
        {
            LOG_MI_ERROR(DBG_MODULE_BIND, mi_err);
            goto unbind;
        }
        if (bReset == OMX_TRUE)
            _MI_VENC_ResetResolution(VeChn);
    }
    else
    {
        if (stVencAttr.veAttr.mode == SHARE_MODE)
        {
            omx_err = OmxShareEstablishPrepare(pSrcComponent, srcPortIndex, pDstComponent, 0);
            if (omx_err != OMX_ErrorNone)
            {
                LOG_OMX_ERROR(DBG_MODULE_BIND, "OmxShareEstablishPrepare", omx_err);
                goto failed;
            }
        }
        else if (stVencAttr.veAttr.mode == NOT_TUNNEL_MODE)
        {
            omx_err = OmxShareEstablishPrepare(pSrcComponent, srcPortIndex, pDstComponent, 0);
            if (omx_err != OMX_ErrorNone)
            {
                LOG_OMX_ERROR(DBG_MODULE_BIND, "OmxShareEstablishPrepare", omx_err);
                goto failed;
            }
            _MI_VI_DealWithNotTunnel(ViChn, VeChn);
        }
        mi_err = _MI_VM_SetBindStatus(ViChn, VeChn, stVencAttr.veAttr.mode);
        if (mi_err != MI_RET_SUCCESS)
        {
            LOG_MI_ERROR(DBG_MODULE_BIND, mi_err);
            goto unbind;
        }
    }
    LOG_DEBUG(DBG_MODULE_BIND, "-----------------------------------------%s Done-----------------------------------------\n", __func__);
    return MI_RET_SUCCESS;

unbind:
    if (stVencAttr.veAttr.mode == TUNNEL_MODE)
        OmxTunelDeEstablish(pSrcComponent, srcPortIndex, pDstComponent, 0);
    else
        OmxShareDeEstablish(pSrcComponent, srcPortIndex, pDstComponent, 0);
failed:
    /* the encoder was loaded before; a later bind needs it in this state */
    OmxComponentSetState(pDstComponent, OMX_StateIdle, OMX_TRUE);
    OmxComponentSetState(pDstComponent, OMX_StateLoaded, OMX_TRUE);
    return MI_RET_FAIL;
}

MI_RET MI_VM_UnBind(S32 ViChn, S32 VeChn)
{
    MI_RET mi_err;
    S32 viBind;
    S32 vencBind;
    OMX_ERRORTYPE omx_err;
    OmxComponentBase_t *pSrcComponent;
    OmxComponentBase_t *pDstComponent;
    S32 srcPortIndex = 0;
    VencChnAttr_t stVencAttr;

    LOG_DEBUG(DBG_MODULE_BIND, "--------------------------------------%s Begin ViChn:%d <-->VeChn:%d------------------------------------\n", __func__, ViChn, VeChn);
    mi_err = MI_VENC_GetChnAttr(VeChn, &stVencAttr);
    if (mi_err != MI_RET_SUCCESS)
        LOG_MI_ERROR(DBG_MODULE_BIND, mi_err);
    _MI_VM_GetBind(ViChn, 0);
    _MI_VM_GetBind(VeChn, 1);
    switch (stVencAttr.veAttr.mode)
    {
    case TUNNEL_MODE:
        viBind = _MI_VM_GetBind(ViChn, 0);
        vencBind = _MI_VM_GetBind(VeChn, 1);
        if (viBind == -1)
        {
            LOG_ERROR(DBG_MODULE_BIND, " %s: ViChn %d don't bind any enc\n", __func__, ViChn);
            return MI_RET_FAIL;
        }
        if (vencBind == -1)
        {
            LOG_ERROR(DBG_MODULE_BIND, "%s: VeChn %d don't bind any vi\n", __func__, VeChn);
            return MI_RET_FAIL;
        }
        if (ViChn != vencBind || VeChn != viBind)
        {
            LOG_ERROR(DBG_MODULE_BIND, " %s: ViChn:%d don't bind to VeChn:%d\n", __func__, ViChn, VeChn);
            return MI_RET_FAIL;
        }
        break;
    case SHARE_MODE:
        viBind = _MI_VM_GetBind(ViChn, 2);
        vencBind = _MI_VM_GetBind(VeChn, 3);
        if (viBind == -1)
        {
            LOG_ERROR(DBG_MODULE_BIND, " %s: ViChn %d don't bind any enc\n", __func__, ViChn);
            return MI_RET_FAIL;
        }
        if (vencBind == -1)
        {
            LOG_ERROR(DBG_MODULE_BIND, "%s: VeChn %d don't bind any vi\n", __func__, VeChn);
            return MI_RET_FAIL;
        }
        if (ViChn != vencBind || VeChn != viBind)
        {
            LOG_ERROR(DBG_MODULE_BIND, " %s: ViChn:%d don't bind to VeChn:%d\n", __func__, ViChn, VeChn);
            return MI_RET_FAIL;
        }
        break;
    case NOT_TUNNEL_MODE:
        viBind = _MI_VM_GetBind(ViChn, 4);
        vencBind = _MI_VM_GetBind(VeChn, 5);
        if (viBind == -1)
        {
            LOG_ERROR(DBG_MODULE_BIND, " %s: ViChn %d don't bind any enc\n", __func__, ViChn);
            return MI_RET_FAIL;
        }
        if (vencBind == -1)
        {
            LOG_ERROR(DBG_MODULE_BIND, "%s: VeChn %d don't bind any vi\n", __func__, VeChn);
            return MI_RET_FAIL;
        }
        if (ViChn != vencBind || VeChn != viBind)
        {
            LOG_ERROR(DBG_MODULE_BIND, " %s: ViChn:%d don't bind to VeChn:%d\n", __func__, ViChn, VeChn);
            return MI_RET_FAIL;
        }
        break;
    default:
        break;
    }
    mi_err = _MI_VI_GetLastComponentAndPortByChannel(ViChn, &pSrcComponent, &srcPortIndex);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_BIND, mi_err);
        return mi_err;
    }
    mi_err = _MI_VENC_GetComponentByChannel(VeChn, &pDstComponent);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_BIND, mi_err);
        return mi_err;
    }
    mi_err = _MI_VENC_RestoreResolution(VeChn);
    if (mi_err != MI_RET_SUCCESS)
    {
        LOG_MI_ERROR(DBG_MODULE_BIND, mi_err);
        return mi_err;
    }
    mi_err = _MI_VM_ResetBindStatus(ViChn, VeChn, stVencAttr.veAttr.mode);
    if (mi_err != MI_RET_SUCCESS)
        LOG_MI_ERROR(DBG_MODULE_BIND, mi_err);
    switch (stVencAttr.veAttr.mode)
    {
    case TUNNEL_MODE:
        omx_err = OmxTunelDeEstablish(pSrcComponent, srcPortIndex, pDstComponent, 0);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_BIND, "OmxTunelDeEstablish", omx_err);
        break;
    case SHARE_MODE:
        omx_err = OmxShareDeEstablish(pSrcComponent, srcPortIndex, pDstComponent, 0);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_BIND, "OmxShareDeEstablish", omx_err);
        break;
    case NOT_TUNNEL_MODE:
        omx_err = OmxShareDeEstablish(pSrcComponent, srcPortIndex, pDstComponent, 0);
        if (omx_err != OMX_ErrorNone)
            LOG_OMX_ERROR(DBG_MODULE_BIND, "OmxShareDeEstablish", omx_err);
        break;
    default:
        break;
    }
    omx_err = OmxComponentSetState(pDstComponent, OMX_StateIdle, OMX_TRUE);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_BIND, "OmxComponentSetState", omx_err);
    omx_err = OmxComponentSetState(pDstComponent, OMX_StateLoaded, OMX_TRUE);
    if (omx_err != OMX_ErrorNone)
        LOG_OMX_ERROR(DBG_MODULE_BIND, "OmxComponentSetState", omx_err);
    LOG_DEBUG(DBG_MODULE_BIND, "-----------------------------------------%s End-----------------------------------------\n", __func__);
    return mi_err;
}
