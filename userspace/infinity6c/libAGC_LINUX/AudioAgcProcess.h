#ifndef AUDIOAGCPROCESS_H_
#define AUDIOAGCPROCESS_H_

#ifdef __cplusplus
extern "C"
{
#endif

#define AGC_API_VERSION {'1', '8'}

#define _AGC_CR_NUM        7
#define _AGC_FREQ_BAND_NUM 3

typedef void *AGC_HANDLE;

typedef enum
{
    ALGO_AGC_RET_SUCCESS                   = 0,
    ALGO_AGC_RET_INIT_ERROR                = 1,
    ALGO_AGC_RET_INVALID_HANDLE            = 2,
    ALGO_AGC_RET_INVALID_SAMPLE_RATE       = 3,
    ALGO_AGC_RET_INVALID_POINT_NUMBER      = 4,
    ALGO_AGC_RET_INVALID_CHANNEL           = 5,
    ALGO_AGC_RET_INVALID_ENABLE            = 6,
    ALGO_AGC_RET_INVALID_MODE              = 7,
    ALGO_AGC_RET_INVALID_COMPRESSION_RATIO = 8,
    ALGO_AGC_RET_INVALID_DROP_GAIN_MAX     = 9,
    ALGO_AGC_RET_INVALID_GAIN_STEP         = 10,
    ALGO_AGC_RET_INVALID_RELEASE_TIME      = 11,
    ALGO_AGC_RET_INVALID_ATTACK_TIME       = 12,
    ALGO_AGC_RET_INVALID_NOISE_GATE        = 13,
    ALGO_AGC_RET_INVALID_NOISE_ATTENU      = 14,
    ALGO_AGC_RET_INVALID_DROP_GAIN_LEVEL   = 15,
    ALGO_AGC_RET_INVALID_GAIN_INFO         = 16,
    ALGO_AGC_RET_API_CONFLICT              = 17,
    ALGO_AGC_RET_INVALID_CALLING           = 18,
    ALGO_AGC_RET_FAILED                    = 19,
} ALGO_AGC_RET;

typedef enum
{
    IAA_AGC_SAMPLE_RATE_8000  = 8000,
    IAA_AGC_SAMPLE_RATE_16000 = 16000,
    IAA_AGC_SAMPLE_RATE_32000 = 32000,
    IAA_AGC_SAMPLE_RATE_48000 = 48000,
} IAA_AGC_SAMPLE_RATE;

typedef struct
{
    int gain_max;
    int gain_min;
    int gain_init;
} AgcGainInfo;

typedef struct
{
    unsigned int agc_enable;
    unsigned int user_mode;
    AgcGainInfo  gain_info;
    unsigned int drop_gain_max;
    unsigned int attack_time;
    unsigned int release_time;
    short        compression_ratio_input[_AGC_CR_NUM];
    short        compression_ratio_output[_AGC_CR_NUM];
    int          drop_gain_threshold;
    int          noise_gate_db;
    unsigned int noise_gate_attenuation_db;
    unsigned int gain_step;
} AudioAgcConfig;

typedef struct
{
    unsigned int        point_number;
    unsigned int        channel;
    IAA_AGC_SAMPLE_RATE sample_rate;
} AudioAgcInit;

unsigned int IaaAgc_GetBufferSize(void);
AGC_HANDLE   IaaAgc_Init(char *working_buffer_address, AudioAgcInit *agc_init);
ALGO_AGC_RET IaaAgc_Config(AGC_HANDLE handle, AudioAgcConfig *agc_config);
ALGO_AGC_RET IaaAgc_Run(AGC_HANDLE handle, short *pss_audio_in);
ALGO_AGC_RET IaaAgc_Free(AGC_HANDLE handle);
AGC_HANDLE   IaaAgc_Reset(char *working_buffer_address, AudioAgcInit *agc_init);
ALGO_AGC_RET IaaAgc_GetConfig(AGC_HANDLE handle, AudioAgcInit *agc_init, AudioAgcConfig *agc_config);
ALGO_AGC_RET IaaAgc_SetAgcFreqBand(AGC_HANDLE handle, int *frequency_band);
ALGO_AGC_RET IaaAgc_SetLowFreqCompressionRatioCurve(AGC_HANDLE handle, int *input, int *output);
ALGO_AGC_RET IaaAgc_SetMidFreqCompressionRatioCurve(AGC_HANDLE handle, int *input, int *output);
ALGO_AGC_RET IaaAgc_SetHighFreqCompressionRatioCurve(AGC_HANDLE handle, int *input, int *output);
ALGO_AGC_RET IaaAgc_SetCompressionRatioCurve(AGC_HANDLE handle, short *input, short *output, int curve_len);
ALGO_AGC_RET IaaAgc_SetHandleId(AGC_HANDLE handle, int id);
ALGO_AGC_RET IaaAgc_EnableComfortNoise(AGC_HANDLE handle, int enable, int db);

#ifdef __cplusplus
}
#endif

#endif
