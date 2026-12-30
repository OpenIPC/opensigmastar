#ifndef AUDIOPROCESS_H_
#define AUDIOPROCESS_H_

#include "AudioAgcProcess.h"
#include "AudioAnrProcess.h"
#include "AudioEqProcess.h"

#ifdef __cplusplus
extern "C"
{
#endif

#ifdef CHIP_IFORD
#define APC_API_VERSION {'2', '5'}
#else
#define APC_API_VERSION {'2', '3'}
#endif

typedef void *APC_HANDLE;
typedef void *APC_BF_HANDLE;

typedef enum
{
    ALGO_APC_RET_SUCCESS                       = 0,
    ALGO_APC_RET_INIT_ERROR                    = 0x10000501,
    ALGO_APC_RET_INVALID_HANDLE                = 0x10000502,
    ALGO_APC_RET_INVALID_SAMPLE_RATE           = 0x10000503,
    ALGO_APC_RET_INVALID_POINT_NUMBER          = 0x10000504,
    ALGO_APC_RET_INVALID_CHANNEL               = 0x10000505,
    ALGO_APC_ANR_RET_INVALID_ENABLE            = 0x10000506,
    ALGO_APC_ANR_RET_INVALID_MODE              = 0x10000507,
    ALGO_APC_ANR_RET_INVALID_INTENSITY         = 0x10000508,
    ALGO_APC_ANR_RET_INVALID_SMOOTH_LEVEL      = 0x10000509,
    ALGO_APC_ANR_RET_INVALID_CONVERGE_SPEED    = 0x10000510,
    ALGO_APC_ANR_RET_INVALID_FILTER_MODE       = 0x10000511,
    ALGO_APC_EQ_RET_INVALID_ENABLE             = 0x10000512,
    ALGO_APC_EQ_RET_INVALID_MODE               = 0x10000513,
    ALGO_APC_EQ_RET_INVALID_TABLE              = 0x10000514,
    ALGO_APC_HPF_RET_INVALID_ENABLE            = 0x10000515,
    ALGO_APC_HPF_RET_INVALID_MODE              = 0x10000516,
    ALGO_APC_HPF_RET_INVALID_TABLE             = 0x10000517,
    ALGO_APC_AGC_RET_INVALID_ENABLE            = 0x10000518,
    ALGO_APC_AGC_RET_INVALID_MODE              = 0x10000519,
    ALGO_APC_AGC_RET_INVALID_COMPRESSION_RATIO = 0x10000520,
    ALGO_APC_AGC_RET_INVALID_FREQUENCY_BAND    = 0x10000521,
    ALGO_APC_AGC_RET_INVALID_DROP_GAIN_MAX     = 0x10000522,
    ALGO_APC_AGC_RET_INVALID_GAIN_STEP         = 0x10000523,
    ALGO_APC_AGC_RET_INVALID_RELEASE_TIME      = 0x10000524,
    ALGO_APC_AGC_RET_INVALID_ATTACK_TIME       = 0x10000525,
    ALGO_APC_AGC_RET_INVALID_NOISE_GATE        = 0x10000526,
    ALGO_APC_AGC_RET_INVALID_NOISE_ATTENU      = 0x10000527,
    ALGO_APC_AGC_RET_INVALID_DROP_GAIN_LEVEL   = 0x10000528,
    ALGO_APC_AGC_RET_INVALID_GAIN_INFO         = 0x10000529,
    ALGO_APC_RET_API_CONFLICT                  = 0x10000530,
    ALGO_APC_RET_INVALID_CALLING               = 0x10000531,
    ALGO_APC_RET_FAILED                        = 0x10000532,
} ALGO_APC_RET;

typedef enum
{
    IAA_APC_SAMPLE_RATE_8000  = 8000,
    IAA_APC_SAMPLE_RATE_16000 = 16000,
    IAA_APC_SAMPLE_RATE_32000 = 32000,
    IAA_APC_SAMPLE_RATE_48000 = 48000,
} IAA_APC_SAMPLE_RATE;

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
    int   energy_dbfs;
    short point_number;
    int   channel_num;
} CngStruct;

typedef struct
{
    unsigned int        point_number;
    unsigned int        channel;
    IAA_APC_SAMPLE_RATE sample_rate;
} AudioProcessInit;

unsigned int IaaApc_GetBufferSize(AudioApcBufferConfig *apc_switch);
APC_HANDLE   IaaApc_Init(char *working_buffer_address, AudioProcessInit *audio_process_init,
                         AudioApcBufferConfig *apc_switch);
APC_HANDLE   IaaApc_Reset(char *working_buffer_address, AudioProcessInit *audio_process_init,
                          AudioApcBufferConfig *apc_switch);
ALGO_APC_RET IaaApc_Config(APC_HANDLE handle, AudioAnrConfig *anr_config, AudioEqConfig *eq_config,
                           AudioHpfConfig *hpf_config, AudioVadConfig *vad_config,
                           AudioDereverbConfig *dereverb_config, AudioAgcConfig *agc_config);
ALGO_APC_RET IaaApc_GetConfig(APC_HANDLE handle, AudioProcessInit *audio_process_init, AudioAnrConfig *anr_config,
                              AudioEqConfig *eq_config, AudioHpfConfig *hpf_config, AudioVadConfig *vad_config,
                              AudioDereverbConfig *dereverb_config, AudioAgcConfig *agc_config);
ALGO_APC_RET IaaApc_Run(APC_HANDLE handle, short *pss_audio_in);
ALGO_APC_RET IaaApc_Free(APC_HANDLE handle);
ALGO_APC_RET IaaApc_SetHandleId(APC_HANDLE handle, int id);
ALGO_APC_RET IaaApc_GetAPIVersion(unsigned short *major, unsigned short *minor);

ALGO_APC_RET IaaApc_GetVadOut(APC_HANDLE handle, int *speech_probability);
ALGO_APC_RET IaaApc_GetNrResult(APC_HANDLE handle, short *nr_audio_out);
ALGO_APC_RET IaaApc_GetNrEqResult(APC_HANDLE handle, short *nr_eq_audio_out);
ALGO_APC_RET IaaApc_NrEstimateReferAec(APC_HANDLE handle, short *aec_in);
ALGO_APC_RET IaaApc_InitialFilterEnable(APC_HANDLE handle, float gain);
ALGO_APC_RET IaaApc_EnhanceNNBFMode(APC_HANDLE handle, APC_BF_HANDLE handle2, int is_enable);
ALGO_APC_RET IaaApc_NrReadJson(APC_HANDLE handle, char *jsonBuffer, char *jsonfile, unsigned int buffSize);
ALGO_APC_RET IaaApc_GetJsonFileSize(char *jsonfile);

ALGO_APC_RET IaaApc_SetAgcFreqBand(APC_HANDLE handle, int *frequency_band);
ALGO_APC_RET IaaApc_SetLowFreqCompressionRatioCurve(APC_HANDLE handle, int *input, int *output);
ALGO_APC_RET IaaApc_SetMidFreqCompressionRatioCurve(APC_HANDLE handle, int *input, int *output);
ALGO_APC_RET IaaApc_SetHighFreqCompressionRatioCurve(APC_HANDLE handle, int *input, int *output);
ALGO_APC_RET IaaApc_SetCompressionRatioCurve(APC_HANDLE handle, short *input, short *output, int curve_len);

ALGO_APC_RET IaaApc_FilterDesign(APC_HANDLE handle, int filter_cnt, AudioFilterConfig *filter_config);
ALGO_APC_RET IaaApc_FilterApply(APC_HANDLE handle, short *pss_audio_in);
ALGO_APC_RET IaaApc_FilterFreqz(APC_HANDLE handle, float *frequency_response);

ALGO_APC_RET IaaApc_ApplyDigitalGain(APC_HANDLE handle, short *pss_audio_in, float gain_value);
ALGO_APC_RET IaaApc_EnableComfortNoise(APC_HANDLE handle, int enable, int dB);
ALGO_APC_RET IaaApc_ApplyComfortNoise(CngStruct cng_para, short *pss_audio_in);

#ifdef CHIP_IFORD
ALGO_APC_RET IaaApc_EnableAutoSmooth(APC_HANDLE handle, int enable);
ALGO_APC_RET IaaApc_SwitchReadFromJson(AudioApcBufferConfig *apc_switch, char *jsonBuffer, char *jsonfile,
                                       unsigned int buffSize);
ALGO_APC_RET IaaApc_InitReadFromJson(AudioProcessInit *audio_process_init, char *jsonBuffer, char *jsonfile,
                                     unsigned int buffSize);
ALGO_APC_RET IaaApc_ConfigReadFromJson(AudioAnrConfig *anr_config, AudioEqConfig *eq_config, AudioHpfConfig *hpf_config,
                                       AudioAgcConfig *agc_config, char *jsonBuffer, char *jsonfile,
                                       unsigned int buffSize);
ALGO_APC_RET IaaApc_SetAgcReadFromJson(int *freqBand, int *compressionRatioArrayLowInput,
                                       int *compressionRatioArrayLowOutput, int *compressionRatioArrayMidInput,
                                       int *compressionRatioArrayMidOutput, int *compressionRatioArrayHighInput,
                                       int *compressionRatioArrayHighOutput, char *jsonBuffer, char *jsonfile,
                                       unsigned int buffSize);
ALGO_APC_RET IaaApc_FilterDesignReadFromJson(APC_HANDLE handle, char *jsonBuffer, char *jsonfile,
                                             unsigned int buffSize);

ALGO_ANR_RET IaaAnr_InitReadFromJson(AudioAnrInit *anr_init, char *jsonBuffer, char *jsonfile, unsigned int buffSize);
ALGO_ANR_RET IaaAnr_ConfigReadFromJson(AudioAnrConfig *anr_config, char *jsonBuffer, char *jsonfile,
                                       unsigned int buffSize);
ALGO_ANR_RET IaaAnr_NrEstimateReferAec(ANR_HANDLE handle, short *aec_in);

unsigned int IaaEq_GetJsonFileSize(char *jsonfile);
ALGO_EQ_RET  IaaEq_InitReadFromJson(AudioEqInit *eq_init, char *jsonBuffer, char *jsonfile, unsigned int buffSize);
ALGO_EQ_RET  IaaEq_ConfigReadFromJson(AudioEqConfig *eq_config, AudioHpfConfig *hpf_config, char *jsonBuffer,
                                      char *jsonfile, unsigned int buffSize);
ALGO_EQ_RET  IaaEq_FilterDesignReadFromJson(EQ_HANDLE handle, char *jsonBuffer, char *jsonfile, unsigned int buffSize);

unsigned int IaaAgc_GetJsonFileSize(char *jsonfile);
ALGO_AGC_RET IaaAgc_InitReadFromJson(AudioAgcInit *agc_init, char *jsonBuffer, char *jsonfile, unsigned int buffSize);
ALGO_AGC_RET IaaAgc_ConfigReadFromJson(AudioAgcConfig *agc_config, char *jsonBuffer, char *jsonfile,
                                       unsigned int buffSize);
ALGO_AGC_RET IaaAgc_SetAgcReadFromJson(int *freqBand, int *compressionRatioArrayLowInput,
                                       int *compressionRatioArrayLowOutput, int *compressionRatioArrayMidInput,
                                       int *compressionRatioArrayMidOutput, int *compressionRatioArrayHighInput,
                                       int *compressionRatioArrayHighOutput, char *jsonBuffer, char *jsonfile,
                                       unsigned int buffSize);
#endif

#ifdef __cplusplus
}
#endif

#endif
