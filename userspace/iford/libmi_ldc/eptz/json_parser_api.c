#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "json_parser_api.h"
#include "cjson.h"
#include "debug.h"
#include "rs_correct.h"
#include "mi_eptz_linux.h"

static int getObjItem(cJSON *jsObj, const char *key, cJSON **itemObj)
{
    int ret = 0;
    cJSON *v12 = NULL;

    if (!jsObj)
    {
        printf("ERROR [%s:%d]: Invalid parameter. jsObj = %p\n", __FUNCTION__, 13, jsObj);
        ret = -1;
    }
    else if (!key)
    {
        printf("ERROR [%s:%d]: Invalid parameter. key = %p\n", __FUNCTION__, 14, key);
        ret = -1;
    }
    else if (!itemObj)
    {
        printf("ERROR [%s:%d]: Invalid parameter. itemObj = %p\n", __FUNCTION__, 15, itemObj);
        ret = -1;
    }
    else
    {
        v12 = cJSON_GetObjectItem(jsObj, key);
        if (!v12)
        {
            printf("ERROR [%s:%d]: Can not find key： %s\n", __FUNCTION__, 18, key);
            ret = -1;
        }
        else
        {
            *itemObj = v12;
            ret = 0;
        }
    }
    return ret;
}

static int getArrayItem(cJSON *arrayObj, int itemIdx, cJSON **itemObj)
{
    int ret = 0;
    cJSON *item = NULL;

    if (!arrayObj)
    {
        printf("ERROR [%s:%d]: Invalid parameter. arrayObj = %p\n", __FUNCTION__, 30, arrayObj);
        ret = -1;
    }
    else if (!itemObj)
    {
        printf("ERROR [%s:%d]: Invalid parameter. arrayObj = %p\n", __FUNCTION__, 31, arrayObj);
        ret = -1;
    }
    else
    {
        item = cJSON_GetArrayItem(arrayObj, itemIdx);
        if (!item)
        {
            printf("ERROR [%s:%d]: Invalid parameter. tmpItemObj = %p\n", __FUNCTION__, 34, item);
            ret = -1;
        }
        else
        {
            *itemObj = item;
            ret = 0;
        }
    }
    return ret;
}

static int getIntValue(cJSON *jsObj, const char *key, int defVal, int show)
{
    cJSON *item;

    item = cJSON_GetObjectItem(jsObj, key);
    if (item)
    {
        if (item->type == 8)
        {
            if (DEB_MSG_LEVL & 1024)
            {
                printf("[DEBUG] func: %s, line: %d: %s: %d\n", __FUNCTION__, 50, key, item->valueint);
            }
            return item->valueint;
        }
        printf("INFO [%s:%d]: Node: %s is not number type\n", __FUNCTION__, 56, key);
        return defVal;
    }
    if (show)
    {
        printf("INFO [%s:%d]: Can not find key： %s, in node: %s\n", __FUNCTION__, 64, key, jsObj->string);
    }
    return defVal;
}

static double getDoubleVal(cJSON *jsObj, const char *key, double defVal, int show)
{
    cJSON *item;

    item = cJSON_GetObjectItem(jsObj, key);
    if (item)
    {
        if (item->type == 8)
        {
            if (DEB_MSG_LEVL & 1024)
            {
                printf("[DEBUG] func: %s, line: %d: %s: %f\n", __FUNCTION__, 78, key, item->valuedouble);
            }
            return item->valuedouble;
        }
        else
        {
            printf("INFO [%s:%d]: Node: %s is not number type\n", __FUNCTION__, 84, key);
            return defVal;
        }
    }
    else
    {
        if (show)
        {
            printf("INFO [%s:%d]: Can not find key： %s, in node: %s\n", __FUNCTION__, 92, key, jsObj->string);
        }
        return defVal;
    }
}

static int _MI_LDC_LoadArrayIntValue(cJSON *arrayObj, int *array, int *arrayLen)
{
    int ret = 0;
    int v24 = 0;
    int v28 = 0;
    int v32 = 0;
    int i = 0;
    cJSON *itemObj = NULL;

    if (!arrayObj)
    {
        printf("ERROR [%s:%d]: Invalid parameter.\n", __FUNCTION__, 104);
        ret = -1;
    }
    else if (!array)
    {
        printf("ERROR [%s:%d]: Invalid parameter.\n", __FUNCTION__, 105);
        ret = -1;
    }
    else
    {
        v28 = cJSON_GetArraySize(arrayObj);
        v32 = v28 < *arrayLen ? v28 : *arrayLen;
        for (i = 0; i < v32; i++)
        {
            v24 = getArrayItem(arrayObj, i, &itemObj);
            if (v24)
            {
                printf("ERROR [%s:%d]: Get array item failed.\n", __FUNCTION__, 114);
                ret = -1;
                goto exit;
            }
            array[i] = itemObj->valuedouble;
            if (DEB_MSG_LEVL & 1024)
            {
                printf("[DEBUG] func: %s, line: %d: index: %d: %d\n", __FUNCTION__, 117, i, array[i]);
            }
        }
        *arrayLen = v32;
        ret = 0;
    }
exit:
    return ret;
}

static int _MI_LDC_LoadArrayFloat(cJSON *arrayObj, float *array, int *arrayLen)
{
    int ret = 0;
    int v24 = 0;
    int v28 = 0;
    int v32 = 0;
    int i = 0;
    cJSON *itemObj = NULL;

    if (!arrayObj)
    {
        printf("ERROR [%s:%d]: Invalid parameter.\n", __FUNCTION__, 135);
        ret = -1;
    }
    else if (!array)
    {
        printf("ERROR [%s:%d]: Invalid parameter.\n", __FUNCTION__, 136);
        ret = -1;
    }
    else
    {
        v28 = cJSON_GetArraySize(arrayObj);
        v32 = v28 < *arrayLen ? v28 : *arrayLen;
        for (i = 0; i < v32; i++)
        {
            v24 = getArrayItem(arrayObj, i, &itemObj);
            if (v24)
            {
                printf("ERROR [%s:%d]: Get array item failed.\n", __FUNCTION__, 145);
                ret = -1;
                goto exit;
            }
            array[i] = itemObj->valuedouble;
            if (DEB_MSG_LEVL & 1024)
            {
                printf("[DEBUG] func: %s, line: %d: index: %d: %f\n", __FUNCTION__, 148, i, (double)array[i]);
            }
        }
        *arrayLen = v32;
        ret = 0;
    }
exit:
    return ret;
}

static int _MI_LDC_LoadArrayInt(cJSON *arrayObj, int *array, int *arrayLen)
{
    int ret = 0;
    int v24 = 0;
    int v28 = 0;
    int v32 = 0;
    int i = 0;
    size_t v36 = 0;
    cJSON *itemObj = NULL;

    if (!arrayObj)
    {
        printf("ERROR [%s:%d]: Invalid parameter.\n", __FUNCTION__, 167);
        ret = -1;
    }
    else if (!array)
    {
        printf("ERROR [%s:%d]: Invalid parameter.\n", __FUNCTION__, 168);
        ret = -1;
    }
    else
    {
        v28 = cJSON_GetArraySize(arrayObj);
        v32 = v28 < *arrayLen ? v28 : *arrayLen;
        for (i = 0; i < v32; i++)
        {
            v24 = getArrayItem(arrayObj, i, &itemObj);
            if (v24)
            {
                printf("ERROR [%s:%d]: Get array item failed.\n", __FUNCTION__, 177);
                ret = -1;
                goto exit;
            }
            if (!itemObj->valuestring)
            {
                ret = -1;
                goto exit;
            }
            v36 = strlen(itemObj->valuestring);
            array[i] = v36;
            if (DEB_MSG_LEVL & 1024)
            {
                printf("[DEBUG] func: %s, line: %d: index: %d: %d\n", __FUNCTION__, 181, i, array[i]);
            }
        }
        *arrayLen = v32;
        ret = 0;
    }
exit:
    return ret;
}

static int _MI_LDC_LoadArrayStr(cJSON *arrayObj, char **array, int strLen, int *arrayLen)
{
    int ret = 0;
    int v24 = 0;
    int v28 = 0;
    int v32 = 0;
    int i = 0;
    cJSON *itemObj = NULL;

    if (!arrayObj)
    {
        printf("ERROR [%s:%d]: Invalid parameter.\n", __FUNCTION__, 199);
        ret = -1;
    }
    else if (!array)
    {
        printf("ERROR [%s:%d]: Invalid parameter.\n", __FUNCTION__, 200);
        ret = -1;
    }
    else
    {
        v32 = cJSON_GetArraySize(arrayObj);
        v28 = v32 < *arrayLen ? v32 : *arrayLen;
        for (i = 0; i < v28; i++)
        {
            v24 = getArrayItem(arrayObj, i, &itemObj);
            if (v24)
            {
                printf("ERROR [%s:%d]: Get array item failed. itemIdx = %d\n", __FUNCTION__, 209, i);
                ret = -1;
                goto exit;
            }
            if (!itemObj->valuestring)
            {
                printf("ERROR [%s:%d]: Not a string. itemIdx = %d\n", __FUNCTION__, 210, i);
                ret = -1;
                goto exit;
            }
            if (strLen <= (int)strlen(itemObj->valuestring))
            {
                memcpy(array[i], itemObj->valuestring, strLen - 1);
                array[i][strLen - 1] = 0;
            }
            else
            {
                strcpy(array[i], itemObj->valuestring);
            }
            if (DEB_MSG_LEVL & 1024)
            {
                printf("[DEBUG] func: %s, line: %d: index: %d: %s\n", __FUNCTION__, 221, i, array[i]);
            }
        }
        *arrayLen = v28;
        ret = 0;
    }
exit:
    return ret;
}

static int _MI_LDC_LoadPathName(cJSON *jsObj, mi_eptz_config_param *config_para)
{
    char *array[10];
    int ret = 0;
    int v16 = 0;
    int arrayLen = 0;
    int i = 0;

    if (!jsObj)
    {
        printf("ERROR [%s:%d]: Invalid parameter.\n", __FUNCTION__, 238);
        ret = -1;
    }
    else if (!config_para)
    {
        printf("ERROR [%s:%d]: Invalid parameter.\n", __FUNCTION__, 239);
        ret = -1;
    }
    else
    {
        for (i = 0; i <= 9; i++)
        {
            array[i] = config_para->path_name[i];
        }
        arrayLen = 10;
        v16 = _MI_LDC_LoadArrayStr(jsObj, array, 512, &arrayLen);
        if (v16)
        {
            printf("ERROR [%s:%d]: Load array string failed.\n", __FUNCTION__, 246);
            ret = -1;
        }
        else
        {
            ret = 0;
        }
    }
    return ret;
}

static int _MI_LDC_LoadEptzConfigPara(cJSON *jsObj, mi_eptz_config_param *config_para)
{
    int ret = 0;
    int v12 = 0;
    int arrayLen = 0;
    cJSON *itemObj = NULL;

    if (!jsObj)
    {
        printf("ERROR [%s:%d]: Invalid parameter.\n", __FUNCTION__, 270);
        ret = -1;
    }
    else if (!config_para)
    {
        printf("ERROR [%s:%d]: Invalid parameter.\n", __FUNCTION__, 271);
        ret = -1;
    }
    else
    {
        v12 = getObjItem(jsObj, "path_name", &itemObj);
        if (v12)
        {
            printf("ERROR [%s:%d]: Get path name failed.\n", __FUNCTION__, 275);
            ret = -1;
        }
        else
        {
            v12 = _MI_LDC_LoadPathName(itemObj, config_para);
            if (v12)
            {
                printf("ERROR [%s:%d]: Load path name failed.\n", __FUNCTION__, 278);
                ret = -1;
            }
            else
            {
                arrayLen = 10;
                v12 = _MI_LDC_LoadArrayInt(itemObj, config_para->path_name_len, &arrayLen);
                if (v12)
                {
                    printf("ERROR [%s:%d]: Load path name len failed.\n", __FUNCTION__, 282);
                    ret = -1;
                }
                else
                {
                    config_para->ldc_mode = getIntValue(jsObj, "ldc_mode", 0, 1);
                    config_para->in_width = getIntValue(jsObj, "in_width", 0, 1);
                    config_para->in_height = getIntValue(jsObj, "in_height", 0, 1);
                    config_para->out_width = getIntValue(jsObj, "out_width", 0, 1);
                    config_para->out_height = getIntValue(jsObj, "out_height", 0, 1);
                    config_para->grid_size = getIntValue(jsObj, "grid_size", 0, 1);
                    config_para->grid_size_h = getIntValue(jsObj, "grid_size_h", 0, 1);
                    config_para->connect_type = getIntValue(jsObj, "connect_type", 0, 1);
                    config_para->bboxH_max = getIntValue(jsObj, "bboxH_max", 200, 1);
                    config_para->tileH_max = getIntValue(jsObj, "tileH_max", 200, 1);
                    config_para->disable_split_map = getIntValue(jsObj, "disable_split_map", 0, 1);
                    config_para->hw_mode = getIntValue(jsObj, "hw_mode", 0, 1);
                    config_para->table_width = getIntValue(jsObj, "table_width", 0, 1);
                    config_para->xBaseBits = getIntValue(jsObj, "xBaseBits", 0, 0);
                    config_para->yBaseBits = getIntValue(jsObj, "yBaseBits", 0, 0);
                    config_para->crop_en = getIntValue(jsObj, "crop_en", 0, 0);
                    config_para->table_mode = getIntValue(jsObj, "table_mode", 0, 0);
                    config_para->split_mode = getIntValue(jsObj, "split_mode", 0, 0);
                    config_para->mask_en = getIntValue(jsObj, "mask_en", 0, 0);
                    if (config_para->ldc_mode != LDC_MODE_MAP2BIN)
                    {
                        config_para->VerticalNum = getIntValue(jsObj, "VerticalNum", 0, 1);
                        config_para->in_xc = getIntValue(jsObj, "in_xc", 0, 1);
                        config_para->in_yc = getIntValue(jsObj, "in_yc", 0, 1);
                        config_para->in_fisheye_radius = getIntValue(jsObj, "in_fisheye_radius", 0, 1);
                        config_para->pan_min = getIntValue(jsObj, "pan_min", 0, 1);
                        config_para->pan_max = getIntValue(jsObj, "pan_max", 0, 1);
                        config_para->tilt_min = getIntValue(jsObj, "tilt_min", 0, 1);
                        config_para->tilt_max = getIntValue(jsObj, "tilt_max", 0, 1);
                        config_para->zoom_min = getIntValue(jsObj, "zoom_min", 0, 1);
                        config_para->zoom_max = getIntValue(jsObj, "zoom_max", 0, 1);
                        config_para->rotate_min = getIntValue(jsObj, "rotate_min", 0, 1);
                        config_para->rotate_max = getIntValue(jsObj, "rotate_max", 0, 1);
                        config_para->radius_min = getIntValue(jsObj, "radius_min", 0, 1);
                        config_para->radius_max = getIntValue(jsObj, "radius_max", 0, 1);
                        config_para->in_xc_offset = getIntValue(jsObj, "in_xc_offset", 0, 1);
                        config_para->in_yc_offset = getIntValue(jsObj, "in_yc_offset", 0, 1);
                        config_para->ldc_eis_split = getIntValue(jsObj, "ldc_eis_split", 0, 0);
                        config_para->fov_out_1p = getIntValue(jsObj, "fov_out_1p", 0, 1);
                        config_para->map_width = getIntValue(jsObj, "map_width", 0, 1);
                        config_para->map_height = getIntValue(jsObj, "map_height", 0, 1);
                        config_para->output_offset_x = getIntValue(jsObj, "output_offset_x", 0, 1);
                        config_para->output_offset_y = getIntValue(jsObj, "output_offset_y", 0, 1);
                        config_para->x_resize_ratio = getIntValue(jsObj, "x_resize_ratio", 0, 0);
                        config_para->y_resize_ratio = getIntValue(jsObj, "y_resize_ratio", 0, 0);
                        config_para->resize_crop_flag = getIntValue(jsObj, "resize_crop_flag", 0, 0);
                        config_para->calib_type = getIntValue(jsObj, "calib_type", 0, 1);
                        config_para->out_x = getIntValue(jsObj, "out_x", 0, 0);
                        config_para->out_y = getIntValue(jsObj, "out_y", 0, 0);
                        config_para->pixel_size = getIntValue(jsObj, "pixel_size", 0, 0);
                    }
                    if (config_para->ldc_mode == LDC_MODE_RSC && !config_para->ldc_eis_split)
                    {
                        config_para->map_ratio = getIntValue(jsObj, "map_ratio", 0, 1);
                        itemObj = cJSON_GetObjectItem(jsObj, "eis_para");
                        if (itemObj)
                        {
                            arrayLen = 32;
                            v12 = _MI_LDC_LoadArrayIntValue(itemObj, config_para->ex_eis_para, &arrayLen);
                            if (v12)
                            {
                                printf("ERROR [%s:%d]: Load eis_para failed.\n", __FUNCTION__, 349);
                                ret = -1;
                                goto exit;
                            }
                        }
                    }
                    config_para->ptchnattr = NULL;
                    ret = 0;
                }
            }
        }
    }
exit:
    return ret;
}

static int _MI_LDC_LoadZoomLnes(cJSON *jsObj, zoom_lens_param *zl_param)
{
    int ret = 0;

    if (!jsObj)
    {
        printf("ERROR [%s:%d]: Invalid parameter.\n", __FUNCTION__, 369);
        ret = -1;
    }
    else if (!zl_param)
    {
        printf("ERROR [%s:%d]: Invalid parameter.\n", __FUNCTION__, 370);
        ret = -1;
    }
    else
    {
        zl_param->fov_h = getDoubleVal(jsObj, "fov_h", 0, 1);
        zl_param->fov_v = getDoubleVal(jsObj, "fov_v", 0, 1);
        ret = 0;
    }
    return ret;
}

static void _MI_LDC_LoadDoorBell(cJSON *jsObj, mi_eptz_doorbell *doorbell_param)
{
    doorbell_param->fx = getDoubleVal(jsObj, "fx", 0, 0);
    doorbell_param->fy = getDoubleVal(jsObj, "fy", 0, 0);
    doorbell_param->a = getDoubleVal(jsObj, "a", 1.0, 0);
    doorbell_param->b = getDoubleVal(jsObj, "b", 1.0, 0);
    doorbell_param->scale = getDoubleVal(jsObj, "scale", 1.5, 0);
}

static int _MI_LDC_LoadEptzBlk(cJSON *jsObj, mi_eptz_blk *blk)
{
    int ret = 0;

    if (!jsObj)
    {
        printf("ERROR [%s:%d]: Invalid parameter.\n", __FUNCTION__, 406);
        ret = -1;
    }
    else if (!blk)
    {
        printf("ERROR [%s:%d]: Invalid parameter.\n", __FUNCTION__, 407);
        ret = -1;
    }
    else
    {
        blk->x = getIntValue(jsObj, "x", 0, 1);
        blk->y = getIntValue(jsObj, "y", 0, 1);
        blk->w = getIntValue(jsObj, "w", 0, 1);
        blk->h = getIntValue(jsObj, "h", 0, 1);
        ret = 0;
    }
    return ret;
}

static int _MI_LDC_LoadPersMatrix(cJSON *jsObj, float *matrix)
{
    int bits[9] = {14, 14, 3, 14, 14, 3, 25, 25, 3};
    int i;
    int v20;
    int *matrix2;
    int err;
    int arrayLen;

    err = 0;
    v20 = 0;
    arrayLen = 0;
    if (!jsObj)
    {
        printf("ERROR [%s:%d]: Invalid parameter.\n", __FUNCTION__, 427);
        err = -1;
    }
    else if (!matrix)
    {
        printf("ERROR [%s:%d]: Invalid parameter.\n", __FUNCTION__, 428);
        err = -1;
    }
    else
    {
        arrayLen = 9;
        v20 = _MI_LDC_LoadArrayFloat(jsObj, matrix, &arrayLen);
        if (v20)
        {
            printf("ERROR [%s:%d]: Load persMatrix failed.\n", __FUNCTION__, 432);
            err = -1;
        }
        else
        {
            matrix2 = (int *)matrix;
            for (i = 0; (unsigned int)i <= 8; i++)
            {
                matrix2[i] = FLOAT_TO_FIX_I7(matrix[i], bits[i], &err);
                if (err)
                {
                    printf("ERROR [%s:%d]: convert persMatrix failed.\n", __FUNCTION__, 440);
                    err = -1;
                    goto exit;
                }
            }
            err = 0;
        }
    }
exit:
    return err;
}

static int _MI_LDC_LoadEptzConfig(cJSON *jsObj, mi_eptz_para *para)
{
    int ret = 0;
    int v12 = 0;
    cJSON *jsObj2 = NULL;
    cJSON *jsObj3 = NULL;
    cJSON *jsObj4 = NULL;
    cJSON *jsObj5 = NULL;
    cJSON *jsObj6 = NULL;

    if (!jsObj)
    {
        printf("ERROR [%s:%d]: Invalid parameter.\n", __FUNCTION__, 460);
        ret = -1;
    }
    else if (!para)
    {
        printf("ERROR [%s:%d]: Invalid parameter.\n", __FUNCTION__, 461);
        ret = -1;
    }
    else
    {
        jsObj2 = cJSON_GetObjectItem(jsObj, "ptconfig_para");
        if (!jsObj2)
        {
            ret = -1;
        }
        else
        {
            v12 = _MI_LDC_LoadEptzConfigPara(jsObj2, &para->tconfig_para);
            if (v12)
            {
                printf("ERROR [%s:%d]: Load ptconfig_para failed.\n", __FUNCTION__, 466);
                ret = -1;
            }
            else
            {
                para->deb_state = getIntValue(jsObj, "deb_state", 0, 0);
                para->view_index = getIntValue(jsObj, "view_index", 0, 0);
                if (para->tconfig_para.ldc_mode != LDC_MODE_MAP2BIN)
                {
                    para->pan = getIntValue(jsObj, "pan", 0, 1);
                    para->tilt = getIntValue(jsObj, "tilt", 0, 1);
                    para->rotate = getIntValue(jsObj, "rotate", 0, 1);
                    para->zoom = getDoubleVal(jsObj, "zoom", 0, 1);
                    para->zoom_h = getDoubleVal(jsObj, "zoom_h", 0, 1);
                    para->zoom_v = getDoubleVal(jsObj, "zoom_v", 0, 1);
                    para->fc = getDoubleVal(jsObj, "fc", 0, 1);
                    para->out_rot = getIntValue(jsObj, "out_rot", 0, 1);
                    para->r_inside = getIntValue(jsObj, "r_inside", 0, 1);
                    para->r_outside = getIntValue(jsObj, "r_outside", 0, 1);
                    para->theta_start = getIntValue(jsObj, "theta_start", 0, 1);
                    para->theta_end = getIntValue(jsObj, "theta_end", 0, 1);
                    para->distort_intensity = getIntValue(jsObj, "distort_intensity", 0, 1);
                }
                if (para->tconfig_para.calib_type == 3)
                {
                    jsObj3 = cJSON_GetObjectItem(jsObj, "zoom_lens_param");
                    if (!jsObj3)
                    {
                        printf("ERROR [%s:%d]: Get zoom_lens_param obj failed.\n", __FUNCTION__, 490);
                        ret = -1;
                        goto exit;
                    }
                    v12 = _MI_LDC_LoadZoomLnes(jsObj3, &para->zl_param);
                    if (v12)
                    {
                        printf("ERROR [%s:%d]: Load zoom_lens_param failed.\n", __FUNCTION__, 492);
                        ret = -1;
                        goto exit;
                    }
                }
                if (para->tconfig_para.ldc_mode == LDC_MODE_RSC || para->tconfig_para.ldc_mode == LDC_MODE_PERSPECTIVE)
                {
                    jsObj4 = cJSON_GetObjectItem(jsObj, "rsc_region");
                    if (!jsObj4)
                    {
                        printf("ERROR [%s:%d]: Get rsc_region obj failed.\n", __FUNCTION__, 498);
                        ret = -1;
                        goto exit;
                    }
                    v12 = _MI_LDC_LoadEptzBlk(jsObj4, &para->rsc_region);
                    if (v12)
                    {
                        printf("ERROR [%s:%d]: Load rsc_region failed.\n", __FUNCTION__, 500);
                        ret = -1;
                        goto exit;
                    }
                    jsObj5 = cJSON_GetObjectItem(jsObj, "m33");
                    if (!jsObj5)
                    {
                        printf("ERROR [%s:%d]: Get m33 obj failed.\n", __FUNCTION__, 503);
                        ret = -1;
                        goto exit;
                    }
                    v12 = _MI_LDC_LoadPersMatrix(jsObj5, para->m33);
                    if (v12)
                    {
                        printf("ERROR [%s:%d]: Load m33 failed.\n", __FUNCTION__, 505);
                        ret = -1;
                        goto exit;
                    }
                }
                if (para->tconfig_para.ldc_mode == LDC_MODE_DOORBELL)
                {
                    jsObj6 = cJSON_GetObjectItem(jsObj, "doorbell_param");
                    _MI_LDC_LoadDoorBell(jsObj6, &para->doorbell_param);
                }
            }
        }
    }
exit:
    return ret;
}

int MI_LDC_ParseJsonChnParam(void *pConfigAddr, mi_eptz_para **pptconfig_para, CJSON_HANDLE *pcjson_handle)
{
    int ret = -1;
    int v16 = 0;
    int i = 0;
    cJSON *array = NULL;
    int v24 = 0;
    cJSON *itemObj = NULL;
    mi_eptz_para *v28 = NULL;

    if (!pConfigAddr)
    {
        printf("ERROR [%s:%d]: Invalid parameter.\n", __FUNCTION__, 528);
        ret = -1;
    }
    else if (!pptconfig_para)
    {
        printf("ERROR [%s:%d]: Invalid parameter.\n", __FUNCTION__, 529);
        ret = -1;
    }
    else
    {
        v28 = *pptconfig_para;
        array = cJSON_Parse(pConfigAddr);
        if (!array)
        {
            printf("ERROR [%s:%d]: Parse Json buffer failed.\n", __FUNCTION__, 534);
            ret = -1;
        }
        else
        {
            v24 = cJSON_GetArraySize(array);
            if (v24 <= 0)
            {
                printf("ERROR [%s:%d]: Invalid array size", __FUNCTION__, 537);
                ret = -1;
            }
            else
            {
                for (i = 0; i < v24; i++)
                {
                    v16 = getArrayItem(array, i, &itemObj);
                    if (v16)
                    {
                        printf("ERROR [%s:%d]: Get array item failed.\n", __FUNCTION__, 542);
                        ret = -1;
                        goto exit;
                    }
                    v16 = _MI_LDC_LoadEptzConfig(itemObj, v28 + i);
                    if (v16)
                    {
                        ret = -1;
                        goto exit;
                    }
                }
                v28->tconfig_para.out_x = 0;
                v28->tconfig_para.out_y = 0;
                ret = 0;
            }
        }
    }
exit:
    cJSON_Delete(array);
    return ret;
}

CJSON_HANDLE MI_LDC_ParseJsonChnParam_mulview(void *pConfigAddr)
{
    cJSON *v8 = NULL;

    if (!pConfigAddr)
    {
        printf("ERROR [%s:%d]: Invalid parameter.\n", __FUNCTION__, 563);
        v8 = NULL;
    }
    else
    {
        v8 = cJSON_Parse(pConfigAddr);
        if (!v8)
        {
            printf("ERROR [%s:%d]: Invalid parameter.\n", __FUNCTION__, 567);
            v8 = NULL;
        }
    }
    return v8;
}

int multiview_check_param(mi_eptz_para *ptconfig_para)
{
    int ret = MI_EPTZ_ERR_NONE;
    int screen_height = 0;
    int screen_width = 0;
    int out_x = 0;
    int out_y = 0;
    int out_x_sum = 0;
    int out_y_sum = 0;
    int out_width = 0;
    int out_height = 0;
    mi_LDC_MODE ldc_mode;

    if (!ptconfig_para)
    {
        ret = MI_EPTZ_ERR_MULTIVIEW_CHECK_PARAM;
        return ret;
    }
    ldc_mode = ptconfig_para->tconfig_para.ldc_mode;
    screen_height = ptconfig_para->tconfig_para.screen_height;
    screen_width = ptconfig_para->tconfig_para.screen_width;
    out_x = ptconfig_para->tconfig_para.out_x;
    out_y = ptconfig_para->tconfig_para.out_y;
    out_width = ptconfig_para->tconfig_para.out_width;
    out_height = ptconfig_para->tconfig_para.out_height;
    out_x_sum = out_x + out_width - 1;
    out_y_sum = out_y + out_height - 1;
    if (screen_width <= 0)
    {
        ret = MI_EPTZ_ERR_MULTIVIEW_CHECK_SCREEN_SCOPE;
        return ret;
    }
    if (out_x < 0 || screen_width <= out_x || screen_height <= out_y || screen_width <= out_x_sum || screen_height <= out_y_sum)
    {
        ret = MI_EPTZ_ERR_MULTIVIEW_CHECK_VIEW_SCOPE;
        return ret;
    }
    if (ldc_mode != LDC_MODE_1R && ldc_mode != LDC_MODE_1R_WM && ldc_mode != LDC_MODE_1P_CM && ldc_mode != LDC_MODE_1P_WM && ldc_mode != LDC_MODE_1P_DM && ldc_mode != LDC_MODE_CYLINDER && ldc_mode != LDC_MODE_1O)
    {
        ret = MI_EPTZ_ERR_MULTIVIEW_CHECK_LDC_MODE;
        return ret;
    }
    return ret;
}

int MI_LDC_FillJsonChnParam(CJSON_HANDLE cjson_handle, int view_index, mi_eptz_para **pptconfig_para)
{
    int ret = MI_EPTZ_ERR_NONE;
    int v12 = 0;
    int v16 = 0;
    CJSON_HANDLE cjson_handle2 = NULL;
    cJSON *itemObj = NULL;
    cJSON *array = NULL;
    mi_eptz_para *para = NULL;

    para = *pptconfig_para;
    cjson_handle2 = cjson_handle;
    if (!cjson_handle2)
    {
        printf("ERROR [%s:%d]: Parse Json buffer failed.\n", __FUNCTION__, 661);
        ret = MI_EPTZ_ERR_PARSE_JSON_FORMAT;
    }
    else
    {
        array = cJSON_GetObjectItem(cjson_handle2, "views_config");
        if (!array)
        {
            printf("ERROR [%s:%d]: Get views_config obj failed.\n", __FUNCTION__, 664);
            ret = MI_EPTZ_ERR_PARSE_JSON_FORMAT;
        }
        else
        {
            v16 = cJSON_GetArraySize(array);
            if (v16 <= 0)
            {
                printf("ERROR [%s:%d]: Invalid array size", __FUNCTION__, 667);
                ret = MI_EPTZ_ERR_PARSE_JSON_FORMAT;
            }
            else
            {
                v12 = getArrayItem(array, view_index, &itemObj);
                if (v12)
                {
                    printf("ERROR [%s:%d]: Get array item failed.\n", __FUNCTION__, 670);
                    ret = MI_EPTZ_ERR_PARSE_JSON_FORMAT;
                }
                else
                {
                    v12 = _MI_LDC_LoadEptzConfig(itemObj, para);
                    if (v12)
                    {
                        printf("ERROR [%s:%d]: Parse eptz config failed. idx = %d\n", __FUNCTION__, 673, view_index);
                        ret = MI_EPTZ_ERR_PARSE_JSON_FORMAT;
                    }
                    else
                    {
                        para->tconfig_para.screen_width = getIntValue(cjson_handle, "screen_width", 0, 1);
                        para->tconfig_para.screen_height = getIntValue(cjson_handle, "screen_height", 0, 1);
                        ret = multiview_check_param(para);
                    }
                }
            }
        }
    }
    return ret;
}

int MI_LDC_GetJsonChnNum(CJSON_HANDLE cjson_handle)
{
    int ret = -1;
    int v12 = 0;
    CJSON_HANDLE cjson_handle2 = NULL;
    cJSON *array = NULL;

    cjson_handle2 = cjson_handle;
    if (!cjson_handle2)
    {
        printf("ERROR [%s:%d]: Parse Json buffer failed.\n", __FUNCTION__, 693);
        ret = -1;
    }
    else
    {
        array = cJSON_GetObjectItem(cjson_handle2, "views_config");
        if (!array)
        {
            printf("ERROR [%s:%d]: Get views_config obj failed.\n", __FUNCTION__, 696);
            ret = -1;
        }
        else
        {
            v12 = cJSON_GetArraySize(array);
            if (v12 <= 0)
            {
                printf("ERROR [%s:%d]: Invalid array size", __FUNCTION__, 699);
                ret = -1;
            }
            else
            {
                ret = v12;
            }
        }
    }
    return ret;
}

int MI_LDC_GetJsonScreenUpdate(CJSON_HANDLE cjson_handle)
{
    int ret = -1;
    CJSON_HANDLE cjson_handle2 = NULL;
    cJSON *v16 = NULL;

    cjson_handle2 = cjson_handle;
    if (!cjson_handle2)
    {
        ret = -1;
    }
    else
    {
        v16 = cJSON_GetObjectItem(cjson_handle2, "update_screen");
        if (!v16)
        {
            ret = -1;
        }
        else
        {
            ret = v16->valueint;
        }
    }
    return ret;
}

int MI_LDC_GetJsonViewUpdate(CJSON_HANDLE cjson_handle, int view_index)
{
    int ret = -1;
    int v12 = 0;
    CJSON_HANDLE cjson_handle2 = NULL;
    cJSON *itemObj = NULL;
    cJSON *arrayObj = NULL;
    cJSON *v24 = NULL;

    cjson_handle2 = cjson_handle;
    if (!cjson_handle2)
    {
        printf("ERROR [%s:%d]: Parse Json buffer failed.\n", __FUNCTION__, 736);
        ret = -1;
    }
    else
    {
        arrayObj = cJSON_GetObjectItem(cjson_handle2, "views_config");
        if (!arrayObj)
        {
            printf("ERROR [%s:%d]: Get views_config obj failed.\n", __FUNCTION__, 739);
            ret = -1;
        }
        else
        {
            v12 = getArrayItem(arrayObj, view_index, &itemObj);
            if (v12)
            {
                printf("ERROR [%s:%d]: Get array item failed.\n", __FUNCTION__, 742);
                ret = -1;
            }
            else
            {
                v24 = cJSON_GetObjectItem(itemObj, "update_view");
                if (!v24)
                {
                    printf("ERROR [%s:%d]: Get update_view falg failed.\n", __FUNCTION__, 745);
                    ret = -1;
                }
                else
                {
                    ret = v24->valueint;
                }
            }
        }
    }
    return ret;
}

void MI_LDC_ReleaseJsonChnParam(CJSON_HANDLE cjson_handle)
{
    if (cjson_handle)
    {
        cJSON_Delete(cjson_handle);
    }
}
