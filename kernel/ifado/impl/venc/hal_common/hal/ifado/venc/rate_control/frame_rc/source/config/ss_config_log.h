#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_RATE_CONTROL_FRAME_RC_SOURCE_CONFIG_SS_CONFIG_LOG_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_RATE_CONTROL_FRAME_RC_SOURCE_CONFIG_SS_CONFIG_LOG_H_

#include "../../../source/frame_rc/ss_rc.h"
#include "../../../../sstar_v5/venc/inc/hal_venc_common.h"

#define SS_CONFIG_DUMP_BUF_SIZE 0x2800

enum config_map_type
{
    CFG_TYPE_BOOL      = 0,
    CFG_TYPE_U8        = 1,
    CFG_TYPE_S8        = 2,
    CFG_TYPE_U16       = 3,
    CFG_TYPE_S16       = 4,
    CFG_TYPE_U32       = 5,
    CFG_TYPE_S32       = 6,
    CFG_TYPE_U8_ARRAY  = 7,
    CFG_TYPE_U16_ARRAY = 8,
    CFG_TYPE_U32_ARRAY = 9,
};

enum config_group_type
{
    CFG_GROUP_NONE           = -1,
    CFG_GROUP_CHANNEL        = 0,
    CFG_GROUP_GOP            = 1,
    CFG_GROUP_RC_ADVANCE     = 2,
    CFG_GROUP_AVBR_STILL     = 3,
    CFG_GROUP_AVBR           = 4,
    CFG_GROUP_CVBR           = 5,
    CFG_GROUP_DEFLICKER      = 6,
    CFG_GROUP_REG_CTURC      = 50,
    CFG_GROUP_REG_PENALTY    = 51,
    CFG_GROUP_REG_SCALING    = 52,
    CFG_GROUP_REG_DEFLOAT    = 53,
    CFG_GROUP_REG_HEVC       = 54,
};

typedef struct
{
    char *name;
    void *place;
    int   type;
    int   default_value;
    int   param_limits;
    int   min_limit;
    int   max_limit;
    u16   array_size;
    int   group;
} config_mapping_t;

extern s8                  g_seq_channel_id;
extern enc_advance_param_t lambda_factor_params[3];
extern seq_t               seqparams;
extern app_reg_cfg_t       app_regcfg;
extern seq_reg_t           regcfg;
extern frame_param_t       regparam;
extern config_mapping_t    rc_param_map[];
extern config_mapping_t    reg_map[];

typedef int (*ss_config_print_func)(void *fd, const char *fmt, ...);

void bpplut2hwreg(ST_HalVencHwReg *hw_reg, u16 *bpp_lut, u8 bpp_shift);

void lambdacfg2hwreg(ST_HalVencHwReg *hw_reg, ven_lambda_t *lambda_param);

void regcfg2hwreg(ST_HalVencHwReg *hw_reg, seq_reg_t *seq_reg);

void ss_config_get_rc_default_params(seq_param_t *seq_param, char *buf, int buf_size, int is_init);

void ss_config_get_reg_default_params(ST_HalVencHwReg *hw_reg, seq_reg_t *seq_reg, seq_reg_param_t *seq_reg_param, char *buf, int buf_size, int is_init);

void ss_config_get_default_params(seq_param_t *seq_param, seq_reg_param_t *seq_reg_param, ST_HalVencHwReg *hw_reg, char *buf, int channel_id, int is_init);

void config_update_dynamic_reg_params(seq_param_t *seq_param, ST_HalVencHwReg *hw_reg, seq_reg_param_t *seq_reg_param, pic_init_out_t *init_out, config_update_reg_in_t *reg_in, rc_fw_frame_dump_t *frame_dump);

void config_set_reg_with_user_params(seq_param_t *seq_param, ST_HalVencHwReg *hw_reg);

void ss_config_update_reg_params(seq_param_t *seq_param, ST_HalVencHwReg *hw_reg, seq_reg_param_t *seq_reg_param, pic_init_out_t *init_out, config_update_reg_in_t *reg_in, void *p_rc_fw_frame_dump);

int ss_config_show_ven_para_info(ss_config_print_func print_func, void *fd, venc_rc_seq_param_t *rc_seq_param, ST_HalVencHwReg *hw_reg);

int ss_config_dump_params(seq_param_t *seq_param, seq_reg_param_t *seq_reg_param, char *buf);

void config_parse_content(config_mapping_t *map, char *buf, int buf_size, int only_channel_id);

int config_init_params(config_mapping_t *map);

int config_test_params(config_mapping_t *map);

int config_dump_params_to_buf(config_mapping_t *map, char *buf, int buf_size, int is_append);

void set_hvs_level_adaptive(rc_fw_frame_dump_t *frame_dump, ctufw_rc_param_t *ctufw_rc_param);

void set_ip_qp_delta_adaptive(rc_fw_frame_dump_t *frame_dump, ctufw_rc_param_t *ctufw_rc_param, seq_param_t *seq_param);

#endif
