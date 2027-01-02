#ifndef AUDIOANRPROCESS_H_
#define AUDIOANRPROCESS_H_

#ifdef __cplusplus
extern "C"
{
#endif

#define ANR_API_VERSION {'1', '8'}

#define _NR_BAND_NUM 7

typedef void *ANR_HANDLE;
typedef void *ANR_BF_HANDLE;

typedef enum
{
    ALGO_ANR_RET_SUCCESS                = 0,
    ALGO_ANR_RET_INIT_ERROR             = 1,
    ALGO_ANR_RET_INVALID_HANDLE         = 2,
    ALGO_ANR_RET_INVALID_SAMPLE_RATE    = 3,
    ALGO_ANR_RET_INVALID_POINT_NUMBER   = 4,
    ALGO_ANR_RET_INVALID_CHANNEL        = 5,
    ALGO_ANR_RET_INVALID_ENABLE         = 6,
    ALGO_ANR_RET_INVALID_MODE           = 7,
    ALGO_ANR_RET_INVALID_INTENSITY      = 8,
    ALGO_ANR_RET_INVALID_SMOOTH_LEVEL   = 9,
    ALGO_ANR_RET_INVALID_CONVERGE_SPEED = 10,
    ALGO_ANR_RET_API_CONFLICT           = 11,
    ALGO_ANR_RET_INVALID_CALLING        = 12,
    ALGO_ANR_RET_INVALID_FILTER_MODE    = 13,
    ALGO_ANR_RET_FAILED                 = 14,
} ALGO_ANR_RET;

typedef enum
{
    IAA_ANR_SAMPLE_RATE_8000  = 8000,
    IAA_ANR_SAMPLE_RATE_16000 = 16000,
    IAA_ANR_SAMPLE_RATE_32000 = 32000,
    IAA_ANR_SAMPLE_RATE_48000 = 48000,
} IAA_ANR_SAMPLE_RATE;

typedef enum
{
    NR_SPEED_LOW,
    NR_SPEED_MID,
    NR_SPEED_HIGH,
} NR_CONVERGE_SPEED;

typedef struct
{
    unsigned int      anr_enable;
    unsigned int      user_mode;
    int               anr_intensity_band[_NR_BAND_NUM - 1];
    int               anr_intensity[_NR_BAND_NUM];
    unsigned int      anr_smooth_level;
    NR_CONVERGE_SPEED anr_converge_speed;
    int               anr_filter_mode;
} AudioAnrConfig;

typedef struct
{
    unsigned int        point_number;
    unsigned int        channel;
    IAA_ANR_SAMPLE_RATE sample_rate;
} AudioAnrInit;

unsigned int IaaAnr_GetBufferSize(void);
ANR_HANDLE   IaaAnr_Init(char *working_buffer_address, AudioAnrInit *anr_init);
ANR_HANDLE   IaaAnr_Reset(char *working_buffer_address, AudioAnrInit *anr_init);
ALGO_ANR_RET IaaAnr_Config(ANR_HANDLE handle, AudioAnrConfig *anr_config);
ALGO_ANR_RET IaaAnr_GetConfig(ANR_HANDLE handle, AudioAnrInit *anr_init, AudioAnrConfig *anr_config);
ALGO_ANR_RET IaaAnr_Run(ANR_HANDLE handle, short *pss_audio_in);
ALGO_ANR_RET IaaAnr_Free(ANR_HANDLE handle);
ALGO_ANR_RET IaaAnr_SetHandleId(ANR_HANDLE handle, int id);
ALGO_ANR_RET IaaAnr_EnhanceNNBFMode(ANR_HANDLE handle, ANR_BF_HANDLE handle2, int is_enable);
#ifdef CHIP_IFORD
ALGO_ANR_RET IaaAnr_EnableAutoSmooth(ANR_HANDLE handle, int enable);
#endif
ALGO_ANR_RET IaaAnr_EnableComfortNoise(ANR_HANDLE handle, int enable, int dB);
unsigned int IaaAnr_GetJsonFileSize(char *jsonfile);
ALGO_ANR_RET IaaAnr_ReadJson(ANR_HANDLE handle, char *jsonBuffer, char *jsonfile, unsigned int buffSize);

#ifdef __cplusplus
}
#endif

#endif
