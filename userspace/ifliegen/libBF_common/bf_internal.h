#ifndef __BF_INTERNAL_H__
#define __BF_INTERNAL_H__

#include "AudioBfProcess.h"
#include "AudioVadProcess.h"
#include "audio_common.h"
#include "nr_vector.h"

#if BF_MICS != 2 && BF_MICS != 4
#error "BF_MICS has to be 2 or 4"
#endif

#define BF_PAIRS          (BF_MICS - 1)
#define BF_FRAME          128
#define BF_WINDOW         AUDIO_FFT_POINTS
#define BF_BINS           (BF_WINDOW / 2 + 1)
#define BF_SPECTRUM       (2 * BF_BINS)
#define BF_ENTRIES        (BF_MICS * BF_MICS)
#define BF_BANDS          6
#define BF_HISTORY        5
#define BF_VAD_RATE       16000
#define BF_PI             3.1415926
#define BF_EPSILON        1e-6f

enum bf_shape
{
    BF_SHAPE_LINEAR   = 0,
    BF_SHAPE_CIRCULAR = 1,
};

enum bf_mode
{
    BF_MODE_ADAPTIVE   = 0,
    BF_MODE_FIXED      = 1,
    BF_MODE_CANCELLER  = 2,
    BF_MODE_POSTFILTER = 3,
    BF_MODE_NETWORK    = 4,
    BF_MODES,
};

enum bf_step
{
    BF_STEP_INIT,
    BF_STEP_CONFIG,
    BF_STEP_SHAPE,
    BF_STEP_MODE,
    BF_STEP_RUN,
    BF_STEPS,
};

enum bf_state
{
#ifdef CHIP_IFORD
    BF_STATE_FAILED = 0,
#endif
    BF_STATE_DONE    = 1,
    BF_STATE_PENDING = 2,
};

struct bf_position
{
    float x;
    float y;
};

struct bf_matrix
{
    float value[BF_ENTRIES][2];
};

struct bf_canceller
{
    float power[BF_BINS];
    float blocked[BF_PAIRS][BF_SPECTRUM];
    float filter[BF_PAIRS][BF_SPECTRUM];
};

struct bf_object
{
    float               gain[BF_BINS];
    int                 workflow;
    int                 mode;

    uint32_t            magic;
    int                 id;
    enum bf_state       state[BF_STEPS];
    AudioBfInit         init;
    AudioBfConfig       config;
    float               distance;
    int                 noise_gate;
    float               sound_speed;
    float               loading_step;
    int                 calibration;
    int                 shape;
    float               direction;
    float               fixed_direction;
    struct bf_position  position[BF_MICS];
    float               spacing[BF_MICS][BF_MICS];
    float               loading[BF_BINS];
    float               frequency[BF_BINS];

    int                 intensity;
    float               noise_factor;
    float               prior_floor;
    float               mask_offset;
    float               mask_slope;
    float               presence_low;
    float               presence_mid;
    float               presence_high;
    float               gain_memory;
    int                 speech_count;
    int                 speech;
    int                 clipped;

    int                 dump;
    FILE *              dump_in[BF_MICS];
    FILE *              dump_out;

    float               level;
    struct audio_fft    fft;
    int16_t             pcm[BF_MICS][BF_FRAME];
    float               history[BF_MICS][BF_WINDOW];
    float               spectrum[BF_MICS][BF_SPECTRUM];
    float               raw[BF_PAIRS][BF_SPECTRUM];
    float               output[BF_SPECTRUM];
    float               overlap[BF_WINDOW];

    float               slope[BF_MICS];
    float               weight[BF_MICS][BF_SPECTRUM];
    struct bf_matrix    covariance[BF_BINS];
    unsigned int        covariance_frames;

    unsigned int        noise_frames;
    float               noise[BF_MICS][BF_BINS];
    float               presence[BF_MICS][BF_BINS];
    float               clean[BF_MICS][BF_BINS];
    float               mic_gain[BF_MICS][BF_BINS];

    float               steering[BF_PAIRS][BF_SPECTRUM];
    float               power_history[2][BF_HISTORY * BF_BINS];
    float               power[2][BF_BINS];
    float               cross_history[BF_PAIRS][BF_HISTORY * BF_SPECTRUM];
    float               cross[BF_PAIRS][BF_SPECTRUM];
    float               coherence[BF_BINS];
    float               speech_mask[BF_BINS];
    float               residual[BF_BINS];
    float               mask[BF_BINS];

    struct bf_canceller canceller;
};

int ne10_add_float_neon(float *dst, const float *src1, const float *src2, unsigned int count);
int ne10_sub_float_neon(float *dst, const float *src1, const float *src2, unsigned int count);
int ne10_mulmat_2x2f_neon(float *dst, const float *src1, const float *src2, unsigned int count);
int ne10_mulmat_4x4f_neon(float *dst, const float *src1, const float *src2, unsigned int count);
int ne10_invmat_2x2f_neon(float *dst, const float *src, unsigned int count);
int ne10_invmat_4x4f_neon(float *dst, const float *src, unsigned int count);

#pragma GCC visibility push(hidden)

void bf_power(const float *spectrum, float *out, int bins);
void bf_correlation(const float *a, const float *b, float *out, int bins);
void bf_smooth(const float *a, const float *b, float *out, int count, float weight);
void bf_blend(const float *a, const float *b, const float *weight, float *out, int count);
void bf_multiply(const float *a, const float *b, float *out, int bins);
void bf_multiply_conjugate(const float *a, const float *b, float *out, int bins);
void bf_divide(const float *a, const float *b, float *out, int count);
void bf_divide_spectrum(const float *spectrum, const float *divisor, float *out, int bins);
void bf_ratio_limited(const float *a, const float *b, float *out, int count);
void bf_add_constant(const float *in, float *out, int count, float value);

void bf_matrix_multiply(const struct bf_matrix *a, const struct bf_matrix *b, struct bf_matrix *out);
void bf_matrix_invert(const struct bf_matrix *in, struct bf_matrix *out);

void bf_array_set_shape(struct bf_object *bf);

void bf_reset_covariance(struct bf_object *bf);
void bf_set_loading(struct bf_object *bf, const int *band, const int *intensity);
void bf_measure_spacing(struct bf_object *bf);
void bf_set_positions(struct bf_object *bf, const float *position);
void bf_measure_delays(struct bf_object *bf);
void bf_set_fixed_weights(struct bf_object *bf);
void bf_update_covariance(struct bf_object *bf);
void bf_update_weights(struct bf_object *bf);

void bf_push_audio(struct bf_object *bf);
void bf_analyse(struct bf_object *bf);
void bf_calibrate(struct bf_object *bf);
void bf_combine(struct bf_object *bf);
void bf_postfilter(struct bf_object *bf);
void bf_synthesise(struct bf_object *bf, int16_t *out);

void bf_estimate_noise(struct bf_object *bf);
void bf_reset_presence(struct bf_object *bf);
void bf_measure_mask(struct bf_object *bf);

void bf_reset_canceller(struct bf_object *bf);
void bf_cancel_noise(struct bf_object *bf);

#pragma GCC visibility pop

#endif
