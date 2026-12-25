#ifndef AUDIOVADPROCESS_H_
#define AUDIOVADPROCESS_H_

#ifdef __cplusplus
extern "C"
{
#endif

typedef void *VAD_HANDLE;

typedef enum
{
    IAA_VAD_SAMPLE_RATE_8000  = 8000,
    IAA_VAD_SAMPLE_RATE_16000 = 16000,
    IAA_VAD_SAMPLE_RATE_48000 = 48000,
} IAA_VAD_SAMPLE_RATE;

typedef enum
{
    VAD_SEN_LOW,
    VAD_SEN_MID,
    VAD_SEN_HIGH,
} VadSensitivity;

typedef struct
{
    unsigned int        point_number;
    unsigned int        channel;
    IAA_VAD_SAMPLE_RATE sample_rate;
} VadInit;

typedef struct
{
    unsigned int   vote_frame;
    VadSensitivity sensitivity;
} VadConfig;

unsigned int IaaVad_GetBufferSize(void);
VAD_HANDLE   IaaVad_Init(char *const working_buffer_address, VadInit *vad_init);
int          IaaVad_Config(VAD_HANDLE handle, VadConfig *vad_config);
int          IaaVad_SetMode(VAD_HANDLE handle, int mode);
int          IaaVad_Run(VAD_HANDLE handle, short *pss_audio_in);
int          IaaVad_Free(VAD_HANDLE handle);

#ifdef __cplusplus
}
#endif

#endif
