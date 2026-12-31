#ifndef _MAP_CROP_H_
#define _MAP_CROP_H_

#include "eptz.h"

#include "region.h"

int map_crop_find(Q15 *mapx_Q15, Q15 *mapy_Q15, region_info *aptregion, int width, int height, int src_width, int src_height);

void map_crop_posmap_create(Q15 *posmapx_Q15, Q15 *posmapy_Q15, region_info *aptregion, int width, int height);

void map_crop_resize(Q15 *src_mapx_Q15, Q15 *src_mapy_Q15, Q15 *posmapx_Q15, Q15 *posmapy_Q15, Q15 *dst_mapx_Q15, Q15 *dst_mapy_Q15, int width, int height);

void map_crop_with_srcRatio(region_info *aptregion, int width, int height);

int map_crop_process(eptz_data *aptData);

#endif
