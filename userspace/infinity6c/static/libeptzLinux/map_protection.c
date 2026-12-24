#include "map_protection.h"

static inline int map_neighbor_valid(float value, int limit)
{
    return value > 0 && value < limit;
}

static inline int map_point_invalid(float x, float y, float fwidth, float fheight)
{
    return x < 0 || x >= fwidth || y < 0 || y >= fheight;
}

static inline int map_point_inside(float x, float y, float fwidth, float fheight)
{
    return x < fwidth && x > 0 && y < fheight && y > 0;
}

void find_the_neighboring_value(eptz_data *aptData, float *map_a, float *map_b, int grid_y_start, int grid_y_end, int y, int height,
                                int grid_x, int grid_x_end, int x, int width)
{
    int out_width = aptData->para.tconfig_para.out_width;
    int step = aptData->out_tile.tile_size;
    int in_width = aptData->para.tconfig_para.in_width;
    int i, j, yy, xx, k;

    if (x < out_width >> 1)
    {
        if (y < aptData->para.tconfig_para.out_height >> 1)
        {
            for (i = grid_y_start; i < grid_y_end; i++)
            {
                yy = i * step;
                if (yy > height - 1)
                    yy = height - 1;
                for (j = grid_x + 1; j < grid_x_end; j++)
                {
                    xx = j * step;
                    if (xx > width - 1)
                        xx = width - 1;
                    k = yy * out_width + xx;
                    if (map_neighbor_valid(map_a[k], in_width))
                        goto found;
                }
            }
        }
        else
        {
            for (i = grid_y_start; i >= 0; i--)
            {
                yy = i * step;
                if (yy < 0)
                    yy = 0;
                for (j = grid_x + 1; j < grid_x_end; j++)
                {
                    xx = j * step;
                    if (xx > width - 1)
                        xx = width - 1;
                    k = yy * out_width + xx;
                    if (map_neighbor_valid(map_a[k], in_width))
                        goto found;
                }
            }
        }
    }
    else
    {
        if (y < aptData->para.tconfig_para.out_height >> 1)
        {
            for (i = grid_y_start; i < grid_y_end; i++)
            {
                yy = i * step;
                if (yy > height - 1)
                    yy = height - 1;
                for (j = grid_x - 1; j >= 0; j--)
                {
                    xx = j * step;
                    if (xx < 0)
                        xx = 0;
                    k = yy * out_width + xx;
                    if (map_neighbor_valid(map_a[k], in_width))
                        goto found;
                }
            }
        }
        else
        {
            for (i = grid_y_start; i >= 0; i--)
            {
                yy = i * step;
                if (yy < 0)
                    yy = 0;
                for (j = grid_x - 1; j >= 0; j--)
                {
                    xx = j * step;
                    if (xx < 0)
                        xx = 0;
                    k = yy * out_width + xx;
                    if (map_neighbor_valid(map_a[k], in_width))
                        goto found;
                }
            }
        }
    }

    return;

found:
    map_a[y * out_width + x] = map_a[k];
    map_b[y * out_width + x] = map_b[k];
}

void map_protection(eptz_data *aptData, float *mapx, float *mapy, int grid_y_start, int grid_y_end, int y, int height, int grid_x,
                    int grid_x_end, int x, int width)
{
    int index = aptData->para.tconfig_para.out_width * y + x;

    if (!(mapx[index] >= 0 && mapx[index] <= aptData->para.tconfig_para.in_width - 1))
        find_the_neighboring_value(aptData, mapx, mapy, grid_y_start, grid_y_end, y, height, grid_x, grid_x_end, x, width);
    if (!(mapy[index] >= 0 && mapy[index] <= aptData->para.tconfig_para.in_height - 1))
        find_the_neighboring_value(aptData, mapy, mapx, grid_y_start, grid_y_end, y, height, grid_x, grid_x_end, x, width);
}

int map_region_protect_x_max(float *mapx, float *mapy, int width, int src_width, int src_height, int x_start, int x_end, int step)
{
    float fwidth = src_width;
    float fheight = src_height;
    int x_max = 0;
    int edge = 0;
    int x, next, k;

    x = step * ((step + (x_start + x_end) / 2 - 1) / step);
    if (x > x_end)
        return x_end;

    do
    {
        next = x + step;
        if (map_point_invalid(mapx[x], mapy[x], fwidth, fheight))
        {
            k = x - step;
            if (k > width - 1)
                k = width - 1;
            if (k < 0)
                k = 0;
            if (map_point_inside(mapx[k], mapy[k], fwidth, fheight))
            {
                edge = 1;
                if (x_max < x)
                    x_max = next;
            }
            else
            {
                edge = 0;
            }
        }
        else if (edge)
        {
            if (x_max < x)
                x_max = next;
        }
        x = next;
    } while (x <= x_end);

    if (x_max == 0)
        x_max = x_end;

    return x_max;
}

int map_region_protect_x_min(float *mapx, float *mapy, int width, int src_width, int src_height, int x_start, int x_end, int step)
{
    float fwidth = src_width;
    float fheight = src_height;
    int x_min = 0x10000;
    int edge = 0;
    int x, next, k;

    x = step * ((step + (x_start + x_end) / 2 - 1) / step);
    if (x < x_start)
        return x_start;

    do
    {
        next = x - step;
        if (map_point_invalid(mapx[x], mapy[x], fwidth, fheight))
        {
            k = x + step;
            if (k > width - 1)
                k = width - 1;
            if (k < 0)
                k = 0;
            if (map_point_inside(mapx[k], mapy[k], fwidth, fheight))
            {
                edge = 1;
                if (x < x_min)
                    x_min = next;
            }
            else
            {
                edge = 0;
            }
        }
        else if (edge)
        {
            if (x < x_min)
                x_min = next;
        }
        x = next;
    } while (x >= x_start);

    if (x_min == 0x10000)
        x_min = x_start;

    return x_min;
}

int map_region_find(float *mapx, float *mapy, int width, int src_width, int src_height, int x_start, int x_end, map_region *aptregion,
                    int step)
{
    int x_min = map_region_protect_x_min(mapx, mapy, width, src_width, src_height, x_start, x_end, step);
    int x_max = map_region_protect_x_max(mapx, mapy, width, src_width, src_height, x_start, x_end, step);

    if (x_min < 0)
        x_min = 0;
    if (x_max < 0)
        x_max = 0;
    if (x_min > width - 1)
        x_min = width - 1;
    if (x_max > width - 1)
        x_max = width - 1;

    aptregion->x_max_mapx = mapx[x_max];
    aptregion->x_max_mapy = mapy[x_max];
    aptregion->x_min_mapx = mapx[x_min];
    aptregion->x_min_mapy = mapy[x_min];
    aptregion->x_max_grid = x_max / step;
    aptregion->x_min_grid = x_min / step;

    return 0;
}

int map_region_protect(float *mapx, float *mapy, int src_width, int src_height, int grid_x, int grid_x_mid, map_region *aptregion)
{
    if (grid_x > grid_x_mid)
    {
        if (grid_x >= aptregion->x_max_grid)
        {
            if (*mapx >= 0 && *mapx <= src_width - 1 && *mapy >= 0 && *mapy <= src_height - 1)
                return 0;
            *mapx = aptregion->x_max_mapx;
            *mapy = aptregion->x_max_mapy;
        }
    }
    else if (grid_x <= aptregion->x_min_grid)
    {
        if (*mapx >= 0 && *mapx <= src_width - 1 && *mapy >= 0 && *mapy <= src_height - 1)
            return 0;
        *mapx = aptregion->x_min_mapx;
        *mapy = aptregion->x_min_mapy;
        return 0;
    }

    return 0;
}
