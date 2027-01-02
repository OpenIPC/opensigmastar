#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFORD_VENC_RATE_CONTROL_SOURCE_FRAME_RC_SS_RC_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFORD_VENC_RATE_CONTROL_SOURCE_FRAME_RC_SS_RC_H_

#include "cam_os_wrapper.h"
#include "ms_platform.h"
#include "ss_rc_enc.h"
#include "ss_rc_fw_util.h"
#include "ss_rc_reg.h"
#include "ss_rc_rmodel_stru.h"

enum rc_mode_type
{
    FIXQP = -1,
    CBR = 0,
    VBR = 1,
    AVBR = 2,
    CVBR = 3,
};

enum deflicker_mode
{
    DEFLICKER_OFF = 0,
    DEFLICKER_HW_wRC = 1,
    DEFLICKER_RC = 2,
};

enum rc_lambda_cal_alg
{
    LAMBDA_FIXED = 0,
    LAMBDA_I_P_ADAPT = 1,
    LAMBDA_ONLY_I_ADAPT = 2,
    LAMBDA_ALG_DECIDED_BY_RC = 3,
};

enum rc_adv_options
{
    RC_ADV_OPTION_RESTRICT_BIT_WEIGHT = 1,
    RC_ADV_OPTION_BIT_TOLERANCE_RESVD = 2,
    RC_ADV_OPTION_MOTION_TREND_QUALUTY = 4,
    RC_ADV_OPTION_BITS_BUMPY_DETECT = 8,
};

enum avbr_bitrate_mode_type
{
    AVBR_DEFAULT_BITRATE_MODE = 0,
    AVBR_UNCONSTRAINED_BITRATE_MODE = 1,
};

typedef struct
{
    u32 rc_log_ctrl;
} rc_ctrl_t;

struct rc_rational
{
    int num;
    int den;
};

typedef struct rc_rational rc_rational_t;

typedef struct
{
    int en_dump_param;
    char *dump_file;
} rc_dump_t;

typedef struct
{
    int codec_type;
    u32 pic_width;
    u32 pic_height;
} enc_param_t;

typedef struct
{
    u32 lambda_cal_alg;
    u32 lambda_factor_i;
    u32 lambda_factor_p;
} enc_advance_param_t;

typedef struct
{
    s32 intra_period;
    u32 intra_qp;
    rc_rational_t frame_rate;
    u32 gop_size;
    fw_gop_entry_t gop_entry[8];
} gop_param_t;

typedef struct
{
    u8 md_bound_en;
    u8 md_upper_bound;
    u8 md_lower_bound;
} md_param_t;

typedef struct
{
    u8 change_pos;
    u8 min_still_percent;
    u8 max_still_qp;
    u8 md_sensitivity;
    u8 md_response_speed;
    u8 md_down_speed_ratio;
    u8 still_bitrate_compensate;
    u8 avbr_bitrate_mode;
} avbr_param_t;

typedef struct
{
    u32 long_term_stats_time;
    u32 long_term_max_bitrate;
    u32 long_term_min_bitrate;
    u32 short_term_stats_time;
    u32 max_bit_rate;
    u32 extra_bit_percent;
} cvbr_param_t;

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
} lambda_param_t;

typedef struct
{
    u8 deflicker_mode;
    u8 deflicker_rc_strength;
    u8 deflicker_hw_strength;
    u8 deflicker_min_intra_bit_ratio;
    u8 deflicker_max_ip_dec_qp;
    u8 deflicker_max_ip_inc_qp;
    u8 deflicker_min_intra_bit_ratio_ex;
} deflicker_rc_param_t;

typedef struct
{
    s32 rc_mode;
    s32 avbr_bitrate_mode;
    u32 target_rate;
    u32 bit_tolerance;
    u32 initial_delay;
    u32 initial_buf_level;
    s32 rc_init_qp;
    u32 change_pos;
    u32 min_still_percent;
    u32 md_sensitivity;
    u32 md_response_speed;
    u32 md_down_speed_ratio;
    u32 still_bitrate_compensate;
    u32 max_inc_qp;
    u32 max_dec_qp;
    u8 md_bound_en;
    u8 md_upper_bound;
    u8 md_lower_bound;
    u32 motion_ada_delta_qp;
} frame_lv_param_t;

typedef struct
{
    u32 min_qp;
    u32 max_qp;
    u32 min_i_qp;
    u32 max_i_qp;
    s32 ip_qp_delta;
    u32 max_ip_prop;
    u32 max_i_size_bit;
    u32 max_p_size_bit;
    u32 max_frame_size_bit;
    u32 i_bit_refer_pre_period;
    u32 min_ip_model_bpp_ratio;
    u32 deflicker_mode;
    u32 deflicker_min_intra_bit_ratio;
    u32 deflicker_max_ip_dec_qp;
    u32 deflicker_max_ip_inc_qp;
    u32 deflicker_min_intra_bit_ratio_ex;
    u32 advance_options;
    u32 quality_style;
} frame_lv_advance_param_t;

typedef struct
{
    u8 sad_h_sc_mode;
    u8 sad_v_sc_mode;
} md_sad_param_t;

typedef struct
{
    rc_ctrl_t rc_ctrl;
    rc_dump_t rc_dump;
    enc_param_t enc_param;
    enc_advance_param_t enc_advance_param;
    gop_param_t gop_param;
    frame_lv_param_t frame_lv_param;
    frame_lv_advance_param_t frame_lv_advance_param;
    int para_changed;
    cvbr_param_t cvbr_param;
} seq_t;

typedef struct
{
    int num_pixel_in_pic;
    FLOAT_T avg_bpp;
    int para_changed_in_period;
    int max_md_percentage_in_seq;
    FLOAT_T seq_md_percentage;
    FLOAT_T period_md_percentage;
    int cur_frame_rc_mode;
    int pre_period_md_info;
    FLOAT_T seq_period_md_info;
    cvbr_param_t cur_cvbr_param;
    int lambda_factor_offset;
    int cur_alloc_pic_bits;
} frame_seq_param_t;

typedef struct
{
    u32 frame_num;
    int curr_gop_idx;
    int curr_idx_in_intraperiod;
    int curr_intraperiod_pos;
    int scene_frame_idx;
    int scene_status;
    int alpha_blend_indicate_pos;
} seq_pos_param_t;

typedef struct
{
    FLOAT_T scope_bit_left;
    FLOAT_T avg_bit_tolerance;
    FLOAT_T period_inter_frame_left;
    FLOAT_T scope_bit_tolerance_left;
    FLOAT_T intra_max_bit;
    FLOAT_T inter_max_bit[8];
    FLOAT_T inter_frame_left[8];
    int scope_i_bits;
    int scope_p_bits;
    FLOAT_T scope_avg_p_bpp;
} rc_bit_clip_t;

typedef struct
{
    int avg_pic_bit;
    int max_I_pic_bit;
    int xmit_pic_bit;
    int intra_xmit_pic_bit;
    int inter_xmit_pic_bit[8];
    int max_I_size_ratio;
    int pre_qp;
    int pre_intra_qp;
    int pre_inter_qp_diff_accumulate;
    int pre_inter_qp_min;
    int pre_inter_qp_max;
    int pre_inter_qp_total;
    int pre_intra_bits;
    int pre_intra_Gmb;
    rc_bit_clip_t bit_clip;
    FLOAT_T vbr_overflow_weight;
    int vbr_max_pic_bit;
    FLOAT_T min_still_percent;
    FLOAT_T md_level;
    FLOAT_T still_percent;
    FLOAT_T max_motion_percent;
    FLOAT_T buffer_weight;
    int buf_level;
    int init_level;
    int buf_size;
    int prevent_overflow_shift;
    int real_buf_level;
    int underflow_num;
    int qp_trend_limit;
} rc_buf_model_t;

typedef struct
{
    u32 avbr_md_upper_bound;
    u32 avbr_md_lower_bound;
    FLOAT_T md_alpha_coef;
    FLOAT_T md_down_ratio;
    FLOAT_T still_grad_upper_bound;
    FLOAT_T still_grad_lower_bound;
} rc_avbr_group_t;

typedef struct
{
    s64 long_term_buf_size;
    s64 long_term_curr_level;
    s64 long_term_max_level;
    s64 long_term_min_level;
    s64 long_term_use_short_max_level;
    s64 long_term_reset_level;
    s32 long_term_max_pic_bit;
    u32 long_term_max_bitrate;
    s32 long_term_clip_max_pic_bit;
    u32 short_term_period;
    u32 long_term_period;
    s32 short_term_bits_error_accum;
    u32 grad_div_coef;
    FLOAT_T max_grad_percent;
    int long_term_state;
    u8 short_term_update_flag;
    u8 long_term_reset_flag;
    u8 use_pre_rest_rate;
    u32 short_term_frame_num;
    u32 long_term_frame_num;
    u32 long_term_clip_max_bitrate;
} rc_cvbr_group_t;

typedef struct
{
    u8 detect_flag;
    u8 motion_trend_cnt;
    u8 qp_raise_trend_cnt;
    int last_md_percentage;
} motion_trend_t;

typedef struct
{
    int pic_block32_cnt;
    s8 md_percentage;
} md_percent_param_t;

typedef struct
{
    int bits_deviate_cnt;
    int alloc_bits;
    int enc_bits;
    int model_unstable_cnt;
} bits_deviate_model_t;

typedef struct
{
    int pre_enc_bits;
    u8 bumpy_detect_flag;
    u8 bumpy_cnt;
    u8 is_bumpy;
} bits_bumpy_model_t;

typedef struct
{
    u16 prev_pic_luma;
    s8 luma_scene_chg_flag;
    s8 luma_scene_chg_dqp;
} luma_scene_model_t;

typedef struct
{
    u8 ip_qp_delta_ada;
    u8 reserved_pic_adapt_param[31];
} pic_adapt_param_t;

typedef struct
{
    frame_seq_param_t frame_seq_param;
    seq_pos_param_t seq_pos_param;
    r_model_group_t r_model_group;
    rc_buf_model_t rc_buf_model;
    rdq_model_group_t rdq_model_group;
    rc_grad_iqp_model_t iQP_model;
    rc_avbr_group_t rc_avbr_group;
    int rc_state;
    int rc_unstable_flag;
    char sz_float[4][8];
    rc_cvbr_group_t rc_cvbr_group;
    motion_trend_t motion_trend;
    int max_inc_qp;
    int max_dec_qp;
    bits_deviate_model_t bits_deviate_model;
    bits_bumpy_model_t bits_bumpy_model;
} temp_t;

typedef struct
{
    seq_t seq;
    temp_t temp;
} seq_param_t;

typedef struct
{
    int roi_qp_map_en;
    int roi_qp_mode;
    int roi_cnt;
} roi_map_param_t;

typedef struct
{
    u16 sad_hist[10];
    u8 sad_hist_available;
} md_sad_hist_param_t;

typedef struct
{
    u8 user_slice_qp;
    u32 user_target_bits;
} ubr_pic_param_t;

typedef struct
{
    roi_map_param_t roi_map_param;
    int is_intra;
    int enc_order_in_gop;
    int qp_offset;
    int pic_grad_ex;
    int md_percentage;
    int iso_level;
    int ip_qp_delta;
} pic_init_in_t;

typedef struct
{
    int pic_qp;
    int pic_target_bit;
    int hrd_buf_size;
    int hrd_buf_level;
    int ifbc_lv0_flag;
    int allow_hw_deflicker_flag;
} pic_init_out_t;

typedef struct
{
    int avg_qp;
    int avg_qp_precision;
    int qp_pic_bit;
    int real_pic_bit;
    s64 real_dist;
    int frm_skip_flag;
    int skip_rate;
    int pic_grad_curr;
} pic_end_in_t;

typedef struct
{
    int filter_bytes_size;
} pic_end_out_t;

typedef struct
{
    pic_init_in_t init_in;
    pic_init_out_t init_out;
    pic_end_in_t end_in;
    pic_end_out_t end_out;
} pic_param_t;

typedef struct
{
    int scaling_list_mode;
} io_param_t;

typedef struct
{
    seq_param_t seq_param;
    seq_reg_param_t seq_reg_param;
} venc_rc_seq_param_t;

int ss_rc_init(seq_param_t *seq_param, int codec_type);

int ss_rc_seq_init(seq_param_t *seq_param);

int ss_rc_seq_change(seq_param_t *seq_param);

int ss_rc_pic_init(seq_param_t *seq_param, pic_param_t *pic_param, io_param_t *io_param);

int ss_rc_pic_end(seq_param_t *seq_param, pic_param_t *pic_param);

int ss_rc_get_pic_bits_from_qp(seq_param_t *seq_param, int qp);

int ss_rc_get_bpp_lut(seq_param_t *seq_param, int is_intra, int pic_qp, int ctu_pic_min_qp, int ctu_pic_max_qp, u16 *bpp_LUT, int *bpp_shift);

int ss_rc_get_lambda_lut(seq_param_t *seq_param, int is_intra, int pic_qp, int cu_inc_deltaQp, int cu_dec_deltaQp, u16 *lambda_LUT);

int ss_rc_get_hevc_lambda_setting(seq_param_t *seq_param, int is_intra, int qp, int chromaWeight_percent, int chroma_qp_offset, lambda_param_t *lambda_param);

int ss_rc_get_avc_lambda_setting(seq_param_t *seq_param, int is_intra, int qp, int chromaWeight_percent, int chroma_qp_offset, lambda_param_t *lambda_param);

int ss_rc_get_av1_lambda_setting(seq_param_t *seq_param, int is_intra, int qp, int chromaWeight_percent, lambda_param_t *lambda_param);

#endif
