#include "cjson.h"
#include "debug.h"
#include "eptz.h"
#include "json_parser_api.h"

#define JSON_ERR(line, fmt, args...) CamOsPrintf("ERROR [%s:%d]: " fmt, __func__, line, ##args)
#define JSON_INFO(line, fmt, args...) CamOsPrintf("INFO [%s:%d]: " fmt, __func__, line, ##args)
#define JSON_DBG(line, fmt, args...)                                       \
    do                                                                     \
    {                                                                      \
        if (DEB_MSG_LEVL & DEB_LEVEL_JSON)                                 \
            CamOsPrintf("[DEBUG] func: %s, line: %d: " fmt, __func__, line, ##args); \
    } while (0)

#define PERS_MATRIX_NUM 9

static cJSON *getArrayItem(cJSON *pArray, int index)
{
    cJSON *tmpItemObj = cJSON_GetArrayItem(pArray, index);

    if (tmpItemObj == NULL)
        JSON_ERR(33, "Invalid parameter. tmpItemObj = %p\n", tmpItemObj);

    return tmpItemObj;
}

static int getIntValue(cJSON *pNode, const char *pKey)
{
    cJSON *pItem = cJSON_GetObjectItem(pNode, pKey);
    int value = 0;

    if (pItem != NULL)
    {
        if (pItem->type == cJSON_Number)
        {
            value = pItem->valueint;
            JSON_DBG(49, "%s: %d\n", pKey, value);
        }
        else
        {
            JSON_INFO(55, "Node: %s is not number type\n", pKey);
        }
    }
    else
    {
        JSON_INFO(61, "Can not find key\xef\xbc\x9a %s, in node: %s\n", pKey, pNode->string);
    }

    return value;
}

static double getDoubleVal(cJSON *pNode, const char *pKey)
{
    cJSON *pItem = cJSON_GetObjectItem(pNode, pKey);
    double value = 0;

    if (pItem != NULL)
    {
        if (pItem->type == cJSON_Number)
        {
            value = pItem->valuedouble;
            JSON_DBG(74, "%s: %f\n", pKey, value);
        }
        else
        {
            JSON_INFO(80, "Node: %s is not number type\n", pKey);
        }
    }
    else
    {
        JSON_INFO(86, "Can not find key\xef\xbc\x9a %s, in node: %s\n", pKey, pNode->string);
    }

    return value;
}

static int _MI_LDC_LoadArrayFloat(cJSON *pArray, float *pData, int maxNum)
{
    cJSON *pItem;
    int num = cJSON_GetArraySize(pArray);
    int i;

    if (num > maxNum)
        num = maxNum;

    for (i = 0; i < num; i++)
    {
        pItem = getArrayItem(pArray, i);
        if (pItem == NULL)
        {
            JSON_ERR(107, "Get array item failed.\n");
            return -1;
        }
        pData[i] = pItem->valuedouble;
        JSON_DBG(110, "index: %d: %f\n", i, pData[i]);
    }

    return 0;
}

static int round_fixed(float value, double scale)
{
    if (value >= 0)
        return (int)(value * scale + 0.5);

    return (int)(value * scale - 0.5);
}

static int _MI_LDC_LoadPersMatrix(cJSON *pMatrix, float *m33)
{
    int *pm33 = (int *)m33;

    if (_MI_LDC_LoadArrayFloat(pMatrix, m33, PERS_MATRIX_NUM) != 0)
    {
        JSON_ERR(326, "Load persMatrix failed.\n");
        return -1;
    }

    pm33[0] = round_fixed(m33[0], 16384.0);
    pm33[1] = round_fixed(m33[1], 16384.0);
    pm33[2] = round_fixed(m33[2], 8.0);
    pm33[3] = round_fixed(m33[3], 16384.0);
    pm33[4] = round_fixed(m33[4], 16384.0);
    pm33[5] = round_fixed(m33[5], 8.0);
    pm33[6] = round_fixed(m33[6], 33554432.0);
    pm33[7] = round_fixed(m33[7], 33554432.0);
    pm33[8] = round_fixed(m33[8], 8.0);

    return 0;
}

static int _MI_LDC_LoadEptzConfig(cJSON *pJsonRoot, mi_eptz_para *ptconfig_para)
{
    cJSON *ptconfig_obj;
    cJSON *pzl_param;
    cJSON *prsc_region;
    cJSON *pm33;

    if (pJsonRoot == NULL)
    {
        JSON_ERR(363, "Invalid parameter.\n");
        return -1;
    }
    if (ptconfig_para == NULL)
    {
        JSON_ERR(364, "Invalid parameter.\n");
        return -1;
    }

    ptconfig_obj = cJSON_GetObjectItem(pJsonRoot, "ptconfig_para");
    if (ptconfig_obj == NULL)
    {
        JSON_ERR(367, "Get ptconfig_para obj failed.\n");
        return -1;
    }

    ptconfig_para->tconfig_para.ldc_mode = (mi_LDC_MODE)getIntValue(ptconfig_obj, "ldc_mode");
    ptconfig_para->tconfig_para.in_width = getIntValue(ptconfig_obj, "in_width");
    ptconfig_para->tconfig_para.in_height = getIntValue(ptconfig_obj, "in_height");
    ptconfig_para->tconfig_para.out_width = getIntValue(ptconfig_obj, "out_width");
    ptconfig_para->tconfig_para.out_height = getIntValue(ptconfig_obj, "out_height");
    ptconfig_para->tconfig_para.grid_size = getIntValue(ptconfig_obj, "grid_size");
    ptconfig_para->tconfig_para.grid_size_h = getIntValue(ptconfig_obj, "grid_size_h");
    ptconfig_para->tconfig_para.hw_mode = getIntValue(ptconfig_obj, "hw_mode");
    ptconfig_para->tconfig_para.ldc_eis_split = getIntValue(ptconfig_obj, "ldc_eis_split");
    ptconfig_para->tconfig_para.table_width = getIntValue(ptconfig_obj, "table_width");
    ptconfig_para->tconfig_para.xBaseBits = getIntValue(ptconfig_obj, "xBaseBits");
    ptconfig_para->tconfig_para.yBaseBits = getIntValue(ptconfig_obj, "yBaseBits");
    ptconfig_para->tconfig_para.crop_en = getIntValue(ptconfig_obj, "crop_en");
    ptconfig_para->tconfig_para.table_mode = (mi_TABLE_MODE)getIntValue(ptconfig_obj, "table_mode");
    ptconfig_para->tconfig_para.pixel_size = EPTZ_PIXEL_SIZE_NONE;
    ptconfig_para->tconfig_para.ptchnattr = NULL;
    ptconfig_para->view_index = getIntValue(pJsonRoot, "view_index");
    ptconfig_para->deb_state = getIntValue(pJsonRoot, "deb_state");
    if (ptconfig_para->tconfig_para.ldc_mode == LDC_MODE_MAP2BIN)
        return 0;

    ptconfig_para->tconfig_para.in_xc = getIntValue(ptconfig_obj, "in_xc");
    ptconfig_para->tconfig_para.in_yc = getIntValue(ptconfig_obj, "in_yc");
    ptconfig_para->tconfig_para.in_fisheye_radius = getIntValue(ptconfig_obj, "in_fisheye_radius");
    ptconfig_para->tconfig_para.pan_min = getIntValue(ptconfig_obj, "pan_min");
    ptconfig_para->tconfig_para.pan_max = getIntValue(ptconfig_obj, "pan_max");
    ptconfig_para->tconfig_para.tilt_min = getIntValue(ptconfig_obj, "tilt_min");
    ptconfig_para->tconfig_para.tilt_max = getIntValue(ptconfig_obj, "tilt_max");
    ptconfig_para->tconfig_para.zoom_min = getIntValue(ptconfig_obj, "zoom_min");
    ptconfig_para->tconfig_para.zoom_max = getIntValue(ptconfig_obj, "zoom_max");
    ptconfig_para->tconfig_para.rotate_min = getIntValue(ptconfig_obj, "rotate_min");
    ptconfig_para->tconfig_para.rotate_max = getIntValue(ptconfig_obj, "rotate_max");
    ptconfig_para->tconfig_para.radius_min = getIntValue(ptconfig_obj, "radius_min");
    ptconfig_para->tconfig_para.radius_max = getIntValue(ptconfig_obj, "radius_max");
    ptconfig_para->tconfig_para.in_xc_offset = getIntValue(ptconfig_obj, "in_xc_offset");
    ptconfig_para->tconfig_para.in_yc_offset = getIntValue(ptconfig_obj, "in_yc_offset");
    ptconfig_para->tconfig_para.fov_out_1p = getIntValue(ptconfig_obj, "fov_out_1p");
    ptconfig_para->tconfig_para.map_width = getIntValue(ptconfig_obj, "map_width");
    ptconfig_para->tconfig_para.map_height = getIntValue(ptconfig_obj, "map_height");
    ptconfig_para->tconfig_para.output_offset_x = getIntValue(ptconfig_obj, "output_offset_x");
    ptconfig_para->tconfig_para.output_offset_y = getIntValue(ptconfig_obj, "output_offset_y");
    ptconfig_para->tconfig_para.x_resize_ratio = getIntValue(ptconfig_obj, "x_resize_ratio");
    ptconfig_para->tconfig_para.y_resize_ratio = getIntValue(ptconfig_obj, "y_resize_ratio");
    ptconfig_para->tconfig_para.calib_type = getIntValue(ptconfig_obj, "calib_type");
    ptconfig_para->tconfig_para.out_x = getIntValue(ptconfig_obj, "out_x");
    ptconfig_para->tconfig_para.out_y = getIntValue(ptconfig_obj, "out_y");
    if (cJSON_HasObjectItem(ptconfig_obj, "pixel_size"))
        ptconfig_para->tconfig_para.pixel_size = getIntValue(ptconfig_obj, "pixel_size");

    ptconfig_para->pan = getIntValue(pJsonRoot, "pan");
    ptconfig_para->tilt = getIntValue(pJsonRoot, "tilt");
    ptconfig_para->rotate = getIntValue(pJsonRoot, "rotate");
    ptconfig_para->zoom = getDoubleVal(pJsonRoot, "zoom");
    ptconfig_para->zoom_h = getDoubleVal(pJsonRoot, "zoom_h");
    ptconfig_para->zoom_v = getDoubleVal(pJsonRoot, "zoom_v");
    ptconfig_para->fc = getDoubleVal(pJsonRoot, "fc");
    ptconfig_para->out_rot = getIntValue(pJsonRoot, "out_rot");
    ptconfig_para->r_inside = getIntValue(pJsonRoot, "r_inside");
    ptconfig_para->r_outside = getIntValue(pJsonRoot, "r_outside");
    ptconfig_para->theta_start = getIntValue(pJsonRoot, "theta_start");
    ptconfig_para->theta_end = getIntValue(pJsonRoot, "theta_end");
    ptconfig_para->distort_intensity = getIntValue(pJsonRoot, "distort_intensity");

    if (ptconfig_para->tconfig_para.calib_type == EPTZ_CALIB_ZOOM_LENS)
    {
        pzl_param = cJSON_GetObjectItem(pJsonRoot, "zoom_lens_param");
        if (pzl_param == NULL)
        {
            JSON_ERR(418, "Get zoom_lens_param obj failed.\n");
            return -1;
        }
        ptconfig_para->zl_param.fov_h = getDoubleVal(pzl_param, "fov_h");
        ptconfig_para->zl_param.fov_v = getDoubleVal(pzl_param, "fov_v");
    }

    prsc_region = cJSON_GetObjectItem(pJsonRoot, "rsc_region");
    if (prsc_region == NULL)
    {
        JSON_ERR(388, "Get rsc_region obj failed.\n");
        return -1;
    }
    ptconfig_para->rsc_region.x = getIntValue(prsc_region, "x");
    ptconfig_para->rsc_region.y = getIntValue(prsc_region, "y");
    ptconfig_para->rsc_region.w = getIntValue(prsc_region, "w");
    ptconfig_para->rsc_region.h = getIntValue(prsc_region, "h");

    pm33 = cJSON_GetObjectItem(pJsonRoot, "m33");
    if (pm33 == NULL)
    {
        JSON_ERR(393, "Get m33 obj failed.\n");
        return -1;
    }
    if (_MI_LDC_LoadPersMatrix(pm33, ptconfig_para->m33) != 0)
    {
        JSON_ERR(395, "Load m33 failed.\n");
        return -1;
    }

    return 0;
}

int MI_LDC_ParseJsonChnParam(void *pConfigAddr, mi_eptz_para **pptconfig_para, CJSON_HANDLE *pcjson_handle)
{
    mi_eptz_para *ptconfig_para = *pptconfig_para;
    cJSON *pJsonRoot;
    cJSON *pItem;
    int num;
    int i;

    if (pConfigAddr == NULL)
    {
        JSON_ERR(416, "Invalid parameter.\n");
        return -1;
    }

    pJsonRoot = cJSON_Parse(pConfigAddr);
    if (pJsonRoot == NULL)
    {
        JSON_ERR(420, "Parse Json buffer failed.\n");
        return -1;
    }

    num = cJSON_GetArraySize(pJsonRoot);
    if (num <= 0)
    {
        JSON_ERR(423, "Invalid array size");
        goto err;
    }
    if (num > 1)
        num = 1;

    for (i = 0; i < num; i++)
    {
        pItem = getArrayItem(pJsonRoot, i);
        if (pItem == NULL)
        {
            JSON_ERR(428, "Get array item failed.\n");
            goto err;
        }
        if (_MI_LDC_LoadEptzConfig(pItem, &ptconfig_para[i]) != 0)
        {
            JSON_ERR(431, "Parse eptz config failed. idx = %d\n", i);
            goto err;
        }
    }

    ptconfig_para->tconfig_para.out_x = 0;
    ptconfig_para->tconfig_para.out_y = 0;

    cJSON_Delete(pJsonRoot);

    return 0;

err:
    cJSON_Delete(pJsonRoot);
    return -1;
}

CJSON_HANDLE MI_LDC_ParseJsonChnParam_mulview(void *pConfigAddr)
{
    cJSON *pJsonRoot;

    if (pConfigAddr == NULL)
    {
        JSON_ERR(445, "Invalid parameter.\n");
        return NULL;
    }

    pJsonRoot = cJSON_Parse(pConfigAddr);
    if (pJsonRoot == NULL)
        JSON_ERR(449, "Invalid parameter.\n");

    return pJsonRoot;
}

int multiview_check_param(mi_eptz_para *ptconfig_para)
{
    mi_eptz_config_param *ptconfig;

    if (ptconfig_para == NULL)
        return MI_EPTZ_ERR_MULTIVIEW_CHECK_PARAM;

    ptconfig = &ptconfig_para->tconfig_para;
    if (ptconfig->screen_width <= 0 || ptconfig->screen_height <= 0)
        return MI_EPTZ_ERR_MULTIVIEW_CHECK_SCREEN_SCOPE;

    if (ptconfig->out_x < 0 || ptconfig->out_y < 0 || ptconfig->out_y >= ptconfig->screen_height || ptconfig->out_x >= ptconfig->screen_width)
        return MI_EPTZ_ERR_MULTIVIEW_CHECK_VIEW_SCOPE;

    if (ptconfig->out_y + ptconfig->out_height > ptconfig->screen_height
        || ptconfig->out_x + ptconfig->out_width > ptconfig->screen_width)
        return MI_EPTZ_ERR_MULTIVIEW_CHECK_VIEW_SCOPE;

    switch ((int)ptconfig->ldc_mode)
    {
        case LDC_MODE_1R:
        case LDC_MODE_1P_CM:
        case LDC_MODE_1P_WM:
        case LDC_MODE_1O:
        case LDC_MODE_1R_WM:
        case LDC_MODE_1P_DM:
        case LDC_MODE_CYLINDER:
            return MI_EPTZ_ERR_NONE;
        default:
            return MI_EPTZ_ERR_MULTIVIEW_CHECK_LDC_MODE;
    }
}

int MI_LDC_FillJsonChnParam(CJSON_HANDLE cjson_handle, int view_index, mi_eptz_para **pptconfig_para)
{
    mi_eptz_para *ptconfig_para = *pptconfig_para;
    cJSON *pJsonRoot = cjson_handle;
    cJSON *pViews;
    cJSON *pItem;

    if (pJsonRoot == NULL)
    {
        JSON_ERR(543, "Parse Json buffer failed.\n");
        return MI_EPTZ_ERR_PARSE_JSON_FORMAT;
    }

    pViews = cJSON_GetObjectItem(pJsonRoot, "views_config");
    if (pViews == NULL)
    {
        JSON_ERR(546, "Get views_config obj failed.\n");
        return MI_EPTZ_ERR_PARSE_JSON_FORMAT;
    }

    if (cJSON_GetArraySize(pViews) <= 0)
    {
        JSON_ERR(549, "Invalid array size");
        return MI_EPTZ_ERR_PARSE_JSON_FORMAT;
    }

    pItem = getArrayItem(pViews, view_index);
    if (pItem == NULL)
    {
        JSON_ERR(552, "Get array item failed.\n");
        return MI_EPTZ_ERR_PARSE_JSON_FORMAT;
    }

    if (_MI_LDC_LoadEptzConfig(pItem, ptconfig_para) != 0)
    {
        JSON_ERR(555, "Parse eptz config failed. idx = %d\n", view_index);
        return MI_EPTZ_ERR_PARSE_JSON_FORMAT;
    }

    ptconfig_para->tconfig_para.screen_width = getIntValue(pJsonRoot, "screen_width");
    ptconfig_para->tconfig_para.screen_height = getIntValue(pJsonRoot, "screen_height");

    return multiview_check_param(ptconfig_para);
}

int MI_LDC_GetJsonChnNum(CJSON_HANDLE cjson_handle)
{
    cJSON *pJsonRoot = cjson_handle;
    cJSON *pViews;
    int num;

    if (pJsonRoot == NULL)
    {
        JSON_ERR(575, "Parse Json buffer failed.\n");
        return -1;
    }

    pViews = cJSON_GetObjectItem(pJsonRoot, "views_config");
    if (pViews == NULL)
    {
        JSON_ERR(578, "Get views_config obj failed.\n");
        return -1;
    }

    num = cJSON_GetArraySize(pViews);
    if (num <= 0)
    {
        JSON_ERR(581, "Invalid array size");
        return -1;
    }

    return num;
}

int MI_LDC_GetJsonScreenUpdate(CJSON_HANDLE cjson_handle)
{
    cJSON *pJsonRoot = cjson_handle;
    cJSON *pItem;

    if (pJsonRoot == NULL)
    {
        JSON_ERR(595, "get Json screen update flag fail.\n");
        return -1;
    }

    pItem = cJSON_GetObjectItem(pJsonRoot, "update_screen");
    if (pItem == NULL)
    {
        JSON_ERR(598, "Get update_screen flag failed.\n");
        return -1;
    }

    return pItem->valueint;
}

int MI_LDC_GetJsonViewUpdate(CJSON_HANDLE cjson_handle, int view_index)
{
    cJSON *pJsonRoot = cjson_handle;
    cJSON *pViews;
    cJSON *pItem;

    if (pJsonRoot == NULL)
    {
        JSON_ERR(618, "Parse Json buffer failed.\n");
        return -1;
    }

    pViews = cJSON_GetObjectItem(pJsonRoot, "views_config");
    if (pViews == NULL)
    {
        JSON_ERR(621, "Get views_config obj failed.\n");
        return -1;
    }

    pItem = getArrayItem(pViews, view_index);
    if (pItem == NULL)
    {
        JSON_ERR(624, "Get array item failed.\n");
        return -1;
    }

    pItem = cJSON_GetObjectItem(pItem, "update_view");
    if (pItem == NULL)
    {
        JSON_ERR(627, "Get update_view falg failed.\n");
        return -1;
    }

    return pItem->valueint;
}

void MI_LDC_ReleaseJsonChnParam(CJSON_HANDLE cjson_handle)
{
    if (cjson_handle != NULL)
        cJSON_Delete(cjson_handle);
}
