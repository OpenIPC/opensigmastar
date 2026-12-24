#ifndef __SRC_INTERNAL_H__
#define __SRC_INTERNAL_H__

#include <stdint.h>

#include "AudioSRCProcess.h"

#define SRC_CHANNEL_MAX 4
#define SRC_POINT_MAX   1536
#define SRC_TAPS_LOW    50
#define SRC_TAPS_HIGH   242

struct src_filter
{
    unsigned int taps;
    float *      line[SRC_CHANNEL_MAX];
    int          position[SRC_CHANNEL_MAX];
    const float *coefficients;
};

#pragma GCC visibility push(hidden)

const float *src_filter_coefficients(SrcFilterOrder order, int ratio);
void         src_repeat(const int16_t *in, int16_t *out, int factor, int count);
int src_filter(struct src_filter *filter, int channel, const int16_t *in, int16_t *out, int count, int step);

#pragma GCC visibility pop

#endif
