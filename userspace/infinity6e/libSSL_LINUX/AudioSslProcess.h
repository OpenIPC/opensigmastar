#ifndef AUDIOSSLPROCESS_H_
#define AUDIOSSLPROCESS_H_

#ifdef __cplusplus
extern "C"
{
#endif

typedef void *SSL_HANDLE;

typedef struct
{
    unsigned int point_number;
    unsigned int sample_rate;
    unsigned int mic_distance;
    unsigned int bf_mode;
} AudioSslInit;

typedef struct
{
    unsigned int temperature;
    int          noise_gate_dbfs;
    int          direction_frame_num;
} AudioSslConfig;

unsigned int IaaSsl_GetBufferSize(void);
SSL_HANDLE   IaaSsl_Init(char *working_buffer, AudioSslInit *ssl_init);
SSL_HANDLE   IaaSsl_Reset(SSL_HANDLE working_buffer, AudioSslInit *ssl_init);
SSL_HANDLE   IaaSsl_Config(SSL_HANDLE handle, AudioSslConfig *ssl_config);
int          IaaSsl_Get_Config(SSL_HANDLE handle, AudioSslConfig *ssl_config);
int          IaaSsl_Run(SSL_HANDLE handle, short *microphone_input);
int          IaaSsl_Get_Direction(SSL_HANDLE handle);
int          IaaSsl_Free(SSL_HANDLE handle);

#ifdef __cplusplus
}
#endif

#endif
