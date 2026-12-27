#ifndef AUDIOPROCESSMIX_H_
#define AUDIOPROCESSMIX_H_

#define MIX_API_VERSION {'2','3'}
#define MIX_MAX_CHN_NUM (8)

typedef enum
{
    ALGO_MIX_RET_SUCCESS,
    ALGO_MIX_RET_INVALID_LICENSE = 0x10000401,
    ALGO_MIX_RET_INVALID_HANDLE,
    ALGO_MIX_RET_INVALID_SAMPLERATE,
    ALGO_MIX_RET_INVALID_BITWIDTH,
    ALGO_MIX_RET_INVALID_FRAMELENGTH,
    ALGO_MIX_RET_INVALID_CHN_NUM,
    ALGO_MIX_RET_INVALID_CHN_GAIN,
    ALGO_MIX_RET_INVALID_STEPSIZE,
    ALGO_MIX_RET_INVALID_INPUT_POINTER,
    ALGO_MIX_RET_INIT_ERROR = 0x10000410,
    ALGO_MIX_RET_INVALID_CALLING,
    ALGO_MIX_RET_INVALID_INPUT_TYPE,
    ALGO_MIX_RET_INVALID_MODE,
    ALGO_MIX_RET_INVALID_JSONFILE,
} ALGO_MIX_RET;

typedef enum
{
    MIX_INPUT_MONO = 1,
    MIX_INPUT_STEREO,
} MIX_INPUT_TYPE;

typedef enum
{
    MIX_SAMPLE_TO_SAMPLE,
    MIX_FRAME_TO_FRAME,
    MIX_DIRECT_ADD,
} MIX_MODE;

typedef struct
{
    int sampleRate;
    int bitWidth;
    int frameLength;
    int inputNumber;
    MIX_INPUT_TYPE inputType;
} AudioMixInit_t;

typedef struct
{
    int stepSize;
    int chnGain[MIX_MAX_CHN_NUM];
    MIX_MODE mode;
} AudioMixConfig_t;

typedef void *MIX_HANDLE;

#ifdef __cplusplus
extern "C" {
#endif

unsigned int IaaMix_GetBufferSize(void);
MIX_HANDLE IaaMix_Init(char *workBufAddress, AudioMixInit_t *mixInit);
ALGO_MIX_RET IaaMix_SetConfig(MIX_HANDLE handle, AudioMixConfig_t *mixConfig);
ALGO_MIX_RET IaaMix_GetConfig(MIX_HANDLE handle, AudioMixConfig_t *mixConfig);
ALGO_MIX_RET IaaMix_Run(MIX_HANDLE handle, short *input, short *output);
ALGO_MIX_RET IaaMix_Free(MIX_HANDLE handle);
MIX_HANDLE IaaMix_Reset(char *workBufAddress, AudioMixInit_t *mixInit);
unsigned int IaaMix_GetJsonFileSize(char *jsonfile);
ALGO_MIX_RET IaaMix_InitReadFromJson(AudioMixInit_t *mixInit, char *jsonBuffer, char *jsonfile, unsigned int buffSize);
ALGO_MIX_RET IaaMix_ConfigReadFromJson(AudioMixConfig_t *mixConfig, char *jsonBuffer, char *jsonfile,
                                       unsigned int buffSize);

#ifdef __cplusplus
}
#endif

#endif
