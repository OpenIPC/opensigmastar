#include <string.h>

#include "audio_common.h"
#include "src_internal.h"

int src_filter(struct src_filter *filter, int channel, const int16_t *in, int16_t *out, int count, int step)
{
    const float *h        = filter->coefficients;
    float *      line     = filter->line[channel];
    int          position = filter->position[channel];
    int          made     = 0;
    int          i;

    for (i = 0; i < count; i++)
        line[SRC_TAPS + i] = in[i];
    for (; position < count; position += step)
    {
        const float *x   = line + position;
        float        sum = 0;

        for (i = 0; i < SRC_TAPS / 2; i++)
            sum += (x[i] + x[SRC_TAPS - i]) * h[i];
        out[made++] = audio_to_sample(sum + x[SRC_TAPS / 2] * h[SRC_TAPS / 2]);
    }
    filter->position[channel] = position - count;
    memmove(line, line + count, SRC_TAPS * sizeof(*line));
    return made;
}
