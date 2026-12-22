#ifndef _CHIP_COMMON_AIO_HAL_COMMON_HAL_AUDIO_CONFIG_H_
#define _CHIP_COMMON_AIO_HAL_COMMON_HAL_AUDIO_CONFIG_H_

#include "hal_audio_common.h"

struct audio_card
{
    const char *name;
    const struct audio_ao_dev *ao_devs;
    const struct audio_ai_dev *ai_devs;
    int num_ao_devs;
    int num_ai_devs;
    const struct audio_i2sIf *i2sIfs;
    int num_i2sIfs;
    const struct audio_i2s *i2ss;
    int num_i2ss;
    const struct audio_dma *dmas;
    int num_dmas;
    const struct audio_dmic *dmics;
    int num_dmic;
    const struct audio_dts *dts;
};

struct audio_ao_dev
{
    int id;
    const struct audio_ao_dev_info *info;
    const struct audio_ao_dev_op *op;
};

struct audio_ai_dev
{
    int id;
    const struct audio_ai_dev_info *info;
    const struct audio_ai_dev_op *op;
};

struct audio_ao_dev_info
{
    int dma;
    int i2s_if;
    int i2s;
    int tdm;
    int atop_path;
    BOOL use_i2s;
    BOOL use_tdm;
    BOOL use_atop;
    const int (*mux_list_for_config_pcm)[2];
    int num_mux_config_pcm;
    const int (*mux_list_for_config_i2s)[2];
    int num_mux_config_i2s;
    const int *dpga_list;
    int num_dpga;
    BOOL use_mch;
    const struct audio_info_mch *info_mch;
    void *i2sIf_cfg_private_data;
    BOOL use_hdmi;
    BOOL use_src_dpga;
    int src_dpga;
};

struct audio_ai_dev_info
{
    int dma;
    int i2s_if;
    int i2s;
    int tdm;
    int atop_path;
    BOOL use_i2s;
    BOOL use_tdm;
    BOOL use_atop;
    const int (*mux_list_for_config_pcm)[2];
    int num_mux_config_pcm;
    const int (*mux_list_for_config_i2s)[2];
    int num_mux_config_i2s;
    const int *dpga_list;
    int num_dpga;
    BOOL use_mch;
    const struct audio_info_mch *info_mch;
    void *i2sIf_cfg_private_data;
    int adc_sel;
    BOOL use_dmic;
    BOOL use_aec;
};

struct audio_ao_dev_op
{
};

struct audio_ai_dev_op
{
};

struct audio_i2sIf
{
    int id;
    const struct audio_i2sIf_info *info;
    const struct audio_i2sIf_op *op;
};

struct audio_i2sIf_info
{
    int i2s;
    int pad_mux;
};

struct audio_i2sIf_op
{
    BOOL (*CfgI2sIfPrivateCb)(void *);
};

struct audio_i2s
{
    int id;
    const struct audio_i2s_info *info;
    const struct audio_i2s_op *op;
};

struct audio_i2s_info
{
};

struct audio_i2s_op
{
};

struct audio_dma
{
    int id;
    const struct audio_dma_info *info;
    const struct audio_dma_op *op;
};

struct audio_dma_info
{
};

struct audio_dma_op
{
};

struct audio_dmic
{
    int id;
    const struct audio_dmic_info *info;
    const struct audio_dmic_op *op;
};

struct audio_dmic_info
{
    int pad_mux;
};

struct audio_dmic_op
{
};

typedef BOOL (*audio_dts_padmux_fp)(int);

struct audio_dts_padmux
{
    const char *str;
    const audio_dts_padmux_fp fp;
};

typedef BOOL (*template_fp_type)(int);

struct audio_dts
{
    int id;
    const char *audio_dts_compatible_str;
    const char *audio_dts_amp_gpio_str;
    const char *audio_dts_keep_i2s_clk_str;
    const char *audio_dts_i2s_pcm_str;
    const struct audio_dts_padmux *audio_dts_padmux_list;
    const int num_padmux;
    const char *audio_dts_i2s_Rx_Tdm_WsPgm_str;
    const char *audio_dts_i2s_Rx_Tdm_WsWidth_str;
    const char *audio_dts_i2s_Rx_Tdm_WsInv_str;
    const char *audio_dts_i2s_Rx_Tdm_ChSwap_str;
    const char *audio_dts_i2s_Tx_Tdm_WsPgm_str;
    const char *audio_dts_i2s_Tx_Tdm_WsWidth_str;
    const char *audio_dts_i2s_Tx_Tdm_WsInv_str;
    const char *audio_dts_i2s_Tx_Tdm_ChSwap_str;
    const char *audio_dts_i2s_Tx_Tdm_ActiveSlot_str;
    const char *audio_dts_keep_adc_power_on;
    const char *audio_dts_keep_dac_power_on;
    const char *audio_dts_dmic_bck_mode_8k_str;
    const char *audio_dts_dmic_bck_mode_16k_str;
    const char *audio_dts_dmic_bck_mode_32k_str;
    const char *audio_dts_dmic_bck_mode_48k_str;
    const char *audio_dts_adc23_mode_str;
    const template_fp_type *template_fp_list;
};

struct audio_mch_bind
{
    int para_dma_ch;
    int num_mch_ch;
    const int *mch_sel;
};

struct audio_info_mch
{
    int mch_set;
    const struct audio_mch_bind *mch_bind;
    int num_mch_bind;
    int mch_clk_ref;
};

extern struct audio_card card;

#endif
