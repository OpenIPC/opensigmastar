#pragma GCC optimize("fp-contract=off")

#include <math.h>
#include <string.h>

#include "audio_neon.h"
#include "eq_internal.h"

#define EQ_DB_MAX     20
#define EQ_DB_MIN     -100
#define LOG2_PER_DB   0.16611296f
#define LN_10         2.302585092994046
#define TWO_PI        6.2831852
#define EQ_GAIN_UNIT  256.0f
#define FROM_Q8       0.00390625f
#define BIN_SCALE     2.3842586e-07f
#define RESPONSE_STEP 0.006135923f
#define SAMPLE_SCALE  3.0517578e-05f
#define SAME          1e-15f

struct eq_levels
{
    float peak;
    int   peak_bin;
    float low_peak;
    float low_mean;
    float high_mean;
};

int eq_find_high_pass(int sample_rate, int cutoff, int16_t *table)
{
    static const int rates[EQ_RATES] = {8000, 16000, 32000, 48000};
    int              rate            = 0;
    int              i;

    while (rate < EQ_RATES && rates[rate] != sample_rate)
        rate++;
    if (rate == EQ_RATES || cutoff < 0 || cutoff >= EQ_CUTOFFS)
    {
        ALGO_ERR("[HPF]Fail! Unsupported hpf cutoff_frequency: %d", cutoff);
        return -1;
    }
    for (i = 0; i < _EQ_BAND_NUM; i++)
        table[i] = i < EQ_HIGH_PASS_BINS ? eq_high_pass_bins[rate][cutoff][i] : EQ_HIGH_PASS_UNIT;
    return 0;
}

void eq_init(struct eq_state *eq, int sample_rate)
{
    memset(eq, 0, sizeof(*eq));
    eq->sample_rate = sample_rate;
    audio_fill(eq->gain, _EQ_BAND_NUM, EQ_GAIN_UNIT);
}

ALGO_EQ_RET eq_configure(struct eq_state *eq, const AudioEqConfig *config)
{
    float gain[_EQ_BAND_NUM];
    int   i;

    if (config->eq_enable > 1)
    {
        ALGO_ERR("[EQ]Fail! Unsupported EQ Config eq_enable %d. [0 or 1]", config->eq_enable);
        return ALGO_EQ_RET_INVALID_ENABLE;
    }
    if (config->user_mode > 1)
    {
        ALGO_ERR("[EQ]Fail! Unsupported EQ Config user_mode %d. [0 or 1]", config->user_mode);
        return ALGO_EQ_RET_INVALID_MODE;
    }
    for (i = 0; i < _EQ_BAND_NUM; i++)
    {
        int db = config->eq_gain_db[i];

        if (db > EQ_DB_MAX)
        {
            ALGO_ERR("[%s]Fail! EQ setting could not be bigger than 20dB. %d", "EQ_Config", db);
            return ALGO_EQ_RET_INVALID_TABLE;
        }
        if (db < EQ_DB_MIN)
        {
            ALGO_ERR("[%s]Fail! EQ setting could not be smaller than -100dB. %d", "EQ_Config", db);
            return ALGO_EQ_RET_INVALID_TABLE;
        }
        gain[i] = (int)((float)exp2((double)((float)db * LOG2_PER_DB)) * EQ_GAIN_UNIT);
    }
    gain[_EQ_BAND_NUM - 1] = gain[_EQ_BAND_NUM - 2];
    memcpy(eq->gain, gain, sizeof(gain));
    return ALGO_EQ_RET_SUCCESS;
}

ALGO_EQ_RET eq_configure_high_pass(struct eq_state *eq, int cutoff)
{
    int16_t table[_EQ_BAND_NUM];
    int     i;

    if (eq_find_high_pass(eq->sample_rate, cutoff, table))
        return ALGO_HPF_RET_INVALID_TABLE;
    for (i = 0; i < _EQ_BAND_NUM; i++)
        eq->high_pass[i] = table[i];
    return ALGO_EQ_RET_SUCCESS;
}

static void design_notch(struct eq_filter *filter, float slope, float cosine2, float gain)
{
    float down = slope / gain;

    filter->b[0] = fmaf(gain, slope, 1.0f);
    filter->b[1] = cosine2;
    filter->b[2] = fmaf(-gain, slope, 1.0f);
    filter->a[0] = down + 1.0f;
    filter->a[1] = cosine2;
    filter->a[2] = 1.0f - down;
}

static void design_pass(struct eq_filter *filter, float slope, double cosine, int high)
{
    filter->b[1] = high ? (float)(-1.0 - cosine) : (float)(1.0 - cosine);
    filter->b[0] = high ? (float)(0.5 + cosine * 0.5) : (float)((1.0 - cosine) * 0.5);
    filter->b[2] = filter->b[0];
    filter->a[0] = slope + 1.0f;
    filter->a[1] = (float)(cosine * -2.0);
    filter->a[2] = 1.0f - slope;
}

static void design_shelf(struct eq_filter *filter, float slope, double cosine, float gain, int high)
{
    double level = gain;
    double root  = sqrt(level);
    double twice = (double)slope + (double)slope;
    double plus  = gain + 1.0f;
    double minus = gain - 1.0f;
    double back  = 1.0f - gain;
    double upper = fma(high ? minus : back, cosine, plus);
    double lower = fma(high ? back : minus, cosine, plus);
    double sum   = fma(plus, cosine, minus);
    double rest  = fma(-plus, cosine, minus);

    filter->b[0] = (float)(level * fma(root, twice, upper));
    filter->b[2] = (float)(level * fma(-root, twice, upper));
    filter->a[0] = (float)fma(root, twice, lower);
    filter->a[2] = (float)fma(-root, twice, lower);
    if (high)
    {
        filter->b[1] = (float)((double)(gain * -2.0f) * sum);
        filter->a[1] = (float)(rest + rest);
    }
    else
    {
        filter->b[1] = (float)((double)(gain + gain) * rest);
        filter->a[1] = (float)(sum * -2.0);
    }
}

static void normalize(struct eq_filter *filter)
{
    float scale = 1.0f / filter->a[0];
    int   i;

    if (fabsf(filter->b[0] - filter->a[0]) < SAME && fabsf(filter->b[1] - filter->a[1]) < SAME
        && fabsf(filter->b[2] - filter->a[2]) < SAME)
        filter->direct = 1;
    for (i = 0; i < 3; i++)
        filter->b[i] = filter->b[i] * scale;
    filter->a[1] = filter->a[1] * scale;
    filter->a[2] = filter->a[2] * scale;
}

int eq_check_filter(const struct eq_state *eq, const AudioFilterConfig *config)
{
    if (config->f0 > eq->sample_rate / 2)
        ALGO_ERR("[EQ_FilterDesignConfigCheck]Fail! Filter frequency %d exceed Nyquist frequency %d.", config->f0,
                 eq->sample_rate / 2);
    else if (config->f0 < 0)
        ALGO_ERR("[EQ_FilterDesignConfigCheck]Fail! Filter frequency cannot be negative %d", config->f0);
    else if (config->q_factor < 1)
        ALGO_ERR("[EQ_FilterDesignConfigCheck]Fail! Q factor can only be positive %d", config->q_factor);
    else if ((unsigned int)config->type > EQ_LOW_PASS_FILTER)
        ALGO_ERR("[EQ_FilterDesignConfigCheck]Fail! Filter can only be EQ_NOTCH_FILTER, EQ_HIGH_PASS_FILTER, "
                 "EQ_LOW_PASS_FILTER %d",
                 config->type);
    else
        return 0;
    return -1;
}

void eq_design(struct eq_state *eq, int number, const AudioFilterConfig *config)
{
    int               high   = config->type == EQ_HIGH_PASS_FILTER;
    struct eq_filter *filter = &eq->filter[number - 1];
    float             q      = config->q_factor;
    float             gain   = (float)exp((double)((float)config->gain * 0.05f) * 0.5 * LN_10);
    double            angle  = (double)(float)((double)(float)config->f0 * TWO_PI / (double)(float)eq->sample_rate);
    double            cosine = cos(angle);
    float             slope  = (float)(sin(angle) / (double)(q + q));

    if (config->type == EQ_NOTCH_FILTER)
        design_notch(filter, slope, (float)(cosine * -2.0), gain);
    else if (config->gain == 0)
        design_pass(filter, slope, cosine, high);
    else
        design_shelf(filter, slope, cosine, gain, high);
    normalize(filter);
    filter->enable = 1;
    ALGO_MSG("[FilterDesign] Filter %d set successfully.", number);
}

static void run_direct_filter(struct eq_filter *filter, float *samples)
{
    const float *a      = filter->a;
    const float *b      = filter->b;
    float *      input  = filter->input;
    float *      output = filter->output;
    int          i;

    for (i = 0; i < EQ_POINTS; i++)
    {
        float next = samples[i];
        float sum  = -(output[1] * a[2]);

        sum        = fmaf(b[2], input[1], sum);
        sum        = fmaf(b[1], input[0], sum);
        sum        = fmaf(-a[1], output[0], sum);
        samples[i] = fmaf(b[0], next, sum);
        input[1]   = input[0];
        input[0]   = next;
        output[1]  = output[0];
        output[0]  = samples[i];
    }
}

static void run_filter(struct eq_filter *filter, float *samples)
{
    const float *a     = filter->a;
    const float *b     = filter->b;
    float *      delay = filter->input;
    int          i;

    for (i = 0; i < EQ_POINTS; i++)
    {
        float next = fmaf(-a[2], delay[1], fmaf(-a[1], delay[0], samples[i]));

        samples[i] = fmaf(b[0], next, fmaf(b[1], delay[0], b[2] * delay[1]));
        delay[1]   = delay[0];
        delay[0]   = next;
    }
}

void eq_apply_filters(struct eq_state *eq, unsigned int channels, short *audio)
{
    float samples[EQ_POINTS];
    int   i;

    for (i = 0; i < EQ_POINTS; i++)
        samples[i] = (float)audio[i * channels] * SAMPLE_SCALE;
    for (i = 0; i < EQ_FILTERS; i++)
    {
        if (!eq->filter[i].enable)
            continue;
        if (eq->filter[i].direct)
            run_direct_filter(&eq->filter[i], samples);
        else
            run_filter(&eq->filter[i], samples);
    }
    for (i = 0; i < EQ_POINTS; i++)
    {
        float value = samples[i];

        if (value > 1.0f)
            value = 1.0f;
        else if (value < -1.0f)
            value = -1.0f;
        audio[i * channels] = (short)(int)(value * 32767.0f);
    }
}

static float find_response(const struct eq_filter *filter, int point)
{
    float a0     = filter->a[0];
    float a1     = a0 * filter->a[1];
    float a2     = a0 * filter->a[2];
    float b0     = a0 * filter->b[0];
    float b1     = a0 * filter->b[1];
    float b2     = a0 * filter->b[2];
    float cosine = cosf((float)point * RESPONSE_STEP);
    float sine   = sinf((float)point * RESPONSE_STEP);
    float square = cosine * cosine;
    float minus  = -(sine * sine);
    float a_imag = sine * fmaf(cosine, a2 + a2, a1);
    float b_imag = sine * fmaf(cosine, b2 + b2, b1);
    float a_real = fmaf(minus, a2, fmaf(square, a2, fmaf(a1, cosine, a0)));
    float b_real = fmaf(minus, b2, fmaf(square, b2, fmaf(b1, cosine, b0)));
    float power  = fmaf(a_real, a_real, a_imag * a_imag);
    float real   = fmaf(b_real, a_real, a_imag * b_imag) / power;
    float imag   = fmaf(a_real, b_imag, -(a_imag * b_real)) / power;

    return (float)(log10((double)fmaf(real, real, imag * imag)) * 10.0);
}

void eq_response(const struct eq_state *eq, float *response)
{
    int i;
    int point;

    memset(response, 0, EQ_RESPONSE * sizeof(*response));
    for (i = 0; i < EQ_FILTERS; i++)
    {
        if (!eq->filter[i].enable)
            continue;
        for (point = 0; point < EQ_RESPONSE; point++)
            response[point] += find_response(&eq->filter[i], point);
        ALGO_MSG("[Freqz] Get Filter %d frequency response successfully.", i + 1);
    }
}

static void multiply_bins(float *bins, const float *gain, float scale)
{
    const float32x4_t factor = vdupq_n_f32(scale);
    float             last   = gain[_EQ_BAND_NUM - 1] * scale;
    int               i;

    for (i = 0; i < EQ_POINTS; i += 4)
    {
        float32x4_t   value = vmulq_f32(vld1q_f32(gain + i), factor);
        float32x4x2_t bin   = vld2q_f32(bins + 2 * i);

        bin.val[0] = vmulq_f32(value, bin.val[0]);
        bin.val[1] = vmulq_f32(value, bin.val[1]);
        vst2q_f32(bins + 2 * i, bin);
    }
    bins[2 * EQ_POINTS]     = bins[2 * EQ_POINTS] * last;
    bins[2 * EQ_POINTS + 1] = bins[2 * EQ_POINTS + 1] * last;
}

void eq_apply_gain(const struct eq_state *eq, float *bins)
{
    multiply_bins(bins, eq->gain, FROM_Q8);
}

static void measure_levels(const float *bins, int first, struct eq_levels *levels)
{
    float low  = 0;
    float high = 0;
    int   i;

    levels->peak     = -200.0f;
    levels->low_peak = -200.0f;
    levels->peak_bin = 0;
    for (i = 0; i < EQ_POINTS; i++)
    {
        float real  = bins[2 * i];
        float imag  = bins[2 * i + 1];
        float level = sqrtf(fmaf(real, real, imag * imag)) * BIN_SCALE;

        level = (float)(log10((double)level) * 20.0);
        if (level < -120.0f)
            level = -120.0f;
        if (level > levels->peak)
        {
            levels->peak     = level;
            levels->peak_bin = i;
        }
        if (i >= first)
        {
            high += level;
            continue;
        }
        low += level;
        if (level > levels->low_peak)
            levels->low_peak = level;
    }
    levels->high_mean = high / (float)(_EQ_BAND_NUM - first);
    levels->low_mean  = low / (float)(first + 1);
}

static void adapt_high_pass(const struct eq_state *eq, const float *bins, int first, float *gain)
{
    struct eq_levels levels;
    int              i;

    measure_levels(bins, first, &levels);
    if (first < levels.peak_bin)
    {
        int open = levels.low_mean < -40.0f && levels.high_mean - levels.peak < -65.0f;

        for (i = 0; i < _EQ_BAND_NUM; i++)
            gain[i] = open || (i >= first && i < EQ_POINTS);
    }
    else if (levels.high_mean - levels.low_peak < -75.0f && levels.low_peak > -70.0f)
        audio_fill(gain, _EQ_BAND_NUM, 0.0f);
    else if (levels.high_mean - levels.low_peak < -80.0f && levels.low_mean > -30.0f)
        audio_fill(gain, _EQ_BAND_NUM, 0.01f);
    else
        for (i = 0; i < _EQ_BAND_NUM; i++)
            gain[i] = eq->high_pass[i] * FROM_Q8;
}

void eq_apply_high_pass(const struct eq_state *eq, int cutoff, float *bins)
{
    float gain[_EQ_BAND_NUM];
    int   first = 8;

    if (cutoff != EQ_CUTOFF_500)
    {
        multiply_bins(bins, eq->high_pass, FROM_Q8);
        return;
    }
    while (first < _EQ_BAND_NUM && eq->high_pass[first] == 0.0f)
        first++;
    adapt_high_pass(eq, bins, first, gain);
    multiply_bins(bins, gain, 1.0f);
}

int eq_run_high_pass(struct eq_line *line, int cutoff, int16_t *samples)
{
    const float *taps  = eq_fir_80;
    int          count = EQ_FIR_80_TAPS;
    int16_t *    in    = line->samples;
    int          i;
    int          k;

    if (cutoff == EQ_CUTOFF_500)
    {
        taps  = eq_fir_500;
        count = EQ_FIR_500_TAPS;
    }
    else if (cutoff != AUDIO_HPF_FREQ_80)
    {
        ALGO_ERR("[HPF_FiniteImpulseResponseFilter]Fail! The time domain HPF does not support this frequency.");
        return -1;
    }
    memmove(in, in + EQ_POINTS, count * sizeof(*in));
    memcpy(in + count, samples, EQ_POINTS * sizeof(*in));
    for (i = 0; i < EQ_POINTS; i++)
    {
        float sum = 0;

        for (k = 0; k < count - 1; k++)
            sum = fmaf((float)in[count + i - k], taps[count - 2 - k], sum);
        samples[i] = audio_to_sample(fmaf((float)samples[i], taps[count - 1], sum));
    }
    return 0;
}
