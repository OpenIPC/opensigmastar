#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bilinear.h"
#include "eis_map.h"
#include "math-sll.h"

#define EMAP_DEBUG(format, func, line, value) printf("[DEBUG] func: %s, line: %d, " format ": %d\n", func, line, value)
#define EMAP_FIX_MAX 32768
#define EMAP_QUATERNION 32768

int emap_focal(emap_data *data)
{
    if (data->world2cam_data.ldc_poly.focal == 0.0f)
    {
        return data->para.config.eis.focal;
    }
    return (int)(data->world2cam_data.ldc_poly.focal * 1000.0f / data->world2cam_data.pixel_size + 0.5);
}

/* rotation: 1, 2 or 4 for 90, 180 or 270 degrees; 8 flip; 16 mirror */
int emap_rotation_status(emap_data *data, unsigned int rotation)
{
    unsigned int angle = rotation & 7;
    unsigned int flip = rotation & 8;

    if (((rotation & 1) && (rotation & 2)) || ((rotation & 4) && ((rotation & 1) || (rotation & 2))))
    {
        puts("ERROR: rotation status error !!!");
        return EMAP_ERR_ROTATION;
    }
    if (flip)
    {
        data->flip = 1;
    }
    data->rotation = angle;
    if (rotation & 16)
    {
        data->mirror = 1;
        if (flip && angle == 2)
        {
            data->flip = 0;
            data->mirror = 0;
            data->rotation = 0;
            data->para.config.eis.rotation = 0;
            return MI_EPTZ_ERR_NONE;
        }
    }
    if (angle == 1 || angle == 4)
    {
        data->transpose = 1;
    }
    return MI_EPTZ_ERR_NONE;
}

static float emap_fix_to_float(int value, int bits)
{
    if (value >= EMAP_FIX_MAX || value < -EMAP_FIX_MAX)
    {
        printf("FIX_TO_FLOAT err %d : %d\n", MI_EPTZ_ERR_RSC_FIX_TO_FLOAT, value);
        return -1.0f;
    }
    return (float)value / (1 << bits);
}

int emap_float_to_fix(float value, int bits)
{
    int ret;

    if (value >= 0.0f)
    {
        ret = value * (double)(1 << bits) + 0.5;
        if (ret < 32768)
        {
            return ret;
        }
    }
    else
    {
        ret = value * (double)(1 << bits) - 0.5;
        if (ret >= -32768)
        {
            return ret;
        }
    }
    printf("FLOAT_TO_FIX err %d : %d\n", MI_EPTZ_ERR_RSC_FLOAT_TO_FIX, ret);
    return -1;
}

static int emap_out_set(emap_para *para, unsigned int *flip_mode, emap_image *dst_img, emap_image *out_table)
{
    unsigned int width = para->config.out_width;
    unsigned int height = para->config.out_height;
    mi_eptz_blk region = para->rsc_region;

    *flip_mode = 0;
    dst_img->width = width;
    dst_img->height = height;
    dst_img->x_start = 0;
    dst_img->y_start = 0;
    dst_img->xc = width >> 1;
    dst_img->yc = height >> 1;
    out_table->x_start = region.x;
    out_table->y_start = region.y;
    out_table->width = region.w;
    out_table->height = region.h;
    out_table->xc = width >> 1;
    out_table->yc = height >> 1;
    return 0;
}

int emap_rsc_out_init(emap_data *data, emap_para *para)
{
    unsigned int grid_size = para->config.grid_size;
    unsigned int grid_size_h = para->config.grid_size_h;
    emap_image *out_table = &data->out_table;
    emap_image *crop_table = &data->crop_table;
    emap_tile *out_tile = &data->out_tile;
    Q15 x_Q15;
    Q15 y_Q15;
    Q15 width_Q15;
    Q15 height_Q15;

    if (data->scale_en == 1)
    {
        data->para.rsc_region.x = data->para.config.eis.scale_w * data->para.rsc_region.x;
        data->para.rsc_region.y = data->para.config.eis.scale_w * data->para.rsc_region.y;
        data->para.rsc_region.w = data->para.config.eis.scale_w * data->para.rsc_region.w;
        data->para.rsc_region.h = data->para.config.eis.scale_h * data->para.rsc_region.h;
    }
    if (emap_out_set(para, &out_tile->flip_mode, &data->dst_img, out_table) != 0)
    {
        return MI_EPTZ_ERR_RSC_OUT_INIT;
    }
    x_Q15 = Q15_mul(IntoQ15(out_table->x_start), data->inv_scale_x_Q15);
    y_Q15 = Q15_mul(IntoQ15(out_table->y_start), data->inv_scale_y_Q15);
    width_Q15 = Q15_mul(IntoQ15(out_table->width), data->inv_scale_x_Q15);
    height_Q15 = Q15_mul(IntoQ15(out_table->height), data->inv_scale_y_Q15);
    out_table->x_start = Q15toInt(x_Q15);
    out_table->y_start = Q15toInt(y_Q15);
    out_table->width = Q15toInt(width_Q15);
    out_table->height = Q15toInt(height_Q15);
    out_tile->tile_size = grid_size;
    out_tile->tile_size_h = grid_size_h;
    out_tile->x_tile = ((out_table->x_start + grid_size - 1) & -grid_size) / grid_size;
    out_tile->y_tile = ((out_table->y_start + grid_size_h - 1) & -grid_size_h) / grid_size_h;
    out_tile->width_tile = EMAP_TILE_NUM(out_table->width, grid_size);
    out_tile->height_tile = EMAP_TILE_NUM(out_table->height, grid_size_h);
    out_tile->width_tile_stride = EMAP_TILE_NUM(data->dst_img.width, grid_size);
    crop_table->x_start = 0;
    crop_table->y_start = 0;
    crop_table->width = para->config.map_width;
    crop_table->height = para->config.map_height;
    crop_table->xc = crop_table->width >> 1;
    crop_table->yc = crop_table->height >> 1;
    crop_table->reserved[0] = (int)(crop_table->width + grid_size * 2 - 1) / (int)grid_size;
    crop_table->reserved[1] = (int)(crop_table->height + grid_size_h * 2 - 1) / (int)grid_size_h;
    data->undist_width = crop_table->width;
    data->undist_height = crop_table->height;
    data->undist_xc = crop_table->xc;
    data->undist_yc = crop_table->yc;
    data->undist_width_tile = crop_table->reserved[0];
    data->undist_height_tile = crop_table->reserved[1];
    return MI_EPTZ_ERR_NONE;
}

int emap_rsc_parameter_set(float zoom, float fov_h, float fov_v, int view_index, int *m33, mi_eptz_blk *region, int out_rot, emap_data *data)
{
    emap_para *para = &data->para;
    float zoom_min = para->config.zoom_min;
    float zoom_max = para->config.zoom_max;

    para->view_index = view_index;
    para->pan = 0;
    para->tilt = 0;
    para->rotate = 0;
    zoom = zoom < zoom_max ? zoom : zoom_max;
    zoom = zoom > zoom_min ? zoom : zoom_min;
    para->zoom = zoom / 100.0f;
    para->out_rot = out_rot < 360 ? out_rot : 360;
    memcpy(para->m33, m33, sizeof(para->m33));
    para->rsc_region = *region;
    if (para->config.calib_type != EMAP_CALIB_ZOOM)
    {
        para->zl_param.fov_h = fov_h;
        para->zl_param.fov_v = fov_v;
    }
    return emap_rsc_out_init(data, para);
}

static void emap_matrix_check(float *matrix)
{
    char num = 0;
    int i;

    for (i = 0; i < 6; i++)
    {
        if (matrix[i] != 0.0f)
        {
            num++;
        }
    }
    if (!num)
    {
        puts("WARNING: Convert to indentity matrix while detecting zero matrix !!!");
        matrix[0] = 1.0f;
        matrix[4] = 1.0f;
        matrix[8] = 1.0f;
    }
}

static void emap_scan_set(emap_data *data, emap_scan *scan, float *step, float *quaternion)
{
    static const char func[] = "RSC_rotation_parameter_set";
    float scale_x = data->scale_x;
    float scale_y = data->scale_y;
    float x_center = data->out_table.xc * scale_x;
    float y_center = data->out_table.yc * scale_y;
    int x_offset = x_center < 0.0f ? (int)(x_center - 0.5) : (int)(x_center + 0.5);
    int y_offset = y_center < 0.0f ? (int)(y_center - 0.5) : (int)(y_center + 0.5);
    int x_tile = data->out_tile.x_tile;
    int y_tile = data->out_tile.y_tile;
    int width_tile = data->out_tile.width_tile;
    int height_tile = data->out_tile.height_tile;
    int tile_size = data->out_tile.tile_size;
    int tile_size_h = data->out_tile.tile_size_h;
    float angle;
    float num;

    if (data->para.deb_state & 16)
    {
        EMAP_DEBUG("y_tile", func, 368, y_tile);
        EMAP_DEBUG("x_tile", func, 369, x_tile);
        EMAP_DEBUG("h_tile", func, 370, height_tile);
        EMAP_DEBUG("w_tile", func, 371, width_tile);
        EMAP_DEBUG("tile_size", func, 372, tile_size);
        EMAP_DEBUG("tile_size_h", func, 373, tile_size_h);
    }
    angle = (unsigned int)data->para.out_rot * data->para.pi / 180.0f;
    scan->cos_rot = cosine_sll(angle);
    scan->sin_rot = sine_sll(angle);
    scan->transpose = data->transpose;
    if (scan->transpose == 1)
    {
        num = width_tile - 1;
        scan->row_stride = 1;
        scan->row_step = tile_size;
        scan->row_start = x_tile;
        scan->row_end = x_tile + width_tile;
        scan->row_scale = scale_x;
        scan->row_offset = x_offset;
        scan->col_stride = width_tile;
        scan->col_step = tile_size_h;
        scan->col_start = y_tile;
        scan->col_end = y_tile + height_tile;
        scan->col_scale = scale_y;
        scan->col_offset = y_offset;
    }
    else
    {
        num = height_tile - 1;
        scan->row_stride = width_tile;
        scan->row_step = tile_size_h;
        scan->row_start = y_tile;
        scan->row_end = y_tile + height_tile;
        scan->row_scale = scale_y;
        scan->row_offset = y_offset;
        scan->col_stride = 1;
        scan->col_step = tile_size;
        scan->col_start = x_tile;
        scan->col_end = x_tile + width_tile;
        scan->col_scale = scale_x;
        scan->col_offset = x_offset;
    }
    step[0] = (quaternion[4] - quaternion[0]) / num;
    step[1] = (quaternion[5] - quaternion[1]) / num;
    step[2] = (quaternion[6] - quaternion[2]) / num;
    step[3] = (quaternion[7] - quaternion[3]) / num;
}

static void emap_scan_rotate(float col, float row, float *in, float *out, emap_scan *scan)
{
    float cos_rot = scan->cos_rot;
    float sin_rot = scan->sin_rot;

    if (scan->transpose == 1)
    {
        in[0] = row;
        in[1] = col;
    }
    else
    {
        in[0] = col;
        in[1] = row;
    }
    out[0] = in[0] * cos_rot - in[1] * sin_rot;
    out[1] = in[0] * sin_rot + in[1] * cos_rot;
}

static int emap_rsc_quaternion(int *plm33, emap_data *data)
{
    static const char func[] = "RSC_quaternion_linear_interpolation_calculate";
    static const char *const name[] = {"plm33[0])", "plm33[1])", "plm33[2])", "plm33[3])", "plm33[4])", "plm33[5])", "plm33[6])", "plm33[7])", "plm33[8])"};
    int deb_state = data->para.deb_state;
    float step[4] = {0};
    float quaternion[9];
    float in[2];
    float point[2];
    emap_scan scan;
    emap_sphere sphere;
    Q15 *mapx = data->mapx_Q15;
    Q15 *mapy = data->mapy_Q15;
    float focal;
    float xx;
    float yy;
    float zz;
    float xy;
    float xz;
    float yz;
    float xw;
    float yw;
    float zw;
    float row_pos;
    float x;
    float y;
    float z;
    int row_index;
    int col_index;
    int i;
    int j;

    for (i = 0; i < 9; i++)
    {
        quaternion[i] = plm33[i] * (1.0f / 16384.0f);
    }
    emap_matrix_check(quaternion);
    focal = emap_focal(data);
    if (deb_state & 16)
    {
        for (i = 0; i < 9; i++)
        {
            printf("[DEBUG] func: %s, line: %d, %s: %d\n", func, 547 + i, name[i], plm33[i]);
        }
    }
    emap_scan_set(data, &scan, step, quaternion);
    sphere.distort = data->world2cam_data.distort_intensity;
    emap_sphere_parameters(data, &sphere);
    row_index = 0;
    for (i = 0; i < scan.row_end - scan.row_start; i++)
    {
        xx = (quaternion[1] + quaternion[1]) * quaternion[1];
        yy = (quaternion[2] + quaternion[2]) * quaternion[2];
        zz = (quaternion[3] + quaternion[3]) * quaternion[3];
        xy = quaternion[1] * quaternion[2];
        xz = quaternion[1] * quaternion[3];
        yz = quaternion[2] * quaternion[3];
        xw = quaternion[1] * quaternion[0];
        yw = quaternion[2] * quaternion[0];
        zw = quaternion[3] * quaternion[0];
        row_pos = (scan.row_step * (scan.row_start + i)) * scan.row_scale - (float)scan.row_offset;
        col_index = 0;
        for (j = 0; j < scan.col_end - scan.col_start; j++)
        {
            emap_scan_rotate((scan.col_step * (scan.col_start + j)) * scan.col_scale - (float)scan.col_offset, row_pos, in, point, &scan);
            emap_sphere_projection(sphere.distort, &point[0], &point[1], &sphere.inv_focal);
            x = 1.0f / focal * point[0];
            y = 1.0f / focal * point[1];
            z = 2.0f * (xz - yw) * x + 2.0f * (yz + xw) * y + (1.0f - xx - yy);
            mapx[row_index + col_index] = FloatoQ15(data->crop_table.xc + focal * (((1.0f - yy - zz) * x + 2.0f * (xy - zw) * y + 2.0f * (xz + yw)) / z));
            mapy[row_index + col_index] = FloatoQ15(data->crop_table.yc + focal * ((2.0f * (xy + zw) * x + (1.0f - xx - zz) * y + 2.0f * (yz - xw)) / z));
            col_index += scan.col_stride;
        }
        quaternion[0] += step[0];
        quaternion[1] += step[1];
        quaternion[2] += step[2];
        quaternion[3] += step[3];
        row_index += scan.row_stride;
    }
    return MI_EPTZ_ERR_NONE;
}

static int emap_rsc_normal(int *plm33, emap_data *data)
{
    static const char func[] = "RSC_normal_calculate";
    static const char *const name[] = {"plm33[0])", "plm33[1])", "plm33[2])", "plm33[3])", "plm33[4])", "plm33[5])", "plm33[6])", "plm33[7])", "plm33[8])"};
    int deb_state = data->para.deb_state;
    float scale_x = data->scale_x;
    float scale_y = data->scale_y;
    float x_center = data->out_table.xc * scale_x;
    float y_center = data->out_table.yc * scale_y;
    int x_offset = x_center < 0.0f ? (int)(x_center - 0.5) : (int)(x_center + 0.5);
    int y_offset = y_center < 0.0f ? (int)(y_center - 0.5) : (int)(y_center + 0.5);
    float matrix[9];
    Q15 *mapx = data->mapx_Q15;
    Q15 *mapy = data->mapy_Q15;
    int tile_size = data->out_tile.tile_size;
    int tile_size_h = data->out_tile.tile_size_h;
    int x_tile = data->out_tile.x_tile;
    int y_tile = data->out_tile.y_tile;
    int width_tile = data->out_tile.width_tile;
    int height_tile = data->out_tile.height_tile;
    float x;
    float y;
    int i;
    int j;

    matrix[0] = emap_fix_to_float(plm33[0], 14);
    matrix[1] = emap_fix_to_float(plm33[1], 14);
    matrix[2] = emap_fix_to_float(plm33[2], 3);
    matrix[3] = emap_fix_to_float(plm33[3], 14);
    matrix[4] = emap_fix_to_float(plm33[4], 14);
    matrix[5] = emap_fix_to_float(plm33[5], 3);
    matrix[6] = emap_fix_to_float(plm33[6], 25);
    matrix[7] = emap_fix_to_float(plm33[7], 25);
    matrix[8] = plm33[8];
    emap_matrix_check(matrix);
    matrix[2] += (float)abs((int)data->crop_table.xc - x_offset);
    matrix[5] += (float)abs((int)data->crop_table.yc - y_offset);
    if (deb_state & 16)
    {
        for (i = 0; i < 9; i++)
        {
            printf("[DEBUG] func: %s, line: %d, %s: %d\n", func, 714 + i, name[i], plm33[i]);
        }
        EMAP_DEBUG("y_tile", func, 723, y_tile);
        EMAP_DEBUG("x_tile", func, 724, x_tile);
        EMAP_DEBUG("h_tile", func, 725, height_tile);
        EMAP_DEBUG("w_tile", func, 726, width_tile);
        EMAP_DEBUG("tile_size", func, 727, tile_size);
    }
    for (i = 0; i < height_tile; i++)
    {
        y = (tile_size_h * (y_tile + i)) * scale_y;
        for (j = 0; j < width_tile; j++)
        {
            x = (tile_size * (x_tile + j)) * scale_x;
            mapx[i * width_tile + j] = FloatoQ15(matrix[0] * x + matrix[1] * y + matrix[2]);
            mapy[i * width_tile + j] = FloatoQ15(matrix[3] * x + matrix[4] * y + matrix[5]);
        }
        matrix[2] += matrix[6];
        matrix[5] += matrix[7];
    }
    return MI_EPTZ_ERR_NONE;
}

static void emap_undist_mapping(emap_data *data)
{
    int tile_size = data->out_tile.tile_size;
    int tile_size_h = data->out_tile.tile_size_h;
    int width_tile = data->out_tile.width_tile;
    int height_tile = data->out_tile.height_tile;
    int map_width = data->crop_table.width;
    int map_height = data->crop_table.height;
    Q15 *mapx = data->mapx_Q15;
    Q15 *mapy = data->mapy_Q15;
    Q15 *posmap_x = data->posmap_x_Q15;
    Q15 *posmap_y = data->posmap_y_Q15;
    Q15 inv_size_Q15 = FloatoQ15(1.0f / tile_size);
    Q15 inv_size_h_Q15 = FloatoQ15(1.0f / tile_size_h);
    int map_width_tile = (map_width + tile_size * 2 - 1) / tile_size;
    int map_height_tile = (map_height + tile_size_h * 2 - 1) / tile_size_h;
    Q15 x_max_Q15 = IntoQ15(map_width_tile - 1);
    Q15 y_max_Q15 = IntoQ15(map_height_tile - 1);
    bilinear_image src_x;
    bilinear_image src_y;
    bilinear_image dst_x;
    bilinear_image dst_y;
    bilinear_image pos_x;
    bilinear_image pos_y;
    Q15 x_Q15;
    Q15 y_Q15;
    int i;

    for (i = 0; i < width_tile * height_tile; i++)
    {
        x_Q15 = Q15_mul(mapx[i], inv_size_Q15);
        y_Q15 = Q15_mul(mapy[i], inv_size_h_Q15);
        x_Q15 = x_Q15 < x_max_Q15 ? x_Q15 : x_max_Q15;
        y_Q15 = y_Q15 < y_max_Q15 ? y_Q15 : y_max_Q15;
        posmap_x[i] = x_Q15 > 0 ? x_Q15 : 0;
        posmap_y[i] = y_Q15 > 0 ? y_Q15 : 0;
    }
    src_x.pdata = data->undist_mapx_Q15;
    src_x.width = map_width_tile;
    src_x.height = map_height_tile;
    src_y.pdata = data->undist_mapy_Q15;
    src_y.width = map_width_tile;
    src_y.height = map_height_tile;
    dst_x.pdata = mapx;
    dst_x.width = width_tile;
    dst_x.height = height_tile;
    dst_y.pdata = mapy;
    dst_y.width = width_tile;
    dst_y.height = height_tile;
    pos_x.pdata = posmap_x;
    pos_x.width = width_tile;
    pos_x.height = height_tile;
    pos_y.pdata = posmap_y;
    pos_y.width = width_tile;
    pos_y.height = height_tile;
    bilinear_linearInterpolation_Q15(&src_x, &dst_x, &pos_x, &pos_y);
    bilinear_linearInterpolation_Q15(&src_y, &dst_y, &pos_x, &pos_y);
}

static int emap_rsc_calculate(int *plm33, emap_data *data)
{
    int ret;

    if (plm33[8] == EMAP_QUATERNION)
    {
        ret = emap_rsc_quaternion(plm33, data);
    }
    else
    {
        ret = emap_rsc_normal(plm33, data);
    }
    if (data->para.config.calib_type != EMAP_CALIB_NONE)
    {
        emap_undist_mapping(data);
    }
    return ret;
}

static int emap_rsc_eis_split(int *plm33, emap_data *data)
{
    static const char func[] = "RSC_calculate_eis_split";
    static const char *const name[] = {"m33[0])", "m33[1])", "m33[2])", "m33[3])", "m33[4])", "m33[5])", "m33[6])", "m33[7])", "m33[8])"};
    int deb_state = data->para.deb_state;
    float matrix[8];
    int tile_size = data->out_tile.tile_size;
    int tile_size_h = data->out_tile.tile_size_h;
    int x_tile = data->out_tile.x_tile;
    int y_tile = data->out_tile.y_tile;
    int width_tile = data->out_tile.width_tile;
    int height_tile = data->out_tile.height_tile;
    Q15 *mapx = data->mapx_Q15;
    Q15 *mapy = data->mapy_Q15;
    float x;
    float y;
    float z;
    int i;
    int j;

    matrix[0] = emap_fix_to_float(plm33[0], 14);
    matrix[1] = emap_fix_to_float(plm33[1], 14);
    matrix[2] = emap_fix_to_float(plm33[2], 3);
    matrix[3] = emap_fix_to_float(plm33[3], 14);
    matrix[4] = emap_fix_to_float(plm33[4], 14);
    matrix[5] = emap_fix_to_float(plm33[5], 3);
    matrix[6] = emap_fix_to_float(plm33[6], 25);
    matrix[7] = emap_fix_to_float(plm33[7], 25);
    if (deb_state & 16)
    {
        for (i = 0; i < 9; i++)
        {
            printf("[DEBUG] func: %s, line: %d, %s: %d\n", func, 855 + i, name[i], i == 8 ? 1 : plm33[i]);
        }
        EMAP_DEBUG("y_tile", func, 864, y_tile);
        EMAP_DEBUG("x_tile", func, 865, x_tile);
        EMAP_DEBUG("h_tile", func, 866, height_tile);
        EMAP_DEBUG("w_tile", func, 867, width_tile);
        EMAP_DEBUG("tile_size", func, 868, tile_size);
        EMAP_DEBUG("tile_size_h", func, 869, tile_size_h);
    }
    for (i = 0; i < height_tile; i++)
    {
        y = tile_size_h * (y_tile + i);
        for (j = 0; j < width_tile; j++)
        {
            x = tile_size * (x_tile + j);
            z = matrix[6] * x + matrix[7] * y + 1.0f;
            mapx[i * width_tile + j] = FloatoQ15((matrix[0] * x + matrix[1] * y + matrix[2]) / z);
            mapy[i * width_tile + j] = FloatoQ15((matrix[3] * x + matrix[4] * y + matrix[5]) / z);
        }
    }
    return MI_EPTZ_ERR_NONE;
}

int emap_distort_update(emap_data *data)
{
    float distort;

    if (!data->para.distort_intensity)
    {
        data->boundary.outer2undist_w = data->para.config.out_width;
        data->boundary.outer2undist_h = data->para.config.out_height;
        return MI_EPTZ_ERR_NONE;
    }
    distort = data->para.distort_intensity / 100.0f;
    if (data->sphere_distort == distort)
    {
        return MI_EPTZ_ERR_NONE;
    }
    data->sphere_distort = distort;
    return emap_sphere_out_size(data, &data->boundary);
}

int emap_boundary_search(emap_data *data, emap_zoom_step *step)
{
    emap_undist_calib calib;
    int ret;

    if (data->para.config.ldc_mode != LDC_MODE_RSC && data->para.config.calib_type == EMAP_CALIB_CAL)
    {
        emap_undist_boundary_cal(data, NULL);
        return MI_EPTZ_ERR_NONE;
    }
    emap_undist_calib_fill(data, &calib);
    ret = emap_undist_boundary(data, step, &calib);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return emap_distort_update(data);
}

int emap_rsc_map_gen(emap_data *data)
{
    if (data->para.config.ldc_eis_split == 0)
    {
        if (data->para.config.calib_type == EMAP_CALIB_ZOOM)
        {
            if (data->world2cam_data.fov_v != data->para.zl_param.fov_v || data->world2cam_data.fov_h != data->para.zl_param.fov_h)
            {
                puts("zoom_lens error :  please call mi_get_map_boundary to get map and boundary first!!");
                return MI_EPTZ_ERR_RSC_PROCESS;
            }
        }
        return emap_rsc_calculate(data->para.m33, data);
    }
    if (data->para.config.ldc_eis_split == 1)
    {
        return emap_rsc_eis_split(data->para.m33, data);
    }
    return MI_EPTZ_ERR_RSC_PROCESS;
}
