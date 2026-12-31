#include <linux/stddef.h>
#include "hal_audio_common.h"
#include "hal_audio_types.h"
#include "hal_audio_config.h"
#include "hal_audio_pri_api.h"

BOOL HalAudCfgI2sIfPrivateCb(void *pPriData);
BOOL HalAudPriTemplateFp(S32 temp);

static const struct audio_dts_padmux audio_dts_padmux_array[2] = {{"i2s-padmux", HalAudPriSetPadMuxI2s}, {"digmic-padmux", HalAudPriSetPadMuxDmic}};

static template_fp_type template_fp_array[2] = {HalAudPriTemplateFp, NULL};

static const struct audio_dts audio_dts_cfg[1] = {
    {
        .audio_dts_compatible_str = "sstar,audio",
        .audio_dts_amp_gpio_str = "amp-gpio",
        .audio_dts_keep_i2s_clk_str = "keep-i2s-clk",
        .audio_dts_padmux_list = audio_dts_padmux_array,
        .num_padmux = 2,
        .template_fp_list = template_fp_array,
    },
};

static const struct audio_dmic_op dmic_ops[0] = {};

static const struct audio_dmic_info dmic_infos[1] = {{0}};

static const struct audio_dmic audio_dmics[1] = {{0, dmic_infos, dmic_ops}};

static const struct audio_i2s audio_i2ss[2] = {{0, NULL, NULL}, {1, NULL, NULL}};

static const struct audio_i2sIf_op i2sIf_ops_codec_rx[1] = {{HalAudCfgI2sIfPrivateCb}};

static const struct audio_i2sIf_info i2sIf_infos_codec_rx[1] = {{0, 2}};

static const struct audio_i2sIf_info i2sIf_infos_codec_tx[1] = {{1, 1}};

static const struct audio_i2sIf audio_i2sIfs[2] = {{0, i2sIf_infos_codec_rx, i2sIf_ops_codec_rx}, {1, i2sIf_infos_codec_tx, NULL}};

static const struct audio_ao_dev_op dev_ops_ao_line_out[0] = {};

static const struct audio_ao_dev_op dev_ops_ao_i2s_tx[0] = {};

static const struct audio_ao_dev_op dev_ops_ao_hdmi[0] = {};

static const struct audio_ai_dev_op dev_ops_ai_adc[0] = {};

static const struct audio_ai_dev_op dev_ops_ai_dmic[0] = {};

static const struct audio_ai_dev_op dev_ops_ai_i2s_rx[0] = {};

static const struct audio_ai_dev_op dev_ops_ai_amic_rx[0] = {};

static const struct audio_ai_dev_op dev_ops_ai_dmic_rx[0] = {};

static const int mux_list_for_config_pcm_ao_line_out[1][2] = {{0, 1}};

static const int mux_list_for_config_i2s_ao_i2s_tx[1][2] = {{3, 0}};

static const int mux_list_for_config_i2s_ao_hdmi[1][2] = {{0, 1}};

static const int dpga_list_ao_line_out[1] = {0};

static const int dpga_list_ao_i2s_tx[1] = {0};

static const int dpga_list_ao_hdmi[1] = {0};

static const struct audio_ao_dev_info dev_infos_ao_line_out[1] = {
    {
        .dma = 1,
        .i2s_if = 255,
        .atop_path = 2,
        .use_atop = 1,
        .mux_list_for_config_pcm = mux_list_for_config_pcm_ao_line_out,
        .num_mux_config_pcm = 1,
        .dpga_list = dpga_list_ao_line_out,
        .num_dpga = 1,
        .use_src_dpga = 1,
        .src_dpga = 3,
    },
};

static const struct audio_ao_dev_info dev_infos_ao_i2s_tx[1] = {
    {
        .dma = 1,
        .i2s_if = 1,
        .use_i2s = 1,
        .mux_list_for_config_i2s = mux_list_for_config_i2s_ao_i2s_tx,
        .num_mux_config_i2s = 1,
        .dpga_list = dpga_list_ao_i2s_tx,
        .num_dpga = 1,
        .use_src_dpga = 1,
        .src_dpga = 3,
    },
};

static const struct audio_ao_dev_info dev_infos_ao_hdmi[1] = {
    {
        .dma = 1,
        .i2s_if = 255,
        .mux_list_for_config_pcm = mux_list_for_config_i2s_ao_hdmi,
        .num_mux_config_pcm = 1,
        .dpga_list = dpga_list_ao_hdmi,
        .num_dpga = 1,
        .use_hdmi = 1,
        .src_dpga = 255,
    },
};

static const struct audio_ao_dev_info dev_infos_ao_lineout_hdmi[1] = {
    {
        .dma = 1,
        .i2s_if = 255,
        .atop_path = 2,
        .use_atop = 1,
        .mux_list_for_config_pcm = mux_list_for_config_i2s_ao_hdmi,
        .num_mux_config_pcm = 1,
        .dpga_list = dpga_list_ao_hdmi,
        .num_dpga = 1,
        .use_hdmi = 1,
        .use_src_dpga = 1,
        .src_dpga = 3,
    },
};

static const int mux_list_for_config_pcm_ai_adc[3][2] = {{4, 0}, {1, 1}, {2, 1}};

static const int mux_list_for_config_pcm_ai_dmic[3][2] = {{4, 1}, {1, 1}, {2, 1}};

static const int mux_list_for_config_i2s_ai_i2s_rx[1][2] = {{2, 1}};

static const int dpga_list_ai_adc[2] = {1, 2};

static const int dpga_list_ai_dmic[0] = {};

static const int mch_sel_ai_adc[3] = {1, 3, 255};

static const int mch_sel_ai_dmic_0[3] = {0, 3, 255};

static const int mch_sel_ai_dmic_1[3] = {255, 3, 0};

static const int mch_sel_ai_i2s_rx[3] = {2, 255, 255};

static const int mch_sel_ai_amic_rx[3] = {1, 3, 2};

static const int mch_sel_ai_dmic_rx[3] = {0, 3, 2};

static const struct audio_mch_bind mch_bind_ai_adc[2] = {{1, 4, mch_sel_ai_adc}, {2, 4, mch_sel_ai_adc}};

static const struct audio_mch_bind mch_bind_ai_dmic[3] = {{1, 4, mch_sel_ai_dmic_0}, {2, 4, mch_sel_ai_dmic_0}, {4, 8, mch_sel_ai_dmic_1}};

static const struct audio_mch_bind mch_bind_ai_i2s_rx[1] = {{2, 2, mch_sel_ai_i2s_rx}};

static const struct audio_mch_bind mch_bind_ai_amic_rx[1] = {{2, 8, mch_sel_ai_amic_rx}};

static const struct audio_mch_bind mch_bind_ai_dmic_rx[1] = {{2, 8, mch_sel_ai_dmic_rx}};

static const struct audio_info_mch info_mch_ai_adc[1] = {{0, mch_bind_ai_adc, 2, 1}};

static const struct audio_info_mch info_mch_ai_dmic[1] = {{0, mch_bind_ai_dmic, 3, 0}};

static const struct audio_info_mch info_mch_ai_i2s_rx[1] = {{0, mch_bind_ai_i2s_rx, 1, 1}};

static const struct audio_info_mch info_mch_ai_amic_rx[1] = {{0, mch_bind_ai_amic_rx, 1, 1}};

static const struct audio_info_mch info_mch_ai_dmic_rx[1] = {{0, mch_bind_ai_dmic_rx, 1, 0}};

static const struct audio_ai_dev_info dev_infos_ai_mic[1] = {
    {
        .i2s_if = 255,
        .atop_path = 1,
        .use_atop = 1,
        .mux_list_for_config_pcm = mux_list_for_config_pcm_ai_adc,
        .num_mux_config_pcm = 3,
        .dpga_list = dpga_list_ai_adc,
        .num_dpga = 2,
        .use_mch = 1,
        .info_mch = info_mch_ai_adc,
        .adc_sel = 1,
        .use_aec = 1,
    },
};

static const struct audio_ai_dev_info dev_infos_ai_dmic[1] = {
    {
        .i2s_if = 255,
        .mux_list_for_config_pcm = mux_list_for_config_pcm_ai_dmic,
        .num_mux_config_pcm = 3,
        .use_mch = 1,
        .info_mch = info_mch_ai_dmic,
        .adc_sel = 255,
        .use_dmic = 1,
        .use_aec = 1,
    },
};

static const struct audio_ai_dev_info dev_infos_ai_i2s_rx[1] = {
    {
        .use_i2s = 1,
        .mux_list_for_config_i2s = mux_list_for_config_i2s_ai_i2s_rx,
        .num_mux_config_i2s = 1,
        .use_mch = 1,
        .info_mch = info_mch_ai_i2s_rx,
        .adc_sel = 255,
    },
};

static const struct audio_ai_dev_info dev_infos_ai_line_in[1] = {
    {
        .i2s_if = 255,
        .use_atop = 1,
        .mux_list_for_config_pcm = mux_list_for_config_pcm_ai_adc,
        .num_mux_config_pcm = 3,
        .dpga_list = dpga_list_ai_adc,
        .num_dpga = 2,
        .use_mch = 1,
        .info_mch = info_mch_ai_adc,
        .use_aec = 1,
    },
};

static const struct audio_ai_dev_info dev_infos_ai_amic_rx[1] = {
    {
        .atop_path = 1,
        .use_i2s = 1,
        .use_atop = 1,
        .mux_list_for_config_pcm = mux_list_for_config_pcm_ai_adc,
        .num_mux_config_pcm = 3,
        .mux_list_for_config_i2s = mux_list_for_config_i2s_ai_i2s_rx,
        .num_mux_config_i2s = 1,
        .dpga_list = dpga_list_ai_adc,
        .num_dpga = 2,
        .use_mch = 1,
        .info_mch = info_mch_ai_amic_rx,
        .adc_sel = 1,
        .use_aec = 1,
    },
};

static const struct audio_ai_dev_info dev_infos_ai_dmic_rx[1] = {
    {
        .use_i2s = 1,
        .mux_list_for_config_pcm = mux_list_for_config_pcm_ai_dmic,
        .num_mux_config_pcm = 3,
        .mux_list_for_config_i2s = mux_list_for_config_i2s_ai_i2s_rx,
        .num_mux_config_i2s = 1,
        .use_mch = 1,
        .info_mch = info_mch_ai_dmic_rx,
        .adc_sel = 255,
        .use_dmic = 1,
        .use_aec = 1,
    },
};

static const struct audio_ao_dev audio_ao_devs[4] = {
    {0, dev_infos_ao_line_out, dev_ops_ao_line_out},
    {1, dev_infos_ao_i2s_tx, dev_ops_ao_i2s_tx},
    {2, dev_infos_ao_hdmi, dev_ops_ao_hdmi},
    {3, dev_infos_ao_lineout_hdmi, dev_ops_ao_line_out},
};

static const struct audio_ai_dev audio_ai_devs[6] = {
    {0, dev_infos_ai_mic, dev_ops_ai_adc},
    {1, dev_infos_ai_dmic, dev_ops_ai_dmic},
    {2, dev_infos_ai_i2s_rx, dev_ops_ai_i2s_rx},
    {3, dev_infos_ai_line_in, dev_ops_ai_adc},
    {4, dev_infos_ai_amic_rx, dev_ops_ai_amic_rx},
    {5, dev_infos_ai_dmic_rx, dev_ops_ai_dmic_rx},
};

struct audio_card card = {
    .name = "infinity2m",
    .ao_devs = audio_ao_devs,
    .ai_devs = audio_ai_devs,
    .num_ao_devs = 4,
    .num_ai_devs = 6,
    .i2sIfs = audio_i2sIfs,
    .num_i2sIfs = 2,
    .i2ss = audio_i2ss,
    .num_i2ss = 2,
    .dmics = audio_dmics,
    .dts = audio_dts_cfg,
};
