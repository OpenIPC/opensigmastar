#include <string.h>

#include "apc_common.h"

#define SPECTRUM_SIZE (APC_BINS * sizeof(ne10_fft_cpx_float32_t))
#define BELOW_TOP     (SPECTRUM_SIZE - sizeof(ne10_fft_cpx_float32_t))
#if APC_POINTS == 256 && !defined(APC_STALE_TOP_BIN)
#define FORWARD_SIZE SPECTRUM_SIZE
#define INVERSE_SIZE BELOW_TOP
#else
#define FORWARD_SIZE BELOW_TOP
#define INVERSE_SIZE SPECTRUM_SIZE
#endif

void apc_fft_forward(struct apc_fft *fft, float *data)
{
    ne10_fft_r2c_1d_float32_neon((ne10_fft_cpx_float32_t *)fft->scratch, data, fft->tables);
    memcpy(data, fft->scratch, FORWARD_SIZE);
}

void apc_fft_inverse(struct apc_fft *fft, float *data)
{
    memcpy(fft->scratch, data, INVERSE_SIZE);
    memset(data, 0, SPECTRUM_SIZE);
    ne10_fft_c2r_1d_float32_neon(data, (ne10_fft_cpx_float32_t *)fft->scratch, fft->tables);
}
