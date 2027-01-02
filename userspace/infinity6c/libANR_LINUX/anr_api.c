#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "anr_internal.h"

#define ANR_MAGIC       0x30513057
#ifdef CHIP_IFORD
#define ANR_BUFFER_SIZE 0x59ca4
#else
#define ANR_BUFFER_SIZE 0x56890
#endif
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

static ALGO_ANR_RET check_handle(const struct anr_object *anr, const char *function)
{
    if (!anr)
    {
        ALGO_ERR("[_%s]Fail! The anr handle is NULL.", function);
        return ALGO_ANR_RET_INVALID_HANDLE;
    }
    if (anr->magic != ANR_MAGIC || !anr->initialized)
    {
        ALGO_ERR("[_%s]Fail! Need init before %s.", function, function);
        return ALGO_ANR_RET_INVALID_CALLING;
    }
    return ALGO_ANR_RET_SUCCESS;
}

static ALGO_ANR_RET check_pointer(const void *pointer, const char *function)
{
    if (pointer)
        return ALGO_ANR_RET_SUCCESS;
    ALGO_ERR("[_%s]Fail! The parameter is NULL.", function);
    return ALGO_ANR_RET_FAILED;
}

static int update_dump(struct anr_object *anr)
{
    int  level = audio_dump_level("AUDIO_ANR_DUMP");
    char directory[128];
    char name[64];

    if (level == anr->dump)
        return 0;
    anr->dump = level;
    audio_dump_close(&anr->dump_in);
    audio_dump_close(&anr->dump_out);
    if (level == 0)
        return 0;
    if (level != 1)
    {
        ALGO_ERR("[DebugDumpDataInit]Fail! Dump ANR export error.");
        return -1;
    }
    if (audio_dump_directory(directory, sizeof(directory)))
        return -1;
    snprintf(name, sizeof(name), "Audio_ANR_input_data_%d.pcm", anr->handle_id);
    anr->dump_in = audio_dump_open(directory, name, "wb");
    snprintf(name, sizeof(name), "Audio_ANR_output_data_%d.pcm", anr->handle_id);
    anr->dump_out = audio_dump_open(directory, name, "wb");
    return 0;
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
    ALGO_MSG("[ANR]ANR IC check pass. ver." ANR_VERSION);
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
    return init_object(working_buffer_address, anr_init);
}

ALGO_ANR_RET IaaAnr_Config(ANR_HANDLE handle, AudioAnrConfig *anr_config)
{
    struct anr_object *anr = handle;
    ALGO_ANR_RET       ret = check_handle(anr, __func__);

    if (ret)
        return ret;
    if (check_pointer(anr_config, __func__))
        return ALGO_ANR_RET_FAILED;
    anr->config = *anr_config;
    ret         = nr_configure(&anr->nr[0], anr_config);
    if (ret)
    {
        ALGO_ERR("[ANR]Fail! Config Fail.");
        return ret;
    }
    if (anr->init.channel == ANR_CHANNEL_MAX)
        nr_configure(&anr->nr[1], anr_config);
    anr->configured = 1;
    return ALGO_ANR_RET_SUCCESS;
}

ALGO_ANR_RET IaaAnr_GetConfig(ANR_HANDLE handle, AudioAnrInit *anr_init, AudioAnrConfig *anr_config)
{
    struct anr_object *anr = handle;

    if (!anr)
    {
        ALGO_ERR("[_%s]Fail! The anr handle is NULL.", __func__);
        return ALGO_ANR_RET_INVALID_HANDLE;
    }
    if (anr->magic != ANR_MAGIC || !anr->configured)
    {
        ALGO_ERR("[_%s]Fail! Need config before IaaAnr_GetConfig.", __func__);
        return ALGO_ANR_RET_INVALID_CALLING;
    }
    if (check_pointer(anr_init, __func__) || check_pointer(anr_config, __func__))
        return ALGO_ANR_RET_FAILED;
    *anr_init   = anr->init;
    *anr_config = anr->config;
    return ALGO_ANR_RET_SUCCESS;
}

ALGO_ANR_RET IaaAnr_SetHandleId(ANR_HANDLE handle, int id)
{
    struct anr_object *anr = handle;

    if (!anr)
    {
        ALGO_ERR("[_%s]Fail! The anr handle is NULL.", __func__);
        return ALGO_ANR_RET_INVALID_HANDLE;
    }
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
    struct anr_object *anr = handle;

    if (!anr || !handle2)
    {
        ALGO_ERR("[_%s]Fail! The anr handle or anr_bf handle is NULL.", __func__);
        return ALGO_ANR_RET_INVALID_HANDLE;
    }
    if (check_handle(anr, __func__))
        return ALGO_ANR_RET_INVALID_CALLING;
#ifndef CHIP_IFORD
    if (anr->config.anr_filter_mode != ANR_MODE_NN)
    {
        ALGO_ERR("[_%s]Fail! In IaaAnr_EnhanceNNBFMode, the anr_filter_mode should be set as 5.", __func__);
        return ALGO_ANR_RET_FAILED;
    }
#endif
    if (is_enable != 0 && is_enable != 1)
    {
        ALGO_ERR("[_%s]Fail! The is_enable should be set by 0 or 1.", __func__);
        return ALGO_ANR_RET_FAILED;
    }
#ifdef CHIP_IFORD
    if (!anr->config.anr_enable)
    {
        ALGO_ERR("[_%s]Fail! The nr module should be opened.", __func__);
        return ALGO_ANR_RET_FAILED;
    }
#else
    if (anr->nr[0].filter_mode != ANR_MODE_NN)
    {
        ALGO_ERR("[_%s]Fail! The nr filter mode should be set by 5.", __func__);
        return ALGO_ANR_RET_FAILED;
    }
#endif
    ALGO_WRN("[_%s]Warning! Current lib does not contain EnhanceNNBFMode mode.", __func__);
    return ALGO_ANR_RET_SUCCESS;
}

#ifdef CHIP_IFORD
ALGO_ANR_RET IaaAnr_EnableAutoSmooth(ANR_HANDLE handle, int enable)
{
    struct anr_object *anr = handle;
    unsigned int       channel;

    if (!anr)
    {
        ALGO_ERR("[_%s]Fail! The anr handle is NULL.", __func__);
        return ALGO_ANR_RET_INVALID_HANDLE;
    }
    for (channel = 0; channel < anr->init.channel; channel++)
        anr->nr[channel].auto_smooth = enable;
    ALGO_MSG("[ANR] AutoSmooth enable.");
    return ALGO_ANR_RET_SUCCESS;
}
#endif

ALGO_ANR_RET IaaAnr_EnableComfortNoise(ANR_HANDLE handle, int enable, int dB)
{
    struct anr_object *anr = handle;
    float              power;
    int                i;

    if (!anr)
    {
        ALGO_ERR("[_%s]Fail! The anr handle is NULL.", __func__);
        return ALGO_ANR_RET_INVALID_HANDLE;
    }
    power              = (float)exp(((double)(float)dB + 24.21) * 0.2302585092994046);
    anr->comfort_noise = enable;
    for (i = 0; i < ANR_CHANNEL_MAX; i++)
        audio_fill(anr->noise_power[i], NR_BINS, power);
    ALGO_MSG("[ANR] Comfort noise enable.");
    return ALGO_ANR_RET_SUCCESS;
}

unsigned int IaaAnr_GetJsonFileSize(char *jsonfile)
{
    FILE *file;
    long  size;

    if (!jsonfile)
    {
        ALGO_ERR("[_%s]Fail! The path json file is invalid.", __func__);
        return 0;
    }
    file = fopen(jsonfile, "rb");
    if (!file)
    {
        ALGO_ERR("[_%s]Fail! Unable to fopen json file.", __func__);
        return 0;
    }
    fseek(file, 0, SEEK_END);
    size = ftell(file);
    fclose(file);
    return size > 0 ? size : 0;
}

ALGO_ANR_RET IaaAnr_ReadJson(ANR_HANDLE handle, char *jsonBuffer, char *jsonfile, unsigned int buffSize)
{
    struct anr_object *anr = handle;
    unsigned int       channel;

    if (!anr)
    {
        ALGO_ERR("[_%s]Fail! The anr handle is NULL.", __func__);
        return ALGO_ANR_RET_INVALID_HANDLE;
    }
    if (!jsonBuffer)
    {
        ALGO_ERR("[_%s]Fail! The json buffer is NULL.", __func__);
        return ALGO_ANR_RET_INVALID_HANDLE;
    }
    if (!jsonfile)
    {
        ALGO_ERR("[_%s]Fail! The path json file is invalid.", __func__);
        return ALGO_ANR_RET_INVALID_HANDLE;
    }
    for (channel = 0; channel < anr->init.channel; channel++)
        if (nr_read_json(&anr->nr[channel], jsonBuffer, jsonfile, buffSize))
        {
            ALGO_ERR("[_%s]Fail! Channel %d read json file error.", __func__, channel + 1);
            return ALGO_ANR_RET_INVALID_HANDLE;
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

static void process_spectrum(struct anr_object *anr, unsigned int channel, const short *in, short *audio, int reduce)
{
    unsigned int channels = anr->init.channel;
    float *      work     = anr->work;
    float *      overlap  = anr->overlap[channel];
    int          i;

    for (i = 0; i < 2 * ANR_POINTS; i++)
        work[i] = in[i];
    apply_window(work);
    audio_fft_forward(&anr->fft, work);
    if (reduce)
        nr_run(&anr->nr[channel], work);
    audio_fft_inverse(&anr->fft, work);
    apply_window(work);
    for (i = 0; i < ANR_POINTS; i++)
        audio[i * channels + channel] = audio_to_sample(work[i] + overlap[i]);
    memcpy(overlap, work + ANR_POINTS, ANR_POINTS * sizeof(*overlap));
}

static void process_channel(struct anr_object *anr, unsigned int channel, short *audio)
{
    unsigned int channels = anr->init.channel;
    short *      frame    = anr->frame[channel];
    int          network  = anr->nr[channel].filter_mode == ANR_MODE_NN;
    int          i;

    memcpy(frame, frame + ANR_POINTS, ANR_POINTS * sizeof(*frame));
    for (i = 0; i < ANR_POINTS; i++)
        frame[ANR_POINTS + i] = audio[i * channels + channel];
    if (anr->config.anr_enable && network)
    {
        anr_adapter_run(&anr->adapter[channel], &anr->nr[channel], frame + ANR_POINTS, anr->processed[channel]);
        process_spectrum(anr, channel, anr->processed[channel], audio, 0);
        return;
    }
    memcpy(anr->processed[channel], frame, sizeof(anr->processed[channel]));
    process_spectrum(anr, channel, frame, audio, anr->config.anr_enable);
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

    if (!anr)
    {
        ALGO_ERR("[_%s]Fail! The anr handle is NULL.", __func__);
        return ALGO_ANR_RET_INVALID_HANDLE;
    }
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
    if (check_pointer(pss_audio_in, __func__))
        return ALGO_ANR_RET_FAILED;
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
    for (channel = 0; channel < anr->init.channel; channel++)
        process_channel(anr, channel, pss_audio_in);
    if (anr->comfort_noise)
        for (channel = 0; channel < anr->init.channel; channel++)
            add_comfort_noise(anr, channel, pss_audio_in);
    write_dump(anr, anr->dump_out, pss_audio_in);
    anr->running = 0;
    return ALGO_ANR_RET_SUCCESS;
}

ALGO_ANR_RET IaaAnr_Free(ANR_HANDLE handle)
{
    struct anr_object *anr = handle;
    ALGO_ANR_RET       ret = check_handle(anr, __func__);

    if (ret)
        return ret;
    if (anr->running)
        return ALGO_ANR_RET_API_CONFLICT;
    audio_fft_free(&anr->fft);
    audio_dump_close(&anr->dump_in);
    audio_dump_close(&anr->dump_out);
    anr->initialized = 0;
    return ALGO_ANR_RET_SUCCESS;
}
