#ifndef _REGION_H_
#define _REGION_H_

#include "q15.h"

#define REGION_FIND_INIT 0x10000

struct _region_info
{
    int x;
    int y;
    int width;
    int height;
    int max_x;
    int min_x;
    int max_y;
    int min_y;
};

typedef struct _region_info region_info;

struct _region_roi
{
    int width;
    int height;
    int x_start;
    int x_end;
    int y_start;
    int y_end;
    int roi_width;
    int roi_height;
};

typedef struct _region_roi region_roi;

int find_horizontal_min_value_from_two_map(int *pmin, int num, int y, int x, float *mapx_l, float *mapy_l, float *mapx_r, float *mapy_r,
                                           int src_width, int src_height, int width);

int find_horizontal_max_value_from_two_map(int *pmax, int num, int y, int x, float *mapx_l, float *mapy_l, float *mapx_r, float *mapy_r,
                                           int src_width, int src_height, int width);

void region_overlap_horizontal_calculation(float *mapx_l, float *mapy_l, float *mapx_r, float *mapy_r, int *px_min, int *px_max, int src_width,
                                           int src_height, int width, int height);

int find_virtical_min_value_from_two_map_L(int *pmin, int num, int y, int x, float *mapx_l, float *mapy_l, float *mapx_r, float *mapy_r,
                                           int src_width, int src_height, int width);

int find_virtical_min_value_from_two_map_R(int *pmin, int num, int y, int x, float *mapx_l, float *mapy_l, float *mapx_r, float *mapy_r,
                                           int src_width, int src_height, int width);

int find_virtical_max_value_from_two_map_L(int *pmax, int num, int y, int x, float *mapx_l, float *mapy_l, float *mapx_r, float *mapy_r,
                                           int src_width, int src_height, int width);

int find_virtical_max_value_from_two_map_R(int *pmax, int num, int y, int x, float *mapx_l, float *mapy_l, float *mapx_r, float *mapy_r,
                                           int src_width, int src_height, int width);

void region_overlap_virtical_calculation(float *mapx_l, float *mapy_l, float *mapx_r, float *mapy_r, int *py_min, int *py_max, int src_width,
                                         int src_height, int width, int height);

int region_map_find_min_x(float *mapx, float *mapy, int width, int height, int src_width, int src_height);

int region_map_find_max_x(float *mapx, float *mapy, int width, int height, int src_width, int src_height);

int region_map_find_max_y(float *mapx, float *mapy, int width, int height, int src_width, int src_height);

int region_map_find_min_y(float *mapx, float *mapy, int width, int height, int src_width, int src_height);

int region_map_find_max_x_inside_Q15(Q15 *mapx_Q15, Q15 *mapy_Q15, int width, int height, int src_width, int src_height, region_info *aptrange);

int region_map_find_min_x_inside_Q15(Q15 *mapx_Q15, Q15 *mapy_Q15, int width, int height, int src_width, int src_height, region_info *aptrange);

int region_map_find_max_y_inside_Q15(Q15 *mapx_Q15, Q15 *mapy_Q15, int width, int height, int src_width, int src_height, region_info *aptrange);

int region_map_find_min_y_inside_Q15(Q15 *mapx_Q15, Q15 *mapy_Q15, int width, int height, int src_width, int src_height, region_info *aptrange);

int region_map_find_valid_ROI(unsigned char *pmask, region_roi *aptroi);

int region_map_find_inside_refine_Q15(Q15 *mapx_Q15, Q15 *mapy_Q15, int width, int height, int src_width, int src_height, region_info *aptregion);

#endif
