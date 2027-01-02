#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "apc_internal.h"

#define LEVELS            81
#define DB_PER_OCTAVE     0x60625
#define RECIPROCAL_ROUNDS 6
#define CHANGE_MIN        0.03
#ifdef AGC_HISTORY
#define RATIO_RAISE       0x1199a
#define RATIO_LOWER       0xe665
#define LOUD_SAMPLE       22000
#define LOUD_COUNT        4
#define LIMIT_DB          (-6)
#define RAMP_RAISE        0xf1ad
#define RAMP_RAISE_STEP   0xe53
#define RAMP_LOWER        0x10f2b
#define RAMP_LOWER_STEP   0xf2b
#define LOG10_2           0x4d10
#define LOG2_E            0x17154
#else
#define RATIO_RAISE       0x107af
#define RATIO_LOWER       0xf850
#endif
#define MEASURED_MIN      4
#define GATE_DB           (-55)
#define GATE_DB_LINKED    (-50)
#define DROP_GAIN         55
#define DROP_GAIN_START   40

static const int16_t level_table[LEVELS] = {
    32767, 29203, 26027, 23197, 20674, 18426, 16422, 14636, 13044, 11626, 10361, 9234, 8230, 7335, 6537, 5826, 5193,
    4628,  4125,  3676,  3276,  2920,  2602,  2319,  2067,  1842,  1642,  1463,  1304, 1162, 1036, 923,  823,  733,
    653,   582,   519,   462,   412,   367,   327,   292,   260,   231,   206,   184,  164,  146,  130,  116,  103,
    92,    82,    73,    65,    58,    51,    46,    41,    36,    32,    29,    26,   23,   20,   18,   16,   14,
    13,    11,    10,    9,     8,     7,     6,     5,     4,     3,     2,     1,    1,
};

static const uint32_t exp2_fraction[16] = {
    0x16a09e6, 0x1306fe0, 0x1172b83, 0x10b5586, 0x1059b0d, 0x102c9a3, 0x10163da, 0x100b1af,
    0x10058c8, 0x1002c60, 0x100162f, 0x1000b17, 0x100058b, 0x10002c5, 0x1000162, 0x10000b1,
};

static int level_to_db(int level)
{
    int i;

    for (i = 0; i < LEVELS - 1; i++)
        if (level_table[i] <= level)
            break;
    return -i;
}

static int db_to_level(int db)
{
    if (db > 0)
        db = 0;
    if (db < 1 - LEVELS)
        db = 1 - LEVELS;
    return level_table[-db];
}

static int32_t multiply_q16(int32_t a, int32_t b)
{
    return (int32_t)(((int64_t)a * b) >> 16);
}

static int32_t to_q16(int value)
{
    return (int32_t)((uint32_t)value << 16);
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

static int32_t exp2_q16(int32_t x)
{
    uint32_t value = 0x10000;
    int      i;

    if (!x)
        return 0x10000;
    if (x < -0x100000)
        return 0;
    if (x >= 0xf0000)
        return INT32_MAX;
    for (i = 0; i < 16; i++)
        if (x & (0x8000 >> i))
            value = ((uint32_t)multiply_q16(value, exp2_fraction[i]) + 128) >> 8;
    return x < 0 ? value >> -(x >> 16) : value << (x >> 16);
}

static int curve(const struct apc_agc *agc, int db)
{
    const int16_t *in  = agc->ratio_in;
    const int16_t *out = agc->ratio_out;
    int            low = 1, high = 0;
    int32_t        slope;

    if (db > in[1])
    {
        low  = db <= in[2] ? 1 : db <= in[3] ? 2 : 3;
        high = low + 1;
    }
    slope = divide_q16(to_q16(out[high] - out[low]), to_q16(in[high] - in[low]));
    return (int32_t)((uint32_t)multiply_q16(to_q16(db - in[low]), slope) + (uint32_t)to_q16(out[low])) >> 16;
}

static void set_gain(struct apc_agc *agc, int gain)
{
    if (gain > agc->gain_max)
        gain = agc->gain_max;
    if (gain < agc->gain_min)
        gain = agc->gain_min;
    agc->gain = agc->init.dgain_enable ? gain : 0;
}

static int find_peak(const int16_t *samples, int count, int step)
{
    int peak = 0;
    int i;

    for (i = 0; i < count; i += step)
        if (abs(samples[i]) > peak)
            peak = abs(samples[i]);
    return peak;
}

static int32_t gain_factor(const struct apc_agc *agc)
{
    return exp2_q16(divide_q16(multiply_q16(to_q16(agc->gain), 0x7fff), DB_PER_OCTAVE));
}

#ifndef AGC_HISTORY
static int amplify(const struct apc_agc *agc, int32_t factor, int value)
{
    if (!agc->gain)
        return value;
    value = multiply_q16(value * 256, factor) >> 8;
    return value < INT16_MIN ? INT16_MIN : value > INT16_MAX ? INT16_MAX : value;
}

static int is_loud(const struct apc_agc *agc, const int16_t *samples, int count, int step)
{
    int32_t factor = gain_factor(agc);
    int     limit  = db_to_level(agc->target_db);
    int     i;

    for (i = 0; i < count; i += step)
        if (abs(amplify(agc, factor, samples[i])) >= limit)
            return 1;
    return 0;
}
#endif

static int wanted_level(const struct apc_agc *agc, int rms)
{
#ifdef AGC_HISTORY
    int db    = curve(agc, level_to_db(rms));
    int level = db_to_level(db < agc->target_db ? db : agc->target_db);
#else
    int level = db_to_level(curve(agc, level_to_db(rms)));
#endif

    return level < agc->gate_level ? agc->gate_level : level;
}

#ifdef AGC_RATIO
#ifdef AGC_FIXED_POINT
static int32_t sqrt_q16(int32_t value)
{
    int     shift = 0;
    int32_t estimate;

    if (!value)
        return 0;
    for (; value > 0x3ffffff; value >>= 2)
        shift++;
    for (; value < 0x1000000; value *= 4)
        shift--;
    estimate = (int32_t)(0x1p21 / sqrt((double)((value + 0x8000) >> 16)));
    if (value & 0xffff)
    {
        int32_t error = 0x600000 - multiply_q16((multiply_q16(value, estimate) + 16) >> 5, estimate);

        if (error < 0)
            error = 0;
        estimate = (multiply_q16((error + 16) >> 5, estimate) + 16) >> 6;
    }
    else
    {
        estimate = (estimate + 16) >> 5;
    }
    value = multiply_q16(value, estimate);
    return shift < 0 ? value >> -shift : value << shift;
}

static int integer_sqrt(int32_t value)
{
    int     shift = value ? 15 - __builtin_clz(value) : -17;
    int32_t root  = sqrt_q16(shift < 0 ? (int32_t)((uint32_t)value << -shift) : value >> shift);

    if (shift & 1)
        root = multiply_q16(root, 0x16a0a);
    shift = (shift - (shift & 1)) / 2;
    return (shift < 0 ? root >> -shift : root << shift) >> 8;
}

static int64_t level_ratio(int wanted, int measured)
{
    int     zeros = measured ? __builtin_clz(measured) : 32;
    int32_t reciprocal;

    if (zeros - (wanted ? __builtin_clz(wanted) : 32) > 12)
        return INT32_MAX >> 3;
    if (measured < MEASURED_MIN)
        return multiply_q16(wanted, INT32_MAX);
    reciprocal = zeros < 22 ? measured >> (22 - zeros) : measured << (zeros - 22);
    reciprocal = ((1 << 25) + reciprocal / 2) / reciprocal;
    return multiply_q16(wanted, zeros < 15 ? reciprocal >> (15 - zeros) : reciprocal << (zeros - 15));
}
#else
static int integer_sqrt(int32_t value)
{
    return (int)sqrt((double)value);
}

static int64_t level_ratio(int wanted, int measured)
{
    return measured < MEASURED_MIN ? (int64_t)wanted * INT32_MAX >> 16 : ((int64_t)wanted << 16) / measured;
}
#endif

static int compare_levels(int wanted, int measured)
{
    int64_t ratio = level_ratio(wanted, measured);

    return ratio >= RATIO_RAISE ? 1 : ratio <= RATIO_LOWER ? -1 : 0;
}

#ifdef AGC_HISTORY
static int wanted_change(struct apc_agc *agc)
{
    int32_t power = 0;
    int     rms, i;

    for (i = 0; i < AGC_POINTS_MAX; i++)
    {
        int value = agc->history[i * agc->init.channel];

        power += value * value >> 16;
    }
    rms        = integer_sqrt(divide_q16(power, AGC_POINTS_MAX));
    agc->level = divide_q16(rms, gain_factor(agc));
    if (agc->level > (unsigned int)agc->gate_level)
        return compare_levels(wanted_level(agc, agc->level), rms);

    agc->quiet++;
    agc->gated = 1;
    if ((agc->gain > 0 && agc->quiet > (unsigned int)agc->raise_frames) ||
        (agc->gain < 0 && agc->quiet > (unsigned int)agc->lower_frames))
    {
        agc->quiet = 0;
        set_gain(agc, agc->gain + (agc->gain > 0 ? -1 : 1));
    }
    return 0;
}

static int32_t log2_q16(int32_t value)
{
    int     exponent = 0;
    int32_t fraction;

    if (value == INT32_MIN)
        value = INT32_MAX;
    for (; value > 0x3ffffff; value >>= 1)
        exponent++;
    for (; value < 0x2000000; value *= 2)
        exponent--;
    fraction = divide_q16(multiply_q16(value & 0xffff, LOG2_E), value & ~0xffff);
    return (int32_t)(log2((double)(value >> 16)) * 65536.0) + fraction + exponent * 0x10000;
}

static int peak_to_db(int peak)
{
    return multiply_q16(log2_q16(to_q16(peak)), LOG10_2) * 20 >> 16;
}

void apc_agc_apply(struct apc_agc *agc, int16_t *samples)
{
    int     count  = agc->init.point_number * agc->init.channel;
    int     change = agc->gain - agc->applied;
    int     gain   = agc->gain;
    int32_t factor, step;
    int     i;

    if (!agc->init.dgain_enable)
        return;
    if (change)
    {
        factor = change == -1 ? RAMP_LOWER : RAMP_RAISE;
        step   = divide_q16(change == -1 ? -RAMP_LOWER_STEP : RAMP_RAISE_STEP, to_q16(agc->init.point_number));
        for (i = 0; i < count; i++)
        {
            int value = multiply_q16(samples[i], factor + i / agc->init.channel * step);

#ifndef SIGMASTAR_BUGS
            value = value < INT16_MIN ? INT16_MIN : value > INT16_MAX ? INT16_MAX : value;
#endif
            samples[i] = (int16_t)value;
        }
        agc->applied = agc->gain;
    }
    if (agc->gate_attenuation && agc->gated)
        gain = (int)(agc->gate_attenuation / 100) * (1 - LEVELS - level_to_db(agc->level >> 8));
    if (!gain)
        return;
    factor = exp2_q16(divide_q16(multiply_q16(to_q16(gain), 0x7fff), DB_PER_OCTAVE));
    for (i = 0; i < count; i++)
    {
        int value = multiply_q16(samples[i], factor);

        samples[i] = value < INT16_MIN ? INT16_MIN : value > INT16_MAX ? INT16_MAX : value;
    }
}
#else
static int wanted_change(const struct apc_agc *agc, const int16_t *samples, int count, int step, int *rms)
{
    int32_t factor = gain_factor(agc);
    int32_t power  = 0;
    int64_t sum    = 0;
    int     i;

    for (i = 0; i < count; i++)
    {
        int value = amplify(agc, factor, samples[i * step]);

        power += value * value >> 16;
        sum += samples[i] * samples[i];
    }
    power = divide_q16(power, count);
    *rms  = (int)(float)sqrt((double)((sum + power) / (2 * count)));
    if (*rms <= agc->gate_level)
        return 0;
    return compare_levels(wanted_level(agc, *rms), integer_sqrt(power));
}
#endif
#else
static int measure_rms(const int16_t *samples, int count)
{
    float sum = 0;
    int   i;

    for (i = 0; i < count; i++)
        sum += (float)(samples[i] * samples[i]);
    return (int)sqrt((double)(sum / (float)count));
}

static int wanted_change(const struct apc_agc *agc, const int16_t *samples, int count, int step, int *rms)
{
    (void)step;
    *rms = measure_rms(samples, count);
    if (*rms <= agc->gate_level)
        return 0;
    return (int)((double)(level_to_db(wanted_level(agc, *rms)) - level_to_db(*rms)) - agc->gain * 0.5);
}
#endif

static void follow(struct apc_agc *agc, int change)
{
    int raise, lower;

    agc->raise_count = change > CHANGE_MIN ? agc->raise_count + 1 : 0;
    agc->lower_count = change < -CHANGE_MIN ? agc->lower_count + 1 : 0;
    raise            = agc->raise_count >= agc->raise_frames;
    lower            = agc->lower_count >= agc->lower_frames;
    if (raise)
    {
        set_gain(agc, agc->gain + 1);
        agc->raise_count = 0;
    }
    if (lower)
    {
        set_gain(agc, agc->gain - 1);
        agc->lower_count = 0;
    }
}

unsigned int IaaAgc_GetBufferSize(void)
{
    return sizeof(struct apc_agc);
}

AGC_HANDLE IaaAgc_Init(char *working_buffer, AudioAgcInit *init)
{
    struct apc_agc *agc = (struct apc_agc *)working_buffer;

    if (!agc || !init)
    {
        ALGO_MSG("The AgcWorkingBuff or AudioAgcProcessStruct is NULL\t");
        return NULL;
    }
#ifdef AGC_HISTORY
    if (init->point_number != AGC_POINTS_MAX / 2 && init->point_number != AGC_POINTS_MAX)
        ALGO_ERR("[AGC] Point_length value error, point number should be %d or %d\t", AGC_POINTS_MAX / 2,
                 AGC_POINTS_MAX);
#else
    if (init->point_number != AGC_POINTS_MAX / 4 && init->point_number != AGC_POINTS_MAX / 2 &&
        init->point_number != AGC_POINTS_MAX)
        ALGO_ERR("[AGC] Point_length value error, point number should be %d, %d\t", AGC_POINTS_MAX / 2,
                 AGC_POINTS_MAX);
#endif
    else if (init->channel < 1 || init->channel > AGC_CHANNELS_MAX)
        ALGO_ERR("[AGC] Channel value error\t");
    else if ((unsigned int)init->dgain_enable > 1)
        ALGO_ERR("[AGC] Dgain_enable value error\t");
    else
    {
        ALGO_MSG("[AGC] The AudioAgcProcessStruct initial succeed\t");
        if (!audio_check_ic())
        {
            ALGO_MSG("[AGC] ****************** Warning!! IC version check wrong, disable AGC Lib "
                     "**********************\r");
            return NULL;
        }
        ALGO_MSG("[AGC] AGC IC check pass. ver.%04x.%04x.%04x\r", APC_VERSION_YEAR, APC_VERSION_DATE,
                 APC_VERSION_TIME);
        memset(agc, 0, sizeof(*agc));
        agc->magic        = APC_MAGIC;
        agc->init         = *init;
        agc->raise_frames = 1;
        agc->lower_frames = 1;
        agc->drop_max     = DROP_GAIN_START;
        agc->gate_db      = GATE_DB;
        agc->gate_level   = db_to_level(GATE_DB);
        agc->initialised  = 1;
        return agc;
    }
    ALGO_MSG("[AGC] The AudioAgcProcessStruct is NULL\t");
    return NULL;
}

#ifdef AGC_HISTORY
int IaaAgc_Run(AGC_HANDLE handle, short *samples)
{
    struct apc_agc *agc = handle;
    int             count, loud_samples, loud, change, i;
    int16_t *       block;

    if (!agc)
    {
        ALGO_ERR("AGC working buffer is NULL!");
        return -1;
    }
    if (!agc->initialised)
    {
        ALGO_ERR("Please initialize AGC first!");
        return -1;
    }
    count = agc->init.point_number * agc->init.channel;
    block = agc->history + agc->block * count;
    memcpy(block, samples, count * sizeof(*block));
    agc->gated = 0;
    apc_agc_apply(agc, block);
    for (i = loud_samples = 0; i < count; i += agc->init.channel)
        loud_samples += abs(block[i]) > LOUD_SAMPLE;
    loud = loud_samples >= LOUD_COUNT;
    if (++agc->block < AGC_POINTS_MAX / (int)agc->init.point_number)
    {
#ifdef AGC_LOUD_RESTART
        if (loud)
            agc->block = 0;
#endif
        return agc->gain_init;
    }
    agc->block = 0;
    follow(agc, wanted_change(agc));
    if (loud)
    {
        change = peak_to_db(db_to_level(LIMIT_DB)) - peak_to_db(find_peak(block, count, agc->init.channel));
        if (change < -agc->drop_max)
            change = -agc->drop_max;
        set_gain(agc, agc->gain + change);
        agc->raise_count = 0;
    }
    return agc->gain_init;
}
#else
int IaaAgc_Run(AGC_HANDLE handle, short *samples)
{
    struct apc_agc *agc = handle;
    int             points, step, applied, loud, rms, change;

    if (!agc)
    {
        ALGO_ERR("AGC working buffer is NULL!");
        return -1;
    }
    if (!agc->initialised)
    {
        ALGO_ERR("Please initialize AGC first!");
        return -1;
    }
    if (agc->magic != APC_MAGIC)
    {
        ALGO_ERR("The AGC Buffer is dirty!");
        return -1;
    }
    points  = agc->init.point_number;
    step    = agc->init.channel;
    applied = agc->gain;
    loud    = is_loud(agc, samples, points * step, step);
    change  = wanted_change(agc, samples, points, step, &rms);
    follow(agc, change);
    if (loud)
    {
        change = (agc->target_db - (level_to_db(find_peak(samples, points * step, step)) + 1)) * 2 - applied;
        if (change < -agc->drop_max)
            change = -agc->drop_max;
        set_gain(agc, agc->gain + change);
        agc->raise_count = 0;
    }
    if (agc->gate_attenuation && rms <= agc->gate_level)
        agc->gain = (int)(agc->gate_attenuation / 100) * (1 - LEVELS - level_to_db(rms >> 8));
    return agc->gain_init;
}
#endif

void IaaAgc_Release(AGC_HANDLE handle)
{
    struct apc_agc *agc = handle;

    agc->initialised = 0;
}

void IaaAgc_GetLibVersion(unsigned short *year, unsigned short *date, unsigned short *time)
{
    *year = APC_VERSION_YEAR;
    *date = APC_VERSION_DATE;
    *time = APC_VERSION_TIME;
}

static int is_db(int value)
{
    return value > -LEVELS && value <= 0;
}

int apc_agc_check(const AudioAgcConfig *config)
{
    const short *in  = config->compression_ratio_input;
    const short *out = config->compression_ratio_output;
    int          i;

    for (i = 0; i < AGC_KNEES; i++)
    {
        if (is_db(in[i]) && is_db(out[i]) && (!i || (in[i] >= in[i - 1] && out[i] >= out[i - 1])))
            continue;
        ALGO_ERR("compression_ratio value error\t");
        if (i)
            printf("%d, %d, %d, %d", in[i], out[i], in[i - 1], out[i - 1]);
        return -1;
    }
    if (config->drop_gain_max > 60)
        ALGO_ERR("DropGainMax is NULL\t");
    else if (!config->release_time)
        ALGO_ERR("ReleaseTime is NULL\t");
    else if (!config->attack_time)
        ALGO_ERR("AttactTime is NULL\t");
    else if (config->noise_gate_attenuation_db > 100)
        ALGO_ERR("noise_gate_attenuation_db is NULL\t");
    else if (!is_db(config->noise_gate_db))
        ALGO_ERR("NoiseGateDB is NULL\t");
    else if (!is_db(config->target_level_db))
        ALGO_ERR("TargetPowerDB is NULL\t");
    else if ((unsigned int)config->gain_info.gain_max > 60)
        ALGO_ERR("dB_info.max is NULL\t");
    else if (config->gain_info.gain_min < -20 || config->gain_info.gain_min > 30)
        ALGO_ERR("dB_info.min is NULL\t");
    else if (config->gain_info.gain_init < -20 || config->gain_info.gain_init > 60)
        ALGO_ERR("dB_info.init is NULL\t");
    else
        return 0;
    return -1;
}

void apc_agc_set(struct apc_agc *agc, const AudioAgcConfig *config)
{
    agc->gain_max  = config->gain_info.gain_max * 2;
    agc->gain_min  = config->gain_info.gain_min * 2;
    agc->gain_init = config->gain_info.gain_init * 2;
    agc->gain      = agc->gain_init;
    agc->drop_max  = config->drop_gain_max;
    memcpy(agc->ratio_in, config->compression_ratio_input, sizeof(agc->ratio_in));
    memcpy(agc->ratio_out, config->compression_ratio_output, sizeof(agc->ratio_out));
    agc->target_db        = config->target_level_db;
    agc->attack_time      = config->attack_time;
    agc->release_time     = config->release_time;
    agc->raise_frames     = config->release_time;
    agc->lower_frames     = config->attack_time;
    agc->gate_db          = config->noise_gate_db;
    agc->gate_level       = db_to_level(config->noise_gate_db);
    agc->gate_attenuation = config->noise_gate_attenuation_db;
}

void apc_agc_get(const struct apc_agc *agc, AudioAgcConfig *config)
{
    config->gain_info.gain_max  = agc->gain_max / 2;
    config->gain_info.gain_min  = agc->gain_min / 2;
    config->gain_info.gain_init = agc->gain_init / 2;
    config->drop_gain_max       = agc->drop_max;
    config->attack_time         = agc->attack_time;
    config->release_time        = agc->release_time;
    memcpy(config->compression_ratio_input, agc->ratio_in, sizeof(agc->ratio_in));
    memcpy(config->compression_ratio_output, agc->ratio_out, sizeof(agc->ratio_out));
    config->target_level_db           = agc->target_db;
    config->noise_gate_db             = agc->gate_db;
    config->noise_gate_attenuation_db = agc->gate_attenuation;
}

void apc_agc_set_default(struct apc_agc *agc, int linked)
{
    static const int16_t ratio[AGC_KNEES] = {-80, -60, -40, -20, 0};

    memset(agc->ratio_in, 0, sizeof(agc->ratio_in));
    memset(agc->ratio_out, 0, sizeof(agc->ratio_out));
    if (linked)
    {
        memcpy(agc->ratio_in, ratio, sizeof(ratio));
        memcpy(agc->ratio_out, ratio, sizeof(ratio));
    }
    agc->gain_max         = linked ? 40 : 30;
    agc->gain_min         = linked ? -20 : -10;
    agc->gain_init        = 0;
    agc->gain             = 0;
    agc->drop_max         = DROP_GAIN;
    agc->raise_frames     = linked ? 5 : 10;
    agc->lower_frames     = 1;
    agc->gate_db          = linked ? GATE_DB_LINKED : GATE_DB;
    agc->gate_level       = db_to_level(agc->gate_db);
    agc->gate_attenuation = 0;
}
