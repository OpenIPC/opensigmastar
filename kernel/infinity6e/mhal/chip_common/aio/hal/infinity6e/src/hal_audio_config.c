#include "../../common/hal_audio_common.h"
#include "../../common/hal_audio_config.h"
#include "../pub/hal_audio_types.h"

BOOL HalAudPriSetPadMuxI2sTXRX(S32 nPadMuxMode);
BOOL HalAudPriSetPadMuxI2sTX(S32 nPadMuxMode);
BOOL HalAudPriSetPadMuxI2sRX(S32 nPadMuxMode);
BOOL HalAudPriSetPadMuxI2sMCLK(S32 nPadMuxMode);
BOOL HalAudPriTemplateFp(S32 temp);

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

BOOL HalAudCfgI2sIfPrivateCb(void *pPriData);
BOOL HalAudPriSetPadMuxDmic(S32 nPadMuxMode);

static const struct audio_dts_padmux audio_dts_padmux_array[5] = {
    {"i2s-trx-shared-padmux", HalAudPriSetPadMuxI2sTXRX},
    {"i2s-tx-padmux", HalAudPriSetPadMuxI2sTX},
    {"i2s-rx-padmux", HalAudPriSetPadMuxI2sRX},
    {"digmic-padmux", HalAudPriSetPadMuxDmic},
    {"i2s-mclk-padmux", HalAudPriSetPadMuxI2sMCLK},
};

static template_fp_type template_fp_array[2] = {HalAudPriTemplateFp};

static const struct audio_dts audio_dts_cfg[1] = {
    {
        0, "sstar,audio", "amp-gpio", "keep-i2s-clk", audio_dts_padmux_array, 5, "i2s-rx-tdm-ws-pgm",
        "i2s-rx-tdm-ws-width", "i2s-rx-tdm-ch-swap", "i2s-tx-tdm-ws-pgm", "i2s-tx-tdm-ws-width", "i2s-tx-tdm-ch-swap",
        "i2s-tx-tdm-active-slot", "keep_adc_power_on", "keep_dac_power_on", "dmic-bck-mode", template_fp_array,
    },
};

static const struct audio_dmic_op dmic_ops[0] = {};

static const struct audio_dmic_info dmic_infos[1] = {{0}};
static const int mux_list_for_config_pcm_ao_line_out[2][2] = {{0, 1}, {1}};
static const struct audio_dmic audio_dmics[1] = {{0, dmic_infos, dmic_ops}};

static const struct audio_i2s audio_i2ss[2] = {{0}, {1}};

static const struct audio_i2sIf_op i2sIf_ops_codec_rx[1] = {{HalAudCfgI2sIfPrivateCb}};

static const struct audio_i2sIf_info i2sIf_infos_codec_rx[1] = {{0, 2}};

static const struct audio_i2sIf_info i2sIf_infos_codec_tx[1] = {{1, 1}};

static const struct audio_i2sIf audio_i2sIfs[2] = {{0, i2sIf_infos_codec_rx, i2sIf_ops_codec_rx}, {1, i2sIf_infos_codec_tx}};

static const struct audio_ai_dev_op dev_ops_ai_adc[0] = {};

static const struct audio_ai_dev_op dev_ops_ai_i2s_rx[0] = {};

static const struct audio_ai_dev_op dev_ops_ai_dmic[0] = {};

static const struct audio_ao_dev_op dev_ops_ao_i2s_tx[0] = {};

static const struct audio_ao_dev_op dev_ops_ao_line_out[0] = {};

static const int mux_list_for_config_i2s_ao_i2s_tx[3][2] = {{4, 1}, {6, 1}, {1, 1}};

static const int dpga_list_ao_line_out[1] = {0};

static const int dpga_list_ao_i2s_tx[1] = {4};

static const struct audio_ao_dev_info dev_infos_ao_line_out[1] = {{1, 255, 0, 0, 2, 0, 0, 1, mux_list_for_config_pcm_ao_line_out, 2, NULL, 0, dpga_list_ao_line_out, 1, 0, NULL, NULL, 0, 1, 3}};

static const struct audio_ao_dev_info dev_infos_ao_i2s_tx[1] = {{1, 1, 0, 0, 0, 1, 1, 0, NULL, 0, mux_list_for_config_i2s_ao_i2s_tx, 3, dpga_list_ao_i2s_tx, 1, 0, NULL, NULL, 0, 1, 4}};

static const int mux_list_for_config_pcm_ai_adc[3][2] = {{7}, {2, 1}, {3, 1}};

static const int mux_list_for_config_pcm_ai_dmic[3][2] = {{7, 1}, {2, 1}, {3, 1}};

static const int mux_list_for_config_i2s_ai_i2s_rx[2][2] = {{4, 1}, {3, 1}};

static const int dpga_list_ai_adc[2] = {1, 2};

static const int dpga_list_ai_dmic[2] = {1, 2};

static const int mch_sel_ai_adc[3] = {0, 3, 255};

static const int mch_sel_ai_dmic[3] = {0, 3, 255};

static const int mch_sel_ai_i2s_rx[3] = {1, 255, 255};

static const int mch_sel_ai_i2s_rx_4ch[3] = {1, 1, 255};

static const int mch_sel_ai_i2s_rx_8ch[3] = {1, 1, 1};

static const int mch_sel_ai_i2s_rx_6ch[3] = {1, 255, 1};

static const int mch_sel_ai_i2s_rx_src[3] = {1, 3, 255};

static const int mch_sel_ai_i2s_rx_src_6ch[3] = {255, 3, 2};

static const struct audio_mch_bind mch_bind_ai_adc[2] = {{1, 4, mch_sel_ai_adc}, {2, 4, mch_sel_ai_adc}};

static const struct audio_mch_bind mch_bind_ai_dmic[2] = {{1, 4, mch_sel_ai_dmic}, {2, 4, mch_sel_ai_dmic}};

static const struct audio_mch_bind mch_bind_ai_i2s_rx[4] = {{2, 2, mch_sel_ai_i2s_rx}, {4, 4, mch_sel_ai_i2s_rx_4ch}, {8, 8, mch_sel_ai_i2s_rx_8ch}, {6, 6, mch_sel_ai_i2s_rx_6ch}};

static const struct audio_mch_bind mch_bind_ai_i2s_rx_src[2] = {{2, 4, mch_sel_ai_i2s_rx_src}, {4, 8, mch_sel_ai_i2s_rx_src_6ch}};

static const struct audio_info_mch info_mch_ai_adc[1] = {{0, mch_bind_ai_adc, 2, 1}};

static const struct audio_info_mch info_mch_ai_dmic[1] = {{0, mch_bind_ai_dmic, 2, 1}};

static const struct audio_info_mch info_mch_ai_i2s_rx[1] = {{0, mch_bind_ai_i2s_rx, 4, 2}};

static const struct audio_info_mch info_mch_ai_i2s_rx_src[1] = {{0, mch_bind_ai_i2s_rx_src, 2, 2}};

static const int i2s_clk_ref_list_ai_i2s_rx[1][2] = {{0, 2}};

static const struct audio_ai_dev_info dev_infos_ai_mic[1] = {{0, 255, 0, 0, 1, 0, 0, 1, mux_list_for_config_pcm_ai_adc, 3, NULL, 0, dpga_list_ai_adc, 2, 1, info_mch_ai_adc, NULL, 1, 0, 1}};

static const struct audio_ai_dev_info dev_infos_ai_dmic[1] = {
    {
        0, 255, 0, 0, 0, 0, 0, 0, mux_list_for_config_pcm_ai_dmic, 3, NULL, 0, dpga_list_ai_dmic, 2, 1, info_mch_ai_dmic,
        NULL, 255, 1, 1,
    },
};

static const struct audio_ai_dev_info dev_infos_ai_i2s_rx[1] = {
    {
        0, 0, 0, 0, 0, 1, 1, 0, NULL, 0, mux_list_for_config_i2s_ai_i2s_rx, 2, NULL, 0, 1, info_mch_ai_i2s_rx,
        i2s_clk_ref_list_ai_i2s_rx, 255,
    },
};

static const struct audio_ai_dev_info dev_infos_ai_line_in[1] = {{0, 255, 0, 0, 0, 0, 0, 1, mux_list_for_config_pcm_ai_adc, 3, NULL, 0, dpga_list_ai_adc, 2, 1, info_mch_ai_adc, NULL, 0, 0, 1}};

static const struct audio_ai_dev_info dev_infos_ai_i2s_rx_src[1] = {
    {
        0, 0, 0, 0, 0, 1, 1, 0, NULL, 0, mux_list_for_config_i2s_ai_i2s_rx, 2, NULL, 0, 1, info_mch_ai_i2s_rx_src,
        i2s_clk_ref_list_ai_i2s_rx, 255, 0, 1,
    },
};

static const struct audio_ao_dev audio_ao_devs[2] = {{0, dev_infos_ao_line_out, dev_ops_ao_line_out}, {1, dev_infos_ao_i2s_tx, dev_ops_ao_i2s_tx}};

static const struct audio_ai_dev audio_ai_devs[5] = {
    {0, dev_infos_ai_mic, dev_ops_ai_adc},
    {1, dev_infos_ai_dmic, dev_ops_ai_dmic},
    {2, dev_infos_ai_i2s_rx, dev_ops_ai_i2s_rx},
    {3, dev_infos_ai_line_in, dev_ops_ai_adc},
    {4, dev_infos_ai_i2s_rx_src, dev_ops_ai_i2s_rx},
};


struct audio_card card = {"infinity6e", audio_ao_devs, audio_ai_devs, 2, 5, audio_i2sIfs, 2, audio_i2ss, 2, NULL, 0, audio_dmics, 0, audio_dts_cfg};
