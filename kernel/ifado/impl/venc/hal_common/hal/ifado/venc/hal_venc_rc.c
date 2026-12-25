#include "inc/hal_venc_rc.h"
#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "rate_control/frame_rc/source/config/ss_config_log.h"
#include "rate_control/source/frame_rc/ss_rc.h"

#define VENC_FILE_NAME "hal_venc_rc.c"

#define HAL_VENC_RC_REENCODE_QP_STEP 4

uint32          g_u32MultiEntryLogEnable;
char            g_u8DumpFilePath[128];
seq_reg_param_t stSeqRegParam;
uint32          g_u32RcLogLevel;
uint32          g_u32RcLogCtx;

static E_CODEC_RET _HalVencRcGetRcDefaultParameter(ST_HalRcParam *pstVencRcParam, seq_param_t *pstRcSeqParam)
{
    frame_lv_param_t *        pRcFrameLvParam    = &pstRcSeqParam->seq.frame_lv_param;
    frame_lv_advance_param_t *pRcFrameLvAdvParam = &pstRcSeqParam->seq.frame_lv_advance_param;

    pstVencRcParam->u8MinIQp             = pRcFrameLvAdvParam->min_i_qp;
    pstVencRcParam->u8MaxIQp             = pRcFrameLvAdvParam->max_i_qp;
    pstVencRcParam->u8MinPQp             = pRcFrameLvAdvParam->min_qp;
    pstVencRcParam->u8MaxPQp             = pRcFrameLvAdvParam->max_qp;
    pstVencRcParam->s8IQPDelta           = pRcFrameLvAdvParam->ip_qp_delta;
    pstVencRcParam->u16MaxIPProp         = pRcFrameLvAdvParam->max_ip_prop;
    pstVencRcParam->u32MaxISize          = pRcFrameLvAdvParam->max_i_size_bit / 8;
    pstVencRcParam->u32MaxPSize          = pRcFrameLvAdvParam->max_p_size_bit / 8;
    pstVencRcParam->u8AttrMaxQp          = pRcFrameLvAdvParam->max_qp;
    pstVencRcParam->u8AttrMinQp          = pRcFrameLvAdvParam->min_qp;
    pstVencRcParam->u8ChangePos          = pRcFrameLvParam->avbr_param.change_pos;
    pstVencRcParam->u8MinStillPercent    = pRcFrameLvParam->avbr_param.min_still_percent;
    pstVencRcParam->u8MotionSensitivity  = pRcFrameLvParam->avbr_param.md_response_speed;
    pstVencRcParam->u32ShortTermStatsTime = pRcFrameLvParam->cvbr_param.short_term_stats_time;
    pstVencRcParam->u32LongTermStatsTime  = pRcFrameLvParam->cvbr_param.long_term_stats_time;
    pstVencRcParam->u32LongTermMaxBitRate = pRcFrameLvParam->cvbr_param.long_term_max_bitrate;
    pstVencRcParam->u32LongTermMinBitRate = pRcFrameLvParam->cvbr_param.long_term_min_bitrate;
    pstVencRcParam->u8HvsqpEnable         = pstRcSeqParam->seq_reg.ven_cturc_param.reg_ven_rc_hvs_en;
    pstVencRcParam->u8IfbcEnable          = pstRcSeqParam->seq_reg.ven_cturc_param.reg_ven_rc_ifbc_en;
    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _HalVencRcGetDeflickerDefaultParameter(ST_HalDeflickerSeqParam *pstVencDeflickerParam)
{
    pstVencDeflickerParam->eDeflickerHwLevel  = 1;
    pstVencDeflickerParam->u8RcDeflickerLevel = 6;
    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _HalVencRcGetDblkDefaultParameter(ST_HalDblkParam *pstVencDblkParam, seq_param_t *pstRcSeqParam)
{
    if (pstRcSeqParam->temp.codec_type == 1)
    {
        pstVencDblkParam->u8DisableDblk    = !pstRcSeqParam->seq_reg.hevc_param.reg_hevc_dbf_en;
        pstVencDblkParam->s8AlphaOffsetDiv2 = pstRcSeqParam->seq_reg.hevc_param.reg_hevc_dbf_tc_div2;
        pstVencDblkParam->s8BetaOffsetDiv2  = pstRcSeqParam->seq_reg.hevc_param.reg_hevc_dbf_beta_div2;
    }
    else if (pstRcSeqParam->temp.codec_type == 2)
    {
        pstVencDblkParam->u8DblkFilterIdc   = pstRcSeqParam->seq_reg.avc_param.reg_avc_dbf_idc;
        pstVencDblkParam->s8AlphaOffsetDiv2 = pstRcSeqParam->seq_reg.avc_param.reg_avc_dbf_alpha_div2;
        pstVencDblkParam->s8BetaOffsetDiv2  = pstRcSeqParam->seq_reg.avc_param.reg_avc_dbf_beta_div2;
    }
    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _HalVencRcGetTransDefaultParameter(ST_HalTransParam *pstVencTransParam, seq_param_t *pstRcSeqParam)
{
    if (pstRcSeqParam->temp.codec_type == 1)
    {
        pstVencTransParam->s8CrQpOffset = pstRcSeqParam->seq_reg.ven_lambda.reg_ven_chroma_qp_offset;
        pstVencTransParam->s8CbQpOffset = pstRcSeqParam->seq_reg.ven_lambda.reg_ven_chroma_qp_offset;
    }
    else if (pstRcSeqParam->temp.codec_type == 2)
    {
        pstVencTransParam->s8ChromaQpOffset = pstRcSeqParam->seq_reg.ven_lambda.reg_ven_chroma_qp_offset;
    }
    return E_CODEC_RET_SUCCESS;
}

static void HalVencSeqRcFlush(seq_param_t *pstRcSeqParam, ST_HalSeqParam *pstSeqParam, uint8 *u8NeedSeqChang)
{
    int                       i;
    ST_HalRcParam *           pstRcParam            = &pstSeqParam->stRcParam;
    ST_HalShortTermGopRefSet *pstShortTermGopRefSet = &pstSeqParam->stDpbRps.stShortTermGopRefSet;
    enc_param_t *             pRcEncParam           = &pstRcSeqParam->seq.enc_param;
    gop_param_t *             pRcGopParam           = &pstRcSeqParam->seq.gop_param;
    frame_lv_param_t *        pRcFrameLvParam       = &pstRcSeqParam->seq.frame_lv_param;
    frame_lv_advance_param_t *pRcFrameLvAdvParam    = &pstRcSeqParam->seq.frame_lv_advance_param;
    cvbr_param_t *            pRcCvbrParam          = &pRcFrameLvParam->cvbr_param;
    deflicker_rc_param_t *    pRcDeflickerParam     = &pRcFrameLvAdvParam->deflicker_param;
    seq_reg_t *               pRcSeqReg             = &pstRcSeqParam->seq_reg;
    uint32                    u32RcMode;
    uint8                     u8DeflickerMode;
    int                       s32CodecType = pstRcSeqParam->temp.codec_type;

    if (pRcEncParam->pic_width != pstSeqParam->stResParam.u16EncWidthAlign || pRcEncParam->pic_height != pstSeqParam->stResParam.u16EncHeightAlign)
    {
        pRcEncParam->pic_width  = pstSeqParam->stResParam.u16EncWidthAlign;
        pRcEncParam->pic_height = pstSeqParam->stResParam.u16EncHeightAlign;
        *u8NeedSeqChang         = 1;
    }
    if (pRcGopParam->intra_period != pstRcParam->u32IntraPeriod)
    {
        pRcGopParam->intra_period = pstRcParam->u32IntraPeriod;
        *u8NeedSeqChang           = 1;
    }
    if (pRcGopParam->frame_rate.num != pstRcParam->u32SrcFrmRateNum || pRcGopParam->frame_rate.den != pstRcParam->u32SrcFrmRateDen)
    {
        pRcGopParam->frame_rate.num = pstRcParam->u32SrcFrmRateNum;
        pRcGopParam->frame_rate.den = pstRcParam->u32SrcFrmRateDen;
        *u8NeedSeqChang             = 1;
    }
    if (pRcGopParam->gop_size != pstShortTermGopRefSet->s8GopSize)
    {
        pRcGopParam->gop_size = pstShortTermGopRefSet->s8GopSize;
        *u8NeedSeqChang       = 1;
        for (i = 0; i < pRcGopParam->gop_size; i++)
        {
            pRcGopParam->gop_entry[i].pic_type = 1;
            pRcGopParam->gop_entry[i].curr_poc = pstShortTermGopRefSet->stGopRefEntry[i].s8PocInGop;
            pRcGopParam->gop_entry[i].qp       = 32;
        }
    }
    pRcFrameLvParam->rc_init_qp = -1;

    u32RcMode = pstRcParam->eRcMode;
    switch (u32RcMode)
    {
        case E_HAL_RC_MODE_VBR:
            u32RcMode = VBR;
            break;
        case E_HAL_RC_MODE_AVBR:
            u32RcMode = AVBR;
            break;
        case E_HAL_RC_MODE_UBR:
            u32RcMode = UBR;
            break;
        case E_HAL_RC_MODE_CVBR:
            u32RcMode = CVBR;
            break;
        case E_HAL_RC_MODE_FIXQP:
            pRcFrameLvParam->fix_i_qp = pstRcParam->u8IQp;
            pRcFrameLvParam->fix_p_qp = pstRcParam->u8PQp;
            u32RcMode                 = FIXQP;
            break;
        case E_HAL_RC_MODE_CBR:
        default:
            u32RcMode = CBR;
            break;
    }
    if (pRcFrameLvParam->rc_mode != u32RcMode)
    {
        pRcFrameLvParam->rc_mode = u32RcMode;
        *u8NeedSeqChang          = 1;
    }
    if (pRcFrameLvParam->target_rate != pstRcParam->u32BitRate)
    {
        pRcFrameLvParam->target_rate = pstRcParam->u32BitRate;
        *u8NeedSeqChang              = 1;
    }
    if (pRcFrameLvParam->avbr_param.change_pos != pstRcParam->u8ChangePos)
    {
        pRcFrameLvParam->avbr_param.change_pos = pstRcParam->u8ChangePos;
        *u8NeedSeqChang                        = 1;
    }
    if (pRcFrameLvParam->avbr_param.min_still_percent != pstRcParam->u8MinStillPercent)
    {
        pRcFrameLvParam->avbr_param.min_still_percent = pstRcParam->u8MinStillPercent;
        *u8NeedSeqChang                               = 1;
    }
    if (pRcFrameLvParam->avbr_param.md_response_speed != pstRcParam->u8MotionSensitivity)
    {
        pRcFrameLvParam->avbr_param.md_response_speed = pstRcParam->u8MotionSensitivity;
        *u8NeedSeqChang                               = 1;
    }
    if (pRcCvbrParam->long_term_max_bitrate != pstRcParam->u32LongTermMaxBitRate || pRcCvbrParam->long_term_min_bitrate != pstRcParam->u32LongTermMinBitRate
        || pRcCvbrParam->long_term_stats_time != pstRcParam->u32LongTermStatsTime || pRcCvbrParam->short_term_stats_time != pstRcParam->u32ShortTermStatsTime
        || pRcCvbrParam->max_bit_rate != pstRcParam->u32BitRate)
    {
        pRcCvbrParam->long_term_max_bitrate = pstRcParam->u32LongTermMaxBitRate;
        pRcCvbrParam->long_term_min_bitrate = pstRcParam->u32LongTermMinBitRate;
        pRcCvbrParam->long_term_stats_time  = pstRcParam->u32LongTermStatsTime;
        pRcCvbrParam->short_term_stats_time = pstRcParam->u32ShortTermStatsTime;
        pRcCvbrParam->max_bit_rate          = pstRcParam->u32BitRate;
        *u8NeedSeqChang                     = 1;
    }

    pRcFrameLvAdvParam->min_qp             = pstRcParam->u8MinPQp;
    pRcFrameLvAdvParam->max_qp             = pstRcParam->u8MaxPQp;
    pRcFrameLvAdvParam->min_i_qp           = pstRcParam->u8MinIQp;
    pRcFrameLvAdvParam->max_i_qp           = pstRcParam->u8MaxIQp;
    pRcFrameLvAdvParam->ip_qp_delta        = pstRcParam->s8IQPDelta;
    pRcFrameLvAdvParam->max_ip_prop        = pstRcParam->u16MaxIPProp;
    pRcFrameLvAdvParam->max_i_size_bit     = pstRcParam->u32MaxISize * 8;
    pRcFrameLvAdvParam->max_p_size_bit     = pstRcParam->u32MaxPSize * 8;
    pRcFrameLvAdvParam->max_frame_size_bit = 0;

    u8DeflickerMode = pstSeqParam->stDeflickerSeqParam.u8SeqDeflickerEnable ? DEFLICKER_HW_wRC : DEFLICKER_OFF;
    if (pRcDeflickerParam->deflicker_mode != u8DeflickerMode || pRcDeflickerParam->deflicker_rc_strength != pstSeqParam->stDeflickerSeqParam.u8RcDeflickerLevel
        || pRcDeflickerParam->deflicker_hw_strength != pstSeqParam->stDeflickerSeqParam.eDeflickerHwLevel)
    {
        pRcDeflickerParam->deflicker_mode        = u8DeflickerMode;
        pRcDeflickerParam->deflicker_rc_strength = pstSeqParam->stDeflickerSeqParam.u8RcDeflickerLevel;
        pRcDeflickerParam->deflicker_hw_strength = pstSeqParam->stDeflickerSeqParam.eDeflickerHwLevel;
        *u8NeedSeqChang                          = 1;
    }
    pstRcSeqParam->seq.md_sad_param.sad_h_sc_mode = pstSeqParam->stSadInfo.eHScaleDownMode;
    pstRcSeqParam->seq.md_sad_param.sad_v_sc_mode = pstSeqParam->stSadInfo.eVScaleDownMode;

    if (s32CodecType == 1)
    {
        pRcSeqReg->hevc_param.reg_hevc_dbf_en             = !pstSeqParam->stDblkParam.u8DisableDblk;
        pRcSeqReg->hevc_param.reg_hevc_dbf_tc_div2        = pstSeqParam->stDblkParam.s8AlphaOffsetDiv2;
        pRcSeqReg->hevc_param.reg_hevc_dbf_beta_div2      = pstSeqParam->stDblkParam.s8BetaOffsetDiv2;
        pRcSeqReg->hevc_param.reg_hevc_lf_across_slice_en = pstSeqParam->stDblkParam.u8LfCrossSliceBoundaryEnable;
        pRcSeqReg->ven_lambda.reg_ven_chroma_qp_offset    = pstSeqParam->stTransParam.s8CbQpOffset;
    }
    else if (s32CodecType == 2)
    {
        pRcSeqReg->avc_param.reg_avc_dbf_idc           = pstSeqParam->stDblkParam.u8DblkFilterIdc;
        pRcSeqReg->avc_param.reg_avc_dbf_alpha_div2    = pstSeqParam->stDblkParam.s8AlphaOffsetDiv2;
        pRcSeqReg->avc_param.reg_avc_dbf_beta_div2     = pstSeqParam->stDblkParam.s8BetaOffsetDiv2;
        pRcSeqReg->ven_lambda.reg_ven_chroma_qp_offset = pstSeqParam->stTransParam.s8ChromaQpOffset;
    }
    pRcSeqReg->ven_cturc_param.reg_ven_rc_hvs_en  = pstRcParam->u8HvsqpEnable;
    pRcSeqReg->ven_cturc_param.reg_ven_rc_ifbc_en = pstRcParam->u8IfbcEnable;
}

E_CODEC_RET HalVencRcShowVenParaInfo(void *pfnPrint, void *pFile, ST_HalSeqParam *pstSeqParam, void *pstRcSeqAttr)
{
    ss_config_show_ven_para_info(pfnPrint, pFile, pstRcSeqAttr, pstSeqParam->stRegMapBuf.pVirtAddr);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencRcSetSadDefaultParameter(ST_HalSadInfo *pstSadInfo)
{
    pstSadInfo->u8HwThrehold0 = 9;
    pstSadInfo->u8HwThrehold1 = 14;
    pstSadInfo->u8HwThrehold2 = 39;
    pstSadInfo->u8HwThrehold3 = 59;
    pstSadInfo->u8SwThrehold0 = 9;
    pstSadInfo->u8SwThrehold1 = 14;
    pstSadInfo->u8SwThrehold2 = 39;
    pstSadInfo->u8SwThrehold3 = 59;
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencRcGetHalDefaultParam(void *pstVencHalParam, void *pstRcSeqParam, E_VENC_HalDefaultParamType_e eHalDefaultParamType)
{
    if (eHalDefaultParamType == E_VENC_HAL_DEFAULT_PARAM_TYPE_RC)
    {
        return _HalVencRcGetRcDefaultParameter(pstVencHalParam, pstRcSeqParam);
    }
    else if (eHalDefaultParamType == E_VENC_HAL_DEFAULT_PARAM_TYPE_DEFLICKER)
    {
        return _HalVencRcGetDeflickerDefaultParameter(pstVencHalParam);
    }
    else if (eHalDefaultParamType == E_VENC_HAL_DEFAULT_PARAM_TYPE_DBLK)
    {
        return _HalVencRcGetDblkDefaultParameter(pstVencHalParam, pstRcSeqParam);
    }
    else if (eHalDefaultParamType == E_VENC_HAL_DEFAULT_PARAM_TYPE_TRANS)
    {
        return _HalVencRcGetTransDefaultParameter(pstVencHalParam, pstRcSeqParam);
    }
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencRcDone(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, void *pstRcSeqAttr, E_VCODEC_TYPE eVencEngType)
{
    ST_HalCurFrameDoneInfo *pstCurFrameDoneInfo = &pstFrameParam->stCurFrameDoneInfo;
    pic_param_t             stPicParam;

    CamOsMemset(&stPicParam, 0, sizeof(stPicParam));
    stPicParam.end_in.frm_skip_flag      = 0;
    stPicParam.end_in.acc_qp             = pstCurFrameDoneInfo->u32AccQp;
    stPicParam.end_in.real_pic_bit       = pstCurFrameDoneInfo->s32BitStreamSize;
    stPicParam.end_in.real_dist          = pstCurFrameDoneInfo->s64Sse;
    stPicParam.end_in.skip_cnt           = pstCurFrameDoneInfo->u32SkipCnt;
    stPicParam.end_in.acc_gmb            = pstCurFrameDoneInfo->u32AccGmb;
    stPicParam.end_in.p_rc_fw_frame_dump = pstCurFrameDoneInfo->u32RcStatus;
    ss_rc_pic_end(pstRcSeqAttr, &stPicParam);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencRcFire(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, void *pstRcSeqAttr)
{
    venc_rc_seq_param_t *   pstRcSeq            = pstRcSeqAttr;
    seq_param_t *           pstRcSeqParam       = &pstRcSeq->seq_param;
    seq_reg_param_t *       pstRcSeqRegParam    = &pstRcSeq->seq_reg_param;
    ST_HalCurFrameRcInfo *  pstCurFrameRcInfo   = &pstFrameParam->stCurFrameRcInfo;
    ST_HalCurFrameMapInfo * pstCurFrameMapInfo  = &pstFrameParam->stCurFrameMapInfo;
    ST_HalCurFrameDoneInfo *pstCurFrameDoneInfo = &pstFrameParam->stCurFrameDoneInfo;
    ST_HalVencHwReg *       pstHwReg            = pstSeqParam->stRegMapBuf.pVirtAddr;
    frame_param_t *         pstRcFrameParam     = pstCurFrameRcInfo->stAlgLutBuf.pVirtAddr;
    uint8                   u8IsIntra           = pstFrameParam->u16Poc == 0 ? 1 : 0;
    uint8                   u8FrameType;
    pic_param_t *           pstPicParam;
    config_update_reg_in_t *pstUpdateRegIn;
    int                     s32GopEntry;
    int                     i;

    if (pstFrameParam->u16Poc == 0)
    {
        u8FrameType = 1;
    }
    else if (pstSeqParam->stDpbRps.stLongTerm.u16LongTermPeriod && pstFrameParam->u16Poc % pstSeqParam->stDpbRps.stLongTerm.u16LongTermPeriod == 0)
    {
        u8FrameType = 2;
    }
    else
    {
        u8FrameType = 0;
    }

    if (pstSeqParam->u8RcChanged == 1)
    {
        uint8 u8NeedSeqChang = 0;

        HalVencSeqRcFlush(pstRcSeqParam, pstSeqParam, &u8NeedSeqChang);
        pstRcSeqParam->seq.rc_dump.en_dump_param = pstFrameParam->u32FrameCnt == 0;
        if (pstFrameParam->u32FrameCnt == 0 || u8NeedSeqChang)
        {
            if (ss_rc_seq_change(pstRcSeqParam) == -1)
            {
                VenLogE("%s %d. ctx %d. ss_rc_seq_change failed\n", VENC_FILE_NAME, 443, pstSeqParam->u8CtxId);
                return E_CODEC_RET_FAIL;
            }
        }
        pstSeqParam->u8RcChanged = 0;
    }

    pstPicParam    = pstSeqParam->pstRcPicParam;
    pstUpdateRegIn = pstSeqParam->pstRcUpdateRegIn;
    s32GopEntry    = pstFrameParam->u16Poc ? (pstFrameParam->u16Poc - 1) % pstSeqParam->stDpbRps.stShortTermGopRefSet.s8GopSize : 0;
    if (!pstPicParam || !pstUpdateRegIn)
    {
        VenLogE("%s %d. ctx %d. rc parameter buff null ptr\n", VENC_FILE_NAME, 458, pstSeqParam->u8CtxId);
        return E_CODEC_RET_FAIL;
    }

    CamOsMemset(pstPicParam, 0, sizeof(pic_param_t));
    pstPicParam->init_in.frame_type                  = u8FrameType;
    pstPicParam->init_in.enc_order_in_gop            = s32GopEntry;
    pstPicParam->init_in.qp_offset                   = pstCurFrameRcInfo->s8QpOffset;
    pstPicParam->init_in.roi_map_param.roi_qp_map_en = pstCurFrameMapInfo->u8QpMapEnable;
    pstPicParam->init_in.roi_map_param.roi_qp_mode   = pstCurFrameMapInfo->u8QpMode;
    pstPicParam->init_in.roi_map_param.roi_cnt       = pstCurFrameDoneInfo->u16RoiCnt;
    pstPicParam->init_in.ubr_param.user_target_bits  = pstCurFrameRcInfo->u32TargetBit;
    pstPicParam->init_in.ubr_param.user_slice_qp     = pstCurFrameRcInfo->u8SliceQp;
    if (pstSeqParam->stSadInfo.u8FrmValidSadResult)
    {
        for (i = 0; i < 5; i++)
        {
            pstPicParam->init_in.md_sad_hist.sad_hist[i] += pstCurFrameDoneInfo->u16SadPercent[i];
        }
        pstPicParam->init_in.md_sad_hist.sad_hist_available = 1;
    }
    else
    {
        pstPicParam->init_in.md_sad_hist.sad_hist_available = 0;
    }
    if (ss_rc_pic_init(pstRcSeqParam, pstPicParam) == -1)
    {
        VenLogE("%s %d. ctx %d. ss_rc_pic_init failed\n", VENC_FILE_NAME, 487, pstSeqParam->u8CtxId);
        return E_CODEC_RET_FAIL;
    }

    CamOsMemset(pstUpdateRegIn, 0, sizeof(config_update_reg_in_t));
    pstRcSeqRegParam->p_frame_param            = pstCurFrameRcInfo->stAlgLutBuf.pVirtAddr;
    pstUpdateRegIn->is_intra                   = u8IsIntra;
    pstUpdateRegIn->ref_buf_map_available      = pstFrameParam->pstRefBufMap != NULL;
    pstUpdateRegIn->deflicker_force_gop_enable = 0;
    pstUpdateRegIn->iso_level                  = pstFrameParam->u32IsoLevel;
    pstUpdateRegIn->last_frame_bw              = pstCurFrameDoneInfo->u32Bw;
    ss_config_update_reg_params(pstRcSeqParam, pstHwReg, pstRcSeqRegParam, &pstPicParam->init_out, pstUpdateRegIn, pstCurFrameDoneInfo->u32RcStatus);

    pstCurFrameRcInfo->u8SliceQp        = pstHwReg->stRegVen0.reg_ven_qp;
    pstCurFrameRcInfo->u32TargetBit     = pstRcFrameParam->ctufw_rc_param.reg_ven_rc_pic_target_bits;
    pstCurFrameRcInfo->u8IfbcLevel0Flag = pstHwReg->stRegVen0.reg_ven_deflicker_enable;
    if (pstHwReg->stRegVen0.reg_ven_scaling_list_mode == 2)
    {
        VenLogW("not support scaling list 2\n");
        pstHwReg->stRegVen0.reg_ven_scaling_list_mode = 0;
    }
    pstCurFrameRcInfo->u8ScalingListMode = pstHwReg->stRegVen0.reg_ven_scaling_list_mode;
    pstCurFrameRcInfo->s8QpOffset        = 0;

    if (pstSeqParam->funcFlushCacheCb)
    {
        pstSeqParam->funcFlushCacheCb(pstCurFrameRcInfo->stAlgLutBuf.pVirtAddr, pstCurFrameRcInfo->stAlgLutBuf.u32Size);
    }
    else
    {
        CamOsMemFlush(pstCurFrameRcInfo->stAlgLutBuf.pVirtAddr, pstCurFrameRcInfo->stAlgLutBuf.u32Size);
    }
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencRcSeqInit(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, void *pstRcSeqAttr, uint8 u8DumpRcFlag, uint8 *u8DumpPath)
{
    seq_param_t *pstRcSeqParam  = pstRcSeqAttr;
    uint8        u8NeedSeqChang = 0;

    pstRcSeqParam->seq.gop_param.intra_qp = 32;
    if (u8DumpRcFlag == 1)
    {
        CamOsMemset(g_u8DumpFilePath, 0, sizeof(g_u8DumpFilePath));
        CamOsSnprintf(g_u8DumpFilePath, sizeof(g_u8DumpFilePath), "%s%s", u8DumpPath, "/frame_rc.cfg");
        pstRcSeqParam->seq.rc_dump.dump_file     = g_u8DumpFilePath;
        pstRcSeqParam->seq.rc_dump.en_dump_param = u8DumpRcFlag;
    }
    HalVencSeqRcFlush(pstRcSeqParam, pstSeqParam, &u8NeedSeqChang);
    if (ss_rc_seq_init(pstRcSeqParam) == -1)
    {
        VenLogE("%s %d. ss_rc_seq_init failed\n", VENC_FILE_NAME, 547);
        return E_CODEC_RET_FAIL;
    }
    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _HalVencRcReadCfg(uint8 *pu8CfgPath, char **ppCfgBuf)
{
    CamFsFd tFd;
    char *  pCfgBuf;
    int     s32FileSize;

    if (CamFsOpen(&tFd, (char *)pu8CfgPath, CAM_FS_O_RDONLY, 0644) != CAM_FS_OK)
    {
        VenLogE("open rc config %s fail\n", pu8CfgPath);
        return E_CODEC_RET_FAIL;
    }
    CamFsSeek(tFd, 0, CAM_FS_SEEK_SET);
    s32FileSize = CamFsSeek(tFd, 0, CAM_FS_SEEK_END);
    if (s32FileSize <= 0)
    {
        VenLogE("seek rc config %s fail\n", pu8CfgPath);
        CamFsClose(tFd);
        return E_CODEC_RET_FAIL;
    }
    VEN_MEM_ALLOC(pCfgBuf, s32FileSize + 1, 579);
    if (!pCfgBuf)
    {
        CamFsClose(tFd);
        return E_CODEC_RET_FAIL;
    }
    CamFsSeek(tFd, 0, CAM_FS_SEEK_SET);
    if (CamFsRead(tFd, pCfgBuf, s32FileSize) <= 0)
    {
        VenLogE("read rc config %s fail\n", pu8CfgPath);
        VEN_MEM_FREE(pCfgBuf, 585);
        CamFsClose(tFd);
        return E_CODEC_RET_FAIL;
    }
    *ppCfgBuf = pCfgBuf;
    CamFsClose(tFd);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencRcInit(E_VCODEC_TYPE eVencEngType, ST_HalSeqParam *pstSeqParam, void **ppstRcSeqAttr, ST_HalFrameParam *pstFrameParam, uint8 *pu8CfgPath)
{
    venc_rc_seq_param_t *   pstRcSeqParam;
    pic_param_t *           pstPicParam;
    config_update_reg_in_t *pstUpdateRegIn;
    ST_HalVencHwReg *       pstHwReg = pstSeqParam->stRegMapBuf.pVirtAddr;
    uint8                   u8CtxId  = pstSeqParam->u8CtxId;
    char *                  pCfgBuf  = NULL;
    int                     s32CodecType;

    VEN_MEM_ALLOC(pstRcSeqParam, sizeof(venc_rc_seq_param_t), 610);
    if (!pstRcSeqParam)
    {
        VenLogE("[%s_%d]memory alloc pstRcSeqParam fail\n", __FUNCTION__, 613);
        return E_CODEC_RET_FAIL;
    }
    VEN_MEM_ALLOC(pstPicParam, sizeof(pic_param_t), 617);
    if (!pstPicParam)
    {
        VenLogE("[%s_%d]memory alloc pstPicParam fail\n", __FUNCTION__, 620);
        goto free_seq;
    }
    VEN_MEM_ALLOC(pstUpdateRegIn, sizeof(config_update_reg_in_t), 623);
    if (!pstUpdateRegIn)
    {
        VenLogE("[%s_%d]memory alloc pstUpdateRegIn fail\n", __FUNCTION__, 626);
        goto free_pic;
    }
    pstSeqParam->pstRcPicParam    = pstPicParam;
    pstSeqParam->pstRcUpdateRegIn = pstUpdateRegIn;

    if (eVencEngType == E_VCODEC_TYPE_ENC_AVC)
    {
        s32CodecType = 2;
    }
    else if (eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
    {
        s32CodecType = 1;
    }
    else
    {
        s32CodecType = 0;
    }
    ss_rc_init(&pstRcSeqParam->seq_param, s32CodecType);
    *ppstRcSeqAttr = pstRcSeqParam;

    if (_HalVencRcReadCfg(pu8CfgPath, &pCfgBuf) != E_CODEC_RET_SUCCESS)
    {
        goto free_reg_in;
    }
    pstRcSeqParam->seq_reg_param.p_frame_param = pstFrameParam->stCurFrameRcInfo.stAlgLutBuf.pVirtAddr;
    ss_config_get_default_params(&pstRcSeqParam->seq_param, &pstRcSeqParam->seq_reg_param, pstHwReg, pCfgBuf, u8CtxId, 1);
    pstSeqParam->u8TransformSkip     = pstRcSeqParam->seq_param.seq_reg.hevc_param.reg_hevc_transform_skip_en;
    pstSeqParam->u8IntraStrongSmooth = pstRcSeqParam->seq_param.seq_reg.hevc_param.reg_hevc_strong_filter_en;
    pstSeqParam->u8SaoEnFlag         = pstRcSeqParam->seq_param.seq_reg.hevc_param.reg_hevc_sao_en;
    VEN_MEM_FREE(pCfgBuf, 674);
    return E_CODEC_RET_SUCCESS;

free_reg_in:
    pstSeqParam->pstRcUpdateRegIn = NULL;
    VEN_MEM_FREE(pstUpdateRegIn, 679);
free_pic:
    pstSeqParam->pstRcPicParam = NULL;
    VEN_MEM_FREE(pstPicParam, 682);
free_seq:
    *ppstRcSeqAttr = NULL;
    VEN_MEM_FREE(pstRcSeqParam, 685);
    return E_CODEC_RET_FAIL;
}

static uint8 _HalVencRcCfgMatchHeader(ST_HalSeqParam *pstSeqParam, int s32CodecType, seq_reg_t *pstSeqReg)
{
    if (s32CodecType == 1)
    {
        if (pstSeqReg->hevc_param.reg_hevc_dbf_en != !pstSeqParam->stDblkParam.u8DisableDblk
            || pstSeqReg->hevc_param.reg_hevc_dbf_tc_div2 != pstSeqParam->stDblkParam.s8AlphaOffsetDiv2
            || pstSeqReg->hevc_param.reg_hevc_dbf_beta_div2 != pstSeqParam->stDblkParam.s8BetaOffsetDiv2
            || pstSeqReg->ven_lambda.reg_ven_chroma_qp_offset != pstSeqParam->stTransParam.s8CbQpOffset
            || pstSeqReg->hevc_param.reg_hevc_lf_across_slice_en != pstSeqParam->stDblkParam.u8LfCrossSliceBoundaryEnable
            || pstSeqReg->hevc_param.reg_hevc_transform_skip_en != pstSeqParam->u8TransformSkip
            || pstSeqReg->hevc_param.reg_hevc_strong_filter_en != pstSeqParam->u8IntraStrongSmooth
            || pstSeqReg->hevc_param.reg_hevc_sao_en != pstSeqParam->u8SaoEnFlag)
        {
            VenLogE("Hevc reg set conflict with header, set rc cfg fail.\n");
            return 0;
        }
    }
    else if (s32CodecType == 2)
    {
        if (pstSeqReg->avc_param.reg_avc_dbf_idc != pstSeqParam->stDblkParam.u8DblkFilterIdc
            || pstSeqReg->avc_param.reg_avc_dbf_alpha_div2 != pstSeqParam->stDblkParam.s8AlphaOffsetDiv2
            || pstSeqReg->avc_param.reg_avc_dbf_beta_div2 != pstSeqParam->stDblkParam.s8BetaOffsetDiv2
            || pstSeqReg->ven_lambda.reg_ven_chroma_qp_offset != pstSeqParam->stTransParam.s8ChromaQpOffset)
        {
            VenLogE("Avc reg set conflict with header, set rc cfg fail.\n");
            return 0;
        }
    }
    return 1;
}

E_CODEC_RET HalVencRcSetVenParaCfgUpdatePath(ST_HalSeqParam *pstSeqParam, void *pstRcSeqAttr, ST_HalFrameParam *pstFrameParam, uint8 *pu8CfgPath)
{
    venc_rc_seq_param_t *pstOldRcSeqParam;
    frame_param_t *      pstOldFrameParam;
    ST_HalVencHwReg *    pstOldHwReg;
    frame_param_t *      pstRcFrameParam = pstFrameParam->stCurFrameRcInfo.stAlgLutBuf.pVirtAddr;
    E_CODEC_RET          eRet            = E_CODEC_RET_SUCCESS;
    venc_rc_seq_param_t *pstRcSeqParam = pstRcSeqAttr;
    seq_reg_t *          pstSeqReg     = &pstRcSeqParam->seq_param.seq_reg;
    ST_HalVencHwReg *    pstHwReg      = pstSeqParam->stRegMapBuf.pVirtAddr;
    uint8                u8CtxId       = pstSeqParam->u8CtxId;
    char *               pCfgBuf       = NULL;

    if (_HalVencRcReadCfg(pu8CfgPath, &pCfgBuf) != E_CODEC_RET_SUCCESS)
    {
        return E_CODEC_RET_FAIL;
    }
    VEN_MEM_ALLOC(pstOldRcSeqParam, sizeof(venc_rc_seq_param_t) + sizeof(frame_param_t) + sizeof(ST_HalVencHwReg), 716);
    if (!pstOldRcSeqParam)
    {
        VEN_MEM_FREE(pCfgBuf, 721);
        return E_CODEC_RET_FAIL;
    }
    pstOldFrameParam  = (frame_param_t *)(pstOldRcSeqParam + 1);
    pstOldHwReg       = (ST_HalVencHwReg *)(pstOldFrameParam + 1);
    *pstOldRcSeqParam = *pstRcSeqParam;
    CamOsMemcpy(pstOldFrameParam, pstRcFrameParam, sizeof(frame_param_t));
    CamOsMemcpy(pstOldHwReg, pstHwReg, sizeof(ST_HalVencHwReg));

    pstRcSeqParam->seq_reg_param.p_frame_param = pstRcFrameParam;
    ss_config_get_default_params(&pstRcSeqParam->seq_param, &pstRcSeqParam->seq_reg_param, pstHwReg, pCfgBuf, u8CtxId, 0);
    VEN_MEM_FREE(pCfgBuf, 721);
    if (!_HalVencRcCfgMatchHeader(pstSeqParam, pstRcSeqParam->seq_param.temp.codec_type, pstSeqReg))
    {
        pstRcSeqParam->seq_param.seq = pstOldRcSeqParam->seq_param.seq;
        *pstSeqReg                   = pstOldRcSeqParam->seq_param.seq_reg;
        pstRcSeqParam->seq_reg_param = pstOldRcSeqParam->seq_reg_param;
        CamOsMemcpy(pstRcFrameParam, pstOldFrameParam, sizeof(frame_param_t));
        CamOsMemcpy(pstHwReg, pstOldHwReg, sizeof(ST_HalVencHwReg));
        eRet = E_CODEC_RET_FAIL;
    }
    VEN_MEM_FREE(pstOldRcSeqParam, 748);
    return eRet;
}

E_CODEC_RET HalVencRcOutputVenParaCfg(ST_HalSeqParam *pstSeqParam, void *pstRcSeqAttr, void *pFd)
{
    venc_rc_seq_param_t *pstRcSeqParam = pstRcSeqAttr;
    E_CODEC_RET          eRet          = E_CODEC_RET_SUCCESS;
    char *               pDumpBuf;
    int                  s32Ret;
    int                  s32Len;

    VEN_MEM_ALLOC(pDumpBuf, SS_CONFIG_DUMP_BUF_SIZE, 764);
    if (!pDumpBuf)
    {
        return E_CODEC_RET_FAIL;
    }
    s32Ret = ss_config_dump_params(&pstRcSeqParam->seq_param, &pstRcSeqParam->seq_reg_param, pDumpBuf);
    s32Len = CamOsStrlen(pDumpBuf);
    if (s32Ret || !s32Len)
    {
        VenLogE("dump rc params failed, ret=%d, len=%d\n", s32Ret, s32Len);
        eRet = E_CODEC_RET_FAIL;
    }
    else if (CamFsWrite(*(CamFsFd *)pFd, pDumpBuf, s32Len) != s32Len)
    {
        VenLogE("write rc params failed\n");
        eRet = E_CODEC_RET_FAIL;
    }
    VEN_MEM_FREE(pDumpBuf, 781);
    return eRet;
}

E_CODEC_RET HalVencRcEncode(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, void *pstRcSeqAttr, E_VCODEC_TYPE eVencEngType)
{
    venc_rc_seq_param_t *   pstRcSeqParam    = pstRcSeqAttr;
    uint8                   u8ReEncodeEnable = pstSeqParam->stFrmThrParam.u32IFrmSizeThr || pstSeqParam->stFrmThrParam.u32PFrmSizeThr;
    uint8                   u8MaxQp          = pstFrameParam->u16Poc == 0 ? pstSeqParam->stRcParam.u8MaxIQp : pstSeqParam->stRcParam.u8MaxPQp;
    ST_HalVencHwReg *       pstHwReg;
    ST_HalVencHwReg *       pstReEncodeHwReg;
    pic_param_t *           pstPicParam;
    config_update_reg_in_t *pstUpdateRegIn;
    int                     i;

    if (u8ReEncodeEnable)
    {
        pstPicParam    = pstSeqParam->pstRcPicParam;
        pstUpdateRegIn = pstSeqParam->pstRcUpdateRegIn;
        if (!pstPicParam || !pstUpdateRegIn)
        {
            VenLogE("%s %d. ctx %d. rc parameter buff null ptr\n", VENC_FILE_NAME, 811, pstSeqParam->u8CtxId);
            return E_CODEC_RET_FAIL;
        }
        pstHwReg = pstSeqParam->stRegMapBuf.pVirtAddr;
        for (i = 0; i < 4; i++)
        {
            pstReEncodeHwReg = pstSeqParam->stReEncodeRegMapBuf[i].pVirtAddr;
            CamOsMemcpy(pstReEncodeHwReg, pstHwReg, sizeof(ST_HalVencHwReg));
            if (pstPicParam->init_out.pic_qp >= u8MaxQp)
            {
                break;
            }
            pstPicParam->init_out.pic_qp =
                pstPicParam->init_out.pic_qp + HAL_VENC_RC_REENCODE_QP_STEP > u8MaxQp ? u8MaxQp : pstPicParam->init_out.pic_qp + HAL_VENC_RC_REENCODE_QP_STEP;
            pstUpdateRegIn->is_re_encode = 1;
            ss_config_update_reg_params(&pstRcSeqParam->seq_param, pstReEncodeHwReg, &pstRcSeqParam->seq_reg_param, &pstPicParam->init_out, pstUpdateRegIn,
                                        pstFrameParam->stCurFrameDoneInfo.u32RcStatus);
            if (eVencEngType != E_VCODEC_TYPE_ENC_AV1)
            {
                pstReEncodeHwReg->stRegVen0.reg_ven_header_init_adr      = pstSeqParam->stReEncodeDumpBuf[i].u64PhyAddr >> 4;
                pstReEncodeHwReg->stRegVen0.reg_ven_header_init_len_min1 = pstFrameParam->u16ReEncodeHeaderLen[i] - 1;
                if (eVencEngType == E_VCODEC_TYPE_ENC_AVC && pstSeqParam->stProfileFeature.u8EntropyMode != 1 && pstFrameParam->u16ReEncodeHeaderLen[i] % 8 != 0)
                {
                    pstReEncodeHwReg->stRegVen0.reg_ven_header_bit_len_rbsp = pstFrameParam->u16ReEncodeHeaderLen[i] / 8 * 8 - 16;
                }
                else
                {
                    pstReEncodeHwReg->stRegVen0.reg_ven_header_bit_len_rbsp = pstFrameParam->u16ReEncodeHeaderLen[i] - 24;
                }
            }
            pstReEncodeHwReg->stRegVen0.reg_ven_dtcm0_init_emi_adr  = pstSeqParam->stReEncodeRiscvFrameBuf[i].u64PhyAddr >> 4;
            pstReEncodeHwReg->stRegVen0.reg_ven_dtcm0_init_len_min1 = (pstSeqParam->stReEncodeRiscvFrameBuf[i].u32Size >> 2) - 1;
            pstReEncodeHwReg->stRegVen0.reg_ven_reg_init_adr        = pstSeqParam->stReEncodeRegMapBuf[i].u64PhyAddr >> 4;
            if (pstSeqParam->funcFlushCacheCb)
            {
                pstSeqParam->funcFlushCacheCb(pstSeqParam->stReEncodeRegMapBuf[i].pVirtAddr, pstSeqParam->stReEncodeRegMapBuf[i].u32Size);
            }
            else
            {
                CamOsMemFlush(pstSeqParam->stReEncodeRegMapBuf[i].pVirtAddr, pstSeqParam->stReEncodeRegMapBuf[i].u32Size);
            }
        }
        pstFrameParam->stCurFrameRcInfo.u8MaxReEncodeTimes = i;
    }
    return E_CODEC_RET_SUCCESS;
}
