#include <stdio.h>
#include <string.h>
#include "eis_map.h"
#include "math-sll.h"

static void emap_cam2world_find(LDCcurve *curve, int r_Q15, int *index, int *pos)
{
    unsigned short *mapping;
    int i;
    int j;

    for (i = 0; i < curve->tnum; i++)
    {
        mapping = curve->rdru_mapping[i];
        for (j = 0; j < 999; j++)
        {
            if (r_Q15 >= mapping[j] && r_Q15 <= mapping[j + 1])
            {
                *index = i;
                *pos = j;
                break;
            }
            if (i == curve->tnum - 1 && r_Q15 > mapping[999])
            {
                *index = i;
                *pos = 999;
                break;
            }
        }
    }
}

static float emap_cam2world_interpolation(LDCcurve *curve, int r_Q15)
{
    int index = 0;
    int pos = 0;

    emap_cam2world_find(curve, r_Q15, &index, &pos);
    return pos / curve->tru_step_inv[index] + curve->tend[index];
}

static void emap_cam2world_table(emap_poly *poly, Q15 xc_Q15, Q15 yc_Q15, float *in, pointQ15 *xy_Q15)
{
    float angle;
    float len;
    Q15 inv_rd180_Q15;
    Q15 ru180_Q15;
    Q15 r_Q15;
    Q15 cos_Q15;
    Q15 sin_Q15;

    angle = atan2_sll(in[1], in[0]);
    inv_rd180_Q15 = poly->inv_rd180_Q15;
    ru180_Q15 = poly->ru180_Q15;
    len = sqrt_sll(in[0] * in[0] + in[1] * in[1]);
    r_Q15 = Q15_mul(FloatoQ15(len), inv_rd180_Q15);
    r_Q15 = FloatoQ15(emap_cam2world_interpolation(&poly->trdu0, r_Q15));
    r_Q15 = Q15_mul(r_Q15, ru180_Q15);
    cos_Q15 = FloatoQ15(cosine_sll(angle));
    sin_Q15 = FloatoQ15(sine_sll(angle));
    cos_Q15 = Q15_mul(r_Q15, cos_Q15);
    sin_Q15 = Q15_mul(r_Q15, sin_Q15);
    xy_Q15->x = Q15_add(cos_Q15, xc_Q15);
    xy_Q15->y = Q15_add(sin_Q15, yc_Q15);
}

static void emap_zoom_cam2world_table(emap_world2cam *w2c, Q15 xc_Q15, Q15 yc_Q15, float *in, pointQ15 *xy_Q15, emap_zoom_step *step)
{
    float angle;
    float len;
    float ru_l;
    float ru_h;
    Q15 inv_rd180_Q15;
    Q15 ru180_Q15;
    Q15 r_Q15;
    Q15 cos_Q15;
    Q15 sin_Q15;
    emap_poly *poly_l;
    emap_poly *poly_h;

    angle = atan2_sll(in[1], in[0]);
    inv_rd180_Q15 = step->inv_rd180_Q15;
    ru180_Q15 = step->ru180_Q15;
    poly_l = w2c->ppoly[step->step_l];
    poly_h = w2c->ppoly[step->step_h];
    len = sqrt_sll(in[0] * in[0] + in[1] * in[1]);
    r_Q15 = Q15_mul(FloatoQ15(len), inv_rd180_Q15);
    ru_l = emap_cam2world_interpolation(&poly_l->trdu0, r_Q15);
    ru_h = emap_cam2world_interpolation(&poly_h->trdu0, r_Q15);
    r_Q15 = Q15_add(Q15_mul(FloatoQ15(ru_l), step->ratio_l_Q15), Q15_mul(FloatoQ15(ru_h), step->ratio_h_Q15));
    r_Q15 = Q15_mul(r_Q15, ru180_Q15);
    cos_Q15 = FloatoQ15(cosine_sll(angle));
    sin_Q15 = FloatoQ15(sine_sll(angle));
    cos_Q15 = Q15_mul(r_Q15, cos_Q15);
    sin_Q15 = Q15_mul(r_Q15, sin_Q15);
    xy_Q15->x = Q15_add(cos_Q15, xc_Q15);
    xy_Q15->y = Q15_add(sin_Q15, yc_Q15);
}

static int emap_min3(int a, int b, int c)
{
    int min = a < b ? a : b;

    return min < c ? min : c;
}

static int emap_max3(int a, int b, int c)
{
    int max = a > b ? a : b;

    return max > c ? max : c;
}

static int emap_max2(int a, int b)
{
    return a > b ? a : b;
}

/* The eight points: top left, middle, right; left and right of the centre; bottom left, middle, right */
static void emap_undist_size_inner(emap_undist_calib *calib, int *x, int *y, int *width, int *height, emap_range *range)
{
    int left;
    int right;
    int top;
    int bottom;
    int len;

    range->min_x = emap_max3(x[0], x[3], x[5]);
    range->min_y = emap_max3(y[0], y[1], y[2]);
    range->max_x = emap_min3(x[2], x[4], x[7]);
    range->max_y = emap_min3(y[5], y[6], y[7]);
    right = range->max_x - calib->xc;
    left = calib->xc - range->min_x;
    bottom = range->max_y - calib->yc;
    top = calib->yc - range->min_y;
    len = emap_max2(right, left) * 2;
    *width = emap_max2(len, calib->poly_width);
    len = emap_max2(bottom, top) * 2;
    *height = emap_max2(len, calib->poly_height);
}

static void emap_undist_size_outer(emap_undist_calib *calib, int *x, int *y, int *width, int *height, emap_range *range)
{
    int len_x;
    int len_y;

    len_y = emap_max2(emap_max2(y[3] - y[0], y[5] - y[3]), 0);
    len_y = emap_max2(len_y, y[4] - y[2]);
    len_y = emap_max2(len_y, y[7] - y[4]);
    len_x = emap_max2(emap_max2(x[1] - x[0], x[2] - x[1]), 0);
    len_x = emap_max2(len_x, x[6] - x[5]);
    len_x = emap_max2(len_x, x[7] - x[6]);
    *width = emap_max2(len_x * 2, calib->poly_width);
    *height = emap_max2(len_y * 2, calib->poly_height);
    range->min_x = emap_max3(x[0], x[3], x[5]);
    range->min_y = emap_max3(y[0], y[1], y[2]);
    range->max_x = emap_min3(x[2], x[4], x[7]);
    range->max_y = emap_min3(y[5], y[6], y[7]);
}

static int emap_undist_map_size(emap_data *data, emap_undist_calib *calib, int width, int height)
{
    int ratio = calib->map_ratio;
    int limit_width;
    int limit_height;
    int width_tile;
    int height_tile;

    width = (width + calib->grid_size - 1) & -calib->grid_size;
    height = (height + calib->grid_size_h - 1) & -calib->grid_size_h;
    limit_width = calib->map_width * ratio;
    limit_height = calib->map_height * ratio;
    if (height > limit_height || width > limit_width)
    {
        if (!calib->eis.inner_boundary)
        {
            do
            {
                ratio++;
                if (ratio > 5)
                {
                    puts("[ERR] map_ratio error, please check CalibPoly_new.bin file");
                    return EMAP_ERR_MAP_RATIO;
                }
                limit_width += calib->map_width;
                limit_height += calib->map_height;
            } while (height >= limit_height || width >= limit_width);
        }
        else
        {
            do
            {
                ratio++;
                limit_height += calib->map_height;
                limit_width += calib->map_width;
                if (ratio > 10)
                {
                    calib->map_ratio = ratio;
                    puts("[ERR] map_ratio error, please check CalibPoly_new.bin file");
                    return EMAP_ERR_MAP_RATIO;
                }
            } while (height > limit_height || width > limit_width);
        }
        calib->map_ratio = ratio;
    }
    if (!data)
    {
        return MI_EPTZ_ERR_NONE;
    }
    width_tile = width / calib->grid_size + 1;
    height_tile = height / calib->grid_size_h + 1;
    data->para.config.map_width = width;
    data->para.config.map_height = height;
    data->para.config.map_width_tile = width_tile;
    data->para.config.map_height_tile = height_tile;
    data->crop_table.width = width;
    data->crop_table.height = height;
    data->crop_table.x_start = 0;
    data->crop_table.y_start = 0;
    data->crop_table.xc = data->crop_table.width >> 1;
    data->crop_table.yc = data->crop_table.height >> 1;
    data->crop_table.reserved[0] = width_tile;
    data->crop_table.reserved[1] = height_tile;
    data->undist_width = width;
    data->undist_height = height;
    data->undist_width_tile = width_tile;
    data->undist_height_tile = height_tile;
    data->undist_xc = data->undist_width >> 1;
    data->undist_yc = data->undist_height >> 1;
    return MI_EPTZ_ERR_NONE;
}

static void emap_boundary_shift(emap_data *data, emap_range *range)
{
    data->boundary.min_x = data->crop_table.xc - (data->calib_img.xc - range->min_x);
    data->boundary.min_y = data->crop_table.yc - (data->calib_img.yc - range->min_y);
    data->boundary.max_x = range->max_x - data->calib_img.xc + data->crop_table.xc;
    data->boundary.max_y = range->max_y - data->calib_img.yc + data->crop_table.yc;
}

static void emap_scale_limit(float *scale_x, float *scale_y, int scale_w, int scale_h)
{
    if (*scale_x - 1.0f / scale_w <= 0.1f && *scale_y - 1.0f / scale_h <= 0.1f)
    {
        *scale_x = 1.0f / scale_w;
        *scale_y = 1.0f / scale_h;
    }
}

static void emap_boundary_scale(float scale_x, float scale_y, boundary_info *boundary)
{
    int xc = boundary->map_w >> 1;
    int yc = boundary->map_h >> 1;

    boundary->map_w = (int)(boundary->map_w * scale_x + 0.5);
    boundary->map_h = (int)(boundary->map_h * scale_y + 0.5);
    boundary->max_x = (boundary->map_w >> 1) + (short)((boundary->max_x - xc) * scale_x);
    boundary->max_y = (boundary->map_h >> 1) + (short)((boundary->max_y - yc) * scale_y);
    boundary->min_x = (boundary->map_w >> 1) - (short)((xc - boundary->min_x) * scale_x + 0.5);
    boundary->min_y = (boundary->map_h >> 1) - (short)((yc - boundary->min_y) * scale_y + 0.5);
}

void emap_undist_calib_fill(emap_data *data, emap_undist_calib *calib)
{
    emap_config_param *config = &data->para.config;

    calib->calib_type = config->calib_type;
    memcpy(&calib->eis, &config->eis, sizeof(calib->eis));
    calib->crop_offset_x = config->crop_offset_x;
    calib->crop_offset_y = config->crop_offset_y;
    if (data->transpose == 1)
    {
        calib->in_width = config->in_height;
        calib->in_height = config->in_width;
        calib->map_width = config->map_height;
        calib->map_height = config->map_width;
    }
    else
    {
        calib->in_width = config->in_width;
        calib->in_height = config->in_height;
        calib->map_width = config->map_width;
        calib->map_height = config->map_height;
    }
    calib->rs_ratio_x_Q15 = data->calib_img.rs_ratio_x_Q15;
    calib->rs_ratio_y_Q15 = data->calib_img.rs_ratio_y_Q15;
    calib->poly_width = data->calib_img.width;
    calib->poly_height = data->calib_img.height;
    calib->xc = data->calib_img.xc;
    calib->yc = data->calib_img.yc;
    calib->grid_size = config->grid_size;
    calib->grid_size_h = config->grid_size_h;
    calib->map_ratio = config->map_ratio;
    calib->undist_en = data->undist_en;
    calib->pixel_size = data->world2cam_data.pixel_size;
}

static void emap_swap(short *a, short *b)
{
    short tmp = *a;

    *a = *b;
    *b = tmp;
}

static void emap_mirror(short len, short *a, short *b)
{
    short tmp = *a;

    *a = len - *b;
    *b = len - tmp;
}

static void emap_boundary_rotate(emap_data *data)
{
    int rotation = data->rotation;
    short max_x = data->crop_table.width - data->boundary.max_x;
    short min_x = data->crop_table.width - data->boundary.min_x;
    short max_y = data->crop_table.height - data->boundary.max_y;
    short min_y = data->crop_table.height - data->boundary.min_y;

    if (data->transpose == 1)
    {
        emap_swap((short *)&data->para.config.map_width, (short *)&data->para.config.map_height);
        emap_swap((short *)&data->para.config.map_width_tile, (short *)&data->para.config.map_height_tile);
        emap_swap((short *)&data->crop_table.width, (short *)&data->crop_table.height);
        emap_swap((short *)&data->crop_table.xc, (short *)&data->crop_table.yc);
        emap_swap((short *)&data->crop_table.reserved[0], (short *)&data->crop_table.reserved[1]);
        emap_swap((short *)&data->undist_xc, (short *)&data->undist_yc);
        emap_swap((short *)&data->undist_width, (short *)&data->undist_height);
        emap_swap((short *)&data->undist_width_tile, (short *)&data->undist_height_tile);
        emap_swap(&data->boundary.map_w, &data->boundary.map_h);
    }
    switch (rotation)
    {
    case 2:
        data->boundary.min_x = max_x;
        data->boundary.min_y = max_y;
        data->boundary.max_x = min_x;
        data->boundary.max_y = min_y;
        break;
    case 4:
        data->boundary.min_x = data->boundary.min_y;
        data->boundary.max_x = data->boundary.max_y;
        data->boundary.min_y = max_x;
        data->boundary.max_y = min_x;
        break;
    case 1:
        data->boundary.max_y = data->boundary.max_x;
        data->boundary.min_y = data->boundary.min_x;
        data->boundary.min_x = max_y;
        data->boundary.max_x = min_y;
        break;
    default:
        break;
    }
}

static void emap_boundary_status(emap_data *data)
{
    if (data->flip == 1)
    {
        emap_mirror(data->crop_table.height, &data->boundary.min_y, &data->boundary.max_y);
    }
    if (data->mirror == 1)
    {
        emap_mirror(data->crop_table.width, &data->boundary.min_x, &data->boundary.max_x);
    }
    if (data->rotation)
    {
        emap_boundary_rotate(data);
    }
}

int emap_undist_boundary(emap_data *data, emap_zoom_step *step, emap_undist_calib *calib)
{
    int out_x[8] = {0};
    int out_y[8] = {0};
    int width = 0;
    int height = 0;
    int scale_w = calib->eis.scale_w;
    int scale_h = calib->eis.scale_h;
    int rotation = calib->eis.rotation;
    emap_range range;
    float scale_x = Q15toFloat(calib->rs_ratio_x_Q15);
    float scale_y = Q15toFloat(calib->rs_ratio_y_Q15);
    int xc = (int)(calib->xc * scale_x + 0.5);
    int yc = (int)(calib->yc * scale_y + 0.5);
    Q15 xc_Q15 = IntoQ15(calib->xc);
    Q15 yc_Q15 = IntoQ15(calib->yc);
    int left = calib->crop_offset_x;
    int top = calib->crop_offset_y;
    int right = calib->crop_offset_x + calib->in_width;
    int bottom = calib->crop_offset_y + calib->in_height;
    int in_x[8] = {left, left + xc, right, left, right, left, left + xc, right};
    int in_y[8] = {top, top, top, top + yc, top + yc, bottom, bottom, bottom};
    emap_poly *poly = data ? &data->world2cam_data.ldc_poly : &calib->poly;
    emap_poly *poly_l;
    emap_poly *poly_h;
    float pixel_size = calib->pixel_size;
    float in[2];
    pointQ15 xy_Q15;
    int ret;
    int i;

    if (calib->undist_en != 1)
    {
        data->boundary.min_x = 0;
        data->boundary.min_y = 0;
        data->boundary.max_x = data->para.config.map_width - 1;
        data->boundary.max_y = data->para.config.map_height - 1;
    }
    else
    {
        if (step && calib->calib_type == EMAP_CALIB_ZOOM)
        {
            poly_l = data->world2cam_data.ppoly[step->step_l];
            poly_h = data->world2cam_data.ppoly[step->step_h];
            step->ru180_Q15 = Q15_add(Q15_mul(poly_l->ru180_Q15, step->ratio_l_Q15), Q15_mul(poly_h->ru180_Q15, step->ratio_h_Q15));
            step->inv_rd180_Q15 = Q15_add(Q15_mul(poly_l->inv_rd180_Q15, step->ratio_l_Q15), Q15_mul(poly_h->inv_rd180_Q15, step->ratio_h_Q15));
        }
        for (i = 0; i < 8; i++)
        {
            in[0] = (in_x[i] - xc) * (1.0f / scale_x) * (pixel_size / 1000.0f);
            in[1] = (in_y[i] - yc) * (1.0f / scale_y) * (pixel_size / 1000.0f);
            if (step)
            {
                emap_zoom_cam2world_table(&data->world2cam_data, xc_Q15, yc_Q15, in, &xy_Q15, step);
            }
            else
            {
                emap_cam2world_table(poly, xc_Q15, yc_Q15, in, &xy_Q15);
            }
            out_x[i] = Q15toInt(xy_Q15.x);
            out_y[i] = Q15toInt(xy_Q15.y);
        }
        if (calib->eis.inner_boundary)
        {
            emap_undist_size_outer(calib, out_x, out_y, &width, &height, &range);
        }
        else
        {
            emap_undist_size_inner(calib, out_x, out_y, &width, &height, &range);
        }
        if (!step)
        {
            ret = emap_undist_map_size(data, calib, width, height);
            if (ret != MI_EPTZ_ERR_NONE)
            {
                return ret;
            }
        }
        if (data)
        {
            emap_boundary_shift(data, &range);
        }
    }
    if (!data)
    {
        return MI_EPTZ_ERR_NONE;
    }
    data->boundary.map_w = data->crop_table.width;
    data->boundary.map_h = data->crop_table.height;
    if (scale_w && scale_h)
    {
        emap_scale_limit(&scale_x, &scale_y, scale_w, scale_h);
        emap_boundary_scale(scale_x, scale_y, &data->boundary);
    }
    if (rotation && calib->undist_en == 1)
    {
        emap_boundary_status(data);
    }
    return MI_EPTZ_ERR_NONE;
}
