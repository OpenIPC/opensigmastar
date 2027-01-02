#ifndef _AUDIOAECPROCESS_H_
#define _AUDIOAECPROCESS_H_

typedef enum
{
    IAA_AEC_SAMPLE_RATE_8000 = 8000,
    IAA_AEC_SAMPLE_RATE_16000 = 16000,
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
    short int delay_sample;
    unsigned int suppression_mode_freq[6];
    unsigned int suppression_mode_intensity[7];
} AudioAecConfig;

typedef void *AEC_HANDLE;

#endif
