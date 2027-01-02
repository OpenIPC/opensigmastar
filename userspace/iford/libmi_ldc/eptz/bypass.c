#include "bypass.h"
#include "math-sll.h"
#include "out_set.h"
#include "q15.h"
#include "mi_eptz_linux.h"

int bypass_out_init(eptz_data *apteptzData, mi_eptz_para *apteptz_para)
{
    int ret = MI_EPTZ_ERR_NONE;
    eptz_out_tile *out_tile = &apteptzData->out_tile;
    eptz_image_data *dst_img = &apteptzData->dst_img;
    eptz_image_data *out_table = &apteptzData->out_table;
    unsigned int width = 0;
    unsigned int height = 0;
    int grid_size = 0;
    int grid_size_h = 0;
    int grid_size_mask = 0;
    int grid_size_h_mask = 0;
    unsigned int grid_size_sum;
    unsigned int grid_size_h_sum;

    grid_size = apteptz_para->tconfig_para.grid_size;
    grid_size_h = apteptz_para->tconfig_para.grid_size_h;
    grid_size_mask = -grid_size;
    grid_size_h_mask = -grid_size_h;
    out_set_bypass(apteptz_para, &out_tile->out_rot, &out_tile->flip_mode, dst_img, out_table);
    width = out_table->ulwidth;
    height = out_table->ulheight;
    out_tile->tile_size = grid_size;
    out_tile->tile_size_h = grid_size_h;
    grid_size_sum = grid_size + (grid_size_mask & (grid_size + width - 1));
    grid_size_h_sum = grid_size_h + (grid_size_h_mask & (grid_size_h + height - 1));
    out_tile->out_width_tile = grid_size_sum / grid_size;
    out_tile->out_height_tile = grid_size_h_sum / grid_size_h;
    out_tile->out_width_tile_stride = (out_tile->out_width_tile + 1 >> 1) * 4;
    return ret;
}

int bypass_parameter_set(int v_index, int out_rot, eptz_data *apteptzData)
{
    int ret = MI_EPTZ_ERR_NONE;
    eptz_data *ptz_data = apteptzData;

    ptz_data->para.view_index = v_index;
    ptz_data->para.out_rot = out_rot;
    ret = bypass_out_init(apteptzData, &ptz_data->para);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}

void bypass_coordination_SrctoO(Q15 x_Q15, Q15 y_Q15, Q15 z_Q15, pointQ15 *xy_Q15, mode_const *aptconst)
{
    x_Q15 = Q15_div(x_Q15, aptconst->ratio_x_Q15);
    y_Q15 = Q15_div(y_Q15, aptconst->ratio_y_Q15);
    x_Q15 = Q15_sub(x_Q15, aptconst->xc_Q15);
    y_Q15 = Q15_sub(y_Q15, aptconst->yc_Q15);
    xy_Q15->x = Q15_add(Q15toFloat(x_Q15) * aptconst->cos_rot_Q15, Q15toFloat(y_Q15) * aptconst->sin_rot_Q15);
    xy_Q15->y = Q15_sub(Q15toFloat(y_Q15) * aptconst->cos_rot_Q15, Q15toFloat(x_Q15) * aptconst->sin_rot_Q15);
    xy_Q15->x = Q15_add(xy_Q15->x, aptconst->xc_Q15);
    xy_Q15->y = Q15_add(xy_Q15->y, aptconst->yc_Q15);
}

int bypass_calculate(eptz_data *apteptzData)
{
    int ret = MI_EPTZ_ERR_NONE;
    int tile_size_ = 0;
    int tile_size_h_ = 0;
    int j;
    int i;
    unsigned int tile_size__diff = 0;
    unsigned int tile_size_h__diff = 0;
    int width = 0;
    int height = 0;
    int width2 = 0;
    int height2 = 0;
    int out_width_tile = 0;
    int out_height_tile = 0;
    unsigned int tile_size = 0;
    unsigned int tile_size_h = 0;
    unsigned int xc = 0;
    unsigned int yc = 0;
    unsigned int out_rot = 0;
    float angle = 0.0f;
    float pi = 0.0f;
    Q15 cos_angle_Q15 = 0;
    Q15 sin_angle_Q15 = 0;
    Q15 a = 0;
    Q15 a2 = 0;
    Q15 v104 = 0;
    Q15 v108 = 0;
    Q15 xc_Q15 = 0;
    Q15 yc_Q15 = 0;
    Q15 width2_Q15 = 0;
    Q15 height2_Q15 = 0;
    Q15 *mapx_Q15;
    Q15 *mapy_Q15;

    width = apteptzData->src_img.ulwidth;
    height = apteptzData->src_img.ulheight;
    width2 = apteptzData->out_table.ulwidth;
    height2 = apteptzData->out_table.ulheight;
    tile_size = apteptzData->out_tile.tile_size;
    tile_size_h = apteptzData->out_tile.tile_size_h;
    out_width_tile = apteptzData->out_tile.out_width_tile;
    out_height_tile = apteptzData->out_tile.out_height_tile;
    mapx_Q15 = apteptzData->mapx_Q15;
    mapy_Q15 = apteptzData->mapy_Q15;
    out_rot = apteptzData->out_tile.out_rot;
    xc = apteptzData->out_table.ulxc;
    yc = apteptzData->out_table.ulyc;
    pi = apteptzData->para.pi;
    xc_Q15 = IntoQ15(xc);
    yc_Q15 = IntoQ15(yc);
    width2_Q15 = FloatoQ15((float)width / (float)width2);
    height2_Q15 = FloatoQ15((float)height / (float)height2);
    angle = out_rot * pi / 1.8e2f;
    cos_angle_Q15 = FloatoQ15(cosine_sll(angle));
    sin_angle_Q15 = FloatoQ15(sine_sll(angle));
    i = 0;
    tile_size_h_ = 0;
    while (i < out_height_tile)
    {
        tile_size_h_ = tile_size_h_ < height2 ? tile_size_h_ : height2;
        j = 0;
        tile_size_ = 0;
        while (j < out_width_tile)
        {
            tile_size_ = tile_size_ < width2 ? tile_size_ : width2;
            tile_size__diff = tile_size_ - xc;
            tile_size_h__diff = tile_size_h_ - yc;
            a = Q15_sub(tile_size__diff * cos_angle_Q15, tile_size_h__diff * sin_angle_Q15);
            a2 = Q15_add(tile_size__diff * sin_angle_Q15, tile_size_h__diff * cos_angle_Q15);
            a = Q15_add(a, xc_Q15);
            a2 = Q15_add(a2, yc_Q15);
            v104 = Q15_mul(a, width2_Q15);
            v108 = Q15_mul(a2, height2_Q15);
            mapx_Q15[i * out_width_tile + j] = v104;
            mapy_Q15[i * out_width_tile + j] = v108;
            j++;
            tile_size_ += tile_size;
        }
        i++;
        tile_size_h_ += tile_size_h;
    }
    return ret;
}

int bypass_process(eptz_data *apteptzData)
{
    int ret = MI_EPTZ_ERR_NONE;

    ret = bypass_calculate(apteptzData);
    return ret;
}

int bypass_map_gen(eptz_data *apteptzData)
{
    int ret = MI_EPTZ_ERR_NONE;
    eptz_data *ptz_data = apteptzData;

    ret = bypass_process(ptz_data);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}
