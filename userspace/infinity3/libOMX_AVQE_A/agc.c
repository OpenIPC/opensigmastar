/* automatic gain control */
#pragma GCC optimize("fp-contract=off")

#include <math.h>
#include <string.h>

#include "apc.h"
#include "audio_fix.h"

#define ALGO_WRN(fmt, ...) printf("[%s] %s" fmt "\n", "ALGO_MSG_WRN", "", ##__VA_ARGS__)

#define AGC_VERSION_YEAR 0x2017
#define AGC_VERSION_DATE 0x0926
#define AGC_VERSION_TIME 0x0000

#define AGC_FRAME      256
#define AGC_CHANNELS   4
#define FRAME_MS       16
#define POWER_MIN      -80
#define GAIN_LIMIT     60
#define CLIP_LEVEL     22000
#define CLIP_COUNT     16
#define PEAK_POWER     -6
#define FLAT_CREST     5
#define ONE            0x10000
#define LOG10_2        0x4d10
#define ROOT_2         0x16a0a
#define RATIO_LOUDER   0x1199a /* 1.1 */
#define RATIO_QUIETER  0xe665  /* 0.9 */

struct agc_state
{
    int     reserved0[4];
    int     level;
    int     peak;
    int     rms;
    int     quiet;
    int     target_flat;
    int     target_peaky;
    float   target;
    int     gate_power;
    int     gate_level;
    int     clipped;
    int     target_level;
    int     active;
    int     volume_max;
    int     volume_min;
    int     volume;
    int     volume_init;
    int     gain;
    int     last_gain;
    int     block;
    int     time;
    int     reserved1;
    int     restart;
    int     blocks;
    int     volume_start;
    int     up_time;
    int     finished;
    int     gate_enabled;
    float   step;
    int     digital;
    int     power;
    int     block_peak;
    int     louder;
    int     quieter;
    int     clip_level;
    int     drop_level;
    int     peaks[AGC_FRAME * 2];
    int     drop_max;
    int     points;
    int     initialized;
    int16_t frame[AGC_FRAME * AGC_CHANNELS];
    int16_t work[AGC_FRAME * AGC_CHANNELS];
};

/* 32767 * 10^(-i / 20), the small ones as SigmaStar rounded them */
static const int16_t power_levels[-POWER_MIN + 1] = {
    32767, 29203, 26027, 23197, 20674, 18426, 16422, 14636, 13044, 11626, 10361, 9234, 8230, 7335, 6537, 5826, 5193,
    4628,  4125,  3676,  3276,  2920,  2602,  2319,  2067,  1842,  1642,  1463,  1304, 1162, 1036, 923,  823,  733,
    653,   582,   519,   462,   412,   367,   327,   292,   260,   231,   206,   184,  164,  146,  130,  116,  103,
    92,    82,    73,    65,    58,    51,    46,    41,    36,    32,    29,    26,   23,   20,   18,   16,   14,
    13,    11,    10,    9,     8,     7,     6,     5,     4,     3,     2,     1,    1,
};

static int clamp_power(int power)
{
    if (power > 0)
        return 0;
    return power < POWER_MIN ? POWER_MIN : power;
}

/* largest sample at that power */
int agc_power_level(int power)
{
    return power_levels[-clamp_power(power)];
}

static int log10_of(int value)
{
    return fix_multiply(fix_log2(value * ONE), LOG10_2);
}

/* 20 * log10 to whole dB */
static int log_to_db(int log)
{
    return (int)(log * 20u) >> 16;
}

static void set_target_level(struct agc_state *agc, int power)
{
    agc->target_level = agc_power_level(power);
    if (agc->target_level < agc->gate_level)
        agc->target_level = agc->gate_level;
}

static void choose_target(struct agc_state *agc, int rms)
{
    int peak = 0;
    int i, crest, power;

    for (i = 0; i < agc->blocks; i++)
        if (agc->peaks[i] > peak)
            peak = agc->peaks[i];
    crest       = log_to_db((unsigned int)log10_of(peak) - log10_of(rms));
    power       = crest < FLAT_CREST ? agc->target_flat : agc->target_peaky;
    agc->target = power;
    set_target_level(agc, power);
}

static int root_mean(int mean)
{
    int zeros = mean ? __builtin_clz(mean) : 32;
    int shift = 15 - zeros;
    int root;

    if (zeros >= 15)
        root = mean << (zeros - 15);
    else
        root = (unsigned int)mean >> (15 - zeros);
    root = fix_root(root);
    if (shift & 1)
    {
        shift--;
        root = fix_multiply(root, ROOT_2);
    }
    root = shift < 0 ? root >> (-shift / 2) : root << (shift / 2);
    return root >> 8;
}

/* what is missing to the target level, 16.16 */
static int measure(struct agc_state *agc, const int16_t *samples, int channels)
{
    int64_t sum = 0;
    double  gain;
    int     i;

    agc->rms  = 0;
    agc->peak = samples[0];
    for (i = 0; i < AGC_FRAME; i++)
    {
        int sample = samples[channels < 2 ? i : 2 * i];
        int size   = sample < 0 ? -sample : sample;

        if (size > agc->peak)
            agc->peak = size;
        sum += (int64_t)sample * sample;
    }
    agc->rms = root_mean(sum / AGC_FRAME);

    gain = pow(10.0, (double)((float)agc->gain * agc->step) / 20.0);
    if (fix_multiply(agc->gate_level, (int)(gain * ONE)) > agc->rms)
    {
        agc->active = 0;
        agc->quiet  = 1;
        return ONE;
    }
    agc->active = 1;
    agc->level  = agc->rms;
    choose_target(agc, agc->rms);
    return fix_divide(agc->target_level, agc->level);
}

static void change_gain(struct agc_state *agc, int change)
{
    int wanted = agc->volume + agc->gain + change;
    int rest   = 0;

    if (wanted >= agc->volume_max)
        agc->volume = agc->volume_max;
    else if (wanted <= agc->volume_min)
        agc->volume = agc->volume_min;
    else
        agc->volume = wanted;
    rest = wanted - agc->volume;
    if (rest > GAIN_LIMIT)
        rest = GAIN_LIMIT;
    else if (rest < -GAIN_LIMIT)
        rest = -GAIN_LIMIT;
    agc->gain = rest * agc->digital;
}

static void follow_target(struct agc_state *agc, int ratio)
{
    if (ratio >= RATIO_LOUDER)
        agc->louder++;
    else
        agc->louder = 0;
    if (ratio <= RATIO_QUIETER)
        agc->quieter++;
    else
        agc->quieter = 0;

    if (ratio > RATIO_QUIETER && agc->restart && agc->louder)
    {
        change_gain(agc, 1);
        agc->restart = 0;
    }
    else if (agc->louder >= agc->time && !agc->clipped)
    {
        change_gain(agc, 1);
    }
    if (agc->quieter >= agc->time)
    {
        change_gain(agc, -1);
        agc->restart = 1;
    }
    if (agc->clipped)
    {
        int peak = log_to_db(log10_of(agc->block_peak));
        int drop = log_to_db(log10_of(agc->drop_level)) - peak;

        if (drop < -agc->drop_max)
            drop = -agc->drop_max;
        change_gain(agc, drop);
        agc->louder = 0;
    }
}

static int find_clipping(struct agc_state *agc, const int16_t *samples, int channels)
{
    int count = 0;
    int i;

    agc->block_peak = 0;
    for (i = 0; i < agc->points; i++)
    {
        int size = samples[i * channels];

        if (size < 0)
            size = -size;
        if (size > agc->block_peak)
            agc->block_peak = size;
        if (size > agc->clip_level)
            count++;
    }
    agc->peaks[agc->block] = agc->block_peak;
    return count > CLIP_COUNT;
}

static void ramp_gain(const struct agc_state *agc, int16_t *samples, int change, int channels)
{
    float first, step;
    int   i, k;

    if (!change)
        return;
    first = (float)pow(10.0, (double)-(agc->step * (float)change) / 20.0);
    step  = (float)((1.0 - (double)first) / (double)(float)agc->points);
    for (i = 0; i < agc->points; i++, samples += channels)
    {
        float gain = audio_fused(first, i, step);

        for (k = 0; k < 2 && k < channels; k++)
            samples[k] = audio_clip((int)((float)samples[k] * gain));
    }
}

void agc_apply(AGC_HANDLE handle, short *samples, int channels)
{
    struct agc_state *agc = handle;
    int               factor;
    int               i, k;

    if (!agc->digital)
        return;
    ramp_gain(agc, samples, agc->gain - agc->last_gain, channels);
    agc->last_gain = agc->gain;
    if (!agc->gain)
        return;
    factor = (int)(pow(10.0, (double)agc->gain * (double)agc->step / 20.0) * ONE);
    for (i = 0; i < agc->points; i++, samples += channels)
        for (k = 0; k < 2 && k < channels; k++)
            samples[k] = audio_clip(fix_multiply(samples[k], factor));
}

unsigned int IaaAgc_GetBufferSize(void)
{
    return sizeof(struct agc_state);
}

void IaaAgc_GetLibVersion(unsigned short *year, unsigned short *date, unsigned short *time)
{
    *year = AGC_VERSION_YEAR;
    *date = AGC_VERSION_DATE;
    *time = AGC_VERSION_TIME;
}

int IaaAgc_SetTargetPowerIndB(AGC_HANDLE handle, int power)
{
    struct agc_state *agc = handle;
    char              text[32];

    agc->target_flat  = clamp_power(power);
    agc->target_peaky = clamp_power(agc->target_flat - 6);
    agc->target       = agc->target_flat;
    set_target_level(agc, agc->target_flat);
    snprintf(text, sizeof(text), "%f dB", (double)agc->target);
    algorithm_profile_text(PROFILE_AGC_TARGET, text);
    return agc->target_flat;
}

int IaaAgc_GetDGain(AGC_HANDLE handle)
{
    struct agc_state *agc = handle;

    return agc->digital == 1 ? agc->gain : 0;
}

void IaaAgc_SetNoiseGateEnable(AGC_HANDLE handle, int enable)
{
    struct agc_state *agc = handle;

    agc->gate_enabled = enable;
    if (!enable)
        agc->gate_level = 1;
}

int IaaAgc_SetNoiseGateIndB(AGC_HANDLE handle, int power)
{
    struct agc_state *agc = handle;

    agc->gate_power = clamp_power(power);
    return agc->gate_power;
}

int IaaAgc_SetDownGainTimeX16(AGC_HANDLE handle, int time)
{
    struct agc_state *agc = handle;

    agc->time = time;
    return time << 4;
}

int IaaAgc_SetUpGainTimeX16(AGC_HANDLE handle, int time)
{
    struct agc_state *agc = handle;

    agc->time    = time;
    agc->up_time = time * 2 < 64 ? 64 : time * 2 + 1;
    return time << 4;
}

void IaaAgc_SetInputLenInMs(AGC_HANDLE handle, int length)
{
    struct agc_state *agc = handle;

    if (length < 1 || length > FRAME_MS)
        return;
    agc->blocks = FRAME_MS / length;
    agc->points = AGC_FRAME / agc->blocks;
}

static int is_power_of_two(int value)
{
    if (value && !(value & (value - 1)))
        return 1;
    ALGO_ERR("AGC input point :%d must be power of 2", value);
    return 0;
}

void IaaAgc_SetInputPts(AGC_HANDLE handle, int points)
{
    struct agc_state *agc   = handle;
    int               valid = points && !(points & (points - 1));

    if (points > AGC_FRAME)
    {
        ALGO_WRN("AGC input point must less than %d", AGC_FRAME);
        points = AGC_FRAME;
    }
    if (!valid)
    {
        ALGO_ERR("AGC input point :%d must be power of 2", points);
        return;
    }
    agc->points = points;
    agc->blocks = AGC_FRAME / points;
}

void IaaAgc_SetVolume(AGC_HANDLE handle, AgcVolume *volume)
{
    struct agc_state *agc = handle;

    agc->volume_max   = volume->max;
    agc->volume_min   = volume->min;
    agc->volume_init  = volume->init;
    agc->volume_start = volume->init;
}

void IaaAgc_SetDropGainmax(AGC_HANDLE handle, int drop)
{
    struct agc_state *agc = handle;

    agc->drop_max = drop;
}

AGC_HANDLE IaaAgc_Init(char *workingBufferAddress, AgcVolume *volume, int digital)
{
    struct agc_state *agc = (struct agc_state *)workingBufferAddress;

    if (!audio_check_ic())
    {
        printf("[AGC] ****************** Warning!! IC version check wrong, disable AGC Lib **********************\r\n");
        return NULL;
    }
    printf("[AGC] AGC IC check pass. ver.%04x.%04x.%04x\r\n", AGC_VERSION_YEAR, AGC_VERSION_DATE, AGC_VERSION_TIME);
    fix_init();
    IaaAgc_SetVolume(agc, volume);
    agc->level        = 0;
    agc->rms          = 0;
    agc->quiet        = 0;
    agc->gate_power   = -55;
    agc->gate_level   = 1;
    agc->clipped      = 0;
    agc->active       = 0;
    agc->volume       = agc->volume_init;
    agc->gain         = 0;
    agc->last_gain    = 0;
    agc->block        = 0;
    agc->restart      = 1;
    agc->finished     = 1;
    agc->gate_enabled = 0;
    agc->step         = 0.5f;
    agc->digital      = digital;
    agc->power        = -15;
    agc->block_peak   = 0;
    agc->louder       = 0;
    agc->quieter      = 0;
    agc->clip_level   = CLIP_LEVEL;
    agc->drop_level   = agc_power_level(PEAK_POWER);
    memset(agc->frame, 0, sizeof(agc->frame));
    memset(agc->work, 0, sizeof(agc->work));
    agc->target_flat  = PEAK_POWER;
    agc->target_peaky = agc->power;
    IaaAgc_SetUpGainTimeX16(agc, 1);
    IaaAgc_SetDownGainTimeX16(agc, 1);
    IaaAgc_SetInputLenInMs(agc, 1);
    IaaAgc_SetDropGainmax(agc, 60);
    algorithm_profile_open();
    algorithm_profile_text(PROFILE_AGC_STATUS, "succeed");
    agc->initialized = 1;
    return agc;
}

int IaaAgc_Run(AGC_HANDLE handle, short *samples, int channels)
{
    struct agc_state *agc = handle;
    unsigned int      size;

    if (!agc)
    {
        ALGO_ERR("AGC working buffer is NULL!");
        return -1;
    }
    if (!agc->initialized)
    {
        ALGO_ERR("Please initialize AGC first!");
        return -1;
    }
    if (agc->points > AGC_FRAME)
    {
        ALGO_WRN("AGC input point must less than %d", AGC_FRAME);
        return -1;
    }
    if (!is_power_of_two(agc->points) || channels < 1 || channels > AGC_CHANNELS)
        return -1;

    size          = agc->points * channels;
    agc->clipped  = 0;
    agc->finished = 0;
    agc->quiet    = 0;
    if (agc->gate_enabled)
        agc->gate_level = agc_power_level(agc->gate_power);
    memcpy(agc->work, samples, size * sizeof(*samples));
    agc_apply(agc, agc->work, channels);
    memcpy(agc->frame + agc->block * size, agc->work, size * sizeof(*samples));
    agc->clipped = find_clipping(agc, agc->work, channels);
    agc->block++;
    if (agc->block >= agc->blocks)
    {
        follow_target(agc, measure(agc, agc->frame, channels));
        agc->block = 0;
    }
    else if (agc->clipped)
    {
        agc->block = 0;
    }
    agc->finished = 1;
    return agc->volume;
}

void IaaAgc_Release(AGC_HANDLE handle)
{
    struct agc_state *agc = handle;

    algorithm_profile_close();
    agc->initialized = 0;
}
