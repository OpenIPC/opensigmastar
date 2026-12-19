#include "bypass.h"
#include "math-sll.h"
#include "out_set.h"

int bypass_out_init(eptz_data *apteptzData, mi_eptz_para *apteptz_para)
{
    unsigned int grid = apteptz_para->tconfig_para.grid_size;
    unsigned int grid_h = apteptz_para->tconfig_para.grid_size_h;
    eptz_out_tile *ptout_tile = &apteptzData->out_tile;

    out_set_bypass(apteptz_para, &ptout_tile->out_rot, &ptout_tile->flip_mode, &apteptzData->dst_img, &apteptzData->out_table);
    ptout_tile->tile_size = grid;
    ptout_tile->tile_size_h = grid_h;
    ptout_tile->out_width_tile = EPTZ_TILE_NUM(apteptzData->out_table.ulwidth, grid);
    ptout_tile->out_height_tile = EPTZ_TILE_NUM(apteptzData->out_table.ulheight, grid_h);
    ptout_tile->out_width_tile_stride = ((ptout_tile->out_width_tile + 1) >> 1) << 2;

    return MI_EPTZ_ERR_NONE;
}

int bypass_parameter_set(int v_index, int out_rot, eptz_data *apteptzData)
{
    apteptzData->para.view_index = v_index;
    apteptzData->para.out_rot = out_rot;

    return bypass_out_init(apteptzData, &apteptzData->para);
}

int bypass_calculate(eptz_data *apteptzData)
{
    int table_xc = apteptzData->out_table.ulxc;
    float pi = apteptzData->para.pi;
    int table_yc = apteptzData->out_table.ulyc;
    int src_height = apteptzData->src_img.ulheight;
    int table_height = apteptzData->out_table.ulheight;
    int src_width = apteptzData->src_img.ulwidth;
    int table_width = apteptzData->out_table.ulwidth;
    int tile_size = apteptzData->out_tile.tile_size;
    int tile_size_h = apteptzData->out_tile.tile_size_h;
    int out_width_tile = apteptzData->out_tile.out_width_tile;
    int out_height_tile = apteptzData->out_tile.out_height_tile;
    Q15 *mapx_Q15 = apteptzData->mapx_Q15;
    Q15 *mapy_Q15 = apteptzData->mapy_Q15;
    unsigned int out_rot = apteptzData->out_tile.out_rot;
    Q15 xc_Q15 = IntoQ15(table_xc);
    Q15 yc_Q15 = IntoQ15(table_yc);
    Q15 x_scale_Q15 = FloatoQ15((float)src_width / (float)table_width);
    Q15 y_scale_Q15 = FloatoQ15((float)src_height / (float)table_height);
    float rot = (float)out_rot * pi * DEG2RAD_HALF;
    Q15 cos_rot_Q15 = FloatoQ15(cosine_sll(rot));
    Q15 sin_rot_Q15 = FloatoQ15(sine_sll(rot));
    int i, j, x, y, dx, dy;
    int index = 0;

    y = 0;
    for (j = 0; j < out_height_tile; j++)
    {
        if (y >= table_height)
            y = table_height;
        dy = y - table_yc;
        x = 0;
        for (i = 0; i < out_width_tile; i++)
        {
            Q15 rx_Q15, ry_Q15;

            if (x >= table_width)
                x = table_width;
            dx = x - table_xc;
            rx_Q15 = Q15_sub(dx * cos_rot_Q15, dy * sin_rot_Q15);
            ry_Q15 = Q15_add(dx * sin_rot_Q15, dy * cos_rot_Q15);
            rx_Q15 = Q15_add(rx_Q15, xc_Q15);
            ry_Q15 = Q15_add(ry_Q15, yc_Q15);
            mapx_Q15[index + i] = Q15_mul(rx_Q15, x_scale_Q15);
            mapy_Q15[index + i] = Q15_mul(ry_Q15, y_scale_Q15);
            x += tile_size;
        }
        index += out_width_tile;
        y += tile_size_h;
    }

    return MI_EPTZ_ERR_NONE;
}

int bypass_process(eptz_data *apteptzData)
{
    return bypass_calculate(apteptzData);
}

int bypass_map_gen(eptz_data *apteptzData)
{
    return bypass_calculate(apteptzData);
}
