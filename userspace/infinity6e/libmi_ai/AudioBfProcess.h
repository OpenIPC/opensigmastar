#ifndef _AUDIOBFPROCESS_H_
#define _AUDIOBFPROCESS_H_

typedef struct
{
    unsigned int point_number;
    unsigned int sample_rate;
    unsigned int mic_distance;
    unsigned int channel;
} AudioBfInit;

typedef struct
{
    unsigned int temperature;
    int noise_gate_dbfs;
    int noise_supression_mode;
    int noise_estimation;
    float output_gain;
} AudioBfConfig;

typedef void *BF_HANDLE;

#endif
