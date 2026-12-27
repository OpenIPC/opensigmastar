#include <stdlib.h>
#include <string.h>

#include "audio_json.h"
#include "bf_internal.h"

#define BF_MAGIC        0x30513057
#define BF_VERSION_YEAR 0x2025
#define BF_VERSION_DATE 0x0704
#define BF_VERSION_TIME 0x0000

#if BF_MICS == 2
#define BF_BUFFER_SIZE 0xd0b4
#else
#define BF_BUFFER_SIZE 0x18e54
#endif

#define NOISE_GATE_MIN     (-80)
#define NOISE_GATE_MAX     0
#define NOISE_GATE_DEFAULT (-20)
#define LOADING_MIN        1
#define LOADING_MAX        100
#define LOADING_DEFAULT    10
#define BAND_INTENSITY_MAX 1000
#define DIRECTION_OFFSET   90.0f
#define SILENCE_LEVEL      1e-6f
#define SAMPLE_RANGE       32768.0f
#define HANDLE_ID_MAX      100

#define STEP(name) (1u << BF_STEP_##name)
#define BF_LOG(name, text, ...) ALGO_ERR("[BF] [%s] Fail! " text, name, ##__VA_ARGS__)
#define BF_WARN(name, text, ...) ALGO_WRN("[BF] [%s] Warning! " text, name, ##__VA_ARGS__)

_Static_assert(sizeof(struct bf_object) <= BF_BUFFER_SIZE, "size of the BF object");

static const char *const step_name[BF_STEPS] = {"IaaBf_Init", "IaaBf_SetConfig", "IaaBf_SetShape", "IaaBf_SetMode"};

static const int16_t gate_level[NOISE_GATE_MAX - NOISE_GATE_MIN + 1] = {
    32767, 29203, 26027, 23197, 20674, 18426, 16422, 14636, 13044, 11626, 10361, 9234, 8230, 7335, 6537, 5826, 5193,
    4628,  4125,  3676,  3276,  2920,  2602,  2319,  2067,  1842,  1642,  1463,  1304, 1162, 1036, 923,  823,  733,
    653,   582,   519,   462,   412,   367,   327,   292,   260,   231,   206,   184,  164,  146,  130,  116,  103,
    92,    82,    73,    65,    58,    51,    46,    41,    36,    32,    29,    26,   23,   20,   18,   16,   14,
    13,    11,    10,    9,     8,     7,     6,     5,     4,     3,     2,     1,    1,
};

static ALGO_BF_RET check_steps(const struct bf_object *bf, const char *name, unsigned int needed)
{
    int step;

    if (!bf)
    {
        BF_LOG(name, "The handle is NULL!!");
        return ALGO_BF_RET_INVALID_HANDLE;
    }
    for (step = BF_STEP_INIT; step < BF_STEPS; step++)
    {
        if (!((needed | STEP(INIT)) & (1u << step)) || bf->state[step] == BF_STATE_DONE)
            continue;
        BF_LOG(name, "Please call %s first!", step_name[step]);
        return step == BF_STEP_INIT ? ALGO_BF_RET_INIT_ERROR : ALGO_BF_RET_INVALID_CALLING;
    }
    if (bf->magic == BF_MAGIC)
        return ALGO_BF_RET_SUCCESS;
    BF_LOG(name, "The handle pointer seems to be dirty!!");
    return ALGO_BF_RET_INVALID_HANDLE;
}

static ALGO_BF_RET check_handle(const struct bf_object *bf, const char *name)
{
    return check_steps(bf, name, 0);
}

static int check_parameters(const AudioBfInit *init, const char *name)
{
    if (init->point_number != BF_FRAME)
        BF_LOG(name, "This library only support %d point number!!", BF_FRAME);
    else if (init->channel != BF_MICS)
        BF_LOG(name, "This library only support %d Microphones!!", BF_MICS);
    else if (!(init->mic_distance > 0.0f))
        BF_LOG(name, "The microphone_distance must be positive!");
    else if (init->sample_rate != 8000 && init->sample_rate != 16000 && init->sample_rate != 32000 &&
             init->sample_rate != 48000)
        BF_LOG(name, "Error setting sample rate.");
    else
        return 0;
    return -1;
}

static void close_dump(struct bf_object *bf)
{
    int mic;

    for (mic = 0; mic < BF_MICS; mic++)
        audio_dump_close(&bf->dump_in[mic]);
    audio_dump_close(&bf->dump_out);
}

static int open_dump(struct bf_object *bf)
{
    char directory[128], name[64];
    int  mic;

    if (audio_dump_directory(directory, sizeof(directory)))
        return -1;
    for (mic = 0; mic < BF_MICS; mic++)
    {
        snprintf(name, sizeof(name), "Audio_BF_input_data_ch%d_id%d.pcm", mic, bf->id);
        bf->dump_in[mic] = audio_dump_open(directory, name, "wb");
        if (!bf->dump_in[mic])
            return -1;
    }
    snprintf(name, sizeof(name), "Audio_BF_output_data_id%d.pcm", bf->id);
    bf->dump_out = audio_dump_open(directory, name, "wb");
    return bf->dump_out ? 0 : -1;
}

static int update_dump(struct bf_object *bf)
{
    int dump = audio_dump_level("AUDIO_BF_DUMP") == 1;

    if (dump == bf->dump)
        return 0;
    close_dump(bf);
    bf->dump = dump;
    if (!dump || !open_dump(bf))
        return 0;
    close_dump(bf);
    return -1;
}

static int write_dump(const int16_t *audio, FILE *file)
{
    return !file || fwrite(audio, sizeof(*audio), BF_FRAME, file) == BF_FRAME ? 0 : -1;
}

static void init_vad(struct bf_object *bf)
{
    VadInit    init   = {BF_FRAME, 1, BF_VAD_RATE};
    VadConfig  config = {100, VAD_SEN_LOW};
    VAD_HANDLE vad;

    BF_WARN("Init", "The current lib does not support AIBF (Mode4)");
    ALGO_WRN("[VAD] Force VAD sampling rate at %d Hz!", BF_VAD_RATE);
    vad = IaaVad_Init((char *)bf + BF_BUFFER_SIZE, &init);
    IaaVad_Config(vad, &config);
    IaaVad_SetMode(vad, 1);
}

static void set_defaults(struct bf_object *bf)
{
    int bin, mic;

    bf->config.noise_gate_dbfs  = NOISE_GATE_DEFAULT;
    bf->config.output_gain      = 0.7f;
    bf->config.diagonal_loading = LOADING_DEFAULT;
    bf->noise_gate              = gate_level[-NOISE_GATE_DEFAULT];
    bf->loading_step            = 0.001f;
    bf->direction               = DIRECTION_OFFSET;
    bf->workflow                = BF_WORKFLOW_AFTER_BF;
    bf->intensity               = 1;
    bf->noise_factor            = 0.6f;
    bf->prior_floor             = 0.316227f;
    bf->mask_offset             = 0.049787f;
    bf->mask_slope              = -6.0f;
    bf->gain_memory             = 0.001f;
    bf_reset_presence(bf);
    bf_reset_covariance(bf);
    bf_reset_canceller(bf);
    for (bin = 0; bin < BF_BINS; bin++)
    {
        bf->gain[bin]      = 1.0f;
        bf->loading[bin]   = bf->loading_step;
        bf->frequency[bin] = (float)(bin * bf->init.sample_rate) * (1.0f / BF_WINDOW);
        for (mic = 0; mic < BF_MICS; mic++)
        {
            bf->clean[mic][bin]      = 1.0f;
            bf->weight[mic][2 * bin] = 1.0f / BF_MICS;
        }
    }
}

unsigned int IaaBf_GetBufferSize(void)
{
    unsigned int size = BF_BUFFER_SIZE + IaaVad_GetBufferSize() + audio_fft_work_size(BF_WINDOW);

    ALGO_MSG("[BF] Working buffer size = %u bytes", size);
    return size;
}

static BF_HANDLE init(char *buffer, const AudioBfInit *parameters, const char *name)
{
    struct bf_object *bf = (struct bf_object *)buffer;
    int               step;

    if (!bf || !parameters)
    {
        BF_LOG(name, "The working buffer or init parameter is NULL!!");
        return NULL;
    }
    if (!audio_check_ic())
    {
        BF_LOG(name, "Platform/License check failed!!");
        return NULL;
    }
    ALGO_MSG("[BF] IC check pass");
    ALGO_MSG("[BF] ver.%04x.%04x.%04x", BF_VERSION_YEAR, BF_VERSION_DATE, BF_VERSION_TIME);
    memset(bf, 0, IaaBf_GetBufferSize());
    if (check_parameters(parameters, name))
        return NULL;
    bf->magic      = BF_MAGIC;
    bf->init       = *parameters;
    bf->distance   = bf->init.mic_distance * 0.01f;
    bf->fft.tables = (ne10_fft_r2c_cfg_float32_t)(buffer + BF_BUFFER_SIZE + IaaVad_GetBufferSize());
    bf->fft.points = BF_WINDOW;
    audio_fft_init(&bf->fft);
    set_defaults(bf);
    init_vad(bf);
    for (step = BF_STEP_CONFIG; step < BF_STEPS; step++)
        bf->state[step] = BF_STATE_PENDING;
    bf->state[BF_STEP_INIT] = BF_STATE_DONE;
    return bf;
}

BF_HANDLE IaaBf_Init(char *working_buffer, AudioBfInit *bf_init)
{
    return init(working_buffer, bf_init, "Init");
}

BF_HANDLE IaaBf_Reset(BF_HANDLE working_buffer, AudioBfInit *bf_init)
{
    return init(working_buffer, bf_init, "Reset");
}

static int clamp(int value, int low, int high)
{
    return value < low ? low : value > high ? high : value;
}

ALGO_BF_RET IaaBf_SetConfig(BF_HANDLE handle, AudioBfConfig *bf_config)
{
    struct bf_object *bf = handle;
    ALGO_BF_RET       ret;
    int               bin;

    if (bf && !bf_config)
    {
        BF_LOG("SetConfig", "The configuration parameter is NULL!!");
        return ALGO_BF_RET_INVALID_CONFIG;
    }
    ret = check_handle(bf, "SetConfig");
    if (ret)
        return ret;
    if ((unsigned int)bf_config->noise_estimation > 1)
    {
        BF_LOG("SetConfig", "The Noise_estimation setting is not allowed, only for 0 or 1!!");
        return ALGO_BF_RET_INVALID_NOISE_ESTIMATION;
    }
    if ((unsigned int)bf_config->vad_enable > 1)
    {
        BF_LOG("SetConfig", "The vad_enable setting is not allowed, only for 0 or 1!!");
        return ALGO_BF_RET_INVALID_VAD_ENABLE;
    }
    if (!(bf_config->output_gain > 0.0f && bf_config->output_gain <= 1.0f))
    {
        BF_LOG("SetConfig", "The output_gain setting is not allowed, it should be set between (0.0,1.0]!!");
        return ALGO_BF_RET_INVALID_OUTPUT_GAIN;
    }
    bf_config->noise_gate_dbfs  = clamp(bf_config->noise_gate_dbfs, NOISE_GATE_MIN, NOISE_GATE_MAX);
    bf_config->diagonal_loading = clamp(bf_config->diagonal_loading, LOADING_MIN, LOADING_MAX);

    bf->config       = *bf_config;
    bf->noise_gate   = gate_level[-bf_config->noise_gate_dbfs];
    bf->sound_speed  = (float)((double)bf_config->temperature * 0.6 + 331.0);
    bf->loading_step = (float)bf_config->diagonal_loading * 0.0001f;
    for (bin = 0; bin < BF_BINS; bin++)
        bf->loading[bin] = bf->loading_step;
    bf->state[BF_STEP_CONFIG] = BF_STATE_DONE;
    return ALGO_BF_RET_SUCCESS;
}

ALGO_BF_RET IaaBf_GetConfig(BF_HANDLE handle, AudioBfConfig *bf_config)
{
    struct bf_object *bf = handle;
    ALGO_BF_RET       ret;

    if (bf && !bf_config)
    {
        BF_LOG("GetConfig", "The configuration parameter is NULL!!");
        return ALGO_BF_RET_INVALID_CONFIG;
    }
    ret = check_handle(bf, "GetConfig");
    if (!ret)
        *bf_config = bf->config;
    return ret;
}

static ALGO_BF_RET check_shape_change(const struct bf_object *bf, const char *name)
{
    ALGO_BF_RET ret = check_steps(bf, name, STEP(CONFIG));

    if (ret)
        return ret;
    if (bf->state[BF_STEP_RUN] != BF_STATE_PENDING)
    {
        BF_LOG(name, "Can't change array shape during run process!");
        return ALGO_BF_RET_API_CONFLICT;
    }
    if (bf->state[BF_STEP_SHAPE] == BF_STATE_DONE)
        BF_WARN(name, "The array geometry was already set, it is going to be overwritten!");
    return ALGO_BF_RET_SUCCESS;
}

ALGO_BF_RET IaaBf_SetShape(BF_HANDLE handle, int shape)
{
    struct bf_object *bf  = handle;
    ALGO_BF_RET       ret = check_shape_change(bf, "SetShape");

    if (ret)
        return ret;
    if (shape != BF_SHAPE_LINEAR && shape != BF_SHAPE_CIRCULAR)
    {
        BF_LOG("SetShape", "The array_geometry setting is not allow, it should be 0 or 1 !!");
        return ALGO_BF_RET_INVALID_GEOMETRY_TYPE;
    }
    bf->shape = shape;
    bf_array_set_shape(bf);
    bf_measure_spacing(bf);
    bf->state[BF_STEP_SHAPE] = BF_STATE_DONE;
    return ALGO_BF_RET_SUCCESS;
}

static int are_apart(const float *position)
{
    int a, b;

    for (a = 0; a < BF_MICS; a++)
        for (b = a + 1; b < BF_MICS; b++)
            if (position[2 * a] == position[2 * b] && position[2 * a + 1] == position[2 * b + 1])
                return 0;
    return 1;
}

ALGO_BF_RET IaaBf_SetArbitraryShape(BF_HANDLE handle, float *array_pos)
{
    struct bf_object *bf = handle;
    ALGO_BF_RET       ret;

    if (bf && !array_pos)
    {
        BF_LOG("SetArbitraryShape", "The array_pos is NULL!!");
        return ALGO_BF_RET_INVALID_INPUT_POINTER;
    }
    ret = check_shape_change(bf, "SetArbitraryShape");
    if (ret)
        return ret;
    if (BF_MICS == 2)
    {
        BF_LOG("SetArbitraryShape", "Two microphone array must be linear!");
        return ALGO_BF_RET_INVALID_GEOMETRY_TYPE;
    }
    if (!are_apart(array_pos))
    {
        BF_LOG("SetArbitraryShape", "Some microphones are at same position !");
        return ALGO_BF_RET_INVALID_GEOMETRY_TYPE;
    }
    bf_set_positions(bf, array_pos);
    bf_measure_spacing(bf);
    bf->state[BF_STEP_SHAPE] = BF_STATE_DONE;
    return ALGO_BF_RET_SUCCESS;
}

ALGO_BF_RET IaaBf_GetArrayPosition(BF_HANDLE handle, float *array_pos)
{
    struct bf_object *bf = handle;
    ALGO_BF_RET       ret;
    int               mic;

    if (bf && !array_pos)
    {
        BF_LOG("GetArrayPosition", "The array_pos is NULL!!");
        return ALGO_BF_RET_INVALID_INPUT_POINTER;
    }
    ret = check_steps(bf, "GetArrayPosition", STEP(CONFIG));
    if (ret)
        return ret;
    if (bf->state[BF_STEP_SHAPE] != BF_STATE_DONE)
    {
        BF_LOG("GetArrayPosition", "Please call IaaBf_SetShape or IaaBf_SetArbitraryShape first!");
        return ALGO_BF_RET_INVALID_GETPOSITION;
    }
    for (mic = 0; mic < BF_MICS; mic++)
    {
        array_pos[3 * mic]     = bf->position[mic].x * 100.0f;
        array_pos[3 * mic + 1] = bf->position[mic].y * 100.0f;
        array_pos[3 * mic + 2] = 0.0f;
    }
    return ALGO_BF_RET_SUCCESS;
}

ALGO_BF_RET IaaBf_DynamicLoading(BF_HANDLE handle, int *band, int *dl_intensity, int is_dynamic)
{
    struct bf_object *bf = handle;
    ALGO_BF_RET       ret;
    int               i;

    if (bf && (!band || !dl_intensity))
    {
        BF_LOG("DynamicLoading", "The %s is NULL!!", band ? "dl_intensity" : "band");
        return ALGO_BF_RET_INVALID_INPUT_POINTER;
    }
    ret = check_steps(bf, "DynamicLoading", STEP(CONFIG) | STEP(SHAPE));
    if (ret)
        return ret;
    if ((unsigned int)is_dynamic > 1)
    {
        BF_LOG("DynamicLoading", "is_dynamic value must be set either %d or %d", 0, 1);
        return ALGO_BF_RET_INVALLD_DYNAMIC_BAND;
    }
    for (i = 0; i < BF_BANDS; i++)
    {
        if (band[i] < 1 || band[i] > BF_FRAME)
        {
            BF_LOG("DynamicLoading", "Band value must be set between %d and %d", 1, BF_FRAME);
            return ALGO_BF_RET_INVALLD_DYNAMIC_BAND;
        }
        if (i && band[i] <= band[i - 1])
        {
            BF_LOG("DynamicLoading", "Band value number must be Ascending");
            return ALGO_BF_RET_INVALLD_DYNAMIC_BAND;
        }
    }
    for (i = 0; i <= BF_BANDS; i++)
        if (dl_intensity[i] < 1 || dl_intensity[i] > BAND_INTENSITY_MAX)
        {
            BF_LOG("DynamicLoading", "Intensity value must be set between %d and %d", 1, BAND_INTENSITY_MAX);
            return ALGO_BF_RET_INVALLD_DYNAMIC_BAND;
        }
    bf_set_loading(bf, band, dl_intensity);
    return ALGO_BF_RET_SUCCESS;
}

ALGO_BF_RET IaaBf_SetMode(BF_HANDLE handle, float choose_doa, int mode)
{
    struct bf_object *bf  = handle;
    ALGO_BF_RET       ret = check_steps(bf, "SetMode", STEP(CONFIG) | STEP(SHAPE));

    if (ret)
        return ret;
    if ((unsigned int)mode >= BF_MODES)
    {
        BF_LOG("SetMode", "The mode can only be set as one of [%d,%d,%d,%d,%d]!", 0, 1, 2, 3, 4);
        return ALGO_BF_RET_INVALID_SETMODE;
    }
    if (mode == BF_MODE_NETWORK)
    {
        BF_LOG("SetMode", "The current lib does not support mode %d", mode);
        return ALGO_BF_RET_INVALID_SETMODE;
    }
    bf->mode = mode;
    if (mode == BF_MODE_FIXED || mode == BF_MODE_CANCELLER)
    {
        bf->fixed_direction = choose_doa + DIRECTION_OFFSET;
        bf_set_fixed_weights(bf);
    }
    else
        bf_reset_covariance(bf);
    if (mode == BF_MODE_CANCELLER)
        bf_reset_canceller(bf);
    if (mode == BF_MODE_POSTFILTER)
        bf_reset_presence(bf);
    bf->state[BF_STEP_MODE] = BF_STATE_DONE;
    return ALGO_BF_RET_SUCCESS;
}

ALGO_BF_RET IaaBf_SetAdaptiveIntensity(BF_HANDLE handle, int intensity)
{
    static const struct
    {
        float noise_factor;
        float prior_floor;
        float mask_slope;
    } level[] = {
        {0.4f, 0.70710677f, -5.0f},
        {0.6f, 0.316227f, -6.0f},
        {0.8f, 0.1f, -8.0f},
        {1.0f, 0.0316227f, -9.0f},
        {1.2342f, 0.0316227f, -10.0f},
    };
    struct bf_object *bf  = handle;
    ALGO_BF_RET       ret = check_steps(bf, "SetAdaptiveIntensity", STEP(CONFIG) | STEP(SHAPE) | STEP(MODE));

    if (ret)
        return ret;
    if ((unsigned int)intensity >= sizeof(level) / sizeof(level[0]))
    {
        BF_LOG("SetAdaptiveIntensity", "The mode can only be set as one of [0,1,2,3,4]");
        return ALGO_BF_RET_INVALID_SETINTENSITY;
    }
    bf->intensity = intensity;
    if (bf->mode != BF_MODE_ADAPTIVE && bf->mode != BF_MODE_POSTFILTER)
        return ALGO_BF_RET_SUCCESS;
    bf->noise_factor = level[intensity].noise_factor;
    bf->prior_floor  = level[intensity].prior_floor;
    if (bf->mode == BF_MODE_POSTFILTER)
        bf->mask_slope = level[intensity].mask_slope;
    return ALGO_BF_RET_SUCCESS;
}

ALGO_BF_RET IaaBf_SetPfFlow(BF_HANDLE handle, BF_WORKFLOW bf_workflow)
{
    struct bf_object *bf  = handle;
    ALGO_BF_RET       ret = check_steps(bf, "SetPfFlow", STEP(CONFIG) | STEP(SHAPE) | STEP(MODE));

    if (ret)
        return ret;
    if ((unsigned int)bf_workflow > BF_WORKFLOW_AFTER_BF_AEC_AIWNR_APC)
    {
        BF_LOG("SetPfFlow", "The flow can only be set as one of [%d,%d,%d,%d]!", 0, 1, 2, 3);
        return ALGO_BF_RET_INVALID_SETPFFLOW;
    }
    bf->workflow = bf_workflow;
    return ALGO_BF_RET_SUCCESS;
}

ALGO_BF_RET IaaBf_SetCalibration(BF_HANDLE handle, BF_CALIBRATION calibration_flag)
{
    struct bf_object *bf  = handle;
    ALGO_BF_RET       ret = check_steps(bf, "SetCalibration", STEP(CONFIG) | STEP(SHAPE));

    if (ret)
        return ret;
    if ((unsigned int)calibration_flag > BF_CALIBRATION_ENABLE)
    {
        BF_LOG("SetCalibration", "The calibration_flag can only be set as one of [%d,%d]!", 0, 1);
        return ALGO_BF_RET_INVALID_CALIBRATION;
    }
    bf->calibration = calibration_flag;
    return ALGO_BF_RET_SUCCESS;
}

static float steering_direction(const struct bf_object *bf, float doa)
{
    float direction = doa + DIRECTION_OFFSET;

    return bf->shape == BF_SHAPE_LINEAR && doa >= DIRECTION_OFFSET ? 360.0f - direction : direction;
}

static int is_noise(const struct bf_object *bf, int active)
{
    if (bf->config.vad_enable)
        return !active;
    return bf->level * SAMPLE_RANGE < (float)bf->noise_gate;
}

static void adapt(struct bf_object *bf, int active)
{
    if (bf->mode != BF_MODE_ADAPTIVE && bf->mode != BF_MODE_POSTFILTER)
        return;
    bf_measure_delays(bf);
    bf_estimate_noise(bf);
    if (bf->mode == BF_MODE_POSTFILTER)
        bf_measure_mask(bf);
    if (is_noise(bf, active))
    {
        bf_update_covariance(bf);
        bf_update_weights(bf);
    }
}

static void filter_output(struct bf_object *bf)
{
    bf_combine(bf);
    if (bf->mode == BF_MODE_CANCELLER)
    {
        if (!bf->clipped)
            bf_cancel_noise(bf);
        bf->clipped = 0;
    }
    if (bf->mode == BF_MODE_POSTFILTER)
        bf_postfilter(bf);
}

static int read_input(struct bf_object *bf, const int16_t *input)
{
    int mic, i;

    for (mic = 0; mic < BF_MICS; mic++)
    {
        for (i = 0; i < BF_FRAME; i++)
        {
            int16_t sample = input[i * BF_MICS + mic];

            bf->pcm[mic][i] = sample;
            if (sample == INT16_MAX || sample == INT16_MIN)
                bf->clipped = 1;
        }
        if (write_dump(bf->pcm[mic], bf->dump_in[mic]))
            return -1;
    }
    bf_push_audio(bf);
    return 0;
}

ALGO_BF_RET IaaBf_Run(BF_HANDLE handle, short *microphone_input, short *microphone_output, float *microphone_doa)
{
    struct bf_object *bf = handle;
    ALGO_BF_RET       ret;
    int               active;

    if (bf && (!microphone_input || !microphone_output || !microphone_doa))
    {
        BF_LOG("Run", "The input pointer is NULL");
        return ALGO_BF_RET_INVALID_INPUT_POINTER;
    }
    ret = check_steps(bf, "Run", STEP(CONFIG) | STEP(SHAPE));
    if (ret)
        return ret;
    if (update_dump(bf) || read_input(bf, microphone_input))
    {
        BF_LOG("Run", "Debug dump error.");
        return ALGO_BF_RET_API_CONFLICT;
    }
    bf->state[BF_STEP_RUN] = BF_STATE_DONE;
    audio_fill(bf->gain, BF_BINS, 1.0f);
    if (bf->level < SILENCE_LEVEL)
        memset(microphone_output, 0, BF_FRAME * sizeof(*microphone_output));
    else
    {
        active = IaaVad_Run((char *)bf + BF_BUFFER_SIZE, bf->pcm[0]);
        bf_analyse(bf);
        bf_calibrate(bf);
        bf->direction = steering_direction(bf, *microphone_doa);
        adapt(bf, active);
        filter_output(bf);
        bf_synthesise(bf, microphone_output);
    }
    return write_dump(microphone_output, bf->dump_out) ? ALGO_BF_RET_API_CONFLICT : ALGO_BF_RET_SUCCESS;
}

ALGO_BF_RET IaaBf_Free(BF_HANDLE handle)
{
    struct bf_object *bf = handle;
    int               step;

    if (!bf)
        return check_handle(bf, "Free");
    if (bf->magic != BF_MAGIC)
        return ALGO_BF_RET_SUCCESS;
    audio_fft_free(&bf->fft);
    for (step = BF_STEP_INIT; step < BF_STEPS; step++)
        bf->state[step] = BF_STATE_PENDING;
    close_dump(bf);
    return ALGO_BF_RET_SUCCESS;
}

ALGO_BF_RET IaaBf_SetHandleId(BF_HANDLE handle, int id)
{
    struct bf_object *bf  = handle;
    ALGO_BF_RET       ret = check_handle(bf, "SetHandleId");

    if (ret)
        return ret;
    if (id < 0 || id > HANDLE_ID_MAX)
        BF_WARN("SetHandleId", "The Bf handle id %d is not between 0 and %d.", id, HANDLE_ID_MAX);
    bf->id = clamp(id, 0, HANDLE_ID_MAX);
    ALGO_MSG("[BF] [SetHandleId] Set the Bf handle id as %d.", bf->id);
    return ALGO_BF_RET_SUCCESS;
}

ALGO_BF_RET IaaBf_GetAPIVersion(unsigned short *major, unsigned short *minor)
{
    const char version[2] = BF_API_VERSION;

    if (!major || !minor)
        return ALGO_BF_RET_INVALID_INPUT_POINTER;
    *major = version[0] - '0';
    *minor = version[1] - '0';
    ALGO_MSG("BF_API_VERSION: %u.%u", *major, *minor);
    return ALGO_BF_RET_SUCCESS;
}

ALGO_BF_RET IaaBf_SetCallbackFunction(int (*log)(const char *szFmt, ...), int (*envSet)(char *key, char *par),
                                      int (*envGetString)(char *var, char *buf, unsigned int size),
                                      int (*envSave)(void), int (*readUuid)(unsigned long long *u64Uuid))
{
    return ALGO_BF_RET_SUCCESS;
}

unsigned int IaaBf_GetJsonFileSize(char *jsonfile)
{
    return audio_json_check_size("BF] [GetJsonFileSize", jsonfile);
}

static ALGO_BF_RET check_json_arguments(const char *name, const void *target, const char *buffer, const char *path)
{
    if (target && buffer && path)
        return ALGO_BF_RET_SUCCESS;
    BF_LOG(name, "The structure, the json buffer or the path of the json file is NULL.");
    return ALGO_BF_RET_INVALID_INPUT_POINTER;
}

static ALGO_BF_RET read_json(const char *name, char *buffer, const char *path, unsigned int size,
                             const struct audio_json_item *items, unsigned int count)
{
    char module[48];

    snprintf(module, sizeof(module), "BF] [%s", name);
    return audio_json_read(module, buffer, path, size, items, count) ? ALGO_BF_RET_INVALID_JSONFILE
                                                                     : ALGO_BF_RET_SUCCESS;
}

ALGO_BF_RET IaaBf_InitReadFromJson(AudioBfInit *bf_init, char *jsonBuffer, char *jsonfile, unsigned int buffSize)
{
    if (check_json_arguments("InitReadFromJson", bf_init, jsonBuffer, jsonfile))
        return ALGO_BF_RET_INVALID_INPUT_POINTER;

    const struct audio_json_item items[] = {
        {"bf_init_point_number", AUDIO_JSON_UINT, &bf_init->point_number, 1},
        {"bf_init_sample_rate", AUDIO_JSON_UINT, &bf_init->sample_rate, 1},
        {"bf_init_mic_distance", AUDIO_JSON_FLOAT, &bf_init->mic_distance, 1},
        {"bf_init_channel", AUDIO_JSON_UINT, &bf_init->channel, 1},
    };

    return read_json("InitReadFromJson", jsonBuffer, jsonfile, buffSize, items, AUDIO_JSON_COUNT(items));
}

ALGO_BF_RET IaaBf_ConfigReadFromJson(AudioBfConfig *bf_config, char *jsonBuffer, char *jsonfile, unsigned int buffSize)
{
    if (check_json_arguments("ConfigReadFromJson", bf_config, jsonBuffer, jsonfile))
        return ALGO_BF_RET_INVALID_INPUT_POINTER;

    const struct audio_json_item items[] = {
        {"bf_config_temperature", AUDIO_JSON_UINT, &bf_config->temperature, 1},
        {"bf_config_noise_gate_dbfs", AUDIO_JSON_INT, &bf_config->noise_gate_dbfs, 1},
        {"bf_config_noise_estimation", AUDIO_JSON_INT, &bf_config->noise_estimation, 1},
        {"bf_config_output_gain", AUDIO_JSON_FLOAT, &bf_config->output_gain, 1},
        {"bf_config_vad_enable", AUDIO_JSON_INT, &bf_config->vad_enable, 1},
        {"bf_config_diagonal_loading", AUDIO_JSON_INT, &bf_config->diagonal_loading, 1},
    };

    return read_json("ConfigReadFromJson", jsonBuffer, jsonfile, buffSize, items, AUDIO_JSON_COUNT(items));
}

ALGO_BF_RET IaaBf_OptionReadFromJson(AudioBfOption *bf_option, char *jsonBuffer, char *jsonfile, unsigned int buffSize)
{
    if (check_json_arguments("OptionReadFromJson", bf_option, jsonBuffer, jsonfile))
        return ALGO_BF_RET_INVALID_INPUT_POINTER;

    const struct audio_json_item items[] = {
        {"bf_option_shape", AUDIO_JSON_INT, &bf_option->shape, 1},
        {"bf_option_direction", AUDIO_JSON_FLOAT, &bf_option->direction, 1},
        {"bf_option_array_pos", AUDIO_JSON_FLOAT, bf_option->array_pos, AUDIO_JSON_COUNT(bf_option->array_pos)},
        {"bf_option_is_dynamic", AUDIO_JSON_INT, &bf_option->is_dynamic, 1},
        {"bf_option_band", AUDIO_JSON_INT, bf_option->band, AUDIO_JSON_COUNT(bf_option->band)},
        {"bf_option_dl_intensity", AUDIO_JSON_INT, bf_option->dl_intensity, AUDIO_JSON_COUNT(bf_option->dl_intensity)},
        {"bf_option_mode", AUDIO_JSON_INT, &bf_option->mode, 1},
        {"bf_option_intensity", AUDIO_JSON_INT, &bf_option->intensity, 1},
        {"bf_option_bf_workflow", AUDIO_JSON_INT, &bf_option->bf_workflow, 1},
        {"bf_option_calibration_flag", AUDIO_JSON_INT, &bf_option->calibration_flag, 1},
    };

    return read_json("OptionReadFromJson", jsonBuffer, jsonfile, buffSize, items, AUDIO_JSON_COUNT(items));
}

ALGO_BF_RET IaaBf_ReadJson(BF_HANDLE handle, AudioBfOption *bf_option, char *jsonBuffer, char *jsonfile,
                           unsigned int buffSize)
{
    struct bf_object *bf = handle;
    ALGO_BF_RET       ret;
    int               failed;

    if (bf && check_json_arguments("ReadJson", bf_option, jsonBuffer, jsonfile))
        return ALGO_BF_RET_INVALID_INPUT_POINTER;
    ret = check_steps(bf, "ReadJson", STEP(CONFIG));
    if (ret)
        return ret;
    if (IaaBf_OptionReadFromJson(bf_option, jsonBuffer, jsonfile, buffSize))
        return ALGO_BF_RET_INVALID_JSONFILE;
    failed = IaaBf_SetShape(bf, bf_option->shape) != ALGO_BF_RET_SUCCESS;
    failed |= IaaBf_SetMode(bf, bf_option->direction, bf_option->mode) != ALGO_BF_RET_SUCCESS;
    failed |= IaaBf_SetAdaptiveIntensity(bf, bf_option->intensity) != ALGO_BF_RET_SUCCESS;
    failed |= IaaBf_SetPfFlow(bf, bf_option->bf_workflow) != ALGO_BF_RET_SUCCESS;
    failed |= IaaBf_SetCalibration(bf, bf_option->calibration_flag) != ALGO_BF_RET_SUCCESS;
    if (!failed)
        return ALGO_BF_RET_SUCCESS;
    BF_LOG("ReadJson", "Errors occurs for option settings.");
    return ALGO_BF_RET_INVALID_JSONFILE;
}
