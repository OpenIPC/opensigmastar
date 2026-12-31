#ifndef __APC_INTERNAL_H__
#define __APC_INTERNAL_H__

#include "AudioProcess.h"
#include "apc_common.h"

#ifndef APC_VERSION_DATE
#define APC_VERSION_DATE 0x1205
#endif
#ifndef APC_VERSION_YEAR
#define APC_VERSION_YEAR 0x2019
#endif
#define APC_VERSION_TIME 0x0000
#define APC_MAGIC        0x30513057

#ifdef SIGMASTAR_BUGS
#define AGC_FIRST_BLOCK
#define AGC_LOUD_RESTART
#endif

#define AGC_POINTS_MAX   APC_POINTS
#define AGC_CHANNELS_MAX 2
#define AGC_KNEES        5

struct apc_agc
{
    uint32_t     magic;
    int          initialised;
    AudioAgcInit init;
    int          gain;
    int          gain_max;
    int          gain_min;
    int          gain_init;
    int          drop_max;
    int          attack_time;
    int          release_time;
    int          raise_frames;
    int          lower_frames;
    int          raise_count;
    int          lower_count;
    int16_t      ratio_in[AGC_KNEES];
    int16_t      ratio_out[AGC_KNEES];
    int          target_db;
    int          gate_db;
    int          gate_level;
    unsigned int gate_attenuation;
#ifdef AGC_HISTORY
    int          applied;
    int          gated;
    int          block;
    unsigned int level;
    unsigned int quiet;
    int16_t      history[AGC_CHANNELS_MAX * AGC_POINTS_MAX];
#endif
};

struct apc_nr
{
    AudioAnrConfig     config;
    struct apc_ns      ns[APC_CHANNELS];
    struct apc_ns_work work;
};

struct apc_eq
{
    AudioEqConfig  config;
    AudioHpfConfig high_pass;
    float          gain[APC_BINS];
    float          high_pass_gain[APC_BINS];
};

struct apc_leveller
{
    unsigned int   enable;
    unsigned int   user_mode;
    unsigned int   samples;
#ifndef AGC_HISTORY
    int            active;
#ifdef AGC_FIRST_BLOCK
    int            block;
#endif
    int16_t        history[APC_CHANNELS][2 * AGC_POINTS_MAX];
    float          tail[APC_CHANNELS][AGC_POINTS_MAX];
#endif
    struct apc_agc agc[APC_CHANNELS];
};

struct apc_object
{
    uint32_t             magic;
    int                  initialised;
    AudioProcessInit     init;
    AudioApcBufferConfig enable;
    AudioVadConfig       vad;
    int                  vad_used;
    int                  dereverb_mode;
    int16_t              history[APC_CHANNELS][APC_WINDOW];
    float                frame[APC_CHANNELS][APC_WINDOW + 2];
    float                tail[APC_CHANNELS][APC_POINTS];
    struct apc_fft       fft;
    struct apc_nr *      nr;
    struct apc_eq *      eq;
    struct apc_leveller *leveller;
    float *              dereverb;
};

#pragma GCC visibility push(hidden)

int  apc_agc_check(const AudioAgcConfig *config);
void apc_agc_set(struct apc_agc *agc, const AudioAgcConfig *config);
void apc_agc_get(const struct apc_agc *agc, AudioAgcConfig *config);
void apc_agc_set_default(struct apc_agc *agc, int linked);
#ifdef AGC_HISTORY
void apc_agc_apply(struct apc_agc *agc, int16_t *samples);
#endif

#pragma GCC visibility pop

#endif
