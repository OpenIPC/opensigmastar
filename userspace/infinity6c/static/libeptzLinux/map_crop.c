#include <stddef.h>
#include "map_crop.h"
#include "bilinear.h"

static region_info tcrop_region;

int map_crop_find(Q15 *mapx_Q15, Q15 *mapy_Q15, region_info *aptregion, int width, int height, int src_width, int src_height)
{
    region_info trange;

    trange.max_x = width;
    trange.min_x = 0;
    trange.max_y = (height >> 2) + (height >> 1);
    trange.min_y = height >> 2;
    aptregion->min_x = region_map_find_min_x_inside_Q15(mapx_Q15, mapy_Q15, width, height, src_width, src_height, &trange);
    aptregion->max_x = region_map_find_max_x_inside_Q15(mapx_Q15, mapy_Q15, width, height, src_width, src_height, &trange);

    trange.max_x = aptregion->max_x;
    trange.min_x = aptregion->min_x;
    trange.max_y = height >> 1;
    trange.min_y = 0;
    aptregion->min_y = region_map_find_min_y_inside_Q15(mapx_Q15, mapy_Q15, width, height, src_width, src_height, &trange);

    trange.max_y = height;
    trange.min_y = height >> 1;
    aptregion->max_y = region_map_find_max_y_inside_Q15(mapx_Q15, mapy_Q15, width, height, src_width, src_height, &trange);

    return region_map_find_inside_refine_Q15(mapx_Q15, mapy_Q15, width, height, src_width, src_height, aptregion);
}

void map_crop_posmap_create(Q15 *posmapx_Q15, Q15 *posmapy_Q15, region_info *aptregion, int width, int height)
{
    float x_range = aptregion->max_x - aptregion->min_x;
    float fheight = height;
    float fwidth = width;
    float y_range = aptregion->max_y - aptregion->min_y;
    int i, j;
    int index = 0;

    for (j = 0; j < height; j++)
    {
        Q15 posy_Q15 = FloatoQ15((float)aptregion->min_y + (float)j * (y_range / fheight));

        for (i = 0; i < width; i++)
        {
            posmapx_Q15[index + i] = FloatoQ15((float)aptregion->min_x + (float)i * (x_range / fwidth));
            posmapy_Q15[index + i] = posy_Q15;
        }
        index += width;
    }
}

void map_crop_resize(Q15 *src_mapx_Q15, Q15 *src_mapy_Q15, Q15 *posmapx_Q15, Q15 *posmapy_Q15, Q15 *dst_mapx_Q15, Q15 *dst_mapy_Q15, int width, int height)
{
    bilinear_image tsrc_mapx = {src_mapx_Q15, width, height};
    bilinear_image tsrc_mapy = {src_mapy_Q15, width, height};
    bilinear_image tdst_mapx = {dst_mapx_Q15, width, height};
    bilinear_image tdst_mapy = {dst_mapy_Q15, width, height};
    bilinear_image tposx = {posmapx_Q15, width, height};
    bilinear_image tposy = {posmapy_Q15, width, height};

    bilinear_linearInterpolation_Q15(&tsrc_mapx, &tdst_mapx, &tposx, &tposy);
    bilinear_linearInterpolation_Q15(&tsrc_mapy, &tdst_mapy, &tposx, &tposy);
}

void map_crop_with_srcRatio(region_info *aptregion, int width, int height)
{
    int y_len = aptregion->max_y - aptregion->min_y + 1;
    float fwidth = width;
    float fheight = height;
    int x_len = aptregion->max_x - aptregion->min_x + 1;
    int len = (int)(((float)y_len / fheight) * fwidth);
    int shift;

    if (len < x_len)
    {
        shift = (x_len - len) >> 1;
        aptregion->max_x -= shift;
        aptregion->min_x += shift;
    }
    else
    {
        len = (int)(((float)x_len / fwidth) * fheight);
        if (len < y_len)
        {
            shift = (y_len - len) >> 1;
            aptregion->max_y -= shift;
            aptregion->min_y += shift;
        }
    }
}

int map_crop_process(eptz_data *aptData)
{
    Q15 *mapy_Q15, *mapx_Q15, *tmp_Q15;
    int out_height_tile, out_width_tile;
    int err_state = MI_EPTZ_ERR_CROP_POS_MAP_NULL;

    if (aptData->crop_mapx_Q15 == NULL || aptData->crop_posmap_x_Q15 == NULL || aptData->crop_posmap_y_Q15 == NULL)
        return err_state;

    mapy_Q15 = aptData->mapy_Q15;
    mapx_Q15 = aptData->mapx_Q15;
    out_height_tile = aptData->out_tile.out_height_tile;
    out_width_tile = aptData->out_tile.out_width_tile;
    err_state = map_crop_find(mapx_Q15, mapy_Q15, &tcrop_region, out_width_tile, out_height_tile, aptData->src_img.ulwidth,
                              aptData->src_img.ulheight);
    if (err_state != MI_EPTZ_ERR_NONE)
        return err_state;

    if (aptData->para.tconfig_para.crop_en == 2)
        map_crop_with_srcRatio(&tcrop_region, out_width_tile, out_height_tile);
    map_crop_posmap_create(aptData->crop_posmap_x_Q15, aptData->crop_posmap_y_Q15, &tcrop_region, out_width_tile, out_height_tile);
    map_crop_resize(mapx_Q15, mapy_Q15, aptData->crop_posmap_x_Q15, aptData->crop_posmap_y_Q15, aptData->crop_mapx_Q15,
                    aptData->crop_mapy_Q15, out_width_tile, out_height_tile);

    tmp_Q15 = aptData->crop_mapx_Q15;
    aptData->crop_mapx_Q15 = aptData->mapx_Q15;
    aptData->mapx_Q15 = tmp_Q15;
    tmp_Q15 = aptData->crop_mapy_Q15;
    aptData->crop_mapy_Q15 = aptData->mapy_Q15;
    aptData->mapy_Q15 = tmp_Q15;

    return MI_EPTZ_ERR_NONE;
}
