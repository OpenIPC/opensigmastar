#ifndef __AUDIO_COMMON_H__
#define __AUDIO_COMMON_H__

#include <stddef.h>
#include <stdint.h>

#include "NE10_fft.h"
#include "audio_log.h"

#define AUDIO_FFT_POINTS    256
#define AUDIO_NOISE_SAMPLES 1024

struct audio_fft
{
    float                      scratch[AUDIO_FFT_POINTS + 2];
    ne10_fft_r2c_cfg_float32_t tables;
    int                        ready;
    int                        points;
};

struct audio_noise
{
    uint32_t index;
    uint32_t position;
};

static inline int16_t audio_to_sample(float value)
{
    if (value > 32767.0f)
        return 32767;
    if (value < -32768.0f)
        return -32768;
    return (int16_t)value;
}

#pragma GCC visibility push(hidden)

extern const float   audio_window[AUDIO_FFT_POINTS / 2 + 1];
extern const int16_t audio_noise_cos[AUDIO_NOISE_SAMPLES];
extern const int16_t audio_noise_sin[AUDIO_NOISE_SAMPLES];

int audio_check_ic(void);

int   audio_dump_level(const char *variable);
int   audio_dump_directory(char *directory, size_t size);
FILE *audio_dump_open(const char *directory, const char *name, const char *mode);
void  audio_dump_close(FILE **file);

size_t audio_fft_work_size(int points);
void   audio_fft_init(struct audio_fft *fft);
void   audio_fft_free(struct audio_fft *fft);
void   audio_fft_forward(struct audio_fft *fft, float *data);
void   audio_fft_inverse(struct audio_fft *fft, float *data);

void audio_add_noise(struct audio_noise *state, float *spectrum, const float *power, float floor, float scale);

void audio_exp(const float *in, float *out, unsigned int count);
void audio_pow(const float *base, const float *exponent, float *out, unsigned int count);
void audio_sin(const float *in, float *out, unsigned int count);
void audio_log10(const float *in, float *out, unsigned int count);
void audio_sqrt(const float *in, float *out, unsigned int count);
void audio_multiply(const float *a, const float *b, float *out, unsigned int count);
void audio_fill(float *out, unsigned int count, float value);
void audio_scale(float *data, unsigned int count, float factor);
float audio_dot(const float *a, const float *b, int count);

#pragma GCC visibility pop

#endif
