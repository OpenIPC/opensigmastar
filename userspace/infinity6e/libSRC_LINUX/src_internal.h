#ifndef __SRC_INTERNAL_H__
#define __SRC_INTERNAL_H__

#include <stdint.h>

#include "AudioSRCProcess.h"

#define SRC_CHANNEL_MAX 2
#ifndef SRC_POINT_MAX
#define SRC_POINT_MAX   1536
#endif
#define SRC_TAPS        50

struct src_filter
{
    float *      line[SRC_CHANNEL_MAX];
    int          position[SRC_CHANNEL_MAX];
    const float *coefficients;
};

#pragma GCC visibility push(hidden)

const float *src_filter_coefficients(int ratio);
int          src_filter(struct src_filter *filter, int channel, const int16_t *in, int16_t *out, int count, int step);

#pragma GCC visibility pop

#endif
