#ifndef __ANR_INTERNAL_H__
#define __ANR_INTERNAL_H__

#include <stdint.h>
#include <stdio.h>

#include "AudioAnrProcess.h"
#include "audio_common.h"
#include "nr_network.h"

#define ANR_POINTS       128
#define ANR_CHANNEL_MAX  2
#define ANR_BANDS        7
#define ANR_BAND_LIMITS  6
#define ANR_MODE_WEBRTC  0
#define ANR_MODE_NN      5
#define ANR_FILTER_TAPS  50
#ifdef CHIP_IFORD
#define ANR_VERSION "2024.0329.0000"
#else
#define ANR_VERSION "2023.1107.0000"
#endif
#define NR_BINS          129
#define NR_HISTOGRAM     1000
#define NR_MINIMA        8
#define NR_CONVOLVE_TAPS 32

struct anr_filter
{
    int   up;
    int   down;
    float line[ANR_FILTER_TAPS + 2 * ANR_POINTS];
};

struct anr_resampler
{
    int               sample_rate;
    int               odd;
    int               ready;
    struct anr_filter input;
    struct anr_filter output;
};

#ifdef CHIP_IFORD
struct nr_tracker
{
    int   average_frames;
    float eta;
    float alpha_presence;
    float alpha_prior;
    float alpha_noise;
};

struct nr_detector
{
    int   enable;
    int   frames;
    int   lag;
    float deviation;
    float influence;
};

struct nr_parameters
{
    float              prior_weight;
    float              pause_limit;
    int                model_window;
    int                window;
    float              minimum_bias;
    float              power_ratio;
    float              smooth_ratio;
    float              absence_ratio;
    float              alpha_power;
    float              alpha_noise;
    float              alpha_average;
    float              alpha_prior;
    float              mode3_ratio;
    float              mode3_alpha_presence;
    struct nr_tracker  mode4;
    struct nr_tracker  mode5;
    float              network_lowest;
    float              network_exponent;
    float              network_alpha;
    int                farfield;
    int                farfield_bound;
    float              farfield_alpha[2];
    float              farfield_delta[3];
    struct nr_detector sinetone;
};
#else
struct nr_parameters
{
    int   window;
    float minimum_bias;
    float power_ratio;
    float smooth_ratio;
    float absence_ratio;
    float alpha_power;
    float alpha_noise;
    float alpha_average;
    float alpha_prior;
    float mode3_ratio;
    float mode3_alpha_presence;
    int   average_frames;
    float eta_optimum;
    float alpha_presence;
    float mode4_alpha_prior;
    float mode4_alpha_noise;
    int   farfield;
    int   bound[2];
    float alpha[2];
    float delta[2];
};
#endif

struct nr_webrtc
{
    float    density[NR_BINS];
    float    log_quantile[NR_BINS];
    float    quantile[NR_BINS];
    int      quantile_count;
    int      quantile_updates;
    float    quantile_step;
    float    gain[NR_BINS];
    float    previous_gain[NR_BINS];
    float    overdrive[NR_BINS];
    float    floor[NR_BINS];
    float    previous_noise[NR_BINS];
    float    previous_magnitude[NR_BINS];
#ifdef CHIP_IFORD
    float    magnitude[NR_BINS];
    int      keep_level;
#endif
    float    log_ratio[NR_BINS];
    float    pause[NR_BINS];
    float    prior;
    float    ratio;
    float    flatness;
    float    difference;
    float    energy_mean;
    float    energy_sum;
    float    magnitude_sum;
    float    threshold_ratio;
    float    threshold_flatness;
    float    threshold_difference;
    float    weight_ratio;
    float    weight_flatness;
    float    weight_difference;
    int      window_left;
    int      histogram_ratio[NR_HISTOGRAM];
    int      histogram_flatness[NR_HISTOGRAM];
    int      histogram_difference[NR_HISTOGRAM];
    int      quiet_frames;
};

struct nr_webrtc_work
{
    float magnitude[NR_BINS];
    float log_magnitude[NR_BINS];
    float noise[NR_BINS];
    float gain[NR_BINS];
    float post[NR_BINS];
    float prior[NR_BINS];
    float speech[NR_BINS];
    float previous[NR_BINS];
};

enum nr_average
{
    AVERAGE        = 0,
    AVERAGE_MEAN   = NR_BINS,
    AVERAGE_PEAK   = AVERAGE_MEAN + 1,
    AVERAGE_END    = AVERAGE_PEAK + 1,
    AVERAGE_START  = AVERAGE_END + 1,
    AVERAGE_LOW    = AVERAGE_START + 1,
    AVERAGE_HIGH   = AVERAGE_LOW + 1,
    AVERAGE_LOCAL  = AVERAGE_HIGH + 1,
    AVERAGE_GLOBAL = AVERAGE_LOCAL + NR_BINS,
    AVERAGE_COUNT  = AVERAGE_GLOBAL + NR_BINS,
};

struct nr_imcra
{
    float    power[NN_BINS];
    float    posterior[NN_BINS];
    float    noise[NN_BINS];
    float    prior[NN_BINS];
    float    previous[NN_BINS];
    float    exponent[NN_BINS];
    float    presence[NN_BINS];
    float    noise_mean[NN_BINS];
    float    gain[NN_BINS];
    float    gain_memory[NR_BINS];
    float    absence[NR_BINS];
    float    speech[NN_BINS];
    float    bias[NN_BINS];
    float    smooth[NR_BINS];
    float    minimum[NR_BINS];
    float    minimum_next[NR_BINS];
    float    indicator[NR_BINS];
    float    masked[NR_BINS];
    float    masked_minimum[NR_BINS];
    float    masked_minimum_next[NR_BINS];
    float    history[NR_MINIMA][NR_BINS];
    float    masked_history[NR_MINIMA][NR_BINS];
    float    average[AVERAGE_COUNT];
    float    previous_prior[NR_BINS];
    float    convolved[NN_BINS + NR_CONVOLVE_TAPS];
    float    work[4][NN_BINS];
    uint16_t window_count;
    uint16_t frames;
    uint16_t quiet_frames;
};

#ifndef CHIP_IFORD
struct nr_tracker
{
    int   average_frames;
    float eta;
    float alpha_presence;
    float alpha_noise;
};
#endif

struct nr_state
{
    int                   sample_rate;
    int                   point_number;
    int                   filter_mode;
    int                   smoothing;
    float                 smoothing_scale;
    int                   interval;
    int                   frame;
    int                   nn_filter;
    int                   has_reference;
#ifdef CHIP_IFORD
    int                   auto_smooth;
    uint16_t              tones[NN_BINS];
#endif
    int                   fade;
    float                 fade_gain;
    int                   settled;
    unsigned int          runs;
    float                 gain_sum;
    float                 nn_bias[NN_BINS];
    float                 input[2 * NR_BINS];
    float                 output[2 * NR_BINS];
    float                 reference[2 * NR_BINS];
    struct nr_parameters  parameters;
    struct nr_webrtc      webrtc;
    struct nr_imcra       imcra;
    struct nr_network     network;
    struct anr_resampler  resampler;
};

struct anr_adapter
{
    unsigned int count;
    int          input_count;
    int          output_count;
    short        resampled[2 * ANR_POINTS];
    short        input[2 * NN_FRAME];
    short        output[2 * NN_FRAME];
    short        restored[2 * ANR_POINTS];
    float        data[NN_FRAME];
};

struct anr_object
{
    unsigned int       magic;
    AudioAnrInit       init;
    AudioAnrConfig     config;
    int                running;
    int                initialized;
    int                configured;
    int                comfort_noise;
    int                handle_id;
    int                dump;
    FILE *             dump_in;
    FILE *             dump_out;
    short              frame[ANR_CHANNEL_MAX][2 * ANR_POINTS];
    short              processed[ANR_CHANNEL_MAX][2 * ANR_POINTS];
#ifdef CHIP_IFORD
    short              reference[ANR_CHANNEL_MAX][2 * ANR_POINTS];
#endif
    float              overlap[ANR_CHANNEL_MAX][ANR_POINTS];
    float              work[2 * NR_BINS];
    float              noise_power[ANR_CHANNEL_MAX][NR_BINS];
    float              noise_floor;
    struct audio_noise noise;
    struct anr_adapter adapter[ANR_CHANNEL_MAX];
    struct nr_state    nr[ANR_CHANNEL_MAX];
    struct audio_fft   fft;
};

#pragma GCC visibility push(hidden)

void anr_resampler_init(struct anr_resampler *resampler, int sample_rate);
void anr_resample_input(struct anr_resampler *resampler, const short *in, short *out);
void anr_resample_output(struct anr_resampler *resampler, const short *in, short *out);

void anr_adapter_run(struct anr_adapter *adapter, struct nr_state *nr, const short *in, short *window);

void nr_init(struct nr_state *nr, const AudioAnrInit *init);
int  nr_configure(struct nr_state *nr, const AudioAnrConfig *config);
int  nr_read_json(struct nr_state *nr, char *buffer, const char *path, unsigned int size);
void nr_run(struct nr_state *nr, float *data);
int  nr_next_frame(struct nr_state *nr);
int  nr_is_starting(const struct nr_state *nr);
int  nr_has_started(const struct nr_state *nr);
void nr_copy_input(struct nr_state *nr);
float nr_speech_level(const struct nr_state *nr);
void nr_default_parameters(struct nr_parameters *parameters);
float nr_window_sum(const float *gain, int half);

void nr_webrtc_init(struct nr_webrtc *state);
void nr_webrtc_run(struct nr_state *nr, float *spectrum);
void nr_imcra_init(struct nr_imcra *state, int sample_rate);
void nr_imcra_run(struct nr_state *nr, float *spectrum);
void nr_network_run(struct nr_state *nr, float *audio);
void nr_update_prior(struct nr_imcra *state, int bins, float alpha);
int  nr_average_noise(struct nr_imcra *state, int bins, int average_frames);
void nr_track_noise(struct nr_imcra *state, int bins, const struct nr_tracker *tracker);
void nr_wiener_gain(struct nr_imcra *state, int bins);
void nr_remember_gain(float *gain, float *memory, int count, float alpha);
#ifdef CHIP_IFORD
void nr_find_tones(struct nr_state *nr, const float *values, int count);
void nr_keep_tones(const struct nr_state *nr, float *gain, int count);
#endif
void nr_limit_gain(struct nr_imcra *state, int bins, float *correction);

#pragma GCC visibility pop

#endif
