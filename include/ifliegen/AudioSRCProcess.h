#ifndef AUDIOSRCPROCESS_H_
#define AUDIOSRCPROCESS_H_

#define SRC_API_VERSION {'1','3'}

typedef enum
{
    ALGO_SRC_RET_SUCCESS,
    ALGO_SRC_RET_INIT_ERROR = 0x10000601,
    ALGO_SRC_RET_INVALID_MODE,
    ALGO_SRC_RET_INVALID_HANDLE,
    ALGO_SRC_RET_INVALID_CHANNEL,
    ALGO_SRC_RET_INVALID_POINT_NUMBER,
    ALGO_SRC_RET_INVALID_SAMPLE_RATE,
    ALGO_SRC_RET_API_CONFLICT,
    ALGO_SRC_RET_INVALID_CALLING,
    ALGO_SRC_RET_INVALID_JSONFILE,
    ALGO_SRC_RET_FAILED = 0x10000610,
} ALGO_SRC_RET;

typedef enum
{
    SRC_8k_to_16k,
    SRC_8k_to_32k,
    SRC_8k_to_48k,
    SRC_16k_to_8k,
    SRC_16k_to_32k,
    SRC_16k_to_48k,
    SRC_32k_to_8k,
    SRC_32k_to_16k,
    SRC_32k_to_48k,
    SRC_48k_to_8k,
    SRC_48k_to_16k,
    SRC_48k_to_32k,
    SRC_24k_to_8k,
    SRC_24k_to_16k,
    SRC_24k_to_32k,
    SRC_24k_to_48k,
    SRC_8k_to_24k,
    SRC_16k_to_24k,
    SRC_32k_to_24k,
    SRC_48k_to_24k,
} SrcConversionMode;

typedef enum
{
    SRATE_8K = 8,
    SRATE_16K = 16,
    SRATE_32K = 32,
    SRATE_48K = 48,
    SRATE_24K = 24,
} SrcInSrate;

typedef enum
{
    ORDER_LOW,
    ORDER_HIGH,
} SrcFilterOrder;

typedef void *SRC_HANDLE;

typedef struct
{
    SrcInSrate WaveIn_srate;
    SrcConversionMode mode;
    SrcFilterOrder order;
    unsigned int channel;
    unsigned int point_number;
} SRCStructProcess;

#ifdef __cplusplus
extern "C" {
#endif

unsigned int IaaSrc_GetBufferSize(SrcConversionMode mode);
SRC_HANDLE IaaSrc_Init(char *workingBufferAddress, SRCStructProcess *src_struct);
ALGO_SRC_RET IaaSrc_Run(SRC_HANDLE handle, short *audio_input, short *src_output, int *output_size);
ALGO_SRC_RET IaaSrc_Release(SRC_HANDLE handle);
unsigned int IaaSrc_GetJsonFileSize(char *jsonfile);
ALGO_SRC_RET IaaSrc_StructReadFromJson(SRCStructProcess *src_struct, char *jsonBuffer, char *jsonfile,
                                       unsigned int buffSize);

#ifdef __cplusplus
}
#endif

#endif
