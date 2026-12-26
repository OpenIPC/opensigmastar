#ifndef __AGC_INTERNAL_H__
#define __AGC_INTERNAL_H__

#include "AudioAgcProcess.h"
#include "audio_common.h"
#include "audio_debug.h"

#define AGC_FRAME     128
#define AGC_WINDOW    (2 * AGC_FRAME)
#define AGC_BINS      (AGC_FRAME + 1)
#define AGC_CHANNELS  2
#define AGC_CURVE_MAX 20

struct agc_level
{
    int   hop;
    int   blocks;
    float gain;
    float gain_max;
    float gain_min;
    float gain_step;
    float drop_gain_max;
    float drop_threshold;
    float peak_threshold;
    float noise_gate;
    float attenuation;
    int   hold;
    int   attack_time;
    int   release_time;
    int   rise_count;
    int   fall_count;
    int   gate_count;
    float curve_input[AGC_CURVE_MAX];
    float curve_output[AGC_CURVE_MAX];
    float overlap[AGC_FRAME];
};

struct agc_band
{
    float        gain;
    float        level;
    float        target;
    int          end;
    int          gated;
    unsigned int rise_count;
    unsigned int fall_count;
    float        curve_input[_AGC_CR_NUM];
    float        curve_output[_AGC_CR_NUM];
};

struct agc_spectrum
{
    AudioAgcConfig  config;
    struct agc_band band[_AGC_FREQ_BAND_NUM];
    float           bin_gain[AGC_BINS];
    float           overlap[AGC_WINDOW];
};

struct agc_object
{
    uint32_t            magic;
    AudioAgcInit        init;
    AudioAgcConfig      config;
    int                 initialized;
    int                 configured;
    int                 running;
    int                 settled;
    unsigned int        sample_count;
    int                 handle_id;
    struct audio_debug  debug;
    int                 dump;
    FILE *              dump_in;
    FILE *              dump_out;
    int                 comfort_noise;
    struct audio_noise  noise;
    float               noise_power[AGC_CHANNELS][AGC_BINS];
    struct agc_level    level[AGC_CHANNELS];
    struct agc_spectrum spectrum[AGC_CHANNELS];
    int16_t             frame[AGC_CHANNELS][AGC_WINDOW];
    float               work[2 * AGC_BINS];
    float               analysis[2 * AGC_BINS];
    struct audio_fft    fft;
};

float AGC_Process(struct agc_level *level, const int16_t *samples);

#pragma GCC visibility push(hidden)

int agc_choose_hop(const AudioAgcInit *init);

ALGO_AGC_RET agc_check_config(const AudioAgcConfig *config);
ALGO_AGC_RET agc_check_curve(const short *input, const short *output, int count);
ALGO_AGC_RET agc_check_band_curve(const int *input, const int *output);
ALGO_AGC_RET agc_check_bands(const int *frequency, unsigned int sample_rate);

void agc_level_init(struct agc_level *level, int hop, int blocks);
void agc_level_config(struct agc_level *level, const AudioAgcConfig *config);
void agc_level_run(struct agc_object *agc, unsigned int channel, int16_t *audio);

void agc_spectrum_init(struct agc_spectrum *spectrum);
void agc_spectrum_config(struct agc_spectrum *spectrum, const AudioAgcConfig *config);
void agc_spectrum_set_bands(struct agc_spectrum *spectrum, const int *frequency, unsigned int sample_rate);
void agc_spectrum_set_curve(struct agc_band *band, const int *input, const int *output);
void agc_spectrum_process(struct agc_object *agc, unsigned int channel, const int16_t *frame, float *bins);
void agc_spectrum_run(struct agc_object *agc, unsigned int channel, int16_t *audio);

#pragma GCC visibility pop

#endif
