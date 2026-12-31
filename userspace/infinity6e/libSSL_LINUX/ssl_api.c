#include <string.h>

#include "ssl_internal.h"

#define SSL_MAGIC        0x30513057
#define SSL_BUFFER_SIZE  0x4ce4
#define SSL_VERSION_YEAR 0x2019
#ifndef SSL_VERSION_DATE
#define SSL_VERSION_DATE 0x1119
#endif

#define NOISE_GATE_MIN      (-80)
#define NOISE_GATE_MAX      0
#define TEMPERATURE_DEFAULT 25
#define SOUND_SPEED_DEFAULT 346.0f
#define SSL_FAILED          (-32767)

enum
{
    SSL_BF_DIRECTION = 0,
    SSL_BF_DELAY     = 1,
};

_Static_assert(sizeof(struct ssl_object) <= SSL_BUFFER_SIZE, "size of the SSL object");

static void set_max_lag(struct ssl_object *ssl, float sound_speed)
{
    ssl->max_lag = (int)(ssl->init.mic_distance * 0.01 / sound_speed * ssl->init.sample_rate) + 1;
}

static int check_parameters(const AudioSslInit *init)
{
    if (init->point_number != SSL_FRAME)
    {
        ALGO_ERR("[SSL]The point_number is invalid!");
        return -1;
    }
    if (init->bf_mode > SSL_BF_DELAY)
    {
        ALGO_ERR("[SSL]The bf_mode is invalid!");
        return -1;
    }
    return 0;
}

static void set_up(struct ssl_object *ssl, const AudioSslInit *init)
{
    memset(ssl, 0, SSL_BUFFER_SIZE);
    ssl->magic                  = SSL_MAGIC;
    ssl->init                   = *init;
    ssl->config.temperature     = TEMPERATURE_DEFAULT;
    ssl->config.noise_gate_dbfs = NOISE_GATE_MIN;
    ssl->fft.points             = SSL_WINDOW;
    ssl->fft.tables             = (ne10_fft_r2c_cfg_float32_t)((char *)ssl + SSL_BUFFER_SIZE);
    set_max_lag(ssl, SOUND_SPEED_DEFAULT);
    audio_fft_init(&ssl->fft);
    ssl_set_candidates(ssl);
    ssl->initialised = 1;
}

static int check_handle(const struct ssl_object *ssl)
{
    if (!ssl)
        ALGO_ERR("[SSL]The handle or ssl_config is null!");
    else if (ssl->magic != SSL_MAGIC)
        ALGO_ERR("[SSL]The handle pointer seems invalid");
    else if (ssl->initialised != 1)
        ALGO_ERR("[SSL]Please call IaaSsl_Init first!");
    else
        return 0;
    return -1;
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

    if (audio_check_ic() != 1)
    {
        ALGO_ERR("[SSL] Platform/License check failed!!");
        return NULL;
    }
    ALGO_MSG("[SSL] IC check pass");
    ALGO_MSG("[SSL] ver.%04x.%04x.%04x", SSL_VERSION_YEAR, SSL_VERSION_DATE, 0);
    if (!ssl || !ssl_init)
    {
        ALGO_ERR("[SSL]The handle or ssl_init is null!");
        return NULL;
    }
    if (check_parameters(ssl_init))
        return NULL;
    set_up(ssl, ssl_init);
    ALGO_MSG("[SSL]Initialization Success!");
    return ssl;
}

SSL_HANDLE IaaSsl_Reset(SSL_HANDLE working_buffer, AudioSslInit *ssl_init)
{
    struct ssl_object *ssl = working_buffer;

    if (!ssl || !ssl_init)
    {
        ALGO_ERR("[SSL]The handle or ssl_init is null!");
        return NULL;
    }
    if (check_parameters(ssl_init))
        return NULL;
    if (ssl->initialised != 1)
    {
        ALGO_ERR("[SSL]Please call IaaSsl_Init first!");
        return NULL;
    }
    set_up(ssl, ssl_init);
    return ssl;
}

SSL_HANDLE IaaSsl_Config(SSL_HANDLE handle, AudioSslConfig *ssl_config)
{
    struct ssl_object *ssl = handle;
    int                gate;

    if (check_handle(ssl))
        return NULL;
    if (!ssl_config)
    {
        ALGO_ERR("[SSL]The ssl_config is null!");
        return NULL;
    }
    gate = ssl_config->noise_gate_dbfs;
    if (gate < NOISE_GATE_MIN)
        gate = NOISE_GATE_MIN;
    if (gate > NOISE_GATE_MAX)
        gate = NOISE_GATE_MAX;
    ssl->config.temperature         = ssl_config->temperature;
    ssl->config.noise_gate_dbfs     = gate;
    ssl->config.direction_frame_num = ssl_config->direction_frame_num;
    set_max_lag(ssl, (float)(ssl_config->temperature * 0.6 + 331.0));
    return ssl;
}

int IaaSsl_Get_Config(SSL_HANDLE handle, AudioSslConfig *ssl_config)
{
    struct ssl_object *ssl = handle;

    if (!ssl_config)
    {
        ALGO_ERR("[SSL]The ssl_config is null!");
        return -1;
    }
    if (check_handle(ssl))
        return -1;
    ssl_config->temperature     = ssl->config.temperature;
    ssl_config->noise_gate_dbfs = ssl->config.noise_gate_dbfs;
    return 0;
}

int IaaSsl_Run(SSL_HANDLE handle, short *microphone_input)
{
    struct ssl_object *ssl = handle;

    if (check_handle(ssl))
        return SSL_FAILED;
    if (!microphone_input)
    {
        ALGO_ERR("[SSL]The microphone_input is NULL");
#ifndef SIGMASTAR_BUGS
        return SSL_FAILED;
#endif
    }
    else
    {
        ssl_add_frame(ssl, microphone_input);
    }
    if (ssl->init.bf_mode == SSL_BF_DELAY)
        return ssl_compare_frames(ssl);
    ssl_find_lag(ssl);
    return 0;
}

int IaaSsl_Get_Direction(SSL_HANDLE handle)
{
    struct ssl_object *ssl = handle;

    if (check_handle(ssl))
        return SSL_FAILED;
    if (ssl->init.bf_mode == SSL_BF_DELAY)
    {
        ALGO_ERR("[SSL]The bf_mode is 1, You don't need to call IaaSsl_Get_Direction!");
        return SSL_FAILED;
    }
    return ssl_find_direction(ssl);
}

int IaaSsl_Free(SSL_HANDLE handle)
{
    struct ssl_object *ssl = handle;

    if (!ssl)
    {
        ALGO_ERR("[SSL]The handle is null!");
        return -1;
    }
    audio_fft_free(&ssl->fft);
    return 0;
}
