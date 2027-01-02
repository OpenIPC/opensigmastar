#ifndef __AEC_H__
#define __AEC_H__

#include "audio_common.h"

#define AEC_FRAME    256
#define AEC_WINDOW   (2 * AEC_FRAME)
#define AEC_BINS     (AEC_FRAME + 1)
#define AEC_BLOCKS   8
#define AEC_BAND_MAX 24
#define AEC_CHANNELS 2

struct aec_spectrum
{
    float re[AEC_BINS];
    float im[AEC_BINS];
};

struct aec_state
{
    int                 reserved0[5];
    int                 delay_counter;
    float               error[AEC_WINDOW];
    float               echo[AEC_WINDOW];
    float               far_power[AEC_BINS];
    float               near_power[AEC_BINS];
    float               noise_min[AEC_BINS];
    float               noise_start[AEC_BINS];
    float *             noise_power;
    float               far_re[AEC_BLOCKS][AEC_BINS];
    float               far_im[AEC_BLOCKS][AEC_BINS];
    float               filter_re[AEC_BLOCKS][AEC_BINS];
    float               filter_im[AEC_BLOCKS][AEC_BINS];
    float               reserved1[AEC_BLOCKS][2 * AEC_BINS];
    float               sde[AEC_BINS][2];
    float               sxd[AEC_BINS][2];
    struct aec_spectrum far_window[AEC_BLOCKS];
    float               sx[AEC_BINS];
    float               sd[AEC_BINS];
    float               se[AEC_BINS];
    float               reserved2[AEC_BINS];
    float               feedback_min;
    float               feedback_local_min;
    float               xd_average_min;
    int                 new_min;
    int                 min_counter;
    float               overdrive;
    float               overdrive_smooth;
    float               target_suppression;
    float               min_overdrive;
    float               overlap[AEC_FRAME];
    int                 delay_block;
    int16_t             near_only;
    int16_t             echo_found;
    int16_t             diverged;
    int                 far_position;
    int                 reserved3;
    int                 multiple;
    int                 sample_rate;
    unsigned int        seed;
    float               error_limit;
    int                 noise_counter;
    int                 reserved4[66];
    float *             near_frame[AEC_CHANNELS];
    int                 reserved5;
    unsigned int        points;
    unsigned int        near_channels;
    unsigned int        far_channels;
    int                 near_clipped;
    int                 clipped_now;
    int                 clipped_last;
    int                 clipped;
    int                 initialized;
    int                 supported;
    int                 reserved6[2][0x1f1f8 / 4];
    int                 reserved7[256];
    float               near[AEC_WINDOW];
    float               far[AEC_WINDOW];
    float               near_side[AEC_WINDOW];
    float               work[AEC_WINDOW];
    float               reserved8[AEC_WINDOW];
    float               peak;
    struct aec_spectrum far_now;
    struct aec_spectrum far_delayed;
    struct aec_spectrum echo_bins;
    struct aec_spectrum echo_window;
    struct aec_spectrum error_bins;
    struct aec_spectrum error_window;
    struct aec_spectrum near_window;
    float               coherence_de[AEC_BINS];
    float               coherence_xd[AEC_BINS];
    float               suppression[AEC_BINS];
    float               band[AEC_BAND_MAX];
    float               last_far;
    float               last_near;
    int                 side_enabled;
    float *             side_near;
    float *             side_far;
    struct audio_fft    fft;
};

#pragma GCC visibility push(hidden)

int  aec_core_init(struct aec_state *aec, int sample_rate);
int  aec_set_suppression(struct aec_state *aec, int mode);
void aec_take_far(struct aec_state *aec, const float *frame);
void aec_process(struct aec_state *aec, float *near, float *side, int clipped);

#pragma GCC visibility pop

#endif
