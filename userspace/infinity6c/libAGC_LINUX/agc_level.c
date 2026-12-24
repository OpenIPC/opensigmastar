#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "agc_internal.h"
#include "audio_neon.h"

#define LEVEL_MIN     -120.0f
#define PEAK_MIN      -80.0f
#define DELTA_MIN     0.01f
#define ROUNDING      1.525879e-08f
#define GAIN_TO_POWER 0.05753203926323283

static const int16_t peak_level[] = {
    32767, 29203, 26027, 23197, 20674, 18426, 16422, 14636, 13044, 11626, 10361, 9234, 8230, 7335,
    6537,  5826,  5193,  4628,  4125,  3676,  3276,  2920,  2602,  2319,  2067,  1842, 1642, 1463,
    1304,  1162,  1036,  923,   823,   733,   653,   582,   519,   462,   412,   367,  327,  292,
    260,   231,   206,   184,   164,   146,   130,   116,   103,   92,    82,    73,   65,   58,
    51,    46,    41,    36,    32,    29,    26,    23,    20,    18,    16,    14,   13,   11,
    10,    9,     8,     7,     6,     5,     4,     3,     2,     1,     1,
};

#define PEAK_LEVELS (int)(sizeof(peak_level) / sizeof(peak_level[0]))

static void set_drop_threshold(struct agc_level *level, int db)
{
    int index = -db < PEAK_LEVELS ? -db : PEAK_LEVELS - 1;

    level->drop_threshold = db;
    level->peak_threshold = peak_level[index];
}

void agc_level_init(struct agc_level *level, int hop)
{
    memset(level, 0, sizeof(*level));
    level->hop    = hop;
    level->blocks = hop ? AGC_FRAME / hop : 0;
    set_drop_threshold(level, -3);
    level->noise_gate    = -60.0f;
    level->attack_time   = 1;
    level->release_time  = 1;
    level->drop_gain_max = 12.0f;
    level->gain_step     = 1.0f;
}

void agc_level_config(struct agc_level *level, const AudioAgcConfig *config)
{
    int i;

    set_drop_threshold(level, config->drop_gain_threshold);
    level->gain_max      = 2 * config->gain_info.gain_max;
    level->gain_min      = 2 * config->gain_info.gain_min;
    level->gain          = 2 * config->gain_info.gain_init;
    level->attenuation   = config->noise_gate_attenuation_db;
    level->noise_gate    = config->noise_gate_db;
    level->hold          = config->noise_gate_db >= 0;
    level->attack_time   = config->attack_time;
    level->release_time  = config->release_time;
    level->drop_gain_max = config->drop_gain_max;
    level->gain_step     = config->gain_step;
    for (i = 0; i < _AGC_CR_NUM; i++)
    {
        level->curve_input[i]  = config->compression_ratio_input[i];
        level->curve_output[i] = config->compression_ratio_output[i];
    }
}

static void set_gain(struct agc_level *level, float gain)
{
    if (gain > level->gain_max)
        gain = level->gain_max;
    if (gain < level->gain_min)
        gain = level->gain_min;
    level->gain = gain;
}

static float target_level(const struct agc_level *level, float db)
{
    const float *in  = level->curve_input;
    const float *out = level->curve_output;
    int          low = 0;
    int          high;

    while (low < AGC_CURVE_MAX - 2 && in[low + 1] < db)
        low++;
    high = low + 1;
    if (low == 0)
    {
        low  = 1;
        high = 0;
    }
    if (in[high] == in[low])
        return out[low];
    return out[low] + ((out[high] - out[low]) / (in[high] - in[low])) * (db - in[low]);
}

static float frame_level(const int16_t *samples, int count)
{
    float32x4_t sum = vdupq_n_f32(0.0f);
    float       rms, db;
    int         i;

    for (i = 0; i < count; i += 4)
    {
        float32x4_t v = vcvtq_f32_s32(vmovl_s16(vld1_s16(samples + i)));

        sum = vmlaq_f32(sum, v, v);
    }
    rms = (float)sqrt((double)(audio_sum_lanes(sum) / (float)count)) + ROUNDING;
    db  = (float)(log10((double)(rms * 3.051851e-05f)) * 20.0);
    if (db < LEVEL_MIN)
        return LEVEL_MIN;
    return db > 0.0f ? 0.0f : db;
}

static void close_gate(struct agc_level *level)
{
    if (level->hold)
        return;
    level->gate_count++;
    if (level->gain < 0.0f)
    {
        if (level->gate_count > level->attack_time)
        {
            level->gate_count = 0;
            set_gain(level, level->gain + 1.0f);
        }
    }
    else if (level->gain == 0.0f)
    {
        level->gate_count = 0;
    }
    else if (level->gate_count > level->release_time)
    {
        level->gate_count = 0;
        set_gain(level, level->gain - 1.0f);
    }
}

static void limit_peak(struct agc_level *level, int peak, float previous)
{
    float db = (float)(log10((double)(((float)peak + ROUNDING) * 3.0517578e-05f)) * 20.0);
    float drop;

    if (db < PEAK_MIN)
        db = PEAK_MIN;
    if (db > 0.0f)
        db = 0.0f;
    db   = level->drop_threshold - db;
    drop = db + db - previous;
    if (drop < -level->drop_gain_max)
        drop = -level->drop_gain_max;
    set_gain(level, level->gain + drop);
    level->rise_count = 0;
}

static void follow_target(struct agc_level *level, float delta)
{
    float step = level->gain_step;

    if (delta >= DELTA_MIN)
    {
        level->rise_count++;
        level->fall_count = 0;
    }
    else if (delta <= -DELTA_MIN)
    {
        level->fall_count++;
        level->rise_count = 0;
    }
    else
    {
        level->rise_count = 0;
        level->fall_count = 0;
    }
    if (level->rise_count >= level->release_time)
    {
        set_gain(level, level->gain + (delta < step ? delta : step));
        level->rise_count = 0;
    }
    if (level->fall_count >= level->attack_time)
    {
        set_gain(level, level->gain + (delta > -step ? delta : -step));
        level->fall_count = 0;
    }
}

static int find_peaks(const struct agc_level *level, const int16_t *samples, int *over)
{
    float factor    = (float)exp((double)level->gain * GAIN_TO_POWER);
    int   threshold = level->peak_threshold;
    int   scaled    = fabs((double)level->gain) > 1e-06;
    int   peak      = 0;
    int   i;

    *over = 0;
    for (i = 0; i < level->hop; i++)
    {
        int value = samples[i];

        if (abs(value) > peak)
            peak = abs(value);
        if (scaled)
            value = audio_to_sample(value * factor);
        if (abs(value) >= threshold)
            *over = 1;
    }
    return peak;
}

float AGC_Process(struct agc_level *level, const int16_t *samples)
{
    float previous, db;
    int   peak, over, gated;

    if (!level)
    {
        ALGO_ERR("AGCinst working buffer is NULL!");
        return -1.0f;
    }
    previous = level->gain;
    peak     = find_peaks(level, samples, &over);
    db       = frame_level(samples, level->hop);
    gated    = db <= level->noise_gate;
    if (gated)
    {
        close_gate(level);
        follow_target(level, 0.0f);
    }
    else
    {
        float target = target_level(level, db);

        if (target < level->noise_gate)
            target = level->noise_gate;
        follow_target(level, (target - db) + (target - db) - previous);
    }
    if (over)
        limit_peak(level, peak, previous);
    if (level->attenuation > 0.0f && gated)
        level->gain = (LEVEL_MIN - db) * (level->attenuation * 0.01f);
    return level->gain;
}

static void apply_window(float *samples, int hop)
{
    int step = AGC_FRAME / hop;
    int i;

    for (i = 0; i < hop; i++)
    {
        samples[i] *= audio_window[i * step];
        samples[hop + i] *= audio_window[(hop - i) * step];
    }
}

void agc_level_run(struct agc_object *agc, unsigned int channel, int16_t *audio)
{
    struct agc_level *level    = &agc->level[channel];
    int16_t *         frame    = agc->frame[channel];
    float *           work     = agc->work;
    unsigned int      channels = agc->init.channel;
    int               hop      = level->hop;
    int               block, i;

    for (block = 0; block < level->blocks; block++)
    {
        int16_t *samples = audio + block * hop * channels + channel;
        float    gain;

        memcpy(frame, frame + hop, hop * sizeof(*frame));
        for (i = 0; i < hop; i++)
            frame[hop + i] = samples[i * channels];
        gain = AGC_Process(level, frame + hop);
        for (i = 0; i < 2 * hop; i++)
            work[i] = frame[i];
        apply_window(work, hop);
        if (agc->settled)
            audio_scale(work, 2 * hop, (float)exp((double)(gain * 0.025f) * 2.302565619102082));
        apply_window(work, hop);
        for (i = 0; i < hop; i++)
            samples[i * channels] = audio_to_sample(work[i] + level->overlap[i]);
        memcpy(level->overlap, work + hop, hop * sizeof(*work));
    }
}
