#ifndef _SGS_KWS_API_H_
#define _SGS_KWS_API_H_

#include "mi_ipu.h"
#include "mi_sys_datatype.h"

#ifndef MAX_KWS_STRLEN
#define MAX_KWS_STRLEN 256
#endif
#ifndef MAX_KWS_NUM
#define MAX_KWS_NUM 16
#endif

typedef void *KWS_HANDLE;

typedef struct KwsInit_
{
    MI_U8 ipu_firmware_bin[MAX_KWS_STRLEN];
    MI_U8 kws_model_path[MAX_KWS_STRLEN];
    MI_U8 units_path[MAX_KWS_STRLEN];
    MI_U32 beam_size;
    MI_U32 variable_size;
    MI_BOOL create_device;
    MI_BOOL destroy_device;
} KwsInit_t;

typedef struct
{
    MI_FLOAT threshold[MAX_KWS_NUM];
    MI_BOOL strict[MAX_KWS_NUM];
    MI_U8 key_words[MAX_KWS_NUM][MAX_KWS_STRLEN];
    MI_U32 words_num;
} KwsParams_t;

typedef struct
{
    void *p_vir_addr;
    MI_S32 sample_rate;
    MI_S32 bit_width;
    MI_S32 channel;
    MI_U16 length;
} KwsInput_t;

typedef struct
{
    MI_FLOAT score;
    MI_U8 centence[MAX_KWS_STRLEN];
    MI_U32 id;
} KwsResult_t;

#ifdef __cplusplus
extern "C" {
#endif

MI_S32 ALGO_KWS_CreateHandle(KWS_HANDLE *handle);
MI_S32 ALGO_KWS_InitHandle(KWS_HANDLE handle, const KwsInit_t init_info);
MI_S32 ALGO_KWS_GetInputLength(KWS_HANDLE handle, MI_S32 *input_length);
MI_S32 ALGO_KWS_SetParams(KWS_HANDLE handle, const KwsParams_t *params);
MI_S32 ALGO_KWS_Run(KWS_HANDLE handle, KwsInput_t *srcData, KwsResult_t *results);
MI_S32 ALGO_KWS_DeInitHandle(KWS_HANDLE handle);
MI_S32 ALGO_KWS_ReleaseHandle(KWS_HANDLE handle);

#ifdef __cplusplus
}
#endif

#endif
