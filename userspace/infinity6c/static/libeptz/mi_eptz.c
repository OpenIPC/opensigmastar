#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "eptz.h"
#include "mi_st_stitch.h"
#include "mi_stitch.h"
#include "st_stitch.h"
#include "stitch.h"

mi_eptz_err mi_eptz_config_parse(char *pfile_name, mi_eptz_config_param *tconfig_para)
{
    BOOL folder_in_empty_f = 1;
    FILE *pfile_config;
    char *list_line;
    int i;
    int char_count = 0;
    int line_len;
    int path_bin_index;
    int *plname_len;
    mi_eptz_err ret = MI_EPTZ_ERR_NONE;

    list_line = (char *)malloc(512);
    if (list_line == NULL)
    {
        printf("ERROR: can't allocate memory\n");
        return MI_EPTZ_ERR_PARSE_LINE_BUFFER;
    }
    memset(tconfig_para, 0, sizeof(mi_eptz_config_param));
    pfile_config = fopen(pfile_name, "r");
    if (pfile_config == NULL)
    {
        printf("ERROR: can't open configuration file %s\n", pfile_name);
        ret = MI_EPTZ_ERR_PARSE_FILE_READ;
        goto free_line;
    }
    memset(tconfig_para->path_name_len, 0, sizeof(tconfig_para->path_name_len));
    if (fgets(list_line, 512, pfile_config) == NULL)
    {
        printf("ERROR: the line is empty %s\n", pfile_name);
        ret = MI_EPTZ_ERR_PARSE_FILE_READ;
        goto close_file;
    }
    line_len = strlen(list_line);
    tconfig_para->hw_mode = -1;
    i = 0;
    while (i < line_len)
    {
        while (i < line_len - 1 && list_line[i] != '-')
        {
            i++;
        }
        i++;
        switch (list_line[i])
        {
        case 'i':
            folder_in_empty_f = 0;
            i += 2;
            plname_len = &tconfig_para->path_name_len[PATH_IN_FOLDER];
            while (i < line_len && !isspace(list_line[i]) && *plname_len < (int)sizeof(tconfig_para->path_name[0]) - 1)
            {
                tconfig_para->path_name[PATH_IN_FOLDER][*plname_len] = list_line[i];
                i++;
                (*plname_len)++;
            }
            tconfig_para->path_name[PATH_IN_FOLDER][*plname_len] = '\0';
            break;
        case 'o':
            i += 2;
            plname_len = &tconfig_para->path_name_len[PATH_OUT_FOLDER];
            while (i < line_len && !isspace(list_line[i]) && *plname_len < (int)sizeof(tconfig_para->path_name[0]) - 1)
            {
                tconfig_para->path_name[PATH_OUT_FOLDER][*plname_len] = list_line[i];
                i++;
                (*plname_len)++;
            }
            tconfig_para->path_name[PATH_OUT_FOLDER][*plname_len] = '\0';
            break;
        case 'b':
            switch (list_line[i + 1])
            {
            case 'x':
                i += 3;
                path_bin_index = PATH_MAP_X;
                break;
            case 'y':
                i += 3;
                path_bin_index = PATH_MAP_Y;
                break;
            case 'p':
                i += 3;
                path_bin_index = PATH_MAP_X_2;
                break;
            case 'q':
                i += 3;
                path_bin_index = PATH_MAP_Y_2;
                break;
            default:
                i += 2;
                path_bin_index = PATH_LDC_BIN;
                break;
            }
            plname_len = &tconfig_para->path_name_len[path_bin_index];
            while (i < line_len && !isspace(list_line[i]) && *plname_len < (int)sizeof(tconfig_para->path_name[0]) - 1)
            {
                tconfig_para->path_name[path_bin_index][*plname_len] = list_line[i];
                i++;
                (*plname_len)++;
            }
            tconfig_para->path_name[path_bin_index][*plname_len] = '\0';
            break;
        case 'f':
            if (list_line[i + 1] == 'v')
            {
                i += 3;
                if (sscanf(&list_line[i], "%d%n", &tconfig_para->fov_out_1p, &char_count) != 1)
                {
                    ret = MI_EPTZ_ERR_PARSE_FOV_OUT_1P;
                }
                if (tconfig_para->fov_out_1p < 0 || tconfig_para->fov_out_1p > 360)
                {
                    printf("%d:%d -f over FOV range from 0 to 360\n", 0, i);
                    ret = MI_EPTZ_ERR_PARSE_FOV_OUT_1P;
                }
                i += char_count;
            }
            else
            {
                i += 2;
                if (sscanf(&list_line[i], "%d%n", &tconfig_para->frame_cnt, &char_count) != 1)
                {
                    ret = MI_EPTZ_ERR_FRAME_NUMBER;
                }
                if (tconfig_para->frame_cnt < 2 || tconfig_para->frame_cnt > 4)
                {
                    printf("%d:%d -f expects 2, 3 or 4\n", 0, i);
                    ret = MI_EPTZ_ERR_FRAME_NUMBER;
                }
                i += char_count;
            }
            break;
        case 'g':
            i += 2;
            plname_len = &tconfig_para->path_name_len[PATH_SRC_IMAGE];
            while (i < line_len && !isspace(list_line[i]) && *plname_len < (int)sizeof(tconfig_para->path_name[0]) - 1)
            {
                tconfig_para->path_name[PATH_SRC_IMAGE][*plname_len] = list_line[i];
                i++;
                (*plname_len)++;
            }
            tconfig_para->path_name[PATH_SRC_IMAGE][*plname_len] = '\0';
            break;
        case 'q':
            i += 2;
            plname_len = &tconfig_para->path_name_len[PATH_SRC_IMAGE_2];
            while (i < line_len && !isspace(list_line[i]) && *plname_len < (int)sizeof(tconfig_para->path_name[0]) - 1)
            {
                tconfig_para->path_name[PATH_SRC_IMAGE_2][*plname_len] = list_line[i];
                i++;
                (*plname_len)++;
            }
            tconfig_para->path_name[PATH_SRC_IMAGE_2][*plname_len] = '\0';
            break;
        case 'm':
            i += 2;
            if (sscanf(&list_line[i], "%d%n", (int *)&tconfig_para->ldc_mode, &char_count) != 1)
            {
                ret = MI_EPTZ_ERR_PARSE_LDC_MODE;
            }
            if (tconfig_para->ldc_mode > LDC_MODE_ST_STITCH)
            {
                printf("%d:%d -d expects 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12,13 or 14\n", 0, i);
                ret = MI_EPTZ_ERR_PARSE_LDC_MODE;
            }
            break;
        case 's':
            switch (list_line[i + 1])
            {
            case 'm':
                i += 3;
                if (sscanf(&list_line[i], "%d %d %n", &tconfig_para->map_width, &tconfig_para->map_height, &char_count) != 2)
                {
                    printf("%d:%d -sm expects 2 values - map_width, map_height\n", 0, i);
                    ret = MI_EPTZ_ERR_PARSE_DISPLACEMENT_MAP_SIZE;
                }
                i += char_count;
                break;
            case 'i':
                i += 3;
                if (sscanf(&list_line[i], "%d %d %d %d %n", &tconfig_para->square_width, &tconfig_para->square_height, &tconfig_para->squar_frame_number, &tconfig_para->square_size, &char_count) != 4)
                {
                    printf("%d:%d -s expects 4 values - square_width, square_height, squar_frame_number, square_size\n", 0, i);
                    ret = MI_EPTZ_ERR_PARSE_SQUARE_INFORMATION;
                }
                i += char_count;
                break;
            default:
                i += 2;
                if (sscanf(&list_line[i], "%d %d %d %d %n", &tconfig_para->in_width, &tconfig_para->in_height, &tconfig_para->out_width, &tconfig_para->out_height, &char_count) != 4)
                {
                    printf("%d:%d -s expects 4 values - in_width, in_height, out_width, out_height\n", 0, i);
                    ret = MI_EPTZ_ERR_PARSE_IMAGE_SIZE;
                }
                i += char_count;
                break;
            }
            break;
        case 'c':
            if (list_line[i + 1] == 'o')
            {
                i += 3;
                if (sscanf(&list_line[i], "%d %d %d %n", &tconfig_para->in_xc_offset, &tconfig_para->in_yc_offset, &tconfig_para->in_fisheye_radius, &char_count) != 3)
                {
                    printf("%d:%d -s expects 3 values - in_xc, in_yc, in_fisheye_radius\n", 0, i);
                    ret = MI_EPTZ_ERR_PARSE_IMAGE_CENTER;
                }
                tconfig_para->in_xc = -1;
                tconfig_para->in_yc = -1;
                i += char_count;
            }
            else
            {
                i += 2;
                if (sscanf(&list_line[i], "%d %d %d %n", &tconfig_para->in_xc, &tconfig_para->in_yc, &tconfig_para->in_fisheye_radius, &char_count) != 3)
                {
                    printf("%d:%d -s expects 3 values - in_xc, in_yc, in_fisheye_radius\n", 0, i);
                    ret = MI_EPTZ_ERR_PARSE_IMAGE_CENTER;
                }
                tconfig_para->in_xc_offset = -1;
                tconfig_para->in_yc_offset = -1;
                i += char_count;
            }
            break;
        case 'd':
            i += 2;
            if (sscanf(&list_line[i], "%d%n", &tconfig_para->grid_size, &char_count) != 1)
            {
                ret = MI_EPTZ_ERR_PARSE_GRIDE_SIZE;
            }
            if (tconfig_para->grid_size != 64 && tconfig_para->grid_size != 32 && tconfig_para->grid_size != 16 && tconfig_para->grid_size != 8)
            {
                printf("%d:%d -d expects 64, 32, 16 or 8\n", 0, i);
                ret = MI_EPTZ_ERR_PARSE_GRIDE_SIZE;
            }
            i += char_count;
            break;
        case 'p':
            i += 2;
            if (sscanf(&list_line[i], "%d %d %n", &tconfig_para->pan_min, &tconfig_para->pan_max, &char_count) != 2)
            {
                printf("%d:%d -s expects 2 values - pan_min, pan_max\n", 0, i);
                ret = MI_EPTZ_ERR_PARSE_PAN_LIMIT;
            }
            i += char_count;
            break;
        case 't':
            i += 2;
            if (sscanf(&list_line[i], "%d %d %n", &tconfig_para->tilt_min, &tconfig_para->tilt_max, &char_count) != 2)
            {
                printf("%d:%d -s expects 2 values - tilt_min, tilt_max\n", 0, i);
                ret = MI_EPTZ_ERR_PARSE_TILT_LIMIT;
            }
            i += char_count;
            break;
        case 'z':
            i += 2;
            if (sscanf(&list_line[i], "%d %d %n", &tconfig_para->zoom_min, &tconfig_para->zoom_max, &char_count) != 2)
            {
                printf("%d:%d -s expects 2 values - zoom_min, zoom_max\n", 0, i);
                ret = MI_EPTZ_ERR_PARSE_ZOOM_LIMIT;
            }
            i += char_count;
            break;
        case 'r':
            i += 2;
            if (sscanf(&list_line[i], "%d %d %n", &tconfig_para->rotate_min, &tconfig_para->rotate_max, &char_count) != 2)
            {
                printf("%d:%d -s expects 2 values - tilt_min, tilt_max\n", 0, i);
                ret = MI_EPTZ_ERR_PARSE_ROTATE_LIMIT;
            }
            i += char_count;
            break;
        case 'a':
            i += 2;
            if (sscanf(&list_line[i], "%d %d %n", &tconfig_para->radius_min, &tconfig_para->radius_max, &char_count) != 2)
            {
                printf("%d:%d -s expects 2 values - tilt_min, tilt_max\n", 0, i);
                ret = MI_EPTZ_ERR_PARSE_RADIUS_LIMIT;
            }
            i += char_count;
            break;
        case 'h':
            i += 2;
            if (sscanf(&list_line[i], "%d%n", &tconfig_para->hw_mode, &char_count) != 1)
            {
                ret = MI_EPTZ_ERR_PARSE_HW_LIMITATION;
            }
            if (tconfig_para->hw_mode < 0 || tconfig_para->hw_mode > 4)
            {
                printf("%d:%d -h expects 0, 1, 2, 3 or 4\n", 0, i);
                ret = MI_EPTZ_ERR_PARSE_HW_LIMITATION;
            }
            i += char_count;
            break;
        default:
            break;
        }
    }
    if (tconfig_para->ldc_mode == LDC_MODE_STITCH)
    {
        ret = mi_stitch_config_parse(tconfig_para);
    }
    if (tconfig_para->ldc_mode == LDC_MODE_ST_STITCH)
    {
        ret = mi_st_stitch_config_parse(tconfig_para);
    }
    if (folder_in_empty_f)
    {
        printf("Can't find in folder\n");
        ret = MI_EPTZ_ERR_PARSE_FILE_IN_NONE;
    }

close_file:
    fclose(pfile_config);
free_line:
    free(list_line);

    return ret;
}

int mi_eptz_get_buffer_info(mi_eptz_config_param *aptconfig_para)
{
    int ldc_mode = aptconfig_para->ldc_mode;
    int lworking_buf_len;

    if (ldc_mode != LDC_MODE_STITCH && ldc_mode != LDC_MODE_ST_STITCH)
    {
        lworking_buf_len = eptz_get_buffer_info(aptconfig_para);
    }
    else
    {
        lworking_buf_len = stitch_get_buffer_info(aptconfig_para);
    }

    return lworking_buf_len;
}

mi_eptz_err mi_eptz_buffer_free(LDC_BIN_HANDLE pldc_bin)
{
    mi_eptz_err err_state = MI_EPTZ_ERR_NONE;

    if (pldc_bin == NULL)
    {
        return MI_EPTZ_ERR_MEM_FREE_FAIL;
    }
    free(pldc_bin);

    return err_state;
}

EPTZ_DEV_HANDLE mi_eptz_runtime_init(unsigned char *pWorkingBuffer, int working_buf_len, mi_eptz_para *apteptz_para)
{
    eptz_data *pteptzData;
    EPTZ_DEV_HANDLE eptz_handle;

    pteptzData = eptz_map_init(pWorkingBuffer, working_buf_len, apteptz_para);
    if (pteptzData == NULL || pteptzData->error_state != MI_EPTZ_ERR_NONE)
    {
        return NULL;
    }
    eptz_handle = (EPTZ_DEV_HANDLE)pteptzData;

    return eptz_handle;
}

mi_eptz_err mi_eptz_runtime_map_gen(EPTZ_DEV_HANDLE apteptz_handle, mi_eptz_para *aptmi_eptz_para, LDC_BIN_HANDLE *pldc_bin, int *aplbin_size)
{
    eptz_data *pteptzData = (eptz_data *)apteptz_handle;
    ldc_bin_mi_cfg tldc_bin_mi_cfg;
    mi_eptz_err error_state;

    error_state = eptz_lib_parameter_set(pteptzData, aptmi_eptz_para);
    if (error_state != MI_EPTZ_ERR_NONE)
        return error_state;

    error_state = eptz_lib_map_gen(pteptzData, &tldc_bin_mi_cfg, pldc_bin, aplbin_size);

    return error_state;
}

mi_eptz_err mi_stitch_buffer_free(ldc_bin_info ldc_bin_result)
{
    int i;
    mi_eptz_err err_state = MI_EPTZ_ERR_NONE;

    for (i = 0; i < 3; i++)
    {
        if (ldc_bin_result.ldc_bin_ptr[i] == NULL)
        {
            return MI_EPTZ_ERR_MEM_FREE_FAIL;
        }
        free(ldc_bin_result.ldc_bin_ptr[i]);
    }

    return err_state;
}
