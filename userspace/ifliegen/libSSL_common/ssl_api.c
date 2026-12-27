#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "audio_json.h"
#include "audio_neon.h"
#include "ssl_internal.h"

#define SSL_MAGIC        0x30513057
#define SSL_VERSION_YEAR 0x2025
#define SSL_VERSION_DATE 0x0704
#define SSL_VERSION_TIME 0x0000

#if SSL_MICS == 2
#define SSL_BUFFER_SIZE 0x3e78
#else
#define SSL_BUFFER_SIZE 0x55e8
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
#define HANDLE_ID_MAX          100
#define SAMPLE_SCALE           3.0517578125e-05f

#define STEP(name) (1u << SSL_STEP_##name)
#define SSL_LOG(name, text, ...)  ALGO_ERR("[SSL] [%s] Fail! " text, name, ##__VA_ARGS__)
#define SSL_WARN(name, text, ...) ALGO_WRN("[SSL] [%s] Warning! " text, name, ##__VA_ARGS__)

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
    "Init", "Config", "SetShape", "ParamsCal", "Run", "GetDirection",
};

static const int candidate_threshold[SSL_CANDIDATES + 1] = {2, 4, 4, 4, 4, 4, 4, 4, 2, 16};

static ALGO_SSL_RET check_steps(const struct ssl_object *ssl, const char *name, unsigned int needed)
{
    int step;

    if (!ssl)
    {
        SSL_LOG(name, "The handle is null!");
        return ALGO_SSL_RET_INVALID_HANDLE;
    }
    if (ssl->done[SSL_STEP_INIT] != 1)
    {
        SSL_LOG(name, "Please call IaaSsl_Init first!");
        return ALGO_SSL_RET_INIT_ERROR;
    }
    for (step = SSL_STEP_CONFIG; step < SSL_STEPS; step++)
        if ((needed & (1u << step)) && !ssl->done[step])
        {
            SSL_LOG(name, "%s must be called before %s.", step_name[step], name);
            return ALGO_SSL_RET_INVALID_CALLING;
        }
    if (ssl->magic == SSL_MAGIC)
        return ALGO_SSL_RET_SUCCESS;
    SSL_LOG(name, "The handle pointer seems invalid");
    return ALGO_SSL_RET_INVALID_HANDLE;
}

static ALGO_SSL_RET check_idle(const struct ssl_object *ssl, const char *name)
{
    if (!ssl->done[SSL_STEP_RUN])
        return ALGO_SSL_RET_SUCCESS;
    SSL_LOG(name, "The array cannot be changed while it is running!");
    return ALGO_SSL_RET_API_CONFLICT;
}

static ALGO_SSL_RET check_mode(unsigned int mode, const char *name)
{
    if (mode <= SSL_MODE_CNN)
        return ALGO_SSL_RET_SUCCESS;
    SSL_LOG(name, "The mode is only to be 0 or 1!");
    return ALGO_SSL_RET_INVALID_MODE;
}

static void close_dump(struct ssl_object *ssl)
{
    int mic;

    for (mic = 0; mic < SSL_MICS; mic++)
        audio_dump_close(&ssl->dump_in[mic]);
}

static int open_dump(struct ssl_object *ssl)
{
    char directory[128], name[64];
    int  mic;

    if (audio_dump_directory(directory, sizeof(directory)))
        return -1;
    for (mic = 0; mic < SSL_MICS; mic++)
    {
        snprintf(name, sizeof(name), "Audio_SSL_input_data_ch%d_id%d.pcm", mic, ssl->id);
        ssl->dump_in[mic] = audio_dump_open(directory, name, "wb");
        if (!ssl->dump_in[mic])
            return -1;
    }
    return 0;
}

static int update_dump(struct ssl_object *ssl)
{
    int dump = audio_dump_level("AUDIO_SSL_DUMP") == 1;

    if (dump == ssl->dump)
        return 0;
    close_dump(ssl);
    ssl->dump = dump;
    if (!dump || !open_dump(ssl))
        return 0;
    close_dump(ssl);
    return -1;
}

static int write_dump(struct ssl_object *ssl, const short *audio)
{
    int16_t channel[SSL_FRAME];
    int     mic, i;

    if (!ssl->dump)
        return 0;
    for (mic = 0; mic < SSL_MICS; mic++)
    {
        if (!ssl->dump_in[mic])
            continue;
        for (i = 0; i < SSL_FRAME; i++)
            channel[i] = audio[i * SSL_MICS + mic];
        if (fwrite(channel, sizeof(channel[0]), SSL_FRAME, ssl->dump_in[mic]) != SSL_FRAME)
            return -1;
    }
    return 0;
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
    if (init->sample_rate != 8000 && init->sample_rate != 16000 && init->sample_rate != 32000 &&
        init->sample_rate != 48000)
    {
        SSL_LOG("Init", "Error setting sample rate.");
        return -1;
    }
    return 0;
}

static void reset_mapping(struct ssl_object *ssl)
{
    memset(ssl->votes, 0, sizeof(ssl->votes));
    memset(ssl->lag_sum, 0, sizeof(ssl->lag_sum));
    memset(ssl->cosine, 0, sizeof(ssl->cosine));
    memset(ssl->weight, 0, sizeof(ssl->weight));
    ssl->energy         = 0.0f;
    ssl->cosine_sum     = 0.0f;
    ssl->cosine_average = 0.0f;
    ssl->weight_sum     = 0.0f;
    ssl->estimate       = 0.0f;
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
    ssl_shape_init(ssl);
    SSL_WARN("Init", "The current lib does not support AISSL (Mode1)");
    ssl->done[SSL_STEP_INIT] = 1;
    return ssl;
}

SSL_HANDLE IaaSsl_Reset(SSL_HANDLE working_buffer, AudioSslInit *ssl_init)
{
    return IaaSsl_Init(working_buffer, ssl_init);
}

ALGO_SSL_RET IaaSsl_Config(SSL_HANDLE handle, AudioSslConfig *ssl_config)
{
    struct ssl_object *ssl = handle;
    ALGO_SSL_RET       ret;
    int                gate, frames;

    if (ssl && !ssl_config)
    {
        SSL_LOG("Config", "The ssl_config is null!");
        return ALGO_SSL_RET_INVALID_CONFIG;
    }
    ret = check_steps(ssl, "Config", 0);
    if (ret)
        return ret;
    gate = ssl_config->noise_gate_dbfs;
    if (gate < NOISE_GATE_MIN)
        gate = NOISE_GATE_MIN;
    if (gate > NOISE_GATE_MAX)
        gate = NOISE_GATE_MAX;
    frames = ssl_config->direction_frame_num;
    if (frames < 0)
        frames = ssl->config.direction_frame_num;
    ssl->frames_changed = frames != ssl->config.direction_frame_num;
    if (ssl->frames_changed)
        SSL_WARN("Config", "The voting number direction_frame_num has been changed!");
    ssl->config.temperature     = ssl_config->temperature;
    ssl->config.noise_gate_dbfs = gate;
    ssl->sound_speed            = (float)(331.0 + (double)ssl_config->temperature * 0.6);
    set_frames(ssl, frames);
    ssl->done[SSL_STEP_CONFIG] = 1;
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
    ret = check_steps(ssl, "GetConfig", STEP(CONFIG));
    if (!ret)
        *ssl_config = ssl->config;
    return ret;
}

ALGO_SSL_RET IaaSsl_Set_Shape(SSL_HANDLE handle, int shape)
{
    struct ssl_object *ssl = handle;
    ALGO_SSL_RET       ret = check_steps(ssl, "SetShape", STEP(CONFIG));

    if (!ret)
        ret = check_idle(ssl, "SetShape");
    if (ret)
        return ret;
    if (shape != SSL_SHAPE_LINEAR && shape != SSL_SHAPE_CIRCULAR)
    {
        SSL_LOG("SetShape", "The array_geometry setting is not allow, it should be 0 or 1 !!");
        return ALGO_SSL_RET_INVALID_GEOMETRY_TYPE;
    }
    if (SSL_MICS == 2 && shape == SSL_SHAPE_CIRCULAR)
    {
        SSL_LOG("SetShape", "Two microphone array must be linear. Please set shape to  0 !");
        return ALGO_SSL_RET_INVALID_ARRAY_TYPE;
    }
    ssl_shape_set(ssl, shape);
    ssl->done[SSL_STEP_SHAPE]  = 1;
    ssl->done[SSL_STEP_PARAMS] = 0;
    return ALGO_SSL_RET_SUCCESS;
}

static int positions_differ(const float *position)
{
    int a, b;

    for (a = 0; a < SSL_MICS; a++)
        for (b = a + 1; b < SSL_MICS; b++)
            if (position[2 * a] == position[2 * b] && position[2 * a + 1] == position[2 * b + 1])
                return 0;
    return 1;
}

ALGO_SSL_RET IaaSsl_SetArbitraryShape(SSL_HANDLE handle, float *array_pos)
{
    struct ssl_object *ssl = handle;
    ALGO_SSL_RET       ret;

    if (ssl && !array_pos)
    {
        SSL_LOG("Set_ArbitraryShape", "The array_pos is NULL");
        return ALGO_SSL_RET_FAILED;
    }
    ret = check_steps(ssl, "Set_ArbitraryShape", STEP(CONFIG));
    if (!ret)
        ret = check_idle(ssl, "Set_ArbitraryShape");
    if (ret)
        return ret;
    if (SSL_MICS == 2)
    {
        SSL_LOG("Set_ArbitraryShape", "Two microphone array must be linear. Can't use Arbitrary shape !");
        return ALGO_SSL_RET_INVALID_ARRAY_TYPE;
    }
    if (!positions_differ(array_pos))
    {
        SSL_LOG("Set_ArbitraryShape", "Some microphones are at same position !");
        return ALGO_SSL_RET_INVALID_ARRAY_TYPE;
    }
    ssl_shape_set_positions(ssl, array_pos);
    ssl->done[SSL_STEP_SHAPE]  = 1;
    ssl->done[SSL_STEP_PARAMS] = 0;
    return ALGO_SSL_RET_SUCCESS;
}

ALGO_SSL_RET IaaSsl_Cal_Params(SSL_HANDLE handle)
{
    struct ssl_object *ssl = handle;
    ALGO_SSL_RET       ret = check_steps(ssl, "CalParams", STEP(CONFIG) | STEP(SHAPE));

    if (!ret)
        ret = check_idle(ssl, "CalParams");
    if (ret)
        return ret;
    ssl_array_solve(ssl);
    ssl->done[SSL_STEP_PARAMS] = 1;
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
    ALGO_SSL_RET       ret;

    if (ssl && (!microphone_input || !delay_sample))
    {
        SSL_LOG("Run", "The %s is NULL", microphone_input ? "delay_sample" : "microphone_input");
        return ALGO_SSL_RET_FAILED;
    }
    ret = check_steps(ssl, "Run", STEP(CONFIG) | STEP(SHAPE) | STEP(PARAMS));
    if (ret)
        return ret;
    if (ssl->done[SSL_STEP_DIRECTION])
    {
        SSL_LOG("Run", "Please call IaaSsl_Reset_Mapping after IaaSsl_Get_Direction.");
        return ALGO_SSL_RET_API_CONFLICT;
    }
    if (update_dump(ssl) || write_dump(ssl, microphone_input))
    {
        SSL_LOG("Run", "Debug dump error.");
        return ALGO_SSL_RET_FAILED;
    }
    if (ssl->frames_changed)
        reset_mapping(ssl);
    ssl->frames_changed = 0;
    add_frame(ssl, microphone_input);
    ssl_measure_energy(ssl);
    if (ssl->init.bf_mode == SSL_BF_DELAY)
        ssl_compare_frames(ssl, delay_sample);
    else
    {
        ssl_analyse(ssl);
        ssl_find_lags(ssl, delay_sample);
    }
    ssl->done[SSL_STEP_RUN] = 1;
    return ALGO_SSL_RET_SUCCESS;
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
        SSL_WARN("GetDirection", "All delay samples are too large. Please check the distance and sampling rate!");
        return ALGO_SSL_RET_DELAY_SAMPLE_TOO_LARGE;
    }
    *direction = (int)ssl_array_direction(ssl);
    return ALGO_SSL_RET_SUCCESS;
}

static ALGO_SSL_RET check_voting(const struct ssl_object *ssl, const char *name)
{
    if (ssl->init.bf_mode != SSL_BF_DELAY)
        return ALGO_SSL_RET_SUCCESS;
    SSL_LOG(name, "The bf_mode is 1, You don't need to call this function!");
    return ALGO_SSL_RET_INVALID_BFMODE;
}

ALGO_SSL_RET IaaSsl_Get_Direction(SSL_HANDLE handle, int *direction)
{
    struct ssl_object *ssl = handle;
    ALGO_SSL_RET       ret;

    if (ssl && !direction)
    {
        SSL_LOG("GetDirection", "The direction_avg_int is NULL");
        return ALGO_SSL_RET_FAILED;
    }
    ret = check_steps(ssl, "GetDirection", STEP(CONFIG) | STEP(SHAPE) | STEP(PARAMS));
    if (!ret)
        ret = check_voting(ssl, "GetDirection");
    if (!ret)
        ret = check_steps(ssl, "GetDirection", STEP(RUN));
    if (ret)
        return ret;
    *direction                    = DIRECTION_NONE;
    ssl->done[SSL_STEP_DIRECTION] = 1;
    return find_direction(ssl, direction);
}

ALGO_SSL_RET IaaSsl_Reset_Mapping(SSL_HANDLE handle)
{
    struct ssl_object *ssl = handle;
    ALGO_SSL_RET       ret;

    ret = check_steps(ssl, "ResetMapping", STEP(CONFIG) | STEP(SHAPE) | STEP(PARAMS) | STEP(RUN));
    if (!ret)
        ret = check_voting(ssl, "ResetMapping");
    if (ret)
        return ret;
    reset_mapping(ssl);
    ssl->done[SSL_STEP_DIRECTION] = 0;
    return ALGO_SSL_RET_SUCCESS;
}

ALGO_SSL_RET IaaSsl_Free(SSL_HANDLE handle)
{
    struct ssl_object *ssl = handle;

    if (!ssl)
    {
        SSL_LOG("Free", "The handle is null!");
        return ALGO_SSL_RET_INVALID_HANDLE;
    }
    audio_fft_free(&ssl->fft);
    if (ssl->magic == SSL_MAGIC)
        close_dump(ssl);
    return ALGO_SSL_RET_SUCCESS;
}

ALGO_SSL_RET IaaSsl_SetMode(SSL_HANDLE handle, int mode, unsigned int angular_distance, unsigned int confidence)
{
    struct ssl_object *ssl = handle;
    ALGO_SSL_RET       ret = check_steps(ssl, "SetMode", STEP(CONFIG) | STEP(SHAPE) | STEP(PARAMS));

    if (!ret)
        ret = check_mode(mode, "SetMode");
    if (ret)
        return ret;
    if (angular_distance < 1 || angular_distance > ANGULAR_DISTANCE_MAX)
    {
        SSL_LOG("SetMode", "angular_distance must be set between [%d,%d] !", 1, ANGULAR_DISTANCE_MAX);
        return ALGO_SSL_RET_INVALID_MODE;
    }
    if (confidence < 1 || confidence > CONFIDENCE_MAX)
    {
        SSL_LOG("SetMode", "confidence must be set between [%d,%d] !", 1, CONFIDENCE_MAX);
        return ALGO_SSL_RET_INVALID_MODE;
    }
    if (mode == SSL_MODE_CNN)
    {
        SSL_LOG("SetMode", "This lib does not support mode 1");
        return ALGO_SSL_RET_INVALID_CNN;
    }
    reset_mapping(ssl);
    ALGO_MSG("[SSL] [SetMode] Using mode = %d!,[0: Normal,1:AI Method]", mode);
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
    ALGO_SSL_RET       ret;

    if (ssl && !microphone_input)
    {
        SSL_LOG("ApplyDigitalGain", "The microphone_input is NULL");
        return ALGO_SSL_RET_FAILED;
    }
    ret = check_steps(ssl, "ApplyDigitalGain", STEP(CONFIG) | STEP(SHAPE) | STEP(PARAMS));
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

ALGO_SSL_RET IaaSsl_SetHandleId(SSL_HANDLE handle, int id)
{
    struct ssl_object *ssl = handle;
    ALGO_SSL_RET       ret = check_steps(ssl, "SetHandleId", 0);

    if (ret)
        return ret;
    if (id < 0 || id > HANDLE_ID_MAX)
        SSL_WARN("SetHandleId", "The Ssl handle id %d is not between 0 and %d.", id, HANDLE_ID_MAX);
    ssl->id = id < 0 ? 0 : id > HANDLE_ID_MAX ? HANDLE_ID_MAX : id;
    ALGO_MSG("[SSL] [SetHandleId] Set the Ssl handle id as %d.", ssl->id);
    return ALGO_SSL_RET_SUCCESS;
}

unsigned int IaaSsl_GetJsonFileSize(char *jsonfile)
{
    return audio_json_check_size("SSL] [GetJsonFileSize", jsonfile);
}

static ALGO_SSL_RET check_json_arguments(const char *name, const void *target, const char *buffer, const char *path)
{
    if (target && buffer && path)
        return ALGO_SSL_RET_SUCCESS;
    SSL_LOG(name, "The structure, the json buffer or the path of the json file is NULL");
    return ALGO_SSL_RET_FAILED;
}

static ALGO_SSL_RET read_json(const char *name, char *buffer, const char *path, unsigned int size,
                              const struct audio_json_item *items, unsigned int count)
{
    char module[48];

    snprintf(module, sizeof(module), "SSL] [%s", name);
    return audio_json_read(module, buffer, path, size, items, count) ? ALGO_SSL_RET_INVALID_JSONFILE
                                                                     : ALGO_SSL_RET_SUCCESS;
}

ALGO_SSL_RET IaaSsl_InitReadFromJson(AudioSslInit *ssl_init, char *jsonBuffer, char *jsonfile, unsigned int buffSize)
{
    if (check_json_arguments("InitReadFromJson", ssl_init, jsonBuffer, jsonfile))
        return ALGO_SSL_RET_FAILED;

    const struct audio_json_item items[] = {
        {"ssl_init_point_number", AUDIO_JSON_UINT, &ssl_init->point_number, 1},
        {"ssl_init_sample_rate", AUDIO_JSON_UINT, &ssl_init->sample_rate, 1},
        {"ssl_init_mic_distance", AUDIO_JSON_FLOAT, &ssl_init->mic_distance, 1},
        {"ssl_init_bf_mode", AUDIO_JSON_UINT, &ssl_init->bf_mode, 1},
        {"ssl_init_channel", AUDIO_JSON_INT, &ssl_init->channel, 1},
    };

    return read_json("InitReadFromJson", jsonBuffer, jsonfile, buffSize, items, AUDIO_JSON_COUNT(items));
}

ALGO_SSL_RET IaaSsl_ConfigReadFromJson(AudioSslConfig *ssl_config, char *jsonBuffer, char *jsonfile,
                                       unsigned int buffSize)
{
    if (check_json_arguments("ConfigReadFromJson", ssl_config, jsonBuffer, jsonfile))
        return ALGO_SSL_RET_FAILED;

    const struct audio_json_item items[] = {
        {"ssl_config_temperature", AUDIO_JSON_UINT, &ssl_config->temperature, 1},
        {"ssl_config_noise_gate_dbfs", AUDIO_JSON_INT, &ssl_config->noise_gate_dbfs, 1},
        {"ssl_config_direction_frame_num", AUDIO_JSON_INT, &ssl_config->direction_frame_num, 1},
    };

    return read_json("ConfigReadFromJson", jsonBuffer, jsonfile, buffSize, items, AUDIO_JSON_COUNT(items));
}

ALGO_SSL_RET IaaSsl_OptionReadFromJson(AudioSslOption *ssl_option, char *jsonBuffer, char *jsonfile,
                                       unsigned int buffSize)
{
    if (check_json_arguments("OptionReadFromJson", ssl_option, jsonBuffer, jsonfile))
        return ALGO_SSL_RET_FAILED;

    const struct audio_json_item items[] = {
        {"ssl_option_shape", AUDIO_JSON_INT, &ssl_option->shape, 1},
        {"ssl_option_mode", AUDIO_JSON_INT, &ssl_option->mode, 1},
        {"ssl_option_angular_distance", AUDIO_JSON_UINT, &ssl_option->angular_distance, 1},
        {"ssl_option_confidence", AUDIO_JSON_UINT, &ssl_option->confidence, 1},
        {"ssl_option_gain", AUDIO_JSON_INT, &ssl_option->gain, 1},
        {"ssl_option_array_pos", AUDIO_JSON_FLOAT, ssl_option->array_pos, AUDIO_JSON_COUNT(ssl_option->array_pos)},
    };

    return read_json("OptionReadFromJson", jsonBuffer, jsonfile, buffSize, items, AUDIO_JSON_COUNT(items));
}

ALGO_SSL_RET IaaSsl_ReadJson(SSL_HANDLE handle, char *jsonBuffer, char *jsonfile, unsigned int buffSize)
{
    struct ssl_object *ssl    = handle;
    AudioSslOption     option = {0};
    ALGO_SSL_RET       ret;
    int                failed;

    if (ssl && check_json_arguments("ReadJson", &option, jsonBuffer, jsonfile))
        return ALGO_SSL_RET_FAILED;
    ret = check_steps(ssl, "ReadJson", STEP(CONFIG));
    if (ret)
        return ret;
    if (IaaSsl_OptionReadFromJson(&option, jsonBuffer, jsonfile, buffSize))
        return ALGO_SSL_RET_INVALID_JSONFILE;
    failed = IaaSsl_Set_Shape(ssl, option.shape) != ALGO_SSL_RET_SUCCESS;
    failed |= IaaSsl_Cal_Params(ssl) != ALGO_SSL_RET_SUCCESS;
    failed |= IaaSsl_SetMode(ssl, option.mode, option.angular_distance, option.confidence) != ALGO_SSL_RET_SUCCESS;
    if (!failed)
        return ALGO_SSL_RET_SUCCESS;
    SSL_LOG("ReadJson", "Errors occurs for option settings.");
    return ALGO_SSL_RET_INVALID_JSONFILE;
}
