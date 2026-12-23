#include "cam_os_wrapper.h"
#include "../../common/hal_audio_common.h"
#include "../pub/hal_audio_sys.h"
#include "../../common/hal_audio_config.h"
#include "../pub/hal_audio_types.h"

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

BOOL HalAudCfgI2sIfPrivateCb(void *pPriData);
BOOL HalAudPriSetPadMuxI2sTdmTx(S32 nPadMuxMode);
BOOL HalAudPriSetPadMuxI2sTdmRx(S32 nPadMuxMode);
BOOL HalAudPriSetPadMuxDmic(S32 nPadMuxMode);
BOOL HalAudPriSetPadMuxMck(S32 nPadMuxMode);
BOOL HalAudPriSetPadMuxI2sMode(S32 nPadMuxMode);

static const struct audio_dts_padmux audio_dts_padmux_array[] =
{
    { "i2s-tx-padmux", HalAudPriSetPadMuxI2sTdmTx },
    { "i2s-rx-padmux", HalAudPriSetPadMuxI2sTdmRx },
    { "digmic-padmux", HalAudPriSetPadMuxDmic },
    { "i2smck-padmux", HalAudPriSetPadMuxMck },
    { "i2s-trx-shared-padmux", HalAudPriSetPadMuxI2sMode },
};

static const struct audio_dts audio_dts_cfg[] =
{
    {
        .id = 0,
        .audio_dts_compatible_str = "sstar,audio",
        .audio_dts_amp_gpio_str = "amp-gpio",
        .audio_dts_keep_i2s_clk_str = "keep-i2s-clk",
        .audio_dts_i2s_pcm_str = "i2s-pcm",
        .audio_dts_padmux_list = audio_dts_padmux_array,
        .num_padmux = ARRAY_SIZE(audio_dts_padmux_array),
        .audio_dts_i2s_Rx_Tdm_WsPgm_str = "i2s-rx-tdm-ws-pgm",
        .audio_dts_i2s_Rx_Tdm_WsWidth_str = "i2s-rx-tdm-ws-width",
        .audio_dts_i2s_Rx_Tdm_WsInv_str = "i2s-rx-tdm-ws-inv",
        .audio_dts_i2s_Rx_Tdm_ChSwap_str = "i2s-rx-tdm-ch-swap",
        .audio_dts_i2s_Tx_Tdm_WsPgm_str = "i2s-tx-tdm-ws-pgm",
        .audio_dts_i2s_Tx_Tdm_WsWidth_str = "i2s-tx-tdm-ws-width",
        .audio_dts_i2s_Tx_Tdm_WsInv_str = "i2s-tx-tdm-ws-inv",
        .audio_dts_i2s_Tx_Tdm_ChSwap_str = "i2s-tx-tdm-ch-swap",
        .audio_dts_i2s_Tx_Tdm_ActiveSlot_str = "i2s-tx-tdm-active-slot",
        .audio_dts_keep_adc_power_on = NULL,
        .audio_dts_keep_dac_power_on = NULL,
        .audio_dts_dmic_bck_mode_8k_str = "dmic-bck-mode-8k",
        .audio_dts_dmic_bck_mode_16k_str = "dmic-bck-mode-16k",
        .audio_dts_dmic_bck_mode_32k_str = "dmic-bck-mode-32k",
        .audio_dts_dmic_bck_mode_48k_str = "dmic-bck-mode-48k",
        .audio_dts_adc23_mode_str = "adc23-mode",
        .template_fp_list = NULL,
    },
};

static const struct audio_dmic_op dmic_ops[] =
{
};

static const struct audio_dmic_info dmic_infos[] =
{
    {
        .pad_mux = AUD_PAD_MUX_DMIC,
    },
};

static const struct audio_dmic audio_dmics[] =
{
    { 0, dmic_infos, dmic_ops },
};

static const struct audio_i2s audio_i2ss[] =
{
    { AUD_I2S_CODEC_RX, NULL, NULL },
    { AUD_I2S_CODEC_TX, NULL, NULL },
};

static const struct audio_i2sIf_op i2sIf_ops_codec_rx[] =
{
    {
        .CfgI2sIfPrivateCb = HalAudCfgI2sIfPrivateCb,
    },
};

static const struct audio_i2sIf_info i2sIf_infos_codec_rx[] =
{
    {
        .i2s = AUD_I2S_CODEC_RX,
        .pad_mux = AUD_PAD_MUX_I2S_RX,
    },
};

static const struct audio_i2sIf_info i2sIf_infos_codec_tx[] =
{
    {
        .i2s = AUD_I2S_CODEC_TX,
        .pad_mux = AUD_PAD_MUX_I2S_TX,
    },
};

static const struct audio_i2sIf audio_i2sIfs[] =
{
    { AUD_I2S_IF_CODEC_RX, i2sIf_infos_codec_rx, i2sIf_ops_codec_rx },
    { AUD_I2S_IF_CODEC_TX, i2sIf_infos_codec_tx, NULL },
};

static const struct audio_ao_dev_op dev_ops_ao_line_out[] =
{
};

static const struct audio_ao_dev_op dev_ops_ao_i2s_tx[] =
{
};

static const struct audio_ao_dev_op dev_ops_ao_hdmi[] =
{
};

static const struct audio_ai_dev_op dev_ops_ai_adc[] =
{
};

static const struct audio_ai_dev_op dev_ops_ai_dmic[] =
{
};

static const struct audio_ai_dev_op dev_ops_ai_i2s_rx[] =
{
};

static const int mux_list_for_config_pcm_ao_line_out[][2] =
{
    { AUD_MUX_MMC1, 1 },
    { AUD_MUX_DMARD1, 0 },
    { AUD_MUX_SDM_DINL, 0 },
    { AUD_MUX_SDM_DINR, 0 },
};

static const int mux_list_for_config_pcm_ao_line_out_dual[][2] =
{
    { AUD_MUX_MMC1, 1 },
    { AUD_MUX_MMC2, 1 },
    { AUD_MUX_DMARD1, 0 },
    { AUD_MUX_DMARD2, 0 },
    { AUD_MUX_SDM_DINL, 0 },
    { AUD_MUX_SDM_DINR, 5 },
};

static const int mux_list_for_config_i2s_ao_i2s_tx[][2] =
{
    { AUD_MUX_I2S_CFG_00, 2 },
    { AUD_MUX_I2STDM_RX, 1 },
    { AUD_MUX_DMARD2, 1 },
};

static const int mux_list_for_config_i2s_ao_hdmi[][2] =
{
    { AUD_MUX_MMC1, 1 },
    { AUD_MUX_DMARD1, 0 },
    { AUD_MUX_SDM_DINL, 0 },
    { AUD_MUX_SDM_DINR, 0 },
};

static const int dpga_list_ao_line_out[] =
{
    AUD_DPGA_MMC1,
};

static const int dpga_list_ao_line_out_dual[] =
{
    AUD_DPGA_MMC1,
    AUD_DPGA_MMC2,
};

static const int dpga_list_ao_i2s_tx[] =
{
    AUD_DPGA_TDM,
};

static const struct audio_ao_dev_info dev_infos_ao_line_out[] =
{
    {
        .dma = AUD_DMA_READER1,
        .i2s_if = AUD_I2S_IF_NULL,
        .use_i2s = FALSE,
        .use_tdm = FALSE,
        .atop_path = AUD_DAC_LINEOUT,
        .use_atop = TRUE,
        .mux_list_for_config_pcm = mux_list_for_config_pcm_ao_line_out,
        .num_mux_config_pcm = ARRAY_SIZE(mux_list_for_config_pcm_ao_line_out),
        .mux_list_for_config_i2s = NULL,
        .num_mux_config_i2s = 0,
        .dpga_list = dpga_list_ao_line_out,
        .num_dpga = ARRAY_SIZE(dpga_list_ao_line_out),
        .use_mch = FALSE,
        .info_mch = NULL,
        .i2sIf_cfg_private_data = NULL,
        .use_hdmi = FALSE,
        .use_src_dpga = TRUE,
        .src_dpga = AUD_DPGA_DEC1,
    },
};

static const struct audio_ao_dev_info dev_infos_ao_i2s_tx[] =
{
    {
        .dma = AUD_DMA_READER2,
        .i2s_if = AUD_I2S_IF_CODEC_TX,
        .use_i2s = TRUE,
        .use_tdm = FALSE,
        .use_atop = FALSE,
        .mux_list_for_config_pcm = NULL,
        .num_mux_config_pcm = 0,
        .mux_list_for_config_i2s = mux_list_for_config_i2s_ao_i2s_tx,
        .num_mux_config_i2s = ARRAY_SIZE(mux_list_for_config_i2s_ao_i2s_tx),
        .dpga_list = dpga_list_ao_i2s_tx,
        .num_dpga = ARRAY_SIZE(dpga_list_ao_i2s_tx),
        .use_mch = FALSE,
        .info_mch = NULL,
        .i2sIf_cfg_private_data = NULL,
        .use_hdmi = FALSE,
        .use_src_dpga = TRUE,
        .src_dpga = AUD_DPGA_DEC1,
    },
};

static const struct audio_ao_dev_info dev_infos_ao_line_out_d1_l[] =
{
    {
        .dma = AUD_DMA_READER1,
        .i2s_if = AUD_I2S_IF_NULL,
        .use_i2s = FALSE,
        .use_tdm = FALSE,
        .atop_path = AUD_DAC_LINEOUT,
        .use_atop = TRUE,
        .mux_list_for_config_pcm = mux_list_for_config_pcm_ao_line_out_dual,
        .num_mux_config_pcm = ARRAY_SIZE(mux_list_for_config_pcm_ao_line_out_dual),
        .mux_list_for_config_i2s = NULL,
        .num_mux_config_i2s = 0,
        .dpga_list = dpga_list_ao_line_out_dual,
        .num_dpga = ARRAY_SIZE(dpga_list_ao_line_out_dual),
        .use_mch = FALSE,
        .info_mch = NULL,
        .i2sIf_cfg_private_data = NULL,
        .use_hdmi = FALSE,
        .use_src_dpga = TRUE,
        .src_dpga = AUD_DPGA_DEC1,
    },
};

static const struct audio_ao_dev_info dev_infos_ao_line_out_d2_l[] =
{
    {
        .dma = AUD_DMA_READER2,
        .i2s_if = AUD_I2S_IF_NULL,
        .use_i2s = FALSE,
        .use_tdm = FALSE,
        .atop_path = AUD_DAC_LINEOUT,
        .use_atop = TRUE,
        .mux_list_for_config_pcm = mux_list_for_config_pcm_ao_line_out_dual,
        .num_mux_config_pcm = ARRAY_SIZE(mux_list_for_config_pcm_ao_line_out_dual),
        .mux_list_for_config_i2s = NULL,
        .num_mux_config_i2s = 0,
        .dpga_list = dpga_list_ao_line_out_dual,
        .num_dpga = ARRAY_SIZE(dpga_list_ao_line_out_dual),
        .use_mch = FALSE,
        .info_mch = NULL,
        .i2sIf_cfg_private_data = NULL,
        .use_hdmi = FALSE,
        .use_src_dpga = TRUE,
        .src_dpga = AUD_DPGA_DEC1,
    },
};

static const struct audio_ao_dev_info dev_infos_ao_hdmi[] =
{
    {
        .dma = AUD_DMA_READER1,
        .i2s_if = AUD_I2S_IF_NULL,
        .use_i2s = FALSE,
        .use_tdm = FALSE,
        .atop_path = AUD_DAC_LINEOUT,
        .use_atop = TRUE,
        .mux_list_for_config_pcm = mux_list_for_config_i2s_ao_hdmi,
        .num_mux_config_pcm = ARRAY_SIZE(mux_list_for_config_i2s_ao_hdmi),
        .mux_list_for_config_i2s = NULL,
        .num_mux_config_i2s = 0,
        .dpga_list = dpga_list_ao_line_out,
        .num_dpga = ARRAY_SIZE(dpga_list_ao_line_out),
        .use_mch = FALSE,
        .info_mch = NULL,
        .i2sIf_cfg_private_data = NULL,
        .use_hdmi = TRUE,
        .use_src_dpga = TRUE,
        .src_dpga = AUD_DPGA_DEC1,
    },
};

static const int mux_list_for_config_pcm_ai_adc[][2] =
{
    { AUD_MUX_DMAWR1, 1 },
    { AUD_MUX_DMAWR1_MCH, 1 },
};

static const int mux_list_for_config_pcm_ai_dmic[][2] =
{
    { AUD_MUX_DMAWR1_MCH, 1 },
};

static const int mux_list_for_config_i2s_ai_i2s_rx[][2] =
{
    { AUD_MUX_I2STDM_RX, 1 },
    { AUD_MUX_DMAWR1_MCH, 1 },
};

static const int mux_list_for_config_pcm_ai_adc_d2[][2] =
{
    { AUD_MUX_DMAWR2_MCH, 1 },
};

static const int mux_list_for_config_pcm_ai_adc_4ch[][2] =
{
    { AUD_MUX_DMAWR1, 1 },
    { AUD_MUX_DMAWR2_MCH, 1 },
};

static const int mux_list_for_config_pcm_ai_dmic_d2[][2] =
{
    { AUD_MUX_DMAWR2_MCH, 1 },
};

static const int mux_list_for_config_i2s_ai_i2s_rx_d2[][2] =
{
    { AUD_MUX_I2STDM_RX, 1 },
    { AUD_MUX_DMAWR2_MCH, 1 },
};

static const int dpga_list_ai_adc[] =
{
    AUD_DPGA_ADC,
    AUD_DPGA_AEC1,
};

static const int dpga_list_ai_adc_d2[] =
{
    AUD_DPGA_DEC2,
};

static const int dpga_list_ai_adc_4ch[] =
{
    AUD_DPGA_ADC,
    AUD_DPGA_AEC1,
    AUD_DPGA_DEC2,
};

static const int mch_sel_ai_adc_0[] =
{
    AUD_MCH_SEL_AMIC01,
    AUD_MCH_SEL_SRC,
    AUD_MCH_SEL_NULL,
    AUD_MCH_SEL_NULL,
};

static const int mch_sel_ai_adc_1[] =
{
    AUD_MCH_SEL_AMIC23,
    AUD_MCH_SEL_SRC,
    AUD_MCH_SEL_NULL,
    AUD_MCH_SEL_NULL,
};

static const int mch_sel_ai_adc_2[] =
{
    AUD_MCH_SEL_AMIC01,
    AUD_MCH_SEL_AMIC23,
    AUD_MCH_SEL_SRC,
    AUD_MCH_SEL_NULL,
};

static const int mch_sel_ai_amic_dmic[] =
{
    AUD_MCH_SEL_AMIC01,
    AUD_MCH_SEL_AMIC23,
    AUD_MCH_SEL_DMIC01,
    AUD_MCH_SEL_DMIC23,
};

static const int mch_sel_ai_dmic_0[] =
{
    AUD_MCH_SEL_DMIC01,
    AUD_MCH_SEL_SRC,
    AUD_MCH_SEL_NULL,
    AUD_MCH_SEL_NULL,
};

static const int mch_sel_ai_dmic_1[] =
{
    AUD_MCH_SEL_NULL,
    AUD_MCH_SEL_SRC,
    AUD_MCH_SEL_DMIC01,
    AUD_MCH_SEL_DMIC23,
};

static const int mch_sel_ai_i2s_rx_0[] =
{
    AUD_MCH_SEL_I2S_RX01,
    AUD_MCH_SEL_NULL,
    AUD_MCH_SEL_NULL,
    AUD_MCH_SEL_NULL,
};

static const int mch_sel_ai_i2s_rx_1[] =
{
    AUD_MCH_SEL_I2S_RX01,
    AUD_MCH_SEL_I2S_RX23,
    AUD_MCH_SEL_NULL,
    AUD_MCH_SEL_NULL,
};

static const int mch_sel_ai_i2s_rx_2[] =
{
    AUD_MCH_SEL_I2S_RX01,
    AUD_MCH_SEL_I2S_RX23,
    AUD_MCH_SEL_I2S_RX45,
    AUD_MCH_SEL_I2S_RX67,
};

static const struct audio_mch_bind mch_bind_ai_adc[] =
{
    { 1, 4, mch_sel_ai_adc_0 },
    { 2, 4, mch_sel_ai_adc_0 },
};

static const struct audio_mch_bind mch_bind_ai_dmic[] =
{
    { 1, 4, mch_sel_ai_dmic_0 },
    { 2, 4, mch_sel_ai_dmic_0 },
    { 4, 8, mch_sel_ai_dmic_1 },
};

static const struct audio_mch_bind mch_bind_ai_i2s_rx[] =
{
    { 2, 2, mch_sel_ai_i2s_rx_0 },
    { 4, 4, mch_sel_ai_i2s_rx_1 },
    { 8, 8, mch_sel_ai_i2s_rx_2 },
};

static const struct audio_mch_bind mch_bind_ai_adc_d2[] =
{
    { 1, 4, mch_sel_ai_adc_1 },
    { 2, 4, mch_sel_ai_adc_1 },
};

static const struct audio_mch_bind mch_bind_ai_adc_4ch[] =
{
    { 4, 8, mch_sel_ai_adc_2 },
};

static const struct audio_mch_bind mch_bind_ai_amic_dmic_4ch[] =
{
    { 8, 8, mch_sel_ai_amic_dmic },
};

static const struct audio_info_mch info_mch_ai_adc[] =
{
    { AUD_MCH_SET_W1, mch_bind_ai_adc, ARRAY_SIZE(mch_bind_ai_adc), AUD_MCH_CLK_REF_ADC },
};

static const struct audio_info_mch info_mch_ai_dmic[] =
{
    { AUD_MCH_SET_W1, mch_bind_ai_dmic, ARRAY_SIZE(mch_bind_ai_dmic), AUD_MCH_CLK_REF_DMIC },
};

static const struct audio_info_mch info_mch_ai_i2s_rx[] =
{
    { AUD_MCH_SET_W1, mch_bind_ai_i2s_rx, ARRAY_SIZE(mch_bind_ai_i2s_rx), AUD_MCH_CLK_REF_I2S_TDM_RX },
};

static const struct audio_info_mch info_mch_ai_adc_d2[] =
{
    { AUD_MCH_SET_W2, mch_bind_ai_adc_d2, ARRAY_SIZE(mch_bind_ai_adc_d2), AUD_MCH_CLK_REF_ADC },
};

static const struct audio_info_mch info_mch_ai_adc_4ch[] =
{
    { AUD_MCH_SET_W2, mch_bind_ai_adc_4ch, ARRAY_SIZE(mch_bind_ai_adc_4ch), AUD_MCH_CLK_REF_ADC },
};

static const struct audio_info_mch info_mch_ai_dmic_d2[] =
{
    { AUD_MCH_SET_W2, mch_bind_ai_dmic, ARRAY_SIZE(mch_bind_ai_dmic), AUD_MCH_CLK_REF_DMIC },
};

static const struct audio_info_mch info_mch_ai_i2s_rx_d2[] =
{
    { AUD_MCH_SET_W2, mch_bind_ai_i2s_rx, ARRAY_SIZE(mch_bind_ai_i2s_rx), AUD_MCH_CLK_REF_I2S_TDM_RX },
};

static const struct audio_info_mch info_mch_ai_amic_dmic_4ch[] =
{
    { AUD_MCH_SET_W2, mch_bind_ai_amic_dmic_4ch, ARRAY_SIZE(mch_bind_ai_amic_dmic_4ch), AUD_MCH_CLK_REF_ADC },
};

static const int i2s_clk_ref_list_ai_i2s_rx[][2] =
{
    { AUD_I2S_CODEC_RX, AUD_I2S_CLK_REF_I2S_TDM_RX },
};

static const struct audio_ai_dev_info dev_infos_ai_mic[] =
{
    {
        .dma = AUD_DMA_WRITER1,
        .i2s_if = AUD_I2S_IF_NULL,
        .use_i2s = FALSE,
        .use_tdm = FALSE,
        .atop_path = AUD_ADC_MICIN,
        .use_atop = TRUE,
        .mux_list_for_config_pcm = mux_list_for_config_pcm_ai_adc,
        .num_mux_config_pcm = ARRAY_SIZE(mux_list_for_config_pcm_ai_adc),
        .mux_list_for_config_i2s = NULL,
        .num_mux_config_i2s = 0,
        .dpga_list = dpga_list_ai_adc,
        .num_dpga = ARRAY_SIZE(dpga_list_ai_adc),
        .use_mch = TRUE,
        .info_mch = info_mch_ai_adc,
        .i2sIf_cfg_private_data = NULL,
        .adc_sel = AUD_ADC_SEL_MICIN,
        .use_dmic = FALSE,
        .use_aec = TRUE,
    },
};

static const struct audio_ai_dev_info dev_infos_ai_dmic[] =
{
    {
        .dma = AUD_DMA_WRITER1,
        .i2s_if = AUD_I2S_IF_NULL,
        .use_i2s = FALSE,
        .use_tdm = FALSE,
        .use_atop = FALSE,
        .mux_list_for_config_pcm = mux_list_for_config_pcm_ai_dmic,
        .num_mux_config_pcm = ARRAY_SIZE(mux_list_for_config_pcm_ai_dmic),
        .mux_list_for_config_i2s = NULL,
        .num_mux_config_i2s = 0,
        .dpga_list = NULL,
        .num_dpga = 0,
        .use_mch = TRUE,
        .info_mch = info_mch_ai_dmic,
        .i2sIf_cfg_private_data = NULL,
        .adc_sel = AUD_ADC_SEL_NULL,
        .use_dmic = TRUE,
        .use_aec = TRUE,
    },
};

static const struct audio_ai_dev_info dev_infos_ai_i2s_rx[] =
{
    {
        .dma = AUD_DMA_WRITER1,
        .i2s_if = AUD_I2S_IF_CODEC_RX,
        .use_i2s = TRUE,
        .use_tdm = FALSE,
        .use_atop = FALSE,
        .mux_list_for_config_pcm = NULL,
        .num_mux_config_pcm = 0,
        .mux_list_for_config_i2s = mux_list_for_config_i2s_ai_i2s_rx,
        .num_mux_config_i2s = ARRAY_SIZE(mux_list_for_config_i2s_ai_i2s_rx),
        .dpga_list = NULL,
        .num_dpga = 0,
        .use_mch = TRUE,
        .info_mch = info_mch_ai_i2s_rx,
        .i2sIf_cfg_private_data = (void *)i2s_clk_ref_list_ai_i2s_rx,
        .adc_sel = AUD_ADC_SEL_NULL,
        .use_dmic = FALSE,
        .use_aec = FALSE,
    },
};

static const struct audio_ai_dev_info dev_infos_ai_line_in[] =
{
    {
        .dma = AUD_DMA_WRITER1,
        .i2s_if = AUD_I2S_IF_NULL,
        .use_i2s = FALSE,
        .use_tdm = FALSE,
        .atop_path = AUD_ADC_LINEIN,
        .use_atop = TRUE,
        .mux_list_for_config_pcm = mux_list_for_config_pcm_ai_adc,
        .num_mux_config_pcm = ARRAY_SIZE(mux_list_for_config_pcm_ai_adc),
        .mux_list_for_config_i2s = NULL,
        .num_mux_config_i2s = 0,
        .dpga_list = dpga_list_ai_adc,
        .num_dpga = ARRAY_SIZE(dpga_list_ai_adc),
        .use_mch = TRUE,
        .info_mch = info_mch_ai_adc,
        .i2sIf_cfg_private_data = NULL,
        .adc_sel = AUD_ADC_SEL_LINEIN,
        .use_dmic = FALSE,
        .use_aec = TRUE,
    },
};

static const struct audio_ai_dev_info dev_infos_ai_mic_d2[] =
{
    {
        .dma = AUD_DMA_WRITER2,
        .i2s_if = AUD_I2S_IF_NULL,
        .use_i2s = FALSE,
        .use_tdm = FALSE,
        .atop_path = AUD_ADC_MICIN,
        .use_atop = TRUE,
        .mux_list_for_config_pcm = mux_list_for_config_pcm_ai_adc_d2,
        .num_mux_config_pcm = ARRAY_SIZE(mux_list_for_config_pcm_ai_adc_d2),
        .mux_list_for_config_i2s = NULL,
        .num_mux_config_i2s = 0,
        .dpga_list = dpga_list_ai_adc_d2,
        .num_dpga = ARRAY_SIZE(dpga_list_ai_adc_d2),
        .use_mch = TRUE,
        .info_mch = info_mch_ai_adc_d2,
        .i2sIf_cfg_private_data = NULL,
        .adc_sel = AUD_ADC_SEL_MICIN2,
        .use_dmic = FALSE,
        .use_aec = TRUE,
    },
};

static const struct audio_ai_dev_info dev_infos_ai_mic_4ch[] =
{
    {
        .dma = AUD_DMA_WRITER2,
        .i2s_if = AUD_I2S_IF_NULL,
        .use_i2s = FALSE,
        .use_tdm = FALSE,
        .atop_path = AUD_ADC_MICIN,
        .use_atop = TRUE,
        .mux_list_for_config_pcm = mux_list_for_config_pcm_ai_adc_4ch,
        .num_mux_config_pcm = ARRAY_SIZE(mux_list_for_config_pcm_ai_adc_4ch),
        .mux_list_for_config_i2s = NULL,
        .num_mux_config_i2s = 0,
        .dpga_list = dpga_list_ai_adc_4ch,
        .num_dpga = ARRAY_SIZE(dpga_list_ai_adc_4ch),
        .use_mch = TRUE,
        .info_mch = info_mch_ai_adc_4ch,
        .i2sIf_cfg_private_data = NULL,
        .adc_sel = AUD_ADC_SEL_MICIN_4CH,
        .use_dmic = FALSE,
        .use_aec = TRUE,
    },
};

static const struct audio_ai_dev_info dev_infos_ai_dmic_d2[] =
{
    {
        .dma = AUD_DMA_WRITER2,
        .i2s_if = AUD_I2S_IF_NULL,
        .use_i2s = FALSE,
        .use_tdm = FALSE,
        .use_atop = FALSE,
        .mux_list_for_config_pcm = mux_list_for_config_pcm_ai_dmic_d2,
        .num_mux_config_pcm = ARRAY_SIZE(mux_list_for_config_pcm_ai_dmic_d2),
        .mux_list_for_config_i2s = NULL,
        .num_mux_config_i2s = 0,
        .dpga_list = NULL,
        .num_dpga = 0,
        .use_mch = TRUE,
        .info_mch = info_mch_ai_dmic_d2,
        .i2sIf_cfg_private_data = NULL,
        .adc_sel = AUD_ADC_SEL_NULL,
        .use_dmic = TRUE,
        .use_aec = TRUE,
    },
};

static const struct audio_ai_dev_info dev_infos_ai_i2s_rx_d2[] =
{
    {
        .dma = AUD_DMA_WRITER2,
        .i2s_if = AUD_I2S_IF_CODEC_RX,
        .use_i2s = TRUE,
        .use_tdm = FALSE,
        .use_atop = FALSE,
        .mux_list_for_config_pcm = NULL,
        .num_mux_config_pcm = 0,
        .mux_list_for_config_i2s = mux_list_for_config_i2s_ai_i2s_rx_d2,
        .num_mux_config_i2s = ARRAY_SIZE(mux_list_for_config_i2s_ai_i2s_rx_d2),
        .dpga_list = NULL,
        .num_dpga = 0,
        .use_mch = TRUE,
        .info_mch = info_mch_ai_i2s_rx_d2,
        .i2sIf_cfg_private_data = (void *)i2s_clk_ref_list_ai_i2s_rx,
        .adc_sel = AUD_ADC_SEL_NULL,
        .use_dmic = FALSE,
        .use_aec = FALSE,
    },
};

static const struct audio_ai_dev_info dev_infos_ai_amic_dmic_4ch[] =
{
    {
        .dma = AUD_DMA_WRITER2,
        .i2s_if = AUD_I2S_IF_NULL,
        .use_i2s = FALSE,
        .use_tdm = FALSE,
        .atop_path = AUD_ADC_MICIN,
        .use_atop = TRUE,
        .mux_list_for_config_pcm = mux_list_for_config_pcm_ai_adc_4ch,
        .num_mux_config_pcm = ARRAY_SIZE(mux_list_for_config_pcm_ai_adc_4ch),
        .mux_list_for_config_i2s = NULL,
        .num_mux_config_i2s = 0,
        .dpga_list = dpga_list_ai_adc_4ch,
        .num_dpga = ARRAY_SIZE(dpga_list_ai_adc_4ch),
        .use_mch = TRUE,
        .info_mch = info_mch_ai_amic_dmic_4ch,
        .i2sIf_cfg_private_data = NULL,
        .adc_sel = AUD_ADC_SEL_MICIN_4CH,
        .use_dmic = TRUE,
        .use_aec = FALSE,
    },
};

static const struct audio_ao_dev audio_ao_devs[] =
{
    { AUD_AO_DEV_LINE_OUT, dev_infos_ao_line_out, dev_ops_ao_line_out },
    { AUD_AO_DEV_I2S_TX, dev_infos_ao_i2s_tx, dev_ops_ao_i2s_tx },
    { AUD_AO_DEV_LINE_OUT_D1_L, dev_infos_ao_line_out_d1_l, dev_ops_ao_line_out },
    { AUD_AO_DEV_LINE_OUT_D2_L, dev_infos_ao_line_out_d2_l, dev_ops_ao_line_out },
    { AUD_AO_DEV_HDMI, dev_infos_ao_hdmi, dev_ops_ao_hdmi },
};

static const struct audio_ai_dev audio_ai_devs[] =
{
    { AUD_AI_DEV_AMIC, dev_infos_ai_mic, dev_ops_ai_adc },
    { AUD_AI_DEV_DMIC, dev_infos_ai_dmic, dev_ops_ai_dmic },
    { AUD_AI_DEV_I2S_RX, dev_infos_ai_i2s_rx, dev_ops_ai_i2s_rx },
    { AUD_AI_DEV_LINE_IN, dev_infos_ai_line_in, dev_ops_ai_adc },
    { AUD_AI_DEV_AMIC_D2, dev_infos_ai_mic_d2, dev_ops_ai_adc },
    { AUD_AI_DEV_AMIC_4CH, dev_infos_ai_mic_4ch, dev_ops_ai_adc },
    { AUD_AI_DEV_DMIC_D2, dev_infos_ai_dmic_d2, dev_ops_ai_dmic },
    { AUD_AI_DEV_I2S_RX_D2, dev_infos_ai_i2s_rx_d2, dev_ops_ai_i2s_rx },
    { AUD_AI_DEV_AMIC_DMIC_4CH, dev_infos_ai_amic_dmic_4ch, dev_ops_ai_adc },
};

struct audio_card card =
{
    .name = "mercury6",
    .ao_devs = audio_ao_devs,
    .ai_devs = audio_ai_devs,
    .num_ao_devs = ARRAY_SIZE(audio_ao_devs),
    .num_ai_devs = ARRAY_SIZE(audio_ai_devs),
    .i2sIfs = audio_i2sIfs,
    .num_i2sIfs = ARRAY_SIZE(audio_i2sIfs),
    .i2ss = audio_i2ss,
    .num_i2ss = ARRAY_SIZE(audio_i2ss),
    .dmas = NULL,
    .num_dmas = 0,
    .dmics = audio_dmics,
    .num_dmic = 0,
    .dts = audio_dts_cfg,
};
