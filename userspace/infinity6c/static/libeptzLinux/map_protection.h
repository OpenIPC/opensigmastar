#ifndef _MAP_PROTECTION_H_
#define _MAP_PROTECTION_H_

#include "eptz.h"

struct _map_region
{
    float x_max_mapx;
    float x_max_mapy;
    float x_min_mapx;
    float x_min_mapy;
    int x_max_grid;
    int x_min_grid;
};

typedef struct _map_region map_region;

void find_the_neighboring_value(eptz_data *aptData, float *map_a, float *map_b, int grid_y_start, int grid_y_end, int y, int height,
                                int grid_x, int grid_x_end, int x, int width);

void map_protection(eptz_data *aptData, float *mapx, float *mapy, int grid_y_start, int grid_y_end, int y, int height, int grid_x,
                    int grid_x_end, int x, int width);

int map_region_protect_x_max(float *mapx, float *mapy, int width, int src_width, int src_height, int x_start, int x_end, int step);

int map_region_protect_x_min(float *mapx, float *mapy, int width, int src_width, int src_height, int x_start, int x_end, int step);

int map_region_find(float *mapx, float *mapy, int width, int src_width, int src_height, int x_start, int x_end, map_region *aptregion,
                    int step);

int map_region_protect(float *mapx, float *mapy, int src_width, int src_height, int grid_x, int grid_x_mid, map_region *aptregion);

#endif
