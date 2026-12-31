#include "map_crop.h"
#include "bilinear.h"
#include "q15.h"
#include "region.h"
#include "mi_eptz_linux.h"

int map_crop_find(Q15 *mapx_Q15, Q15 *mapy_Q15, region_info *aptregion, int width, int height, int src_width, int src_height)
{
    int ret = MI_EPTZ_ERR_NONE;
    region_info range;

    range.min_x = 0;
    range.max_x = width;
    range.min_y = height >> 2;
    range.max_y = (height >> 1) + (height >> 2);
    aptregion->min_x = region_map_find_min_x_inside_Q15(mapx_Q15, mapy_Q15, width, height, src_width, src_height, &range);
    aptregion->max_x = region_map_find_max_x_inside_Q15(mapx_Q15, mapy_Q15, width, height, src_width, src_height, &range);
    range.min_x = aptregion->min_x;
    range.max_x = aptregion->max_x;
    range.min_y = 0;
    range.max_y = height >> 1;
    aptregion->min_y = region_map_find_min_y_inside_Q15(mapx_Q15, mapy_Q15, width, height, src_width, src_height, &range);
    range.min_y = height >> 1;
    range.max_y = height;
    aptregion->max_y = region_map_find_max_y_inside_Q15(mapx_Q15, mapy_Q15, width, height, src_width, src_height, &range);
    ret = region_map_find_inside_refine_Q15(mapx_Q15, mapy_Q15, width, height, src_width, src_height, aptregion);
    return ret;
}

void map_crop_posmap_create(Q15 *posmapx_Q15, Q15 *posmapy_Q15, region_info *aptregion, int width, int height)
{
    int j = 0;
    int i = 0;
    float min_x_sum = 0.0f;
    float min_y_sum = 0.0f;
    Q15 min_x_sum_Q15 = 0;
    Q15 min_y_sum_Q15 = 0;
    int min_x = aptregion->min_x;
    int max_x = aptregion->max_x;
    int min_y = aptregion->min_y;
    int max_y = aptregion->max_y;
    int i_mul = 0;
    int width2 = width;
    int height2 = height;
    int max_x_diff;
    int max_y_diff;
    float max_x_diff_ratio;
    float max_y_diff_ratio;

    max_x_diff = max_x - min_x;
    max_y_diff = max_y - min_y;
    max_x_diff_ratio = (float)max_x_diff / (float)width2;
    max_y_diff_ratio = (float)max_y_diff / (float)height2;
    for (i = 0; i < height2; i++)
    {
        i_mul = i * width2;
        min_y_sum = min_y + i * max_y_diff_ratio;
        min_y_sum_Q15 = FloatoQ15(min_y_sum);
        for (j = 0; j < width2; j++)
        {
            min_x_sum = min_x + j * max_x_diff_ratio;
            min_x_sum_Q15 = FloatoQ15(min_x_sum);
            posmapx_Q15[j + i_mul] = min_x_sum_Q15;
            posmapy_Q15[j + i_mul] = min_y_sum_Q15;
        }
    }
}

void map_crop_resize(Q15 *src_mapx_Q15, Q15 *src_mapy_Q15, Q15 *posmapx_Q15, Q15 *posmapy_Q15, Q15 *dst_mapx_Q15, Q15 *dst_mapy_Q15, int width, int height)
{
    bilinear_image src;
    bilinear_image src2;
    bilinear_image dst;
    bilinear_image dst2;
    bilinear_image posx;
    bilinear_image posy;

    src.pdata = src_mapx_Q15;
    src2.pdata = src_mapy_Q15;
    src2.width = width;
    src.width = src2.width;
    src2.height = height;
    src.height = src2.height;
    dst.pdata = dst_mapx_Q15;
    dst2.pdata = dst_mapy_Q15;
    dst2.width = width;
    dst.width = dst2.width;
    dst2.height = height;
    dst.height = dst2.height;
    posx.pdata = posmapx_Q15;
    posy.pdata = posmapy_Q15;
    posy.width = width;
    posx.width = posy.width;
    posy.height = height;
    posx.height = posy.height;
    bilinear_linearInterpolation_Q15(&src, &dst, &posx, &posy);
    bilinear_linearInterpolation_Q15(&src2, &dst2, &posx, &posy);
}

void map_crop_with_srcRatio(region_info *aptregion, int width, int height)
{
    int max_x_diff;
    int max_y_diff;
    int size;
    int size2;
    int max_x_diff_diff;
    int max_y_diff_diff;

    max_x_diff = aptregion->max_x - aptregion->min_x + 1;
    max_y_diff = aptregion->max_y - aptregion->min_y + 1;
    size = (float)max_x_diff / (float)width * height;
    size2 = (float)max_y_diff / (float)height * width;
    max_x_diff_diff = (max_x_diff - size2) / 2;
    max_y_diff_diff = (max_y_diff - size) / 2;
    if (size2 < max_x_diff)
    {
        aptregion->min_x += max_x_diff_diff;
        aptregion->max_x -= max_x_diff_diff;
        return;
    }
    if (size < max_y_diff)
    {
        aptregion->min_y += max_y_diff_diff;
        aptregion->max_y -= max_y_diff_diff;
    }
}

int map_crop_process(eptz_data *aptData)
{
    static region_info tboundary;
    int ret = MI_EPTZ_ERR_NONE;
    unsigned int width = 0;
    unsigned int height = 0;
    unsigned int out_width_tile = 0;
    unsigned int out_height_tile = 0;
    eptz_data *data = aptData;
    Q15 *mapx_Q15 = data->mapx_Q15;
    Q15 *mapy_Q15 = data->mapy_Q15;
    Q15 *crop_posmap_x_Q15 = data->crop_posmap_x_Q15;
    Q15 *crop_posmap_y_Q15 = data->crop_posmap_y_Q15;
    Q15 *crop_mapx_Q15 = data->crop_mapx_Q15;
    Q15 *crop_mapx_Q15_2 = data->crop_mapx_Q15;
    Q15 *crop_mapx_Q15_3;
    Q15 *crop_mapy_Q15;

    out_width_tile = data->out_tile.out_width_tile;
    out_height_tile = data->out_tile.out_height_tile;
    width = data->src_img.ulwidth;
    height = data->src_img.ulheight;
    if (!crop_posmap_x_Q15 || !crop_posmap_y_Q15 || !crop_mapx_Q15 || !crop_mapx_Q15_2)
    {
        ret = MI_EPTZ_ERR_CROP_POS_MAP_NULL;
        return ret;
    }
    ret = map_crop_find(mapx_Q15, mapy_Q15, &tboundary, out_width_tile, out_height_tile, width, height);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    if (data->para.tconfig_para.crop_en == 2)
    {
        map_crop_with_srcRatio(&tboundary, out_width_tile, out_height_tile);
    }
    map_crop_posmap_create(data->crop_posmap_x_Q15, data->crop_posmap_y_Q15, &tboundary, out_width_tile, out_height_tile);
    map_crop_resize(mapx_Q15, mapy_Q15, data->crop_posmap_x_Q15, data->crop_posmap_y_Q15, data->crop_mapx_Q15, data->crop_mapy_Q15, out_width_tile, out_height_tile);
    crop_mapx_Q15_3 = data->crop_mapx_Q15;
    crop_mapy_Q15 = data->crop_mapy_Q15;
    data->crop_mapx_Q15 = data->mapx_Q15;
    data->crop_mapy_Q15 = data->mapy_Q15;
    data->mapx_Q15 = crop_mapx_Q15_3;
    data->mapy_Q15 = crop_mapy_Q15;
    return ret;
}
