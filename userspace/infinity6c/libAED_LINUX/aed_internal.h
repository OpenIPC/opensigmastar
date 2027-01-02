#ifndef __AED_INTERNAL_H__
#define __AED_INTERNAL_H__

#include <arm_neon.h>
#include <stddef.h>
#include <stdint.h>

#include "AudioAedProcess.h"
#include "audio_common.h"

#ifdef CHIP_IFORD
#define AED_BUFFER_SIZE 218100
#else
#define AED_BUFFER_SIZE 218084
#endif
#define AED_HOP           256
#define AED_FFT_POINTS    512
#define AED_BINS          (AED_FFT_POINTS / 2 + 1)
#define AED_POINTS_MAX    1536
#define AED_SRC_TAPS      50
#define AED_LEVELS        81
#define AED_MEL_BANDS     26
#define AED_CEPSTRUM      12
#define AED_TRACKS        (AED_CEPSTRUM + 1)
#define AED_SEGMENT_MAX   93
#define AED_FEATURES      26
#define AED_SCORES        5
#define AED_ANN_HIDDEN    6
#define AED_ANN_WIDTH     20
#define AED_ANN_BIASES    (AED_ANN_HIDDEN * AED_ANN_WIDTH + 1)
#define AED_ANN_WEIGHTS   (AED_ANN_WIDTH * (AED_FEATURES + (AED_ANN_HIDDEN - 1) * AED_ANN_WIDTH + 1))
#define AGC_BLOCK         64
#define NS_HISTOGRAM_SIZE 1000

struct aed_fft
{
    float                      scratch[AED_FFT_POINTS + 2];
    ne10_fft_r2c_cfg_float32_t tables;
};

struct aed_resampler
{
    int          ratio;
    int          position;
    const float *coefficients;
    float        line[AED_SRC_TAPS + AED_POINTS_MAX];
};

struct aed_ns
{
    float density[AED_BINS];
    float log_quantile[AED_BINS];
    float quantile[AED_BINS];
    int   quantile_count;
    int   quantile_updates;

    float gain[AED_BINS];
    float last_filter;
    float previous_filter[AED_BINS];
    float previous_noise[AED_BINS];
    float previous_magnitude[AED_BINS];
    float log_likelihood[AED_BINS];
    float pause_magnitude[AED_BINS];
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
    int   likelihood_histogram[NS_HISTOGRAM_SIZE];
    int   flatness_histogram[NS_HISTOGRAM_SIZE];
    int   difference_histogram[NS_HISTOGRAM_SIZE];
    int   window_left;

    int block;
    int frame;

    float re[AED_BINS];
    float im[AED_BINS];
    float magnitude[AED_BINS];
    float log_magnitude[AED_BINS];
    float noise[AED_BINS];
    float filter[AED_BINS];
    float snr_post[AED_BINS];
    float snr_prior[AED_BINS];
    float speech[AED_BINS];
    float previous_estimate[AED_BINS];
};

struct aed_agc
{
    int gain;
    int quiet;
};

struct aed_enhancer
{
    struct aed_ns  ns;
    struct aed_agc agc;
    int            agc_started;
    int            agc_active;
    int16_t        history[AED_FFT_POINTS];
    int16_t        agc_history[2 * AGC_BLOCK];
    float          tail[AED_HOP];
    float          agc_tail[AGC_BLOCK];
};

struct aed_detector
{
    int16_t history[AED_FFT_POINTS];
    float   pre_emphasis;
    float   previous_energy;
    float   dct[AED_CEPSTRUM][AED_MEL_BANDS];
    float   tracks[AED_TRACKS][AED_SEGMENT_MAX];
    float   features[AED_FEATURES];
    int     frames;
    int     recording;
    int     busy;
    int     loud_frames;
    int     pending;
    int     pending_frames;

    float    scores[AED_SCORES];
    unsigned score_index;
    unsigned score_count;
    unsigned votes_needed;
    float    threshold;
    int      vad_threshold;
    int      detected;
};

struct aed
{
    AedProcessStruct config;
    int              initialized;
    int              configured;
    int              run_state;
    int              result_state;
    int              sample_rate;

    int lsd_threshold;
    int lsd_loud;
    int lsd_hold;

    struct aed_fft       fft;
    struct aed_resampler resampler;
    struct aed_enhancer  enhancer;
    struct aed_detector  detector;
    float                frame[AED_FFT_POINTS + 2];
    float                time[AED_FFT_POINTS];
    int16_t              resampled[AED_HOP];
    int                  dump;
    FILE *               dump_in;
    FILE *               dump_out;
};

static inline float sum_lanes(float32x4_t v)
{
    float32x2_t folded = vadd_f32(vget_low_f32(v), vget_high_f32(v));

    return vget_lane_f32(vpadd_f32(folded, folded), 0);
}

static inline int16_t saturate16(int value)
{
    return value < INT16_MIN ? INT16_MIN : value > INT16_MAX ? INT16_MAX : value;
}

#pragma GCC visibility push(hidden)

extern const float    aed_hamming[AED_FFT_POINTS];
extern const float    aed_overlap_window[AED_FFT_POINTS / 2 + 1];
extern const float    aed_agc_window[AGC_BLOCK + 1];
extern const int16_t  aed_level[AED_LEVELS];
extern const uint32_t aed_exp2_fraction[16];
extern const uint8_t  aed_mel_band[AED_FFT_POINTS / 2 - 1];
extern const float    aed_mel_weight[AED_FFT_POINTS / 2 - 1];
extern const float    aed_feature_min[AED_FEATURES - 2];
extern const float    aed_feature_max[AED_FEATURES - 2];
extern const float    aed_ann_bias[AED_ANN_BIASES];
extern const float    aed_ann_weight[AED_ANN_WEIGHTS];
extern const float    aed_half_band[AED_SRC_TAPS / 2 + 1];
extern const float    aed_quarter_band[AED_SRC_TAPS / 2 + 1];
extern const float    aed_sixth_band[AED_SRC_TAPS / 2 + 1];

int aed_level_to_db(int level);
int aed_db_to_level(int db);

void aed_fft_forward(struct aed_fft *fft, float *data);
void aed_fft_inverse(struct aed_fft *fft, float *data);

void aed_resampler_init(struct aed_resampler *resampler, int ratio);
void aed_resampler_run(struct aed_resampler *resampler, const int16_t *in, int16_t *out, int count);

void aed_ns_init(struct aed_ns *ns);
void aed_ns_process(struct aed_ns *ns, float *spectrum);

void  aed_agc_process(struct aed_agc *agc, const int16_t *block);
float aed_agc_factor(const struct aed_agc *agc);

void aed_enhancer_init(struct aed_enhancer *enhancer);
void aed_enhancer_run(struct aed_enhancer *enhancer, struct aed_fft *fft, float *frame, int16_t *audio);

void aed_detector_init(struct aed_detector *detector);
void aed_detector_clear_scores(struct aed_detector *detector, unsigned count);
void aed_detector_run(struct aed *aed, const int16_t *audio);

float aed_ann_score(float features[AED_FEATURES]);

#pragma GCC visibility pop

#endif
