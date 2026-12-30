#include "perspective.h"
#include "debug.h"
#include "out_set.h"

#define M33_SCALE_A 6.1035156e-05f
#define M33_SCALE_B 0.125f
#define M33_SCALE_C 2.9802322e-08f

int perspective_out_init(eptz_data *aptData, mi_eptz_para *aptpara)
{
    unsigned int grid = aptpara->tconfig_para.grid_size;
    unsigned int grid_h = aptpara->tconfig_para.grid_size_h;
    unsigned int map_width, map_height;
    eptz_out_tile *ptout_tile = &aptData->out_tile;

    out_set_projective(aptpara, &ptout_tile->flip_mode, &aptData->dst_img, &aptData->out_table);
    map_height = aptpara->tconfig_para.map_height;
    map_width = aptpara->tconfig_para.map_width;
    ptout_tile->tile_size = grid;
    ptout_tile->tile_size_h = grid_h;
    ptout_tile->x_tile_start = ((aptData->out_table.ulx_start + grid - 1) & -grid) / grid;
    ptout_tile->out_width_tile_stride = EPTZ_TILE_NUM(aptData->dst_img.ulwidth, grid);
    ptout_tile->y_tile_start = ((aptData->out_table.uly_start + grid_h - 1) & -grid_h) / grid_h;
    ptout_tile->out_width_tile = EPTZ_TILE_NUM(aptData->out_table.ulwidth, grid);
    ptout_tile->out_height_tile = EPTZ_TILE_NUM(aptData->out_table.ulheight, grid_h);
    aptData->crop_table.ulwidth = map_width;
    aptData->crop_table.ulxc = map_width >> 1;
    aptData->crop_table.ulheight = map_height;
    aptData->crop_table.ulyc = map_height >> 1;
    aptData->crop_table.ulx_start = 0;
    aptData->crop_table.uly_start = 0;

    return MI_EPTZ_ERR_NONE;
}

int perspective_parameter_set(int view_index, float *m33, eptz_data *aptData)
{
    int i;

    aptData->para.view_index = view_index;
    for (i = 0; i < 9; i++)
        aptData->para.m33[i] = m33[i];

    return perspective_out_init(aptData, &aptData->para);
}

int perspective_process(int *m33, eptz_data *aptData)
{
    float m0 = m33[0];
    float m1 = m33[1];
    float m2 = m33[2];
    float m3 = m33[3];
    int out_height_tile = aptData->out_tile.out_height_tile;
    float m4 = m33[4];
    float m5 = m33[5];
    int out_width_tile = aptData->out_tile.out_width_tile;
    int width_tile = aptData->out_tile.x_tile_start + out_width_tile;
    int height_tile = out_height_tile + aptData->out_tile.y_tile_start;
    int tile_size_h = aptData->out_tile.tile_size_h;
    float m8 = m33[8];
    float m6 = m33[6];
    float m7 = m33[7];
    Q15 *mapx_Q15 = aptData->mapx_Q15;
    Q15 *mapy_Q15 = aptData->mapy_Q15;
    int tile_size = aptData->out_tile.tile_size;
    int i, j, x, y;
    int index;

    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, m33[0]): %f\n", __FUNCTION__, 173, m0 * M33_SCALE_A);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, m33[1]): %f\n", __FUNCTION__, 174, m1 * M33_SCALE_A);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, m33[2]): %f\n", __FUNCTION__, 175, m2 * M33_SCALE_B);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, m33[3]): %f\n", __FUNCTION__, 176, m3 * M33_SCALE_A);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, m33[4]): %f\n", __FUNCTION__, 177, m4 * M33_SCALE_A);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, m33[5]): %f\n", __FUNCTION__, 178, m5 * M33_SCALE_B);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, m33[6]): %f\n", __FUNCTION__, 179, m6 * M33_SCALE_C);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, m33[7]): %f\n", __FUNCTION__, 180, m7 * M33_SCALE_C);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, m33[8]): %f\n", __FUNCTION__, 181, m8 * M33_SCALE_B);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, h_tile: %d\n", __FUNCTION__, 182, out_height_tile);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, w_tile: %d\n", __FUNCTION__, 183, out_width_tile);
    EPTZ_PRINT(DEB_LEVEL_FUNC, "[DEBUG] func: %s, line: %d, tile_size: %d\n", __FUNCTION__, 184, tile_size);

    index = 0;
    y = 0;
    for (j = 0; j < height_tile; j++)
    {
        float fy = y;

        x = 0;
        for (i = 0; i < width_tile; i++)
        {
            float fx = x;
            float w;

            x += tile_size;
            w = m8 * M33_SCALE_B + m7 * M33_SCALE_C * fy + m6 * M33_SCALE_C * fx;
            mapx_Q15[index + i] = FloatoQ15((m2 * M33_SCALE_B + m1 * M33_SCALE_A * fy + m0 * M33_SCALE_A * fx) / w);
            mapy_Q15[index + i] = FloatoQ15((m5 * M33_SCALE_B + m4 * M33_SCALE_A * fy + m3 * M33_SCALE_A * fx) / w);
        }
        y += tile_size_h;
        index += out_width_tile;
    }

    return MI_EPTZ_ERR_NONE;
}

int perspective_map_gen(eptz_data *aptData)
{
    return perspective_process((int *)aptData->para.m33, aptData);
}
