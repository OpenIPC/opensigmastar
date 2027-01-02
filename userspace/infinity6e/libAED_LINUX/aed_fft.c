#include <string.h>

#include "aed_internal.h"

#define SPECTRUM_SIZE (AED_BINS * sizeof(ne10_fft_cpx_float32_t))
#define BELOW_TOP     (SPECTRUM_SIZE - sizeof(ne10_fft_cpx_float32_t))

void aed_fft_forward(struct aed_fft *fft, float *data)
{
    ne10_fft_r2c_1d_float32_neon((ne10_fft_cpx_float32_t *)fft->scratch, data, fft->tables);
    memcpy(data, fft->scratch, SPECTRUM_SIZE);
}

void aed_fft_inverse(struct aed_fft *fft, float *data)
{
    memcpy(fft->scratch, data, BELOW_TOP);
    memset(data, 0, SPECTRUM_SIZE);
    ne10_fft_c2r_1d_float32_neon(data, (ne10_fft_cpx_float32_t *)fft->scratch, fft->tables);
}
