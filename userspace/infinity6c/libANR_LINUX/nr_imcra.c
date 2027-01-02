#include <math.h>
#include <string.h>

#include "anr_internal.h"
#include "audio_neon.h"
#include "nr_vector.h"

#define FRAME_LIMIT    0x8000
#define SMALLEST       0.000001f
#define PRIOR_LOWEST   0.031622775f
#define ABSENCE_MAX    0.998f
#define LEVEL_LOWEST   0.005f
#define LEVEL_MAX      32767.0f
#define DECIBEL_LOW    (-10.0f)
#define DECIBEL_HIGH   (-5.0f)
#define FARFIELD_POWER 0.0001304
#define INPUT_SCALE    (1.0f / 16777216)

#define WORK_SIZE(taps) (NR_BINS + 2 * (taps) - 2)

static const float filter_flat[22] = {
    0.04545454f, 0.04545454f, 0.04545454f, 0.04545454f, 0.04545454f, 0.04545454f, 0.04545454f, 0.04545454f,
    0.04545454f, 0.04545454f, 0.04545454f, 0.04545454f, 0.04545454f, 0.04545454f, 0.04545454f, 0.04545454f,
    0.04545454f, 0.04545454f, 0.04545454f, 0.04545454f, 0.04545454f, 0.04545454f,
};

static const float filter_wide[22] = {
    0.0018f, 0.0072f, 0.0157f, 0.0266f, 0.039f,  0.0519f, 0.0643f, 0.0752f, 0.0837f, 0.0891f, 0.0909f,
    0.0891f, 0.0837f, 0.0752f, 0.0643f, 0.0519f, 0.039f,  0.0266f, 0.0157f, 0.0072f, 0.0018f, 0,
};

static const float filter_local[4] = {0.25f, 0.5f, 0.25f, 0};

static const float filter_global[32] = {
    0.000600459985f, 0.00237876456f, 0.00526657468f, 0.00915291347f, 0.0138884299f, 0.019291142f,
    0.0251534283f,   0.03125f,       0.0373465717f,  0.0432088561f,  0.0486115701f, 0.0533470884f,
    0.0572334267f,   0.0601212345f,  0.0618995391f,  0.0625f,        0.0618995391f, 0.0601212345f,
    0.0572334267f,   0.0533470884f,  0.0486115701f,  0.0432088561f,  0.0373465717f, 0.03125f,
    0.0251534283f,   0.019291142f,   0.0138884299f,  0.00915291347f, 0.00526657468f, 0.00237876456f,
    0.000600459985f, 0,
};

void nr_default_parameters(struct nr_parameters *parameters)
{
    static const struct nr_parameters defaults = {
#ifdef CHIP_IFORD
        .prior_weight         = 0.98f,
        .pause_limit          = 0.3f,
        .model_window         = 50,
#endif
        .window               = 15,
        .minimum_bias         = 4.98f,
        .power_ratio          = 4.6f,
        .smooth_ratio         = 1.67f,
        .absence_ratio        = 3.0f,
        .alpha_power          = 0.9f,
        .alpha_noise          = 0.85f,
        .alpha_average        = 0.7f,
        .alpha_prior          = 0.95f,
        .mode3_ratio          = 5.0f,
        .mode3_alpha_presence = 0.2f,
#ifdef CHIP_IFORD
        .mode4                = {2, 31.622776f, 0.9f, 0.98f, 0.8f},
        .mode5                = {10, 31.622776f, 0.9f, 0.98f, 0.8f},
        .network_exponent     = 1.0f,
        .network_alpha        = 0.1f,
        .farfield_bound       = 450,
        .farfield_alpha       = {0.2f, 0.2f},
        .farfield_delta       = {1.5f, 1.5f, 0.2f},
        .sinetone             = {0, 10, 10, 3.0f, 0},
#else
        .average_frames       = 2,
        .eta_optimum          = 31.622776f,
        .alpha_presence       = 0.9f,
        .mode4_alpha_prior    = 0.98f,
        .mode4_alpha_noise    = 0.8f,
        .bound                = {1000, 300},
        .alpha                = {0.8f, 0.1f},
        .delta                = {0.002f, 0.2f},
#endif
    };

    *parameters = defaults;
}

void nr_imcra_init(struct nr_imcra *state, int sample_rate)
{
    double frequency = 1.0 / (double)(float)sample_rate;
    float  end;

    memset(state, 0, sizeof(*state));
    end = (float)round(1.0 + frequency * 2560000.0);

    state->average[AVERAGE_START] = (float)round(1.0 + frequency * 51200.0);
    state->average[AVERAGE_END]   = end > 256.0f ? 256.0f : end;
    state->average[AVERAGE_LOW]   = (float)round(1.0 + frequency * 128000.0);
    state->average[AVERAGE_HIGH]  = (float)round(1.0 + frequency * 896000.0);
    audio_fill(state->previous, NN_BINS, 1.0f);
    audio_fill(state->gain, NN_BINS, 1.0f);
}

static void smooth_bins(struct nr_imcra *state, const float *in, const float *filter, int taps, int lead, int skip,
                        float *out)
{
    float padded[WORK_SIZE(NR_CONVOLVE_TAPS)] = {0};

    memcpy(padded + lead, in, NR_BINS * sizeof(*in));
    nr_convolve(padded, filter, NR_BINS, taps, state->convolved);
    memcpy(out, state->convolved + skip, NR_BINS * sizeof(*out));
}

static void smooth_wide(struct nr_imcra *state, const float *in, float *out)
{
    smooth_bins(state, in, filter_wide, 22, 21, 11, out);
}

static void neighbour_minimum(const float *in, float next, float *out)
{
    float shifted[NR_BINS];

    memcpy(shifted, in + 1, (NR_BINS - 1) * sizeof(*in));
    shifted[NR_BINS - 1] = next;
    nr_minimum(shifted, in, out, NR_BINS);
}

static float smaller(float a, float b)
{
    return a <= b ? a : b;
}

void nr_update_prior(struct nr_imcra *state, int bins, float alpha)
{
    float *work = state->work[0];

    audio_fill(work, bins, -1.0f);
    nr_add(state->posterior, work, work, bins);
    nr_limit_min(work, work, bins, 0);
    nr_smooth(state->previous, work, state->prior, bins, alpha);
    nr_limit_min(state->prior, state->prior, bins, PRIOR_LOWEST);
}

static void update_snr(struct nr_state *nr)
{
    struct nr_imcra *state = &nr->imcra;

    nr_limit_min(state->noise, state->work[0], NR_BINS, SMALLEST);
    nr_divide(state->power, state->work[0], state->posterior, NR_BINS);
    nr_update_prior(state, NR_BINS, nr->parameters.alpha_prior);
}

static void update_exponent(struct nr_imcra *state)
{
    audio_multiply(state->posterior, state->prior, state->work[0], NR_BINS);
    audio_fill(state->work[1], NR_BINS, 1.0f);
    nr_add(state->prior, state->work[1], state->work[1], NR_BINS);
    nr_divide(state->work[0], state->work[1], state->exponent, NR_BINS);
}

static void start_frame(struct nr_state *nr)
{
    struct nr_imcra *state = &nr->imcra;

    nr_power(nr->input, state->power, NR_BINS);
    if (state->frames == 1)
    {
        memcpy(state->noise, state->power, NR_BINS * sizeof(float));
        memcpy(state->noise_mean, state->power, NR_BINS * sizeof(float));
    }
    update_snr(nr);
    update_exponent(state);
}

static void track_power(struct nr_state *nr)
{
    struct nr_imcra *state    = &nr->imcra;
    float *          smoothed = state->work[0];
    float *          smooth   = state->smooth;

    smooth_wide(state, state->power, smoothed);
    if (state->frames == 1)
        memcpy(smooth, smoothed, NR_BINS * sizeof(*smooth));
    else
        nr_smooth(smooth, smoothed, smooth, NR_BINS, nr->parameters.alpha_power);
    if (state->frames == 1 && nr->filter_mode == 2)
        memcpy(state->previous_prior, state->prior, NR_BINS * sizeof(*smooth));
    else if (state->frames == 1)
        memcpy(state->masked, smoothed, NR_BINS * sizeof(*smooth));

    if (state->frames > nr->parameters.window)
    {
        nr_minimum(state->minimum, smooth, state->minimum, NR_BINS);
        nr_minimum(state->minimum_next, smooth, state->minimum_next, NR_BINS);
    }
    else
    {
        neighbour_minimum(smooth, smaller(smooth[1], smooth[0]), state->minimum);
        neighbour_minimum(smooth, state->minimum[0], state->minimum_next);
    }
}

static void track_masked_power(struct nr_state *nr)
{
    const struct nr_parameters *parameters = &nr->parameters;
    struct nr_imcra *           state      = &nr->imcra;
    const float *               divisor    = state->work[0];
    float *                     masked     = state->masked;
    float                       power[NR_BINS];
    float                       current[NR_BINS];
    float                       level = parameters->minimum_bias * parameters->power_ratio;
    float                       ratio = parameters->minimum_bias * parameters->smooth_ratio;
    int                         i;

    for (i = 0; i < NR_BINS; i++)
        state->indicator[i] =
            state->power[i] < level * state->minimum[i] && state->smooth[i] < state->minimum[i] * ratio;
    smooth_wide(state, state->indicator, state->work[0]);
    if (nr->filter_mode == 3)
    {
        smooth_bins(state, state->indicator, filter_flat, 22, 21, 11, state->work[1]);
        divisor = state->work[1];
    }
    audio_multiply(state->indicator, state->power, power, NR_BINS);
    smooth_wide(state, power, power);
    memcpy(current, masked, sizeof(current));
    for (i = 0; i < NR_BINS; i++)
        if (state->work[0][i] > 0.0f)
            current[i] = power[i] / divisor[i];

    if (state->frames > parameters->window)
    {
        nr_smooth(masked, current, masked, NR_BINS, parameters->alpha_power);
        nr_minimum(state->masked_minimum, masked, state->masked_minimum, NR_BINS);
        nr_minimum(state->masked_minimum_next, masked, state->masked_minimum_next, NR_BINS);
    }
    else
    {
        memcpy(masked, state->smooth, NR_BINS * sizeof(*masked));
        neighbour_minimum(masked, current[0], state->masked_minimum);
        neighbour_minimum(masked, current[0], state->masked_minimum_next);
    }
}

static float speech_presence(float ratio, float smooth, const struct nr_parameters *parameters, double exponent,
                             float prior, float *absence)
{
    float limit = parameters->absence_ratio;
    float odds;

    *absence = 0;
    if (ratio >= limit || !(smooth < parameters->smooth_ratio))
        return 1.0f;
    *absence = 1.0f;
    if (!(ratio > 1.0f))
        return 0;
    *absence = (limit - ratio) * (1.0f / (limit - 1.0f));
    odds     = *absence / (1.0f - *absence);
    return (float)(1.0 / (1.0 + (double)(odds + prior * odds) * exp(exponent)));
}

static void estimate_presence(struct nr_state *nr)
{
    const struct nr_parameters *parameters = &nr->parameters;
    struct nr_imcra *           state      = &nr->imcra;
    float                       scale      = 1.0f / parameters->minimum_bias;
    int                         i;

    for (i = 0; i < NR_BINS; i++)
    {
        double minimum = (double)state->masked_minimum[i];
        float  ratio;
        float  smooth;

        if (minimum < 1e-10)
            minimum = 1e-10;
        if (nr->filter_mode == 3)
        {
            minimum = minimum * (double)parameters->minimum_bias;
            ratio   = (float)((double)state->power[i] / minimum);
            smooth  = (float)((double)state->smooth[i] / minimum);
        }
        else
        {
            ratio  = (float)((double)(state->power[i] * scale) / minimum);
            smooth = (float)((double)(state->smooth[i] * scale) / minimum);
        }
        state->presence[i] = speech_presence(ratio, smooth, parameters, (double)-state->exponent[i], state->prior[i],
                                             &state->absence[i]);
    }
}

#ifndef CHIP_IFORD
static void count_quiet_frames(struct nr_state *nr)
{
    struct nr_imcra *state = &nr->imcra;

    if (!nr->parameters.farfield || state->frames <= nr->parameters.window)
        return;
    if ((double)(nr_sum(state->presence, NR_BINS) * (1.0f / NR_BINS)) <= 0.1)
    {
        if (++state->quiet_frames == 0)
        {
            ALGO_WRN("[ANR]Warning! f1_nospeech_cnt is reset.");
            state->quiet_frames = 0x7fff;
        }
    }
    else
        state->quiet_frames = 1;
}
#endif

static void shift_minima(float history[NR_MINIMA][NR_BINS], const float *current, const float *smooth, float *minimum,
                         float *next, float limit)
{
    int i, k;

    memmove(history, history + 1, (NR_MINIMA - 1) * sizeof(*history));
    memcpy(history[NR_MINIMA - 1], current, sizeof(*history));
    for (i = 0; i < NR_BINS; i++)
    {
        float value = smaller(history[0][i], limit);

        for (k = 1; k < NR_MINIMA; k++)
            value = smaller(history[k][i], value);
        minimum[i] = value;
    }
    memcpy(next, smooth, sizeof(*history));
}

static int start_window(struct nr_state *nr)
{
    struct nr_imcra *state = &nr->imcra;
    int              i;

    if (++state->window_count == 0)
        ALGO_WRN("[ANR]Warning! l_mod_lswitch is reset.");
    if (state->window_count != nr->parameters.window)
        return 0;
    state->window_count = 0;
    if (state->frames != nr->parameters.window)
        return 1;
    for (i = 0; i < NR_MINIMA; i++)
    {
        memcpy(state->history[i], state->smooth, sizeof(*state->history));
        memcpy(state->masked_history[i], state->masked, sizeof(*state->history));
    }
    return 0;
}

static void update_minima(struct nr_state *nr)
{
    struct nr_imcra *state = &nr->imcra;

    shift_minima(state->history, state->minimum_next, state->smooth, state->minimum, state->minimum_next, INFINITY);
}

static void update_noise(struct nr_state *nr)
{
    struct nr_imcra *state = &nr->imcra;
    float *          alpha = state->work[0];

    audio_fill(alpha, NR_BINS, 1.0f);
    nr_smooth(alpha, state->presence, alpha, NR_BINS, nr->parameters.alpha_noise);
    nr_blend(state->noise_mean, state->power, alpha, state->noise_mean, NR_BINS);
    if (start_window(nr))
    {
#ifndef CHIP_IFORD
        if (nr->parameters.farfield && nr->parameters.window < state->quiet_frames && nr->filter_mode == 1)
            state->frames = 0;
        else
#endif
        {
            update_minima(nr);
            shift_minima(state->masked_history, state->masked_minimum_next, state->masked, state->masked_minimum,
                         state->masked_minimum_next, LEVEL_MAX);
        }
    }
    audio_multiply(state->bias, state->noise_mean, state->noise, NR_BINS);
}

static float presence_level(float decibel, float gate, float old)
{
    if (decibel <= DECIBEL_LOW)
        return LEVEL_LOWEST;
    if (gate < DECIBEL_HIGH)
        return (float)(0.005 + (double)((decibel + 10.0f) * 0.2f) * 0.995);
    return old;
}

static float frame_presence(float *average, float before)
{
    float mean    = average[AVERAGE_MEAN];
    float decibel = -100.0f;
    float peak;

    if (mean > 0.0f)
        decibel = (float)(log10((double)mean) * 10.0);
    if (!(decibel > DECIBEL_LOW))
        return -LEVEL_LOWEST;
    if (mean - before > 0)
    {
        peak                  = decibel >= 0 ? decibel : 0;
        average[AVERAGE_PEAK] = peak > 10.0f ? 10.0f : peak;
        return -1.0f;
    }
    peak = average[AVERAGE_PEAK];
    if (peak - 5.0f <= decibel)
        return -1.0f;
    if (peak - 10.0f >= decibel)
        return -LEVEL_LOWEST;
    return -(float)(0.005 + (double)(((10.0f - peak) + decibel) * 0.2f) * 0.995);
}

static void estimate_absence(struct nr_state *nr, const float *prior, int lead, int skip)
{
    struct nr_imcra *state  = &nr->imcra;
    float *          values = state->average;
    float *          work   = state->work[0];
    float            levels[2 * NR_BINS];
    float            decibel[2][NR_BINS];
    float            before = values[AVERAGE_MEAN];
    float            start  = values[AVERAGE_START];
    float            end    = values[AVERAGE_END];
    float            count;
    float            sum = 0;
    int              first;
    int              i;

    nr_smooth(values, prior, values, NR_BINS, nr->parameters.alpha_average);
    smooth_bins(state, values, filter_local, 4, lead, skip, values + AVERAGE_LOCAL);
    smooth_bins(state, values, filter_global, 32, 31, 16, values + AVERAGE_GLOBAL);

    values[AVERAGE_MEAN] = 0;
    first                = (int)(start - 1.0f);
    for (i = first; (float)i < end; i++)
        sum += values[i];
    values[AVERAGE_MEAN] = sum / ((end + 1.0f) - start);

    nr_replace_below(values + AVERAGE_LOCAL, decibel[0], NR_BINS, 0, SMALLEST);
    nr_replace_below(values + AVERAGE_GLOBAL, decibel[1], NR_BINS, 0, SMALLEST);
    for (i = 0; i < 2; i++)
    {
        audio_log10(decibel[i], decibel[i], NR_BINS);
        audio_scale(decibel[i], NR_BINS, 10.0f);
    }
    for (i = 0; i < NR_BINS; i++)
    {
        levels[i]           = presence_level(decibel[0][i], decibel[0][i], 1.0f);
        levels[NR_BINS + i] = presence_level(decibel[1][i], decibel[0][i], 1.0f);
    }

    count = values[AVERAGE_LOW] + values[AVERAGE_HIGH];
    sum   = 0;
    if (count > 3.0f)
        for (i = 2; (float)i < count - 1.0f; i++)
            sum += levels[i];
    if (sum / (count - 3.0f) < 0.25f)
        for (i = (int)(values[AVERAGE_LOW] - 1.0f); (float)i < values[AVERAGE_HIGH]; i++)
            levels[i] = LEVEL_LOWEST;

    audio_multiply(levels + NR_BINS, levels, work, NR_BINS);
    audio_scale(work, NR_BINS, frame_presence(values, before));
    audio_fill(state->absence, NR_BINS, 1.0f);
    nr_add(state->absence, work, state->absence, NR_BINS);
    nr_limit_max(state->absence, state->absence, NR_BINS, ABSENCE_MAX);
}

static void negative_exponential(const float *in, float *out, int bins)
{
    memcpy(out, in, bins * sizeof(*out));
    audio_scale(out, bins, -1.0f);
    audio_exp(out, out, bins);
}

static void indicate_presence(struct nr_state *nr)
{
    struct nr_imcra * state = &nr->imcra;
    const float       ratio = nr->parameters.mode3_ratio;
    const float32x4_t limit = vdupq_n_f32(ratio);
    int               i;

    for (i = 0; i + 4 <= NR_BINS; i += 4)
    {
        float32x4_t minimum  = vld1q_f32(state->minimum + i);
        float32x4_t estimate = vrecpeq_f32(minimum);

        estimate = vmulq_f32(estimate, vrecpsq_f32(estimate, minimum));
        estimate = vmulq_f32(estimate, vrecpsq_f32(estimate, minimum));
        estimate = vmulq_f32(vld1q_f32(state->power + i), estimate);
        vst1q_f32(state->indicator + i, audio_mask(vdupq_n_f32(1.0f), audio_greater(estimate, limit)));
    }
    for (; i < NR_BINS; i++)
        state->indicator[i] = ratio >= state->power[i] / state->minimum[i] ? 0 : 1.0f;
}

static void estimate_noise_mode2(struct nr_state *nr)
{
    const struct nr_parameters *parameters = &nr->parameters;
    struct nr_imcra *           state      = &nr->imcra;
    float *                     a          = state->work[0];
    float *                     b          = state->work[1];
    float *                     c          = state->work[2];
    float                       ones[NR_BINS];

    audio_fill(ones, NR_BINS, 1.0f);
    estimate_absence(nr, state->previous_prior, 21, 11);
    memcpy(a, state->absence, NR_BINS * sizeof(*a));
    audio_scale(a, NR_BINS, -1.0f);
    nr_add(ones, a, a, NR_BINS);
    nr_divide(state->absence, a, a, NR_BINS);
    negative_exponential(state->exponent, c, NR_BINS);
    nr_add(ones, state->prior, b, NR_BINS);
    audio_multiply(b, c, b, NR_BINS);
    audio_multiply(a, b, a, NR_BINS);
    nr_add(ones, a, a, NR_BINS);
    nr_divide(ones, a, state->presence, NR_BINS);
    nr_smooth(state->presence, state->indicator, state->presence, NR_BINS, parameters->mode3_alpha_presence);
    nr_smooth(ones, state->presence, b, NR_BINS, parameters->alpha_noise);
    nr_blend(state->noise_mean, state->power, b, state->noise_mean, NR_BINS);
    audio_multiply(state->bias, state->noise_mean, state->noise, NR_BINS);
    update_snr(nr);
    memcpy(state->previous_prior, state->prior, NR_BINS * sizeof(*a));
}

int nr_average_noise(struct nr_imcra *state, int bins, int average_frames)
{
    float32x4_t scales;
    float       scale;
    float       old;
    int         i;

    if (state->frames > average_frames)
        return 0;
    if (state->frames == 1)
        audio_fill(state->previous, bins, 1.0f);
    scale  = 1.0f / (float)state->frames;
    old    = (float)(state->frames - 1);
    scales = vdupq_n_f32(scale);
    for (i = 0; i + 4 <= bins; i += 4)
        vst1q_f32(state->noise_mean + i,
                  vmulq_f32(vmlaq_n_f32(vld1q_f32(state->power + i), vld1q_f32(state->noise_mean + i), old), scales));
    for (; i < bins; i++)
        state->noise_mean[i] = (state->power[i] + old * state->noise_mean[i]) * scale;
    memcpy(state->noise, state->noise_mean, bins * sizeof(float));
    return 1;
}

void nr_track_noise(struct nr_imcra *state, int bins, const struct nr_tracker *tracker)
{
    float *a     = state->work[0];
    float *b     = state->work[1];
    int    first = state->frames == tracker->average_frames + 1;
    float *speech = state->speech;
    float  ones[NN_BINS];
    int    i;

    audio_fill(ones, bins, 1.0f);
    if (first)
        memcpy(state->noise, state->noise_mean, bins * sizeof(float));
    nr_limit_min(state->noise, a, bins, SMALLEST);
    nr_divide(state->power, a, state->posterior, bins);
    audio_fill(a, bins, tracker->eta / (tracker->eta + 1.0f));
    audio_multiply(state->posterior, a, state->exponent, bins);
    negative_exponential(state->exponent, a, bins);
    audio_fill(b, bins, tracker->eta + 1.0f);
    audio_multiply(b, a, a, bins);
    nr_add(ones, a, a, bins);
    nr_divide(ones, a, speech, bins);
    if (first)
        memcpy(state->presence, speech, bins * sizeof(float));
    else
        nr_smooth(state->presence, speech, state->presence, bins, tracker->alpha_presence);
    for (i = 0; i < bins; i++)
        if ((double)state->presence[i] > 0.99 && (double)speech[i] > 0.99)
            speech[i] = 0.99f;
    audio_multiply(state->bias, state->noise, a, bins);
    nr_blend(a, state->power, speech, state->noise_mean, bins);
    nr_smooth(state->noise, state->noise_mean, state->noise, bins, tracker->alpha_noise);
}

static void estimate_noise_mode4(struct nr_state *nr)
{
    const struct nr_parameters *parameters = &nr->parameters;
    struct nr_imcra *           state      = &nr->imcra;
#ifdef CHIP_IFORD
    const struct nr_tracker     tracker    = parameters->mode4;
#else
    const struct nr_tracker     tracker    = {parameters->average_frames, parameters->eta_optimum,
                                              parameters->alpha_presence, parameters->mode4_alpha_noise};
#endif

    nr_power(nr->input, state->power, NR_BINS);
    if (!nr_average_noise(state, NR_BINS, tracker.average_frames))
        nr_track_noise(state, NR_BINS, &tracker);
#ifdef CHIP_IFORD
    nr_update_prior(state, NR_BINS, tracker.alpha_prior);
#else
    nr_update_prior(state, NR_BINS, parameters->mode4_alpha_prior);
#endif
}

void nr_remember_gain(float *gain, float *memory, int count, float alpha)
{
    int i;

    for (i = 0; i + 4 <= count; i += 4)
    {
        float32x4_t value = vmaxq_f32(vmulq_n_f32(vld1q_f32(memory + i), alpha), vld1q_f32(gain + i));

        vst1q_f32(gain + i, value);
        vst1q_f32(memory + i, value);
    }
    for (; i < count; i++)
    {
        float value = alpha * memory[i];

        if (value < gain[i])
            value = gain[i];
        gain[i]   = value;
        memory[i] = value;
    }
}

#ifndef CHIP_IFORD
static void balance_gain(float *gain, const float *power, int count, float delta)
{
    float shaped = 0;
    float linear = 0;
    float scale;
    int   i;

    if (count <= 0)
        return;
    for (i = 0; i < count; i++)
    {
        float value = gain[i];

        gain[i] = (float)((double)value * sin((double)value * 1.5707963267948966));
        shaped += gain[i] * power[i];
        linear += value * power[i];
    }
    scale = linear / (shaped + 1e-8f);
    scale = (float)sqrt((double)((scale + delta * scale) / (1.0f + scale * scale * delta)));
    for (i = 0; i + 4 <= count; i += 4)
        vst1q_f32(gain + i, vmulq_n_f32(vld1q_f32(gain + i), scale));
    for (; i < count; i++)
        gain[i] = gain[i] * scale;
}

static int bound_bin(const struct nr_state *nr, int bound)
{
    int bin = (int)round((double)(1.0f + (float)bound / (float)nr->sample_rate * 256.0f));

    if (bin < 0)
        return 0;
    return bin < NR_BINS ? bin : NR_BINS;
}
#endif

void nr_limit_gain(struct nr_imcra *state, int bins, float *correction)
{
    float *squares = state->work[1];
    int    i;

    audio_fill(state->work[0], bins, 2.0f);
    audio_pow(state->gain, state->work[0], squares, bins);
    audio_multiply(squares, state->power, squares, bins);
    audio_fill(correction, bins, 1.0f);
    for (i = 0; i < bins; i++)
        if (state->noise[i] > squares[i])
            correction[i] = squares[i] / state->noise[i];
    nr_limit_max(correction, correction, bins, 1.0f);
    nr_limit_min(correction, correction, bins, SMALLEST);
}

static void smooth_gain(struct nr_state *nr)
{
    float *gain = nr->imcra.gain;
    int    half = nr->smoothing / 2;
    float  sum;
    int    i;

    if (!half)
        return;
    sum     = nr_window_sum(gain, half);
    gain[0] = nr->smoothing_scale * sum;
    for (i = 1; i < NR_BINS; i++)
    {
        sum = sum + gain[i + half < NR_BINS ? i + half : 2 * (NR_BINS - 1) - i - half] -
              gain[i > half ? i - half - 1 : half - i + 1];
        gain[i] = nr->smoothing_scale * sum;
    }
}

static void shape_gain(struct nr_state *nr)
{
#ifndef CHIP_IFORD
    const struct nr_parameters *parameters = &nr->parameters;
#endif
    struct nr_imcra *           state      = &nr->imcra;
    float *                     correction = state->work[3];
#ifndef CHIP_IFORD
    int                         split;

    if (parameters->farfield)
    {
        split = bound_bin(nr, parameters->bound[0]);
        nr_remember_gain(state->gain, state->gain_memory, split, parameters->alpha[0]);
        nr_remember_gain(state->gain + split, state->gain_memory + split, NR_BINS - split, parameters->alpha[1]);
        balance_gain(state->gain, state->power, split, parameters->delta[0]);
        balance_gain(state->gain + split, state->power + split, NR_BINS - split, parameters->delta[1]);
    }
#endif
    nr_limit_gain(state, NR_BINS, correction);
#ifndef CHIP_IFORD
    if (parameters->farfield)
        audio_multiply(state->gain, correction, state->gain, bound_bin(nr, parameters->bound[1]));
    else
#endif
    {
        audio_multiply(state->gain, correction, state->gain, NR_BINS);
        audio_multiply(state->gain, correction, state->gain, NR_BINS);
    }
    nr_limit_max(state->gain, state->gain, NR_BINS, 1.0f);
    nr_limit_min(state->gain, state->gain, NR_BINS, 0);
    smooth_gain(nr);
    if (nr->fade && nr_is_starting(nr))
        audio_scale(state->gain, NR_BINS, nr->fade_gain);
#ifdef CHIP_IFORD
    if (nr->parameters.sinetone.enable)
    {
        nr_find_tones(nr, state->power, NR_BINS);
        nr_keep_tones(nr, state->gain, NR_BINS);
    }
#endif
}

void nr_wiener_gain(struct nr_imcra *state, int bins)
{
    float *work = state->work[1];

    audio_fill(work, bins, 1.0f);
    nr_add(state->prior, work, work, bins);
    nr_divide(state->prior, work, state->gain, bins);
    nr_limit_max(state->gain, state->gain, bins, 1.0f);
    nr_limit_min(state->gain, state->gain, bins, SMALLEST);
    audio_fill(state->work[0], bins, 2.0f);
    audio_pow(state->gain, state->work[0], state->work[2], bins);
    audio_multiply(state->work[2], state->posterior, state->previous, bins);
}

#ifndef CHIP_IFORD
static void mask_quiet_bins(struct nr_state *nr)
{
    struct nr_imcra *state = &nr->imcra;
    float            mask[NR_BINS];
    int              i;

    nr_power(nr->output, state->power, NR_BINS);
    for (i = 0; i < NR_BINS; i++)
        mask[i] = (double)state->power[i] <= FARFIELD_POWER ? 0 : 1.0f;
    smooth_wide(state, mask, mask);
    nr_complex_scale(nr->output, mask, nr->output, NR_BINS);
}
#endif

static void apply_gain(struct nr_state *nr)
{
    nr_wiener_gain(&nr->imcra, NR_BINS);
    shape_gain(nr);
    nr_complex_scale(nr->output, nr->imcra.gain, nr->output, NR_BINS);
#ifndef CHIP_IFORD
    if (nr->parameters.farfield)
        mask_quiet_bins(nr);
#endif
}

static void estimate_speech(struct nr_imcra *state)
{
    float exponential[NR_BINS];
    int   i;

    update_exponent(state);
    nr_limit_max(state->absence, state->absence, NR_BINS, ABSENCE_MAX);
    negative_exponential(state->exponent, exponential, NR_BINS);
    for (i = 0; i < NR_BINS; i++)
    {
        float absence = state->absence[i];
        float ratio   = (absence / (1.0f - absence)) * exponential[i];

        state->speech[i] = (double)absence >= 0.9 ? 0 : 1.0f / ((ratio + state->prior[i] * ratio) + 1.0f);
    }
}

static void estimate_noise(struct nr_state *nr)
{
    struct nr_imcra *state = &nr->imcra;

    start_frame(nr);
    track_power(nr);
    if (nr->filter_mode == 2)
    {
        if (start_window(nr))
            update_minima(nr);
        indicate_presence(nr);
        estimate_noise_mode2(nr);
        estimate_speech(state);
        return;
    }
    track_masked_power(nr);
    estimate_presence(nr);
#ifndef CHIP_IFORD
    if (nr->filter_mode == 1)
        count_quiet_frames(nr);
#endif
    update_noise(nr);
    if (nr->filter_mode == 1)
        estimate_absence(nr, state->prior, 3, 2);
    update_snr(nr);
    estimate_speech(state);
}

void nr_imcra_run(struct nr_state *nr, float *spectrum)
{
    struct nr_imcra *state = &nr->imcra;
    int              run   = nr_next_frame(nr);

    if (nr_energy(nr->input, NR_BINS, INPUT_SCALE) == 0.0f)
        return;
    nr_copy_input(nr);
    if (run)
    {
        if (state->frames < FRAME_LIMIT)
            state->frames++;
        if (nr->filter_mode == 4)
            estimate_noise_mode4(nr);
        else
            estimate_noise(nr);
        apply_gain(nr);
    }
    else
        nr_complex_scale(nr->output, state->gain, nr->output, NR_BINS);
    nr_scale_bins(nr->output, NR_BINS, 65536.0f);
    memcpy(spectrum, nr->output, sizeof(nr->output));
}
