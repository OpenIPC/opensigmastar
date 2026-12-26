#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_RATE_CONTROL_SOURCE_FRAME_RC_SS_RC_REG_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_RATE_CONTROL_SOURCE_FRAME_RC_SS_RC_REG_H_

#include "ms_platform.h"
#include "defloat/ss_defloat_param.h"

typedef struct
{
    u8 reg_ven_dsr_mode;
    u8 reg_ven_dsr_scale_margin;
    u8 reg_ven_dsr_scale_en;
    u8 reg_ven_dsr_shift_en;
    u8 reg_ven_dsr_y_delta;
    u8 reg_ven_dsr_y_base;
    u8 reg_ven_search_range_w;
    u8 reg_ven_search_range_h;
} reg_search_range_t;

typedef struct
{
    u8 reg_ven_penalty_enable;
    u8 reg_ven_is_fix_penalty;
    s16 reg_ven_penalty_intra4;
    s16 reg_ven_penalty_intra8;
    s16 reg_ven_penalty_intra16;
    s16 reg_ven_penalty_intra32;
    s16 reg_ven_penalty_inter8;
    s16 reg_ven_penalty_inter16;
    s16 reg_ven_penalty_inter32;
    s16 reg_ven_penalty_skip8;
    s16 reg_ven_penalty_skip16;
    s16 reg_ven_penalty_skip32;
    s16 reg_ven_penalty_split16;
    s16 reg_ven_penalty_split32;
    s8 reg_ven_intra_pu32_penalty;
    s8 reg_ven_intra_dc_full_penalty;
    s8 reg_ven_intra_dc_fast_penalty;
} ven_penalty_t;

typedef struct
{
    u16 reg_ven_deflicker_msse_max_thr;
    u16 reg_ven_deflicker_msse_min_thr;
    u16 reg_ven_deflicker_grad_thr;
    u16 reg_ven_deflicker_uv_delta_thr;
    u8 reg_ven_deflicker_rec_blend_alpha;
    u8 reg_ven_deflicker_enable;
} ven_deflicker_t;

typedef struct
{
    u8 reg_ven_defloat_strength;
    defloat_params_t defloat_param;
} ven_defloat_t;

typedef struct
{
    u8 reg_ven_scaling_list_mode;
    u8 reg_ven_dynamic_semiscal_enable;
    u16 reg_ven_semi_grad_thr;
} ven_scaling_list_t;

typedef struct
{
    u8 reg_ven_cur_face_en;
    u8 reg_ven_cur_face_mode;
    u8 reg_ven_cur_face_flag_en;
    u8 reg_ven_riscv_gop_en;
    u8 reg_ven_cur_gop_flag_en;
    u16 reg_ven_gop_alpha_thr;
    u8 reg_ven_md_throughput_ctrl_en;
    u16 reg_ven_md_throughput_thrd;
} ven_gop_t;

typedef struct
{
    u16 fastrdo_lambda;
    u16 fastrdo_lambda_shift;
    u16 fullrdo_lambda;
    u16 fullrdo_lambda_shift;
    u16 me_lambda;
    u16 me_lambda_shift;
    u16 sao_lambda_y;
    u16 sao_lambda_uv;
    u16 sao_lambda_shift;
    u16 sao_lambda_recip_y;
    u16 sao_lambda_recip_uv;
    u16 sao_lambda_recip_shift;
    u16 luma_weight;
    u16 chroma_weight;
    u16 chroma_lambda_shift;
    s8 reg_ven_chroma_qp_offset;
} ven_lambda_t;

typedef struct
{
    u8 reg_ven_rc_ifbc_en;
    u8 reg_ven_rc_hvs_en;
    u8 reserved[2];
} ven_cturc_param_t;

typedef struct
{
    u8 reg_hevc_transform_skip_en;
    u8 reg_hevc_intra_dm_en;
    u8 reg_hevc_strong_filter_en;
    u8 reg_hevc_sao_en;
    u8 reg_hevc_sao_offset_max;
    u8 reg_hevc_force_sao_skip_en;
    u8 reg_hevc_skip_blk_sao_en;
    u16 reg_hevc_skip_sao_grad_thr;
    s8 reg_hevc_dbf_beta_div2;
    s8 reg_hevc_dbf_tc_div2;
    u8 reg_hevc_dbf_en;
    u8 reg_hevc_lf_across_tile_en;
    u8 reg_hevc_lf_across_slice_en;
    u8 reg_hevc_split_use_around_info_en;
    u8 reg_hevc_zero_residual_candidate_en;
    u8 reg_hevc_prior_dc_planar_by_grad_en;
    u8 reg_hevc_dc_planar_grad_thr_min;
    u8 reg_hevc_dc_planar_grad_thr_max;
} hevc_param_t;

typedef struct
{
    u8 reg_avc_chroma_lambda_shift;
    s8 reg_avc_dbf_beta_div2;
    s8 reg_avc_dbf_alpha_div2;
    u8 reg_avc_dbf_idc;
} avc_param_t;

typedef struct
{
    reg_search_range_t ven_search_range;
    ven_penalty_t ven_penalty;
    ven_deflicker_t ven_deflicker;
    ven_defloat_t ven_defloat;
    ven_scaling_list_t ven_scaling_list;
    ven_gop_t ven_gop;
    ven_lambda_t ven_lambda;
    ven_cturc_param_t ven_cturc_param;
    hevc_param_t hevc_param;
    avc_param_t avc_param;
} seq_reg_t;

typedef struct
{
    u8 bandwidth_level;
    u8 motion_sad_level_lut_1x[16];
    u8 motion_sad_level_lut_32x[16];
} app_reg_cfg_t;

typedef struct
{
    u16 lambda_lut[64];
    u8 custm_gradient_lut[16];
    u8 custm_delta_qp_lut[17];
    u8 ctufw_lut_reserved[3];
} ctufw_lut_t;

typedef struct
{
    u8 reg_ven_rc_hvs_mode;
    u8 reg_ven_rc_hvs_level;
    u8 reg_ven_rc_ifbc_level;
    u8 reg_ven_rc_cu_inc_delta_qp;
    u8 reg_ven_rc_cu_dec_delta_qp;
    u8 fw_rc_reserved_0[3];
    u32 reg_ven_rc_buf_size;
    u32 reg_ven_rc_buf_level;
    u8 reg_ven_rc_pic_min_qp;
    u8 reg_ven_rc_pic_max_qp;
    u16 reg_ven_rc_pic_grad_ex;
    u32 reg_ven_rc_pic_target_bits;
    u8 fw_rc_skip_penalty_stren;
    u8 fw_rc_reserved_1;
    u8 fw_rc_defloat_sensitivity;
    u8 fw_rc_defloat_internal_mv_frame_cnt;
    u8 fw_rc_motion_sad_map_en;
    u8 fw_rc_motion_sad_level_lut[16];
    u8 fw_rc_ctrlmap_en;
    u8 fw_rc_gain_by_motion_lut[17];
    u8 fw_rc_qp_for_lambda_offset_lut[17];
    u8 fw_rc_hvs_byluma_en;
    u8 fw_rc_hvs_lumagain[17];
    u8 fw_rc_reserved_2[2];
    u32 fw_rc_grad_ex_byy;
    u32 fw_rc_y_dc;
    u8 fw_rc_hvs_remap_bymot_coe;
    u8 fw_rc_hvs_remap_endclip;
    u8 fw_rc_hvs_remap[9];
    u8 fw_rc_hvs_remap_en;
    u8 fw_rc_split_penalty_stren;
    u8 fw_rc_split_penalty_sad_thr;
    u8 fw_rc_reserved[226];
} ctufw_rc_param_t;

typedef struct
{
    ctufw_lut_t ctufw_lut;
    ctufw_rc_param_t ctufw_rc_param;
} frame_param_t;

typedef struct
{
    u8 seq_ifbc_level;
    u8 seq_search_range_w;
    u8 seq_search_range_h;
    u8 seq_deflicker_sao_init_value;
    u8 seq_scaling_list_mode;
    u8 seq_hevc_force_sao_skip_en;
    u8 seq_hevc_skip_blk_sao_en;
    u8 seq_dsr_scale_en;
    u8 bandwidth_level;
    u8 deflicker_rec_blend_alpha;
    u8 seq_motion_sad_level_lut_1x[16];
    u8 seq_motion_sad_level_lut_32x[16];
    u8 seq_defloat_sensitivity;
    u8 seq_reserved;
} seq_reg_cfg_t;

typedef struct
{
    u8 pre_i_frame_deflicker_blend_en;
    u8 last_search_range_h;
    u8 pre_large_mv_pct;
} config_intern_info_t;

typedef struct
{
    seq_reg_cfg_t seq_reg_cfg;
    config_intern_info_t config_intern_info;
    void *p_frame_param;
} seq_reg_param_t;

typedef struct
{
    u8 is_intra;
    u8 ref_buf_map_available;
    u8 deflicker_force_gop_enable;
    u8 is_re_encode;
    u16 iso_level;
    u32 last_frame_bw;
    u8 profile_idc;
    u32 y_dc;
} config_update_reg_in_t;

typedef struct
{
    u16 pre_frame_grad;
    u16 cur_frame_grad;
    u8 large_mv_percent;
    u32 y_dc;
    u16 pic_luma;
} rc_fw_frame_dump_t;

#endif
