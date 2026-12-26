#ifndef _AUDIOBFPROCESS_H_
#define _AUDIOBFPROCESS_H_

#define BF_API_VERSION {'1','8'}

typedef struct
{
    unsigned int point_number;
    unsigned int sample_rate;
    float mic_distance;
    unsigned int channel;
} AudioBfInit;

typedef struct
{
    unsigned int temperature;
    int noise_gate_dbfs;
    int noise_estimation;
    float output_gain;
    int vad_enable;
    int diagonal_loading;
} AudioBfConfig;

typedef enum
{
    BF_WORKFLOW_AFTER_APC,
    BF_WORKFLOW_AFTER_BF,
    BF_WORKFLOW_AFTER_BF_AEC_APC,
    BF_WORKFLOW_AFTER_BF_AEC_AIWNR_APC,
} BF_WORKFLOW;

typedef enum
{
    BF_CALIBRATION_DISABLE,
    BF_CALIBRATION_ENABLE,
} BF_CALIBRATION;

typedef struct
{
    int shape;
    float direction;
    int is_dynamic;
    int mode;
    int intensity;
    BF_WORKFLOW bf_workflow;
    BF_CALIBRATION calibration_flag;
    float array_pos[8];
    int band[6];
    int dl_intensity[7];
} AudioBfOption;

typedef enum
{
    ALGO_BF_RET_SUCCESS,
    ALGO_BF_RET_INIT_ERROR = 0x10000301,
    ALGO_BF_RET_INVALID_CONFIG,
    ALGO_BF_RET_INVALID_HANDLE,
    ALGO_BF_RET_INVALID_NOISE_ESTIMATION,
    ALGO_BF_RET_INVALID_VAD_ENABLE,
    ALGO_BF_RET_INVALID_OUTPUT_GAIN,
    ALGO_BF_RET_INVALID_INPUT_POINTER,
    ALGO_BF_RET_INVALID_SAMPLERATE,
    ALGO_BF_RET_INVALID_POINTNUMBER,
    ALGO_BF_RET_INVALID_CHANNEL = 0x10000310,
    ALGO_BF_RET_INVALID_CALLING,
    ALGO_BF_RET_API_CONFLICT,
    ALGO_BF_RET_INVALID_GEOMETRY_TYPE,
    ALGO_BF_RET_INVALID_MIC_DISTANCE,
    ALGO_BF_RET_INVALLD_DYNAMIC_BAND,
    ALGO_BF_RET_INVALID_SETMODE,
    ALGO_BF_RET_INVALID_GETPOSITION,
    ALGO_BF_RET_INVALID_SETINTENSITY,
    ALGO_BF_RET_INVALID_SETCALLBACK,
    ALGO_BF_RET_INVALID_SETPFFLOW = 0x10000320,
    ALGO_BF_RET_INVALID_CALIBRATION,
    ALGO_BF_RET_INVALID_JSONFILE,
} ALGO_BF_RET;

typedef void *BF_HANDLE;

#ifdef __cplusplus
extern "C" {
#endif

unsigned int IaaBf_GetBufferSize(void);
BF_HANDLE IaaBf_Init(char *working_buffer, AudioBfInit *bf_init);
ALGO_BF_RET IaaBf_SetConfig(BF_HANDLE handle, AudioBfConfig *bf_config);
ALGO_BF_RET IaaBf_GetConfig(BF_HANDLE handle, AudioBfConfig *bf_config);
ALGO_BF_RET IaaBf_Run(BF_HANDLE handle, short *microphone_input, short *microphone_output, float *microphone_doa);
BF_HANDLE IaaBf_Reset(BF_HANDLE working_buffer, AudioBfInit *bf_init);
ALGO_BF_RET IaaBf_Free(BF_HANDLE handle);
ALGO_BF_RET IaaBf_SetShape(BF_HANDLE handle, int shape);
ALGO_BF_RET IaaBf_GetArrayPosition(BF_HANDLE handle, float *array_pos);
ALGO_BF_RET IaaBf_DynamicLoading(BF_HANDLE handle, int *band, int *dl_intensity, int is_dynamic);
ALGO_BF_RET IaaBf_SetMode(BF_HANDLE handle, float choose_doa, int mode);
ALGO_BF_RET IaaBf_SetAdaptiveIntensity(BF_HANDLE handle, int intensity);
ALGO_BF_RET IaaBf_SetArbitraryShape(BF_HANDLE handle, float *array_pos);
ALGO_BF_RET IaaBf_SetCallbackFunction(int (*log)(const char *, ...), int (*envSet)(char *, char *),
                                      int (*envGetString)(char *, char *, unsigned int), int (*envSave)(void),
                                      int (*readUuid)(unsigned long long *));
ALGO_BF_RET IaaBf_GetAPIVersion(unsigned short *major, unsigned short *minor);
ALGO_BF_RET IaaBf_SetPfFlow(BF_HANDLE handle, BF_WORKFLOW bf_workflow);
ALGO_BF_RET IaaBf_SetCalibration(BF_HANDLE handle, BF_CALIBRATION calibration_flag);
unsigned int IaaBf_GetJsonFileSize(char *jsonfile);
ALGO_BF_RET IaaBf_InitReadFromJson(AudioBfInit *bf_init, char *jsonBuffer, char *jsonfile, unsigned int buffSize);
ALGO_BF_RET IaaBf_ConfigReadFromJson(AudioBfConfig *bf_config, char *jsonBuffer, char *jsonfile, unsigned int buffSize);
ALGO_BF_RET IaaBf_OptionReadFromJson(AudioBfOption *bf_option, char *jsonBuffer, char *jsonfile, unsigned int buffSize);
ALGO_BF_RET IaaBf_ReadJson(BF_HANDLE handle, AudioBfOption *bf_option, char *jsonBuffer, char *jsonfile,
                           unsigned int buffSize);
ALGO_BF_RET IaaBf_SetHandleId(BF_HANDLE handle, int id);

#ifdef __cplusplus
}
#endif

#endif
