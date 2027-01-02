#ifndef _AUDIOAEDPROCESS_H_
#define _AUDIOAEDPROCESS_H_

typedef enum
{
    AED_SEN_LOW,
    AED_SEN_MID,
    AED_SEN_HIGH,
} AedSensitivity;

typedef enum
{
    MI_BCRY_RET_SUCCESS,
    MI_BCRY_RET_INIT_ERROR = 268435969,
    MI_BCRY_RET_IC_CHECK_ERROR,
    MI_BCRY_RET_INVALID_HANDLE,
    MI_BCRY_RET_INVALID_SAMPLERATE,
} MI_AED_RET;

typedef struct
{
    unsigned int sample_rate;
    unsigned int channel;
    int enable_nr;
} AedParams;

typedef void *MI_AED_HANDLE;

#endif
