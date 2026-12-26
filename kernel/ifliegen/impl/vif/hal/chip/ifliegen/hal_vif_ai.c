#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "hal_vif_datatype_pub.h"
#include "hal_vif_datatype.h"
#include "drv_vif_datatype.h"
#include "reg_vif_ai0.h"
#include "hal_vif_ai_datatype.h"
#include "hal_vif_ai.h"
#include "hal_vif.h"

#define VIF_AI_WBG_GAIN_MAX      0x1FFF
#define VIF_AI_WBG_GAIN_UNIT     0x400
#define VIF_AI_WBG_CLIP_MAX      0xFFF
#define VIF_AI_WBG_GAIN(gain)    ((gain) > VIF_AI_WBG_GAIN_MAX ? VIF_AI_WBG_GAIN_MAX : (gain))

void HAL_VIF_AiPipeFmtSet(u8 pipe, u8 bayer_id, u16 width, u16 height)
{
    volatile reg_isp_vif_ai0 *ai0Handle = HAL_VIF_GetHandle(E_VIF_HANDLE_VIF_AI0);

    if (bayer_id == 2)
    {
        bayer_id = 3;
    }
    else if (bayer_id == 3)
    {
        bayer_id = 2;
    }
    switch (pipe)
    {
        case 1:
        case 3:
            ai0Handle->reg_vif_ai_sensor_array = bayer_id;
            ai0Handle->reg_vif_ai_width_m1     = width - 1;
            ai0Handle->reg_vif_ai_height_m1    = height - 1;
            break;
        case 2:
        case 7:
            ai0Handle->reg_vif_ai_sensor_array_1 = bayer_id;
            ai0Handle->reg_vif_ai_width_m1_1     = width - 1;
            ai0Handle->reg_vif_ai_height_m1_1    = height - 1;
            break;
        default:
            break;
    }
}

void HAL_VIF_AiPipeFmtSetForIsp(u8 pipe, u8 bayer_id)
{
    volatile reg_isp_vif_ai0 *ai0Handle = HAL_VIF_GetHandle(E_VIF_HANDLE_VIF_AI0);

    switch (pipe)
    {
        case 1:
        case 3:
            ai0Handle->reg_vif_ai_sensor_array = bayer_id;
            break;
        case 2:
        case 7:
            ai0Handle->reg_vif_ai_sensor_array_1 = bayer_id;
            break;
        default:
            break;
    }
}

void HAL_VIF_AeGainSetP3(aegcfg_t *cfg)
{
    volatile reg_isp_vif_ai0 *ai0Handle = HAL_VIF_GetHandle(E_VIF_HANDLE_VIF_AI0);

    if (cfg)
    {
        ai0Handle->reg_ae_en     = cfg->aeg_en;
        ai0Handle->reg_ae_gain   = cfg->dgain & 0xFFFF;
        ai0Handle->reg_ae_gain_1 = (cfg->dgain >> 16) & 0xFFFF;
    }
}

void HAL_VIF_AeGainSetP7(aegcfg_t *cfg)
{
    volatile reg_isp_vif_ai0 *ai1Handle = HAL_VIF_GetHandle(E_VIF_HANDLE_VIF_AI0);

    if (cfg)
    {
        ai1Handle->reg_ae_en_1     = cfg->aeg_en;
        ai1Handle->reg_ae_gain_0_1 = cfg->dgain & 0xFFFF;
        ai1Handle->reg_ae_gain_1_1 = (cfg->dgain >> 16) & 0xFFFF;
    }
}

void HAL_VIF_WbGainSetP3(wbgcfg_t *cfg)
{
    volatile reg_isp_vif_ai0 *ai0Handle = HAL_VIF_GetHandle(E_VIF_HANDLE_VIF_AI0);

    if (cfg)
    {
        ai0Handle->reg_wbg_en_1        = cfg->wbg_en;
        ai0Handle->reg_wbg_dither_en_1 = cfg->dither;
        if (cfg->IsHdr)
        {
            ai0Handle->reg_wbg_gain_int_0_1   = VIF_AI_WBG_GAIN_UNIT;
            ai0Handle->reg_wbg_offset_int_0_1 = 0;
            ai0Handle->reg_wbg_gain_int_1_1   = VIF_AI_WBG_GAIN_UNIT;
            ai0Handle->reg_wbg_offset_int_1_1 = 0;
            ai0Handle->reg_wbg_gain_int_2_1   = VIF_AI_WBG_GAIN_UNIT;
            ai0Handle->reg_wbg_offset_int_2_1 = 0;
            ai0Handle->reg_wbg_gain_int_3_1   = VIF_AI_WBG_GAIN_UNIT;
            ai0Handle->reg_wbg_offset_int_3_1 = 0;
        }
        else
        {
            ai0Handle->reg_wbg_gain_int_0_1   = VIF_AI_WBG_GAIN(cfg->r_gain);
            ai0Handle->reg_wbg_offset_int_0_1 = cfg->r_offset;
            ai0Handle->reg_wbg_gain_int_1_1   = VIF_AI_WBG_GAIN(cfg->gr_gain);
            ai0Handle->reg_wbg_offset_int_1_1 = cfg->gr_offset;
            ai0Handle->reg_wbg_gain_int_2_1   = VIF_AI_WBG_GAIN(cfg->b_gain);
            ai0Handle->reg_wbg_offset_int_2_1 = cfg->b_offset;
            ai0Handle->reg_wbg_gain_int_3_1   = VIF_AI_WBG_GAIN(cfg->gb_gain);
            ai0Handle->reg_wbg_offset_int_3_1 = cfg->gb_offset;
        }
        ai0Handle->reg_wbg_clip_ub_0_1 = VIF_AI_WBG_CLIP_MAX;
        ai0Handle->reg_wbg_clip_ub_1_1 = VIF_AI_WBG_CLIP_MAX;
        ai0Handle->reg_wbg_clip_ub_2_1 = VIF_AI_WBG_CLIP_MAX;
        ai0Handle->reg_wbg_clip_ub_3_1 = VIF_AI_WBG_CLIP_MAX;
    }
}

void HAL_VIF_WbGainSetP7(wbgcfg_t *cfg)
{
    volatile reg_isp_vif_ai0 *ai1Handle = HAL_VIF_GetHandle(E_VIF_HANDLE_VIF_AI0);

    if (cfg)
    {
        ai1Handle->reg_wbg_en_1        = cfg->wbg_en;
        ai1Handle->reg_wbg_dither_en_1 = cfg->dither;
        if (cfg->IsHdr)
        {
            ai1Handle->reg_wbg_gain_int_0_1   = VIF_AI_WBG_GAIN_UNIT;
            ai1Handle->reg_wbg_offset_int_0_1 = 0;
            ai1Handle->reg_wbg_gain_int_1_1   = VIF_AI_WBG_GAIN_UNIT;
            ai1Handle->reg_wbg_offset_int_1_1 = 0;
            ai1Handle->reg_wbg_gain_int_2_1   = VIF_AI_WBG_GAIN_UNIT;
            ai1Handle->reg_wbg_offset_int_2_1 = 0;
            ai1Handle->reg_wbg_gain_int_3_1   = VIF_AI_WBG_GAIN_UNIT;
            ai1Handle->reg_wbg_offset_int_3_1 = 0;
        }
        else
        {
            ai1Handle->reg_wbg_gain_int_0_1   = VIF_AI_WBG_GAIN(cfg->r_gain);
            ai1Handle->reg_wbg_offset_int_0_1 = cfg->r_offset;
            ai1Handle->reg_wbg_gain_int_1_1   = VIF_AI_WBG_GAIN(cfg->gr_gain);
            ai1Handle->reg_wbg_offset_int_1_1 = cfg->gr_offset;
            ai1Handle->reg_wbg_gain_int_2_1   = VIF_AI_WBG_GAIN(cfg->b_gain);
            ai1Handle->reg_wbg_offset_int_2_1 = cfg->b_offset;
            ai1Handle->reg_wbg_gain_int_3_1   = VIF_AI_WBG_GAIN(cfg->gb_gain);
            ai1Handle->reg_wbg_offset_int_3_1 = cfg->gb_offset;
        }
        ai1Handle->reg_wbg_clip_ub_0_1 = VIF_AI_WBG_CLIP_MAX;
        ai1Handle->reg_wbg_clip_ub_1_1 = VIF_AI_WBG_CLIP_MAX;
        ai1Handle->reg_wbg_clip_ub_2_1 = VIF_AI_WBG_CLIP_MAX;
        ai1Handle->reg_wbg_clip_ub_3_1 = VIF_AI_WBG_CLIP_MAX;
    }
}

void HAL_VIF_OgoCfgSetP3(ogocfg_t *cfg)
{
    volatile reg_isp_vif_ai0 *ai0Handle = HAL_VIF_GetHandle(E_VIF_HANDLE_VIF_AI0);

    if (cfg)
    {
        ai0Handle->reg_ogo_en           = cfg->ogo_en;
        ai0Handle->reg_wbg_dither_en    = cfg->dither;
        ai0Handle->reg_ogo_r_gain       = cfg->r_gain;
        ai0Handle->reg_ogo_gr_gain      = cfg->gr_gain;
        ai0Handle->reg_ogo_gb_gain      = cfg->gb_gain;
        ai0Handle->reg_ogo_b_gain       = cfg->b_gain;
        ai0Handle->reg_ogo_r_ofst       = cfg->r_ofst;
        ai0Handle->reg_ogo_gr_ofst      = cfg->gr_ofst;
        ai0Handle->reg_ogo_gb_ofst      = cfg->gb_ofst;
        ai0Handle->reg_ogo_b_ofst       = cfg->b_ofst;
        ai0Handle->reg_ogo_r_ofst_post  = cfg->r_ofst_post;
        ai0Handle->reg_ogo_gr_ofst_post = cfg->gr_ofst_post;
        ai0Handle->reg_ogo_gb_ofst_post = cfg->gb_ofst_post;
        ai0Handle->reg_ogo_b_ofst_post  = cfg->b_ofst_post;
    }
}

void HAL_VIF_OgoCfgSetP7(ogocfg_t *cfg)
{
    volatile reg_isp_vif_ai0 *ai1Handle = HAL_VIF_GetHandle(E_VIF_HANDLE_VIF_AI0);

    if (cfg)
    {
        ai1Handle->reg_ogo_en_1           = cfg->ogo_en;
        ai1Handle->reg_wbg_dither_en_1    = cfg->dither;
        ai1Handle->reg_ogo_r_gain_1       = cfg->r_gain;
        ai1Handle->reg_ogo_gr_gain_1      = cfg->gr_gain;
        ai1Handle->reg_ogo_gb_gain_1      = cfg->gb_gain;
        ai1Handle->reg_ogo_b_gain_1       = cfg->b_gain;
        ai1Handle->reg_ogo_r_ofst_1       = cfg->r_ofst;
        ai1Handle->reg_ogo_gr_ofst_1      = cfg->gr_ofst;
        ai1Handle->reg_ogo_gb_ofst_1      = cfg->gb_ofst;
        ai1Handle->reg_ogo_b_ofst_1       = cfg->b_ofst;
        ai1Handle->reg_ogo_r_ofst_post_1  = cfg->r_ofst_post;
        ai1Handle->reg_ogo_gr_ofst_post_1 = cfg->gr_ofst_post;
        ai1Handle->reg_ogo_gb_ofst_post_1 = cfg->gb_ofst_post;
        ai1Handle->reg_ogo_b_ofst_post_1  = cfg->b_ofst_post;
    }
}

void HAL_VIF_IqUpdateStopP23(u8 en)
{
    volatile reg_isp_vif_ai0 *ai0Handle = HAL_VIF_GetHandle(E_VIF_HANDLE_VIF_AI0);

    ai0Handle->reg_vif_ai_reg_upd_stop_p1 = en;
}

void HAL_VIF_IqUpdateStopP67(u8 en)
{
}

void HAL_VIF_IqCfgUpdateMode(VIF_StaUpdateCfg_t *sta_cfg)
{
    volatile reg_isp_vif_ai0 *ai0Handle = HAL_VIF_GetHandle(E_VIF_HANDLE_VIF_AI0);

    ai0Handle->reg_vif_ai_reg_upd_md       = sta_cfg->update_mode;
    ai0Handle->reg_vif_ai_reg_upd_sync_sig = 1;
}
