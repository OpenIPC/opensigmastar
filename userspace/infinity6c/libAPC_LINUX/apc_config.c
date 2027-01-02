#include <math.h>
#include <string.h>

#include "apc_internal.h"

#define BAND_STEP   0.80124223f
#define LOG2_PER_DB 0.16611296f
#define LN_2        0.6931471805599453
#define FROM_Q8     0.00390625f

static const char *const channel_name[APC_CHANNELS] = {"", "Channel 2 "};

static float table_value(const short *table, int band)
{
    float position = (float)band * BAND_STEP;
    float below    = (float)floor((double)position);
    int   low      = (int)below;
    int   high     = (int)(float)ceil((double)position);

    if (high > APC_POINTS)
        high = APC_POINTS;
    return table[low] + ((float)table[high] - (float)table[low]) * (position - below);
}

static void set_equalizer_gains(const short *db, float *gains)
{
    int i;

    for (i = 0; i < NN_BINS; i++)
    {
        float value = table_value(db, i);

        if (value > 20.0f)
            ALGO_WRN("[eq_table_mapping]Warning! EQ setting could not be bigger than 20dB. %f", (double)value);
        if (value < -100.0f)
            ALGO_WRN("[eq_table_mapping]Warning! EQ setting could not be smaller than -100dB. %f", (double)value);
        gains[i] = (float)exp((double)(value * LOG2_PER_DB) * LN_2);
    }
}

static void add_high_pass_gains(const int16_t *table, float *gains)
{
    int i;

#ifdef CHIP_IFORD
    gains[0] = gains[0] * (float)table[0] * FROM_Q8;
#else
    gains[0] = 0;
#endif
    for (i = 1; i < NN_BINS; i++)
        gains[i] = gains[i] * table_value(table, i) * FROM_Q8;
}

static ALGO_APC_RET configure_anr(struct apc_object *apc, const AudioAnrConfig *config, const char *function)
{
    unsigned int channel;

    if (!apc->anr)
    {
        ALGO_WRN("[_%s]Warning! No allocate anr_config buffer.", function);
        return ALGO_APC_RET_SUCCESS;
    }
    apc->anr_config = *config;
    for (channel = 0; channel < apc->init.channel; channel++)
    {
        ALGO_ANR_RET ret = nr_configure(&apc->anr->nr[channel], config);

        if (ret)
        {
            ALGO_ERR("[_%s]Fail! %sANR Config Fail.", function, channel_name[channel]);
            return apc_anr_error(ret);
        }
    }
    return ALGO_APC_RET_SUCCESS;
}

static ALGO_APC_RET configure_eq(struct apc_object *apc, const AudioEqConfig *config, const char *function)
{
    unsigned int channel;

    if (!apc->eq)
    {
        ALGO_WRN("[_%s]Warning! No allocate eq_config buffer.", function);
        return ALGO_APC_RET_SUCCESS;
    }
    apc->eq_config = *config;
    if (!config->eq_enable)
        return ALGO_APC_RET_SUCCESS;
    for (channel = 0; channel < apc->init.channel; channel++)
    {
        ALGO_EQ_RET ret = eq_configure(&apc->eq[channel], config);

        if (ret)
        {
            ALGO_ERR("[_%s]Fail! %sEQ Config Fail.", function, channel_name[channel]);
            return apc_eq_error(ret);
        }
    }
    return ALGO_APC_RET_SUCCESS;
}

static ALGO_APC_RET configure_hpf(struct apc_object *apc, const AudioHpfConfig *config, const char *function)
{
    unsigned int channel;

    if (!apc->eq)
    {
        ALGO_WRN("[_%s]Warning! No allocate hpf_config buffer.", function);
        return ALGO_APC_RET_SUCCESS;
    }
    apc->hpf_config = *config;
    if (!config->hpf_enable || !config->user_mode)
        return ALGO_APC_RET_SUCCESS;
    for (channel = 0; channel < apc->init.channel; channel++)
    {
        ALGO_EQ_RET ret = eq_configure_high_pass(&apc->eq[channel], config->cutoff_frequency);

        if (ret)
        {
            ALGO_ERR("[_%s]Fail! %sHPF Config Fail.", function, channel_name[channel]);
            return apc_eq_error(ret);
        }
    }
    return ALGO_APC_RET_SUCCESS;
}

static ALGO_APC_RET configure_agc(struct apc_object *apc, const AudioAgcConfig *config, const char *function)
{
    unsigned int channel;
    ALGO_AGC_RET ret;

    if (!apc->agc)
    {
        ALGO_WRN("[_%s]Warning! No allocate agc_config buffer.", function);
        return ALGO_APC_RET_SUCCESS;
    }
    apc->agc_config = *config;
    if (config->user_mode != APC_AGC_LEVEL && config->user_mode != APC_AGC_SPECTRUM)
        return ALGO_APC_RET_SUCCESS;
    ret = agc_check_config(config);
    if (ret)
    {
        ALGO_ERR("[_%s]Fail! AGC user_mode %d Config Fail.", function, config->user_mode);
        return apc_agc_error(ret);
    }
    for (channel = 0; channel < apc->init.channel; channel++)
    {
        if (config->user_mode == APC_AGC_LEVEL)
            agc_level_config(&apc->agc->level[channel], config);
        else
            agc_spectrum_config(&apc->agc->spectrum[channel], config);
    }
    return ALGO_APC_RET_SUCCESS;
}

static ALGO_APC_RET configure_network(struct apc_object *apc, const AudioEqConfig *eq_config,
                                      const AudioHpfConfig *hpf_config, const AudioAgcConfig *agc_config)
{
    struct nr_network *network = &apc->anr->nr[0].network;
    struct nr_network *second  = &apc->anr->nr[1].network;
    int16_t            table[_EQ_BAND_NUM];

    if (agc_config && apc->agc && apc->agc_config.user_mode == APC_AGC_SPECTRUM)
    {
        network->has_extra_gains = 0;
        second->has_extra_gains  = 0;
        return ALGO_APC_RET_SUCCESS;
    }
    if (eq_config && apc->eq_config.eq_enable)
    {
        if (apc->eq_config.user_mode)
            set_equalizer_gains(apc->eq_config.eq_gain_db, network->extra_gains);
        else
            audio_fill(network->extra_gains, NN_BINS, 1.0f);
        network->has_extra_gains = 1;
    }
    if (hpf_config && apc->hpf_config.hpf_enable)
    {
        if (eq_find_high_pass(apc->init.sample_rate, apc->hpf_config.cutoff_frequency, table))
            return ALGO_APC_HPF_RET_INVALID_TABLE;
        add_high_pass_gains(table, network->extra_gains);
        network->has_extra_gains = 1;
    }
    second->has_extra_gains = network->has_extra_gains;
    memcpy(second->extra_gains, network->extra_gains, sizeof(network->extra_gains));
    apc->reduce_latency = 1;
    return ALGO_APC_RET_SUCCESS;
}

ALGO_APC_RET IaaApc_Config(APC_HANDLE handle, AudioAnrConfig *anr_config, AudioEqConfig *eq_config,
                           AudioHpfConfig *hpf_config, AudioVadConfig *vad_config,
                           AudioDereverbConfig *dereverb_config, AudioAgcConfig *agc_config)
{
    struct apc_object *apc = handle;
    ALGO_APC_RET       ret = ALGO_APC_RET_SUCCESS;

    (void)vad_config;
    (void)dereverb_config;
    if (apc_is_null(apc, __func__))
        return ALGO_APC_RET_INVALID_HANDLE;
    if (apc_not_ready(apc, apc->initialized, "init", __func__))
        return ALGO_APC_RET_INVALID_CALLING;
    if (anr_config)
        ret = configure_anr(apc, anr_config, __func__);
    if (!ret && eq_config)
        ret = configure_eq(apc, eq_config, __func__);
    if (!ret && hpf_config)
        ret = configure_hpf(apc, hpf_config, __func__);
    if (!ret && agc_config)
        ret = configure_agc(apc, agc_config, __func__);
    if (ret)
        return ret;
    apc->reduce_latency = 0;
    if (anr_config && apc->anr_config.anr_enable == 1 && apc->anr->nr[0].filter_mode == ANR_MODE_NN)
        ret = configure_network(apc, eq_config, hpf_config, agc_config);
    if (ret)
        return ret;
    ALGO_MSG("apc_handle->reduce_latency_flag:%d", apc->reduce_latency);
    apc->configured = 1;
    return ALGO_APC_RET_SUCCESS;
}

ALGO_APC_RET IaaApc_GetConfig(APC_HANDLE handle, AudioProcessInit *audio_process_init, AudioAnrConfig *anr_config,
                              AudioEqConfig *eq_config, AudioHpfConfig *hpf_config, AudioVadConfig *vad_config,
                              AudioDereverbConfig *dereverb_config, AudioAgcConfig *agc_config)
{
    const struct apc_object *apc = handle;

    (void)vad_config;
    (void)dereverb_config;
    if (apc_is_null(apc, __func__))
        return ALGO_APC_RET_INVALID_HANDLE;
    if (apc_not_ready(apc, apc->configured, "config", __func__))
        return ALGO_APC_RET_INVALID_CALLING;
    if (apc_no_pointer(audio_process_init, __func__))
        return ALGO_APC_RET_FAILED;
    *audio_process_init = apc->init;
    if (!apc->anr)
        ALGO_WRN("[_%s]Warning! The NR Buffer is NULL.", __func__);
    else if (!anr_config)
        ALGO_WRN("[_%s]Warning! The anr_config is NULL.", __func__);
    else
        *anr_config = apc->anr_config;
    if (!apc->agc)
        ALGO_WRN("[_%s]Warning! AGC Buffer is NULL.", __func__);
    else if (!agc_config)
        ALGO_WRN("[_%s]Warning! The agc_config is NULL.", __func__);
    else
        *agc_config = apc->agc_config;
    if (!apc->eq)
    {
        ALGO_WRN("[_%s]Warning! EQ/HPF Buffer is NULL.", __func__);
        return ALGO_APC_RET_SUCCESS;
    }
    if (!eq_config)
        ALGO_WRN("[_%s]Warning! The eq_config is NULL.", __func__);
    else
        *eq_config = apc->eq_config;
    if (!hpf_config)
        ALGO_WRN("[_%s]Warning! The hpf_config is NULL.", __func__);
    else
        *hpf_config = apc->hpf_config;
    return ALGO_APC_RET_SUCCESS;
}

static ALGO_APC_RET check_spectrum_agc(const struct apc_object *apc, const char *function)
{
    if (apc_is_null(apc, function))
        return ALGO_APC_RET_INVALID_HANDLE;
    if (apc_not_ready(apc, apc->initialized, "init", function))
        return ALGO_APC_RET_INVALID_CALLING;
    if (!apc->agc || !apc->agc_config.agc_enable || apc->agc_config.user_mode != APC_AGC_SPECTRUM)
    {
        ALGO_ERR("[_%s]Fail! Need enable frequency domain AGC.", function);
        return ALGO_APC_RET_INVALID_CALLING;
    }
    return ALGO_APC_RET_SUCCESS;
}

ALGO_APC_RET IaaApc_SetAgcFreqBand(APC_HANDLE handle, int *frequency_band)
{
    struct apc_object *apc = handle;
    ALGO_APC_RET       ret = check_spectrum_agc(apc, __func__);
    unsigned int       channel;

    if (ret)
        return ret;
    if (apc_no_pointer(frequency_band, __func__))
        return ALGO_APC_RET_FAILED;
    if (agc_check_bands(frequency_band, apc->init.sample_rate))
    {
        apc->configured = 0;
        ALGO_ERR("[AGC]Fail! SetFreqBand fail.");
        return ALGO_APC_AGC_RET_INVALID_FREQUENCY_BAND;
    }
    for (channel = 0; channel < apc->init.channel; channel++)
        agc_spectrum_set_bands(&apc->agc->spectrum[channel], frequency_band, apc->init.sample_rate);
    return ALGO_APC_RET_SUCCESS;
}

static ALGO_APC_RET set_band_curve(struct apc_object *apc, int band, const int *input, const int *output,
                                   const char *function)
{
    static const char *const names[_AGC_FREQ_BAND_NUM] = {"Low", "Mid", "High"};
    ALGO_APC_RET             ret                       = check_spectrum_agc(apc, function);
    unsigned int             channel;

    if (ret)
        return ret;
    if (apc_no_pointer(input, function) || apc_no_pointer(output, function))
        return ALGO_APC_RET_FAILED;
    ret = apc_agc_error(agc_check_band_curve(input, output));
    if (ret)
    {
        if (band == 0)
            apc->configured = 0;
        ALGO_ERR("[AGC]Fail! Set%sFreqCompressionRatioCurve fail.", names[band]);
        return ret;
    }
    for (channel = 0; channel < apc->init.channel; channel++)
        agc_spectrum_set_curve(&apc->agc->spectrum[channel].band[band], input, output);
    return ALGO_APC_RET_SUCCESS;
}

ALGO_APC_RET IaaApc_SetLowFreqCompressionRatioCurve(APC_HANDLE handle, int *input, int *output)
{
    return set_band_curve(handle, 0, input, output, __func__);
}

ALGO_APC_RET IaaApc_SetMidFreqCompressionRatioCurve(APC_HANDLE handle, int *input, int *output)
{
    return set_band_curve(handle, 1, input, output, __func__);
}

ALGO_APC_RET IaaApc_SetHighFreqCompressionRatioCurve(APC_HANDLE handle, int *input, int *output)
{
    return set_band_curve(handle, 2, input, output, __func__);
}

ALGO_APC_RET IaaApc_SetCompressionRatioCurve(APC_HANDLE handle, short *input, short *output, int curve_len)
{
    struct apc_object *apc = handle;
    unsigned int       channel;
    int                i;

    if (apc_is_null(apc, __func__))
        return ALGO_APC_RET_INVALID_HANDLE;
    if (!apc->agc)
        ALGO_ERR("[AGC] Fail! Need allocate buffer for agc setting.");
    if (apc_not_ready(apc, apc->initialized, "init", __func__))
        return ALGO_APC_RET_INVALID_CALLING;
    if (apc_no_pointer(apc->agc, __func__) || apc_no_pointer(input, __func__) || apc_no_pointer(output, __func__))
        return ALGO_APC_RET_FAILED;
    if (curve_len > AGC_CURVE_MAX || agc_check_curve(input, output, curve_len))
        return ALGO_APC_AGC_RET_INVALID_COMPRESSION_RATIO;
    for (channel = 0; channel < apc->init.channel; channel++)
        for (i = 0; i < curve_len; i++)
        {
            apc->agc->level[channel].curve_input[i]  = input[i];
            apc->agc->level[channel].curve_output[i] = output[i];
        }
    ALGO_MSG("[_%s]Set compression ratio curve succeed.", __func__);
    return ALGO_APC_RET_SUCCESS;
}
