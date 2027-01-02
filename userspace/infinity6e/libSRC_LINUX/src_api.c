#include <string.h>

#include "audio_common.h"
#include "src_internal.h"

#ifndef SRC_VERSION_DATE
#define SRC_VERSION_DATE 0x1119
#endif

struct src_conversion
{
    uint8_t in_rate;
    uint8_t out_rate;
    uint8_t up;
    uint8_t down;
};

struct src_object
{
    int               initialized;
    int               down;
    int               up;
    unsigned int      channels;
    int               points;
    int16_t *         in[SRC_CHANNEL_MAX];
    int16_t *         out[SRC_CHANNEL_MAX];
    struct src_filter filter;
    uint32_t          reserved[4];
    int16_t           samples[];
};

static const struct src_conversion conversions[] = {
    [SRC_8k_to_16k] = {8, 16, 2, 1},  [SRC_8k_to_32k] = {8, 32, 4, 1},   [SRC_8k_to_48k] = {8, 48, 6, 1},
    [SRC_16k_to_8k] = {16, 8, 1, 2},  [SRC_16k_to_32k] = {16, 32, 2, 1}, [SRC_16k_to_48k] = {16, 48, 3, 1},
    [SRC_32k_to_8k] = {32, 8, 1, 4},  [SRC_32k_to_16k] = {32, 16, 1, 2}, [SRC_32k_to_48k] = {32, 48, 3, 2},
    [SRC_48k_to_8k] = {48, 8, 1, 6},  [SRC_48k_to_16k] = {48, 16, 1, 3}, [SRC_48k_to_32k] = {48, 32, 2, 3},
};

static const struct src_conversion *find_conversion(unsigned int mode)
{
    if (mode < sizeof(conversions) / sizeof(conversions[0]))
        return &conversions[mode];
    puts("Unsupported SRC mode\r");
    return NULL;
}

static int check_config(const SRCStructProcess *config)
{
    switch (config->point_number)
    {
        case 256:
        case 512:
        case 1024:
        case 1536:
        case 2880:
            break;
        default:
            ALGO_ERR("point_number is NULL");
            return -1;
    }
    switch (config->WaveIn_srate)
    {
        case SRATE_8K:
        case SRATE_16K:
        case SRATE_32K:
        case SRATE_48K:
            break;
        default:
            ALGO_ERR("WaveIn_srate is NULL");
            return -1;
    }
    if (config->channel < 1 || config->channel > SRC_CHANNEL_MAX)
    {
        ALGO_ERR("channel is NULL");
        return -1;
    }
    return 0;
}

unsigned int IaaSrc_GetBufferSize(SrcConversionMode mode)
{
    const struct src_conversion *conversion = find_conversion(mode);
    int                          up         = conversion ? conversion->up : -1;
    unsigned int                 size;

    size = sizeof(struct src_object)
           + SRC_CHANNEL_MAX
                 * (SRC_POINT_MAX * (up + 1) * (int)sizeof(int16_t)
                    + (SRC_POINT_MAX * up + SRC_TAPS + 1) * (int)sizeof(float));
    printf("Working buffer size: %u bytes\n", size);
    return size;
}

SRC_HANDLE IaaSrc_Init(char *workingBufferAddress, SRCStructProcess *src_struct)
{
    struct src_object *          src = (struct src_object *)workingBufferAddress;
    const struct src_conversion *conversion;
    int16_t *                    samples;
    float *                      line;
    int                          i;

    if (!audio_check_ic())
    {
        puts("****************** Warning!! IC version check wrong, disable SRC Lib **********************");
        return NULL;
    }
    printf("SRC IC check pass. ver.%04x.%04x.%04x\n", 0x2019, SRC_VERSION_DATE, 0);
    if (check_config(src_struct))
    {
        puts("[SRC]Init Fail!!");
        return NULL;
    }
    conversion = find_conversion(src_struct->mode);
    if (!conversion)
        return NULL;
    if (src_struct->point_number > SRC_POINT_MAX)
    {
        printf("Error! Frame size should be smaller than %d samples.\n", SRC_POINT_MAX);
        return NULL;
    }
    printf("[SRC] Channel: %s\n", src_struct->channel == 1 ? "Mono" : "Stereo");

    memset(src, 0,
           sizeof(*src)
               + SRC_CHANNEL_MAX
                     * (SRC_POINT_MAX * (conversion->up + 1) * sizeof(int16_t)
                        + (SRC_POINT_MAX * conversion->up + SRC_TAPS + 1) * sizeof(float)));
    samples = src->samples;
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
        line += SRC_POINT_MAX * conversion->up + SRC_TAPS + 1;
    }
    if (conversion->in_rate != src_struct->WaveIn_srate)
    {
        puts("Error! Input/Output sample rate is not correct.");
        return NULL;
    }
    src->channels            = src_struct->channel;
    src->points              = src_struct->point_number;
    src->up                  = conversion->up;
    src->down                = conversion->down;
    src->filter.coefficients = src_filter_coefficients(src->up > src->down ? src->up : src->down);
    printf("Sample rate conversion : %d-> %d kHz\n", conversion->in_rate, conversion->out_rate);
    src->initialized = 1;
    return src;
}

int IaaSrc_Run(SRC_HANDLE handle, short *audioInput, short *audioOutput, int point_number)
{
    struct src_object *src  = handle;
    int                made = 0;
    unsigned int       c;
    int                i, k;

    if (!src || !src->initialized)
    {
        puts("[SRC] Init Failed.\r");
        return -1;
    }
    if (!audioInput || !audioOutput || point_number < 0 || point_number > SRC_POINT_MAX)
    {
        printf("[SRC] Error! %d samples, at most %d.\n", point_number, SRC_POINT_MAX);
        return -1;
    }
    if (src->points != point_number)
    {
        puts("[SRC] Warning :Frame size does not match.\r");
        printf("[SRC] Warning :Set Frame size to %d point.\r\n", point_number);
        src->points = point_number;
    }
    for (c = 0; c < src->channels; c++)
        for (i = 0; i < point_number; i++)
            src->in[c][i] = audioInput[i * src->channels + c];
    for (c = 0; c < src->channels; c++)
    {
        const int16_t *in = src->in[c];

        if (src->up > 1)
        {
            int16_t *out = src->out[c];

            for (i = 0; i < point_number; i++)
                for (k = 0; k < src->up; k++)
                    *out++ = in[i];
            in = src->out[c];
        }
        made = src_filter(&src->filter, c, in, src->out[c], point_number * src->up, src->down);
    }
    for (c = 0; c < src->channels; c++)
        for (i = 0; i < made; i++)
            audioOutput[i * src->channels + c] = src->out[c][i];
    return made;
}

int IaaSrc_Release(SRC_HANDLE handle)
{
    return 0;
}
