/***********************************************************************
Copyright (c) 2006-2011, Skype Limited. All rights reserved.
Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions
are met:
- Redistributions of source code must retain the above copyright notice,
this list of conditions and the following disclaimer.
- Redistributions in binary form must reproduce the above copyright
notice, this list of conditions and the following disclaimer in the
documentation and/or other materials provided with the distribution.
- Neither the name of Internet Society, IETF or IETF Trust, nor the
names of specific contributors, may be used to endorse or promote
products derived from this software without specific prior written
permission.
THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
POSSIBILITY OF SUCH DAMAGE.
***********************************************************************/


#include <limits.h>

#include "vad_silk.h"

#define VAD_N_BANDS                       SILK_VAD_BANDS
#define VAD_INTERNAL_SUBFRAMES_LOG2       2
#define VAD_INTERNAL_SUBFRAMES            (1 << VAD_INTERNAL_SUBFRAMES_LOG2)
#define VAD_NOISE_LEVEL_SMOOTH_COEF_Q16   1024
#define VAD_NOISE_LEVELS_BIAS             50
#define VAD_NEGATIVE_OFFSET_Q5            128
#define VAD_SNR_FACTOR_Q16                45000
#define VAD_SNR_SMOOTH_COEF_Q18           4096
#define VAD_LEARNING_FRAMES               50
#define VAD_QUALITY_START_Q15             23731

#define silk_SMULWB(a32, b32) ((((a32) >> 16) * (int32_t)((int16_t)(b32))) + ((((a32) & 0x0000FFFF) * (int32_t)((int16_t)(b32))) >> 16))
#define silk_SMLAWB(a32, b32, c32) ((a32) + silk_SMULWB(b32, c32))
#define silk_SMULBB(a32, b32) ((int32_t)((int16_t)(a32)) * (int32_t)((int16_t)(b32)))
#define silk_SAT16(a) ((a) > INT16_MAX ? INT16_MAX : ((a) < INT16_MIN ? INT16_MIN : (a)))
#define silk_RSHIFT_ROUND(a, shift) ((((a) >> ((shift) - 1)) + 1) >> 1)

static int32_t silk_ADD_POS_SAT32(int32_t a, int32_t b)
{
    uint32_t sum = (uint32_t)a + (uint32_t)b;

    return sum & 0x80000000 ? INT32_MAX : (int32_t)sum;
}

/* get number of leading zeros and fractional part (the bits right after the leading one */
static void silk_CLZ_FRAC(int32_t in, int32_t *lz, int32_t *frac_Q7)
{
    int32_t  lzeros = in ? __builtin_clz(in) : 32;
    uint32_t rot    = (24 - lzeros) & 31;

    *lz      = lzeros;
    *frac_Q7 = (rot ? (uint32_t)in >> rot | (uint32_t)in << (32 - rot) : (uint32_t)in) & 0x7f;
}

/* Approximation of square root                                          */
/* Accuracy: < +/- 10%  for output values > 15                          */
/*           < +/- 2.5% for output values > 120                         */
static int32_t silk_SQRT_APPROX(int32_t x)
{
    int32_t y, lz, frac_Q7;

    if (x <= 0)
        return 0;
    silk_CLZ_FRAC(x, &lz, &frac_Q7);
    y = lz & 1 ? 32768 : 46214; /* 46214 = sqrt(2) * 32768 */
    /* get scaling right */
    y >>= lz >> 1;
    /* increment using fractional part of input */
    return silk_SMLAWB(y, y, silk_SMULBB(213, frac_Q7));
}

/* Approximation of 128 * log2() (very close inverse of silk_log2lin()) */
/* Convert input to a log scale    */
static int32_t silk_lin2log(int32_t inLin)
{
    int32_t lz, frac_Q7;

    silk_CLZ_FRAC(inLin, &lz, &frac_Q7);
    /* Piece-wise parabolic approximation */
    return ((31 - lz) << 7) + silk_SMLAWB(frac_Q7, frac_Q7 * (128 - frac_Q7), 179);
}

/* Approximate sigmoid function */
static int silk_sigm_Q15(int in_Q5)
{
    static const int32_t sigm_LUT_slope_Q10[6] = {237, 153, 73, 30, 12, 7};
    static const int32_t sigm_LUT_pos_Q15[6]   = {16384, 23955, 28861, 31213, 32178, 32548};
    static const int32_t sigm_LUT_neg_Q15[6]   = {16384, 8812, 3906, 1554, 589, 219};
    int                  ind;

    if (in_Q5 < 0)
    {
        in_Q5 = -in_Q5;
        if (in_Q5 >= 6 * 32)
            return 0;
        ind = in_Q5 >> 5;
        return sigm_LUT_neg_Q15[ind] - silk_SMULBB(sigm_LUT_slope_Q10[ind], in_Q5 & 0x1F);
    }
    if (in_Q5 >= 6 * 32)
        return 32767;
    ind = in_Q5 >> 5;
    return sigm_LUT_pos_Q15[ind] + silk_SMULBB(sigm_LUT_slope_Q10[ind], in_Q5 & 0x1F);
}

/* Split signal into two decimated bands using first-order allpass filters */
static void silk_ana_filt_bank_1(const int16_t *in, int32_t *S, int16_t *outL, int16_t *outH, int N)
{
    static const int16_t A_fb1_20 = 5394 << 1;
    static const int16_t A_fb1_21 = -24290; /* (int16_t)(20623 << 1) */
    int                  k;

    for (k = 0; k < N >> 1; k++)
    {
        int32_t in32, X, Y, out_1, out_2;

        /* All-pass section for even input sample */
        in32  = in[2 * k] * 1024;
        Y     = in32 - S[0];
        X     = silk_SMLAWB(Y, Y, A_fb1_21);
        out_1 = S[0] + X;
        S[0]  = in32 + X;

        /* All-pass section for odd input sample, and add to output of previous section */
        in32  = in[2 * k + 1] * 1024;
        Y     = in32 - S[1];
        X     = silk_SMULWB(Y, A_fb1_20);
        out_2 = S[1] + X;
        S[1]  = in32 + X;

        /* Add/subtract, convert back to int16 and store to output */
        outL[k] = (int16_t)silk_SAT16(silk_RSHIFT_ROUND(out_2 + out_1, 11));
        outH[k] = (int16_t)silk_SAT16(silk_RSHIFT_ROUND(out_2 - out_1, 11));
    }
}

static void silk_VAD_Init(struct silk_vad *psSilk_VAD)
{
    int b;

    /* Initialize array with approx pink noise levels (psd proportional to inverse of frequency) */
    for (b = 0; b < VAD_N_BANDS; b++)
    {
        psSilk_VAD->NoiseLevelBias[b]  = VAD_NOISE_LEVELS_BIAS / (b + 1);
        psSilk_VAD->NL[b]              = 100 * psSilk_VAD->NoiseLevelBias[b];
        psSilk_VAD->inv_NL[b]          = INT32_MAX / psSilk_VAD->NL[b];
        psSilk_VAD->NrgRatioSmth_Q8[b] = 100 * 256; /* 100 * 256 --> 20 dB SNR */
    }
    psSilk_VAD->counter = 15;
}

/* Noise level estimation */
static void silk_VAD_GetNoiseLevels(const int32_t *pX, struct silk_vad *psSilk_VAD)
{
    int min_coef = 0;
    int k;

    /* Initially faster smoothing */
    if (psSilk_VAD->counter < 1000)
        min_coef = INT16_MAX / ((psSilk_VAD->counter++ >> 4) + 1);
    for (k = 0; k < VAD_N_BANDS; k++)
    {
        int32_t nl      = psSilk_VAD->NL[k];
        int32_t nrg     = silk_ADD_POS_SAT32(pX[k], psSilk_VAD->NoiseLevelBias[k]);
        int32_t inv_nrg = INT32_MAX / nrg;
        int     coef;

        /* Less update when subband energy is high */
        if (nrg > nl << 3)
            coef = VAD_NOISE_LEVEL_SMOOTH_COEF_Q16 >> 3;
        else if (nrg < nl)
            coef = VAD_NOISE_LEVEL_SMOOTH_COEF_Q16;
        else
            coef = silk_SMULWB((int32_t)(((int64_t)inv_nrg * nl) >> 16), VAD_NOISE_LEVEL_SMOOTH_COEF_Q16 << 1);
        coef = coef < min_coef ? min_coef : coef;

        /* Smooth inverse energies, compute noise level by inverting again (guarantee 7 bits of head room) */
        psSilk_VAD->inv_NL[k] = silk_SMLAWB(psSilk_VAD->inv_NL[k], inv_nrg - psSilk_VAD->inv_NL[k], coef);
        nl                    = INT32_MAX / psSilk_VAD->inv_NL[k];
        psSilk_VAD->NL[k]     = nl < 0x00FFFFFF ? nl : 0x00FFFFFF;
    }
}

static void silk_band_energies(struct silk_vad *psSilk_VAD, const int16_t *pIn, int32_t *Xnrg)
{
    static const int X_offset[VAD_N_BANDS] = {0, 48, 64, 96};
    int16_t          X[SILK_VAD_FRAME + 32];
    int16_t          HPstateTmp;
    int              i, b, s;

    /* Filter and decimate into 4 bands: 0-8 kHz to 0-1, 1-2, 2-4 and 4-8 kHz */
    silk_ana_filt_bank_1(pIn, psSilk_VAD->AnaState, X, &X[X_offset[3]], SILK_VAD_FRAME);
    silk_ana_filt_bank_1(X, psSilk_VAD->AnaState1, X, &X[X_offset[2]], SILK_VAD_FRAME >> 1);
    silk_ana_filt_bank_1(X, psSilk_VAD->AnaState2, X, &X[X_offset[1]], SILK_VAD_FRAME >> 2);

    /* HP filter on lowest band (differentiator) */
    i          = (SILK_VAD_FRAME >> 3) - 1;
    X[i]       = X[i] >> 1;
    HPstateTmp = X[i];
    for (; i > 0; i--)
    {
        X[i - 1] = X[i - 1] >> 1;
        X[i] -= X[i - 1];
    }
    X[0] -= psSilk_VAD->HPstate;
    psSilk_VAD->HPstate = HPstateTmp;

    /* Calculate the energy in each band */
    for (b = 0; b < VAD_N_BANDS; b++)
    {
        int            shift      = VAD_N_BANDS - b < VAD_N_BANDS - 1 ? VAD_N_BANDS - b : VAD_N_BANDS - 1;
        int            length     = (SILK_VAD_FRAME >> shift) >> VAD_INTERNAL_SUBFRAMES_LOG2;
        const int16_t *sample     = &X[X_offset[b]];
        int32_t        sumSquared = 0;

        /* initialize with summed energy of last subframe */
        Xnrg[b] = psSilk_VAD->XnrgSubfr[b];
        for (s = 0; s < VAD_INTERNAL_SUBFRAMES; s++)
        {
            sumSquared = 0;
            for (i = 0; i < length; i++, sample++)
                sumSquared += (*sample >> 3) * (*sample >> 3);
            /* Look-ahead subframe */
            Xnrg[b] = silk_ADD_POS_SAT32(Xnrg[b], s < VAD_INTERNAL_SUBFRAMES - 1 ? sumSquared : sumSquared >> 1);
        }
        psSilk_VAD->XnrgSubfr[b] = sumSquared;
    }
}

static int learn_level(struct silk_vad *psSilk_VAD, int *excess)
{
    *excess = 0;
    if (psSilk_VAD->frames > VAD_LEARNING_FRAMES)
        return 0;
    if (psSilk_VAD->frames++ == VAD_LEARNING_FRAMES)
        psSilk_VAD->level /= VAD_LEARNING_FRAMES;
    return 1;
}

int silk_vad_active_bands(struct silk_vad *psSilk_VAD, const int16_t *pIn)
{
    int32_t Xnrg[VAD_N_BANDS], NrgToNoiseRatio_Q8[VAD_N_BANDS];
    int32_t sumSquared = 0, speech_nrg = 0, smooth_coef_Q16;
    int     SA_Q15, pSNR_dB_Q7, excess, b, active = 0, changed = 0;

    silk_VAD_Init(psSilk_VAD);
    silk_band_energies(psSilk_VAD, pIn, Xnrg);
    silk_VAD_GetNoiseLevels(Xnrg, psSilk_VAD);

    /* Signal-plus-noise to noise ratio estimation */
    for (b = 0; b < VAD_N_BANDS; b++)
    {
        int SNR_Q7;

        NrgToNoiseRatio_Q8[b] = 256;
        if (Xnrg[b] - psSilk_VAD->NL[b] <= 0)
            continue;
        /* Divide, with sufficient resolution */
        if ((Xnrg[b] & 0xFF800000) == 0)
            NrgToNoiseRatio_Q8[b] = (Xnrg[b] << 8) / (psSilk_VAD->NL[b] + 1);
        else
            NrgToNoiseRatio_Q8[b] = Xnrg[b] / ((psSilk_VAD->NL[b] >> 8) + 1);

        /* Convert to log domain, sum of squares in Q14 */
        SNR_Q7 = silk_lin2log(NrgToNoiseRatio_Q8[b]) - 8 * 128;
        sumSquared += silk_SMULBB(SNR_Q7, SNR_Q7);
    }

    /* Root-mean-square approximation, scale to dBs in Q7 */
    pSNR_dB_Q7 = (int16_t)(3 * silk_SQRT_APPROX(sumSquared / VAD_N_BANDS));

    /* Speech Probability Estimation */
    if (psSilk_VAD->frames <= VAD_LEARNING_FRAMES)
        psSilk_VAD->level += pSNR_dB_Q7;
    if (!learn_level(psSilk_VAD, &excess))
        excess = pSNR_dB_Q7 - psSilk_VAD->level;
    SA_Q15 = silk_sigm_Q15((silk_SMULBB(excess, 1) * VAD_SNR_FACTOR_Q16 >> 16) - VAD_NEGATIVE_OFFSET_Q5);

    /* Scale the sigmoid output based on power levels */
    for (b = 0; b < VAD_N_BANDS; b++)
        speech_nrg += (b + 1) * ((Xnrg[b] - psSilk_VAD->NL[b]) >> 4);
    if (speech_nrg <= 0)
        SA_Q15 >>= 1;
    else if (speech_nrg < 32768)
        SA_Q15 = silk_SMULWB(32768 + silk_SQRT_APPROX(speech_nrg << 15), SA_Q15);

    /* Energy Level and SNR estimation */
    smooth_coef_Q16 = silk_SMULWB(VAD_SNR_SMOOTH_COEF_Q18, silk_SMULWB((int32_t)SA_Q15, SA_Q15));
    for (b = 0; b < VAD_N_BANDS; b++)
    {
        int SNR_Q7;

        /* compute smoothed energy-to-noise ratio per band */
        psSilk_VAD->NrgRatioSmth_Q8[b] =
            silk_SMLAWB(psSilk_VAD->NrgRatioSmth_Q8[b], NrgToNoiseRatio_Q8[b] - psSilk_VAD->NrgRatioSmth_Q8[b], smooth_coef_Q16);

        /* signal to noise ratio in dB per band */
        SNR_Q7 = 3 * (silk_lin2log(psSilk_VAD->NrgRatioSmth_Q8[b]) - 8 * 128);
        if (silk_sigm_Q15((SNR_Q7 - 16 * 128) >> 4) != VAD_QUALITY_START_Q15)
        {
            active++;
            changed |= b < 2;
        }
    }
    if (!changed)
        psSilk_VAD->level = (int)((double)psSilk_VAD->level * 0.9 + (double)(excess + psSilk_VAD->level) * 0.1);
    return active;
}
