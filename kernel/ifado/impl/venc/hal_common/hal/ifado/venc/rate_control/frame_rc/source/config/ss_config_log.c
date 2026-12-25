#include "ss_config_log.h"
#include "../../../source/frame_rc/bw/ss_calc_bw.h"
#include "../../../source/frame_rc/deflicker/ss_deflicker_calc.h"
#include "../../../source/frame_rc/defloat/ss_defloat_param.h"
#include "cam_os_wrapper.h"

#define VEN_ALG_TAG "2.9.2-20250208"

#define CFG_LINE_SIZE          128

static void hevccfg2hwreg(ST_HalVencHwReg *hw_reg, seq_reg_t *seq_reg)
{
    reg_reg_hevc *reg = &hw_reg->stRegHevc;
    hevc_param_t *cfg = &seq_reg->hevc_param;

    reg->reg_hevc_transform_skip_en           = cfg->reg_hevc_transform_skip_en;
    reg->reg_hevc_intra_dm_en                 = cfg->reg_hevc_intra_dm_en;
    reg->reg_hevc_strong_filter_en            = cfg->reg_hevc_strong_filter_en;
    reg->reg_hevc_sao_en                      = cfg->reg_hevc_sao_en;
    reg->reg_hevc_sao_offset_max              = cfg->reg_hevc_sao_offset_max;
    reg->reg_hevc_force_sao_skip_en           = cfg->reg_hevc_force_sao_skip_en;
    reg->reg_hevc_skip_blk_sao_en             = cfg->reg_hevc_skip_blk_sao_en;
    reg->reg_hevc_skip_sao_grad_thr           = cfg->reg_hevc_skip_sao_grad_thr;
    reg->reg_hevc_dbf_beta_div2               = cfg->reg_hevc_dbf_beta_div2;
    reg->reg_hevc_dbf_tc_div2                 = cfg->reg_hevc_dbf_tc_div2;
    reg->reg_hevc_dbf_en                      = cfg->reg_hevc_dbf_en;
    reg->reg_hevc_lf_across_tile_en           = cfg->reg_hevc_lf_across_tile_en;
    reg->reg_hevc_lf_across_slice_en          = cfg->reg_hevc_lf_across_slice_en;
    reg->reg_hevc_split_use_around_info_en    = cfg->reg_hevc_split_use_around_info_en;
    reg->reg_hevc_zero_residual_candidate_en  = cfg->reg_hevc_zero_residual_candidate_en;
    reg->reg_hevc_prior_dc_planar_by_grad_en  = cfg->reg_hevc_prior_dc_planar_by_grad_en;
    reg->reg_hevc_dc_planar_grad_thr_min      = cfg->reg_hevc_dc_planar_grad_thr_min;
    reg->reg_hevc_dc_planar_grad_thr_max      = cfg->reg_hevc_dc_planar_grad_thr_max;
}

static void avccfg2hwreg(ST_HalVencHwReg *hw_reg, seq_reg_t *seq_reg)
{
    reg_reg_avc *reg = &hw_reg->stRegAvc;
    avc_param_t *cfg = &seq_reg->avc_param;

    reg->reg_avc_dbf_beta_div2  = cfg->reg_avc_dbf_beta_div2;
    reg->reg_avc_dbf_alpha_div2 = cfg->reg_avc_dbf_alpha_div2;
    reg->reg_avc_dbf_idc        = cfg->reg_avc_dbf_idc;
}

static void config_update_search_range(int is_intra, seq_param_t *seq_param, ST_HalVencHwReg *hw_reg, seq_reg_param_t *seq_reg_param)
{
    reg_reg_ven0 * reg         = &hw_reg->stRegVen0;
    seq_reg_cfg_t *seq_reg_cfg = &seq_reg_param->seq_reg_cfg;

    if (is_intra)
    {
        reg->reg_ven_search_range_w = 96;
        reg->reg_ven_search_range_h = 0;
    }
    else
    {
        reg->reg_ven_search_range_w = seq_reg_cfg->seq_search_range_w;
        reg->reg_ven_search_range_h = seq_reg_cfg->seq_search_range_h;
    }
    reg->reg_ven_dsr_scale_en = seq_param->seq.enc_param.pic_width > 512 ? seq_reg_cfg->seq_dsr_scale_en : 0;
    if (!reg->reg_ven_dsr_scale_en && reg->reg_ven_search_range_w > 96)
    {
        reg->reg_ven_search_range_w = 96;
    }
}

static void config_update_semi_grad_thr(seq_param_t *seq_param, ST_HalVencHwReg *hw_reg)
{
    reg_reg_ven0 *reg = &hw_reg->stRegVen0;

    if (reg->reg_ven_dynamic_semiscal_enable && seq_param->temp.reg_ven_rc_pic_grad_ex && seq_param->temp.codec_type)
    {
        reg->reg_ven_semi_grad_thr = seq_param->temp.reg_ven_rc_pic_grad_ex < 1023 ? seq_param->temp.reg_ven_rc_pic_grad_ex : 1023;
    }
}

static void config_update_scaling_list_mode(seq_param_t *seq_param, ST_HalVencHwReg *hw_reg, seq_reg_param_t *seq_reg_param, config_update_reg_in_t *reg_in)
{
    reg_reg_ven0 *reg        = &hw_reg->stRegVen0;
    s8            codec_type = seq_param->temp.codec_type;

    reg->reg_ven_scaling_list_mode = seq_reg_param->seq_reg_cfg.seq_scaling_list_mode;
    if (codec_type)
    {
        if (reg_in->iso_level >= 0x400 && reg->reg_ven_scaling_list_mode == 0)
        {
            reg->reg_ven_scaling_list_mode = 1;
        }
        if (codec_type == 2 && reg_in->profile_idc != 100 && reg->reg_ven_scaling_list_mode == 2)
        {
            reg->reg_ven_scaling_list_mode = 1;
        }
    }
}

static void config_update_motion_sad_lut(config_update_reg_in_t *reg_in, seq_reg_param_t *seq_reg_param, ctufw_rc_param_t *ctufw_rc_param)
{
    u8 *lut;

    if (reg_in->iso_level <= 8)
    {
        lut = seq_reg_param->seq_reg_cfg.seq_motion_sad_level_lut_1x;
    }
    else
    {
        lut = seq_reg_param->seq_reg_cfg.seq_motion_sad_level_lut_32x;
    }
    CamOsMemcpy(ctufw_rc_param->fw_rc_motion_sad_level_lut, lut, 16);
}

static void config_update_frame_dsr(ST_HalVencHwReg *hw_reg, seq_reg_param_t *seq_reg_param, int is_re_encode, int is_intra, int is_first_frame, u32 last_frame_bw)
{
    reg_reg_ven0 *reg = &hw_reg->stRegVen0;
    bw_params_t   bw_params;

    if (is_first_frame)
    {
        bw_params.lastSrRange = 0;
    }
    else
    {
        bw_params.lastSrRange = seq_reg_param->config_intern_info.last_search_range_h ? seq_reg_param->config_intern_info.last_search_range_h
                                                                                      : seq_reg_param->seq_reg_cfg.seq_search_range_h;
    }
    if (!is_intra)
    {
        reg->reg_ven_search_range_h = ss_bw_calc_frame_lvl_dsr(&bw_params, last_frame_bw, seq_reg_param->seq_reg_cfg.bandwidth_level);
    }
    if (!is_re_encode)
    {
        seq_reg_param->config_intern_info.last_search_range_h = reg->reg_ven_search_range_h;
    }
}

static void config_update_deflicker_reg(seq_param_t *seq_param, ST_HalVencHwReg *hw_reg, u32 init_blend_alpha)
{
    reg_reg_ven0 *        reg             = &hw_reg->stRegVen0;
    deflicker_rc_param_t *deflicker_param = &seq_param->seq.frame_lv_advance_param.deflicker_param;
    deflicker_params_t    param;

    if ((seq_param->temp.codec_type == 1 || seq_param->temp.codec_type == 2) && deflicker_param->deflicker_mode == DEFLICKER_HW_wRC)
    {
        if (deflicker_param->deflicker_hw_strength <= 7)
        {
            ss_get_deflicker_param(seq_param, deflicker_param->deflicker_hw_strength, &param);
            reg->reg_ven_deflicker_msse_max_thr    = param.deflicker_msse_max_thr;
            reg->reg_ven_deflicker_msse_min_thr    = param.deflicker_msse_min_thr;
            reg->reg_ven_deflicker_grad_thr        = param.deflicker_grad_thr;
            reg->reg_ven_deflicker_uv_delta_thr    = param.deflicker_uv_delta_thr;
            reg->reg_ven_deflicker_rec_blend_alpha = param.rec_blend_alpha;
        }
        else if (seq_param->temp.frame_seq_param.pre_period_md_info > 4)
        {
            reg->reg_ven_deflicker_rec_blend_alpha = init_blend_alpha / 2;
        }
    }
}

static void config_update_deflicker_in_gop(seq_param_t *seq_param, ST_HalVencHwReg *hw_reg, seq_reg_param_t *seq_reg_param, int is_re_encode, int is_intra, int ref_buf_map_available, pic_init_out_t *init_out)
{
    reg_reg_ven0 *        reg             = &hw_reg->stRegVen0;
    deflicker_rc_param_t *deflicker_param = &seq_param->seq.frame_lv_advance_param.deflicker_param;
    int                   enable_in_gop;
    int                   sao_offset_max;

    if (deflicker_param->deflicker_mode == DEFLICKER_HW_wRC && is_intra && seq_param->seq.gop_param.intra_period != 1 && ref_buf_map_available == 1)
    {
        if (seq_param->seq.frame_lv_param.rc_mode != FIXQP)
        {
            reg->reg_ven_deflicker_enable = init_out->allow_hw_deflicker_flag;
        }
        else
        {
            reg->reg_ven_deflicker_enable = 1;
        }
    }
    else
    {
        reg->reg_ven_deflicker_enable = 0;
    }
    if (is_intra && !is_re_encode)
    {
        seq_reg_param->config_intern_info.pre_i_frame_deflicker_blend_en = reg->reg_ven_deflicker_enable;
    }
    if (deflicker_param->deflicker_mode == DEFLICKER_HW_wRC)
    {
        enable_in_gop  = is_intra ? reg->reg_ven_deflicker_enable : seq_reg_param->config_intern_info.pre_i_frame_deflicker_blend_en;
        sao_offset_max = 7;
        ss_deflicker_calc_hevc_sao_offset_max(enable_in_gop, seq_reg_param->seq_reg_cfg.seq_deflicker_sao_init_value, 3,
                                              seq_param->temp.seq_pos_param.curr_idx_in_intraperiod, &sao_offset_max);
        hw_reg->stRegHevc.reg_hevc_sao_offset_max = sao_offset_max;
    }
    else
    {
        hw_reg->stRegHevc.reg_hevc_sao_offset_max = 7;
    }
}

static void config_update_defloat_sensitivity(seq_param_t *seq_param, seq_reg_param_t *seq_reg_param, int is_re_encode, int is_intra, rc_fw_frame_dump_t *frame_dump, ctufw_rc_param_t *ctufw_rc_param)
{
    int rc_unstable_flag;
    int large_mv_percent;

    if (seq_param->temp.codec_type == 2)
    {
        seq_param->seq.frame_lv_advance_param.rc_defloat_ada_enable = 0;
    }
    if (is_intra)
    {
        ctufw_rc_param->fw_rc_defloat_sensitivity = 0;
    }
    else
    {
        int defloat_sensitivity = 0;

        rc_unstable_flag = seq_param->seq.frame_lv_param.rc_mode != FIXQP ? seq_param->temp.rc_unstable_flag : 0;
        large_mv_percent = seq_param->temp.seq_pos_param.curr_idx_in_intraperiod > 1 ? frame_dump->large_mv_percent
                                                                                     : seq_reg_param->config_intern_info.pre_large_mv_pct;
        ss_set_rc_defloat_sensitivity(seq_param->seq.frame_lv_advance_param.rc_defloat_ada_enable, seq_reg_param->seq_reg_cfg.seq_defloat_sensitivity,
                                      large_mv_percent, rc_unstable_flag, &defloat_sensitivity);
        ctufw_rc_param->fw_rc_defloat_sensitivity = defloat_sensitivity;
    }
    if (!is_re_encode)
    {
        seq_reg_param->config_intern_info.pre_large_mv_pct = frame_dump->large_mv_percent;
    }
}

static void config_update_fixqp_reg(ST_HalVencHwReg *hw_reg, ctufw_rc_param_t *ctufw_rc_param, int is_intra)
{
    reg_reg_hevc *reg = &hw_reg->stRegHevc;

    reg->reg_hevc_split_use_around_info_en   = 1;
    reg->reg_hevc_skip_blk_sao_en            = is_intra ? 0 : 1;
    reg->reg_hevc_skip_sao_grad_thr          = 256;
    ctufw_rc_param->reg_ven_rc_pic_min_qp    = 12;
    ctufw_rc_param->reg_ven_rc_pic_max_qp    = 48;
    ctufw_rc_param->fw_rc_skip_penalty_stren = 0;
    ctufw_rc_param->fw_rc_reserved_1         = 0;
    CamOsMemset(ctufw_rc_param->fw_rc_qp_for_lambda_offset_lut, 0, sizeof(ctufw_rc_param->fw_rc_qp_for_lambda_offset_lut));
}

static void config_init_default_lut(void)
{
    u8 hvs_lumagain[17]             = {255, 224, 63, 60, 57, 57, 55, 57, 60, 62, 64, 66, 75, 128, 168, 224, 255};
    u8 hvs_remap[9]                 = {6, 8, 8, 12, 16, 23, 27, 30, 48};
    u8 gain_by_motion_lut[17]       = {16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 32};
    u8 qp_for_lambda_offset_lut[17] = {1, 1, 1, 1, 1, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3};
    u8 motion_sad_level_lut_1x[16]  = {12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0, 0, 0, 0};
    u8 motion_sad_level_lut_32x[16] = {12, 10, 8, 6, 5, 4, 3, 2, 2, 2, 2, 2, 2, 2, 2, 0};

    CamOsMemcpy(regparam.ctufw_rc_param.fw_rc_hvs_lumagain, hvs_lumagain, sizeof(hvs_lumagain));
    CamOsMemcpy(regparam.ctufw_rc_param.fw_rc_hvs_remap, hvs_remap, sizeof(hvs_remap));
    CamOsMemcpy(regparam.ctufw_rc_param.fw_rc_gain_by_motion_lut, gain_by_motion_lut, sizeof(gain_by_motion_lut));
    CamOsMemcpy(app_regcfg.motion_sad_level_lut_1x, motion_sad_level_lut_1x, sizeof(motion_sad_level_lut_1x));
    CamOsMemcpy(app_regcfg.motion_sad_level_lut_32x, motion_sad_level_lut_32x, sizeof(motion_sad_level_lut_32x));
    CamOsMemcpy(regparam.ctufw_rc_param.fw_rc_qp_for_lambda_offset_lut, qp_for_lambda_offset_lut, sizeof(qp_for_lambda_offset_lut));
}

static void config_save_seq_reg_cfg(seq_reg_param_t *seq_reg_param)
{
    seq_reg_cfg_t *seq_reg_cfg = &seq_reg_param->seq_reg_cfg;

    seq_reg_cfg->seq_scaling_list_mode        = regcfg.ven_scaling_list.reg_ven_scaling_list_mode;
    seq_reg_cfg->seq_deflicker_sao_init_value = regcfg.hevc_param.reg_hevc_sao_offset_max;
    seq_reg_cfg->seq_search_range_h           = regcfg.ven_search_range.reg_ven_search_range_h;
    seq_reg_cfg->seq_search_range_w           = regcfg.ven_search_range.reg_ven_search_range_w;
    seq_reg_cfg->seq_ifbc_level               = regparam.ctufw_rc_param.reg_ven_rc_ifbc_level;
    seq_reg_cfg->seq_defloat_sensitivity      = regparam.ctufw_rc_param.fw_rc_defloat_sensitivity;
    seq_reg_cfg->seq_hevc_force_sao_skip_en   = regcfg.hevc_param.reg_hevc_force_sao_skip_en;
    seq_reg_cfg->seq_hevc_skip_blk_sao_en     = regcfg.hevc_param.reg_hevc_skip_blk_sao_en;
    seq_reg_cfg->seq_dsr_scale_en             = regcfg.ven_search_range.reg_ven_dsr_scale_en;
    seq_reg_cfg->bandwidth_level              = app_regcfg.bandwidth_level;
    seq_reg_cfg->deflicker_rec_blend_alpha    = regcfg.ven_deflicker.reg_ven_deflicker_rec_blend_alpha;
    CamOsMemcpy(seq_reg_cfg->seq_motion_sad_level_lut_1x, app_regcfg.motion_sad_level_lut_1x, sizeof(seq_reg_cfg->seq_motion_sad_level_lut_1x));
    CamOsMemcpy(seq_reg_cfg->seq_motion_sad_level_lut_32x, app_regcfg.motion_sad_level_lut_32x, sizeof(seq_reg_cfg->seq_motion_sad_level_lut_32x));
}

static void config_load_seq_reg_cfg(seq_reg_param_t *seq_reg_param)
{
    seq_reg_cfg_t *seq_reg_cfg = &seq_reg_param->seq_reg_cfg;

    regparam.ctufw_rc_param.reg_ven_rc_ifbc_level     = seq_reg_cfg->seq_ifbc_level;
    regparam.ctufw_rc_param.fw_rc_defloat_sensitivity = seq_reg_cfg->seq_defloat_sensitivity;
    app_regcfg.bandwidth_level                        = seq_reg_cfg->bandwidth_level;
    CamOsMemcpy(app_regcfg.motion_sad_level_lut_1x, seq_reg_cfg->seq_motion_sad_level_lut_1x, sizeof(app_regcfg.motion_sad_level_lut_1x));
    CamOsMemcpy(app_regcfg.motion_sad_level_lut_32x, seq_reg_cfg->seq_motion_sad_level_lut_32x, sizeof(app_regcfg.motion_sad_level_lut_32x));
}

static void config_init_defloat_param(void)
{
    if (regcfg.ven_defloat.reg_ven_defloat_strength > 0 && regcfg.ven_defloat.reg_ven_defloat_strength <= 7)
    {
        ss_set_defloat_param(regcfg.ven_defloat.reg_ven_defloat_strength, &regcfg.ven_defloat.defloat_param);
    }
}

void bpplut2hwreg(ST_HalVencHwReg *hw_reg, u16 *bpp_lut, u8 bpp_shift)
{
    reg_reg_ven0 *reg = &hw_reg->stRegVen0;

    reg->reg_ven_bpp_table_0  = bpp_lut[0];
    reg->reg_ven_bpp_table_1  = bpp_lut[1];
    reg->reg_ven_bpp_table_2  = bpp_lut[2];
    reg->reg_ven_bpp_table_3  = bpp_lut[3];
    reg->reg_ven_bpp_table_4  = bpp_lut[4];
    reg->reg_ven_bpp_table_5  = bpp_lut[5];
    reg->reg_ven_bpp_table_6  = bpp_lut[6];
    reg->reg_ven_bpp_table_7  = bpp_lut[7];
    reg->reg_ven_bpp_table_8  = bpp_lut[8];
    reg->reg_ven_bpp_table_9  = bpp_lut[9];
    reg->reg_ven_bpp_table_10 = bpp_lut[10];
    reg->reg_ven_bpp_table_11 = bpp_lut[11];
    reg->reg_ven_bpp_table_12 = bpp_lut[12];
    reg->reg_ven_bpp_table_13 = bpp_lut[13];
    reg->reg_ven_bpp_table_14 = bpp_lut[14];
    reg->reg_ven_bpp_table_15 = bpp_lut[15];
    reg->reg_ven_bpp_table_16 = bpp_lut[16];
    reg->reg_ven_bpp_table_17 = bpp_lut[17];
    reg->reg_ven_bpp_table_18 = bpp_lut[18];
    reg->reg_ven_bpp_table_19 = bpp_lut[19];
    reg->reg_ven_bpp_table_20 = bpp_lut[20];
    reg->reg_ven_bpp_table_21 = bpp_lut[21];
    reg->reg_ven_bpp_table_22 = bpp_lut[22];
    reg->reg_ven_bpp_table_23 = bpp_lut[23];
    reg->reg_ven_bpp_table_24 = bpp_lut[24];
    reg->reg_ven_bpp_table_25 = bpp_lut[25];
    reg->reg_ven_bpp_table_26 = bpp_lut[26];
    reg->reg_ven_bpp_table_27 = bpp_lut[27];
    reg->reg_ven_bpp_table_28 = bpp_lut[28];
    reg->reg_ven_bpp_table_29 = bpp_lut[29];
    reg->reg_ven_bpp_table_30 = bpp_lut[30];
    reg->reg_ven_bpp_shift    = bpp_shift;
}

void lambdacfg2hwreg(ST_HalVencHwReg *hw_reg, ven_lambda_t *lambda_param)
{
    reg_reg_ven0 *reg = &hw_reg->stRegVen0;

    reg->reg_ven_fastrdo_lambda                = lambda_param->fastrdo_lambda;
    reg->reg_ven_fastrdo_lambda_shift          = lambda_param->fastrdo_lambda_shift;
    reg->reg_ven_fullrdo_lambda                = lambda_param->fullrdo_lambda;
    reg->reg_ven_fullrdo_lambda_shift          = lambda_param->fullrdo_lambda_shift;
    reg->reg_ven_me_lambda                     = lambda_param->me_lambda;
    reg->reg_ven_me_lambda_shift               = lambda_param->me_lambda_shift;
    reg->reg_ven_sao_lambda_y                  = lambda_param->sao_lambda_y;
    reg->reg_ven_sao_lambda_uv                 = lambda_param->sao_lambda_uv;
    reg->reg_ven_sao_lambda_shift              = lambda_param->sao_lambda_shift;
    reg->reg_ven_sao_lambda_recip_y            = lambda_param->sao_lambda_recip_y;
    reg->reg_ven_sao_lambda_recip_uv           = lambda_param->sao_lambda_recip_uv;
    reg->reg_ven_sao_lambda_recip_shift        = lambda_param->sao_lambda_recip_shift;
    reg->reg_ven_luma_weight                   = lambda_param->luma_weight;
    reg->reg_ven_chroma_weight                 = lambda_param->chroma_weight;
    reg->reg_ven_chroma_qp_offset              = lambda_param->reg_ven_chroma_qp_offset;
    hw_reg->stRegAvc.reg_avc_chroma_lambda_shift = lambda_param->chroma_lambda_shift;
}

static void vencfg2hwreg(ST_HalVencHwReg *hw_reg, seq_reg_t *seq_reg)
{
    reg_reg_ven0 *      reg          = &hw_reg->stRegVen0;
    reg_search_range_t *search_range = &seq_reg->ven_search_range;
    ven_penalty_t *     penalty      = &seq_reg->ven_penalty;
    ven_deflicker_t *   deflicker    = &seq_reg->ven_deflicker;
    ven_defloat_t *     defloat      = &seq_reg->ven_defloat;
    ven_scaling_list_t *scaling_list = &seq_reg->ven_scaling_list;
    ven_gop_t *         gop          = &seq_reg->ven_gop;
    ven_cturc_param_t * cturc_param  = &seq_reg->ven_cturc_param;

    lambdacfg2hwreg(hw_reg, &seq_reg->ven_lambda);

    reg->reg_ven_dsr_mode         = search_range->reg_ven_dsr_mode;
    reg->reg_ven_dsr_scale_margin = search_range->reg_ven_dsr_scale_margin;
    reg->reg_ven_dsr_shift_en     = search_range->reg_ven_dsr_shift_en;
    reg->reg_ven_dsr_scale_en     = search_range->reg_ven_dsr_scale_en;
    reg->reg_ven_dsr_y_delta      = search_range->reg_ven_dsr_y_delta;
    reg->reg_ven_dsr_y_base       = search_range->reg_ven_dsr_y_base;
    reg->reg_ven_search_range_w   = search_range->reg_ven_search_range_w;
    reg->reg_ven_search_range_h   = search_range->reg_ven_search_range_h;

    reg->reg_ven_penalty_enable        = penalty->reg_ven_penalty_enable;
    reg->reg_ven_is_fix_penalty        = penalty->reg_ven_is_fix_penalty;
    reg->reg_ven_penalty_intra4        = penalty->reg_ven_penalty_intra4;
    reg->reg_ven_penalty_intra8        = penalty->reg_ven_penalty_intra8;
    reg->reg_ven_penalty_intra16       = penalty->reg_ven_penalty_intra16;
    reg->reg_ven_penalty_intra32       = penalty->reg_ven_penalty_intra32;
    reg->reg_ven_penalty_inter8        = penalty->reg_ven_penalty_inter8;
    reg->reg_ven_penalty_inter16       = penalty->reg_ven_penalty_inter16;
    reg->reg_ven_penalty_inter32       = penalty->reg_ven_penalty_inter32;
    reg->reg_ven_penalty_skip8         = penalty->reg_ven_penalty_skip8;
    reg->reg_ven_penalty_skip16        = penalty->reg_ven_penalty_skip16;
    reg->reg_ven_penalty_skip32        = penalty->reg_ven_penalty_skip32;
    reg->reg_ven_penalty_split16       = penalty->reg_ven_penalty_split16;
    reg->reg_ven_penalty_split32       = penalty->reg_ven_penalty_split32;
    reg->reg_ven_intra_pu32_penalty    = penalty->reg_ven_intra_pu32_penalty;
    reg->reg_ven_intra_dc_full_penalty = penalty->reg_ven_intra_dc_full_penalty;
    reg->reg_ven_intra_dc_fast_penalty = penalty->reg_ven_intra_dc_fast_penalty;

    reg->reg_ven_deflicker_msse_max_thr    = deflicker->reg_ven_deflicker_msse_max_thr;
    reg->reg_ven_deflicker_msse_min_thr    = deflicker->reg_ven_deflicker_msse_min_thr;
    reg->reg_ven_deflicker_grad_thr        = deflicker->reg_ven_deflicker_grad_thr;
    reg->reg_ven_deflicker_uv_delta_thr    = deflicker->reg_ven_deflicker_uv_delta_thr;
    reg->reg_ven_deflicker_rec_blend_alpha = deflicker->reg_ven_deflicker_rec_blend_alpha;
    reg->reg_ven_deflicker_enable          = deflicker->reg_ven_deflicker_enable;

    reg->reg_ven_scaling_list_mode       = scaling_list->reg_ven_scaling_list_mode;
    reg->reg_ven_dynamic_semiscal_enable = scaling_list->reg_ven_dynamic_semiscal_enable;
    reg->reg_ven_semi_grad_thr           = scaling_list->reg_ven_semi_grad_thr;

    reg->reg_ven_defloat_strength        = defloat->reg_ven_defloat_strength;
    reg->reg_ven_defloat_grad_thr        = defloat->defloat_param.reg_ven_defloat_grad_thr;
    reg->reg_ven_defloat_mvd_thr         = defloat->defloat_param.reg_ven_defloat_mvd_thr;
    reg->reg_ven_defloat_intra8_penalty  = defloat->defloat_param.reg_ven_defloat_intra8_penalty;
    reg->reg_ven_defloat_intra16_penalty = defloat->defloat_param.reg_ven_defloat_intra16_penalty;
    reg->reg_ven_defloat_intra32_penalty = defloat->defloat_param.reg_ven_defloat_intra32_penalty;

    reg->reg_ven_cur_face_en           = gop->reg_ven_cur_face_en;
    reg->reg_ven_cur_face_mode         = gop->reg_ven_cur_face_mode;
    reg->reg_ven_cur_face_flag_en      = gop->reg_ven_cur_face_flag_en;
    reg->reg_ven_riscv_gop_en          = gop->reg_ven_riscv_gop_en;
    reg->reg_ven_cur_gop_flag_en       = gop->reg_ven_cur_gop_flag_en;
    reg->reg_ven_gop_alpha_thr         = gop->reg_ven_gop_alpha_thr;
    reg->reg_ven_md_throughput_ctrl_en = gop->reg_ven_md_throughput_ctrl_en;
    reg->reg_ven_md_throughput_thrd    = gop->reg_ven_md_throughput_thrd;

    reg->reg_ven_rc_ifbc_en = cturc_param->reg_ven_rc_ifbc_en;
    reg->reg_ven_rc_hvs_en  = cturc_param->reg_ven_rc_hvs_en;
}

static void config_update_lambda(seq_param_t *seq_param, int codec_type, int is_intra, int qp, int chroma_weight_percent, int chroma_qp_offset, ST_HalVencHwReg *hw_reg)
{
    ven_lambda_t *lambda_param = &seq_param->seq_reg.ven_lambda;

    if (codec_type == 2)
    {
        ss_rc_get_avc_lambda_setting(seq_param, is_intra, qp, chroma_weight_percent, chroma_qp_offset, lambda_param);
    }
    else if (codec_type == 1)
    {
        ss_rc_get_hevc_lambda_setting(seq_param, is_intra, qp, chroma_weight_percent, chroma_qp_offset, lambda_param);
    }
    else if (codec_type == 0)
    {
        ss_rc_get_av1_lambda_setting(seq_param, is_intra, qp, chroma_weight_percent, lambda_param);
    }
    lambdacfg2hwreg(hw_reg, lambda_param);
}

void regcfg2hwreg(ST_HalVencHwReg *hw_reg, seq_reg_t *seq_reg)
{
    vencfg2hwreg(hw_reg, seq_reg);
    hevccfg2hwreg(hw_reg, seq_reg);
    avccfg2hwreg(hw_reg, seq_reg);
}

static enc_advance_param_t *config_get_lambda_factor(int codec_type)
{
    if (codec_type == 0)
    {
        return &lambda_factor_params[0];
    }
    if (codec_type == 1)
    {
        return &lambda_factor_params[1];
    }
    return &lambda_factor_params[2];
}

void ss_config_get_rc_default_params(seq_param_t *seq_param, char *buf, int buf_size, int is_init)
{
    s8                   codec_type        = seq_param->temp.codec_type;
    enc_advance_param_t *enc_advance_param = &seq_param->seq.enc_advance_param;
    enc_advance_param_t *lambda_factor     = config_get_lambda_factor(codec_type);

    if (is_init)
    {
        config_init_params(rc_param_map);
    }
    else
    {
        seqparams      = seq_param->seq;
        *lambda_factor = seq_param->seq.enc_advance_param;
        if (!buf)
        {
            return;
        }
    }
    config_parse_content(rc_param_map, buf, buf_size, 0);
    config_test_params(rc_param_map);
    seq_param->seq = seqparams;
    enc_advance_param->lambda_factor_i       = lambda_factor->lambda_factor_i;
    enc_advance_param->lambda_factor_p       = lambda_factor->lambda_factor_p;
    enc_advance_param->chroma_weight_percent = lambda_factor->chroma_weight_percent;
}

void ss_config_get_reg_default_params(ST_HalVencHwReg *hw_reg, seq_reg_t *seq_reg, seq_reg_param_t *seq_reg_param, char *buf, int buf_size, int is_init)
{
    frame_param_t *frame_param = seq_reg_param->p_frame_param;

    if (is_init)
    {
        config_init_params(reg_map);
        config_init_default_lut();
    }
    else
    {
        regcfg   = *seq_reg;
        regparam = *frame_param;
        config_load_seq_reg_cfg(seq_reg_param);
        if (!buf)
        {
            return;
        }
    }
    config_parse_content(reg_map, buf, buf_size, 0);
    config_test_params(reg_map);
    config_save_seq_reg_cfg(seq_reg_param);
    config_init_defloat_param();
    *seq_reg     = regcfg;
    *frame_param = regparam;
    regcfg2hwreg(hw_reg, &regcfg);
}

void ss_config_get_default_params(seq_param_t *seq_param, seq_reg_param_t *seq_reg_param, ST_HalVencHwReg *hw_reg, char *buf, int channel_id, int is_init)
{
    int buf_size = 0;

    if (buf)
    {
        buf_size         = CamOsStrlen(buf);
        g_seq_channel_id = -1;
        config_parse_content(rc_param_map, buf, buf_size, 1);
        if (g_seq_channel_id != -1 && g_seq_channel_id != channel_id)
        {
            if (!is_init)
            {
                return;
            }
            buf      = NULL;
            buf_size = 0;
        }
    }
    else if (!is_init)
    {
        return;
    }
    ss_config_get_rc_default_params(seq_param, buf, buf_size, is_init);
    ss_config_get_reg_default_params(hw_reg, &seq_param->seq_reg, seq_reg_param, buf, buf_size, is_init);
}

void config_update_dynamic_reg_params(seq_param_t *seq_param, ST_HalVencHwReg *hw_reg, seq_reg_param_t *seq_reg_param, pic_init_out_t *init_out, config_update_reg_in_t *reg_in, rc_fw_frame_dump_t *frame_dump)
{
    frame_param_t *   frame_param           = seq_reg_param->p_frame_param;
    ctufw_rc_param_t *ctufw_rc_param        = &frame_param->ctufw_rc_param;
    int               is_intra              = reg_in->is_intra;
    int               ref_buf_map_available = reg_in->ref_buf_map_available;
    int               is_re_encode          = reg_in->is_re_encode;
    int               is_first_frame        = seq_param->temp.seq_pos_param.curr_intraperiod_pos == 0 && seq_param->temp.seq_pos_param.curr_idx_in_intraperiod == 0;

    ctufw_rc_param->fw_rc_y_dc                   = frame_dump->y_dc;
    hw_reg->stRegHevc.reg_hevc_force_sao_skip_en = is_intra ? 0 : seq_reg_param->seq_reg_cfg.seq_hevc_force_sao_skip_en;
    hw_reg->stRegHevc.reg_hevc_skip_blk_sao_en   = is_intra ? 0 : seq_reg_param->seq_reg_cfg.seq_hevc_skip_blk_sao_en;
    config_update_search_range(is_intra, seq_param, hw_reg, seq_reg_param);
    if (seq_param->seq.frame_lv_param.rc_mode != FIXQP)
    {
        config_update_frame_dsr(hw_reg, seq_reg_param, is_re_encode, is_intra, is_first_frame, reg_in->last_frame_bw);
    }
    config_update_semi_grad_thr(seq_param, hw_reg);
    config_update_deflicker_reg(seq_param, hw_reg, seq_reg_param->seq_reg_cfg.deflicker_rec_blend_alpha);
    config_update_deflicker_in_gop(seq_param, hw_reg, seq_reg_param, is_re_encode, is_intra, ref_buf_map_available, init_out);
    config_update_defloat_sensitivity(seq_param, seq_reg_param, is_re_encode, is_intra, frame_dump, ctufw_rc_param);
    config_update_motion_sad_lut(reg_in, seq_reg_param, ctufw_rc_param);
    if (seq_param->seq.frame_lv_advance_param.hvs_level_ada_enable == 1 && !is_first_frame)
    {
        set_hvs_level_adaptive(frame_dump, ctufw_rc_param);
    }
    if (seq_param->seq.frame_lv_advance_param.ip_qp_delta_ada_enable == 1 && !is_first_frame)
    {
        set_ip_qp_delta_adaptive(frame_dump, ctufw_rc_param, seq_param);
    }
    config_update_scaling_list_mode(seq_param, hw_reg, seq_reg_param, reg_in);
    if (seq_param->seq.frame_lv_param.rc_mode == FIXQP)
    {
        config_update_fixqp_reg(hw_reg, ctufw_rc_param, is_intra);
    }
}

void config_set_reg_with_user_params(seq_param_t *seq_param, ST_HalVencHwReg *hw_reg)
{
    reg_reg_ven0 *reg_ven0 = &hw_reg->stRegVen0;
    reg_reg_hevc *reg_hevc = &hw_reg->stRegHevc;
    reg_reg_avc * reg_avc  = &hw_reg->stRegAvc;
    seq_reg_t *   seq_reg  = &seq_param->seq_reg;

    if (seq_param->seq.frame_lv_param.rc_mode == UBR && seq_param->seq.frame_lv_advance_param.ubr_force_ifbc_enable)
    {
        reg_ven0->reg_ven_rc_ifbc_en = 1;
    }
    else
    {
        reg_ven0->reg_ven_rc_ifbc_en = seq_reg->ven_cturc_param.reg_ven_rc_ifbc_en;
    }
    reg_ven0->reg_ven_rc_hvs_en           = seq_reg->ven_cturc_param.reg_ven_rc_hvs_en;
    reg_hevc->reg_hevc_dbf_en             = seq_reg->hevc_param.reg_hevc_dbf_en;
    reg_hevc->reg_hevc_dbf_tc_div2        = seq_reg->hevc_param.reg_hevc_dbf_tc_div2;
    reg_hevc->reg_hevc_dbf_beta_div2      = seq_reg->hevc_param.reg_hevc_dbf_beta_div2;
    reg_hevc->reg_hevc_lf_across_slice_en = seq_reg->hevc_param.reg_hevc_lf_across_slice_en;
    reg_avc->reg_avc_dbf_idc              = seq_reg->avc_param.reg_avc_dbf_idc;
    reg_avc->reg_avc_dbf_alpha_div2       = seq_reg->avc_param.reg_avc_dbf_alpha_div2;
    reg_avc->reg_avc_dbf_beta_div2        = seq_reg->avc_param.reg_avc_dbf_beta_div2;
}

void ss_config_update_reg_params(seq_param_t *seq_param, ST_HalVencHwReg *hw_reg, seq_reg_param_t *seq_reg_param, pic_init_out_t *init_out, config_update_reg_in_t *reg_in, void *p_rc_fw_frame_dump)
{
    frame_param_t *           frame_param            = seq_reg_param->p_frame_param;
    ctufw_rc_param_t *        ctufw_rc_param         = &frame_param->ctufw_rc_param;
    frame_lv_param_t *        frame_lv_param         = &seq_param->seq.frame_lv_param;
    frame_lv_advance_param_t *frame_lv_advance_param = &seq_param->seq.frame_lv_advance_param;
    int                       rc_mode                = frame_lv_param->rc_mode;
    int                       codec_type             = seq_param->temp.codec_type;
    int                       chroma_qp_offset       = seq_param->seq_reg.ven_lambda.reg_ven_chroma_qp_offset;
    int                       is_intra               = reg_in->is_intra ? 1 : 0;
    int                       pic_qp                 = init_out->pic_qp;

    if (rc_mode == FIXQP)
    {
        pic_qp = is_intra ? frame_lv_param->fix_i_qp : frame_lv_param->fix_p_qp;
    }
    hw_reg->stRegVen0.reg_ven_qp               = pic_qp;
    ctufw_rc_param->reg_ven_rc_pic_target_bits = init_out->pic_target_bit;
    ctufw_rc_param->reg_ven_rc_pic_grad_ex     = seq_param->temp.reg_ven_rc_pic_grad_ex;
    if (is_intra)
    {
        ctufw_rc_param->reg_ven_rc_pic_min_qp = frame_lv_advance_param->min_i_qp;
        ctufw_rc_param->reg_ven_rc_pic_max_qp = frame_lv_advance_param->max_i_qp;
    }
    else
    {
        ctufw_rc_param->reg_ven_rc_pic_min_qp = frame_lv_advance_param->min_qp;
        ctufw_rc_param->reg_ven_rc_pic_max_qp = frame_lv_advance_param->max_qp;
    }
    ctufw_rc_param->reg_ven_rc_ifbc_level = seq_reg_param->seq_reg_cfg.seq_ifbc_level;
    if (init_out->ifbc_lv0_flag == 1)
    {
        ctufw_rc_param->reg_ven_rc_ifbc_level = 0;
    }
    ctufw_rc_param->reg_ven_rc_buf_size  = init_out->ifbc_lv0_buf_size;
    ctufw_rc_param->reg_ven_rc_buf_level = init_out->ifbc_lv0_buf_level;
    if (rc_mode != FIXQP)
    {
        u8  bpp_shift;
        u16 bpp_lut[31];

        CamOsMemset(bpp_lut, 0, sizeof(bpp_lut));
        ss_rc_get_bpp_lut(seq_param, is_intra, pic_qp, ctufw_rc_param->reg_ven_rc_pic_min_qp, ctufw_rc_param->reg_ven_rc_pic_max_qp, bpp_lut, &bpp_shift);
        bpplut2hwreg(hw_reg, bpp_lut, bpp_shift);
    }
    else
    {
        seq_param->seq_reg.ven_cturc_param.reg_ven_rc_ifbc_en = 0;
        seq_param->seq_reg.ven_cturc_param.reg_ven_rc_hvs_en  = 0;
    }
    ss_rc_get_lambda_lut(seq_param, is_intra, pic_qp, ctufw_rc_param->reg_ven_rc_cu_inc_delta_qp, ctufw_rc_param->reg_ven_rc_cu_dec_delta_qp, frame_param->ctufw_lut.lambda_lut);
    config_update_dynamic_reg_params(seq_param, hw_reg, seq_reg_param, init_out, reg_in, p_rc_fw_frame_dump);
    config_set_reg_with_user_params(seq_param, hw_reg);
    config_update_lambda(seq_param, codec_type, is_intra, pic_qp, seq_param->seq.enc_advance_param.chroma_weight_percent, chroma_qp_offset, hw_reg);
}

int ss_config_show_ven_para_info(ss_config_print_func print_func, void *fd, venc_rc_seq_param_t *rc_seq_param, ST_HalVencHwReg *hw_reg)
{
    seq_param_t *             seq_param              = &rc_seq_param->seq_param;
    frame_lv_param_t *        frame_lv_param         = &seq_param->seq.frame_lv_param;
    frame_lv_advance_param_t *frame_lv_advance_param = &seq_param->seq.frame_lv_advance_param;
    frame_param_t *           frame_param            = rc_seq_param->seq_reg_param.p_frame_param;

    print_func(fd, "-----------------------------ven param-----------------------------------\n");
    print_func(fd, "VEN_ALG_TAG = %s\n", VEN_ALG_TAG);
    print_func(fd, "deflicker enable %u\n", seq_param->seq_reg.ven_deflicker.reg_ven_deflicker_enable);
    print_func(fd, "MinQp=%d MaxQp=%d\n", frame_lv_advance_param->min_qp, frame_lv_advance_param->max_qp);
    print_func(fd, "MinIQp=%d MaxIQp=%d\n", frame_lv_advance_param->min_i_qp, frame_lv_advance_param->max_i_qp);
    print_func(fd, "RateControlMode=%d (0: CBR, 1: VBR, 2: AVBR) AvbrBitrateMode=%d ( for AVBR, 0: constrained, 1:unconstrained)\n",
               frame_lv_param->rc_mode, frame_lv_param->avbr_param.avbr_bitrate_mode);
    print_func(fd, "MaxIPProp=%d MaxISize=%dbits MaxPSize=%dbits MaxFrameSize=%dbits\n", frame_lv_advance_param->max_ip_prop,
               frame_lv_advance_param->max_i_size_bit, frame_lv_advance_param->max_p_size_bit, frame_lv_advance_param->max_frame_size_bit);
    print_func(fd, "TargetBitrate=%d  BitTolerance=%d \n", frame_lv_param->target_rate, frame_lv_param->bit_tolerance);
    print_func(fd, "ChangePos=%d MinStillPercent=%d\n", frame_lv_param->avbr_param.change_pos, frame_lv_param->avbr_param.min_still_percent);
    print_func(fd, "SeqHvsLvAdaEnable=%d reg_ven_rc_hvs_level=%d\n", frame_lv_advance_param->hvs_level_ada_enable, hw_reg->stRegVen0.reg_ven_rc_hvs_level);
    print_func(fd, "IpQpDeltaAdaEnable=%d IpQpDelta=%d\n", frame_lv_advance_param->ip_qp_delta_ada_enable, frame_lv_advance_param->ip_qp_delta);
    print_func(fd, "reg_ven_scaling_list_mode=%d\n", hw_reg->stRegVen0.reg_ven_scaling_list_mode);
    print_func(fd, "rc_defloat_ada_enable=0x%02x  fw_rc_defloat_sensitivity=0x%02x\n", frame_lv_advance_param->rc_defloat_ada_enable,
               frame_param->ctufw_rc_param.fw_rc_defloat_sensitivity);
    return 0;
}

int ss_config_dump_params(seq_param_t *seq_param, seq_reg_param_t *seq_reg_param, char *buf)
{
    if (seq_param)
    {
        regcfg    = seq_param->seq_reg;
        seqparams = seq_param->seq;
        *config_get_lambda_factor(seq_param->temp.codec_type) = seq_param->seq.enc_advance_param;
    }
    if (seq_reg_param)
    {
        regparam = *(frame_param_t *)seq_reg_param->p_frame_param;
        config_load_seq_reg_cfg(seq_reg_param);
    }
    if (config_dump_params_to_buf(rc_param_map, buf, SS_CONFIG_DUMP_BUF_SIZE, 0))
    {
        return 1;
    }
    if (config_dump_params_to_buf(reg_map, buf, SS_CONFIG_DUMP_BUF_SIZE, 1))
    {
        return 1;
    }
    return 0;
}

static void config_parse_array(void *array, char *str, int max_count, int bits)
{
    char *p     = str;
    int   count = 0;

    if (!str)
    {
        return;
    }
    while (*p && count < max_count)
    {
        if (*p >= '0' && *p <= '9')
        {
            int value = 0;

            while (*p >= '0' && *p <= '9')
            {
                value = value * 10 + *p - '0';
                p++;
            }
            if (bits == 8)
            {
                ((u8 *)array)[count] = value;
                count++;
            }
            else if (bits == 16)
            {
                ((u16 *)array)[count] = value;
                count++;
            }
            else if (bits == 32)
            {
                ((u32 *)array)[count] = value;
                count++;
            }
        }
        else
        {
            p++;
        }
    }
}

static int config_param_name_to_index(config_mapping_t *map, char *name)
{
    int i = 0;

    while (map[i].name)
    {
        if (CamOsStrlen(map[i].name) == CamOsStrlen(name) && !CamOsStrncmp(map[i].name, name, CamOsStrlen(name)))
        {
            return i;
        }
        i++;
    }
    return -1;
}

static void config_dump_array(char *buf, void *array, int count, int type)
{
    int i;

    CamOsStrcat(buf, "[");
    for (i = 0; i < count; i++)
    {
        char item[10] = "\0";

        if (type == CFG_TYPE_U8_ARRAY)
        {
            CamOsSnprintf(item, sizeof(item), "%d", ((u8 *)array)[i]);
        }
        else if (type == CFG_TYPE_U16_ARRAY)
        {
            CamOsSnprintf(item, sizeof(item), "%d", ((u16 *)array)[i]);
        }
        else if (type == CFG_TYPE_U32_ARRAY)
        {
            CamOsSnprintf(item, sizeof(item), "%d", ((u32 *)array)[i]);
        }
        CamOsStrcat(buf, item);
        if (i < count - 1)
        {
            CamOsStrcat(buf, ",");
        }
    }
    CamOsStrcat(buf, "]\n");
}

static void config_set_value(config_mapping_t *item, int value)
{
    if (item->type == CFG_TYPE_BOOL || item->type == CFG_TYPE_U8 || item->type == CFG_TYPE_S8)
    {
        *(u8 *)item->place = value;
    }
    else if (item->type == CFG_TYPE_U16 || item->type == CFG_TYPE_S16)
    {
        *(u16 *)item->place = value;
    }
    else if (item->type == CFG_TYPE_U32 || item->type == CFG_TYPE_S32)
    {
        *(u32 *)item->place = value;
    }
}

static int config_value_in_range(config_mapping_t *item, int value)
{
    if (item->param_limits != 1)
    {
        return 1;
    }
    if (item->type == CFG_TYPE_U32)
    {
        return (u32)value >= (u32)item->min_limit && (u32)value <= (u32)item->max_limit;
    }
    return value >= item->min_limit && value <= item->max_limit;
}

void config_parse_content(config_mapping_t *map, char *buf, int buf_size, int only_channel_id)
{
    char **items;
    char * p         = buf;
    char * bufend    = buf + buf_size;
    int    item      = 0;
    int    in_string = 0;
    int    in_item   = 0;
    int    i;
    int    map_idx;
    int    content;
    int    is_equal;

    items = CamOsMemAlloc((buf_size + 1) * sizeof(char *));
    if (!items)
    {
        return;
    }
    while (p < bufend)
    {
        if (only_channel_id == 1 && item > 3)
        {
            break;
        }
        switch (*p)
        {
            case '\r':
                p++;
                break;
            case '#':
                while (*p != '\n' && p != bufend)
                {
                    p++;
                }
                if (p != bufend)
                {
                    p++;
                }
                in_string = 0;
                in_item   = 0;
                break;
            case '\0':
                p++;
                in_string = 0;
                in_item   = 0;
                break;
            case '\n':
                *p++      = '\0';
                in_string = 0;
                in_item   = 0;
                break;
            case ' ':
            case '\t':
                if (in_string)
                {
                    p++;
                }
                else
                {
                    *p++    = '\0';
                    in_item = 0;
                }
                break;
            case '"':
                *p++ = '\0';
                if (!in_string)
                {
                    items[item++] = p;
                    in_item       = ~in_item;
                }
                else
                {
                    in_item = 0;
                }
                in_string = ~in_string;
                break;
            default:
                if (!in_item)
                {
                    items[item++] = p;
                    in_item       = ~in_item;
                }
                p++;
                break;
        }
    }
    item--;

    for (i = 0; i + 2 <= item; i += 3)
    {
        map_idx = config_param_name_to_index(map, items[i]);
        if (map_idx < 0)
        {
            i -= 2;
            continue;
        }
        is_equal = !CamOsStrncmp("=", items[i + 1], 1) || !CamOsStrncmp("= ", items[i + 1], 1);
        if (CamOsStrncmp(":", items[i + 1], 1) && CamOsStrncmp(": ", items[i + 1], 1) && !is_equal)
        {
            CamOsPrintf(" Parsing error in config file: '=' expected as the second token in each line.");
        }
        switch (map[map_idx].type)
        {
            case CFG_TYPE_BOOL:
            case CFG_TYPE_U8:
            case CFG_TYPE_S8:
            case CFG_TYPE_U16:
            case CFG_TYPE_S16:
            case CFG_TYPE_U32:
            case CFG_TYPE_S32:
                if (CamOsSscanf(items[i + 2], "%d", &content) != 1)
                {
                    CamOsPrintf(" Parsing error: Expected numerical value for Parameter of %s, found '%s'.", items[i], items[i + 2]);
                    break;
                }
                if (!config_value_in_range(&map[map_idx], content))
                {
                    CamOsPrintf("Error in input parameter %s. Value should be in [%d, %d] range.", items[i], map[map_idx].min_limit, map[map_idx].max_limit);
                    break;
                }
                config_set_value(&map[map_idx], content);
                break;
            case CFG_TYPE_U8_ARRAY:
                if (items[i + 2])
                {
                    config_parse_array(map[map_idx].place, items[i + 2], map[map_idx].array_size, 8);
                }
                break;
            case CFG_TYPE_U16_ARRAY:
                if (items[i + 2])
                {
                    config_parse_array(map[map_idx].place, items[i + 2], map[map_idx].array_size, 16);
                }
                break;
            case CFG_TYPE_U32_ARRAY:
                if (items[i + 2])
                {
                    config_parse_array(map[map_idx].place, items[i + 2], map[map_idx].array_size, 32);
                }
                break;
            default:
                CamOsPrintf("Unknown value type in the map definition.");
                break;
        }
    }
    CamOsMemRelease(items);
}

int config_init_params(config_mapping_t *map)
{
    int i = 0;

    while (map[i].name)
    {
        config_set_value(&map[i], map[i].default_value);
        i++;
    }
    return -1;
}

int config_test_params(config_mapping_t *map)
{
    int i     = 0;
    int value = 0;

    while (map[i].name)
    {
        if (map[i].param_limits == 1)
        {
            int min_limit = map[i].min_limit;
            int max_limit = map[i].max_limit;

            if (map[i].type == CFG_TYPE_U32)
            {
                value = *(u32 *)map[i].place;
                if ((u32)value < (u32)min_limit || (u32)value > (u32)max_limit)
                {
                    CamOsPrintf("Error in input parameter %s. Value should be in [%d, %d] range.", map[i].name, min_limit, max_limit);
                }
            }
            else
            {
                if (map[i].type == CFG_TYPE_BOOL || map[i].type == CFG_TYPE_U8)
                {
                    value = *(u8 *)map[i].place;
                }
                else if (map[i].type == CFG_TYPE_S8)
                {
                    value = *(s8 *)map[i].place;
                }
                else if (map[i].type == CFG_TYPE_U16)
                {
                    value = *(u16 *)map[i].place;
                }
                else if (map[i].type == CFG_TYPE_S16)
                {
                    value = *(s16 *)map[i].place;
                }
                else if (map[i].type == CFG_TYPE_S32)
                {
                    value = *(s32 *)map[i].place;
                }
                if (value < min_limit || value > max_limit)
                {
                    CamOsPrintf("Error in input parameter %s. Value should be in [%d, %d] range.", map[i].name, min_limit, max_limit);
                }
            }
        }
        i++;
    }
    return -1;
}

int config_dump_params_to_buf(config_mapping_t *map, char *buf, int buf_size, int is_append)
{
    int  i                   = 0;
    char line[CFG_LINE_SIZE] = {0};

    if (!is_append)
    {
        buf[0] = 0;
        CamOsSnprintf(line, sizeof(line), "# group_cfg_type, cfg_name, rc_cfg_type, min, max, current_value\n");
        CamOsStrcat(buf, line);
    }
    while (map[i].name)
    {
        if (map[i].group != CFG_GROUP_NONE)
        {
            if (map[i].type == CFG_TYPE_BOOL || map[i].type == CFG_TYPE_U8)
            {
                CamOsSnprintf(line, sizeof(line), "%d, %s, %d, %d, %d, %d\n", map[i].group, map[i].name, map[i].type, map[i].min_limit, map[i].max_limit, *(u8 *)map[i].place);
            }
            else if (map[i].type == CFG_TYPE_S8)
            {
                CamOsSnprintf(line, sizeof(line), "%d, %s, %d, %d, %d, %d\n", map[i].group, map[i].name, map[i].type, map[i].min_limit, map[i].max_limit, *(s8 *)map[i].place);
            }
            else if (map[i].type == CFG_TYPE_U16)
            {
                CamOsSnprintf(line, sizeof(line), "%d, %s, %d, %d, %d, %d\n", map[i].group, map[i].name, map[i].type, map[i].min_limit, map[i].max_limit, *(u16 *)map[i].place);
            }
            else if (map[i].type == CFG_TYPE_S16)
            {
                CamOsSnprintf(line, sizeof(line), "%d, %s, %d, %d, %d, %d\n", map[i].group, map[i].name, map[i].type, map[i].min_limit, map[i].max_limit, *(s16 *)map[i].place);
            }
            else if (map[i].type == CFG_TYPE_U32)
            {
                CamOsSnprintf(line, sizeof(line), "%d, %s, %d, %d, %u, %d\n", map[i].group, map[i].name, map[i].type, map[i].min_limit, map[i].max_limit, *(u32 *)map[i].place);
            }
            else if (map[i].type == CFG_TYPE_S32)
            {
                CamOsSnprintf(line, sizeof(line), "%d, %s, %d, %d, %d, %d\n", map[i].group, map[i].name, map[i].type, map[i].min_limit, map[i].max_limit, *(s32 *)map[i].place);
            }
            else if (map[i].type == CFG_TYPE_U8_ARRAY)
            {
                CamOsSnprintf(line, sizeof(line), "%d, %s, %d, %d, %d, ", map[i].group, map[i].name, map[i].type, map[i].min_limit, map[i].max_limit);
                config_dump_array(line, map[i].place, map[i].array_size, map[i].type);
            }
            else if (map[i].type == CFG_TYPE_U16_ARRAY)
            {
                CamOsSnprintf(line, sizeof(line), "%d, %s, %d, %d, %d, ", map[i].group, map[i].name, map[i].type, map[i].min_limit, map[i].max_limit);
                config_dump_array(line, map[i].place, map[i].array_size, map[i].type);
            }
            else if (map[i].type == CFG_TYPE_U32_ARRAY)
            {
                CamOsSnprintf(line, sizeof(line), "%d, %s, %d, %u, %d, ", map[i].group, map[i].name, map[i].type, map[i].min_limit, map[i].max_limit);
                config_dump_array(line, map[i].place, map[i].array_size, map[i].type);
            }
            if ((int)(CamOsStrlen(buf) + CamOsStrlen(line)) >= buf_size)
            {
                CamOsPrintf("Error! Exceed max buf size %d\n", buf_size);
                return 1;
            }
            CamOsStrcat(buf, line);
        }
        i++;
    }
    return 0;
}

static int config_calc_y_variation(rc_fw_frame_dump_t *frame_dump)
{
    u16 pre_grad = frame_dump->pre_frame_grad;
    u16 cur_grad = frame_dump->cur_frame_grad;

    if (cur_grad == 0)
    {
        return 0;
    }
    pre_grad = (pre_grad + 15) & ~15;
    cur_grad = (cur_grad + 15) & ~15;
    pre_grad = pre_grad < 100 ? 100 : pre_grad;
    cur_grad = cur_grad < 100 ? 100 : cur_grad;
    return (cur_grad - pre_grad) * 100 / pre_grad;
}

void set_hvs_level_adaptive(rc_fw_frame_dump_t *frame_dump, ctufw_rc_param_t *ctufw_rc_param)
{
    int hvs_level = 0;

    if (frame_dump->cur_frame_grad)
    {
        hvs_level = config_calc_y_variation(frame_dump) > 420 ? 3 : 0;
    }
    ctufw_rc_param->reg_ven_rc_hvs_level = hvs_level;
}

void set_ip_qp_delta_adaptive(rc_fw_frame_dump_t *frame_dump, ctufw_rc_param_t *ctufw_rc_param, seq_param_t *seq_param)
{
    int ip_qp_delta_ada = 0;

    if (frame_dump->cur_frame_grad)
    {
        if (config_calc_y_variation(frame_dump) > 420)
        {
            ip_qp_delta_ada = 1;
        }
        else if (ctufw_rc_param->reg_ven_rc_pic_grad_ex >= 200 && ctufw_rc_param->reg_ven_rc_pic_grad_ex <= 340)
        {
            ip_qp_delta_ada = 1;
        }
    }
    seq_param->temp.pic_adapt_param.ip_qp_delta_ada = ip_qp_delta_ada;
}
