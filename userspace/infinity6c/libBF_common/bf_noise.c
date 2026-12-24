#include <math.h>
#include <string.h>

#include "bf_internal.h"

#define POWER_SCALE       65536.0f
#define SPECTRUM_SCALE    256.0f
#define SPEECH_PRIOR      32.622776f
#define SPEECH_EXPONENT   (-0.9693466f)
#define PRESENCE_LIMIT    0.9
#define MASK_LOW_BINS     8
#define MASK_MIDDLE_BINS  24
#define COHERENCE_START   16
#define COHERENCE_LOW     16
#define COHERENCE_HIGH    72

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
        nr_smooth(absence, presence, presence, BF_BINS, 0.1f);
    for (i = 0; i < BF_BINS; i++)
        if ((double)presence[i] > PRESENCE_LIMIT && (double)absence[i] > PRESENCE_LIMIT)
            absence[i] = (float)PRESENCE_LIMIT;

    memcpy(a, noise, sizeof(a));
    audio_scale(a, BF_BINS, bf->noise_factor);
    nr_blend(a, power, absence, update, BF_BINS);
    nr_smooth(update, noise, noise, BF_BINS, 0.2f);
}

static void update_gain(struct bf_object *bf, int mic, const float *posterior, float *square)
{
    float *gain  = bf->mic_gain[mic];
    float *clean = bf->clean[mic];
    float  prior[BF_BINS], sum[BF_BINS];

    bf_add_constant(posterior, prior, BF_BINS, -1.0f);
    nr_limit_min(prior, prior, BF_BINS, 0.0f);
    nr_smooth(prior, clean, prior, BF_BINS, 0.02f);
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

        nr_power(bf->spectrum[mic], power, BF_BINS);
        audio_scale(power, BF_BINS, POWER_SCALE);
        update_noise(bf, mic, power, posterior);
        update_gain(bf, mic, posterior, square);
        if (mic == 0 && (bf->mode == BF_MODE_POSTFILTER || bf->mode == BF_MODE_POSTFILTER2))
            update_residual(bf, power, square);
    }
    for (; mic < BF_MICS; mic++)
        memcpy(bf->mic_gain[mic], bf->mic_gain[0], sizeof(bf->mic_gain[mic]));
    if (bf->noise_frames < 2)
        bf->noise_frames++;
}

static void update_cross_power(struct bf_object *bf)
{
    float reference[BF_SPECTRUM], spectrum[BF_SPECTRUM], power[BF_BINS];
    int   pair;

    memcpy(reference, bf->spectrum[0], sizeof(reference));
    audio_scale(reference, BF_SPECTRUM, SPECTRUM_SCALE);
    nr_power(reference, power, BF_BINS);
    nr_smooth(power, bf->reference, bf->reference, BF_BINS, 0.95f);
    for (pair = 0; pair < BF_PAIRS; pair++)
    {
        memcpy(spectrum, bf->raw[pair], sizeof(spectrum));
        audio_scale(spectrum, BF_SPECTRUM, SPECTRUM_SCALE);
        bf_multiply_conjugate(spectrum, reference, spectrum, BF_BINS);
        nr_smooth(spectrum, bf->cross[pair], bf->cross[pair], BF_SPECTRUM, 0.95f);
    }
}

void bf_measure_coherence(struct bf_object *bf)
{
    float power[BF_BINS], sum[BF_BINS] = {0}, value[BF_BINS], transfer[BF_SPECTRUM];
    int   pair;

    if (bf->mode == BF_MODE_POSTFILTER)
        update_cross_power(bf);
    bf_add_constant(bf->reference, power, BF_BINS, BF_EPSILON);
    for (pair = 0; pair < BF_PAIRS; pair++)
    {
        bf_divide_spectrum(bf->cross[pair], power, transfer, BF_BINS);
        nr_power(transfer, value, BF_BINS);
        audio_sqrt(value, value, BF_BINS);
        bf_add_constant(value, value, BF_BINS, BF_EPSILON);
        bf_divide_spectrum(transfer, value, transfer, BF_BINS);
        nr_correlation(transfer, bf->steering[pair], value, BF_BINS);
        nr_add(sum, value, sum, BF_BINS);
    }
    audio_scale(sum, BF_BINS, 1.0f / BF_PAIRS);
    nr_smooth(sum, bf->coherence, bf->coherence, BF_BINS, 0.99f);
}

static float update_presence(const struct bf_object *bf, float presence, int bins)
{
    float  average = nr_sum(bf->coherence + COHERENCE_START, bins) * (1.0f / (float)bins);
    double power   = exp((double)((average - 1.0f) * bf->mask_slope));

    return (float)((double)0.2f / ((double)bf->mask_offset * power + 1.0) + (double)(presence * 0.8f));
}

void bf_measure_presence(struct bf_object *bf)
{
    float *mask = bf->speech_mask;
    float  value[BF_BINS], one[BF_BINS];
    double middle;

    bf_add_constant(bf->coherence, value, BF_BINS, -1.0f);
    audio_scale(value, BF_BINS, bf->mask_slope);
    audio_exp(value, value, BF_BINS);
    audio_scale(value, BF_BINS, bf->mask_offset);
    bf_add_constant(value, value, BF_BINS, 1.0f);
    audio_fill(one, BF_BINS, 1.0f);
    bf_divide(one, value, mask, BF_BINS);
    if (bf->mode != BF_MODE_POSTFILTER)
        return;

    bf->presence_low  = update_presence(bf, bf->presence_low, COHERENCE_LOW);
    bf->presence_high = update_presence(bf, bf->presence_high, COHERENCE_HIGH);
    middle            = sqrt((double)(bf->presence_low * bf->presence_high));
    bf->presence_mid  = (float)((double)(bf->presence_mid * 0.8f) + middle * (double)0.2f);
    audio_scale(mask, MASK_LOW_BINS, bf->presence_low);
    mask += MASK_LOW_BINS;
    audio_scale(mask, MASK_MIDDLE_BINS, bf->presence_mid);
    mask += MASK_MIDDLE_BINS;
    audio_scale(mask, BF_BINS - MASK_LOW_BINS - MASK_MIDDLE_BINS, bf->presence_high);
}
