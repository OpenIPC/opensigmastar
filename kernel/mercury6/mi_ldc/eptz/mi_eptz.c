#include "eptz.h"
#include "CrossPlatform.h"
#include "debug.h"
#include "json_parser_api.h"
#include "mi_st_stitch.h"
#include "sscanf-ldc.h"
#include "st_stitch.h"
#include <linux/string.h>

int isspace_ldc(int c)
{
    return c == '\t' || c == ' ';
}

static int mi_eptz_path_copy(char *buf, int len, int pos, mi_eptz_config_param *ptconfig_para, int index)
{
    int k = ptconfig_para->path_name_len[index];

    while (pos < len)
    {
        char c = buf[pos];

        if (isspace_ldc(c) || k >= (int)sizeof(ptconfig_para->path_name[0]) - 1)
            break;
        ptconfig_para->path_name[index][k] = c;
        pos++;
        k++;
        ptconfig_para->path_name_len[index] = k;
    }
    ptconfig_para->path_name[index][k] = '\0';

    return pos;
}

static int mi_eptz_option_find(char *buf, int len, int pos)
{
    int dash = pos;

    if (buf[pos] != '-' && pos < len - 1)
    {
        do
        {
            dash++;
        } while (buf[dash] != '-' && dash < len - 1);
    }

    return dash;
}

EPTZ_NO_NEON mi_eptz_err mi_eptz_config_set(mi_eptz_chnattr_t *ptchnattr, mi_eptz_para *ptconfig_para)
{
    mi_eptz_config_param *ptconfig = &ptconfig_para->tconfig_para;
    int count = 0;
    char *buf;
    int len;
    int pos, dash, start;
    int path_index;
    int ret;

    memset(ptconfig, 0, sizeof(mi_eptz_config_param));
    buf = ptchnattr->pConfigAddr;
    len = ptchnattr->u32ConfigSize;
    ptconfig->ptchnattr = ptchnattr;
    if (buf == NULL)
    {
        EPTZ_ERR("ERROR: can't allocate memory\n");
        return MI_EPTZ_ERR_PARSE_LINE_BUFFER;
    }

    memset(ptconfig->path_name_len, 0, sizeof(ptconfig->path_name_len));
    ptconfig->hw_mode = -1;
    ptconfig->x_resize_ratio = 100;
    ptconfig->y_resize_ratio = 100;
    ptconfig->pixel_size = EPTZ_PIXEL_SIZE_NONE;

    pos = 0;
    while (pos < len)
    {
        dash = mi_eptz_option_find(buf, len, pos);
        pos = dash + 1;
        switch (buf[pos])
        {
            case 'a':
                start = dash + 3;
                ret = sscanf_ldc(&buf[start], "%d %d %n", &ptconfig->radius_min, &ptconfig->radius_max, &count);
                if (ret != 2)
                    EPTZ_ERR("%d:%d -s expects 2 values - tilt_min, tilt_max\n", 0, start);
                pos = start + count;
                break;
            case 'b':
                switch (buf[dash + 2])
                {
                    case 'p':
                        pos = dash + 4;
                        path_index = PATH_MAP_X_STITCH;
                        break;
                    case 'q':
                        pos = dash + 4;
                        path_index = PATH_MAP_Y_STITCH;
                        break;
                    case 'x':
                        pos = dash + 4;
                        path_index = PATH_MAP_X;
                        break;
                    case 'y':
                        pos = dash + 4;
                        path_index = PATH_MAP_Y;
                        break;
                    default:
                        pos = dash + 3;
                        path_index = PATH_LDC_BIN;
                        break;
                }
                pos = mi_eptz_path_copy(buf, len, pos, ptconfig, path_index);
                break;
            case 'c':
                if (buf[dash + 2] == 'o')
                {
                    start = dash + 4;
                    ret = sscanf_ldc(&buf[start], "%d %d %d %n", &ptconfig->in_xc_offset, &ptconfig->in_yc_offset,
                                     &ptconfig->in_fisheye_radius, &count);
                    if (ret != 3)
                        EPTZ_ERR("%d:%d -s expects 3 values - in_xc, in_yc, in_fisheye_radius\n", 0, start);
                    ptconfig->in_xc = -1;
                    pos = start + count;
                    ptconfig->in_yc = -1;
                }
                else if (buf[dash + 2] == 'p')
                {
                    start = dash + 4;
                    ret = sscanf_ldc(&buf[start], "%d %n", &ptconfig->crop_en, &count);
                    if (ret != 1)
                        EPTZ_ERR("%d:%d -s expects 1 values - crop_en\n", 0, start);
                    pos = start + count;
                }
                else
                {
                    start = dash + 3;
                    ret = sscanf_ldc(&buf[start], "%d %d %d %n", &ptconfig->in_xc, &ptconfig->in_yc, &ptconfig->in_fisheye_radius,
                                     &count);
                    if (ret != 3)
                        EPTZ_ERR("%d:%d -s expects 3 values - in_xc, in_yc, in_fisheye_radius\n", 0, start);
                    ptconfig->in_xc_offset = -1;
                    pos = start + count;
                    ptconfig->in_yc_offset = -1;
                }
                break;
            case 'd':
                start = dash + 3;
                ret = sscanf_ldc(&buf[start], "%d %d %n", &ptconfig->grid_size, &ptconfig->grid_size_h, &count);
                if (ret == 1)
                    ptconfig->grid_size_h = ptconfig->grid_size;
                if (ptconfig->grid_size != 1 && ptconfig->grid_size != 2 && ptconfig->grid_size != 4 && ptconfig->grid_size != 8
                    && ptconfig->grid_size != 16 && ptconfig->grid_size != 32 && ptconfig->grid_size != 64)
                    EPTZ_ERR("%d:%d -d expects 64, 32, 16, 8, 4, 2 or 1\n", 0, start);
                pos = start + count;
                break;
            case 'e':
                start = dash + 3;
                ret = sscanf_ldc(&buf[start], "%d%n", &ptconfig->ldc_eis_split, &count);
                if (ret != 1)
                {
                    if (!(DEB_MSG_LEVL & DEB_LEVEL_ERR))
                    {
                        pos = start + count;
                        break;
                    }
                    CamOsPrintf("%d:%d scanf ldc or eis split flag failed.\n", 0, start);
                }
                if ((unsigned int)ptconfig->ldc_eis_split > 1)
                    EPTZ_ERR("%d:%d -k expects 0, 1. 0: ldc split, 1: eis split\n", 0, start);
                pos = start + count;
                break;
            case 'f':
                if (buf[dash + 2] == 'v')
                {
                    start = dash + 4;
                    sscanf_ldc(&buf[start], "%d%n", &ptconfig->fov_out_1p, &count);
                    if ((unsigned int)ptconfig->fov_out_1p > 360)
                        EPTZ_ERR("%d:%d -f over FOV range from 0 to 360\n", 0, start);
                }
                else
                {
                    start = dash + 3;
                    sscanf_ldc(&buf[start], "%d%n", &ptconfig->frame_cnt, &count);
                    if ((unsigned int)(ptconfig->frame_cnt - 2) > 2)
                        EPTZ_ERR("%d:%d -f expects 2, 3 or 4\n", 0, start);
                }
                pos = start + count;
                break;
            case 'g':
                pos = mi_eptz_path_copy(buf, len, dash + 3, ptconfig, PATH_SRC_IMAGE);
                break;
            case 'h':
                start = dash + 3;
                sscanf_ldc(&buf[start], "%d%n", &ptconfig->hw_mode, &count);
                if ((unsigned int)ptconfig->hw_mode > 4)
                    EPTZ_ERR("%d:%d -h expects 0, 1, 2, 3 or 4\n", 0, start);
                pos = start + count;
                break;
            case 'i':
                if (buf[dash + 2] == 'r')
                {
                    start = dash + 4;
                    ret = sscanf_ldc(&buf[start], "%d %d %n", &ptconfig->x_resize_ratio, &ptconfig->y_resize_ratio, &count);
                    if (ret != 2)
                        EPTZ_ERR("%d:%d -ir expects 2 values - x_resize_ratio, y_resize_ratio\n", 0, start);
                    pos = start + count;
                }
                else
                {
                    pos = mi_eptz_path_copy(buf, len, dash + 3, ptconfig, PATH_IN_FOLDER);
                }
                break;
            case 'j':
                start = dash + 3;
                sscanf_ldc(&buf[start], "%d %d%n", &ptconfig->xBaseBits, &ptconfig->yBaseBits, &count);
                if ((unsigned int)(ptconfig->xBaseBits - 3) > 1 || (unsigned int)(ptconfig->yBaseBits - 3) > 1)
                    EPTZ_ERR("Invalid xBaseBists or yBaseBits, xBaseBits = %d, yBaseBits = %d\n", ptconfig->xBaseBits,
                             ptconfig->yBaseBits);
                pos = start + count;
                break;
            case 'k':
                start = dash + 3;
                sscanf_ldc(&buf[start], "%d%n", &ptconfig->calib_type, &count);
                if ((unsigned int)ptconfig->calib_type > 3)
                    EPTZ_ERR("%d:%d -d expects 0, 1, 2 or 3\n", 0, start);
                pos = start + count;
                break;
            case 'm':
                start = dash + 3;
                sscanf_ldc(&buf[start], "%d%n", &ptconfig->ldc_mode, &count);
                if ((unsigned int)ptconfig->ldc_mode > 15)
                    EPTZ_ERR("%d:%d -d expects 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14 or 15\n", 0, start);
                pos = start + count;
                break;
            case 'o':
                if (buf[dash + 2] == 'f')
                {
                    start = dash + 4;
                    ret = sscanf_ldc(&buf[start], "%d %d %n", &ptconfig->output_offset_x, &ptconfig->output_offset_y, &count);
                    if (ret != 2)
                        EPTZ_ERR("%d:%d -of expects 2 values - output_offset_x, output_offset_y\n", 0, start);
                    pos = start + count;
                }
                else
                {
                    pos = mi_eptz_path_copy(buf, len, dash + 3, ptconfig, PATH_OUT_FOLDER);
                }
                break;
            case 'p':
                start = dash + 3;
                ret = sscanf_ldc(&buf[start], "%d %d %n", &ptconfig->pan_min, &ptconfig->pan_max, &count);
                if (ret != 2)
                    EPTZ_ERR("%d:%d -s expects 2 values - pan_min, pan_max\n", 0, start);
                pos = start + count;
                break;
            case 'r':
                start = dash + 3;
                ret = sscanf_ldc(&buf[start], "%d %d %n", &ptconfig->rotate_min, &ptconfig->rotate_max, &count);
                if (ret != 2)
                    EPTZ_ERR("%d:%d -s expects 2 values - tilt_min, tilt_max\n", 0, start);
                pos = start + count;
                break;
            case 's':
                switch (buf[dash + 2])
                {
                    case 'i':
                        start = dash + 4;
                        ret = sscanf_ldc(&buf[start], "%d %d %d %d %n", &ptconfig->square_width, &ptconfig->square_height,
                                         &ptconfig->squar_frame_number, &ptconfig->square_size, &count);
                        if (ret != 4)
                            EPTZ_ERR("%d:%d -s expects 4 values - square_width, square_height, squar_frame_number, square_size\n",
                                     0, start);
                        break;
                    case 'l':
                        start = dash + 4;
                        ret = sscanf_ldc(&buf[start], "%d%n", &ptconfig->ln_percentage, &count);
                        if (ret != 1)
                            EPTZ_ERR("%d:%d -s expects 1 values - ln_percentage\n", 0, start);
                        break;
                    case 'm':
                        start = dash + 4;
                        ret = sscanf_ldc(&buf[start], "%d %d %n", &ptconfig->map_width, &ptconfig->map_height, &count);
                        if (ret != 2)
                            EPTZ_ERR("%d:%d -sm expects 2 values - map_width, map_height\n", 0, start);
                        break;
                    case 't':
                        start = dash + 4;
                        ret = sscanf_ldc(&buf[start], "%d %d %d %d %d %d %n", &ptconfig->stereo_detect_en, &ptconfig->stereo_calib_en,
                                         &ptconfig->stereo_rectify_offset_x, &ptconfig->stereo_rectify_offset_y,
                                         &ptconfig->stereo_rectify_offset_rot, &ptconfig->isShowing, &count);
                        if (ret != 6)
                            EPTZ_ERR("%d:%d -s expects 6 values - stereo_detect_en, stereo_calib_en, stereo_rectify_offset_x, stereo_rectify_offset_y, stereo_rectify_rot\n",
                                     0, start);
                        break;
                    default:
                        start = dash + 3;
                        ret = sscanf_ldc(&buf[start], "%d %d %d %d %n", &ptconfig->in_width, &ptconfig->in_height,
                                         &ptconfig->out_width, &ptconfig->out_height, &count);
                        if (ret != 4)
                            EPTZ_ERR("%d:%d -s expects 4 values - in_width, in_height, out_width, out_height\n", 0, start);
                        break;
                }
                pos = start + count;
                break;
            case 't':
                start = dash + 3;
                ret = sscanf_ldc(&buf[start], "%d %d %n", &ptconfig->tilt_min, &ptconfig->tilt_max, &count);
                if (ret != 2)
                    EPTZ_ERR("%d:%d -s expects 2 values - tilt_min, tilt_max\n", 0, start);
                pos = start + count;
                break;
            case 'y':
                start = dash + 3;
                ret = sscanf_ldc(&buf[start], "%d%n", &ptconfig->table_width, &count);
                if (ret != 1)
                {
                    if (!(DEB_MSG_LEVL & DEB_LEVEL_ERR))
                    {
                        pos = start + count;
                        break;
                    }
                    CamOsPrintf("%d:%d Scanf hardware limit table width failed.\n", 0, start);
                }
                if ((unsigned int)(ptconfig->table_width - 32) > 224 || (ptconfig->table_width & 0x1f) != 0)
                    EPTZ_ERR("%d:%d -y must aligned to 32\n", 0, start);
                pos = start + count;
                break;
            case 'z':
                start = dash + 3;
                ret = sscanf_ldc(&buf[start], "%d %d %n", &ptconfig->zoom_min, &ptconfig->zoom_max, &count);
                if (ret != 2)
                    EPTZ_ERR("%d:%d -s expects 2 values - zoom_min, zoom_max\n", 0, start);
                pos = start + count;
                break;
            default:
                break;
        }
    }

    ret = eptz_align_in((unsigned int *)&ptconfig->in_width, (unsigned int *)&ptconfig->in_height);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        EPTZ_ERR("[ERR] The input width should be multiples of %d and the input height should be multiples of %d. w:%d, h:%d\n",
                 32, 2, ptconfig->in_width, ptconfig->in_height);
        return ret;
    }
    eptz_align_out((unsigned int *)&ptconfig->out_width, (unsigned int *)&ptconfig->out_height, ptconfig->grid_size,
                   ptconfig->grid_size_h);
    if (ptconfig->table_width == 0)
        ptconfig->table_width = 256;

    return MI_EPTZ_ERR_NONE;
}

EPTZ_NO_NEON mi_eptz_err mi_eptz_config_parse(char *pszFileName, mi_eptz_para *ptconfig_para)
{
    mi_eptz_config_param *ptconfig = &ptconfig_para->tconfig_para;
    int count = 0;
    CamFsFd fd;
    char *buf;
    int len;
    int pos, dash, start;
    int path_index;
    int no_in_folder;
    int no_ln;
    int ret;

    memset(ptconfig, 0, sizeof(mi_eptz_config_param));
    if (CamFsOpen(&fd, pszFileName, 0, 0777) != CAM_FS_OK)
    {
        EPTZ_ERR("ERROR: can't open configuration file %s\n", pszFileName);
        return MI_EPTZ_ERR_PARSE_FILE_READ;
    }

    memset(ptconfig->path_name_len, 0, sizeof(ptconfig->path_name_len));
    len = CamFsSeek(fd, 0, 2);
    CamFsSeek(fd, 0, 0);
    if (len < 0 || len > 0x100000)
    {
        EPTZ_ERR("ERROR: the line is empty %s\n", pszFileName);
        CamFsClose(fd);
        return MI_EPTZ_ERR_PARSE_FILE_READ;
    }
    buf = CamOsMemAlloc(len + 1);
    if (buf == NULL)
    {
        EPTZ_ERR("ERROR: can't allocate memory\n");
        CamFsClose(fd);
        return MI_EPTZ_ERR_PARSE_LINE_BUFFER;
    }
    len = CamFsRead(fd, buf, len);
    if (len < 0)
    {
        EPTZ_ERR("ERROR: the line is empty %s\n", pszFileName);
        CamFsClose(fd);
        CamOsMemRelease(buf);
        return MI_EPTZ_ERR_PARSE_FILE_READ;
    }
    buf[len] = '\0';

    len = strlen(buf);
    ptconfig->hw_mode = -1;
    ptconfig->x_resize_ratio = 100;
    ptconfig->y_resize_ratio = 100;
    ptconfig->pixel_size = EPTZ_PIXEL_SIZE_NONE;
    ptconfig->calib_type = 0;
    no_in_folder = 1;

    pos = 0;
    while (pos < len)
    {
        dash = mi_eptz_option_find(buf, len, pos);
        pos = dash + 1;
        switch (buf[pos])
        {
            case 'a':
                start = dash + 3;
                ret = sscanf_ldc(&buf[start], "%d %d %n", &ptconfig->radius_min, &ptconfig->radius_max, &count);
                if (ret != 2)
                    EPTZ_ERR("%d:%d -s expects 2 values - tilt_min, tilt_max\n", 0, start);
                pos = start + count;
                break;
            case 'b':
                switch (buf[dash + 2])
                {
                    case 'p':
                        pos = dash + 4;
                        path_index = PATH_MAP_X_STITCH;
                        break;
                    case 'q':
                        pos = dash + 4;
                        path_index = PATH_MAP_Y_STITCH;
                        break;
                    case 'x':
                        pos = dash + 4;
                        path_index = PATH_MAP_X;
                        break;
                    case 'y':
                        pos = dash + 4;
                        path_index = PATH_MAP_Y;
                        break;
                    default:
                        pos = dash + 3;
                        path_index = PATH_LDC_BIN;
                        break;
                }
                pos = mi_eptz_path_copy(buf, len, pos, ptconfig, path_index);
                break;
            case 'c':
                if (buf[dash + 2] == 'o')
                {
                    start = dash + 4;
                    ret = sscanf_ldc(&buf[start], "%d %d %d %n", &ptconfig->in_xc_offset, &ptconfig->in_yc_offset,
                                     &ptconfig->in_fisheye_radius, &count);
                    if (ret != 3)
                        EPTZ_ERR("%d:%d -s expects 3 values - in_xc, in_yc, in_fisheye_radius\n", 0, start);
                    ptconfig->in_xc = -1;
                    pos = start + count;
                    ptconfig->in_yc = -1;
                }
                else if (buf[dash + 2] == 'p')
                {
                    start = dash + 4;
                    ret = sscanf_ldc(&buf[start], "%d %n", &ptconfig->crop_en, &count);
                    if (ret != 1)
                        EPTZ_ERR("%d:%d -s expects 1 values - crop_en\n", 0, start);
                    pos = start + count;
                }
                else
                {
                    start = dash + 3;
                    ret = sscanf_ldc(&buf[start], "%d %d %d %n", &ptconfig->in_xc, &ptconfig->in_yc, &ptconfig->in_fisheye_radius,
                                     &count);
                    if (ret != 3)
                        EPTZ_ERR("%d:%d -s expects 3 values - in_xc, in_yc, in_fisheye_radius\n", 0, start);
                    ptconfig->in_xc_offset = -1;
                    pos = start + count;
                    ptconfig->in_yc_offset = -1;
                }
                break;
            case 'd':
                start = dash + 3;
                ret = sscanf_ldc(&buf[start], "%d %d %n", &ptconfig->grid_size, &ptconfig->grid_size_h, &count);
                if (ret == 1)
                    ptconfig->grid_size_h = ptconfig->grid_size;
                if (ptconfig->grid_size != 1 && ptconfig->grid_size != 2 && ptconfig->grid_size != 4 && ptconfig->grid_size != 8
                    && ptconfig->grid_size != 16 && ptconfig->grid_size != 32 && ptconfig->grid_size != 64)
                    EPTZ_ERR("%d:%d -d expects 64, 32, 16, 8, 4, 2, or 1\n", 0, start);
                pos = start + count;
                break;
            case 'e':
                start = dash + 3;
                ret = sscanf_ldc(&buf[start], "%d%n", &ptconfig->ldc_eis_split, &count);
                if (ret != 1)
                {
                    if (!(DEB_MSG_LEVL & DEB_LEVEL_ERR))
                    {
                        pos = start + count;
                        break;
                    }
                    CamOsPrintf("%d:%d scanf ldc or eis split flag failed.\n", 0, start);
                }
                if ((unsigned int)ptconfig->ldc_eis_split > 1)
                    EPTZ_ERR("%d:%d -k expects 0, 1. 0: ldc split, 1: eis split\n", 0, start);
                pos = start + count;
                break;
            case 'f':
                if (buf[dash + 2] == 'v')
                {
                    start = dash + 4;
                    sscanf_ldc(&buf[start], "%d%n", &ptconfig->fov_out_1p, &count);
                    if ((unsigned int)ptconfig->fov_out_1p > 360)
                        EPTZ_ERR("%d:%d -f over FOV range from 0 to 360\n", 0, start);
                }
                else
                {
                    start = dash + 3;
                    sscanf_ldc(&buf[start], "%d%n", &ptconfig->frame_cnt, &count);
                    if ((unsigned int)(ptconfig->frame_cnt - 2) > 2)
                        EPTZ_ERR("%d:%d -f expects 2, 3 or 4\n", 0, start);
                }
                pos = start + count;
                break;
            case 'g':
                pos = mi_eptz_path_copy(buf, len, dash + 3, ptconfig, PATH_SRC_IMAGE);
                break;
            case 'h':
                start = dash + 3;
                sscanf_ldc(&buf[start], "%d%n", &ptconfig->hw_mode, &count);
                if ((unsigned int)ptconfig->hw_mode > 4)
                    EPTZ_ERR("%d:%d -h expects 0, 1, 2, 3 or 4\n", 0, start);
                pos = start + count;
                break;
            case 'i':
                if (buf[dash + 2] == 'r')
                {
                    start = dash + 4;
                    ret = sscanf_ldc(&buf[start], "%d %d %n", &ptconfig->x_resize_ratio, &ptconfig->y_resize_ratio, &count);
                    if (ret != 2)
                        EPTZ_ERR("%d:%d -ir expects 2 values - x_resize_ratio, y_resize_ratio\n", 0, start);
                    pos = start + count;
                }
                else
                {
                    pos = mi_eptz_path_copy(buf, len, dash + 3, ptconfig, PATH_IN_FOLDER);
                    no_in_folder = 0;
                }
                break;
            case 'j':
                start = dash + 3;
                sscanf_ldc(&buf[start], "%d %d%n", &ptconfig->xBaseBits, &ptconfig->yBaseBits, &count);
                if ((unsigned int)(ptconfig->xBaseBits - 3) > 1 || (unsigned int)(ptconfig->yBaseBits - 3) > 1)
                    EPTZ_ERR("Invalid xBaseBists or yBaseBits, xBaseBits = %d, yBaseBits = %d\n", ptconfig->xBaseBits,
                             ptconfig->yBaseBits);
                pos = start + count;
                break;
            case 'k':
                start = dash + 3;
                sscanf_ldc(&buf[start], "%d%n", &ptconfig->calib_type, &count);
                if ((unsigned int)ptconfig->calib_type > 3)
                    EPTZ_ERR("%d:%d -d expects 0, 1, 2 or 3\n", 0, start);
                pos = start + count;
                break;
            case 'm':
                start = dash + 3;
                sscanf_ldc(&buf[start], "%d%n", &ptconfig->ldc_mode, &count);
                if ((unsigned int)ptconfig->ldc_mode > 15)
                    EPTZ_ERR("%d:%d -d expects 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14 or 15\n", 0, start);
                pos = start + count;
                break;
            case 'o':
                if (buf[dash + 2] == 'f')
                {
                    start = dash + 4;
                    ret = sscanf_ldc(&buf[start], "%d %d %n", &ptconfig->output_offset_x, &ptconfig->output_offset_y, &count);
                    if (ret != 2)
                        EPTZ_ERR("%d:%d -of expects 2 values - output_offset_x, output_offset_y\n", 0, start);
                    pos = start + count;
                }
                else
                {
                    pos = mi_eptz_path_copy(buf, len, dash + 3, ptconfig, PATH_OUT_FOLDER);
                }
                break;
            case 'p':
                start = dash + 3;
                ret = sscanf_ldc(&buf[start], "%d %d %n", &ptconfig->pan_min, &ptconfig->pan_max, &count);
                if (ret != 2)
                    EPTZ_ERR("%d:%d -s expects 2 values - pan_min, pan_max\n", 0, start);
                pos = start + count;
                break;
            case 'r':
                start = dash + 3;
                ret = sscanf_ldc(&buf[start], "%d %d %n", &ptconfig->rotate_min, &ptconfig->rotate_max, &count);
                if (ret != 2)
                    EPTZ_ERR("%d:%d -s expects 2 values - tilt_min, tilt_max\n", 0, start);
                pos = start + count;
                break;
            case 's':
                no_ln = 0;
                switch (buf[dash + 2])
                {
                    case 'i':
                        start = dash + 4;
                        ret = sscanf_ldc(&buf[start], "%d %d %d %d %n", &ptconfig->square_width, &ptconfig->square_height,
                                         &ptconfig->squar_frame_number, &ptconfig->square_size, &count);
                        if (ret != 4)
                            EPTZ_ERR("%d:%d -s expects 4 values - square_width, square_height, squar_frame_number, square_size\n",
                                     0, start);
                        break;
                    case 'l':
                        if (buf[dash + 3] != 'n')
                        {
                            start = dash + 3;
                            no_ln = 1;
                            break;
                        }
                        start = dash + 5;
                        ret = sscanf_ldc(&buf[start], "%d%n", &ptconfig->ln_percentage, &count);
                        if (ret != 1)
                        {
                            if (!(DEB_MSG_LEVL & DEB_LEVEL_ERR))
                                break;
                            CamOsPrintf("%d:%d -s expects 1 values - ln_percentage\n", 0, start);
                        }
                        if ((unsigned int)ptconfig->ln_percentage > 100)
                            EPTZ_ERR("%d:%d -sln over range of blending percentage from 0 to 100\n", 0, start);
                        break;
                    case 'm':
                        start = dash + 4;
                        ret = sscanf_ldc(&buf[start], "%d %d %n", &ptconfig->map_width, &ptconfig->map_height, &count);
                        if (ret != 2)
                            EPTZ_ERR("%d:%d -sm expects 2 values - map_width, map_height\n", 0, start);
                        break;
                    case 't':
                        start = dash + 4;
                        ret = sscanf_ldc(&buf[start], "%d %d %d %d %d %d %n", &ptconfig->stereo_detect_en, &ptconfig->stereo_calib_en,
                                         &ptconfig->stereo_rectify_offset_x, &ptconfig->stereo_rectify_offset_y,
                                         &ptconfig->stereo_rectify_offset_rot, &ptconfig->isShowing, &count);
                        if (ret != 6)
                            EPTZ_ERR("%d:%d -s expects 6 values - stereo_detect_en, stereo_calib_en, stereo_rectify_offset_x, stereo_rectify_offset_y, stereo_rectify_rot\n",
                                     0, start);
                        break;
                    default:
                        start = dash + 3;
                        ret = sscanf_ldc(&buf[start], "%d %d %d %d %n", &ptconfig->in_width, &ptconfig->in_height,
                                         &ptconfig->out_width, &ptconfig->out_height, &count);
                        if (ret != 4)
                            EPTZ_ERR("%d:%d -s expects 4 values - in_width, in_height, out_width, out_height\n", 0, start);
                        break;
                }
                if (no_ln)
                    pos = start;
                else
                    pos = start + count;
                break;
            case 't':
                start = dash + 3;
                ret = sscanf_ldc(&buf[start], "%d %d %n", &ptconfig->tilt_min, &ptconfig->tilt_max, &count);
                if (ret != 2)
                    EPTZ_ERR("%d:%d -s expects 2 values - tilt_min, tilt_max\n", 0, start);
                pos = start + count;
                break;
            case 'y':
                start = dash + 3;
                ret = sscanf_ldc(&buf[start], "%d%n", &ptconfig->table_width, &count);
                if (ret != 1)
                {
                    if (!(DEB_MSG_LEVL & DEB_LEVEL_ERR))
                    {
                        pos = start + count;
                        break;
                    }
                    CamOsPrintf("%d:%d Scanf hardware limit table width failed.\n", 0, start);
                }
                if ((unsigned int)(ptconfig->table_width - 32) > 224 || (ptconfig->table_width & 0x1f) != 0)
                    EPTZ_ERR("%d:%d -y must aligned to 32\n", 0, start);
                pos = start + count;
                break;
            case 'z':
                start = dash + 3;
                ret = sscanf_ldc(&buf[start], "%d %d %n", &ptconfig->zoom_min, &ptconfig->zoom_max, &count);
                if (ret != 2)
                    EPTZ_ERR("%d:%d -s expects 2 values - zoom_min, zoom_max\n", 0, start);
                pos = start + count;
                break;
            default:
                break;
        }
    }

    if (ptconfig->ldc_mode == LDC_MODE_ST_STITCH)
        mi_st_stitch_config_parse(ptconfig_para);
    if (no_in_folder)
        EPTZ_ERR("Can't find in folder\n");

    ret = eptz_align_in((unsigned int *)&ptconfig->in_width, (unsigned int *)&ptconfig->in_height);
    if (ret == MI_EPTZ_ERR_NONE)
    {
        eptz_align_out((unsigned int *)&ptconfig->out_width, (unsigned int *)&ptconfig->out_height, ptconfig->grid_size,
                       ptconfig->grid_size_h);
        if (ptconfig->table_width == 0)
            ptconfig->table_width = 256;
    }
    else
    {
        EPTZ_ERR("[ERR] The input width should be multiples of %d and the input height should be multiples of %d. w:%d, h:%d\n",
                 32, 2, ptconfig->in_width, ptconfig->in_height);
    }
    CamFsClose(fd);
    CamOsMemRelease(buf);

    return ret;
}

int mi_eptz_get_buffer_info(mi_eptz_para *ptconfig_para)
{
    return eptz_get_buffer_info(&ptconfig_para->tconfig_para);
}

mi_eptz_err mi_eptz_buffer_free(LDC_BIN_HANDLE pldc_bin)
{
    if (pldc_bin == NULL)
        return MI_EPTZ_ERR_MEM_FREE_FAIL;

    CamOsMemRelease(pldc_bin);

    return MI_EPTZ_ERR_NONE;
}

EPTZ_DEV_HANDLE mi_eptz_runtime_init(void *pWorkingBuffer, int working_buf_len, mi_eptz_para *ptconfig_para)
{
    eptz_data *pteptzData;

    if (!Platform_Check())
    {
        EPTZ_ERR("****** Warning!! IC version check wrong ******\n");
        return NULL;
    }

    pteptzData = eptz_map_init(pWorkingBuffer, working_buf_len, ptconfig_para);
    if (pteptzData != NULL && pteptzData->error_state == MI_EPTZ_ERR_NONE)
        return pteptzData;

    return NULL;
}

mi_eptz_err mi_eptz_runtime_map_gen(EPTZ_DEV_HANDLE apteptz_handle, mi_eptz_para *aptmi_eptz_para, LDC_BIN_HANDLE *pldc_bin, int *aplbin_size)
{
    ldc_bin_mi_cfg tldc_bin_cfg;
    mi_eptz_err err_state;

    EPTZ_DBG("[DEBUG] deb_state: %d\n", 0x407);
    err_state = eptz_lib_parameter_set(apteptz_handle, aptmi_eptz_para);
    if (err_state != MI_EPTZ_ERR_NONE)
        return err_state;

    EPTZ_DBG("[DEBUG] deb_state: %d\n", 0x408);
    err_state = eptz_lib_map_gen(apteptz_handle, &tldc_bin_cfg, pldc_bin, aplbin_size);
    if (err_state == MI_EPTZ_ERR_NONE)
        EPTZ_DBG("[DEBUG] deb_state: %d\n", 0x409);

    return err_state;
}

mi_eptz_err mi_eptz_runtime_bin_size(EPTZ_DEV_HANDLE eptz_handle, mi_eptz_para *ptconfig_para, int *pbin_size)
{
    mi_eptz_err err_state;

    EPTZ_DBG("[DEBUG] deb_state: %d\n", 0x407);
    err_state = eptz_lib_parameter_set(eptz_handle, ptconfig_para);
    if (err_state != MI_EPTZ_ERR_NONE)
        return err_state;

    EPTZ_DBG("[DEBUG] deb_state: %d\n", 0x408);

    return eptz_lib_bin_size(eptz_handle, pbin_size);
}

mi_eptz_err mi_eptz_runtime_bin_gen(EPTZ_DEV_HANDLE eptz_handle, void **ppbin_buf, int *pbin_size)
{
    eptz_data *pteptzData = eptz_handle;
    ldc_bin_mi_cfg tldc_bin_cfg;
    mi_eptz_err err_state;

    err_state = eptz_lib_bin_gen(pteptzData, &tldc_bin_cfg, ppbin_buf);
    if (err_state == MI_EPTZ_ERR_NONE)
    {
        *pbin_size = eptz_bin_size_calculate(pteptzData->ldc_splitData.tile_num);
        EPTZ_DBG("[DEBUG] deb_state: %d\n", 0x409);
    }

    return err_state;
}

mi_eptz_err mi_eptz_cjson_parse(void *pConfigAddr, mi_eptz_para **pptconfig_para, CJSON_HANDLE *pcjson_handle)
{
    int ret;

    kernel_neon_begin();
    ret = MI_LDC_ParseJsonChnParam(pConfigAddr, pptconfig_para, pcjson_handle);
    kernel_neon_end();
    if (ret != 0)
    {
        EPTZ_ERR("MI_LDC_ParseJsonChnParam error: %d\n", MI_EPTZ_ERR_PARSE_JSON_FORMAT);
        return MI_EPTZ_ERR_PARSE_JSON_FORMAT;
    }

    return MI_EPTZ_ERR_NONE;
}

CJSON_HANDLE mi_eptz_cjson_parse_mulview(void *pConfigAddr)
{
    CJSON_HANDLE cjson_handle;

    kernel_neon_begin();
    cjson_handle = MI_LDC_ParseJsonChnParam_mulview(pConfigAddr);
    kernel_neon_end();

    return cjson_handle;
}

mi_eptz_err mi_eptz_cjson_fill_eptzPara(CJSON_HANDLE cjson_handle, int view_index, mi_eptz_para **pptconfig_para)
{
    int ret;

    kernel_neon_begin();
    ret = MI_LDC_FillJsonChnParam(cjson_handle, view_index, pptconfig_para);
    kernel_neon_end();
    if (ret != MI_EPTZ_ERR_NONE)
        EPTZ_ERR("MI_LDC_FillJsonChnParam error: %d\n", ret);

    return ret;
}

int mi_eptz_cjson_get_viewNum(CJSON_HANDLE cjson_handle)
{
    int view_num;

    kernel_neon_begin();
    view_num = MI_LDC_GetJsonChnNum(cjson_handle);
    kernel_neon_end();

    return view_num;
}

int mi_eptz_cjson_get_screenUpdate(CJSON_HANDLE cjson_handle)
{
    int update;

    kernel_neon_begin();
    update = MI_LDC_GetJsonScreenUpdate(cjson_handle);
    kernel_neon_end();

    return update;
}

int mi_eptz_cjson_get_viewUpdate(CJSON_HANDLE cjson_handle, int view_index)
{
    int update;

    kernel_neon_begin();
    update = MI_LDC_GetJsonViewUpdate(cjson_handle, view_index);
    kernel_neon_end();

    return update;
}

mi_eptz_err mi_eptz_cjson_free(CJSON_HANDLE cjson_handle)
{
    if (cjson_handle == NULL)
        return MI_EPTZ_ERR_MEM_FREE_FAIL;

    MI_LDC_ReleaseJsonChnParam(cjson_handle);

    return MI_EPTZ_ERR_NONE;
}
