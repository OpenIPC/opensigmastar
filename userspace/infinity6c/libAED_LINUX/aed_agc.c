#include <math.h>
#include <stdlib.h>

#include "aed_internal.h"

#define DB_PER_OCTAVE     0x60625
#define GAIN_MAX          40
#define GAIN_DROP_MAX     60
#define TARGET_DB         (-20)
#define GATE_DB           (-40)
#define KNEE_LOW_IN       (-60)
#define KNEE_LOW_OUT      (-45)
#define KNEE_HIGH_IN      (-30)
#define KNEE_HIGH_OUT     (-18)
#define RECIPROCAL_ROUNDS 6

int aed_level_to_db(int level)
{
    int i;

    for (i = 0; i < AED_LEVELS - 1; i++)
        if (aed_level[i] <= level)
            break;
    return -i;
}

int aed_db_to_level(int db)
{
    if (db > 0)
        db = 0;
    if (db < 1 - AED_LEVELS)
        db = 1 - AED_LEVELS;
    return aed_level[-db];
}

static int32_t multiply_q16(int32_t a, int32_t b)
{
    return (int32_t)(((int64_t)a * b) >> 16);
}

static int32_t divide_q16(int32_t a, int32_t b)
{
    int32_t  size       = abs(b);
    uint32_t reciprocal = UINT32_MAX;
    int      i;

    for (i = size; i; i >>= 1)
        reciprocal >>= 1;
    for (i = 0; i < RECIPROCAL_ROUNDS; i++)
        reciprocal = multiply_q16(reciprocal, 0x20000 - multiply_q16(size, reciprocal));
    return multiply_q16(a, b < 0 ? -(int32_t)reciprocal : (int32_t)reciprocal);
}

static int32_t exp2_q16(uint32_t x)
{
    uint32_t value = 0x10000;
    int      i;

    for (i = 0; i < 16; i++)
        if (x & (0x8000 >> i))
            value = ((uint32_t)multiply_q16(value, aed_exp2_fraction[i]) + 128) >> 8;
    return value << (x >> 16);
}

static int curve(int db)
{
    int     in    = db <= KNEE_HIGH_IN ? KNEE_LOW_IN : KNEE_HIGH_IN;
    int     out   = db <= KNEE_HIGH_IN ? KNEE_LOW_OUT : KNEE_HIGH_OUT;
    int     rise  = db <= KNEE_HIGH_IN ? KNEE_HIGH_OUT - KNEE_LOW_OUT : -KNEE_HIGH_OUT;
    int32_t slope = divide_q16(rise * 0x10000, 30 * 0x10000);

    return (multiply_q16((db - in) * 0x10000, slope) + out * 0x10000) >> 16;
}

static int block_rms(const int16_t *block)
{
    float32x4_t sums = vdupq_n_f32(0);
    int         i;

    for (i = 0; i < AGC_BLOCK; i += 8)
    {
        int16x8_t   x    = vld1q_s16(block + i);
        float32x4_t low  = vcvtq_f32_s32(vmull_s16(vget_low_s16(x), vget_low_s16(x)));
        float32x4_t high = vcvtq_f32_s32(vmull_s16(vget_high_s16(x), vget_high_s16(x)));

        sums = vaddq_f32(sums, vaddq_f32(high, low));
    }
    return (int)sqrt((double)(sum_lanes(sums) / AGC_BLOCK));
}

static int clamp_gain(int gain)
{
    return gain < 0 ? 0 : gain > GAIN_MAX ? GAIN_MAX : gain;
}

static int wanted_change(struct aed_agc *agc, const int16_t *block)
{
    int gate = aed_db_to_level(GATE_DB);
    int rms  = block_rms(block);
    int db, level;

    if (rms <= gate)
    {
        agc->quiet++;
        if (agc->gain > 0 && agc->quiet > 1)
        {
            agc->gain  = clamp_gain(agc->gain - 1);
            agc->quiet = 0;
        }
        return 0;
    }
    db    = aed_level_to_db(rms);
    level = aed_db_to_level(curve(db));
    if (level < gate)
        level = gate;
    return (int)((double)(aed_level_to_db(level) - db) - agc->gain * 0.5);
}

void aed_agc_process(struct aed_agc *agc, const int16_t *block)
{
    int     applied = agc->gain;
    int32_t factor  = exp2_q16(divide_q16(multiply_q16(applied * 0x10000, 0x7fff), DB_PER_OCTAVE));
    int     limit   = aed_db_to_level(TARGET_DB);
    int     peak    = 0;
    int     loud    = 0;
    int     change, i;

    for (i = 0; i < AGC_BLOCK; i++)
    {
        int out = block[i];

        if (applied)
            out = saturate16(multiply_q16(out * 256, factor) >> 8);
        loud |= abs(out) >= limit;
        if (abs(block[i]) > peak)
            peak = abs(block[i]);
    }

    change = wanted_change(agc, block);
    if (change)
        agc->gain = clamp_gain(agc->gain + (change > 0 ? 1 : -1));
    if (loud)
    {
        change = (TARGET_DB - (aed_level_to_db(peak) + 1)) * 2 - applied;
        if (change < -GAIN_DROP_MAX)
            change = -GAIN_DROP_MAX;
        agc->gain = clamp_gain(agc->gain + change);
    }
}

float aed_agc_factor(const struct aed_agc *agc)
{
    return (float)exp((double)((float)agc->gain * 0.025f) * 3.3219 * 0.6931471805599453);
}
