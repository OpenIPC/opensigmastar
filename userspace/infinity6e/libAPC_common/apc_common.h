#ifndef __APC_COMMON_H__
#define __APC_COMMON_H__

#include "audio_common.h"

#ifndef APC_POINTS
#define APC_POINTS 128
#endif
#if APC_POINTS == 256
#define APC_WINDOW_TABLE aed_overlap_window
#else
#define APC_WINDOW_TABLE audio_window
#endif
#define APC_WINDOW   (2 * APC_POINTS)
#define APC_BINS     (APC_POINTS + 1)
#define APC_CHANNELS 2
#define NS_HISTOGRAM 1000

struct apc_ns
{
    int   frame;
    int   period;
    int   smoothing;
    int   block;
    int   gain_map;
#ifdef APC_API_2021
    int   runs;
    int   start_runs;
    int   quiet_frames;
    int   initial_filter;
    int   settled;
    float quantile_share;
#endif
    int   quantile_updates;
    int   quantile_count;
    int   window_left;
    float overdrive;
    float filter_min;
    float density[APC_BINS];
    float log_quantile[APC_BINS];
    float quantile[APC_BINS];
    float gain[APC_BINS];
    float last_filter;
    float previous_filter[APC_BINS];
    float previous_noise[APC_BINS];
    float previous_magnitude[APC_BINS];
    float pause_magnitude[APC_BINS];
    float log_likelihood[APC_BINS];
    float speech_prior;
    float likelihood;
    float flatness;
    float difference;
    float energy_average;
    float energy_sum;
    float likelihood_threshold;
    float flatness_threshold;
    float difference_threshold;
    float likelihood_weight;
    float flatness_weight;
    float difference_weight;
    int   likelihood_histogram[NS_HISTOGRAM];
    int   flatness_histogram[NS_HISTOGRAM];
    int   difference_histogram[NS_HISTOGRAM];
};

struct apc_ns_work
{
    float re[APC_BINS];
    float im[APC_BINS];
    float magnitude[APC_BINS];
    float log_magnitude[APC_BINS];
    float noise[APC_BINS];
    float snr_post[APC_BINS];
    float snr_prior[APC_BINS];
    float previous_estimate[APC_BINS];
    float speech[APC_BINS];
    float filter[APC_BINS];
    float total;
    float energy;
};

struct apc_fft
{
    float                      scratch[APC_WINDOW + 2];
    ne10_fft_r2c_cfg_float32_t tables;
};

#pragma GCC visibility push(hidden)

extern const float APC_WINDOW_TABLE[APC_POINTS + 1];

void apc_fft_forward(struct apc_fft *fft, float *data);
void apc_fft_inverse(struct apc_fft *fft, float *data);

void apc_ns_init(struct apc_ns *ns);
int  apc_ns_set_intensity(struct apc_ns *ns, unsigned int intensity);
void apc_ns_process(struct apc_ns *ns, struct apc_ns_work *work, float *spectrum);

#pragma GCC visibility pop

#endif
