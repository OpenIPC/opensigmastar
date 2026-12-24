#ifndef _MAP2BIN_H_
#define _MAP2BIN_H_

#include "eptz.h"

int map2bin_out_init(eptz_data *aptrscData, mi_eptz_para *aptrsc_para);

int map2bin_parameter_set(int view_index, eptz_data *apterpData);

int map2bin_map_gen(eptz_data *aptmap2binData);

int map2bin_map_read(eptz_data *apterpData);

int map2bin_map_float2Q15(float *apmapx_f32, float *apmapy_f32, Q15 *apmapx_Q15, Q15 *apmapy_Q15, eptz_data *aptmap2binData);

int map2bin_process(eptz_data *apterpData);

#endif
