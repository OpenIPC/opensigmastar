#include <string.h>

#include "bf_internal.h"

#define POWER_WEIGHT 0.01f
#define FILTER_STEP  0.01f
#define FILTER_LEAK  0.997f
#define FILTER_LIMIT 4.0f

void bf_reset_canceller(struct bf_object *bf)
{
    struct bf_canceller *state = &bf->canceller;
    int                  pair, bin;

    memset(state, 0, sizeof(*state));
    for (pair = 0; pair < BF_PAIRS; pair++)
        for (bin = 0; bin < BF_BINS; bin++)
            state->filter[pair][2 * bin] = 1.0f;
}

static void subtract(float *spectrum, float *other)
{
    audio_scale(other, BF_SPECTRUM, -1.0f);
    nr_add(spectrum, other, spectrum, BF_SPECTRUM);
}

static void block_target(struct bf_object *bf)
{
    float product[BF_SPECTRUM];
    int   pair;

    for (pair = 0; pair < BF_PAIRS; pair++)
    {
        float *blocked = bf->canceller.blocked[pair];

        bf_multiply(bf->steering[pair], bf->spectrum[0], product, BF_BINS);
        memcpy(blocked, bf->spectrum[pair + 1], sizeof(bf->canceller.blocked[pair]));
        subtract(blocked, product);
    }
}

static void remove_noise(struct bf_object *bf)
{
    float noise[BF_SPECTRUM] = {0}, product[BF_SPECTRUM];
    int   pair;

    for (pair = 0; pair < BF_PAIRS; pair++)
    {
        bf_multiply_conjugate(bf->canceller.blocked[pair], bf->canceller.filter[pair], product, BF_BINS);
        nr_add(noise, product, noise, BF_SPECTRUM);
    }
    subtract(bf->output, noise);
}

static void sum_power(float (*spectrum)[BF_SPECTRUM], float *sum)
{
    float power[BF_BINS];
    int   pair;

    memset(sum, 0, BF_BINS * sizeof(*sum));
    for (pair = 0; pair < BF_PAIRS; pair++)
    {
        bf_power(spectrum[pair], power, BF_BINS);
        nr_add(sum, power, sum, BF_BINS);
    }
}

static void adapt_filter(struct bf_object *bf)
{
    struct bf_canceller *state = &bf->canceller;
    float                error[BF_SPECTRUM], scaled[BF_SPECTRUM], step[BF_SPECTRUM], power[BF_BINS];
    int                  pair, bin;

    sum_power(state->blocked, power);
    bf_smooth(power, state->power, state->power, BF_BINS, POWER_WEIGHT);
    nr_limit_min(state->power, state->power, BF_BINS, BF_EPSILON);
    for (bin = 0; bin < BF_BINS; bin++)
    {
        error[2 * bin]     = bf->output[2 * bin];
        error[2 * bin + 1] = -bf->output[2 * bin + 1];
    }
    for (pair = 0; pair < BF_PAIRS; pair++)
    {
        bf_divide_spectrum(state->blocked[pair], state->power, scaled, BF_BINS);
        bf_multiply(scaled, error, step, BF_BINS);
        audio_scale(step, BF_SPECTRUM, FILTER_STEP);
        audio_scale(state->filter[pair], BF_SPECTRUM, FILTER_LEAK);
        nr_add(state->filter[pair], step, state->filter[pair], BF_SPECTRUM);
    }
}

static void limit_filter(struct bf_object *bf)
{
    struct bf_canceller *state = &bf->canceller;
    float                power[BF_BINS], limit[BF_BINS];
    int                  pair;

    sum_power(state->filter, power);
    audio_scale(power, BF_BINS, 1.0f / BF_PAIRS);
    audio_fill(limit, BF_BINS, FILTER_LIMIT);
    bf_divide(limit, power, limit, BF_BINS);
    audio_sqrt(limit, limit, BF_BINS);
    nr_limit_max(limit, limit, BF_BINS, 1.0f);
    for (pair = 0; pair < BF_PAIRS; pair++)
        nr_complex_scale(state->filter[pair], limit, state->filter[pair], BF_BINS);
}

void bf_cancel_noise(struct bf_object *bf)
{
    block_target(bf);
    remove_noise(bf);
    adapt_filter(bf);
    limit_filter(bf);
}
