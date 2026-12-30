#include <math.h>
#include <string.h>

#include "ssl_internal.h"

#define SAMPLE_SCALE         32767.0f
#define TWO_PI               6.2831852
#define PI                   3.1415926
#define DISTANCE_MAX         1.0e9f
#define MAGNITUDE_MIN        1e-9
#define PEAK_MIN             2.0f
#define DIRECTION_UNRELIABLE (-112)

void ssl_set_candidates(struct ssl_object *ssl)
{
    static const float cosines[SSL_CANDIDATES] = {
        -1.0f, -0.9238795f, -0.70710677f, -0.38268343f, 0.0f, 0.38268343f, 0.70710677f, 0.9238795f, 1.0f,
    };
    int i;

    for (i = 0; i < SSL_CANDIDATES; i++)
        ssl->candidate[i] = (float)ssl->max_lag * cosines[i];
}

void ssl_add_frame(struct ssl_object *ssl, const short *audio)
{
    int mic, i;

    for (mic = 0; mic < SSL_MICS; mic++)
    {
        float *history = ssl->history[mic];

        memcpy(history, history + SSL_FRAME, SSL_FRAME * sizeof(*history));
        for (i = 0; i < SSL_FRAME; i++)
            history[SSL_FRAME + i] = (float)audio[i * SSL_MICS + mic] / SAMPLE_SCALE;
        memcpy(ssl->frame[mic], history + SSL_FRAME, sizeof(ssl->frame[mic]));
    }
    for (i = 0; i < SSL_WINDOW; i++)
    {
        double window = sin((double)((float)i / SSL_WINDOW) * TWO_PI);

        for (mic = 0; mic < SSL_MICS; mic++)
            ssl->history[mic][i] = (float)(ssl->history[mic][i] * window);
    }
}

static float frame_difference(const float *a, const float *b, int count)
{
    float sum = 0.0f;
    int   i;

    for (i = 0; i < count; i++)
        sum += (a[i] - b[i]) * (a[i] - b[i]);
    return sum / (float)count;
}

int ssl_compare_frames(const struct ssl_object *ssl)
{
    int   max_lag = ssl->max_lag < SSL_FRAME ? ssl->max_lag : SSL_FRAME - 1;
    int   best    = -max_lag;
    float lowest  = 0.0f;
    int   lag;

    for (lag = -max_lag; lag <= max_lag; lag++)
    {
        const float *first  = ssl->frame[0] + (lag < 0 ? -lag : 0);
        const float *second = ssl->frame[1] + (lag > 0 ? lag : 0);
        float        difference = frame_difference(second, first, SSL_FRAME - (lag < 0 ? -lag : lag));

        if (lag == -max_lag || difference < lowest)
        {
            lowest = difference;
            best   = lag;
        }
    }
    return best;
}

static void measure_energy(struct ssl_object *ssl)
{
    int i;

    for (i = 0; i < SSL_WINDOW; i++)
        ssl->energy += (ssl->history[0][i] * ssl->history[0][i] + ssl->history[1][i] * ssl->history[1][i]) * 0.5f;
}

static void analyse(struct ssl_object *ssl)
{
    int mic;

    for (mic = 0; mic < SSL_MICS; mic++)
    {
        memcpy(ssl->work, ssl->history[mic], sizeof(ssl->history[mic]));
        audio_fft_forward(&ssl->fft, ssl->work);
        memcpy(ssl->spectrum[mic], ssl->work, sizeof(ssl->spectrum[mic]));
    }
}

static void correlate(struct ssl_object *ssl)
{
    const size_t half = SSL_WINDOW / 2;
    int          i;

    for (i = 0; i < SSL_BINS; i++)
    {
        const float *a   = ssl->spectrum[0] + 2 * i;
        const float *b   = ssl->spectrum[1] + 2 * i;
        float *      out = ssl->work + 2 * i;
        float        magnitude;

        out[0]    = b[1] * a[1] + b[0] * a[0];
        out[1]    = a[0] * b[1] - b[0] * a[1];
        magnitude = sqrtf(out[1] * out[1] + out[0] * out[0]);
        out[0]    = (float)(out[0] / (magnitude + MAGNITUDE_MIN));
        out[1]    = (float)(out[1] / (magnitude + MAGNITUDE_MIN));
    }
    audio_fft_inverse(&ssl->fft, ssl->work);
    memcpy(ssl->correlation, ssl->work + half, half * sizeof(float));
    memcpy(ssl->correlation + half, ssl->work, half * sizeof(float));
}

static float find_peak(const float *correlation, int *peak)
{
    int   highest = 0, lowest = 0;
    float sum = 0.0f;
    int   i;

    for (i = 1; i < SSL_WINDOW; i++)
    {
        if (correlation[i] > correlation[highest])
            highest = i;
        if (correlation[i] < correlation[lowest])
            lowest = i;
    }
    for (i = 0; i < SSL_WINDOW; i++)
        sum += fabsf(correlation[i]);
    *peak = highest;
    return (fabsf(correlation[highest]) - fabsf(correlation[lowest])) / (sum / SSL_WINDOW);
}

static float refine_lag(const struct ssl_object *ssl, int peak)
{
    float previous = peak ? ssl->correlation[peak - 1] : ssl->work[SSL_WINDOW - 1];
    float next     = peak < SSL_WINDOW - 1 ? ssl->correlation[peak + 1] : 0.0f;
    float value    = ssl->correlation[peak];
    float slope, curve;

    slope = (float)(-2 * peak - 1) * previous * 0.5f - (float)(-2 * peak) * value;
    slope += (float)(-2 * peak + 1) * next * 0.5f;
    curve = (float)(-value + previous * 0.5 + next * 0.5);
    return -(slope * 0.5f) / curve - SSL_WINDOW / 2;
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

int ssl_find_lag(struct ssl_object *ssl)
{
    float sharpness;
    int   peak, lag, nearest;

    measure_energy(ssl);
    analyse(ssl);
    correlate(ssl);
    sharpness = find_peak(ssl->correlation, &peak);
    lag       = peak - SSL_WINDOW / 2;
    if (lag > ssl->max_lag || lag < -ssl->max_lag || sharpness < PEAK_MIN)
    {
        ssl->votes[SSL_REJECTED]++;
        return SSL_NO_LAG;
    }
    nearest = nearest_candidate(ssl->candidate, (float)lag);
    ssl->votes[nearest]++;
    ssl->lag_sum[nearest] += refine_lag(ssl, peak);
    return lag;
}

static int choose_candidate(const struct ssl_object *ssl)
{
    static const uint8_t order[SSL_CANDIDATES]   = {8, 0, 7, 1, 6, 2, 5, 3, 4};
    static const uint8_t percent[SSL_CANDIDATES] = {5, 10, 10, 10, 10, 10, 10, 10, 5};
    int                  hundredth               = ssl->config.direction_frame_num / 100u;
    int                  i;

    for (i = 0; i < SSL_CANDIDATES; i++)
        if (ssl->votes[order[i]] >= hundredth * percent[order[i]])
            return order[i];
    return ssl->votes[SSL_REJECTED] >= hundredth * 60 ? SSL_REJECTED : -1;
}

int ssl_find_direction(struct ssl_object *ssl)
{
    unsigned int samples = ssl->init.point_number * ssl->config.direction_frame_num;
    float        sine;
    int          best;

    ssl->energy = ssl->energy / (float)samples;
    ssl->energy = (float)(log10(sqrt((double)ssl->energy)) * 20.0);
    if (ssl->energy <= (float)ssl->config.noise_gate_dbfs)
        return DIRECTION_UNRELIABLE;
    ssl->energy = 0.0f;
    best        = choose_candidate(ssl);
    if (best == SSL_REJECTED)
        return DIRECTION_UNRELIABLE;
    if (best < 0)
        return 0;
    sine = ssl->lag_sum[best] / (float)ssl->votes[best] / (float)ssl->max_lag;
    if (fabsf(sine) > 1.0f)
    {
        ALGO_ERR("[SSL]Delay sample too large, Please check the distance and sampling rate.");
        return DIRECTION_UNRELIABLE;
    }
    return (int)-(float)(asin((double)sine) * 180.0 / PI);
}
