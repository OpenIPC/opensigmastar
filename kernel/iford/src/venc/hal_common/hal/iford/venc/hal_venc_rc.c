#include "inc/hal_venc_rc.h"
#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "rate_control/frame_rc/source/config/ss_config_log.h"
#include "rate_control/source/frame_rc/ss_rc.h"
#include "rate_control/source/frame_rc/et/ss_et_calc.h"
#include "../../common/inc/hal_math.h"
#include "rate_control/source/frame_rc/bw/ss_calc_bw.h"
#include "rate_control/source/frame_rc/deflicker/ss_deflicker_calc.h"

extern uint16 g_u16BwLv;
unsigned int ss_deflicker_motion_sad_calcSADFactor(unsigned int h_scale_mode, unsigned int v_scale_mode, int scale_w, int scale_h, unsigned int *prightfactor, unsigned int *pbottomfactor, unsigned int *plastfactor);
uint32 HalVcodecMathUintClip3(uint32 u32Low, uint32 u32High, uint32 u32Value);
int HalVcodecMathIntMax(int s32A, int s32B);

static void HalVencSeqRcFlush(seq_param_t *pstRcSeqParam, ST_HalSeqParam *pstSeqParam, uint8 *u8NeedSeqChang);

#define VENC_FILE_NAME "hal_venc_rc.c"

#define HAL_VENC_RC_REENCODE_QP_STEP 4


uint32          g_u32RcLogLevel;
uint32          g_u32RcLogCtx;

static E_CODEC_RET _HalVencRcGetRcDefaultParameter(ST_HalRcParam *pstVencRcParam)
{
    int iVar1;

    pstVencRcParam->u8ChangePos = 'P';
    iVar1 = HalVcodecMathIntMax(0x32,0x23);
    pstVencRcParam->u8MaxIQp = '0';
    pstVencRcParam->u8MinIQp = '\f';
    pstVencRcParam->u8MaxPQp = '0';
    pstVencRcParam->u8MinPQp = '\f';
    pstVencRcParam->u8MotionSensitivity = 'd';
    pstVencRcParam->u8MinStillPercent = (uint8)iVar1;
    pstVencRcParam->s8IQPDelta = 0;
    pstVencRcParam->u16MaxIPProp = 0;
    pstVencRcParam->u32MaxISize = 0;
    pstVencRcParam->u32MaxPSize = 0;
    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _HalVencRcGetDeflickerDefaultParameter(ST_HalDeflickerSeqParam *pstVencDeflickerParam)
{
    pstVencDeflickerParam->eDeflickerHwLevel  = 0x5;
    pstVencDeflickerParam->u8RcDeflickerLevel = 6;
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencRcDone(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, void *pstRcSeqAttr, E_VCODEC_TYPE eVencEngType)
{
    u32 uVar1;
    u32 uVar2;
    uint32 uVar3;
    u32 uVar4;
    u32 uVar5;
    u32 uVar6;
    u32 a;
    int32 iVar7;
    pic_param_t stPicParam;
    seq_param_t *pstRcSeqParam = pstRcSeqAttr;

    if (eVencEngType == E_VCODEC_TYPE_ENC_AVC)
    {
        uVar4 = 0x10;
        uVar6 = 0x20;
    }
    else
    {
        if (eVencEngType != E_VCODEC_TYPE_ENC_HEVC)
        {
            VenLogE("%s %d. codec type %d error\n","hal_venc_rc.c",0x70,eVencEngType);
            return E_CODEC_RET_FAIL;
        }
        uVar4 = 0x20;
        uVar6 = 0x40;
    }
    uVar1 = ((u32)((pstSeqParam->stResParam.u16EncWidthAlign - 1) + uVar6) / (u32)(uVar6));
    uVar1 = ((u32)(uVar6 * uVar1) / (u32)(uVar6));
    uVar2 = ((u32)((pstSeqParam->stResParam.u16EncHeightAlign - 1) + uVar6) / (u32)(uVar6));
    uVar6 = ((u32)(uVar6 * uVar2) / (u32)(uVar6));
    a = pstFrameParam->stCurFrameDoneInfo.u32AccGmb;
    uVar2 = ((u32)(a) / (u32)(uVar6 * uVar1));
    pstFrameParam->stCurFrameRcInfo.u32ExGrad = uVar2;
    if (uVar6 * uVar1 <= a)
    {
        uVar3 = HalVcodecMathUintClip3(0,0x3ff,uVar2);
        pstFrameParam->stCurFrameRcInfo.u32GradScalingList = uVar3;
    }
    if ((pstSeqParam->stRcParam.eRcMode != E_HAL_RC_MODE_FIXQP) && (uVar6 = (u32)pstFrameParam->u8ForceSkip, uVar6 == 0))
    {
        uVar3 = pstFrameParam->stCurFrameDoneInfo.u32SkipCnt;
        iVar7 = pstFrameParam->stCurFrameDoneInfo.s32BitStreamSize;
        uVar1 = ((u32)((pstSeqParam->stResParam.u16EncWidthAlign + 0x1f) & 0xffffffe0) / (u32)(uVar4));
        uVar4 = ((u32)((pstSeqParam->stResParam.u16EncHeightAlign + 0x1f) & 0xffffffe0) / (u32)(uVar4));
        uVar4 = ((u32)(pstFrameParam->stCurFrameDoneInfo.u32AccQp + (uVar4 * uVar1 >> 1)) / (u32)(uVar4 * uVar1));
        uVar5 = *(u32 *)((int)&pstFrameParam->stCurFrameDoneInfo.s64Sse + 4);
        *(int *)&pstFrameParam->stCurFrameDoneInfo.s64RealDist = (int)pstFrameParam->stCurFrameDoneInfo.s64Sse;
        *(u32 *)((int)&pstFrameParam->stCurFrameDoneInfo.s64RealDist + 4) = uVar5;
        pstFrameParam->stCurFrameDoneInfo.s32DoneAvgQp = uVar4;
        CamOsMemset(&stPicParam,0,0x70);
        stPicParam.end_in.avg_qp = pstFrameParam->stCurFrameDoneInfo.s32DoneAvgQp;
        stPicParam.end_in.real_dist = pstFrameParam->stCurFrameDoneInfo.s64RealDist;
        stPicParam.end_in.pic_grad_curr = pstFrameParam->stCurFrameRcInfo.u32ExGrad;
        pstFrameParam->stCurFrameRcInfo.u8NextHvsLevel = pstFrameParam->stCurFrameDoneInfo.u8NextHvsLevel;
        stPicParam.end_in.avg_qp_precision = uVar6;
        stPicParam.end_in.qp_pic_bit = iVar7;
        stPicParam.end_in.real_pic_bit = iVar7;
        stPicParam.end_in.frm_skip_flag = uVar6;
        stPicParam.end_in.skip_rate = uVar3;
        ss_rc_pic_end(pstRcSeqParam,&stPicParam);
        pstFrameParam->stCurFrameDoneInfo.u8FrameBitsExceed = pstRcSeqParam->seq.frame_lv_advance_param.max_frame_size_bit < (u32)pstFrameParam->stCurFrameDoneInfo.s32BitStreamSize;
    }
    return E_CODEC_RET_SUCCESS;
}

static void HalVencSeqRcFlush(seq_param_t *pstRcSeqParam, ST_HalSeqParam *pstSeqParam, uint8 *u8NeedSeqChang)
{
    s8 cVar1;
    u32 uVar2;
    u32 uVar3;
    uint32 uVar4;
    fw_gop_entry_t *pfVar5;
    int iVar6;
    u32 uVar7;
    u32 uVar8;
    uint32 uVar9;
    deflicker_rc_params_t stDeflickerRcParam;

    uVar2 = (u32)pstSeqParam->stDeflickerSeqParam.u8RcDeflickerLevel;
    uVar7 = (u32)pstSeqParam->stResParam.u16EncWidthAlign;
    if (9 < uVar2)
        uVar2 = 10;
    if ((pstRcSeqParam->seq.enc_param.pic_width != uVar7) || (pstRcSeqParam->seq.enc_param.pic_height != (u32)pstSeqParam->stResParam.u16EncHeightAlign ))
    {
        pstRcSeqParam->seq.enc_param.pic_width = uVar7;
        pstRcSeqParam->seq.enc_param.pic_height = (u32)pstSeqParam->stResParam.u16EncHeightAlign;
        *u8NeedSeqChang = 1;
    }
    uVar3 = pstRcSeqParam->seq.frame_lv_param.initial_buf_level;
    pstRcSeqParam->seq.frame_lv_advance_param.advance_options = (int)pstSeqParam->stProcAdvanceRcParam.s8AdvanceOptions;
    uVar8 = (u32)pstSeqParam->stProcAdvanceRcParam.s8VbvBufferInitLevel;
    if (uVar3 != uVar8)
    {
        pstRcSeqParam->seq.frame_lv_param.initial_buf_level = uVar8;
        *u8NeedSeqChang = 1;
    }
    uVar3 = pstRcSeqParam->seq.frame_lv_param.bit_tolerance;
    pstRcSeqParam->seq.frame_lv_param.rc_init_qp = (int)pstSeqParam->stProcAdvanceRcParam.s8IntitalQp;
    pstRcSeqParam->seq.frame_lv_param.max_dec_qp = (int)pstSeqParam->stProcAdvanceRcParam.s8MaxDecQp;
    pstRcSeqParam->seq.frame_lv_param.max_inc_qp = (int)pstSeqParam->stProcAdvanceRcParam.s8MaxIncQp;
    uVar8 = (u32)pstSeqParam->stProcAdvanceRcParam.s8BitTolerance;
    if (uVar3 != uVar8)
    {
        pstRcSeqParam->seq.frame_lv_param.bit_tolerance = uVar8;
        *u8NeedSeqChang = 1;
    }
    pstRcSeqParam->seq.frame_lv_advance_param.i_bit_refer_pre_period = (int)pstSeqParam->stProcAdvanceRcParam.s8IBitReferPeriod;
    pstRcSeqParam->seq.frame_lv_advance_param.deflicker_mode = (u32)(pstSeqParam->stDeflickerSeqParam.u8SeqDeflickerEnable != 0);
    ss_get_deflicker_rc_param(uVar2,&stDeflickerRcParam);
    uVar4 = pstRcSeqParam->seq.gop_param.intra_period;
    pstRcSeqParam->seq.frame_lv_advance_param.quality_style = (int)pstSeqParam->stProcAdvanceRcParam.s8QualityStyle;
    pstRcSeqParam->seq.frame_lv_advance_param.deflicker_min_intra_bit_ratio = stDeflickerRcParam.min_intra_bit_ratio;
    pstRcSeqParam->seq.frame_lv_advance_param.deflicker_min_intra_bit_ratio_ex = (u32)pstSeqParam->stDeflickerSeqParam.u8DeflickerRcMinIntraBitRatioEx;
    pstRcSeqParam->seq.frame_lv_advance_param.deflicker_max_ip_dec_qp = stDeflickerRcParam.max_ip_dec_qp;
    pstRcSeqParam->seq.frame_lv_advance_param.deflicker_max_ip_inc_qp = stDeflickerRcParam.max_ip_inc_qp;
    uVar9 = pstSeqParam->stRcParam.u32IntraPeriod;
    if (uVar4 != uVar9)
    {
        pstRcSeqParam->seq.gop_param.intra_period = uVar9;
        *u8NeedSeqChang = 1;
    }
    uVar4 = pstSeqParam->stRcParam.u32SrcFrmRateNum;
    if ((pstRcSeqParam->seq.gop_param.frame_rate.num != uVar4) || (pstRcSeqParam->seq.gop_param.frame_rate.den != pstSeqParam->stRcParam.u32SrcFrmRateDen))
    {
        pstRcSeqParam->seq.gop_param.frame_rate.num = uVar4;
        pstRcSeqParam->seq.gop_param.frame_rate.den = pstSeqParam->stRcParam.u32SrcFrmRateDen;
        *u8NeedSeqChang = 1;
    }
    uVar3 = (u32)pstSeqParam->stDpbRps.stShortTermGopRefSet.s8GopSize;
    if (pstRcSeqParam->seq.gop_param.gop_size != uVar3)
    {
        pstRcSeqParam->seq.gop_param.gop_size = uVar3;
        *u8NeedSeqChang = 1;
        uVar8 = pstRcSeqParam->seq.gop_param.gop_size;
        pfVar5 = pstRcSeqParam->seq.gop_param.gop_entry;
        for (uVar3 = 0; uVar3 != uVar8; uVar3 = uVar3 + 1)
        {
            cVar1 = pstSeqParam->stDpbRps.stShortTermGopRefSet.stGopRefEntry[uVar3].s8PocInGop;
            pfVar5->pic_type = 1;
            pfVar5->curr_poc = (int)cVar1;
            pfVar5->qp = 0x20;
            pfVar5 = pfVar5 + 1;
        }
    }
    switch (pstSeqParam->stRcParam.eRcMode)
    {
        case E_HAL_RC_MODE_VBR:
            uVar3 = (u32)pstSeqParam->stProcAdvanceRcParam.s8LambdaCalAlg;
            iVar6 = 1;
            break;
        case E_HAL_RC_MODE_AVBR:
            iVar6 = 2;
            pstRcSeqParam->seq.frame_lv_param.avbr_bitrate_mode = 0;
            uVar3 = (u32)pstSeqParam->stProcAdvanceRcParam.s8LambdaCalAlg;
            break;
        default:
            uVar3 = (u32)pstSeqParam->stProcAdvanceRcParam.s8LambdaCalAlg;
            iVar6 = 0;
            break;
        case E_HAL_RC_MODE_CVBR:
            uVar3 = (u32)pstSeqParam->stProcAdvanceRcParam.s8LambdaCalAlg;
            iVar6 = 3;
            break;
        case E_HAL_RC_MODE_FIXQP:
            uVar3 = 0;
            iVar6 = -1;
    }
    if ((pstRcSeqParam->seq.frame_lv_param.rc_mode != iVar6) || (pstRcSeqParam->seq.enc_advance_param.lambda_cal_alg != uVar3))
    {
        pstRcSeqParam->seq.enc_advance_param.lambda_cal_alg = uVar3;
        pstRcSeqParam->seq.frame_lv_param.rc_mode = iVar6;
        *u8NeedSeqChang = 1;
    }
    uVar3 = pstRcSeqParam->seq.frame_lv_param.target_rate;
    pstRcSeqParam->seq.enc_advance_param.lambda_factor_i = (int)pstSeqParam->stProcAdvanceRcParam.s8LambdaFactorI;
    pstRcSeqParam->seq.enc_advance_param.lambda_factor_p = (int)pstSeqParam->stProcAdvanceRcParam.s8LambdaFactorP;
    uVar8 = pstSeqParam->stRcParam.u32BitRate;
    if (uVar3 != uVar8)
    {
        pstRcSeqParam->seq.frame_lv_param.target_rate = uVar8;
        *u8NeedSeqChang = 1;
    }
    uVar3 = pstSeqParam->stProcAdvanceRcParam.s32VbvBufferSize;
    if (uVar3 == 0)
    {
        uVar2 = ((u32)(pstSeqParam->stRcParam.u32SrcFrmRateDen * 1000) / (u32)(pstSeqParam->stRcParam.u32SrcFrmRateNum));
        uVar3 = HalVcodecMathIntClip3(10,25000,uVar2 * pstSeqParam->stRcParam.u32IntraPeriod);
    }
    if (pstRcSeqParam->seq.frame_lv_param.initial_delay != uVar3)
    {
        pstRcSeqParam->seq.frame_lv_param.initial_delay = uVar3;
        *u8NeedSeqChang = 1;
    }
    uVar2 = (u32)pstSeqParam->stRcParam.u8ChangePos;
    if (pstRcSeqParam->seq.frame_lv_param.change_pos != uVar2)
    {
        pstRcSeqParam->seq.frame_lv_param.change_pos = uVar2;
        *u8NeedSeqChang = 1;
    }
    uVar2 = (u32)pstSeqParam->stRcParam.u8MinStillPercent;
    if (pstRcSeqParam->seq.frame_lv_param.min_still_percent != uVar2)
    {
        pstRcSeqParam->seq.frame_lv_param.min_still_percent = uVar2;
        *u8NeedSeqChang = 1;
    }
    uVar3 = (u32)pstSeqParam->stProcAdvanceRcParam.s8MDResponseSpeed;
    if ((((pstRcSeqParam->seq.frame_lv_param.md_sensitivity != uVar3) || (pstRcSeqParam->seq.frame_lv_param.md_response_speed != (u32)pstSeqParam->stRcParam.u8MotionSensitivity)) || (pstRcSeqParam->seq.frame_lv_param.md_down_speed_ratio != (int)pstSeqParam->stProcAdvanceRcParam.s8MDDownSpeedRatio)) || (pstRcSeqParam->seq.frame_lv_param.still_bitrate_compensate != (int)pstSeqParam->stProcAdvanceRcParam.s8StillBRCompensate))
    {
        pstRcSeqParam->seq.frame_lv_param.md_sensitivity = uVar3;
        pstRcSeqParam->seq.frame_lv_param.md_response_speed = (u32)pstSeqParam->stRcParam.u8MotionSensitivity;
        pstRcSeqParam->seq.frame_lv_param.md_down_speed_ratio = (int)pstSeqParam->stProcAdvanceRcParam.s8MDDownSpeedRatio;
        pstRcSeqParam->seq.frame_lv_param.still_bitrate_compensate = (int)pstSeqParam->stProcAdvanceRcParam.s8StillBRCompensate;
        *u8NeedSeqChang = 1;
    }
    uVar3 = pstRcSeqParam->seq.cvbr_param.long_term_max_bitrate;
    pstRcSeqParam->seq.frame_lv_advance_param.min_qp = (u32)pstSeqParam->stRcParam.u8MinPQp;
    pstRcSeqParam->seq.frame_lv_advance_param.max_qp = (u32)pstSeqParam->stRcParam.u8MaxPQp;
    pstRcSeqParam->seq.frame_lv_advance_param.min_i_qp = (u32)pstSeqParam->stRcParam.u8MinIQp;
    pstRcSeqParam->seq.frame_lv_advance_param.max_i_qp = (u32)pstSeqParam->stRcParam.u8MaxIQp;
    pstRcSeqParam->seq.frame_lv_advance_param.ip_qp_delta = (int)pstSeqParam->stRcParam.s8IQPDelta ;
    pstRcSeqParam->seq.frame_lv_advance_param.max_ip_prop = (u32)pstSeqParam->stRcParam.u16MaxIPProp;
    pstRcSeqParam->seq.frame_lv_advance_param.max_i_size_bit = pstSeqParam->stRcParam.u32MaxISize << 3;
    pstRcSeqParam->seq.frame_lv_advance_param.max_p_size_bit = pstSeqParam->stRcParam.u32MaxPSize << 3;
    uVar8 = pstSeqParam->stRcParam.u32LongTermMaxBitRate;
    if (((uVar3 != uVar8) || (pstRcSeqParam->seq.cvbr_param.long_term_min_bitrate != pstSeqParam->stRcParam.u32LongTermMinBitRate)) || ((pstRcSeqParam->seq.cvbr_param.long_term_stats_time != pstSeqParam->stRcParam.u32LongTermStatsTime || ((pstRcSeqParam->seq.cvbr_param.short_term_stats_time != pstSeqParam->stRcParam.u32ShortTermStatsTime || (pstRcSeqParam->seq.cvbr_param.max_bit_rate != pstSeqParam->stRcParam.u32BitRate))))))
    {
        pstRcSeqParam->seq.cvbr_param.long_term_max_bitrate = uVar8;
        pstRcSeqParam->seq.cvbr_param.long_term_min_bitrate = pstSeqParam->stRcParam.u32LongTermMinBitRate;
        pstRcSeqParam->seq.cvbr_param.long_term_stats_time = pstSeqParam->stRcParam.u32LongTermStatsTime;
        pstRcSeqParam->seq.cvbr_param.short_term_stats_time = pstSeqParam->stRcParam.u32ShortTermStatsTime;
        pstRcSeqParam->seq.cvbr_param.max_bit_rate = pstSeqParam->stRcParam.u32BitRate;
        *u8NeedSeqChang = 1;
    }
    iVar6 = pstRcSeqParam->seq.enc_param.pic_width * pstRcSeqParam->seq.enc_param.pic_height;
    if (pstSeqParam->u16MaxFrameSizeRatio == 0)
    {
        uVar3 = iVar6 * 2;
    }
    else
        uVar3 = ((u32)pstSeqParam->u16MaxFrameSizeRatio * iVar6 * 8) / 100;
    pstRcSeqParam->seq.frame_lv_advance_param.max_frame_size_bit = uVar3;
}

static uint8 HalVenCalcMdPercentage(uint16 *pu16SadHist, uint32 u32MaxSadBlockCnt)
{
    u32 uVar1;

    uVar1 = ((u32)((u32MaxSadBlockCnt - ((u32)*pu16SadHist + (u32)pu16SadHist[1])) * 100) / (u32)(u32MaxSadBlockCnt));
    return (uint8)uVar1;
}

E_CODEC_RET HalVencRcFire(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, void *pstRcSeqAttr)
{
    u8 bVar1;
    u8 bVar2;
    u8 bVar3;
    uint16 uVar4;
    u32 is_intra;
    unsigned char bVar5;
    uint8 uVar6;
    int iVar7;
    char *pcVar8;
    u16 *lambda_LUT;
    void *pvVar9;
    u32 uVar10;
    u32 uVar11;
    uint16 *bpp_LUT;
    uint32 uVar12;
    uint32 uVar13;
    uint32 *puVar14;
    ST_HalFrameParam *pSVar15;
    u64 uVar16;
    u32 local_e4;
    int local_e0;
    io_param_t stIoParam;
    defloat_params_t stDefloatParams;
    uint8 u8NeedSeqChange = 0;
    lambda_param_t stLambdaParam;
    pic_param_t stPicParam;
    seq_param_t *pstRcSeqParam = pstRcSeqAttr;

    uVar4 = pstFrameParam->u16Poc;
    if (uVar4 == 0)
    {
        bVar1 = pstSeqParam->stRcParam.u8MaxIQp;
        bVar2 = pstSeqParam->stRcParam.u8MinIQp;
    }
    else
    {
        bVar1 = pstSeqParam->stRcParam.u8MaxPQp;
        bVar2 = pstSeqParam->stRcParam.u8MinPQp;
    }
    is_intra = (u32)(uVar4 == 0);
    local_e4 = (u32)bVar1;
    if (pstSeqParam->stFrmThrParam.u32IFrmSizeThr == 0)
    {
        bVar5 = 0;
        if (pstSeqParam->stFrmThrParam.u32PFrmSizeThr != 0)
            bVar5 = 1;
    }
    else
        bVar5 = 1;
    uVar12 = g_u32RcLogLevel;
    if (pstSeqParam->u8CtxId != g_u32RcLogCtx)
        uVar12 = 0;
    pstRcSeqParam->seq.rc_ctrl.rc_log_ctrl = uVar12;
    if (pstSeqParam->u8RcChanged == 1)
    {
        HalVencSeqRcFlush(pstRcSeqParam, pstSeqParam, &u8NeedSeqChange);
        pstRcSeqParam->seq.rc_dump.en_dump_param = (u32)(pstFrameParam->u32FrameCnt == 0);
        if (((pstFrameParam->u32FrameCnt == 0) || u8NeedSeqChange) && (iVar7 = ss_rc_seq_change(pstRcSeqParam), iVar7 == -1))
        {
            uVar11 = (u32)pstSeqParam->u8CtxId;
            uVar10 = 0x1ae;
            pcVar8 = "%s %d. ctx %d. ss_rc_seq_change failed\n";
            goto LAB_60025e42;
        }
        pstSeqParam->u8RcChanged = 0;
    }
    uVar11 = (u32)pstFrameParam->u16Poc;
    if (pstSeqParam->stRcParam.eRcMode == E_HAL_RC_MODE_FIXQP)
    {
        if (uVar11 == 0)
        {
            bVar1 = pstSeqParam->stRcParam.u8IQp;
        }
        else
            bVar1 = pstSeqParam->stRcParam.u8PQp;
        uVar12 = (uint32)bVar1;
        uVar13 = 0;
    }
    else
    {
        if (uVar11 == 0)
        {
            iVar7 = 0;
        }
        else
        {
            uVar16 = (((u64)(u32)((int)(uVar11 - 1) % (int)((int)pstSeqParam->stDpbRps.stShortTermGopRefSet.s8GopSize)) << 32) | (u32)((int)(uVar11 - 1) / (int)((int)pstSeqParam->stDpbRps.stShortTermGopRefSet.s8GopSize)));
            iVar7 = (int)(uVar16 >> 0x20);
        }
        pstFrameParam->stCurFrameRcInfo.u8IfbcLevel = pstSeqParam->stProcAdvanceRcParam.s8IfbcLevel;
        if (pstSeqParam->stSadInfo.u8FrmValidSadResult == 0)
        {
            stPicParam.init_in.md_percentage = -1;
        }
        else
        {
            uVar6 = HalVenCalcMdPercentage(pstSeqParam->stSadResultBuf.pVirtAddr, pstSeqParam->stSadInfo.u32MaxSadBlockCnt);
            stPicParam.init_in.md_percentage = (int)(s8)uVar6;
        }
        CamOsMemset(&stPicParam,0,0x70);
        stPicParam.init_in.qp_offset = (int)pstFrameParam->stCurFrameRcInfo.s8QpOffset;
        stPicParam.init_in.pic_grad_ex = pstFrameParam->stCurFrameRcInfo.u32ExGrad;
        stPicParam.init_in.iso_level = pstFrameParam->u32IsoLevel;
        stPicParam.init_in.roi_map_param.roi_qp_map_en = (int)pstFrameParam->stCurFrameMapInfo.u8QpMapEnable;
        stPicParam.init_in.roi_map_param.roi_qp_mode = (int)pstFrameParam->stCurFrameMapInfo.u8QpMode;
        stPicParam.init_in.roi_map_param.roi_cnt = (int)pstFrameParam->stCurFrameDoneInfo.u16RoiCnt;
        stPicParam.init_in.is_intra = is_intra;
        stPicParam.init_in.enc_order_in_gop = iVar7;
        CamOsMemset(&stIoParam,0,4);
        stIoParam.scaling_list_mode = pstSeqParam->stScalingListInfo.eScalingListMode;
        pstFrameParam->stCurFrameRcInfo.eScalingListMode = stIoParam.scaling_list_mode;
        iVar7 = ss_rc_pic_init(pstRcSeqParam,&stPicParam,&stIoParam);
        if (iVar7 == -1)
        {
            uVar11 = (u32)pstSeqParam->u8CtxId;
            uVar10 = 0x1e1;
            pcVar8 = "%s %d. ctx %d. ss_rc_pic_init failed\n";
            goto LAB_60025e42;
        }
        pstFrameParam->stCurFrameRcInfo.s32HrdBufLevel = stPicParam.init_out.hrd_buf_level;
        pstFrameParam->stCurFrameRcInfo.u8IfbcLevel0Flag = (uint8)stPicParam.init_out.ifbc_lv0_flag;
        pstFrameParam->stCurFrameRcInfo.u32HrdBufSize = stPicParam.init_out.hrd_buf_size;
        if (pstFrameParam->u16Poc != 1)
        {
            *(u32 *)&stLambdaParam = (pstFrameParam->stCurFrameRcInfo.u8RcDefloatSensitivity);
            ss_set_rc_defloat_sensitivity((u32)pstFrameParam->stCurFrameDoneInfo.u8LargeMvPercent, stPicParam.init_out.ifbc_lv0_flag,(int *)&stLambdaParam);
            pstFrameParam->stCurFrameRcInfo.u8RcDefloatSensitivity = (uint8)stLambdaParam.fastrdo_lambda ;
        }
        uVar12 = stPicParam.init_out.pic_qp;
        uVar13 = stPicParam.init_out.pic_target_bit;
        if (pstSeqParam->stRcParam.eRcMode == E_HAL_RC_MODE_UBR)
        {
            if (pstFrameParam->u16Poc == 0)
            {
                bVar1 = pstSeqParam->stRcParam.u8MinIQp;
                bVar3 = pstSeqParam->stRcParam.u8MaxIQp;
            }
            else
            {
                bVar1 = pstSeqParam->stRcParam.u8MinPQp;
                bVar3 = pstSeqParam->stRcParam.u8MaxPQp;
            }
            uVar12 = HalVcodecMathIntClip3((u32)bVar1,(u32)bVar3,(u32)pstFrameParam->stCurFrameRcInfo.u8SliceQp) ;
            if (pstSeqParam->stRcParam.u8IfbcEnable == 0)
            {
                uVar13 = ss_rc_get_pic_bits_from_qp(pstRcSeqParam,uVar12);
            }
            else
                uVar13 = pstFrameParam->stCurFrameRcInfo.u32TargetBit;
            pstFrameParam->stCurFrameRcInfo.u8IfbcLevel = 1;
        }
        bpp_LUT = pstFrameParam->stCurFrameRcInfo.u16BppLut;
        pstFrameParam->stCurFrameRcInfo.s8QpOffset = 0;
        CamOsMemset(bpp_LUT,0,0x3e);
        iVar7 = ss_rc_get_bpp_lut(pstRcSeqParam,is_intra,uVar12,(u32)bVar2,local_e4,bpp_LUT, &pstFrameParam->stCurFrameRcInfo.s32BppShift);
        if (iVar7 == -1)
        {
            uVar11 = (u32)pstSeqParam->u8CtxId;
            uVar10 = 0x208;
            pcVar8 = "%s %d. ctx %d. ss_rc_get_bpp_lut failed\n";
            goto LAB_60025e42;
        }
        *(u32 *)&stLambdaParam = pstFrameParam->stCurFrameRcInfo.u32BwlastSrRange;
        uVar11 = ss_bw_calc_frame_lvl_dsr((bw_params_t *)&stLambdaParam,pstFrameParam->stCurFrameDoneInfo.u32Bw, (u32)g_u16BwLv);
        pstFrameParam->stCurFrameRcInfo.u32BwlastSrRange = uVar11;
    }
    if (pstSeqParam->stDeflickerSeqParam.u8SeqDeflickerEnable == 0)
    {
        pstFrameParam->stHalHwDeflickerParam.u8CurFrameDeflickerEn = 0;
        pstFrameParam->stHalHwDeflickerParam.u8PreIFrameDeflickerEn = 0;
        uVar6 = '\a';
    LAB_60025eb0:
        pstFrameParam->stHalHwDeflickerParam.u8SaoOffset = uVar6;
    }
    else
    {
        if (uVar4 == 0)
        {
            uVar6 = 0;
            if (1 < pstSeqParam->stRcParam.u32IntraPeriod)
            {
                if (pstFrameParam->u16LastPoc == 0)
                {
                LAB_60025e86:
                    uVar6 = 0;
                }
                else
                {
                    if (pstFrameParam->stHalHwDeflickerParam.u8IFrameStableNum == 0)
                        pstFrameParam->stHalHwDeflickerParam.u8IFrameStableNum = 1;
                    if (pstSeqParam->stRcParam.eRcMode == E_HAL_RC_MODE_FIXQP)
                        stPicParam.init_out.allow_hw_deflicker_flag = (int)pstFrameParam->stHalHwDeflickerParam.u8IFrameStableNum;
                    if (stPicParam.init_out.allow_hw_deflicker_flag == 0)
                        goto LAB_60025e86;
                    ss_get_deflicker_param(pstSeqParam->stDeflickerSeqParam.eDeflickerHwLevel, (deflicker_params_t *)&stLambdaParam);
                    uVar6 = 1;
                    pstFrameParam->stHalHwDeflickerParam.u16MsseMinThr = stLambdaParam.me_lambda;
                    pstFrameParam->stHalHwDeflickerParam.u16MsseMaxThr = stLambdaParam.fullrdo_lambda;
                    pstFrameParam->stHalHwDeflickerParam.u16GradThr = stLambdaParam.sao_lambda_y;
                    pstFrameParam->stHalHwDeflickerParam.u16UvdeltaThr = stLambdaParam.sao_lambda_shift;
                    pstFrameParam->stHalHwDeflickerParam.u8BlendAlpha = (uint8)stLambdaParam.fastrdo_lambda;
                }
                pstFrameParam->stHalHwDeflickerParam.u8PreIFrameDeflickerEn = uVar6;
            }
        }
        else
            uVar6 = 0;
        pstFrameParam->stHalHwDeflickerParam.u8CurFrameDeflickerEn = uVar6;
        if (pstRcSeqParam->seq.enc_param.codec_type == 1)
        {
            stLambdaParam.fastrdo_lambda = 7;
            stLambdaParam.fastrdo_lambda_shift = 0;
            ss_deflicker_calc_hevc_sao_offset_max((u32)pstFrameParam->stHalHwDeflickerParam.u8PreIFrameDeflickerEn,7,3, (u32)pstFrameParam->u16Poc,(int *)&stLambdaParam);
            uVar6 = (uint8)stLambdaParam.fastrdo_lambda;
            goto LAB_60025eb0;
        }
    }
    uVar6 = pstFrameParam->stCurFrameMapInfo.u8LambdaTableEnable;
    lambda_LUT = pstFrameParam->stCurFrameRcInfo.stAlgLutBuf.pVirtAddr;
    pstFrameParam->stCurFrameRcInfo.u8SliceQp = (uint8)uVar12;
    pstFrameParam->stCurFrameRcInfo.u32TargetBit = uVar13;
    if (uVar6 == 0)
    {
        iVar7 = ss_rc_get_lambda_lut(pstRcSeqParam,is_intra,uVar12,10,10,lambda_LUT);
        if (iVar7 == -1)
        {
            uVar11 = (u32)pstSeqParam->u8CtxId;
            uVar10 = 600;
            pcVar8 = "%s %d. ctx %d. ss_rc_get_lambda_lut failed\n";
            goto LAB_60025e42;
        }
    }
    else
        CamOsMemcpy(lambda_LUT,pstFrameParam->stCurFrameMapInfo.pstLambdaTable,0x68);
    pvVar9 = pstFrameParam->stCurFrameRcInfo.stAlgLutBuf.pVirtAddr;
    uVar11 = pstFrameParam->stCurFrameRcInfo.stAlgLutBuf.u32Size;
    if (pstSeqParam->funcFlushCacheCb == NULL)
    {
        CamOsMemFlush(pvVar9,uVar11);
    }
    else
        (*pstSeqParam->funcFlushCacheCb)(pvVar9,uVar11);
    uVar11 = pstRcSeqParam->seq.enc_param.codec_type;
    if (uVar11 == 1)
    {
        iVar7 = ss_rc_get_hevc_lambda_setting(pstRcSeqParam,is_intra,uVar12,100, (int)pstSeqParam->stTransParam.s8CbQpOffset,&stLambdaParam) ;
        if (iVar7 != -1)
        {
            if (pstSeqParam->u8EarlyTerminateEnable != 0)
            {
                uVar11 = pstFrameParam->stHalEarlyTerminateInfo.u32Pu32SkipNumber;
                if (uVar11 == 0)
                {
                    pstFrameParam->stHalEarlyTerminateInfo.u32AvgCost = 0;
                }
                else
                {
                    uVar13 = ss_et_calc_avg_cost(pstFrameParam->stHalEarlyTerminateInfo.u64Pu32SkipCost, uVar11);
                    pstFrameParam->stHalEarlyTerminateInfo.u32AvgCost = uVar13;
                }
            }
            if (pstSeqParam->stVenDefloatParam.enDefloatMode < E_DEFLOAT_MODE_MAX)
            {
                CamOsMemset(&stDefloatParams, 0, sizeof(stDefloatParams));
                ss_set_defloat_param(pstSeqParam->stVenDefloatParam.enDefloatMode,&stDefloatParams);
                pstSeqParam->stVenDefloatParam.u16GradThr = stDefloatParams.defloat_grad_thr;
                pstSeqParam->stVenDefloatParam.u16MvdThr = stDefloatParams.defloat_mvd_thr;
                pstSeqParam->stVenDefloatParam.s16Intra32Penalty = stDefloatParams.defloat_intra32_penalty;
                pstSeqParam->stVenDefloatParam.s16Intra16Penalty = stDefloatParams.defloat_intra16_penalty;
                pstSeqParam->stVenDefloatParam.s16Intra8Penalty = stDefloatParams.defloat_intra8_penalty;
            }
        LAB_600261a0:
            pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16Lambda = stLambdaParam.fastrdo_lambda;
            pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16LambdaShift = stLambdaParam.fastrdo_lambda_shift;
            pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16FullrdoLambda = stLambdaParam.fullrdo_lambda;
            pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16FullrdoLambdaShift = stLambdaParam.fullrdo_lambda_shift;
            pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16MeLambda = stLambdaParam.me_lambda;
            pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16MeLambdaShift = stLambdaParam.me_lambda_shift;
            pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16SaoLambdaY = stLambdaParam.sao_lambda_y;
            pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16SaoLambdaUV = stLambdaParam.sao_lambda_uv;
            pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16SaoLambdaShift = stLambdaParam.sao_lambda_shift;
            pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16SaoLambdaRecipY = stLambdaParam.sao_lambda_recip_y;
            pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16SaoLambdaRecipUV = stLambdaParam.sao_lambda_recip_uv;
            pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16SaoLambdaRecipShift = stLambdaParam.sao_lambda_recip_shift;
            pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16LumaWeight = stLambdaParam.luma_weight;
            pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16ChromaWeight = stLambdaParam.chroma_weight;
            pstFrameParam->stCurFrameRcInfo.stLambdaParam.u16ChromaLambdaShift = stLambdaParam.chroma_lambda_shift;
            if (!bVar5)
                return E_CODEC_RET_SUCCESS;
            local_e0 = 0;
            pSVar15 = pstFrameParam;
            do
            {
                puVar14 = pSVar15->stCurFrameRcInfo.stReEncodeParam[0].pVirtAddr;
                if ((int)local_e4 <= (int)uVar12)
                    break;
                uVar12 = HalVcodecMathUintMin(uVar12 + 4,local_e4);
                if (pstSeqParam->stRcParam.eRcMode != E_HAL_RC_MODE_FIXQP)
                {
                    CamOsMemset(puVar14 + 10,0,0x3e);
                    iVar7 = ss_rc_get_bpp_lut(pstRcSeqParam,is_intra,uVar12,(u32)bVar2,local_e4, (u16 *)(puVar14 + 10),(int *)(puVar14 + 9));
                    if (iVar7 == -1)
                    {
                        uVar10 = 0x32d;
                        pcVar8 = "%s %d. ss_rc_get_bpp_lut failed\n";
                        goto LAB_60026270;
                    }
                }
                uVar11 = pstRcSeqParam->seq.enc_param.codec_type;
                if (uVar11 == 1)
                {
                    iVar7 = ss_rc_get_hevc_lambda_setting(pstRcSeqParam,is_intra,uVar12,100, (int)pstSeqParam->stTransParam.s8CbQpOffset, &stLambdaParam);
                    if (iVar7 == -1)
                    {
                        VenLogE("%s %d. ss_rc_get_hevc_lambda_setting failed\n","hal_venc_rc.c",0x336);
                        return E_CODEC_RET_FAIL;
                    }
                }
                else if (uVar11 == 2)
                {
                    iVar7 = ss_rc_get_avc_lambda_setting(pstRcSeqParam,is_intra,uVar12,0, (int)pstSeqParam->stTransParam.s8CbQpOffset, &stLambdaParam);
                    if (iVar7 == -1)
                    {
                        uVar10 = 0x33e;
                        pcVar8 = "%s %d. ss_rc_get_avc_lambda_setting failed\n";
                    LAB_60026270:
                        VenLogE(pcVar8,"hal_venc_rc.c",uVar10);
                        return E_CODEC_RET_FAIL;
                    }
                }
                else
                {
                    if (uVar11 != 0)
                    {
                        uVar10 = 0x34c;
                        goto LAB_600262c2;
                    }
                    iVar7 = ss_rc_get_av1_lambda_setting(pstRcSeqParam,is_intra,uVar12,100,&stLambdaParam);
                    if (iVar7 == -1)
                    {
                        uVar10 = 0x346;
                        pcVar8 = "%s %d. ss_rc_get_av1_lambda_setting failed\n";
                        goto LAB_60026270;
                    }
                }
                *puVar14 = uVar12;
                *(u16 *)(puVar14 + 1) = stLambdaParam.fastrdo_lambda;
                *(u16 *)((int)puVar14 + 6) = stLambdaParam.fastrdo_lambda_shift;
                *(u16 *)(puVar14 + 2) = stLambdaParam.fullrdo_lambda;
                *(u16 *)((int)puVar14 + 10) = stLambdaParam.fullrdo_lambda_shift;
                *(u16 *)(puVar14 + 3) = stLambdaParam.me_lambda;
                *(u16 *)((int)puVar14 + 0xe) = stLambdaParam.me_lambda_shift;
                *(u16 *)((int)puVar14 + 0x12) = stLambdaParam.sao_lambda_y;
                *(u16 *)(puVar14 + 4) = stLambdaParam.sao_lambda_uv;
                *(u16 *)(puVar14 + 6) = stLambdaParam.sao_lambda_shift;
                *(u16 *)((int)puVar14 + 0x16) = stLambdaParam.sao_lambda_recip_y;
                *(u16 *)(puVar14 + 5) = stLambdaParam.sao_lambda_recip_uv;
                *(u16 *)((int)puVar14 + 0x1a) = stLambdaParam.sao_lambda_recip_shift;
                *(u16 *)(puVar14 + 7) = stLambdaParam.luma_weight;
                *(u16 *)((int)puVar14 + 0x1e) = stLambdaParam.chroma_weight;
                *(u16 *)(puVar14 + 8) = stLambdaParam.chroma_lambda_shift;
                uVar11 = pstFrameParam->stCurFrameRcInfo.stReEncodeParam[0].u32Size;
                pvVar9 = pSVar15->stCurFrameRcInfo.stReEncodeParam[0].pVirtAddr;
                if (pstSeqParam->funcFlushCacheCb == NULL)
                {
                    CamOsMemFlush(pvVar9,uVar11);
                }
                else
                    (*pstSeqParam->funcFlushCacheCb)(pvVar9,uVar11);
                pSVar15 = (ST_HalFrameParam *)&pSVar15->u16ColRefPoc;
                local_e0 = local_e0 + 1;
            } while (local_e0 != 4);
            pstFrameParam->stCurFrameRcInfo.u8MaxReEncodeTimes = (uint8)local_e0;
            return E_CODEC_RET_SUCCESS;
        }
        uVar11 = (u32)pstSeqParam->u8CtxId;
        uVar10 = 0x261;
        pcVar8 = "%s %d. ctx %d. ss_rc_get_hevc_lambda_setting failed\n";
    }
    else if (uVar11 == 2)
    {
        iVar7 = ss_rc_get_avc_lambda_setting(pstRcSeqParam,is_intra,uVar12,0, (int)pstSeqParam->stTransParam.s8CbQpOffset,&stLambdaParam) ;
        if (iVar7 != -1)
            goto LAB_600261a0;
        uVar11 = (u32)pstSeqParam->u8CtxId;
        uVar10 = 0x283;
        pcVar8 = "%s %d. ctx %d. ss_rc_get_avc_lambda_setting failed\n";
    }
    else
    {
        uVar10 = 0x2e2;
    LAB_600262c2:
        pcVar8 = "%s %d. not support codec type %d\n";
    }
LAB_60025e42:
    VenLogE(pcVar8,"hal_venc_rc.c",uVar10,uVar11);
    return E_CODEC_RET_FAIL;
}

E_CODEC_RET HalVencRcSeqInit(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, void *pstRcSeqAttr, uint8 u8DumpRcFlag, uint8 *u8DumpPath)
{
    int iVar1;
    uint8 u8NeedSeqChang;
    char u8DumpFilePath[128];
    seq_param_t *pstRcSeqParam = pstRcSeqAttr;

    pstFrameParam->stCurFrameRcInfo.u32BwlastSrRange = 0x30;
    u8NeedSeqChang = 0;
    pstRcSeqParam->seq.gop_param.intra_qp = 0x20;
    if (u8DumpRcFlag == 1)
    {
        CamOsMemset(u8DumpFilePath,0,0x80);
        CamOsSnprintf(u8DumpFilePath,0x80,"%s%s",(char *)u8DumpPath,"/frame_rc.cfg");
        pstRcSeqParam->seq.rc_dump.en_dump_param = 1;
        pstRcSeqParam->seq.rc_dump.dump_file = u8DumpFilePath;
    }
    HalVencSeqRcFlush(pstRcSeqParam,pstSeqParam,&u8NeedSeqChang);
    iVar1 = ss_rc_seq_init(pstRcSeqParam);
    if (iVar1 == -1)
        VenLogE("%s %d. ss_rc_seq_init failed\n","hal_venc_rc.c",899);
    return (u32)(iVar1 == -1);
}

E_CODEC_RET HalVencRcInit(E_VCODEC_TYPE eVencEngType, uint8 u8CtxId, void **ppstRcSeqAttr)
{
    seq_param_t *seq_param;
    E_CODEC_RET EVar1;
    u32 codec_type;
    uint32 uVar2;

    seq_param = CamOsMemCalloc(1,0x950);
    if (seq_param == NULL)
    {
        CamOsPrintf("[%s:%u] MemAlloc ERR\n","HalVencRcInit",0x391);
        VenLogE("[%s_%d]memory alloc pstRcSeqParam fail\n","HalVencRcInit",0x394);
        EVar1 = E_CODEC_RET_FAIL;
    }
    else
    {
        g_s32VenMemAllcReleaseCnt = g_s32VenMemAllcReleaseCnt + 1;
        CamOsMemset(seq_param,0,0x950);
        if (eVencEngType == E_VCODEC_TYPE_ENC_AVC)
        {
            codec_type = 2;
        }
        else
            codec_type = (u32)(eVencEngType == E_VCODEC_TYPE_ENC_HEVC);
        uVar2 = g_u32RcLogLevel;
        if (u8CtxId != g_u32RcLogCtx)
            uVar2 = 0;
        seq_param->seq.rc_ctrl.rc_log_ctrl = uVar2;
        ss_rc_init(seq_param,codec_type);
        EVar1 = E_CODEC_RET_SUCCESS;
        *ppstRcSeqAttr = seq_param;
    }
    return EVar1;
}

E_CODEC_RET HalVencRcDeflickerInit(ST_HalSeqParam *pstSeqParam, uint32 u32SclDownWidth, uint32 u32SclDownHeight)
{
    uint32 u32RightFactor;
    uint32 u32BottomFactor;
    uint32 u32LastFactor;

    u32RightFactor = 0;
    u32BottomFactor = 0;
    u32LastFactor = 0;
    ss_deflicker_motion_sad_calcSADFactor(pstSeqParam->stSadInfo.eHScaleDownMode,pstSeqParam->stSadInfo.eVScaleDownMode, u32SclDownWidth,u32SclDownHeight,&u32RightFactor,&u32BottomFactor,&u32LastFactor);
    pstSeqParam->stDeflickerSeqParam.u8DeflickerRightFactor = (uint8)u32RightFactor;
    pstSeqParam->stDeflickerSeqParam.u8DeflickerBottomFactor = (uint8)u32BottomFactor;
    pstSeqParam->stDeflickerSeqParam.u8DeflickerRightBottomFactor = (uint8)u32LastFactor;
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencRcSetSadDefaultParameter(ST_HalSadInfo *pstSadInfo)
{
    pstSadInfo->u8HwThrehold0 = '\t';
    pstSadInfo->u8HwThrehold1 = 14;
    pstSadInfo->u8HwThrehold2 = '\'';
    pstSadInfo->u8HwThrehold3 = ';';
    pstSadInfo->u8SwThrehold0 = 24;
    pstSadInfo->u8SwThrehold1 = ';';
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencRcSetHalAlgDefaultParameter(ST_HalSeqParam *pstSeqParam, E_VCODEC_TYPE eVencEngType)
{
    u16 uVar1;

    pstSeqParam->stProcAdvanceRcParam.s8IfbcLevel = 1;
    pstSeqParam->stProcAdvanceRcParam.u8HvsAdaptiveEn = 1;
    pstSeqParam->stProcAdvanceRcParam.s8HvsLevel = 0;
    pstSeqParam->stProcAdvanceRcParam.s8RegCuIncDeltaQp = '\n';
    pstSeqParam->stProcAdvanceRcParam.s8RegCuDecDeltaQp = '\n';
    pstSeqParam->stProcAdvanceRcParam.s8LambdaCalAlg = 3;
    if (eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
    {
        uVar1 = 0x4f34;
    }
    else if (eVencEngType == E_VCODEC_TYPE_ENC_AV1)
    {
        uVar1 = 0x482a;
    }
    else
        uVar1 = 0x3c19;
    pstSeqParam->stProcAdvanceRcParam.s8BitTolerance = '\f';
    pstSeqParam->stProcAdvanceRcParam.s8LambdaFactorI = (s8)uVar1;
    pstSeqParam->stProcAdvanceRcParam.s8LambdaFactorP = (s8)((u16)uVar1 >> 8);
    pstSeqParam->stProcAdvanceRcParam.s8QualityStyle = 3;
    pstSeqParam->stProcAdvanceRcParam.s8VbvBufferInitLevel = '\b';
    pstSeqParam->stProcAdvanceRcParam.s8IntitalQp = -1;
    pstSeqParam->stProcAdvanceRcParam.s8MaxIncQp = 3;
    pstSeqParam->stProcAdvanceRcParam.s8MaxDecQp = 3;
    pstSeqParam->stProcAdvanceRcParam.s8AdvanceOptions = 6;
    pstSeqParam->stProcAdvanceRcParam.s8IBitReferPeriod = 1;
    pstSeqParam->stProcAdvanceRcParam.s8MDResponseSpeed = 5;
    pstSeqParam->stProcAdvanceRcParam.s8MDDownSpeedRatio = 0;
    pstSeqParam->u8DefloatInternalMvFrameCnt = 3;
    pstSeqParam->stProcAdvanceRcParam.s8StillBRCompensate = 0;
    pstSeqParam->stDeflickerSeqParam.u8DeflickerRcMinIntraBitRatioEx = 0;
    pstSeqParam->u8SkipSaoEn = 1;
    pstSeqParam->u8SkipPenaltStren = 0;
    pstSeqParam->u16SkipSaoGradThr = 0x100;
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET HalVencRcGetHalDefaultParam(void *pstVencHalParam, E_VENC_HalDefaultParamType_e eHalDefaultParamType)
{
    E_CODEC_RET EVar1;

    if (eHalDefaultParamType == E_VENC_HAL_DEFAULT_PARAM_TYPE_RC)
    {
        EVar1 = _HalVencRcGetRcDefaultParameter(pstVencHalParam);
        return EVar1;
    }
    if (eHalDefaultParamType == E_VENC_HAL_DEFAULT_PARAM_TYPE_DEFLICKER)
    {
        EVar1 = _HalVencRcGetDeflickerDefaultParameter(pstVencHalParam);
        return EVar1;
    }
    return E_CODEC_RET_SUCCESS;
}

