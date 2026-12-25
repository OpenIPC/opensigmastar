#include <string.h>

#include "anr_internal.h"

static void run_frame(struct anr_adapter *adapter, struct nr_state *nr, const short *in)
{
    int phase = ++adapter->count % 5;
    int i;

    if (adapter->count == 1)
    {
        memcpy(adapter->input, in, 2 * ANR_POINTS * sizeof(*in));
        adapter->input_count = ANR_POINTS;
    }
    else
    {
        if (phase != 1)
            memmove(adapter->input, adapter->input + NN_FRAME, adapter->input_count * sizeof(*in));
        if (nr->sample_rate != IAA_ANR_SAMPLE_RATE_8000)
            in += ANR_POINTS;
        memcpy(adapter->input + adapter->input_count, in, ANR_POINTS * sizeof(*in));
    }
    if (phase)
    {
        for (i = 0; i < NN_FRAME; i++)
            adapter->data[i] = adapter->input[i];
        nr_run(nr, adapter->data);
    }
    memcpy(adapter->output, adapter->output + ANR_POINTS, adapter->output_count * sizeof(*in));
    if (phase)
        for (i = 0; i < NN_FRAME; i++)
            adapter->output[adapter->output_count + i] = (short)(int)adapter->data[i];
    if (adapter->input_count > 0)
        adapter->input_count += ANR_POINTS - NN_FRAME;
    else
        adapter->input_count = ANR_POINTS;
    if (adapter->output_count < ANR_POINTS)
        adapter->output_count += NN_FRAME - ANR_POINTS;
    else
        adapter->output_count = 0;
}

void anr_adapter_run(struct anr_adapter *adapter, struct nr_state *nr, const short *in, short *window)
{
    const size_t size   = ANR_POINTS * sizeof(short);
    int          passes = nr->sample_rate == IAA_ANR_SAMPLE_RATE_8000 ? 2 : 1;

    anr_resample_input(&nr->resampler, in, adapter->resampled);
    while (passes--)
    {
        const short *result = adapter->restored;

        if (nr->resampler.ready)
            run_frame(adapter, nr, adapter->resampled);
        if (nr->sample_rate == IAA_ANR_SAMPLE_RATE_8000)
        {
            memcpy(adapter->resampled, adapter->resampled + ANR_POINTS, size);
            memcpy(adapter->restored, adapter->restored + ANR_POINTS, size);
            memcpy(adapter->restored + ANR_POINTS, adapter->output, size);
            if (adapter->count % 2 == 0)
                continue;
            anr_resample_output(&nr->resampler, adapter->restored, adapter->restored);
        }
        else if (nr->sample_rate == IAA_ANR_SAMPLE_RATE_16000)
            result = adapter->output;
        else
            anr_resample_output(&nr->resampler, adapter->output, adapter->restored);
        memcpy(window, window + ANR_POINTS, size);
        memcpy(window + ANR_POINTS, result, size);
    }
}
