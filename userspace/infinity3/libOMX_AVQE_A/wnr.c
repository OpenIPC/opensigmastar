/* wind noise reduction: a high pass and a noise filter in the frequency domain */
#pragma GCC optimize("fp-contract=off")

#include <math.h>
#include <string.h>

#include "AudioWnrProcess.h"
#include "audio_common.h"
#include "audio_fix.h"

#define WNR_VERSION_YEAR 0x2016
#define WNR_VERSION_DATE 0x0621
#define WNR_VERSION_TIME 0x0000

#define CHANNELS   2
#define FFT_POINTS 512
#define BINS       (FFT_POINTS / 2 + 1)
#define NORM_SHIFT 10
#define GAIN_MAX   0x0fffffff

/* 16.16 numbers but for the gain of the high pass, which has 10 bits after the point */
struct wnr_spectrum
{
    int level[BINS];
    int highpass[BINS];
    int re[BINS];
    int im[BINS];
    int reserved;
};

struct wnr_filter
{
    unsigned int         fs;
    int                  reserved0;
    int                  fft_points;
    int                  bins;
    unsigned int         fc;
    int                  nf_degree;
    struct wnr_spectrum *spectrum;
    int                  highpass_on;
    int                  noise_filter_on;
    float                impulse[FFT_POINTS];
    float                response[FFT_POINTS];
    float                a1, a2, b0, b1, b2;
    float                response_re[BINS];
    float                response_im[BINS];
    float                magnitude[BINS];
    float                work[FFT_POINTS];
    int                  reserved1;
    int                  order[FFT_POINTS];
};

struct wnr_state
{
    unsigned int        points;
    unsigned int        channels;
    int                 beamforming;
    unsigned int        fs;
    int                 reserved0[2];
    int                 enabled;
    int                 eq_on;
    int                 bypass_right;
    int                 dump_on;
    int16_t             input[CHANNELS][FFT_POINTS];
    int                 order[FFT_POINTS / 2];
    float               data[CHANNELS][FFT_POINTS];
    float               work[FFT_POINTS];
    float               peak;
    int *               dump;
    struct wnr_filter   filter;
    struct wnr_spectrum spectrum;
    float               overlap[CHANNELS][FFT_POINTS / 2];
    float               eq[BINS];
};

static struct wnr_state *wnr;
static float             window[FFT_POINTS];

static void make_tables(void)
{
    int i;

    for (i = 0; i < FFT_POINTS; i++)
        window[i] = rint(1024e6 * sin(M_PI * i / FFT_POINTS)) / 1e6;
    fix_init();
}

static int size_of_value(int re, int im)
{
    int larger, shift, high_re, high_im, sum_re, sum_im;

    if (re < 0)
        re = -re;
    if (im < 0)
        im = -im;
    larger = re < im ? im : re;
    shift  = larger ? 15 - __builtin_clz(larger) : 15 - 32;
    if (shift < 0)
    {
        re <<= -shift;
        im <<= -shift;
    }
    else
    {
        re >>= shift;
        im >>= shift;
    }
    high_re = re >> 8;
    high_im = im >> 8;
    sum_re  = high_re * high_re + ((re & 255) * high_re >> 7);
    sum_im  = high_im * high_im + ((im & 255) * high_im >> 7);
    if (sum_im < 0)
        sum_im = 0;
    if (sum_re >= 0)
        sum_im += sum_re;
    return shift < 0 ? fix_root(sum_im) >> -shift : fix_root(sum_im) << shift;
}

static int value_level(int size)
{
    if (size < 0 || size >= 1 << 22)
        return GAIN_MAX;
    return size * (65536 / FFT_POINTS);
}

static int absolute(int value)
{
    return value < 0 ? -(unsigned int)value : value;
}

static int filter_init(struct wnr_filter *filter, struct wnr_spectrum *spectrum, unsigned int fs, unsigned int fc, int nf_degree)
{
    const double root_half = 0.70710676908493042;
    const double root_two  = 1.4142135381698608;
    float        first = 0, second = 0;
    float        warped, norm;
    double       square;
    int          i;

    memset(filter, 0, sizeof(*filter));
    filter->fs              = fs;
    filter->fft_points      = FFT_POINTS;
    filter->bins            = BINS;
    filter->fc              = fc;
    filter->nf_degree       = nf_degree;
    filter->spectrum        = spectrum;
    filter->highpass_on     = 1;
    filter->noise_filter_on = 1;
    filter->impulse[0]      = 1;

    warped     = tan((float)(uint16_t)fc * M_PI / (float)(uint16_t)fs);
    square     = (double)warped * warped;
    norm       = 1.0 / (warped + square * root_half + root_half);
    filter->b0 = norm * 0.70710677f;
    filter->b1 = norm * -1.4142135f;
    filter->b2 = norm * 0.70710677f;
    filter->a1 = (square - 1.0) * root_two * norm;
    filter->a2 = norm * (square * root_half - warped + root_half);

    for (i = 0; i < FFT_POINTS; i++)
    {
        float value = filter->impulse[i] - filter->a1 * first - filter->a2 * second;

        filter->response[i] = filter->b2 * second + filter->b1 * first + filter->b0 * value;
        second              = first;
        first               = value;
    }
    audio_rdft(FFT_POINTS, 1, filter->response, filter->order, filter->work);

    filter->response_re[0] = filter->response[0];
    filter->response_im[0] = 0;
    for (i = 1; i < BINS - 1; i++)
    {
        filter->response_re[i] = filter->response[2 * i];
        filter->response_im[i] = filter->response[2 * i + 1];
    }
    /* SigmaStar's loop above runs one bin too far, so the last bin gets the coefficients behind the array */
    filter->response_re[BINS - 1] = filter->a1;
    filter->response_im[BINS - 1] = filter->a2;

    filter->magnitude[0] = absolute(filter->response_re[0]);
    for (i = 1; i < BINS; i++)
    {
        double re = filter->response_re[i];
        double im = filter->response_im[i];

        filter->magnitude[i] = sqrt(re * re + im * im);
    }
    for (i = 0; i < BINS; i++)
        spectrum->highpass[i] = (int16_t)(int)roundf(filter->magnitude[i] * (1 << NORM_SHIFT));
    return 0;
}

static int filter_run(struct wnr_filter *filter, float *data)
{
    struct wnr_spectrum *spectrum = filter->spectrum;
    int                  i;

    if (!filter->highpass_on && !filter->noise_filter_on)
        return 0;

    spectrum->re[0]        = data[0];
    spectrum->im[0]        = 0;
    spectrum->re[BINS - 1] = data[1];
    spectrum->im[BINS - 1] = 0;
    for (i = 1; i < BINS - 1; i++)
    {
        spectrum->re[i] = data[2 * i];
        spectrum->im[i] = data[2 * i + 1];
    }
    spectrum->level[0]        = value_level(absolute(spectrum->re[0]) + 1);
    spectrum->level[BINS - 1] = value_level(absolute(spectrum->re[BINS - 1]) + 1);
    for (i = 1; i < BINS - 1; i++)
        spectrum->level[i] = value_level(size_of_value(spectrum->re[i], spectrum->im[i]) + 1);

    for (i = 0; i < BINS; i++)
    {
        int gain;

        if (!filter->noise_filter_on)
        {
            gain = spectrum->highpass[i] << (16 - NORM_SHIFT);
        }
        else if (filter->noise_filter_on == 1)
        {
            gain = spectrum->level[i];
            if (filter->highpass_on == 1)
                gain = fix_multiply(spectrum->highpass[i] << (16 - NORM_SHIFT), gain);
            gain = fix_multiply(gain, fix_inverse(filter->nf_degree * 65536 + gain + 1));
        }
        else
        {
            break;
        }
        spectrum->re[i] = fix_multiply(spectrum->re[i], gain);
        spectrum->im[i] = fix_multiply(spectrum->im[i], gain);
    }

    data[0] = spectrum->re[0];
    data[1] = spectrum->re[BINS - 1];
    for (i = 1; i < BINS - 1; i++)
    {
        data[2 * i]     = spectrum->re[i];
        data[2 * i + 1] = spectrum->im[i];
    }
    return 0;
}

/* the gain loses its fraction before it is used, as in SigmaStar's library */
static float eq_value(float gain, float value)
{
    return fix_multiply(gain * (1.0f / 4096), value);
}

static void eq_run(const float *gains, float *data)
{
    int i;

    data[0] = eq_value(gains[0], data[0]);
    data[1] = eq_value(gains[BINS - 1], data[1]);
    for (i = 1; i < BINS - 1; i++)
    {
        data[2 * i]     = eq_value(gains[i], data[2 * i]);
        data[2 * i + 1] = eq_value(gains[i], data[2 * i + 1]);
    }
}

unsigned int IaaWnr_GetBufferSize(void)
{
    ALGO_MSG("Working buffer size: %d bytes", sizeof(struct wnr_state));
    return sizeof(struct wnr_state);
}

int IaaWnr_Init(char *workingBufferAddress, WnrParams *params)
{
    int i;

    ALGO_MSG("IC check pass. ver.%x.%x.%x", WNR_VERSION_YEAR, WNR_VERSION_DATE, WNR_VERSION_TIME);
    make_tables();
    wnr = (struct wnr_state *)workingBufferAddress;
    memset(wnr, 0, sizeof(*wnr));
    wnr->points      = params->point_number;
    wnr->channels    = params->channel;
    wnr->beamforming = params->channel == 1 ? 0 : params->beamforming_en;
    wnr->fs          = params->fs;
    wnr->enabled     = 1;
    audio_rdft(FFT_POINTS, 1, wnr->data[0], wnr->order, wnr->work);
    filter_init(&wnr->filter, &wnr->spectrum, params->fs, params->fc, params->nf_degree);
    for (i = 0; i < BINS; i++)
        wnr->eq[i] = 4096;
    return 0;
}

static void take_input(const short *samples, unsigned int kept)
{
    unsigned int i, channel;

    for (channel = 0; channel < wnr->channels && channel < CHANNELS; channel++)
    {
        int16_t *input = wnr->input[channel];

        memmove(input, input + kept, kept * sizeof(*input));
        for (i = kept; i < FFT_POINTS; i++)
            input[i] = samples[(i - kept) * wnr->channels + channel];
    }
}

static void window_input(unsigned int channel, float scale)
{
    int i;

    for (i = 0; i < FFT_POINTS; i++)
        wnr->data[channel][i] = wnr->data[channel][i] * window[i] / scale;
}

int IaaWnr_Run(short *samples)
{
    unsigned int channels, channel, kept, i;
    float        scale = 1 << NORM_SHIFT;

    if (!wnr)
        return 0;
    kept = FFT_POINTS - wnr->points;
    take_input(samples, kept);
    if (!wnr->enabled)
        return 0;

    channels = wnr->channels;
    if (wnr->beamforming == 1)
    {
        for (i = 0; i < FFT_POINTS; i++)
            wnr->data[0][i] = (float)wnr->input[0][i] + (float)wnr->input[1][i];
        if (channels == 2)
            scale = 2 << NORM_SHIFT;
        channels = 1;
    }
    else
    {
        for (channel = 0; channel < channels && channel < CHANNELS; channel++)
            for (i = 0; i < FFT_POINTS; i++)
                wnr->data[channel][i] = wnr->input[channel][i];
        if (wnr->bypass_right == 1)
            channels = 1;
    }
    for (channel = 0; channel < channels; channel++)
        window_input(channel, scale);

    for (channel = 0; channel < channels; channel++)
    {
        float *data    = wnr->data[channel];
        float *overlap = wnr->overlap[channel];
        short *output  = samples + channel;

        wnr->peak = 0;
        for (i = 0; i < FFT_POINTS; i++)
            if (fabsf(data[i]) > wnr->peak)
                wnr->peak = fabsf(data[i]);
        audio_rdft(FFT_POINTS, 1, data, wnr->order, wnr->work);
        if (wnr->eq_on)
            eq_run(wnr->eq, data);
        filter_run(&wnr->filter, data);
        if (wnr->dump_on)
            memcpy(wnr->dump + channel * BINS, wnr->spectrum.level, sizeof(wnr->spectrum.level));
        if (wnr->eq_on)
            eq_run(wnr->eq, data);
        audio_rdft(FFT_POINTS, -1, data, wnr->order, wnr->work);
        for (i = 0; i < FFT_POINTS; i++)
            data[i] = data[i] * window[i] * (1.0f / 1024);

        for (i = 0; i < kept; i++)
            output[i * wnr->channels] = audio_clip(data[i] + overlap[i]);
        for (; i < wnr->points; i++)
            output[i * wnr->channels] = audio_clip(data[i]);
        for (i = 0; i < kept; i++)
            overlap[i] = data[wnr->points + i];
    }

    if (!wnr->bypass_right && wnr->channels > 1 && wnr->beamforming == 1)
        for (i = 0; i < wnr->points; i++)
            samples[2 * i + 1] = samples[2 * i];
    return 0;
}

void IaaWnr_SetWnrEnable(int enable)
{
    if (!wnr)
        return;
    if (!wnr->enabled && enable)
        memset(wnr->overlap, 0, sizeof(wnr->overlap));
    wnr->enabled = enable;
}

void IaaWnr_SetHpfEnable(int enable)
{
    if (!wnr)
        return;
    if (!wnr->enabled && enable)
        ALGO_ERR("Could not enable HPF without enabling WNR, Please check IaaWnr_SetWnrEnable");
    else
        wnr->filter.highpass_on = enable;
}

void IaaWnr_SetNoiseFilterEnable(int enable)
{
    if (!wnr)
        return;
    if (!wnr->enabled && enable)
        ALGO_ERR("Could not enable NoiseFilter without enabling WNR, Please check IaaWnr_SetWnrEnable");
    else
        wnr->filter.noise_filter_on = enable;
}

int IaaWnr_SetEqEnable(int enable, short *table)
{
    int i;

    if (!wnr)
        return -1;
    if (!wnr->enabled)
    {
        if (enable)
            ALGO_ERR("Could not enable EQ without enabling WNR, Please check IaaWnr_SetWnrEnable");
        else
            wnr->eq_on = 0;
        return 0;
    }
    wnr->eq_on = enable;
    if (enable && !table)
    {
        ALGO_ERR("EQ table pointer cannot be NULL");
        return -1;
    }
    if (enable)
        for (i = 0; i < BINS; i++)
            wnr->eq[i] = audio_clip(table[i] * 16);
    return 0;
}

void IaaWnr_SetBypassRightChannelEnable(int enable)
{
    if (wnr)
        wnr->bypass_right = enable;
}

/* buffer: 257 values for each channel */
void IaaWnr_SetDumpFftEnable(int enable, int *buffer)
{
    if (!wnr)
        return;
    if (!wnr->enabled)
    {
        if (enable)
            ALGO_ERR("Could not dump fft output without enabling WNR, Please check IaaWnr_SetWnrEnable ");
        else
            wnr->dump_on = 0;
        return;
    }
    wnr->dump_on = enable;
    if (enable)
        wnr->dump = buffer;
}

int IaaWnr_Release(void)
{
    return 0;
}
