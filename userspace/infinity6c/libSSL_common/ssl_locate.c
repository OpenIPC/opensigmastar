#include <math.h>
#include <string.h>

#include "audio_neon.h"
#include "ssl_internal.h"

#define SAMPLES_MAX   1.0e6f
#define DISTANCE_MAX  1.0e9f
#define MAGNITUDE_MIN 1e-9
#define PEAK_MIN      1.4

const double ssl_linear_cosines[SSL_CANDIDATES] = {
    1.0,
    0.9238795397342354,
    0.7071068078790854,
    0.38268342961080154,
    7.549789954891874e-08,
    -0.3826834002438957,
    -0.7071067854026294,
    -0.9238795047603525,
    -0.9999999999999886,
};

int ssl_max_lag(float samples)
{
    if (samples > SAMPLES_MAX)
        samples = SAMPLES_MAX;
    if (samples < -SAMPLES_MAX)
        samples = -SAMPLES_MAX;
    return (int)samples + 1;
}

void ssl_set_candidates(struct ssl_object *ssl, int pair, const double *cosines)
{
    float max_lag = (float)ssl->max_lag[pair];
    int   i;

    for (i = 0; i < SSL_CANDIDATES; i++)
        ssl->candidate[pair][i] = (float)((double)max_lag * cosines[i]);
}

void ssl_measure_energy(struct ssl_object *ssl)
{
    float32x4_t sum = vdupq_n_f32(0.0f);
    int         mic, i;

    for (i = 0; i < SSL_WINDOW; i += 4)
    {
        float32x4_t value  = vld1q_f32(ssl->history[SSL_MICS - 1] + i);
        float32x4_t square = vmulq_f32(value, value);

        for (mic = SSL_MICS - 2; mic >= 0; mic--)
        {
            value  = vld1q_f32(ssl->history[mic] + i);
            square = vmlaq_f32(square, value, value);
        }
        sum = vmlaq_n_f32(sum, square, 1.0f / SSL_MICS);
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

        product.val[0] = vmlaq_f32(vmulq_f32(x.val[0], y.val[0]), x.val[1], y.val[1]);
        product.val[1] = vmlsq_f32(vmulq_f32(x.val[1], y.val[0]), x.val[0], y.val[1]);
        vst2q_f32(out + i, product);
    }
    out[i]     = last_b[0] * last_a[0] + last_b[1] * last_a[1];
    out[i + 1] = last_a[1] * last_b[0] - last_b[1] * last_a[0];
}

static void remove_magnitude(float *spectrum)
{
    int i;

    for (i = 0; i < SSL_BINS; i++)
    {
        float *bin       = spectrum + 2 * i;
        float  magnitude = (float)sqrt((double)(bin[1] * bin[1] + bin[0] * bin[0]));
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

static float refine_lag(const float *correlation, int peak)
{
    float previous = correlation[(peak + SSL_WINDOW - 1) % SSL_WINDOW];
    float next     = correlation[(peak + 1) % SSL_WINDOW];
    float value    = correlation[peak];
    float slope, curvature;

    slope     = (float)(1 - 2 * peak) * (next * 0.5f) + (float)(-2 * peak - 1) * (previous * 0.5f);
    slope     = (float)(-2 * peak) * value - slope;
    curvature = (float)(-(double)value + ((double)previous + (double)next) * 0.5);
    return slope * 0.5f / curvature - SSL_WINDOW / 2;
}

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
        if (lag < -limit || lag > limit || sharpness < PEAK_MIN)
        {
            ssl->votes[pair][SSL_REJECTED]++;
            lags[pair] = SSL_NO_LAG;
            continue;
        }
        nearest = nearest_candidate(ssl->candidate[pair], (float)lag);
        ssl->votes[pair][nearest]++;
        ssl->lag_sum[pair][nearest] += refine_lag(correlation, peak);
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

        sum = vmlaq_f32(sum, difference, difference);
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
            ssl->cosine[pair] = ssl->delay[pair] / ssl->offset[pair].x;
            ssl->cosine_sum += ssl->cosine[pair];
        }
    }
    if (ssl->shape != SSL_SHAPE_LINEAR)
        return count == SSL_PAIRS;
    if (count)
        ssl->cosine_average = ssl->cosine_sum / (float)count;
    return count != 0;
}
