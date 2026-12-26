#ifndef __SGS_SED_API_H__
#define __SGS_SED_API_H__

#include "mi_ipu.h"
#include "mi_sys_datatype.h"

#define MAX_SED_STRLEN (256)
#define MAX_SED_EVENT_NUM (2)

typedef struct
{
    char ipu_firmware_path[MAX_SED_STRLEN];
    char model_path[MAX_SED_STRLEN];
    MI_BOOL create_device;
    MI_BOOL destroy_device;
    void *model_buffer;
    MI_U32 model_buffer_len;
} SedInit_t;

typedef struct
{
    MI_S32 frame_len;
} SedInputAttr_t;

typedef struct
{
    MI_S32 sample_rate;
    MI_S32 bit_width;
    void *buffer;
    MI_U32 buffer_len;
} SedInput_t;

typedef struct
{
    MI_S32 smooth_length;
    MI_FLOAT vad_threshold;
    MI_FLOAT event_threshold[MAX_SED_EVENT_NUM];
    MI_U32 min_trigger_times[MAX_SED_EVENT_NUM];
    MI_FLOAT lsd_threshold;
} SedParams_t;

typedef struct
{
    MI_BOOL is_valid;
    MI_S32 event_index;
    MI_FLOAT event_score;
} SedOutput_t;

typedef struct
{
    MI_BOOL is_large_sound;
    MI_FLOAT max_rms;
} SedLsdOutput_t;

#ifdef __cplusplus
extern "C" {
#endif

MI_S32 ALGO_SED_CreateHandle(void **handle);
MI_S32 ALGO_SED_InitHandle(void *handle, const SedInit_t *init_info);
MI_S32 ALGO_SED_SetParams(void *handle, const SedParams_t *params);
MI_S32 ALGO_SED_GetParams(void *handle, SedParams_t *params);
MI_S32 ALGO_SED_GetInputAttr(void *handle, SedInputAttr_t *input_attr);
MI_S32 ALGO_SED_Run(void *handle, const SedInput_t *input, SedOutput_t *output);
MI_S32 ALGO_SED_Lsd(void *handle, const SedInput_t *input, SedLsdOutput_t *output);
MI_S32 ALGO_SED_DeinitHandle(void *handle);
MI_S32 ALGO_SED_ReleaseHandle(void *handle);

#ifdef __cplusplus
}
#endif

#endif
