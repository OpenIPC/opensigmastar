#ifndef AUDIODHPROCESS_H_
#define AUDIODHPROCESS_H_

#define DH_API_VERSION {'1','3'}

typedef void *DH_HANDLE;

typedef enum
{
    IAA_DH_SAMPLE_RATE_8000 = 8000,
    IAA_DH_SAMPLE_RATE_16000 = 16000,
    IAA_DH_SAMPLE_RATE_48000 = 48000,
} IAA_DH_SAMPLE_RATE;

typedef struct
{
    unsigned int dh_enable;
    unsigned int lower_freq;
    int PTPR_thres;
    int PAPR_thres;
    int PHPR_thres;
    int suppression_thres;
    int supbins;
    int excess_supbins_time;
    int within_supbins_time;
} AudioDhConfig;

typedef struct
{
    unsigned int point_number;
    unsigned int channel;
    IAA_DH_SAMPLE_RATE sample_rate;
} AudioDhInit;

typedef enum
{
    ALGO_DH_RET_SUCCESS,
    ALGO_DH_RET_INVALID_CONFIG = 0x10000701,
    ALGO_DH_RET_INVALID_HANDLE,
    ALGO_DH_RET_INVALID_SAMPLERATE,
    ALGO_DH_RET_INVALID_POINTNUMBER,
    ALGO_DH_RET_INVALID_CHANNEL,
    ALGO_DH_RET_INVALID_ENABLE,
    ALGO_DH_RET_INVALID_LOWERFREQ,
    ALGO_DH_RET_INVALID_PTPR,
    ALGO_DH_RET_INVALID_PAPR,
    ALGO_DH_RET_INVALID_PHPR = 0x10000710,
    ALGO_DH_RET_INVALID_SUPTHRESHLOD,
    ALGO_DH_RET_INVALID_SUPBINS,
    ALGO_DH_RET_INVALID_EXCESS_SUPBINS_TIME,
    ALGO_DH_RET_INVALID_WITHIN_SUPBINS_TIME,
    ALGO_DH_RET_INVALID_CALLING,
    ALGO_DH_RET_API_CONFLICT,
    ALGO_DH_RET_FAILED,
} ALGO_DH_RET;

#ifdef __cplusplus
extern "C" {
#endif

unsigned int IaaDh_GetBufferSize(void);
DH_HANDLE IaaDh_Init(char *working_buffer_address, AudioDhInit *dh_init);
ALGO_DH_RET IaaDh_Config(DH_HANDLE handle, AudioDhConfig *dh_config);
ALGO_DH_RET IaaDh_SetLatency(DH_HANDLE handle, int latency_ms);
ALGO_DH_RET IaaDh_Run(DH_HANDLE handle, unsigned char *lower_vol, short *pss_audio_in);
ALGO_DH_RET IaaDh_Free(DH_HANDLE handle);
DH_HANDLE IaaDh_Reset(char *working_buffer_address, AudioDhInit *dh_init);
ALGO_DH_RET IaaDh_GetConfig(DH_HANDLE handle, AudioDhInit *dh_init, AudioDhConfig *dh_config);
ALGO_DH_RET IaaDh_GetAPIVersion(unsigned short *major, unsigned short *minor);
unsigned int IaaDh_GetJsonFileSize(char *jsonfile);
ALGO_DH_RET IaaDh_InitReadFromJson(AudioDhInit *dh_init, char *jsonBuffer, char *jsonfile, unsigned int buffSize);
ALGO_DH_RET IaaDh_ConfigReadFromJson(AudioDhConfig *dh_config, char *jsonBuffer, char *jsonfile, unsigned int buffSize);
ALGO_DH_RET IaaDh_SetHandleId(DH_HANDLE handle, int id);

#ifdef __cplusplus
}
#endif

#endif
