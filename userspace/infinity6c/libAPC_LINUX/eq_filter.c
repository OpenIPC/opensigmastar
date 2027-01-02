#include <math.h>
#include <string.h>

#include "audio_neon.h"
#include "eq_internal.h"

#define EQ_DB_MAX     20
#define EQ_DB_MIN     -100
#define LOG2_PER_DB   0.16611296f
#define LN_2          0.6931471805599453
#define LN_10         2.302585092994046
#define EQ_GAIN_UNIT  256.0f
#define FROM_Q8       0.00390625f
#define BIN_SCALE     2.3842586e-07f
#define RESPONSE_STEP 0.006135923f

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
    if (!config->user_mode)
    {
        audio_fill(eq->gain, _EQ_BAND_NUM, EQ_GAIN_UNIT);
        return ALGO_EQ_RET_SUCCESS;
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
        gain[i] = (int)((float)exp((double)((float)db * LOG2_PER_DB) * LN_2) * 256.0f);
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
    float up   = gain * slope;
    float down = slope / gain;

    filter->b[0] = up + 1.0f;
    filter->b[1] = cosine2;
    filter->b[2] = 1.0f - up;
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
    double plus  = gain + 1.0f;
    double minus = gain - 1.0f;
    double back  = 1.0f - gain;
    double level = gain;
    double root  = ((double)slope + (double)slope) * sqrt(level);
    double turn  = plus * cosine;
    double upper = plus + (high ? minus : back) * cosine;
    double lower = plus + (high ? back : minus) * cosine;

    filter->b[0] = (float)((upper + root) * level);
    filter->b[2] = (float)((upper - root) * level);
    filter->a[0] = (float)(root + lower);
    filter->a[2] = (float)(lower - root);
    if (high)
    {
        filter->b[1] = (float)((double)(gain * -2.0f) * (minus + turn));
        filter->a[1] = (float)((minus - turn) + (minus - turn));
    }
    else
    {
        filter->b[1] = (float)((double)(gain + gain) * (minus - turn));
        filter->a[1] = (float)((minus + turn) * -2.0);
    }
}

ALGO_EQ_RET eq_design(struct eq_state *eq, int number, const AudioFilterConfig *config)
{
    int               high = config->type == EQ_HIGH_PASS_FILTER;
    struct eq_filter *filter;
    double            angle;
    double            cosine;
    float             q;
    float             gain;
    float             slope;

    if (config->f0 > eq->sample_rate / 2)
    {
        ALGO_ERR("[FilterDesignConfigCheck]Fail! Filter frequency %d exceed Nyquist frequency %d.", config->f0,
                 eq->sample_rate / 2);
        return ALGO_EQ_RET_FAILED;
    }
#ifdef CHIP_IFORD
    if (config->f0 < 0 || config->q_factor < 1)
    {
        ALGO_ERR("[FilterDesignConfigCheck]Fail! Filter frequency %d or Q factor %d is invalid.", config->f0,
                 config->q_factor);
        return ALGO_EQ_RET_FAILED;
    }
#endif
    if (number < 1 || number > EQ_FILTERS)
    {
        ALGO_ERR("[FilterGeneratr]Fail! Filter number %d exceed %d.", number, EQ_FILTERS);
        return ALGO_EQ_RET_FAILED;
    }
    if (config->type != EQ_NOTCH_FILTER && !high && config->type != EQ_LOW_PASS_FILTER)
    {
        ALGO_ERR("[FilterGeneratr]Fail! Filter type set error.");
        return ALGO_EQ_RET_FAILED;
    }
    filter = &eq->filter[number - 1];
    q      = config->q_factor;
    gain   = (float)exp((double)((float)config->gain * 0.05f) * 0.5 * LN_10);
    angle  = (double)(float)(((double)(float)config->f0 * 6.2831852) / (double)(float)eq->sample_rate);
    slope  = (float)(sin(angle) / (double)(q + q));
    cosine = cos(angle);
    if (config->type == EQ_NOTCH_FILTER)
        design_notch(filter, slope, (float)(cosine * -2.0), gain);
    else if (config->gain == 0)
        design_pass(filter, slope, cosine, high);
    else
        design_shelf(filter, slope, cosine, gain, high);
    filter->enable = 1;
    ALGO_MSG("[FilterDesign] Filter %d set successfully.", number);
    return ALGO_EQ_RET_SUCCESS;
}

static void run_filter(struct eq_filter *filter, unsigned int channels, short *audio)
{
    float scale = 1.0f / filter->a[0];
    float b0    = scale * filter->b[0];
    float b1    = scale * filter->b[1];
    float b2    = scale * filter->b[2];
    float a1    = scale * filter->a[1];
    float a2    = scale * filter->a[2];
    int   i;

    for (i = 0; i < EQ_POINTS; i++, audio += channels)
    {
        float *delay = filter->delay;
        float  next  = (float)*audio - (a2 * delay[1] + a1 * delay[0]);

        *audio   = (short)(int)((b2 * delay[1] + b1 * delay[0]) + b0 * next);
        delay[1] = delay[0];
        delay[0] = next;
    }
}

void eq_apply_filters(struct eq_state *eq, unsigned int channels, short *audio)
{
    int i;

    for (i = 0; i < EQ_FILTERS; i++)
        if (eq->filter[i].enable)
            run_filter(&eq->filter[i], channels, audio);
}

static float find_response(const struct eq_filter *filter, int point)
{
    const float *a      = filter->a;
    const float *b      = filter->b;
    double       angle  = (float)point * RESPONSE_STEP;
    float        cosine = (float)cos(angle);
    float        sine   = (float)sin(angle);
    float        a_imag = (a[1] + cosine * (a[2] + a[2])) * sine;
    float        b_imag = (b[1] + cosine * (b[2] + b[2])) * sine;
    float        cc     = cosine * cosine;
    float        ss     = sine * sine;
    float        b_real = ((cc * b[2] + b[1] * cosine) + b[0]) - ss * b[2];
    float        a_real = ((cc * a[2] + a[1] * cosine) + a[0]) - ss * a[2];
    float        power  = a_imag * a_imag + a_real * a_real;
    float        real   = (a_imag * b_imag + b_real * a_real) / power;
    float        imag   = (a_real * b_imag - b_real * a_imag) / power;

    return (float)(log10((double)(real * real + imag * imag)) * 10.0);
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
        float level = (float)sqrt((double)(real * real + imag * imag)) * BIN_SCALE;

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

    if (cutoff != AUDIO_HPF_FREQ_500)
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

    if (cutoff == AUDIO_HPF_FREQ_500)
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
            sum = sum + (float)in[count + i - k] * taps[count - 2 - k];
        samples[i] = audio_to_sample(sum + (float)samples[i] * taps[count - 1]);
    }
    return 0;
}
