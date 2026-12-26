#include <string.h>

#include "audio_common.h"
#include "audio_json.h"
#include "src_internal.h"

#define SRC_VERSION_YEAR 0x2025
#define SRC_VERSION_DATE 0x0708
#define SRC_VERSION_TIME 0x0000

#define SRC_LINE_SIZE(up) ((SRC_POINT_MAX + SRC_TAPS_HIGH) * (up) + 1)

struct src_conversion
{
    uint8_t in_rate;
    uint8_t out_rate;
    uint8_t up;
    uint8_t down;
};

struct src_object
{
    int              down;
    int              up;
    SRCStructProcess config;
    int16_t *        in[SRC_CHANNEL_MAX];
    int16_t *        out[SRC_CHANNEL_MAX];
    struct src_filter filter;
    int              initialized;
    int              running;
    FILE *           dump_in[SRC_CHANNEL_MAX];
    FILE *           dump_out[SRC_CHANNEL_MAX];
    int              dump;
    uint32_t         reserved[3];
    int16_t          samples[];
};

static const struct src_conversion conversions[] = {
    [SRC_8k_to_16k] = {8, 16, 2, 1},  [SRC_8k_to_32k] = {8, 32, 4, 1},  [SRC_8k_to_48k] = {8, 48, 6, 1},
    [SRC_16k_to_8k] = {16, 8, 1, 2},  [SRC_16k_to_32k] = {16, 32, 2, 1}, [SRC_16k_to_48k] = {16, 48, 3, 1},
    [SRC_32k_to_8k] = {32, 8, 1, 4},  [SRC_32k_to_16k] = {32, 16, 1, 2}, [SRC_32k_to_48k] = {32, 48, 3, 2},
    [SRC_48k_to_8k] = {48, 8, 1, 6},  [SRC_48k_to_16k] = {48, 16, 1, 3}, [SRC_48k_to_32k] = {48, 32, 2, 3},
    [SRC_24k_to_8k] = {24, 8, 1, 3},  [SRC_24k_to_16k] = {24, 16, 2, 3}, [SRC_24k_to_32k] = {24, 32, 4, 3},
    [SRC_24k_to_48k] = {24, 48, 2, 1}, [SRC_8k_to_24k] = {8, 24, 3, 1},  [SRC_16k_to_24k] = {16, 24, 3, 2},
    [SRC_32k_to_24k] = {32, 24, 3, 4}, [SRC_48k_to_24k] = {48, 24, 1, 2},
};

static const struct src_conversion *find_conversion(unsigned int mode)
{
    if (mode < sizeof(conversions) / sizeof(conversions[0]))
        return &conversions[mode];
    ALGO_ERR("[SRC]Fail! Unsupported SRC mode");
    return NULL;
}

static ALGO_SRC_RET check_config(const SRCStructProcess *config)
{
    if (config->point_number > SRC_POINT_MAX)
    {
        ALGO_ERR("[SRC]Fail: Point_number is configuration error");
        return ALGO_SRC_RET_INVALID_POINT_NUMBER;
    }
    switch (config->WaveIn_srate)
    {
        case SRATE_8K:
        case SRATE_16K:
        case SRATE_24K:
        case SRATE_32K:
        case SRATE_48K:
            break;
        default:
            ALGO_ERR("[SRC]Fail: WaveIn_srate is configuration error");
            return ALGO_SRC_RET_INVALID_SAMPLE_RATE;
    }
    if (config->channel < 1 || config->channel > SRC_CHANNEL_MAX)
    {
        ALGO_ERR("[SRC]Fail: channel is configuration error");
        return ALGO_SRC_RET_INVALID_CHANNEL;
    }
    if (config->order != ORDER_LOW && config->order != ORDER_HIGH)
    {
        ALGO_ERR("[SRC]Fail: Filter order mode setting error!");
        return ALGO_SRC_RET_INVALID_MODE;
    }
    return ALGO_SRC_RET_SUCCESS;
}

static void close_dump(struct src_object *src)
{
    int i;

    for (i = 0; i < SRC_CHANNEL_MAX; i++)
    {
        audio_dump_close(&src->dump_in[i]);
        audio_dump_close(&src->dump_out[i]);
    }
}

static int update_dump(struct src_object *src)
{
    int          level = audio_dump_level("AUDIO_SRC_DUMP");
    char         directory[128], name[64];
    unsigned int i;

    if (level == src->dump)
        return 0;
    src->dump = level;
    if (level == 0)
    {
        close_dump(src);
        return 0;
    }
    if (level != 1)
    {
        ALGO_ERR("[DebugDumpDataInit]Dump SRC export error");
        return -1;
    }
    if (audio_dump_directory(directory, sizeof(directory)))
        return -1;
    for (i = 0; i < src->config.channel; i++)
    {
        snprintf(name, sizeof(name), "Audio_SRC_input_data_ch%u.pcm", i);
        src->dump_in[i] = audio_dump_open(directory, name, "wb");
        if (!src->dump_in[i])
        {
            ALGO_ERR("[SRC]Fail! the input file %u could not be open", i);
            return -1;
        }
    }
    for (i = 0; i < src->config.channel; i++)
    {
        snprintf(name, sizeof(name), "Audio_SRC_output_data_ch%u.pcm", i);
        src->dump_out[i] = audio_dump_open(directory, name, "wb");
        if (!src->dump_out[i])
        {
            ALGO_ERR("[SRC]Fail! the output file %u could not be open", i);
            return -1;
        }
    }
    return 0;
}

static void write_dump(struct src_object *src, FILE **files, int16_t **samples, int count)
{
    unsigned int i;

    for (i = 0; i < src->config.channel; i++)
        if (files[i])
            fwrite(samples[i], sizeof(int16_t), count, files[i]);
}

unsigned int IaaSrc_GetBufferSize(SrcConversionMode mode)
{
    const struct src_conversion *conversion = find_conversion(mode);

    if (!conversion)
        return 0;
    return sizeof(struct src_object)
           + SRC_CHANNEL_MAX
                 * ((SRC_POINT_MAX + SRC_POINT_MAX * conversion->up) * sizeof(int16_t)
                    + SRC_LINE_SIZE(conversion->up) * sizeof(float));
}

SRC_HANDLE IaaSrc_Init(char *workingBufferAddress, SRCStructProcess *src_struct)
{
    struct src_object *          src = (struct src_object *)workingBufferAddress;
    const struct src_conversion *conversion;
    int16_t *                    samples;
    float *                      line;
    int                          i;

    if (!src || !src_struct)
    {
        ALGO_ERR("[SRC]Fail: Initial Configuration Fail!!");
        return NULL;
    }
    conversion = find_conversion(src_struct->mode);
    if (!conversion)
        return NULL;
    if (!audio_check_ic())
    {
        ALGO_ERR("****************** Fail!! IC version check wrong, disable SRC Lib **********************");
        return NULL;
    }
    ALGO_MSG("[SRC]SRC IC check pass. ver.%04x.%04x.%04x", SRC_VERSION_YEAR, SRC_VERSION_DATE, SRC_VERSION_TIME);
    if (check_config(src_struct))
    {
        ALGO_ERR("[SRC]Fail: Initial Configuration Fail!!");
        return NULL;
    }

    memset(src, 0, IaaSrc_GetBufferSize(src_struct->mode));
    src->config = *src_struct;
    samples     = src->samples;
    for (i = 0; i < SRC_CHANNEL_MAX; i++)
    {
        src->in[i] = samples;
        samples += SRC_POINT_MAX;
        src->out[i] = samples;
        samples += SRC_POINT_MAX * conversion->up;
    }
    line = (float *)samples;
    for (i = 0; i < SRC_CHANNEL_MAX; i++)
    {
        src->filter.line[i] = line;
        line += SRC_LINE_SIZE(conversion->up);
    }
    ALGO_MSG("[SRC]Channel: %d", src->config.channel);
    ALGO_MSG("[SRC]Frame size: %d", src->config.point_number);

    if (conversion->in_rate != src_struct->WaveIn_srate)
    {
        ALGO_ERR("[SRC]Fail! Input/Output sample rate is not correct.");
        return NULL;
    }
    src->up          = conversion->up;
    src->down        = conversion->down;
    src->filter.taps = src_struct->order == ORDER_LOW ? SRC_TAPS_LOW : SRC_TAPS_HIGH;
    src->filter.coefficients =
        src_filter_coefficients(src_struct->order, src->up > src->down ? src->up : src->down);
    ALGO_MSG("Filter order: %s ", src_struct->order == ORDER_LOW ? "LOW" : "HIGH");
    ALGO_MSG("Sample rate conversion : %d-> %d kHz", conversion->in_rate, conversion->out_rate);
    if (update_dump(src))
        return NULL;
    src->initialized = 1;
    return src;
}

ALGO_SRC_RET IaaSrc_Run(SRC_HANDLE handle, short *audio_input, short *audio_output, int *output_size)
{
    struct src_object *src = handle;
    unsigned int       channels, points, i, k;
    int                made = 0;

    if (!src)
    {
        ALGO_ERR("[IaaSrc_Run]Fail! The src handle is NULL");
        return ALGO_SRC_RET_INVALID_HANDLE;
    }
    if (!audio_input || !audio_output || !output_size)
    {
        ALGO_ERR("[IaaSrc_Run]Fail! The audio_input, src_output or output_size is NULL");
        return ALGO_SRC_RET_INVALID_HANDLE;
    }
    if (!src->initialized)
    {
        ALGO_ERR("[IaaSrc_Run]Fail! Need init before IaaSrc_Run");
        return ALGO_SRC_RET_INVALID_CALLING;
    }
    if (src->running)
    {
        ALGO_ERR("[IaaSrc_Run]Fail! Other SRC function is running");
        return ALGO_SRC_RET_API_CONFLICT;
    }
    src->running = 1;
    if (update_dump(src))
    {
        src->running = 0;
        return ALGO_SRC_RET_INIT_ERROR;
    }

    channels = src->config.channel;
    points   = src->config.point_number;
    for (i = 0; i < channels; i++)
        for (k = 0; k < points; k++)
            src->in[i][k] = audio_input[k * channels + i];
    write_dump(src, src->dump_in, src->in, points);
    for (i = 0; i < channels; i++)
    {
        const int16_t *in = src->in[i];

        if (src->up > 1)
        {
            src_repeat(in, src->out[i], src->up, points);
            in = src->out[i];
        }
        made = src_filter(&src->filter, i, in, src->out[i], points * src->up, src->down);
    }
    for (i = 0; i < channels; i++)
        for (k = 0; k < (unsigned int)made; k++)
            audio_output[k * channels + i] = src->out[i][k];
    write_dump(src, src->dump_out, src->out, made);
    *output_size = made;
    src->running = 0;
    return ALGO_SRC_RET_SUCCESS;
}

ALGO_SRC_RET IaaSrc_Release(SRC_HANDLE handle)
{
    struct src_object *src = handle;

    if (!src)
    {
        ALGO_ERR("[IaaSrc_Release]Fail! The handle is NULL");
        return ALGO_SRC_RET_INVALID_HANDLE;
    }
    if (!src->initialized)
    {
        ALGO_ERR("[IaaSrc_Release]Fail! Need init before IaaSrc_Release");
        return ALGO_SRC_RET_INVALID_CALLING;
    }
    if (src->running)
    {
        ALGO_ERR("[IaaSrc_Release]Fail! Other SRC function is running");
        return ALGO_SRC_RET_API_CONFLICT;
    }
    close_dump(src);
    src->initialized = 0;
    return ALGO_SRC_RET_SUCCESS;
}

unsigned int IaaSrc_GetJsonFileSize(char *jsonfile)
{
    return audio_json_check_size("SRC", jsonfile);
}

ALGO_SRC_RET IaaSrc_StructReadFromJson(SRCStructProcess *src_struct, char *jsonBuffer, char *jsonfile,
                                       unsigned int buffSize)
{
    const struct audio_json_item items[] = {
        {"src_struct_WaveIn_srate", AUDIO_JSON_UINT, &src_struct->WaveIn_srate, 1},
        {"src_struct_mode", AUDIO_JSON_UINT, &src_struct->mode, 1},
        {"src_struct_order", AUDIO_JSON_UINT, &src_struct->order, 1},
        {"src_struct_channel", AUDIO_JSON_UINT, &src_struct->channel, 1},
        {"src_struct_point_number", AUDIO_JSON_UINT, &src_struct->point_number, 1},
    };

    if (!src_struct || !jsonBuffer || !jsonfile)
    {
        ALGO_ERR("[SRC]Fail! The structure, the json buffer or the path of the json file is NULL.");
        return ALGO_SRC_RET_INVALID_HANDLE;
    }
    if (audio_json_read("SRC", jsonBuffer, jsonfile, buffSize, items, AUDIO_JSON_COUNT(items)))
        return ALGO_SRC_RET_INVALID_JSONFILE;
    return ALGO_SRC_RET_SUCCESS;
}
