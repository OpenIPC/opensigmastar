#ifndef AUDIOEQPROCESS_H_
#define AUDIOEQPROCESS_H_

#ifdef __cplusplus
extern "C"
{
#endif

#define EQ_API_VERSION {'1', '6'}

#define _EQ_BAND_NUM 129

typedef void *EQ_HANDLE;

typedef enum
{
    ALGO_EQ_RET_SUCCESS              = 0,
    ALGO_EQ_RET_INIT_ERROR           = 1,
    ALGO_EQ_RET_INVALID_HANDLE       = 2,
    ALGO_EQ_RET_INVALID_SAMPLE_RATE  = 3,
    ALGO_EQ_RET_INVALID_POINT_NUMBER = 4,
    ALGO_EQ_RET_INVALID_CHANNEL      = 5,
    ALGO_EQ_RET_INVALID_ENABLE       = 6,
    ALGO_EQ_RET_INVALID_MODE         = 7,
    ALGO_EQ_RET_INVALID_TABLE        = 8,
    ALGO_HPF_RET_INVALID_ENABLE      = 9,
    ALGO_HPF_RET_INVALID_MODE        = 10,
    ALGO_HPF_RET_INVALID_TABLE       = 11,
    ALGO_EQ_RET_API_CONFLICT         = 12,
    ALGO_EQ_RET_INVALID_CALLING      = 13,
    ALGO_EQ_RET_FAILED               = 14,
} ALGO_EQ_RET;

typedef enum
{
    IAA_EQ_SAMPLE_RATE_8000  = 8000,
    IAA_EQ_SAMPLE_RATE_16000 = 16000,
    IAA_EQ_SAMPLE_RATE_32000 = 32000,
    IAA_EQ_SAMPLE_RATE_48000 = 48000,
} IAA_EQ_SAMPLE_RATE;

typedef enum
{
    AUDIO_HPF_FREQ_80,
    AUDIO_HPF_FREQ_120,
    AUDIO_HPF_FREQ_150,
    AUDIO_HPF_FREQ_500,
    AUDIO_HPF_FREQ_BUTT,
} IAA_HPF_FREQ;

typedef enum
{
    EQ_NOTCH_FILTER,
    EQ_HIGH_PASS_FILTER,
    EQ_LOW_PASS_FILTER,
} EQ_FILTER_TYPE;

typedef struct
{
    unsigned int eq_enable;
    unsigned int user_mode;
    short        eq_gain_db[_EQ_BAND_NUM];
} AudioEqConfig;

typedef struct
{
    unsigned int hpf_enable;
    unsigned int user_mode;
    IAA_HPF_FREQ cutoff_frequency;
} AudioHpfConfig;

typedef struct
{
    EQ_FILTER_TYPE type;
    int            f0;
    int            q_factor;
    int            gain;
} AudioFilterConfig;

typedef struct
{
    unsigned int       point_number;
    unsigned int       channel;
    IAA_EQ_SAMPLE_RATE sample_rate;
} AudioEqInit;

unsigned int IaaEq_GetBufferSize(void);
EQ_HANDLE    IaaEq_Init(char *working_buffer_address, AudioEqInit *eq_init);
EQ_HANDLE    IaaEq_Reset(char *working_buffer_address, AudioEqInit *eq_init);
ALGO_EQ_RET  IaaEq_Config(EQ_HANDLE handle, AudioHpfConfig *hpf_config, AudioEqConfig *eq_config);
ALGO_EQ_RET  IaaEq_GetConfig(EQ_HANDLE handle, AudioEqInit *eq_init, AudioHpfConfig *hpf_config,
                             AudioEqConfig *eq_config);
ALGO_EQ_RET  IaaEq_Run(EQ_HANDLE handle, short *pss_audio_in);
ALGO_EQ_RET  IaaEq_Free(EQ_HANDLE handle);
ALGO_EQ_RET  IaaEq_FilterDesign(EQ_HANDLE handle, int filter_cnt, AudioFilterConfig *filter_config);
ALGO_EQ_RET  IaaEq_FilterApply(EQ_HANDLE handle, short *pss_audio_in);
ALGO_EQ_RET  IaaEq_FilterFreqz(EQ_HANDLE handle, float *frequency_response);
ALGO_EQ_RET  IaaEq_SetHandleId(EQ_HANDLE handle, int id);
ALGO_EQ_RET  IaaEq_EnableComfortNoise(EQ_HANDLE handle, int enable, int dB);

#ifdef __cplusplus
}
#endif

#endif
