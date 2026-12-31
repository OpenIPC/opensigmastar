#include <math.h>
#include <string.h>

#include "bf_internal.h"
#include "nr_vector.h"

#ifdef BF_NO_VAD
#define POWER_MIN       1e-10f
#define GAIN_FIRST      0
#else
#define POWER_MIN       1e-6f
#define GAIN_FIRST      2
#endif
#define PRIOR_MIN       0.01584893
#define SPEECH_MIN      0.005f
#define ABSENCE_MAX     0.998f
#define GAIN_MIN        0.12589254f
#define MINIMA_PERIOD   14
#define LEVEL_BIAS      1.66
#define EXCESS_MAX      3.0f
#define LEVEL_MAX       1.67
#define SMOOTH          0.9
#define EULER           0.5772156649
#define EXPINT_STEPS    100
#define EXPINT_ACCURACY 1e-07

static const float narrow_filter[BF_TAPS]    = {0.25f, 0.5f, 0.25f, 0.0f};
static const float wide_filter[BF_WIDE_TAPS] = {
    0.000600459985f, 0.00237876456f, 0.00526657468f, 0.00915291347f, 0.0138884299f, 0.019291142f,  0.0251534283f,
    0.03125f,        0.0373465717f,  0.0432088561f,  0.0486115701f,  0.0533470884f, 0.0572334267f, 0.0601212345f,
    0.0618995391f,   0.0625f,        0.0618995391f,  0.0601212345f,  0.0572334267f, 0.0533470884f, 0.0486115701f,
    0.0432088561f,   0.0373465717f,  0.03125f,       0.0251534283f,  0.019291142f,  0.0138884299f, 0.00915291347f,
    0.00526657468f,  0.00237876456f, 0.000600459985f, 0.0f,
};

static float smooth(float value, float old, double keep)
{
    return (float)((double)value * (1 - keep) + (double)old * keep);
}

static void average_bins(struct bf_enhancer *e, const float *in, float *out)
{
    memset(e->padded, 0, sizeof(e->padded));
    memcpy(e->padded + BF_TAPS - 1, in, BF_BINS * sizeof(float));
    nr_convolve(e->padded, narrow_filter, BF_BINS, BF_TAPS, e->filtered);
    memcpy(out, e->filtered + BF_TAPS / 2, BF_BINS * sizeof(float));
}

static void average_wide(struct bf_enhancer *e, const float *in, float *out)
{
    memset(e->wide_padded, 0, sizeof(e->wide_padded));
    memcpy(e->wide_padded + BF_WIDE_TAPS - 1, in, BF_BINS * sizeof(float));
    nr_convolve(e->wide_padded, wide_filter, BF_BINS, BF_WIDE_TAPS, e->wide_filtered);
    memcpy(out, e->wide_filtered + BF_WIDE_TAPS / 2, BF_BINS * sizeof(float));
}

static void update_ratios(struct bf_enhancer *e)
{
    int i;

    for (i = 0; i < BF_BINS; i++)
    {
        float  noise     = e->noise[i] <= POWER_MIN ? POWER_MIN : e->noise[i];
        float  posterior = e->power[i] / noise;
        double excess    = posterior - 1.0f > 0.0f ? (double)(posterior - 1.0f) * (1 - 0.95) : 0.0;
        float  prior     = (float)((double)e->clean[i] * 0.95 + excess);

        if (!((double)prior > PRIOR_MIN))
            prior = (float)PRIOR_MIN;
        e->posterior[i] = posterior;
        e->prior[i]     = prior;
        e->ratio[i]     = posterior * prior / (prior + 1.0f);
    }
}

static void measure_level(struct bf_enhancer *e)
{
    int i;

    average_bins(e, e->power, e->smooth);
    for (i = 0; i < BF_BINS; i++)
        e->level[i] = smooth(e->smooth[i], e->level[i], SMOOTH);
    nr_minimum(e->level_min, e->level, e->level_min, BF_BINS);
    nr_minimum(e->level_next, e->level, e->level_next, BF_BINS);
}

static void measure_quiet(struct bf_enhancer *e)
{
    float quiet[BF_BINS];
    int   i;

    for (i = 0; i < BF_BINS; i++)
    {
        double low    = e->level_min[i];
        int    absent = (double)e->power[i] < low * 7.636 && !(low * 2.7722 <= (double)e->level[i]);

        e->absent[i] = absent;
        quiet[i]     = e->absent[i] * e->power[i];
    }
    average_bins(e, e->absent, e->absent_smooth);
    memcpy(e->quiet_last, e->quiet, sizeof(e->quiet_last));
    average_bins(e, quiet, e->quiet_sum);
    for (i = 0; i < BF_BINS; i++)
    {
        if (e->absent_smooth[i] > 0.0f)
            e->quiet_last[i] = e->quiet_sum[i] / e->absent_smooth[i];
        e->quiet[i] = smooth(e->quiet_last[i], e->quiet[i], SMOOTH);
    }
    nr_minimum(e->quiet_min, e->quiet, e->quiet_min, BF_BINS);
    nr_minimum(e->quiet_next, e->quiet, e->quiet_next, BF_BINS);
}

static void measure_presence(struct bf_enhancer *e)
{
    int i;

    memset(e->presence, 0, sizeof(e->presence));
    for (i = 0; i < BF_BINS; i++)
    {
        double low    = (double)e->level_min[i] <= 1e-10 ? 1e-10 : (double)e->level_min[i];
        float  excess = (float)((double)e->power[i] / LEVEL_BIAS / low);
        float  level  = (float)((double)e->level[i] / LEVEL_BIAS / low);

        e->excess[i] = excess;
        if (excess > 1.0f && excess < EXCESS_MAX && (double)level < LEVEL_MAX)
        {
            float absence = (EXCESS_MAX - excess) * 0.5f;
            float odds    = (e->prior[i] + 1.0f) * (absence / (1.0f - absence));

            e->presence[i] = (float)(1.0 / ((double)odds * exp((double)-e->ratio[i]) + 1.0));
        }
        else if (excess >= EXCESS_MAX || (double)level >= LEVEL_MAX)
            e->presence[i] = 1.0f;
    }
}

static void take_minimum(float (*minima)[BF_BINS], float *next, const float *current, float *low, float start)
{
    int i, k;

    memmove(minima[0], minima[1], sizeof(minima[0]) * (BF_MINIMA - 1));
    memcpy(minima[BF_MINIMA - 1], next, sizeof(minima[0]));
    for (i = 0; i < BF_BINS; i++)
    {
        float value = start;

        for (k = 0; k < BF_MINIMA; k++)
            if (minima[k][i] < value)
                value = minima[k][i];
        low[i] = value;
    }
    memcpy(next, current, sizeof(minima[0]));
}

static void update_noise(struct bf_enhancer *e)
{
    int i;

    for (i = 0; i < BF_BINS; i++)
    {
        float keep = (float)((double)e->presence[i] * (1 - 0.85) + 0.85);

        e->noise_raw[i] = e->noise_raw[i] * keep + (1.0f - keep) * e->power[i];
    }
    if (e->minima_frames == MINIMA_PERIOD)
    {
        e->minima_frames = 0;
        take_minimum(e->level_minima, e->level_next, e->level, e->level_min, INFINITY);
        take_minimum(e->quiet_minima, e->quiet_next, e->quiet, e->quiet_min, 32767.0f);
    }
    else
        e->minima_frames++;
    for (i = 0; i < BF_BINS; i++)
        e->noise[i] = e->suppression * e->noise_raw[i];
}

static void to_decibels(const float *in, float *out)
{
    int i;

    nr_replace_below(in, out, BF_BINS, 0.0f, POWER_MIN);
    audio_log10(out, out, BF_BINS);
    for (i = 0; i < BF_BINS; i++)
        out[i] *= 10.0f;
}

static float ramp(float level)
{
    return (float)((double)((level + 10.0f) / 5.0f) * 0.995 + 0.005);
}

static float measure_frame(struct bf_enhancer *e)
{
    float last  = e->frame_prior;
    float first = e->low_bin - 1.0f;
    float sum   = 0.0f, level;
    int   i;

    for (i = (int)first; (float)i < e->high_bin; i++)
        sum += e->prior_smooth[i];
    e->frame_prior = sum / (e->high_bin - first);
    level = e->frame_prior > 0.0f ? (float)(log10((double)e->frame_prior) * 10.0) : -100.0f;
    if (!(level > -10.0f))
        return SPEECH_MIN;
    if (e->frame_prior - last > 0.0f)
    {
        e->frame_peak = level > 0.0f ? (level >= 10.0f ? 10.0f : level) : 0.0f;
        return 1.0f;
    }
    if (level >= e->frame_peak - 5.0f)
        return 1.0f;
    if (e->frame_peak - 10.0f < level)
        return ramp(level - e->frame_peak);
    return SPEECH_MIN;
}

static void measure_speech(struct bf_enhancer *e, const float *ones)
{
    float last = e->speech_low_bin + e->speech_high_bin - 1.0f, sum = 0.0f;
    int   i;

    memcpy(e->local_speech, ones, sizeof(e->local_speech));
    memcpy(e->global_speech, ones, sizeof(e->global_speech));
    for (i = 0; i < BF_BINS; i++)
    {
        float local = e->local_db[i], global = e->global_db[i];

        if (local <= -10.0f)
            e->local_speech[i] = SPEECH_MIN;
        if (local < -5.0f && local > -10.0f)
            e->local_speech[i] = ramp(local);
        if (global <= -10.0f)
            e->global_speech[i] = SPEECH_MIN;
        if (local < -5.0f && global > -10.0f)
            e->global_speech[i] = ramp(global);
    }
    for (i = 2; (float)i < last && i < BF_BINS; i++)
        sum += e->local_speech[i];
    if (sum / (last - 2.0f) < 0.25f)
        for (i = (int)(e->speech_low_bin - 1.0f); (float)i < e->speech_high_bin && i < BF_BINS; i++)
            e->local_speech[i] = SPEECH_MIN;
}

static void measure_absence(struct bf_enhancer *e, const float *ones)
{
    float frame;
    int   i;

    for (i = 0; i < BF_BINS; i++)
        e->prior_smooth[i] = smooth(e->prior[i], e->prior_smooth[i], 0.7);
    average_bins(e, e->prior_smooth, e->local);
    average_wide(e, e->prior_smooth, e->global);
    frame = measure_frame(e);
    to_decibels(e->local, e->local_db);
    to_decibels(e->global, e->global_db);
    measure_speech(e, ones);
    for (i = 0; i < BF_BINS; i++)
        e->absence[i] = 1.0f - e->global_speech[i] * e->local_speech[i] * frame;
    nr_limit_max(e->absence, e->absence, BF_BINS, ABSENCE_MAX);
}

static double half_expint(float x)
{
    float value, term = 1.0f;
    int   i;

    if (!(x > 1.0f))
    {
        value = (float)(-EULER - log((double)x));
        for (i = 1; i <= EXPINT_STEPS; i++)
        {
            float step;

            term *= -x / (float)i;
            step = -term / (float)i;
            value += step;
            if ((double)fabsf(step) < (double)fabsf(value) * EXPINT_ACCURACY)
                break;
        }
        return (double)(value * 0.5f);
    }
    else
    {
        float b = x + 1.0f, c = 1e30f, d = 1.0f / b;

        value = d;
        for (i = 1; i <= EXPINT_STEPS; i++)
        {
            float a = (float)(i * -i);

            b += 2.0f;
            d = 1.0f / (b + a * d);
            c = b + a / c;
            value *= d * c;
            if (fabs((double)(d * c) - 1.0) < EXPINT_ACCURACY)
                return (double)((float)((double)value * exp((double)-x)) * 0.5f);
        }
        return 0.0;
    }
}

static void measure_gain(struct bf_object *bf)
{
    struct bf_enhancer *e = &bf->enhancer;
    int                 i;

    memset(e->speech, 0, sizeof(e->speech));
    for (i = 0; i < BF_BINS; i++)
        bf->exponent[i] = -e->ratio[i];
    audio_exp(bf->exponent, bf->exponent, BF_BINS);
    for (i = 0; i < BF_BINS; i++)
    {
        float absence = e->absence[i], prior = e->prior[i], ratio = e->ratio[i];
        float gain = 1.0f;

        if ((double)absence < 0.9)
            e->speech[i] = 1.0f / ((prior + 1.0f) * (absence / (1.0f - absence)) * bf->exponent[i] + 1.0f);
        if (ratio > 5.0f)
            gain = prior / (prior + 1.0f);
        else if (ratio > 0.0f)
            gain = (float)((double)(prior / (prior + 1.0f)) * exp(half_expint(ratio)));
        e->speech_gain[i] = gain;
    }
    for (i = 0; i < BF_BINS; i++)
    {
        bf->floor[i] = GAIN_MIN;
        bf->rest[i]  = 1.0f - e->speech[i];
    }
    audio_pow(e->speech_gain, e->speech, bf->exponent, BF_BINS);
    nr_limit_min(bf->exponent, bf->exponent, BF_BINS, POWER_MIN);
    audio_pow(bf->floor, bf->rest, bf->rest, BF_BINS);
    nr_limit_min(bf->rest, bf->rest, BF_BINS, POWER_MIN);
    for (i = GAIN_FIRST; i < BF_BINS; i++)
        e->gain[i] = bf->exponent[i] * bf->rest[i];
    audio_fill(bf->exponent, BF_BINS, 2.0f);
    audio_pow(e->speech_gain, bf->exponent, bf->rest, BF_BINS);
    for (i = 0; i < BF_BINS; i++)
        e->clean[i] = bf->rest[i] * e->posterior[i];
    nr_limit_max(e->gain, e->gain, BF_BINS, 1.0f);
    nr_limit_min(e->gain, e->gain, BF_BINS, POWER_MIN);
}

void bf_enhance(struct bf_object *bf)
{
    struct bf_enhancer *e = &bf->enhancer;

    nr_power(e->spectrum, e->power, BF_BINS);
    update_ratios(e);
    measure_level(e);
    measure_quiet(e);
    measure_presence(e);
    update_noise(e);
    measure_absence(e, bf->ones);
    update_ratios(e);
    measure_gain(bf);
    nr_complex_scale(e->spectrum, e->gain, e->output, BF_BINS);
}
