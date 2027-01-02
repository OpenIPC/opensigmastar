#ifndef __APC_H__
#define __APC_H__

#include "AudioAgcProcess.h"
#include "audio_common.h"

#define APC_FRAME    256
#define APC_WINDOW   (2 * APC_FRAME)
#define APC_BINS     (APC_FRAME + 1)
#define APC_CHANNELS 2

#define NR_HISTOGRAM 1000

/* spectra: 256 pairs, the first one holds the real parts of the first and the last bin */

struct nr_work
{
    float magnitude[APC_BINS];
    float noise[APC_BINS];
    float gain[APC_BINS];
    float post[APC_BINS];
    float prior[APC_BINS];
    float speech[APC_BINS];
    float previous[APC_BINS];
    float re[APC_WINDOW];
    float im[APC_BINS];
    float log_magnitude[APC_BINS];
    float reserved[APC_BINS];
};

struct nr_limits
{
    float bin_ratio;
    float bin_flatness;
    float bin_difference;
    float ratio_range;
    float ratio_factor;
    float flatness_factor;
    float flatness_lowest;
    float spacing_flatness;
    float spacing_difference;
    float weight_flatness;
    float weight_difference;
    float ratio_fluctuation;
    float ratio_max;
    float ratio_min;
    float flatness_max;
    float flatness_min;
    float difference_max;
    float difference_min;
    int   count_flatness;
    int   count_difference;
};

struct nr_state
{
    int              sample_rate;
    int              reserved0;
    int              points;
    int              bins;
    int              mode;
    int              initialized;
    float            density[APC_BINS];
    float            log_quantile[APC_BINS];
    float            quantile[APC_BINS];
    int              quantile_count;
    int              quantile_updates;
    float            gain[APC_BINS];
    float            previous_gain[APC_BINS];
    float            overdrive;
    float            floor;
    int              gain_map;
    int              frame;
    int              update_model;
    int              model_window;
    int              reserved1;
    int              window_left;
    float            threshold_ratio;
    float            threshold_flatness;
    float            flatness_sign;
    float            threshold_difference;
    float            weight_ratio;
    float            weight_flatness;
    float            weight_difference;
    float            previous_noise[APC_BINS];
    float            previous_magnitude[APC_BINS];
    float            log_ratio[APC_BINS];
    float            prior;
    float            flatness;
    float            reserved2[2];
    float            ratio;
    float            difference;
    float            energy_mean;
    float            energy_sum;
    float            pause[APC_BINS];
    float            energy;
    float            magnitude_sum;
    float            reserved3;
    float            reserved4[APC_BINS];
    float            reserved5[2];
    struct nr_limits limits;
    int              histogram_ratio[NR_HISTOGRAM];
    int              histogram_flatness[NR_HISTOGRAM];
    int              histogram_difference[NR_HISTOGRAM];
    int              smoothing;
    float            smoothing_scale;
    int              reserved6;
    int              used_bins;
    unsigned int     noise_history;
    float            noise_gain;
    float            speech_now;
    int              skipped;
    int              interval;
    struct nr_work * work;
};

struct dereverb_state
{
    float near_power[APC_BINS];
    float side_power[APC_BINS];
    float weight[APC_BINS];
    int   frames;
    int   countdown;
    int   loud;
};

struct vad_state
{
    float        frames[9][APC_BINS];
    float        noise[APC_BINS];
    float        re[APC_BINS];
    float        im[APC_BINS];
    float        power[APC_BINS];
    float        longest[APC_BINS];
    float        previous[APC_BINS];
    float        magnitude[APC_BINS];
    float        threshold;
    float        distance;
    int          order;
    int          count;
    int          reserved0[2];
    int          hold;
    int          start_frames;
    int          reserved1[2];
    int          points;
    unsigned int history;
    int          speech;
};

struct apc_state
{
    int                    points;
    int                    channels;
    int                    beamforming;
    int                    dereverb_enabled;
    int                    nr_enabled;
    int                    agc_enabled;
    int                    eq_enabled;
    int                    bypass_right;
    int16_t                input[APC_CHANNELS][APC_WINDOW];
    int16_t                agc_input[APC_WINDOW];
    int                    level;
    int                    initialized;
    int                    reserved0[256];
    float                  data[APC_CHANNELS][APC_WINDOW];
    float                  work[APC_WINDOW];
    float                  peak;
    float                  overlap[APC_CHANNELS][APC_FRAME];
    float                  near[APC_WINDOW];
    float                  side[APC_WINDOW];
    float                  reverb[APC_BINS];
    struct dereverb_state *dereverb;
    int                    dereverb_mode;
    struct nr_state *      nr[APC_CHANNELS];
    int                    samples;
    char *                 agc_buffer;
    struct vad_state *     vad;
    int                    vad_level;
    int                    vad_spectrum;
    int                    vad_mode;
    char                   eq_ready;
    AGC_HANDLE             agc;
    struct audio_fft       fft;
    struct nr_state        nr_states[APC_CHANNELS];
    struct nr_work         nr_work;
    struct dereverb_state  dereverb_state;
    struct vad_state       vad_state;
    char                   agc_state[];
};

#pragma GCC visibility push(hidden)

void nr_init(struct nr_state *nr, struct nr_work *work, int sample_rate);
int  nr_set_mode(struct nr_state *nr, int mode);
void nr_set_smoothing(struct nr_state *nr, int points);
void nr_set_cost_down(struct nr_state *nr, int level);
void nr_run(struct nr_state *nr, float *spectrum, const float *reverb);

void dereverb_run(struct dereverb_state *dereverb, float level, const float *near, const float *side, float *reverb);

void vad_init(struct vad_state *vad);
void vad_restart(struct vad_state *vad);
int  vad_run_level(struct vad_state *vad, const int16_t *samples, int count, int threshold);
int  vad_run_spectrum(struct vad_state *vad, const float *spectrum);

int  agc_power_level(int power);
void agc_apply(AGC_HANDLE agc, short *samples, int channels);

#pragma GCC visibility pop

#endif
