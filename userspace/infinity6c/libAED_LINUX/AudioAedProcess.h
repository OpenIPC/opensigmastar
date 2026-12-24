#ifndef __AUDIO_AED_PROCESS_H__
#define __AUDIO_AED_PROCESS_H__

#ifdef __cplusplus
extern "C"
{
#endif

#define AED_API_VERSION \
    {                   \
        '1', '1'        \
    }

typedef struct
{
    unsigned int point_number;
    unsigned int channel;
} AedProcessStruct;

typedef enum
{
    AED_SRATE_8K  = 8000,
    AED_SRATE_16K = 16000,
    AED_SRATE_32K = 32000,
    AED_SRATE_48K = 48000,
} AedSampleRate;

typedef enum
{
    AED_SEN_LOW,
    AED_SEN_MID,
    AED_SEN_HIGH,
} AedSensitivity;

typedef enum
{
    ALGO_AED_RET_SUCCESS             = 0,
    ALGO_AED_RET_INIT_ERROR          = 0x10000201,
    ALGO_AED_RET_INVALID_CONFIG      = 0x10000202,
    ALGO_AED_RET_INVALID_HANDLE      = 0x10000203,
    ALGO_AED_RET_INVALID_SAMPLERATE  = 0x10000204,
    ALGO_AED_RET_INVALID_POINTNUMBER = 0x10000205,
    ALGO_AED_RET_INVALID_CHANNEL     = 0x10000206,
    ALGO_AED_RET_INVALID_SENSITIVITY = 0x10000207,
    ALGO_AED_RET_INVALID_CALLING     = 0x10000208,
    ALGO_AED_RET_API_CONFLICT        = 0x10000209,
} ALGO_AED_RET;

typedef void *AedHandle;

unsigned int IaaAed_GetBufferSize(void);
AedHandle    IaaAed_Init(char *working_buf_ptr, AedProcessStruct *aed_struct);
ALGO_AED_RET IaaAed_Config(AedHandle handle);
ALGO_AED_RET IaaAed_Run(AedHandle handle, short *audio_io);
ALGO_AED_RET IaaAed_GetResult(AedHandle handle, int *aed_result);
ALGO_AED_RET IaaAed_SetSensitivity(AedHandle handle, AedSensitivity sensitivity);
ALGO_AED_RET IaaAed_SetSampleRate(AedHandle handle, AedSampleRate srate);
ALGO_AED_RET IaaAed_SetOperatingPoint(AedHandle handle, int operating_point);
ALGO_AED_RET IaaAed_SetVadThreshold(AedHandle handle, int threshold_db);
ALGO_AED_RET IaaAed_SetLsdThreshold(AedHandle handle, int threshold_db);
ALGO_AED_RET IaaAed_RunLsd(AedHandle handle, short *audio_input, int *lsd_db);
ALGO_AED_RET IaaAed_GetLsdResult(AedHandle handle, int *lsd_result);
ALGO_AED_RET IaaAed_Release(AedHandle handle);

#ifdef __cplusplus
}
#endif

#endif
