#include <string.h>

#include "apc_internal.h"

#define APC_OPTIONS (sizeof(((AudioApcOption *)0)->digital_gain) / sizeof(int))

unsigned int IaaApc_GetJsonFileSize(char *jsonfile)
{
    return audio_json_check_size("_IaaApc_GetJsonFileSize", jsonfile);
}

static ALGO_APC_RET check_json(int valid, const char *buffer, const char *path, const char *function)
{
    if (valid && buffer && path)
        return ALGO_APC_RET_SUCCESS;
    ALGO_ERR("[_%s]Fail! The structure, the json buffer or the path of json file is NULL.", function);
    return ALGO_APC_RET_INVALID_HANDLE;
}

ALGO_APC_RET IaaApc_NrReadJson(APC_HANDLE handle, char *jsonBuffer, char *jsonfile, unsigned int buffSize)
{
    struct apc_object *apc = handle;
    ALGO_APC_RET       ret = check_json(apc && apc->magic == APC_MAGIC, jsonBuffer, jsonfile, __func__);
    unsigned int       channel;

    if (ret)
        return ret;
    if (!apc->anr)
    {
        ALGO_ERR("[_%s]Fail! Read json file without allocating ANR buffer.", __func__);
        return ALGO_APC_RET_FAILED;
    }
    for (channel = 0; channel < apc->init.channel; channel++)
        if (nr_read_json(&apc->anr->nr[channel], jsonBuffer, jsonfile, buffSize))
        {
            ALGO_ERR("[_%s]Fail! Channel %d read json file error.", __func__, channel + 1);
            return ALGO_APC_RET_FAILED;
        }
    return ALGO_APC_RET_SUCCESS;
}

ALGO_APC_RET IaaApc_ReadJson(APC_HANDLE handle, char *jsonBuffer, char *jsonfile, unsigned int buffSize)
{
    static const char *const names[APC_DUMP_COUNT][2] = {
        {"AUDIO_APC_DUMP", "AUDIO_APC_BYPASS_ENABLE"},
        {"AUDIO_ANR_DUMP", "AUDIO_APC_BYPASS_ANR_ENABLE"},
        {"AUDIO_EQ_DUMP", "AUDIO_APC_BYPASS_EQ_ENABLE"},
        {"AUDIO_AGC_DUMP", "AUDIO_APC_BYPASS_AGC_ENABLE"},
    };
    struct apc_object *          apc     = handle;
    const struct audio_json_item gains[] = {
        {"PRE_APC_GAIN", AUDIO_JSON_FLOAT, &apc->pre_gain_db, 1},
        {"POST_APC_GAIN", AUDIO_JSON_FLOAT, &apc->post_gain_db, 1},
    };
    ALGO_APC_RET ret = check_json(apc && apc->magic == APC_MAGIC, jsonBuffer, jsonfile, __func__);
    cJSON *      json;
    int          i;

    if (ret)
        return ret;
    json = audio_json_open("APC_ReadJson", jsonBuffer, jsonfile, buffSize);
    if (!json)
        return ALGO_APC_RET_FAILED;
    for (i = 0; i < APC_DUMP_COUNT; i++)
        audio_debug_get(&apc->debug[i], json, names[i][0], names[i][1]);
    audio_json_get(json, &gains[0]);
    audio_json_get(json, &gains[1]);
    cJSON_Delete(json);
    ALGO_MSG("[APC_ReadJson] Read and Load json file %s successfully.", jsonfile);
    return ALGO_APC_RET_SUCCESS;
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
    ALGO_APC_RET ret = check_json(apc_switch != NULL, jsonBuffer, jsonfile, __func__);

    if (ret)
        return ret;
    if (audio_json_read(__func__, jsonBuffer, jsonfile, buffSize, items, AUDIO_JSON_COUNT(items)))
        return ALGO_APC_RET_FAILED;
    return ALGO_APC_RET_SUCCESS;
}

ALGO_APC_RET IaaApc_InitReadFromJson(AudioProcessInit *audio_process_init, char *jsonBuffer, char *jsonfile,
                                     unsigned int buffSize)
{
    ALGO_APC_RET ret = check_json(audio_process_init != NULL, jsonBuffer, jsonfile, __func__);

    if (ret)
        return ret;
    if (IaaAnr_InitReadFromJson(audio_process_init, jsonBuffer, jsonfile, buffSize))
        return ALGO_APC_RET_FAILED;
    return ALGO_APC_RET_SUCCESS;
}

ALGO_APC_RET IaaApc_ConfigReadFromJson(AudioAnrConfig *anr_config, AudioEqConfig *eq_config,
                                       AudioHpfConfig *hpf_config, AudioAgcConfig *agc_config, char *jsonBuffer,
                                       char *jsonfile, unsigned int buffSize)
{
    ALGO_APC_RET ret = check_json(anr_config && eq_config && hpf_config && agc_config, jsonBuffer, jsonfile, __func__);

    if (ret)
        return ret;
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
    ALGO_AGC_RET ret =
        IaaAgc_SetAgcReadFromJson(freqBand, compressionRatioArrayLowInput, compressionRatioArrayLowOutput,
                                  compressionRatioArrayMidInput, compressionRatioArrayMidOutput,
                                  compressionRatioArrayHighInput, compressionRatioArrayHighOutput, jsonBuffer,
                                  jsonfile, buffSize);

    if (ret == ALGO_AGC_RET_INVALID_HANDLE)
        return ALGO_APC_RET_INVALID_HANDLE;
    return ret ? ALGO_APC_RET_FAILED : ALGO_APC_RET_SUCCESS;
}

ALGO_APC_RET IaaApc_FilterDesignReadFromJson(APC_HANDLE handle, char *jsonBuffer, char *jsonfile,
                                             unsigned int buffSize)
{
    struct apc_object *apc = handle;
    struct eq_design   designs[EQ_FILTERS];
    ALGO_APC_RET       ret = check_json(apc && apc->magic == APC_MAGIC, jsonBuffer, jsonfile, __func__);
    int                number;
    int                i;

    if (ret)
        return ret;
    if (eq_read_designs(designs, &number, jsonBuffer, jsonfile, buffSize) || number < 0)
    {
        ALGO_ERR("[_%s]Fail! The number of AudioFilterDesign is invalid.", __func__);
        return ALGO_APC_RET_FAILED;
    }
    if (number == 0)
    {
        ALGO_WRN("[_%s]Warning! There is no AudioFilterDesign.", __func__);
        return ALGO_APC_RET_SUCCESS;
    }
    if (!apc->eq)
    {
        ALGO_ERR("[_%s]Fail! Need allocate buffer for EQ.", __func__);
        return ALGO_APC_RET_FAILED;
    }
    for (i = 0; i < EQ_FILTERS; i++)
    {
        apc->eq[0].filter[i].enable = 0;
        apc->eq[1].filter[i].enable = 0;
    }
    for (i = 1; i <= number; i++)
        if (i > EQ_FILTERS || designs[i - 1].id != i || IaaApc_FilterDesign(handle, i, &designs[i - 1].config))
        {
            ALGO_ERR("[_%s]Fail! The parameter of [_filter_design_id:%d] in json file is invalid or not in "
                     "ascending order.",
                     __func__, i);
            return ALGO_APC_RET_FAILED;
        }
    return ALGO_APC_RET_SUCCESS;
}

static int read_gains(AudioApcOption *option, const cJSON *json)
{
    unsigned int                 number = 0;
    int                          id     = 0;
    const struct audio_json_item count  = {"apc_option_digital_gain_number", AUDIO_JSON_INT, &number, 1};
    const struct audio_json_item index  = {"apc_option_digital_gain_id", AUDIO_JSON_INT, &id, 1};
    const cJSON *                found;
    unsigned int                 i;

    audio_json_get(json, &count);
    if (number == 0)
    {
        ALGO_WRN("[Apc_ReadOptionStrDigitalGainParam]Warning! There is no apc_option_digital_gain need to be set.");
        return 0;
    }
    if (number > APC_OPTIONS)
    {
        ALGO_ERR("[Apc_ReadOptionStrDigitalGainParam]Fail! The apc_option_digital_gain_number is invalid.");
        return -1;
    }
    found = cJSON_GetObjectItem(json, "apc_option_digital_gain_design");
    if (!cJSON_IsArray(found))
        return 0;
    if (cJSON_GetArraySize(found) != (int)number)
        ALGO_WRN("[_OptionReadFromJson]Warning! _gain_number and number of apc_option_digital_gain_number is "
                 "inconsistent.");
    for (i = 0, found = found->child; found && i < APC_OPTIONS; i++, found = found->next)
    {
        const struct audio_json_item value = {"apc_option_digital_gain_value", AUDIO_JSON_INT,
                                              &option->digital_gain[i], 1};

        audio_json_get(found, &index);
        if (id != (int)i + 1)
        {
            ALGO_ERR("[Apc_ReadOptionStrDigitalGainParam]Fail! The parameter of [_digital_gain_id:%d] in json file "
                     "needs to be arranged in ascending power.",
                     i);
            return -1;
        }
        audio_json_get(found, &value);
    }
    return 0;
}

ALGO_APC_RET IaaApc_OptionReadFromJson(AudioApcOption *apc_option, char *jsonBuffer, char *jsonfile,
                                       unsigned int buffSize)
{
    ALGO_APC_RET ret = check_json(apc_option != NULL, jsonBuffer, jsonfile, __func__);
    cJSON *      json;
    int          error;

    if (ret)
        return ret;
    json = audio_json_open("_OptionReadFromJson", jsonBuffer, jsonfile, buffSize);
    if (!json)
        return ALGO_APC_RET_FAILED;
    error = read_gains(apc_option, json);
    cJSON_Delete(json);
    return error ? ALGO_APC_RET_FAILED : ALGO_APC_RET_SUCCESS;
}
