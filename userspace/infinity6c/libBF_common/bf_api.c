#include <stdlib.h>
#include <string.h>

#include "bf_internal.h"

#define BF_MAGIC        0x30513057
#define BF_VERSION_YEAR 0x2023
#define BF_VERSION_DATE 0x1003
#define BF_VERSION_TIME 0x0000

#if BF_MICS == 2
#define BF_BUFFER_SIZE 0x8bb8
#else
#define BF_BUFFER_SIZE 0x100c8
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

#define STEP(name) (1u << BF_STEP_##name)
#define BF_LOG(name, text, ...) ALGO_ERR("[BF] [%s] Fail! " text, name, ##__VA_ARGS__)

_Static_assert(sizeof(struct bf_object) <= BF_BUFFER_SIZE, "size of the BF object");

static const char *const step_name[BF_STEPS] = {"Init", "Config", "Shape", "SetMode"};

static const int16_t gate_level[NOISE_GATE_MAX - NOISE_GATE_MIN + 1] = {
    32767, 29203, 26027, 23197, 20674, 18426, 16422, 14636, 13044, 11626, 10361, 9234, 8230, 7335, 6537, 5826, 5193,
    4628,  4125,  3676,  3276,  2920,  2602,  2319,  2067,  1842,  1642,  1463,  1304, 1162, 1036, 923,  823,  733,
    653,   582,   519,   462,   412,   367,   327,   292,   260,   231,   206,   184,  164,  146,  130,  116,  103,
    92,    82,    73,    65,    58,    51,    46,    41,    36,    32,    29,    26,   23,   20,   18,   16,   14,
    13,    11,    10,    9,     8,     7,     6,     5,     4,     3,     2,     1,    1,
};

static ALGO_BF_RET check_handle(const struct bf_object *bf, const char *name)
{
    if (!bf)
        BF_LOG(name, "The handle is NULL!!");
    else if (bf->magic != BF_MAGIC)
        BF_LOG(name, "The handle pointer seems invalid");
    else if (bf->state[BF_STEP_INIT] != BF_STATE_DONE)
    {
        BF_LOG(name, "Please call IaaBf_Init first!");
        return ALGO_BF_RET_INIT_ERROR;
    }
    else
        return ALGO_BF_RET_SUCCESS;
    return ALGO_BF_RET_INVALID_HANDLE;
}

static ALGO_BF_RET check_steps(const struct bf_object *bf, const char *name, unsigned int needed)
{
    ALGO_BF_RET ret = check_handle(bf, name);
    int         step;

    for (step = BF_STEP_CONFIG; !ret && step < BF_STEPS; step++)
    {
        if (!(needed & (1u << step)) || bf->state[step] == BF_STATE_DONE)
            continue;
        if (bf->state[step] == BF_STATE_PENDING)
        {
            BF_LOG(name, "%s must called before %s.", step_name[step], name);
            ret = ALGO_BF_RET_INVALID_CALLING;
        }
        else
        {
            BF_LOG(name, "%s is being called.", step_name[step]);
            ret = ALGO_BF_RET_API_CONFLICT;
        }
    }
    return ret;
}

static enum bf_state enter_step(struct bf_object *bf, enum bf_step step)
{
    enum bf_state previous = bf->state[step];

    bf->state[step] = BF_STATE_BUSY;
    return previous;
}

static ALGO_BF_RET leave_step(struct bf_object *bf, enum bf_step step, enum bf_state previous, ALGO_BF_RET ret)
{
    bf->state[step] = previous;
    return ret;
}

static ALGO_BF_RET check_parameters(const AudioBfInit *init, const char *name)
{
    switch (init->sample_rate)
    {
        case 8000:
        case 16000:
        case 32000:
        case 48000:
            break;
        default:
            BF_LOG(name, "Error setting sample rate.");
            return ALGO_BF_RET_INVALID_SAMPLERATE;
    }
    if (init->point_number != BF_FRAME)
    {
        BF_LOG(name, "This library only support %d point number!!", BF_FRAME);
        return ALGO_BF_RET_INVALID_POINTNUMBER;
    }
    if (init->channel != BF_MICS)
    {
        BF_LOG(name, "This library only support %d Microphones!!", BF_MICS);
        return ALGO_BF_RET_INVALID_CHANNEL;
    }
    if (!(init->mic_distance * 0.01f > 0.0f))
    {
        BF_LOG(name, "The microphone_distance must be positive!");
        return ALGO_BF_RET_INVALID_MIC_DISTANCE;
    }
    return ALGO_BF_RET_SUCCESS;
}

static void close_dump(struct bf_object *bf)
{
    int mic;

    for (mic = 0; mic < BF_MICS; mic++)
        audio_dump_close(&bf->dump_in[mic]);
    audio_dump_close(&bf->dump_out);
}

static int open_dump(struct bf_object *bf, const char *name)
{
    const char *path = getenv("AUDIO_DUMP_PATH");
    char        file[64];
    int         mic;

    path = path ? path : ".";
    close_dump(bf);
    for (mic = 0; mic < BF_MICS; mic++)
    {
        snprintf(file, sizeof(file), "Audio_BF_input_data%d.pcm", mic);
        bf->dump_in[mic] = audio_dump_open(path, file, "wb");
        if (!bf->dump_in[mic])
        {
            BF_LOG(name, "The dump input file %d could not be open", mic);
            return -1;
        }
    }
    bf->dump_out = audio_dump_open(path, "Audio_BF_output_data.pcm", "wb");
    if (bf->dump_out)
        return 0;
    BF_LOG(name, "The dump output file could not be open");
    return -1;
}

static int init_dump(struct bf_object *bf)
{
    char directory[128];

    bf->dump = audio_dump_level("AUDIO_BF_DUMP");
    if (!bf->dump)
        return 0;
    if (audio_dump_directory(directory, sizeof(directory)))
        return -1;
    return open_dump(bf, "Init");
}

static int update_dump(struct bf_object *bf)
{
    int level = audio_dump_level("AUDIO_BF_DUMP");

    if (level == bf->dump)
        return 0;
    bf->dump = level;
    if (level == 1)
        return open_dump(bf, "Run");
    if (level == 0)
        close_dump(bf);
    else
        BF_LOG("Run", "[%s] Dump export error", "IaaBf_Run");
    return 0;
}

static void write_dump(const int16_t *audio, FILE *file)
{
    if (file)
        fwrite(audio, sizeof(*audio), BF_FRAME, file);
}

static void init_vad(struct bf_object *bf)
{
    VadInit    init   = {BF_FRAME, 1, BF_VAD_RATE};
    VadConfig  config = {100, VAD_SEN_LOW};
    VAD_HANDLE vad;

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
    for (bin = 0; bin < BF_BINS; bin++)
    {
        bf->gain[bin]      = 1.0f;
        bf->loading[bin]   = bf->loading_step;
        bf->frequency[bin] = (float)(bin * bf->init.sample_rate) * (1.0f / BF_WINDOW);
        for (mic = 0; mic < BF_MICS; mic++)
        {
            bf->clean[mic][bin]                               = 1.0f;
            bf->weight[mic][2 * bin]                          = 1.0f / BF_MICS;
            bf->covariance[bin].value[mic * (BF_MICS + 1)][0] = 1.0f;
        }
    }
}

unsigned int IaaBf_GetBufferSize(void)
{
    unsigned int size = BF_BUFFER_SIZE + IaaVad_GetBufferSize() + audio_fft_work_size(BF_WINDOW);

    ALGO_MSG("[BF] Working buffer size = %d bytes", size);
    return size;
}

BF_HANDLE IaaBf_Init(char *working_buffer, AudioBfInit *bf_init)
{
    struct bf_object *bf = (struct bf_object *)working_buffer;
    int               step;

    if (!bf || !bf_init)
    {
        BF_LOG("Init", "The working buffer or init parameter is NULL!!");
        return NULL;
    }
    if (!audio_check_ic())
    {
        BF_LOG("Init", "Platform/License check failed!!");
        return NULL;
    }
    ALGO_MSG("[BF] IC check pass");
    ALGO_MSG("[BF] ver.%04x.%04x.%04x", BF_VERSION_YEAR, BF_VERSION_DATE, BF_VERSION_TIME);
    memset(bf, 0, IaaBf_GetBufferSize());
    if (bf_init->point_number != BF_FRAME)
    {
        BF_LOG("Init", "This library only support %d point number!!", BF_FRAME);
        return NULL;
    }
    if (bf_init->channel != BF_MICS)
    {
        BF_LOG("Init", "This library only support %d Microphones!!", BF_MICS);
        return NULL;
    }
    bf->magic      = BF_MAGIC;
    bf->fft.tables = (ne10_fft_r2c_cfg_float32_t)(working_buffer + BF_BUFFER_SIZE + IaaVad_GetBufferSize());
    bf->fft.points = BF_WINDOW;
    audio_fft_init(&bf->fft);
    bf->init = *bf_init;
    if (check_parameters(&bf->init, "Init"))
        return NULL;
    bf->distance = bf->init.mic_distance * 0.01f;
    set_defaults(bf);
    init_vad(bf);
    if (init_dump(bf))
        return NULL;
    for (step = BF_STEP_CONFIG; step < BF_STEPS; step++)
        bf->state[step] = BF_STATE_PENDING;
    bf->state[BF_STEP_INIT] = BF_STATE_DONE;
    return bf;
}

BF_HANDLE IaaBf_Reset(BF_HANDLE working_buffer, AudioBfInit *bf_init)
{
    return IaaBf_Init(working_buffer, bf_init);
}

static int clamp(int value, int low, int high)
{
    return value < low ? low : value > high ? high : value;
}

ALGO_BF_RET IaaBf_SetConfig(BF_HANDLE handle, AudioBfConfig *bf_config)
{
    struct bf_object *bf = handle;
    enum bf_state     state;
    ALGO_BF_RET       ret;
    int               bin;

    if (!bf)
        return check_handle(bf, "SetConfig");
    state = enter_step(bf, BF_STEP_CONFIG);
    if (!bf_config)
    {
        BF_LOG("SetConfig", "The configuration parameter is NULL!!");
        return leave_step(bf, BF_STEP_CONFIG, state, ALGO_BF_RET_INVALID_CONFIG);
    }
    if ((unsigned int)bf_config->noise_estimation > 1)
    {
        BF_LOG("SetConfig", "The Noise_estimation setting is not allowed, only for 0 or 1!!");
        return leave_step(bf, BF_STEP_CONFIG, state, ALGO_BF_RET_INVALID_NOISE_ESTIMATION);
    }
    if ((unsigned int)bf_config->vad_enable > 1)
    {
        BF_LOG("SetConfig", "The vad_enable setting is not allowed, only for 0 or 1!!");
        return leave_step(bf, BF_STEP_CONFIG, state, ALGO_BF_RET_INVALID_VAD_ENABLE);
    }
    if (!(bf_config->output_gain >= 0.0f))
    {
        BF_LOG("SetConfig", "The output_gain setting is not allowed, it should be positive value!!");
        return leave_step(bf, BF_STEP_CONFIG, state, ALGO_BF_RET_INVALID_OUTPUT_GAIN);
    }
    bf_config->noise_gate_dbfs = clamp(bf_config->noise_gate_dbfs, NOISE_GATE_MIN, NOISE_GATE_MAX);
    ret = check_handle(bf, "SetConfig");
    if (!ret)
        ret = check_parameters(&bf->init, "SetConfig");
    if (ret)
        return leave_step(bf, BF_STEP_CONFIG, state, ret);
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

ALGO_BF_RET IaaBf_SetShape(BF_HANDLE handle, int shape)
{
    struct bf_object *bf = handle;
    enum bf_state     state;
    ALGO_BF_RET       ret;

    if (!bf)
        return check_handle(bf, "SetShape");
    state = enter_step(bf, BF_STEP_SHAPE);
    ret = check_handle(bf, "SetShape");
    if (ret)
        return leave_step(bf, BF_STEP_SHAPE, state, ret);
    if ((unsigned int)shape > 1)
    {
        BF_LOG("SetShape", "The array_geometry setting is not allow, it should be 0 or 1 !!");
        return leave_step(bf, BF_STEP_SHAPE, state, ALGO_BF_RET_INVALID_GEOMETRY_TYPE);
    }
    bf->shape = shape;
    bf_array_set_shape(bf);
    bf_measure_spacing(bf);
    bf->state[BF_STEP_SHAPE] = BF_STATE_DONE;
    return ALGO_BF_RET_SUCCESS;
}

ALGO_BF_RET IaaBf_SetArbitraryShape(BF_HANDLE handle, float *array_pos)
{
    struct bf_object *bf  = handle;
    ALGO_BF_RET       ret = check_handle(bf, "SetArbitraryShape");
    float             x = 0, y = 0;
    int               mic;

    if (ret)
        return ret;
    if (!array_pos)
    {
        BF_LOG("SetArbitraryShape", "The array position is NULL!!");
        return ALGO_BF_RET_INVALID_GEOMETRY_TYPE;
    }
    if (bf->state[BF_STEP_SHAPE] == BF_STATE_DONE)
        ALGO_WRN("[BF] [SetArbitraryShape] Warning!You may have called IaaBf_SetShape first."
                 "It is going to overwrite the array geometry !");
    for (mic = 0; mic < BF_MICS; mic++)
    {
        x += array_pos[2 * mic];
        y += array_pos[2 * mic + 1];
    }
    x *= 1.0f / BF_MICS;
    y *= 1.0f / BF_MICS;
    for (mic = 0; mic < BF_MICS; mic++)
    {
        bf->position[mic].x = (array_pos[2 * mic] - x) * 0.01f;
        bf->position[mic].y = (array_pos[2 * mic + 1] - y) * 0.01f;
    }
    bf_measure_spacing(bf);
    bf->state[BF_STEP_SHAPE] = BF_STATE_DONE;
    return ALGO_BF_RET_SUCCESS;
}

ALGO_BF_RET IaaBf_GetArrayPosition(BF_HANDLE handle, float *array_pos)
{
    struct bf_object *bf  = handle;
    ALGO_BF_RET       ret = check_handle(bf, "GetArrayPosition");
    int               mic;

    if (ret)
        return ret;
    if (bf->state[BF_STEP_SHAPE] != BF_STATE_DONE || !array_pos)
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
    struct bf_object *bf  = handle;
    ALGO_BF_RET       ret = check_steps(bf, "DynamicLoading", STEP(CONFIG));
    int               i;

    if (ret)
        return ret;
    if ((unsigned int)is_dynamic > 1)
    {
        BF_LOG("DynamicLoading", "is_dynamic value must be set either %d or %d", 0, 1);
        return ALGO_BF_RET_INVALLD_DYNAMIC_BAND;
    }
    for (i = 0; i < BF_BANDS; i++)
    {
        if (!band || band[i] < 1 || band[i] > BF_FRAME)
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
        if (!dl_intensity || dl_intensity[i] < 1 || dl_intensity[i] > BAND_INTENSITY_MAX)
        {
            BF_LOG("DynamicLoading", "Intensity value must be set between %d and %d", 1, BAND_INTENSITY_MAX);
            return ALGO_BF_RET_INVALLD_DYNAMIC_BAND;
        }
    bf_set_loading(bf, band, dl_intensity);
    return ALGO_BF_RET_SUCCESS;
}

ALGO_BF_RET IaaBf_SetMode(BF_HANDLE handle, float choose_doa, int mode)
{
    struct bf_object *bf = handle;
    enum bf_state     state;
    ALGO_BF_RET       ret;

    if (!bf)
        return check_handle(bf, "SetMode");
    state = enter_step(bf, BF_STEP_MODE);
    ret = check_steps(bf, "SetMode", STEP(CONFIG) | STEP(SHAPE));
    if (ret)
        return leave_step(bf, BF_STEP_MODE, state, ret);
    if ((unsigned int)mode >= BF_MODES)
    {
        BF_LOG("SetMode", "The mode can only be set as one of [%d,%d,%d,%d,%d]!", 0, 1, 2, 3, 4);
        return leave_step(bf, BF_STEP_MODE, state, ALGO_BF_RET_INVALID_SETMODE);
    }
    if (mode == BF_MODE_2 || mode == BF_MODE_POSTFILTER2)
    {
        BF_LOG("SetMode", "The current does not support mode %d", mode);
        return leave_step(bf, BF_STEP_MODE, state, ALGO_BF_RET_INVALID_SETMODE);
    }
    bf->mode = mode;
    if (mode == BF_MODE_FIXED)
    {
        bf->fixed_direction = choose_doa + DIRECTION_OFFSET;
        bf_set_fixed_weights(bf);
    }
    if (mode == BF_MODE_POSTFILTER)
        bf->gain_memory = 0.0f;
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
    ALGO_BF_RET       ret = check_steps(bf, "SetAdaptiveIntensity", STEP(MODE));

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
    ALGO_BF_RET       ret = check_steps(bf, "SetPfFlow", STEP(CONFIG) | STEP(MODE));

    if (ret)
        return ret;
    if ((unsigned int)bf_workflow > BF_WORKFLOW_AFTER_BF)
    {
        BF_LOG("SetPfFlow", "The flow can only be set as one of [%d,%d]!", 0, 1);
        return ALGO_BF_RET_INVALID_SETPFFLOW;
    }
    bf->workflow = bf_workflow;
    return ALGO_BF_RET_SUCCESS;
}

ALGO_BF_RET IaaBf_SetCalibration(BF_HANDLE handle, BF_CALIBRATION calibration_flag)
{
    struct bf_object *bf  = handle;
    ALGO_BF_RET       ret = check_steps(bf, "SetCalibration", STEP(CONFIG));

    if (ret)
        return ret;
    if ((unsigned int)calibration_flag > BF_CALIBRATION_ENABLE)
    {
        BF_LOG("SetCalibration", "The calibtation_flag can only be set as one of [%d,%d]!", 0, 1);
        return ALGO_BF_RET_INVALID_CALIBRATION;
    }
    bf->calibration = calibration_flag;
    return ALGO_BF_RET_SUCCESS;
}

static void adapt(struct bf_object *bf, int active)
{
    int postfilter = bf->mode == BF_MODE_POSTFILTER;
    int noise_only;

    if (bf->mode != BF_MODE_ADAPTIVE && !postfilter)
        return;
    bf_measure_delays(bf);
    bf_estimate_noise(bf);
    if (postfilter)
    {
        bf_measure_coherence(bf);
        bf_measure_presence(bf);
    }
    if (bf->config.vad_enable)
        noise_only = !active;
    else
        noise_only = bf->level * SAMPLE_RANGE < (float)bf->noise_gate;
    if (noise_only)
    {
        bf_update_covariance(bf);
        bf_update_weights(bf);
    }
}

ALGO_BF_RET IaaBf_Run(BF_HANDLE handle, short *microphone_input, short *microphone_output, float *microphone_doa)
{
    struct bf_object *bf = handle;
    ALGO_BF_RET       ret;
    int               mic, i, active;

    if (bf && (!microphone_input || !microphone_output || !microphone_doa))
    {
        BF_LOG("Run", "The input pointer is NULL");
        return ALGO_BF_RET_INVALID_INPUT_POINTER;
    }
    ret = check_steps(bf, "Run", STEP(CONFIG) | STEP(SHAPE));
    if (ret)
        return ret;
    if (update_dump(bf))
        return (ALGO_BF_RET)-1;
    for (mic = 0; mic < BF_MICS; mic++)
    {
        for (i = 0; i < BF_FRAME; i++)
            bf->pcm[mic][i] = microphone_input[i * BF_MICS + mic];
        write_dump(bf->pcm[mic], bf->dump_in[mic]);
    }
    bf_push_audio(bf);
    audio_fill(bf->gain, BF_BINS, 1.0f);
    if (bf->level < SILENCE_LEVEL)
    {
        memset(microphone_output, 0, BF_FRAME * sizeof(*microphone_output));
        write_dump(microphone_output, bf->dump_out);
        return ALGO_BF_RET_SUCCESS;
    }
    active = IaaVad_Run((char *)bf + BF_BUFFER_SIZE, bf->pcm[0]);
    bf_analyse(bf);
    bf_calibrate(bf);
    bf->direction = *microphone_doa + DIRECTION_OFFSET;
    adapt(bf, active);
    bf_combine(bf);
    if (bf->mode == BF_MODE_POSTFILTER)
        bf_postfilter(bf);
    bf_synthesise(bf, microphone_output);
    write_dump(microphone_output, bf->dump_out);
    return ALGO_BF_RET_SUCCESS;
}

ALGO_BF_RET IaaBf_Free(BF_HANDLE handle)
{
    struct bf_object *bf = handle;
    int               step;

    if (!bf)
        return check_handle(bf, "Free");
    audio_fft_free(&bf->fft);
    for (step = BF_STEP_INIT; step < BF_STEPS; step++)
        bf->state[step] = BF_STATE_PENDING;
    if (bf->magic == BF_MAGIC)
        close_dump(bf);
    return ALGO_BF_RET_SUCCESS;
}

ALGO_BF_RET IaaBf_GetAPIVersion(unsigned short *major, unsigned short *minor)
{
    const char version[2] = BF_API_VERSION;

    if (!major || !minor)
        return ALGO_BF_RET_INVALID_INPUT_POINTER;
    *major = version[0] - '0';
    *minor = version[1] - '0';
    ALGO_MSG("BF_API_VERSION: %d.%d", *major, *minor);
    return ALGO_BF_RET_SUCCESS;
}

ALGO_BF_RET IaaBf_SetCallbackFunction(int (*log)(const char *szFmt, ...), int (*envSet)(char *key, char *par),
                                      int (*envGetString)(char *var, char *buf, unsigned int size),
                                      int (*envSave)(void), int (*readUuid)(unsigned long long *u64Uuid))
{
    return ALGO_BF_RET_SUCCESS;
}
