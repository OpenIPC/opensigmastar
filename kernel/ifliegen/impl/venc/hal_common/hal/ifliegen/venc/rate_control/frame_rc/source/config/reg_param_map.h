#ifndef _REG_PARAM_MAP_H_
#define _REG_PARAM_MAP_H_

typedef struct _frame_param_ frame_param_t;

#include "ms_platform.h"

typedef struct
{
    u8 bandwidth_level;
    u8 motion_sad_level_lut_1x[16];
    u8 motion_sad_level_lut_32x[16];
    u8 gain_by_motion_lut[17];
    u8 gain_by_motion_lut_low[17];
} app_reg_cfg_t;

typedef struct
{
    u16 lambda_lut[64];
    u8 custm_gradient_lut[16];
    u8 custm_delta_qp_lut[17];
    u8 ctufw_lut_reserved[3];
} __attribute__((aligned(4))) ctufw_lut_t;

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
    u16 fw_rc_skip_penalty_stren;
    u8 fw_rc_reserved_1[2];
    u8 fw_rc_motion_sad_level_lut[16];
    u8 fw_rc_ctrlmap_en;
    u8 fw_rc_reserved_2;
    u8 fw_rc_gain_by_motion_lut[17];
    u8 fw_rc_qp_for_lambda_offset_lut[17];
    u8 fw_rc_hvs_byluma_en;
    u8 fw_rc_hvs_lumagain[17];
    u8 fw_rc_reserved_3[2];
    u32 fw_rc_grad_ex_byy;
    u8 fw_rc_hvs_remap_bymot_coe;
    u8 fw_rc_hvs_remap_endclip;
    u8 fw_rc_hvs_remap_en;
    u8 fw_rc_hvs_remap[9];
    u8 fw_rc_split_penalty_stren;
    u8 fw_rc_split_penalty_sad_thr;
    u8 fw_rc_riscv_log_dump_en;
    u8 fw_rc_motion_level_delay_avg;
    u8 fw_rc_region_weight_en;
    u8 fw_rc_region_weight_lut[20];
    u8 reg_ven_rc_grad_hist_calc_en;
    u8 fw_rc_reserved_4[2];
    u8 fw_rc_rdoq_blk_adjust_en;
    u8 fw_rc_qpadjust_stren_byqp_th0;
    u8 fw_rc_qpadjust_stren_byqp_th1;
    u8 fw_rc_qpadjust_stren_byqp_th2;
    s32 fw_rc_pre_acc_delta_qp_cu32;
    s32 fw_rc_pre_acc_delta_qp_cu16;
    u8 fw_rc_false_contour_detect_en;
    u8 fw_rc_reserved[191];
} __attribute__((aligned(4))) ctufw_rc_param_t;

struct _frame_param_
{
    ctufw_lut_t ctufw_lut __attribute__((aligned(4)));
    ctufw_rc_param_t ctufw_rc_param __attribute__((aligned(4)));
} __attribute__((aligned(4)));

typedef struct _frame_param_ frame_param_t;

extern frame_param_t regparam;

extern seq_reg_t regcfg;

extern app_reg_cfg_t app_regcfg;

#endif
