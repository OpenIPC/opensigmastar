#ifndef __BF_INTERNAL_H__
#define __BF_INTERNAL_H__

#include "AudioBfProcess.h"
#ifndef BF_NO_VAD
#include "AudioVadProcess.h"
#endif
#include "audio_common.h"

#ifndef BF_VERSION_DATE
#define BF_VERSION_DATE 0x1119
#endif
#define BF_VERSION_YEAR 0x2019
#define BF_VERSION_TIME 0x0000

#define BF_MICS       2
#define BF_FRAME      128
#define BF_WINDOW     512
#define BF_BINS       (BF_WINDOW / 2 + 1)
#define BF_SPECTRUM   (2 * BF_BINS)
#define BF_ENTRIES    (BF_MICS * BF_MICS)
#define BF_COVARIANCES 12
#define BF_MINIMA     8
#define BF_TAPS       4
#define BF_WIDE_TAPS  32
#define BF_VAD_WORDS  (0x424 / 4)

struct bf_fft
{
    float                      scratch[BF_SPECTRUM];
    ne10_fft_r2c_cfg_float32_t tables;
    int                        ready;
    int                        points;
};

struct bf_enhancer
{
    float        history[BF_WINDOW];
    float        suppression;
    float        spectrum[BF_SPECTRUM];
    float        output[BF_SPECTRUM];
    float        window_norm;
    float        power[BF_BINS];
    float        posterior[BF_BINS];
    float        noise[BF_BINS];
    float        prior[BF_BINS];
    float        clean[BF_BINS];
    float        ratio[BF_BINS];
    float        smooth[BF_BINS];
    float        level[BF_BINS];
    float        level_min[BF_BINS];
    float        level_next[BF_BINS];
    float        absent[BF_BINS];
    float        absent_smooth[BF_BINS];
    float        quiet[BF_BINS];
    float        quiet_last[BF_BINS];
    float        quiet_sum[BF_BINS];
    float        quiet_min[BF_BINS];
    float        quiet_next[BF_BINS];
    float        presence[BF_BINS];
    float        excess[BF_BINS];
    float        noise_raw[BF_BINS];
    float        unused_1[BF_BINS];
    float        level_minima[BF_MINIMA][BF_BINS];
    float        quiet_minima[BF_MINIMA][BF_BINS];
    float        prior_smooth[BF_BINS];
    float        frame_prior;
    float        frame_peak;
    float        high_bin;
    float        low_bin;
    float        speech_low_bin;
    float        speech_high_bin;
    float        local[BF_BINS];
    float        global[BF_BINS];
    float        local_db[BF_BINS];
    float        global_db[BF_BINS];
    float        speech[BF_BINS];
    float        speech_gain[BF_BINS];
    float        absence[BF_BINS];
    float        padded[BF_BINS + 2 * (BF_TAPS - 1)];
    float        filtered[BF_BINS + BF_TAPS - 1];
    float        local_speech[BF_BINS];
    float        global_speech[BF_BINS];
    float        gain[BF_BINS];
    float        wide_padded[BF_BINS + 2 * (BF_WIDE_TAPS - 1)];
    float        wide_filtered[BF_BINS + BF_WIDE_TAPS - 1];
    unsigned int minima_frames;
};

struct bf_object
{
    unsigned int       point_number;
    unsigned int       sample_rate;
    float              distance;
    unsigned int       channel;
    unsigned int       temperature;
    int                noise_gate_dbfs;
    int                noise_gate;
    int                noise_estimation;
    float              output_gain;
    float              sound_speed;
#ifndef BF_NO_VAD
    uint32_t           magic;
#endif
    float              steering;
    float              history[BF_MICS][BF_WINDOW];
    float              delay;
    struct bf_fft      fft;
    float              work[BF_SPECTRUM];
    float              window[BF_WINDOW / 2];
    float              unused_1[BF_WINDOW];
    float              spectrum[BF_BINS][BF_MICS][2];
    float              covariance[BF_BINS][BF_ENTRIES][2];
#ifndef BF_NO_VAD
    float              covariances[BF_COVARIANCES][BF_BINS][BF_ENTRIES][2];
#endif
    float              output[BF_SPECTRUM];
    float              unused_2[4];
    float              weight[BF_BINS][BF_MICS][2];
    struct bf_enhancer enhancer;
    unsigned int       frames;
    float              enhanced_overlap[BF_WINDOW];
    float              ones[BF_BINS];
    float              exponent[BF_BINS];
    float              floor[BF_BINS];
    float              rest[BF_BINS];
    float              overlap[BF_WINDOW];
#ifdef BF_NO_VAD
    int                covariance_count;
    int                initialized;
#else
    unsigned int       covariance_slot;
    unsigned int       covariance_count;
    int                covariance_full;
    int                initialized;
    uint32_t           vad[BF_VAD_WORDS];
#endif
};

int ne10_add_float_neon(float *dst, const float *src1, const float *src2, unsigned int count);
int ne10_sub_float_neon(float *dst, const float *src1, const float *src2, unsigned int count);
int ne10_mulmat_2x2f_neon(float *dst, const float *src1, const float *src2, unsigned int count);
int ne10_invmat_2x2f_neon(float *dst, const float *src, unsigned int count);

#pragma GCC visibility push(hidden)

void bf_fft_forward(struct bf_fft *fft, float *data);
void bf_fft_inverse(struct bf_fft *fft, float *data);

void bf_update_covariance(struct bf_object *bf);
void bf_update_weights(struct bf_object *bf);
void bf_combine(struct bf_object *bf);

void bf_enhance(struct bf_object *bf);

#pragma GCC visibility pop

#endif
