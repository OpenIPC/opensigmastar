#include <math.h>
#include <string.h>

#include "bf_internal.h"

#define COVARIANCE_FRAMES (6 * BF_MICS + 1)

static void steer(float phase, float *vector)
{
    double angle = phase;

    vector[0] = (float)cos(angle);
    vector[1] = (float)sin(angle);
}

static void set_vectors(struct bf_matrix *column, struct bf_matrix *row, int mic, float re, float im)
{
    column->value[mic * BF_MICS][0] = re;
    column->value[mic * BF_MICS][1] = im;
    row->value[mic][0]              = re;
    row->value[mic][1]              = -im;
}

static void solve(struct bf_object *bf, int bin, const struct bf_matrix *correlation)
{
    struct bf_matrix column = {{{0}}}, row = {{{0}}}, inverse, product, power;
    float            re, im, scale;
    int              mic;

    for (mic = 0; mic < BF_MICS; mic++)
    {
        float vector[2];

        steer(bf->frequency[bin] * bf->slope[mic], vector);
        set_vectors(&column, &row, mic, vector[0], vector[1]);
    }
    inverse = *correlation;
    for (mic = 0; mic < BF_MICS; mic++)
        inverse.value[mic * (BF_MICS + 1)][0] += bf->loading[bin];
    bf_matrix_invert(&inverse, &inverse);
    bf_matrix_multiply(&inverse, &column, &product);
    bf_matrix_multiply(&row, &inverse, &power);
    bf_matrix_multiply(&power, &column, &power);

    re    = power.value[0][0];
    im    = power.value[0][1];
    scale = 1.0f / (im * im + re * re);
    for (mic = 0; mic < BF_MICS; mic++)
    {
        const float *value  = product.value[mic * BF_MICS];
        float *      weight = &bf->weight[mic][2 * bin];

        weight[0] = (im * value[1] + re * value[0]) * scale;
        weight[1] = (im * value[0] - re * value[1]) * scale;
    }
}

void bf_set_loading(struct bf_object *bf, const int *band, const int *intensity)
{
    int bin, i = 0;

    for (bin = 0; bin < BF_BINS; bin++)
    {
        while (i < BF_BANDS && bin >= band[i])
            i++;
        bf->loading[bin] = (float)intensity[i] * bf->loading_step;
    }
}

void bf_measure_spacing(struct bf_object *bf)
{
    int a, b;

    for (a = 0; a < BF_MICS; a++)
        for (b = 0; b < BF_MICS; b++)
        {
            float x = bf->position[a].x - bf->position[b].x;
            float y = bf->position[a].y - bf->position[b].y;

            bf->spacing[a][b] = sqrtf(y * y + x * x);
        }
}

void bf_measure_delays(struct bf_object *bf)
{
    double angle  = (double)bf->direction * 0.017453292222222222;
    double cosine = cos(angle), sine = sin(angle);
    double scale  = 2 * BF_PI / (double)bf->sound_speed;
    int    mic, bin;

    for (mic = 0; mic < BF_MICS; mic++)
    {
        const struct bf_position *position = &bf->position[mic];
        float offset = (float)((double)position->y * sine + (double)position->x * cosine);

        bf->slope[mic] = (float)((double)offset * scale);
    }
    if (bf->mode != BF_MODE_POSTFILTER && bf->mode != BF_MODE_POSTFILTER2)
        return;
    for (mic = 1; mic < BF_MICS; mic++)
        for (bin = 0; bin < BF_BINS; bin++)
            steer(bf->frequency[bin] * (bf->slope[mic] - bf->slope[0]), &bf->steering[mic - 1][2 * bin]);
}

void bf_set_fixed_weights(struct bf_object *bf)
{
    double angle = (double)(bf->fixed_direction * 0.0055555557f) * BF_PI;
    float  sine = (float)sin(angle), cosine = (float)cos(angle);
    float  scale = (float)(2 * BF_PI / (double)bf->sound_speed);
    int    mic, bin, i;

    for (mic = 0; mic < BF_MICS; mic++)
        bf->slope[mic] = (bf->position[mic].x * cosine + bf->position[mic].y * sine) * scale;
    for (bin = 0; bin < BF_BINS; bin++)
    {
        struct bf_matrix diffuse = {{{0}}};

        for (i = 0; i < BF_ENTRIES; i++)
        {
            float phase = scale * bf->spacing[i / BF_MICS][i % BF_MICS] * bf->frequency[bin];
            float value = phase != 0.0f ? (float)sin((double)phase) / phase : 1.0f;

            diffuse.value[i][0] = value * (1.0f / BF_MICS);
        }
        solve(bf, bin, &diffuse);
    }
}

static void normalise(const struct bf_matrix *in, struct bf_matrix *out)
{
    float re = in->value[0][0], im = in->value[0][1], scale;
    int   i;

    for (i = 1; i < BF_MICS; i++)
    {
        re += in->value[i * (BF_MICS + 1)][0];
        im += in->value[i * (BF_MICS + 1)][1];
    }
    scale = im * im + re * re;
    scale = 1.0f / (scale == 0.0f ? BF_EPSILON : scale);
    for (i = 0; i < BF_ENTRIES; i++)
    {
        out->value[i][0] = (in->value[i][1] * im + in->value[i][0] * re) * scale;
        out->value[i][1] = (in->value[i][1] * re - in->value[i][0] * im) * scale;
    }
}

static void add_covariance(struct bf_object *bf, float *average, const float *current)
{
    const int count = BF_ENTRIES * 2;

    if (!bf->covariance_frames)
        memcpy(average, current, sizeof(struct bf_matrix));
    else if (!bf->config.noise_estimation)
        nr_smooth(current, average, average, count, 0.1f);
    else if (bf->covariance_frames < COVARIANCE_FRAMES)
    {
        audio_scale(average, count, (float)bf->covariance_frames);
        nr_add(average, current, average, count);
        audio_scale(average, count, 1.0f / (float)(bf->covariance_frames + 1));
    }
    else
        nr_smooth(current, average, average, count, 1.0f / (6 * BF_MICS));
}

void bf_update_covariance(struct bf_object *bf)
{
    int bin, mic;

    for (bin = 0; bin < BF_BINS; bin++)
    {
        struct bf_matrix column = {{{0}}}, row = {{{0}}}, current;

        for (mic = 0; mic < BF_MICS; mic++)
        {
            const float *value = &bf->spectrum[mic][2 * bin];
            double       scale = bf->calibration ? 256.0 : 256.0 * (1.0 - (double)bf->mic_gain[mic][bin]);

            set_vectors(&column, &row, mic, (float)((double)value[0] * scale), (float)((double)value[1] * scale));
        }
        bf_matrix_multiply(&column, &row, &current);
        normalise(&current, &current);
        if (bf->calibration)
            audio_scale(current.value[0], BF_ENTRIES * 2, 1.0f - bf->mic_gain[0][bin]);
        add_covariance(bf, bf->covariance[bin].value[0], current.value[0]);
    }
    if (!bf->config.noise_estimation)
        bf->covariance_frames = bf->covariance_frames ? bf->covariance_frames : 1;
    else if (bf->covariance_frames < COVARIANCE_FRAMES)
        bf->covariance_frames++;
}

void bf_update_weights(struct bf_object *bf)
{
    int bin;

    for (bin = 0; bin < BF_BINS; bin++)
        solve(bf, bin, &bf->covariance[bin]);
}
