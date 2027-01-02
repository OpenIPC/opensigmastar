#ifndef _EQUIRECTANGULAR_H_
#define _EQUIRECTANGULAR_H_

#include "eptz.h"

int erp_out_init(eptz_data *apterpData, mi_eptz_para *apterp_para);

int erp_parameter_set(int view_index, int pan, int tilt, int rot, float zoom_h, float zoom_v, int out_rot, float fc, int distort_intensity, eptz_data *apterpData);

int erp_calculate(int pan, int tilt, int rot, float zoom_h, float zoom_v, eptz_data *apterpData);

int erp_process(int pan, int tilt, int rot, float zoom_h, float zoom_v, eptz_data *apterpData);

int erp_map_gen(eptz_data *apterpData);

#endif
