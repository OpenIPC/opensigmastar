#ifndef __SSL_INTERNAL_H__
#define __SSL_INTERNAL_H__

#include "AudioSslProcess.h"
#include "audio_common.h"

#if SSL_MICS != 2 && SSL_MICS != 4
#error "SSL_MICS has to be 2 or 4"
#endif

#define SSL_PAIRS      (SSL_MICS - 1)
#define SSL_FRAME      128
#define SSL_WINDOW     AUDIO_FFT_POINTS
#define SSL_BINS       (SSL_WINDOW / 2 + 1)
#define SSL_CANDIDATES 9
#define SSL_REJECTED   SSL_CANDIDATES
#define SSL_LAG_MARGIN 3
#define SSL_NO_LAG     (-32768)

enum ssl_shape
{
    SSL_SHAPE_LINEAR   = 0,
    SSL_SHAPE_CIRCULAR = 1,
};

enum ssl_step
{
    SSL_STEP_INIT,
    SSL_STEP_CONFIG,
    SSL_STEP_SHAPE,
    SSL_STEP_PARAMS,
    SSL_STEP_RUN,
    SSL_STEP_DIRECTION,
#ifdef CHIP_IFORD
    SSL_STEP_RESET,
#endif
    SSL_STEPS,
};

struct ssl_position
{
    float x;
    float y;
};

struct ssl_object
{
    uint32_t            magic;
    int                 done[SSL_STEPS];
#ifdef CHIP_IFORD
    int                 mode;
#else
    int                 id;
#endif
    int                 frames_changed;
    AudioSslInit        init;
    AudioSslConfig      config;
    int                 shape;
    int                 gain_db;
    float               gain;
    float               distance;
    float               sound_speed;
    float               energy;
    int                 threshold[SSL_CANDIDATES + 1];
    struct ssl_position offset[SSL_PAIRS];
    float               spacing[SSL_PAIRS];
    struct ssl_position inverse[SSL_PAIRS];
    int                 max_lag[SSL_PAIRS];
    float               candidate[SSL_PAIRS][SSL_CANDIDATES];
    float               linear_candidate[SSL_PAIRS][SSL_CANDIDATES];
    int                 votes[SSL_PAIRS][SSL_CANDIDATES + 1];
    float               lag_sum[SSL_PAIRS][SSL_CANDIDATES];
    int                 best[SSL_PAIRS];
    float               delay[SSL_PAIRS];
    int                 reliable[SSL_PAIRS];
    float               cosine[SSL_PAIRS];
    float               weight[SSL_PAIRS];
    float               cosine_sum;
    float               cosine_average;
    float               weight_sum;
    float               estimate;
    int                 dump;
    FILE *              dump_in[SSL_MICS];
    float               history[SSL_MICS][SSL_WINDOW];
    float               spectrum[SSL_MICS][2 * SSL_BINS];
    float               work[2 * SSL_BINS];
    float               correlation[SSL_WINDOW];
    struct audio_fft    fft;
};

#pragma GCC visibility push(hidden)

static inline float ssl_add_products(float a, float b, float c, float d)
{
    return __builtin_fmaf(a, b, c * d);
}

void  ssl_measure_energy(struct ssl_object *ssl);
void  ssl_analyse(struct ssl_object *ssl);
void  ssl_find_lags(struct ssl_object *ssl, int *lags);
void  ssl_compare_frames(struct ssl_object *ssl, int *lags);
int   ssl_choose_candidates(struct ssl_object *ssl);
void  ssl_measure_delays(struct ssl_object *ssl);
int   ssl_check_delays(struct ssl_object *ssl);
float ssl_linear_direction(float cosine);

void ssl_shape_init(struct ssl_object *ssl);
void ssl_shape_set(struct ssl_object *ssl, int shape);
void ssl_shape_set_positions(struct ssl_object *ssl, const float *position);

void  ssl_array_solve(struct ssl_object *ssl);
float ssl_array_direction(struct ssl_object *ssl);

#pragma GCC visibility pop

#endif
