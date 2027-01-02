#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "audio_neon.h"
#include "ssl_internal.h"

#define DISTANCE_MAX       1.0e9f
#define MAGNITUDE_MIN      1e-9
#define PEAK_MIN           1.4
#define DEGREES_PER_RADIAN 57.295780490442965

void ssl_measure_energy(struct ssl_object *ssl)
{
    float32x4_t sum = vdupq_n_f32(0.0f);
    int         i;

    for (i = 0; i < SSL_WINDOW; i += 4)
    {
        float32x4_t first  = vld1q_f32(ssl->history[0] + i);
        float32x4_t second = vld1q_f32(ssl->history[1] + i);
        float32x4_t square = vfmaq_f32(vmulq_f32(second, second), first, first);

        sum = vfmaq_f32(sum, square, vdupq_n_f32(0.5f));
    }
    ssl->energy += audio_sum_lanes(sum);
}

void ssl_analyse(struct ssl_object *ssl)
{
    int mic, i;

    for (mic = 0; mic < SSL_MICS; mic++)
    {
        float *data = ssl->work;

        memcpy(data, ssl->history[mic], sizeof(ssl->history[mic]));
        for (i = 0; i < SSL_WINDOW / 2; i++)
        {
            data[i] *= audio_window[i];
            data[SSL_WINDOW / 2 + i] *= audio_window[SSL_WINDOW / 2 - i];
        }
        audio_fft_forward(&ssl->fft, data);
        memcpy(ssl->spectrum[mic], data, sizeof(ssl->spectrum[mic]));
    }
}

static void cross_spectrum(const float *a, const float *b, float *out)
{
    const float *last_a = a + 2 * (SSL_BINS - 1);
    const float *last_b = b + 2 * (SSL_BINS - 1);
    int          i;

    for (i = 0; i < 2 * (SSL_BINS - 1); i += 8)
    {
        float32x4x2_t x = vld2q_f32(a + i);
        float32x4x2_t y = vld2q_f32(b + i);
        float32x4x2_t product;

        product.val[0] = vfmaq_f32(vmulq_f32(x.val[1], y.val[1]), x.val[0], y.val[0]);
        product.val[1] = vfmaq_f32(vnegq_f32(vmulq_f32(x.val[0], y.val[1])), x.val[1], y.val[0]);
        vst2q_f32(out + i, product);
    }
    out[i]     = ssl_add_products(last_a[0], last_b[0], last_a[1], last_b[1]);
    out[i + 1] = ssl_add_products(last_a[1], last_b[0], -last_a[0], last_b[1]);
}

static void remove_magnitude(float *spectrum)
{
    int i;

    for (i = 0; i < SSL_BINS; i++)
    {
        float *bin       = spectrum + 2 * i;
        float  magnitude = sqrtf(ssl_add_products(bin[0], bin[0], bin[1], bin[1]));
        double divisor   = (double)magnitude + MAGNITUDE_MIN;

        bin[0] = (float)(bin[0] / divisor);
        bin[1] = (float)(bin[1] / divisor);
    }
}

static float find_peak(float *correlation, int *peak)
{
    int         highest = 0, lowest = 0;
    float32x4_t sum = vdupq_n_f32(0.0f);
    int         i;

    for (i = 1; i < SSL_WINDOW; i++)
    {
        if (correlation[i] > correlation[highest])
            highest = i;
        if (correlation[i] < correlation[lowest])
            lowest = i;
    }
    *peak = highest;
    if (fabsf(correlation[highest]) <= fabsf(correlation[lowest]))
        return -1.0f;
    for (i = 0; i < SSL_WINDOW; i++)
        correlation[i] -= correlation[lowest];
    for (i = 0; i < SSL_WINDOW; i += 4)
        sum = vaddq_f32(sum, vld1q_f32(correlation + i));
    return correlation[highest] * SSL_WINDOW / audio_sum_lanes(sum);
}

#ifdef CHIP_IFORD
/* SigmaStar's library scales the offset of the peak by a random factor from 0.7 to 0.89 */
static float refine_peak(const float *correlation, int peak)
{
    float previous = correlation[peak - 1];
    float next     = correlation[peak + 1];
    float scale    = (float)__builtin_fma((double)(float)(rand() % 20), 0.01, 0.7);

    return (next - previous) * scale / __builtin_fmaf(correlation[peak], 2.0f, -(next + previous));
}
#else
static float refine_peak(const float *correlation, int peak)
{
    float previous = correlation[(peak + SSL_WINDOW - 1) % SSL_WINDOW];
    float next     = correlation[(peak + 1) % SSL_WINDOW];
    float value    = correlation[peak];
    float slope, curvature;

    slope     = ssl_add_products((float)(-2 * peak - 1), previous * 0.5f, (float)(1 - 2 * peak), next * 0.5f);
    slope     = __builtin_fmaf((float)peak * value, 2.0f, slope);
    curvature = (float)__builtin_fma((double)previous + (double)next, 0.5, -(double)value);
    return slope * -0.5f / curvature;
}
#endif

static int nearest_candidate(const float *candidate, float lag)
{
    float distance = DISTANCE_MAX;
    int   nearest  = 0;
    int   i;

    for (i = 0; i < SSL_CANDIDATES; i++)
        if (fabsf(candidate[i] - lag) < distance)
        {
            distance = fabsf(candidate[i] - lag);
            nearest  = i;
        }
    return nearest;
}

void ssl_find_lags(struct ssl_object *ssl, int *lags)
{
    const size_t half = SSL_WINDOW / 2;
    int          pair;

    for (pair = 0; pair < SSL_PAIRS; pair++)
    {
        float *correlation = ssl->correlation;
        int    limit       = ssl->max_lag[pair] + SSL_LAG_MARGIN;
        float  sharpness;
        int    peak, lag, nearest;

        cross_spectrum(ssl->spectrum[0], ssl->spectrum[pair + 1], ssl->work);
        remove_magnitude(ssl->work);
        audio_fft_inverse(&ssl->fft, ssl->work);
        memcpy(correlation, ssl->work + half, half * sizeof(float));
        memcpy(correlation + half, ssl->work, half * sizeof(float));
        sharpness = find_peak(correlation, &peak);
        lag       = peak - (int)half;
#ifdef CHIP_IFORD
        if (peak == 0 || peak == SSL_WINDOW - 1 || lag < -limit || lag > limit || sharpness < PEAK_MIN)
#else
        if (peak == 0 || peak == SSL_WINDOW - 1)
        {
            lags[pair] = SSL_NO_LAG;
            continue;
        }
        if (lag < -limit || lag > limit || sharpness < PEAK_MIN)
#endif
        {
            ssl->votes[pair][SSL_REJECTED]++;
            lags[pair] = SSL_NO_LAG;
            continue;
        }
        nearest = nearest_candidate(ssl->candidate[pair], (float)lag);
        ssl->votes[pair][nearest]++;
#ifdef CHIP_IFORD
        ssl->lag_sum[pair][nearest] = refine_peak(correlation, peak) + ((float)lag + ssl->lag_sum[pair][nearest]);
#else
        ssl->lag_sum[pair][nearest] = refine_peak(correlation, peak) + (ssl->lag_sum[pair][nearest] - (float)half);
#endif
        lags[pair] = lag;
    }
}

static float frame_difference(const float *a, const float *b, int count)
{
    float32x4_t sum = vdupq_n_f32(0.0f);
    float       result;
    int         i;

    for (i = 0; i + 4 <= count; i += 4)
    {
        float32x4_t difference = vsubq_f32(vld1q_f32(a + i), vld1q_f32(b + i));

        sum = vfmaq_f32(sum, difference, difference);
    }
    result = audio_sum_lanes(sum);
    for (; i < count; i++)
        result += (a[i] - b[i]) * (a[i] - b[i]);
    return result / (float)count;
}

static float shifted_difference(const float *reference, const float *other, int lag)
{
    if (lag < 0)
        return frame_difference(reference, other - lag, SSL_FRAME + lag);
    return frame_difference(reference + lag, other, SSL_FRAME - lag);
}

void ssl_compare_frames(struct ssl_object *ssl, int *lags)
{
    const float *reference = ssl->history[0] + SSL_FRAME;
    int          pair, lag;

    for (pair = 0; pair < SSL_PAIRS; pair++)
    {
        const float *other   = ssl->history[pair + 1] + SSL_FRAME;
        int          max_lag = ssl->max_lag[pair];
        float        lowest  = shifted_difference(reference, other, 0);

        if (max_lag >= SSL_FRAME)
            max_lag = SSL_FRAME - 1;
        lags[pair] = 0;
        for (lag = -max_lag; lag <= max_lag; lag++)
        {
            float difference = shifted_difference(reference, other, lag);

            if (difference < lowest)
            {
                lowest     = difference;
                lags[pair] = lag;
            }
        }
    }
}

int ssl_choose_candidates(struct ssl_object *ssl)
{
    int clear = 1;
    int pair, i;

    for (pair = 0; pair < SSL_PAIRS; pair++)
    {
        const int *votes   = ssl->votes[pair];
        int        highest = 0;

        for (i = 0; i <= SSL_REJECTED; i++)
            if (votes[i] > highest)
            {
                highest         = votes[i];
                ssl->best[pair] = i;
            }
        i = ssl->best[pair];
        if (i == SSL_REJECTED || votes[i] < ssl->threshold[i])
            clear = 0;
    }
    return clear;
}

void ssl_measure_delays(struct ssl_object *ssl)
{
    float period = ssl->sound_speed / (float)ssl->init.sample_rate;
    int   pair;

    for (pair = 0; pair < SSL_PAIRS; pair++)
    {
        int   best  = ssl->best[pair];
        float limit = (float)(ssl->max_lag[pair] + SSL_LAG_MARGIN) * period;
        float delay = period * ssl->lag_sum[pair][best] / (float)ssl->votes[pair][best];

        ssl->delay[pair]    = delay;
        ssl->reliable[pair] = !(delay < -limit || delay > limit);
    }
}

int ssl_check_delays(struct ssl_object *ssl)
{
    int count = 0;
    int pair;

    for (pair = 0; pair < SSL_PAIRS; pair++)
    {
        if (!ssl->reliable[pair])
            continue;
        count++;
        if (ssl->shape == SSL_SHAPE_LINEAR)
        {
            ssl->cosine[pair] = ssl->delay[pair] / ssl->spacing[pair];
            ssl->cosine_sum += ssl->cosine[pair];
        }
    }
    if (ssl->shape != SSL_SHAPE_LINEAR)
        return count == SSL_PAIRS;
    if (count)
        ssl->cosine_average = ssl->cosine_sum / (float)count;
    return count != 0;
}

float ssl_linear_direction(float cosine)
{
    if (cosine >= 1.0f)
        return -90.0f;
    if (cosine <= -1.0f)
        return 90.0f;
    return (float)(acos((double)cosine) * DEGREES_PER_RADIAN) - 90.0f;
}
