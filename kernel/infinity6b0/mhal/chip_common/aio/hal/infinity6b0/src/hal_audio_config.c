#include "../../common/hal_audio_config.h"
#include "../../common/hal_audio_common.h"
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

BOOL HalAudPriSetPadMuxI2s(S32 nPadMuxMode);

static const struct audio_dts_padmux audio_dts_padmux_array[2] = {{"i2s-padmux", HalAudPriSetPadMuxI2s}, {"digmic-padmux", HalAudPriSetPadMuxDmic}};

static template_fp_type template_fp_array[2] = {HalAudPriTemplateFp};

static const struct audio_dts audio_dts_cfg[1] = {
    {
        0, "sstar,audio", "amp-gpio", "keep-i2s-clk", audio_dts_padmux_array, 2, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
        template_fp_array,
    },
};

static const struct audio_dmic_op dmic_ops[0] = {};

static const struct audio_dmic_info dmic_infos[1] = {{0}};
static const int mux_list_for_config_pcm_ao_line_out[1][2] = {{0, 1}};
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

static const int mux_list_for_config_i2s_ao_i2s_tx[1][2] = {{3}};

static const int dpga_list_ao_line_out[1] = {0};

static const int dpga_list_ao_i2s_tx[1] = {0};

static const struct audio_ao_dev_info dev_infos_ao_line_out[1] = {{1, 255, 0, 0, 2, 0, 0, 1, mux_list_for_config_pcm_ao_line_out, 1, NULL, 0, dpga_list_ao_line_out, 1, 0, NULL, NULL, 0, 1, 3}};

static const struct audio_ao_dev_info dev_infos_ao_i2s_tx[1] = {{1, 1, 0, 0, 0, 1, 0, 0, NULL, 0, mux_list_for_config_i2s_ao_i2s_tx, 1, dpga_list_ao_i2s_tx, 1, 0, NULL, NULL, 0, 1, 3}};

static const int mux_list_for_config_pcm_ai_adc[3][2] = {{4}, {1, 1}, {2, 1}};

static const int mux_list_for_config_pcm_ai_dmic[3][2] = {{4, 1}, {1, 1}, {2, 1}};

static const int mux_list_for_config_i2s_ai_i2s_rx[1][2] = {{2, 1}};

static const int dpga_list_ai_adc[2] = {1, 2};

static const int dpga_list_ai_dmic[2] = {1, 2};

static const int mch_sel_ai_adc[3] = {0, 2, 255};

static const int mch_sel_ai_dmic[3] = {0, 2, 255};

static const int mch_sel_ai_i2s_rx[3] = {1, 255, 255};

static const int mch_sel_ai_i2s_rx_src[3] = {1, 2, 255};

static const struct audio_mch_bind mch_bind_ai_adc[2] = {{1, 4, mch_sel_ai_adc}, {2, 4, mch_sel_ai_adc}};

static const struct audio_mch_bind mch_bind_ai_dmic[2] = {{1, 4, mch_sel_ai_dmic}, {2, 4, mch_sel_ai_dmic}};

static const struct audio_mch_bind mch_bind_ai_i2s_rx[1] = {{2, 2, mch_sel_ai_i2s_rx}};

static const struct audio_mch_bind mch_bind_ai_i2s_rx_src[1] = {{2, 4, mch_sel_ai_i2s_rx_src}};

static const struct audio_info_mch info_mch_ai_adc[1] = {{0, mch_bind_ai_adc, 2}};

static const struct audio_info_mch info_mch_ai_dmic[1] = {{0, mch_bind_ai_dmic, 2}};

static const struct audio_info_mch info_mch_ai_i2s_rx[1] = {{0, mch_bind_ai_i2s_rx, 1}};

static const struct audio_info_mch info_mch_ai_i2s_rx_src[1] = {{0, mch_bind_ai_i2s_rx_src, 1}};

static const struct audio_ai_dev_info dev_infos_ai_mic[1] = {{0, 255, 0, 0, 1, 0, 0, 1, mux_list_for_config_pcm_ai_adc, 3, NULL, 0, dpga_list_ai_adc, 2, 1, info_mch_ai_adc, NULL, 1, 0, 1}};

static const struct audio_ai_dev_info dev_infos_ai_dmic[1] = {
    {
        0, 255, 0, 0, 0, 0, 0, 0, mux_list_for_config_pcm_ai_dmic, 3, NULL, 0, dpga_list_ai_dmic, 2, 1, info_mch_ai_dmic,
        NULL, 255, 1, 1,
    },
};

static const struct audio_ai_dev_info dev_infos_ai_i2s_rx[1] = {{0, 0, 0, 0, 0, 1, 0, 0, NULL, 0, mux_list_for_config_i2s_ai_i2s_rx, 1, NULL, 0, 1, info_mch_ai_i2s_rx, NULL, 255}};

static const struct audio_ai_dev_info dev_infos_ai_line_in[1] = {{0, 255, 0, 0, 0, 0, 0, 1, mux_list_for_config_pcm_ai_adc, 3, NULL, 0, dpga_list_ai_adc, 2, 1, info_mch_ai_adc, NULL, 0, 0, 1}};

static const struct audio_ai_dev_info dev_infos_ai_i2s_rx_src[1] = {{0, 0, 0, 0, 0, 1, 0, 0, NULL, 0, mux_list_for_config_i2s_ai_i2s_rx, 1, NULL, 0, 1, info_mch_ai_i2s_rx_src, NULL, 255, 0, 1}};

static const struct audio_ao_dev audio_ao_devs[2] = {{0, dev_infos_ao_line_out, dev_ops_ao_line_out}, {1, dev_infos_ao_i2s_tx, dev_ops_ao_i2s_tx}};

static const struct audio_ai_dev audio_ai_devs[5] = {
    {0, dev_infos_ai_mic, dev_ops_ai_adc},
    {1, dev_infos_ai_dmic, dev_ops_ai_dmic},
    {2, dev_infos_ai_i2s_rx, dev_ops_ai_i2s_rx},
    {3, dev_infos_ai_line_in, dev_ops_ai_adc},
    {4, dev_infos_ai_i2s_rx_src, dev_ops_ai_i2s_rx},
};

struct audio_card card = {"infinity6", audio_ao_devs, audio_ai_devs, 2, 5, audio_i2sIfs, 2, audio_i2ss, 2, NULL, 0, audio_dmics, 0, audio_dts_cfg};
