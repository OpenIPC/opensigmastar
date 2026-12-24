#ifndef _EQUIRECTANGULAR_H_
#define _EQUIRECTANGULAR_H_

#include "eptz.h"

int erp_out_init(eptz_data *apterpData, mi_eptz_para *apterp_para);

int erp_parameter_set(int view_index, int pan, int tilt, int rot, float zoom_h, float zoom_v, int out_rot, eptz_data *apterpData);

int erp_map_gen(eptz_data *apterpData);

int erp_calculate(int alpan, int altilt, int alrotate, float afzoom_h, float afzoom_v, eptz_data *apterp_data);

int erp_process(int alpan, int altilt, int alrot, float afzoom_h, float afzoom_v, eptz_data *apterpData);

#endif
