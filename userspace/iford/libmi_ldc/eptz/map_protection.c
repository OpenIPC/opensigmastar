#include "map_protection.h"

void find_the_neighboring_value(eptz_data *aptData, float *map_a, float *map_b, int grid_y_start, int grid_y_end, int y, int height, int grid_x, int grid_x_end, int x, int width)
{
    int j;
    int i;
    int v16 = 0;
    unsigned int tile_size = aptData->out_tile.tile_size;
    int out_width = aptData->para.tconfig_para.out_width;
    int out_width_shr;
    int out_height_shr;
    int i_mul;
    int j_mul;

    out_width_shr = aptData->para.tconfig_para.out_width >> 1;
    out_height_shr = aptData->para.tconfig_para.out_height >> 1;
    if (x < out_width_shr)
    {
        if (y < out_height_shr)
        {
            for (i = grid_y_start; i < grid_y_end; i++)
            {
                i_mul = i * tile_size;
                i_mul = i_mul < height - 1 ? i_mul : height - 1;
                for (j = grid_x + 1; j < grid_x_end; j++)
                {
                    j_mul = j * tile_size;
                    j_mul = j_mul < width - 1 ? j_mul : width - 1;
                    if (map_a[i_mul * out_width + j_mul] > 0.0f && map_a[i_mul * out_width + j_mul] < (float)aptData->para.tconfig_para.in_width)
                    {
                        map_a[y * out_width + x] = map_a[i_mul * out_width + j_mul];
                        map_b[y * out_width + x] = map_b[i_mul * out_width + j_mul];
                        v16 = 1;
                        break;
                    }
                }
                if (v16 == 1)
                {
                    return;
                }
            }
            return;
        }
        for (i = grid_y_start; i >= 0; i--)
        {
            i_mul = i * tile_size;
            i_mul = i_mul > 0 ? i_mul : 0;
            for (j = grid_x + 1; j < grid_x_end; j++)
            {
                j_mul = j * tile_size;
                j_mul = j_mul < width - 1 ? j_mul : width - 1;
                if (map_a[i_mul * out_width + j_mul] > 0.0f && map_a[i_mul * out_width + j_mul] < (float)aptData->para.tconfig_para.in_width)
                {
                    map_a[y * out_width + x] = map_a[i_mul * out_width + j_mul];
                    map_b[y * out_width + x] = map_b[i_mul * out_width + j_mul];
                    v16 = 1;
                    break;
                }
            }
            if (v16 == 1)
            {
                return;
            }
        }
        return;
    }
    if (y < out_height_shr)
    {
        for (i = grid_y_start; i < grid_y_end; i++)
        {
            i_mul = i * tile_size;
            i_mul = i_mul < height - 1 ? i_mul : height - 1;
            for (j = grid_x - 1; j >= 0; j--)
            {
                j_mul = j * tile_size;
                j_mul = j_mul > 0 ? j_mul : 0;
                if (map_a[i_mul * out_width + j_mul] > 0.0f && map_a[i_mul * out_width + j_mul] < (float)aptData->para.tconfig_para.in_width)
                {
                    map_a[y * out_width + x] = map_a[i_mul * out_width + j_mul];
                    map_b[y * out_width + x] = map_b[i_mul * out_width + j_mul];
                    v16 = 1;
                    break;
                }
            }
            if (v16 == 1)
            {
                return;
            }
        }
        return;
    }
    for (i = grid_y_start; i >= 0; i--)
    {
        i_mul = i * tile_size;
        i_mul = i_mul > 0 ? i_mul : 0;
        for (j = grid_x - 1; j >= 0; j--)
        {
            j_mul = j * tile_size;
            j_mul = j_mul > 0 ? j_mul : 0;
            if (map_a[i_mul * out_width + j_mul] > 0.0f && map_a[i_mul * out_width + j_mul] < (float)aptData->para.tconfig_para.in_width)
            {
                map_a[y * out_width + x] = map_a[i_mul * out_width + j_mul];
                map_b[y * out_width + x] = map_b[i_mul * out_width + j_mul];
                v16 = 1;
                break;
            }
        }
        if (v16 == 1)
        {
            return;
        }
    }
}

void map_protection(eptz_data *aptData, float *mapx, float *mapy, int grid_y_start, int grid_y_end, int y, int height, int grid_x, int grid_x_end, int x, int width)
{
    int out_width = aptData->para.tconfig_para.out_width;

    if (mapx[y * out_width + x] < 0.0f || mapx[y * out_width + x] > (float)(aptData->para.tconfig_para.in_width - 1))
    {
        find_the_neighboring_value(aptData, mapx, mapy, grid_y_start, grid_y_end, y, height, grid_x, grid_x_end, x, width);
    }
    if (mapy[y * out_width + x] < 0.0f || mapy[y * out_width + x] > (float)(aptData->para.tconfig_para.in_height - 1))
    {
        find_the_neighboring_value(aptData, mapy, mapx, grid_y_start, grid_y_end, y, height, grid_x, grid_x_end, x, width);
    }
}

int map_region_protect_x_max(float *mapx, float *mapy, int width, int src_width, int src_height, int x_start, int x_end, int step)
{
    int v8;
    int i;
    int v24 = 0;
    float v28 = 0.0f;
    float v32 = 0.0f;
    int x_end_sum = 0;
    int v16 = 0;
    int ret = 0;
    int v40 = 0;

    x_end_sum = (x_end + x_start) / 2;
    x_end_sum = step * ((x_end_sum + step - 1) / step);
    ret = 0;
    for (v8 = x_end_sum; v8 <= x_end; v8 += step)
    {
        v24 = v8;
        v28 = mapx[v24];
        v32 = mapy[v24];
        if (v28 >= (float)src_width || v28 < 0.0f || v32 >= (float)src_height || v32 < 0.0f)
        {
            v16 = 0;
            for (i = -1; i >= -1; i--)
            {
                v40 = v8 + i * step;
                v40 = v40 < width - 1 ? v40 : width - 1;
                v40 = v40 > 0 ? v40 : 0;
                v24 = v40;
                v28 = mapx[v24];
                v32 = mapy[v24];
                if (v28 < (float)src_width && v28 > 0.0f && v32 < (float)src_height && v32 > 0.0f)
                {
                    v16 = 1;
                    break;
                }
            }
            if (!v16)
            {
                continue;
            }
        }
        if (v16 == 1 && v8 > ret)
        {
            ret = v8 + step;
        }
    }
    if (!ret)
    {
        ret = x_end;
    }
    return ret;
}

int map_region_protect_x_min(float *mapx, float *mapy, int width, int src_width, int src_height, int x_start, int x_end, int step)
{
    int v8;
    int i;
    int v24 = 0;
    float v28 = 0.0f;
    float v32 = 0.0f;
    int x_end_sum = 0;
    int v16 = 0;
    int ret = 0;
    int v40 = 0;

    x_end_sum = (x_end + x_start) / 2;
    x_end_sum = step * ((x_end_sum + step - 1) / step);
    ret = 65536;
    for (v8 = x_end_sum; v8 >= x_start; v8 -= step)
    {
        v24 = v8;
        v28 = mapx[v24];
        v32 = mapy[v24];
        if (v28 >= (float)src_width || v28 < 0.0f || v32 >= (float)src_height || v32 < 0.0f)
        {
            v16 = 0;
            for (i = 1; i <= 1; i++)
            {
                v40 = v8 + i * step;
                v40 = v40 < width - 1 ? v40 : width - 1;
                v40 = v40 > 0 ? v40 : 0;
                v24 = v40;
                v28 = mapx[v24];
                v32 = mapy[v24];
                if (v28 < (float)src_width && v28 > 0.0f && v32 < (float)src_height && v32 > 0.0f)
                {
                    v16 = 1;
                    break;
                }
            }
            if (!v16)
            {
                continue;
            }
        }
        if (v16 == 1 && v8 < ret)
        {
            ret = v8 - step;
        }
    }
    if (ret == 65536)
    {
        ret = x_start;
    }
    return ret;
}

int map_region_find(float *mapx, float *mapy, int width, int src_width, int src_height, int x_start, int x_end, map_region *aptregion, int step)
{
    int ret = 0;
    int v12 = 0;
    int v16 = 0;

    v12 = map_region_protect_x_min(mapx, mapy, width, src_width, src_height, x_start, x_end, step);
    v16 = map_region_protect_x_max(mapx, mapy, width, src_width, src_height, x_start, x_end, step);
    v16 = v16 > 0 ? v16 : 0;
    v16 = v16 < width - 1 ? v16 : width - 1;
    v12 = v12 > 0 ? v12 : 0;
    v12 = v12 < width - 1 ? v12 : width - 1;
    aptregion->x_max_mapx = mapx[v16];
    aptregion->x_max_mapy = mapy[v16];
    aptregion->x_min_mapx = mapx[v12];
    aptregion->x_min_mapy = mapy[v12];
    aptregion->x_max_grid = v16 / step;
    aptregion->x_min_grid = v12 / step;
    return ret;
}

int map_region_protect(float *mapx, float *mapy, int src_width, int src_height, int grid_x, int grid_x_mid, map_region *aptregion)
{
    int ret = 0;

    if (grid_x > grid_x_mid)
    {
        if (grid_x >= aptregion->x_max_grid && (*mapx < 0.0f || *mapx > (float)(src_width - 1) || *mapy < 0.0f || *mapy > (float)(src_height - 1)))
        {
            *mapx = aptregion->x_max_mapx;
            *mapy = aptregion->x_max_mapy;
        }
    }
    else if (grid_x <= aptregion->x_min_grid && (*mapx < 0.0f || *mapx > (float)(src_width - 1) || *mapy < 0.0f || *mapy > (float)(src_height - 1)))
    {
        *mapx = aptregion->x_min_mapx;
        *mapy = aptregion->x_min_mapy;
    }
    return ret;
}
