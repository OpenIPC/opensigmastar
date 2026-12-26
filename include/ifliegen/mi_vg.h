#ifndef MI_VG_H_
#define MI_VG_H_

#include <stdint.h>

#define VG_MAJOR_VERSION 2
#define VG_SUB_VERSION 3
#define MACRO_TO_STR(macro) #macro
#define VG_VERSION_STR(major, sub) \
    ((sub) >= 100 ? "mi_vg_version_" MACRO_TO_STR(major) "." MACRO_TO_STR(sub) \
     : (sub) >= 10 ? "mi_vg_version_" MACRO_TO_STR(major) ".0" MACRO_TO_STR(sub) \
                   : "mi_vg_version_" MACRO_TO_STR(major) ".00" MACRO_TO_STR(sub))
#define MI_VG_API_VERSION VG_VERSION_STR(VG_MAJOR_VERSION, VG_SUB_VERSION)
#define MAX_NUMBER 10

typedef enum _MI_VG_RET_E
{
    MI_VG_RET_SUCCESS,
    MI_VG_RET_INIT_ERROR = 0x10000301,
    MI_VG_RET_IC_CHECK_ERROR,
    MI_VG_RET_INVALID_USER_INFO_POINTER,
    MI_VG_RET_INVALID_FUNCTION_STATE,
    MI_VG_RET_INVALID_OBJECT_THRESHOLD,
    MI_VG_RET_INVALID_THRESHOLD_POINTER,
    MI_VG_RET_INVALID_ENVIRONMENT_STATE,
    MI_VG_RET_INVALID_ENVIRONMENT_POINTER,
    MI_VG_RET_INVALID_LINE_NUMBER,
    MI_VG_RET_INVALID_LINE_POINTER,
    MI_VG_RET_INVALID_LINE_COORDINATE,
    MI_VG_RET_INVALID_LINE_COORDINATE_POINTER,
    MI_VG_RET_INVALID_LINE_MAGIC_NUMBER,
    MI_VG_RET_INVALID_REGION_COORDINATE_POINTER,
    MI_VG_RET_INVALID_REGION_MAGIC_NUMBER,
    MI_VG_RET_INVALID_REGION_COORDINATE,
    MI_VG_RET_INVALID_HANDLE,
    MI_VG_RET_INVALID_HANDLE_MAGIC_NUMBER,
    MI_VG_RET_INVALID_INPUT_POINTER,
    MI_VG_RET_OPERATE_ERROR,
    MI_VG_RET_INVALID_ALARM_POINTER,
    MI_VG_RET_INVALID_DEBUG_POINTER,
    MI_VG_RET_INVALID_DETECT_PARAMETER_POINTER,
    MI_VG_RET_INVALID_FUNCTION_SWITCH,
    MI_VG_RET_INVALID_DETECT_THRESHOLD,
    MI_VG_RET_INVALID_POLYGON_REGION_COORDINATE_POINTER,
    MI_VG_RET_INVALID_POLYGON_REGION_MAGIC_NUMBER,
    MI_VG_RET_INVALID_POLYGON_REGION_COORDINATE,
} MI_VG_RET;

typedef enum _VgFunction
{
    VG_VIRTUAL_GATE = 2,
    VG_REGION_INVASION,
} VgFunction;

typedef enum _VgRegion_Dir
{
    VG_REGION_ENTER,
    VG_REGION_LEAVING,
    VG_REGION_CROSS,
} VgRegion_Dir;

typedef enum _VgSize_Sensitively
{
    VG_SENSITIVELY_MIN,
    VG_SENSITIVELY_LOW,
    VG_SENSITIVELY_MIDDLE,
    VG_SENSITIVELY_HIGH,
    VG_SENSITIVELY_MAX,
} VgSize_Sensitively;

typedef enum _VgDirection_State
{
    VG_SPEC_DIRECTION_CLOSE,
    VG_SPEC_DIRECTION_OPEN,
} VgDirection_State;

typedef struct _VG_Point_t
{
    int32_t x;
    int32_t y;
} MI_VG_Point_t;

typedef struct _VG_Line_t
{
    MI_VG_Point_t px;
    MI_VG_Point_t py;
    MI_VG_Point_t pdx;
    MI_VG_Point_t pdy;
} MI_VgLine_t;

typedef struct _VG_Region_t
{
    MI_VG_Point_t p_one;
    MI_VG_Point_t p_two;
    MI_VG_Point_t p_three;
    MI_VG_Point_t p_four;
    int32_t region_dir;
    int32_t spec_dir_state;
    int32_t point_num;
    MI_VG_Point_t reg_coor[MAX_NUMBER];
} MI_VgRegion_t;

typedef struct _MI_VgSet_t
{
    float object_size_thd;
    uint16_t line_number;
    uint8_t indoor;
    MI_VG_Point_t fp[MAX_NUMBER];
    MI_VG_Point_t sp[MAX_NUMBER];
    MI_VG_Point_t fdp[MAX_NUMBER];
    MI_VG_Point_t sdp[MAX_NUMBER];
    uint8_t function_state;
    MI_VG_Point_t first_p;
    MI_VG_Point_t second_p;
    MI_VG_Point_t third_p;
    MI_VG_Point_t fourth_p;
    uint8_t region_direction;
    int32_t magic_number;
    int32_t region_spdir_state;
} MI_VgSet_t;

typedef struct _MI_VgBoundingBox_t
{
    int32_t up;
    int32_t down;
    int32_t left;
    int32_t right;
} MI_VgBoundingBox_t;

typedef struct _MI_VgResult_t
{
    int32_t alarm[MAX_NUMBER];
    int32_t alarm_cnt;
    MI_VgBoundingBox_t bounding_box[20];
} MI_VgResult_t;

typedef struct _MI_VgDetectThd_t
{
    uint8_t function_switch;
    uint8_t detect_thd;
} MI_VgDetectThd;

typedef struct _MI_VgDebug_t
{
    uint16_t background_state;
    uint32_t version;
    uint32_t debug_object_size;
    uint32_t debug_state;
    MI_VG_Point_t dfp[MAX_NUMBER];
    MI_VG_Point_t dsp[MAX_NUMBER];
    MI_VG_Point_t dfdp[MAX_NUMBER];
    MI_VG_Point_t dsdp[MAX_NUMBER];
} MI_VgDebug_t;

typedef void *MI_VG_HANDLE;

#ifdef __cplusplus
extern "C" {
#endif

MI_VG_HANDLE MI_VG_Init(MI_VgSet_t *vg_user_info, uint16_t width, uint16_t height);
MI_VG_RET MI_VG_Uninit(MI_VG_HANDLE vg_handle);
MI_VG_RET MI_VG_Reset(MI_VG_HANDLE vg_handle);
MI_VG_RET MI_VG_SetFunction(MI_VgSet_t *vg_user_info, uint8_t function_state);
MI_VG_RET MI_VG_SetObjSizeThd(MI_VgSet_t *vg_user_info, float size_thd);
MI_VG_RET MI_VG_GetObjSizeThd(MI_VgSet_t *vg_user_info, float *size_thd);
MI_VG_RET MI_VG_SetScene(MI_VgSet_t *vg_user_info, int8_t scene);
MI_VG_RET MI_VG_GetScene(MI_VgSet_t *vg_user_info, int8_t *scene);
MI_VG_RET MI_VG_SetLineNumber(MI_VgSet_t *vg_user_info, uint16_t lineno);
MI_VG_RET MI_VG_GetLineNumber(MI_VgSet_t *vg_user_info, uint16_t *lineno);
MI_VG_RET MI_VG_SetLineAndDir(MI_VgSet_t *vg_user_info, MI_VgLine_t *line_coordinate, uint16_t lineno);
MI_VG_RET MI_VG_GetLineAndDir(MI_VgSet_t *vg_user_info, MI_VgLine_t *line_coordinate, uint16_t lineno);
MI_VG_RET MI_VG_SetRegionAndDir(MI_VgSet_t *vg_user_info, MI_VgRegion_t *region_coordinate);
MI_VG_RET MI_VG_SetPolygonRegionAndDir(MI_VgSet_t *vg_user_info, MI_VgRegion_t *region_coordinate);
MI_VG_RET MI_VG_SetDetectThd(MI_VG_HANDLE vg_handle, MI_VgDetectThd *detect_parms);
MI_VG_RET MI_VG_Run(MI_VG_HANDLE vg_handle, uint8_t *_ucMask);
MI_VG_RET MI_VG_GetResult(MI_VG_HANDLE vg_handle, MI_VgResult_t *cross_alarm);
MI_VG_RET MI_VG_GetDebugInfo(MI_VG_HANDLE vg_handle, MI_VgDebug_t *debug_info);

#ifdef __cplusplus
}
#endif

#endif
