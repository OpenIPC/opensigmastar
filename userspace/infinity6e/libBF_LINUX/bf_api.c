#include <math.h>
#include <string.h>

#include "bf_internal.h"

#define BF_MAGIC           0x30513057
#ifdef BF_NO_VAD
#define BF_BUFFER_SIZE     0x17f5c
#define BF_ENHANCER        0x74a4
#define BF_OVERLAP         0x17754
#define SILENCE_ENERGY     1e-10f
#else
#define BF_BUFFER_SIZE     0x3050c
#define BF_ENHANCER        0x1f628
#define BF_OVERLAP         0x2f8d8
#define SILENCE_ENERGY     1e-6f
#endif
#define SAMPLE_RANGE       32767.0f
#define SAME_ANGLE         (-0x8000)
#define NOISE_GATE_MIN     (-80)
#define SUPPRESSION_MAX    30
#define VAD_VOTE_FRAMES    100
#define COVARIANCE_COUNT   128

_Static_assert(sizeof(struct bf_object) == BF_BUFFER_SIZE, "size of the BF object");
_Static_assert(offsetof(struct bf_object, enhancer) == BF_ENHANCER, "offset of the enhancer");
_Static_assert(offsetof(struct bf_object, overlap) == BF_OVERLAP, "offset of the overlap");

static const int16_t gate_level[1 - NOISE_GATE_MIN] = {
    32767, 29203, 26027, 23197, 20674, 18426, 16422, 14636, 13044, 11626, 10361, 9234, 8230, 7335, 6537, 5826, 5193,
    4628,  4125,  3676,  3276,  2920,  2602,  2319,  2067,  1842,  1642,  1463,  1304, 1162, 1036, 923,  823,  733,
    653,   582,   519,   462,   412,   367,   327,   292,   260,   231,   206,   184,  164,  146,  130,  116,  103,
    92,    82,    73,    65,    58,    51,    46,    41,    36,    32,    29,    26,   23,   20,   18,   16,   14,
    13,    11,    10,    9,     8,     7,     6,     5,     4,     3,     2,     1,    1,
};

static int get_gate_level(int dbfs)
{
    return gate_level[dbfs >= 0 ? 0 : dbfs < NOISE_GATE_MIN ? -NOISE_GATE_MIN : -dbfs];
}

static int fft_init(struct bf_fft *fft)
{
    fft->ready  = 0;
    fft->tables = ne10_fft_init_r2c_float32(fft->tables, fft->points);
    if (!fft->tables)
        return -1;
    fft->ready = 1;
    return 0;
}

void bf_fft_forward(struct bf_fft *fft, float *data)
{
    ne10_fft_r2c_1d_float32_neon((ne10_fft_cpx_float32_t *)fft->scratch, data, fft->tables);
    memcpy(data, fft->scratch, BF_WINDOW * sizeof(float));
}

void bf_fft_inverse(struct bf_fft *fft, float *data)
{
    memcpy(fft->scratch, data, sizeof(fft->scratch));
    memset(data, 0, sizeof(fft->scratch));
    ne10_fft_c2r_1d_float32_neon(data, (ne10_fft_cpx_float32_t *)fft->scratch, fft->tables);
}

static float get_bin(double frequency, unsigned int rate)
{
    return (float)round(frequency / (double)(float)rate * BF_WINDOW + 1.0);
}

static int check_parameters(const AudioBfInit *init)
{
    if (init->point_number != BF_FRAME)
    {
        ALGO_ERR("[BF] This library only support %d point number!!", BF_FRAME);
        return -1;
    }
    if (init->channel != BF_MICS)
    {
        ALGO_ERR("[BF] This library only support %d Microphones!!", BF_MICS);
        return -1;
    }
    return 0;
}

#ifndef BF_NO_VAD
static void start_vad(struct bf_object *bf)
{
    VadInit   init   = {bf->point_number, 1, bf->sample_rate};
    VadConfig config = {VAD_VOTE_FRAMES, VAD_SEN_LOW};

    IaaVad_Config(IaaVad_Init((char *)bf->vad, &init), &config);
}
#endif

static BF_HANDLE start(struct bf_object *bf, const AudioBfInit *init)
{
    struct bf_enhancer *e   = &bf->enhancer;
    float               sum = 0.0f;
    int                 i;

    bf->point_number     = init->point_number;
    bf->sample_rate      = init->sample_rate;
    bf->distance         = (float)init->mic_distance / 100.0f;
    bf->channel          = init->channel;
#ifndef BF_NO_VAD
    bf->magic            = BF_MAGIC;
#endif
    bf->fft.points       = BF_WINDOW;
    bf->noise_gate_dbfs  = NOISE_GATE_MIN;
    bf->noise_gate       = get_gate_level(NOISE_GATE_MIN);
    bf->noise_estimation = 1;
    bf->output_gain      = 0.7f;
    e->suppression       = 8.0f;
    e->low_bin           = get_bin(50.0, init->sample_rate);
    e->high_bin          = get_bin(10000.0, init->sample_rate);
    if (!(e->high_bin < (float)BF_BINS))
        e->high_bin = BF_BINS;
    e->speech_low_bin  = get_bin(500.0, init->sample_rate);
    e->speech_high_bin = get_bin(3500.0, init->sample_rate);
#ifndef BF_NO_VAD
    start_vad(bf);
#endif
    bf->fft.tables = (ne10_fft_r2c_cfg_float32_t)(bf + 1);
    if (fft_init(&bf->fft))
    {
        ALGO_ERR("[BF]Initialization fail!\t");
        return NULL;
    }
    for (i = 0; i < BF_BINS; i++)
    {
        e->clean[i]             = 1.0f;
        bf->ones[i]             = 1.0f;
#ifndef BF_NO_VAD
        bf->covariance[i][0][0] = 1.0f;
        bf->covariance[i][3][0] = 1.0f;
#endif
    }
    for (i = 0; i < BF_WINDOW / 2; i++)
    {
        bf->window[i] = (float)(0.54 - 0.46 * cos(2.0 * M_PI * i / (BF_WINDOW - 1)));
        sum += bf->window[i] * bf->window[i];
    }
    e->window_norm  = sqrtf(sum + sum);
    bf->initialized = 1;
    return bf;
}

unsigned int IaaBf_GetBufferSize(void)
{
    unsigned int size = ne10_fft_size_r2c_float32(BF_WINDOW) + BF_BUFFER_SIZE;

    ALGO_MSG("[BF] Working buffer size = %d bytes\t", size);
    return size;
}

BF_HANDLE IaaBf_Init(char *working_buffer, AudioBfInit *bf_init)
{
    struct bf_object *bf = (struct bf_object *)working_buffer;

    if (!bf || !bf_init)
    {
        ALGO_ERR("[BF] The working buffer or init parameter is NULL!!");
        return NULL;
    }
    if (!audio_check_ic())
    {
        ALGO_ERR("[BF] Platform/License check failed!!");
        return NULL;
    }
    ALGO_MSG("[BF] IC check pass");
    ALGO_MSG("[BF] ver.%04x.%04x.%04x", BF_VERSION_YEAR, BF_VERSION_DATE, BF_VERSION_TIME);
    memset(bf, 0, IaaBf_GetBufferSize());
    if (check_parameters(bf_init))
        return NULL;
    return start(bf, bf_init);
}

BF_HANDLE IaaBf_Reset(BF_HANDLE working_buffer, AudioBfInit *bf_init)
{
    struct bf_object *bf = working_buffer;

    if (!bf || !bf_init)
    {
        ALGO_ERR("[BF] The working buffer or init parameter is NULL!!");
        return NULL;
    }
    if (bf->initialized != 1)
    {
        ALGO_ERR("[BF]Please call IaaBf_Init first!\t");
        return NULL;
    }
    memset(bf, 0, sizeof(*bf));
    if (check_parameters(bf_init))
        return NULL;
    return start(bf, bf_init);
}

BF_HANDLE IaaBf_Config(BF_HANDLE handle, AudioBfConfig *bf_config)
{
    struct bf_object *bf = handle;

    if (!bf || !bf_config)
    {
        ALGO_ERR("[BF] The handle or configuration parameter is NULL!!");
        return NULL;
    }
    if ((unsigned int)bf_config->noise_estimation > 1)
    {
        ALGO_ERR("[BF] noise_estimation setting is not allowed, only for 0 or 1!!");
        return NULL;
    }
    if (bf_config->output_gain < 0.0f)
    {
        ALGO_ERR("[BF] output_gain setting is not allowed, it should be positive value!!");
        return NULL;
    }
    if ((unsigned int)bf_config->noise_supression_mode > SUPPRESSION_MAX)
    {
        ALGO_ERR("[BF] noise_supression_mode setting is not allow, it should between 0 and 15 !!");
        return NULL;
    }
    if (bf_config->noise_gate_dbfs < NOISE_GATE_MIN)
        bf_config->noise_gate_dbfs = NOISE_GATE_MIN;
#ifndef BF_NO_VAD
    if (bf->magic != BF_MAGIC)
    {
        ALGO_ERR(" [BF]The handle pointer seems invalid in %s \t", __func__);
        return NULL;
    }
#endif
    bf->temperature          = bf_config->temperature;
    bf->noise_gate_dbfs      = bf_config->noise_gate_dbfs;
    bf->noise_gate           = get_gate_level(bf_config->noise_gate_dbfs);
    bf->noise_estimation     = bf_config->noise_estimation;
    bf->output_gain          = bf_config->output_gain;
    bf->sound_speed          = (float)((double)bf_config->temperature * 0.6 + 331.0);
    bf->enhancer.suppression = (float)bf_config->noise_supression_mode / 10.0f;
    return bf;
}

int IaaBf_Get_Config(BF_HANDLE handle, AudioBfConfig *bf_config)
{
    struct bf_object *bf = handle;

    if (!bf || !bf_config)
    {
        ALGO_ERR("[BF] The handle or configuration parameter is NULL!!");
        return -1;
    }
#ifndef BF_NO_VAD
    if (bf->magic != BF_MAGIC)
    {
        ALGO_ERR(" [BF]The handle pointer seems invalid in %s \t", __func__);
        return -1;
    }
#endif
    bf_config->temperature     = bf->temperature;
    bf_config->noise_gate_dbfs = bf->noise_gate_dbfs;
    return 0;
}

static float push_audio(struct bf_object *bf, const int16_t *samples)
{
    float energy = 0.0f;
    int   mic, i;

    for (mic = 0; mic < BF_MICS; mic++)
    {
        float *history = bf->history[mic];

        memmove(history, history + BF_FRAME, (BF_WINDOW - BF_FRAME) * sizeof(float));
        for (i = 0; i < BF_FRAME; i++)
            history[BF_WINDOW - BF_FRAME + i] = samples[BF_MICS * i + mic];
    }
    for (i = 0; i < BF_WINDOW; i++)
        energy += bf->history[0][i] * bf->history[0][i];
    return energy;
}

static void analyse(struct bf_object *bf)
{
    const float *window = bf->window;
    float *      work   = bf->work;
    int          mic, i;

    for (mic = 0; mic < BF_MICS; mic++)
    {
        for (i = 0; i < BF_WINDOW / 2; i++)
        {
            work[i]                 = bf->history[mic][i] * window[i];
            work[BF_WINDOW / 2 + i] = bf->history[mic][BF_WINDOW / 2 + i] * window[BF_WINDOW / 2 - 1 - i];
        }
        bf_fft_forward(&bf->fft, work);
        for (i = 0; i < BF_BINS; i++)
        {
            bf->spectrum[i][mic][0] = work[2 * i] / SAMPLE_RANGE;
            bf->spectrum[i][mic][1] = work[2 * i + 1] / SAMPLE_RANGE;
        }
    }
}

static void synthesise(struct bf_object *bf, const float *spectrum, float gain, float scale)
{
    const float *window = bf->window;
    float *      work   = bf->work;
    int          i;

    memcpy(work, spectrum, sizeof(bf->work));
    bf_fft_inverse(&bf->fft, work);
    for (i = 0; i < BF_WINDOW / 2; i++)
    {
        work[i] = gain * window[i] * work[i] * scale;
        work[BF_WINDOW / 2 + i] = gain * window[BF_WINDOW / 2 - 1 - i] * work[BF_WINDOW / 2 + i] * scale;
    }
}

static void overlap_add(const float *in, float *overlap, float gain, int16_t *out)
{
    int i;

    for (i = 0; i < BF_WINDOW; i++)
        overlap[i] += in[i];
    for (i = 0; i < BF_FRAME; i++)
        out[i] = audio_to_sample(overlap[i] * gain);
    memmove(overlap, overlap + BF_FRAME, (BF_WINDOW - BF_FRAME) * sizeof(float));
    memset(overlap + BF_WINDOW - BF_FRAME, 0, BF_FRAME * sizeof(float));
}

static void analyse_output(struct bf_object *bf, const int16_t *samples)
{
    struct bf_enhancer *e    = &bf->enhancer;
    float               norm = e->window_norm;
    int                 i;

    memmove(e->history, e->history + BF_FRAME, (BF_WINDOW - BF_FRAME) * sizeof(float));
    for (i = 0; i < BF_FRAME; i++)
        e->history[BF_WINDOW - BF_FRAME + i] = samples[i];
    for (i = 0; i < BF_WINDOW / 2; i++)
    {
        bf->work[i]                 = bf->window[i] / norm * e->history[i];
        bf->work[BF_WINDOW / 2 + i] = bf->window[BF_WINDOW / 2 - 1 - i] / norm * e->history[BF_WINDOW / 2 + i];
    }
    bf_fft_forward(&bf->fft, bf->work);
    memcpy(e->spectrum, bf->work, sizeof(e->spectrum));
}

#ifdef BF_NO_VAD
static float measure_history(const struct bf_object *bf)
{
    float energy = 0.0f;
    int   i;

    for (i = 0; i < BF_WINDOW; i++)
        energy += bf->history[0][i] * bf->history[0][i];
    return energy;
}

int IaaBf_Run(BF_HANDLE handle, short *microphone_input, int *steering_angle)
{
    struct bf_object *bf = handle;
    float             energy;

    if (!bf || !steering_angle)
    {
        ALGO_ERR(" [BF]The input pointer is NULL\t");
        return -1;
    }
    if (*steering_angle != SAME_ANGLE)
        bf->steering = (float)*steering_angle;
    bf->delay = bf->steering / (float)bf->sample_rate;
    bf->frames++;
    if (!microphone_input)
    {
        ALGO_ERR(" [SSL]The microphone_input is NULL\t");
        return measure_history(bf) >= SILENCE_ENERGY ? -1 : 0;
    }
    energy = push_audio(bf, microphone_input);
    if (!(energy >= SILENCE_ENERGY))
        return 0;
    analyse(bf);
    if (sqrtf(energy / BF_WINDOW) < (float)bf->noise_gate || bf->covariance_count <= COVARIANCE_COUNT)
    {
        bf->covariance_count++;
        bf_update_covariance(bf);
    }
    bf_update_weights(bf);
    bf_combine(bf);
    synthesise(bf, bf->output, 1.0f, SAMPLE_RANGE);
    overlap_add(bf->work, bf->overlap, bf->output_gain, microphone_input);
    if (bf->covariance_count > COVARIANCE_COUNT)
        bf->covariance_count = 1;
    analyse_output(bf, microphone_input);
    bf_enhance(bf);
    synthesise(bf, bf->enhancer.output, bf->enhancer.window_norm, 1.0f);
    overlap_add(bf->work, bf->enhanced_overlap, bf->output_gain, microphone_input);
    return 0;
}
#else
int IaaBf_Run(BF_HANDLE handle, short *microphone_input, int *steering_angle)
{
    struct bf_object *bf = handle;
    int16_t           mono[BF_FRAME];
    int               i, active;

    if (!bf || !microphone_input || !steering_angle)
    {
        ALGO_ERR(" [BF]The input pointer is NULL\t");
        return -1;
    }
    if (bf->magic != BF_MAGIC)
    {
        ALGO_ERR(" [BF]The handle pointer seems invalid in %s \t", __func__);
        return -1;
    }
    for (i = 0; i < BF_FRAME; i++)
        mono[i] = microphone_input[BF_MICS * i];
    active = IaaVad_Run(bf->vad, mono);
    if (*steering_angle != SAME_ANGLE)
        bf->steering = (float)*steering_angle;
    bf->delay = bf->steering / (float)bf->sample_rate;
    bf->frames++;
    if (!(push_audio(bf, microphone_input) >= SILENCE_ENERGY))
        return 0;
    analyse(bf);
    if (!active)
        bf_update_covariance(bf);
    bf_update_weights(bf);
    bf_combine(bf);
    synthesise(bf, bf->output, 1.0f, SAMPLE_RANGE);
    overlap_add(bf->work, bf->overlap, bf->output_gain, microphone_input);
    if (bf->covariance_slot >= BF_COVARIANCES)
        bf->covariance_slot = 0;
    if (bf->covariance_count >= BF_COVARIANCES)
        bf->covariance_full = 1;
    analyse_output(bf, microphone_input);
    bf_enhance(bf);
    synthesise(bf, bf->enhancer.output, bf->enhancer.window_norm, 1.0f);
    overlap_add(bf->work, bf->enhanced_overlap, active == 1 ? 1.0f : bf->output_gain, microphone_input);
    return 0;
}
#endif

int IaaBf_Free(BF_HANDLE handle)
{
    struct bf_object *bf = handle;

    if (!bf)
    {
        ALGO_ERR("[BF] The handle is NULL!!");
        return -1;
    }
    bf->fft.ready = 0;
    return 0;
}
