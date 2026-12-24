#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "audio_neon.h"
#include "ssl_internal.h"

#define SSL_MAGIC        0x30513057
#define SSL_VERSION_YEAR 0x2023
#define SSL_VERSION_DATE 0x1003
#define SSL_VERSION_TIME 0x0000

#if SSL_MICS == 2
#define SSL_BUFFER_SIZE 0x3e10
#else
#define SSL_BUFFER_SIZE 0x5580
#endif

#define NOISE_GATE_MIN         (-80)
#define NOISE_GATE_MAX         0
#define GAIN_MAX               120
#define ANGULAR_DISTANCE_MAX   180
#define CONFIDENCE_MAX         90
#define TEMPERATURE_DEFAULT    25
#define FRAMES_DEFAULT         32
#define SOUND_SPEED_DEFAULT    346.0f
#define DIRECTION_NONE         (-10000)
#define DEGREES_PER_RADIAN     57.295780490442965
#define SAMPLE_SCALE           3.0517578125e-05f

#define STEP(name)  (1u << SSL_STEP_##name)
#define SSL_LOG(name, text, ...) ALGO_ERR("[SSL] [%s] Fail! " text, name, ##__VA_ARGS__)

enum
{
    SSL_MODE_NORMAL = 0,
    SSL_MODE_CNN    = 1,
};

enum
{
    SSL_BF_DIRECTION = 0,
    SSL_BF_DELAY     = 1,
};

_Static_assert(sizeof(struct ssl_object) <= SSL_BUFFER_SIZE, "size of the SSL object");

static const char *const step_name[SSL_STEPS] = {
    "Init", "Config", "SetShape", "ParamsCal", "Run", "GetDirection", "ResetVoting",
};

static const int candidate_threshold[SSL_CANDIDATES + 1] = {2, 4, 4, 4, 4, 4, 4, 4, 2, 16};

static ALGO_SSL_RET check_magic(const struct ssl_object *ssl, const char *name)
{
    if (ssl->magic == SSL_MAGIC)
        return ALGO_SSL_RET_SUCCESS;
    SSL_LOG(name, "The handle pointer seems invalid");
    return ALGO_SSL_RET_INVALID_HANDLE;
}

static ALGO_SSL_RET check_handle(const struct ssl_object *ssl, const char *name)
{
    if (ssl)
        return ALGO_SSL_RET_SUCCESS;
    SSL_LOG(name, "The handle is null!");
    return ALGO_SSL_RET_INVALID_HANDLE;
}

static ALGO_SSL_RET check_init(const struct ssl_object *ssl, const char *name)
{
    if (ssl->state[SSL_STEP_INIT] == SSL_STATE_DONE)
        return ALGO_SSL_RET_SUCCESS;
    SSL_LOG(name, "Please call IaaSsl_Init first!");
    return ALGO_SSL_RET_INIT_ERROR;
}

static ALGO_SSL_RET check_steps(const struct ssl_object *ssl, const char *name, unsigned int needed, unsigned int idle)
{
    int step;

    for (step = SSL_STEP_CONFIG; step < SSL_STEPS; step++)
    {
        if ((needed & (1u << step)) && ssl->state[step] == SSL_STATE_PENDING)
        {
            SSL_LOG(name, "%s must called before %s.", step_name[step], name);
            return ALGO_SSL_RET_INVALID_CALLING;
        }
        if (((needed | idle) & (1u << step)) && ssl->state[step] == SSL_STATE_BUSY)
        {
            SSL_LOG(name, "%s is being called.", step_name[step]);
            return ALGO_SSL_RET_API_CONFLICT;
        }
    }
    return ALGO_SSL_RET_SUCCESS;
}

static enum ssl_state enter_step(struct ssl_object *ssl, enum ssl_step step)
{
    enum ssl_state previous = ssl->state[step];

    ssl->state[step] = SSL_STATE_BUSY;
    return previous;
}

static ALGO_SSL_RET leave_step(struct ssl_object *ssl, enum ssl_step step, enum ssl_state previous, ALGO_SSL_RET ret)
{
    ssl->state[step] = previous;
    return ret;
}

static ALGO_SSL_RET check_mode(unsigned int mode, const char *name)
{
    if (mode <= SSL_MODE_CNN)
        return ALGO_SSL_RET_SUCCESS;
    SSL_LOG(name, "The mode is only to be 0 or 1!");
    return ALGO_SSL_RET_INVALID_MODE;
}

static ALGO_SSL_RET refuse_cnn(const char *name)
{
    SSL_LOG(name, "This lib does not include mode 1");
    return ALGO_SSL_RET_INVALID_CNN;
}

static void close_dump(struct ssl_object *ssl)
{
    int mic;

    for (mic = 0; mic < SSL_MICS; mic++)
        audio_dump_close(&ssl->dump_in[mic]);
}

static int open_dump(struct ssl_object *ssl, const char *name)
{
    const char *path = getenv("AUDIO_DUMP_PATH");
    char        file[64];
    int         mic;

    close_dump(ssl);
    for (mic = 0; mic < SSL_MICS; mic++)
    {
        snprintf(file, sizeof(file), "Audio_SSL_input_data%d.pcm", mic);
        ssl->dump_in[mic] = audio_dump_open(path ? path : ".", file, "wb");
        if (!ssl->dump_in[mic])
        {
            SSL_LOG(name, "The dump input file %d could not be open", mic);
            return -1;
        }
    }
    return 0;
}

static int update_dump(struct ssl_object *ssl)
{
    int level = audio_dump_level("AUDIO_SSL_DUMP");

    if (level == ssl->dump)
        return 0;
    ssl->dump = level;
    if (level == 1)
        return open_dump(ssl, "Run");
    if (level == 0)
        close_dump(ssl);
    else
        SSL_LOG("Run", "[%s] Dump export error", "IaaSsl_Run");
    return 0;
}

static void write_dump(struct ssl_object *ssl, const short *audio)
{
    int16_t channel[SSL_FRAME];
    int     mic, i;

    for (mic = 0; mic < SSL_MICS; mic++)
    {
        if (!ssl->dump_in[mic])
            continue;
        for (i = 0; i < SSL_FRAME; i++)
            channel[i] = audio[i * SSL_MICS + mic];
        fwrite(channel, sizeof(channel[0]), SSL_FRAME, ssl->dump_in[mic]);
    }
}

static void set_frames(struct ssl_object *ssl, int frames)
{
    float scale = (float)((unsigned int)frames >> 5);
    int   i;

    ssl->config.direction_frame_num = frames;
    for (i = 0; i <= SSL_CANDIDATES; i++)
        ssl->threshold[i] = (int)((float)candidate_threshold[i] * scale);
}

static int check_parameters(const AudioSslInit *init)
{
    if (init->point_number != SSL_FRAME)
    {
        SSL_LOG("Init", "The point_number is invalid!");
        return -1;
    }
    if (init->bf_mode > SSL_BF_DELAY)
    {
        SSL_LOG("Init", "The bf_mode is invalid!");
        return -1;
    }
    if (init->channel != SSL_MICS)
    {
        SSL_LOG("Init", "This library only support %d Microphones!!", SSL_MICS);
        return -1;
    }
    return 0;
}

static int init_dump(struct ssl_object *ssl)
{
    char directory[128];

    ssl->dump = audio_dump_level("AUDIO_SSL_DUMP");
    if (!ssl->dump)
        return 0;
    if (audio_dump_directory(directory, sizeof(directory)))
        return -1;
    return open_dump(ssl, "Init");
}

unsigned int IaaSsl_GetBufferSize(void)
{
    unsigned int size = SSL_BUFFER_SIZE + audio_fft_work_size(SSL_WINDOW);

    ALGO_MSG("[SSL] Working buffer size = %u bytes", size);
    return size;
}

SSL_HANDLE IaaSsl_Init(char *working_buffer, AudioSslInit *ssl_init)
{
    struct ssl_object *ssl = (struct ssl_object *)working_buffer;
    int                step;

    if (!ssl || !ssl_init)
    {
        SSL_LOG("Init", "The handle or ssl_init is null!");
        return NULL;
    }
    if (!audio_check_ic())
    {
        SSL_LOG("Init", "Platform/License check failed!!");
        return NULL;
    }
    ALGO_MSG("[SSL] IC check pass");
    ALGO_MSG("[SSL] ver.%04x.%04x.%04x", SSL_VERSION_YEAR, SSL_VERSION_DATE, SSL_VERSION_TIME);
    memset(ssl, 0, IaaSsl_GetBufferSize());
    if (check_parameters(ssl_init))
        return NULL;
    ssl->magic      = SSL_MAGIC;
    ssl->fft.tables = (ne10_fft_r2c_cfg_float32_t)(working_buffer + SSL_BUFFER_SIZE);
    ssl->fft.points = SSL_WINDOW;
    audio_fft_init(&ssl->fft);
    ssl->init                   = *ssl_init;
    ssl->distance               = (float)(ssl_init->mic_distance * 0.01);
    ssl->config.temperature     = TEMPERATURE_DEFAULT;
    ssl->config.noise_gate_dbfs = NOISE_GATE_MIN;
    ssl->sound_speed            = SOUND_SPEED_DEFAULT;
    ssl->gain                   = 1.0f;
    set_frames(ssl, FRAMES_DEFAULT);
    ssl_array_init(ssl);
    if (init_dump(ssl))
        return NULL;
    for (step = SSL_STEP_CONFIG; step < SSL_STEPS; step++)
        ssl->state[step] = SSL_STATE_PENDING;
    ssl->state[SSL_STEP_INIT] = SSL_STATE_DONE;
    return ssl;
}

SSL_HANDLE IaaSsl_Reset(SSL_HANDLE working_buffer, AudioSslInit *ssl_init)
{
    return IaaSsl_Init(working_buffer, ssl_init);
}

ALGO_SSL_RET IaaSsl_Config(SSL_HANDLE handle, AudioSslConfig *ssl_config)
{
    struct ssl_object *ssl = handle;
    enum ssl_state     state;
    ALGO_SSL_RET       ret = check_handle(ssl, "Config");
    int                gate;

    if (ret)
        return ret;
    if (!ssl_config)
    {
        SSL_LOG("Config", "The ssl_config is null!");
        return ALGO_SSL_RET_INVALID_CONFIG;
    }
    ret = check_magic(ssl, "Config");
    if (ret)
        return ret;
    state = enter_step(ssl, SSL_STEP_CONFIG);

    ret = check_init(ssl, "Config");
    if (!ret)
        ret = check_steps(ssl, "Config", 0, STEP(SHAPE) | STEP(PARAMS) | STEP(DIRECTION) | STEP(RESET));
    if (ret)
        return leave_step(ssl, SSL_STEP_CONFIG, state, ret);
    switch (ssl->init.sample_rate)
    {
        case 8000:
        case 16000:
        case 32000:
        case 48000:
            break;
        default:
            SSL_LOG("Config", "Error setting sample rate.");
            return leave_step(ssl, SSL_STEP_CONFIG, state, ALGO_SSL_RET_INVALID_SAMPLERATE);
    }
    gate = ssl_config->noise_gate_dbfs;
    if (gate < NOISE_GATE_MIN)
        gate = NOISE_GATE_MIN;
    if (gate > NOISE_GATE_MAX)
        gate = NOISE_GATE_MAX;
    ssl->config.temperature     = ssl_config->temperature;
    ssl->config.noise_gate_dbfs = gate;
    ssl->sound_speed            = (float)(331.0 + (double)ssl_config->temperature * 0.6);
    set_frames(ssl, ssl_config->direction_frame_num);
    ssl->state[SSL_STEP_CONFIG] = SSL_STATE_DONE;
    return ALGO_SSL_RET_SUCCESS;
}

ALGO_SSL_RET IaaSsl_Get_Config(SSL_HANDLE handle, AudioSslConfig *ssl_config)
{
    struct ssl_object *ssl = handle;
    ALGO_SSL_RET       ret;

    if (!ssl_config)
    {
        SSL_LOG("GetConfig", "The ssl_config is null!");
        return ALGO_SSL_RET_INVALID_CONFIG;
    }
    ret = check_handle(ssl, "GetConfig");
    if (!ret)
        ret = check_magic(ssl, "GetConfig");
    if (!ret)
        ret = check_init(ssl, "GetConfig");
    if (!ret)
        *ssl_config = ssl->config;
    return ret;
}

ALGO_SSL_RET IaaSsl_Set_Shape(SSL_HANDLE handle, int shape)
{
    struct ssl_object *ssl = handle;
    enum ssl_state     state;
    ALGO_SSL_RET       ret = check_handle(ssl, "SetShape");

    if (!ret)
        ret = check_magic(ssl, "SetShape");
    if (ret)
        return ret;
    state = enter_step(ssl, SSL_STEP_SHAPE);

    ret = check_init(ssl, "SetShape");
    if (!ret)
        ret = check_steps(ssl, "SetShape", STEP(CONFIG), STEP(PARAMS) | STEP(RUN) | STEP(DIRECTION) | STEP(RESET));
    if (ret)
        return leave_step(ssl, SSL_STEP_SHAPE, state, ret);
    if (shape != SSL_SHAPE_LINEAR && shape != SSL_SHAPE_CIRCULAR)
    {
        SSL_LOG("SetShape", "The array_geometry setting is not allow, it should be 0 or 1 !!");
        return leave_step(ssl, SSL_STEP_SHAPE, state, ALGO_SSL_RET_INVALID_GEOMETRY_TYPE);
    }
    ssl->shape = shape;
    ssl_array_set_shape(ssl);
    ssl->state[SSL_STEP_SHAPE] = SSL_STATE_DONE;
    return ALGO_SSL_RET_SUCCESS;
}

ALGO_SSL_RET IaaSsl_Cal_Params(SSL_HANDLE handle)
{
    struct ssl_object *ssl = handle;
    enum ssl_state     state;
    ALGO_SSL_RET       ret = check_handle(ssl, "CalParams");

    if (!ret)
        ret = check_magic(ssl, "CalParams");
    if (ret)
        return ret;
    state = enter_step(ssl, SSL_STEP_PARAMS);

    ret = check_init(ssl, "CalParams");
    if (!ret)
        ret = check_steps(ssl, "CalParams", STEP(CONFIG) | STEP(SHAPE), STEP(RUN) | STEP(DIRECTION) | STEP(RESET));
    if (ret)
        return leave_step(ssl, SSL_STEP_PARAMS, state, ret);
    if (SSL_MICS == 2 && ssl->shape == SSL_SHAPE_CIRCULAR)
    {
        SSL_LOG("CalParams", "Two microphone array must be linear. Please set shape to  0 !");
        return leave_step(ssl, SSL_STEP_PARAMS, state, ALGO_SSL_RET_INVALID_ARRAY_TYPE);
    }
    ssl_array_solve(ssl);
    ssl->state[SSL_STEP_PARAMS] = SSL_STATE_DONE;
    return ALGO_SSL_RET_SUCCESS;
}

static void add_frame(struct ssl_object *ssl, const short *audio)
{
    int mic, i;

    for (mic = 0; mic < SSL_MICS; mic++)
    {
        float *history = ssl->history[mic];

        memcpy(history, history + SSL_FRAME, SSL_FRAME * sizeof(*history));
        for (i = 0; i < SSL_FRAME; i++)
            history[SSL_FRAME + i] = audio[i * SSL_MICS + mic] * SAMPLE_SCALE;
    }
}

ALGO_SSL_RET IaaSsl_Run(SSL_HANDLE handle, short *microphone_input, int *delay_sample)
{
    struct ssl_object *ssl = handle;
    enum ssl_state     state;
    ALGO_SSL_RET       ret = check_handle(ssl, "Run");

    if (ret)
        return ret;
    if (!microphone_input || !delay_sample)
    {
        SSL_LOG("Run", "The %s is NULL", microphone_input ? "delay_sample" : "microphone_input");
        return ALGO_SSL_RET_FAILED;
    }
    ret = check_magic(ssl, "Run");
    if (ret)
        return ret;
    state = enter_step(ssl, SSL_STEP_RUN);

    ret = check_init(ssl, "Run");
    if (!ret)
        ret = check_steps(ssl, "Run", STEP(CONFIG) | STEP(SHAPE) | STEP(PARAMS), 0);
    if (!ret && ssl->state[SSL_STEP_DIRECTION] == SSL_STATE_DONE)
    {
        SSL_LOG("Run", "ResetVoting must be called after GetDirection.");
        return leave_step(ssl, SSL_STEP_RUN, state, ALGO_SSL_RET_API_CONFLICT);
    }
    if (!ret)
        ret = check_steps(ssl, "Run", 0, STEP(DIRECTION) | STEP(RESET));
    if (!ret)
        ret = check_mode(ssl->mode, "Run");
    if (ret)
        return leave_step(ssl, SSL_STEP_RUN, state, ret);
    if (update_dump(ssl))
        return leave_step(ssl, SSL_STEP_RUN, state, (ALGO_SSL_RET)-1);
    write_dump(ssl, microphone_input);
    add_frame(ssl, microphone_input);
    ssl_measure_energy(ssl);
    if (ssl->init.bf_mode == SSL_BF_DELAY)
        ssl_compare_frames(ssl, delay_sample);
    else
    {
        if (ssl->mode == SSL_MODE_CNN)
            return leave_step(ssl, SSL_STEP_RUN, state, refuse_cnn("CNN rum"));
        ssl_analyse(ssl);
        ssl_find_lags(ssl, delay_sample);
    }
    ssl->state[SSL_STEP_RUN] = SSL_STATE_DONE;
    return ALGO_SSL_RET_SUCCESS;
}

static float circular_direction(const struct ssl_object *ssl)
{
    struct ssl_position source;
    float               angle;

    ssl_array_circular(ssl, &source);
    angle = (float)(360.0 + atan2((double)source.y, (double)source.x) * DEGREES_PER_RADIAN);
    return (float)(fmod((double)angle, 360.0) - 90.0);
}

static float linear_direction(struct ssl_object *ssl)
{
    ssl_array_linear(ssl);
    if (ssl->estimate >= 1.0f)
        return -90.0f;
    if (ssl->estimate <= -1.0f)
        return 90.0f;
    return (float)(acos((double)ssl->estimate) * DEGREES_PER_RADIAN) - 90.0f;
}

static ALGO_SSL_RET find_direction(struct ssl_object *ssl, int *direction)
{
    float frames = (float)((unsigned int)ssl->config.direction_frame_num << 8);

    ssl->energy = (float)(log10((double)(ssl->energy / frames) + 1e-9) * 10.0);
    if (ssl->energy <= (float)ssl->config.noise_gate_dbfs)
        return ALGO_SSL_RET_BELOW_NOISE_GATE;
    if (!ssl_choose_candidates(ssl))
        return ALGO_SSL_RET_RESULT_UNRELIABLE;
    ssl_measure_delays(ssl);
    if (!ssl_check_delays(ssl))
    {
        ALGO_WRN("[SSL]%s all delay samples are too large. Please check the distance and sampling rate!.",
                 ssl->shape == SSL_SHAPE_LINEAR ? "ULA" : "UCA");
        return ALGO_SSL_RET_DELAY_SAMPLE_TOO_LARGE;
    }
    *direction = (int)(ssl->shape == SSL_SHAPE_LINEAR ? linear_direction(ssl) : circular_direction(ssl));
    return ALGO_SSL_RET_SUCCESS;
}

ALGO_SSL_RET IaaSsl_Get_Direction(SSL_HANDLE handle, int *direction)
{
    struct ssl_object *ssl = handle;
    enum ssl_state     state;
    ALGO_SSL_RET       ret = check_handle(ssl, "GetDirection");

    if (ret)
        return ret;
    if (!direction)
    {
        SSL_LOG("GetDirection", "The direction_avg_int is NULL");
        return ALGO_SSL_RET_FAILED;
    }
    *direction = DIRECTION_NONE;
    ret        = check_init(ssl, "GetDirection");
    if (ret)
        return ret;
    state = enter_step(ssl, SSL_STEP_DIRECTION);

    ret = check_steps(ssl, "GetDirection", STEP(CONFIG) | STEP(SHAPE) | STEP(PARAMS) | STEP(RUN), STEP(RESET));
    if (ret)
        return leave_step(ssl, SSL_STEP_DIRECTION, state, ret);
    if (ssl->init.bf_mode == SSL_BF_DELAY)
    {
        SSL_LOG("GetDirection", "The bf_mode is 1, You don't need to call IaaSsl_Get_Direction!");
        return leave_step(ssl, SSL_STEP_DIRECTION, state, ALGO_SSL_RET_INVALID_BFMODE);
    }
    ret = check_mode(ssl->mode, "GetDirection");
    if (ret)
        return leave_step(ssl, SSL_STEP_DIRECTION, state, ret);
    if (ssl->mode == SSL_MODE_CNN)
        return leave_step(ssl, SSL_STEP_DIRECTION, state, refuse_cnn("GetDirection"));
    ret = find_direction(ssl, direction);

    ssl->state[SSL_STEP_DIRECTION] = SSL_STATE_DONE;
    return ret;
}

ALGO_SSL_RET IaaSsl_Reset_Mapping(SSL_HANDLE handle)
{
    struct ssl_object *ssl = handle;
    enum ssl_state     state;
    ALGO_SSL_RET       ret = check_handle(ssl, "ResetMapping");

    if (!ret)
        ret = check_init(ssl, "ResetMapping");
    if (ret)
        return ret;
    state = enter_step(ssl, SSL_STEP_RESET);

    ret = check_steps(ssl, "ResetMapping",
                      STEP(CONFIG) | STEP(SHAPE) | STEP(PARAMS) | STEP(RUN) | STEP(DIRECTION), 0);
    if (ret)
        return leave_step(ssl, SSL_STEP_RESET, state, ret);
    if (ssl->init.bf_mode == SSL_BF_DELAY)
    {
        SSL_LOG("ResetMapping", "The bf_mode is 1, You don't need to call IaaSsl_ResetVoting!");
        return leave_step(ssl, SSL_STEP_RESET, state, ALGO_SSL_RET_INVALID_BFMODE);
    }
    memset(ssl->votes, 0, sizeof(ssl->votes));
    memset(ssl->lag_sum, 0, sizeof(ssl->lag_sum));
    memset(ssl->cosine, 0, sizeof(ssl->cosine));
    memset(ssl->weight, 0, sizeof(ssl->weight));
    ssl->energy         = 0.0f;
    ssl->cosine_sum     = 0.0f;
    ssl->cosine_average = 0.0f;
    ssl->weight_sum     = 0.0f;
    ssl->estimate       = 0.0f;

    ssl->state[SSL_STEP_DIRECTION] = SSL_STATE_PENDING;
    ssl->state[SSL_STEP_RESET]     = SSL_STATE_DONE;
    return ALGO_SSL_RET_SUCCESS;
}

ALGO_SSL_RET IaaSsl_Free(SSL_HANDLE handle)
{
    struct ssl_object *ssl = handle;
    ALGO_SSL_RET       ret = check_handle(ssl, "Free");

    if (ret)
        return ret;
    audio_fft_free(&ssl->fft);
    if (ssl->magic == SSL_MAGIC)
        close_dump(ssl);
    return ALGO_SSL_RET_SUCCESS;
}

ALGO_SSL_RET IaaSsl_SetMode(SSL_HANDLE handle, int mode, unsigned int angular_distance, unsigned int confidence)
{
    struct ssl_object *ssl = handle;
    ALGO_SSL_RET       ret = check_handle(ssl, "SetMode");

    if (!ret)
        ret = check_init(ssl, "SetMode");
    if (!ret)
        ret = check_steps(ssl, "SetMode", STEP(CONFIG), STEP(RUN) | STEP(DIRECTION) | STEP(RESET));
    if (!ret)
        ret = check_mode(mode, "SetMode");
    if (ret)
        return ret;
    ssl->mode = mode;
    ALGO_MSG("[SSL] [SetMode] Using mode = %d!,[0: Normal,1:AI Method]", mode);
    if (angular_distance < 1 || angular_distance > ANGULAR_DISTANCE_MAX)
    {
        SSL_LOG("SetNNParams", "angular_distance must be set between [%d,%d] !", 1, ANGULAR_DISTANCE_MAX);
        return ALGO_SSL_RET_INVALID_MODE;
    }
    if (confidence < 1 || confidence > CONFIDENCE_MAX)
    {
        SSL_LOG("SetNNParams", "confidence must be set between [%d,%d] !", 1, CONFIDENCE_MAX);
        return ALGO_SSL_RET_INVALID_MODE;
    }
    if (mode == SSL_MODE_CNN)
        return refuse_cnn("SetMode");
    ALGO_MSG("[SSL][SetMode] mode = %d", mode);
    return ALGO_SSL_RET_SUCCESS;
}

ALGO_SSL_RET IaaSsl_SetCallbackFunction(int (*log)(const char *szFmt, ...), int (*envSet)(char *key, char *par),
                                        int (*envGetString)(char *var, char *buf, unsigned int size),
                                        int (*envSave)(void), int (*readUuid)(unsigned long long *u64Uuid))
{
    (void)log;
    (void)envSet;
    (void)envGetString;
    (void)envSave;
    (void)readUuid;
    return ALGO_SSL_RET_SUCCESS;
}

static void scale_samples(short *audio, int count, float gain)
{
    int i;

    for (i = 0; i < count; i += 4)
    {
        float32x4_t value = vcvtq_f32_s32(vmovl_s16(vld1_s16(audio + i)));

        vst1_s16(audio + i, vqmovn_s32(vcvtq_s32_f32(vmulq_n_f32(value, gain))));
    }
}

ALGO_SSL_RET IaaSsl_ApplyDigitalGain(SSL_HANDLE handle, short *microphone_input, int gain)
{
    struct ssl_object *ssl = handle;
    ALGO_SSL_RET       ret = check_handle(ssl, "ApplyDigitalGain");

    if (ret)
        return ret;
    if (!microphone_input)
    {
        SSL_LOG("ApplyDigitalGain", "The microphone_input is NULL");
        return ALGO_SSL_RET_FAILED;
    }
    ret = check_init(ssl, "ApplyDigitalGain");
    if (!ret)
        ret = check_steps(ssl, "ApplyDigitalGain", 0, STEP(DIRECTION) | STEP(RESET));
    if (ret)
        return ret;
    if (gain < -GAIN_MAX || gain > GAIN_MAX)
    {
        SSL_LOG("ApplyDigitalGain", "Gain value must be set between -120 to 120!");
        return ALGO_SSL_RET_INVALID_GAIN;
    }
    if (gain != ssl->gain_db)
    {
        ssl->gain_db = gain;
        ssl->gain    = (float)exp((double)((float)gain * 0.05f) * 2.302585092994046);
    }
    scale_samples(microphone_input, SSL_FRAME * SSL_MICS, ssl->gain);
    ssl->state[SSL_STEP_RUN] = SSL_STATE_DONE;
    return ALGO_SSL_RET_SUCCESS;
}

ALGO_SSL_RET IaaSsl_GetAPIVersion(unsigned short *major, unsigned short *minor)
{
    static const char version[] = SSL_API_VERSION;

    if (!major || !minor)
        return ALGO_SSL_RET_FAILED;
    *major = version[0] - '0';
    *minor = version[1] - '0';
    ALGO_MSG("SSL_API_VERSION: %d.%d", *major, *minor);
    return ALGO_SSL_RET_SUCCESS;
}
