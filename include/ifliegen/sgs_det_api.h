#ifndef __SGS_DET_API_H__
#define __SGS_DET_API_H__

#include "mi_ipu.h"
#include "mi_sys_datatype.h"

#define MAX_DET_OBJECT 200
#define MAX_DET_STRLEN 256
#define MAX_DET_CLASSES 10

typedef struct
{
    MI_U32 width;
    MI_U32 height;
    MI_IPU_ELEMENT_FORMAT format;
} DetInputAttr_t;

typedef struct
{
    MI_U32 x;
    MI_U32 y;
    MI_U32 width;
    MI_U32 height;
    MI_U32 class_id;
    MI_FLOAT score;
    MI_U64 pts;
} DetBox_t;

typedef struct
{
    char ipu_firmware_path[MAX_DET_STRLEN];
    char model_path[MAX_DET_STRLEN];
    MI_BOOL create_device;
    MI_BOOL destroy_device;
    void *model_buffer;
    MI_U32 model_buffer_len;
} DetInit_t;

typedef struct
{
    void *p_vir_addr;
    MI_PHY phy_addr;
    MI_U32 buf_size;
    MI_U64 pts;
    MI_U16 width;
    MI_U16 height;
} DetInput_t;

typedef enum
{
    E_SCORE_DESCENDING,
    E_AREA_DESCENDING,
} DetSortType_e;

typedef struct
{
    MI_S32 class_indexs[MAX_DET_CLASSES];
    MI_S32 class_num;
    DetSortType_e sort_type;
} DetSortInput_t;

typedef struct
{
    MI_FLOAT conf_threshold;
    MI_S32 disp_width;
    MI_S32 disp_height;
    MI_BOOL ignore_static_objects;
    MI_FLOAT static_sensitive;
    MI_BOOL stable_bbox;
    MI_FLOAT stable_sensitive;
    MI_S32 ignore_frame_number;
    MI_BOOL strict_mode;
} DetParams_t;

#ifdef __cplusplus
extern "C" {
#endif

MI_S32 ALGO_DET_CreateHandle(void **handle);
MI_S32 ALGO_DET_InitHandle(void *handle, const DetInit_t *init_info);
MI_S32 ALGO_DET_SetParams(void *handle, const DetParams_t *params);
MI_S32 ALGO_DET_GetInputAttr(void *handle, DetInputAttr_t *det_input_attr);
MI_S32 ALGO_DET_Run(void *handle, const DetInput_t *algo_input, DetBox_t *boxes, MI_S32 *num_boxes);
MI_S32 ALGO_DET_SortResult(void *handle, const DetSortInput_t *sort_input, DetBox_t *bboxes, MI_S32 *num_bboxes);
MI_S32 ALGO_DET_DeinitHandle(void *handle);
MI_S32 ALGO_DET_ReleaseHandle(void *handle);

#ifdef __cplusplus
}
#endif

#endif
