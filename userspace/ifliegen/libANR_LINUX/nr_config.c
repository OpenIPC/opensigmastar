#include <string.h>

#include "anr_internal.h"
#include "audio_neon.h"
#include "nr_vector.h"

#define INTENSITY_MAX    30
#define BAND_MAX         128
#define SMOOTH_LEVEL_MAX 10
#define SAMPLE_SCALE     (1.0f / 65536)

static const int default_bands[ANR_BAND_LIMITS] = {3, 24, 40, 64, 80, 128};
static const int default_intensity[ANR_BANDS]   = {20, 20, 20, 20, 20, 20, 20};

static int fill_band(float *out, int from, int to, int count, float value)
{
    if (to > count)
        to = count;
    for (; from < to; from++)
        out[from] = value;
    return from;
}

static void map_webrtc(struct nr_state *nr, const int *bands, const int *intensity)
{
    float overdrive = 0;
    float floor     = 0;
    int   bin       = 0;
    int   band;

    for (band = 0; band < ANR_BANDS; band++)
    {
        int level = intensity[band];
        int limit = band < ANR_BAND_LIMITS ? bands[band] : NR_BINS;

        if ((unsigned int)level > INTENSITY_MAX)
            ALGO_ERR("[ANR]Fail! ANR filter mode 0 anr_intensity must between [0 , 30].");
        else if (level < 10)
        {
            overdrive = 1.0f;
            floor     = 0.5f - (float)((double)level * 0.025);
        }
        else if (level < 20)
        {
            overdrive = (float)((double)(level - 10) * 0.01) + 1.0f;
            floor     = 0.25f - (float)((double)(level - 10) * 0.0125);
        }
        else
        {
            overdrive = (float)((double)(level - 20) * 0.015) + 1.1f;
            floor     = 0.125f - (float)((double)(level - 20) * 0.0124);
        }
        fill_band(nr->webrtc.overdrive, bin, limit, NR_BINS, overdrive);
        bin = fill_band(nr->webrtc.floor, bin, limit, NR_BINS, floor);
    }
}

static float noise_bias(int level)
{
    if (level <= 10)
        return (float)((double)level * 0.08);
    if (level <= 20)
        return (float)((double)(level - 10) * 0.02) + 0.8f;
    return (float)((double)(level - 20) * 0.04685) + 1.0f;
}

static void map_imcra(struct nr_state *nr, const int *bands, const int *intensity)
{
    float bias = 0;
    int   bin  = 0;
    int   band;

    for (band = 0; band < ANR_BANDS; band++)
    {
        if ((unsigned int)intensity[band] > INTENSITY_MAX)
            ALGO_ERR("[ANR]Fail! ANR filter mode 1-4 anr_intensity must between [0 , 30].");
        else
            bias = noise_bias(intensity[band]);
        bin = fill_band(nr->imcra.bias, bin, band < ANR_BAND_LIMITS ? bands[band] : NR_BINS + 1, NR_BINS + 1, bias);
    }
}

static int network_limit(int band)
{
    double limit = (double)band * 1.25;
    int    bin   = (int)limit;

    return (double)bin < limit ? bin + 1 : bin;
}

static void map_network(struct nr_state *nr, const int *bands, const int *intensity)
{
    float value = 0;
    float sum   = 0;
    int   bin   = 0;
    int   band;

    for (band = 0; band < ANR_BANDS; band++)
    {
        if ((unsigned int)intensity[band] > INTENSITY_MAX)
            ALGO_ERR("[ANR]Fail! ANR filter mode 5 anr_intensity must between [0 , 30].");
        else
            value = noise_bias(intensity[band]);
        bin = fill_band(nr->imcra.bias, bin, band < ANR_BAND_LIMITS ? network_limit(bands[band]) : NR_BINS + 1,
                        NN_BINS, value);
    }
    bin = 0;
    for (band = 0; band < ANR_BANDS; band++)
    {
        int level = intensity[band];

        if ((unsigned int)level > INTENSITY_MAX)
            ALGO_ERR("[ANR]Fail! ANR filter mode 5 anr_intensity must between [0 , 30].");
        else if (level == 0)
            value = 0;
        else if (level == INTENSITY_MAX)
            value = 1.0f;
        else
            value = (float)((double)level * 0.0166666) + 0.5f;
        sum += value;
        bin = fill_band(nr->nn_bias, bin, band < ANR_BAND_LIMITS ? network_limit(bands[band]) : NN_BINS,
                        NN_BINS, value);
    }
    if (sum < 7.0f)
        nr->nn_filter = 1;
}

static void map_intensity(struct nr_state *nr, const int *bands, const int *intensity)
{
    if (nr->filter_mode == ANR_MODE_WEBRTC)
        map_webrtc(nr, bands, intensity);
    else if (nr->filter_mode == ANR_MODE_NN)
        map_network(nr, bands, intensity);
    else
        map_imcra(nr, bands, intensity);
}

static int check_intensity(const AudioAnrConfig *config)
{
    int i;

    for (i = 0; i < ANR_BANDS; i++)
        if ((unsigned int)config->anr_intensity[i] > INTENSITY_MAX)
        {
            ALGO_ERR("[ANR]Fail! Unsupported anr_intensity %d in position %d. [0~30]", config->anr_intensity[i], i);
            return ALGO_ANR_RET_INVALID_INTENSITY;
        }
    for (i = 0; i < ANR_BAND_LIMITS; i++)
    {
        int band = config->anr_intensity_band[i];

        if ((unsigned int)band > BAND_MAX)
        {
            ALGO_ERR("[ANR]Fail! Unsupported anr_intensity_band %d in position %d. [0~128]", band, i);
            return ALGO_ANR_RET_INVALID_INTENSITY;
        }
        if (i && config->anr_intensity_band[i - 1] > band)
        {
            ALGO_ERR("[ANR]Fail! The anr_intensity setting is not in order. \t%d\t%d",
                     config->anr_intensity_band[i - 1], band);
            return ALGO_ANR_RET_INVALID_INTENSITY;
        }
    }
    return ALGO_ANR_RET_SUCCESS;
}

static int check_filter_mode(const struct nr_state *nr, const AudioAnrConfig *config)
{
    if ((unsigned int)config->anr_filter_mode > ANR_MODE_NN)
    {
        ALGO_ERR("[ANR]Fail! Unsupported anr_filter_mode %d. [0~5]", config->anr_filter_mode);
        if (config->anr_filter_mode == ANR_MODE_NN + 1 && config->anr_smooth_level != SMOOTH_LEVEL_MAX)
            return ALGO_ANR_RET_INVALID_SMOOTH_LEVEL;
        return ALGO_ANR_RET_INVALID_FILTER_MODE;
    }
    if (config->anr_filter_mode != ANR_MODE_NN)
        return ALGO_ANR_RET_SUCCESS;
    if (config->anr_converge_speed != NR_SPEED_MID && config->anr_converge_speed != NR_SPEED_HIGH)
    {
        ALGO_ERR("[ANR]Fail! Unsupported anr_converge_speed %d. "
                 "The anr_filter_mode 5 only supports anr_converge_speed 1 and 2.",
                 config->anr_converge_speed);
        return ALGO_ANR_RET_INVALID_CONVERGE_SPEED;
    }
    if (nr->sample_rate == IAA_ANR_SAMPLE_RATE_48000)
    {
        ALGO_ERR("[ANR]Fail! Unsupported 48kHz sample rate. "
                 "The anr_filter_mode 5 is only support sample rate 8kHz, 16kHz and 32kHz in "
                 "Vers.1, Vers.2, Vers.4 and Vers.5.");
        return ALGO_ANR_RET_INVALID_SAMPLE_RATE;
    }
    return ALGO_ANR_RET_SUCCESS;
}

static int check_config(const struct nr_state *nr, const AudioAnrConfig *config)
{
    int ret;

    if (config->anr_enable > 1)
    {
        ALGO_ERR("[ANR]Fail! Unsupported ANR configuration anr_enable %d. [0 or 1]", config->anr_enable);
        return ALGO_ANR_RET_INVALID_ENABLE;
    }
    if (config->user_mode > 2)
    {
        ALGO_ERR("[ANR]Fail! Unsupported ANR configuration user_mode %d. [0~2]", config->user_mode);
        return ALGO_ANR_RET_INVALID_MODE;
    }
    if (config->anr_enable && config->user_mode)
    {
        ret = check_intensity(config);
        if (ret)
            return ret;
        if (config->anr_smooth_level > SMOOTH_LEVEL_MAX)
        {
            ALGO_ERR("[ANR]Fail! Unsupported anr_smooth_level %d. [0~10]", config->anr_smooth_level);
            return ALGO_ANR_RET_INVALID_SMOOTH_LEVEL;
        }
        if ((unsigned int)config->anr_converge_speed > NR_SPEED_HIGH)
        {
            ALGO_ERR("[ANR]Fail! Unsupported anr_converge_speed %d. [0~2]", config->anr_converge_speed);
            return ALGO_ANR_RET_INVALID_CONVERGE_SPEED;
        }
    }
    return check_filter_mode(nr, config);
}

int nr_configure(struct nr_state *nr, const AudioAnrConfig *config)
{
    int ret = check_config(nr, config);

    if (ret)
        return ret;
    nr->filter_mode = config->anr_filter_mode;
    map_intensity(nr, config->anr_intensity_band, config->anr_intensity);
    if (config->user_mode == 0)
    {
        nr->smoothing       = SMOOTH_LEVEL_MAX;
        nr->smoothing_scale = 1.0f / (SMOOTH_LEVEL_MAX + 1);
        nr->interval        = 2;
        return 0;
    }
    nr->smoothing       = config->anr_smooth_level;
    nr->smoothing_scale = 1.0f / (float)(int)(config->anr_smooth_level + 1);
    if (config->anr_converge_speed == NR_SPEED_MID)
        nr->interval = 2;
    else
        nr->interval = config->anr_converge_speed == NR_SPEED_HIGH ? 1 : 3;
    return 0;
}

void nr_init(struct nr_state *nr, const AudioAnrInit *init)
{
    memset(nr, 0, sizeof(*nr));
    nr->sample_rate = init->sample_rate;
    nr->interval    = 2;
    nr->smoothing       = SMOOTH_LEVEL_MAX;
    nr->smoothing_scale = 1.0f / (SMOOTH_LEVEL_MAX + 1);
    audio_debug_init(&nr->debug);
    nr_default_parameters(&nr->parameters);
    nr_webrtc_init(&nr->webrtc);
    nr_imcra_init(&nr->imcra, init->sample_rate);
    nr_network_init(&nr->network);
    map_intensity(nr, default_bands, default_intensity);
    anr_resampler_init(&nr->resampler, init->sample_rate);
}

static unsigned int start_frames(const struct nr_state *nr)
{
    return (unsigned int)((double)nr->sample_rate * 0.5 / ANR_POINTS);
}

int nr_is_starting(const struct nr_state *nr)
{
    return nr->runs < start_frames(nr);
}

int nr_has_started(const struct nr_state *nr)
{
    return nr->runs > start_frames(nr);
}

void nr_copy_input(struct nr_state *nr)
{
    if (!nr->has_reference)
        memcpy(nr->output, nr->input, sizeof(nr->output));
}

void nr_count_run(struct nr_state *nr)
{
    if (nr->runs <= start_frames(nr))
        nr->runs++;
}

int nr_next_frame(struct nr_state *nr)
{
    int frame = ++nr->frame;

    nr_count_run(nr);
    if (frame >= nr->interval)
        nr->frame = 0;
    return frame == 1;
}

static float sum_bins(const float *values)
{
    float32x4_t sums = vdupq_n_f32(0);
    int         i;

    for (i = 0; i < NR_BINS - 1; i += 4)
        sums = vaddq_f32(sums, vld1q_f32(values + i));
    return audio_sum_lanes(sums);
}

float nr_speech_level(const struct nr_state *nr)
{
    if (nr->filter_mode == ANR_MODE_WEBRTC)
        return nr->gain_sum;
    return sum_bins(nr->imcra.speech) + nr->imcra.speech[NR_BINS - 1];
}

void nr_run(struct nr_state *nr, float *data)
{
    const float *input = data;
    int          i;

    if (nr->debug.bypass)
        return;
    if (nr->filter_mode == ANR_MODE_NN)
    {
        nr->gain_sum = 0.1f;
        nr_network_run(nr, data);
        return;
    }
    if (nr->has_reference)
    {
        memcpy(nr->output, data, sizeof(nr->output));
        nr_scale_bins(nr->output, NR_BINS, SAMPLE_SCALE);
        input = nr->reference;
    }
    for (i = 0; i < 2 * NR_BINS; i++)
        nr->input[i] = input[i];
    nr_scale_bins(nr->input, NR_BINS, SAMPLE_SCALE);
    nr->gain_sum = 0;
    if (nr->filter_mode == ANR_MODE_WEBRTC)
    {
        nr_webrtc_run(nr, data);
        return;
    }
    nr_imcra_run(nr, data);
    nr->gain_sum = nr->imcra.gain[NR_BINS - 1] + sum_bins(nr->imcra.gain);
}

int nr_read_json(struct nr_state *nr, char *buffer, const char *path, unsigned int size)
{
    struct nr_parameters *       p       = &nr->parameters;
    const struct audio_json_item items[] = {
        {"farfieldScenario", AUDIO_JSON_USHORT, &p->farfield, 1},
        {"farfieldBound1", AUDIO_JSON_USHORT, &p->farfield_bound, 1},
        {"farfieldAlpha1", AUDIO_JSON_FLOAT, &p->farfield_alpha[0], 1},
        {"farfieldAlpha2", AUDIO_JSON_FLOAT, &p->farfield_alpha[1], 1},
        {"farfieldDelta1", AUDIO_JSON_FLOAT, &p->farfield_delta[0], 1},
        {"farfieldDelta2", AUDIO_JSON_FLOAT, &p->farfield_delta[1], 1},
        {"farfieldDelta3", AUDIO_JSON_FLOAT, &p->farfield_delta[2], 1},
        {"sinetoneScenario", AUDIO_JSON_USHORT, &p->sinetone.enable, 1},
        {"sinetoneDelta1", AUDIO_JSON_USHORT, &p->sinetone.frames, 1},
        {"sinetoneDelta2", AUDIO_JSON_USHORT, &p->sinetone.lag, 1},
        {"sinetoneDelta3", AUDIO_JSON_FLOAT, &p->sinetone.deviation, 1},
        {"sinetoneAlpha1", AUDIO_JSON_FLOAT, &p->sinetone.influence, 1},
        {"fmode0DeltaUpPars1", AUDIO_JSON_INT, &p->model_window, 1},
        {"fmode0AlphaDDPrSnr", AUDIO_JSON_FLOAT, &p->prior_weight, 1},
        {"fmode0DeltaPrRange", AUDIO_JSON_FLOAT, &p->pause_limit, 1},
        {"fmode1Vwin", AUDIO_JSON_USHORT, &p->window, 1},
        {"fmode1Bmin", AUDIO_JSON_FLOAT, &p->minimum_bias, 1},
        {"fmode1DeltaY", AUDIO_JSON_FLOAT, &p->power_ratio, 1},
        {"fmode1DeltaS", AUDIO_JSON_FLOAT, &p->smooth_ratio, 1},
        {"fmode1DeltaYt", AUDIO_JSON_FLOAT, &p->absence_ratio, 1},
        {"fmode1AlphaS", AUDIO_JSON_FLOAT, &p->alpha_power, 1},
        {"fmode1AlphaD", AUDIO_JSON_FLOAT, &p->alpha_noise, 1},
        {"fmode1AlphaXi", AUDIO_JSON_FLOAT, &p->alpha_average, 1},
        {"fmode1AlphaEta", AUDIO_JSON_FLOAT, &p->alpha_prior, 1},
        {"fmode2DeltaS", AUDIO_JSON_FLOAT, &p->mode2_ratio, 1},
        {"fmode2AlphaSpp", AUDIO_JSON_FLOAT, &p->mode2_alpha_presence, 1},
        {"fmode4AverageFrame", AUDIO_JSON_USHORT, &p->mode4.average_frames, 1},
        {"fmode4EtaOpt", AUDIO_JSON_FLOAT, &p->mode4.eta, 1},
        {"fmode4AlphaSpp", AUDIO_JSON_FLOAT, &p->mode4.alpha_presence, 1},
        {"fmode4AlphaN", AUDIO_JSON_FLOAT, &p->mode4.alpha_noise, 1},
        {"fmode4AlphaEta", AUDIO_JSON_FLOAT, &p->mode4.alpha_prior, 1},
        {"fmode5SrcOrder", AUDIO_JSON_USHORT, &p->source_order, 1},
        {"fmode5AverageFrame", AUDIO_JSON_USHORT, &p->mode5.average_frames, 1},
        {"fmode5EtaOpt", AUDIO_JSON_FLOAT, &p->mode5.eta, 1},
        {"fmode5AlphaSpp", AUDIO_JSON_FLOAT, &p->mode5.alpha_presence, 1},
        {"fmode5AlphaN", AUDIO_JSON_FLOAT, &p->mode5.alpha_noise, 1},
        {"fmode5AlphaEta", AUDIO_JSON_FLOAT, &p->mode5.alpha_prior, 1},
        {"fmode5Bound1", AUDIO_JSON_FLOAT, &p->network_lowest, 1},
        {"fmode5Delta1", AUDIO_JSON_FLOAT, &p->network_exponent, 1},
        {"fmode5Alpha1", AUDIO_JSON_FLOAT, &p->network_alpha, 1},
    };
    cJSON *      json = audio_json_open("ANR", buffer, path, size);
    unsigned int i;

    if (!json)
        return -1;
    for (i = 0; i < AUDIO_JSON_COUNT(items); i++)
        audio_json_get(json, &items[i]);
    audio_debug_get(&nr->debug, json, "AUDIO_ANR_DUMP", "AUDIO_ANR_BYPASS_ENABLE");
    cJSON_Delete(json);
    if (p->farfield && nr->filter_mode == ANR_MODE_WEBRTC)
    {
        audio_scale(nr->webrtc.overdrive, NR_BINS, p->farfield_delta[1]);
        audio_scale(nr->webrtc.floor, NR_BINS, p->farfield_delta[2]);
    }
    anr_resampler_order(&nr->resampler, p->source_order);
    ALGO_MSG("[ANR] Read and Load json file %s successfully.", path);
    return 0;
}
