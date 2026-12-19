#include "rs_correct.h"
#include "bilinear.h"
#include "debug.h"
#include "math-sll.h"
#include "out_set.h"

#define M33_SCALE_A 6.1035156e-05f
#define M33_SCALE_B 0.125f
#define M33_SCALE_C 2.9802322e-08f

int RSC_out_init(eptz_data *aptrscData, mi_eptz_para *aptrsc_para)
{
    unsigned int grid = aptrsc_para->tconfig_para.grid_size;
    unsigned int grid_h = aptrsc_para->tconfig_para.grid_size_h;
    unsigned int map_width, map_height;
    eptz_out_tile *ptout_tile = &aptrscData->out_tile;

    if (out_set_RSC(aptrsc_para, &ptout_tile->flip_mode, &aptrscData->dst_img, &aptrscData->out_table) != 0)
        return MI_EPTZ_ERR_RSC_OUT_INIT;

    map_width = aptrsc_para->tconfig_para.map_width;
    map_height = aptrsc_para->tconfig_para.map_height;
    ptout_tile->tile_size = grid;
    ptout_tile->out_width_tile_stride = EPTZ_TILE_NUM(aptrscData->dst_img.ulwidth, grid);
    ptout_tile->out_width_tile = EPTZ_TILE_NUM(aptrscData->out_table.ulwidth, grid);
    ptout_tile->tile_size_h = grid_h;
    ptout_tile->x_tile_start = ((aptrscData->out_table.ulx_start + grid - 1) & -grid) / grid;
    ptout_tile->out_height_tile = EPTZ_TILE_NUM(aptrscData->out_table.ulheight, grid_h);
    ptout_tile->y_tile_start = ((aptrscData->out_table.uly_start + grid_h - 1) & -grid_h) / grid_h;
    aptrscData->crop_table.ulx_start = 0;
    aptrscData->crop_table.uly_start = 0;
    aptrscData->crop_table.ulwidth = map_width;
    aptrscData->crop_table.ulxc = map_width >> 1;
    aptrscData->crop_table.ulheight = map_height;
    aptrscData->crop_table.ulyc = map_height >> 1;

    return MI_EPTZ_ERR_NONE;
}

int RSC_parameter_set(int view_index, float zoom, float *m33, mi_eptz_blk *aptrsc_region, eptz_data *aptrscpData)
{
    mi_eptz_para *ptrsc_para = &aptrscpData->para;
    float zoom_max = ptrsc_para->tconfig_para.zoom_max;
    float zoom_min = ptrsc_para->tconfig_para.zoom_min;
    int i;

    ptrsc_para->view_index = view_index;
    ptrsc_para->pan = 0;
    ptrsc_para->tilt = 0;
    ptrsc_para->rotate = 0;
    if (zoom < zoom_max)
        zoom_max = zoom;
    if (zoom_min < zoom_max)
        zoom_min = zoom_max;
    ptrsc_para->zoom = zoom_min * 0.01f;
    ptrsc_para->out_rot = 0;
    for (i = 0; i < 9; i++)
        ptrsc_para->m33[i] = m33[i];
    ptrsc_para->rsc_region = *aptrsc_region;

    return RSC_out_init(aptrscpData, ptrsc_para);
}

int RSC_calculate(float afzoom, int *m33, mi_eptz_blk *aptrsc_region, eptz_data *aptrsc_data)
{
    int x_offset = aptrsc_data->crop_table.ulxc - aptrsc_data->out_table.ulxc;
    int y_offset = aptrsc_data->crop_table.ulyc - aptrsc_data->out_table.ulyc;
    float m0, m1, m2, m3, m4, m5;
    int x_tile_start = aptrsc_data->out_tile.x_tile_start;
    int crop_width = aptrsc_data->crop_table.ulwidth;
    float *disp_mapy = aptrsc_data->mapy_float;
    unsigned int tile_size_h = aptrsc_data->out_tile.tile_size_h;
    int out_height_tile = aptrsc_data->out_tile.out_height_tile;
    Q15 *mapx_Q15 = aptrsc_data->mapx_Q15;
    int y_tile_start = aptrsc_data->out_tile.y_tile_start;
    Q15 *mapy_Q15 = aptrsc_data->mapy_Q15;
    int crop_height = aptrsc_data->crop_table.ulheight;
    float *disp_mapx = aptrsc_data->mapx_float;
    unsigned int tile_size = aptrsc_data->out_tile.tile_size;
    unsigned int out_width_tile = aptrsc_data->out_tile.out_width_tile;
    float *posmap_x = aptrsc_data->rsc_posmap_x;
    float *posmap_y = aptrsc_data->rsc_posmap_y;
    float *dst_mapx = aptrsc_data->rsc_dst_mapx;
    float *dst_mapy = aptrsc_data->rsc_dst_mapy;
    float m2_offset, m5_offset;
    float inv_tile, inv_tile_h;
    int i, j, x, y;
    int index;
    bilinear_image tsrc_mapx, tsrc_mapy, tdst_mapx, tdst_mapy, tposx, tposy;

    if (x_offset < 0)
        x_offset = -x_offset;
    if (y_offset < 0)
        y_offset = -y_offset;
    m2 = m33[2];
    m0 = m33[0];
    m1 = m33[1];
    m3 = m33[3];
    m5 = m33[5];
    m4 = m33[4];
    m2_offset = (float)x_offset + m2 * M33_SCALE_B;
    m5_offset = (float)y_offset + m5 * M33_SCALE_B;
    m0 = m0 * M33_SCALE_A;
    m1 = m1 * M33_SCALE_A;
    m3 = m3 * M33_SCALE_A;
    m4 = m4 * M33_SCALE_A;

    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, m33[0]): %f\n", __FUNCTION__, 297, m0);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, m33[1]): %f\n", __FUNCTION__, 298, m1);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, m33[2]): %f\n", __FUNCTION__, 299, m2_offset);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, m33[3]): %f\n", __FUNCTION__, 300, m3);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, m33[4]): %f\n", __FUNCTION__, 301, m4);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, m33[5]): %f\n", __FUNCTION__, 302, m5_offset);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, m33[6]): %f\n", __FUNCTION__, 303, (float)m33[6] * M33_SCALE_C);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, m33[7]): %f\n", __FUNCTION__, 304, (float)m33[7] * M33_SCALE_C);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, m33[8]): %f\n", __FUNCTION__, 305, (float)m33[8]);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, h_tile: %d\n", __FUNCTION__, 306, out_height_tile);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, w_tile: %d\n", __FUNCTION__, 307, out_width_tile);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, tile_size: %d\n", __FUNCTION__, 308, tile_size);

    y = tile_size_h * y_tile_start;
    if (out_height_tile > 0)
    {
        inv_tile = 1.0f / (float)tile_size;
        inv_tile_h = 1.0f / (float)tile_size_h;
        index = 0;
        for (j = 0; j < out_height_tile; j++)
        {
            float fy = y;
            float row_x = m2_offset + m1 * fy;
            float row_y = m5_offset + m4 * fy;

            x = tile_size * x_tile_start;
            for (i = 0; i < (int)out_width_tile; i++)
            {
                float fx = x;

                posmap_x[index + i] = (row_x + m0 * fx) * inv_tile;
                posmap_y[index + i] = (row_y + m3 * fx) * inv_tile_h;
                x += tile_size;
            }
            index += out_width_tile;
            y += tile_size_h;
        }
    }

    tsrc_mapx.pdata = disp_mapx;
    tsrc_mapx.width = (crop_width - 1 + tile_size * 2) / tile_size;
    tsrc_mapx.height = (crop_height - 1 + tile_size_h * 2) / tile_size_h;
    tsrc_mapy.pdata = disp_mapy;
    tsrc_mapy.width = tsrc_mapx.width;
    tsrc_mapy.height = tsrc_mapx.height;
    tdst_mapx.pdata = dst_mapx;
    tdst_mapx.width = out_width_tile;
    tdst_mapx.height = out_height_tile;
    tdst_mapy.pdata = dst_mapy;
    tdst_mapy.width = out_width_tile;
    tdst_mapy.height = out_height_tile;
    tposx.pdata = posmap_x;
    tposx.width = out_width_tile;
    tposx.height = out_height_tile;
    tposy.pdata = posmap_y;
    tposy.width = out_width_tile;
    tposy.height = out_height_tile;
    bilinear_linearInterpolation_rsc_mode(&tsrc_mapx, &tdst_mapx, &tposx, &tposy);
    bilinear_linearInterpolation_rsc_mode(&tsrc_mapy, &tdst_mapy, &tposx, &tposy);

    for (i = 0; i < out_height_tile * (int)out_width_tile; i++)
    {
        mapx_Q15[i] = FloatoQ15(((float *)tdst_mapx.pdata)[i]);
        mapy_Q15[i] = FloatoQ15(((float *)tdst_mapy.pdata)[i]);
        EPTZ_PRINT(DEB_LEVEL_MAP, "[DEBUG] func: %s, line: %d, tMaposx, tMaposy): %d, %d\n", __FUNCTION__, 382,
                   (int)((float *)tposx.pdata)[i], (int)((float *)tposy.pdata)[i]);
        EPTZ_PRINT(DEB_LEVEL_MAP, "[DEBUG] func: %s, line: %d, tdstMapx, tdstMapy): %d, %d\n", __FUNCTION__, 383,
                   (int)((float *)tdst_mapx.pdata)[i], (int)((float *)tdst_mapy.pdata)[i]);
    }

    return MI_EPTZ_ERR_NONE;
}

int RSC_calculate_eis_split(int *m33, eptz_data *aptrsc_data)
{
    float m0 = m33[0];
    float m1 = m33[1];
    float m2 = m33[2];
    float m5 = m33[5];
    float m6 = m33[6];
    float m3 = m33[3];
    int out_height_tile = aptrsc_data->out_tile.out_height_tile;
    float m4 = m33[4];
    float m7 = m33[7];
    float m8 = 1.0f;
    Q15 *mapx_Q15 = aptrsc_data->mapx_Q15;
    Q15 *mapy_Q15 = aptrsc_data->mapy_Q15;
    int x_tile_start, tile_size, tile_size_h, y_tile_start;
    int out_width_tile;
    float *dst_mapx, *dst_mapy;
    int i, j, x, y;
    int index;

    m0 = m0 * M33_SCALE_A;
    m3 = m3 * M33_SCALE_A;
    m6 = m6 * M33_SCALE_C;
    x_tile_start = aptrsc_data->out_tile.x_tile_start;
    tile_size = aptrsc_data->out_tile.tile_size;
    tile_size_h = aptrsc_data->out_tile.tile_size_h;
    y_tile_start = aptrsc_data->out_tile.y_tile_start;
    out_width_tile = aptrsc_data->out_tile.out_width_tile;
    dst_mapx = aptrsc_data->rsc_dst_mapx;
    dst_mapy = aptrsc_data->rsc_dst_mapy;

    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, m33[0]): %d\n", __FUNCTION__, 472, (int)m0);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, m33[1]): %d\n", __FUNCTION__, 473, (int)(m1 * M33_SCALE_A));
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, m33[2]): %d\n", __FUNCTION__, 474, (int)(m2 * M33_SCALE_B));
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, m33[3]): %d\n", __FUNCTION__, 475, (int)m3);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, m33[4]): %d\n", __FUNCTION__, 476, (int)(m4 * M33_SCALE_A));
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, m33[5]): %d\n", __FUNCTION__, 477, (int)(m5 * M33_SCALE_B));
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, m33[6]): %d\n", __FUNCTION__, 478, (int)m6);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, m33[7]): %d\n", __FUNCTION__, 479, (int)(m7 * M33_SCALE_C));
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, m33[8]): %d\n", __FUNCTION__, 480, (int)m8);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, h_tile: %d\n", __FUNCTION__, 481, out_height_tile);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, w_tile: %d\n", __FUNCTION__, 482, out_width_tile);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, tile_size: %d\n", __FUNCTION__, 483, tile_size);

    index = 0;
    y = tile_size_h * y_tile_start;
    for (j = 0; j < out_height_tile; j++)
    {
        float fy = y;
        float row_w = m7 * M33_SCALE_C * fy + m8;
        float row_x = m2 * M33_SCALE_B + m1 * M33_SCALE_A * fy;
        float row_y = m5 * M33_SCALE_B + m4 * M33_SCALE_A * fy;

        x = tile_size * x_tile_start;
        for (i = 0; i < out_width_tile; i++)
        {
            float fx = x;
            float w = row_w + m6 * fx;

            dst_mapx[index + i] = (row_x + m0 * fx) / w;
            dst_mapy[index + i] = (row_y + m3 * fx) / w;
            x += tile_size;
        }
        index += out_width_tile;
        y += tile_size_h;
    }

    for (i = 0; i < out_height_tile * out_width_tile; i++)
    {
        mapx_Q15[i] = FloatoQ15(dst_mapx[i]);
        mapy_Q15[i] = FloatoQ15(dst_mapy[i]);
        EPTZ_PRINT(DEB_LEVEL_MAP, "[DEBUG] func: %s, line: %d, tdstMapx, tdstMapy): %d, %d\n", __FUNCTION__, 522,
                   (int)dst_mapx[i], (int)dst_mapy[i]);
    }

    return MI_EPTZ_ERR_NONE;
}

int RSC_dispmap_gen(float zoom, eptz_data *aptrscData, float *disp_mapx, float *disp_mapy)
{
    float fc = aptrscData->para.fc;
    float tan_half_fov = tan_sll(aptrscData->para.fov * 0.5f);
    int crop_width, crop_height, tile_size, tile_size_h;
    int out_width_tile, out_height_tile;
    int src_width, src_height;
    float width, height;
    int i, j, x, y;
    int index;

    if (tan_half_fov == 0 || fc == 0 || zoom == 0)
        return MI_EPTZ_ERR_INVALID_PARAMETER_EPTZ;

    crop_width = aptrscData->crop_table.ulwidth;
    tile_size = aptrscData->out_tile.tile_size;
    crop_height = aptrscData->crop_table.ulheight;
    tile_size_h = aptrscData->out_tile.tile_size_h;
    out_height_tile = (crop_height - 1 + tile_size_h * 2) / tile_size_h;
    src_width = aptrscData->src_img.ulwidth;
    src_height = aptrscData->src_img.ulheight;
    out_width_tile = (crop_width - 1 + tile_size * 2) / tile_size;

    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, aptrsc_data->crop_table.ulwidth): %d\n", __FUNCTION__, 576, crop_width);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, aptrsc_data->crop_table.ulheight): %d\n", __FUNCTION__, 577,
               aptrscData->crop_table.ulheight);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, out_width_tile): %d\n", __FUNCTION__, 578, out_width_tile);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, out_height_tile): %d\n", __FUNCTION__, 579, out_height_tile);

    width = crop_width;
    height = crop_height;
    index = 0;
    y = 0;
    for (j = 0; j < out_height_tile; j++)
    {
        float fy;

        if (y >= crop_height)
            y = crop_height;
        fy = y * src_height;
        x = 0;
        for (i = 0; i < out_width_tile; i++)
        {
            if (x >= crop_width)
                x = crop_width;
            disp_mapx[index + i] = (float)(x * src_width) * (1.0f / width);
            disp_mapy[index + i] = fy * (1.0f / height);
            x += tile_size;
        }
        index += out_width_tile;
        y += tile_size_h;
    }

    return MI_EPTZ_ERR_NONE;
}

int RSC_process(float afzoom, int *m33, mi_eptz_blk *aptrsc_region, eptz_data *apterpData)
{
    if (apterpData->para.tconfig_para.ldc_eis_split == 0)
        return RSC_calculate(afzoom, m33, aptrsc_region, apterpData);
    if (apterpData->para.tconfig_para.ldc_eis_split == 1)
        return RSC_calculate_eis_split(m33, apterpData);

    return MI_EPTZ_ERR_RSC_PROCESS;
}

int RSC_map_gen(eptz_data *aptrscData)
{
    if (aptrscData->para.tconfig_para.ldc_eis_split == 0)
        return RSC_calculate(aptrscData->para.zoom, (int *)aptrscData->para.m33, &aptrscData->para.rsc_region, aptrscData);
    if (aptrscData->para.tconfig_para.ldc_eis_split == 1)
        return RSC_calculate_eis_split((int *)aptrscData->para.m33, aptrscData);

    return MI_EPTZ_ERR_RSC_PROCESS;
}
