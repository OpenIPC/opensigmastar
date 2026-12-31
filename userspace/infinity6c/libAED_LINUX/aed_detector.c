#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "aed_internal.h"

#define PRE_EMPHASIS    0.97f
#define ENERGY_LOUD     100.0f
#define LOUD_FRAMES_MAX 312
#define PENDING_MAX     469
#define SEGMENT_MIN     16
#define DCT_STEP        0.120830484f
#define DCT_SCALE       0.2773501f
#define RANGE_TO_SIGMA  0.7413f

void aed_detector_init(struct aed_detector *detector)
{
    int row, band;

    memset(detector, 0, sizeof(*detector));
    for (row = 0; row < AED_CEPSTRUM; row++)
    {
        float step = (float)(row + 1) * DCT_STEP;

        for (band = 0; band < AED_MEL_BANDS; band++)
            detector->dct[row][band] = (float)cos((band + 0.5) * (double)step);
    }
}

void aed_detector_clear_scores(struct aed_detector *detector, unsigned count)
{
    unsigned i;

    for (i = 0; i < count; i++)
        detector->scores[i] = detector->threshold;
}

static float measure_energy(struct aed_detector *detector, const float *data)
{
    float32x4_t sums = vdupq_n_f32(0);
    float       sum, energy;
    int         i;

    for (i = 0; i < AED_HOP; i += 4)
        sums = vmlaq_f32(sums, vld1q_f32(data + i), vld1q_f32(data + i));
    sum    = sum_lanes(sums);
    energy = (float)sqrt((double)((sum + detector->previous_energy) * (1.0f / AED_FFT_POINTS)));
    detector->previous_energy = sum;
    return energy;
}

static void compute_cepstrum(const struct aed_detector *detector, const float *spectrum, float *cepstrum)
{
    float mel[AED_MEL_BANDS] = {0};
    int   i, k;

    for (i = 1; i < AED_BINS - 1; i++)
    {
        float re        = spectrum[2 * i];
        float im        = spectrum[2 * i + 1];
        float magnitude = (float)sqrt((double)(im * im + re * re));
        float lower     = magnitude * aed_mel_weight[i - 1];
        int   band      = aed_mel_band[i - 1];

        if (band > 0)
            mel[band - 1] += lower;
        if (band < AED_MEL_BANDS)
            mel[band] = magnitude + mel[band] - lower;
    }
    for (i = 0; i < AED_MEL_BANDS; i++)
        mel[i] = (float)log((double)(mel[i] > 1.0f ? mel[i] : 1.0f));
    for (k = 0; k < AED_CEPSTRUM; k++)
    {
        float sum = 0;

        for (i = 0; i < AED_MEL_BANDS; i++)
            sum += mel[i] * detector->dct[k][i];
        cepstrum[k] = sum * DCT_SCALE;
    }
}

static int compare(const void *a, const void *b)
{
    float x = *(const float *)a;
    float y = *(const float *)b;

    return (x > y) - (x < y);
}

static float median(const float *sorted, int count)
{
    int middle = (count - 1) / 2;

    if (count & 1)
        return sorted[middle];
    return (sorted[middle] + sorted[middle + 1]) * 0.5f;
}

static float quartile_range(const float *sorted, int count)
{
    int half    = count / 2;
    int upper   = half + (count & 1);
    int quarter = (half - 1) / 2;

    if (half & 1)
        return sorted[quarter + upper] - sorted[quarter];
    return (sorted[quarter + upper] + sorted[quarter + upper + 1]) * 0.5f -
           (sorted[quarter] + sorted[quarter + 1]) * 0.5f;
}

static void compute_features(struct aed_detector *detector)
{
    float *features = detector->features;
    int    count    = detector->frames;
    int    i;

    for (i = 0; i < AED_TRACKS; i++)
        qsort(detector->tracks[i], count, sizeof(float), compare);
    for (i = 0; i < AED_CEPSTRUM; i++)
    {
        features[2 * i]     = median(detector->tracks[i], count);
        features[2 * i + 1] = quartile_range(detector->tracks[i], count) * RANGE_TO_SIGMA;
    }
    features[AED_FEATURES - 2] = quartile_range(detector->tracks[AED_CEPSTRUM], count) * RANGE_TO_SIGMA;
    features[AED_FEATURES - 1] = (float)count;
}

static void classify_segment(struct aed_detector *detector)
{
    unsigned votes = 0, i;
    float    score;

    compute_features(detector);
    score = aed_ann_score(detector->features);
    if (detector->threshold < score)
    {
        if (detector->frames <= detector->loud_frames)
            detector->loud_frames -= detector->frames;
        detector->pending        = 1;
        detector->pending_frames = 0;
    }

    detector->scores[detector->score_index] = score;
    if (++detector->score_index >= detector->score_count)
        detector->score_index = 0;
    for (i = 0; i < detector->score_count; i++)
        votes += detector->scores[i] > detector->threshold;
    if (votes < detector->votes_needed)
        return;
    detector->detected       = 1;
    detector->pending        = 0;
    detector->pending_frames = 0;
    aed_detector_clear_scores(detector, detector->score_count);
}

static void end_segment(struct aed_detector *detector)
{
    memset(detector->tracks, 0, sizeof(detector->tracks));
    detector->recording = 0;
    detector->frames    = 0;
    detector->busy      = 0;
}

static void add_frame(struct aed *aed, float energy)
{
    struct aed_detector *detector = &aed->detector;
    float                cepstrum[AED_CEPSTRUM];
    int                  i;

    aed_fft_forward(&aed->fft, aed->frame);
    compute_cepstrum(detector, aed->frame, cepstrum);
    for (i = 0; i < AED_CEPSTRUM; i++)
        detector->tracks[i][detector->frames] = cepstrum[i];
    detector->tracks[AED_CEPSTRUM][detector->frames] = (float)log((double)energy);
    detector->recording = 1;
    detector->busy      = 1;
    detector->frames++;
}

static void finish_frame(struct aed_detector *detector)
{
    if (detector->pending && ++detector->pending_frames > PENDING_MAX)
    {
        aed_detector_clear_scores(detector, detector->score_count);
        detector->pending        = 0;
        detector->pending_frames = 0;
    }
    if (detector->detected)
        detector->loud_frames = 0;
    else if (!detector->busy && detector->loud_frames > LOUD_FRAMES_MAX)
    {
#ifdef AED_PLAIN_WARNING
        puts("Warning! There is loud sound in the baby environment!");
#else
        ALGO_WRN("Warning! There is loud sound in the baby environment!");
#endif
        detector->loud_frames = 0;
    }
}

static void load_frame(struct aed *aed, const int16_t *audio)
{
    struct aed_detector *detector = &aed->detector;
    float                previous = detector->pre_emphasis;
    int                  i;

    memmove(detector->history, detector->history + AED_HOP, AED_HOP * sizeof(*audio));
    memcpy(detector->history + AED_HOP, audio, AED_HOP * sizeof(*audio));
    for (i = 0; i < AED_FFT_POINTS; i++)
    {
        float value    = detector->history[i];
        float emphasis = value - PRE_EMPHASIS * previous;

        aed->time[i]  = emphasis * (1.0f / 32);
        aed->frame[i] = emphasis * aed_hamming[i] * (1.0f / 1024);
        previous      = value;
    }
    detector->pre_emphasis = detector->history[AED_HOP - 1];
}

void aed_detector_run(struct aed *aed, const int16_t *audio)
{
    struct aed_detector *detector = &aed->detector;
    float                energy;
    int                  complete;

    load_frame(aed, audio);
    detector->detected = 0;
    energy             = measure_energy(detector, aed->time + AED_HOP);
    if (energy > ENERGY_LOUD)
        detector->loud_frames++;
    else if (detector->loud_frames)
        detector->loud_frames--;

    if ((float)detector->vad_threshold < energy)
    {
        add_frame(aed, energy);
        complete = detector->frames == AED_SEGMENT_MAX;
    }
    else
        complete = detector->recording;

    if (complete)
    {
        if (detector->frames >= SEGMENT_MIN)
            classify_segment(detector);
        end_segment(detector);
    }
    finish_frame(detector);
}
