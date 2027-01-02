/* voice activity: by the level of a frame, or by the distance of its spectrum from the noise */
#pragma GCC optimize("fp-contract=off")

#include <math.h>
#include <string.h>

#include "apc.h"

#define SPECTRUM_FRAMES 4
#define HOLD_FRAMES     8
#define NOISE_FIRST     1.52587890625e-08f
#define NOISE_KEEP      0.95f
#define THRESHOLD_QUIET 6.0
#define THRESHOLD_LOUD  2.5
#define POWER_QUIET     -60
#define POWER_LOUD      -40

void vad_init(struct vad_state *vad)
{
    int i;

    vad->start_frames = vad->order;
    vad->hold         = HOLD_FRAMES;
    vad->points       = APC_WINDOW;
    vad->count        = 0;
    vad->order        = 9;
    vad->history      = 0;
    vad->speech       = 0;
    for (i = 0; i < APC_BINS; i++)
        vad->noise[i] = NOISE_FIRST;
}

void vad_restart(struct vad_state *vad)
{
    vad->count = 0;
    memset(vad->frames, 0, sizeof(vad->frames));
}

int vad_run_level(struct vad_state *vad, const int16_t *samples, int count, int threshold)
{
    int64_t sum = 0;
    int     i;

    for (i = 0; i < count; i++)
        sum += (int64_t)samples[i] * samples[i];
    vad->history >>= 1;
    if (sqrtf((float)(sum / count)) > agc_power_level(threshold))
        vad->history += 0x80;
    return __builtin_popcount(vad->history & 0xff) > 3;
}

static float first_threshold(struct vad_state *vad)
{
    double count = vad->count;
    float  high  = (float)(count + THRESHOLD_QUIET);
    int    quiet = agc_power_level(POWER_QUIET) * agc_power_level(POWER_QUIET);
    int    loud  = agc_power_level(POWER_LOUD) * agc_power_level(POWER_LOUD);
    float  power = 0;
    float  low;
    int    i;

    for (i = 0; i < APC_BINS; i++)
    {
        vad->noise[i] += vad->magnitude[i] / (float)vad->start_frames;
        power = audio_fused(power, vad->noise[i], vad->noise[i]);
    }
    power /= APC_BINS;
    if (power < quiet)
        return high;
    low = (float)(count + THRESHOLD_LOUD);
    if (power > loud)
        return low;
    return audio_fused(high, high - low, (float)(int)((power - quiet) / (float)(quiet - loud)));
}

static void measure(struct vad_state *vad, const float *spectrum)
{
    int i;

    vad->im[0]            = 0;
    vad->im[APC_FRAME]    = 0;
    vad->re[0]            = spectrum[0];
    vad->re[APC_FRAME]    = spectrum[1];
    vad->power[0]         = spectrum[0] * spectrum[0];
    vad->power[APC_FRAME] = spectrum[1] * spectrum[1];
    for (i = 1; i < APC_FRAME; i++)
    {
        vad->re[i]    = spectrum[2 * i] * (1.0f / 65536);
        vad->im[i]    = spectrum[2 * i + 1] * (1.0f / 65536);
        vad->power[i] = audio_fused(vad->im[i] * vad->im[i], vad->re[i], vad->re[i]);
    }
    for (i = 0; i < APC_BINS; i++)
        vad->magnitude[i] = sqrtf(vad->power[i]);
}

static float find_distance(struct vad_state *vad)
{
    int i, k;

    vad->distance = 0;
    for (i = 0; i < APC_BINS; i++)
    {
        float longest = 0;
        float ratio;

        vad->previous[i] = 0;
        for (k = 0; k < SPECTRUM_FRAMES; k++)
            if (!(vad->frames[k][i] < longest))
                longest = vad->frames[k][i];
        vad->longest[i] = longest;
        ratio           = longest / vad->noise[i];
        vad->distance   = ratio * ratio / APC_BINS + vad->distance;
    }
    if (vad->distance == 0)
        return 0;
    return (float)(log((double)vad->distance) / M_LN10 * 10.0);
}

static void learn_noise(struct vad_state *vad)
{
    int i;

    memcpy(vad->previous, vad->magnitude, sizeof(vad->previous));
    for (i = 0; i < APC_BINS; i++)
    {
        float magnitude = vad->magnitude[i];
        float noise     = audio_fused(magnitude, vad->noise[i] - magnitude, NOISE_KEEP);

        vad->noise[i] = (float)((double)noise + 1.52587890625e-08);
    }
}

int vad_run_spectrum(struct vad_state *vad, const float *spectrum)
{
    float distance;

    measure(vad, spectrum);
    if (vad->count <= vad->start_frames)
    {
        vad->count++;
        vad->threshold = first_threshold(vad);
        vad->speech    = 0;
        return 0;
    }

    memcpy(vad->frames[SPECTRUM_FRAMES - 1], vad->magnitude, sizeof(vad->magnitude));
    distance = find_distance(vad);
    /* not a number after a start in silence: the last answer stays */
    if (distance >= vad->threshold)
    {
        vad->count  = vad->hold;
        vad->speech = 1;
    }
    else if (distance < vad->threshold && vad->count > 0)
    {
        vad->count--;
        vad->speech = 1;
    }
    else if (distance < vad->threshold)
    {
        vad->count++;
        vad->speech = 0;
        learn_noise(vad);
    }
    memmove(vad->frames[0], vad->frames[1], (SPECTRUM_FRAMES - 1) * sizeof(vad->frames[0]));
    return vad->speech;
}
