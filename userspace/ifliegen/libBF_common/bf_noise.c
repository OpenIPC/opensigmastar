#include <math.h>
#include <string.h>

#include "bf_internal.h"

#define POWER_SCALE       65536.0f
#define SPECTRUM_SCALE    256.0f
#define SPEECH_PRIOR      32.622776f
#define SPEECH_EXPONENT   (-0.9693466f)
#define PRESENCE_LIMIT    0.9
#define COHERENCE_START   16
#define COHERENCE_LOW     16
#define COHERENCE_HIGH    72
#define POWER_FLOOR       1e-12f
#define MASK_LOW_BINS     8
#define MASK_MIDDLE_BINS  24
#define PRESENCE_WEIGHT   0.99
#define SPEECH_LEVEL      0.3f
#define SPEECH_FRAMES     4
#define SPEECH_FRAMES_MAX 10

static void update_noise(struct bf_object *bf, int mic, const float *power, float *posterior)
{
    float *noise    = bf->noise[mic];
    float *presence = bf->presence[mic];
    float  a[BF_BINS], absence[BF_BINS], update[BF_BINS];
    int    i;

    if (!bf->noise_frames)
    {
        memcpy(noise, power, sizeof(bf->noise[mic]));
        memset(posterior, 0, sizeof(a));
        return;
    }
    nr_limit_min(noise, a, BF_BINS, BF_EPSILON);
    bf_divide(power, a, posterior, BF_BINS);

    memcpy(a, posterior, sizeof(a));
    audio_scale(a, BF_BINS, SPEECH_EXPONENT);
    audio_exp(a, a, BF_BINS);
    audio_scale(a, BF_BINS, SPEECH_PRIOR);
    bf_add_constant(a, a, BF_BINS, 1.0f);
    audio_fill(update, BF_BINS, 1.0f);
    bf_divide(update, a, absence, BF_BINS);
    if (bf->noise_frames == 1)
        memcpy(presence, absence, sizeof(bf->presence[mic]));
    else
        bf_smooth(absence, presence, presence, BF_BINS, 0.1f);
    for (i = 0; i < BF_BINS; i++)
        if ((double)presence[i] > PRESENCE_LIMIT && (double)absence[i] > PRESENCE_LIMIT)
            absence[i] = (float)PRESENCE_LIMIT;

    memcpy(a, noise, sizeof(a));
    audio_scale(a, BF_BINS, bf->noise_factor);
    bf_blend(a, power, absence, update, BF_BINS);
    bf_smooth(update, noise, noise, BF_BINS, 0.2f);
}

static void update_gain(struct bf_object *bf, int mic, const float *posterior, float *square)
{
    float *gain  = bf->mic_gain[mic];
    float *clean = bf->clean[mic];
    float  prior[BF_BINS], sum[BF_BINS];

    bf_add_constant(posterior, prior, BF_BINS, -1.0f);
    nr_limit_min(prior, prior, BF_BINS, 0.0f);
    bf_smooth(prior, clean, prior, BF_BINS, 0.02f);
    nr_limit_min(prior, prior, BF_BINS, bf->prior_floor);
    bf_add_constant(prior, sum, BF_BINS, 1.0f);
    bf_divide(prior, sum, gain, BF_BINS);
    audio_multiply(gain, gain, square, BF_BINS);
    audio_multiply(square, posterior, clean, BF_BINS);
}

static void update_residual(struct bf_object *bf, const float *power, const float *square)
{
    static const float floor[] = {0.01f, 0.01f, 0.005f, 0.005f, 0.001f};
    float              denoised[BF_BINS];

    audio_multiply(square, power, denoised, BF_BINS);
    bf_ratio_limited(denoised, bf->noise[0], bf->residual, BF_BINS);
    audio_multiply(bf->mic_gain[0], bf->residual, bf->residual, BF_BINS);
    nr_limit_min(bf->residual, bf->residual, BF_BINS, floor[bf->intensity]);
}

void bf_estimate_noise(struct bf_object *bf)
{
    int mics = bf->calibration ? 1 : BF_MICS;
    int mic;

    for (mic = 0; mic < mics; mic++)
    {
        float power[BF_BINS], posterior[BF_BINS], square[BF_BINS];

        bf_power(bf->spectrum[mic], power, BF_BINS);
        audio_scale(power, BF_BINS, POWER_SCALE);
        update_noise(bf, mic, power, posterior);
        update_gain(bf, mic, posterior, square);
        if (mic == 0 && bf->mode == BF_MODE_POSTFILTER)
            update_residual(bf, power, square);
    }
    for (; mic < BF_MICS; mic++)
        memcpy(bf->mic_gain[mic], bf->mic_gain[0], sizeof(bf->mic_gain[mic]));
    if (bf->noise_frames < 2)
        bf->noise_frames++;
}

static void average_history(float *history, const float *current, float *average, int count)
{
    int frame;

    memmove(history, history + count, (BF_HISTORY - 1) * count * sizeof(*history));
    memcpy(history + (BF_HISTORY - 1) * count, current, count * sizeof(*history));
    memset(average, 0, count * sizeof(*average));
    for (frame = 0; frame < BF_HISTORY; frame++)
        nr_add(average, history + frame * count, average, count);
    audio_scale(average, count, 1.0f / BF_HISTORY);
}

static void scale_spectrum(const float *spectrum, float *out)
{
    memcpy(out, spectrum, BF_SPECTRUM * sizeof(*out));
    audio_scale(out, BF_SPECTRUM, SPECTRUM_SCALE);
}

static void update_cross_power(struct bf_object *bf)
{
    float reference[BF_SPECTRUM], spectrum[BF_SPECTRUM], power[BF_BINS];
    int   pair;

    scale_spectrum(bf->spectrum[0], reference);
    bf_power(reference, power, BF_BINS);
    average_history(bf->power_history[0], power, bf->power[0], BF_BINS);
    for (pair = 0; pair < BF_PAIRS; pair++)
    {
        scale_spectrum(bf->raw[pair], spectrum);
        if (pair == 0)
        {
            bf_power(spectrum, power, BF_BINS);
            average_history(bf->power_history[1], power, bf->power[1], BF_BINS);
        }
        bf_multiply_conjugate(spectrum, reference, spectrum, BF_BINS);
        average_history(bf->cross_history[pair], spectrum, bf->cross[pair], BF_SPECTRUM);
    }
}

static void detect_speech(struct bf_object *bf)
{
    float divisor[BF_BINS], value[BF_BINS], level;

    audio_multiply(bf->power[0], bf->power[1], divisor, BF_BINS);
    bf_add_constant(divisor, divisor, BF_BINS, BF_EPSILON);
    bf_power(bf->cross[0], value, BF_BINS);
    bf_divide(value, divisor, value, BF_BINS);
    level = nr_sum(value, BF_BINS) * (1.0f / BF_BINS);
    if (level > SPEECH_LEVEL)
        bf->speech_count += bf->speech_count < SPEECH_FRAMES_MAX;
    else
        bf->speech_count -= bf->speech_count > 0;
    bf->speech = level >= SPEECH_LEVEL && bf->speech_count >= SPEECH_FRAMES;
}

static void update_coherence(struct bf_object *bf)
{
    float power[BF_BINS], sum[BF_BINS] = {0}, value[BF_BINS], transfer[BF_SPECTRUM];
    int   pair;

    bf_add_constant(bf->power[0], power, BF_BINS, BF_EPSILON);
    for (pair = 0; pair < BF_PAIRS; pair++)
    {
        bf_divide_spectrum(bf->cross[pair], power, transfer, BF_BINS);
        bf_power(transfer, value, BF_BINS);
        nr_limit_min(value, value, BF_BINS, POWER_FLOOR);
        audio_sqrt(value, value, BF_BINS);
        bf_add_constant(value, value, BF_BINS, BF_EPSILON);
        bf_divide_spectrum(transfer, value, transfer, BF_BINS);
        bf_correlation(transfer, bf->steering[pair], value, BF_BINS);
        nr_add(sum, value, sum, BF_BINS);
    }
    audio_scale(sum, BF_BINS, 1.0f / BF_PAIRS);
    bf_smooth(sum, bf->coherence, bf->coherence, BF_BINS, 0.99f);
}

static float update_presence(const struct bf_object *bf, float presence, int bins)
{
    float  average  = nr_sum(bf->coherence + COHERENCE_START, bins);
    float  exponent = bf->mask_slope * (average * (1.0f / (float)bins) - 1.0f);
    double value    = PRESENCE_WEIGHT / ((double)bf->mask_offset * exp((double)exponent) + 1.0);

    return (float)(value + (double)presence * (1.0 - PRESENCE_WEIGHT));
}

static void scale_mask(struct bf_object *bf)
{
    float *mask = bf->speech_mask;
    double middle;

    bf->presence_low  = update_presence(bf, bf->presence_low, COHERENCE_LOW);
    bf->presence_high = update_presence(bf, bf->presence_high, COHERENCE_HIGH);
    middle            = sqrt((double)(bf->presence_low * bf->presence_high));
    bf->presence_mid  = (float)(middle * PRESENCE_WEIGHT + (double)bf->presence_mid * (1.0 - PRESENCE_WEIGHT));
    audio_scale(mask, MASK_LOW_BINS, bf->presence_low);
    mask += MASK_LOW_BINS;
    audio_scale(mask, MASK_MIDDLE_BINS, bf->presence_mid);
    mask += MASK_MIDDLE_BINS;
    audio_scale(mask, BF_BINS - MASK_LOW_BINS - MASK_MIDDLE_BINS, bf->presence_high);
}

void bf_reset_presence(struct bf_object *bf)
{
    bf->presence_low  = 1.0f;
    bf->presence_mid  = 1.0f;
    bf->presence_high = 1.0f;
    audio_fill(bf->coherence, BF_BINS, 1.0f);
}

void bf_measure_mask(struct bf_object *bf)
{
    float value[BF_BINS], one[BF_BINS];

    update_cross_power(bf);
    detect_speech(bf);
    update_coherence(bf);
    audio_fill(one, BF_BINS, 1.0f);
    if (!bf->speech)
    {
        memcpy(bf->speech_mask, one, sizeof(one));
        return;
    }
    bf_add_constant(bf->coherence, value, BF_BINS, -1.0f);
    audio_scale(value, BF_BINS, bf->mask_slope);
    audio_exp(value, value, BF_BINS);
    audio_scale(value, BF_BINS, bf->mask_offset);
    bf_add_constant(value, value, BF_BINS, 1.0f);
    bf_divide(one, value, bf->speech_mask, BF_BINS);
    scale_mask(bf);
}
