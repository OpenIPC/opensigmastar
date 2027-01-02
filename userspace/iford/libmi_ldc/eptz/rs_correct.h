#ifndef _RS_CORRECT_H_
#define _RS_CORRECT_H_

#include "eptz.h"

int RSC_out_init(eptz_data *aptrscData, mi_eptz_para *aptrsc_para);

int RSC_parameter_set(int view_index, float zoom, float *m33, mi_eptz_blk *aptrsc_region, eptz_data *aptrscpData);

int RSC_dispmap_gen(float zoom, eptz_data *aptrscData, float *disp_mapx, float *disp_mapy);

int RSC_calculate(float afzoom, int *m33, mi_eptz_blk *aptrsc_region, eptz_data *aptrsc_data);

int RSC_calculate_eis_split(int *m33, eptz_data *aptrsc_data);

int RSC_process(float afzoom, int *m33, mi_eptz_blk *aptrsc_region, eptz_data *apterpData);

int RSC_map_gen(eptz_data *aptrscData);

float FIX_TO_FLOAT(int value, int bits);

int FLOAT_TO_FIX_I7(float value, int bits, int *err);

#endif
