#ifndef __AEC_INTERNAL_H__
#define __AEC_INTERNAL_H__

#include "AudioAecProcess.h"
#include "audio_common.h"

#define AEC_FRAME    128
#define AEC_WINDOW   (2 * AEC_FRAME)
#define AEC_BINS     (AEC_FRAME + 1)
#define AEC_BLOCKS   8
#define AEC_BANDS    7
#define AEC_CHANNELS 2

struct aec_mdf
{
    uint16_t cancel_count;
    int32_t  adapted;
    int32_t  saturated;
    uint16_t screwed_up;
    float    spec_average;
    float    beta0;
    float    beta_max;
    float    sum_adapt;
    float    leak_estimate;
    float    x[AEC_WINDOW];
    float    X[AEC_BLOCKS + 1][2 * AEC_BINS];
    float    input[AEC_FRAME];
    float    unused_1;
    float    last_y[AEC_WINDOW];
    float    PHI[2 * AEC_BINS];
    float    foreground[AEC_BLOCKS][2 * AEC_BINS];
    float    Davg1;
    float    Davg2;
    float    Dvar1;
    float    Dvar2;
    float    power[AEC_BINS];
    float    power_1[AEC_BINS];
    float    wtmp[AEC_WINDOW];
    float    Rf[AEC_BINS];
    float    Yf[AEC_BINS];
    float    Eh[AEC_BINS];
    float    Yh[AEC_BINS];
    float    Pey;
    float    Pyy;
    float    window[AEC_WINDOW];
    float    prop[AEC_BLOCKS];
    float    memX;
    float    memD;
    float    memE;
    float    preemph;
    float    notch_radius;
    float    notch_mem[2];
};

struct aec_object
{
    float              error[AEC_WINDOW];
    float              echo[AEC_WINDOW];
    float              far_power[AEC_BINS];
    float              near_power[AEC_BINS];
    float              noise_min[AEC_BINS];
    float              noise_start[AEC_BINS];
    float *            noise_power;
    float              unused_1[AEC_BLOCKS][2 * AEC_BINS];
    float              filter[AEC_BLOCKS][2 * AEC_BINS];
    float              unused_2[AEC_BLOCKS][2 * AEC_BINS];
    float              sde[2 * AEC_BINS];
    float              sxd[2 * AEC_BINS];
    float              sx[AEC_BINS];
    float              sd[AEC_BINS];
    float              se[AEC_BINS];
    float              feedback_min;
    float              feedback_local_min;
    float              xd_average_min;
    int32_t            new_min;
    uint16_t           min_counter;
    float              overdrive[AEC_BANDS];
    float              overdrive_smooth[AEC_BANDS];
    float              target_suppression[AEC_BANDS];
    float              min_overdrive[AEC_BANDS];
    float              overlap[AEC_FRAME];
    uint32_t           unused_3;
    int16_t            diverged;
    uint32_t           unused_4[2];
    int32_t            multiple;
    uint32_t           sample_rate;
    uint32_t           unused_5[2];
    int32_t            noise_counter;
    float *            near_frame[AEC_CHANNELS];
    uint32_t           unused_6[2];
    uint32_t           point_number;
    uint32_t           near_channels;
    uint32_t           far_channels;
    int16_t            delay_sample;
    uint32_t           comfort_noise;
    float              noise_floor;
    int32_t            noise_shift;
    uint32_t           band_frequency[AEC_BANDS - 1];
    uint32_t           band_intensity[AEC_BANDS];
    int32_t            clipped_now;
    int32_t            clipped;
    int32_t            clipped_last;
    int32_t            clipped_hold;
    int32_t            initialized;
    int32_t            running;
#ifdef CHIP_IFORD
    uint32_t           unused_7;
    int32_t            supported;
#else
    uint32_t           magic;
    int32_t            id;
    uint32_t           unused_7[3];
#endif
    struct aec_mdf     mdf;
    uint32_t           unused_8[128];
    float              near[AEC_CHANNELS][AEC_WINDOW];
    float              far[AEC_CHANNELS][AEC_WINDOW];
    float              unused_9[AEC_WINDOW];
    float              work[2 * AEC_BINS];
    uint32_t           unused_10[257];
    struct audio_noise noise;
    uint32_t           unused_11[514];
    float              Y[2 * AEC_BINS];
    float              echo_spectrum[2 * AEC_BINS];
    float              E[2 * AEC_BINS];
    float              error_spectrum[2 * AEC_BINS];
    float              near_spectrum[2 * AEC_BINS];
    float              suppression[AEC_BINS];
    float              recursive_ratio;
#ifdef CHIP_IFORD
    uint32_t           unused_12;
    float              far_level;
#else
    uint32_t           unused_12[2];
#endif
    struct audio_fft   fft;
    FILE *             dump_near;
    FILE *             dump_far;
    FILE *             dump_echo;
    FILE *             dump_out;
    int                dump;
    char               dump_path[128];
#ifdef CHIP_IFORD
    uint32_t           unused_13[5];
    int32_t            id;
#else
    uint32_t           unused_13[8];
    int32_t            far_blend;
    int32_t            far_hold;
    uint32_t           unused_14[128];
#endif
    float              echo_overlap[AEC_WINDOW];
    float              error_overlap[AEC_WINDOW];
#ifdef CHIP_IFORD
    uint32_t           unused_15[258];
#else
    uint32_t           unused_15[130];
#endif
};

#pragma GCC visibility push(hidden)

extern const float aec_suppression_weight[AEC_BINS];
extern const float aec_overdrive_curve[AEC_BINS];

void aec_core_init(struct aec_object *aec, unsigned int sample_rate);
void aec_set_suppression(struct aec_object *aec, const unsigned int *intensity);
void aec_estimate_noise(struct aec_object *aec);
void aec_cancel_echo(struct aec_object *aec, float *echo);
void aec_update_spectra(struct aec_object *aec);
void aec_apply_suppression(struct aec_object *aec, float feedback);
void aec_add_noise(struct aec_object *aec);
void aec_suppress_residual(struct aec_object *aec, float *out);

void aec_mdf_init(struct aec_object *aec);
void aec_mdf_run(struct aec_object *aec, const float *in, const float *far_end, float *out, float *echo);

#pragma GCC visibility pop

#endif
