#include <string.h>

#include "audio_common.h"

size_t audio_fft_work_size(int points)
{
    return ne10_fft_size_r2c_float32(points);
}

void audio_fft_init(struct audio_fft *fft)
{
    if (!fft)
    {
        printf("[FFT]The handle is NULL\n");
        return;
    }
    if (fft->ready == 1)
    {
        printf("[FFT]Ne10 has init already\n");
        return;
    }
    if (!fft->tables)
    {
        printf("[FFT] Please assigned the begining address about FFT workingbuffer in Init.\n");
        return;
    }
    fft->tables = ne10_fft_init_r2c_float32(fft->tables, fft->points);
    fft->ready  = 1;
}

void audio_fft_free(struct audio_fft *fft)
{
    if (!fft)
    {
        printf("handle is NULL in FFT_Free!\t\n");
        return;
    }
    fft->ready = 0;
}

void audio_fft_forward(struct audio_fft *fft, float *data)
{
    size_t size = (fft->points / 2 + 1) * sizeof(ne10_fft_cpx_float32_t);

    ne10_fft_r2c_1d_float32_neon((ne10_fft_cpx_float32_t *)fft->scratch, data, fft->tables);
    memcpy(data, fft->scratch, size);
}

void audio_fft_inverse(struct audio_fft *fft, float *data)
{
    size_t size = (fft->points / 2 + 1) * sizeof(ne10_fft_cpx_float32_t);

    memcpy(fft->scratch, data, size);
    memset(data, 0, size);
    ne10_fft_c2r_1d_float32_neon(data, (ne10_fft_cpx_float32_t *)fft->scratch, fft->tables);
}
