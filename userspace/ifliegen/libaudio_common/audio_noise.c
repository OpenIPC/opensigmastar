#include <math.h>

#include "audio_common.h"

#pragma GCC optimize("fp-contract=off")

#define AUDIO_BINS (AUDIO_FFT_POINTS / 2 + 1)

static float magnitude(const float *bin)
{
    return sqrtf(fmaf(bin[0], bin[0], bin[1] * bin[1]));
}

void audio_add_noise(struct audio_noise *state, float *spectrum, const float *power, float floor, float scale)
{
    float  max = magnitude(spectrum);
    float  min = max;
    double range;
    int    i;

    for (i = 1; i < AUDIO_BINS; i++)
    {
        float value = magnitude(spectrum + 2 * i);

        if (value > max)
            max = value;
        if (value < min)
            min = value;
    }
    range = 1.0 / ((double)(max - min) + 1e-10);
    for (i = 0; i < AUDIO_BINS; i++)
    {
        float *bin      = spectrum + 2 * i;
        float  noise    = power[i];
        float  gain     = 0;
        double relative = sqrt((double)fmaf(bin[0], bin[0], bin[1] * bin[1]));

        relative = (double)(float)((relative - (double)min) * range);
        if (relative < 0.9999)
            gain = (float)(0.9999 - relative);
        if (noise < floor)
            noise = floor;
        noise = (float)sqrt((double)(noise * gain));
        bin[0] = fmaf(scale * audio_noise_cos[state->index], noise, bin[0]);
        bin[1] -= scale * audio_noise_sin[state->index] * noise;
        if (state->index++ == AUDIO_NOISE_SAMPLES - 1)
        {
            state->index    = audio_noise_cos[state->position] & 0xff;
            state->position = (state->position + 1) % AUDIO_NOISE_SAMPLES;
        }
    }
}
