#ifndef _HAL_VIF_AI_DATATYPE_H_
#define _HAL_VIF_AI_DATATYPE_H_


#include "cam_os_wrapper.h"
#include "drv_types.h"

typedef struct
{
    u16 aeg_en;
    u32 dgain;
} aegcfg_t;

typedef struct
{
    u16 wbg_en;
    u16 IsHdr;
    u16 dither;
    u16 r_gain;
    u16 r_offset;
    u16 gr_gain;
    u16 gr_offset;
    u16 b_gain;
    u16 b_offset;
    u16 gb_gain;
    u16 gb_offset;
} wbgcfg_t;

typedef struct
{
    u16 ogo_en;
    u16 dither;
    u16 r_gain;
    u16 gr_gain;
    u16 gb_gain;
    u16 b_gain;
    u16 r_ofst;
    u16 gr_ofst;
    u16 gb_ofst;
    u16 b_ofst;
    u16 r_ofst_post;
    u16 gr_ofst_post;
    u16 gb_ofst_post;
    u16 b_ofst_post;
} ogocfg_t;

typedef struct
{
    u8 bcs_ratio;
    u8 bcs_sft;
    u8 bcs_coef0_0;
    u8 bcs_coef0_1;
    u8 bcs_coef0_2;
    u8 bcs_coef0_3;
    u8 bcs_coef1_0;
    u8 bcs_coef1_1;
    u8 bcs_coef1_2;
    u8 bcs_coef1_3;
} scalercfg_t;

typedef struct
{
    u8 log_en;
    u8 log_adj_0;
    u8 log_adj_1;
    u8 log_adj_2;
    u8 log_out_0;
    u8 log_s_0;
    u8 log_out_1;
    u8 log_s_1;
    u8 log_out_2;
    u8 log_s_2;
    u8 log_out_3;
    u8 log_s_3;
    u8 log_out_4;
    u8 log_s_4;
    u8 log_out_5;
    u8 log_s_5;
    u8 log_out_6;
    u8 log_s_6;
    u8 log_out_7;
    u8 log_s_7;
    u8 log_out_8;
    u8 log_s_8;
    u8 log_out_9;
    u8 log_s_9;
    u8 log_out_10;
    u8 log_s_10;
    u8 log_out_11;
    u8 log_s_11;
    u8 log_out_12;
    u8 log_s_12;
    u8 log_out_13;
    u8 log_s_13;
    u8 log_out_14;
    u8 log_s_14;
    u8 log_out_15;
    u8 log_s_15;
    u8 log_out_16;
    u8 log_s_16;
    u8 log_out_17;
    u8 log_s_17;
    u8 log_out_18;
    u8 log_s_18;
    u8 log_out_19;
    u8 log_s_19;
    u8 log_out_20;
    u8 log_s_20;
    u8 log_out_21;
    u8 log_s_21;
    u8 log_out_22;
    u8 log_s_22;
    u8 log_out_23;
    u8 log_s_23;
    u8 log_out_24;
    u8 log_s_24;
    u8 log_out_25;
    u8 log_s_25;
    u8 log_out_26;
    u8 log_s_26;
    u8 log_out_27;
    u8 log_s_27;
    u8 log_out_28;
    u8 log_s_28;
    u8 log_out_29;
    u8 log_s_29;
    u8 log_out_30;
    u8 log_s_30;
    u8 log_out_31;
    u8 log_s_31;
    u8 log_out_32;
    u8 log_s_32;
    u8 log_out_33;
    u8 log_s_33;
    u8 log_out_34;
    u8 log_s_34;
    u8 log_out_35;
} log12to8cfg_t;

typedef struct
{
    u8 update_mode;
    u8 update_sync_sig;
} VIF_StaUpdateCfg_t;

typedef struct
{
    u8 cfa_en;
    u8 in_bayer_id;
    u8 out_bayer_id;
} VIF_CfaSetCfg_t;

typedef struct
{
    ogocfg_t *ogocfg0;
    ogocfg_t *ogocfg1;
    aegcfg_t *aegcfg0;
    aegcfg_t *aegcfg1;
    wbgcfg_t *wbgcfg0;
    wbgcfg_t *wbgcfg1;
} VIF_IqCfg_t;

#endif
