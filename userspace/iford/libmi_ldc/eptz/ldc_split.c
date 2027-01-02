#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ldc_split.h"
#include "eptz.h"
#include "debug.h"
#include "eis_spliter.h"
#include "q15.h"
#include "mi_eptz_linux.h"

#define container_of(ptr, type, member) ((type *)((char *)(ptr) - offsetof(type, member)))

static const int LDC_div256_8bit[256] = {
    0, 256, 128, 171, 128, 205, 171, 146, 128, 228, 205, 186, 171, 158, 146, 137,
    128, 241, 228, 216, 205, 195, 186, 178, 171, 164, 158, 152, 146, 141, 137, 132,
    128, 248, 241, 234, 228, 221, 216, 210, 205, 200, 195, 191, 186, 182, 178, 174,
    171, 167, 164, 161, 158, 155, 152, 149, 146, 144, 141, 139, 137, 134, 132, 130,
    128, 252, 248, 245, 241, 237, 234, 231, 228, 224, 221, 218, 216, 213, 210, 207,
    205, 202, 200, 197, 195, 193, 191, 188, 186, 184, 182, 180, 178, 176, 174, 172,
    171, 169, 167, 165, 164, 162, 161, 159, 158, 156, 155, 153, 152, 150, 149, 148,
    146, 145, 144, 142, 141, 140, 139, 138, 137, 135, 134, 133, 132, 131, 130, 129,
    128, 254, 252, 250, 248, 246, 245, 243, 241, 239, 237, 236, 234, 232, 231, 229,
    228, 226, 224, 223, 221, 220, 218, 217, 216, 214, 213, 211, 210, 209, 207, 206,
    205, 204, 202, 201, 200, 199, 197, 196, 195, 194, 193, 192, 191, 189, 188, 187,
    186, 185, 184, 183, 182, 181, 180, 179, 178, 177, 176, 175, 174, 173, 172, 172,
    171, 170, 169, 168, 167, 166, 165, 165, 164, 163, 162, 161, 161, 160, 159, 158,
    158, 157, 156, 155, 155, 154, 153, 152, 152, 151, 150, 150, 149, 148, 148, 147,
    146, 146, 145, 144, 144, 143, 142, 142, 141, 141, 140, 139, 139, 138, 138, 137,
    137, 136, 135, 135, 134, 134, 133, 133, 132, 132, 131, 131, 130, 130, 129, 129
};

static const int LDC_div256_8bit_base[256] = {
    0, 0, 0, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3,
    3, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    5, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7
};

void ldc_split_init(ldc_split_handle *aptldc_split_handle, void *aptldc_data)
{
    eptz_data *data = aptldc_data;
    mi_eptz_para *para = &data->para;

    aptldc_split_handle->ldc_mode = para->tconfig_para.ldc_mode;
    aptldc_split_handle->var.connect_type = data->para.tconfig_para.connect_type;
    aptldc_split_handle->var.bboxH_max = data->para.tconfig_para.bboxH_max;
    aptldc_split_handle->var.tileH_max = data->para.tconfig_para.tileH_max;
    aptldc_split_handle->var.TABLE_WIDTH = data->out_table.ulwidth;
    aptldc_split_handle->var.TABLE_HEIGHT = data->out_table.ulheight;
    aptldc_split_handle->var.TABLE_WIDTH_SUBSAMPLE = data->out_tile.out_width_tile;
    aptldc_split_handle->var.TABLE_HEIGHT_SUBSAMPLE = data->out_tile.out_height_tile;
    aptldc_split_handle->var.OUT_IMG_ALIGN_X = 16;
    aptldc_split_handle->var.OUT_IMG_ALIGN_Y = 2;
    aptldc_split_handle->var.TILE_WIDTH = 128;
    aptldc_split_handle->var.TILE_HEIGHT = 128;
    aptldc_split_handle->var.X_SHIFTTABLEORI_LEN = 42;
    aptldc_split_handle->var.Y_SHIFTTABLEORI_LEN = 32;
    aptldc_split_handle->var.STEPMODNUM = data->out_tile.tile_size;
    aptldc_split_handle->var.STEPMODNUM_H = data->out_tile.tile_size_h;
    aptldc_split_handle->var.xOutCropStart = 0;
    aptldc_split_handle->var.yOutCropStart = 0;
    aptldc_split_handle->var.reg_fb_mode = para->tconfig_para.hw_mode;
    if (!aptldc_split_handle->var.reg_fb_mode)
    {
        aptldc_split_handle->var.HW_LIMIT_WIDTH = 2048;
        aptldc_split_handle->var.reg_in_buf_deep = 16;
    }
    else if (aptldc_split_handle->var.reg_fb_mode == 1)
    {
        aptldc_split_handle->var.HW_LIMIT_WIDTH = 1024;
        aptldc_split_handle->var.reg_in_buf_deep = 32;
    }
    else if (aptldc_split_handle->var.reg_fb_mode == 2)
    {
        aptldc_split_handle->var.HW_LIMIT_WIDTH = 512;
        aptldc_split_handle->var.reg_in_buf_deep = 64;
    }
    else if (aptldc_split_handle->var.reg_fb_mode == 3)
    {
        aptldc_split_handle->var.HW_LIMIT_WIDTH = 256;
        aptldc_split_handle->var.reg_in_buf_deep = 128;
    }
    else if (aptldc_split_handle->var.reg_fb_mode == 4)
    {
        aptldc_split_handle->var.HW_LIMIT_WIDTH = 128;
        aptldc_split_handle->var.reg_in_buf_deep = 256;
    }
    else
    {
        aptldc_split_handle->var.reg_fb_mode = 3;
        aptldc_split_handle->var.HW_LIMIT_WIDTH = 256;
        aptldc_split_handle->var.reg_in_buf_deep = 128;
    }
    if (!para->tconfig_para.xBaseBits && !para->tconfig_para.yBaseBits)
    {
        aptldc_split_handle->var.DeltaX_base = 4;
        aptldc_split_handle->var.DeltaY_base = 4;
    }
    else
    {
        aptldc_split_handle->var.DeltaX_base = para->tconfig_para.xBaseBits;
        aptldc_split_handle->var.DeltaY_base = para->tconfig_para.yBaseBits;
    }
    aptldc_split_handle->var.Extent_Pixel = 2;
    aptldc_split_handle->var.IMAGE_FORMAT = 0;
    aptldc_split_handle->var.xscale = 1;
    aptldc_split_handle->var.yscale = 1;
    aptldc_split_handle->var.mask_en = data->para.tconfig_para.mask_en;
    aptldc_split_handle->var.delta_over = 0;
    aptldc_split_handle->var.ldc_outcrop_en = 1;
    aptldc_split_handle->var.OUT_LIMIT_WIDTH = 2048;
    aptldc_split_handle->src_img.srcimg_width = data->src_img.ulwidth;
    aptldc_split_handle->src_img.srcimg_height = data->src_img.ulheight;
    aptldc_split_handle->tile_num = 650;
    if (para->rotate <= 22)
    {
        aptldc_split_handle->tile_vertical_section_num = 1;
    }
    else if (para->rotate <= 35)
    {
        aptldc_split_handle->tile_vertical_section_num = 2;
    }
    else if (para->rotate <= 145)
    {
        aptldc_split_handle->tile_vertical_section_num = 3;
    }
    else if (para->rotate <= 158)
    {
        aptldc_split_handle->tile_vertical_section_num = 2;
    }
    else if (para->rotate <= 202)
    {
        aptldc_split_handle->tile_vertical_section_num = 1;
    }
    else if (para->rotate <= 215)
    {
        aptldc_split_handle->tile_vertical_section_num = 2;
    }
    else if (para->rotate <= 325)
    {
        aptldc_split_handle->tile_vertical_section_num = 3;
    }
    else if (para->rotate <= 338)
    {
        aptldc_split_handle->tile_vertical_section_num = 2;
    }
    else
    {
        aptldc_split_handle->tile_vertical_section_num = 1;
    }
    aptldc_split_handle->tile_vertical_section_num += para->tconfig_para.VerticalNum;
    aptldc_split_handle->var.split_mode = para->tconfig_para.split_mode;
}

void ldc_split_coordination_align(ldc_split_handle *aptldc_split_data, Q15 *x_min_Q15, Q15 *x_max_Q15, Q15 *y_min_Q15, Q15 *y_max_Q15, ldc_split_mxy *mxy)
{
    int extent_Pixel = aptldc_split_data->var.Extent_Pixel;
    int extent_Pixel_diff;
    int x_min_i;
    int x_max_i;
    int x_min_i_diff;
    int y_min_i;
    int y_max_i;
    int y_min_i_diff;

    extent_Pixel_diff = aptldc_split_data->var.Extent_Pixel - 1;
    if (x_min_Q15 && x_max_Q15)
    {
        x_min_i = Q15toInt(*x_min_Q15);
        x_max_i = Q15toInt(*x_max_Q15);
        x_min_i_diff = x_min_i - extent_Pixel_diff;
        mxy->x_min = x_min_i_diff & -16;
        mxy->x_max = x_max_i + extent_Pixel;
        if (mxy->x_min < 0)
        {
            mxy->x_min = 0;
        }
        else if (mxy->x_min > aptldc_split_data->src_img.srcimg_width)
        {
            mxy->x_min = aptldc_split_data->src_img.srcimg_width;
        }
        if (mxy->x_max < 0)
        {
            mxy->x_max = 0;
        }
        else if (mxy->x_max > aptldc_split_data->src_img.srcimg_width)
        {
            mxy->x_max = aptldc_split_data->src_img.srcimg_width;
        }
    }
    if (y_min_Q15 && y_max_Q15)
    {
        y_min_i = Q15toInt(*y_min_Q15);
        y_max_i = Q15toInt(*y_max_Q15);
        y_min_i_diff = y_min_i - extent_Pixel_diff - 3;
        mxy->y_min = y_min_i_diff & -2;
        mxy->y_max = y_max_i + extent_Pixel;
        if (mxy->y_min < 0)
        {
            mxy->y_min = 0;
        }
        else if (mxy->y_min > aptldc_split_data->src_img.srcimg_height)
        {
            mxy->y_min = aptldc_split_data->src_img.srcimg_height;
        }
        if (mxy->y_max < 0)
        {
            mxy->y_max = 0;
            return;
        }
        if (mxy->y_max > aptldc_split_data->src_img.srcimg_height)
        {
            mxy->y_max = aptldc_split_data->src_img.srcimg_height;
        }
    }
}

void ldc_split_scope_protect(ldc_split_handle *aptldc_split_data, ldc_split_mxy *mxy, int *raw_x_len, int *raw_y_len)
{
    int x_max_diff;
    int x_min;
    int y_max_diff;
    int y_min;
    int x_max;
    int srcimg_width_sum;
    int y_max;
    int srcimg_height_sum;

    if (raw_x_len)
    {
        x_max_diff = *raw_x_len;
        x_min = mxy->x_min;
        x_max = mxy->x_max;
        srcimg_width_sum = (aptldc_split_data->src_img.srcimg_width + 15) & -16;
        if (x_min < 0)
        {
            x_min = 0;
            x_max_diff = x_max - x_min + 1;
            *raw_x_len = (x_max_diff + 15) & -16;
            mxy->x_min = x_min;
        }
        if (srcimg_width_sum < x_min + x_max_diff)
        {
            x_max_diff = srcimg_width_sum - x_min;
            *raw_x_len = x_max_diff & -16;
        }
    }
    if (raw_y_len)
    {
        y_max_diff = *raw_y_len;
        y_min = mxy->y_min;
        y_max = mxy->y_max;
        srcimg_height_sum = (aptldc_split_data->src_img.srcimg_height + 1) & -2;
        if (y_min < 0)
        {
            y_min = 0;
            y_max_diff = y_max - y_min + 1;
            *raw_y_len = (y_max_diff + 1) & -2;
            mxy->y_min = y_min;
        }
        if (srcimg_height_sum < y_min + y_max_diff)
        {
            y_max_diff = srcimg_height_sum - y_min;
            *raw_y_len = y_max_diff & -2;
        }
    }
}

static int find_horizontal_curve_pole_every(curve_find *aptfind)
{
    int col = aptfind->col;
    Q15 *map_sum;
    int v36;
    int width = aptfind->width;
    Q15 v12;
    int dir;
    int v20;
    int i;

    map_sum = aptfind->map + col;
    v12 = 0;
    v36 = 0;
    dir = aptfind->dir;
    v12 = *map_sum;
    v20 = aptfind->h.num;
    i = 0;
    if (col + width < aptfind->end)
    {
        width++;
    }
    for (i = 1; i < width; i++)
    {
        v36 = map_sum[i] - v12;
        if (!dir)
        {
            dir = v36;
        }
        v12 = map_sum[i];
        if (dir < 0 && v36 > 0)
        {
            if (v20 > 5)
            {
                return -1;
            }
            aptfind->h.pos[v20++] = i + col - 1;
            dir = v36;
        }
        else if (dir > 0 && v36 < 0)
        {
            if (v20 > 5)
            {
                return -1;
            }
            aptfind->h.pos[v20++] = i + col - 1;
            dir = v36;
        }
    }
    aptfind->h.num = v20;
    aptfind->dir = dir;
    return 0;
}

static int find_horizontal_curve_pole(curve_find *aptfind)
{
    int width_ratio_;
    int i;
    int col = aptfind->col;
    int width = aptfind->width;
    int width_ratio;
    Q15 *map_sum;

    width_ratio = width / 8;
    map_sum = aptfind->map + col;
    width_ratio_ = 0;
    int point[9] = {0};
    int diff[8] = {0};
    i = 0;
    if (width <= 16)
    {
        return find_horizontal_curve_pole_every(aptfind);
    }
    width_ratio_ = width_ratio;
    point[0] = *map_sum;
    for (i = 0; i <= 6; i++)
    {
        point[i + 1] = map_sum[width_ratio_];
        diff[i] = point[i + 1] - point[i];
        width_ratio_ += width_ratio;
    }
    point[i + 1] = map_sum[width - 1];
    diff[i] = point[i + 1] - point[i];
    if (!memcmp(diff, &diff[4], 8))
    {
        return 0;
    }
    for (i = 0; i <= 6; i++)
    {
        if (!aptfind->dir)
        {
            if (!diff[i])
            {
                continue;
            }
            aptfind->dir = diff[i];
        }
        if ((aptfind->dir > 0 && diff[i + 1] < 0) || (aptfind->dir < 0 && diff[i + 1] > 0))
        {
            aptfind->col = i * width_ratio + col;
            aptfind->width = width_ratio * 2;
            if (find_horizontal_curve_pole(aptfind) < 0)
            {
                return -1;
            }
            aptfind->dir = 0;
            i++;
        }
    }
    if (!aptfind->h.num)
    {
        aptfind->col = width_ratio * 7 + col;
        aptfind->width = width - width_ratio * 7;
        aptfind->dir = diff[7];
        if (find_horizontal_curve_pole(aptfind) < 0)
        {
            return -1;
        }
        aptfind->col = col;
        aptfind->width = width_ratio;
        aptfind->dir = diff[0];
        if (find_horizontal_curve_pole(aptfind) < 0)
        {
            return -1;
        }
    }
    return 0;
}

static int find_vertical_curve_pole_every(curve_find *aptfind)
{
    int row = aptfind->row;
    int width = aptfind->width;
    Q15 *map_sum;
    int v44;
    int height = aptfind->height;
    Q15 v12;
    int width_;
    int v20;
    int dir;
    int i;

    map_sum = aptfind->map + row * width;
    v12 = 0;
    width_ = 0;
    v44 = 0;
    v20 = aptfind->v.num;
    dir = aptfind->dir;
    v12 = map_sum[width_];
    width_ += width;
    i = 0;
    if (row + height < aptfind->end)
    {
        height++;
    }
    for (i = 1; i < height; i++)
    {
        v44 = map_sum[width_] - v12;
        if (!dir)
        {
            dir = v44;
        }
        v12 = map_sum[width_];
        if (dir < 0 && v44 > 0)
        {
            if (v20 > 2)
            {
                return -1;
            }
            aptfind->v.pos[v20++] = i + row - 1;
            dir = v44;
        }
        else if (dir > 0 && v44 < 0)
        {
            if (v20 > 2)
            {
                return -1;
            }
            aptfind->v.pos[v20++] = i + row - 1;
            dir = v44;
        }
        width_ += width;
    }
    aptfind->v.num = v20;
    aptfind->dir = dir;
    return 0;
}

static int find_vertical_curve_pole(curve_find *aptfind)
{
    int height_ratio_;
    int i;
    int row = aptfind->row;
    int width = aptfind->width;
    int height = aptfind->height;
    Q15 *map_sum;
    int height_ratio;

    map_sum = aptfind->map + row * width;
    height_ratio = height / 8;
    int point[9] = {0};
    int diff[8] = {0};
    height_ratio_ = 0;
    i = 0;
    if (height <= 16)
    {
        return find_vertical_curve_pole_every(aptfind);
    }
    point[0] = *map_sum;
    i = 0;
    height_ratio_ = height_ratio;
    while (i <= 6)
    {
        point[i + 1] = map_sum[height_ratio_ * width];
        diff[i] = point[i + 1] - point[i];
        height_ratio_ += height_ratio;
        i++;
    }
    point[i + 1] = map_sum[(height - 1) * width];
    diff[i] = point[i + 1] - point[i];
    if (!memcmp(diff, &diff[4], 8))
    {
        return 0;
    }
    for (i = 0; i <= 6; i++)
    {
        if (!aptfind->dir)
        {
            if (!diff[i])
            {
                continue;
            }
            aptfind->dir = diff[i];
        }
        if ((aptfind->dir > 0 && diff[i + 1] < 0) || (aptfind->dir < 0 && diff[i + 1] > 0))
        {
            aptfind->row = i * height_ratio + row;
            aptfind->height = height_ratio * 2;
            if (find_vertical_curve_pole(aptfind) < 0)
            {
                return -1;
            }
            aptfind->dir = 0;
            i++;
        }
    }
    if (!aptfind->v.num)
    {
        aptfind->dir = diff[7];
        aptfind->row = height_ratio * 7 + row;
        aptfind->height = height - height_ratio * 7;
        if (find_vertical_curve_pole(aptfind) < 0)
        {
            return -1;
        }
        aptfind->dir = diff[0];
        aptfind->row = row;
        aptfind->height = height_ratio;
        if (find_vertical_curve_pole(aptfind) < 0)
        {
            return -1;
        }
    }
    return 0;
}

static void find_horizonal_curve_info(ldc_split_handle *aptldc_split_data, Q15 *disp_map_Q15, int row)
{
    int v20;
    ldc_split_curve *curve = &aptldc_split_data->var.curve;

    curve_find find = {0};
    v20 = aptldc_split_data->var.TABLE_WIDTH_SUBSAMPLE;
    find.col = 0;
    find.row = row;
    find.map = disp_map_Q15 + find.row * v20;
    find.width = v20 - find.col;
    find.end = find.width;
    if (find_horizontal_curve_pole(&find) < 0)
    {
        if (DEB_MSG_LEVL & 32)
        {
            printf("\nhcurve[%d] pole cant search\n", row);
        }
        curve->phcurve[row].state = -1;
        return;
    }
    curve->phcurve[row] = find.h;
    curve->phcurve[row].state = 1;
}

static void find_vertical_curve_info(ldc_split_handle *aptldc_split_data, Q15 *disp_map_Q15, int col)
{
    Q15 *disp_map_Q15_sum = NULL;
    ldc_split_curve *curve = &aptldc_split_data->var.curve;
    int v24 = aptldc_split_data->var.TABLE_WIDTH_SUBSAMPLE;
    int v28 = aptldc_split_data->var.TABLE_HEIGHT_SUBSAMPLE;
    curve_find find;

    memset(&find, 0, 52);
    find.col = col;
    find.row = 0;
    disp_map_Q15_sum = disp_map_Q15 + find.col;
    find.map = disp_map_Q15_sum;
    find.width = v24;
    find.height = v28 - find.row;
    find.end = find.height;
    if (find_vertical_curve_pole(&find) < 0)
    {
        if (DEB_MSG_LEVL & 32)
        {
            printf("\nvcurve[%d] pole cant search\n", col);
        }
        curve->pvcurve[col].state = -1;
        return;
    }
    curve->pvcurve[col] = find.v;
    curve->pvcurve[col].state = 1;
}

static void get_horizontal_line_ymost(line_most *aptline)
{
    Q15 v8;
    Q15 v12;
    int i;
    int j;
    int pos = 0;
    short line = aptline->line;
    short start = aptline->start;
    short end = aptline->end;
    ldc_split_handle *ldc_data = aptline->ldc_data;
    Q15 *map_sum;
    hcurve_pole *phcurve_sum;

    map_sum = aptline->map + line * ldc_data->var.TABLE_WIDTH_SUBSAMPLE;
    v8 = map_sum[start];
    v12 = map_sum[end];
    if (v8 > v12)
    {
        v8 = v12;
        v12 = map_sum[start];
    }
    phcurve_sum = ldc_data->var.curve.phcurve + line;
    if (!phcurve_sum->state)
    {
        find_horizonal_curve_info(aptline->ldc_data, aptline->map, line);
    }
    if (phcurve_sum->state == 1)
    {
        for (j = 0; j < phcurve_sum->num; j++)
        {
            pos = phcurve_sum->pos[j];
            if (pos >= end)
            {
                break;
            }
            if (pos > start && pos < end)
            {
                v8 = v8 < map_sum[pos] ? v8 : map_sum[pos];
                v12 = v12 >= map_sum[pos] ? v12 : map_sum[pos];
            }
        }
    }
    else if (phcurve_sum->state == 255)
    {
        for (i = start + 1; i < end; i++)
        {
            v8 = v8 < map_sum[i] ? v8 : map_sum[i];
            v12 = v12 >= map_sum[i] ? v12 : map_sum[i];
        }
    }
    *aptline->min = v8;
    *aptline->max = v12;
}

static void get_vertical_line_xmost(line_most *aptline)
{
    Q15 v8;
    Q15 v12;
    int start_sum;
    int start_sum_mul;
    int i;
    ldc_split_handle *ldc_data = aptline->ldc_data;
    int line = aptline->line;
    int start = aptline->start;
    int end = aptline->end;
    int v44 = ldc_data->var.TABLE_WIDTH_SUBSAMPLE;
    int start_mul;
    int end_mul;
    Q15 *map_sum;
    vcurve_pole *pvcurve_sum;
    int pos;
    int pos_mul;

    start_mul = start * v44;
    end_mul = end * v44;
    map_sum = aptline->map + line;
    v8 = map_sum[start_mul];
    v12 = map_sum[end_mul];
    if (v8 > v12)
    {
        v8 = v12;
        v12 = map_sum[start_mul];
    }
    pvcurve_sum = ldc_data->var.curve.pvcurve + line;
    if (!pvcurve_sum->state)
    {
        find_vertical_curve_info(aptline->ldc_data, aptline->map, line);
    }
    if (pvcurve_sum->state == 1)
    {
        pos = 0;
        for (i = 0; i < pvcurve_sum->num; i++)
        {
            pos = pvcurve_sum->pos[i];
            if (pos >= end)
            {
                break;
            }
            if (start < pos && end > pos)
            {
                pos_mul = pos * v44;
                v8 = v8 < map_sum[pos_mul] ? v8 : map_sum[pos_mul];
                v12 = v12 >= map_sum[pos_mul] ? v12 : map_sum[pos_mul];
            }
        }
    }
    else if (pvcurve_sum->state == 255)
    {
        start_sum = start + 1;
        start_sum_mul = start_sum * v44;
        while (start_sum < end)
        {
            v8 = v8 < map_sum[start_sum_mul] ? v8 : map_sum[start_sum_mul];
            v12 = v12 >= map_sum[start_sum_mul] ? v12 : map_sum[start_sum_mul];
            start_sum_mul += v44;
            start_sum++;
        }
    }
    *aptline->min = v8;
    *aptline->max = v12;
}

split_point PointDel(split_point a, split_point b)
{
    split_point ret;

    ret.x = a.x - b.x;
    ret.y = a.y - b.y;
    return ret;
}

int PointMul(split_point a, split_point b)
{
    return (a.x * b.y - a.y * b.x) >> 4;
}

int LineInter(split_line a, split_line b)
{
    if (EPTZ_MAX(a.p1.x, a.p0.x) >= EPTZ_MIN(b.p1.x, b.p0.x) && EPTZ_MAX(b.p1.x, b.p0.x) >= EPTZ_MIN(a.p1.x, a.p0.x)
        && EPTZ_MAX(a.p1.y, a.p0.y) >= EPTZ_MIN(b.p1.y, b.p0.y) && EPTZ_MAX(b.p1.y, b.p0.y) >= EPTZ_MIN(a.p1.y, a.p0.y)
        && PointMul(PointDel(b.p1, b.p0), PointDel(a.p0, b.p0)) * PointMul(PointDel(b.p1, b.p0), PointDel(a.p1, b.p0)) <= 0
        && PointMul(PointDel(a.p1, a.p0), PointDel(b.p0, a.p0)) * PointMul(PointDel(a.p1, a.p0), PointDel(b.p1, a.p0)) <= 0)
    {
        return 1;
    }
    return 0;
}

int LineNotInter(split_line a, split_line b)
{
    if (EPTZ_MAX(a.p1.x, a.p0.x) >= EPTZ_MIN(b.p1.x, b.p0.x) && EPTZ_MAX(b.p1.x, b.p0.x) >= EPTZ_MIN(a.p1.x, a.p0.x)
        && EPTZ_MAX(a.p1.y, a.p0.y) >= EPTZ_MIN(b.p1.y, b.p0.y) && EPTZ_MAX(b.p1.y, b.p0.y) >= EPTZ_MIN(a.p1.y, a.p0.y)
        && PointMul(PointDel(b.p1, b.p0), PointDel(a.p0, b.p0)) * PointMul(PointDel(b.p1, b.p0), PointDel(a.p1, b.p0)) <= 0
        && PointMul(PointDel(a.p1, a.p0), PointDel(b.p0, a.p0)) * PointMul(PointDel(a.p1, a.p0), PointDel(b.p1, a.p0)) <= 0)
    {
        return 0;
    }
    return 1;
}

int LineSameDirect(split_line a, split_line b)
{
    split_point da = PointDel(a.p0, a.p1);
    split_point db = PointDel(b.p0, b.p1);

    if (da.x * da.y * (db.x * db.y) < 0)
    {
        return 0;
    }
    return 1;
}

int LineDiffDirect(split_line a, split_line b)
{
    split_point da = PointDel(a.p0, a.p1);
    split_point db = PointDel(b.p0, b.p1);

    if (da.x * da.y * (db.x * db.y) < 0)
    {
        return 1;
    }
    return 0;
}

int ldc_split_inv_y_direction_check(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, int almapy_width, ldc_split_tile_out *aptile)
{
    int j = 0;
    int v32 = 0;
    int v36 = 0;
    int mapy_width = 0;
    int v12 = 0;
    unsigned char ret = 0;
    int v20;
    int i;
    int v28;
    ldc_split_handle *split_data = aptldc_split_data;
    eptz_data *data;
    int v52;
    int y0_2;
    int w_diff;
    int h_diff;
    Q15 *disp_mapy_Q15_sum;
    Q15 *disp_mapx_Q15_sum;
    int v76;
    int w_diff_mul;
    int h_diff_mul;
    int v88;
    int v92;
    int v96;
    int v100;
    int v104;
    int v108;
    int v112;
    int v116;
    int v120;
    int v124;
    int v128;
    int j_ratio;
    int j_ratio_sum;
    int i_ratio;
    int i_ratio_sum;
    int v148;
    int v152;
    int v156;
    int v160;
    int v164;
    int v168;
    int v172;
    int v176;
    int v180;
    int v184;
    int v188;
    int j_mul;
    int i_mul;
    int j_mul_mul;
    int j_mul_mul2;
    int i_mul_mul;
    int v212;
    int j_mul_mul_mul;
    int j_mul_mul2_mul;
    int i_mul_mul_mul;
    int v228;
    int v232;
    split_line a;
    split_line b;

    data = container_of(split_data, eptz_data, ldc_splitData);
    mapy_width = almapy_width;
    v52 = aptile->x0;
    y0_2 = aptile->y0;
    w_diff = aptile->w - 1;
    h_diff = aptile->h - 1;
    if (w_diff)
    {
        disp_mapy_Q15_sum = disp_mapy_Q15 + (y0_2 * mapy_width + v52);
        disp_mapx_Q15_sum = disp_mapx_Q15 + (y0_2 * mapy_width + v52);
        v76 = split_data->var.STEPMODNUM;
        w_diff_mul = w_diff * v76;
        h_diff_mul = h_diff * v76;
        w_diff_mul = ((unsigned int)data->dst_img.ulwidth < v52 * v76 + w_diff_mul ? data->dst_img.ulwidth : v52 * v76 + w_diff_mul) - v52 * v76;
        h_diff_mul = ((unsigned int)data->dst_img.ulheight < y0_2 * v76 + h_diff_mul ? data->dst_img.ulheight : y0_2 * v76 + h_diff_mul) - y0_2 * v76;
        v88 = 0;
        v92 = 2047;
        v96 = -4096;
        v100 = 4095;
        v104 = 0;
        v108 = 65535;
        v112 = LDC_div256_8bit[v76];
        v116 = LDC_div256_8bit[v76];
        v120 = LDC_div256_8bit_base[v76];
        v124 = LDC_div256_8bit_base[v76];
        v128 = 0;
        v20 = 0;
        for (i = 0; i < h_diff_mul; i++)
        {
            v28 = 2147483647;
            if (!(i % v76) || i == h_diff_mul - 1)
            {
                v20 = 1;
            }
            if (!v20 || !(i % v76) || i == h_diff_mul - 1)
            {
                for (j = 0; j < w_diff_mul; j++)
                {
                    if (!(j % v76) || j == w_diff_mul - 1)
                    {
                        j_ratio = j / v76;
                        j_ratio_sum = j_ratio + 1;
                        i_ratio = i / v76;
                        i_ratio_sum = i_ratio + 1;
                        v148 = disp_mapy_Q15_sum[i_ratio * mapy_width + j_ratio] >> 11;
                        v152 = disp_mapy_Q15_sum[i_ratio * mapy_width + j_ratio_sum] >> 11;
                        v156 = disp_mapy_Q15_sum[i_ratio_sum * mapy_width + j_ratio] >> 11;
                        v160 = disp_mapy_Q15_sum[i_ratio_sum * mapy_width + j_ratio_sum] >> 11;
                        v164 = disp_mapx_Q15_sum[i_ratio * mapy_width + j_ratio] >> 11;
                        v168 = disp_mapx_Q15_sum[i_ratio * mapy_width + j_ratio_sum] >> 11;
                        v172 = disp_mapx_Q15_sum[i_ratio_sum * mapy_width + j_ratio] >> 11;
                        v176 = disp_mapx_Q15_sum[i_ratio_sum * mapy_width + j_ratio_sum] >> 11;
                        a.p0.x = v164;
                        a.p0.y = v148;
                        a.p1.x = v168;
                        a.p1.y = v152;
                        b.p0.x = v172;
                        b.p0.y = v156;
                        b.p1.x = v176;
                        b.p1.y = v160;
                        v128 = 1 - (LineInter(a, b) && LineDiffDirect(a, b) && EPTZ_MIN(v152, v148) <= EPTZ_MIN(v160, v156) && ((v148 < v152 && v156 > v160) || (v148 > v152 && v156 < v160)));
                        v20 = v128 & v20;
                        v180 = v96 >= (v152 - v148 < v100 ? v152 - v148 : v100) ? v96 : v152 - v148 < v100 ? v152 - v148 : v100;
                        v184 = v96 >= (v156 - v148 < v100 ? v156 - v148 : v100) ? v96 : v156 - v148 < v100 ? v156 - v148 : v100;
                        v188 = v96 >= (v160 - v148 < v100 ? v160 - v148 : v100) ? v96 : v160 - v148 < v100 ? v160 - v148 : v100;
                        j_mul = j * 64 - j_ratio * v76 * 64;
                        i_mul = i * 64 - i_ratio * v76 * 64;
                        j_mul_mul = j_mul * i_mul;
                        j_mul_mul2 = j_mul * (v76 * 64 - i_mul);
                        i_mul_mul = i_mul * (v76 * 64 - j_mul);
                        v212 = (v76 * 64 - j_mul) * (v76 * 64 - i_mul);
                        j_mul_mul = j_mul_mul >> 12;
                        j_mul_mul2 = j_mul_mul2 >> 12;
                        i_mul_mul = i_mul_mul >> 12;
                        v212 = v212 >> 12;
                        j_mul_mul = v104 >= (v108 < j_mul_mul ? v108 : j_mul_mul) ? v104 : v108 < j_mul_mul ? v108 : j_mul_mul;
                        j_mul_mul2 = v104 >= (v108 < j_mul_mul2 ? v108 : j_mul_mul2) ? v104 : v108 < j_mul_mul2 ? v108 : j_mul_mul2;
                        i_mul_mul = v104 >= (v108 < i_mul_mul ? v108 : i_mul_mul) ? v104 : v108 < i_mul_mul ? v108 : i_mul_mul;
                        j_mul_mul_mul = j_mul_mul * v112 * v116 >> v120 + v124 + 6;
                        j_mul_mul2_mul = j_mul_mul2 * v112 * v116 >> v120 + v124 + 6;
                        i_mul_mul_mul = i_mul_mul * v112 * v116 >> v120 + v124 + 6;
                        j_mul_mul_mul = v88 >= (v92 < j_mul_mul_mul ? v92 : j_mul_mul_mul) ? v88 : v92 < j_mul_mul_mul ? v92 : j_mul_mul_mul;
                        j_mul_mul2_mul = v88 >= (v92 < j_mul_mul2_mul ? v92 : j_mul_mul2_mul) ? v88 : v92 < j_mul_mul2_mul ? v92 : j_mul_mul2_mul;
                        i_mul_mul_mul = v88 >= (v92 < i_mul_mul_mul ? v92 : i_mul_mul_mul) ? v88 : v92 < i_mul_mul_mul ? v92 : i_mul_mul_mul;
                        v228 = v180 * j_mul_mul2_mul + v184 * i_mul_mul_mul + v188 * j_mul_mul_mul;
                        v232 = v148 * 64 + (v228 + 8 >> 4);
                        v28 = v28 < v232 ? v28 : v232;
                    }
                }
                if (!i)
                {
                    v12 = v28;
                }
                else
                {
                    v32 = v12;
                    v36 = v28;
                    if (v36 - v32 < 0)
                    {
                        ret = 1;
                    }
                    v12 = v28;
                }
            }
        }
    }
    return ret;
}

void MaskTable_init(mask_table *aptmask)
{
    int i;

    for (i = 0; i <= 127; i++)
    {
        aptmask[i].start = 2147483647;
        aptmask[i].end = 0;
        aptmask[i].len = 0;
    }
}

void MaskTable_cal(int x, int y, int w, int h, mask_table *aptmask)
{
    int w2 = w;
    int h2 = h;
    int x_sum = 0;
    int x_sum_sum = 0;
    int y_sum = 0;
    int i;
    int j;

    for (i = -1; i <= 2; i++)
    {
        y_sum = y + i;
        if (y_sum < 0)
        {
            y_sum = 0;
        }
        else if (h2 <= y_sum)
        {
            y_sum = h2 - 1;
        }
        y_sum = y_sum / 32;
        for (j = -1; j <= 2; j++)
        {
            x_sum = x + j;
            if (x_sum < 0)
            {
                x_sum = 0;
            }
            else if (w2 <= x_sum)
            {
                x_sum = w2 - 1;
            }
            x_sum_sum = (x_sum + 63) / 64 * 2;
            x_sum = x_sum / 64 * 2;
            if (x_sum < aptmask[y_sum].start)
            {
                aptmask[y_sum].start = x_sum;
            }
            if (x_sum_sum > aptmask[y_sum].end)
            {
                aptmask[y_sum].end = x_sum_sum;
            }
        }
    }
}

void MaskTable_dump(int w, int h, mask_table *aptmask)
{
    int i;
    int w_sum;

    w_sum = (w + 31) / 32;
    for (i = 0; i <= 127; i++)
    {
        if (!aptmask[i].end)
        {
            aptmask[i].start = 0;
            aptmask[i].len = 0;
        }
        else
        {
            aptmask[i].len = aptmask[i].end - aptmask[i].start + 2;
            if (aptmask[i].len < 0)
            {
                aptmask[i].len = 0;
            }
            else if (w_sum < aptmask[i].start + aptmask[i].len)
            {
                aptmask[i].len = w_sum - aptmask[i].start;
            }
        }
    }
}

void ldc_split_bounding_box(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile_out *aptile, ldc_split_bb *bb)
{
    int j;
    int i;
    int v16 = 0;
    int raw_x_len = 0;
    int raw_y_len = 0;
    ldc_split_mxy mxy;
    int v20 = 0;
    int v24 = 0;
    int v28 = 0;
    int v32 = 0;
    int y0_2 = 0;
    int y1_2 = 0;
    int srcimg_width = 0;
    int srcimg_height = 0;
    ldc_split_handle *split_data = aptldc_split_data;
    Q15 srcimg_width_Q15;
    Q15 srcimg_height_Q15;
    Q15 *disp_mapx_Q15_sum;
    Q15 *disp_mapy_Q15_sum;
    Q15 value;
    Q15 value2;
    Q15 x_max_Q15;
    Q15 x_min_Q15;
    Q15 y_max_Q15;
    Q15 y_min_Q15;

    v16 = split_data->var.TABLE_WIDTH_SUBSAMPLE;
    srcimg_width = split_data->src_img.srcimg_width;
    srcimg_height = split_data->src_img.srcimg_height;
    srcimg_width = (srcimg_width + 15) & -16;
    srcimg_height = (srcimg_height + 1) & -2;
    srcimg_width_Q15 = IntoQ15(srcimg_width);
    srcimg_height_Q15 = IntoQ15(srcimg_height);
    v20 = 16;
    v24 = 6;
    v28 = aptile->x0;
    v32 = aptile->x1;
    y0_2 = aptile->y0;
    y1_2 = aptile->y1;
    x_max_Q15 = 0;
    y_max_Q15 = 0;
    x_min_Q15 = 2147483647;
    y_min_Q15 = 2147483647;
    for (i = y0_2; i <= y1_2; i++)
    {
        disp_mapx_Q15_sum = disp_mapx_Q15 + i * v16;
        disp_mapy_Q15_sum = disp_mapy_Q15 + i * v16;
        for (j = v28; j <= v32; j++)
        {
            value = disp_mapx_Q15_sum[j];
            value2 = disp_mapy_Q15_sum[j];
            value = clip_int(value, 0, srcimg_width_Q15 - 1);
            value2 = clip_int(value2, 0, srcimg_height_Q15 - 1);
            if (value >= 0 && value < srcimg_width_Q15 && value2 >= 0 && value2 < srcimg_height_Q15)
            {
                x_max_Q15 = x_max_Q15 >= value ? x_max_Q15 : value;
                x_min_Q15 = x_min_Q15 < value ? x_min_Q15 : value;
                y_max_Q15 = y_max_Q15 >= value2 ? y_max_Q15 : value2;
                y_min_Q15 = y_min_Q15 < value2 ? y_min_Q15 : value2;
            }
        }
    }
    ldc_split_coordination_align(split_data, &x_min_Q15, &x_max_Q15, &y_min_Q15, &y_max_Q15, &mxy);
    raw_x_len = mxy.x_max - mxy.x_min + 1;
    raw_y_len = mxy.y_max - mxy.y_min + 1;
    raw_x_len = (raw_x_len + 15) & -16;
    raw_y_len = (raw_y_len + 1) & -2;
    ldc_split_scope_protect(split_data, &mxy, &raw_x_len, &raw_y_len);
    if ((!mxy.x_min && !mxy.x_max) || (!mxy.y_min && !mxy.y_max) || (srcimg_width == mxy.x_min && srcimg_width == mxy.x_max) || (srcimg_height == mxy.y_min && srcimg_height == mxy.y_max))
    {
        raw_x_len = v20;
        raw_y_len = v24;
    }
    else
    {
        raw_x_len = raw_x_len >= v20 ? raw_x_len : v20;
        raw_y_len = raw_y_len >= v24 ? raw_y_len : v24;
    }
    mxy.x_min = srcimg_width - v20 < mxy.x_min ? srcimg_width - v20 : mxy.x_min;
    mxy.y_min = srcimg_height - v24 < mxy.y_min ? srcimg_height - v24 : mxy.y_min;
    bb->x = mxy.x_min;
    bb->y = mxy.y_min;
    bb->w = raw_x_len;
    bb->h = raw_y_len;
    if (bb->h - mxy.y_max <= 0 && !bb->y)
    {
        bb->h += 2;
        if (bb->y + bb->h > split_data->src_img.srcimg_height)
        {
            bb->h = split_data->src_img.srcimg_height - bb->y;
        }
    }
}

void ldc_split_bounding_box_v1(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile_out *aptile, ldc_split_bb *bb)
{
    int i;
    int raw_x_len = 0;
    int raw_y_len = 0;
    ldc_split_mxy mxy;
    int v12 = 0;
    int v16 = 0;
    int v20 = 0;
    int v24 = 0;
    int y0_2 = 0;
    int y1_2 = 0;
    int srcimg_width = 0;
    int srcimg_height = 0;
    ldc_split_handle *split_data = aptldc_split_data;
    Q15 srcimg_width_Q15;
    Q15 srcimg_height_Q15;
    Q15 value;
    Q15 value2;
    Q15 value3;
    Q15 value4;
    int buf_72;
    int buf_76;

    srcimg_width = split_data->src_img.srcimg_width;
    srcimg_height = split_data->src_img.srcimg_height;
    srcimg_width_Q15 = IntoQ15(srcimg_width);
    srcimg_height_Q15 = IntoQ15(srcimg_height);
    v12 = 16;
    v16 = 6;
    v20 = aptile->x0;
    v24 = aptile->x1;
    y0_2 = aptile->y0;
    y1_2 = aptile->y1;
    value = 0;
    value3 = 0;
    value2 = 2147483647;
    value4 = 2147483647;
    line_most line = {0};
    line.map = disp_mapx_Q15;
    line.ldc_data = split_data;
    line.start = y0_2;
    line.end = y1_2;
    if ((unsigned int)(split_data->ldc_mode - 3) <= 7 && (167 >> split_data->ldc_mode - 3) & 1)
    {
        for (i = v20; i <= v24; i++)
        {
            line.line = i;
            line.min = &buf_76;
            line.max = &buf_72;
            get_vertical_line_xmost(&line);
            value2 = buf_76 < value2 ? buf_76 : value2;
            value = buf_72 >= value ? buf_72 : value;
        }
    }
    else
    {
        line.line = v20;
        line.min = &value2;
        line.max = &value;
        get_vertical_line_xmost(&line);
        line.line = v24;
        line.min = &buf_76;
        line.max = &buf_72;
        get_vertical_line_xmost(&line);
        value2 = buf_76 < value2 ? buf_76 : value2;
        value = buf_72 >= value ? buf_72 : value;
    }
    value = clip_int(value, 0, srcimg_width_Q15 - 1);
    value2 = clip_int(value2, 0, srcimg_width_Q15 - 1);
    line_most line2 = {0};
    line2.map = disp_mapy_Q15;
    line2.ldc_data = split_data;
    line2.start = v20;
    line2.end = v24;
    line2.line = y0_2;
    line2.min = &value4;
    line2.max = &value3;
    get_horizontal_line_ymost(&line2);
    line2.line = y1_2;
    line2.min = &buf_76;
    line2.max = &buf_72;
    get_horizontal_line_ymost(&line2);
    value4 = buf_76 < value4 ? buf_76 : value4;
    value3 = buf_72 >= value3 ? buf_72 : value3;
    value3 = clip_int(value3, 0, srcimg_height_Q15 - 1);
    value4 = clip_int(value4, 0, srcimg_height_Q15 - 1);
    ldc_split_coordination_align(split_data, &value2, &value, &value4, &value3, &mxy);
    raw_x_len = mxy.x_max - mxy.x_min + 1;
    raw_y_len = mxy.y_max - mxy.y_min + 1;
    raw_x_len = (raw_x_len + 15) & -16;
    raw_y_len = (raw_y_len + 1) & -2;
    ldc_split_scope_protect(split_data, &mxy, &raw_x_len, &raw_y_len);
    if (((!mxy.x_max || srcimg_width == mxy.x_max) && mxy.x_min == mxy.x_max) || ((!mxy.y_max || srcimg_height == mxy.y_max) && mxy.y_min == mxy.y_max))
    {
        raw_x_len = v12;
        raw_y_len = v16;
    }
    else
    {
        raw_x_len = raw_x_len >= v12 ? raw_x_len : v12;
        raw_y_len = raw_y_len >= v16 ? raw_y_len : v16;
    }
    mxy.x_min = srcimg_width - v12 < mxy.x_min ? srcimg_width - v12 : mxy.x_min;
    mxy.y_min = srcimg_height - v16 < mxy.y_min ? srcimg_height - v16 : mxy.y_min;
    bb->x = mxy.x_min;
    bb->y = mxy.y_min;
    bb->w = raw_x_len;
    bb->h = raw_y_len;
    if (bb->h - mxy.y_max <= 0 && !bb->y)
    {
        bb->h += 2;
        if (bb->y + bb->h > split_data->src_img.srcimg_height)
        {
            bb->h = split_data->src_img.srcimg_height - bb->y;
        }
    }
}

int ldc_split_yshift_rsc_mode(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile_out *aptile, ldc_split_bb *bb)
{
    int x[2];
    int y[3];
    int j;
    int i;
    int v16;
    int v24 = 0;
    ldc_split_handle *split_data;
    Q15 *disp_mapx_Q15_sum;
    Q15 *disp_mapy_Q15_sum;
    Q15 v40;
    Q15 v44;
    Q15 x_max_Q15;
    Q15 x_min_Q15;
    Q15 y_max_Q15;
    Q15 y_Q15;
    int raw_x_len = 0;
    int raw_y_len = 0;
    int ret = 0;

    ldc_split_mxy mxy = {0};
    split_data = aptldc_split_data;
    v24 = split_data->var.TABLE_WIDTH_SUBSAMPLE;
    y_Q15 = IntoQ15(bb->y);
    x[0] = aptile->x0;
    x[1] = aptile->x1;
    y[0] = aptile->y0;
    y[1] = aptile->y1 - 1;
    y[2] = aptile->y1;
    for (i = 0; (unsigned int)i <= 2; i++)
    {
        x_max_Q15 = 0;
        y_max_Q15 = 0;
        x_min_Q15 = 2147483647;
        v16 = 2147483647;
        disp_mapx_Q15_sum = disp_mapx_Q15 + y[i] * v24;
        disp_mapy_Q15_sum = disp_mapy_Q15 + y[i] * v24;
        for (j = 0; (unsigned int)j <= 1; j++)
        {
            v40 = disp_mapx_Q15_sum[x[j]];
            v44 = disp_mapy_Q15_sum[x[j]];
            x_max_Q15 = x_max_Q15 >= v40 ? x_max_Q15 : v40;
            x_min_Q15 = x_min_Q15 < v40 ? x_min_Q15 : v40;
            y_max_Q15 = y_max_Q15 >= v44 ? y_max_Q15 : v44;
            v16 = v16 < v44 ? v16 : v44;
        }
        ldc_split_coordination_align(split_data, &x_min_Q15, &x_max_Q15, &y_Q15, &y_max_Q15, &mxy);
        raw_x_len = mxy.x_max - mxy.x_min + 1;
        raw_y_len = mxy.y_max - mxy.y_min + 1;
        raw_x_len = (raw_x_len + 15) & -16;
        raw_y_len = (raw_y_len + 1) & -2;
        ldc_split_scope_protect(split_data, &mxy, &raw_x_len, &raw_y_len);
        if (ret < raw_y_len && i != 1)
        {
            ret = raw_y_len;
        }
        y_Q15 = v16;
    }
    if (!mxy.y_min)
    {
        ret += 3;
        ret += ret % 2;
    }
    return ret;
}

int ldc_split_yshift(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile_out *aptile, ldc_split_bb *bb, unsigned char *inv_y_dir)
{
    int j;
    int i;
    int v16;
    int mapy_width = 0;
    int v32;
    int v36;
    int y0_2;
    int y1_2;
    ldc_split_handle *split_data;
    Q15 *disp_mapx_Q15_sum;
    Q15 *disp_mapy_Q15_sum;
    Q15 v60;
    Q15 v64;
    Q15 x_max_Q15;
    Q15 x_min_Q15;
    Q15 y_max_Q15;
    Q15 y_Q15;
    int raw_x_len = 0;
    int raw_y_len = 0;
    int ret = 0;
    int y0_2_mul;

    ldc_split_mxy mxy = {0};
    v32 = 0;
    v36 = 0;
    y0_2 = 0;
    y1_2 = 0;
    split_data = aptldc_split_data;
    mapy_width = split_data->var.TABLE_WIDTH_SUBSAMPLE;
    v32 = aptile->x0;
    v36 = aptile->x1;
    y0_2 = aptile->y0;
    y1_2 = aptile->y1;
    y0_2_mul = y0_2 * mapy_width;
    y_Q15 = IntoQ15(bb->y);
    for (i = y0_2; i <= y1_2; i++)
    {
        x_max_Q15 = 0;
        y_max_Q15 = 0;
        x_min_Q15 = 2147483647;
        v16 = 2147483647;
        disp_mapx_Q15_sum = disp_mapx_Q15 + y0_2_mul;
        disp_mapy_Q15_sum = disp_mapy_Q15 + y0_2_mul;
        y0_2_mul += mapy_width;
        for (j = v32; j <= v36; j++)
        {
            v60 = disp_mapx_Q15_sum[j];
            v64 = disp_mapy_Q15_sum[j];
            x_max_Q15 = x_max_Q15 >= v60 ? x_max_Q15 : v60;
            x_min_Q15 = x_min_Q15 < v60 ? x_min_Q15 : v60;
            y_max_Q15 = y_max_Q15 >= v64 ? y_max_Q15 : v64;
            v16 = v16 < v64 ? v16 : v64;
        }
        ldc_split_coordination_align(split_data, &x_min_Q15, &x_max_Q15, &y_Q15, &y_max_Q15, &mxy);
        raw_x_len = mxy.x_max - mxy.x_min + 1;
        raw_y_len = mxy.y_max - mxy.y_min + 1;
        raw_x_len = (raw_x_len + 15) & -16;
        raw_y_len = (raw_y_len + 1) & -2;
        ldc_split_scope_protect(split_data, &mxy, &raw_x_len, &raw_y_len);
        if (ret < raw_y_len)
        {
            ret = raw_y_len;
        }
        y_Q15 = v16;
    }
    if (!mxy.y_min)
    {
        ret += 3;
        ret += ret % 2;
    }
    if (aptldc_split_data->ldc_mode != 9)
    {
        *inv_y_dir = ldc_split_inv_y_direction_check(split_data, disp_mapx_Q15, disp_mapy_Q15, mapy_width, aptile);
    }
    else
    {
        *inv_y_dir = 0;
    }
    return ret;
}

int ldc_split_yshift_v2(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile_out *aptile, ldc_split_bb *bb, unsigned char *inv_y_dir)
{
    int raw_y_len = 0;
    int ret = 0;
    int v12;
    int v16;
    int y0_2;
    int y1_2;
    ldc_split_handle *split_data;
    Q15 y_max_Q15;
    Q15 y_min_Q15_2;
    Q15 y_Q15;
    Q15 y_max_Q15_2;
    Q15 y_min_Q15;

    ldc_split_mxy mxy = {0};
    v12 = 0;
    v16 = 0;
    y0_2 = 0;
    y1_2 = 0;
    split_data = aptldc_split_data;
    v12 = aptile->x0;
    v16 = aptile->x1;
    y0_2 = aptile->y0;
    y1_2 = aptile->y1;
    y_Q15 = IntoQ15(bb->y);
    line_most line = {0};
    line.map = disp_mapy_Q15;
    line.ldc_data = split_data;
    line.start = v12;
    line.end = v16;
    line.line = y0_2;
    line.min = &y_min_Q15_2;
    line.max = &y_max_Q15;
    get_horizontal_line_ymost(&line);
    y_Q15 = y_Q15 < y_min_Q15_2 ? y_Q15 : y_min_Q15_2;
    ldc_split_coordination_align(split_data, NULL, NULL, &y_Q15, &y_max_Q15, &mxy);
    raw_y_len = mxy.y_max - mxy.y_min + 1;
    raw_y_len = (raw_y_len + 1) & -2;
    ldc_split_scope_protect(split_data, &mxy, NULL, &raw_y_len);
    ret = ret >= raw_y_len ? ret : raw_y_len;
    line.line = y0_2 + 1;
    line.line = line.line < y1_2 ? line.line : y1_2;
    line.min = &y_min_Q15;
    line.max = &y_max_Q15_2;
    get_horizontal_line_ymost(&line);
    y_min_Q15 = y_min_Q15 < y_min_Q15_2 ? y_min_Q15 : y_min_Q15_2;
    y_max_Q15_2 = y_max_Q15_2 >= y_max_Q15 ? y_max_Q15_2 : y_max_Q15;
    ldc_split_coordination_align(split_data, NULL, NULL, &y_min_Q15, &y_max_Q15_2, &mxy);
    raw_y_len = mxy.y_max - mxy.y_min + 1;
    raw_y_len = (raw_y_len + 1) & -2;
    ldc_split_scope_protect(split_data, &mxy, NULL, &raw_y_len);
    ret = ret >= raw_y_len ? ret : raw_y_len;
    line.line = y1_2;
    line.min = &y_min_Q15;
    line.max = &y_max_Q15_2;
    get_horizontal_line_ymost(&line);
    if (inv_y_dir && y_max_Q15_2 < y_max_Q15 && y_min_Q15 < y_min_Q15_2)
    {
        *inv_y_dir = 1;
    }
    else
    {
        *inv_y_dir = 0;
    }
    line.line = y1_2 - 1;
    line.line = line.line >= y0_2 ? line.line : y0_2;
    line.min = &y_min_Q15_2;
    line.max = &y_max_Q15;
    get_horizontal_line_ymost(&line);
    y_min_Q15_2 = y_min_Q15_2 >= y_min_Q15 ? y_min_Q15_2 : y_min_Q15;
    y_max_Q15 = y_max_Q15 >= y_max_Q15_2 ? y_max_Q15 : y_max_Q15_2;
    ldc_split_coordination_align(split_data, NULL, NULL, &y_min_Q15_2, &y_max_Q15, &mxy);
    raw_y_len = mxy.y_max - mxy.y_min + 1;
    raw_y_len = (raw_y_len + 1) & -2;
    ldc_split_scope_protect(split_data, &mxy, NULL, &raw_y_len);
    ret = ret >= raw_y_len ? ret : raw_y_len;
    if (!mxy.y_min)
    {
        ret += 3;
        ret += ret % 2;
    }
    return ret;
}

int ldc_split_yshift_v1(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile_out *aptile, ldc_split_bb *bb, unsigned char *inv_y_dir)
{
    int y0_2_;
    Q15 y_max_Q15 = 0;
    int buf_40 = 0;
    Q15 y_Q15;
    int y_max_diff = 0;
    int v16;
    int v20;
    int y0_2;
    int y1_2;
    ldc_split_handle *split_data;
    int raw_y_len = 0;
    Q15 y_Q15_;
    Q15 y_max_Q15_2;

    ldc_split_mxy mxy = {0};
    v16 = 0;
    v20 = 0;
    y0_2 = 0;
    y1_2 = 0;
    split_data = aptldc_split_data;
    v16 = aptile->x0;
    v20 = aptile->x1;
    y0_2 = aptile->y0;
    y1_2 = aptile->y1;
    y_Q15 = IntoQ15(bb->y);
    line_most line = {0};
    line.map = disp_mapy_Q15;
    line.ldc_data = split_data;
    line.start = v16;
    line.end = v20;
    y0_2_ = y0_2;
    line.min = &buf_40;
    line.max = &y_max_Q15;
    y_Q15_ = y_Q15;
    y_max_Q15_2 = y_max_Q15;
    do
    {
        line.line = y0_2_;
        get_horizontal_line_ymost(&line);
        ldc_split_coordination_align(split_data, NULL, NULL, &y_Q15, &y_max_Q15, &mxy);
        y_max_diff = mxy.y_max - mxy.y_min;
        if (y_max_diff >= raw_y_len)
        {
            raw_y_len = y_max_diff;
            y_max_Q15_2 = y_max_Q15;
            y_Q15_ = y_Q15;
        }
        y_Q15 = buf_40;
        y0_2_++;
    } while (y0_2_ <= y1_2);
    ldc_split_coordination_align(split_data, NULL, NULL, &y_Q15_, &y_max_Q15_2, &mxy);
    raw_y_len = mxy.y_max - mxy.y_min + 1;
    raw_y_len = (raw_y_len + 1) & -2;
    ldc_split_scope_protect(split_data, &mxy, NULL, &raw_y_len);
    if (!mxy.y_min)
    {
        raw_y_len += 3;
        raw_y_len += raw_y_len % 2;
    }
    *inv_y_dir = ldc_split_inv_y_direction_check(split_data, disp_mapx_Q15, disp_mapy_Q15, split_data->var.TABLE_WIDTH_SUBSAMPLE, aptile);
    return raw_y_len;
}

void ldc_split_crop(int i_start, int i_end, int j_start, int j_end, ldc_split_tile_out *aptile)
{
    aptile->x0 = i_start;
    aptile->x1 = i_end;
    aptile->y0 = j_start;
    aptile->y1 = j_end;
    aptile->w = i_end - i_start + 1;
    aptile->h = j_end - j_start + 1;
}

int ldc_split_map_downsample_perPixel(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile *aptile)
{
    int ret = MI_EPTZ_ERR_NONE;
    Q15 *delta_mapx_Q15 = aptile->delta_mapx_Q15;
    Q15 *delta_mapy_Q15 = aptile->delta_mapy_Q15;
    ldc_split_handle *split_data = aptldc_split_data;
    int i = 0;
    int j = 0;
    int v40 = split_data->var.STEPMODNUM;
    int w = aptile->tile.w;
    int h = aptile->tile.h;
    int v52 = 0;
    int h_sum = 0;
    int v60 = split_data->var.TABLE_WIDTH_SUBSAMPLE;
    Q15 w_Q15_2_ = 0;
    Q15 h_Q15_2_ = 0;
    int j_ = 0;
    int i_ = 0;
    int v72 = aptile->tile.x0;
    int y0_2 = aptile->tile.y0;
    Q15 x_Q15;
    Q15 y_Q15;
    Q15 w_Q15;
    Q15 h_Q15;
    Q15 v96;
    Q15 w_Q15_2;
    Q15 v104;
    Q15 h_Q15_2;
    Q15 *disp_mapx_Q15_2;
    Q15 *disp_mapy_Q15_2;
    Q15 *delta_mapx_Q15_sum;
    Q15 *delta_mapy_Q15_sum;
    Q15 *disp_mapx_Q15_2_sum;
    Q15 *disp_mapy_Q15_2_sum;

    x_Q15 = IntoQ15(aptile->bb.x);
    y_Q15 = IntoQ15(aptile->bb.y);
    w_Q15 = IntoQ15(aptile->bb.w);
    h_Q15 = IntoQ15(aptile->bb.h);
    v96 = IntoQ15(1);
    w_Q15_2 = IntoQ15(aptile->bb.w - 3);
    v104 = IntoQ15(1);
    h_Q15_2 = IntoQ15(aptile->bb.h - 3);
    disp_mapx_Q15_2 = disp_mapx_Q15;
    disp_mapy_Q15_2 = disp_mapy_Q15;
    v52 = w <= 320 ? (w + 31) & -32 : 512;
    h_sum = (h + 1) & -2;
    for (i = 0; i < h; i++)
    {
        i_ = i;
        i_ += y0_2;
        disp_mapx_Q15_2_sum = disp_mapx_Q15_2 + i_ * v60;
        disp_mapy_Q15_2_sum = disp_mapy_Q15_2 + i_ * v60;
        delta_mapx_Q15_sum = delta_mapx_Q15 + i * v52;
        delta_mapy_Q15_sum = delta_mapy_Q15 + i * v52;
        for (j = 0; j < w; j++)
        {
            j_ = j;
            j_ += v72;
            w_Q15_2_ = disp_mapx_Q15_2_sum[j_];
            h_Q15_2_ = disp_mapy_Q15_2_sum[j_];
            w_Q15_2_ = Q15_sub(w_Q15_2_, x_Q15);
            h_Q15_2_ = Q15_sub(h_Q15_2_, y_Q15);
            if (w_Q15_2_ >= 0 && w_Q15_2_ < v96)
            {
                w_Q15_2_ = v96;
            }
            else if (w_Q15_2_ > w_Q15_2 && w_Q15_2_ < w_Q15)
            {
                w_Q15_2_ = w_Q15_2;
            }
            if (h_Q15_2_ >= 0 && h_Q15_2_ < v104)
            {
                h_Q15_2_ = v104;
            }
            else if (h_Q15_2_ > h_Q15_2 && h_Q15_2_ < h_Q15)
            {
                h_Q15_2_ = h_Q15_2;
            }
            delta_mapx_Q15_sum[j] = w_Q15_2_ - IntoQ15(j * v40);
            delta_mapy_Q15_sum[j] = h_Q15_2_ - IntoQ15(i * v40);
        }
        if (w != v52)
        {
            for (j = w; j < v52; j++)
            {
                delta_mapx_Q15_sum[j] = 0;
                delta_mapy_Q15_sum[j] = 0;
            }
        }
    }
    if (h != h_sum)
    {
        for (i = h; i < h_sum; i++)
        {
            delta_mapx_Q15_sum = delta_mapx_Q15 + i * v52;
            delta_mapy_Q15_sum = delta_mapy_Q15 + i * v52;
            for (j = 0; j < v52; j++)
            {
                delta_mapx_Q15_sum[j] = 0;
                delta_mapy_Q15_sum[j] = 0;
            }
        }
    }
    return ret;
}

static void recent_find_info_save(recent_find_info *aptinfo, ldc_split_bb *bb, ldc_split_tile_out *aptile, int y_shift)
{
    aptinfo->bb = *bb;
    aptinfo->tile = *aptile;
    aptinfo->y_shift = y_shift;
}

static void recent_find_info_clr(recent_find_info *aptinfo)
{
    memset(aptinfo, 0, 56);
}

ldc_split_bbox_func ldc_get_split_bbox_func(int split_mode)
{
    if ((unsigned int)(split_mode - 1) <= 1)
    {
        return ldc_split_bounding_box_v1;
    }
    return ldc_split_bounding_box;
}

ldc_split_yshift_func ldc_get_split_yshift_func(int split_mode)
{
    switch (split_mode)
    {
    case 1:
        return ldc_split_yshift_v1;
    case 2:
        return ldc_split_yshift_v2;
    default:
        return ldc_split_yshift;
    }
}

void Check_DeltaMap_limit(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile_out *aptile, ldc_split_bb *bb)
{
    int i;
    int j;
    int v24 = aptile->x0;
    int y0_2 = aptile->y0;
    int v32 = aptile->x1;
    int y1_2 = aptile->y1;
    int v40 = aptldc_split_data->var.TABLE_WIDTH_SUBSAMPLE;
    int v44;
    int d;
    int srcimg_width;
    int srcimg_height;
    Q15 srcimg_width_Q15;
    Q15 srcimg_height_Q15;
    Q15 *disp_mapx_Q15_sum;
    Q15 *disp_mapy_Q15_sum;
    Q15 value;
    Q15 value2;

    aptldc_split_data->var.delta_over = 0;
    v44 = aptldc_split_data->var.STEPMODNUM;
    d = aptldc_split_data->var.OUT_LIMIT_WIDTH;
    srcimg_width = aptldc_split_data->src_img.srcimg_width;
    srcimg_height = aptldc_split_data->src_img.srcimg_height;
    srcimg_width = (srcimg_width + 15) & -16;
    srcimg_height = (srcimg_height + 1) & -2;
    srcimg_width_Q15 = IntoQ15(srcimg_width);
    srcimg_height_Q15 = IntoQ15(srcimg_height);
    for (i = y0_2; i <= y1_2; i++)
    {
        disp_mapx_Q15_sum = disp_mapx_Q15 + i * v40;
        disp_mapy_Q15_sum = disp_mapy_Q15 + i * v40;
        for (j = v24; j <= v32; j++)
        {
            value = disp_mapx_Q15_sum[j];
            value2 = disp_mapy_Q15_sum[j];
            value = clip_int(value, 0, srcimg_width_Q15 - 1);
            value2 = clip_int(value2, 0, srcimg_height_Q15 - 1);
            if (value - IntoQ15(bb->x) - IntoQ15((j - v24) * v44) > IntoQ15(d) || value2 - IntoQ15(bb->y) - IntoQ15((i - y0_2) * v44) > IntoQ15(d))
            {
                aptldc_split_data->var.delta_over = 1;
                return;
            }
        }
    }
}

int ldc_split_find_vertical(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, int HW_LIMIT_Y_SHIFT, int VERTICAL_SECTION, ldc_split_tile *aptile, int OUT_GRID_WIDTH_LIMIT)
{
    ldc_split_bbox_func bbox_func;
    ldc_split_yshift_func yshift_func;
    mask_table *mask;
    unsigned char buf_381 = 0;
    ldc_split_bb bb;
    ldc_split_tile_out ile2;
    recent_find_info info;
    int v512;
    int h;
    int y_shift;
    unsigned char ret = 0;
    int v116 = 0;
    int v120 = 0;
    int y_shift2 = 0;
    int v44;
    int i_mul_sum;
    int v52;
    int v56;
    int v60;
    int v64;
    int v68;
    int i;
    int bboxH_max;
    int tileH_max;
    int v84;
    int v88;
    int j;
    int k;
    int m;
    int n;
    int p;
    int v124 = 0;
    int v128 = 0;
    int v132 = 0;
    int v136;
    int tile_vertical_section_num;
    int v144;
    ldc_split_handle *split_data;
    ldc_split_tile *ile;
    int connect_type;
    int mask_en;
    int i_mul;
    int v176;
    int v180;
    int v184;
    int y0_2;
    int y1_2;
    int v200;
    int v204;
    int v208;
    int v212;
    int v216;
    int v220;
    int v224;
    int v228;
    int v232;
    int v236;
    int v240;
    int v244;
    int v248;
    int v252;
    int v256;
    int v260;
    int v264;
    int v268;
    int v272;
    int v276;
    int v280;
    int v284;
    int v288;
    int v292;
    int v296;
    int v300;
    int m_mul;
    int n_mul;
    int m_mul_mul;
    int m_mul_mul2;
    int n_mul_mul;
    int v324;
    int m_mul_mul_mul;
    int m_mul_mul2_mul;
    int n_mul_mul_mul;
    int v340;
    int v344;
    int v348;
    int v352;
    int x;
    int y;
    int v364;
    int v368;
    int i_mul_;
    int i_mul_sum_;
    ldc_split_tile_out *ile2_;

    memset(&bb, 0, 16);
    memset(&ile2, 0, 36);
    v60 = 0;
    v64 = 0;
    v68 = 0;
    v136 = VERTICAL_SECTION;
    tile_vertical_section_num = 0;
    v144 = 0;
    i = 0;
    split_data = aptldc_split_data;
    ile = aptile;
    bboxH_max = 200;
    tileH_max = 200;
    connect_type = split_data->var.connect_type;
    mask_en = split_data->var.mask_en;
    if (split_data->var.connect_type == 2)
    {
        bboxH_max = split_data->var.bboxH_max;
        tileH_max = split_data->var.tileH_max;
    }
    bbox_func = ldc_get_split_bbox_func(split_data->var.split_mode);
    yshift_func = ldc_get_split_yshift_func(split_data->var.split_mode);
    v124 = split_data->var.TABLE_WIDTH_SUBSAMPLE;
    v128 = split_data->var.TABLE_HEIGHT_SUBSAMPLE;
    v132 = split_data->var.STEPMODNUM;
    tile_vertical_section_num = split_data->tile_vertical_section_num;
    v116 = split_data->var.HW_LIMIT_WIDTH;
    v120 = split_data->var.OUT_LIMIT_WIDTH;
    v44 = 0;
    i_mul = 0;
    i_mul_sum = v128 - 1;
    if ((unsigned int)(split_data->ldc_mode - 3) <= 8 && (423 >> split_data->ldc_mode - 3) & 1)
    {
        v68 = v116 / v132 / 4;
    }
    else
    {
        v68 = v116 / v132 * 3 / 4;
    }
    v84 = 0;
    if (v132 <= 63)
    {
        v84 = v136 - tile_vertical_section_num > 5 ? 16 / v132 : 64 / v132;
        v84 = v84 >= 1 ? v84 : 1;
    }
    v144 = (v128 + v136 - 2) / v136;
    v144 = (v144 + 1) & -2;
    for (i = 0; i < v136; i++)
    {
        i_mul = i * v144;
        i_mul_sum = i_mul + v144;
        if (i_mul >= v128 - 1)
        {
            goto L_6c5c;
        }
        if (i_mul_sum >= v128 - 1)
        {
            i_mul_sum = v128 - 1;
        }
        v56 = 0;
        v52 = 0;
        recent_find_info_clr(&info);
        while (1)
        {
            if (!v56)
            {
                v56 = v132 <= 63 ? v52 + v68 - (v52 + v68) % v84 : v52 + v68;
                v64 = v52;
                v60 = v56;
            }
            if (v56 >= v124)
            {
                v56 = v124 - 1;
                v60 = v56;
            }
            v176 = v132 * (v56 - v52);
            v364 = v52;
            v368 = v56;
            i_mul_ = i_mul;
            i_mul_sum_ = i_mul_sum;
            ile2_ = &ile2;
            ile2_->x0 = v364;
            ile2_->x1 = v368;
            ile2_->y0 = i_mul_;
            ile2_->y1 = i_mul_sum_;
            ile2_->w = v368 - v364 + 1;
            ile2_->h = i_mul_sum_ - i_mul_ + 1;
            bbox_func(split_data, disp_mapx_Q15, disp_mapy_Q15, &ile2, &bb);
            Check_DeltaMap_limit(split_data, disp_mapx_Q15, disp_mapy_Q15, &ile2, &bb);
            if (split_data->ldc_mode == 9)
            {
                y_shift2 = ldc_split_yshift_rsc_mode(split_data, disp_mapx_Q15, disp_mapy_Q15, &ile2, &bb);
                buf_381 = 0;
            }
            else
            {
                y_shift2 = yshift_func(split_data, disp_mapx_Q15, disp_mapy_Q15, &ile2, &bb, &buf_381);
            }
            v88 = 0;
            if (connect_type == 2)
            {
                v88 = ((bb.w + 31) & -32) * y_shift2 > 32704 || bb.h >= 4096 || tileH_max < ile2.h * v132 || y_shift2 > bboxH_max || v56 - v52 >= 320 || v176 >= v120 || split_data->var.delta_over == 1;
            }
            else
            {
                v88 = ((bb.w + 31) & -32) * y_shift2 > 32704 || bb.h >= 4096 || v56 - v52 >= 320 || v176 >= v120 || v120 < ile2.h * v132 || (buf_381 == 1 && ((bb.w + 31) & -32) * bb.h > 32704) || split_data->var.delta_over == 1;
            }
            if (v88)
            {
                v60 = v56;
                v56 = v132 <= 63 ? (v60 + v64 >> 1) - (v60 + v64 >> 1) % v84 : v60 + v64 >> 1;
            }
            else
            {
                recent_find_info_save(&info, &bb, &ile2, y_shift2);
                if (v56 == v60 && v64 != v60)
                {
                    v64 = v56;
                    v56 += (v56 - v52 >> 1) + v84 - (v56 - v52 >> 1) % v84;
                    if (v56 >= v124)
                    {
                        v56 = v124 - 1;
                        if (!((v124 - 1) % v84))
                        {
                            v56 -= v56 % v84;
                        }
                    }
                    v60 = v56;
                    goto L_6c34;
                }
                v64 = v56;
                v56 = (v132 <= 63 ? (v60 * 3 - v64 * 3) / 4 - (v60 * 3 - v64 * 3) / 4 % v84 : (v60 * 3 - v64 * 3) / 4) + v64;
                v56 = v56 < v60 ? v56 : v60;
            }
            if (v64 == v56 || v60 == v56)
            {
                if (v56 == v52)
                {
                    ret = 1;
                    return ret;
                }
                y_shift2 = yshift_func(split_data, disp_mapx_Q15, disp_mapy_Q15, &info.tile, &info.bb, &buf_381);
                ile[v44].tile = info.tile;
                ile[v44].bb = info.bb;
                ile[v44].max_y_shift = info.y_shift;
                if (mask_en)
                {
                    v180 = ile[v44].tile.x0;
                    v184 = ile[v44].tile.x1;
                    y0_2 = ile[v44].tile.y0;
                    y1_2 = ile[v44].tile.y1;
                    mask = malloc(1536);
                    MaskTable_init(mask);
                    v200 = split_data->var.TABLE_WIDTH_SUBSAMPLE;
                    v204 = 0;
                    v208 = 2047;
                    v212 = -4096;
                    v216 = 4095;
                    v220 = 0;
                    v224 = 65535;
                    v228 = split_data->var.STEPMODNUM;
                    v232 = LDC_div256_8bit[v228];
                    v236 = LDC_div256_8bit[v228];
                    v240 = LDC_div256_8bit_base[v228];
                    v244 = LDC_div256_8bit_base[v228];
                    for (j = y0_2; j < y1_2; j++)
                    {
                        for (k = v180; k < v184; k++)
                        {
                            v248 = disp_mapx_Q15[j * v200 + k] >> 11;
                            v252 = disp_mapx_Q15[j * v200 + k + 1] >> 11;
                            v256 = disp_mapx_Q15[(j + 1) * v200 + k] >> 11;
                            v260 = disp_mapx_Q15[(j + 1) * v200 + k + 1] >> 11;
                            v264 = v212 >= (v252 - v248 < v216 ? v252 - v248 : v216) ? v212 : v252 - v248 < v216 ? v252 - v248 : v216;
                            v268 = v212 >= (v256 - v248 < v216 ? v256 - v248 : v216) ? v212 : v256 - v248 < v216 ? v256 - v248 : v216;
                            v272 = v212 >= (v260 - v248 < v216 ? v260 - v248 : v216) ? v212 : v260 - v248 < v216 ? v260 - v248 : v216;
                            v276 = disp_mapy_Q15[j * v200 + k] >> 11;
                            v280 = disp_mapy_Q15[j * v200 + k + 1] >> 11;
                            v284 = disp_mapy_Q15[(j + 1) * v200 + k] >> 11;
                            v288 = disp_mapy_Q15[(j + 1) * v200 + k + 1] >> 11;
                            v292 = v212 >= (v280 - v276 < v216 ? v280 - v276 : v216) ? v212 : v280 - v276 < v216 ? v280 - v276 : v216;
                            v296 = v212 >= (v284 - v276 < v216 ? v284 - v276 : v216) ? v212 : v284 - v276 < v216 ? v284 - v276 : v216;
                            v300 = v212 >= (v288 - v276 < v216 ? v288 - v276 : v216) ? v212 : v288 - v276 < v216 ? v288 - v276 : v216;
                            for (m = 0; m < v228; m++)
                            {
                                for (n = 0; n < v228; n++)
                                {
                                    if (!m || (k == v184 - 1 && m == v228 - 1) || !n || (j == y1_2 - 1 && n == v228 - 1))
                                    {
                                        m_mul = m * 64;
                                        n_mul = n * 64;
                                        m_mul_mul = m_mul * n_mul;
                                        m_mul_mul2 = m_mul * (v228 * 64 - n_mul);
                                        n_mul_mul = n_mul * (v228 * 64 - m_mul);
                                        v324 = (v228 * 64 - m_mul) * (v228 * 64 - n_mul);
                                        m_mul_mul = m_mul_mul >> 12;
                                        m_mul_mul2 = m_mul_mul2 >> 12;
                                        n_mul_mul = n_mul_mul >> 12;
                                        v324 = v324 >> 12;
                                        m_mul_mul = v220 >= (v224 < m_mul_mul ? v224 : m_mul_mul) ? v220 : v224 < m_mul_mul ? v224 : m_mul_mul;
                                        m_mul_mul2 = v220 >= (v224 < m_mul_mul2 ? v224 : m_mul_mul2) ? v220 : v224 < m_mul_mul2 ? v224 : m_mul_mul2;
                                        n_mul_mul = v220 >= (v224 < n_mul_mul ? v224 : n_mul_mul) ? v220 : v224 < n_mul_mul ? v224 : n_mul_mul;
                                        m_mul_mul_mul = m_mul_mul * v232 * v236 >> v240 + v244 + 6;
                                        m_mul_mul2_mul = m_mul_mul2 * v232 * v236 >> v240 + v244 + 6;
                                        n_mul_mul_mul = n_mul_mul * v232 * v236 >> v240 + v244 + 6;
                                        m_mul_mul_mul = v204 >= (v208 < m_mul_mul_mul ? v208 : m_mul_mul_mul) ? v204 : v208 < m_mul_mul_mul ? v208 : m_mul_mul_mul;
                                        m_mul_mul2_mul = v204 >= (v208 < m_mul_mul2_mul ? v208 : m_mul_mul2_mul) ? v204 : v208 < m_mul_mul2_mul ? v208 : m_mul_mul2_mul;
                                        n_mul_mul_mul = v204 >= (v208 < n_mul_mul_mul ? v208 : n_mul_mul_mul) ? v204 : v208 < n_mul_mul_mul ? v208 : n_mul_mul_mul;
                                        v340 = v264 * m_mul_mul2_mul + v268 * n_mul_mul_mul + v272 * m_mul_mul_mul;
                                        v344 = v248 * 64 + (v340 + 8 >> 4);
                                        v348 = v292 * m_mul_mul2_mul + v296 * n_mul_mul_mul + v300 * m_mul_mul_mul;
                                        v352 = v276 * 64 + (v348 + 8 >> 4);
                                        x = (v344 >> 10) - ile[v44].bb.x;
                                        y = (v352 >> 10) - ile[v44].bb.y;
                                        MaskTable_cal(x, y, ile[v44].bb.w, ile[v44].bb.h, mask);
                                    }
                                }
                            }
                        }
                    }
                    MaskTable_dump(ile[v44].bb.w, ile[v44].bb.h, mask);
                    for (p = 0; p <= 127; p++)
                    {
                        ile[v44].mask[p].line_st = mask[p].start;
                        ile[v44].mask[p].line_len = mask[p].len;
                    }
                    free(mask);
                }
                else
                {
                    memset(ile[v44].mask, 0, 256);
                }
                if (connect_type == 2 && buf_381 == 1)
                {
                    ret = 3;
                    return ret;
                }
                if (connect_type == 2)
                {
                    if (ile[v44].tile.x1 == v124 - 1)
                    {
                        ile[v44].tile.min_out_line = (v128 - 1 < ile[v44].tile.y1 ? v128 - 1 : ile[v44].tile.y1) * v132;
                        ile[v44].tile.inv_y_dir = 1;
                        ile[v44].tile.min_in_line = 0;
                    }
                    else
                    {
                        ile[v44].tile.min_out_line = 0;
                        ile[v44].tile.inv_y_dir = 0;
                        ile[v44].tile.min_in_line = 0;
                    }
                }
                else if (!connect_type)
                {
                    ile[v44].tile.inv_y_dir = buf_381;
                    ile[v44].tile.min_out_line = 0;
                    ile[v44].tile.min_in_line = 0;
                }
                if (DEB_MSG_LEVL & 64)
                {
                    v512 = ile[v44].tile.x0;
                    h = ile[v44].bb.h;
                    y_shift = info.y_shift;
                    printf("[debug] ldc_split_find_vertical(%2d) tile[%03d]:(%4d,%4d,%4d,%4d,%4d,%4d) bbox:(%4d,%4d,%4d,%4d)y_msf[%3d],out_TW[%4d],ieis[%2d],inv_ydirf[%2d],HW_LY[%3d],HW_LW[%3d],OUT_LW[%4d],OUT_GLW[%d]\n", v136, v44, v512, ile[v44].tile.y0, ile[v44].tile.x1, ile[v44].tile.y1, ile[v44].tile.w, ile[v44].tile.h, ile[v44].bb.x, ile[v44].bb.y, ile[v44].bb.w, h, y_shift, (ile[v44].tile.x1 - ile[v44].tile.x0) * v132, v56 - v52, buf_381, HW_LIMIT_Y_SHIFT, v116, v120, OUT_GRID_WIDTH_LIMIT);
                }
                v44++;
                if (v44 > 649)
                {
                    if (DEB_MSG_LEVL & 1)
                    {
                        printf("Over max tile number:%d\n", 650);
                    }
                    ret = 2;
                    return ret;
                }
                if (v56 >= v124 - 1)
                {
                    break;
                }
                if (v132 <= 63 && info.tile.x1 % v84 && DEB_MSG_LEVL & 1)
                {
                    puts("[Warnning][BUG] blk out tile width not align !!!!!!!!!!!!!!!!!!!!!!!");
                }
                v52 = info.tile.x1;
                v56 = 0;
                recent_find_info_clr(&info);
L_6c34:;
            }
        }
    }
L_6c5c:
    split_data->tile_num = v44;
    return ret;
}

int ldc_split_iterative_find(ldc_split_handle *aptldc_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, int HW_LIMIT_Y_SHIFT, int VERTICAL_SECTION, ldc_split_tile *aptile, int OUT_GRID_WIDTH_LIMIT)
{
    int ret = MI_EPTZ_ERR_LDC_SPLIT_ITERATIVE_FIND;
    unsigned char v17 = 1;
    int i = 0;
    int VERTICAL_SECTION_sum = 0;

    VERTICAL_SECTION_sum = VERTICAL_SECTION + 32;
    for (i = VERTICAL_SECTION; i < VERTICAL_SECTION_sum; i++)
    {
        v17 = ldc_split_find_vertical(aptldc_data, disp_mapx_Q15, disp_mapy_Q15, HW_LIMIT_Y_SHIFT, i, aptile, OUT_GRID_WIDTH_LIMIT);
        if (DEB_MSG_LEVL & 2)
        {
            printf("verticalSection:%d blk num:%d\n", i, aptldc_data->tile_num);
        }
        if (v17 == 2)
        {
            if (DEB_MSG_LEVL & 1)
            {
                puts("LDC split iterative err: OVER_MAX_TILE_NUMBER");
            }
            ret = MI_EPTZ_ERR_LDC_OVER_MAX_TILE_NUMBER;
            return ret;
        }
        if (v17 == 3)
        {
            if (DEB_MSG_LEVL & 1)
            {
                puts("LDC split iterative err: low_latency direction Inverse occur!!");
            }
            ret = MI_EPTZ_ERR_LDC_SPLIT_ITERATIVE_FIND;
            return ret;
        }
        if (!v17)
        {
            ret = MI_EPTZ_ERR_NONE;
            break;
        }
    }
    if (v17 == 1)
    {
        if (DEB_MSG_LEVL & 1)
        {
            puts("LDC split iterative err: smallest tile can not be splitted, map error!!!");
        }
        ret = MI_EPTZ_ERR_LDC_OVER_MAX_TILE_NUMBER;
        return ret;
    }
    return ret;
}

/* !! 7740 strd r2, [fp, #-180]: Exception('undefined r3') */
/* !! 777c strd r2, [fp, #-180]: Exception('undefined r3') */
/* !! 7920 strd r2, [fp, #-188]: Exception('undefined r3') */
/* !! 795c strd r2, [fp, #-188]: Exception('undefined r3') */
int ldc_split_process(ldc_split_handle *ldc_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15)
{
    eptz_data *data;
    eis_even_split_info *split_info;
    eis_split_tile *split_tile;
    mask_table *mask;
    int *m33;
    int ret = MI_EPTZ_ERR_NONE;
    int reg_in_buf_deep_diff = 0;
    int n = 0;
    int i;
    int table_width = 0;
    int size_ = 0;
    int size = 0;
    int v60 = 0;
    int j;
    int k;
    int m;
    int v84 = 0;
    int iSplitNum;
    int v104;
    int v108;
    int v112;
    int v116;
    int v120;
    unsigned short v130;
    unsigned short v132;
    int v136;
    int v140;
    int v144;
    int v148;
    int v152;
    int v156;
    int v160;
    int v164;
    unsigned int inv;
    long long x;
    long long y;
    int v192;
    int v196;
    int out_height_tile_mul;
    ldc_split_tile *ptile_sum;
    eis_split_cfg cfg;

    data = container_of(ldc_data, eptz_data, ldc_splitData);
    table_width = data->para.tconfig_para.table_width;
    if (!data->para.tconfig_para.ldc_eis_split)
    {
        if (data->para.tconfig_para.split_mode != SPLIT_MODE_DEFAULT)
        {
            out_height_tile_mul = data->para.tconfig_para.out_height_tile * 14;
            memset(ldc_data->var.curve.phcurve, 0, out_height_tile_mul);
            out_height_tile_mul = data->para.tconfig_para.out_width_tile * 8;
            memset(ldc_data->var.curve.pvcurve, 0, out_height_tile_mul);
        }
        reg_in_buf_deep_diff = ldc_data->var.reg_in_buf_deep - 1;
        if (data->para.tconfig_para.connect_type == 2)
        {
            ldc_data->tile_vertical_section_num = 10;
        }
        ret = ldc_split_iterative_find(ldc_data, disp_mapx_Q15, disp_mapy_Q15, reg_in_buf_deep_diff, ldc_data->tile_vertical_section_num, ldc_data->ptile, table_width);
        data->para.tconfig_para.table_width = table_width;
        if (ret == MI_EPTZ_ERR_NONE)
        {
            goto L_7be0;
        }
        if (DEB_MSG_LEVL & 1)
        {
            printf("LDC split iterative find error :%d.\n", ret);
        }
        return ret;
    }
    if (data->para.tconfig_para.ldc_eis_split == 1)
    {
        split_info = data->peis_split;
        cfg.pteptzData = data;
        init_eis_split_cfg(&cfg);
        eis_evenly_split_method(split_info, &cfg);
        iSplitNum = split_info->iSplitNum;
        if (iSplitNum > 650)
        {
            if (DEB_MSG_LEVL & 1)
            {
                puts("LDC split iterative find error : too many tiles.");
            }
            ret = MI_EPTZ_ERR_EIS_SPLIT_TILE_NUM;
            return ret;
        }
        for (i = 0; i < iSplitNum; i++)
        {
            split_tile = &split_info->astTile[i];
            v104 = split_tile->stTile.astPoint[3].iX - split_tile->stTile.astPoint[1].iX;
            v108 = split_tile->stTile.astPoint[3].iY - split_tile->stTile.astPoint[2].iY;
            v112 = split_tile->stBoundingBox.astPoint[3].iX - split_tile->stBoundingBox.astPoint[1].iX;
            v116 = split_tile->stBoundingBox.astPoint[3].iY - split_tile->stBoundingBox.astPoint[2].iY;
            ldc_data->ptile[i].bb.x = split_tile->stBoundingBox.astPoint[0].iX;
            ldc_data->ptile[i].bb.y = split_tile->stBoundingBox.astPoint[0].iY;
            ldc_data->ptile[i].bb.w = v112;
            ldc_data->ptile[i].bb.h = v116;
            ldc_data->ptile[i].tile.x0 = split_tile->stTile.astPoint[0].iX;
            ldc_data->ptile[i].tile.y0 = split_tile->stTile.astPoint[0].iY;
            ldc_data->ptile[i].tile.x1 = split_tile->stTile.astPoint[3].iX - 1;
            ldc_data->ptile[i].tile.y1 = split_tile->stTile.astPoint[3].iY - 1;
            ldc_data->ptile[i].tile.w = v104;
            ldc_data->ptile[i].tile.h = v108;
            ldc_data->ptile[i].max_y_shift = split_tile->iMaxYShift;
            if (data->para.tconfig_para.mask_en)
            {
                v120 = ldc_data->var.STEPMODNUM;
                mask = malloc(1536);
                MaskTable_init(mask);
                m33 = (int *)data->para.m33;
                for (j = 0; j < (v108 - 1) * v120; j++)
                {
                    for (k = 0; k < (v104 - 1) * v120; k++)
                    {
                        if (!(j % v120) || !(j % v120) || j / v120 == v108 - 2 || k / v120 == v104 - 2)
                        {
                            v130 = v120 * ldc_data->ptile[i].tile.x0 + k;
                            v132 = v120 * ldc_data->ptile[i].tile.y0 + j;
                            v136 = *m33 * v130;
                            v140 = m33[1] * v132;
                            v144 = m33[3] * v130;
                            v148 = m33[4] * v132;
                            v152 = m33[6] * v130;
                            v156 = m33[7] * v132;
                            v160 = v136 + v140 + m33[2] * 2048;
                            v160 = v160 >= 0 ? v160 + 32 >> 6 : v160 - 32 >> 6;
                            v160 = v160 > -16777216 ? (v160 < 16777215 ? v160 : 16777215) : -16777216;
                            v164 = v152 + v156 + 33554432;
                            v164 = v164 >= 0 ? v164 + 512 >> 10 : v164 - 512 >> 10;
                            v164 = v164 > 4096 ? (v164 < 262143 ? v164 : 262143) : 4096;
                            inv = 1073741824 / (unsigned long long)(long long)v164;
                            inv = inv > 0 ? EPTZ_MIN(inv, 65535) : 0;
                            x = (long long)v160 * inv;
                            x = x - ((long long)ldc_data->ptile[i].bb.x << 23);
                            x = x >= 0 ? (x + 131072) >> 18 : (x - 131072) >> 18;
                            x = x > 0 ? EPTZ_MIN(x, 262143) : 0;
                            v160 = v144 + v148 + m33[5] * 2048;
                            v160 = v160 >= 0 ? v160 + 32 >> 6 : v160 - 32 >> 6;
                            y = (long long)v160 * inv;
                            y = y - ((long long)ldc_data->ptile[i].bb.y << 23);
                            y = y >= 0 ? (y + 131072) >> 18 : (y - 131072) >> 18;
                            y = y > 0 ? EPTZ_MIN(y, 262143) : 0;
                            v192 = x >> 5;
                            v196 = y >> 5;
                            MaskTable_cal(v192, v196, ldc_data->ptile[i].bb.w, ldc_data->ptile[i].bb.h, mask);
                        }
                    }
                }
                MaskTable_dump(ldc_data->ptile[i].bb.w, ldc_data->ptile[i].bb.h, mask);
                for (m = 0; m <= 127; m++)
                {
                    ldc_data->ptile[i].mask[m].line_st = mask[m].start;
                    ldc_data->ptile[i].mask[m].line_len = mask[m].len;
                }
                free(mask);
            }
            else
            {
                memset(ldc_data->ptile[i].mask, 0, 256);
            }
        }
        ldc_data->tile_num = iSplitNum;
    }
    else
    {
        if (DEB_MSG_LEVL & 1)
        {
            puts("Invalid ldc_eis_split flag.");
        }
        ret = MI_EPTZ_ERR_EIS_SPLIT_FLAG;
        return ret;
    }
L_7be0:
    if (DEB_MSG_LEVL & 32)
    {
        puts("[debug] ldc_split_process(), ldc_data[idx] tile:(   x,   y,   w,   h) bbox:(   x,   y,   w,   h)");
    }
    for (n = 0; n < ldc_data->tile_num; n++)
    {
        ldc_data->ptile[n].scale_x = 1.0f;
        ldc_data->ptile[n].scale_y = 1.0f;
        ldc_data->ptile[n].scale_tile = ldc_data->ptile[n].tile;
        if (DEB_MSG_LEVL & 32)
        {
            printf("[debug] ldc_split_process(), ldc_data[%03d] tile:(%4d,%4d,%4d,%4d) bbox:(%4d,%4d,%4d,%4d)\n", n, ldc_data->ptile[n].tile.x0, ldc_data->ptile[n].tile.y0, ldc_data->ptile[n].tile.w, ldc_data->ptile[n].tile.h, ldc_data->ptile[n].bb.x, ldc_data->ptile[n].bb.y, ldc_data->ptile[n].bb.w, ldc_data->ptile[n].bb.h);
        }
        ptile_sum = ldc_data->ptile + n;
        if (data->para.tconfig_para.table_mode == TABLE_MODE_42x32_GRID)
        {
            size = ldc_data->var.X_SHIFTTABLEORI_LEN * ldc_data->var.Y_SHIFTTABLEORI_LEN;
        }
        else
        {
            if (ptile_sum->tile.w <= 320)
            {
                ptile_sum->delta_width = (ptile_sum->tile.w + 31) & -32;
            }
            else
            {
                ptile_sum->delta_width = 512;
            }
            ptile_sum->delta_height = (ptile_sum->tile.h + 1) & -2;
            size = ptile_sum->delta_width * ptile_sum->delta_height;
        }
        size = size * 4;
        ptile_sum->delta_size = size;
        ptile_sum->delta_offset = size_;
        size_ += size;
        v84 = 256;
        ptile_sum->mask_offset = v60;
        ptile_sum->mask_size = v84;
        v60 += v84;
    }
    return ret;
}
