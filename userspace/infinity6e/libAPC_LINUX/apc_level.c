#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "apc_internal.h"

#define LEVELS         81
#define LEVEL_MIN      (-80.0f)
#define DB_PER_DOUBLE  6.024010181427002
#define SMALL          1.525879e-08f
#define DELTA_MIN      0.01f
#define TARGET_START   (-3)
#define GATE_START     (-60)
#define GATE_DEFAULT   (-50)
#define DROP_START     12
#define GAIN_DEFAULT   20

static const int16_t level_table[LEVELS] = {
    32767, 29203, 26027, 23197, 20674, 18426, 16422, 14636, 13044, 11626, 10361, 9234, 8230, 7335, 6537, 5826, 5193,
    4628,  4125,  3676,  3276,  2920,  2602,  2319,  2067,  1842,  1642,  1463,  1304, 1162, 1036, 923,  823,  733,
    653,   582,   519,   462,   412,   367,   327,   292,   260,   231,   206,   184,  164,  146,  130,  116,  103,
    92,    82,    73,    65,    58,    51,    46,    41,    36,    32,    29,    26,   23,   20,   18,   16,   14,
    13,    11,    10,    9,     8,     7,     6,     5,     4,     3,     2,     1,    1,
};

static void set_target(struct apc_level *level, int db)
{
    level->target         = db;
    level->peak_threshold = level_table[db > 0 ? 0 : db <= -LEVELS ? LEVELS - 1 : -db];
}

int apc_level_init(struct apc_level *level, IAA_APC_SAMPLE_RATE rate)
{
    level->hop = rate == IAA_APC_SAMPLE_RATE_8000    ? APC_POINTS / 4
                 : rate == IAA_APC_SAMPLE_RATE_16000 ? APC_POINTS / 2
                                                     : APC_POINTS;
    level->blocks = APC_POINTS / level->hop;
    set_target(level, TARGET_START);
    level->gate         = GATE_START;
    level->drop_max     = DROP_START;
    level->attack_time  = 1;
    level->release_time = 1;
    return 0;
}

static int is_db(int value)
{
    return value > -LEVELS && value <= 0;
}

static int check_config(const AudioAgcConfig *agc)
{
    const short *in  = agc->compression_ratio_input;
    const short *out = agc->compression_ratio_output;
    int          i;

    for (i = 0; i < AGC_KNEES; i++)
    {
        if (is_db(in[i]) && is_db(out[i]) && (!i || (in[i] >= in[i - 1] && out[i] >= out[i - 1])))
            continue;
        if (!i)
        {
            ALGO_ERR("[AGC] compression_ratio value error\t");
            return -1;
        }
        ALGO_ERR("[AGC] Compression_ratio value error!!!!\t");
        printf("[%s] %d, %d, %d, %d", "ALGO_MSG_MSG", in[i], out[i], in[i - 1], out[i - 1]);
        return -1;
    }
    if (agc->drop_gain_max > 60)
        ALGO_ERR("[AGC] DropGainMax value error\t");
    else if (!agc->release_time)
        ALGO_ERR("[AGC] ReleaseTime value error\t");
    else if (!agc->attack_time)
        ALGO_ERR("[AGC] AttactTime value error\t");
    else if (agc->noise_gate_attenuation_db > 100)
        ALGO_ERR("[AGC] noise_gate_attenuation_db value error\t");
    else if (agc->noise_gate_db < -80 || agc->noise_gate_db > 80)
        ALGO_ERR("[AGC] NoiseGateDB value error\t");
    else if (!is_db(agc->target_level_db))
        ALGO_ERR("[AGC] TargetPowerDB value error\t");
    else if ((unsigned int)agc->gain_info.gain_max > 60)
        ALGO_ERR("[AGC] dB_info.max value error\t");
    else if (agc->gain_info.gain_min < -20 || agc->gain_info.gain_min > 30)
        ALGO_ERR("[AGC] dB_info.min value error\t");
    else if (agc->gain_info.gain_init < -20 || agc->gain_info.gain_init > 60)
        ALGO_ERR("[AGC] dB_info.init value error\t");
    else
        return 0;
    return -1;
}

static void set_default(struct apc_level *level)
{
    static const float curve_in[AGC_KNEES]  = {-50, -30, -20, -10, -3};
    static const float curve_out[AGC_KNEES] = {-30, -20, -15, -5, -5};

    set_target(level, TARGET_START);
    level->gain_max         = 2 * GAIN_DEFAULT;
    level->gain_min         = 0;
    level->gain             = 0;
    level->drop_max         = DROP_START;
    level->gate             = GATE_DEFAULT;
    level->gate_attenuation = 0;
    level->hold             = 0;
    level->attack_time      = 1;
    level->release_time     = 1;
    memcpy(level->curve_in, curve_in, sizeof(curve_in));
    memcpy(level->curve_out, curve_out, sizeof(curve_out));
}

int apc_level_set(struct apc_level *level, const AudioAgcConfig *agc)
{
    int result = check_config(agc);
    int i;

    if (!agc->user_mode)
    {
        set_default(level);
        return result;
    }
    set_target(level, agc->target_level_db);
    level->gain_max         = 2 * agc->gain_info.gain_max;
    level->gain_min         = 2 * agc->gain_info.gain_min;
    level->gain             = 2 * agc->gain_info.gain_init;
    level->drop_max         = (int)agc->drop_gain_max;
    level->gate             = agc->noise_gate_db;
    level->gate_attenuation = (int)agc->noise_gate_attenuation_db;
    level->hold             = agc->noise_gate_db >= 0;
    level->attack_time      = agc->attack_time;
    level->release_time     = agc->release_time;
    for (i = 0; i < AGC_KNEES; i++)
    {
        level->curve_in[i]  = agc->compression_ratio_input[i];
        level->curve_out[i] = agc->compression_ratio_output[i];
    }
    return result;
}

static void set_gain(struct apc_level *level, float gain)
{
    if (gain > level->gain_max)
        gain = level->gain_max;
    if (gain < level->gain_min)
        gain = level->gain_min;
    level->gain = gain;
}

static int find_peak(const struct apc_level *level, const short *samples, int *loud)
{
    int   gain   = (int)level->gain;
    float factor = (float)pow(2.0, (double)gain * 0.5 / DB_PER_DOUBLE);
    int   limit  = (int)level->peak_threshold;
    int   peak   = 0;
    int   i;

    *loud = 0;
    for (i = 0; i < level->hop; i++)
    {
        int value = gain ? audio_to_sample(samples[i] * factor) : samples[i];

        if (abs(value) >= limit)
            *loud = 1;
        if (abs(samples[i]) > peak)
            peak = abs(samples[i]);
    }
    return peak;
}

static float measure_db(const short *samples, int count)
{
    float sum = 0;
    int   i;

    for (i = 0; i < count; i++)
        sum += (float)samples[i] * (float)samples[i];
    return (float)(log10((double)(sqrtf(sum / (float)count) / 32767.0f)) * 20.0);
}

static float wanted_db(const struct apc_level *level, float db)
{
    const float *in  = level->curve_in;
    const float *out = level->curve_out;
    int          low = 1, high = 0;
    float        wanted;

    if (db > in[1])
    {
        low  = db <= in[2] ? 1 : db <= in[3] ? 2 : 3;
        high = low + 1;
    }
    if (in[high] == in[low])
        wanted = out[low];
    else
        wanted = out[low] + (db - in[low]) * ((out[high] - out[low]) / (in[high] - in[low]));
    return wanted < level->gate ? level->gate : wanted;
}

static void close_gate(struct apc_level *level)
{
    if (level->hold)
        return;
    level->gate_count++;
    if (level->gain == 0 || level->gate_count <= (level->gain < 0 ? level->attack_time : level->release_time))
        return;
    level->gate_count = 0;
    set_gain(level, level->gain < 0 ? level->gain + 1.0f : level->gain - 1.0f);
}

static void follow(struct apc_level *level, float change)
{
    level->raise_count = change >= DELTA_MIN ? level->raise_count + 1 : 0;
    level->lower_count = change <= -DELTA_MIN ? level->lower_count + 1 : 0;
    if (level->raise_count >= level->release_time)
    {
        set_gain(level, level->gain + (change < 1.0f ? change : 1.0f));
        level->raise_count = 0;
    }
    if (level->lower_count >= level->attack_time)
    {
        set_gain(level, level->gain + (change > -1.0f ? change : -1.0f));
        level->lower_count = 0;
    }
}

static void drop_gain(struct apc_level *level, int peak, float previous)
{
    float db = (float)(log10((double)(((float)peak + SMALL) * 0x1p-15f)) * 20.0);
    float change;

    if (db > 0)
        db = 0;
    if (db < LEVEL_MIN)
        db = LEVEL_MIN;
    change = (level->target - db) * 2.0f - previous;
    if (change < -level->drop_max)
        change = -level->drop_max;
    set_gain(level, level->gain + change);
    level->raise_count = 0;
}

float AGC_Process(struct apc_level *level, short *samples)
{
    float previous, db, change = 0;
    int   peak, loud, gated;

    if (!level)
    {
        ALGO_ERR("AGCinst working buffer is NULL!");
        return -1.0f;
    }
    previous = level->gain;
    peak     = find_peak(level, samples, &loud);
    db       = measure_db(samples, level->hop);
    gated    = !(db > level->gate);
    if (gated)
        close_gate(level);
    else
        change = wanted_db(level, db) * 2.0f - (db + db) - previous;
    follow(level, change);
    if (loud)
        drop_gain(level, peak, previous);
    if (level->gate_attenuation > 0 && gated)
    {
        if (db < -120.0f)
            db = -120.0f;
        level->gain = (int)((LEVEL_MIN - db) * (level->gate_attenuation / 100.0f));
    }
    return level->gain;
}
