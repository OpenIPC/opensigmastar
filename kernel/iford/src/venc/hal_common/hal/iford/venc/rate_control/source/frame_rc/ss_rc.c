#include "ss_rc.h"
#include "ss_rc_priv.h"
#include "ss_rc_rmodel.h"
#include "deflicker/ss_deflicker_calc.h"
#include "../../../inc/ss_rc_internal.h"

static int rc_check_seq_param(seq_param_t *seq_param);
static void rc_seq_init_setting(seq_param_t *seq_param, int is_seq_init);

#define SZ_FLOAT(x, i) FCONVERTtoS(x, seq_param->temp.sz_float[i])

#define RC_S32_MAX 0x7fffffff
#define RC_S32_MIN (-RC_S32_MAX - 1)

#define RC_CLIP3(min, max, x) ((x) > (max) ? (max) : ((x) <= (min) ? (min) : (x)))

#define RC_USE_VBR_BUF(mode) ((mode) == VBR || (mode) == AVBR || (mode) == CVBR)

#define CHECK_RANGE(x, min, max)                                                                          \
    if ((x) < (min) || (x) > (max))                                                                       \
    {                                                                                                     \
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", #x, x, min, max);               \
        ret = -1;                                                                                         \
    }

#define CHECK_EQUAL(x, y)                                                                                 \
    if ((x) != (y))                                                                                       \
    {                                                                                                     \
        CamOsPrintf("ERROR: %s(%d) shouold be == %s(%d)\n", #x, x, #y, y);                                \
        ret = -1;                                                                                         \
    }

#define CHECK_LESS(x, y)                                                                                  \
    if ((int)(x) > (int)(y))                                                                                        \
    {                                                                                                     \
        CamOsPrintf("ERROR: %s(%d) shouold be < %s(%d)\n", #x, x, #y, y);                                 \
        ret = -1;                                                                                         \
    }

#define CHECK_SEQ_PARAM_NULL()                                                                            \
    if (!seq_param)                                                                                       \
    {                                                                                                     \
        CamOsPrintf(">>>> seq_param cannot be NULL\n");                                                   \
        CamOsPrintf("     %s exit abnormally\n", __func__);                                               \
        return -1;                                                                                        \
    }

#define CHECK_RC_STATE(state)                                                                             \
    if ((seq_param->temp.rc_state & (state)) != (state))                                                  \
    {                                                                                                     \
        CamOsPrintf(">>>> some init funcs not successfully run yet!\n");                                  \
        CamOsPrintf("     %s exit abnormally\n", __func__);                                               \
        return -1;                                                                                        \
    }

#define CHECK_RET()                                                                                       \
    if (ret < 0)                                                                                          \
    {                                                                                                     \
        CamOsPrintf(">>>> %s exit abnormally\n", __func__);                                               \
        return -1;                                                                                        \
    }

unsigned int rc_log_ctrl;

static const u32 lambda_pow2_lut_10bit[52] = {
    64, 81, 102, 128, 161, 203, 256, 323, 406, 512, 645, 813, 1024, 1290, 1625, 2048, 2580, 3251, 0x1000, 0x1428,
    0x1965, 0x2000, 0x2850, 0x32cb, 0x4000, 0x509f, 0x6593, 0x8000, 0xa13e, 0xcb26, 0x10000, 0x1427c, 0x1964c,
    0x20000, 0x284f8, 0x32c98, 0x40000, 0x509b0, 0x65930, 0x80000, 0xa1360, 0xcb260, 0x100000, 0x1426c0,
    0x1964c0, 0x200000, 0x284d80, 0x32c980, 0x400000, 0x50a28c, 0x659300, 0x800000
};

static const unsigned char g_aucChromaScale[58] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29,
    29, 30, 31, 32, 33, 33, 34, 34, 35, 35, 36, 36, 37, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50,
    51
};

static int rc_check_seq_param(seq_param_t *seq_param)
{
    int iVar1;
    u32 uVar2;
    int iVar3;
    u32 uVar4;
    u32 v1;
    u32 uVar5;
    u32 v3;
    seq_param_t *psVar6;

    uVar2 = seq_param->seq.enc_advance_param.lambda_factor_i;
    if (uVar2 < 0x65)
    {
        iVar1 = 0;
    }
    else
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.enc_advance_param.lambda_factor_i",uVar2,0,100);
        iVar1 = -1;
    }
    uVar2 = seq_param->seq.enc_advance_param.lambda_factor_p;
    if (100 < uVar2)
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.enc_advance_param.lambda_factor_p",uVar2,0,100);
        iVar1 = -1;
    }
    uVar2 = seq_param->seq.enc_advance_param.lambda_cal_alg;
    if (3 < uVar2)
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.enc_advance_param.lambda_cal_alg",uVar2,0,3);
        iVar1 = -1;
    }
    iVar3 = seq_param->seq.gop_param.intra_period;
    if (0xfffe < iVar3 - 1U)
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.gop_param.intra_period",iVar3,1,0xffff);
        iVar1 = -1;
    }
    iVar3 = seq_param->seq.gop_param.frame_rate.num;
    if (0xfffe < iVar3 - 1U)
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.gop_param.frame_rate.num",iVar3,1,0xffff);
        iVar1 = -1;
    }
    iVar3 = seq_param->seq.gop_param.frame_rate.den;
    if (0xfffe < iVar3 - 1U)
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.gop_param.frame_rate.den",iVar3,1,0xffff);
        iVar1 = -1;
    }
    uVar4 = seq_param->seq.gop_param.gop_size;
    if (7 < uVar4 - 1U)
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.gop_param.gop_size",uVar4,1,8);
        iVar1 = -1;
    }
    psVar6 = seq_param;
    for (uVar2 = 0; uVar2 < seq_param->seq.gop_param.gop_size; uVar2 = uVar2 + 1)
    {
        uVar4 = seq_param->seq.gop_param.intra_qp;
        uVar5 = psVar6->seq.gop_param.gop_entry[0].qp;
        if (uVar4 != uVar5)
        {
            CamOsPrintf("ERROR: %s(%d) shouold be == %s(%d)\n","seq_param->seq.gop_param.intra_qp",uVar4, "seq_param->seq.gop_param.gop_entry[i].qp",uVar5);
            iVar1 = -1;
        }
        iVar3 = psVar6->seq.gop_param.gop_entry[0].pic_type;
        if (iVar3 != 1)
        {
            CamOsPrintf("ERROR: %s(%d) shouold be == %s(%d)\n", "seq_param->seq.gop_param.gop_entry[i].pic_type",iVar3,"HOST_PIC_TYPE_P",1);
            iVar1 = -1;
        }
        v1 = psVar6->seq.gop_param.gop_entry[0].curr_poc;
        v3 = seq_param->seq.gop_param.gop_size;
        if (((int)v1 < 1) || (v3 < v1))
        {
            CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.gop_param.gop_entry[i].curr_poc",v1,1,v3);
            iVar1 = -1;
        }
        psVar6 = (seq_param_t *)&psVar6->seq.enc_advance_param;
    }
    iVar3 = seq_param->seq.frame_lv_param.rc_mode;
    if (4 < iVar3 + 1U)
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.frame_lv_param.rc_mode",iVar3,-1,3);
        iVar1 = -1;
    }
    if ((seq_param->seq.frame_lv_param.rc_mode != -1) && (uVar4 = seq_param->seq.frame_lv_param.target_rate, 0x61a7830 < uVar4 - 2000U))
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.frame_lv_param.target_rate",uVar4,2000,0x61a8000);
        iVar1 = -1;
    }
    uVar2 = seq_param->seq.frame_lv_param.bit_tolerance;
    if (0x78 < uVar2)
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.frame_lv_param.bit_tolerance",uVar2,0,0x78);
        iVar1 = -1;
    }
    uVar2 = seq_param->seq.frame_lv_param.initial_delay;
    if (25000 < uVar2)
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.frame_lv_param.initial_delay",uVar2,0,25000);
        iVar1 = -1;
    }
    uVar4 = seq_param->seq.frame_lv_param.initial_buf_level;
    if (0xe < uVar4 - 1U)
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.frame_lv_param.initial_buf_level",uVar4,1,0xf);
        iVar1 = -1;
    }
    iVar3 = seq_param->seq.frame_lv_param.rc_init_qp;
    if (0x34 < iVar3 + 1U)
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.frame_lv_param.rc_init_qp",iVar3,-1,0x33);
        iVar1 = -1;
    }
    if ((seq_param->seq.frame_lv_param.rc_mode != 0) && (uVar4 = seq_param->seq.frame_lv_param.change_pos, 0x5f < uVar4 - 5U))
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.frame_lv_param.change_pos",uVar4,5,100);
        iVar1 = -1;
    }
    if (seq_param->seq.frame_lv_param.rc_mode == 2)
    {
        uVar4 = seq_param->seq.frame_lv_param.min_still_percent;
        if (0x5f < uVar4 - 5U)
        {
            CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.frame_lv_param.min_still_percent",uVar4,5,100);
            iVar1 = -1;
        }
        uVar2 = seq_param->seq.frame_lv_param.md_sensitivity;
        if (7 < uVar2)
        {
            CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.frame_lv_param.md_sensitivity",uVar2,0,7);
            iVar1 = -1;
        }
        uVar4 = seq_param->seq.frame_lv_param.md_response_speed;
        if (0x50 < uVar4 - 0x14U)
        {
            CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.frame_lv_param.md_response_speed",uVar4,0x14,100);
            iVar1 = -1;
        }
        uVar2 = seq_param->seq.frame_lv_param.md_down_speed_ratio;
        if (7 < uVar2)
        {
            CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.frame_lv_param.md_down_speed_ratio",uVar2,0,7);
            iVar1 = -1;
        }
        uVar2 = seq_param->seq.frame_lv_param.still_bitrate_compensate;
        if (4 < uVar2)
        {
            CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.frame_lv_param.still_bitrate_compensate",uVar2,0,4);
            iVar1 = -1;
        }
    }
    uVar4 = seq_param->seq.frame_lv_param.max_inc_qp;
    if (0x31 < uVar4 - 1U)
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.frame_lv_param.max_inc_qp",uVar4,1,0x32);
        iVar1 = -1;
    }
    uVar4 = seq_param->seq.frame_lv_param.max_dec_qp;
    if (0x31 < uVar4 - 1U)
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.frame_lv_param.max_dec_qp",uVar4,1,0x32);
        iVar1 = -1;
    }
    uVar4 = seq_param->seq.frame_lv_advance_param.min_qp;
    if (0x32 < uVar4 - 1U)
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.frame_lv_advance_param.min_qp",uVar4,1,0x33);
        iVar1 = -1;
    }
    uVar4 = seq_param->seq.frame_lv_advance_param.max_qp;
    if (0x32 < uVar4 - 1U)
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.frame_lv_advance_param.max_qp",uVar4,1,0x33);
        iVar1 = -1;
    }
    uVar4 = seq_param->seq.frame_lv_advance_param.min_qp;
    uVar5 = seq_param->seq.frame_lv_advance_param.max_qp;
    if ((int)uVar5 < (int)uVar4)
    {
        CamOsPrintf("ERROR: %s(%d) shouold be < %s(%d)\n","seq_param->seq.frame_lv_advance_param.min_qp" ,uVar4,"seq_param->seq.frame_lv_advance_param.max_qp",uVar5);
        iVar1 = -1;
    }
    uVar4 = seq_param->seq.frame_lv_advance_param.min_i_qp;
    if (0x32 < uVar4 - 1U)
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.frame_lv_advance_param.min_i_qp",uVar4,1,0x33);
        iVar1 = -1;
    }
    uVar4 = seq_param->seq.frame_lv_advance_param.max_i_qp;
    if (0x32 < uVar4 - 1U)
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.frame_lv_advance_param.max_i_qp",uVar4,1,0x33);
        iVar1 = -1;
    }
    uVar4 = seq_param->seq.frame_lv_advance_param.min_i_qp;
    uVar5 = seq_param->seq.frame_lv_advance_param.max_i_qp;
    if ((int)uVar5 < (int)uVar4)
    {
        CamOsPrintf("ERROR: %s(%d) shouold be < %s(%d)\n", "seq_param->seq.frame_lv_advance_param.min_i_qp",uVar4, "seq_param->seq.frame_lv_advance_param.max_i_qp",uVar5);
        iVar1 = -1;
    }
    iVar3 = seq_param->seq.frame_lv_advance_param.ip_qp_delta;
    if (0x18 < iVar3 + 0xcU)
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.frame_lv_advance_param.ip_qp_delta",iVar3,-0xc,0xc);
        iVar1 = -1;
    }
    uVar2 = seq_param->seq.frame_lv_advance_param.max_ip_prop;
    if (200000 < uVar2)
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.frame_lv_advance_param.max_ip_prop",uVar2,0,200000);
        iVar1 = -1;
    }
    uVar2 = seq_param->seq.frame_lv_advance_param.i_bit_refer_pre_period;
    if (1 < uVar2)
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.frame_lv_advance_param.i_bit_refer_pre_period",uVar2,0,1);
        iVar1 = -1;
    }
    uVar2 = seq_param->seq.frame_lv_advance_param.min_ip_model_bpp_ratio;
    if (10 < uVar2)
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.frame_lv_advance_param.min_ip_model_bpp_ratio",uVar2,0,10);
        iVar1 = -1;
    }
    uVar2 = seq_param->seq.frame_lv_advance_param.deflicker_min_intra_bit_ratio;
    if (0xe < uVar2)
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.frame_lv_advance_param.deflicker_min_intra_bit_ratio",uVar2,0,0xe);
        iVar1 = -1;
    }
    uVar4 = seq_param->seq.frame_lv_advance_param.deflicker_max_ip_dec_qp;
    if (0x31 < uVar4 - 1U)
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.frame_lv_advance_param.deflicker_max_ip_dec_qp",uVar4,1,0x32);
        iVar1 = -1;
    }
    uVar4 = seq_param->seq.frame_lv_advance_param.deflicker_max_ip_inc_qp;
    if (0x31 < uVar4 - 1U)
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.frame_lv_advance_param.deflicker_max_ip_inc_qp",uVar4,1,0x32);
        iVar1 = -1;
    }
    uVar2 = seq_param->seq.frame_lv_advance_param.deflicker_min_intra_bit_ratio_ex;
    if (8 < uVar2)
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.frame_lv_advance_param.deflicker_min_intra_bit_ratio_ex",uVar2,0,8);
        iVar1 = -1;
    }
    uVar2 = seq_param->seq.frame_lv_advance_param.advance_options;
    if (0x1f < uVar2)
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.frame_lv_advance_param.advance_options",uVar2,0,0x1f);
        iVar1 = -1;
    }
    uVar4 = seq_param->seq.frame_lv_advance_param.quality_style;
    if (2 < uVar4 - 1U)
    {
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "seq_param->seq.frame_lv_advance_param.quality_style",uVar4,1,3);
        iVar1 = -1;
    }
    return iVar1;
}

static int check_large_roi_area(seq_param_t *seq_param, pic_param_t *pic_param)
{
    u32 uVar1;
    int v1;
    int iVar2;
    int map_side_log2[3];
    char rc_log_buf[256];

    map_side_log2[0] = 6;
    map_side_log2[1] = 5;
    map_side_log2[2] = 5;
    uVar1 = 0;
    if ((pic_param->init_in.roi_map_param.roi_qp_mode != 0) && (uVar1 = 0, pic_param->init_in.roi_map_param.roi_qp_map_en != 0))
    {
        uVar1 = map_side_log2[seq_param->seq.enc_param.codec_type];
        iVar2 = 1 << (uVar1 & 0xff);
        rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
        iVar2 = (int)((((seq_param->seq.enc_param.pic_width - 1) + iVar2) >> (uVar1 & 0xff)) * ((iVar2 + (seq_param->seq.enc_param.pic_height - 1)) >> (uVar1 & 0xff))) / 10;
        v1 = pic_param->init_in.roi_map_param.roi_cnt;
        uVar1 = (u32)(iVar2 < v1);
        if ((int)(rc_log_ctrl << 0x1b) < 0)
        {
            iVar2 = CamOsSnprintf(rc_log_buf,0x100, "    %-24s: roi_cnt=%d, check_large_roi_area_cnt=%d, is_large=%d\n", "check_large_roi_area",v1,iVar2,uVar1);
            if (0xff < iVar2)
            {
                rc_log_buf[0xfe] = '\n';
                rc_log_buf[0xff] = 0;
            }
            CamOsPrintString(rc_log_buf);
        }
    }
    return uVar1;
}

static void update_deflicker_i_r_model_stable_flag(seq_param_t *seq_param, pic_param_t *pic_param)
{
    FLOAT_T          real_i_bits_ratio;
    FLOAT_T          max_i_bits;
    r_model_group_t *r_model_group = &seq_param->temp.r_model_group;

    rc_buf_model_t * rc_buf        = &seq_param->temp.rc_buf_model;
    max_i_bits = SWFINIT(rc_buf->intra_xmit_pic_bit ? rc_buf->intra_xmit_pic_bit : rc_buf->xmit_pic_bit, 0);
    if (seq_param->seq.frame_lv_param.rc_mode == AVBR || seq_param->seq.frame_lv_param.rc_mode == CVBR)
    {
        real_i_bits_ratio = SWFDIV(SWFMUL(SWFINIT(pic_param->end_in.real_pic_bit, 0), SWFINIT(100, 0)), rc_buf->still_percent);
    }
    else
        real_i_bits_ratio = SWFINIT(pic_param->end_in.real_pic_bit, 0);
    real_i_bits_ratio = SWFDIV(real_i_bits_ratio, max_i_bits);
    if (FGT(SWFINIT(1, -1), real_i_bits_ratio))
        r_model_group->intra_model.model_stable = 0;
    RC_LOG(seq_param, RC_LOG_RQ_MODEL, " i_r_model_stable:  THRED=%s real_i_bits_ratio=%s model_stable=%d \n", SZ_FLOAT(SWFINIT(1, -1), 0), SZ_FLOAT(real_i_bits_ratio, 1), r_model_group->intra_model.model_stable);
}

static int rc_get_allow_hw_deflicker_flag(seq_param_t *seq_param)
{
    int iVar1;
    u32 v3;
    u32 v1;
    char rc_log_buf[256];

    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if (seq_param->temp.seq_pos_param.curr_intraperiod_pos == 0)
    {
        v1 = 0;
        if ((rc_log_ctrl & 0x10) == 0)
            return 0;
        iVar1 = CamOsSnprintf(rc_log_buf,0x100,"    %-24s: allow_hw_deflicker_flag=%d\n", "rc_get_allow_hw_deflicker_flag",0);
        if (0xff < iVar1)
        {
            rc_log_buf[0xff] = 0;
            rc_log_buf[0xfe] = '\n';
        }
        goto LAB_600268dc;
    }
    if (seq_param->temp.seq_pos_param.alpha_blend_indicate_pos < seq_param->seq.gop_param.intra_period * 2)
    {
        v1 = 0;
    }
    else
    {
        v3 = seq_param->temp.frame_seq_param.pre_period_md_info;
        iVar1 = seq_param->temp.r_model_group.intra_model.model_stable;
        if (v3 < 0x65)
        {
            if ((iVar1 != 0) || (99 < seq_param->temp.seq_pos_param.scene_frame_idx))
            {
                if (9 < (int)v3)
                    goto LAB_6002698e;
                goto LAB_6002690c;
            }
            v1 = 0;
        }
        else if (iVar1 == 0)
        {
        LAB_6002698e:
            v1 = 0;
        }
        else
        {
        LAB_6002690c:
            v1 = (u32)(seq_param->temp.rc_unstable_flag == 0);
        }
        if ((rc_log_ctrl & 0x10) != 0)
        {
            iVar1 = CamOsSnprintf(rc_log_buf,0x100, "    %-24s: allow_hw_deflicker_flag=%d (i_r_model_unstable_flag=%d, md_info=%d) rc_unstable_flag=%d\n" ,"rc_get_allow_hw_deflicker_flag",v1,iVar1,v3, seq_param->temp.rc_unstable_flag);
            if (0xff < iVar1)
            {
                rc_log_buf[0xfe] = '\n';
                rc_log_buf[0xff] = 0;
            }
            CamOsPrintString(rc_log_buf);
        }
    }
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if (-1 < (int)(rc_log_ctrl << 0x1b))
        return v1;
    iVar1 = CamOsSnprintf(rc_log_buf,0x100, "    %-24s: allow_hw_deflicker_flag=%d alpha_blend_indicate_pos=%d curr_intraperiod_pos=%d\n" ,"rc_get_allow_hw_deflicker_flag",v1, seq_param->temp.seq_pos_param.alpha_blend_indicate_pos, seq_param->temp.seq_pos_param.curr_intraperiod_pos);
    if (0xff < iVar1)
    {
        rc_log_buf[0xfe] = '\n';
        rc_log_buf[0xff] = 0;
    }
LAB_600268dc:
    CamOsPrintString(rc_log_buf);
    return v1;
}

static void init_rc_buf(seq_param_t *seq_param, int xmit_bps, int buf_size_ms)
{
    u32 uVar1;
    int iVar2;
    int v2;
    u64 uVar3;
    s64 lVar4;
    s64 sVar5;
    char rc_log_buf[256];

    iVar2 = seq_param->seq.frame_lv_param.rc_mode;
    if (iVar2 == 2)
    {
        if (seq_param->seq.frame_lv_param.avbr_bitrate_mode == 1)
        {
            buf_size_ms = buf_size_ms * 5;
        }
        else
        {
        LAB_60026ddc:
            buf_size_ms = ((u32)(buf_size_ms * 100) / (u32)(seq_param->seq.frame_lv_param.min_still_percent));
        }
    }
    else if (iVar2 == 3)
        goto LAB_60026ddc;
    uVar3 = fw_util_min_64b((s64)(xmit_bps / 1000) * (s64)buf_size_ms,0x7fffffff);
    uVar1 = seq_param->seq.frame_lv_param.initial_buf_level;
    seq_param->temp.rc_buf_model.prevent_overflow_shift = 1;
    iVar2 = (int)uVar3 >> 0x1f;
    seq_param->temp.rc_buf_model.buf_size = (int)uVar3;
    if (uVar1 < 8)
    {
        uVar1 = uVar1 * 6 + 2;
        lVar4 = (u64)uVar1 * (uVar3 & 0xffffffff);
        lVar4 = ((s64)((((u64)(u32)(uVar1 * iVar2 + (int)((u64)lVar4 >> 0x20)) << 32) | (u32)((int)lVar4))) / (s64)(100));
        sVar5 = fw_util_min_64b(lVar4,0x7fffffff);
        uVar1 = seq_param->seq.frame_lv_param.initial_buf_level;
        seq_param->temp.rc_buf_model.init_level = (int)sVar5;
        if (5 < uVar1)
            goto LAB_60026df6;
        iVar2 = 0;
    }
    else
    {
        uVar1 = uVar1 * 6 + 2;
        lVar4 = (u64)uVar1 * (uVar3 & 0xffffffff);
        lVar4 = ((s64)((((u64)(u32)(uVar1 * iVar2 + (int)((u64)lVar4 >> 0x20)) << 32) | (u32)((int)lVar4))) / (s64)(100));
        sVar5 = fw_util_min_64b(lVar4,0x7fffffff);
        uVar1 = seq_param->seq.frame_lv_param.initial_buf_level;
        seq_param->temp.rc_buf_model.init_level = (int)sVar5;
        if (uVar1 < 0xe)
        {
            if (uVar1 < 0xc)
            {
                seq_param->temp.rc_buf_model.prevent_overflow_shift = 1;
                goto LAB_60026df6;
            }
            iVar2 = 2;
        }
        else
            iVar2 = 3;
    }
    seq_param->temp.rc_buf_model.prevent_overflow_shift = iVar2;
LAB_60026df6:
    if ((seq_param->seq.frame_lv_param.rc_mode == 2) && (seq_param->seq.frame_lv_param.avbr_bitrate_mode == 1))
        seq_param->temp.rc_buf_model.init_level = 0;
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    v2 = seq_param->temp.rc_buf_model.init_level;
    seq_param->temp.rc_buf_model.underflow_num = 0;
    iVar2 = rc_log_ctrl << 0x1d;
    seq_param->temp.rc_buf_model.buf_level = v2;
    seq_param->temp.rc_buf_model.real_buf_level = v2;
    seq_param->temp.rc_buf_model.intra_xmit_pic_bit = 0;
    seq_param->temp.rc_buf_model.inter_xmit_pic_bit[0] = 0;
    seq_param->temp.rc_buf_model.inter_xmit_pic_bit[1] = 0;
    seq_param->temp.rc_buf_model.inter_xmit_pic_bit[2] = 0;
    seq_param->temp.rc_buf_model.inter_xmit_pic_bit[3] = 0;
    seq_param->temp.rc_buf_model.inter_xmit_pic_bit[4] = 0;
    seq_param->temp.rc_buf_model.inter_xmit_pic_bit[5] = 0;
    seq_param->temp.rc_buf_model.inter_xmit_pic_bit[6] = 0;
    seq_param->temp.rc_buf_model.inter_xmit_pic_bit[7] = 0;
    if (iVar2 < 0)
    {
        iVar2 = CamOsSnprintf(rc_log_buf,0x100,"    %-24s: buf_size=%d, init_level=buf_level=%d\n", "init_rc_buf",seq_param->temp.rc_buf_model.buf_size,v2);
        if (0xff < iVar2)
        {
            rc_log_buf[0xff] = 0;
            rc_log_buf[0xfe] = '\n';
        }
        CamOsPrintString(rc_log_buf);
    }
}

static void update_rc_buf(seq_param_t *seq_param, int pic_bit, int *filter_bytes_size)
{
    FLOAT_T FVar1;
    FLOAT_T y;
    u32 uVar2;
    s32 sVar3;
    s32 x;
    u32 uVar4;
    int iVar5;
    u32 uVar6;
    int iVar7;
    int iVar8;
    r_model_group_t *prVar9;
    r_model_t *prVar10;
    s64 sVar11;
    char rc_log_buf[256];

    uVar4 = seq_param->temp.rc_buf_model.real_buf_level;
    prVar10 = seq_param->temp.r_model_group.curr_model;
    prVar9 = &seq_param->temp.r_model_group;
    iVar8 = seq_param->temp.seq_pos_param.curr_gop_idx;
    iVar5 = seq_param->seq.frame_lv_param.rc_mode;
    if (iVar5 == 2)
    {
        if (seq_param->seq.frame_lv_param.avbr_bitrate_mode == 0)
        {
        LAB_600287cc:
            FVar1 = SWFINIT(pic_bit,0);
            y = SWFINIT(100,0);
            FVar1 = SWFMUL(FVar1,y);
            FVar1 = SWFDIV(FVar1,seq_param->temp.rc_buf_model.still_percent);
            uVar2 = SWFINT(FVar1);
            iVar5 = ((int)uVar2 >> 0x1f) + (u32)((u32)(uVar4) + (u32)(uVar2) < (u32)(uVar4));
            goto LAB_600287fa;
        }
    }
    else if (iVar5 == 3)
        goto LAB_600287cc;
    iVar5 = (pic_bit >> 0x1f) + (u32)((u32)(uVar4) + (u32)(pic_bit) < (u32)(uVar4));
    uVar2 = pic_bit;
LAB_600287fa:
    if ((r_model_group_t *)prVar10 == prVar9)
    {
        uVar6 = seq_param->temp.rc_buf_model.intra_xmit_pic_bit;
    }
    else
        uVar6 = seq_param->temp.rc_buf_model.inter_xmit_pic_bit[iVar8];
    if (uVar6 == 0)
        uVar6 = seq_param->temp.rc_buf_model.xmit_pic_bit;
    sVar11 = fw_util_min_max_64b((-0x7fffffff - 1),0x7fffffff, (((u64)(u32)(((((int)uVar4 >> 0x1f) + iVar5) - ((int)uVar6 >> 0x1f)) - (u32)(uVar4 + uVar2 < uVar6)) << 32) | (u32)((uVar4 + uVar2) - uVar6)));
    seq_param->temp.rc_buf_model.buf_level = (int)sVar11;
    sVar3 = fw_util_max(0,-(int)sVar11);
    *filter_bytes_size = sVar3 >> 3;
    x = seq_param->temp.rc_buf_model.buf_level;
    sVar3 = seq_param->temp.rc_buf_model.buf_size;
    seq_param->temp.rc_buf_model.real_buf_level = x;
    sVar3 = fw_util_min_max(0,sVar3,x);
    iVar5 = seq_param->seq.frame_lv_param.rc_mode;
    seq_param->temp.rc_buf_model.buf_level = sVar3;
    if ((((iVar5 == 2) && (seq_param->seq.frame_lv_param.avbr_bitrate_mode == 1)) && (seq_param->temp.rc_unstable_flag == 0)) && (iVar5 = seq_param->temp.rc_buf_model.init_level, iVar5 < sVar3))
        seq_param->temp.rc_buf_model.buf_level = ((sVar3 - iVar5) * 5) / 10 + iVar5;
    iVar5 = seq_param->temp.rc_buf_model.underflow_num;
    if (seq_param->temp.rc_buf_model.real_buf_level < 0)
    {
        iVar7 = seq_param->seq.gop_param.intra_period;
        seq_param->temp.rc_buf_model.underflow_num = iVar5 + 1;
        sVar3 = fw_util_min(iVar7 * 0x14,iVar5 + 1);
        seq_param->temp.rc_buf_model.underflow_num = sVar3;
    }
    else if (0 < iVar5)
        seq_param->temp.rc_buf_model.underflow_num = iVar5 + -1;
    if ((r_model_group_t *)prVar10 == prVar9)
    {
        iVar5 = seq_param->temp.rc_buf_model.intra_xmit_pic_bit;
    }
    else
        iVar5 = seq_param->temp.rc_buf_model.inter_xmit_pic_bit[iVar8];
    if (iVar5 == 0)
        iVar5 = seq_param->temp.rc_buf_model.xmit_pic_bit;
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if ((int)(rc_log_ctrl << 0x1d) < 0)
    {
        iVar5 = CamOsSnprintf(rc_log_buf,0x100,"    %-24s: +%d -%d buf_level=%d(%d)\n","update_rc_buf", pic_bit,iVar5,seq_param->temp.rc_buf_model.buf_level, seq_param->temp.rc_buf_model.real_buf_level);
        if (0xff < iVar5)
        {
            rc_log_buf[0xfe] = '\n';
            rc_log_buf[0xff] = 0;
        }
        CamOsPrintString(rc_log_buf);
    }
}

static int alloc_pic_bit(seq_param_t *seq_param)
{
    u64 uVar1;
    FLOAT_T FVar2;
    FLOAT_T FVar3;
    int iVar4;
    s32 sVar5;
    char *pcVar6;
    s32 v1;
    u32 x;
    u32 y;
    u32 uVar7;
    int iVar8;
    u32 uVar9;
    int iVar10;
    r_model_group_t *prVar11;
    r_model_t *prVar12;
    s64 sVar13;
    FLOAT_T weight;
    char rc_log_buf[256];

    iVar10 = seq_param->temp.rc_buf_model.buf_size;
    iVar8 = seq_param->temp.rc_buf_model.buf_level;
    prVar12 = seq_param->temp.r_model_group.curr_model;
    prVar11 = &seq_param->temp.r_model_group;
    if (iVar10 + (-0x7fffffff - 1) < iVar8)
    {
        iVar4 = seq_param->temp.rc_buf_model.init_level;
        if (iVar8 < iVar4)
        {
            uVar1 = (s64)iVar4 * -2;
            sVar13 = fw_util_min_64b(((s64)iVar8 * 3 + ((s64)(int)(uVar1 >> 0x20) << 0x20 | (uVar1 & 0xffffffff))) - (s64)iVar10,0x7fffffff);
            FVar2 = SWFINIT((s32)sVar13,0);
            FVar3 = SWFINIT(seq_param->temp.rc_buf_model.init_level - seq_param->temp.rc_buf_model.buf_size,0);
        }
        else
        {
            FVar2 = SWFINIT(iVar8 - iVar10,0);
            FVar3 = SWFINIT(seq_param->temp.rc_buf_model.init_level - seq_param->temp.rc_buf_model.buf_size,0);
        }
        weight = SWFDIV(FVar2,FVar3);
        if ((((int)(seq_param->seq.frame_lv_advance_param.advance_options << 0x1f) < 0) && (((r_model_group_t *)prVar12 == prVar11 || (sVar5 = SWFINT(seq_param->temp.rc_buf_model.bit_clip.period_inter_frame_left), sVar5 < 3 )))) || ((seq_param->seq.frame_lv_advance_param.deflicker_min_intra_bit_ratio_ex != 0 && ((r_model_group_t *)prVar12 == prVar11))))
        {
            FVar3 = SWFINIT(0xd9,-8);
            iVar8 = FGT(FVar3,weight);
            if (iVar8 == 0)
            {
                FVar3 = SWFINIT(3,0);
                iVar8 = FGT(weight,FVar3);
                if (iVar8 != 0)
                {
                    iVar10 = seq_param->temp.rc_buf_model.init_level;
                    iVar8 = seq_param->temp.rc_buf_model.buf_level;
                    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
                    if ((int)(rc_log_ctrl << 0x1b) < 0)
                    {
                        pcVar6 = FCONVERTtoS(weight,seq_param->temp.sz_float[0]);
                        iVar4 = CamOsSnprintf(rc_log_buf,0x100,"    %-24s: org weight=%s => ","alloc_pic_bit", pcVar6);
                        if (0xff < iVar4)
                        {
                            rc_log_buf[0xff] = 0;
                            rc_log_buf[0xfe] = '\n';
                        }
                        CamOsPrintString(rc_log_buf);
                    }
                    FVar2 = SWFINIT((iVar10 - seq_param->temp.rc_buf_model.buf_size) + (iVar8 - iVar10) / 2, 0);
                    FVar3 = SWFINIT(seq_param->temp.rc_buf_model.init_level - seq_param->temp.rc_buf_model.buf_size,0);
                    goto LAB_60028302;
                }
            }
            else
            {
                iVar10 = seq_param->temp.rc_buf_model.init_level;
                iVar8 = seq_param->temp.rc_buf_model.buf_level;
                rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
                if ((int)(rc_log_ctrl << 0x1b) < 0)
                {
                    pcVar6 = FCONVERTtoS(weight,seq_param->temp.sz_float[0]);
                    iVar4 = CamOsSnprintf(rc_log_buf,0x100,"    %-24s: org weight=%s => ","alloc_pic_bit", pcVar6);
                    if (0xff < iVar4)
                    {
                        rc_log_buf[0xfe] = '\n';
                        rc_log_buf[0xff] = 0;
                    }
                    CamOsPrintString(rc_log_buf);
                }
                FVar3 = SWFINIT((iVar10 - seq_param->temp.rc_buf_model.buf_size) + (iVar8 - iVar10) / 2,0) ;
                FVar2 = SWFINIT(seq_param->temp.rc_buf_model.init_level - seq_param->temp.rc_buf_model.buf_size,0);
                weight = SWFDIV(FVar3,FVar2);
                rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
                if ((int)(rc_log_ctrl << 0x1b) < 0)
                {
                    pcVar6 = FCONVERTtoS(weight,seq_param->temp.sz_float[0]);
                    iVar8 = CamOsSnprintf(rc_log_buf,0x100,"%s\n",pcVar6);
                    if (0xff < iVar8)
                    {
                        rc_log_buf[0xfe] = '\n';
                        rc_log_buf[0xff] = 0;
                    }
                    CamOsPrintString(rc_log_buf);
                }
            }
        }
    }
    else
    {
        FVar2 = SWFINIT((-0x7fffffff - 1),0);
        FVar3 = SWFINIT(seq_param->temp.rc_buf_model.init_level - seq_param->temp.rc_buf_model.buf_size,0);
    LAB_60028302:
        weight = SWFDIV(FVar2,FVar3);
    }
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if ((int)(rc_log_ctrl << 0x1b) < 0)
    {
        iVar8 = CamOsSnprintf(rc_log_buf,0x100,"    %-24s: ","alloc_pic_bit");
        if (0xff < iVar8)
        {
            rc_log_buf[0xfe] = '\n';
            rc_log_buf[0xff] = 0;
        }
        CamOsPrintString(rc_log_buf);
    }
    FVar3 = SWFINIT(0x1a,-8);
    FVar2 = SWFINIT(0xc,0);
    weight = FMINMAX(FVar3,FVar2,weight);
    if (seq_param->seq.frame_lv_param.rc_mode == 1)
    {
        FVar3 = SWFINIT(1,0);
        FVar3 = SWFSUB(weight,FVar3);
        iVar8 = FSIG(FVar3);
        if (iVar8 < 0)
        {
            FVar3 = SWFMUL(weight,seq_param->temp.rc_buf_model.vbr_overflow_weight);
            FVar2 = SWFINIT(0x7d70,-0xf);
            weight = FMIN(FVar3,FVar2);
        }
    }
    FVar3 = SWFMUL((seq_param->temp.r_model_group.curr_model)->bpp,weight);
    FVar2 = SWFINIT(seq_param->temp.frame_seq_param.num_pixel_in_pic,0);
    FVar3 = SWFMUL(FVar3,FVar2);
    sVar5 = SWFINT(FVar3);
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if ((int)(rc_log_ctrl << 0x1b) < 0)
    {
        pcVar6 = FCONVERTtoS(weight,seq_param->temp.sz_float[0]);
        iVar8 = CamOsSnprintf(rc_log_buf,0x100,"weight=%s pic_bit=%d => ",pcVar6,sVar5);
        if (0xff < iVar8)
        {
            rc_log_buf[0xfe] = '\n';
            rc_log_buf[0xff] = 0;
        }
        CamOsPrintString(rc_log_buf);
    }
    uVar9 = seq_param->seq.frame_lv_param.rc_mode;
    if (uVar9 < 4)
    {
        iVar10 = seq_param->temp.rc_buf_model.buf_size;
        iVar8 = seq_param->temp.rc_buf_model.buf_level;
        if ((r_model_group_t *)prVar12 == prVar11)
        {
            uVar7 = seq_param->temp.rc_buf_model.prevent_overflow_shift;
            iVar10 = iVar10 - iVar8;
            if (iVar10 < sVar5 >> (uVar7 & 0xff))
                sVar5 = iVar10 << (uVar7 & 0xff);
            if (1 < uVar9 - 2U)
                goto LAB_6002847c;
            iVar8 = seq_param->temp.rc_buf_model.intra_xmit_pic_bit;
        }
        else
            iVar8 = seq_param->temp.rc_buf_model.inter_xmit_pic_bit [seq_param->temp.seq_pos_param.curr_gop_idx] - iVar8;
        sVar5 = fw_util_min(sVar5,iVar10 + iVar8);
    }
LAB_6002847c:
    if (seq_param->seq.frame_lv_param.rc_mode == 0)
    {
        iVar8 = seq_param->temp.rc_buf_model.xmit_pic_bit;
        iVar10 = seq_param->temp.rc_buf_model.buf_level;
        if ((iVar10 < iVar8) && (iVar8 = iVar8 - iVar10, sVar5 < iVar8))
        {
            FVar3 = SWFINIT(iVar8,0);
            FVar2 = SWFINIT(seq_param->temp.rc_buf_model.xmit_pic_bit,0);
            weight = SWFDIV(FVar3,FVar2);
            FVar3 = SWFINIT(1,-1);
            FVar2 = SWFINIT(sVar5,0);
            FVar2 = SWFMUL(FVar2,weight);
            FVar3 = SWFMUL(FVar3,FVar2);
            v1 = SWFINT(FVar3);
            rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
            if ((int)(rc_log_ctrl << 0x1b) < 0)
            {
                pcVar6 = FCONVERTtoS(weight,seq_param->temp.sz_float[0]);
                iVar8 = CamOsSnprintf(rc_log_buf,0x100,"<weight = %s, extra_pic_bit = %d> ",pcVar6,v1);
                if (0xff < iVar8)
                {
                    rc_log_buf[0xff] = 0;
                    rc_log_buf[0xfe] = '\n';
                }
                CamOsPrintString(rc_log_buf);
            }
            sVar5 = fw_util_min(sVar5 + v1, seq_param->temp.rc_buf_model.xmit_pic_bit - seq_param->temp.rc_buf_model.buf_level);
        }
    }
    x = fw_util_max(sVar5,400);
    if ((r_model_group_t *)prVar12 == prVar11)
    {
        y = seq_param->seq.frame_lv_advance_param.max_i_size_bit;
    }
    else
        y = seq_param->seq.frame_lv_advance_param.max_p_size_bit;
    seq_param->temp.rc_buf_model.buffer_weight = weight;
    if (y != 0)
        x = fw_util_umin(x,y);
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if ((int)(rc_log_ctrl << 0x1b) < 0)
    {
        iVar8 = CamOsSnprintf(rc_log_buf,0x100,"pic_bit=%d, buf_level=%d, buf_size=%d\n",x, seq_param->temp.rc_buf_model.buf_level, seq_param->temp.rc_buf_model.buf_size);
        if (0xff < iVar8)
        {
            rc_log_buf[0xfe] = '\n';
            rc_log_buf[0xff] = 0;
        }
        CamOsPrintString(rc_log_buf);
    }
    return x;
}

static void do_i_bit_refer_pre_period(seq_param_t *seq_param, pic_param_t *pic_param)
{
    int iVar1;
    s32 v5;
    int iVar2;
    int iVar3;
    int iVar4;
    char rc_log_buf[256];

    if (seq_param->seq.para_changed != 0)
        return;
    if (seq_param->temp.frame_seq_param.para_changed_in_period != 0)
        return;
    if (seq_param->seq.frame_lv_advance_param.i_bit_refer_pre_period != 1)
        return;
    iVar3 = seq_param->seq.gop_param.intra_period;
    if (iVar3 == 1)
        return;
    iVar1 = seq_param->temp.seq_pos_param.curr_intraperiod_pos;
    iVar4 = pic_param->init_in.is_intra;
    iVar2 = pic_param->init_out.pic_qp;
    if (iVar1 == 0)
    {
        if (iVar4 != 0)
            goto LAB_60027ab0;
    }
    else if (iVar4 != 0)
    {
        if (((1 < iVar1) && (iVar3 + -2 < seq_param->temp.rc_buf_model.pre_inter_qp_diff_accumulate * 3)) && (iVar3 + -1 < (seq_param->temp.rc_buf_model.pre_inter_qp_max - seq_param->temp.rc_buf_model.pre_inter_qp_min) * 3))
        {
            rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
            if ((int)(rc_log_ctrl << 0x1b) < 0)
            {
                iVar3 = CamOsSnprintf(rc_log_buf,0x100, "before force set intra qp:pre_intra_qp=%d,pre_inter_qp_total=%d,pic_qp=%d\n" ,seq_param->temp.rc_buf_model.pre_intra_qp, seq_param->temp.rc_buf_model.pre_inter_qp_total,iVar2);
                if (0xff < iVar3)
                {
                    rc_log_buf[0xfe] = '\n';
                    rc_log_buf[0xff] = 0;
                }
                CamOsPrintString(rc_log_buf);
            }
            iVar3 = seq_param->temp.rc_buf_model.pre_intra_qp;
            iVar2 = pic_param->init_out.pic_qp;
            iVar1 = ((int)(seq_param->temp.rc_buf_model.pre_inter_qp_total << 1) / (int)(seq_param->seq.gop_param.intra_period + -1));
            iVar3 = (iVar1 + iVar2 * 3 + iVar3 * 5) / 10;
            pic_param->init_out.pic_qp = iVar3;
            v5 = fw_util_min_max(seq_param->seq.frame_lv_advance_param.min_i_qp, seq_param->seq.frame_lv_advance_param.max_i_qp,iVar3);
            pic_param->init_out.pic_qp = v5;
            rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
            if ((int)(rc_log_ctrl << 0x1b) < 0)
            {
                iVar3 = seq_param->seq.gop_param.intra_period;
                iVar3 = CamOsSnprintf(rc_log_buf,0x100, "3*%d > %d   and  3*[%d-%d] > %d  ,so force set intra qp with %d\n", seq_param->temp.rc_buf_model.pre_inter_qp_diff_accumulate,iVar3 + -2 ,seq_param->temp.rc_buf_model.pre_inter_qp_max, seq_param->temp.rc_buf_model.pre_inter_qp_min,iVar3 + -1,v5);
                if (0xff < iVar3)
                {
                    rc_log_buf[0xfe] = '\n';
                    rc_log_buf[0xff] = 0;
                }
                CamOsPrintString(rc_log_buf);
            }
        }
    LAB_60027ab0:
        seq_param->temp.rc_buf_model.pre_intra_qp = pic_param->init_out.pic_qp;
        iVar3 = 0;
        seq_param->temp.rc_buf_model.pre_inter_qp_diff_accumulate = 0;
        seq_param->temp.rc_buf_model.pre_inter_qp_min = 0xff;
        seq_param->temp.rc_buf_model.pre_inter_qp_max = 0;
        goto LAB_60027ac2;
    }
    if ((seq_param->temp.seq_pos_param.curr_idx_in_intraperiod != 1) && (seq_param->temp.rc_buf_model.pre_qp != iVar2))
        seq_param->temp.rc_buf_model.pre_inter_qp_diff_accumulate = seq_param->temp.rc_buf_model.pre_inter_qp_diff_accumulate + 1;
    iVar3 = pic_param->init_out.pic_qp;
    if (iVar3 < seq_param->temp.rc_buf_model.pre_inter_qp_min)
        seq_param->temp.rc_buf_model.pre_inter_qp_min = iVar3;
    iVar3 = pic_param->init_out.pic_qp;
    if (seq_param->temp.rc_buf_model.pre_inter_qp_max < iVar3)
        seq_param->temp.rc_buf_model.pre_inter_qp_max = iVar3;
    iVar3 = seq_param->temp.rc_buf_model.pre_inter_qp_total + pic_param->init_out.pic_qp;
LAB_60027ac2:
    seq_param->temp.rc_buf_model.pre_inter_qp_total = iVar3;
}

#define RC_XMIT_PIC_BIT()                                                                                 \
    (is_intra ? (rc_buf->intra_xmit_pic_bit ? rc_buf->intra_xmit_pic_bit : rc_buf->xmit_pic_bit)          \
              : (rc_buf->inter_xmit_pic_bit[curr_gop_idx] ? rc_buf->inter_xmit_pic_bit[curr_gop_idx] : rc_buf->xmit_pic_bit))

static int ss_rc_cvbr_new_param_equal_cur_param(cvbr_param_t *new_cvbr_param, cvbr_param_t *cur_cvbr_param)
{
    int ret = 0;

    if (new_cvbr_param->long_term_stats_time == cur_cvbr_param->long_term_stats_time
        && new_cvbr_param->long_term_max_bitrate == cur_cvbr_param->long_term_max_bitrate
        && new_cvbr_param->long_term_min_bitrate == cur_cvbr_param->long_term_min_bitrate
        && new_cvbr_param->short_term_stats_time == cur_cvbr_param->short_term_stats_time)
    {
        ret = 1;
    }

    return ret;
}

static int ss_rc_cvbr_get_state_by_level(rc_cvbr_group_t *rc_cvbr_group)
{
    int long_term_state;

    if (rc_cvbr_group->long_term_curr_level < rc_cvbr_group->long_term_min_level)
    {
        long_term_state = CVBR_STATE_LOWER_THAN_MIN;
    }
    else if (rc_cvbr_group->long_term_curr_level > rc_cvbr_group->long_term_use_short_max_level)
    {
        if (rc_cvbr_group->long_term_curr_level > rc_cvbr_group->long_term_max_level)
        {
            long_term_state = CVBR_STATE_HIGHER_THAN_MAX;
        }
        else
        {
            long_term_state = CVBR_STATE_HIGHER_THAN_USE_SHORT_MAX;
        }
    }
    else
    {
        long_term_state = CVBR_STATE_NORMAL;
    }

    return long_term_state;
}

u32 ss_rc_cvbr_longterm_init(seq_param_t *seq_param)
{
    s64 *psVar1;
    u64 uVar2;
    u32 uVar3;
    int iVar4;
    FLOAT_T FVar5;
    FLOAT_T FVar6;
    char *v1;
    int iVar7;
    u32 uVar8;
    rc_cvbr_group_t *prVar9;
    u32 v2;
    int iVar10;
    int iVar11;
    u32 uVar12;
    u32 uVar13;
    u32 uVar14;
    u64 uVar15;
    s64 sVar16;
    s64 lVar17;
    s64 lVar18;
    u32 local_158;
    u32 local_154;
    u64 local_150;
    char rc_log_buf[256];

    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    seq_param->temp.frame_seq_param.cur_cvbr_param.long_term_stats_time = seq_param->seq.cvbr_param.long_term_stats_time;
    seq_param->temp.frame_seq_param.cur_cvbr_param.long_term_max_bitrate = seq_param->seq.cvbr_param.long_term_max_bitrate;
    seq_param->temp.frame_seq_param.cur_cvbr_param.long_term_min_bitrate = seq_param->seq.cvbr_param.long_term_min_bitrate;
    seq_param->temp.frame_seq_param.cur_cvbr_param.short_term_stats_time = seq_param->seq.cvbr_param.short_term_stats_time;
    uVar3 = rc_log_ctrl & 1;
    psVar1 = &seq_param->temp.rc_cvbr_group.long_term_max_level;
    local_158 = (u32)*psVar1;
    uVar8 = *(u32 *)((int)&seq_param->temp.rc_cvbr_group.long_term_max_level + 4);
    lVar18 = *psVar1;
    lVar17 = *psVar1;
    if (local_158 == 0 && uVar8 == 0)
    {
        seq_param->temp.rc_cvbr_group.long_term_frame_num = 0;
        seq_param->temp.rc_cvbr_group.short_term_frame_num = 0;
        local_154 = uVar8;
        if (uVar3 != 0)
        {
            iVar4 = CamOsSnprintf(rc_log_buf, 0x100, "    %-24s: use_pre_rest_rate=%d long_term_max_level=%lld  long_term_frame_num=%d short_term_frame_num=%d\n", "ss_rc_cvbr_longterm_init", (u32)seq_param->temp.rc_cvbr_group.use_pre_rest_rate, lVar18, 0, 0);
            if (0xff < iVar4)
            {
                rc_log_buf[0xff] = 0;
                rc_log_buf[0xfe] = '\n';
            }
            CamOsPrintString(rc_log_buf);
            local_158 = 0;
            local_154 = 0;
        }
    }
    else
    {
        uVar12 = (u32)seq_param->temp.rc_cvbr_group.long_term_min_level;
        uVar14 = (u32)seq_param->temp.rc_cvbr_group.long_term_curr_level;
        local_158 = uVar14 - uVar12;
        local_154 = (*(int *)((int)&seq_param->temp.rc_cvbr_group.long_term_curr_level + 4) - *(int *)((int)&seq_param->temp.rc_cvbr_group.long_term_min_level + 4)) - (u32)(uVar14 < uVar12);
        if ((int)(u32)(local_158 == 0) <= (int)local_154)
            seq_param->temp.rc_cvbr_group.use_pre_rest_rate = 1;
        if (uVar3 != 0)
        {
            iVar4 = CamOsSnprintf(rc_log_buf, 0x100, "    %-24s: use_pre_rest_rate=%d long_term_max_level= %lld  pre_rest_rate=%lld \n", "ss_rc_cvbr_longterm_init", (u32)seq_param->temp.rc_cvbr_group.use_pre_rest_rate, lVar17, (((u64)(u32)(local_154) << 32) | (u32)(local_158)));
            if (0xff < iVar4)
            {
                rc_log_buf[0xfe] = '\n';
                rc_log_buf[0xff] = 0;
            }
            CamOsPrintString(rc_log_buf);
        }
    }
    uVar8 = seq_param->seq.cvbr_param.long_term_max_bitrate;
    uVar3 = seq_param->seq.gop_param.frame_rate.den;
    lVar17 = (u64)uVar8 * (u64)uVar3;
    uVar15 = ((u64)((((u64)(u32)(uVar8 * ((int)uVar3 >> 0x1f) + (int)((u64)lVar17 >> 0x20)) << 32) | (u32)((int)lVar17))) / (u64)((s64)seq_param->seq.gop_param.frame_rate.num));
    sVar16 = fw_util_min_64b(uVar15,0x7fffffff);
    iVar4 = seq_param->seq.gop_param.frame_rate.num;
    uVar14 = seq_param->seq.gop_param.frame_rate.den;
    uVar12 = seq_param->seq.cvbr_param.long_term_stats_time;
    seq_param->temp.rc_cvbr_group.long_term_max_pic_bit = (s32)sVar16;
    uVar3 = ((u32)(iVar4 * uVar12 * 0x3c) / (u32)(uVar14));
    uVar8 = seq_param->seq.cvbr_param.short_term_stats_time;
    seq_param->temp.rc_cvbr_group.long_term_period = uVar3;
    uVar3 = ((u32)(uVar8 * iVar4) / (u32)(uVar14));
    uVar14 = seq_param->seq.cvbr_param.max_bit_rate;
    prVar9 = &seq_param->temp.rc_cvbr_group;
    seq_param->temp.rc_cvbr_group.short_term_period = uVar3;
    uVar15 = (u64)uVar14 * (u64)uVar12;
    lVar17 = (uVar15 & 0xffffffff) * 0x3c;
    *(int *)&prVar9->long_term_buf_size = (int)lVar17;
    *(int *)((int)&seq_param->temp.rc_cvbr_group.long_term_buf_size + 4) = (int)(uVar15 >> 0x20) * 0x3c + (int)((u64)lVar17 >> 0x20);
    uVar15 = (u64)uVar12 * (u64)seq_param->seq.cvbr_param.long_term_max_bitrate;
    lVar17 = (uVar15 & 0xffffffff) * 0x3c;
    *(u32 *)((char *)&local_150 + 4) = (int)((u64)lVar17 >> 0x20);
    *(u32 *)((char *)&local_150 + 4) = (int)(uVar15 >> 0x20) * 0x3c + *(u32 *)((char *)&local_150 + 4);
    *(u32 *)&local_150 = (u32)lVar17;
    seq_param->temp.rc_cvbr_group.long_term_max_level = local_150;
    uVar15 = (u64)uVar12 * (u64)seq_param->seq.cvbr_param.long_term_min_bitrate;
    uVar2 = (uVar15 & 0xffffffff) * 0x3c;
    uVar13 = (u32)uVar2;
    uVar3 = (int)(uVar15 >> 0x20) * 0x3c + (int)(uVar2 >> 0x20);
    *(u32 *)&seq_param->temp.rc_cvbr_group.long_term_min_level = uVar13;
    *(u32 *)((int)&seq_param->temp.rc_cvbr_group.long_term_min_level + 4) = uVar3;
    *(u32 *)&seq_param->temp.rc_cvbr_group.long_term_curr_level = uVar13;
    *(u32 *)((int)&seq_param->temp.rc_cvbr_group.long_term_curr_level + 4) = uVar3;
    seq_param->temp.rc_cvbr_group.long_term_use_short_max_level = (u64)uVar8 * (u64)uVar14 + ((u64)uVar3 << 0x20 | (uVar2 & 0xffffffff));
    lVar17 = ((s64)(local_150) / (s64)(0x14));
    sVar16 = fw_util_min_64b(lVar17 + (((u64)(u32)(uVar3) << 32) | (u32)(uVar13)),local_150);
    seq_param->temp.rc_cvbr_group.long_term_reset_level = sVar16;
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if ((rc_log_ctrl & 1) != 0)
    {
        iVar4 = CamOsSnprintf(rc_log_buf, 0x100, "    %-24s:     long_term_max_pic_bit=%d  long_term_period=%d  short_term_period=%d   long_term_buf_size=%lld  long_term_max_level=%lld  long_term_min_level=%lld   long_term_curr_level=%lld  long_term_use_short_max_level=%lld  long_term_reset_level=%lld  \n", "ss_rc_cvbr_longterm_init", seq_param->temp.rc_cvbr_group.long_term_max_pic_bit, seq_param->temp.rc_cvbr_group.long_term_period, seq_param->temp.rc_cvbr_group.short_term_period, prVar9->long_term_buf_size, seq_param->temp.rc_cvbr_group.long_term_max_level, seq_param->temp.rc_cvbr_group.long_term_min_level, seq_param->temp.rc_cvbr_group.long_term_curr_level, seq_param->temp.rc_cvbr_group.long_term_use_short_max_level, sVar16);
        if (0xff < iVar4)
        {
            rc_log_buf[0xfe] = '\n';
            rc_log_buf[0xff] = 0;
        }
        CamOsPrintString(rc_log_buf);
    }
    if (seq_param->temp.rc_cvbr_group.use_pre_rest_rate != 0)
    {
        uVar3 = (u32)seq_param->temp.rc_cvbr_group.long_term_curr_level;
        uVar8 = (u32)seq_param->temp.rc_cvbr_group.long_term_max_level;
        iVar10 = *(int *)((int)&seq_param->temp.rc_cvbr_group.long_term_max_level + 4);
        iVar4 = local_158 + uVar3;
        iVar7 = local_154 + *(int *)((int)&seq_param->temp.rc_cvbr_group.long_term_curr_level + 4) + (u32)((u32)(local_158) + (u32)(uVar3) < (u32)(local_158));
        uVar3 = (u32)seq_param->temp.rc_cvbr_group.long_term_min_level;
        iVar11 = *(int *)((int)&seq_param->temp.rc_cvbr_group.long_term_min_level + 4);
        *(int *)&seq_param->temp.rc_cvbr_group.long_term_curr_level = iVar4;
        *(int *)((int)&seq_param->temp.rc_cvbr_group.long_term_curr_level + 4) = iVar7;
        uVar12 = uVar3 + uVar8;
        iVar11 = iVar11 + iVar10 + (u32)((u32)(uVar3) + (u32)(uVar8) < (u32)(uVar3));
        uVar3 = -(iVar11 >> 0x1f);
        iVar11 = iVar11 + (u32)((u32)(uVar12) + (u32)(uVar3) < (u32)(uVar12));
        sVar16 = fw_util_min_64b((((u64)(u32)(iVar7) << 32) | (u32)(iVar4)), (((u64)(u32)(iVar11 >> 1) << 32) | (u32)((uVar12 + uVar3) >> 1 | iVar11 * (-0x7fffffff - 1))));
        iVar4 = *(int *)((int)&seq_param->temp.rc_cvbr_group.long_term_max_level + 4);
        seq_param->temp.rc_cvbr_group.long_term_curr_level = sVar16;
        uVar8 = seq_param->seq.cvbr_param.long_term_min_bitrate;
        uVar12 = (u32)seq_param->temp.rc_cvbr_group.long_term_max_level;
        uVar14 = seq_param->seq.cvbr_param.long_term_max_bitrate - uVar8;
        uVar15 = ((s64)((((u64)(u32)((iVar4 - (int)((u64)sVar16 >> 0x20)) - (u32)(uVar12 < (u32)sVar16)) << 32) | (u32)(uVar12 - (u32)sVar16))) / (s64)(1000));
        lVar17 = (u64)uVar14 * (uVar15 & 0xffffffff);
        uVar3 = (u32)seq_param->temp.rc_cvbr_group.long_term_min_level;
        lVar18 = ((s64)((((u64)(u32)((iVar4 - *(int *)((int)&seq_param->temp.rc_cvbr_group. long_term_min_level + 4)) - (u32)(uVar12 < uVar3)) << 32) | (u32)(uVar12 - uVar3))) / (s64)(1000));
        lVar17 = ((s64)((((u64)(u32)(uVar14 * (int)(uVar15 >> 0x20) + (int)((u64)lVar17 >> 0x20)) << 32) | (u32)((int)lVar17))) / (s64)(lVar18));
        uVar15 = fw_util_min_64b(lVar17 + (u64)uVar8,0x7fffffff);
        iVar4 = seq_param->seq.gop_param.frame_rate.num;
        seq_param->temp.rc_cvbr_group.long_term_clip_max_bitrate = (u32)uVar15;
        uVar3 = seq_param->seq.gop_param.frame_rate.den;
        lVar17 = (uVar15 & 0xffffffff) * (u64)uVar3;
        uVar15 = ((u64)((((u64)(u32)((u32)uVar15 * ((int)uVar3 >> 0x1f) + (int)((u64)lVar17 >> 0x20)) << 32) | (u32)((int)lVar17))) / (u64)((s64)iVar4));
        sVar16 = fw_util_min_64b(uVar15,0x7fffffff);
        seq_param->temp.rc_cvbr_group.long_term_clip_max_pic_bit = (s32)sVar16;
    }
    seq_param->temp.rc_cvbr_group.grad_div_coef = 2;
    FVar5 = SWFINIT((int)(seq_param->seq.cvbr_param.long_term_max_bitrate * 0x13) / 0x14,0);
    FVar6 = SWFINIT(100,0);
    FVar5 = SWFMUL(FVar5,FVar6);
    FVar6 = SWFINIT(seq_param->seq.cvbr_param.max_bit_rate,0);
    FVar5 = SWFDIV(FVar5,FVar6);
    seq_param->temp.rc_cvbr_group.max_grad_percent = FVar5;
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if ((int)(rc_log_ctrl << 0x1b) < 0)
    {
        v1 = FCONVERTtoS(FVar5,seq_param->temp.sz_float[0]);
        iVar4 = CamOsSnprintf(rc_log_buf,0x100,"    %-24s:     max_grad_percent=%s \n", "ss_rc_cvbr_longterm_init",v1);
        if (0xff < iVar4)
        {
            rc_log_buf[0xfe] = '\n';
            rc_log_buf[0xff] = 0;
        }
        CamOsPrintString(rc_log_buf);
    }
    seq_param->seq.frame_lv_param.change_pos = 100;
    seq_param->seq.frame_lv_param.md_response_speed = 100;
    seq_param->seq.frame_lv_param.md_down_speed_ratio = 7;
    seq_param->seq.frame_lv_param.still_bitrate_compensate = 4;
    seq_param->seq.frame_lv_param.md_sensitivity = 3;
    iVar4 = ss_rc_cvbr_get_state_by_level(&seq_param->temp.rc_cvbr_group);
    seq_param->temp.rc_cvbr_group.short_term_update_flag = 0;
    seq_param->temp.rc_cvbr_group.long_term_state = iVar4;
    if (iVar4 < 2)
    {
        if (seq_param->temp.rc_cvbr_group.use_pre_rest_rate == 0)
        {
            v2 = seq_param->seq.cvbr_param.long_term_max_bitrate;
        }
        else
            v2 = seq_param->temp.rc_cvbr_group.long_term_clip_max_bitrate;
    }
    else
        v2 = seq_param->seq.cvbr_param.max_bit_rate;
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if ((int)(rc_log_ctrl << 0x1f) < 0)
    {
        iVar4 = CamOsSnprintf(rc_log_buf,0x100,"    %-24s:    long_term_state=%d   target_rate=%d  \n", "ss_rc_cvbr_longterm_init",iVar4,v2);
        if (0xff < iVar4)
        {
            rc_log_buf[0xfe] = '\n';
            rc_log_buf[0xff] = 0;
        }
        CamOsPrintString(rc_log_buf);
    }
    return v2;
}

static void ss_rc_cvbr_long_term_deinit(seq_param_t *seq_param)
{
    CamOsMemset(&seq_param->temp.rc_cvbr_group, 0, sizeof(seq_param->temp.rc_cvbr_group));
}

static void ss_rc_cvbr_short_term_update_buf(seq_param_t *seq_param)
{
    int iVar1;
    u32 uVar2;
    s32 sig;
    FLOAT_T FVar3;
    FLOAT_T FVar4;
    char *pcVar5;
    char *v3;
    u32 v1;
    int iVar6;
    int iVar7;
    s64 lVar8;
    s64 sVar9;
    s64 sVar10;
    char rc_log_buf[256];

    if (seq_param->temp.rc_cvbr_group.long_term_state < 2)
    {
        if (seq_param->temp.rc_cvbr_group.use_pre_rest_rate == 0)
        {
            v1 = seq_param->seq.cvbr_param.long_term_max_bitrate;
        }
        else
            v1 = seq_param->temp.rc_cvbr_group.long_term_clip_max_bitrate;
    }
    else
        v1 = seq_param->seq.cvbr_param.max_bit_rate;
    lVar8 = ((s64)(seq_param->temp.rc_cvbr_group.long_term_curr_level) / (s64)((u64)seq_param->seq.cvbr_param.long_term_stats_time * 0x3c));
    sVar9 = fw_util_min_64b(lVar8,0x7fffffff);
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if ((int)(rc_log_ctrl << 0x1b) < 0)
    {
        iVar1 = CamOsSnprintf(rc_log_buf, 0x100, "    %-24s:    target_rate=%d long_term_curr_level=%lld long_term_curr_rate=%d\n", "ss_rc_cvbr_short_term_update_buf", v1, seq_param->temp.rc_cvbr_group.long_term_curr_level, (s32)sVar9);
        if (0xff < iVar1)
        {
            rc_log_buf[0xfe] = '\n';
            rc_log_buf[0xff] = 0;
        }
        CamOsPrintString(rc_log_buf);
    }
    uVar2 = seq_param->seq.gop_param.frame_rate.den;
    lVar8 = (u64)uVar2 * (u64)v1;
    lVar8 = ((s64)((((u64)(u32)(v1 * ((int)uVar2 >> 0x1f) + (int)((u64)lVar8 >> 0x20)) << 32) | (u32)((int)lVar8))) / (s64)((s64)seq_param->seq.gop_param.frame_rate.num));
    sVar10 = fw_util_min_64b(lVar8,0x7fffffff);
    if (seq_param->temp.rc_buf_model.vbr_max_pic_bit != (int)sVar10)
    {
        uVar2 = seq_param->seq.gop_param.frame_rate.den;
        seq_param->seq.para_changed = 1;
        lVar8 = (u64)uVar2 * (u64)v1;
        lVar8 = ((s64)((((u64)(u32)(v1 * ((int)uVar2 >> 0x1f) + (int)((u64)lVar8 >> 0x20)) << 32) | (u32)((int)lVar8))) / (s64)((s64)seq_param->seq.gop_param.frame_rate.num));
        sVar10 = fw_util_min_64b(lVar8,0x7fffffff);
        iVar1 = seq_param->seq.gop_param.frame_rate.num;
        seq_param->temp.rc_buf_model.vbr_max_pic_bit = (int)sVar10;
        uVar2 = seq_param->seq.gop_param.frame_rate.den;
        lVar8 = (u64)uVar2 * (u64)v1;
        lVar8 = ((s64)((((u64)(u32)(v1 * ((int)uVar2 >> 0x1f) + (int)((u64)lVar8 >> 0x20)) << 32) | (u32)((int)lVar8))) / (s64)((s64)iVar1));
        sVar10 = fw_util_min_64b(lVar8,0x7fffffff);
        sig = (s32)sVar10;
        seq_param->temp.rc_buf_model.avg_pic_bit = sig;
        seq_param->temp.rc_buf_model.xmit_pic_bit = sig;
        FVar3 = SWFINIT(sig,0);
        FVar4 = SWFINIT(seq_param->temp.frame_seq_param.num_pixel_in_pic,0);
        FVar3 = SWFDIV(FVar3,FVar4);
        rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
        iVar1 = rc_log_ctrl << 0x1b;
        seq_param->temp.frame_seq_param.avg_bpp = FVar3;
        if (iVar1 < 0)
        {
            iVar1 = seq_param->temp.rc_buf_model.avg_pic_bit;
            pcVar5 = FCONVERTtoS(FVar3,seq_param->temp.sz_float[0]);
            iVar1 = CamOsSnprintf(rc_log_buf,0x100,"    %-24s:   avg_pic_bit=%d  avg_bpp=%s\n", "ss_rc_cvbr_short_term_update_buf",iVar1,pcVar5);
            if (0xff < iVar1)
            {
                rc_log_buf[0xff] = 0;
                rc_log_buf[0xfe] = '\n';
            }
            CamOsPrintString(rc_log_buf);
        }
        iVar6 = seq_param->temp.rc_buf_model.buf_level;
        iVar7 = seq_param->temp.rc_buf_model.init_level;
        init_rc_buf(seq_param,v1,seq_param->seq.frame_lv_param.initial_delay);
        rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
        iVar1 = rc_log_ctrl << 0x1b;
        iVar7 = (seq_param->temp.rc_buf_model.buf_level + iVar6) - iVar7;
        seq_param->temp.rc_buf_model.buf_level = iVar7;
        if (iVar1 < 0)
        {
            iVar1 = CamOsSnprintf(rc_log_buf,0x100,"    %-24s:   buffer_level=%d \n", "ss_rc_cvbr_short_term_update_buf",iVar7);
            if (0xff < iVar1)
            {
                rc_log_buf[0xfe] = '\n';
                rc_log_buf[0xff] = 0;
            }
            CamOsPrintString(rc_log_buf);
        }
        reset_r_model_bpp_dqp(seq_param);
    }
    FVar3 = SWFINIT(100,0);
    iVar1 = seq_param->temp.rc_cvbr_group.long_term_state;
    seq_param->temp.rc_buf_model.max_motion_percent = FVar3;
    if ((iVar1 == 0) || (iVar1 == 3))
    {
        FVar3 = SWFINIT((s32)sVar9,0);
        FVar4 = SWFINIT(100,0);
        FVar3 = SWFMUL(FVar3,FVar4);
        FVar4 = SWFINIT(v1,0);
        FVar3 = SWFDIV(FVar3,FVar4);
        FVar4 = SWFINIT(1,0);
        FVar3 = FMAX(FVar3,FVar4);
        iVar1 = seq_param->temp.rc_cvbr_group.long_term_state;
        seq_param->temp.rc_buf_model.min_still_percent = FVar3;
        if (iVar1 == 0)
        {
            FVar3 = SWFADD(FVar3,seq_param->temp.rc_buf_model.max_motion_percent);
            FVar4 = SWFINIT(2,0);
            FVar3 = SWFDIV(FVar3,FVar4);
            seq_param->temp.rc_buf_model.max_motion_percent = FVar3;
        }
    }
    else
    {
        FVar3 = SWFINIT(seq_param->seq.cvbr_param.long_term_min_bitrate,0);
        FVar4 = SWFINIT(100,0);
        FVar3 = SWFMUL(FVar3,FVar4);
        FVar4 = SWFINIT(v1,0);
        FVar3 = SWFDIV(FVar3,FVar4);
        seq_param->temp.rc_buf_model.min_still_percent = FVar3;
    }
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if ((int)(rc_log_ctrl << 0x1b) < 0)
    {
        iVar1 = seq_param->temp.rc_cvbr_group.long_term_state;
        pcVar5 = FCONVERTtoS(seq_param->temp.rc_buf_model.min_still_percent, seq_param->temp.sz_float[0]);
        v3 = FCONVERTtoS(seq_param->temp.rc_buf_model.max_motion_percent,seq_param->temp.sz_float[1] );
        iVar1 = CamOsSnprintf(rc_log_buf,0x100, "    %-24s:   long_term_state=%d min_still_percent=%s  max_motion_percent=%s\n" ,"ss_rc_cvbr_short_term_update_buf",iVar1,pcVar5,v3);
        if (0xff < iVar1)
        {
            rc_log_buf[0xfe] = '\n';
            rc_log_buf[0xff] = 0;
        }
        CamOsPrintString(rc_log_buf);
    }
}

static void ss_rc_cvbr_long_term_update(seq_param_t *seq_param)
{
    int              long_term_state;
    s64              long_term_level;
    rc_cvbr_group_t *rc_cvbr_group = &seq_param->temp.rc_cvbr_group;

    RC_LOG_FUNC(seq_param, RC_LOG_PIC, "  long_term_curr_level(%lld) + short_term_bits_error_accum(%d)= %lld\n", rc_cvbr_group->long_term_curr_level,
                rc_cvbr_group->short_term_bits_error_accum, rc_cvbr_group->long_term_curr_level + rc_cvbr_group->short_term_bits_error_accum);
    long_term_level = rc_cvbr_group->long_term_curr_level + rc_cvbr_group->short_term_bits_error_accum;
    if (long_term_level < 0)
    {
        rc_cvbr_group->long_term_curr_level = 0;
    }
    else if (long_term_level > rc_cvbr_group->long_term_buf_size)
    {
        rc_cvbr_group->long_term_curr_level = rc_cvbr_group->long_term_buf_size;
    }
    else
    {
        rc_cvbr_group->long_term_curr_level = long_term_level;
    }
    RC_LOG_FUNC(seq_param, RC_LOG_PIC, "  long_term_curr_level=%lld long_term_reset_flag=%d rc_cvbr_group->long_term_reset_level=%lld => ",
           rc_cvbr_group->long_term_curr_level, rc_cvbr_group->long_term_reset_flag, rc_cvbr_group->long_term_reset_level);
    if (rc_cvbr_group->long_term_curr_level > rc_cvbr_group->long_term_max_level && rc_cvbr_group->long_term_reset_flag)
    {
        rc_cvbr_group->long_term_curr_level = rc_cvbr_group->long_term_curr_level + rc_cvbr_group->long_term_min_level - rc_cvbr_group->long_term_reset_level;
        rc_cvbr_group->long_term_reset_flag = 0;
    }
    RC_LOG_FUNC(seq_param, RC_LOG_PIC, "   new long_term_curr_level=%lld\n", rc_cvbr_group->long_term_curr_level);
    long_term_state = ss_rc_cvbr_get_state_by_level(rc_cvbr_group);
    RC_LOG_FUNC(seq_param, RC_LOG_PIC, "   old_long_term_state=%d new_long_term_state==%d\n", rc_cvbr_group->long_term_state, long_term_state);
    if (rc_cvbr_group->long_term_state != long_term_state)
    {
        rc_cvbr_group->long_term_state        = long_term_state;
        rc_cvbr_group->short_term_update_flag = 1;
    }
}

static void ss_rc_cvbr_pic_end(seq_param_t *seq_param, pic_param_t *pic_param)
{
    rc_cvbr_group_t *rc_cvbr_group = &seq_param->temp.rc_cvbr_group;

    rc_cvbr_group->short_term_bits_error_accum = rc_cvbr_group->short_term_bits_error_accum - pic_param->end_in.real_pic_bit + (rc_cvbr_group->use_pre_rest_rate ? rc_cvbr_group->long_term_clip_max_pic_bit : rc_cvbr_group->long_term_max_pic_bit);
    RC_LOG_FUNC(seq_param, RC_LOG_PIC, "  short_term_bits_error_accum=%d use_pre_rest_rate==%d\n", rc_cvbr_group->short_term_bits_error_accum, rc_cvbr_group->use_pre_rest_rate);
    RC_LOG_FUNC(seq_param, RC_LOG_PIC, "  short_term_frame_num=%d long_term_frame_num==%d\n", rc_cvbr_group->short_term_frame_num, rc_cvbr_group->long_term_frame_num);
    if (rc_cvbr_group->short_term_frame_num == rc_cvbr_group->short_term_period - 1)
    {
        ss_rc_cvbr_long_term_update(seq_param);
        rc_cvbr_group->short_term_bits_error_accum = 0;
        rc_cvbr_group->short_term_frame_num        = 0;
    }
    else
        rc_cvbr_group->short_term_frame_num++;
    if (rc_cvbr_group->long_term_frame_num == rc_cvbr_group->long_term_period - 1)
    {
        rc_cvbr_group->use_pre_rest_rate = 0;
        if (rc_cvbr_group->long_term_curr_level > rc_cvbr_group->long_term_reset_level)
        {
            rc_cvbr_group->long_term_curr_level = rc_cvbr_group->long_term_reset_level;
            rc_cvbr_group->long_term_reset_flag = 1;
        }
        else
            rc_cvbr_group->long_term_reset_flag = 0;
        rc_cvbr_group->long_term_frame_num = 0;
    }
    else
        rc_cvbr_group->long_term_frame_num++;
}

int ss_rc_init(seq_param_t *seq_param, int codec_type)
{
    char *p0;

    if (seq_param == NULL)
    {
        CamOsPrintf(">>>> seq_param cannot be NULL\n");
        p0 = "     %s exit abnormally\n";
    }
    else
    {
        seq_param->temp.rc_state = 0;
        if ((u32)codec_type < 4)
        {
            seq_param->seq.para_changed = 0;
            if (codec_type == 3)
                codec_type = 1;
            seq_param->seq.enc_param.codec_type = codec_type;
            rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
            seq_param->temp.rc_state = 1;
            seq_param->temp.seq_pos_param.scene_status = -1;
            return 0;
        }
        CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n","codec_type",codec_type,0,3);
        p0 = ">>>> %s exit abnormally\n";
    }
    CamOsPrintf(p0,"ss_rc_init");
    return -1;
}

static void rc_updte_max_I_pic_bit(seq_param_t *seq_param, int clip_I_size_prop)
{
    s64 max_I_pic_bit;

    int max_ip_prop      = 29 * clip_I_size_prop / (100 - clip_I_size_prop);
    int max_i_size_ratio = 100 * max_ip_prop / (max_ip_prop + seq_param->seq.gop_param.intra_period - 1);
    max_I_pic_bit = (s64)seq_param->seq.gop_param.intra_period * seq_param->temp.rc_buf_model.xmit_pic_bit * max_i_size_ratio / 100;
    seq_param->temp.rc_buf_model.max_I_pic_bit    = fw_util_min_64b(max_I_pic_bit, RC_S32_MAX);
    seq_param->temp.rc_buf_model.max_I_size_ratio = max_i_size_ratio;
    RC_LOG_FUNC(seq_param, RC_LOG_INIT, "max_i_size_ratio=%d, max_I_pic_bit=%d\n", max_i_size_ratio, seq_param->temp.rc_buf_model.max_I_pic_bit);
}

static void reset_bits_deviate_model(seq_param_t *seq_param)
{
    bits_deviate_model_t *m = &seq_param->temp.bits_deviate_model;

    m->bits_deviate_cnt   = 0;
    m->alloc_bits         = 0;
    m->enc_bits           = 0;
    m->model_unstable_cnt = 0;
}

static void reset_bits_bumpy_model(seq_param_t *seq_param)
{
    bits_bumpy_model_t *bumpy_model = &seq_param->temp.bits_bumpy_model;

    bumpy_model->pre_enc_bits      = 0;
    bumpy_model->bumpy_detect_flag = 0;
    bumpy_model->bumpy_cnt         = 0;
    bumpy_model->is_bumpy          = 0;
    RC_LOG_FUNC(seq_param, RC_LOG_INIT, "\n");
}

static void clear_bits_bumpy_model_status(seq_param_t *seq_param)
{
    bits_bumpy_model_t *bumpy_model = &seq_param->temp.bits_bumpy_model;

    bumpy_model->bumpy_detect_flag = 0;
    bumpy_model->bumpy_cnt         = 0;
    bumpy_model->is_bumpy          = 0;
}

static int bits_bumpy_factor(int bits_min)
{
    if (bits_min < 1024)
    {
        return 10;
    }
    else if (bits_min < 10240)
    {
        return 5;
    }
    else
    {
        return 3;
    }
}

int get_and_update_bits_bumpy_model_status(seq_param_t *seq_param, int md_percentage, int scene_change_flag, int pic_qp)
{
    bits_bumpy_model_t *bumpy_model = &seq_param->temp.bits_bumpy_model;
    rc_buf_model_t *    rc_buf      = &seq_param->temp.rc_buf_model;
    int                 is_bumpy    = 0;

    if (seq_param->seq.frame_lv_advance_param.advance_options & RC_ADV_OPTION_BITS_BUMPY_DETECT)
    {
        if ((md_percentage > 0 && md_percentage < 100) || scene_change_flag)
        {
            clear_bits_bumpy_model_status(seq_param);
        }
        else
        {
            is_bumpy = bumpy_model->is_bumpy;
        }
        bumpy_model->bumpy_detect_flag = fw_util_abs(rc_buf->pre_qp - pic_qp) <= 1;
    }

    return is_bumpy;
}

void update_bits_bumpy_model(seq_param_t *seq_param, int enc_pic_bits)
{
    bits_bumpy_model_t *bumpy_model = &seq_param->temp.bits_bumpy_model;
    int                 bits_min;
    int                 bits_diff;

    if (!(seq_param->seq.frame_lv_advance_param.advance_options & RC_ADV_OPTION_BITS_BUMPY_DETECT))
    {
        return;
    }
    if (bumpy_model->bumpy_detect_flag && !bumpy_model->is_bumpy)
    {
        bits_min  = fw_util_min(bumpy_model->pre_enc_bits, enc_pic_bits);
        bits_diff = fw_util_abs(bumpy_model->pre_enc_bits - enc_pic_bits);
        if (bits_diff >= bits_min * bits_bumpy_factor(bits_min))
        {
            bumpy_model->bumpy_cnt++;
            if (bumpy_model->bumpy_cnt > 4)
            {
                bumpy_model->is_bumpy = 1;
            }
        }
    }
    RC_LOG_FUNC(seq_param, RC_LOG_INIT, "detect_flag=%d, bits=(%d,%d) cnt=%d\n", bumpy_model->bumpy_detect_flag, bumpy_model->pre_enc_bits,
                enc_pic_bits, bumpy_model->bumpy_cnt);
    bumpy_model->pre_enc_bits = enc_pic_bits;
}

static void rc_seq_init_setting(seq_param_t *seq_param, int is_seq_init)
{
    int iVar1;
    u32 uVar2;
    FLOAT_T FVar3;
    FLOAT_T FVar4;
    char *pcVar5;
    FLOAT_T FVar6;
    s32 sVar7;
    s32 exp;
    u32 uVar8;
    seq_param_t *psVar9;
    u32 uVar10;
    int v1;
    u32 uVar11;
    s64 lVar12;
    s64 sVar13;
    u64 uVar14;
    char rc_log_buf[256];

    if (seq_param->seq.frame_lv_param.initial_delay == 0)
    {
        uVar10 = 1000;
        lVar12 = ((s64)((s64)seq_param->seq.gop_param.frame_rate.den * 1000) / (s64)((s64)seq_param->seq.gop_param.frame_rate.num));
        sVar13 = fw_util_min_64b(lVar12 * seq_param->seq.gop_param.intra_period,0x7fffffff);
        if ((int)sVar13 < 0x61a9)
        {
            lVar12 = ((s64)((s64)seq_param->seq.gop_param.frame_rate.den * 1000) / (s64)((s64)seq_param->seq.gop_param.frame_rate.num));
            sVar13 = fw_util_min_64b(lVar12 * seq_param->seq.gop_param.intra_period,0x7fffffff);
            if (1000 < (int)sVar13)
            {
                lVar12 = ((s64)((s64)seq_param->seq.gop_param.frame_rate.den * 1000) / (s64)((s64)seq_param->seq.gop_param.frame_rate.num));
                sVar13 = fw_util_min_64b(lVar12 * seq_param->seq.gop_param.intra_period,0x7fffffff);
                uVar10 = (u32)sVar13;
            }
        }
        else
            uVar10 = 25000;
        seq_param->seq.frame_lv_param.initial_delay = uVar10;
    }
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    uVar10 = seq_param->seq.frame_lv_param.initial_delay;
    if ((int)(rc_log_ctrl << 0x1f) < 0)
    {
        iVar1 = CamOsSnprintf(rc_log_buf,0x100, "    %-24s: initQp=%d, target_rate=%d, frame_rate=%d/%d, pic_width=%d, pic_height=%d, gop_size=%d, intra_period=%d\n" ,"rc_seq_init_setting",seq_param->seq.frame_lv_param.rc_init_qp, seq_param->seq.frame_lv_param.target_rate, seq_param->seq.gop_param.frame_rate.num, seq_param->seq.gop_param.frame_rate.den, seq_param->seq.enc_param.pic_width,seq_param->seq.enc_param.pic_height ,seq_param->seq.gop_param.gop_size, seq_param->seq.gop_param.intra_period);
        if (0xff < iVar1)
        {
            rc_log_buf[0xfe] = '\n';
            rc_log_buf[0xff] = 0;
        }
        CamOsPrintString(rc_log_buf);
    }
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if ((int)(rc_log_ctrl << 0x1f) < 0)
    {
        iVar1 = CamOsSnprintf(rc_log_buf,0x100, "            min_qp=%d, max_qp=%d, min_i_qp=%d, max_i_qp=%d, max_i_size_bit=%u max_p_size_bit=%u,max_frame_size_bit=%u, i_bit_referPrePeriod=%d, options=0x%x, qualStyle=%d, ip_qp_delta=%d, max_ip_prop=%d, min_ip_model_bpp_ratio=%d\n" ,seq_param->seq.frame_lv_advance_param.min_qp, seq_param->seq.frame_lv_advance_param.max_qp, seq_param->seq.frame_lv_advance_param.min_i_qp, seq_param->seq.frame_lv_advance_param.max_i_qp, seq_param->seq.frame_lv_advance_param.max_i_size_bit, seq_param->seq.frame_lv_advance_param.max_p_size_bit, seq_param->seq.frame_lv_advance_param.max_frame_size_bit, seq_param->seq.frame_lv_advance_param.i_bit_refer_pre_period, seq_param->seq.frame_lv_advance_param.advance_options, seq_param->seq.frame_lv_advance_param.quality_style, seq_param->seq.frame_lv_advance_param.ip_qp_delta, seq_param->seq.frame_lv_advance_param.max_ip_prop, seq_param->seq.frame_lv_advance_param.min_ip_model_bpp_ratio);
        if (0xff < iVar1)
        {
            rc_log_buf[0xfe] = '\n';
            rc_log_buf[0xff] = 0;
        }
        CamOsPrintString(rc_log_buf);
    }
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if ((int)(rc_log_ctrl << 0x1f) < 0)
    {
        iVar1 = CamOsSnprintf(rc_log_buf,0x100, "            change_pos=%d, max_inc_qp=%d, max_dec_qp=%d, bit_tolerance=%d, min_still_percent=%d, rc_mode=%d, avbr_bitrate_mode=%d, lambda_alg=%d, motion_ada_delta_qp=%d\n" ,seq_param->seq.frame_lv_param.change_pos, seq_param->seq.frame_lv_param.max_inc_qp, seq_param->seq.frame_lv_param.max_dec_qp, seq_param->seq.frame_lv_param.bit_tolerance, seq_param->seq.frame_lv_param.min_still_percent, seq_param->seq.frame_lv_param.rc_mode, seq_param->seq.frame_lv_param.avbr_bitrate_mode, seq_param->seq.enc_advance_param.lambda_cal_alg, seq_param->seq.frame_lv_param.motion_ada_delta_qp);
        if (0xff < iVar1)
        {
            rc_log_buf[0xfe] = '\n';
            rc_log_buf[0xff] = 0;
        }
        CamOsPrintString(rc_log_buf);
    }
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if ((int)(rc_log_ctrl << 0x1f) < 0)
    {
        iVar1 = CamOsSnprintf(rc_log_buf,0x100, "            md_sensitivity=%d, md_response_speed=%d, md_down_speed_ratio=%d, still_bitrate_compensate=%d\n" ,seq_param->seq.frame_lv_param.md_sensitivity, seq_param->seq.frame_lv_param.md_response_speed, seq_param->seq.frame_lv_param.md_down_speed_ratio, seq_param->seq.frame_lv_param.still_bitrate_compensate);
        if (0xff < iVar1)
        {
            rc_log_buf[0xfe] = '\n';
            rc_log_buf[0xff] = 0;
        }
        CamOsPrintString(rc_log_buf);
    }
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if ((int)(rc_log_ctrl << 0x1f) < 0)
    {
        iVar1 = CamOsSnprintf(rc_log_buf,0x100, "            deflicker_min_intra_bit_ratio=%d, deflicker_max_ip_dec_qp=%d, deflicker_max_ip_inc_qp=%d, deflicker_mode=%d\n" ,seq_param->seq.frame_lv_advance_param.deflicker_min_intra_bit_ratio, seq_param->seq.frame_lv_advance_param.deflicker_max_ip_dec_qp, seq_param->seq.frame_lv_advance_param.deflicker_max_ip_inc_qp, seq_param->seq.frame_lv_advance_param.deflicker_mode);
        if (0xff < iVar1)
        {
            rc_log_buf[0xfe] = '\n';
            rc_log_buf[0xff] = 0;
        }
        CamOsPrintString(rc_log_buf);
    }
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if ((int)(rc_log_ctrl << 0x1f) < 0)
    {
        iVar1 = CamOsSnprintf(rc_log_buf,0x100, "            cvbr_extra_bit_percent=%d, cvbr_long_term_stats_time=%d, cvbr_long_term_max_bitrate=%d, cvbr_long_term_min_bitrate=%d cvbr_max_bit_rate=%d cvbr_short_term_stats_time=%d cvbr_md_bound_en=%d cvbr_md_upper_bound=%d cvbr_md_lower_bound=%d\n" ,seq_param->seq.cvbr_param.extra_bit_percent, seq_param->seq.cvbr_param.long_term_stats_time, seq_param->seq.cvbr_param.long_term_max_bitrate, seq_param->seq.cvbr_param.long_term_min_bitrate, seq_param->seq.cvbr_param.max_bit_rate, seq_param->seq.cvbr_param.short_term_stats_time, (u32)seq_param->seq.frame_lv_param.md_bound_en, (u32)seq_param->seq.frame_lv_param.md_upper_bound, (u32)seq_param->seq.frame_lv_param.md_lower_bound);
        if (0xff < iVar1)
        {
            rc_log_buf[0xfe] = '\n';
            rc_log_buf[0xff] = 0;
        }
        CamOsPrintString(rc_log_buf);
    }
    if (seq_param->seq.frame_lv_param.rc_mode == 3)
    {
        uVar11 = ss_rc_cvbr_longterm_init(seq_param);
        rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
        if ((int)(rc_log_ctrl << 0x1f) < 0)
        {
            iVar1 = CamOsSnprintf(rc_log_buf,0x100,"    %-24s: target_rate=%d\n","rc_seq_init_setting", uVar11);
            if (0xff < iVar1)
            {
                rc_log_buf[0xfe] = '\n';
                rc_log_buf[0xff] = 0;
            }
            CamOsPrintString(rc_log_buf);
        }
    }
    else
        uVar11 = seq_param->seq.frame_lv_param.target_rate;
    iVar1 = seq_param->seq.frame_lv_param.rc_mode;
    uVar14 = (u64)uVar11;
    if ((iVar1 - 1U < 2) || (iVar1 == 3))
    {
        uVar2 = seq_param->seq.gop_param.frame_rate.den;
        lVar12 = (u64)uVar2 * (u64)uVar11;
        uVar14 = ((u64)((((u64)(u32)(uVar11 * ((int)uVar2 >> 0x1f) + (int)((u64)lVar12 >> 0x20)) << 32) | (u32)((int)lVar12))) / (u64)((s64)seq_param->seq.gop_param.frame_rate.num));
        sVar13 = fw_util_min_64b(uVar14,0x7fffffff);
        seq_param->temp.rc_buf_model.vbr_max_pic_bit = (int)sVar13;
        uVar14 = ((u64)((u64)uVar11 * (u64)seq_param->seq.frame_lv_param.change_pos) / (u64)(100));
        FVar3 = SWFINIT(seq_param->seq.frame_lv_param.min_still_percent,0);
        iVar1 = seq_param->seq.frame_lv_param.rc_mode;
        seq_param->temp.rc_buf_model.min_still_percent = FVar3;
        if (iVar1 - 1U < 2)
        {
            FVar3 = SWFINIT(seq_param->seq.frame_lv_param.min_still_percent,0);
            seq_param->temp.rc_buf_model.min_still_percent = FVar3;
        }
        else if (iVar1 == 3)
        {
            FVar3 = SWFINIT(seq_param->seq.cvbr_param.long_term_min_bitrate,0);
            FVar4 = SWFINIT(100,0);
            FVar3 = SWFMUL(FVar3,FVar4);
            FVar4 = SWFINIT(uVar11,0);
            FVar3 = SWFDIV(FVar3,FVar4);
            rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
            iVar1 = rc_log_ctrl << 0x1f;
            seq_param->temp.rc_buf_model.min_still_percent = FVar3;
            if (iVar1 < 0)
            {
                pcVar5 = FCONVERTtoS(FVar3,seq_param->temp.sz_float[0]);
                iVar1 = CamOsSnprintf(rc_log_buf,0x100, "    %-24s: min_still_percent=%s, long_term_min_bitrate=%d, target_rate=%d\n" ,"rc_seq_init_setting",pcVar5, seq_param->seq.cvbr_param.long_term_min_bitrate,uVar11);
                if (0xff < iVar1)
                {
                    rc_log_buf[0xfe] = '\n';
                    rc_log_buf[0xff] = 0;
                }
                CamOsPrintString(rc_log_buf);
            }
        }
    }
    seq_param->seq.para_changed = 1;
    uVar11 = seq_param->seq.enc_param.pic_width;
    uVar8 = seq_param->seq.enc_param.pic_height;
    seq_param->temp.frame_seq_param.max_md_percentage_in_seq = 0;
    seq_param->temp.frame_seq_param.num_pixel_in_pic = uVar11 * uVar8;
    FVar3 = SWFINIT(0,0);
    seq_param->temp.frame_seq_param.pre_period_md_info = -1;
    seq_param->temp.frame_seq_param.seq_md_percentage = FVar3;
    FVar3 = SWFINIT(0,0);
    iVar1 = seq_param->seq.gop_param.frame_rate.num;
    seq_param->temp.frame_seq_param.lambda_factor_offset = 0;
    seq_param->temp.frame_seq_param.seq_period_md_info = FVar3;
    lVar12 = ((s64)(uVar14 * (s64)seq_param->seq.gop_param.frame_rate.den) / (s64)((s64)iVar1));
    sVar13 = fw_util_min_64b(lVar12,0x7fffffff);
    seq_param->temp.rc_buf_model.avg_pic_bit = (int)sVar13;
    seq_param->temp.rc_buf_model.xmit_pic_bit = (int)sVar13;
    rc_updte_max_I_pic_bit(seq_param,0x5a);
    FVar3 = SWFINIT(seq_param->temp.rc_buf_model.avg_pic_bit,0);
    FVar4 = SWFINIT(seq_param->temp.frame_seq_param.num_pixel_in_pic,0);
    FVar3 = SWFDIV(FVar3,FVar4);
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    iVar1 = rc_log_ctrl << 0x1f;
    seq_param->temp.frame_seq_param.avg_bpp = FVar3;
    if (iVar1 < 0)
    {
        iVar1 = seq_param->temp.frame_seq_param.num_pixel_in_pic;
        v1 = seq_param->temp.rc_buf_model.avg_pic_bit;
        pcVar5 = FCONVERTtoS(FVar3,seq_param->temp.sz_float[0]);
        iVar1 = CamOsSnprintf(rc_log_buf,0x100, "    %-24s: avg_pic_bit=%d, num_pixel_in_pic=%d, avg_bpp=%s\n", "rc_seq_init_setting",v1,iVar1,pcVar5);
        if (0xff < iVar1)
        {
            rc_log_buf[0xff] = 0;
            rc_log_buf[0xfe] = '\n';
        }
        CamOsPrintString(rc_log_buf);
    }
    if (is_seq_init != 0)
        seq_param->temp.rc_buf_model.pre_qp = 0;
    seq_param->temp.rc_buf_model.bit_clip.scope_i_bits = 0;
    seq_param->temp.rc_buf_model.bit_clip.scope_p_bits = 0;
    FVar3 = SWFINIT(0,0);
    iVar1 = seq_param->seq.frame_lv_param.rc_mode;
    seq_param->temp.rc_buf_model.bit_clip.scope_avg_p_bpp = FVar3;
    if ((iVar1 - 1U < 2) || (iVar1 == 3))
    {
        uVar2 = seq_param->seq.frame_lv_param.change_pos;
        if (uVar2 < 0x51)
        {
            if (uVar2 == 0x50)
            {
                FVar3 = SWFINIT(1,0);
            }
            else
            {
                FVar3 = SWFINIT(1,0);
                FVar4 = SWFINIT(0x50 - seq_param->seq.frame_lv_param.change_pos,0);
                FVar6 = SWFINIT(0x50,0);
                FVar4 = SWFDIV(FVar4,FVar6);
                FVar6 = SWFINIT(0x4000,-0xf);
                FVar4 = SWFMUL(FVar4,FVar6);
                FVar3 = SWFADD(FVar3,FVar4);
            }
        }
        else
        {
            FVar3 = SWFINIT(1,0);
            FVar4 = SWFINIT(seq_param->seq.frame_lv_param.change_pos - 0x50,0);
            FVar6 = SWFINIT(0x14,0);
            FVar4 = SWFDIV(FVar4,FVar6);
            FVar6 = SWFINIT(0x6666,-0x11);
            FVar4 = SWFMUL(FVar4,FVar6);
            FVar3 = SWFSUB(FVar3,FVar4);
        }
        seq_param->temp.rc_buf_model.vbr_overflow_weight = FVar3;
    }
    FVar3 = SWFINIT(10000,0);
    FVar4 = SWFINIT(seq_param->seq.frame_lv_param.change_pos,0);
    FVar3 = SWFDIV(FVar3,FVar4);
    uVar11 = seq_param->seq.frame_lv_param.md_sensitivity;
    seq_param->temp.rc_buf_model.max_motion_percent = FVar3;
    switch (uVar11)
    {
        case 1:
            uVar11 = 10;
            goto LAB_600293a0;
        case 2:
            uVar11 = 8;
        LAB_600293a0:
            seq_param->temp.rc_avbr_group.avbr_md_upper_bound = uVar11;
            uVar11 = 2;
        LAB_600293a6:
            seq_param->temp.rc_avbr_group.avbr_md_lower_bound = uVar11;
            goto LAB_600293aa;
        case 3:
            uVar11 = 6;
            goto LAB_60029406;
        case 4:
            uVar11 = 4;
        LAB_60029406:
            seq_param->temp.rc_avbr_group.avbr_md_upper_bound = uVar11;
            uVar11 = 1;
            goto LAB_600293a6;
        default:
            uVar11 = 3;
            break;
        case 6:
            uVar11 = 2;
            break;
        case 7:
            uVar11 = 1;
    }
    seq_param->temp.rc_avbr_group.avbr_md_upper_bound = uVar11;
    seq_param->temp.rc_avbr_group.avbr_md_lower_bound = 0;
LAB_600293aa:
    if ((seq_param->seq.frame_lv_param.rc_mode == 3) && (seq_param->seq.frame_lv_param.md_bound_en == 1))
    {
        seq_param->temp.rc_avbr_group.avbr_md_upper_bound = (u32)seq_param->seq.frame_lv_param.md_upper_bound;
        seq_param->temp.rc_avbr_group.avbr_md_lower_bound = (u32)seq_param->seq.frame_lv_param.md_lower_bound;
    }
    FVar3 = SWFINIT(seq_param->seq.frame_lv_param.md_response_speed,0);
    FVar4 = SWFINIT(100,0);
    FVar3 = SWFDIV(FVar3,FVar4);
    seq_param->temp.rc_avbr_group.md_alpha_coef = FVar3;
    switch (seq_param->seq.frame_lv_param.md_down_speed_ratio)
    {
        case 1:
            exp = -0xf;
            goto LAB_6002942a;
        case 2:
            exp = -0xf;
            sVar7 = 0x5333;
            break;
        case 3:
            exp = -0xf;
            sVar7 = 0x4000;
            break;
        case 4:
            exp = -0x10;
            sVar7 = 0x5999;
            break;
        case 5:
            exp = -0x11;
            goto LAB_6002942a;
        case 6:
            exp = -0x12;
        LAB_6002942a:
            sVar7 = 0x6666;
            break;
        case 7:
            exp = -0x12;
            sVar7 = 0x51eb;
            break;
        default:
            exp = 0;
            sVar7 = 1;
    }
    FVar3 = SWFINIT(sVar7,exp);
    seq_param->temp.rc_avbr_group.md_down_ratio = FVar3;
    switch (seq_param->seq.frame_lv_param.still_bitrate_compensate)
    {
        case 1:
            FVar3 = SWFINIT(0x12,0);
            seq_param->temp.rc_avbr_group.still_grad_upper_bound = FVar3;
            sVar7 = 0xb;
            break;
        case 2:
            FVar3 = SWFINIT(0x10,0);
            seq_param->temp.rc_avbr_group.still_grad_upper_bound = FVar3;
            sVar7 = 9;
            break;
        case 3:
            FVar3 = SWFINIT(0xe,0);
            seq_param->temp.rc_avbr_group.still_grad_upper_bound = FVar3;
            sVar7 = 7;
            break;
        case 4:
            FVar3 = SWFINIT(0xc,0);
            seq_param->temp.rc_avbr_group.still_grad_upper_bound = FVar3;
            sVar7 = 5;
            break;
        default:
            FVar3 = SWFINIT(0,0);
            sVar7 = 0;
            seq_param->temp.rc_avbr_group.still_grad_upper_bound = FVar3;
    }
    FVar3 = SWFINIT(sVar7,0);
    seq_param->temp.rc_avbr_group.still_grad_lower_bound = FVar3;
    FVar3 = SWFINIT(0,0);
    seq_param->temp.rc_buf_model.md_level = FVar3;
    init_rc_buf(seq_param,(int)uVar14,uVar10);
    reset_bits_deviate_model(seq_param);
    reset_bits_bumpy_model(seq_param);
    psVar9 = seq_param;
    for (uVar2 = 0; uVar2 < seq_param->seq.gop_param.gop_size; uVar2 = uVar2 + 1)
    {
        rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
        if ((int)(rc_log_ctrl << 0x1f) < 0)
        {
            iVar1 = CamOsSnprintf(rc_log_buf,0x100, "    %-24s:  GOP pic_typeP:%d, poc:%d qp:%d tem_id:%d ref(%d,%d)\n\n", "rc_seq_init_setting",psVar9->seq.gop_param.gop_entry[0].pic_type, psVar9->seq.gop_param.gop_entry[0].curr_poc, psVar9->seq.gop_param.gop_entry[0].qp, psVar9->seq.gop_param.gop_entry[0].temporal_id, psVar9->seq.gop_param.gop_entry[0].ref_poc[0], psVar9->seq.gop_param.gop_entry[0].ref_poc[1]);
            if (0xff < iVar1)
            {
                rc_log_buf[0xfe] = '\n';
                rc_log_buf[0xff] = 0;
            }
            CamOsPrintString(rc_log_buf);
        }
        psVar9 = (seq_param_t *)&psVar9->seq.enc_advance_param;
    }
    if (is_seq_init == 0)
    {
        reset_r_model_seq_param(seq_param);
    }
    else
    {
        init_rc_models(seq_param);
        seq_param->temp.rc_buf_model.pre_intra_bits = 0;
        seq_param->temp.rc_buf_model.pre_intra_Gmb = 0x1000;
        sVar7 = seq_param->seq.frame_lv_param.rc_mode;
        seq_param->temp.seq_pos_param.frame_num = 0;
        seq_param->temp.seq_pos_param.alpha_blend_indicate_pos = 0;
        seq_param->temp.frame_seq_param.cur_frame_rc_mode = sVar7;
        seq_param->temp.seq_pos_param.curr_intraperiod_pos = -1;
        seq_param->temp.seq_pos_param.scene_frame_idx = 0;
        seq_param->temp.seq_pos_param.scene_status = -1;
    }
}

#define RC_ALIGN32(x)       (((x) + 31) & ~31)
#define RC_DIV_CEIL(x, y)   ((x) % (y) == 0 ? (x) / (y) : (x) / (y) + 1)

int ss_rc_seq_init(seq_param_t *seq_param)
{
    int ret;

    CHECK_SEQ_PARAM_NULL();
    CHECK_RC_STATE(RC_STATE_RC_INITED);
    ret = rc_check_seq_param(seq_param);
    if (ret)
    {
        CamOsPrintf(">>>> %s exit abnormally\n", __func__);
        return -1;
    }
    rc_seq_init_setting(seq_param, 1);
    seq_param->temp.rc_state |= RC_STATE_SEQ_INITED;

    return 0;
}

int ss_rc_seq_change(seq_param_t *seq_param)
{
    char *pcVar1;
    int iVar2;

    if (seq_param == NULL)
    {
        pcVar1 = ">>>> seq_param cannot be NULL\n";
    }
    else
    {
        if (seq_param->temp.rc_state << 0x1f < 0)
        {
            iVar2 = rc_check_seq_param(seq_param);
            if (iVar2 == 0)
            {
                iVar2 = seq_param->seq.frame_lv_param.rc_mode;
                if (iVar2 == seq_param->temp.frame_seq_param.cur_frame_rc_mode)
                {
                    iVar2 = ss_rc_cvbr_new_param_equal_cur_param(&seq_param->seq.cvbr_param, &seq_param->temp.frame_seq_param.cur_cvbr_param);
                    if (iVar2 == 0)
                        ss_rc_cvbr_long_term_deinit(seq_param);
                    iVar2 = 0;
                }
                else
                {
                    if (iVar2 == 3)
                        ss_rc_cvbr_long_term_deinit(seq_param);
                    iVar2 = 1;
                }
                rc_seq_init_setting(seq_param,iVar2);
                seq_param->temp.rc_state = seq_param->temp.rc_state | 2;
                return 0;
            }
            pcVar1 = ">>>> %s exit abnormally\n";
            goto LAB_600297a8;
        }
        pcVar1 = ">>>> some init funcs not successfully run yet!\n";
    }
    CamOsPrintf(pcVar1);
    pcVar1 = "     %s exit abnormally\n";
LAB_600297a8:
    CamOsPrintf(pcVar1,"ss_rc_seq_change");
    return -1;
}

static void init_rc_clip(seq_param_t *seq_param)
{
    FLOAT_T FVar1;
    FLOAT_T FVar2;
    FLOAT_T FVar3;
    s32 sVar4;
    FLOAT_T FVar5;
    FLOAT_T y;
    char *pcVar6;
    char *pcVar7;
    char *v4;
    int iVar8;
    u32 uVar9;
    u32 uVar10;
    int *piVar11;
    FLOAT_T total_bit;
    FLOAT_T intra_period;
    FLOAT_T intra_bit_ratio;
    FLOAT_T total_inter_xmit_bit;
    FLOAT_T inter_bpp;
    char rc_log_buf[256];

    if (seq_param->seq.gop_param.intra_period < 2)
        return;
    CamOsMemset(&seq_param->temp.rc_buf_model.bit_clip,0,0x60);
    FVar1 = SWFINIT(seq_param->seq.gop_param.intra_period,0);
    FVar2 = SWFINIT(seq_param->temp.rc_buf_model.avg_pic_bit,0);
    FVar2 = SWFMUL(FVar2,FVar1);
    iVar8 = seq_param->seq.frame_lv_param.rc_mode;
    if (iVar8 == 2)
    {
        if (seq_param->seq.frame_lv_param.avbr_bitrate_mode == 1)
        {
            FVar3 = SWFINIT(seq_param->temp.rc_buf_model.vbr_max_pic_bit,0);
            FVar3 = SWFMUL(FVar3,FVar1);
            sVar4 = fw_util_min(100 - seq_param->seq.frame_lv_param.change_pos, seq_param->seq.frame_lv_param.bit_tolerance);
            FVar5 = SWFINIT(sVar4 / 2,0);
            y = SWFINIT(100,0);
            FVar5 = SWFDIV(FVar5,y);
            FVar5 = SWFMUL(FVar3,FVar5);
            seq_param->temp.rc_buf_model.bit_clip.scope_bit_tolerance_left = FVar5;
            FVar3 = SWFSUB(FVar3,FVar5);
            seq_param->temp.rc_buf_model.bit_clip.scope_bit_left = FVar3;
            goto LAB_600275fa;
        }
    LAB_6002782e:
        FVar3 = SWFINIT(seq_param->temp.rc_buf_model.vbr_max_pic_bit,0);
        FVar3 = SWFMUL(FVar3,FVar1);
        seq_param->temp.rc_buf_model.bit_clip.scope_bit_left = FVar3;
    }
    else
    {
        if ((iVar8 - 1U < 2) || (iVar8 == 3))
            goto LAB_6002782e;
        seq_param->temp.rc_buf_model.bit_clip.scope_bit_left = FVar2;
    }
    FVar3 = SWFINIT(seq_param->seq.frame_lv_param.bit_tolerance,0);
    FVar5 = SWFINIT(100,0);
    FVar3 = SWFDIV(FVar3,FVar5);
    FVar3 = SWFMUL(FVar2,FVar3);
    seq_param->temp.rc_buf_model.bit_clip.scope_bit_tolerance_left = FVar3;
LAB_600275fa:
    if ((int)(seq_param->seq.frame_lv_advance_param.advance_options << 0x1e) < 0)
    {
        if (seq_param->seq.gop_param.intra_period + -1 < 3)
        {
            sVar4 = 0;
        }
        else
            sVar4 = 2;
        FVar3 = SWFINIT(1,0);
        FVar3 = SWFSUB(FVar1,FVar3);
        seq_param->temp.rc_buf_model.bit_clip.period_inter_frame_left = FVar3;
        FVar3 = SWFDIV(seq_param->temp.rc_buf_model.bit_clip.scope_bit_tolerance_left,FVar3);
        seq_param->temp.rc_buf_model.bit_clip.avg_bit_tolerance = FVar3;
        FVar3 = SWFINIT(sVar4,0);
        FVar3 = SWFMUL(seq_param->temp.rc_buf_model.bit_clip.avg_bit_tolerance,FVar3);
        FVar3 = SWFSUB(seq_param->temp.rc_buf_model.bit_clip.scope_bit_tolerance_left,FVar3);
        seq_param->temp.rc_buf_model.bit_clip.scope_bit_tolerance_left = FVar3;
    }
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if ((int)(rc_log_ctrl << 0x1a) < 0)
    {
        pcVar6 = FCONVERTtoS(FVar1,seq_param->temp.sz_float[0]);
        pcVar7 = FCONVERTtoS(FVar2,seq_param->temp.sz_float[1]);
        uVar10 = seq_param->seq.frame_lv_param.bit_tolerance;
        v4 = FCONVERTtoS(seq_param->temp.rc_buf_model.bit_clip.scope_bit_left, seq_param->temp.sz_float[2]);
        iVar8 = CamOsSnprintf(rc_log_buf,0x100, "    %-24s: intra_period=%s,total_bit=%s, bit_tolerance=%d, scope_bit_left=%s\n" ,"init_rc_clip",pcVar6,pcVar7,uVar10,v4);
        if (0xff < iVar8)
        {
            rc_log_buf[0xfe] = '\n';
            rc_log_buf[0xff] = 0;
        }
        CamOsPrintString(rc_log_buf);
    }
    FVar3 = SWFINIT(seq_param->seq.gop_param.gop_size,0);
    FVar3 = SWFDIV(FVar1,FVar3);
    inter_bpp = SWFINIT(0,0);
    for (uVar9 = 0; uVar9 < seq_param->seq.gop_param.gop_size; uVar9 = uVar9 + 1)
    {
        if (uVar9 == 0)
        {
            FVar5 = SWFINIT(1,0);
            FVar5 = SWFSUB(FVar3,FVar5);
            seq_param->temp.rc_buf_model.bit_clip.inter_frame_left[0] = FVar5;
        }
        else
            seq_param->temp.rc_buf_model.bit_clip.inter_frame_left[uVar9] = FVar3;
        FVar5 = SWFMUL(seq_param->temp.r_model_group.inter_model[uVar9].bpp, seq_param->temp.rc_buf_model.bit_clip.inter_frame_left[uVar9]);
        inter_bpp = SWFADD(inter_bpp,FVar5);
        rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
        if ((int)(rc_log_ctrl << 0x1a) < 0)
        {
            pcVar6 = FCONVERTtoS(inter_bpp,seq_param->temp.sz_float[0]);
            pcVar7 = FCONVERTtoS(seq_param->temp.r_model_group.inter_model[uVar9].bpp, seq_param->temp.sz_float[1]);
            sVar4 = SWFINT(seq_param->temp.rc_buf_model.bit_clip.inter_frame_left[uVar9]);
            iVar8 = CamOsSnprintf(rc_log_buf,0x100, "    %-24s: inter_bpp=%s,inter_bpp[%d]=%s, inter_frame_left=%d\n", "init_rc_clip",pcVar6,uVar9,pcVar7,sVar4);
            if (0xff < iVar8)
            {
                rc_log_buf[0xfe] = '\n';
                rc_log_buf[0xff] = 0;
            }
            CamOsPrintString(rc_log_buf);
        }
    }
    FVar3 = SWFADD(seq_param->temp.r_model_group.intra_model.bpp,inter_bpp);
    intra_bit_ratio = SWFDIV(seq_param->temp.r_model_group.intra_model.bpp,FVar3);
    uVar10 = seq_param->seq.frame_lv_advance_param.max_ip_prop;
    if (uVar10 != 0)
    {
        FVar3 = SWFINIT(uVar10,0);
        FVar5 = SWFINIT(1,0);
        FVar1 = SWFSUB(FVar1,FVar5);
        FVar1 = SWFADD(FVar3,FVar1);
        FVar1 = SWFDIV(FVar3,FVar1);
        intra_bit_ratio = FMIN(intra_bit_ratio,FVar1);
    }
    FVar1 = SWFMUL(FVar2,intra_bit_ratio);
    seq_param->temp.rc_buf_model.bit_clip.intra_max_bit = FVar1;
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    if ((int)(rc_log_ctrl << 0x1a) < 0)
    {
        pcVar6 = FCONVERTtoS(intra_bit_ratio,seq_param->temp.sz_float[0]);
        sVar4 = SWFINT(seq_param->temp.rc_buf_model.bit_clip.intra_max_bit);
        iVar8 = CamOsSnprintf(rc_log_buf,0x100, "    %-24s: intra_bit_ratio=%s bit_clip.intra_max_bit=%d, ","init_rc_clip" ,pcVar6,sVar4);
        if (0xff < iVar8)
        {
            rc_log_buf[0xfe] = '\n';
            rc_log_buf[0xff] = 0;
        }
        CamOsPrintString(rc_log_buf);
    }
    FVar1 = SWFINIT(1,0);
    FVar1 = SWFSUB(FVar1,intra_bit_ratio);
    FVar1 = SWFMUL(FVar2,FVar1);
    total_inter_xmit_bit = SWFINIT(0,0);
    piVar11 = seq_param->temp.rc_buf_model.inter_xmit_pic_bit;
    for (uVar9 = 0; uVar9 < seq_param->seq.gop_param.gop_size; uVar9 = uVar9 + 1)
    {
        FVar3 = SWFMUL(FVar1,seq_param->temp.r_model_group.inter_model[uVar9].bpp);
        FVar3 = SWFDIV(FVar3,inter_bpp);
        sVar4 = SWFINT(FVar3);
        *piVar11 = sVar4;
        rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
        if ((int)(rc_log_ctrl << 0x1a) < 0)
        {
            iVar8 = CamOsSnprintf(rc_log_buf,0x100,"inter_xmit_pic_bit[%d]=%d, ",uVar9,sVar4);
            if (0xff < iVar8)
            {
                rc_log_buf[0xfe] = '\n';
                rc_log_buf[0xff] = 0;
            }
            CamOsPrintString(rc_log_buf);
        }
        FVar3 = SWFMUL(FVar3,seq_param->temp.rc_buf_model.bit_clip.inter_frame_left[uVar9]);
        total_inter_xmit_bit = SWFADD(total_inter_xmit_bit,FVar3);
        piVar11 = piVar11 + 1;
    }
    FVar1 = SWFSUB(FVar2,total_inter_xmit_bit);
    sVar4 = SWFINT(FVar1);
    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
    iVar8 = rc_log_ctrl << 0x1a;
    seq_param->temp.rc_buf_model.intra_xmit_pic_bit = sVar4;
    if (iVar8 < 0)
    {
        iVar8 = CamOsSnprintf(rc_log_buf,0x100,"intra_xmit_pic_bit=%d\n",sVar4);
        if (0xff < iVar8)
        {
            rc_log_buf[0xfe] = '\n';
            rc_log_buf[0xff] = 0;
        }
        CamOsPrintString(rc_log_buf);
    }
}

static void setup_rc_clip(seq_param_t *seq_param, int gop_idx)
{
    seq_param->temp.seq_pos_param.curr_gop_idx = gop_idx;
}

static int get_rc_clip(seq_param_t *seq_param)
{
    if ((seq_param->seq.frame_lv_advance_param.advance_options & RC_ADV_OPTION_MOTION_TREND_QUALUTY) && seq_param->temp.motion_trend.motion_trend_cnt > 2)
    {
        return 0x0fffffff;
    }
    if (seq_param->seq.gop_param.intra_period <= 1)
    {
        return 0;
    }
    if (seq_param->temp.seq_pos_param.curr_gop_idx < 0)
    {
        return SWFINT(seq_param->temp.rc_buf_model.bit_clip.intra_max_bit);
    }
    else
    {
        return SWFINT(seq_param->temp.rc_buf_model.bit_clip.inter_max_bit[seq_param->temp.seq_pos_param.curr_gop_idx]);
    }
}

static void update_rc_clip(seq_param_t *seq_param, int real_enc_bit)
{
    u32                gop_idx;
    int                frame_num_left[8] = {0};
    FLOAT_T            inter_bpp;
    FLOAT_T            scope_bit;
    FLOAT_T            scope_bit_ratio;
    gop_param_t *      gop_param     = &seq_param->seq.gop_param;
    int                curr_gop_idx  = seq_param->temp.seq_pos_param.curr_gop_idx;
    r_model_group_t *  r_model_group = &seq_param->temp.r_model_group;
    rc_buf_model_t *   rc_buf        = &seq_param->temp.rc_buf_model;
    frame_seq_param_t *frame_seq     = &seq_param->temp.frame_seq_param;
    int option_bit_toler_resvd = gop_param->intra_period > 2 && (seq_param->seq.frame_lv_advance_param.advance_options & RC_ADV_OPTION_BIT_TOLERANCE_RESVD);

    inter_bpp = SWFINIT(0, 0);
    if (gop_param->intra_period <= 1)
    {
        return;
    }
    if (curr_gop_idx >= 0)
    {
        rc_buf->bit_clip.inter_frame_left[curr_gop_idx] = SWFSUB(rc_buf->bit_clip.inter_frame_left[curr_gop_idx], SWFINIT(1, 0));
    }
    if (FSIG(rc_buf->bit_clip.scope_bit_left) < 0)
    {
        rc_buf->bit_clip.scope_bit_tolerance_left = SWFSUB(rc_buf->bit_clip.scope_bit_tolerance_left, SWFINIT(real_enc_bit, 0));
    }
    rc_buf->bit_clip.scope_bit_left = SWFSUB(rc_buf->bit_clip.scope_bit_left, SWFINIT(real_enc_bit, 0));
    if (option_bit_toler_resvd)
    {
        if (FSIG(rc_buf->bit_clip.scope_bit_left) < 0 && SWFINT(rc_buf->bit_clip.period_inter_frame_left) <= 2)
        {
            rc_buf->bit_clip.scope_bit_tolerance_left = SWFADD(rc_buf->bit_clip.scope_bit_tolerance_left, rc_buf->bit_clip.avg_bit_tolerance);
        }
        if (curr_gop_idx >= 0)
        {
            rc_buf->bit_clip.period_inter_frame_left = SWFSUB(rc_buf->bit_clip.period_inter_frame_left, SWFINIT(1, 0));
        }
    }
    if (r_model_group->curr_model == &r_model_group->intra_model)
    {
        rc_buf->bit_clip.scope_avg_p_bpp = SWFINIT(0, 0);
    }
    else
    {
        rc_buf->bit_clip.scope_avg_p_bpp =
            SWFADD(SWFMUL(rc_buf->bit_clip.scope_avg_p_bpp, SWFINIT(1, -1)),
                   SWFMUL(SWFDIV(SWFINIT(rc_buf->bit_clip.scope_p_bits, 0), SWFINIT(frame_seq->num_pixel_in_pic, 0)), SWFINIT(1, -1)));
    }
    RC_LOG_FUNC(seq_param, RC_LOG_PIC_END, "");
    for (gop_idx = 0; gop_idx < gop_param->gop_size; gop_idx++)
    {
        frame_num_left[gop_idx] = SWFINT(rc_buf->bit_clip.inter_frame_left[gop_idx]);
        if (frame_num_left[gop_idx] > 0)
        {
            inter_bpp = SWFADD(inter_bpp, SWFMUL(r_model_group->inter_model[gop_idx].bpp, rc_buf->bit_clip.inter_frame_left[gop_idx]));
        }
        RC_LOG(seq_param, RC_LOG_PIC_END, "[%d]rq_interbpp: %s*%d=%s, ", gop_idx, SZ_FLOAT(r_model_group->inter_model[gop_idx].bpp, 0),
               frame_num_left[gop_idx], SZ_FLOAT(inter_bpp, 1));
    }
    for (gop_idx = 0; gop_idx < gop_param->gop_size; gop_idx++)
    {
        if (frame_num_left[gop_idx] > 0)
        {
            if (FSIG(rc_buf->bit_clip.scope_bit_left) > 0)
            {
                scope_bit_ratio = SWFDIV(rc_buf->bit_clip.scope_bit_tolerance_left,
                                         SWFADD(rc_buf->bit_clip.scope_bit_left, rc_buf->bit_clip.scope_bit_tolerance_left));
                RC_LOG(seq_param, RC_LOG_PIC_END, "scope_bit_ratio=%s(md=%s) ", SZ_FLOAT(scope_bit_ratio, 0), SZ_FLOAT(rc_buf->md_level, 1));
                scope_bit = SWFADD(rc_buf->bit_clip.scope_bit_left, SWFMUL(scope_bit_ratio, rc_buf->bit_clip.scope_bit_tolerance_left));
                rc_buf->bit_clip.inter_max_bit[gop_idx] = SWFMUL(scope_bit, SWFDIV(r_model_group->inter_model[gop_idx].bpp, inter_bpp));
            }
            else
            {
                rc_buf->bit_clip.inter_max_bit[gop_idx] =
                    SWFMUL(rc_buf->bit_clip.scope_bit_tolerance_left, SWFDIV(r_model_group->inter_model[gop_idx].bpp, inter_bpp));
                if (option_bit_toler_resvd && SWFINT(rc_buf->bit_clip.period_inter_frame_left) <= 2)
                {
                    RC_LOG(seq_param, RC_LOG_PIC_END, "inter_max_bit=%d", SWFINT(rc_buf->bit_clip.inter_max_bit[gop_idx]));
                    if (FSIG(rc_buf->bit_clip.inter_max_bit[gop_idx]) > 0)
                    {
                        rc_buf->bit_clip.inter_max_bit[gop_idx] = SWFADD(rc_buf->bit_clip.inter_max_bit[gop_idx], rc_buf->bit_clip.avg_bit_tolerance);
                        RC_LOG(seq_param, RC_LOG_PIC_END, "+%d", SWFINT(rc_buf->bit_clip.avg_bit_tolerance));
                    }
                    else
                    {
                        rc_buf->bit_clip.inter_max_bit[gop_idx] = rc_buf->bit_clip.avg_bit_tolerance;
                    }
                    RC_LOG(seq_param, RC_LOG_PIC_END, "->%d,", SWFINT(rc_buf->bit_clip.inter_max_bit[gop_idx]));
                }
            }
        }
        rc_buf->bit_clip.inter_max_bit[gop_idx] = FMAX(rc_buf->bit_clip.inter_max_bit[gop_idx], SWFINIT(400, 0));
        RC_LOG(seq_param, RC_LOG_PIC_END, "scope_bit_left=%d, scope_bit_tolerance_left:%d, inter_max_bit[%d]=%d, ",
               SWFINT(rc_buf->bit_clip.scope_bit_left), SWFINT(rc_buf->bit_clip.scope_bit_tolerance_left), gop_idx,
               SWFINT(rc_buf->bit_clip.inter_max_bit[gop_idx]));
    }
    RC_LOG(seq_param, RC_LOG_PIC_END, "\n");
}

static void detect_still_to_motion_trend(seq_param_t *seq_param, int is_intra, int md_percentage)
{
    motion_trend_t *motion_trend = &seq_param->temp.motion_trend;

    if (is_intra)
    {
        motion_trend->last_md_percentage = 0;
        motion_trend->motion_trend_cnt   = 0;
        motion_trend->detect_flag        = md_percentage == 0;
        motion_trend->qp_raise_trend_cnt = 0;
    }
    else if (motion_trend->detect_flag)
    {
        if (motion_trend->last_md_percentage < md_percentage)
        {
            motion_trend->motion_trend_cnt++;
        }
        motion_trend->last_md_percentage = md_percentage;
    }
}

int ss_rc_pic_init(seq_param_t *seq_param, pic_param_t *pic_param, io_param_t *io_param)
{
    char *pcVar1;
    FLOAT_T FVar2;
    FLOAT_T FVar3;
    int iVar4;
    FLOAT_T FVar5;
    FLOAT_T FVar6;
    s32 sVar7;
    char *pcVar8;
    r_model_group_t *prVar9;
    u32 v1;
    r_model_t *prVar10;
    int iVar11;
    u32 uVar12;
    int iVar13;
    int iVar14;
    u32 uVar15;
    int iVar16;
    int iVar17;
    int is_intra;
    unsigned char bVar18;
    rdq_model_group_t *rdq_model_group;
    unsigned char bVar19;
    s64 lVar20;
    s64 sVar21;
    u64 uVar22;
    s32 local_27c;
    u32 local_278;
    int local_274;
    u32 local_26c;
    int pic_bit;
    int org_qp;
    FLOAT_T max_motion_percent;
    FLOAT_T md_alpha_coef;
    FLOAT_T period_md_ratio;
    FLOAT_T period_md_info;
    char rc_log_buf[256];

    uVar12 = 0;
    if (seq_param == NULL)
    {
        pcVar1 = ">>>> seq_param cannot be NULL\n";
    }
    else
    {
        uVar12 = seq_param->temp.rc_state & 3;
        if (uVar12 == 3)
        {
            if (seq_param->seq.frame_lv_param.rc_mode == -1)
                return 0;
            uVar12 = pic_param->init_in.is_intra;
            if (uVar12 < 2)
            {
                iVar13 = 0;
            }
            else
            {
                CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "pic_param->init_in.is_intra",uVar12,0,1);
                iVar13 = -1;
            }
            v1 = pic_param->init_in.enc_order_in_gop;
            uVar12 = seq_param->seq.gop_param.gop_size - 1;
            if (((int)v1 < 0) || (uVar12 < v1))
            {
                CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "pic_param->init_in.enc_order_in_gop",v1,0,uVar12);
                iVar13 = -1;
            }
            uVar12 = pic_param->init_in.pic_grad_ex;
            if (0x1000 < uVar12)
            {
                CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "pic_param->init_in.pic_grad_ex",uVar12,0,0x1000);
                iVar13 = -1;
            }
            uVar12 = pic_param->init_in.iso_level;
            if (uVar12 < 0x1001)
            {
                if (iVar13 == 0)
                {
                    is_intra = pic_param->init_in.is_intra;
                    rdq_model_group = &seq_param->temp.rdq_model_group;
                    iVar13 = seq_param->seq.enc_param.codec_type;
                    if (is_intra == 0)
                    {
                        iVar14 = seq_param->temp.seq_pos_param.curr_idx_in_intraperiod + 1;
                    }
                    else
                    {
                        iVar14 = seq_param->temp.seq_pos_param.curr_intraperiod_pos;
                        if (iVar14 < 3)
                            seq_param->temp.seq_pos_param.curr_intraperiod_pos = iVar14 + 1;
                        iVar14 = 0;
                    }
                    seq_param->temp.seq_pos_param.curr_idx_in_intraperiod = iVar14;
                    prVar9 = &seq_param->temp.r_model_group;
                    iVar14 = seq_param->temp.seq_pos_param.scene_status;
                    if (iVar14 == -1)
                    {
                        if (seq_param->temp.seq_pos_param.frame_num != 0)
                        {
                            seq_param->temp.seq_pos_param.scene_frame_idx = seq_param->temp.seq_pos_param.scene_frame_idx + 1;
                            iVar14 = 0;
                        LAB_6002994a:
                            seq_param->temp.seq_pos_param.scene_status = iVar14;
                            goto LAB_6002994e;
                        }
                        if (is_intra == 0)
                            goto LAB_6002a9f4;
                    LAB_6002a55a:
                        prVar10 = &prVar9->intra_model;
                        if (iVar14 != -1)
                            goto LAB_6002994e;
                    }
                    else
                    {
                        if ((is_intra == 0) && (iVar14 != 2))
                        {
                        LAB_6002a9f4:
                            iVar17 = seq_param->temp.seq_pos_param.scene_frame_idx + 1;
                            seq_param->temp.seq_pos_param.scene_frame_idx = iVar17;
                            if (200 < iVar17)
                            {
                                iVar14 = 2;
                                goto LAB_6002994a;
                            }
                            goto LAB_6002a55a;
                        }
                    LAB_6002994e:
                        prVar10 = seq_param->temp.r_model_group.curr_model;
                    }
                    seq_param->temp.r_model_group.prev_model = prVar10;
                    if (is_intra == 0)
                    {
                        iVar14 = pic_param->init_in.enc_order_in_gop;
                        seq_param->temp.rdq_model_group.curr_model = &seq_param->temp.rdq_model_group.inter_model;
                        prVar10 = seq_param->temp.r_model_group.anchor_model;
                        seq_param->temp.r_model_group.curr_model = prVar9->inter_model + iVar14;
                        bVar19 = prVar10 == prVar9->inter_model + iVar14;
                        local_278 = seq_param->seq.frame_lv_advance_param.min_qp;
                        local_26c = seq_param->seq.frame_lv_advance_param.max_qp;
                    }
                    else
                    {
                        local_278 = seq_param->seq.frame_lv_advance_param.min_i_qp;
                        seq_param->temp.r_model_group.curr_model = &prVar9->intra_model;
                        seq_param->temp.rdq_model_group.curr_model = &rdq_model_group->intra_model;
                        local_26c = seq_param->seq.frame_lv_advance_param.max_i_qp;
                        bVar19 = 1;
                    }
                    if ((seq_param->seq.frame_lv_param.rc_mode == 3) && (seq_param->temp.rc_cvbr_group.short_term_update_flag != 0))
                    {
                        ss_rc_cvbr_short_term_update_buf(seq_param);
                        seq_param->temp.rc_cvbr_group.short_term_update_flag = 0;
                    }
                    iVar14 = pic_param->init_in.pic_grad_ex;
                    if (((iVar14 != 0) || (seq_param->temp.seq_pos_param.curr_intraperiod_pos != 0)) || (seq_param->temp.seq_pos_param.curr_idx_in_intraperiod != 0))
                    {
                        FVar5 = SWFINIT(iVar14,0);
                        FVar6 = SWFINIT(1,4);
                        FVar5 = SWFDIV(FVar5,FVar6);
                        seq_param->temp.iQP_model.pic_gradient = FVar5;
                        if (seq_param->seq.enc_advance_param.lambda_cal_alg == 3)
                        {
                            sVar7 = SWFINT(seq_param->temp.iQP_model.pic_gradient);
                            if (sVar7 < 0x13)
                            {
                                iVar14 = 2;
                            }
                            else
                                iVar14 = 1;
                            rc_change_rdq_model_status(rdq_model_group,iVar14);
                        }
                    }
                    GradIQP_update_cond(seq_param,is_intra);
                    if ((is_intra != 0) && (((seq_param->temp.iQP_model.currI_gradient_cond != 0 || ((seq_param->temp.rc_unstable_flag == 1 && (seq_param->temp.seq_pos_param.curr_intraperiod_pos == 1)))) && (seq_param->seq.gop_param.intra_period != 1))))
                    {
                        iVar14 = seq_param->seq.frame_lv_param.rc_mode;
                        uVar12 = seq_param->seq.frame_lv_param.target_rate;
                        if ((iVar14 - 1U < 2) || (iVar14 == 3))
                        {
                            uVar22 = ((u64)((u64)uVar12 * (u64)seq_param->seq.frame_lv_param.change_pos) / (u64)(100));
                            uVar12 = (u32)uVar22;
                        }
                        init_rc_buf(seq_param,uVar12,seq_param->seq.frame_lv_param.initial_delay);
                    }
                    if ((seq_param->temp.iQP_model.curr_gradient_cond != 0) && (seq_param->temp.seq_pos_param.scene_status != -1))
                    {
                        seq_param->temp.seq_pos_param.scene_frame_idx = 1;
                        seq_param->temp.seq_pos_param.scene_status = 1;
                    }
                    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
                    if ((int)(rc_log_ctrl << 0x1f) < 0)
                    {
                        iVar14 = CamOsSnprintf(rc_log_buf,0x100, "    %-24s: scene_status=%d, scene_frame_idx=%d \n", "ss_rc_pic_init",seq_param->temp.seq_pos_param.scene_status, seq_param->temp.seq_pos_param.scene_frame_idx);
                        if (0xff < iVar14)
                        {
                            rc_log_buf[0xfe] = '\n';
                            rc_log_buf[0xff] = 0;
                        }
                        CamOsPrintString(rc_log_buf);
                    }
                    sVar7 = pic_param->init_in.md_percentage;
                    if (sVar7 < 0x65)
                    {
                        if (sVar7 < 0)
                        {
                            bVar18 = 0;
                        }
                        else
                        {
                            FVar5 = SWFINIT(sVar7,0);
                            iVar14 = FGE(FVar5,seq_param->temp.rc_buf_model.md_level);
                            if (iVar14 == 0)
                            {
                                md_alpha_coef = SWFMUL(seq_param->temp.rc_avbr_group.md_alpha_coef, seq_param->temp.rc_avbr_group.md_down_ratio);
                            }
                            else
                                md_alpha_coef = seq_param->temp.rc_avbr_group.md_alpha_coef;
                            FVar5 = SWFINIT(1,0);
                            FVar5 = SWFSUB(FVar5,md_alpha_coef);
                            FVar5 = SWFMUL(seq_param->temp.rc_buf_model.md_level,FVar5);
                            FVar6 = SWFINIT(pic_param->init_in.md_percentage,0);
                            FVar6 = SWFMUL(FVar6,md_alpha_coef);
                            FVar5 = SWFADD(FVar5,FVar6);
                            seq_param->temp.rc_buf_model.md_level = FVar5;
                            FVar5 = SWFINIT(1,0);
                            FVar6 = SWFINIT(seq_param->temp.seq_pos_param.frame_num,0);
                            FVar5 = SWFDIV(FVar5,FVar6);
                            FVar6 = SWFINIT(1,0);
                            FVar6 = SWFSUB(FVar6,FVar5);
                            FVar6 = SWFMUL(seq_param->temp.frame_seq_param.seq_md_percentage,FVar6);
                            FVar2 = SWFINIT(pic_param->init_in.md_percentage,0);
                            FVar5 = SWFMUL(FVar2,FVar5);
                            FVar5 = SWFADD(FVar6,FVar5);
                            seq_param->temp.frame_seq_param.seq_md_percentage = FVar5;
                            if (seq_param->temp.seq_pos_param.curr_idx_in_intraperiod < 1)
                            {
                                FVar5 = SWFINIT(0x4d,-8);
                                FVar6 = SWFMUL(seq_param->temp.frame_seq_param.period_md_percentage,FVar5);
                                FVar2 = SWFINIT(pic_param->init_in.md_percentage,0);
                                FVar3 = SWFINIT(1,0);
                                FVar3 = SWFSUB(FVar3,FVar5);
                                FVar2 = SWFMUL(FVar2,FVar3);
                                FVar6 = SWFADD(FVar6,FVar2);
                                sVar7 = SWFINT(FVar6);
                                rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
                                iVar14 = rc_log_ctrl << 0x1b;
                                seq_param->temp.frame_seq_param.pre_period_md_info = sVar7;
                                if (iVar14 < 0)
                                {
                                    iVar14 = pic_param->init_in.md_percentage;
                                    pcVar1 = FCONVERTtoS(seq_param->temp.frame_seq_param.period_md_percentage, seq_param->temp.sz_float[0]);
                                    pcVar8 = FCONVERTtoS(FVar5,seq_param->temp.sz_float[1]);
                                    iVar14 = CamOsSnprintf(rc_log_buf,0x100, "    %-24s: md_percentage=%d period_md_percentage=%s period_weight=%s period_md_info=%d\n" ,"ss_rc_pic_init",iVar14,pcVar1,pcVar8, (int)((char *)seq_param->temp.frame_seq_param.pre_period_md_info));
                                    goto LAB_60029af0;
                                }
                            }
                            else
                            {
                                FVar5 = SWFINIT(1,0);
                                FVar6 = SWFINIT(seq_param->temp.seq_pos_param.curr_idx_in_intraperiod,0);
                                FVar5 = SWFDIV(FVar5,FVar6);
                                rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
                                if ((int)(rc_log_ctrl << 0x1b) < 0)
                                {
                                    pcVar1 = FCONVERTtoS(seq_param->temp.frame_seq_param.period_md_percentage, seq_param->temp.sz_float[0]);
                                    iVar14 = CamOsSnprintf(rc_log_buf,0x100, "pre cal period_md_percentage=%s md_percentage=%d =>\n", pcVar1,pic_param->init_in.md_percentage);
                                    if (0xff < iVar14)
                                    {
                                        rc_log_buf[0xfe] = '\n';
                                        rc_log_buf[0xff] = 0;
                                    }
                                    CamOsPrintString(rc_log_buf);
                                }
                                FVar6 = SWFINIT(1,0);
                                FVar6 = SWFSUB(FVar6,FVar5);
                                FVar6 = SWFMUL(seq_param->temp.frame_seq_param.period_md_percentage,FVar6);
                                FVar2 = SWFINIT(pic_param->init_in.md_percentage,0);
                                FVar5 = SWFMUL(FVar2,FVar5);
                                FVar5 = SWFADD(FVar6,FVar5);
                                seq_param->temp.frame_seq_param.period_md_percentage = FVar5;
                                rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
                                if ((int)(rc_log_ctrl << 0x1b) < 0)
                                {
                                    pcVar1 = FCONVERTtoS(FVar5,seq_param->temp.sz_float[0]);
                                    iVar14 = CamOsSnprintf(rc_log_buf,0x100,"period_md_percentage=%s\n",pcVar1);
                                LAB_60029af0:
                                    if (0xff < iVar14)
                                    {
                                        rc_log_buf[0xfe] = '\n';
                                        rc_log_buf[0xff] = 0;
                                    }
                                    CamOsPrintString(rc_log_buf);
                                }
                            }
                            bVar18 = 1;
                            detect_still_to_motion_trend(seq_param,is_intra,pic_param->init_in.md_percentage);
                        }
                        max_motion_percent = seq_param->temp.rc_buf_model.max_motion_percent;
                    }
                    else
                    {
                        FVar5 = SWFINIT(1,0);
                        FVar5 = SWFSUB(FVar5,seq_param->temp.rc_avbr_group.md_alpha_coef);
                        bVar18 = 0;
                        FVar5 = SWFMUL(seq_param->temp.rc_buf_model.md_level,FVar5);
                        FVar6 = SWFINIT(seq_param->temp.rc_avbr_group.avbr_md_upper_bound,0);
                        FVar6 = SWFMUL(FVar6,seq_param->temp.rc_avbr_group.md_alpha_coef);
                        FVar5 = SWFADD(FVar5,FVar6);
                        seq_param->temp.rc_buf_model.md_level = FVar5;
                        max_motion_percent = SWFINIT(0,0);
                    }
                    iVar17 = pic_param->init_in.md_percentage;
                    iVar14 = seq_param->temp.frame_seq_param.max_md_percentage_in_seq;
                    if ((iVar14 < iVar17) && (seq_param->temp.iQP_model.curr_gradient_cond == 0))
                    {
                        seq_param->temp.frame_seq_param.max_md_percentage_in_seq = iVar17;
                        if (8 < iVar17)
                            rc_updte_max_I_pic_bit(seq_param,0x46);
                    }
                    else if ((iVar17 < iVar14) && (iVar17 < 3))
                    {
                        rc_updte_max_I_pic_bit(seq_param,0x5a);
                        seq_param->temp.frame_seq_param.max_md_percentage_in_seq = pic_param->init_in.md_percentage;
                    }
                    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
                    if ((int)(rc_log_ctrl << 0x19) < 0)
                    {
                        iVar14 = pic_param->init_in.md_percentage;
                        pcVar1 = FCONVERTtoS(seq_param->temp.rc_buf_model.md_level, seq_param->temp.sz_float[0]);
                        pcVar8 = FCONVERTtoS(seq_param->temp.rc_avbr_group.md_alpha_coef, seq_param->temp.sz_float[1]);
                        iVar14 = CamOsSnprintf(rc_log_buf,0x100, "    %-24s: current md_percentage=%d, md_level=%s, md_alpha_coef=%s, md_down_ratio=%s \n" ,"ss_rc_pic_init",iVar14,pcVar1,pcVar8,(FCONVERTtoS(seq_param->temp.rc_avbr_group.md_down_ratio, seq_param->temp.sz_float[2])));
                        if (0xff < iVar14)
                        {
                            rc_log_buf[0xfe] = '\n';
                            rc_log_buf[0xff] = 0;
                        }
                        CamOsPrintString(rc_log_buf);
                    }
                    if (seq_param->seq.frame_lv_param.rc_mode - 2U < 2)
                    {
                        period_md_ratio = seq_param->temp.rc_buf_model.min_still_percent;
                        iVar14 = FSIG(seq_param->temp.rc_avbr_group.still_grad_lower_bound);
                        if (((iVar14 != 0) && (sVar7 = SWFINT(seq_param->temp.iQP_model.pic_gradient), sVar7 < 0x100)) && (iVar14 = FGT(seq_param->temp.iQP_model.pic_gradient, seq_param->temp.rc_avbr_group.still_grad_lower_bound), iVar14 != 0))
                        {
                            period_md_info = SWFINIT(100,0);
                            FVar5 = SWFINIT(100,0);
                            FVar5 = SWFSUB(FVar5,seq_param->temp.rc_buf_model.min_still_percent);
                            FVar6 = SWFSUB(seq_param->temp.iQP_model.pic_gradient, seq_param->temp.rc_avbr_group.still_grad_lower_bound);
                            FVar5 = SWFMUL(FVar5,FVar6);
                            FVar6 = SWFSUB(seq_param->temp.rc_avbr_group.still_grad_upper_bound, seq_param->temp.rc_avbr_group.still_grad_lower_bound);
                            FVar5 = SWFDIV(FVar5,FVar6);
                            period_md_ratio = SWFADD(seq_param->temp.rc_buf_model.min_still_percent,FVar5);
                            if ((seq_param->seq.frame_lv_param.rc_mode == 3) && (bVar18))
                            {
                                FVar5 = SWFSUB(period_md_info,seq_param->temp.rc_buf_model.min_still_percent);
                                FVar6 = SWFINIT(seq_param->temp.rc_cvbr_group.grad_div_coef,0);
                                FVar5 = SWFDIV(FVar5,FVar6);
                                period_md_info = SWFADD(seq_param->temp.rc_buf_model.min_still_percent,FVar5);
                                rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
                                if ((int)(rc_log_ctrl << 0x19) < 0)
                                {
                                    pcVar1 = FCONVERTtoS(period_md_info,seq_param->temp.sz_float[0]);
                                    pcVar8 = FCONVERTtoS(seq_param->temp.rc_buf_model.min_still_percent, seq_param->temp.sz_float[1]);
                                    iVar14 = CamOsSnprintf(rc_log_buf,0x100, "    %-24s: max_grad_percent=%s, min_still_percent:%s \n", "ss_rc_pic_init",pcVar1,pcVar8);
                                    if (0xff < iVar14)
                                    {
                                        rc_log_buf[0xfe] = '\n';
                                        rc_log_buf[0xff] = 0;
                                    }
                                    CamOsPrintString(rc_log_buf);
                                }
                                if (1 < seq_param->temp.rc_cvbr_group.long_term_state)
                                {
                                    FVar5 = SWFSUB(seq_param->temp.rc_cvbr_group.max_grad_percent, seq_param->temp.rc_buf_model.min_still_percent);
                                    FVar6 = SWFSUB(seq_param->temp.iQP_model.pic_gradient, seq_param->temp.rc_avbr_group.still_grad_lower_bound);
                                    FVar5 = SWFMUL(FVar5,FVar6);
                                    FVar6 = SWFSUB(seq_param->temp.rc_avbr_group.still_grad_upper_bound, seq_param->temp.rc_avbr_group.still_grad_lower_bound);
                                    FVar5 = SWFDIV(FVar5,FVar6);
                                    period_md_ratio = SWFADD(seq_param->temp.rc_buf_model.min_still_percent,FVar5);
                                }
                            }
                            period_md_ratio = FMIN(period_md_ratio,period_md_info);
                        }
                        FVar5 = SWFINIT(seq_param->temp.rc_avbr_group.avbr_md_lower_bound,0);
                        FVar5 = SWFSUB(seq_param->temp.rc_buf_model.md_level,FVar5);
                        FVar6 = SWFINIT(seq_param->temp.rc_avbr_group.avbr_md_upper_bound - seq_param->temp.rc_avbr_group.avbr_md_lower_bound,0);
                        FVar5 = SWFDIV(FVar5,FVar6);
                        FVar6 = SWFSUB(max_motion_percent,seq_param->temp.rc_buf_model.min_still_percent);
                        FVar5 = SWFMUL(FVar5,FVar6);
                        FVar5 = SWFADD(FVar5,seq_param->temp.rc_buf_model.min_still_percent);
                        seq_param->temp.rc_buf_model.still_percent = FVar5;
                        FVar5 = FMINMAX(period_md_ratio,max_motion_percent,FVar5);
                        seq_param->temp.rc_buf_model.still_percent = FVar5;
                        if ((seq_param->seq.frame_lv_param.rc_mode == 3) && (!bVar18))
                        {
                            FVar5 = SWFINIT(100,0);
                            FVar5 = FMINMAX(seq_param->temp.rc_buf_model.min_still_percent,FVar5,period_md_ratio );
                            seq_param->temp.rc_buf_model.still_percent = FVar5;
                        }
                        rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
                        if ((int)(rc_log_ctrl << 0x19) < 0)
                        {
                            pcVar1 = FCONVERTtoS(seq_param->temp.rc_buf_model.still_percent, seq_param->temp.sz_float[0]);
                            pcVar8 = FCONVERTtoS(period_md_ratio,seq_param->temp.sz_float[1]);
                            iVar14 = CamOsSnprintf(rc_log_buf,0x100, "    %-24s: still_percent=%s, mixed_min_still_percent:%s \n", "ss_rc_pic_init",pcVar1,pcVar8);
                            if (0xff < iVar14)
                            {
                                rc_log_buf[0xfe] = '\n';
                                rc_log_buf[0xff] = 0;
                            }
                            CamOsPrintString(rc_log_buf);
                        }
                    }
                    if (is_intra == 0)
                    {
                        if (seq_param->seq.para_changed == 0)
                        {
                            if (bVar19)
                                goto LAB_6002a9c8;
                        }
                        else
                        {
                            seq_param->temp.frame_seq_param.para_changed_in_period = 1;
                        LAB_6002a9c8:
                            alloc_gop_bit(seq_param,pic_param);
                            if (is_intra != 0)
                                goto LAB_60029c32;
                        }
                        if (seq_param->seq.frame_lv_param.rc_mode == 3)
                        {
                            local_27c = seq_param->seq.para_changed;
                            if (local_27c != 0)
                            {
                                local_27c = 0;
                                goto LAB_60029c3a;
                            }
                        }
                        else
                            local_27c = 0;
                    LAB_60029c46:
                        iVar14 = pic_param->init_in.enc_order_in_gop;
                    }
                    else
                    {
                        if ((bVar19) || (seq_param->seq.para_changed != 0))
                            goto LAB_6002a9c8;
                    LAB_60029c32:
                        local_27c = SWFINT(seq_param->temp.rc_buf_model.bit_clip.scope_bit_left);
                    LAB_60029c3a:
                        init_rc_clip(seq_param);
                        if (is_intra == 0)
                            goto LAB_60029c46;
                        iVar14 = -1;
                    }
                    setup_rc_clip(seq_param,iVar14);
                    pic_bit = alloc_pic_bit(seq_param);
                    iVar17 = get_rc_clip(seq_param);
                    iVar14 = iVar17;
                    if ((is_intra != 0) && (iVar14 = seq_param->temp.rc_buf_model.max_I_pic_bit, iVar17 != 0))
                        iVar14 = fw_util_min(iVar17,iVar14);
                    iVar17 = pic_bit;
                    if ((iVar14 < pic_bit) && (rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl, iVar17 = iVar14, (int)(rc_log_ctrl << 0x1a) < 0))
                    {
                        iVar4 = CamOsSnprintf(rc_log_buf,0x100,"    %-24s: pic_bit first clip %d => %d\n", "ss_rc_pic_init",pic_bit,iVar14);
                        if (0xff < iVar4)
                        {
                            rc_log_buf[0xfe] = '\n';
                            rc_log_buf[0xff] = 0;
                        }
                        CamOsPrintString(rc_log_buf);
                    }
                    pic_bit = iVar17;
                    if ((seq_param->seq.frame_lv_advance_param.deflicker_mode == 0) || (((seq_param->temp.seq_pos_param.curr_intraperiod_pos < 1 || (is_intra == 0)) && (seq_param->temp.seq_pos_param.curr_idx_in_intraperiod != 1))))
                    {
                        seq_param->temp.max_inc_qp = seq_param->seq.frame_lv_param.max_inc_qp;
                        uVar15 = seq_param->seq.frame_lv_param.max_dec_qp;
                    }
                    else
                    {
                        seq_param->temp.max_inc_qp = seq_param->seq.frame_lv_advance_param.deflicker_max_ip_inc_qp;
                        uVar15 = seq_param->seq.frame_lv_advance_param.deflicker_max_ip_dec_qp;
                    }
                    seq_param->temp.max_dec_qp = uVar15;
                    iVar17 = calc_pic_qp(seq_param,&pic_bit,&org_qp);
                    pic_param->init_out.pic_qp = iVar17;
                    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
                    if ((int)(rc_log_ctrl << 0x1a) < 0)
                    {
                        iVar17 = CamOsSnprintf(rc_log_buf,0x100,"    stage 1: gop_idx=%d, pic_bit : %d, qp=%d\n" ,pic_param->init_in.enc_order_in_gop,pic_bit,iVar17);
                        if (0xff < iVar17)
                        {
                            rc_log_buf[0xfe] = '\n';
                            rc_log_buf[0xff] = 0;
                        }
                        CamOsPrintString(rc_log_buf);
                    }
                    uVar12 = seq_param->seq.frame_lv_param.rc_init_qp;
                    if (((uVar12 < 0x34) && (seq_param->temp.seq_pos_param.curr_intraperiod_pos == 0)) && (seq_param->temp.seq_pos_param.curr_idx_in_intraperiod == 0))
                    {
                        sVar7 = fw_util_min_max(local_278,local_26c,uVar12);
                        pic_param->init_out.pic_qp = sVar7;
                    }
                    if (seq_param->temp.rc_buf_model.pre_qp != 0)
                    {
                        iVar17 = seq_param->temp.max_inc_qp;
                        iVar4 = seq_param->temp.max_dec_qp;
                        do_i_bit_refer_pre_period(seq_param,pic_param);
                        if ((seq_param->seq.frame_lv_advance_param.deflicker_mode == 0) || (((seq_param->temp.seq_pos_param.curr_intraperiod_pos < 1 || (is_intra == 0)) && (seq_param->temp.seq_pos_param.curr_idx_in_intraperiod != 1))))
                        {
                            iVar11 = seq_param->temp.rc_buf_model.qp_trend_limit;
                            if (iVar11 < 1)
                            {
                                if (iVar11 != 0)
                                    iVar4 = 1;
                            }
                            else
                                iVar17 = 1;
                            rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
                            if ((int)(rc_log_ctrl << 0x1b) < 0)
                            {
                                iVar11 = CamOsSnprintf(rc_log_buf,0x100,"    %-24s: trend_limit:%d max_dqp:-%d,+%d " ,"ss_rc_pic_init",iVar11,iVar4,iVar17);
                                if (0xff < iVar11)
                                {
                                    rc_log_buf[0xfe] = '\n';
                                    rc_log_buf[0xff] = 0;
                                }
                                CamOsPrintString(rc_log_buf);
                            }
                            if ((((int)(seq_param->seq.frame_lv_advance_param.advance_options << 0x1e) < 0) && (6 < seq_param->seq.gop_param.intra_period)) && (sVar7 = SWFINT(seq_param->temp.rc_buf_model.bit_clip.period_inter_frame_left), sVar7 < 3))
                                iVar17 = 1;
                            iVar11 = pic_param->init_out.pic_qp;
                            iVar16 = seq_param->temp.rc_buf_model.pre_qp;
                            if (iVar17 < iVar11 - iVar16)
                            {
                            LAB_6002a06a:
                                pic_param->init_out.pic_qp = iVar16 + iVar17;
                            }
                            else if (iVar4 < iVar16 - iVar11)
                            {
                                iVar17 = -iVar4;
                                goto LAB_6002a06a;
                            }
                            if (is_intra == 0)
                            {
                                iVar17 = pic_param->init_out.pic_qp;
                                iVar4 = seq_param->temp.rc_buf_model.pre_qp;
                                if (iVar17 - iVar4 < 2)
                                {
                                    if (iVar4 - iVar17 < 2)
                                        goto LAB_6002a06e;
                                    iVar17 = 1;
                                }
                                else
                                    iVar17 = -1;
                            }
                            else
                            {
                            LAB_6002a06e:
                                iVar17 = 0;
                            }
                            seq_param->temp.rc_buf_model.qp_trend_limit = iVar17;
                            rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
                            if ((int)(rc_log_ctrl << 0x1b) < 0)
                            {
                                iVar17 = CamOsSnprintf(rc_log_buf,0x100,"->qp=%d pre_qp=%d trend_limit:%d\n", pic_param->init_out.pic_qp, seq_param->temp.rc_buf_model.pre_qp, seq_param->temp.rc_buf_model.qp_trend_limit);
                                if (0xff < iVar17)
                                {
                                    rc_log_buf[0xfe] = '\n';
                                    rc_log_buf[0xff] = 0;
                                }
                                CamOsPrintString(rc_log_buf);
                            }
                        }
                        else
                        {
                            iVar11 = pic_param->init_out.pic_qp;
                            iVar16 = seq_param->temp.rc_buf_model.pre_qp;
                            if (iVar11 - iVar16 <= iVar17)
                            {
                                if (iVar16 - iVar11 <= iVar4)
                                    goto LAB_60029d7e;
                                iVar17 = -iVar4;
                            }
                            pic_param->init_out.pic_qp = iVar16 + iVar17;
                        }
                    LAB_60029d7e:
                        if (((is_intra != 0) && (iVar17 = pic_param->init_in.ip_qp_delta, iVar17 != 0)) && ((seq_param->temp.seq_pos_param.curr_intraperiod_pos != 0 || (seq_param->temp.seq_pos_param.curr_idx_in_intraperiod != 0))))
                        {
                            iVar11 = pic_param->init_out.pic_qp;
                            iVar4 = seq_param->temp.rc_buf_model.pre_qp;
                            sVar7 = fw_util_abs(iVar17);
                            iVar17 = (iVar17 + iVar11) - iVar4;
                            sVar7 = fw_util_min_max(-sVar7,sVar7,iVar17);
                            pcVar1 = (char *)(pic_param->init_out.pic_qp - sVar7);
                            pic_param->init_out.pic_qp = (int)pcVar1;
                            rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
                            if ((int)(rc_log_ctrl << 0x1b) < 0)
                            {
                                iVar17 = CamOsSnprintf(rc_log_buf,0x100, "    %-24s: pre_qp=%d, i_deltaqp=%d, i_deltaqp_diff:%d -> qp=%d \n" ,"ss_rc_pic_init",seq_param->temp.rc_buf_model.pre_qp, iVar4 - iVar11,iVar17,(int)pcVar1);
                                if (0xff < iVar17)
                                {
                                    rc_log_buf[0xfe] = '\n';
                                    rc_log_buf[0xff] = 0;
                                }
                                CamOsPrintString(rc_log_buf);
                            }
                        }
                        iVar17 = pic_param->init_in.qp_offset;
                        if (iVar17 != 0)
                        {
                            iVar4 = pic_param->init_out.pic_qp + iVar17;
                            pic_param->init_out.pic_qp = iVar4;
                            rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
                            if ((int)(rc_log_ctrl << 0x1b) < 0)
                            {
                                iVar17 = CamOsSnprintf(rc_log_buf,0x100,"    %-24s: qp_offset:%d -> qp=%d \n", "ss_rc_pic_init",iVar17,iVar4);
                                if (0xff < iVar17)
                                {
                                    rc_log_buf[0xfe] = '\n';
                                    rc_log_buf[0xff] = 0;
                                }
                                CamOsPrintString(rc_log_buf);
                            }
                        }
                    }
                    uVar15 = pic_param->init_out.pic_qp;
                    if (uVar15 == org_qp)
                    {
                        bVar19 = 0;
                    }
                    else
                    {
                        if ((seq_param->seq.frame_lv_param.rc_mode == 0) && (uVar15 == local_278))
                        {
                            seq_param->temp.r_model_group.model_qp_offset = local_278 - org_qp;
                            bVar19 = 0;
                        }
                        else
                        {
                            FVar5 = rc_calc_bpp_from_qp(seq_param,seq_param->temp.r_model_group.curr_model, uVar15);
                            bVar19 = 1;
                            FVar6 = SWFINIT(seq_param->temp.frame_seq_param.num_pixel_in_pic,0);
                            FVar5 = SWFMUL(FVar5,FVar6);
                            pic_bit = SWFINT(FVar5);
                            seq_param->temp.r_model_group.model_qp_offset = 0;
                        }
                        rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
                        if ((int)(rc_log_ctrl << 0x1b) < 0)
                        {
                            iVar17 = CamOsSnprintf(rc_log_buf,0x100,"    %-24s: model_qp_offset:%d-%d=%d \n", "ss_rc_pic_init",pic_param->init_out.pic_qp,org_qp, seq_param->temp.r_model_group.model_qp_offset);
                            if (0xff < iVar17)
                            {
                                rc_log_buf[0xfe] = '\n';
                                rc_log_buf[0xff] = 0;
                            }
                            CamOsPrintString(rc_log_buf);
                        }
                    }
                    if ((((is_intra != 0) && (2 < seq_param->temp.seq_pos_param.curr_intraperiod_pos)) && (iVar17 = pic_param->init_in.pic_grad_ex, iVar17 < 0x1000)) && (iVar4 = seq_param->temp.rc_buf_model.pre_intra_Gmb, iVar4 < 0x1000))
                    {
                        iVar11 = iVar17 - iVar4;
                        iVar16 = pic_param->init_out.pic_qp;
                        FVar5 = SWFINIT(iVar4,0);
                        FVar6 = SWFINIT(3,-3);
                        FVar5 = SWFMUL(FVar5,FVar6);
                        sVar7 = SWFINT(FVar5);
                        if (iVar11 < 0)
                            iVar11 = iVar4 - iVar17;
                        if (iVar11 < sVar7)
                        {
                            iVar17 = seq_param->temp.rc_buf_model.pre_intra_bits;
                            if (iVar17 < pic_bit >> 1)
                            {
                                iVar16 = iVar16 + 1;
                            }
                            else if (pic_bit * 2 < iVar17)
                                iVar16 = iVar16 + -1;
                        }
                        if (pic_param->init_out.pic_qp != iVar16)
                        {
                            bVar19 = 1;
                            FVar5 = rc_calc_bpp_from_qp(seq_param,seq_param->temp.r_model_group.curr_model, iVar16);
                            FVar6 = SWFINIT(seq_param->temp.frame_seq_param.num_pixel_in_pic,0);
                            FVar5 = SWFMUL(FVar5,FVar6);
                            pic_bit = SWFINT(FVar5);
                        }
                    }
                    uVar15 = seq_param->seq.frame_lv_advance_param.max_frame_size_bit;
                    seq_param->temp.rc_buf_model.pre_intra_Gmb = pic_param->init_in.pic_grad_ex;
                    if (uVar15 == 0)
                    {
                        if (bVar19)
                            goto LAB_60029f68;
                    }
                    else
                    {
                        iVar14 = fw_util_min(uVar15,iVar14);
                    LAB_60029f68:
                        if ((0 < iVar14) && (iVar14 < pic_bit))
                        {
                            rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
                            if ((int)(rc_log_ctrl << 0x1a) < 0)
                            {
                                iVar17 = CamOsSnprintf(rc_log_buf,0x100,"    %-24s: pic_bit final clip %d => %d\n", "ss_rc_pic_init",pic_bit,iVar14);
                                if (0xff < iVar17)
                                {
                                    rc_log_buf[0xfe] = '\n';
                                    rc_log_buf[0xff] = 0;
                                }
                                CamOsPrintString(rc_log_buf);
                            }
                            pic_bit = iVar14;
                            if (seq_param->seq.frame_lv_advance_param.max_frame_size_bit != 0)
                            {
                                iVar14 = calc_pic_qp(seq_param,&pic_bit,&org_qp);
                                pic_param->init_out.pic_qp = iVar14;
                            }
                        }
                    }
                    sVar7 = fw_util_min_max(local_278,local_26c,pic_param->init_out.pic_qp);
                    pic_param->init_out.pic_qp = sVar7;
                    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
                    if ((int)(rc_log_ctrl << 0x1b) < 0)
                    {
                        iVar14 = CamOsSnprintf(rc_log_buf,0x100, "    %-24s: check !org_gp pic_bit=%d, qp=%d, org_qp=%d(offset=%d)\n" ,"ss_rc_pic_init",pic_bit,sVar7,org_qp,(int)((char *)seq_param->temp.r_model_group.model_qp_offset));
                        if (0xff < iVar14)
                        {
                            rc_log_buf[0xfe] = '\n';
                            rc_log_buf[0xff] = 0;
                        }
                        CamOsPrintString(rc_log_buf);
                    }
                    if ((is_intra != 0) && (0 < seq_param->temp.seq_pos_param.curr_intraperiod_pos))
                    {
                        uVar15 = seq_param->seq.frame_lv_param.bit_tolerance;
                        if (seq_param->seq.frame_lv_param.rc_mode == 3)
                        {
                            FVar5 = SWFINIT(100,0);
                            FVar5 = SWFSUB(FVar5,seq_param->temp.rc_buf_model.min_still_percent);
                            iVar17 = 0;
                            FVar5 = SWFMUL(seq_param->temp.rc_buf_model.bit_clip.scope_bit_left,FVar5);
                            FVar6 = SWFINIT(100,0);
                            FVar5 = SWFDIV(FVar5,FVar6);
                            sVar7 = SWFINT(FVar5);
                            iVar14 = sVar7 >> 0x1f;
                            FVar5 = SWFMUL(seq_param->temp.rc_buf_model.bit_clip.scope_bit_left, seq_param->temp.rc_buf_model.min_still_percent);
                            FVar6 = SWFINIT(100,0);
                            FVar5 = SWFDIV(FVar5,FVar6);
                            local_278 = SWFINT(FVar5);
                            local_274 = (int)local_278 >> 0x1f;
                        }
                        else
                        {
                            local_278 = SWFINT(seq_param->temp.rc_buf_model.bit_clip.scope_bit_left);
                            local_274 = (int)local_278 >> 0x1f;
                            iVar17 = 0;
                            if (seq_param->seq.frame_lv_param.rc_mode != 0)
                            {
                                if (local_27c < 0)
                                {
                                    iVar17 = 0;
                                }
                                else
                                {
                                    uVar12 = 100 - seq_param->seq.frame_lv_param.change_pos;
                                    lVar20 = (u64)uVar12 * (u64)local_278;
                                    lVar20 = ((s64)((((u64)(u32)(uVar12 * local_274 + (int)((u64)lVar20 >> 0x20)) << 32) | (u32)((int)lVar20))) / (s64)(100));
                                    iVar17 = (int)lVar20;
                                }
                            }
                            sVar7 = 0;
                            iVar14 = 0;
                        }
                        uVar12 = uVar15 + ((int)uVar15 >> 1);
                        if ((int)uVar12 < 0xf)
                            uVar12 = 0xf;
                        if (0x18 < (int)uVar12)
                            uVar12 = 0x19;
                        lVar20 = ((s64)((((u64)(u32)((int)((u64)uVar12 * (u64)local_278 >> 0x20 ) + local_278 * ((int)uVar12 >> 0x1f) + uVar12 * local_274) << 32) | (u32)((int)((u64)uVar12 * (u64)local_278)))) / (s64)(100));
                        sVar21 = fw_util_min_64b(lVar20 + (((u64)(u32)(iVar14) << 32) | (u32)(sVar7)),0x7fffffff);
                        local_27c = local_27c - iVar17;
                        if ((seq_param->seq.frame_lv_param.rc_mode != 2) || (seq_param->seq.frame_lv_param.avbr_bitrate_mode != 1))
                            local_27c = fw_util_abs(local_27c);
                        seq_param->temp.rc_unstable_flag = (u32)((int)sVar21 < local_27c);
                        rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
                        if ((int)(rc_log_ctrl << 0x1b) < 0)
                        {
                            pcVar1 = FCONVERTtoS(seq_param->temp.rc_buf_model.min_still_percent, seq_param->temp.sz_float[0]);
                            iVar14 = CamOsSnprintf(rc_log_buf, 0x100, "    %-24s: pre_scope_bit_left=%d, bits_off=%d, rc_stable_tolerance=%d, period_bits=%lld min_still_percent=%s period_stable_tolerance=%lld\n", "ss_rc_pic_init", local_27c, iVar17, (int)sVar21, (((u64)(u32)(local_274) << 32) | (u32)(local_278)), pcVar1, (((u64)(u32)(iVar14) << 32) | (u32)(sVar7)));
                            if (0xff < iVar14)
                            {
                                rc_log_buf[0xfe] = '\n';
                                rc_log_buf[0xff] = 0;
                            }
                            CamOsPrintString(rc_log_buf);
                        }
                    }
                    pic_param->init_out.ifbc_lv0_flag = seq_param->temp.rc_unstable_flag;
                    pic_param->init_out.hrd_buf_level = seq_param->temp.rc_buf_model.buf_level;
                    pic_param->init_out.hrd_buf_size = seq_param->temp.rc_buf_model.buf_size;
                    if (((is_intra == 0) && (seq_param->temp.seq_pos_param.curr_idx_in_intraperiod != 1)) && (iVar14 = get_and_update_bits_bumpy_model_status (seq_param,pic_param->init_in.md_percentage, seq_param->temp.iQP_model.curr_gradient_cond, pic_param->init_out.pic_qp), iVar14 != 0))
                    {
                        pic_param->init_out.hrd_buf_size = 0;
                        pic_param->init_out.hrd_buf_level = 0;
                    }
                    else if ((seq_param->seq.frame_lv_param.rc_mode == 2) && (seq_param->seq.frame_lv_param.avbr_bitrate_mode == 1))
                    {
                        pic_param->init_out.hrd_buf_level = seq_param->temp.rc_buf_model.buf_level / 5;
                        pic_param->init_out.hrd_buf_size = seq_param->temp.rc_buf_model.buf_size / 5;
                    }
                    if ((pic_param->init_out.ifbc_lv0_flag == 1) && ((seq_param->temp.seq_pos_param.curr_intraperiod_pos != 0 || (seq_param->temp.seq_pos_param.curr_idx_in_intraperiod != 0))))
                    {
                        FVar5 = SWFINIT(0xe8,-8);
                        iVar14 = FGT(FVar5,seq_param->temp.rc_buf_model.buffer_weight);
                        if (iVar14 != 0)
                        {
                            if (is_intra == 0)
                            {
                                iVar14 = 6;
                            }
                            else
                                iVar14 = 2;
                            sVar7 = fw_util_min(iVar14 * pic_bit,seq_param->temp.rc_buf_model.buf_size);
                            pic_param->init_out.hrd_buf_size = sVar7;
                            pic_param->init_out.hrd_buf_level = sVar7 >> 1;
                        }
                    }
                    uVar15 = seq_param->seq.frame_lv_advance_param.max_frame_size_bit;
                    if ((uVar15 != 0) && (((seq_param->temp.r_model_group.intra_model.model_stable == 0 || (seq_param->temp.rc_unstable_flag == 1)) || ((uVar15 << 3) / 10 <= (u32)pic_bit))) )
                    {
                        pic_param->init_out.ifbc_lv0_flag = 1;
                        pic_param->init_out.hrd_buf_size = pic_bit / 10;
                        pic_param->init_out.hrd_buf_level = pic_bit / 10 >> 1;
                    }
                    iVar14 = check_large_roi_area(seq_param,pic_param);
                    if (iVar14 != 0)
                        pic_param->init_out.ifbc_lv0_flag = 1;
                    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
                    if ((int)(rc_log_ctrl << 0x1b) < 0)
                    {
                        iVar14 = CamOsSnprintf(rc_log_buf,0x100, "    %-24s: ifbc_lv0_flag=(%d,%d)%d, rc_unstable_=%d opt=%d\n", "ss_rc_pic_init",pic_param->init_out.hrd_buf_size, pic_param->init_out.hrd_buf_level, pic_param->init_out.ifbc_lv0_flag, seq_param->temp.rc_unstable_flag, seq_param->seq.frame_lv_advance_param.advance_options);
                        if (0xff < iVar14)
                        {
                            rc_log_buf[0xfe] = '\n';
                            rc_log_buf[0xff] = 0;
                        }
                        CamOsPrintString(rc_log_buf);
                    }
                    iVar14 = seq_param->seq.frame_lv_param.rc_mode;
                    seq_param->temp.frame_seq_param.cur_alloc_pic_bits = pic_bit;
                    if ((iVar14 != 0) || (seq_param->temp.iQP_model.curr_gradient_cond != 0))
                        seq_param->temp.frame_seq_param.lambda_factor_offset = 0;
                    pic_param->init_out.pic_target_bit = pic_bit;
                    rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
                    if ((int)(rc_log_ctrl << 0x1b) < 0)
                    {
                        iVar14 = CamOsSnprintf(rc_log_buf,0x100, "    %-24s: final pic_bit=%d, qp=%d, lambda_cal_alg=%d\n", "ss_rc_pic_init",pic_bit,pic_param->init_out.pic_qp, seq_param->temp.rdq_model_group.cur_lambda_cal_alg);
                        if (0xff < iVar14)
                        {
                            rc_log_buf[0xfe] = '\n';
                            rc_log_buf[0xff] = 0;
                        }
                        CamOsPrintString(rc_log_buf);
                    }
                    if ((0x1f < pic_param->init_in.iso_level) && (iVar13 != 0))
                    {
                        iVar13 = io_param->scaling_list_mode;
                        if (iVar13 == 0)
                            iVar13 = 1;
                        io_param->scaling_list_mode = iVar13;
                    }
                    seq_param->seq.para_changed = 0;
                    if (is_intra != 0)
                    {
                        seq_param->temp.frame_seq_param.para_changed_in_period = 0;
                        iVar13 = rc_get_allow_hw_deflicker_flag(seq_param);
                        pic_param->init_out.allow_hw_deflicker_flag = iVar13;
                        FVar5 = SWFINIT(0,0);
                        seq_param->temp.frame_seq_param.period_md_percentage = FVar5;
                    }
                    if (pic_param->init_in.md_percentage < 0x51)
                    {
                        iVar13 = seq_param->temp.seq_pos_param.alpha_blend_indicate_pos;
                        if (seq_param->seq.gop_param.intra_period * 2 <= iVar13)
                            goto LAB_6002a4b4;
                        iVar13 = iVar13 + 1;
                    }
                    else
                        iVar13 = 1;
                    seq_param->temp.seq_pos_param.alpha_blend_indicate_pos = iVar13;
                LAB_6002a4b4:
                    sVar7 = pic_param->init_out.pic_qp;
                    seq_param->temp.rc_buf_model.pre_qp = sVar7;
                    FVar5 = SWFINIT(sVar7,0);
                    seq_param->temp.r_model_group.curr_qp = FVar5;
                    seq_param->temp.r_model_group.qp_lambda_offset = pic_param->init_out.pic_qp - org_qp;
                    seq_param->temp.rc_state = seq_param->temp.rc_state | 4;
                    return 0;
                }
            }
            else
                CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n", "pic_param->init_in.iso_level",uVar12,0,0x1000);
            pcVar1 = ">>>> %s exit abnormally\n";
            goto LAB_6002984c;
        }
        pcVar1 = ">>>> some init funcs not successfully run yet!\n";
    }
    CamOsPrintf(pcVar1,pic_param,io_param,uVar12);
    pcVar1 = "     %s exit abnormally\n";
LAB_6002984c:
    CamOsPrintf(pcVar1,"ss_rc_pic_init");
    return -1;
}

#define RC_IS_DEFLICKER_IP()                                                                                                         \
    (frame_lv_advance_param->deflicker_param.deflicker_mode                                                                          \
     && ((seq_param->temp.seq_pos_param.curr_intraperiod_pos > 0 && pic_param->init_in.frame_type == 1)                              \
         || seq_param->temp.seq_pos_param.curr_idx_in_intraperiod == 1))

void update_lambda_factor(seq_param_t *seq_param, int enc_pic_bits)
{
    frame_seq_param_t *       frame_seq              = &seq_param->temp.frame_seq_param;
    frame_lv_advance_param_t *frame_lv_advance_param = &seq_param->seq.frame_lv_advance_param;
    rc_buf_model_t *          rc_buf                 = &seq_param->temp.rc_buf_model;
    bits_deviate_model_t *    bits_deviate_model     = &seq_param->temp.bits_deviate_model;
    int                       bit_diff_thres;
    int                       lambda_factor;
    int                       penalty_factor = 0;
    if (seq_param->temp.iQP_model.curr_gradient_cond)
    {
        frame_seq->lambda_factor_offset = 0;
        reset_bits_deviate_model(seq_param);
    }
    else if (!seq_param->temp.r_model_group.curr_model->model_stable)
    {
        bits_deviate_model->model_unstable_cnt++;
        if (bits_deviate_model->model_unstable_cnt > 2)
            reset_bits_deviate_model(seq_param);
        RC_LOG_FUNC(seq_param, RC_LOG_PIC, "");
    }
    else
    {
        bits_deviate_model->model_unstable_cnt = 0;
        RC_LOG_FUNC(seq_param, RC_LOG_PIC, "");
        lambda_factor = frame_seq->lambda_factor_offset;
        if (lambda_factor == 0)
        {
            if (rc_buf->real_buf_level < 0 && (rc_buf->pre_qp == frame_lv_advance_param->min_qp || -rc_buf->real_buf_level > (rc_buf->buf_size - rc_buf->init_level) / 2))
            {
                FLOAT_T weight = SWFDIV(SWFINIT(fw_util_min_64b(((s64)rc_buf->real_buf_level * 10 - rc_buf->init_level) * 2 - rc_buf->buf_size, RC_S32_MAX), 0), SWFINIT(rc_buf->init_level - rc_buf->buf_size, 0));
                penalty_factor = rc_buf->underflow_num * 5 / seq_param->seq.gop_param.intra_period + 2;
                frame_seq->lambda_factor_offset = SWFINT(SWFMUL(weight, SWFINIT(10, 0))) + penalty_factor * 5;
            }
        }
        else
        {
            lambda_factor  = seq_param->seq.enc_advance_param.lambda_factor_p - lambda_factor;
            bit_diff_thres = frame_seq->cur_alloc_pic_bits * 3 / 10;
            if (frame_seq->cur_alloc_pic_bits > enc_pic_bits)
            {
                if (frame_seq->cur_alloc_pic_bits > enc_pic_bits + bit_diff_thres)
                {
                    if (bits_deviate_model->bits_deviate_cnt >= 0)
                    {
                        bits_deviate_model->bits_deviate_cnt++;
                        bits_deviate_model->alloc_bits += frame_seq->cur_alloc_pic_bits;
                        bits_deviate_model->enc_bits += enc_pic_bits;
                    }
                    else
                        bits_deviate_model->bits_deviate_cnt = 0;
                }
            }
            else if (frame_seq->cur_alloc_pic_bits < enc_pic_bits)
            {
                if (frame_seq->cur_alloc_pic_bits < enc_pic_bits - bit_diff_thres)
                {
                    if (bits_deviate_model->bits_deviate_cnt <= 0)
                    {
                        bits_deviate_model->bits_deviate_cnt--;
                        bits_deviate_model->alloc_bits += frame_seq->cur_alloc_pic_bits;
                        bits_deviate_model->enc_bits += enc_pic_bits;
                    }
                    else
                        bits_deviate_model->bits_deviate_cnt = 0;
                }
            }
            RC_LOG(seq_param, RC_LOG_PIC, "(%d,%d,%d,%d)", bits_deviate_model->bits_deviate_cnt, bits_deviate_model->alloc_bits, bits_deviate_model->enc_bits, bits_deviate_model->model_unstable_cnt);
            if (bits_deviate_model->bits_deviate_cnt > 2 || bits_deviate_model->bits_deviate_cnt < -2)
            {
                if (frame_seq->lambda_factor_offset == 0)
                {
                    lambda_factor = lambda_factor * bits_deviate_model->enc_bits / bits_deviate_model->alloc_bits;
                }
                else
                    lambda_factor -= bits_deviate_model->bits_deviate_cnt / 3 * 10;
                frame_seq->lambda_factor_offset      = seq_param->seq.enc_advance_param.lambda_factor_p - lambda_factor;
                bits_deviate_model->bits_deviate_cnt = 0;
                bits_deviate_model->alloc_bits       = 0;
                bits_deviate_model->enc_bits         = 0;
            }
            else if (bits_deviate_model->bits_deviate_cnt == 0)
            {
                bits_deviate_model->alloc_bits = 0;
                bits_deviate_model->enc_bits   = 0;
            }
        }
    }
    RC_LOG(seq_param, RC_LOG_PIC, "lambda_factor_offset=%d penalty=%d\n", frame_seq->lambda_factor_offset, penalty_factor);
}

int ss_rc_pic_end(seq_param_t *seq_param, pic_param_t *pic_param)
{
    char *pcVar1;
    FLOAT_T FVar2;
    FLOAT_T FVar3;
    FLOAT_T FVar4;
    FLOAT_T FVar5;
    u32 uVar6;
    FLOAT_T y;
    int iVar7;
    int sig;
    int v3;
    int iVar8;
    u32 v1;
    r_model_group_t *prVar9;
    r_model_t *prVar10;
    FLOAT_T avg_qp;
    char rc_log_buf[256];

    if (seq_param->seq.frame_lv_param.rc_mode == -1)
        return 0;
    if (seq_param == NULL)
    {
        pcVar1 = ">>>> seq_param cannot be NULL\n";
    }
    else
    {
        if ((seq_param->temp.rc_state & 7U) == 7)
        {
            v1 = pic_param->end_in.avg_qp_precision;
            iVar8 = seq_param->seq.enc_param.codec_type;
            if (v1 < 9)
            {
                iVar7 = 0;
            }
            else
            {
                CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n","avg_qp_precision",v1,0,8);
                iVar7 = -1;
            }
            sig = pic_param->end_in.avg_qp;
            v3 = 0x33 << (v1 & 0xff);
            if ((sig < 0) || (v3 < sig))
            {
                CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n","pic_param->end_in.avg_qp", sig,0,v3);
            }
            else if (iVar7 == 0)
            {
                prVar10 = seq_param->temp.r_model_group.curr_model;
                FVar2 = SWFINIT(sig,-v1);
                prVar9 = &seq_param->temp.r_model_group;
                FVar3 = SWFINIT(seq_param->temp.r_model_group.model_qp_offset,0);
                FVar2 = SWFSUB(FVar2,FVar3);
                if (v1 != 0)
                    pic_param->end_in.avg_qp = ((1 << ((v1 - 1) & 0xff)) + pic_param->end_in.avg_qp) >> (v1 & 0xff);
                rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
                if ((int)(rc_log_ctrl << 0x1e) < 0)
                {
                    pcVar1 = FCONVERTtoS(FVar2,seq_param->temp.sz_float[0]);
                    iVar7 = CamOsSnprintf(rc_log_buf, 0x100, "\n    %-24s: ..... avg_qp=%s(%d,%d) qp_bit=%d real_pic_bit=%d real_dist=%lld frm_skip_flag=%d skip=%d\n", "ss_rc_pic_end", pcVar1, pic_param->end_in.avg_qp, seq_param->temp.r_model_group.model_qp_offset, pic_param->end_in.qp_pic_bit, pic_param->end_in.real_pic_bit, pic_param->end_in.real_dist, pic_param->end_in.frm_skip_flag, pic_param->end_in.skip_rate);
                    if (0xff < iVar7)
                    {
                        rc_log_buf[0xfe] = '\n';
                        rc_log_buf[0xff] = 0;
                    }
                    CamOsPrintString(rc_log_buf);
                }
                FVar3 = FINIT_U64(pic_param->end_in.real_dist,0);
                FVar4 = SWFINIT(seq_param->temp.frame_seq_param.num_pixel_in_pic,0);
                FVar3 = SWFDIV(FVar3,FVar4);
                FVar4 = SWFINIT(pic_param->end_in.qp_pic_bit,0);
                FVar5 = SWFINIT(seq_param->temp.frame_seq_param.num_pixel_in_pic,0);
                FVar4 = SWFDIV(FVar4,FVar5);
                if (pic_param->end_in.frm_skip_flag == 0)
                {
                    if (iVar8 == 1)
                    {
                        iVar8 = 3;
                    }
                    else if (iVar8 == 2)
                    {
                        iVar8 = 4;
                    }
                    else
                    {
                        CamOsPrintf(">>>> %s unknow codec type\n","ss_rc_pic_end");
                        iVar8 = 0;
                    }
                    uVar6 = seq_param->seq.enc_param.pic_height;
                    iVar7 = ((seq_param->seq.enc_param.pic_width - 1) >> iVar8) + 1;
                    FVar5 = SWFINIT(pic_param->end_in.skip_rate,0);
                    y = SWFINIT(((uVar6 - 1) >> iVar8) * iVar7 + iVar7,0);
                    FVar5 = SWFDIV(FVar5,y);
                    update_rc_models(seq_param,FVar4,FVar3,FVar2,pic_param->end_in.pic_grad_curr,FVar5);
                }
                update_rc_buf(seq_param,pic_param->end_in.real_pic_bit, &pic_param->end_out.filter_bytes_size);
                if ((seq_param->seq.frame_lv_param.rc_mode == 0) && (prVar9 != (r_model_group_t *)seq_param->temp.r_model_group.curr_model))
                    update_lambda_factor(seq_param,pic_param->end_in.real_pic_bit);
                if ((r_model_group_t *)prVar10 == prVar9)
                {
                    if (seq_param->temp.r_model_group.intra_model.model_stable != 0)
                        update_deflicker_i_r_model_stable_flag(seq_param,pic_param);
                    seq_param->temp.rc_buf_model.bit_clip.scope_i_bits = pic_param->end_in.real_pic_bit;
                }
                else
                    seq_param->temp.rc_buf_model.bit_clip.scope_p_bits = pic_param->end_in.real_pic_bit;
                update_rc_clip(seq_param,pic_param->end_in.real_pic_bit);
                if ((r_model_group_t *)prVar10 == prVar9)
                    seq_param->temp.rc_buf_model.pre_intra_bits = pic_param->end_in.real_pic_bit;
                if (seq_param->seq.frame_lv_param.rc_mode == 3)
                    ss_rc_cvbr_pic_end(seq_param,pic_param);
                update_bits_bumpy_model(seq_param,pic_param->end_in.real_pic_bit);
                uVar6 = seq_param->temp.seq_pos_param.frame_num;
                seq_param->temp.seq_pos_param.frame_num = uVar6 + 1;
                rc_log_ctrl = seq_param->seq.rc_ctrl.rc_log_ctrl;
                if ((int)(rc_log_ctrl << 0x1e) < 0)
                {
                    iVar8 = CamOsSnprintf(rc_log_buf,0x100,"[%d] pic end\n",uVar6);
                    if (0xff < iVar8)
                    {
                        rc_log_buf[0xfe] = '\n';
                        rc_log_buf[0xff] = 0;
                    }
                    CamOsPrintString(rc_log_buf);
                }
                seq_param->temp.rc_state = seq_param->temp.rc_state & 0xfffffffb;
                return 0;
            }
            pcVar1 = ">>>> %s exit abnormally\n";
            goto LAB_6002acf6;
        }
        pcVar1 = ">>>> some init funcs not successfully run yet!\n";
    }
    CamOsPrintf(pcVar1);
    pcVar1 = "     %s exit abnormally\n";
LAB_6002acf6:
    CamOsPrintf(pcVar1,"ss_rc_pic_end");
    return -1;
}

int ss_rc_calc_fixPt_lambda_from_qp(seq_param_t *seq_param, int is_intra, int qp, int *p_lambda_precision_bits, int low_precision)
{
    int iVar1;
    FLOAT_T FVar2;
    s32 sVar3;
    u32 uVar4;
    u32 uVar5;
    int iVar6;
    int default_lambda_factor_i[3];
    int default_lambda_factor_p[3];

    default_lambda_factor_i[0] = 0x2a;
    default_lambda_factor_i[1] = 0x34;
    default_lambda_factor_i[2] = 0x19;
    default_lambda_factor_p[0] = 0x48;
    default_lambda_factor_p[1] = 0x54;
    default_lambda_factor_p[2] = 0x3c;
    *p_lambda_precision_bits = 10;
    if (seq_param == NULL)
    {
        uVar4 = 0xffffffff;
    }
    else
    {
        iVar6 = seq_param->seq.enc_param.codec_type;
        iVar1 = use_lambda_from_model(seq_param,is_intra);
        if (iVar1 != 0)
        {
            FVar2 = SWFINIT(qp,0);
            FVar2 = rc_get_lambda(seq_param,FVar2,*p_lambda_precision_bits,low_precision);
            sVar3 = SWFINT(FVar2);
            return sVar3;
        }
        if (is_intra == 0)
        {
            uVar5 = seq_param->seq.enc_advance_param.lambda_factor_p;
            if (uVar5 == 0)
                uVar5 = default_lambda_factor_p[iVar6];
        }
        else
        {
            uVar5 = seq_param->seq.enc_advance_param.lambda_factor_i;
            if (uVar5 == 0)
                uVar5 = default_lambda_factor_i[iVar6];
        }
        sVar3 = fw_util_min_max(1,100,uVar5 - seq_param->temp.frame_seq_param.lambda_factor_offset);
        uVar4 = (lambda_pow2_lut_10bit[qp] * sVar3) / 100;
    }
    return uVar4;
}

int ss_rc_get_hevc_lambda_setting(seq_param_t *seq_param, int is_intra, int qp, int chromaWeight_percent, int chroma_qp_offset, lambda_param_t *lambda_param)
{
    u16 uVar1;
    u16 uVar2;
    u16 uVar3;
    char *pcVar4;
    int iVar5;
    FLOAT_T FVar6;
    FLOAT_T FVar7;
    FLOAT_T FVar8;
    FLOAT_T FVar9;
    FLOAT_T FVar10;
    s32 sVar11;
    int iVar12;
    u32 uVar13;
    int exp;
    int iVar14;
    u16 uVar15;
    int lambda_bits;
    FLOAT_T dLambda;
    FLOAT_T weight[1];

    if (seq_param == NULL)
    {
        CamOsPrintf(">>>> seq_param cannot be NULL\n");
        pcVar4 = "     %s exit abnormally\n";
    }
    else
    {
        if ((u32)is_intra < 2)
        {
            iVar12 = 0;
        }
        else
        {
            CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n","is_intra",is_intra,0,1);
            iVar12 = -1;
        }
        if (0x33 < (u32)qp)
        {
            CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n","qp",qp,0,0x33);
            iVar12 = -1;
        }
        if (400 < (u32)chromaWeight_percent)
        {
            CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n","chromaWeight_percent", chromaWeight_percent,0,400);
            iVar12 = -1;
        }
        if (chroma_qp_offset + 0xcU < 0x19)
        {
            if (iVar12 == 0)
            {
                weight[0] = SWFINIT(1,0);
                iVar5 = ss_rc_calc_fixPt_lambda_from_qp(seq_param,is_intra,qp,&lambda_bits,0);
                iVar14 = qp >> 0x1f;
                FVar6 = SWFINIT(iVar5,0);
                FVar7 = SWFINIT(1,lambda_bits);
                dLambda = SWFDIV(FVar6,FVar7);
                FVar6 = SWFINIT(0xd,0);
                FVar7 = SWFINIT(10,0);
                FVar6 = SWFDIV(FVar6,FVar7);
                iVar12 = qp / 0xc + iVar14;
                exp = (iVar14 - iVar12) + 6;
                iVar12 = (iVar12 - iVar14) + 0xf;
                if (0 < chromaWeight_percent)
                {
                    FVar7 = SWFINIT(chromaWeight_percent,0);
                    FVar8 = SWFINIT(100,0);
                    FVar7 = SWFDIV(FVar7,FVar8);
                    FVar6 = SWFMUL(FVar6,FVar7);
                    uVar13 = (qp + chroma_qp_offset) & ~((qp + chroma_qp_offset) >> 0x1f);
                    if ((int)uVar13 > 57)
                        uVar13 = 57;
                    FVar7 = SWFINIT(qp - (u32)g_aucChromaScale[uVar13],0);
                    FVar8 = SWFINIT(3,0);
                    FVar7 = SWFDIV(FVar7,FVar8);
                    FVar7 = SWFPOW2_wPrecision(FVar7,5);
                    weight[0] = SWFMUL(FVar7,FVar6);
                }
                FVar6 = dLambda;
                FVar7 = SWFDIV(dLambda,weight[0]);
                FVar8 = SWFINIT(1,iVar12);
                FVar8 = SWFDIV(FVar8,FVar6);
                FVar9 = SWFINIT(1,-1);
                FVar8 = SWFADD(FVar8,FVar9);
                FVar9 = SWFINIT(1,iVar12);
                FVar9 = SWFDIV(FVar9,FVar7);
                FVar10 = SWFINIT(1,-1);
                FVar9 = SWFADD(FVar9,FVar10);
                FVar10 = SWFINIT(1,exp);
                FVar6 = SWFMUL(FVar6,FVar10);
                FVar10 = SWFINIT(0,-1);
                SWFADD(FVar6,FVar10);
                FVar6 = SWFINIT(1,exp);
                FVar6 = SWFMUL(FVar7,FVar6);
                FVar7 = SWFINIT(0,-1);
                FVar6 = SWFADD(FVar6,FVar7);
                iVar5 = ((1 << (((lambda_bits - exp) - 1U) & 0xff)) + iVar5) >> ((lambda_bits - exp) & 0xffU);
                if (iVar5 < 0x10000)
                {
                    uVar15 = (u16)iVar5 & ~(u16)(iVar5 >> 0x1f);
                }
                else
                    uVar15 = 0xffff;
                sVar11 = SWFINT(FVar6);
                if (sVar11 < 0x10000)
                {
                    sVar11 = SWFINT(FVar6);
                    if (sVar11 < 1)
                    {
                        uVar2 = 0;
                    }
                    else
                    {
                        sVar11 = SWFINT(FVar6);
                        uVar2 = (u16)sVar11;
                    }
                }
                else
                    uVar2 = 0xffff;
                FVar6 = SWFINIT(1,10);
                FVar6 = SWFMUL(weight[0],FVar6);
                FVar7 = SWFINIT(0,-1);
                FVar6 = SWFADD(FVar6,FVar7);
                sVar11 = SWFINT(FVar6);
                if (sVar11 < 0x10000)
                {
                    sVar11 = SWFINT(FVar6);
                    if (sVar11 < 1)
                    {
                        uVar3 = 0;
                    }
                    else
                    {
                        sVar11 = SWFINT(FVar6);
                        uVar3 = (u16)sVar11;
                    }
                }
                else
                    uVar3 = 0xffff;
                FVar6 = SWFSQRT(dLambda);
                FVar7 = SWFINIT(1,exp);
                FVar6 = SWFMUL(FVar6,FVar7);
                FVar7 = SWFINIT(1,-1);
                FVar6 = SWFADD(FVar6,FVar7);
                sVar11 = SWFINT(FVar6);
                uVar1 = (u16)exp;
                lambda_param->fullrdo_lambda = uVar15;
                lambda_param->fastrdo_lambda_shift = uVar1;
                lambda_param->fastrdo_lambda = uVar15 << 1;
                lambda_param->fullrdo_lambda_shift = uVar1;
                lambda_param->me_lambda_shift = uVar1;
                lambda_param->sao_lambda_y = uVar15;
                lambda_param->sao_lambda_uv = uVar2;
                lambda_param->sao_lambda_shift = uVar1;
                lambda_param->me_lambda = (u16)sVar11;
                sVar11 = SWFINT(FVar8);
                if (sVar11 < 0x10000)
                {
                    sVar11 = SWFINT(FVar8);
                    if (sVar11 < 1)
                    {
                        uVar2 = 0;
                    }
                    else
                    {
                        sVar11 = SWFINT(FVar8);
                        uVar2 = (u16)sVar11;
                    }
                }
                else
                    uVar2 = 0xffff;
                lambda_param->sao_lambda_recip_y = uVar2;
                sVar11 = SWFINT(FVar9);
                if (sVar11 < 0x10000)
                {
                    sVar11 = SWFINT(FVar9);
                    if (sVar11 < 1)
                    {
                        uVar2 = 0;
                    }
                    else
                    {
                        sVar11 = SWFINT(FVar9);
                        uVar2 = (u16)sVar11;
                    }
                }
                else
                    uVar2 = 0xffff;
                lambda_param->sao_lambda_recip_uv = uVar2;
                lambda_param->sao_lambda_recip_shift = (u16)iVar12;
                lambda_param->luma_weight = 0x400;
                lambda_param->chroma_lambda_shift = 0;
                lambda_param->chroma_weight = uVar3;
                return 0;
            }
        }
        else
            CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n","chroma_qp_offset", chroma_qp_offset,-0xc,0xc);
        pcVar4 = ">>>> %s exit abnormally\n";
    }
    CamOsPrintf(pcVar4,"ss_rc_get_hevc_lambda_setting");
    return -1;
}

int ss_rc_get_avc_lambda_setting(seq_param_t *seq_param, int is_intra, int qp, int chromaWeight_percent, int chroma_qp_offset, lambda_param_t *lambda_param)
{
    u16 uVar1;
    u16 uVar2;
    int sig;
    char *pcVar3;
    FLOAT_T FVar4;
    FLOAT_T FVar5;
    FLOAT_T FVar6;
    s32 sVar7;
    int iVar8;
    int iVar9;
    u32 uVar10;
    int lambda_bits;
    FLOAT_T lambda_md;
    FLOAT_T chroma_weight;

    if (seq_param == NULL)
    {
        CamOsPrintf(">>>> seq_param cannot be NULL\n");
        pcVar3 = "     %s exit abnormally\n";
    }
    else
    {
        if ((u32)is_intra < 2)
        {
            iVar9 = 0;
        }
        else
        {
            CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n","is_intra",is_intra,0,1);
            iVar9 = -1;
        }
        if (0x33 < (u32)qp)
        {
            CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n","qp",qp,0,0x33);
            iVar9 = -1;
        }
        if (400 < (u32)chromaWeight_percent)
        {
            CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n","chromaWeight_percent", chromaWeight_percent,0,400);
            iVar9 = -1;
        }
        if (chroma_qp_offset + 0xcU < 0x19)
        {
            if (iVar9 == 0)
            {
                FVar4 = SWFINIT(1,0);
                chroma_weight = SWFINIT(1,0);
                iVar9 = ss_rc_calc_fixPt_lambda_from_qp(seq_param,is_intra,qp,&lambda_bits,0);
                if (0 < chromaWeight_percent)
                {
                    FVar5 = SWFINIT(chromaWeight_percent,0);
                    FVar6 = SWFINIT(100,0);
                    FVar5 = SWFDIV(FVar5,FVar6);
                    FVar4 = SWFMUL(FVar4,FVar5);
                    uVar10 = (qp + chroma_qp_offset) & ~((qp + chroma_qp_offset) >> 0x1f);
                    if ((int)uVar10 > 51)
                        uVar10 = 51;
                    FVar5 = SWFINIT(qp - (u32)g_aucChromaScale[uVar10],0);
                    FVar6 = SWFINIT(3,0);
                    FVar5 = SWFDIV(FVar5,FVar6);
                    FVar5 = SWFPOW2_wPrecision(FVar5,5);
                    chroma_weight = SWFMUL(FVar5,FVar4);
                }
                sig = (iVar9 * 0x5f + 0x32) / 100;
                FVar4 = SWFINIT(sig,0);
                FVar5 = SWFINIT(1,lambda_bits);
                lambda_md = SWFDIV(FVar4,FVar5);
                iVar9 = qp * 0x2b >> 9;
                iVar8 = lambda_bits + iVar9;
                iVar9 = 7 - iVar9;
                uVar2 = (u16)((sig + (1 << ((iVar8 - 8U) & 0xff))) >> ((iVar8 - 7U) & 0xff));
                FVar4 = SWFINIT(1,iVar9);
                FVar5 = SWFSQRT(lambda_md);
                FVar4 = SWFMUL(FVar4,FVar5);
                FVar5 = SWFINIT(1,-1);
                FVar4 = SWFADD(FVar4,FVar5);
                sVar7 = SWFINT(FVar4);
                CamOsMemset(lambda_param,0,0x1e);
                uVar1 = (u16)iVar9;
                lambda_param->luma_weight = 0x400;
                lambda_param->fastrdo_lambda_shift = uVar1;
                lambda_param->fullrdo_lambda_shift = uVar1;
                lambda_param->me_lambda_shift = uVar1;
                lambda_param->fastrdo_lambda = uVar2;
                lambda_param->fullrdo_lambda = uVar2;
                lambda_param->me_lambda = (u16)sVar7;
                FVar4 = SWFINIT(1,10);
                FVar4 = SWFMUL(FVar4,chroma_weight);
                sVar7 = SWFINT(FVar4);
                lambda_param->chroma_lambda_shift = 6;
                lambda_param->chroma_weight = (u16)sVar7;
                return 0;
            }
        }
        else
            CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n","chroma_qp_offset", chroma_qp_offset,-0xc,0xc);
        pcVar3 = ">>>> %s exit abnormally\n";
    }
    CamOsPrintf(pcVar3,"ss_rc_get_avc_lambda_setting");
    return -1;
}

int ss_rc_get_av1_lambda_setting(seq_param_t *seq_param, int is_intra, int qp, int chromaWeight_percent, lambda_param_t *lambda_param)
{
    u32 uVar1;
    u16 uVar2;
    u16 uVar3;
    char *p0;
    FLOAT_T FVar4;
    FLOAT_T FVar5;
    FLOAT_T y;
    s32 sVar6;
    int iVar7;
    int iVar8;
    int lambda_bits;
    FLOAT_T dLambda;
    FLOAT_T weight[1];

    if (seq_param == NULL)
    {
        CamOsPrintf(">>>> seq_param cannot be NULL\n");
        p0 = "     %s exit abnormally\n";
    }
    else
    {
        if ((u32)is_intra < 2)
        {
            iVar7 = 0;
        }
        else
        {
            CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n","is_intra",is_intra,0,1);
            iVar7 = -1;
        }
        if (0x33 < (u32)qp)
        {
            CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n","qp",qp,0,0x33);
            iVar7 = -1;
        }
        if ((u32)chromaWeight_percent < 0x191)
        {
            if (iVar7 == 0)
            {
                weight[0] = SWFINIT(1,0);
                iVar7 = ss_rc_calc_fixPt_lambda_from_qp(seq_param,is_intra,qp,&lambda_bits,0);
                FVar4 = SWFINIT(iVar7,0);
                FVar5 = SWFINIT(1,lambda_bits);
                dLambda = SWFDIV(FVar4,FVar5);
                FVar4 = SWFINIT(0xd,0);
                FVar5 = SWFINIT(10,0);
                FVar4 = SWFDIV(FVar4,FVar5);
                iVar8 = 6 - qp / 0xc;
                if (chromaWeight_percent != 0)
                {
                    FVar5 = SWFINIT(chromaWeight_percent,0);
                    y = SWFINIT(100,0);
                    FVar5 = SWFDIV(FVar5,y);
                    weight[0] = SWFMUL(FVar4,FVar5);
                }
                FVar4 = SWFINIT(1,10);
                FVar4 = SWFMUL(weight[0],FVar4);
                FVar5 = SWFINIT(0,-1);
                FVar4 = SWFADD(FVar4,FVar5);
                sVar6 = SWFINT(FVar4);
                if (sVar6 < 0x10000)
                {
                    sVar6 = SWFINT(FVar4);
                    if (sVar6 < 1)
                    {
                        uVar3 = 0;
                    }
                    else
                    {
                        sVar6 = SWFINT(FVar4);
                        uVar3 = (u16)sVar6;
                    }
                }
                else
                    uVar3 = 0xffff;
                FVar4 = SWFSQRT(dLambda);
                uVar2 = (u16)iVar8;
                FVar5 = SWFINIT(1,iVar8);
                FVar4 = SWFMUL(FVar4,FVar5);
                FVar5 = SWFINIT(1,-1);
                FVar4 = SWFADD(FVar4,FVar5);
                sVar6 = SWFINT(FVar4);
                iVar8 = qp / 0xc + lambda_bits;
                CamOsMemset(lambda_param,0,0x1e);
                lambda_param->fastrdo_lambda_shift = uVar2;
                lambda_param->fullrdo_lambda_shift = uVar2;
                iVar7 = ((1 << ((iVar8 - 7U) & 0xff)) + iVar7) >> ((iVar8 - 6U) & 0xff);
                lambda_param->me_lambda = (u16)sVar6;
                uVar1 = ((int)(iVar7) < 0 ? 0 : (int)(iVar7) > 0xffff ? 0xffff : (int)(iVar7));
                lambda_param->me_lambda_shift = uVar2;
                lambda_param->chroma_lambda_shift = 0;
                lambda_param->chroma_weight = uVar3;
                lambda_param->fastrdo_lambda = (u16)uVar1;
                lambda_param->fullrdo_lambda = (u16)uVar1;
                lambda_param->luma_weight = 0x400;
                return 0;
            }
        }
        else
            CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n","chromaWeight_percent", chromaWeight_percent,0,400);
        p0 = ">>>> %s exit abnormally\n";
    }
    CamOsPrintf(p0,"ss_rc_get_av1_lambda_setting");
    return -1;
}

int ss_rc_get_bpp_lut(seq_param_t *seq_param, int is_intra, int pic_qp, int ctu_pic_min_qp, int ctu_pic_max_qp, u16 *bpp_LUT, int *bpp_shift)
{
    u32     bpp_32b;
    int     min_qp;
    int     max_qp;
    int     i;
    int     qp;
    int     shift;
    int     msb;
    FLOAT_T bpp;
    int     ret = 0;

    CHECK_SEQ_PARAM_NULL();
    CHECK_RC_STATE(RC_STATE_RC_INITED | RC_STATE_SEQ_INITED);
    CHECK_RANGE(is_intra, 0, 0x1);
    CHECK_RANGE(pic_qp, 0, 51);
    CHECK_RET();

    min_qp  = pic_qp - 15 > ctu_pic_min_qp ? pic_qp - 15 : ctu_pic_min_qp;
    max_qp  = pic_qp + 15 < ctu_pic_max_qp ? pic_qp + 15 : ctu_pic_max_qp;
    bpp     = rc_calc_bpp_from_qp(seq_param, seq_param->temp.r_model_group.curr_model, min_qp);
    shift   = bpp.exp + 16;
    bpp_32b = shift >= 0 ? bpp.sig << shift : bpp.sig >> fw_util_abs(shift);
    msb     = bpp_32b >= 0x10000 ? fw_util_msb(16, bpp_32b >> 16) + 1 : 0;

    *bpp_shift = 16 - msb;
    for (qp = min_qp, i = 0; qp <= max_qp; qp++, i++)
    {
        bpp        = rc_calc_bpp_from_qp(seq_param, seq_param->temp.r_model_group.curr_model, qp);
        shift      = *bpp_shift + bpp.exp;
        bpp_LUT[i] = shift >= 0 ? bpp.sig << shift : bpp.sig >> fw_util_abs(shift);
    }
    if (max_qp - min_qp + 1 < 31)
    {
        bpp_LUT[max_qp - min_qp + 1] = 0;
    }

    return 0;
}

int ss_rc_get_lambda_lut(seq_param_t *seq_param, int is_intra, int pic_qp, int cu_inc_deltaQp, int cu_dec_deltaQp, u16 *lambda_LUT)
{
    char *p0;
    int iVar1;
    u32 uVar2;
    int iVar3;
    u32 uVar4;
    u16 uVar5;
    u32 uVar6;
    u32 uVar7;
    u32 v1;
    u32 v1_00;
    int iVar8;
    u32 qp;
    int lambda_bits;

    if (seq_param == NULL)
    {
        CamOsPrintf(">>>> seq_param cannot be NULL\n");
        p0 = "     %s exit abnormally\n";
    }
    else
    {
        if (is_intra == 0)
        {
            uVar4 = seq_param->seq.frame_lv_advance_param.min_qp;
            uVar2 = seq_param->seq.frame_lv_advance_param.max_qp;
        }
        else
        {
            uVar4 = seq_param->seq.frame_lv_advance_param.min_i_qp;
            uVar2 = seq_param->seq.frame_lv_advance_param.max_i_qp;
        }
        iVar1 = pic_qp + cu_inc_deltaQp;
        iVar8 = seq_param->seq.enc_param.codec_type;
        if ((int)uVar2 < iVar1)
            cu_inc_deltaQp = uVar2 - pic_qp;
        iVar3 = cu_dec_deltaQp + uVar4;
        if ((int)uVar2 < iVar1)
            cu_inc_deltaQp = cu_inc_deltaQp & ~(cu_inc_deltaQp >> 0x1f);
        if (pic_qp < iVar3)
            cu_dec_deltaQp = pic_qp - uVar4;
        if (pic_qp < iVar3)
            cu_dec_deltaQp = cu_dec_deltaQp & ~(cu_dec_deltaQp >> 0x1f);
        v1_00 = pic_qp - cu_dec_deltaQp;
        if (pic_qp - cu_dec_deltaQp < (int)(pic_qp - 0xfU))
            v1_00 = pic_qp - 0xfU;
        v1 = cu_inc_deltaQp + pic_qp;
        if ((int)(pic_qp + 0xfU) <= cu_inc_deltaQp + pic_qp)
            v1 = pic_qp + 0xfU;
        if ((u32)is_intra < 2)
        {
            iVar1 = 0;
        }
        else
        {
            CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n","is_intra",is_intra,0,1);
            iVar1 = -1;
        }
        if (0x33 < v1_00)
        {
            CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n","min_qp",v1_00,0,0x33);
            iVar1 = -1;
        }
        if (v1 < 0x34)
        {
            if ((int)v1 < (int)v1_00)
                goto LAB_6002ba68;
            if (iVar1 == 0)
            {
                qp = 0;
                do
                {
                    if ((int)qp < (int)v1_00)
                    {
                        iVar1 = 1;
                    }
                    else if ((int)v1 < (int)qp)
                    {
                        iVar1 = 1;
                    }
                    else
                        iVar1 = 0;
                    iVar1 = ss_rc_calc_fixPt_lambda_from_qp(seq_param,is_intra,qp,&lambda_bits,iVar1);
                    if ((iVar8 == 1) || (iVar8 != 2))
                    {
                        iVar3 = lambda_bits + qp / 0xc;
                        uVar6 = iVar1 + (1 << ((iVar3 - 7U) & 0xff));
                        uVar7 = iVar3 - 6;
                    }
                    else
                    {
                        iVar3 = lambda_bits + ((int)(qp * 0x2b) >> 9);
                        uVar7 = iVar3 - 7;
                        uVar6 = (1 << ((iVar3 - 8U) & 0xff)) + (iVar1 * 0x5f + 0x32U) / 100;
                    }
                    uVar6 = uVar6 >> (uVar7 & 0xff);
                    if ((int)uVar6 < 0x10000)
                    {
                        uVar5 = (u16)uVar6 & ~(u16)((int)uVar6 >> 0x1f);
                    }
                    else
                        uVar5 = 0xffff;
                    lambda_LUT[qp] = uVar5;
                    qp = qp + 1;
                } while (qp != 0x34);
                iVar1 = 0;
                goto LAB_6002b9ce;
            }
        }
        else
        {
            CamOsPrintf("ERROR: %s invalid(=%d, but should be in [%d,%d])\n","max_qp",v1,0,0x33);
            if ((int)v1 < (int)v1_00)
            {
            LAB_6002ba68:
                CamOsPrintf("ERROR: %s(%d) shouold be < %s(%d)\n","min_qp",v1_00,"max_qp",v1);
            }
        }
        p0 = ">>>> %s exit abnormally\n";
    }
    CamOsPrintf(p0,"ss_rc_get_lambda_lut");
    iVar1 = -1;
LAB_6002b9ce:
    return iVar1;
}

#define FLOAT_ROUND_FIX(x) SWFADD(x, SWFINIT(0, -1))
#define FLOAT_ROUND(x)     SWFADD(x, SWFINIT(1, -1))

int ss_rc_get_pic_bits_from_qp(seq_param_t *seq_param, int qp)
{
    FLOAT_T bpp = rc_calc_bpp_from_qp(seq_param, seq_param->temp.r_model_group.curr_model, qp);

    return SWFINT(SWFMUL(bpp, SWFINIT(seq_param->temp.frame_seq_param.num_pixel_in_pic, 0)));
}
