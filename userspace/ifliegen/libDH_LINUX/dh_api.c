#include <string.h>

#include "audio_json.h"
#include "dh_internal.h"

#define DH_MAGIC        0x30513057u
#define DH_OBJECT_SIZE  0x7a28
#define DH_MAX_CHANNELS 2
#define DH_WINDOW       (2 * DH_FRAME)
#define DH_MAX_ID       100

struct dh_object
{
    unsigned int       magic;
    int                configured;
    int                id;
    AudioDhInit        init;
    AudioDhConfig      config;
    struct dh_detector detector[DH_MAX_CHANNELS];
    struct audio_fft   fft;
    float              history[DH_MAX_CHANNELS][DH_WINDOW];
    float              spectrum[DH_MAX_CHANNELS][DH_WINDOW + 2];
    float              overlap[DH_MAX_CHANNELS][DH_FRAME];
    int                dump;
    FILE *             dump_in;
    FILE *             dump_out;
};

_Static_assert(sizeof(struct dh_object) <= DH_OBJECT_SIZE, "size of the DH object");

unsigned int IaaDh_GetBufferSize(void)
{
    unsigned int size = DH_OBJECT_SIZE + audio_fft_work_size(DH_WINDOW);

    ALGO_MSG("[IaaDh_GetBufferSize] Working buffer size = %u", size);
    return size;
}

static ALGO_DH_RET check_init(const AudioDhInit *init, const char *name)
{
    if (init->point_number != DH_FRAME)
    {
        DH_LOG(name, "This DH Lib only support point_number = 128....");
        return ALGO_DH_RET_INVALID_POINTNUMBER;
    }
    if (init->channel < 1 || init->channel > DH_MAX_CHANNELS)
    {
        DH_LOG(name, "This DH Lib only support mono or stereo ....");
        return ALGO_DH_RET_INVALID_CHANNEL;
    }
    switch (init->sample_rate)
    {
        case IAA_DH_SAMPLE_RATE_8000:
        case IAA_DH_SAMPLE_RATE_16000:
        case IAA_DH_SAMPLE_RATE_48000:
            return ALGO_DH_RET_SUCCESS;
        default:
            DH_LOG(name, "This DH Lib only support sample rate 8K 16K 48K....");
            return ALGO_DH_RET_INVALID_SAMPLERATE;
    }
}

static DH_HANDLE start(void *buffer, const AudioDhInit *init, const char *name)
{
    struct dh_object *dh = buffer;

    if (!dh || !init)
    {
        DH_LOG(name, "The workingBufferAddress or dh_init is NULL");
        return NULL;
    }
    ALGO_MSG("Checking IC....");
    if (!audio_check_ic())
    {
        DH_LOG(name, "Warning!! IC version check wrong, disable DH Lib");
        return NULL;
    }
    ALGO_MSG("[DH] DH IC check pass. ver.%04x.%04x.%04x", 0x2025, 0x0708, 0x0000);
    memset(dh, 0, DH_OBJECT_SIZE + audio_fft_work_size(DH_WINDOW));
    if (check_init(init, name))
        return NULL;
    dh->init       = *init;
    dh->fft.points = DH_WINDOW;
    dh->fft.tables = (ne10_fft_r2c_cfg_float32_t)((char *)buffer + DH_OBJECT_SIZE);
    audio_fft_init(&dh->fft);
    dh->magic = DH_MAGIC;
    ALGO_MSG("[DH] Point Number: %u, Channel: %u, Sample rate: %d", init->point_number, init->channel,
             init->sample_rate);
    return dh;
}

DH_HANDLE IaaDh_Init(char *working_buffer_address, AudioDhInit *dh_init)
{
    return start(working_buffer_address, dh_init, "Init");
}

DH_HANDLE IaaDh_Reset(char *working_buffer_address, AudioDhInit *dh_init)
{
    return start(working_buffer_address, dh_init, "Reset");
}

static ALGO_DH_RET check_handle(const struct dh_object *dh, const char *name, int need_config)
{
    if (!dh)
    {
        DH_LOG(name, "The dh handle is NULL");
        return ALGO_DH_RET_INVALID_HANDLE;
    }
    if (dh->magic != DH_MAGIC)
    {
        DH_LOG(name, "Need init first");
        return dh->magic ? ALGO_DH_RET_INVALID_HANDLE : ALGO_DH_RET_INVALID_CALLING;
    }
    if (need_config && !dh->configured)
    {
        DH_LOG(name, "Need config first");
        return ALGO_DH_RET_INVALID_CALLING;
    }
    return ALGO_DH_RET_SUCCESS;
}

ALGO_DH_RET IaaDh_Config(DH_HANDLE handle, AudioDhConfig *dh_config)
{
    struct dh_object *dh = handle;
    ALGO_DH_RET       ret;
    unsigned int      channel;

    if (dh && !dh_config)
    {
        DH_LOG("Config", "The configuration parameter is NULL!!");
        return ALGO_DH_RET_INVALID_CONFIG;
    }
    ret = check_handle(dh, "Config", 0);
    if (!ret)
        ret = dh_check_config(dh_config, dh->init.sample_rate);
    if (ret)
    {
        DH_LOG("Config", "Config Fail!!");
        return ret;
    }
    dh->config = *dh_config;
    for (channel = 0; dh_config->dh_enable && channel < dh->init.channel; channel++)
        dh_detector_config(&dh->detector[channel], dh_config, dh->init.sample_rate);
    dh->configured = 1;
    return ALGO_DH_RET_SUCCESS;
}

ALGO_DH_RET IaaDh_SetLatency(DH_HANDLE handle, int latency_ms)
{
    ALGO_DH_RET ret = check_handle(handle, "SetLatency", 1);

    (void)latency_ms;
    if (ret)
        return ret;
    DH_LOG("SetLatency", "This DH lib doesn't include IaaDh_SetLatency API");
    return ALGO_DH_RET_INVALID_CALLING;
}

ALGO_DH_RET IaaDh_GetConfig(DH_HANDLE handle, AudioDhInit *dh_init, AudioDhConfig *dh_config)
{
    const struct dh_object *dh  = handle;
    ALGO_DH_RET             ret = check_handle(dh, "GetConfig", 1);

    if (ret)
        return ret;
    if (!dh_init || !dh_config)
    {
        DH_LOG("GetConfig", "The init or configuration parameter is NULL!!");
        return ALGO_DH_RET_INVALID_CONFIG;
    }
    *dh_init   = dh->init;
    *dh_config = dh->config;
    return ALGO_DH_RET_SUCCESS;
}

ALGO_DH_RET IaaDh_SetHandleId(DH_HANDLE handle, int id)
{
    struct dh_object *dh  = handle;
    ALGO_DH_RET       ret = check_handle(dh, "SetHandleId", 0);

    if (ret)
        return ret;
    if (id < 0 || id > DH_MAX_ID)
    {
        ALGO_WRN("[DH] [SetHandleId] Warning! The dh handle id is not in 0 to %d.", DH_MAX_ID);
        id = id < 0 ? 0 : DH_MAX_ID;
    }
    dh->id = id;
    ALGO_MSG("[DH] [SetHandleId] Set the dh handle id as %d.", id);
    return ALGO_DH_RET_SUCCESS;
}

ALGO_DH_RET IaaDh_GetAPIVersion(unsigned short *major, unsigned short *minor)
{
    static const char version[] = DH_API_VERSION;

    if (!major || !minor)
        return ALGO_DH_RET_FAILED;
    *major = version[0] - '0';
    *minor = version[1] - '0';
    ALGO_MSG("DH_API_VERSION: %d.%d", *major, *minor);
    return ALGO_DH_RET_SUCCESS;
}

static void close_dump(struct dh_object *dh)
{
    audio_dump_close(&dh->dump_in);
    audio_dump_close(&dh->dump_out);
    dh->dump = 0;
}

static int update_dump(struct dh_object *dh)
{
    int  dump = audio_dump_level("AUDIO_DH_DUMP") == 1;
    char directory[64], name[40];

    if (dump == dh->dump)
        return 0;
    close_dump(dh);
    if (!dump)
        return 0;
    if (audio_dump_directory(directory, sizeof(directory)))
        return -1;
    snprintf(name, sizeof(name), "Audio_DH_input_data_%d.pcm", dh->id);
    dh->dump_in = audio_dump_open(directory, name, "wb");
    snprintf(name, sizeof(name), "Audio_DH_output_data_%d.pcm", dh->id);
    dh->dump_out = audio_dump_open(directory, name, "wb");
    if (!dh->dump_in || !dh->dump_out)
    {
        close_dump(dh);
        return -1;
    }
    dh->dump = 1;
    return 0;
}

static int write_dump(const struct dh_object *dh, const short *audio, FILE *file)
{
    size_t samples = DH_FRAME * dh->init.channel;

    return !dh->dump || fwrite(audio, sizeof(*audio), samples, file) == samples ? 0 : -1;
}

static void apply_window(float *samples)
{
    int i;

    for (i = 0; i < DH_FRAME; i++)
    {
        samples[i] *= audio_window[i];
        samples[DH_FRAME + i] *= audio_window[DH_FRAME - i];
    }
}

static void read_channel(struct dh_object *dh, unsigned int channel, const short *audio)
{
    float *history  = dh->history[channel];
    float *spectrum = dh->spectrum[channel];
    int    i;

    memcpy(history, history + DH_FRAME, DH_FRAME * sizeof(float));
    for (i = 0; i < DH_FRAME; i++)
        history[DH_FRAME + i] = audio[i * dh->init.channel + channel];
    memcpy(spectrum, history, DH_WINDOW * sizeof(float));
    apply_window(spectrum);
    audio_fft_forward(&dh->fft, spectrum);
}

static void write_channel(struct dh_object *dh, unsigned int channel, short *audio)
{
    float *samples = dh->spectrum[channel];
    float *overlap = dh->overlap[channel];
    int    i;

    audio_fft_inverse(&dh->fft, samples);
    apply_window(samples);
    for (i = 0; i < DH_FRAME; i++)
        audio[i * dh->init.channel + channel] = audio_to_sample(overlap[i] + samples[i]);
    memcpy(overlap, samples + DH_FRAME, DH_FRAME * sizeof(float));
}

ALGO_DH_RET IaaDh_Run(DH_HANDLE handle, unsigned char *lower_vol, short *pss_audio_in)
{
    struct dh_object *dh  = handle;
    ALGO_DH_RET       ret = check_handle(dh, "Run", 1);
    unsigned int      channel, events = 0;
    int               howling = 0;

    if (ret)
        return ret;
    if (!lower_vol || !pss_audio_in)
    {
        DH_LOG("Run", "The volume or audio pointer is NULL");
        return ALGO_DH_RET_FAILED;
    }
    if (update_dump(dh) || write_dump(dh, pss_audio_in, dh->dump_in))
    {
        DH_LOG("Run", "Fail! Debug dump error.");
        return ALGO_DH_RET_API_CONFLICT;
    }
    for (channel = 0; channel < dh->init.channel; channel++)
    {
        read_channel(dh, channel, pss_audio_in);
        if (dh->config.dh_enable)
        {
            events |= 1u << dh_detect(&dh->detector[channel], &dh->config, dh->spectrum[channel]);
            howling |= dh->detector[channel].howling;
            dh_suppress(&dh->detector[channel], dh->spectrum[channel]);
        }
        write_channel(dh, channel, pss_audio_in);
    }
    if (events & 1u << DH_EVENT_HOWLING)
        *lower_vol = DH_EVENT_HOWLING;
    else
        *lower_vol = events & 1u << DH_EVENT_CLEAR && !howling ? DH_EVENT_CLEAR : DH_EVENT_NONE;
    if (write_dump(dh, pss_audio_in, dh->dump_out))
    {
        DH_LOG("Run", "Fail! Debug dump write error.");
        return ALGO_DH_RET_API_CONFLICT;
    }
    return ALGO_DH_RET_SUCCESS;
}

ALGO_DH_RET IaaDh_Free(DH_HANDLE handle)
{
    struct dh_object *dh  = handle;
    ALGO_DH_RET       ret = check_handle(dh, "Free", 0);

    if (ret)
        return ret;
    audio_fft_free(&dh->fft);
    close_dump(dh);
    return ALGO_DH_RET_SUCCESS;
}

unsigned int IaaDh_GetJsonFileSize(char *jsonfile)
{
    return audio_json_check_size("DH", jsonfile);
}

static ALGO_DH_RET read_json(void *target, char *buffer, const char *path, unsigned int size,
                             const struct audio_json_item *items, unsigned int count)
{
    if (!target || !buffer || !path)
    {
        ALGO_ERR("[DH] The structure, the json buffer or the path of the json file is NULL.");
        return ALGO_DH_RET_INVALID_HANDLE;
    }
    return audio_json_read("DH", buffer, path, size, items, count) ? ALGO_DH_RET_FAILED : ALGO_DH_RET_SUCCESS;
}

ALGO_DH_RET IaaDh_InitReadFromJson(AudioDhInit *dh_init, char *jsonBuffer, char *jsonfile, unsigned int buffSize)
{
    const struct audio_json_item items[] = {
        {"dh_init_point_number", AUDIO_JSON_UINT, &dh_init->point_number, 1},
        {"dh_init_channel", AUDIO_JSON_UINT, &dh_init->channel, 1},
        {"dh_init_sample_rate", AUDIO_JSON_UINT, &dh_init->sample_rate, 1},
    };

    return read_json(dh_init, jsonBuffer, jsonfile, buffSize, items, AUDIO_JSON_COUNT(items));
}

ALGO_DH_RET IaaDh_ConfigReadFromJson(AudioDhConfig *dh_config, char *jsonBuffer, char *jsonfile, unsigned int buffSize)
{
    const struct audio_json_item items[] = {
        {"dh_config_dh_enable", AUDIO_JSON_UINT, &dh_config->dh_enable, 1},
        {"dh_config_lower_freq", AUDIO_JSON_UINT, &dh_config->lower_freq, 1},
        {"dh_config_PTPR_thres", AUDIO_JSON_INT, &dh_config->PTPR_thres, 1},
        {"dh_config_PAPR_thres", AUDIO_JSON_INT, &dh_config->PAPR_thres, 1},
        {"dh_config_PHPR_thres", AUDIO_JSON_INT, &dh_config->PHPR_thres, 1},
        {"dh_config_suppression_thres", AUDIO_JSON_INT, &dh_config->suppression_thres, 1},
        {"dh_config_supbins", AUDIO_JSON_INT, &dh_config->supbins, 1},
        {"dh_config_excess_supbins_time", AUDIO_JSON_INT, &dh_config->excess_supbins_time, 1},
        {"dh_config_within_supbins_time", AUDIO_JSON_INT, &dh_config->within_supbins_time, 1},
    };

    return read_json(dh_config, jsonBuffer, jsonfile, buffSize, items, AUDIO_JSON_COUNT(items));
}
