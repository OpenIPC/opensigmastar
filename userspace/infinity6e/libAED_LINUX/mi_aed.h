#ifndef __MI_AED_H__
#define __MI_AED_H__

typedef enum
{
    MI_AED_RET_SUCCESS            = 0,
    MI_AED_RET_INIT_ERROR         = 0x10000201,
    MI_AED_RET_IC_CHECK_ERROR     = 0x10000202,
    MI_AED_RET_INVALID_HANDLE     = 0x10000203,
    MI_AED_RET_INVALID_SAMPLERATE = 0x10000204,
} MI_AED_RET;

typedef struct
{
    unsigned int sample_rate;
    unsigned int channel;
    int          enable_nr;
} AedParams;

typedef void *MI_AED_HANDLE;

#pragma GCC visibility push(default)

MI_AED_HANDLE MI_AED_Init(AedParams *aed_params, int *point_number);
MI_AED_RET    MI_AED_Uninit(MI_AED_HANDLE handle);
MI_AED_RET    MI_AED_Run(MI_AED_HANDLE handle, short *audio_input);
MI_AED_RET    MI_AED_GetResult(MI_AED_HANDLE handle);
MI_AED_RET    MI_AED_SetSensitivity(MI_AED_HANDLE handle, AedSensitivity sensitivity);
MI_AED_RET    MI_AED_SetOperatingPoint(MI_AED_HANDLE handle, int operating_point);
MI_AED_RET    MI_AED_SetVadThreshold(MI_AED_HANDLE handle, int threshold_db);
MI_AED_RET    MI_AED_RunLsd(MI_AED_HANDLE handle, short *audio_input, int agc_gain);
MI_AED_RET    MI_AED_SetLsdThreshold(MI_AED_HANDLE handle, int threshold_db);
MI_AED_RET    MI_AED_GetLsdResult(MI_AED_HANDLE handle);
#ifndef AED_LSD_BLOCKS
int IaaAed_RunLsd(MI_AED_HANDLE handle, short *audio_input);
#endif

#pragma GCC visibility pop

#endif
