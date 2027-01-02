#include <stdio.h>
#include <string.h>
#include "perspective.h"
#include "debug.h"
#include "out_set.h"
#include "q15.h"
#include "rs_correct.h"
#include "mi_eptz_linux.h"

int perspective_out_init(eptz_data *aptData, mi_eptz_para *aptpara)
{
    int ret = MI_EPTZ_ERR_NONE;
    eptz_out_tile *out_tile = &aptData->out_tile;
    eptz_image_data *dst_img = &aptData->dst_img;
    eptz_image_data *out_table = &aptData->out_table;
    eptz_image_data *crop_table = &aptData->crop_table;
    unsigned int width = 0;
    unsigned int height = 0;
    unsigned int x_start = 0;
    unsigned int y_start = 0;
    unsigned int grid_size_sum = 0;
    unsigned int grid_size_h_sum = 0;
    unsigned int grid_size_sum2 = 0;
    unsigned int grid_size_h_sum2 = 0;
    int grid_size = 0;
    int grid_size_h = 0;
    int grid_size_mask = 0;
    int grid_size_h_mask = 0;
    unsigned int v76 = 0;

    grid_size = aptpara->tconfig_para.grid_size;
    grid_size_h = aptpara->tconfig_para.grid_size_h;
    grid_size_mask = -grid_size;
    grid_size_h_mask = -grid_size_h;
    out_set_projective(aptpara, &out_tile->flip_mode, dst_img, out_table);
    x_start = out_table->ulx_start;
    y_start = out_table->uly_start;
    width = out_table->ulwidth;
    height = out_table->ulheight;
    out_tile->tile_size = grid_size;
    out_tile->tile_size_h = grid_size_h;
    grid_size_sum2 = (grid_size + x_start - 1) & grid_size_mask;
    grid_size_h_sum2 = (grid_size_h + y_start - 1) & grid_size_h_mask;
    grid_size_sum = grid_size + (grid_size_mask & (grid_size + width - 1));
    grid_size_h_sum = grid_size_h + (grid_size_h_mask & (grid_size_h + height - 1));
    v76 = ((dst_img->ulwidth + grid_size - 1) & grid_size_mask) + grid_size;
    out_tile->x_tile_start = grid_size_sum2 / grid_size;
    out_tile->y_tile_start = grid_size_h_sum2 / grid_size_h;
    out_tile->out_width_tile = grid_size_sum / grid_size;
    out_tile->out_height_tile = grid_size_h_sum / grid_size_h;
    out_tile->out_width_tile_stride = v76 / grid_size;
    crop_table->ulx_start = 0;
    crop_table->uly_start = 0;
    crop_table->ulwidth = aptpara->tconfig_para.map_width;
    crop_table->ulheight = aptpara->tconfig_para.map_height;
    crop_table->ulxc = crop_table->ulwidth >> 1;
    crop_table->ulyc = crop_table->ulheight >> 1;
    return ret;
}

int perspective_parameter_set(int view_index, float *m33, eptz_data *aptData)
{
    int ret = MI_EPTZ_ERR_NONE;
    eptz_data *data = aptData;

    data->para.view_index = view_index;
    memcpy(data->para.m33, m33, 36);
    ret = perspective_out_init(aptData, &data->para);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}

int perspective_process(int *m33, eptz_data *aptData)
{
    int ret = MI_EPTZ_ERR_NONE;
    float tile_size___mul = 0.0f;
    float tile_size___mul2 = 0.0f;
    float tile_size___mul3 = 0.0f;
    unsigned int x_tile_start = 0;
    unsigned int y_tile_start = 0;
    unsigned int out_width_tile = 0;
    unsigned int out_height_tile = 0;
    unsigned int y_tile_start_ = 0;
    int y_tile_start__sum = 0;
    unsigned int x_tile_start_ = 0;
    int x_tile_start__sum = 0;
    int i_ = 0;
    unsigned int out_width_tile_ = 0;
    unsigned int tile_size = 0;
    unsigned int tile_size_h = 0;
    unsigned int tile_size_ = 0;
    unsigned int tile_size_h_ = 0;
    int i;
    int v32;
    int tile_size__ = 0;
    int tile_size_h__ = 0;
    int *m33_2 = m33;
    Q15 *mapx_Q15;
    Q15 *mapy_Q15;
    float v116;
    float v120;
    float v124;
    float v128;
    float v132;
    float v136;
    float v140;
    float v144;
    float v148;

    v148 = FIX_TO_FLOAT(*m33_2, 14);
    v144 = FIX_TO_FLOAT(m33_2[1], 14);
    v140 = FIX_TO_FLOAT(m33_2[2], 3);
    v136 = FIX_TO_FLOAT(m33_2[3], 14);
    v132 = FIX_TO_FLOAT(m33_2[4], 14);
    v128 = FIX_TO_FLOAT(m33_2[5], 3);
    v124 = FIX_TO_FLOAT(m33_2[6], 25);
    v120 = FIX_TO_FLOAT(m33_2[7], 25);
    v116 = FIX_TO_FLOAT(m33_2[8], 3);
    tile_size = aptData->out_tile.tile_size;
    tile_size_h = aptData->out_tile.tile_size_h;
    x_tile_start = aptData->out_tile.x_tile_start;
    y_tile_start = aptData->out_tile.y_tile_start;
    out_width_tile = aptData->out_tile.out_width_tile;
    out_height_tile = aptData->out_tile.out_height_tile;
    mapx_Q15 = aptData->mapx_Q15;
    mapy_Q15 = aptData->mapy_Q15;
    y_tile_start_ = y_tile_start;
    y_tile_start__sum = y_tile_start_ + out_height_tile;
    x_tile_start_ = x_tile_start;
    x_tile_start__sum = x_tile_start_ + out_width_tile;
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, m33[0]): %f\n", __FUNCTION__, 173, (double)v148);
    }
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, m33[1]): %f\n", __FUNCTION__, 174, (double)v144);
    }
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, m33[2]): %f\n", __FUNCTION__, 175, (double)v140);
    }
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, m33[3]): %f\n", __FUNCTION__, 176, (double)v136);
    }
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, m33[4]): %f\n", __FUNCTION__, 177, (double)v132);
    }
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, m33[5]): %f\n", __FUNCTION__, 178, (double)v128);
    }
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, m33[6]): %f\n", __FUNCTION__, 179, (double)v124);
    }
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, m33[7]): %f\n", __FUNCTION__, 180, (double)v120);
    }
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, m33[8]): %f\n", __FUNCTION__, 181, (double)v116);
    }
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, h_tile: %d\n", __FUNCTION__, 182, y_tile_start__sum - y_tile_start_);
    }
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, w_tile: %d\n", __FUNCTION__, 183, x_tile_start__sum - x_tile_start_);
    }
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, tile_size: %d\n", __FUNCTION__, 184, tile_size);
    }
    v32 = 0;
    tile_size_h_ = 0;
    out_width_tile_ = 0;
    while (v32 < y_tile_start__sum)
    {
        i = 0;
        tile_size_ = 0;
        while (i < x_tile_start__sum)
        {
            tile_size__ = tile_size_;
            tile_size_h__ = tile_size_h_;
            tile_size___mul = tile_size__ * v148 + tile_size_h__ * v144 + v140;
            tile_size___mul2 = tile_size__ * v136 + tile_size_h__ * v132 + v128;
            tile_size___mul3 = tile_size__ * v124 + tile_size_h__ * v120 + v116;
            tile_size___mul /= tile_size___mul3;
            tile_size___mul2 /= tile_size___mul3;
            i_ = i;
            mapx_Q15[i_ + out_width_tile_] = FloatoQ15(tile_size___mul);
            mapy_Q15[i_ + out_width_tile_] = FloatoQ15(tile_size___mul2);
            i++;
            tile_size_ += tile_size;
        }
        v32++;
        tile_size_h_ += tile_size_h;
        out_width_tile_ += out_width_tile;
    }
    return ret;
}

int perspective_map_gen(eptz_data *aptData)
{
    int ret = MI_EPTZ_ERR_NONE;
    eptz_data *data = aptData;

    ret = perspective_process((int *)data->para.m33, data);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}
