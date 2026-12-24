#include <math.h>
#include <string.h>

#include "aed_internal.h"

#define DURATION_MIN   16.0f
#define DURATION_SCALE 0.025974026f
#define ENERGY_SCALE   0.93794376f

static void normalize(float features[AED_FEATURES])
{
    int i;

    for (i = 0; i < AED_FEATURES - 2; i += 4)
    {
        float32x4_t low   = vld1q_f32(aed_feature_min + i);
        float32x4_t range = vsubq_f32(vld1q_f32(aed_feature_max + i), low);
        float32x4_t scale = vrecpeq_f32(range);

        scale = vmulq_f32(scale, vrecpsq_f32(scale, range));
        scale = vmulq_f32(scale, vrecpsq_f32(scale, range));
        vst1q_f32(features + i, vmlaq_f32(vdupq_n_f32(-1.0f), vaddq_f32(scale, scale),
                                          vsubq_f32(vld1q_f32(features + i), low)));
    }
    features[AED_FEATURES - 2] = features[AED_FEATURES - 2] * ENERGY_SCALE - 1.0f;
    features[AED_FEATURES - 1] = (features[AED_FEATURES - 1] - DURATION_MIN) * DURATION_SCALE - 1.0f;
}

static float weighted_sum(const float *a, const float *b, int count)
{
    float32x4_t sums = vdupq_n_f32(0);
    float       sum;
    int         i;

    for (i = 0; i + 4 <= count; i += 4)
        sums = vmlaq_f32(sums, vld1q_f32(a + i), vld1q_f32(b + i));
    sum = sum_lanes(sums);
    for (; i < count; i++)
        sum += a[i] * b[i];
    return sum;
}

static float neuron(const float *in, const float *weight, float bias, int count)
{
    float sum = bias + weighted_sum(in, weight, count);

    return (float)(2.0 / (exp((double)(sum * -2.0f)) + 1.0) - 1.0);
}

float aed_ann_score(float features[AED_FEATURES])
{
    const float *bias   = aed_ann_bias;
    const float *weight = aed_ann_weight;
    float        in[AED_FEATURES], out[AED_ANN_WIDTH];
    int          width = AED_FEATURES;
    int          layer, i;

    normalize(features);
    memcpy(in, features, sizeof(in));
    for (layer = 0; layer < AED_ANN_HIDDEN; layer++)
    {
        for (i = 0; i < AED_ANN_WIDTH; i++, weight += width)
            out[i] = neuron(in, weight, *bias++, width);
        width = AED_ANN_WIDTH;
        memcpy(in, out, sizeof(out));
    }
    return neuron(in, weight, *bias, width);
}
