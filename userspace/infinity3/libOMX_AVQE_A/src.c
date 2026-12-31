/* sampling rate conversion of 16-bit sound: repeats samples, then a symmetric filter of 51 taps */
#pragma GCC optimize("fp-contract=off")

#include <stdlib.h>
#include <string.h>

#include "AudioSRCProcess.h"
#include "audio_common.h"

#define SRC_VERSION_YEAR 0x2017
#define SRC_VERSION_DATE 0x0926
#define SRC_VERSION_TIME 0x0000

#define FILTER_TAPS   51
#define FILTER_HALF   (FILTER_TAPS / 2)
#define CHANNELS      2
#define POINTS_MAX    1032
#define INPUT_LIMIT   27000
#define PROFILE_FIELD 32

static const float filter_half[FILTER_HALF + 1] = {
    0.000178269373f, -4.49507424e-05f, -0.00128430245f, -0.00243949518f, -0.00102443574f, 0.00243908959f,
    0.0028069925f, -0.00227899174f, -0.00564315729f, 0.000396371499f, 0.00866169482f, 0.00387291936f,
    -0.0106811617f, -0.0108649908f, 0.0100387074f, 0.020346513f, -0.00466363365f, -0.0314445533f,
    -0.00813401677f, 0.0427401178f, 0.0331816114f, -0.0525279529f, -0.0863508731f, 0.0591840297f,
    0.312676817f, 0.44071877f,
};

static const float filter_third[FILTER_HALF + 1] = {
    6.19086277e-05f, -1.57503273e-05f, -0.000424608123f, -0.00126418716f, -0.00217663473f, -0.00230338098f,
    -0.000797286863f, 0.00224294839f, 0.00515357917f, 0.00528641697f, 0.000947095745f, -0.00645575812f,
    -0.0120265055f, -0.0100309933f, 0.00140702527f, 0.0168610755f, 0.0249788668f, 0.0154855205f,
    -0.0118030151f, -0.0424160808f, -0.0520497225f, -0.019931471f, 0.0565856248f, 0.155883402f,
    0.239893928f, 0.272816032f,
};

static const float filter_quarter[FILTER_HALF + 1] = {
    0.000175838126f, 0.000358075718f, 0.000504881027f, 0.000410102104f, -0.000108563647f, -0.00107673754f,
    -0.00222602789f, -0.00296743494f, -0.00255742646f, -0.000457565504f, 0.00322988443f, 0.00746700959f,
    0.0103568761f, 0.00971387792f, 0.00403680699f, -0.00644261204f, -0.0191066787f, -0.0291192047f,
    -0.0305793677f, -0.018431833f, 0.00947210472f, 0.0509472042f, 0.0993384793f, 0.144914776f,
    0.177463189f, 0.189268708f,
};

static const float filter_sixth[FILTER_HALF + 1] = {
    0.000135363385f, 0.000245064643f, 0.000397167023f, 0.00052263221f, 0.000538919994f, 0.000338696991f,
    -0.000191432977f, -0.00114091707f, -0.00253739837f, -0.00430764956f, -0.00624630321f, -0.00800212473f,
    -0.00909013208f, -0.00893412065f, -0.00693859113f, -0.00258258171f, 0.00447802292f, 0.0143172834f,
    0.0266736634f, 0.0409280993f, 0.0561353788f, 0.0711097792f, 0.0845560059f, 0.0952276662f,
    0.102089331f, 0.104456335f,
};

struct conversion
{
    int          in_rate;
    int          out_rate;
    int          up;
    int          down;
    const float *filter;
};

static const struct conversion conversions[] = {
    [SRC_8k_to_16k] = {8, 16, 2, 1, filter_half},   [SRC_8k_to_32k] = {8, 32, 4, 1, filter_quarter},
    [SRC_8k_to_48k] = {8, 48, 6, 1, filter_sixth},  [SRC_16k_to_8k] = {16, 8, 1, 2, filter_half},
    [SRC_16k_to_32k] = {16, 32, 2, 1, filter_half}, [SRC_16k_to_48k] = {16, 48, 3, 1, filter_third},
    [SRC_32k_to_8k] = {32, 8, 1, 4, filter_quarter}, [SRC_32k_to_16k] = {32, 16, 1, 2, filter_half},
    [SRC_32k_to_48k] = {32, 48, 3, 2, filter_third}, [SRC_48k_to_8k] = {48, 8, 1, 6, filter_sixth},
    [SRC_48k_to_16k] = {48, 16, 1, 3, filter_third}, [SRC_48k_to_32k] = {48, 32, 2, 3, filter_third},
};

struct src_object
{
    int              initialized;
    int              down;
    int              up;
    int              out_factor;
    SRCStructProcess config;
    int              reserved;
    int16_t *        in[CHANNELS];
    int16_t *        out[CHANNELS];
    float *          line[CHANNELS];
    int              position[CHANNELS];
    const float *    filter;
    int16_t          samples[];
};

static const struct audio_profile_desc profile_desc = {
    "algorithm/SRC",
    0x1000,
    {
        {PROFILE_STRING, "Init_Status", 0},
        {PROFILE_STRING, "Work_Buffer", PROFILE_FIELD},
        {PROFILE_STRING, "In_SampleRate", 2 * PROFILE_FIELD},
        {PROFILE_STRING, "Out_SampleRate", 3 * PROFILE_FIELD},
        {PROFILE_END},
    },
};

static struct audio_profile profile;
static int                  profile_ready;

unsigned int IaaSrc_GetBufferSize(SrcConversionMode mode)
{
    unsigned int size, up;

    if (mode >= sizeof(conversions) / sizeof(conversions[0]))
    {
        puts("Unsupported SRC mode\r");
        size = -7776;
    }
    else
    {
        up   = conversions[mode].up;
        size = sizeof(struct src_object)
               + CHANNELS * ((POINTS_MAX + up * POINTS_MAX) * sizeof(int16_t) + (up * POINTS_MAX + FILTER_TAPS) * sizeof(float));
    }
    printf("Working buffer size: %u bytes\n", size);
    return size;
}

static int open_profile(void)
{
    if (profile_ready)
        return 0;
    if (!audio_check_ic() || audio_profile_create(&profile, &profile_desc))
        return 1;
    profile_ready = 1;
    return 0;
}

SRC_HANDLE IaaSrc_Init(char *workingBufferAddress, SRCStructProcess *src_struct)
{
    struct src_object *      src = (struct src_object *)workingBufferAddress;
    const struct conversion *conversion;
    char *                   state;
    int                      i;

    if (!audio_check_ic())
    {
        puts("****************** Warning!! IC version check wrong, disable SRC Lib **********************");
        return NULL;
    }
    printf("SRC IC check pass. ver.%04x.%04x.%04x\n", SRC_VERSION_YEAR, SRC_VERSION_DATE, SRC_VERSION_TIME);

    src->initialized = 0;
    if (src_struct->mode >= sizeof(conversions) / sizeof(conversions[0]))
    {
        puts("Unsupported SRC mode");
        return NULL;
    }
    conversion      = &conversions[src_struct->mode];
    src->out_factor = conversion->up;
    src->config.WaveIn_srate = src_struct->WaveIn_srate;
    src->config.channel      = src_struct->channel;
    src->config.point_number = src_struct->point_number;
    if (src_struct->point_number > POINTS_MAX)
    {
        printf("Error! Frame size should be smaller than %d samples.\n", POINTS_MAX);
        return NULL;
    }
    printf("[SRC] Channel: %s\n", src_struct->channel == 1 ? "Mono" : "Stereo");

    src->in[0]   = src->samples;
    src->out[0]  = src->in[0] + POINTS_MAX;
    src->in[1]   = src->out[0] + conversion->up * POINTS_MAX;
    src->out[1]  = src->in[1] + POINTS_MAX;
    src->line[0] = (float *)(src->out[1] + conversion->up * POINTS_MAX);
    src->line[1] = src->line[0] + conversion->up * POINTS_MAX + FILTER_TAPS;
    memset(src->samples, 0, (char *)(src->line[1] + conversion->up * POINTS_MAX + FILTER_TAPS) - (char *)src->samples);

    if (src_struct->WaveIn_srate != conversion->in_rate)
    {
        puts("Error! Input/Output sample rate is not correct.");
        return NULL;
    }
    src->up     = conversion->up;
    src->down   = conversion->down;
    src->filter = conversion->filter;
    printf("Sample rate conversion : %d-> %d kHz\n", conversion->in_rate, conversion->out_rate);

    if (open_profile())
    {
        puts("Profile init failed.\r");
        return NULL;
    }
    state = profile.map;
    if (state)
    {
        strcpy(state, "Success\n");
        sprintf(state + PROFILE_FIELD, "%d bytes", IaaSrc_GetBufferSize(src_struct->mode));
        sprintf(state + 2 * PROFILE_FIELD, "%d kHz", conversion->in_rate);
        sprintf(state + 3 * PROFILE_FIELD, "%d kHz", conversion->out_rate);
    }
    src->initialized = 1;
    for (i = 0; i < CHANNELS; i++)
        src->position[i] = 0;
    return src;
}

static void repeat_samples(const int16_t *in, int16_t *out, int factor, int count)
{
    int i, k;

    for (i = 0; i < count; i++)
        for (k = 0; k < factor; k++)
            *out++ = in[i];
}

static int filter_samples(struct src_object *src, int channel, int16_t *in, int16_t *out, int count)
{
    const float *filter   = src->filter;
    float *      line     = src->line[channel];
    int          position = src->position[channel];
    int          made     = 0;
    int          i;

    for (i = 0; i < count; i++)
    {
        if (in[i] > INPUT_LIMIT)
            in[i] = INPUT_LIMIT;
        else if (in[i] < -INPUT_LIMIT)
            in[i] = -INPUT_LIMIT;
        line[FILTER_TAPS - 1 + i] = in[i];
    }
    for (; position < count; position += src->down)
    {
        const float *first = line + position;
        const float *last  = first + FILTER_TAPS - 1;
        float        sum   = 0;

        for (i = 0; i < FILTER_HALF; i++)
            sum += (first[i] + last[-i]) * filter[i];
        sum += filter[FILTER_HALF] * first[FILTER_HALF];
        out[made++] = (int)sum;
    }
    src->position[channel] = position - count;
    memmove(line, line + count, (FILTER_TAPS - 1) * sizeof(*line));
    return made;
}

int IaaSrc_Run(SRC_HANDLE handle, short *audio_input, short *audio_output, int point_number)
{
    struct src_object *src  = handle;
    int                made = 0;
    int                i;
    unsigned int       channel;

    if (!src->initialized)
    {
        puts("[SRC] Init Failed.\r");
        return -1;
    }
    if (point_number < 0 || point_number > POINTS_MAX)
    {
        printf("Error! Frame size should be smaller than %d samples.\n", POINTS_MAX);
        return -1;
    }
    if (src->config.point_number != point_number)
    {
        puts("[SRC] Warning :Frame size does not match.\r");
        printf("[SRC] Warning :Set Frame size to %d point.\r\n", point_number);
        src->config.point_number = point_number;
    }
    if (src->config.channel == 2)
    {
        for (i = 0; i < point_number; i++)
        {
            src->in[0][i] = audio_input[2 * i];
            src->in[1][i] = audio_input[2 * i + 1];
        }
    }
    else
    {
        memcpy(src->in[0], audio_input, point_number * sizeof(int16_t));
    }
    for (channel = 0; channel < src->config.channel; channel++)
    {
        int16_t *in    = src->in[channel];
        int      count = point_number;

        if (src->up > 1)
        {
            repeat_samples(in, src->out[channel], src->up, count);
            in = src->out[channel];
            count *= src->up;
        }
        made = filter_samples(src, channel, in, src->out[channel], count);
    }
    if (src->config.channel == 2)
    {
        for (i = 0; i < made; i++)
        {
            audio_output[2 * i]     = src->out[0][i];
            audio_output[2 * i + 1] = src->out[1][i];
        }
    }
    else
    {
        memcpy(audio_output, src->out[0], made * sizeof(int16_t));
    }
    return made;
}

int IaaSrc_Release(SRC_HANDLE handle)
{
    profile_ready = 0;
    audio_profile_destroy(&profile, &profile_desc);
    return 0;
}
