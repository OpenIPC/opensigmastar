#include <string.h>
#include "doorbell.h"
#include "out_set.h"
#include "q15.h"
#include "mi_eptz_linux.h"

int doorbell_out_init(eptz_data *apteptzData, mi_eptz_para *apteptz_para)
{
    int ret = MI_EPTZ_ERR_NONE;
    eptz_out_tile *out_tile = &apteptzData->out_tile;
    eptz_image_data *dst_img = &apteptzData->dst_img;
    eptz_image_data *out_table = &apteptzData->out_table;
    int *out_info = (int *)&apteptzData->zl_tmp_map_r;
    eptz_image_data *crop_table = &apteptzData->crop_table;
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
    out_set_doorbell(apteptz_para, &out_tile->flip_mode, dst_img, out_table);
    width = out_table->ulwidth;
    height = out_table->ulheight;
    out_tile->tile_size = grid_size;
    out_tile->tile_size_h = grid_size_h;
    grid_size_sum = grid_size + (grid_size_mask & (grid_size + width - 1));
    grid_size_h_sum = grid_size_h + (grid_size_h_mask & (grid_size_h + height - 1));
    out_tile->out_width_tile = grid_size_sum / grid_size;
    out_tile->out_height_tile = grid_size_h_sum / grid_size_h;
    out_tile->out_width_tile_stride = (out_tile->out_width_tile + 1 >> 1) * 4;
    *out_info = out_table->ulxc;
    out_info[1] = out_table->ulyc;
    out_info[2] = width;
    out_info[3] = height;
    out_info[4] = out_tile->out_width_tile;
    out_info[5] = out_tile->out_height_tile;
    crop_table->ulx_start = 0;
    crop_table->uly_start = 0;
    crop_table->ulwidth = width;
    crop_table->ulheight = height;
    crop_table->ulxc = out_table->ulxc;
    crop_table->ulyc = out_table->ulyc;
    crop_table->ulreserved[0] = out_tile->out_width_tile;
    crop_table->ulreserved[1] = out_tile->out_height_tile;
    return ret;
}

int doorbell_parameter_set(int view_index, mi_eptz_doorbell *aptdoorbell, eptz_data *apteptzData)
{
    int ret = MI_EPTZ_ERR_NONE;
    eptz_data *ptz_data = apteptzData;
    mi_eptz_doorbell *doorbell = aptdoorbell;

    ptz_data->para.view_index = view_index;
    memcpy(&ptz_data->para.doorbell_param, doorbell, 20);
    if (ptz_data->para.doorbell_param.fx == 0.0f)
    {
        ptz_data->para.doorbell_param.fx = 0.0f;
    }
    if (ptz_data->para.doorbell_param.fy == 0.0f)
    {
        ptz_data->para.doorbell_param.fy = 0.0f;
    }
    if (ptz_data->para.doorbell_param.a == 0.0f)
    {
        ptz_data->para.doorbell_param.a = 1.0f;
    }
    if (ptz_data->para.doorbell_param.b == 0.0f)
    {
        ptz_data->para.doorbell_param.b = 1.0f;
    }
    if (ptz_data->para.doorbell_param.scale == 0.0f)
    {
        ptz_data->para.doorbell_param.scale = 1.5f;
    }
    ptz_data->para.doorbell_param.fx = EPTZ_MAX(EPTZ_MIN(ptz_data->para.doorbell_param.fx, 2.0f), 0.0f);
    ptz_data->para.doorbell_param.fy = EPTZ_MAX(EPTZ_MIN(ptz_data->para.doorbell_param.fy, 2.0f), 0.0f);
    ptz_data->para.doorbell_param.a = EPTZ_MAX(EPTZ_MIN(ptz_data->para.doorbell_param.a, 4.0f), 1.0f);
    ptz_data->para.doorbell_param.b = EPTZ_MAX(EPTZ_MIN(ptz_data->para.doorbell_param.b, 4.0f), 1.0f);
    ptz_data->para.doorbell_param.scale = EPTZ_MAX(EPTZ_MIN(ptz_data->para.doorbell_param.scale, 2e1f), 0.2);
    ret = doorbell_out_init(apteptzData, &ptz_data->para);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}

int doorbell_calculate(mi_eptz_doorbell *aptdoorbell, eptz_data *apteptzData)
{
    int ret = MI_EPTZ_ERR_NONE;
    int width = 0;
    int height = 0;
    int out_width_tile = 0;
    int out_height_tile = 0;
    int tile_size_ = 0;
    int tile_size_h_ = 0;
    int j;
    int i;
    int width_ratio = 0;
    int height_ratio = 0;
    unsigned int xc = 0;
    unsigned int yc = 0;
    unsigned int tile_size = 0;
    unsigned int tile_size_h = 0;
    float f = 0.0f;
    float f2 = 0.0f;
    float fx = 0.0f;
    float fy = 0.0f;
    float a = 0.0f;
    float b = 0.0f;
    float scale = 0.0f;
    float f3 = 0.0f;
    Q15 xc_Q15 = 0;
    Q15 yc_Q15 = 0;
    Q15 a5 = 0;
    Q15 a8 = 0;
    Q15 a3 = 0;
    Q15 a6 = 0;
    Q15 width_ratio_Q15 = 0;
    Q15 height_ratio_Q15 = 0;
    Q15 b4 = 0;
    Q15 b2 = 0;
    Q15 a4 = 0;
    Q15 a2 = 0;
    Q15 b3 = 0;
    Q15 xc_Q15_2 = 0;
    Q15 yc_Q15_2 = 0;
    Q15 fx_Q15 = 0;
    Q15 fy_Q15 = 0;
    Q15 a_Q15 = 0;
    Q15 b_Q15 = 0;
    Q15 a7 = 0;
    Q15 a9 = 0;
    Q15 *mapx_Q15;
    Q15 *mapy_Q15;

    width = apteptzData->out_table.ulwidth;
    height = apteptzData->out_table.ulheight;
    xc = apteptzData->out_table.ulxc;
    yc = apteptzData->out_table.ulyc;
    tile_size = apteptzData->out_tile.tile_size;
    tile_size_h = apteptzData->out_tile.tile_size_h;
    out_width_tile = apteptzData->out_tile.out_width_tile;
    out_height_tile = apteptzData->out_tile.out_height_tile;
    mapx_Q15 = apteptzData->mapx_Q15;
    mapy_Q15 = apteptzData->mapy_Q15;
    width_ratio = width / 2;
    height_ratio = height / 2;
    f = 1.0f / width_ratio;
    f2 = 1.0f / height_ratio;
    width_ratio_Q15 = IntoQ15(width_ratio);
    height_ratio_Q15 = IntoQ15(height_ratio);
    b4 = FloatoQ15(f);
    b2 = FloatoQ15(f2);
    xc_Q15_2 = IntoQ15(xc);
    yc_Q15_2 = IntoQ15(yc);
    fx = aptdoorbell->fx;
    fy = aptdoorbell->fy;
    a = aptdoorbell->a;
    b = aptdoorbell->b;
    scale = aptdoorbell->scale;
    f3 = 1.0f / scale;
    b3 = FloatoQ15(f3);
    fx_Q15 = FloatoQ15(fx);
    fy_Q15 = FloatoQ15(fy);
    a_Q15 = FloatoQ15(a);
    b_Q15 = FloatoQ15(b);
    i = 0;
    tile_size_h_ = 0;
    while (i < out_height_tile)
    {
        tile_size_h_ = tile_size_h_ < height ? tile_size_h_ : height;
        yc_Q15 = FloatoQ15((float)tile_size_h_ - (float)yc);
        a2 = Q15_mul(yc_Q15, b2);
        a3 = Q15_mul(a2, b3);
        a6 = Q15_mul(a3, a2);
        j = 0;
        tile_size_ = 0;
        while (j < out_width_tile)
        {
            tile_size_ = tile_size_ < width ? tile_size_ : width;
            xc_Q15 = FloatoQ15((float)tile_size_ - (float)xc);
            a4 = Q15_mul(xc_Q15, b4);
            a5 = Q15_mul(a4, b3);
            a8 = Q15_mul(a5, a4);
            a7 = Q15_mul(Q15_mul(a6, a5), -fx_Q15);
            a7 = Q15_add(a7, a4);
            a9 = Q15_mul(Q15_mul(a8, a3), -fy_Q15);
            a9 = Q15_add(a9, a2);
            a7 = Q15_mul(a7, a_Q15);
            a9 = Q15_mul(a9, b_Q15);
            a7 = Q15_mul(a7, b3);
            a9 = Q15_mul(a9, b3);
            a7 = Q15_add(Q15_mul(a7, width_ratio_Q15), xc_Q15_2);
            a9 = Q15_add(Q15_mul(a9, height_ratio_Q15), yc_Q15_2);
            mapx_Q15[i * out_width_tile + j] = a7;
            mapy_Q15[i * out_width_tile + j] = a9;
            j++;
            tile_size_ += tile_size;
        }
        i++;
        tile_size_h_ += tile_size_h;
    }
    return ret;
}

int doorbell_process(mi_eptz_doorbell *aptdoorbell, eptz_data *apteptzData)
{
    int ret = MI_EPTZ_ERR_NONE;

    ret = doorbell_calculate(aptdoorbell, apteptzData);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}

int doorbell_map_gen(eptz_data *apteptzData)
{
    int ret = MI_EPTZ_ERR_NONE;
    eptz_data *ptz_data = apteptzData;

    ret = doorbell_process(&ptz_data->para.doorbell_param, ptz_data);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}
