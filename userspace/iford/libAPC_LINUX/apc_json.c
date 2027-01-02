#include <string.h>

#include "apc_internal.h"
#include "audio_json.h"

struct eq_design
{
    int               id;
    AudioFilterConfig config;
};

static int check_json(int valid, const char *buffer, const char *path, const char *function)
{
    if (valid && buffer && path)
        return 0;
    ALGO_ERR("[_%s]Fail! The structure, the json buffer or the path of json file is NULL.", function);
    return -1;
}

static int read_items(const struct audio_json_item *items, unsigned int count, int valid, char *buffer,
                      const char *path, unsigned int size, const char *function, int null_error, int read_error)
{
    if (check_json(valid, buffer, path, function))
        return null_error;
    return audio_json_read(function, buffer, path, size, items, count) ? read_error : 0;
}

static int read_init(unsigned int *points, unsigned int *channel, void *sample_rate, int valid, char *buffer,
                     const char *path, unsigned int size, const char *function, int null_error, int read_error)
{
    const struct audio_json_item items[] = {
        {"point_number", AUDIO_JSON_UINT, points, 1},
        {"channel", AUDIO_JSON_UINT, channel, 1},
        {"sample_rate", AUDIO_JSON_INT, sample_rate, 1},
    };

    return read_items(items, AUDIO_JSON_COUNT(items), valid, buffer, path, size, function, null_error, read_error);
}

ALGO_ANR_RET IaaAnr_InitReadFromJson(AudioAnrInit *anr_init, char *jsonBuffer, char *jsonfile, unsigned int buffSize)
{
    return read_init(&anr_init->point_number, &anr_init->channel, &anr_init->sample_rate, anr_init != NULL, jsonBuffer,
                     jsonfile, buffSize, __func__, ALGO_ANR_RET_INVALID_HANDLE, ALGO_ANR_RET_FAILED);
}

ALGO_ANR_RET IaaAnr_ConfigReadFromJson(AudioAnrConfig *anr_config, char *jsonBuffer, char *jsonfile,
                                       unsigned int buffSize)
{
    const struct audio_json_item items[] = {
        {"anr_config_anr_enable", AUDIO_JSON_UINT, &anr_config->anr_enable, 1},
        {"anr_config_user_mode", AUDIO_JSON_UINT, &anr_config->user_mode, 1},
        {"anr_config_anr_filter_mode", AUDIO_JSON_INT, &anr_config->anr_filter_mode, 1},
        {"anr_config_anr_smooth_level", AUDIO_JSON_UINT, &anr_config->anr_smooth_level, 1},
        {"anr_config_anr_converge_speed", AUDIO_JSON_INT, &anr_config->anr_converge_speed, 1},
        {"anr_config_anr_intensity_band", AUDIO_JSON_INT, anr_config->anr_intensity_band, ANR_BAND_LIMITS},
        {"anr_config_anr_intensity", AUDIO_JSON_INT, anr_config->anr_intensity, ANR_BANDS},
    };

    return read_items(items, AUDIO_JSON_COUNT(items), anr_config != NULL, jsonBuffer, jsonfile, buffSize, __func__,
                      ALGO_ANR_RET_INVALID_HANDLE, ALGO_ANR_RET_FAILED);
}

ALGO_ANR_RET IaaAnr_NrEstimateReferAec(ANR_HANDLE handle, short *aec_in)
{
    struct anr_object *anr = handle;
    unsigned int       channel;

    if (!anr)
    {
        ALGO_ERR("[_%s]Fail! The anr handle is NULL.", __func__);
        return ALGO_ANR_RET_INVALID_HANDLE;
    }
    if (!anr->config.anr_enable)
    {
        ALGO_WRN("[_%s]Warning! Need enable ANR.", __func__);
        return ALGO_ANR_RET_SUCCESS;
    }
    if (anr->config.anr_filter_mode == ANR_MODE_NN)
    {
        ALGO_WRN("[_%s]Warning! Only support anr filter mode 0~4.", __func__);
        return ALGO_ANR_RET_SUCCESS;
    }
    for (channel = 0; channel < anr->init.channel; channel++)
    {
        anr->nr[channel].has_reference = 1;
        eq_load_frame(anr->reference[channel], aec_in, channel, anr->init.channel);
        eq_analyse(&anr->fft, anr->reference[channel], anr->nr[channel].reference);
    }
    return ALGO_ANR_RET_SUCCESS;
}

unsigned int IaaEq_GetJsonFileSize(char *jsonfile)
{
    return audio_json_check_size("_IaaEq_GetJsonFileSize", jsonfile);
}

ALGO_EQ_RET IaaEq_InitReadFromJson(AudioEqInit *eq_init, char *jsonBuffer, char *jsonfile, unsigned int buffSize)
{
    return read_init(&eq_init->point_number, &eq_init->channel, &eq_init->sample_rate, eq_init != NULL, jsonBuffer,
                     jsonfile, buffSize, __func__, ALGO_EQ_RET_INVALID_HANDLE, ALGO_EQ_RET_FAILED);
}

ALGO_EQ_RET IaaEq_ConfigReadFromJson(AudioEqConfig *eq_config, AudioHpfConfig *hpf_config, char *jsonBuffer,
                                     char *jsonfile, unsigned int buffSize)
{
    const struct audio_json_item items[] = {
        {"eq_config_eq_enable", AUDIO_JSON_UINT, &eq_config->eq_enable, 1},
        {"eq_config_user_mode", AUDIO_JSON_UINT, &eq_config->user_mode, 1},
        {"eq_config_eq_gain_db", AUDIO_JSON_SHORT, eq_config->eq_gain_db, _EQ_BAND_NUM},
        {"hpf_config_hpf_enable", AUDIO_JSON_UINT, &hpf_config->hpf_enable, 1},
        {"hpf_config_user_mode", AUDIO_JSON_UINT, &hpf_config->user_mode, 1},
        {"hpf_config_cutoff_frequency", AUDIO_JSON_INT, &hpf_config->cutoff_frequency, 1},
    };

    return read_items(items, AUDIO_JSON_COUNT(items), eq_config && hpf_config, jsonBuffer, jsonfile, buffSize, __func__,
                      ALGO_EQ_RET_INVALID_HANDLE, ALGO_EQ_RET_FAILED);
}

static void read_design(struct eq_design *design, const cJSON *json)
{
    const struct audio_json_item items[] = {
        {"filter_design_id", AUDIO_JSON_INT, &design->id, 1},
        {"filter_design_q_factor", AUDIO_JSON_INT, &design->config.q_factor, 1},
        {"filter_design_f0", AUDIO_JSON_INT, &design->config.f0, 1},
        {"filter_design_type", AUDIO_JSON_INT, &design->config.type, 1},
        {"filter_design_gain", AUDIO_JSON_INT, &design->config.gain, 1},
    };
    unsigned int i;

    for (i = 0; i < AUDIO_JSON_COUNT(items); i++)
        audio_json_get(json, &items[i]);
}

static int read_designs(struct eq_design *designs, char *buffer, const char *path, unsigned int size)
{
    int                          number = 0;
    const struct audio_json_item count  = {"eq_filter_design_filter_number", AUDIO_JSON_INT, &number, 1};
    cJSON *                      json   = audio_json_open("_FilterDesignReadFromJson", buffer, path, size);
    const cJSON *                found;
    int                          i;

    if (!json)
        return -1;
    memset(designs, 0, EQ_FILTERS * sizeof(*designs));
    audio_json_get(json, &count);
    found = cJSON_GetObjectItem(json, "eq_filter_design");
    if (number > 0 && cJSON_IsArray(found))
    {
        if (cJSON_GetArraySize(found) != number)
            ALGO_WRN("[_FilterDesignReadFromJson]Warning! _filter_number and number of AudioEqFilterDesign is "
                     "inconsistent.");
        for (i = 0, found = found->child; found && i < EQ_FILTERS; i++, found = found->next)
            read_design(&designs[i], found);
    }
    cJSON_Delete(json);
    return number;
}

/* Returns -1 when a filter is wrong; eq is NULL without a buffer for the equalizer */
static int design_filters(struct eq_state *eq, unsigned int channels, char *buffer, const char *path,
                          unsigned int size, const char *function)
{
    struct eq_design designs[EQ_FILTERS];
    int              number = read_designs(designs, buffer, path, size);
    int              i;

    if (number < 0)
    {
        ALGO_ERR("[_%s]Fail! The number of AudioFilterDesign is invalid.", function);
        return -1;
    }
    if (number == 0)
    {
        ALGO_WRN("[_%s]Warning! There is no AudioFilterDesign.", function);
        return 0;
    }
    if (!eq)
    {
        ALGO_ERR("[_%s]Fail! Please initialize EQ buffer before %s.", function, function);
        return -1;
    }
    for (i = 0; i < EQ_FILTERS; i++)
        eq->filter[i].enable = 0;
    for (i = 1; i <= number; i++)
        if (i > EQ_FILTERS || designs[i - 1].id != i || eq_design(eq, i, &designs[i - 1].config))
        {
            ALGO_ERR("[_%s]Fail! The parameter of [_filter_design_id:%d] in json file is invalid or not in "
                     "ascending order.",
                     function, i);
            return -1;
        }
    if (channels == EQ_CHANNELS)
        eq[1] = eq[0];
    return 0;
}

ALGO_EQ_RET IaaEq_FilterDesignReadFromJson(EQ_HANDLE handle, char *jsonBuffer, char *jsonfile, unsigned int buffSize)
{
    struct eq_object *object = handle;

    if (check_json(object != NULL, jsonBuffer, jsonfile, __func__))
        return ALGO_EQ_RET_INVALID_HANDLE;
    if (design_filters(object->initialized ? object->eq : NULL, object->init.channel, jsonBuffer, jsonfile, buffSize,
                       __func__))
        return ALGO_EQ_RET_FAILED;
    return ALGO_EQ_RET_SUCCESS;
}

unsigned int IaaAgc_GetJsonFileSize(char *jsonfile)
{
    return audio_json_check_size("_IaaAgc_GetJsonFileSize", jsonfile);
}

ALGO_AGC_RET IaaAgc_InitReadFromJson(AudioAgcInit *agc_init, char *jsonBuffer, char *jsonfile, unsigned int buffSize)
{
    return read_init(&agc_init->point_number, &agc_init->channel, &agc_init->sample_rate, agc_init != NULL, jsonBuffer,
                     jsonfile, buffSize, __func__, ALGO_AGC_RET_INVALID_HANDLE, ALGO_AGC_RET_FAILED);
}

ALGO_AGC_RET IaaAgc_ConfigReadFromJson(AudioAgcConfig *agc_config, char *jsonBuffer, char *jsonfile,
                                       unsigned int buffSize)
{
    const struct audio_json_item items[] = {
        {"agc_config_agc_enable", AUDIO_JSON_UINT, &agc_config->agc_enable, 1},
        {"agc_config_user_mode", AUDIO_JSON_UINT, &agc_config->user_mode, 1},
        {"agc_config_gain_info_gain_max", AUDIO_JSON_INT, &agc_config->gain_info.gain_max, 1},
        {"agc_config_gain_info_gain_min", AUDIO_JSON_INT, &agc_config->gain_info.gain_min, 1},
        {"agc_config_gain_info_gain_init", AUDIO_JSON_INT, &agc_config->gain_info.gain_init, 1},
        {"agc_config_gain_step", AUDIO_JSON_UINT, &agc_config->gain_step, 1},
        {"agc_config_attack_time", AUDIO_JSON_UINT, &agc_config->attack_time, 1},
        {"agc_config_release_time", AUDIO_JSON_UINT, &agc_config->release_time, 1},
        {"agc_config_drop_gain_max", AUDIO_JSON_UINT, &agc_config->drop_gain_max, 1},
        {"agc_config_noise_gate_db", AUDIO_JSON_INT, &agc_config->noise_gate_db, 1},
        {"agc_config_noise_gate_attenuation_db", AUDIO_JSON_UINT, &agc_config->noise_gate_attenuation_db, 1},
        {"agc_config_noise_drop_gain_threshold", AUDIO_JSON_INT, &agc_config->drop_gain_threshold, 1},
        {"agc_config_compression_ratio_input", AUDIO_JSON_SHORT, agc_config->compression_ratio_input, _AGC_CR_NUM},
        {"agc_config_compression_ratio_output", AUDIO_JSON_SHORT, agc_config->compression_ratio_output, _AGC_CR_NUM},
    };

    return read_items(items, AUDIO_JSON_COUNT(items), agc_config != NULL, jsonBuffer, jsonfile, buffSize, __func__,
                      ALGO_AGC_RET_INVALID_HANDLE, ALGO_AGC_RET_FAILED);
}

static int read_bands(int *const *values, char *buffer, const char *path, unsigned int size, const char *function,
                      int null_error, int read_error)
{
    static const char *const names[] = {
        "agc_config_freqagc_freq_band",
        "agc_config_freqagc_compressionRatioArrayLowInput",
        "agc_config_freqagc_compressionRatioArrayLowOutput",
        "agc_config_freqagc_compressionRatioArrayMidInput",
        "agc_config_freqagc_compressionRatioArrayMidOutput",
        "agc_config_freqagc_compressionRatioArrayHighInput",
        "agc_config_freqagc_compressionRatioArrayHighOutput",
    };
    struct audio_json_item items[AUDIO_JSON_COUNT(names)];
    unsigned int           i;
    int                    valid = 1;

    for (i = 0; i < AUDIO_JSON_COUNT(names); i++)
    {
        items[i].name  = names[i];
        items[i].type  = AUDIO_JSON_INT;
        items[i].value = values[i];
        items[i].count = i ? _AGC_CR_NUM : _AGC_FREQ_BAND_NUM;
        valid          = valid && values[i];
    }
    return read_items(items, AUDIO_JSON_COUNT(items), valid, buffer, path, size, function, null_error, read_error);
}

ALGO_AGC_RET IaaAgc_SetAgcReadFromJson(int *freqBand, int *compressionRatioArrayLowInput,
                                       int *compressionRatioArrayLowOutput, int *compressionRatioArrayMidInput,
                                       int *compressionRatioArrayMidOutput, int *compressionRatioArrayHighInput,
                                       int *compressionRatioArrayHighOutput, char *jsonBuffer, char *jsonfile,
                                       unsigned int buffSize)
{
    int *const values[] = {freqBand,
                           compressionRatioArrayLowInput,
                           compressionRatioArrayLowOutput,
                           compressionRatioArrayMidInput,
                           compressionRatioArrayMidOutput,
                           compressionRatioArrayHighInput,
                           compressionRatioArrayHighOutput};

    return read_bands(values, jsonBuffer, jsonfile, buffSize, __func__, ALGO_AGC_RET_INVALID_HANDLE,
                      ALGO_AGC_RET_FAILED);
}

ALGO_APC_RET IaaApc_SwitchReadFromJson(AudioApcBufferConfig *apc_switch, char *jsonBuffer, char *jsonfile,
                                       unsigned int buffSize)
{
    const struct audio_json_item items[] = {
        {"apc_switch_anr_enable", AUDIO_JSON_UINT, &apc_switch->anr_enable, 1},
        {"apc_switch_eq_enable", AUDIO_JSON_UINT, &apc_switch->eq_enable, 1},
        {"apc_switch_dr_enable", AUDIO_JSON_UINT, &apc_switch->dr_enable, 1},
        {"apc_switch_vad_enable", AUDIO_JSON_UINT, &apc_switch->vad_enable, 1},
        {"apc_switch_agc_enable", AUDIO_JSON_UINT, &apc_switch->agc_enable, 1},
    };

    return read_items(items, AUDIO_JSON_COUNT(items), apc_switch != NULL, jsonBuffer, jsonfile, buffSize, __func__,
                      ALGO_APC_RET_INVALID_HANDLE, ALGO_APC_RET_FAILED);
}

ALGO_APC_RET IaaApc_InitReadFromJson(AudioProcessInit *audio_process_init, char *jsonBuffer, char *jsonfile,
                                     unsigned int buffSize)
{
    return read_init(&audio_process_init->point_number, &audio_process_init->channel, &audio_process_init->sample_rate,
                     audio_process_init != NULL, jsonBuffer, jsonfile, buffSize, __func__, ALGO_APC_RET_INVALID_HANDLE,
                     ALGO_APC_RET_FAILED);
}

ALGO_APC_RET IaaApc_ConfigReadFromJson(AudioAnrConfig *anr_config, AudioEqConfig *eq_config,
                                       AudioHpfConfig *hpf_config, AudioAgcConfig *agc_config, char *jsonBuffer,
                                       char *jsonfile, unsigned int buffSize)
{
    if (check_json(anr_config && eq_config && hpf_config && agc_config, jsonBuffer, jsonfile, __func__))
        return ALGO_APC_RET_INVALID_HANDLE;
    if (IaaAnr_ConfigReadFromJson(anr_config, jsonBuffer, jsonfile, buffSize)
        || IaaEq_ConfigReadFromJson(eq_config, hpf_config, jsonBuffer, jsonfile, buffSize)
        || IaaAgc_ConfigReadFromJson(agc_config, jsonBuffer, jsonfile, buffSize))
        return ALGO_APC_RET_FAILED;
    return ALGO_APC_RET_SUCCESS;
}

ALGO_APC_RET IaaApc_SetAgcReadFromJson(int *freqBand, int *compressionRatioArrayLowInput,
                                       int *compressionRatioArrayLowOutput, int *compressionRatioArrayMidInput,
                                       int *compressionRatioArrayMidOutput, int *compressionRatioArrayHighInput,
                                       int *compressionRatioArrayHighOutput, char *jsonBuffer, char *jsonfile,
                                       unsigned int buffSize)
{
    int *const values[] = {freqBand,
                           compressionRatioArrayLowInput,
                           compressionRatioArrayLowOutput,
                           compressionRatioArrayMidInput,
                           compressionRatioArrayMidOutput,
                           compressionRatioArrayHighInput,
                           compressionRatioArrayHighOutput};

    return read_bands(values, jsonBuffer, jsonfile, buffSize, __func__, ALGO_APC_RET_INVALID_HANDLE,
                      ALGO_APC_RET_FAILED);
}

ALGO_APC_RET IaaApc_FilterDesignReadFromJson(APC_HANDLE handle, char *jsonBuffer, char *jsonfile,
                                             unsigned int buffSize)
{
    struct apc_object *apc = handle;

    if (check_json(apc != NULL, jsonBuffer, jsonfile, __func__))
        return ALGO_APC_RET_INVALID_HANDLE;
    if (design_filters(apc->eq, apc->init.channel, jsonBuffer, jsonfile, buffSize, __func__))
        return ALGO_APC_RET_FAILED;
    return ALGO_APC_RET_SUCCESS;
}

ALGO_APC_RET IaaApc_EnableAutoSmooth(APC_HANDLE handle, int enable)
{
    struct apc_object *apc = handle;
    unsigned int       channel;

    if (apc_is_null(apc, __func__))
        return ALGO_APC_RET_INVALID_HANDLE;
    if (!apc->anr)
    {
        ALGO_ERR("[_%s]Fail! Need allocate buffer for ANR.", __func__);
        return ALGO_APC_RET_INVALID_HANDLE;
    }
    for (channel = 0; channel < apc->init.channel; channel++)
        apc->anr->nr[channel].auto_smooth = enable;
    ALGO_MSG("[APC] AutoSmooth enable.");
    return ALGO_APC_RET_SUCCESS;
}
