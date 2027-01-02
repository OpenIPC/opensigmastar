#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "debug.h"
#include "eptz.h"
#include "json_parser_api.h"
#include "CrossPlatform.h"
#include "mi_eis.h"
#include "mi_eptz_linux.h"
#include "mi_st_stitch.h"
#include "q15.h"
#include "sscanf-ldc.h"
#include "st_stitch.h"

char isspace_ldc(int c)
{
    return c == ' ' || c == '\t';
}

mi_eptz_err mi_eptz_config_set(mi_eptz_chnattr_t *ptchnattr, mi_eptz_para *ptconfig_para)
{
    unsigned int u32ConfigSize = 0;
    char *config = NULL;
    int v40 = 0;
    int i = 0;
    int buf_64 = 0;
    int u32ConfigSize_ = 0;
    int v28 = 0;
    int ret = MI_EPTZ_ERR_NONE;
    void *configAddr;
    int *path_name_len;
    int v60;

    memset(ptconfig_para, 0, 5880);
    ptconfig_para->tconfig_para.ptchnattr = ptchnattr;
    configAddr = ptchnattr->pConfigAddr;
    u32ConfigSize = ptchnattr->u32ConfigSize;
    config = configAddr;
    if (!config)
    {
        if (DEB_MSG_LEVL & 1)
        {
            puts("ERROR: can't allocate memory");
        }
        return MI_EPTZ_ERR_PARSE_LINE_BUFFER;
    }
    for (i = 0; i <= 9; i++)
    {
        ptconfig_para->tconfig_para.path_name_len[i] = 0;
    }
    u32ConfigSize_ = u32ConfigSize;
    ptconfig_para->tconfig_para.hw_mode = -1;
    ptconfig_para->tconfig_para.x_resize_ratio = 100;
    ptconfig_para->tconfig_para.y_resize_ratio = 100;
    ptconfig_para->tconfig_para.calib_type = 0;
    i = 0;
    while (i < u32ConfigSize_)
    {
        while (config[i] != '-' && i < u32ConfigSize_ - 1)
        {
            i++;
        }
        i++;
        switch (config[i])
        {
        case 'i':
            i++;
            if (config[i] == 'r')
            {
                i += 2;
                if (sscanf_ldc(config + i, "%d %d %n", &ptconfig_para->tconfig_para.x_resize_ratio, &ptconfig_para->tconfig_para.y_resize_ratio, &buf_64) != 2)
                {
                    if (DEB_MSG_LEVL & 1)
                    {
                        printf("%d:%d -ir expects 2 values - x_resize_ratio, y_resize_ratio\n", v40, i);
                    }
                    ret = MI_EPTZ_ERR_PARSE_RESIZE_RATIO;
                }
                i += buf_64;
            }
            else
            {
                i++;
                path_name_len = ptconfig_para->tconfig_para.path_name_len;
                while (i < u32ConfigSize_ && !isspace_ldc(config[i]) && *path_name_len <= 510)
                {
                    ptconfig_para->tconfig_para.path_name[0][*path_name_len] = config[i];
                    i++;
                    (*path_name_len)++;
                }
                ptconfig_para->tconfig_para.path_name[0][*path_name_len] = 0;
            }
            break;
        case 'o':
            i++;
            if (config[i] == 'f')
            {
                i += 2;
                if (sscanf_ldc(config + i, "%d %d %n", &ptconfig_para->tconfig_para.output_offset_x, &ptconfig_para->tconfig_para.output_offset_y, &buf_64) != 2)
                {
                    if (DEB_MSG_LEVL & 1)
                    {
                        printf("%d:%d -of expects 2 values - output_offset_x, output_offset_y\n", v40, i);
                    }
                    ret = MI_EPTZ_ERR_PARSE_OUTPUT_OFFSET;
                }
                i += buf_64;
            }
            else
            {
                i++;
                path_name_len = &ptconfig_para->tconfig_para.path_name_len[1];
                while (i < u32ConfigSize_ && !isspace_ldc(config[i]) && *path_name_len <= 510)
                {
                    ptconfig_para->tconfig_para.path_name[1][*path_name_len] = config[i];
                    i++;
                    (*path_name_len)++;
                }
                ptconfig_para->tconfig_para.path_name[1][*path_name_len] = 0;
            }
            break;
        case 'b':
            i++;
            switch (config[i])
            {
            case 'x':
                i += 2;
                v28 = 5;
                break;
            case 'y':
                i += 2;
                v28 = 6;
                break;
            case 'p':
                i += 2;
                v28 = 7;
                break;
            case 'q':
                i += 2;
                v28 = 8;
                break;
            default:
                i++;
                v28 = 2;
            }
            path_name_len = &ptconfig_para->tconfig_para.path_name_len[v28];
            while (i < u32ConfigSize_ && !isspace_ldc(config[i]) && *path_name_len <= 510)
            {
                ptconfig_para->tconfig_para.path_name[v28][*path_name_len] = config[i];
                i++;
                (*path_name_len)++;
            }
            ptconfig_para->tconfig_para.path_name[v28][*path_name_len] = 0;
            break;
        case 'f':
            i++;
            if (config[i] == 'v')
            {
                i += 2;
                if (sscanf_ldc(config + i, "%d%n", &ptconfig_para->tconfig_para.fov_out_1p, &buf_64) != 1)
                {
                    ret = MI_EPTZ_ERR_PARSE_FOV_OUT_1P;
                }
                if (ptconfig_para->tconfig_para.fov_out_1p < 0 || ptconfig_para->tconfig_para.fov_out_1p > 360)
                {
                    if (DEB_MSG_LEVL & 1)
                    {
                        printf("%d:%d -f over FOV range from 0 to 360\n", v40, i);
                    }
                    ret = MI_EPTZ_ERR_PARSE_FOV_OUT_1P;
                }
                i += buf_64;
            }
            else
            {
                i++;
                if (sscanf_ldc(config + i, "%d%n", &ptconfig_para->tconfig_para.frame_cnt, &buf_64) != 1)
                {
                    ret = MI_EPTZ_ERR_FRAME_NUMBER;
                }
                if (ptconfig_para->tconfig_para.frame_cnt != 2 && ptconfig_para->tconfig_para.frame_cnt != 3 && ptconfig_para->tconfig_para.frame_cnt != 4)
                {
                    if (DEB_MSG_LEVL & 1)
                    {
                        printf("%d:%d -f expects 2, 3 or 4\n", v40, i);
                    }
                    ret = MI_EPTZ_ERR_FRAME_NUMBER;
                }
                i += buf_64;
            }
            break;
        case 'g':
            i += 2;
            path_name_len = &ptconfig_para->tconfig_para.path_name_len[3];
            while (i < u32ConfigSize_ && !isspace_ldc(config[i]) && *path_name_len <= 510)
            {
                ptconfig_para->tconfig_para.path_name[3][*path_name_len] = config[i];
                i++;
                (*path_name_len)++;
            }
            ptconfig_para->tconfig_para.path_name[3][*path_name_len] = 0;
            break;
        case 's':
            i++;
            switch (config[i])
            {
            case 'm':
                i += 2;
                if (sscanf_ldc(config + i, "%d %d %n", &ptconfig_para->tconfig_para.map_width, &ptconfig_para->tconfig_para.map_height, &buf_64) != 2)
                {
                    if (DEB_MSG_LEVL & 1)
                    {
                        printf("%d:%d -sm expects 2 values - map_width, map_height\n", v40, i);
                    }
                    ret = MI_EPTZ_ERR_PARSE_DISPLACEMENT_MAP_SIZE;
                }
                i += buf_64;
                break;
            case 'i':
                i += 2;
                if (sscanf_ldc(config + i, "%d %d %d %d %n", &ptconfig_para->tconfig_para.square_width, &ptconfig_para->tconfig_para.square_height, &ptconfig_para->tconfig_para.squar_frame_number, &ptconfig_para->tconfig_para.square_size, &buf_64) != 4)
                {
                    if (DEB_MSG_LEVL & 1)
                    {
                        printf("%d:%d -s expects 4 values - square_width, square_height, squar_frame_number, square_size\n", v40, i);
                    }
                    ret = MI_EPTZ_ERR_PARSE_SQUARE_INFORMATION;
                }
                i += buf_64;
                break;
            case 't':
                i += 2;
                if (sscanf_ldc(config + i, "%d %d %d %d %d %d %n", &ptconfig_para->tconfig_para.stereo_detect_en, &ptconfig_para->tconfig_para.stereo_calib_en, &ptconfig_para->tconfig_para.stereo_rectify_offset_x, &ptconfig_para->tconfig_para.stereo_rectify_offset_y, &ptconfig_para->tconfig_para.stereo_rectify_offset_rot, &ptconfig_para->tconfig_para.isShowing, &buf_64) != 6)
                {
                    if (DEB_MSG_LEVL & 1)
                    {
                        printf("%d:%d -s expects 6 values - stereo_detect_en, stereo_calib_en, stereo_rectify_offset_x, stereo_rectify_offset_y, stereo_rectify_rot\n", v40, i);
                    }
                    ret = MI_EPTZ_ERR_PARSE_SQUARE_INFORMATION;
                }
                i += buf_64;
                break;
            case 'l':
                i += 2;
                if (sscanf_ldc(config + i, "%d%n", &ptconfig_para->tconfig_para.ln_percentage, &buf_64) != 1)
                {
                    if (DEB_MSG_LEVL & 1)
                    {
                        printf("%d:%d -s expects 1 values - ln_percentage\n", v40, i);
                    }
                    ret = MI_EPTZ_ERR_PARSE_BLENDING_INFORMATION;
                }
                i += buf_64;
                break;
            default:
                i++;
                if (sscanf_ldc(config + i, "%d %d %d %d %n", &ptconfig_para->tconfig_para.in_width, &ptconfig_para->tconfig_para.in_height, &ptconfig_para->tconfig_para.out_width, &ptconfig_para->tconfig_para.out_height, &buf_64) != 4)
                {
                    if (DEB_MSG_LEVL & 1)
                    {
                        printf("%d:%d -s expects 4 values - in_width, in_height, out_width, out_height\n", v40, i);
                    }
                    ret = MI_EPTZ_ERR_PARSE_IMAGE_SIZE;
                }
                i += buf_64;
            }
            break;
        case 'c':
            i++;
            switch (config[i])
            {
            case 'o':
                i += 2;
                if (sscanf_ldc(config + i, "%d %d %d %n", &ptconfig_para->tconfig_para.in_xc_offset, &ptconfig_para->tconfig_para.in_yc_offset, &ptconfig_para->tconfig_para.in_fisheye_radius, &buf_64) != 3)
                {
                    if (DEB_MSG_LEVL & 1)
                    {
                        printf("%d:%d -s expects 3 values - in_xc, in_yc, in_fisheye_radius\n", v40, i);
                    }
                    ret = MI_EPTZ_ERR_PARSE_IMAGE_CENTER;
                }
                ptconfig_para->tconfig_para.in_xc = -1;
                ptconfig_para->tconfig_para.in_yc = -1;
                i += buf_64;
                break;
            case 'p':
                i += 2;
                if (sscanf_ldc(config + i, "%d %n", &ptconfig_para->tconfig_para.crop_en, &buf_64) != 1)
                {
                    if (DEB_MSG_LEVL & 1)
                    {
                        printf("%d:%d -s expects 1 values - crop_en\n", v40, i);
                    }
                    ret = MI_EPTZ_ERR_PARSE_CROP_EN;
                }
                i += buf_64;
                break;
            default:
                i++;
                if (sscanf_ldc(config + i, "%d %d %d %n", &ptconfig_para->tconfig_para.in_xc, &ptconfig_para->tconfig_para.in_yc, &ptconfig_para->tconfig_para.in_fisheye_radius, &buf_64) != 3)
                {
                    if (DEB_MSG_LEVL & 1)
                    {
                        printf("%d:%d -s expects 3 values - in_xc, in_yc, in_fisheye_radius\n", v40, i);
                    }
                    ret = MI_EPTZ_ERR_PARSE_IMAGE_CENTER;
                }
                ptconfig_para->tconfig_para.in_xc_offset = -1;
                ptconfig_para->tconfig_para.in_yc_offset = -1;
                i += buf_64;
            }
            break;
        case 'd':
            i += 2;
            v60 = sscanf_ldc(config + i, "%d %d %n", &ptconfig_para->tconfig_para.grid_size, &ptconfig_para->tconfig_para.grid_size_h, &buf_64);
            if (v60 == 1)
            {
                ptconfig_para->tconfig_para.grid_size_h = ptconfig_para->tconfig_para.grid_size;
            }
            else if (v60 != 2)
            {
                ret = MI_EPTZ_ERR_PARSE_GRIDE_SIZE;
            }
            if (ptconfig_para->tconfig_para.grid_size != 64 && ptconfig_para->tconfig_para.grid_size != 32 && ptconfig_para->tconfig_para.grid_size != 16 && ptconfig_para->tconfig_para.grid_size != 8 && ptconfig_para->tconfig_para.grid_size != 4 && ptconfig_para->tconfig_para.grid_size != 2 && ptconfig_para->tconfig_para.grid_size != 1)
            {
                if (DEB_MSG_LEVL & 1)
                {
                    printf("%d:%d -d expects 64, 32, 16, 8, 4, 2 or 1\n", v40, i);
                }
                ret = MI_EPTZ_ERR_PARSE_GRIDE_SIZE;
            }
            i += buf_64;
            break;
        case 'm':
            i++;
            if (config[i] == 't')
            {
                i += 2;
                if (sscanf_ldc(config + i, "%d%n", &ptconfig_para->tconfig_para.table_mode, &buf_64) != 1)
                {
                    if (DEB_MSG_LEVL & 1)
                    {
                        printf("%d:%d -s expects 1 values - table_mode\n", v40, i);
                    }
                    ret = MI_EPTZ_ERR_PARSE_TABLE_MODE;
                }
                if (ptconfig_para->tconfig_para.table_mode != TABLE_MODE_42x32_GRID && ptconfig_para->tconfig_para.table_mode != TABLE_MODE_PER_PIXELS)
                {
                    if (DEB_MSG_LEVL & 1)
                    {
                        printf("%d:%d -mt expects table_mode with grid mode '0' or per pixel mode '1'\n", v40, i);
                    }
                    ret = MI_EPTZ_ERR_PARSE_TABLE_MODE;
                }
                i += buf_64;
            }
            else
            {
                i++;
                if (sscanf_ldc(config + i, "%d%n", &ptconfig_para->tconfig_para.ldc_mode, &buf_64) != 1)
                {
                    ret = MI_EPTZ_ERR_PARSE_LDC_MODE;
                }
                if (ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_4R_CM && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_4R_WM && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_1R && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_2P_CM && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_1P_CM && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_1P_WM && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_1O && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_1R_WM && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_2P_DM && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_RSC && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_1P_DM && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_CYLINDER && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_STITCH && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_MAP2BIN && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_ST_STITCH && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_PERSPECTIVE)
                {
                    if (DEB_MSG_LEVL & 1)
                    {
                        printf("%d:%d -d expects 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14 or 15\n", v40, i);
                    }
                    ret = MI_EPTZ_ERR_PARSE_LDC_MODE;
                }
                i += buf_64;
            }
            break;
        case 'p':
            i += 2;
            if (sscanf_ldc(config + i, "%d %d %n", &ptconfig_para->tconfig_para.pan_min, &ptconfig_para->tconfig_para.pan_max, &buf_64) != 2)
            {
                if (DEB_MSG_LEVL & 1)
                {
                    printf("%d:%d -s expects 2 values - pan_min, pan_max\n", v40, i);
                }
                ret = MI_EPTZ_ERR_PARSE_PAN_LIMIT;
            }
            i += buf_64;
            break;
        case 't':
            i += 2;
            if (sscanf_ldc(config + i, "%d %d %n", &ptconfig_para->tconfig_para.tilt_min, &ptconfig_para->tconfig_para.tilt_max, &buf_64) != 2)
            {
                if (DEB_MSG_LEVL & 1)
                {
                    printf("%d:%d -s expects 2 values - tilt_min, tilt_max\n", v40, i);
                }
                ret = MI_EPTZ_ERR_PARSE_TILT_LIMIT;
            }
            i += buf_64;
            break;
        case 'z':
            i += 2;
            if (sscanf_ldc(config + i, "%d %d %n", &ptconfig_para->tconfig_para.zoom_min, &ptconfig_para->tconfig_para.zoom_max, &buf_64) != 2)
            {
                if (DEB_MSG_LEVL & 1)
                {
                    printf("%d:%d -s expects 2 values - zoom_min, zoom_max\n", v40, i);
                }
                ret = MI_EPTZ_ERR_PARSE_ZOOM_LIMIT;
            }
            i += buf_64;
            break;
        case 'r':
            i += 2;
            if (sscanf_ldc(config + i, "%d %d %n", &ptconfig_para->tconfig_para.rotate_min, &ptconfig_para->tconfig_para.rotate_max, &buf_64) != 2)
            {
                if (DEB_MSG_LEVL & 1)
                {
                    printf("%d:%d -s expects 2 values - tilt_min, tilt_max\n", v40, i);
                }
                ret = MI_EPTZ_ERR_PARSE_ROTATE_LIMIT;
            }
            i += buf_64;
            break;
        case 'a':
            i += 2;
            if (sscanf_ldc(config + i, "%d %d %n", &ptconfig_para->tconfig_para.radius_min, &ptconfig_para->tconfig_para.radius_max, &buf_64) != 2)
            {
                if (DEB_MSG_LEVL & 1)
                {
                    printf("%d:%d -s expects 2 values - tilt_min, tilt_max\n", v40, i);
                }
                ret = MI_EPTZ_ERR_PARSE_RADIUS_LIMIT;
            }
            i += buf_64;
            break;
        case 'h':
            i += 2;
            if (sscanf_ldc(config + i, "%d%n", &ptconfig_para->tconfig_para.hw_mode, &buf_64) != 1)
            {
                ret = MI_EPTZ_ERR_PARSE_HW_LIMITATION;
            }
            if (ptconfig_para->tconfig_para.hw_mode && ptconfig_para->tconfig_para.hw_mode != 1 && ptconfig_para->tconfig_para.hw_mode != 2 && ptconfig_para->tconfig_para.hw_mode != 3 && ptconfig_para->tconfig_para.hw_mode != 4)
            {
                if (DEB_MSG_LEVL & 1)
                {
                    printf("%d:%d -h expects 0, 1, 2, 3 or 4\n", v40, i);
                }
                ret = MI_EPTZ_ERR_PARSE_HW_LIMITATION;
            }
            i += buf_64;
            break;
        case 'k':
            i += 2;
            if (sscanf_ldc(config + i, "%d%n", &ptconfig_para->tconfig_para.calib_type, &buf_64) != 1)
            {
                ret = MI_EPTZ_ERR_PARSE_CALIB_TYPE;
            }
            if (ptconfig_para->tconfig_para.calib_type && ptconfig_para->tconfig_para.calib_type != 1 && ptconfig_para->tconfig_para.calib_type != 2 && ptconfig_para->tconfig_para.calib_type != 3)
            {
                if (DEB_MSG_LEVL & 1)
                {
                    printf("%d:%d -d expects 0, 1, 2 or 3\n", v40, i);
                }
                ret = MI_EPTZ_ERR_PARSE_CALIB_TYPE;
            }
            i += buf_64;
            break;
        case 'e':
            i += 2;
            if (sscanf_ldc(config + i, "%d%n", &ptconfig_para->tconfig_para.ldc_eis_split, &buf_64) != 1)
            {
                if (DEB_MSG_LEVL & 1)
                {
                    printf("%d:%d scanf ldc or eis split flag failed.\n", v40, i);
                }
                ret = MI_EPTZ_ERR_PARSE_LDC_EIS;
            }
            if (ptconfig_para->tconfig_para.ldc_eis_split && ptconfig_para->tconfig_para.ldc_eis_split != 1)
            {
                if (DEB_MSG_LEVL & 1)
                {
                    printf("%d:%d -k expects 0, 1. 0: ldc split, 1: eis split\n", v40, i);
                }
                ret = MI_EPTZ_ERR_PARSE_LDC_EIS;
            }
            i += buf_64;
            break;
        case 'y':
            i += 2;
            if (sscanf_ldc(config + i, "%d%n", &ptconfig_para->tconfig_para.table_width, &buf_64) != 1)
            {
                if (DEB_MSG_LEVL & 1)
                {
                    printf("%d:%d Scanf hardware limit table width failed.\n", v40, i);
                }
                ret = MI_EPTZ_ERR_PARSE_HW_LIMIT_TABLE_WITH;
            }
            if (ptconfig_para->tconfig_para.table_width & 31 || ptconfig_para->tconfig_para.table_width > 256 || ptconfig_para->tconfig_para.table_width <= 31)
            {
                if (DEB_MSG_LEVL & 1)
                {
                    printf("%d:%d -y must aligned to 32\n", v40, i);
                }
                ret = MI_EPTZ_ERR_PARSE_HW_LIMIT_TABLE_WITH;
            }
            i += buf_64;
            break;
        case 'j':
            i += 2;
            if (sscanf_ldc(config + i, "%d %d%n", &ptconfig_para->tconfig_para.xBaseBits, &ptconfig_para->tconfig_para.yBaseBits, &buf_64) != 2)
            {
                ret = MI_EPTZ_ERR_PARSE_HW_LIMITATION;
            }
            if ((ptconfig_para->tconfig_para.xBaseBits != 3 && ptconfig_para->tconfig_para.xBaseBits != 4) || (ptconfig_para->tconfig_para.yBaseBits != 3 && ptconfig_para->tconfig_para.yBaseBits != 4))
            {
                if (DEB_MSG_LEVL & 1)
                {
                    printf("Invalid xBaseBists or yBaseBits, xBaseBits = %d, yBaseBits = %d\n", ptconfig_para->tconfig_para.xBaseBits, ptconfig_para->tconfig_para.yBaseBits);
                }
                ret = MI_EPTZ_ERR_PARSE_HW_LIMITATION;
            }
            i += buf_64;
            break;
        default:
            break;
        }
    }
    ret = eptz_align_in(&ptconfig_para->tconfig_para.in_width, &ptconfig_para->tconfig_para.in_height);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        if (DEB_MSG_LEVL & 1)
        {
            printf("[ERR] The input width should be multiples of %d and the input height should be multiples of %d. w:%d, h:%d\n", 32, 2, ptconfig_para->tconfig_para.in_width, ptconfig_para->tconfig_para.in_height);
        }
        return ret;
    }
    eptz_align_out(&ptconfig_para->tconfig_para.out_width, &ptconfig_para->tconfig_para.out_height, ptconfig_para->tconfig_para.grid_size, ptconfig_para->tconfig_para.grid_size_h);
    if (!ptconfig_para->tconfig_para.table_width)
    {
        ptconfig_para->tconfig_para.table_width = 256;
    }
    return ret;
}

mi_eptz_err mi_eptz_config_parse(char *pszFileName, mi_eptz_para *ptconfig_para)
{
    unsigned char v21 = 1;
    char *line = NULL;
    int v44 = 0;
    int i = 0;
    int buf_64 = 0;
    int v48 = 0;
    FILE *v52;
    int *path_name_len;
    int v60;
    int v32 = 0;
    mi_eptz_err ret = MI_EPTZ_ERR_NONE;

    line = malloc(512);
    if (!line)
    {
        if (DEB_MSG_LEVL & 1)
        {
            puts("ERROR: can't allocate memory");
        }
        return MI_EPTZ_ERR_PARSE_LINE_BUFFER;
    }
    memset(ptconfig_para, 0, 5880);
    ptconfig_para->tconfig_para.ptchnattr = NULL;
    v52 = fopen(pszFileName, "r");
    if (!v52)
    {
        if (DEB_MSG_LEVL & 1)
        {
            printf("ERROR: can't open configuration file %s\n", pszFileName);
        }
        ret = MI_EPTZ_ERR_PARSE_FILE_READ;
    }
    else
    {
        for (i = 0; i <= 9; i++)
        {
            ptconfig_para->tconfig_para.path_name_len[i] = 0;
        }
        if (!fgets(line, 512, v52))
        {
            if (DEB_MSG_LEVL & 1)
            {
                printf("ERROR: the line is empty %s\n", pszFileName);
            }
            ret = MI_EPTZ_ERR_PARSE_FILE_READ;
        }
        else
        {
            v48 = strlen(line);
            ptconfig_para->tconfig_para.hw_mode = -1;
            ptconfig_para->tconfig_para.x_resize_ratio = 100;
            ptconfig_para->tconfig_para.y_resize_ratio = 100;
            ptconfig_para->tconfig_para.calib_type = 0;
            i = 0;
            while (i < v48)
            {
                while (line[i] != '-' && i < v48 - 1)
                {
                    i++;
                }
                i++;
                switch (line[i])
                {
                case 'i':
                    i++;
                    if (line[i] == 'r')
                    {
                        i += 2;
                        if (sscanf_ldc(line + i, "%d %d %n", &ptconfig_para->tconfig_para.x_resize_ratio, &ptconfig_para->tconfig_para.y_resize_ratio, &buf_64) != 2)
                        {
                            if (DEB_MSG_LEVL & 1)
                            {
                                printf("%d:%d -ir expects 2 values - x_resize_ratio, y_resize_ratio\n", v44, i);
                            }
                            ret = MI_EPTZ_ERR_PARSE_RESIZE_RATIO;
                        }
                        i += buf_64;
                    }
                    else
                    {
                        v21 = 0;
                        i++;
                        path_name_len = ptconfig_para->tconfig_para.path_name_len;
                        while (i < v48 && !isspace_ldc(line[i]) && *path_name_len <= 510)
                        {
                            ptconfig_para->tconfig_para.path_name[0][*path_name_len] = line[i];
                            i++;
                            (*path_name_len)++;
                        }
                        ptconfig_para->tconfig_para.path_name[0][*path_name_len] = 0;
                    }
                    break;
                case 'o':
                    i++;
                    if (line[i] == 'f')
                    {
                        i += 2;
                        if (sscanf_ldc(line + i, "%d %d %n", &ptconfig_para->tconfig_para.output_offset_x, &ptconfig_para->tconfig_para.output_offset_y, &buf_64) != 2)
                        {
                            if (DEB_MSG_LEVL & 1)
                            {
                                printf("%d:%d -of expects 2 values - output_offset_x, output_offset_y\n", v44, i);
                            }
                            ret = MI_EPTZ_ERR_PARSE_OUTPUT_OFFSET;
                        }
                        i += buf_64;
                    }
                    else
                    {
                        i++;
                        path_name_len = &ptconfig_para->tconfig_para.path_name_len[1];
                        while (i < v48 && !isspace_ldc(line[i]) && *path_name_len <= 510)
                        {
                            ptconfig_para->tconfig_para.path_name[1][*path_name_len] = line[i];
                            i++;
                            (*path_name_len)++;
                        }
                        ptconfig_para->tconfig_para.path_name[1][*path_name_len] = 0;
                    }
                    break;
                case 'b':
                    i++;
                    switch (line[i])
                    {
                    case 'x':
                        i += 2;
                        v32 = 5;
                        break;
                    case 'y':
                        i += 2;
                        v32 = 6;
                        break;
                    case 'p':
                        i += 2;
                        v32 = 7;
                        break;
                    case 'q':
                        i += 2;
                        v32 = 8;
                        break;
                    default:
                        i++;
                        v32 = 2;
                    }
                    path_name_len = &ptconfig_para->tconfig_para.path_name_len[v32];
                    while (i < v48 && !isspace_ldc(line[i]) && *path_name_len <= 510)
                    {
                        ptconfig_para->tconfig_para.path_name[v32][*path_name_len] = line[i];
                        i++;
                        (*path_name_len)++;
                    }
                    ptconfig_para->tconfig_para.path_name[v32][*path_name_len] = 0;
                    break;
                case 'f':
                    i++;
                    if (line[i] == 'v')
                    {
                        i += 2;
                        if (sscanf_ldc(line + i, "%d%n", &ptconfig_para->tconfig_para.fov_out_1p, &buf_64) != 1)
                        {
                            ret = MI_EPTZ_ERR_PARSE_FOV_OUT_1P;
                        }
                        if (ptconfig_para->tconfig_para.fov_out_1p < 0 || ptconfig_para->tconfig_para.fov_out_1p > 360)
                        {
                            if (DEB_MSG_LEVL & 1)
                            {
                                printf("%d:%d -f over FOV range from 0 to 360\n", v44, i);
                            }
                            ret = MI_EPTZ_ERR_PARSE_FOV_OUT_1P;
                        }
                        i += buf_64;
                    }
                    else
                    {
                        i++;
                        if (sscanf_ldc(line + i, "%d%n", &ptconfig_para->tconfig_para.frame_cnt, &buf_64) != 1)
                        {
                            ret = MI_EPTZ_ERR_FRAME_NUMBER;
                        }
                        if (ptconfig_para->tconfig_para.frame_cnt != 2 && ptconfig_para->tconfig_para.frame_cnt != 3 && ptconfig_para->tconfig_para.frame_cnt != 4)
                        {
                            if (DEB_MSG_LEVL & 1)
                            {
                                printf("%d:%d -f expects 2, 3 or 4\n", v44, i);
                            }
                            ret = MI_EPTZ_ERR_FRAME_NUMBER;
                        }
                        i += buf_64;
                    }
                    break;
                case 'g':
                    i += 2;
                    path_name_len = &ptconfig_para->tconfig_para.path_name_len[3];
                    while (i < v48 && !isspace_ldc(line[i]) && *path_name_len <= 510)
                    {
                        ptconfig_para->tconfig_para.path_name[3][*path_name_len] = line[i];
                        i++;
                        (*path_name_len)++;
                    }
                    ptconfig_para->tconfig_para.path_name[3][*path_name_len] = 0;
                    break;
                case 's':
                    i++;
                    switch (line[i])
                    {
                    case 'm':
                        i += 2;
                        if (sscanf_ldc(line + i, "%d %d %n", &ptconfig_para->tconfig_para.map_width, &ptconfig_para->tconfig_para.map_height, &buf_64) != 2)
                        {
                            if (DEB_MSG_LEVL & 1)
                            {
                                printf("%d:%d -sm expects 2 values - map_width, map_height\n", v44, i);
                            }
                            ret = MI_EPTZ_ERR_PARSE_DISPLACEMENT_MAP_SIZE;
                        }
                        i += buf_64;
                        break;
                    case 'i':
                        i += 2;
                        if (sscanf_ldc(line + i, "%d %d %d %d %n", &ptconfig_para->tconfig_para.square_width, &ptconfig_para->tconfig_para.square_height, &ptconfig_para->tconfig_para.squar_frame_number, &ptconfig_para->tconfig_para.square_size, &buf_64) != 4)
                        {
                            if (DEB_MSG_LEVL & 1)
                            {
                                printf("%d:%d -s expects 4 values - square_width, square_height, squar_frame_number, square_size\n", v44, i);
                            }
                            ret = MI_EPTZ_ERR_PARSE_SQUARE_INFORMATION;
                        }
                        i += buf_64;
                        break;
                    case 't':
                        i += 2;
                        if (sscanf_ldc(line + i, "%d %d %d %d %d %d %n", &ptconfig_para->tconfig_para.stereo_detect_en, &ptconfig_para->tconfig_para.stereo_calib_en, &ptconfig_para->tconfig_para.stereo_rectify_offset_x, &ptconfig_para->tconfig_para.stereo_rectify_offset_y, &ptconfig_para->tconfig_para.stereo_rectify_offset_rot, &ptconfig_para->tconfig_para.isShowing, &buf_64) != 6)
                        {
                            if (DEB_MSG_LEVL & 1)
                            {
                                printf("%d:%d -s expects 6 values - stereo_detect_en, stereo_calib_en, stereo_rectify_offset_x, stereo_rectify_offset_y, stereo_rectify_rot\n", v44, i);
                            }
                            ret = MI_EPTZ_ERR_PARSE_SQUARE_INFORMATION;
                        }
                        i += buf_64;
                        break;
                    case 'l':
                        i++;
                        if (line[i] != 'n')
                        {
                            goto label2;
                        }
                        i += 2;
                        if (sscanf_ldc(line + i, "%d%n", &ptconfig_para->tconfig_para.ln_percentage, &buf_64) != 1)
                        {
                            if (DEB_MSG_LEVL & 1)
                            {
                                printf("%d:%d -s expects 1 values - ln_percentage\n", v44, i);
                            }
                            ret = MI_EPTZ_ERR_PARSE_BLENDING_INFORMATION;
                        }
                        if (ptconfig_para->tconfig_para.ln_percentage < 0 || ptconfig_para->tconfig_para.ln_percentage > 100)
                        {
                            if (DEB_MSG_LEVL & 1)
                            {
                                printf("%d:%d -sln over range of blending percentage from 0 to 100\n", v44, i);
                            }
                            ret = MI_EPTZ_ERR_PARSE_BLENDING_INFORMATION;
                        }
                        i += buf_64;
                        goto label2;
                        /* fall through */
                    default:
                        i++;
                        if (sscanf_ldc(line + i, "%d %d %d %d %n", &ptconfig_para->tconfig_para.in_width, &ptconfig_para->tconfig_para.in_height, &ptconfig_para->tconfig_para.out_width, &ptconfig_para->tconfig_para.out_height, &buf_64) != 4)
                        {
                            if (DEB_MSG_LEVL & 1)
                            {
                                printf("%d:%d -s expects 4 values - in_width, in_height, out_width, out_height\n", v44, i);
                            }
                            ret = MI_EPTZ_ERR_PARSE_IMAGE_SIZE;
                        }
                        i += buf_64;
    label2:;
                    }
                    break;
                case 'c':
                    i++;
                    switch (line[i])
                    {
                    case 'o':
                        i += 2;
                        if (sscanf_ldc(line + i, "%d %d %d %n", &ptconfig_para->tconfig_para.in_xc_offset, &ptconfig_para->tconfig_para.in_yc_offset, &ptconfig_para->tconfig_para.in_fisheye_radius, &buf_64) != 3)
                        {
                            if (DEB_MSG_LEVL & 1)
                            {
                                printf("%d:%d -s expects 3 values - in_xc, in_yc, in_fisheye_radius\n", v44, i);
                            }
                            ret = MI_EPTZ_ERR_PARSE_IMAGE_CENTER;
                        }
                        ptconfig_para->tconfig_para.in_xc = -1;
                        ptconfig_para->tconfig_para.in_yc = -1;
                        i += buf_64;
                        break;
                    case 'p':
                        i += 2;
                        if (sscanf_ldc(line + i, "%d %n", &ptconfig_para->tconfig_para.crop_en, &buf_64) != 1)
                        {
                            if (DEB_MSG_LEVL & 1)
                            {
                                printf("%d:%d -s expects 1 values - crop_en\n", v44, i);
                            }
                            ret = MI_EPTZ_ERR_PARSE_CROP_EN;
                        }
                        i += buf_64;
                        break;
                    default:
                        i++;
                        if (sscanf_ldc(line + i, "%d %d %d %n", &ptconfig_para->tconfig_para.in_xc, &ptconfig_para->tconfig_para.in_yc, &ptconfig_para->tconfig_para.in_fisheye_radius, &buf_64) != 3)
                        {
                            if (DEB_MSG_LEVL & 1)
                            {
                                printf("%d:%d -s expects 3 values - in_xc, in_yc, in_fisheye_radius\n", v44, i);
                            }
                            ret = MI_EPTZ_ERR_PARSE_IMAGE_CENTER;
                        }
                        ptconfig_para->tconfig_para.in_xc_offset = -1;
                        ptconfig_para->tconfig_para.in_yc_offset = -1;
                        i += buf_64;
                    }
                    break;
                case 'd':
                    i += 2;
                    v60 = sscanf_ldc(line + i, "%d %d %n", &ptconfig_para->tconfig_para.grid_size, &ptconfig_para->tconfig_para.grid_size_h, &buf_64);
                    if (v60 == 1)
                    {
                        ptconfig_para->tconfig_para.grid_size_h = ptconfig_para->tconfig_para.grid_size;
                    }
                    else if (v60 != 2)
                    {
                        ret = MI_EPTZ_ERR_PARSE_GRIDE_SIZE;
                    }
                    if (ptconfig_para->tconfig_para.grid_size != 64 && ptconfig_para->tconfig_para.grid_size != 32 && ptconfig_para->tconfig_para.grid_size != 16 && ptconfig_para->tconfig_para.grid_size != 8 && ptconfig_para->tconfig_para.grid_size != 4 && ptconfig_para->tconfig_para.grid_size != 2 && ptconfig_para->tconfig_para.grid_size != 1)
                    {
                        if (DEB_MSG_LEVL & 1)
                        {
                            printf("%d:%d -d expects 64, 32, 16, 8, 4, 2, or 1\n", v44, i);
                        }
                        ret = MI_EPTZ_ERR_PARSE_GRIDE_SIZE;
                    }
                    i += buf_64;
                    break;
                case 'm':
                    i++;
                    if (line[i] == 't')
                    {
                        i += 2;
                        if (sscanf_ldc(line + i, "%d%n", &ptconfig_para->tconfig_para.table_mode, &buf_64) != 1)
                        {
                            if (DEB_MSG_LEVL & 1)
                            {
                                printf("%d:%d -s expects 1 values - table_mode\n", v44, i);
                            }
                            ret = MI_EPTZ_ERR_PARSE_TABLE_MODE;
                        }
                        if (ptconfig_para->tconfig_para.table_mode != TABLE_MODE_42x32_GRID && ptconfig_para->tconfig_para.table_mode != TABLE_MODE_PER_PIXELS)
                        {
                            if (DEB_MSG_LEVL & 1)
                            {
                                printf("%d:%d -mt expects table_mode with grid mode '0' or per pixel mode '1'\n", v44, i);
                            }
                            ret = MI_EPTZ_ERR_PARSE_TABLE_MODE;
                        }
                        i += buf_64;
                    }
                    else
                    {
                        i++;
                        if (sscanf_ldc(line + i, "%d%n", &ptconfig_para->tconfig_para.ldc_mode, &buf_64) != 1)
                        {
                            ret = MI_EPTZ_ERR_PARSE_LDC_MODE;
                        }
                        if (ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_4R_CM && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_4R_WM && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_1R && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_2P_CM && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_1P_CM && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_1P_WM && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_1O && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_1R_WM && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_2P_DM && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_RSC && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_1P_DM && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_CYLINDER && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_STITCH && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_MAP2BIN && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_ST_STITCH && ptconfig_para->tconfig_para.ldc_mode != LDC_MODE_PERSPECTIVE)
                        {
                            if (DEB_MSG_LEVL & 1)
                            {
                                printf("%d:%d -d expects 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14 or 15\n", v44, i);
                            }
                            ret = MI_EPTZ_ERR_PARSE_LDC_MODE;
                        }
                        i += buf_64;
                    }
                    break;
                case 'p':
                    i += 2;
                    if (sscanf_ldc(line + i, "%d %d %n", &ptconfig_para->tconfig_para.pan_min, &ptconfig_para->tconfig_para.pan_max, &buf_64) != 2)
                    {
                        if (DEB_MSG_LEVL & 1)
                        {
                            printf("%d:%d -s expects 2 values - pan_min, pan_max\n", v44, i);
                        }
                        ret = MI_EPTZ_ERR_PARSE_PAN_LIMIT;
                    }
                    i += buf_64;
                    break;
                case 't':
                    i += 2;
                    if (sscanf_ldc(line + i, "%d %d %n", &ptconfig_para->tconfig_para.tilt_min, &ptconfig_para->tconfig_para.tilt_max, &buf_64) != 2)
                    {
                        if (DEB_MSG_LEVL & 1)
                        {
                            printf("%d:%d -s expects 2 values - tilt_min, tilt_max\n", v44, i);
                        }
                        ret = MI_EPTZ_ERR_PARSE_TILT_LIMIT;
                    }
                    i += buf_64;
                    break;
                case 'z':
                    i += 2;
                    if (sscanf_ldc(line + i, "%d %d %n", &ptconfig_para->tconfig_para.zoom_min, &ptconfig_para->tconfig_para.zoom_max, &buf_64) != 2)
                    {
                        if (DEB_MSG_LEVL & 1)
                        {
                            printf("%d:%d -s expects 2 values - zoom_min, zoom_max\n", v44, i);
                        }
                        ret = MI_EPTZ_ERR_PARSE_ZOOM_LIMIT;
                    }
                    i += buf_64;
                    break;
                case 'r':
                    i += 2;
                    if (sscanf_ldc(line + i, "%d %d %n", &ptconfig_para->tconfig_para.rotate_min, &ptconfig_para->tconfig_para.rotate_max, &buf_64) != 2)
                    {
                        if (DEB_MSG_LEVL & 1)
                        {
                            printf("%d:%d -s expects 2 values - tilt_min, tilt_max\n", v44, i);
                        }
                        ret = MI_EPTZ_ERR_PARSE_ROTATE_LIMIT;
                    }
                    i += buf_64;
                    break;
                case 'a':
                    i += 2;
                    if (sscanf_ldc(line + i, "%d %d %n", &ptconfig_para->tconfig_para.radius_min, &ptconfig_para->tconfig_para.radius_max, &buf_64) != 2)
                    {
                        if (DEB_MSG_LEVL & 1)
                        {
                            printf("%d:%d -s expects 2 values - tilt_min, tilt_max\n", v44, i);
                        }
                        ret = MI_EPTZ_ERR_PARSE_RADIUS_LIMIT;
                    }
                    i += buf_64;
                    break;
                case 'h':
                    i += 2;
                    if (sscanf_ldc(line + i, "%d%n", &ptconfig_para->tconfig_para.hw_mode, &buf_64) != 1)
                    {
                        ret = MI_EPTZ_ERR_PARSE_HW_LIMITATION;
                    }
                    if (ptconfig_para->tconfig_para.hw_mode && ptconfig_para->tconfig_para.hw_mode != 1 && ptconfig_para->tconfig_para.hw_mode != 2 && ptconfig_para->tconfig_para.hw_mode != 3 && ptconfig_para->tconfig_para.hw_mode != 4)
                    {
                        if (DEB_MSG_LEVL & 1)
                        {
                            printf("%d:%d -h expects 0, 1, 2, 3 or 4\n", v44, i);
                        }
                        ret = MI_EPTZ_ERR_PARSE_HW_LIMITATION;
                    }
                    i += buf_64;
                    break;
                case 'k':
                    i += 2;
                    if (sscanf_ldc(line + i, "%d%n", &ptconfig_para->tconfig_para.calib_type, &buf_64) != 1)
                    {
                        ret = MI_EPTZ_ERR_PARSE_CALIB_TYPE;
                    }
                    if (ptconfig_para->tconfig_para.calib_type && ptconfig_para->tconfig_para.calib_type != 1 && ptconfig_para->tconfig_para.calib_type != 2 && ptconfig_para->tconfig_para.calib_type != 3)
                    {
                        if (DEB_MSG_LEVL & 1)
                        {
                            printf("%d:%d -d expects 0, 1, 2 or 3\n", v44, i);
                        }
                        ret = MI_EPTZ_ERR_PARSE_CALIB_TYPE;
                    }
                    i += buf_64;
                    break;
                case 'e':
                    i += 2;
                    if (sscanf_ldc(line + i, "%d%n", &ptconfig_para->tconfig_para.ldc_eis_split, &buf_64) != 1)
                    {
                        if (DEB_MSG_LEVL & 1)
                        {
                            printf("%d:%d scanf ldc or eis split flag failed.\n", v44, i);
                        }
                        ret = MI_EPTZ_ERR_PARSE_LDC_EIS;
                    }
                    if (ptconfig_para->tconfig_para.ldc_eis_split && ptconfig_para->tconfig_para.ldc_eis_split != 1)
                    {
                        if (DEB_MSG_LEVL & 1)
                        {
                            printf("%d:%d -k expects 0, 1. 0: ldc split, 1: eis split\n", v44, i);
                        }
                        ret = MI_EPTZ_ERR_PARSE_LDC_EIS;
                    }
                    i += buf_64;
                    break;
                case 'y':
                    i += 2;
                    if (sscanf_ldc(line + i, "%d%n", &ptconfig_para->tconfig_para.table_width, &buf_64) != 1)
                    {
                        if (DEB_MSG_LEVL & 1)
                        {
                            printf("%d:%d Scanf hardware limit table width failed.\n", v44, i);
                        }
                        ret = MI_EPTZ_ERR_PARSE_HW_LIMIT_TABLE_WITH;
                    }
                    if (ptconfig_para->tconfig_para.table_width & 31 || ptconfig_para->tconfig_para.table_width > 256 || ptconfig_para->tconfig_para.table_width <= 31)
                    {
                        if (DEB_MSG_LEVL & 1)
                        {
                            printf("%d:%d -y must aligned to 32\n", v44, i);
                        }
                        ret = MI_EPTZ_ERR_PARSE_HW_LIMIT_TABLE_WITH;
                    }
                    i += buf_64;
                    break;
                case 'j':
                    i += 2;
                    if (sscanf_ldc(line + i, "%d %d%n", &ptconfig_para->tconfig_para.xBaseBits, &ptconfig_para->tconfig_para.yBaseBits, &buf_64) != 2)
                    {
                        ret = MI_EPTZ_ERR_PARSE_HW_LIMITATION;
                    }
                    if ((ptconfig_para->tconfig_para.xBaseBits != 3 && ptconfig_para->tconfig_para.xBaseBits != 4) || (ptconfig_para->tconfig_para.yBaseBits != 3 && ptconfig_para->tconfig_para.yBaseBits != 4))
                    {
                        if (DEB_MSG_LEVL & 1)
                        {
                            printf("Invalid xBaseBists or yBaseBits, xBaseBits = %d, yBaseBits = %d\n", ptconfig_para->tconfig_para.xBaseBits, ptconfig_para->tconfig_para.yBaseBits);
                        }
                        ret = MI_EPTZ_ERR_PARSE_HW_LIMITATION;
                    }
                    i += buf_64;
                    break;
                default:
                    break;
                }
            }
            if (ptconfig_para->tconfig_para.ldc_mode == LDC_MODE_ST_STITCH)
            {
                ret = mi_st_stitch_config_parse(ptconfig_para);
            }
            if (v21 == 1)
            {
                if (DEB_MSG_LEVL & 1)
                {
                    puts("Can't find in folder");
                }
                ret = MI_EPTZ_ERR_PARSE_FILE_IN_NONE;
            }
            ret = eptz_align_in(&ptconfig_para->tconfig_para.in_width, &ptconfig_para->tconfig_para.in_height);
            if (ret != MI_EPTZ_ERR_NONE)
            {
                if (DEB_MSG_LEVL & 1)
                {
                    printf("[ERR] The input width should be multiples of %d and the input height should be multiples of %d. w:%d, h:%d\n", 32, 2, ptconfig_para->tconfig_para.in_width, ptconfig_para->tconfig_para.in_height);
                }
            }
            else
            {
                eptz_align_out(&ptconfig_para->tconfig_para.out_width, &ptconfig_para->tconfig_para.out_height, ptconfig_para->tconfig_para.grid_size, ptconfig_para->tconfig_para.grid_size_h);
                if (!ptconfig_para->tconfig_para.table_width)
                {
                    ptconfig_para->tconfig_para.table_width = 256;
                }
            }
        }
        fclose(v52);
    }
    free(line);
    line = NULL;
    return ret;
}

int mi_eptz_get_buffer_info(mi_eptz_para *ptconfig_para)
{
    int ret = 0;
    mi_LDC_MODE ldc_mode = ptconfig_para->tconfig_para.ldc_mode;
    int v16;

    v16 = mi_eis_status_check(ptconfig_para, 0);
    if (!v16)
    {
        ret = mi_eis_get_buffer_info(ptconfig_para);
    }
    else if (ldc_mode != LDC_MODE_ST_STITCH)
    {
        ret = eptz_get_buffer_info(&ptconfig_para->tconfig_para);
    }
    else
    {
        ret = st_stitch_get_buffer_info((st_stitch_region *)ptconfig_para);
    }
    return ret;
}

mi_eptz_err mi_eptz_buffer_free(void **ppbuf)
{
    int ret = MI_EPTZ_ERR_NONE;

    if (!ppbuf)
    {
        ret = MI_EPTZ_ERR_MEM_FREE_FAIL;
        return ret;
    }
    free(ppbuf);
    ppbuf = NULL;
    return ret;
}

EPTZ_DEV_HANDLE mi_eptz_runtime_init(void *pWorkingBuffer, int working_buf_len, mi_eptz_para *ptconfig_para)
{
    eptz_data *v16;
    int v20;
    eptz_data *v24;

    if (!Platform_Check())
    {
        if (DEB_MSG_LEVL & 1)
        {
            puts("****** Warning!! IC version check wrong ******");
        }
        return NULL;
    }
    v20 = mi_eis_status_check(ptconfig_para, 0);
    if (!v20)
    {
        v16 = mi_eis_runtime_init(pWorkingBuffer, working_buf_len, ptconfig_para);
        if (v16)
        {
            goto exit;
        }
        return NULL;
    }
    v24 = eptz_map_init(pWorkingBuffer, working_buf_len, ptconfig_para);
    if (v24->error_state != 512)
    {
        return NULL;
    }
    v16 = v24;
exit:
    return v16;
}

int mi_eptz_runtime_map_gen(EPTZ_DEV_HANDLE eptz_handle, mi_eptz_para *ptconfig_para, LDC_BIN_HANDLE *pldc_bin, int *pbin_size)
{
    int ret = MI_EPTZ_ERR_NONE;
    EPTZ_DEV_HANDLE eptz_handle2 = eptz_handle;
    ldc_bin_mi_cfg bin_cfg;

    if (DEB_MSG_LEVL & 2)
    {
        printf("[DEBUG] deb_state: %d\n", 1031);
    }
    ret = eptz_lib_parameter_set(eptz_handle2, ptconfig_para);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[DEBUG] deb_state: %d\n", 1032);
    }
    ret = eptz_lib_map_gen(eptz_handle2, &bin_cfg, pldc_bin, pbin_size);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[DEBUG] deb_state: %d\n", 1033);
    }
    return ret;
}

mi_eptz_err mi_eptz_runtime_bin_size(EPTZ_DEV_HANDLE eptz_handle, mi_eptz_para *ptconfig_para, int *pbin_size)
{
    int ret = MI_EPTZ_ERR_NONE;
    int v20 = 512;
    int v24;
    EPTZ_DEV_HANDLE eptz_handle2;

    v24 = mi_eis_status_check(ptconfig_para, 0);
    if (!v24)
    {
        v20 = mi_eis_runtime_bin_size(eptz_handle, ptconfig_para, pbin_size);
        if (v20 == 512)
        {
            goto exit;
        }
        return MI_EPTZ_ERR_RSC_PROCESS;
    }
    eptz_handle2 = eptz_handle;
    if (DEB_MSG_LEVL & 2)
    {
        printf("[DEBUG] deb_state: %d\n", 1031);
    }
    ret = eptz_lib_parameter_set(eptz_handle2, ptconfig_para);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    if (DEB_MSG_LEVL & 2)
    {
        printf("[DEBUG] deb_state: %d\n", 1032);
    }
    ret = eptz_lib_bin_size(eptz_handle2, pbin_size);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
exit:
    return ret;
}

int mi_eptz_check_para(EPTZ_DEV_HANDLE eptz_handle, mi_eptz_para *ptconfig_para)
{
    int ret = MI_EPTZ_ERR_NONE;
    eptz_data *data = eptz_handle;
    eptz_bin_state bin_status = data->bin_status;

    data->bin_status = BIN_DONE;
    ret = eptz_lib_parameter_set(data, ptconfig_para);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    ret = eptz_lib_check_para(data);
    data->bin_status = bin_status;
    return ret;
}

int mi_eptz_runtime_float_map_gen(EPTZ_DEV_HANDLE eptz_handle, float *pmapx, float *pmapy, mi_eptz_map_info *pmap_info)
{
    int ret = MI_EPTZ_ERR_NONE;
    eptz_data *data = eptz_handle;
    int i = 0;
    int size = 0;
    Q15 *mapx_Q15 = data->mapx_Q15;
    Q15 *mapy_Q15 = data->mapy_Q15;
    float *pmapx2 = pmapx;
    float *pmapy2 = pmapy;
    mi_eptz_map_info *pmap_info2 = pmap_info;

    size = data->out_tile.out_width_tile * data->out_tile.out_height_tile;
    pmap_info2->in_width = data->src_img.ulwidth;
    pmap_info2->in_height = data->src_img.ulheight;
    pmap_info2->out_width = data->dst_img.ulwidth;
    pmap_info2->out_height = data->dst_img.ulheight;
    pmap_info2->grid_size = data->para.tconfig_para.grid_size;
    pmap_info2->map_width = data->out_tile.out_width_tile;
    pmap_info2->map_height = data->out_tile.out_height_tile;
    printf("in res:%dx%d out res:%dx%d\n", pmap_info2->in_width, pmap_info2->in_height, pmap_info2->out_width, pmap_info2->out_height);
    printf("map grid:%dx%d grid size:%d\n", pmap_info2->map_width, pmap_info2->map_height, pmap_info2->grid_size);
    for (i = 0; i < size; i++)
    {
        pmapx2[i] = Q15toFloat(mapx_Q15[i]);
        pmapy2[i] = Q15toFloat(mapy_Q15[i]);
    }
    return ret;
}

mi_eptz_err mi_eptz_runtime_bin_gen(EPTZ_DEV_HANDLE eptz_handle, void **ppbin_buf, int *pbin_size)
{
    eptz_data *data;
    int ret = MI_EPTZ_ERR_NONE;
    int v20 = 512;
    int v24;
    ldc_bin_mi_cfg bin_cfg;

    v24 = mi_eis_status_check(eptz_handle, 1);
    if (!v24)
    {
        v20 = mi_eis_runtime_bin_gen(eptz_handle, ppbin_buf, pbin_size);
        if (v20 == 512)
        {
            goto exit;
        }
        return MI_EPTZ_ERR_RSC_PROCESS;
    }
    data = eptz_handle;
    ret = eptz_lib_bin_gen(data, &bin_cfg, ppbin_buf);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    *pbin_size = eptz_bin_size_calculate(data->ldc_splitData.ptile, data->ldc_splitData.tile_num, data->para.tconfig_para.ldc_eis_split);
exit:
    if (DEB_MSG_LEVL & 2)
    {
        printf("[DEBUG] deb_state: %d\n", 1033);
    }
    return ret;
}

mi_eptz_err mi_eptz_cjson_parse(void *pConfigAddr, mi_eptz_para **pptconfig_para, CJSON_HANDLE *pcjson_handle)
{
    int ret = MI_EPTZ_ERR_NONE;
    int v12 = 0;

    v12 = MI_LDC_ParseJsonChnParam(pConfigAddr, pptconfig_para, pcjson_handle);
    if (v12)
    {
        ret = MI_EPTZ_ERR_PARSE_JSON_FORMAT;
        return ret;
    }
    return ret;
}

CJSON_HANDLE mi_eptz_cjson_parse_mulview(void *pConfigAddr)
{
    CJSON_HANDLE v8 = NULL;

    v8 = MI_LDC_ParseJsonChnParam_mulview(pConfigAddr);
    return v8;
}

mi_eptz_err mi_eptz_cjson_fill_eptzPara(CJSON_HANDLE cjson_handle, int view_index, mi_eptz_para **pptconfig_para)
{
    int ret = MI_EPTZ_ERR_NONE;
    int v20 = 0;
    CJSON_HANDLE cjson_handle2 = NULL;

    cjson_handle2 = cjson_handle;
    v20 = MI_LDC_FillJsonChnParam(cjson_handle2, view_index, pptconfig_para);
    if (v20 != 512)
    {
        ret = v20;
        if (DEB_MSG_LEVL & 1)
        {
            printf("MI_LDC_FillJsonChnParam error: %d\n", ret);
        }
        return ret;
    }
    return ret;
}

int mi_eptz_cjson_get_viewNum(CJSON_HANDLE cjson_handle)
{
    int ret = 0;
    CJSON_HANDLE cjson_handle2 = NULL;

    cjson_handle2 = cjson_handle;
    ret = MI_LDC_GetJsonChnNum(cjson_handle2);
    return ret;
}

int mi_eptz_cjson_get_screenUpdate(CJSON_HANDLE cjson_handle)
{
    int ret = 0;
    CJSON_HANDLE cjson_handle2 = NULL;

    cjson_handle2 = cjson_handle;
    ret = MI_LDC_GetJsonScreenUpdate(cjson_handle2);
    return ret;
}

int mi_eptz_cjson_get_viewUpdate(CJSON_HANDLE cjson_handle, int view_index)
{
    int ret = 0;
    CJSON_HANDLE cjson_handle2 = NULL;

    cjson_handle2 = cjson_handle;
    ret = MI_LDC_GetJsonViewUpdate(cjson_handle2, view_index);
    return ret;
}

mi_eptz_err mi_eptz_cjson_free(CJSON_HANDLE cjson_handle)
{
    int ret = MI_EPTZ_ERR_NONE;
    CJSON_HANDLE cjson_handle2 = NULL;

    cjson_handle2 = cjson_handle;
    if (!cjson_handle2)
    {
        ret = MI_EPTZ_ERR_MEM_FREE_FAIL;
        return ret;
    }
    MI_LDC_ReleaseJsonChnParam(cjson_handle2);
    return ret;
}

int mi_eptz_get_pf_buffer_info(mi_pf_para *ptpf_para)
{
    int ret = 0;

    ret = eptz_get_pf_buffer_info(ptpf_para);
    return ret;
}

EPTZ_DEV_HANDLE mi_eptz_runtime_pf_init(void *pWorkingBuffer, int working_buf_len, mi_pf_para *ptpf_para)
{
    pf_handle *v8 = NULL;
    pf_handle *v12;

    v8 = eptz_pf_init(pWorkingBuffer, working_buf_len, ptpf_para);
    if (v8->error_state != 512)
    {
        return NULL;
    }
    v12 = v8;
    return v12;
}

mi_eptz_err mi_eptz_runtime_pf_point(EPTZ_DEV_HANDLE eptz_handle, mi_pf_para *ptpf_para, void *ptpoint_out, void *ptpoint_in)
{
    int ret = MI_EPTZ_ERR_NONE;
    pf_handle *handle = NULL;

    handle = eptz_handle;
    if (!handle)
    {
        if (DEB_MSG_LEVL & 1)
        {
            printf("pf handle err: %d\n", 585);
        }
        return MI_EPTZ_ERR_INVALID_POINTER;
    }
    if (!ptpf_para || !ptpf_para->p_pfmode_para_out || !ptpf_para->p_pfmode_para_in)
    {
        return MI_EPTZ_ERR_PF_PARA;
    }
    handle->ptin->bin_status = BIN_DONE;
    handle->ptout->bin_status = BIN_DONE;
    ret = eptz_lib_parameter_set(handle->ptin, ptpf_para->p_pfmode_para_in);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    ret = eptz_lib_parameter_set(handle->ptout, ptpf_para->p_pfmode_para_out);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    ret = eptz_lib_pf_point(handle, ptpf_para, ptpoint_out, ptpoint_in);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}

mi_eptz_err mi_get_map_boundary(EPTZ_DEV_HANDLE eptz_handle, boundary_info *ptboundary)
{
    int ret = MI_EPTZ_ERR_NONE;

    if (!ptboundary)
    {
        ret = MI_EPTZ_ERR_NOT_INIT;
        return ret;
    }
    ret = mi_get_eis_map_boundary(eptz_handle, ptboundary);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}
