#ifndef _AUDIOAECPROCESS_H_
#define _AUDIOAECPROCESS_H_

#define AEC_API_VERSION {'1','5'}

typedef enum
{
    ALGO_AEC_RET_SUCCESS,
    ALGO_AEC_RET_INIT_ERROR = 0x10000401,
    ALGO_AEC_RET_INVALID_HANDLE,
    ALGO_AEC_RET_INVALID_SAMPLE_RATE,
    ALGO_AEC_RET_INVALID_POINT_NUMBER,
    ALGO_AEC_RET_INVALID_CHANNEL,
    ALGO_AEC_RET_INVALID_ENABLE,
    ALGO_AEC_RET_INVALID_SUP_BAND,
    ALGO_AEC_RET_INVALID_SUP_MODE,
    ALGO_AEC_RET_INVALID_COMFORT_NOISE,
    ALGO_AEC_RET_INVALID_DELAY_SAMPLE = 0x10000410,
    ALGO_AEC_RET_INVALID_RECURSIVE_RATIO,
    ALGO_AEC_RET_API_CONFLICT,
    ALGO_AEC_RET_INVALID_CALLING,
    ALGO_AEC_RET_INVALID_JSONFILE,
} ALGO_AEC_RET;

typedef enum
{
    IAA_AEC_SAMPLE_RATE_8000 = 8000,
    IAA_AEC_SAMPLE_RATE_16000 = 16000,
    IAA_AEC_SAMPLE_RATE_32000 = 32000,
    IAA_AEC_SAMPLE_RATE_48000 = 48000,
} IAA_AEC_SAMPLE_RATE;

typedef enum
{
    IAA_AEC_TRUE = 1,
    IAA_AEC_FALSE = 0,
} IAA_AEC_BOOL;

typedef struct
{
    unsigned int point_number;
    unsigned int nearend_channel;
    unsigned int farend_channel;
    IAA_AEC_SAMPLE_RATE sample_rate;
} AudioAecInit;

typedef struct
{
    IAA_AEC_BOOL comfort_noise_enable;
    short delay_sample;
    unsigned int suppression_mode_freq[6];
    unsigned int suppression_mode_intensity[7];
} AudioAecConfig;

typedef struct
{
    unsigned int recursive_ratio;
} AudioAecOption;

typedef void *AEC_HANDLE;

#ifdef __cplusplus
extern "C" {
#endif

unsigned int IaaAec_GetBufferSize(void);
AEC_HANDLE IaaAec_Init(char *working_buffer_address, AudioAecInit *aec_init);
ALGO_AEC_RET IaaAec_Config(AEC_HANDLE handle, AudioAecConfig *aec_config);
ALGO_AEC_RET IaaAec_GetConfig(AEC_HANDLE handle, AudioAecInit *aec_init, AudioAecConfig *aec_config);
AEC_HANDLE IaaAec_Reset(char *working_buffer_address, AudioAecInit *aec_init);
ALGO_AEC_RET IaaAec_Free(AEC_HANDLE handle);
ALGO_AEC_RET IaaAec_Run(AEC_HANDLE handle, short *pss_aduio_near_end, short *pss_aduio_far_end);
ALGO_AEC_RET IaaAec_ADF_Run(AEC_HANDLE handle, short *pss_aduio_near_end, short *pss_aduio_far_end);
ALGO_AEC_RET IaaAec_NLP_Run(AEC_HANDLE handle, short *pss_aduio_near_end);
ALGO_AEC_RET IaaAec_GetLibVersion(unsigned short *ver_year, unsigned short *ver_date, unsigned short *ver_time);
ALGO_AEC_RET IaaAec_SetRecursiveRatio(AEC_HANDLE handle, unsigned int recursive_ratio);
ALGO_AEC_RET IaaAec_GetAPIVersion(unsigned short *major, unsigned short *minor);
ALGO_AEC_RET IaaAec_SetHandleId(AEC_HANDLE handle, int id);
unsigned int IaaAec_GetJsonFileSize(char *jsonfile);
ALGO_AEC_RET IaaAec_InitReadFromJson(AudioAecInit *aec_init, char *jsonBuffer, char *jsonfile, unsigned int buffSize);
ALGO_AEC_RET IaaAec_ConfigReadFromJson(AudioAecConfig *aec_config, char *jsonBuffer, char *jsonfile,
                                       unsigned int buffSize);
ALGO_AEC_RET IaaAec_OptionReadFromJson(AudioAecOption *aec_option, char *jsonBuffer, char *jsonfile,
                                       unsigned int buffSize);

#ifdef __cplusplus
}
#endif

#endif
