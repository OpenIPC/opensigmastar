#include <stdio.h>
#include "eptz.h"
#include "ldc_split.h"

#define LDC_Q15_MAX 0x7fffffff
#define LDC_MAX_TILE_NUM 650
#define LDC_MAX(a, b) (((a) < (b)) ? (b) : (a))
#define LDC_MIN(a, b) (((a) >= (b)) ? (b) : (a))

void ldc_split_init(ldc_split_handle *aptldc_split_handle, void *aptldc_data)
{
    eptz_data *pteptz_data = (eptz_data *)aptldc_data;
    mi_eptz_para *pteptz_para = &pteptz_data->para;

    aptldc_split_handle->ldc_mode = pteptz_para->ptconfig_para->ldc_mode;
    aptldc_split_handle->var.TABLE_WIDTH = pteptz_data->out_table.ulwidth;
    aptldc_split_handle->var.TABLE_HEIGHT = pteptz_data->out_table.ulheight;
    aptldc_split_handle->var.TABLE_WIDTH_SUBSAMPLE = pteptz_data->out_tile.out_width_tile;
    aptldc_split_handle->var.TABLE_HEIGHT_SUBSAMPLE = pteptz_data->out_tile.out_height_tile;
    aptldc_split_handle->var.TILE_WIDTH = 128;
    aptldc_split_handle->var.TILE_HEIGHT = 128;
    aptldc_split_handle->var.X_SHIFTTABLEORI_LEN = 42;
    aptldc_split_handle->var.Y_SHIFTTABLEORI_LEN = 32;
    aptldc_split_handle->var.STEPMODNUM = pteptz_data->out_tile.tile_size;
    aptldc_split_handle->var.xOutCropStart = 0;
    aptldc_split_handle->var.yOutCropStart = 0;
    aptldc_split_handle->var.reg_fb_mode = pteptz_para->ptconfig_para->hw_mode;
    if (aptldc_split_handle->var.reg_fb_mode == 0)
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
    aptldc_split_handle->var.DeltaX_base = 4;
    aptldc_split_handle->var.DeltaY_base = 4;
    aptldc_split_handle->var.Extent_Pixel = 2;
    aptldc_split_handle->var.ALIGN_OFFSET_X = 32;
    aptldc_split_handle->var.ALIGN_OFFSET_Y = 2;
    aptldc_split_handle->var.SRC_IMG_ALIGN_X = 32;
    aptldc_split_handle->var.SRC_IMG_ALIGN_Y = 2;
    aptldc_split_handle->var.IMAGE_FORMAT = 0;
    aptldc_split_handle->var.xscale = 1;
    aptldc_split_handle->var.yscale = 1;
    aptldc_split_handle->var.mask_en = 1;
    aptldc_split_handle->var.ldc_outcrop_en = 1;
    aptldc_split_handle->var.OUT_LIMIT_WIDTH = 2048;
    aptldc_split_handle->src_img.srcimg_width = pteptz_data->src_img.ulwidth;
    aptldc_split_handle->src_img.srcimg_height = pteptz_data->src_img.ulheight;
    aptldc_split_handle->tile_num = LDC_MAX_TILE_NUM;
    if (pteptz_para->rotate < 23)
    {
        aptldc_split_handle->tile_vertical_section_num = 1;
    }
    else if (pteptz_para->rotate < 36)
    {
        aptldc_split_handle->tile_vertical_section_num = 2;
    }
    else if (pteptz_para->rotate < 146)
    {
        aptldc_split_handle->tile_vertical_section_num = 3;
    }
    else if (pteptz_para->rotate < 159)
    {
        aptldc_split_handle->tile_vertical_section_num = 2;
    }
    else if (pteptz_para->rotate < 203)
    {
        aptldc_split_handle->tile_vertical_section_num = 1;
    }
    else if (pteptz_para->rotate < 216)
    {
        aptldc_split_handle->tile_vertical_section_num = 2;
    }
    else if (pteptz_para->rotate < 326)
    {
        aptldc_split_handle->tile_vertical_section_num = 3;
    }
    else if (pteptz_para->rotate < 339)
    {
        aptldc_split_handle->tile_vertical_section_num = 2;
    }
    else
    {
        aptldc_split_handle->tile_vertical_section_num = 1;
    }
}

void ldc_split_coordination_align(ldc_split_handle *aptldc_split_data, Q15 min_x_Q15, Q15 max_x_Q15, Q15 min_y_Q15, Q15 max_y_Q15, ldc_split_mxy *mxy)
{
    ldc_split_handle *ldc_data = aptldc_split_data;
    int x_min, y_min;
    int Extent_Pixel_POSITIVE, Extent_Pixel_NEGATIVE;
    int ALIGN_OFFSET_X;
    int ALIGN_OFFSET_Y;
    int max_x, max_y;
    int min_x, min_y;

    Extent_Pixel_POSITIVE = ldc_data->var.Extent_Pixel;
    Extent_Pixel_NEGATIVE = Extent_Pixel_POSITIVE - 1;
    ALIGN_OFFSET_X = ldc_data->var.ALIGN_OFFSET_X;
    ALIGN_OFFSET_Y = ldc_data->var.ALIGN_OFFSET_Y;
    min_x = Q15toInt(min_x_Q15);
    min_y = Q15toInt(min_y_Q15);
    max_x = Q15toInt(max_x_Q15);
    max_y = Q15toInt(max_y_Q15);
    x_min = min_x - Extent_Pixel_NEGATIVE;
    min_x = x_min - x_min % ALIGN_OFFSET_X;
    max_x = max_x + Extent_Pixel_POSITIVE;
    y_min = min_y - Extent_Pixel_NEGATIVE - 3;
    min_y = y_min - y_min % ALIGN_OFFSET_Y;
    max_y = max_y + Extent_Pixel_POSITIVE;
    min_x = (min_x < 0) ? 0 : min_x;
    min_y = (min_y < 0) ? 0 : min_y;
    max_x = (max_x < 0) ? 0 : max_x;
    max_y = (max_y < 0) ? 0 : max_y;
    mxy->x_min = LDC_MIN(min_x, ldc_data->src_img.srcimg_width);
    mxy->y_min = LDC_MIN(min_y, ldc_data->src_img.srcimg_height);
    mxy->x_max = LDC_MIN(max_x, ldc_data->src_img.srcimg_width);
    mxy->y_max = LDC_MIN(max_y, ldc_data->src_img.srcimg_height);
}

void ldc_split_scope_protect(ldc_split_handle *aptldc_split_data, ldc_split_mxy *mxy, int *raw_x_len, int *raw_y_len)
{
    int SRC_IMG_ALIGN_X;
    int SRC_IMG_ALIGN_Y;
    int src_w;
    int src_h;
    int x_len;
    int y_len;
    int x_min, x_max, y_min, y_max;
    ldc_split_handle *ldc_data = aptldc_split_data;

    SRC_IMG_ALIGN_X = ldc_data->var.SRC_IMG_ALIGN_X;
    SRC_IMG_ALIGN_Y = ldc_data->var.SRC_IMG_ALIGN_Y;
    src_w = ldc_data->src_img.srcimg_width;
    src_h = ldc_data->src_img.srcimg_height;
    x_len = *raw_x_len;
    y_len = *raw_y_len;
    x_min = mxy->x_min;
    x_max = mxy->x_max;
    y_min = mxy->y_min;
    y_max = mxy->y_max;
    if (x_min < 0)
    {
        x_min = 0;
        x_len = x_max - x_min + 1;
        *raw_x_len = x_len + (SRC_IMG_ALIGN_X - x_len % SRC_IMG_ALIGN_X);
        mxy->x_min = x_min;
    }
    if (x_min + x_len > src_w)
    {
        x_len = src_w - x_min;
        *raw_x_len = x_len - x_len % SRC_IMG_ALIGN_X;
    }
    if (y_min < 0)
    {
        y_min = 0;
        y_len = y_max - y_min + 1;
        *raw_y_len = y_len + (SRC_IMG_ALIGN_Y - y_len % SRC_IMG_ALIGN_Y);
        mxy->y_min = y_min;
    }
    if (y_min + y_len > src_h)
    {
        y_len = src_h - y_min;
        *raw_y_len = y_len - y_len % SRC_IMG_ALIGN_Y;
    }
}

BOOL ldc_split_inv_y_direction_check(ldc_split_handle *aptldc_split_data, Q15 *disp_mapy_Q15, int almapy_width, ldc_split_tile_out *aptile)
{
    long int y_index_st_sum = 0;
    long int y_index_end_sum = 0;
    int i;
    int y_index_st;
    int y_index_end;
    int i_st, j_st, w, h;
    int dwidth;
    int ldc_mode;
    int table_width;
    BOOL inv_y_direction_f = 0;
    Q15 *pfdisp_mapy_Q15;
    Q15 *pfdisp_mapy_end_Q15;
    ldc_split_handle *ldc_data = aptldc_split_data;

    i_st = aptile->x0;
    j_st = aptile->y0;
    w = aptile->w - 1;
    h = aptile->h - 1;
    dwidth = almapy_width;
    pfdisp_mapy_Q15 = disp_mapy_Q15 + j_st * dwidth + i_st;
    pfdisp_mapy_end_Q15 = pfdisp_mapy_Q15 + h * dwidth;
    ldc_mode = ldc_data->ldc_mode;
    if (ldc_mode == LDC_MODE_2P_CM || ldc_mode == LDC_MODE_2P_DM || ldc_mode == LDC_MODE_1P_CM || ldc_mode == LDC_MODE_1P_DM)
    {
        table_width = ldc_data->var.TABLE_WIDTH;
        inv_y_direction_f = (table_width <= 640) ? 1 : 0;
    }
    else
    {
        for (i = 0; i < w; i++)
        {
            y_index_st_sum += Q15toInt(pfdisp_mapy_Q15[i]);
            y_index_end_sum += Q15toInt(pfdisp_mapy_end_Q15[i]);
        }
        if (w != 0)
        {
            y_index_st = y_index_st_sum / w;
            y_index_end = y_index_end_sum / w;
            if (y_index_end - y_index_st < 0)
            {
                inv_y_direction_f = 1;
            }
        }
    }

    return inv_y_direction_f;
}

void ldc_split_bounding_box(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile_out *aptile, ldc_split_bb *bb)
{
    int dwidth;
    int i, j;
    Q15 bb_max_x_Q15, bb_min_x_Q15, bb_max_y_Q15, bb_min_y_Q15;
    Q15 src_w_Q15, src_h_Q15;
    Q15 x_Q15, y_Q15;
    Q15 *pfmapx_Q15 = disp_mapx_Q15;
    Q15 *pfmapy_Q15 = disp_mapy_Q15;
    int SRC_IMG_ALIGN_X;
    int SRC_IMG_ALIGN_Y;
    int raw_x_len = 0;
    int raw_y_len = 0;
    int bb_w_min;
    int bb_h_min;
    ldc_split_handle *ldc_data = aptldc_split_data;
    ldc_split_mxy bb_mxy;
    int i_start;
    int i_end;
    int j_start;
    int j_end;
    int src_w;
    int src_h;

    dwidth = ldc_data->var.TABLE_WIDTH_SUBSAMPLE;
    SRC_IMG_ALIGN_X = ldc_data->var.SRC_IMG_ALIGN_X;
    SRC_IMG_ALIGN_Y = ldc_data->var.SRC_IMG_ALIGN_Y;
    src_w = ldc_data->src_img.srcimg_width;
    src_h = ldc_data->src_img.srcimg_height;
    src_w_Q15 = IntoQ15(src_w);
    src_h_Q15 = IntoQ15(src_h);
    bb_w_min = SRC_IMG_ALIGN_X;
    bb_h_min = SRC_IMG_ALIGN_Y * 3;
    i_start = aptile->x0;
    i_end = aptile->x1;
    j_start = aptile->y0;
    j_end = aptile->y1;
    bb_max_x_Q15 = 0;
    bb_max_y_Q15 = 0;
    bb_min_x_Q15 = LDC_Q15_MAX;
    bb_min_y_Q15 = LDC_Q15_MAX;
    for (j = j_start; j <= j_end; j++)
    {
        for (i = i_start; i <= i_end; i++)
        {
            x_Q15 = pfmapx_Q15[j * dwidth + i];
            y_Q15 = pfmapy_Q15[j * dwidth + i];
            if (x_Q15 >= 0 && x_Q15 < src_w_Q15 && y_Q15 >= 0 && y_Q15 < src_h_Q15)
            {
                bb_max_x_Q15 = LDC_MAX(bb_max_x_Q15, x_Q15);
                bb_min_x_Q15 = LDC_MIN(bb_min_x_Q15, x_Q15);
                bb_max_y_Q15 = LDC_MAX(bb_max_y_Q15, y_Q15);
                bb_min_y_Q15 = LDC_MIN(bb_min_y_Q15, y_Q15);
            }
        }
    }
    ldc_split_coordination_align(ldc_data, bb_min_x_Q15, bb_max_x_Q15, bb_min_y_Q15, bb_max_y_Q15, &bb_mxy);
    raw_x_len = bb_mxy.x_max - bb_mxy.x_min + 1;
    raw_y_len = bb_mxy.y_max - bb_mxy.y_min + 1;
    raw_x_len = raw_x_len + (SRC_IMG_ALIGN_X - raw_x_len % SRC_IMG_ALIGN_X) % SRC_IMG_ALIGN_X;
    raw_y_len = raw_y_len + (SRC_IMG_ALIGN_Y - raw_y_len % SRC_IMG_ALIGN_Y) % SRC_IMG_ALIGN_Y;
    ldc_split_scope_protect(ldc_data, &bb_mxy, &raw_x_len, &raw_y_len);
    if ((bb_mxy.x_min == 0 && bb_mxy.x_max == 0) || (bb_mxy.y_min == 0 && bb_mxy.y_max == 0)
        || (bb_mxy.x_min == src_w && bb_mxy.x_max == src_w)
        || (bb_mxy.y_min == src_h && bb_mxy.y_max == src_h))
    {
        raw_x_len = bb_w_min;
        raw_y_len = bb_h_min;
    }
    else
    {
        raw_x_len = LDC_MAX(raw_x_len, bb_w_min);
        raw_y_len = LDC_MAX(raw_y_len, bb_h_min);
    }
    bb_mxy.x_min = LDC_MIN(bb_mxy.x_min, src_w - bb_w_min);
    bb_mxy.y_min = LDC_MIN(bb_mxy.y_min, src_h - bb_h_min);
    bb->x = bb_mxy.x_min;
    bb->y = bb_mxy.y_min;
    bb->w = raw_x_len;
    bb->h = raw_y_len;
    if (raw_y_len - bb_mxy.y_max <= 0 && bb_mxy.y_min == 0)
    {
        raw_y_len = raw_y_len + 2;
        bb->h = LDC_MIN(raw_y_len, ldc_data->src_img.srcimg_height);
    }
}

int ldc_split_yshift(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile_out *aptile, ldc_split_bb *bb)
{
    int dwidth;
    int i, j;
    Q15 yshift_max_x_Q15, yshift_min_x_Q15, yshift_max_y_Q15, yshift_min_y_Q15;
    Q15 pre_yshift_min_y_Q15;
    Q15 x_Q15, y_Q15;
    Q15 *pfmapx_Q15 = disp_mapx_Q15;
    Q15 *pfmapy_Q15 = disp_mapy_Q15;
    int SRC_IMG_ALIGN_X;
    int SRC_IMG_ALIGN_Y;
    int raw_x_len = 0;
    int raw_y_len = 0;
    int max_y_shift = 0;
    ldc_split_handle *ldc_data = aptldc_split_data;
    ldc_split_mxy yshift_mxy = {0};
    int i_start;
    int i_end;
    int j_start;
    int j_end;

    dwidth = ldc_data->var.TABLE_WIDTH_SUBSAMPLE;
    SRC_IMG_ALIGN_X = ldc_data->var.SRC_IMG_ALIGN_X;
    SRC_IMG_ALIGN_Y = ldc_data->var.SRC_IMG_ALIGN_Y;
    i_start = aptile->x0;
    i_end = aptile->x1;
    j_start = aptile->y0;
    j_end = aptile->y1;
    pre_yshift_min_y_Q15 = IntoQ15(bb->y);
    for (j = j_start; j <= j_end; j++)
    {
        yshift_max_x_Q15 = 0;
        yshift_max_y_Q15 = 0;
        yshift_min_x_Q15 = LDC_Q15_MAX;
        yshift_min_y_Q15 = LDC_Q15_MAX;
        for (i = i_start; i <= i_end; i++)
        {
            x_Q15 = pfmapx_Q15[j * dwidth + i];
            y_Q15 = pfmapy_Q15[j * dwidth + i];
            yshift_max_x_Q15 = LDC_MAX(yshift_max_x_Q15, x_Q15);
            yshift_min_x_Q15 = LDC_MIN(yshift_min_x_Q15, x_Q15);
            yshift_max_y_Q15 = LDC_MAX(yshift_max_y_Q15, y_Q15);
            yshift_min_y_Q15 = LDC_MIN(yshift_min_y_Q15, y_Q15);
        }
        ldc_split_coordination_align(ldc_data, yshift_min_x_Q15, yshift_max_x_Q15, pre_yshift_min_y_Q15, yshift_max_y_Q15, &yshift_mxy);
        raw_x_len = yshift_mxy.x_max - yshift_mxy.x_min + 1;
        raw_y_len = yshift_mxy.y_max - yshift_mxy.y_min + 1;
        raw_x_len = raw_x_len + (SRC_IMG_ALIGN_X - raw_x_len % SRC_IMG_ALIGN_X) % SRC_IMG_ALIGN_X;
        raw_y_len = raw_y_len + (SRC_IMG_ALIGN_Y - raw_y_len % SRC_IMG_ALIGN_Y) % SRC_IMG_ALIGN_Y;
        ldc_split_scope_protect(ldc_data, &yshift_mxy, &raw_x_len, &raw_y_len);
        max_y_shift = LDC_MAX(max_y_shift, raw_y_len);
        pre_yshift_min_y_Q15 = yshift_min_y_Q15;
    }
    if (yshift_mxy.y_min == 0)
    {
        max_y_shift = max_y_shift + 3;
        max_y_shift = max_y_shift + max_y_shift % SRC_IMG_ALIGN_Y;
    }

    return max_y_shift;
}

void ldc_split_crop(int i_start, int i_end, int j_start, int j_end, ldc_split_tile_out *ptile)
{
    ptile->x0 = i_start;
    ptile->x1 = i_end;
    ptile->y0 = j_start;
    ptile->y1 = j_end;
    ptile->w = i_end - i_start + 1;
    ptile->h = j_end - j_start + 1;
}

int ldc_split_map_downsample(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile *aptile)
{
    int err_state = MI_EPTZ_ERR_NONE;
    Q15 *pfdisp_mapx_Q15 = disp_mapx_Q15;
    Q15 *pfdisp_mapy_Q15 = disp_mapy_Q15;
    Q15 *delta_mapx_Q15 = aptile->delta_mapx_Q15;
    Q15 *delta_mapy_Q15 = aptile->delta_mapy_Q15;
    unsigned short *posi_mapx = aptile->posi_mapx;
    unsigned short *posi_mapy = aptile->posi_mapy;
    ldc_split_handle *ldc_data = aptldc_split_data;
    int k;
    int m;
    int xOutCropStart = ldc_data->var.xOutCropStart;
    int yOutCropStart = ldc_data->var.yOutCropStart;
    int X_SHIFTTABLEORI_LEN = ldc_data->var.X_SHIFTTABLEORI_LEN;
    int Y_SHIFTTABLEORI_LEN = ldc_data->var.Y_SHIFTTABLEORI_LEN;
    int STEPMODNUM = ldc_data->var.STEPMODNUM;
    int TILE_WIDTH = aptile->tile.w;
    int TILE_HEIGHT = aptile->tile.h;
    int table_width_grid = ldc_data->var.TABLE_WIDTH_SUBSAMPLE;
    int MAP_X_NUM;
    int MAP_Y_NUM;
    Q15 X_Step_Q15;
    Q15 Y_Step_Q15;
    Q15 x_in_Q15;
    Q15 y_in_Q15;
    int Step_now;
    int x_out;
    int y_out;
    int mapx_indx;
    int i_start = aptile->tile.x0;
    int j_start = aptile->tile.y0;
    Q15 bb_x_start_Q15 = IntoQ15(aptile->bb.x);
    Q15 bb_y_start_Q15 = IntoQ15(aptile->bb.y);
    Q15 bb_w_Q15 = IntoQ15(aptile->bb.w);
    Q15 bb_h_Q15 = IntoQ15(aptile->bb.h);
    Q15 x_in_min_Q15 = IntoQ15(1);
    Q15 x_in_max_Q15 = IntoQ15(aptile->bb.w - 3);
    Q15 y_in_min_Q15 = IntoQ15(1);
    Q15 y_in_max_Q15 = IntoQ15(aptile->bb.h - 3);

    if (X_SHIFTTABLEORI_LEN == 1)
    {
        return MI_EPTZ_ERR_INVALID_PARAMETER_MAP_DOWNSAMPLE;
    }
    if (TILE_WIDTH > X_SHIFTTABLEORI_LEN)
    {
        MAP_X_NUM = X_SHIFTTABLEORI_LEN;
        X_Step_Q15 = Q15_div(IntoQ15((TILE_WIDTH - 1) * STEPMODNUM), IntoQ15(MAP_X_NUM - 1));
    }
    else
    {
        MAP_X_NUM = TILE_WIDTH;
        X_Step_Q15 = IntoQ15(STEPMODNUM);
    }
    posi_mapx[0] = xOutCropStart;
    posi_mapx[MAP_X_NUM - 1] = (TILE_WIDTH - 1) * STEPMODNUM + xOutCropStart;
    x_in_Q15 = X_Step_Q15;
    for (k = 1; k < MAP_X_NUM - 1; k++)
    {
        Step_now = (x_in_Q15 >= 0) ? Q15toInt(x_in_Q15 + 0x4000) : Q15toInt(x_in_Q15 - 0x4000);
        Step_now = Step_now - Step_now % STEPMODNUM;
        posi_mapx[k] = Step_now + xOutCropStart;
        x_in_Q15 += X_Step_Q15;
    }
    for (k = MAP_X_NUM; k < X_SHIFTTABLEORI_LEN; k++)
    {
        posi_mapx[k] = posi_mapx[MAP_X_NUM - 1];
    }
    if (Y_SHIFTTABLEORI_LEN == 1)
    {
        return MI_EPTZ_ERR_INVALID_PARAMETER_MAP_DOWNSAMPLE;
    }
    if (TILE_HEIGHT > Y_SHIFTTABLEORI_LEN)
    {
        MAP_Y_NUM = Y_SHIFTTABLEORI_LEN;
        Y_Step_Q15 = Q15_div(IntoQ15((TILE_HEIGHT - 1) * STEPMODNUM), IntoQ15(MAP_Y_NUM - 1));
    }
    else
    {
        MAP_Y_NUM = TILE_HEIGHT;
        Y_Step_Q15 = IntoQ15(STEPMODNUM);
    }
    posi_mapy[0] = yOutCropStart;
    posi_mapy[MAP_Y_NUM - 1] = (TILE_HEIGHT - 1) * STEPMODNUM + yOutCropStart;
    y_in_Q15 = Y_Step_Q15;
    for (k = 1; k < MAP_Y_NUM - 1; k++)
    {
        Step_now = (y_in_Q15 >= 0) ? Q15toInt(y_in_Q15 + 0x4000) : Q15toInt(y_in_Q15 - 0x4000);
        Step_now = Step_now - Step_now % STEPMODNUM;
        posi_mapy[k] = Step_now + yOutCropStart;
        y_in_Q15 += Y_Step_Q15;
    }
    for (k = MAP_Y_NUM; k < Y_SHIFTTABLEORI_LEN; k++)
    {
        posi_mapy[k] = posi_mapy[MAP_Y_NUM - 1];
    }
    for (k = 0; k < Y_SHIFTTABLEORI_LEN; k++)
    {
        y_out = posi_mapy[k] / STEPMODNUM;
        y_out = y_out + j_start;
        for (m = 0; m < X_SHIFTTABLEORI_LEN; m++)
        {
            x_out = posi_mapx[m] / STEPMODNUM;
            x_out = x_out + i_start;
            mapx_indx = y_out * table_width_grid + x_out;
            x_in_Q15 = pfdisp_mapx_Q15[mapx_indx];
            y_in_Q15 = pfdisp_mapy_Q15[mapx_indx];
            x_in_Q15 = Q15_sub(x_in_Q15, bb_x_start_Q15);
            y_in_Q15 = Q15_sub(y_in_Q15, bb_y_start_Q15);
            if (x_in_Q15 >= 0 && x_in_Q15 < x_in_min_Q15)
            {
                x_in_Q15 = x_in_min_Q15;
            }
            else if (x_in_Q15 > x_in_max_Q15 && x_in_Q15 < bb_w_Q15)
            {
                x_in_Q15 = x_in_max_Q15;
            }
            if (y_in_Q15 >= 0 && y_in_Q15 < y_in_min_Q15)
            {
                y_in_Q15 = y_in_min_Q15;
            }
            else if (y_in_Q15 > y_in_max_Q15 && y_in_Q15 < bb_h_Q15)
            {
                y_in_Q15 = y_in_max_Q15;
            }
            delta_mapx_Q15[k * X_SHIFTTABLEORI_LEN + m] = x_in_Q15 - IntoQ15(posi_mapx[m]);
            delta_mapy_Q15[k * X_SHIFTTABLEORI_LEN + m] = y_in_Q15 - IntoQ15(posi_mapy[k]);
        }
    }
    for (k = 0; k < Y_SHIFTTABLEORI_LEN; k++)
    {
        mapx_indx = (k + 1) * X_SHIFTTABLEORI_LEN - 1;
        delta_mapx_Q15[mapx_indx - 1] = delta_mapx_Q15[mapx_indx];
        delta_mapy_Q15[mapx_indx - 1] = delta_mapy_Q15[mapx_indx];
        delta_mapx_Q15[mapx_indx] = delta_mapx_Q15[mapx_indx] - IntoQ15(32);
    }
    posi_mapx[X_SHIFTTABLEORI_LEN - 2] = posi_mapx[X_SHIFTTABLEORI_LEN - 1];
    posi_mapx[X_SHIFTTABLEORI_LEN - 1] = posi_mapx[X_SHIFTTABLEORI_LEN - 1] + 32;

    return err_state;
}

char ldc_split_find_vertical(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, int HW_LIMIT_Y_SHIFT, int VERTICAL_SECTION, ldc_split_tile *aptile)
{
    BOOL inv_y_direction_f;
    int HW_LIMIT_WIDTH;
    int OUT_LIMIT_WIDTH;
    int y_max_shift_frame;
    int table_width_grid;
    int table_height_grid;
    int grid_x_size;
    ldc_split_tile *ptile = aptile;
    ldc_split_handle *ldc_data = aptldc_split_data;
    int k;
    int y_str, y_end;
    int i_start, i_end;
    int out_tile_width;
    ldc_split_bb bb;
    ldc_split_tile_out tile;
    int vertical_section;
    int y_step;

    table_width_grid = ldc_data->var.TABLE_WIDTH_SUBSAMPLE;
    table_height_grid = ldc_data->var.TABLE_HEIGHT_SUBSAMPLE;
    grid_x_size = ldc_data->var.STEPMODNUM;
    HW_LIMIT_WIDTH = ldc_data->var.HW_LIMIT_WIDTH;
    OUT_LIMIT_WIDTH = ldc_data->var.OUT_LIMIT_WIDTH;
    k = 0;
    y_str = 0;
    y_step = (table_height_grid - 1) / VERTICAL_SECTION;
    for (vertical_section = 0; vertical_section < VERTICAL_SECTION; vertical_section++)
    {
        i_start = 0;
        if (vertical_section == VERTICAL_SECTION - 1)
        {
            y_end = table_height_grid - 1;
        }
        else
        {
            y_end = y_str + y_step;
        }
        i_end = 1;
        while (i_end < table_width_grid)
        {
            ldc_split_crop(i_start, i_end, y_str, y_end, &tile);
            ldc_split_bounding_box(ldc_data, disp_mapx_Q15, disp_mapy_Q15, &tile, &bb);
            y_max_shift_frame = ldc_split_yshift(ldc_data, disp_mapx_Q15, disp_mapy_Q15, &tile, &bb);
            inv_y_direction_f = ldc_split_inv_y_direction_check(ldc_data, disp_mapy_Q15, table_width_grid, &tile);
            out_tile_width = (i_end - i_start) * grid_x_size;
            if ((bb.w > HW_LIMIT_WIDTH || y_max_shift_frame > HW_LIMIT_Y_SHIFT || out_tile_width >= OUT_LIMIT_WIDTH) || (i_end == table_width_grid - 1) || (inv_y_direction_f == 1 && bb.h > HW_LIMIT_Y_SHIFT))
            {
                if ((bb.w > HW_LIMIT_WIDTH || y_max_shift_frame > HW_LIMIT_Y_SHIFT || out_tile_width >= OUT_LIMIT_WIDTH) || (inv_y_direction_f == 1 && bb.h > HW_LIMIT_Y_SHIFT))
                    i_end--;
            if (i_end <= i_start)
            {
                return 1;
            }
            ldc_split_crop(i_start, i_end, y_str, y_end, &tile);
            ldc_split_bounding_box(ldc_data, disp_mapx_Q15, disp_mapy_Q15, &tile, &bb);
            y_max_shift_frame = ldc_split_yshift(ldc_data, disp_mapx_Q15, disp_mapy_Q15, &tile, &bb);
            inv_y_direction_f = ldc_split_inv_y_direction_check(ldc_data, disp_mapy_Q15, table_width_grid, &tile);
            out_tile_width = (i_end - i_start) * grid_x_size;
            if (bb.w > HW_LIMIT_WIDTH || y_max_shift_frame > HW_LIMIT_Y_SHIFT || out_tile_width >= OUT_LIMIT_WIDTH)
            {
                return 1;
            }
            if (inv_y_direction_f == 1 && bb.h > HW_LIMIT_Y_SHIFT)
            {
                return 1;
            }
            ptile[k].tile.x0 = i_start;
            ptile[k].tile.y0 = y_str;
            ptile[k].tile.x1 = i_end;
            ptile[k].tile.y1 = y_end;
            ptile[k].tile.w = i_end - i_start + 1;
            ptile[k].tile.h = y_end - y_str + 1;
            ptile[k].bb = bb;
            ptile[k].max_y_shift = y_max_shift_frame;
            k++;
            i_start = i_end;
            if (k > LDC_MAX_TILE_NUM - 1)
            {
                printf("Over max tile number\n");
                return 2;
            }
            }
            i_end++;
        }
        y_str = y_str + y_step;
    }
    ldc_data->tile_num = k;

    return 0;
}

int ldc_split_iterative_find(ldc_split_handle *aptldc_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, int HW_LIMIT_Y_SHIFT, int VERTICAL_SECTION, ldc_split_tile *aptile)
{
    int err_state = MI_EPTZ_ERR_LDC_SPLIT_ITERATIVE_FIND;
    char OVER_HW_LIMIT_FLAG;
    int i;
    int vertical_section_num;

    vertical_section_num = VERTICAL_SECTION;
    for (i = 0; i < 32; i++)
    {
        OVER_HW_LIMIT_FLAG = ldc_split_find_vertical(aptldc_data, disp_mapx_Q15, disp_mapy_Q15, HW_LIMIT_Y_SHIFT, vertical_section_num, aptile);
        vertical_section_num++;
        if (OVER_HW_LIMIT_FLAG == 2)
        {
            err_state = MI_EPTZ_ERR_LDC_OVER_MAX_TILE_NUMBER;
            break;
        }
        if (OVER_HW_LIMIT_FLAG == 0)
        {
            err_state = MI_EPTZ_ERR_NONE;
            break;
        }
    }

    return err_state;
}

int ldc_split_process(ldc_split_handle *ldc_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15)
{
    int err_state;
    int HW_LIMIT_Y_SHIFT;
    int i;

    HW_LIMIT_Y_SHIFT = ldc_data->var.reg_in_buf_deep - 1;
    err_state = ldc_split_iterative_find(ldc_data, disp_mapx_Q15, disp_mapy_Q15, HW_LIMIT_Y_SHIFT, ldc_data->tile_vertical_section_num, ldc_data->ptile);
    if (err_state != MI_EPTZ_ERR_NONE)
    {
        printf("LDC split iterative find error : too many tiles.\n");
        return err_state;
    }
    for (i = 0; i < ldc_data->tile_num; i++)
    {
        ldc_data->ptile[i].scale_x = 1.0f;
        ldc_data->ptile[i].scale_y = 1.0f;
        ldc_data->ptile[i].scale_tile = ldc_data->ptile[i].tile;
        err_state = ldc_split_map_downsample(ldc_data, disp_mapx_Q15, disp_mapy_Q15, &ldc_data->ptile[i]);
        if (err_state != MI_EPTZ_ERR_NONE)
        {
            printf("Fail to convert to delta/pos map.");
            return err_state;
        }
    }

    return err_state;
}
