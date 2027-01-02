#ifndef _AUDIOBFPROCESS_H_
#define _AUDIOBFPROCESS_H_

#ifdef __cplusplus
extern "C"
{
#endif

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
    int          noise_gate_dbfs;
    int          noise_supression_mode;
    int          noise_estimation;
    float        output_gain;
} AudioBfConfig;

typedef void *BF_HANDLE;

unsigned int IaaBf_GetBufferSize(void);
BF_HANDLE    IaaBf_Init(char *working_buffer, AudioBfInit *bf_init);
BF_HANDLE    IaaBf_Reset(BF_HANDLE working_buffer, AudioBfInit *bf_init);
BF_HANDLE    IaaBf_Config(BF_HANDLE handle, AudioBfConfig *bf_config);
int          IaaBf_Get_Config(BF_HANDLE handle, AudioBfConfig *bf_config);
int          IaaBf_Run(BF_HANDLE handle, short *microphone_input, int *steering_angle);
int          IaaBf_Free(BF_HANDLE handle);

#ifdef __cplusplus
}
#endif

#endif
