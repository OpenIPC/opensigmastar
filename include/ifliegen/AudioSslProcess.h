#ifndef _AUDIOSSLPROCESS_H_
#define _AUDIOSSLPROCESS_H_

#define SSL_API_VERSION {'1','7'}

typedef struct
{
    unsigned int point_number;
    unsigned int sample_rate;
    float mic_distance;
    unsigned int bf_mode;
    int channel;
} AudioSslInit;

typedef struct
{
    unsigned int temperature;
    int noise_gate_dbfs;
    int direction_frame_num;
} AudioSslConfig;

typedef struct
{
    int shape;
    int mode;
    unsigned int angular_distance;
    unsigned int confidence;
    int gain;
    float array_pos[8];
} AudioSslOption;

typedef enum
{
    ALGO_SSL_RET_SUCCESS,
    ALGO_SSL_RET_INIT_ERROR = 0x10000101,
    ALGO_SSL_RET_INVALID_CONFIG,
    ALGO_SSL_RET_INVALID_HANDLE,
    ALGO_SSL_RET_INVALID_SAMPLERATE,
    ALGO_SSL_RET_INVALID_POINTNUMBER,
    ALGO_SSL_RET_INVALID_BFMODE,
    ALGO_SSL_RET_DELAY_SAMPLE_TOO_LARGE,
    ALGO_SSL_RET_INVALID_CALLING,
    ALGO_SSL_RET_API_CONFLICT,
    ALGO_SSL_RET_INVALID_CHANNEL = 0x10000110,
    ALGO_SSL_RET_INVALID_GEOMETRY_TYPE,
    ALGO_SSL_RET_INVALID_ARRAY_TYPE,
    ALGO_SSL_RET_BELOW_NOISE_GATE,
    ALGO_SSL_RET_RESULT_UNRELIABLE,
    ALGO_SSL_RET_INVALID_MODE,
    ALGO_SSL_RET_INVALID_CNN,
    ALGO_SSL_RET_INVALID_SETCALLBACK,
    ALGO_SSL_RET_FAILED,
    ALGO_SSL_RET_INVALID_GAIN,
    ALGO_SSL_RET_INVALID_JSONFILE = 0x10000120,
} ALGO_SSL_RET;

typedef void *SSL_HANDLE;

#ifdef __cplusplus
extern "C" {
#endif

unsigned int IaaSsl_GetBufferSize(void);
SSL_HANDLE IaaSsl_Init(char *working_buffer, AudioSslInit *ssl_init);
ALGO_SSL_RET IaaSsl_Config(SSL_HANDLE handle, AudioSslConfig *ssl_config);
ALGO_SSL_RET IaaSsl_Get_Config(SSL_HANDLE handle, AudioSslConfig *ssl_config);
ALGO_SSL_RET IaaSsl_Run(SSL_HANDLE handle, short *microphone_input, int *delay_sample);
ALGO_SSL_RET IaaSsl_Get_Direction(SSL_HANDLE handle, int *direction);
SSL_HANDLE IaaSsl_Reset(SSL_HANDLE working_buffer, AudioSslInit *ssl_init);
ALGO_SSL_RET IaaSsl_Free(SSL_HANDLE handle);
ALGO_SSL_RET IaaSsl_Set_Shape(SSL_HANDLE handle, int shape);
ALGO_SSL_RET IaaSsl_Cal_Params(SSL_HANDLE handle);
ALGO_SSL_RET IaaSsl_Reset_Mapping(SSL_HANDLE handle);
ALGO_SSL_RET IaaSsl_SetMode(SSL_HANDLE handle, int mode, unsigned int angular_distance, unsigned int confidence);
ALGO_SSL_RET IaaSsl_SetCallbackFunction(int (*log)(const char *, ...), int (*envSet)(char *, char *),
                                        int (*envGetString)(char *, char *, unsigned int), int (*envSave)(void),
                                        int (*readUuid)(unsigned long long *));
ALGO_SSL_RET IaaSsl_ApplyDigitalGain(SSL_HANDLE handle, short *microphone_input, int gain);
ALGO_SSL_RET IaaSsl_GetAPIVersion(unsigned short *major, unsigned short *minor);
ALGO_SSL_RET IaaSsl_SetArbitraryShape(SSL_HANDLE handle, float *array_pos);
unsigned int IaaSsl_GetJsonFileSize(char *jsonfile);
ALGO_SSL_RET IaaSsl_InitReadFromJson(AudioSslInit *ssl_init, char *jsonBuffer, char *jsonfile, unsigned int buffSize);
ALGO_SSL_RET IaaSsl_ConfigReadFromJson(AudioSslConfig *ssl_config, char *jsonBuffer, char *jsonfile,
                                       unsigned int buffSize);
ALGO_SSL_RET IaaSsl_OptionReadFromJson(AudioSslOption *ssl_option, char *jsonBuffer, char *jsonfile,
                                       unsigned int buffSize);
ALGO_SSL_RET IaaSsl_ReadJson(SSL_HANDLE handle, char *jsonBuffer, char *jsonfile, unsigned int buffSize);
ALGO_SSL_RET IaaSsl_SetHandleId(SSL_HANDLE handle, int id);

#ifdef __cplusplus
}
#endif

#endif
