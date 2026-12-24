#ifndef __MI_VG_H__
#define __MI_VG_H__

#include <stdint.h>

#define MAX_NUMBER          10
#define MI_VG_BOX_MAX 20

typedef enum
{
    MI_VG_RET_SUCCESS                                   = 0,
    MI_VG_RET_INIT_ERROR                                = 0x10000301,
    MI_VG_RET_IC_CHECK_ERROR                            = 0x10000302,
    MI_VG_RET_INVALID_USER_INFO_POINTER                 = 0x10000303,
    MI_VG_RET_INVALID_FUNCTION_STATE                    = 0x10000304,
    MI_VG_RET_INVALID_OBJECT_THRESHOLD                  = 0x10000305,
    MI_VG_RET_INVALID_THRESHOLD_POINTER                 = 0x10000306,
    MI_VG_RET_INVALID_ENVIRONMENT_STATE                 = 0x10000307,
    MI_VG_RET_INVALID_ENVIRONMENT_POINTER               = 0x10000308,
    MI_VG_RET_INVALID_LINE_NUMBER                       = 0x10000309,
    MI_VG_RET_INVALID_LINE_POINTER                      = 0x1000030A,
    MI_VG_RET_INVALID_LINE_COORDINATE                   = 0x1000030B,
    MI_VG_RET_INVALID_LINE_COORDINATE_POINTER           = 0x1000030C,
    MI_VG_RET_INVALID_LINE_MAGIC_NUMBER                 = 0x1000030D,
    MI_VG_RET_INVALID_REGION_COORDINATE_POINTER         = 0x1000030E,
    MI_VG_RET_INVALID_REGION_MAGIC_NUMBER               = 0x1000030F,
    MI_VG_RET_INVALID_REGION_COORDINATE                 = 0x10000310,
    MI_VG_RET_INVALID_HANDLE                            = 0x10000311,
    MI_VG_RET_INVALID_HANDLE_MAGIC_NUMBER               = 0x10000312,
    MI_VG_RET_INVALID_INPUT_POINTER                     = 0x10000313,
    MI_VG_RET_OPERATE_ERROR                             = 0x10000314,
    MI_VG_RET_INVALID_ALARM_POINTER                     = 0x10000315,
    MI_VG_RET_INVALID_DEBUG_POINTER                     = 0x10000316,
    MI_VG_RET_INVALID_DETECT_PARAMETER_POINTER          = 0x10000317,
    MI_VG_RET_INVALID_FUNCTION_SWITCH                   = 0x10000318,
    MI_VG_RET_INVALID_DETECT_THRESHOLD                  = 0x10000319,
    MI_VG_RET_INVALID_POLYGON_REGION_COORDINATE_POINTER = 0x1000031A,
    MI_VG_RET_INVALID_POLYGON_REGION_MAGIC_NUMBER       = 0x1000031B,
    MI_VG_RET_INVALID_POLYGON_REGION_COORDINATE         = 0x1000031C,
} MI_VG_RET;

typedef enum
{
    VG_VIRTUAL_GATE    = 2,
    VG_REGION_INVASION = 3,
} VgFunction;

typedef enum
{
    VG_REGION_ENTER   = 0,
    VG_REGION_LEAVING = 1,
    VG_REGION_CROSS   = 2,
} VgRegion_Dir;

typedef enum
{
    VG_SENSITIVELY_MIN    = 0,
    VG_SENSITIVELY_LOW    = 1,
    VG_SENSITIVELY_MIDDLE = 2,
    VG_SENSITIVELY_HIGH   = 3,
    VG_SENSITIVELY_MAX    = 4,
} VgSize_Sensitively;

typedef enum
{
    VG_SPEC_DIRECTION_CLOSE = 0,
    VG_SPEC_DIRECTION_OPEN  = 1,
} VgDirection_State;

typedef struct
{
    int32_t x;
    int32_t y;
} MI_VG_Point_t;

typedef struct
{
    MI_VG_Point_t px;
    MI_VG_Point_t py;
    MI_VG_Point_t pdx;
    MI_VG_Point_t pdy;
} MI_VgLine_t;

typedef struct
{
    MI_VG_Point_t p_one;
    MI_VG_Point_t p_two;
    MI_VG_Point_t p_three;
    MI_VG_Point_t p_four;
    int32_t       region_dir;
    int32_t       spec_dir_state;
    int32_t       point_num;
    MI_VG_Point_t reg_coor[MAX_NUMBER];
} MI_VgRegion_t;

typedef struct
{
    float         object_size_thd;
    uint16_t      line_number;
    uint8_t       indoor;
    MI_VG_Point_t fp[MAX_NUMBER];
    MI_VG_Point_t sp[MAX_NUMBER];
    MI_VG_Point_t fdp[MAX_NUMBER];
    MI_VG_Point_t sdp[MAX_NUMBER];
    uint8_t       function_state;
    MI_VG_Point_t first_p;
    MI_VG_Point_t second_p;
    MI_VG_Point_t third_p;
    MI_VG_Point_t fourth_p;
    uint8_t       region_direction;
    int32_t       magic_number;
    int32_t       region_spdir_state;
} MI_VgSet_t;

typedef struct
{
    int32_t up;
    int32_t down;
    int32_t left;
    int32_t right;
} MI_VgBoundingBox_t;

typedef struct
{
    int32_t            alarm[MAX_NUMBER];
    int32_t            alarm_cnt;
    MI_VgBoundingBox_t bounding_box[MI_VG_BOX_MAX];
} MI_VgResult_t;

typedef struct
{
    uint8_t function_switch;
    uint8_t detect_thd;
} MI_VgDetectThd;

typedef struct
{
    uint16_t      background_state;
    uint32_t      version;
    uint32_t      debug_object_size;
    uint32_t      debug_state;
    MI_VG_Point_t dfp[MAX_NUMBER];
    MI_VG_Point_t dsp[MAX_NUMBER];
    MI_VG_Point_t dfdp[MAX_NUMBER];
    MI_VG_Point_t dsdp[MAX_NUMBER];
} MI_VgDebug_t;

typedef void *MI_VG_HANDLE;

MI_VG_HANDLE MI_VG_Init(MI_VgSet_t *vg_user_info, uint16_t width, uint16_t height);
MI_VG_RET    MI_VG_Uninit(MI_VG_HANDLE vg_handle);
MI_VG_RET    MI_VG_Reset(MI_VG_HANDLE vg_handle);
MI_VG_RET    MI_VG_SetFunction(MI_VgSet_t *vg_user_info, uint8_t function_state);
MI_VG_RET    MI_VG_SetObjSizeThd(MI_VgSet_t *vg_user_info, float size_thd);
MI_VG_RET    MI_VG_GetObjSizeThd(MI_VgSet_t *vg_user_info, float *size_thd);
MI_VG_RET    MI_VG_SetScene(MI_VgSet_t *vg_user_info, int8_t scene);
MI_VG_RET    MI_VG_GetScene(MI_VgSet_t *vg_user_info, int8_t *scene);
MI_VG_RET    MI_VG_SetLineNumber(MI_VgSet_t *vg_user_info, uint16_t lineno);
MI_VG_RET    MI_VG_GetLineNumber(MI_VgSet_t *vg_user_info, uint16_t *lineno);
MI_VG_RET    MI_VG_SetLineAndDir(MI_VgSet_t *vg_user_info, MI_VgLine_t *line_coordinate, uint16_t lineno);
MI_VG_RET    MI_VG_GetLineAndDir(MI_VgSet_t *vg_user_info, MI_VgLine_t *line_coordinate, uint16_t lineno);
MI_VG_RET    MI_VG_SetRegionAndDir(MI_VgSet_t *vg_user_info, MI_VgRegion_t *region_coordinate);
MI_VG_RET    MI_VG_SetPolygonRegionAndDir(MI_VgSet_t *vg_user_info, MI_VgRegion_t *region_coordinate);
MI_VG_RET    MI_VG_SetDetectThd(MI_VG_HANDLE vg_handle, MI_VgDetectThd *detect_parms);
MI_VG_RET    MI_VG_Run(MI_VG_HANDLE vg_handle, uint8_t *_ucMask);
MI_VG_RET    MI_VG_GetResult(MI_VG_HANDLE vg_handle, MI_VgResult_t *cross_alarm);
MI_VG_RET    MI_VG_GetDebugInfo(MI_VG_HANDLE vg_handle, MI_VgDebug_t *debug_info);

#endif
