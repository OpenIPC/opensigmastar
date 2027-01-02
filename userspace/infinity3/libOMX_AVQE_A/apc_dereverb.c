/* estimate of the reverberation from the difference of two microphones */
#pragma GCC optimize("fp-contract=off")

#include <math.h>
#include <string.h>

#include "apc.h"

#define START_FRAMES 4
#define FRAMES_MAX   0x40000000
#define KEEP         0.9f
#define POWER_SCALE  (1.0f / 65536 / 65536)
#define STEP         0.2f
#define LEVEL_HIGH   500.0f
#define LEVEL_LOW    300.0f
#define DECAY_FRAMES 60

static float smooth(float power, float energy)
{
    power = audio_fused(power, -energy, POWER_SCALE) * KEEP;
    return audio_fused(power, energy, POWER_SCALE);
}

static void smooth_power(float *power, const float *spectrum)
{
    int i;

    power[0]         = smooth(power[0], spectrum[0] * spectrum[0]);
    power[APC_FRAME] = smooth(power[APC_FRAME], spectrum[1] * spectrum[1]);
    for (i = 1; i < APC_FRAME; i++)
    {
        float re = spectrum[2 * i];
        float im = spectrum[2 * i + 1];

        power[i] = smooth(power[i], audio_fused(im * im, re, re));
    }
}

static void adapt(struct dereverb_state *dereverb, float *reverb)
{
    float sum = 0;
    int   i;

    for (i = 0; i < APC_BINS; i++)
        sum = audio_fused(sum, dereverb->side_power[i], dereverb->side_power[i]);
    if (dereverb->frames < START_FRAMES)
    {
        memset(reverb, 0, APC_BINS * sizeof(*reverb));
        return;
    }
    for (i = 0; i < APC_BINS; i++)
    {
        float expected = dereverb->weight[i] * dereverb->side_power[i];
        float step     = STEP / (sum + 10 * POWER_SCALE);

        reverb[i]           = (float)(sqrt((double)expected) * 65536.0);
        dereverb->weight[i] = audio_fused(dereverb->weight[i], dereverb->side_power[i],
                                          (dereverb->near_power[i] - expected) * step);
    }
}

/* a loud sound that ends lets the weights decay */
static void decay(struct dereverb_state *dereverb, float level)
{
    int i;

    if (level > LEVEL_HIGH)
    {
        dereverb->countdown = 0;
        dereverb->loud      = 1;
        return;
    }
    if (level < LEVEL_LOW && dereverb->loud == 1)
    {
        dereverb->loud      = 0;
        dereverb->countdown = DECAY_FRAMES;
    }
    if (dereverb->countdown <= 0)
        return;
    for (i = 0; i < APC_BINS; i++)
        dereverb->weight[i] = dereverb->weight[i] * 58.0f * (1.0f / 64);
    dereverb->countdown--;
}

void dereverb_run(struct dereverb_state *dereverb, float level, const float *near, const float *side, float *reverb)
{
    if (dereverb->frames < FRAMES_MAX)
        dereverb->frames++;
    smooth_power(dereverb->near_power, near);
    adapt(dereverb, reverb);
    if (dereverb->frames >= START_FRAMES)
        decay(dereverb, level);
    smooth_power(dereverb->side_power, side);
}
