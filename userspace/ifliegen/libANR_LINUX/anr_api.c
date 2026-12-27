#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "anr_internal.h"

#define ANR_MAGIC       0x30513057
#define ANR_BUFFER_SIZE 0x5b4e4
#define NOISE_POWER     2.5e-06f
#define NOISE_FLOOR     5e-06f
#define HANDLE_MAX      100

_Static_assert(sizeof(struct anr_object) <= ANR_BUFFER_SIZE, "size of the ANR object");

static ALGO_ANR_RET check_init(const AudioAnrInit *init)
{
    if (init->point_number != ANR_POINTS)
    {
        ALGO_ERR("[ANR]Fail! Unsupported point_number %d. This ANR Lib only support point_number = %d.",
                 init->point_number, ANR_POINTS);
        return ALGO_ANR_RET_INVALID_POINT_NUMBER;
    }
    if (init->channel < 1 || init->channel > ANR_CHANNEL_MAX)
    {
        ALGO_ERR("[ANR]Fail! Unsupported channel %d. This ANR Lib only support mono or stereo.", init->channel);
        return ALGO_ANR_RET_INVALID_CHANNEL;
    }
    switch ((unsigned int)init->sample_rate)
    {
        case IAA_ANR_SAMPLE_RATE_8000:
        case IAA_ANR_SAMPLE_RATE_16000:
        case IAA_ANR_SAMPLE_RATE_32000:
        case IAA_ANR_SAMPLE_RATE_48000:
            return ALGO_ANR_RET_SUCCESS;
        default:
            ALGO_ERR("[ANR]Fail! Unsupported sample_rate %d. "
                     "This ANR Lib only support sample rate 8K 16K 32K 48K.",
                     init->sample_rate);
            return ALGO_ANR_RET_INVALID_SAMPLE_RATE;
    }
}

static ALGO_ANR_RET check_pointers(const void *anr, const void *parameter, const char *function)
{
    if (anr && parameter)
        return ALGO_ANR_RET_SUCCESS;
    ALGO_ERR("[_%s]Fail! The %s is NULL.", function, anr ? "parameter" : "anr handle");
    return ALGO_ANR_RET_INVALID_HANDLE;
}

static ALGO_ANR_RET check_handle(const struct anr_object *anr, const void *parameter, const char *function)
{
    ALGO_ANR_RET ret = check_pointers(anr, parameter, function);

    if (ret)
        return ret;
    if (anr->magic != ANR_MAGIC || !anr->initialized)
    {
        ALGO_ERR("[_%s]Fail! Need init before %s.", function, function);
        return ALGO_ANR_RET_INVALID_CALLING;
    }
    return ALGO_ANR_RET_SUCCESS;
}

static void close_dump(struct anr_object *anr)
{
    audio_dump_close(&anr->dump_in);
    audio_dump_close(&anr->dump_out);
}

static int update_dump(struct anr_object *anr)
{
    const struct audio_debug *debug = &anr->nr[0].debug;
    int                       level = audio_debug_dump(debug, "AUDIO_ANR_DUMP");
    char                      directory[AUDIO_DEBUG_PATH + 1];

    if (level == anr->dump)
        return 0;
    anr->dump = level;
    close_dump(anr);
    if (level == 0)
        return 0;
    if (level != 1)
    {
        ALGO_ERR("[DebugDumpDataInit]Fail! Dump ANR export error.");
        return -1;
    }
    if (audio_debug_directory(debug, directory))
        return -1;
    anr->dump_in  = audio_debug_open(directory, "ANR_input", anr->handle_id);
    anr->dump_out = audio_debug_open(directory, "ANR_output", anr->handle_id);
    return anr->dump_in && anr->dump_out ? 0 : -1;
}

static void write_dump(const struct anr_object *anr, FILE *file, const short *audio)
{
    if (file)
        fwrite(audio, sizeof(*audio), anr->init.point_number * anr->init.channel, file);
}

unsigned int IaaAnr_GetBufferSize(void)
{
    return ANR_BUFFER_SIZE + audio_fft_work_size(2 * ANR_POINTS);
}

static struct anr_object *init_object(char *buffer, const AudioAnrInit *init)
{
    struct anr_object *anr = (struct anr_object *)buffer;
    unsigned int       channel;

    if (!anr || !init)
    {
        ALGO_ERR("[ANR]Fail! The working_buffer_address or AudioAnrInit structure is NULL.");
        return NULL;
    }
    ALGO_MSG("Checking IC....");
    if (!audio_check_ic())
    {
        ALGO_ERR("[ANR]****************** Fail! IC version check wrong, disable ANR Lib **********************");
        return NULL;
    }
    ALGO_MSG("[ANR]ANR IC check pass. ver.2025.0709.0000");
    ALGO_MSG("[ANR]FFT mode: floating point mode.");
    memset(anr, 0, sizeof(*anr));
    anr->magic = ANR_MAGIC;
    if (check_init(init))
    {
        ALGO_ERR("[ANR]Fail! AudioAnrInit parameter error.");
        return NULL;
    }
    anr->init = *init;
    ALGO_MSG("[ANR]Point Number: %d", anr->init.point_number);
    ALGO_MSG("[ANR]Channel: %d", anr->init.channel);
    ALGO_MSG("[ANR]Sample rate: %d", anr->init.sample_rate);
    anr->fft.tables = (ne10_fft_r2c_cfg_float32_t)(anr + 1);
    anr->fft.points = 2 * ANR_POINTS;
    audio_fft_init(&anr->fft);
    ALGO_MSG("|--------------------------------------------------------------------------------|");
    ALGO_MSG("|                                                                                |");
    ALGO_MSG("|                                   NEON ENABLE                                  |");
    ALGO_MSG("|                                                                                |");
    ALGO_MSG("|--------------------------------------------------------------------------------|");
    for (channel = 0; channel < anr->init.channel; channel++)
    {
        ALGO_MSG("[ANR] Converge mode: Normal.");
        nr_init(&anr->nr[channel], init);
    }
    anr_gains_init(&anr->filter, anr->init.sample_rate);
    ALGO_MSG("[ANR]ANR internal initialize succeed.");
    anr->initialized = 1;
    return anr;
}

ANR_HANDLE IaaAnr_Init(char *working_buffer_address, AudioAnrInit *anr_init)
{
    struct anr_object *anr = init_object(working_buffer_address, anr_init);
    int                i;

    if (!anr)
        return NULL;
    for (i = 0; i < ANR_CHANNEL_MAX; i++)
        audio_fill(anr->noise_power[i], NR_BINS, NOISE_POWER);
    anr->noise_floor = NOISE_FLOOR;
    return anr;
}

ANR_HANDLE IaaAnr_Reset(char *working_buffer_address, AudioAnrInit *anr_init)
{
    struct anr_object *anr = (struct anr_object *)working_buffer_address;

    if (anr && anr_init && anr->magic == ANR_MAGIC && anr->initialized)
        close_dump(anr);
    return init_object(working_buffer_address, anr_init);
}

ALGO_ANR_RET IaaAnr_Config(ANR_HANDLE handle, AudioAnrConfig *anr_config)
{
    struct anr_object *anr = handle;
    ALGO_ANR_RET       ret = check_handle(anr, anr_config, __func__);

    if (ret)
        return ret;
    anr->config = *anr_config;
    ret         = nr_configure(&anr->nr[0], anr_config);
    if (ret)
    {
        ALGO_ERR("[ANR]Fail! Config Fail.");
        return ret;
    }
    if (anr->init.channel == ANR_CHANNEL_MAX)
        nr_configure(&anr->nr[1], anr_config);
    if (anr_config->anr_enable)
        anr_gains_start(&anr->filter, anr->init.sample_rate, anr_config->anr_filter_mode);
    anr->configured = 1;
    return ALGO_ANR_RET_SUCCESS;
}

ALGO_ANR_RET IaaAnr_GetConfig(ANR_HANDLE handle, AudioAnrInit *anr_init, AudioAnrConfig *anr_config)
{
    struct anr_object *anr = handle;
    ALGO_ANR_RET       ret = check_pointers(anr, anr_init && anr_config ? anr_init : NULL, __func__);

    if (ret)
        return ret;
    if (anr->magic != ANR_MAGIC || !anr->configured)
    {
        ALGO_ERR("[_%s]Fail! Need config before IaaAnr_GetConfig.", __func__);
        return ALGO_ANR_RET_INVALID_CALLING;
    }
    *anr_init   = anr->init;
    *anr_config = anr->config;
    return ALGO_ANR_RET_SUCCESS;
}

ALGO_ANR_RET IaaAnr_SetHandleId(ANR_HANDLE handle, int id)
{
    struct anr_object *anr = handle;

    if (check_pointers(anr, anr, __func__))
        return ALGO_ANR_RET_INVALID_HANDLE;
    if (id > HANDLE_MAX)
    {
        ALGO_WRN("[_%s]Warning! The anr handle id exceed 100.", __func__);
        id = HANDLE_MAX;
    }
    if (id < 0)
    {
        ALGO_WRN("[_%s]Warning! The anr handle id is negative number.", __func__);
        id = 0;
    }
    anr->handle_id = id;
    ALGO_MSG("[_%s]Set the anr handle id as %d.", __func__, id);
    return ALGO_ANR_RET_SUCCESS;
}

ALGO_ANR_RET IaaAnr_EnhanceNNBFMode(ANR_HANDLE handle, ANR_BF_HANDLE handle2, int is_enable)
{
    struct anr_object *     anr   = handle;
    const struct anr_gains *gains = handle2;
    ALGO_ANR_RET            ret   = check_handle(anr, gains, __func__);

    if (ret)
        return ret;
    if (is_enable != 0 && is_enable != 1)
    {
        ALGO_ERR("[_%s]Fail! The is_enable should be set by 0 or 1.", __func__);
        return ALGO_ANR_RET_FAILED;
    }
    if (!anr->config.anr_enable)
    {
        ALGO_ERR("[_%s]Fail! The nr module should be opened.", __func__);
        return ALGO_ANR_RET_FAILED;
    }
    if (anr_gains_set(&anr->filter, gains, is_enable, anr->init.sample_rate, anr->nr[0].filter_mode, __func__))
        return ALGO_ANR_RET_FAILED;
    if (gains->type == ANR_GAINS_WITHOUT_ANR)
        anr->config.anr_enable = 0;
    return ALGO_ANR_RET_SUCCESS;
}

ALGO_ANR_RET IaaAnr_EnableAutoSmooth(ANR_HANDLE handle, int enable)
{
    struct anr_object *anr = handle;
    unsigned int       channel;

    if (check_pointers(anr, anr, __func__))
        return ALGO_ANR_RET_INVALID_HANDLE;
    for (channel = 0; channel < anr->init.channel; channel++)
        anr->nr[channel].auto_smooth = enable;
    ALGO_MSG("[ANR] AutoSmooth enable.");
    return ALGO_ANR_RET_SUCCESS;
}

ALGO_ANR_RET IaaAnr_EnableComfortNoise(ANR_HANDLE handle, int enable, int dB)
{
    struct anr_object *anr = handle;
    float              power;
    int                i;

    if (check_pointers(anr, anr, __func__))
        return ALGO_ANR_RET_INVALID_HANDLE;
    power              = (float)exp(((double)(float)dB + 24.21) * 0.2302585092994046);
    anr->comfort_noise = enable;
    for (i = 0; i < ANR_CHANNEL_MAX; i++)
        audio_fill(anr->noise_power[i], NR_BINS, power);
    ALGO_MSG("[ANR] Comfort noise enable.");
    return ALGO_ANR_RET_SUCCESS;
}

unsigned int IaaAnr_GetJsonFileSize(char *jsonfile)
{
    return audio_json_check_size("_IaaAnr_GetJsonFileSize", jsonfile);
}

static ALGO_ANR_RET check_json(int valid, const char *buffer, const char *path, const char *function)
{
    if (valid && buffer && path)
        return ALGO_ANR_RET_SUCCESS;
    ALGO_ERR("[%s]Fail! The structure, the json buffer or the path of json file is NULL.", function);
    return ALGO_ANR_RET_INVALID_HANDLE;
}

ALGO_ANR_RET IaaAnr_InitReadFromJson(AudioAnrInit *anr_init, char *jsonBuffer, char *jsonfile, unsigned int buffSize)
{
    const struct audio_json_item items[] = {
        {"point_number", AUDIO_JSON_UINT, &anr_init->point_number, 1},
        {"channel", AUDIO_JSON_UINT, &anr_init->channel, 1},
        {"sample_rate", AUDIO_JSON_INT, &anr_init->sample_rate, 1},
    };
    ALGO_ANR_RET ret = check_json(anr_init != NULL, jsonBuffer, jsonfile, __func__);

    if (ret)
        return ret;
    if (audio_json_read(__func__, jsonBuffer, jsonfile, buffSize, items, AUDIO_JSON_COUNT(items)))
        return ALGO_ANR_RET_FAILED;
    return ALGO_ANR_RET_SUCCESS;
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
    ALGO_ANR_RET ret = check_json(anr_config != NULL, jsonBuffer, jsonfile, __func__);

    if (ret)
        return ret;
    if (audio_json_read(__func__, jsonBuffer, jsonfile, buffSize, items, AUDIO_JSON_COUNT(items)))
        return ALGO_ANR_RET_FAILED;
    return ALGO_ANR_RET_SUCCESS;
}

ALGO_ANR_RET IaaAnr_ReadJson(ANR_HANDLE handle, char *jsonBuffer, char *jsonfile, unsigned int buffSize)
{
    struct anr_object *anr = handle;
    ALGO_ANR_RET       ret = check_json(anr && anr->magic == ANR_MAGIC, jsonBuffer, jsonfile, __func__);
    unsigned int       channel;

    if (ret)
        return ret;
    for (channel = 0; channel < anr->init.channel; channel++)
        if (nr_read_json(&anr->nr[channel], jsonBuffer, jsonfile, buffSize))
        {
            ALGO_ERR("[_%s]Fail! Channel %d read json file error.", __func__, channel + 1);
            return ALGO_ANR_RET_FAILED;
        }
    return ALGO_ANR_RET_SUCCESS;
}

static void apply_window(float *work)
{
    int i;

    for (i = 0; i < ANR_POINTS; i++)
    {
        work[i]              = work[i] * audio_window[i];
        work[ANR_POINTS + i] = work[ANR_POINTS + i] * audio_window[ANR_POINTS - i];
    }
}

static void to_spectrum(struct anr_object *anr, const short *window, float *spectrum)
{
    int i;

    for (i = 0; i < 2 * ANR_POINTS; i++)
        spectrum[i] = window[i];
    apply_window(spectrum);
    audio_fft_forward(&anr->fft, spectrum);
}

static void append_channel(const struct anr_object *anr, unsigned int channel, const short *audio, short *window)
{
    unsigned int channels = anr->init.channel;
    int          i;

    memcpy(window, window + ANR_POINTS, ANR_POINTS * sizeof(*window));
    for (i = 0; i < ANR_POINTS; i++)
        window[ANR_POINTS + i] = audio[i * channels + channel];
}

ALGO_ANR_RET IaaAnr_NrEstimateReferAec(ANR_HANDLE handle, short *aec_in)
{
    struct anr_object *anr = handle;
    unsigned int       channel;

    if (check_pointers(anr, aec_in, __func__))
        return ALGO_ANR_RET_INVALID_HANDLE;
    if (!anr->config.anr_enable)
    {
        ALGO_WRN("[_%s]Warning! Need enable ANR.", __func__);
        return ALGO_ANR_RET_SUCCESS;
    }
    if (anr->nr[0].filter_mode == ANR_MODE_NN)
    {
        ALGO_WRN("[_%s]Warning! Only support anr filter mode 0~4.", __func__);
        return ALGO_ANR_RET_SUCCESS;
    }
    for (channel = 0; channel < anr->init.channel; channel++)
    {
        struct nr_state *nr = &anr->nr[channel];

        nr->has_reference = 1;
        append_channel(anr, channel, aec_in, nr->reference_frame);
        to_spectrum(anr, nr->reference_frame, nr->reference);
    }
    return ALGO_ANR_RET_SUCCESS;
}

static void reduce_noise(struct anr_object *anr, unsigned int channel, const short *frame)
{
    struct nr_state *nr        = &anr->nr[channel];
    short *          processed = anr->processed[channel];

    anr_gains_count(&anr->filter, channel);
    if (nr->filter_mode == ANR_MODE_NN)
    {
        anr_adapter_run(&anr->adapter[channel], nr, frame + ANR_POINTS, processed);
        to_spectrum(anr, anr_gains_window(&anr->filter, channel, nr->sample_rate, processed), anr->work);
    }
    else
    {
        memcpy(processed, frame, sizeof(anr->processed[channel]));
        to_spectrum(anr, processed, anr->work);
        nr_run(nr, anr->work);
    }
    anr_gains_apply(&anr->filter, channel, anr->work);
}

static void process_channel(struct anr_object *anr, unsigned int channel, short *audio)
{
    unsigned int channels = anr->init.channel;
    short *      frame    = anr->frame[channel];
    float *      work     = anr->work;
    float *      overlap  = anr->overlap[channel];
    int          i;

    append_channel(anr, channel, audio, frame);
    if (anr->config.anr_enable)
        reduce_noise(anr, channel, frame);
    else
        to_spectrum(anr, frame, work);
    audio_fft_inverse(&anr->fft, work);
    apply_window(work);
    for (i = 0; i < ANR_POINTS; i++)
        audio[i * channels + channel] = audio_to_sample(work[i] + overlap[i]);
    memcpy(overlap, work + ANR_POINTS, ANR_POINTS * sizeof(*overlap));
}

static void add_comfort_noise(struct anr_object *anr, unsigned int channel, short *audio)
{
    unsigned int channels = anr->init.channel;
    int          i;

    memset(anr->work, 0, sizeof(anr->work));
    for (i = 0; i < ANR_POINTS; i++)
        anr->work[i] = audio[i * channels + channel];
    audio_fft_forward(&anr->fft, anr->work);
    audio_add_noise(&anr->noise, anr->work, anr->noise_power[channel], anr->noise_floor, 1.0f);
    audio_fft_inverse(&anr->fft, anr->work);
    for (i = 0; i < ANR_POINTS; i++)
        audio[i * channels + channel] = audio_to_sample(anr->work[i]);
}

ALGO_ANR_RET IaaAnr_Run(ANR_HANDLE handle, short *pss_audio_in)
{
    struct anr_object *anr = handle;
    unsigned int       channel;

    if (check_pointers(anr, pss_audio_in, __func__))
        return ALGO_ANR_RET_INVALID_HANDLE;
    if (anr->magic != ANR_MAGIC)
    {
        ALGO_ERR("[_%s]Fail! The anr handle is dirty.", __func__);
        return ALGO_ANR_RET_INVALID_HANDLE;
    }
    if (!anr->configured)
    {
        ALGO_ERR("[_%s]Fail! Need config before IaaAnr_Run.", __func__);
        return ALGO_ANR_RET_INVALID_CALLING;
    }
    if (anr->running)
        return ALGO_ANR_RET_API_CONFLICT;
    anr->running = 1;
    if (update_dump(anr))
    {
        ALGO_ERR("[_%s]Fail! Debug dump init error.", __func__);
        anr->running = 0;
        return ALGO_ANR_RET_FAILED;
    }
    write_dump(anr, anr->dump_in, pss_audio_in);
    anr_gains_next(&anr->filter);
    for (channel = 0; channel < anr->init.channel; channel++)
        process_channel(anr, channel, pss_audio_in);
    if (anr->comfort_noise && !anr->nr[0].debug.bypass)
        for (channel = 0; channel < anr->init.channel; channel++)
            add_comfort_noise(anr, channel, pss_audio_in);
    write_dump(anr, anr->dump_out, pss_audio_in);
    anr->running = 0;
    return ALGO_ANR_RET_SUCCESS;
}

ALGO_ANR_RET IaaAnr_Free(ANR_HANDLE handle)
{
    struct anr_object *anr = handle;
    ALGO_ANR_RET       ret = check_handle(anr, anr, __func__);

    if (ret)
        return ret;
    if (anr->running)
        return ALGO_ANR_RET_API_CONFLICT;
    audio_fft_free(&anr->fft);
    close_dump(anr);
    anr->initialized = 0;
    return ALGO_ANR_RET_SUCCESS;
}
