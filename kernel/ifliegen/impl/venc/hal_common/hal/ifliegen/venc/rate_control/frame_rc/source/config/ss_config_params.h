#ifndef _SS_CONFIG_PARAMS_H_
#define _SS_CONFIG_PARAMS_H_


#include "ms_platform.h"
#include "ss_rc.h"

typedef struct
{
    u8 seq_ifbc_level;
    u8 seq_hvs_level;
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
    u8 seq_rdoq_en;
    u8 seq_hevc_sdh_en;
    u8 seq_gain_by_motion_lut[17];
    u8 seq_gain_by_motion_lut_low[17];
} seq_reg_cfg_t;

typedef struct
{
    u8 pre_i_frame_deflicker_blend_en;
    u8 last_search_range_h;
    u8 pre_large_mv_pct;
    unsigned int : 8;
} config_intern_info_t;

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
} __attribute__((aligned(64))) config_update_reg_in_t;

typedef struct
{
    seq_reg_cfg_t seq_reg_cfg;
    unsigned int : 8;
    config_intern_info_t config_intern_info;
    void *p_frame_param;
} __attribute__((aligned(64))) seq_reg_param_t;

typedef struct
{
    seq_param_t seq_param __attribute__((aligned(8)));
    seq_reg_param_t seq_reg_param __attribute__((aligned(64)));
} __attribute__((aligned(64))) venc_rc_seq_param_t;

typedef struct
{
    venc_rc_seq_param_t stRcSeqParam __attribute__((aligned(64)));
    pic_param_t stPicParam;
    config_update_reg_in_t stUpdateRegIn __attribute__((aligned(64)));
} __attribute__((aligned(64))) venc_rc_param_t;

#endif
