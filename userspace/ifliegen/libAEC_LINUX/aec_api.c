#include <string.h>

#include "aec_internal.h"
#include "audio_json.h"

#define AEC_VERSION_YEAR 0x2025
#define AEC_VERSION_DATE 0x0708
#define AEC_VERSION_TIME 0x0000

#define AEC_CLIP_LEVEL 32700
#define AEC_MODE_MAX   25
#define AEC_BAND_MAX   126
#define AEC_ID_MAX     100
#define AEC_MAGIC      0x30513057

_Static_assert(sizeof(struct aec_object) == 0x13674, "size of the AEC object");

static ALGO_AEC_RET check_handle(const struct aec_object *aec, const char *name)
{
    if (!aec)
    {
        ALGO_ERR("[%s]Fail! The handle is NULL", name);
        return ALGO_AEC_RET_INVALID_HANDLE;
    }
    if (!aec->initialized)
    {
        ALGO_ERR("[%s]Fail! Need init before %s", name, name);
        return ALGO_AEC_RET_INVALID_CALLING;
    }
    if (aec->magic != AEC_MAGIC)
    {
        ALGO_ERR("[%s]Fail! The handle pointer seems to be dirty!!", name);
        return ALGO_AEC_RET_INVALID_HANDLE;
    }
    return ALGO_AEC_RET_SUCCESS;
}

static ALGO_AEC_RET check_init(const AudioAecInit *init)
{
    if (init->point_number != AEC_FRAME)
    {
        ALGO_ERR("[AEC]This AEC Lib only support point_number = %d....", AEC_FRAME);
        return ALGO_AEC_RET_INVALID_POINT_NUMBER;
    }
    if (init->nearend_channel < 1 || init->nearend_channel > AEC_CHANNELS)
    {
        ALGO_ERR("[AEC]The NearEnd Channel only support 1 or 2");
        return ALGO_AEC_RET_INVALID_CHANNEL;
    }
    if (init->farend_channel < 1 || init->farend_channel > AEC_CHANNELS)
    {
        ALGO_ERR("[AEC]The FarEnd Channel only support 1 or 2");
        return ALGO_AEC_RET_INVALID_CHANNEL;
    }
    switch ((unsigned int)init->sample_rate)
    {
        case IAA_AEC_SAMPLE_RATE_8000:
        case IAA_AEC_SAMPLE_RATE_16000:
        case IAA_AEC_SAMPLE_RATE_32000:
        case IAA_AEC_SAMPLE_RATE_48000:
            return ALGO_AEC_RET_SUCCESS;
        default:
            ALGO_ERR("[AEC]The sample rate only support 48000, 32000, 16000, 8000.");
            return ALGO_AEC_RET_INVALID_SAMPLE_RATE;
    }
}

static void close_dump(struct aec_object *aec)
{
    audio_dump_close(&aec->dump_near);
    audio_dump_close(&aec->dump_far);
    audio_dump_close(&aec->dump_echo);
    audio_dump_close(&aec->dump_out);
}

static FILE *open_dump(const struct aec_object *aec, const char *signal)
{
    char name[64];

    snprintf(name, sizeof(name), "Audio_AEC_%s_data_%d.pcm", signal, aec->id);
    return audio_dump_open(aec->dump_path, name, "wb");
}

static int update_dump(struct aec_object *aec)
{
    int level = audio_dump_level("AUDIO_AEC_DUMP");

    if (level == aec->dump)
        return 0;
    aec->dump = level;
    if (level == 0)
    {
        ALGO_MSG("[DebugDumpDataInit] Dump AEC export disable");
        close_dump(aec);
        return 0;
    }
    if (level != 1)
    {
        ALGO_MSG("[DebugDumpDataInit] Dump AEC export error %d", level);
        return -1;
    }
    ALGO_MSG("[DebugDumpDataInit] Dump AEC export enable");
    if (audio_dump_directory(aec->dump_path, sizeof(aec->dump_path)))
        return -1;
    aec->dump_out  = open_dump(aec, "output");
    aec->dump_far  = open_dump(aec, "far_end");
    aec->dump_near = open_dump(aec, "near_end");
    aec->dump_echo = open_dump(aec, "echo");
    return 0;
}

static void write_dump(FILE *file, const int16_t *samples, unsigned int channels)
{
    if (file)
        fwrite(samples, sizeof(int16_t), AEC_FRAME * channels, file);
}

static void dump_echo(struct aec_object *aec, const float *echo)
{
    int16_t samples[AEC_FRAME];
    int     i;

    if (!aec->dump_echo)
        return;
    for (i = 0; i < AEC_FRAME; i++)
        samples[i] = audio_to_sample(echo[i]);
    write_dump(aec->dump_echo, samples, 1);
}

static void read_frame(float *frame, const int16_t *samples, unsigned int channels, unsigned int channel)
{
    int i;

    memcpy(frame, frame + AEC_FRAME, AEC_FRAME * sizeof(float));
    for (i = 0; i < AEC_FRAME; i++)
        frame[AEC_FRAME + i] = samples[i * channels + channel];
}

static void write_frame(const float *frame, int16_t *samples, unsigned int channels)
{
    unsigned int i, channel;

    for (i = 0; i < AEC_FRAME; i++)
        for (channel = 0; channel < channels; channel++)
            samples[i * channels + channel] = audio_to_sample(frame[i]);
}

static int is_clipped(const int16_t *samples, unsigned int count)
{
    unsigned int i;

    for (i = 0; i < count; i++)
        if (samples[i] > AEC_CLIP_LEVEL || samples[i] < -AEC_CLIP_LEVEL)
            return 1;
    return 0;
}

static void warn_saturation(const float *frame)
{
    int count = 0;
    int i;

    for (i = 0; i < AEC_FRAME - 1; i++)
        if (frame[i] == frame[i + 1] && (frame[i] == 32767.0f || frame[i] == -32768.0f))
            count++;
    if (count > AEC_FRAME / 3)
        ALGO_WRN("Warning! The Microphone data is saturate.");
}

static void start(struct aec_object *aec, const AudioAecInit *init)
{
    static const uint32_t frequency[AEC_BANDS - 1] = {4, 6, 36, 49, 50, 51};
    static const uint32_t intensity[AEC_BANDS]     = {5, 4, 4, 5, 10, 10, 10};

    aec->point_number  = init->point_number;
    aec->near_channels = init->nearend_channel;
    aec->far_channels  = init->farend_channel;
    aec->near_frame[0] = aec->near[0];
    aec->near_frame[1] = aec->near[1];
    ALGO_MSG("[AEC]Setting: [%d][%d]", aec->point_number, AEC_BLOCKS);
    aec->fft.tables = (ne10_fft_r2c_cfg_float32_t)(aec + 1);
    aec->fft.points = AEC_WINDOW;
    aec_core_init(aec, init->sample_rate);
    aec->comfort_noise = 0;
    memcpy(aec->band_frequency, frequency, sizeof(frequency));
    memcpy(aec->band_intensity, intensity, sizeof(intensity));
    aec_mdf_init(aec);
}

unsigned int IaaAec_GetBufferSize(void)
{
    unsigned int size = sizeof(struct aec_object) + audio_fft_work_size(AEC_WINDOW);

    ALGO_MSG("[IaaAec_GetBufferSize]Working buffer size = %d bytes", size);
    return size;
}

AEC_HANDLE IaaAec_Init(char *working_buffer_address, AudioAecInit *aec_init)
{
    struct aec_object *aec = (struct aec_object *)working_buffer_address;

    if (!aec || !aec_init)
    {
        ALGO_ERR("[AEC]Fail! The AecWorkingBuff or AudioAecProcessStruct is NULL");
        return NULL;
    }
    if (!audio_check_ic())
    {
        ALGO_ERR("[AEC]****************** Fail!! IC version check wrong, disable AEC Lib **********************");
        return NULL;
    }
    ALGO_MSG("[AEC]AEC IC check pass. ver.%04x.%04x.%04x", AEC_VERSION_YEAR, AEC_VERSION_DATE, AEC_VERSION_TIME);
    memset(aec, 0, sizeof(*aec));
    if (check_init(aec_init))
        return NULL;
    aec->recursive_ratio = 0.1f;
    start(aec, aec_init);
    ALGO_MSG("[AEC]Floating point mode.");
    aec->magic       = AEC_MAGIC;
    aec->initialized = 1;
    return aec;
}

AEC_HANDLE IaaAec_Reset(char *working_buffer_address, AudioAecInit *aec_init)
{
    struct aec_object *aec = (struct aec_object *)working_buffer_address;

    if (aec && aec_init && aec->initialized && aec->magic == AEC_MAGIC)
        close_dump(aec);
    return IaaAec_Init(working_buffer_address, aec_init);
}

ALGO_AEC_RET IaaAec_Config(AEC_HANDLE handle, AudioAecConfig *aec_config)
{
    struct aec_object * aec = handle;
    const unsigned int *frequency;
    ALGO_AEC_RET        ret;
    int                 i;

    if (!aec_config)
    {
        ALGO_ERR("[AEC]Fail! The handle or aec_config is null!");
        return ALGO_AEC_RET_INVALID_HANDLE;
    }
    ret = check_handle(aec, "IaaAec_Config");
    if (ret)
        return ret;
    if ((unsigned int)aec_config->comfort_noise_enable > IAA_AEC_TRUE)
    {
        ALGO_ERR("[AEC]Fail! Please Config the CngMode!\t%d", aec_config->comfort_noise_enable);
        return ALGO_AEC_RET_INVALID_COMFORT_NOISE;
    }
    for (i = 0; i < AEC_BANDS; i++)
        if (aec_config->suppression_mode_intensity[i] > AEC_MODE_MAX)
        {
            ALGO_ERR("[AEC]Fail! The SuppMode only support [0~25] for each element!");
            return ALGO_AEC_RET_INVALID_SUP_MODE;
        }
    frequency = aec_config->suppression_mode_freq;
    for (i = 0; i < AEC_BANDS - 1; i++)
    {
        if (frequency[i] < 1 || frequency[i] > AEC_BAND_MAX)
        {
            ALGO_ERR("[AEC]Fail! The SuppMode_Band only support [1~126] for each element!");
            return ALGO_AEC_RET_INVALID_SUP_BAND;
        }
        if (i > 0 && frequency[i - 1] > frequency[i])
        {
            ALGO_ERR("[AEC]Fail! The SuppMode_Band is not in order!\t%d\t%d", frequency[i - 1], frequency[i]);
            return ALGO_AEC_RET_INVALID_SUP_BAND;
        }
    }
    aec->delay_sample  = aec_config->delay_sample;
    aec->comfort_noise = aec_config->comfort_noise_enable;
    aec_set_suppression(aec, aec_config->suppression_mode_intensity);
    memcpy(aec->band_frequency, frequency, sizeof(aec->band_frequency));
    memcpy(aec->band_intensity, aec_config->suppression_mode_intensity, sizeof(aec->band_intensity));
    return ALGO_AEC_RET_SUCCESS;
}

ALGO_AEC_RET IaaAec_GetConfig(AEC_HANDLE handle, AudioAecInit *aec_init, AudioAecConfig *aec_config)
{
    const struct aec_object *aec = handle;
    ALGO_AEC_RET             ret;

    if (!aec_init || !aec_config)
    {
        ALGO_ERR("[AEC]Fail! The handle or aec_config is null!");
        return ALGO_AEC_RET_INVALID_HANDLE;
    }
    ret = check_handle(aec, "IaaAec_GetConfig");
    if (ret)
        return ret;
    aec_init->point_number           = aec->point_number;
    aec_init->nearend_channel        = aec->near_channels;
    aec_init->farend_channel         = aec->far_channels;
    aec_init->sample_rate            = aec->sample_rate;
    aec_config->comfort_noise_enable = aec->comfort_noise;
    aec_config->delay_sample         = aec->delay_sample;
    memcpy(aec_config->suppression_mode_freq, aec->band_frequency, sizeof(aec->band_frequency));
    memcpy(aec_config->suppression_mode_intensity, aec->band_intensity, sizeof(aec->band_intensity));
    return ALGO_AEC_RET_SUCCESS;
}

static ALGO_AEC_RET cancel_echo(struct aec_object *aec, const int16_t *near_end, const int16_t *far_end)
{
    float        echo[AEC_FRAME];
    unsigned int i;

    if (update_dump(aec))
        return ALGO_AEC_RET_INIT_ERROR;
    write_dump(aec->dump_far, far_end, aec->far_channels);
    write_dump(aec->dump_near, near_end, aec->near_channels);

    for (i = 0; i < aec->near_channels; i++)
        read_frame(aec->near[i], near_end, aec->near_channels, i);
    aec->clipped      = is_clipped(near_end, AEC_FRAME * aec->near_channels);
    aec->clipped_hold = aec->clipped_last == 1 ? 1 : aec->clipped;
    aec->clipped_last = aec->clipped;
    for (i = 0; i < aec->far_channels; i++)
        read_frame(aec->far[i], far_end, aec->far_channels, i);
    warn_saturation(aec->near[0] + AEC_FRAME);
    aec_cancel_echo(aec, echo);
    dump_echo(aec, echo);
    return ALGO_AEC_RET_SUCCESS;
}

static ALGO_AEC_RET check_run(const struct aec_object *aec, const int16_t *near_end, const int16_t *far_end,
                              const char *name)
{
    if (aec && (!near_end || !far_end))
    {
        ALGO_ERR("[%s]Fail! The near end or far end samples are NULL", name);
        return ALGO_AEC_RET_INVALID_HANDLE;
    }
    return check_handle(aec, name);
}

ALGO_AEC_RET IaaAec_Run(AEC_HANDLE handle, short *pss_aduio_near_end, short *pss_aduio_far_end)
{
    struct aec_object *aec = handle;
    ALGO_AEC_RET       ret;

    ret = check_run(aec, pss_aduio_near_end, pss_aduio_far_end, "IaaAec_Run");
    if (ret)
        return ret;
    if (aec->running)
        return ALGO_AEC_RET_API_CONFLICT;
    aec->running = 1;
    ret          = cancel_echo(aec, pss_aduio_near_end, pss_aduio_far_end);
    if (ret == ALGO_AEC_RET_SUCCESS)
    {
        aec_suppress_residual(aec, aec->near[0]);
        write_frame(aec->near[0], pss_aduio_near_end, aec->near_channels);
        write_dump(aec->dump_out, pss_aduio_near_end, aec->near_channels);
    }
    aec->running = 0;
    return ret;
}

ALGO_AEC_RET IaaAec_ADF_Run(AEC_HANDLE handle, short *pss_aduio_near_end, short *pss_aduio_far_end)
{
    struct aec_object *aec = handle;
    ALGO_AEC_RET       ret;

    ret = check_run(aec, pss_aduio_near_end, pss_aduio_far_end, "IaaAec_ADF_Run");
    if (ret)
        return ret;
    if (aec->running)
        return ALGO_AEC_RET_API_CONFLICT;
    aec->running = 1;
    ret          = cancel_echo(aec, pss_aduio_near_end, pss_aduio_far_end);
    if (ret == ALGO_AEC_RET_SUCCESS)
    {
        write_frame(aec->error_overlap + AEC_FRAME, pss_aduio_near_end, aec->near_channels);
        write_dump(aec->dump_out, pss_aduio_near_end, aec->near_channels);
    }
    aec->running = 0;
    return ret;
}

ALGO_AEC_RET IaaAec_NLP_Run(AEC_HANDLE handle, short *pss_aduio_near_end)
{
    struct aec_object *aec = handle;
    ALGO_AEC_RET       ret;

    if (!aec)
    {
        ALGO_ERR("[IaaAec_NLP_Run]Fail! The handle is NULL");
        return -1;
    }
    ret = check_run(aec, pss_aduio_near_end, pss_aduio_near_end, "IaaAec_NLP_Run");
    if (ret)
        return ret;
    aec_suppress_residual(aec, aec->near[0]);
    write_frame(aec->near[0], pss_aduio_near_end, aec->near_channels);
    return ALGO_AEC_RET_SUCCESS;
}

ALGO_AEC_RET IaaAec_Free(AEC_HANDLE handle)
{
    struct aec_object *aec = handle;

    if (!aec)
    {
        ALGO_ERR("[AEC]Fail! The AecWorkingBuff is NULL");
        return -1;
    }
    audio_fft_free(&aec->fft);
    close_dump(aec);
    aec->initialized = 0;
    return ALGO_AEC_RET_SUCCESS;
}

ALGO_AEC_RET IaaAec_SetRecursiveRatio(AEC_HANDLE handle, unsigned int recursive_ratio)
{
    struct aec_object *aec = handle;
    ALGO_AEC_RET       ret;

    ret = check_handle(aec, "IaaAec_SetRecursiveRatio");
    if (ret)
        return ret;
    if (recursive_ratio < 1 || recursive_ratio > 10)
    {
        ALGO_ERR("[IaaAec_SetRecursiveRatio]Fail! The Recursive Ratio only support [1~10]!\t%d", recursive_ratio);
        return ALGO_AEC_RET_INVALID_RECURSIVE_RATIO;
    }
    aec->recursive_ratio = recursive_ratio * 0.1f;
    return ALGO_AEC_RET_SUCCESS;
}

ALGO_AEC_RET IaaAec_GetLibVersion(unsigned short *ver_year, unsigned short *ver_date, unsigned short *ver_time)
{
    if (!ver_year || !ver_date || !ver_time)
    {
        ALGO_ERR("[IaaAec_GetLibVersion]Fail! The ver_year or ver_date or ver_time is NULL");
        return ALGO_AEC_RET_INVALID_HANDLE;
    }
    *ver_year = AEC_VERSION_YEAR;
    *ver_date = AEC_VERSION_DATE;
    *ver_time = AEC_VERSION_TIME;
    return ALGO_AEC_RET_SUCCESS;
}

ALGO_AEC_RET IaaAec_GetAPIVersion(unsigned short *major, unsigned short *minor)
{
    static const char version[] = AEC_API_VERSION;

    if (!major || !minor)
    {
        ALGO_ERR("[IaaAec_GetAPIVersion]Fail! The major or minor  is NULL");
        return ALGO_AEC_RET_INVALID_HANDLE;
    }
    *major = version[0] - '0';
    *minor = version[1] - '0';
    ALGO_MSG("AEC_API_VERSION: %d.%d", *major, *minor);
    return ALGO_AEC_RET_SUCCESS;
}

ALGO_AEC_RET IaaAec_SetHandleId(AEC_HANDLE handle, int id)
{
    struct aec_object *aec = handle;
    ALGO_AEC_RET       ret = check_handle(aec, "IaaAec_SetHandleId");

    if (ret)
        return ret;
    if (id < 0 || id > AEC_ID_MAX)
    {
        ALGO_WRN("[IaaAec_SetHandleId]Warning! The aec handle id %d is not between 0 and %d.", id, AEC_ID_MAX);
        id = id < 0 ? 0 : AEC_ID_MAX;
    }
    aec->id = id;
    ALGO_MSG("[IaaAec_SetHandleId]Set the aec handle id as %d.", id);
    return ALGO_AEC_RET_SUCCESS;
}

unsigned int IaaAec_GetJsonFileSize(char *jsonfile)
{
    return audio_json_check_size("AEC", jsonfile);
}

static ALGO_AEC_RET read_json(const void *structure, char *buffer, const char *path, unsigned int size,
                              const struct audio_json_item *items, unsigned int count)
{
    if (!structure || !buffer || !path)
    {
        ALGO_ERR("[AEC]Fail! The structure, the json buffer or the path of the json file is NULL.");
        return ALGO_AEC_RET_INVALID_JSONFILE;
    }
    return audio_json_read("AEC", buffer, path, size, items, count) ? ALGO_AEC_RET_INVALID_JSONFILE
                                                                    : ALGO_AEC_RET_SUCCESS;
}

ALGO_AEC_RET IaaAec_InitReadFromJson(AudioAecInit *aec_init, char *jsonBuffer, char *jsonfile, unsigned int buffSize)
{
    const struct audio_json_item items[] = {
        {"aec_init_point_number", AUDIO_JSON_UINT, &aec_init->point_number, 1},
        {"aec_init_sample_rate", AUDIO_JSON_UINT, &aec_init->sample_rate, 1},
        {"aec_init_nearend_channel", AUDIO_JSON_UINT, &aec_init->nearend_channel, 1},
        {"aec_init_farend_channel", AUDIO_JSON_UINT, &aec_init->farend_channel, 1},
    };

    return read_json(aec_init, jsonBuffer, jsonfile, buffSize, items, AUDIO_JSON_COUNT(items));
}

ALGO_AEC_RET IaaAec_ConfigReadFromJson(AudioAecConfig *aec_config, char *jsonBuffer, char *jsonfile,
                                       unsigned int buffSize)
{
    const struct audio_json_item items[] = {
        {"aec_config_suppression_mode_freq", AUDIO_JSON_UINT, aec_config->suppression_mode_freq, AEC_BANDS - 1},
        {"aec_config_suppression_mode_intensity", AUDIO_JSON_UINT, aec_config->suppression_mode_intensity, AEC_BANDS},
        {"aec_config_comfort_noise_enable", AUDIO_JSON_INT, &aec_config->comfort_noise_enable, 1},
        {"aec_config_delay_sample", AUDIO_JSON_SHORT, &aec_config->delay_sample, 1},
    };

    return read_json(aec_config, jsonBuffer, jsonfile, buffSize, items, AUDIO_JSON_COUNT(items));
}

ALGO_AEC_RET IaaAec_OptionReadFromJson(AudioAecOption *aec_option, char *jsonBuffer, char *jsonfile,
                                       unsigned int buffSize)
{
    const struct audio_json_item items[] = {
        {"aec_option_recursive_ratio", AUDIO_JSON_UINT, &aec_option->recursive_ratio, 1},
    };

    return read_json(aec_option, jsonBuffer, jsonfile, buffSize, items, AUDIO_JSON_COUNT(items));
}
