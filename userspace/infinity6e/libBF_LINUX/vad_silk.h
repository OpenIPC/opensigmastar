#ifndef __VAD_SILK_H__
#define __VAD_SILK_H__

#include <stdint.h>

#define SILK_VAD_BANDS 4
#define SILK_VAD_FRAME 128

struct silk_vad
{
    int32_t AnaState[2];                     /* Analysis filterbank state: 0-8 kHz */
    int32_t AnaState1[2];                    /* Analysis filterbank state: 0-4 kHz */
    int32_t AnaState2[2];                    /* Analysis filterbank state: 0-2 kHz */
    int32_t XnrgSubfr[SILK_VAD_BANDS];       /* Subframe energies                  */
    int32_t NrgRatioSmth_Q8[SILK_VAD_BANDS]; /* Smoothed energy level in each band */
    int16_t HPstate;                         /* State of differentiator in the lowest band */
    int32_t NL[SILK_VAD_BANDS];              /* Noise energy level in each band */
    int32_t inv_NL[SILK_VAD_BANDS];          /* Inverse noise energy level in each band */
    int32_t NoiseLevelBias[SILK_VAD_BANDS];  /* Noise level estimator bias/offset */
    int32_t counter;                         /* Frame counter used in the initial phase */
    int32_t frames;
    int32_t level;
};

#pragma GCC visibility push(hidden)

int silk_vad_active_bands(struct silk_vad *psSilk_VAD, const int16_t *pIn);

#pragma GCC visibility pop

#endif
