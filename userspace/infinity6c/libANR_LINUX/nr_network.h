#ifndef __NR_NETWORK_H__
#define __NR_NETWORK_H__

#include <stdint.h>

#define NN_FRAME          160
#define NN_WINDOW         (2 * NN_FRAME)
#define NN_BINS           (NN_FRAME + 1)
#define NN_BANDS          18
#define NN_FEATURES       (2 * NN_BANDS + 2)
#define NN_PERIOD_MIN     20
#define NN_PERIOD_MAX     256
#define NN_PITCH_SAMPLES  (NN_PERIOD_MAX + NN_WINDOW)
#define NN_HISTORY        (NN_PITCH_SAMPLES + NN_FRAME)
#define NN_DENSE          24
#define NN_VAD            24
#define NN_NOISE          48
#define NN_DENOISE        96
#define NN_NOISE_INPUTS   (NN_DENSE + NN_VAD + NN_FEATURES)
#define NN_DENOISE_INPUTS (NN_VAD + NN_NOISE + NN_FEATURES)

struct nr_dense
{
    int           inputs;
    int           neurons;
    const int8_t *bias;
    const int8_t *weights;
};

struct nr_gru
{
    int           inputs;
    int           neurons;
    const int8_t *bias;
    const int8_t *weights;
    const int8_t *recurrent;
};

struct nr_model
{
    struct nr_dense input_dense;
    struct nr_gru   vad_gru;
    struct nr_gru   noise_gru;
    struct nr_gru   denoise_gru;
    struct nr_dense denoise_output;
};

struct nr_layers
{
    float dense[NN_DENSE];
    float vad[NN_VAD];
    float noise[NN_NOISE];
    float denoise[NN_DENOISE];
    float update[NN_DENOISE];
    float reset[NN_DENOISE];
    float candidate[NN_DENOISE];
    float gains[NN_BANDS];
};

struct nr_fft
{
    float    twiddles[2 * NN_WINDOW];
    uint16_t order[NN_WINDOW];
};

struct nr_network
{
    struct nr_fft    fft;
    struct nr_layers layers;
    float            window[NN_WINDOW];
    float            band_weights[2 * NN_FRAME];
    float            filter[2];
    float            history[NN_HISTORY];
    float            synthesis[NN_FRAME];
    float            input[2 * NN_WINDOW];
    float            output[2 * NN_WINDOW];
    float            previous_gains[NN_BANDS];
    int              period;
    float            period_gain;
    int              has_extra_gains;
    float            extra_gains[NN_BINS];
};

#pragma GCC visibility push(hidden)

extern const struct nr_model nr_model;

void nr_network_init(struct nr_network *network);
void nr_layers_run(struct nr_layers *layers, const float *features);

void nr_fft_init(struct nr_fft *fft);
void nr_fft_run(const struct nr_fft *fft, const float *in, float *out);

void  nr_pitch_downsample(const float *in, float *out, int count);
int   nr_pitch_search(const float *x, const float *y, int count, int max_period, float *correlation);
float nr_pitch_period(const float *x, int max_period, int min_period, int count, int *period, int previous,
                      float previous_gain);

#pragma GCC visibility pop

#endif
