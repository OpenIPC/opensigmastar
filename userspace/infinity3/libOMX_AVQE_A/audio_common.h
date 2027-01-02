#ifndef __AUDIO_COMMON_H__
#define __AUDIO_COMMON_H__

#include <stdint.h>
#include <stdio.h>

#include "NE10_fft.h"

#define ALGO_ERR(fmt, ...) printf("[%s] %s" fmt "\n", "ALGO_MSG_ERR", "", ##__VA_ARGS__)
#define ALGO_TEXT(fmt, ...) printf("[%s] %s" fmt, "ALGO_MSG_ERR", "", ##__VA_ARGS__)
#define ALGO_MSG(fmt, ...) printf("[%s] %s" fmt "\n", "ALGO_MSG_MSG", "", ##__VA_ARGS__)

/* types of the entries below /proc/mstar */
#define PROFILE_UINT   1
#define PROFILE_STRING 10
#define PROFILE_END    0xff

/* offsets in the entry of algorithm_profile.c */
#define PROFILE_AGC_STATUS 0x2c
#define PROFILE_AGC_TARGET 0x4c
#define PROFILE_AGC_ENABLE 0x6c
#define PROFILE_APC_STATUS 0x8c
#define PROFILE_APC_BUFFER 0xac
#define PROFILE_APC_POINTS 0xb0
#define PROFILE_APC_ENABLE 0xb4
#define PROFILE_APC_MODE   0xd4

struct audio_profile_attribute
{
    int         type;
    const char *name;
    int         offset;
};

struct audio_profile_desc
{
    const char *                         name; /* "directory/entry" */
    unsigned int                         size;
    const struct audio_profile_attribute attributes[13];
};

struct audio_profile
{
    int   directory;
    int   entry;
    void *map;
    char  name[128];
    int   created;
};

struct audio_fft
{
    ne10_fft_cpx_float32_t *   spectrum;
    ne10_fft_r2c_cfg_float32_t tables;
    int                        ready;
    int                        points;
};

/* a + b * c with one rounding: SigmaStar's compiler fused these, the results depend on it */
static inline float audio_fused(float a, float b, float c)
{
    return __builtin_fmaf(b, c, a);
}

static inline double audio_fused_double(double a, double b, double c)
{
    return __builtin_fma(b, c, a);
}

static inline int16_t audio_clip(int value)
{
    if (value > 32767)
        return 32767;
    if (value < -32768)
        return -32768;
    return value;
}

#pragma GCC visibility push(hidden)

int  audio_check_ic(void);
int  audio_profile_create(struct audio_profile *profile, const struct audio_profile_desc *desc);
void audio_profile_destroy(struct audio_profile *profile, const struct audio_profile_desc *desc);

void algorithm_profile_open(void);
void algorithm_profile_close(void);
void algorithm_profile_number(int offset, unsigned int value);
void algorithm_profile_text(int offset, const char *text);

void audio_fft_init(struct audio_fft *fft);
void audio_fft_free(struct audio_fft *fft);
void audio_fft_forward(struct audio_fft *fft, float *data, float *peak);
void audio_fft_inverse(struct audio_fft *fft, float *data, float *peak);

void audio_rdft(int n, int isgn, float *a, int *ip, float *w);

#pragma GCC visibility pop

#endif
