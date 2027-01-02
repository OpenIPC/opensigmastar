#ifndef _AUDIOPROCESS_H_
#define _AUDIOPROCESS_H_

typedef void *APC_HANDLE;

typedef enum
{
    IAA_APC_SAMPLE_RATE_8000 = 8000,
    IAA_APC_SAMPLE_RATE_16000 = 16000,
    IAA_APC_SAMPLE_RATE_48000 = 48000,
} IAA_APC_SAMPLE_RATE;

typedef enum
{
    AUDIO_HPF_FREQ_80,
    AUDIO_HPF_FREQ_120,
    AUDIO_HPF_FREQ_150,
    AUDIO_HPF_FREQ_BUTT,
} IAA_HPF_FREQ;

typedef enum
{
    NR_SPEED_LOW,
    NR_SPEED_MID,
    NR_SPEED_HIGH,
} NR_CONVERGE_SPEED;

typedef struct
{
    unsigned int anr_enable;
    unsigned int user_mode;
    unsigned int anr_intensity;
    unsigned int anr_smooth_level;
    NR_CONVERGE_SPEED anr_converge_speed;
} AudioAnrConfig;

typedef struct
{
    unsigned int anr_enable;
    unsigned int eq_enable;
    unsigned int dr_enable;
    unsigned int vad_enable;
    unsigned int agc_enable;
} AudioApcBufferConfig;

typedef struct
{
    unsigned int eq_enable;
    unsigned int user_mode;
    short int eq_gain_db[129];
} AudioEqConfig;

typedef struct
{
    unsigned int hpf_enable;
    unsigned int user_mode;
    IAA_HPF_FREQ cutoff_frequency;
} AudioHpfConfig;

typedef struct
{
    unsigned int vad_enable;
    unsigned int user_mode;
    int vad_threshold;
} AudioVadConfig;

typedef struct
{
    unsigned int dereverb_enable;
} AudioDereverbConfig;

typedef struct
{
    unsigned int point_number;
    unsigned int channel;
    IAA_APC_SAMPLE_RATE sample_rate;
} AudioProcessInit;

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
    AgcGainInfo gain_info;
    unsigned int drop_gain_max;
    unsigned int attack_time;
    unsigned int release_time;
    short int compression_ratio_input[5];
    short int compression_ratio_output[5];
    int target_level_db;
    int noise_gate_db;
    unsigned int noise_gate_attenuation_db;
} AudioAgcConfig;

#endif
