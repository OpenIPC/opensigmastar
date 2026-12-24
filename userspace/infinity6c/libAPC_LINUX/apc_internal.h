#ifndef __APC_INTERNAL_H__
#define __APC_INTERNAL_H__

#include "AudioProcess.h"
#include "agc_internal.h"
#include "anr_internal.h"
#include "eq_internal.h"

#define APC_MAGIC    0x30513057
#define APC_CHANNELS 2
#define APC_POINTS   128
#define APC_BINS     (APC_POINTS + 1)

enum
{
    APC_AGC_LEVEL    = 1,
    APC_AGC_SPECTRUM = 2,
};

enum apc_dump
{
    APC_DUMP,
    APC_DUMP_ANR,
    APC_DUMP_EQ,
    APC_DUMP_AGC,
    APC_DUMP_COUNT,
};

struct apc_anr
{
    struct nr_state    nr[APC_CHANNELS];
    struct anr_adapter adapter[APC_CHANNELS];
};

struct apc_result
{
    float bins[APC_CHANNELS][2 * APC_BINS];
    float overlap[APC_CHANNELS][APC_POINTS];
};

struct apc_object
{
    unsigned int       magic;
    AudioProcessInit   init;
    AudioAnrConfig     anr_config;
    AudioEqConfig      eq_config;
    AudioHpfConfig     hpf_config;
    AudioAgcConfig     agc_config;
    int                initialized;
    int                configured;
    int                running;
    int                reduce_latency;
    int                handle_id;
    float              gain_db;
    float              gain;
    struct apc_anr *   anr;
    struct eq_state *  eq;
    struct agc_object *agc;
    struct eq_dump     dump[APC_DUMP_COUNT];
    struct eq_noise    noise;
    struct eq_line     line[APC_CHANNELS];
    short              frame[APC_CHANNELS][2 * APC_POINTS];
    short              processed[APC_CHANNELS][2 * APC_POINTS];
    short              direct[APC_CHANNELS][2 * APC_POINTS];
    short              reference[APC_CHANNELS][2 * APC_POINTS];
    float              overlap[APC_CHANNELS][APC_POINTS];
    float              work[2 * APC_BINS];
    struct apc_result  nr_result;
    struct apc_result  eq_result;
    struct audio_fft   fft;
};

#pragma GCC visibility push(hidden)

int apc_is_null(const struct apc_object *apc, const char *function);
int apc_not_ready(const struct apc_object *apc, int ready, const char *state, const char *function);
int apc_no_pointer(const void *pointer, const char *function);

ALGO_APC_RET apc_anr_error(ALGO_ANR_RET error);
ALGO_APC_RET apc_eq_error(ALGO_EQ_RET error);
ALGO_APC_RET apc_agc_error(ALGO_AGC_RET error);

#pragma GCC visibility pop

#endif
