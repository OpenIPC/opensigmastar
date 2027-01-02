#ifndef __APC_INTERNAL_H__
#define __APC_INTERNAL_H__

#include "AudioProcess.h"
#include "apc_common.h"

#define APC_VERSION_YEAR 0x2021
#define APC_VERSION_DATE 0x0423
#define APC_VERSION_TIME 0x0000
#define APC_MAGIC        0x30513057
#define AGC_KNEES        5

struct apc_level
{
    int   hop;
    int   blocks;
    float gain;
    float gain_max;
    float gain_min;
    float drop_max;
    float target;
    float peak_threshold;
    float gate;
    float gate_attenuation;
    int   hold;
    int   attack_time;
    int   release_time;
    int   raise_count;
    int   lower_count;
    int   gate_count;
    float curve_in[AGC_KNEES];
    float curve_out[AGC_KNEES];
};

struct apc_nr
{
    struct apc_ns      ns[APC_CHANNELS];
    struct apc_ns_work work;
};

struct apc_eq
{
    float gain[APC_BINS];
    float high_pass[APC_BINS];
};

struct apc_leveller
{
    unsigned int     samples;
    int              active;
    int16_t          history[APC_CHANNELS][APC_WINDOW];
    float            tail[APC_CHANNELS][APC_POINTS];
    struct apc_level level[APC_CHANNELS];
};

struct apc_object
{
    uint32_t             magic;
    int                  initialised;
    AudioProcessInit     init;
    AudioAnrConfig       anr;
    AudioEqConfig        eq;
    AudioHpfConfig       hpf;
    AudioAgcConfig       agc;
    int16_t              history[APC_CHANNELS][APC_WINDOW];
    float                frame[APC_WINDOW + 2];
    float                tail[APC_CHANNELS][APC_POINTS];
    float                nr_spectrum[APC_CHANNELS][APC_WINDOW + 2];
    float                nr_tail[APC_CHANNELS][APC_POINTS];
    int16_t              eq_result[APC_CHANNELS * APC_POINTS];
    struct apc_fft       fft;
    struct apc_nr *      noise;
    struct apc_eq *      filter;
    struct apc_leveller *leveller;
};

#pragma GCC visibility push(default)

float AGC_Process(struct apc_level *level, short *samples);

#pragma GCC visibility pop

#pragma GCC visibility push(hidden)

struct apc_object *apc_start(char *buffer, const AudioProcessInit *init, const AudioApcBufferConfig *enable,
                             const char *name, const char *init_name);
struct apc_object *apc_ready(void *handle, const char *kind, const char *dirty, const char *name);
int                apc_set_anr(struct apc_object *apc, const AudioAnrConfig *anr);
int                apc_set_eq(struct apc_object *apc, const AudioEqConfig *eq);
int                apc_set_hpf(struct apc_object *apc, const AudioHpfConfig *hpf);
int                apc_set_agc(struct apc_object *apc, const AudioAgcConfig *agc);

void apc_filter_channel(struct apc_object *apc, unsigned int channel, short *samples);
void apc_level_channel(struct apc_object *apc, unsigned int channel, short *samples);
void apc_count_samples(struct apc_object *apc);

int  apc_level_init(struct apc_level *level, IAA_APC_SAMPLE_RATE rate);
int  apc_level_set(struct apc_level *level, const AudioAgcConfig *agc);
void apc_adapt_high_pass(const float *gain, const float *spectrum, float *factor);

#pragma GCC visibility pop

#endif
