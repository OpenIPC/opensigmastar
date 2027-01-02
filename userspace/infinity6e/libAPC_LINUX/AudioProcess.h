#ifndef _AUDIOPROCESS_H_
#define _AUDIOPROCESS_H_

typedef void *APC_HANDLE;
typedef void *ANR_HANDLE;
typedef void *EQ_HANDLE;
typedef void *AGC_HANDLE;

typedef enum
{
    IAA_APC_SAMPLE_RATE_8000  = 8000,
    IAA_APC_SAMPLE_RATE_16000 = 16000,
    IAA_APC_SAMPLE_RATE_48000 = 48000,
} IAA_APC_SAMPLE_RATE;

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
    NR_SPEED_LOW,
    NR_SPEED_MID,
    NR_SPEED_HIGH,
} NR_CONVERGE_SPEED;

typedef struct
{
    unsigned int      anr_enable;
    unsigned int      user_mode;
    unsigned int      anr_intensity;
    unsigned int      anr_smooth_level;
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
    short int    eq_gain_db[129];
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
    int          vad_threshold;
} AudioVadConfig;

typedef struct
{
    unsigned int dereverb_enable;
} AudioDereverbConfig;

typedef struct
{
    unsigned int        point_number;
    unsigned int        channel;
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
    AgcGainInfo  gain_info;
    unsigned int drop_gain_max;
    unsigned int attack_time;
    unsigned int release_time;
    short int    compression_ratio_input[5];
    short int    compression_ratio_output[5];
    int          target_level_db;
    int          noise_gate_db;
    unsigned int noise_gate_attenuation_db;
} AudioAgcConfig;

typedef AudioProcessInit AudioAnrInit;
typedef AudioProcessInit AudioEqInit;
typedef AudioProcessInit AudioAgcInit;

unsigned int IaaApc_GetBufferSize(AudioApcBufferConfig *enable);
APC_HANDLE   IaaApc_Init(char *working_buffer, AudioProcessInit *init, AudioApcBufferConfig *enable);
APC_HANDLE   IaaApc_Reset(char *working_buffer, AudioProcessInit *init, AudioApcBufferConfig *enable);
int          IaaApc_GetConfig(APC_HANDLE handle, AudioProcessInit *init, AudioAnrConfig *anr, AudioEqConfig *eq,
                              AudioHpfConfig *hpf, AudioVadConfig *vad, AudioDereverbConfig *dereverb,
                              AudioAgcConfig *agc);
int          IaaApc_Config(APC_HANDLE handle, AudioAnrConfig *anr, AudioEqConfig *eq, AudioHpfConfig *hpf,
                           AudioVadConfig *vad, AudioDereverbConfig *dereverb, AudioAgcConfig *agc);
int          IaaApc_Run(APC_HANDLE handle, short *samples);
void         IaaApc_Free(APC_HANDLE handle);
int          IaaApc_GetNrResult(APC_HANDLE handle, short *samples);
int          IaaApc_GetNrEqResult(APC_HANDLE handle, short *samples);
int          IaaApc_InitialFilterEnable(APC_HANDLE handle, int enable);
int          IaaApc_GetVadOut(APC_HANDLE handle);
void         IaaApc_GetLibVersion(unsigned short *year, unsigned short *date, unsigned short *time);

unsigned int IaaAnr_GetBufferSize(void);
ANR_HANDLE   IaaAnr_Init(char *working_buffer, AudioAnrInit *init);
ANR_HANDLE   IaaAnr_Reset(char *working_buffer, AudioAnrInit *init);
int          IaaAnr_Config(ANR_HANDLE handle, AudioAnrConfig *anr);
int          IaaAnr_GetConfig(ANR_HANDLE handle, AudioAnrInit *init, AudioAnrConfig *anr);
int          IaaAnr_Run(ANR_HANDLE handle, short *samples);
void         IaaAnr_Free(ANR_HANDLE handle);

unsigned int IaaEq_GetBufferSize(void);
EQ_HANDLE    IaaEq_Init(char *working_buffer, AudioEqInit *init);
EQ_HANDLE    IaaEq_Reset(char *working_buffer, AudioEqInit *init);
int          IaaEq_Config(EQ_HANDLE handle, AudioHpfConfig *hpf, AudioEqConfig *eq);
int          IaaEq_GetConfig(EQ_HANDLE handle, AudioEqInit *init, AudioHpfConfig *hpf, AudioEqConfig *eq);
int          IaaEq_Run(EQ_HANDLE handle, short *samples);
void         IaaEq_Free(EQ_HANDLE handle);

unsigned int IaaAgc_GetBufferSize(void);
AGC_HANDLE   IaaAgc_Init(char *working_buffer, AudioAgcInit *init);
AGC_HANDLE   IaaAgc_Reset(char *working_buffer, AudioAgcInit *init);
int          IaaAgc_Config(AGC_HANDLE handle, AudioAgcConfig *agc);
int          IaaAgc_GetConfig(AGC_HANDLE handle, AudioAgcInit *init, AudioAgcConfig *agc);
int          IaaAgc_Run(AGC_HANDLE handle, short *samples);
void         IaaAgc_Free(AGC_HANDLE handle);

#endif
