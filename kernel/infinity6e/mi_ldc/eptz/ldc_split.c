#include "ldc_split.h"
#include "debug.h"
#include "eis_spliter.h"
#include "eptz.h"

#define LDC_SPLIT_Q15_MAX 0x7fffffff

void ldc_split_init(ldc_split_handle *aptldc_split_handle, void *aptldc_data)
{
    eptz_data *pteptzData = aptldc_data;
    ldc_split_handle *ldc_data = aptldc_split_handle;
    int rotate;

    ldc_data->ldc_mode = pteptzData->para.tconfig_para.ldc_mode;
    ldc_data->var.TABLE_WIDTH = pteptzData->out_table.ulwidth;
    ldc_data->var.TABLE_HEIGHT = pteptzData->out_table.ulheight;
    ldc_data->var.TABLE_WIDTH_SUBSAMPLE = pteptzData->out_tile.out_width_tile;
    ldc_data->var.TABLE_HEIGHT_SUBSAMPLE = pteptzData->out_tile.out_height_tile;
    ldc_data->var.X_SHIFTTABLEORI_LEN = 42;
    ldc_data->var.STEPMODNUM = pteptzData->out_tile.tile_size;
    ldc_data->var.STEPMODNUM_H = pteptzData->out_tile.tile_size_h;
    ldc_data->var.reg_fb_mode = pteptzData->para.tconfig_para.hw_mode;
    ldc_data->var.TILE_WIDTH = 128;
    ldc_data->var.TILE_HEIGHT = 128;
    ldc_data->var.Y_SHIFTTABLEORI_LEN = 32;
    ldc_data->var.xOutCropStart = 0;
    ldc_data->var.yOutCropStart = 0;
    if (ldc_data->var.reg_fb_mode == 0)
    {
        ldc_data->var.HW_LIMIT_WIDTH = 2048;
        ldc_data->var.reg_in_buf_deep = 16;
    }
    else if (ldc_data->var.reg_fb_mode == 1)
    {
        ldc_data->var.reg_in_buf_deep = 32;
        ldc_data->var.HW_LIMIT_WIDTH = 1024;
    }
    else if (ldc_data->var.reg_fb_mode == 2)
    {
        ldc_data->var.HW_LIMIT_WIDTH = 512;
        ldc_data->var.reg_in_buf_deep = 64;
    }
    else if (ldc_data->var.reg_fb_mode == 3)
    {
        ldc_data->var.reg_in_buf_deep = 128;
        ldc_data->var.HW_LIMIT_WIDTH = 256;
    }
    else if (ldc_data->var.reg_fb_mode == 4)
    {
        ldc_data->var.HW_LIMIT_WIDTH = 128;
        ldc_data->var.reg_in_buf_deep = 256;
    }
    else
    {
        ldc_data->var.reg_in_buf_deep = 128;
        ldc_data->var.reg_fb_mode = 3;
        ldc_data->var.HW_LIMIT_WIDTH = 256;
    }
    ldc_data->var.DeltaY_base = pteptzData->para.tconfig_para.yBaseBits;
    ldc_data->var.DeltaX_base = pteptzData->para.tconfig_para.xBaseBits;
    if (pteptzData->para.tconfig_para.xBaseBits == 0 && pteptzData->para.tconfig_para.yBaseBits == 0)
    {
        ldc_data->var.DeltaY_base = 4;
        ldc_data->var.DeltaX_base = 4;
    }
    rotate = pteptzData->para.rotate;
    ldc_data->src_img.srcimg_width = pteptzData->src_img.ulwidth;
    ldc_data->src_img.srcimg_height = pteptzData->src_img.ulheight;
    ldc_data->var.Extent_Pixel = 2;
    ldc_data->var.ALIGN_OFFSET_Y = 2;
    ldc_data->var.SRC_IMG_ALIGN_Y = 2;
    ldc_data->var.ALIGN_OFFSET_X = 32;
    ldc_data->var.SRC_IMG_ALIGN_X = 32;
    ldc_data->var.IMAGE_FORMAT = 0;
    ldc_data->var.xscale = 1;
    ldc_data->var.yscale = 1;
    ldc_data->var.mask_en = 1;
    ldc_data->var.ldc_outcrop_en = 1;
    ldc_data->var.OUT_LIMIT_WIDTH = 2048;
    ldc_data->tile_num = LDC_SPLIT_MAX_TILE;

    if ((rotate >= 23 && rotate <= 35) || (rotate >= 146 && rotate <= 158) || (rotate >= 203 && rotate <= 215)
        || (rotate >= 326 && rotate <= 338))
        ldc_data->tile_vertical_section_num = 2;
    else if ((rotate >= 36 && rotate <= 145) || (rotate >= 216 && rotate <= 325))
        ldc_data->tile_vertical_section_num = 3;
    else
        ldc_data->tile_vertical_section_num = 1;
}

void ldc_split_coordination_align(ldc_split_handle *aptldc_split_data, Q15 x_min_Q15, Q15 x_max_Q15, Q15 y_min_Q15, Q15 y_max_Q15, ldc_split_mxy *mxy)
{
    ldc_split_handle *ldc_data = aptldc_split_data;
    int Extent_Pixel = ldc_data->var.Extent_Pixel;
    int ALIGN_OFFSET_X = ldc_data->var.ALIGN_OFFSET_X;
    int ALIGN_OFFSET_Y = ldc_data->var.ALIGN_OFFSET_Y;
    int x_min = Q15toInt(x_min_Q15);
    int y_min = Q15toInt(y_min_Q15);
    int x_max = Q15toInt(x_max_Q15);
    int y_max = Q15toInt(y_max_Q15);
    int src_w = ldc_data->src_img.srcimg_width;
    int src_h = ldc_data->src_img.srcimg_height;

    x_min = ALIGN_OFFSET_X * ((x_min - (Extent_Pixel - 1)) / ALIGN_OFFSET_X);
    y_min = ALIGN_OFFSET_Y * ((y_min - (Extent_Pixel - 1) - 3) / ALIGN_OFFSET_Y);
    x_max = x_max + Extent_Pixel;
    y_max = y_max + Extent_Pixel;
    if (x_min < 0)
        x_min = 0;
    if (x_max < 0)
        x_max = 0;
    if (x_min >= src_w)
        x_min = src_w;
    if (y_max < 0)
        y_max = 0;
    if (y_min < 0)
        y_min = 0;
    if (x_max >= src_w)
        x_max = src_w;
    if (y_max >= src_h)
        y_max = src_h;
    if (y_min >= src_h)
        y_min = src_h;

    mxy->x_min = x_min;
    mxy->x_max = x_max;
    mxy->y_min = y_min;
    mxy->y_max = y_max;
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

int ldc_split_inv_y_direction_check(ldc_split_handle *aptldc_split_data, Q15 *disp_mapy_Q15, int almapy_width, ldc_split_tile_out *aptile)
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
    int inv_y_direction_f = 0;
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
    else if (ldc_mode == LDC_MODE_RSC)
    {
        inv_y_direction_f = 0;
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

static void ldc_split_raw_len(ldc_split_handle *ldc_data, ldc_split_mxy *mxy, int *raw_x_len, int *raw_y_len)
{
    int SRC_IMG_ALIGN_X = ldc_data->var.SRC_IMG_ALIGN_X;
    int SRC_IMG_ALIGN_Y = ldc_data->var.SRC_IMG_ALIGN_Y;
    int x_len = mxy->x_max - mxy->x_min + 1;
    int y_len = mxy->y_max - mxy->y_min + 1;

    *raw_x_len = x_len + (SRC_IMG_ALIGN_X - x_len % SRC_IMG_ALIGN_X) % SRC_IMG_ALIGN_X;
    *raw_y_len = y_len + (SRC_IMG_ALIGN_Y - y_len % SRC_IMG_ALIGN_Y) % SRC_IMG_ALIGN_Y;
}

void ldc_split_bounding_box(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile_out *aptile, ldc_split_bb *bb)
{
    ldc_split_handle *ldc_data = aptldc_split_data;
    int src_h = ldc_data->src_img.srcimg_height;
    int SRC_IMG_ALIGN_X = ldc_data->var.SRC_IMG_ALIGN_X;
    int src_w = ldc_data->src_img.srcimg_width;
    int SRC_IMG_ALIGN_Y = ldc_data->var.SRC_IMG_ALIGN_Y;
    int dwidth = ldc_data->var.TABLE_WIDTH_SUBSAMPLE;
    Q15 src_w_Q15 = IntoQ15(src_w);
    Q15 src_h_Q15 = IntoQ15(src_h);
    int bb_w_min = SRC_IMG_ALIGN_X;
    int bb_h_min = SRC_IMG_ALIGN_Y * 3;
    Q15 bb_max_x_Q15 = 0, bb_min_x_Q15 = LDC_SPLIT_Q15_MAX;
    Q15 bb_max_y_Q15 = 0, bb_min_y_Q15 = LDC_SPLIT_Q15_MAX;
    int raw_x_len, raw_y_len;
    int i, j, y;
    int h_left;
    ldc_split_mxy bb_mxy;

    for (j = aptile->y0; j <= aptile->y1; j++)
    {
        for (i = aptile->x0; i <= aptile->x1; i++)
        {
            Q15 x_Q15 = clip_int(disp_mapx_Q15[j * dwidth + i], 0, src_w_Q15 - 1);
            Q15 y_Q15 = clip_int(disp_mapy_Q15[j * dwidth + i], 0, src_h_Q15 - 1);

            if (x_Q15 >= 0 && x_Q15 < src_w_Q15 && y_Q15 >= 0 && y_Q15 < src_h_Q15)
            {
                if (x_Q15 > bb_max_x_Q15)
                    bb_max_x_Q15 = x_Q15;
                if (x_Q15 <= bb_min_x_Q15)
                    bb_min_x_Q15 = x_Q15;
                if (y_Q15 > bb_max_y_Q15)
                    bb_max_y_Q15 = y_Q15;
                if (y_Q15 <= bb_min_y_Q15)
                    bb_min_y_Q15 = y_Q15;
            }
        }
    }

    ldc_split_coordination_align(ldc_data, bb_min_x_Q15, bb_max_x_Q15, bb_min_y_Q15, bb_max_y_Q15, &bb_mxy);
    ldc_split_raw_len(ldc_data, &bb_mxy, &raw_x_len, &raw_y_len);
    ldc_split_scope_protect(ldc_data, &bb_mxy, &raw_x_len, &raw_y_len);

    y = bb_mxy.y_min;
    if ((bb_mxy.x_min != 0 || bb_mxy.x_max != 0) && (bb_mxy.y_min != 0 || bb_mxy.y_max != 0)
        && (bb_mxy.x_min != src_w || bb_mxy.x_max != src_w) && (bb_mxy.y_min != src_h || bb_mxy.y_max != src_h))
    {
        bb_w_min = raw_x_len < SRC_IMG_ALIGN_X ? SRC_IMG_ALIGN_X : raw_x_len;
        bb_h_min = raw_y_len < SRC_IMG_ALIGN_Y * 3 ? SRC_IMG_ALIGN_Y * 3 : raw_y_len;
    }
    if (bb_mxy.x_min >= src_w - SRC_IMG_ALIGN_X)
        bb_mxy.x_min = src_w - SRC_IMG_ALIGN_X;
    if (y >= src_h - SRC_IMG_ALIGN_Y * 3)
        y = src_h - SRC_IMG_ALIGN_Y * 3;

    h_left = bb_h_min - bb_mxy.y_max;
    if (h_left < 1)
        h_left = y;
    bb->x = bb_mxy.x_min;
    bb->y = y;
    bb->w = bb_w_min;
    if (h_left == 0)
        bb->h = bb_h_min + 2 < src_h ? bb_h_min + 2 : src_h;
    else
        bb->h = bb_h_min;
}

static int ldc_split_yshift_end(ldc_split_handle *ldc_data, ldc_split_mxy *yshift_mxy, int max_y_shift)
{
    if (yshift_mxy->y_min == 0)
    {
        max_y_shift += 3;
        max_y_shift += max_y_shift % ldc_data->var.SRC_IMG_ALIGN_Y;
    }

    return max_y_shift;
}

int ldc_split_yshift_rsc_mode(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile_out *aptile, ldc_split_bb *bb)
{
    ldc_split_handle *ldc_data = aptldc_split_data;
    int dwidth = ldc_data->var.TABLE_WIDTH_SUBSAMPLE;
    Q15 pre_yshift_min_y_Q15 = IntoQ15(bb->y);
    int row[3];
    int col[2];
    int max_y_shift = 0;
    int raw_x_len, raw_y_len;
    int i, k;
    ldc_split_mxy yshift_mxy;

    row[0] = aptile->y0;
    row[1] = aptile->y1 - 1;
    row[2] = aptile->y1;
    col[0] = aptile->x0;
    col[1] = aptile->x1;
    for (k = 0; k < 3; k++)
    {
        Q15 yshift_max_x_Q15 = 0, yshift_min_x_Q15 = LDC_SPLIT_Q15_MAX;
        Q15 yshift_max_y_Q15 = 0, yshift_min_y_Q15 = LDC_SPLIT_Q15_MAX;

        for (i = 0; i < 2; i++)
        {
            Q15 x_Q15 = disp_mapx_Q15[row[k] * dwidth + col[i]];
            Q15 y_Q15 = disp_mapy_Q15[row[k] * dwidth + col[i]];

            if (x_Q15 > yshift_max_x_Q15)
                yshift_max_x_Q15 = x_Q15;
            if (x_Q15 <= yshift_min_x_Q15)
                yshift_min_x_Q15 = x_Q15;
            if (y_Q15 > yshift_max_y_Q15)
                yshift_max_y_Q15 = y_Q15;
            if (y_Q15 <= yshift_min_y_Q15)
                yshift_min_y_Q15 = y_Q15;
        }
        ldc_split_coordination_align(ldc_data, yshift_min_x_Q15, yshift_max_x_Q15, pre_yshift_min_y_Q15, yshift_max_y_Q15, &yshift_mxy);
        ldc_split_raw_len(ldc_data, &yshift_mxy, &raw_x_len, &raw_y_len);
        ldc_split_scope_protect(ldc_data, &yshift_mxy, &raw_x_len, &raw_y_len);
        if (k != 1 && raw_y_len > max_y_shift)
            max_y_shift = raw_y_len;
        pre_yshift_min_y_Q15 = yshift_min_y_Q15;
    }

    return ldc_split_yshift_end(ldc_data, &yshift_mxy, max_y_shift);
}

int ldc_split_yshift(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile_out *aptile, ldc_split_bb *bb)
{
    ldc_split_handle *ldc_data = aptldc_split_data;
    int dwidth = ldc_data->var.TABLE_WIDTH_SUBSAMPLE;
    Q15 pre_yshift_min_y_Q15 = IntoQ15(bb->y);
    int max_y_shift = 0;
    int raw_x_len, raw_y_len;
    int i, j;
    ldc_split_mxy yshift_mxy;

    yshift_mxy.y_min = 0;
    for (j = aptile->y0; j <= aptile->y1; j++)
    {
        Q15 yshift_max_x_Q15 = 0, yshift_min_x_Q15 = LDC_SPLIT_Q15_MAX;
        Q15 yshift_max_y_Q15 = 0, yshift_min_y_Q15 = LDC_SPLIT_Q15_MAX;

        for (i = aptile->x0; i <= aptile->x1; i++)
        {
            Q15 x_Q15 = disp_mapx_Q15[j * dwidth + i];
            Q15 y_Q15 = disp_mapy_Q15[j * dwidth + i];

            if (x_Q15 > yshift_max_x_Q15)
                yshift_max_x_Q15 = x_Q15;
            if (x_Q15 <= yshift_min_x_Q15)
                yshift_min_x_Q15 = x_Q15;
            if (y_Q15 > yshift_max_y_Q15)
                yshift_max_y_Q15 = y_Q15;
            if (y_Q15 <= yshift_min_y_Q15)
                yshift_min_y_Q15 = y_Q15;
        }
        ldc_split_coordination_align(ldc_data, yshift_min_x_Q15, yshift_max_x_Q15, pre_yshift_min_y_Q15, yshift_max_y_Q15, &yshift_mxy);
        ldc_split_raw_len(ldc_data, &yshift_mxy, &raw_x_len, &raw_y_len);
        ldc_split_scope_protect(ldc_data, &yshift_mxy, &raw_x_len, &raw_y_len);
        if (raw_y_len > max_y_shift)
            max_y_shift = raw_y_len;
        pre_yshift_min_y_Q15 = yshift_min_y_Q15;
    }

    return ldc_split_yshift_end(ldc_data, &yshift_mxy, max_y_shift);
}

void ldc_split_crop(int i_start, int i_end, int j_start, int j_end, ldc_split_tile_out *aptile)
{
    aptile->x0 = i_start;
    aptile->x1 = i_end;
    aptile->w = i_end - i_start + 1;
    aptile->y0 = j_start;
    aptile->h = j_end - j_start + 1;
    aptile->y1 = j_end;
}

static int ldc_split_posi_set(short unsigned int *posi_map, int SHIFTTABLEORI_LEN, int MAP_NUM, int STEPMODNUM, int OutCropStart)
{
    Q15 Step_Q15;
    Q15 in_Q15;
    int Step_now;
    int last;
    int k;

    if (SHIFTTABLEORI_LEN == 1)
        return MI_EPTZ_ERR_INVALID_PARAMETER_MAP_DOWNSAMPLE;

    if (MAP_NUM > SHIFTTABLEORI_LEN)
    {
        last = SHIFTTABLEORI_LEN - 1;
        Step_Q15 = Q15_div(IntoQ15((MAP_NUM - 1) * STEPMODNUM), IntoQ15(last));
        posi_map[0] = OutCropStart;
        posi_map[SHIFTTABLEORI_LEN - 1] = (MAP_NUM - 1) * STEPMODNUM + OutCropStart;
        MAP_NUM = SHIFTTABLEORI_LEN;
    }
    else
    {
        Step_Q15 = IntoQ15(STEPMODNUM);
        last = MAP_NUM - 1;
        posi_map[0] = OutCropStart;
        posi_map[MAP_NUM - 1] = (MAP_NUM - 1) * STEPMODNUM + OutCropStart;
    }

    in_Q15 = Step_Q15;
    for (k = 1; k < last; k++)
    {
        if (in_Q15 < 0)
            Step_now = Q15toInt(in_Q15 - 0x4000);
        else
            Step_now = Q15toInt(in_Q15 + 0x4000);
        in_Q15 += Step_Q15;
        posi_map[k] = STEPMODNUM * (Step_now / STEPMODNUM) + OutCropStart;
    }
    for (k = MAP_NUM; k < SHIFTTABLEORI_LEN; k++)
        posi_map[k] = posi_map[MAP_NUM - 1];

    return MI_EPTZ_ERR_NONE;
}

static Q15 ldc_split_in_protect(Q15 in_Q15, Q15 min_Q15, Q15 max_Q15, Q15 size_Q15)
{
    if (in_Q15 >= 0 && in_Q15 < min_Q15)
        in_Q15 = min_Q15;
    else if (in_Q15 < size_Q15 && in_Q15 > max_Q15)
        in_Q15 = max_Q15;

    return in_Q15;
}

int ldc_split_map_downsample(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, ldc_split_tile *aptile)
{
    ldc_split_handle *ldc_data = aptldc_split_data;
    int xOutCropStart = ldc_data->var.xOutCropStart;
    int yOutCropStart = ldc_data->var.yOutCropStart;
    int Y_SHIFTTABLEORI_LEN = ldc_data->var.Y_SHIFTTABLEORI_LEN;
    int X_SHIFTTABLEORI_LEN = ldc_data->var.X_SHIFTTABLEORI_LEN;
    short unsigned int *posi_mapx = aptile->posi_mapx;
    short unsigned int *posi_mapy = aptile->posi_mapy;
    Q15 *delta_mapx_Q15 = aptile->delta_mapx_Q15;
    Q15 *delta_mapy_Q15 = aptile->delta_mapy_Q15;
    int STEPMODNUM = ldc_data->var.STEPMODNUM;
    int STEPMODNUM_H = ldc_data->var.STEPMODNUM_H;
    int TILE_WIDTH = aptile->tile.w;
    int TILE_HEIGHT = aptile->tile.h;
    int MAP_X_NUM;
    int MAP_Y_NUM;
    Q15 X_Step_Q15;
    Q15 Y_Step_Q15;
    int Step_now;
    int table_width_grid = ldc_data->var.TABLE_WIDTH_SUBSAMPLE;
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
    int row_index[32];
    int row_offset[32];
    int col_index[43];
    Q15 x_in_Q15, y_in_Q15;
    int mapx_indx;
    int k, m, n;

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
        Y_Step_Q15 = Q15_div(IntoQ15((TILE_HEIGHT - 1) * STEPMODNUM_H), IntoQ15(MAP_Y_NUM - 1));
    }
    else
    {
        MAP_Y_NUM = TILE_HEIGHT;
        Y_Step_Q15 = IntoQ15(STEPMODNUM_H);
    }
    posi_mapy[0] = yOutCropStart;
    posi_mapy[MAP_Y_NUM - 1] = (TILE_HEIGHT - 1) * STEPMODNUM_H + yOutCropStart;
    y_in_Q15 = Y_Step_Q15;
    for (k = 1; k < MAP_Y_NUM - 1; k++)
    {
        Step_now = (y_in_Q15 >= 0) ? Q15toInt(y_in_Q15 + 0x4000) : Q15toInt(y_in_Q15 - 0x4000);
        Step_now = Step_now - Step_now % STEPMODNUM_H;
        posi_mapy[k] = Step_now + yOutCropStart;
        y_in_Q15 += Y_Step_Q15;
    }
    for (k = MAP_Y_NUM; k < Y_SHIFTTABLEORI_LEN; k++)
    {
        posi_mapy[k] = posi_mapy[MAP_Y_NUM - 1];
    }

    if (ldc_data->ldc_mode == LDC_MODE_RSC)
    {
        for (k = 0; k < Y_SHIFTTABLEORI_LEN; k++)
        {
            row_index[k] = k * X_SHIFTTABLEORI_LEN;
            row_offset[k] = table_width_grid * (posi_mapy[k] / STEPMODNUM_H + j_start);
            for (m = 0; m < X_SHIFTTABLEORI_LEN; m++)
            {
                col_index[m] = posi_mapx[m] / STEPMODNUM + i_start;
                mapx_indx = col_index[m] + row_offset[k];
                x_in_Q15 = Q15_sub(disp_mapx_Q15[mapx_indx], bb_x_start_Q15);
                y_in_Q15 = Q15_sub(disp_mapy_Q15[mapx_indx], bb_y_start_Q15);
                delta_mapx_Q15[row_index[k] + m] = x_in_Q15 - IntoQ15(posi_mapx[m]);
                delta_mapy_Q15[row_index[k] + m] = y_in_Q15 - IntoQ15(posi_mapy[k]);
            }
        }

        for (n = 0; n < 2; n++)
        {
            k = n == 0 ? 0 : Y_SHIFTTABLEORI_LEN - 1;
            for (m = 0; m < X_SHIFTTABLEORI_LEN; m++)
            {
                mapx_indx = col_index[m] + row_offset[k];
                x_in_Q15 = Q15_sub(disp_mapx_Q15[mapx_indx], bb_x_start_Q15);
                y_in_Q15 = Q15_sub(disp_mapy_Q15[mapx_indx], bb_y_start_Q15);
                x_in_Q15 = ldc_split_in_protect(x_in_Q15, x_in_min_Q15, x_in_max_Q15, bb_w_Q15);
                y_in_Q15 = ldc_split_in_protect(y_in_Q15, y_in_min_Q15, y_in_max_Q15, bb_h_Q15);
                delta_mapx_Q15[row_index[k] + m] = x_in_Q15 - IntoQ15(posi_mapx[m]);
                delta_mapy_Q15[row_index[k] + m] = y_in_Q15 - IntoQ15(posi_mapy[k]);
            }
        }

        for (n = 0; n < 2; n++)
        {
            m = n == 0 ? 0 : X_SHIFTTABLEORI_LEN - 1;
            for (k = 0; k < Y_SHIFTTABLEORI_LEN; k++)
            {
                mapx_indx = col_index[m] + row_offset[k];
                x_in_Q15 = Q15_sub(disp_mapx_Q15[mapx_indx], bb_x_start_Q15);
                y_in_Q15 = Q15_sub(disp_mapy_Q15[mapx_indx], bb_y_start_Q15);
                x_in_Q15 = ldc_split_in_protect(x_in_Q15, x_in_min_Q15, x_in_max_Q15, bb_w_Q15);
                y_in_Q15 = ldc_split_in_protect(y_in_Q15, y_in_min_Q15, y_in_max_Q15, bb_h_Q15);
                delta_mapx_Q15[row_index[k] + m] = x_in_Q15 - IntoQ15(posi_mapx[m]);
                delta_mapy_Q15[row_index[k] + m] = y_in_Q15 - IntoQ15(posi_mapy[k]);
            }
        }
    }
    else
    {
        for (k = 0; k < Y_SHIFTTABLEORI_LEN; k++)
        {
            for (m = 0; m < X_SHIFTTABLEORI_LEN; m++)
            {
                mapx_indx = posi_mapx[m] / STEPMODNUM + i_start + table_width_grid * (posi_mapy[k] / STEPMODNUM_H + j_start);
                x_in_Q15 = Q15_sub(disp_mapx_Q15[mapx_indx], bb_x_start_Q15);
                y_in_Q15 = Q15_sub(disp_mapy_Q15[mapx_indx], bb_y_start_Q15);
                x_in_Q15 = ldc_split_in_protect(x_in_Q15, x_in_min_Q15, x_in_max_Q15, bb_w_Q15);
                y_in_Q15 = ldc_split_in_protect(y_in_Q15, y_in_min_Q15, y_in_max_Q15, bb_h_Q15);
                delta_mapx_Q15[k * X_SHIFTTABLEORI_LEN + m] = x_in_Q15 - IntoQ15(posi_mapx[m]);
                delta_mapy_Q15[k * X_SHIFTTABLEORI_LEN + m] = y_in_Q15 - IntoQ15(posi_mapy[k]);
            }
        }
    }

    for (k = 0; k < Y_SHIFTTABLEORI_LEN; k++)
    {
        mapx_indx = (k + 1) * X_SHIFTTABLEORI_LEN;
        delta_mapx_Q15[mapx_indx - 2] = delta_mapx_Q15[mapx_indx - 1];
        delta_mapy_Q15[mapx_indx - 2] = delta_mapy_Q15[mapx_indx - 1];
        delta_mapx_Q15[mapx_indx - 1] = delta_mapx_Q15[mapx_indx - 1] - IntoQ15(32);
    }
    posi_mapx[X_SHIFTTABLEORI_LEN - 2] = posi_mapx[X_SHIFTTABLEORI_LEN - 1];
    posi_mapx[X_SHIFTTABLEORI_LEN - 1] = posi_mapx[X_SHIFTTABLEORI_LEN - 1] + 32;

    return MI_EPTZ_ERR_NONE;
}

int ldc_split_find_vertical(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, int HW_LIMIT_Y_SHIFT, int VERTICAL_SECTION, ldc_split_tile *aptile, int OUT_GRID_WIDTH_LIMIT)
{
    ldc_split_handle *ldc_data = aptldc_split_data;
    int HW_LIMIT_WIDTH = ldc_data->var.HW_LIMIT_WIDTH;
    int table_height_grid = ldc_data->var.TABLE_HEIGHT_SUBSAMPLE;
    int OUT_LIMIT_WIDTH = ldc_data->var.OUT_LIMIT_WIDTH;
    int table_width_grid = ldc_data->var.TABLE_WIDTH_SUBSAMPLE;
    int grid_x_size = ldc_data->var.STEPMODNUM;
    int y_step = (table_height_grid - 1 + (VERTICAL_SECTION >> 1)) / VERTICAL_SECTION;
    int y_str = 0, y_end, y_next;
    int i_start, i_end;
    int x_step;
    int vertical_section;
    int k = 0;
    int y_max_shift_frame;
    int inv_y_direction_f;
    ldc_split_tile_out tile;
    ldc_split_bb bb;

    y_step -= y_step % 2;
    for (vertical_section = 0; vertical_section < VERTICAL_SECTION; vertical_section++)
    {
        y_next = y_str + y_step;
        y_end = vertical_section == VERTICAL_SECTION - 1 ? table_height_grid - 1 : y_next;
        if (grid_x_size == 16 || grid_x_size == 32 || grid_x_size == 64)
        {
            x_step = 1;
        }
        else
        {
            x_step = 16 / grid_x_size;
            if (grid_x_size * x_step != 16)
                EPTZ_ERR("Invalid grid size.\n");
        }

        i_start = 0;
        i_end = x_step;
        while (i_end < table_width_grid)
        {
            ldc_split_crop(i_start, i_end, y_str, y_end, &tile);
            ldc_split_bounding_box(ldc_data, disp_mapx_Q15, disp_mapy_Q15, &tile, &bb);
            if (ldc_data->ldc_mode == LDC_MODE_RSC)
                y_max_shift_frame = ldc_split_yshift_rsc_mode(ldc_data, disp_mapx_Q15, disp_mapy_Q15, &tile, &bb);
            else
                y_max_shift_frame = ldc_split_yshift(ldc_data, disp_mapx_Q15, disp_mapy_Q15, &tile, &bb);
            inv_y_direction_f = ldc_split_inv_y_direction_check(ldc_data, disp_mapy_Q15, table_width_grid, &tile);

            if (bb.w <= HW_LIMIT_WIDTH && y_max_shift_frame <= HW_LIMIT_Y_SHIFT
                && grid_x_size * (i_end - i_start) < OUT_LIMIT_WIDTH && i_end - i_start < OUT_GRID_WIDTH_LIMIT)
            {
                if (i_end == table_width_grid - 1)
                {
                    if (inv_y_direction_f == 1 && bb.h > HW_LIMIT_Y_SHIFT)
                        i_end -= x_step;
                }
                else
                {
                    if (inv_y_direction_f != 1 || bb.h <= HW_LIMIT_Y_SHIFT)
                    {
                        i_end += x_step;
                        continue;
                    }
                    i_end -= x_step;
                }
            }
            else
            {
                i_end -= x_step;
            }

            if (i_end <= i_start)
                return 1;
            ldc_split_crop(i_start, i_end, y_str, y_end, &tile);
            ldc_split_bounding_box(ldc_data, disp_mapx_Q15, disp_mapy_Q15, &tile, &bb);
            if (ldc_data->ldc_mode == LDC_MODE_RSC)
                y_max_shift_frame = ldc_split_yshift_rsc_mode(ldc_data, disp_mapx_Q15, disp_mapy_Q15, &tile, &bb);
            else
                y_max_shift_frame = ldc_split_yshift(ldc_data, disp_mapx_Q15, disp_mapy_Q15, &tile, &bb);
            inv_y_direction_f = ldc_split_inv_y_direction_check(ldc_data, disp_mapy_Q15, table_width_grid, &tile);
            if (bb.w > HW_LIMIT_WIDTH)
                return 1;
            if (i_end - i_start >= OUT_GRID_WIDTH_LIMIT || y_max_shift_frame > HW_LIMIT_Y_SHIFT
                || grid_x_size * (i_end - i_start) >= OUT_LIMIT_WIDTH)
                return 1;
            if (inv_y_direction_f == 1 && bb.h > HW_LIMIT_Y_SHIFT)
                return 1;

            aptile[k].tile = tile;
            aptile[k].bb = bb;
            aptile[k].max_y_shift = y_max_shift_frame;
            EPTZ_PRINT(DEB_LEVEL_TILE, "[debug] ldc_split_find_vertical(), tile index = %d\n", k);
            EPTZ_PRINT(DEB_LEVEL_TILE, "[debug] ldc_split_find_vertical(), ptile[k].tile.x0 = %d\n", aptile[k].tile.x0);
            EPTZ_PRINT(DEB_LEVEL_TILE, "[debug] ldc_split_find_vertical(), ptile[k].tile.y0 = %d\n", aptile[k].tile.y0);
            EPTZ_PRINT(DEB_LEVEL_TILE, "[debug] ldc_split_find_vertical(), ptile[k].tile.x1 = %d\n", aptile[k].tile.x1);
            EPTZ_PRINT(DEB_LEVEL_TILE, "[debug] ldc_split_find_vertical(), ptile[k].tile.y1 = %d\n", aptile[k].tile.y1);
            EPTZ_PRINT(DEB_LEVEL_TILE, "[debug] ldc_split_find_vertical(), ptile[k].tile.w = %d\n", aptile[k].tile.w);
            EPTZ_PRINT(DEB_LEVEL_TILE, "[debug] ldc_split_find_vertical(), ptile[k].tile.h = %d\n", aptile[k].tile.h);
            EPTZ_PRINT(DEB_LEVEL_TILE, "[debug] ldc_split_find_vertical(), ptile[k].bb.x = %d\n", aptile[k].bb.x);
            EPTZ_PRINT(DEB_LEVEL_TILE, "[debug] ldc_split_find_vertical(), ptile[k].bb.y = %d\n", aptile[k].bb.y);
            EPTZ_PRINT(DEB_LEVEL_TILE, "[debug] ldc_split_find_vertical(), ptile[k].bb.w = %d\n", aptile[k].bb.w);
            EPTZ_PRINT(DEB_LEVEL_TILE, "[debug] ldc_split_find_vertical(), ptile[k].bb.h = %d\n", aptile[k].bb.h);
            EPTZ_PRINT(DEB_LEVEL_TILE, "[debug] ldc_split_find_vertical(), y_max_shift_frame = %d\n", y_max_shift_frame);
            EPTZ_PRINT(DEB_LEVEL_TILE, "[debug] ldc_split_find_vertical(), out_tile_width = %d\n", (i_end - i_start) * grid_x_size);
            EPTZ_PRINT(DEB_LEVEL_TILE, "[debug] ldc_split_find_vertical(), i_end - i_start = %d\n", i_end - i_start);
            EPTZ_PRINT(DEB_LEVEL_TILE, "[debug] ldc_split_find_vertical(), inv_y_direction_f = %d\n", inv_y_direction_f);
            EPTZ_PRINT(DEB_LEVEL_TILE, "[debug] ldc_split_find_vertical(), HW_LIMIT_Y_SHIFT = %d\n", HW_LIMIT_Y_SHIFT);
            EPTZ_PRINT(DEB_LEVEL_TILE, "[debug] ldc_split_find_vertical(), HW_LIMIT_WIDTH = %d\n", HW_LIMIT_WIDTH);
            EPTZ_PRINT(DEB_LEVEL_TILE, "[debug] ldc_split_find_vertical(), OUT_LIMIT_WIDTH = %d\n", OUT_LIMIT_WIDTH);
            EPTZ_PRINT(DEB_LEVEL_TILE, "[debug] ldc_split_find_vertical(), OUT_GRID_WIDTH_LIMIT = %d\n", OUT_GRID_WIDTH_LIMIT);
            k++;
            i_start = i_end;
            if (k > LDC_SPLIT_MAX_TILE - 1)
            {
                EPTZ_ERR("Over max tile number\n");
                return 2;
            }
            i_end += x_step;
        }
        y_str = y_next;
    }
    ldc_data->tile_num = k;

    return 0;
}

int ldc_split_iterative_find(ldc_split_handle *aptldc_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, int HW_LIMIT_Y_SHIFT, int VERTICAL_SECTION, ldc_split_tile *aptile, int OUT_GRID_WIDTH_LIMIT)
{
    int vertical_section_num;
    int ret;

    for (vertical_section_num = VERTICAL_SECTION; vertical_section_num != VERTICAL_SECTION + 32; vertical_section_num++)
    {
        ret = ldc_split_find_vertical(aptldc_data, disp_mapx_Q15, disp_mapy_Q15, HW_LIMIT_Y_SHIFT, vertical_section_num, aptile,
                                      OUT_GRID_WIDTH_LIMIT);
        if (ret == 2)
            return MI_EPTZ_ERR_LDC_OVER_MAX_TILE_NUMBER;
        if (ret == 0)
            return MI_EPTZ_ERR_NONE;
    }

    return MI_EPTZ_ERR_LDC_SPLIT_ITERATIVE_FIND;
}

int ldc_split_process(ldc_split_handle *ldc_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15)
{
    eptz_data *pteptzData = container_of(ldc_data, eptz_data, ldc_splitData);
    eis_even_split_info *pstEvenSplitInfo;
    eis_split_cfg stCfg;
    ldc_split_tile *ptile;
    int err_state;
    int i;

    if (pteptzData->para.tconfig_para.ldc_eis_split == 0)
    {
        err_state = ldc_split_iterative_find(ldc_data, disp_mapx_Q15, disp_mapy_Q15, ldc_data->var.reg_in_buf_deep - 1,
                                             ldc_data->tile_vertical_section_num, ldc_data->ptile,
                                             pteptzData->para.tconfig_para.table_width);
        if (err_state != MI_EPTZ_ERR_NONE)
        {
            EPTZ_ERR("LDC split iterative find error : too many tiles.\n");
            return err_state;
        }
    }
    else if (pteptzData->para.tconfig_para.ldc_eis_split == 1)
    {
        pstEvenSplitInfo = pteptzData->peis_split;
        stCfg.pteptzData = pteptzData;
        kernel_neon_begin();
        init_eis_split_cfg(&stCfg);
        kernel_neon_end();
        kernel_neon_begin();
        eis_evenly_split_method(pstEvenSplitInfo, &stCfg);
        kernel_neon_end();
        if (pstEvenSplitInfo->iSplitNum > LDC_SPLIT_MAX_TILE)
        {
            EPTZ_ERR("LDC split iterative find error : too many tiles.\n");
            return MI_EPTZ_ERR_EIS_SPLIT_TILE_NUM;
        }
        for (i = 0; i < pstEvenSplitInfo->iSplitNum; i++)
        {
            eis_split_tile *pstTile = &pstEvenSplitInfo->astTile[i];

            ptile = &ldc_data->ptile[i];
            ptile->bb.w = pstTile->stBoundingBox.astPoint[3].iX - pstTile->stBoundingBox.astPoint[1].iX;
            ptile->bb.h = pstTile->stBoundingBox.astPoint[3].iY - pstTile->stBoundingBox.astPoint[2].iY;
            ptile->bb.x = pstTile->stBoundingBox.astPoint[0].iX;
            ptile->bb.y = pstTile->stBoundingBox.astPoint[0].iY;
            ptile->tile.x1 = pstTile->stTile.astPoint[3].iX - 1;
            ptile->tile.x0 = pstTile->stTile.astPoint[0].iX;
            ptile->tile.y0 = pstTile->stTile.astPoint[0].iY;
            ptile->tile.y1 = pstTile->stTile.astPoint[3].iY - 1;
            ptile->tile.w = pstTile->stTile.astPoint[3].iX - pstTile->stTile.astPoint[1].iX;
            ptile->tile.h = pstTile->stTile.astPoint[3].iY - pstTile->stTile.astPoint[2].iY;
            ptile->max_y_shift = pstTile->iMaxYShift;
        }
        ldc_data->tile_num = pstEvenSplitInfo->iSplitNum;
    }
    else
    {
        EPTZ_ERR("Invalid ldc_eis_split flag.\n");
        return MI_EPTZ_ERR_EIS_SPLIT_FLAG;
    }

    for (i = 0; i < ldc_data->tile_num; i++)
    {
        ptile = &ldc_data->ptile[i];
        ptile->scale_x = 1.0f;
        ptile->scale_y = 1.0f;
        ptile->scale_tile = ptile->tile;
        EPTZ_PRINT(DEB_LEVEL_SPLIT, "[debug] ldc_split_process(), ldc_data->ptile[i].tile.x0 = %d\n", ldc_data->ptile[i].tile.x0);
        EPTZ_PRINT(DEB_LEVEL_SPLIT, "[debug] ldc_split_process(), ldc_data->ptile[i].tile.y0 = %d\n", ldc_data->ptile[i].tile.y0);
        EPTZ_PRINT(DEB_LEVEL_SPLIT, "[debug] ldc_split_process(), ldc_data->ptile[i].tile.w = %d\n", ldc_data->ptile[i].tile.w);
        EPTZ_PRINT(DEB_LEVEL_SPLIT, "[debug] ldc_split_process(), ldc_data->ptile[i].tile.h = %d\n", ldc_data->ptile[i].tile.h);
        EPTZ_PRINT(DEB_LEVEL_SPLIT, "[debug] ldc_split_process(), ldc_data->ptile[i].bb.x = %d\n", ldc_data->ptile[i].bb.x);
        EPTZ_PRINT(DEB_LEVEL_SPLIT, "[debug] ldc_split_process(), ldc_data->ptile[i].bb.y = %d\n", ldc_data->ptile[i].bb.y);
        EPTZ_PRINT(DEB_LEVEL_SPLIT, "[debug] ldc_split_process(), ldc_data->ptile[i].bb.w = %d\n", ldc_data->ptile[i].bb.w);
        EPTZ_PRINT(DEB_LEVEL_SPLIT, "[debug] ldc_split_process(), ldc_data->ptile[i].bb.h = %d\n", ldc_data->ptile[i].bb.h);
        err_state = ldc_split_map_downsample(ldc_data, disp_mapx_Q15, disp_mapy_Q15, ptile);
        if (err_state != MI_EPTZ_ERR_NONE)
        {
            EPTZ_ERR("Fail to convert to delta/pos map.");
            return err_state;
        }
    }

    return MI_EPTZ_ERR_NONE;
}
