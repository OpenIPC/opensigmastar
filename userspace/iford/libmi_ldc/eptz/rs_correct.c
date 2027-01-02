#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rs_correct.h"
#include "bilinear.h"
#include "debug.h"
#include "math-sll.h"
#include "out_set.h"
#include "q15.h"
#include "mi_eptz_linux.h"

float FIX_TO_FLOAT(int value, int bits)
{
    float value_ratio = 0.0f;

    if (value >= 32768)
    {
        if (DEB_MSG_LEVL & 1)
        {
            printf("FIX_TO_FLOAT err %d : %d\n", 573, value);
        }
        value_ratio = -1.0f;
    }
    else if (value < -32768)
    {
        if (DEB_MSG_LEVL & 1)
        {
            printf("FIX_TO_FLOAT err %d : %d\n", 573, value);
        }
        value_ratio = -1.0f;
    }
    else
    {
        value_ratio = (float)value / (float)(1 << bits);
    }
    return value_ratio;
}

int FLOAT_TO_FIX_I7(float value, int bits, int *err)
{
    int ret = 0;

    *err = 0;
    if (value >= 0.0f)
    {
        ret = value * (double)(1 << bits) + 0.5;
        if (ret >= 32768)
        {
            if (DEB_MSG_LEVL & 1)
            {
                printf("FLOAT_TO_FIX err %d:%d -> %d\n", 572, (int)value * 1000, ret);
            }
            *err = -1;
            return -1;
        }
    }
    else
    {
        ret = value * (double)(1 << bits) - 0.5;
        if (ret < -32768)
        {
            if (DEB_MSG_LEVL & 1)
            {
                printf("FLOAT_TO_FIX err %d :%d -> %d\n", 572, (int)value * 1000, ret);
            }
            *err = -1;
            return -1;
        }
    }
    return ret;
}

int RSC_out_init(eptz_data *aptrscData, mi_eptz_para *aptrsc_para)
{
    int ret = MI_EPTZ_ERR_NONE;
    eptz_out_tile *out_tile = &aptrscData->out_tile;
    eptz_image_data *dst_img = &aptrscData->dst_img;
    eptz_image_data *out_table = &aptrscData->out_table;
    eptz_image_data *crop_table = &aptrscData->crop_table;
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

    grid_size = aptrsc_para->tconfig_para.grid_size;
    grid_size_h = aptrsc_para->tconfig_para.grid_size_h;
    grid_size_mask = -grid_size;
    grid_size_h_mask = -grid_size_h;
    if (out_set_RSC(aptrsc_para, &out_tile->flip_mode, dst_img, out_table))
    {
        ret = MI_EPTZ_ERR_RSC_OUT_INIT;
        return ret;
    }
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
    crop_table->ulwidth = aptrsc_para->tconfig_para.map_width;
    crop_table->ulheight = aptrsc_para->tconfig_para.map_height;
    crop_table->ulxc = crop_table->ulwidth >> 1;
    crop_table->ulyc = crop_table->ulheight >> 1;
    return ret;
}

int RSC_parameter_set(int view_index, float zoom, float *m33, mi_eptz_blk *aptrsc_region, eptz_data *aptrscpData)
{
    int ret = MI_EPTZ_ERR_NONE;
    eptz_data *rscp_data = aptrscpData;
    int zoom_max = rscp_data->para.tconfig_para.zoom_max;
    int zoom_min = rscp_data->para.tconfig_para.zoom_min;
    int v24 = 0;
    int v28 = 0;
    int v32 = 0;
    int v36 = 0;

    v24 = 0;
    v28 = 0;
    v32 = 0;
    v36 = 0;
    zoom = zoom < (float)zoom_max ? zoom : zoom_max;
    zoom = zoom > (float)zoom_min ? zoom : zoom_min;
    zoom /= 1e2f;
    rscp_data->para.view_index = view_index;
    rscp_data->para.pan = v24;
    rscp_data->para.tilt = v28;
    rscp_data->para.rotate = v32;
    rscp_data->para.zoom = zoom;
    rscp_data->para.out_rot = v36;
    memcpy(rscp_data->para.m33, m33, 36);
    memcpy(&rscp_data->para.rsc_region, aptrsc_region, 16);
    ret = RSC_out_init(aptrscpData, &rscp_data->para);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}

int RSC_calculate(float afzoom, int *m33, mi_eptz_blk *aptrsc_region, eptz_data *aptrsc_data)
{
    int ret = MI_EPTZ_ERR_NONE;
    float i__mul = 0.0f;
    float i__mul2 = 0.0f;
    unsigned int x_tile_start = 0;
    unsigned int y_tile_start = 0;
    int out_width_tile = 0;
    int out_height_tile = 0;
    int y_tile_start_ = 0;
    int y_tile_start__sum = 0;
    int x_tile_start_ = 0;
    int x_tile_start__sum = 0;
    int v80 = 0;
    int out_width_tile_ = 0;
    unsigned int xc = 0;
    unsigned int yc = 0;
    unsigned int tile_size = 0;
    unsigned int tile_size_h = 0;
    int i = 0;
    unsigned int tile_size_h_ = 0;
    int v28;
    int v32;
    int i_ = 0;
    int tile_size_h__ = 0;
    unsigned int width = 0;
    unsigned int height = 0;
    unsigned int v116 = 0;
    unsigned int v120 = 0;
    int *m33_2 = m33;
    Q15 *mapx_Q15;
    Q15 *mapy_Q15;
    float *mapx_float;
    float *mapy_float;
    float *rsc_posmap_x;
    float *rsc_posmap_y;
    float *rsc_dst_mapx;
    float *rsc_dst_mapy;
    float v160;
    float v164;
    float v168;
    float v172;
    float v176;
    float v180;
    float v184;
    float v188;
    float v192;
    bilinear_image src;
    bilinear_image src2;
    bilinear_image dst;
    bilinear_image dst2;
    bilinear_image posx;
    bilinear_image posy;

    v192 = FIX_TO_FLOAT(*m33_2, 14);
    v188 = FIX_TO_FLOAT(m33_2[1], 14);
    v184 = FIX_TO_FLOAT(m33_2[2], 3);
    v180 = FIX_TO_FLOAT(m33_2[3], 14);
    v176 = FIX_TO_FLOAT(m33_2[4], 14);
    v172 = FIX_TO_FLOAT(m33_2[5], 3);
    v168 = FIX_TO_FLOAT(m33_2[6], 25);
    v164 = FIX_TO_FLOAT(m33_2[7], 25);
    v160 = 1.0f;
    xc = aptrsc_data->crop_table.ulxc;
    yc = aptrsc_data->crop_table.ulyc;
    tile_size = aptrsc_data->out_tile.tile_size;
    tile_size_h = aptrsc_data->out_tile.tile_size_h;
    x_tile_start = aptrsc_data->out_tile.x_tile_start;
    y_tile_start = aptrsc_data->out_tile.y_tile_start;
    out_width_tile = aptrsc_data->out_tile.out_width_tile;
    out_height_tile = aptrsc_data->out_tile.out_height_tile;
    mapx_Q15 = aptrsc_data->mapx_Q15;
    mapy_Q15 = aptrsc_data->mapy_Q15;
    width = aptrsc_data->crop_table.ulwidth;
    height = aptrsc_data->crop_table.ulheight;
    mapx_Q15 = aptrsc_data->mapx_Q15;
    mapy_Q15 = aptrsc_data->mapy_Q15;
    mapx_float = aptrsc_data->mapx_float;
    mapy_float = aptrsc_data->mapy_float;
    v116 = abs(xc - aptrsc_data->out_table.ulxc);
    v120 = abs(yc - aptrsc_data->out_table.ulyc);
    rsc_posmap_x = aptrsc_data->rsc_posmap_x;
    rsc_posmap_y = aptrsc_data->rsc_posmap_y;
    rsc_dst_mapx = aptrsc_data->rsc_dst_mapx;
    rsc_dst_mapy = aptrsc_data->rsc_dst_mapy;
    y_tile_start_ = y_tile_start;
    y_tile_start__sum = y_tile_start_ + out_height_tile;
    x_tile_start_ = x_tile_start;
    x_tile_start__sum = x_tile_start_ + out_width_tile;
    v184 += v116;
    v172 += v120;
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, m33[0]): %f\n", __FUNCTION__, 300, (double)v192);
    }
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, m33[1]): %f\n", __FUNCTION__, 301, (double)v188);
    }
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, m33[2]): %f\n", __FUNCTION__, 302, (double)v184);
    }
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, m33[3]): %f\n", __FUNCTION__, 303, (double)v180);
    }
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, m33[4]): %f\n", __FUNCTION__, 304, (double)v176);
    }
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, m33[5]): %f\n", __FUNCTION__, 305, (double)v172);
    }
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, m33[6]): %f\n", __FUNCTION__, 306, (double)v168);
    }
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, m33[7]): %f\n", __FUNCTION__, 307, (double)v164);
    }
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, m33[8]): %f\n", __FUNCTION__, 308, (double)v160);
    }
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, h_tile: %d\n", __FUNCTION__, 309, y_tile_start__sum - y_tile_start_);
    }
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, w_tile: %d\n", __FUNCTION__, 310, x_tile_start__sum - x_tile_start_);
    }
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, tile_size: %d\n", __FUNCTION__, 311, tile_size);
    }
    v32 = 0;
    tile_size_h_ = y_tile_start_ * tile_size_h;
    out_width_tile_ = 0;
    while (v32 < y_tile_start__sum - y_tile_start_)
    {
        v28 = 0;
        i = x_tile_start_ * tile_size;
        while (v28 < x_tile_start__sum - x_tile_start_)
        {
            i_ = i;
            tile_size_h__ = tile_size_h_;
            i__mul = i_ * v192 + tile_size_h__ * v188 + v184;
            i__mul2 = i_ * v180 + tile_size_h__ * v176 + v172;
            i__mul /= tile_size;
            i__mul2 /= tile_size_h;
            v80 = v28;
            rsc_posmap_x[v80 + out_width_tile_] = i__mul;
            rsc_posmap_y[v80 + out_width_tile_] = i__mul2;
            v28++;
            i += tile_size;
        }
        v32++;
        tile_size_h_ += tile_size_h;
        out_width_tile_ += out_width_tile;
    }
    src.pdata = mapx_float;
    src2.pdata = mapy_float;
    src2.width = (width + tile_size * 2 - 1) / tile_size;
    src.width = src2.width;
    src2.height = (height + tile_size_h * 2 - 1) / tile_size_h;
    src.height = src2.height;
    dst.pdata = rsc_dst_mapx;
    dst2.pdata = rsc_dst_mapy;
    dst2.width = out_width_tile;
    dst.width = dst2.width;
    dst2.height = out_height_tile;
    dst.height = dst2.height;
    posx.pdata = rsc_posmap_x;
    posy.pdata = rsc_posmap_y;
    posy.width = out_width_tile;
    posx.width = posy.width;
    posy.height = out_height_tile;
    posx.height = posy.height;
    bilinear_linearInterpolation_rsc_mode(&src, &dst, &posx, &posy);
    bilinear_linearInterpolation_rsc_mode(&src2, &dst2, &posx, &posy);
    for (i = 0; i < out_width_tile * out_height_tile; i++)
    {
        mapx_Q15[i] = FloatoQ15(((float *)dst.pdata)[i]);
        mapy_Q15[i] = FloatoQ15(((float *)dst2.pdata)[i]);
        if (DEB_MSG_LEVL & 512)
        {
            printf("[DEBUG] func: %s, line: %d, tMaposx, tMaposy): %d, %d\n", __FUNCTION__, 385, (int)((float *)posx.pdata)[i], (int)((float *)posy.pdata)[i]);
        }
        if (DEB_MSG_LEVL & 512)
        {
            printf("[DEBUG] func: %s, line: %d, tdstMapx, tdstMapy): %d, %d\n", __FUNCTION__, 386, (int)((float *)dst.pdata)[i], (int)((float *)dst2.pdata)[i]);
        }
    }
    return ret;
}

int RSC_calculate_eis_split(int *m33, eptz_data *aptrsc_data)
{
    int ret = MI_EPTZ_ERR_NONE;
    float j__mul = 0.0f;
    float j__mul2 = 0.0f;
    float j__mul3 = 0.0f;
    unsigned int x_tile_start = 0;
    unsigned int y_tile_start = 0;
    int out_width_tile = 0;
    int out_height_tile = 0;
    int y_tile_start_ = 0;
    int y_tile_start__sum = 0;
    int x_tile_start_ = 0;
    int x_tile_start__sum = 0;
    int v96 = 0;
    int out_width_tile_2 = 0;
    unsigned int tile_size = 0;
    unsigned int tile_size_h = 0;
    int j = 0;
    unsigned int tile_size_ = 0;
    int v36;
    int v40;
    int i;
    int j_ = 0;
    int tile_size__ = 0;
    int *m33_2 = m33;
    Q15 *mapx_Q15;
    Q15 *mapy_Q15;
    float *rsc_dst_mapx;
    float *rsc_dst_mapy;
    float *rsc_dst_mapx_;
    float *rsc_dst_mapy_;
    float v160;
    float v164;
    float v168;
    float v172;
    float v176;
    float v180;
    float v184;
    float v188;
    float v192;

    v192 = FIX_TO_FLOAT(*m33_2, 14);
    v188 = FIX_TO_FLOAT(m33_2[1], 14);
    v184 = FIX_TO_FLOAT(m33_2[2], 3);
    v180 = FIX_TO_FLOAT(m33_2[3], 14);
    v176 = FIX_TO_FLOAT(m33_2[4], 14);
    v172 = FIX_TO_FLOAT(m33_2[5], 3);
    v168 = FIX_TO_FLOAT(m33_2[6], 25);
    v164 = FIX_TO_FLOAT(m33_2[7], 25);
    v160 = 1.0f;
    tile_size = aptrsc_data->out_tile.tile_size;
    tile_size_h = aptrsc_data->out_tile.tile_size_h;
    x_tile_start = aptrsc_data->out_tile.x_tile_start;
    y_tile_start = aptrsc_data->out_tile.y_tile_start;
    out_width_tile = aptrsc_data->out_tile.out_width_tile;
    out_height_tile = aptrsc_data->out_tile.out_height_tile;
    mapx_Q15 = aptrsc_data->mapx_Q15;
    mapy_Q15 = aptrsc_data->mapy_Q15;
    rsc_dst_mapx = aptrsc_data->rsc_dst_mapx;
    rsc_dst_mapy = aptrsc_data->rsc_dst_mapy;
    y_tile_start_ = y_tile_start;
    y_tile_start__sum = y_tile_start_ + out_height_tile;
    x_tile_start_ = x_tile_start;
    x_tile_start__sum = x_tile_start_ + out_width_tile;
    rsc_dst_mapx_ = rsc_dst_mapx;
    rsc_dst_mapy_ = rsc_dst_mapy;
    for (i = 0; i <= 8; i++)
    {
        if (DEB_MSG_LEVL & 16)
        {
            printf("[DEBUG] func: %s, line: %d,m33*1000[%d,%d,%d,%d,%d,%d,%d,%d,%d]\n", __FUNCTION__, 477, (int)(v192 * 1e3f), (int)(v188 * 1e3f), (int)(v184 * 1e3f), (int)(v180 * 1e3f), (int)(v176 * 1e3f), (int)(v172 * 1e3f), (int)(v168 * 1e3f), (int)(v164 * 1e3f), (int)(v160 * 1e3f));
        }
    }
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, h_tile: %d\n", __FUNCTION__, 483, y_tile_start__sum - y_tile_start_);
    }
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, w_tile: %d\n", __FUNCTION__, 484, x_tile_start__sum - x_tile_start_);
    }
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, tile_size: %d\n", __FUNCTION__, 485, tile_size);
    }
    v40 = 0;
    tile_size_ = y_tile_start_ * tile_size_h;
    out_width_tile_2 = 0;
    while (v40 < y_tile_start__sum - y_tile_start_)
    {
        v36 = 0;
        j = x_tile_start_ * tile_size;
        while (v36 < x_tile_start__sum - x_tile_start_)
        {
            v96 = v36;
            j_ = j;
            tile_size__ = tile_size_;
            j__mul = j_ * v192 + tile_size__ * v188 + v184;
            j__mul2 = j_ * v180 + tile_size__ * v176 + v172;
            j__mul3 = j_ * v168 + tile_size__ * v164 + v160;
            rsc_dst_mapx_[v96 + out_width_tile_2] = j__mul / j__mul3;
            rsc_dst_mapy_[v96 + out_width_tile_2] = j__mul2 / j__mul3;
            v36++;
            j += tile_size;
        }
        v40++;
        tile_size_ += tile_size;
        out_width_tile_2 += out_width_tile;
    }
    for (j = 0; j < out_width_tile * out_height_tile; j++)
    {
        mapx_Q15[j] = FloatoQ15(rsc_dst_mapx_[j]);
        mapy_Q15[j] = FloatoQ15(rsc_dst_mapy_[j]);
        if (DEB_MSG_LEVL & 512)
        {
            printf("[DEBUG] func: %s, line: %d, tdstMapx, tdstMapy): %d, %d\n", __FUNCTION__, 524, (int)rsc_dst_mapx_[j], (int)rsc_dst_mapy_[j]);
        }
    }
    return ret;
}

int RSC_dispmap_gen(float zoom, eptz_data *aptrscData, float *disp_mapx, float *disp_mapy)
{
    int ret = MI_EPTZ_ERR_NONE;
    float fov = 0.0f;
    float fov_ratio = 0.0f;
    float tan_fov_ratio = 0.0f;
    float fc = 0.0f;
    int tile_size_ = 0;
    int tile_size_h_ = 0;
    int i;
    int j;
    int tile_size_h__mul = 0;
    int tile_size__mul = 0;
    unsigned int height = 0;
    unsigned int width = 0;
    float tile_size_h__mul_ratio = 0.0f;
    float tile_size__mul_ratio = 0.0f;
    float height2_ = 0.0f;
    float width2_ = 0.0f;
    int tile_size;
    int tile_size_h;
    int width2;
    int height2;
    int height_sum;
    int width_sum;

    fov = aptrscData->para.fov;
    fc = aptrscData->para.fc;
    fov_ratio = fov / 2.0f;
    tan_fov_ratio = tan_sll(fov_ratio);
    if (zoom == 0.0f || fc == 0.0f || tan_fov_ratio == 0.0f)
    {
        return MI_EPTZ_ERR_INVALID_PARAMETER_EPTZ;
    }
    i = 0;
    j = 0;
    tile_size = aptrscData->out_tile.tile_size;
    tile_size_h = aptrscData->out_tile.tile_size_h;
    width2 = aptrscData->crop_table.ulwidth;
    height2 = aptrscData->crop_table.ulheight;
    height_sum = ((int)aptrscData->crop_table.ulheight + tile_size_h * 2 - 1) / tile_size_h;
    width_sum = ((int)aptrscData->crop_table.ulwidth + tile_size * 2 - 1) / tile_size;
    width = aptrscData->src_img.ulwidth;
    height = aptrscData->src_img.ulheight;
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, aptrsc_data->crop_table.ulwidth): %d\n", __FUNCTION__, 578, aptrscData->crop_table.ulwidth);
    }
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, aptrsc_data->crop_table.ulheight): %d\n", __FUNCTION__, 579, aptrscData->crop_table.ulheight);
    }
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, out_width_tile): %d\n", __FUNCTION__, 580, width_sum);
    }
    if (DEB_MSG_LEVL & 16)
    {
        printf("[DEBUG] func: %s, line: %d, out_height_tile): %d\n", __FUNCTION__, 581, height_sum);
    }
    width2_ = width2;
    height2_ = height2;
    i = 0;
    tile_size_h_ = 0;
    while (i < height_sum)
    {
        tile_size_h_ = tile_size_h_ < height2 ? tile_size_h_ : height2;
        tile_size_h__mul = tile_size_h_ * height;
        tile_size_h__mul_ratio = tile_size_h__mul / height2_;
        j = 0;
        tile_size_ = 0;
        while (j < width_sum)
        {
            tile_size_ = tile_size_ < width2 ? tile_size_ : width2;
            tile_size__mul = tile_size_ * width;
            tile_size__mul_ratio = tile_size__mul / width2_;
            disp_mapx[i * width_sum + j] = tile_size__mul_ratio;
            disp_mapy[i * width_sum + j] = tile_size_h__mul_ratio;
            j++;
            tile_size_ += tile_size;
        }
        i++;
        tile_size_h_ += tile_size_h;
    }
    return ret;
}

int RSC_process(float afzoom, int *m33, mi_eptz_blk *aptrsc_region, eptz_data *apterpData)
{
    int ret = MI_EPTZ_ERR_NONE;

    if (!apterpData->para.tconfig_para.ldc_eis_split)
    {
        ret = RSC_calculate(afzoom, m33, aptrsc_region, apterpData);
    }
    else if (apterpData->para.tconfig_para.ldc_eis_split == 1)
    {
        ret = RSC_calculate_eis_split(m33, apterpData);
    }
    else
    {
        ret = MI_EPTZ_ERR_RSC_PROCESS;
    }
    return ret;
}

int RSC_map_gen(eptz_data *aptrscData)
{
    int ret = MI_EPTZ_ERR_NONE;
    eptz_data *rsc_data = aptrscData;

    ret = RSC_process(rsc_data->para.zoom, (int *)rsc_data->para.m33, &rsc_data->para.rsc_region, rsc_data);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}
