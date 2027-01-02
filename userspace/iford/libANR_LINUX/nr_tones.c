#include <math.h>
#include <string.h>

#include "anr_internal.h"
#include "audio_neon.h"
#include "nr_vector.h"

static float window_sum(const float *in, int count)
{
    float sum = 0;
    int   i;

    if (count > 4)
        return nr_sum(in, count);
    for (i = 0; i < count; i++)
        sum += in[i];
    return sum;
}

static float window_squares(const float *in, int count, float mean)
{
    float32x4_t sums = vdupq_n_f32(0);
    float       sum;
    int         i;

    for (i = 0; i + 4 <= count; i += 4)
    {
        float32x4_t delta = vsubq_f32(vld1q_f32(in + i), vdupq_n_f32(mean));

        sums = vmlaq_f32(sums, delta, delta);
    }
    sum = audio_sum_lanes(sums);
    for (; i < count; i++)
        sum += (in[i] - mean) * (in[i] - mean);
    return sum;
}

/* marks the bins that stand out from the bins below them, and counts for how many frames they do */
void nr_find_tones(struct nr_state *nr, const float *values, int count)
{
    const struct nr_detector *detector = &nr->parameters.sinetone;
    int                       lag      = detector->lag;
    float                     filtered[NN_BINS];
    float                     mean     = 0;
    float                     variance = 0;
    float                     scale    = 1.0f / (float)lag;
    int                       i;

    memcpy(filtered, values, count * sizeof(*values));
    if (lag > 0)
    {
        mean     = window_sum(values, lag) / (float)lag;
        variance = window_squares(values, lag, mean) / (float)lag;
    }
    for (i = 0; i < lag && i < count; i++)
        nr->tones[i] = 0;
    for (; i < count; i++)
    {
        int tone = 0;

        if (fabsf(values[i] - mean) > detector->deviation * variance)
        {
            tone        = values[i] > mean;
            filtered[i] = (1.0f - detector->influence) * (i ? filtered[i - 1] : 0) + values[i] * detector->influence;
        }
        if (!tone)
            nr->tones[i] = 0;
        else if (nr->tones[i] == UINT16_MAX)
            nr->tones[i] = 0x7fff;
        else
            nr->tones[i]++;
        mean     = 0;
        variance = 0;
        if (lag > 0)
        {
            mean     = scale * window_sum(filtered + i - lag, lag);
            variance = scale * window_squares(filtered + i - lag, lag, mean);
        }
    }
}

void nr_keep_tones(const struct nr_state *nr, float *gain, int count)
{
    int i;

    for (i = 0; i < count; i++)
        if (nr->tones[i] >= nr->parameters.sinetone.frames)
            gain[i] = 1.0f;
}
