#include <stdio.h>
#include <stddef.h>
#include "eis_map.h"
#include "eis_spliter.h"

#define EMAP_ALIGN(len, align) ((len) + ((align) - (len) % (align)) % (align))
#define EMAP_LEN_MAX 0x7fffffff
#define EMAP_RETRY 32

struct _emap_neighbour
{
    Q15 *map;
    int x;
    int y;
    int w;
    int h;
    int both;
};

typedef struct _emap_neighbour emap_neighbour;

struct _emap_minmax
{
    int x_max;
    int y_max;
    int x_min;
    int y_min;
};

typedef struct _emap_minmax emap_minmax;

struct _emap_delta_limit
{
    Q15 x_low;
    Q15 y_low;
    Q15 x_high;
    Q15 y_high;
    Q15 w;
    Q15 h;
    Q15 x_max;
    Q15 y_max;
    Q15 x_last;
    Q15 y_last;
};

typedef struct _emap_delta_limit emap_delta_limit;

static int step_shift_get(int step)
{
    int shift = 6;

    while (step >> (shift & 0xff) != 1)
    {
        shift--;
    }
    return shift;
}

static void hw_mode_set(emap_split *split)
{
    split->reg_720_fb = 0;
    switch (split->reg_fb_mode)
    {
    case 0:
        split->HW_LIMIT_WIDTH = 4096;
        split->reg_in_buf_deep = 32;
        break;
    case 1:
        split->HW_LIMIT_WIDTH = 2048;
        split->reg_in_buf_deep = 64;
        break;
    case 2:
        split->HW_LIMIT_WIDTH = 1024;
        split->reg_in_buf_deep = 128;
        break;
    case 3:
        split->HW_LIMIT_WIDTH = 512;
        split->reg_in_buf_deep = 256;
        break;
    case 4:
        split->HW_LIMIT_WIDTH = 256;
        split->reg_in_buf_deep = 512;
        break;
    default:
        split->reg_fb_mode = 3;
        split->HW_LIMIT_WIDTH = 512;
        split->reg_in_buf_deep = 256;
        break;
    }
    split->OUT_LIMIT_WIDTH = 4672;
}

void emap_split_init(emap_split *split, emap_data *data)
{
    emap_para *para = &data->para;
    int rotate;

    split->ldc_mode = para->config.ldc_mode;
    split->TABLE_WIDTH = data->out_table.width;
    split->TABLE_HEIGHT = data->out_table.height;
    split->TABLE_WIDTH_SUBSAMPLE = data->out_tile.width_tile;
    split->TABLE_HEIGHT_SUBSAMPLE = data->out_tile.height_tile;
    split->OUT_IMG_ALIGN_X = 16;
    split->OUT_IMG_ALIGN_Y = 2;
    split->TILE_WIDTH = 128;
    split->TILE_HEIGHT = 128;
    split->X_SHIFTTABLEORI_LEN = 42;
    split->Y_SHIFTTABLEORI_LEN = 32;
    split->STEPMODNUM = data->out_tile.tile_size;
    split->STEPMODNUM_H = data->out_tile.tile_size_h;
    split->xOutCropStart = 0;
    split->yOutCropStart = 0;
    split->reg_fb_mode = para->config.hw_mode;
    hw_mode_set(split);
    if (!para->config.xBaseBits && !para->config.yBaseBits)
    {
        split->DeltaX_base = 4;
        split->DeltaY_base = 4;
    }
    else
    {
        split->DeltaX_base = para->config.xBaseBits;
        split->DeltaY_base = para->config.yBaseBits;
    }
    split->Extent_Pixel = 2;
    split->BB_ALIGN_X = 32;
    split->BB_ALIGN_Y = 2;
    split->IN_IMG_ALIGN_X = 32;
    split->IN_IMG_ALIGN_Y = 2;
    split->IMAGE_FORMAT = 0;
    split->xscale = 1;
    split->yscale = 1;
    split->mask_en = 1;
    split->ldc_outcrop_en = 1;
    split->srcimg_width = data->src_img.reserved[2];
    split->srcimg_height = data->src_img.reserved[3];
    split->tile_num = EMAP_MAX_TILE;
    rotate = para->rotate;
    if (rotate <= 22)
    {
        split->tile_vertical_section_num = 1;
    }
    else if (rotate <= 35)
    {
        split->tile_vertical_section_num = 2;
    }
    else if (rotate <= 145)
    {
        split->tile_vertical_section_num = 3;
    }
    else if (rotate <= 158)
    {
        split->tile_vertical_section_num = 2;
    }
    else if (rotate <= 202)
    {
        split->tile_vertical_section_num = 1;
    }
    else if (rotate <= 215)
    {
        split->tile_vertical_section_num = 2;
    }
    else if (rotate <= 325)
    {
        split->tile_vertical_section_num = 3;
    }
    else if (rotate <= 338)
    {
        split->tile_vertical_section_num = 2;
    }
    else
    {
        split->tile_vertical_section_num = 1;
    }
    split->step_shift_x = step_shift_get(split->STEPMODNUM);
    split->step_shift_y = step_shift_get(split->STEPMODNUM_H);
}

static int clip(int value, int max)
{
    value = value < 0 ? 0 : value;
    return value < max ? value : max;
}

static void coordinate_align(emap_split *split, Q15 x_min_Q15, Q15 x_max_Q15, Q15 y_min_Q15, Q15 y_max_Q15, ldc_split_mxy *mxy)
{
    int extent = split->Extent_Pixel;
    int align_x = split->BB_ALIGN_X;
    int align_y = split->BB_ALIGN_Y;
    int x_min = Q15toInt(x_min_Q15);
    int y_min = Q15toInt(y_min_Q15);
    int x_max = Q15toInt(x_max_Q15);
    int y_max = Q15toInt(y_max_Q15);

    mxy->x_min = clip((x_min - (extent - 1)) / align_x * align_x, split->srcimg_width);
    mxy->x_max = clip(x_max + extent, split->srcimg_width);
    mxy->y_min = clip((y_min - (extent - 1) - 3) / align_y * align_y, split->srcimg_height);
    mxy->y_max = clip(y_max + extent, split->srcimg_height);
}

static void scope_protect(emap_split *split, ldc_split_mxy *mxy, int *x_len, int *y_len)
{
    int align_x = split->IN_IMG_ALIGN_X;
    int align_y = split->IN_IMG_ALIGN_Y;
    int width = EMAP_ALIGN(split->srcimg_width, align_x);
    int height = EMAP_ALIGN(split->srcimg_height, align_y);
    int start = mxy->x_min;
    int len = *x_len;

    if (start < 0)
    {
        start = 0;
        len = mxy->x_max - start + 1;
        *x_len = EMAP_ALIGN(len, align_x);
        mxy->x_min = 0;
    }
    if (start + len > width)
    {
        *x_len = (width - start) / align_x * align_x;
    }
    start = mxy->y_min;
    len = *y_len;
    if (start < 0)
    {
        start = 0;
        len = mxy->y_max - start + 1;
        *y_len = EMAP_ALIGN(len, align_y);
        mxy->y_min = 0;
    }
    if (start + len > height)
    {
        *y_len = (height - start) / align_y * align_y;
    }
}

static int inv_y_direction_check(emap_split *split, Q15 *mapy, int width, ldc_split_tile_out *tile)
{
    int first = 0;
    int last = 0;
    int num = tile->w - 1;
    Q15 *top;
    Q15 *bottom;
    int i;

    switch (split->ldc_mode)
    {
    case 3:
    case 4:
    case 8:
    case 10:
        return 1;
    case 9:
        return 0;
    default:
        break;
    }
    if (!num)
    {
        return 0;
    }
    top = mapy + tile->y0 * width + tile->x0;
    bottom = top + (tile->h - 1) * width;
    for (i = 0; i < num; i++)
    {
        first += Q15toInt(top[i]);
        last += Q15toInt(bottom[i]);
    }
    return first / num > last / num;
}

static int outside(Q15 value, Q15 min, Q15 max)
{
    return value < min || value >= max;
}

static Q15 neighbour_protect(Q15 value, emap_neighbour *near, Q15 min, Q15 max)
{
    int total = 2;
    int count = 0;
    int left;
    int right;
    int up = 0;
    int down = 0;

    if (value >= min && value < max)
    {
        return value;
    }
    left = (near->x < 1 ? 1 : near->x) - 1;
    right = near->x + 1 <= near->w - 1 ? near->x + 1 : near->w - 1;
    if (near->both == 1)
    {
        up = near->y ? near->x - near->w : near->x;
        down = near->y != near->h - 1 ? near->x + near->w : near->x;
        total = 4;
    }
    count += outside(near->map[left], min, max);
    count += outside(near->map[right], min, max);
    if (total == 4)
    {
        count += outside(near->map[up], min, max);
        count += outside(near->map[down], min, max);
    }
    if (count == total)
    {
        return value;
    }
    value = value < max ? value : max;
    return value < min ? min : value;
}

static void bbox_len_get(emap_split *split, Q15 x_min, Q15 x_max, Q15 y_min, Q15 y_max, ldc_split_mxy *mxy, int *x_len, int *y_len)
{
    int align_x = split->IN_IMG_ALIGN_X;
    int align_y = split->IN_IMG_ALIGN_Y;

    coordinate_align(split, x_min, x_max, y_min, y_max, mxy);
    *x_len = mxy->x_max - mxy->x_min + 1;
    *y_len = mxy->y_max - mxy->y_min + 1;
    *x_len = EMAP_ALIGN(*x_len, align_x);
    *y_len = EMAP_ALIGN(*y_len, align_y);
    scope_protect(split, mxy, x_len, y_len);
}

static void bbox_get(emap_split *split, Q15 x_min, Q15 x_max, Q15 y_min, Q15 y_max, ldc_split_bb *bb)
{
    int align_x = split->IN_IMG_ALIGN_X;
    int align_y = split->IN_IMG_ALIGN_Y;
    int width = EMAP_ALIGN(split->srcimg_width, align_x);
    int height = EMAP_ALIGN(split->srcimg_height, align_y);
    int w = align_x;
    int h = 3 * align_y;
    int x_len = 0;
    int y_len = 0;
    ldc_split_mxy mxy;

    bbox_len_get(split, x_min, x_max, y_min, y_max, &mxy, &x_len, &y_len);
    if ((mxy.x_min || mxy.x_max) && (mxy.y_min || mxy.y_max) && (mxy.x_min != width || mxy.x_max != width) &&
        (mxy.y_min != height || mxy.y_max != height))
    {
        w = x_len > w ? x_len : w;
        h = y_len > h ? y_len : h;
    }
    bb->x = mxy.x_min < width - align_x ? mxy.x_min : width - align_x;
    bb->y = mxy.y_min < height - 3 * align_y ? mxy.y_min : height - 3 * align_y;
    bb->w = w;
    if (h <= mxy.y_max && !bb->y)
    {
        h = h + 2 < split->srcimg_height ? h + 2 : split->srcimg_height;
    }
    bb->h = h;
}

static int bounding_box(emap_split *split, Q15 *mapx, Q15 *mapy, ldc_split_tile_out *tile, ldc_split_bb *bb, emap_minmax *range)
{
    int table_width = split->TABLE_WIDTH_SUBSAMPLE;
    int width = EMAP_ALIGN(split->srcimg_width, split->IN_IMG_ALIGN_X);
    int height = EMAP_ALIGN(split->srcimg_height, split->IN_IMG_ALIGN_Y);
    Q15 x_limit = IntoQ15(width) - 1;
    Q15 y_limit = IntoQ15(height) - 1;
    Q15 width_Q15 = IntoQ15(width);
    Q15 height_Q15 = IntoQ15(height);
    ldc_split_mxy mxy = { 0, 0, 0, 0 };
    int x_len = 0;
    int y_len = 0;
    int shift = 0;
    int x_start = tile->x0;
    int x_end = tile->x1;
    int y_start = tile->y0;
    int y_end = tile->y1;
    emap_minmax most = *range;
    emap_neighbour near_x = { NULL, 0, 0, table_width, split->TABLE_HEIGHT_SUBSAMPLE, 1 };
    emap_neighbour near_y = near_x;
    Q15 line_max;
    Q15 line_min;
    Q15 last;
    Q15 x;
    Q15 y;
    int i;
    int j;

    for (i = y_start; i <= y_end; i++)
    {
        near_x.y = i;
        near_y.y = i;
        near_x.map = mapx + i * table_width;
        near_y.map = mapy + i * table_width;
        line_max = split->line_max[i];
        line_min = split->line_min[i];
        for (j = x_start; j <= x_end; j++)
        {
            near_x.x = j;
            near_y.x = j;
            x = neighbour_protect(near_x.map[j], &near_x, 0, x_limit);
            y = neighbour_protect(near_y.map[j], &near_y, 0, y_limit);
            if (x < width_Q15 && x >= 0 && y >= 0 && y <= height_Q15)
            {
                most.x_max = most.x_max < x ? x : most.x_max;
                most.x_min = most.x_min >= x ? x : most.x_min;
                line_max = line_max < y ? y : line_max;
                line_min = line_min >= y ? y : line_min;
            }
            split->line_max[i] = line_max;
            split->line_min[i] = line_min;
        }
        most.y_max = most.y_max < line_max ? line_max : most.y_max;
        most.y_min = most.y_min >= line_min ? line_min : most.y_min;
    }
    bbox_get(split, most.x_min, most.x_max, most.y_min, most.y_max, bb);
    *range = most;
    last = IntoQ15(bb->y);
    for (i = y_start; i <= y_end; i++)
    {
        line_min = split->line_min[i];
        bbox_len_get(split, EMAP_LEN_MAX, 0, last, split->line_max[i], &mxy, &x_len, &y_len);
        shift = shift < y_len ? y_len : shift;
        last = line_min;
    }
    return shift;
}

static void split_crop(int x_start, int x_end, int y_start, int y_end, ldc_split_tile_out *tile)
{
    tile->x0 = x_start;
    tile->x1 = x_end;
    tile->y0 = y_start;
    tile->y1 = y_end;
    tile->w = x_end - x_start + 1;
    tile->h = y_end - y_start + 1;
}

static void delta_limit(Q15 *x, Q15 *y, emap_delta_limit *limit)
{
    if (*x >= 0 && *x < limit->x_low)
    {
        *x = limit->x_low;
    }
    else if (*x > limit->x_high && *x <= limit->w)
    {
        *x = limit->x_high;
    }
    else if (*x == limit->x_max)
    {
        *x = limit->x_last;
    }
    if (*y >= 0 && *y < limit->y_low)
    {
        *y = limit->y_low;
    }
    else if (*y > limit->y_high && *y <= limit->h)
    {
        *y = limit->y_high;
    }
    else if (*y == limit->y_max)
    {
        *y = limit->y_last;
    }
}

static void position_map_gen(emap_split *split, emap_split_tile *tile, int index, int vertical)
{
    unsigned short *pos;
    int num;
    int len;
    int start;
    int step;
    int shift;
    int total;
    int count;
    int i;
    Q15 step_Q15;
    Q15 now_Q15;

    if (!vertical)
    {
        pos = split->pos_x[index];
        num = tile->tile.w;
        len = split->X_SHIFTTABLEORI_LEN;
        start = split->xOutCropStart;
        step = split->STEPMODNUM;
        shift = split->step_shift_x;
    }
    else
    {
        pos = split->pos_y[index];
        num = tile->tile.h;
        len = split->Y_SHIFTTABLEORI_LEN;
        start = split->yOutCropStart;
        step = split->STEPMODNUM_H;
        shift = split->step_shift_y;
    }
    total = (num - 1) << shift;
    count = num - 1;
    if (num > len)
    {
        count = len - 1;
        num = len;
        step_Q15 = Q15_div(IntoQ15(total), IntoQ15(count));
    }
    else
    {
        step_Q15 = IntoQ15(step);
    }
    pos[0] = start;
    pos[num - 1] = start + total;
    now_Q15 = step_Q15;
    for (i = 1; i < count; i++)
    {
        pos[i] = Q15toInt(now_Q15 >= 0 ? now_Q15 + 16384 : now_Q15 - 16384) / step * step + start;
        now_Q15 += step_Q15;
    }
    for (i = num; i < len; i++)
    {
        pos[i] = pos[num - 1];
    }
}

int emap_split_delta_map(emap_split *split, Q15 *mapx, Q15 *mapy, emap_split_tile *tile, int index)
{
    Q15 *delta_x = tile->delta_mapx_Q15;
    Q15 *delta_y = tile->delta_mapy_Q15;
    int x_len = split->X_SHIFTTABLEORI_LEN;
    int y_len = split->Y_SHIFTTABLEORI_LEN;
    unsigned short *pos_x = split->pos_x[index];
    unsigned short *pos_y = split->pos_y[index];
    int width = split->TABLE_WIDTH_SUBSAMPLE;
    int x0 = tile->tile.x0;
    int y0 = tile->tile.y0;
    int shift_x = split->step_shift_x;
    int shift_y = split->step_shift_y;
    emap_delta_limit limit;
    Q15 x_Q15 = IntoQ15(tile->bb.x);
    Q15 y_Q15 = IntoQ15(tile->bb.y);
    Q15 x = 0;
    Q15 y = 0;
    int offset;
    int i;
    int j;

    limit.w = IntoQ15(tile->bb.w);
    limit.h = IntoQ15(tile->bb.h);
    limit.x_low = IntoQ15(1);
    limit.x_high = IntoQ15(tile->bb.w - 3);
    limit.y_low = IntoQ15(1);
    limit.y_high = IntoQ15(tile->bb.h - 3);
    limit.x_max = split->x_max_Q15;
    limit.y_max = split->y_max_Q15;
    limit.x_last = split->x_last_Q15;
    limit.y_last = split->y_last_Q15;
    if (x_len == 1 || y_len == 1)
    {
        return MI_EPTZ_ERR_INVALID_PARAMETER_MAP_DOWNSAMPLE;
    }
    position_map_gen(split, tile, index, 0);
    position_map_gen(split, tile, index, 1);
    for (i = 0; i < y_len; i++)
    {
        for (j = 0; j < x_len; j++)
        {
            offset = (y0 + (pos_y[i] >> shift_y)) * width + x0 + (pos_x[j] >> shift_x);
            x = Q15_sub(mapx[offset], x_Q15);
            y = Q15_sub(mapy[offset], y_Q15);
            delta_limit(&x, &y, &limit);
            delta_x[i * x_len + j] = x - IntoQ15(pos_x[j]);
            delta_y[i * x_len + j] = y - IntoQ15(pos_y[i]);
        }
    }
    for (i = 1; i <= y_len; i++)
    {
        delta_x[i * x_len - 2] = delta_x[i * x_len - 1];
        delta_y[i * x_len - 2] = delta_y[i * x_len - 1];
        delta_x[i * x_len - 1] = delta_x[i * x_len - 2] - IntoQ15(32);
    }
    pos_x[x_len - 2] = pos_x[x_len - 1];
    pos_x[x_len - 1] += 32;
    return MI_EPTZ_ERR_NONE;
}

int emap_split_delta_map_per_pixel(emap_split *split, Q15 *mapx, Q15 *mapy, emap_split_tile *tile)
{
    Q15 *delta_x = tile->delta_mapx_Q15;
    Q15 *delta_y = tile->delta_mapy_Q15;
    int step = split->STEPMODNUM;
    int width = split->TABLE_WIDTH_SUBSAMPLE;
    int w = tile->tile.w;
    int h = tile->tile.h;
    int x0 = tile->tile.x0;
    int y0 = tile->tile.y0;
    int w_align = (w + 31) & -32;
    int h_align = (h + 1) & -2;
    Q15 x_Q15 = IntoQ15(tile->bb.x);
    Q15 y_Q15 = IntoQ15(tile->bb.y);
    Q15 w_Q15 = IntoQ15(tile->bb.w);
    Q15 h_Q15 = IntoQ15(tile->bb.h);
    Q15 x_low = IntoQ15(1);
    Q15 x_high = IntoQ15(tile->bb.w - 3);
    Q15 y_low = IntoQ15(1);
    Q15 y_high = IntoQ15(tile->bb.h - 3);
    Q15 x;
    Q15 y;
    int i;
    int j;

    for (i = 0; i < h; i++)
    {
        for (j = 0; j < w; j++)
        {
            x = Q15_sub(mapx[(i + y0) * width + j + x0], x_Q15);
            y = Q15_sub(mapy[(i + y0) * width + j + x0], y_Q15);
            if (x >= 0 && x < x_low)
            {
                x = x_low;
            }
            else if (x > x_high && x < w_Q15)
            {
                x = x_high;
            }
            if (y >= 0 && y < y_low)
            {
                y = y_low;
            }
            else if (y > y_high && y < h_Q15)
            {
                y = y_high;
            }
            delta_x[i * w_align + j] = x - IntoQ15(j * step);
            delta_y[i * w_align + j] = y - IntoQ15(i * step);
        }
        for (j = w; j < w_align; j++)
        {
            delta_x[i * w_align + j] = 0;
            delta_y[i * w_align + j] = 0;
        }
    }
    for (i = h; i < h_align; i++)
    {
        for (j = 0; j < w_align; j++)
        {
            delta_x[i * w_align + j] = 0;
            delta_y[i * w_align + j] = 0;
        }
    }
    return MI_EPTZ_ERR_NONE;
}

static void range_reset(emap_split *split, emap_minmax *range, int y_start, int y_end)
{
    int i;

    range->x_max = 0;
    range->y_max = 0;
    range->x_min = EMAP_LEN_MAX;
    range->y_min = EMAP_LEN_MAX;
    for (i = y_start; i <= y_end; i++)
    {
        split->line_max[i] = 0;
        split->line_min[i] = EMAP_LEN_MAX;
    }
}

/* 0: done, 1: a column does not fit with this number of sections, 2: too many tiles */
static int find_vertical(emap_split *split, Q15 *mapx, Q15 *mapy, int shift_limit, int section_num, emap_split_tile *tiles, int grid_width_limit)
{
    int deb_state = split->deb_state;
    int step = split->STEPMODNUM;
    int table_width = split->TABLE_WIDTH_SUBSAMPLE;
    int last_line = split->TABLE_HEIGHT_SUBSAMPLE - 1;
    int hw_limit = split->HW_LIMIT_WIDTH;
    int out_limit = split->OUT_LIMIT_WIDTH;
    int section_height = (last_line + (section_num >> 1)) / section_num;
    int tile_num = 0;
    int column_step;
    int section;
    int y_start;
    int y_end;
    int x_start;
    int x_part;
    int x_end;
    int grid_num;
    int shift;
    int inv_y;
    int fit;
    int good_shift = 0;
    int good_inv_y = 0;
    ldc_split_bb bb;
    ldc_split_bb good_bb = { 0, 0, 0, 0 };
    ldc_split_tile_out part;
    emap_minmax range;
    emap_split_tile *tile;

    section_height -= section_height % 2;
    if (step == 16 || step == 32 || step == 64)
    {
        column_step = 1;
    }
    else
    {
        column_step = 16 / step;
        if (column_step * step != 16)
        {
            puts("Invalid grid size.");
        }
    }
    range.x_max = 0;
    range.y_max = 0;
    range.x_min = EMAP_LEN_MAX;
    range.y_min = EMAP_LEN_MAX;
    for (section = 0; section < section_num; section++)
    {
        y_start = section * section_height;
        y_end = section == section_num - 1 ? last_line : y_start + section_height;
        range_reset(split, &range, y_start, y_end);
        x_start = 0;
        x_part = 0;
        x_end = column_step;
        while (x_end < table_width)
        {
            split_crop(x_part, x_end, y_start, y_end, &part);
            shift = bounding_box(split, mapx, mapy, &part, &bb, &range);
            split_crop(x_start, x_end, y_start, y_end, &part);
            inv_y = inv_y_direction_check(split, mapy, table_width, &part);
            grid_num = x_end - x_start;
            fit = bb.w <= hw_limit && shift <= shift_limit && grid_num < grid_width_limit && grid_num * step < out_limit &&
                  (inv_y != 1 || bb.h <= shift_limit);
            if (fit && x_end != table_width - 1)
            {
                good_bb = bb;
                good_shift = shift;
                good_inv_y = inv_y;
                x_end += column_step;
                x_part = x_end;
                continue;
            }
            if (!fit)
            {
                x_part = x_end - column_step;
                bb = good_bb;
                shift = good_shift;
                inv_y = good_inv_y;
            }
            else
            {
                x_part = x_end;
            }
            if (x_start >= x_part || bb.w > hw_limit)
            {
                return 1;
            }
            grid_num = x_part - x_start;
            if (shift > shift_limit || grid_num >= grid_width_limit || grid_num * step >= out_limit || (inv_y == 1 && bb.h > shift_limit))
            {
                return 1;
            }
            tile = &tiles[tile_num];
            tile->tile.x0 = x_start;
            tile->tile.y0 = y_start;
            tile->tile.x1 = x_part;
            tile->tile.y1 = y_end;
            tile->tile.w = grid_num + 1;
            tile->tile.h = y_end - y_start + 1;
            tile->bb = bb;
            tile->max_y_shift = shift;
            tile->tile.min_in_line = 0;
            tile->tile.min_out_line = 0;
            tile->tile.inv_y_dir = 0;
            if (deb_state & 0x40)
            {
                printf("[debug] ldc_split_find_vertical(), tile index = %d\n", tile_num);
                printf("[debug] ldc_split_find_vertical(), ptile[k].tile.x0 = %d\n", tile->tile.x0);
                printf("[debug] ldc_split_find_vertical(), ptile[k].tile.y0 = %d\n", tile->tile.y0);
                printf("[debug] ldc_split_find_vertical(), ptile[k].tile.x1 = %d\n", tile->tile.x1);
                printf("[debug] ldc_split_find_vertical(), ptile[k].tile.y1 = %d\n", tile->tile.y1);
                printf("[debug] ldc_split_find_vertical(), ptile[k].tile.w = %d\n", tile->tile.w);
                printf("[debug] ldc_split_find_vertical(), ptile[k].tile.h = %d\n", tile->tile.h);
                printf("[debug] ldc_split_find_vertical(), ptile[k].bb.x = %d\n", tile->bb.x);
                printf("[debug] ldc_split_find_vertical(), ptile[k].bb.y = %d\n", tile->bb.y);
                printf("[debug] ldc_split_find_vertical(), ptile[k].bb.w = %d\n", tile->bb.w);
                printf("[debug] ldc_split_find_vertical(), ptile[k].bb.h = %d\n", tile->bb.h);
                printf("[debug] ldc_split_find_vertical(), y_max_shift_frame = %d\n", shift);
                printf("[debug] ldc_split_find_vertical(), out_tile_width = %d\n", grid_num * step);
                printf("[debug] ldc_split_find_vertical(), i_end - i_start = %d\n", grid_num);
                printf("[debug] ldc_split_find_vertical(), inv_y_direction_f = %d\n", inv_y);
                printf("[debug] ldc_split_find_vertical(), HW_LIMIT_Y_SHIFT = %d\n", shift_limit);
                printf("[debug] ldc_split_find_vertical(), HW_LIMIT_WIDTH = %d\n", hw_limit);
                printf("[debug] ldc_split_find_vertical(), OUT_LIMIT_WIDTH = %d\n", out_limit);
                printf("[debug] ldc_split_find_vertical(), OUT_GRID_WIDTH_LIMIT = %d\n", grid_width_limit);
            }
            range_reset(split, &range, y_start, y_end);
            tile_num++;
            if (tile_num >= EMAP_MAX_TILE)
            {
                puts("Over max tile number");
                return 2;
            }
            if (fit)
            {
                break;
            }
            x_start = x_part;
        }
    }
    split->tile_num = tile_num;
    return 0;
}

static int iterative_find(emap_split *split, Q15 *mapx, Q15 *mapy, int shift_limit, int section_num, emap_split_tile *tiles, int grid_width_limit)
{
    int ret;
    int i;

    for (i = section_num; i != section_num + EMAP_RETRY; i++)
    {
        ret = find_vertical(split, mapx, mapy, shift_limit, i, tiles, grid_width_limit);
        if (ret == 2)
        {
            return MI_EPTZ_ERR_LDC_OVER_MAX_TILE_NUMBER;
        }
        if (!ret)
        {
            return MI_EPTZ_ERR_NONE;
        }
    }
    return MI_EPTZ_ERR_LDC_SPLIT_ITERATIVE_FIND;
}

int emap_split_process(emap_split *split, Q15 *mapx, Q15 *mapy)
{
    emap_data *data = (emap_data *)((char *)split - offsetof(emap_data, split));
    emap_config_param *config = &data->para.config;
    eis_even_split_info *info;
    eis_split_cfg cfg;
    eis_point *box;
    emap_split_tile *tile;
    unsigned int delta_offset = 0;
    int deb_state = split->deb_state;
    int ret;
    int i;

    if (!config->ldc_eis_split)
    {
        ret = iterative_find(split, mapx, mapy, split->reg_in_buf_deep - 1, split->tile_vertical_section_num, split->ptile, config->table_width);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            puts("LDC split iterative find error : too many tiles.");
            return ret;
        }
    }
    else if (config->ldc_eis_split == 1)
    {
        info = data->peis_split;
        cfg.pteptzData = (eptz_data *)data;
        init_eis_split_cfg(&cfg);
        eis_evenly_split_method(info, &cfg);
        if (info->iSplitNum > EMAP_MAX_TILE)
        {
            puts("LDC split iterative find error : too many tiles.");
            return MI_EPTZ_ERR_EIS_SPLIT_TILE_NUM;
        }
        for (i = 0; i < info->iSplitNum; i++)
        {
            tile = &split->ptile[i];
            box = info->astTile[i].stTile.astPoint;
            tile->tile.x0 = box[0].iX;
            tile->tile.y0 = box[0].iY;
            tile->tile.x1 = box[3].iX - 1;
            tile->tile.y1 = box[3].iY - 1;
            tile->tile.w = box[3].iX - box[1].iX;
            tile->tile.h = box[3].iY - box[2].iY;
            box = info->astTile[i].stBoundingBox.astPoint;
            tile->bb.x = box[0].iX;
            tile->bb.y = box[0].iY;
            tile->bb.w = box[3].iX - box[1].iX;
            tile->bb.h = box[3].iY - box[2].iY;
            tile->max_y_shift = info->astTile[i].iMaxYShift;
        }
        split->tile_num = info->iSplitNum;
    }
    else
    {
        puts("Invalid ldc_eis_split flag.");
        return MI_EPTZ_ERR_EIS_SPLIT_FLAG;
    }
    if (deb_state & 0x20)
    {
        printf("[debug] ldc_split_process(), ldc_data->tile_num = %d\n", split->tile_num);
    }
    for (i = 0; i < split->tile_num; i++)
    {
        tile = &split->ptile[i];
        tile->scale_x = 1;
        tile->scale_y = 1;
        tile->scale_tile = tile->tile;
        tile->delta_offset = delta_offset;
        if (!config->table_mode)
        {
            tile->delta_size = split->X_SHIFTTABLEORI_LEN * split->Y_SHIFTTABLEORI_LEN * 4;
        }
        else
        {
            tile->delta_width = (tile->tile.w + 31) & -32;
            tile->delta_height = (tile->tile.h + 1) & -2;
            tile->delta_size = tile->delta_width * tile->delta_height * 4;
        }
        tile->mask_offset = i * 256;
        tile->mask_size = 256;
        delta_offset += tile->delta_size;
    }
    return MI_EPTZ_ERR_NONE;
}
