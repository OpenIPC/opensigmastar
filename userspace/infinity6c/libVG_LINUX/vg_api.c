#include <stdlib.h>

#include "vg_internal.h"

static int bad_handle(const struct vg_object *vg, const char *name)
{
    if (!vg)
    {
        ALGO_ERR("%s(): the input handle is NULL!", name);
        return MI_VG_RET_INVALID_HANDLE;
    }
    if (vg->magic != VG_MAGIC)
    {
        ALGO_ERR("%s(): the vg magic number is Error! - ptr = %p", name, vg);
        return MI_VG_RET_INVALID_HANDLE_MAGIC_NUMBER;
    }
    return 0;
}

static int bad_user_info(const MI_VgSet_t *user, const char *name)
{
    if (user)
        return 0;
    ALGO_ERR("%s(): the input VgSet pointer is NULL!", name);
    return MI_VG_RET_INVALID_USER_INFO_POINTER;
}

static void report_params_error(int error)
{
    static const char *const text[] = {
        [VG_ERR_FUNCTION_STATE] = "Function state error",
        [VG_ERR_SOURCE]         = "Input source information error",
        [VG_ERR_OBJECT_THD]     = "Object threshold error",
        [VG_ERR_LINE_NUMBER]    = "Virtual gate number error",
        [VG_ERR_ENVIRONMENT]    = "Environment state error",
        [VG_ERR_REGION_DIR]     = "Region direction error",
        [VG_ERR_REGION]         = "Region coordinate error",
        [VG_ERR_LINE]           = "Virtual gate coordinate error",
        [VG_ERR_DIRECTION]      = "Direction point error",
        [VG_ERR_POLYGON]        = "Polygon region coordinate error",
    };

    if (error > 0 && error < (int)(sizeof(text) / sizeof(text[0])) && text[error])
        ALGO_ERR("MI_VG_SetParams(): %s(%d)!", text[error], error);
    else
        ALGO_ERR("MI_VG_SetParams() Return undef value(%d)", error);
}

static void report_init_error(int error)
{
    ALGO_ERR("MI_VG_Init(): MI VG init error!!!");
    if (error == VG_ERR_IC)
        ALGO_ERR("MI_VG_Init(): IC check fail(%d)!", error);
    else
        ALGO_ERR("MI_VG_Init(): VG init error(%d)!", error);
}

static void free_object(struct vg_object *vg)
{
    free(vg->cross);
    free(vg->background);
    free(vg);
}

MI_VG_HANDLE MI_VG_Init(MI_VgSet_t *vg_user_info, uint16_t width, uint16_t height)
{
    struct vg_object *vg;
    int               ret;

    if (!vg_user_info)
    {
        ALGO_ERR("MI_VG_Init(): The input VgSet pointer is NULL");
        return NULL;
    }

    vg = calloc(1, sizeof(*vg));
    if (!vg)
        return NULL;
    vg->magic      = VG_MAGIC;
    vg->cross      = calloc(1, sizeof(*vg->cross));
    vg->background = calloc(1, sizeof(*vg->background));
    if (!vg->cross || !vg->background)
    {
        report_init_error(VG_ERR_BUFFER);
        free_object(vg);
        return NULL;
    }

    ret = IvaVG_SetParams(vg, width, height, vg_user_info);
    if (ret)
    {
        free_object(vg);
        report_params_error(ret);
        return NULL;
    }
    ret = IvaVG_Init(vg);
    if (ret)
    {
        IvaVG_Release(vg);
        free_object(vg);
        report_init_error(ret);
        return NULL;
    }
    return vg;
}

MI_VG_RET MI_VG_Uninit(MI_VG_HANDLE vg_handle)
{
    struct vg_object *vg  = vg_handle;
    int               ret = bad_handle(vg, __func__);

    if (ret)
        return ret;
    IvaVG_Release(vg);
    free_object(vg);
    return MI_VG_RET_SUCCESS;
}

MI_VG_RET MI_VG_Reset(MI_VG_HANDLE vg_handle)
{
    int ret = bad_handle(vg_handle, __func__);

    if (ret)
        return ret;
    if (IvaVG_Reset(vg_handle))
    {
        ALGO_ERR("MI_VG_Reset(): create background buffer fail!");
        return MI_VG_RET_OPERATE_ERROR;
    }
    return MI_VG_RET_SUCCESS;
}

MI_VG_RET MI_VG_SetFunction(MI_VgSet_t *vg_user_info, uint8_t function_state)
{
    int ret = bad_user_info(vg_user_info, __func__);

    if (ret)
        return ret;
    if (function_state != VG_VIRTUAL_GATE && function_state != VG_REGION_INVASION)
    {
        ALGO_ERR("MI_VG_SetFunction(): the input function_state is invalid!");
        return MI_VG_RET_INVALID_FUNCTION_STATE;
    }
    vg_user_info->function_state = function_state;
    return MI_VG_RET_SUCCESS;
}

MI_VG_RET MI_VG_SetObjSizeThd(MI_VgSet_t *vg_user_info, float size_thd)
{
    int ret = bad_user_info(vg_user_info, __func__);

    if (ret)
        return ret;
    if (size_thd > VG_SENSITIVELY_MAX || size_thd < VG_SENSITIVELY_MIN)
    {
        ALGO_ERR("MI_VG_SetObjSizeThd(): the input size thd is out of range!");
        return MI_VG_RET_INVALID_OBJECT_THRESHOLD;
    }
    vg_user_info->object_size_thd = size_thd;
    return MI_VG_RET_SUCCESS;
}

MI_VG_RET MI_VG_GetObjSizeThd(MI_VgSet_t *vg_user_info, float *size_thd)
{
    int ret = bad_user_info(vg_user_info, __func__);

    if (ret)
        return ret;
    if (!size_thd)
    {
        ALGO_ERR("MI_VG_GetObjSizeThd(): the input size_thd pointer is NULL!");
        return MI_VG_RET_INVALID_THRESHOLD_POINTER;
    }
    *size_thd = vg_user_info->object_size_thd;
    if (!(*size_thd >= VG_SENSITIVELY_MIN && *size_thd <= VG_SENSITIVELY_MAX))
    {
        ALGO_ERR("MI_VG_GetObjSizeThd(): get object size thd error!");
        return MI_VG_RET_INVALID_OBJECT_THRESHOLD;
    }
    return MI_VG_RET_SUCCESS;
}

MI_VG_RET MI_VG_SetScene(MI_VgSet_t *vg_user_info, int8_t scene)
{
    int ret = bad_user_info(vg_user_info, __func__);

    if (ret)
        return ret;
    if (scene != 0 && scene != 1)
    {
        ALGO_ERR("MI_VG_SetScene(): the input lineno is invalid!");
        return MI_VG_RET_INVALID_ENVIRONMENT_STATE;
    }
    vg_user_info->indoor = scene;
    return MI_VG_RET_SUCCESS;
}

MI_VG_RET MI_VG_GetScene(MI_VgSet_t *vg_user_info, int8_t *scene)
{
    int ret = bad_user_info(vg_user_info, __func__);

    if (ret)
        return ret;
    if (!scene)
    {
        ALGO_ERR("MI_VG_GetScene(): the input scene pointer is NULL!");
        return MI_VG_RET_INVALID_ENVIRONMENT_POINTER;
    }
    *scene = vg_user_info->indoor;
    if (vg_user_info->indoor > 1)
    {
        ALGO_ERR("MI_VG_GetScene(): get vg scene error!");
        return MI_VG_RET_INVALID_ENVIRONMENT_STATE;
    }
    return MI_VG_RET_SUCCESS;
}

static int bad_line_number(int number)
{
    return number < 1 || number > VG_LINES;
}

MI_VG_RET MI_VG_SetLineNumber(MI_VgSet_t *vg_user_info, uint16_t lineno)
{
    int ret = bad_user_info(vg_user_info, __func__);

    if (ret)
        return ret;
    if (bad_line_number(lineno))
    {
        ALGO_ERR("MI_VG_SetLineNumber(): the input lineno is invalid!");
        return MI_VG_RET_INVALID_LINE_NUMBER;
    }
    vg_user_info->line_number = lineno;
    return MI_VG_RET_SUCCESS;
}

MI_VG_RET MI_VG_GetLineNumber(MI_VgSet_t *vg_user_info, uint16_t *lineno)
{
    int ret = bad_user_info(vg_user_info, __func__);

    if (ret)
        return ret;
    if (!lineno)
    {
        ALGO_ERR("MI_VG_GetLineNumber(): the input lineno pointer is NULL!");
        return MI_VG_RET_INVALID_LINE_POINTER;
    }
    *lineno = vg_user_info->line_number;
    if (bad_line_number(*lineno))
    {
        ALGO_ERR("MI_VG_GetLineNumber(): get line number error!");
        return MI_VG_RET_INVALID_LINE_NUMBER;
    }
    return MI_VG_RET_SUCCESS;
}

static int select_function(MI_VgSet_t *user, int function_state, int magic, const char *name)
{
    if (user->function_state != function_state
        || (user->magic_number != magic
            && (user->magic_number == VG_MAGIC_LINE || user->magic_number == VG_MAGIC_REGION
                || user->magic_number == VG_MAGIC_POLYGON))
        || (user->magic_number == magic && magic != VG_MAGIC_LINE))
    {
        ALGO_ERR("%s(): Function MI_VG_SetLineAndDir, MI_VG_SetRegionAndDir and MI_VG_SetPolygonRegionAndDir are "
                 "independent, and cannot be configured repeatedly!",
                 name);
        return -1;
    }
    user->magic_number = magic;
    return 0;
}

MI_VG_RET MI_VG_SetLineAndDir(MI_VgSet_t *vg_user_info, MI_VgLine_t *line_coordinate, uint16_t lineno)
{
    int ret = bad_user_info(vg_user_info, __func__);

    if (ret)
        return ret;
    if (!line_coordinate)
    {
        ALGO_ERR("MI_VG_SetLineAndDir(): the input line_coordinate pointer is NULL!");
        return MI_VG_RET_INVALID_LINE_COORDINATE_POINTER;
    }
    if (bad_line_number(lineno))
    {
        ALGO_ERR("MI_VG_SetLineAndDir(): the input lineno = %d is out of range!", lineno);
        return MI_VG_RET_INVALID_LINE_NUMBER;
    }
    if (select_function(vg_user_info, VG_VIRTUAL_GATE, VG_MAGIC_LINE, __func__))
        return MI_VG_RET_INVALID_LINE_MAGIC_NUMBER;

    vg_user_info->fp[lineno - 1]  = line_coordinate->px;
    vg_user_info->sp[lineno - 1]  = line_coordinate->py;
    vg_user_info->fdp[lineno - 1] = line_coordinate->pdx;
    vg_user_info->sdp[lineno - 1] = line_coordinate->pdy;
    return MI_VG_RET_SUCCESS;
}

MI_VG_RET MI_VG_GetLineAndDir(MI_VgSet_t *vg_user_info, MI_VgLine_t *line_coordinate, uint16_t lineno)
{
    int ret = bad_user_info(vg_user_info, __func__);

    if (ret)
        return ret;
    if (!line_coordinate)
    {
        ALGO_ERR("MI_VG_GetLineAndDir(): the input line_coordinate pointer is NULL!");
        return MI_VG_RET_INVALID_LINE_COORDINATE;
    }
    if (bad_line_number(lineno))
    {
        ALGO_ERR("MI_VG_GetLineAndDir(): the input lineno = %d is out of range!", lineno);
        return MI_VG_RET_INVALID_LINE_NUMBER;
    }
    line_coordinate->px  = vg_user_info->fp[lineno - 1];
    line_coordinate->py  = vg_user_info->sp[lineno - 1];
    line_coordinate->pdx = vg_user_info->fdp[lineno - 1];
    line_coordinate->pdy = vg_user_info->sdp[lineno - 1];
    return MI_VG_RET_SUCCESS;
}

static void set_region_direction(MI_VgSet_t *user, const MI_VgRegion_t *region)
{
    user->region_direction   = region->region_dir;
    user->region_spdir_state = region->region_dir == VG_REGION_CROSS
                               && region->spec_dir_state == VG_SPEC_DIRECTION_OPEN;
}

MI_VG_RET MI_VG_SetRegionAndDir(MI_VgSet_t *vg_user_info, MI_VgRegion_t *region_coordinate)
{
    int ret = bad_user_info(vg_user_info, __func__);

    if (ret)
        return ret;
    if (!region_coordinate)
    {
        ALGO_ERR("MI_VG_SetRegionAndDir(): the input region_coordinate pointer is NULL!");
        return MI_VG_RET_INVALID_REGION_COORDINATE_POINTER;
    }
    if (select_function(vg_user_info, VG_REGION_INVASION, VG_MAGIC_REGION, __func__))
        return MI_VG_RET_INVALID_REGION_MAGIC_NUMBER;
    if (region_coordinate->region_dir < VG_REGION_ENTER || region_coordinate->region_dir > VG_REGION_CROSS)
    {
        ALGO_ERR("MI_VG_SetRegionAndDir(): the input region_dir = %d is out of range!", region_coordinate->region_dir);
        return MI_VG_RET_INVALID_REGION_COORDINATE;
    }

    vg_user_info->first_p  = region_coordinate->p_one;
    vg_user_info->second_p = region_coordinate->p_two;
    vg_user_info->third_p  = region_coordinate->p_three;
    vg_user_info->fourth_p = region_coordinate->p_four;
    set_region_direction(vg_user_info, region_coordinate);
    if (IvaVG_RegionInfoCheck(vg_user_info))
    {
        ALGO_ERR("MI_VG_SetRegionAndDir(): set region params error!");
        return MI_VG_RET_INVALID_REGION_COORDINATE;
    }
    return MI_VG_RET_SUCCESS;
}

MI_VG_RET MI_VG_SetPolygonRegionAndDir(MI_VgSet_t *vg_user_info, MI_VgRegion_t *region_coordinate)
{
    int ret = bad_user_info(vg_user_info, __func__);
    int points, i;

    if (ret)
        return ret;
    if (!region_coordinate)
    {
        ALGO_ERR("MI_VG_SetPolygonRegionAndDir(): the input region_coordinate pointer is NULL!");
        return MI_VG_RET_INVALID_POLYGON_REGION_COORDINATE_POINTER;
    }
    if (select_function(vg_user_info, VG_REGION_INVASION, VG_MAGIC_POLYGON, __func__))
        return MI_VG_RET_INVALID_POLYGON_REGION_MAGIC_NUMBER;
    if (region_coordinate->region_dir < VG_REGION_ENTER || region_coordinate->region_dir > VG_REGION_CROSS)
    {
        ALGO_ERR("MI_VG_SetPolygonRegionAndDir(): the input region_dir = %d is out of range !",
                 region_coordinate->region_dir);
        return MI_VG_RET_INVALID_POLYGON_REGION_COORDINATE;
    }
    points = region_coordinate->point_num;
    if (points < 3 || points > VG_LINES)
    {
        ALGO_ERR("MI_VG_SetPolygonRegionAndDir(): The edge number error, range = 3 ~ 10 !");
        return MI_VG_RET_INVALID_POLYGON_REGION_COORDINATE;
    }

    vg_user_info->line_number = points;
    for (i = 0; i < points; i++)
    {
        vg_user_info->fp[i] = region_coordinate->reg_coor[i];
        vg_user_info->sp[i] = region_coordinate->reg_coor[(i + 1) % points];
    }
    set_region_direction(vg_user_info, region_coordinate);
    if (IvaVG_Polygon_RegionInfoCheck(vg_user_info))
    {
        ALGO_ERR("MI_VG_SetPolygonRegionAndDir(): set polygon region params error!");
        return MI_VG_RET_INVALID_POLYGON_REGION_COORDINATE;
    }
    return MI_VG_RET_SUCCESS;
}

MI_VG_RET MI_VG_SetDetectThd(MI_VG_HANDLE vg_handle, MI_VgDetectThd *detect_parms)
{
    int ret = bad_handle(vg_handle, __func__);

    if (ret)
        return ret;
    if (!detect_parms)
    {
        ALGO_ERR("MI_VG_SetDetectThd(): the input detect_parms pointer is NULL!");
        return MI_VG_RET_INVALID_DETECT_PARAMETER_POINTER;
    }
    if (detect_parms->function_switch > 1)
    {
        ALGO_ERR("MI_VG_SetDetectThd(): the input function_switch = %d is out of range!",
                 detect_parms->function_switch);
        ret = MI_VG_RET_INVALID_FUNCTION_SWITCH;
    }
    else if (detect_parms->detect_thd < 1 || detect_parms->detect_thd > 50)
    {
        ALGO_ERR("MI_VG_SetDetectThd(): the input detect_thd = %d is out of range!", detect_parms->detect_thd);
        ret = MI_VG_RET_INVALID_DETECT_THRESHOLD;
    }
    if (ret)
    {
        detect_parms->function_switch = 0;
        detect_parms->detect_thd      = 0;
        return ret;
    }
    IvaVG_SetForegroundThd(vg_handle, detect_parms);
    return MI_VG_RET_SUCCESS;
}

MI_VG_RET MI_VG_Run(MI_VG_HANDLE vg_handle, uint8_t *_ucMask)
{
    int ret = bad_handle(vg_handle, __func__);

    if (ret)
        return ret;
    if (!_ucMask)
    {
        ALGO_ERR("MI_VG_Run(): the input pointer is NULL!");
        return MI_VG_RET_INVALID_INPUT_POINTER;
    }
    ret = IvaVG_Run(vg_handle, _ucMask);
    if (ret)
    {
        ALGO_ERR("MI_VG_Run(): vg run error! - Error state = %d", ret);
        return MI_VG_RET_OPERATE_ERROR;
    }
    return MI_VG_RET_SUCCESS;
}

MI_VG_RET MI_VG_GetResult(MI_VG_HANDLE vg_handle, MI_VgResult_t *cross_alarm)
{
    int ret = bad_handle(vg_handle, __func__);

    if (ret)
        return ret;
    if (!cross_alarm)
    {
        ALGO_ERR("MI_VG_GetResult(): the alarm pointer is NULL!");
        return MI_VG_RET_INVALID_ALARM_POINTER;
    }
    if (IvaVG_GetResult(vg_handle, cross_alarm))
    {
        ALGO_ERR("MI_VG_GetResult(): get result error!");
        return MI_VG_RET_OPERATE_ERROR;
    }
    return MI_VG_RET_SUCCESS;
}

MI_VG_RET MI_VG_GetDebugInfo(MI_VG_HANDLE vg_handle, MI_VgDebug_t *debug_info)
{
    int ret = bad_handle(vg_handle, __func__);

    if (ret)
        return ret;
    if (!debug_info)
    {
        ALGO_ERR("MI_VG_GetDebugInfo(): the debug pointer is NULL!");
        return MI_VG_RET_INVALID_DEBUG_POINTER;
    }
    if (IvaVG_GetDebugInfo(vg_handle, debug_info))
    {
        ALGO_ERR("MI_VG_GetDebugInfo(): get debug info error!");
        return MI_VG_RET_OPERATE_ERROR;
    }
    return MI_VG_RET_SUCCESS;
}
