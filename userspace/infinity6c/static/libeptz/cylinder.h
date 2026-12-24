#ifndef _CYLINDER_H_
#define _CYLINDER_H_

#include "eptz.h"

int cylinder_out_init(eptz_data *apterpData, mi_eptz_para *apterp_para);

int cylinder_parameter_set(int view_index, int pan, int tilt, float zoom_h, float zoom_v, eptz_data *apterpData);

int cylinder_map_gen(eptz_data *apterpData);

int cylinder_calculate(int alpan, int altilt, float afzoom_h, float afzoom_v, eptz_data *apterp_data);

int cylinder_process(int alpan, int altilt, float afzoom_h, float afzoom_v, eptz_data *apterpData);

#endif
