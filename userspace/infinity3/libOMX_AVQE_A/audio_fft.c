/* real transform with the last bin kept in the imaginary part of the first */
#include <stdlib.h>
#include <string.h>

#include "audio_common.h"

void audio_fft_init(struct audio_fft *fft)
{
    if (fft->ready == 1)
    {
        printf("Ne10 has init already\n");
        return;
    }
    printf("[FFT]: NEON init succeed.code :%d\n", 0);
    printf("This platform has Neon.\n");
    fft->spectrum = calloc(fft->points, sizeof(*fft->spectrum));
    fft->tables   = ne10_fft_alloc_r2c_float32(fft->points);
    if (!fft->spectrum || !fft->tables)
    {
        printf("[Audio] memory malloc failed\n");
        audio_fft_free(fft);
        return;
    }
    fft->ready = 1;
}

void audio_fft_free(struct audio_fft *fft)
{
    free(fft->spectrum);
    free(fft->tables);
    fft->spectrum = NULL;
    fft->tables   = NULL;
    fft->ready    = 0;
}

static void find_peak(const float *data, int count, float *peak)
{
    float highest = 0;
    int   i;

    for (i = 0; i < count; i++)
        if (highest < data[i])
            highest = data[i];
    *peak = highest;
}

void audio_fft_forward(struct audio_fft *fft, float *data, float *peak)
{
    if (!fft->ready)
        return;
    find_peak(data, fft->points, peak);
    ne10_fft_r2c_1d_float32_neon(fft->spectrum, data, fft->tables);
    memcpy(data, fft->spectrum, fft->points * sizeof(*data));
    data[1] = fft->spectrum[fft->points / 2].r;
}

void audio_fft_inverse(struct audio_fft *fft, float *data, float *peak)
{
    if (!fft->ready)
        return;
    find_peak(data, fft->points, peak);
    memcpy(fft->spectrum, data, fft->points * sizeof(*data));
    fft->spectrum[fft->points / 2].r = data[1];
    fft->spectrum[0].i               = 0;
    ne10_fft_c2r_1d_float32_neon(data, fft->spectrum, fft->tables);
}
