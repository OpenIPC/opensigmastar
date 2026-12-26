#include "cam_os_wrapper.h"
#include "ss_rc.h"
#include "ss_config_params.h"
#include "ss_config_log.h"
#include "drv_venc50_common.h"
#include "drv_venc_rc.h"

#define VEN_ALG_TAG "3.1.5-20251119"

static E_CODEC_RET _DRV_VENC_RC_GetRcDefaultParameter(HAL_VENC_COMMON_RcParam_t *pstVencRcParam, venc_rc_seq_param_t *pstRcSeqParam)
{
    frame_lv_param_t *        pRcFrameLvParam    = &pstRcSeqParam->seq_param.seq.frame_lv_param;
    frame_lv_advance_param_t *pRcFrameLvAdvParam = &pstRcSeqParam->seq_param.seq.frame_lv_advance_param;

    pstVencRcParam->u8MinIQp             = pRcFrameLvAdvParam->min_i_qp;
    pstVencRcParam->u8MaxIQp             = pRcFrameLvAdvParam->max_i_qp;
    pstVencRcParam->u8MinPQp             = pRcFrameLvAdvParam->min_qp;
    pstVencRcParam->u8MaxPQp             = pRcFrameLvAdvParam->max_qp;
    pstVencRcParam->s8IQPDelta           = pRcFrameLvAdvParam->ip_qp_delta;
    pstVencRcParam->u16MaxIPProp         = pRcFrameLvAdvParam->max_ip_prop;
    pstVencRcParam->u32MaxISize          = pRcFrameLvAdvParam->max_i_size_bit;
    pstVencRcParam->u32MaxPSize          = pRcFrameLvAdvParam->max_i_size_bit;
    pstVencRcParam->u8AttrMaxQp          = pRcFrameLvAdvParam->max_qp;
    pstVencRcParam->u8AttrMinQp          = pRcFrameLvAdvParam->min_qp;
    pstVencRcParam->u8ChangePos          = pRcFrameLvParam->avbr_param.change_pos;
    pstVencRcParam->u8MinStillPercent    = pRcFrameLvParam->avbr_param.min_still_percent;
    pstVencRcParam->u8MotionSensitivity  = pRcFrameLvParam->avbr_param.md_response_speed;
    pstVencRcParam->u32ShortTermStatsTime = pRcFrameLvParam->cvbr_param.short_term_stats_time;
    pstVencRcParam->u32LongTermStatsTime  = pRcFrameLvParam->cvbr_param.long_term_stats_time;
    pstVencRcParam->u32LongTermMaxBitRate = pRcFrameLvParam->cvbr_param.long_term_max_bitrate;
    pstVencRcParam->u32LongTermMinBitRate = pRcFrameLvParam->cvbr_param.long_term_min_bitrate;
    pstVencRcParam->u8HvsqpEnable         = pstRcSeqParam->seq_param.seq_reg.ven_cturc_param.reg_ven_rc_hvs_en;
    pstVencRcParam->u8IfbcEnable          = pstRcSeqParam->seq_param.seq_reg.ven_cturc_param.reg_ven_rc_ifbc_en;
    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _DRV_VENC_RC_GetDeflickerDefaultParameter(HAL_VENC_COMMON_DeflickerSeqParam_t *pstVencDeflickerParam)
{
    pstVencDeflickerParam->eDeflickerHwLevel  = 1;
    pstVencDeflickerParam->u8RcDeflickerLevel = 6;
    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _DRV_VENC_RC_GetDbkDefaultParameter(ST_HAL_DBLK_PARAM *pstVencDblkParam, venc_rc_seq_param_t *pstRcSeqParam)
{
    if (pstRcSeqParam->seq_param.temp.codec_type == 1)
    {
        pstVencDblkParam->u8DisableDblk    = !pstRcSeqParam->seq_param.seq_reg.hevc_param.reg_hevc_dbf_en;
        pstVencDblkParam->s8AlphaOffsetDiv2 = pstRcSeqParam->seq_param.seq_reg.hevc_param.reg_hevc_dbf_tc_div2;
        pstVencDblkParam->s8BetaOffsetDiv2  = pstRcSeqParam->seq_param.seq_reg.hevc_param.reg_hevc_dbf_beta_div2;
    }
    else if (pstRcSeqParam->seq_param.temp.codec_type == 2)
    {
        pstVencDblkParam->u8DblkFilterIdc   = pstRcSeqParam->seq_param.seq_reg.avc_param.reg_avc_dbf_idc;
        pstVencDblkParam->s8AlphaOffsetDiv2 = pstRcSeqParam->seq_param.seq_reg.avc_param.reg_avc_dbf_alpha_div2;
        pstVencDblkParam->s8BetaOffsetDiv2  = pstRcSeqParam->seq_param.seq_reg.avc_param.reg_avc_dbf_beta_div2;
    }
    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _DRV_VENC_RC_GetTransDefaultParameter(ST_HAL_TRANS_PARAM *pstVencTransParam, venc_rc_seq_param_t *pstRcSeqParam)
{
    if (pstRcSeqParam->seq_param.temp.codec_type == 1)
    {
        pstVencTransParam->s8CrQpOffset = pstRcSeqParam->seq_param.seq_reg.ven_lambda.reg_ven_chroma_qp_offset;
        pstVencTransParam->s8CbQpOffset = pstRcSeqParam->seq_param.seq_reg.ven_lambda.reg_ven_chroma_qp_offset;
    }
    else if (pstRcSeqParam->seq_param.temp.codec_type == 2)
    {
        pstVencTransParam->s8ChromaQpOffset = pstRcSeqParam->seq_param.seq_reg.ven_lambda.reg_ven_chroma_qp_offset;
    }
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DRV_VENC_RC_GetHalDefaultParam(void *pstVencHalParam, void *pstRcAttr, E_VENC_HalDefaultParamType_e eHalDefaultParamType)
{
    venc_rc_param_t *    pstVencRcParam       = (venc_rc_param_t *)pstRcAttr;
    venc_rc_seq_param_t *pstAlgVencRcSeqParam = &pstVencRcParam->stRcSeqParam;

    if (eHalDefaultParamType == E_VENC_HAL_DEFAULT_PARAM_TYPE_RC)
    {
        _DRV_VENC_RC_GetRcDefaultParameter(pstVencHalParam, pstAlgVencRcSeqParam);
    }
    else if (eHalDefaultParamType == E_VENC_HAL_DEFAULT_PARAM_TYPE_DEFLICKER)
    {
        _DRV_VENC_RC_GetDeflickerDefaultParameter(pstVencHalParam);
    }
    else if (eHalDefaultParamType == E_VENC_HAL_DEFAULT_PARAM_TYPE_DEBLOCKING)
    {
        _DRV_VENC_RC_GetDbkDefaultParameter(pstVencHalParam, pstAlgVencRcSeqParam);
    }
    else if (eHalDefaultParamType == E_VENC_HAL_DEFAULT_PARAM_TYPE_TRANS)
    {
        _DRV_VENC_RC_GetTransDefaultParameter(pstVencHalParam, pstAlgVencRcSeqParam);
    }
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DRV_VENC_RC_ShowVenParaInfo(PROC_PRINT pFunc, void *handle, void *pstDev, uint32 u32ChnId, void *pstRiscRcAttr, ST_HAL_VENC_HW_REG *pstRiscHwReg)
{
    venc_rc_param_t *        pstVencRcParam;
    FWRISCVIF_HalVencHwReg_t *pstHwRegVir;

    if (pstRiscRcAttr != NULL && pstRiscHwReg != NULL)
    {
        pstVencRcParam = DRV_VENC50_COMMON_Phy2VirMapping(pstDev, u32ChnId, (uint32)pstRiscRcAttr);
        pstHwRegVir    = DRV_VENC50_COMMON_Phy2VirMapping(pstDev, u32ChnId, (uint32)pstRiscHwReg);
        if (pstVencRcParam != NULL && pstHwRegVir != NULL && pstVencRcParam->stRcSeqParam.seq_reg_param.p_frame_param != NULL)
        {
            frame_param_t *pFrameParam = DRV_VENC50_COMMON_Phy2VirMapping(pstDev, u32ChnId, (uint32)pstVencRcParam->stRcSeqParam.seq_reg_param.p_frame_param);

            if (pFrameParam != NULL)
            {
                ss_config_show_ven_para_info(pFunc, handle, &pstVencRcParam->stRcSeqParam, pstHwRegVir, pFrameParam);
            }
        }
    }
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DRV_VENC_RC_SetSadDefaultParameter(ST_HAL_SAD_INFO *pstSadInfo)
{
    pstSadInfo->u8HwThrehold0 = 9;
    pstSadInfo->u8HwThrehold1 = 14;
    pstSadInfo->u8HwThrehold2 = 39;
    pstSadInfo->u8HwThrehold3 = 59;
    pstSadInfo->u8SwThrehold0 = 9;
    pstSadInfo->u8SwThrehold1 = 14;
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DRV_VENC_RC_GetRcTag(void *pRcTag)
{
    CamOsMemcpy(pRcTag, VEN_ALG_TAG, CamOsStrlen(VEN_ALG_TAG));
    return E_CODEC_RET_SUCCESS;
}
