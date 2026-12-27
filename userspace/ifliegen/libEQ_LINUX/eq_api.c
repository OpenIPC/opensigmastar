#include <string.h>

#include "eq_internal.h"

#define EQ_MAGIC       0x30513057
#define EQ_BUFFER_SIZE 15396
#define HANDLE_MAX     100

_Static_assert(sizeof(struct eq_object) <= EQ_BUFFER_SIZE, "size of the EQ object");

static int check_init(const AudioEqInit *init)
{
    if (init->point_number != EQ_POINTS)
    {
        ALGO_ERR("[EQ]Fail! This EQ Lib only support point_number = %d.", EQ_POINTS);
        return -1;
    }
    if (init->channel < 1 || init->channel > EQ_CHANNELS)
    {
        ALGO_ERR("[EQ]Fail! This EQ Lib only support mono or stereo.");
        return -1;
    }
    switch ((unsigned int)init->sample_rate)
    {
        case IAA_EQ_SAMPLE_RATE_8000:
        case IAA_EQ_SAMPLE_RATE_16000:
        case IAA_EQ_SAMPLE_RATE_32000:
        case IAA_EQ_SAMPLE_RATE_48000:
            return 0;
        default:
            ALGO_ERR("[EQ]Fail! This EQ Lib only support sample rate 8K 16K 48K.");
            return -1;
    }
}

static int is_null(const struct eq_object *object, const char *function)
{
    if (!object)
        ALGO_ERR("[_%s]Fail! The eq handle is NULL.", function);
    return !object;
}

static ALGO_EQ_RET check_pointers(const void *object, const void *parameter, const char *function)
{
    if (is_null(object, function))
        return ALGO_EQ_RET_INVALID_HANDLE;
    if (parameter)
        return ALGO_EQ_RET_SUCCESS;
    ALGO_ERR("[_%s]Fail! The parameter is NULL.", function);
    return ALGO_EQ_RET_INVALID_HANDLE;
}

static ALGO_EQ_RET check_ready(const struct eq_object *object, int ready, const char *state, const char *function)
{
    if (object->magic == EQ_MAGIC && ready)
        return ALGO_EQ_RET_SUCCESS;
    ALGO_ERR("[_%s]Fail! Need %s before %s.", function, state, function);
    return ALGO_EQ_RET_INVALID_CALLING;
}

static void close_dump(struct eq_object *object)
{
    audio_dump_close(&object->dump_in);
    audio_dump_close(&object->dump_out);
    audio_dump_close(&object->filter_in);
    audio_dump_close(&object->filter_out);
}

static int switch_dump(struct eq_object *object, int level, FILE **in, FILE **out, const char *name)
{
    char directory[AUDIO_DEBUG_PATH + 1];
    char signal[16];

    audio_dump_close(in);
    audio_dump_close(out);
    if (level == 0)
        return 0;
    if (level != 1)
    {
        ALGO_ERR("[EQ_DebugDumpDataInit]Fail! Dump %s export error.", name);
        return -1;
    }
    if (audio_debug_directory(&object->debug, directory))
        return -1;
    snprintf(signal, sizeof(signal), "%s_input", name);
    *in = audio_debug_open(directory, signal, object->handle_id);
    snprintf(signal, sizeof(signal), "%s_output", name);
    *out = audio_debug_open(directory, signal, object->handle_id);
    return *in && *out ? 0 : -1;
}

static int update_dump(struct eq_object *object)
{
    int level = audio_debug_dump(&object->debug, "AUDIO_EQ_DUMP");
    int ret   = 0;

    if (level != object->dump)
    {
        object->dump = level;
        ret          = switch_dump(object, level, &object->dump_in, &object->dump_out, "EQ");
    }
    if (!ret && object->designed && level != object->filter_dump)
    {
        object->filter_dump = level;
        ret                 = switch_dump(object, level, &object->filter_in, &object->filter_out, "IIR");
    }
    return ret;
}

static void write_dump(const struct eq_object *object, FILE *file, const short *audio)
{
    if (file)
        fwrite(audio, sizeof(*audio), EQ_POINTS * object->init.channel, file);
}

unsigned int IaaEq_GetBufferSize(void)
{
    return EQ_BUFFER_SIZE + audio_fft_work_size(2 * EQ_POINTS);
}

static struct eq_object *init_object(char *working_buffer_address, const AudioEqInit *eq_init_config)
{
    struct eq_object *object = (struct eq_object *)working_buffer_address;
    unsigned int      channel;

    if (!object || !eq_init_config)
    {
        ALGO_ERR("[EQ]Fail! The workingBufferAddress or eq_init is NULL.");
        return NULL;
    }
    ALGO_MSG("Checking IC....");
    if (!audio_check_ic())
    {
        ALGO_ERR("[EQ]****************** Fail! IC version check wrong, disable EQ Lib **********************");
        return NULL;
    }
    ALGO_MSG("[EQ]EQ IC check pass. ver.2025.0709.0000");
    ALGO_MSG("[EQ]FFT mode: floating point mode.");
    memset(object, 0, IaaEq_GetBufferSize());
    object->magic = EQ_MAGIC;
    if (check_init(eq_init_config))
    {
        ALGO_ERR("[EQ]Fail! The eq_init parameter error.");
        return NULL;
    }
    object->init = *eq_init_config;
    ALGO_MSG("[EQ]Point Number: %d", object->init.point_number);
    ALGO_MSG("[EQ]Channel: %d", object->init.channel);
    ALGO_MSG("[EQ]Sample rate: %d", object->init.sample_rate);
    object->fft.tables = (ne10_fft_r2c_cfg_float32_t)(working_buffer_address + EQ_BUFFER_SIZE);
    object->fft.points = 2 * EQ_POINTS;
    audio_fft_init(&object->fft);
    ALGO_MSG("|--------------------------------------------------------------------------------|");
    ALGO_MSG("|                                                                                |");
    ALGO_MSG("|                                   NEON ENABLE                                  |");
    ALGO_MSG("|                                                                                |");
    ALGO_MSG("|--------------------------------------------------------------------------------|");
    for (channel = 0; channel < object->init.channel; channel++)
        eq_init(&object->eq[channel], object->init.sample_rate);
    eq_noise_init(&object->noise);
    audio_debug_init(&object->debug);
    ALGO_MSG("[EQ]EQ internal initialize succeed.");
    object->initialized = 1;
    return object;
}

EQ_HANDLE IaaEq_Init(char *working_buffer_address, AudioEqInit *eq_init_config)
{
    return init_object(working_buffer_address, eq_init_config);
}

EQ_HANDLE IaaEq_Reset(char *working_buffer_address, AudioEqInit *eq_init_config)
{
    struct eq_object *object = (struct eq_object *)working_buffer_address;

    if (object && eq_init_config && object->magic == EQ_MAGIC && object->initialized)
        close_dump(object);
    return init_object(working_buffer_address, eq_init_config);
}

ALGO_EQ_RET IaaEq_Config(EQ_HANDLE handle, AudioHpfConfig *hpf_config, AudioEqConfig *eq_config)
{
    struct eq_object *object = handle;
    ALGO_EQ_RET       ret    = check_pointers(object, hpf_config && eq_config ? hpf_config : NULL, __func__);
    unsigned int      channel;

    if (ret)
        return ret;
    ret = check_ready(object, object->initialized, "init", __func__);
    if (ret)
        return ret;
    object->config           = *eq_config;
    object->high_pass_config = *hpf_config;
    for (channel = 0; channel < object->init.channel && eq_config->eq_enable && eq_config->user_mode; channel++)
    {
        ret = eq_configure(&object->eq[channel], eq_config);
        if (ret)
        {
            ALGO_ERR("[EQ]Fail! Config fail.");
            return ret;
        }
    }
    for (channel = 0; channel < object->init.channel && hpf_config->hpf_enable && hpf_config->user_mode; channel++)
    {
        ret = eq_configure_high_pass(&object->eq[channel], hpf_config->cutoff_frequency);
        if (ret)
        {
            ALGO_ERR("[HPF]Fail! Config fail.");
            return ret;
        }
    }
    object->configured = 1;
    return ALGO_EQ_RET_SUCCESS;
}

ALGO_EQ_RET IaaEq_GetConfig(EQ_HANDLE handle, AudioEqInit *eq_init_config, AudioHpfConfig *hpf_config,
                            AudioEqConfig *eq_config)
{
    const struct eq_object *object = handle;
    ALGO_EQ_RET ret = check_pointers(object, eq_init_config && hpf_config && eq_config ? eq_config : NULL, __func__);

    if (ret)
        return ret;
    ret = check_ready(object, object->configured, "config", __func__);
    if (ret)
        return ret;
    *eq_init_config = object->init;
    *hpf_config     = object->high_pass_config;
    *eq_config      = object->config;
    return ALGO_EQ_RET_SUCCESS;
}

static ALGO_EQ_RET process_channel(struct eq_object *object, unsigned int channel, short *audio)
{
    const AudioHpfConfig *high_pass = &object->high_pass_config;
    const struct eq_state *eq       = &object->eq[channel];
    short *                frame    = object->frame[channel];
    unsigned int           channels = object->init.channel;
    float *                work     = object->work;
    int                    bypass   = object->debug.bypass;

    eq_load_frame(frame, audio, channel, channels);
    if (!bypass && high_pass->hpf_enable && high_pass->user_mode == EQ_HIGH_PASS_FIR
        && eq_run_high_pass(&object->line[channel], high_pass->cutoff_frequency, frame + EQ_POINTS))
        return ALGO_HPF_RET_INVALID_TABLE;
    eq_analyse(&object->fft, frame, work);
    if (!bypass && object->config.eq_enable)
        eq_apply_gain(eq, work);
    if (!bypass && high_pass->hpf_enable && high_pass->user_mode == EQ_HIGH_PASS_SPECTRUM)
        eq_apply_high_pass(eq, high_pass->cutoff_frequency, work);
    eq_synthesize(&object->fft, work, object->overlap[channel], audio + channel, channels);
    return ALGO_EQ_RET_SUCCESS;
}

ALGO_EQ_RET IaaEq_Run(EQ_HANDLE handle, short *pss_audio_in)
{
    struct eq_object *object = handle;
    ALGO_EQ_RET       ret    = check_pointers(object, pss_audio_in, __func__);
    unsigned int      channel;

    if (ret)
        return ret;
    if (object->magic != EQ_MAGIC)
    {
        ALGO_ERR("[_%s]Fail! The eq handle is dirty in IaaEq_Run.", __func__);
        return ALGO_EQ_RET_INVALID_HANDLE;
    }
    ret = check_ready(object, object->configured, "config", __func__);
    if (ret)
        return ret;
    if (object->running)
        return ALGO_EQ_RET_API_CONFLICT;
    if (update_dump(object))
    {
        ALGO_ERR("[_%s]Fail! Debug dump init in IaaEq_Run error.", __func__);
        return ALGO_EQ_RET_FAILED;
    }
    object->running = 1;
    write_dump(object, object->dump_in, pss_audio_in);
    for (channel = 0; channel < object->init.channel && !ret; channel++)
        ret = process_channel(object, channel, pss_audio_in);
    if (!ret)
    {
        if (object->noise.enable && !object->debug.bypass)
            eq_noise_run(&object->noise, &object->fft, object->work, pss_audio_in, object->init.channel);
        write_dump(object, object->dump_out, pss_audio_in);
    }
    object->running = 0;
    return ret;
}

ALGO_EQ_RET IaaEq_Free(EQ_HANDLE handle)
{
    struct eq_object *object = handle;
    ALGO_EQ_RET       ret;

    if (is_null(object, __func__))
        return ALGO_EQ_RET_INVALID_HANDLE;
    ret = check_ready(object, object->initialized, "init", __func__);
    if (ret)
        return ret;
    if (object->running)
        return ALGO_EQ_RET_API_CONFLICT;
    audio_fft_free(&object->fft);
    close_dump(object);
    object->initialized = 0;
    return ALGO_EQ_RET_SUCCESS;
}

ALGO_EQ_RET IaaEq_FilterDesign(EQ_HANDLE handle, int filter_cnt, AudioFilterConfig *filter_config)
{
    struct eq_object *object = handle;
    ALGO_EQ_RET       ret    = check_pointers(object, filter_config, __func__);

    if (ret)
        return ret;
    ret = check_ready(object, object->initialized, "init", __func__);
    if (ret)
        return ret;
    if (filter_cnt < 1)
    {
        ALGO_ERR("[_%s]Fail! Index of filter must larger than 0.", __func__);
        return ALGO_EQ_RET_INVALID_CALLING;
    }
    if (filter_cnt > EQ_FILTERS)
    {
        ALGO_ERR("[_%s]Fail! Filter number %d exceed %d.", __func__, filter_cnt, EQ_FILTERS);
        return ALGO_EQ_RET_FAILED;
    }
    if (eq_check_filter(&object->eq[0], filter_config))
        return ALGO_EQ_RET_FAILED;
    eq_design(&object->eq[0], filter_cnt, filter_config);
    if (object->init.channel == EQ_CHANNELS)
        object->eq[1] = object->eq[0];
    object->designed = 1;
    return ALGO_EQ_RET_SUCCESS;
}

ALGO_EQ_RET IaaEq_FilterApply(EQ_HANDLE handle, short *pss_audio_in)
{
    struct eq_object *object = handle;
    ALGO_EQ_RET       ret    = check_pointers(object, pss_audio_in, __func__);
    unsigned int      channel;

    if (ret)
        return ret;
    ret = check_ready(object, object->initialized, "init", __func__);
    if (ret)
        return ret;
    if (update_dump(object))
    {
        ALGO_ERR("[_%s]Fail! Debug dump init error.", __func__);
        return ALGO_EQ_RET_FAILED;
    }
    write_dump(object, object->filter_in, pss_audio_in);
    if (object->config.eq_enable && !object->debug.bypass)
        for (channel = 0; channel < object->init.channel; channel++)
            eq_apply_filters(&object->eq[channel], object->init.channel, pss_audio_in + channel);
    write_dump(object, object->filter_out, pss_audio_in);
    return ALGO_EQ_RET_SUCCESS;
}

ALGO_EQ_RET IaaEq_FilterFreqz(EQ_HANDLE handle, float *frequency_response)
{
    struct eq_object *object = handle;
    ALGO_EQ_RET       ret    = check_pointers(object, frequency_response, __func__);

    if (ret)
        return ret;
    ret = check_ready(object, 1, "init", __func__);
    if (ret)
        return ret;
    eq_response(&object->eq[0], frequency_response);
    return ALGO_EQ_RET_SUCCESS;
}

ALGO_EQ_RET IaaEq_SetHandleId(EQ_HANDLE handle, int id)
{
    struct eq_object *object = handle;

    if (is_null(object, __func__))
        return ALGO_EQ_RET_INVALID_HANDLE;
    if (id > HANDLE_MAX)
    {
        ALGO_WRN("[_%s]Warning! The eq handle id exceed 100.", __func__);
        id = HANDLE_MAX;
    }
    if (id < 0)
    {
        ALGO_WRN("[_%s]Warning! The eq handle id is negative number.", __func__);
        id = 0;
    }
    object->handle_id = id;
    ALGO_MSG("[_%s]Set the eq handle id as %d.", __func__, id);
    return ALGO_EQ_RET_SUCCESS;
}

ALGO_EQ_RET IaaEq_EnableComfortNoise(EQ_HANDLE handle, int enable, int dB)
{
    struct eq_object *object = handle;

    if (is_null(object, __func__))
        return ALGO_EQ_RET_INVALID_HANDLE;
    eq_noise_enable(&object->noise, enable, dB);
    ALGO_MSG("[EQ] Comfort noise enable.");
    return ALGO_EQ_RET_SUCCESS;
}

unsigned int IaaEq_GetJsonFileSize(char *jsonfile)
{
    return audio_json_check_size("_IaaEq_GetJsonFileSize", jsonfile);
}

static ALGO_EQ_RET check_json(int valid, const char *buffer, const char *path, const char *function)
{
    if (valid && buffer && path)
        return ALGO_EQ_RET_SUCCESS;
    ALGO_ERR("[%s]Fail! The structure, the json buffer or the path of json file is NULL.", function);
    return ALGO_EQ_RET_INVALID_HANDLE;
}

ALGO_EQ_RET IaaEq_ReadJson(EQ_HANDLE handle, char *jsonBuffer, char *jsonfile, unsigned int buffSize)
{
    struct eq_object *object = handle;
    ALGO_EQ_RET       ret = check_json(object && object->magic == EQ_MAGIC, jsonBuffer, jsonfile, __func__);

    if (ret)
        return ret;
    if (audio_debug_read(&object->debug, "EQ", jsonBuffer, jsonfile, buffSize, "AUDIO_EQ_DUMP",
                         "AUDIO_EQ_BYPASS_ENABLE"))
        return ALGO_EQ_RET_FAILED;
    return ALGO_EQ_RET_SUCCESS;
}

ALGO_EQ_RET IaaEq_InitReadFromJson(AudioEqInit *eq_init_config, char *jsonBuffer, char *jsonfile,
                                   unsigned int buffSize)
{
    const struct audio_json_item items[] = {
        {"point_number", AUDIO_JSON_UINT, &eq_init_config->point_number, 1},
        {"channel", AUDIO_JSON_UINT, &eq_init_config->channel, 1},
        {"sample_rate", AUDIO_JSON_INT, &eq_init_config->sample_rate, 1},
    };
    ALGO_EQ_RET ret = check_json(eq_init_config != NULL, jsonBuffer, jsonfile, __func__);

    if (ret)
        return ret;
    if (audio_json_read(__func__, jsonBuffer, jsonfile, buffSize, items, AUDIO_JSON_COUNT(items)))
        return ALGO_EQ_RET_FAILED;
    return ALGO_EQ_RET_SUCCESS;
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
    ALGO_EQ_RET ret = check_json(eq_config && hpf_config, jsonBuffer, jsonfile, __func__);

    if (ret)
        return ret;
    if (audio_json_read(__func__, jsonBuffer, jsonfile, buffSize, items, AUDIO_JSON_COUNT(items)))
        return ALGO_EQ_RET_FAILED;
    return ALGO_EQ_RET_SUCCESS;
}

ALGO_EQ_RET IaaEq_FilterDesignReadFromJson(EQ_HANDLE handle, char *jsonBuffer, char *jsonfile, unsigned int buffSize)
{
    struct eq_object *object = handle;
    struct eq_design  designs[EQ_FILTERS];
    ALGO_EQ_RET       ret = check_json(object && object->magic == EQ_MAGIC, jsonBuffer, jsonfile, __func__);
    int               number;
    int               i;

    if (ret)
        return ret;
    if (eq_read_designs(designs, &number, jsonBuffer, jsonfile, buffSize) || number < 0)
    {
        ALGO_ERR("[_%s]Fail! The number of AudioFilterDesign is invalid.", __func__);
        return ALGO_EQ_RET_FAILED;
    }
    if (number == 0)
    {
        ALGO_WRN("[_%s]Warning! There is no AudioFilterDesign.", __func__);
        return ALGO_EQ_RET_SUCCESS;
    }
    if (object->config.eq_enable != 1)
    {
        ALGO_ERR("[_%s]Fail! Need allocate buffer for EQ.", __func__);
        return ALGO_EQ_RET_FAILED;
    }
    for (i = 0; i < EQ_FILTERS; i++)
        object->eq[0].filter[i].enable = 0;
    for (i = 1; i <= number; i++)
    {
        if (i > EQ_FILTERS || designs[i - 1].id != i)
        {
            ALGO_ERR("[_%s]Fail! The parameter of [_filter_design_id:%d] in json file needs to be arranged in "
                     "ascending power.",
                     __func__, i);
            return ALGO_EQ_RET_FAILED;
        }
        if (IaaEq_FilterDesign(handle, i, &designs[i - 1].config))
        {
            ALGO_ERR("[_%s]Fail! The parameter of [_filter_design_id:%d] in json file is invalid.", __func__, i);
            return ALGO_EQ_RET_FAILED;
        }
    }
    return ALGO_EQ_RET_SUCCESS;
}
