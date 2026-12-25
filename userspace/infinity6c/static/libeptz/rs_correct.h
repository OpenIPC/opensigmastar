#ifndef _RS_CORRECT_H_
#define _RS_CORRECT_H_

#include "eptz.h"

int RSC_out_init(eptz_data *aptrscData, mi_eptz_para *aptrsc_para);

int RSC_parameter_set(int view_index, float zoom, float cx, float cy, eptz_data *aptrscpData);

int RSC_map_gen(eptz_data *aptrscData);

int RSC_calculate(float afzoom, float afcx, float afcy, eptz_data *aptrsc_data);

int RSC_process(float afzoom, float afcx, float afcy, eptz_data *apterpData);

#endif
