/*
 *  Copyright 2014-16 ARM Limited and Contributors.
 *  All rights reserved.
 *
 *  Redistribution and use in source and binary forms, with or without
 *  modification, are permitted provided that the following conditions are met:
 *    * Redistributions of source code must retain the above copyright
 *      notice, this list of conditions and the following disclaimer.
 *    * Redistributions in binary form must reproduce the above copyright
 *      notice, this list of conditions and the following disclaimer in the
 *      documentation and/or other materials provided with the distribution.
 *    * Neither the name of ARM Limited nor the
 *      names of its contributors may be used to endorse or promote products
 *      derived from this software without specific prior written permission.
 *
 *  THIS SOFTWARE IS PROVIDED BY ARM LIMITED AND CONTRIBUTORS "AS IS" AND
 *  ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 *  WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 *  DISCLAIMED. IN NO EVENT SHALL ARM LIMITED AND CONTRIBUTORS BE LIABLE FOR ANY
 *  DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 *  (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 *  LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 *  ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 *  (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 *  SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/* license of Kiss FFT */
/*
Copyright (c) 2003-2010, Mark Borgerding

All rights reserved.

Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:

    * Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.
    * Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided with the distribution.
    * Neither the author nor the names of any contributors may be used to endorse or promote products derived from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

/*
 * NE10 Library : dsp/NE10_fft.c, dsp/NE10_rfft_float32.c
 * Reduced to the tables of the real transforms of float data, in memory of the caller.
 */

#include <math.h>
#include <string.h>

#include "NE10_fft.h"

static ne10_int32_t ne10_factor (ne10_int32_t n, ne10_int32_t * facbuf)
{
    ne10_int32_t p;
    ne10_int32_t i = 1;
    ne10_int32_t stage_num = 0;
    ne10_int32_t stride_max = n;

    if (n <= 0)
    {
        return NE10_ERR;
    }

    do
    {
        if ((n == 8) || (n == 40) || (n == 24))
        {
            p = n == 8 ? 8 : n / 8;
        }
        else if ((n % 4) == 0)
        {
            p = 4;
        }
        else if ((n % 2) == 0)
        {
            p = 2;
        }
        else if ((n % 5) == 0)
        {
            p = 5;
        }
        else if ((n % 3) == 0)
        {
            p = 3;
        }
        else
        {
            p = n;
        }

        n /= p;
        facbuf[2 * i] = p;
        facbuf[2 * i + 1] = n;
        i++;
        stage_num++;
    }
    while (n > 1);
    facbuf[0] = stage_num;
    facbuf[1] = stride_max / p;
    return stage_num > 21 ? NE10_ERR : NE10_OK;
}

static void ne10_fft_generate_twiddles_line_transposed_float32 (ne10_fft_cpx_float32_t * twiddles,
        const ne10_int32_t mstride,
        const ne10_int32_t fstride,
        const ne10_int32_t radix,
        const ne10_int32_t nfft)
{
    ne10_int32_t j, k;
    ne10_float32_t phase;
    const ne10_float64_t scale = 1.0 / nfft;

    for (j = 0; j < mstride; j++)
    {
        for (k = 1; k < radix; k++)
        {
            phase = k * scale * j * fstride * (-2 * (ne10_float64_t) NE10_PI);
            twiddles[(radix - 1) * j + k - 1].r = (ne10_float32_t) cos (phase);
            twiddles[(radix - 1) * j + k - 1].i = (ne10_float32_t) sin (phase);
        }
    }
}

static ne10_fft_cpx_float32_t* ne10_fft_generate_twiddles_transposed_float32 (ne10_fft_cpx_float32_t * twiddles,
        const ne10_int32_t * factors,
        const ne10_int32_t nfft)
{
    ne10_int32_t stage_count = factors[0];
    ne10_int32_t fstride = factors[1];
    ne10_int32_t mstride;
    ne10_int32_t cur_radix;

    cur_radix = factors[2 * stage_count];
    if (cur_radix % 2)
    {
        twiddles[0].r = 1.0f;
        twiddles[0].i = 0.0f;
        twiddles += 1;
        ne10_fft_generate_twiddles_line_transposed_float32 (twiddles, 1, fstride, cur_radix, nfft);
        twiddles += cur_radix - 1;
    }
    stage_count --;

    for (; stage_count > 0; stage_count --)
    {
        cur_radix = factors[2 * stage_count];
        fstride /= cur_radix;
        mstride = factors[2 * stage_count + 1];
        ne10_fft_generate_twiddles_line_transposed_float32 (twiddles, mstride, fstride, cur_radix, nfft);
        twiddles += mstride * (cur_radix - 1);
    }

    return twiddles;
}

size_t ne10_fft_size_r2c_float32 (ne10_int32_t nfft)
{
    return sizeof (ne10_fft_r2c_state_float32_t)
           + sizeof (ne10_fft_cpx_float32_t) * nfft                /* buffer */
           + sizeof (ne10_int32_t) * (NE10_MAXFACTORS * 2)         /* r_factors */
           + sizeof (ne10_int32_t) * (NE10_MAXFACTORS * 2)         /* r_factors_neon */
           + sizeof (ne10_fft_cpx_float32_t) * nfft                /* r_twiddles */
           + sizeof (ne10_fft_cpx_float32_t) * nfft / 4            /* r_twiddles_neon */
           + sizeof (ne10_fft_cpx_float32_t) * (12 + nfft / 32 * 12) /* r_super_twiddles_neon */
           + NE10_FFT_BYTE_ALIGNMENT;
}

ne10_fft_r2c_cfg_float32_t ne10_fft_init_r2c_float32 (void *memory, ne10_int32_t nfft)
{
    ne10_fft_r2c_cfg_float32_t st = memory;
    ne10_fft_cpx_float32_t *tw;
    const ne10_float32_t step = 1.0f / nfft * (-2 * NE10_PI);
    ne10_float32_t phase;
    ne10_int32_t j, k, s;
    uintptr_t address;

    memset (st, 0, ne10_fft_size_r2c_float32 (nfft));
    address = (uintptr_t) st + sizeof (ne10_fft_r2c_state_float32_t);
    NE10_BYTE_ALIGNMENT (address, NE10_FFT_BYTE_ALIGNMENT);

    st->nfft = nfft;
    st->buffer = (ne10_fft_cpx_float32_t*) address;
    st->r_twiddles = st->buffer + nfft;
    st->r_factors = (ne10_int32_t*) (st->r_twiddles + nfft);
    st->r_twiddles_neon = (ne10_fft_cpx_float32_t*) (st->r_factors + (NE10_MAXFACTORS * 2));
    st->r_factors_neon = (ne10_int32_t*) (st->r_twiddles_neon + nfft / 4);
    st->r_super_twiddles_neon = (ne10_fft_cpx_float32_t*) (st->r_factors_neon + (NE10_MAXFACTORS * 2));

    if (nfft < 16)
    {
        return st;
    }

    if (ne10_factor (nfft / 4, st->r_factors_neon) == NE10_ERR)
    {
        return st;
    }
    st->r_twiddles_neon_backward =
        ne10_fft_generate_twiddles_transposed_float32 (st->r_twiddles_neon, st->r_factors_neon, nfft / 4);

    tw = st->r_super_twiddles_neon;
    for (k = 0; k == 0 || k < nfft / 32; k++)
    {
        for (s = 1; s < 4; s++)
        {
            for (j = 0; j < 4; j++)
            {
                phase = (ne10_float32_t) ((k * 4 + j) * s) * step + 0.0f;
                tw->r = (ne10_float32_t) cos (phase);
                tw->i = (ne10_float32_t) sin (phase);
                tw++;
            }
        }
    }
    return st;
}
