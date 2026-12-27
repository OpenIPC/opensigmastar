#ifndef _SEQ_REG_H_
#define _SEQ_REG_H_


#include "ms_platform.h"
#include "ss_defloat_param.h"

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
    u8 reg_ven_cur_face_mode;
    u8 reg_ven_cur_face_flag_en;
    u8 reg_ven_riscv_gop_en;
    u8 reg_ven_cur_gop_flag_en;
    u16 reg_ven_gop_alpha_thr;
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
    unsigned int : 16;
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
    u16 reg_hevc_dc_planar_grad_thr_max;
    u8 reg_hevc_virtual_cu64_en;
    u8 reg_hevc_cu16_delta_qp_en;
    s8 reg_hevc_intra_dc_fast_penalty_cu8;
    s8 reg_hevc_intra_dc_fast_penalty_cu16;
    s8 reg_hevc_intra_dc_fast_penalty_cu32;
    s8 reg_hevc_intra_dc_full_penalty_cu8;
    s8 reg_hevc_intra_dc_full_penalty_cu16;
    s8 reg_hevc_intra_dc_full_penalty_cu32;
    u8 reg_hevc_sao_skip_sad_thr;
    u8 reg_hevc_cu32_qpadj_use_dc;
    u8 reg_hevc_cu16_qpadj_use_dc;
    u8 reg_hevc_qpadj_hw_en;
    u8 reg_hevc_dct_coe_en;
} __attribute__((aligned(4))) hevc_param_t;

typedef struct
{
    u8 reg_avc_chroma_lambda_shift;
    s8 reg_avc_dbf_beta_div2;
    s8 reg_avc_dbf_alpha_div2;
    u8 reg_avc_dbf_idc;
    s8 reg_avc_intra_dc_fast_penalty;
    s8 reg_avc_intra_dc_full_penalty;
} __attribute__((aligned(4))) avc_param_t;

typedef struct
{
    u8 reg_ven_qpadj_inc_qpoffset0;
    u8 reg_ven_qpadj_inc_qpoffset1;
    u8 reg_ven_qpadj_dec_qpoffset0;
    u8 reg_ven_qpadj_dec_qpoffset1;
} ven_qpadj_param_t;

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
    ven_qpadj_param_t ven_qpadj_param;
    u8 reg_ven_hvs_by_hw_en;
    hevc_param_t hevc_param __attribute__((aligned(4)));
    avc_param_t avc_param __attribute__((aligned(4)));
} __attribute__((aligned(4))) seq_reg_t;

typedef struct
{
    u8 riscv_log_dump_en;
    char riscv_log_dump_path[128];
} seq_cfg_out_t;

#endif
