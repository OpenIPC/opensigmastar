#ifndef _DONUT_H_
#define _DONUT_H_

#include "eptz.h"

int donut_out_init(eptz_data *apteptzData, mi_eptz_para *apteptz_para);

int donut_parameter_set(int v_index, int r_inside, int r_outside, int theta_start, int theta_end, int out_rot, float fc, eptz_data *apteptzData);

int donut_calculate(int r_inside, int r_outside, int theta_start, int theta_end, eptz_data *apteptzData);

int donut_process(int r_inside, int r_outside, int theta_start, int theta_end, eptz_data *apteptzData);

int donut_map_gen(eptz_data *apteptzData);

#endif
